#include "LicenseClient.h"

#include <sodium.h>
#include <array>
#include <chrono>
#include <cstring>
#include <limits>
#include <string>
#include <vector>

#if JUCE_WINDOWS
 #include <windows.h>
 #include <winhttp.h>
 #include <wincrypt.h>
#endif

namespace {
constexpr char kProductCode[] = "mixaura-auto-tune";
constexpr char kPinnedPublicKeyB64[] = "pUWeIZzaqh78g7QqgYTMSsVl1IAJpyV7PA60YlqGwzM=";
constexpr size_t kMaxResponseBytes = 64 * 1024;

juce::String normaliseGmail(const juce::String& value) {
    return value.trim().toLowerCase();
}

juce::String normaliseKey(const juce::String& value) {
    return value.trim().toUpperCase();
}

juce::String bytesToHex(const unsigned char* bytes, size_t count) {
    static constexpr char hex[] = "0123456789abcdef";
    juce::String result;
    for (size_t i = 0; i < count; ++i) {
        result += hex[(bytes[i] >> 4) & 0x0f];
        result += hex[bytes[i] & 0x0f];
    }
    return result;
}

bool getPinnedPublicKey(std::array<unsigned char, crypto_sign_PUBLICKEYBYTES>& key) {
    juce::MemoryBlock decoded;
    juce::MemoryOutputStream decodedStream(decoded, false);
    if (!juce::Base64::convertFromBase64(decodedStream, kPinnedPublicKeyB64)
        || decoded.getSize() != key.size())
        return false;

    std::memcpy(key.data(), decoded.getData(), key.size());
    return true;
}

#if JUCE_WINDOWS
struct WinHandle {
    HINTERNET value = nullptr;
    explicit WinHandle(HINTERNET handle = nullptr) : value(handle) {}
    ~WinHandle() { if (value != nullptr) WinHttpCloseHandle(value); }
    WinHandle(const WinHandle&) = delete;
    WinHandle& operator=(const WinHandle&) = delete;
};

struct DeviceIdentityMutex {
    HANDLE handle = CreateMutexW(nullptr, FALSE, L"Local\\SONIVEX_Universal_DeviceId_Mutex");
    bool acquired = false;
    DeviceIdentityMutex() {
        if (handle != nullptr) {
            const DWORD result = WaitForSingleObject(handle, 5000);
            acquired = result == WAIT_OBJECT_0 || result == WAIT_ABANDONED;
        }
    }
    ~DeviceIdentityMutex() {
        if (handle != nullptr) {
            if (acquired) ReleaseMutex(handle);
            CloseHandle(handle);
        }
    }
};

bool postJsonToPanel(const std::string& body, std::string& response) {
    WinHandle session(WinHttpOpen(L"SONIVEX MixAura AT 007/1.0",
                                  WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                                  WINHTTP_NO_PROXY_NAME,
                                  WINHTTP_NO_PROXY_BYPASS, 0));
    if (session.value == nullptr) return false;

    WinHttpSetTimeouts(session.value, 2000, 2000, 2000, 2000);

    WinHandle connection(WinHttpConnect(session.value, L"7rkslqz24g.zite.so",
                                        INTERNET_DEFAULT_HTTPS_PORT, 0));
    if (connection.value == nullptr) return false;

    WinHandle request(WinHttpOpenRequest(connection.value, L"POST", L"/api/v2/universal",
                                         nullptr, WINHTTP_NO_REFERER,
                                         WINHTTP_DEFAULT_ACCEPT_TYPES,
                                         WINHTTP_FLAG_SECURE));
    if (request.value == nullptr) return false;

    constexpr wchar_t headers[] = L"Content-Type: application/json\r\nAccept: application/json\r\n";
    if (!WinHttpSendRequest(request.value, headers, (DWORD)-1L,
                            const_cast<char*>(body.data()), (DWORD)body.size(),
                            (DWORD)body.size(), 0))
        return false;

    if (!WinHttpReceiveResponse(request.value, nullptr)) return false;

    DWORD statusCode = 0;
    DWORD statusSize = sizeof(statusCode);
    WinHttpQueryHeaders(request.value,
                        WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                        WINHTTP_HEADER_NAME_BY_INDEX,
                        &statusCode, &statusSize, WINHTTP_NO_HEADER_INDEX);

    response.clear();
    for (;;) {
        DWORD available = 0;
        if (!WinHttpQueryDataAvailable(request.value, &available)) return false;
        if (available == 0) break;
        if (response.size() + available > kMaxResponseBytes) return false;

        std::vector<char> chunk((size_t) available);
        DWORD received = 0;
        if (!WinHttpReadData(request.value, chunk.data(), available, &received)) return false;
        if (received == 0) break;
        response.append(chunk.data(), (size_t) received);
    }

    return statusCode >= 200 && statusCode < 600;
}
#endif
}

