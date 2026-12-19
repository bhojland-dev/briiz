#pragma once
#include <cstdint>

namespace briiz::dsp
{
    // xorshift32: cheap white noise and random drift, -1..1.
    struct Rng
    {
        uint32_t state = 0x12345678u;
        float next() noexcept
        {
            state ^= state << 13; state ^= state >> 17; state ^= state << 5;
            return (float) (int32_t) state * (1.0f / 2147483648.0f);
        }
    };

    // Pink (-3 dB/octave) noise from white noise (Paul Kellet's refined filter).
    struct PinkFilter
    {
        float b0 = 0, b1 = 0, b2 = 0, b3 = 0, b4 = 0, b5 = 0, b6 = 0;

        float process (float white) noexcept
        {
            b0 = 0.99886f * b0 + white * 0.0555179f;
            b1 = 0.99332f * b1 + white * 0.0750759f;
            b2 = 0.96900f * b2 + white * 0.1538520f;
            b3 = 0.86650f * b3 + white * 0.3104856f;
            b4 = 0.55000f * b4 + white * 0.5329522f;
            b5 = -0.7616f * b5 - white * 0.0168980f;
            const float pink = (b0 + b1 + b2 + b3 + b4 + b5 + b6 + white * 0.5362f) * 0.2f;
            b6 = white * 0.115926f;
            return pink;
        }
    };
}
