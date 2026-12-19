#include "Parameters.h"

namespace briiz
{
namespace
{
    using juce::ParameterID;
    using Apply = SettingsReader::Apply;

    // One parameter: how to make it, and where its value goes in EngineSettings.
    struct Spec
    {
        const char* id;
        std::function<std::unique_ptr<juce::RangedAudioParameter>()> make;
        Apply apply;
    };

    bool asBool (float v) noexcept { return v > 0.5f; }
    int  asInt (float v) noexcept  { return juce::roundToInt (v); }

    // Knobs marked 0..10 on the panel.
    Spec dial (const char* id, const juce::String& name, float def, Apply apply)
    {
        return { id, [=] {
            return std::make_unique<juce::AudioParameterFloat> (
                ParameterID { id, 1 }, name, juce::NormalisableRange<float> (0.0f, 10.0f, 0.01f), def,
                juce::AudioParameterFloatAttributes().withStringFromValueFunction (
                    [] (float v, int) { return juce::String (v, 1); }));
        }, apply };
    }

    // Envelope times in seconds with a logarithmic knob.
    Spec time (const char* id, const juce::String& name, float minS, float maxS, float def, Apply apply)
    {
        return { id, [=] {
            const float ratio = std::log (maxS / minS);
            juce::NormalisableRange<float> range (
                minS, maxS,
                [minS, ratio] (float, float, float x) { return minS * std::exp (x * ratio); },
                [minS, ratio] (float, float, float v) { return std::log (v / minS) / ratio; });
            return std::make_unique<juce::AudioParameterFloat> (
                ParameterID { id, 1 }, name, range, def,
                juce::AudioParameterFloatAttributes()
                    .withLabel ("s")
                    .withStringFromValueFunction ([] (float v, int) {
                        return v < 1.0f ? juce::String (juce::roundToInt (v * 1000.0f)) + " ms"
                                        : juce::String (v, 2) + " s";
                    }));
        }, apply };
    }

    Spec toggle (const char* id, const juce::String& name, bool def, Apply apply)
    {
        return { id, [=] { return std::make_unique<juce::AudioParameterBool> (ParameterID { id, 1 }, name, def); }, apply };
    }

    Spec choice (const char* id, const juce::String& name, const juce::StringArray& items, int def, Apply apply)
    {
        return { id, [=] { return std::make_unique<juce::AudioParameterChoice> (ParameterID { id, 1 }, name, items, def); }, apply };
    }

    // Oscillator 2 and 3 frequency: +-range semitones.
    Spec semis (const char* id, const juce::String& name, float range, Apply apply)
    {
        return { id, [=] {
            return std::make_unique<juce::AudioParameterFloat> (
                ParameterID { id, 1 }, name,
                juce::NormalisableRange<float> (-range, range, 0.001f), 0.0f,
                juce::AudioParameterFloatAttributes().withLabel ("st").withStringFromValueFunction (
                    [] (float v, int) { return (v > 0 ? "+" : "") + juce::String (v, 2) + " st"; }));
        }, apply };
    }

    // Master tune: +-2 semitones, shown in cents.
    Spec tune (const char* id, const juce::String& name, Apply apply)
    {
        return { id, [=] {
            return std::make_unique<juce::AudioParameterFloat> (
                ParameterID { id, 1 }, name, juce::NormalisableRange<float> (-2.0f, 2.0f, 0.001f), 0.0f,
                juce::AudioParameterFloatAttributes().withStringFromValueFunction (
                    [] (float v, int) { return (v > 0 ? "+" : "") + juce::String (juce::roundToInt (v * 100.0f)) + " ct"; }));
        }, apply };
    }

