#include "SpanPattern.h"

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
namespace
{
// The tile is drawn in centimetres in a cell 62 wide whose tread is 30 deep; below 0
// and above 30 is riser, 17 to a riser.
constexpr auto drawnWidth = 62.f;
constexpr auto drawnRun = 30.f;
constexpr auto drawnRiser = 17.f;
constexpr auto preferredCell = 0.62f;

constexpr auto outlineSpacing = 0.008f;
constexpr auto smallestGap = 0.003f;
constexpr auto fadeDistance = 0.03f;
constexpr auto bodyCentre = 12.f;
constexpr auto tailTip = 6.f;

const Vec2 lizardCentre {36.f, 15.f};

const Vector<Vec2>& drawnLizard()
{
    static const auto outline = Vector<Vec2> {
        // Snout, and back along the lizard's left side to the forefoot.
        {59.4f, 14.6f},
        {57.6f, 16.8f},
        {54.8f, 19.6f},
        {51.8f, 20.6f},
        {49.2f, 19.4f},
        {47.4f, 19.8f},
        {46.7f, 22.8f},
        {48.f, 26.f},
        {50.4f, 26.4f},
        {51.1f, 27.6f},
        {48.9f, 28.3f},
        {48.4f, 30.f},
        {49.8f, 33.2f},
        {48.9f, 34.3f},
        {47.1f, 32.2f},
        {46.4f, 34.8f},
        {45.1f, 34.8f},
        {44.7f, 32.2f},
        {42.9f, 33.7f},
        {41.9f, 32.8f},
        {43.f, 30.f},
        {42.8f, 27.8f},
        {42.f, 24.8f},
        {40.6f, 22.4f},
        {38.4f, 21.f},
        // The flank between the legs is the back edge of a bird's wing.
        {35.4f, 20.2f},
        {32.4f, 20.4f},
        {30.6f, 21.8f},
        {31.2f, 24.f},
        {32.2f, 25.6f},
        {34.8f, 26.f},
        {34.9f, 27.3f},
        {32.4f, 27.9f},
        {31.4f, 29.1f},
        {30.f, 28.8f},
        {29.f, 27.6f},
        {27.2f, 28.8f},
        {26.1f, 28.f},
        {27.2f, 25.6f},
        {26.2f, 23.2f},
        {24.4f, 22.2f},
        // Over the hook of the tail and down to its tip.
        {22.6f, 23.8f},
        {20.f, 26.4f},
        {16.4f, 28.4f},
        {11.6f, 28.3f},
        {7.2f, 26.4f},
        {4.f, 22.8f},
        {2.2f, 18.f},
        {1.5f, 12.5f},
        {2.f, 7.4f},
        {3.6f, 3.4f},
        {6.f, 1.2f},
        {8.f, 1.3f},
        {8.6f, 2.3f},
        {7.4f, 3.2f},
        {6.4f, 5.4f},
        {7.2f, 8.2f},
        // Inside the hook, a bird's head looking toward the tail: beak, crown, nape.
        {7.6f, 10.2f},
        {5.6f, 10.4f},
        {3.8f, 10.f},
        {4.9f, 12.8f},
        {7.5f, 14.8f},
        {8.4f, 17.8f},
        {10.6f, 20.6f},
        {13.4f, 21.2f},
        {15.9f, 19.6f},
        {17.f, 16.6f},
        {16.7f, 13.f},
        {15.9f, 10.f},
        {16.2f, 7.8f},
        {18.f, 6.6f},
        // The right side: hind leg, flank, and the bent foreleg.
        {17.8f, 5.4f},
        {15.2f, 4.6f},
        {15.f, 3.3f},
        {17.4f, 3.f},
        {18.2f, 1.3f},
        {19.6f, 1.2f},
        {20.6f, 2.6f},
        {22.8f, 1.4f},
        {23.9f, 2.2f},
        {23.f, 4.4f},
        {23.4f, 6.6f},
        // The shoulder of the wing below.
        {25.4f, 8.8f},
        {28.6f, 9.6f},
        {32.4f, 9.6f},
        {35.8f, 8.6f},
        {36.6f, 6.2f},
        {35.6f, 3.6f},
        {36.6f, 2.4f},
        {39.f, 1.9f},
        {41.f, 1.1f},
        {41.9f, 0.f},
        {42.6f, -2.6f},
        {43.9f, -4.8f},
        {45.2f, -4.9f},
        {46.f, -2.6f},
        {48.6f, -4.5f},
        {49.7f, -3.7f},
        {48.2f, -1.6f},
        {48.f, 0.f},
        {48.8f, 1.5f},
        {51.6f, 1.9f},
        {51.7f, 3.1f},
        {48.6f, 3.7f},
        {46.f, 4.f},
        {44.f, 5.4f},
        {44.2f, 7.6f},
        {46.f, 9.4f},
        {48.8f, 9.8f},
        {51.6f, 8.6f},
        {54.8f, 9.6f},
        {57.6f, 12.4f}};

    return outline;
}

// Centripetal, so it neither loops nor overshoots between uneven points.
Vec2 curvePoint(const Array<Vec2, 4>& points, float amount)
{
    auto knots = Array<float, 4> {};
    knots[0] = 0.f;

    for (auto index = 1; index < 4; ++index)
        knots[index] =
            knots[index - 1] + std::sqrt(distance(points[index - 1], points[index]));

    auto at = knots[1] + (knots[2] - knots[1]) * amount;
    auto between = [&](const Vec2& a, const Vec2& b, int from, int to)
    { return lerp(a, b, (at - knots[from]) / (knots[to] - knots[from])); };

    auto a = between(points[0], points[1], 0, 1);
    auto b = between(points[1], points[2], 1, 2);
    auto c = between(points[2], points[3], 2, 3);
    return between(between(a, b, 0, 2), between(b, c, 1, 3), 1, 2);
}

Vector<Vec2> smoothed(const Vector<Vec2>& corners, bool isClosed, float spacing)
{
    auto result = Vector<Vec2> {};
    auto count = corners.size();
    auto spans = isClosed ? count : count - 1;

    auto corner = [&](int index)
    {
        if (isClosed)
            return corners[(index + count) % count];

        if (index < 0)
            return corners[0] * 2.f - corners[1];

        return index < count ? corners[index]
                             : corners[count - 1] * 2.f - corners[count - 2];
    };

    for (auto span = 0; span < spans; ++span)
    {
        auto points = Array<Vec2, 4> {
            corner(span - 1), corner(span), corner(span + 1), corner(span + 2)};
        auto pieces =
            std::max(1, (int) std::ceil(distance(points[1], points[2]) / spacing));

        for (auto piece = 0; piece < pieces; ++piece)
            result.add(curvePoint(points, (float) piece / (float) pieces));
    }

    if (!isClosed)
        result.add(corners.back());

    return result;
}

// Puts a point exactly where the closed line crosses `level`.
void cutAtLevel(Vector<Vec2>& line, float level)
{
    auto result = Vector<Vec2> {};
    auto count = line.size();

    for (auto index = 0; index < count; ++index)
    {
        const auto& from = line[index];
        const auto& to = line[(index + 1) % count];

        if (std::abs(from.y - level) >= smallestGap)
            result.add(from);

        if ((from.y < level) != (to.y < level))
            result.add(
                {from.x + (to.x - from.x) * (level - from.y) / (to.y - from.y),
                 level});
    }

    line = result;
}

float distanceToLine(const Vec2& point, const Vec2& start, const Vec2& end)
{
    auto along = end - start;
    auto amount =
        dot(point - start, along) / std::max(lengthSquared(along), 1.e-12f);
    return distance(point, start + along * std::clamp(amount, 0.f, 1.f));
}

// Counter-clockwise from the middle of the right side.
Vec2 pointOnRectangle(const Vec2& lowest, const Vec2& size, float amount)
{
    auto along = amount * 2.f * (size.x + size.y);

    if (along < size.y * 0.5f)
        return lowest + Vec2 {size.x, size.y * 0.5f + along};

    along -= size.y * 0.5f;

    if (along < size.x)
        return lowest + Vec2 {size.x - along, size.y};

    along -= size.x;

    if (along < size.y)
        return lowest + Vec2 {0.f, size.y - along};

    along -= size.y;

    if (along < size.x)
        return lowest + Vec2 {along, 0.f};

    return lowest + Vec2 {size.x, along - size.x};
}
} // namespace

