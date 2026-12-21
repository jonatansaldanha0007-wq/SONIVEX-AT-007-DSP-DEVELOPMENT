#include "ed25519.h"
#include <array>
#include <cstdio>
#include <cstdint>

static uint8_t nibble(char c) {
    if (c >= '0' && c <= '9') return (uint8_t)(c - '0');
    if (c >= 'a' && c <= 'f') return (uint8_t)(c - 'a' + 10);
    if (c >= 'A' && c <= 'F') return (uint8_t)(c - 'A' + 10);
    return 0xff;
}

template <size_t N>
static bool fromHex(const char* text, std::array<uint8_t, N>& out) {
    for (size_t i = 0; i < N; ++i) {
        const auto hi = nibble(text[i * 2]);
        const auto lo = nibble(text[i * 2 + 1]);
        if (hi > 15 || lo > 15) return false;
        out[i] = (uint8_t)((hi << 4) | lo);
    }
    return text[N * 2] == '\0';
}

int main() {
    // RFC 8032, Ed25519 test vector 1 (empty message).
    std::array<uint8_t, 32> publicKey{};
    std::array<uint8_t, 64> signature{};
    const bool parsed = fromHex("d75a980182b10ab7d54bfed3c964073a0ee172f3daa62325af021a68f707511a", publicKey)
        && fromHex("e5564300c360ac729086e2cc806e828a84877f1eb8e5d974d873e06522490155"
                   "5fb8821590a33bacc61e39701cf9b46bd25bf5f0595bbe24655141438e7a100b", signature);
    if (!parsed || ed25519_verify(signature.data(), reinterpret_cast<const uint8_t*>(""), 0, publicKey.data()) != 1) {
        std::puts("FAIL: RFC 8032 valid signature rejected");
        return 1;
    }
    signature[0] ^= 1;
    if (ed25519_verify(signature.data(), reinterpret_cast<const uint8_t*>(""), 0, publicKey.data()) != 0) {
        std::puts("FAIL: tampered signature accepted");
        return 1;
    }
    std::puts("PASS: RFC 8032 valid signature accepted; tampered signature rejected");
    return 0;
}
