#include "CameraObstacle.h"

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
namespace
{
constexpr auto curveSlabs = 8;

CameraObstacle slabUnder(const Frame& top, float width, float depth, float thickness)
{
    return {top.movedTo(top.pointAlong(0.f, -thickness * 0.5f, 0.f)),
            {width, thickness, depth}};
}

float clearOf(const CameraObstacle& obstacle,
              const Vec3& from,
              const Vec3& direction,
              float reach,
              float radius)
{
    constexpr auto touching = 1.e-3f;
    constexpr auto mostSteps = 160;

    auto nearest =
        std::clamp(dot(obstacle.centre.position - from, direction), 0.f, reach);
    auto away =
        distance(from + direction * nearest, obstacle.centre.position) - radius;

    if (away > length(obstacle.size) * 0.5f)
        return reach;

    auto beside = obstacle.distanceTo(from);

    if (beside <= 0.f)
        return reach;

    auto thinned = std::min(radius, beside * 0.8f);
    auto travelled = 0.f;

    for (auto step = 0; step < mostSteps && travelled < reach; ++step)
    {
        auto gap = obstacle.distanceTo(from + direction * travelled) - thinned;

        if (gap < touching)
            return travelled;

        travelled += gap;
    }

    return std::min(travelled, reach);
}
} // namespace

float CameraObstacle::distanceTo(const Vec3& point) const
{
    auto local = centre.pointToLocal(point);
    auto beyond = Vec3 {std::abs(local.x) - size.x * 0.5f,
                        std::abs(local.y) - size.y * 0.5f,
                        std::abs(local.z) - size.z * 0.5f};
    auto outside = Vec3 {
        std::max(beyond.x, 0.f), std::max(beyond.y, 0.f), std::max(beyond.z, 0.f)};

    return length(outside) + std::min(std::max({beyond.x, beyond.y, beyond.z}), 0.f);
}

bool CameraObstacle::isThin() const
{
    constexpr auto thin = 0.12f;

    auto thinSides =
        (size.x < thin ? 1 : 0) + (size.y < thin ? 1 : 0) + (size.z < thin ? 1 : 0);
    return thinSides >= 2;
}

void addObstacle(Vector<CameraObstacle>& obstacles,
                 const FloorPatch& floor,
                 float thickness)
{
    if (floor.corners.empty())
        return;

    auto least = floor.corners[0];
    auto most = floor.corners[0];

    for (const auto& corner: floor.corners)
    {
        least = {std::min(least.x, corner.x), std::min(least.y, corner.y)};
        most = {std::max(most.x, corner.x), std::max(most.y, corner.y)};
    }

    auto middle = (least + most) * 0.5f;
    auto size = most - least;
    auto top = floor.frame.movedTo(floor.frame.pointAlong(middle.x, 0.f, middle.y));

    obstacles.add(slabUnder(top, size.x, size.y, thickness));
}

void addObstacle(Vector<CameraObstacle>& obstacles, const StairPatch& stair)
{
    const auto& flight = stair.stair;
    auto slope = stair.slopeLength();
    auto along = stair.foot.forward * (flight.totalRun() / slope)
                 + stair.foot.up * (flight.totalRise() / slope);

    // Up to the noses of the treads and down to the soffit.
    auto noses = flight.rise * flight.totalRun() / slope;
    auto middle = stair.foot.pointAlong(
        0.f, flight.totalRise() * 0.5f, flight.totalRun() * 0.5f);
    auto top =
        Frame::fromUpAndForward(middle, cross(stair.foot.right(), along), along);

    obstacles.add(slabUnder(top.movedTo(top.pointAlong(0.f, noses, 0.f)),
                            flight.width,
                            slope,
                            noses + flight.thickness));
}

void addObstacle(Vector<CameraObstacle>& obstacles,
                 const CurvedPatch& curve,
                 float thickness)
{
    auto patch = SurfacePatch {curve};
    auto slab = curve.arcLength() / (float) curveSlabs;

    for (auto index = 0; index < curveSlabs; ++index)
    {
        auto top = patch.axesAt({0.f, slab * ((float) index + 0.5f)});
        obstacles.add(slabUnder(top, curve.width, slab, thickness));
    }
}

float clearDistance(const Vector<CameraObstacle>& obstacles,
                    const Vec3& from,
                    const Vec3& direction,
                    float reach,
                    float radius)
{
    auto clear = reach;

    for (const auto& obstacle: obstacles)
        if (!obstacle.isThin())
            clear =
                std::min(clear, clearOf(obstacle, from, direction, clear, radius));

    return clear;
}
} // namespace MissingFigure
