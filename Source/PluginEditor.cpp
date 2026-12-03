#include "PluginEditor.h"
#include "PreDropTheme.h"
#include "PreDropVisualModel.h"

#include <array>
#include <cmath>
#include <utility>

using namespace PreDrop;

namespace
{
    constexpr float kDesignWidth  = 360.0f;
    constexpr float kDesignHeight = 540.0f;
    constexpr float kPanelPad     = 26.0f;

    // Pro Tools won't make a plug-in window narrower than its own header (about
    // 453 pt), so a narrower editor sits between grey bands. As an AAX the
    // editor therefore opens, and stays, at least this wide; everywhere else
    // the design size is the least it goes.
    constexpr float kProToolsLeastWidth = 456.0f;

    float leastScale (juce::AudioProcessor::WrapperType wrapper)
    {
        return wrapper == juce::AudioProcessor::wrapperType_AAX ? kProToolsLeastWidth / kDesignWidth : 1.0f;
    }

    // The wordmark style (bold, 0.04 em), at 16 px rather than the design's 17.
    juce::Font wordmarkFont (float s) { return Fonts::sans (16.0f * s, true, 0.04f); }

    float paramValue (const PreDropAudioProcessor& p, const char* id) { return p.getState().getRawParameterValue (id)->load(); }

    // The DOWNLIFTER key's lamp is lit while there is one; the key is dimmed while there isn't.
    void showDownlifterState (juce::TextButton& button, const PreDropAudioProcessor& p)
    {
        const bool on = paramValue (p, EffectSettings::specs[(size_t) EffectSettings::Id::dropOn].id) >= 0.5f;
        if (const float alpha = on ? 1.0f : 0.45f; ! juce::exactlyEqual (alpha, button.getAlpha()))
            button.setAlpha (alpha);
        if (on != button.getToggleState())
            button.setToggleState (on, juce::dontSendNotification);
    }

    // Per-effect depth knobs, in display order. IDs match PluginProcessor's
    // ParamID namespace; colours match the effect LEDs.
    constexpr std::array<const char*, 4> depthParamIds { "reverbDepth", "delayDepth", "riserDepth", "hpfDepth" };
    constexpr std::array<const char*, 4> depthNames    { "REVERB", "DELAY", "RISER", "HIGH-PASS" };
    // The depth panel's legends: an LED (6 px, 4 px from its name) and the
    // name over the value readout.
    constexpr float kDepthLed       = 6.0f;
    constexpr float kDepthLedGap    = 4.0f;
    constexpr float valueFontHeight = 10.0f;
    juce::Font depthNameFont (float s) { return Fonts::sans (11.0f * s, true, 0.12f); }

    juce::Colour depthColour (int i)
    {
        using namespace PreDrop::Palette;
        const std::array<juce::Colour, 4> cols { reverb(), delay(), riser(), hpf() };
        return cols[(size_t) juce::jlimit (0, 3, i)];
    }
}

