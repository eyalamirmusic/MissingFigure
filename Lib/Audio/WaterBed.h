#pragma once

#include "SmoothedControl.h"
#include "Voice.h"

#include <array>

namespace MissingFigure::Audio
{

// A narrow stream of water: a low hiss with many small separate bubbles.
class WaterBed
{
public:
    WaterBed(float sampleRate, RandomSource random) noexcept;

    void setAmount(float amount) noexcept { control.set(amount); }
    void beginBlock() noexcept { control.beginBlock(); }
    void render(MixBuffer& mix, int frameCount) noexcept;

private:
    struct Bubble
    {
        float phase = 0.0f;
        float step = 0.0f;
        float rise = 1.0f;
        float level = 0.0f;
        float attack = 0.0f;
        float decay = 0.0f;
        float leftGain = 0.0f;
        float rightGain = 0.0f;
    };

    void startBubble() noexcept;
    void addBubbles(float& left, float& right) noexcept;

    float rate;
    RandomSource noise;
    SmoothedControl control;

    BandpassFilter leftHiss;
    BandpassFilter rightHiss;
    float hissScale;
    float driftCoefficient;
    float driftTarget = 0.5f;
    float drift = 0.5f;

    std::array<Bubble, 12> bubbles;
    std::size_t nextBubble = 0;
};

} // namespace MissingFigure::Audio
