#include "MapInk.h"

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
namespace
{
// Over 1, so that no shading of the sheet reaches it.
constexpr auto clearTone = 1.4f;
constexpr auto sheetTone = 1.4f;
constexpr auto inkTone = 0.f;

float turnOf(const Vec2& a, const Vec2& b, const Vec2& c)
{
    return dot(acrossMap(b - a), c - a);
}

float areaOf(const MapLine& closed)
{
    auto sum = 0.f;

    for (auto index = 0; index < closed.size(); ++index)
    {
        const auto& next = closed[(index + 1) % closed.size()];
        sum += closed[index].x * next.y - next.x * closed[index].y;
    }

    return sum * 0.5f;
}

MapLine withoutRepeatedPoints(const MapLine& line)
{
    auto result = MapLine {};

    for (const auto& point: line)
        if (result.empty() || lengthSquared(point - result.back()) > 1.e-12f)
            result.add(point);

    return result;
}

Vec2 directionAt(const MapLine& line, int index)
{
    auto last = line.size() - 1;
    auto before = index > 0 ? normalize(line[index] - line[index - 1]) : Vec2 {};
    auto after = index < last ? normalize(line[index + 1] - line[index]) : Vec2 {};
    auto along = normalize(before + after);
    return lengthSquared(along) > 0.f ? along : before;
}

MapLine closedOnItself(const MapLine& closed)
{
    auto result = closed;
    result.add(closed.front());
    return result;
}
} // namespace

Vec2 MapSpace::at(const Vec2& drawn) const
{
    auto c = std::cos(turn) * scale;
    auto s = std::sin(turn) * scale;
    return middle + Vec2 {c * drawn.x - s * drawn.y, s * drawn.x + c * drawn.y};
}

MapLine MapSpace::at(const MapLine& drawn) const
{
    auto result = MapLine {};

    for (const auto& point: drawn)
        result.add(at(point));

    return result;
}

Vec2 mapDirection(float angle)
{
    return {std::cos(angle), std::sin(angle)};
}

Vec2 acrossMap(const Vec2& direction)
{
    return {-direction.y, direction.x};
}

MapLine curveThrough(const MapLine& points, float spacing)
{
    if (points.size() < 2)
        return points;

    auto result = MapLine {};

    for (auto index = 0; index + 1 < points.size(); ++index)
    {
        const auto& start = points[index];
        const auto& end = points[index + 1];
        auto before = index > 0 ? points[index - 1] : start * 2.f - end;
        auto after =
            index + 2 < points.size() ? points[index + 2] : end * 2.f - start;
        auto leaving = (end - before) * 0.5f;
        auto arriving = (after - start) * 0.5f;
        auto steps = std::max(1, (int) std::ceil(distance(start, end) / spacing));

        for (auto step = 0; step < steps; ++step)
        {
            auto t = (float) step / (float) steps;
            auto t2 = t * t;
            auto t3 = t2 * t;
            result.add(start * (2.f * t3 - 3.f * t2 + 1.f)
                       + leaving * (t3 - 2.f * t2 + t) + end * (3.f * t2 - 2.f * t3)
                       + arriving * (t3 - t2));
        }
    }

    result.add(points.back());
    return result;
}

float lengthOf(const MapLine& line)
{
    auto result = 0.f;

    for (auto index = 1; index < line.size(); ++index)
        result += distance(line[index - 1], line[index]);

    return result;
}

MapLine partOf(const MapLine& line, float from, float to)
{
    auto result = MapLine {};
    auto passed = 0.f;

    for (auto index = 1; index < line.size(); ++index)
    {
        const auto& start = line[index - 1];
        const auto& end = line[index];
        auto step = distance(start, end);
        auto low = std::max(from, passed);
        auto high = std::min(to, passed + step);

        if (step > 0.f && low < high)
        {
            if (result.empty())
                result.add(lerp(start, end, (low - passed) / step));

            result.add(lerp(start, end, (high - passed) / step));
        }

        passed += step;
    }

    return result;
}

bool isInsideMap(const MapLine& outline, const Vec2& point)
{
    auto result = false;

    for (auto index = 0; index < outline.size(); ++index)
    {
        const auto& a = outline[index];
        const auto& b = outline[(index + 1) % outline.size()];

        if ((a.y > point.y) != (b.y > point.y)
            && point.x < a.x + (b.x - a.x) * (point.y - a.y) / (b.y - a.y))
            result = !result;
    }

    return result;
}