PreDropAudioProcessorEditor::PreDropAudioProcessorEditor (PreDropAudioProcessor& p)
    : AudioProcessorEditor (&p),
      processorRef (p),
      buildUpCurve (p.getState(), "amount"),
      riserUi (p),
      slotButtons (p, looks.pills),
      effectViews (p),
      link (p),
      face (p, looks.pills)
{
    // Every child without a look of its own (text fields, menus, tooltips)
    // takes the editor's, which follows the theme.
    setLookAndFeel (&looks.pills);

    // --- Amount knob ---------------------------------------------------------
    amountSlider.setSliderStyle (juce::Slider::RotaryVerticalDrag);
    // 270 degree sweep from 7:30 to 4:30. JUCE wants non-negative angles, so
    // -135..135 degrees is written as the identical 225..495.
    amountSlider.setRotaryParameters (juce::degreesToRadians (225.0f),
                                      juce::degreesToRadians (495.0f), true);
    amountSlider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    amountSlider.setMouseDragSensitivity (220);   // ~220 px of travel for full range
    const float defaultAmount = p.getState().getParameterRange ("amount")
                                    .convertFrom0to1 (p.getState().getParameter ("amount")->getDefaultValue());
    amountSlider.setDoubleClickReturnValue (true, defaultAmount);
    amountSlider.setLookAndFeel (&looks.pills);
    Zanders::LookAndFeel::setDial (amountSlider, true);
    amountSlider.setName ("Amount");   // the dial's readout: AMOUNT NN%
    addAndMakeVisible (amountSlider);

    // --- Mix / Output sliders ------------------------------------------------
    for (auto* sl : { &mixSlider, &trimSlider })
    {
        sl->setSliderStyle (juce::Slider::LinearHorizontal);
        sl->setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        sl->setLookAndFeel (&looks.pills);
        addAndMakeVisible (*sl);
    }

    // --- Per-effect depth knobs (hidden until the EFFECTS button is pressed) --
    for (int i = 0; i < numDepths; ++i)
    {
        const auto idx = (size_t) i;
        auto& sl = depthSliders[idx];
        sl.setSliderStyle (juce::Slider::RotaryVerticalDrag);
        sl.setRotaryParameters (juce::degreesToRadians (225.0f),
                                juce::degreesToRadians (495.0f), true);
        sl.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        sl.setColour (juce::Slider::rotarySliderFillColourId, depthColour (i));
        sl.setLookAndFeel (&looks.knobs);
        const float def = p.getState().getParameterRange (depthParamIds[idx])
                              .convertFrom0to1 (p.getState().getParameter (depthParamIds[idx])->getDefaultValue());
        sl.setDoubleClickReturnValue (true, def);
        sl.onValueChange = [this, idx] { repaintDepth (idx); };
        addChildComponent (sl);   // added but not visible until the panel opens
        attachments.depths[idx] = std::make_unique<SliderAttachment> (p.getState(), depthParamIds[idx], sl);
    }

    // --- EFFECTS reveal toggle -----------------------------------------------
    effectsButton.setButtonText ("EFFECTS");
    effectsButton.setClickingTogglesState (true);
    effectsButton.setLookAndFeel (&looks.pills);
    effectsButton.onClick = [this] { setReveal (effectsButton.getToggleState() ? Reveal::effects : Reveal::curve); };
    addAndMakeVisible (effectsButton);

    // The engaged pill's glow extends past the button, so let it paint outside
    // its bounds; the editor repaints whenever a glow switches on or off.
    effectsButton.setPaintingIsUnclipped (true);

    // --- RISER sample pill and view ------------------------------------------
    // The riser's source (noise or a sample) sits under the RISER knob in the
    // EFFECTS panel, like the reverb's and delay's sources under theirs; it
    // opens the RISER view, whose BACK returns to EFFECTS.
    riserUi.button.setLookAndFeel (&looks.pills);
    PreDropLookAndFeel::setCompactKey (riserUi.button);
    riserUi.button.setComponentID ("riserSource");
    riserUi.button.setPaintingIsUnclipped (true);
    riserUi.button.onClick = [this] { setReveal (Reveal::riser); };
    addChildComponent (riserUi.button);   // shown with the EFFECTS panel
    riserUi.view.setOnBack ([this] { setReveal (Reveal::effects); });
    addChildComponent (riserUi.view);
    updateRiserButton();

    // --- Linking: TRACKS reveal toggle, MAIN / TRACK pill, the two panels -----
    link.tracksButton.setButtonText ("TRACKS");
    link.tracksButton.setClickingTogglesState (true);
    link.tracksButton.setLookAndFeel (&looks.pills);
    link.tracksButton.setPaintingIsUnclipped (true);
    link.tracksButton.setTooltip ("Choose which linked tracks get the high-pass, reverb and delay.");
    link.tracksButton.onClick = [this] { setReveal (link.tracksButton.getToggleState() ? Reveal::tracks : Reveal::curve); };
    addAndMakeVisible (link.tracksButton);

    link.roleButton.setLookAndFeel (&looks.pills);
    Zanders::LookAndFeel::setLamp (link.roleButton, Zanders::LookAndFeel::Lamp::status);
    link.roleButton.setPaintingIsUnclipped (true);
    link.roleButton.setTooltip ("What this PreDrop does: MAIN on your master, TRACK on a track, RETURN on a return track. Click to choose.");
    link.roleButton.onClick = [this] { showRoleMenu(); };
    addAndMakeVisible (link.roleButton);
    addAndMakeVisible (face.presets);

    // The theme switch: Auto (the computer's setting), Light or Dark, shared by
    // every Zanders plug-in. Another one may have changed it since we last looked.
    face.themeSwitch.setComponentID ("theme");
    addAndMakeVisible (face.themeSwitch);
    Zanders::ThemeManager::get().reloadSavedMode();
    Zanders::ThemeManager::get().addListener (this);

    addChildComponent (link.matrix);
    addChildComponent (link.panel);
    addChildComponent (slotButtons.reverb);   // shown with the EFFECTS panel
    addChildComponent (slotButtons.delay);

    // --- The REVERB, DELAY and HIGH-PASS views -------------------------------
    // Their pills under the knobs in EFFECTS open them (the reverb's and
    // delay's still show their source); each view's BACK returns to EFFECTS.
    slotButtons.reverb.setOnOpen ([this] { setReveal (Reveal::reverb); });
    slotButtons.delay.setOnOpen  ([this] { setReveal (Reveal::delay); });
    effectViews.hpfButton.setLookAndFeel (&looks.pills);
    PreDropLookAndFeel::setCompactKey (effectViews.hpfButton);
    effectViews.hpfButton.setComponentID ("hpfSource");
    effectViews.hpfButton.setPaintingIsUnclipped (true);
    effectViews.hpfButton.setTooltip ("The high-pass's slope and resonance. Click for its settings.");
    effectViews.hpfButton.onClick = [this] { setReveal (Reveal::hpf); };
    addChildComponent (effectViews.hpfButton);   // shown with the EFFECTS panel
    for (auto* view : { &effectViews.reverb, &effectViews.delay, &effectViews.hpf })
    {
        view->setOnBack ([this] { setReveal (Reveal::effects); });
        addChildComponent (*view);
    }
    updateHpfButton();

    // --- The DOWNLIFTER button and view --------------------------------------
    // What plays after the drop: its button sits beside TRACKS and EFFECTS,
    // and its view's BACK returns to the curve.
    effectViews.dropButton.setButtonText ("DOWNLIFTER");
    effectViews.dropButton.setLookAndFeel (&looks.pills);
    effectViews.dropButton.setComponentID ("downlifter");
    effectViews.dropButton.setTooltip ("After the drop (Amount falling from a build-up within a beat), the riser "
                                       "falls and the reverb and delay ring out (lit while it's on). Click for its settings.");
    effectViews.dropButton.onClick = [this] { setReveal (Reveal::drop); };
    addAndMakeVisible (effectViews.dropButton);
    showDownlifterState (effectViews.dropButton, processorRef);
    effectViews.drop.setOnBack ([this] { setReveal (Reveal::curve); });
    addChildComponent (effectViews.drop);

    // --- Indicators (a TRACK shows what the main is driving it with) ----------
    effectChips.setAmountSource ([this] { return displayedAmount(); });
    using Effect = EffectChips::Effect;
    for (const auto& [effect, id] : { std::pair { Effect::hpf,    "hpfDepth" },
                                      std::pair { Effect::reverb, "reverbDepth" },
                                      std::pair { Effect::delay,  "delayDepth" },
                                      std::pair { Effect::riser,  "riserDepth" } })
        effectChips.setDepthSource (effect, [this, depthId = id] { return displayedDepth (depthId); });
    addAndMakeVisible (effectChips);
    addAndMakeVisible (buildUpCurve);

    attachments.amount = std::make_unique<SliderAttachment> (p.getState(), "amount", amountSlider);
    attachments.mix    = std::make_unique<SliderAttachment> (p.getState(), "mix", mixSlider);
    attachments.trim   = std::make_unique<SliderAttachment> (p.getState(), "outputTrim", trimSlider);

    // The MIX/OUTPUT readouts are painted by the editor (above the tracks), so
    // repaint them on value change to keep them in lock-step with the thumbs
    // during a drag rather than trailing by up to one timer tick.
    mixSlider.onValueChange  = [this] { repaintSliderReadout (layout.mixLabel); };
    trimSlider.onValueChange = [this] { repaintSliderReadout (layout.trimLabel); };

    // paint() covers the whole editor (the plate's edge colour behind its
    // corners), so nothing behind it needs painting.
    setOpaque (true);

    setResizable (true, true);
    if (auto* constrainer = getConstrainer())
        constrainer->setFixedAspectRatio ((double) kDesignWidth / (double) kDesignHeight);
    const float least = leastScale (p.wrapperType);
    const int leastWidth  = juce::roundToInt (kDesignWidth  * least);
    const int leastHeight = juce::roundToInt (kDesignHeight * least);
    setResizeLimits (leastWidth, leastHeight,
                     (int) (kDesignWidth * 2.0f), (int) (kDesignHeight * 2.0f));

    setSize (leastWidth, leastHeight);
    applyRole();
    startTimerHz (30);
}

