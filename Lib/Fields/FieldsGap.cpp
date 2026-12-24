#include "FieldsGap.h"

#include "FieldMarks.h"
#include "FieldsInk.h"
#include "FieldsLand.h"

#include <Core/SceneLight.h>

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
namespace
{
constexpr auto rowLength = 19.f;
constexpr auto turned = radians(27.f);
constexpr auto middle = Vec2 {0.f, 0.f};

// From the tail to the beak.
constexpr auto shoulders = 0.4f;

constexpr auto markLift = 0.2f;
constexpr auto underside = -0.05f;
constexpr auto pitDepth = 18.f;
constexpr auto pitObject = std::uint32_t {3700};

const FieldTiling& tiling()
{
    static const auto fields =
        FieldTiling {[](int) { return 1.f; },
                     {.across = {rowLength * FieldLattice::drawnWidth, 0.f},
                      .along = {0.f, rowLength}}};
    return fields;
}

Vec2 shouldersOf(const FieldTile& tile)
{
    return tile.tail + (tile.beak - tile.tail) * shoulders;
}

// The tiling's plane laid on the land, up its up and seen from above.
class Laying
{
public:
    explicit Laying(const Vec2& centreToUse)
        : centre(centreToUse)
    {
    }

    Vec2 place(const Vec2& drawn) const
    {
        auto from = drawn - centre;
        auto east = from.x * std::cos(turned) - from.y * std::sin(turned);
        auto north = from.x * std::sin(turned) + from.y * std::cos(turned);
        return {middle.x + east, middle.y - north};
    }

    Vec3 world(const Vec2& drawn, float height) const
    {
        auto on = place(drawn);
        return {on.x, height, on.y};
    }

    FieldsGap::Opening opening(const FieldTile& tile) const
    {
        auto result = FieldsGap::Opening {.tile = tile};
        auto from = world(shouldersOf(tile), FieldsGap::surface);
        auto beak = world(tile.beak, FieldsGap::surface);
        result.frame =
            Frame::fromUpAndForward(from, {0.f, 1.f, 0.f}, beak - from);

        for (const auto& point: tile.outline)
            result.outline.add(place(point));

        return result;
    }

private:
    Vec2 centre;
};

bool isTouching(const FieldTile& a, const FieldTile& b)
{
    for (const auto& corner: {a.beak, a.tail, a.upperWing, a.lowerWing})
        for (const auto& other: {b.beak, b.tail, b.upperWing, b.lowerWing})
            if (length(corner - other) < 0.01f * rowLength)
                return true;

    return false;
}

// Counter-clockwise from above, of places given as x and z.
Vector<Vec2> hullOf(Vector<Vec2> places)
{
    std::sort(places.begin(),
              places.end(),
              [](const Vec2& a, const Vec2& b)
              { return a.x < b.x || (a.x == b.x && a.y < b.y); });

    auto hull = Vector<Vec2> {};

    auto addSide = [&](auto from, auto to)
    {
        auto start = hull.size();

        for (auto place = from; place != to; ++place)
        {
            while (hull.size() >= start + 2)
            {
                auto along = hull.back() - hull[hull.size() - 2];
                auto next = *place - hull.back();

                if (along.x * next.y - along.y * next.x < 0.f)
                    break;

                hull.resize(hull.size() - 1);
            }

            hull.add(*place);
        }

        hull.resize(hull.size() - 1);
    };

    addSide(places.begin(), places.end());
    addSide(places.rbegin(), places.rend());
    return hull;
}

bool isInside(const Vector<Vec2>& outline, const Vec2& place)
{
    auto inside = false;

    for (auto index = 0; index < outline.size(); ++index)
    {
        const auto& a = outline[index];
        const auto& b = outline[(index + 1) % outline.size()];

        if ((a.y > place.y) != (b.y > place.y)
            && place.x < a.x + (b.x - a.x) * (place.y - a.y) / (b.y - a.y))
            inside = !inside;
    }

    return inside;
}

// Whether the outline has any of the hole's edge in it, or just beyond.
bool isOnEdge(const Vector<Vec2>& outline, const Vector<Vec2>& hole)
{
    constexpr auto beyond = 0.4f;
    constexpr auto steps = 40;

    for (auto edge = 0; edge < hole.size(); ++edge)
    {
        auto along = hole[(edge + 1) % hole.size()] - hole[edge];
        auto outward = normalize(Vec2 {-along.y, along.x});

        for (auto step = 0; step < steps; ++step)
            if (isInside(outline,
                         hole[edge] + along * ((float) step / (float) steps)
                             + outward * beyond))
                return true;
    }

    return false;
}

// A flat ink whichever way a surface faces: undoes the renderer's light from straight
// above.
float toneFacing(float value, float facing)
{
    auto wrapped = facing * 0.5f + 0.5f;
    auto reached =
        wrapped * (1.5f - wrapped * 0.5f) + std::max(-facing, 0.f) * 0.07f;
    auto wanted = value == fieldsPaper ? 1.3f : value;
    return wanted / std::lerp(SceneLight {}.shadowLevel, 1.f, reached);
}

// One side of a tile, in the opening's own frame, lying in its x and z.
class TileSheet
{
public:
    TileSheet(MeshData& meshToUse,
              const FieldTile& tileToUse,
              std::uint32_t objectId,
              bool isFromBelow)
        : mesh(meshToUse)
        , tile(tileToUse)
        , isBelow(isFromBelow)
    {
        vertex.normal = {0.f, isBelow ? -1.f : 1.f, 0.f};
        vertex.markDirection = {0.f, 0.f, -1.f};
        vertex.mediumId = (std::uint32_t) Medium::Paper;
        vertex.objectId = objectId;
    }

