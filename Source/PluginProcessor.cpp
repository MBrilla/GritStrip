#include "PluginProcessor.h"
#include "PluginEditor.h"

GritStripAudioProcessor::GritStripAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createParameterLayout())
{
    pInputGain     = apvts.getRawParameterValue ("inputGain");
    pOutputGain    = apvts.getRawParameterValue ("outputGain");
    pRoutingOrder  = apvts.getRawParameterValue ("routingOrder");
    pGlobalMix     = apvts.getRawParameterValue ("globalMix");

    pEqBypass      = apvts.getRawParameterValue ("eqBypass");
    pEqLowFreq     = apvts.getRawParameterValue ("eqLowFreq");
    pEqLowGain     = apvts.getRawParameterValue ("eqLowGain");
    pEqLowMidFreq  = apvts.getRawParameterValue ("eqLowMidFreq");
    pEqLowMidGain  = apvts.getRawParameterValue ("eqLowMidGain");
    pEqLowMidQ     = apvts.getRawParameterValue ("eqLowMidQ");
    pEqHighMidFreq = apvts.getRawParameterValue ("eqHighMidFreq");
    pEqHighMidGain = apvts.getRawParameterValue ("eqHighMidGain");
    pEqHighMidQ    = apvts.getRawParameterValue ("eqHighMidQ");
    pEqHighFreq    = apvts.getRawParameterValue ("eqHighFreq");
    pEqHighGain    = apvts.getRawParameterValue ("eqHighGain");

    pSatBypass     = apvts.getRawParameterValue ("satBypass");
    pSatDrive      = apvts.getRawParameterValue ("satDrive");
    pSatTone       = apvts.getRawParameterValue ("satTone");
    pSatMix        = apvts.getRawParameterValue ("satMix");
    pSatMode       = apvts.getRawParameterValue ("satMode");

    pCompBypass    = apvts.getRawParameterValue ("compBypass");
    pCompThresh    = apvts.getRawParameterValue ("compThresh");
    pCompRatio     = apvts.getRawParameterValue ("compRatio");
    pCompAttack    = apvts.getRawParameterValue ("compAttack");
    pCompRelease   = apvts.getRawParameterValue ("compRelease");
    pCompMakeup    = apvts.getRawParameterValue ("compMakeup");

    pLimBypass     = apvts.getRawParameterValue ("limBypass");
    pLimCeiling    = apvts.getRawParameterValue ("limCeiling");

    savedOtherSlot = apvts.copyState();
}