PreDropAudioProcessorEditor::~PreDropAudioProcessorEditor()
{
    stopTimer();
    if (auto* themes = Zanders::ThemeManager::getInstanceWithoutCreating())
        themes->removeListener (this);
    processorRef.getEffectPlugins().closeWindows();   // plug-in windows close with PreDrop's
    amountSlider.setLookAndFeel (nullptr);
    mixSlider.setLookAndFeel (nullptr);
    trimSlider.setLookAndFeel (nullptr);
    effectsButton.setLookAndFeel (nullptr);
    riserUi.button.setLookAndFeel (nullptr);
    effectViews.hpfButton.setLookAndFeel (nullptr);
    effectViews.dropButton.setLookAndFeel (nullptr);
    link.tracksButton.setLookAndFeel (nullptr);
    link.roleButton.setLookAndFeel (nullptr);
    for (auto& sl : depthSliders)
        sl.setLookAndFeel (nullptr);
    setLookAndFeel (nullptr);
}

void PreDropAudioProcessorEditor::themeChanged()
{
    looks.pills.applyTheme();
    looks.knobs.applyTheme();
    sendLookAndFeelChange();   // children re-read their colours, and everything repaints
}

void PreDropAudioProcessorEditor::setReveal (Reveal newReveal)
{
    reveal = newReveal;

    // The curve, the depth knobs and the TRACKS panel share one slot; a TRACK
    // shows its own panel there instead. The chips stay live throughout.
    const bool main = ! isTrackMode();
    buildUpCurve.setVisible (main && reveal == Reveal::curve);
    for (auto& sl : depthSliders)
        sl.setVisible (main && reveal == Reveal::effects);
    slotButtons.reverb.setVisible (main && reveal == Reveal::effects);
    slotButtons.delay.setVisible (main && reveal == Reveal::effects);
    riserUi.button.setVisible (main && reveal == Reveal::effects);
    effectViews.hpfButton.setVisible (main && reveal == Reveal::effects);
    riserUi.view.setVisible (main && reveal == Reveal::riser);
    effectViews.reverb.setVisible (main && reveal == Reveal::reverb);
    effectViews.delay.setVisible (main && reveal == Reveal::delay);
    effectViews.hpf.setVisible (main && reveal == Reveal::hpf);
    effectViews.drop.setVisible (main && reveal == Reveal::drop);
    link.matrix.setVisible (main && reveal == Reveal::tracks);

    // An effect's view covers the TRACKS / EFFECTS row (it has its own BACK).
    effectsButton.setVisible (main && ! showsEffectView());
    link.tracksButton.setVisible (main && ! showsEffectView());
    effectViews.dropButton.setVisible (main && ! showsEffectView());
    if (riserUi.view.isVisible())
        riserUi.view.refresh();
    for (auto* view : { &effectViews.reverb, &effectViews.delay, &effectViews.hpf, &effectViews.drop })
        if (view->isVisible())
            view->refresh();

    effectsButton.setToggleState (reveal == Reveal::effects, juce::dontSendNotification);
    link.tracksButton.setToggleState (reveal == Reveal::tracks, juce::dontSendNotification);

    resized();
    repaint();
}

