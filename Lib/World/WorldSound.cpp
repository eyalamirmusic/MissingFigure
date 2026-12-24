#include "WorldSound.h"

#include <algorithm>

namespace MissingFigure
{
namespace
{
constexpr auto fullPanDistance = 1.f;
}

Audio::SoundEvent heardFrom(const Frame& listener, const WorldSound& sound)
{
    auto local = listener.pointToLocal(sound.position);
    auto distance = length(local);

    return {.kind = sound.kind,
            .gain = sound.gain,
            .pan = local.x / std::max(distance, fullPanDistance),
            .distance = distance,
            .variation = sound.variation};
}
} // namespace MissingFigure
