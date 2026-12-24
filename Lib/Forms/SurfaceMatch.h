#pragma once

#include <Core/Maths.h>

namespace MissingFigure
{
// A closed skin cut into two halves by a loop of its own edges.
struct SkinToMatch
{
    Vector<Vec3> points;
    Vector<Array<int, 3>> triangles;

    // Points round the skin, the first half to the left of them seen from outside.
    Vector<int> loop;

    // Of each point of the loop, rising from 0 and staying below 1. Points of two
    // skins at the same place on their loops are matched to each other.
    Vector<double> loopPlaces;
};

// Up to three points of one skin's triangle, and their shares.
struct SkinPlace
{
    template <typename Values>
    Vec3 in(const Values& values) const
    {
        return values[points[0]] * shares[0] + values[points[1]] * shares[1]
               + values[points[2]] * shares[2];
    }

    Array<int, 3> points {0, 0, 0};
    Array<float, 3> shares {0.f, 0.f, 0.f};
};

struct MatchedPoint
{
    SkinPlace first;
    SkinPlace second;
};

struct MatchedTriangle
{
    Array<int, 3> points;

    // The triangles of the two skins it lies in.
    int first = 0;
    int second = 0;
};

// One closed skin that has every edge of both, and so can lie exactly on either.
struct SurfaceMatch
{
    Vector<MatchedPoint> points;
    Vector<MatchedTriangle> triangles;
};

// Each half is spread evenly over a disc, the loop round its rim, where the two
// lie over one another without a fold; the match is their common refinement. Meant
// for construction: it takes a good part of a second at most.
SurfaceMatch matchSurfaces(const SkinToMatch& first, const SkinToMatch& second);
} // namespace MissingFigure
