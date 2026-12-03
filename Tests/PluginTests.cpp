/*
    PreDrop plugin tests.

    Drives the real PreDropAudioProcessor and its editor headlessly: parameter
    layout, bus support, audio, state save/restore, and offscreen renders of the
    whole editor (both panel states, two sizes) so every paint / layout path runs
    exactly as it does in a host. The DSP maths has its own tests in
    PreDropEngineTests.cpp; this file covers the host-facing wrapper and the UI.

    Same plain check() + int main() shape as the other tests, so it plugs into
    CTest without a framework. On Linux CTest runs it under xvfb-run.
*/

#include <juce_audio_utils/juce_audio_utils.h>

#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "PreDropLookAndFeel.h"
#include "SavedData.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <limits>
#include <memory>
#include <optional>
#include <string>
#include <thread>
#include <tuple>
#include <vector>

namespace
{
int failures = 0;

void check (bool condition, const std::string& message)
{
    std::printf ("  [%s] %s\n", condition ? "PASS" : "FAIL", message.c_str());
    if (! condition)
        ++failures;
}

bool approx (float a, float b, float tolerance) { return std::abs (a - b) <= tolerance; }

float param (const PreDropAudioProcessor& p, const char* id)
{
    return p.getState().getRawParameterValue (id)->load();
}

void setParam (PreDropAudioProcessor& p, const char* id, float value)
{
    auto* prm = p.getState().getParameter (id);
    prm->setValueNotifyingHost (prm->convertTo0to1 (value));
}

// Paints a component (and its visible children) into an offscreen software
// image, so the render is identical on every platform and needs no window.
juce::Image render (juce::Component& c)
{
    juce::Image image (juce::Image::ARGB, c.getWidth(), c.getHeight(), true, juce::SoftwareImageType());
    juce::Graphics g (image);
    c.paintEntireComponent (g, true);
    return image;
}

// True when a render drew real content rather than a flat fill.
bool hasDetail (const juce::Image& image)
{
    const auto reference = image.getPixelAt (0, 0);
    int differing = 0;
    for (int y = 0; y < image.getHeight(); y += 4)
        for (int x = 0; x < image.getWidth(); x += 4)
            if (image.getPixelAt (x, y) != reference)
                ++differing;
    return differing > 100;
}

template <typename ComponentType>
ComponentType* findChild (juce::Component& parent)
{
    for (auto* child : parent.getChildren())
        if (auto* match = dynamic_cast<ComponentType*> (child))
            return match;
    return nullptr;
}

// All direct children of a type, in the order the editor added them.
template <typename ComponentType>
std::vector<ComponentType*> findChildren (juce::Component& parent)
{
    std::vector<ComponentType*> found;
    for (auto* child : parent.getChildren())
        if (auto* match = dynamic_cast<ComponentType*> (child))
            found.push_back (match);
    return found;
}

// How many sampled pixels differ between two same-sized renders.
int pixelsChanged (const juce::Image& a, const juce::Image& b)
{
    int changed = 0;
    for (int y = 0; y < a.getHeight(); y += 2)
        for (int x = 0; x < a.getWidth(); x += 2)
            if (a.getPixelAt (x, y) != b.getPixelAt (x, y))
                ++changed;
    return changed;
}

// Runs a sine through the processor's real audio callback and returns how far
// the final block's output is from its input (RMS of the difference), by which
// time the 40 ms parameter ramps have settled.
float settledChange (PreDropAudioProcessor& p, int block, int blocks)
{
    juce::MidiBuffer midi;
    juce::AudioBuffer<float> buffer (2, block);
    juce::AudioBuffer<float> input (2, block);

    for (int b = 0; b < blocks; ++b)
    {
        for (int ch = 0; ch < 2; ++ch)
            for (int n = 0; n < block; ++n)
                input.setSample (ch, n, 0.5f * std::sin (0.05f * (float) (b * block + n)));

        buffer.makeCopyOf (input, true);
        p.processBlock (buffer, midi);
    }

    double sum = 0.0;
    for (int n = 0; n < block; ++n)
    {
        const double d = (double) buffer.getSample (0, n) - input.getSample (0, n);
        sum += d * d;
    }
    return (float) std::sqrt (sum / block);
}

// Runs a sine through the processor and returns the RMS of the final block's
// output itself (for a return, whose output is only the effects).
float settledOutputRms (PreDropAudioProcessor& p, int block, int blocks)
{
    juce::MidiBuffer midi;
    juce::AudioBuffer<float> buffer (2, block);
    for (int b = 0; b < blocks; ++b)
    {
        for (int ch = 0; ch < 2; ++ch)
            for (int n = 0; n < block; ++n)
                buffer.setSample (ch, n, 0.5f * std::sin (0.05f * (float) (b * block + n)));
        p.processBlock (buffer, midi);
    }
    double sum = 0.0;
    for (int n = 0; n < block; ++n)
        sum += (double) buffer.getSample (0, n) * buffer.getSample (0, n);
    return (float) std::sqrt (sum / block);
}

// Writes a 16-bit WAV of `seconds` of noise (or silence) to the temp folder.
juce::File writeWav (const juce::String& name, double sampleRate, double seconds, int channels, bool silent = false)
{
    const auto file = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile (name);
    file.deleteFile();

    juce::AudioBuffer<float> audio (channels, (int) (sampleRate * seconds));
    juce::Random random { 5 };
    for (int ch = 0; ch < channels; ++ch)
        for (int n = 0; n < audio.getNumSamples(); ++n)
            audio.setSample (ch, n, silent ? 0.0f : 0.2f * (random.nextFloat() * 2.0f - 1.0f));

    juce::WavAudioFormat wav;
    if (auto writer = std::unique_ptr<juce::AudioFormatWriter> (wav.createWriterFor (
            new juce::FileOutputStream (file), sampleRate, (unsigned int) channels, 16, {}, 0)))
        writer->writeFromAudioSampleBuffer (audio, 0, audio.getNumSamples());
    return file;
}

void pumpMessages (int milliseconds)
{
    juce::MessageManager::getInstance()->runDispatchLoopUntil (milliseconds);
}

// Pumps the message loop until `done` holds or ~2 s pass; true if it held.
// For changes the editor only picks up on its 30 Hz timer, which a busy CI
// runner can delay well past one tick.
template <typename Condition>
bool pumpUntil (Condition done)
{
    for (int i = 0; i < 100 && ! done(); ++i)
        pumpMessages (20);
    return done();
}

// A mouse event at `pos`; for a drag, `downPos` is where the button went down.
juce::MouseEvent mouseAt (juce::Component& c, juce::Point<float> pos, bool dragged,
                          std::optional<juce::Point<float>> downPos = std::nullopt, int clicks = 1)
{
    const auto now = juce::Time::getCurrentTime();
    return { juce::Desktop::getInstance().getMainMouseSource(), pos, {},
             juce::MouseInputSource::defaultPressure, juce::MouseInputSource::defaultOrientation,
             juce::MouseInputSource::defaultRotation, juce::MouseInputSource::defaultTiltX,
             juce::MouseInputSource::defaultTiltY, &c, &c, now, downPos.value_or (pos), now, clicks, dragged };
}

// Clicks (down + up, no drag) at `pos`.
void click (juce::Component& c, juce::Point<float> pos)
{
    c.mouseDown (mouseAt (c, pos, false));
    c.mouseUp (mouseAt (c, pos, false));
}

// ---- Processor --------------------------------------------------------------
void testProcessorBasics()
{
    std::printf ("Processor basics:\n");
    PreDropAudioProcessor p;

    check (p.getName() == "ZandersPreDrop", "plugin reports its product name");
    check (p.hasEditor(), "plugin has an editor");
    check (! p.acceptsMidi() && ! p.producesMidi() && ! p.isMidiEffect(), "plugin is a pure audio effect");
    // A smaller room and fewer echoes (1.5 s and 2.5 s) than the downlifter.
    setParam (p, "reverbSize", 0.5f);
    setParam (p, "delayFeedback", 0.3f);
    check (approx ((float) p.getTailLengthSeconds(), 4.1f, 1.0e-6f),
           "tail covers the downlifter (2 bars at 120 BPM, and its ramps)");
    setParam (p, "dropLength", 3.0f);
    check (approx ((float) p.getTailLengthSeconds(), 8.1f, 1.0e-6f), "a 4-bar downlifter lengthens it to 8 s");
    p.getRiser().setHostTempo (60.0);
    check (approx ((float) p.getTailLengthSeconds(), 16.1f, 1.0e-6f), "and so does a slower tempo");
    setParam (p, "dropOn", 0.0f);
    check (approx ((float) p.getTailLengthSeconds(), 5.05f, 0.01f),
           "with the downlifter off it's the effects' own: the 1/8D delay's echoes at 60 BPM, 5 s");
    setParam (p, "delayNote", 12.0f);
    setParam (p, "delayFeedback", 0.9f);
    check (p.getTailLengthSeconds() > 260.0 && p.getTailLengthSeconds() < 270.0,
           "a 1/1 delay at 90% FEEDBACK reports its minutes of echoes");
    setParam (p, "reverbSize", 0.95f);
    setParam (p, "delayNote", 6.0f);
    setParam (p, "delayFeedback", 0.6f);
    setParam (p, "dropOn", 1.0f);
    setParam (p, "dropLength", 2.0f);
    p.getRiser().setHostTempo (0.0);

    check (p.getNumPrograms() == 1 && p.getCurrentProgram() == 0, "a single program");
    p.setCurrentProgram (0);
    p.changeProgramName (0, "ignored");
    check (p.getProgramName (0).isEmpty(), "the program is unnamed");

    check (p.getParameters().size() == 11 + (int) EffectSettings::count, "32 parameters are exposed (11, and the effects' settings)");
    {
        // AU hosts order parameters by version: later ones get higher versions
        // so automation saved before them still finds the right controls.
        const auto version = [&p] (const char* id) { return p.getState().getParameter (id)->getVersionHint(); };
        check (version ("amount") == 1 && version ("riserResonance") == 1 && version ("dropOn") == 2 && version ("dropEnd") == 2
                 && version ("dropReverb") == 3 && version ("dropDelay") == 3,
               "parameter versions: 1 for the first, 2 for the downlifter, 3 for its REVERB and DELAY");
    }
    check (! p.getState().getParameter ("role")->isAutomatable(), "the MAIN / TRACK / RETURN role stays out of automation");
    check (approx (param (p, "amount"), 0.0f, 1.0e-6f), "amount defaults to 0");
    check (approx (param (p, "mix"), 1.0f, 1.0e-6f), "mix defaults to fully wet");
    check (approx (param (p, "outputTrim"), 0.0f, 1.0e-6f), "output trim defaults to 0 dB");
    for (auto* id : { "reverbDepth", "delayDepth", "riserDepth", "hpfDepth" })
        check (approx (param (p, id), 0.5f, 1.0e-6f), std::string (id) + " defaults to the balanced 50%");

    check (p.getState().getParameter ("amount")->getText (0.5f, 16) == "50 %", "amount displays as a percentage");
}

void testBusLayouts()
{
    std::printf ("Bus layouts:\n");
    PreDropAudioProcessor p;

    const auto layout = [] (const juce::AudioChannelSet& in, const juce::AudioChannelSet& out)
    {
        juce::AudioProcessor::BusesLayout l;
        l.inputBuses.add (in);
        l.outputBuses.add (out);
        return l;
    };

    using Set = juce::AudioChannelSet;
    check (p.checkBusesLayoutSupported (layout (Set::stereo(), Set::stereo())), "stereo in / stereo out is supported");
    check (p.checkBusesLayoutSupported (layout (Set::mono(), Set::mono())), "mono in / mono out is supported");
    check (! p.checkBusesLayoutSupported (layout (Set::mono(), Set::stereo())), "mismatched in / out is rejected");
    check (! p.checkBusesLayoutSupported (layout (Set::create5point1(), Set::create5point1())), "surround is rejected");
}

void testProcessing()
{
    std::printf ("Processing:\n");
    PreDropAudioProcessor p;
    constexpr int block = 512;
    p.prepareToPlay (48000.0, block);
    setParam (p, "amount", 1.0f);

    juce::MidiBuffer midi;
    bool  finite = true;
    float peak   = 0.0f;

    for (int b = 0; b < 40; ++b)
    {
        juce::AudioBuffer<float> buffer (2, block);
        for (int ch = 0; ch < 2; ++ch)
            for (int n = 0; n < block; ++n)
                buffer.setSample (ch, n, 0.5f * std::sin (0.05f * (float) (b * block + n)));

        p.processBlock (buffer, midi);

        for (int ch = 0; ch < 2; ++ch)
            for (int n = 0; n < block; ++n)
            {
                const float s = buffer.getSample (ch, n);
                finite = finite && std::isfinite (s);
                peak   = juce::jmax (peak, std::abs (s));
            }
    }

    check (finite, "output stays finite at full build-up");
    check (peak > 0.01f && peak < 8.0f, "output is audible and bounded");

    // Prove the callback really runs the effect chain: at full Amount the output
    // must clearly differ from the input, and pulling Mix to 0 must return the
    // untouched dry signal once the smoothers settle.
    const float wetChange = settledChange (p, block, 40);
    check (wetChange > 0.05f, "at full Amount the processor audibly changes the signal");

    setParam (p, "mix", 0.0f);
    const float dryChange = settledChange (p, block, 20);
    check (dryChange < 1.0e-5f, "Mix at 0 passes the dry signal through untouched");
    p.releaseResources();
}

void testStateRoundTrip()
{
    std::printf ("State save / restore:\n");
    PreDropAudioProcessor source;
    setParam (source, "amount", 0.7f);
    setParam (source, "mix", 0.4f);
    setParam (source, "riserDepth", 0.25f);

    juce::MemoryBlock state;
    source.getStateInformation (state);
    check (state.getSize() > 0, "state serialises to a non-empty block");

    PreDropAudioProcessor restored;
    restored.setStateInformation (state.getData(), (int) state.getSize());
    check (approx (param (restored, "amount"), 0.7f, 1.0e-4f), "amount is restored");
    check (approx (param (restored, "mix"), 0.4f, 1.0e-4f), "mix is restored");
    check (approx (param (restored, "riserDepth"), 0.25f, 1.0e-4f), "riser depth is restored");

    // A state from some other plugin (wrong root tag) must be ignored.
    juce::MemoryBlock foreign;
    juce::AudioProcessor::copyXmlToBinary (juce::XmlElement ("SOMETHING_ELSE"), foreign);
    PreDropAudioProcessor untouched;
    untouched.setStateInformation (foreign.getData(), (int) foreign.getSize());
    check (approx (param (untouched, "amount"), 0.0f, 1.0e-6f), "a foreign state is ignored");

    // Bytes that are not a saved state at all must be ignored too.
    const char junk[] = "not a plugin state";
    untouched.setStateInformation (junk, (int) sizeof (junk));
    check (approx (param (untouched, "amount"), 0.0f, 1.0e-6f), "malformed state data is ignored");
}

// ---- Editor -----------------------------------------------------------------
// Pro Tools won't make its plug-in window narrower than its own header, so the
// AAX opens wide enough to fill it, in the same 2:3 shape, and can't be made
// narrower; every other format keeps the 360 x 540 design size as its least.
void testProToolsEditorSize()
{
    std::printf ("Editor size in Pro Tools:\n");

    juce::AudioProcessor::setTypeOfNextNewPlugin (juce::AudioProcessor::wrapperType_AAX);
    PreDropAudioProcessor aax;
    juce::AudioProcessor::setTypeOfNextNewPlugin (juce::AudioProcessor::wrapperType_Undefined);
    std::unique_ptr<juce::AudioProcessorEditor> editor (aax.createEditor());

    check (editor->getWidth() == 456 && editor->getHeight() == 684, "an AAX editor opens at 456 x 684");
    editor->setBoundsConstrained ({ 0, 0, 360, 540 });   // as a drag of the resize corner would
    check (editor->getWidth() == 456 && editor->getHeight() == 684, "an AAX editor can't be made narrower than Pro Tools' header");
    editor->setBoundsConstrained ({ 0, 0, 720, 1080 });
    check (editor->getWidth() == 720 && editor->getHeight() == 1080, "an AAX editor still grows to twice the design size");

    juce::AudioProcessor::setTypeOfNextNewPlugin (juce::AudioProcessor::wrapperType_VST3);
    PreDropAudioProcessor vst3;
    juce::AudioProcessor::setTypeOfNextNewPlugin (juce::AudioProcessor::wrapperType_Undefined);
    std::unique_ptr<juce::AudioProcessorEditor> other (vst3.createEditor());
    check (other->getWidth() == 360 && other->getHeight() == 540, "other formats still open at the 360 x 540 design size");
}

void testEditor()
{
    std::printf ("Editor:\n");
    PreDropAudioProcessor p;
    std::unique_ptr<juce::AudioProcessorEditor> editor (p.createEditor());

    check (editor != nullptr, "createEditor returns an editor");
    check (editor->getWidth() == 360 && editor->getHeight() == 540, "editor opens at the 360 x 540 design size");

    // Render across the build-up, with the sliders at both ends of their range,
    // so every arc / fill branch of the look-and-feel is drawn.
    bool allDetailed = true;
    for (const float amount : { 0.0f, 0.3f, 0.65f, 1.0f })
    {
        setParam (p, "amount", amount);
        setParam (p, "mix", amount);
        setParam (p, "outputTrim", amount > 0.5f ? -12.0f : 3.0f);
        pumpMessages (60);   // let the attachments + 30 Hz timer pick the values up
        allDetailed = allDetailed && hasDetail (render (*editor));
    }
    check (allDetailed, "editor renders across the whole Amount range");

    // Controls and parameters must be wired both ways: automation moves the
    // knob / sliders, and moving a control writes its parameter. Children are in
    // the order the editor adds them: Amount knob, Mix, Output, then the depths.
    const auto sliders = findChildren<juce::Slider> (*editor);
    check (sliders.size() == 7, "editor has the Amount knob, two sliders and four depth knobs");
    if (sliders.size() != 7)
        return;

    auto* knob = sliders[0];
    auto* mix  = sliders[1];
    auto* trim = sliders[2];
    auto* reverbDepth = sliders[3];
    check (knob->getSliderStyle() == juce::Slider::RotaryVerticalDrag && knob->isVisible()
             && mix->getSliderStyle() == juce::Slider::LinearHorizontal
             && trim->getSliderStyle() == juce::Slider::LinearHorizontal,
           "controls are laid out as knob, Mix, Output");

    setParam (p, "amount", 0.42f);
    setParam (p, "mix", 0.3f);
    setParam (p, "outputTrim", -6.0f);
    setParam (p, "reverbDepth", 0.2f);
    pumpMessages (60);
    check (approx ((float) knob->getValue(), 0.42f, 1.0e-3f), "Amount automation moves the knob");
    check (approx ((float) mix->getValue(), 0.3f, 1.0e-3f), "Mix automation moves the Mix slider");
    check (approx ((float) trim->getValue(), -6.0f, 0.05f), "Output automation moves the Output slider");
    check (approx ((float) reverbDepth->getValue(), 0.2f, 1.0e-3f), "depth automation moves its knob");

    knob->setValue (0.8, juce::sendNotificationSync);
    mix->setValue (0.6, juce::sendNotificationSync);
    trim->setValue (2.0, juce::sendNotificationSync);
    reverbDepth->setValue (0.9, juce::sendNotificationSync);
    check (approx (param (p, "amount"), 0.8f, 1.0e-3f), "turning the knob sets Amount");
    check (approx (param (p, "mix"), 0.6f, 1.0e-3f), "moving the Mix slider sets Mix");
    check (approx (param (p, "outputTrim"), 2.0f, 0.05f), "moving the Output slider sets Output Trim");
    check (approx (param (p, "reverbDepth"), 0.9f, 1.0e-3f), "turning a depth knob sets its depth");

    // The knob itself must visibly track Amount (its pointer and readout: a
    // rack knob has no lit ring).
    setParam (p, "amount", 0.0f);
    pumpMessages (60);
    const auto knobAtZero = render (*knob);
    setParam (p, "amount", 1.0f);
    pumpMessages (60);
    check (pixelsChanged (knobAtZero, render (*knob)) > 120, "the Amount knob redraws when Amount changes");

    auto* button = findChild<juce::TextButton> (*editor);
    auto* curve  = findChild<BuildUpCurve> (*editor);
    check (button != nullptr && curve != nullptr, "EFFECTS button and build-up curve are present");
    if (button == nullptr || curve == nullptr)
        return;

    // Open the per-effect depth panel: it replaces the curve in the same slot.
    button->triggerClick();
    pumpMessages (60);
    check (button->getToggleState() && ! curve->isVisible(), "EFFECTS opens the depth panel in place of the curve");

    // Under each knob: what the effect uses (built-in or a plug-in; noise or a
    // sample; the high-pass's slope), shown only with the panel.
    std::vector<juce::Component*> sources;
    for (auto* pill : findChildren<EffectSlotButton> (*editor))
        sources.push_back (pill);
    for (const auto* id : { "riserSource", "hpfSource" })
        for (auto* b : findChildren<juce::TextButton> (*editor))
            if (b->getComponentID() == id)
                sources.push_back (b);
    bool underKnobs = sources.size() == 4;
    for (size_t i = 0; underKnobs && i < sources.size(); ++i)
    {
        const auto pill = sources[i]->getBounds();
        const auto dial = sliders[3 + i]->getBounds();
        underKnobs = sources[i]->isVisible() && pill.getY() > dial.getBottom()
                     && std::abs (pill.getCentreX() - dial.getCentreX()) <= 2;
    }
    check (underKnobs, "each effect's source sits under its own knob");

    setParam (p, "reverbDepth", 0.0f);
    setParam (p, "hpfDepth", 0.5f);
    pumpMessages (60);
    check (hasDetail (render (*editor)), "editor renders with the depth panel open");

    button->triggerClick();
    pumpMessages (60);
    check (! button->getToggleState() && curve->isVisible(), "EFFECTS again restores the curve");
    check (std::none_of (sources.begin(), sources.end(), [] (auto* c) { return c->isVisible(); }),
           "the sources hide with the panel");

    // Resizing re-runs the proportional layout at double scale.
    editor->setSize (720, 1080);
    check (curve->getWidth() > 400, "layout scales with the editor size");
    check (hasDetail (render (*editor)), "editor renders at 2x");
}

void testBuildUpCurveDrag()
{
    std::printf ("Build-up curve dragging:\n");
    PreDropAudioProcessor p;
    std::unique_ptr<juce::AudioProcessorEditor> editor (p.createEditor());
    auto* curve = findChild<BuildUpCurve> (*editor);
    check (curve != nullptr, "build-up curve is present");
    if (curve == nullptr)
        return;

    const auto w = (float) curve->getWidth();
    const auto y = (float) curve->getHeight() * 0.5f;

    curve->mouseDown (mouseAt (*curve, { w * 0.25f, y }, false));
    check (approx (param (p, "amount"), 0.25f, 0.02f), "clicking the curve sets Amount to that position");

    curve->mouseDrag (mouseAt (*curve, { w * 0.75f, y }, true));
    check (approx (param (p, "amount"), 0.75f, 0.02f), "dragging the curve follows the pointer");

    curve->mouseDrag (mouseAt (*curve, { w * 2.0f, y }, true));
    check (approx (param (p, "amount"), 1.0f, 1.0e-4f), "dragging past the end clamps at 100%");

    curve->mouseUp (mouseAt (*curve, { w * 2.0f, y }, true));
}

void testRiserSampleLoading()
{
    std::printf ("Riser sample (processor):\n");

    const auto riserFile = writeWav ("predrop-test-riser.wav", 44100.0, 0.5, 2);
    PreDropAudioProcessor p;
    p.prepareToPlay (48000.0, 512);

    check (p.getRiser().getName().isEmpty(), "the built-in noise riser is the default");
    check (p.getRiser().isSupportedFile (riserFile) && ! p.getRiser().isSupportedFile (juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("notes.txt")),
           "audio files are accepted and other files are not");

    const auto error = p.getRiser().load (riserFile);
    check (error.isEmpty() && p.getRiser().getName() == "predrop-test-riser.wav",
           "a WAV loads as the riser (" + (error.isEmpty() ? juce::String ("ok") : error).toStdString() + ")");

    setParam (p, "amount", 1.0f);
    const float change = settledChange (p, 512, 40);
    check (std::isfinite (change) && change > 0.05f, "the sample riser plays through the processor");

    // The sample travels inside the saved state, so a project keeps its riser.
    juce::MemoryBlock state;
    p.getStateInformation (state);
    riserFile.deleteFile();   // gone from disk: the restore must use the embedded copy

    PreDropAudioProcessor restored;
    restored.setStateInformation (state.getData(), (int) state.getSize());
    check (restored.getRiser().getName() == "predrop-test-riser.wav", "the riser sample is restored from the saved state");
    restored.prepareToPlay (48000.0, 512);
    check (std::isfinite (settledChange (restored, 512, 10)), "a restored riser plays once the host prepares it");

    // A state saved with the built-in noise clears a loaded sample.
    PreDropAudioProcessor noiseOnly;
    juce::MemoryBlock noiseState;
    noiseOnly.getStateInformation (noiseState);
    restored.setStateInformation (noiseState.getData(), (int) noiseState.getSize());
    check (restored.getRiser().getName().isEmpty(), "restoring a noise-riser state goes back to noise");

    p.getRiser().clear();
    check (p.getRiser().getName().isEmpty(), "clearing goes back to the built-in noise");

    // Files that can't be used are refused with a reason, leaving the riser as it was.
    const auto silent  = writeWav ("predrop-test-silent.wav", 44100.0, 0.5, 1, true);
    const auto tooLong = writeWav ("predrop-test-long.wav", 8000.0, RiserSource::maxSeconds + 1.0, 1);
    const auto text    = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("predrop-test.txt");
    text.replaceWithText ("not audio");

    check (p.getRiser().load (silent).contains ("silent"), "a silent file is refused");
    check (p.getRiser().load (tooLong).contains ("longer than"), "an over-long file is refused");
    check (p.getRiser().load (text).isNotEmpty(), "a non-audio file is refused");
    check (p.getRiser().load (juce::File ("/no/such/riser.wav")).contains ("could not be found"), "a missing file is refused");
    check (p.getRiser().getName().isEmpty(), "a refused file leaves the riser unchanged");

    for (const auto& f : { silent, tooLong, text })
        f.deleteFile();

    // A damaged or crafted WAV header can't make the riser take more than the
    // file holds. A file claiming 4 GB of audio at 100 MHz (10 s by its own
    // account) is refused; one claiming 50 s at 48 kHz loads what is there.
    const auto crafted = [] (juce::uint32 rate, juce::uint32 claimedBytes, int frames)
    {
        juce::MemoryOutputStream out;
        constexpr int channels = 2;
        out.write ("RIFF", 4);
        out.writeInt ((int) (claimedBytes > 0xffffffffu - 36u ? 0xffffffffu : claimedBytes + 36u));
        out.write ("WAVEfmt ", 8);
        out.writeInt (16);
        out.writeShort (1);   // PCM
        out.writeShort ((short) channels);
        out.writeInt ((int) rate);
        out.writeInt ((int) (rate * channels * 2u));
        out.writeShort ((short) (channels * 2));
        out.writeShort (16);
        out.write ("data", 4);
        out.writeInt ((int) claimedBytes);
        juce::Random random { 7 };
        for (int n = 0; n < frames * channels; ++n)
            out.writeShort ((short) random.nextInt ({ -8000, 8000 }));
        return out.getMemoryBlock();
    };
    const auto writeBytes = [] (const juce::String& name, const juce::MemoryBlock& bytes)
    {
        const auto file = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile (name);
        file.replaceWithData (bytes.getData(), bytes.getSize());
        return file;
    };

    const auto fastBytes = crafted (100000000u, 0xfffffff0u, 1000);
    const auto fast = writeBytes ("predrop-test-100mhz.wav", fastBytes);
    check (p.getRiser().load (fast).isNotEmpty() && p.getRiser().getName().isEmpty(),
           "a WAV claiming 4 GB at 100 MHz is refused");

    const auto shortBytes = crafted (48000u, 50u * 48000u * 4u, 12000);
    const auto truncated = writeBytes ("predrop-test-truncated.wav", shortBytes);
    check (p.getRiser().load (truncated).isEmpty() && approx ((float) p.getRiser().getLengthSeconds(), 0.25f, 1.0e-3f),
           "a WAV claiming 50 s that holds 0.25 s loads as 0.25 s ("
               + std::to_string (p.getRiser().getLengthSeconds()) + " s)");

    // The same through a shared preset or saved set, which carry the file.
    const auto restoreSample = [&p] (const juce::String& data)
    {
        juce::ValueTree preset ("PRESET");
        juce::ValueTree sample (RiserSource::stateTag);
        sample.setProperty ("name", "crafted.wav", nullptr);
        sample.setProperty ("data", data, nullptr);
        preset.appendChild (sample, nullptr);
        p.getRiser().restoreFrom (preset);
    };
    p.getRiser().clear();
    restoreSample (fastBytes.toBase64Encoding());
    check (p.getRiser().getName().isEmpty(), "and so is one inside a preset");

    // The saved text declares the file's size ahead of its data, and that much
    // is set aside before any of it is read. Text declaring more than it
    // carries is refused unread, and the riser goes back to noise.
    restoreSample (shortBytes.toBase64Encoding());
    check (p.getRiser().getName() == "crafted.wav", "a preset's own file loads from its saved text");
    for (const auto& [data, what] : { std::pair<juce::String, const char*> { "999999999.AAAA", "declares 1 GB but carries 3 bytes" },
                                      { "-8.AAAA", "declares a negative size" },
                                      { "99999999999999999999.AAAA", "declares more than 64 bits can count" },
                                      { "AAAA", "declares no size" } })
    {
        restoreSample (shortBytes.toBase64Encoding());
        restoreSample (data);
        check (p.getRiser().getName().isEmpty(), std::string ("a preset whose file ") + what + " is refused");
    }

    for (const auto& f : { fast, truncated })
        f.deleteFile();
}

void testSavedData()
{
    std::printf ("Saved data:\n");

    // Every length round-trips, whatever padding its last characters need.
    bool roundTrips = true;
    for (int size : { 0, 1, 2, 3, 4, 5, 100 })
    {
        juce::MemoryBlock original ((size_t) size);
        for (int i = 0; i < size; ++i)
            original[i] = (char) (i * 37 + 11);
        juce::MemoryBlock decoded;
        roundTrips = roundTrips && SavedData::decode (original.toBase64Encoding(), decoded) && decoded == original;
    }
    check (roundTrips, "saved data of every length decodes to what was saved");

    // A refusal leaves the block as it was: JUCE's decoder never ran, so it
    // never set aside the size the text claimed.
    const juce::MemoryBlock before ("untouched", 9);
    const auto refuses = [&before] (const juce::String& text, juce::int64 limit)
    {
        auto out = before;
        return ! SavedData::decode (text, out, limit) && out == before;
    };
    juce::MemoryBlock hundred (100, true);
    const auto big = std::numeric_limits<juce::int64>::max();
    check (refuses ("999999999.AAAA", big), "text declaring 1 GB but carrying 3 bytes is refused untouched");
    check (refuses ("4294967297.AAAA", big), "and text declaring more than 4 GB");
    check (refuses ("99999999999999999999.AAAA", big), "and a size too long to count");
    check (refuses ("-1.AAAA", big) && refuses ("1e9.AAAA", big) && refuses (".AAAA", big) && refuses ("AAAA", big) && refuses ({}, big),
           "and a negative, malformed or missing size");
    check (refuses (hundred.toBase64Encoding(), 99), "honest data over the caller's limit is refused");
    juce::MemoryBlock atLimit;
    check (SavedData::decode (hundred.toBase64Encoding(), atLimit, 100) && atLimit == hundred, "and data at the limit decodes");
}

void testRiserSampleEditor()
{
    std::printf ("Riser sample (editor):\n");

    const auto riserFile = writeWav ("predrop-editor-riser.wav", 48000.0, 0.5, 2);
    PreDropAudioProcessor p;
    p.prepareToPlay (48000.0, 512);
    std::unique_ptr<juce::AudioProcessorEditor> editor (p.createEditor());
    auto* ed = dynamic_cast<PreDropAudioProcessorEditor*> (editor.get());

    juce::TextButton* riserButton = nullptr;
    for (auto* button : findChildren<juce::TextButton> (*editor))
        if (button->getComponentID() == "riserSource")
            riserButton = button;

    check (ed != nullptr && riserButton != nullptr, "the editor has a riser source pill");
    if (ed == nullptr || riserButton == nullptr)
        return;

    check (riserButton->getButtonText() == "NOISE" && ! riserButton->getToggleState(),
           "it shows the built-in noise by default");

    check (ed->isInterestedInFileDrag ({ riserFile.getFullPathName() }), "dragging one audio file is accepted");
    check (! ed->isInterestedInFileDrag ({ "/tmp/notes.txt" }), "dragging a non-audio file is not");
    check (! ed->isInterestedInFileDrag ({ riserFile.getFullPathName(), riserFile.getFullPathName() }),
           "dragging several files is not");

    // While a file hovers, the face shows a drop target over everything.
    const auto before = render (*editor);
    ed->fileDragEnter ({ riserFile.getFullPathName() }, 10, 10);
    check (pixelsChanged (before, render (*editor)) > 2000, "hovering a file shows the drop overlay");
    ed->fileDragExit ({ riserFile.getFullPathName() });
    check (pixelsChanged (before, render (*editor)) == 0, "leaving removes the overlay again");

    ed->fileDragEnter ({ riserFile.getFullPathName() }, 10, 10);
    ed->filesDropped ({ riserFile.getFullPathName() }, 10, 10);
    check (p.getRiser().getName() == "predrop-editor-riser.wav", "dropping the file loads it as the riser");
    const auto label = riserButton->getButtonText();
    check (label.startsWith ("PRED") && label.endsWith (juce::String::charToString ((juce::juce_wchar) 0x2026)),
           "the button shows the sample's name, shortened to fit (" + label.toStdString() + ")");
    check (riserButton->getToggleState(), "the button lights up while a sample is in use");

    // (The button's menu is a native popup window, which can't be opened
    // headlessly; its "Use built-in noise" item calls clearRiserSample.)
    p.getRiser().clear();
    check (pumpUntil ([&] { return riserButton->getButtonText() == "NOISE"; })
             && ! riserButton->getToggleState(),
           "going back to noise resets the button");

    riserFile.deleteFile();
}

// ---- Riser timing -----------------------------------------------------------
bool same (double a, double b, double tolerance = 1.0e-6) { return std::abs (a - b) <= tolerance; }

void testRiserTiming()
{
    std::printf ("Riser timing:\n");

    RiserTiming t;
    check (same (t.quarterNotesPerBar(), 4.0) && same (t.barSeconds(), 2.0) && same (t.beatSeconds(), 0.5),
           "4/4 at 120: two-second bars of half-second beats");
    t.beatsPerBar = 6;
    t.beatUnit    = 8;
    check (same (t.quarterNotesPerBar(), 3.0) && same (t.beatSeconds(), 0.25), "6/8 bars are three quarter notes of six eighths");
    t = {};
    check (t.wholeBarsIn (4.3) == 2 && t.wholeBarsIn (0.4) == 1 && same (t.barsIn (5.0), 2.5), "bars in a length, and whole bars (at least one)");
    check (same (t.bpmForBars (16.0, 8.0), 120.0) && same (t.bpmForBars (1.0, 64.0), RiserTiming::maxBpm),
           "the tempo that fits a length to a bar count, within limits");
    check (t.loopBarsFor (4.3) == 2 && t.loopBarsFor (1000.0) == RiserTiming::maxLoopBars, "the loop is the whole bars nearest the length");
    t.loopBars = 5;
    check (t.loopBarsFor (4.3) == 5, "unless its bars are set");
    t = {};
    auto other = t;
    other.keepPitch = false;
    check (t == RiserTiming {} && t != other, "timings compare by every setting");

    // A first guess from the file's name, or else its length.
    check (same (RiserTiming::guess ("Big Riser 128 BPM.wav", 15.0).bpm, 128.0), "a tempo in the name (128 BPM)");
    check (same (RiserTiming::guess ("riser_140bpm.wav", 10.0).bpm, 140.0), "a tempo in the name (140bpm)");
    check (same (RiserTiming::guess ("Sweep 8 Bars.wav", 16.0).bpm, 120.0), "a bar count in the name, over the length");
    check (same (RiserTiming::guess ("sweep-4-bar.wav", 6.0).bpm, 160.0), "a bar count in the name (4-bar)");
    check (same (RiserTiming::guess ("whoosh.wav", 7.5).bpm, 128.0), "else the power-of-two bar count nearest 120 (4 bars at 128)");
    check (same (RiserTiming::guess ("riser 999 bpm.wav", 8.0).bpm, 120.0), "an impossible tempo in the name is ignored");
    check (RiserTiming::guess ("x.wav", 0.0) == RiserTiming {}, "nothing to go on: 4/4 at 120");
}

// `seconds` of a sine at `hz`, for a render request.
std::shared_ptr<const juce::AudioBuffer<float>> sineAudio (double sampleRate, double hz, double seconds)
{
    auto audio = std::make_shared<juce::AudioBuffer<float>> (1, (int) std::lround (sampleRate * seconds));
    for (int n = 0; n < audio->getNumSamples(); ++n)
        audio->setSample (0, n, 0.5f * (float) std::sin (juce::MathConstants<double>::twoPi * hz * n / sampleRate));
    return audio;
}

// A tone's frequency, from its rising zero crossings across the middle half.
double frequencyOf (const juce::AudioBuffer<float>& audio, double sampleRate)
{
    const int from = audio.getNumSamples() / 4;
    const int to   = 3 * audio.getNumSamples() / 4;
    int first = -1;
    int last  = -1;
    int crossings = 0;
    for (int n = from + 1; n < to; ++n)
        if (audio.getSample (0, n - 1) < 0.0f && audio.getSample (0, n) >= 0.0f)
        {
            if (first < 0)
                first = n;
            else
                ++crossings;
            last = n;
        }
    return crossings > 0 ? crossings * sampleRate / (last - first) : 0.0;
}

void testRiserRendering()
{
    std::printf ("Riser rendering:\n");
    constexpr double sr = 48000.0;

    // Two 4/4 bars at 120 and a little over, of a 440 Hz tone.
    RiserSource::Request r;
    r.audio      = sineAudio (sr, 440.0, 4.3);
    r.sourceRate = sr;
    r.engineRate = sr;
    r.timing.matchProject = false;

    const auto own = RiserSource::render (r);
    check (own != nullptr && own->tempo <= 0.0 && own->length() > (int) (4.0 * sr),
           "at its own tempo the whole sample plays, at normal speed");

    r.timing.matchProject = true;
    r.hostTempo = 150.0;
    const auto kept = RiserSource::render (r);
    check (kept != nullptr && same (kept->tempo, 150.0) && std::abs (kept->length() - (int) (3.2 * sr)) <= 1,
           "keeping its pitch, two whole bars are stretched to two bars at the project's tempo");
    check (kept != nullptr && std::abs (frequencyOf (kept->audio, sr) - 440.0) < 3.0,
           "and keep their pitch (" + juce::String (kept != nullptr ? frequencyOf (kept->audio, sr) : 0.0, 1).toStdString() + " Hz)");

    r.timing.keepPitch = false;
    const auto tape = RiserSource::render (r);
    check (tape != nullptr && same (tape->tempo, 120.0) && tape->length() == (int) (4.0 * sr),
           "with the pitch following, two whole bars at its own tempo, for the engine to speed up");

    r.timing.keepPitch = true;
    r.hostTempo = 0.0;
    const auto waiting = RiserSource::render (r);
    check (waiting != nullptr && same (waiting->tempo, 120.0), "with no project tempo yet, it plays at its own");

    r.audio = sineAudio (sr, 440.0, 3.8);
    const auto padded = RiserSource::render (r);
    check (padded != nullptr && padded->length() == (int) (4.0 * sr)
               && std::abs (padded->audio.getSample (0, padded->length() - 100)) < 1.0e-6f,
           "a sample a little short of whole bars is padded to them with silence");

    r.timing.loopBars = 3;
    const auto threeBars = RiserSource::render (r);
    r.timing.loopBars = 1;
    const auto oneBar = RiserSource::render (r);
    check (threeBars != nullptr && threeBars->length() == (int) (6.0 * sr) && oneBar != nullptr && oneBar->length() == (int) (2.0 * sr),
           "a set number of bars loops, padded or cut");
    r.timing.loopBars = 0;

    r.engineRate = 44100.0;
    r.hostTempo  = 150.0;
    const auto resampled = RiserSource::render (r);
    check (resampled != nullptr && std::abs (resampled->length() - (int) (3.2 * 44100.0)) <= 2,
           "it is built at the host's sample rate");

    r.audio = nullptr;
    check (RiserSource::render (r) == nullptr, "nothing to render without a sample");
}

// A host playhead in 4/4 at a tempo and position the test moves along.
struct BarPlayHead : juce::AudioPlayHead
{
    double bpm = 120.0;
    double ppq = 0.0;

    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo info;
        info.setTimeInSamples (0);
        info.setIsPlaying (true);
        info.setBpm (bpm);
        info.setPpqPosition (ppq);
        info.setTimeSignature (juce::AudioPlayHead::TimeSignature { 4, 4 });
        info.setPpqPositionOfLastBarStart (std::floor (ppq / 4.0) * 4.0);
        return info;
    }
};

