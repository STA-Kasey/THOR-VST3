#include "PluginProcessor.h"
#include "PluginEditor.h"

static std::unique_ptr<juce::AudioParameterFloat> pFloat (const char* id, const char* name, float lo, float hi, float def, const juce::String& unit = {}, float skew = 1.0f)
{
    juce::NormalisableRange<float> range (lo, hi, 0.01f);
    if (skew != 1.0f) range.setSkewForCentre (skew);
    return std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{id, 1}, name, range, def, unit);
}

static std::unique_ptr<juce::AudioParameterBool> pBool (const char* id, const char* name, bool def)
{ return std::make_unique<juce::AudioParameterBool>(juce::ParameterID{id, 1}, name, def); }

ThorAudioProcessor::APVTS::ParameterLayout ThorAudioProcessor::createParameterLayout()
{
    APVTS::ParameterLayout l;
    // All knobs default to exact 12 o'clock (50% normalized position)
    l.add(pFloat("input", "Input", -60.0f, 60.0f, 0.0f, " dB"));
    l.add(pFloat("output", "Output (Clean)", -12.0f, 12.0f, 0.0f, " dB"));
    l.add(pBool("gateon", "Noise Gate On", false));
    l.add (pFloat ("gatethresh", "Gate Threshold", -90.0f, 0.0f, -60.0f, " dB"));
    l.add (pFloat ("limceil",    "Limiter Ceiling", -6.0f, 0.0f, -0.1f, " dB"));
    l.add(pBool("tuneron", "Tuner On", false));
    l.add(pBool("tunermute", "Tuner Mute", false));

    // 01 Compressor (Left Module: Threshold, Ratio, Attack, Release, Mix, Output)
    l.add(pBool("compon", "Compressor On", false));
    l.add(pFloat ("compthreshold","Comp Threshold", -60.0f, 0.0f, -10.0f, " dB"));
     l.add (pFloat ("compratio","Comp Ratio", 1.0f, 100.0f, 4.0f, ":1"));
    l.add (pFloat ("compattack",    "Comp Attack", 0.01f, 100.0f, 10.0f, " ms"));
    l.add (pFloat ("comprelease",   "Comp Release", 1.0f, 500.0f, 150.0f, " ms"));
    l.add (pFloat ("compmix",       "Comp Mix", 0.0f, 100.0f, 100.0f, " %"));
    l.add (pFloat ("compout",       "Comp Output", -60.0f, 60.0f, 0.0f, " dB"));

    // 02 Boost Pedals (Right Module: Green Scream, Golden Drive, Iron Boost)
    l.add(pBool("boost1on", "Green Scream On", false));
    l.add(pFloat("boost1drive", "Green Scream Drive", 0.0f, 15.0f, 1.0f));
    l.add(pFloat("boost1tone", "Green Scream Tone", 0.0f, 10.0f, 5.0f));
    l.add(pFloat("boost1level", "Green Scream Level", 0.0f, 15.0f, 7.5f));

    l.add(pBool("boost2on", "Golden Drive On", false));
    l.add(pFloat("boost2drive", "Golden Drive Drive", 0.0f, 15.0f, 1.0f));
    l.add(pFloat("boost2tone", "Golden Drive Tone", 0.0f, 10.0f, 5.0f));
    l.add(pFloat("boost2level", "Golden Drive Level", 0.0f, 15.0f, 7.5f));

    l.add(pBool("boost3on", "Iron Boost On", false));
    l.add(pFloat("boost3drive", "Iron Boost Drive", 0.0f, 15.0f, 1.0f));
    l.add(pFloat("boost3tone", "Iron Boost Tone", 0.0f, 10.0f, 5.0f));
    l.add(pFloat("boost3level", "Iron Boost Level", 0.0f, 15.0f, 7.5f));

    // 03 Parametric Pre-EQ (7 Knobs: HPF, LPF, PEAK, FREQ, Q, MIX, LEVEL)
    l.add(pFloat("prehpf", "Pre-EQ HPF", 20.0f, 20000.0f, 80.0f, " Hz", 800.0f));
    l.add(pFloat("prelpf", "Pre-EQ LPF", 20.0f, 20000.0f, 4000.0f, " Hz", 4000.0f));
    l.add(pFloat("prebandgain", "Pre-EQ Peak", -40.0f, 40.0f, 0.0f, " dB"));
    l.add(pFloat("prefreq", "Pre-EQ Freq", 20.0f, 20000.0f, 1400.0f, " Hz", 1400.0f));
    l.add(pFloat("preq", "Pre-EQ Q", 0.1f, 100.0f, 1.2f, "", 1.2f));
    l.add(pFloat("premix", "Pre-EQ Mix", 0.0f, 100.0f, 100.0f, " %"));
    l.add(pFloat("prevol", "Pre-EQ Level", -60.0f, 60.0f, 0.0f, " dB"));

    // 04 888 Amplifier (7 Knobs: GAIN, LOW, MID, HIGH, PRESENCE, RESONANCE, MASTER)
    l.add(pFloat("gain", "Amp Gain", 0.0f, 10.0f, 5.0f));
    l.add(pFloat("low", "Low", 0.0f, 10.0f, 5.0f));
    l.add(pFloat("mid", "Mid", 0.0f, 10.0f, 5.0f));
    l.add(pFloat("high", "High", 0.0f, 10.0f, 5.0f));
    l.add(pFloat("presence", "Presence", 0.0f, 10.0f, 5.0f));
    l.add(pFloat("resonance", "Power Amp Resonance", 0.0f, 10.0f, 5.0f));
    l.add(pFloat("master", "Power Amp Master", 0.0f, 10.0f, 5.0f));

    // 05 Cabinet / IR + Parametric Post-EQ (5 Knobs: HPF, LPF, PEAK, FREQ, Q)
    l.add(pBool("cab", "Cabinet On", true));
    l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"cabmodel", 1}, "Cabinet Model",
        juce::StringArray { "5150_MesaV30.wav", "Custom External IR" }, 0));
    l.add(pFloat("posthpf", "Post-EQ HPF", 20.0f, 20000.0f, 75.0f, " Hz", 75.0f));
    l.add(pFloat("postlpf", "Post-EQ LPF", 20.0f, 20000.0f, 9500.0f, " Hz", 9500.0f));
    l.add(pFloat("postpeak", "Post-EQ Peak", -30.0f, 30.0f, 0.0f, " dB"));
    l.add(pFloat("postfreq", "Post-EQ Freq", 20.0f, 20000.0f, 750.0f, " Hz", 750.0f));
    l.add(pFloat("postq", "Post-EQ Q", 0.1f, 100.0f, 1.2f, "", 1.2f));

    l.add(pBool("limon", "Output Limiter On", true));
    l.add(pFloat("limceil", "Limiter Ceiling", -12.0f, 0.0f, -0.1f, " dB"));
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

