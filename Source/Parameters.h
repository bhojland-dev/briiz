#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

// All parameter IDs in one place. The layout follows the classic
// 1970s monosynth panel: Controllers, Oscillator Bank, Mixer, Modifiers, Output.
namespace briiz::pid
{
    // Controllers
    inline constexpr auto tune       = "tune";
    inline constexpr auto glide      = "glide";
    inline constexpr auto modMix     = "modMix";
    inline constexpr auto oscMod     = "oscMod";
    // Keyboard-side switches and wheels
    inline constexpr auto glideOn    = "glideOn";
    inline constexpr auto decayOn    = "decayOn";
    inline constexpr auto modWheel   = "modWheel";
    inline constexpr auto bendRange  = "bendRange";
    // Oscillator bank
    inline constexpr auto osc1Range  = "osc1Range";
    inline constexpr auto osc1Wave   = "osc1Wave";
    inline constexpr auto osc2Range  = "osc2Range";
    inline constexpr auto osc2Freq   = "osc2Freq";
    inline constexpr auto osc2Wave   = "osc2Wave";
    inline constexpr auto osc3Range  = "osc3Range";
    inline constexpr auto osc3Freq   = "osc3Freq";
    inline constexpr auto osc3Wave   = "osc3Wave";
    inline constexpr auto osc3Ctrl   = "osc3Ctrl";
    // Mixer
    inline constexpr auto mix1       = "mix1";
    inline constexpr auto mix1On     = "mix1On";
    inline constexpr auto mix2       = "mix2";
    inline constexpr auto mix2On     = "mix2On";
    inline constexpr auto mix3       = "mix3";
    inline constexpr auto mix3On     = "mix3On";
    inline constexpr auto mixNoise   = "mixNoise";
    inline constexpr auto mixNoiseOn = "mixNoiseOn";
    inline constexpr auto noiseColor = "noiseColor";
    // Modifiers: filter
    inline constexpr auto cutoff     = "cutoff";
    inline constexpr auto emphasis   = "emphasis";
    inline constexpr auto contour    = "contour";
    inline constexpr auto filterMod  = "filterMod";
    inline constexpr auto kbd1       = "kbd1";
    inline constexpr auto kbd2       = "kbd2";
    inline constexpr auto fAttack    = "fAttack";
    inline constexpr auto fDecay     = "fDecay";
    inline constexpr auto fSustain   = "fSustain";
    // Modifiers: loudness
    inline constexpr auto lAttack    = "lAttack";
    inline constexpr auto lDecay     = "lDecay";
    inline constexpr auto lSustain   = "lSustain";
    // Output
    inline constexpr auto volume     = "volume";
    inline constexpr auto a440       = "a440";
}

namespace briiz
{
    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    inline const juce::StringArray rangeNames { "LO", "32'", "16'", "8'", "4'", "2'" };
    inline const juce::StringArray wave12Names { "Triangle", "Shark", "Rev Saw", "Square", "Wide", "Narrow" };
    inline const juce::StringArray wave3Names  { "Triangle", "Saw", "Rev Saw", "Square", "Wide", "Narrow" };
}

#include "BriizEngine.h"

namespace briiz
{
    // Reads the current parameter values into an EngineSettings snapshot.
    // Raw parameter pointers are looked up once and read lock-free on the audio thread.
    class SettingsReader
    {
    public:
        explicit SettingsReader (juce::AudioProcessorValueTreeState& state);
        EngineSettings read() const noexcept;

    private:
        std::atomic<float>* get (juce::AudioProcessorValueTreeState& s, const char* id);

        std::atomic<float> *tune, *glide, *modMix, *oscMod, *glideOn, *decayOn, *modWheel, *bendRange,
                           *range[3], *wave[3], *freq2, *freq3, *osc3Ctrl,
                           *level[3], *on[3], *noise, *noiseOn, *noiseColor,
                           *cutoff, *emphasis, *contour, *filterMod, *kbd1, *kbd2,
                           *fA, *fD, *fS, *lA, *lD, *lS, *volume, *a440;
    };
}
