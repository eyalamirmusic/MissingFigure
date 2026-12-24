#include "PanelGround.h"

#include <Traversal/Turn.h>

#include <algorithm>
#include <cmath>
#include <limits>

namespace MissingFigure
{
namespace
{
constexpr auto backMargin = "panel.back.margin";
constexpr auto backCell = "panel.back.cell";
constexpr auto top = "panel.top";
constexpr auto frontShoulder = "panel.front.shoulder";
constexpr auto frontHollow = "panel.front.hollow";
constexpr auto frontMargin = "panel.front.margin";
constexpr auto frontCell = "panel.front.cell";

constexpr auto marginMiddle = (PanelGround::edgeInset + SpanPattern::margin) * 0.5f;
constexpr auto marginWidth = SpanPattern::margin - PanelGround::edgeInset;
} // namespace

PanelGround::PanelGround(const SpanPanel& panel, float bottom)
{
    const auto& plan = panel.plan();
    auto opening = panel.opening().position;
    auto sheetTop = plan.sheetLength();
    auto thinFrom = sheetTop - thickenedLength;
    auto acrossMargin = Vec2 {edgeInset, SpanPattern::margin};
    auto acrossCell = Vec2 {SpanPattern::margin, opening.x};

    addFlat(backMargin, panel, SheetFace::Back, acrossMargin, {bottom, sheetTop});
    addFlat(backCell,
            panel,
            SheetFace::Back,
            acrossCell,
            {opening.y - cellReach, opening.y + cellReach});

    addCurve(top,
             panel.frameAt(SheetFace::Back, marginMiddle, sheetTop, 0.f),
             SheetFace::Roll,
             {0.f, panel.surface().rollLength()},
             SpanPlan::rollRadius,
             -pi);

    // The front slopes back to the sheet's usual thickness: two even bends, as deep
    // together as the difference.
    auto depth = 2.f * SpanPlan::rollRadius - SpanPlan::thickness;
    auto bend = 2.f * std::atan(depth / thickenedLength);
    auto radius = thickenedLength * 0.5f / std::sin(bend);
    auto half = thickenedLength * 0.5f;

    auto shoulder = panel.frameAt(SheetFace::Front, marginMiddle, sheetTop, 0.f);
    addCurve(frontShoulder,
             shoulder,
             SheetFace::Front,
             {sheetTop, sheetTop - half},
             radius,
             -bend);

    auto hollow = shoulder.movedTo(shoulder.pointAlong(0.f, -depth * 0.5f, half))
                      .turnedAbout(shoulder.right(), -bend);
    addCurve(frontHollow,
             hollow,
             SheetFace::Front,
             {sheetTop - half, thinFrom},
             radius,
             bend);

    addFlat(frontMargin, panel, SheetFace::Front, acrossMargin, {thinFrom, bottom});
    addFlat(frontCell,
            panel,
            SheetFace::Front,
            acrossCell,
            {opening.y + cellReach, opening.y - cellReach});

    for (auto& piece: pieces)
        if (piece.id == backCell || piece.id == frontCell)
            piece.narrowing = cellEndReach / cellReach;
}

void PanelGround::addFlat(const std::string& id,
                          const SpanPanel& panel,
                          SheetFace face,
                          const Vec2& fromToU,
                          const Vec2& fromToV)
{
    auto& piece = pieces.create();
    piece.id = id;
    piece.face = face;
    piece.middleU = (fromToU.x + fromToU.y) * 0.5f;
    piece.width = fromToU.y - fromToU.x;
    piece.startV = fromToV.x;
    piece.endV = fromToV.y;
    piece.length = std::abs(fromToV.y - fromToV.x);
    piece.frame =
        panel.frameAt(face, piece.middleU, (fromToV.x + fromToV.y) * 0.5f, 0.f);
}

void PanelGround::addCurve(const std::string& id,
                           const Frame& start,
                           SheetFace face,
                           const Vec2& fromToV,
                           float radius,
                           float angle)
{
    auto& piece = pieces.create();
    piece.id = id;
    piece.face = face;
    piece.middleU = marginMiddle;
    piece.width = marginWidth;
    piece.startV = fromToV.x;
    piece.endV = fromToV.y;
    piece.length = radius * std::abs(angle);
    piece.frame = start;
    piece.radius = radius;
    piece.angle = angle;
}

bool PanelGround::addTo(SurfaceNetwork& network) const
{
    for (const auto& piece: pieces)
    {
        if (piece.radius > 0.f)
        {
            auto curve = CurvedPatch {};
            curve.id = piece.id;
            curve.start = piece.frame;
            curve.width = piece.width;
            curve.radius = piece.radius;
            curve.angle = piece.angle;
            network.add(curve);
            continue;
        }

        auto floor = FloorPatch {};
        floor.id = piece.id;
        floor.frame = piece.frame;
        floor.corners = FloorPatch::rectangle(piece.width, piece.length);

        for (auto& corner: floor.corners)
            if (corner.x > 0.f)
                corner.y *= piece.narrowing;

        network.add(floor);
    }

    // The way on, end to start.
    auto fits = true;
    auto follow = [&](const char* from, const char* to)
    { fits = network.join({from, EndEdge}, {to, StartEdge}) && fits; };

    follow(backMargin, top);
    follow(top, frontShoulder);
    follow(frontShoulder, frontHollow);
    follow(frontHollow, frontMargin);

    fits = network.join({backMargin, RightEdge}, {backCell, LeftEdge}) && fits;
    return network.join({frontMargin, RightEdge}, {frontCell, LeftEdge}) && fits;
}

EdgeName PanelGround::bottomEdge(SheetFace face) const
{
    if (face == SheetFace::Front)
        return {frontMargin, EndEdge};

    return {backMargin, StartEdge};
}

std::optional<PanelContact> PanelGround::contactOf(const WalkerPose& pose) const
{
    for (const auto& piece: pieces)
        if (piece.id == pose.patch)
            return PanelContact {piece.face,
                                 piece.toSheet(pose.position),
                                 angleOf(turnBetween({0.f, 1.f}, pose.heading))};

    return {};
}

WalkerPose PanelGround::poseOf(const PanelContact& contact) const
{
    const Piece* nearest = nullptr;
    auto nearestDistance = std::numeric_limits<float>::max();

    for (const auto& piece: pieces)
    {
        if (piece.face != contact.face)
            continue;

        auto away = distance(piece.clamped(contact.position), contact.position);

        if (away < nearestDistance)
        {
            nearest = &piece;
            nearestDistance = away;
        }
    }

    return {nearest->id,
            nearest->toPatch(nearest->clamped(contact.position)),
            turnedBy({0.f, 1.f}, turnOf(contact.heading))};
}

Vec2 PanelGround::Piece::toSheet(const Vec2& patch) const
{
    auto along = patch.y / length + (radius > 0.f ? 0.f : 0.5f);
    return {middleU + patch.x, startV + (endV - startV) * along};
}

Vec2 PanelGround::Piece::toPatch(const Vec2& onSheet) const
{
    auto along = (onSheet.y - startV) / (endV - startV);
    return {onSheet.x - middleU, (along - (radius > 0.f ? 0.f : 0.5f)) * length};
}

Vec2 PanelGround::Piece::clamped(const Vec2& onSheet) const
{
    auto u = std::clamp(onSheet.x, middleU - width * 0.5f, middleU + width * 0.5f);
    auto across = (u - middleU) / width + 0.5f;
    auto reach = length * 0.5f * (1.f + (narrowing - 1.f) * across);

    // A curve is a little longer than the stretch of v it covers.
    if (radius > 0.f)
        reach = std::abs(endV - startV) * 0.5f;

    auto middleV = (startV + endV) * 0.5f;
    return {u, std::clamp(onSheet.y, middleV - reach, middleV + reach)};
}
} // namespace MissingFigure