float ThorAudioProcessor::get (const char* id) const
{
    float v = parameters.getRawParameterValue(id)->load();
    return std::isfinite (v) ? v : 0.0f;
}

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
            param->setValueNotifyingHost (param->convertTo0to1 (1.0f));
    }
}

juce::String ThorAudioProcessor::getCurrentCabName() const
{
       int idx = (int) get ("cabmodel");
    if (idx == 1) return hasCustomIR ? customIRName : "Click [IR] to Load WAV";
    return "STA Secret Cabinet";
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
    setP ("gateon", 1.0f); setP ("gatethresh", -55.0f);
    setP ("boost1on", 0.0f); setP ("boost2on", 0.0f); setP ("boost3on", 0.0f);
    setP ("compon", 0.0f); setP ("cab", 1.0f); setP ("cabmodel", 0.0f);
    setP ("prehpf", 110.0f); setP ("prelpf", 14000.0f); setP ("prebandgain", 3.0f);
    setP ("prefreq", 850.0f); setP ("preq", 1.5f); setP ("premix", 100.0f); setP ("prevol", 0.0f);
    setP ("posthpf", 75.0f); setP ("postlpf", 13000.0f); setP ("postpeak", 0.0f); setP ("postfreq", 800.0f); setP ("postq", 1.5f);
    setP ("limon", 1.0f); setP ("limceil", -0.3f); setP ("bypass", 0.0f);

    if (currentPresetIndex == 0) // STA Metal Power
    {
        setP ("boost1on", 1.0f); setP ("boost1drive", 3.0f); setP ("boost1tone", 6.5f); setP ("boost1level", 7.5f);
        setP ("gain", 6.5f); setP ("low", 6.2f); setP ("mid", 6.5f); setP ("high", 6.8f);
        setP ("presence", 7.0f); setP ("resonance", 6.5f); setP ("master", 7.5f);
    }
    else if (currentPresetIndex == 1) // Djent Tight 7-String
    {
        setP ("gatethresh", -46.0f);
        setP ("boost3on", 1.0f); setP ("boost3drive", 2.5f); setP ("boost3tone", 8.0f); setP ("boost3level", 8.5f);
        setP ("prehpf", 180.0f); setP ("prefreq", 1450.0f); setP ("prebandgain", 6.0f); setP ("preq", 2.0f); setP ("premix", 85.0f);
        setP ("gain", 6.2f); setP ("low", 5.5f); setP ("mid", 7.8f); setP ("high", 7.4f);
        setP ("presence", 7.8f); setP ("resonance", 5.2f); setP ("master", 7.5f);
    }
    else if (currentPresetIndex == 2) // 888 Brutal Rhythm
    {
        setP ("boost1on", 1.0f); setP ("boost1drive", 4.0f); setP ("boost1tone", 6.0f); setP ("boost1level", 8.0f);
        setP ("prehpf", 120.0f); setP ("prefreq", 780.0f); setP ("prebandgain", 5.0f); setP ("prevol", 4.0f);
        setP ("gain", 8.5f); setP ("low", 7.2f); setP ("mid", 5.2f); setP ("high", 7.2f);
        setP ("presence", 7.8f); setP ("resonance", 8.0f); setP ("master", 8.2f);
    }
    else if (currentPresetIndex == 3) // Klon Solo Lead
    {
        setP ("compon", 1.0f); setP ("compthreshold", -22.0f); setP ("compratio", 4.0f); setP ("compmix", 65.0f);
        setP ("boost2on", 1.0f); setP ("boost2drive", 6.0f); setP ("boost2tone", 6.8f); setP ("boost2level", 8.0f);
        setP ("gain", 7.5f); setP ("low", 6.0f); setP ("mid", 8.2f); setP ("high", 6.8f);
        setP ("presence", 6.5f); setP ("resonance", 6.0f); setP ("master", 8.0f);
    }
       else if (currentPresetIndex == 4) // Crystal Clean
    {
        setP ("compon", 1.0f); setP ("compthreshold", -26.0f); setP ("compratio", 3.0f); setP ("compmix", 50.0f);
        setP ("prehpf", 60.0f); setP ("prebandgain", 0.0f); setP ("prevol", -6.0f);
        setP ("gain", 0.5f); setP ("low", 5.5f); setP ("mid", 6.0f); setP ("high", 7.2f);
        setP ("presence", 7.5f); setP ("resonance", 5.0f); setP ("master", 8.2f);
    }

    else if (currentPresetIndex == 5) // Raw Amp (Cab Off)
    {
        setP ("cab", 0.0f);
        setP ("gain", 7.0f); setP ("low", 6.5f); setP ("mid", 7.0f); setP ("high", 6.8f);
        setP ("presence", 7.2f); setP ("resonance", 6.5f); setP ("master", 7.5f);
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
        preEqHp[c].reset(); preEqLp[c].reset(); preEqPeak[c].reset();
        stage1Hp[c].reset(); stage3Lp[c].reset();
        ampLow[c].reset(); ampMid[c].reset(); ampHigh[c].reset(); ampPres[c].reset(); ampResonance[c].reset();
        cabHp[c].reset(); cabRes[c].reset(); cabDip[c].reset(); cabLp[c].reset(); micFilter[c].reset();
        postEqHp[c].reset(); postEqLp[c].reset(); postEqPeak[c].reset();
        compEnv[c] = 0.0f; gateEnv[c] = 0.0f; gateGain[c] = 1.0f; limEnv[c] = 1.0f;
    }
    updateFilters();
}

