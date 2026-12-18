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

    // Top Tuner Controls (Aligned inside top-right TUNER screen)
    tunerToggleBtn.setClickingTogglesState (true);
    tunerToggleBtn.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff071018));
    tunerToggleBtn.setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff144a66));
    tunerToggleBtn.setColour (juce::TextButton::textColourOffId, juce::Colour (0xff43d7ff));
    tunerToggleBtn.onClick = [this]
    {
        if (auto* param = processor.parameters.getParameter ("tuneron"))
            param->setValueNotifyingHost (tunerToggleBtn.getToggleState() ? 1.0f : 0.0f);
    };
    addAndMakeVisible (tunerToggleBtn);

    tunerMuteBtn.setClickingTogglesState (true);
    tunerMuteBtn.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff071018));
    tunerMuteBtn.setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff6b1c1c));
    tunerMuteBtn.setColour (juce::TextButton::textColourOffId, juce::Colours::lightgrey);
    tunerMuteBtn.onClick = [this]
    {
        if (auto* param = processor.parameters.getParameter ("tunermute"))
            param->setValueNotifyingHost (tunerMuteBtn.getToggleState() ? 1.0f : 0.0f);
    };
    addAndMakeVisible (tunerMuteBtn);

    tunerNoteLabel.setJustificationType (juce::Justification::centred);
    tunerNoteLabel.setFont (juce::Font (15.0f, juce::Font::bold));
    tunerNoteLabel.setColour (juce::Label::textColourId, juce::Colour (0xff43d7ff));
    addAndMakeVisible (tunerNoteLabel);

    tunerCentsLabel.setJustificationType (juce::Justification::centred);
    tunerCentsLabel.setFont (juce::Font (10.5f, juce::Font::bold));
    tunerCentsLabel.setColour (juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible (tunerCentsLabel);

    // Top Preset Bar (Aligned inside PRESET slot)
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
    // Left & Right Input / Output / Gate / Limiter (Option A: Hover/Drag floating tooltip)
    setupKnob (input, " dB", 0.0);         attachSlider (input, "input");
    setupKnob (output, " dB", 0.0);        attachSlider (output, "output");
    setupKnob (gateThresh, " dB", -55.0);  attachSlider (gateThresh, "gatethresh");
    setupKnob (limCeil, " dB", -3.0);      attachSlider (limCeil, "limceil");

    // 01 Compressor (Left Module: Threshold, Ratio, Attack, Release, Mix, Output)
    setupKnob (ct, " dB", -30.0);  attachSlider (ct, "compthreshold");
    setupKnob (cr, ":1", 6.5);     attachSlider (cr, "compratio");
    setupKnob (ca, " ms", 50.5);   attachSlider (ca, "compattack");
    setupKnob (crel, " ms", 255.0);attachSlider (crel, "comprelease");
    setupKnob (cmix, " %", 50.0);  attachSlider (cmix, "compmix");
    setupKnob (co, " dB", 0.0);    attachSlider (co, "compout");

    // 02 Boost Pedals (Right Module: Green Scream, Golden Drive, Iron Boost)
    setupKnob (b1d, "", 5.0); attachSlider (b1d, "boost1drive");
    setupKnob (b1t, "", 5.0); attachSlider (b1t, "boost1tone");
    setupKnob (b1l, "", 5.0); attachSlider (b1l, "boost1level");
    setupKnob (b2d, "", 5.0); attachSlider (b2d, "boost2drive");
    setupKnob (b2t, "", 5.0); attachSlider (b2t, "boost2tone");
    setupKnob (b2l, "", 5.0); attachSlider (b2l, "boost2level");
    setupKnob (b3d, "", 5.0); attachSlider (b3d, "boost3drive");
    setupKnob (b3t, "", 5.0); attachSlider (b3t, "boost3tone");
    setupKnob (b3l, "", 5.0); attachSlider (b3l, "boost3level");

    // 03 888 Amplifier 7 Main Knobs (GAIN, LOW, MID, HIGH, PRESENCE, RESONANCE, MASTER)
    setupKnob (gain, "", 5.0);      attachSlider (gain, "gain");
    setupKnob (low, "", 5.0);       attachSlider (low, "low");
    setupKnob (mid, "", 5.0);       attachSlider (mid, "mid");
    setupKnob (high, "", 5.0);      attachSlider (high, "high");
    setupKnob (presence, "", 5.0);  attachSlider (presence, "presence");
    setupKnob (resonance, "", 5.0); attachSlider (resonance, "resonance");
    setupKnob (master, "", 5.0);    attachSlider (master, "master");

    // 03 Pre-EQ 7 Knobs (HPF, LPF, PEAK, FREQ, Q, MIX, LEVEL)
    setupKnob (preHpf, " Hz", 200.0);     attachSlider (preHpf, "prehpf");
    setupKnob (preLpf, " Hz", 6500.0);    attachSlider (preLpf, "prelpf");
    setupKnob (preBandGain, " dB", 0.0);  attachSlider (preBandGain, "prebandgain");
    setupKnob (preFreq, " Hz", 850.0);    attachSlider (preFreq, "prefreq");
    setupKnob (preQ, "", 1.5);            attachSlider (preQ, "preq");
    setupKnob (preMix, " %", 100.0);      attachSlider (preMix, "premix");
    setupKnob (preVol, " dB", 0.0);       attachSlider (preVol, "prevol");

    // 04 Cabinet / IR + 5 Post-EQ Knobs (HPF, LPF, PEAK, FREQ, Q)
    setupKnob (postHpf, " Hz", 75.0);     attachSlider (postHpf, "posthpf");
    setupKnob (postLpf, " Hz", 9500.0);   attachSlider (postLpf, "postlpf");
    setupKnob (postPeak, " dB", 0.0);     attachSlider (postPeak, "postpeak");
    setupKnob (postFreq, " Hz", 800.0);   attachSlider (postFreq, "postfreq");
    setupKnob (postQ, "", 1.5);           attachSlider (postQ, "postq");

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

    // Cabinet IR Selector & Loader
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
    cabNameLabel.setFont (juce::Font (12.5f, juce::Font::bold));
    addAndMakeVisible (cabNameLabel);

    startTimerHz (30);
}

