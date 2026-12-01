#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <cmath>
#include <memory>

namespace grit
{

// Allocation-free stereo biquad filter (RBJ Audio EQ Cookbook)
class StereoBiquad
{
public:
    void reset() noexcept
    {
        z1.fill (0.0f);
        z2.fill (0.0f);
    }

    void setBypass() noexcept
    {
        b0 = 1.0f; b1 = 0.0f; b2 = 0.0f;
        a1 = 0.0f; a2 = 0.0f;
    }

    void setLowShelf (double sampleRate, float freqHz, float q, float gainDb) noexcept
    {
        if (std::abs (gainDb) < 0.01f)
        {
            setBypass();
            return;
        }

        const double sr = juce::jmax (1000.0, sampleRate);
        const double fc = juce::jlimit (20.0, sr * 0.45, static_cast<double> (freqHz));
        const double A = std::pow (10.0, static_cast<double> (gainDb) / 40.0);
        const double w0 = 2.0 * juce::MathConstants<double>::pi * fc / sr;
        const double cosW0 = std::cos (w0);
        const double sinW0 = std::sin (w0);
        const double alpha = sinW0 / (2.0 * juce::jmax (0.1, static_cast<double> (q)));
        const double twoSqrtAAlpha = 2.0 * std::sqrt (A) * alpha;

        const double nb0 = A * ((A + 1.0) - (A - 1.0) * cosW0 + twoSqrtAAlpha);
        const double nb1 = 2.0 * A * ((A - 1.0) - (A + 1.0) * cosW0);
        const double nb2 = A * ((A + 1.0) - (A - 1.0) * cosW0 - twoSqrtAAlpha);
        const double na0 = (A + 1.0) + (A - 1.0) * cosW0 + twoSqrtAAlpha;
        const double na1 = -2.0 * ((A - 1.0) + (A + 1.0) * cosW0);
        const double na2 = (A + 1.0) + (A - 1.0) * cosW0 - twoSqrtAAlpha;

        setNormalized (nb0, nb1, nb2, na0, na1, na2);
    }

    void setHighShelf (double sampleRate, float freqHz, float q, float gainDb) noexcept
    {
        if (std::abs (gainDb) < 0.01f)
        {
            setBypass();
            return;
        }

        const double sr = juce::jmax (1000.0, sampleRate);
        const double fc = juce::jlimit (20.0, sr * 0.45, static_cast<double> (freqHz));
        const double A = std::pow (10.0, static_cast<double> (gainDb) / 40.0);
        const double w0 = 2.0 * juce::MathConstants<double>::pi * fc / sr;
        const double cosW0 = std::cos (w0);
        const double sinW0 = std::sin (w0);
        const double alpha = sinW0 / (2.0 * juce::jmax (0.1, static_cast<double> (q)));
        const double twoSqrtAAlpha = 2.0 * std::sqrt (A) * alpha;

        const double nb0 = A * ((A + 1.0) + (A - 1.0) * cosW0 + twoSqrtAAlpha);
        const double nb1 = -2.0 * A * ((A - 1.0) + (A + 1.0) * cosW0);
        const double nb2 = A * ((A + 1.0) + (A - 1.0) * cosW0 - twoSqrtAAlpha);
        const double na0 = (A + 1.0) - (A - 1.0) * cosW0 + twoSqrtAAlpha;
        const double na1 = 2.0 * ((A - 1.0) - (A + 1.0) * cosW0);
        const double na2 = (A + 1.0) - (A - 1.0) * cosW0 - twoSqrtAAlpha;

        setNormalized (nb0, nb1, nb2, na0, na1, na2);
    }

    void setPeak (double sampleRate, float freqHz, float q, float gainDb) noexcept
    {
        if (std::abs (gainDb) < 0.01f)
        {
            setBypass();
            return;
        }

        const double sr = juce::jmax (1000.0, sampleRate);
        const double fc = juce::jlimit (20.0, sr * 0.45, static_cast<double> (freqHz));
        const double A = std::pow (10.0, static_cast<double> (gainDb) / 40.0);
        const double w0 = 2.0 * juce::MathConstants<double>::pi * fc / sr;
        const double cosW0 = std::cos (w0);
        const double sinW0 = std::sin (w0);
        const double alpha = sinW0 / (2.0 * juce::jmax (0.1, static_cast<double> (q)));

        const double nb0 = 1.0 + alpha * A;
        const double nb1 = -2.0 * cosW0;
        const double nb2 = 1.0 - alpha * A;
        const double na0 = 1.0 + alpha / A;
        const double na1 = -2.0 * cosW0;
        const double na2 = 1.0 - alpha / A;

        setNormalized (nb0, nb1, nb2, na0, na1, na2);
    }

