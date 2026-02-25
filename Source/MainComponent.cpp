#include "MainComponent.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <thread>

MainComponent::MainComponent()
{
    setSize(1320, 950);

    transportState.bpm = 120.0;
    transportState.playing = false;
    transportState.countIn = false;
    transportState.beatAnchor = 0.0;
    transportState.startTimeMsUtc = juce::Time::currentTimeMillis();

#if COOP_HAS_ABLETON_LINK
    linkSession = std::make_unique<ableton::Link>(transportState.bpm);
    linkSession->enable(false);
    linkSession->enableStartStopSync(false);
#endif

    headerLabel.setText("Split Co-IDE", juce::dontSendNotification);
    headerLabel.setJustificationType(juce::Justification::centredLeft);
    headerLabel.setFont(juce::Font(juce::FontOptions("Helvetica Neue", 20.0f, juce::Font::bold)));
    addAndMakeVisible(headerLabel);

    endpointLabel.setText("Bridge", juce::dontSendNotification);
    endpointLabel.setJustificationType(juce::Justification::centredRight);
    addAndMakeVisible(endpointLabel);

    endpointEditor.setText(
        "https://script.google.com/macros/s/AKfycbz6wYfCGM65QQMXKapYe_Kc1WC5CnfxrriAq_bLuJkLyn-xl1y1DKLzZC8kUJqb5uUY/exec");
    endpointEditor.setTextToShowWhenEmpty("https://script.google.com/macros/s/.../exec", juce::Colours::grey);
    endpointEditor.applyColourToAllText(juce::Colours::black);
    addAndMakeVisible(endpointEditor);

    playerSelector.addItem("Player A", 1);
    playerSelector.addItem("Player B", 2);
    playerSelector.setSelectedId(1);
    addAndMakeVisible(playerSelector);

    localViewSelector.addItem("Mine", 1);
    localViewSelector.addItem("Remote", 2);
    localViewSelector.setSelectedId(1);
    addAndMakeVisible(localViewSelector);

    connectButton.setButtonText("Sync");
    connectButton.onClick = [this]
    {
        connected = !connected;
        connectButton.setButtonText(connected ? "Unsync" : "Sync");
        statusLabel.setText(connected ? "Connected - syncing every 0.9s" : "Disconnected", juce::dontSendNotification);
        statusLabel.setColour(juce::Label::textColourId,
                              connected ? juce::Colour::fromRGB(138, 217, 174) : juce::Colour::fromRGB(150, 158, 168));

        if (connected)
        {
            sharedDirty = false;
            localDirty = false;
            chatDirty = false;
            transportDirty = false;
            triggerSync();
        }
    };
    addAndMakeVisible(connectButton);

    highlightToggleButton.setButtonText("Live Hi On");
    highlightToggleButton.onClick = [this]
    {
        showExecutionHighlights = !showExecutionHighlights;
        highlightToggleButton.setButtonText(showExecutionHighlights ? "Live Hi On" : "Live Hi Off");
        repaint();
    };
    addAndMakeVisible(highlightToggleButton);

    transportLabel.setText("Transport", juce::dontSendNotification);
    transportLabel.setJustificationType(juce::Justification::centredRight);
    addAndMakeVisible(transportLabel);

    bpmSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    bpmSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 60, 20);
    bpmSlider.setRange(20.0, 300.0, 0.1);
    bpmSlider.setValue(120.0);
    bpmSlider.onValueChange = [this] { syncTransportFromUi(true); };
    addAndMakeVisible(bpmSlider);

    playButton.setButtonText("Play");
    playButton.setClickingTogglesState(true);
    playButton.onClick = [this] { syncTransportFromUi(true); };
    addAndMakeVisible(playButton);

    countInButton.setButtonText("Count-In");
    countInButton.setClickingTogglesState(true);
    countInButton.onClick = [this] { syncTransportFromUi(true); };
    addAndMakeVisible(countInButton);

    linkEnableButton.setButtonText("Link On");
    linkEnableButton.setClickingTogglesState(true);
    linkEnableButton.onClick = [this]
    {
#if COOP_HAS_ABLETON_LINK
        if (linkSession != nullptr)
        {
            linkSession->enable(linkEnableButton.getToggleState());
            linkEnableButton.setButtonText(linkEnableButton.getToggleState() ? "Link On" : "Link Off");
        }
#endif
    };
    addAndMakeVisible(linkEnableButton);

    linkStartStopButton.setButtonText("Start/Stop Sync On");
    linkStartStopButton.setClickingTogglesState(true);
    linkStartStopButton.onClick = [this]
    {
#if COOP_HAS_ABLETON_LINK
        if (linkSession != nullptr)
        {
            linkSession->enableStartStopSync(linkStartStopButton.getToggleState());
            linkStartStopButton.setButtonText(linkStartStopButton.getToggleState() ? "Start/Stop Sync On"
                                                                                    : "Start/Stop Sync Off");
        }
#endif
    };
    addAndMakeVisible(linkStartStopButton);

    clockLabel.setText("Beat 0.000", juce::dontSendNotification);
    clockLabel.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(clockLabel);

    linkStatusLabel.setText("Link status: init", juce::dontSendNotification);
    linkStatusLabel.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(linkStatusLabel);

    evalTargetLabel.setText("Eval target: Shared pane", juce::dontSendNotification);
    evalTargetLabel.setJustificationType(juce::Justification::centredLeft);
    evalTargetLabel.setColour(juce::Label::textColourId, juce::Colour::fromRGB(255, 220, 120));
    addAndMakeVisible(evalTargetLabel);

    nesLabel.setText("Mega Drive", juce::dontSendNotification);
    nesLabel.setJustificationType(juce::Justification::centredRight);
    addAndMakeVisible(nesLabel);

    pulse1DutyBox.addItem("FM Alg 1", 1);
    pulse1DutyBox.addItem("FM Alg 2", 2);
    pulse1DutyBox.addItem("FM Alg 3", 3);
    pulse1DutyBox.addItem("FM Alg 4", 4);
    pulse1DutyBox.setSelectedId(1);
    pulse1DutyBox.onChange = [this] { pulse1DutyIndex.store(pulse1DutyBox.getSelectedId() - 1); };
    addAndMakeVisible(pulse1DutyBox);

    pulse2DutyBox.addItem("Op Ratio A", 1);
    pulse2DutyBox.addItem("Op Ratio B", 2);
    pulse2DutyBox.addItem("Op Ratio C", 3);
    pulse2DutyBox.addItem("Op Ratio D", 4);
    pulse2DutyBox.setSelectedId(2);
    pulse2DutyBox.onChange = [this] { pulse2DutyIndex.store(pulse2DutyBox.getSelectedId() - 1); };
    addAndMakeVisible(pulse2DutyBox);

    noiseModeButton.setButtonText("PSG White");
    noiseModeButton.setClickingTogglesState(true);
    noiseModeButton.onClick = [this]
    {
        const bool shortMode = noiseModeButton.getToggleState();
        noiseShortMode.store(shortMode);
        noiseModeButton.setButtonText(shortMode ? "PSG Periodic" : "PSG White");
    };
    addAndMakeVisible(noiseModeButton);

    noiseFreqSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    noiseFreqSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 60, 18);
    noiseFreqSlider.setRange(800.0, 12000.0, 1.0);
    noiseFreqSlider.setValue(7000.0);
    noiseFreqSlider.onValueChange = [this] { noiseFrequencyParam.store(noiseFreqSlider.getValue()); };
    addAndMakeVisible(noiseFreqSlider);

    envDecaySlider.setSliderStyle(juce::Slider::LinearHorizontal);
    envDecaySlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 60, 18);
    envDecaySlider.setRange(0.9965, 0.99995, 0.00005);
    envDecaySlider.setValue(0.99985);
    envDecaySlider.onValueChange = [this] { envDecayParam.store(envDecaySlider.getValue()); };
    addAndMakeVisible(envDecaySlider);

    vibratoDepthSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    vibratoDepthSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 60, 18);
    vibratoDepthSlider.setRange(0.0, 1.5, 0.01);
    vibratoDepthSlider.setValue(0.0);
    vibratoDepthSlider.onValueChange = [this] { vibratoDepthSemitones.store(vibratoDepthSlider.getValue()); };
    addAndMakeVisible(vibratoDepthSlider);

    vibratoRateSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    vibratoRateSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 60, 18);
    vibratoRateSlider.setRange(0.1, 12.0, 0.1);
    vibratoRateSlider.setValue(5.0);
    vibratoRateSlider.onValueChange = [this] { vibratoRateHz.store(vibratoRateSlider.getValue()); };
    addAndMakeVisible(vibratoRateSlider);

    sweepSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    sweepSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 60, 18);
    sweepSlider.setRange(-12.0, 12.0, 0.1);
    sweepSlider.setValue(0.0);
    sweepSlider.onValueChange = [this] { sweepSemitones.store(sweepSlider.getValue()); };
    addAndMakeVisible(sweepSlider);

    auto setupDrumSlider = [this] (juce::Slider& s, double minV, double maxV, double initV, double step, const juce::String& suffix,
                                   std::atomic<double>& target)
    {
        s.setSliderStyle(juce::Slider::LinearHorizontal);
        s.setTextBoxStyle(juce::Slider::TextBoxRight, false, 52, 18);
        s.setRange(minV, maxV, step);
        s.setValue(initV);
        s.setTextValueSuffix(suffix);
        s.onValueChange = [&s, &target] { target.store(s.getValue()); };
        addAndMakeVisible(s);
    };

    setupDrumSlider(kickLevelSlider, 0.0, 1.0, 0.95, 0.01, " K lvl", kickLevelParam);
    setupDrumSlider(snareLevelSlider, 0.0, 1.0, 0.55, 0.01, " S lvl", snareLevelParam);
    setupDrumSlider(hatLevelSlider, 0.0, 1.0, 0.65, 0.01, " H lvl", hatLevelParam);
    setupDrumSlider(kickToneSlider, 30.0, 140.0, 62.0, 1.0, " K Hz", kickToneHzParam);
    setupDrumSlider(snareToneSlider, 90.0, 420.0, 205.0, 1.0, " S Hz", snareToneHzParam);
    setupDrumSlider(hatToneSlider, 1200.0, 12000.0, 7600.0, 1.0, " H Hz", hatToneHzParam);

    mixerFxLabel.setText("Mixer + FX", juce::dontSendNotification);
    mixerFxLabel.setJustificationType(juce::Justification::centredRight);
    addAndMakeVisible(mixerFxLabel);
    sessionToggleButton.setButtonText("Session +");
    sessionToggleButton.onClick = [this]
    {
        sessionDetailsVisible = !sessionDetailsVisible;
        sessionToggleButton.setButtonText(sessionDetailsVisible ? "Session -" : "Session +");
        resized();
        repaint();
    };
    addAndMakeVisible(sessionToggleButton);
    advancedToggleButton.setButtonText("Advanced +");
    advancedToggleButton.onClick = [this]
    {
        advancedFxVisible = !advancedFxVisible;
        advancedToggleButton.setButtonText(advancedFxVisible ? "Advanced -" : "Advanced +");
        resized();
        repaint();
    };
    addAndMakeVisible(advancedToggleButton);

    auto setupFxSlider = [this] (juce::Slider& s, double minV, double maxV, double initV, double step, const juce::String& suffix,
                                 std::atomic<double>& target)
    {
        s.setSliderStyle(juce::Slider::LinearVertical);
        s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 64, 16);
        s.setRange(minV, maxV, step);
        s.setValue(initV);
        s.setTextValueSuffix(suffix);
        s.onValueChange = [&s, &target] { target.store(s.getValue()); };
        addAndMakeVisible(s);
    };

    setupFxSlider(bassLevelSlider, 0.0, 1.4, 0.90, 0.01, " bass", bassLevelParam);
    setupFxSlider(chordLevelSlider, 0.0, 1.4, 0.75, 0.01, " chords", chordLevelParam);
    setupFxSlider(leadLevelSlider, 0.0, 1.4, 0.78, 0.01, " lead", leadLevelParam);
    setupFxSlider(drumsLevelSlider, 0.0, 1.4, 0.90, 0.01, " drums", drumsLevelParam);
    setupFxSlider(bassDelaySendSlider, 0.0, 1.0, 0.10, 0.01, " b dly", bassDelaySendParam);
    setupFxSlider(chordDelaySendSlider, 0.0, 1.0, 0.22, 0.01, " c dly", chordDelaySendParam);
    setupFxSlider(leadDelaySendSlider, 0.0, 1.0, 0.38, 0.01, " l dly", leadDelaySendParam);
    setupFxSlider(drumsDelaySendSlider, 0.0, 1.0, 0.06, 0.01, " d dly", drumsDelaySendParam);
    setupFxSlider(bassReverbSendSlider, 0.0, 1.0, 0.08, 0.01, " b rev", bassReverbSendParam);
    setupFxSlider(chordReverbSendSlider, 0.0, 1.0, 0.26, 0.01, " c rev", chordReverbSendParam);
    setupFxSlider(leadReverbSendSlider, 0.0, 1.0, 0.33, 0.01, " l rev", leadReverbSendParam);
    setupFxSlider(drumsReverbSendSlider, 0.0, 1.0, 0.08, 0.01, " d rev", drumsReverbSendParam);
    setupFxSlider(eqLowSlider, -12.0, 12.0, 0.0, 0.1, " low dB", eqLowDbParam);
    setupFxSlider(eqMidSlider, -12.0, 12.0, 0.0, 0.1, " mid dB", eqMidDbParam);
    setupFxSlider(eqHighSlider, -12.0, 12.0, 0.0, 0.1, " high dB", eqHighDbParam);
    setupFxSlider(satDriveSlider, 0.0, 2.0, 0.35, 0.01, " sat", saturationDriveParam);
    setupFxSlider(compThresholdSlider, -36.0, 0.0, -14.0, 0.1, " comp th", compThresholdDbParam);
    setupFxSlider(compRatioSlider, 1.0, 12.0, 3.0, 0.1, " comp ratio", compRatioParam);
    setupFxSlider(compMakeupSlider, 0.0, 18.0, 3.0, 0.1, " makeup dB", compMakeupDbParam);
    setupFxSlider(delayTimeSlider, 40.0, 1200.0, 270.0, 1.0, " dly ms", delayTimeMsParam);
    setupFxSlider(delayFeedbackSlider, 0.0, 0.92, 0.36, 0.01, " dly fb", delayFeedbackParam);
    setupFxSlider(delayReturnSlider, 0.0, 1.0, 0.24, 0.01, " dly rtn", delayReturnParam);
    setupFxSlider(reverbSizeSlider, 0.0, 1.0, 0.45, 0.01, " rev size", reverbSizeParam);
    setupFxSlider(reverbDampSlider, 0.0, 1.0, 0.35, 0.01, " rev damp", reverbDampParam);
    setupFxSlider(reverbReturnSlider, 0.0, 1.0, 0.22, 0.01, " rev rtn", reverbReturnParam);

    runtimeLabel.setText("Runtime", juce::dontSendNotification);
    runtimeLabel.setJustificationType(juce::Justification::centredRight);
    addAndMakeVisible(runtimeLabel);

    runtimeCommandEditor.setText("split {file}");
    runtimeCommandEditor.setTextToShowWhenEmpty("split {file}", juce::Colours::grey);
    addAndMakeVisible(runtimeCommandEditor);

    runButton.setButtonText("Run");
    runButton.onClick = [this] { startRuntime(); };
    addAndMakeVisible(runButton);

    stopButton.setButtonText("Stop");
    stopButton.onClick = [this] { stopRuntime(); };
    addAndMakeVisible(stopButton);

    statusLabel.setText("Disconnected", juce::dontSendNotification);
    statusLabel.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(statusLabel);

    sharedTitle.setText("Shared Code", juce::dontSendNotification);
    sharedTitle.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(sharedTitle);

    localTitle.setText("Local Code", juce::dontSendNotification);
    localTitle.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(localTitle);

    remotePresenceLabel.setText("Remote: waiting", juce::dontSendNotification);
    remotePresenceLabel.setJustificationType(juce::Justification::centredRight);
    remotePresenceLabel.setColour(juce::Label::textColourId, juce::Colour::fromRGB(108, 124, 142));
    addAndMakeVisible(remotePresenceLabel);

    chatTitle.setText("Direct Chat", juce::dontSendNotification);
    chatTitle.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(chatTitle);
    arrangementTitle.setText("Runtime Output", juce::dontSendNotification);
    arrangementTitle.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(arrangementTitle);

    for (auto* editor : { &sharedEditor, &localEditor, &runtimeOutput, &chatOutput })
    {
        editor->setMultiLine(true, false);
        editor->setReturnKeyStartsNewLine(true);
        editor->setScrollbarsShown(true);
        editor->setFont(juce::Font(juce::FontOptions(16.0f, juce::Font::plain).withName("Menlo")));
        editor->setColour(juce::TextEditor::backgroundColourId, juce::Colour::fromRGB(247, 248, 250));
        editor->setColour(juce::TextEditor::textColourId, juce::Colour::fromRGB(30, 36, 44));
        editor->setColour(juce::TextEditor::highlightColourId, juce::Colour::fromRGB(213, 228, 244));
        editor->setColour(juce::TextEditor::outlineColourId, juce::Colour::fromRGB(198, 205, 214));
        addAndMakeVisible(*editor);
    }

    runtimeOutput.setReadOnly(true);
    chatOutput.setReadOnly(true);
    chatOutput.setText("// Messages from the other player will appear here.\n");

    chatInput.setMultiLine(false);
    chatInput.setReturnKeyStartsNewLine(false);
    chatInput.setTextToShowWhenEmpty("Type message to other player...", juce::Colours::grey);
    addAndMakeVisible(chatInput);

    chatSendButton.setButtonText("Send");
    chatSendButton.onClick = [this]
    {
        const auto msg = chatInput.getText().trim();
        if (msg.isEmpty())
            return;

        pendingChatMessage = msg;
        chatDirty = true;
        chatInput.clear();
        if (connected)
            triggerSync();
    };
    addAndMakeVisible(chatSendButton);

    const auto panelBg = juce::Colour::fromRGB(244, 246, 249);
    const auto panelOutline = juce::Colour::fromRGB(196, 203, 212);
    const auto textMain = juce::Colour::fromRGB(26, 33, 40);
    const auto textDim = juce::Colour::fromRGB(94, 105, 117);
    const auto accent = juce::Colour::fromRGB(86, 148, 204);

    auto styleButton = [&] (juce::TextButton& b)
    {
        b.setColour(juce::TextButton::buttonColourId, juce::Colour::fromRGB(228, 233, 239));
        b.setColour(juce::TextButton::buttonOnColourId, juce::Colour::fromRGB(214, 224, 236));
        b.setColour(juce::TextButton::textColourOffId, textMain);
        b.setColour(juce::TextButton::textColourOnId, textMain);
    };

    for (auto* b : { &connectButton, &highlightToggleButton, &playButton, &countInButton, &runButton, &stopButton, &chatSendButton, &noiseModeButton,
                     &linkEnableButton, &linkStartStopButton, &sessionToggleButton, &advancedToggleButton })
        styleButton(*b);

    for (auto* l : { &endpointLabel, &transportLabel, &runtimeLabel, &nesLabel, &mixerFxLabel, &chatTitle, &arrangementTitle, &sharedTitle, &localTitle,
                     &statusLabel, &remotePresenceLabel, &clockLabel, &linkStatusLabel, &evalTargetLabel })
    {
        l->setColour(juce::Label::textColourId, textDim);
        l->setFont(juce::Font(juce::FontOptions("Helvetica Neue", 13.0f, juce::Font::plain)));
    }
    headerLabel.setColour(juce::Label::textColourId, textMain);
    evalTargetLabel.setColour(juce::Label::textColourId, accent);
    sharedTitle.setColour(juce::Label::textColourId, textMain);
    localTitle.setColour(juce::Label::textColourId, textMain);
    sharedTitle.setFont(juce::Font(juce::FontOptions("Helvetica Neue", 14.0f, juce::Font::bold)));
    localTitle.setFont(juce::Font(juce::FontOptions("Helvetica Neue", 14.0f, juce::Font::bold)));
    chatTitle.setFont(juce::Font(juce::FontOptions("Helvetica Neue", 14.0f, juce::Font::bold)));
    arrangementTitle.setFont(juce::Font(juce::FontOptions("Helvetica Neue", 14.0f, juce::Font::bold)));
    statusLabel.setFont(juce::Font(juce::FontOptions("Helvetica Neue", 13.0f, juce::Font::bold)));

    for (auto* c : { &playerSelector, &localViewSelector, &pulse1DutyBox, &pulse2DutyBox })
    {
        c->setColour(juce::ComboBox::backgroundColourId, panelBg);
        c->setColour(juce::ComboBox::outlineColourId, panelOutline);
        c->setColour(juce::ComboBox::textColourId, textMain);
        c->setColour(juce::ComboBox::arrowColourId, textDim);
    }

    for (auto* s : { &bpmSlider, &noiseFreqSlider, &envDecaySlider, &vibratoDepthSlider, &vibratoRateSlider, &sweepSlider,
                     &kickLevelSlider, &snareLevelSlider, &hatLevelSlider, &kickToneSlider, &snareToneSlider, &hatToneSlider,
                     &bassLevelSlider, &chordLevelSlider, &leadLevelSlider, &drumsLevelSlider, &bassDelaySendSlider,
                     &chordDelaySendSlider, &leadDelaySendSlider, &drumsDelaySendSlider, &bassReverbSendSlider, &chordReverbSendSlider,
                     &leadReverbSendSlider, &drumsReverbSendSlider, &eqLowSlider, &eqMidSlider, &eqHighSlider, &satDriveSlider,
                     &compThresholdSlider, &compRatioSlider, &compMakeupSlider, &delayTimeSlider, &delayFeedbackSlider,
                     &delayReturnSlider, &reverbSizeSlider, &reverbDampSlider, &reverbReturnSlider })
    {
        s->setColour(juce::Slider::backgroundColourId, juce::Colour::fromRGB(228, 232, 237));
        s->setColour(juce::Slider::trackColourId, accent);
        s->setColour(juce::Slider::thumbColourId, juce::Colour::fromRGB(88, 100, 114));
        s->setColour(juce::Slider::textBoxTextColourId, textMain);
        s->setColour(juce::Slider::textBoxOutlineColourId, panelOutline);
        s->setColour(juce::Slider::textBoxBackgroundColourId, panelBg);
    }

    endpointEditor.setColour(juce::TextEditor::backgroundColourId, panelBg);
    endpointEditor.setColour(juce::TextEditor::textColourId, juce::Colours::black);
    endpointEditor.setColour(juce::TextEditor::highlightedTextColourId, juce::Colours::black);
    endpointEditor.setColour(juce::TextEditor::outlineColourId, panelOutline);
    endpointEditor.applyColourToAllText(juce::Colours::black);
    runtimeCommandEditor.setColour(juce::TextEditor::backgroundColourId, panelBg);
    runtimeCommandEditor.setColour(juce::TextEditor::textColourId, textMain);
    runtimeCommandEditor.setColour(juce::TextEditor::outlineColourId, panelOutline);
    chatInput.setColour(juce::TextEditor::backgroundColourId, panelBg);
    chatInput.setColour(juce::TextEditor::textColourId, textMain);
    chatInput.setColour(juce::TextEditor::outlineColourId, panelOutline);

    const juce::String sharedBoot =
        "# Shared: harmonic + melodic layers (drop in/out randomly)\n"
        "tempo 164\n"
        "steps 16\n"
        "section intro 8\n"
        "section groove 16\n"
        "section switch 8\n"
        "section outro 8\n"
        "# chord roots (lane 0) - appear/disappear probabilistically by section\n"
        "note 0 0 [45 - - - 48 - - - 50 - - - 48 - - -] 0.90 chance 0.72 every 1 section intro\n"
        "note 0 0 [45 - - - 43 - - - 41 - - - 43 - - -] 0.88 chance 0.66 every 1 section groove\n"
        "note 0 0 [50 - - - 48 - - - 46 - - - 45 - - -] 0.90 chance 0.74 every 1 section switch\n"
        "note 0 0 [45 - - - 48 - - - 50 - - - 52 - - -] 0.86 chance 0.54 every 1 section outro\n"
        "# chord tone motion (lane 1)\n"
        "note 0 1 [64 67 69 67 64 67 71 69] 0.62 chance 0.58 every 1 section intro from 3 to 8\n"
        "note 0 1 [62 64 67 69 67 64 62 60] 0.64 chance 0.70 every 1 section groove\n"
        "note 0 1 [67 69 71 72 71 69 67 66] 0.66 chance 0.74 every 1 section switch\n"
        "note 0 1 [69 67 64 62 60 62 64 67] 0.58 chance 0.42 every 1 section outro\n"
        "# melody line (lane 2) drops in/out randomly\n"
        "note 0 2 [72 - 74 - 76 - 79 - 76 - 74 - 72 - 71 -] 0.74 chance 0.48 every 1 section intro from 5 to 8\n"
        "note 0 2 [71 - 72 - 74 - 76 - 74 - 72 - 71 - 69 -] 0.76 chance 0.62 every 1 section groove\n"
        "note 2 2 [74 - 76 - 79 - 81 - 79 - 76 - 74 - 72 -] 0.78 chance 0.68 every 1 section switch\n"
        "note 4 2 [72 71 69 67 66 67 69 71] 0.66 chance 0.34 every 2 section outro\n"
        "rotate 2 1 every 4 1.0 section groove\n"
        "rotate 2 -1 every 4 1.0 section switch\n"
        "mod 0 0 vibrato.depth 0.08 0.0 every 1 section intro\n"
        "mod 0 0 vibrato.depth 0.14 0.0 every 1 section groove\n"
        "mod 0 0 vibrato.depth 0.20 0.0 every 1 section switch\n"
        "mod 0 0 sweep 0.5 0.0 every 2 section groove\n"
        "mod 0 0 sweep 0.9 0.0 every 2 section switch\n";
    const juce::String localBoot =
        "# Local: breakbeat + bassline song structure core\n"
        "tempo 164\n"
        "steps 16\n"
        "section intro 8\n"
        "section groove 16\n"
        "section switch 8\n"
        "section outro 8\n"
        "# bassline (lane 0) - always present\n"
        "note 0 0 [33 - 33 - 31 - 29 - 33 - 33 - 31 - 29 -] 0.92 every 1\n"
        "note 0 0 [33 - 36 - 38 - 36 - 33 - 31 - 29 - 28 -] 0.88 every 1 section switch from 2 to 8\n"
        "note 0 0 [33 - 31 - 29 - 28 - 29 - 31 - 33 - 36 -] 0.84 every 1 section outro\n"
        "# breakbeat backbone (lane 1) - always-on with section changes\n"
        "break 0 1 k-hs-k-hk-hs-k-h 0.92 every 1 section intro\n"
        "break 0 1 k-hs-kh-k-sh-k-h 0.94 every 1 section groove\n"
        "break 0 1 k-hsh-kh-k-hs-k-sh 0.95 every 1 section switch\n"
        "break 0 1 k-hs-k-hk-hs-k-h 0.88 every 1 section outro\n"
        "drill 7 1 snare 2 0.80 chance 0.74 every 2 section groove\n"
        "drill 11 1 hat 6 0.68 chance 0.72 every 4 section groove\n"
        "drill 15 1 hat 8 0.72 chance 0.82 every 2 section switch\n"
        "stutter 1 snare 3 every 8 0.56 section groove\n"
        "scramble 1 every 16 0.38 from 9 section switch\n"
        "# modulation by section\n"
        "mod 0 0 vibrato.rate 4.0 0.0 every 1 section intro\n"
        "mod 0 0 vibrato.rate 5.0 0.0 every 1 section groove\n"
        "mod 0 0 vibrato.rate 6.0 0.0 every 1 section switch\n"
        "mod 0 0 noise.freq 6200 0.0 every 1 section intro\n"
        "mod 0 0 noise.freq 7600 0.0 every 1 section groove\n"
        "mod 0 0 noise.freq 9200 0.0 every 1 section switch\n";
    sharedEditor.setText(sharedBoot);
    localEditor.setText(localBoot);
    sharedEditor.addMouseListener(this, true);
    localEditor.addMouseListener(this, true);
    sharedEditor.addKeyListener(this);
    localEditor.addKeyListener(this);
    localCacheA = localBoot;
    localCacheB = localBoot;

    sharedEditor.onTextChange = [this]
    {
        if (!ignoreEditorCallbacks)
        {
            runSharedOnExecute = true;
            sharedDirty = true;
            rebuildSplitProgramsFromText();
        }
    };

    localEditor.onTextChange = [this]
    {
        if (ignoreEditorCallbacks || isViewingRemoteLocal())
            return;

        runSharedOnExecute = false;
        localCacheForCurrentPlayer() = localEditor.getText();
        localDirty = true;
        rebuildSplitProgramsFromText();
    };

    playerSelector.onChange = [this]
    {
        refreshLocalEditorFromViewMode();
        chatOutput.setText(currentPlayerId() == "A" ? chatInboxA : chatInboxB, false);
        rebuildSplitProgramsFromText();
        statusLabel.setText("Player changed - syncing", juce::dontSendNotification);
        if (connected)
            triggerSync();
    };

    localViewSelector.onChange = [this] { refreshLocalEditorFromViewMode(); };

