#pragma once

#include "PlanShapes.h"

#include <Core/MeshData.h>

#include <functional>

namespace MissingFigure
{
// The makers of the still life. Everything but the drawings is a closed solid.

enum class MarksRun
{
    AroundLoops,
    AlongLoops
};

// A skin over loops of equally many points, with flat ends.
struct Loft
{
    Vector<Vector<Vec3>> loops;

    // The band from loop `band` to the next, between points `side` and the next.
    std::function<SurfaceStyle(int band, int side)> styleOf;

    // Joins the last loop to the first instead of closing the ends.
    bool isRing = false;

    SurfaceStyle firstEnd;
    SurfaceStyle lastEnd;
    MarksRun marks = MarksRun::AroundLoops;
    float creaseAngle = radians(35.f);

    // Which way marks run on the ends; along the first side when left at zero.
    Vec3 endMarks;

    // Bands lying in one plane, whose marks all run along `flatMarks`.
    Vector<int> flatBands;
    Vec3 flatMarks;
};

void addLoft(MeshData& mesh, const Loft& loft);

struct ProfilePoint
{
    float radius = 0.f;
    float height = 0.f;

    // Of the surface from here to the next point.
    float tone = 0.8f;

    // How much higher the profile stands on the side facing the viewer.
    float frontRise = 0.f;
};

using Profile = Vector<ProfilePoint>;

// Cuts every corner, which rounds the profile. The ends stay.
Profile roundedProfile(const Profile& profile, int passes = 2);

// Turned about the frame's up. The profile runs from the underside, up the outside
// and, for a hollow thing, back down the inside; both ends are closed flat.
void addTurned(MeshData& mesh,
               const Frame& base,
               const Profile& profile,
               int sides,
               const SurfaceStyle& style,
               float creaseAngle = radians(35.f));

// A flat plate with worn edges, from `bottom` to `top` along the frame's up.
void addSlab(MeshData& mesh,
             const Frame& frame,
             const Plan& plan,
             float bottom,
             float top,
             float bevel,
             const SurfaceStyle& style);

// The place in space of (s, t), each 0 to 1 across the sheet, on its underside
// (level 0) or its top (level 1).
using SheetShape = std::function<Vec3(float s, float t, float level)>;

struct SheetDetail
{
    int stepsAcrossS = 1;
    int stepsAcrossT = 1;
    SurfaceStyle face;
    SurfaceStyle edge;
};

// A leaf, or a block of them, bent to any shape. Marks run along s.
void addSheet(MeshData& mesh, const SheetShape& shape, const SheetDetail& detail);

// Splits triangles until no edge is longer, so that tone can vary across a flat
// face. Closed solids stay closed.
void splitLongEdges(MeshData& mesh, float longest);

// Smooth noise over a plan, -1 to 1, in cells of unit size.
float planNoise(const Vec2& place);

// Flat drawings, facing the frame's up and lying in its ground plane.

struct DrawingStyle
{
    SurfaceStyle surface;

    // On the plan.
    Vec2 marks {1.f, 0.f};
    Vec2 surfaceOrigin;
};

void addDrawnPolygon(MeshData& mesh,
                     const Frame& frame,
                     const Plan& convexPlan,
                     const DrawingStyle& style);

// The convex pieces of a line's ribbon, tapering from one width to the other.
Vector<Plan> ribbon(const Plan& line, float startWidth, float endWidth);

// The pieces of a band just inside a closed outline.
Vector<Plan> innerBorder(const Plan& outline, float width);

void addDrawnPieces(MeshData& mesh,
                    const Frame& frame,
                    const Vector<Plan>& pieces,
                    const DrawingStyle& style);
} // namespace MissingFigure
