#include "PluginEditor.h"
#include "BinaryData.h"

using namespace juce;

const Colour MixAuraLookAndFeel::accent { 0xffff5a1f };
const Colour MixAuraLookAndFeel::panel { 0xff140b0a };
const Colour MixAuraLookAndFeel::background { 0xff0a0606 };
const Colour MixAuraLookAndFeel::text { 0xfff3e6dc };

MixAuraLookAndFeel::MixAuraLookAndFeel() {
    setColour(ComboBox::backgroundColourId, Colour(0xff0c1118));
    setColour(ComboBox::outlineColourId, Colour(0xff26313f));
    setColour(ComboBox::textColourId, text);
    setColour(ComboBox::arrowColourId, text);
    setColour(PopupMenu::backgroundColourId, Colour(0xff0c1118));
    setColour(PopupMenu::highlightedBackgroundColourId, accent.withAlpha(0.35f));
    setColour(Slider::textBoxTextColourId, text);
    setColour(Slider::textBoxBackgroundColourId, Colour(0xff0c1118));
    setColour(Slider::textBoxOutlineColourId, Colour(0xff26313f));
    setColour(Label::textColourId, text);
    setColour(TextButton::buttonColourId, Colour(0xff121a24));
    setColour(TextButton::buttonOnColourId, accent.withAlpha(0.85f));
    setColour(TextButton::textColourOffId, text);
    setColour(TextButton::textColourOnId, Colours::white);
}

// Knob de equipamento: corpo de metal escuro escovado, aro com luz vermelho/laranja no
// trecho ativo, ponteiro claro de alto contraste. Sem fogo sobre o valor (o texto fica abaixo).
void MixAuraLookAndFeel::drawRotarySlider(Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, Slider&) {
    auto b = Rectangle<float>((float) x, (float) y, (float) w, (float) h).reduced(4.0f);
    const float r = jmin(b.getWidth(), b.getHeight()) * 0.5f;
    const auto c = b.getCentre();
    const float ang = a0 + pos * (a1 - a0);

    // Sombra de contato no painel.
    g.setGradientFill(ColourGradient(Colours::black.withAlpha(0.6f), c.x, c.y + r * 0.15f, Colours::transparentBlack, c.x, c.y + r * 1.15f, true));
    g.fillEllipse(c.x - r, c.y - r + r * 0.12f, r * 2, r * 2);

    // Trilho e arco ativo (vermelho -> laranja) com halo discreto.
    Path track, value;
    track.addCentredArc(c.x, c.y, r - 3, r - 3, 0, a0, a1, true);
    value.addCentredArc(c.x, c.y, r - 3, r - 3, 0, a0, ang, true);
    g.setColour(Colour(0xff1a0f0d));
    g.strokePath(track, PathStrokeType(4.5f, PathStrokeType::curved, PathStrokeType::rounded));
    g.setColour(Colour(0xffff3a12).withAlpha(0.22f));
    g.strokePath(value, PathStrokeType(10.0f, PathStrokeType::curved, PathStrokeType::rounded));
    ColourGradient arc(Colour(0xffb3120a), c.x - r, c.y + r, Colour(0xffff9a3c), c.x + r, c.y - r, false);
    g.setGradientFill(arc);
    g.strokePath(value, PathStrokeType(3.5f, PathStrokeType::curved, PathStrokeType::rounded));

    // Bezel metalico.
    const float br = r * 0.80f;
    g.setGradientFill(ColourGradient(Colour(0xff4a4442), c.x, c.y - br, Colour(0xff0b0908), c.x, c.y + br, false));
    g.fillEllipse(c.x - br, c.y - br, br * 2, br * 2);
    g.setColour(Colour(0xffff5a1f).withAlpha(0.18f + 0.30f * pos));
    g.drawEllipse(c.x - br, c.y - br, br * 2, br * 2, 1.2f);

    // Corpo: aluminio escuro com aneis escovados concentricos e reflexo superior.
    const float kr = r * 0.66f;
    g.setGradientFill(ColourGradient(Colour(0xff3b3735), c.x - kr * 0.4f, c.y - kr, Colour(0xff0e0c0b), c.x + kr * 0.3f, c.y + kr, false));
    g.fillEllipse(c.x - kr, c.y - kr, kr * 2, kr * 2);
    for (int i = 1; i < 9; ++i) {
        const float rr = kr * (float) i / 9.0f;
        g.setColour(Colours::white.withAlpha(i % 2 ? 0.035f : 0.018f));
        g.drawEllipse(c.x - rr, c.y - rr, rr * 2, rr * 2, 0.6f);
    }
    g.setGradientFill(ColourGradient(Colours::white.withAlpha(0.16f), c.x, c.y - kr, Colours::transparentWhite, c.x, c.y, false));
    g.fillEllipse(c.x - kr * 0.82f, c.y - kr * 0.95f, kr * 1.64f, kr * 1.05f);
    g.setColour(Colour(0xff050404));
    g.drawEllipse(c.x - kr, c.y - kr, kr * 2, kr * 2, 1.0f);
    // Brasa sutil na base do knob (calor, sem cobrir o ponteiro).
    g.setGradientFill(ColourGradient(Colour(0xffff4a12).withAlpha(0.10f + 0.12f * pos), c.x, c.y + kr, Colours::transparentBlack, c.x, c.y + kr * 0.2f, false));
    g.fillEllipse(c.x - kr, c.y - kr, kr * 2, kr * 2);

    // Ponteiro: contorno escuro + linha clara alaranjada.
    Path ptr;
    ptr.addRoundedRectangle(-1.8f, -kr + 3.0f, 3.6f, kr * 0.50f, 1.8f);
    const auto tf = AffineTransform::rotation(ang).translated(c.x, c.y);
    g.setColour(Colours::black.withAlpha(0.8f));
    g.strokePath(ptr, PathStrokeType(1.6f), tf);
    g.setColour(Colour(0xffffd2a8));
    g.fillPath(ptr, tf);
}

