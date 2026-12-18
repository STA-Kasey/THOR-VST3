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

    tunerToggleBtn.setButtonText ("ON");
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
    tunerNoteLabel.setFont (juce::Font (14.0f, juce::Font::bold));
    tunerNoteLabel.setColour (juce::Label::textColourId, juce::Colour (0xff43d7ff));
    addAndMakeVisible (tunerNoteLabel);

    tunerCentsLabel.setJustificationType (juce::Justification::centred);
    tunerCentsLabel.setFont (juce::Font (9.5f, juce::Font::bold));
    tunerCentsLabel.setColour (juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible (tunerCentsLabel);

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

    prevPresetBtn.setButtonText (juce::CharPointer_UTF8 ("\xe2\x97\x80"));
    nextPresetBtn.setButtonText (juce::CharPointer_UTF8 ("\xe2\x96\xb6"));
    savePresetBtn.setName ("SAVE_ICON");
    loadPresetBtn.setName ("LOAD_ICON");
    for (auto* btn : { &prevPresetBtn, &nextPresetBtn, &savePresetBtn, &loadPresetBtn })
    {
        btn->setColour (juce::TextButton::buttonColourId, juce::Colour (0xff0a1622));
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
        using FC = juce::FileChooser;
        fileChooser = std::make_unique<FC> ("Save THOR Preset (.xml)", juce::File{}, "*.xml");
        fileChooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
            [this] (const FC& fc)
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
        using FC = juce::FileChooser;
        fileChooser = std::make_unique<FC> ("Load THOR Preset (.xml)", juce::File{}, "*.xml");
        fileChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
            [this] (const FC& fc)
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

    setupKnob (input, " dB", 0.0, -24.0, 24.0);         attachSlider (input, "input");
    setupKnob (output, " dB", 0.0, -24.0, 24.0);        attachSlider (output, "output");
    setupKnob (gateThresh, " dB", -55.0, -90.0, -20.0); attachSlider (gateThresh, "gatethresh");
    setupKnob (limCeil, " dB", -3.0, -6.0, 0.0);        attachSlider (limCeil, "limceil");

    setupKnob (ct, " dB", -30.0, -60.0, 0.0);   attachSlider (ct, "compthreshold");
    setupKnob (cr, ":1", 6.5, 1.0, 12.0);       attachSlider (cr, "compratio");
    setupKnob (ca, " ms", 50.5, 1.0, 100.0);    attachSlider (ca, "compattack");
    setupKnob (crel, " ms", 255.0, 10.0, 500.0);attachSlider (crel, "comprelease");
    setupKnob (cmix, " %", 50.0, 0.0, 100.0);   attachSlider (cmix, "compmix");
    setupKnob (co, " dB", 0.0, -12.0, 12.0);    attachSlider (co, "compout");

    setupKnob (b1d, "", 5.0, 0.0, 10.0); attachSlider (b1d, "boost1drive");
    setupKnob (b1t, "", 5.0, 0.0, 10.0); attachSlider (b1t, "boost1tone");
    setupKnob (b1l, "", 5.0, 0.0, 10.0); attachSlider (b1l, "boost1level");
    setupKnob (b2d, "", 5.0, 0.0, 10.0); attachSlider (b2d, "boost2drive");
    setupKnob (b2t, "", 5.0, 0.0, 10.0); attachSlider (b2t, "boost2tone");
    setupKnob (b2l, "", 5.0, 0.0, 10.0); attachSlider (b2l, "boost2level");
    setupKnob (b3d, "", 5.0, 0.0, 10.0); attachSlider (b3d, "boost3drive");
    setupKnob (b3t, "", 5.0, 0.0, 10.0); attachSlider (b3t, "boost3tone");
    setupKnob (b3l, "", 5.0, 0.0, 10.0); attachSlider (b3l, "boost3level");

    setupKnob (gain, "", 5.0, 0.0, 10.0);      attachSlider (gain, "gain");
    setupKnob (low, "", 5.0, 0.0, 10.0);       attachSlider (low, "low");
    setupKnob (mid, "", 5.0, 0.0, 10.0);       attachSlider (mid, "mid");
    setupKnob (high, "", 5.0, 0.0, 10.0);      attachSlider (high, "high");
    setupKnob (presence, "", 5.0, 0.0, 10.0);  attachSlider (presence, "presence");
    setupKnob (resonance, "", 5.0, 0.0, 10.0); attachSlider (resonance, "resonance");
    setupKnob (master, "", 5.0, 0.0, 10.0);    attachSlider (master, "master");

    setupKnob (preHpf, " Hz", 200.0, 20.0, 2000.0);     attachSlider (preHpf, "prehpf");
    setupKnob (preLpf, " Hz", 6500.0, 2000.0, 20000.0);  attachSlider (preLpf, "prelpf");
    setupKnob (preBandGain, " dB", 0.0, -24.0, 24.0);   attachSlider (preBandGain, "prebandgain");
    setupKnob (preFreq, " Hz", 850.0, 100.0, 5000.0);   attachSlider (preFreq, "prefreq");
    setupKnob (preQ, "", 1.5, 0.3, 10.0);               attachSlider (preQ, "preq");
    setupKnob (preMix, " %", 100.0, 0.0, 100.0);         attachSlider (preMix, "premix");
    setupKnob (preVol, " dB", 0.0, -48.0, 48.0);         attachSlider (preVol, "prevol");

    setupKnob (postHpf, " Hz", 75.0, 20.0, 300.0);      attachSlider (postHpf, "posthpf");
    setupKnob (postLpf, " Hz", 9500.0, 3000.0, 20000.0);attachSlider (postLpf, "postlpf");
    setupKnob (postPeak, " dB", 0.0, -18.0, 18.0);      attachSlider (postPeak, "postpeak");
    setupKnob (postFreq, " Hz", 800.0, 80.0, 8000.0);   attachSlider (postFreq, "postfreq");
    setupKnob (postQ, "", 1.5, 0.3, 10.0);              attachSlider (postQ, "postq");

    compon.setName ("COMP_BTN");
    bypass.setName ("BYPASS_BTN");

    for (auto* t : { &gateOn, &limOn, &b1on, &b2on, &b3on, &b1ring, &b2ring, &b3ring, &compon, &cabon, &bypass })
        addAndMakeVisible (t);
    attachButton (gateOn, "gateon");
    attachButton (limOn, "limon");
    attachButton (b1on, "boost1on");
    attachButton (b2on, "boost2on");
    attachButton (b3on, "boost3on");
    attachButton (b1ring, "boost1on");
    attachButton (b2ring, "boost2on");
    attachButton (b3ring, "boost3on");
    attachButton (compon, "compon");
    attachButton (cabon, "cab");
    attachButton (bypass, "bypass");

    prevCabBtn.setButtonText (juce::CharPointer_UTF8 ("\xe2\x97\x80"));
    nextCabBtn.setButtonText (juce::CharPointer_UTF8 ("\xe2\x96\xb6"));
    for (auto* btn : { &prevCabBtn, &nextCabBtn, &loadIrBtn })
    {
        btn->setColour (juce::TextButton::buttonColourId, juce::Colour (0xff0b1824));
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
        using FC = juce::FileChooser;
        fileChooser = std::make_unique<FC> ("Select Impulse Response (.wav)", juce::File{}, "*.wav");
        fileChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
            [this] (const FC& fc)
            {
                auto file = fc.getResult();
                if (file.existsAsFile()) processor.loadCustomIR (file);
            });
    };

    cabNameLabel.setJustificationType (juce::Justification::centredLeft);
    cabNameLabel.setColour (juce::Label::textColourId, juce::Colours::white);
    cabNameLabel.setColour (juce::Label::backgroundColourId, juce::Colour (0xff071018));
    cabNameLabel.setFont (juce::Font (12.0f, juce::Font::bold));
    addAndMakeVisible (cabNameLabel);

    startTimerHz (30);
}

