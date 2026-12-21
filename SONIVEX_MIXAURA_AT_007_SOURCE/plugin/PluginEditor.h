#pragma once
#include "PluginProcessor.h"
#include <juce_audio_utils/juce_audio_utils.h>
#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>
#include <thread>
#include <string>

class MixAuraLookAndFeel : public juce::LookAndFeel_V4 {
public:
    MixAuraLookAndFeel();
    void drawRotarySlider(juce::Graphics&, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) override;
    static const juce::Colour accent, panel, background, text;
};

class AutoTuneEditor : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit AutoTuneEditor(AutoTuneProcessor&);
    ~AutoTuneEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;

private:
    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAtt = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;

    struct Knob {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<SliderAtt> att;
    };
    struct Combo {
        juce::ComboBox box;
        juce::Label label;
        std::unique_ptr<ComboAtt> att;
    };

    void timerCallback() override;
    void setProcessingUiVisible(bool visible);
    void startLicenseTask(bool activate, const juce::String& gmail = {}, const juce::String& activationKey = {});
    void setupKnob(Knob&, const juce::String& id, const juce::String& name);
    void setupCombo(Combo&, const juce::String& id, const juce::String& name);
    void drawTargetDial(juce::Graphics&, juce::Rectangle<float>);
    void drawCircularFlameOverlay(juce::Graphics&, juce::Rectangle<float>);
    void drawDragonEye(juce::Graphics&, juce::Rectangle<float>);
    float updateBlink(double nowMs);
    void drawGraph(juce::Graphics&, juce::Rectangle<float>);
    void drawMeters(juce::Graphics&, juce::Rectangle<float>);

    AutoTuneProcessor& proc;
    MixAuraLookAndFeel lnf;
    Combo key, scale, mode, autoKey;
    Knob retune, humanize, flex, vibrato, tracking, amount;
    juce::TextButton bypassBtn { "Bypass" }, autoKeyBtn { "Auto-Key" }, confirmScaleBtn { "Confirmar Escala" };
    juce::TextButton liveBtn { "LIVE" }, studioBtn { "STUDIO" };
    juce::Label modeHint;
    std::unique_ptr<ButtonAtt> bypassAtt;
    std::array<juce::TextButton, 12> noteBtns;
    std::array<std::unique_ptr<ButtonAtt>, 12> noteAtts;
    juce::Label keyStatus, presetLabel;
    juce::TextEditor licenseEmail, licenseKey;
    juce::TextButton activateLicenseBtn { "Ativar licença" };
    juce::Label licenseStatus;
    bool licenseTokenPresent = false;
    bool lastLicenseUiState = false;
    bool startupValidationWasRunning = false;
    std::atomic<bool> licenseCheckFinished { false };
    std::atomic<bool> licenseCheckRunning { false };
    std::thread licenseThread;
    std::mutex licenseMessageMutex;
    std::string licenseMessage;
    uint64_t lastLicenseCheckMs = 0;
    juce::ComboBox presetBox;

    int lastPreset = -1;
    int lastSyncedKey = -1, lastSyncedScale = -1;

    // Olho de dragao: piscada natural por palpebras (apenas UI, sem efeito no audio).
    juce::Image dragonEye;
    juce::Random blinkRng { 7007 };
    double nextBlinkMs = 0.0, blinkStartMs = -1.0;
    bool pendingDoubleBlink = false;
    float blinkCloseMs = 110.0f, blinkOpenMs = 190.0f;
    float gazeX = 0.0f, gazeY = 0.0f, gazeTX = 0.0f, gazeTY = 0.0f;
    double nextGazeMs = 0.0;

    juce::Rectangle<float> dialArea, graphArea, meterArea;
    static constexpr int kHistory = 240;
    std::array<float, kHistory> inHist {}, outHist {};
    int histPos = 0;
    float meterIn = 0.0f, meterOut = 0.0f;
    int lastMask = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AutoTuneEditor)
};
