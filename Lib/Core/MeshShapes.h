#pragma once

#include "MeshData.h"

namespace MissingFigure
{
// Each appends to `mesh`. All but the polygon and the quad are closed solids whose
// edges match exactly, so they cull and outline cleanly.

// Surface coordinates run along `u` and `v` from `origin`; `u` is the mark
// direction and cross(u, v) the outward normal.
struct SurfacePlane
{
    Vec3 origin;
    Vec3 u;
    Vec3 v;
    Vec2 offset;
};

// Convex, counter-clockwise seen from outside. Repeated corners are dropped.
// Returns the first new vertex.
int addPolygon(MeshData& mesh,
               const Vector<Vec3>& corners,
               const SurfacePlane& plane,
               const SurfaceStyle& style);

// Centred on the frame and facing its up; width along right, depth along forward.
void addQuad(MeshData& mesh,
             const Frame& centre,
             float width,
             float depth,
             const SurfaceStyle& style);

// `size` is along right, up and forward.
void addBox(MeshData& mesh,
            const Frame& centre,
            const Vec3& size,
            const SurfaceStyle& style);

enum class StairUnderside
{
    // A smooth slope `thickness` below the inner corners of the steps.
    Soffit,

    // Filled down to the level of the stair's foot.
    Solid
};

struct StairFlight
{
    Vec3 topOfStep(int step) const;
    float totalRun() const { return run * (float) stepCount; }
    float totalRise() const { return rise * (float) stepCount; }

    // Of one step.
    float run = 0.3f;
    float rise = 0.18f;

    float width = 1.2f;
    int stepCount = 8;
    float thickness = 0.16f;
    StairUnderside underside = StairUnderside::Soffit;
};

// The frame is at the middle of the foot of the first riser; the flight climbs
// along forward.
void addStairFlight(MeshData& mesh,
                    const Frame& foot,
                    const StairFlight& stair,
                    const SurfaceStyle& style);

struct ArchedWall
{
    float width = 3.f;
    float height = 3.5f;
    float depth = 0.6f;
    float openingWidth = 1.4f;

    // Where the jambs end and the half circle begins.
    float springHeight = 1.8f;
    int archSegments = 24;
};

// A wall pierced by a round arch. The frame is at the middle of its base, and
// looks through the opening.
void addArchedWall(MeshData& mesh,
                   const Frame& base,
                   const ArchedWall& wall,
                   const SurfaceStyle& style);

// Stands on the frame, along its up.
void addCylinder(MeshData& mesh,
                 const Frame& base,
                 float radius,
                 float height,
                 int sides,
                 const SurfaceStyle& style);

// Follows the points with flat ends. Needs two or more distinct points.
void addTube(MeshData& mesh,
             const Vector<Vec3>& points,
             float radius,
             int sides,
             const SurfaceStyle& style);
} // namespace MissingFigure
