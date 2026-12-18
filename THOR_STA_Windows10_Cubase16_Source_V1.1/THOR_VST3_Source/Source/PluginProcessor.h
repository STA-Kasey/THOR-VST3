#pragma once
#include <JuceHeader.h>
#include <BinaryData.h>
#include <atomic>

class ThorAudioProcessor final : public juce::AudioProcessor
{
public:
    ThorAudioProcessor();
    ~ThorAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "THOR"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    void loadDefaultIR();
    void loadCustomIR (const juce::File& file);
    juce::String getCurrentCabName() const;

    juce::StringArray getFactoryPresetNames() const;
    void loadFactoryPreset (int index);
    int currentPresetIndex = 0;

    using APVTS = juce::AudioProcessorValueTreeState;
    APVTS parameters;
    static APVTS::ParameterLayout createParameterLayout();

    std::atomic<float> inputLevelL { 0.0f }, inputLevelR { 0.0f };
    std::atomic<float> outputLevelL { 0.0f }, outputLevelR { 0.0f };
    std::atomic<float> compGrDb { 0.0f };
    std::atomic<bool> gateOpenState { false };
    std::atomic<bool> limiterActiveState { false };
    std::atomic<float> detectedPitchHz { 0.0f };

private:
    using Filter = juce::dsp::IIR::Filter<float>;
    using Coeffs = juce::dsp::IIR::Coefficients<float>;

    // Pedal & Parametric Pre-EQ filters (HPF, LPF, Peak)
    Filter b1Hp[2], b1Mid[2], b1Lp[2];
    Filter b2Hp[2], b2Mid[2], b2Tone[2];
    Filter b3Hp[2], b3High[2];
    Filter preEqHp[2], preEqLp[2], preEqPeak[2];

    // Inter-stage coupling & smoothing filters inside 888 Preamp (4x oversampled)
    Filter stage1Hp[2], stage3Lp[2];

    // Amp Tone Stack & Power Amp Resonance
    Filter ampLow[2], ampMid[2], ampHigh[2], ampPres[2], ampResonance[2];

    // Built-in Cab EQ, Mic Position & Parametric Post-EQ (HPF, LPF, Peak)
    Filter cabHp[2], cabRes[2], cabDip[2], cabLp[2], micFilter[2];
    Filter postEqHp[2], postEqLp[2], postEqPeak[2];

    std::unique_ptr<juce::dsp::Oversampling<float>> oversampler;
    juce::dsp::Convolution defaultConvolution;
    juce::dsp::Convolution customConvolution;
    bool hasCustomIR = false;
    juce::String customIRName;
    juce::String customIRPath;

    double currentSampleRate = 44100.0;
    float compEnv[2] = { 0.0f, 0.0f };
    float gateEnv[2] = { 0.0f, 0.0f };
    float gateGain[2] = { 1.0f, 1.0f };
    float limEnv[2] = { 1.0f, 1.0f };

    static constexpr int tunerBufSize = 2048;
    float tunerBuf[tunerBufSize] = { 0.0f };
    int tunerWritePos = 0;
    void updateTunerPitch();

    float get (const char* id) const;
    void updateFilters();
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ThorAudioProcessor)
};
