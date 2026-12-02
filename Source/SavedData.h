#pragma once

#include <juce_core/juce_core.h>
#include <limits>

/**
    Reading binary data back from a saved set or preset: the riser sample's
    file and the hosted plug-ins' settings, kept as JUCE's base64 text
    ("<size>.<characters>", from MemoryBlock::toBase64Encoding()).

    JUCE's decoder allocates the size the text declares before it decodes a
    character, so a damaged or crafted set could ask for gigabytes with a few
    bytes of text. These only decode when the declared size fits both the
    limit given and the characters that follow it.
*/
namespace SavedData
{
    /** Decodes `text` into `out` if it declares no more than `maxBytes` and
        has the characters to fill that; false (leaving `out` alone) if not. */
    inline bool decode (const juce::String& text, juce::MemoryBlock& out,
                        juce::int64 maxBytes = std::numeric_limits<int>::max())
    {
        const int dot = text.indexOfChar ('.');
        if (dot <= 0 || dot > 18)   // no size, or more digits than any limit has
            return false;

        const auto sizeText = text.substring (0, dot);
        if (! sizeText.containsOnly ("0123456789"))
            return false;

        // Six bits a character.
        const auto declared  = sizeText.getLargeIntValue();
        const auto available = (juce::int64) (text.length() - dot - 1) * 6 / 8;
        if (declared > juce::jmin (maxBytes, (juce::int64) std::numeric_limits<int>::max()) || declared > available)
            return false;

        return out.fromBase64Encoding (text);
    }
}
