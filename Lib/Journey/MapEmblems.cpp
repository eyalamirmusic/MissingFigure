#include "MapEmblems.h"

#include <Lizard/TileOutline.h>

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
namespace
{
// Metres on the sheet.
constexpr auto fine = 0.0018f;
constexpr auto middling = 0.0028f;
constexpr auto bold = 0.0045f;
constexpr auto halo = 0.007f;
constexpr auto thirdOfTurn = twoPi / 3.f;

MapLine arc(const Vec2& centre, float radius, float from, float to, int steps)
{
    auto result = MapLine {};

    for (auto step = 0; step <= steps; ++step)
        result.add(centre
                   + mapDirection(from + (to - from) * (float) step / (float) steps)
                         * radius);

    return result;
}

// Standing on y 0.
MapLine archShape(float halfWidth, float spring)
{
    auto result = MapLine {{halfWidth, 0.f}};

    for (const auto& point: arc({0.f, spring}, halfWidth, 0.f, pi, 18))
        result.add(point);

    result.add({-halfWidth, 0.f});
    return result;
}

MapLine closedCurve(const MapLine& points, float spacing)
{
    auto wrapped = MapLine {points.back()};

    for (const auto& point: points)
        wrapped.add(point);

    wrapped.add(points[0]);
    wrapped.add(points[1]);

    auto whole = curveThrough(wrapped, spacing);
    auto start = (int) std::ceil(distance(points.back(), points[0]) / spacing);
    auto end = (int) std::ceil(distance(points[0], points[1]) / spacing);
    auto result = MapLine {};

    for (auto index = std::max(1, start); index < whole.size() - std::max(1, end);
         ++index)
        result.add(whole[index]);

    return result;
}

struct DrawnFlight
{
    // In its own upright, climbing to the right.
    Vec2 foot;
    Vec2 step;
    Vec2 away;
    int stepCount = 6;
    float thickness = 0.05f;
};

void clearFlight(MapInk& ink, const MapSpace& space, const DrawnFlight& flight)
{
    auto top = flight.foot + flight.step * (float) flight.stepCount;
    auto under = acrossMap(normalize(flight.step)) * -flight.thickness;
    ink.clear(space.at({flight.foot + under,
                        top + under,
                        top,
                        top + flight.away,
                        flight.foot + flight.away + Vec2 {0.f, flight.step.y},
                        flight.foot + flight.away}),
              halo);
}

void drawFlight(MapInk& ink, const MapSpace& space, const DrawnFlight& flight)
{
    auto profile = MapLine {};

    for (auto step = 0; step < flight.stepCount; ++step)
    {
        auto foot = flight.foot + flight.step * (float) step;
        auto edge = foot + Vec2 {0.f, flight.step.y};
        auto back = foot + flight.step;

        profile.add(foot);
        profile.add(edge);

        ink.fill(space.at({foot, edge, edge + flight.away, foot + flight.away}));
        ink.outline(space.at({edge, back, back + flight.away, edge + flight.away}),
                    fine);
    }

    auto top = flight.foot + flight.step * (float) flight.stepCount;
    profile.add(top);

    auto under = acrossMap(normalize(flight.step)) * -flight.thickness;
    auto side = profile;
    side.add(top + under);
    side.add(flight.foot + under);

    auto climb = std::atan2(flight.step.y, flight.step.x);
    ink.clear(space.at(side));
    ink.hatch(space.at(side), space.turn + climb, 0.0042f, 0.002f);
    ink.stroke(space.at(profile), middling);
    ink.stroke(space.at({flight.foot, flight.foot + under, top + under, top}), bold);
}

void drawStairTriangle(MapInk& ink, const MapSpace& space)
{
    constexpr auto stepCount = 8;
    constexpr auto inward = 0.238f;
    const auto step = Vec2 {0.079f, 0.062f};
    const auto climb = normalize(step);

    auto flight = DrawnFlight {.foot = acrossMap(climb) * inward
                                       - step * ((float) stepCount * 0.5f),
                               .step = step,
                               .away = {-0.075f, 0.125f},
                               .stepCount = stepCount,
                               .thickness = 0.055f};

    auto turnedBy = [&](int third)
    {
        auto result = space;
        result.turn += thirdOfTurn * (float) third;
        return result;
    };

    for (auto third = 0; third < 3; ++third)
        clearFlight(ink, turnedBy(third), flight);

    auto well = MapLine {};

    for (auto third = 0; third < 3; ++third)
        well.add(turnedBy(third).at(flight.foot + step * 0.4f
                                    - acrossMap(climb) * flight.thickness));

    ink.clear(well);
    ink.hatch(well, 0.5f, 0.0055f, 0.0034f);

    for (auto third = 0; third < 3; ++third)
        drawFlight(ink, turnedBy(third), flight);
}

void drawTree(MapInk& ink, const MapSpace& space, const Vec2& foot, float height)
{
    auto crown = MapLine {};
    auto centre = foot + Vec2 {0.f, height * 0.66f};

    for (auto step = 0; step < 48; ++step)
    {
        auto angle = twoPi * (float) step / 48.f;
        auto radius = height * (0.29f + 0.035f * std::sin(angle * 8.f));
        centre.x = foot.x;
        crown.add(centre + mapDirection(angle) * radius * Vec2 {0.86f, 1.1f});
    }

    ink.stroke(space.at({foot, centre}), bold);
    ink.clear(space.at(crown), 0.0025f);
    ink.fill(space.at(crown));

    // Lit leaves on the side the light comes from.
    for (auto row = 0; row < 4; ++row)
    {
        auto radius = height * (0.07f + 0.052f * (float) row);
        auto leaf = arc(centre, radius, 1.75f, 2.95f, 6);
        ink.clearLine(space.at(leaf), 0.0021f);
    }
}

void drawGarden(MapInk& ink, const MapSpace& space)
{
    auto lower = [](MapLine line)
    {
        for (auto& point: line)
            point.y -= 0.48f;

        return line;
    };

    auto outer = lower(archShape(0.42f, 0.52f));
    auto inner = lower(archShape(0.32f, 0.52f));

    ink.clear(space.at(outer), halo);
    ink.fill(space.at(outer));
    ink.clear(space.at(inner));

    // The hill and a path running up it to the light.
    auto hill = MapLine {{-0.32f, -0.48f}, {0.32f, -0.48f}, {0.32f, -0.2f}};

    for (const auto& point:
         curveThrough({{0.32f, -0.2f}, {0.1f, -0.13f}, {-0.32f, -0.24f}}, 0.05f))
        hill.add(point);

    ink.hatch(space.at(hill), 0.16f, 0.0052f, 0.002f);
    ink.clear(space.at({{-0.12f, -0.48f},
                        {0.1f, -0.48f},
                        {0.03f, -0.3f},
                        {0.05f, -0.15f},
                        {0.f, -0.15f},
                        {-0.04f, -0.3f}}));

    drawTree(ink, space, {-0.18f, -0.3f}, 0.46f);
    drawTree(ink, space, {0.19f, -0.26f}, 0.56f);

    // The joints between the stones of the arch.
    for (auto joint = 0; joint <= 8; ++joint)
    {
        auto direction = mapDirection(pi * (float) joint / 8.f);
        auto centre = Vec2 {0.f, 0.04f};
        ink.clearLine(
            space.at({centre + direction * 0.325f, centre + direction * 0.42f}),
            0.0018f);
    }

    for (auto side: {-1.f, 1.f})
        for (auto height: {-0.13f, -0.3f})
            ink.clearLine(
                space.at({{side * 0.325f, height}, {side * 0.42f, height}}),
                0.0018f);
}

void drawLowDoor(MapInk& ink, const MapSpace& space)
{
    auto wall = MapLine {{-0.5f, -0.42f},
                         {0.5f, -0.42f},
                         {0.5f, 0.38f},
                         {0.28f, 0.46f},
                         {-0.5f, 0.42f}};
    ink.clear(space.at(wall), halo);

    // Courses of stone.
    for (auto course = 0; course < 5; ++course)
    {
        auto height = -0.26f + 0.16f * (float) course;
        ink.stroke(space.at({{-0.5f, height}, {0.5f, height + 0.01f}}),
                   fine,
                   {0.01f, 0.01f});

        for (auto stone = 0; stone < 4; ++stone)
        {
            auto x =
                -0.42f + 0.25f * (float) stone + (course % 2 == 0 ? 0.f : 0.13f);
            ink.stroke(space.at({{x, height}, {x, height - 0.16f}}), fine);
        }
    }

    auto place = [](MapLine line)
    {
        for (auto& point: line)
            point.y -= 0.42f;

        return line;
    };

    ink.clear(space.at(place(archShape(0.33f, 0.28f))));
    ink.outline(space.at(place(archShape(0.33f, 0.28f))), fine);
    ink.fill(space.at(place(archShape(0.25f, 0.28f))));

    // Steps going down into the dark, each lit less than the last.
    for (auto step = 0; step < 4; ++step)
    {
        auto height = -0.39f + 0.085f * (float) step;
        auto half = 0.23f - 0.035f * (float) step;
        ink.clearLine(space.at({{-half, height}, {half, height}}),
                      0.0056f - 0.0013f * (float) step);
    }
}

void drawOpenBook(MapInk& ink, const MapSpace& space)
{
    // Leaves rising from the spine and falling to their edges.
    auto leafTop = [](float side, float lift)
    {
        return curveThrough({{0.f, -0.05f + lift},
                             {side * 0.13f, 0.08f + lift},
                             {side * 0.32f, 0.06f + lift},
                             {side * 0.5f, -0.02f + lift}},
                            0.04f);
    };

    const auto toViewer = Vec2 {0.f, -0.3f};

    for (auto side: {-1.f, 1.f})
    {
        auto back = leafTop(side, 0.16f);
        auto page = back;

        for (auto index = back.size() - 1; index >= 0; --index)
            page.add(back[index] * Vec2 {1.1f, 1.f} + toViewer);

        auto cover = MapLine {};

        for (const auto& point: page)
            cover.add(point * Vec2 {1.07f, 1.f} + Vec2 {0.f, -0.055f});

        ink.clear(space.at(cover), halo);
        ink.fill(space.at(cover));
        ink.clear(space.at(page));
        ink.outline(space.at(page), middling);

        // Curved lines of tone toward the spine.
        for (auto line = 1; line <= 5; ++line)
        {
            auto across = toViewer * ((float) line / 6.f);
            auto shade = MapLine {};

            for (const auto& point: back)
                shade.add(point * Vec2 {1.f + 0.1f * (float) line / 6.f, 1.f}
                          + across);

            auto drawn = space.at(shade);
            auto reach = lengthOf(drawn) * (side < 0.f ? 0.88f : 0.42f);
            ink.stroke(partOf(drawn, 0.004f, reach), 0.0024f, {0.f, reach * 0.8f});
        }
    }
}

struct TilePlace
{
    Vec2 centre;
    float turn = 0.f;
    int kind = 0;
};

// The page's own tiling, in hexagon edges.
Vector<TilePlace> pageTiles()
{
    constexpr auto halfWidth = 0.8660254f;
    auto result = Vector<TilePlace> {};

    for (auto column = -2; column <= 2; ++column)
    {
        for (auto row = -3; row <= 3; ++row)
        {
            auto cell = Vec2 {3.f * halfWidth * (float) column,
                              1.5f * (float) column + 3.f * (float) row};
            result.add({cell, pi, 0});
            result.add({cell + Vec2 {halfWidth, -1.5f}, pi / 3.f, 1});
            result.add({cell + Vec2 {-halfWidth, -1.5f}, -pi / 3.f, 2});
        }
    }

    return result;
}

MapLine lizardTile()
{
    auto result = MapLine {};

    for (const auto& corner: tileOutline())
        result.add(corner);

    return result;
}

void drawTiledPage(MapInk& ink, const MapSpace& space)
{
    const auto page =
        MapLine {{-0.5f, -0.2f}, {0.24f, -0.4f}, {0.5f, 0.22f}, {-0.2f, 0.42f}};

    ink.clear(space.at(page), halo);

    // The other leaves lying under it.
    for (auto leaf = 3; leaf > 0; --leaf)
    {
        auto offset = Vec2 {0.008f, -0.018f} * (float) leaf;
        ink.stroke(space.at({page[0] + offset, page[1] + offset, page[2] + offset}),
                   middling);
    }

    ink.outline(space.at(page), bold);

    const auto tile = lizardTile();
    constexpr auto tileSize = 0.082f;

    auto shorter = MapLine {};
    auto centre = (page[0] + page[1] + page[2] + page[3]) * 0.25f;

    for (const auto& corner: page)
        shorter.add(lerp(centre, corner, 0.96f));

    auto isOnPage = [&](const MapLine& shape)
    {
        for (const auto& point: shape)
            if (!isInsideMap(shorter, point))
                return false;

        return true;
    };

    for (const auto& place: pageTiles())
    {
        auto slant = MapSpace {{0.f, 0.f}, tileSize, -0.26f};
        auto on = MapSpace {
            slant.at(place.centre) + centre, tileSize, slant.turn + place.turn};
        auto shape = on.at(tile);

        if (!isOnPage(shape))
            continue;

        auto drawn = space.at(shape);

        if (place.kind == 0)
            ink.fill(drawn);
        else if (place.kind == 1)
            ink.hatch(drawn, space.turn + on.turn + 0.5f, 0.0036f, 0.0018f);

        ink.outline(drawn, fine);
    }

    // One of them on its way out over the edge.
    auto out = MapSpace {{0.43f, -0.2f}, tileSize * 1.25f, -2.2f};
    auto walker = space.at(out.at(tile));
    ink.clear(walker, 0.004f);
    ink.outline(walker, middling);
    ink.stroke(space.at(out.at(curveThrough(
                   {{-0.1f, 0.95f}, {0.02f, 0.3f}, {-0.1f, -0.35f}}, 0.2f))),
               middling,
               {0.006f, 0.01f});
}

void drawMargin(MapInk& ink, const MapSpace& space)
{
    // A leaf hanging over the edge, its foot rolled up toward us.
    auto left = curveThrough(
        {{-0.42f, 0.42f}, {-0.36f, 0.12f}, {-0.4f, -0.16f}, {-0.34f, -0.3f}}, 0.05f);
    auto sheet = left;

    for (auto index = left.size() - 1; index >= 0; --index)
        sheet.add(left[index] + Vec2 {0.68f, 0.06f});

    ink.clear(space.at(sheet), halo);
    ink.outline(space.at(sheet), middling);

    auto roll = MapLine {{-0.4f, -0.28f},
                         {0.36f, -0.21f},
                         {0.4f, -0.3f},
                         {0.35f, -0.37f},
                         {-0.39f, -0.45f},
                         {-0.45f, -0.37f}};
    ink.clear(space.at(roll), halo * 0.5f);
    ink.fill(space.at(roll));
    ink.clearLine(space.at({{-0.38f, -0.345f}, {0.33f, -0.275f}}), 0.0022f);
    ink.stroke(space.at(arc({0.375f, -0.29f}, 0.075f, -1.6f, 3.6f, 16)), middling);

    // A band of blank paper beside a drawn edge, and small bodies following it.
    auto edge = MapLine {};

    for (const auto& point: left)
        edge.add(point + Vec2 {0.24f, 0.02f});

    ink.stroke(space.at(edge), middling);

    auto body = MapLine {};

    for (auto index = 0; index < left.size(); ++index)
        body.add(edge[index]);

    for (auto index = left.size() - 1; index >= 0; --index)
        body.add(left[index] + Vec2 {0.66f, 0.06f});

    ink.hatch(space.at(body), 0.1f, 0.0046f, 0.0019f);

    for (auto animal = 0; animal < 3; ++animal)
    {
        auto along = 0.2f + 0.27f * (float) animal;
        auto at = partOf(left, 0.f, lengthOf(left) * along).back();
        auto shape = MapSpace {at + Vec2 {0.12f, 0.f}, 0.072f, pi}.at(lizardTile());
        ink.fill(space.at(shape));
    }
}

void drawBridge(MapInk& ink, const MapSpace& space)
{
    // Humped, seen from the bank; the water shows through its arch.
    auto deck = curveThrough({{-0.5f, -0.06f},
                              {-0.25f, 0.1f},
                              {0.f, 0.17f},
                              {0.25f, 0.1f},
                              {0.5f, -0.06f}},
                             0.04f);
    auto wall = deck;
    wall.add({0.5f, -0.24f});
    wall.add({0.27f, -0.24f});

    for (const auto& point: arc({0.f, -0.24f}, 0.27f, 0.f, pi, 16))
        wall.add(point);

    wall.add({-0.5f, -0.24f});

    ink.clear(space.at(wall), 0.005f);
    ink.hatch(space.at(wall), 0.f, 0.005f, 0.0022f);

    auto ring = arc({0.f, -0.24f}, 0.3f, 0.f, pi, 20);
    ink.clearLine(space.at(ring), 0.011f);

    for (auto stone = 0; stone <= 12; ++stone)
    {
        auto direction = mapDirection(pi * (float) stone / 12.f);
        auto centre = Vec2 {0.f, -0.24f};
        ink.stroke(
            space.at({centre + direction * 0.27f, centre + direction * 0.335f}),
            fine);
    }

    ink.stroke(space.at(arc({0.f, -0.24f}, 0.27f, 0.f, pi, 20)), middling);
    ink.stroke(space.at(deck), bold);

    // The parapet, standing off the deck in small posts.
    auto rail = MapLine {};

    for (const auto& point: deck)
        rail.add(point + Vec2 {0.f, 0.085f});

    ink.clearLine(space.at(rail), 0.008f);
    ink.stroke(space.at(rail), middling);

    for (auto index = 0; index < deck.size(); index += 3)
        ink.stroke(space.at({deck[index], rail[index]}), fine);
}

void drawMill(MapInk& ink, const MapSpace& space)
{
    auto front = MapLine {{-0.12f, -0.4f},
                          {0.24f, -0.4f},
                          {0.24f, 0.12f},
                          {0.06f, 0.38f},
                          {-0.12f, 0.12f}};
    auto side =
        MapLine {{0.24f, -0.4f}, {0.5f, -0.32f}, {0.5f, 0.14f}, {0.24f, 0.12f}};
    auto roof =
        MapLine {{0.28f, 0.08f}, {0.06f, 0.42f}, {0.35f, 0.44f}, {0.55f, 0.11f}};

    ink.clear(space.at(front), halo);
    ink.clear(space.at(side), halo);
    ink.clear(space.at(roof), halo);

    ink.hatch(space.at(side), 1.35f, 0.0038f, 0.0024f);
    ink.outline(space.at(side), fine);
    ink.fill(space.at(roof));

    for (auto course = 1; course < 5; ++course)
    {
        auto share = (float) course / 5.f;
        ink.clearLine(
            space.at({lerp(roof[0], roof[1], share), lerp(roof[3], roof[2], share)}),
            0.0014f);
    }

    ink.outline(space.at(front), middling);
    ink.stroke(space.at({{-0.17f, 0.05f}, {0.06f, 0.42f}}), bold);

    // A loft window, clear of the wheel.
    auto window = archShape(0.036f, 0.06f);

    for (auto& point: window)
        point += Vec2 {0.075f, 0.15f};

    ink.fill(space.at(window));

    // The wheel stands in front of the gable, its floats in the race.
    const auto hub = Vec2 {-0.2f, -0.14f};
    constexpr auto rim = 0.27f;
    auto ring = [&](float radius) { return arc(hub, radius, 0.f, twoPi, 48); };

    ink.clear(space.at(ring(rim + 0.045f)), 0.003f);

    constexpr auto spokes = 12;

    for (auto spoke = 0; spoke < spokes; ++spoke)
    {
        auto direction = mapDirection(twoPi * ((float) spoke + 0.3f) / spokes);
        ink.stroke(space.at({hub, hub + direction * rim}), fine);

        auto across = acrossMap(direction) * 0.022f;
        auto at = hub + direction * (rim - 0.015f);
        auto end = hub + direction * (rim + 0.05f);
        ink.fill(space.at({at - across, end - across, end + across, at + across}));
    }

    ink.stroke(space.at(ring(rim)), middling);
    ink.stroke(space.at(ring(rim * 0.8f)), middling);
    ink.fill(space.at(ring(0.045f)));
}

void drawBrokenStair(MapInk& ink, const MapSpace& space)
{
    auto flight = DrawnFlight {.foot = {-0.4f, -0.26f},
                               .step = {0.125f, 0.095f},
                               .away = {-0.13f, 0.19f},
                               .stepCount = 6,
                               .thickness = 0.09f};
    clearFlight(ink, space, flight);

    // The pier it hangs from, ending in the air under the lowest treads.
    auto pier =
        MapLine {{0.13f, 0.03f}, {0.36f, 0.22f}, {0.36f, -0.42f}, {0.2f, -0.4f}};
    ink.clear(space.at(pier), halo * 0.5f);
    ink.fill(space.at(pier));
    drawFlight(ink, space, flight);
}

const SpanPattern& mapPattern()
{
    static const auto pattern = []
    {
        // The canal's own proportions.
        auto plan =
            SpanPlan::between({{-1.15f, 0.f, 0.f}, {1.15f, 0.f, 0.f}},
                              {{-1.15f, 1.36f, -3.2f}, {1.15f, 1.36f, -3.2f}});
        return SpanPattern {plan.value_or(SpanPlan {})};
    }();

    return pattern;
}

void drawPanel(MapInk& ink, const MapSpace& space, bool isImpressed)
{
    const auto& pattern = mapPattern();
    auto missing = pattern.missingTile();
    auto width = pattern.leftEdge() + pattern.rightEdge();
    auto scale = 1.f / width;

    // Two rows of the sheet: the one with the opening, and the one over it.
    auto toEmblem = [&](MapLine line)
    {
        auto low = pattern.outline({missing.row, 0});
        auto base = low.front().y;

        for (const auto& point: low)
            base = std::min(base, point.y);

        for (auto& point: line)
            point = {(point.x - width * 0.5f) * scale,
                     (point.y - base) * scale - 0.18f};

        return line;
    };

    auto sheet =
        MapLine {{-0.5f, -0.21f}, {0.5f, -0.21f}, {0.5f, 0.27f}, {-0.5f, 0.27f}};
    ink.clear(space.at(sheet), halo);

    // Its thickness, and the lip it stands on.
    ink.stroke(space.at({{-0.53f, -0.24f}, {0.53f, -0.24f}}), 0.0075f);
    ink.outline(space.at(sheet), middling);
    ink.stroke(space.at({{-0.44f, -0.2f}, {-0.44f, 0.26f}}), fine);

    for (auto row = 0; row < 2; ++row)
    {
        for (auto column = 0; column < pattern.columnCount(); ++column)
        {
            auto tile = SpanTile {missing.row + row, column};
            auto shape = space.at(toEmblem(pattern.outline(tile)));

            if (tile == missing && !isImpressed)
                ink.outline(shape, fine);
            else
                ink.fill(shape);
        }
    }

    // The white birds between the rows, by their edges and feathers.
    for (const auto& line: pattern.inkLines())
    {
        if (line.kind != InkKind::BirdEdge && line.kind != InkKind::BirdMark)
            continue;

        auto drawn = toEmblem(line.points);
        auto isOnSheet = true;

        for (const auto& point: drawn)
            isOnSheet = isOnSheet && point.y > -0.19f && point.y < 0.25f;

        if (isOnSheet)
            ink.stroke(space.at(drawn), 0.0011f);
    }
}

// Two fields, one a print of the other, and over each a bird of the other's ink.
void drawDayAndNight(MapInk& ink, const MapSpace& space, bool hasStream)
{
    constexpr auto side = 0.5f;
    constexpr auto low = -0.32f;
    constexpr auto high = 0.32f;
    constexpr auto horizon = 0.02f;

    const auto sheet =
        MapLine {{-side, low}, {side, low}, {side, high}, {-side, high}};
    ink.clear(space.at(sheet), halo);
    ink.fill(space.at({{0.f, low}, {side, low}, {side, high}, {0.f, high}}));
    ink.outline(space.at(sheet), middling);

    // Furrows, coming together far off.
    for (auto furrow = 1; furrow <= 5; ++furrow)
    {
        auto foot = 0.02f + 0.15f * (float) furrow;
        auto top = Vec2 {0.02f + 0.06f * (float) furrow, horizon};
        auto bottom = Vec2 {foot, low};

        if (foot > side)
            bottom = lerp(top, bottom, (side - top.x) / (foot - top.x));

        ink.clearLine(space.at({top, bottom}), fine);
        ink.stroke(space.at({{-top.x, top.y}, {-bottom.x, bottom.y}}), fine);
    }

    ink.clearLine(space.at({{0.f, horizon}, {side, horizon}}), fine);
    ink.stroke(space.at({{-side, horizon}, {0.f, horizon}}), fine);

    // Over the furrows of the day, from between the inks to the river: two banks.
    if (hasStream)
    {
        constexpr auto banks = 0.0105f;
        constexpr auto water = 0.0065f;

        auto stream = curveThrough(space.at({{-0.01f, -0.07f},
                                             {-0.14f, -0.08f},
                                             {-0.21f, -0.16f},
                                             {-0.34f, -0.2f},
                                             {-side, -0.17f}}),
                                   0.002f);
        ink.stroke(stream, banks);
        ink.clearLine(stream, water);
    }

    // Seen from the side, flying away from the middle.
    const auto bird = MapLine {{0.2f, 0.02f},
                               {0.13f, 0.05f},
                               {0.05f, 0.04f},
                               {0.f, 0.13f},
                               {-0.08f, 0.17f},
                               {-0.05f, 0.04f},
                               {-0.17f, 0.03f},
                               {-0.14f, -0.01f},
                               {0.04f, -0.03f},
                               {0.13f, -0.01f}};
    auto mirrored = MapLine {};

    for (auto index = bird.size() - 1; index >= 0; --index)
        mirrored.add({-bird[index].x, bird[index].y});

    ink.fill(space.at(MapSpace {{-0.25f, 0.14f}, 1.f, 0.f}.at(mirrored)));
    ink.clear(space.at(MapSpace {{0.25f, 0.14f}, 1.f, 0.f}.at(bird)));
}

void drawBirdArch(MapInk& ink, const MapSpace& space)
{
    auto place = [](MapLine line)
    {
        for (auto& point: line)
            point.y -= 0.42f;

        return line;
    };

    auto outer = space.at(place(archShape(0.47f, 0.4f)));
    ink.clear(outer, halo);
    ink.outline(outer, middling);

    // Vaulting stones, cut from the outer ring in.
    for (auto stone = 0; stone <= 14; ++stone)
    {
        auto direction = mapDirection(pi * (float) stone / 14.f);
        auto centre = Vec2 {0.f, -0.02f};
        ink.stroke(
            space.at({centre + direction * 0.47f, centre + direction * 0.38f}),
            fine);
    }

    ink.fill(space.at(place(archShape(0.38f, 0.4f))));

    const auto half = MapLine {{0.f, 0.22f},
                               {0.02f, 0.17f},
                               {0.032f, 0.11f},
                               {0.09f, 0.16f},
                               {0.18f, 0.19f},
                               {0.28f, 0.13f},
                               {0.35f, 0.f},
                               {0.27f, 0.06f},
                               {0.19f, 0.07f},
                               {0.11f, 0.03f},
                               {0.055f, -0.02f},
                               {0.036f, -0.1f},
                               {0.062f, -0.22f},
                               {0.f, -0.19f}};
    auto bird = half;

    for (auto index = half.size() - 2; index > 0; --index)
        bird.add({-half[index].x, half[index].y});

    auto flying = MapSpace {{0.f, 0.02f}, 0.98f, 0.18f};
    ink.clear(space.at(flying.at(bird)));

    for (auto side: {-1.f, 1.f})
        for (auto feather: {0.13f, 0.19f, 0.25f})
            ink.stroke(space.at(flying.at({{side * (feather + 0.02f), 0.13f},
                                           {side * feather, 0.05f}})),
                       fine,
                       {0.f, 0.008f});
}
} // namespace

