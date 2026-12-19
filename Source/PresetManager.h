#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

namespace briiz
{
    // Which preset is shown on the name plate, and the user's own preset files.
    //
    // The shown preset is a factory preset (a host program), one of the user's presets (a file,
    // see UserPresets.h) or none (after a delete). Turning a knob keeps the name, as on most synths.
    // The name may be read from any thread; the file operations run on the message thread.
    class PresetManager
    {
    public:
        enum class Kind { factory, user, none };

        // notifyHost is called after the shown preset changes, so the host can save and show it.
        PresetManager (juce::AudioProcessorValueTreeState&, std::function<void()> notifyHost);

        juce::String getName() const;
        Kind getKind() const;
        int getChangeCount() const noexcept { return changes.load(); }   // goes up on every change

        void showFactory (const juce::String& name);   // after a host program change

        bool load (const juce::File&);
        juce::Result save (const juce::String& cleanedName);     // replaces a preset with that name
        juce::Result rename (const juce::String& cleanedName);   // the shown user preset
        juce::Result remove();                                   // the shown user preset, to the Trash
        juce::File currentFile() const;                          // a non-existent file if none

        // Kept in the plug-in state, so a project reopens with the same name on the plate.
        void writeTo (juce::ValueTree&) const;
        void readFrom (const juce::ValueTree&, const juce::String& fallbackName);

    private:
        void show (Kind, const juce::String& name);

        juce::AudioProcessorValueTreeState& state;
        std::function<void()> notifyHost;

        mutable juce::CriticalSection lock;
        Kind kind = Kind::factory;
        juce::String name;
        std::atomic<int> changes { 0 };
    };
}