float mapNoise(const Vec2& point, float size)
{
    auto p = point * (twoPi / (size * 2.f));
    return (std::sin(p.x * 1.07f + std::sin(p.y * 0.83f + 1.3f) * 1.6f)
            + std::sin(p.y * 1.21f + std::sin(p.x * 0.71f + 4.1f) * 1.9f))
           * 0.5f;
}

std::uint32_t
    MapInk::addPoint(const Vec2& point, const Vec2& along, float tone, Medium medium)
{
    return mesh.addVertex({.position = {point.x, height, -point.y},
                           .normal = {0.f, 1.f, 0.f},
                           .markDirection = {along.x, 0.f, -along.y},
                           .surface = point,
                           .tone = tone,
                           .mediumId = (std::uint32_t) medium,
                           .objectId = objectId});
}

// A strip folds over itself on the inside of a sharp turn.
void MapInk::addFacingUp(std::uint32_t a, std::uint32_t b, std::uint32_t c)
{
    auto at = [&](std::uint32_t index)
    { return mesh.vertices[(int) index].position; };

    if (cross(at(b) - at(a), at(c) - at(a)).y < 0.f)
        std::swap(b, c);

    mesh.addTriangle(a, b, c);
}

void MapInk::addStrip(const MapLine& line,
                      const Vector<float>& widths,
                      float tone,
                      Medium medium)
{
    constexpr auto thinnest = 0.0002f;
    auto previous = std::uint32_t {0};
    auto wasDrawn = false;

    for (auto index = 0; index < line.size(); ++index)
    {
        auto isDrawn = widths[index] > thinnest;
        auto isBesideOne =
            (index > 0 && widths[index - 1] > thinnest)
            || (index + 1 < line.size() && widths[index + 1] > thinnest);

        if (!isDrawn && !isBesideOne)
        {
            wasDrawn = false;
            continue;
        }

        auto along = directionAt(line, index);
        auto side = acrossMap(along) * (std::max(widths[index], thinnest) * 0.5f);
        auto left = addPoint(line[index] + side, along, tone, medium);
        auto right = addPoint(line[index] - side, along, tone, medium);

        if (wasDrawn)
        {
            addFacingUp(previous + 1, right, left);
            addFacingUp(previous + 1, left, previous);
        }

        previous = left;
        wasDrawn = true;
    }
}

void MapInk::stroke(const MapLine& line, const Vector<float>& widths)
{
    raise();
    addStrip(line, widths, inkTone, Medium::Woodcut);
}

void MapInk::stroke(const MapLine& line, float width, const StrokeEnds& ends)
{
    auto distinct = withoutRepeatedPoints(line);

    if (distinct.size() < 2)
        return;

    auto total = lengthOf(distinct);
    auto shaped = MapLine {};

    // A long tapered stroke needs points for its taper.
    for (auto index = 0; index + 1 < distinct.size(); ++index)
    {
        auto isTapered = ends.start > 0.f || ends.end > 0.f;
        auto span = distance(distinct[index], distinct[index + 1]);
        auto steps =
            isTapered ? std::max(1, (int) std::ceil(span / (total * 0.2f))) : 1;

        for (auto step = 0; step < steps; ++step)
            shaped.add(lerp(
                distinct[index], distinct[index + 1], (float) step / (float) steps));
    }

    shaped.add(distinct.back());

    auto widths = Vector<float> {};
    auto passed = 0.f;

    for (auto index = 0; index < shaped.size(); ++index)
    {
        if (index > 0)
            passed += distance(shaped[index - 1], shaped[index]);

        auto share = 1.f;

        if (ends.start > 0.f)
            share = std::min(share, passed / ends.start);

        if (ends.end > 0.f)
            share = std::min(share, (total - passed) / ends.end);

        widths.add(width * std::sqrt(std::max(share, 0.f)));
    }

    stroke(shaped, widths);
}

void MapInk::outline(const MapLine& closed, float width)
{
    stroke(closedOnItself(closed), width);
}

