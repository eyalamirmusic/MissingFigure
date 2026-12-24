#include "Voice.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace MissingFigure::Audio
{

namespace
{
constexpr auto directReferenceDistance = 2.0f;
constexpr auto roomReferenceDistance = 6.0f;
constexpr auto closeCutoffFrequency = 16000.0f;

float clampedInput(float value, float low, float high, float fallback) noexcept
{
    return std::isfinite(value) ? std::clamp(value, low, high) : fallback;
}

float attenuationAt(float distance, float referenceDistance) noexcept
{
    return referenceDistance / (referenceDistance + distance);
}
} // namespace

void Voice::start(const SoundEvent& event,
                  float sampleRate,
                  RandomSource& random) noexcept
{
    auto gain = clampedInput(event.gain, 0.0f, 2.0f, 0.0f);
    auto pan = clampedInput(event.pan, -1.0f, 1.0f, 0.0f);
    auto distance = clampedInput(event.distance, 0.0f, 1000.0f, 0.0f);
    auto variation = clampedInput(event.variation, -1.0f, 1.0f, 0.0f);

    auto recipe = createSoundRecipe(event.kind, variation, random);
    layerCount = recipe.layerCount;
    trim = recipe.trim;
    totalLayerGain = 1.0e-6f;
    remainingFrames = 0;

    for (auto index = 0; index < layerCount; ++index)
    {
        auto position = static_cast<std::size_t>(index);
        const auto& description = recipe.layers[position];
        layers[position].start(
            description, sampleRate, RandomSource(random.nextBits()));
        totalLayerGain += description.gain;
        remainingFrames =
            std::max(remainingFrames, layers[position].getRemainingFrames());
    }

    auto direct = gain * attenuationAt(distance, directReferenceDistance);
    auto angle = (pan + 1.0f) * std::numbers::pi_v<float> * 0.25f;
    leftGain = direct * std::cos(angle);
    rightGain = direct * std::sin(angle);
    roomGain = gain * attenuationAt(distance, roomReferenceDistance);
    nominalLevel = recipe.nominalPeak * direct;

    auto cutoff = closeCutoffFrequency / (1.0f + distance * 0.12f);
    auto angularStep = 2.0f * std::numbers::pi_v<float> * cutoff / sampleRate;
    airCoefficient = 1.0f - std::exp(-angularStep);
    airState = 0.0f;

    // Time for the air filter to settle after the last layer.
    remainingFrames += static_cast<int>(8.0f / airCoefficient);
    lastFrame = {};

    if (gain <= 0.0f)
        remainingFrames = 0;
}

void Voice::render(MixBuffer& mix, int frameCount) noexcept
{
    frameCount = std::min(frameCount, remainingFrames);
    remainingFrames -= frameCount;
    auto sum = std::array<float, maxMixFrames> {};

    for (auto index = 0; index < layerCount; ++index)
    {
        auto& layer = layers[static_cast<std::size_t>(index)];

        if (!layer.isFinished())
            layer.render(sum.data(), frameCount);
    }

    for (auto index = 0; index < frameCount; ++index)
    {
        auto frame = static_cast<std::size_t>(index);
        auto sample = sum[frame] * trim;
        airState = withoutDenormals(airState + (sample - airState) * airCoefficient);

        lastFrame.left = airState * leftGain;
        lastFrame.right = airState * rightGain;
        lastFrame.room = airState * roomGain;

        mix.left[frame] += lastFrame.left;
        mix.right[frame] += lastFrame.right;
        mix.room[frame] += lastFrame.room;
    }
}

float Voice::getLoudness() const noexcept
{
    if (!isActive())
        return 0.0f;

    auto remaining = 0.0f;

    for (auto index = 0; index < layerCount; ++index)
        remaining += layers[static_cast<std::size_t>(index)].getRemainingGain();

    return nominalLevel * remaining / totalLayerGain;
}

} // namespace MissingFigure::Audio