#if COOP_HAS_ABLETON_LINK
    if (linkSession != nullptr)
    {
        linkEnableButton.setToggleState(linkSession->isEnabled(), juce::dontSendNotification);
        linkEnableButton.setButtonText(linkEnableButton.getToggleState() ? "Link On" : "Link Off");
        linkStartStopButton.setToggleState(linkSession->isStartStopSyncEnabled(), juce::dontSendNotification);
        linkStartStopButton.setButtonText(linkStartStopButton.getToggleState() ? "Start/Stop Sync On"
                                                                                : "Start/Stop Sync Off");
    }
#else
    linkEnableButton.setEnabled(false);
    linkStartStopButton.setEnabled(false);
    linkStatusLabel.setText("Link status: unavailable", juce::dontSendNotification);
#endif

    for (size_t i = 0; i < fmChannels.size(); ++i)
    {
        auto& ch = fmChannels[i];
        ch.frequency = 110.0 * (1.0 + static_cast<double>(i) * 0.15);
        ch.algorithm = static_cast<int>(i % 4);
        ch.feedback = 0.08 + (0.01 * static_cast<double>(i));
        for (size_t op = 0; op < ch.op.size(); ++op)
        {
            ch.op[op].ratio = 1.0 + static_cast<double>(op) * 0.5;
            ch.op[op].level = (op == ch.op.size() - 1) ? 1.0 : 0.65;
        }
    }
    psgChip.reset(44100.0);

    rebuildSplitProgramsFromText();
    updateAudioTransportState();
    syncTransportFromUi(false);
    updateClockLabel();
    updateRunTargetUi();
    hideLegacySoundControls();

    for (auto* bumper : { &topContentBumper, &topPaneBumper, &editorBottomBumper, &editorPaneBumper, &bottomPaneBumper })
    {
        addAndMakeVisible(*bumper);
        bumper->addMouseListener(this, true);
        bumper->setMouseCursor(juce::MouseCursor::LeftRightResizeCursor);
    }
    topContentBumper.setMouseCursor(juce::MouseCursor::UpDownResizeCursor);
    editorBottomBumper.setMouseCursor(juce::MouseCursor::UpDownResizeCursor);
    topPaneBumper.setMouseCursor(juce::MouseCursor::LeftRightResizeCursor);
    editorPaneBumper.setMouseCursor(juce::MouseCursor::LeftRightResizeCursor);
    bottomPaneBumper.setMouseCursor(juce::MouseCursor::LeftRightResizeCursor);
    startTimer(80);

    setAudioChannels(0, 2);
}

MainComponent::~MainComponent()
{
    sharedEditor.removeMouseListener(this);
    localEditor.removeMouseListener(this);
    topContentBumper.removeMouseListener(this);
    topPaneBumper.removeMouseListener(this);
    editorBottomBumper.removeMouseListener(this);
    editorPaneBumper.removeMouseListener(this);
    bottomPaneBumper.removeMouseListener(this);
    sharedEditor.removeKeyListener(this);
    localEditor.removeKeyListener(this);
    shutdownAudio();
    stopTimer();
    stopRuntime();
}

void MainComponent::paint(juce::Graphics& g)
{
    const auto bg = juce::Colour::fromRGB(237, 240, 244);
    const auto panel = juce::Colour::fromRGB(248, 249, 251);
    const auto panelAlt = juce::Colour::fromRGB(243, 246, 249);
    const auto border = juce::Colour::fromRGB(190, 198, 208);
    const auto accent = juce::Colour::fromRGB(96, 146, 194);

    g.fillAll(bg);

    auto drawPanel = [&] (juce::Rectangle<int> r, bool alt = false)
    {
        if (r.isEmpty())
            return;
        const auto rf = r.toFloat();
        g.setColour((alt ? panelAlt : panel).withMultipliedAlpha(0.98f));
        g.fillRoundedRectangle(rf, 8.0f);
        g.setColour(border);
        g.drawRoundedRectangle(rf, 8.0f, 1.4f);
    };

    const auto full = getLocalBounds().reduced(10);
    const auto topRect = full.withBottom(topContentBumper.getY() - 2);
    const auto bodyRect = full.withTop(topContentBumper.getBottom() + 2);
    drawPanel(topRect);
    drawPanel(sharedEditor.getBounds().withTrimmedTop(-26), true);
    drawPanel(localEditor.getBounds().withTrimmedTop(-26), true);
    drawPanel(runtimeOutput.getBounds().expanded(6, 6), true);
    drawPanel(chatOutput.getBounds().getUnion(chatInput.getBounds()).getUnion(chatTitle.getBounds()).expanded(6, 6), true);
    drawPanel(bodyRect, true);

    g.setColour(juce::Colour::fromRGB(206, 214, 222));
    g.drawLine(static_cast<float>(topContentBumper.getX() + 1),
               static_cast<float>(topContentBumper.getBounds().getCentreY()),
               static_cast<float>(topContentBumper.getRight() - 1),
               static_cast<float>(topContentBumper.getBounds().getCentreY()),
               1.0f);
    g.drawLine(static_cast<float>(editorBottomBumper.getX() + 1),
               static_cast<float>(editorBottomBumper.getBounds().getCentreY()),
               static_cast<float>(editorBottomBumper.getRight() - 1),
               static_cast<float>(editorBottomBumper.getBounds().getCentreY()),
               1.0f);
    g.drawLine(static_cast<float>(topPaneBumper.getBounds().getCentreX()),
               static_cast<float>(topPaneBumper.getY() + 1),
               static_cast<float>(topPaneBumper.getBounds().getCentreX()),
               static_cast<float>(topPaneBumper.getBottom() - 1),
               1.0f);
    g.drawLine(static_cast<float>(editorPaneBumper.getBounds().getCentreX()),
               static_cast<float>(editorPaneBumper.getY() + 1),
               static_cast<float>(editorPaneBumper.getBounds().getCentreX()),
               static_cast<float>(editorPaneBumper.getBottom() - 1),
               1.0f);
    g.drawLine(static_cast<float>(bottomPaneBumper.getBounds().getCentreX()),
               static_cast<float>(bottomPaneBumper.getY() + 1),
               static_cast<float>(bottomPaneBumper.getBounds().getCentreX()),
               static_cast<float>(bottomPaneBumper.getBottom() - 1),
               1.0f);

    juce::ignoreUnused(accent);
}

