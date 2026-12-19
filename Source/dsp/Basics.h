#pragma once
#include <juce_core/juce_core.h>
#include <algorithm>
#include <cmath>

// Small building blocks shared by the Briiz sound engine.
namespace briiz::dsp
{
    // Coefficient of a one-pole (RC) smoother that covers about 63 % of a step in `seconds`.
    inline float onePoleCoef (float seconds, float sampleRate) noexcept
    {
        return 1.0f - std::exp (-1.0f / (std::max (seconds, 1.0e-5f) * sampleRate));
    }

    // Output gain: a preset at the default VOLUME peaks around -4 dBFS, like a hardware synth
    // into a line input. Before 0.4.1 it came out about 4 dB lower.
    inline constexpr float outputGain = 1.6f;

    // Fast enough, accurate tanh-style soft clipper.
    inline float softClip (float x) noexcept
    {
        x = juce::jlimit (-3.0f, 3.0f, x);
        return x * (27.0f + x * x) / (27.0f + 9.0f * x * x);
    }

    inline float midiToHz (float note) noexcept { return 440.0f * std::exp2 ((note - 69.0f) / 12.0f); }
}
