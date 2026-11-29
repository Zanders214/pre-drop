#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>

#include "PreDropTheme.h"
#include "Zanders/ZandersDraw.h"
#include "PreDropVisualModel.h"

/**
    The build-up curve, as an LED meter (Zanders Plugins Designs).

    Thirty columns of LED segments, each as tall as the build-up energy at its
    position, lit up to the current Amount (green, then amber past 60%, red
    past 85%); the unlit ones stay faintly visible, so the curve always shows.
    Above it BUILD-UP and the TENSION NN% readout; below, the 0/25/50/75/100
    axis. Horizontal drag/click is a second handle on the same
    Amount parameter, so the curve both displays and edits the macro.
*/
class BuildUpCurve : public juce::Component
{
public:
    BuildUpCurve (juce::AudioProcessorValueTreeState& state, juce::String amountParamId)
        : apvts (state), paramId (std::move (amountParamId))
    {
        amountValue = apvts.getRawParameterValue (paramId);
        amountParam = apvts.getParameter (paramId);
        setMouseCursor (juce::MouseCursor::LeftRightResizeCursor);
    }

    void setUiScale (float s) noexcept { uiScale = juce::jmax (0.1f, s); }

    void paint (juce::Graphics& g) override
    {
        using namespace PreDrop;

        const auto& t = Zanders::theme();
        const float a = amountValue != nullptr ? amountValue->load() : 0.0f;
        const float s = uiScale;
        auto b = getLocalBounds().toFloat();

        // --- label row ------------------------------------------------------
        const auto labelRow = b.removeFromTop (14.0f * s);
        g.setFont (Fonts::sans (11.0f * s, true, 0.16f));   // legend-section
        Zanders::Draw::engravedText (g, "BUILD-UP", labelRow, juce::Justification::centredLeft, t.ink.regular, t, s);
        g.setFont (Fonts::mono (10.0f * s));                // readout
        Zanders::Draw::engravedText (g, "TENSION " + Format::percent (PreDropVisualModel::energyAt (a)),
                                     labelRow, juce::Justification::centredRight, t.ink.muted, t, s);

        // --- the meter window -------------------------------------------------
        b.removeFromTop (6.0f * s);
        const auto window = b.removeFromTop (76.0f * s);
        Zanders::Draw::recess (g, window, 4.0f * s, t.cut.meterWindow, t, s, Zanders::Draw::CutStyle::meter);

        // 30 columns of LED segments, as tall as the curve at their position,
        // lit up to the current Amount; the unlit ones still show the scale.
        const auto  cols    = columnsRect();
        const int   N       = 30;
        const float gap     = 2.0f * s;
        const float colW    = (cols.getWidth() - gap * (float) (N - 1)) / (float) N;
        const float segH    = 3.0f * s;
        const float segStep = 5.0f * s;

        for (int i = 0; i < N; ++i)
        {
            const float x      = (float) i / (float) (N - 1);
            const float height = cols.getHeight() * (6.0f + PreDropVisualModel::energyAt (x) * 94.0f) / 100.0f;
            const float cx     = cols.getX() + (float) i * (colW + gap);
            const bool  lit    = x <= a + 1.0e-6f;

            juce::Colour colour;
            if (x < 0.6f)       colour = lit ? t.meter.low  : t.meter.lowOff;
            else if (x < 0.85f) colour = lit ? t.meter.mid  : t.meter.midOff;
            else                colour = lit ? t.meter.high : t.meter.highOff;

            const int segments = juce::jmax (1, (int) std::floor ((height + segStep - segH) / segStep));
            juce::RectangleList<float> column;
            for (int k = 0; k < segments; ++k)
                column.addWithoutMerging ({ cx, cols.getBottom() - segH - (float) k * segStep, colW, segH });

            if (lit)
            {
                // A 2 px glow in the LED's own colour.
                g.setColour (colour.withAlpha (0.3f));
                g.fillRect (column.getBounds().expanded (1.5f * s));
            }
            g.setColour (colour);
            g.fillRectList (column);
        }

        // --- axis labels (space-between) -----------------------------------
        b.removeFromTop (4.0f * s);
        const auto axisRow = b.removeFromTop (12.0f * s);
        g.setFont (Fonts::mono (9.0f * s));   // readout-small
        constexpr std::array<const char*, 5> labels { "0", "25", "50", "75", "100" };
        const float labelW = 30.0f * s;
        for (int k = 0; k < 5; ++k)
        {
            const float anchor = axisRow.getX() + (float) k / 4.0f * axisRow.getWidth();
            auto just = juce::Justification::centred;
            float lx = anchor - labelW * 0.5f;
            if (k == 0) { just = juce::Justification::centredLeft;  lx = axisRow.getX(); }
            if (k == 4) { just = juce::Justification::centredRight; lx = axisRow.getRight() - labelW; }
            Zanders::Draw::engravedText (g, labels[(size_t) k], juce::Rectangle (lx, axisRow.getY(), labelW, axisRow.getHeight()),
                                         just, t.ink.muted, t, s);
        }
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        if (amountParam != nullptr) amountParam->beginChangeGesture();
        setAmountFromMouse (e);
    }

    void mouseDrag (const juce::MouseEvent& e) override { setAmountFromMouse (e); }

    void mouseUp (const juce::MouseEvent&) override
    {
        if (amountParam != nullptr) amountParam->endChangeGesture();
    }

private:
    /** Where the meter's columns are: inside the window, under the label row. */
    juce::Rectangle<float> columnsRect() const
    {
        const float s = uiScale;
        return getLocalBounds().toFloat()
                   .withTrimmedTop (20.0f * s).withHeight (76.0f * s)
                   .withTrimmedLeft (8.0f * s).withTrimmedRight (8.0f * s)
                   .withTrimmedTop (7.0f * s).withTrimmedBottom (6.0f * s);
    }

    void setAmountFromMouse (const juce::MouseEvent& e)
    {
        if (amountParam == nullptr) return;
        const auto rect = columnsRect();
        if (rect.getWidth() <= 0.0f) return;
        const float norm = juce::jlimit (0.0f, 1.0f, ((float) e.position.x - rect.getX()) / rect.getWidth());
        amountParam->setValueNotifyingHost (norm);
        repaint();
    }

    juce::AudioProcessorValueTreeState& apvts;
    juce::String                        paramId;
    std::atomic<float>*                 amountValue = nullptr;
    juce::RangedAudioParameter*         amountParam = nullptr;
    float                               uiScale = 1.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BuildUpCurve)
};