    // Filter cutoff: 10 Hz .. ~20 kHz, one knob turn = 11 octaves.
    Spec cutoff (const char* id, const juce::String& name, float def, Apply apply)
    {
        return { id, [=] {
            juce::NormalisableRange<float> range (
                10.0f, 20480.0f,
                [] (float, float, float x) { return 10.0f * std::exp2 (x * 11.0f); },
                [] (float, float, float v) { return std::log2 (v / 10.0f) / 11.0f; });
            return std::make_unique<juce::AudioParameterFloat> (
                ParameterID { id, 1 }, name, range, def,
                juce::AudioParameterFloatAttributes().withLabel ("Hz").withStringFromValueFunction (
                    [] (float v, int) { return v < 1000.0f ? juce::String (juce::roundToInt (v)) + " Hz"
                                                           : juce::String (v / 1000.0f, 2) + " kHz"; }));
        }, apply };
    }

    Spec wheel (const char* id, const juce::String& name, Apply apply)
    {
        return { id, [=] {
            return std::make_unique<juce::AudioParameterFloat> (
                ParameterID { id, 1 }, name, juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.0f);
        }, apply };
    }

    Spec integer (const char* id, const juce::String& name, int min, int max, int def, Apply apply)
    {
        return { id, [=] { return std::make_unique<juce::AudioParameterInt> (ParameterID { id, 1 }, name, min, max, def); }, apply };
    }

