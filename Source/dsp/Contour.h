#pragma once
#include "Basics.h"

namespace briiz::dsp
{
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
}
