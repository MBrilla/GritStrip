#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <array>
#include <cmath>

namespace grit
{

namespace palette
{
    inline const juce::Colour bgSteel       { 0xff1c1b19 };
    inline const juce::Colour panelDark     { 0xff141311 };
    inline const juce::Colour panelEdge     { 0xff3a352f };
    inline const juce::Colour tapeBg        { 0xffc6b68b };
    inline const juce::Colour tapeText      { 0xff191714 };
    inline const juce::Colour inkLight      { 0xffdfd8c8 };
    inline const juce::Colour inkMuted      { 0xff9a9284 };
    inline const juce::Colour rustAccent    { 0xffd96b27 };
    inline const juce::Colour amberGlow     { 0xffe5a93b };
    inline const juce::Colour acidGreen     { 0xffb6c94b };
    inline const juce::Colour dangerRed     { 0xffc93b2b };
    inline const juce::Colour knobBody      { 0xff282623 };
    inline const juce::Colour knobCap       { 0xff1b1a18 };
}

class GrungeLookAndFeel : public juce::LookAndFeel_V4
{
public:
    GrungeLookAndFeel()
    {
        setColour (juce::Slider::textBoxTextColourId, palette::inkLight);
        setColour (juce::Slider::textBoxBackgroundColourId, palette::panelDark);
        setColour (juce::Slider::textBoxOutlineColourId, palette::panelEdge);
        setColour (juce::Label::textColourId, palette::inkLight);
        setColour (juce::ComboBox::backgroundColourId, palette::panelDark);
        setColour (juce::ComboBox::outlineColourId, palette::panelEdge);
        setColour (juce::ComboBox::textColourId, palette::amberGlow);
        setColour (juce::ComboBox::arrowColourId, palette::inkMuted);
        setColour (juce::PopupMenu::backgroundColourId, palette::panelDark);
        setColour (juce::PopupMenu::textColourId, palette::inkLight);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, palette::rustAccent);
        setColour (juce::PopupMenu::highlightedTextColourId, palette::panelDark);
    }