void MainComponent::resized()
{
    constexpr int margin = 14;
    constexpr int gap = 8;
    constexpr int bumper = 8;
    auto bounds = getLocalBounds().reduced(margin);

    const int minTopH = 150;
    const int minMiddleH = 180;
    const int minBottomH = 120;
    const int usableH = juce::jmax(1, bounds.getHeight() - ((2 * bumper) + (4 * gap)));
    int split1 = static_cast<int>(std::round(static_cast<double>(usableH) * static_cast<double>(topPanelRatio)));
    int split2 = static_cast<int>(std::round(static_cast<double>(usableH) * static_cast<double>(editorBottomRatio)));
    split1 = juce::jlimit(minTopH, juce::jmax(minTopH, usableH - minMiddleH - minBottomH), split1);
    split2 = juce::jlimit(split1 + minMiddleH, juce::jmax(split1 + minMiddleH, usableH - minBottomH), split2);

    auto top = bounds.removeFromTop(split1);
    bounds.removeFromTop(gap);
    topContentBumper.setBounds(bounds.removeFromTop(bumper));
    bounds.removeFromTop(gap);
    auto middle = bounds.removeFromTop(split2 - split1);
    bounds.removeFromTop(gap);
    editorBottomBumper.setBounds(bounds.removeFromTop(bumper));
    bounds.removeFromTop(gap);
    auto bottom = bounds;

    auto splitRow = [&] (juce::Rectangle<int>& row, float ratio, juce::Component& rowBumper) -> std::pair<juce::Rectangle<int>, juce::Rectangle<int>>
    {
        const int minPaneW = 260;
        const int gapLeft = gap / 2;
        int gapRight = gap - gapLeft;
        int usableW = juce::jmax(1, row.getWidth() - bumper - gapLeft - gapRight);
        if (std::abs(ratio - 0.5f) < 0.0001f && (usableW % 2) != 0)
        {
            // Keep pane widths exactly equal at center by consuming the odd pixel in the gutter.
            ++gapRight;
            usableW = juce::jmax(1, row.getWidth() - bumper - gapLeft - gapRight);
        }
        const int maxLeftW = juce::jmax(minPaneW, usableW - minPaneW);
        const int leftW = juce::jlimit(minPaneW, maxLeftW, static_cast<int>(std::round(static_cast<double>(usableW) * static_cast<double>(ratio))));
        auto left = row.removeFromLeft(leftW);
        row.removeFromLeft(gapLeft);
        rowBumper.setBounds(row.removeFromLeft(bumper));
        row.removeFromLeft(gapRight);
        auto right = row;
        return { left, right };
    };

    auto topSplit = splitRow(top, topPaneRatio, topPaneBumper);
    auto midSplit = splitRow(middle, editorPaneRatio, editorPaneBumper);
    auto botSplit = splitRow(bottom, bottomPaneRatio, bottomPaneBumper);
    auto topLeft = topSplit.first;
    auto topRight = topSplit.second;
    auto midLeft = midSplit.first;
    auto midRight = midSplit.second;
    auto botLeft = botSplit.first;
    auto botRight = botSplit.second;

    auto topLeftInner = topLeft.reduced(12, 10);
    auto topRightInner = topRight.reduced(12, 10);
    auto midLeftInner = midLeft.reduced(6, 6);
    auto midRightInner = midRight.reduced(6, 6);
    auto botLeftInner = botLeft.reduced(6, 6);
    auto botRightInner = botRight.reduced(6, 6);

    auto nextRow = [] (juce::Rectangle<int>& r, int h)
    {
        auto out = r.removeFromTop(h);
        r.removeFromTop(8);
        return out;
    };

    constexpr int rowGap = 8;
    constexpr int controlH = 30;
    constexpr int smallLabelH = 22;
    constexpr int colGap = 8;

    auto l0 = nextRow(topLeftInner, 24);
    headerLabel.setBounds(l0.removeFromLeft(188));
    statusLabel.setBounds(l0);

    auto takeCols = [&] (juce::Rectangle<int>& row, int colSpan, int totalCols)
    {
        const int colW = juce::jmax(20, (row.getWidth() - ((totalCols - 1) * colGap)) / totalCols);
        const int w = (colW * colSpan) + (colGap * (colSpan - 1));
        auto out = row.removeFromLeft(juce::jmax(0, w));
        if (colSpan < totalCols && row.getWidth() > 0)
            row.removeFromLeft(colGap);
        return out;
    };

    auto l1 = nextRow(topLeftInner, controlH);
    playerSelector.setBounds(takeCols(l1, 1, 4));
    localViewSelector.setBounds(takeCols(l1, 1, 4));
    connectButton.setBounds(takeCols(l1, 1, 4));
    sessionToggleButton.setBounds(takeCols(l1, 1, 4));

    auto l2 = nextRow(topLeftInner, smallLabelH);
    transportLabel.setBounds(takeCols(l2, 2, 4));
    runtimeLabel.setBounds(takeCols(l2, 2, 4));

    auto l3 = nextRow(topLeftInner, controlH);
    bpmSlider.setBounds(takeCols(l3, 2, 4));
    playButton.setBounds(takeCols(l3, 1, 4));
    countInButton.setBounds(takeCols(l3, 1, 4));

    auto l4 = nextRow(topLeftInner, controlH);
    runtimeCommandEditor.setBounds(takeCols(l4, 2, 4));
    stopButton.setBounds(takeCols(l4, 1, 4));
    runButton.setBounds(takeCols(l4, 1, 4));

    auto l4b = nextRow(topLeftInner, smallLabelH);
    remotePresenceLabel.setBounds(takeCols(l4b, 2, 4));
    clockLabel.setBounds(takeCols(l4b, 2, 4));

    auto evalRow = nextRow(topLeftInner, smallLabelH);
    highlightToggleButton.setBounds(evalRow.removeFromRight(104));
    evalRow.removeFromRight(8);
    evalTargetLabel.setBounds(evalRow);

    if (sessionDetailsVisible)
    {
        topLeftInner.removeFromTop(rowGap);
        auto l5 = nextRow(topLeftInner, controlH);
        endpointLabel.setBounds(0, 0, 0, 0);
        endpointEditor.setBounds(l5);

        auto l6 = nextRow(topLeftInner, controlH);
        linkEnableButton.setBounds(takeCols(l6, 2, 4));
        linkStartStopButton.setBounds(takeCols(l6, 2, 4));

        linkStatusLabel.setBounds(nextRow(topLeftInner, smallLabelH));
    }
    else
    {
        endpointLabel.setBounds(0, 0, 0, 0);
        endpointEditor.setBounds(0, 0, 0, 0);
        linkEnableButton.setBounds(0, 0, 0, 0);
        linkStartStopButton.setBounds(0, 0, 0, 0);
        linkStatusLabel.setBounds(0, 0, 0, 0);
    }

    auto r0 = nextRow(topRightInner, 24);
    mixerFxLabel.setBounds(r0.removeFromLeft(130));
    advancedToggleButton.setBounds(r0.removeFromRight(112));
    auto layoutVerticalBank = [] (juce::Rectangle<int> area, std::initializer_list<juce::Component*> comps)
    {
        const int n = static_cast<int>(comps.size());
        if (n <= 0 || area.isEmpty())
            return;
        const int cellGap = 8;
        const int w = juce::jmax(52, (area.getWidth() - ((n - 1) * cellGap)) / n);
        for (auto* c : comps)
        {
            c->setBounds(area.removeFromLeft(w));
            area.removeFromLeft(cellGap);
        }
    };

    auto coreBank = topRightInner.removeFromTop(juce::jmax(96, topRightInner.getHeight() / 2));
    layoutVerticalBank(coreBank,
                       { &bassLevelSlider,
                         &chordLevelSlider,
                         &leadLevelSlider,
                         &drumsLevelSlider,
                         &delayReturnSlider,
                         &reverbReturnSlider,
                         &satDriveSlider,
                         &compMakeupSlider });

    auto setVisible = [] (std::initializer_list<juce::Component*> comps, bool visible)
    {
        for (auto* c : comps)
            c->setVisible(visible);
    };

    setVisible({ &bassDelaySendSlider, &chordDelaySendSlider, &leadDelaySendSlider, &drumsDelaySendSlider }, advancedFxVisible);
    setVisible({ &bassReverbSendSlider, &chordReverbSendSlider, &leadReverbSendSlider, &drumsReverbSendSlider }, advancedFxVisible);
    setVisible({ &eqLowSlider, &eqMidSlider, &eqHighSlider, &compThresholdSlider, &compRatioSlider, &delayTimeSlider, &delayFeedbackSlider,
                 &reverbSizeSlider, &reverbDampSlider }, advancedFxVisible);

    if (advancedFxVisible)
    {
        topRightInner.removeFromTop(8);
        auto adv1 = topRightInner.removeFromTop(juce::jmax(72, topRightInner.getHeight() / 2));
        topRightInner.removeFromTop(8);
        auto adv2 = topRightInner;
        layoutVerticalBank(adv1,
                           { &bassDelaySendSlider,
                             &chordDelaySendSlider,
                             &leadDelaySendSlider,
                             &drumsDelaySendSlider,
                             &bassReverbSendSlider,
                             &chordReverbSendSlider,
                             &leadReverbSendSlider,
                             &drumsReverbSendSlider });
        layoutVerticalBank(adv2,
                           { &eqLowSlider,
                             &eqMidSlider,
                             &eqHighSlider,
                             &compThresholdSlider,
                             &compRatioSlider,
                             &delayTimeSlider,
                             &delayFeedbackSlider,
                             &reverbSizeSlider,
                             &reverbDampSlider });
    }
    else
    {
        for (auto* c : { static_cast<juce::Component*>(&bassDelaySendSlider),
                         static_cast<juce::Component*>(&chordDelaySendSlider),
                         static_cast<juce::Component*>(&leadDelaySendSlider),
                         static_cast<juce::Component*>(&drumsDelaySendSlider),
                         static_cast<juce::Component*>(&bassReverbSendSlider),
                         static_cast<juce::Component*>(&chordReverbSendSlider),
                         static_cast<juce::Component*>(&leadReverbSendSlider),
                         static_cast<juce::Component*>(&drumsReverbSendSlider),
                         static_cast<juce::Component*>(&eqLowSlider),
                         static_cast<juce::Component*>(&eqMidSlider),
                         static_cast<juce::Component*>(&eqHighSlider),
                         static_cast<juce::Component*>(&compThresholdSlider),
                         static_cast<juce::Component*>(&compRatioSlider),
                         static_cast<juce::Component*>(&delayTimeSlider),
                         static_cast<juce::Component*>(&delayFeedbackSlider),
                         static_cast<juce::Component*>(&reverbSizeSlider),
                         static_cast<juce::Component*>(&reverbDampSlider) })
        {
            c->setBounds(0, 0, 0, 0);
        }
    }

    sharedTitle.setBounds(midLeftInner.removeFromTop(22));
    sharedEditor.setBounds(midLeftInner);

    localTitle.setBounds(midRightInner.removeFromTop(22));
    localEditor.setBounds(midRightInner);

    arrangementTitle.setBounds(botLeftInner.removeFromTop(22));
    runtimeOutput.setBounds(botLeftInner);

    chatTitle.setBounds(botRightInner.removeFromTop(22));
    auto chatInputRow = botRightInner.removeFromBottom(34);
    chatSendButton.setBounds(chatInputRow.removeFromRight(82));
    chatInputRow.removeFromRight(8);
    chatInput.setBounds(chatInputRow);
    chatOutput.setBounds(botRightInner);

    for (auto* hidden : { static_cast<juce::Component*>(&nesLabel),
                          static_cast<juce::Component*>(&pulse1DutyBox),
                          static_cast<juce::Component*>(&pulse2DutyBox),
                          static_cast<juce::Component*>(&noiseModeButton),
                          static_cast<juce::Component*>(&noiseFreqSlider),
                          static_cast<juce::Component*>(&envDecaySlider),
                          static_cast<juce::Component*>(&vibratoDepthSlider),
                          static_cast<juce::Component*>(&vibratoRateSlider),
                          static_cast<juce::Component*>(&sweepSlider),
                          static_cast<juce::Component*>(&kickLevelSlider),
                          static_cast<juce::Component*>(&snareLevelSlider),
                          static_cast<juce::Component*>(&hatLevelSlider),
                          static_cast<juce::Component*>(&kickToneSlider),
                          static_cast<juce::Component*>(&snareToneSlider),
                          static_cast<juce::Component*>(&hatToneSlider),
                          static_cast<juce::Component*>(&arrangementOutput),
                          static_cast<juce::Component*>(&sharedLintLabel),
                          static_cast<juce::Component*>(&localLintLabel),
                          static_cast<juce::Component*>(&clipsLabel),
                          static_cast<juce::Component*>(&clipSelector),
                          static_cast<juce::Component*>(&clipNameEditor),
                          static_cast<juce::Component*>(&saveClipButton),
                          static_cast<juce::Component*>(&insertClipButton),
                          static_cast<juce::Component*>(&replaceClipButton) })
    {
        hidden->setBounds(0, 0, 0, 0);
    }
}

void MainComponent::timerCallback()
{
    pollRuntimeOutput();
#if COOP_HAS_ABLETON_LINK
    syncTransportFromLinkSession(true);
#endif
    updateClockLabel();
    updateRunTargetUi();
    repaint();
    if (connected)
    {
        const auto nowMs = juce::Time::currentTimeMillis();
        if ((nowMs - lastSyncAttemptMs) >= 900)
        {
            lastSyncAttemptMs = nowMs;
            triggerSync();
        }
    }
}

void MainComponent::triggerSync()
{
    if (!connected)
        return;

    if (syncInFlight.exchange(true))
        return;

    if (!isViewingRemoteLocal())
    {
        ownLocalCaret = localEditor.getCaretPosition();
        const auto ownSel = localEditor.getHighlightedRegion();
        ownLocalSelStart = ownSel.getStart();
        ownLocalSelEnd = ownSel.getEnd();
    }

    const auto endpoint = endpointEditor.getText().trim();
    const auto player = currentPlayerId();
    const auto sharedText = sharedEditor.getText();
    const auto localText = localCacheForCurrentPlayer();
    const auto cursor = currentCursorPresence();
    const auto transport = currentTransportState();
    const auto knownRevision = lastKnownRevision;
    const bool previousSharedDirty = sharedDirty;
    const bool previousLocalDirty = localDirty;
    const bool previousChatDirty = chatDirty;
    const auto chatMessageToSend = pendingChatMessage;
    const bool previousTransportDirty = transportDirty;

    sharedDirty = false;
    localDirty = false;
    chatDirty = false;
    transportDirty = false;

    juce::Component::SafePointer<MainComponent> safeThis(this);

    std::thread([safeThis,
                 endpoint,
                 player,
                 sharedText,
                 localText,
                 cursor,
                 transport,
                 previousSharedDirty,
                 previousLocalDirty,
                 previousChatDirty,
                 chatMessageToSend,
                 previousTransportDirty,
                 knownRevision]
    {
        SyncState fetched;
        GoogleDocSyncClient client;
        const auto result = client.sync(endpoint,
                                        player,
                                        sharedText,
                                        localText,
                                        cursor,
                                        previousSharedDirty,
                                        previousLocalDirty,
                                        previousChatDirty,
                                        chatMessageToSend,
                                        previousTransportDirty,
                                        transport,
                                        knownRevision,
                                        fetched);

        juce::MessageManager::callAsync([safeThis,
                                         result,
                                         fetched,
                                         previousSharedDirty,
                                         previousLocalDirty,
                                         previousChatDirty,
                                         previousTransportDirty]
        {
            if (safeThis == nullptr)
                return;

            safeThis->syncInFlight.store(false);

            if (result.failed())
            {
                safeThis->sharedDirty = safeThis->sharedDirty || previousSharedDirty;
                safeThis->localDirty = safeThis->localDirty || previousLocalDirty;
                safeThis->chatDirty = safeThis->chatDirty || previousChatDirty;
                safeThis->transportDirty = safeThis->transportDirty || previousTransportDirty;
                safeThis->statusLabel.setText("Sync failed: " + result.getErrorMessage(), juce::dontSendNotification);
                return;
            }

            if (fetched.conflict)
            {
                safeThis->sharedDirty = safeThis->sharedDirty || previousSharedDirty;
                safeThis->localDirty = safeThis->localDirty || previousLocalDirty;
                safeThis->chatDirty = safeThis->chatDirty || previousChatDirty;
                safeThis->transportDirty = safeThis->transportDirty || previousTransportDirty;
                safeThis->lastKnownRevision = fetched.revision;
                safeThis->statusLabel.setText("Conflict: remote changed first. Edit again or wait to retry.",
                                              juce::dontSendNotification);
                return;
            }

            if (previousChatDirty)
                safeThis->pendingChatMessage.clear();

            safeThis->applyRemoteState(fetched);
            safeThis->statusLabel.setText("Synced revision " + fetched.revision, juce::dontSendNotification);
        });
    }).detach();
}

void MainComponent::applyRemoteState(const SyncState& state)
{
    if (!localDirty)
    {
        localCacheA = state.localA;
        localCacheB = state.localB;
    }

    chatInboxA = state.chatInboxA;
    chatInboxB = state.chatInboxB;

    ignoreEditorCallbacks = true;

    if (!sharedDirty && sharedEditor.getText() != state.sharedText)
        sharedEditor.setText(state.sharedText, false);

    if (!localDirty)
        refreshLocalEditorFromViewMode();

    chatOutput.setText(currentPlayerId() == "A" ? chatInboxA : chatInboxB, false);

    if (!transportDirty)
    {
#if COOP_HAS_ABLETON_LINK
        syncTransportFromLinkSession(false);
#else
        transportState = state.transport;
        bpmSlider.setValue(state.transport.bpm, juce::dontSendNotification);
        playButton.setToggleState(state.transport.playing, juce::dontSendNotification);
        playButton.setButtonText(state.transport.playing ? "Stop" : "Play");
        countInButton.setToggleState(state.transport.countIn, juce::dontSendNotification);
        updateAudioTransportState();
        updateClockLabel();
#endif
    }

    const auto remoteId = remotePlayerId();
    const auto remoteCursor = remoteId == "A" ? state.cursorA : state.cursorB;
    remoteCursorInShared = remoteCursor;
    remoteCursorInLocal = remoteCursor;
    remotePresenceLabel.setText(
        "Remote " + remoteId + " shared[" + juce::String(remoteCursor.sharedSelStart) + "-" +
            juce::String(remoteCursor.sharedSelEnd) + "] local[" + juce::String(remoteCursor.localSelStart) + "-" +
            juce::String(remoteCursor.localSelEnd) + "]",
        juce::dontSendNotification);

    lastKnownRevision = state.revision;

    ignoreEditorCallbacks = false;
    rebuildSplitProgramsFromText();
    repaint();
}

juce::String MainComponent::currentPlayerId() const
{
    return playerSelector.getSelectedId() == 2 ? "B" : "A";
}

