#include "MapPrint.h"

#include "MapEmblems.h"
#include "MapInk.h"

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
namespace
{
constexpr auto playerHeight = 0.078f;
constexpr auto blankEdge = 0.035f;

float smooth(float low, float high, float value)
{
    auto t = std::clamp((value - low) / (high - low), 0.f, 1.f);
    return t * t * (3.f - 2.f * t);
}

float distanceTo(const MapLine& line, const Vec2& point)
{
    auto least = 10.f;

    for (auto index = 1; index < line.size(); ++index)
    {
        auto along = line[index] - line[index - 1];
        auto t = std::clamp(dot(point - line[index - 1], along)
                                / std::max(dot(along, along), 1.e-9f),
                            0.f,
                            1.f);
        least = std::min(least, distance(point, line[index - 1] + along * t));
    }

    return least;
}

MapLine sheetOutline()
{
    // Torn, not cut.
    constexpr auto spacing = 0.012f;
    auto half = mapSheetSize * 0.5f;
    auto corners = MapLine {
        {-half.x, -half.y}, {half.x, -half.y}, {half.x, half.y}, {-half.x, half.y}};
    auto result = MapLine {};

    for (auto side = 0; side < 4; ++side)
    {
        const auto& start = corners[side];
        const auto& end = corners[(side + 1) % 4];
        auto inward = acrossMap(normalize(end - start));
        auto steps = (int) (distance(start, end) / spacing);

        for (auto step = 0; step < steps; ++step)
        {
            auto point = lerp(start, end, (float) step / (float) steps);
            auto tear =
                0.0016f
                + 0.0008f * (mapNoise(point, 0.03f) + mapNoise(point, 0.011f));
            result.add(point + inward * tear);
        }
    }

    return result;
}

// How much of the block has been cut around each place, by what has been found.
class Ground
{
public:
    explicit Ground(const Journey& journeyToUse)
        : journey(&journeyToUse)
    {
        for (const auto& district: journey->graph().districts())
            if (!district.river.empty())
                rivers.add(
                    {curveThrough(district.river, 0.02f), district.riverWidth});
    }

    // 0 to 1: full ink inside a found place's ground, none in another's.
    float inkAt(const Vec2& point, std::string_view district) const
    {
        auto found = -1.f;
        auto unfound = -1.f;
        auto elsewhere = -1.f;

        for (const auto& place: journey->graph().places())
        {
            if (place.map.emblem == MapEmblem::Crease)
                continue;

            auto reach = 0.06f + place.map.size * 0.62f;
            auto wobble = 1.f + 0.16f * mapNoise(point + place.map.middle, 0.09f);
            auto pull = 1.f - distance(point, place.map.middle) * wobble / reach;

            if (!journey->isDiscovered(place))
                unfound = std::max(unfound, pull);
            else if (place.district == district)
                found = std::max(found, pull);
            else
                elsewhere = std::max(elsewhere, pull);
        }

        auto half = mapSheetSize * 0.5f;
        auto toEdge =
            std::min(half.x - std::abs(point.x), half.y - std::abs(point.y));

        return smooth(0.f, 0.34f, found) * smooth(0.02f, 0.2f, found - unfound)
               * smooth(0.02f, 0.1f, found - elsewhere)
               * smooth(blankEdge, blankEdge + 0.025f, toEdge);
    }

    // The same, with a bare bank beside the water.
    float landAt(const Vec2& point, std::string_view district) const
    {
        auto ink = inkAt(point, district);

        if (ink <= 0.f)
            return 0.f;

        for (const auto& river: rivers)
        {
            auto toWater = distanceTo(river.middle, point) - river.width * 0.5f;
            ink *= smooth(0.007f, 0.021f, toWater);
        }

        return ink;
    }

    struct River
    {
        MapLine middle;
        float width = 0.f;
    };