    static juce::Font makeStencilFont (float height, bool bold = true)
    {
        auto opts = juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), height,
                                       bold ? juce::Font::bold : juce::Font::plain);
        return juce::Font (opts);
    }

    static juce::Image generateGrungeBackground (int width, int height)
    {
        juce::Image img (juce::Image::ARGB, juce::jmax (1, width), juce::jmax (1, height), true);
        juce::Graphics g (img);

        // Base dark weathered steel gradient
        juce::ColourGradient baseGrad (juce::Colour (0xff252320), 0.0f, 0.0f,
                                       juce::Colour (0xff151412), 0.0f, static_cast<float> (height), false);
        g.setGradientFill (baseGrad);
        g.fillAll();

        juce::Random rng (42091);

        // Subtle horizontal brushed-metal streaks
        for (int i = 0; i < 240; ++i)
        {
            const float y = rng.nextFloat() * static_cast<float> (height);
            const float x = rng.nextFloat() * static_cast<float> (width);
            const float len = 40.0f + rng.nextFloat() * 260.0f;
            const bool bright = rng.nextBool();
            g.setColour ((bright ? juce::Colours::white : juce::Colours::black)
                             .withAlpha (0.015f + rng.nextFloat() * 0.025f));
            g.drawHorizontalLine (static_cast<int> (y), x, x + len);
        }

        // Grime / rust blotches near edges
        for (int i = 0; i < 48; ++i)
        {
            const float cx = rng.nextFloat() * static_cast<float> (width);
            const float cy = rng.nextFloat() * static_cast<float> (height);
            const float r = 24.0f + rng.nextFloat() * 90.0f;
            const auto tint = (i % 3 == 0) ? juce::Colour (0xff5c3317) : juce::Colour (0xff0b0a09);
            juce::ColourGradient blotch (tint.withAlpha (0.08f), cx, cy,
                                         tint.withAlpha (0.0f), cx + r, cy + r, true);
            g.setGradientFill (blotch);
            g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);
        }

        // Fine diagonal metal scratches
        for (int i = 0; i < 55; ++i)
        {
            const float x1 = rng.nextFloat() * static_cast<float> (width);
            const float y1 = rng.nextFloat() * static_cast<float> (height);
            const float dx = (rng.nextFloat() - 0.5f) * 90.0f;
            const float dy = (rng.nextFloat() - 0.5f) * 45.0f;
            g.setColour (palette::inkLight.withAlpha (0.04f + rng.nextFloat() * 0.05f));
            g.drawLine (x1, y1, x1 + dx, y1 + dy, 0.7f);
        }

        // Fine grain speckles
        for (int i = 0; i < 1800; ++i)
        {
            const float x = rng.nextFloat() * static_cast<float> (width);
            const float y = rng.nextFloat() * static_cast<float> (height);
            const float sz = 1.0f + rng.nextFloat() * 1.5f;
            g.setColour ((rng.nextBool() ? juce::Colours::black : palette::inkMuted)
                             .withAlpha (0.05f + rng.nextFloat() * 0.06f));
            g.fillRect (x, y, sz, sz);
        }

        // Edge vignette
        juce::ColourGradient vig (juce::Colours::transparentBlack,
                                  static_cast<float> (width) * 0.5f,
                                  static_cast<float> (height) * 0.5f,
                                  juce::Colours::black.withAlpha (0.48f),
                                  0.0f, 0.0f, true);
        g.setGradientFill (vig);
        g.fillAll();

        // Corner industrial bolts
        const float margin = 13.0f;
        const std::array<juce::Point<float>, 4> bolts {
            juce::Point<float> (margin, margin),
            juce::Point<float> (static_cast<float> (width) - margin, margin),
            juce::Point<float> (margin, static_cast<float> (height) - margin),
            juce::Point<float> (static_cast<float> (width) - margin, static_cast<float> (height) - margin)
        };

        for (auto pt : bolts)
        {
            const float r = 6.0f;
            g.setColour (juce::Colours::black.withAlpha (0.65f));
            g.fillEllipse (pt.x - r + 1.0f, pt.y - r + 1.0f, r * 2.0f, r * 2.0f);
            g.setColour (juce::Colour (0xff48443d));
            g.fillEllipse (pt.x - r, pt.y - r, r * 2.0f, r * 2.0f);
            g.setColour (juce::Colour (0xff22201d));
            g.drawEllipse (pt.x - r, pt.y - r, r * 2.0f, r * 2.0f, 1.0f);
            g.drawLine (pt.x - 3.5f, pt.y - 2.0f, pt.x + 3.5f, pt.y + 2.0f, 1.6f);
        }

        return img;
    }

    static void drawTapeHeader (juce::Graphics& g, juce::Rectangle<float> bounds,
                                const juce::String& text, float tiltRadians = -0.018f)
    {
        juce::Graphics::ScopedSaveState state (g);
        g.addTransform (juce::AffineTransform::rotation (tiltRadians, bounds.getCentreX(), bounds.getCentreY()));

        // Drop shadow
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.fillRect (bounds.translated (1.5f, 2.0f));

        // Masking tape strip
        juce::ColourGradient tapeGrad (palette::tapeBg.brighter (0.06f), bounds.getX(), bounds.getY(),
                                       palette::tapeBg.darker (0.12f), bounds.getRight(), bounds.getBottom(), false);
        g.setGradientFill (tapeGrad);
        g.fillRect (bounds);

        // Subtle torn-edge highlight
        g.setColour (juce::Colours::white.withAlpha (0.14f));
        g.drawHorizontalLine (static_cast<int> (bounds.getY()), bounds.getX(), bounds.getRight());
        g.setColour (juce::Colours::black.withAlpha (0.25f));
        g.drawRect (bounds, 1.0f);

        g.setColour (palette::tapeText);
        g.setFont (makeStencilFont (12.5f, true));
        g.drawText (text, bounds.toNearestInt(), juce::Justification::centred, false);
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider& slider) override
    {
        const auto bounds = juce::Rectangle<float> (static_cast<float> (x), static_cast<float> (y),
                                                    static_cast<float> (width), static_cast<float> (height)).reduced (4.0f);
        const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const float cx = bounds.getCentreX();
        const float cy = bounds.getCentreY();
        const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

        const auto accent = slider.findColour (juce::Slider::rotarySliderFillColourId, true);
        const auto activeCol = accent.isTransparent() ? palette::rustAccent : accent;

        // Tick marks around outer ring
        const int numTicks = 11;
        for (int i = 0; i < numTicks; ++i)
        {
            const float t = static_cast<float> (i) / static_cast<float> (numTicks - 1);
            const float a = rotaryStartAngle + t * (rotaryEndAngle - rotaryStartAngle) - juce::MathConstants<float>::halfPi;
            const float rOuter = radius;
            const float rInner = radius - ((i % 5 == 0) ? 5.0f : 3.0f);
            g.setColour (palette::inkMuted.withAlpha (0.55f));
            g.drawLine (cx + std::cos (a) * rInner, cy + std::sin (a) * rInner,
                        cx + std::cos (a) * rOuter, cy + std::sin (a) * rOuter, 1.1f);
        }

        const float arcRadius = radius - 5.5f;

        // Track background arc
        juce::Path bgArc;
        bgArc.addCentredArc (cx, cy, arcRadius, arcRadius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
        g.setColour (palette::panelDark);
        g.strokePath (bgArc, juce::PathStrokeType (3.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Active value arc
        juce::Path valArc;
        valArc.addCentredArc (cx, cy, arcRadius, arcRadius, 0.0f, rotaryStartAngle, angle, true);
        g.setColour (slider.isEnabled() ? activeCol : palette::inkMuted.withAlpha (0.35f));
        g.strokePath (valArc, juce::PathStrokeType (3.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Knob body with shadow
        const float knobR = arcRadius - 4.0f;
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.fillEllipse (cx - knobR + 1.5f, cy - knobR + 2.5f, knobR * 2.0f, knobR * 2.0f);

        juce::ColourGradient bodyGrad (palette::knobBody.brighter (0.18f), cx - knobR, cy - knobR,
                                       palette::knobCap.darker (0.2f), cx + knobR, cy + knobR, false);
        g.setGradientFill (bodyGrad);
        g.fillEllipse (cx - knobR, cy - knobR, knobR * 2.0f, knobR * 2.0f);

        // Worn metallic rim
        g.setColour (palette::panelEdge.brighter (0.25f));
        g.drawEllipse (cx - knobR, cy - knobR, knobR * 2.0f, knobR * 2.0f, 1.2f);

        // Inner cap
        const float capR = knobR * 0.72f;
        g.setColour (palette::knobCap);
        g.fillEllipse (cx - capR, cy - capR, capR * 2.0f, capR * 2.0f);

        // Indicator notch
        juce::Path pointer;
        pointer.addRoundedRectangle (-1.6f, -knobR + 2.0f, 3.2f, knobR * 0.55f, 1.2f);
        pointer.applyTransform (juce::AffineTransform::rotation (angle).translated (cx, cy));
        g.setColour (slider.isEnabled() ? palette::inkLight : palette::inkMuted);
        g.fillPath (pointer);
    }

    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& button,
                           bool shouldDrawButtonAsHighlighted, bool /*shouldDrawButtonAsDown*/) override
    {
        auto bounds = button.getLocalBounds().toFloat().reduced (1.0f);
        const bool isBypassed = button.getToggleState();

        g.setColour (palette::panelDark);
        g.fillRoundedRectangle (bounds, 2.0f);
        g.setColour (shouldDrawButtonAsHighlighted ? palette::amberGlow : palette::panelEdge);
        g.drawRoundedRectangle (bounds, 2.0f, 1.0f);

        // Status LED: lit amber/green when active (not bypassed), dim red when bypassed
        const float ledSize = 8.0f;
        const float ledX = bounds.getX() + 7.0f;
        const float ledY = bounds.getCentreY() - ledSize * 0.5f;
        const auto ledCol = isBypassed ? palette::dangerRed.withAlpha (0.45f) : palette::acidGreen;

        if (! isBypassed)
        {
            g.setColour (ledCol.withAlpha (0.28f));
            g.fillEllipse (ledX - 3.0f, ledY - 3.0f, ledSize + 6.0f, ledSize + 6.0f);
        }
        g.setColour (ledCol);
        g.fillEllipse (ledX, ledY, ledSize, ledSize);
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.drawEllipse (ledX, ledY, ledSize, ledSize, 1.0f);

        g.setColour (isBypassed ? palette::inkMuted : palette::inkLight);
        g.setFont (makeStencilFont (10.5f, true));
        g.drawText (isBypassed ? "BYP" : "ON",
                    bounds.withTrimmedLeft (17.0f).toNearestInt(),
                    juce::Justification::centred, false);
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& button,
                               const juce::Colour& /*backgroundColour*/,
                               bool isHighlighted, bool isDown) override
    {
        auto bounds = button.getLocalBounds().toFloat().reduced (0.5f);
        const bool toggled = button.getToggleState();

        auto fill = toggled ? palette::rustAccent : palette::panelDark;
        if (isDown)
            fill = fill.darker (0.25f);
        else if (isHighlighted)
            fill = fill.brighter (0.12f);

        g.setColour (fill);
        g.fillRoundedRectangle (bounds, 2.0f);
        g.setColour (toggled ? palette::amberGlow : palette::panelEdge);
        g.drawRoundedRectangle (bounds, 2.0f, 1.0f);
    }

    juce::Font getTextButtonFont (juce::TextButton&, int) override
    {
        return makeStencilFont (11.5f, true);
    }

    juce::Font getComboBoxFont (juce::ComboBox&) override
    {
        return makeStencilFont (11.5f, true);
    }

    juce::Font getLabelFont (juce::Label& label) override
    {
        return makeStencilFont (label.getFont().getHeight(), true);
    }
};

} // namespace grit
