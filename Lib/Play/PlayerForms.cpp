#include "PlayerForms.h"

#include <Figures/Curves.h>

namespace MissingFigure
{
GroundField risingBetween(const Vec3& from, const Vec3& to)
{
    auto way = to - from;
    auto scaled = way / dot(way, way);

    return [from, scaled](const Vec3& ground)
    { return clamp01(dot(ground - from, scaled)); };
}
} // namespace MissingFigure