bool isInside(const Vector<Vec2>& outline, const Vec2& point)
{
    auto result = false;
    auto previous = outline.back();

    for (const auto& corner: outline)
    {
        if ((corner.y > point.y) != (previous.y > point.y)
            && point.x < previous.x
                             + (corner.x - previous.x) * (point.y - previous.y)
                                   / (corner.y - previous.y))
            result = !result;

        previous = corner;
    }

    return result;
}

SpanPattern::SpanPattern(const SpanPlan& planToUse)
    : plan(planToUse)
{
    auto patternWidth = rightEdge() - leftEdge();
    columns = std::max(2, (int) std::lround(patternWidth / preferredCell));
    cellWidth = patternWidth / (float) columns;

    auto corners = Vector<Vec2> {};

    for (const auto& corner: drawnLizard())
        corners.add(placed(corner, {}) - placed({}, {}));

    tileOutline = smoothed(corners, true, outlineSpacing);
    cutAtLevel(tileOutline, 0.f);
    cutAtLevel(tileOutline, plan.run);
    buildBarriers();
}

SpanTile SpanPattern::missingTile() const
{
    return {rowCount() / 2, 0};
}

Vec2 SpanPattern::placed(const Vec2& drawn, const SpanTile& tile) const
{
    auto height = drawn.y * plan.run / drawnRun;

    if (drawn.y < -drawnRiser)
        height = (drawn.y + drawnRiser) * plan.run / drawnRun - plan.riserLength();
    else if (drawn.y < 0.f)
        height = drawn.y * plan.riserLength() / drawnRiser;
    else if (drawn.y > drawnRun)
        height = plan.run + (drawn.y - drawnRun) * plan.riserLength() / drawnRiser;

    return {leftEdge() + ((float) tile.column + drawn.x / drawnWidth) * cellWidth,
            plan.treadStart(tile.row) + height};
}

