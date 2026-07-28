#pragma once

#include <JuceHeader.h>

//==============================================================================
// Shared note-division table used by the LFO and delay tempo-sync modes.
// Index order must match the AudioParameterChoice built from divisionNames().
//==============================================================================
namespace TempoSync
{
    inline juce::StringArray divisionNames()
    {
        // "D" suffix abbreviates "dotted" — keeps the sync-division box narrow.
        return { "1/1", "1/2", "1/4", "1/8", "1/8D", "1/16", "1/16D", "1/32" };
    }

    // Length of one cycle/repeat, in quarter-note beats.
    inline float beatsForDivision (int index)
    {
        static const float beats[] = { 4.0f, 2.0f, 1.0f, 0.5f, 0.75f, 0.25f, 0.375f, 0.125f };
        return beats[(size_t) juce::jlimit (0, 7, index)];
    }

    inline float syncedHz (double bpm, int divisionIndex)
    {
        const float beatsPerSecond = (float) (juce::jmax (1.0, bpm) / 60.0);
        return beatsPerSecond / beatsForDivision (divisionIndex);
    }

    inline float syncedSeconds (double bpm, int divisionIndex)
    {
        const float secondsPerBeat = (float) (60.0 / juce::jmax (1.0, bpm));
        return beatsForDivision (divisionIndex) * secondsPerBeat;
    }
}
