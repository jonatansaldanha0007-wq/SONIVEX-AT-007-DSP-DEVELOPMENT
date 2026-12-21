#include "LicenseClient.h"
#include "ed25519.h"

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#if JUCE_WINDOWS
 #ifndef WIN32_LEAN_AND_MEAN
  #define WIN32_LEAN_AND_MEAN
 #endif
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #include <windows.h>
 #include <wincrypt.h>
 #include <winhttp.h>
 #include <bcrypt.h>
#endif

namespace {
constexpr const char* kProductCode = "mixaura-auto-tune";
constexpr const wchar_t* kApiHost = L"7rkslqz24g.zite.so";
constexpr const wchar_t* kApiPath = L"/api/v2/universal";
constexpr const char* kDpapiEntropy = "SONIVEX-Universal-License-v1";

// Chave PUBLICA Ed25519 do endpoint MixAura ADM /api/v1/public-key.
// A chave privada permanece exclusivamente no servidor.
constexpr std::array<unsigned char, 32> kServerPublicKey {{
    0xa5,0x45,0x9e,0x21,0x9c,0xda,0xaa,0x1e,
    0xfc,0x83,0xb4,0x2a,0x81,0x84,0xcc,0x4a,
    0xc5,0x65,0xd4,0x80,0x09,0xa7,0x25,0x7b,
    0x3c,0x0e,0xb4,0x62,0x5a,0x86,0xc3,0x33
}};

juce::String normaliseGmail(juce::String value) {
    return value.trim().toLowerCase();
}

juce::Time parseIsoTime(const juce::var& value) {
    return juce::Time::fromISO8601(value.toString());
}

#if JUCE_WINDOWS
bool randomBytes(uint8_t* destination, ULONG size) {
    return BCryptGenRandom(nullptr, destination, size, BCRYPT_USE_SYSTEM_PREFERRED_RNG) == 0;
}
#endif
}

juce::File SonivexUniversalLicenseClient::dataFolder() const {
    auto folder = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
        .getChildFile("SONIVEX").getChildFile("Universal");
    folder.createDirectory();
    return folder;
}

juce::String SonivexUniversalLicenseClient::randomHex(size_t bytes) {
#if JUCE_WINDOWS
    std::vector<uint8_t> data(bytes);
    if (bytes == 0 || bytes > 1024 || !randomBytes(data.data(), (ULONG) data.size())) return {};
    static constexpr char hex[] = "0123456789abcdef";
    juce::String result;
    result.preallocateBytes((int) (bytes * 2));
    for (auto b : data) {
        result += hex[(b >> 4) & 0x0f];
        result += hex[b & 0x0f];
    }
    SecureZeroMemory(data.data(), data.size());
    return result;
#else
    juce::ignoreUnused(bytes);
    return {};
#endif
}

bool SonivexUniversalLicenseClient::protectToFile(const juce::File& file, const juce::String& plaintext) const {
#if JUCE_WINDOWS
    const auto utf8 = plaintext.toStdString();
    if (utf8.empty() || utf8.size() > 1024 * 1024) return false;
    DATA_BLOB input {};
    input.cbData = (DWORD) utf8.size();
    input.pbData = reinterpret_cast<BYTE*>(const_cast<char*>(utf8.data()));
    DATA_BLOB entropy {};
    entropy.cbData = (DWORD) std::strlen(kDpapiEntropy);
    entropy.pbData = reinterpret_cast<BYTE*>(const_cast<char*>(kDpapiEntropy));
    DATA_BLOB output {};
    const BOOL ok = CryptProtectData(&input, L"SONIVEX Universal License",
                                     &entropy, nullptr, nullptr,
                                     CRYPTPROTECT_UI_FORBIDDEN, &output);
    if (!ok) return false;
    const bool saved = file.replaceWithData(output.pbData, output.cbData);
    SecureZeroMemory(output.pbData, output.cbData);
    LocalFree(output.pbData);
    return saved;
#else
    juce::ignoreUnused(file, plaintext);
    return false;
#endif
}

