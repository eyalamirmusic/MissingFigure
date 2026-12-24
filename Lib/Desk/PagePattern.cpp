#include "PagePattern.h"

#include "DeskLayout.h"
#include "DeskObjects.h"
#include "DeskShapes.h"

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
namespace
{
// The tile and its lattice are drawn with y up, on hexagons of unit edge.
constexpr auto halfWidth = 0.8660254f;
constexpr auto thirdTurn = twoPi / 3.f;

constexpr auto paperLineLift = 0.003f;
constexpr auto fillLift = 0.006f;
constexpr auto constructionLift = 0.010f;
constexpr auto lineLift = 0.013f;
constexpr auto inkTone = 0.13f;

// The hexagons are in pencil: this much of what they cross still shows.
constexpr auto pencilShade = 0.7f;
constexpr auto pencilWidth = 0.018f;

Vec2 turned(const Vec2& point, float angle, const Vec2& about = {})
{
    auto offset = point - about;
    auto c = std::cos(angle);
    auto s = std::sin(angle);
    return about + Vec2 {c * offset.x - s * offset.y, s * offset.x + c * offset.y};
}

Plan buildUnitOutline()
{
    const auto headEdge = Plan {
        {0.f, 1.f},      {-.05f, 1.12f}, {-.11f, 1.25f}, {-.19f, 1.34f},
        {-.28f, 1.34f},  {-.38f, 1.21f}, {-.46f, 1.02f}, {-.44f, .86f},
        {-.42f, .70f},   {-.42f, .50f},  {-.52f, .41f},  {-.57f, .47f},
        {-.67f, .41f},   {-.71f, .48f},  {-.82f, .55f},  {-halfWidth, .5f}};

    const auto hindEdge = Plan {
        {-halfWidth, -.5f}, {-.80f, -.66f},  {-.78f, -.84f},  {-.86f, -.98f},
        {-.80f, -1.12f},    {-.70f, -1.04f}, {-.66f, -1.17f}, {-.56f, -1.06f},
        {-.48f, -1.12f},    {-.46f, -.84f},  {-.36f, -.74f},  {-.20f, -.74f},
        {-.08f, -.80f},     {0.f, -.90f},    {0.f, -1.f}};

    const auto flankEdge = Plan {
        {halfWidth, -.5f}, {.86f, -.32f}, {.80f, -.18f}, {.73f, -.25f},
        {.64f, -.13f},     {.55f, -.25f}, {.48f, -.38f}, {.41f, -.50f},
        {.32f, -.62f},     {.31f, -.42f}, {.33f, -.20f}, {.38f, .02f},
        {.47f, .20f},      {.60f, .34f},  {.75f, .42f},  {halfWidth, .5f}};

    auto outline = Plan {};

    auto addPoint = [&](const Vec2& point)
    {
        if (outline.empty() || length(outline.back() - point) > 1.e-3f)
            outline.add(point);
    };

    // Each edge, then its partner a third of a turn round, walked back.
    auto addForward = [&](const Plan& edge)
    {
        for (const auto& point: edge)
            addPoint(point);
    };

    auto addPartner = [&](const Plan& edge)
    {
        for (auto index = edge.size() - 1; index >= 0; --index)
            addPoint(turned(edge[index], thirdTurn, edge[0]));
    };

    addForward(headEdge);
    addPartner(hindEdge);
    addForward(hindEdge);
    addPartner(flankEdge);
    addForward(flankEdge);
    addPartner(headEdge);

    if (length(outline.back() - outline.front()) < 1.e-3f)
        outline.resize(outline.size() - 1);

    return outline;
}

const Plan& unitOutline()
{
    static const auto outline = buildUnitOutline();
    return outline;
}

struct Placement
{
    Vec2 toDrawing(const Vec2& unitPoint) const
    {
        return turned(unitPoint, rotation) + centre;
    }

