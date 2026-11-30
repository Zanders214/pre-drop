#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <cmath>

#include "Zanders/ZandersTheme.h"

/**
    PreDrop's names for the Zanders Plugins Designs tokens (see Zanders/):
    what each colour means in PreDrop, read from the theme showing now (light
    or dark), plus the font helpers and value formatters.
*/
namespace PreDrop
{
    namespace Palette
    {
        inline const Zanders::Theme& t() { return Zanders::theme(); }

        // Engraved on the plate
        inline juce::Colour textStrong() { return t().ink.regular; }
        inline juce::Colour textMid()    { return t().ink.regular; }
        inline juce::Colour textDim()    { return t().ink.muted; }
        inline juce::Colour textDimmer() { return t().ink.muted; }
        inline juce::Colour textFaint()  { return t().ink.muted; }
        inline juce::Colour warning()    { return t().ink.warn; }
        inline juce::Colour hairline()   { return t().plate.groove; }

        // The plate, for overlays
        inline juce::Colour panelTop()    { return t().plate.top; }
        inline juce::Colour panelBottom() { return t().plate.bottom; }

        // Focus and selection
        inline juce::Colour badge() { return t().led.amber; }

        // One LED colour per effect, kept everywhere
        inline juce::Colour hpf()    { return t().led.green; }
        inline juce::Colour reverb() { return t().led.blue; }
        inline juce::Colour delay()  { return t().led.red; }
        inline juce::Colour riser()  { return t().led.amber; }
    }

    /** Legends (a condensed sans) and readouts (a mono); see Zanders::Fonts. */
    namespace Fonts
    {
        inline juce::Font sans (float height, bool bold = false, float letterSpacingEm = 0.0f)
        {
            return Zanders::Fonts::legend (height, bold, letterSpacingEm);
        }

        inline juce::Font mono (float height, float letterSpacingEm = 0.0f)
        {
            return Zanders::Fonts::readout (height, letterSpacingEm);
        }
    }

    namespace Format
    {
        /** Cutoff: ">= 1 kHz" as "X.XX kHz", otherwise "NNN Hz". */
        inline juce::String hertz (float hz)
        {
            if (hz >= 1000.0f)
                return juce::String (hz / 1000.0f, 2) + " kHz";
            return juce::String (juce::roundToInt (hz)) + " Hz";
        }

        /** Progress 0..1 as an integer percentage, e.g. "73%". */
        inline juce::String percent (float x)
        {
            return juce::String (juce::roundToInt (x * 100.0f)) + "%";
        }
    }
}
