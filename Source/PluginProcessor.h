#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include "BriizEngine.h"
#include "Parameters.h"
#include "UserPresets.h"

class BriizProcessor : public juce::AudioProcessor
{
public:
    BriizProcessor();
    ~BriizProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // ---- The preset shown on the name plate: a factory preset (a host program) or one of the
    // user's own presets (a file, see UserPresets.h). Changing a knob keeps the name.
    enum class PresetKind { factory, user, none };
    juce::String getPresetName() const;
    PresetKind getPresetKind() const;
    int getPresetChangeCount() const noexcept { return presetChanges.load(); }

    bool loadUserPreset (const juce::File&);
    juce::Result saveUserPreset (const juce::String& cleanedName);   // replaces a preset with that name
    juce::Result renameUserPreset (const juce::String& cleanedName);
    juce::Result deleteUserPreset();
    juce::File currentUserPresetFile() const;                        // a non-existent file if none

    juce::AudioProcessorValueTreeState state;
    juce::MidiKeyboardState keyboardState;   // on-screen keyboard
    std::atomic<float> uiPitchBend { 0.0f }; // on-screen pitch wheel, -1..1

private:
    briiz::Engine engine;
    briiz::SettingsReader settings;
    int currentProgram = 0;

    void setPreset (PresetKind, const juce::String& name);
    mutable juce::CriticalSection presetLock;
    PresetKind presetKind = PresetKind::factory;
    juce::String presetName;
    std::atomic<int> presetChanges { 0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BriizProcessor)
};