void ThorAudioProcessor::releaseResources() {}

void ThorAudioProcessor::updateFilters()
{
    if (currentSampleRate <= 0) return;
    double osRate = currentSampleRate * 4.0;

     // 1. Tone 範圍設定：三顆各自的變動中心完全錯開
    float b1ToneFreq = 1100.0f + get("boost1tone") * 650.0f;         // 1,100 Hz ~ 7,600 Hz
    float b2ToneDb   = (get("boost2tone") - 5.0f) * 2.4f;            // -12.0 dB ~ +12.0 dB
    // 1. Boost 3 Tone 範圍：取中間平衡值（+2.0 dB ~ +12.5 dB），保留明亮度（仍大於 Boost 2）但消除過量尖刺
    float b3BiteDb = 2.0f + get("boost3tone") * 1.05f;
    
    //float b3BiteDb   = 3.0f + get("boost3tone") * 1.3f;              // +3.0 dB ~ +16.0 dB（亮感與撕裂度明顯 > Boost 2）

    
        // 1. Tone 範圍設定：Boost 1 寬頻暗亮變化，Boost 2 清脆亮感，Boost 3 更強烈的銳利亮感 (3 > 2)
        // 1. 提高 Tone 最低與最高截止頻率，避免低頻悶糊、讓高頻解析度完全釋放
///    float b1ToneFreq = 1200.0f + get("boost1tone") * 680.0f;         // 1,200 Hz ~ 8,000 Hz（通透不悶）
 //   float b1ToneFreq = 550.0f + get("boost1tone") * 465.0f;          // 550 Hz ~ 5,200 Hz
    // 1. Tone 範圍：維持「3 > 2」的亮感階梯，但斜率更精準現代化
///    float b2ToneDb = (get("boost2tone") - 5.0f) * 2.2f;              // -11.0 dB ~ +11.0 dB
///    float b3BiteDb = 2.0f + get("boost3tone") * 1.15f;               // +2.0 dB ~ +13.5 dB（亮感與切弦推力穩穩大於 Boost 2）
 //   float b2ToneDb   = (get("boost2tone") - 5.0f) * 2.1f;            // -10.5 dB ~ +10.5 dB（中點 0dB，往右清脆透亮）
 //   float b3BiteDb   = 1.5f + get("boost3tone") * 1.0f;              // +1.5 dB ~ +15.5 dB（整體亮感與推力明顯大於 Boost 2）

    
    // 1. Tone 範圍重新調校（Boost 1 跨度加大，Boost 2 & 3 消除尖刺感）
//    float b1ToneFreq = 550.0f + get("boost1tone") * 465.0f;          // 550 Hz ~ 5,200 Hz（轉動超有感）
//    float b2ToneDb   = (get("boost2tone") - 5.0f) * 2.4f;            // -12 dB ~ +12 dB（平滑不刺耳）
//    float b3BiteDb   = -2.0f + get("boost3tone") * 1.4f;             // -2 dB ~ +12 dB（從溫和到兇猛）

    //float b1ToneFreq = 1400.0f + get("boost1tone") * 550.0f;
    //float b2ToneDb   = (get("boost2tone") - 5.0f) * 3.7f;
    //float b3BiteDb   = 5.0f + get("boost3tone") * 1.3f;
    //float b1ToneFreq = 1500.0f + get("boost1tone") * 420.0f;
    //float b2ToneDb   = (get("boost2tone") - 5.0f) * 3.2f;
    //float b3BiteDb   = 5.0f + get("boost3tone") * 1.3f;

    // 7-Knob Parametric Pre-EQ (HPF, LPF, PEAK, FREQ, Q)
    float preHpFreq   = juce::jlimit (20.0f, 20000.0f, get("prehpf"));
    float preLpFreq   = juce::jlimit (20.0f, 20000.0f, get("prelpf"));
    float prePeakFreq = juce::jlimit (20.0f, 20000.0f, get("prefreq"));
    float prePeakGain = juce::Decibels::decibelsToGain (get("prebandgain"));
    float prePeakQ    = juce::jlimit (0.3f, 100.0f, get("preq"));

//    float lowDb  = (get("low") - 5.0f) * 2.8f;
    //float midDb  = (get("mid") - 5.0f) * 2.6f;
    //float highDb = (get("high") - 5.0f) * 2.8f;
        // 共用 S 型細膩曲線：中間常用區平緩好微調，兩端精準達到設定的最大 dB
    auto fineCurve = [] (float knobVal, float maxDb) {
        float norm = (knobVal - 5.0f) * 0.2f; // 轉換為 -1.0 到 +1.0
        float shaped = 0.45f * norm + 0.55f * (norm * norm * norm);
        return shaped * maxDb;
    };

    // 中頻與高頻：套用 S 型曲線 + 上限鎖定為原本刻度 8.0 的強度 (±7.5 dB)
    float midDb  = fineCurve (get ("mid"), 7.5f);
    float highDb = fineCurve (get ("high"), 7.5f);

    // 低頻、極高頻、極低頻：套用 S 型曲線 + 保留原本最大上限 (±12.0 dB)
    float lowDb  = fineCurve (get ("low"), 12.0f);
    float presDb = fineCurve (get ("presence"), 12.0f);
    float resDb  = fineCurve (get ("resonance"), 12.0f);


    
//    float presDb = (get("presence") - 5.0f) * 3.0f;
//    float resDb  = (get("resonance") - 5.0f) * 2.8f;

    // 5-Knob Parametric Post-EQ (HPF, LPF, PEAK, FREQ, Q)
    float postHpFreq   = juce::jlimit (20.0f, 20000.0f, get("posthpf"));
    float postLpFreq   = juce::jlimit (20.0f, 20000.0f, get("postlpf"));
    float postPeakFreq = juce::jlimit (20.0f, 20000.0f, get("postfreq"));
    float postPeakGain = juce::Decibels::decibelsToGain (get("postpeak"));
    float postPeakQ    = juce::jlimit (0.3f, 100.0f, get("postq"));

    int cabIdx = (int) get("cabmodel");
    float resFreq = 95.0f, dipFreq = 1400.0f, cabLpFreq = 6400.0f;
    if (cabIdx == 2) { resFreq = 85.0f; dipFreq = 2100.0f; cabLpFreq = 5200.0f; }

    for (int c = 0; c < 2; ++c)
    {

                // Boost 1: TS808 Silicon Diode Clipping EQ

        // 2. Boost 1【厚實中頻拳擊感 / Modern 808X】：保留較多低頻下盤 (145Hz) + 880Hz 飽滿中頻推力
    b1Hp[c].coefficients  = Coeffs::makeHighPass (currentSampleRate, 145.0f, 0.85f);
    b1Mid[c].coefficients = Coeffs::makePeakFilter (currentSampleRate, 880.0f, 1.15f, juce::Decibels::decibelsToGain(7.5f));
    b1Lp[c].coefficients  = Coeffs::makeLowPass (currentSampleRate, b1ToneFreq, 0.707f);

    // 3. Boost 2【透明清脆解析度 / Modern Klon】：收緊低頻至 200Hz + 1650Hz 清脆撥弦顆粒 + 2600Hz 空氣亮感
    b2Hp[c].coefficients   = Coeffs::makeHighPass (currentSampleRate, 200.0f, 0.90f);
    b2Mid[c].coefficients  = Coeffs::makePeakFilter (currentSampleRate, 1650.0f, 1.15f, juce::Decibels::decibelsToGain(6.5f));
    b2Tone[c].coefficients = Coeffs::makeHighShelf (currentSampleRate, 2600.0f, 0.707f, juce::Decibels::decibelsToGain(b2ToneDb));

        // 2. Boost 3 濾波器：低切收回至 245Hz（保留琴身共鳴不乾扁），高頻中心降回 2700Hz 並放寬 Q 值（消除嘎嘎聲）
    b3Hp[c].coefficients   = Coeffs::makeHighPass (currentSampleRate, 245.0f, 0.90f);
    b3High[c].coefficients = Coeffs::makePeakFilter (currentSampleRate, 2700.0f, 0.95f, juce::Decibels::decibelsToGain(b3BiteDb));
    // 4. Boost 3【極限降弦手術刀 / Fortin 33】：激進 290Hz 低切 + 3200Hz 鋼弦金屬撕裂咬合
//    b3Hp[c].coefficients   = Coeffs::makeHighPass (currentSampleRate, 290.0f, 1.00f);
//    b3High[c].coefficients = Coeffs::makePeakFilter (currentSampleRate, 3200.0f, 1.10f, juce::Decibels::decibelsToGain(b3BiteDb));
        
        // 2. 現代化 OD808X / Precision Drive 曲線：低切 195Hz、中頻上移至 950Hz 並降低凸起消除鼻音
  ///      b1Hp[c].coefficients  = Coeffs::makeHighPass (currentSampleRate, 195.0f, 0.85f);
  ///      b1Mid[c].coefficients = Coeffs::makePeakFilter (currentSampleRate, 950.0f, 1.05f, juce::Decibels::decibelsToGain(5.5f));
  ///      b1Lp[c].coefficients  = Coeffs::makeLowPass (currentSampleRate, b1ToneFreq, 0.707f);
   //     b1Hp[c].coefficients  = Coeffs::makeHighPass (currentSampleRate, 175.0f, 0.9f);
   //     b1Mid[c].coefficients = Coeffs::makePeakFilter (currentSampleRate, 780.0f, 1.3f, juce::Decibels::decibelsToGain(10.0f));
   //     b1Lp[c].coefficients  = Coeffs::makeLowPass (currentSampleRate, b1ToneFreq, 0.85f);

        // 2. Boost 2（現代透明高速推子：收緊下盤至 165Hz，中頻上移至 1400Hz 消除老式肥厚感）
   ///     b2Hp[c].coefficients   = Coeffs::makeHighPass (currentSampleRate, 165.0f, 0.85f);
   ///     b2Mid[c].coefficients  = Coeffs::makePeakFilter (currentSampleRate, 1400.0f, 1.10f, juce::Decibels::decibelsToGain(5.0f));
   ///     b2Tone[c].coefficients = Coeffs::makeHighShelf (currentSampleRate, 2500.0f, 0.707f, juce::Decibels::decibelsToGain(b2ToneDb));

        // 3. Boost 3（極限現代 Djent / Fortin 33 風格：250Hz 俐落低切 + 2950Hz 鋼弦撕裂咬合）
   ///     b3Hp[c].coefficients   = Coeffs::makeHighPass (currentSampleRate, 250.0f, 0.95f);
   ///     b3High[c].coefficients = Coeffs::makePeakFilter (currentSampleRate, 2950.0f, 1.05f, juce::Decibels::decibelsToGain(b3BiteDb));

        
        // Boost 2: Klon Centaur Charge-Pump（2200Hz 玻璃光澤亮感，溫潤清脆）
 //       b2Hp[c].coefficients   = Coeffs::makeHighPass (currentSampleRate, 125.0f, 0.8f);
 //       b2Mid[c].coefficients  = Coeffs::makePeakFilter (currentSampleRate, 1150.0f, 1.2f, juce::Decibels::decibelsToGain(8.0f));
 //       b2Tone[c].coefficients = Coeffs::makeHighShelf (currentSampleRate, 2200.0f, 0.80f, juce::Decibels::decibelsToGain(b2ToneDb));

        // Boost 3: Fortin Grind / TC Bipolar（2800Hz 高頻切弦亮感，亮度與侵略性明顯高於 Boost 2）
 //       b3Hp[c].coefficients   = Coeffs::makeHighPass (currentSampleRate, 230.0f, 1.1f);
 //       b3High[c].coefficients = Coeffs::makePeakFilter (currentSampleRate, 2850.0f, 1.10f, juce::Decibels::decibelsToGain(b3BiteDb));

        
        // TS808 Silicon Diode Clipping EQ
  //      b1Hp[c].coefficients  = Coeffs::makeHighPass (currentSampleRate, 175.0f, 0.9f);
  //      b1Mid[c].coefficients = Coeffs::makePeakFilter (currentSampleRate, 780.0f, 1.3f, juce::Decibels::decibelsToGain(10.0f));
  //      b1Lp[c].coefficients  = Coeffs::makeLowPass (currentSampleRate, b1ToneFreq, 0.85f);

        // Klon Centaur Charge-Pump + Germanium Diode EQ（調降固定中頻凸起，高頻轉折移至 2600Hz 消除尖銳感）
  //      b2Hp[c].coefficients   = Coeffs::makeHighPass (currentSampleRate, 125.0f, 0.8f);
  //      b2Mid[c].coefficients  = Coeffs::makePeakFilter (currentSampleRate, 1150.0f, 1.2f, juce::Decibels::decibelsToGain(8.5f));
  //      b2Tone[c].coefficients = Coeffs::makeHighShelf (currentSampleRate, 2600.0f, 0.85f, juce::Decibels::decibelsToGain(b2ToneDb));

        // Fortin Grind / TC Bipolar Transistor Boost（頻率微調至 2150Hz 並放寬 Q 值，保留咬合感但不刺耳）
  //      b3Hp[c].coefficients   = Coeffs::makeHighPass (currentSampleRate, 280.0f, 1.1f);
  //      b3High[c].coefficients = Coeffs::makePeakFilter (currentSampleRate, 2150.0f, 1.15f, juce::Decibels::decibelsToGain(b3BiteDb));

        // TS808 Silicon Diode Clipping EQ (720Hz +13dB Mid Hump)
     //   b1Hp[c].coefficients  = Coeffs::makeHighPass (currentSampleRate, 175.0f, 0.9f);
     //   b1Mid[c].coefficients = Coeffs::makePeakFilter (currentSampleRate, 780.0f, 1.4f, juce::Decibels::decibelsToGain(15.0f));
    //    b1Lp[c].coefficients  = Coeffs::makeLowPass (currentSampleRate, b1ToneFreq, 0.707f);

        // Klon Centaur Charge-Pump + Germanium Diode EQ (1.1kHz +12dB Glass Bite)
   //     b2Hp[c].coefficients   = Coeffs::makeHighPass (currentSampleRate, 125.0f, 0.8f);
  //      b2Mid[c].coefficients  = Coeffs::makePeakFilter (currentSampleRate, 1300.0f, 1.3f, juce::Decibels::decibelsToGain(15.0f));
  //      b2Tone[c].coefficients = Coeffs::makeHighShelf (currentSampleRate, 1900.0f, 1.0f, juce::Decibels::decibelsToGain(b2ToneDb));

        // Fortin Grind / TC Bipolar Transistor Boost (280Hz Tight Cut + 2.4kHz Chainsaw +15dB)
  //      b3Hp[c].coefficients   = Coeffs::makeHighPass (currentSampleRate, 280.0f, 1.1f);
 //       b3High[c].coefficients = Coeffs::makePeakFilter (currentSampleRate, 2400.0f, 1.45f, juce::Decibels::decibelsToGain(b3BiteDb));

        preEqHp[c].coefficients   = Coeffs::makeHighPass (currentSampleRate, preHpFreq, 0.75f);
        preEqLp[c].coefficients   = Coeffs::makeLowPass (currentSampleRate, preLpFreq, 0.707f);
        preEqPeak[c].coefficients = Coeffs::makePeakFilter (currentSampleRate, prePeakFreq, prePeakQ, prePeakGain);

                // 1. 破音級間：提高低切至 145Hz（Q=0.95 產生緊實低頻彈力），放寬高頻至 11.5kHz 保留金屬擦弦聲
        stage1Hp[c].coefficients = Coeffs::makeHighPass (osRate, 145.0f, 0.95f);
        stage3Lp[c].coefficients = Coeffs::makeLowPass (osRate, 11500.0f, 0.707f);

        // 2. 音箱 EQ：切空 420Hz 盒子泥濘感，強化 2.6kHz 粗暴高頻咬合
      //  ampLow[c].coefficients = Coeffs::makePeakFilter (currentSampleRate, 100.0f, 0.90f, juce::Decibels::decibelsToGain(lowDb));
        ampLow[c].coefficients = Coeffs::makePeakFilter (currentSampleRate, 100.0f, 1.0f, juce::Decibels::decibelsToGain(lowDb));
      //  ampLow[c].coefficients       = Coeffs::makeLowShelf (currentSampleRate, 95.0f, 1.4f, juce::Decibels::decibelsToGain(lowDb));
      //  ampMid[c].coefficients       = Coeffs::makePeakFilter (currentSampleRate, 420.0f, 1.25f, juce::Decibels::decibelsToGain(midDb));
     //   ampMid[c].coefficients = Coeffs::makePeakFilter (currentSampleRate, 420.0f, 1.55f, juce::Decibels::decibelsToGain(midDb));
          // 中頻不對稱動態 Q 值：推的時候寬廣飽滿 (1.35f)，砍的時候精準收緊泥濘 (1.75f)
    float midQ = (midDb >= 0.0f) ? 1.35f : 1.75f;
    ampMid[c].coefficients = Coeffs::makePeakFilter (currentSampleRate, 420.0f, midQ, juce::Decibels::decibelsToGain(midDb));

        // 將 High 改為 2500Hz 寬頻峰值（推高時只強化中高頻咬合，不會把 5kHz 以上超高頻推爆）
        ampHigh[c].coefficients = Coeffs::makePeakFilter (currentSampleRate, 2500.0f, 0.70f, juce::Decibels::decibelsToGain(highDb));

      // Presence 維持後級負回授高頻棚架，將 Q 值改為平坦的 0.707f 消除 5kHz 尖峰
        ampPres[c].coefficients = Coeffs::makeHighShelf (currentSampleRate, 5500.0f, 0.707f, juce::Decibels::decibelsToGain(presDb));

        //     ampHigh[c].coefficients      = Coeffs::makeHighShelf (currentSampleRate, 2600.0f, 0.85f, juce::Decibels::decibelsToGain(highDb));
  //      ampPres[c].coefficients      = Coeffs::makeHighShelf (currentSampleRate, 5500.0f, 0.90f, juce::Decibels::decibelsToGain(presDb));

    //    stage1Hp[c].coefficients = Coeffs::makeHighPass (osRate, 95.0f, 0.80f);
    //    stage3Lp[c].coefficients = Coeffs::makeLowPass (osRate, 9200.0f, 0.75f);

        //stage1Hp[c].coefficients = Coeffs::makeHighPass (osRate, 60.0f, 0.707f);
        //stage3Lp[c].coefficients = Coeffs::makeLowPass (osRate, 8500.0f, 0.707f);

//        //ampLow[c].coefficients       = Coeffs::makeLowShelf (currentSampleRate, 125.0f, 0.75f, juce::Decibels::decibelsToGain(lowDb));
//        ampLow[c].coefficients       = Coeffs::makeLowShelf (currentSampleRate, 100.0f, 1.8f, juce::Decibels::decibelsToGain(lowDb));
//        ampMid[c].coefficients       = Coeffs::makePeakFilter (currentSampleRate, 450.0f, 0.85f, juce::Decibels::decibelsToGain(midDb));
//        ampHigh[c].coefficients      = Coeffs::makeHighShelf (currentSampleRate, 2300.0f, 0.75f, juce::Decibels::decibelsToGain(highDb));
 //       ampPres[c].coefficients      = Coeffs::makeHighShelf (currentSampleRate, 52000.0f, 0.85f, juce::Decibels::decibelsToGain(presDb));
  //      //ampPres[c].coefficients      = Coeffs::makeHighShelf (currentSampleRate, 6600.0f, 0.85f, juce::Decibels::decibelsToGain(presDb));
        ampResonance[c].coefficients = Coeffs::makePeakFilter (currentSampleRate, 80.0f, 1.4f, juce::Decibels::decibelsToGain(resDb));

        cabHp[c].coefficients     = Coeffs::makeHighPass (currentSampleRate, 75.0f, 0.85f);
        cabRes[c].coefficients    = Coeffs::makePeakFilter (currentSampleRate, resFreq, 2.2f, juce::Decibels::decibelsToGain(4.5f));
        cabDip[c].coefficients    = Coeffs::makePeakFilter (currentSampleRate, dipFreq, 1.8f, juce::Decibels::decibelsToGain(-5.5f));
        cabLp[c].coefficients     = Coeffs::makeLowPass (currentSampleRate, cabLpFreq, 0.9f);
        micFilter[c].coefficients = Coeffs::makeLowPass (currentSampleRate, 7800.0f, 0.707f);

        postEqHp[c].coefficients   = Coeffs::makeHighPass (currentSampleRate, postHpFreq, 0.75f);
        postEqLp[c].coefficients   = Coeffs::makeLowPass (currentSampleRate, postLpFreq, 0.707f);
        postEqPeak[c].coefficients = Coeffs::makePeakFilter (currentSampleRate, postPeakFreq, postPeakQ, postPeakGain);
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

    // Compressor (Dry/Wet Mix -> Overall Output)
    const bool compOn = get ("compon") > 0.5f;
    const float compThresh = get ("compthreshold");
    const float compRatio = juce::jmax (1.0f, get ("compratio"));
    const float compA = std::exp (-1.0f / (float) (currentSampleRate * juce::jmax (1.0f, get ("compattack")) * 0.001));
    const float compR = std::exp (-1.0f / (float) (currentSampleRate * juce::jmax (10.0f, get ("comprelease")) * 0.001));
    const float compMix = get ("compmix") * 0.01f;
    const float compOut = juce::Decibels::decibelsToGain (get ("compout"));

    // High-Gain Circuit Pedals (從 1.0x 純淨推力到高飽和削波，讓 Drive 旋鈕 0~10 變化極度明顯)
    const bool b1 = get ("boost1on") > 0.5f;
    const float b1Norm = get ("boost1drive") * 0.1f;
    const float b1Drive = 1.0f + std::pow (b1Norm, 1.6f) * 28.0f;
    const float b1Lvl = juce::Decibels::decibelsToGain ((get ("boost1level") - 2.5f) * 3.5f);

    const bool b2 = get ("boost2on") > 0.5f;
    const float b2NormDrive = get ("boost2drive") * 0.1f;
    const float b2CleanRatio = 1.0f - (b2NormDrive * 0.85f);
    const float b2DirtGain = 1.0f + std::pow (b2NormDrive, 1.5f) * 24.0f;
    const float b2Lvl = juce::Decibels::decibelsToGain ((get ("boost2level") - 2.5f) * 3.7f);

    const bool b3 = get ("boost3on") > 0.5f;
    const float b3Norm = get ("boost3drive") * 0.1f;
    const float b3Drive = 1.0f + std::pow (b3Norm, 1.6f) * 22.0f;
    const float b3Lvl = juce::Decibels::decibelsToGain ((get ("boost3level") - 2.0f) * 4.0f);

    
//    High-Gain Circuit Pedals (TS808 Silicon, Klon Germanium, Fortin Bipolar)
//    const bool b1 = get ("boost1on") > 0.5f;
//    const float b1Drive = 2.8f + get ("boost1drive") * 2.2f;
//    const float b1Lvl = juce::Decibels::decibelsToGain ((get ("boost1level") - 2.5f) * 3.5f); // Up to +26 dB

//    const bool b2 = get ("boost2on") > 0.5f;
//    const float b2NormDrive = get ("boost2drive") * 0.1f;
//    const float b2CleanRatio = 1.0f - (b2NormDrive * 0.6f);
//    const float b2DirtGain = 3.5f + b2NormDrive * 18.0f;
//    const float b2Lvl = juce::Decibels::decibelsToGain ((get ("boost2level") - 2.5f) * 3.7f); // Up to +28 dB

//    const bool b3 = get ("boost3on") > 0.5f;
//    const float b3Drive = 2.2f + get ("boost3drive") * 1.6f;
//    const float b3Lvl = juce::Decibels::decibelsToGain ((get ("boost3level") - 2.0f) * 4.0f); // Up to +32 dB

    // Pre-EQ Mix & Master Level (+/- 48 dB controls Dry+Wet combined signal)
    const float preWetMix = get ("premix") * 0.01f;
    const float preDryMix = 1.0f - preWetMix;
    const float preEqLevelGain = juce::Decibels::decibelsToGain (get ("prevol"));

    // Brutal 888 High-Gain Preamp Scaling (5.0 = 12 o'clock already fierce metal, 10.0 = nuclear)
    const float gainNorm = get ("gain") * 0.1f;
    const float stage1Drive = 1.0f + std::pow (gainNorm, 2.2f) * 78.0f;
    const float stage2Drive = 1.0f + std::pow (gainNorm, 2.0f) * 46.0f;
    const float stage3Drive = 1.0f + std::pow (gainNorm, 1.8f) * 32.0f;
    const float preampMakeup = 0.75f / (1.0f + gainNorm * 0.60f);

    //const float gainNorm = get ("gain") * 0.1f;
    //const float stage1Drive = 1.0f + std::pow (gainNorm, 1.35f) * 48.0f;
    //const float stage2Drive = 1.0f + std::pow (gainNorm, 1.25f) * 24.0f;
    //const float stage3Drive = 1.0f + std::pow (gainNorm, 1.15f) * 14.0f;
    //const float preampMakeup = 0.92f / (1.0f + gainNorm * 0.55f);

    const float masterNorm = get ("master") / 10.0f;
    const float powerAmpDrive = 0.8f + masterNorm * 2.5f;
    const float powerAmpCompensate = 1.0f / (1.0f + masterNorm * 0.4f);

    const bool cabOn = get ("cab") > 0.5f;
    const int cabIdx = (int) get ("cabmodel");
    const bool useConvolution = cabOn && (cabIdx == 0 || (cabIdx == 1 && hasCustomIR));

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

            // 1. Compressor (Mix Dry+Wet first, then Output trim controls combined level)
            if (compOn)
            {
                const float preComp = wet;
                const float v = std::abs (wet);
                compEnv[c] = v > compEnv[c] ? compA * compEnv[c] + (1.0f - compA) * v : compR * compEnv[c] + (1.0f - compR) * v;
                const float envDb = juce::Decibels::gainToDecibels (compEnv[c] + 1.0e-8f);
                const float over = juce::jmax (0.0f, envDb - compThresh);
                const float redDb = over * (1.0f - 1.0f / compRatio);
                if (redDb > maxGrDb) maxGrDb = redDb;
                const float compWet = wet * juce::Decibels::decibelsToGain (-redDb);
                wet = (preComp * (1.0f - compMix) + compWet * compMix) * compOut;
            }

            // 2. Boost Pedals (TS808 Silicon -> Klon Germanium -> Fortin Bipolar)
            if (b1)
            {
                float d = b1Mid[c].processSample (b1Hp[c].processSample (wet)) * b1Drive;
                float clip = (d >= 0.0f) ? std::tanh (d * 1.25f) : std::tanh (d * 0.95f);
                wet = b1Lp[c].processSample (clip) * b1Lvl;
            }
            if (b2)
            {
                float cleanPath = wet * b2CleanRatio;
                float dirt = b2Mid[c].processSample (b2Hp[c].processSample (wet)) * b2DirtGain;
                float geClip = juce::jlimit (-0.82f, 0.82f, (2.0f / juce::MathConstants<float>::pi) * std::atan (dirt * 2.6f));
                wet = b2Tone[c].processSample (cleanPath + geClip) * b2Lvl;
            }
            if (b3)
            {
                float b3Sig = b3High[c].processSample (b3Hp[c].processSample (wet)) * b3Drive;
                wet = std::tanh (b3Sig) * b3Lvl;
            }

            // 3. Parametric Pre-EQ (HPF -> LPF -> Peak) -> Mix (Dry+Wet) -> Level (+/-48dB combined)
            wet = preEqPeak[c].processSample (preEqLp[c].processSample (preEqHp[c].processSample (wet)));
            x[n] = (dryDI * preDryMix + wet * preWetMix) * preEqLevelGain;
        }
    }
    gateOpenState.store (anyGateOpen);
    compGrDb.store (maxGrDb);

    // 4. 4x Oversampled Gojira-Style Aggressive High-Gain Preamp
    juce::dsp::AudioBlock<float> baseBlock (buffer);
    auto osBlock = oversampler->processSamplesUp (baseBlock);
    const int osSamples = (int) osBlock.getNumSamples();

    for (int c = 0; c < juce::jmin (2, (int) osBlock.getNumChannels()); ++c)
    {
        auto* x = osBlock.getChannelPointer (c);
        float prevIn = 0.0f;
        for (int n = 0; n < osSamples; ++n)
        {
            // 預強調撥弦瞬間的高頻金屬撞擊感（String Clank Pre-Emphasis）
            float clankBoost = (x[n] - prevIn) * 0.65f;
            prevIn = x[n];
            float s = (x[n] + clankBoost) * stage1Drive;

            // 第一級：強不對稱削波（產生豐富奇偶次金屬泛音）
            s = (s >= 0.0f) ? std::tanh (s * 1.50f) : std::tanh (s * 0.65f);
            s = stage1Hp[c].processSample (s) * stage2Drive;

            // 第二級：高斜率電晶體/冷偏壓削波（切開低頻糊感）
            s = (2.0f / juce::MathConstants<float>::pi) * std::atan (s * 2.35f);
            s *= stage3Drive;

            // 第三級：高比例硬削波（極度粗暴顆粒感）
            float hardClipped = juce::jlimit (-0.78f, 0.78f, s * 2.10f);
            s = 0.88f * hardClipped + 0.12f * std::tanh (s * 2.2f);
            s = stage3Lp[c].processSample (s) * preampMakeup;
            x[n] = s;
        }
    }

    oversampler->processSamplesDown (baseBlock);

        // 5. Tone Stack & Tube Power Amp (Push-Pull Saturation + Dynamic Sag + Transformer Punch)
    const float sagAtt = std::exp (-1.0f / (float) (currentSampleRate * 0.002));
    const float sagRel = std::exp (-1.0f / (float) (currentSampleRate * 0.035));
    const float sagAmount = masterNorm * 0.35f;

    for (int c = 0; c < juce::jmin (2, channels); ++c)
    {
        auto* x = buffer.getWritePointer (c);
        float sagEnv = 0.0f;
        float prevS = 0.0f;

        for (int n = 0; n < numSamples; ++n)
        {
            float s = ampHigh[c].processSample (ampMid[c].processSample (ampLow[c].processSample (x[n])));

            // 1. 動態電源下垂（大力刷弦時微幅壓縮並迅速回彈）
            float level = std::abs (s);
            sagEnv = (level > sagEnv) ? (sagAtt * sagEnv + (1.0f - sagAtt) * level)
                                      : (sagRel * sagEnv + (1.0f - sagRel) * level);
            float sagCompression = 1.0f / (1.0f + sagEnv * sagAmount);

            // 2. 推挽式不對稱真空管飽和（保留原本的 masterNorm 音量曲線）
            float driven = s * powerAmpDrive * sagCompression;
            float asymBias = 0.06f * masterNorm;
            float tubeOut = std::tanh (driven + asymBias) - std::tanh (asymBias);

            // 3. 輸出變壓器低頻磁滯互動
            float transformerLow = 0.85f * prevS + 0.15f * tubeOut;
            prevS = transformerLow;
            tubeOut += transformerLow * (0.14f * masterNorm);

            s = ampPres[c].processSample (ampResonance[c].processSample (tubeOut * masterNorm * powerAmpCompensate * 1.55f));

            if (cabOn && !useConvolution)
                s = micFilter[c].processSample (cabLp[c].processSample (cabDip[c].processSample (cabRes[c].processSample (cabHp[c].processSample (s)))));

            x[n] = s;
        }
    }


   //   oversampler->processSamplesDown (baseBlock);

    // 5. Tone Stack & Power Amp Saturation
   // for (int c = 0; c < juce::jmin (2, channels); ++c)
   // {
  //      auto* x = buffer.getWritePointer (c);
      //  for (int n = 0; n < numSamples; ++n)
       // {
      //      float s = ampPres[c].processSample (ampHigh[c].processSample (ampMid[c].processSample (ampLow[c].processSample (x[n]))));
    //        s = ampResonance[c].processSample (std::tanh (s * powerAmpDrive) * masterNorm * powerAmpCompensate * 1.55f);

  //          if (cabOn && !useConvolution)