    Vector<River> rivers;

private:
    const Journey* journey;
};

// Lighter where the light falls, from the upper left, and never even.
float pressure(const Vec2& point)
{
    return 0.62f + 0.2f * mapNoise(point, 0.13f) + 0.14f * mapNoise(point, 0.05f);
}

void drawCourtGround(MapInk& ink, const Ground& ground, const Vec2& centre)
{
    // Three floors, and each hatched along its own.
    for (auto third = 0; third < 3; ++third)
    {
        auto facing = mapDirection(radians(90.f + 120.f * (float) third));

        auto width = [&, facing](const Vec2& point)
        {
            auto away = normalize(point - centre);
            auto share = smooth(0.49f, 0.56f, dot(away, facing));
            return share > 0.f ? ground.landAt(point, "court") * share
                                     * pressure(point) * 0.0062f
                               : 0.f;
        };

        ink.field(
            {.angle = radians(35.f + 120.f * (float) third),
             .spacing = 0.0082f,
             .bend = [](const Vec2& at) { return 0.001f * mapNoise(at, 0.06f); },
             .width = width},
            mapSheetSize);
    }
}

void drawDeskGround(MapInk& ink, const Ground& ground)
{
    // The grain of the table, running round its knots.
    auto bend = [](const Vec2& at)
    {
        auto knot = at - Vec2 {0.3f, 0.02f};
        auto near = std::exp(-dot(knot, knot) / 0.008f);
        return 0.007f * mapNoise(at * Vec2 {0.35f, 1.f}, 0.11f)
               + near * 0.02f * (knot.y > 0.f ? 1.f : -1.f)
                     * std::min(1.f, std::abs(knot.y) / 0.02f);
    };

    auto width = [&](const Vec2& point)
    { return ground.landAt(point, "desk") * (pressure(point) + 0.12f) * 0.0058f; };

    ink.field({.angle = 0.2f, .spacing = 0.0078f, .bend = bend, .width = width},
              mapSheetSize);
}

void drawCanalGround(MapInk& ink, const Ground& ground)
{
    auto bend = [](const Vec2& at) { return 0.012f * mapNoise(at, 0.16f); };

    auto width = [&](const Vec2& point)
    { return ground.landAt(point, "canal") * pressure(point) * 0.0052f; };

    ink.field({.angle = -0.06f, .spacing = 0.0104f, .bend = bend, .width = width},
              mapSheetSize);
}

void drawWater(MapInk& ink, const Ground& ground)
{
    constexpr auto lines = 9;

    for (const auto& river: ground.rivers)
    {
        auto middle = curveThrough(river.middle, 0.005f);

        for (auto line = 0; line < lines; ++line)
        {
            auto share = 2.f * (float) line / (float) (lines - 1) - 1.f;
            auto isBank = line == 0 || line == lines - 1;
            auto drawn = MapLine {};
            auto widths = Vector<float> {};

            for (auto index = 0; index < middle.size(); ++index)
            {
                auto before = middle[std::max(index - 1, 0)];
                auto after = middle[std::min(index + 1, middle.size() - 1)];
                auto across = acrossMap(normalize(after - before));
                auto ripple =
                    isBank ? 0.f : 0.0016f * mapNoise(middle[index], 0.03f);
                auto point =
                    middle[index] + across * (share * river.width * 0.5f + ripple);
                auto along = (float) index * 0.005f;

                // Longer lights in the middle of the stream.
                auto glint =
                    0.75f
                    + 0.6f * std::sin(along * 46.f + (float) (line * line) * 1.7f)
                          * (1.f - std::abs(share) * 0.6f);
                auto weight = isBank ? 0.0064f : 0.0092f * std::max(glint, 0.f);

                drawn.add(point);
                widths.add(ground.inkAt(point, "canal") * weight);
            }

            ink.stroke(drawn, widths);
        }
    }
}

MapLine lineOf(const Journey& journey, const WorldPath& path)
{
    const auto& graph = journey.graph();
    auto points = MapLine {graph.findPlace(path.from)->map.middle};

    for (const auto& bend: path.bends)
        points.add(bend);

    points.add(graph.findPlace(path.to)->map.middle);
    return curveThrough(points, 0.004f);
}

// Solid, with the profile of a stair along one side.
void drawWalked(MapInk& ink, const MapLine& line)
{
    constexpr auto thickness = 0.0058f;
    constexpr auto tread = 0.0155f;

    ink.clearLine(line, 0.022f);
    ink.stroke(line, thickness);

    auto total = lengthOf(line);

    for (auto at = tread; at + tread < total; at += tread)
    {
        auto piece = partOf(line, at, at + tread * 0.98f);
        auto side = acrossMap(normalize(piece.back() - piece.front()));
        ink.fill({piece.front(), piece.back(), piece.back() + side * 0.0085f});
    }
}

// Two edges that have not met, thinning out where nobody has been.
void drawPossible(MapInk& ink, const MapLine& line, bool isOpenEnded, int seed)
{
    auto total = lengthOf(line);
    ink.clearLine(line, 0.02f);

    for (auto side: {-1.f, 1.f})
    {
        auto at = side > 0.f ? 0.f : 0.013f;

        for (auto piece = 0; at < total; ++piece)
        {
            auto length =
                0.044f + 0.014f * std::sin((float) (piece * 5 + seed) * 2.3f);
            auto part = partOf(line, at, std::min(at + length, total));
            auto fading = isOpenEnded ? 1.f - 0.65f * at / total : 1.f;

            auto edge = MapLine {};

            for (auto index = 0; index < part.size(); ++index)
            {
                auto last = part.size() - 1;
                auto along =
                    part[std::min(index + 1, last)] - part[std::max(index - 1, 0)];
                edge.add(part[index] + acrossMap(normalize(along)) * side * 0.0055f);
            }

            ink.stroke(edge, 0.0032f * fading, {0.006f, 0.016f});
            at += length + 0.007f;
        }
    }
}

void drawPaths(MapInk& ink, const Journey& journey)
{
    const auto& graph = journey.graph();
    auto seed = 0;

    for (auto isWalkedPass: {false, true})
    {
        for (const auto& path: graph.paths())
        {
            ++seed;

            if (path.isDrawnByPlace || !journey.isDiscovered(path)
                || journey.isWalked(path) != isWalkedPass)
                continue;

            auto line = lineOf(journey, path);

            if (isWalkedPass)
            {
                drawWalked(ink, line);
                continue;
            }

            const auto* near = graph.findPlace(path.from);
            const auto* far = graph.findPlace(path.to);

            if (!journey.isDiscovered(*near))
            {
                std::reverse(line.begin(), line.end());
                std::swap(near, far);
            }

            auto isOpenEnded = !journey.isDiscovered(*far);

            // It gives out well before a place nobody has seen.
            if (isOpenEnded)
            {
                auto start = near->map.size * 0.4f;
                auto end = lengthOf(line) - far->map.size * 0.5f;
                line = partOf(line, start, start + (end - start) * 0.9f);
            }

            drawPossible(ink, line, isOpenEnded, seed);
        }
    }
}

void drawCreases(MapInk& ink, const Journey& journey)
{
    for (const auto& place: journey.graph().places())
    {
        if (place.map.emblem != MapEmblem::Crease)
            continue;

        auto line = MapLine {};
        auto isThere = false;

        auto addPart = [&](const WorldPath& path)
        {
            if (!path.isDrawnByPlace || path.otherEnd(place.id).empty())
                return;

            isThere |= journey.isDiscovered(path);

            if (path.from == place.id)
                line.add(place.map.middle);

            for (const auto& bend: path.bends)
                line.add(bend);
        };

        for (const auto& path: journey.graph().paths())
            addPart(path);

        if (isThere)
            drawCrease(ink, line);
    }
}

Vec2 drawPlayer(MapInk& ink, const Journey& journey)
{
    const auto& stand = journey.place().map.stand;
    auto space = MapSpace {stand - Vec2 {0.f, playerHeight * 0.5f}, playerHeight};
    auto outline = space.at(playerOutline(journey.record().stand.form));

    ink.clear(outline, 0.0035f);
    outline.add(outline.front());

    // The break: paper runs into the figure where its line has not closed.
    auto total = lengthOf(outline);
    auto start = total * 0.62f;
    auto twice = outline;

    for (auto index = 1; index < outline.size(); ++index)
        twice.add(outline[index]);

    ink.stroke(partOf(twice, start + 0.011f, start + total), 0.0026f);
    return stand;
}
} // namespace

MapPrint printMap(const Journey& journey)
{
    auto ink = MapInk {};
    auto ground = Ground {journey};

    ink.paper(sheetOutline());
    drawCourtGround(ink, ground, journey.graph().start().map.middle);
    drawDeskGround(ink, ground);
    drawCanalGround(ink, ground);
    drawWater(ink, ground);
    drawPaths(ink, journey);

    for (const auto& place: journey.graph().places())
        if (journey.isDiscovered(place))
            drawEmblem(ink, place, journey);

    drawCreases(ink, journey);

    auto player = drawPlayer(ink, journey);
    return {ink.takeMesh(), player};
}

SceneLight mapLight(const Frame& sheet)
{
    return {.towardLight = sheet.up, .shadowLevel = 1.f, .shadowStrength = 0.f};
}
} // namespace MissingFigure
