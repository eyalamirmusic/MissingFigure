#pragma once

#include <Core/MeshShapes.h>

#include <string>

namespace MissingFigure
{
// Every patch unrolls flat without stretching. Patch coordinates are metres on the
// unrolled surface: x along the frame's right, y along its forward.

// A convex obstacle or hole, in patch coordinates.
struct Blocker
{
    static Blocker box(const Vec2& centre, const Vec2& size);

    Vector<Vec2> corners;
};

// A flat convex polygon. Edge i runs from corner i to the next.
struct FloorPatch
{
    // Edges are then named by RectangleEdge.
    static Vector<Vec2> rectangle(float width, float depth);

    std::string id;
    Frame frame;
    Vector<Vec2> corners;
    Vector<Blocker> blockers;
    bool transitional = false;

    // Radians it climbs along the frame's forward, for a hillside: `up` stays the
    // frame's, as on a stair. The corners' y is along the slope.
    float slope = 0.f;
};

// Walked on the line through the inner corners of the steps, from the middle of the
// foot (y 0) to the level of the top step (y the slope's length). `up` stays the
// frame's up.
struct StairPatch
{
    float slopeLength() const;

    // The same steps for those whose up is this stair's backward: its risers are
    // their treads. Applying it twice gives this stair back.
    StairPatch throughRisers(const std::string& newId) const;

    std::string id;
    Frame foot;
    StairFlight stair;
    Vector<Blocker> blockers;
    bool transitional = false;
};

// Swept from the frame along its forward while `up` turns. A positive angle is a
// cove, rising in front of the walker; a negative one is an edge rolled away.
struct CurvedPatch
{
    float arcLength() const;

    std::string id;
    Frame start;
    float width = 2.f;
    float radius = 1.f;
    float angle = halfPi;
    Vector<Blocker> blockers;
    bool transitional = true;
};

// Of stairs, curves and FloorPatch::rectangle.
enum RectangleEdge
{
    // The foot of a stair, the beginning of a curve.
    StartEdge,
    RightEdge,

    // The top of a stair.
    EndEdge,
    LeftEdge
};

// Where an edge leads. A point `along` this edge is at `otherStart - along` on the
// other one.
struct Portal
{
    float start = 0.f;
    float end = 0.f;
    int patch = -1;
    int edge = -1;
    float otherStart = 0.f;

    // Takes world points on this side to the other.
    Frame mapping;
};

struct PatchEdge
{
    Vec2 pointAt(float along) const { return from + tangent * along; }

    // The part leading through at `along`, if any.
    const Portal* portalAt(float along) const;

    Vec2 from;
    Vec2 tangent;

    // The way a walker leaves the patch: into the blocker for a blocker's edge.
    Vec2 outward;
    float length = 0.f;

    // -1 on the patch's own outline.
    int blocker = -1;
    Vector<Portal> portals;
};

// Part of a line, in distances along it.
struct Interval
{
    float length() const { return end - start; }

    float start = 0.f;
    float end = 0.f;
};

// What the three descriptions become in a network.
class SurfacePatch
{
public:
    explicit SurfacePatch(const FloorPatch& floor);
    explicit SurfacePatch(const StairPatch& stair);
    explicit SurfacePatch(const CurvedPatch& curve);

    // The surface point, the local up, and forward the patch's y direction. On a
    // stair forward is level, not along the slope.
    Frame axesAt(const Vec2& position) const;

    // As axesAt, but on top of the tread for a stair.
    Vec3 treadPointAt(const Vec2& position) const;

    // The surface point closest to a world point.
    Vec2 closestTo(const Vec3& world) const;
    Vec2 clampedInside(const Vec2& position) const;

    bool isInside(const Vec2& position, float allowed) const;

    // The part of a line that is more than `skin` inside a blocker.
    Interval
        insideBlocker(int blocker, const Vec2& from, const Vec2& direction) const;

    int blockerCount() const { return firstEdgeOfBlocker.size() - 1; }

    // Index of a blocker's first edge; -1 is the outline.
    int firstEdge(int blocker) const;
    int edgeCount(int blocker) const;

    // Whether an edge is a straight line in the world.
    bool isStraight(const PatchEdge& edge) const;

    // How near counts as touching.
    static constexpr float skin = 1.e-4f;

    std::string id;
    bool transitional = false;

    // The outline first, then each blocker's.
    Vector<PatchEdge> edges;

private:
    void addEdges(const Vector<Vec2>& corners, const Vector<Blocker>& blockers);
    void addLoop(const Vector<Vec2>& corners, int blocker);
    Vector<int> firstEdgeOfBlocker;

    Frame frame;

    // Per metre of y: 1 and 0 on anything but a stair.
    float levelPerSlope = 1.f;
    float risePerSlope = 0.f;
    float stepRun = 0.f;
    float stepRise = 0.f;
    int stepCount = 0;

    // Positive for a cove, 0 for a flat patch.
    float curvature = 0.f;
};
} // namespace MissingFigure