void testRiserFollowsProject()
{
    std::printf ("Riser and the project:\n");

    const auto file = writeWav ("predrop riser 120 BPM.wav", 48000.0, 4.0, 2);
    PreDropAudioProcessor p;
    p.prepareToPlay (48000.0, 512);
    p.getRiser().load (file);
    setParam (p, "amount", 1.0f);

    // Halfway through a bar: the riser waits for the next one (a second away).
    BarPlayHead head;
    head.ppq = 2.0;
    p.setPlayHead (&head);
    juce::MidiBuffer midi;
    juce::AudioBuffer<float> buffer (2, 512);
    int firstPlaying = -1;
    for (int b = 0; b < 100 && firstPlaying < 0; ++b)
    {
        for (int ch = 0; ch < 2; ++ch)
            for (int n = 0; n < 512; ++n)
                buffer.setSample (ch, n, 0.3f * std::sin (0.05f * (float) (b * 512 + n)));
        p.processBlock (buffer, midi);
        head.ppq += 512 * head.bpm / (60.0 * 48000.0);
        if (p.getRiserPlayhead() >= 0.0f)
            firstPlaying = b;
    }
    check (firstPlaying == 93, "the riser starts on the host's next bar line (block " + std::to_string (firstPlaying) + ")");
    check (same (p.getRiser().getHostTempo(), 120.0), "the project's tempo reaches the riser");

    // The project's tempo moves: a bounce re-renders straight away, playback
    // in the background.
    p.setNonRealtime (true);
    head.bpm = 150.0;
    p.processBlock (buffer, midi);
    p.setNonRealtime (false);
    head.bpm = 140.0;
    p.processBlock (buffer, midi);
    p.getRiser().update();
    check (p.getRiser().waitForRender (10000), "a tempo change re-renders in the background");
    p.getRiser().update();   // nothing more to do
    p.processBlock (buffer, midi);
    bool finite = true;
    for (int n = 0; n < 512; ++n)
        finite = finite && std::isfinite (buffer.getSample (0, n));
    check (finite, "and plays on");

    // A bounce starting while a timing change is still rendering in the
    // background renders it there and then. Here: from following the project
    // like tape (150 over 120, 1.25x) to its own speed (1x).
    p.setNonRealtime (true);
    setParam (p, "amount", 0.0f);
    for (int b = 0; b < 10; ++b)
        p.processBlock (buffer, midi);   // the riser stops, back to the top
    auto t = p.getRiser().getTiming();
    t.keepPitch = false;
    p.getRiser().setTiming (t);
    p.processBlock (buffer, midi);
    t.matchProject = false;
    p.getRiser().setTiming (t);          // queued in the background
    setParam (p, "amount", 1.0f);
    for (int b = 0; b < 10; ++b)
        p.processBlock (buffer, midi);
    const float ownSpeed = 5120.0f / (4.0f * 48000.0f);
    check (p.getRiserPlayhead() > 0.9f * ownSpeed && p.getRiserPlayhead() < 1.1f * ownSpeed,
           "a bounce plays the newest timing, not one still rendering");
    p.setNonRealtime (false);
    p.getRiser().waitForRender (10000);

    p.setPlayHead (nullptr);
    file.deleteFile();
}

