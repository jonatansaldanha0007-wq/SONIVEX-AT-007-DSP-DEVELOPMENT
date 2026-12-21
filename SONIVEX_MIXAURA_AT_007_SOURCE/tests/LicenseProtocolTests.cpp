#include <sodium.h>
#include <cstring>
#include <iostream>
#include <string>

namespace {
constexpr char kPublicKey[] = "pUWeIZzaqh78g7QqgYTMSsVl1IAJpyV7PA60YlqGwzM=";
constexpr char kSignature[] = "TqYChPlo7czbLZy1V4sEfmWGN/bjZW/dfZWPZDayH96WuM4LdNHyvXNbdcRnunkIQ2YPnaZp+Ya1sTmyPwzTCw==";
const std::string kPayload =
    "{\"valid\":true,\"code\":\"OK\",\"message\":\"Universal license validated.\","
    "\"licenseType\":\"Permanente\",\"trialStartedAt\":null,\"expiresAt\":null,"
    "\"remainingSeconds\":null,\"serverTime\":\"2026-12-21T01:52:31.482Z\","
    "\"offlineValidUntil\":\"2026-12-22T01:52:31.482Z\","
    "\"deviceHash\":\"4311497d780ec04e3b7d7fff0209b7656c260d4dd0a50bf89901705502f048f5\","
    "\"productCode\":\"mixaura-auto-tune\",\"action\":\"validate\","
    "\"requestNonce\":\"a1b2c3d4e5f60718293a4b5c6d7e8f90\"}";
}

int main() {
    if (sodium_init() < 0) {
        std::cerr << "[FAIL] sodium_init\n";
        return 1;
    }

    unsigned char publicKey[crypto_sign_PUBLICKEYBYTES] {};
    unsigned char signature[crypto_sign_BYTES] {};
    size_t publicKeyLength = 0, signatureLength = 0;

    if (sodium_base642bin(publicKey, sizeof(publicKey), kPublicKey, std::strlen(kPublicKey),
                          nullptr, &publicKeyLength, nullptr, sodium_base64_VARIANT_ORIGINAL) != 0
        || publicKeyLength != sizeof(publicKey)) {
        std::cerr << "[FAIL] decode public key\n";
        return 1;
    }

    if (sodium_base642bin(signature, sizeof(signature), kSignature, std::strlen(kSignature),
                          nullptr, &signatureLength, nullptr, sodium_base64_VARIANT_ORIGINAL) != 0
        || signatureLength != sizeof(signature)) {
        std::cerr << "[FAIL] decode signature\n";
        return 1;
    }

    if (crypto_sign_verify_detached(signature,
                                    reinterpret_cast<const unsigned char*>(kPayload.data()),
                                    kPayload.size(), publicKey) != 0) {
        std::cerr << "[FAIL] WebCrypto Ed25519 signature was not accepted\n";
        return 1;
    }
    std::cout << "[PASS] WebCrypto Ed25519 signature accepted\n";

    auto tampered = kPayload;
    const auto noncePos = tampered.find("a1b2c3d4e5f60718293a4b5c6d7e8f90");
    if (noncePos == std::string::npos) {
        std::cerr << "[FAIL] requestNonce fixture missing\n";
        return 1;
    }
    tampered.replace(noncePos, 32, "ffffffffffffffffffffffffffffffff");
    if (crypto_sign_verify_detached(signature,
                                    reinterpret_cast<const unsigned char*>(tampered.data()),
                                    tampered.size(), publicKey) == 0) {
        std::cerr << "[FAIL] modified requestNonce was accepted\n";
        return 1;
    }
    std::cout << "[PASS] modified requestNonce rejected\n";

    const std::string deviceMaterial = "sonivex-universal-device-v1:0123456789abcdef0123456789abcdef";
    unsigned char deviceDigest[crypto_hash_sha256_BYTES] {};
    crypto_hash_sha256(deviceDigest,
                       reinterpret_cast<const unsigned char*>(deviceMaterial.data()),
                       deviceMaterial.size());
    static constexpr char hex[] = "0123456789abcdef";
    std::string deviceHashHex;
    for (unsigned char byte : deviceDigest) {
        deviceHashHex += hex[(byte >> 4) & 0x0f];
        deviceHashHex += hex[byte & 0x0f];
    }
    if (deviceHashHex != "4311497d780ec04e3b7d7fff0209b7656c260d4dd0a50bf89901705502f048f5"
        || kPayload.find(deviceHashHex) == std::string::npos) {
        std::cerr << "[FAIL] device identity hash differs from server SHA-256\n";
        return 1;
    }
    std::cout << "[PASS] device identity hash matches server SHA-256\n";

    if (kPayload.find("\"productCode\":\"mixaura-auto-tune\"") == std::string::npos
        || kPayload.find("\"action\":\"validate\"") == std::string::npos
        || kPayload.find("\"requestNonce\":\"") == std::string::npos) {
        std::cerr << "[FAIL] signed response missing required binding fields\n";
        return 1;
    }
    std::cout << "[PASS] signed response contains action, productCode and requestNonce\n";
    return 0;
}
