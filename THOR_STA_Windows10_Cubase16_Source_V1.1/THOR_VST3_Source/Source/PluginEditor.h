#pragma once
#include "PluginProcessor.h"

class ThorAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit ThorAudioProcessorEditor (ThorAudioProcessor&);
    ~ThorAudioProcessorEditor() override = default;
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    ThorAudioProcessor& processor;
    juce::Label brand, title, subtitle;
    juce::Label boostHeading, compHeading, ampHeading;
    juce::Slider input, output, b1d, b1t, b1l, b2d, b2t, b2l, b3d, b3t, b3l;
    juce::Slider ct, cr, ca, crel, cmix, co, gain, low, mid, high, presence, master;
    juce::ToggleButton b1on, b2on, b3on, compon, cabon, bypass;
    std::vector<std::unique_ptr<SliderAttachment>> sliderAttachments;
    std::vector<std::unique_ptr<ButtonAttachment>> buttonAttachments;
    void setupSlider (juce::Slider&, const juce::String&, const juce::String&);
    void attachSlider (juce::Slider&, const char*);
    void attachButton (juce::ToggleButton&, const char*);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ThorAudioProcessorEditor)
};
