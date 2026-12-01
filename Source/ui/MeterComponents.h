#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_dsp/juce_dsp.h>
#include "../dsp/MeterFifo.h"
#include "GrungeLookAndFeel.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace grit
{

// 60fps CRT-style Grunge FFT Spectrum Analyzer
class GrungeSpectrumDisplay : public juce::Component
{
public:
    static constexpr int fftOrder = 11;
    static constexpr int fftSize = 1 << fftOrder; // 2048

    explicit GrungeSpectrumDisplay (LockFreeSampleFifo<fftSize>& fifoRef)
        : fifo (fifoRef)
    {
        smoothedBins.fill (-80.0f);
    }

    void setSampleRate (double sr) noexcept { sampleRate = juce::jmax (8000.0, sr); }

    void updateFromFifo()
    {
        std::array<float, 1024> temp {};
        int pulled = 0;
        bool updated = false;

        while ((pulled = fifo.pull (temp.data(), static_cast<int> (temp.size()))) > 0)
        {
            for (int i = 0; i < pulled; ++i)
            {
                ringBuffer[static_cast<size_t> (ringWritePos)] = temp[static_cast<size_t> (i)];
                ringWritePos = (ringWritePos + 1) % fftSize;
            }
            updated = true;
        }

        if (! updated)
        {
            // Gentle decay when silent
            for (auto& b : smoothedBins)
                b = juce::jmax (-80.0f, b - 1.2f);
            repaint();
            return;
        }

        for (int i = 0; i < fftSize; ++i)
            fftData[static_cast<size_t> (i)] = ringBuffer[static_cast<size_t> ((ringWritePos + i) % fftSize)];

        std::fill (fftData.begin() + fftSize, fftData.end(), 0.0f);
        window.multiplyWithWindowingTable (fftData.data(), fftSize);
        fft.performFrequencyOnlyForwardTransform (fftData.data());

        constexpr int numBins = fftSize / 2;
        for (int i = 1; i < numBins; ++i)
        {
            const float mag = fftData[static_cast<size_t> (i)] / static_cast<float> (fftSize * 0.5f);
            const float db = juce::jlimit (-80.0f, 6.0f, juce::Decibels::gainToDecibels (mag, -80.0f));
            auto& s = smoothedBins[static_cast<size_t> (i)];
            s = (db > s) ? (s * 0.35f + db * 0.65f) : (s * 0.82f + db * 0.18f);
        }

        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        auto bounds = getLocalBounds().toFloat();

        // Dark CRT recess
        g.setColour (juce::Colour (0xff0e0e0c));
        g.fillRoundedRectangle (bounds, 3.0f);

        auto plot = bounds.reduced (6.0f, 6.0f);

        // Frequency grid lines (100Hz, 1kHz, 10kHz)
        const std::array<float, 3> gridFreqs { 100.0f, 1000.0f, 10000.0f };
        const std::array<const char*, 3> gridLabels { "100", "1k", "10k" };

        g.setFont (GrungeLookAndFeel::makeStencilFont (9.5f, false));
        for (size_t i = 0; i < gridFreqs.size(); ++i)
        {
            const float normX = freqToNormX (gridFreqs[i]);
            const float x = plot.getX() + normX * plot.getWidth();
            g.setColour (palette::panelEdge.withAlpha (0.45f));
            g.drawVerticalLine (static_cast<int> (x), plot.getY(), plot.getBottom());
            g.setColour (palette::inkMuted.withAlpha (0.6f));
            g.drawText (gridLabels[i], static_cast<int> (x) + 2, static_cast<int> (plot.getBottom()) - 12,
                        28, 12, juce::Justification::left);
        }

        // Horizontal dB lines
        for (float db : { -60.0f, -40.0f, -20.0f })
        {
            const float y = juce::jmap (db, -78.0f, 0.0f, plot.getBottom(), plot.getY());
            g.setColour (palette::panelEdge.withAlpha (0.3f));
            g.drawHorizontalLine (static_cast<int> (y), plot.getX(), plot.getRight());
        }

        // Spectrum trace
        juce::Path trace;
        juce::Path fillPath;
        const int numPoints = juce::jmax (64, static_cast<int> (plot.getWidth() * 0.5f));
        const double binHz = sampleRate / static_cast<double> (fftSize);

        for (int px = 0; px < numPoints; ++px)
        {
            const float normX = static_cast<float> (px) / static_cast<float> (numPoints - 1);
            const float freq = 25.0f * std::pow (800.0f, normX); // 25 Hz .. 20 kHz
            const int bin = juce::jlimit (1, fftSize / 2 - 1, static_cast<int> (std::round (freq / binHz)));
            const float db = smoothedBins[static_cast<size_t> (bin)];

            const float x = plot.getX() + normX * plot.getWidth();
            const float y = juce::jmap (juce::jlimit (-78.0f, 0.0f, db), -78.0f, 0.0f, plot.getBottom(), plot.getY());

            if (px == 0)
            {
                trace.startNewSubPath (x, y);
                fillPath.startNewSubPath (x, plot.getBottom());
                fillPath.lineTo (x, y);
            }
            else
            {
                trace.lineTo (x, y);
                fillPath.lineTo (x, y);
            }
        }

        fillPath.lineTo (plot.getRight(), plot.getBottom());
        fillPath.closeSubPath();

        juce::ColourGradient fillGrad (palette::amberGlow.withAlpha (0.28f), 0.0f, plot.getY(),
                                       palette::rustAccent.withAlpha (0.02f), 0.0f, plot.getBottom(), false);
        g.setGradientFill (fillGrad);
        g.fillPath (fillPath);

        g.setColour (palette::amberGlow.withAlpha (0.9f));
        g.strokePath (trace, juce::PathStrokeType (1.5f));

        // Subtle CRT scanlines
        g.setColour (juce::Colours::black.withAlpha (0.18f));
        for (int y = static_cast<int> (bounds.getY()); y < static_cast<int> (bounds.getBottom()); y += 3)
            g.drawHorizontalLine (y, bounds.getX(), bounds.getRight());

        // Frame border + label
        g.setColour (palette::panelEdge);
        g.drawRoundedRectangle (bounds.reduced (0.5f), 3.0f, 1.2f);

        g.setColour (palette::inkMuted.withAlpha (0.7f));
        g.setFont (GrungeLookAndFeel::makeStencilFont (9.5f, true));
        g.drawText ("SPEC // FFT", plot.toNearestInt().removeFromTop (12), juce::Justification::topRight);
    }

private:
    static float freqToNormX (float freqHz) noexcept
    {
        return juce::jlimit (0.0f, 1.0f, std::log (freqHz / 25.0f) / std::log (800.0f));
    }

    LockFreeSampleFifo<fftSize>& fifo;
    juce::dsp::FFT fft { fftOrder };
    juce::dsp::WindowingFunction<float> window { fftSize, juce::dsp::WindowingFunction<float>::hann };

    std::array<float, fftSize> ringBuffer {};
    int ringWritePos = 0;
    std::array<float, fftSize * 2> fftData {};
    std::array<float, fftSize / 2> smoothedBins {};
    double sampleRate = 44100.0;
};

// Scrolling Gain Reduction Meter
class GrungeGainReductionMeter : public juce::Component
{
public:
    GrungeGainReductionMeter() { history.fill (0.0f); }

    void pushGainReductionDb (float grDb)
    {
        const float clamped = juce::jlimit (0.0f, 24.0f, grDb);
        currentGrDb = (clamped > currentGrDb) ? (currentGrDb * 0.3f + clamped * 0.7f)
                                              : (currentGrDb * 0.85f + clamped * 0.15f);
        history[static_cast<size_t> (writeIdx)] = currentGrDb;
        writeIdx = (writeIdx + 1) % static_cast<int> (history.size());
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        auto bounds = getLocalBounds().toFloat();
        g.setColour (juce::Colour (0xff0e0e0c));
        g.fillRoundedRectangle (bounds, 3.0f);

        auto plot = bounds.reduced (6.0f, 6.0f);

        // Grid at -6dB, -12dB, -18dB
        for (float db : { 6.0f, 12.0f, 18.0f })
        {
            const float y = juce::jmap (db, 0.0f, 24.0f, plot.getY(), plot.getBottom());
            g.setColour (palette::panelEdge.withAlpha (0.35f));
            g.drawHorizontalLine (static_cast<int> (y), plot.getX(), plot.getRight());
        }

        // Scrolling GR curve hanging down from top (0 dB)
        juce::Path curve;
        juce::Path fill;
        const int n = static_cast<int> (history.size());

        for (int i = 0; i < n; ++i)
        {
            const int idx = (writeIdx + i) % n;
            const float gr = history[static_cast<size_t> (idx)];
            const float x = plot.getX() + (static_cast<float> (i) / static_cast<float> (n - 1)) * plot.getWidth();
            const float y = juce::jmap (gr, 0.0f, 24.0f, plot.getY(), plot.getBottom());

            if (i == 0)
            {
                curve.startNewSubPath (x, y);
                fill.startNewSubPath (x, plot.getY());
                fill.lineTo (x, y);
            }
            else
            {
                curve.lineTo (x, y);
                fill.lineTo (x, y);
            }
        }

        fill.lineTo (plot.getRight(), plot.getY());
        fill.closeSubPath();

        g.setColour (palette::dangerRed.withAlpha (0.28f));
        g.fillPath (fill);
        g.setColour (palette::rustAccent);
        g.strokePath (curve, juce::PathStrokeType (1.8f));

        g.setColour (palette::panelEdge);
        g.drawRoundedRectangle (bounds.reduced (0.5f), 3.0f, 1.2f);

        g.setFont (GrungeLookAndFeel::makeStencilFont (10.0f, true));
        g.setColour (palette::inkMuted);
        g.drawText ("GR", plot.toNearestInt().removeFromBottom (13), juce::Justification::bottomLeft);

        g.setColour (currentGrDb > 0.2f ? palette::amberGlow : palette::inkMuted);
        g.drawText ("-" + juce::String (currentGrDb, 1) + " dB",
                    plot.toNearestInt().removeFromBottom (13), juce::Justification::bottomRight);
    }

private:
    std::array<float, 96> history {};
    int writeIdx = 0;
    float currentGrDb = 0.0f;
};

// Vertical Stereo Segmented LED Meter
class GrungeLevelMeter : public juce::Component
{
public:
    explicit GrungeLevelMeter (juce::String labelText) : label (std::move (labelText)) {}

    void setLevels (float peakL, float peakR)
    {
        const float dbL = juce::jlimit (-60.0f, 3.0f, juce::Decibels::gainToDecibels (peakL, -60.0f));
        const float dbR = juce::jlimit (-60.0f, 3.0f, juce::Decibels::gainToDecibels (peakR, -60.0f));

        smoothL = (dbL > smoothL) ? dbL : (smoothL * 0.86f + dbL * 0.14f);
        smoothR = (dbR > smoothR) ? dbR : (smoothR * 0.86f + dbR * 0.14f);
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        auto bounds = getLocalBounds().toFloat();
        g.setColour (palette::panelDark);
        g.fillRoundedRectangle (bounds, 2.0f);
        g.setColour (palette::panelEdge);
        g.drawRoundedRectangle (bounds.reduced (0.5f), 2.0f, 1.0f);

        auto labelArea = bounds.removeFromBottom (14.0f);
        g.setColour (palette::inkMuted);
        g.setFont (GrungeLookAndFeel::makeStencilFont (9.5f, true));
        g.drawText (label, labelArea.toNearestInt(), juce::Justification::centred);

        auto meterArea = bounds.reduced (4.0f, 4.0f);
        const float gap = 2.0f;
        const float colW = (meterArea.getWidth() - gap) * 0.5f;

        drawColumn (g, { meterArea.getX(), meterArea.getY(), colW, meterArea.getHeight() }, smoothL);
        drawColumn (g, { meterArea.getX() + colW + gap, meterArea.getY(), colW, meterArea.getHeight() }, smoothR);
    }

private:
    static void drawColumn (juce::Graphics& g, juce::Rectangle<float> col, float db)
    {
        constexpr int numSegs = 16;
        const float segGap = 1.5f;
        const float segH = (col.getHeight() - segGap * (numSegs - 1)) / numSegs;
        const float norm = juce::jmap (db, -54.0f, 0.0f, 0.0f, 1.0f);
        const int litSegs = static_cast<int> (std::round (juce::jlimit (0.0f, 1.0f, norm) * numSegs));

        for (int i = 0; i < numSegs; ++i)
        {
            const float y = col.getBottom() - (i + 1) * segH - i * segGap;
            const bool isLit = (i < litSegs);

            juce::Colour colSeg = palette::acidGreen;
            if (i >= numSegs - 2)
                colSeg = palette::dangerRed;
            else if (i >= numSegs - 6)
                colSeg = palette::amberGlow;

            g.setColour (isLit ? colSeg : colSeg.withAlpha (0.12f));
            g.fillRect (col.getX(), y, col.getWidth(), segH);
        }
    }

    juce::String label;
    float smoothL = -60.0f;
    float smoothR = -60.0f;
};

} // namespace grit
