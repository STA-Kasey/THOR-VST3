#include "PluginProcessor.h"
#include "PluginEditor.h"

static std::unique_ptr<juce::AudioParameterFloat> pFloat (const char* id, const char* name, float lo, float hi, float def, const juce::String& unit = {}, float skew = 1.0f)
{
    juce::NormalisableRange<float> range (lo, hi);
    range.setSkewForCentre (skew);
    return std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{id, 1}, name, range, def, unit);
}
static std::unique_ptr<juce::AudioParameterBool> pBool (const char* id, const char* name, bool def)
{ return std::make_unique<juce::AudioParameterBool>(juce::ParameterID{id, 1}, name, def); }

ThorAudioProcessor::APVTS::ParameterLayout ThorAudioProcessor::createParameterLayout()
{
    APVTS::ParameterLayout l;
    l.add(pFloat("input", "Input", -24.0f, 24.0f, 0.0f, " dB"));
    l.add(pFloat("output", "Output (Clean)", -24.0f, 24.0f, 0.0f, " dB"));
    l.add(pBool("gateon", "Noise Gate On", true));
    l.add(pFloat("gatethresh", "Gate Threshold", -90.0f, -20.0f, -58.0f, " dB"));

    // Tuner
    l.add(pBool("tuneron", "Tuner On", false));
    l.add(pBool("tunermute", "Tuner Mute", false));

    // 01 Boost Pedals
    l.add(pBool("boost1on", "Green Scream On", false));
    l.add(pFloat("boost1drive", "Green Scream Drive", 0.0f, 10.0f, 2.5f));
    l.add(pFloat("boost1tone", "Green Scream Tone", 0.0f, 10.0f, 6.0f));
    l.add(pFloat("boost1level", "Green Scream Level", 0.0f, 10.0f, 7.5f));

    l.add(pBool("boost2on", "Golden Drive On", false));
    l.add(pFloat("boost2drive", "Golden Drive Drive", 0.0f, 10.0f, 3.5f));
    l.add(pFloat("boost2tone", "Golden Drive Tone", 0.0f, 10.0f, 6.0f));
    l.add(pFloat("boost2level", "Golden Drive Level", 0.0f, 10.0f, 7.5f));

    l.add(pBool("boost3on", "Iron Boost On", false));
    l.add(pFloat("boost3drive", "Iron Boost Drive", 0.0f, 10.0f, 2.0f));
    l.add(pFloat("boost3tone", "Iron Boost Tone", 0.0f, 10.0f, 7.0f));
    l.add(pFloat("boost3level", "Iron Boost Level", 0.0f, 10.0f, 8.0f));

    // Parametric Pre-Amp EQ (5 Knobs) + Pre-Amp Wet/Dry Mix
    l.add(pFloat("prehpf", "Pre-EQ HPF", 20.0f, 2000.0f, 105.0f, " Hz", 180.0f));
    l.add(pFloat("prefreq", "Pre-EQ Freq", 100.0f, 5000.0f, 850.0f, " Hz", 850.0f));
    l.add(pFloat("prebandgain", "Pre-EQ Band Gain", -24.0f, 24.0f, 3.0f, " dB"));
    l.add(pFloat("preq", "Pre-EQ Q", 0.3f, 10.0f, 1.2f, "", 1.5f));
    l.add(pFloat("prevol", "Pre-EQ Volume", -48.0f, 48.0f, 0.0f, " dB"));
    l.add(pFloat("premix", "Pre-Amp Wet/Dry Mix", 0.0f, 100.0f, 100.0f, " %"));

    // 02 Compressor
    l.add(pBool("compon", "Compressor On", false));
    l.add(pFloat("compthreshold", "Compressor Threshold", -60.0f, 0.0f, -24.0f, " dB"));
    l.add(pFloat("compratio", "Compressor Ratio", 1.0f, 12.0f, 4.0f, ":1"));
    l.add(pFloat("compattack", "Compressor Attack", 1.0f, 100.0f, 10.0f, " ms"));
    l.add(pFloat("comprelease", "Compressor Release", 10.0f, 500.0f, 100.0f, " ms"));
    l.add(pFloat("compmix", "Compressor Mix", 0.0f, 100.0f, 70.0f, " %"));
    l.add(pFloat("compout", "Compressor Output", -12.0f, 12.0f, 0.0f, " dB"));

    // 03 888 Amplifier
    l.add(pFloat("gain", "Amp Gain", 0.0f, 10.0f, 7.5f));
    l.add(pFloat("low", "Low", 0.0f, 10.0f, 6.5f));
    l.add(pFloat("mid", "Mid", 0.0f, 10.0f, 6.8f));
    l.add(pFloat("high", "High", 0.0f, 10.0f, 6.8f));
    l.add(pFloat("presence", "Presence", 0.0f, 10.0f, 7.2f));
    l.add(pFloat("master", "Power Amp Master", 0.0f, 10.0f, 8.0f));
    l.add(pFloat("resonance", "Power Amp Resonance", 0.0f, 10.0f, 6.5f));

    // 04 Cabinet Simulation & Post-EQ (HPF / LPF)
    l.add(pBool("cab", "Cabinet On", true));
    l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"cabmodel", 1}, "Cabinet Model",
        juce::StringArray{"5150_MesaV30.wav", "THOR_1960_G12T75.wav", "STA_Fatboy_2x12.wav", "Custom External IR"}, 0));
    l.add(pFloat("micpos", "Mic Position", 0.0f, 100.0f, 45.0f, " %"));
    l.add(pFloat("posthpf", "Post-EQ HPF", 20.0f, 250.0f, 65.0f, " Hz", 80.0f));
    l.add(pFloat("postlpf", "Post-EQ LPF", 4000.0f, 18000.0f, 12500.0f, " Hz", 9000.0f));

    // Output Brickwall Limiter
    l.add(pBool("limon", "Output Limiter On", true));
    l.add(pFloat("limceil", "Limiter Ceiling", -6.0f, 0.0f, -0.3f, " dB"));
    l.add(pBool("bypass", "Bypass", false));
    return l;
}