    Vec2 centre;
    float rotation = 0.f;
};

// The study's fit of the drawing as printed, a little long toward the viewer.
Vec2 toPage(const Vec2& drawing)
{
    return {-1.842f + 0.968f * drawing.x - 0.002f * drawing.y,
            0.309f + 0.066f * drawing.x - 1.140f * drawing.y};
}

Vec3 onPage(const Vec2& plan)
{
    return {plan.x, DeskLayout::pageHeight, plan.y};
}

Vec2 planOf(const Vec3& point)
{
    return {point.x, point.z};
}

Plan planOf(const Vector<Vec3>& points)
{
    auto result = Plan {};

    for (const auto& point: points)
        result.add(planOf(point));

    return result;
}

struct Pattern
{
    Vector<PageTile> tiles;
    Vector<Placement> placements;
};

Pattern buildPattern()
{
    struct Kind
    {
        TileGray gray;
        float tone;
        float degrees;
        Vec2 centre;
    };

    const auto kinds =
        Vector<Kind> {{TileGray::Middle, 0.66f, 180.f, {0.f, 0.f}},
                      {TileGray::White, 0.82f, 60.f, {halfWidth, -1.5f}},
                      {TileGray::Dark, 0.44f, 300.f, {-halfWidth, -1.5f}}};

    const auto patterned = Plan {{-3.40f, -3.56f},
                                 {0.99f, -0.69f},
                                 {1.16f, 1.35f},
                                 {0.59f, 2.73f},
                                 {-0.76f, 5.07f},
                                 {-5.96f, 1.15f}};

    auto pattern = Pattern {};
    auto edgePoints = Vector<Vec3> {};

    // Neighbours turn the same point by different angles; keep one answer.
    auto sharedPoint = [&](const Vec3& point)
    {
        for (const auto& known: edgePoints)
            if (lengthSquared(known - point) < 1.e-6f)
                return known;

        edgePoints.add(point);
        return point;
    };

    for (auto column = -4; column <= 4; ++column)
        for (auto row = -5; row <= 5; ++row)
            for (const auto& kind: kinds)
            {
                auto place = Placement {};
                place.rotation = radians(kind.degrees);
                place.centre = kind.centre
                               + Vec2 {3.f * halfWidth * (float) column,
                                       1.5f * (float) column + 3.f * (float) row};

                auto centre = toPage(place.centre);

                if (!contains(patterned, centre))
                    continue;

                auto ahead =
                    toPage(place.toDrawing({-0.15f, 1.f})) - toPage(place.centre);

                auto tile = PageTile {};
                tile.index = pattern.tiles.size();
                tile.gray = kind.gray;
                tile.tone = kind.tone;
                tile.centre = onPage(centre);
                tile.rotation = place.rotation;
                tile.frame = Frame::fromUpAndForward(
                    tile.centre, {0.f, 1.f, 0.f}, {ahead.x, 0.f, ahead.y});

                for (const auto& point: unitOutline())
                {
                    auto shared =
                        sharedPoint(onPage(toPage(place.toDrawing(point))));
                    tile.outline.add(shared);
                    tile.isWhole =
                        tile.isWhole && contains(drawnRegion(), planOf(shared));
                }

                pattern.tiles.add(tile);
                pattern.placements.add(place);
            }

    return pattern;
}

const Pattern& pattern()
{
    static const auto built = buildPattern();
    return built;
}

Frame pageFrame(float lift)
{
    return Frame::at({0.f, DeskLayout::pageHeight + lift, 0.f});
}

// The page is seen from above at about 45 degrees, which shortens its depth.
Vec2 pageDirectionOf(float pictureDegrees)
{
    auto angle = radians(pictureDegrees);
    return normalize(Vec2 {std::cos(angle), -std::sin(angle) / 0.712f});
}

Vector<Plan> clipped(const Vector<Plan>& pieces)
{
    auto result = Vector<Plan> {};

    for (const auto& piece: pieces)
    {
        auto kept = clipToConvex(piece, drawnRegion());

        if (kept.size() > 2)
            result.add(kept);
    }

    return result;
}

// The sides of all the tiles' hexagons, each once.
Vector<Plan> buildConstructionLines()
{
    auto lines = Vector<Plan> {};
    auto middles = Plan {};

    for (const auto& place: pattern().placements)
        for (auto edge = 0; edge < 6; ++edge)
        {
            auto cornerAt = [&](int corner)
            {
                auto angle = halfPi + pi / 3.f * (float) corner;
                return toPage(place.centre
                              + Vec2 {std::cos(angle), std::sin(angle)});
            };

            auto line = Plan {cornerAt(edge), cornerAt(edge + 1)};
            auto middle = (line[0] + line[1]) * 0.5f;
            auto isKnown = std::any_of(middles.begin(),
                                       middles.end(),
                                       [&](const Vec2& known)
                                       { return length(known - middle) < 0.1f; });

            if (isKnown)
                continue;

            middles.add(middle);

            for (const auto& piece: ribbon(line, pencilWidth, pencilWidth))
                lines.add(piece);
        }

    return lines;
}

const Vector<Plan>& constructionLines()
{
    static const auto lines = buildConstructionLines();
    return lines;
}

// Lines inside the outline, in the unit tile: the ridge of the back, the eyes and
// the toes of the forefoot whose outline is a plain stump.
Vector<Plan> unitDetails()
{
    auto pieces = Vector<Plan> {};

    auto addLine = [&](const Plan& line, float startWidth, float endWidth)
    {
        for (const auto& piece: ribbon(line, startWidth, endWidth))
            pieces.add(piece);
    };

    const auto ridge = Plan {{-.24f, 1.06f}, {-.27f, .90f}, {-.29f, .70f},
                             {-.27f, .48f},  {-.21f, .24f}, {-.14f, .0f},
                             {-.07f, -.24f}, {.01f, -.47f}, {.11f, -.69f},
                             {.25f, -.87f},  {.44f, -.99f}, {.68f, -1.03f},
                             {.94f, -.98f},  {1.12f, -.93f}};

    for (auto side: {-1.f, 1.f})
    {
        auto line = Plan {};

        for (auto index = 0; index < ridge.size(); ++index)
        {
            auto from = ridge[std::max(index - 1, 0)];
            auto to = ridge[std::min(index + 1, ridge.size() - 1)];
            auto along = normalize(to - from);
            auto amount = (float) index / (float) (ridge.size() - 1);
            auto spread =
                0.052f * std::sin(pi * std::min(amount * 1.6f + 0.12f, 1.f));
            line.add(ridge[index] + Vec2 {-along.y, along.x} * (side * spread));
        }

        addLine(line, 0.022f, 0.010f);
    }

    for (const auto& centre: Plan {{-.355f, 1.15f}, {-.165f, 1.17f}})
    {
        auto eye = Plan {};

        for (auto step = 0; step < 10; ++step)
        {
            auto angle = twoPi * (float) step / 10.f;
            eye.add(centre
                    + Vec2 {std::cos(angle) * 0.036f, std::sin(angle) * 0.05f});
        }

        pieces.add(eye);
    }

    addLine({{-.995f, .33f}, {-.93f, .30f}, {-.86f, .29f}}, 0.022f, 0.012f);
    addLine({{-.97f, .17f}, {-.91f, .19f}, {-.84f, .22f}}, 0.022f, 0.012f);
    addLine({{-.93f, .45f}, {-.89f, .40f}, {-.84f, .37f}}, 0.022f, 0.012f);

    // Folds where the legs join the body.
    addLine({{-.44f, .47f}, {-.38f, .36f}, {-.40f, .22f}}, 0.018f, 0.010f);
    addLine({{.12f, .52f}, {.24f, .40f}, {.33f, .24f}}, 0.018f, 0.010f);
    addLine({{-.40f, -.28f}, {-.30f, -.42f}, {-.32f, -.66f}}, 0.018f, 0.010f);
    addLine({{.33f, -.58f}, {.42f, -.72f}, {.58f, -.82f}}, 0.018f, 0.010f);

    return pieces;
}
} // namespace