juce::String SonivexUniversalLicenseClient::unprotectFile(const juce::File& file) const {
#if JUCE_WINDOWS
    juce::MemoryBlock encrypted;
    if (!file.loadFileAsData(encrypted) || encrypted.isEmpty()) return {};
    DATA_BLOB input {};
    input.cbData = (DWORD) encrypted.getSize();
    input.pbData = static_cast<BYTE*>(encrypted.getData());
    DATA_BLOB entropy {};
    entropy.cbData = (DWORD) std::strlen(kDpapiEntropy);
    entropy.pbData = reinterpret_cast<BYTE*>(const_cast<char*>(kDpapiEntropy));
    DATA_BLOB output {};
    if (!CryptUnprotectData(&input, nullptr, &entropy, nullptr, nullptr,
                            CRYPTPROTECT_UI_FORBIDDEN, &output)) return {};
    juce::String result = juce::String::fromUTF8(reinterpret_cast<const char*>(output.pbData),
                                                 (int) output.cbData);
    SecureZeroMemory(output.pbData, output.cbData);
    LocalFree(output.pbData);
    return result;
#else
    juce::ignoreUnused(file);
    return {};
#endif
}

juce::String SonivexUniversalLicenseClient::deviceId() {
    auto file = dataFolder().getChildFile("device.id.dpapi");
    const auto existing = unprotectFile(file).trim();
    if (existing.length() >= 32) return existing;

    const auto fresh = randomHex(16);
    if (fresh.isEmpty() || !protectToFile(file, fresh)) return {};
    return fresh;
}

SonivexUniversalLicenseClient::Credentials SonivexUniversalLicenseClient::readCredentials() const {
    const auto text = unprotectFile(dataFolder().getChildFile("s-autotune-premium.license.dpapi"));
    if (text.isEmpty()) return {};
    const auto value = juce::JSON::parse(text);
    Credentials credentials;
    credentials.gmail = normaliseGmail(value.getProperty("gmail", {}).toString());
    credentials.licenseKey = value.getProperty("licenseKey", {}).toString().trim().toUpperCase();
    if (!credentials.gmail.containsChar('@') || credentials.licenseKey.isEmpty()) return {};
    return credentials;
}

bool SonivexUniversalLicenseClient::hasStoredCredentials() const {
    const auto credentials = readCredentials();
    return credentials.gmail.isNotEmpty() && credentials.licenseKey.isNotEmpty();
}

bool SonivexUniversalLicenseClient::saveCredentials(const juce::String& gmail,
                                                     const juce::String& licenseKey) const {
    juce::DynamicObject::Ptr object = new juce::DynamicObject();
    object->setProperty("gmail", normaliseGmail(gmail));
    object->setProperty("licenseKey", licenseKey.trim().toUpperCase());
    return protectToFile(dataFolder().getChildFile("s-autotune-premium.license.dpapi"),
                         juce::JSON::toString(juce::var(object.get())));
}

bool SonivexUniversalLicenseClient::saveCachedGrant(const juce::String& payload,
                                                     const juce::String& signature) const {
    juce::DynamicObject::Ptr object = new juce::DynamicObject();
    object->setProperty("payload", payload);
    object->setProperty("signature", signature);
    return protectToFile(dataFolder().getChildFile("s-autotune-premium.grant.dpapi"),
                         juce::JSON::toString(juce::var(object.get())));
}

void SonivexUniversalLicenseClient::clearCachedGrant() const {
    dataFolder().getChildFile("s-autotune-premium.grant.dpapi").deleteFile();
}

