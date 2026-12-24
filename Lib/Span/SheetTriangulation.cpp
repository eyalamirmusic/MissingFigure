#include "SheetTriangulation.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <set>
#include <utility>

namespace MissingFigure
{
namespace
{
constexpr auto lineSpacing = 0.009f;
constexpr auto sideSpacing = 0.05f;
constexpr auto onLine = 1.e-5f;
constexpr auto finestSpacing = 0.015f;
constexpr auto splittingRounds = 8;

struct Segment
{
    int start = 0;
    int end = 0;
};

using EdgeSet = std::set<std::pair<int, int>>;

std::pair<int, int> undirected(int a, int b)
{
    return {std::min(a, b), std::max(a, b)};
}

// 0 to 1, the same every run.
float scatter(int value)
{
    auto bits = (std::uint32_t) value * 2654435761u;
    bits ^= bits >> 15;
    bits *= 2246822519u;
    bits ^= bits >> 13;
    return (float) (bits & 0xffffu) / 65535.f;
}

float distanceToSegment(const Vec2& point, const Vec2& start, const Vec2& end)
{
    auto along = end - start;
    auto amount =
        dot(point - start, along) / std::max(lengthSquared(along), 1.e-12f);
    return distance(point, start + along * std::clamp(amount, 0.f, 1.f));
}

struct Circle
{
    double x = 0.;
    double y = 0.;
    double radiusSquared = 0.;
};

struct GrowingTriangle
{
    SheetTriangle corners;
    Circle circle;
};

Circle circleThrough(const Vec2& a, const Vec2& b, const Vec2& c)
{
    auto bx = (double) b.x - (double) a.x;
    auto by = (double) b.y - (double) a.y;
    auto cx = (double) c.x - (double) a.x;
    auto cy = (double) c.y - (double) a.y;
    auto twiceArea = 2. * (bx * cy - by * cx);
    auto bb = bx * bx + by * by;
    auto cc = cx * cx + cy * cy;
    auto x = (cy * bb - by * cc) / twiceArea;
    auto y = (bx * cc - cx * bb) / twiceArea;
    return {(double) a.x + x, (double) a.y + y, x * x + y * y};
}

// Bowyer and Watson's, sweeping along x so that finished triangles drop out.
Vector<SheetTriangle> delaunay(Vector<Vec2> points)
{
    auto count = points.size();
    auto order = Vector<int> {};

    for (auto index = 0; index < count; ++index)
        order.add(index);

    std::sort(order.begin(),
              order.end(),
              [&](int a, int b)
              {
                  return std::pair {points[a].x, points[a].y}
                         < std::pair {points[b].x, points[b].y};
              });

    points.add({-200.f, -180.f});
    points.add({210.f, -170.f});
    points.add({3.f, 220.f});

    auto make = [&](int a, int b, int c)
    {
        return GrowingTriangle {{a, b, c},
                                circleThrough(points[a], points[b], points[c])};
    };

    auto open = Vector<GrowingTriangle> {make(count, count + 1, count + 2)};
    auto finished = Vector<SheetTriangle> {};
    auto kept = Vector<GrowingTriangle> {};
    auto edges = Vector<Segment> {};

    for (auto pointIndex: order)
    {
        auto x = (double) points[pointIndex].x;
        auto y = (double) points[pointIndex].y;
        kept.clear();
        edges.clear();

        for (const auto& triangle: open)
        {
            auto dx = x - triangle.circle.x;
            auto dy = y - triangle.circle.y;
            const auto& [a, b, c] = triangle.corners;

            if (dx > 0. && dx * dx > triangle.circle.radiusSquared)
                finished.add(triangle.corners);
            else if (dx * dx + dy * dy < triangle.circle.radiusSquared)
                edges.add({{a, b}, {b, c}, {c, a}});
            else
                kept.add(triangle);
        }

        auto directed = EdgeSet {};

        for (const auto& edge: edges)
            directed.insert({edge.start, edge.end});

        for (const auto& edge: edges)
            if (!directed.contains({edge.end, edge.start}))
                kept.add(make(edge.start, edge.end, pointIndex));

        std::swap(open, kept);
    }

    for (const auto& triangle: open)
        finished.add(triangle.corners);

    auto result = Vector<SheetTriangle> {};

    for (const auto& triangle: finished)
        if (triangle.a < count && triangle.b < count && triangle.c < count)
            result.add(triangle);

    return result;
}

class RegionMesher
{
public:
    explicit RegionMesher(const SheetRegion& regionToUse)
        : region(regionToUse)
    {
        addOutlines();
        addLevelLine(region.lowest.y, -1.f);
        addLevelLine(region.highest.y, 1.f);

        for (auto crease: region.creases)
            addLevelLine(crease, 0.f);

        addSides();
        addInteriorPoints();
    }