bool PreDropAudioProcessorEditor::showsEffectView() const noexcept
{
    return reveal == Reveal::riser || reveal == Reveal::reverb || reveal == Reveal::delay || reveal == Reveal::hpf
        || reveal == Reveal::drop;
}

bool PreDropAudioProcessorEditor::isTrackMode() const noexcept
{
    return processorRef.getLink().followsMain();
}

bool PreDropAudioProcessorEditor::isReturnMode() const noexcept
{
    return processorRef.getLink().getRole() == PreDropAudioProcessor::Role::returnTrack;
}

void PreDropAudioProcessorEditor::showRoleMenu()
{
    using Role = PreDropAudioProcessor::Role;
    const auto current = processorRef.getLink().getRole();

    // Item ids are the role + 1 (0 means the menu was dismissed).
    juce::PopupMenu menu;
    menu.addSectionHeader ("This PreDrop is the...");
    menu.addItem (1 + (int) Role::main,        "MAIN: on your master. Amount knob, riser, track list",          true, current == Role::main);
    menu.addItem (1 + (int) Role::track,       "TRACK: on a track. Its own high-pass, reverb and delay levels", true, current == Role::track);
    menu.addItem (1 + (int) Role::returnTrack, "RETURN: on a return track. Reverb and delay for its sends",     true, current == Role::returnTrack);

    Zanders::LookAndFeel::showMenu (menu, link.roleButton,
                        [safe = juce::Component::SafePointer (this)] (int choice)
    {
        if (safe == nullptr || choice <= 0)
            return;
        safe->processorRef.getLink().setRole ((Role) (choice - 1));
        safe->applyRole();
    });
}

void PreDropAudioProcessorEditor::applyRole()
{
    const bool track = isTrackMode();
    const bool ret   = isReturnMode();
    link.shownRole = (int) processorRef.getLink().getRole();

    static constexpr std::array<const char*, 3> roleNames { "MAIN", "TRACK", "RETURN" };   // by Role
    link.roleButton.setButtonText (roleNames[(size_t) link.shownRole]);
    link.roleButton.setToggleState (track, juce::dontSendNotification);

    link.panel.setReturnMode (ret);
    link.panel.setVisible (track);
    face.presets.setVisible (! track);   // a TRACK's sound is the main's

    // A return is always fully wet (its dry is the tracks' own signal).
    mixSlider.setEnabled (! ret);
    mixSlider.setAlpha (ret ? 0.35f : 1.0f);

    // As a TRACK the knob mirrors the main's Amount instead of editing this
    // instance's own (unused) one.
    if (track)
    {
        attachments.amount.reset();
        amountSlider.setInterceptsMouseClicks (false, false);
        amountSlider.setValue (displayedAmount(), juce::dontSendNotification);
    }
    else if (attachments.amount == nullptr)
    {
        amountSlider.setInterceptsMouseClicks (true, true);
        attachments.amount = std::make_unique<SliderAttachment> (processorRef.getState(), "amount", amountSlider);
    }

    setReveal (reveal);
}

float PreDropAudioProcessorEditor::displayedAmount() const
{
    if (! isTrackMode())
        return paramValue (processorRef, "amount");

    const auto& hub = processorRef.getLink().getHub();
    return hub.linkActive() ? hub.mainState().amount.load() : 0.0f;
}

