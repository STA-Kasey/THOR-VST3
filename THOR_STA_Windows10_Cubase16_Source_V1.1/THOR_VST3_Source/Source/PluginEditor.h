#pragma once
#include "PluginProcessor.h"
#include <BinaryData.h>

class ThorLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle, juce::Slider&) override
    {
        auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (2.0f);
        auto radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
        auto centre = bounds.getCentre();
        auto angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

        // 1. Solid dark metallic knob body (covers static background knob completely)
        auto knobR = radius * 0.84f;
        juce::ColourGradient bodyGrad (juce::Colour (0xff2b3846), centre.x - knobR * 0.5f, centre.y - knobR * 0.5f,
                                       juce::Colour (0xff0b1118), centre.x + knobR * 0.6f, centre.y + knobR * 0.6f, true);
        g.setGradientFill (bodyGrad);
        g.fillEllipse (centre.x - knobR, centre.y - knobR, knobR * 2.0f, knobR * 2.0f);

        // Inner metallic cap
        auto innerR = knobR * 0.72f;
        g.setColour (juce::Colour (0xff16202b));
        g.fillEllipse (centre.x - innerR, centre.y - innerR, innerR * 2.0f, innerR * 2.0f);
        g.setColour (juce::Colour (0xff3c5268));
        g.drawEllipse (centre.x - innerR, centre.y - innerR, innerR * 2.0f, innerR * 2.0f, 1.0f);

        // 2. Background track ring & active glowing cyan arc
        auto arcR = radius * 0.92f;
        juce::Path bgArc;
        bgArc.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
        g.setColour (juce::Colour (0xff1a2c3d));
        g.strokePath (bgArc, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        juce::Path activeArc;
        activeArc.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f, rotaryStartAngle, angle, true);
        g.setColour (juce::Colour (0xff43d7ff));
        g.strokePath (activeArc, juce::PathStrokeType (2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // 3. Rotating indicator line on the knob cap
        juce::Path pointer;
        pointer.startNewSubPath (centre.getPointOnCircumference (knobR * 0.22f, angle));
        pointer.lineTo (centre.getPointOnCircumference (knobR * 0.88f, angle));
        g.setColour (juce::Colours::white);
        g.strokePath (pointer, juce::PathStrokeType (2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool, bool) override
    {
        auto bounds = b.getLocalBounds().toFloat().reduced (2.0f);
        if (b.getToggleState())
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
        g.setColour (juce::Colour (0xff0c1824));
        g.fillRoundedRectangle ((float) x, cy - 3.0f, (float) width, 6.0f, 3.0f);

        g.setColour (juce::Colour (0xff43d7ff).withAlpha (0.85f));
        g.fillRoundedRectangle ((float) x, cy - 2.5f, sliderPos - x, 5.0f, 2.5f);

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

    juce::ComponentBoundsConstrainer resizeConstrainer;
    std::unique_ptr<juce::ResizableCornerComponent> resizerCorner;

    juce::ComboBox presetBox;
    juce::TextButton prevPresetBtn { "<" }, nextPresetBtn { ">" }, savePresetBtn { "" }, loadPresetBtn { "" };

    juce::Slider input, output;
    juce::Slider gateThresh, limCeil;
    juce::Slider b1d, b1t, b1l, b2d, b2t, b2l, b3d, b3t, b3l;
    juce::Slider preHpf, preFreq, preBandGain, preQ, preVol, preMix;
    juce::Slider ct, cr, ca, crel, cmix, co;
    juce::Slider gain, low, mid, high, presence, master, resonance;
    juce::Slider micPos;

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
