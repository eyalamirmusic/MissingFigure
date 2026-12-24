#pragma once

#include <algorithm>
#include <cmath>
#include <numbers>

namespace MissingFigure::Audio
{

// Magnitudes below this are inaudible; zeroing them keeps feedback paths out of
// denormal range.
inline float withoutDenormals(float value) noexcept
{
    return std::abs(value) < 1.0e-15f ? 0.0f : value;
}

// Unity gain at the centre frequency.
class BandpassFilter
{
public:
    void tune(float frequency, float resonance, float sampleRate) noexcept
    {
        auto safeFrequency = std::clamp(frequency, 10.0f, sampleRate * 0.45f);
        auto warped =
            std::tan(std::numbers::pi_v<float> * safeFrequency / sampleRate);

        damping = 1.0f / std::max(resonance, 0.1f);
        firstGain = 1.0f / (1.0f + warped * (warped + damping));
        secondGain = warped * firstGain;
        thirdGain = warped * secondGain;
    }

    float process(float input) noexcept
    {
        auto difference = input - secondState;
        auto band = firstGain * firstState + secondGain * difference;
        auto low = secondState + secondGain * firstState + thirdGain * difference;

        firstState = withoutDenormals(2.0f * band - firstState);
        secondState = withoutDenormals(2.0f * low - secondState);
        return damping * band;
    }

    void reset() noexcept
    {
        firstState = 0.0f;
        secondState = 0.0f;
    }

private:
    float damping = 1.0f;
    float firstGain = 0.0f;
    float secondGain = 0.0f;
    float thirdGain = 0.0f;
    float firstState = 0.0f;
    float secondState = 0.0f;
};

} // namespace MissingFigure::Audio
