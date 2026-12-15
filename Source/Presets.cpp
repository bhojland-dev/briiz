#include "Presets.h"
#include "Parameters.h"

namespace briiz
{
const std::vector<Preset>& factoryPresets()
{
    using namespace pid;
    // Ranges: 0 LO, 1 32', 2 16', 3 8', 4 4', 5 2'
    // Waves osc 1/2: 0 Triangle, 1 Shark, 2 Rev Saw, 3 Square, 4 Wide, 5 Narrow
    // Waves osc 3:   0 Triangle, 1 Saw,   2 Rev Saw, 3 Square, 4 Wide, 5 Narrow
    static const std::vector<Preset> presets {
        { "Classic Bass", {} }, // the defaults

        { "Fat Lead", {
            { osc1Range, 3 }, { osc1Wave, 2 }, { osc2Range, 3 }, { osc2Wave, 2 }, { osc2Freq, 0.09f },
            { osc3Range, 2 }, { osc3Wave, 3 }, { osc3Freq, -0.06f },
            { mix1, 9 }, { mix2, 8 }, { mix3, 6 }, { mix3On, 1 },
            { cutoff, 1400 }, { emphasis, 4 }, { contour, 4 },
            { fAttack, 0.01f }, { fDecay, 0.9f }, { fSustain, 5 },
            { lAttack, 0.005f }, { lDecay, 1.0f }, { lSustain, 9 },
            { glideOn, 1 }, { glide, 3 }, { decayOn, 1 } } },

        { "Squelch Bass", {
            { osc1Range, 1 }, { osc1Wave, 3 }, { osc2Range, 2 }, { osc2Wave, 2 }, { osc2Freq, 0.04f },
            { mix1, 9 }, { mix2, 7 },
            { cutoff, 180 }, { emphasis, 7.5f }, { contour, 7 },
            { fAttack, 0.001f }, { fDecay, 0.22f }, { fSustain, 0 },
            { lAttack, 0.001f }, { lDecay, 0.5f }, { lSustain, 7 } } },

        { "Taurus Sub", {
            { osc1Range, 1 }, { osc1Wave, 2 }, { osc2Range, 1 }, { osc2Wave, 2 }, { osc2Freq, 0.12f },
            { osc3Range, 2 }, { osc3Wave, 0 }, { mix3, 7 }, { mix3On, 1 },
            { mix1, 10 }, { mix2, 10 },
            { cutoff, 120 }, { emphasis, 2 }, { contour, 3 },
            { fDecay, 1.2f }, { fSustain, 2 }, { lDecay, 2.0f }, { lSustain, 10 } } },

        { "Brass", {
            { osc1Range, 3 }, { osc1Wave, 2 }, { osc2Range, 3 }, { osc2Wave, 2 }, { osc2Freq, 0.07f },
            { mix1, 8 }, { mix2, 8 },
            { cutoff, 350 }, { emphasis, 1.5f }, { contour, 6 },
            { fAttack, 0.12f }, { fDecay, 0.7f }, { fSustain, 5 },
            { lAttack, 0.03f }, { lDecay, 0.6f }, { lSustain, 9 }, { decayOn, 1 } } },

        { "Vibrato Flute", {
            { osc1Range, 4 }, { osc1Wave, 0 }, { mix1, 8 }, { mix2On, 0 },
            { osc3Range, 0 }, { osc3Wave, 0 }, { osc3Freq, 1.0f }, { osc3Ctrl, 0 },
            { oscMod, 1 }, { modWheel, 0.22f },
            { mixNoise, 1.2f }, { mixNoiseOn, 1 }, { noiseColor, 1 },
            { cutoff, 2200 }, { emphasis, 1 }, { contour, 2 }, { kbd1, 1 }, { kbd2, 1 },
            { fAttack, 0.08f }, { fDecay, 0.5f }, { fSustain, 6 },
            { lAttack, 0.06f }, { lDecay, 0.4f }, { lSustain, 9 }, { decayOn, 1 } } },

        { "Whistle (Self-Osc)", {
            { mix1On, 0 }, { mix2On, 0 },
            { cutoff, 440 }, { emphasis, 10 }, { contour, 0 }, { kbd1, 1 }, { kbd2, 1 },
            { lAttack, 0.01f }, { lSustain, 10 }, { decayOn, 1 }, { lDecay, 0.3f },
            { glideOn, 1 }, { glide, 2.5f } } },

        { "Wind", {
            { mix1On, 0 }, { mix2On, 0 }, { mixNoise, 9 }, { mixNoiseOn, 1 }, { noiseColor, 1 },
            { osc3Range, 0 }, { osc3Wave, 0 }, { osc3Freq, -5 }, { osc3Ctrl, 0 },
            { filterMod, 1 }, { modWheel, 0.45f },
            { cutoff, 900 }, { emphasis, 8 }, { contour, 2 }, { kbd1, 1 }, { kbd2, 1 },
            { fAttack, 1.5f }, { fDecay, 3 }, { fSustain, 6 },
            { lAttack, 1.2f }, { lDecay, 3 }, { lSustain, 10 }, { decayOn, 1 } } },

        { "Pluck", {
            { osc1Range, 3 }, { osc1Wave, 5 }, { osc2Range, 4 }, { osc2Wave, 2 }, { osc2Freq, 0.03f },
            { mix1, 8 }, { mix2, 5 },
            { cutoff, 300 }, { emphasis, 5 }, { contour, 6.5f },
            { fAttack, 0.001f }, { fDecay, 0.15f }, { fSustain, 0 },
            { lAttack, 0.001f }, { lDecay, 0.45f }, { lSustain, 0 }, { decayOn, 1 } } },

        { "Sync-ish Sweep", {
            { osc1Range, 2 }, { osc1Wave, 2 }, { osc2Range, 3 }, { osc2Wave, 4 }, { osc2Freq, 7 },
            { osc3Range, 0 }, { osc3Wave, 1 }, { osc3Ctrl, 0 }, { osc3Freq, -3 },
            { filterMod, 1 }, { modWheel, 0.35f },
            { mix1, 8 }, { mix2, 7 },
            { cutoff, 700 }, { emphasis, 6 }, { contour, 3 },
            { fDecay, 1.5f }, { fSustain, 4 }, { lSustain, 9 } } },
    };
    return presets;
}

void applyPreset (juce::AudioProcessorValueTreeState& state, int index)
{
    const auto& presets = factoryPresets();
    if (juce::isPositiveAndBelow (index, (int) presets.size()))
        applyValues (state, presets[(size_t) index].values);
}

void applyValues (juce::AudioProcessorValueTreeState& state,
                  const std::vector<std::pair<juce::String, float>>& values)
{
    // Each change is wrapped in a gesture, as a DAW expects for changes that come from the
    // plug-in itself (some hosts ignore a bare value change).
    auto set = [] (juce::RangedAudioParameter& rp, float normalised)
    {
        rp.beginChangeGesture();
        rp.setValueNotifyingHost (normalised);
        rp.endChangeGesture();
    };

    for (auto* p : state.processor.getParameters())
    {
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
        {
            float target = rp->getDefaultValue();
            for (const auto& [id, value] : values)
                if (rp->getParameterID() == id)
                    target = rp->convertTo0to1 (value);
            set (*rp, target);
        }
    }
}
}
