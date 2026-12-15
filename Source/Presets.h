#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <utility>
#include <vector>

namespace briiz
{
    struct Preset
    {
        juce::String name;
        // Parameter ID -> value in the parameter's own units
        // (choices and switches as index / 0-1, times in seconds, cutoff in Hz).
        std::vector<std::pair<juce::String, float>> values;
    };

    const std::vector<Preset>& factoryPresets();

    // Resets every parameter to its default, then applies the preset's values.
    void applyPreset (juce::AudioProcessorValueTreeState& state, int index);

    // The same for any list of values (parameter ID -> value in the parameter's own units).
    void applyValues (juce::AudioProcessorValueTreeState& state,
                      const std::vector<std::pair<juce::String, float>>& values);
}
