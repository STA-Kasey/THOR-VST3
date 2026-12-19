#pragma once
#include "PluginProcessor.h"
#include <BinaryData.h>

class ThorLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle, juce::Slider&) override
    {
        auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (1.5f);
        auto radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
        auto centre = bounds.getCentre();
        auto angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

        auto knobR = radius * 0.83f;
        juce::ColourGradient bodyGrad (juce::Colour (0xff2b3846), centre.x - knobR * 0.5f, centre.y - knobR * 0.5f,
                                       juce::Colour (0xff0b1118), centre.x + knobR * 0.6f, centre.y + knobR * 0.6f, true);
        g.setGradientFill (bodyGrad);
        g.fillEllipse (centre.x - knobR, centre.y - knobR, knobR * 2.0f, knobR * 2.0f);

        auto innerR = knobR * 0.72f;
        g.setColour (juce::Colour (0xff16202b));
        g.fillEllipse (centre.x - innerR, centre.y - innerR, innerR * 2.0f, innerR * 2.0f);
        g.setColour (juce::Colour (0xff3c5268));
        g.drawEllipse (centre.x - innerR, centre.y - innerR, innerR * 2.0f, innerR * 2.0f, 1.0f);

        auto arcR = radius * 0.93f;
        juce::Path bgArc;
        bgArc.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
        g.setColour (juce::Colour (0xff1a2c3d));
        g.strokePath (bgArc, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        juce::Path activeArc;
        activeArc.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f, rotaryStartAngle, angle, true);
        g.setColour (juce::Colour (0xff43d7ff));
        g.strokePath (activeArc, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        juce::Path pointer;
        pointer.startNewSubPath (centre.getPointOnCircumference (knobR * 0.20f, angle));
        pointer.lineTo (centre.getPointOnCircumference (knobR * 0.88f, angle));
        g.setColour (juce::Colours::white);
        g.strokePath (pointer, juce::PathStrokeType (2.1f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool, bool) override
    {
        auto bounds = b.getLocalBounds().toFloat();
        bool on = b.getToggleState();

        // Self-illuminated button mode for COMP ON/OFF and BYPASS (no extra side LED)
        if (b.getName() == "COMP_BTN" || b.getName() == "BYPASS_BTN")
        {
            auto r = bounds.reduced (1.5f);
            bool isBypass = (b.getName() == "BYPASS_BTN");
            juce::Colour activeBg  = isBypass ? juce::Colour (0xff6b1c1c) : juce::Colour (0xff125273);
            juce::Colour activeRim = isBypass ? juce::Colour (0xffff4d4d) : juce::Colour (0xff43d7ff);

            g.setColour (on ? activeBg : juce::Colour (0xff070f17));
            g.fillRoundedRectangle (r, 4.0f);
            g.setColour (on ? activeRim : juce::Colour (0xff263a4d));
            g.drawRoundedRectangle (r, 4.0f, 1.5f);

            g.setColour (on ? juce::Colours::white : juce::Colour (0xff7e9bb5));
            g.setFont (juce::Font (isBypass ? 12.0f : 11.0f, juce::Font::bold));
            juce::String label = isBypass ? "BYPASS" : (on ? "COMP ON" : "COMP OFF");
            g.drawText (label, r, juce::Justification::centred, false);
            return;
        }

        // Circular LED indicator for Pedals, Gate, Limiter, and Cabinet IR
        float ledSize = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.68f;
        float cx = bounds.getCentreX();
        float cy = bounds.getCentreY();

        if (on)
        {
            float maxR = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.48f;
            juce::ColourGradient glow (juce::Colour (0xff7ef0ff), cx, cy,
                                       juce::Colour (0xff43d7ff).withAlpha (0.0f), cx + maxR, cy, true);
            g.setGradientFill (glow);
            g.fillEllipse (cx - maxR, cy - maxR, maxR * 2.0f, maxR * 2.0f);

            g.setColour (juce::Colour (0xffa6f6ff));
            g.fillEllipse (cx - ledSize * 0.42f, cy - ledSize * 0.42f, ledSize * 0.84f, ledSize * 0.84f);
            g.setColour (juce::Colours::white);
            g.fillEllipse (cx - ledSize * 0.18f, cy - ledSize * 0.18f, ledSize * 0.36f, ledSize * 0.36f);
        }

        else
        {
            g.setColour (juce::Colour (0xff070e15));
            g.fillEllipse (cx - ledSize * 0.5f, cy - ledSize * 0.5f, ledSize, ledSize);
            g.setColour (juce::Colour (0xff2b3e50));
            g.drawEllipse (cx - ledSize * 0.5f, cy - ledSize * 0.5f, ledSize, ledSize, 1.1f);
        }
    }

    void drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool) override
    {
        auto bounds = b.getLocalBounds().toFloat();
        g.setColour (b.findColour (juce::TextButton::textColourOffId));

        if (b.getName() == "SAVE_ICON")
        {
            auto r = bounds.withSizeKeepingCentre (18.0f, 18.0f);
            g.drawRoundedRectangle (r, 2.0f, 1.6f);
            g.fillRect (r.getX() + 4.0f, r.getY() + 1.0f, 9.0f, 5.5f);
            g.drawRect (r.getX() + 3.5f, r.getBottom() - 7.5f, 11.0f, 6.5f, 1.3f);
            return;
        }
        if (b.getName() == "LOAD_ICON")
        {
            auto r = bounds.withSizeKeepingCentre (20.0f, 16.0f);
            g.fillRoundedRectangle (r.getX(), r.getY(), 8.0f, 3.5f, 1.0f);
            g.drawRoundedRectangle (r.withTrimmedTop (2.0f), 2.0f, 1.6f);
            return;
        }

        g.setFont (juce::jmin (12.5f, bounds.getHeight() * 0.58f));
        g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (1, 0), juce::Justification::centred, 1);
    }
};

class ThorAudioProcessorEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit ThorAudioProcessorEditor (ThorAudioProcessor&);
    ~ThorAudioProcessorEditor() override;
    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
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

    juce::TextButton tunerToggleBtn { "ON" }, tunerMuteBtn { "MUTE" };
    juce::Label tunerNoteLabel, tunerCentsLabel;
    float currentCentsOffset = 0.0f;
    bool hasValidPitch = false;

    juce::ComboBox presetBox;
    juce::TextButton prevPresetBtn { "<" }, nextPresetBtn { ">" }, savePresetBtn { "" }, loadPresetBtn { "" };

    juce::Slider input, output;
    juce::Slider gateThresh, limCeil;

    juce::Slider ct, cr, ca, crel, cmix, co;
    juce::Slider b1d, b1t, b1l, b2d, b2t, b2l, b3d, b3t, b3l;

    juce::Slider gain, low, mid, high, presence, resonance, master;
    juce::Slider preHpf, preLpf, preBandGain, preFreq, preQ, preMix, preVol;
    juce::Slider postHpf, postLpf, postPeak, postFreq, postQ;

    juce::ToggleButton gateOn, limOn, b1on, b2on, b3on, compon, cabon, bypass;
    juce::ToggleButton b1ring, b2ring, b3ring;
    juce::TextButton prevCabBtn { "<" }, nextCabBtn { ">" }, loadIrBtn { "IR" };
    juce::Label cabNameLabel;

    struct KnobEntry { juce::Slider* slider; juce::String suffix; };
    std::vector<KnobEntry> allKnobs;

    std::unique_ptr<juce::FileChooser> fileChooser;
    std::vector<std::unique_ptr<SliderAttachment>> sliderAttachments;
    std::vector<std::unique_ptr<ButtonAttachment>> buttonAttachments;

    void setupKnob (juce::Slider&, const juce::String& suffix, double defaultVal, double lo, double hi);
    void attachSlider (juce::Slider&, const char*);
    void attachButton (juce::ToggleButton&, const char*);
    void drawLedMeter (juce::Graphics& g, juce::Rectangle<float> area, float level);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ThorAudioProcessorEditor)
};
