#include "Footing.h"

#include <Figures/Gait.h>

namespace MissingFigure
{
Footing::Footing(const SurfaceNetwork& networkToUse,
                 const SurfacePoint& point,
                 const Frame& body)
    : network(&networkToUse)
    , standing(point)
    , placement(body)
{
    auto axes = network->axesAt(point);
    right = patchDirection(axes, body.right());
    forward = patchDirection(axes, body.forward);
}

float Footing::operator()(float localForward, float localRight) const
{
    // The unrolled surface is longer than the way it covers on stairs and curves, so
    // the first guess is put right by how far it missed.
    constexpr auto guesses = 4;
    constexpr auto closeEnough = 0.003f;

    // Past the edge of the ground, but a shoe set there still rests on it.
    constexpr auto overhang = 0.12f;

    auto asked = Vec2 {localRight, localForward};
    auto offset = asked;
    auto height = GroundHeight::noGround;
    auto missedBy = overhang;

    for (auto guess = 0; guess < guesses; ++guess)
    {
        auto way = right * offset.x + forward * offset.y;
        auto travel = network->walk(standing, way, length(way));
        auto tread = network->treadPointAt(travel.end);

        if (travel.mapped != Frame {})
            tread = travel.mapped.pointToLocal(tread);

        auto local = placement.pointToLocal(tread);
        auto missed = asked - Vec2 {local.x, -local.z};
        auto miss = length(missed);

        if (miss < missedBy)
        {
            missedBy = miss;
            height = local.y;
        }

        if (miss < closeEnough || travel.touchedWall)
            break;

        offset += missed;
    }

    return height;
}

Vec2 patchDirection(const Frame& axes, const Vec3& world)
{
    return {dot(world, axes.right()), dot(world, axes.forward)};
}

WalkingPaces::WalkingPaces(const SurfaceNetwork& network)
{
    for (const auto& patch: network.patches())
    {
        auto first = patch.edges[0].from;
        auto opposite = patch.edges[2 % patch.edges.size()].from;
        auto isCurved =
            dot(patch.axesAt(first).up, patch.axesAt(opposite).up) < 0.999f;

        auto isStepped = false;

        for (auto share: {0.31f, 0.47f, 0.63f})
        {
            auto point = lerp(first, opposite, share);
            isStepped |=
                distance(patch.treadPointAt(point), patch.axesAt(point).position)
                > 1.e-3f;
        }

        paces.add(isCurved ? onCurve : isStepped ? onStair : onFloor);
    }
}
} // namespace MissingFigure
