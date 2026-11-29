#pragma once

#include "ZandersDraw.h"

/**
    The Zanders rack look for JUCE's own controls:

      - TextButton: a black push key with a lamp. The lamp is lit while the
        button's toggle state is on; setLamp() picks a round status lamp or
        none instead. Keys come in two sizes: regular (designed 18 px tall)
        and compact (14 px, setCompactKey()); the key helpers give a key's
        legend font and the room its lamp and padding take, so a label can
        be fitted to it.
      - Rotary slider: a knurled knob with a spun-metal cap and a red pointer.
        setDial() makes it a plug-in's main knob: the engraved 0 to 10 scale,
        and under it the slider's name with its position as a percentage.
      - Linear slider: a fader in a groove.
      - Menus, tooltips, text fields and labels being edited, in the theme's
        colours.

    Set it on the editor so every child picks it up. It follows the theme by
    itself; the editor then calls sendLookAndFeelChange() and repaints.
*/
namespace Zanders
{
    class LookAndFeel final : public juce::LookAndFeel_V4,
                              private ThemeManager::Listener
    {
    public:
        enum class Lamp { toggle, status, none };

        static void setLamp (juce::Button& b, Lamp lamp)  { b.getProperties().set (lampKey, (int) lamp); }
        static Lamp getLamp (const juce::Button& b)       { return (Lamp) (int) b.getProperties().getWithDefault (lampKey, 0); }
        static void setDial (juce::Slider& s, bool dial)  { s.getProperties().set (dialKey, dial); }
        static bool hasDial (const juce::Slider& s)       { return s.getProperties()[dialKey]; }

        static void  setCompactKey (juce::Button& b)          { b.getProperties().set (compactKey, true); }
        static bool  isCompactKey (const juce::Button& b)     { return b.getProperties()[compactKey]; }
        /** A key's own scale: its height over the design's 18 px (14 px compact). */
        static float keyScale (bool compact, float heightPx)  { return heightPx / (compact ? 14.0f : 18.0f); }
        static juce::Font keyLegendFont (bool compact, float scale);
        /** The room a key's lamp, gap and padding take. */
        static float keyChrome (bool compact, float scale)    { return (compact ? 15.0f : 30.0f) * scale; }
        /** `label` shortened with an ellipsis until it fits a key `widthPx` wide. */
        static juce::String fitKeyLabel (const juce::String& label, bool compact, float widthPx, float scale);

        LookAndFeel();
        ~LookAndFeel() override;

        /** The face's scale, 1 to 2. */
        void  setUiScale (float newScale) noexcept { uiScale = juce::jmax (0.1f, newScale); }
        float getUiScale() const noexcept          { return uiScale; }

        /** Sets JUCE's colour IDs (menus, text fields, tooltips) from the theme showing now. */
        void applyTheme();

        void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&,
                                   bool highlighted, bool down) override;
        void drawButtonText (juce::Graphics&, juce::TextButton&, bool highlighted, bool down) override;

        void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height, float position,
                               float startAngle, float endAngle, juce::Slider&) override;
        void drawLinearSlider (juce::Graphics&, int x, int y, int width, int height, float sliderPos,
                               float minSliderPos, float maxSliderPos, juce::Slider::SliderStyle, juce::Slider&) override;

        void drawPopupMenuBackground (juce::Graphics&, int width, int height) override;
        juce::Font getPopupMenuFont() override;
        void drawTooltip (juce::Graphics&, const juce::String& text, int width, int height) override;
        juce::Rectangle<int> getTooltipBounds (const juce::String& tipText, juce::Point<int> screenPos,
                                               juce::Rectangle<int> parentArea) override;
        void fillTextEditorBackground (juce::Graphics&, int width, int height, juce::TextEditor&) override;
        void drawTextEditorOutline (juce::Graphics&, int width, int height, juce::TextEditor&) override;
        void drawCornerResizer (juce::Graphics&, int w, int h, bool isMouseOver, bool isMouseDragging) override;

    private:
        void themeChanged() override { applyTheme(); }

        /** Draws a knob of `size` px centred on `centre`, pointing at `angle`. */
        void drawKnob (juce::Graphics&, juce::Point<float> centre, float size, float angle, bool dial);
        /** A main knob's name and value, side by side in its scale's open gap. */
        void drawDialReadout (juce::Graphics&, juce::Point<float> centre, float size,
                              const juce::String& name, float position) const;

        static constexpr const char* lampKey    = "zandersLamp";
        static constexpr const char* dialKey    = "zandersDial";
        static constexpr const char* compactKey = "zandersCompactKey";

        float uiScale = 1.0f;

        Draw::KnobCache knobCache;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LookAndFeel)
    };
}
