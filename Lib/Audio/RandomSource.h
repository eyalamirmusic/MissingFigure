#pragma once

#include <cstdint>

namespace MissingFigure::Audio
{

class RandomSource
{
public:
    explicit RandomSource(std::uint32_t seed = 1) noexcept
        : state(scramble(seed))
    {
    }

    std::uint32_t nextBits() noexcept
    {
        state ^= state << 13;
        state ^= state >> 17;
        state ^= state << 5;
        return state;
    }

    // From 0 up to, but not including, 1.
    float nextUnit() noexcept
    {
        return static_cast<float>(nextBits() >> 8) * (1.0f / 16777216.0f);
    }

    float nextBipolar() noexcept { return nextUnit() * 2.0f - 1.0f; }

    float nextBetween(float low, float high) noexcept
    {
        return low + (high - low) * nextUnit();
    }

private:
    static std::uint32_t scramble(std::uint32_t seed) noexcept
    {
        auto mixed = seed + 0x9e3779b9u;
        mixed = (mixed ^ (mixed >> 16)) * 0x85ebca6bu;
        mixed = (mixed ^ (mixed >> 13)) * 0xc2b2ae35u;
        mixed ^= mixed >> 16;
        return mixed == 0 ? 1u : mixed;
    }

    std::uint32_t state;
};

} // namespace MissingFigure::Audio
