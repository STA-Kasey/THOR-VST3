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
    presetBox.setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff09131d).withAlpha (0.95f));
    presetBox.setColour (juce::ComboBox::textColourId, juce::Colours::white);
    presetBox.setColour (juce::ComboBox::outlineColourId, juce::Colours::transparentBlack);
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
        int next = (cur <= 1) ? 6 : cur - 1;
        presetBox.setSelectedId (next, juce::sendNotification);
    };
    nextPresetBtn.onClick = [this]
    {
        int cur = presetBox.getSelectedId();
        int next = (cur >= 6) ? 1 : cur + 1;
        presetBox.setSelectedId (next, juce::sendNotification);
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
    setupKnob (input, " dB", true);       attachSlider (input, "input");
    setupKnob (output, " dB", true);      attachSlider (output, "output");
    setupKnob (gateThresh, " dB", true);  attachSlider (gateThresh, "gatethresh");
    setupKnob (limCeil, " dB", true);     attachSlider (limCeil, "limceil");

    auto makeMiniLabel = [this] (juce::Label& l, const juce::String& txt)
    {
        l.setText (txt, juce::dontSendNotification);
        l.setJustificationType (juce::Justification::centred);
        l.setColour (juce::Label::textColourId, juce::Colour (0xff43d7ff));
        l.setFont (juce::Font (10.5f, juce::Font::bold));
        addAndMakeVisible (l);
    };
    makeMiniLabel (gateLabel, "NOISE GATE");
    makeMiniLabel (limLabel, "OUT LIMITER");
    makeMiniLabel (preEqLabel, "PRE-EQ : TIGHT / MID / VOL");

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
    // Pre-Amp EQ Knobs
    setupKnob (preTight, " Hz", true); attachSlider (preTight, "pretight");
    setupKnob (preMid, " dB", true);   attachSlider (preMid, "premid");
    setupKnob (preGain, " dB", true);  attachSlider (preGain, "pregain");

    // 02 Compressor Knobs
    setupKnob (ct, " dB", true);   attachSlider (ct, "compthreshold");
    setupKnob (cr, ":1", true);    attachSlider (cr, "compratio");
    setupKnob (ca, " ms", true);   attachSlider (ca, "compattack");
    setupKnob (crel, " ms", true); attachSlider (crel, "comprelease");
    setupKnob (cmix, " %", true);  attachSlider (cmix, "compmix");
    setupKnob (co, " dB", true);   attachSlider (co, "compout");

    // 03 888 Amplifier Knobs (Includes Resonance)
    setupKnob (gain, "", true);      attachSlider (gain, "gain");
    setupKnob (low, "", true);       attachSlider (low, "low");
    setupKnob (mid, "", true);       attachSlider (mid, "mid");
    setupKnob (high, "", true);      attachSlider (high, "high");
    setupKnob (presence, "", true);  attachSlider (presence, "presence");
    setupKnob (master, "", true);    attachSlider (master, "master");
    setupKnob (resonance, "", true); attachSlider (resonance, "resonance");

    // 04 Cabinet Mic Position Slider
    micPos.setSliderStyle (juce::Slider::LinearHorizontal);
    micPos.setTextBoxStyle (juce::Slider::TextBoxRight, false, 44, 18);
    micPos.setTextValueSuffix (" %");
    micPos.setNumDecimalPlacesToDisplay (0);
    micPos.setColour (juce::Slider::textBoxTextColourId, juce::Colours::white);
    micPos.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    micPos.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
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
        btn->setColour (juce::TextButton::buttonColourId, juce::Colours::black.withAlpha (0.45f));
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
    cabNameLabel.setColour (juce::Label::backgroundColourId, juce::Colour (0xff0a131c).withAlpha (0.94f));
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
    s.setTextValueSuffix (suffix);
    s.setNumDecimalPlacesToDisplay (1);
    if (showTextBox)
    {
        s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 56, 16);
        s.setColour (juce::Slider::textBoxTextColourId, juce::Colours::white);
        s.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colour (0xff08111a).withAlpha (0.90f));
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
    int numLeds = 26;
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

    // Input & Output LED Meters
    drawLedMeter (g, { 26.0f * sx, 412.0f * sy, 10.0f * sx, 240.0f * sy }, processor.inputLevelL.load());
    drawLedMeter (g, { 41.0f * sx, 412.0f * sy, 10.0f * sx, 240.0f * sy }, processor.inputLevelR.load());

    drawLedMeter (g, { 1228.0f * sx, 412.0f * sy, 10.0f * sx, 240.0f * sy }, processor.outputLevelL.load());
    drawLedMeter (g, { 1243.0f * sx, 412.0f * sy, 10.0f * sx, 240.0f * sy }, processor.outputLevelR.load());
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

    // Right-Bottom Corner Drag Resizer (Aligns with bottom-right expand icon)
    if (resizerCorner != nullptr)
        resizerCorner->setBounds (getWidth() - 28, getHeight() - 28, 28, 28);

    // Top Preset Bar
    presetBox.setBounds     (S (835, 198, 212, 28));
    prevPresetBtn.setBounds (S (1052, 198, 22, 28));
    nextPresetBtn.setBounds (S (1076, 198, 22, 28));
    savePresetBtn.setBounds (S (1106, 198, 30, 28));
    loadPresetBtn.setBounds (S (1142, 198, 30, 28));

    // Left INPUT & Noise Gate
    input.setBounds      (S (16, 265, 86, 114));
    gateLabel.setBounds  (S (14, 658, 90, 14));
    gateOn.setBounds     (S (14, 672, 24, 24));
    gateThresh.setBounds (S (38, 672, 64, 64));

    // Right OUTPUT & Brickwall Limiter
    output.setBounds   (S (1178, 265, 86, 114));
    limLabel.setBounds (S (1176, 658, 90, 14));
    limOn.setBounds    (S (1176, 672, 24, 24));
    limCeil.setBounds  (S (1200, 672, 64, 64));

    // 01 BOOST PEDALS
    b1d.setBounds (S (175, 252, 42, 42));
    b1t.setBounds (S (220, 252, 42, 42));
    b1l.setBounds (S (265, 252, 42, 42));
    b1on.setBounds (S (176, 360, 130, 88));

    b2d.setBounds (S (340, 252, 42, 42));
    b2t.setBounds (S (385, 252, 42, 42));
    b2l.setBounds (S (430, 252, 42, 42));
    b2on.setBounds (S (341, 360, 130, 88));

    b3d.setBounds (S (506, 252, 42, 42));
    b3t.setBounds (S (551, 252, 42, 42));
    b3l.setBounds (S (596, 252, 42, 42));
    b3on.setBounds (S (507, 360, 130, 88));

    // 02 COMPRESSOR
    ct.setBounds   (S (712, 236, 74, 92));
    cr.setBounds   (S (834, 236, 74, 92));
    ca.setBounds   (S (956, 236, 74, 92));
    crel.setBounds (S (712, 344, 74, 92));
    cmix.setBounds (S (834, 344, 74, 92));
    co.setBounds   (S (956, 344, 74, 92));
    compon.setBounds (S (822, 444, 102, 26));

    // Pre-Amp EQ (3 Knobs: Tight Cut, Mid Push, Volume +/-24dB)
    preEqLabel.setBounds (S (130, 534, 192, 16));
    preTight.setBounds   (S (130, 552, 62, 68));
    preMid.setBounds     (S (195, 552, 62, 68));
    preGain.setBounds    (S (260, 552, 62, 68));

    // 03 888 AMPLIFIER Knobs (Gain, Low, Mid, High, Presence, Master, Resonance)
    gain.setBounds      (S (332, 566, 76, 112));
    low.setBounds       (S (412, 566, 76, 112));
    mid.setBounds       (S (492, 566, 76, 112));
    high.setBounds      (S (572, 566, 76, 112));
    presence.setBounds  (S (652, 566, 76, 112));
    master.setBounds    (S (732, 566, 76, 112));
    resonance.setBounds (S (812, 566, 76, 112));

    // 04 CABINET SIMULATION
    cabon.setBounds        (S (960, 540, 185, 85));
    prevCabBtn.setBounds   (S (944, 575, 24, 28));
    nextCabBtn.setBounds   (S (1138, 575, 24, 28));
    cabNameLabel.setBounds (S (948, 636, 178, 26));
    loadIrBtn.setBounds    (S (1128, 636, 34, 26));
    micPos.setBounds       (S (946, 688, 218, 24));

    // Bottom Global BYPASS
    bypass.setBounds (S (974, 780, 114, 36));
}
