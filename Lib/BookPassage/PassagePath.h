#pragma once

#include <Core/Frame.h>

namespace MissingFigure
{
// Everything in the passage is a function of `along`: metres walked beside the
// flight, 0 where the stone begins to change and passageLength where the desk's own
// book takes over. Before and after, the way runs straight on.
constexpr auto passageLength = 12.5f;

// The stone landing before the flight.
constexpr auto passageLandingLength = 2.2f;

// Metres to one unit of DeskLayout at the desk's end: the book is 2.67 m high there.
// At the court's end a metre is a metre.
constexpr auto passageDeskScale = 3.f;

// The foot of the flight's near side: up is up, forward the way to the desk and
// right into the stone.
Frame passageSection(float along);

// A point on the ground, this far out from the flight.
Vec3 passageGroundPoint(float along, float out);

// From the flight to the outer edge of the way.
float passageWidth(float along);

// Metres here to one of the place it seems to be: 1 at the court, passageDeskScale
// at the desk.
float passageScale(float along);

// 0 before `from`, 1 after `to`, and level at both; all in shares of the length.
float passageEase(float along, float from, float to);

float mixed(float from, float to, float amount);
Vec2 mixed(const Vec2& from, const Vec2& to, float amount);
} // namespace MissingFigure