AutoTuneEditor::AutoTuneEditor(AutoTuneProcessor& p) : AudioProcessorEditor(p), proc(p) {
    setLookAndFeel(&lnf);
    setupCombo(key, ParamIDs::key, "Key");
    setupCombo(scale, ParamIDs::scale, "Scale");
    setupCombo(mode, ParamIDs::mode, "Mode");
    setupCombo(autoKey, ParamIDs::autoKey, "Auto-Key");
    setupKnob(retune, ParamIDs::retune, "Retune Speed");
    setupKnob(humanize, ParamIDs::humanize, "Humanize");
    setupKnob(flex, ParamIDs::flex, "Flex Tune");
    setupKnob(vibrato, ParamIDs::vibrato, "Natural Vibrato");
    setupKnob(tracking, ParamIDs::tracking, "Tracking");
    setupKnob(amount, ParamIDs::amount, "Amount");

    bypassBtn.setClickingTogglesState(true);
    addAndMakeVisible(bypassBtn);
    bypassAtt = std::make_unique<ButtonAtt>(proc.apvts, ParamIDs::bypass, bypassBtn);

    for (int i = 0; i < 12; ++i) {
        auto& b = noteBtns[(size_t) i];
        b.setButtonText(mixaura::kNoteNames[i]);
        b.setClickingTogglesState(true);
        b.setTooltip("Habilita/desabilita a nota como destino de correcao");
        addAndMakeVisible(b);
        noteAtts[(size_t) i] = std::make_unique<ButtonAtt>(proc.apvts, ParamIDs::note(i), b);
    }

    autoKeyBtn.setClickingTogglesState(true);
    autoKeyBtn.onClick = [this] {
        auto* p = proc.apvts.getParameter(ParamIDs::autoKey);
        const int next = autoKeyBtn.getToggleState() ? 1 : 0;
        p->beginChangeGesture(); p->setValueNotifyingHost(p->convertTo0to1((float) next)); p->endChangeGesture();
        auto* confirmed = proc.apvts.getParameter(ParamIDs::scaleConfirmed);
        confirmed->beginChangeGesture(); confirmed->setValueNotifyingHost(0.0f); confirmed->endChangeGesture();
        confirmScaleBtn.setEnabled(false);
    };
    addAndMakeVisible(autoKeyBtn);
    confirmScaleBtn.onClick = [this] { proc.confirmDetectedScale(); };
    addAndMakeVisible(confirmScaleBtn);

    // LIVE e um toggle real: um clique ativa baixa latencia; outro clique
    // desativa LIVE e retorna ao processamento STUDIO.
    liveBtn.setClickingTogglesState(true);
    studioBtn.setClickingTogglesState(false);
    liveBtn.setTooltip("MODO LIVE: menor latencia disponivel para cantar e monitorar a voz em tempo real. Nao e latencia zero; pode reduzir a cobertura de frequencias muito graves.");
    studioBtn.setTooltip("MODO STUDIO: processamento de maior qualidade/estabilidade, com maior latencia. Use para edicao e renderizacao.");
    liveBtn.onClick = [this] {
        const int nextQuality = liveBtn.getToggleState() ? 0 : 1;
        auto* q = proc.apvts.getParameter(ParamIDs::quality);
        q->beginChangeGesture();
        q->setValueNotifyingHost(q->convertTo0to1((float) nextQuality));
        q->endChangeGesture();
        liveBtn.setToggleState(nextQuality == 0, dontSendNotification);
        studioBtn.setToggleState(nextQuality == 1, dontSendNotification);
    };
    studioBtn.onClick = [this] {
        auto* q = proc.apvts.getParameter(ParamIDs::quality);
        q->beginChangeGesture();
        q->setValueNotifyingHost(q->convertTo0to1(1.0f));
        q->endChangeGesture();
        liveBtn.setToggleState(false, dontSendNotification);
        studioBtn.setToggleState(true, dontSendNotification);
    };
    liveBtn.setColour(TextButton::buttonOnColourId, MixAuraLookAndFeel::accent);
    studioBtn.setColour(TextButton::buttonOnColourId, MixAuraLookAndFeel::accent);
    addAndMakeVisible(liveBtn); addAndMakeVisible(studioBtn);
    modeHint.setText("LIVE = MENOR LATENCIA PARA CANTAR AO VIVO  |  STUDIO = QUALIDADE MAXIMA", dontSendNotification);
    modeHint.setJustificationType(Justification::centred);
    modeHint.setFont(Font(FontOptions(10.5f, Font::bold)));
    modeHint.setColour(Label::textColourId, MixAuraLookAndFeel::text.withAlpha(0.78f));
    addAndMakeVisible(modeHint);
    keyStatus.setJustificationType(Justification::centredLeft);
    keyStatus.setFont(Font(FontOptions(13.0f)));
    addAndMakeVisible(keyStatus);

    juce::String lastCategory;
    for (int i = 0; i < (int) mixaura::kPresets.size(); ++i) {
        const juce::String cat = mixaura::kPresets[(size_t) i].category;
        if (cat != lastCategory) { presetBox.addSectionHeading(cat.startsWith("Estilos") ? (cat == "Estilos" ? juce::String("Inspirados em estilos (nao oficiais)") : juce::String("Referencias BR (nao oficiais)")) : cat); lastCategory = cat; }
        presetBox.addItem(proc.getProgramName(i), i + 1);
    }
    presetBox.setSelectedId(proc.getCurrentProgram() + 1, dontSendNotification);
    presetBox.onChange = [this] { proc.setCurrentProgram(presetBox.getSelectedId() - 1); };
    licenseEmail.setTextToShowWhenEmpty("Gmail cadastrado na compra", Colour(0xff7f8b99));
    licenseEmail.setInputRestrictions(254, "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789@._+-");
    licenseKey.setTextToShowWhenEmpty("Chave de ativação SONIVEX", Colour(0xff7f8b99));
    licenseKey.setInputRestrictions(80, "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-");
    licenseEmail.setColour(TextEditor::backgroundColourId, Colour(0xff101820));
    licenseKey.setColour(TextEditor::backgroundColourId, Colour(0xff101820));
    addAndMakeVisible(licenseEmail);
    addAndMakeVisible(licenseKey);
    activateLicenseBtn.onClick = [this] {
        licenseStatus.setText("Validando sua licença com a SONIVEX...", dontSendNotification);
        startLicenseTask(true, licenseEmail.getText(), licenseKey.getText());
    };
    addAndMakeVisible(activateLicenseBtn);
    licenseStatus.setText("Informe o Gmail da compra e a chave recebida após a confirmação do pagamento.", dontSendNotification);
    licenseStatus.setJustificationType(Justification::centred);
    licenseStatus.setColour(Label::textColourId, Colour(0xffdfe6ee));
    addAndMakeVisible(licenseStatus);

    presetLabel.setText("Preset", dontSendNotification);
    presetLabel.setFont(Font(FontOptions(14.0f, Font::bold)));
    addAndMakeVisible(presetBox);
    addAndMakeVisible(presetLabel);

    inHist.fill(-1.0f);
    outHist.fill(-1.0f);
    setSize(900, 580);
    licenseTokenPresent = proc.hasStoredLicenseCredentials();
    setProcessingUiVisible(proc.isLicensed());
    lastLicenseUiState = proc.isLicensed();
    startupValidationWasRunning = proc.isLicenseValidationRunning();
    activateLicenseBtn.setEnabled(!startupValidationWasRunning);
    if (licenseTokenPresent && !proc.isLicensed() && !startupValidationWasRunning) {
        licenseStatus.setText("Verificando licença salva...", dontSendNotification);
        startLicenseTask(false);
    }

    dragonEye = ImageCache::getFromMemory(BinaryData::dragon_eye_png, BinaryData::dragon_eye_pngSize);
    nextBlinkMs = Time::getMillisecondCounterHiRes() + 2500.0;
    startTimerHz(60);
}

