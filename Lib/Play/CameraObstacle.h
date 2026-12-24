#pragma once

#include <Traversal/SurfacePatch.h>

namespace MissingFigure
{
// A box the camera stays out of. `size` is along right, up and forward, as in addBox.
struct CameraObstacle
{
    // Metres from the surface; negative inside.
    float distanceTo(const Vec3& point) const;

    // A baluster, a rail or a post: seen past, and never made way for.
    bool isThin() const;

    Frame centre;
    Vec3 size;
};

// The solid under a walked surface. A floor's is the rectangle round its corners, a
// curve's a few flat slabs.
void addObstacle(Vector<CameraObstacle>& obstacles,
                 const FloorPatch& floor,
                 float thickness = 0.2f);
void addObstacle(Vector<CameraObstacle>& obstacles, const StairPatch& stair);
void addObstacle(Vector<CameraObstacle>& obstacles,
                 const CurvedPatch& curve,
                 float thickness = 0.2f);

// How far a sphere gets from `from` along the unit `direction`, up to `reach`. It is
// thinner past an obstacle it starts beside, so walking along a wall leaves the
// camera be; one it starts inside does not count, nor does a thin one.
float clearDistance(const Vector<CameraObstacle>& obstacles,
                    const Vec3& from,
                    const Vec3& direction,
                    float reach,
                    float radius);
} // namespace MissingFigure