ThorAudioProcessorEditor::~ThorAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}
void ThorAudioProcessorEditor::setupKnob (juce::Slider& s, const juce::String& suffix, double defaultVal)
{
    s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    s.setDoubleClickReturnValue (true, defaultVal);
    allKnobs.push_back ({ &s, suffix });
    addAndMakeVisible (s);
}

void ThorAudioProcessorEditor::attachSlider (juce::Slider& s, const char* id)
{ sliderAttachments.push_back (std::make_unique<SliderAttachment> (processor.parameters, id, s)); }

void ThorAudioProcessorEditor::attachButton (juce::ToggleButton& b, const char* id)
{ buttonAttachments.push_back (std::make_unique<ButtonAttachment> (processor.parameters, id, b)); }

void ThorAudioProcessorEditor::timerCallback()
{
    cabNameLabel.setText (" IR :  " + processor.getCurrentCabName(), juce::dontSendNotification);

    float hz = processor.detectedPitchHz.load();
    if (tunerToggleBtn.getToggleState() && hz > 30.0f && hz < 700.0f)
    {
        hasValidPitch = true;
        double midiNote = 69.0 + 12.0 * std::log2 (hz / 440.0);
        int nearestMidi = juce::roundToInt (midiNote);
        currentCentsOffset = (float) ((midiNote - nearestMidi) * 100.0);

        const char* noteNames[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
        int noteIdx = ((nearestMidi % 12) + 12) % 12;
        int octave = (nearestMidi / 12) - 1;
        tunerNoteLabel.setText (juce::String (noteNames[noteIdx]) + juce::String (octave), juce::dontSendNotification);
        tunerCentsLabel.setText ((currentCentsOffset >= 0.0f ? "+" : "") + juce::String (currentCentsOffset, 1) + " ct", juce::dontSendNotification);
    }
    else
    {
        hasValidPitch = false;
        tunerNoteLabel.setText (tunerToggleBtn.getToggleState() ? "--" : "OFF", juce::dontSendNotification);
        tunerCentsLabel.setText ("", juce::dontSendNotification);
    }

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

    // Input & Output LED Meters
    drawLedMeter (g, { 42.0f * sx, 385.0f * sy, 14.0f * sx, 215.0f * sy }, processor.inputLevelL.load());
    drawLedMeter (g, { 1222.0f * sx, 385.0f * sy, 14.0f * sx, 215.0f * sy }, processor.outputLevelL.load());

    // Center GR (Gain Reduction) Meter Bar (Aligned inside GR slot at X: 562..582)
    float grDb = processor.compGrDb.load();
    float grNorm = juce::jlimit (0.0f, 1.0f, grDb / 15.0f);
    juce::Rectangle<float> grBox (562.0f * sx, 290.0f * sy, 16.0f * sx, 210.0f * sy);
    g.setColour (juce::Colour (0xff071018));
    g.fillRoundedRectangle (grBox, 2.0f);
    if (grNorm > 0.005f)
    {
        g.setColour (grDb > 9.0f ? juce::Colours::red : juce::Colour (0xff43d7ff));
        g.fillRoundedRectangle (grBox.getX(), grBox.getY(), grBox.getWidth(), grBox.getHeight() * grNorm, 2.0f);
    }

    // Noise Gate & Limiter Status LEDs
    g.setColour (processor.gateOpenState.load() ? juce::Colour (0xff2eff8e) : juce::Colour (0xffff3b3b));
    g.fillEllipse (74.0f * sx, 670.0f * sy, 8.0f * sx, 8.0f * sy);

    g.setColour (processor.limiterActiveState.load() ? juce::Colour (0xffff6b2b) : juce::Colour (0xff1c2d3d));
    g.fillEllipse (1252.0f * sx, 670.0f * sy, 8.0f * sx, 8.0f * sy);

    // Top Tuner Cents Deviation Bar
    if (tunerToggleBtn.getToggleState())
    {
        juce::Rectangle<float> bar (1016.0f * sx, 134.0f * sy, 236.0f * sx, 12.0f * sy);
        g.setColour (juce::Colour (0xff060e16));
        g.fillRoundedRectangle (bar, 3.0f);
        g.setColour (juce::Colour (0xff2a4459));
        g.drawVerticalLine (juce::roundToInt (bar.getCentreX()), bar.getY(), bar.getBottom());

        if (hasValidPitch)
        {
            float normCents = juce::jlimit (-1.0f, 1.0f, currentCentsOffset / 50.0f);
            float dotX = bar.getCentreX() + normCents * (bar.getWidth() * 0.45f);
            bool inTune = std::abs (currentCentsOffset) < 3.5f;
            g.setColour (inTune ? juce::Colour (0xff2eff8e) : juce::Colour (0xffffaa2b));
            g.fillEllipse (dotX - 5.0f * sx, bar.getCentreY() - 5.0f * sy, 10.0f * sx, 10.0f * sy);
        }
    }
}

void ThorAudioProcessorEditor::paintOverChildren (juce::Graphics& g)
{
    // Option A: Floating glowing value tooltip above hovered/dragged knob (1 decimal place)
    for (const auto& entry : allKnobs)
    {
        if (entry.slider->isMouseOverOrDragging())
        {
            double val = entry.slider->getValue();
            juce::String txt = juce::String (val, 1) + entry.suffix;
            auto b = entry.slider->getBounds().toFloat();
            juce::Rectangle<float> tip (b.getCentreX() - 34.0f, juce::jmax (4.0f, b.getY() - 22.0f), 68.0f, 19.0f);

            g.setColour (juce::Colour (0xff06121d).withAlpha (0.95f));
            g.fillRoundedRectangle (tip, 4.0f);
            g.setColour (juce::Colour (0xff43d7ff));
            g.drawRoundedRectangle (tip, 4.0f, 1.2f);

            g.setColour (juce::Colours::white);
            g.setFont (juce::Font (11.5f, juce::Font::bold));
            g.drawText (txt, tip, juce::Justification::centred, false);
            break;
        }
    }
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

    // Top-Right Tuner Screen & Preset Bar
    tunerToggleBtn.setBounds  (S (1016, 102, 46, 26));
    tunerMuteBtn.setBounds    (S (1065, 102, 42, 26));
    tunerNoteLabel.setBounds  (S (1110, 102, 54, 26));
    tunerCentsLabel.setBounds (S (1166, 102, 86, 26));

    presetBox.setBounds     (S (892, 214, 218, 28));
    prevPresetBtn.setBounds (S (1112, 214, 18, 28));
    nextPresetBtn.setBounds (S (1130, 214, 18, 28));
    savePresetBtn.setBounds (S (1148, 214, 28, 28));
    loadPresetBtn.setBounds (S (1178, 214, 28, 28));

    // Left INPUT & NOISE GATE
    input.setBounds      (S (16, 250, 74, 74));
    gateOn.setBounds     (S (14, 666, 22, 22));
    gateThresh.setBounds (S (24, 694, 58, 58));

    // Right OUTPUT & LIMITER
    output.setBounds   (S (1190, 250, 74, 74));
    limOn.setBounds    (S (1192, 666, 22, 22));
    limCeil.setBounds  (S (1198, 694, 58, 58));

    // 01 COMPRESSOR (Left Module - 6 Knobs 1:1 aligned)
    ct.setBounds     (S (194, 268, 60, 60));
    cr.setBounds     (S (314, 268, 60, 60));
    ca.setBounds     (S (434, 268, 60, 60));
    crel.setBounds   (S (194, 396, 60, 60));
    cmix.setBounds   (S (314, 396, 60, 60));
    co.setBounds     (S (434, 396, 60, 60));
    compon.setBounds (S (318, 216, 52, 22));

    // 02 PEDALS (Right Module: Green Scream, Golden Drive, Iron Boost + Single ON LED)
    b1d.setBounds  (S (666, 276, 36, 36));
    b1t.setBounds  (S (708, 276, 36, 36));
    b1l.setBounds  (S (750, 276, 36, 36));
    b1on.setBounds (S (676, 474, 96, 32));

    b2d.setBounds  (S (834, 276, 36, 36));
    b2t.setBounds  (S (876, 276, 36, 36));
    b2l.setBounds  (S (918, 276, 36, 36));
    b2on.setBounds (S (844, 474, 96, 32));

    b3d.setBounds  (S (1002, 276, 36, 36));
    b3t.setBounds  (S (1044, 276, 36, 36));
    b3l.setBounds  (S (1086, 276, 36, 36));
    b3on.setBounds (S (1012, 474, 96, 32));

    // 03 888 AMPLIFIER 7 Main Knobs (GAIN, LOW, MID, HIGH, PRESENCE, RESONANCE, MASTER)
    gain.setBounds      (S (346, 594, 62, 62));
    low.setBounds       (S (426, 594, 62, 62));
    mid.setBounds       (S (506, 594, 62, 62));
    high.setBounds      (S (586, 594, 62, 62));
    presence.setBounds  (S (666, 594, 62, 62));
    resonance.setBounds (S (746, 594, 62, 62));
    master.setBounds    (S (826, 594, 62, 62));

    // 03 PRE EQ 7 Knobs (HPF, LPF, PEAK, FREQ, Q, MIX, LEVEL)
    preHpf.setBounds      (S (424, 702, 42, 42));
    preLpf.setBounds      (S (494, 702, 42, 42));
    preBandGain.setBounds (S (564, 702, 42, 42));
    preFreq.setBounds     (S (634, 702, 42, 42));
    preQ.setBounds        (S (704, 702, 42, 42));
    preMix.setBounds      (S (774, 702, 42, 42));
    preVol.setBounds      (S (844, 702, 42, 42));

    // 04 CABINET / IR + 5 Post-EQ Knobs (HPF, LPF, PEAK, FREQ, Q)
    cabon.setBounds        (S (950, 560, 210, 82));
    prevCabBtn.setBounds   (S (944, 590, 20, 24));
    nextCabBtn.setBounds   (S (1146, 590, 20, 24));
    cabNameLabel.setBounds (S (948, 656, 178, 24));
    loadIrBtn.setBounds    (S (1128, 656, 34, 24));

    postHpf.setBounds      (S (948, 712, 38, 38));
    postLpf.setBounds      (S (992, 712, 38, 38));
    postPeak.setBounds     (S (1036, 712, 38, 38));
    postFreq.setBounds     (S (1080, 712, 38, 38));
    postQ.setBounds        (S (1124, 712, 38, 38));

    // Bottom Global BYPASS
    bypass.setBounds (S (1088, 796, 114, 34));
}