juce::String MainComponent::currentLocalTextForPlayer(const SyncState& state) const
{
    return currentPlayerId() == "B" ? state.localB : state.localA;
}

juce::String& MainComponent::localCacheForCurrentPlayer()
{
    return currentPlayerId() == "B" ? localCacheB : localCacheA;
}

const juce::String& MainComponent::localCacheForCurrentPlayer() const
{
    return currentPlayerId() == "B" ? localCacheB : localCacheA;
}

SyncState::CursorPresence MainComponent::currentCursorPresence() const
{
    SyncState::CursorPresence cursor;
    cursor.sharedCaret = sharedEditor.getCaretPosition();
    const auto sharedSel = sharedEditor.getHighlightedRegion();
    cursor.sharedSelStart = sharedSel.getStart();
    cursor.sharedSelEnd = sharedSel.getEnd();

    if (isViewingRemoteLocal())
    {
        cursor.localCaret = ownLocalCaret;
        cursor.localSelStart = ownLocalSelStart;
        cursor.localSelEnd = ownLocalSelEnd;
    }
    else
    {
        cursor.localCaret = localEditor.getCaretPosition();
        const auto localSel = localEditor.getHighlightedRegion();
        cursor.localSelStart = localSel.getStart();
        cursor.localSelEnd = localSel.getEnd();
    }

    return cursor;
}

SyncState::TransportState MainComponent::currentTransportState() const
{
    return transportState;
}

juce::Colour MainComponent::playerColour(const juce::String& playerId) const
{
    return playerId == "A" ? juce::Colour::fromRGB(255, 125, 92) : juce::Colour::fromRGB(94, 214, 255);
}

juce::String MainComponent::remotePlayerId() const
{
    return currentPlayerId() == "A" ? "B" : "A";
}

bool MainComponent::isViewingRemoteLocal() const
{
    return localViewSelector.getSelectedId() == 2;
}

void MainComponent::refreshLocalEditorFromViewMode()
{
    ignoreEditorCallbacks = true;

    if (isViewingRemoteLocal())
    {
        localTitle.setText("Local Code (Remote)", juce::dontSendNotification);
        localEditor.setReadOnly(true);
        localEditor.setText(currentPlayerId() == "A" ? localCacheB : localCacheA, false);
    }
    else
    {
        localTitle.setText("Local Code (Mine)", juce::dontSendNotification);
        localEditor.setReadOnly(false);
        localEditor.setText(localCacheForCurrentPlayer(), false);
    }

    ignoreEditorCallbacks = false;
    repaint();
}

void MainComponent::startRuntime()
{
    rebuildSplitProgramsFromText();

    const bool wasPlaying = playButton.getToggleState();
    playButton.setToggleState(true, juce::dontSendNotification);
    syncTransportFromUi(true);
    if (!wasPlaying)
        runtimeOutput.insertTextAtCaret("\n[runtime] transport started\n");

    const auto rawCommand = runtimeCommandEditor.getText().trim();
    if (rawCommand.isEmpty())
    {
        runtimeOutput.insertTextAtCaret("[runtime] internal Split engine active (no external command)\n");
        updateRunTargetUi();
        return;
    }

    if (runtimeRunning)
    {
        runtimeOutput.insertTextAtCaret("[runtime] external runtime already running\n");
        updateRunTargetUi();
        return;
    }

    runtimeTempFile = juce::File::getSpecialLocation(juce::File::tempDirectory)
                          .getChildFile("split-session-" + juce::String(juce::Time::getCurrentTime().toMilliseconds()) +
                                        ".split");

    if (!runtimeTempFile.replaceWithText(buildSplitSourceForRuntime()))
    {
        runtimeOutput.insertTextAtCaret("\n[runtime] failed writing temp source file\n");
        return;
    }

    auto command = rawCommand.replace("{file}", runtimeTempFile.getFullPathName());

    runtimeProcess = std::make_unique<juce::ChildProcess>();
    if (!runtimeProcess->start(command, juce::ChildProcess::wantStdOut | juce::ChildProcess::wantStdErr))
    {
        runtimeOutput.insertTextAtCaret("\n[runtime] failed to start command: " + command + "\n");
        runtimeProcess.reset();
        return;
    }

    runtimeRunning = true;
    runtimeOutput.insertTextAtCaret("\n[runtime] source: " + juce::String(shouldRunSharedSource() ? "shared" : "local-player") +
                                    "\n");
    runtimeOutput.insertTextAtCaret("[runtime] started: " + command + "\n");
}

void MainComponent::stopRuntime()
{
    if (runtimeProcess != nullptr)
    {
        runtimeProcess->kill();
        runtimeProcess.reset();
    }

    if (runtimeTempFile.existsAsFile())
        runtimeTempFile.deleteFile();

    runtimeRunning = false;
    playButton.setToggleState(false, juce::dontSendNotification);
    syncTransportFromUi(true);
    runtimeOutput.insertTextAtCaret("[runtime] transport stopped\n");
}

void MainComponent::pollRuntimeOutput()
{
    if (runtimeProcess == nullptr)
        return;

    char buffer[2048] = {};
    for (;;)
    {
        const auto numRead = runtimeProcess->readProcessOutput(buffer, static_cast<int>(sizeof(buffer) - 1));
        if (numRead <= 0)
            break;

        buffer[numRead] = '\0';
        runtimeOutput.moveCaretToEnd();
        runtimeOutput.insertTextAtCaret(juce::String::fromUTF8(buffer));
    }

    if (!runtimeProcess->isRunning())
    {
        const auto exitCode = runtimeProcess->getExitCode();
        runtimeOutput.moveCaretToEnd();
        runtimeOutput.insertTextAtCaret("\n[runtime] exited with code " + juce::String(static_cast<int>(exitCode)) + "\n");
        runtimeProcess.reset();
        runtimeRunning = false;
    }
}

juce::String MainComponent::buildSplitSourceForRuntime() const
{
    if (shouldRunSharedSource())
        return sharedEditor.getText();

    return localCacheForCurrentPlayer();
}

bool MainComponent::shouldRunSharedSource() const
{
    return runSharedOnExecute;
}

void MainComponent::hideLegacySoundControls()
{
    for (auto* c : { static_cast<juce::Component*>(&nesLabel),
                     static_cast<juce::Component*>(&pulse1DutyBox),
                     static_cast<juce::Component*>(&pulse2DutyBox),
                     static_cast<juce::Component*>(&noiseModeButton),
                     static_cast<juce::Component*>(&noiseFreqSlider),
                     static_cast<juce::Component*>(&envDecaySlider),
                     static_cast<juce::Component*>(&vibratoDepthSlider),
                     static_cast<juce::Component*>(&vibratoRateSlider),
                     static_cast<juce::Component*>(&sweepSlider),
                     static_cast<juce::Component*>(&kickLevelSlider),
                     static_cast<juce::Component*>(&snareLevelSlider),
                     static_cast<juce::Component*>(&hatLevelSlider),
                     static_cast<juce::Component*>(&kickToneSlider),
                     static_cast<juce::Component*>(&snareToneSlider),
                     static_cast<juce::Component*>(&hatToneSlider) })
    {
        c->setVisible(false);
        c->setInterceptsMouseClicks(false, false);
    }
}

void MainComponent::mouseDown(const juce::MouseEvent& event)
{
    auto* component = event.eventComponent;
    if (component == nullptr)
        return;

    if (component == &topContentBumper || topContentBumper.isParentOf(component))
    {
        activeBumper = ActiveBumper::topContent;
        dragStartPos = event.getScreenY();
        dragStartRatio = topPanelRatio;
        return;
    }

    if (component == &topPaneBumper || topPaneBumper.isParentOf(component))
    {
        activeBumper = ActiveBumper::topPane;
        dragStartPos = event.getScreenX();
        dragStartRatio = topPaneRatio;
        return;
    }

    if (component == &editorBottomBumper || editorBottomBumper.isParentOf(component))
    {
        activeBumper = ActiveBumper::editorBottom;
        dragStartPos = event.getScreenY();
        dragStartRatio = editorBottomRatio;
        return;
    }

    if (component == &editorPaneBumper || editorPaneBumper.isParentOf(component))
    {
        activeBumper = ActiveBumper::editorPane;
        dragStartPos = event.getScreenX();
        dragStartRatio = editorPaneRatio;
        return;
    }

    if (component == &bottomPaneBumper || bottomPaneBumper.isParentOf(component))
    {
        activeBumper = ActiveBumper::bottomPane;
        dragStartPos = event.getScreenX();
        dragStartRatio = bottomPaneRatio;
        return;
    }

    if (component == &sharedEditor || sharedEditor.isParentOf(component))
    {
        runSharedOnExecute = true;
        rebuildSplitProgramsFromText();
        updateRunTargetUi();
        repaint();
        return;
    }

    if (component == &localEditor || localEditor.isParentOf(component))
    {
        runSharedOnExecute = false;
        rebuildSplitProgramsFromText();
        updateRunTargetUi();
        repaint();
    }
}

void MainComponent::mouseDrag(const juce::MouseEvent& event)
{
    if (activeBumper == ActiveBumper::none)
        return;

    const auto bounds = getLocalBounds();
    if (activeBumper == ActiveBumper::topContent)
    {
        const auto delta = event.getScreenY() - dragStartPos;
        topPanelRatio = juce::jlimit(0.16f, 0.58f, dragStartRatio + (static_cast<float>(delta) / juce::jmax(1.0f, static_cast<float>(bounds.getHeight()))));
        topPanelRatio = juce::jmin(topPanelRatio, editorBottomRatio - 0.14f);
    }
    else if (activeBumper == ActiveBumper::topPane)
    {
        const auto delta = event.getScreenX() - dragStartPos;
        topPaneRatio =
            juce::jlimit(0.30f, 0.70f, dragStartRatio + (static_cast<float>(delta) / juce::jmax(1.0f, static_cast<float>(bounds.getWidth()))));
    }
    else if (activeBumper == ActiveBumper::editorBottom)
    {
        const auto delta = event.getScreenY() - dragStartPos;
        editorBottomRatio = juce::jlimit(topPanelRatio + 0.14f,
                                         0.92f,
                                         dragStartRatio + (static_cast<float>(delta) / juce::jmax(1.0f, static_cast<float>(bounds.getHeight()))));
    }
    else if (activeBumper == ActiveBumper::editorPane)
    {
        const auto delta = event.getScreenX() - dragStartPos;
        editorPaneRatio =
            juce::jlimit(0.30f, 0.70f, dragStartRatio + (static_cast<float>(delta) / juce::jmax(1.0f, static_cast<float>(bounds.getWidth()))));
    }
    else if (activeBumper == ActiveBumper::bottomPane)
    {
        const auto delta = event.getScreenX() - dragStartPos;
        bottomPaneRatio =
            juce::jlimit(0.30f, 0.70f, dragStartRatio + (static_cast<float>(delta) / juce::jmax(1.0f, static_cast<float>(bounds.getWidth()))));
    }

    resized();
    repaint();
}

void MainComponent::mouseUp(const juce::MouseEvent&)
{
    activeBumper = ActiveBumper::none;
}

bool MainComponent::keyPressed(const juce::KeyPress& key, juce::Component*)
{
    if (key.getKeyCode() != juce::KeyPress::F6Key)
        return false;

    runSharedOnExecute = !runSharedOnExecute;
    if (runSharedOnExecute)
        sharedEditor.grabKeyboardFocus();
    else
        localEditor.grabKeyboardFocus();

    rebuildSplitProgramsFromText();
    updateRunTargetUi();
    repaint();
    return true;
}

double MainComponent::currentTransportBeat() const
{
#if COOP_HAS_ABLETON_LINK
    if (linkSession != nullptr && linkSession->isEnabled())
    {
        const auto state = linkSession->captureAppSessionState();
        const auto now = linkSession->clock().micros();
        return juce::jmax(0.0, state.beatAtTime(now, 4.0));
    }
#endif

    if (!transportState.playing)
        return juce::jmax(0.0, transportState.beatAnchor);

    const auto nowMs = static_cast<double>(juce::Time::currentTimeMillis());
    const auto startMs = static_cast<double>(transportState.startTimeMsUtc);
    const auto msPerBeat = 60000.0 / juce::jmax(1.0, transportState.bpm);
    const auto elapsedBeats = (nowMs - startMs) / msPerBeat;
    return juce::jmax(0.0, transportState.beatAnchor + elapsedBeats);
}

void MainComponent::syncTransportFromUi(bool markDirty)
{
#if COOP_HAS_ABLETON_LINK
    if (linkSession != nullptr && linkSession->isEnabled())
    {
        auto state = linkSession->captureAppSessionState();
        const auto now = linkSession->clock().micros();
        const auto nextBpm = bpmSlider.getValue();
        const auto nextPlaying = playButton.getToggleState();
        const auto nextCountIn = countInButton.getToggleState();
        const auto wasPlaying = state.isPlaying();
        const auto beatNow = state.beatAtTime(now, 4.0);

        state.setTempo(nextBpm, now);

        if (nextPlaying != wasPlaying)
        {
            if (nextPlaying)
            {
                auto startTime = now;
                if (nextCountIn)
                {
                    const auto beatsDelay = 4.0;
                    startTime = now + std::chrono::microseconds(
                                          static_cast<int64_t>(std::llround((60.0 / nextBpm) * beatsDelay * 1000000.0)));
                }

                state.setIsPlayingAndRequestBeatAtTime(true, startTime, beatNow, 4.0);
            }
            else
            {
                state.setIsPlaying(false, now);
            }
        }

        linkSession->commitAppSessionState(state);
        syncTransportFromLinkSession(false);

        transportState.countIn = nextCountIn;
        updateAudioTransportState();
        if (markDirty)
            transportDirty = true;

        updateClockLabel();
        return;
    }
#endif

    const auto nowMs = juce::Time::currentTimeMillis();
    const auto prevPlaying = transportState.playing;
    const auto prevBpm = transportState.bpm;
    const auto nextBpm = bpmSlider.getValue();
    const auto nextPlaying = playButton.getToggleState();
    const auto nextCountIn = countInButton.getToggleState();

    auto beatNow = currentTransportBeat();

    transportState.bpm = nextBpm;
    transportState.countIn = nextCountIn;

    if (prevBpm != nextBpm || prevPlaying != nextPlaying)
    {
        if (nextPlaying)
        {
            const auto delayMs = nextCountIn ? static_cast<int64_t>(std::llround((60000.0 / nextBpm) * 4.0)) : 0;
            transportState.beatAnchor = juce::jmax(0.0, beatNow);
            transportState.startTimeMsUtc = nowMs + delayMs;
        }
        else
        {
            transportState.beatAnchor = juce::jmax(0.0, beatNow);
            transportState.startTimeMsUtc = nowMs;
        }
    }
    else if (transportState.startTimeMsUtc == 0)
    {
        transportState.startTimeMsUtc = nowMs;
    }

    transportState.playing = nextPlaying;
    playButton.setButtonText(nextPlaying ? "Stop" : "Play");

    updateAudioTransportState();

    if (markDirty)
        transportDirty = true;

    updateClockLabel();
}

void MainComponent::updateClockLabel()
{
    const auto beat = currentTransportBeat();
    auto text = "Beat " + juce::String(beat, 3);

#if COOP_HAS_ABLETON_LINK
    if (linkSession != nullptr)
    {
        text << "  peers:" << juce::String(static_cast<int>(linkSession->numPeers()));
        linkStatusLabel.setText("Link status: " + juce::String(linkSession->isEnabled() ? "on" : "off") +
                                    " | start/stop sync: " +
                                    juce::String(linkSession->isStartStopSyncEnabled() ? "on" : "off"),
                                juce::dontSendNotification);
    }
#else
    linkStatusLabel.setText("Link status: unavailable", juce::dontSendNotification);
#endif

    if (transportState.playing && transportState.startTimeMsUtc > juce::Time::currentTimeMillis())
    {
        const auto remainMs = transportState.startTimeMsUtc - juce::Time::currentTimeMillis();
        text << "  (count-in " << juce::String(remainMs / 1000.0, 2) << "s)";
    }

    clockLabel.setText(text, juce::dontSendNotification);
}

void MainComponent::updateRunTargetUi()
{
    const bool runShared = shouldRunSharedSource();
    runButton.setButtonText(runShared ? "Run Shared" : "Run Local");
    evalTargetLabel.setText("Eval target: " + juce::String(runShared ? "Shared pane" : "Local player pane"),
                            juce::dontSendNotification);
    sharedTitle.setColour(juce::Label::textColourId,
                          runShared ? juce::Colour::fromRGB(22, 32, 44) : juce::Colour::fromRGB(118, 128, 139));
    localTitle.setColour(juce::Label::textColourId,
                         runShared ? juce::Colour::fromRGB(118, 128, 139) : juce::Colour::fromRGB(22, 32, 44));
    runButton.setColour(juce::TextButton::buttonColourId,
                        runShared ? juce::Colour::fromRGB(210, 226, 241) : juce::Colour::fromRGB(234, 224, 209));
    runButton.setColour(juce::TextButton::buttonOnColourId,
                        runShared ? juce::Colour::fromRGB(189, 212, 234) : juce::Colour::fromRGB(220, 208, 188));
}

void MainComponent::updateAudioTransportState()
{
    audioBpm.store(transportState.bpm);
    audioBeatAnchor.store(transportState.beatAnchor);
    audioStartTimeMsUtc.store(transportState.startTimeMsUtc);
    audioPlaying.store(transportState.playing);
}