AutoTuneEditor::~AutoTuneEditor() {
    stopTimer();
    if (licenseThread.joinable()) licenseThread.join();
    setLookAndFeel(nullptr);
}

void AutoTuneEditor::setProcessingUiVisible(bool visible) {
    juce::Component* components[] = { &key.box, &key.label, &scale.box, &scale.label,
        &mode.box, &mode.label, &autoKey.box, &autoKey.label, &retune.slider, &retune.label,
        &humanize.slider, &humanize.label, &flex.slider, &flex.label, &vibrato.slider, &vibrato.label,
        &tracking.slider, &tracking.label, &amount.slider, &amount.label, &bypassBtn, &autoKeyBtn,
        &confirmScaleBtn, &liveBtn, &studioBtn, &modeHint, &keyStatus, &presetBox, &presetLabel };
    for (auto* component : components) component->setVisible(visible);
    for (auto& button : noteBtns) button.setVisible(visible);
    licenseEmail.setVisible(!visible);
    licenseKey.setVisible(!visible);
    activateLicenseBtn.setVisible(!visible);
    licenseStatus.setVisible(!visible);
}

void AutoTuneEditor::startLicenseTask(bool activate, const juce::String& gmail, const juce::String& activationKey) {
    if (licenseCheckRunning.exchange(true)) return;
    if (licenseThread.joinable()) licenseThread.join();
    licenseCheckFinished.store(false);
    licenseThread = std::thread([this, activate, gmail, activationKey] {
        juce::String message;
        if (activate) proc.activateLicense(gmail, activationKey, message);
        else proc.validateStoredLicense(message);
        {
            const std::lock_guard<std::mutex> lock(licenseMessageMutex);
            licenseMessage = message.toStdString();
        }
        licenseCheckFinished.store(true);
        licenseCheckRunning.store(false);
    });
}

void AutoTuneEditor::setupKnob(Knob& k, const String& id, const String& name) {
    k.slider.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);
    k.slider.setTextBoxStyle(Slider::TextBoxBelow, false, 74, 20);
    k.label.setText(name, dontSendNotification);
    k.label.setJustificationType(Justification::centred);
    k.label.setFont(Font(FontOptions(14.0f, Font::bold)));
    addAndMakeVisible(k.slider);
    addAndMakeVisible(k.label);
    k.att = std::make_unique<SliderAtt>(proc.apvts, id, k.slider);
}

void AutoTuneEditor::setupCombo(Combo& c, const String& id, const String& name) {
    auto* param = dynamic_cast<AudioParameterChoice*>(proc.apvts.getParameter(id));
    c.box.addItemList(param->choices, 1);
    c.label.setText(name, dontSendNotification);
    c.label.setFont(Font(FontOptions(14.0f, Font::bold)));
    addAndMakeVisible(c.box);
    addAndMakeVisible(c.label);
    c.att = std::make_unique<ComboAtt>(proc.apvts, id, c.box);
}

void AutoTuneEditor::resized() {
    auto placeCombo = [](Combo& c, int x, int y, int w) {
        c.label.setBounds(x, y, w, 18);
        c.box.setBounds(x, y + 20, w, 26);
    };
    auto placeKnob = [](Knob& k, int x, int y) {
        k.label.setBounds(x - 10, y, 120, 18);
        k.slider.setBounds(x, y + 18, 100, 96);
    };
    placeCombo(key, 24, 140, 96);
    placeCombo(scale, 128, 140, 110);
    placeCombo(mode, 24, 196, 96);
    autoKeyBtn.setBounds(128, 196, 110, 26);
    confirmScaleBtn.setBounds(128, 226, 110, 26);
    modeHint.setBounds(18, 252, 226, 16);
    liveBtn.setBounds(24, 270, 102, 28);
    studioBtn.setBounds(134, 270, 102, 28);
    placeKnob(retune, 26, 308);
    placeKnob(humanize, 134, 308);

    placeKnob(flex, 660, 130);
    placeKnob(vibrato, 660, 248);
    placeKnob(tracking, 660, 366);
    placeKnob(amount, 548, 130);
    amount.slider.setVisible(true);

    dialArea = { 330.0f, 130.0f, 210.0f, 210.0f };
    graphArea = { 250.0f, 360.0f, 395.0f, 120.0f };
    meterArea = { 790.0f, 130.0f, 90.0f, 350.0f };

    presetLabel.setBounds(660, 14, 60, 26);
    presetBox.setBounds(720, 14, 166, 26);
    licenseEmail.setBounds(270, 220, 360, 34);
    licenseKey.setBounds(270, 264, 360, 34);
    activateLicenseBtn.setBounds(360, 310, 180, 36);
    licenseStatus.setBounds(210, 360, 480, 44);

    keyStatus.setBounds(24, 432, 214, 20);


    bypassBtn.setBounds(20, 512, 90, 34);
    const int noteW = 54, noteX = 124;
    for (int i = 0; i < 12; ++i) noteBtns[(size_t) i].setBounds(noteX + i * (noteW + 4), 512, noteW, 34);
}

