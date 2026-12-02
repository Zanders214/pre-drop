#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <atomic>

#include "EffectPlugins.h"
#include "LinkHub.h"
#include "PreDropEngine.h"
#include "PresetManager.h"
#include "RawParameters.h"
#include "RiserSource.h"
#include "RtSafety.h"
#include "TrackLink.h"

/**
    PreDropAudioProcessor

    Thin host wrapper around PreDropEngine. It owns the parameter state and feeds
    the engine's macro controls each block; all DSP lives in PreDropEngine.

    Four parts sit beside the engine, each in its own class:
      - the riser sample, saved inside the plugin state (RiserSource);
      - this instance's place in the track link: MAIN, TRACK or RETURN (TrackLink);
      - the optional VST3 reverb and delay (EffectPlugins);
      - the presets, saved as files (PresetManager).
*/
class PreDropAudioProcessor : public juce::AudioProcessor,
                              private juce::Timer,
                              private juce::ValueTree::Listener
{
public:
    PreDropAudioProcessor();
    ~PreDropAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;   // keep the double-precision overload visible

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;
    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState&       getState() noexcept       { return apvts; }
    const juce::AudioProcessorValueTreeState& getState() const noexcept { return apvts; }

    void updateTrackProperties (const TrackProperties& properties) override;

    // The parts beside the engine (see the class comment).
    using Role       = TrackLink::Role;
    using EffectSlot = EffectPlugins::Slot;

    RiserSource&     getRiser() noexcept         { return riser; }
    TrackLink&       getLink() noexcept          { return link; }
    const TrackLink& getLink() const noexcept    { return link; }
    EffectPlugins&   getEffectPlugins() noexcept { return effectPlugins; }
    PresetManager&   getPresets() noexcept       { return presets; }

    /** Where the riser sample is in its loop (0..1), or -1 while it isn't playing. */
    float getRiserPlayhead() const noexcept { return engine.getRiserPlayhead(); }

    /** Something saved with the project changed outside the parameters (the
        riser sample or its timing, a hosted plug-in, the track or preset
        name). The host is told on the next timer tick, so it knows the project
        has unsaved changes. Any thread; never for a restore. */
    void markStateChanged() noexcept { stateChanged.store (true); }

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    void process (juce::AudioBuffer<float>& buffer) PREDROP_RT_NONBLOCKING;   // processBlock()'s work
    void timerCallback() override;
    void valueTreePropertyChanged (juce::ValueTree& tree, const juce::Identifier& property) override;
    PreDropEngine::Transport readTransport() const;
    EffectSettings effectSettings() const noexcept;   // what the effects sound like, for this role

    juce::AudioProcessorValueTreeState apvts;
    RawParameters params { apvts };   // the audio thread reads the parameters through this
    PreDropEngine engine;
    RiserSource   riser { engine };
    EffectPlugins effectPlugins;
    PresetManager presets { *this };
    std::atomic<double> hostBarLength { 4.0 };   // quarter notes per bar, for the downlifter's tail
    std::atomic<bool>   stateChanged { false };  // see markStateChanged()
    TrackLink     link { apvts };   // last: leaves the link before the rest goes

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PreDropAudioProcessor)
};

/** A processor's effect settings, from its parameters. */
EffectSettings effectSettingsOf (const juce::AudioProcessorValueTreeState& state) noexcept;