//                s = micFilter[c].processSample (cabLp[c].processSample (cabDip[c].processSample (cabRes[c].processSample (cabHp[c].processSample (s)))));
//
    //        x[n] = s;
    //    }
    //}

    if (useConvolution)
    {
        juce::dsp::AudioBlock<float> block (buffer);
        juce::dsp::ProcessContextReplacing<float> context (block);
        if (cabIdx == 0) defaultConvolution.process (context);
        else customConvolution.process (context);

     //   for (int c = 0; c < juce::jmin (2, channels); ++c)
     //   {
     //       auto* x = buffer.getWritePointer (c);
     //       for (int n = 0; n < numSamples; ++n)
      //          x[n] = micFilter[c].processSample (x[n]);
      //  }
    }

    // 6. Parametric Post-EQ (HPF -> LPF -> Peak) -> Clean Output Gain -> Brickwall Limiter
    const bool limOn = get ("limon") > 0.5f;
    const float ceilingLin = juce::Decibels::decibelsToGain (get ("limceil"));
    const float limRel = std::exp (-1.0f / (float) (currentSampleRate * 0.050));
    bool limTriggered = false;

    for (int c = 0; c < juce::jmin (2, channels); ++c)
    {
        auto* x = buffer.getWritePointer (c);
        for (int n = 0; n < numSamples; ++n)
        {
            float s = postEqPeak[c].processSample (postEqLp[c].processSample (postEqHp[c].processSample (x[n]))) * outCleanGain;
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
            auto tree = juce::ValueTree::fromXml (*xml);
            for (int i = 0; i < tree.getNumChildren(); ++i)
            {
                auto child = tree.getChild (i);
                if (child.hasProperty ("value"))
                {
                    double val = (double) child.getProperty ("value");
                    if (!std::isfinite (val))
                        tree.removeChild (i--, nullptr);
                }
            }
            parameters.replaceState (tree);
            juce::String savedPath = xml->getStringAttribute ("customIRPath");
            if (savedPath.isNotEmpty()) loadCustomIR (juce::File (savedPath));
        }
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ThorAudioProcessor(); }