void testRiserTimingState()
{
    std::printf ("Riser timing (saved):\n");

    const auto file = writeWav ("predrop riser 100 BPM.wav", 48000.0, 4.8, 2);
    PreDropAudioProcessor p;
    p.prepareToPlay (48000.0, 512);
    p.getRiser().load (file);
    auto t = p.getRiser().getTiming();
    check (same (t.bpm, 100.0) && t.matchProject && t.keepPitch, "a loaded sample's tempo is guessed, and it follows the project");
    check (same (p.getRiser().getLengthSeconds(), 4.8, 1.0e-3) && ! p.getRiser().getOutline().high.empty(),
           "its length and outline are there to draw");

    t.beatsPerBar = 3;
    t.keepPitch   = false;
    t.loopBars    = 3;
    p.getRiser().setTiming (t);
    check (p.getRiser().waitForRender (10000) && p.getRiser().getTiming() == t, "the timing can be changed");

    juce::MemoryBlock state;
    p.getStateInformation (state);
    PreDropAudioProcessor restored;
    restored.setStateInformation (state.getData(), (int) state.getSize());
    check (restored.getRiser().getTiming() == t, "the timing is saved with the sample");

    // Sets saved before riser timing existed keep playing as they did.
    auto xml = juce::AudioProcessor::getXmlFromBinary (state.getData(), (int) state.getSize());
    auto* sample = xml != nullptr ? xml->getChildByName (RiserSource::stateTag) : nullptr;
    check (sample != nullptr, "the sample is in the saved state");
    if (sample == nullptr)
        return;
    for (const auto* name : { "bpm", "beatsPerBar", "beatUnit", "matchProject", "keepPitch", "loopBars" })
        sample->removeAttribute (name);
    juce::MemoryBlock oldState;
    juce::AudioProcessor::copyXmlToBinary (*xml, oldState);
    PreDropAudioProcessor old;
    old.setStateInformation (oldState.getData(), (int) oldState.getSize());
    check (! old.getRiser().getTiming().matchProject && same (old.getRiser().getTiming().bpm, 100.0),
           "an older set's riser plays at its own tempo (" + juce::String (old.getRiser().getTiming().bpm).toStdString() + ")");

    file.deleteFile();
}

void testRiserView()
{
    std::printf ("RISER view:\n");

    const auto file = writeWav ("predrop view riser 120 BPM.wav", 48000.0, 4.0, 2);
    PreDropAudioProcessor p;
    p.prepareToPlay (48000.0, 512);
    std::unique_ptr<juce::AudioProcessorEditor> editor (p.createEditor());
    auto* ed   = dynamic_cast<PreDropAudioProcessorEditor*> (editor.get());
    auto* view = findChild<RiserView> (*editor);
    juce::TextButton* effects = nullptr;
    juce::TextButton* tracks  = nullptr;
    juce::TextButton* pill    = nullptr;
    for (auto* b : findChildren<juce::TextButton> (*editor))
    {
        if (b->getButtonText() == "EFFECTS") effects = b;
        if (b->getButtonText() == "TRACKS")  tracks  = b;
        if (b->getComponentID() == "riserSource") pill = b;
    }
    check (ed != nullptr && view != nullptr && effects != nullptr && tracks != nullptr && pill != nullptr,
           "the editor has the RISER view and the pill that opens it");
    if (ed == nullptr || view == nullptr || effects == nullptr || tracks == nullptr || pill == nullptr)
        return;

    check (! view->isVisible(), "the view starts hidden");
    effects->triggerClick();
    pumpMessages (30);
    pill->triggerClick();
    pumpMessages (30);
    check (view->isVisible() && ! effects->isVisible() && ! tracks->isVisible() && view->getY() <= effects->getY(),
           "the riser's source pill opens the RISER view, over the button row");
    check (view->source().getButtonText() == "NOISE" && ! view->tempo().isVisible() && ! view->match().isVisible(),
           "with the built-in noise there is no timing to set");
    check (hasDetail (render (*view)), "the noise view renders");

    view->loadFile (file);
    check (p.getRiser().getName() == file.getFileName() && view->source().getToggleState() && view->tempo().isVisible(),
           "loading a sample shows it, with its timing");
    check (same (view->tempo().getValue(), 120.0) && same (view->bars().getValue(), 2.0) && view->meter().getButtonText() == "4/4",
           "the tempo, bar count and meter shown are the sample's");
    check (view->getStatus() == "NO PROJECT TEMPO", "until the host says, the project's tempo is unknown");
    p.getRiser().setHostTempo (128.0);
    view->refresh();
    check (view->getStatus() == "PROJECT 128 BPM", "then it shows the project's tempo");
    check (hasDetail (render (*view)), "the sample view renders");

    view->tempo().setValue (100.0, juce::sendNotificationSync);
    check (same (p.getRiser().getTiming().bpm, 100.0) && same (view->bars().getValue(), 2.0),
           "BPM sets the sample's tempo; it loops the whole bars nearest its length");
    view->bars().setValue (4.0, juce::sendNotificationSync);
    check (p.getRiser().getTiming().loopBars == 4 && same (p.getRiser().getTiming().bpm, 100.0)
               && same (view->wave().loopSeconds(), 4 * 2.4),
           "BARS sets how many bars loop");
    view->setMeter (3, 4);
    check (p.getRiser().getTiming().beatsPerBar == 3 && view->meter().getButtonText() == "3/4" && same (view->bars().getValue(), 4.0),
           "the meter changes the bars, not how many loop");

    view->match().triggerClick();
    pumpMessages (30);
    check (! p.getRiser().getTiming().matchProject && ! view->keepPitch().isEnabled() && ! view->bars().isEnabled()
               && view->getStatus() == "OWN TEMPO",
           "MATCH PROJECT off: its own tempo; BARS and KEEP PITCH don't apply");
    view->match().triggerClick();
    pumpMessages (30);
    view->keepPitch().triggerClick();
    pumpMessages (30);
    check (p.getRiser().getTiming().matchProject && ! p.getRiser().getTiming().keepPitch && view->keepPitch().isEnabled(),
           "MATCH PROJECT on again; KEEP PITCH off lets the pitch follow");

    // The number chips: drag, scroll, type.
    check (NumberChip::format (128.0) == "128" && NumberChip::format (127.5) == "127.5" && NumberChip::format (99.254) == "99.25",
           "numbers show without trailing zeros");
    auto& chip = view->tempo();
    chip.setValue (120.0, juce::sendNotificationSync);
    chip.mouseDown (mouseAt (chip, { 20.0f, 7.0f }, false));
    chip.mouseDrag (mouseAt (chip, { 20.0f, -33.0f }, true, juce::Point (20.0f, 7.0f)));
    chip.mouseUp (mouseAt (chip, { 20.0f, -33.0f }, true, juce::Point (20.0f, 7.0f)));
    check (same (p.getRiser().getTiming().bpm, 130.0), "dragging up 40 px adds 10 BPM, in whole steps ("
                                                           + juce::String (p.getRiser().getTiming().bpm).toStdString() + ")");
    juce::MouseWheelDetails wheel {};
    wheel.deltaY = 0.2f;
    chip.mouseWheelMove (mouseAt (chip, { 20.0f, 7.0f }, false), wheel);
    check (same (p.getRiser().getTiming().bpm, 131.0), "a wheel notch is one step");
    wheel.deltaY  = 0.03f;
    wheel.isSmooth = true;
    chip.mouseWheelMove (mouseAt (chip, { 20.0f, 7.0f }, false), wheel);
    const bool heldBack = same (p.getRiser().getTiming().bpm, 131.0);
    chip.mouseWheelMove (mouseAt (chip, { 20.0f, 7.0f }, false), wheel);
    check (heldBack && same (p.getRiser().getTiming().bpm, 132.0), "a trackpad's small moves add up to a step");
    wheel.deltaY = 0.0f;
    chip.mouseWheelMove (mouseAt (chip, { 20.0f, 7.0f }, false), wheel);
    chip.entryLabel().setText ("99.5", juce::sendNotificationSync);
    check (same (p.getRiser().getTiming().bpm, 99.5), "a typed value is taken as it is");
    chip.entryLabel().setText ("fast", juce::sendNotificationSync);
    check (same (p.getRiser().getTiming().bpm, 99.5) && chip.entryLabel().getText() == "99.5",
           "typing something that isn't a number leaves the value as it was");

    // The waveform: the loop is whole bars; the playhead shows where it is.
    view->setMeter (4, 4);
    view->tempo().setValue (120.0, juce::sendNotificationSync);
    view->bars().setValue (2.0, juce::sendNotificationSync);
    auto& wave = view->wave();
    check (same (wave.loopSeconds(), 4.0) && same (wave.spanBars(), 2.0), "the drawn loop is the whole bars that play");

    // Dragging the sound stretches it: the point held (a bar in, two seconds)
    // lands on the beat line it's let go near, and the loop keeps its bars.
    const float midY = (float) wave.getHeight() * 0.6f;
    const auto dragWave = [&] (float from, float to)
    {
        wave.mouseDown (mouseAt (wave, { from, midY }, false));
        wave.mouseDrag (mouseAt (wave, { to, midY }, true, juce::Point (from, midY)));
        const double heldSpan = wave.spanBars();
        wave.mouseUp (mouseAt (wave, { to, midY }, true, juce::Point (from, midY)));
        return heldSpan;
    };
    wave.mouseMove (mouseAt (wave, { wave.xOfBars (1.0), midY }, false));
    check (wave.getMouseCursor() == juce::MouseCursor (juce::MouseCursor::DraggingHandCursor), "the sound can be grabbed");
    const double heldSpan = dragWave (wave.xOfBars (1.0), wave.xOfBars (1.5) + 2.0f);
    check (same (p.getRiser().getTiming().bpm, 180.0) && p.getRiser().getTiming().loopBars == 2 && same (heldSpan, 2.0),
           "dragging the sound stretches it onto a beat, the bars held still ("
               + juce::String (p.getRiser().getTiming().bpm).toStdString() + " BPM)");
    check (same (wave.spanBars(), 3.0), "after the drag the view spans the stretched sample");

    // ... and its loop end sets how many bars loop.
    wave.mouseMove (mouseAt (wave, { wave.xOfBars (2.0), midY }, false));
    check (wave.getMouseCursor() == juce::MouseCursor (juce::MouseCursor::LeftRightResizeCursor), "the loop end can be grabbed");
    dragWave (wave.xOfBars (2.0), wave.xOfBars (3.0) - 4.0f);
    check (p.getRiser().getTiming().loopBars == 3 && same (view->bars().getValue(), 3.0), "dragging the loop end sets the bars that loop");

    dragWave (1.0f, wave.xOfBars (2.0));
    check (same (p.getRiser().getTiming().bpm, 180.0), "the very start can't be stretched");
    const auto still = render (*view);
    wave.setPlayhead (0.5f);
    check (same (wave.getPlayhead(), 0.5) && pixelsChanged (still, render (*view)) > 0, "the playhead is drawn");
    view->refresh();
    check (wave.getPlayhead() < 0.0f, "and follows the riser (not playing here)");

    // Many bars: numbered every few, with no beat lines.
    const auto longFile = writeWav ("predrop long riser.wav", 8000.0, 40.0, 1);
    view->loadFile (longFile);
    view->match().triggerClick();   // its own tempo: nothing to stretch
    pumpMessages (30);
    view->tempo().setValue (300.0, juce::sendNotificationSync);
    check (view->bars().getValue() > 40.0 && hasDetail (render (*view)), "a long sample's many bars render");

    editor->setSize (720, 1080);
    check (view->getWidth() > 600 && hasDetail (render (*view)), "the view scales with the editor");

    view->back().triggerClick();
    pumpMessages (30);
    check (! view->isVisible() && effects->isVisible() && effects->getToggleState(), "BACK returns to EFFECTS");

    ed->filesDropped ({ file.getFullPathName() }, 10, 10);
    check (view->isVisible() && p.getRiser().getName() == file.getFileName(), "dropping a sample opens the RISER view on it");
    check (pumpUntil ([&] { return pill->getToggleState(); }), "and the pill under the knob shows it");


    file.deleteFile();
    longFile.deleteFile();
}