void AutoTuneEditor::paint(Graphics& g) {
    g.setGradientFill(ColourGradient(Colour(0xff121923), 0, 0, MixAuraLookAndFeel::background, 0, (float) getHeight(), false));
    g.fillAll();

    // Cabecalho / marca
    g.setColour(Colour(0xff0b1017));
    g.fillRect(0, 0, getWidth(), 112);
    g.setColour(MixAuraLookAndFeel::accent.withAlpha(0.6f));
    g.fillRect(0, 111, getWidth(), 1);
    g.setColour(MixAuraLookAndFeel::text);
    g.setFont(Font(FontOptions(34.0f, Font::bold | Font::italic)));
    g.drawText("MixAura", 24, 18, 220, 40, Justification::left);
    g.setColour(MixAuraLookAndFeel::accent);
    g.setFont(Font(FontOptions(20.0f, Font::bold | Font::italic)));
    g.drawText("AudioLab", 110, 56, 140, 26, Justification::left);
    g.setColour(MixAuraLookAndFeel::text.withAlpha(0.8f));
    g.setFont(Font(FontOptions(15.0f)));
    g.drawText("SONIVEX AUDIO LABS", 300, 14, 300, 20, Justification::centred);
    g.setFont(Font(FontOptions(40.0f, Font::bold | Font::italic)));
    g.setColour(MixAuraLookAndFeel::text);
    g.drawText("S-Autotune", 260, 32, 300, 46, Justification::right);
    g.setColour(MixAuraLookAndFeel::accent);
    g.drawText("PREMIUM", 568, 40, 160, 34, Justification::left);
    g.setColour(MixAuraLookAndFeel::text.withAlpha(0.7f));
    g.setFont(Font(FontOptions(11.0f)));
    g.drawText("C O R R E C A O   D E   A F I N A C A O   P R O F I S S I O N A L", 230, 80, 440, 16, Justification::centred);

    // Paineis
    g.setColour(MixAuraLookAndFeel::panel);
    g.fillRoundedRectangle(14.0f, 128.0f, 234.0f, 364.0f, 8.0f);
    g.fillRoundedRectangle(782.0f, 124.0f, 104.0f, 368.0f, 8.0f);
    g.fillRoundedRectangle(10.0f, 502.0f, 880.0f, 54.0f, 8.0f);

    drawTargetDial(g, dialArea);
    drawGraph(g, graphArea);
    drawMeters(g, meterArea);
    if (!proc.isLicensed()) {
        g.setColour(Colour(0xff080b10).withAlpha(0.98f));
        g.fillRoundedRectangle(150.0f, 150.0f, 600.0f, 300.0f, 14.0f);
        g.setColour(MixAuraLookAndFeel::accent);
        g.drawRoundedRectangle(150.0f, 150.0f, 600.0f, 300.0f, 14.0f, 1.5f);
        g.setColour(MixAuraLookAndFeel::text);
        g.setFont(Font(FontOptions(25.0f, Font::bold)));
        g.drawText("S-AUTOTUNE PREMIUM", 180, 170, 540, 36, Justification::centred);
        g.setFont(Font(FontOptions(13.0f)));
        g.drawText("Entre com o Gmail da compra e a chave de ativação SONIVEX.", 180, 198, 540, 20, Justification::centred);
        g.setColour(Colour(0xfff2b84b));
        g.drawText("O processamento de áudio é liberado após a validação da licença.", 180, 414, 540, 18, Justification::centred);
    }

}

void AutoTuneEditor::drawTargetDial(Graphics& g, Rectangle<float> a) {
    const auto& t = proc.engine.telemetry;
    const auto c = a.getCentre();
    const float r = a.getWidth() * 0.5f;
    const bool voiced = t.voiced.load();
    const float target = t.targetMidi.load();
    const float cents = voiced && target >= 0 ? (t.inputMidi.load() - target) * 100.0f : 0.0f;

    g.setColour(Colour(0xff0a0f15));
    g.fillEllipse(a);
    g.setColour(Colour(0xff1f2a37));
    g.drawEllipse(a.reduced(2), 2.0f);

    // Chama circular interna: contida no mostrador, atras das marcas e textos.
    // A animacao e continua, lenta e deterministica; nao usa imagens ou alocacoes por frame.
    drawDragonEye(g, a);

    // Escala de desvio: -50 .. +50 cents
    const float a0 = -2.4f, a1 = 2.4f;
    for (int i = 0; i <= 40; ++i) {
        const float ang = a0 + (a1 - a0) * i / 40.0f;
        const float v = -50.0f + i * 2.5f;
        const bool lit = voiced && ((cents >= 0 && v >= 0 && v <= cents) || (cents < 0 && v <= 0 && v >= cents));
        g.setColour(lit ? MixAuraLookAndFeel::accent : Colour(0xff1c2733));
        Line<float> tick(c.getPointOnCircumference(r - 22, ang), c.getPointOnCircumference(r - 8, ang));
        g.drawLine(tick, i == 20 ? 3.0f : 2.0f);
    }

    String name = "--";
    if (target >= 0) name = String(mixaura::kNoteNames[((int) target) % 12]).upToFirstOccurrenceOf("/", false, false) + String((int) target / 12 - 1);
    g.setColour(target >= 0 ? MixAuraLookAndFeel::accent : MixAuraLookAndFeel::text.withAlpha(0.3f));
    g.setFont(Font(FontOptions(52.0f, Font::bold)));
    g.drawText(name, a.withSizeKeepingCentre(r * 1.6f, 60.0f).translated(0, -8), Justification::centred);
    g.setColour(MixAuraLookAndFeel::text.withAlpha(0.8f));
    g.setFont(Font(FontOptions(14.0f)));
    g.drawText(voiced ? String(cents, 1) + " cents" : "Target", a.withSizeKeepingCentre(r, 20.0f).translated(0, 36), Justification::centred);
    if (voiced) {
        const float in = t.inputMidi.load();
        const int n = (int) std::lround(in);
        const String detected = String(mixaura::kNoteNames[((n % 12) + 12) % 12]).upToFirstOccurrenceOf("/", false, false) + String(n / 12 - 1);
        g.setColour(MixAuraLookAndFeel::text.withAlpha(0.55f));
        g.setFont(Font(FontOptions(12.0f)));
        g.drawText("Detectada: " + detected + "  ->  Corrigida", a.withSizeKeepingCentre(r * 1.6f, 16.0f).translated(0, 58), Justification::centred);
    }
}

