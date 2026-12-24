#pragma once

#include <Traversal/SurfaceNetwork.h>

namespace MissingFigure
{
// The ground round someone on a network, for Figure::advance: how far the real
// treads lie above `body`, the frame they are walked in at `point`.
class Footing
{
public:
    Footing(const SurfaceNetwork& networkToUse,
            const SurfacePoint& point,
            const Frame& body);

    float operator()(float localForward, float localRight) const;

private:
    const SurfaceNetwork* network;
    SurfacePoint standing;
    Frame placement;

    // The body's right and forward, in patch coordinates.
    Vec2 right;
    Vec2 forward;
};

// A world direction in the patch coordinates at a point.
Vec2 patchDirection(const Frame& axes, const Vec3& world);

// How fast people walk on each patch, from what it is shaped like.
class WalkingPaces
{
public:
    explicit WalkingPaces(const SurfaceNetwork& network);

    // Metres a second, for the player.
    float on(int patch) const { return paces[patch]; }

    // As a share of the pace on a floor.
    float shareOn(int patch) const { return paces[patch] / onFloor; }

    static constexpr float onFloor = 1.3f;
    static constexpr float onStair = 0.8f;

    // Slow enough that the turning of up is comfortable to watch.
    static constexpr float onCurve = 0.95f;

private:
    Vector<float> paces;
};
} // namespace MissingFigure
