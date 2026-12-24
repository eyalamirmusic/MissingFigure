#pragma once

#include "DeskSolids.h"

#include <Desk/DeskLayout.h>
#include <Lizard/LizardGait.h>

namespace MissingFigure
{
// How closely the ground keeps to the things on the desk. Neither changes a flat
// face.
struct DeskRounding
{
    // The normal turns over an edge as if this ball rolled round it. The ground
    // itself stays on the edge.
    float edge = 0.03f;

    // Inside corners are filled in over about this much of each wall.
    float corner = 0.06f;
};

// What a foot stands on, and what a body, too stiff for a sharp corner, goes by.
constexpr auto footRounding = DeskRounding {};
constexpr auto bodyRounding = DeskRounding {.edge = 0.18f, .corner = 0.45f};

// The things a reptile can climb, as one skin with an outside. All in desk space.
class DeskSurface
{
public:
    DeskSurface();

    const Vector<ConvexSolid>& flatFaced() const { return solids; }

    // `corner` as in DeskRounding.
    DeskReach reach(const Vec3& point, float corner = 0.f) const;

    // The ground nearest to the point.
    LizardGround nearest(const Vec3& point,
                         const DeskRounding& rounding = footRounding) const;

    // Moves the point until it is `height` off the ground.
    Vec3 raisedTo(const Vec3& point, float height, float corner = 0.f) const;

    // The ground round an animal that may walk anywhere: `body` stands on it with
    // the ground's up. Ahead is walked first, then to the side.
    LizardSurface around(const Frame& body,
                         const DeskRounding& rounding = footRounding) const;

    // `body` walked on by this much, positive turns to the left.
    Frame walked(const Frame& body,
                 float distance,
                 float turn,
                 const DeskRounding& rounding = bodyRounding) const;

private:
    LizardGround groundUnder(const Vec3& raised, const DeskRounding& rounding) const;

    Vector<ConvexSolid> solids;
    Vector<TurnedSolid> turned;
};

// Made at the first call.
const DeskSurface& deskSurface();
} // namespace MissingFigure
