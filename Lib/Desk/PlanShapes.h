#pragma once

#include <Core/Maths.h>

namespace MissingFigure
{
// Outlines drawn on a flat surface seen from above: x is right and y runs toward
// the viewer, so a plan point (x, y) lies at (x, 0, y) in the surface's frame.
using Plan = Vector<Vec2>;

float cross2(const Vec2& a, const Vec2& b);

// Positive when the outline runs counter-clockwise with x right and y up.
float signedArea(const Plan& plan);

Vec2 centroid(const Plan& plan);

bool contains(const Plan& plan, const Vec2& point);

// Every corner moved inward along its mitre, which is cut short at sharp corners.
Plan insetPlan(const Plan& plan, float distance);

Plan rectanglePlan(const Vec2& smallest, const Vec2& largest);
Plan roundedPlan(const Plan& plan, float radius, int steps = 3);

// Indices into a simple outline, three per triangle, wound as the outline is.
Vector<int> triangulate(const Plan& plan);

// Both convex or `plan` a triangle; empty when they do not meet. The cut points on
// an edge do not depend on which way round the edge is walked.
Plan clipToConvex(const Plan& plan, const Plan& region);
} // namespace MissingFigure
