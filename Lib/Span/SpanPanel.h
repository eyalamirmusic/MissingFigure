#pragma once

#include "SpanSurface.h"

#include <Core/MeshData.h>

#include <string>

namespace MissingFigure
{
// How a flat lizard sits against the opening. Position error is in metres and heading
// error in radians, to the best the silhouette can do on that face.
struct SpanRegistration
{
    float positionError = 0.f;
    float headingError = 0.f;
    bool handednessMatches = false;

    // 1 is an exact fit. On the front it stops at `closestMirrored`.
    float closeness = 0.f;
    bool fits = false;

    static constexpr float positionTolerance = 0.06f;
    static constexpr float headingTolerance = radians(22.f);
    static constexpr float closestMirrored = 0.55f;
};

// A level or upright rectangle to walk on. The frame is at its middle; width runs
// along its right and depth along its forward.
struct SpanWalkSurface
{
    std::string id;
    Frame frame;
    float width = 0.f;
    float depth = 0.f;
};

// The missing span: a sheet tiled with lizards, one of them a hole, that folds out
// over a canal into a stair. A fold's progress runs from 0, the panel standing on the
// near landing's edge, to 1, the finished stair; every result depends on nothing
// else, so running it backward undoes it exactly.
class SpanPanel
{
public:
    explicit SpanPanel(const SpanPlan& planToUse);

    const SpanPlan& plan() const { return spanPlan; }
    const SpanPattern& pattern() const { return spanPattern; }
    const SpanSurface& surface() const { return spanSurface; }

    // The meshes are in this frame, which never moves.
    const Frame& frame() const { return spanPlan.frame; }

    Frame frameAt(SheetFace face, float u, float v, float fold) const;

    // `position` is u and v on that face; `heading` is radians to the walker's left
    // of the contact frame's forward.
    SpanRegistration
        registration(SheetFace face, const Vec2& position, float heading) const;

    // Where a lizard that fits lies.
    TilePose opening() const;

    // The sheet itself, closed. Once the opening is pressed it holds the black
    // impression for good; before that it is a hole right through.
    MeshData sheetMesh(float fold, bool isImpressed) const;

    // Raised ink, the hinge and the struts, moving with the same fold.
    MeshData detailMesh(float fold, bool isImpressed) const;

    // Only once the stair is finished.
    Vector<SpanWalkSurface> treads() const;

    // Under the last tread: a recess for the place to build.
    SpanWalkSurface undersideLanding() const;

    // The blank paper beside the pattern on each band of each face, and over the top.
    Vector<SpanWalkSurface> margins(float fold) const;

    // Lizards take theirs from the third on.
    static constexpr std::uint32_t firstObjectId = 400;

private:
    enum class Layer
    {
        Above,
        Below,
        Roll
    };

    struct SheetVertex
    {
        Layer layer = Layer::Above;
        Vec2 sheet;
        float relief = 0.f;

        // Off the surface, for ink. On the roll, the turn.
        float lift = 0.f;
        float tone = 1.f;
        std::uint32_t objectId = 0;
        Medium medium = Medium::Paper;
    };

    struct SheetPart
    {
        std::uint32_t add(const SheetVertex& vertex);
        void addTriangle(std::uint32_t a, std::uint32_t b, std::uint32_t c);

        Vector<SheetVertex> vertices;
        Vector<std::uint32_t> indices;
    };

    class Builder;

    void appendPosed(MeshData& mesh,
                     const SheetPart& part,
                     const SpanPose& pose) const;
    Vec3 positionOf(const SheetVertex& vertex, const SpanPose& pose) const;
    void addInk(MeshData& mesh, const SpanPose& pose, bool isImpressed) const;
    void addHinge(MeshData& mesh, float fold) const;
    void addStruts(MeshData& mesh, const SpanPose& pose) const;

    SpanPlan spanPlan;
    SpanPattern spanPattern;
    SpanSurface spanSurface;

    SheetPart sheet;
    SheetPart impression;
    SheetPart openingWalls;

    struct PosedInk
    {
        InkLine line;
        Vector<float> relief;
    };

    Vector<PosedInk> ink;
};
} // namespace MissingFigure
