#include "PluginProcessor.h"
#include "PluginEditor.h"

static std::unique_ptr<juce::AudioParameterFloat> pFloat (const char* id, const char* name, float lo, float hi, float def, const juce::String& unit = {})
{
    return std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{id, 1}, name,
        juce::NormalisableRange<float>(lo, hi), def, unit);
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

    l.add(pBool("boost1on", "Green Scream On", false));
    l.add(pFloat("boost1drive", "Green Scream Drive", 0.0f, 10.0f, 2.0f));
    l.add(pFloat("boost1tone", "Green Scream Tone", 0.0f, 10.0f, 5.5f));
    l.add(pFloat("boost1level", "Green Scream Level", 0.0f, 10.0f, 7.0f));

    l.add(pBool("boost2on", "Golden Drive On", false));
    l.add(pFloat("boost2drive", "Golden Drive Drive", 0.0f, 10.0f, 3.0f));
    l.add(pFloat("boost2tone", "Golden Drive Tone", 0.0f, 10.0f, 5.5f));
    l.add(pFloat("boost2level", "Golden Drive Level", 0.0f, 10.0f, 6.5f));

    l.add(pBool("boost3on", "Iron Boost On", false));
    l.add(pFloat("boost3drive", "Iron Boost Drive", 0.0f, 10.0f, 1.5f));
    l.add(pFloat("boost3tone", "Iron Boost Tone", 0.0f, 10.0f, 6.5f));
    l.add(pFloat("boost3level", "Iron Boost Level", 0.0f, 10.0f, 7.5f));

    l.add(pFloat("pretight", "Pre-EQ Tight Cut", 40.0f, 250.0f, 95.0f, " Hz"));
    l.add(pFloat("premid", "Pre-EQ Mid Push", -6.0f, 9.0f, 2.5f, " dB"));
    l.add(pFloat("pregain", "Pre-EQ Volume", -24.0f, 24.0f, 0.0f, " dB"));

    l.add(pBool("compon", "Compressor On", false));
    l.add(pFloat("compthreshold", "Compressor Threshold", -60.0f, 0.0f, -24.0f, " dB"));
    l.add(pFloat("compratio", "Compressor Ratio", 1.0f, 12.0f, 4.0f, ":1"));
    l.add(pFloat("compattack", "Compressor Attack", 1.0f, 100.0f, 10.0f, " ms"));
    l.add(pFloat("comprelease", "Compressor Release", 10.0f, 500.0f, 100.0f, " ms"));
    l.add(pFloat("compmix", "Compressor Mix", 0.0f, 100.0f, 70.0f, " %"));
    l.add(pFloat("compout", "Compressor Output", -12.0f, 12.0f, 0.0f, " dB"));

    l.add(pFloat("gain", "Amp Gain", 0.0f, 10.0f, 7.5f));
    l.add(pFloat("low", "Low", 0.0f, 10.0f, 6.5f));
    l.add(pFloat("mid", "Mid", 0.0f, 10.0f, 7.0f));
    l.add(pFloat("high", "High", 0.0f, 10.0f, 6.5f));
    l.add(pFloat("presence", "Presence", 0.0f, 10.0f, 7.0f));
    l.add(pFloat("master", "Power Amp Master", 0.0f, 10.0f, 8.0f));
    l.add(pFloat("resonance", "Power Amp Resonance", 0.0f, 10.0f, 6.5f));

    l.add(pBool("cab", "Cabinet On", true));
    l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"cabmodel", 1}, "Cabinet Model",
        juce::StringArray{"5150_MesaV30.wav", "THOR_1960_G12T75.wav", "STA_Fatboy_2x12.wav", "Custom External IR"}, 0));
    l.add(pFloat("micpos", "Mic Position", 0.0f, 100.0f, 50.0f, " %"));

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
    return { "STA Metal Power", "Djent Tight 7-String", "888 Brutal Rhythm", "Klon Solo Lead", "Classic Crunch Rock", "Raw Amp (Cab Off)" };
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
    setP ("limon", 1.0f); setP ("limceil", -0.3f); setP ("bypass", 0.0f);

    if (currentPresetIndex == 0)
    {
        setP ("boost1on", 1.0f); setP ("boost1drive", 1.5f); setP ("boost1tone", 6.0f); setP ("boost1level", 7.2f);
        setP ("pretight", 95.0f); setP ("premid", 2.5f); setP ("pregain", 0.0f);
        setP ("gain", 7.5f); setP ("low", 6.5f); setP ("mid", 7.0f); setP ("high", 6.5f);
        setP ("presence", 7.0f); setP ("master", 8.0f); setP ("resonance", 6.5f); setP ("micpos", 45.0f);
    }
    else if (currentPresetIndex == 1)
    {
        setP ("gatethresh", -48.0f);
        setP ("boost3on", 1.0f); setP ("boost3drive", 1.0f); setP ("boost3tone", 7.5f); setP ("boost3level", 8.0f);
        setP ("pretight", 155.0f); setP ("premid", 4.5f); setP ("pregain", 2.0f);
        setP ("gain", 6.8f); setP ("low", 5.5f); setP ("mid", 7.8f); setP ("high", 7.2f);
        setP ("presence", 7.8f); setP ("master", 7.5f); setP ("resonance", 5.0f); setP ("micpos", 30.0f);
    }
    else if (currentPresetIndex == 2)
    {
        setP ("boost1on", 1.0f); setP ("boost1drive", 2.5f); setP ("boost1tone", 5.5f); setP ("boost1level", 7.5f);
        setP ("pretight", 110.0f); setP ("premid", 1.5f); setP ("pregain", 1.5f);
        setP ("gain", 8.5f); setP ("low", 7.2f); setP ("mid", 5.2f); setP ("high", 7.0f);
        setP ("presence", 7.5f); setP ("master", 8.5f); setP ("resonance", 7.8f); setP ("micpos", 50.0f);
    }
    else if (currentPresetIndex == 3)
    {
        setP ("boost2on", 1.0f); setP ("boost2drive", 4.5f); setP ("boost2tone", 6.2f); setP ("boost2level", 7.5f);
        setP ("compon", 1.0f); setP ("compthreshold", -22.0f); setP ("compratio", 4.0f); setP ("compmix", 65.0f);
        setP ("pretight", 80.0f); setP ("premid", 3.5f); setP ("pregain", 1.0f);
        setP ("gain", 7.8f); setP ("low", 6.2f); setP ("mid", 8.2f); setP ("high", 6.5f);
        setP ("presence", 6.2f); setP ("master", 8.2f); setP ("resonance", 6.0f); setP ("micpos", 60.0f);
    }
    else if (currentPresetIndex == 4)
    {
        setP ("boost2on", 1.0f); setP ("boost2drive", 3.5f); setP ("boost2tone", 5.8f); setP ("boost2level", 6.5f);
        setP ("pretight", 70.0f); setP ("premid", 1.0f); setP ("pregain", -2.0f);
        setP ("gain", 5.2f); setP ("low", 6.0f); setP ("mid", 7.5f); setP ("high", 6.2f);
        setP ("presence", 6.0f); setP ("master", 8.8f); setP ("resonance", 6.2f);
        setP ("cabmodel", 1.0f); setP ("micpos", 55.0f);
    }
    else if (currentPresetIndex == 5)
    {
        setP ("cab", 0.0f);
        setP ("gain", 7.5f); setP ("low", 6.5f); setP ("mid", 7.0f); setP ("high", 6.5f);
        setP ("presence", 7.0f); setP ("master", 8.0f); setP ("resonance", 6.5f);
    }
}