// ---- Linking: MAIN on the master, TRACKs on chosen tracks -------------------
juce::AudioProcessor::TrackProperties hostTrack (const juce::String& name)
{
    juce::AudioProcessor::TrackProperties props;
    props.name = name;
    return props;
}

void testLinkHub()
{
    std::printf ("Link hub:\n");
    LinkHub hub;
    const LinkHub::Member a;
    const LinkHub::Member b;

    check (! hub.hasMain() && hub.claimMain (&a) && hub.isMain (&a), "the first instance to claim becomes the main");
    check (! hub.claimMain (&b) && ! hub.isMain (&b), "a second claim is refused while the main exists");
    check (hub.claimMain (&a), "claiming again as the main is fine");

    check (! hub.linkActive(), "with nothing linked the link is idle: the main works on the whole mix");
    hub.addReturn (&b);
    check (hub.linkActive(), "linking a follower activates it");
    hub.releaseMain (&b);
    check (hub.isMain (&a), "only the main itself can release the slot");
    hub.releaseMain (&a);
    check (! hub.hasMain() && ! hub.linkActive(), "releasing the main deactivates the link");
    hub.removeReturn (&b);
    check (hub.claimMain (&b), "the slot is free for the next main");
}

void testLinkedProcessing()
{
    std::printf ("Linked processing:\n");
    using Role = PreDropAudioProcessor::Role;
    using Effect = LinkHub::Effect;

    // A TRACK with no main anywhere passes its audio through untouched.
    {
        PreDropAudioProcessor orphan;
        orphan.getLink().setRole (Role::track);
        orphan.prepareToPlay (48000.0, 512);
        setParam (orphan, "amount", 1.0f);
        check (settledChange (orphan, 512, 20) == 0.0f, "a TRACK with no main passes audio through untouched");
    }

    PreDropAudioProcessor master;
    check (master.getLink().getRole() == Role::main && master.getLink().isMain(), "the first PreDrop is a MAIN and takes the link");
    master.prepareToPlay (48000.0, 512);
    setParam (master, "amount", 1.0f);
    setParam (master, "riserDepth", 0.0f);   // keeps the main's own output comparable
    check (! master.getLink().getHub().linkActive() && settledChange (master, 512, 40) > 0.05f,
           "with nothing linked the main processes the whole mix");

    // Adding PreDrop to tracks is all it takes: they join as TRACKs.
    PreDropAudioProcessor guitar, drums;
    check (guitar.getLink().getRole() == Role::track && drums.getLink().getRole() == Role::track,
           "PreDrops added while a main exists join as TRACKs");
    check (master.getLink().getHub().getTracks().size() == 2 && master.getLink().getHub().linkActive(), "they appear in the main's list");
    check (guitar.getLink().getTrackName() == "Track 1" && drums.getLink().getTrackName() == "Track 2", "unnamed tracks are numbered");

    drums.updateTrackProperties (hostTrack ("Drums"));
    guitar.updateTrackProperties (hostTrack ("Audio 3"));
    guitar.getLink().setTrackName ("Guitar");
    check (drums.getLink().getTrackName() == "Drums", "the host's track name is used");
    check (guitar.getLink().getTrackName() == "Guitar", "a name typed into PreDrop wins over the host's");

    for (auto e : { Effect::hpf, Effect::reverb, Effect::delay })
        drums.getLink().setLinkLevel (e, 0.0f);

    for (auto* p : { &guitar, &drums })
        p->prepareToPlay (48000.0, 512);

    // Linked: tracks apply their effects; the main adds only the riser.
    check (settledChange (master, 512, 40) == 0.0f, "once tracks link, the main leaves high-pass, reverb and delay to them");
    check (settledChange (guitar, 512, 40) > 0.05f, "a track with its effects on follows the main's Amount");
    check (settledChange (drums, 512, 40) == 0.0f, "a track with every effect off is untouched");

    drums.getLink().setLinkLevel (Effect::reverb, 1.0f);
    check (settledChange (drums, 512, 40) > 0.01f, "raising one effect's level for a track applies it");

    // A track's level is its share of the main's depth: two tracks fed the same
    // signal, reverb only, one at 100% and one at 50%, differ by exactly half.
    {
        PreDropAudioProcessor full, half;
        for (auto* p : { &full, &half })
        {
            p->getLink().setRole (Role::track);
            p->getLink().setLinkLevel (Effect::hpf, 0.0f);
            p->getLink().setLinkLevel (Effect::delay, 0.0f);
            p->prepareToPlay (48000.0, 512);
        }
        half.getLink().setLinkLevel (Effect::reverb, 0.5f);
        const float fullReverb = settledChange (full, 512, 60);
        const float halfReverb = settledChange (half, 512, 60);
        check (fullReverb > 0.01f && approx (halfReverb / fullReverb, 0.5f, 0.02f),
               "a track at 50% gets half the reverb of one at 100% (ratio "
                 + std::to_string (halfReverb / fullReverb).substr (0, 5) + ")");
    }

    setParam (master, "amount", 0.0f);
    settledChange (guitar, 512, 400);                        // past the downlifter (2 bars at 120 BPM) and the ramps
    check (settledChange (guitar, 512, 20) == 0.0f, "Amount at 0 on the main returns the tracks to dry");

    // A TRACK's effects ring on for as long as the main's settings make them.
    setParam (master, "delayNote", 12.0f);
    setParam (master, "delayFeedback", 0.9f);
    setParam (guitar, "delayFeedback", 0.0f);
    settledChange (master, 512, 1);   // the main publishes its settings as it plays
    check (approx ((float) guitar.getTailLengthSeconds(), (float) master.getTailLengthSeconds(), 1.0e-3f)
             && guitar.getTailLengthSeconds() > 100.0,
           "a TRACK reports the main's tail (a 1/1 delay at 90% FEEDBACK), not its own settings' ("
               + std::to_string (guitar.getTailLengthSeconds()) + " s, the main " + std::to_string (master.getTailLengthSeconds()) + " s)");
    setParam (master, "delayNote", 6.0f);
    setParam (master, "delayFeedback", 0.6f);
    setParam (guitar, "delayFeedback", 0.6f);

    // Roles survive a save / reload, and so do a track's name and switches.
    juce::MemoryBlock state;
    drums.getStateInformation (state);
    PreDropAudioProcessor reloaded;
    reloaded.setStateInformation (state.getData(), (int) state.getSize());
    check (reloaded.getLink().getRole() == Role::track && approx (reloaded.getLink().getLinkLevel (Effect::reverb), 1.0f, 1.0e-6f)
             && approx (reloaded.getLink().getLinkLevel (Effect::delay), 0.0f, 1.0e-6f) && master.getLink().getHub().getTracks().size() == 3,
           "a reloaded TRACK relinks with its levels");

    // A second MAIN (chosen explicitly) works on its own until the first steps down.
    PreDropAudioProcessor second;
    second.getLink().setRole (Role::main);
    check (! second.getLink().isMain(), "a second MAIN does not take over the link");
    master.getLink().setRole (Role::track);
    check (pumpUntil ([&] { return second.getLink().isMain(); }), "when the main steps down, another MAIN takes the link");
}

// Counts a parameter's changes and the host gestures around them.
struct GestureCounter : juce::AudioProcessorParameter::Listener
{
    int begins = 0, ends = 0, changes = 0;
    void parameterValueChanged (int, float) override { ++changes; }
    void parameterGestureChanged (int, bool starting) override { ++(starting ? begins : ends); }
};

void testLinkingEditors()
{
    std::printf ("Linking editors:\n");
    using Role = PreDropAudioProcessor::Role;
    using Effect = LinkHub::Effect;

    PreDropAudioProcessor master, guitar, keys;
    guitar.getLink().setRole (Role::track);
    keys.getLink().setRole (Role::track);
    guitar.getLink().setTrackName ("Guitar");
    keys.getLink().setTrackName ("Keys");
    setParam (master, "amount", 0.7f);

    std::unique_ptr<juce::AudioProcessorEditor> mainEditor (master.createEditor());
    juce::TextButton* roleButton = nullptr;
    juce::TextButton* tracksButton = nullptr;
    for (auto* b : findChildren<juce::TextButton> (*mainEditor))
    {
        if (b->getButtonText() == "MAIN")   roleButton = b;
        if (b->getButtonText() == "TRACKS") tracksButton = b;
    }
    auto* matrix = findChild<TrackMatrix> (*mainEditor);
    check (roleButton != nullptr && tracksButton != nullptr && matrix != nullptr,
           "the main shows a MAIN pill, a TRACKS button and the tracks panel");
    if (roleButton == nullptr || tracksButton == nullptr || matrix == nullptr)
        return;

    tracksButton->triggerClick();
    pumpMessages (40);
    check (matrix->isVisible() && ! findChild<BuildUpCurve> (*mainEditor)->isVisible(), "TRACKS opens the panel in the curve's place");
    matrix->refresh();
    check (hasDetail (render (*matrix)), "the panel lists the linked tracks");

    click (*matrix, matrix->cell (1, Effect::reverb).getCentre());
    check (guitar.getLink().getLinkLevel (Effect::reverb) == 0.0f && keys.getLink().getLinkLevel (Effect::reverb) == 1.0f,
           "clicking a track's REV level turns reverb off for that track only");
    click (*matrix, matrix->cell (1, Effect::reverb).getCentre());
    check (guitar.getLink().getLinkLevel (Effect::reverb) == 1.0f, "clicking it again brings it back to 100%");

    // Dragging a cell down by 30 px (half the 60 px travel) sets it to 50%,
    // as one gesture for the host however many moves it takes.
    GestureCounter guitarDelay;
    auto* guitarDelayParam = guitar.getState().getParameter ("trackDelay");
    guitarDelayParam->addListener (&guitarDelay);
    const auto delayCell = matrix->cell (1, Effect::delay).getCentre();
    matrix->mouseDown (mouseAt (*matrix, delayCell, false));
    for (float y : { 10.0f, 20.0f, 30.0f })
        matrix->mouseDrag (mouseAt (*matrix, delayCell.translated (0.0f, y), true, delayCell));
    check (guitarDelay.begins == 1 && guitarDelay.ends == 0 && guitarDelay.changes >= 3,
           "a drag opens one gesture for all its moves");
    matrix->mouseUp (mouseAt (*matrix, delayCell.translated (0.0f, 30.0f), true, delayCell));
    check (guitarDelay.begins == 1 && guitarDelay.ends == 1, "and closes it when the mouse goes up");
    guitarDelayParam->removeListener (&guitarDelay);
    check (approx (guitar.getLink().getLinkLevel (Effect::delay), 0.5f, 0.02f) && keys.getLink().getLinkLevel (Effect::delay) == 1.0f,
           "dragging a track's DLY level sets it (to "
             + std::to_string (guitar.getLink().getLinkLevel (Effect::delay)).substr (0, 4) + ")");
    matrix->mouseDoubleClick (mouseAt (*matrix, delayCell, false, std::nullopt, 2));
    check (guitar.getLink().getLinkLevel (Effect::delay) == 1.0f, "double-clicking a level resets it to 100%");

    click (*matrix, matrix->cell (0, Effect::delay).getCentre());
    check (guitar.getLink().getLinkLevel (Effect::delay) == 0.0f && keys.getLink().getLinkLevel (Effect::delay) == 0.0f,
           "clicking ALL turns a column off for every track");
    click (*matrix, matrix->cell (0, Effect::delay).getCentre());
    check (guitar.getLink().getLinkLevel (Effect::delay) == 1.0f && keys.getLink().getLinkLevel (Effect::delay) == 1.0f, "and back to 100%");

    const auto allHpf = matrix->cell (0, Effect::hpf).getCentre();
    matrix->mouseDown (mouseAt (*matrix, allHpf, false));
    matrix->mouseDrag (mouseAt (*matrix, allHpf.translated (0.0f, 45.0f), true, allHpf));
    matrix->mouseUp (mouseAt (*matrix, allHpf.translated (0.0f, 45.0f), true, allHpf));
    check (approx (guitar.getLink().getLinkLevel (Effect::hpf), 0.25f, 0.02f) && approx (keys.getLink().getLinkLevel (Effect::hpf), 0.25f, 0.02f),
           "dragging ALL sets a column for every track");
    matrix->refresh();
    check (hasDetail (render (*mainEditor)), "the main renders with the tracks list");

    // More tracks than fit: the list scrolls with the mouse wheel.
    std::array<PreDropAudioProcessor, 3> more;
    for (auto& extra : more)
        extra.getLink().setRole (Role::track);
    matrix->refresh();
    const auto top = render (*matrix);
    juce::MouseWheelDetails wheel {};
    wheel.deltaY = -1.0f;
    matrix->mouseWheelMove (mouseAt (*matrix, { 20.0f, 60.0f }, false), wheel);
    check (pixelsChanged (top, render (*matrix)) > 100, "a long track list scrolls");

    // A second MAIN explains that another instance holds the link.
    PreDropAudioProcessor otherMain;
    otherMain.getLink().setRole (Role::main);
    std::unique_ptr<juce::AudioProcessorEditor> otherEditor (otherMain.createEditor());
    if (auto* otherMatrix = findChild<TrackMatrix> (*otherEditor))
    {
        otherMatrix->setBounds (matrix->getBounds());
        click (*otherMatrix, otherMatrix->cell (1, Effect::reverb).getCentre());
        check (guitar.getLink().getLinkLevel (Effect::reverb) == 1.0f && hasDetail (render (*otherMatrix)),
               "a MAIN that isn't the link shows why and ignores clicks");
    }

    // A TRACK's face: the main's Amount on a read-only knob, its own switches.
    std::unique_ptr<juce::AudioProcessorEditor> trackEditor (guitar.createEditor());
    auto* panel = findChild<TrackPanel> (*trackEditor);
    const auto sliders = findChildren<juce::Slider> (*trackEditor);
    check (panel != nullptr && panel->isVisible() && ! sliders.empty(), "a TRACK shows its link panel");
    if (panel == nullptr || sliders.empty())
        return;

    pumpMessages (60);
    check (approx ((float) sliders[0]->getValue(), 0.7f, 1.0e-3f), "a TRACK's knob shows the main's Amount");
    check (panel->nameLabel().getText() == "Guitar", "a TRACK shows its name");

    panel->nameLabel().setText ("Lead Guitar", juce::sendNotificationSync);
    check (guitar.getLink().getTrackName() == "Lead Guitar", "renaming in the panel renames the track in the main's list");

    panel->levelKnob (Effect::reverb).setValue (0.3, juce::sendNotificationSync);
    check (approx (guitar.getLink().getLinkLevel (Effect::reverb), 0.3f, 1.0e-3f), "a TRACK's own REVERB knob sets its level");
    setParam (guitar, "trackDelay", 0.6f);
    check (pumpUntil ([&] { return std::abs (panel->levelKnob (Effect::delay).getValue() - 0.6) < 1.0e-3; }),
           "a level changed from the main moves the TRACK's knob");
    check (hasDetail (render (*trackEditor)), "a TRACK renders its face");

    // Changing the role (the pill opens a native menu, chosen here directly)
    // swaps the face over on the editor's next tick.
    master.getLink().setRole (Role::track);
    check (pumpUntil ([&] { return roleButton->getButtonText() == "TRACK"; })
             && findChild<TrackPanel> (*mainEditor)->isVisible() && ! tracksButton->isVisible(),
           "becoming a TRACK swaps to the track face");
    master.getLink().setRole (Role::returnTrack);
    check (pumpUntil ([&] { return roleButton->getButtonText() == "RETURN"; })
             && findChild<TrackPanel> (*mainEditor)->isVisible() && ! findChild<TrackPanel> (*mainEditor)->nameLabel().isVisible()
             && ! findChildren<juce::Slider> (*mainEditor)[1]->isEnabled(),
           "becoming a RETURN shows the sends panel, with Mix locked to wet");
    check (hasDetail (render (*mainEditor)), "a RETURN renders its face");
    master.getLink().setRole (Role::main);
    check (pumpUntil ([&] { return roleButton->getButtonText() == "MAIN"; })
             && tracksButton->isVisible() && findChildren<juce::Slider> (*mainEditor)[1]->isEnabled(),
           "and back to MAIN");
}

