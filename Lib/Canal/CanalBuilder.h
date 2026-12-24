#pragma once

#include "CanalPlan.h"

#include <Core/MeshShapes.h>

#include <functional>

namespace MissingFigure
{
struct CanalFinish
{
    float tone = 0.86f;
    Medium medium = Medium::Stone;

    // One with all other open land: no outline is drawn between them.
    bool isLand = false;
};

struct StoneBond
{
    float courseHeight = 0.3f;
    float stoneLength = 0.7f;
    float tone = 0.86f;

    // How far stones differ in tone, either way.
    float variation = 0.05f;
};

// In the wall's own x and y. A round one springs a half width below its top.
struct WallOpening
{
    float halfWidthAt(float y) const;

    float centre = 0.f;
    float halfWidth = 0.5f;
    float foot = 0.f;
    float top = 2.f;
    bool isRound = false;
};

struct StarOutline
{
    Vec2 middle;

    // Counter-clockwise, all in sight of the middle.
    Vector<Vec2> corners;
};

// Adds closed solids to a mesh, measured in the current frame: x right, y up and d
// forward. Each solid gets an objectId of its own, so its outline is drawn.
class CanalBuilder
{
public:
    using Range = CanalPlan::Range;

    explicit CanalBuilder(MeshData& meshToFill)
        : mesh(meshToFill)
    {
    }

    // Measures from `newFrame` for as long as `build` runs.
    void inFrame(const Frame& newFrame, const std::function<void()>& build);

    void addBlock(const Range& x,
                  const Range& y,
                  const Range& d,
                  const CanalFinish& finish);

    // A convex outline in x and y, counter-clockwise seen along d.
    void addPrism(const Vector<Vec2>& outline,
                  const Range& d,
                  const CanalFinish& finish);

    // A wall of single stones in level courses, as thick as `d`.
    void addStones(const Range& x,
                   const Range& y,
                   const Range& d,
                   const StoneBond& bond,
                   const Vector<WallOpening>& openings = {});

    // Slabs laid level with their tops at `top`; the courses run along x.
    void addPaving(const Range& x,
                   const Range& d,
                   float top,
                   const StoneBond& bond,
                   float thickness = 0.12f);

    // Cut stones round a round opening from its foot up, a little proud of a wall
    // filling `d`.
    void addArchRing(const WallOpening& opening,
                     const Range& d,
                     float breadth,
                     const CanalFinish& finish,
                     int stoneCount = 15);

    // The foot of the first riser is at `foot`.
    void addStair(const Frame& foot,
                  const StairFlight& flight,
                  const CanalFinish& finish);

    void addTube(const Vector<Vec3>& points,
                 float radius,
                 const CanalFinish& finish,
                 int sides = 8);

    // Posts on each point with a rail over their tops.
    void addRail(const Vector<Vec3>& feet, float height = 0.92f);

    void
        addRing(const Vec3& centre, const Vec3& axis, float radius, float thickness);

    void addBall(const Vec3& centre, const Vec3& radii, const CanalFinish& finish);

    struct LeafMass
    {
        Vec3 centre;
        Vec3 radii;
        float seed = 0.f;
    };

    // Uneven clumps that read as one crown, their strokes sweeping upward.
    void addLeaves(const Vector<LeafMass>& masses, const CanalFinish& finish);

    // Closed rings of the same number of points, one after another. The ends are
    // closed point against point: first with last, second with last but one.
    void addLoft(const Vector<Vector<Vec3>>& rings, const CanalFinish& finish);

    // Flat at depth `back`, its rim `rim` in front of that and its middle `bulge`.
    void addRelief(const StarOutline& outline,
                   float back,
                   float rim,
                   float bulge,
                   const CanalFinish& finish);

    struct Sheet
    {
        Vector<float> xs;
        Vector<float> ds;
        float bottom = 0.f;
        std::function<float(float, float)> heightAt;
        std::function<float(float, float)> toneAt;

        // Along x and d.
        std::function<Vec2(float, float)> marksAt;
        Medium medium = Medium::Stone;
    };

    // A slab with a level underside and a top of any shape.
    void addSheet(const Sheet& sheet);

    Vec3 point(float x, float y, float d) const { return frame.pointAlong(x, y, d); }

private:
    SurfaceStyle styleFor(const CanalFinish& finish);

    MeshData& mesh;
    Frame frame;
    std::uint32_t solidCount = 0;
};

Vector<float> canalSteps(float from, float to, float step);
} // namespace MissingFigure
