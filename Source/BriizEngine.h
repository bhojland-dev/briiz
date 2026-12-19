#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <cmath>
#include <cstdint>

// Briiz sound engine.
//
// Signal flow, modelled on the classic 1970s three-oscillator monosynth:
//   3 VCOs + noise -> mixer (overdrives into the filter) -> 4-pole transistor
//   ladder low-pass -> VCA -> output.
// Modulation: Osc 3 and/or noise (Modulation Mix) scaled by the mod wheel,
// routed to oscillator pitch (Osc Mod) and/or filter cutoff (Filter Mod).
// Keyboard: monophonic, low-note priority, single trigger, exponential glide.
//
// The voice runs at 2x the host sample rate to keep the oscillators and the
// self-oscillating filter clean, then is decimated with a half-band filter.
namespace briiz
{
struct EngineSettings
{
    // Controllers
    float tuneSemis   = 0.0f;
    float glide       = 2.0f;   // 0..10
    float modMix      = 0.0f;   // 0..10 (0 = Osc 3, 10 = noise)
    bool  oscMod      = false;
    bool  glideOn     = false;
    bool  decayOn     = false;
    float modWheel    = 0.0f;   // 0..1 (panel wheel; MIDI CC1 is combined in the engine)
    int   bendRange   = 2;

    // Oscillators: range index 0..5 (LO, 32', 16', 8', 4', 2'), wave index 0..5
    std::array<int, 3>   range { 2, 2, 3 };
    std::array<int, 3>   wave  { 2, 2, 3 };
    std::array<float, 3> freq  { 0.0f, 0.0f, 0.0f }; // semitone offsets (osc 2 & 3)
    bool  osc3Ctrl    = true;

    // Mixer (levels 0..10)
    std::array<float, 3> level { 8.0f, 7.0f, 5.0f };
    std::array<bool, 3>  on    { true, true, false };
    float noiseLevel  = 3.0f;
    bool  noiseOn     = false;
    bool  pinkNoise   = false;

    // Filter
    float cutoffHz    = 600.0f;
    float emphasis    = 3.0f;   // 0..10
    float contour     = 5.0f;   // 0..10
    bool  filterMod   = false;
    bool  kbd1        = true;
    bool  kbd2        = false;
    float fAttack = 0.002f, fDecay = 0.4f, fSustain = 3.0f;

    // Loudness
    float lAttack = 0.002f, lDecay = 0.8f, lSustain = 8.0f;

    // Output
    float volume      = 7.0f;   // 0..10
    bool  a440        = false;
};

namespace dsp
{
    inline float polyBlep (float t, float dt) noexcept
    {
        if (t < dt)        { t /= dt; return t + t - t * t - 1.0f; }
        if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
        return 0.0f;
    }

    inline float onePoleCoef (float seconds, float sampleRate) noexcept
    {
        return 1.0f - std::exp (-1.0f / (std::max (seconds, 1.0e-5f) * sampleRate));
    }

    // Fast enough, accurate tanh-style soft clipper.
    inline float softClip (float x) noexcept
    {
        x = juce::jlimit (-3.0f, 3.0f, x);
        return x * (27.0f + x * x) / (27.0f + 9.0f * x * x);
    }

    struct Rng
    {
        uint32_t state = 0x12345678u;
        float next() noexcept // -1..1
        {
            state ^= state << 13; state ^= state >> 17; state ^= state << 5;
            return (float) (int32_t) state * (1.0f / 2147483648.0f);
        }
    };

    enum class Shape { Triangle, Shark, Saw, RevSaw, Square, Wide, Narrow };

    struct Oscillator
    {
        float phase = 0.0f;

        float process (float freqHz, float sampleRate, Shape shape) noexcept
        {
            const float dt = juce::jlimit (1.0e-7f, 0.45f, freqHz / sampleRate);
            const float p = phase;
            float out = 0.0f;

            auto saw = [&] { return 2.0f * p - 1.0f - polyBlep (p, dt); };
            auto tri = [&] { return 1.0f - 4.0f * std::abs (p - 0.5f); };
            auto pulse = [&] (float width)
            {
                float v = p < width ? 1.0f : -1.0f;
                v += polyBlep (p, dt);
                float t2 = p - width;
                if (t2 < 0.0f) t2 += 1.0f;
                v -= polyBlep (t2, dt);
                return v - (2.0f * width - 1.0f); // remove DC like the AC-coupled original
            };

            switch (shape)
            {
                case Shape::Triangle: out = tri(); break;
                case Shape::Shark:    out = 0.55f * (tri() - saw()); break; // triangle/saw "shark tooth"
                case Shape::Saw:      out = saw(); break;
                case Shape::RevSaw:   out = -saw(); break;
                case Shape::Square:   out = pulse (0.5f); break;
                case Shape::Wide:     out = pulse (0.30f) * 0.95f; break;
                case Shape::Narrow:   out = pulse (0.12f) * 1.1f; break;
            }

            phase += dt;
            if (phase >= 1.0f) phase -= 1.0f;
            return out;
        }
    };