Vector<Vec2> SpanPattern::placedLine(const Vector<Vec2>& drawn,
                                     const SpanTile& tile) const
{
    auto result = Vector<Vec2> {};

    for (const auto& point: drawn)
        result.add(placed(point, tile));

    return result;
}

TilePose SpanPattern::tilePose(const SpanTile& tile) const
{
    return {placed(lizardCentre, tile), -halfPi};
}

Vector<Vec2> SpanPattern::outline(const SpanTile& tile) const
{
    auto offset = Vec2 {leftEdge() + (float) tile.column * cellWidth,
                        plan.treadStart(tile.row)};
    auto result = Vector<Vec2> {};

    // Points on a crease land on it exactly.
    for (const auto& point: tileOutline)
        result.add(
            {offset.x + point.x,
             point.y == plan.run ? plan.treadEnd(tile.row) : offset.y + point.y});

    return result;
}

Vector<Vec2> SpanPattern::lizardOutline() const
{
    auto centre = tilePose({}).position;
    auto result = Vector<Vec2> {};

    for (const auto& point: outline({}))
        result.add({centre.y - point.y, point.x - centre.x});

    return result;
}

Vec2 SpanPattern::birdPoint(const Vec2& drawn, const SpanTile& tile) const
{
    return placed(drawn, {tile.row + 1, tile.column});
}

void SpanPattern::buildBarriers()
{
    auto addLine = [&](const Vec2& start, const Vec2& end)
    { barriers.add({start, end}); };

    for (auto row: {0, 1})
    {
        for (auto column = 0; column < columns; ++column)
        {
            const auto& line = neighbours.add(outline({row, column}));

            for (auto index = 0; index < line.size(); ++index)
                addLine(line[index], line[(index + 1) % line.size()]);
        }
    }

    for (auto column = 0; column < columns; ++column)
        addLine(birdPoint({45.8f, -12.2f}, {0, column}),
                birdPoint({44.6f, -4.9f}, {0, column}));

    for (auto side: {leftEdge(), rightEdge()})
        addLine({side, plan.treadStart(0)}, {side, plan.treadEnd(1)});
}

