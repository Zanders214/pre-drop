#include "PreDropLookAndFeel.h"
#include "PreDropTheme.h"

#include <cmath>

using namespace PreDrop;

void PreDropLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                           float sliderPosProportional, float rotaryStartAngle,
                                           float rotaryEndAngle, juce::Slider& slider)
{
    if (! hasDial (slider))
    {
        Zanders::LookAndFeel::drawRotarySlider (g, x, y, width, height, sliderPosProportional,
                                                rotaryStartAngle, rotaryEndAngle, slider);
        return;
    }

    // The design's 172 px footprint: scale, skirt and cap, readout at the bottom.
    const auto  bounds = juce::Rectangle (x, y, width, height).toFloat();
    const float size   = juce::jmin (bounds.getWidth(), bounds.getHeight());
    const float k      = size / 172.0f;
    const auto  centre = bounds.getCentre();
    const float amount = juce::jlimit (0.0f, 1.0f, sliderPosProportional);

    drawKnob (g, centre, size, rotaryStartAngle + (rotaryEndAngle - rotaryStartAngle) * amount, true);

    // AMOUNT and its value, side by side in the scale's open gap.
    const auto& t = Zanders::theme();
    const auto nameFont  = Fonts::sans (11.0f * k, true, 0.22f);
    const auto valueFont = Fonts::mono (10.0f * k);
    const juce::String name ("AMOUNT");
    const auto value = Format::percent (amount);
    const float gap  = 6.0f * k;
    const float nameW  = Zanders::Fonts::width (nameFont, name);
    const float valueW = Zanders::Fonts::width (valueFont, value);
    const float left   = centre.x - (nameW + gap + valueW) * 0.5f;
    const float top    = centre.y - size * 0.5f + 154.0f * k;

    g.setFont (nameFont);
    Zanders::Draw::engravedText (g, name, { left, top, nameW + 2.0f * k, 14.0f * k },
                                 juce::Justification::centredLeft, t.ink, t, uiScale);
    g.setFont (valueFont);
    Zanders::Draw::engravedText (g, value, { left + nameW + gap, top, valueW + 2.0f * k, 14.0f * k },
                                 juce::Justification::centredLeft, t.inkMuted, t, uiScale);
}

juce::Font PreDropLookAndFeel::keyFont (const juce::Button& button, float heightPx) const
{
    const bool compact = isCompactPill (button);
    return pillFont (compact, pillScale (compact, heightPx));
}

juce::Font PreDropLookAndFeel::pillFont (bool compact, float scale)
{
    return compact ? Fonts::sans (9.5f * scale, true, 0.06f)
                   : Fonts::sans (11.0f * scale, true, 0.14f);   // legend-key
}

juce::String PreDropLookAndFeel::fitPillLabel (const juce::String& label, bool compact, float widthPx, float scale)
{
    if (widthPx <= 0.0f)
        return label;   // not laid out yet

    return Zanders::Fonts::fitted (pillFont (compact, scale), label, widthPx - pillChrome (compact, scale));
}