    inline float processSample (int ch, float x) noexcept
    {
        const auto idx = static_cast<size_t> (ch & 1);
        const float y = b0 * x + z1[idx];
        z1[idx] = b1 * x - a1 * y + z2[idx];
        z2[idx] = b2 * x - a2 * y;
        return y;
    }

private:
    void setNormalized (double nb0, double nb1, double nb2, double na0, double na1, double na2) noexcept
    {
        const double invA0 = 1.0 / na0;
        b0 = static_cast<float> (nb0 * invA0);
        b1 = static_cast<float> (nb1 * invA0);
        b2 = static_cast<float> (nb2 * invA0);
        a1 = static_cast<float> (na1 * invA0);
        a2 = static_cast<float> (na2 * invA0);
    }

    float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f;
    float a1 = 0.0f, a2 = 0.0f;
    std::array<float, 2> z1 { 0.0f, 0.0f };
    std::array<float, 2> z2 { 0.0f, 0.0f };
};

struct ChannelStripParams
{
    float inputGainDb = 0.0f;
    float outputGainDb = 0.0f;
    int routingOrder = 0; // 0: EQ->SAT->COMP, 1: EQ->COMP->SAT, 2: COMP->EQ->SAT
    float globalMix = 1.0f;

    bool eqBypass = false;
    float eqLowFreq = 100.0f;
    float eqLowGain = 0.0f;
    float eqLowMidFreq = 500.0f;
    float eqLowMidGain = 0.0f;
    float eqLowMidQ = 1.0f;
    float eqHighMidFreq = 2500.0f;
    float eqHighMidGain = 0.0f;
    float eqHighMidQ = 1.0f;
    float eqHighFreq = 8000.0f;
    float eqHighGain = 0.0f;

    bool satBypass = false;
    float satDriveDb = 3.0f;
    float satTone = 0.0f; // -1 to +1
    float satMix = 1.0f;
    int satMode = 0; // 0: TAPE, 1: TUBE, 2: FUZZ

    bool compBypass = false;
    float compThreshDb = -18.0f;
    float compRatio = 4.0f;
    float compAttackMs = 10.0f;
    float compReleaseMs = 120.0f;
    float compMakeupDb = 0.0f;

    bool limBypass = false;
    float limCeilingDb = -0.3f;
};

class ChannelStripDSP
{
public:
    void prepare (const juce::dsp::ProcessSpec& spec)
    {
        sampleRate = spec.sampleRate;
        maxBlockSize = static_cast<int> (spec.maximumBlockSize);
        numChannels = juce::jmin (2, static_cast<int> (spec.numChannels));

        dryBuffer.setSize (2, maxBlockSize, false, true, true);
        satDryBuffer.setSize (2, maxBlockSize, false, true, true);

        oversampling = std::make_unique<juce::dsp::Oversampling<float>> (
            static_cast<size_t> (numChannels),
            1, // 2x oversampling
            juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR,
            true);
        oversampling->initProcessing (spec.maximumBlockSize);

        limiter.prepare (spec);
        limiter.setRelease (60.0f);

        inputGainSmooth.reset (sampleRate, 0.02);
        outputGainSmooth.reset (sampleRate, 0.02);

        reset();
    }

    void reset() noexcept
    {
        lowShelf.reset();
        lowMidPeak.reset();
        highMidPeak.reset();
        highShelf.reset();
        satTiltLow.reset();
        satTiltHigh.reset();
        if (oversampling != nullptr)
            oversampling->reset();
        limiter.reset();
        compEnvelope = 0.0f;
        lastGainReductionDb = 0.0f;
    }

    float getLastGainReductionDb() const noexcept { return lastGainReductionDb; }

    int getLatencySamples() const noexcept
    {
        return oversampling != nullptr
            ? static_cast<int> (std::round (oversampling->getLatencyInSamples()))
            : 0;
    }