void drawEmblem(MapInk& ink, const WorldPlace& place, const Journey& journey)
{
    auto space = MapSpace {place.map.middle, place.map.size, 0.f};

    switch (place.map.emblem)
    {
        case MapEmblem::None:
        case MapEmblem::Crease:
            return;
        case MapEmblem::StairTriangle:
            return drawStairTriangle(ink, space);
        case MapEmblem::Garden:
            return drawGarden(ink, space);
        case MapEmblem::LowDoor:
            return drawLowDoor(ink, space);
        case MapEmblem::OpenBook:
            return drawOpenBook(ink, space);
        case MapEmblem::TiledPage:
            return drawTiledPage(ink, space);
        case MapEmblem::CurlingMargin:
            return drawMargin(ink, space);
        case MapEmblem::Bridge:
            return drawBridge(ink, space);
        case MapEmblem::Mill:
            return drawMill(ink, space);
        case MapEmblem::BrokenStair:
            return drawBrokenStair(ink, space);
        case MapEmblem::LizardPanel:
            return drawPanel(ink, space, journey.hasChange(spanBuiltChange));
        case MapEmblem::BirdArch:
            return drawBirdArch(ink, space);
        case MapEmblem::DayAndNight:
            return drawDayAndNight(ink, space, journey.hasChange(streamRisenChange));
    }
}

