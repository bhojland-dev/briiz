#pragma once
#include <cmath>

namespace briiz::dsp
{
    // 4-pole transistor ladder low-pass. Topology-preserving (zero-delay feedback)
    // one-pole stages with a saturating input stage, so it self-oscillates
    // smoothly near maximum emphasis and drives nicely when the mixer is hot.
    struct Ladder
    {
        float s[4] {};

        void reset() noexcept { s[0] = s[1] = s[2] = s[3] = 0.0f; }

        // g = tan (pi * fc / sampleRate), k = feedback (about 4 self-oscillates).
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