juce::var SonivexUniversalLicenseClient::post(const juce::String& action,
                                               const Credentials& credentials,
                                               const juce::String& device,
                                               const juce::String& nonce) const {
#if JUCE_WINDOWS
    if (device.isEmpty() || nonce.length() != 32) return {};
    juce::DynamicObject::Ptr body = new juce::DynamicObject();
    body->setProperty("action", action);
    body->setProperty("licenseKey", credentials.licenseKey);
    body->setProperty("gmail", normaliseGmail(credentials.gmail));
    body->setProperty("deviceId", device);
    body->setProperty("deviceName", juce::SystemStats::getComputerName());
    body->setProperty("productCode", kProductCode);
    body->setProperty("requestNonce", nonce);
    const auto json = juce::JSON::toString(juce::var(body.get()));
    const auto bytes = json.toStdString();

    HINTERNET session = WinHttpOpen(L"S-Autotune-Premium/1.0",
                                    WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                                    WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!session) return {};
    WinHttpSetTimeouts(session, 5000, 5000, 7000, 7000);
    HINTERNET connection = WinHttpConnect(session, kApiHost, INTERNET_DEFAULT_HTTPS_PORT, 0);
    if (!connection) {
        WinHttpCloseHandle(session);
        return {};
    }
    HINTERNET request = WinHttpOpenRequest(connection, L"POST", kApiPath, nullptr,
                                           WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES,
                                           WINHTTP_FLAG_SECURE);
    if (!request) {
        WinHttpCloseHandle(connection);
        WinHttpCloseHandle(session);
        return {};
    }

    const wchar_t* headers = L"Content-Type: application/json\r\nAccept: application/json\r\n";
    BOOL sent = WinHttpSendRequest(request, headers, (DWORD) -1L,
                                   const_cast<char*>(bytes.data()), (DWORD) bytes.size(),
                                   (DWORD) bytes.size(), 0);
    if (sent) sent = WinHttpReceiveResponse(request, nullptr);

    std::string response;
    if (sent) {
        DWORD available = 0;
        while (WinHttpQueryDataAvailable(request, &available) && available > 0) {
            if (response.size() + available > 1024 * 1024) { response.clear(); break; }
            std::string chunk(available, '\0');
            DWORD read = 0;
            if (!WinHttpReadData(request, chunk.data(), available, &read) || read == 0) break;
            chunk.resize(read);
            response += chunk;
        }
    }

    WinHttpCloseHandle(request);
    WinHttpCloseHandle(connection);
    WinHttpCloseHandle(session);
    if (response.empty()) return {};
    return juce::JSON::parse(juce::String::fromUTF8(response.data(), (int) response.size()));
#else
    juce::ignoreUnused(action, credentials, device, nonce);
    return {};
#endif
}

bool SonivexUniversalLicenseClient::verifyCachedPayload(const juce::String& payloadText,
                                                         const juce::String& signatureText) const {
    juce::MemoryBlock signature;
    if (!juce::Base64::convertFromBase64(signature, signatureText) || signature.getSize() != 64) return false;
    const auto* message = reinterpret_cast<const unsigned char*>(payloadText.toRawUTF8());
    const auto messageSize = (size_t) payloadText.getNumBytesAsUTF8();
    return ed25519_verify(static_cast<const unsigned char*>(signature.getData()),
                          message, messageSize, kServerPublicKey.data()) == 1;
}

bool SonivexUniversalLicenseClient::verifyResponse(const juce::var& response,
                                                    const juce::String& action,
                                                    const juce::String& nonce,
                                                    juce::var& payload,
                                                    juce::String& error) const {
    if (response.isVoid()) { error = "Não foi possível conectar ao servidor SONIVEX."; return false; }
    if (response.getProperty("algorithm", {}).toString() != "Ed25519") {
        error = "O servidor não apresentou uma assinatura Ed25519 válida.";
        return false;
    }
    const auto payloadText = response.getProperty("payload", {}).toString();
    const auto signatureText = response.getProperty("signature", {}).toString();
    if (payloadText.isEmpty() || !verifyCachedPayload(payloadText, signatureText)) {
        error = "A assinatura da resposta do servidor não foi confirmada.";
        return false;
    }

    payload = juce::JSON::parse(payloadText);
    if (payload.isVoid()
        || payload.getProperty("action", {}).toString() != action
        || payload.getProperty("productCode", {}).toString() != kProductCode
        || payload.getProperty("requestNonce", {}).toString() != nonce) {
        error = "A resposta assinada não corresponde a esta solicitação ou a este produto.";
        return false;
    }
    return true;
}

bool SonivexUniversalLicenseClient::validateCachedGrant(juce::String& message) const {
    const auto text = unprotectFile(dataFolder().getChildFile("s-autotune-premium.grant.dpapi"));
    if (text.isEmpty()) return false;
    const auto cached = juce::JSON::parse(text);
    const auto payloadText = cached.getProperty("payload", {}).toString();
    const auto signatureText = cached.getProperty("signature", {}).toString();
    if (payloadText.isEmpty() || !verifyCachedPayload(payloadText, signatureText)) return false;

    const auto payload = juce::JSON::parse(payloadText);
    if (payload.isVoid()
        || !(bool) payload.getProperty("valid", false)
        || payload.getProperty("productCode", {}).toString() != kProductCode) return false;

    const auto action = payload.getProperty("action", {}).toString();
    if (action != "activate" && action != "validate") return false;

    const auto serverTime = parseIsoTime(payload.getProperty("serverTime", {}));
    const auto offlineUntil = parseIsoTime(payload.getProperty("offlineValidUntil", {}));
    const auto now = juce::Time::getCurrentTime();
    if (serverTime.toMilliseconds() <= 0 || offlineUntil.toMilliseconds() <= 0
        || now.toMilliseconds() < serverTime.toMilliseconds()
        || now.toMilliseconds() >= offlineUntil.toMilliseconds()) return false;

    message = "Licença SONIVEX validada offline dentro do prazo autorizado.";
    return true;
}