void AutoTuneEditor::drawCircularFlameOverlay(Graphics& g, Rectangle<float> a) {
    const auto centre = a.getCentre();
    const float radius = a.getWidth() * 0.405f;
    const double seconds = Time::getMillisecondCounterHiRes() * 0.001;
    const float phase = (float) seconds * 0.62f; // movimento lento, continuo e atualizado a 60 Hz

    Graphics::ScopedSaveState state(g);
    g.reduceClipRegion(a.toNearestInt());

    // Halo interno muito discreto, sem invadir a area central de leitura da nota.
    g.setColour(Colour(0xffff7628).withAlpha(0.045f));
    g.drawEllipse(centre.x - radius - 5.0f, centre.y - radius - 5.0f,
                  (radius + 5.0f) * 2.0f, (radius + 5.0f) * 2.0f, 7.0f);

    // Tres contornos organicos sobrepostos. As ondas combinadas evitam pulsacao mecanica.
    const int samples = 144;
    for (int layer = 0; layer < 3; ++layer) {
        Path flame;
        const float layerPhase = phase * (0.88f + 0.11f * (float) layer) + (float) layer * 1.73f;
        const float baseRadius = radius + (float) layer * 2.0f;
        const float amplitude = 2.2f + (float) layer * 1.25f;
        for (int i = 0; i <= samples; ++i) {
            const float u = (float) i / (float) samples;
            const float angle = MathConstants<float>::twoPi * u;
            const float drift = angle - layerPhase;
            // Harmônicos com velocidades distintas: evitam repetição regular de um aro senoidal.
            const float broad = std::sin(drift * 5.0f + 0.42f * std::sin(drift * 2.0f - layerPhase * 0.21f));
            const float tongues = std::sin(drift * 11.0f + 0.72f * std::sin(drift * 3.0f + layerPhase * 0.31f));
            const float fine = std::sin(drift * 19.0f - 0.63f * std::sin(drift * 7.0f - layerPhase * 0.17f));
            const float slow = std::sin(drift * 2.0f - layerPhase * 0.43f);
            const float asymmetry = std::sin(angle * 1.7f + layerPhase * 0.13f);
            const float height = amplitude * (0.48f + 0.23f * broad + 0.16f * tongues
                                                + 0.08f * fine + 0.05f * slow + 0.035f * asymmetry);
            const float r = baseRadius + height;
            const auto point = centre.getPointOnCircumference(r, angle);
            if (i == 0) flame.startNewSubPath(point); else flame.lineTo(point);
        }
        const Colour colours[] = { Colour(0xffffc36b), Colour(0xffff8738), Colour(0xffe64b20) };
        const float alpha[] = { 0.16f, 0.105f, 0.075f };
        g.setColour(colours[layer].withAlpha(alpha[layer]));
        g.strokePath(flame, PathStrokeType(layer == 0 ? 1.35f : 1.8f,
                                           PathStrokeType::curved, PathStrokeType::rounded));
    }

    // Pequenas linguas de chama voltadas para dentro, com movimento suave ao longo do aro.
    for (int i = 0; i < 36; ++i) {
        const float baseAngle = MathConstants<float>::twoPi * (float) i / 36.0f;
        const float angle = baseAngle + phase * 0.22f;
        const float modulation = 0.5f + 0.5f * std::sin(baseAngle * 5.0f - phase * 0.73f)
                                      * std::sin(baseAngle * 3.0f + phase * 0.29f);
        const float length = 2.0f + 3.2f * modulation;
        const auto root = centre.getPointOnCircumference(radius - 1.0f, angle);
        const auto tip = centre.getPointOnCircumference(radius - length, angle + 0.012f * std::sin(phase + i));
        g.setColour(Colour(0xffffa34b).withAlpha(0.055f + 0.045f * modulation));
        g.drawLine(root.x, root.y, tip.x, tip.y, 1.15f);
    }
}

void AutoTuneEditor::drawGraph(Graphics& g, Rectangle<float> a) {
    g.setColour(Colour(0xff0a0f15));
    g.fillRoundedRectangle(a, 6.0f);

    float centre = 0.0f;
    int count = 0;
    for (float v : outHist) if (v > 0) { centre += v; ++count; }
    if (count == 0) {
        g.setColour(Colour(0xff17212c));
        for (int i = 0; i <= 6; ++i) {
            const float y = a.getY() + a.getHeight() * (float) i / 6.0f;
            g.drawHorizontalLine((int) y, a.getX(), a.getRight());
        }
        g.setColour(MixAuraLookAndFeel::text.withAlpha(0.48f));
        g.setFont(Font(FontOptions(11.0f)));
        g.drawText("DETETOR DE NOTAS  |  aguardando sinal", a.reduced(8).removeFromTop(16), Justification::left);
        return;
    }
    centre /= (float) count;
    const float range = 6.0f; // +-6 semitons
    auto yFor = [&](float m) { return jlimit(a.getY(), a.getBottom(), a.getCentreY() - (m - centre) / range * a.getHeight() * 0.5f); };

    g.setColour(Colour(0xff17212c).withAlpha(0.9f));
    for (int semitone = -5; semitone <= 5; ++semitone)
        g.drawHorizontalLine((int) yFor(std::round(centre) + semitone), a.getX(), a.getRight());

    auto drawLine = [&](const std::array<float, kHistory>& h, Colour col, float th) {
        Path path;
        bool started = false;
        for (int i = 0; i < kHistory; ++i) {
            const float v = h[(size_t) ((histPos + i) % kHistory)];
            const float x = a.getX() + a.getWidth() * i / (float) (kHistory - 1);
            if (v <= 0) { started = false; continue; }
            if (!started) { path.startNewSubPath(x, yFor(v)); started = true; }
            else path.lineTo(x, yFor(v));
        }
        g.setColour(col.withAlpha(0.18f));
        g.strokePath(path, PathStrokeType(th * 3.2f, PathStrokeType::curved, PathStrokeType::rounded));
        g.setColour(col);
        g.strokePath(path, PathStrokeType(th, PathStrokeType::curved, PathStrokeType::rounded));
    };
    drawLine(inHist, Colour(0xff8b98a7), 1.35f);
    drawLine(outHist, MixAuraLookAndFeel::accent, 2.15f);
    g.setColour(MixAuraLookAndFeel::text.withAlpha(0.72f));
    g.setFont(Font(FontOptions(11.0f)));
    g.drawText("CINZA: VOZ ORIGINAL     AZUL: AFINAÇÃO CORRIGIDA", a.reduced(7).removeFromTop(15), Justification::left);
}