MixAuraLicenseClient::MixAuraLicenseClient()
    : juce::Thread("SONIVEX universal license worker") {
    sodiumReady = sodium_init() >= 0;

#if JUCE_WINDOWS
    if (!sodiumReady) {
        setState(State::Unsupported, "Não foi possível iniciar a verificação criptográfica da licença.", false);
        return;
    }

    if (!loadDeviceIdentity()) {
        setState(State::Unsupported, "Não foi possível proteger a identidade deste computador no Windows.", false);
        return;
    }

    loadCredentials();
    const bool cached = loadCachedGrant();

    if (savedKey.isNotEmpty() && savedGmail.isNotEmpty()) {
        if (!cached) setState(State::Checking, "Verificando sua licença SONIVEX...", false);
        // Atraso curto para que a varredura inicial do host nao dispare uma
        // requisicao de rede se o DAW criar e destruir o plugin imediatamente.
        startThread();
    } else {
        setState(State::NeedsActivation, "Informe o Gmail cadastrado e sua chave de ativação.", false);
        startThread();
    }
#else
    setState(State::Unsupported, "A ativação universal está disponível nesta versão para Windows.", false);
#endif
}

MixAuraLicenseClient::~MixAuraLicenseClient() {
    signalThreadShouldExit();
    jobCv.notify_all();
    waitForThreadToExit(12000);
}

juce::String MixAuraLicenseClient::getMessage() const {
    std::lock_guard<std::mutex> lock(stateMutex);
    return statusMessage;
}

juce::String MixAuraLicenseClient::getSavedGmail() const {
    std::lock_guard<std::mutex> lock(credentialMutex);
    return savedGmail;
}

juce::String MixAuraLicenseClient::getSavedKey() const {
    std::lock_guard<std::mutex> lock(credentialMutex);
    return savedKey;
}

void MixAuraLicenseClient::setState(State newState, const juce::String& text, bool allowAudio) {
    {
        std::lock_guard<std::mutex> lock(stateMutex);
        statusMessage = text;
    }
    state.store(newState);
    licensed.store(allowAudio);
}

void MixAuraLicenseClient::activate(const juce::String& gmail, const juce::String& licenseKey) {
    const auto cleanGmail = normaliseGmail(gmail);
    const auto cleanKey = normaliseKey(licenseKey);
    if (cleanGmail.isEmpty() || cleanKey.isEmpty()) {
        setState(State::NeedsActivation, "Preencha o Gmail e a chave de ativação.", false);
        return;
    }

#if JUCE_WINDOWS
    {
        std::lock_guard<std::mutex> lock(jobMutex);
        pendingGmail = cleanGmail;
        pendingKey = cleanKey;
        pendingJob = Job::Activate;
    }
    setState(State::Activating, "Ativando a licença neste computador...", false);
    jobCv.notify_one();
#else
    setState(State::Unsupported, "A ativação universal está disponível nesta versão para Windows.", false);
#endif
}