void testReturnRole()
{
    std::printf ("RETURN role:\n");
    using Role = PreDropAudioProcessor::Role;
    using Effect = LinkHub::Effect;

    // With no main yet, a RETURN is silent.
    PreDropAudioProcessor fx;
    fx.getLink().setRole (Role::returnTrack);
    fx.prepareToPlay (48000.0, 512);
    auto& hub = fx.getLink().getHub();
    check (fx.getLink().followsMain() && hub.numReturns() == 1 && hub.getTracks().empty(),
           "a RETURN links as a return, not as a row in the track list");
    check (settledOutputRms (fx, 512, 40) == 0.0f, "with no main a return is silent");

    PreDropAudioProcessor master;
    check (master.getLink().isMain() && hub.linkActive(), "a MAIN added later takes the link with the return on it");
    master.prepareToPlay (48000.0, 512);
    setParam (master, "amount", 1.0f);
    check (settledOutputRms (fx, 512, 60) > 0.01f, "linked, a return adds reverb and delay to what is sent");

    // Wet only: the send itself never comes out of the return, even with Mix down.
    setParam (fx, "mix", 0.0f);
    check (settledChange (fx, 512, 40) > 0.1f, "a return ignores Mix: it stays fully wet");
    fx.getLink().setLinkLevel (Effect::reverb, 0.0f);
    fx.getLink().setLinkLevel (Effect::delay, 0.0f);
    settledOutputRms (fx, 512, 10);   // let the ramps settle to off
    check (settledOutputRms (fx, 512, 20) == 0.0f, "with its reverb and delay at 0 a return is silent: no dry leaks through");

    juce::MemoryBlock state;
    fx.getStateInformation (state);
    PreDropAudioProcessor reloaded;
    reloaded.setStateInformation (state.getData(), (int) state.getSize());
    check (reloaded.getLink().getRole() == Role::returnTrack && hub.numReturns() == 2, "a reloaded RETURN relinks");

    fx.getLink().setRole (Role::main);
    check (hub.numReturns() == 1, "switching a RETURN to another role unlinks it");

    // The main's panel says how many returns are linked.
    TrackMatrix matrix (master);
    matrix.setBounds (0, 0, 308, 114);
    matrix.refresh();
    check (hasDetail (render (matrix)), "with only returns linked the panel explains the sends");
}

void testEmptyTrackList()
{
    std::printf ("Empty track list:\n");
    PreDropAudioProcessor master;
    TrackMatrix matrix (master);
    matrix.setBounds (0, 0, 308, 114);
    matrix.refresh();
    check (! master.getLink().getHub().linkActive() && hasDetail (render (matrix)),
           "with nothing linked the panel says the whole mix is processed, and how to pick tracks");
}

// ---- Effect plug-ins: a VST3 as the reverb or delay ---------------------------
// PreDrop's own VST3 build stands in for a third-party effect: at its default
// Amount of 0 it passes audio through bit for bit, so as the "reverb" its wet
// output is exactly the signal, which makes the expected result exact.

// Largest |out - factor x in| over the last of `blocks` sine blocks.
float deviationFrom (PreDropAudioProcessor& p, float factor, int blocks)
{
    juce::MidiBuffer midi;
    float worst = 0.0f;
    for (int b = 0; b < blocks; ++b)
    {
        juce::AudioBuffer<float> in (2, 512);
        for (int ch = 0; ch < 2; ++ch)
            for (int n = 0; n < 512; ++n)
                in.setSample (ch, n, 0.5f * std::sin (0.05f * (float) (b * 512 + n)));
        auto out = in;
        p.processBlock (out, midi);
        if (b == blocks - 1)
            for (int ch = 0; ch < 2; ++ch)
                for (int n = 0; n < 512; ++n)
                    worst = std::max (worst, std::abs (out.getSample (ch, n) - factor * in.getSample (ch, n)));
    }
    return worst;
}

// Counts the host being told that something saved with the project changed.
// A stand-in for what PreDrop's own VST3 can't show as a hosted plug-in: it
// notes the position the playhead gives each block, and has a knob, a mode
// switch hosts can't automate, and two readouts it moves itself as it plays
// (a level, like a VST3's output parameter, and a gain-reduction meter).
struct StandInPlugin final : juce::AudioPluginInstance
{
    struct Parameter final : juce::AudioPluginInstance::HostedParameter
    {
        Parameter (const char* parameterId, bool automatable, Category kind)
            : id (parameterId), canAutomate (automatable), category (kind) {}

        float getValue() const override                                  { return value; }
        void setValue (float newValue) override                          { value = newValue; }
        float getDefaultValue() const override                           { return 0.0f; }
        juce::String getName (int maximumLength) const override         { return id.substring (0, maximumLength); }
        juce::String getLabel() const override                           { return {}; }
        float getValueForText (const juce::String& text) const override { return text.getFloatValue(); }
        bool isAutomatable() const override                              { return canAutomate; }
        Category getCategory() const override                            { return category; }
        juce::String getParameterID() const override                     { return id; }

        const juce::String id;
        const bool         canAutomate;
        const Category     category;
        std::atomic<float> value { 0.0f };
    };

    StandInPlugin()
        : AudioPluginInstance (BusesProperties().withInput  ("In",  juce::AudioChannelSet::stereo())
                                                .withOutput ("Out", juce::AudioChannelSet::stereo()))
    {
        using C = juce::AudioProcessorParameter::Category;
        addHostedParameter (std::make_unique<Parameter> ("knob", true, C::genericParameter));
        addHostedParameter (std::make_unique<Parameter> ("mode", false, C::genericParameter));
        addHostedParameter (std::make_unique<Parameter> ("level", false, C::genericParameter));
        addHostedParameter (std::make_unique<Parameter> ("reduction", true, C::compressorLimiterGainReductionMeter));
        positions.reserve (64);
    }

    juce::AudioProcessorParameter& knob() const      { return *getParameters()[0]; }
    juce::AudioProcessorParameter& mode() const      { return *getParameters()[1]; }

    void processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) override
    {
        if (auto* head = getPlayHead())
            if (const auto position = head->getPosition())
                positions.push_back (*position);

        ++blocks;
        const float reading = (blocks % 2 == 0) ? 0.25f : 0.75f;
        getParameters()[2]->setValueNotifyingHost (reading);
        getParameters()[3]->setValueNotifyingHost (1.0f - reading);
        buffer.clear();
    }

    void fillInPluginDescription (juce::PluginDescription& description) const override
    {
        description.name = description.descriptiveName = "Stand-in";
        description.pluginFormatName  = "Test";
        description.fileOrIdentifier  = "stand-in";
        description.numInputChannels  = 2;
        description.numOutputChannels = 2;
    }

    const juce::String getName() const override                  { return "Stand-in"; }
    void prepareToPlay (double, int) override                    {}
    void releaseResources() override                             {}
    double getTailLengthSeconds() const override                 { return 0.0; }
    bool acceptsMidi() const override                            { return false; }
    bool producesMidi() const override                           { return false; }
    juce::AudioProcessorEditor* createEditor() override          { return nullptr; }
    bool hasEditor() const override                              { return false; }
    int getNumPrograms() override                                { return 1; }
    int getCurrentProgram() override                             { return 0; }
    void setCurrentProgram (int) override                        {}
    const juce::String getProgramName (int) override             { return {}; }
    void changeProgramName (int, const juce::String&) override   {}
    void getStateInformation (juce::MemoryBlock&) override       {}
    void setStateInformation (const void*, int) override         {}

    std::vector<juce::AudioPlayHead::PositionInfo> positions;
    int blocks = 0;
};

struct StateChangeCounter : juce::AudioProcessorListener
{
    std::atomic<int> count { 0 };
    void audioProcessorParameterChanged (juce::AudioProcessor*, int, float) override {}
    void audioProcessorChanged (juce::AudioProcessor*, const ChangeDetails& details) override
    {
        if (details.nonParameterStateChanged)
            ++count;
    }
};

void testHostHearsOfChanges()
{
    std::printf ("The host hears of changes that aren't parameters:\n");
    using Slot = PreDropAudioProcessor::EffectSlot;

    PreDropAudioProcessor p;
    p.prepareToPlay (48000.0, 512);
    StateChangeCounter counter;
    p.addListener (&counter);

    // Whether `change` gets the host told (the processor's timer passes it on).
    const auto tells = [&] (auto&& change)
    {
        pumpMessages (150);   // anything already on its way
        const int before = counter.count.load();
        change();
        return pumpUntil ([&] { return counter.count.load() > before; });
    };
    const auto staysQuiet = [&] (auto&& change)
    {
        pumpMessages (150);
        const int before = counter.count.load();
        change();
        pumpMessages (400);
        return counter.count.load() == before;
    };

    const auto wav = writeWav ("predrop-dirty-riser.wav", 48000.0, 1.0, 2, false);
    check (tells ([&] { p.getRiser().load (wav); }), "loading a riser sample");
    check (tells ([&]
    {
        auto timing = p.getRiser().getTiming();
        timing.bpm = timing.bpm > 100.0 ? 90.0 : 140.0;
        p.getRiser().setTiming (timing);
    }), "changing its BPM");

    juce::MemoryBlock withSample;
    p.getStateInformation (withSample);
    check (tells ([&] { p.getRiser().clear(); }), "going back to the noise riser");
    check (tells ([&] { p.getLink().setTrackName ("Lead"); }), "naming the track");
    check (tells ([&] { p.getPresets().loadInit(); }), "loading a preset (the init one)");
    check (tells ([&] { p.getEffectPlugins().useBuiltIn (Slot::reverb); }), "choosing the built-in reverb");

    // Opening a project isn't a change.
    check (staysQuiet ([&] { p.setStateInformation (withSample.getData(), (int) withSample.getSize()); }),
           "restoring a saved state (with a riser sample) says nothing");
    juce::AudioBuffer<float> silence (2, 512);
    silence.clear();
    juce::MidiBuffer midi;
    check (staysQuiet ([&] { p.processBlock (silence, midi); }), "nor does playing");

    // A hosted plug-in moving its own readouts as it plays isn't an edit
    // either. The user changing its settings is, automatable or not.
    {
        auto standIn = std::make_unique<StandInPlugin>();
        auto* plugin = standIn.get();
        check (tells ([&] { p.getEffectPlugins().adopt (Slot::reverb, std::move (standIn)); }), "putting a plug-in in a slot");
        check (staysQuiet ([&]
               {
                   for (int i = 0; i < 8; ++i)
                       p.processBlock (silence, midi);
               }) && plugin->blocks >= 8,
               "nor does playing a hosted plug-in that moves its level and gain-reduction readouts ("
                   + std::to_string (plugin->blocks) + " blocks)");
        check (tells ([&] { plugin->knob().setValueNotifyingHost (0.7f); }), "turning a hosted plug-in's knob");
        check (tells ([&]
               {
                   auto& mode = plugin->mode();
                   mode.beginChangeGesture();
                   mode.setValueNotifyingHost (1.0f);
                   mode.endChangeGesture();
               }), "switching a setting of its that hosts can't automate");
        p.getEffectPlugins().useBuiltIn (Slot::reverb);
    }

    const juce::File vst3 (PREDROP_TEST_VST3);
    if (vst3.exists())
    {
        check (tells ([&] { p.getEffectPlugins().load (Slot::delay, vst3); }), "loading a VST3 into a slot");
        auto* hosted = p.getEffectPlugins().getInstance (Slot::delay);
        auto* knob   = hosted != nullptr && ! hosted->getParameters().isEmpty() ? hosted->getParameters()[0] : nullptr;
        check (knob != nullptr && tells ([&] { knob->setValueNotifyingHost (knob->getValue() > 0.5f ? 0.2f : 0.8f); }),
               "turning a knob in the hosted plug-in");

        juce::MemoryBlock withPlugin;
        p.getStateInformation (withPlugin);
        PreDropAudioProcessor reopened;
        StateChangeCounter reopenedCounter;
        reopened.addListener (&reopenedCounter);
        reopened.setStateInformation (withPlugin.getData(), (int) withPlugin.getSize());
        pumpMessages (400);
        check (reopenedCounter.count.load() == 0 && reopened.getEffectPlugins().getName (Slot::delay).isNotEmpty(),
               "reopening a set with a hosted plug-in says nothing");
        reopened.removeListener (&reopenedCounter);
    }

    p.removeListener (&counter);
    wav.deleteFile();
}

void testEffectPlugins()
{
    std::printf ("Effect plug-ins:\n");
    using Slot = PreDropAudioProcessor::EffectSlot;

    const juce::File vst3 (PREDROP_TEST_VST3);
    check (vst3.exists(), "PreDrop's own VST3 (the stand-in plug-in) has been built");
    if (! vst3.exists())
        return;

    PreDropAudioProcessor p;
    p.prepareToPlay (48000.0, 512);
    setParam (p, "amount", 1.0f);
    for (auto* id : { "hpfDepth", "delayDepth", "riserDepth" })
        setParam (p, id, 0.0f);

    check (p.getEffectPlugins().getName (Slot::reverb).isEmpty() && p.getEffectPlugins().getName (Slot::delay).isEmpty(),
           "reverb and delay start as the built-in effects");

    const auto error = p.getEffectPlugins().load (Slot::reverb, vst3);
    check (error.isEmpty() && p.getEffectPlugins().getName (Slot::reverb) == "ZandersPreDrop",
           "a VST3 loads into the reverb slot (" + (error.isEmpty() ? juce::String ("ok") : error).toStdString() + ")");

    const float deviation = deviationFrom (p, 1.5f, 40);
    check (deviation < 1.0e-4f, "the plug-in comes in at the calibrated reverb level: dry + 0.5 x its output (off by "
                                  + std::to_string (deviation) + ")");
    check (p.getEffectPlugins().leaksDry (Slot::reverb), "a plug-in passing its dry signal through is flagged (set it to 100% wet)");

    // Saved with the set, plug-in settings included.
    juce::MemoryBlock state;
    p.getStateInformation (state);
    PreDropAudioProcessor reopened;
    reopened.setStateInformation (state.getData(), (int) state.getSize());
    check (reopened.getEffectPlugins().getName (Slot::reverb) == "ZandersPreDrop" && reopened.getEffectPlugins().getName (Slot::delay).isEmpty(),
           "a reopened set has its plug-in back");

    // Saved settings declaring more than they carry are refused unread: the
    // plug-in still loads, from its own defaults.
    {
        auto damaged = juce::AudioProcessor::getXmlFromBinary (state.getData(), (int) state.getSize());
        auto* plugins = damaged != nullptr ? damaged->getChildByName ("EFFECT_PLUGINS") : nullptr;
        auto* damagedSlot = plugins != nullptr ? plugins->getChildByName ("SLOT") : nullptr;
        juce::MemoryBlock damagedState;
        if (damagedSlot != nullptr)
        {
            damagedSlot->setAttribute ("state", "999999999.AAAA");
            juce::AudioProcessor::copyXmlToBinary (*damaged, damagedState);
        }
        PreDropAudioProcessor fromDamaged;
        fromDamaged.setStateInformation (damagedState.getData(), (int) damagedState.getSize());
        check (damagedSlot != nullptr && fromDamaged.getEffectPlugins().getName (Slot::reverb) == "ZandersPreDrop",
               "a plug-in whose saved settings declare 1 GB but carry 3 bytes loads with its defaults");
    }

    // A host restoring on another thread leaves the plug-ins for the message
    // thread to load. A restore there in the meantime is the newer one: the
    // waiting one must neither be saved in its place nor load over it later.
    {
        juce::MemoryBlock builtInState;
        PreDropAudioProcessor().getStateInformation (builtInState);
        std::thread ([&] { reopened.setStateInformation (state.getData(), (int) state.getSize()); }).join();
        reopened.setStateInformation (builtInState.getData(), (int) builtInState.getSize());
        juce::MemoryBlock resavedState;
        reopened.getStateInformation (resavedState);
        const auto resavedXml = juce::AudioProcessor::getXmlFromBinary (resavedState.getData(), (int) resavedState.getSize());
        check (resavedXml != nullptr && resavedXml->getChildByName ("EFFECT_PLUGINS") == nullptr,
               "a restore on the message thread replaces one still waiting: saving then saves the newer one");
        pumpMessages (100);
        check (reopened.getEffectPlugins().getName (Slot::reverb).isEmpty(),
               "and the older one doesn't load over it afterwards");
    }

    // On a computer without the plug-in: the built-in plays, and the plug-in's
    // settings are kept, so saving there doesn't lose them.
    auto xml = juce::AudioProcessor::getXmlFromBinary (state.getData(), (int) state.getSize());
    auto* saved = xml != nullptr ? xml->getChildByName ("EFFECT_PLUGINS") : nullptr;
    check (saved != nullptr, "the plug-in is saved in the state");
    if (saved == nullptr)
        return;
    auto* slotXml = saved->getChildByName ("SLOT");
    slotXml->setAttribute ("description", slotXml->getStringAttribute ("description")
                                              .replace (vst3.getFullPathName(), "/nowhere/NotInstalled.vst3"));
    juce::MemoryBlock elsewhereState;
    juce::AudioProcessor::copyXmlToBinary (*xml, elsewhereState);
    PreDropAudioProcessor elsewhere;
    elsewhere.setStateInformation (elsewhereState.getData(), (int) elsewhereState.getSize());
    check (elsewhere.getEffectPlugins().getName (Slot::reverb).isEmpty() && elsewhere.getEffectPlugins().getMissingName (Slot::reverb) == "ZandersPreDrop",
           "a plug-in that isn't installed falls back to the built-in, named as missing");
    juce::MemoryBlock resaved;
    elsewhere.getStateInformation (resaved);
    auto resavedXml = juce::AudioProcessor::getXmlFromBinary (resaved.getData(), (int) resaved.getSize());
    check (resavedXml != nullptr && resavedXml->getChildByName ("EFFECT_PLUGINS") != nullptr,
           "saving there keeps the missing plug-in and its settings");

    // The delay slot works the same way, and either goes back to built-in.
    check (p.getEffectPlugins().load (Slot::delay, vst3).isEmpty() && p.getEffectPlugins().getName (Slot::delay) == "ZandersPreDrop",
           "a VST3 loads into the delay slot too");
    p.getEffectPlugins().useBuiltIn (Slot::reverb);
    p.getEffectPlugins().useBuiltIn (Slot::delay);
    check (p.getEffectPlugins().getName (Slot::reverb).isEmpty() && p.getEffectPlugins().getName (Slot::delay).isEmpty(),
           "both slots go back to the built-in effects");

    const auto text = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("predrop-not-a-plugin.txt");
    text.replaceWithText ("not a plug-in");
    check (p.getEffectPlugins().load (Slot::reverb, text).isNotEmpty() && p.getEffectPlugins().getName (Slot::reverb).isEmpty(),
           "a file that isn't a plug-in is refused, leaving the built-in");
    check (p.getEffectPlugins().load (Slot::reverb, juce::File ("/no/such/Plugin.vst3")).contains ("could not be found"),
           "a missing file is refused");
    text.deleteFile();

    // The EFFECTS panel's slot pills show what is loaded.
    p.getEffectPlugins().load (Slot::reverb, vst3);
    std::unique_ptr<juce::AudioProcessorEditor> editor (p.createEditor());
    std::vector<EffectSlotButton*> pills;
    for (auto* child : editor->getChildren())
        if (auto* pill = dynamic_cast<EffectSlotButton*> (child))
            pills.push_back (pill);
    check (pills.size() == 2, "the EFFECTS panel has REV and DLY slot pills");
    if (pills.size() == 2)
    {
        pills[0]->refresh();
        pills[1]->refresh();
        check (pills[0]->getButtonText().startsWith ("ZAN") && pills[0]->getToggleState()
                 && pills[1]->getButtonText() == "BUILT-IN",
               "they show the loaded plug-in and the built-in one (" + pills[0]->getButtonText().toStdString() + ")");
    }
    check (juce::File::isAbsolutePath (vst3.getFullPathName()) && ! EffectPlugins::findInstalledVst3().contains (vst3),
           "PreDrop itself is left out of the plug-in list");

    if (pills.size() == 2)
    {
        // Picking from the pill's menu (acted on directly; the menu is a native window).
        pills[1]->loadPlugin (vst3, false);
        check (p.getEffectPlugins().getName (Slot::delay) == "ZandersPreDrop" && pills[1]->getToggleState(),
               "loading from the DLY pill puts the plug-in in the delay slot");
        pills[1]->choose (EffectSlotButton::builtInId);
        check (p.getEffectPlugins().getName (Slot::delay).isEmpty() && pills[1]->getButtonText() == "BUILT-IN",
               "choosing Built-in from the menu goes back to the built-in delay");
        pills[1]->choose (EffectSlotButton::firstPluginId + 9999);
        check (p.getEffectPlugins().getName (Slot::delay).isEmpty(), "a stale menu choice does nothing");

        // The menu: Built-in ticked while nothing is loaded, plus a window item once one is.
        const auto itemIds = [] (juce::PopupMenu menu)
        {
            std::vector<std::pair<int, bool>> ids;   // id, ticked
            for (juce::PopupMenu::MenuItemIterator it (menu); it.next();)
                ids.emplace_back (it.getItem().itemID, it.getItem().isTicked);
            return ids;
        };
        const auto has = [] (const std::vector<std::pair<int, bool>>& ids, int id, bool ticked)
        {
            return std::find (ids.begin(), ids.end(), std::pair { id, ticked }) != ids.end();
        };
        const auto builtInMenu = itemIds (pills[1]->buildMenu());
        check (has (builtInMenu, EffectSlotButton::builtInId, true) && has (builtInMenu, EffectSlotButton::browseId, false)
                 && ! has (builtInMenu, EffectSlotButton::windowId, false),
               "the menu ticks Built-in and offers a file browser");
        const auto loadedMenu = itemIds (pills[0]->buildMenu());
        check (has (loadedMenu, EffectSlotButton::builtInId, false) && has (loadedMenu, EffectSlotButton::windowId, false),
               "with a plug-in loaded it offers the plug-in's window");

        // The warnings: a plug-in passing its dry signal, and one not installed here.
        deviationFrom (p, 1.5f, 40);   // the stand-in passes everything: it leaks dry
        pills[0]->refresh();
        check (pills[0]->getButtonText().contains ("100% WET"), "a dry-leaking plug-in's pill says to set it 100% wet");

        std::unique_ptr<juce::AudioProcessorEditor> elsewhereEditor (elsewhere.createEditor());
        if (auto* pill = findChild<EffectSlotButton> (*elsewhereEditor))   // the reverb's, added first
        {
            pill->refresh();
            check (pill->getButtonText() == "MISSING", "a missing plug-in's pill says so");
        }
    }
}