void AutoTuneEditor::drawMeters(Graphics& g, Rectangle<float> a) {
    // Medicao em dBFS: 0 dBFS e o teto digital; acima disso e sobrecarga real,
    // nao uma escala visual arbitraria. Os valores recebidos sao picos lineares.
    auto toDb = [](float v) {
        return v > 1.0e-6f ? 20.0f * std::log10(v) : -120.0f;
    };
    auto bar = [&](Rectangle<float> r, float level, const String& label) {
        const float db = toDb(level);
        const float norm = jlimit(0.0f, 1.0f, (db + 60.0f) / 60.0f);
        const bool over = level > 1.0f;
        g.setColour(Colour(0xff080d13));
        g.fillRoundedRectangle(r, 2.0f);
        auto fill = r.withTop(r.getBottom() - r.getHeight() * norm);
        g.setColour(over ? Colour(0xffff3b30) : (db > -6.0f ? Colour(0xffffb347) : MixAuraLookAndFeel::accent));
        g.fillRoundedRectangle(fill, 2.0f);

        // Marcador de 0 dBFS: a barra nao esconde que um pico passou do teto.
        const float zeroY = r.getY() + r.getHeight() * (1.0f - 1.0f);
        g.setColour(Colour(0xffff5a52).withAlpha(0.9f));
        g.drawHorizontalLine((int) zeroY, r.getX() - 2.0f, r.getRight() + 2.0f);

        g.setColour(MixAuraLookAndFeel::text.withAlpha(0.86f));
        g.setFont(Font(FontOptions(10.5f, Font::bold)));
        g.drawText(label, r.withY(r.getBottom() + 2.0f).withHeight(13.0f), Justification::centred);
        g.setFont(Font(FontOptions(9.5f)));
        g.setColour(over ? Colour(0xffff5a52) : MixAuraLookAndFeel::text.withAlpha(0.72f));
        const String value = level <= 1.0e-6f ? String("-inf dBFS")
                                              : String(db, 1) + " dBFS";
        g.drawText(value, r.withY(r.getBottom() + 15.0f).withHeight(12.0f), Justification::centred);
        if (over) {
            g.setColour(Colour(0xffff3b30));
            g.fillEllipse(r.getCentreX() - 2.5f, r.getY() - 7.0f, 5.0f, 5.0f);
        }
    };

    auto area = a.withTrimmedBottom(30.0f);
    auto inRect = area.removeFromLeft(30.0f).reduced(3.0f, 0.0f);
    area.removeFromLeft(7.0f);
    auto outRect = area.removeFromLeft(30.0f).reduced(3.0f, 0.0f);
    bar(inRect, meterIn, "IN");
    bar(outRect, meterOut, "OUT");

    g.setColour(MixAuraLookAndFeel::text.withAlpha(0.52f));
    g.setFont(Font(FontOptions(9.0f)));
    for (int db : { 0, -12, -24, -36, -48, -60 }) {
        const float norm = (float) (db + 60) / 60.0f;
        const float y = a.getY() + (a.getHeight() - 30.0f) * (1.0f - norm);
        g.drawText(String(db), (int) outRect.getRight() + 5, (int) y - 5, 28, 10, Justification::left);
    }
}

// Piscada natural: fechamento rapido, abertura mais lenta (ease), intervalos aleatorios
// de 3,2 a 7,5 s e piscada dupla ocasional. Retorna a abertura 0 (fechado) .. 1 (aberto).
float AutoTuneEditor::updateBlink(double now) {
    if (blinkStartMs < 0.0 && now >= nextBlinkMs) {
        blinkStartMs = now;
        blinkCloseMs = 90.0f + blinkRng.nextFloat() * 40.0f;
        blinkOpenMs = 170.0f + blinkRng.nextFloat() * 90.0f;
    }
    if (blinkStartMs < 0.0) return 1.0f; // olho parado e aberto entre piscadas
    const float t = (float) (now - blinkStartMs);
    float open;
    if (t < blinkCloseMs) {
        const float u = t / blinkCloseMs;
        open = 1.0f - u * u * (3.0f - 2.0f * u);
    } else if (t < blinkCloseMs + 40.0f) {
        open = 0.0f;
    } else if (t < blinkCloseMs + 40.0f + blinkOpenMs) {
        const float u = (t - blinkCloseMs - 40.0f) / blinkOpenMs;
        open = 1.0f - std::pow(1.0f - u, 3.0f);
    } else {
        blinkStartMs = -1.0;
        if (!pendingDoubleBlink && blinkRng.nextFloat() < 0.15f) {
            pendingDoubleBlink = true;
            nextBlinkMs = now + 150.0 + blinkRng.nextFloat() * 120.0;
        } else {
            pendingDoubleBlink = false;
            nextBlinkMs = now + 3500.0 + blinkRng.nextFloat() * 4500.0;
        }
        open = 1.0f;
    }
    return jlimit(0.0f, 1.0f, open);
}

