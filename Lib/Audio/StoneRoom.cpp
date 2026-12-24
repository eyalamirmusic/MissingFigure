#include "StoneRoom.h"

#include <bit>
#include <cmath>
#include <numbers>

namespace MissingFigure::Audio
{

namespace
{
constexpr auto longestReflectionSeconds = 0.06f;
constexpr auto defaultRoomSize = 0.35f;
constexpr auto roomGlideSeconds = 0.3f;
constexpr auto wallCutoffFrequency = 6500.0f;
constexpr auto roomLevel = 0.55f;

// Mixed signs keep the low end from building up.
constexpr auto reflectionGains =
    std::array<float, 5> {0.46f, -0.36f, 0.27f, 0.20f, -0.14f};
} // namespace

StoneRoom::StoneRoom(float sampleRate)
    : wallCoefficient(1.0f
                      - std::exp(-2.0f * std::numbers::pi_v<float>
                                 * wallCutoffFrequency / sampleRate))
    , control(defaultRoomSize, roomGlideSeconds, sampleRate)
{
    auto neededSamples =
        static_cast<std::size_t>(longestReflectionSeconds * sampleRate) + 2;
    history.assign(std::bit_ceil(neededSamples), 0.0f);
    positionMask = history.size() - 1;

    closeLeft = toSamples({2.9f, 4.7f, 7.1f, 10.3f, 13.9f}, sampleRate);
    closeRight = toSamples({3.7f, 5.3f, 8.3f, 11.3f, 15.1f}, sampleRate);
    wideLeft = toSamples({11.7f, 18.1f, 26.3f, 35.9f, 47.3f}, sampleRate);
    wideRight = toSamples({13.3f, 20.9f, 29.1f, 39.7f, 52.1f}, sampleRate);
}

StoneRoom::Delays
    StoneRoom::toSamples(const std::array<float, reflectionCount>& milliseconds,
                         float sampleRate) const noexcept
{
    auto delays = Delays {};

    for (auto index = std::size_t {0}; index < delays.size(); ++index)
        delays[index] =
            static_cast<std::size_t>(milliseconds[index] * 0.001f * sampleRate);

    return delays;
}

float StoneRoom::readReflections(const Delays& delays) const noexcept
{
    auto sum = 0.0f;

    for (auto index = std::size_t {0}; index < delays.size(); ++index)
        sum += reflectionGains[index]
               * history[(position - delays[index]) & positionMask];

    return sum;
}

void StoneRoom::render(MixBuffer& mix, int frameCount) noexcept
{
    for (auto index = 0; index < frameCount; ++index)
    {
        auto frame = static_cast<std::size_t>(index);
        auto size = control.next();
        auto input = mix.room[frame];

        wallState =
            withoutDenormals(wallState + (input - wallState) * wallCoefficient);
        history[position] = wallState;

        auto level = roomLevel * size * (2.0f - size);
        auto closeLevel = level * (1.0f - size);
        auto wideLevel = level * size;

        mix.left[frame] += closeLevel * readReflections(closeLeft)
                           + wideLevel * readReflections(wideLeft);
        mix.right[frame] += closeLevel * readReflections(closeRight)
                            + wideLevel * readReflections(wideRight);

        position = (position + 1) & positionMask;
    }
}

} // namespace MissingFigure::Audio
