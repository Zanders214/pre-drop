#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <array>
#include <functional>

#include "PreDropTheme.h"
#include "Zanders/ZandersDraw.h"
#include "PreDropVisualModel.h"

/**
    The four effect LEDs (HPF / REV / DLY / RIS), an LED strip in the Zanders
    design system.

    Each cell has an LED whose brightness tracks the effect's intensity, the
    effect's name, and a live value (HPF cutoff; reverb / delay / riser
    intensity, i.e. Amount x that effect's depth, as a percentage). An LED is
    off until its effect is engaged (Amount and its depth above 0).

    Read-only: it reflects Amount and the depths via PreDropVisualModel and never
    writes a parameter, so the editor just feeds it the current values.
*/
class EffectChips : public juce::Component
{
public:
    EffectChips() { setInterceptsMouseClicks (false, false); }

    enum class Effect { hpf, reverb, delay, riser };

    void setAmountSource (std::function<float()> source) { getAmount = std::move (source); }

    /** Optional per effect; an effect without a source shows the default depth. */
    void setDepthSource (Effect effect, std::function<float()> source)
    {
        getDepth[(size_t) effect] = std::move (source);
    }
    void setUiScale (float s) noexcept { uiScale = juce::jmax (0.1f, s); }

    void paint (juce::Graphics& g) override
    {
        const float a = getAmount ? getAmount() : 0.0f;
        const auto depth = [this] (Effect e)
        {
            const auto& source = getDepth[(size_t) e];
            return source ? source() : defaultDepth;
        };
        const float s = uiScale;
        const auto  bounds = getLocalBounds().toFloat();

        using namespace PreDrop;

        struct Chip
        {
            juce::String  abbrev;
            juce::Colour  colour;
            float         glow;     // dot intensity 0..1
            bool          engaged;  // full vs dim
            juce::String  value;
        };

        using M = PreDropVisualModel;
        const auto chipFor = [&] (const char* abbrev, juce::Colour colour, Effect e)
        {
            const float d = depth (e);
            const auto value = e == Effect::hpf ? Format::hertz (M::cutoffHz (a, d))
                                                : Format::percent (M::intensity (a, d));
            return Chip { abbrev, colour, M::intensity (a, d), M::engaged (a, d), value };
        };

        const auto& t = Zanders::theme();
        const std::array<Chip, 4> chips
        {{
            chipFor ("HPF", Palette::hpf(),    Effect::hpf),
            chipFor ("REV", Palette::reverb(), Effect::reverb),
            chipFor ("DLY", Palette::delay(),  Effect::delay),
            chipFor ("RIS", Palette::riser(),  Effect::riser),
        }};

        // An LED strip: engraved lines above and below, and between the cells.
        const auto  n     = (int) chips.size();
        const float line  = Zanders::Draw::hairline (s);
        const float cellW = bounds.getWidth() / (float) n;
        Zanders::Draw::engravedLineH (g, bounds.getX(), bounds.getRight(), bounds.getY(), t, s);
        Zanders::Draw::engravedLineH (g, bounds.getX(), bounds.getRight(), bounds.getBottom() - 2.0f * line, t, s);
        for (int i = 1; i < n; ++i)
            Zanders::Draw::engravedLineV (g, bounds.getX() + cellW * (float) i - line, bounds.getY() + 2.0f * line,
                                          bounds.getBottom() - 2.0f * line, t, s);

        const auto nameFont  = Fonts::sans (12.0f * s, true, 0.08f);   // legend-led
        const auto valueFont = Fonts::mono (9.0f * s);                 // readout-small
        const float pad = 8.0f * s;
        const float led = 10.0f * s;

        for (int i = 0; i < n; ++i)
        {
            const auto& chip = chips[(size_t) i];
            const juce::Rectangle cell (bounds.getX() + (float) i * cellW, bounds.getY(), cellW, bounds.getHeight());

            // Brightness shows how hard the effect is working; off when it isn't engaged.
            const float level = chip.engaged ? juce::jmin (1.0f, 0.2f + 1.6f * chip.glow) : 0.0f;
            Zanders::Draw::led (g, { cell.getX() + pad + led * 0.5f, cell.getCentreY() }, led, chip.colour, level, t, s);

            const float textX = cell.getX() + pad + led + 8.0f * s;
            const juce::Rectangle text (textX, cell.getCentreY() - 12.0f * s, cell.getRight() - textX - 4.0f * s, 24.0f * s);

            g.setFont (nameFont);
            Zanders::Draw::engravedText (g, chip.abbrev, text.withHeight (12.0f * s), juce::Justification::centredLeft,
                                         t.ink.regular, t, s);
            g.setFont (valueFont);
            g.setColour (t.ink.muted);
            g.drawText (chip.value, text.withTrimmedTop (13.0f * s), juce::Justification::centredLeft, false);
        }
    }

private:
    static constexpr float defaultDepth = 0.5f;   // matches the depth parameters' default

    std::function<float()> getAmount;
    std::array<std::function<float()>, 4> getDepth;
    float uiScale = 1.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EffectChips)
};
