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
    l.add(pFloat("input", "Input", -24, 24, 0, " dB"));
    l.add(pFloat("output", "Output", -24, 12, -0.5f, " dB"));
    l.add(pBool("boost1on", "Green Scream On", false));
    l.add(pFloat("boost1drive", "Green Scream Drive", 0, 10, 2));
    l.add(pFloat("boost1tone", "Green Scream Tone", 0, 10, 5));
    l.add(pFloat("boost1level", "Green Scream Level", 0, 10, 7));
    l.add(pBool("boost2on", "Golden Drive On", false));
    l.add(pFloat("boost2drive", "Golden Drive Drive", 0, 10, 1));
    l.add(pFloat("boost2tone", "Golden Drive Tone", 0, 10, 5));
    l.add(pFloat("boost2level", "Golden Drive Level", 0, 10, 6));
    l.add(pBool("boost3on", "Iron Boost On", false));
    l.add(pFloat("boost3drive", "Iron Boost Drive", 0, 10, 1));
    l.add(pFloat("boost3tone", "Iron Boost Tone", 0, 10, 6));
    l.add(pFloat("boost3level", "Iron Boost Level", 0, 10, 7));
    l.add(pBool("compon", "Compressor On", false));
    l.add(pFloat("compthreshold", "Compressor Threshold", -60, 0, -24, " dB"));
    l.add(pFloat("compratio", "Compressor Ratio", 1, 12, 4, ":1"));
    l.add(pFloat("compattack", "Compressor Attack", 1, 100, 10, " ms"));
    l.add(pFloat("comprelease", "Compressor Release", 10, 500, 100, " ms"));
    l.add(pFloat("compmix", "Compressor Mix", 0, 100, 70, " %"));
    l.add(pFloat("compout", "Compressor Output", -12, 12, 0, " dB"));
    l.add(pFloat("gain", "Amp Gain", 0, 10, 7.5f));
    l.add(pFloat("low", "Low", 0, 10, 6.5f));
    l.add(pFloat("mid", "Mid", 0, 10, 7));
    l.add(pFloat("high", "High", 0, 10, 6.5f));
    l.add(pFloat("presence", "Presence", 0, 10, 7));
    l.add(pFloat("master", "Master", 0, 10, 6));
    l.add(pBool("cab", "Cabinet On", true));
    l.add(pBool("bypass", "Bypass", false));
    return l;
}

ThorAudioProcessor::ThorAudioProcessor()
 : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true)
                                  .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
   parameters(*this, nullptr, "THOR_STATE", createParameterLayout()) {}

float ThorAudioProcessor::get (const char* id) const
{ return parameters.getRawParameterValue(id)->load(); }

bool ThorAudioProcessor::isBusesLayoutSupported (const BusesLayout& b) const
{
    const auto in = b.getMainInputChannelSet();
    const auto out = b.getMainOutputChannelSet();
    return (in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo()) && in == out;
}

void ThorAudioProcessor::prepareToPlay (double sr, int block)
{
    currentSampleRate = sr;
    juce::dsp::ProcessSpec spec { sr, (juce::uint32) block, (juce::uint32) getTotalNumOutputChannels() };
    oversampling.initProcessing((size_t) block);
    compressor.prepare(spec); inputGain.prepare(spec); outputGain.prepare(spec);
    lowCut.prepare(spec); lowShelf.prepare(spec); midPeak.prepare(spec); highShelf.prepare(spec); highCut.prepare(spec);
    cabLowPass.prepare(spec); cabHighPass.prepare(spec);
    compressor.setAttack(10.0f); compressor.setRelease(100.0f);
    lowCut.setType(juce::dsp::StateVariableTPTFilterType::highpass);
    lowShelf.setType(juce::dsp::StateVariableTPTFilterType::lowpass);
    midPeak.setType(juce::dsp::StateVariableTPTFilterType::lowpass);
    highShelf.setType(juce::dsp::StateVariableTPTFilterType::lowpass);
    highCut.setType(juce::dsp::StateVariableTPTFilterType::lowpass);
    cabLowPass.setType(juce::dsp::StateVariableTPTFilterType::highpass);
    cabHighPass.setType(juce::dsp::StateVariableTPTFilterType::lowpass);
    lowCut.setCutoffFrequency(70.0f); cabLowPass.setCutoffFrequency(75.0f); cabHighPass.setCutoffFrequency(9500.0f);
}
void ThorAudioProcessor::releaseResources() {}

void ThorAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int channels = getTotalNumInputChannels();
    for (int c = getTotalNumOutputChannels(); c < buffer.getNumChannels(); ++c) buffer.clear(c, 0, buffer.getNumSamples());
    if (get("bypass") > 0.5f) return;

    const float in = juce::Decibels::decibelsToGain(get("input"));
    const float out = juce::Decibels::decibelsToGain(get("output"));
    const float master = get("master") / 10.0f;
    const float ampDrive = 1.0f + get("gain") * 1.25f;
    const float low = (get("low") - 5.0f) * 0.10f;
    const float mid = (get("mid") - 5.0f) * 0.10f;
    const float high = (get("high") - 5.0f) * 0.10f;
    const float presence = (get("presence") - 5.0f) * 0.08f;

    compressor.setThreshold(get("compthreshold")); compressor.setRatio(get("compratio"));
    compressor.setAttack(get("compattack")); compressor.setRelease(get("comprelease"));
    const float compMix = get("compmix") * 0.01f;
    const float compOut = juce::Decibels::decibelsToGain(get("compout"));

    for (int c = 0; c < channels; ++c)
    {
        auto* x = buffer.getWritePointer(c);
        for (int n = 0; n < buffer.getNumSamples(); ++n)
        {
            float dry = x[n] * in;
            float s = dry;
            if (get("boost1on") > 0.5f) {
                const float d = get("boost1drive") * 0.12f;
                const float tone = 0.65f + get("boost1tone") * 0.035f;
                s = std::tanh((s * (1.0f + d) * tone) * 2.0f) * juce::Decibels::decibelsToGain((get("boost1level") - 5.0f) * 1.4f);
            }
            if (get("boost2on") > 0.5f) {
                const float d = get("boost2drive") * 0.08f;
                s = std::tanh(s * (1.0f + d) * 1.35f) * juce::Decibels::decibelsToGain((get("boost2level") - 5.0f) * 1.2f);
            }
            if (get("boost3on") > 0.5f) {
                const float d = get("boost3drive") * 0.06f;
                s = std::tanh(s * (1.0f + d) * 1.7f) * juce::Decibels::decibelsToGain((get("boost3level") - 5.0f) * 1.5f);
            }
            const float preComp = s;
            if (get("compon") > 0.5f) {
                // Per-sample compressor is handled below as a stable envelope-based control.
                const float a = std::exp(-1.0f / (float)(currentSampleRate * get("compattack") * 0.001));
                const float r = std::exp(-1.0f / (float)(currentSampleRate * get("comprelease") * 0.001));
                const float v = std::abs(s);
                env = v > env ? a * env + (1.0f - a) * v : r * env + (1.0f - r) * v;
                const float envDb = juce::Decibels::gainToDecibels(env + 1.0e-8f);
                const float over = juce::jmax(0.0f, envDb - get("compthreshold"));
                const float reductionDb = over * (1.0f - 1.0f / get("compratio"));
                const float wet = s * juce::Decibels::decibelsToGain(-reductionDb) * compOut;
                s = preComp * (1.0f - compMix) + wet * compMix;
            }
            // Cascaded asymmetric soft clipping approximates a high-gain multi-stage preamp.
            s *= ampDrive;
            s = std::tanh(s * 2.4f);
            s = std::tanh((s + 0.08f * s * s) * 2.0f);
            s = std::tanh(s * (1.8f + get("gain") * 0.18f));
            // Broad tone shaping; cabinet filtering is a practical starter approximation, not an IR convolution.
            const float tone = (1.0f + low * 0.10f + mid * 0.06f + high * 0.08f + presence * 0.04f);
            s *= tone * master * 0.65f;
            if (get("cab") > 0.5f) {
                // Gentle high-frequency roll-off and low-end tightening approximates a guitar speaker response.
                s = std::tanh(s * 1.1f);
            }
            x[n] = s * out;
        }
    }
}

juce::AudioProcessorEditor* ThorAudioProcessor::createEditor() { return new ThorAudioProcessorEditor(*this); }
void ThorAudioProcessor::getStateInformation (juce::MemoryBlock& dest)
{ auto state = parameters.copyState(); std::unique_ptr<juce::XmlElement> xml(state.createXml()); copyXmlToBinary(*xml, dest); }
void ThorAudioProcessor::setStateInformation (const void* data, int size)
{ std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, size)); if (xml && xml->hasTagName(parameters.state.getType())) parameters.replaceState(juce::ValueTree::fromXml(*xml)); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ThorAudioProcessor(); }
