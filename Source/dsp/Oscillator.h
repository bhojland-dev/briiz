#pragma once
#include "Basics.h"

namespace briiz::dsp
{
    inline float polyBlep (float t, float dt) noexcept
    {
        if (t < dt)        { t /= dt; return t + t - t * t - 1.0f; }
        if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
        return 0.0f;
    }

    enum class Shape { Triangle, Shark, Saw, RevSaw, Square, Wide, Narrow };

    // One band-limited (polyBLEP) oscillator with the six panel waveforms.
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
}