    void addFace(float ink, float height)
    {
        setInk(ink);
        auto first = (std::uint32_t) mesh.vertices.size();
        auto corners = triangulateField(tile.outline);

        for (const auto& point: tile.outline)
            add(point, height);

        for (auto corner = 0; corner < corners.size(); corner += 3)
            addTriangle(first + (std::uint32_t) corners[corner],
                        first + (std::uint32_t) corners[corner + 1],
                        first + (std::uint32_t) corners[corner + 2]);
    }

    void addMarks(float ink, float height)
    {
        setInk(ink);

        for (const auto& feather: featherLines(tile, tiling().lattice()))
            addStroke(feather, height);

        constexpr auto corners = 16u;
        auto eye = fieldEye(tile, tiling().lattice());
        auto first = add(eye.centre, height);

        for (auto corner = 0u; corner < corners; ++corner)
        {
            auto angle = twoPi * (float) corner / (float) corners;
            add(eye.centre + Vec2 {std::cos(angle), std::sin(angle)} * eye.radius,
                height);
        }

        for (auto corner = 0u; corner < corners; ++corner)
            addTriangle(
                first, first + 1 + corner, first + 1 + (corner + 1) % corners);
    }

private:
    void setInk(float value)
    {
        vertex.tone = toneFacing(value, vertex.normal.y);
    }

    std::uint32_t add(const Vec2& drawn, float height)
    {
        auto from = drawn - shouldersOf(tile);
        auto ahead = normalize(tile.beak - tile.tail);
        vertex.position = {
            dot(from, {ahead.y, -ahead.x}), height, -dot(from, ahead)};
        vertex.surface = from;
        return mesh.addVertex(vertex);
    }

    void addTriangle(std::uint32_t a, std::uint32_t b, std::uint32_t c)
    {
        if (isBelow)
            mesh.addTriangle(a, c, b);
        else
            mesh.addTriangle(a, b, c);
    }

    void addStroke(const FieldStroke& stroke, float height)
    {
        constexpr auto pieces = 6u;
        auto along = stroke.to - stroke.from;
        auto aside =
            Vec2 {-along.y, along.x} * (0.5f * stroke.width / length(along));
        auto first = (std::uint32_t) mesh.vertices.size();

        for (auto piece = 0u; piece <= pieces; ++piece)
        {
            auto share = (float) piece / (float) pieces;
            auto swell = std::min({share * 5.f, (1.f - share) * 5.f, 1.f});

            for (auto side: {-1.f, 1.f})
                add(stroke.from + along * share + aside * (side * swell), height);
        }

        for (auto piece = 0u; piece < pieces; ++piece)
        {
            auto here = first + 2 * piece;
            addTriangle(here, here + 2, here + 3);
            addTriangle(here, here + 3, here + 1);
        }
    }

    MeshData& mesh;
    const FieldTile& tile;
    bool isBelow;
    MeshVertex vertex;
};

float inkOf(const FieldTile& tile)
{
    return tile.isLight() ? fieldsPaper : fieldsBlack;
}

float markOf(const FieldTile& tile)
{
    return tile.isLight() ? fieldsBlack : fieldsPaper;
}

// Takes a convex piece out of all that lies flat between two heights.
class LandCutter
{
public:
    LandCutter(MeshData& landToCut,
               const Vector<Vec2>& holeToCut,
               float lowestToCut,
               float highestToCut)
        : land(landToCut)
        , hole(holeToCut)
        , lowest(lowestToCut)
        , highest(highestToCut)
    {
        low = high = hole[0];

        for (const auto& corner: hole)
        {
            low = {std::min(low.x, corner.x), std::min(low.y, corner.y)};
            high = {std::max(high.x, corner.x), std::max(high.y, corner.y)};
        }
    }

