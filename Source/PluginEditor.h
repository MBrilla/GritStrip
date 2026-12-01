#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "ui/GrungeLookAndFeel.h"
#include "ui/MeterComponents.h"

class GritStripAudioProcessorEditor : public juce::AudioProcessorEditor,
                                      private juce::Timer
{
public:
    explicit GritStripAudioProcessorEditor (GritStripAudioProcessor&);
    ~GritStripAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    struct KnobControl
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;

        void init (juce::Component& parent,
                   juce::AudioProcessorValueTreeState& apvts,
                   const juce::String& paramID,
                   const juce::String& title,
                   juce::Colour accentColour,
                   const juce::String& suffix = {});

        void setBounds (juce::Rectangle<int> area);
    };

    void drawModulePanel (juce::Graphics& g, juce::Rectangle<int> bounds,
                          const juce::String& tapeTitle, float tiltRad) const;

    GritStripAudioProcessor& processor;
    grit::GrungeLookAndFeel lookAndFeel;
    juce::Image cachedBackground;

    // Header controls
    juce::ComboBox routingBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> routingAtt;
    juce::ComboBox presetBox;
    juce::TextButton slotAButton { "A" };
    juce::TextButton slotBButton { "B" };
    juce::TextButton copyABButton { "COPY" };

    // Live meters
    grit::GrungeLevelMeter inMeter { "IN" };
    grit::GrungeLevelMeter outMeter { "OUT" };
    grit::GrungeSpectrumDisplay spectrumDisplay;
    grit::GrungeGainReductionMeter grMeter;

    // Section bypasses
    juce::ToggleButton eqBypassBtn;
    juce::ToggleButton satBypassBtn;
    juce::ToggleButton compBypassBtn;
    juce::ToggleButton limBypassBtn;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> eqBypassAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> satBypassAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> compBypassAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> limBypassAtt;

    // EQ knobs
    KnobControl eqLowFreq, eqLowGain;
    KnobControl eqLowMidFreq, eqLowMidGain, eqLowMidQ;
    KnobControl eqHighMidFreq, eqHighMidGain, eqHighMidQ;
    KnobControl eqHighFreq, eqHighGain;

    // Saturator controls
    juce::ComboBox satModeBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> satModeAtt;
    KnobControl satDrive, satTone, satMix;

    // Compressor knobs
    KnobControl compThresh, compRatio, compAttack, compRelease, compMakeup;

    // Limiter & Master I/O knobs
    KnobControl inputGain, limCeiling, globalMix, outputGain;

    // Cached layout rectangles for painting section frames
    juce::Rectangle<int> eqPanelBounds;
    juce::Rectangle<int> satPanelBounds;
    juce::Rectangle<int> compPanelBounds;
    juce::Rectangle<int> masterPanelBounds;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GritStripAudioProcessorEditor)
};