    // Attack / Decay / Sustain contour generator with RC-style curves.
    // When the gate closes it falls with the decay time if the Decay switch is
    // on, otherwise quickly, like the original's release behaviour.
    struct Contour
    {
        float value = 0.0f;
        bool gate = false;
        bool attacking = false;

        void trigger() noexcept { gate = true; attacking = true; }
        void release() noexcept { gate = false; attacking = false; }
        void reset() noexcept { value = 0.0f; gate = attacking = false; }

        float process (float aCoef, float dCoef, float sustain, float rCoef) noexcept
        {
            if (gate)
            {
                if (attacking)
                {
                    value += (1.3f - value) * aCoef;
                    if (value >= 1.0f) { value = 1.0f; attacking = false; }
                }
                else
                {
                    value += (sustain - value) * dCoef;
                }
            }
            else
            {
                value += (0.0f - value) * rCoef;
                if (value < 1.0e-6f) value = 0.0f;
            }
            return value;
        }

        // Coefficients from front-panel times (seconds).
        static float attackCoef (float t, float sr) noexcept { return onePoleCoef (t / std::log (1.3f / 0.3f), sr); }
        static float decayCoef  (float t, float sr) noexcept { return onePoleCoef (t / 4.6f, sr); }
    };

    // 4-pole transistor ladder low-pass. Topology-preserving (zero-delay feedback)
    // one-pole stages with a saturating input stage, so it self-oscillates
    // smoothly near maximum emphasis and drives nicely when the mixer is hot.
    struct Ladder
    {
        float s[4] {};

        void reset() noexcept { s[0] = s[1] = s[2] = s[3] = 0.0f; }

        float process (float x, float g, float k) noexcept
        {
            const float G = g / (1.0f + g);
            const float G2 = G * G, G3 = G2 * G, G4 = G3 * G;
            const float sigma = (G3 * s[0] + G2 * s[1] + G * s[2] + s[3]) / (1.0f + g);
            const float y4est = (G4 * x + sigma) / (1.0f + k * G4);

            float u = std::tanh (x - k * y4est);

            for (int i = 0; i < 4; ++i)
            {
                const float v = (u - s[i]) * G;
                const float y = v + s[i];
                s[i] = y + v;
                u = y;
            }
            return u;
        }
    };
}

class Engine
{
public:
    void prepare (double hostSampleRate, int maxBlockSize)
    {
        hostRate = (float) hostSampleRate;
        rate = hostRate * 2.0f;

        oversampler = std::make_unique<juce::dsp::Oversampling<float>> (
            1, 1, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, false);
        maxBlock = juce::jmax (1, maxBlockSize);
        oversampler->initProcessing ((size_t) maxBlock);
        scratch.setSize (1, maxBlock);
        reset();
    }

    void reset()
    {
        for (auto& o : osc) o.phase = 0.0f;
        osc[1].phase = 0.31f; osc[2].phase = 0.67f;
        filter.reset();
        fEnv.reset(); lEnv.reset();
        heldCount = 0;
        held.fill (false);
        firstNotePlayed = false;
        midiBend = smBend = 0.0f;
        if (oversampler) oversampler->reset();
        dcX = dcY = 0.0f;
        smoothInit = false;
    }

    // Combined with the panel mod wheel (the higher one wins).
    void setMidiModWheel (float v) noexcept { midiWheel = v; }
    void setUiPitchBend (float v) noexcept { uiBend = v; } // -1..1 from the on-screen wheel

    int  getCurrentNote() const noexcept { return currentNote; }
    bool isGateOpen() const noexcept     { return heldCount > 0; }