float SpanPattern::reliefAt(const Vec2& point) const
{
    if (point.x <= leftEdge() || point.x >= rightEdge())
        return 0.f;

    // The bird fills the corner a riser makes with the tread it holds up.
    auto isClimbing = plan.rise > 0.f;
    auto reach = plan.riserLength() * 0.96f;

    for (auto riser = 0; riser < rowCount(); ++riser)
    {
        auto corner = isClimbing ? plan.treadStart(riser + 1) : plan.treadEnd(riser);
        auto fromCorner = std::abs(point.y - corner);

        if (fromCorner > plan.run * 0.75f)
            continue;

        auto local = Vec2 {point.x, point.y - (float) riser * plan.period()};

        for (const auto& lizard: neighbours)
            if (isInside(lizard, local))
                return 0.f;

        auto nearest = fadeDistance;

        for (const auto& barrier: barriers)
            if (std::abs(barrier.start.x - local.x) < 0.05f
                || std::abs(barrier.end.x - local.x) < 0.05f)
                nearest = std::min(
                    nearest, distanceToLine(local, barrier.start, barrier.end));

        auto fade = 1.f - nearest / fadeDistance;
        auto cell = (point.x - leftEdge()) / cellWidth;
        auto fromBody = cell - std::floor(cell) - bodyCentre / drawnWidth;
        fromBody -= std::round(fromBody);

        auto body = std::max(0.f, 1.f - std::pow(fromBody / 0.17f, 2.f));
        auto fill = std::max(0.f, reach - fromCorner) * std::sqrt(0.5f);
        auto tip = std::clamp((plan.run * 0.75f - fromCorner) / 0.05f, 0.f, 1.f);

        return (1.f - fade * fade) * (fill + (0.01f + 0.03f * body) * tip);
    }

    return 0.f;
}

void SpanPattern::addLizardMarks(Vector<InkLine>& lines, const SpanTile& tile) const
{
    auto add = [&](const Vector<Vec2>& drawn, float width)
    {
        lines.add({.kind = InkKind::LizardMark,
                   .width = width,
                   .points = smoothed(placedLine(drawn, tile), false, 0.012f),
                   .tile = tile});
    };

    add({{53.5f, 14.6f},
         {48.f, 14.4f},
         {42.f, 15.1f},
         {36.f, 15.3f},
         {30.f, 15.2f},
         {25.f, 16.f},
         {20.8f, 20.f},
         {17.4f, 23.8f},
         {12.4f, 24.8f},
         {7.8f, 22.4f},
         {5.f, 17.6f},
         {2.9f, 11.4f},
         {4.4f, 4.6f}},
        0.004f);

    for (auto x = 24.f; x < 46.f; x += 2.6f)
        add({{x, 11.4f},
             {x + 1.6f, 13.f},
             {x + 2.1f, 15.2f},
             {x + 1.6f, 17.4f},
             {x, 19.f}},
            0.003f);

    for (auto y: {11.4f, 18.f})
        add({{51.6f, y},
             {52.6f, y + 0.7f},
             {53.6f, y},
             {52.6f, y - 0.7f},
             {51.6f, y}},
            0.003f);

    add({{42.f, 22.f}, {44.6f, 25.5f}, {45.4f, 30.f}}, 0.003f);
    add({{41.f, 7.4f}, {38.6f, 4.4f}, {43.f, 1.8f}, {44.8f, -2.f}}, 0.003f);
    add({{27.f, 21.6f}, {28.4f, 24.4f}, {29.6f, 27.f}}, 0.003f);
    add({{23.f, 8.f}, {20.6f, 5.2f}, {18.4f, 3.4f}}, 0.003f);
}

