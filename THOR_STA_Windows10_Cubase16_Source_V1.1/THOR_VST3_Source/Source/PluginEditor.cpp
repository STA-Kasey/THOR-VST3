#include "PluginEditor.h"

ThorAudioProcessorEditor::ThorAudioProcessorEditor (ThorAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    setLookAndFeel (&thorLnf);
    bgImage = juce::ImageCache::getFromMemory (BinaryData::THOR_STA_GUI_Concept_V2_png,
                                               BinaryData::THOR_STA_GUI_Concept_V2_pngSize);

    resizeConstrainer.setFixedAspectRatio (1280.0 / 853.0);
    resizeConstrainer.setSizeLimits (800, 533, 2560, 1706);
    setConstrainer (&resizeConstrainer);

    resizerCorner = std::make_unique<juce::ResizableCornerComponent> (this, &resizeConstrainer);
    addAndMakeVisible (*resizerCorner);
    setSize (1280, 853);

    // Top Preset Bar
    presetBox.addItemList (processor.getFactoryPresetNames(), 1);
    presetBox.setSelectedId (1, juce::dontSendNotification);
    presetBox.setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff071018));
    presetBox.setColour (juce::ComboBox::textColourId, juce::Colours::white);
    presetBox.setColour (juce::ComboBox::outlineColourId, juce::Colour (0xff234b63));
    presetBox.onChange = [this]
    {
        int idx = presetBox.getSelectedId() - 1;
        if (idx >= 0) processor.loadFactoryPreset (idx);
    };
    addAndMakeVisible (presetBox);

    for (auto* btn : { &prevPresetBtn, &nextPresetBtn, &savePresetBtn, &loadPresetBtn })
    {
        btn->setColour (juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
        btn->setColour (juce::TextButton::textColourOffId, juce::Colour (0xff43d7ff));
        addAndMakeVisible (btn);
    }

    prevPresetBtn.onClick = [this]
    {
        int cur = presetBox.getSelectedId();
        presetBox.setSelectedId ((cur <= 1) ? 6 : cur - 1, juce::sendNotification);
    };
    nextPresetBtn.onClick = [this]
    {
        int cur = presetBox.getSelectedId();
        presetBox.setSelectedId ((cur >= 6) ? 1 : cur + 1, juce::sendNotification);
    };
    savePresetBtn.onClick = [this]
    {
        fileChooser = std::make_unique<juce::FileChooser> ("Save THOR Preset (.xml)", juce::File{}, "*.xml");
        fileChooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
            [this] (const juce::FileChooser& fc)
            {
                auto file = fc.getResult();
                if (file != juce::File{})
                {
                    auto state = processor.parameters.copyState();
                    if (auto xml = state.createXml()) xml->writeTo (file);
                }
            });
    };
    loadPresetBtn.onClick = [this]
    {
        fileChooser = std::make_unique<juce::FileChooser> ("Load THOR Preset (.xml)", juce::File{}, "*.xml");
        fileChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
            [this] (const juce::FileChooser& fc)
            {
                auto file = fc.getResult();
                if (file.existsAsFile())
                {
                    if (auto xml = juce::XmlDocument::parse (file))
                        if (xml->hasTagName (processor.parameters.state.getType()))
                            processor.parameters.replaceState (juce::ValueTree::fromXml (*xml));
                }
            });
    };

    // Input, Output, Noise Gate & Output Limiter
    setupKnob (input, " dB", false);       attachSlider (input, "input");
    setupKnob (output, " dB", false);      attachSlider (output, "output");
    setupKnob (gateThresh, " dB", true);   attachSlider (gateThresh, "gatethresh");
    setupKnob (limCeil, " dB", true);      attachSlider (limCeil, "limceil");

    auto makeMiniLabel = [this] (juce::Label& l, const juce::String& txt)
    {
        l.setText (txt, juce::dontSendNotification);
        l.setJustificationType (juce::Justification::centred);
        l.setColour (juce::Label::textColourId, juce::Colour (0xff43d7ff));
        l.setFont (juce::Font (10.0f, juce::Font::bold));
        addAndMakeVisible (l);
    };
    makeMiniLabel (gateLabel, "NOISE GATE");
    makeMiniLabel (limLabel, "OUT LIMITER");
    makeMiniLabel (resLabel, "RESONANCE");
    makeMiniLabel (preHpfLbl, "PRE HPF");
    makeMiniLabel (preFreqLbl, "EQ FREQ");
    makeMiniLabel (preGainLbl, "EQ GAIN");
    makeMiniLabel (preQLbl, "EQ Q");
    makeMiniLabel (preVolLbl, "PRE VOL");
    makeMiniLabel (preMixLbl, "PRE MIX");

    // 01 Boost Pedals Knobs
    setupKnob (b1d, "", false); attachSlider (b1d, "boost1drive");
    setupKnob (b1t, "", false); attachSlider (b1t, "boost1tone");
    setupKnob (b1l, "", false); attachSlider (b1l, "boost1level");
    setupKnob (b2d, "", false); attachSlider (b2d, "boost2drive");
    setupKnob (b2t, "", false); attachSlider (b2t, "boost2tone");
    setupKnob (b2l, "", false); attachSlider (b2l, "boost2level");
    setupKnob (b3d, "", false); attachSlider (b3d, "boost3drive");
    setupKnob (b3t, "", false); attachSlider (b3t, "boost3tone");
    setupKnob (b3l, "", false); attachSlider (b3l, "boost3level");

    // 5-Knob Parametric Pre-EQ + Pre-Mix (Left Grille 2x3 Matrix) + Resonance
    setupKnob (preHpf, "", true);      attachSlider (preHpf, "prehpf");
    setupKnob (preFreq, "", true);     attachSlider (preFreq, "prefreq");
    setupKnob (preBandGain, "", true); attachSlider (preBandGain, "prebandgain");
    setupKnob (preQ, "", true);        attachSlider (preQ, "preq");
    setupKnob (preVol, "", true);      attachSlider (preVol, "prevol");
    setupKnob (preMix, "%", true);     attachSlider (preMix, "premix");
    setupKnob (resonance, "", true);   attachSlider (resonance, "resonance");

    // 02 Compressor Knobs
    setupKnob (ct, " dB", false);   attachSlider (ct, "compthreshold");
    setupKnob (cr, ":1", false);    attachSlider (cr, "compratio");
    setupKnob (ca, " ms", false);   attachSlider (ca, "compattack");
    setupKnob (crel, " ms", false); attachSlider (crel, "comprelease");
    setupKnob (cmix, " %", false);  attachSlider (cmix, "compmix");
    setupKnob (co, " dB", false);   attachSlider (co, "compout");

    // 03 888 Amplifier 6 Main Knobs (1:1 exact match with background artwork)
    setupKnob (gain, "", false);      attachSlider (gain, "gain");
    setupKnob (low, "", false);       attachSlider (low, "low");
    setupKnob (mid, "", false);       attachSlider (mid, "mid");
    setupKnob (high, "", false);      attachSlider (high, "high");
    setupKnob (presence, "", false);  attachSlider (presence, "presence");
    setupKnob (master, "", false);    attachSlider (master, "master");
    // 04 Cabinet Mic Position Slider
    micPos.setSliderStyle (juce::Slider::LinearHorizontal);
    micPos.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    addAndMakeVisible (micPos);
    attachSlider (micPos, "micpos");

    // Toggles
    for (auto* t : { &gateOn, &limOn, &b1on, &b2on, &b3on, &compon, &cabon, &bypass })
        addAndMakeVisible (t);
    attachButton (gateOn, "gateon");
    attachButton (limOn, "limon");
    attachButton (b1on, "boost1on");
    attachButton (b2on, "boost2on");
    attachButton (b3on, "boost3on");
    attachButton (compon, "compon");
    attachButton (cabon, "cab");
    attachButton (bypass, "bypass");

    // Cabinet Selector & External IR Loader
    for (auto* btn : { &prevCabBtn, &nextCabBtn, &loadIrBtn })
    {
        btn->setColour (juce::TextButton::buttonColourId, juce::Colours::black.withAlpha (0.55f));
        btn->setColour (juce::TextButton::textColourOffId, juce::Colour (0xff43d7ff));
        addAndMakeVisible (btn);
    }
    prevCabBtn.onClick = [this]
    {
        if (auto* p = processor.parameters.getParameter ("cabmodel"))
        {
            int cur = juce::roundToInt (p->convertFrom0to1 (p->getValue()));
            p->setValueNotifyingHost (p->convertTo0to1 ((float) ((cur + 3) % 4)));
        }
    };
    nextCabBtn.onClick = [this]
    {
        if (auto* p = processor.parameters.getParameter ("cabmodel"))
        {
            int cur = juce::roundToInt (p->convertFrom0to1 (p->getValue()));
            p->setValueNotifyingHost (p->convertTo0to1 ((float) ((cur + 1) % 4)));
        }
    };
    loadIrBtn.onClick = [this]
    {
        fileChooser = std::make_unique<juce::FileChooser> ("Select Impulse Response (.wav)", juce::File{}, "*.wav");
        fileChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
            [this] (const juce::FileChooser& fc)
            {
                auto file = fc.getResult();
                if (file.existsAsFile()) processor.loadCustomIR (file);
            });
    };

    cabNameLabel.setJustificationType (juce::Justification::centredLeft);
    cabNameLabel.setColour (juce::Label::textColourId, juce::Colours::white);
    cabNameLabel.setColour (juce::Label::backgroundColourId, juce::Colour (0xff071018));
    cabNameLabel.setFont (juce::Font (13.0f, juce::Font::bold));
    addAndMakeVisible (cabNameLabel);

    startTimerHz (30);
}

