    std::array<juce::String, NUM_PAD_EFFECT_CONTROLS> padEffectNames {
        "EQ LOW", "EQ MID", "EQ HIGH", "SAT DRIVE", "SAT TONE",
        "SAT MIX", "TRANSIENT ATTACK", "TRANSIENT SUSTAIN",
        "REVERB SEND", "DELAY SEND"
    };

    static constexpr int NUM_GLOBAL_EFFECT_CONTROLS = 9;
    juce::Slider globalEffectSliders[NUM_GLOBAL_EFFECT_CONTROLS];
    juce::Label globalEffectLabels[NUM_GLOBAL_EFFECT_CONTROLS], globalEffectValueLabels[NUM_GLOBAL_EFFECT_CONTROLS];
    std::array<ResonixDrumAudioProcessor::GlobalEffectParameter, NUM_GLOBAL_EFFECT_CONTROLS> globalEffectTypes {
        ResonixDrumAudioProcessor::GlobalEffectParameter::ReverbRoom,
        ResonixDrumAudioProcessor::GlobalEffectParameter::ReverbDecay,
        ResonixDrumAudioProcessor::GlobalEffectParameter::ReverbSize,
        ResonixDrumAudioProcessor::GlobalEffectParameter::ReverbDamping,
        ResonixDrumAudioProcessor::GlobalEffectParameter::ReverbMix,
        ResonixDrumAudioProcessor::GlobalEffectParameter::DelayTime,
        ResonixDrumAudioProcessor::GlobalEffectParameter::DelayFeedback,
        ResonixDrumAudioProcessor::GlobalEffectParameter::DelayPingPong,
        ResonixDrumAudioProcessor::GlobalEffectParameter::DelayMix
    };
    std::array<juce::String, NUM_GLOBAL_EFFECT_CONTROLS> globalEffectNames {
        "ROOM", "DECAY", "SIZE", "DAMPING", "REVERB MIX",
        "TIME", "FEEDBACK", "PING PONG", "DELAY MIX"
    };

    std::array<float, 180> waveformPeaks {};
    bool waveformAvailable = false;

    void selectPad(int pad);
    void updatePadDisplay();
    void updateInfoLabel();
    void updateWaveform();
    void updateStepDisplay();

    void chooseBrowserFolder();
    void scanBrowserFolder();
    void updateBrowserDisplay();
    void previewBrowserSample();
    void stopBrowserPreview();
    void loadBrowserSample();
    static bool isSupportedAudioFile(const juce::File& file);

    void setupParameterControls();
    void updateParameterDisplay();
    void updateParameterValueLabel(int index);
    void setupPadEffectControls();
    void updatePadEffectDisplay();
    void updatePadEffectValueLabel(int index);
    void setupGlobalEffectControls();
    void updateGlobalEffectDisplay();
    void updateGlobalEffectValueLabel(int index);

    void savePreset();
    void loadPreset();
    void timerCallback() override;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ResonixDrumAudioProcessorEditor)
};
