#pragma once

#include <Audio/SoundEvent.h>
#include <Core/Frame.h>

namespace MissingFigure
{
// A sound made somewhere in a place, before anyone hears it.
struct WorldSound
{
    Audio::SoundKind kind = Audio::SoundKind::FootstepStone;
    Vec3 position;

    // As in Audio::SoundEvent.
    float gain = 1.f;
    float variation = 0.f;
};

// The sound a place makes by itself, each 0 to 1.
struct Ambience
{
    float water = 0.f;
    float room = 0.f;
};

// The sound as heard from `listener`. Pan follows the listener's own right, so it
// holds whichever way is up, and eases to the middle within a metre.
Audio::SoundEvent heardFrom(const Frame& listener, const WorldSound& sound);
} // namespace MissingFigure