ThorAudioProcessor::ThorAudioProcessor()
 : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true)
                                  .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
   parameters(*this, nullptr, "THOR_STATE", createParameterLayout())
{
    oversampler = std::make_unique<juce::dsp::Oversampling<float>> (2, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR);
    loadDefaultIR();
}

float ThorAudioProcessor::get (const char* id) const { return parameters.getRawParameterValue(id)->load(); }

bool ThorAudioProcessor::isBusesLayoutSupported (const BusesLayout& b) const
{
    const auto in = b.getMainInputChannelSet();
    const auto out = b.getMainOutputChannelSet();
    return (in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo()) && in == out;
}

void ThorAudioProcessor::loadDefaultIR()
{
    defaultConvolution.loadImpulseResponse (BinaryData::_5150_MesaV30_wav, BinaryData::_5150_MesaV30_wavSize,
                                              juce::dsp::Convolution::Stereo::yes, juce::dsp::Convolution::Trim::yes, 0);
}

void ThorAudioProcessor::loadCustomIR (const juce::File& file)
{
    if (file.existsAsFile())
    {
        customConvolution.loadImpulseResponse (file, juce::dsp::Convolution::Stereo::yes, juce::dsp::Convolution::Trim::yes, 0);
        hasCustomIR = true;
        customIRName = file.getFileName();
        customIRPath = file.getFullPathName();
        if (auto* param = parameters.getParameter ("cabmodel"))
            param->setValueNotifyingHost (param->convertTo0to1 (3.0f));
    }
}

juce::String ThorAudioProcessor::getCurrentCabName() const
{
    int idx = (int) get ("cabmodel");
    if (idx == 3) return hasCustomIR ? customIRName : "Click [IR] to Load WAV";
    const char* names[] = { "5150_MesaV30.wav", "THOR_1960_G12T75.wav", "STA_Fatboy_2x12.wav", "" };
    return names[juce::jlimit (0, 2, idx)];
}

