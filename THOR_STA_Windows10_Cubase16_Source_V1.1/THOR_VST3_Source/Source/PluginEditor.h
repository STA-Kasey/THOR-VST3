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

        auto knobR = radius * 0.84f;
        juce::ColourGradient bodyGrad (juce::Colour (0xff2b3846), centre.x - knobR * 0.5f, centre.y - knobR * 0.5f,
                                       juce::Colour (0xff0b1118), centre.x + knobR * 0.6f, centre.y + knobR * 0.6f, true);
        g.setGradientFill (bodyGrad);
        g.fillEllipse (centre.x - knobR, centre.y - knobR, knobR * 2.0f, knobR * 2.0f);

        auto innerR = knobR * 0.72f;
        g.setColour (juce::Colour (0xff16202b));
        g.fillEllipse (centre.x - innerR, centre.y - innerR, innerR * 2.0f, innerR * 2.0f);
        g.setColour (juce::Colour (0xff3c5268));
        g.drawEllipse (centre.x - innerR, centre.y - innerR, innerR * 2.0f, innerR * 2.0f, 1.0f);

        auto arcR = radius * 0.92f;
        juce::Path bgArc;
        bgArc.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
        g.setColour (juce::Colour (0xff1a2c3d));
        g.strokePath (bgArc, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        juce::Path activeArc;
        activeArc.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f, rotaryStartAngle, angle, true);
        g.setColour (juce::Colour (0xff43d7ff));
        g.strokePath (activeArc, juce::PathStrokeType (2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        juce::Path pointer;
        pointer.startNewSubPath (centre.getPointOnCircumference (knobR * 0.22f, angle));
        pointer.lineTo (centre.getPointOnCircumference (knobR * 0.88f, angle));
        g.setColour (juce::Colours::white);
        g.strokePath (pointer, juce::PathStrokeType (2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool, bool) override
    {
        auto bounds = b.getLocalBounds().toFloat();
        bool on = b.getToggleState();

        // Draw realistic circular LED indicator (no square box!)
        float ledSize = juce::jmin (14.0f, juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.45f);
        float cx = bounds.getCentreX();
        float cy = (bounds.getHeight() > 45.0f) ? (bounds.getY() + bounds.getHeight() * 0.36f) : bounds.getCentreY();

        if (on)
        {
            g.setColour (juce::Colour (0xff43d7ff).withAlpha (0.35f));
            g.fillEllipse (cx - ledSize * 1.1f, cy - ledSize * 1.1f, ledSize * 2.2f, ledSize * 2.2f);
            g.setColour (juce::Colour (0xff7ef0ff));
            g.fillEllipse (cx - ledSize * 0.5f, cy - ledSize * 0.5f, ledSize, ledSize);
            g.setColour (juce::Colours::white);
            g.fillEllipse (cx - ledSize * 0.2f, cy - ledSize * 0.2f, ledSize * 0.4f, ledSize * 0.4f);
        }
        else
        {
            g.setColour (juce::Colour (0xff0a131c));
            g.fillEllipse (cx - ledSize * 0.5f, cy - ledSize * 0.5f, ledSize, ledSize);
            g.setColour (juce::Colour (0xff2b3e50));
            g.drawEllipse (cx - ledSize * 0.5f, cy - ledSize * 0.5f, ledSize, ledSize, 1.2f);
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

    // Top Tuner & Preset Bar
    juce::TextButton tunerToggleBtn { "TUNER" }, tunerMuteBtn { "MUTE" };
    juce::Label tunerNoteLabel, tunerCentsLabel;
    float currentCentsOffset = 0.0f;
    bool hasValidPitch = false;

    juce::ComboBox presetBox;
    juce::TextButton prevPresetBtn { "<" }, nextPresetBtn { ">" }, savePresetBtn { "" }, loadPresetBtn { "" };

    // Knobs
    juce::Slider input, output;
    juce::Slider gateThresh, limCeil;
    juce::Slider b1d, b1t, b1l, b2d, b2t, b2l, b3d, b3t, b3l;
    juce::Slider preHpf, preFreq, preBandGain, preQ, preVol, preMix;
    juce::Slider ct, cr, ca, crel, cmix, co;
    juce::Slider gain, low, mid, high, presence, master, resonance;
    juce::Slider micPos, postHpf, postLpf;

    // Toggles & Labels
    juce::ToggleButton gateOn, limOn, b1on, b2on, b3on, compon, cabon, bypass;
    juce::TextButton prevCabBtn { "<" }, nextCabBtn { ">" }, loadIrBtn { "IR" };
    juce::Label cabNameLabel, gateLabel, limLabel, resLabel, postHpfLbl, postLpfLbl;
    juce::Label preHpfLbl, preFreqLbl, preGainLbl, preQLbl, preVolLbl, preMixLbl;

    std::unique_ptr<juce::FileChooser> fileChooser;
    std::vector<std::unique_ptr<SliderAttachment>> sliderAttachments;
    std::vector<std::unique_ptr<ButtonAttachment>> buttonAttachments;

    void setupKnob (juce::Slider&, const juce::String& suffix, bool showTextBox, double defaultVal);
    void attachSlider (juce::Slider&, const char*);
    void attachButton (juce::ToggleButton&, const char*);
    void drawLedMeter (juce::Graphics& g, juce::Rectangle<float> area, float level);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ThorAudioProcessorEditor)
};
