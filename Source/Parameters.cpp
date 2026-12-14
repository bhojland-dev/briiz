#include "Parameters.h"

namespace briiz
{
namespace
{
    using Layout = juce::AudioProcessorValueTreeState::ParameterLayout;
    using juce::ParameterID;

    // Knobs marked 0..10 on the panel.
    std::unique_ptr<juce::AudioParameterFloat> dial (const char* id, const juce::String& name, float def)
    {
        return std::make_unique<juce::AudioParameterFloat> (
            ParameterID { id, 1 }, name, juce::NormalisableRange<float> (0.0f, 10.0f, 0.01f), def,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction (
                [] (float v, int) { return juce::String (v, 1); }));
    }

    // Envelope times in seconds with a logarithmic knob.
    std::unique_ptr<juce::AudioParameterFloat> timeParam (const char* id, const juce::String& name,
                                                          float minS, float maxS, float def)
    {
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
    }

    std::unique_ptr<juce::AudioParameterBool> toggle (const char* id, const juce::String& name, bool def)
    {
        return std::make_unique<juce::AudioParameterBool> (ParameterID { id, 1 }, name, def);
    }

    std::unique_ptr<juce::AudioParameterChoice> choice (const char* id, const juce::String& name,
                                                        const juce::StringArray& items, int def)
    {
        return std::make_unique<juce::AudioParameterChoice> (ParameterID { id, 1 }, name, items, def);
    }

    std::unique_ptr<juce::AudioParameterFloat> semis (const char* id, const juce::String& name, float range)
    {
        return std::make_unique<juce::AudioParameterFloat> (
            ParameterID { id, 1 }, name,
            juce::NormalisableRange<float> (-range, range, 0.001f), 0.0f,
            juce::AudioParameterFloatAttributes().withLabel ("st").withStringFromValueFunction (
                [] (float v, int) { return (v > 0 ? "+" : "") + juce::String (v, 2) + " st"; }));
    }
}

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    Layout layout;

    // ---- Controllers
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        ParameterID { pid::tune, 1 }, "Tune", juce::NormalisableRange<float> (-2.0f, 2.0f, 0.001f), 0.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction (
            [] (float v, int) { return (v > 0 ? "+" : "") + juce::String (juce::roundToInt (v * 100.0f)) + " ct"; })));
    layout.add (dial (pid::glide, "Glide", 2.0f));
    layout.add (dial (pid::modMix, "Modulation Mix", 0.0f));
    layout.add (toggle (pid::oscMod, "Oscillator Modulation", false));

    // ---- Keyboard section
    layout.add (toggle (pid::glideOn, "Glide On", false));
    layout.add (toggle (pid::decayOn, "Decay On", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        ParameterID { pid::modWheel, 1 }, "Mod Wheel", juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.0f));
    layout.add (std::make_unique<juce::AudioParameterInt> (ParameterID { pid::bendRange, 1 }, "Bend Range", 1, 12, 2));

    // ---- Oscillator bank
    layout.add (choice (pid::osc1Range, "Osc 1 Range", rangeNames, 2));
    layout.add (choice (pid::osc1Wave,  "Osc 1 Waveform", wave12Names, 2));
    layout.add (choice (pid::osc2Range, "Osc 2 Range", rangeNames, 2));
    layout.add (semis  (pid::osc2Freq,  "Osc 2 Frequency", 7.0f));
    layout.add (choice (pid::osc2Wave,  "Osc 2 Waveform", wave12Names, 2));
    layout.add (choice (pid::osc3Range, "Osc 3 Range", rangeNames, 3));
    layout.add (semis  (pid::osc3Freq,  "Osc 3 Frequency", 7.0f));
    layout.add (choice (pid::osc3Wave,  "Osc 3 Waveform", wave3Names, 3));
    layout.add (toggle (pid::osc3Ctrl,  "Osc 3 Control", true));

    // ---- Mixer
    layout.add (dial   (pid::mix1, "Osc 1 Volume", 8.0f));
    layout.add (toggle (pid::mix1On, "Osc 1 On", true));
    layout.add (dial   (pid::mix2, "Osc 2 Volume", 7.0f));
    layout.add (toggle (pid::mix2On, "Osc 2 On", true));
    layout.add (dial   (pid::mix3, "Osc 3 Volume", 5.0f));
    layout.add (toggle (pid::mix3On, "Osc 3 On", false));
    layout.add (dial   (pid::mixNoise, "Noise Volume", 3.0f));
    layout.add (toggle (pid::mixNoiseOn, "Noise On", false));
    layout.add (choice (pid::noiseColor, "Noise Color", { "White", "Pink" }, 0));

    // ---- Filter
    {
        // 10 Hz .. ~20 kHz, one knob turn = 11 octaves.
        juce::NormalisableRange<float> range (
            10.0f, 20480.0f,
            [] (float, float, float x) { return 10.0f * std::exp2 (x * 11.0f); },
            [] (float, float, float v) { return std::log2 (v / 10.0f) / 11.0f; });
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            ParameterID { pid::cutoff, 1 }, "Cutoff", range, 600.0f,
            juce::AudioParameterFloatAttributes().withLabel ("Hz").withStringFromValueFunction (
                [] (float v, int) { return v < 1000.0f ? juce::String (juce::roundToInt (v)) + " Hz"
                                                       : juce::String (v / 1000.0f, 2) + " kHz"; })));
    }
    layout.add (dial (pid::emphasis, "Emphasis", 3.0f));
    layout.add (dial (pid::contour, "Amount of Contour", 5.0f));
    layout.add (toggle (pid::filterMod, "Filter Modulation", false));
    layout.add (toggle (pid::kbd1, "Keyboard Control 1", true));
    layout.add (toggle (pid::kbd2, "Keyboard Control 2", false));
    layout.add (timeParam (pid::fAttack, "Filter Attack", 0.001f, 10.0f, 0.002f));
    layout.add (timeParam (pid::fDecay,  "Filter Decay",  0.004f, 30.0f, 0.4f));
    layout.add (dial (pid::fSustain, "Filter Sustain", 3.0f));

    // ---- Loudness
    layout.add (timeParam (pid::lAttack, "Loudness Attack", 0.001f, 10.0f, 0.002f));
    layout.add (timeParam (pid::lDecay,  "Loudness Decay",  0.004f, 30.0f, 0.8f));
    layout.add (dial (pid::lSustain, "Loudness Sustain", 8.0f));

    // ---- Output
    layout.add (dial (pid::volume, "Volume", 7.0f));
    layout.add (toggle (pid::a440, "A-440", false));

    return layout;
}
}