    void process (juce::AudioBuffer<float>& buffer, const ChannelStripParams& p) noexcept
    {
        juce::ScopedNoDenormals noDenormals;

        const int nCh = juce::jmin (2, buffer.getNumChannels());
        const int nSamples = buffer.getNumSamples();
        if (nCh == 0 || nSamples == 0)
            return;

        // Save dry copy for global parallel mix
        for (int ch = 0; ch < nCh; ++ch)
            dryBuffer.copyFrom (ch, 0, buffer, ch, 0, nSamples);

        // Input gain
        inputGainSmooth.setTargetValue (juce::Decibels::decibelsToGain (p.inputGainDb));
        for (int i = 0; i < nSamples; ++i)
        {
            const float g = inputGainSmooth.getNextValue();
            for (int ch = 0; ch < nCh; ++ch)
                buffer.getWritePointer (ch)[i] *= g;
        }

        // Process stages in selected routing order
        switch (p.routingOrder)
        {
            case 1: // EQ -> COMP -> SAT
                processEQ (buffer, nCh, nSamples, p);
                processCompressor (buffer, nCh, nSamples, p);
                processSaturator (buffer, nCh, nSamples, p);
                break;

            case 2: // COMP -> EQ -> SAT
                processCompressor (buffer, nCh, nSamples, p);
                processEQ (buffer, nCh, nSamples, p);
                processSaturator (buffer, nCh, nSamples, p);
                break;

            case 0:
            default: // EQ -> SAT -> COMP
                processEQ (buffer, nCh, nSamples, p);
                processSaturator (buffer, nCh, nSamples, p);
                processCompressor (buffer, nCh, nSamples, p);
                break;
        }

        // Output Brickwall Limiter
        if (! p.limBypass)
        {
            limiter.setThreshold (p.limCeilingDb);
            juce::dsp::AudioBlock<float> block (buffer.getArrayOfWritePointers(),
                                                static_cast<size_t> (nCh),
                                                static_cast<size_t> (nSamples));
            juce::dsp::ProcessContextReplacing<float> ctx (block);
            limiter.process (ctx);
        }

        // Output gain + Global Dry/Wet mix
        outputGainSmooth.setTargetValue (juce::Decibels::decibelsToGain (p.outputGainDb));
        const float wet = juce::jlimit (0.0f, 1.0f, p.globalMix);
        const float dry = 1.0f - wet;

        for (int i = 0; i < nSamples; ++i)
        {
            const float outG = outputGainSmooth.getNextValue();
            for (int ch = 0; ch < nCh; ++ch)
            {
                auto* ptr = buffer.getWritePointer (ch);
                const float dryVal = dryBuffer.getReadPointer (ch)[i];
                ptr[i] = (ptr[i] * outG) * wet + dryVal * dry;
            }
        }
    }

private:
    void processEQ (juce::AudioBuffer<float>& buffer, int nCh, int nSamples, const ChannelStripParams& p) noexcept
    {
        if (p.eqBypass)
            return;

        lowShelf.setLowShelf (sampleRate, p.eqLowFreq, 0.707f, p.eqLowGain);
        lowMidPeak.setPeak (sampleRate, p.eqLowMidFreq, p.eqLowMidQ, p.eqLowMidGain);
        highMidPeak.setPeak (sampleRate, p.eqHighMidFreq, p.eqHighMidQ, p.eqHighMidGain);
        highShelf.setHighShelf (sampleRate, p.eqHighFreq, 0.707f, p.eqHighGain);

        for (int ch = 0; ch < nCh; ++ch)
        {
            auto* data = buffer.getWritePointer (ch);
            for (int i = 0; i < nSamples; ++i)
            {
                float s = data[i];
                s = lowShelf.processSample (ch, s);
                s = lowMidPeak.processSample (ch, s);
                s = highMidPeak.processSample (ch, s);
                s = highShelf.processSample (ch, s);
                data[i] = s;
            }
        }
    }

    static inline float shapeSample (float x, int mode) noexcept
    {
        switch (mode)
        {
            case 1: // TUBE (asymmetric warm even harmonics)
            {
                const float biased = x + 0.18f;
                const float shaped = std::tanh (biased) - std::tanh (0.18f);
                return shaped * 0.92f;
            }
            case 2: // FUZZ (harder grunge grit)
            {
                const float hard = std::tanh (x * 2.2f);
                const float folded = hard - 0.15f * hard * hard * hard;
                return juce::jlimit (-1.0f, 1.0f, folded * 0.95f);
            }
            case 0:
            default: // TAPE (smooth soft-clip)
                return std::tanh (x);
        }
    }