    void cut()
    {
        auto before = std::move(land.indices);
        land.indices = {};

        for (auto index = 0; index < before.size(); index += 3)
        {
            auto piece = Piece {land.vertices[(int) before[index]],
                                land.vertices[(int) before[index + 1]],
                                land.vertices[(int) before[index + 2]]};

            if (isOver(piece))
                keepOutside(piece);
            else
                land.addTriangle(
                    before[index], before[index + 1], before[index + 2]);
        }
    }

private:
    using Piece = Vector<MeshVertex>;

    bool isOver(const Piece& piece) const
    {
        // Where its plane passes the hole; its corners may be far off.
        const auto& from = piece[0].position;
        auto normal =
            cross(piece[1].position - from, piece[2].position - from);
        auto centre = (low + high) * 0.5f;
        auto drop = normal.x * (centre.x - from.x) + normal.z * (centre.y - from.z);

        if (normal.y == 0.f)
            return false;

        if (auto height = from.y - drop / normal.y;
            height < lowest || height > highest)
            return false;

        auto least = Vec2 {1.e9f, 1.e9f};
        auto most = Vec2 {-1.e9f, -1.e9f};

        for (const auto& corner: piece)
        {
            const auto& place = corner.position;

            least = {std::min(least.x, place.x), std::min(least.y, place.z)};
            most = {std::max(most.x, place.x), std::max(most.y, place.z)};
        }

        return least.x < high.x && most.x > low.x && least.y < high.y
               && most.y > low.y;
    }

    void keepOutside(const Piece& whole)
    {
        auto piece = whole;
        auto kept = Vector<Piece> {};

        for (auto edge = 0; edge < hole.size() && !piece.empty(); ++edge)
        {
            const auto& from = hole[edge];
            auto along = hole[(edge + 1) % hole.size()] - from;

            // Counter-clockwise from above is clockwise in x and z.
            auto outward = normalize(Vec2 {along.y, -along.x}) * -1.f;
            auto limit = dot(outward, from);
            kept.add(partBeyond(piece, outward, limit));
            piece = partBeyond(piece, outward * -1.f, -limit);
        }

        // Only beside the hole.
        if (piece.empty())
            kept = {whole};

        for (const auto& part: kept)
            addPiece(part);
    }

    static Piece partBeyond(const Piece& piece, const Vec2& normal, float limit)
    {
        auto over = [&](const MeshVertex& corner)
        { return dot(normal, {corner.position.x, corner.position.z}) - limit; };

        auto result = Piece {};

        for (auto index = 0; index < piece.size(); ++index)
        {
            const auto& from = piece[index];
            const auto& to = piece[(index + 1) % piece.size()];
            auto here = over(from);
            auto there = over(to);

            if (here >= 0.f)
                result.add(from);

            if ((here < 0.f && there > 0.f) || (here > 0.f && there < 0.f))
            {
                auto share = here / (here - there);
                auto between = from;
                between.position = lerp(from.position, to.position, share);
                between.surface =
                    from.surface + (to.surface - from.surface) * share;
                between.tone = std::lerp(from.tone, to.tone, share);
                result.add(between);
            }
        }

        return result.size() < 3 ? Piece {} : result;
    }

    void addPiece(const Piece& piece)
    {
        if (piece.empty())
            return;

        auto first = land.addVertex(piece[0]);

        for (auto index = 1; index < piece.size(); ++index)
            land.addVertex(piece[index]);

        for (auto index = 1u; index + 1 < (std::uint32_t) piece.size(); ++index)
            land.addTriangle(first, first + index, first + index + 1);
    }