void SpanPattern::addBird(Vector<InkLine>& lines, const SpanTile& tile) const
{
    auto add = [&](InkKind kind, const Vector<Vec2>& drawn, float width)
    {
        auto points = Vector<Vec2> {};

        for (const auto& point: drawn)
        {
            points.add(birdPoint(point, tile));

            if (points.back().x < leftEdge() || points.back().x > rightEdge())
                return;
        }

        lines.add({.kind = kind,
                   .width = width,
                   .points = smoothed(points, false, 0.01f),
                   .tile = tile});
    };

    // Wing tip to wing tip, then where the wing meets its neighbour's tail.
    add(InkKind::BirdEdge, {{45.8f, -12.2f}, {45.f, -8.6f}, {44.6f, -4.9f}}, 0.004f);
    add(InkKind::BirdEdge,
        {{-2.6f, -32.4f}, {-0.6f, -31.8f}, {1.5f, -34.f}},
        0.004f);

    // The beak, shut, and one eye: the head is seen from the side.
    add(InkKind::BirdMark, {{4.9f, 10.9f}, {6.8f, 11.8f}, {8.8f, 12.1f}}, 0.004f);
    add(InkKind::BirdMark,
        {{9.9f, 15.4f},
         {10.7f, 16.2f},
         {11.5f, 15.4f},
         {10.7f, 14.6f},
         {9.9f, 15.4f}},
        0.008f);

    // Where each wing joins the breast.
    for (auto side: {-1.f, 1.f})
        add(InkKind::BirdMark,
            {{bodyCentre + side * 5.2f, 0.4f},
             {bodyCentre + side * 6.8f, -4.f},
             {bodyCentre + side * 6.4f, -9.f},
             {bodyCentre + side * 4.4f, -14.f}},
            0.005f);

    // Long feathers to the back edge of each wing, sweeping toward its tip.
    struct Feather
    {
        float x;
        float top;
        float bottom;
    };

    for (const auto& [x, top, bottom]: {Feather {22.f, -4.f, -15.8f},
                                        Feather {25.4f, -3.2f, -16.f},
                                        Feather {28.8f, -3.2f, -16.6f},
                                        Feather {32.2f, -3.8f, -18.2f},
                                        Feather {35.6f, -5.4f, -22.f},
                                        Feather {39.f, -7.f, -14.f},
                                        Feather {42.f, -8.f, -12.2f},
                                        Feather {2.f, -4.f, -18.f},
                                        Feather {-1.6f, -3.2f, -23.f},
                                        Feather {-5.2f, -3.2f, -23.4f},
                                        Feather {-8.8f, -4.4f, -22.f},
                                        Feather {-12.2f, -6.8f, -13.4f}})
    {
        auto sweep = x > bodyCentre ? 2.f : -2.f;
        add(InkKind::BirdMark,
            {{x, top},
             {x + sweep * 0.7f, (top + bottom) * 0.5f},
             {x + sweep, bottom}},
            0.004f);
    }

    for (auto side: {-1.f, 0.f, 1.f})
        add(InkKind::BirdMark,
            {{bodyCentre + side * 1.f, -12.5f}, {bodyCentre + side * 2.6f, -17.2f}},
            0.004f);
}

void SpanPattern::addPaving(Vector<InkLine>& lines) const
{
    auto row = rowCount();

    for (auto column = 0; column < columns; ++column)
    {
        auto scale = InkLine {.kind = InkKind::Paving, .width = 0.007f};
        scale.points = outline({row, column});
        scale.points.add(scale.points.front());

        auto total = 0.f;

        for (auto index = 1; index < scale.points.size(); ++index)
            total += distance(scale.points[index - 1], scale.points[index]);

        auto lowest = placed({0.f, 1.f}, {row, column});
        auto size = placed({drawnWidth, 29.f}, {row, column}) - lowest;
        auto along = 0.f;

        for (auto index = 0; index < scale.points.size(); ++index)
        {
            if (index > 0)
                along += distance(scale.points[index - 1], scale.points[index]);

            scale.straightened.add(
                pointOnRectangle(lowest, size, std::min(along / total, 1.f)));
        }

        lines.add(scale);
    }
}

Vector<InkLine> SpanPattern::inkLines() const
{
    auto result = Vector<InkLine> {};

    for (auto row = 0; row < rowCount(); ++row)
    {
        for (auto column = 0; column < columns; ++column)
            addLizardMarks(result, {row, column});

        for (auto column = 0; column <= columns; ++column)
            addBird(result, {row, column});
    }

    addPaving(result);

    auto missing = missingTile();
    auto crease = InkLine {.kind = InkKind::Crease, .width = 0.003f};
    auto start = placed({tailTip, 0.f}, missing);

    for (auto x = start.x; x < rightEdge(); x += 0.015f)
        crease.points.add({x, start.y});

    result.add(crease);
    return result;
}
} // namespace MissingFigure
