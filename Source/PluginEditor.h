#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>

#include "PluginProcessor.h"
#include "PreDropLookAndFeel.h"
#include "EffectChips.h"
#include "BuildUpCurve.h"
#include "EffectSlotButton.h"
#include "TrackMatrix.h"
#include "RiserView.h"
#include "EffectView.h"
#include "PresetButton.h"
#include "TrackPanel.h"
#include "Zanders/ZandersThemeSwitch.h"

/**
    PreDropAudioProcessorEditor, in the Zanders Plugins Designs rack look.

    A brushed-metal faceplate (light) or black anodised one (dark), driven by one
    Amount macro: a knurled knob over an engraved scale, four effect LEDs, the
    build-up curve as an LED meter (itself a second handle on Amount), and
    Mix / Output faders. The header's theme switch picks Auto, Light or Dark.
    Everything is drawn natively (no WebView) and scales proportionally from
    the 360 px design.

    The header's MAIN / TRACK pill switches the instance's role. As MAIN, the
    slot under the chips shows the curve, the EFFECTS depth knobs or the TRACKS
    panel; as TRACK it shows the track's link status and effect switches, and
    the knob and chips mirror the main's Amount and depths.
*/
class PreDropAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                    public juce::FileDragAndDropTarget,
                                    private juce::Timer,
                                    private Zanders::ThemeManager::Listener
{
public:
    explicit PreDropAudioProcessorEditor (PreDropAudioProcessor&);
    ~PreDropAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void resized() override;

    // Drop an audio file anywhere on the editor to use it as the riser.
    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void fileDragEnter (const juce::StringArray& files, int x, int y) override;
    void fileDragExit (const juce::StringArray& files) override;
    void filesDropped (const juce::StringArray& files, int x, int y) override;

private:
    void timerCallback() override;
    void themeChanged() override;
    void updateRiserButton();
    void updateHpfButton();
    void fitRiserLabel();
    void paintHeader (juce::Graphics&, float scale) const;
    void paintSliderLabels (juce::Graphics&, float scale) const;
    void paintDepthPanel (juce::Graphics&, float scale) const;

    // Live values repaint only what shows them, not the whole face: a moving
    // Amount the knob (itself), the chips and the curve; Mix and Output their
    // readouts; a depth its chip and, in EFFECTS, the LED and readout under it.
    bool showsDepthPanel() const noexcept;
    void repaintDepth (size_t index);
    void repaintSliderReadout (juce::Rectangle<int> label);

    // The area of an effect's readout that changes with its depth: the LED
    // and its glow, and the value.
    juce::Rectangle<int> depthReadoutChangingArea (size_t index) const;

    // What fills the slot under the chips while this instance is MAIN. An
    // effect's view (RISER, REVERB, DELAY, HIGH-PASS) takes the button row
    // above it too.
    enum class Reveal { curve, effects, tracks, riser, reverb, delay, hpf, drop };
    void setReveal (Reveal newReveal);
    bool showsEffectView() const noexcept;

    // Linking. "Track mode" covers TRACK and RETURN: both follow the main.
    bool isTrackMode() const noexcept;
    bool isReturnMode() const noexcept;
    void showRoleMenu();
    void applyRole();
    float displayedAmount() const;                 // the main's, as a TRACK
    float displayedDepth (const char* depthId) const;

    PreDropAudioProcessor& processorRef;
    // The pills' and buttons' look, and the depth knobs'.
    struct Looks
    {
        PreDropLookAndFeel   pills;
        DepthKnobLookAndFeel knobs;
    };
    Looks looks;

    juce::Slider amountSlider;
    juce::Slider mixSlider;
    juce::Slider trimSlider;
    juce::TextButton effectsButton;
    EffectChips  effectChips;
    BuildUpCurve buildUpCurve;

    // Per-effect depth knobs, revealed by the EFFECTS button. Index order is
    // Reverb, Delay, Riser, High-Pass (matches depthParamIds / depthNames below).
    static constexpr int numDepths = 4;
    std::array<juce::Slider, numDepths> depthSliders;

    // The controls' links to their parameters. The Amount one is dropped while
    // the knob mirrors the main's Amount (as a TRACK).
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    struct Attachments
    {
        std::unique_ptr<SliderAttachment> amount;
        std::unique_ptr<SliderAttachment> mix;
        std::unique_ptr<SliderAttachment> trim;
        std::array<std::unique_ptr<SliderAttachment>, numDepths> depths;
    };
    Attachments attachments;

    // Where the depth panel draws an effect's LED, name and value, under its
    // knob. Laid out with the knobs, so painting never measures the names.
    struct DepthReadout
    {
        juce::Point<float>     led;
        juce::Rectangle<float> name;
        juce::Rectangle<float> value;
    };

    // Painted regions computed by resized() and read back by paint().
    struct Layout
    {
        juce::Rectangle<int> header;
        juce::Rectangle<int> mixLabel;
        juce::Rectangle<int> trimLabel;
        juce::Rectangle<int> reveal;                                 // shared by curve / depth panel
        std::array<DepthReadout, numDepths> depthReadouts;           // used when the panel is open
        int sliderSeparatorY = 0;
    };
    Layout layout;

    Reveal reveal  = Reveal::curve;
    float  uiScale = 1.0f;

    // Cached parameter values so the live repaint only fires on change.
    struct LastValues
    {
        float amount = -1.0f;
        float mix    = -1.0f;
        float trim   = -999.0f;
        std::array<float, numDepths> depths { -1.0f, -1.0f, -1.0f, -1.0f };
    };
    LastValues last;

    // The riser's source pill under its knob in EFFECTS shows the sample in
    // use and opens the RISER view: the sample, its timing and its source.
    struct RiserControl
    {
        explicit RiserControl (PreDropAudioProcessor& p) : view (p) {}

        juce::TextButton button;
        RiserView        view;
        juce::String     shownName { "?" };   // forces the first update
        bool             dragActive = false;
    };
    RiserControl riserUi;

    // The reverb's and delay's source pills, under their knobs in EFFECTS.
    struct SlotButtons
    {
        SlotButtons (PreDropAudioProcessor& p, juce::LookAndFeel& pills)
            : reverb (p, PreDropAudioProcessor::EffectSlot::reverb, pills),
              delay  (p, PreDropAudioProcessor::EffectSlot::delay,  pills) {}

        EffectSlotButton reverb;
        EffectSlotButton delay;
    };
    SlotButtons slotButtons;

    // The REVERB, DELAY and HIGH-PASS views, opened from the pills under their
    // knobs in EFFECTS (the high-pass's shows its slope).
    struct EffectViews
    {
        explicit EffectViews (PreDropAudioProcessor& p)
            : reverb (p, EffectView::Effect::reverb),
              delay  (p, EffectView::Effect::delay),
              hpf    (p, EffectView::Effect::hpf),
              drop   (p, EffectView::Effect::drop) {}

        EffectView       reverb;
        EffectView       delay;
        EffectView       hpf;
        EffectView       drop;         // the downlifter
        juce::TextButton hpfButton;
        juce::TextButton dropButton;   // beside TRACKS and EFFECTS
        juce::String     hpfLabel { "?" };   // forces the first update
    };
    EffectViews effectViews;

    // The MAIN / TRACK pill, the main's TRACKS button and panel, and the panel
    // a TRACK shows instead.
    struct LinkControls
    {
        explicit LinkControls (PreDropAudioProcessor& p) : matrix (p), panel (p) {}

        juce::TextButton roleButton;
        juce::TextButton tracksButton;
        TrackMatrix      matrix;
        TrackPanel       panel;
        int              shownRole = -1;   // forces the first applyRole
    };
    LinkControls link;

    // The faceplate's own parts: the header's preset window (between the
    // wordmark and the theme switch), the theme switch, and the cached plate.
    struct Face
    {
        Face (PreDropAudioProcessor& p, juce::LookAndFeel& keys) : presets (p, keys) {}

        PresetButton              presets;
        Zanders::ThemeSwitch      themeSwitch;
        Zanders::Draw::PlateCache plate;
    };
    Face face;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PreDropAudioProcessorEditor)
};