juce::AudioProcessorValueTreeState::ParameterLayout GritStripAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    auto dbRange = juce::NormalisableRange<float> (-24.0f, 24.0f, 0.1f);
    auto eqGainRange = juce::NormalisableRange<float> (-15.0f, 15.0f, 0.1f);
    auto pctRange = juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f);

    // Global
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "inputGain", 1 }, "Input Gain", dbRange, 0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "outputGain", 1 }, "Output Gain", dbRange, 0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "routingOrder", 1 }, "Signal Order",
        juce::StringArray { "EQ > GRIT > COMP", "EQ > COMP > GRIT", "COMP > EQ > GRIT" }, 0));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "globalMix", 1 }, "Mix", pctRange, 100.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    // 4-Band EQ
    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "eqBypass", 1 }, "EQ Bypass", false));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "eqLowFreq", 1 }, "Low Freq",
        juce::NormalisableRange<float> (30.0f, 300.0f, 1.0f, 0.45f), 100.0f,
        juce::AudioParameterFloatAttributes().withLabel ("Hz")));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "eqLowGain", 1 }, "Low Gain", eqGainRange, 0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "eqLowMidFreq", 1 }, "Low-Mid Freq",
        juce::NormalisableRange<float> (150.0f, 1800.0f, 1.0f, 0.45f), 500.0f,
        juce::AudioParameterFloatAttributes().withLabel ("Hz")));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "eqLowMidGain", 1 }, "Low-Mid Gain", eqGainRange, 0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "eqLowMidQ", 1 }, "Low-Mid Q",
        juce::NormalisableRange<float> (0.4f, 5.0f, 0.05f, 0.5f), 1.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "eqHighMidFreq", 1 }, "High-Mid Freq",
        juce::NormalisableRange<float> (800.0f, 7000.0f, 1.0f, 0.45f), 2500.0f,
        juce::AudioParameterFloatAttributes().withLabel ("Hz")));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "eqHighMidGain", 1 }, "High-Mid Gain", eqGainRange, 0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "eqHighMidQ", 1 }, "High-Mid Q",
        juce::NormalisableRange<float> (0.4f, 5.0f, 0.05f, 0.5f), 1.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "eqHighFreq", 1 }, "High Freq",
        juce::NormalisableRange<float> (3000.0f, 16000.0f, 10.0f, 0.5f), 8000.0f,
        juce::AudioParameterFloatAttributes().withLabel ("Hz")));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "eqHighGain", 1 }, "High Gain", eqGainRange, 0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));

    // Saturator
    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "satBypass", 1 }, "Grit Bypass", false));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "satDrive", 1 }, "Drive",
        juce::NormalisableRange<float> (0.0f, 24.0f, 0.1f), 3.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "satTone", 1 }, "Tone",
        juce::NormalisableRange<float> (-1.0f, 1.0f, 0.01f), 0.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "satMix", 1 }, "Grit Mix", pctRange, 100.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "satMode", 1 }, "Grit Mode",
        juce::StringArray { "TAPE", "TUBE", "FUZZ" }, 0));

    // Compressor
    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "compBypass", 1 }, "Comp Bypass", false));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "compThresh", 1 }, "Threshold",
        juce::NormalisableRange<float> (-48.0f, 0.0f, 0.1f), -18.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "compRatio", 1 }, "Ratio",
        juce::NormalisableRange<float> (1.0f, 20.0f, 0.1f, 0.45f), 4.0f,
        juce::AudioParameterFloatAttributes().withLabel (":1")));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "compAttack", 1 }, "Attack",
        juce::NormalisableRange<float> (0.5f, 100.0f, 0.1f, 0.4f), 10.0f,
        juce::AudioParameterFloatAttributes().withLabel ("ms")));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "compRelease", 1 }, "Release",
        juce::NormalisableRange<float> (10.0f, 1000.0f, 1.0f, 0.4f), 120.0f,
        juce::AudioParameterFloatAttributes().withLabel ("ms")));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "compMakeup", 1 }, "Makeup",
        juce::NormalisableRange<float> (0.0f, 24.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));

    // Limiter
    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "limBypass", 1 }, "Limiter Bypass", false));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "limCeiling", 1 }, "Ceiling",
        juce::NormalisableRange<float> (-12.0f, -0.1f, 0.1f), -0.3f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));

    return { params.begin(), params.end() };
}

void GritStripAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;

    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32> (juce::jmax (1, samplesPerBlock));
    spec.numChannels = static_cast<juce::uint32> (juce::jmax (1, getTotalNumOutputChannels()));

    dsp.prepare (spec);
    setLatencySamples (dsp.getLatencySamples());
    meters.reset();
    spectrumFifo.reset();
}

void GritStripAudioProcessor::releaseResources()
{
    dsp.reset();
    meters.reset();
}

bool GritStripAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;

    return layouts.getMainInputChannelSet() == out;
}

grit::ChannelStripParams GritStripAudioProcessor::readParams() const noexcept
{
    grit::ChannelStripParams p;
    p.inputGainDb    = pInputGain->load (std::memory_order_relaxed);
    p.outputGainDb   = pOutputGain->load (std::memory_order_relaxed);
    p.routingOrder   = static_cast<int> (pRoutingOrder->load (std::memory_order_relaxed));
    p.globalMix      = pGlobalMix->load (std::memory_order_relaxed) * 0.01f;

    p.eqBypass       = pEqBypass->load (std::memory_order_relaxed) > 0.5f;
    p.eqLowFreq      = pEqLowFreq->load (std::memory_order_relaxed);
    p.eqLowGain      = pEqLowGain->load (std::memory_order_relaxed);
    p.eqLowMidFreq   = pEqLowMidFreq->load (std::memory_order_relaxed);
    p.eqLowMidGain   = pEqLowMidGain->load (std::memory_order_relaxed);
    p.eqLowMidQ      = pEqLowMidQ->load (std::memory_order_relaxed);
    p.eqHighMidFreq  = pEqHighMidFreq->load (std::memory_order_relaxed);
    p.eqHighMidGain  = pEqHighMidGain->load (std::memory_order_relaxed);
    p.eqHighMidQ     = pEqHighMidQ->load (std::memory_order_relaxed);
    p.eqHighFreq     = pEqHighFreq->load (std::memory_order_relaxed);
    p.eqHighGain     = pEqHighGain->load (std::memory_order_relaxed);

    p.satBypass      = pSatBypass->load (std::memory_order_relaxed) > 0.5f;
    p.satDriveDb     = pSatDrive->load (std::memory_order_relaxed);
    p.satTone        = pSatTone->load (std::memory_order_relaxed);
    p.satMix         = pSatMix->load (std::memory_order_relaxed) * 0.01f;
    p.satMode        = static_cast<int> (pSatMode->load (std::memory_order_relaxed));

    p.compBypass     = pCompBypass->load (std::memory_order_relaxed) > 0.5f;
    p.compThreshDb   = pCompThresh->load (std::memory_order_relaxed);
    p.compRatio      = pCompRatio->load (std::memory_order_relaxed);
    p.compAttackMs   = pCompAttack->load (std::memory_order_relaxed);
    p.compReleaseMs  = pCompRelease->load (std::memory_order_relaxed);
    p.compMakeupDb   = pCompMakeup->load (std::memory_order_relaxed);

    p.limBypass      = pLimBypass->load (std::memory_order_relaxed) > 0.5f;
    p.limCeilingDb   = pLimCeiling->load (std::memory_order_relaxed);
    return p;
}

void GritStripAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused (midiMessages);
    juce::ScopedNoDenormals noDenormals;

    const int totalNumInputChannels = getTotalNumInputChannels();
    const int totalNumOutputChannels = getTotalNumOutputChannels();
    const int numSamples = buffer.getNumSamples();

    for (int i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear (i, 0, numSamples);

    if (numSamples == 0 || totalNumOutputChannels == 0)
        return;

    // Input peak metering
    const float inL = buffer.getMagnitude (0, 0, numSamples);
    const float inR = totalNumOutputChannels > 1 ? buffer.getMagnitude (1, 0, numSamples) : inL;
    meters.inputPeakL.store (inL, std::memory_order_relaxed);
    meters.inputPeakR.store (inR, std::memory_order_relaxed);

    // Run channel strip DSP
    const auto params = readParams();
    dsp.process (buffer, params);

    // Output peak + GR metering + FFT FIFO push
    const float outL = buffer.getMagnitude (0, 0, numSamples);
    const float outR = totalNumOutputChannels > 1 ? buffer.getMagnitude (1, 0, numSamples) : outL;
    meters.outputPeakL.store (outL, std::memory_order_relaxed);
    meters.outputPeakR.store (outR, std::memory_order_relaxed);
    meters.gainReductionDb.store (dsp.getLastGainReductionDb(), std::memory_order_relaxed);

    spectrumFifo.pushMonoSum (buffer);
}

juce::AudioProcessorEditor* GritStripAudioProcessor::createEditor()
{
    return new GritStripAudioProcessorEditor (*this);
}

int GritStripAudioProcessor::getNumPrograms()
{
    return getFactoryPresetNames().size();
}

int GritStripAudioProcessor::getCurrentProgram()
{
    return currentPresetIndex;
}

void GritStripAudioProcessor::setCurrentProgram (int index)
{
    loadFactoryPreset (index);
}

const juce::String GritStripAudioProcessor::getProgramName (int index)
{
    const auto names = getFactoryPresetNames();
    if (juce::isPositiveAndBelow (index, names.size()))
        return names[index];
    return {};
}

void GritStripAudioProcessor::changeProgramName (int, const juce::String&) {}

juce::StringArray GritStripAudioProcessor::getFactoryPresetNames()
{
    return { "INIT STRIP", "GRUNGE VOCAL", "DRUM SMASH", "WARM BUS", "LO-FI DIRT" };
}

void GritStripAudioProcessor::setParamValue (const juce::String& paramID, float plainValue)
{
    if (auto* param = apvts.getParameter (paramID))
        param->setValueNotifyingHost (param->convertTo0to1 (plainValue));
}