void drawCrease(MapInk& ink, const MapLine& points)
{
    constexpr auto thinEnd = 0.004f;
    constexpr auto thickEnd = 0.026f;

    auto line = curveThrough(points, 0.004f);
    auto widths = Vector<float> {};

    for (auto index = 0; index < line.size(); ++index)
    {
        auto along = (float) index / (float) (line.size() - 1);
        widths.add(thinEnd + (thickEnd - thinEnd) * std::pow(along, 0.8f));
    }

    // Within the panel it is only a line; the water keeps clear of the rest.
    auto start = lengthOf(line) * 0.17f;
    ink.clearLine(partOf(line, start, lengthOf(line)), thickEnd + 0.006f);
    ink.stroke(line, widths);

    // Treads, cut out of the black.
    auto total = lengthOf(line);
    constexpr auto treadCount = 11;

    for (auto tread = 2; tread < treadCount; ++tread)
    {
        auto at = (float) tread / (float) treadCount;
        auto piece = partOf(line, total * at, total * at + 0.003f);
        auto side = acrossMap(normalize(piece.back() - piece.front()));
        auto half = (thinEnd + (thickEnd - thinEnd) * at) * 0.36f;
        ink.clearLine({piece.front() - side * half, piece.front() + side * half},
                      0.0028f);
    }
}