ThorAudioProcessorEditor::~ThorAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void ThorAudioProcessorEditor::setupKnob (juce::Slider& s, const juce::String& suffix, double defaultVal, double, double)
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
    cabNameLabel.setText (processor.getCurrentCabName(), juce::dontSendNotification);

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

    // 1. Stereo LED Meters: Left channel on the left, Right channel on the right inside blank slots
    drawLedMeter (g, { 28.0f * sx, 378.0f * sy, 16.0f * sx, 230.0f * sy }, processor.inputLevelL.load());
    drawLedMeter (g, { 48.0f * sx, 378.0f * sy, 16.0f * sx, 230.0f * sy }, processor.inputLevelR.load());

    drawLedMeter (g, { 1216.0f * sx, 378.0f * sy, 16.0f * sx, 230.0f * sy }, processor.outputLevelL.load());
    drawLedMeter (g, { 1236.0f * sx, 378.0f * sy, 16.0f * sx, 230.0f * sy }, processor.outputLevelR.load());

    // Center GR (Gain Reduction) Meter Bar
    float grDb = processor.compGrDb.load();
    float grNorm = juce::jlimit (0.0f, 1.0f, grDb / 15.0f);
    juce::Rectangle<float> grBox (552.0f * sx, 294.0f * sy, 18.0f * sx, 224.0f * sy);
    g.setColour (juce::Colour (0xff071018));
    g.fillRoundedRectangle (grBox, 2.0f);
    if (grNorm > 0.005f)
    {
        g.setColour (grDb > 9.0f ? juce::Colours::red : juce::Colour (0xff43d7ff));
        g.fillRoundedRectangle (grBox.getX(), grBox.getY(), grBox.getWidth(), grBox.getHeight() * grNorm, 2.0f);
    }

    // 4. Tuner Cents Deviation Bar (Converged inside screen rectangle)
    if (tunerToggleBtn.getToggleState())
    {
        juce::Rectangle<float> bar (1024.0f * sx, 134.0f * sy, 142.0f * sx, 8.0f * sy);
        g.setColour (juce::Colour (0xff060e16));
        g.fillRoundedRectangle (bar, 2.5f);
        g.setColour (juce::Colour (0xff2a4459));
        g.drawVerticalLine (juce::roundToInt (bar.getCentreX()), bar.getY(), bar.getBottom());

        if (hasValidPitch)
        {
            float normCents = juce::jlimit (-1.0f, 1.0f, currentCentsOffset / 50.0f);
            float dotX = bar.getCentreX() + normCents * (bar.getWidth() * 0.45f);
            bool inTune = std::abs (currentCentsOffset) < 3.5f;
            g.setColour (inTune ? juce::Colour (0xff2eff8e) : juce::Colour (0xffffaa2b));
            g.fillEllipse (dotX - 4.0f * sx, bar.getCentreY() - 4.0f * sy, 8.0f * sx, 8.0f * sy);
        }
    }
}