float PreDropAudioProcessorEditor::displayedDepth (const char* depthId) const
{
    if (! isTrackMode())
        return paramValue (processorRef, depthId);

    // A track gets its own share of the main's depth for each effect, and never
    // the riser (that plays once, on the main).
    const juce::String id (depthId);
    auto effect = LinkHub::Effect::delay;
    if (id == "hpfDepth")
        effect = LinkHub::Effect::hpf;
    else if (id == "reverbDepth")
        effect = LinkHub::Effect::reverb;
    const auto& hub = processorRef.getLink().getHub();
    if (id == "riserDepth" || ! hub.linkActive())
        return 0.0f;
    return hub.mainState().depths[(size_t) effect].load() * processorRef.getLink().getLinkLevel (effect);
}

void PreDropAudioProcessorEditor::updateRiserButton()
{
    const auto name = processorRef.getRiser().getName();
    if (name == riserUi.shownName)
        return;

    riserUi.shownName = name;

    // Lit (accent pill) while a user sample replaces the built-in noise.
    riserUi.button.setToggleState (name.isNotEmpty(), juce::dontSendNotification);
    fitRiserLabel();
    repaint();   // the lit pill's glow reaches beyond the button
    riserUi.button.setTooltip (name.isEmpty() ? "Built-in noise riser. Click to load your own sample (or drop an audio file here)."
                                              : "Riser sample: " + name + ". Click to set its tempo and meter.");
}

void PreDropAudioProcessorEditor::fitRiserLabel()
{
    // NOISE, or the sample's name shortened to fit the pill under the knob.
    const auto& name = riserUi.shownName;
    const auto label = name.isEmpty() ? juce::String ("NOISE")
                                      : juce::File::createFileWithoutCheckingPath (name).getFileNameWithoutExtension().toUpperCase();
    const auto& pill = riserUi.button;
    riserUi.button.setButtonText (Zanders::KeyLegend::fit (label, true, (float) pill.getWidth(),
                                                           Zanders::KeyLegend::scale (true, (float) pill.getHeight())));
}

void PreDropAudioProcessorEditor::updateHpfButton()
{
    // The slope, lit once the high-pass is set away from its gentle default.
    const auto settings = effectSettingsOf (processorRef.getState());
    const auto label    = juce::String (settings.hpfSteep() ? "24 dB" : "12 dB")
                        + (settings[EffectSettings::Id::hpfResonance] > 0.005f ? " + RES" : "");
    if (label == effectViews.hpfLabel)
        return;

    effectViews.hpfLabel = label;
    auto& pill = effectViews.hpfButton;
    pill.setButtonText (Zanders::KeyLegend::fit (label, true, (float) pill.getWidth(),
                                                 Zanders::KeyLegend::scale (true, (float) pill.getHeight())));
    pill.setToggleState (label != "12 dB", juce::dontSendNotification);
    repaint();   // the lit pill's glow
}

bool PreDropAudioProcessorEditor::isInterestedInFileDrag (const juce::StringArray& files)
{
    return ! isTrackMode() && files.size() == 1 && processorRef.getRiser().isSupportedFile (juce::File (files[0]));
}

void PreDropAudioProcessorEditor::fileDragEnter (const juce::StringArray&, int, int)
{
    riserUi.dragActive = true;
    repaint();
}

void PreDropAudioProcessorEditor::fileDragExit (const juce::StringArray&)
{
    riserUi.dragActive = false;
    repaint();
}

void PreDropAudioProcessorEditor::filesDropped (const juce::StringArray& files, int, int)
{
    riserUi.dragActive = false;
    repaint();
    setReveal (Reveal::riser);   // show the sample that just arrived
    riserUi.view.loadFile (juce::File (files[0]));
    updateRiserButton();
}

void PreDropAudioProcessorEditor::paintOverChildren (juce::Graphics& g)
{
    if (! riserUi.dragActive)
        return;

    // Drop target: cover the face and invite the drop, outlined in amber.
    const auto& t = Zanders::theme();
    const float s = uiScale;
    const auto area = getLocalBounds().toFloat().reduced (8.0f * s);
    g.setColour (t.plate.mid.withAlpha (0.92f));
    g.fillRoundedRectangle (area, 4.0f * s);
    g.setColour (t.led.amber);
    g.drawRoundedRectangle (area, 4.0f * s, juce::jmax (1.0f, 2.0f * s));
    g.setFont (Fonts::sans (14.0f * s, true, 0.16f));
    Zanders::Draw::engravedText (g, "DROP TO USE AS RISER", area, juce::Justification::centred, t.ink.regular, t, s);
}

