#pragma once
#include "PluginProcessor.h"
#include <BinaryData.h>

class ThorLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle, juce::Slider&) override
    {
        auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (3.0f);
        auto radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
        auto centre = bounds.getCentre();
        auto angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

        juce::Path arc;
        arc.addCentredArc (centre.x, centre.y, radius * 0.92f, radius * 0.92f, 0.0f, rotaryStartAngle, angle, true);
        g.setColour (juce::Colour (0xff43d7ff).withAlpha (0.85f));
        g.strokePath (arc, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        juce::Path pointer;
        pointer.startNewSubPath (centre.getPointOnCircumference (radius * 0.25f, angle));
        pointer.lineTo (centre.getPointOnCircumference (radius * 0.85f, angle));
        g.setColour (juce::Colours::white);
        g.strokePath (pointer, juce::PathStrokeType (2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool, bool) override
    {
        auto bounds = b.getLocalBounds().toFloat().reduced (2.0f);
        bool on = b.getToggleState();
        if (on)
        {
            g.setColour (juce::Colour (0xff43d7ff).withAlpha (0.28f));
            g.fillRoundedRectangle (bounds, 6.0f);
            g.setColour (juce::Colour (0xff43d7ff));
            g.drawRoundedRectangle (bounds, 6.0f, 1.8f);
        }
    }

    void drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float, float, const juce::Slider::SliderStyle, juce::Slider&) override
    {
        float cy = y + height * 0.5f;
        g.setColour (juce::Colour (0xff43d7ff).withAlpha (0.75f));
        g.fillRoundedRectangle ((float) x, cy - 2.0f, sliderPos - x, 4.0f, 2.0f);

        g.setColour (juce::Colours::white);
        g.fillEllipse (sliderPos - 6.0f, cy - 6.0f, 12.0f, 12.0f);
        g.setColour (juce::Colour (0xff43d7ff));
        g.drawEllipse (sliderPos - 6.0f, cy - 6.0f, 12.0f, 12.0f, 1.5f);
    }
};

class ThorAudioProcessorEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit ThorAudioProcessorEditor (ThorAudioProcessor&);
    ~ThorAudioProcessorEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void timerCallback() override;

private:
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    ThorAudioProcessor& processor;
    ThorLookAndFeel thorLnf;
    juce::Image bgImage;

    // Right-bottom corner drag resizer
    juce::ComponentBoundsConstrainer resizeConstrainer;
    std::unique_ptr<juce::ResizableCornerComponent> resizerCorner;

    // Top Preset Bar
    juce::ComboBox presetBox;
    juce::TextButton prevPresetBtn { "<" }, nextPresetBtn { ">" }, savePresetBtn { "" }, loadPresetBtn { "" };

    // Main Knobs
    juce::Slider input, output;
    juce::Slider gateThresh, limCeil;
    juce::Slider b1d, b1t, b1l, b2d, b2t, b2l, b3d, b3t, b3l;

    // 5-Knob Parametric Pre-EQ + Pre-Amp Wet/Dry Mix
    juce::Slider preHpf, preFreq, preBandGain, preQ, preVol, preMix;

    // Compressor & 888 Amp
    juce::Slider ct, cr, ca, crel, cmix, co;
    juce::Slider gain, low, mid, high, presence, master, resonance;
    juce::Slider micPos;

    // Toggles & Labels
    juce::ToggleButton gateOn, limOn, b1on, b2on, b3on, compon, cabon, bypass;
    juce::TextButton prevCabBtn { "<" }, nextCabBtn { ">" }, loadIrBtn { "IR" };
    juce::Label cabNameLabel, gateLabel, limLabel, resLabel;
    juce::Label preHpfLbl, preFreqLbl, preGainLbl, preQLbl, preVolLbl, preMixLbl;

    std::unique_ptr<juce::FileChooser> fileChooser;
    std::vector<std::unique_ptr<SliderAttachment>> sliderAttachments;
    std::vector<std::unique_ptr<ButtonAttachment>> buttonAttachments;

    void setupKnob (juce::Slider&, const juce::String& suffix, bool showTextBox);
    void attachSlider (juce::Slider&, const char*);
    void attachButton (juce::ToggleButton&, const char*);
    void drawLedMeter (juce::Graphics& g, juce::Rectangle<float> area, float level);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ThorAudioProcessorEditor)
};