// A host playhead reporting a fixed tempo, to see it reach a hosted plug-in.
struct FixedTempoPlayHead : juce::AudioPlayHead
{
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo info;
        info.setTimeInSamples (0);   // hosts always report it; VST3 requires it
        info.setBpm (128.0);
        info.setIsPlaying (true);
        return info;
    }
};

void testEffectPluginHostIntegration()
{
    std::printf ("Effect plug-ins and the host:\n");
    using Slot = PreDropAudioProcessor::EffectSlot;
    const juce::File vst3 (PREDROP_TEST_VST3);
    if (! vst3.exists())
        return;

    // Tempo-synced effects need the host's tempo and transport: the playhead
    // PreDrop gets from the host is handed to its plug-ins as it processes.
    PreDropAudioProcessor p;
    p.prepareToPlay (48000.0, 512);
    p.getEffectPlugins().load (Slot::delay, vst3);
    FixedTempoPlayHead hostPlayHead;
    p.setPlayHead (&hostPlayHead);
    juce::AudioBuffer<float> buffer (2, 512);
    buffer.clear();
    juce::MidiBuffer midi;
    p.processBlock (buffer, midi);
    auto* hosted = p.getEffectPlugins().getInstance (Slot::delay);
    const auto* given = hosted != nullptr ? hosted->getPlayHead() : nullptr;
    const auto heard = given != nullptr ? given->getPosition() : juce::Optional<juce::AudioPlayHead::PositionInfo>();
    check (heard.hasValue() && heard->getIsPlaying() && juce::exactlyEqual (heard->getBpm().orFallback (0.0), 128.0),
           "a hosted plug-in gets the host's playhead (tempo, position, transport)");
    check (p.getEffectPlugins().getInstance (Slot::reverb) == nullptr, "an empty slot has no plug-in instance");

    // Hosts may restore a project on a worker thread. Plug-ins and their
    // windows belong to the message thread, so the slot is restored there.
    juce::MemoryBlock state;
    p.getStateInformation (state);
    PreDropAudioProcessor restored;
    std::thread worker ([&] { restored.setStateInformation (state.getData(), (int) state.getSize()); });
    worker.join();
    check (restored.getEffectPlugins().getName (Slot::delay).isEmpty(),
           "restoring on a worker thread doesn't create the plug-in there");
    // Saved before the message thread got to it, the set keeps the plug-in.
    juce::MemoryBlock savedEarly;
    restored.getStateInformation (savedEarly);
    const auto earlyXml = juce::AudioProcessor::getXmlFromBinary (savedEarly.getData(), (int) savedEarly.getSize());
    const auto* earlyPlugins = earlyXml != nullptr ? earlyXml->getChildByName ("EFFECT_PLUGINS") : nullptr;
    check (earlyPlugins != nullptr && earlyPlugins->getChildByName ("SLOT") != nullptr
             && earlyPlugins->getChildByName ("SLOT")->getIntAttribute ("index", -1) == (int) Slot::delay,
           "saved before it's loaded, the restored plug-in is kept");
    check (pumpUntil ([&] { return restored.getEffectPlugins().getName (Slot::delay) == "ZandersPreDrop"; }),
           "the message thread loads it right after");
}

// Playing at 120 BPM in 4/4 at 48 kHz (24000 samples a beat), a few
// samples before the second bar.
struct BarLinePlayHead : juce::AudioPlayHead
{
    static constexpr double ppq = 3.95;
    static constexpr juce::int64 samples = 94800;
    bool playing = true;

    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo info;
        info.setIsPlaying (playing);
        info.setBpm (120.0);
        info.setTimeSignature (TimeSignature { 4, 4 });
        info.setTimeInSamples (samples);
        info.setTimeInSeconds ((double) samples / 48000.0);
        info.setPpqPosition (ppq);
        info.setPpqPositionOfLastBarStart (0.0);
        info.setBarCount (0);
        return info;
    }
};

void testHostedPlayheadInPieces()
{
    std::printf ("A hosted plug-in in a block larger than prepared:\n");
    using Slot = PreDropAudioProcessor::EffectSlot;

    // A host handing over 2048 samples after preparing for 512 has PreDrop
    // run them as four pieces. Each must reach a hosted plug-in with the
    // position the host would have given a block starting there.
    PreDropAudioProcessor p;
    p.prepareToPlay (48000.0, 512);
    auto standIn = std::make_unique<StandInPlugin>();
    auto* plugin = standIn.get();
    p.getEffectPlugins().adopt (Slot::reverb, std::move (standIn));

    BarLinePlayHead host;
    p.setPlayHead (&host);
    juce::AudioBuffer<float> buffer (2, 2048);
    juce::MidiBuffer midi;
    const auto play = [&]
    {
        buffer.clear();
        plugin->positions.clear();
        p.processBlock (buffer, midi);
        return plugin->positions;
    };

    const auto pieces = play();
    check (pieces.size() == 4, "it is handed the block as four pieces (" + std::to_string (pieces.size()) + ")");
    bool samplesMove = pieces.size() == 4, beatsMove = pieces.size() == 4;
    for (size_t i = 0; i < pieces.size(); ++i)
    {
        const auto offset = (juce::int64) (512 * i);
        samplesMove = samplesMove && pieces[i].getTimeInSamples().orFallback (-1) == BarLinePlayHead::samples + offset
                                  && std::abs (pieces[i].getTimeInSeconds().orFallback (-1.0) - (double) (BarLinePlayHead::samples + offset) / 48000.0) < 1.0e-9;
        beatsMove = beatsMove && std::abs (pieces[i].getPpqPosition().orFallback (-1.0) - (BarLinePlayHead::ppq + (double) offset / 24000.0)) < 1.0e-9;
    }
    check (samplesMove, "each piece reports its own sample position and time");
    check (beatsMove, "and its own beat position");
    check (pieces.size() == 4
             && juce::exactlyEqual (pieces[2].getPpqPositionOfLastBarStart().orFallback (-1.0), 0.0) && pieces[2].getBarCount().orFallback (-1) == 0
             && juce::exactlyEqual (pieces[3].getPpqPositionOfLastBarStart().orFallback (-1.0), 4.0) && pieces[3].getBarCount().orFallback (-1) == 1,
           "the piece past the bar line reports the new bar");

    // A stopped transport stays where it is.
    host.playing = false;
    const auto stopped = play();
    check (stopped.size() == 4 && std::all_of (stopped.begin(), stopped.end(), [] (const auto& position)
           {
               return position.getTimeInSamples().orFallback (-1) == BarLinePlayHead::samples
                   && juce::exactlyEqual (position.getPpqPosition().orFallback (-1.0), BarLinePlayHead::ppq);
           }), "stopped, every piece reports the host's position");

    // A block that fits is one piece, at just the position the host gives.
    host.playing = true;
    buffer.setSize (2, 512, false, false, true);
    const auto whole = play();
    check (whole.size() == 1 && whole[0].getTimeInSamples().orFallback (-1) == BarLinePlayHead::samples
             && juce::exactlyEqual (whole[0].getPpqPosition().orFallback (-1.0), BarLinePlayHead::ppq),
           "a block that fits gets the host's position as it is");
    p.setPlayHead (nullptr);
}

void testHostedEffectEdges()
{
    std::printf ("Hosted effect edge cases:\n");
    const juce::File vst3 (PREDROP_TEST_VST3);
    if (! vst3.exists())
        return;

    juce::AudioPluginFormatManager formats;
    formats.addFormat (new juce::VST3PluginFormat());
    juce::OwnedArray<juce::PluginDescription> types;
    formats.getFormat (0)->findAllTypesForFile (types, vst3.getFullPathName());
    juce::String error;
    auto instance = types.isEmpty() ? nullptr : formats.createPluginInstance (*types[0], 48000.0, 256, error);
    check (instance != nullptr, "the stand-in plug-in opens");
    if (instance == nullptr)
        return;

    HostedEffect fx (std::move (instance), *types[0]);
    fx.prepare (48000.0, 256);

    // A mono send: both of the plug-in's inputs get it, and the output comes back mono.
    std::vector<float> mono (256);
    for (size_t n = 0; n < mono.size(); ++n)
        mono[n] = 0.5f * std::sin (0.05f * (float) n);
    const auto original = mono;
    float* channel = mono.data();
    fx.process (&channel, 1, 256);
    check (mono == original, "a mono send comes back through a stereo plug-in");

    // A block longer than it was prepared for is silenced rather than overrun.
    std::vector<float> longer (512, 0.25f);
    float* longChannel = longer.data();
    fx.process (&longChannel, 1, 512);
    check (std::all_of (longer.begin(), longer.end(), [] (float v) { return v == 0.0f; }),
           "an oversized block is silenced, not overrun");

    // Silence in gives nothing to judge the dry leak by, so it doesn't move.
    std::vector<float> silence (256, 0.0f);
    float* silent = silence.data();
    const float leakBefore = fx.dryLeak();
    fx.process (&silent, 1, 256);
    check (juce::exactlyEqual (fx.dryLeak(), leakBefore), "silence leaves the dry-leak measure alone");

    HostedEffect none;
    check (none.isEmpty() && none.getPlugin() == nullptr, "an empty slot is the built-in marker");
}

void testUnboundIndicators()
{
    std::printf ("Indicators without a data source:\n");

    // Chips with no Amount / depth sources fall back to idle / the default depth.
    EffectChips chips;
    chips.setSize (308, 40);
    check (hasDetail (render (chips)), "chips render with no data source");

    // A curve pointed at a missing parameter draws idle and ignores the mouse.
    PreDropAudioProcessor p;
    BuildUpCurve curve (p.getState(), "noSuchParameter");
    curve.setSize (308, 126);
    check (hasDetail (render (curve)), "curve renders without a parameter");

    curve.mouseDown (mouseAt (curve, { 200.0f, 60.0f }, false));
    curve.mouseDrag (mouseAt (curve, { 250.0f, 60.0f }, true));
    curve.mouseUp   (mouseAt (curve, { 250.0f, 60.0f }, true));
    check (approx (param (p, "amount"), 0.0f, 1.0e-6f), "a curve without a parameter changes nothing");
}