void PreDropAudioProcessorEditor::timerCallback()
{
    updateRiserButton();

    if ((int) processorRef.getLink().getRole() != link.shownRole)
        applyRole();
    if (riserUi.view.isVisible())
        riserUi.view.refresh();
    for (auto* view : { &effectViews.reverb, &effectViews.delay, &effectViews.hpf, &effectViews.drop })
        if (view->isVisible())
            view->refresh();
    if (effectViews.dropButton.isVisible())
        showDownlifterState (effectViews.dropButton, processorRef);
    if (effectViews.hpfButton.isVisible())
        updateHpfButton();
    if (face.presets.isVisible())
        face.presets.refresh();
    if (link.matrix.isVisible())
        link.matrix.refresh();
    if (link.panel.isVisible())
        link.panel.refresh();
    if (slotButtons.reverb.isVisible())
    {
        slotButtons.reverb.refresh();
        slotButtons.delay.refresh();
    }

    const float a = displayedAmount();
    if (isTrackMode() && std::abs ((float) amountSlider.getValue() - a) > 1.0e-4f)
        amountSlider.setValue (a, juce::dontSendNotification);

    // Repaint only what shows a value that moved. The knob repaints itself
    // when its value changes (from its attachment, or above as a TRACK).
    if (std::abs (a - last.amount) > 1.0e-4f)
    {
        last.amount = a;
        effectChips.repaint();   // each chip shows Amount x its depth
        if (buildUpCurve.isVisible())
            buildUpCurve.repaint();
    }

    if (const float m = paramValue (processorRef, "mix"); std::abs (m - last.mix) > 1.0e-4f)
    {
        last.mix = m;
        repaintSliderReadout (layout.mixLabel);
    }
    if (const float t = paramValue (processorRef, "outputTrim"); std::abs (t - last.trim) > 1.0e-3f)
    {
        last.trim = t;
        repaintSliderReadout (layout.trimLabel);
    }

    // A depth shows in its chip even when the panel is shut (the HPF chip's
    // cutoff too), and in the panel's LED and readout while it is open.
    for (size_t i = 0; i < depthParamIds.size(); ++i)
    {
        if (const float d = displayedDepth (depthParamIds[i]); std::abs (d - last.depths[i]) > 1.0e-4f)
        {
            last.depths[i] = d;
            repaintDepth (i);
        }
    }
}

bool PreDropAudioProcessorEditor::showsDepthPanel() const noexcept
{
    return reveal == Reveal::effects && ! isTrackMode();
}

void PreDropAudioProcessorEditor::repaintDepth (size_t index)
{
    effectChips.repaint();
    if (showsDepthPanel())
        repaint (depthReadoutChangingArea (index));
}

void PreDropAudioProcessorEditor::repaintSliderReadout (juce::Rectangle<int> label)
{
    // The row, and its engrave shadow a hairline above or below it.
    repaint (label.expanded (0, (int) std::ceil (Zanders::Draw::hairline (uiScale))));
}

void PreDropAudioProcessorEditor::paint (juce::Graphics& g)
{
    const auto& t = Zanders::theme();
    const float s = uiScale;
    const auto w = (float) getWidth();

    // The faceplate (cached): brushed metal, screws, outline. Behind its round
    // corners, the plate's edge colour rather than whatever the host paints.
    g.fillAll (t.plate.edge);
    face.plate.draw (g, getLocalBounds(), t, s);

    // Most repaints cover only a readout or two, so skip what lies outside them.
    if (g.clipRegionIntersects (layout.header))
        paintHeader (g, s);

    // An engraved divider between the meter and the faders.
    Zanders::Draw::engravedLineH (g, kPanelPad * s, w - kPanelPad * s, (float) layout.sliderSeparatorY, t, s);

    if (g.clipRegionIntersects (layout.mixLabel.getUnion (layout.trimLabel).expanded (0, (int) std::ceil (Zanders::Draw::hairline (s)))))
        paintSliderLabels (g, s);

    if (showsDepthPanel())
        paintDepthPanel (g, s);
}

juce::Rectangle<int> PreDropAudioProcessorEditor::depthReadoutChangingArea (size_t index) const
{
    const float s    = uiScale;
    const float line = Zanders::Draw::hairline (s);
    const auto& r    = layout.depthReadouts[index];

    // The LED, its socket's bevel and its glow (a drop shadow reaches its
    // radius + 1 px past the lens).
    const float glow = kDepthLed * s * 0.5f + (float) juce::jmax (1, juce::roundToInt (8.0f * s)) + 1.0f + line;
    const auto  led  = juce::Rectangle (2.0f * glow, 2.0f * glow).withCentre (r.led);

    // The value's line of text at the top of its box, and its engrave shadow.
    // Kept clear of the source pill below, whose shadow reaches above it.
    const auto value = r.value.withHeight (valueFontHeight * s).expanded (0.0f, line);

    return led.getUnion (value).getSmallestIntegerContainer().expanded (1);
}

