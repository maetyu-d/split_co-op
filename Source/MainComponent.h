#pragma once

#include <JuceHeader.h>
#include "GoogleDocSyncClient.h"
#include "SN76489.h"
#include <array>
#include <unordered_map>
#include <vector>
extern "C" {
#include "ym3438.h"
}
#if COOP_HAS_ABLETON_LINK
#include <ableton/Link.hpp>
#endif

class MainComponent final : public juce::AudioAppComponent,
                            private juce::Timer,
                            private juce::KeyListener
{
public:
    MainComponent();
    ~MainComponent() override;

    void resized() override;
    void paint(juce::Graphics& g) override;
    void paintOverChildren(juce::Graphics& g) override;
    void prepareToPlay(int samplesPerBlockExpected, double sampleRate) override;
    void getNextAudioBlock(const juce::AudioSourceChannelInfo& bufferToFill) override;
    void releaseResources() override;
    void mouseDown(const juce::MouseEvent& event) override;
    void mouseDrag(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;

private:
    bool keyPressed(const juce::KeyPress& key, juce::Component* originatingComponent) override;
    enum class PlayerSlot
    {
        A,
        B
    };

    struct SplitEvent;
    struct SplitProgram;
    struct SplitConditions;
    struct StepMarker;

    void timerCallback() override;
    void triggerSync();
    void applyRemoteState(const SyncState& state);
    SyncState::CursorPresence currentCursorPresence() const;
    SyncState::TransportState currentTransportState() const;
    juce::Colour playerColour(const juce::String& playerId) const;
    juce::String remotePlayerId() const;
    bool isViewingRemoteLocal() const;
    void refreshLocalEditorFromViewMode();
    void startRuntime();
    void stopRuntime();
    void pollRuntimeOutput();
    juce::String buildSplitSourceForRuntime() const;
    bool shouldRunSharedSource() const;
    double currentTransportBeat() const;
    void syncTransportFromUi(bool markDirty);
    void updateClockLabel();
    void updateRunTargetUi();
    void updateAudioTransportState();
    void rebuildStepMarkers(const juce::String& source, std::vector<StepMarker>& outMarkers);
    void drawExecutionMarkers(juce::Graphics& g, juce::TextEditor& editor, const std::vector<StepMarker>& markers, int64_t absoluteStep,
                              juce::Colour colour) const;
    void refreshArrangementView();
    juce::TextEditor* activeCodeEditor();
    void saveClipFromSelection();
    void insertClip(bool replaceSelection);
    void renderNesChiptuneBlock(juce::AudioBuffer<float>& buffer, int startSample, int numSamples);
    void writeYmAddressData(uint8_t portBase, uint8_t address, uint8_t data);
    void setYmChannelVoice(int channel, int midi, float velocity, bool gate, int algorithm, int ratioPreset,
                           double detuneSemitones, double release);
    void applyStepEvent(int64_t stepIndex);
    void rebuildSplitProgramsFromText();
    void logSplitCompileResult(const juce::String& sourceName, const juce::String& errorText);
    bool compileSplitProgram(const juce::String& source, SplitProgram& out, juce::String& errorText) const;
    static bool parseEventQualifiers(const juce::StringArray& tokens, int startIndex, SplitConditions& conditions);
    static int stepForLaneAtAbsoluteStep(const SplitProgram& program, int lane, int64_t absoluteStep);
    static bool conditionAppliesAtStep(const SplitConditions& conditions, int targetStep, int laneStep, int64_t cycle,
                                       const juce::String& activeSection);
    static juce::String sectionAtCycle(const SplitProgram& program, int64_t cycle);
    static uint32_t stableHash(const juce::String& text);
    static float deterministicUnitFloat(uint32_t seed);
    static int parseNoteTokenToMidi(const juce::String& token);
    static double midiToHz(int midi);
#if COOP_HAS_ABLETON_LINK
    void syncTransportFromLinkSession(bool adoptUiWhenIdle);
#endif
    void drawRemoteCursor(juce::Graphics& g,
                          juce::TextEditor& editor,
                          int charIndex,
                          int selStart,
                          int selEnd,
                          const juce::String& label,
                          juce::Colour colour) const;
    void hideLegacySoundControls();

    juce::String currentPlayerId() const;
    juce::String currentLocalTextForPlayer(const SyncState& state) const;
    juce::String& localCacheForCurrentPlayer();
    const juce::String& localCacheForCurrentPlayer() const;

    GoogleDocSyncClient syncClient;

    juce::Label headerLabel;
    juce::Label endpointLabel;
    juce::TextEditor endpointEditor;
    juce::ComboBox playerSelector;
    juce::ComboBox localViewSelector;
    juce::TextButton connectButton;
    juce::TextButton highlightToggleButton;
    juce::Label statusLabel;
    juce::Label transportLabel;
    juce::Slider bpmSlider;
    juce::TextButton playButton;
    juce::TextButton countInButton;
    juce::TextButton linkEnableButton;
    juce::TextButton linkStartStopButton;
    juce::Label clockLabel;
    juce::Label linkStatusLabel;
    juce::Label evalTargetLabel;
    juce::Label nesLabel;
    juce::ComboBox pulse1DutyBox;
    juce::ComboBox pulse2DutyBox;
    juce::TextButton noiseModeButton;
    juce::Slider noiseFreqSlider;
    juce::Slider envDecaySlider;
    juce::Slider vibratoDepthSlider;
    juce::Slider vibratoRateSlider;
    juce::Slider sweepSlider;
    juce::Slider kickLevelSlider;
    juce::Slider snareLevelSlider;
    juce::Slider hatLevelSlider;
    juce::Slider kickToneSlider;
    juce::Slider snareToneSlider;
    juce::Slider hatToneSlider;
    juce::Label mixerFxLabel;
    juce::TextButton sessionToggleButton;
    juce::TextButton advancedToggleButton;
    juce::Slider bassLevelSlider;
    juce::Slider chordLevelSlider;
    juce::Slider leadLevelSlider;
    juce::Slider drumsLevelSlider;
    juce::Slider bassDelaySendSlider;
    juce::Slider chordDelaySendSlider;
    juce::Slider leadDelaySendSlider;
    juce::Slider drumsDelaySendSlider;
    juce::Slider bassReverbSendSlider;
    juce::Slider chordReverbSendSlider;
    juce::Slider leadReverbSendSlider;
    juce::Slider drumsReverbSendSlider;
    juce::Slider eqLowSlider;
    juce::Slider eqMidSlider;
    juce::Slider eqHighSlider;
    juce::Slider satDriveSlider;
    juce::Slider compThresholdSlider;
    juce::Slider compRatioSlider;
    juce::Slider compMakeupSlider;
    juce::Slider delayTimeSlider;
    juce::Slider delayFeedbackSlider;
    juce::Slider delayReturnSlider;
    juce::Slider reverbSizeSlider;
    juce::Slider reverbDampSlider;
    juce::Slider reverbReturnSlider;
    juce::Label runtimeLabel;
    juce::TextEditor runtimeCommandEditor;
    juce::TextButton runButton;
    juce::TextButton stopButton;

    juce::Label sharedTitle;
    juce::Label sharedLintLabel;
    juce::Label localTitle;
    juce::Label localLintLabel;
    juce::Label remotePresenceLabel;
    juce::Label clipsLabel;
    juce::ComboBox clipSelector;
    juce::TextEditor clipNameEditor;
    juce::TextButton saveClipButton;
    juce::TextButton insertClipButton;
    juce::TextButton replaceClipButton;
    juce::Label chatTitle;
    juce::Label arrangementTitle;
    juce::TextButton chatSendButton;
    juce::TextEditor chatInput;

    juce::TextEditor sharedEditor;
    juce::TextEditor localEditor;
    juce::TextEditor runtimeOutput;
    juce::TextEditor chatOutput;
    juce::TextEditor arrangementOutput;
    juce::Component topContentBumper;
    juce::Component topPaneBumper;
    juce::Component editorBottomBumper;
    juce::Component editorPaneBumper;
    juce::Component bottomPaneBumper;

    std::atomic<bool> syncInFlight { false };
    enum class ActiveBumper
    {
        none,
        topContent,
        topPane,
        editorBottom,
        editorPane,
        bottomPane
    };
    ActiveBumper activeBumper = ActiveBumper::none;
    int dragStartPos = 0;
    float dragStartRatio = 0.0f;
    float topPanelRatio = 0.28f;
    float topPaneRatio = 0.50f;
    float editorBottomRatio = 0.78f;
    float editorPaneRatio = 0.50f;
    float bottomPaneRatio = 0.50f;
    bool sessionDetailsVisible = false;
    bool advancedFxVisible = false;
    bool connected = false;
    bool ignoreEditorCallbacks = false;
    bool sharedDirty = false;
    bool localDirty = false;
    bool chatDirty = false;
    bool transportDirty = false;
    int ownLocalCaret = 0;
    int ownLocalSelStart = 0;
    int ownLocalSelEnd = 0;
    std::unique_ptr<juce::ChildProcess> runtimeProcess;
    juce::File runtimeTempFile;
    bool runtimeRunning = false;
    bool runSharedOnExecute = true;
    bool showExecutionHighlights = true;

    juce::String lastKnownRevision { "0" };
    juce::String localCacheA;
    juce::String localCacheB;
    juce::String chatInboxA;
    juce::String chatInboxB;
    juce::String pendingChatMessage;
    std::unordered_map<std::string, juce::String> clipLibrary;
    struct StepMarker
    {
        int step = -1;
        int lane = 0;
        int charStart = 0;
        int charEnd = 0;
    };
    std::vector<StepMarker> sharedStepMarkers;
    std::vector<StepMarker> localStepMarkers;
    SyncState::CursorPresence remoteCursorInShared;
    SyncState::CursorPresence remoteCursorInLocal;
    SyncState::TransportState transportState;
    int64_t lastSyncAttemptMs = 0;
    std::atomic<double> audioBpm { 120.0 };
    std::atomic<double> audioBeatAnchor { 0.0 };
    std::atomic<int64_t> audioStartTimeMsUtc { 0 };
    std::atomic<bool> audioPlaying { false };
    double audioRenderBeat = 0.0;
    bool audioRenderClockValid = false;
    bool audioRenderWasPlaying = false;
    int64_t audioRenderStartMs = 0;
    double audioRenderAnchor = 0.0;
    double audioRenderBpm = 120.0;
    std::atomic<int> pulse1DutyIndex { 0 };
    std::atomic<int> pulse2DutyIndex { 1 };
    std::atomic<bool> noiseShortMode { false };
    std::atomic<double> noiseFrequencyParam { 7000.0 };
    std::atomic<double> envDecayParam { 0.99985 };
    std::atomic<double> vibratoDepthSemitones { 0.0 };
    std::atomic<double> vibratoRateHz { 5.0 };
    std::atomic<double> sweepSemitones { 0.0 };
    std::atomic<double> kickLevelParam { 0.95 };
    std::atomic<double> snareLevelParam { 0.55 };
    std::atomic<double> hatLevelParam { 0.65 };
    std::atomic<double> kickToneHzParam { 62.0 };
    std::atomic<double> snareToneHzParam { 205.0 };
    std::atomic<double> hatToneHzParam { 7600.0 };
    std::atomic<double> bassLevelParam { 0.90 };
    std::atomic<double> chordLevelParam { 0.75 };
    std::atomic<double> leadLevelParam { 0.78 };
    std::atomic<double> drumsLevelParam { 0.90 };
    std::atomic<double> bassDelaySendParam { 0.10 };
    std::atomic<double> chordDelaySendParam { 0.22 };
    std::atomic<double> leadDelaySendParam { 0.38 };
    std::atomic<double> drumsDelaySendParam { 0.06 };
    std::atomic<double> bassReverbSendParam { 0.08 };
    std::atomic<double> chordReverbSendParam { 0.26 };
    std::atomic<double> leadReverbSendParam { 0.33 };
    std::atomic<double> drumsReverbSendParam { 0.08 };
    std::atomic<double> eqLowDbParam { 0.0 };
    std::atomic<double> eqMidDbParam { 0.0 };
    std::atomic<double> eqHighDbParam { 0.0 };
    std::atomic<double> saturationDriveParam { 0.35 };
    std::atomic<double> compThresholdDbParam { -14.0 };
    std::atomic<double> compRatioParam { 3.0 };
    std::atomic<double> compMakeupDbParam { 3.0 };
    std::atomic<double> delayTimeMsParam { 270.0 };
    std::atomic<double> delayFeedbackParam { 0.36 };
    std::atomic<double> delayReturnParam { 0.24 };
    std::atomic<double> reverbSizeParam { 0.45 };
    std::atomic<double> reverbDampParam { 0.35 };
    std::atomic<double> reverbReturnParam { 0.22 };
    double audioSampleRate = 44100.0;

    struct FMOperator
    {
        double phase = 0.0;
        double ratio = 1.0;
        double output = 0.0;
        double level = 0.8;
    };

    struct FMChannel
    {
        std::array<FMOperator, 4> op;
        double frequency = 220.0;
        double targetLevel = 0.0;
        double level = 0.0;
        double attack = 0.004;
        double release = 0.9985;
        double feedback = 0.08;
        double lastCarrier = 0.0;
        bool gate = false;
        int algorithm = 0;
    };

    std::array<FMChannel, 6> fmChannels;
    SN76489 psgChip;
    struct MelodicVoice
    {
        double phase = 0.0;
        double frequency = 220.0;
        double targetFrequency = 220.0;
        double level = 0.0;
        double targetLevel = 0.0;
        double pan = 0.0;
        double lowpass = 0.0;
    };
    std::array<MelodicVoice, 6> melodicVoices;
    uint32_t drumNoiseState = 0x12345u;
    std::vector<float> kickSample;
    std::vector<float> snareSample;
    std::vector<float> hatSample;
    int kickPos = -1;
    int snarePos = -1;
    int hatPos = -1;
    float kickHitGain = 0.0f;
    float snareHitGain = 0.0f;
    float hatHitGain = 0.0f;
    std::vector<float> delayLineL;
    std::vector<float> delayLineR;
    int delayWritePos = 0;
    std::vector<float> reverbLine1L;
    std::vector<float> reverbLine2L;
    std::vector<float> reverbLine1R;
    std::vector<float> reverbLine2R;
    int reverbWritePos1 = 0;
    int reverbWritePos2 = 0;
    double reverbFb1L = 0.0;
    double reverbFb2L = 0.0;
    double reverbFb1R = 0.0;
    double reverbFb2R = 0.0;
    double eqLowStateL = 0.0;
    double eqLowStateR = 0.0;
    double eqMidSplitStateL = 0.0;
    double eqMidSplitStateR = 0.0;
    double compEnvelope = 0.0;
    double compGain = 1.0;
    double lfoPhase = 0.0;
    ym3438_t ymChip {};
    bool ymInitialised = false;
    std::array<bool, 6> ymChannelGate { false, false, false, false, false, false };
    std::array<int, 6> ymChannelMidi { -1, -1, -1, -1, -1, -1 };
    double ymClockRemainder = 0.0;
    int64_t lastStepIndex = -1;
    juce::SpinLock splitProgramLock;

    struct SplitConditions
    {
        float chance = 1.0f;
        int every = 1;
        int notEvery = 0;
        int fromCycle = 1;
        int toCycle = 0;
        juce::String sectionName;
    };

    struct SplitEvent
    {
        enum class Type
        {
            note,
            randNote,
            choiceNote,
            markovNote,
            trigger
        };

        Type type = Type::note;
        int step = 0;
        int lane = 0;
        int midi = 60;
        int minMidi = 48;
        int maxMidi = 72;
        std::vector<int> noteList;
        std::vector<std::pair<int, float>> weightedNotes;
        int markovStartNote = 60;
        float pDown = 0.2f;
        float pStay = 0.6f;
        float pUp = 0.2f;
        float velocity = 1.0f;
        SplitConditions conditions;
        juce::String eventId;
    };

    struct SplitMutation
    {
        enum class Type
        {
            scramble,
            rotate,
            stutter,
            mod
        };

        Type type = Type::scramble;
        int step = 0;
        int lane = -1;
        int amount = 0;
        juce::String target;
        float value = 0.0f;
        float rampBeats = 0.0f;
        juce::String eventId;
        SplitConditions conditions;
    };

    struct SplitSection
    {
        juce::String name;
        int cycles = 0;
    };

    struct SplitProgram
    {
        double bpm = 120.0;
        int steps = 16;
        std::vector<SplitEvent> events;
        std::vector<SplitMutation> mutations;
        std::vector<SplitSection> sections;
        std::unordered_map<int, int> laneSteps;
    };

    SplitProgram sharedProgram;
    SplitProgram localProgram;
#if COOP_HAS_ABLETON_LINK
    std::unique_ptr<ableton::Link> linkSession;
#endif

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
};