// Piscada anatomica de reptil. A imagem e recortada num quadrado em torno do olho (sem
// esticar/deformar a iris). As palpebras sao a PROPRIA pele escamosa acima/abaixo da
// abertura, que desliza junto com a borda da palpebra e se encontra um pouco abaixo do
// centro (a inferior sobe menos que a superior desce). Nao ha camada escura, pelicula,
// reflexo artificial nem compressao do globo. A iris/pupila fica intacta por baixo e e
// revelada de novo na abertura.
void AutoTuneEditor::drawDragonEye(Graphics& g, Rectangle<float> a) {
    if (!dragonEye.isValid()) { drawCircularFlameOverlay(g, a); return; }
    const double now = Time::getMillisecondCounterHiRes();
    const float open = updateBlink(now);
    const float closure = 1.0f - open;

    // Micro-movimento do olhar: alvo novo a cada 1.5-4 s, deslocamento maximo ~0.5% do diametro.
    if (now >= nextGazeMs) {
        gazeTX = (blinkRng.nextFloat() - 0.5f) * 0.010f;
        gazeTY = (blinkRng.nextFloat() - 0.5f) * 0.005f;
        nextGazeMs = now + 1500.0 + blinkRng.nextFloat() * 2500.0;
    }
    gazeX += (gazeTX - gazeX) * 0.05f;
    gazeY += (gazeTY - gazeY) * 0.05f;

    // Recorte quadrado centrado no olho da arte (proporcoes da imagem 1672x941).
    const int iw = dragonEye.getWidth(), ih = dragonEye.getHeight();
    const int side = jmin(ih - 2, (int) (iw * 0.54f));
    const Rectangle<int> src((int) (iw * 0.488f) - side / 2, jmax(0, (int) (ih * 0.50f) - side / 2), side, side);
    auto drawCrop = [&](Rectangle<float> dst) {
        g.drawImage(dragonEye, (int) dst.getX(), (int) dst.getY(), (int) dst.getWidth(), (int) dst.getHeight(),
                    src.getX(), src.getY(), src.getWidth(), src.getHeight());
    };

    const float W = a.getWidth();
    const auto c = a.getCentre();
    const float rx = W * 0.41f, ry = W * 0.225f;
    auto f = [](float u) { return std::pow(jmax(0.0f, 1.0f - u * u), 0.75f); }; // amendoa
    auto yTop = [&](float x) { return c.y - ry * f((x - c.x) / rx); };
    auto yBot = [&](float x) { return c.y + ry * f((x - c.x) / rx); };
    auto yMeet = [&](float x) { return c.y + 0.20f * ry * f((x - c.x) / rx); };

    Graphics::ScopedSaveState state(g);
    Path circle; circle.addEllipse(a);
    g.reduceClipRegion(circle);
    drawCrop(a); // arte intacta (olho aberto)

    Path aperture;
    constexpr int N = 40;
    for (int i = 0; i <= N; ++i) { const float x = c.x - rx + 2 * rx * i / N; i ? aperture.lineTo(x, yTop(x)) : aperture.startNewSubPath(x, yTop(x)); }
    for (int i = N; i >= 0; --i) { const float x = c.x - rx + 2 * rx * i / N; aperture.lineTo(x, yBot(x)); }
    aperture.closeSubPath();

    // Globo: somente translacao minima (olhar), nunca escala.
    if (std::abs(gazeX) + std::abs(gazeY) > 1e-5f) {
        Graphics::ScopedSaveState s2(g);
        g.reduceClipRegion(aperture);
        drawCrop(a.translated(gazeX * W, gazeY * W));
    }
    // Brasa viva na iris: pulsacao lenta e irregular, muito sutil.
    {
        Graphics::ScopedSaveState s3(g);
        g.reduceClipRegion(aperture);
        const float pulse = 0.5f + 0.5f * std::sin((float) now * 0.0021f) * std::sin((float) now * 0.00073f + 1.3f);
        g.setGradientFill(ColourGradient(Colour(0xffff8a2a).withAlpha(0.05f + 0.07f * pulse), c.x, c.y, Colours::transparentBlack, c.x + rx * 0.7f, c.y, true));
        g.fillPath(aperture);
    }
    if (closure < 0.002f) return;

    auto edgeU = [&](float x) { return yTop(x) + closure * (yMeet(x) - yTop(x)); };
    auto edgeL = [&](float x) { return yBot(x) + closure * (yMeet(x) - yBot(x)); };
    Path upper, lower, rimU, rimL;
    for (int i = 0; i <= N; ++i) { const float x = c.x - rx + 2 * rx * i / N; i ? upper.lineTo(x, yTop(x) - 1.0f) : upper.startNewSubPath(x, yTop(x) - 1.0f); }
    for (int i = N; i >= 0; --i) { const float x = c.x - rx + 2 * rx * i / N; upper.lineTo(x, edgeU(x)); i == N ? rimU.startNewSubPath(x, edgeU(x)) : rimU.lineTo(x, edgeU(x)); }
    upper.closeSubPath();
    for (int i = 0; i <= N; ++i) { const float x = c.x - rx + 2 * rx * i / N; i ? lower.lineTo(x, yBot(x) + 1.0f) : lower.startNewSubPath(x, yBot(x) + 1.0f); }
    for (int i = N; i >= 0; --i) { const float x = c.x - rx + 2 * rx * i / N; lower.lineTo(x, edgeL(x)); i == N ? rimL.startNewSubPath(x, edgeL(x)) : rimL.lineTo(x, edgeL(x)); }
    lower.closeSubPath();

    // Sombra de contato da palpebra sobre o globo (fina, acompanha a borda).
    {
        Graphics::ScopedSaveState s4(g);
        g.reduceClipRegion(aperture);
        const float band = ry * 0.10f;
        g.setColour(Colours::black.withAlpha(0.30f * jmin(1.0f, closure * 4.0f)));
        g.strokePath(rimU, PathStrokeType(band, PathStrokeType::curved, PathStrokeType::rounded), AffineTransform::translation(0, band * 0.5f));
    }
    // Palpebra superior: pele escamosa de cima deslizando junto com a borda.
    const float travelU = closure * (yMeet(c.x) - yTop(c.x));
    const float travelL = closure * (yBot(c.x) - yMeet(c.x));
    { Graphics::ScopedSaveState s5(g); g.reduceClipRegion(upper); drawCrop(a.translated(0, travelU)); }
    { Graphics::ScopedSaveState s6(g); g.reduceClipRegion(lower); drawCrop(a.translated(0, -travelL)); }
    // Margem das palpebras: linha escura organica + leve brilho quente na pele.
    const float k = jmin(1.0f, closure * 5.0f);
    g.setColour(Colour(0xff160604).withAlpha(0.85f * k));
    g.strokePath(rimU, PathStrokeType(1.8f, PathStrokeType::curved, PathStrokeType::rounded));
    g.strokePath(rimL, PathStrokeType(1.4f, PathStrokeType::curved, PathStrokeType::rounded));
    g.setColour(Colour(0xffff7a3a).withAlpha(0.14f * k));
    g.strokePath(rimU, PathStrokeType(0.8f), AffineTransform::translation(0, -1.6f));
}

