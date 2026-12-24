#pragma once

#include "SmoothedControl.h"
#include "Voice.h"

#include <array>
#include <vector>

namespace MissingFigure::Audio
{

// A handful of separate early reflections, with no feedback and so no tail.
// Size crossfades between the reflections of a close room and a wider one, which
// keeps the pitch steady while it moves. Zero is dry.
class StoneRoom
{
public:
    explicit StoneRoom(float sampleRate);

    void setSize(float size) noexcept { control.set(size); }
    void beginBlock() noexcept { control.beginBlock(); }
    void render(MixBuffer& mix, int frameCount) noexcept;

private:
    static constexpr int reflectionCount = 5;
    using Delays = std::array<std::size_t, reflectionCount>;

    Delays toSamples(const std::array<float, reflectionCount>& milliseconds,
                     float sampleRate) const noexcept;
    float readReflections(const Delays& delays) const noexcept;

    std::vector<float> history;
    std::size_t positionMask = 0;
    std::size_t position = 0;

    Delays closeLeft;
    Delays closeRight;
    Delays wideLeft;
    Delays wideRight;

    float wallCoefficient;
    float wallState = 0.0f;
    SmoothedControl control;
};

} // namespace MissingFigure::Audio