bool MixAuraLicenseClient::loadDeviceIdentity() {
#if JUCE_WINDOWS
    DeviceIdentityMutex identityLock;
    if (!identityLock.acquired) return false;

    universalFolder = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
                          .getChildFile("SONIVEX").getChildFile("Universal");
    if (universalFolder.createDirectory().failed()) return false;

    deviceFile = universalFolder.getChildFile("device.id");
    credentialsFile = universalFolder.getChildFile("credentials.bin");
    cacheFile = universalFolder.getChildFile("mixaura-auto-tune.cache");

    if (deviceFile.existsAsFile()) {
        deviceId = readProtectedFile(deviceFile).trim();
        if (deviceId.length() >= 16) return true;
    }

    deviceId = juce::Uuid().toString().removeCharacters("{}-").toLowerCase();
    return deviceId.length() >= 16 && writeProtectedFile(deviceFile, deviceId);
#else
    return false;
#endif
}

bool MixAuraLicenseClient::loadCredentials() {
#if JUCE_WINDOWS
    const auto raw = readProtectedFile(credentialsFile);
    if (raw.isEmpty()) return false;

    const auto parsed = juce::JSON::parse(raw);
    auto* object = parsed.getDynamicObject();
    if (object == nullptr) return false;

    const auto gmail = normaliseGmail(object->getProperty("gmail").toString());
    const auto key = normaliseKey(object->getProperty("licenseKey").toString());
    if (gmail.isEmpty() || key.isEmpty()) return false;

    std::lock_guard<std::mutex> lock(credentialMutex);
    savedGmail = gmail;
    savedKey = key;
    return true;
#else
    return false;
#endif
}

bool MixAuraLicenseClient::saveCredentials(const juce::String& gmail, const juce::String& key) {
#if JUCE_WINDOWS
    auto* object = new juce::DynamicObject();
    object->setProperty("gmail", normaliseGmail(gmail));
    object->setProperty("licenseKey", normaliseKey(key));
    const auto json = juce::JSON::toString(juce::var(object));

    if (!writeProtectedFile(credentialsFile, json)) return false;
    {
        std::lock_guard<std::mutex> lock(credentialMutex);
        savedGmail = normaliseGmail(gmail);
        savedKey = normaliseKey(key);
    }
    return true;
#else
    juce::ignoreUnused(gmail, key);
    return false;
#endif
}

juce::String MixAuraLicenseClient::readProtectedFile(const juce::File& file) const {
#if JUCE_WINDOWS
    juce::MemoryBlock encrypted;
    if (!file.existsAsFile() || !file.loadFileAsData(encrypted) || encrypted.getSize() == 0
        || encrypted.getSize() > (size_t) std::numeric_limits<DWORD>::max())
        return {};

    DATA_BLOB input { (DWORD) encrypted.getSize(), (BYTE*) encrypted.getData() };
    DATA_BLOB output {};
    if (!CryptUnprotectData(&input, nullptr, nullptr, nullptr, nullptr,
                            CRYPTPROTECT_UI_FORBIDDEN, &output))
        return {};

    const auto result = juce::String::fromUTF8((const char*) output.pbData, (int) output.cbData);
    if (output.pbData != nullptr) LocalFree(output.pbData);
    return result;
#else
    juce::ignoreUnused(file);
    return {};
#endif
}

bool MixAuraLicenseClient::writeProtectedFile(const juce::File& file, const juce::String& text) const {
#if JUCE_WINDOWS
    const std::string utf8 = text.toStdString();
    if (utf8.empty() || utf8.size() > (size_t) std::numeric_limits<DWORD>::max()) return false;

    DATA_BLOB input { (DWORD) utf8.size(), (BYTE*) utf8.data() };
    DATA_BLOB output {};
    if (!CryptProtectData(&input, L"SONIVEX Universal License Data", nullptr, nullptr, nullptr,
                          CRYPTPROTECT_UI_FORBIDDEN, &output))
        return false;

    const bool written = file.replaceWithData(output.pbData, output.cbData);
    if (output.pbData != nullptr) LocalFree(output.pbData);
    return written;
#else
    juce::ignoreUnused(file, text);
    return false;
#endif
}