    SheetTriangulation build()
    {
        auto triangles = delaunay(points);

        for (auto round = 0; round < splittingRounds; ++round)
        {
            if (!splitMissingSegments(triangles))
                break;

            triangles = delaunay(points);
        }

        return keepInside(triangles);
    }

private:
    bool isWithinLevels(const Vec2& point) const
    {
        return point.y > region.lowest.y - onLine
               && point.y < region.highest.y + onLine;
    }

    void addOutlines()
    {
        for (const auto& outline: region.outlines)
        {
            auto first = -1;
            auto previous = -1;

            for (const auto& point: outline)
            {
                auto current = -1;

                if (isWithinLevels(point))
                {
                    current = points.size();
                    points.add(point);
                }

                if (previous >= 0 && current >= 0)
                    segments.add({previous, current});

                if (&point == &outline.front())
                    first = current;

                previous = current;
            }

            if (first >= 0 && previous >= 0)
                segments.add({previous, first});
        }

        outlinePointCount = points.size();
    }

    void addLevelLine(float level, float outward)
    {
        auto stops = Vector<int> {points.size()};
        points.add({region.lowest.x, level});

        for (auto index = 0; index < outlinePointCount; ++index)
            if (std::abs(points[index].y - level) < onLine)
                stops.add(index);

        stops.add(points.size());
        points.add({region.highest.x, level});

        std::sort(stops.begin(),
                  stops.end(),
                  [&](int a, int b) { return points[a].x < points[b].x; });

        for (auto stop = 1; stop < stops.size(); ++stop)
            fillLine(stops[stop - 1], stops[stop], lineSpacing);

        if (outward == 0.f)
            return;

        // Neighbours beyond the edge keep the edge itself in the triangulation.
        auto guardCount =
            (int) ((region.highest.x - region.lowest.x) / lineSpacing) + 4;

        for (auto guard = 0; guard < guardCount; ++guard)
            points.add(
                {region.lowest.x
                     + ((float) guard - 1.5f + 0.3f * scatter(guard)) * lineSpacing,
                 level + outward * lineSpacing * (1.f + 0.3f * scatter(~guard))});
    }

    void addSides()
    {
        auto levels = region.creases;
        levels.add({region.lowest.y, region.highest.y});
        std::sort(levels.begin(), levels.end());

        for (auto side: {region.lowest.x, region.highest.x})
        {
            for (auto level = 1; level < levels.size(); ++level)
                fillLine(findPoint({side, levels[level - 1]}),
                         findPoint({side, levels[level]}),
                         sideSpacing);

            auto outward = side == region.lowest.x ? -1.f : 1.f;
            auto height = region.highest.y - region.lowest.y;
            auto guardCount = (int) (height / sideSpacing) + 1;

            for (auto guard = 0; guard <= guardCount; ++guard)
                points.add(
                    {side + outward * sideSpacing * (1.f + 0.2f * scatter(guard)),
                     region.lowest.y
                         + height * ((float) guard + 0.1f * scatter(~guard))
                               / (float) guardCount});
        }
    }

    int findPoint(const Vec2& wanted) const
    {
        for (auto index = 0; index < points.size(); ++index)
            if (points[index] == wanted)
                return index;

        return 0;
    }