    void processSaturator (juce::AudioBuffer<float>& buffer, int nCh, int nSamples, const ChannelStripParams& p) noexcept
    {
        if (p.satBypass || oversampling == nullptr)
            return;

        for (int ch = 0; ch < nCh; ++ch)
            satDryBuffer.copyFrom (ch, 0, buffer, ch, 0, nSamples);

        const float driveGain = juce::Decibels::decibelsToGain (p.satDriveDb);
        const float autoTrim = 1.0f / std::pow (driveGain, 0.55f);

        juce::dsp::AudioBlock<float> block (buffer.getArrayOfWritePointers(),
                                            static_cast<size_t> (nCh),
                                            static_cast<size_t> (nSamples));
        auto osBlock = oversampling->processSamplesUp (block);
        const auto osSamples = static_cast<int> (osBlock.getNumSamples());

        for (int ch = 0; ch < nCh; ++ch)
        {
            auto* data = osBlock.getChannelPointer (static_cast<size_t> (ch));
            for (int i = 0; i < osSamples; ++i)
                data[i] = shapeSample (data[i] * driveGain, p.satMode) * autoTrim;
        }

        oversampling->processSamplesDown (block);

        // Tilt tone shaping after saturation (-6dB..+6dB tilt around 1kHz)
        const float tiltDb = p.satTone * 5.0f;
        satTiltLow.setLowShelf (sampleRate, 650.0f, 0.707f, -tiltDb);
        satTiltHigh.setHighShelf (sampleRate, 1400.0f, 0.707f, tiltDb);

        const float wet = juce::jlimit (0.0f, 1.0f, p.satMix);
        const float dry = 1.0f - wet;

        for (int ch = 0; ch < nCh; ++ch)
        {
            auto* data = buffer.getWritePointer (ch);
            const auto* dryData = satDryBuffer.getReadPointer (ch);
            for (int i = 0; i < nSamples; ++i)
            {
                float s = data[i];
                if (std::abs (tiltDb) > 0.05f)
                {
                    s = satTiltLow.processSample (ch, s);
                    s = satTiltHigh.processSample (ch, s);
                }
                data[i] = s * wet + dryData[i] * dry;
            }
        }
    }

    void processCompressor (juce::AudioBuffer<float>& buffer, int nCh, int nSamples, const ChannelStripParams& p) noexcept
    {
        if (p.compBypass)
        {
            lastGainReductionDb = 0.0f;
            return;
        }

        const float attackCoeff = std::exp (-1.0f / (0.001f * juce::jmax (0.5f, p.compAttackMs) * static_cast<float> (sampleRate)));
        const float releaseCoeff = std::exp (-1.0f / (0.001f * juce::jmax (5.0f, p.compReleaseMs) * static_cast<float> (sampleRate)));
        const float threshDb = p.compThreshDb;
        const float ratio = juce::jmax (1.0f, p.compRatio);
        const float makeupGain = juce::Decibels::decibelsToGain (p.compMakeupDb);
        constexpr float kneeDb = 4.0f;
        constexpr float halfKnee = kneeDb * 0.5f;

        float maxGrDb = 0.0f;

        auto* ch0 = buffer.getWritePointer (0);
        auto* ch1 = (nCh > 1) ? buffer.getWritePointer (1) : nullptr;

        for (int i = 0; i < nSamples; ++i)
        {
            const float absL = std::abs (ch0[i]);
            const float absR = (ch1 != nullptr) ? std::abs (ch1[i]) : absL;
            const float detector = juce::jmax (absL, absR);

            if (detector > compEnvelope)
                compEnvelope = attackCoeff * compEnvelope + (1.0f - attackCoeff) * detector;
            else
                compEnvelope = releaseCoeff * compEnvelope + (1.0f - releaseCoeff) * detector;

            const float envDb = juce::Decibels::gainToDecibels (compEnvelope, -96.0f);
            float grDb = 0.0f;

            const float overshoot = envDb - threshDb;
            if (overshoot <= -halfKnee)
            {
                grDb = 0.0f;
            }
            else if (overshoot >= halfKnee)
            {
                grDb = overshoot * (1.0f - 1.0f / ratio);
            }
            else
            {
                const float x = overshoot + halfKnee;
                grDb = (1.0f - 1.0f / ratio) * (x * x) / (2.0f * kneeDb);
            }

            if (grDb > maxGrDb)
                maxGrDb = grDb;

            const float gain = juce::Decibels::decibelsToGain (-grDb) * makeupGain;
            ch0[i] *= gain;
            if (ch1 != nullptr)
                ch1[i] *= gain;
        }

        lastGainReductionDb = maxGrDb;
    }

    double sampleRate = 44100.0;
    int maxBlockSize = 512;
    int numChannels = 2;

    StereoBiquad lowShelf, lowMidPeak, highMidPeak, highShelf;
    StereoBiquad satTiltLow, satTiltHigh;

    std::unique_ptr<juce::dsp::Oversampling<float>> oversampling;
    juce::dsp::Limiter<float> limiter;

    juce::AudioBuffer<float> dryBuffer;
    juce::AudioBuffer<float> satDryBuffer;

    juce::SmoothedValue<float> inputGainSmooth;
    juce::SmoothedValue<float> outputGainSmooth;

    float compEnvelope = 0.0f;
    float lastGainReductionDb = 0.0f;
};

} // namespace grit