juce::StringArray ThorAudioProcessor::getFactoryPresetNames() const
{
    return { "STA Metal Power", "Djent Tight 7-String", "888 Brutal Rhythm", "Klon Solo Lead", "Crystal Clean", "Raw Amp (Cab Off)" };
}
void ThorAudioProcessor::loadFactoryPreset (int index)
{
    currentPresetIndex = juce::jlimit (0, 5, index);
    auto setP = [this] (const char* id, float val)
    {
        if (auto* p = parameters.getParameter (id))
            p->setValueNotifyingHost (p->convertTo0to1 (val));
    };

    setP ("input", 0.0f); setP ("output", 0.0f);
    setP ("gateon", 1.0f); setP ("gatethresh", -58.0f);
    setP ("boost1on", 0.0f); setP ("boost2on", 0.0f); setP ("boost3on", 0.0f);
    setP ("compon", 0.0f); setP ("cab", 1.0f); setP ("cabmodel", 0.0f);
    setP ("prehpf", 105.0f); setP ("prefreq", 850.0f); setP ("prebandgain", 3.0f);
    setP ("preq", 1.2f); setP ("prevol", 0.0f); setP ("premix", 100.0f);
    setP ("posthpf", 65.0f); setP ("postlpf", 12500.0f);
    setP ("limon", 1.0f); setP ("limceil", -0.3f); setP ("bypass", 0.0f);

    if (currentPresetIndex == 0)
    {
        setP ("boost1on", 1.0f); setP ("boost1drive", 2.5f); setP ("boost1tone", 6.0f); setP ("boost1level", 7.8f);
        setP ("gain", 7.5f); setP ("low", 6.5f); setP ("mid", 6.8f); setP ("high", 6.8f);
        setP ("presence", 7.2f); setP ("master", 8.0f); setP ("resonance", 6.5f); setP ("micpos", 45.0f);
    }
    else if (currentPresetIndex == 1)
    {
        setP ("gatethresh", -48.0f);
        setP ("boost3on", 1.0f); setP ("boost3drive", 1.8f); setP ("boost3tone", 8.0f); setP ("boost3level", 8.5f);
        setP ("prehpf", 185.0f); setP ("prefreq", 1400.0f); setP ("prebandgain", 6.0f); setP ("preq", 1.8f); setP ("premix", 85.0f);
        setP ("gain", 7.2f); setP ("low", 5.8f); setP ("mid", 7.8f); setP ("high", 7.4f);
        setP ("presence", 7.8f); setP ("master", 7.8f); setP ("resonance", 5.2f); setP ("micpos", 30.0f);
        setP ("posthpf", 80.0f); setP ("postlpf", 11000.0f);
    }
    else if (currentPresetIndex == 2)
    {
        setP ("boost1on", 1.0f); setP ("boost1drive", 3.0f); setP ("boost1tone", 5.5f); setP ("boost1level", 8.2f);
        setP ("prehpf", 115.0f); setP ("prefreq", 780.0f); setP ("prebandgain", 4.5f); setP ("prevol", 4.0f);
        setP ("gain", 9.0f); setP ("low", 7.4f); setP ("mid", 5.4f); setP ("high", 7.2f);
        setP ("presence", 7.8f); setP ("master", 8.5f); setP ("resonance", 8.0f); setP ("micpos", 45.0f);
    }
    else if (currentPresetIndex == 3)
    {
        setP ("boost2on", 1.0f); setP ("boost2drive", 5.5f); setP ("boost2tone", 6.5f); setP ("boost2level", 8.2f);
        setP ("compon", 1.0f); setP ("compthreshold", -22.0f); setP ("compratio", 4.0f); setP ("compmix", 65.0f);
        setP ("prehpf", 85.0f); setP ("prefreq", 950.0f); setP ("prebandgain", 5.0f); setP ("prevol", 2.0f);
        setP ("gain", 8.2f); setP ("low", 6.2f); setP ("mid", 8.4f); setP ("high", 6.8f);
        setP ("presence", 6.5f); setP ("master", 8.2f); setP ("resonance", 6.0f); setP ("micpos", 55.0f);
    }
    else if (currentPresetIndex == 4)
    {
        setP ("compon", 1.0f); setP ("compthreshold", -26.0f); setP ("compratio", 3.0f); setP ("compmix", 50.0f);
        setP ("prehpf", 60.0f); setP ("prebandgain", 0.0f); setP ("prevol", -4.0f);
        setP ("gain", 0.5f); setP ("low", 5.5f); setP ("mid", 6.0f); setP ("high", 7.2f);
        setP ("presence", 7.5f); setP ("master", 8.5f); setP ("resonance", 5.0f);
        setP ("cabmodel", 1.0f); setP ("micpos", 50.0f);
    }
    else if (currentPresetIndex == 5)
    {
        setP ("cab", 0.0f);
        setP ("gain", 7.8f); setP ("low", 6.5f); setP ("mid", 7.0f); setP ("high", 6.8f);
        setP ("presence", 7.2f); setP ("master", 8.0f); setP ("resonance", 6.5f);
    }
}