    MeshData& land;
    const Vector<Vec2>& hole;
    float lowest = 0.f;
    float highest = 0.f;
    Vec2 low;
    Vec2 high;
};

Vec2 centreOf(const Vector<Vec2>& hole)
{
    auto centre = Vec2 {};

    for (const auto& corner: hole)
        centre += corner * (1.f / (float) hole.size());

    return centre;
}

// How much wider than the hole the black under it is, so that a camera has room.
constexpr auto wider = 2.2f;

// Out of the land, and out of the sheet under all of it as wide as the black is.
void cutOpen(MeshData& land, const Vector<Vec2>& hole)
{
    constexpr auto landBottom = -1.f;

    auto centre = centreOf(hole);
    auto wide = Vector<Vec2> {};

    for (const auto& corner: hole)
        wide.add(centre + (corner - centre) * (wider + 0.1f));

    LandCutter {land, hole, landBottom, 2.f}.cut();
    LandCutter {land, wide, -pitDepth, landBottom}.cut();
}

// Only seen from inside.
void addPit(MeshData& land, const Vector<Vec2>& hole)
{
    constexpr auto shoulderDepth = -3.f;

    auto centre = centreOf(hole);

    auto inside = Vec3 {centre.x, -pitDepth * 0.5f, centre.y};
    auto vertex = MeshVertex {.markDirection = {1.f, 0.f, 0.f},
                              .tone = 0.f,
                              .mediumId = (std::uint32_t) Medium::Paper,
                              .objectId = pitObject};

    auto addFace = [&](const Vec3& a, Vec3 b, Vec3 c)
    {
        auto normal = cross(b - a, c - a);

        if (dot(normal, inside - a) < 0.f)
        {
            std::swap(b, c);
            normal = normal * -1.f;
        }

        vertex.normal = normalize(normal);
        auto first = (std::uint32_t) land.vertices.size();

        for (const auto& corner: {a, b, c})
        {
            vertex.position = corner;
            vertex.surface = {corner.x, corner.z};
            land.addVertex(vertex);
        }

        land.addTriangle(first, first + 1, first + 2);
    };

    auto at = [&](int corner, float share, float height)
    {
        auto place = centre + (hole[corner % hole.size()] - centre) * share;
        return Vec3 {place.x, height, place.y};
    };

    for (auto corner = 0; corner < hole.size(); ++corner)
    {
        const Vec3 here[] = {at(corner, 1.f, underside),
                             at(corner, wider, shoulderDepth),
                             at(corner, wider, -pitDepth)};
        const Vec3 next[] = {at(corner + 1, 1.f, underside),
                             at(corner + 1, wider, shoulderDepth),
                             at(corner + 1, wider, -pitDepth)};

        for (auto ring = 0; ring < 2; ++ring)
        {
            addFace(here[ring], here[ring + 1], next[ring + 1]);
            addFace(here[ring], next[ring + 1], next[ring]);
        }

        addFace({centre.x, -pitDepth, centre.y}, here[2], next[2]);
    }
}
} // namespace

FieldsGap::FieldsGap()
{
    auto up = tiling().tile({0, 0, FieldColour::Light});
    auto down = tiling().tile({-1, 1, FieldColour::Dark});
    auto laying = Laying {(shouldersOf(up) + shouldersOf(down)) * 0.5f};
    light = laying.opening(up);
    dark = laying.opening(down);

    auto both = light.outline;

    for (const auto& point: dark.outline)
        both.add(point);

    hole = hullOf(both);

    auto isSame = [](const FieldAddress& a, const FieldAddress& b)
    { return a.column == b.column && a.row == b.row && a.colour == b.colour; };

    for (auto row = -2; row <= 3; ++row)
        for (auto column = -3; column <= 3; ++column)
            for (auto colour: {FieldColour::Light, FieldColour::Dark})
            {
                auto tile = tiling().tile({column, row, colour});

                if (isSame(tile.address, up.address)
                    || isSame(tile.address, down.address))
                    continue;

                auto lying = laying.opening(tile);

                if (isTouching(tile, up) || isTouching(tile, down)
                    || isOnEdge(lying.outline, hole))
                    around.add(std::move(lying));
            }
}

const FieldsGap& fieldsGap()
{
    static const auto gap = FieldsGap {};
    return gap;
}

void addFieldsGap(MeshData& land)
{
    const auto& gap = fieldsGap();
    cutOpen(land, gap.hole);
    addPit(land, gap.hole);

    for (const auto& field: gap.around)
    {
        auto mesh = MeshData {};
        auto above = TileSheet {mesh, field.tile, landObject, false};
        above.addFace(inkOf(field.tile), 0.f);
        above.addMarks(markOf(field.tile), markLift);
        TileSheet {mesh, field.tile, pitObject, true}.addFace(
            0.f, underside - FieldsGap::surface);
        land.append(mesh, field.frame);
    }
}

MeshData fieldsGapLid(const FieldsGap::Opening& opening, std::uint32_t objectId)
{
    auto mesh = MeshData {};

    for (auto isBelow: {false, true})
    {
        auto sheet = TileSheet {mesh, opening.tile, objectId, isBelow};
        sheet.addFace(inkOf(opening.tile), 0.f);
        sheet.addMarks(markOf(opening.tile), isBelow ? -markLift : markLift);
    }

    return mesh;
}
} // namespace MissingFigure