namespace briiz
{
std::atomic<float>* SettingsReader::get (juce::AudioProcessorValueTreeState& s, const char* id)
{
    auto* p = s.getRawParameterValue (id);
    jassert (p != nullptr);
    return p;
}

SettingsReader::SettingsReader (juce::AudioProcessorValueTreeState& s)
{
    tune = get (s, pid::tune);           glide = get (s, pid::glide);
    modMix = get (s, pid::modMix);       oscMod = get (s, pid::oscMod);
    glideOn = get (s, pid::glideOn);     decayOn = get (s, pid::decayOn);
    modWheel = get (s, pid::modWheel);   bendRange = get (s, pid::bendRange);
    range[0] = get (s, pid::osc1Range);  wave[0] = get (s, pid::osc1Wave);
    range[1] = get (s, pid::osc2Range);  wave[1] = get (s, pid::osc2Wave);
    range[2] = get (s, pid::osc3Range);  wave[2] = get (s, pid::osc3Wave);
    freq2 = get (s, pid::osc2Freq);      freq3 = get (s, pid::osc3Freq);
    osc3Ctrl = get (s, pid::osc3Ctrl);
    level[0] = get (s, pid::mix1);       on[0] = get (s, pid::mix1On);
    level[1] = get (s, pid::mix2);       on[1] = get (s, pid::mix2On);
    level[2] = get (s, pid::mix3);       on[2] = get (s, pid::mix3On);
    noise = get (s, pid::mixNoise);      noiseOn = get (s, pid::mixNoiseOn);
    noiseColor = get (s, pid::noiseColor);
    cutoff = get (s, pid::cutoff);       emphasis = get (s, pid::emphasis);
    contour = get (s, pid::contour);     filterMod = get (s, pid::filterMod);
    kbd1 = get (s, pid::kbd1);           kbd2 = get (s, pid::kbd2);
    fA = get (s, pid::fAttack); fD = get (s, pid::fDecay); fS = get (s, pid::fSustain);
    lA = get (s, pid::lAttack); lD = get (s, pid::lDecay); lS = get (s, pid::lSustain);
    volume = get (s, pid::volume);       a440 = get (s, pid::a440);
}

EngineSettings SettingsReader::read() const noexcept
{
    auto b = [] (const std::atomic<float>* p) { return p->load() > 0.5f; };
    auto f = [] (const std::atomic<float>* p) { return p->load(); };
    auto i = [] (const std::atomic<float>* p) { return juce::roundToInt (p->load()); };

    EngineSettings s;
    s.tuneSemis = f (tune);     s.glide = f (glide);       s.modMix = f (modMix);
    s.oscMod = b (oscMod);      s.glideOn = b (glideOn);   s.decayOn = b (decayOn);
    s.modWheel = f (modWheel);  s.bendRange = i (bendRange);
    for (size_t n = 0; n < 3; ++n)
    {
        s.range[n] = i (range[n]);
        s.wave[n]  = i (wave[n]);
        s.level[n] = f (level[n]);
        s.on[n]    = b (on[n]);
    }
    s.freq = { 0.0f, f (freq2), f (freq3) };
    s.osc3Ctrl = b (osc3Ctrl);
    s.noiseLevel = f (noise);   s.noiseOn = b (noiseOn);   s.pinkNoise = i (noiseColor) == 1;
    s.cutoffHz = f (cutoff);    s.emphasis = f (emphasis); s.contour = f (contour);
    s.filterMod = b (filterMod); s.kbd1 = b (kbd1);        s.kbd2 = b (kbd2);
    s.fAttack = f (fA); s.fDecay = f (fD); s.fSustain = f (fS);
    s.lAttack = f (lA); s.lDecay = f (lD); s.lSustain = f (lS);
    s.volume = f (volume);      s.a440 = b (a440);
    return s;
}
}