juce::String MixAuraLicenseClient::credentialFingerprint(const juce::String& gmail,
                                                          const juce::String& key) const {
    const std::string material = normaliseKey(key).toStdString() + "|" + normaliseGmail(gmail).toStdString();
    unsigned char digest[crypto_hash_sha256_BYTES] {};
    crypto_hash_sha256(digest, (const unsigned char*) material.data(), material.size());
    return bytesToHex(digest, sizeof(digest));
}

juce::String MixAuraLicenseClient::calculateDeviceHash() const {
    const std::string material = std::string("sonivex-universal-device-v1:") + deviceId.toStdString();
    unsigned char digest[crypto_hash_sha256_BYTES] {};
    crypto_hash_sha256(digest, (const unsigned char*) material.data(), material.size());
    return bytesToHex(digest, sizeof(digest));
}

juce::String MixAuraLicenseClient::createNonce() const {
    unsigned char randomBytes[16] {};
    randombytes_buf(randomBytes, sizeof(randomBytes));
    return bytesToHex(randomBytes, sizeof(randomBytes));
}

bool MixAuraLicenseClient::verifySignedPayload(const juce::String& payload,
                                                const juce::String& signature,
                                                const juce::String& algorithm,
                                                const juce::String& expectedNonce,
                                                const juce::String& expectedAction,
                                                bool cached,
                                                juce::var& parsedPayload) const {
    if (!sodiumReady || algorithm != "Ed25519" || payload.isEmpty() || signature.isEmpty())
        return false;

    std::array<unsigned char, crypto_sign_PUBLICKEYBYTES> publicKey {};
    if (!getPinnedPublicKey(publicKey)) return false;

    juce::MemoryBlock signatureBytes;
    juce::MemoryOutputStream signatureStream(signatureBytes, false);
    if (!juce::Base64::convertFromBase64(signatureStream, signature)
        || signatureBytes.getSize() != crypto_sign_BYTES)
        return false;

    const std::string payloadUtf8 = payload.toStdString();
    if (crypto_sign_verify_detached((const unsigned char*) signatureBytes.getData(),
                                    (const unsigned char*) payloadUtf8.data(),
                                    payloadUtf8.size(), publicKey.data()) != 0)
        return false;

    parsedPayload = juce::JSON::parse(payload);
    auto* object = parsedPayload.getDynamicObject();
    if (object == nullptr) return false;

    if (object->getProperty("productCode").toString() != kProductCode)
        return false;

    const auto action = object->getProperty("action").toString();
    if (cached) {
        if (action != "activate" && action != "validate") return false;
    } else if (action != expectedAction) {
        return false;
    }

    if (!cached && object->getProperty("requestNonce").toString() != expectedNonce)
        return false;

    const auto serverTime = juce::Time::fromISO8601(object->getProperty("serverTime").toString());
    const auto serverMs = serverTime.toMilliseconds();
    const auto nowMs = juce::Time::getCurrentTime().toMilliseconds();
    if (serverMs <= 0) return false;
    if (cached) {
        // Cache pode ter horas de idade; só rejeita relógio local retrocedido.
        if (nowMs < serverMs - 5 * 60 * 1000) return false;
    } else if (nowMs + 5 * 60 * 1000 < serverMs) {
        return false;
    }

    if (!(bool) object->getProperty("valid")) return true;

    if (object->getProperty("deviceHash").toString() != calculateDeviceHash())
        return false;

    const auto offlineUntil = juce::Time::fromISO8601(object->getProperty("offlineValidUntil").toString());
    if (offlineUntil.toMilliseconds() <= 0 || offlineUntil.toMilliseconds() < serverMs)
        return false;
    if (cached && offlineUntil.toMilliseconds() <= nowMs)
        return false;

    return true;
}