    void process (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi, const EngineSettings& s)
    {
        const int numSamples = buffer.getNumSamples();
        if (numSamples == 0 || oversampler == nullptr || buffer.getNumChannels() == 0)
            return;

        updateBlockConstants (s);

        // A host should never send more samples than it announced in prepare(), but if one does,
        // the block is rendered in pieces of that size: the oversampler and the scratch buffer
        // are only that big, and nothing may be allocated on the audio thread.
        auto midiIt = midi.cbegin();
        for (int start = 0; start < numSamples; start += maxBlock)
        {
            const int n = juce::jmin (maxBlock, numSamples - start);
            renderChunk (buffer, start, n, midiIt, midi.cend(), s);
        }
        // Events stamped past the end of the block still count (as before).
        for (; midiIt != midi.cend(); ++midiIt)
            handleMidi ((*midiIt).getMessage());

        for (int ch = 1; ch < buffer.getNumChannels(); ++ch)
            buffer.copyFrom (ch, 0, buffer, 0, 0, numSamples);
    }

private:
    // ---------------------------------------------------------------- per chunk
    // Renders samples [start, start + n) of channel 0; n is at most maxBlock.
    void renderChunk (juce::AudioBuffer<float>& buffer, int start, int n,
                      juce::MidiBufferIterator& midiIt, juce::MidiBufferIterator midiEnd,
                      const EngineSettings& s)
    {
        auto hostBlock = juce::dsp::AudioBlock<float> (scratch).getSubBlock (0, (size_t) n);
        hostBlock.clear();
        auto up = oversampler->processSamplesUp (hostBlock);
        float* out = up.getChannelPointer (0);
        const int upSamples = (int) up.getNumSamples();

        for (int i = 0; i < upSamples; ++i)
        {
            const int hostPos = start + (i >> 1);
            while (midiIt != midiEnd && (*midiIt).samplePosition <= hostPos && (i & 1) == 0)
            {
                handleMidi ((*midiIt).getMessage());
                ++midiIt;
            }
            out[i] = renderSample (s);
        }

        oversampler->processSamplesDown (hostBlock);

        // DC blocker, A-440 reference tone.
        const float* mono = scratch.getReadPointer (0);
        auto* L = buffer.getWritePointer (0, start);
        for (int i = 0; i < n; ++i)
        {
            float y = mono[i];
            const float dc = y - dcX + 0.9995f * dcY;
            dcX = y; dcY = dc;
            y = dc;
            if (s.a440)
            {
                y += 0.25f * std::sin (refPhase);
                refPhase += juce::MathConstants<float>::twoPi * 440.0f / hostRate;
                if (refPhase > juce::MathConstants<float>::twoPi) refPhase -= juce::MathConstants<float>::twoPi;
            }
            L[i] = dsp::softClip (y);
        }
    }

    // ---------------------------------------------------------------- MIDI
    void handleMidi (const juce::MidiMessage& m)
    {
        if (m.isNoteOn())
        {
            const int n = m.getNoteNumber();
            const bool wasEmpty = heldCount == 0;
            if (! held[(size_t) n]) { held[(size_t) n] = true; ++heldCount; }
            const int low = lowestHeld();
            currentNote = low;
            targetPitch = (float) low;
            if (wasEmpty)
            {
                // Single trigger: contours only restart when no key was held.
                fEnv.trigger();
                lEnv.trigger();
                if (! firstNotePlayed) { keyPitch = targetPitch; firstNotePlayed = true; }
            }
        }
        else if (m.isNoteOff())
        {
            const int n = m.getNoteNumber();
            if (held[(size_t) n]) { held[(size_t) n] = false; --heldCount; }
            if (heldCount == 0)
            {
                fEnv.release();
                lEnv.release();
            }
            else
            {
                const int low = lowestHeld();
                currentNote = low;
                targetPitch = (float) low;
            }
        }
        else if (m.isPitchWheel())
        {
            midiBend = (float) (m.getPitchWheelValue() - 8192) / 8192.0f;
        }
        else if (m.isController())
        {
            if (m.getControllerNumber() == 1)
                midiWheel = (float) m.getControllerValue() / 127.0f;
        }
        if (m.isAllNotesOff() || m.isAllSoundOff())
        {
            held.fill (false);
            heldCount = 0;
            fEnv.release(); lEnv.release();
            if (m.isAllSoundOff()) { fEnv.reset(); lEnv.reset(); filter.reset(); }
        }
    }

    int lowestHeld() const noexcept
    {
        for (int i = 0; i < 128; ++i)
            if (held[(size_t) i]) return i;
        return currentNote;
    }

    // ---------------------------------------------------------------- per block
    static float rangeOffset (int idx) noexcept
    {
        // LO sits five and a half octaves under 8': sub-audio, for using Osc 3 as an LFO.
        static constexpr float offsets[] { -66.0f, -24.0f, -12.0f, 0.0f, 12.0f, 24.0f };
        return offsets[juce::jlimit (0, 5, idx)];
    }

