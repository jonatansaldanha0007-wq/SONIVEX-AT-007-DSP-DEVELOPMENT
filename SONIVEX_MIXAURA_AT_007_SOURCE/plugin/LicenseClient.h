#pragma once

#include <juce_core/juce_core.h>
#include <atomic>

class SonivexUniversalLicenseClient {
public:
    bool isLicensed() const noexcept { return licensed.load(std::memory_order_acquire); }
    bool hasStoredCredentials() const;
    bool activate(const juce::String& gmail, const juce::String& licenseKey, juce::String& message);
    bool validateStored(juce::String& message);

private:
    struct Credentials { juce::String gmail, licenseKey; };
    juce::File dataFolder() const;
    juce::String deviceId();
    Credentials readCredentials() const;
    bool saveCredentials(const juce::String& gmail, const juce::String& licenseKey) const;
    bool saveCachedGrant(const juce::String& payload, const juce::String& signature) const;
    bool validateCachedGrant(juce::String& message) const;
    void clearCachedGrant() const;
    juce::var post(const juce::String& action, const Credentials& credentials,
                   const juce::String& device, const juce::String& nonce) const;
    bool verifyResponse(const juce::var& response, const juce::String& action,
                        const juce::String& nonce, juce::var& payload,
                        juce::String& error) const;
    bool verifyCachedPayload(const juce::String& payload, const juce::String& signature) const;
    bool protectToFile(const juce::File& file, const juce::String& plaintext) const;
    juce::String unprotectFile(const juce::File& file) const;
    static juce::String randomHex(size_t bytes);

    std::atomic<bool> licensed { false };
};