void MainComponent::rebuildStepMarkers(const juce::String& source, std::vector<StepMarker>& outMarkers)
{
    outMarkers.clear();
    int charPos = 0;
    auto lines = juce::StringArray::fromLines(source);
    for (const auto& rawLine : lines)
    {
        const auto line = rawLine.trim();
        const int lineStart = charPos;
        const int lineEnd = charPos + rawLine.length();
        charPos += rawLine.length() + 1;

        if (line.isEmpty() || line.startsWithChar('#'))
            continue;

        auto tokens = juce::StringArray::fromTokens(line, " \t", "");
        tokens.trim();
        tokens.removeEmptyStrings();
        if (tokens.size() < 2)
            continue;

        const auto op = tokens[0].toLowerCase();
        if (op != "note" && op != "randnote" && op != "choice" && op != "markov" && op != "trigger" && op != "break" && op != "drill"
            && op != "stutter" && op != "scramble" && op != "rotate" && op != "mod")
            continue;

        const int step = tokens[1].getIntValue();
        int lane = 0;
        if (tokens.size() >= 3 && tokens[2].containsOnly("-0123456789"))
            lane = tokens[2].getIntValue();
        else if (tokens.size() >= 4 && tokens[3].containsOnly("-0123456789"))
            lane = tokens[3].getIntValue();

        StepMarker marker;
        marker.step = step;
        marker.lane = lane;
        marker.charStart = juce::jmax(0, lineStart);
        marker.charEnd = juce::jmax(marker.charStart, lineEnd);
        outMarkers.push_back(marker);
    }
}

void MainComponent::drawExecutionMarkers(juce::Graphics& g,
                                         juce::TextEditor& editor,
                                         const std::vector<StepMarker>& markers,
                                         int64_t absoluteStep,
                                         juce::Colour colour) const
{
    if (markers.empty())
        return;

    const SplitProgram* program = (&editor == &sharedEditor) ? &sharedProgram : &localProgram;
    if (program->steps <= 0)
        return;

    const auto clipBounds = editor.getBounds().reduced(2);
    g.saveState();
    g.reduceClipRegion(clipBounds);

    const auto steps = juce::jmax(1, program->steps);
    for (const auto& marker : markers)
    {
        const int markerStepNorm = ((marker.step % steps) + steps) % steps;
        const int laneStep = stepForLaneAtAbsoluteStep(*program, marker.lane, absoluteStep);
        const int laneStepNorm = ((laneStep % steps) + steps) % steps;
        if (markerStepNorm != laneStepNorm)
            continue;

        auto startRect = editor.getCaretRectangleForCharIndex(marker.charStart).translated(editor.getX(), editor.getY());
        auto endRect = editor.getCaretRectangleForCharIndex(marker.charEnd).translated(editor.getX(), editor.getY());
        const int y = startRect.getY();
        const int h = juce::jmax(startRect.getHeight(), 16);
        int x = startRect.getX();
        int w = std::abs(endRect.getX() - startRect.getX());
        if (w < 20)
        {
            x = editor.getX() + 6;
            w = editor.getWidth() - 12;
        }
        auto r = juce::Rectangle<int>(x, y, w, h).getIntersection(clipBounds);
        if (r.isEmpty())
            continue;

        g.setColour(colour.withAlpha(0.18f));
        g.fillRoundedRectangle(r.toFloat(), 3.0f);
        g.setColour(colour.withAlpha(0.65f));
        g.drawRoundedRectangle(r.toFloat(), 3.0f, 1.0f);
    }
    g.restoreState();
}

void MainComponent::rebuildSplitProgramsFromText()
{
    SplitProgram parsedShared;
    SplitProgram parsedLocal;
    juce::String sharedError;
    juce::String localError;

    const bool sharedOk = compileSplitProgram(sharedEditor.getText(), parsedShared, sharedError);
    const bool localOk = compileSplitProgram(localCacheForCurrentPlayer(), parsedLocal, localError);

    if (!sharedOk)
    {
        parsedShared.events.clear();
        SplitEvent fallback;
        fallback.type = SplitEvent::Type::note;
        fallback.step = 0;
        fallback.lane = 0;
        fallback.noteList = { 60, 64, 67, 72, 67, 64, 62, 65 };
        parsedShared.events.push_back(fallback);
    }

    if (!localOk)
    {
        parsedLocal.events.clear();
        SplitEvent fallback;
        fallback.type = SplitEvent::Type::note;
        fallback.step = 0;
        fallback.lane = 0;
        fallback.noteList = { 36, -1, 36, -1, 43, -1, 41, -1 };
        parsedLocal.events.push_back(fallback);
    }

    {
        const juce::SpinLock::ScopedLockType lock(splitProgramLock);
    sharedProgram = std::move(parsedShared);
    localProgram = std::move(parsedLocal);
    rebuildStepMarkers(sharedEditor.getText(), sharedStepMarkers);
    rebuildStepMarkers(localCacheForCurrentPlayer(), localStepMarkers);
    }

    const auto sourceBpm = shouldRunSharedSource() ? sharedProgram.bpm : localProgram.bpm;
    const auto clampedBpm = juce::jlimit(20.0, 320.0, sourceBpm);
    transportState.bpm = clampedBpm;
    bpmSlider.setValue(clampedBpm, juce::dontSendNotification);
#if COOP_HAS_ABLETON_LINK
    if (linkSession != nullptr && linkSession->isEnabled())
    {
        auto state = linkSession->captureAppSessionState();
        const auto now = linkSession->clock().micros();
        state.setTempo(clampedBpm, now);
        linkSession->commitAppSessionState(state);
    }
#endif
    updateAudioTransportState();
    updateClockLabel();

    logSplitCompileResult("shared", sharedError);
    logSplitCompileResult("local", localError);
}

void MainComponent::logSplitCompileResult(const juce::String& sourceName, const juce::String& errorText)
{
    if (errorText.isNotEmpty())
    {
        runtimeOutput.moveCaretToEnd();
        runtimeOutput.insertTextAtCaret("[split] " + sourceName + " parse error: " + errorText + "\n");
    }
}

bool MainComponent::compileSplitProgram(const juce::String& source, SplitProgram& out, juce::String& errorText) const
{
    out = SplitProgram {};
    errorText.clear();

    auto isNumericToken = [] (const juce::String& token) -> bool
    {
        const auto t = token.trim();
        if (t.isEmpty())
            return false;
        char* end = nullptr;
        std::strtod(t.toRawUTF8(), &end);
        return end != nullptr && *end == '\0';
    };

    auto tokenizeLine = [] (const juce::String& line) -> juce::StringArray
    {
        juce::StringArray tokens;
        juce::String current;
        int bracketDepth = 0;

        for (int i = 0; i < line.length(); ++i)
        {
            const auto c = line[i];
            const bool isSpace = juce::CharacterFunctions::isWhitespace(c);

            if (c == '[')
                ++bracketDepth;
            if (c == ']')
                bracketDepth = juce::jmax(0, bracketDepth - 1);

            if (isSpace && bracketDepth == 0)
            {
                if (current.isNotEmpty())
                {
                    tokens.add(current.trim());
                    current.clear();
                }
                continue;
            }

            current << juce::String::charToString(c);
        }

        if (current.isNotEmpty())
            tokens.add(current.trim());
        return tokens;
    };

    auto parseIntToken = [] (const juce::String& t, int& value) -> bool
    {
        const auto s = t.trim();
        if (s.isEmpty())
            return false;
        if (!s.containsOnly("+-0123456789"))
            return false;
        value = s.getIntValue();
        return true;
    };

    juce::StringArray lines;
    lines.addLines(source);
    for (int lineIdx = 0; lineIdx < lines.size(); ++lineIdx)
    {
        auto line = lines[lineIdx].upToFirstOccurrenceOf("#", false, false).trim();
        if (line.isEmpty())
            continue;

        const auto t = tokenizeLine(line);
        if (t.isEmpty())
            continue;

        const auto op = t[0].toLowerCase();

        if (op == "split" || op == "language" || op == "swing" || op == "barloop" || op == "loopbars" || op == "transport")
        {
            continue;
        }

        if (op == "section")
        {
            if (t.size() < 3)
            {
                errorText = "line " + juce::String(lineIdx + 1) + ": section needs name cycles";
                return false;
            }

            int cycles = 0;
            if (!parseIntToken(t[2], cycles) || cycles <= 0)
            {
                errorText = "line " + juce::String(lineIdx + 1) + ": invalid section cycles";
                return false;
            }

            SplitSection s;
            s.name = t[1].toLowerCase();
            s.cycles = juce::jmax(1, cycles);
            out.sections.push_back(std::move(s));
            continue;
        }

        if (op == "tempo")
        {
            if (t.size() < 2 || !isNumericToken(t[1]))
            {
                errorText = "line " + juce::String(lineIdx + 1) + ": invalid tempo";
                return false;
            }
            out.bpm = juce::jlimit(20.0, 320.0, t[1].getDoubleValue());
            continue;
        }

        if (op == "steps")
        {
            int steps = 0;
            if (t.size() < 2 || !parseIntToken(t[1], steps) || steps <= 0)
            {
                errorText = "line " + juce::String(lineIdx + 1) + ": invalid steps";
                return false;
            }
            out.steps = juce::jlimit(1, 256, steps);
            continue;
        }

        if (op == "lanesteps")
        {
            int lane = 0;
            int steps = 0;
            if (t.size() < 3 || !parseIntToken(t[1], lane) || !parseIntToken(t[2], steps) || lane < 0 || steps <= 0)
            {
                errorText = "line " + juce::String(lineIdx + 1) + ": invalid laneSteps";
                return false;
            }
            out.laneSteps[lane] = juce::jlimit(1, 256, steps);
            continue;
        }

        if (op == "drill")
        {
            if (t.size() < 5)
            {
                errorText = "line " + juce::String(lineIdx + 1) + ": drill needs step lane eventId hits";
                return false;
            }

            int step = 0;
            int lane = 0;
            int hits = 0;
            if (!parseIntToken(t[1], step) || !parseIntToken(t[2], lane) || !parseIntToken(t[4], hits))
            {
                errorText = "line " + juce::String(lineIdx + 1) + ": invalid drill args";
                return false;
            }

            float velocity = 1.0f;
            int qualStart = 5;
            if (t.size() > 5 && isNumericToken(t[5]))
            {
                velocity = t[5].getFloatValue();
                qualStart = 6;
            }

            for (int i = 0; i < juce::jmax(1, hits); ++i)
            {
                SplitEvent e;
                e.type = SplitEvent::Type::trigger;
                e.step = step + i;
                e.lane = lane;
                e.eventId = t[3];
                e.velocity = juce::jlimit(0.0f, 1.0f, velocity);
                if (!parseEventQualifiers(t, qualStart, e.conditions))
                {
                    errorText = "line " + juce::String(lineIdx + 1) + ": invalid drill qualifiers";
                    return false;
                }
                out.events.push_back(std::move(e));
            }

            continue;
        }

        if (op == "break")
        {
            if (t.size() < 4)
            {
                errorText = "line " + juce::String(lineIdx + 1) + ": break needs start lane pattern";
                return false;
            }

            int start = 0;
            int lane = 0;
            if (!parseIntToken(t[1], start) || !parseIntToken(t[2], lane))
            {
                errorText = "line " + juce::String(lineIdx + 1) + ": invalid break args";
                return false;
            }

            float velocity = 1.0f;
            int qualStart = 4;
            if (t.size() > 4 && isNumericToken(t[4]))
            {
                velocity = t[4].getFloatValue();
                qualStart = 5;
            }

            const auto pattern = t[3];
            for (int i = 0; i < pattern.length(); ++i)
            {
                juce::String evId;
                switch (juce::CharacterFunctions::toLowerCase(pattern[i]))
                {
                    case 'k': evId = "kick"; break;
                    case 's': evId = "snare"; break;
                    case 'h': evId = "hat"; break;
                    default: break;
                }

                if (evId.isEmpty())
                    continue;

                SplitEvent e;
                e.type = SplitEvent::Type::trigger;
                e.step = start + i;
                e.lane = lane;
                e.eventId = evId;
                e.velocity = juce::jlimit(0.0f, 1.0f, velocity);
                if (!parseEventQualifiers(t, qualStart, e.conditions))
                {
                    errorText = "line " + juce::String(lineIdx + 1) + ": invalid break qualifiers";
                    return false;
                }
                out.events.push_back(std::move(e));
            }

            continue;
        }

        if (op == "trigger" || op == "note" || op == "randnote" || op == "choicenote" || op == "markovnote")
        {
            SplitEvent e;
            int idx = 4;

            if (t.size() < 4)
            {
                errorText = "line " + juce::String(lineIdx + 1) + ": missing event arguments";
                return false;
            }

            if (!parseIntToken(t[1], e.step) || !parseIntToken(t[2], e.lane))
            {
                errorText = "line " + juce::String(lineIdx + 1) + ": invalid step/lane";
                return false;
            }

            if (op == "trigger")
            {
                e.type = SplitEvent::Type::trigger;
                e.eventId = t[3];
            }
            else if (op == "note")
            {
                e.type = SplitEvent::Type::note;
                const auto noteToken = t[3].trim();
                if (noteToken.startsWith("[") && noteToken.endsWith("]"))
                {
                    auto list = noteToken.fromFirstOccurrenceOf("[", false, false)
                                    .upToLastOccurrenceOf("]", false, false);
                    juce::StringArray notes;
                    notes.addTokens(list, ", \t\r\n", "");
                    notes.trim();
                    notes.removeEmptyStrings();
                    for (const auto& n : notes)
                    {
                        const auto parsed = parseNoteTokenToMidi(n);
                        if (parsed != -1000)
                            e.noteList.push_back(parsed);
                    }

                    if (e.noteList.empty())
                    {
                        errorText = "line " + juce::String(lineIdx + 1) + ": empty note list";
                        return false;
                    }
                }
                else
                {
                    const auto midi = parseNoteTokenToMidi(noteToken);
                    if (midi == -1000)
                    {
                        errorText = "line " + juce::String(lineIdx + 1) + ": invalid note token";
                        return false;
                    }
                    e.midi = midi;
                }
            }
            else if (op == "randnote")
            {
                e.type = SplitEvent::Type::randNote;
                if (t.size() < 5 || !parseIntToken(t[3], e.minMidi) || !parseIntToken(t[4], e.maxMidi))
                {
                    errorText = "line " + juce::String(lineIdx + 1) + ": randnote needs min max";
                    return false;
                }
                idx = 5;
            }
            else if (op == "choicenote")
            {
                e.type = SplitEvent::Type::choiceNote;
                const auto list = t[3];
                juce::StringArray pairs;
                pairs.addTokens(list, ",", "");
                pairs.trim();
                pairs.removeEmptyStrings();
                for (const auto& p : pairs)
                {
                    const auto noteText = p.upToFirstOccurrenceOf(":", false, false).trim();
                    const auto weightText = p.fromFirstOccurrenceOf(":", false, false).trim();
                    const int midi = parseNoteTokenToMidi(noteText);
                    const float weight = weightText.isNotEmpty() ? weightText.getFloatValue() : 1.0f;
                    if (midi != -1000 && weight > 0.0f)
                        e.weightedNotes.push_back({ midi, weight });
                }

                if (e.weightedNotes.empty())
                {
                    errorText = "line " + juce::String(lineIdx + 1) + ": invalid choicenote list";
                    return false;
                }
            }
            else if (op == "markovnote")
            {
                e.type = SplitEvent::Type::markovNote;
                if (t.size() < 9 || !parseIntToken(t[3], e.minMidi) || !parseIntToken(t[4], e.maxMidi)
                    || !parseIntToken(t[5], e.markovStartNote))
                {
                    errorText = "line " + juce::String(lineIdx + 1) + ": invalid markovnote arguments";
                    return false;
                }
                e.pDown = t[6].getFloatValue();
                e.pStay = t[7].getFloatValue();
                e.pUp = t[8].getFloatValue();
                idx = 9;
            }

            if (t.size() > idx && isNumericToken(t[idx]))
            {
                e.velocity = juce::jlimit(0.0f, 1.0f, t[idx].getFloatValue());
                ++idx;
            }

            if (t.size() > idx && isNumericToken(t[idx]))
                ++idx; // durationBeats not used by the internal synth yet

            if (t.size() > idx)
            {
                const auto maybeId = t[idx].toLowerCase();
                if (maybeId != "chance" && maybeId != "every" && maybeId != "notevery" && maybeId != "notEvery"
                    && maybeId != "from" && maybeId != "to" && maybeId != "section")
                {
                    e.eventId = t[idx];
                    ++idx;
                }
            }

            if (!parseEventQualifiers(t, idx, e.conditions))
            {
                errorText = "line " + juce::String(lineIdx + 1) + ": invalid qualifiers";
                return false;
            }

            out.events.push_back(std::move(e));
            continue;
        }

        if (op == "scramble" || op == "rotate" || op == "stutter" || op == "mod")
        {
            SplitMutation m;

            if (op == "scramble")
            {
                m.type = SplitMutation::Type::scramble;
                if (t.size() < 2 || !parseIntToken(t[1], m.lane))
                {
                    errorText = "line " + juce::String(lineIdx + 1) + ": scramble needs lane";
                    return false;
                }
                m.step = -1;
                int idx = 2;
                if (t.size() > 2 && isNumericToken(t[2]))
                {
                    m.value = t[2].getFloatValue();
                    idx = 3;
                }
                if (!parseEventQualifiers(t, idx, m.conditions))
                {
                    errorText = "line " + juce::String(lineIdx + 1) + ": invalid scramble qualifiers";
                    return false;
                }
            }
            else if (op == "rotate")
            {
                m.type = SplitMutation::Type::rotate;
                if (t.size() < 3 || !parseIntToken(t[1], m.lane) || !parseIntToken(t[2], m.amount))
                {
                    errorText = "line " + juce::String(lineIdx + 1) + ": rotate needs lane amount";
                    return false;
                }
                m.step = -1;
                int idx = 3;
                if (t.size() > 3 && isNumericToken(t[3]))
                {
                    m.value = t[3].getFloatValue();
                    idx = 4;
                }
                if (!parseEventQualifiers(t, idx, m.conditions))
                {
                    errorText = "line " + juce::String(lineIdx + 1) + ": invalid rotate qualifiers";
                    return false;
                }
            }
            else if (op == "stutter")
            {
                m.type = SplitMutation::Type::stutter;
                if (t.size() < 4 || !parseIntToken(t[1], m.lane) || !parseIntToken(t[3], m.amount))
                {
                    errorText = "line " + juce::String(lineIdx + 1) + ": stutter needs lane eventId hits";
                    return false;
                }
                m.step = -1;
                m.eventId = t[2];
                int idx = 4;
                if (t.size() > 4 && isNumericToken(t[4]))
                {
                    m.value = t[4].getFloatValue();
                    idx = 5;
                }
                if (!parseEventQualifiers(t, idx, m.conditions))
                {
                    errorText = "line " + juce::String(lineIdx + 1) + ": invalid stutter qualifiers";
                    return false;
                }
            }
            else
            {
                m.type = SplitMutation::Type::mod;
                if (t.size() < 5 || !parseIntToken(t[1], m.step) || !parseIntToken(t[2], m.lane))
                {
                    errorText = "line " + juce::String(lineIdx + 1) + ": mod needs step lane target value";
                    return false;
                }
                m.target = t[3].toLowerCase();
                m.value = t[4].getFloatValue();
                int idx = 5;
                if (t.size() > 5 && isNumericToken(t[5]))
                {
                    m.rampBeats = juce::jmax(0.0f, t[5].getFloatValue());
                    idx = 6;
                }
                if (!parseEventQualifiers(t, idx, m.conditions))
                {
                    errorText = "line " + juce::String(lineIdx + 1) + ": invalid mod qualifiers";
                    return false;
                }
            }

            out.mutations.push_back(std::move(m));
            continue;
        }
    }

    std::sort(out.events.begin(), out.events.end(), [] (const SplitEvent& a, const SplitEvent& b)
    {
        if (a.step != b.step)
            return a.step < b.step;
        return a.lane < b.lane;
    });

    if (out.sections.empty())
    {
        SplitSection fallback;
        fallback.name = "main";
        fallback.cycles = 0;
        out.sections.push_back(std::move(fallback));
    }

    return true;
}