void PreDropAudioProcessorEditor::paintDepthPanel (juce::Graphics& g, float s) const
{
    using namespace PreDrop;
    const auto& t = Zanders::theme();

    // An engraved outline groups the knobs in the meter's slot.
    Zanders::Draw::engravedBox (g, layout.reveal.toFloat(), 4.0f * s, t, s);

    // Under each knob its name, with an LED in the effect's colour lit by the
    // depth, and the value as a readout.
    const auto nameFont  = depthNameFont (s);
    const auto valueFont = Fonts::mono (valueFontHeight * s);

    for (size_t i = 0; i < depthParamIds.size(); ++i)
    {
        const auto& r = layout.depthReadouts[i];
        if (! g.clipRegionIntersects (depthReadoutChangingArea (i).getUnion (r.name.getSmallestIntegerContainer())))
            continue;   // a repaint of another column only

        const float value = paramValue (processorRef, depthParamIds[i]);
        Zanders::Draw::led (g, r.led, kDepthLed * s, depthColour ((int) i),
                            value > 0.0f ? juce::jmin (1.0f, 0.2f + 1.6f * value) : 0.0f, t, s);

        g.setFont (nameFont);
        Zanders::Draw::engravedText (g, depthNames[i], r.name, juce::Justification::centredLeft, t.ink.regular, t, s);

        g.setFont (valueFont);
        Zanders::Draw::engravedText (g, Format::percent (value), r.value, juce::Justification::centredTop, t.ink.muted, t, s);
    }
}

void PreDropAudioProcessorEditor::paintHeader (juce::Graphics& g, float s) const
{
    const auto& t = Zanders::theme();
    const auto area = layout.header.toFloat();

    // The wordmark: ZANDERS, then the plug-in's name in the brand red.
    const auto font = wordmarkFont (s);
    g.setFont (font);
    const juce::String house ("ZANDERS ");
    Zanders::Draw::engravedText (g, house, area, juce::Justification::centredLeft, t.ink.strong, t, s);
    Zanders::Draw::engravedText (g, "PreDrop", area.withTrimmedLeft (Zanders::Fonts::width (font, house)),
                                 juce::Justification::centredLeft, t.ink.brand, t, s);

    // The preset window, the MAIN / TRACK key and the theme switch under it are children.
}

void PreDropAudioProcessorEditor::paintSliderLabels (juce::Graphics& g, float s) const
{
    const auto& t = Zanders::theme();
    const float mix  = paramValue (processorRef, "mix");
    const float trim = paramValue (processorRef, "outputTrim");

    const auto nameFont  = Fonts::sans (11.0f * s, true, 0.16f);   // legend-section
    const auto valueFont = Fonts::mono (10.0f * s);                // readout

    auto drawRow = [&] (juce::Rectangle<int> area, const juce::String& name, const juce::String& value)
    {
        const auto r = area.toFloat();
        g.setFont (nameFont);
        Zanders::Draw::engravedText (g, name, r, juce::Justification::centredLeft, t.ink.regular, t, s);
        g.setFont (valueFont);
        Zanders::Draw::engravedText (g, value, r, juce::Justification::centredRight, t.ink.muted, t, s);
    };

    drawRow (layout.mixLabel,  "MIX",    isReturnMode() ? juce::String ("WET ONLY") : Format::percent (mix));
    drawRow (layout.trimLabel, "OUTPUT", juce::String (trim, 1) + " dB");
}