void ThorAudioProcessor::updateTunerPitch()
{
    float rms = 0.0f;
    for (int i = 0; i < tunerBufSize; ++i) rms += tunerBuf[i] * tunerBuf[i];
    rms = std::sqrt (rms / (float) tunerBufSize);
    if (rms < 0.008f) { detectedPitchHz.store (0.0f); return; }

    int minLag = juce::jmax (16, (int) (currentSampleRate / 650.0));
    int maxLag = juce::jmin (tunerBufSize / 2, (int) (currentSampleRate / 35.0));

    float bestCorr = 0.0f;
    int bestLag = 0;
    for (int lag = minLag; lag < maxLag; ++lag)
    {
        float corr = 0.0f, normA = 0.0f, normB = 0.0f;
        for (int i = 0; i < tunerBufSize / 2; i += 2)
        {
            float a = tunerBuf[(tunerWritePos + i) % tunerBufSize];
            float b = tunerBuf[(tunerWritePos + i + lag) % tunerBufSize];
            corr += a * b; normA += a * a; normB += b * b;
        }
        float denom = std::sqrt (normA * normB) + 1.0e-8f;
        float nCorr = corr / denom;
        if (nCorr > bestCorr) { bestCorr = nCorr; bestLag = lag; }
    }

    if (bestCorr > 0.72f && bestLag > 0)
        detectedPitchHz.store ((float) (currentSampleRate / (double) bestLag));
}
void ThorAudioProcessor::prepareToPlay (double sr, int block)
{
    currentSampleRate = sr > 0 ? sr : 44100.0;
    juce::dsp::ProcessSpec spec { currentSampleRate, (juce::uint32) block, (juce::uint32) getTotalNumOutputChannels() };
    defaultConvolution.prepare (spec);
    customConvolution.prepare (spec);
    oversampler->initProcessing ((size_t) block);
    oversampler->reset();

    for (int c = 0; c < 2; ++c)
    {
        b1Hp[c].reset(); b1Mid[c].reset(); b1Lp[c].reset();
        b2Hp[c].reset(); b2Mid[c].reset(); b2Tone[c].reset();
        b3Hp[c].reset(); b3High[c].reset();
        preEqHp[c].reset(); preEqPeak[c].reset();
        stage1Hp[c].reset(); stage3Lp[c].reset();
        ampLow[c].reset(); ampMid[c].reset(); ampHigh[c].reset(); ampPres[c].reset(); ampResonance[c].reset();
        cabHp[c].reset(); cabRes[c].reset(); cabDip[c].reset(); cabLp[c].reset(); micFilter[c].reset();
        postHp[c].reset(); postLp[c].reset();
        compEnv[c] = 0.0f; gateEnv[c] = 0.0f; gateGain[c] = 1.0f; limEnv[c] = 1.0f;
    }
    updateFilters();
}

void ThorAudioProcessor::releaseResources() {}