void GritStripAudioProcessor::loadFactoryPreset (int index)
{
    currentPresetIndex = juce::jlimit (0, getFactoryPresetNames().size() - 1, index);

    // Start from neutral defaults
    setParamValue ("inputGain", 0.0f);
    setParamValue ("outputGain", 0.0f);
    setParamValue ("routingOrder", 0.0f);
    setParamValue ("globalMix", 100.0f);

    setParamValue ("eqBypass", 0.0f);
    setParamValue ("eqLowFreq", 100.0f);
    setParamValue ("eqLowGain", 0.0f);
    setParamValue ("eqLowMidFreq", 500.0f);
    setParamValue ("eqLowMidGain", 0.0f);
    setParamValue ("eqLowMidQ", 1.0f);
    setParamValue ("eqHighMidFreq", 2500.0f);
    setParamValue ("eqHighMidGain", 0.0f);
    setParamValue ("eqHighMidQ", 1.0f);
    setParamValue ("eqHighFreq", 8000.0f);
    setParamValue ("eqHighGain", 0.0f);

    setParamValue ("satBypass", 0.0f);
    setParamValue ("satDrive", 3.0f);
    setParamValue ("satTone", 0.0f);
    setParamValue ("satMix", 100.0f);
    setParamValue ("satMode", 0.0f);

    setParamValue ("compBypass", 0.0f);
    setParamValue ("compThresh", -18.0f);
    setParamValue ("compRatio", 4.0f);
    setParamValue ("compAttack", 10.0f);
    setParamValue ("compRelease", 120.0f);
    setParamValue ("compMakeup", 0.0f);

    setParamValue ("limBypass", 0.0f);
    setParamValue ("limCeiling", -0.3f);

    switch (currentPresetIndex)
    {
        case 1: // GRUNGE VOCAL
            setParamValue ("eqLowFreq", 120.0f);
            setParamValue ("eqLowGain", -4.5f);
            setParamValue ("eqLowMidFreq", 380.0f);
            setParamValue ("eqLowMidGain", -2.5f);
            setParamValue ("eqHighMidFreq", 3100.0f);
            setParamValue ("eqHighMidGain", 3.5f);
            setParamValue ("eqHighFreq", 9500.0f);
            setParamValue ("eqHighGain", 2.5f);
            setParamValue ("satMode", 1.0f); // TUBE
            setParamValue ("satDrive", 8.5f);
            setParamValue ("satTone", 0.25f);
            setParamValue ("satMix", 65.0f);
            setParamValue ("compThresh", -22.0f);
            setParamValue ("compRatio", 5.5f);
            setParamValue ("compAttack", 6.0f);
            setParamValue ("compRelease", 85.0f);
            setParamValue ("compMakeup", 4.5f);
            break;

        case 2: // DRUM SMASH
            setParamValue ("routingOrder", 1.0f); // EQ > COMP > GRIT
            setParamValue ("eqLowFreq", 85.0f);
            setParamValue ("eqLowGain", 4.0f);
            setParamValue ("eqLowMidFreq", 420.0f);
            setParamValue ("eqLowMidGain", -3.0f);
            setParamValue ("eqHighMidFreq", 3600.0f);
            setParamValue ("eqHighMidGain", 2.8f);
            setParamValue ("compThresh", -26.0f);
            setParamValue ("compRatio", 8.0f);
            setParamValue ("compAttack", 18.0f);
            setParamValue ("compRelease", 65.0f);
            setParamValue ("compMakeup", 6.0f);
            setParamValue ("satMode", 0.0f); // TAPE
            setParamValue ("satDrive", 11.0f);
            setParamValue ("satMix", 75.0f);
            setParamValue ("globalMix", 80.0f);
            break;

        case 3: // WARM BUS
            setParamValue ("eqLowFreq", 70.0f);
            setParamValue ("eqLowGain", 1.8f);
            setParamValue ("eqHighFreq", 11000.0f);
            setParamValue ("eqHighGain", 1.5f);
            setParamValue ("satMode", 0.0f); // TAPE
            setParamValue ("satDrive", 4.5f);
            setParamValue ("satTone", -0.15f);
            setParamValue ("satMix", 50.0f);
            setParamValue ("compThresh", -14.0f);
            setParamValue ("compRatio", 2.2f);
            setParamValue ("compAttack", 25.0f);
            setParamValue ("compRelease", 180.0f);
            setParamValue ("compMakeup", 1.5f);
            break;

        case 4: // LO-FI DIRT
            setParamValue ("eqLowFreq", 160.0f);
            setParamValue ("eqLowGain", -6.0f);
            setParamValue ("eqLowMidFreq", 900.0f);
            setParamValue ("eqLowMidGain", 5.0f);
            setParamValue ("eqHighFreq", 4500.0f);
            setParamValue ("eqHighGain", -7.5f);
            setParamValue ("satMode", 2.0f); // FUZZ
            setParamValue ("satDrive", 18.0f);
            setParamValue ("satTone", -0.45f);
            setParamValue ("satMix", 85.0f);
            setParamValue ("compThresh", -28.0f);
            setParamValue ("compRatio", 10.0f);
            setParamValue ("compAttack", 4.0f);
            setParamValue ("compRelease", 220.0f);
            setParamValue ("compMakeup", 5.0f);
            break;

        case 0:
        default:
            break;
    }
}

void GritStripAudioProcessor::setSlotB (bool useB)
{
    if (useB == slotBActive)
        return;

    auto current = apvts.copyState();
    if (savedOtherSlot.isValid())
        apvts.replaceState (savedOtherSlot.createCopy());
    savedOtherSlot = current;
    slotBActive = useB;
}

void GritStripAudioProcessor::copyActiveToOtherSlot()
{
    savedOtherSlot = apvts.copyState();
}

void GritStripAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void GritStripAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new GritStripAudioProcessor();
}
