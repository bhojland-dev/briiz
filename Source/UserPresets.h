#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <utility>
#include <vector>

// The user's own presets: one small XML file per preset, named after the preset, in a folder that
// the plug-ins and the app share (~/Library/Audio/Presets/Briiz on a Mac).
namespace briiz::userPresets
{
    inline constexpr const char* extension = ".briizpreset";

    juce::File folder();

    // The user's presets, sorted by name.
    juce::Array<juce::File> list();

    // The name as it can be used for a file: trimmed, without characters a Mac or a DAW
    // can't have in a file name, at most 40 characters. Empty if nothing is left.
    juce::String cleanName (const juce::String&);

    juce::File fileFor (const juce::String& cleanedName);

    // The user preset with this name in any capitals (on a Mac those are the same file),
    // or a non-existent file.
    juce::File find (const juce::String& name);

    // Writes every parameter's current value.
    juce::Result save (juce::AudioProcessorValueTreeState&, const juce::File&);

    // Reads the parameter values (in the parameters' own units) from a preset file.
    bool read (const juce::File&, std::vector<std::pair<juce::String, float>>& values);
}
