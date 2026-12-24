#pragma once

#include "LizardEmergence.h"

#include <cstdint>

namespace MissingFigure
{
struct LizardLook
{
    // Of the flat tile: 0.82, 0.66 and 0.44 are the page's three.
    float pageTone = 0.66f;

    // What the solid animal's scales vary about.
    float skinTone = 0.62f;

    std::uint32_t objectId = 0;

    // The small fork in the scales of the left forefoot that marks the player.
    bool hasForkMark = false;
};

// The parts of the animal that never change: which vertex is which point of the
// tile, which point of the solid body, and how they are joined. Everything is made of
// rows of vertices from one side of the outline to the other, once for the back and
// once for the belly, meeting at the outline.
struct LizardModel
{
    struct Vertex
    {
        int flatPoint = 0;
        int blendRow = 0;

        // 1 on the back and along the outline, -1 on the belly.
        float side = 1.f;
        float inkHeight = 0.f;

        float flatTone = 1.f;
        float solidTone = 1.f;

        // Neighbours toward the snout or shoulder, and toward the tail or toes.
        int before = 0;
        int after = 0;

        // A leg follows this vertex of the trunk by this much on its way out.
        int root = 0;
        float rootPull = 0.f;
    };

    // Lengths from the row's place on the spine.
    struct TrunkPoint
    {
        int vertex = 0;
        int row = 0;
        float right = 0.f;
        float ahead = 0.f;
        float up = 0.f;
    };

    struct LimbPoint
    {
        int vertex = 0;
        int row = 0;
        float front = 0.f;
        float up = 0.f;

        // How far it still follows the edge of the opening in the trunk.
        float rootWeight = 0.f;
        int rootVertex = 0;
    };

    // Fixed to the foot, whose origin is on its sole: x to the inside, y along the
    // toes, z up.
    struct FootPoint
    {
        int vertex = 0;
        Vec3 place;
    };

    struct TrunkRow
    {
        float ahead = 0.f;
        float along = 0.f;
        float axisHeight = 0.f;
        float bellyDepth = 0.f;
    };

    struct LimbRow
    {
        // 0 at the trunk, 1 at the roots of the toes.
        float along = 0.f;
    };

    // The vertices at a row's two ends: left and right, or a leg's front and back.
    struct RowEnds
    {
        int first = 0;
        int last = 0;
    };

    struct Limb
    {
        int firstBlendRow = 0;
        int rootTrunkRow = 0;
        Vector<LimbRow> rows;
        Vector<LimbPoint> points;
        Vector<FootPoint> footPoints;

        // The upper edge of the opening in the trunk, and the whole of it.
        Vector<int> rootRing;
        Vector<int> openingVertices;
    };

    // Of a vertex in the drawing, whose marks run straight whatever the outline does.
    struct FlatMarks
    {
        Vec2 surface;

        // On the tile: down the body, or out along the leg.
        Vec2 direction;
    };

    Vector<Vec2> flatPoints;
    Vector<Vertex> vertices;
    Vector<FlatMarks> flatMarks;
    Vector<Vec2> surfaces;
    Vector<std::uint32_t> indices;

    // Vertices round the outline, counter-clockwise from above, tile and toe alike.
    Vector<int> contour;

    Vector<TrunkRow> trunkRows;
    Vector<TrunkPoint> trunkPoints;
    Array<Limb, lizardLimbCount> limbs;

    // The trunk's rows from the snout to the tail, then each leg's from the trunk to
    // the roots of the toes, which move with the last.
    Vector<RowEnds> blendRows;
};

LizardModel buildLizardModel(const LizardLook& look);
} // namespace MissingFigure
