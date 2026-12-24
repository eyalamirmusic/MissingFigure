#include "WaterBed.h"

#include <cmath>

namespace MissingFigure::Audio
{

namespace
{
constexpr auto waterGlideSeconds = 0.4f;
constexpr auto hissLevel = 0.07f;
constexpr auto bubbleLevel = 0.03f;
constexpr auto waterRoomSend = 0.4f;
constexpr auto driftChangesPerSecond = 3.0f;

// Takes a phase in cycles, from 0 to 1.
float approximateSine(float phase) noexcept
{
    auto centred = phase - 0.5f;
    return -(8.0f * centred - 16.0f * centred * std::abs(centred));
}
} // namespace

WaterBed::WaterBed(float sampleRate, RandomSource random) noexcept
    : rate(sampleRate)
    , noise(random)
    , control(0.0f, waterGlideSeconds, sampleRate)
    , hissScale(hissLevel * std::sqrt(sampleRate / 48000.0f))
    , driftCoefficient(1.0f - std::exp(-1.0f / (0.35f * sampleRate)))
{
    leftHiss.tune(1050.0f, 0.45f, rate);
    rightHiss.tune(1180.0f, 0.45f, rate);
}

void WaterBed::render(MixBuffer& mix, int frameCount) noexcept
{
    for (auto index = 0; index < frameCount; ++index)
    {
        auto amount = control.next();

        if (control.isSilent())
            continue;

        if (noise.nextUnit() < driftChangesPerSecond / rate)
            driftTarget = noise.nextUnit();

        drift += (driftTarget - drift) * driftCoefficient;

        if (noise.nextUnit() < (8.0f + 52.0f * amount) / rate)
            startBubble();

        auto hiss = hissScale * (0.75f + 0.5f * drift);
        auto left = leftHiss.process(noise.nextBipolar() * hiss);
        auto right = rightHiss.process(noise.nextBipolar() * hiss);
        addBubbles(left, right);

        auto frame = static_cast<std::size_t>(index);
        mix.left[frame] += left * amount;
        mix.right[frame] += right * amount;
        mix.room[frame] += (left + right) * 0.5f * waterRoomSend * amount;
    }
}

void WaterBed::startBubble() noexcept
{
    auto& bubble = bubbles[nextBubble];
    nextBubble = (nextBubble + 1) % bubbles.size();

    // One still sounding is left to finish.
    if (bubble.level > 1.0e-3f)
        return;

    auto smallness = noise.nextUnit();
    auto frequency = 420.0f * std::exp2(smallness * 2.4f);
    auto duration = noise.nextBetween(0.030f, 0.075f) * (1.4f - smallness);
    auto place = noise.nextUnit();

    bubble.phase = 0.0f;
    bubble.step = frequency / rate;
    bubble.rise = std::exp2(noise.nextBetween(1.0f, 5.0f) / rate);
    bubble.level = bubbleLevel * noise.nextBetween(0.25f, 1.0f);
    bubble.attack = 0.0f;
    bubble.decay = std::exp(std::log(0.001f) / (duration * rate));
    bubble.leftGain = std::sqrt(1.0f - place);
    bubble.rightGain = std::sqrt(place);
}

void WaterBed::addBubbles(float& left, float& right) noexcept
{
    auto attackStep = 1.0f / (0.002f * rate);

    for (auto& bubble: bubbles)
    {
        if (bubble.level <= 1.0e-6f)
            continue;

        bubble.attack = std::min(1.0f, bubble.attack + attackStep);
        auto sample = approximateSine(bubble.phase) * bubble.level * bubble.attack;
        left += sample * bubble.leftGain;
        right += sample * bubble.rightGain;

        bubble.phase += bubble.step;
        bubble.step *= bubble.rise;
        bubble.level *= bubble.decay;

        if (bubble.phase >= 1.0f)
            bubble.phase -= 1.0f;
    }
}

} // namespace MissingFigure::Audio
