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

    // Top Tuner Controls
    tunerToggleBtn.setClickingTogglesState (true);
    tunerToggleBtn.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff09131d));
    tunerToggleBtn.setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff154863));
    tunerToggleBtn.setColour (juce::TextButton::textColourOffId, juce::Colour (0xff43d7ff));
    tunerToggleBtn.onClick = [this]
    {
        if (auto* param = processor.parameters.getParameter ("tuneron"))
            param->setValueNotifyingHost (tunerToggleBtn.getToggleState() ? 1.0f : 0.0f);
    };
    addAndMakeVisible (tunerToggleBtn);

    tunerMuteBtn.setClickingTogglesState (true);
    tunerMuteBtn.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff09131d));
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
    tunerNoteLabel.setColour (juce::Label::backgroundColourId, juce::Colour (0xff060e16));
    addAndMakeVisible (tunerNoteLabel);

    tunerCentsLabel.setJustificationType (juce::Justification::centred);
    tunerCentsLabel.setFont (juce::Font (10.5f, juce::Font::bold));
    tunerCentsLabel.setColour (juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible (tunerCentsLabel);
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
    // Input, Output, Noise Gate & Output Limiter (12 o'clock double-click reset enabled)
    setupKnob (input, " dB", true, 0.0);         attachSlider (input, "input");
    setupKnob (output, " dB", true, 0.0);        attachSlider (output, "output");
    setupKnob (gateThresh, " dB", true, -55.0);  attachSlider (gateThresh, "gatethresh");
    setupKnob (limCeil, " dB", true, -3.0);      attachSlider (limCeil, "limceil");

    auto makeMiniLabel = [this] (juce::Label& l, const juce::String& txt)
    {
        l.setText (txt, juce::dontSendNotification);
        l.setJustificationType (juce::Justification::centred);
        l.setColour (juce::Label::textColourId, juce::Colour (0xff43d7ff));
        l.setFont (juce::Font (9.5f, juce::Font::bold));
        addAndMakeVisible (l);
    };
    makeMiniLabel (gateLabel, "NOISE GATE");
    makeMiniLabel (limLabel, "OUT LIMITER");
    makeMiniLabel (resLabel, "RES");
    makeMiniLabel (preHpfLbl, "HPF");
    makeMiniLabel (preFreqLbl, "FREQ");
    makeMiniLabel (preGainLbl, "GAIN");
    makeMiniLabel (preQLbl, "Q");
    makeMiniLabel (preVolLbl, "VOL");
    makeMiniLabel (preMixLbl, "MIX");
    makeMiniLabel (postHpfLbl, "HPF");
    makeMiniLabel (postLpfLbl, "LPF");

    // 01 Boost Pedals Knobs (12 o'clock = 5.0)
    setupKnob (b1d, "", false, 5.0); attachSlider (b1d, "boost1drive");
    setupKnob (b1t, "", false, 5.0); attachSlider (b1t, "boost1tone");
    setupKnob (b1l, "", false, 5.0); attachSlider (b1l, "boost1level");
    setupKnob (b2d, "", false, 5.0); attachSlider (b2d, "boost2drive");
    setupKnob (b2t, "", false, 5.0); attachSlider (b2t, "boost2tone");
    setupKnob (b2l, "", false, 5.0); attachSlider (b2l, "boost2level");
    setupKnob (b3d, "", false, 5.0); attachSlider (b3d, "boost3drive");
    setupKnob (b3t, "", false, 5.0); attachSlider (b3t, "boost3tone");
    setupKnob (b3l, "", false, 5.0); attachSlider (b3l, "boost3level");

    // 5-Knob Parametric Pre-EQ + Pre-Mix + Resonance (All 12 o'clock default)
    setupKnob (preHpf, "", true, 200.0);     attachSlider (preHpf, "prehpf");
    setupKnob (preFreq, "", true, 850.0);    attachSlider (preFreq, "prefreq");
    setupKnob (preBandGain, "", true, 0.0);  attachSlider (preBandGain, "prebandgain");
    setupKnob (preQ, "", true, 1.5);         attachSlider (preQ, "preq");
    setupKnob (preVol, "", true, 0.0);       attachSlider (preVol, "prevol");
    setupKnob (preMix, "%", true, 50.0);     attachSlider (preMix, "premix");
    setupKnob (resonance, "", true, 5.0);    attachSlider (resonance, "resonance");

    // 02 Compressor Knobs (All 12 o'clock default)
    setupKnob (ct, " dB", true, -30.0);  attachSlider (ct, "compthreshold");
    setupKnob (cr, ":1", true, 6.5);     attachSlider (cr, "compratio");
    setupKnob (ca, " ms", true, 50.5);   attachSlider (ca, "compattack");
    setupKnob (crel, " ms", true, 255.0);attachSlider (crel, "comprelease");
    setupKnob (cmix, " %", true, 50.0);  attachSlider (cmix, "compmix");
    setupKnob (co, " dB", true, 0.0);    attachSlider (co, "compout");

    // 03 888 Amplifier 6 Main Knobs (All 12 o'clock = 5.0)
    setupKnob (gain, "", true, 5.0);     attachSlider (gain, "gain");
    setupKnob (low, "", true, 5.0);      attachSlider (low, "low");
    setupKnob (mid, "", true, 5.0);      attachSlider (mid, "mid");
    setupKnob (high, "", true, 5.0);     attachSlider (high, "high");
    setupKnob (presence, "", true, 5.0); attachSlider (presence, "presence");
    setupKnob (master, "", true, 5.0);   attachSlider (master, "master");
    // 04 Cabinet Mic Position & Post-EQ (HPF / LPF)
    micPos.setSliderStyle (juce::Slider::LinearHorizontal);
    micPos.setTextBoxStyle (juce::Slider::TextBoxRight, false, 46, 18);
    micPos.setNumDecimalPlacesToDisplay (0);
    micPos.setDoubleClickReturnValue (true, 50.0);
    micPos.textFromValueFunction = [] (double v) { return juce::String (juce::roundToInt (v)) + " %"; };
    micPos.setColour (juce::Slider::textBoxTextColourId, juce::Colours::white);
    micPos.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colour (0xff060e16));
    micPos.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    addAndMakeVisible (micPos);
    attachSlider (micPos, "micpos");

    setupKnob (postHpf, "", true, 80.0);    attachSlider (postHpf, "posthpf");
    setupKnob (postLpf, "", true, 9000.0);  attachSlider (postLpf, "postlpf");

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
void ThorAudioProcessorEditor::setupKnob (juce::Slider& s, const juce::String& suffix, bool showTextBox, double defaultVal)
{
    s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    s.setNumDecimalPlacesToDisplay (1);
    s.setDoubleClickReturnValue (true, defaultVal);
    s.textFromValueFunction = [suffix] (double v) { return juce::String (v, 1) + suffix; };

    if (showTextBox)
    {
        s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 52, 15);
        s.setColour (juce::Slider::textBoxTextColourId, juce::Colours::white);
        s.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colour (0xff060e16));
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

    // Update Tuner Pitch & Note Display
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