int pageTileCount()
{
    return pattern().tiles.size();
}

const PageTile& tileAt(int index)
{
    return pattern().tiles[index];
}

const PageTile& nearestTile(const Vec3& pagePoint)
{
    const auto& tiles = pattern().tiles;
    auto nearest = 0;

    for (const auto& tile: tiles)
    {
        if (contains(planOf(tile.outline), planOf(pagePoint)))
            return tile;

        if (lengthSquared(planOf(tile.centre) - planOf(pagePoint))
            < lengthSquared(planOf(tiles[nearest].centre) - planOf(pagePoint)))
            nearest = tile.index;
    }

    return tiles[nearest];
}

const Plan& drawnRegion()
{
    static const auto region = []
    {
        // Clear of the worn edges, and further from the dip at the gutter.
        auto worn = insetPlan(DeskLayout::patternedHalf(), 0.05f);
        const auto& page = DeskLayout::sketchbook();
        auto across = normalize(page.leftCorner - page.gutterLeft);
        worn[2] = worn[2] + across * 0.17f;
        worn[3] = worn[3] + across * 0.17f;
        return worn;
    }();

    return region;
}

void addPageTile(MeshData& mesh, int index)
{
    static const auto unitTriangles = triangulate(unitOutline());
    static const auto details = unitDetails();

    const auto& tile = tileAt(index);
    const auto& place = pattern().placements[index];
    auto outline = planOf(tile.outline);

    auto style = DrawingStyle {};
    style.surface = {.tone = tile.tone,
                     .medium =
                         tile.gray == TileGray::White ? Medium::Paper : Medium::Skin,
                     .objectId = firstPageTileObjectId + (std::uint32_t) index};
    style.surfaceOrigin = planOf(tile.centre);
    style.marks = tile.gray == TileGray::Middle ? pageDirectionOf(97.f)
                  : tile.gray == TileGray::Dark ? pageDirectionOf(114.f)
                                                : planOf(tile.frame.forward);

    auto fill = Vector<Plan> {};

    for (auto corner = 0; corner < unitTriangles.size(); corner += 3)
        fill.add(Plan {outline[unitTriangles[corner]],
                       outline[unitTriangles[corner + 1]],
                       outline[unitTriangles[corner + 2]]});

    addDrawnPieces(mesh, pageFrame(fillLift), clipped(fill), style);

    // The pencil under this lizard is part of it: a line of another object's id
    // would be outlined in ink.
    auto pencil = Vector<Plan> {};

    for (const auto& line: constructionLines())
        if (length(centroid(line) - planOf(tile.centre)) < 2.5f)
            for (const auto& triangle: fill)
                pencil.add(clipToConvex(line, triangle));

    auto pencilStyle = style;
    pencilStyle.surface.tone = tile.tone * pencilShade;
    addDrawnPieces(mesh, pageFrame(constructionLift), clipped(pencil), pencilStyle);

    auto lines = innerBorder(outline, 0.016f);

    for (const auto& piece: details)
    {
        auto placed = Plan {};

        for (const auto& point: piece)
            placed.add(toPage(place.toDrawing(point)));

        lines.add(placed);
    }

    style.surface.tone = inkTone;
    addDrawnPieces(mesh, pageFrame(lineLift), clipped(lines), style);
}

void addPageConstruction(MeshData& mesh)
{
    auto style = DrawingStyle {};
    style.surface = {.tone = 0.84f * pencilShade,
                     .medium = Medium::Paper,
                     .objectId = (std::uint32_t) DeskObject::Sketchbook};

    addDrawnPieces(
        mesh, pageFrame(paperLineLift), clipped(constructionLines()), style);
}
} // namespace MissingFigure
