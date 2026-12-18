#include "PluginEditor.h"

namespace
{
    const juce::Colour bg0   { 0xff050a10 };
    const juce::Colour bg1   { 0xff0b1520 };
    const juce::Colour panel { 0xff101e2b };
    const juce::Colour line  { 0xff24516b };
    const juce::Colour cyan  { 0xff43d7ff };
    const juce::Colour text  { 0xffe7f5ff };
}

ThorAudioProcessorEditor::ThorAudioProcessorEditor (ThorAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    setResizable (true, true);
    setResizeLimits (980, 650, 1920, 1200);
    setSize (1280, 820);

    auto makeLabel = [this] (juce::Label& l, const juce::String& s, float size, juce::Colour colour, bool bold = true)
    {
        l.setText (s, juce::dontSendNotification);
        l.setJustificationType (juce::Justification::centredLeft);
        l.setColour (juce::Label::textColourId, colour);
        l.setFont (juce::Font (size, bold ? juce::Font::bold : juce::Font::plain));
        addAndMakeVisible (l);
    };
    makeLabel (brand, "STA   |   STRONG TONES ACADEMY", 13.0f, cyan);
    makeLabel (title, "THOR", 39.0f, text);
    makeLabel (subtitle, "MODERN METAL AMPLIFIER     /     5150 INSPIRED", 12.0f, cyan);
    makeLabel (boostHeading, "01   BOOST PEDALS", 15.0f, cyan);
    makeLabel (compHeading, "02   COMPRESSOR", 15.0f, cyan);
    makeLabel (ampHeading, "03   THOR HIGH-GAIN AMP", 15.0f, cyan);

    setupSlider (input, "INPUT", " dB"); attachSlider (input, "input");
    setupSlider (output, "OUTPUT", " dB"); attachSlider (output, "output");
#define KNOB(var, label, id, unit) setupSlider (var, label, unit); attachSlider (var, id)
    KNOB (b1d, "Drive", "boost1drive", ""); KNOB (b1t, "Tone", "boost1tone", ""); KNOB (b1l, "Level", "boost1level", "");
    KNOB (b2d, "Drive", "boost2drive", ""); KNOB (b2t, "Tone", "boost2tone", ""); KNOB (b2l, "Level", "boost2level", "");
    KNOB (b3d, "Drive", "boost3drive", ""); KNOB (b3t, "Tone", "boost3tone", ""); KNOB (b3l, "Level", "boost3level", "");
    KNOB (ct, "Threshold", "compthreshold", " dB"); KNOB (cr, "Ratio", "compratio", ":1"); KNOB (ca, "Attack", "compattack", " ms");
    KNOB (crel, "Release", "comprelease", " ms"); KNOB (cmix, "Mix", "compmix", " %"); KNOB (co, "Output", "compout", " dB");
    KNOB (gain, "GAIN", "gain", ""); KNOB (low, "LOW", "low", ""); KNOB (mid, "MID", "mid", "");
    KNOB (high, "HIGH", "high", ""); KNOB (presence, "PRESENCE", "presence", ""); KNOB (master, "MASTER", "master", "");
#undef KNOB

    auto makeToggle = [this] (juce::ToggleButton& b, const juce::String& label, const char* id)
    {
        b.setButtonText (label);
        b.setColour (juce::ToggleButton::textColourId, text);
        b.setColour (juce::ToggleButton::tickColourId, cyan);
        b.setColour (juce::ToggleButton::tickDisabledColourId, line);
        addAndMakeVisible (b);
        attachButton (b, id);
    };
    makeToggle (b1on, "GREEN SCREAM  /  ON", "boost1on");
    makeToggle (b2on, "GOLDEN DRIVE  /  ON", "boost2on");
    makeToggle (b3on, "IRON BOOST  /  ON", "boost3on");
    makeToggle (compon, "COMPRESSOR", "compon");
    makeToggle (cabon, "CABINET FILTER", "cab");
    makeToggle (bypass, "BYPASS", "bypass");
}

void ThorAudioProcessorEditor::setupSlider (juce::Slider& s, const juce::String& name, const juce::String& suffix)
{
    s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 76, 18);
    s.setTextValueSuffix (suffix);
    s.setName (name);
    s.setColour (juce::Slider::rotarySliderFillColourId, cyan);
    s.setColour (juce::Slider::rotarySliderOutlineColourId, line);
    s.setColour (juce::Slider::thumbColourId, text);
    s.setColour (juce::Slider::textBoxTextColourId, text);
    s.setColour (juce::Slider::textBoxBackgroundColourId, bg0);
    s.setColour (juce::Slider::textBoxOutlineColourId, line);
    addAndMakeVisible (s);
}
void ThorAudioProcessorEditor::attachSlider (juce::Slider& s, const char* id)
{ sliderAttachments.push_back (std::make_unique<SliderAttachment> (processor.parameters, id, s)); }
void ThorAudioProcessorEditor::attachButton (juce::ToggleButton& b, const char* id)
{ buttonAttachments.push_back (std::make_unique<ButtonAttachment> (processor.parameters, id, b)); }

