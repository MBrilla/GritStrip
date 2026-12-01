#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "dsp/ChannelStripDSP.h"
#include "dsp/MeterFifo.h"

class GritStripAudioProcessor : public juce::AudioProcessor
{
public:
    GritStripAudioProcessor();
    ~GritStripAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }

    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getAPVTS() noexcept { return apvts; }
    const grit::MeterReadings& getMeterReadings() const noexcept { return meters; }
    grit::LockFreeSampleFifo<2048>& getSpectrumFifo() noexcept { return spectrumFifo; }
    double getCurrentSampleRate() const noexcept { return currentSampleRate; }

    // A/B state comparison
    void setSlotB (bool useB);
    bool isSlotB() const noexcept { return slotBActive; }
    void copyActiveToOtherSlot();

    // Factory presets
    void loadFactoryPreset (int index);
    static juce::StringArray getFactoryPresetNames();

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    grit::ChannelStripParams readParams() const noexcept;
    void setParamValue (const juce::String& paramID, float plainValue);

    juce::AudioProcessorValueTreeState apvts;
    grit::ChannelStripDSP dsp;
    grit::MeterReadings meters;
    grit::LockFreeSampleFifo<2048> spectrumFifo;

    double currentSampleRate = 44100.0;
    int currentPresetIndex = 0;

    bool slotBActive = false;
    juce::ValueTree savedOtherSlot;

    // Cached atomic parameter pointers for lock-free audio-thread reads
    std::atomic<float>* pInputGain = nullptr;
    std::atomic<float>* pOutputGain = nullptr;
    std::atomic<float>* pRoutingOrder = nullptr;
    std::atomic<float>* pGlobalMix = nullptr;

    std::atomic<float>* pEqBypass = nullptr;
    std::atomic<float>* pEqLowFreq = nullptr;
    std::atomic<float>* pEqLowGain = nullptr;
    std::atomic<float>* pEqLowMidFreq = nullptr;
    std::atomic<float>* pEqLowMidGain = nullptr;
    std::atomic<float>* pEqLowMidQ = nullptr;
    std::atomic<float>* pEqHighMidFreq = nullptr;
    std::atomic<float>* pEqHighMidGain = nullptr;
    std::atomic<float>* pEqHighMidQ = nullptr;
    std::atomic<float>* pEqHighFreq = nullptr;
    std::atomic<float>* pEqHighGain = nullptr;

    std::atomic<float>* pSatBypass = nullptr;
    std::atomic<float>* pSatDrive = nullptr;
    std::atomic<float>* pSatTone = nullptr;
    std::atomic<float>* pSatMix = nullptr;
    std::atomic<float>* pSatMode = nullptr;

    std::atomic<float>* pCompBypass = nullptr;
    std::atomic<float>* pCompThresh = nullptr;
    std::atomic<float>* pCompRatio = nullptr;
    std::atomic<float>* pCompAttack = nullptr;
    std::atomic<float>* pCompRelease = nullptr;
    std::atomic<float>* pCompMakeup = nullptr;

    std::atomic<float>* pLimBypass = nullptr;
    std::atomic<float>* pLimCeiling = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GritStripAudioProcessor)
};