bool MainComponent::parseEventQualifiers(const juce::StringArray& tokens, int startIndex, SplitConditions& conditions)
{
    for (int i = startIndex; i < tokens.size(); ++i)
    {
        const auto key = tokens[i].toLowerCase();
        if (key == "chance")
        {
            if (i + 1 >= tokens.size())
                return false;
            conditions.chance = juce::jlimit(0.0f, 1.0f, tokens[++i].getFloatValue());
        }
        else if (key == "every")
        {
            if (i + 1 >= tokens.size())
                return false;
            conditions.every = juce::jmax(1, tokens[++i].getIntValue());
        }
        else if (key == "notevery" || key == "notEvery")
        {
            if (i + 1 >= tokens.size())
                return false;
            conditions.notEvery = juce::jmax(1, tokens[++i].getIntValue());
        }
        else if (key == "from")
        {
            if (i + 1 >= tokens.size())
                return false;
            conditions.fromCycle = juce::jmax(1, tokens[++i].getIntValue());
        }
        else if (key == "to")
        {
            if (i + 1 >= tokens.size())
                return false;
            conditions.toCycle = juce::jmax(1, tokens[++i].getIntValue());
        }
        else if (key == "section")
        {
            if (i + 1 < tokens.size())
                conditions.sectionName = tokens[++i].toLowerCase();
        }
        else if (key.isNotEmpty() && key.containsOnly("0123456789.-+"))
        {
            conditions.chance = juce::jlimit(0.0f, 1.0f, key.getFloatValue());
        }
    }

    return true;
}

int MainComponent::stepForLaneAtAbsoluteStep(const SplitProgram& program, int lane, int64_t absoluteStep)
{
    int laneStepCount = program.steps;
    if (const auto it = program.laneSteps.find(lane); it != program.laneSteps.end())
        laneStepCount = it->second;
    laneStepCount = juce::jmax(1, laneStepCount);

    int laneStep = static_cast<int>(absoluteStep % static_cast<int64_t>(laneStepCount));
    if (laneStep < 0)
        laneStep += laneStepCount;
    return laneStep;
}

juce::String MainComponent::sectionAtCycle(const SplitProgram& program, int64_t cycle)
{
    if (program.sections.empty())
        return {};

    const auto normalizedCycle = juce::jmax<int64_t>(0, cycle);
    int total = 0;
    for (const auto& s : program.sections)
    {
        if (s.cycles > 0)
            total += s.cycles;
    }

    if (total <= 0)
        return program.sections.front().name;

    int within = static_cast<int>(normalizedCycle % static_cast<int64_t>(total));
    for (const auto& s : program.sections)
    {
        const int span = juce::jmax(1, s.cycles);
        if (within < span)
            return s.name;
        within -= span;
    }

    return program.sections.back().name;
}

bool MainComponent::conditionAppliesAtStep(const SplitConditions& conditions, int targetStep, int laneStep, int64_t cycle,
                                           const juce::String& activeSection)
{
    if (targetStep >= 0 && targetStep != laneStep)
        return false;

    const auto oneBasedCycle = cycle + 1;
    if (conditions.fromCycle > 1 && oneBasedCycle < conditions.fromCycle)
        return false;
    if (conditions.toCycle > 0 && oneBasedCycle > conditions.toCycle)
        return false;
    if (conditions.every > 1 && (oneBasedCycle % conditions.every) != 0)
        return false;
    if (conditions.notEvery > 0 && (oneBasedCycle % conditions.notEvery) == 0)
        return false;
    if (conditions.sectionName.isNotEmpty() && conditions.sectionName != activeSection.toLowerCase())
        return false;

    if (conditions.chance >= 1.0f)
        return true;

    const auto seed = stableHash(juce::String(targetStep) + ":" + juce::String(static_cast<int>(cycle)) + ":"
                                 + activeSection);
    return deterministicUnitFloat(seed) <= conditions.chance;
}

uint32_t MainComponent::stableHash(const juce::String& text)
{
    uint32_t h = 2166136261u;
    const auto utf = text.toRawUTF8();
    for (int i = 0; utf[i] != '\0'; ++i)
    {
        h ^= static_cast<uint8_t>(utf[i]);
        h *= 16777619u;
    }
    return h;
}

float MainComponent::deterministicUnitFloat(uint32_t seed)
{
    seed ^= (seed << 13);
    seed ^= (seed >> 17);
    seed ^= (seed << 5);
    return static_cast<float>(seed & 0x00ffffffu) / static_cast<float>(0x00ffffffu);
}

int MainComponent::parseNoteTokenToMidi(const juce::String& rawToken)
{
    auto token = rawToken.trim().upToFirstOccurrenceOf(":", false, false).trim().toUpperCase();
    if (token.isEmpty())
        return -1000;

    if (token == "R" || token == "-" || token == "_")
        return -1;

    if (token.containsOnly("0123456789"))
    {
        const int midi = token.getIntValue();
        return juce::isPositiveAndBelow(midi, 128) ? midi : -1000;
    }

    const juce_wchar letter = token[0];
    int semitone = -1;
    switch (letter)
    {
        case 'C': semitone = 0; break;
        case 'D': semitone = 2; break;
        case 'E': semitone = 4; break;
        case 'F': semitone = 5; break;
        case 'G': semitone = 7; break;
        case 'A': semitone = 9; break;
        case 'B': semitone = 11; break;
        default: return -1000;
    }

    int idx = 1;
    if (idx < token.length())
    {
        const juce_wchar accidental = token[idx];
        if (accidental == '#')
        {
            ++semitone;
            ++idx;
        }
        else if (accidental == 'B')
        {
            --semitone;
            ++idx;
        }
    }

    int octave = 4;
    if (idx < token.length())
        octave = token.substring(idx).getIntValue();

    const int midi = (octave + 1) * 12 + semitone;
    return juce::jlimit(0, 127, midi);
}

double MainComponent::midiToHz(int midi)
{
    return juce::MidiMessage::getMidiNoteInHertz(juce::jlimit(0, 127, midi));
}

void MainComponent::writeYmAddressData(uint8_t portBase, uint8_t address, uint8_t data)
{
    OPN2_Write(&ymChip, portBase, address);
    OPN2_Write(&ymChip, portBase + 1, data);
}

void MainComponent::setYmChannelVoice(int channel, int midi, float velocity, bool gate, int algorithm, int ratioPreset,
                                      double detuneSemitones, double release)
{
    if (!juce::isPositiveAndBelow(channel, 6))
        return;

    const uint8_t chReg = static_cast<uint8_t>(channel % 3);
    const uint8_t port = static_cast<uint8_t>(channel < 3 ? 0 : 2);
    const uint8_t keyChannel = static_cast<uint8_t>(channel < 3 ? channel : channel + 1);
    const int note = juce::jlimit(0, 127, static_cast<int>(std::round(static_cast<double>(midi) + detuneSemitones)));

    if (!gate)
    {
        if (ymChannelGate[static_cast<size_t>(channel)])
        {
            OPN2_Write(&ymChip, 0, 0x28);
            OPN2_Write(&ymChip, 1, keyChannel);
            ymChannelGate[static_cast<size_t>(channel)] = false;
            ymChannelMidi[static_cast<size_t>(channel)] = -1;
        }
        return;
    }

    const bool sameNoteHeld = ymChannelGate[static_cast<size_t>(channel)] && ymChannelMidi[static_cast<size_t>(channel)] == note;
    if (sameNoteHeld)
        return;

    static const uint8_t opOffset[4] = { 0x00, 0x08, 0x04, 0x0c };
    static const uint8_t ratioLut[4][4] {
        { 0x01, 0x01, 0x02, 0x01 },
        { 0x01, 0x02, 0x03, 0x01 },
        { 0x01, 0x03, 0x05, 0x01 },
        { 0x00, 0x01, 0x02, 0x01 }
    };

    const auto hz = midiToHz(note);
    const int block = juce::jlimit(0, 7, static_cast<int>(std::floor(std::log2(juce::jmax(1.0, hz / 55.0)))));
    const auto baseHz = 55.0 * std::pow(2.0, static_cast<double>(block));
    const int fnum = juce::jlimit(0, 0x7ff, static_cast<int>(std::round((hz / baseHz) * 1024.0)));

    const int totalLevel = juce::jlimit(0, 127, static_cast<int>(std::round((1.0f - juce::jlimit(0.0f, 1.0f, velocity)) * 80.0f)));
    const int rr = juce::jlimit(0, 15, static_cast<int>(std::round((1.0 - juce::jlimit(0.99, 0.99995, release)) * 300.0)));
    const int fb = juce::jlimit(0, 7, algorithm + 2);
    const int alg = juce::jlimit(0, 7, 4 + algorithm); // favor multi-carrier melodic algorithms

    for (int op = 0; op < 4; ++op)
    {
        const auto off = opOffset[op];
        writeYmAddressData(port, static_cast<uint8_t>(0x30 + off + chReg), ratioLut[ratioPreset][op] & 0x0f); // DT/MUL
        writeYmAddressData(port, static_cast<uint8_t>(0x40 + off + chReg), static_cast<uint8_t>((op == 3) ? totalLevel : (totalLevel + 28))); // TL
        writeYmAddressData(port, static_cast<uint8_t>(0x50 + off + chReg), 0x14); // AR
        writeYmAddressData(port, static_cast<uint8_t>(0x60 + off + chReg), 0x06); // AM/D1R
        writeYmAddressData(port, static_cast<uint8_t>(0x70 + off + chReg), 0x04); // D2R
        writeYmAddressData(port, static_cast<uint8_t>(0x80 + off + chReg), static_cast<uint8_t>(0xf0 | rr)); // SL/RR
    }

    writeYmAddressData(port, static_cast<uint8_t>(0xb0 + chReg), static_cast<uint8_t>(((fb & 0x07) << 3) | (alg & 0x07)));
    writeYmAddressData(port, static_cast<uint8_t>(0xb4 + chReg), 0xc0); // L+R pan, no AMS/PMS
    writeYmAddressData(port, static_cast<uint8_t>(0xa4 + chReg), static_cast<uint8_t>(((block & 0x07) << 3) | ((fnum >> 8) & 0x07)));
    writeYmAddressData(port, static_cast<uint8_t>(0xa0 + chReg), static_cast<uint8_t>(fnum & 0xff));

    OPN2_Write(&ymChip, 0, 0x28);
    OPN2_Write(&ymChip, 1, static_cast<uint8_t>(0xf0 | keyChannel));
    ymChannelGate[static_cast<size_t>(channel)] = true;
    ymChannelMidi[static_cast<size_t>(channel)] = note;
}

