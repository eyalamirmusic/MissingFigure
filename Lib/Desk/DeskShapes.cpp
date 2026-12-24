#include "DeskShapes.h"

#include "SolidForm.h"

#include <Core/MeshShapes.h>

#include <algorithm>
#include <cmath>
#include <map>
#include <tuple>
#include <utility>

namespace MissingFigure
{
namespace
{
float distanceBetween(const Vec3& a, const Vec3& b)
{
    return length(b - a);
}

SurfaceStyle withTone(const SurfaceStyle& style, float tone)
{
    auto result = style;
    result.tone = tone;
    return result;
}
} // namespace

void addLoft(MeshData& mesh, const Loft& loft)
{
    auto form = SolidForm {loft.creaseAngle};
    auto loopCount = loft.loops.size();
    auto sideCount = loft.loops[0].size();
    auto bandCount = loft.isRing ? loopCount : loopCount - 1;

    for (const auto& loop: loft.loops)
        for (const auto& point: loop)
            form.addPoint(point);

    auto pointAt = [&](int loop, int side) -> const Vec3&
    { return loft.loops[loop % loopCount][side % sideCount]; };

    auto cornerAt = [&](int loop, int side, const Vec2& surface)
    {
        return SolidForm::Corner {
            (loop % loopCount) * sideCount + side % sideCount, surface};
    };

    auto heights = Vector<float> {};
    heights.resize(sideCount + 1, 0.f);

    auto addFlatBand = [&](int band)
    {
        // Any three points of the plane do; a quarter apart they are never in line.
        auto u = normalize(loft.flatMarks);
        auto across = pointAt(band, sideCount / 4) - pointAt(band, 0);
        auto other = pointAt(band, sideCount / 2) - pointAt(band, 0);
        auto v = normalize(cross(cross(across, other), u));

        auto flatCorner = [&](int loop, int side)
        {
            auto offset = pointAt(loop, side) - pointAt(band, 0);
            return cornerAt(loop, side, {dot(offset, u), dot(offset, v)});
        };

        for (auto side = 0; side < sideCount; ++side)
            form.addFace({flatCorner(band, side),
                          flatCorner(band, side + 1),
                          flatCorner(band + 1, side + 1),
                          flatCorner(band + 1, side)},
                         u,
                         loft.styleOf(band, side));
    };

    for (auto band = 0; band < bandCount; ++band)
    {
        if (loft.flatBands.contains(band))
        {
            addFlatBand(band);
            continue;
        }

        auto lowerRun = 0.f;
        auto upperRun = 0.f;

        for (auto side = 0; side < sideCount; ++side)
        {
            const auto& a = pointAt(band, side);
            const auto& b = pointAt(band, side + 1);
            const auto& c = pointAt(band + 1, side + 1);
            const auto& d = pointAt(band + 1, side);

            auto nextLower = lowerRun + distanceBetween(a, b);
            auto nextUpper = upperRun + distanceBetween(d, c);
            auto rise = heights[side] + distanceBetween(a, d);
            auto nextRise = heights[side + 1] + distanceBetween(b, c);
            auto along = loft.marks == MarksRun::AroundLoops ? b - a + (c - d)
                                                              : d - a + (c - b);

            form.addFace({cornerAt(band, side, {lowerRun, heights[side]}),
                          cornerAt(band, side + 1, {nextLower, heights[side + 1]}),
                          cornerAt(band + 1, side + 1, {nextUpper, nextRise}),
                          cornerAt(band + 1, side, {upperRun, rise})},
                         along,
                         loft.styleOf(band, side));

            lowerRun = nextLower;
            upperRun = nextUpper;
        }

        for (auto side = 0; side <= sideCount; ++side)
            heights[side] +=
                distanceBetween(pointAt(band, side), pointAt(band + 1, side));
    }

    if (!loft.isRing)
    {
        auto first = Vector<int> {};
        auto last = Vector<int> {};

        for (auto side = 0; side < sideCount; ++side)
        {
            first.add(sideCount - 1 - side);
            last.add((loopCount - 1) * sideCount + side);
        }

        auto along = lengthSquared(loft.endMarks) > 0.f
                         ? loft.endMarks
                         : loft.loops[0][1] - loft.loops[0][0];
        form.addFlatFace(first, along, loft.firstEnd);
        form.addFlatFace(last, along, loft.lastEnd);
    }

    form.appendTo(mesh);
}

Profile roundedProfile(const Profile& profile, int passes)
{
    auto result = profile;

    auto between = [](const ProfilePoint& a, const ProfilePoint& b, float amount)
    {
        return ProfilePoint {a.radius + (b.radius - a.radius) * amount,
                             a.height + (b.height - a.height) * amount,
                             amount < 0.5f ? a.tone : b.tone,
                             a.frontRise + (b.frontRise - a.frontRise) * amount};
    };

    for (auto pass = 0; pass < passes; ++pass)
    {
        auto next = Profile {};
        next.add(result.front());

        for (auto index = 0; index + 1 < result.size(); ++index)
        {
            next.add(between(result[index], result[index + 1], 0.25f));
            next.add(between(result[index], result[index + 1], 0.75f));
        }

        next.add(result.back());
        result = next;
    }

    return result;
}

void addTurned(MeshData& mesh,
               const Frame& base,
               const Profile& profile,
               int sides,
               const SurfaceStyle& style,
               float creaseAngle)
{
    auto loft = Loft {};
    loft.creaseAngle = creaseAngle;
    loft.firstEnd = withTone(style, profile.front().tone);
    loft.lastEnd = withTone(style, profile.back().tone);
    loft.styleOf = [&](int band, int)
    { return withTone(style, profile[band].tone); };

    for (const auto& point: profile)
    {
        auto loop = Vector<Vec3> {};

        for (auto side = 0; side < sides; ++side)
        {
            // Starts at the back, out of the reference view.
            auto angle = twoPi * (float) side / (float) sides;
            loop.add(base.pointAlong(
                std::sin(angle) * point.radius,
                point.height - std::cos(angle) * point.frontRise,
                std::cos(angle) * point.radius));
        }

        loft.loops.add(loop);
    }

    addLoft(mesh, loft);
}

void addSlab(MeshData& mesh,
             const Frame& frame,
             const Plan& plan,
             float bottom,
             float top,
             float bevel,
             const SurfaceStyle& style)
{
    auto inner = insetPlan(plan, bevel);
    auto loft = Loft {};
    loft.firstEnd = style;
    loft.lastEnd = style;
    loft.styleOf = [&](int, int) { return style; };

    // Along the longest side: the first may be a bit of a rounded corner.
    auto longest = Vec2 {};

    for (auto index = 0; index < plan.size(); ++index)
    {
        auto side = plan[(index + 1) % plan.size()] - plan[index];

        if (length(side) > length(longest))
            longest = side;
    }

    loft.endMarks = frame.directionToWorld({longest.x, 0.f, longest.y});

    auto addLoop = [&](const Plan& outline, float height)
    {
        auto loop = Vector<Vec3> {};

        for (const auto& point: outline)
            loop.add(frame.pointToWorld({point.x, height, point.y}));

        loft.loops.add(loop);
    };

    addLoop(inner, bottom);
    addLoop(plan, bottom + bevel);
    addLoop(plan, top - bevel);
    addLoop(inner, top);
    addLoft(mesh, loft);
}

void addSheet(MeshData& mesh, const SheetShape& shape, const SheetDetail& detail)
{
    auto form = SolidForm {radians(40.f)};
    auto stepsS = detail.stepsAcrossS;
    auto stepsT = detail.stepsAcrossT;

    auto across = [](int step, int steps) { return (float) step / (float) steps; };

    for (auto level = 0; level < 2; ++level)
        for (auto t = 0; t <= stepsT; ++t)
            for (auto s = 0; s <= stepsS; ++s)
                form.addPoint(
                    shape(across(s, stepsS), across(t, stepsT), (float) level));

    auto lengthS =
        distanceBetween(shape(0.f, 0.5f, 1.f), shape(1.f, 0.5f, 1.f));
    auto lengthT =
        distanceBetween(shape(0.5f, 0.f, 1.f), shape(0.5f, 1.f, 1.f));
    auto thickness =
        distanceBetween(shape(0.5f, 1.f, 0.f), shape(0.5f, 1.f, 1.f));

    auto pointAt = [&](int s, int t, int level)
    { return (level * (stepsT + 1) + t) * (stepsS + 1) + s; };

    auto faceCorner = [&](int s, int t, int level)
    {
        return SolidForm::Corner {
            pointAt(s, t, level),
            {across(s, stepsS) * lengthS, across(t, stepsT) * lengthT}};
    };

    for (auto t = 0; t < stepsT; ++t)
        for (auto s = 0; s < stepsS; ++s)
        {
            auto middle = across(t, stepsT);
            auto along = shape(across(s + 1, stepsS), middle, 1.f)
                         - shape(across(s, stepsS), middle, 1.f);

            form.addFace({faceCorner(s, t, 1),
                          faceCorner(s, t + 1, 1),
                          faceCorner(s + 1, t + 1, 1),
                          faceCorner(s + 1, t, 1)},
                         along,
                         detail.face);
            form.addFace({faceCorner(s, t, 0),
                          faceCorner(s + 1, t, 0),
                          faceCorner(s + 1, t + 1, 0),
                          faceCorner(s, t + 1, 0)},
                         along,
                         detail.face);
        }

    auto addEdge = [&](int fromS, int fromT, int toS, int toT, bool isOutward)
    {
        auto start =
            across(fromS, stepsS) * lengthS + across(fromT, stepsT) * lengthT;
        auto end = across(toS, stepsS) * lengthS + across(toT, stepsT) * lengthT;
        auto along = shape(across(toS, stepsS), across(toT, stepsT), 1.f)
                     - shape(across(fromS, stepsS), across(fromT, stepsT), 1.f);

        auto corners = Vector<SolidForm::Corner> {
            {pointAt(fromS, fromT, 0), {start, 0.f}},
            {pointAt(toS, toT, 0), {end, 0.f}},
            {pointAt(toS, toT, 1), {end, thickness}},
            {pointAt(fromS, fromT, 1), {start, thickness}}};

        if (!isOutward)
            std::reverse(corners.begin(), corners.end());

        form.addFace(corners, along, detail.edge);
    };

    for (auto s = 0; s < stepsS; ++s)
    {
        addEdge(s, 0, s + 1, 0, false);
        addEdge(s, stepsT, s + 1, stepsT, true);
    }

    for (auto t = 0; t < stepsT; ++t)
    {
        addEdge(0, t, 0, t + 1, true);
        addEdge(stepsS, t, stepsS, t + 1, false);
    }

    form.appendTo(mesh);
}

void splitLongEdges(MeshData& mesh, float longest)
{
    using Edge = std::pair<std::uint32_t, std::uint32_t>;

    auto middles = std::map<Edge, std::uint32_t> {};
    auto waiting = mesh.indices;
    auto finished = Vector<std::uint32_t> {};

    auto lengthOf = [&](std::uint32_t a, std::uint32_t b)
    {
        return distanceBetween(mesh.vertices[(int) a].position,
                               mesh.vertices[(int) b].position);
    };

    auto middleOf = [&](std::uint32_t a, std::uint32_t b)
    {
        auto [entry, isNew] = middles.try_emplace(Edge {std::minmax(a, b)}, 0u);

        if (isNew)
        {
            const auto from = mesh.vertices[(int) a];
            const auto to = mesh.vertices[(int) b];
            auto vertex = from;
            vertex.position = (from.position + to.position) * 0.5f;
            vertex.normal = normalize(from.normal + to.normal);
            vertex.surface = (from.surface + to.surface) * 0.5f;
            vertex.tone = (from.tone + to.tone) * 0.5f;

            auto marks = from.markDirection + to.markDirection;
            vertex.markDirection =
                normalize(marks - vertex.normal * dot(marks, vertex.normal));
            entry->second = mesh.addVertex(vertex);
        }

        return entry->second;
    };

    while (!waiting.empty())
    {
        auto next = Vector<std::uint32_t> {};

        for (auto index = 0; index < waiting.size(); index += 3)
        {
            auto a = waiting[index];
            auto b = waiting[index + 1];
            auto c = waiting[index + 2];

            // Turned so that the longest edge comes first, or slivers would breed.
            if (lengthOf(b, c) >= lengthOf(a, b) && lengthOf(b, c) >= lengthOf(c, a))
                std::tie(a, b, c) = std::tuple {b, c, a};
            else if (lengthOf(c, a) >= lengthOf(a, b))
                std::tie(a, b, c) = std::tuple {c, a, b};

            if (lengthOf(a, b) <= longest)
            {
                finished.add({a, b, c});
                continue;
            }

            auto middle = middleOf(a, b);
            next.add({a, middle, c, middle, b, c});
        }

        waiting = next;
    }

    mesh.indices = finished;
}

float planNoise(const Vec2& place)
{
    auto valueAt = [](float x, float y)
    {
        auto bits = (std::uint32_t) (int) x * 73856093u
                    ^ (std::uint32_t) (int) y * 19349663u;
        bits ^= bits >> 13;
        bits *= 0x5bd1e995u;
        bits ^= bits >> 15;
        return (float) (bits & 0xffffu) / 32767.5f - 1.f;
    };

    auto x = std::floor(place.x);
    auto y = std::floor(place.y);
    auto eased = [](float amount) { return amount * amount * (3.f - 2.f * amount); };
    auto partX = eased(place.x - x);
    auto partY = eased(place.y - y);

    return std::lerp(
        std::lerp(valueAt(x, y), valueAt(x + 1.f, y), partX),
        std::lerp(valueAt(x, y + 1.f), valueAt(x + 1.f, y + 1.f), partX),
        partY);
}

void addDrawnPolygon(MeshData& mesh,
                     const Frame& frame,
                     const Plan& convexPlan,
                     const DrawingStyle& style)
{
    if (convexPlan.size() < 3 || std::abs(signedArea(convexPlan)) < 1.e-7f)
        return;

    auto marks = normalize(style.marks);
    auto toWorld = [&](const Vec2& point)
    { return frame.pointToWorld({point.x, 0.f, point.y}); };

    auto plane = SurfacePlane {};
    plane.origin = toWorld(style.surfaceOrigin);
    plane.u = frame.directionToWorld({marks.x, 0.f, marks.y});
    plane.v = cross(frame.up, plane.u);

    auto corners = Vector<Vec3> {};

    for (const auto& point: convexPlan)
        corners.add(toWorld(point));

    // The plan's y runs toward the viewer, so from above it turns the other way.
    if (signedArea(convexPlan) > 0.f)
        std::reverse(corners.begin(), corners.end());

    addPolygon(mesh, corners, plane, style.surface);
}

Vector<Plan> ribbon(const Plan& line, float startWidth, float endWidth)
{
    auto result = Vector<Plan> {};
    auto last = line.size() - 1;

    auto sidewaysAt = [&](int index)
    {
        auto along = normalize(line[std::min(index + 1, last)]
                               - line[std::max(index - 1, 0)]);
        auto width =
            startWidth + (endWidth - startWidth) * (float) index / (float) last;
        return Vec2 {-along.y, along.x} * (width * 0.5f);
    };

    for (auto index = 0; index < last; ++index)
    {
        auto before = sidewaysAt(index);
        auto after = sidewaysAt(index + 1);
        result.add(Plan {line[index] - before,
                         line[index + 1] - after,
                         line[index + 1] + after,
                         line[index] + before});
    }

    return result;
}

Vector<Plan> innerBorder(const Plan& outline, float width)
{
    auto result = Vector<Plan> {};
    auto inner = insetPlan(outline, width);

    for (auto index = 0; index < outline.size(); ++index)
    {
        auto next = (index + 1) % outline.size();
        result.add(Plan {outline[index], outline[next], inner[next], inner[index]});
    }

    return result;
}

void addDrawnPieces(MeshData& mesh,
                    const Frame& frame,
                    const Vector<Plan>& pieces,
                    const DrawingStyle& style)
{
    for (const auto& piece: pieces)
        addDrawnPolygon(mesh, frame, piece, style);
}
} // namespace MissingFigure
