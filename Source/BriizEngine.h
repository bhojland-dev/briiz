#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <cmath>
#include "dsp/Basics.h"
#include "dsp/Contour.h"
#include "dsp/Ladder.h"
#include "dsp/Noise.h"
#include "dsp/Oscillator.h"

// Briiz sound engine.
//
// Signal flow, modelled on the classic 1970s three-oscillator monosynth:
//   3 VCOs + noise -> mixer (overdrives into the filter) -> 4-pole transistor
//   ladder low-pass -> VCA -> output.
// Modulation: Osc 3 and/or noise (Modulation Mix) scaled by the mod wheel,
// routed to oscillator pitch (Osc Mod) and/or filter cutoff (Filter Mod).
// Keyboard: monophonic, low-note priority, single trigger, exponential glide.
//
// The building blocks (oscillator, ladder filter, contours, noise) are in dsp/.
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

        // Where the smoothed controls are heading, and other values that only change per block.
        targetCut = std::log2 (juce::jlimit (10.0f, 22000.0f, s.cutoffHz));
        targetRes = s.emphasis / 10.0f;
        targetVol = s.volume / 10.0f;
        for (int i = 0; i < 3; ++i) targetLv[i] = s.on[(size_t) i] ? s.level[(size_t) i] / 10.0f : 0.0f;
        targetNoise = s.noiseOn ? s.noiseLevel / 10.0f : 0.0f;
        modMixAmt = s.modMix / 10.0f;
        contourOct = (s.contour / 10.0f) * 5.0f;
        fSustain = s.fSustain / 10.0f;
        lSustain = s.lSustain / 10.0f;
        smoothCoef = dsp::onePoleCoef (0.004f, rate);
        bendCoef = dsp::onePoleCoef (0.01f, rate);
        driftCoef = dsp::onePoleCoef (1.5f, rate);
    }

    // ---------------------------------------------------------------- per sample
    float renderSample (const EngineSettings& s) noexcept
    {
        // Parameter smoothing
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
        const float pink = pinkFilter.process (white);
        const float noise = s.pinkNoise ? pink : white * 0.6f;

        // Osc 3 first: it is also the modulation source.
        const float keyCV = keyPitch + smBend + s.tuneSemis;
        const float osc3Pitch = (s.osc3Ctrl ? keyCV : 60.0f + s.tuneSemis) + oscOffset[2] + drift[2] * 0.02f;
        const float o3 = osc[2].process (dsp::midiToHz (osc3Pitch), rate, shapes[2]);

        // Modulation bus: Osc 3 <-> noise, scaled by the mod wheel.
        const float modSrc = (1.0f - modMixAmt) * o3 + modMixAmt * noise * 1.4f;
        const float wheel = juce::jmax (s.modWheel, midiWheel);
        const float pitchMod = s.oscMod ? modSrc * wheel * wheel * 12.0f : 0.0f;
        const float filterModOct = s.filterMod ? modSrc * wheel * 4.0f : 0.0f;

        const float o1 = osc[0].process (dsp::midiToHz (keyCV + oscOffset[0] + pitchMod + drift[0] * 0.02f), rate, shapes[0]);
        const float o2 = osc[1].process (dsp::midiToHz (keyCV + oscOffset[1] + pitchMod + drift[1] * 0.02f), rate, shapes[1]);

        // Mixer: about 1/2 of full scale per oscillator at "10"; three hot
        // oscillators overdrive the filter input like the original.
        const float mix = 0.5f * (o1 * smLv[0] + o2 * smLv[1] + o3 * smLv[2]) + 0.6f * noise * smNoise;

        // Contours
        const float fe = fEnv.process (fA, fD, fSustain, fR);
        const float le = lEnv.process (lA, lD, lSustain, lR);

        // Filter cutoff in octaves
        const float cutOct = smCut
                           + contourOct * fe
                           + kbdTrack * (keyPitch + smBend - 60.0f) / 12.0f
                           + filterModOct;
        const float fc = juce::jlimit (8.0f, rate * 0.42f, std::exp2 (cutOct));
        const float g = std::tan (juce::MathConstants<float>::pi * fc / rate);
        const float k = smRes * 4.3f;

        // Tiny noise floor so the filter can start self-oscillating from silence.
        const float filtered = filter.process (mix + white * 1.0e-4f, g, k);

        // Passband drops as emphasis rises (as on the hardware); partly made up here.
        const float y = filtered * (1.0f + 0.35f * k) * le;
        return y * smVol * smVol * 1.6f * dsp::outputGain;
    }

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
    dsp::PinkFilter pinkFilter;
    float targetCut = 9.0f, targetRes = 0.0f, targetVol = 0.0f, targetLv[3] {}, targetNoise = 0.0f;
    float modMixAmt = 0.0f, contourOct = 0.0f, fSustain = 0.0f, lSustain = 0.0f;
    float dcX = 0, dcY = 0, refPhase = 0;
};
}
