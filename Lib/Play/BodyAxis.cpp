#include "BodyAxis.h"

#include <Figures/Curves.h>

namespace MissingFigure
{
BodyAxis BodyAxis::of(const Frame& standing)
{
    return {standing.position + standing.up * 0.3f,
            standing.position + standing.up * 1.55f};
}

Vec3 shortestWay(const BodyAxis& from, const BodyAxis& to)
{
    constexpr auto parallel = 1.e-6f;

    auto a = from.high - from.low;
    auto b = to.high - to.low;
    auto apart = from.low - to.low;
    auto aa = dot(a, a);
    auto bb = dot(b, b);
    auto ab = dot(a, b);
    auto spread = aa * bb - ab * ab;

    auto alongA = spread > parallel
                      ? clamp01((ab * dot(b, apart) - dot(a, apart) * bb) / spread)
                      : 0.f;
    auto alongB = clamp01((ab * alongA + dot(b, apart)) / bb);
    alongA = clamp01((ab * alongB - dot(a, apart)) / aa);

    return to.low + b * alongB - (from.low + a * alongA);
}

bool standAlike(const Frame& one, const Frame& other)
{
    constexpr auto alike = 0.9f;

    return one.up == Vec3 {} || other.up == Vec3 {} || dot(one.up, other.up) > alike;
}
} // namespace MissingFigure
