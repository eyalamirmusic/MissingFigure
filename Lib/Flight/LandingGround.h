#pragma once

#include "Airspace.h"

#include <Traversal/SurfaceNetwork.h>

namespace MissingFigure
{
// The points of a network one can land on: on level floors that are not
// transitional, clear of edges and blockers, with nothing overhead.
class LandingGround
{
public:
    // The network must outlive this.
    LandingGround(const SurfaceNetwork& networkToUse, const Airspace& airspace);

    const Vector<Vec3>& spots() const { return points; }

    // Whether no surface is above this point or beside it at its height.
    bool isOpenSky(const Vec3& world) const;

    static constexpr float clearance = 0.4f;

private:
    // Round all of a patch; without end for one that is curved.
    struct Bounds
    {
        static Bounds of(const SurfacePatch& patch);

        // Whether something in here may be in the way of a point in there.
        bool mayCover(const Bounds& there) const;

        Vec3 low;
        Vec3 high;
    };

    void addSpots(int index, const Airspace& airspace);
    bool isCovered(const Vec3& world, int byPatch) const;

    const SurfaceNetwork* network;

    // Of each patch.
    Vector<Bounds> bounds;
    Vector<Vec3> points;
};
} // namespace MissingFigure