void MapInk::addShape(const MapLine& closed, float tone, Medium medium)
{
    auto points = withoutRepeatedPoints(closed);

    if (points.size() > 1
        && lengthSquared(points.front() - points.back()) <= 1.e-12f)
        points.resize(points.size() - 1);

    if (points.size() < 3)
        return;

    if (areaOf(points) < 0.f)
        std::reverse(points.begin(), points.end());

    auto corners = Vector<std::uint32_t> {};
    auto left = Vector<int> {};

    for (auto index = 0; index < points.size(); ++index)
    {
        corners.add(addPoint(points[index], {1.f, 0.f}, tone, medium));
        left.add(index);
    }

    auto isEar = [&](int at)
    {
        auto count = left.size();
        const auto& a = points[left[(at + count - 1) % count]];
        const auto& b = points[left[at]];
        const auto& c = points[left[(at + 1) % count]];

        if (turnOf(a, b, c) <= 0.f)
            return false;

        for (auto index: left)
        {
            const auto& other = points[index];

            if (other == a || other == b || other == c)
                continue;

            if (turnOf(a, b, other) >= 0.f && turnOf(b, c, other) >= 0.f
                && turnOf(c, a, other) >= 0.f)
                return false;
        }

        return true;
    };

    while (left.size() >= 3)
    {
        auto ear = 0;

        while (ear < left.size() && !isEar(ear))
            ++ear;

        // Only slivers and touching edges are left without one.
        auto at = ear < left.size() ? ear : 0;
        auto count = left.size();

        if (ear < left.size())
            mesh.addTriangle(corners[left[(at + count - 1) % count]],
                             corners[left[at]],
                             corners[left[(at + 1) % count]]);

        left.erase(left.begin() + at);
    }
}

void MapInk::fill(const MapLine& closed)
{
    raise();
    addShape(closed, inkTone, Medium::Woodcut);
}

void MapInk::paper(const MapLine& closed)
{
    raise();
    addShape(closed, sheetTone, Medium::Paper);
}

void MapInk::clear(const MapLine& closed, float beyond)
{
    raise();
    addShape(closed, clearTone, Medium::Paper);

    if (beyond > 0.f)
        clearLine(closedOnItself(closed), beyond * 2.f);
}

void MapInk::clearLine(const MapLine& line, float width)
{
    auto distinct = withoutRepeatedPoints(line);
    auto widths = Vector<float> {};

    for (auto index = 0; index < distinct.size(); ++index)
        widths.add(width);

    raise();
    addStrip(distinct, widths, clearTone, Medium::Paper);
}

void MapInk::hatch(const MapLine& closed, float angle, float spacing, float width)
{
    auto along = mapDirection(angle);
    auto across = acrossMap(along);
    auto low = dot(closed.front(), across);
    auto high = low;

    for (const auto& point: closed)
    {
        low = std::min(low, dot(point, across));
        high = std::max(high, dot(point, across));
    }

    raise();

    for (auto offset = low + spacing * 0.5f; offset < high; offset += spacing)
    {
        auto crossings = Vector<float> {};

        for (auto index = 0; index < closed.size(); ++index)
        {
            const auto& a = closed[index];
            const auto& b = closed[(index + 1) % closed.size()];
            auto sideA = dot(a, across) - offset;
            auto sideB = dot(b, across) - offset;

            if ((sideA > 0.f) != (sideB > 0.f))
                crossings.add(dot(lerp(a, b, sideA / (sideA - sideB)), along));
        }

        std::sort(crossings.begin(), crossings.end());

        for (auto index = 0; index + 1 < crossings.size(); index += 2)
        {
            auto start = along * crossings[index] + across * offset;
            auto end = along * crossings[index + 1] + across * offset;
            addStrip({start, lerp(start, end, 0.6f), end},
                     {width, width * 0.85f, 0.f},
                     inkTone,
                     Medium::Woodcut);
        }
    }
}

void MapInk::field(const Field& strokes, const Vec2& sheetSize)
{
    constexpr auto step = 0.006f;

    // What is fainter than this would only be specks.
    constexpr auto faintest = 0.0006f;
    auto along = mapDirection(strokes.angle);
    auto across = acrossMap(along);
    auto reach = length(sheetSize) * 0.5f;
    auto rows = (int) (reach / strokes.spacing);
    auto steps = (int) (reach / step);

    raise();

    for (auto row = -rows; row <= rows; ++row)
    {
        auto line = MapLine {};
        auto widths = Vector<float> {};

        for (auto index = -steps; index <= steps; ++index)
        {
            auto straight = along * ((float) index * step)
                            + across * ((float) row * strokes.spacing);
            auto point = straight + across * strokes.bend(straight);
            line.add(point);
            widths.add(strokes.width(point) - faintest);
        }

        addStrip(line, widths, inkTone, Medium::Woodcut);
    }
}
} // namespace MissingFigure