    static dsp::Shape shapeFor (int osc, int idx) noexcept
    {
        using S = dsp::Shape;
        static constexpr S oscs12[] { S::Triangle, S::Shark, S::RevSaw, S::Square, S::Wide, S::Narrow };
        static constexpr S osc3[]   { S::Triangle, S::Saw,   S::RevSaw, S::Square, S::Wide, S::Narrow };
        idx = juce::jlimit (0, 5, idx);
        return osc == 2 ? osc3[idx] : oscs12[idx];
    }

    void updateBlockConstants (const EngineSettings& s)
    {
        fA = dsp::Contour::attackCoef (s.fAttack, rate);
        fD = dsp::Contour::decayCoef (s.fDecay, rate);
        lA = dsp::Contour::attackCoef (s.lAttack, rate);
        lD = dsp::Contour::decayCoef (s.lDecay, rate);
        fR = s.decayOn ? fD : dsp::onePoleCoef (0.006f, rate);
        lR = s.decayOn ? lD : dsp::onePoleCoef (0.006f, rate);

        // Glide: knob 0..10 -> RC time 2 ms .. ~6 s.
        const float glideTime = 0.002f * std::pow (3000.0f, s.glide / 10.0f);
        glideCoef = s.glideOn ? dsp::onePoleCoef (glideTime, rate) : 1.0f;

        for (int i = 0; i < 3; ++i)
        {
            float off = rangeOffset (s.range[(size_t) i]);
            float fine = (i == 0) ? 0.0f : s.freq[(size_t) i];
            // In LO the frequency knob covers a wider span (about 1.4 Hz .. 22 Hz around the centre).
            if (s.range[(size_t) i] == 0) fine *= 24.0f / 7.0f;
            oscOffset[(size_t) i] = off + fine;
            shapes[(size_t) i] = shapeFor (i, s.wave[(size_t) i]);
        }
        kbdTrack = (s.kbd1 ? 1.0f / 3.0f : 0.0f) + (s.kbd2 ? 2.0f / 3.0f : 0.0f);
        smoothCoef = dsp::onePoleCoef (0.004f, rate);
        bendCoef = dsp::onePoleCoef (0.01f, rate);
        driftCoef = dsp::onePoleCoef (1.5f, rate);
    }