MixAuraLicenseClient::ServerReply MixAuraLicenseClient::requestServer(
    const juce::String& action, const juce::String& gmail,
    const juce::String& key, const juce::String& nonce) const {
    ServerReply reply;
#if JUCE_WINDOWS
    auto* request = new juce::DynamicObject();
    request->setProperty("action", action);
    request->setProperty("licenseKey", normaliseKey(key));
    request->setProperty("gmail", normaliseGmail(gmail));
    request->setProperty("deviceId", deviceId);
    request->setProperty("deviceName", juce::SystemStats::getComputerName().substring(0, 120));
    request->setProperty("productCode", kProductCode);
    request->setProperty("requestNonce", nonce);

    const std::string requestBody = juce::JSON::toString(juce::var(request)).toStdString();
    std::string responseBody;
    if (!postJsonToPanel(requestBody, responseBody)) return reply;
    reply.transportOk = true;

    const auto responseText = juce::String::fromUTF8(responseBody.data(), (int) responseBody.size());
    const auto response = juce::JSON::parse(responseText);
    auto* responseObject = response.getDynamicObject();
    if (responseObject == nullptr) return reply;

    reply.payload = responseObject->getProperty("payload").toString();
    reply.signature = responseObject->getProperty("signature").toString();
    const auto algorithm = responseObject->getProperty("algorithm").toString();

    juce::var parsedPayload;
    if (!verifySignedPayload(reply.payload, reply.signature, algorithm, nonce, action, false, parsedPayload))
        return reply;

    auto* payloadObject = parsedPayload.getDynamicObject();
    if (payloadObject == nullptr) return reply;

    reply.signatureOk = true;
    reply.valid = (bool) payloadObject->getProperty("valid");
    reply.code = payloadObject->getProperty("code").toString();
    reply.message = payloadObject->getProperty("message").toString();
    reply.offlineValidUntil = payloadObject->getProperty("offlineValidUntil").toString();
#else
    juce::ignoreUnused(action, gmail, key, nonce);
#endif
    return reply;
}

bool MixAuraLicenseClient::loadCachedGrant() {
#if JUCE_WINDOWS
    juce::String gmail, key;
    {
        std::lock_guard<std::mutex> lock(credentialMutex);
        gmail = savedGmail;
        key = savedKey;
    }
    if (gmail.isEmpty() || key.isEmpty()) return false;

    const auto raw = readProtectedFile(cacheFile);
    if (raw.isEmpty()) return false;
    const auto wrapper = juce::JSON::parse(raw);
    auto* object = wrapper.getDynamicObject();
    if (object == nullptr) return false;

    if (object->getProperty("credentialFingerprint").toString() != credentialFingerprint(gmail, key))
        return false;

    const auto payload = object->getProperty("payload").toString();
    const auto signature = object->getProperty("signature").toString();
    const auto algorithm = object->getProperty("algorithm").toString();

    juce::var parsedPayload;
    if (!verifySignedPayload(payload, signature, algorithm, {}, {}, true, parsedPayload))
        return false;

    auto* signedObject = parsedPayload.getDynamicObject();
    if (signedObject == nullptr || !(bool) signedObject->getProperty("valid"))
        return false;

    const auto until = signedObject->getProperty("offlineValidUntil").toString();
    setState(State::OfflineGrace, "Sem conexão. Licença válida offline até " + until + ".", true);
    return true;
#else
    return false;
#endif
}

bool MixAuraLicenseClient::saveCachedGrant(const ServerReply& reply,
                                            const juce::String& gmail,
                                            const juce::String& key) {
#if JUCE_WINDOWS
    if (!reply.signatureOk || !reply.valid || reply.payload.isEmpty() || reply.signature.isEmpty())
        return false;

    auto* wrapper = new juce::DynamicObject();
    wrapper->setProperty("credentialFingerprint", credentialFingerprint(gmail, key));
    wrapper->setProperty("payload", reply.payload);
    wrapper->setProperty("signature", reply.signature);
    wrapper->setProperty("algorithm", "Ed25519");
    return writeProtectedFile(cacheFile, juce::JSON::toString(juce::var(wrapper)));
#else
    juce::ignoreUnused(reply, gmail, key);
    return false;
#endif
}

void MixAuraLicenseClient::clearCachedGrant() {
#if JUCE_WINDOWS
    cacheFile.deleteFile();
#endif
}