void ThorAudioProcessor::updateFilters()
{
    if (currentSampleRate <= 0) return;
    double osRate = currentSampleRate * 4.0;

    float b1ToneFreq = 1600.0f + get("boost1tone") * 380.0f;
    float b2ToneDb   = (get("boost2tone") - 5.0f) * 2.8f;
    float b3BiteDb   = 4.0f + get("boost3tone") * 1.1f;

    float preHpFreq   = juce::jlimit (20.0f, 2000.0f, get("prehpf"));
    float prePeakFreq = juce::jlimit (100.0f, 5000.0f, get("prefreq"));
    float prePeakGain = juce::Decibels::decibelsToGain (get("prebandgain"));
    float prePeakQ    = juce::jlimit (0.3f, 10.0f, get("preq"));

    float lowDb  = (get("low") - 5.0f) * 2.6f;
    float midDb  = (get("mid") - 5.0f) * 2.4f;
    float highDb = (get("high") - 5.0f) * 2.6f;
    float presDb = (get("presence") - 5.0f) * 2.8f;
    float resDb  = (get("resonance") - 5.0f) * 2.6f;

    int cabIdx = (int) get("cabmodel");
    float micPos = get("micpos") * 0.01f;
    float micCutoff = 11500.0f - micPos * 6500.0f;

    float postHpFreq = juce::jlimit (20.0f, 250.0f, get("posthpf"));
    float postLpFreq = juce::jlimit (4000.0f, 18000.0f, get("postlpf"));

    float resFreq = 95.0f, dipFreq = 1400.0f, cabLpFreq = 6400.0f;
    if (cabIdx == 2) { resFreq = 85.0f; dipFreq = 2100.0f; cabLpFreq = 5200.0f; }

    for (int c = 0; c < 2; ++c)
    {
        b1Hp[c].coefficients  = Coeffs::makeHighPass (currentSampleRate, 165.0f, 0.85f);
        b1Mid[c].coefficients = Coeffs::makePeakFilter (currentSampleRate, 720.0f, 1.35f, juce::Decibels::decibelsToGain(11.0f));
        b1Lp[c].coefficients  = Coeffs::makeLowPass (currentSampleRate, b1ToneFreq, 0.707f);

        b2Hp[c].coefficients   = Coeffs::makeHighPass (currentSampleRate, 120.0f, 0.75f);
        b2Mid[c].coefficients  = Coeffs::makePeakFilter (currentSampleRate, 1100.0f, 1.25f, juce::Decibels::decibelsToGain(10.0f));
        b2Tone[c].coefficients = Coeffs::makeHighShelf (currentSampleRate, 1900.0f, 0.75f, juce::Decibels::decibelsToGain(b2ToneDb));

        b3Hp[c].coefficients   = Coeffs::makeHighPass (currentSampleRate, 260.0f, 1.05f);
        b3High[c].coefficients = Coeffs::makePeakFilter (currentSampleRate, 2200.0f, 1.4f, juce::Decibels::decibelsToGain(b3BiteDb));

        preEqHp[c].coefficients   = Coeffs::makeHighPass (currentSampleRate, preHpFreq, 0.75f);
        preEqPeak[c].coefficients = Coeffs::makePeakFilter (currentSampleRate, prePeakFreq, prePeakQ, prePeakGain);

        stage1Hp[c].coefficients = Coeffs::makeHighPass (osRate, 65.0f, 0.707f);
        stage3Lp[c].coefficients = Coeffs::makeLowPass (osRate, 8200.0f, 0.707f);

        ampLow[c].coefficients       = Coeffs::makeLowShelf (currentSampleRate, 110.0f, 0.75f, juce::Decibels::decibelsToGain(lowDb));
        ampMid[c].coefficients       = Coeffs::makePeakFilter (currentSampleRate, 520.0f, 1.0f, juce::Decibels::decibelsToGain(midDb));
        ampHigh[c].coefficients      = Coeffs::makeHighShelf (currentSampleRate, 2400.0f, 0.75f, juce::Decibels::decibelsToGain(highDb));
        ampPres[c].coefficients      = Coeffs::makeHighShelf (currentSampleRate, 4600.0f, 0.85f, juce::Decibels::decibelsToGain(presDb));
        ampResonance[c].coefficients = Coeffs::makePeakFilter (currentSampleRate, 92.0f, 1.4f, juce::Decibels::decibelsToGain(resDb));

        cabHp[c].coefficients     = Coeffs::makeHighPass (currentSampleRate, 75.0f, 0.85f);
        cabRes[c].coefficients    = Coeffs::makePeakFilter (currentSampleRate, resFreq, 2.2f, juce::Decibels::decibelsToGain(4.5f));
        cabDip[c].coefficients    = Coeffs::makePeakFilter (currentSampleRate, dipFreq, 1.8f, juce::Decibels::decibelsToGain(-5.5f));
        cabLp[c].coefficients     = Coeffs::makeLowPass (currentSampleRate, cabLpFreq, 0.9f);
        micFilter[c].coefficients = Coeffs::makeLowPass (currentSampleRate, micCutoff, 0.707f);

        postHp[c].coefficients    = Coeffs::makeHighPass (currentSampleRate, postHpFreq, 0.707f);
        postLp[c].coefficients    = Coeffs::makeLowPass (currentSampleRate, postLpFreq, 0.707f);
    }
}
void ThorAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int channels = getTotalNumInputChannels();
    const int numSamples = buffer.getNumSamples();
    for (int c = getTotalNumOutputChannels(); c < buffer.getNumChannels(); ++c)
        buffer.clear (c, 0, numSamples);

    updateFilters();

    const float inGain = juce::Decibels::decibelsToGain (get ("input"));
    const float outCleanGain = juce::Decibels::decibelsToGain (get ("output"));

    if (channels > 0)
    {
        inputLevelL.store (buffer.getMagnitude (0, 0, numSamples) * inGain);
        if (get ("tuneron") > 0.5f)
        {
            const auto* r = buffer.getReadPointer (0);
            for (int n = 0; n < numSamples; ++n)
            {
                tunerBuf[tunerWritePos] = r[n];
                tunerWritePos = (tunerWritePos + 1) % tunerBufSize;
            }
            updateTunerPitch();
        }
    }
    if (channels > 1) inputLevelR.store (buffer.getMagnitude (1, 0, numSamples) * inGain);
    else inputLevelR.store (inputLevelL.load());

    if (get ("tuneron") > 0.5f && get ("tunermute") > 0.5f)
    {
        buffer.clear();
        outputLevelL.store (0.0f); outputLevelR.store (0.0f);
        return;
    }

    if (get ("bypass") > 0.5f)
    {
        outputLevelL.store (inputLevelL.load()); outputLevelR.store (inputLevelR.load());
        return;
    }

    const bool gateOn = get ("gateon") > 0.5f;
    const float gateThreshLin = juce::Decibels::decibelsToGain (get ("gatethresh"));
    const float gateAtt = std::exp (-1.0f / (float) (currentSampleRate * 0.0005));
    const float gateRel = std::exp (-1.0f / (float) (currentSampleRate * 0.045));

    const bool b1 = get ("boost1on") > 0.5f;
    const float b1Drive = 2.0f + get ("boost1drive") * 1.4f;
    const float b1Lvl = juce::Decibels::decibelsToGain ((get ("boost1level") - 3.5f) * 3.2f);

    const bool b2 = get ("boost2on") > 0.5f;
    const float b2NormDrive = get ("boost2drive") * 0.1f;
    const float b2CleanRatio = 1.0f - (b2NormDrive * 0.65f);
    const float b2DirtGain = 2.5f + b2NormDrive * 14.0f;
    const float b2Lvl = juce::Decibels::decibelsToGain ((get ("boost2level") - 3.5f) * 3.4f);

    const bool b3 = get ("boost3on") > 0.5f;
    const float b3Drive = 1.6f + get ("boost3drive") * 0.9f;
    const float b3Lvl = juce::Decibels::decibelsToGain ((get ("boost3level") - 3.0f) * 3.5f);

    const float preEqVolGain = juce::Decibels::decibelsToGain (get ("prevol"));
    const float preWetMix = get ("premix") * 0.01f;
    const float preDryMix = 1.0f - preWetMix;

    const bool compOn = get ("compon") > 0.5f;
    const float compThresh = get ("compthreshold");
    const float compRatio = get ("compratio");
    const float compA = std::exp (-1.0f / (float) (currentSampleRate * get ("compattack") * 0.001));
    const float compR = std::exp (-1.0f / (float) (currentSampleRate * get ("comprelease") * 0.001));
    const float compMix = get ("compmix") * 0.01f;
    const float compOut = juce::Decibels::decibelsToGain (get ("compout"));

    const float gainNorm = get ("gain") * 0.1f;
    const float stage1Drive = 1.0f + std::pow (gainNorm, 1.8f) * 26.0f;
    const float stage2Drive = 1.0f + std::pow (gainNorm, 1.5f) * 14.0f;
    const float stage3Drive = 1.0f + std::pow (gainNorm, 1.3f) * 8.0f;
    const float preampMakeup = 0.85f / (1.0f + gainNorm * 0.65f);

    const float masterNorm = get ("master") / 10.0f;
    const float powerAmpDrive = 0.7f + masterNorm * 2.2f;
    const float powerAmpCompensate = 1.0f / (1.0f + masterNorm * 0.4f);

    const bool cabOn = get ("cab") > 0.5f;
    const int cabIdx = (int) get ("cabmodel");
    const bool useConvolution = cabOn && (cabIdx == 0 || (cabIdx == 3 && hasCustomIR));

    float maxGrDb = 0.0f;
    bool anyGateOpen = false;
    for (int c = 0; c < juce::jmin (2, channels); ++c)
    {
        auto* x = buffer.getWritePointer (c);
        for (int n = 0; n < numSamples; ++n)
        {
            float s = x[n] * inGain;

            if (gateOn)
            {
                float absS = std::abs (s);
                gateEnv[c] = absS > gateEnv[c] ? gateAtt * gateEnv[c] + (1.0f - gateAtt) * absS
                                               : gateRel * gateEnv[c] + (1.0f - gateRel) * absS;
                bool open = (gateEnv[c] >= gateThreshLin);
                if (open) anyGateOpen = true;
                float targetGate = open ? 1.0f : 0.0f;
                gateGain[c] = (targetGate > gateGain[c])
                            ? 0.985f * gateGain[c] + 0.015f * targetGate
                            : 0.9985f * gateGain[c] + 0.0015f * targetGate;
                s *= gateGain[c];
            }
            else anyGateOpen = true;

            const float dryDI = s;
            float wet = s;

            if (b1) { wet = b1Lp[c].processSample (std::tanh (b1Mid[c].processSample (b1Hp[c].processSample (wet)) * b1Drive)) * b1Lvl; }
            if (b2)
            {
                float cleanPath = wet * b2CleanRatio;
                float dirt = b2Mid[c].processSample (b2Hp[c].processSample (wet)) * b2DirtGain;
                float clipped = juce::jlimit (-0.85f, 0.85f, (2.0f / juce::MathConstants<float>::pi) * std::atan (dirt * 2.2f));
                wet = b2Tone[c].processSample (cleanPath + clipped) * b2Lvl;
            }
            if (b3) { wet = std::tanh (b3High[c].processSample (b3Hp[c].processSample (wet)) * b3Drive) * b3Lvl; }

            if (compOn)
            {
                const float preComp = wet;
                const float v = std::abs (wet);
                compEnv[c] = v > compEnv[c] ? compA * compEnv[c] + (1.0f - compA) * v : compR * compEnv[c] + (1.0f - compR) * v;
                const float envDb = juce::Decibels::gainToDecibels (compEnv[c] + 1.0e-8f);
                const float over = juce::jmax (0.0f, envDb - compThresh);
                const float redDb = over * (1.0f - 1.0f / compRatio);
                if (redDb > maxGrDb) maxGrDb = redDb;
                const float compWet = wet * juce::Decibels::decibelsToGain (-redDb) * compOut;
                wet = preComp * (1.0f - compMix) + compWet * compMix;
            }

            wet = preEqPeak[c].processSample (preEqHp[c].processSample (wet)) * preEqVolGain;
            x[n] = dryDI * preDryMix + wet * preWetMix;
        }
    }
    gateOpenState.store (anyGateOpen);
    compGrDb.store (maxGrDb);

    juce::dsp::AudioBlock<float> baseBlock (buffer);
    auto osBlock = oversampler->processSamplesUp (baseBlock);
    const int osSamples = (int) osBlock.getNumSamples();

    for (int c = 0; c < juce::jmin (2, (int) osBlock.getNumChannels()); ++c)
    {
        auto* x = osBlock.getChannelPointer (c);
        for (int n = 0; n < osSamples; ++n)
        {
            float s = x[n] * stage1Drive;
            s = (s >= 0.0f) ? std::tanh (s) : std::tanh (s * 0.88f);
            s = stage1Hp[c].processSample (s) * stage2Drive;
            s = (2.0f / juce::MathConstants<float>::pi) * std::atan (s * 1.45f);
            s *= stage3Drive;
            float hardClipped = juce::jlimit (-0.96f, 0.96f, s * 1.35f);
            s = 0.6f * hardClipped + 0.4f * std::tanh (s * 1.5f);
            s = stage3Lp[c].processSample (std::tanh (s * 1.25f)) * preampMakeup;
            x[n] = s;
        }
    }
    oversampler->processSamplesDown (baseBlock);

    for (int c = 0; c < juce::jmin (2, channels); ++c)
    {
        auto* x = buffer.getWritePointer (c);
        for (int n = 0; n < numSamples; ++n)
        {
            float s = ampPres[c].processSample (ampHigh[c].processSample (ampMid[c].processSample (ampLow[c].processSample (x[n]))));
            s = ampResonance[c].processSample (std::tanh (s * powerAmpDrive) * masterNorm * powerAmpCompensate * 1.5f);

            if (cabOn && !useConvolution)
                s = micFilter[c].processSample (cabLp[c].processSample (cabDip[c].processSample (cabRes[c].processSample (cabHp[c].processSample (s)))));

            x[n] = s;
        }
    }

    if (useConvolution)
    {
        juce::dsp::AudioBlock<float> block (buffer);
        juce::dsp::ProcessContextReplacing<float> context (block);
        if (cabIdx == 0) defaultConvolution.process (context);
        else customConvolution.process (context);

        for (int c = 0; c < juce::jmin (2, channels); ++c)
        {
            auto* x = buffer.getWritePointer (c);
            for (int n = 0; n < numSamples; ++n)
                x[n] = micFilter[c].processSample (x[n]);
        }
    }

    const bool limOn = get ("limon") > 0.5f;
    const float ceilingLin = juce::Decibels::decibelsToGain (get ("limceil"));
    const float limRel = std::exp (-1.0f / (float) (currentSampleRate * 0.050));
    bool limTriggered = false;

    for (int c = 0; c < juce::jmin (2, channels); ++c)
    {
        auto* x = buffer.getWritePointer (c);
        for (int n = 0; n < numSamples; ++n)
        {
            float s = postLp[c].processSample (postHp[c].processSample (x[n])) * outCleanGain;
            if (limOn)
            {
                float absS = std::abs (s);
                float neededGain = 1.0f;
                if (absS > ceilingLin) { neededGain = ceilingLin / absS; limTriggered = true; }
                limEnv[c] = (neededGain < limEnv[c]) ? neededGain : limRel * limEnv[c] + (1.0f - limRel) * neededGain;
                s *= limEnv[c];
            }
            x[n] = s;
        }
    }
    limiterActiveState.store (limTriggered);

    if (channels > 0) outputLevelL.store (buffer.getMagnitude (0, 0, numSamples));
    if (channels > 1) outputLevelR.store (buffer.getMagnitude (1, 0, numSamples));
    else outputLevelR.store (outputLevelL.load());
}

juce::AudioProcessorEditor* ThorAudioProcessor::createEditor() { return new ThorAudioProcessorEditor(*this); }

void ThorAudioProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = parameters.copyState();
    if (auto xml = state.createXml())
    {
        xml->setAttribute ("customIRPath", customIRPath);
        copyXmlToBinary (*xml, dest);
    }
}

void ThorAudioProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
    {
        if (xml->hasTagName (parameters.state.getType()))
        {
            parameters.replaceState (juce::ValueTree::fromXml (*xml));
            juce::String savedPath = xml->getStringAttribute ("customIRPath");
            if (savedPath.isNotEmpty()) loadCustomIR (juce::File (savedPath));
        }
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ThorAudioProcessor(); }