    // ---------------------------------------------------------------- per sample
    float renderSample (const EngineSettings& s) noexcept
    {
        // Parameter smoothing
        const float targetCut = std::log2 (juce::jlimit (10.0f, 22000.0f, s.cutoffHz));
        const float targetRes = s.emphasis / 10.0f;
        const float targetVol = s.volume / 10.0f;
        float targetLv[3];
        for (int i = 0; i < 3; ++i) targetLv[i] = s.on[(size_t) i] ? s.level[(size_t) i] / 10.0f : 0.0f;
        const float targetNoise = s.noiseOn ? s.noiseLevel / 10.0f : 0.0f;

        if (! smoothInit)
        {
            smCut = targetCut; smRes = targetRes; smVol = targetVol; smNoise = targetNoise;
            for (int i = 0; i < 3; ++i) smLv[i] = targetLv[i];
            smoothInit = true;
        }
        smCut += (targetCut - smCut) * smoothCoef;
        smRes += (targetRes - smRes) * smoothCoef;
        smVol += (targetVol - smVol) * smoothCoef;
        smNoise += (targetNoise - smNoise) * smoothCoef;
        for (int i = 0; i < 3; ++i) smLv[i] += (targetLv[i] - smLv[i]) * smoothCoef;

        const float bendTarget = juce::jlimit (-1.0f, 1.0f, midiBend + uiBend) * (float) s.bendRange;
        smBend += (bendTarget - smBend) * bendCoef;

        // Keyboard CV with glide
        keyPitch += (targetPitch - keyPitch) * glideCoef;

        // Analog drift: very slow random wander of a couple of cents per oscillator.
        for (int i = 0; i < 3; ++i)
            drift[i] += (rng.next() * 0.9f - drift[i]) * driftCoef;

        // Noise
        const float white = rng.next();
        pink0 = 0.99886f * pink0 + white * 0.0555179f;
        pink1 = 0.99332f * pink1 + white * 0.0750759f;
        pink2 = 0.96900f * pink2 + white * 0.1538520f;
        pink3 = 0.86650f * pink3 + white * 0.3104856f;
        pink4 = 0.55000f * pink4 + white * 0.5329522f;
        pink5 = -0.7616f * pink5 - white * 0.0168980f;
        const float pink = (pink0 + pink1 + pink2 + pink3 + pink4 + pink5 + pink6 + white * 0.5362f) * 0.2f;
        pink6 = white * 0.115926f;
        const float noise = s.pinkNoise ? pink : white * 0.6f;

        // Osc 3 first: it is also the modulation source.
        const float keyCV = keyPitch + smBend + s.tuneSemis;
        const float osc3Pitch = (s.osc3Ctrl ? keyCV : 60.0f + s.tuneSemis) + oscOffset[2] + drift[2] * 0.02f;
        const float o3 = osc[2].process (midiToHz (osc3Pitch), rate, shapes[2]);

        // Modulation bus: Osc 3 <-> noise, scaled by the mod wheel.
        const float mixAmt = s.modMix / 10.0f;
        const float modSrc = (1.0f - mixAmt) * o3 + mixAmt * noise * 1.4f;
        const float wheel = juce::jmax (s.modWheel, midiWheel);
        const float pitchMod = s.oscMod ? modSrc * wheel * wheel * 12.0f : 0.0f;
        const float filterModOct = s.filterMod ? modSrc * wheel * 4.0f : 0.0f;

        const float o1 = osc[0].process (midiToHz (keyCV + oscOffset[0] + pitchMod + drift[0] * 0.02f), rate, shapes[0]);
        const float o2 = osc[1].process (midiToHz (keyCV + oscOffset[1] + pitchMod + drift[1] * 0.02f), rate, shapes[1]);

        // Mixer: about 1/2 of full scale per oscillator at "10"; three hot
        // oscillators overdrive the filter input like the original.
        const float mix = 0.5f * (o1 * smLv[0] + o2 * smLv[1] + o3 * smLv[2]) + 0.6f * noise * smNoise;

        // Contours
        const float fe = fEnv.process (fA, fD, s.fSustain / 10.0f, fR);
        const float le = lEnv.process (lA, lD, s.lSustain / 10.0f, lR);

        // Filter cutoff in octaves
        const float cutOct = smCut
                           + (s.contour / 10.0f) * 5.0f * fe
                           + kbdTrack * (keyPitch + smBend - 60.0f) / 12.0f
                           + filterModOct;
        const float fc = juce::jlimit (8.0f, rate * 0.42f, std::exp2 (cutOct));
        const float g = std::tan (juce::MathConstants<float>::pi * fc / rate);
        const float k = smRes * 4.3f;

        // Tiny noise floor so the filter can start self-oscillating from silence.
        const float filtered = filter.process (mix + white * 1.0e-4f, g, k);

        // Passband drops as emphasis rises (as on the hardware); partly made up here.
        const float y = filtered * (1.0f + 0.35f * k) * le;
        return y * smVol * smVol * 1.6f;
    }

    static float midiToHz (float note) noexcept { return 440.0f * std::exp2 ((note - 69.0f) / 12.0f); }

    // ---------------------------------------------------------------- state
    float hostRate = 44100.0f, rate = 88200.0f;
    std::unique_ptr<juce::dsp::Oversampling<float>> oversampler;
    juce::AudioBuffer<float> scratch;   // maxBlock samples, mono
    int maxBlock = 512;

    std::array<dsp::Oscillator, 3> osc;
    std::array<dsp::Shape, 3> shapes {};
    std::array<float, 3> oscOffset {};
    dsp::Ladder filter;
    dsp::Contour fEnv, lEnv;
    dsp::Rng rng;

    std::array<bool, 128> held {};
    int heldCount = 0;
    int currentNote = 60;
    bool firstNotePlayed = false;
    float targetPitch = 60.0f, keyPitch = 60.0f;

    float midiBend = 0.0f, uiBend = 0.0f, smBend = 0.0f, midiWheel = 0.0f;
    float fA = 0, fD = 0, fR = 0, lA = 0, lD = 0, lR = 0, glideCoef = 1.0f, kbdTrack = 0.0f;
    float smoothCoef = 0.01f, bendCoef = 0.01f, driftCoef = 0.0001f;
    bool smoothInit = false;
    float smCut = 9.0f, smRes = 0.0f, smVol = 0.0f, smNoise = 0.0f, smLv[3] {};
    float drift[3] {};
    float pink0 = 0, pink1 = 0, pink2 = 0, pink3 = 0, pink4 = 0, pink5 = 0, pink6 = 0;
    float dcX = 0, dcY = 0, refPhase = 0;
};
}