void MixAuraLicenseClient::processActivation(const juce::String& gmail, const juce::String& key) {
    const auto nonce = createNonce();
    const auto reply = requestServer("activate", gmail, key, nonce);

    if (reply.signatureOk) {
        if (reply.valid) {
            if (!saveCredentials(gmail, key) || !saveCachedGrant(reply, gmail, key)) {
                setState(State::Rejected, "A licença foi ativada, mas não foi possível salvar os dados protegidos neste Windows.", false);
                return;
            }
            setState(State::Valid, "Licença ativada com sucesso neste computador.", true);
        } else {
            clearCachedGrant();
            setState(reply.code == "NOT_ACTIVATED" ? State::NeedsActivation : State::Rejected,
                     reply.message.isNotEmpty() ? reply.message : "O painel não autorizou esta ativação.", false);
        }
        return;
    }

    juce::String oldGmail, oldKey;
    {
        std::lock_guard<std::mutex> lock(credentialMutex);
        oldGmail = savedGmail;
        oldKey = savedKey;
    }
    if (credentialFingerprint(gmail, key) == credentialFingerprint(oldGmail, oldKey)
        && loadCachedGrant())
        return;

    setState(State::OfflineUnavailable,
             "Não foi possível conectar ao painel SONIVEX. Confira a internet e tente novamente.", false);
}

void MixAuraLicenseClient::processValidation() {
    juce::String gmail, key;
    {
        std::lock_guard<std::mutex> lock(credentialMutex);
        gmail = savedGmail;
        key = savedKey;
    }
    bool reloadedCredentials = false;
    if (gmail.isEmpty() || key.isEmpty()) {
        reloadedCredentials = loadCredentials();
        {
            std::lock_guard<std::mutex> lock(credentialMutex);
            gmail = savedGmail;
            key = savedKey;
        }
    }
    if (gmail.isEmpty() || key.isEmpty()) {
        setState(State::NeedsActivation, "Informe o Gmail cadastrado e sua chave de ativação.", false);
        return;
    }
    // Outras instancias do mesmo DAW podem ter acabado de salvar a chave/cache.
    if (reloadedCredentials && loadCachedGrant()) return;

    const auto nonce = createNonce();
    const auto reply = requestServer("validate", gmail, key, nonce);
    if (reply.signatureOk) {
        if (reply.valid) {
            saveCachedGrant(reply, gmail, key);
            setState(State::Valid, "Licença SONIVEX validada neste computador.", true);
        } else {
            clearCachedGrant();
            const auto nextState = reply.code == "NOT_ACTIVATED" ? State::NeedsActivation : State::Rejected;
            setState(nextState,
                     reply.message.isNotEmpty() ? reply.message : "A licença não está autorizada.", false);
        }
        return;
    }

    if (loadCachedGrant()) return;
    setState(State::OfflineUnavailable,
             "Não foi possível validar a licença e não há autorização offline válida. Conecte-se à internet.", false);
}

void MixAuraLicenseClient::run() {
    auto nextValidation = std::chrono::steady_clock::now() + std::chrono::seconds(2);

    while (!threadShouldExit()) {
        Job job = Job::None;
        juce::String gmail, key;
        {
            std::unique_lock<std::mutex> lock(jobMutex);
            jobCv.wait_until(lock, nextValidation, [this] {
                return threadShouldExit() || pendingJob != Job::None;
            });
            if (threadShouldExit()) break;

            if (pendingJob != Job::None) {
                job = pendingJob;
                gmail = pendingGmail;
                key = pendingKey;
                pendingJob = Job::None;
                pendingGmail.clear();
                pendingKey.clear();
            } else {
                job = Job::Validate;
            }
        }

        if (job == Job::Activate)
            processActivation(gmail, key);
        else if (job == Job::Validate)
            processValidation();

        nextValidation = std::chrono::steady_clock::now()
            + (state.load() == State::NeedsActivation ? std::chrono::seconds(30) : std::chrono::minutes(10));
    }
}