    void fillLine(int start, int end, float spacing)
    {
        auto from = points[start];
        auto to = points[end];
        auto pieces = std::max(1, (int) std::ceil(distance(from, to) / spacing));
        auto previous = start;

        for (auto piece = 1; piece < pieces; ++piece)
        {
            auto current = points.size();
            points.add(lerp(from, to, (float) piece / (float) pieces));
            segments.add({previous, current});
            previous = current;
        }

        segments.add({previous, end});
    }

    void addInteriorPoints()
    {
        auto fixedSegments = segments;
        auto rowHeight = finestSpacing * 0.866f;
        auto rows = (int) ((region.highest.y - region.lowest.y) / rowHeight);
        auto columns = (int) ((region.highest.x - region.lowest.x) / finestSpacing);

        for (auto row = 0; row <= rows; ++row)
        {
            for (auto column = 0; column <= columns; ++column)
            {
                auto seed = row * 5231 + column;
                auto shift =
                    Vec2 {scatter(seed), scatter(seed + 77777)} - Vec2 {0.5f, 0.5f};
                auto candidate =
                    region.lowest
                    + Vec2 {((float) column + (row % 2 == 0 ? 0.f : 0.5f))
                                * finestSpacing,
                            (float) row * rowHeight}
                    + shift * (finestSpacing * 0.3f);

                auto wanted = region.spacing(candidate);
                auto step = std::max(1, (int) std::lround(wanted / finestSpacing));

                if (row % step == 0
                    && (column + row / step % 2 * (step / 2)) % step == 0
                    && hasRoom(candidate, wanted, fixedSegments))
                    points.add(candidate);
            }
        }
    }

    bool hasRoom(const Vec2& candidate,
                 float wanted,
                 const Vector<Segment>& fixedSegments) const
    {
        if (candidate.x < region.lowest.x + 0.3f * wanted
            || candidate.x > region.highest.x - 0.3f * wanted)
            return false;

        for (const auto& segment: fixedSegments)
        {
            const auto& start = points[segment.start];
            const auto& end = points[segment.end];
            auto room = std::max(0.006f, 0.55f * distance(start, end));

            if (std::abs(start.x - candidate.x) < 0.06f
                && std::abs(start.y - candidate.y) < 0.06f
                && distanceToSegment(candidate, start, end) < room)
                return false;
        }

        return true;
    }

    bool splitMissingSegments(const Vector<SheetTriangle>& triangles)
    {
        auto present = EdgeSet {};

        for (const auto& [a, b, c]: triangles)
        {
            present.insert(undirected(a, b));
            present.insert(undirected(b, c));
            present.insert(undirected(c, a));
        }

        auto pieces = Vector<Segment> {};
        auto hasSplit = false;

        for (const auto& segment: segments)
        {
            if (present.contains(undirected(segment.start, segment.end)))
            {
                pieces.add(segment);
                continue;
            }

            auto middle = points.size();
            points.add((points[segment.start] + points[segment.end]) * 0.5f);
            pieces.add({segment.start, middle});
            pieces.add({middle, segment.end});
            hasSplit = true;
        }

        segments = pieces;
        return hasSplit;
    }

    SheetTriangulation keepInside(const Vector<SheetTriangle>& triangles) const
    {
        auto result = SheetTriangulation {};
        auto newIndices = Vector<int> {};
        newIndices.resize(points.size(), -1);

        auto keep = [&](int index)
        {
            if (newIndices[index] < 0)
            {
                newIndices[index] = result.points.size();
                result.points.add(points[index]);
            }

            return newIndices[index];
        };

        for (const auto& [a, b, c]: triangles)
        {
            auto centre = (points[a] + points[b] + points[c]) / 3.f;

            if (centre.x > region.lowest.x && centre.x < region.highest.x
                && centre.y > region.lowest.y && centre.y < region.highest.y)
                result.triangles.add({keep(a), keep(b), keep(c)});
        }

        return result;
    }

    const SheetRegion& region;
    Vector<Vec2> points;
    Vector<Segment> segments;
    int outlinePointCount = 0;
};
} // namespace

SheetTriangulation triangulate(const SheetRegion& region)
{
    return RegionMesher {region}.build();
}
} // namespace MissingFigure
