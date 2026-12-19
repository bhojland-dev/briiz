// Offline render test for the Briiz engine.
// Plays notes through the engine, checks pitch, note priority, triggering,
// glide, self-oscillation and every factory preset, and writes a demo WAV.
//
// Usage: BriizRenderTest [demo.wav]
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "BriizEngine.h"
#include "Parameters.h"
#include "Presets.h"

namespace
{
constexpr double sr = 48000.0;
constexpr int blockSize = 256;
int failures = 0;

void check (bool ok, const juce::String& what)
{
    std::printf ("[%s] %s\n", ok ? "PASS" : "FAIL", what.toRawUTF8());
    if (! ok) ++failures;
}

struct Event { double time; juce::MidiMessage msg; };

// Renders `seconds` of mono audio while sending the given events.
std::vector<float> render (briiz::Engine& engine, const briiz::EngineSettings& s,
                           std::vector<Event> events, double seconds, int block = blockSize)
{
    std::vector<float> out;
    const int total = (int) (seconds * sr);
    juce::AudioBuffer<float> buf (2, block);
    size_t next = 0;
    std::sort (events.begin(), events.end(), [] (auto& a, auto& b) { return a.time < b.time; });

    for (int pos = 0; pos < total; pos += block)
    {
        const int n = std::min (block, total - pos);
        buf.setSize (2, n, false, false, true);
        buf.clear();
        juce::MidiBuffer midi;
        while (next < events.size() && (int) (events[next].time * sr) < pos + n)
        {
            midi.addEvent (events[next].msg, juce::jmax (0, (int) (events[next].time * sr) - pos));
            ++next;
        }
        engine.process (buf, midi, s);
        for (int i = 0; i < n; ++i) out.push_back (buf.getSample (0, i));
    }
    return out;
}

std::vector<float> slice (const std::vector<float>& x, double from, double to)
{
    const auto a = (size_t) (from * sr), b = std::min (x.size(), (size_t) (to * sr));
    return { x.begin() + (long) a, x.begin() + (long) b };
}

float rms (const std::vector<float>& x)
{
    double acc = 0;
    for (auto v : x) acc += (double) v * v;
    return x.empty() ? 0.0f : (float) std::sqrt (acc / (double) x.size());
}

float peak (const std::vector<float>& x)
{
    float p = 0;
    for (auto v : x) p = std::max (p, std::abs (v));
    return p;
}

bool finite (const std::vector<float>& x)
{
    for (auto v : x) if (! std::isfinite (v)) return false;
    return true;
}

// Pitch by normalised autocorrelation (searching 30 Hz .. 4 kHz).
float pitchOf (const std::vector<float>& x)
{
    const int n = (int) x.size();
    const int minLag = (int) (sr / 4000.0), maxLag = std::min ((int) (sr / 30.0), n / 2);
    std::vector<float> r ((size_t) maxLag + 2, 0.0f);
    for (int lag = minLag; lag <= maxLag + 1; ++lag)
    {
        double acc = 0, e1 = 0, e2 = 0;
        for (int i = 0; i + lag < n; ++i)
        {
            acc += (double) x[(size_t) i] * x[(size_t) (i + lag)];
            e1 += (double) x[(size_t) i] * x[(size_t) i];
            e2 += (double) x[(size_t) (i + lag)] * x[(size_t) (i + lag)];
        }
        r[(size_t) lag] = (float) (acc / std::sqrt (e1 * e2 + 1e-20));
    }
    // First strong peak (avoids octave errors at multiples of the period).
    float best = 0; int bestLag = minLag;
    for (int lag = minLag; lag <= maxLag; ++lag) best = std::max (best, r[(size_t) lag]);
    for (int lag = minLag + 1; lag <= maxLag; ++lag)
        if (r[(size_t) lag] > 0.9f * best && r[(size_t) lag] >= r[(size_t) lag - 1] && r[(size_t) lag] >= r[(size_t) lag + 1])
        { bestLag = lag; break; }
    const float a = r[(size_t) bestLag - 1], b = r[(size_t) bestLag], c = r[(size_t) bestLag + 1];
    const float shift = (a - c) / (2.0f * (a - 2.0f * b + c) + 1e-12f);
    return (float) sr / ((float) bestLag + shift);
}

float hz (int note) { return 440.0f * std::exp2 ((float) (note - 69) / 12.0f); }
bool near (float a, float b, float tolCents) { return std::abs (1200.0f * std::log2 (a / b)) < tolCents; }

juce::MidiMessage on (int n)  { return juce::MidiMessage::noteOn (1, n, (juce::uint8) 100); }
juce::MidiMessage off (int n) { return juce::MidiMessage::noteOff (1, n); }

// Plain, open-filter test patch: one reverse-saw oscillator at 8'.
briiz::EngineSettings plain()
{
    briiz::EngineSettings s;
    s.range = { 3, 3, 3 };
    s.on = { true, false, false };
    s.level = { 6.0f, 0.0f, 0.0f };
    s.cutoffHz = 12000.0f; s.emphasis = 0.0f; s.contour = 0.0f;
    s.lAttack = 0.001f; s.lSustain = 10.0f;
    return s;
}

struct TestProcessor : juce::AudioProcessor
{
    TestProcessor() : state (*this, nullptr, "BriizState", briiz::createParameterLayout()) {}
    const juce::String getName() const override { return "test"; }
    void prepareToPlay (double, int) override {}
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override {}
    double getTailLengthSeconds() const override { return 0; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    juce::AudioProcessorEditor* createEditor() override { return nullptr; }
    bool hasEditor() const override { return false; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override {}
    void setStateInformation (const void*, int) override {}
    juce::AudioProcessorValueTreeState state;
};
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    briiz::Engine engine;
    engine.prepare (sr, blockSize);

    // 1. Pitch accuracy across ranges
    for (int range : { 1, 2, 3, 4, 5 })
    {
        auto s = plain();
        s.range[0] = range;
        engine.reset();
        auto x = render (engine, s, { { 0.0, on (57) } }, 0.6);
        const float expected = hz (57) * std::exp2 ((float) (range - 3));
        const float got = pitchOf (slice (x, 0.3, 0.5));
        check (near (got, expected, 8.0f), "Osc 1 range " + briiz::rangeNames[range] + ": "
                                           + juce::String (got, 1) + " Hz (expected " + juce::String (expected, 1) + ")");
    }

    // 2. Osc 2 frequency knob: +7 semitones
    {
        auto s = plain();
        s.on = { false, true, false }; s.level = { 0, 6, 0 }; s.freq[1] = 7.0f;
        engine.reset();
        auto x = render (engine, s, { { 0.0, on (57) } }, 0.6);
        const float got = pitchOf (slice (x, 0.3, 0.5));
        check (near (got, hz (64), 8.0f), "Osc 2 frequency +7 st: " + juce::String (got, 1) + " Hz");
    }

    // 3. Low-note priority: hold 60, add 67 -> stays at 60; release 60 -> 67
    {
        auto s = plain();
        engine.reset();
        auto x = render (engine, s, { { 0.0, on (60) }, { 0.3, on (67) }, { 0.8, off (60) } }, 1.3);
        const float during = pitchOf (slice (x, 0.5, 0.75));
        const float after = pitchOf (slice (x, 1.0, 1.25));
        check (near (during, hz (60), 8.0f), "Low-note priority keeps lowest key: " + juce::String (during, 1) + " Hz");
        check (near (after, hz (67), 8.0f), "Releasing low key falls back to held key: " + juce::String (after, 1) + " Hz");
    }

    // 4. Single trigger: with no sustain, a legato second key must not re-trigger.
    {
        auto s = plain();
        s.lSustain = 0.0f; s.lDecay = 0.15f;
        engine.reset();
        auto x = render (engine, s, { { 0.0, on (60) }, { 0.6, on (55) } }, 1.0);
        const float legato = rms (slice (x, 0.65, 0.8));
        check (legato < 0.002f, "Single trigger: legato note does not re-trigger (rms " + juce::String (legato, 5) + ")");

        engine.reset();
        auto y = render (engine, s, { { 0.0, on (60) }, { 0.5, off (60) }, { 0.6, on (55) } }, 1.0);
        const float detached = rms (slice (y, 0.6, 0.7));
        check (detached > 0.02f, "Detached note re-triggers contours (rms " + juce::String (detached, 4) + ")");
    }

    // 5. Glide: halfway through a slow glide the pitch is between the notes.
    {
        auto s = plain();
        s.glideOn = true; s.glide = 6.0f;
        engine.reset();
        auto x = render (engine, s, { { 0.0, on (48) }, { 0.3, off (48) }, { 0.31, on (72) } }, 2.5);
        const float start = pitchOf (slice (x, 0.1, 0.28));
        const float mid = pitchOf (slice (x, 0.40, 0.48));
        const float end = pitchOf (slice (x, 2.2, 2.45));
        check (near (start, hz (48), 10.0f) && mid > hz (49) && mid < hz (71) && near (end, hz (72), 15.0f),
               "Glide 48->72: " + juce::String (start, 0) + " -> " + juce::String (mid, 0) + " -> " + juce::String (end, 0) + " Hz");

        s.glideOn = false;
        engine.reset();
        auto y = render (engine, s, { { 0.0, on (48) }, { 0.3, on (72) }, { 0.3, off (48) } }, 0.6);
        check (near (pitchOf (slice (y, 0.35, 0.55)), hz (72), 8.0f), "Glide off jumps immediately");
    }

    // 6. Release: Decay switch off -> quick release; on -> follows decay time.
    {
        auto s = plain();
        s.lDecay = 1.5f;
        engine.reset();
        auto x = render (engine, s, { { 0.0, on (60) }, { 0.5, off (60) } }, 1.0);
        check (rms (slice (x, 0.6, 0.7)) < 0.001f, "Decay switch off: sound stops quickly after key up");
        s.decayOn = true;
        engine.reset();
        auto y = render (engine, s, { { 0.0, on (60) }, { 0.5, off (60) } }, 1.0);
        check (rms (slice (y, 0.6, 0.7)) > 0.02f, "Decay switch on: sound rings out with the decay time");
    }

    // 7. Filter: low cutoff removes highs; self-oscillation at full emphasis.
    {
        auto s = plain();
        s.cutoffHz = 200.0f;
        engine.reset();
        auto dark = render (engine, s, { { 0.0, on (60) } }, 0.5);
        s.cutoffHz = 12000.0f;
        engine.reset();
        auto bright = render (engine, s, { { 0.0, on (60) } }, 0.5);
        auto hp = [] (const std::vector<float>& v) { std::vector<float> d; for (size_t i = 1; i < v.size(); ++i) d.push_back (v[i] - v[i - 1]); return rms (d); };
        check (hp (slice (dark, 0.2, 0.45)) < 0.2f * hp (slice (bright, 0.2, 0.45)), "Low cutoff darkens the sound");

        auto w = plain();
        w.on = { false, false, false };
        w.emphasis = 10.0f; w.cutoffHz = 1000.0f; w.kbd1 = w.kbd2 = false;
        engine.reset();
        auto x = render (engine, w, { { 0.0, on (60) } }, 1.5);
        const float f = pitchOf (slice (x, 1.0, 1.4));
        const float level = rms (slice (x, 1.0, 1.4));
        check (level > 0.03f && f > 700.0f && f < 1300.0f,
               "Filter self-oscillates at full emphasis: " + juce::String (f, 0) + " Hz, rms " + juce::String (level, 3));

        // Full keyboard tracking (1 + 2): pitch follows keys an octave apart.
        w.kbd1 = w.kbd2 = true;
        engine.reset();
        auto a = render (engine, w, { { 0.0, on (60) } }, 1.2);
        engine.reset();
        auto b = render (engine, w, { { 0.0, on (72) } }, 1.2);
        const float ratio = pitchOf (slice (b, 0.8, 1.1)) / pitchOf (slice (a, 0.8, 1.1));
        check (ratio > 1.8f && ratio < 2.2f, "Keyboard control 1+2 tracks the filter by octaves (ratio " + juce::String (ratio, 2) + ")");
    }

    // 8. Osc 3 as LFO into pitch (vibrato) via mod wheel.
    {
        auto s = plain();
        s.range[2] = 0; s.wave[2] = 0; s.osc3Ctrl = false; s.oscMod = true; s.modWheel = 0.5f;
        engine.reset();
        auto x = render (engine, s, { { 0.0, on (69) } }, 1.2);
        float lo = 1e9f, hi = 0;
        for (double t = 0.2; t < 1.1; t += 0.05)
        {
            const float f = pitchOf (slice (x, t, t + 0.04));
            lo = std::min (lo, f); hi = std::max (hi, f);
        }
        check (hi / lo > 1.1f, "Osc 3 (LO) modulates pitch with the mod wheel: " + juce::String (lo, 0) + "-" + juce::String (hi, 0) + " Hz");
    }

    // 9. Every preset: finite, audible, never clipping hard. Also build the demo.
    TestProcessor proc;
    briiz::SettingsReader reader (proc.state);
    std::vector<float> demo, presetPeaks;
    const int riff[] { 36, 36, 48, 36, 39, 41, 43, 46 };
    for (int p = 0; p < (int) briiz::factoryPresets().size(); ++p)
    {
        briiz::applyPreset (proc.state, p);
        auto s = reader.read();
        const bool lead = p == 1 || p == 4 || p == 5 || p == 6 || p == 9;
        std::vector<Event> ev;
        for (int k = 0; k < 8; ++k)
        {
            const int note = riff[k] + (lead ? 24 : 0);
            ev.push_back ({ k * 0.3, on (note) });
            ev.push_back ({ k * 0.3 + (lead ? 0.32 : 0.2), off (note) });
        }
        if (p == 7) ev = { { 0.0, on (55) }, { 2.2, off (55) } }; // wind: one long note
        engine.reset();
        auto x = render (engine, s, ev, 2.8);
        const auto& name = briiz::factoryPresets()[(size_t) p].name;
        check (finite (x) && peak (x) > 0.05f && peak (x) <= 1.0f,
               "Preset '" + name + "': peak " + juce::String (peak (x), 3) + ", rms " + juce::String (rms (x), 3));
        presetPeaks.push_back (peak (x));
        demo.insert (demo.end(), x.begin(), x.end());
        demo.insert (demo.end(), (size_t) (0.3 * sr), 0.0f);
    }

    // 10. Output level: the presets come out at a healthy level with VOLUME as the preset sets it.
    {
        std::sort (presetPeaks.begin(), presetPeaks.end());
        const float median = presetPeaks[presetPeaks.size() / 2];
        check (median > 0.5f, "Presets are loud enough: median peak " + juce::String (median, 3) + " ("
                              + juce::String (juce::Decibels::gainToDecibels (median), 1) + " dB)");
    }

    // 11. A host that sends a bigger block than it announced gets the same sound, not a crash.
    {
        auto s = plain();
        s.emphasis = 6.0f; s.cutoffHz = 900.0f; s.contour = 6.0f; s.fDecay = 0.3f;
        const std::vector<Event> ev { { 0.0, on (48) }, { 0.13, on (55) }, { 0.29, off (48) }, { 0.41, off (55) } };
        // Fresh engines: reset() keeps the analog drift and noise generators running.
        briiz::Engine a, b;
        a.prepare (sr, blockSize);
        b.prepare (sr, blockSize);
        auto normal = render (a, s, ev, 0.6);
        auto big = render (b, s, ev, 0.6, blockSize * 4 + 37);
        float maxDiff = normal.size() == big.size() ? 0.0f : 1.0f;
        for (size_t i = 0; i < std::min (normal.size(), big.size()); ++i)
            maxDiff = std::max (maxDiff, std::abs (normal[i] - big[i]));
        // The oversampler's filters round a little differently with other block lengths.
        check (maxDiff < 1.0e-6f, "Blocks bigger than announced render the same sound (largest difference "
                                  + juce::String (maxDiff, 9) + ")");
    }

    if (argc > 1)
    {
        juce::File file (juce::File::getCurrentWorkingDirectory().getChildFile (argv[1]));
        file.deleteFile();
        juce::WavAudioFormat wav;
        if (auto stream = file.createOutputStream())
        {
            std::unique_ptr<juce::AudioFormatWriter> writer (wav.createWriterFor (stream.get(), sr, 1, 24, {}, 0));
            if (writer)
            {
                stream.release();
                juce::AudioBuffer<float> b (1, (int) demo.size());
                std::copy (demo.begin(), demo.end(), b.getWritePointer (0));
                writer->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
                std::printf ("Wrote %s\n", file.getFullPathName().toRawUTF8());
            }
        }
    }

    std::printf ("\n%d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
