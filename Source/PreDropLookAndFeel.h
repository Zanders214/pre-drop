#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "Zanders/ZandersLookAndFeel.h"

/**
    PreDropLookAndFeel: the shared Zanders rack look (keys, knobs, faders,
    menus) with PreDrop's own parts on top:

      - drawRotarySlider: the Amount knob, with the engraved 0 to 10 scale and
        its AMOUNT / NN% readout in the gap at the bottom.
      - Keys in two sizes: regular (18 px) and compact (14 px, the source keys
        under the EFFECTS knobs). A button opts in with setCompactPill(); the
        helpers give the legend font and the room the lamp, gap and padding
        take, so labels can be fitted to the key.

    All metrics are authored at the 360 px reference scale and multiplied by
    uiScale (set by the editor from getWidth() / 360) so the face scales cleanly.
*/
class PreDropLookAndFeel : public Zanders::LookAndFeel
{
public:
    PreDropLookAndFeel() = default;

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle,
                           float rotaryEndAngle, juce::Slider&) override;

    juce::Font keyFont (const juce::Button&, float heightPx) const override;

    static void setCompactPill (juce::Button& b)              { b.getProperties().set (compactPillKey, true); }
    static bool isCompactPill (const juce::Button& b)         { return b.getProperties()[compactPillKey]; }
    static float pillScale (bool compact, float heightPx)     { return heightPx / (compact ? 14.0f : 18.0f); }
    static juce::Font pillFont (bool compact, float scale);
    static float pillChrome (bool compact, float scale)       { return (compact ? 15.0f : 30.0f) * scale; }

    /** `label` shortened with an ellipsis until it fits a pill `widthPx` wide. */
    static juce::String fitPillLabel (const juce::String& label, bool compact, float widthPx, float scale);

private:
    static constexpr const char* compactPillKey = "compactPill";

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PreDropLookAndFeel)
};

/**
    DepthKnobLookAndFeel: the small knobs (the EFFECTS depths and every
    effect's settings): the same knurled knob without the scale.
*/
class DepthKnobLookAndFeel : public Zanders::LookAndFeel
{
public:
    DepthKnobLookAndFeel() = default;

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DepthKnobLookAndFeel)
};
