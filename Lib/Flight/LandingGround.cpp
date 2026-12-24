#include "LandingGround.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace MissingFigure
{
namespace
{
constexpr auto sameHeight = 0.05f;
constexpr auto closestSpacing = 1.f;
constexpr auto mostSpotsAcross = 32.f;

bool isLevel(const SurfacePatch& patch)
{
    auto height = patch.axesAt(patch.edges[0].from).position.y;

    for (auto i = 0; i < patch.edgeCount(-1); ++i)
    {
        auto axes = patch.axesAt(patch.edges[i].from);

        if (axes.up.y < 0.999f || std::abs(axes.position.y - height) > sameHeight)
            return false;
    }

    return true;
}

bool isClearOfBlocker(const SurfacePatch& patch, int blocker, const Vec2& position)
{
    auto first = patch.firstEdge(blocker);

    for (auto i = first; i < first + patch.edgeCount(blocker); ++i)
        if (dot(position - patch.edges[i].from, patch.edges[i].outward)
            < -LandingGround::clearance)
            return true;

    return false;
}

bool isClear(const SurfacePatch& patch, const Vec2& position)
{
    if (!patch.isInside(position, -LandingGround::clearance))
        return false;

    for (auto i = 0; i < patch.blockerCount(); ++i)
        if (!isClearOfBlocker(patch, i, position))
            return false;

    return true;
}

int countAcross(float size)
{
    auto spacing = std::max(closestSpacing, size / mostSpotsAcross);
    return std::max(1, (int) std::ceil(size / spacing));
}
} // namespace

LandingGround::Bounds LandingGround::Bounds::of(const SurfacePatch& patch)
{
    constexpr auto endless = std::numeric_limits<float>::max();

    auto first = patch.axesAt(patch.edges[0].from);
    auto middle = Vec2 {};
    auto result = Bounds {first.position, first.position};

    auto isFlat = [&](const Vec2& position)
    { return distance(patch.axesAt(position).up, first.up) < 1.e-6f; };

    for (auto i = 0; i < patch.edgeCount(-1); ++i)
    {
        auto corner = patch.edges[i].from;
        auto place = patch.axesAt(corner).position;
        middle += corner / (float) patch.edgeCount(-1);

        if (!isFlat(corner))
            return {{-endless, -endless, -endless}, {endless, endless, endless}};

        result.low = {std::min(result.low.x, place.x),
                      std::min(result.low.y, place.y),
                      std::min(result.low.z, place.z)};
        result.high = {std::max(result.high.x, place.x),
                       std::max(result.high.y, place.y),
                       std::max(result.high.z, place.z)};
    }

    if (!isFlat(middle))
        return {{-endless, -endless, -endless}, {endless, endless, endless}};

    return result;
}

bool LandingGround::Bounds::mayCover(const Bounds& there) const
{
    // More than rounding makes of places this far out.
    constexpr auto reach = clearance + 0.01f;

    return high.y > there.low.y && low.x < there.high.x + reach
           && high.x > there.low.x - reach && low.z < there.high.z + reach
           && high.z > there.low.z - reach;
}

LandingGround::LandingGround(const SurfaceNetwork& networkToUse,
                             const Airspace& airspace)
    : network(&networkToUse)
{
    for (const auto& patch: network->patches())
        bounds.add(Bounds::of(patch));

    for (auto index = 0; index < network->patches().size(); ++index)
        if (!network->patch(index).transitional && isLevel(network->patch(index)))
            addSpots(index, airspace);
}

void LandingGround::addSpots(int index, const Airspace& airspace)
{
    const auto& patch = network->patch(index);
    auto above = Vector<int> {};

    for (auto other = 0; other < bounds.size(); ++other)
        if (bounds[other].mayCover(bounds[index]))
            above.add(other);

    auto isCoveredByAny = [&](const Vec3& spot)
    {
        return std::any_of(above.begin(),
                           above.end(),
                           [&](int other) { return isCovered(spot, other); });
    };

    auto low = patch.edges[0].from;
    auto high = low;

    for (auto i = 0; i < patch.edgeCount(-1); ++i)
    {
        low = min(low, patch.edges[i].from);
        high = max(high, patch.edges[i].from);
    }

    auto size = high - low;
    auto columns = countAcross(size.x);
    auto rows = countAcross(size.y);

    for (auto row = 0; row < rows; ++row)
    {
        for (auto column = 0; column < columns; ++column)
        {
            auto share = Vec2 {((float) column + 0.5f) / (float) columns,
                               ((float) row + 0.5f) / (float) rows};
            auto position = low + size * share;

            if (!isClear(patch, position))
                continue;

            auto spot = patch.axesAt(position).position;

            if (airspace.room(levelOf(spot)) >= clearance && !isCoveredByAny(spot))
                points.add(spot);
        }
    }
}

bool LandingGround::isCovered(const Vec3& world, int byPatch) const
{
    if (!bounds[byPatch].mayCover({world, world}))
        return false;

    const auto& patch = network->patch(byPatch);
    auto nearest = patch.axesAt(patch.closestTo(world)).position;

    return nearest.y > world.y + sameHeight
           && distance(levelOf(nearest), levelOf(world)) < clearance;
}

bool LandingGround::isOpenSky(const Vec3& world) const
{
    for (auto index = 0; index < bounds.size(); ++index)
        if (isCovered(world, index))
            return false;

    return true;
}
} // namespace MissingFigure