void MainComponent::applyStepEvent(int64_t stepIndex)
{
    SplitProgram shared;
    SplitProgram local;
    {
        const juce::SpinLock::ScopedLockType lock(splitProgramLock);
        shared = sharedProgram;
        local = localProgram;
    }

    const int fmAlgorithmIdx = juce::jlimit(0, 3, pulse1DutyIndex.load());
    const int fmRatioIdx = juce::jlimit(0, 3, pulse2DutyIndex.load());
    double stepRelease = envDecayParam.load();
    double stepNoiseFreq = noiseFrequencyParam.load();
    double stepDetune = sweepSemitones.load();
    double stepLfoDepth = vibratoDepthSemitones.load();
    double stepLfoRate = vibratoRateHz.load();

    auto applyGlobalMods = [&] (const SplitProgram& prog)
    {
        const int globalStep = stepForLaneAtAbsoluteStep(prog, 0, stepIndex);
        const int64_t globalCycle = stepIndex / static_cast<int64_t>(juce::jmax(1, prog.steps));
        const auto activeSection = sectionAtCycle(prog, globalCycle);

        for (const auto& m : prog.mutations)
        {
            if (m.type != SplitMutation::Type::mod)
                continue;

            const int laneToCheck = juce::jmax(0, m.lane);
            const int laneStep = stepForLaneAtAbsoluteStep(prog, laneToCheck, stepIndex);
            const int64_t laneStepCount = (prog.laneSteps.count(laneToCheck) > 0) ? prog.laneSteps.at(laneToCheck) : prog.steps;
            const int64_t laneCycle = stepIndex / static_cast<int64_t>(juce::jmax<int64_t>(1, laneStepCount));
            if (!conditionAppliesAtStep(m.conditions, m.step, laneStep, laneCycle, activeSection))
                continue;

            if (m.target.contains("noise") && (m.target.contains("freq") || m.target.contains("hz")))
                stepNoiseFreq = juce::jlimit(200.0, 20000.0, static_cast<double>(m.value));
            else if (m.target.contains("sweep"))
                stepDetune = juce::jlimit(-24.0, 24.0, static_cast<double>(m.value));
            else if (m.target.contains("vibrato") && m.target.contains("depth"))
                stepLfoDepth = juce::jlimit(0.0, 4.0, static_cast<double>(m.value));
            else if (m.target.contains("vibrato") && m.target.contains("rate"))
                stepLfoRate = juce::jlimit(0.0, 20.0, static_cast<double>(m.value));
            else if (m.target.contains("decay") || m.target.contains("env"))
                stepRelease = juce::jlimit(0.990, 0.99995, static_cast<double>(m.value));
            else if (m.target.contains("tempo") || m.target.contains("bpm"))
                audioBpm.store(juce::jlimit(20.0, 320.0, static_cast<double>(m.value)));
            else if (m.target.contains("velocity"))
                stepRelease = juce::jlimit(0.990, 0.99995, stepRelease + (0.0004 * static_cast<double>(m.value - 1.0f)));

            juce::ignoreUnused(globalStep);
        }
    };
    applyGlobalMods(shared);
    applyGlobalMods(local);

    struct LaneResult
    {
        bool hasNote = false;
        int midi = -1;
        float velocity = 0.0f;
        bool hasTrigger = false;
        bool hatTrigger = false;
        bool kickTrigger = false;
        bool snareTrigger = false;
        juce::String triggerId;
    };

    auto quantiseToScale = [] (int midi, int root) -> int
    {
        static const int minorScale[7] = { 0, 2, 3, 5, 7, 8, 10 };
        const int safeMidi = juce::jlimit(0, 127, midi);
        int best = safeMidi;
        int bestDistance = 128;
        for (int oct = -2; oct <= 8; ++oct)
        {
            const int base = root + (12 * oct);
            for (int d : minorScale)
            {
                const int candidate = base + d;
                if (!juce::isPositiveAndBelow(candidate, 128))
                    continue;
                const int distance = std::abs(candidate - safeMidi);
                if (distance < bestDistance)
                {
                    bestDistance = distance;
                    best = candidate;
                }
            }
        }
        return best;
    };

    auto evalLane = [stepIndex, &quantiseToScale] (const SplitProgram& prog, int lane) -> LaneResult
    {
        LaneResult r;
        int laneStepCount = juce::jmax(1, prog.steps);
        if (const auto it = prog.laneSteps.find(lane); it != prog.laneSteps.end())
            laneStepCount = juce::jmax(1, it->second);
        const int laneStep = stepForLaneAtAbsoluteStep(prog, lane, stepIndex);
        const int64_t laneCycle = stepIndex / static_cast<int64_t>(laneStepCount);
        const auto activeSection = sectionAtCycle(prog, stepIndex / static_cast<int64_t>(juce::jmax(1, prog.steps)));
        const int64_t eventTick = juce::jmax<int64_t>(0, laneCycle);

        int rotateAmount = 0;
        bool scramble = false;
        int stutterHits = 1;
        float transposeSemis = 0.0f;
        float velocityScale = 1.0f;

        for (const auto& m : prog.mutations)
        {
            const bool laneMatch = (m.lane < 0) || (m.lane == lane);
            if (!laneMatch)
                continue;
            if (!conditionAppliesAtStep(m.conditions, m.step, laneStep, laneCycle, activeSection))
                continue;

            switch (m.type)
            {
                case SplitMutation::Type::rotate:
                    rotateAmount += m.amount;
                    break;
                case SplitMutation::Type::scramble:
                    scramble = true;
                    break;
                case SplitMutation::Type::stutter:
                    stutterHits = juce::jmax(1, stutterHits + juce::jmax(1, m.amount) - 1);
                    break;
                case SplitMutation::Type::mod:
                    if (m.target.contains("transpose") || m.target.contains("pitch"))
                        transposeSemis += m.value;
                    else if (m.target.contains("velocity") || m.target.contains("gain"))
                        velocityScale *= juce::jmax(0.0f, m.value);
                    break;
            }
        }

        for (const auto& e : prog.events)
        {
            if (e.lane != lane)
                continue;
            bool applies = conditionAppliesAtStep(e.conditions, e.step, laneStep, laneCycle, activeSection);
            if (!applies && e.type == SplitEvent::Type::note && !e.noteList.empty())
                applies = conditionAppliesAtStep(e.conditions, -1, laneStep, laneCycle, activeSection);
            if (!applies)
                continue;

            r.velocity = juce::jmax(r.velocity, e.velocity);
            switch (e.type)
            {
                case SplitEvent::Type::note:
                {
                    int note = e.midi;
                    if (!e.noteList.empty())
                    {
                        const int n = static_cast<int>(e.noteList.size());
                        int idx = laneStep - e.step;
                        idx %= n;
                        if (idx < 0)
                            idx += n;
                        if (scramble)
                        {
                            const auto seed = stableHash(e.eventId + ":scramble:" + juce::String(static_cast<int>(eventTick)));
                            idx = static_cast<int>(std::floor(deterministicUnitFloat(seed) * static_cast<float>(n)));
                        }
                        idx = (idx + rotateAmount) % n;
                        if (idx < 0)
                            idx += n;
                        note = e.noteList[static_cast<size_t>(idx)];
                    }
                    r.hasNote = note >= 0;
                    r.midi = note;
                    break;
                }
                case SplitEvent::Type::randNote:
                {
                    const int lo = juce::jmin(e.minMidi, e.maxMidi);
                    const int hi = juce::jmax(e.minMidi, e.maxMidi);
                    const auto seed = stableHash(e.eventId + ":rand:" + juce::String(static_cast<int>(eventTick)));
                    const auto unit = deterministicUnitFloat(seed);
                    const auto span = juce::jmax(1, hi - lo + 1);
                    r.hasNote = true;
                    r.midi = lo + static_cast<int>(std::floor(unit * static_cast<float>(span)));
                    break;
                }
                case SplitEvent::Type::choiceNote:
                {
                    float sum = 0.0f;
                    for (const auto& w : e.weightedNotes)
                        sum += w.second;
                    if (sum > 0.0f)
                    {
                        const auto seed = stableHash(e.eventId + ":choice:" + juce::String(static_cast<int>(eventTick)));
                        float pick = deterministicUnitFloat(seed) * sum;
                        for (const auto& w : e.weightedNotes)
                        {
                            pick -= w.second;
                            if (pick <= 0.0f)
                            {
                                r.hasNote = true;
                                r.midi = w.first;
                                break;
                            }
                        }
                    }
                    break;
                }
                case SplitEvent::Type::markovNote:
                {
                    int note = juce::jlimit(e.minMidi, e.maxMidi, e.markovStartNote);
                    const int hops = static_cast<int>(juce::jmin<int64_t>(48, eventTick));
                    for (int hop = 0; hop < hops; ++hop)
                    {
                        const auto seed = stableHash(e.eventId + ":markov:" + juce::String(hop) + ":" + juce::String(lane)
                                                     + ":" + juce::String(static_cast<int>(eventTick)));
                        const auto roll = deterministicUnitFloat(seed);
                        if (roll < e.pDown)
                            --note;
                        else if (roll > (e.pDown + e.pStay))
                            ++note;
                    }
                    r.hasNote = true;
                    r.midi = juce::jlimit(e.minMidi, e.maxMidi, note);
                    break;
                }
                case SplitEvent::Type::trigger:
                {
                    r.hasTrigger = true;
                    r.triggerId = e.eventId;
                    const auto id = e.eventId.toLowerCase();
                    if (id.contains("kick"))
                    {
                        r.kickTrigger = true;
                    }
                    else if (id.contains("snare"))
                    {
                        r.snareTrigger = true;
                    }
                    else if (id.contains("hat"))
                    {
                        r.hatTrigger = true;
                    }
                    else if (id.contains("noise"))
                    {
                        r.hatTrigger = true;
                    }
                    break;
                }
            }
        }

        if (r.hasNote)
            r.midi = quantiseToScale(juce::jlimit(0, 127, r.midi + static_cast<int>(std::round(transposeSemis))), 57);
        r.velocity = juce::jlimit(0.0f, 1.0f, r.velocity * velocityScale * static_cast<float>(juce::jmax(1, stutterHits)));

        return r;
    };

    const auto sharedLane0 = evalLane(shared, 0);
    const auto sharedLane1 = evalLane(shared, 1);
    const auto sharedLane2 = evalLane(shared, 2);
    const auto localLane0 = evalLane(local, 0);
    const auto localLane1 = evalLane(local, 1);
    const auto localLane2 = evalLane(local, 2);

    juce::ignoreUnused(fmAlgorithmIdx, fmRatioIdx, stepRelease, stepDetune);
    const bool hasChordRoot = sharedLane0.hasNote;
    const bool hasHarmony = sharedLane1.hasNote;
    const bool hasLead = localLane2.hasNote || sharedLane2.hasNote;
    const bool hasBass = localLane0.hasNote;
    const bool hasCounter = localLane1.hasNote;

    const int chordRoot = hasChordRoot ? sharedLane0.midi : 57;
    const int chordThird = quantiseToScale(chordRoot + 3, 57);
    const int chordFifth = quantiseToScale(chordRoot + 7, 57);
    const int harmony = hasHarmony ? sharedLane1.midi : chordThird;
    const int bass = hasBass ? localLane0.midi : (chordRoot - 12);
    const int lead = localLane2.hasNote ? localLane2.midi : (sharedLane2.hasNote ? sharedLane2.midi : quantiseToScale(chordRoot + 12, 57));
    const float leadVel = localLane2.hasNote ? localLane2.velocity : (sharedLane2.hasNote ? sharedLane2.velocity : 0.0f);
    const int counter = hasCounter ? localLane1.midi : quantiseToScale(chordRoot + 10, 57);

    auto setVoice = [this] (int idx, bool gate, int midi, float vel, double pan)
    {
        if (!juce::isPositiveAndBelow(idx, static_cast<int>(melodicVoices.size())))
            return;
        auto& v = melodicVoices[static_cast<size_t>(idx)];
        v.pan = juce::jlimit(-1.0, 1.0, pan);
        if (gate)
        {
            v.targetFrequency = midiToHz(midi);
            v.targetLevel = juce::jlimit(0.0, 0.45, 0.40 * static_cast<double>(juce::jmax(0.15f, vel)));
        }
        else
        {
            v.targetLevel = 0.0;
        }
    };

    // voice 0 = bass synth, voices 1-3 = chord synth, voice 4 = lead synth, voice 5 = melodic counter synth
    setVoice(0, hasBass, bass - 12, localLane0.velocity, -0.02);
    setVoice(1, hasChordRoot, chordRoot, sharedLane0.velocity, -0.42);
    setVoice(2, hasChordRoot || hasHarmony, harmony, sharedLane1.velocity, 0.00);
    setVoice(3, hasChordRoot, chordFifth, sharedLane0.velocity * 0.85f, 0.42);
    setVoice(4, hasLead, lead, leadVel * 1.25f, 0.34);
    setVoice(5, hasCounter, counter, localLane1.velocity * 0.95f, -0.25);

    const bool kickGate = sharedLane2.kickTrigger;
    const bool snareGate = sharedLane2.snareTrigger || localLane1.snareTrigger;
    const bool noiseGate = sharedLane2.hatTrigger || localLane1.hatTrigger;
    const float noiseVel = juce::jmax(sharedLane2.velocity, localLane1.velocity);
    const auto kickLevel = kickLevelParam.load();
    const auto snareLevel = snareLevelParam.load();
    const auto hatLevel = hatLevelParam.load();
    const auto kickTone = kickToneHzParam.load();
    const auto snareTone = snareToneHzParam.load();
    const auto hatTone = hatToneHzParam.load();

    juce::ignoreUnused(stepNoiseFreq, noiseVel, kickTone, snareTone, hatTone);
    if (kickGate)
    {
        kickPos = 0;
        kickHitGain = static_cast<float>(juce::jlimit(0.1, 1.0, 0.9 * kickLevel));
    }
    if (snareGate)
    {
        snarePos = 0;
        snareHitGain = static_cast<float>(juce::jlimit(0.1, 1.0, 0.9 * snareLevel));
    }
    if (noiseGate)
    {
        hatPos = 0;
        hatHitGain = static_cast<float>(juce::jlimit(0.1, 1.0, 0.9 * hatLevel));
    }

    kickToneHzParam.store(kickTone);
    snareToneHzParam.store(snareTone);
    hatToneHzParam.store(hatTone);

    vibratoDepthSemitones.store(stepLfoDepth);
    vibratoRateHz.store(stepLfoRate);
}

void MainComponent::renderNesChiptuneBlock(juce::AudioBuffer<float>& buffer, int startSample, int numSamples)
{
    if (numSamples <= 0 || audioSampleRate <= 0.0)
        return;

    const auto bpm = audioBpm.load();
    const auto playing = audioPlaying.load();
    const auto nowMs = static_cast<double>(juce::Time::currentTimeMillis());
    const auto startMs = static_cast<double>(audioStartTimeMsUtc.load());
    const auto anchor = audioBeatAnchor.load();
    const auto vibDepthSemis = vibratoDepthSemitones.load();
    const auto vibRate = juce::jmax(0.0, vibratoRateHz.load());
    const auto bassGain = juce::jlimit(0.0, 2.0, bassLevelParam.load());
    const auto chordGain = juce::jlimit(0.0, 2.0, chordLevelParam.load());
    const auto leadGain = juce::jlimit(0.0, 2.0, leadLevelParam.load());
    const auto drumsGain = juce::jlimit(0.0, 2.0, drumsLevelParam.load());
    const auto bassDelaySend = juce::jlimit(0.0, 1.0, bassDelaySendParam.load());
    const auto chordDelaySend = juce::jlimit(0.0, 1.0, chordDelaySendParam.load());
    const auto leadDelaySend = juce::jlimit(0.0, 1.0, leadDelaySendParam.load());
    const auto drumsDelaySend = juce::jlimit(0.0, 1.0, drumsDelaySendParam.load());
    const auto bassReverbSend = juce::jlimit(0.0, 1.0, bassReverbSendParam.load());
    const auto chordReverbSend = juce::jlimit(0.0, 1.0, chordReverbSendParam.load());
    const auto leadReverbSend = juce::jlimit(0.0, 1.0, leadReverbSendParam.load());
    const auto drumsReverbSend = juce::jlimit(0.0, 1.0, drumsReverbSendParam.load());
    const auto eqLowGain = std::pow(10.0, juce::jlimit(-12.0, 12.0, eqLowDbParam.load()) / 20.0);
    const auto eqMidGain = std::pow(10.0, juce::jlimit(-12.0, 12.0, eqMidDbParam.load()) / 20.0);
    const auto eqHighGain = std::pow(10.0, juce::jlimit(-12.0, 12.0, eqHighDbParam.load()) / 20.0);
    const auto satDrive = juce::jlimit(0.0, 2.5, saturationDriveParam.load());
    const auto compThresholdLin = std::pow(10.0, juce::jlimit(-48.0, 0.0, compThresholdDbParam.load()) / 20.0);
    const auto compRatio = juce::jmax(1.0, compRatioParam.load());
    const auto compMakeup = std::pow(10.0, juce::jlimit(0.0, 24.0, compMakeupDbParam.load()) / 20.0);
    const auto delayTimeMs = juce::jlimit(20.0, 1800.0, delayTimeMsParam.load());
    const auto delayFeedback = juce::jlimit(0.0, 0.96, delayFeedbackParam.load());
    const auto delayReturn = juce::jlimit(0.0, 1.2, delayReturnParam.load());
    const auto reverbSize = juce::jlimit(0.0, 1.0, reverbSizeParam.load());
    const auto reverbDamp = juce::jlimit(0.0, 1.0, reverbDampParam.load());
    const auto reverbReturn = juce::jlimit(0.0, 1.2, reverbReturnParam.load());

    const auto lowCut = 190.0;
    const auto highCut = 2500.0;
    const auto lowAlpha = 1.0 - std::exp(-juce::MathConstants<double>::twoPi * lowCut / audioSampleRate);
    const auto highAlpha = 1.0 - std::exp(-juce::MathConstants<double>::twoPi * highCut / audioSampleRate);
    const auto satNorm = std::tanh(1.0 + (satDrive * 4.0));
    const auto compAttack = 0.010;
    const auto compRelease = 0.0016;
    const auto delaySamples = juce::jlimit(1,
                                           juce::jmax(1, static_cast<int>(delayLineL.size()) - 1),
                                           static_cast<int>(std::round((delayTimeMs / 1000.0) * audioSampleRate)));
    const auto reverbLen1 = juce::jlimit(1,
                                         juce::jmax(1, static_cast<int>(reverbLine1L.size()) - 1),
                                         static_cast<int>(std::round(1100.0 + (reverbSize * 5600.0))));
    const auto reverbLen2 = juce::jlimit(1,
                                         juce::jmax(1, static_cast<int>(reverbLine2L.size()) - 1),
                                         static_cast<int>(std::round(1700.0 + (reverbSize * 7900.0))));
    const auto reverbFeedback = 0.56 + (reverbSize * 0.34);
    const auto reverbDampCoeff = 0.03 + (reverbDamp * 0.33);

    if (!playing)
    {
        for (auto& v : melodicVoices)
        {
            v.targetLevel = 0.0;
            v.level = 0.0;
            v.lowpass = 0.0;
        }
        kickPos = snarePos = hatPos = -1;
        lastStepIndex = -1;
        compEnvelope = 0.0;
        compGain = 1.0;
        audioRenderClockValid = false;
        audioRenderWasPlaying = false;
        juce::ignoreUnused(bpm, nowMs, startMs, anchor, vibDepthSemis, vibRate);
        return;
    }

    if (delayLineL.empty() || delayLineR.empty() || reverbLine1L.empty() || reverbLine2L.empty() || reverbLine1R.empty()
        || reverbLine2R.empty())
        return;

    const double wallBeatNow = juce::jmax(0.0, anchor + ((nowMs - startMs) * (bpm / 60000.0)));
    const bool transportChanged = (!audioRenderClockValid) || (!audioRenderWasPlaying) || (audioRenderStartMs != static_cast<int64_t>(startMs))
                                  || (std::abs(audioRenderAnchor - anchor) > 0.0001) || (std::abs(audioRenderBpm - bpm) > 0.0001);
    if (transportChanged)
    {
        audioRenderBeat = wallBeatNow;
        audioRenderClockValid = true;
    }
    audioRenderWasPlaying = true;
    audioRenderStartMs = static_cast<int64_t>(startMs);
    audioRenderAnchor = anchor;
    audioRenderBpm = bpm;
    const double beatPerSample = bpm / (60.0 * audioSampleRate);

    for (int i = 0; i < numSamples; ++i)
    {
        const auto beat = audioRenderBeat;
        const auto step = static_cast<int64_t>(std::floor(beat * 4.0)); // 16th-note grid

        if (step != lastStepIndex)
        {
            lastStepIndex = step;
            applyStepEvent(step);
        }
        audioRenderBeat += beatPerSample;

        lfoPhase += vibRate / audioSampleRate;
        lfoPhase -= std::floor(lfoPhase);
        const auto lfoSemis = std::sin(lfoPhase * juce::MathConstants<double>::twoPi) * vibDepthSemis;
        const auto lfoMul = std::pow(2.0, lfoSemis / 12.0);

        double bassL = 0.0;
        double bassR = 0.0;
        double chordL = 0.0;
        double chordR = 0.0;
        double leadL = 0.0;
        double leadR = 0.0;
        double drumL = 0.0;
        double drumR = 0.0;

        for (auto& v : melodicVoices)
        {
            const double freqSmooth = (v.targetLevel > 0.0) ? 0.01 : 0.003;
            v.frequency += (v.targetFrequency - v.frequency) * freqSmooth;
            const double levelSmooth = (v.targetLevel > v.level) ? 0.02 : 0.0018;
            v.level += (v.targetLevel - v.level) * levelSmooth;
            v.phase += (v.frequency * lfoMul) / audioSampleRate;
            v.phase -= std::floor(v.phase);

            const auto voiceIndex = static_cast<int>(&v - &melodicVoices[0]);
            const double s1 = std::sin(v.phase * juce::MathConstants<double>::twoPi);
            const double s2 = std::sin(v.phase * juce::MathConstants<double>::twoPi * 2.0);
            const double s3 = std::sin(v.phase * juce::MathConstants<double>::twoPi * 3.0);
            const double saw = (2.0 * v.phase) - 1.0;
            const double square = (v.phase < 0.5 ? 1.0 : -1.0);

            double raw = 0.0;
            double lp = 0.08;
            if (voiceIndex == 0) // bass
            {
                raw = (0.70 * s1) + (0.30 * saw);
                lp = 0.045;
            }
            else if (voiceIndex >= 1 && voiceIndex <= 3) // chords
            {
                raw = (0.78 * s1) + (0.22 * square);
                lp = 0.065;
            }
            else if (voiceIndex == 4) // lead
            {
                raw = (0.58 * square) + (0.25 * saw) + (0.22 * s2);
                lp = 0.11;
            }
            else // counter melody
            {
                raw = (0.82 * s1) + (0.14 * s2) + (0.05 * s3);
                lp = 0.075;
            }

            v.lowpass += lp * (raw - v.lowpass);
            const double sample = v.lowpass * v.level;
            const double panL = std::sqrt(0.5 * (1.0 - v.pan));
            const double panR = std::sqrt(0.5 * (1.0 + v.pan));
            const double outL = sample * panL;
            const double outR = sample * panR;
            if (voiceIndex == 0)
            {
                bassL += outL;
                bassR += outR;
            }
            else if (voiceIndex >= 1 && voiceIndex <= 3)
            {
                chordL += outL;
                chordR += outR;
            }
            else
            {
                leadL += outL;
                leadR += outR;
            }
        }

        if (kickPos >= 0 && kickPos < static_cast<int>(kickSample.size()))
        {
            const auto s = static_cast<double>(kickSample[static_cast<size_t>(kickPos++)] * kickHitGain);
            drumL += s * 0.78;
            drumR += s * 0.78;
            if (kickPos >= static_cast<int>(kickSample.size()))
                kickPos = -1;
        }
        if (snarePos >= 0 && snarePos < static_cast<int>(snareSample.size()))
        {
            const auto s = static_cast<double>(snareSample[static_cast<size_t>(snarePos++)] * snareHitGain);
            drumL += s * 0.62;
            drumR += s * 0.62;
            if (snarePos >= static_cast<int>(snareSample.size()))
                snarePos = -1;
        }
        if (hatPos >= 0 && hatPos < static_cast<int>(hatSample.size()))
        {
            const auto s = static_cast<double>(hatSample[static_cast<size_t>(hatPos++)] * hatHitGain);
            drumL += s * 0.34;
            drumR += s * 0.34;
            if (hatPos >= static_cast<int>(hatSample.size()))
                hatPos = -1;
        }

        bassL *= bassGain;
        bassR *= bassGain;
        chordL *= chordGain;
        chordR *= chordGain;
        leadL *= leadGain;
        leadR *= leadGain;
        drumL *= drumsGain;
        drumR *= drumsGain;

        const double dryL = bassL + chordL + leadL + drumL;
        const double dryR = bassR + chordR + leadR + drumR;

        const double delayInL = (bassL * bassDelaySend) + (chordL * chordDelaySend) + (leadL * leadDelaySend) + (drumL * drumsDelaySend);
        const double delayInR = (bassR * bassDelaySend) + (chordR * chordDelaySend) + (leadR * leadDelaySend) + (drumR * drumsDelaySend);

        const int delayReadPos = (delayWritePos - delaySamples + static_cast<int>(delayLineL.size())) % static_cast<int>(delayLineL.size());
        const double delayOutL = delayLineL[static_cast<size_t>(delayReadPos)];
        const double delayOutR = delayLineR[static_cast<size_t>(delayReadPos)];
        delayLineL[static_cast<size_t>(delayWritePos)] = static_cast<float>(delayInL + (delayOutR * delayFeedback));
        delayLineR[static_cast<size_t>(delayWritePos)] = static_cast<float>(delayInR + (delayOutL * delayFeedback));
        delayWritePos = (delayWritePos + 1) % static_cast<int>(delayLineL.size());

        const double reverbInL = (bassL * bassReverbSend) + (chordL * chordReverbSend) + (leadL * leadReverbSend) + (drumL * drumsReverbSend);
        const double reverbInR = (bassR * bassReverbSend) + (chordR * chordReverbSend) + (leadR * leadReverbSend) + (drumR * drumsReverbSend);

        const int revReadPos1 = (reverbWritePos1 - reverbLen1 + static_cast<int>(reverbLine1L.size())) % static_cast<int>(reverbLine1L.size());
        const int revReadPos2 = (reverbWritePos2 - reverbLen2 + static_cast<int>(reverbLine2L.size())) % static_cast<int>(reverbLine2L.size());

        const double revTap1L = reverbLine1L[static_cast<size_t>(revReadPos1)];
        const double revTap2L = reverbLine2L[static_cast<size_t>(revReadPos2)];
        const double revTap1R = reverbLine1R[static_cast<size_t>(revReadPos1)];
        const double revTap2R = reverbLine2R[static_cast<size_t>(revReadPos2)];

        reverbFb1L += reverbDampCoeff * (revTap1L - reverbFb1L);
        reverbFb2L += reverbDampCoeff * (revTap2L - reverbFb2L);
        reverbFb1R += reverbDampCoeff * (revTap1R - reverbFb1R);
        reverbFb2R += reverbDampCoeff * (revTap2R - reverbFb2R);

        reverbLine1L[static_cast<size_t>(reverbWritePos1)] = static_cast<float>(reverbInL + (reverbFb2L * reverbFeedback));
        reverbLine2L[static_cast<size_t>(reverbWritePos2)] = static_cast<float>(reverbInL + (reverbFb1L * reverbFeedback));
        reverbLine1R[static_cast<size_t>(reverbWritePos1)] = static_cast<float>(reverbInR + (reverbFb2R * reverbFeedback));
        reverbLine2R[static_cast<size_t>(reverbWritePos2)] = static_cast<float>(reverbInR + (reverbFb1R * reverbFeedback));
        reverbWritePos1 = (reverbWritePos1 + 1) % static_cast<int>(reverbLine1L.size());
        reverbWritePos2 = (reverbWritePos2 + 1) % static_cast<int>(reverbLine2L.size());

        const double reverbOutL = (revTap1L + revTap2L) * 0.5;
        const double reverbOutR = (revTap1R + revTap2R) * 0.5;

        double leftMix = dryL + (delayOutL * delayReturn) + (reverbOutL * reverbReturn);
        double rightMix = dryR + (delayOutR * delayReturn) + (reverbOutR * reverbReturn);

        eqLowStateL += lowAlpha * (leftMix - eqLowStateL);
        eqLowStateR += lowAlpha * (rightMix - eqLowStateR);
        eqMidSplitStateL += highAlpha * (leftMix - eqMidSplitStateL);
        eqMidSplitStateR += highAlpha * (rightMix - eqMidSplitStateR);
        const double lowBandL = eqLowStateL;
        const double lowBandR = eqLowStateR;
        const double midBandL = eqMidSplitStateL - eqLowStateL;
        const double midBandR = eqMidSplitStateR - eqLowStateR;
        const double highBandL = leftMix - eqMidSplitStateL;
        const double highBandR = rightMix - eqMidSplitStateR;
        leftMix = (lowBandL * eqLowGain) + (midBandL * eqMidGain) + (highBandL * eqHighGain);
        rightMix = (lowBandR * eqLowGain) + (midBandR * eqMidGain) + (highBandR * eqHighGain);

        leftMix = std::tanh(leftMix * (1.0 + (satDrive * 4.0))) / juce::jmax(0.01, satNorm);
        rightMix = std::tanh(rightMix * (1.0 + (satDrive * 4.0))) / juce::jmax(0.01, satNorm);

        const double detector = 0.5 * (std::abs(leftMix) + std::abs(rightMix));
        const double envCoeff = detector > compEnvelope ? compAttack : compRelease;
        compEnvelope += (detector - compEnvelope) * envCoeff;
        double targetGain = 1.0;
        if (compEnvelope > compThresholdLin)
        {
            const double compressed = compThresholdLin + ((compEnvelope - compThresholdLin) / compRatio);
            targetGain = compressed / juce::jmax(1.0e-6, compEnvelope);
        }
        compGain += (targetGain - compGain) * 0.06;
        leftMix *= compGain * compMakeup;
        rightMix *= compGain * compMakeup;

        const double softL = std::tanh(leftMix * 1.15);
        const double softR = std::tanh(rightMix * 1.15);
        const float left = static_cast<float>(std::round(softL * 32767.0) / 32767.0);
        const float right = static_cast<float>(std::round(softR * 32767.0) / 32767.0);

        if (buffer.getNumChannels() > 0)
            buffer.addSample(0, startSample + i, left);
        if (buffer.getNumChannels() > 1)
            buffer.addSample(1, startSample + i, right);
        for (int ch = 2; ch < buffer.getNumChannels(); ++ch)
            buffer.addSample(ch, startSample + i, 0.5f * (left + right));
    }
}