ThorAudioProcessorEditor::~ThorAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void ThorAudioProcessorEditor::setupKnob (juce::Slider& s, const juce::String& suffix, bool showTextBox)
{
    s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    s.setNumDecimalPlacesToDisplay (1);
    s.textFromValueFunction = [suffix] (double v) { return juce::String (v, 1) + suffix; };

    if (showTextBox)
    {
        s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 52, 14);
        s.setColour (juce::Slider::textBoxTextColourId, juce::Colours::white);
        s.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colour (0xff071018).withAlpha (0.94f));
        s.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    }
    else
    {
        s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    }
    addAndMakeVisible (s);
}

void ThorAudioProcessorEditor::attachSlider (juce::Slider& s, const char* id)
{ sliderAttachments.push_back (std::make_unique<SliderAttachment> (processor.parameters, id, s)); }

void ThorAudioProcessorEditor::attachButton (juce::ToggleButton& b, const char* id)
{ buttonAttachments.push_back (std::make_unique<ButtonAttachment> (processor.parameters, id, b)); }

void ThorAudioProcessorEditor::timerCallback()
{
    cabNameLabel.setText (" IR :  " + processor.getCurrentCabName(), juce::dontSendNotification);
    repaint();
}

void ThorAudioProcessorEditor::drawLedMeter (juce::Graphics& g, juce::Rectangle<float> area, float level)
{
    float db = juce::Decibels::gainToDecibels (level + 1.0e-6f);
    float norm = juce::jlimit (0.0f, 1.0f, (db + 48.0f) / 54.0f);
    int numLeds = 24;
    float ledH = area.getHeight() / (float) numLeds;

    for (int i = 0; i < numLeds; ++i)
    {
        float ratio = (float) i / (float) numLeds;
        if (ratio <= norm)
        {
            juce::Colour col = (ratio > 0.88f) ? juce::Colours::red
                             : (ratio > 0.72f) ? juce::Colours::orange
                                               : juce::Colour (0xff43d7ff);
            g.setColour (col);
            float yPos = area.getBottom() - (i + 1) * ledH + 1.0f;
            g.fillRoundedRectangle (area.getX(), yPos, area.getWidth(), ledH - 2.0f, 1.0f);
        }
    }
}