void ThorAudioProcessor::prepareToPlay (double sr, int block)
{
    currentSampleRate = sr > 0 ? sr : 44100.0;
    juce::dsp::ProcessSpec spec { currentSampleRate, (juce::uint32) block, (juce::uint32) getTotalNumOutputChannels() };
    defaultConvolution.prepare (spec);
    customConvolution.prepare (spec);

    for (int c = 0; c < 2; ++c)
    {
        b1Hp[c].reset(); b1Mid[c].reset(); b1Lp[c].reset();
        b2Hp[c].reset(); b2Mid[c].reset(); b2Tone[c].reset();
        b3Hp[c].reset(); b3High[c].reset();
        preEqHp[c].reset(); preEqMid[c].reset();
        ampLow[c].reset(); ampMid[c].reset(); ampHigh[c].reset(); ampPres[c].reset(); ampResonance[c].reset();
        cabHp[c].reset(); cabRes[c].reset(); cabDip[c].reset(); cabLp[c].reset(); micFilter[c].reset();
        compEnv[c] = 0.0f; gateEnv[c] = 0.0f; gateGain[c] = 1.0f; limEnv[c] = 1.0f;
    }
    updateFilters();
}

void ThorAudioProcessor::releaseResources() {}
void ThorAudioProcessor::updateFilters()
{
    if (currentSampleRate <= 0) return;

    float b1ToneFreq = 1800.0f + get("boost1tone") * 320.0f;
    float b2ToneDb   = (get("boost2tone") - 5.0f) * 2.2f;
    float b3BiteGain = juce::Decibels::decibelsToGain((get("boost3tone") - 5.0f) * 1.4f);

    float preHpFreq  = get("pretight");
    float preMidGain = juce::Decibels::decibelsToGain(get("premid"));

    float lowDb  = (get("low") - 5.0f) * 2.4f;
    float midDb  = (get("mid") - 5.0f) * 2.2f;
    float highDb = (get("high") - 5.0f) * 2.4f;
    float presDb = (get("presence") - 5.0f) * 2.6f;
    float resDb  = (get("resonance") - 5.0f) * 2.4f;

    int cabIdx = (int) get("cabmodel");
    float micPos = get("micpos") * 0.01f;
    float micCutoff = 11000.0f - micPos * 6200.0f;

    float resFreq = 95.0f, dipFreq = 1400.0f, cabLpFreq = 6400.0f;
    if (cabIdx == 2) { resFreq = 85.0f; dipFreq = 2100.0f; cabLpFreq = 5200.0f; }

    for (int c = 0; c < 2; ++c)
    {
        b1Hp[c].coefficients  = Coeffs::makeHighPass (currentSampleRate, 150.0f, 0.707f);
        b1Mid[c].coefficients = Coeffs::makePeakFilter (currentSampleRate, 740.0f, 1.1f, juce::Decibels::decibelsToGain(6.5f));
        b1Lp[c].coefficients  = Coeffs::makeLowPass (currentSampleRate, b1ToneFreq, 0.707f);

        b2Hp[c].coefficients   = Coeffs::makeHighPass (currentSampleRate, 110.0f, 0.707f);
        b2Mid[c].coefficients  = Coeffs::makePeakFilter (currentSampleRate, 1020.0f, 1.15f, juce::Decibels::decibelsToGain(7.5f));
        b2Tone[c].coefficients = Coeffs::makeHighShelf (currentSampleRate, 1800.0f, 0.75f, juce::Decibels::decibelsToGain(b2ToneDb));

        b3Hp[c].coefficients   = Coeffs::makeHighPass (currentSampleRate, 220.0f, 0.85f);
        b3High[c].coefficients = Coeffs::makePeakFilter (currentSampleRate, 1650.0f, 1.3f, b3BiteGain * 1.45f);

        preEqHp[c].coefficients  = Coeffs::makeHighPass (currentSampleRate, preHpFreq, 0.75f);
        preEqMid[c].coefficients = Coeffs::makePeakFilter (currentSampleRate, 850.0f, 1.2f, preMidGain);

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

    if (channels > 0) inputLevelL.store (buffer.getMagnitude (0, 0, numSamples) * inGain);
    if (channels > 1) inputLevelR.store (buffer.getMagnitude (1, 0, numSamples) * inGain);
    else inputLevelR.store (inputLevelL.load());

    if (get ("bypass") > 0.5f)
    {
        outputLevelL.store (inputLevelL.load());
        outputLevelR.store (inputLevelR.load());
        return;
    }

    const bool gateOn = get ("gateon") > 0.5f;
    const float gateThreshLin = juce::Decibels::decibelsToGain (get ("gatethresh"));
    const float gateAtt = std::exp (-1.0f / (float) (currentSampleRate * 0.0005));
    const float gateRel = std::exp (-1.0f / (float) (currentSampleRate * 0.045));

    const bool b1 = get ("boost1on") > 0.5f;
    const float b1Drive = 1.2f + get ("boost1drive") * 0.65f;
    const float b1Lvl = juce::Decibels::decibelsToGain ((get ("boost1level") - 5.0f) * 2.2f);

    const bool b2 = get ("boost2on") > 0.5f;
    const float b2NormDrive = get ("boost2drive") * 0.1f;
    const float b2CleanRatio = 1.0f - (b2NormDrive * 0.75f);
    const float b2DirtGain = 1.4f + b2NormDrive * 8.5f;
    const float b2Lvl = juce::Decibels::decibelsToGain ((get ("boost2level") - 5.0f) * 2.6f);

    const bool b3 = get ("boost3on") > 0.5f;
    const float b3Drive = 1.15f + get ("boost3drive") * 0.45f;
    const float b3Lvl = juce::Decibels::decibelsToGain ((get ("boost3level") - 5.0f) * 2.4f);

    const float preEqVolGain = juce::Decibels::decibelsToGain (get ("pregain"));
    const bool compOn = get ("compon") > 0.5f;
    const float compThresh = get ("compthreshold");
    const float compRatio = get ("compratio");
    const float compA = std::exp (-1.0f / (float) (currentSampleRate * get ("compattack") * 0.001));
    const float compR = std::exp (-1.0f / (float) (currentSampleRate * get ("comprelease") * 0.001));
    const float compMix = get ("compmix") * 0.01f;
    const float compOut = juce::Decibels::decibelsToGain (get ("compout"));

    const float ampDrive = 1.5f + std::pow (get ("gain") / 10.0f, 1.35f) * 18.0f;
    const float masterNorm = get ("master") / 10.0f;
    const float powerAmpDrive = 0.6f + masterNorm * 1.85f;
    const float powerAmpCompensate = 1.0f / (1.0f + masterNorm * 0.35f);
    const bool cabOn = get ("cab") > 0.5f;
    const int cabIdx = (int) get ("cabmodel");
    const bool useConvolution = cabOn && (cabIdx == 0 || (cabIdx == 3 && hasCustomIR));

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
                float targetGate = (gateEnv[c] >= gateThreshLin) ? 1.0f : 0.0f;
                gateGain[c] = (targetGate > gateGain[c])
                            ? 0.985f * gateGain[c] + 0.015f * targetGate
                            : 0.9985f * gateGain[c] + 0.0015f * targetGate;
                s *= gateGain[c];
            }

            if (b1)
            {
                s = b1Hp[c].processSample (s);
                s = b1Mid[c].processSample (s);
                s = std::tanh (s * b1Drive);
                s = b1Lp[c].processSample (s) * b1Lvl;
            }

            if (b2)
            {
                float cleanPath = s * b2CleanRatio;
                float dirt = b2Hp[c].processSample (s);
                dirt = b2Mid[c].processSample (dirt) * b2DirtGain;
                float clipped = (2.0f / juce::MathConstants<float>::pi) * std::atan (dirt * 1.6f);
                s = b2Tone[c].processSample (cleanPath + clipped) * b2Lvl;
            }

            if (b3)
            {
                s = b3Hp[c].processSample (s);
                s = b3High[c].processSample (s);
                s = std::tanh (s * b3Drive) * b3Lvl;
            }

            if (compOn)
            {
                const float preComp = s;
                const float v = std::abs (s);
                compEnv[c] = v > compEnv[c] ? compA * compEnv[c] + (1.0f - compA) * v : compR * compEnv[c] + (1.0f - compR) * v;
                const float envDb = juce::Decibels::gainToDecibels (compEnv[c] + 1.0e-8f);
                const float over = juce::jmax (0.0f, envDb - compThresh);
                const float redDb = over * (1.0f - 1.0f / compRatio);
                const float wet = s * juce::Decibels::decibelsToGain (-redDb) * compOut;
                s = preComp * (1.0f - compMix) + wet * compMix;
            }

            s = preEqHp[c].processSample (s);
            s = preEqMid[c].processSample (s);
            s *= preEqVolGain;

            s *= ampDrive;
            s = std::tanh (s * 1.4f);
            s = std::tanh ((s + 0.12f * s * s) * 1.35f);
            s = std::tanh (s * 1.25f);
            s *= 0.45f;

            s = ampLow[c].processSample (s);
            s = ampMid[c].processSample (s);
            s = ampHigh[c].processSample (s);
            s = ampPres[c].processSample (s);

            s = std::tanh (s * powerAmpDrive) * masterNorm * powerAmpCompensate * 1.35f;
            s = ampResonance[c].processSample (s);

            if (cabOn && !useConvolution)
            {
                s = cabHp[c].processSample (s);
                s = cabRes[c].processSample (s);
                s = cabDip[c].processSample (s);
                s = cabLp[c].processSample (s);
                s = micFilter[c].processSample (s);
            }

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

    for (int c = 0; c < juce::jmin (2, channels); ++c)
    {
        auto* x = buffer.getWritePointer (c);
        for (int n = 0; n < numSamples; ++n)
        {
            float s = x[n] * outCleanGain;
            if (limOn)
            {
                float absS = std::abs (s);
                float neededGain = (absS > ceilingLin) ? (ceilingLin / absS) : 1.0f;
                if (neededGain < limEnv[c])
                    limEnv[c] = neededGain;
                else
                    limEnv[c] = limRel * limEnv[c] + (1.0f - limRel) * neededGain;
                s *= limEnv[c];
            }
            x[n] = s;
        }
    }

    if (channels > 0) outputLevelL.store (buffer.getMagnitude (0, 0, numSamples));
    if (channels > 1) outputLevelR.store (buffer.getMagnitude (1, 0, numSamples));
    else outputLevelR.store (outputLevelL.load());
}

juce::AudioProcessorEditor* ThorAudioProcessor::createEditor() { return new ThorAudioProcessorEditor(*this); }

void ThorAudioProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    xml->setAttribute ("customIRPath", customIRPath);
    copyXmlToBinary (*xml, dest);
}

void ThorAudioProcessor::setStateInformation (const void* data, int size)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, size));
    if (xml && xml->hasTagName (parameters.state.getType()))
    {
        parameters.replaceState (juce::ValueTree::fromXml (*xml));
        juce::String savedPath = xml->getStringAttribute ("customIRPath");
        if (savedPath.isNotEmpty())
            loadCustomIR (juce::File (savedPath));
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ThorAudioProcessor(); }
