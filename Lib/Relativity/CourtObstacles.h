#pragma once

#include <Play/CameraObstacle.h>

namespace MissingFigure
{
// The court's walls, stairs, posts and furniture as boxes along its axes, worked out
// from its solids. Slanting rails are left out: they are too thin to matter to the
// camera, and the floors end at them. Built once, on first use.
const Vector<CameraObstacle>& courtObstacles();
} // namespace MissingFigure
