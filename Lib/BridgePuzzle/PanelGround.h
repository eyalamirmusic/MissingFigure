#pragma once

#include <Span/SpanPanel.h>
#include <Traversal/Walker.h>

#include <optional>

namespace MissingFigure
{
// Where a flat lizard is on the panel, in the coordinates SpanPanel takes: u and v on
// the face, and radians to the left of on along the way up the back, over the top and
// down the front.
struct PanelContact
{
    bool operator==(const PanelContact&) const = default;

    SheetFace face = SheetFace::Back;
    Vec2 position;
    float heading = 0.f;
};

// The standing panel as ground for a flat lizard: the left paper margin up the back,
// over the rolled top and down the front, and on each face the cell of the opening
// beside it. In the world, where the panel stands. Only for an unfolded panel: a fold
// carries the lizard by SpanPanel::frameAt, and a finished stair is the place's own.
class PanelGround
{
public:
    // The margins begin this far up the panel, for a place that rounds off the corner
    // below them with coves of its own.
    explicit PanelGround(const SpanPanel& panel, float bottom = 0.f);

    // Adds the patches, joined to one another. False when they do not fit together.
    bool addTo(SurfaceNetwork& network) const;

    // The bottom of the margin on either face, for the place to join to its own.
    EdgeName bottomEdge(SheetFace face) const;

    // Nothing when the pose is not on the panel.
    std::optional<PanelContact> contactOf(const WalkerPose& pose) const;

    // The nearest walkable pose. The roll is a face of its own.
    WalkerPose poseOf(const PanelContact& contact) const;

    // Kept clear at the sheet's outer edge.
    static constexpr float edgeInset = 0.05f;

    // The opening's cell reaches this far up and down from the lizard's place in it:
    // wide at the margin and narrowing, so that walking in slides towards the place.
    // The end is within BridgePuzzle::drawDistance, so no corner is out of reach.
    static constexpr float cellReach = 0.3f;
    static constexpr float cellEndReach = 0.12f;

    // On the front, how far below the top the sheet is thicker than elsewhere.
    static constexpr float thickenedLength = 0.26f;

private:
    // One patch, unrolled: its x is u from the middle, and its y runs evenly in v.
    struct Piece
    {
        Vec2 toSheet(const Vec2& patch) const;
        Vec2 toPatch(const Vec2& onSheet) const;
        Vec2 clamped(const Vec2& onSheet) const;

        std::string id;
        SheetFace face = SheetFace::Back;
        Frame frame;
        float width = 0.f;
        float middleU = 0.f;
        float startV = 0.f;
        float endV = 0.f;

        // Of y, which runs from 0 on a curve and evenly about 0 on a flat patch.
        float length = 0.f;

        // Of the length, what is left at the greatest u.
        float narrowing = 1.f;

        // 0 for a flat patch.
        float radius = 0.f;
        float angle = 0.f;
    };

    void addFlat(const std::string& id,
                 const SpanPanel& panel,
                 SheetFace face,
                 const Vec2& fromToU,
                 const Vec2& fromToV);
    void addCurve(const std::string& id,
                  const Frame& start,
                  SheetFace face,
                  const Vec2& fromToV,
                  float radius,
                  float angle);

    Vector<Piece> pieces;
};
} // namespace MissingFigure