void testButtonStates()
{
    std::printf ("EFFECTS button states:\n");
    PreDropLookAndFeel lnf;
    juce::TextButton button ("EFFECTS");
    button.setSize (84, 18);

    juce::Image image (juce::Image::ARGB, 84, 18, true, juce::SoftwareImageType());
    juce::Graphics g (image);

    // Every idle / hover / pressed / engaged combination.
    for (const bool on : { false, true })
    {
        button.setToggleState (on, juce::dontSendNotification);
        for (const bool highlighted : { false, true })
            for (const bool down : { false, true })
            {
                lnf.drawButtonBackground (g, button, {}, highlighted, down);
                lnf.drawButtonText (g, button, highlighted, down);
            }
    }
    check (image.getPixelAt (42, 9).getAlpha() > 0, "button draws in every state");

    check (PreDrop::Format::hertz (800.0f) == "800 Hz", "cutoff readout in Hz");
    check (PreDrop::Format::hertz (2500.0f) == "2.50 kHz", "cutoff readout switches to kHz");
}
void testEffectViews()
{
    std::printf ("REVERB, DELAY and HIGH-PASS views:\n");

    PreDropAudioProcessor p;
    p.prepareToPlay (48000.0, 512);
    std::unique_ptr<juce::AudioProcessorEditor> editor (p.createEditor());
    const auto views = findChildren<EffectView> (*editor);
    const auto slots = findChildren<EffectSlotButton> (*editor);
    juce::TextButton* effects = nullptr;
    juce::TextButton* tracks  = nullptr;
    juce::TextButton* hpfPill = nullptr;
    for (auto* b : findChildren<juce::TextButton> (*editor))
    {
        if (b->getButtonText() == "EFFECTS") effects = b;
        if (b->getButtonText() == "TRACKS")  tracks  = b;
        if (b->getComponentID() == "hpfSource") hpfPill = b;
    }
    check (views.size() == 4 && slots.size() == 2 && effects != nullptr && tracks != nullptr && hpfPill != nullptr,
           "the editor has the four views and the pills that open them");
    if (views.size() != 4 || slots.size() != 2 || effects == nullptr || tracks == nullptr || hpfPill == nullptr)
        return;
    auto& reverb = *views[0];
    auto& delay  = *views[1];
    auto& hpf    = *views[2];

    effects->triggerClick();
    pumpMessages (30);
    check (hpfPill->isVisible() && hpfPill->getButtonText() == "12 dB" && ! hpfPill->getToggleState(),
           "the high-pass's pill shows its gentle slope");

    // REVERB: its pill opens the view, over the button row; BACK returns.
    slots[0]->triggerClick();
    pumpMessages (30);
    check (reverb.isVisible() && ! effects->isVisible() && ! tracks->isVisible() && reverb.getY() <= effects->getY(),
           "the reverb's pill opens the REVERB view, over the button row");
    check (reverb.knob (EffectSettings::Id::reverbSize) != nullptr && reverb.knob (EffectSettings::Id::reverbPreDelay) != nullptr
             && reverb.knob (EffectSettings::Id::delayTime) == nullptr && reverb.sourcePill() != nullptr,
           "it has the reverb's knobs and its source");
    check (reverb.knob (EffectSettings::Id::reverbSize)->valueText() == "95%" && hasDetail (render (reverb)), "the view renders, with its values");
    reverb.knob (EffectSettings::Id::reverbDamping)->slider().setValue (0.8, juce::sendNotificationSync);
    check (approx (param (p, "reverbDamping"), 0.8f, 1.0e-4f), "a knob sets its parameter");
    check (approx (effectSettingsOf (p.getState())[EffectSettings::Id::reverbDamping], 0.8f, 1.0e-4f), "which the processor reads");
    reverb.back().triggerClick();
    pumpMessages (30);
    check (! reverb.isVisible() && effects->isVisible() && effects->getToggleState(), "BACK returns to EFFECTS");

    // DELAY: SYNC picks the note or the milliseconds.
    slots[1]->triggerClick();
    pumpMessages (30);
    check (delay.isVisible() && delay.sync().getToggleState() && delay.knob (EffectSettings::Id::delayNote)->isVisible()
             && ! delay.knob (EffectSettings::Id::delayTime)->isVisible(),
           "the DELAY view starts synced, with the note");
    check (delay.getNote().contains ("ms") && delay.getNote().contains ("120 BPM"), "it says how long the echoes are (at 120 BPM with no tempo)");
    delay.sync().triggerClick();
    pumpMessages (30);
    delay.refresh();
    check (param (p, "delaySync") < 0.5f && delay.knob (EffectSettings::Id::delayTime)->isVisible()
             && ! delay.knob (EffectSettings::Id::delayNote)->isVisible(),
           "SYNC off shows the milliseconds");
    delay.pingPong().triggerClick();
    pumpMessages (30);
    check (param (p, "delayPingPong") > 0.5f && delay.pingPong().getToggleState(), "PING-PONG switches on");
    check (hasDetail (render (delay)), "the delay view renders");

    // A plug-in in the slot: the built-in's settings are dimmed.
    p.getEffectPlugins().load (PreDropAudioProcessor::EffectSlot::delay, juce::File (PREDROP_TEST_VST3));
    delay.refresh();
    check (! delay.usesBuiltIn() && ! delay.knob (EffectSettings::Id::delayFeedback)->isEnabled() && delay.getNote().contains ("plug-in"),
           "with a plug-in as the delay its built-in settings are dimmed");
    check (hasDetail (render (delay)), "and the view still renders");
    p.getEffectPlugins().useBuiltIn (PreDropAudioProcessor::EffectSlot::delay);
    delay.refresh();
    check (delay.usesBuiltIn() && delay.knob (EffectSettings::Id::delayFeedback)->isEnabled(), "back to the built-in they apply again");
    delay.back().triggerClick();
    pumpMessages (30);

    // HIGH-PASS: the slope pill, and the pill in EFFECTS follows it.
    hpfPill->triggerClick();
    pumpMessages (30);
    check (hpf.isVisible() && hpf.sourcePill() == nullptr && hpf.knob (EffectSettings::Id::hpfResonance) != nullptr,
           "the high-pass's pill opens its view (no source to choose)");
    hpf.slope().triggerClick();
    pumpMessages (30);
    check (param (p, "hpfSlope") > 0.5f && effectSettingsOf (p.getState()).hpfSteep(), "its slope pill switches to 24 dB");
    check (hasDetail (render (hpf)), "the high-pass view renders");
    hpf.back().triggerClick();
    check (pumpUntil ([&] { return hpfPill->getButtonText() == "24 dB" && hpfPill->getToggleState(); }),
           "the pill in EFFECTS says 24 dB, lit");
    setParam (p, "hpfResonance", 0.5f);
    check (pumpUntil ([&] { return hpfPill->getButtonText().contains ("RES"); }), "and notes the resonance");

    // The RISER view's noise knobs, while there is no sample.
    auto* riserView = findChild<RiserView> (*editor);
    if (riserView != nullptr)
    {
        auto* start = riserView->noiseKnob (EffectSettings::Id::riserStart);
        check (start != nullptr && start->isVisible() && riserView->noiseKnob (EffectSettings::Id::riserResonance) != nullptr,
               "the RISER view shows the noise's START, END and RESONANCE");
        const auto file = writeWav ("predrop view settings riser.wav", 48000.0, 2.0, 2);
        riserView->loadFile (file);
        check (start != nullptr && ! start->isVisible() && riserView->wave().isVisible(), "a sample replaces them with its waveform");
        p.getRiser().clear();
        riserView->refresh();
        check (start != nullptr && start->isVisible(), "and the noise brings them back");
    }
}
void testPresets()
{
    std::printf ("Presets:\n");

    const auto root = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("predrop-preset-tests");
    root.deleteRecursively();
    const auto folder = root.getChildFile ("Presets");

    PreDropAudioProcessor p;
    p.prepareToPlay (48000.0, 512);
    auto& presets = p.getPresets();
    check (PresetManager::defaultFolder().getFullPathName().contains ("PreDrop"), "presets have a home folder");
    presets.setFolder (folder);
    check (presets.getPresets().isEmpty() && presets.getCurrentName().isEmpty(), "there are none to start with");

    // The sound to keep, and what isn't part of it.
    const auto sample = writeWav ("predrop preset riser.wav", 48000.0, 1.0, 2);
    setParam (p, "reverbDepth", 0.8f);
    setParam (p, "mix", 0.6f);
    setParam (p, "delayFeedback", 0.3f);
    setParam (p, "delaySync", 0.0f);
    setParam (p, "amount", 0.7f);
    setParam (p, "trackReverb", 0.4f);
    p.getRiser().load (sample);
    auto timing = p.getRiser().getTiming();
    timing.loopBars = 3;
    p.getRiser().setTiming (timing);

    check (presets.save ("  ").isNotEmpty(), "a preset needs a name");
    check (presets.save ("My Wash").isEmpty() && presets.fileFor ("My Wash").existsAsFile()
             && presets.getPresets().size() == 1 && presets.getCurrentName() == "My Wash",
           "saving writes My Wash.predrop into the folder and names the sound");
    const auto captured = presets.capture();
    check (! captured.getChildWithProperty ("id", "amount").isValid() && ! captured.getChildWithProperty ("id", "role").isValid()
             && ! captured.getChildWithProperty ("id", "trackReverb").isValid()
             && captured.getChildWithProperty ("id", "reverbSize").isValid(),
           "a preset leaves out Amount, the role and the track levels");

    // Change it all, then load it back.
    setParam (p, "reverbDepth", 0.1f);
    setParam (p, "mix", 1.0f);
    setParam (p, "delayFeedback", 0.6f);
    setParam (p, "delaySync", 1.0f);
    setParam (p, "amount", 0.2f);
    setParam (p, "trackReverb", 0.9f);
    p.getRiser().clear();
    check (presets.load (presets.fileFor ("My Wash")).isEmpty(), "the preset loads");
    check (approx (param (p, "reverbDepth"), 0.8f, 1.0e-3f) && approx (param (p, "mix"), 0.6f, 1.0e-3f)
             && approx (param (p, "delayFeedback"), 0.3f, 1.0e-3f) && param (p, "delaySync") < 0.5f,
           "it brings back the depths, Mix and the effects' settings");
    check (p.getRiser().getName() == sample.getFileName() && p.getRiser().getTiming().loopBars == 3,
           "and the riser sample with its timing");
    check (approx (param (p, "amount"), 0.2f, 1.0e-3f) && approx (param (p, "trackReverb"), 0.9f, 1.0e-3f),
           "leaving Amount and the track levels where they were");

    // A preset from before a setting existed: that setting goes to its default.
    const auto older = root.getChildFile ("Older.predrop");
    older.replaceWithText ("<PREDROP_PRESET version=\"1\"><PARAM id=\"mix\" value=\"0.5\"/></PREDROP_PRESET>");
    check (presets.load (older).isEmpty() && approx (param (p, "mix"), 0.5f, 1.0e-3f)
             && approx (param (p, "reverbDepth"), 0.5f, 1.0e-3f) && param (p, "delaySync") > 0.5f
             && p.getRiser().getName().isEmpty(),
           "what a preset doesn't mention returns to its default (and the noise riser)");

    const auto junk = root.getChildFile ("Junk.predrop");
    junk.replaceWithText ("not a preset");
    check (presets.load (junk).contains ("isn't a PreDrop preset") && presets.getCurrentName() == "Older"
             && approx (param (p, "mix"), 0.5f, 1.0e-3f),
           "a file that isn't a preset is refused, changing nothing");
    check (presets.importFrom (junk).isNotEmpty(), "and isn't imported");

    // Export anywhere; import copies into the folder (once).
    presets.load (presets.fileFor ("My Wash"));
    const auto exported = root.getChildFile ("Out/Shared Wash");
    exported.getParentDirectory().createDirectory();
    check (presets.exportTo (exported).isEmpty() && exported.withFileExtension (".predrop").existsAsFile(),
           "exporting writes a .predrop file wherever it's put");
    presets.fileFor ("My Wash").deleteFile();
    check (presets.importFrom (exported.withFileExtension (".predrop")).isEmpty() && presets.fileFor ("Shared Wash").existsAsFile()
             && presets.getCurrentName() == "Shared Wash",
           "importing loads it and keeps a copy in the folder");
    check (presets.importFrom (exported.withFileExtension (".predrop")).isEmpty() && presets.getPresets().size() == 1,
           "importing the same file again doesn't copy it twice");
    setParam (p, "mix", 0.25f);
    presets.exportTo (exported);
    check (presets.importFrom (exported.withFileExtension (".predrop")).isEmpty() && presets.getPresets().size() == 2
             && presets.getCurrentName() == "Shared Wash (2)",
           "a different preset of the same name is numbered");
    check (presets.importFrom (presets.fileFor ("Shared Wash")).isEmpty() && presets.getPresets().size() == 2,
           "importing one already in the folder just loads it");

    // A VST3 reverb travels with the preset, with its state.
    using Slot = PreDropAudioProcessor::EffectSlot;
    if (p.getEffectPlugins().load (Slot::reverb, juce::File (PREDROP_TEST_VST3)).isEmpty())
    {
        presets.save ("With Plug-in");
        p.getEffectPlugins().useBuiltIn (Slot::reverb);
        presets.load (presets.fileFor ("With Plug-in"));
        check (p.getEffectPlugins().getName (Slot::reverb) == "ZandersPreDrop", "a preset brings back its VST3 reverb");
        presets.load (presets.fileFor ("Shared Wash"));
        check (p.getEffectPlugins().getName (Slot::reverb).isEmpty(), "and one without it goes back to the built-in");
    }

    // The name is kept with the project.
    presets.load (presets.fileFor ("Shared Wash"));
    juce::MemoryBlock state;
    p.getStateInformation (state);
    PreDropAudioProcessor restored;
    restored.setStateInformation (state.getData(), (int) state.getSize());
    check (restored.getPresets().getCurrentName() == "Shared Wash", "the preset's name is saved with the project");

    // The preset window: a row of its own under the header, an arrow at each end.
    std::unique_ptr<juce::AudioProcessorEditor> editor (p.createEditor());
    auto* pill = findChild<PresetButton> (*editor);
    check (pill != nullptr && pill->isVisible(), "the face has a preset window");
    if (pill != nullptr)
    {
        check (pill->getWidth() > 90 && pill->getBottom() < 50, "it sits in the header, between the name and MAIN");
        auto* themeSwitch = editor->findChildWithID ("theme");
        juce::Component* amountKnob = nullptr;
        for (auto* slider : findChildren<juce::Slider> (*editor))
            if (slider->getName() == "Amount")
                amountKnob = slider;
        juce::Component* roleKey = nullptr;
        for (auto* key : findChildren<juce::TextButton> (*editor))
            if (key->getButtonText() == "MAIN")
                roleKey = key;
        check (themeSwitch != nullptr && amountKnob != nullptr && themeSwitch->getY() > pill->getBottom()
                 && roleKey != nullptr && std::abs (themeSwitch->getBounds().getCentreX() - roleKey->getBounds().getCentreX()) <= 1
                 && ! themeSwitch->getBounds().intersects (amountKnob->getBounds()),
               "the theme switch sits centred under MAIN, beside the Amount knob");
        check (pill->getLabel().startsWith ("SHARED"), "it shows the preset's name (" + pill->getLabel().toStdString() + ")");
        check (hasDetail (render (*pill)), "it renders");

        // The arrows step through the folder, round the ends.
        presets.installFactoryPresets();
        const auto files = presets.getPresets();
        const auto nameOf = [&files] (int i) { return files[(i + files.size()) % files.size()].getFileNameWithoutExtension(); };
        int at = -1;
        for (int i = 0; i < files.size(); ++i)
            if (nameOf (i) == "Shared Wash")
                at = i;
        pill->nextArrow().triggerClick();
        check (pumpUntil ([&] { return presets.getCurrentName() == nameOf (at + 1); }), "the right arrow loads the next preset");
        pill->previousArrow().triggerClick();
        check (pumpUntil ([&] { return presets.getCurrentName() == "Shared Wash"; }), "the left arrow the one before");
        presets.load (files.getLast());
        pill->step (1);
        check (presets.getCurrentName() == nameOf (0), "after the last comes the first");
        pill->step (-1);
        check (presets.getCurrentName() == nameOf (-1), "and before the first, the last");
        presets.loadInit();
        pill->step (1);
        check (presets.getCurrentName() == nameOf (0), "with none in use, the right arrow loads the first");
        presets.loadInit();
        pill->step (-1);
        check (presets.getCurrentName() == nameOf (-1), "and the left arrow the last");

        // The name opens the presets panel over the editor.
        presets.load (presets.fileFor ("Shared Wash"));
        pill->refresh();
        pill->nameKey().triggerClick();
        check (pumpUntil ([&] { return pill->getPanel() != nullptr; }), "the name opens the presets panel");
        auto* panel = pill->getPanel();
        if (panel != nullptr)
        {
            check (panel->getParentComponent() == editor.get() && panel->getBounds() == editor->getLocalBounds()
                     && panel->plateBounds().getWidth() < 300.0f && panel->plateBounds().getY() >= (float) pill->getBottom()
                     && panel->plateBounds().getBottom() <= (float) editor->getHeight(),
                   "over the editor, a small plate under the preset window");
            check (hasDetail (render (*panel)), "the panel renders");
            int washRow = -1, otherRow = -1, dubRow = -1;
            for (int row = 0; row < panel->getNumRows(); ++row)
            {
                if (panel->getRowName (row) == "Shared Wash")     washRow = row;
                if (panel->getRowName (row) == "Shared Wash (2)") otherRow = row;
                if (panel->getRowName (row) == "Dub Throw")       dubRow = row;
            }
            check (panel->getRowName (0) == "Init" && panel->getNumRows() == files.size() + 1 && washRow > 0 && otherRow > 0 && dubRow > 0,
                   "it lists Init, then every preset in the folder");
            check (panel->isRowCurrent (washRow) && ! panel->isRowCurrent (otherRow) && ! panel->isRowCurrent (0),
                   "lighting the one in use");
            check (panel->isFactory (dubRow) && ! panel->isFactory (washRow), "and marking PreDrop's own");
            check (! panel->rowBounds (0).isEmpty() && panel->plateBounds().contains (panel->rowBounds (0)), "its rows are on its plate");

            panel->loadRow (otherRow);
            check (presets.getCurrentName() == "Shared Wash (2)" && pill->getPanel() == panel && panel->isRowCurrent (otherRow),
                   "a click on a preset loads it and keeps the panel open");
            check (pill->getLabel() != "SHARED WASH" && pill->getLabel().startsWith ("SHARED"), "the window follows it");

            using Key = PresetPanel::Key;
            check (panel->isKeyEnabled (Key::save) && panel->isKeyEnabled (Key::update) && panel->isKeyEnabled (Key::remove)
                     && panel->isKeyEnabled (Key::importFile) && panel->isKeyEnabled (Key::exportFile),
                   "its keys save, update, delete, import and export");

            // SAVE AS asks for a name, over the panel.
            pill->saveAs ("From The Pill");
            check (presets.fileFor ("From The Pill").existsAsFile() && presets.getCurrentName() == "From The Pill", "the window saves under a new name");
            panel->pressKey (Key::save);
            auto* prompt = pill->getPrompt();
            const auto& kids = editor->getChildren();
            check (prompt != nullptr && prompt->getParentComponent() == editor.get() && prompt->getBounds() == editor->getLocalBounds()
                     && kids.indexOf (prompt) > kids.indexOf (panel)
                     && prompt->field().getText() == "From The Pill" && prompt->save().getButtonText() == "REPLACE",
                   "SAVE AS asks for a name over the panel, offering the current one (to REPLACE)");
            if (prompt != nullptr)
            {
                check (hasDetail (render (*prompt)), "the prompt renders");
                prompt->field().setText ("  ");   // its change message arrives asynchronously
                check (pumpUntil ([&] { return ! prompt->save().isEnabled(); }), "a blank name can't be saved");
                prompt->field().setText ("Typed Name");
                check (pumpUntil ([&] { return prompt->save().getButtonText() == "SAVE" && prompt->save().isEnabled(); }),
                       "a new name is saved, not replaced");
                prompt->save().triggerClick();
                check (pumpUntil ([&] { return presets.fileFor ("Typed Name").existsAsFile(); }) && pill->getPrompt() == nullptr
                         && presets.getCurrentName() == "Typed Name",
                       "SAVE saves under the name typed and closes the prompt");
            }
            int typedRow = -1;
            for (int row = 0; row < panel->getNumRows(); ++row)
                if (panel->getRowName (row) == "Typed Name")
                    typedRow = row;
            check (typedRow > 0 && panel->isRowCurrent (typedRow), "the panel lists it at once, lit");
            pill->startNaming().field().setText ("Cancelled", juce::dontSendNotification);
            const juce::Component::SafePointer<juce::Component> finished (pill->getPrompt());
            pill->finishNaming (0);
            check (! presets.fileFor ("Cancelled").existsAsFile() && pill->getPrompt() == nullptr, "Cancel saves nothing");
            check (finished != nullptr && finished->getParentComponent() == nullptr,
                   "a finished prompt leaves the editor at once, but lives on until its own key's click has returned");
            check (pumpUntil ([&] { return finished == nullptr; }), "and then goes");

            // UPDATE and DELETE act on the preset in use.
            setParam (p, "reverbDamping", 0.15f);
            panel->pressKey (Key::update);
            setParam (p, "reverbDamping", 0.85f);
            presets.load (presets.fileFor ("Typed Name"));
            check (approx (param (p, "reverbDamping"), 0.15f, 1.0e-3f) && presets.getCurrentName() == "Typed Name",
                   "UPDATE saves the sound as it is now over the preset in use");

            panel->pressKey (Key::remove);
            auto* asking = pill->getDeletePrompt();
            check (asking != nullptr && asking->getParentComponent() == editor.get() && asking->getMessage().contains ("\"Typed Name\"")
                     && asking->confirm().getButtonText() == "DELETE" && presets.fileFor ("Typed Name").existsAsFile(),
                   "DELETE asks first, over the panel, naming the preset");
            if (asking != nullptr)
                check (hasDetail (render (*asking)), "the question renders");
            pill->finishDeleting (0);
            check (presets.fileFor ("Typed Name").existsAsFile() && pill->getDeletePrompt() == nullptr
                     && presets.getCurrentName() == "Typed Name",
                   "Cancel keeps it");
            panel->pressKey (Key::remove);
            if (auto* again = pill->getDeletePrompt())
                again->confirm().triggerClick();
            check (pumpUntil ([&] { return ! presets.fileFor ("Typed Name").existsAsFile(); }) && pill->getDeletePrompt() == nullptr
                     && presets.getCurrentName().isEmpty() && pill->getLabel() == "PRESETS"
                     && approx (param (p, "reverbDamping"), 0.15f, 1.0e-3f),
                   "DELETE deletes it from the folder, keeping the sound but naming no preset");
            bool listed = false;
            for (int row = 0; row < panel->getNumRows(); ++row)
                listed = listed || panel->getRowName (row) == "Typed Name";
            check (! listed && panel->isRowCurrent (0), "the panel drops it and lights Init");
            check (! panel->isKeyEnabled (Key::update) && ! panel->isKeyEnabled (Key::remove),
                   "with no preset in use, UPDATE and DELETE are greyed out");
            panel->pressKey (Key::remove);
            check (pill->getDeletePrompt() == nullptr, "and DELETE asks nothing");

            presets.load (presets.fileFor ("From The Pill"));
            check (presets.remove ("Shared Wash (2)").isEmpty() && ! presets.fileFor ("Shared Wash (2)").existsAsFile()
                     && presets.getCurrentName() == "From The Pill",
                   "deleting another preset leaves the current one named");
            check (presets.remove ("Not There").isNotEmpty() && presets.remove ("  ").isNotEmpty(), "deleting one that isn't there is refused");

            // Export: a preset always ends in .predrop. Named otherwise in the
            // save dialog, which then checked a different file, it asks over
            // the editor before replacing a file already there.
            {
                const auto out = root.getChildFile ("Out");
                out.createDirectory();
                const auto kept = out.getChildFile ("Keep.predrop");
                kept.replaceWithText ("keep me");

                pill->exportChosen (out.getChildFile ("Keep.txt"));
                auto* replacing = pill->getReplacePrompt();
                check (replacing != nullptr && replacing->getParentComponent() == editor.get()
                         && replacing->getMessage().contains ("\"Keep.predrop\"")
                         && replacing->confirm().getButtonText() == "REPLACE" && kept.loadFileAsString() == "keep me",
                       "exporting as Keep.txt, with Keep.predrop already there, asks first, over the editor");
                pill->finishReplacing (0);
                check (pill->getReplacePrompt() == nullptr && kept.loadFileAsString() == "keep me",
                       "Cancel leaves the file there as it was");

                pill->exportChosen (out.getChildFile ("Keep.txt"));
                if (auto* again = pill->getReplacePrompt())
                    again->confirm().triggerClick();
                check (pumpUntil ([&] { return kept.loadFileAsString() != "keep me"; }) && pill->getReplacePrompt() == nullptr
                         && presets.importFrom (kept).isEmpty(),
                       "REPLACE writes the preset over it");

                pill->exportChosen (out.getChildFile ("Fresh.txt"));
                check (pill->getReplacePrompt() == nullptr && out.getChildFile ("Fresh.predrop").existsAsFile(),
                       "with nothing there, it's written straight away as Fresh.predrop");
                presets.load (presets.fileFor ("From The Pill"));
            }

            // Init: back to the default sound, leaving Amount and the track levels.
            setParam (p, "reverbSize", 0.4f);
            setParam (p, "hpfSlope", 1.0f);
            setParam (p, "outputTrim", -6.0f);
            setParam (p, "amount", 0.6f);
            setParam (p, "trackDelay", 0.3f);
            p.getRiser().load (sample);
            p.getEffectPlugins().load (PreDropAudioProcessor::EffectSlot::delay, juce::File (PREDROP_TEST_VST3));
            panel->reload();
            panel->loadRow (0);
            check (approx (param (p, "reverbSize"), 0.95f, 1.0e-3f) && param (p, "hpfSlope") < 0.5f
                     && approx (param (p, "outputTrim"), 0.0f, 1.0e-3f) && approx (param (p, "reverbDepth"), 0.5f, 1.0e-3f)
                     && approx (param (p, "mix"), 1.0f, 1.0e-3f),
                   "Init puts every setting back to its default");
            check (p.getRiser().getName().isEmpty() && p.getEffectPlugins().getName (PreDropAudioProcessor::EffectSlot::delay).isEmpty(),
                   "with the noise riser and the built-in effects");
            check (approx (param (p, "amount"), 0.6f, 1.0e-3f) && approx (param (p, "trackDelay"), 0.3f, 1.0e-3f),
                   "leaving Amount and the track levels where they were");
            check (presets.getCurrentName().isEmpty() && pill->getLabel() == "PRESETS", "and naming no preset");

            // The down arrow key loads the next row.
            panel->keyPressed (juce::KeyPress (juce::KeyPress::downKey));
            check (panel->isRowCurrent (1) && presets.getCurrentName() == panel->getRowName (1), "the down arrow key loads the next preset");

            panel->keyPressed (juce::KeyPress (juce::KeyPress::escapeKey));
            check (pumpUntil ([&] { return pill->getPanel() == nullptr; }), "Escape closes the panel");
        }

        setParam (p, "role", 1.0f);
        check (pumpUntil ([&] { return ! pill->isVisible(); }), "a TRACK has no presets (its sound is the main's)");
        setParam (p, "role", 0.0f);
        pumpUntil ([&] { return pill->isVisible(); });
    }
    editor.reset();
    root.deleteRecursively();
}
void testFactoryPresets()
{
    std::printf ("Factory presets:\n");

    const auto folder = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("predrop-factory-tests");
    folder.deleteRecursively();
    PreDropAudioProcessor p;
    p.prepareToPlay (48000.0, 512);
    auto& presets = p.getPresets();
    presets.setFolder (folder);

    const auto& factory = PresetManager::factoryPresets();
    bool valid = factory.size() >= 5;
    for (const auto& preset : factory)
        for (const auto& [id, value] : preset.values)
        {
            auto* parameter = p.getState().getParameter (id);
            const bool ok = parameter != nullptr && PresetManager::isSoundParameter (id)
                            && std::abs (parameter->convertFrom0to1 (parameter->convertTo0to1 (value)) - value) <= 1.0e-3f * std::max (1.0f, std::abs (value));
            if (! ok)
                std::printf ("    %s: %s = %g\n", preset.name, id, (double) value);
            valid = valid && ok;
        }
    check (valid, "PreDrop comes with " + std::to_string (factory.size()) + " presets, each setting a sound parameter within its range");

    // A user's own preset of a factory name is never replaced.
    folder.createDirectory();
    folder.getChildFile ("Dub Throw.predrop").replaceWithText ("mine");
    check (presets.installFactoryPresets() == (int) factory.size() - 1 && presets.getPresets().size() == (int) factory.size()
             && folder.getChildFile ("Dub Throw.predrop").loadFileAsString() == "mine",
           "they're written into the folder, leaving a preset of the same name alone");

    // Once only: one deleted stays deleted.
    presets.fileFor ("Ambient Swell").deleteFile();
    check (presets.installFactoryPresets() == 0 && ! presets.fileFor ("Ambient Swell").existsAsFile(), "they're written once: a deleted one stays deleted");

    // Each loads, and builds up without running away: at full Amount on
    // pink noise the output stays within a few dB of the input.
    juce::Random random (7);
    for (const auto& preset : factory)
    {
        const auto file = folder.getChildFile ("check.predrop");
        file.replaceWithText (PresetManager::makePreset (preset).toXmlString());
        const bool loaded = presets.load (file).isEmpty();
        setParam (p, "amount", 1.0f);

        double in = 0.0, out = 0.0, b0 = 0.0, b1 = 0.0, b2 = 0.0;
        bool finite = true;
        juce::MidiBuffer midi;
        for (int block = 0; block < 400; ++block)
        {
            juce::AudioBuffer<float> buffer (2, 512);
            for (int n = 0; n < 512; ++n)
            {
                const double white = random.nextDouble() * 2.0 - 1.0;
                b0 = 0.99765 * b0 + white * 0.0990460;
                b1 = 0.96300 * b1 + white * 0.2965164;
                b2 = 0.57000 * b2 + white * 1.0526913;
                const auto x = (float) (0.1 * (b0 + b1 + b2 + white * 0.1848));
                buffer.setSample (0, n, x);
                buffer.setSample (1, n, x);
            }
            const double blockIn = buffer.getRMSLevel (0, 0, 512);
            p.processBlock (buffer, midi);
            finite = finite && std::isfinite (buffer.getRMSLevel (0, 0, 512));
            if (block >= 200)
            {
                in  += blockIn * blockIn;
                out += (double) buffer.getRMSLevel (0, 0, 512) * buffer.getRMSLevel (0, 0, 512);
            }
        }
        const double db = 10.0 * std::log10 (out / in);
        check (loaded && finite && db > -12.0 && db < 6.0,
               std::string (preset.name) + " loads and peaks at a sensible level (" + std::to_string (db) + " dB)");
        setParam (p, "amount", 0.0f);
        p.reset();
    }
    folder.deleteRecursively();
}
void testDownlifterView()
{
    std::printf ("DOWNLIFTER view:\n");
    using Id = EffectSettings::Id;

    PreDropAudioProcessor p;
    p.prepareToPlay (48000.0, 512);
    std::unique_ptr<juce::AudioProcessorEditor> editor (p.createEditor());
    auto* button = dynamic_cast<juce::TextButton*> (editor->findChildWithID ("downlifter"));
    const auto views = findChildren<EffectView> (*editor);
    juce::TextButton* effects = nullptr;
    for (auto* b : findChildren<juce::TextButton> (*editor))
        if (b->getButtonText() == "EFFECTS")
            effects = b;
    check (button != nullptr && views.size() == 4 && effects != nullptr && button->isVisible()
             && button->getButtonText() == "DOWNLIFTER" && juce::exactlyEqual (button->getAlpha(), 1.0f)
             && button->getY() == effects->getY() && button->getX() > effects->getRight(),
           "beside TRACKS and EFFECTS, the DOWNLIFTER button (on by default)");
    if (button == nullptr || views.size() != 4 || effects == nullptr)
        return;
    auto& drop = *views[3];

    button->triggerClick();
    pumpUntil ([&] { return drop.isVisible(); });
    check (drop.isVisible() && ! button->isVisible() && ! effects->isVisible() && drop.getY() <= effects->getY(),
           "it opens the DOWNLIFTER view, over the button row");
    check (drop.knob (Id::dropLength) != nullptr && drop.knob (Id::dropLevel) != nullptr && drop.knob (Id::dropEnd) != nullptr
             && drop.knob (Id::dropReverb) != nullptr && drop.knob (Id::dropDelay) != nullptr
             && drop.knob (Id::reverbSize) == nullptr && drop.sourcePill() == nullptr,
           "it has LENGTH, LEVEL, FALL TO, and how much REVERB and DELAY ring on");
    if (drop.knob (Id::dropReverb) != nullptr)
    {
        const auto& reverbKnob = *drop.knob (Id::dropReverb);
        const auto& delayKnob  = *drop.knob (Id::dropDelay);
        check (reverbKnob.valueText() == "100%" && delayKnob.valueText() == "100%"
                 && reverbKnob.getWidth() > 0 && ! reverbKnob.getBounds().intersects (delayKnob.getBounds()),
               "both at 100% by default, side by side");
    }
    if (drop.knob (Id::dropLength) == nullptr)
        return;
    check (drop.knob (Id::dropLength)->valueText() == "2 BARS" && drop.dropSwitch().getToggleState()
             && hasDetail (render (drop)), "the view renders, switched on, 2 bars long");

    drop.knob (Id::dropLength)->slider().setValue (0.0, juce::sendNotificationSync);
    drop.knob (Id::dropEnd)->slider().setValue (400.0, juce::sendNotificationSync);
    const auto set = effectSettingsOf (p.getState());
    check (approx ((float) set.dropBars(), 0.5f, 0.0f) && approx (set[Id::dropEnd], 400.0f, 1.0f),
           "its knobs set the parameters (1/2 BAR, 400 Hz)");

    drop.dropSwitch().triggerClick();
    pumpUntil ([&] { return ! drop.knob (Id::dropLevel)->isEnabled(); });
    check (! effectSettingsOf (p.getState()).isOn (Id::dropOn) && ! drop.knob (Id::dropLevel)->isEnabled()
             && drop.getNote().startsWith ("Off"), "switching it off sets the parameter and dims its knobs");

    drop.back().triggerClick();
    pumpUntil ([&] { return button->isVisible() && button->getAlpha() < 1.0f; });
    check (! drop.isVisible() && button->isVisible() && button->getAlpha() < 1.0f,
           "BACK returns to the curve, the button dimmed while it's off");

    // It goes with the sound, into presets.
    check (PresetManager::isSoundParameter ("dropOn") && PresetManager::isSoundParameter ("dropEnd"), "presets keep it");
}

