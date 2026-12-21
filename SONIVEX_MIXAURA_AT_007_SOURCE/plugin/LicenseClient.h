#pragma once

#include <juce_core/juce_core.h>
#include <atomic>
#include <condition_variable>
#include <mutex>

class MixAuraLicenseClient final : private juce::Thread {
public:
    enum class State {
        Checking,
        NeedsActivation,
        Activating,
        Valid,
        OfflineGrace,
        Rejected,
        OfflineUnavailable,
        Unsupported
    };

    MixAuraLicenseClient();
    ~MixAuraLicenseClient() override;

    bool isLicensed() const noexcept { return licensed.load(); }
    State getState() const noexcept { return state.load(); }
    juce::String getMessage() const;
    juce::String getSavedGmail() const;
    juce::String getSavedKey() const;

    void activate(const juce::String& gmail, const juce::String& licenseKey);

private:
    enum class Job { None, Validate, Activate };

    struct ServerReply {
        bool transportOk = false;
        bool signatureOk = false;
        bool valid = false;
        juce::String code, message, payload, signature, offlineValidUntil;
    };

    void run() override;
    void setState(State newState, const juce::String& text, bool allowAudio);
    bool loadDeviceIdentity();
    bool loadCredentials();
    bool saveCredentials(const juce::String& gmail, const juce::String& key);
    bool loadCachedGrant();
    bool saveCachedGrant(const ServerReply& reply, const juce::String& gmail, const juce::String& key);
    void clearCachedGrant();
    juce::String readProtectedFile(const juce::File& file) const;
    bool writeProtectedFile(const juce::File& file, const juce::String& text) const;
    juce::String credentialFingerprint(const juce::String& gmail, const juce::String& key) const;
    juce::String calculateDeviceHash() const;
    juce::String createNonce() const;
    ServerReply requestServer(const juce::String& action, const juce::String& gmail,
                              const juce::String& key, const juce::String& nonce) const;
    bool verifySignedPayload(const juce::String& payload, const juce::String& signature,
                             const juce::String& algorithm, const juce::String& expectedNonce,
                             const juce::String& expectedAction, bool cached,
                             juce::var& parsedPayload) const;
    void processActivation(const juce::String& gmail, const juce::String& key);
    void processValidation();

    std::atomic<bool> licensed { false };
    std::atomic<State> state { State::NeedsActivation };

    mutable std::mutex stateMutex;
    juce::String statusMessage;

    mutable std::mutex credentialMutex;
    juce::String savedGmail, savedKey, deviceId;

    std::mutex jobMutex;
    std::condition_variable jobCv;
    Job pendingJob = Job::None;
    juce::String pendingGmail, pendingKey;

    juce::File universalFolder, deviceFile, credentialsFile, cacheFile;
    bool sodiumReady = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MixAuraLicenseClient)
};