const MapLine& playerOutline(PlayerForm form)
{
    // In profile, a hand held out before them, as the court's walkers go.
    static const auto person = closedCurve(
        {{-0.012f, 0.83f}, {-0.036f, 0.9f},  {-0.01f, 0.975f}, {0.05f, 1.f},
         {0.098f, 0.95f},  {0.09f, 0.87f},   {0.057f, 0.815f}, {0.085f, 0.76f},
         {0.13f, 0.67f},   {0.21f, 0.59f},   {0.262f, 0.575f}, {0.25f, 0.54f},
         {0.19f, 0.535f},  {0.13f, 0.575f},  {0.125f, 0.5f},   {0.158f, 0.38f},
         {0.195f, 0.24f},  {0.225f, 0.09f},  {0.318f, 0.045f}, {0.31f, 0.f},
         {0.165f, 0.f},    {0.13f, 0.13f},   {0.085f, 0.28f},  {0.025f, 0.35f},
         {-0.03f, 0.23f},  {-0.115f, 0.1f},  {-0.06f, 0.02f},  {-0.09f, -0.005f},
         {-0.175f, 0.05f}, {-0.22f, 0.13f},  {-0.16f, 0.22f},  {-0.115f, 0.34f},
         {-0.105f, 0.48f}, {-0.085f, 0.62f}, {-0.075f, 0.74f}, {-0.04f, 0.8f}},
        0.02f);

    static const auto lizard =
        MapSpace {{0.f, 0.5f}, 0.42f, -0.35f}.at(lizardTile());

    static const auto inkShape =
        MapSpace {{0.f, 0.45f}, 1.9f, -0.35f}.at(mapPattern().lizardOutline());

    switch (form)
    {
        case PlayerForm::Lizard:
            return lizard;
        case PlayerForm::Ink:
            return inkShape;
        case PlayerForm::Person:
            break;
    }

    return person;
}
} // namespace MissingFigure