void PreDropAudioProcessorEditor::resized()
{
    uiScale = (float) getWidth() / kDesignWidth;
    const float s = uiScale;
    const auto px = [s] (float v) { return (int) std::round (v * s); };

    looks.pills.setUiScale (s);
    looks.knobs.setUiScale (s);
    effectChips.setUiScale (s);
    buildUpCurve.setUiScale (s);

    auto area = getLocalBounds().reduced (px (kPanelPad));

    // Header: the wordmark, the preset window, the MAIN key; the theme switch
    // centred under MAIN, beside the Amount knob (it doesn't push the knob down).
    layout.header = area.removeFromTop (px (20.0f));
    {
        auto header = layout.header;
        const auto role = header.removeFromRight (px (70.0f));
        link.roleButton.setBounds (role);
        face.themeSwitch.setBounds (juce::Rectangle<int> (px (41.0f), px (16.0f))
                                        .withCentre ({ role.getCentreX(), role.getBottom() + px (16.0f) }));
        header.removeFromRight (px (8.0f));

        const auto wordmark = (int) std::ceil (Zanders::Fonts::width (wordmarkFont (s), "ZANDERS PreDrop"));
        header.removeFromLeft (wordmark + px (10.0f));
        face.presets.setBounds (header.withSizeKeepingCentre (header.getWidth(), px (18.0f)));
    }

    // The knob's scale reaches just above its square and its readout ends a
    // little inside it: these gaps put as much plate above the drawing as
    // below it, down to the chips (about 19 px each).
    area.removeFromTop (px (18.0f));                       // gap before knob
    auto knob = area.removeFromTop (px (172.0f));
    amountSlider.setBounds (knob.withSizeKeepingCentre (px (172.0f), px (172.0f)));

    area.removeFromTop (px (12.0f));                       // gap before chips
    effectChips.setBounds (area.removeFromTop (px (40.0f)));

    // A slim row holds TRACKS, EFFECTS and DOWNLIFTER above the slot that the
    // curve, the depth knobs and the TRACKS panel share.
    area.removeFromTop (px (8.0f));
    auto buttonRow = area.removeFromTop (px (18.0f));
    const int buttonRowTop = buttonRow.getY();
    const int rowGap  = px (8.0f);
    const int buttonW = (buttonRow.getWidth() - 2 * rowGap) / 3;
    link.tracksButton.setBounds (buttonRow.removeFromLeft (buttonW));
    buttonRow.removeFromLeft (rowGap);
    effectsButton.setBounds (buttonRow.removeFromLeft (buttonW));
    buttonRow.removeFromLeft (rowGap);
    effectViews.dropButton.setBounds (buttonRow);

    area.removeFromTop (px (6.0f));                        // gap before reveal slot
    layout.reveal = area.removeFromTop (px (114.0f));
    buildUpCurve.setBounds (layout.reveal);
    link.matrix.setUiScale (s);
    link.matrix.setBounds (layout.reveal);

    // A TRACK has no button row: its panel takes the row and the slot.
    link.panel.setUiScale (s);
    link.panel.setBounds (layout.reveal.withTop (buttonRowTop));
    riserUi.view.setUiScale (s);
    riserUi.view.setBounds (layout.reveal.withTop (buttonRowTop));
    for (auto* view : { &effectViews.reverb, &effectViews.delay, &effectViews.hpf, &effectViews.drop })
    {
        view->setUiScale (s);
        view->setBounds (layout.reveal.withTop (buttonRowTop));
    }

    // Lay out the four depth dials across the reveal slot (used when open): each
    // column is an arc on top, its name + value beneath, and under those the
    // effect's source (built-in or a plug-in; noise or a sample for the
    // riser). The high-pass has nothing to swap, so no source.
    {
        auto knobs = layout.reveal.reduced (px (8.0f), px (8.0f));
        const int kGap      = px (10.0f);
        const int colW      = (knobs.getWidth() - kGap * (numDepths - 1)) / numDepths;
        const int textBlock = px (27.0f);                  // name + value lines
        const int pillGap   = px (2.0f);
        const int pillH     = px (14.0f);
        const int dialSize  = juce::jmin (colW, knobs.getHeight() - textBlock - pillGap - pillH);

        // Vertically centre the column contents within the slot.
        knobs.removeFromTop (juce::jmax (0, (knobs.getHeight() - (dialSize + textBlock + pillGap + pillH)) / 2));

        // Source pills, by column (depthParamIds order: reverb, delay, riser, high-pass).
        const std::array<juce::Component*, numDepths> sources { &slotButtons.reverb, &slotButtons.delay, &riserUi.button,
                                                                &effectViews.hpfButton };

        for (size_t i = 0; i < depthSliders.size(); ++i)
        {
            auto col = knobs.removeFromLeft (colW);
            if (i + 1 < depthSliders.size())
                knobs.removeFromLeft (kGap);

            depthSliders[i].setBounds (col.withHeight (dialSize).withSizeKeepingCentre (dialSize, dialSize));

            // Under the knob, its LED and name centred together, and the value.
            const auto  column  = col.toFloat();
            const float textTop = (float) depthSliders[i].getBottom() + 2.0f * s;
            const float nameW   = Zanders::Fonts::width (depthNameFont (s), depthNames[i]);
            const float led     = kDepthLed * s;
            const float ledGap  = kDepthLedGap * s;
            const float left    = column.getCentreX() - (led + ledGap + nameW) * 0.5f;
            layout.depthReadouts[i] = { { left + led * 0.5f, textTop + 6.0f * s },
                                        { left + led + ledGap, textTop, nameW + 2.0f * s, 12.0f * s },
                                        { column.getX(), textTop + 12.0f * s, column.getWidth(), 13.0f * s } };

            col.removeFromTop (dialSize);
            col.removeFromTop (textBlock + pillGap);
            // Pills reach into the gaps between columns (a little apart from
            // each other) so a warning like 100% WET? fits in wider fonts too.
            if (sources[i] != nullptr)
                sources[i]->setBounds (col.removeFromTop (pillH).withSizeKeepingCentre (colW + kGap - px (4.0f), pillH));
        }
        fitRiserLabel();
        effectViews.hpfLabel = "?";   // refits the high-pass's label
        updateHpfButton();
    }

    area.removeFromTop (px (20.0f));                       // gap before slider section
    layout.sliderSeparatorY = area.getY();
    area.removeFromTop (px (18.0f));                       // padding under the separator

    auto sliders = area.removeFromTop (px (40.0f));
    const int gap  = px (22.0f);
    const int colW = (sliders.getWidth() - gap) / 2;

    auto layoutColumn = [&] (juce::Rectangle<int> column, juce::Rectangle<int>& labelOut, juce::Slider& slider)
    {
        labelOut = column.removeFromTop (px (14.0f));
        column.removeFromTop (px (6.0f));
        slider.setBounds (column.removeFromTop (px (20.0f)));
    };

    auto mixColumn  = sliders.removeFromLeft (colW);
    sliders.removeFromLeft (gap);
    auto trimColumn = sliders;

    layoutColumn (mixColumn,  layout.mixLabel,  mixSlider);
    layoutColumn (trimColumn, layout.trimLabel, trimSlider);
}