void ThorAudioProcessorEditor::paint (juce::Graphics& g)
{
    if (bgImage.isValid())
        g.drawImage (bgImage, getLocalBounds().toFloat());
    else
        g.fillAll (juce::Colour (0xff050a10));

    const float sx = getWidth() / 1280.0f;
    const float sy = getHeight() / 853.0f;

    drawLedMeter (g, { 26.0f * sx, 412.0f * sy, 10.0f * sx, 235.0f * sy }, processor.inputLevelL.load());
    drawLedMeter (g, { 41.0f * sx, 412.0f * sy, 10.0f * sx, 235.0f * sy }, processor.inputLevelR.load());

    drawLedMeter (g, { 1228.0f * sx, 412.0f * sy, 10.0f * sx, 235.0f * sy }, processor.outputLevelL.load());
    drawLedMeter (g, { 1243.0f * sx, 412.0f * sy, 10.0f * sx, 235.0f * sy }, processor.outputLevelR.load());
}

void ThorAudioProcessorEditor::resized()
{
    const float sx = getWidth() / 1280.0f;
    const float sy = getHeight() / 853.0f;
    auto S = [sx, sy] (float x, float y, float w, float h)
    {
        return juce::Rectangle<int> (juce::roundToInt (x * sx), juce::roundToInt (y * sy),
                                     juce::roundToInt (w * sx), juce::roundToInt (h * sy));
    };

    if (resizerCorner != nullptr)
        resizerCorner->setBounds (getWidth() - 28, getHeight() - 28, 28, 28);

    // Top Preset Bar (Aligned inside top-right dark slot)
    presetBox.setBounds     (S (835, 164, 212, 26));
    prevPresetBtn.setBounds (S (1052, 164, 22, 26));
    nextPresetBtn.setBounds (S (1076, 164, 22, 26));
    savePresetBtn.setBounds (S (1106, 164, 30, 26));
    loadPresetBtn.setBounds (S (1142, 164, 30, 26));

    // Left INPUT & Noise Gate
    input.setBounds      (S (18, 262, 82, 82));
    gateLabel.setBounds  (S (14, 654, 90, 14));
    gateOn.setBounds     (S (14, 670, 24, 24));
    gateThresh.setBounds (S (38, 670, 62, 62));

    // Right OUTPUT & Brickwall Limiter
    output.setBounds   (S (1180, 262, 82, 82));
    limLabel.setBounds (S (1176, 654, 90, 14));
    limOn.setBounds    (S (1176, 670, 24, 24));
    limCeil.setBounds  (S (1200, 670, 62, 62));

    // 01 BOOST PEDALS (1:1 aligned onto pedal knobs)
    b1d.setBounds (S (175, 272, 38, 38));
    b1t.setBounds (S (221, 272, 38, 38));
    b1l.setBounds (S (267, 272, 38, 38));
    b1on.setBounds (S (176, 360, 130, 88));

    b2d.setBounds (S (341, 272, 38, 38));
    b2t.setBounds (S (387, 272, 38, 38));
    b2l.setBounds (S (433, 272, 38, 38));
    b2on.setBounds (S (341, 360, 130, 88));

    b3d.setBounds (S (507, 272, 38, 38));
    b3t.setBounds (S (553, 272, 38, 38));
    b3l.setBounds (S (599, 272, 38, 38));
    b3on.setBounds (S (507, 360, 130, 88));

    // 02 COMPRESSOR (1:1 aligned onto 6 compressor knobs)
    ct.setBounds   (S (722, 242, 58, 58));
    cr.setBounds   (S (843, 242, 58, 58));
    ca.setBounds   (S (964, 242, 58, 58));
    crel.setBounds (S (722, 356, 58, 58));
    cmix.setBounds (S (843, 356, 58, 58));
    co.setBounds   (S (964, 356, 58, 58));
    compon.setBounds (S (822, 444, 102, 26));

    // Left Grille: 2x3 Matrix (5-Knob Parametric Pre-EQ + Pre-Mix) + Resonance
    preHpfLbl.setBounds  (S (126, 526, 52, 12));
    preHpf.setBounds     (S (126, 538, 52, 50));
    preFreqLbl.setBounds (S (182, 526, 52, 12));
    preFreq.setBounds    (S (182, 538, 52, 50));
    preGainLbl.setBounds (S (238, 526, 52, 12));
    preBandGain.setBounds(S (238, 538, 52, 50));

    preQLbl.setBounds    (S (126, 592, 52, 12));
    preQ.setBounds       (S (126, 604, 52, 50));
    preVolLbl.setBounds  (S (182, 592, 52, 12));
    preVol.setBounds     (S (182, 604, 52, 50));
    preMixLbl.setBounds  (S (238, 592, 52, 12));
    preMix.setBounds     (S (238, 604, 52, 50));

    resLabel.setBounds   (S (276, 658, 58, 12));
    resonance.setBounds  (S (279, 670, 52, 50));

    // 03 888 AMPLIFIER 6 Main Knobs (1:1 exact concentric match with background artwork)
    gain.setBounds     (S (345, 586, 72, 72));
    low.setBounds      (S (437, 586, 72, 72));
    mid.setBounds      (S (530, 586, 72, 72));
    high.setBounds     (S (622, 586, 72, 72));
    presence.setBounds (S (715, 586, 72, 72));
    master.setBounds   (S (807, 586, 72, 72));

    // 04 CABINET SIMULATION
    cabon.setBounds        (S (965, 545, 175, 80));
    prevCabBtn.setBounds   (S (944, 575, 22, 28));
    nextCabBtn.setBounds   (S (1142, 575, 22, 28));
    cabNameLabel.setBounds (S (948, 644, 176, 26));
    loadIrBtn.setBounds    (S (1126, 644, 34, 26));
    micPos.setBounds       (S (946, 696, 174, 20));

    // Bottom Global BYPASS
    bypass.setBounds (S (974, 780, 114, 36));
}