#if COOP_HAS_ABLETON_LINK
void MainComponent::syncTransportFromLinkSession(bool adoptUiWhenIdle)
{
    if (linkSession == nullptr)
        return;
    if (!linkSession->isEnabled())
        return;

    const auto state = linkSession->captureAppSessionState();
    const auto now = linkSession->clock().micros();

    transportState.bpm = state.tempo();
    transportState.playing = state.isPlaying();
    transportState.beatAnchor = juce::jmax(0.0, state.beatAtTime(now, 4.0));
    transportState.startTimeMsUtc = static_cast<int64_t>(state.timeForIsPlaying().count() / 1000);
    updateAudioTransportState();

    if (adoptUiWhenIdle || !transportDirty)
    {
        bpmSlider.setValue(transportState.bpm, juce::dontSendNotification);
        playButton.setToggleState(transportState.playing, juce::dontSendNotification);
        playButton.setButtonText(transportState.playing ? "Stop" : "Play");
    }
}
#endif

void MainComponent::prepareToPlay(int, double sampleRate)
{
    audioSampleRate = sampleRate;
    OPN2_Reset(&ymChip);
    OPN2_SetChipType(ym3438_mode_ym2612 | ym3438_mode_readmode);
    ymInitialised = true;
    ymClockRemainder = 0.0;
    psgChip.reset(sampleRate);
    for (auto& gate : ymChannelGate)
        gate = false;
    for (auto& midi : ymChannelMidi)
        midi = -1;

    const std::array<double, 6> pan { -0.40, 0.35, -0.10, 0.10, -0.65, 0.65 };
    for (size_t i = 0; i < melodicVoices.size(); ++i)
    {
        auto& v = melodicVoices[i];
        v.phase = 0.0;
        v.frequency = 220.0;
        v.targetFrequency = 220.0;
        v.level = 0.0;
        v.targetLevel = 0.0;
        v.lowpass = 0.0;
        v.pan = pan[i];
    }
    kickPos = snarePos = hatPos = -1;
    kickHitGain = snareHitGain = hatHitGain = 0.0f;
    drumNoiseState = 0x12345u;

    auto generateKick = [this]
    {
        const int len = static_cast<int>(audioSampleRate * 0.34);
        kickSample.assign(static_cast<size_t>(juce::jmax(1, len)), 0.0f);
        double phase = 0.0;
        for (int i = 0; i < len; ++i)
        {
            const double t = static_cast<double>(i) / audioSampleRate;
            const double env = std::exp(-t * 10.5);
            const double pitchEnv = std::exp(-t * 22.0);
            const double freq = 48.0 + (150.0 * pitchEnv);
            phase += freq / audioSampleRate;
            phase -= std::floor(phase);
            const double body = std::sin(phase * juce::MathConstants<double>::twoPi) * env;
            const double click = (i < 60 ? (1.0 - (static_cast<double>(i) / 60.0)) : 0.0);
            kickSample[static_cast<size_t>(i)] = static_cast<float>(std::tanh((body * 1.7) + (click * 0.2)));
        }
    };

    auto generateSnare = [this]
    {
        const int len = static_cast<int>(audioSampleRate * 0.14);
        snareSample.assign(static_cast<size_t>(juce::jmax(1, len)), 0.0f);
        double phase = 0.0;
        double lp = 0.0;
        uint32_t state = 0x21713u;
        for (int i = 0; i < len; ++i)
        {
            const double t = static_cast<double>(i) / audioSampleRate;
            const double env = std::exp(-t * 24.0);
            phase += 210.0 / audioSampleRate;
            phase -= std::floor(phase);
            const double body = std::sin(phase * juce::MathConstants<double>::twoPi) * env * 0.34;
            state = state * 1664525u + 1013904223u;
            const double n = (static_cast<double>((state >> 8) & 0xffff) / 32768.0) - 1.0;
            lp += 0.16 * (n - lp);
            const double band = (n - lp) * env;
            const double snapEnv = (i < 70 ? (1.0 - (static_cast<double>(i) / 70.0)) : 0.0);
            const double snap = snapEnv * (n - (0.6 * lp)) * 0.95;
            snareSample[static_cast<size_t>(i)] = static_cast<float>(std::tanh((body + (band * 0.70) + snap) * 1.55));
        }
    };

    auto generateHat = [this]
    {
        const int len = static_cast<int>(audioSampleRate * 0.10);
        hatSample.assign(static_cast<size_t>(juce::jmax(1, len)), 0.0f);
        uint32_t state = 0x8d33u;
        double prev = 0.0;
        for (int i = 0; i < len; ++i)
        {
            const double t = static_cast<double>(i) / audioSampleRate;
            const double env = std::exp(-t * 38.0);
            state ^= (state << 13);
            state ^= (state >> 17);
            state ^= (state << 5);
            const double n = (static_cast<double>((state >> 8) & 0xffff) / 32768.0) - 1.0;
            const double hp = n - prev;
            prev = n;
            hatSample[static_cast<size_t>(i)] = static_cast<float>(std::tanh((hp * env) * 2.2));
        }
    };

    generateKick();
    generateSnare();
    generateHat();
    const int delayBufferLen = juce::jmax(1, static_cast<int>(audioSampleRate * 2.0));
    delayLineL.assign(static_cast<size_t>(delayBufferLen), 0.0f);
    delayLineR.assign(static_cast<size_t>(delayBufferLen), 0.0f);
    delayWritePos = 0;
    const int reverbBufferLen = juce::jmax(1, static_cast<int>(audioSampleRate * 3.0));
    reverbLine1L.assign(static_cast<size_t>(reverbBufferLen), 0.0f);
    reverbLine2L.assign(static_cast<size_t>(reverbBufferLen), 0.0f);
    reverbLine1R.assign(static_cast<size_t>(reverbBufferLen), 0.0f);
    reverbLine2R.assign(static_cast<size_t>(reverbBufferLen), 0.0f);
    reverbWritePos1 = 0;
    reverbWritePos2 = 0;
    reverbFb1L = reverbFb2L = reverbFb1R = reverbFb2R = 0.0;
    eqLowStateL = eqLowStateR = 0.0;
    eqMidSplitStateL = eqMidSplitStateR = 0.0;
    compEnvelope = 0.0;
    compGain = 1.0;
    audioRenderBeat = 0.0;
    audioRenderClockValid = false;
    audioRenderWasPlaying = false;
    audioRenderStartMs = 0;
    audioRenderAnchor = 0.0;
    audioRenderBpm = 120.0;
    lfoPhase = 0.0;
    lastStepIndex = -1;
}

void MainComponent::getNextAudioBlock(const juce::AudioSourceChannelInfo& bufferToFill)
{
    if (bufferToFill.buffer == nullptr)
        return;

    bufferToFill.clearActiveBufferRegion();

    renderNesChiptuneBlock(*bufferToFill.buffer, bufferToFill.startSample, bufferToFill.numSamples);
}

void MainComponent::releaseResources()
{
    for (auto& v : melodicVoices)
    {
        v.level = 0.0;
        v.targetLevel = 0.0;
    }
    kickPos = snarePos = hatPos = -1;
    kickHitGain = snareHitGain = hatHitGain = 0.0f;
    kickSample.clear();
    snareSample.clear();
    hatSample.clear();
    delayLineL.clear();
    delayLineR.clear();
    reverbLine1L.clear();
    reverbLine2L.clear();
    reverbLine1R.clear();
    reverbLine2R.clear();
    psgChip.reset(audioSampleRate);
    lastStepIndex = -1;
    audioRenderClockValid = false;
    audioRenderWasPlaying = false;
}

void MainComponent::paintOverChildren(juce::Graphics& g)
{
    if (showExecutionHighlights)
    {
        const int64_t absoluteStep = static_cast<int64_t>(std::floor(currentTransportBeat() * 4.0));
        drawExecutionMarkers(g, sharedEditor, sharedStepMarkers, absoluteStep, juce::Colour::fromRGB(84, 166, 228));
        drawExecutionMarkers(g, localEditor, localStepMarkers, absoluteStep, juce::Colour::fromRGB(82, 176, 140));
    }

    const auto runShared = shouldRunSharedSource();
    const auto targetBounds = (runShared ? sharedEditor.getBounds() : localEditor.getBounds()).toFloat().expanded(2.0f);
    g.setColour(juce::Colour::fromRGB(94, 148, 198));
    g.drawRoundedRectangle(targetBounds, 4.0f, 2.0f);

    if (!connected)
        return;

    const auto remoteId = remotePlayerId();
    const auto colour = playerColour(remoteId);

    drawRemoteCursor(g,
                     sharedEditor,
                     remoteCursorInShared.sharedCaret,
                     remoteCursorInShared.sharedSelStart,
                     remoteCursorInShared.sharedSelEnd,
                     "Player " + remoteId,
                     colour);

    if (isViewingRemoteLocal())
    {
        drawRemoteCursor(g,
                         localEditor,
                         remoteCursorInLocal.localCaret,
                         remoteCursorInLocal.localSelStart,
                         remoteCursorInLocal.localSelEnd,
                         "Player " + remoteId,
                         colour);
    }
}

void MainComponent::drawRemoteCursor(juce::Graphics& g,
                                     juce::TextEditor& editor,
                                     int charIndex,
                                     int selStart,
                                     int selEnd,
                                     const juce::String& label,
                                     juce::Colour colour) const
{
    const auto textLength = editor.getText().length();
    const int safeCaret = juce::jlimit(0, textLength, charIndex);
    const int safeSelStart = juce::jlimit(0, textLength, juce::jmin(selStart, selEnd));
    const int safeSelEnd = juce::jlimit(0, textLength, juce::jmax(selStart, selEnd));

    auto caretRect = editor.getCaretRectangleForCharIndex(safeCaret).translated(editor.getX(), editor.getY());
    if (!editor.getBounds().intersects(caretRect))
        return;

    if (safeSelEnd > safeSelStart)
    {
        const auto text = editor.getText();
        int lineStart = 0;

        while (lineStart <= safeSelEnd && lineStart <= textLength)
        {
            auto lineEnd = text.indexOfChar(lineStart, '\n');
            if (lineEnd < 0)
                lineEnd = textLength;

            const int segmentStart = juce::jmax(safeSelStart, lineStart);
            const int segmentEnd = juce::jmin(safeSelEnd, lineEnd);

            if (segmentEnd > segmentStart)
            {
                const auto startRect = editor.getCaretRectangleForCharIndex(segmentStart).translated(editor.getX(), editor.getY());
                const auto endRect = editor.getCaretRectangleForCharIndex(segmentEnd).translated(editor.getX(), editor.getY());
                const auto x = juce::jmin(startRect.getX(), endRect.getX());
                const auto w = juce::jmax(3, std::abs(endRect.getX() - startRect.getX()));
                g.setColour(colour.withAlpha(0.22f));
                g.fillRect(x, startRect.getY(), w, startRect.getHeight());
            }

            if (lineEnd >= textLength)
                break;

            lineStart = lineEnd + 1;
        }
    }

    g.setColour(colour);
    g.fillRect(caretRect.getX(), caretRect.getY(), 2, caretRect.getHeight());

    const auto badgeY = juce::jmax(editor.getY() + 2, caretRect.getY() - 18);
    const auto badge = juce::Rectangle<int>(caretRect.getX() + 4, badgeY, 74, 16);
    g.setColour(colour.withAlpha(0.95f));
    g.fillRoundedRectangle(badge.toFloat(), 4.0f);
    g.setColour(juce::Colours::black.withAlpha(0.9f));
    g.setFont(juce::Font(juce::FontOptions(11.0f, juce::Font::bold)));
    g.drawText(label, badge, juce::Justification::centred, false);
}