bool SonivexUniversalLicenseClient::activate(const juce::String& gmail,
                                              const juce::String& licenseKey,
                                              juce::String& message) {
#if JUCE_WINDOWS
    const Credentials credentials { normaliseGmail(gmail), licenseKey.trim().toUpperCase() };
    if (!credentials.gmail.containsChar('@') || credentials.licenseKey.length() < 8) {
        licensed.store(false, std::memory_order_release);
        message = "Informe o Gmail cadastrado e a chave de ativação SONIVEX.";
        return false;
    }
    const auto device = deviceId();
    const auto nonce = randomHex(16);
    if (device.isEmpty() || nonce.isEmpty()) {
        licensed.store(false, std::memory_order_release);
        message = "Não foi possível criar a identidade segura deste computador.";
        return false;
    }

    const auto response = post("activate", credentials, device, nonce);
    juce::var payload;
    juce::String error;
    if (!verifyResponse(response, "activate", nonce, payload, error)) {
        licensed.store(false, std::memory_order_release);
        message = error;
        return false;
    }
    if (!(bool) payload.getProperty("valid", false)) {
        clearCachedGrant();
        licensed.store(false, std::memory_order_release);
        message = payload.getProperty("message", "A chave não foi autorizada.").toString();
        return false;
    }

    const auto payloadText = response.getProperty("payload", {}).toString();
    const auto signatureText = response.getProperty("signature", {}).toString();
    if (!saveCredentials(credentials.gmail, credentials.licenseKey)
        || !saveCachedGrant(payloadText, signatureText)) {
        licensed.store(false, std::memory_order_release);
        message = "A licença foi confirmada, mas não foi possível armazenar a ativação com proteção do Windows.";
        return false;
    }

    licensed.store(true, std::memory_order_release);
    message = payload.getProperty("message", "Licença SONIVEX ativada neste computador.").toString();
    return true;
#else
    juce::ignoreUnused(gmail, licenseKey);
    licensed.store(false, std::memory_order_release);
    message = "A ativação SONIVEX está disponível nesta versão para Windows.";
    return false;
#endif
}

bool SonivexUniversalLicenseClient::validateStored(juce::String& message) {
#if JUCE_WINDOWS
    const auto credentials = readCredentials();
    if (credentials.gmail.isEmpty() || credentials.licenseKey.isEmpty()) {
        licensed.store(false, std::memory_order_release);
        message = "Informe o Gmail cadastrado e a chave de ativação SONIVEX.";
        return false;
    }

    const auto device = deviceId();
    const auto nonce = randomHex(16);
    if (device.isEmpty() || nonce.isEmpty()) {
        licensed.store(false, std::memory_order_release);
        message = "Não foi possível acessar a identidade segura deste computador.";
        return false;
    }

    const auto response = post("validate", credentials, device, nonce);
    if (response.isVoid()) {
        const bool offlineOk = validateCachedGrant(message);
        licensed.store(offlineOk, std::memory_order_release);
        if (!offlineOk) message = "Sem conexão com a SONIVEX e sem uma licença offline válida.";
        return offlineOk;
    }

    juce::var payload;
    juce::String error;
    if (!verifyResponse(response, "validate", nonce, payload, error)) {
        licensed.store(false, std::memory_order_release);
        message = error;
        return false;
    }
    if (!(bool) payload.getProperty("valid", false)) {
        clearCachedGrant(); // Uma rejeição assinada do servidor sempre prevalece sobre o cache.
        licensed.store(false, std::memory_order_release);
        message = payload.getProperty("message", "A licença não está autorizada.").toString();
        return false;
    }

    const auto payloadText = response.getProperty("payload", {}).toString();
    const auto signatureText = response.getProperty("signature", {}).toString();
    if (!saveCachedGrant(payloadText, signatureText)) {
        licensed.store(false, std::memory_order_release);
        message = "A licença foi validada, mas não foi possível atualizar o cache protegido.";
        return false;
    }

    licensed.store(true, std::memory_order_release);
    message = payload.getProperty("message", "Licença SONIVEX validada.").toString();
    return true;
#else
    licensed.store(false, std::memory_order_release);
    message = "A ativação SONIVEX está disponível nesta versão para Windows.";
    return false;
#endif
}