void AutoTuneEditor::timerCallback() {
    if (licenseCheckFinished.exchange(false)) {
        std::string message;
        {
            const std::lock_guard<std::mutex> lock(licenseMessageMutex);
            message = licenseMessage;
        }
        licenseTokenPresent = proc.hasStoredLicenseCredentials();
        lastLicenseUiState = proc.isLicensed();
        setProcessingUiVisible(lastLicenseUiState);
        licenseStatus.setText(juce::String::fromUTF8(message.c_str()), dontSendNotification);
        lastLicenseCheckMs = (uint64_t) juce::Time::getMillisecondCounterHiRes();
    }

    const bool startupRunning = proc.isLicenseValidationRunning();
    if (startupValidationWasRunning && !startupRunning) {
        startupValidationWasRunning = false;
        if (!proc.isLicensed())
            licenseStatus.setText("Não foi possível validar a licença salva. Confira a conexão ou informe a chave.", dontSendNotification);
    }
    activateLicenseBtn.setEnabled(!startupRunning && !licenseCheckRunning.load());

    const auto nowMs = (uint64_t) juce::Time::getMillisecondCounterHiRes();
    const bool currentlyLicensed = proc.isLicensed();
    if (currentlyLicensed != lastLicenseUiState) {
        lastLicenseUiState = currentlyLicensed;
        setProcessingUiVisible(currentlyLicensed);
        if (currentlyLicensed) {
            licenseStatus.setText("Licença SONIVEX validada.", dontSendNotification);
            lastLicenseCheckMs = nowMs;
        }
    }
    if (proc.isLicensed() && licenseTokenPresent && !licenseCheckRunning.load()
        && nowMs - lastLicenseCheckMs >= 30ULL * 60ULL * 1000ULL) {
        startLicenseTask(false);
    }

    if (!proc.isLicensed()) { repaint(); return; }
    const int activeQuality = (int) proc.apvts.getRawParameterValue(ParamIDs::quality)->load();
    liveBtn.setToggleState(activeQuality == 0, dontSendNotification);
    studioBtn.setToggleState(activeQuality == 1, dontSendNotification);
    liveBtn.setButtonText(activeQuality == 0 ? "LIVE  •  ATIVO" : "LIVE  •  DESLIGADO");
    studioBtn.setButtonText(activeQuality == 1 ? "STUDIO  •  ATIVO" : "STUDIO");
    modeHint.setText(activeQuality == 0
        ? "LIVE ATIVO: menor latencia para cantar/monitorar ao vivo (nao e zero latencia)"
        : "STUDIO ATIVO: processamento de maior qualidade, com latencia maior",
        dontSendNotification);
    const auto& t = proc.engine.telemetry;
    const bool voiced = t.voiced.load();
    inHist[(size_t) histPos] = voiced ? t.inputMidi.load() : -1.0f;
    outHist[(size_t) histPos] = voiced ? t.outputMidi.load() : -1.0f;
    histPos = (histPos + 1) % kHistory;
    meterIn = jmax(t.inLevel.load(), meterIn * 0.85f);
    meterOut = jmax(t.outLevel.load(), meterOut * 0.85f);

    // Destaca as notas que estao realmente ativas (escala x notas habilitadas x Auto-Key).
    const int mask = t.activeMask.load();
    if (mask != lastMask) {
        lastMask = mask;
        for (int i = 0; i < 12; ++i)
            noteBtns[(size_t) i].setColour(TextButton::buttonOnColourId,
                ((mask >> i) & 1) ? MixAuraLookAndFeel::accent : MixAuraLookAndFeel::accent.withAlpha(0.3f));
    }

    const int autoMode = (int) proc.apvts.getRawParameterValue(ParamIDs::autoKey)->load();
    autoKeyBtn.setToggleState(autoMode != 0, dontSendNotification);
    String status;
    if (autoMode == 0) status = "Auto-Key desligado";
    else if (t.keyConfirmed.load()) {
        const int detectedKey = t.detectedKey.load();
        const int detectedScale = t.detectedMinor.load() ? 2 : 1;
        if (detectedKey != lastSyncedKey || detectedScale != lastSyncedScale) {
            if (proc.syncDetectedKeySelection()) {
                lastSyncedKey = detectedKey; lastSyncedScale = detectedScale;
                auto* confirmed = proc.apvts.getParameter(ParamIDs::scaleConfirmed);
                confirmed->beginChangeGesture(); confirmed->setValueNotifyingHost(0.0f); confirmed->endChangeGesture();
            }
        }
        const bool confirmed = proc.apvts.getRawParameterValue(ParamIDs::scaleConfirmed)->load() > 0.5f;
        status = String("Detectado: ") + mixaura::kNoteNames[detectedKey] + (t.detectedMinor.load() ? " menor" : " maior")
               + (confirmed ? "  |  Escala confirmada" : "  |  confirme a escala");
        confirmScaleBtn.setEnabled(!confirmed);
    } else {
        status = "Analisando... " + String(t.keyEvidence.load(), 1) + " s de evidencia";
        confirmScaleBtn.setEnabled(false);
    }
    keyStatus.setText(status, dontSendNotification);
    if (autoMode == 0) confirmScaleBtn.setEnabled(false);

    if (proc.getCurrentProgram() != lastPreset) {
        lastPreset = proc.getCurrentProgram();
        presetBox.setSelectedId(lastPreset + 1, dontSendNotification);
    }

    repaint(dialArea.toNearestInt().expanded(4));
    repaint(graphArea.toNearestInt().expanded(4));
    repaint(meterArea.toNearestInt().expanded(4));
}
