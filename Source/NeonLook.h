#pragma once
#include <JuceHeader.h>

// Botones con brillo rojo neón y perillas metálicas.
class NeonLook : public juce::LookAndFeel_V4
{
public:
    void drawButtonBackground(juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down) override
    {
        const auto r = b.getLocalBounds().toFloat().reduced(2.0f);
        const bool on = b.getToggleState() || down;
        g.setGradientFill({ juce::Colour(on ? 0xffff2a36 : over ? 0xff3a1418 : 0xff24242a), 0, r.getY(),
                            juce::Colour(on ? 0xff7a0710 : 0xff0d0d10), 0, r.getBottom(), false });
        g.fillRoundedRectangle(r, 6);
        g.setColour(juce::Colour(0xffff1f2d).withAlpha(on || over ? 0.45f : 0.18f));
        g.drawRoundedRectangle(r.expanded(1), 7, 2.5f);
        g.setColour(juce::Colour(0xffff3b46));
        g.drawRoundedRectangle(r, 6, 1.0f);
    }
    void drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h, float pos,
                          float from, float to, juce::Slider&) override
    {
        const auto c = juce::Rectangle<int>(x, y, w, h).toFloat().getCentre();
        const float radius = (float) juce::jmin(w, h) * 0.5f - 6.0f, angle = from + pos * (to - from);
        juce::Path arc;
        arc.addCentredArc(c.x, c.y, radius + 3, radius + 3, 0, from, angle, true);
        g.setColour(juce::Colour(0xffff1f2d));
        g.strokePath(arc, juce::PathStrokeType(3.5f));
        g.setGradientFill({ juce::Colour(0xffb9bcc2), c.x - radius, c.y - radius,
                            juce::Colour(0xff1a1a1e), c.x + radius * 0.6f, c.y + radius * 0.6f, false });
        g.fillEllipse(c.x - radius + 3, c.y - radius + 3, (radius - 3) * 2, (radius - 3) * 2);
        g.setColour(juce::Colours::white);
        g.drawLine({ c, c.getPointOnCircumference(radius - 5, angle) }, 2.5f);
    }
};