    // Every parameter, in the order hosts list them (keep the order: it is the hosts' order too).
    const std::vector<Spec>& specs()
    {
        using S = EngineSettings;
        static const std::vector<Spec> table {
            // ---- Controllers
            tune   (pid::tune,      "Tune",                         [] (S& s, float v) noexcept { s.tuneSemis = v; }),
            dial   (pid::glide,     "Glide", 2.0f,                  [] (S& s, float v) noexcept { s.glide = v; }),
            dial   (pid::modMix,    "Modulation Mix", 0.0f,         [] (S& s, float v) noexcept { s.modMix = v; }),
            toggle (pid::oscMod,    "Oscillator Modulation", false, [] (S& s, float v) noexcept { s.oscMod = asBool (v); }),

            // ---- Keyboard section
            toggle  (pid::glideOn,   "Glide On", false,     [] (S& s, float v) noexcept { s.glideOn = asBool (v); }),
            toggle  (pid::decayOn,   "Decay On", false,     [] (S& s, float v) noexcept { s.decayOn = asBool (v); }),
            wheel   (pid::modWheel,  "Mod Wheel",           [] (S& s, float v) noexcept { s.modWheel = v; }),
            integer (pid::bendRange, "Bend Range", 1, 12, 2, [] (S& s, float v) noexcept { s.bendRange = asInt (v); }),

            // ---- Oscillator bank
            choice (pid::osc1Range, "Osc 1 Range", rangeNames, 2,     [] (S& s, float v) noexcept { s.range[0] = asInt (v); }),
            choice (pid::osc1Wave,  "Osc 1 Waveform", wave12Names, 2, [] (S& s, float v) noexcept { s.wave[0] = asInt (v); }),
            choice (pid::osc2Range, "Osc 2 Range", rangeNames, 2,     [] (S& s, float v) noexcept { s.range[1] = asInt (v); }),
            semis  (pid::osc2Freq,  "Osc 2 Frequency", 7.0f,          [] (S& s, float v) noexcept { s.freq[1] = v; }),
            choice (pid::osc2Wave,  "Osc 2 Waveform", wave12Names, 2, [] (S& s, float v) noexcept { s.wave[1] = asInt (v); }),
            choice (pid::osc3Range, "Osc 3 Range", rangeNames, 3,     [] (S& s, float v) noexcept { s.range[2] = asInt (v); }),
            semis  (pid::osc3Freq,  "Osc 3 Frequency", 7.0f,          [] (S& s, float v) noexcept { s.freq[2] = v; }),
            choice (pid::osc3Wave,  "Osc 3 Waveform", wave3Names, 3,  [] (S& s, float v) noexcept { s.wave[2] = asInt (v); }),
            toggle (pid::osc3Ctrl,  "Osc 3 Control", true,            [] (S& s, float v) noexcept { s.osc3Ctrl = asBool (v); }),

            // ---- Mixer
            dial   (pid::mix1,       "Osc 1 Volume", 8.0f, [] (S& s, float v) noexcept { s.level[0] = v; }),
            toggle (pid::mix1On,     "Osc 1 On", true,     [] (S& s, float v) noexcept { s.on[0] = asBool (v); }),
            dial   (pid::mix2,       "Osc 2 Volume", 7.0f, [] (S& s, float v) noexcept { s.level[1] = v; }),
            toggle (pid::mix2On,     "Osc 2 On", true,     [] (S& s, float v) noexcept { s.on[1] = asBool (v); }),
            dial   (pid::mix3,       "Osc 3 Volume", 5.0f, [] (S& s, float v) noexcept { s.level[2] = v; }),
            toggle (pid::mix3On,     "Osc 3 On", false,    [] (S& s, float v) noexcept { s.on[2] = asBool (v); }),
            dial   (pid::mixNoise,   "Noise Volume", 3.0f, [] (S& s, float v) noexcept { s.noiseLevel = v; }),
            toggle (pid::mixNoiseOn, "Noise On", false,    [] (S& s, float v) noexcept { s.noiseOn = asBool (v); }),
            choice (pid::noiseColor, "Noise Color", { "White", "Pink" }, 0,
                                                           [] (S& s, float v) noexcept { s.pinkNoise = asInt (v) == 1; }),

            // ---- Filter
            cutoff (pid::cutoff,    "Cutoff", 600.0f,             [] (S& s, float v) noexcept { s.cutoffHz = v; }),
            dial   (pid::emphasis,  "Emphasis", 3.0f,             [] (S& s, float v) noexcept { s.emphasis = v; }),
            dial   (pid::contour,   "Amount of Contour", 5.0f,    [] (S& s, float v) noexcept { s.contour = v; }),
            toggle (pid::filterMod, "Filter Modulation", false,   [] (S& s, float v) noexcept { s.filterMod = asBool (v); }),
            toggle (pid::kbd1,      "Keyboard Control 1", true,   [] (S& s, float v) noexcept { s.kbd1 = asBool (v); }),
            toggle (pid::kbd2,      "Keyboard Control 2", false,  [] (S& s, float v) noexcept { s.kbd2 = asBool (v); }),
            time   (pid::fAttack,   "Filter Attack", 0.001f, 10.0f, 0.002f, [] (S& s, float v) noexcept { s.fAttack = v; }),
            time   (pid::fDecay,    "Filter Decay",  0.004f, 30.0f, 0.4f,   [] (S& s, float v) noexcept { s.fDecay = v; }),
            dial   (pid::fSustain,  "Filter Sustain", 3.0f,       [] (S& s, float v) noexcept { s.fSustain = v; }),

            // ---- Loudness
            time (pid::lAttack,  "Loudness Attack", 0.001f, 10.0f, 0.002f, [] (S& s, float v) noexcept { s.lAttack = v; }),
            time (pid::lDecay,   "Loudness Decay",  0.004f, 30.0f, 0.8f,   [] (S& s, float v) noexcept { s.lDecay = v; }),
            dial (pid::lSustain, "Loudness Sustain", 8.0f,       [] (S& s, float v) noexcept { s.lSustain = v; }),

            // ---- Output
            dial   (pid::volume, "Volume", 7.0f, [] (S& s, float v) noexcept { s.volume = v; }),
            toggle (pid::a440,   "A-440", false, [] (S& s, float v) noexcept { s.a440 = asBool (v); }),
        };
        return table;
    }
}

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for (const auto& spec : specs())
        layout.add (spec.make());
    return layout;
}

SettingsReader::SettingsReader (juce::AudioProcessorValueTreeState& state)
{
    for (const auto& spec : specs())
    {
        auto* value = state.getRawParameterValue (spec.id);
        jassert (value != nullptr);
        bindings.push_back ({ value, spec.apply });
    }
}

EngineSettings SettingsReader::read() const noexcept
{
    EngineSettings s;
    for (const auto& b : bindings)
        b.apply (s, b.value->load());
    return s;
}
}
