#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_core/juce_core.h>
#include <algorithm>
#include <array>
#include <atomic>

namespace grit
{

struct MeterReadings
{
    std::atomic<float> inputPeakL { 0.0f };
    std::atomic<float> inputPeakR { 0.0f };
    std::atomic<float> outputPeakL { 0.0f };
    std::atomic<float> outputPeakR { 0.0f };
    std::atomic<float> gainReductionDb { 0.0f };

    void reset() noexcept
    {
        inputPeakL.store (0.0f, std::memory_order_relaxed);
        inputPeakR.store (0.0f, std::memory_order_relaxed);
        outputPeakL.store (0.0f, std::memory_order_relaxed);
        outputPeakR.store (0.0f, std::memory_order_relaxed);
        gainReductionDb.store (0.0f, std::memory_order_relaxed);
    }
};

template <int FftSize = 2048>
class LockFreeSampleFifo
{
public:
    static constexpr int capacity = FftSize * 4;

    void reset() noexcept
    {
        fifo.reset();
        buffer.fill (0.0f);
    }

    void push (const float* samples, int numSamples) noexcept
    {
        if (numSamples <= 0)
            return;

        int start1 = 0, size1 = 0, start2 = 0, size2 = 0;
        fifo.prepareToWrite (numSamples, start1, size1, start2, size2);

        if (size1 > 0)
            std::copy_n (samples, size1, buffer.data() + start1);
        if (size2 > 0)
            std::copy_n (samples + size1, size2, buffer.data() + start2);

        fifo.finishedWrite (size1 + size2);
    }

    void pushMonoSum (const juce::AudioBuffer<float>& audio) noexcept
    {
        const int numSamples = audio.getNumSamples();
        const int numChannels = audio.getNumChannels();
        if (numSamples <= 0 || numChannels <= 0)
            return;

        const float* ch0 = audio.getReadPointer (0);
        const float* ch1 = numChannels > 1 ? audio.getReadPointer (1) : ch0;

        int start1 = 0, size1 = 0, start2 = 0, size2 = 0;
        fifo.prepareToWrite (numSamples, start1, size1, start2, size2);

        for (int i = 0; i < size1; ++i)
            buffer[static_cast<size_t> (start1 + i)] = 0.5f * (ch0[i] + ch1[i]);

        for (int i = 0; i < size2; ++i)
            buffer[static_cast<size_t> (start2 + i)] = 0.5f * (ch0[size1 + i] + ch1[size1 + i]);

        fifo.finishedWrite (size1 + size2);
    }

    int pull (float* destination, int maxSamples) noexcept
    {
        const int available = fifo.getNumReady();
        const int toRead = juce::jmin (available, maxSamples);
        if (toRead <= 0)
            return 0;

        int start1 = 0, size1 = 0, start2 = 0, size2 = 0;
        fifo.prepareToRead (toRead, start1, size1, start2, size2);

        if (size1 > 0)
            std::copy_n (buffer.data() + start1, size1, destination);
        if (size2 > 0)
            std::copy_n (buffer.data() + start2, size2, destination + size1);

        fifo.finishedRead (size1 + size2);
        return size1 + size2;
    }

private:
    juce::AbstractFifo fifo { capacity };
    std::array<float, capacity> buffer {};
};

} // namespace grit
