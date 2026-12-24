#pragma once

#include <Core/Maths.h>

// The form of the bird, for a length of 1. `along` runs from 0 at the tip of the beak
// to 1 at the end of the tail.
namespace MissingFigure::BirdShape
{
// The bird's origin.
constexpr auto middle = 0.54f;

// Where the body opens into the wing.
constexpr auto wingFrom = 0.42f;
constexpr auto wingTo = 0.67f;

constexpr auto wingHeight = 0.02f;

// Straight out from here on the wing bends.
constexpr auto hinge = 0.078f;

// Out from the middle, and the line the wing turns about.
constexpr auto elbow = 0.21f;
constexpr auto wrist = 0.38f;
constexpr auto wingAxis = -0.09f;

float smooth(float from, float to, float value);

// `around` is 0 at the right side and a quarter turn on the back.
Vec3 bodyPoint(float along, float around);

// Down the wing from 0 at the shoulder to 1 at the tip, on the smooth outline before
// the feathers part it.
Vec3 leadingEdge(float outward);
Vec3 trailingEdge(float outward);

// Half the wing's thickness, and the height of its arch, at a share of the chord.
float wingThickness(float outward, float chord);
float wingArch(float outward, float chord);
} // namespace MissingFigure::BirdShape