void ThorAudioProcessorEditor::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    g.setGradientFill (juce::ColourGradient (bg1, 0.0f, 0.0f, bg0, 0.0f, (float) getHeight(), false));
    g.fillAll();
    // Subtle futuristic grid and scan-line accents.
    g.setColour (line.withAlpha (0.20f));
    for (int x = 0; x < getWidth(); x += 32) g.drawVerticalLine (x, 0.0f, (float) getHeight());
    for (int y = 0; y < getHeight(); y += 32) g.drawHorizontalLine (y, 0.0f, (float) getWidth());
    g.setColour (cyan.withAlpha (0.8f));
    g.drawRect (b.reduced (8.0f), 1.5f);

    auto drawPanel = [&g] (juce::Rectangle<int> r)
    {
        g.setColour (panel.withAlpha (0.96f));
        g.fillRoundedRectangle (r.toFloat(), 10.0f);
        g.setColour (line);
        g.drawRoundedRectangle (r.toFloat(), 10.0f, 1.2f);
        g.setColour (cyan.withAlpha (0.55f));
        g.drawLine ((float) r.getX() + 14.0f, (float) r.getY() + 34.0f,
                    (float) r.getRight() - 14.0f, (float) r.getY() + 34.0f, 1.4f);
    };
    const int margin = 20, gap = 14, top = 170;
    const int innerW = getWidth() - margin * 2;
    const int boostW = (innerW - gap) * 56 / 100;
    drawPanel ({ margin, top, boostW, 270 });
    drawPanel ({ margin + boostW + gap, top, innerW - boostW - gap, 270 });
    drawPanel ({ margin, 458, innerW, getHeight() - 480 });

    // THOR / STA emblem: concentric energy rings and a minimal Valknut-like mark.
    const float cx = (float) getWidth() - 58.0f, cy = 75.0f;
    g.setColour (cyan.withAlpha (0.35f));
    g.drawEllipse (cx - 26.0f, cy - 26.0f, 52.0f, 52.0f, 1.4f);
    g.drawEllipse (cx - 19.0f, cy - 19.0f, 38.0f, 38.0f, 1.0f);
    g.setColour (text.withAlpha (0.85f));
    juce::Path rune;
    rune.startNewSubPath (cx, cy - 13.0f); rune.lineTo (cx + 12.0f, cy + 9.0f);
    rune.lineTo (cx - 12.0f, cy + 9.0f); rune.closeSubPath();
    rune.startNewSubPath (cx, cy + 13.0f); rune.lineTo (cx + 12.0f, cy - 9.0f);
    rune.lineTo (cx - 12.0f, cy - 9.0f); rune.closeSubPath();
    g.strokePath (rune, juce::PathStrokeType (1.3f));
}

void ThorAudioProcessorEditor::resized()
{
    const int w = getWidth(), margin = 20, gap = 14;
    brand.setBounds (margin, 12, 420, 20);
    title.setBounds (margin, 31, 220, 48);
    subtitle.setBounds (margin + 220, 48, 460, 24);
    boostHeading.setBounds (margin + 12, 174, 300, 26);
    compHeading.setBounds (margin + (w - margin * 2 - gap) * 56 / 100 + gap + 12, 174, 280, 26);
    ampHeading.setBounds (margin + 12, 462, 360, 26);

    const int innerW = w - margin * 2;
    const int boostW = (innerW - gap) * 56 / 100;
    const int pedalW = boostW / 3;
    const int pedalY = 212;
    juce::Slider* pedalKnobs[9] = { &b1d, &b1t, &b1l, &b2d, &b2t, &b2l, &b3d, &b3t, &b3l };
    for (int i = 0; i < 9; ++i)
    {
        const int pedal = i / 3, knob = i % 3;
        pedalKnobs[i]->setBounds (margin + pedal * pedalW + knob * (pedalW / 3), pedalY, pedalW / 3, 112);
    }
    juce::ToggleButton* pedalToggles[3] = { &b1on, &b2on, &b3on };
    for (int i = 0; i < 3; ++i) pedalToggles[i]->setBounds (margin + i * pedalW + 8, 365, pedalW - 16, 28);

    const int cx = margin + boostW + gap, cw = innerW - boostW - gap;
    juce::Slider* compKnobs[6] = { &ct, &cr, &ca, &crel, &cmix, &co };
    for (int i = 0; i < 6; ++i)
        compKnobs[i]->setBounds (cx + (i % 3) * (cw / 3), 210 + (i / 3) * 112, cw / 3, 108);
    compon.setBounds (cx + 8, 402, cw / 2 - 12, 26);
    bypass.setBounds (cx + cw / 2, 402, cw / 2 - 12, 26);

    input.setBounds (margin + 10, 510, 112, 132);
    output.setBounds (w - margin - 122, 510, 112, 132);
    juce::Slider* ampKnobs[6] = { &gain, &low, &mid, &high, &presence, &master };
    const int ampStart = margin + 132, ampEnd = w - margin - 254;
    const int each = (ampEnd - ampStart) / 6;
    for (int i = 0; i < 6; ++i) ampKnobs[i]->setBounds (ampStart + i * each, 510, each, 132);
    cabon.setBounds (w - margin - 220, getHeight() - 48, 210, 26);
}
