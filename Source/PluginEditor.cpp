#include "PluginEditor.h"

void GritStripAudioProcessorEditor::KnobControl::init (juce::Component& parent,
                                                       juce::AudioProcessorValueTreeState& apvts,
                                                       const juce::String& paramID,
                                                       const juce::String& title,
                                                       juce::Colour accentColour,
                                                       const juce::String& suffix)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 60, 16);
    slider.setColour (juce::Slider::rotarySliderFillColourId, accentColour);
    if (suffix.isNotEmpty())
        slider.setTextValueSuffix (suffix);
    parent.addAndMakeVisible (slider);

    label.setText (title, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setFont (grit::GrungeLookAndFeel::makeStencilFont (10.5f, true));
    label.setColour (juce::Label::textColourId, grit::palette::inkMuted);
    parent.addAndMakeVisible (label);

    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, paramID, slider);
}

void GritStripAudioProcessorEditor::KnobControl::setBounds (juce::Rectangle<int> area)
{
    label.setBounds (area.removeFromTop (15));
    slider.setBounds (area);
}

GritStripAudioProcessorEditor::GritStripAudioProcessorEditor (GritStripAudioProcessor& p)
    : AudioProcessorEditor (&p),
      processor (p),
      spectrumDisplay (p.getSpectrumFifo())
{
    setLookAndFeel (&lookAndFeel);

    auto& apvts = processor.getAPVTS();

    // Header: Routing order
    routingBox.addItemList ({ "EQ > GRIT > COMP", "EQ > COMP > GRIT", "COMP > EQ > GRIT" }, 1);
    addAndMakeVisible (routingBox);
    routingAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (apvts, "routingOrder", routingBox);

    // Header: Presets
    presetBox.addItemList (GritStripAudioProcessor::getFactoryPresetNames(), 1);
    presetBox.setSelectedId (processor.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox.onChange = [this]
    {
        const int idx = presetBox.getSelectedItemIndex();
        if (idx >= 0)
            processor.loadFactoryPreset (idx);
    };
    addAndMakeVisible (presetBox);

    // Header: A/B comparison
    slotAButton.setClickingTogglesState (false);
    slotBButton.setClickingTogglesState (false);
    slotAButton.setToggleState (! processor.isSlotB(), juce::dontSendNotification);
    slotBButton.setToggleState (processor.isSlotB(), juce::dontSendNotification);

    slotAButton.onClick = [this]
    {
        processor.setSlotB (false);
        slotAButton.setToggleState (true, juce::dontSendNotification);
        slotBButton.setToggleState (false, juce::dontSendNotification);
    };
    slotBButton.onClick = [this]
    {
        processor.setSlotB (true);
        slotAButton.setToggleState (false, juce::dontSendNotification);
        slotBButton.setToggleState (true, juce::dontSendNotification);
    };
    copyABButton.onClick = [this] { processor.copyActiveToOtherSlot(); };

    addAndMakeVisible (slotAButton);
    addAndMakeVisible (slotBButton);
    addAndMakeVisible (copyABButton);

    // Meters
    addAndMakeVisible (inMeter);
    addAndMakeVisible (outMeter);
    addAndMakeVisible (spectrumDisplay);
    addAndMakeVisible (grMeter);

    // Bypass buttons
    addAndMakeVisible (eqBypassBtn);
    addAndMakeVisible (satBypassBtn);
    addAndMakeVisible (compBypassBtn);
    addAndMakeVisible (limBypassBtn);

    eqBypassAtt   = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (apvts, "eqBypass", eqBypassBtn);
    satBypassAtt  = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (apvts, "satBypass", satBypassBtn);
    compBypassAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (apvts, "compBypass", compBypassBtn);
    limBypassAtt  = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (apvts, "limBypass", limBypassBtn);

    // EQ knobs
    eqLowFreq.init     (*this, apvts, "eqLowFreq",     "LOW HZ",   grit::palette::amberGlow, " Hz");
    eqLowGain.init     (*this, apvts, "eqLowGain",     "LOW dB",   grit::palette::amberGlow, " dB");
    eqLowMidFreq.init  (*this, apvts, "eqLowMidFreq",  "LM HZ",    grit::palette::amberGlow, " Hz");
    eqLowMidGain.init  (*this, apvts, "eqLowMidGain",  "LM dB",    grit::palette::amberGlow, " dB");
    eqLowMidQ.init     (*this, apvts, "eqLowMidQ",     "LM Q",     grit::palette::inkLight);
    eqHighMidFreq.init (*this, apvts, "eqHighMidFreq", "HM HZ",    grit::palette::amberGlow, " Hz");
    eqHighMidGain.init (*this, apvts, "eqHighMidGain", "HM dB",    grit::palette::amberGlow, " dB");
    eqHighMidQ.init    (*this, apvts, "eqHighMidQ",    "HM Q",     grit::palette::inkLight);
    eqHighFreq.init    (*this, apvts, "eqHighFreq",    "HI HZ",    grit::palette::amberGlow, " Hz");
    eqHighGain.init    (*this, apvts, "eqHighGain",    "HI dB",    grit::palette::amberGlow, " dB");

    // Saturator controls
    satModeBox.addItemList ({ "TAPE", "TUBE", "FUZZ" }, 1);
    addAndMakeVisible (satModeBox);
    satModeAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (apvts, "satMode", satModeBox);

    satDrive.init (*this, apvts, "satDrive", "DRIVE", grit::palette::rustAccent, " dB");
    satTone.init  (*this, apvts, "satTone",  "TONE",  grit::palette::rustAccent);
    satMix.init   (*this, apvts, "satMix",   "MIX",   grit::palette::rustAccent, "%");

    // Compressor controls
    compThresh.init  (*this, apvts, "compThresh",  "THRESH",  grit::palette::acidGreen, " dB");
    compRatio.init   (*this, apvts, "compRatio",   "RATIO",   grit::palette::acidGreen, ":1");
    compAttack.init  (*this, apvts, "compAttack",  "ATTACK",  grit::palette::acidGreen, " ms");
    compRelease.init (*this, apvts, "compRelease", "RELEASE", grit::palette::acidGreen, " ms");
    compMakeup.init  (*this, apvts, "compMakeup",  "MAKEUP",  grit::palette::amberGlow, " dB");

    // Master / Limiter controls
    inputGain.init  (*this, apvts, "inputGain",  "IN GAIN",  grit::palette::inkLight, " dB");
    limCeiling.init (*this, apvts, "limCeiling", "CEILING",  grit::palette::dangerRed, " dB");
    globalMix.init  (*this, apvts, "globalMix",  "DRY/WET",  grit::palette::inkLight, "%");
    outputGain.init (*this, apvts, "outputGain", "OUT GAIN", grit::palette::amberGlow, " dB");

    setSize (1000, 580);
    startTimerHz (60);
}

GritStripAudioProcessorEditor::~GritStripAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void GritStripAudioProcessorEditor::timerCallback()
{
    const auto& m = processor.getMeterReadings();
    inMeter.setLevels (m.inputPeakL.load (std::memory_order_relaxed),
                       m.inputPeakR.load (std::memory_order_relaxed));
    outMeter.setLevels (m.outputPeakL.load (std::memory_order_relaxed),
                        m.outputPeakR.load (std::memory_order_relaxed));
    grMeter.pushGainReductionDb (m.gainReductionDb.load (std::memory_order_relaxed));

    spectrumDisplay.setSampleRate (processor.getCurrentSampleRate());
    spectrumDisplay.updateFromFifo();
}

void GritStripAudioProcessorEditor::drawModulePanel (juce::Graphics& g,
                                                     juce::Rectangle<int> bounds,
                                                     const juce::String& tapeTitle,
                                                     float tiltRad) const
{
    auto f = bounds.toFloat();

    // Recessed distressed steel panel
    g.setColour (grit::palette::panelDark.withAlpha (0.72f));
    g.fillRoundedRectangle (f, 4.0f);
    g.setColour (grit::palette::panelEdge);
    g.drawRoundedRectangle (f.reduced (0.5f), 4.0f, 1.3f);

    // Subtle inner highlight line
    g.setColour (juce::Colours::white.withAlpha (0.04f));
    g.drawHorizontalLine (bounds.getY() + 1, f.getX() + 4.0f, f.getRight() - 4.0f);

    // Masking-tape module header
    auto tapeRect = juce::Rectangle<float> (f.getX() + 10.0f, f.getY() + 8.0f, 118.0f, 22.0f);
    grit::GrungeLookAndFeel::drawTapeHeader (g, tapeRect, tapeTitle, tiltRad);
}

void GritStripAudioProcessorEditor::paint (juce::Graphics& g)
{
    if (cachedBackground.isValid())
        g.drawImageAt (cachedBackground, 0, 0);
    else
        g.fillAll (grit::palette::bgSteel);

    // Header separator line
    g.setColour (grit::palette::panelEdge.withAlpha (0.7f));
    g.drawHorizontalLine (54, 16.0f, static_cast<float> (getWidth() - 16));

    // Plugin Title Stamp
    g.setColour (grit::palette::inkLight);
    g.setFont (grit::GrungeLookAndFeel::makeStencilFont (22.0f, true));
    g.drawText ("GRITSTRIP", 26, 10, 170, 26, juce::Justification::centredLeft);

    g.setColour (grit::palette::rustAccent);
    g.setFont (grit::GrungeLookAndFeel::makeStencilFont (9.5f, true));
    g.drawText ("CHANNEL STRIP // 2X OS", 27, 34, 180, 14, juce::Justification::centredLeft);

    // Module panels
    drawModulePanel (g, eqPanelBounds,     "01 // 4-BAND EQ", -0.016f);
    drawModulePanel (g, satPanelBounds,    "02 // GRIT SAT",   0.014f);
    drawModulePanel (g, compPanelBounds,   "03 // COMP",      -0.012f);
    drawModulePanel (g, masterPanelBounds, "04 // LIMIT + IO", 0.015f);
}

void GritStripAudioProcessorEditor::resized()
{
    cachedBackground = grit::GrungeLookAndFeel::generateGrungeBackground (getWidth(), getHeight());

    auto area = getLocalBounds().reduced (18, 12);

    // Top Header Bar
    auto header = area.removeFromTop (38);
    header.removeFromLeft (205); // space for GRITSTRIP stamp

    auto abArea = header.removeFromRight (138);
    slotAButton.setBounds (abArea.removeFromLeft (36).reduced (2, 5));
    slotBButton.setBounds (abArea.removeFromLeft (36).reduced (2, 5));
    copyABButton.setBounds (abArea.reduced (2, 5));

    header.removeFromRight (10);
    presetBox.setBounds (header.removeFromRight (160).reduced (0, 5));
    header.removeFromRight (10);
    routingBox.setBounds (header.removeFromRight (185).reduced (0, 5));

    area.removeFromTop (12);

    // Live Meter Strip
    auto meterRow = area.removeFromTop (108);
    inMeter.setBounds (meterRow.removeFromLeft (44));
    meterRow.removeFromLeft (8);
    outMeter.setBounds (meterRow.removeFromRight (44));
    meterRow.removeFromRight (8);

    auto grArea = meterRow.removeFromRight (250);
    grMeter.setBounds (grArea);
    meterRow.removeFromRight (8);
    spectrumDisplay.setBounds (meterRow);

    area.removeFromTop (12);

    // 4 Main Rack Modules
    const int gap = 10;
    const int totalW = area.getWidth() - gap * 3;
    const int eqW     = static_cast<int> (totalW * 0.36f);
    const int satW    = static_cast<int> (totalW * 0.19f);
    const int compW   = static_cast<int> (totalW * 0.24f);
    const int masterW = totalW - eqW - satW - compW;

    eqPanelBounds = area.removeFromLeft (eqW);
    area.removeFromLeft (gap);
    satPanelBounds = area.removeFromLeft (satW);
    area.removeFromLeft (gap);
    compPanelBounds = area.removeFromLeft (compW);
    area.removeFromLeft (gap);
    masterPanelBounds = area.removeFromLeft (masterW);

    // 1. EQ Panel layout (4 columns: Low, LM, HM, Hi)
    {
        auto inner = eqPanelBounds.reduced (10, 10);
        auto topBar = inner.removeFromTop (28);
        eqBypassBtn.setBounds (topBar.removeFromRight (52).reduced (0, 3));
        inner.removeFromTop (6);

        const int colW = inner.getWidth() / 4;
        const int rowH = inner.getHeight() / 3;

        auto c0 = inner.removeFromLeft (colW);
        auto c1 = inner.removeFromLeft (colW);
        auto c2 = inner.removeFromLeft (colW);
        auto c3 = inner;

        eqLowFreq.setBounds (c0.removeFromTop (rowH).reduced (2));
        eqLowGain.setBounds (c0.removeFromTop (rowH).reduced (2));

        eqLowMidFreq.setBounds (c1.removeFromTop (rowH).reduced (2));
        eqLowMidGain.setBounds (c1.removeFromTop (rowH).reduced (2));
        eqLowMidQ.setBounds    (c1.removeFromTop (rowH).reduced (2));

        eqHighMidFreq.setBounds (c2.removeFromTop (rowH).reduced (2));
        eqHighMidGain.setBounds (c2.removeFromTop (rowH).reduced (2));
        eqHighMidQ.setBounds    (c2.removeFromTop (rowH).reduced (2));

        eqHighFreq.setBounds (c3.removeFromTop (rowH).reduced (2));
        eqHighGain.setBounds (c3.removeFromTop (rowH).reduced (2));
    }

    // 2. Saturator Panel layout
    {
        auto inner = satPanelBounds.reduced (10, 10);
        auto topBar = inner.removeFromTop (28);
        satBypassBtn.setBounds (topBar.removeFromRight (52).reduced (0, 3));
        inner.removeFromTop (8);

        satModeBox.setBounds (inner.removeFromTop (26).reduced (4, 0));
        inner.removeFromTop (10);

        const int rowH = inner.getHeight() / 2;
        auto topRow = inner.removeFromTop (rowH);
        satDrive.setBounds (topRow.reduced (26, 2));

        const int halfW = inner.getWidth() / 2;
        satTone.setBounds (inner.removeFromLeft (halfW).reduced (2));
        satMix.setBounds  (inner.reduced (2));
    }

    // 3. Compressor Panel layout
    {
        auto inner = compPanelBounds.reduced (10, 10);
        auto topBar = inner.removeFromTop (28);
        compBypassBtn.setBounds (topBar.removeFromRight (52).reduced (0, 3));
        inner.removeFromTop (10);

        const int rowH = inner.getHeight() / 3;
        auto r0 = inner.removeFromTop (rowH);
        auto r1 = inner.removeFromTop (rowH);
        auto r2 = inner;

        compThresh.setBounds  (r0.removeFromLeft (r0.getWidth() / 2).reduced (2));
        compRatio.setBounds   (r0.reduced (2));
        compAttack.setBounds  (r1.removeFromLeft (r1.getWidth() / 2).reduced (2));
        compRelease.setBounds (r1.reduced (2));
        compMakeup.setBounds  (r2.withSizeKeepingCentre (r2.getWidth() / 2 + 12, r2.getHeight()).reduced (2));
    }

    // 4. Master & Limiter Panel layout
    {
        auto inner = masterPanelBounds.reduced (10, 10);
        auto topBar = inner.removeFromTop (28);
        limBypassBtn.setBounds (topBar.removeFromRight (52).reduced (0, 3));
        inner.removeFromTop (10);

        const int rowH = inner.getHeight() / 2;
        auto r0 = inner.removeFromTop (rowH);
        auto r1 = inner;

        inputGain.setBounds  (r0.removeFromLeft (r0.getWidth() / 2).reduced (2));
        limCeiling.setBounds (r0.reduced (2));
        globalMix.setBounds  (r1.removeFromLeft (r1.getWidth() / 2).reduced (2));
        outputGain.setBounds (r1.reduced (2));
    }
}