void ThorAudioProcessorEditor::paintOverChildren (juce::Graphics& g)
{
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

    // 4. Tuner converged inside screen rectangle + Save/Load icons shifted right
    tunerToggleBtn.setBounds  (S (1022, 108, 42, 22));
    tunerMuteBtn.setBounds    (S (1067, 108, 48, 22));
    tunerNoteLabel.setBounds  (S (1118, 108, 50, 22));
    tunerCentsLabel.setBounds (S (1024, 141, 142, 12));

    presetBox.setBounds     (S (892, 212, 194, 28));
    prevPresetBtn.setBounds (S (1090, 212, 24, 28));
    nextPresetBtn.setBounds (S (1116, 212, 24, 28));
    savePresetBtn.setBounds (S (1166, 210, 42, 32));
    loadPresetBtn.setBounds (S (1216, 210, 42, 32));

    // 2 & 7. Left INPUT & Compact NOISE GATE aligned to exact background centers
    input.setBounds      (S (13, 266, 68, 68));
    gateOn.setBounds     (S (65, 667, 16, 16));
    gateThresh.setBounds (S (30, 718, 34, 34));

    // 2 & 7. Right OUTPUT & Compact LIMITER aligned to exact background centers
    output.setBounds   (S (1200, 266, 68, 68));
    limOn.setBounds    (S (1246, 667, 16, 16));
    limCeil.setBounds  (S (1217, 718, 34, 34));

    // 6 & 7. 01 COMPRESSOR (Button centered in bottom slot + 6 knobs aligned 1:1 to exact centers)
    compon.setBounds (S (292, 518, 86, 24));
    ct.setBounds     (S (196, 296, 60, 60));
    cr.setBounds     (S (305, 296, 60, 60));
    ca.setBounds     (S (414, 296, 60, 60));
    crel.setBounds   (S (196, 423, 60, 60));
    cmix.setBounds   (S (305, 423, 60, 60));
    co.setBounds     (S (414, 423, 60, 60));

    // 7. 02 PEDALS (9 knobs aligned at Y:324 + Hole LED + Large silver metal ring LED)
    b1d.setBounds    (S (629, 324, 36, 36));
    b1t.setBounds    (S (675, 324, 36, 36));
    b1l.setBounds    (S (720, 324, 36, 36));
    b1on.setBounds   (S (657, 512, 22, 22));
    b1ring.setBounds (S (678, 456, 36, 36));

    b2d.setBounds    (S (788, 324, 36, 36));
    b2t.setBounds    (S (833, 324, 36, 36));
    b2l.setBounds    (S (879, 324, 36, 36));
    b2on.setBounds   (S (815, 512, 22, 22));
    b2ring.setBounds (S (836, 456, 36, 36));

    b3d.setBounds    (S (946, 324, 36, 36));
    b3t.setBounds    (S (991, 324, 36, 36));
    b3l.setBounds    (S (1037, 324, 36, 36));
    b3on.setBounds   (S (974, 512, 22, 22));
    b3ring.setBounds (S (994, 456, 36, 36));

    // 7. 03 888 AMPLIFIER 7 Main Knobs + 7 PRE EQ Knobs (1:1 Measured Centers)
    gain.setBounds      (S (372, 604, 56, 56));
    low.setBounds       (S (445, 604, 56, 56));
    mid.setBounds       (S (520, 604, 56, 56));
    high.setBounds      (S (593, 604, 56, 56));
    presence.setBounds  (S (668, 604, 56, 56));
    resonance.setBounds (S (742, 604, 56, 56));
    master.setBounds    (S (817, 604, 56, 56));

    preHpf.setBounds      (S (451, 718, 36, 36));
    preLpf.setBounds      (S (514, 718, 36, 36));
    preBandGain.setBounds (S (578, 718, 36, 36));
    preFreq.setBounds     (S (641, 718, 36, 36));
    preQ.setBounds        (S (706, 718, 36, 36));
    preMix.setBounds      (S (770, 718, 36, 36));
    preVol.setBounds      (S (833, 718, 36, 36));

    // 5 & 7. 04 CABINET / IR (Enlarged centered Cab LED + 5 Post-EQ Knobs)
    cabon.setBounds        (S (1026, 580, 44, 44));
    cabNameLabel.setBounds (S (956, 668, 134, 22));
    prevCabBtn.setBounds   (S (1092, 666, 22, 26));
    nextCabBtn.setBounds   (S (1116, 666, 22, 26));
    loadIrBtn.setBounds    (S (1140, 666, 26, 26));

    postHpf.setBounds      (S (937, 718, 36, 36));
    postLpf.setBounds      (S (990, 718, 36, 36));

    postPeak.setBounds     (S (1044, 718, 36, 36));
    postFreq.setBounds     (S (1097, 718, 36, 36));
    postQ.setBounds        (S (1150, 718, 36, 36));

    // 3. Bottom Global BYPASS (Covers original BYPASS button slot completely)
    bypass.setBounds (S (1146, 798, 108, 30));
}
