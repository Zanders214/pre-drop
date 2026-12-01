#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include "EffectSettings.h"
#include "LinkHub.h"
#include "ParamIDs.h"

#include <array>

/**
    Every parameter's live value, found once by name and then read straight
    from the parameter. getRawParameterValue() searches the parameters by name
    on each call, which the audio thread would otherwise do some 40 times a
    block. Any thread, as each read is an atomic load.
*/
class RawParameters
{
public:
    explicit RawParameters (const juce::AudioProcessorValueTreeState& state)
        : amount      (find (state, ParamID::amount)),
          mix         (find (state, ParamID::mix)),
          outputTrim  (find (state, ParamID::outputTrim)),
          hpfDepth    (find (state, ParamID::hpfDepth)),
          reverbDepth (find (state, ParamID::reverbDepth)),
          delayDepth  (find (state, ParamID::delayDepth)),
          riserDepth  (find (state, ParamID::riserDepth)),
          role        (find (state, ParamID::role))
    {
        for (int e = 0; e < LinkHub::numEffects; ++e)
            trackLevels[(size_t) e] = find (state, ParamID::trackLevel ((LinkHub::Effect) e));
        for (size_t i = 0; i < EffectSettings::count; ++i)
            settings[i] = find (state, EffectSettings::specs[i].id);
    }

    /** A parameter's value. */
    struct Value
    {
        float get() const noexcept { return value->load(); }
        const std::atomic<float>* value;
    };

    const Value amount;
    const Value mix;
    const Value outputTrim;
    const Value hpfDepth;
    const Value reverbDepth;
    const Value delayDepth;
    const Value riserDepth;
    const Value role;

    /** A linked track's level for `effect`. */
    float trackLevel (LinkHub::Effect effect) const noexcept { return trackLevels[(size_t) effect].get(); }

    /** The effect settings (see EffectSettings). */
    EffectSettings effectSettings() const noexcept
    {
        EffectSettings s;
        for (size_t i = 0; i < s.values.size(); ++i)
            s.values[i] = settings[i].get();
        return s;
    }

    /** One effect setting. */
    float setting (size_t index) const noexcept { return settings[index].get(); }

private:
    static Value find (const juce::AudioProcessorValueTreeState& state, const char* id)
    {
        const auto* value = state.getRawParameterValue (id);
        jassert (value != nullptr);   // every ID here is in the layout
        return { value };
    }

    std::array<Value, LinkHub::numEffects> trackLevels {};
    std::array<Value, EffectSettings::count> settings {};

    JUCE_DECLARE_NON_COPYABLE (RawParameters)
};
