#include "SoundEngine.h"

#include <algorithm>
#include <cmath>

namespace MissingFigure::Audio
{

namespace
{
constexpr auto clipKnee = 0.7f;
constexpr auto stolenFadeSeconds = 0.0015f;

float softClip(float sample) noexcept
{
    auto magnitude = std::abs(sample);

    if (magnitude <= clipKnee)
        return sample;

    auto headroom = 1.0f - clipKnee;
    auto shaped = clipKnee + headroom * std::tanh((magnitude - clipKnee) / headroom);
    return std::copysign(std::min(shaped, 1.0f), sample);
}

float usableSampleRate(double sampleRate) noexcept
{
    auto isUsable = std::isfinite(sampleRate) && sampleRate > 0.0;
    return isUsable ? static_cast<float>(std::clamp(sampleRate, 8000.0, 384000.0))
                    : 48000.0f;
}
} // namespace

SoundEngine::SoundEngine(double sampleRate, std::uint32_t seed)
    : rate(usableSampleRate(sampleRate))
    , random(seed)
    , stolenFadeCoefficient(std::exp(-1.0f / (stolenFadeSeconds * rate)))
    , water(rate, RandomSource(seed ^ 0x57a7e2u))
    , room(rate)
{
}

bool SoundEngine::trigger(const SoundEvent& event) noexcept
{
    return events.push(event);
}

void SoundEngine::setWater(float amount) noexcept
{
    water.setAmount(amount);
}

void SoundEngine::setRoom(float size) noexcept
{
    room.setSize(size);
}

void SoundEngine::render(float* const* channels,
                         int channelCount,
                         int frameCount) noexcept
{
    if (frameCount <= 0)
        return;

    startQueuedEvents();
    water.beginBlock();
    room.beginBlock();

    for (auto firstFrame = 0; firstFrame < frameCount; firstFrame += maxMixFrames)
    {
        auto mixFrames = std::min(maxMixFrames, frameCount - firstFrame);
        mix.clear();

        for (auto& voice: voices)
        {
            if (voice.isActive())
                voice.render(mix, mixFrames);
        }

        addStolenVoiceFades(mixFrames);
        water.render(mix, mixFrames);
        room.render(mix, mixFrames);
        writeMix(channels, channelCount, firstFrame, mixFrames);
    }
}

void SoundEngine::startQueuedEvents() noexcept
{
    auto event = SoundEvent {};

    // Bounded, so a busy game thread cannot hold the audio thread here.
    for (auto count = 0; count < queueCapacity && events.pop(event); ++count)
        startVoice(event);
}

void SoundEngine::startVoice(const SoundEvent& event) noexcept
{
    incoming.start(event, rate, random);

    if (!incoming.isActive())
        return;

    auto quietest =
        std::min_element(voices.begin(),
                         voices.end(),
                         [](const Voice& first, const Voice& second)
                         { return first.getLoudness() < second.getLoudness(); });

    if (quietest->isActive())
    {
        if (quietest->getLoudness() > incoming.getLoudness())
            return;

        auto stopped = quietest->getLastFrame();
        stolenFade.left += stopped.left;
        stolenFade.right += stopped.right;
        stolenFade.room += stopped.room;
    }

    *quietest = incoming;
}

void SoundEngine::addStolenVoiceFades(int frameCount) noexcept
{
    for (auto index = 0; index < frameCount; ++index)
    {
        auto frame = static_cast<std::size_t>(index);
        stolenFade.left = withoutDenormals(stolenFade.left * stolenFadeCoefficient);
        stolenFade.right =
            withoutDenormals(stolenFade.right * stolenFadeCoefficient);
        stolenFade.room = withoutDenormals(stolenFade.room * stolenFadeCoefficient);

        mix.left[frame] += stolenFade.left;
        mix.right[frame] += stolenFade.right;
        mix.room[frame] += stolenFade.room;
    }
}

void SoundEngine::writeMix(float* const* channels,
                           int channelCount,
                           int firstFrame,
                           int frameCount) const noexcept
{
    for (auto channel = 0; channel < channelCount; ++channel)
    {
        auto* output = channels[channel];

        if (output == nullptr)
            continue;

        for (auto index = 0; index < frameCount; ++index)
        {
            auto frame = static_cast<std::size_t>(index);
            auto sample = 0.0f;

            if (channelCount == 1)
                sample = (mix.left[frame] + mix.right[frame]) * 0.70710678f;
            else if (channel == 0)
                sample = mix.left[frame];
            else if (channel == 1)
                sample = mix.right[frame];

            output[firstFrame + index] = softClip(sample);
        }
    }
}

} // namespace MissingFigure::Audio
