#pragma once

#include "LizardGait.h"
#include "LizardModel.h"

#include <Core/MeshData.h>

namespace MissingFigure
{
struct LizardPose
{
    LizardEmergence emergence = LizardEmergence::uniform(1.f);

    // 0 to 1: the head held level, or raised as when resting on the polyhedron.
    float headLift = 0.f;

    // Radians, positive to the left.
    float headTurn = 0.f;

    // 0 standing, 1 lying on the belly.
    float crouch = 0.f;

    // Where the flat drawing lies, when the body has already moved off its tile.
    // Null draws it round the body itself.
    const LizardSurface* page = nullptr;

    // Radians by which the drawing's tail, hooked to the right on its tile, has
    // swung back behind the body, the size its tip is drawn at, and how far, 0 to 1,
    // the notches of the tile have gone from its sides.
    float tailSwing = 0.f;
    float tailSize = 1.f;
    float tailEvened = 0.f;
};

// One animal's mesh, deformed in place. Its flat state is the page's tile exactly,
// in hexagon edges; standing, the same outline runs along the lips, flanks, legs
// and toes.
class LizardMesh
{
public:
    explicit LizardMesh(const LizardLook& look = {});

    // Allocates nothing. The mesh is in the space `surface` answers in.
    const MeshData& update(const LizardSurface& surface,
                           const LizardGait& gait,
                           const LizardPose& pose);

    const MeshData& data() const { return mesh; }

    // The vertices on the outline, counter-clockwise from above, in every state.
    Span<const int> contour() const;

    // Between the nostrils, looking ahead.
    Frame snout() const { return snoutFrame; }

private:
    struct SpineRow
    {
        LizardGround ground;
        Vec3 centre;
        Vec3 right;
        Vec3 ahead;
        Vec3 up;
        float depth = 0.f;
    };

    // An angle about the ground's normal.
    struct Turn
    {
        Turn() = default;
        explicit Turn(float angle);

        Vec3 apply(const Vec3& value, const Vec3& normal) const;

        float cosine = 1.f;
        float sine = 0.f;
    };

    // How one row is on its way from the page to the solid.
    struct BlendRow
    {
        LizardGround ground;
        float contour = 1.f;
        float volume = 1.f;

        // The rows turn about their middles from the way they lie on the page to the
        // way they stand, keeping across whatever line the middles make meanwhile.
        // Straight paths would fold a foot or the tail through itself.
        Vec3 pageMiddle {};
        Vec3 groundMiddle {};
        Turn pageTurn {};
        Turn groundTurn {};
    };

    // Where the swing of the tail takes a row of the drawing.
    struct SwungRow
    {
        Vec2 apply(const Vec2& point) const;

        // From the outline on the left to that on the right.
        Vec2 from;
        Vec2 across;

        Vec2 evenedFrom;
        Vec2 evenedAcross;
        float evened = 0.f;

        // The turn's are times the size.
        Vec2 to;
        float cosine = 1.f;
        float sine = 0.f;
    };

    static constexpr auto knotCount = 26;

    void placeSpine(const LizardSurface& surface,
                    const LizardGait& gait,
                    const LizardPose& pose);
    void placeTrunk();
    void placeLimb(LizardLimb limb, const LizardGait& gait, const LizardPose& pose);
    // The rows as the tile has them, and as they are without its notches.
    void layTailRows();
    void swingTail(const LizardPose& pose);
    void placeFlat(const LizardSurface& surface);
    void turnRows(int firstRow, int rowCount);

    // Where the outline stage has a vertex, moving as `row` does.
    Vec3 drawnBy(const BlendRow& row, int vertex) const;

    // How far the trunk carries the top of each leg from where the leg's own rows
    // would be, so that the two stay joined smoothly.
    void pullLimbRoots();
    void blendVertices();
    void updateNormals();

    LizardModel model;
    MeshData mesh;

    Array<LizardGround, knotCount> knots;
    Vector<SpineRow> spine;
    Vector<BlendRow> blends;
    Vector<Vec3> solid;
    Vector<LizardGround> flat;
    Vector<SwungRow> swungRows;
    Vector<Vec3> normals;

    // On the page, for the direction of its marks.
    Vec3 pageRight;
    Vec3 pageAhead;

    // For the vertices round the openings in the trunk.
    Vector<Vec3> rootPulls;
    Frame snoutFrame;
};
} // namespace MissingFigure
