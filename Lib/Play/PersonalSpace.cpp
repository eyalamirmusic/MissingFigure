#include "PersonalSpace.h"

#include "BodyAxis.h"

#include <Figures/Curves.h>

#include <cmath>

namespace MissingFigure
{
namespace
{
// Someone this near is not walked any closer to, and is made room for before.
constexpr auto elbowRoom = 0.52f;
constexpr auto noticedWithin = 0.8f;
constexpr auto headRoom = 1.8f;
} // namespace

Vec3 wayRoundOthers(const Frame& here,
                    const Vec3& heading,
                    const Vector<Frame>& others)
{
    auto result = heading;

    for (const auto& other: others)
    {
        auto isAlike = standAlike(here, other);
        auto offset = isAlike ? other.position - here.position
                              : shortestWay(BodyAxis::of(here), BodyAxis::of(other));
        auto toward = across(offset, here.up);
        auto level = length(toward);

        // Whoever lies across the way may be as near over the head as beside it.
        auto away = isAlike ? level : length(offset);

        if (away >= noticedWithin || level < 1.e-4f
            || std::abs(dot(offset, here.up)) > headRoom)
            continue;

        toward = toward / level;
        auto closing = dot(result, toward);

        if (closing <= 0.f)
            continue;

        // What would go into them goes round them instead, to the right if in doubt.
        auto side = cross(toward, here.up);
        auto taken = closing * (1.f - easeBetween(elbowRoom, noticedWithin, away));
        auto sideways = dot(result, side) < -0.01f ? -1.f : 1.f;

        result += side * (sideways * taken * 0.7f) - toward * taken;
    }

    return result;
}
} // namespace MissingFigure