// Linked: the main plays the downlifter's noise, a track only its own tails.
void testDownlifterLinked()
{
    std::printf ("Linked downlifter:\n");
    {
        using Effect = LinkHub::Effect;
        PreDropAudioProcessor main, track;
        check (main.getLink().isMain() && track.getLink().followsMain(), "a main and a linked track");
        for (auto e : { Effect::hpf, Effect::reverb, Effect::delay })
            track.getLink().setLinkLevel (e, 0.0f);
        for (auto* q : { &main, &track })
            q->prepareToPlay (48000.0, 512);
        setParam (main, "riserDepth", 0.0f);   // only the downlifter makes a sound

        juce::MidiBuffer midi;
        float mainChange = 0.0f, trackChange = 0.0f;
        const auto run = [&] (int blocks)
        {
            for (int b = 0; b < blocks; ++b)
                for (auto* q : { &main, &track })
                {
                    juce::AudioBuffer<float> input (2, 512);
                    for (int ch = 0; ch < 2; ++ch)
                        for (int n = 0; n < 512; ++n)
                            input.setSample (ch, n, 0.5f * std::sin (0.05f * (float) (b * 512 + n)));
                    auto buffer = input;
                    q->processBlock (buffer, midi);
                    float diff = 0.0f;
                    for (int n = 0; n < 512; ++n)
                        diff = std::max (diff, std::abs (buffer.getSample (0, n) - input.getSample (0, n)));
                    (q == &main ? mainChange : trackChange) = std::max (q == &main ? mainChange : trackChange, diff);
                }
        };
        setParam (main, "amount", 1.0f);
        run (100);
        mainChange = trackChange = 0.0f;
        setParam (main, "amount", 0.0f);
        run (50);
        check (mainChange > 0.01f, "after the drop the main plays the downlifter");
        check (trackChange == 0.0f, "a track with its effects off stays untouched: the noise plays once, on the main");
    }
}

// A host that stops calling the plug-in through silence (Logic, Cubase and
// others do, once the reported tail has passed) while Amount is automated
// slowly down after a build-up, and calls again when another track plays.
// Then PreDrop picks up from silence at the new Amount: no downlifter (that
// was no drop), and no burst of the old ramps and tails.
void testHostSkipsSilence()
{
    std::printf ("A host that skips the silence:\n");
    for (const bool dropOn : { true, false })
    {
        PreDropAudioProcessor p;
        BarPlayHead playHead;
        p.setPlayHead (&playHead);
        p.prepareToPlay (48000.0, 512);
        setParam (p, "dropOn", dropOn ? 1.0f : 0.0f);

        juce::MidiBuffer midi;
        constexpr int block = 512;
        const int build = 4 * 48000 / block, fall = 16 * 48000 / block, tail = 4 * 48000 / block;
        float worst = 0.0f;
        for (int b = 0; b < build + fall + 100; ++b)
        {
            float amount = (float) (b + 1) / (float) build;
            if (b >= build)
                amount = std::max (0.0f, 1.0f - (float) (b - build + 1) / (float) (fall - 50));
            setParam (p, "amount", std::min (amount, 1.0f));
            playHead.ppq = b * block * 2.0 / 48000.0;   // 120 BPM

            const bool silent = b >= build && b < build + fall;
            juce::AudioBuffer<float> input (2, block);
            for (int ch = 0; ch < 2; ++ch)
                for (int n = 0; n < block; ++n)
                    input.setSample (ch, n, silent ? 0.0f : 0.3f * std::sin (0.0144f * (float) (b * block + n)));
            if (silent && b >= build + tail)
                continue;   // the host skips us

            auto buffer = input;
            p.processBlock (buffer, midi);
            if (b >= build + fall)
                for (int n = 0; n < block; ++n)
                    worst = std::max (worst, std::abs (buffer.getSample (0, n) - input.getSample (0, n)));
        }
        p.setPlayHead (nullptr);
        check (worst == 0.0f, std::string ("downlifter ") + (dropOn ? "on" : "off")
                                  + ": signal back after the skipped fall plays through untouched (off by "
                                  + std::to_string (worst) + ")");
    }
}

} // namespace

int main()
{
    juce::ScopedJuceInitialiser_GUI juce;

    std::printf ("PreDrop plugin tests\n====================\n");

    testProcessorBasics();
    testBusLayouts();
    testProcessing();
    testStateRoundTrip();
    testEditor();
    testProToolsEditorSize();
    testBuildUpCurveDrag();
    testSavedData();
    testRiserSampleLoading();
    testRiserSampleEditor();
    testRiserTiming();
    testRiserRendering();
    testRiserFollowsProject();
    testRiserTimingState();
    testRiserView();
    testEffectViews();
    testDownlifterView();
    testDownlifterLinked();
    testHostSkipsSilence();
    testPresets();
    testFactoryPresets();
    testLinkHub();
    testLinkedProcessing();
    testLinkingEditors();
    testReturnRole();
    testEffectPlugins();
    testHostHearsOfChanges();
    testHostedEffectEdges();
    testEffectPluginHostIntegration();
    testHostedPlayheadInPieces();
    testEmptyTrackList();
    testUnboundIndicators();
    testButtonStates();

    std::printf ("\n%s\n", failures == 0 ? "ALL TESTS PASSED" : "SOME TESTS FAILED");
    return failures == 0 ? 0 : 1;
}
