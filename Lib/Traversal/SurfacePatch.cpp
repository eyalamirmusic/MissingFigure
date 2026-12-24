#include "SurfacePatch.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace MissingFigure
{
namespace
{
float signedArea(const Vector<Vec2>& corners)
{
    auto area = 0.f;

    for (auto i = 0; i < corners.size(); ++i)
    {
        const auto& a = corners[i];
        const auto& b = corners[(i + 1) % corners.size()];
        area += a.x * b.y - a.y * b.x;
    }

    return area * 0.5f;
}

// With y from 0, unlike FloorPatch::rectangle.
Vector<Vec2> stripCorners(float width, float length)
{
    auto side = width * 0.5f;
    return {{-side, 0.f}, {side, 0.f}, {side, length}, {-side, length}};
}
} // namespace

Blocker Blocker::box(const Vec2& centre, const Vec2& size)
{
    auto half = size * 0.5f;

    return {{{centre.x - half.x, centre.y - half.y},
             {centre.x + half.x, centre.y - half.y},
             {centre.x + half.x, centre.y + half.y},
             {centre.x - half.x, centre.y + half.y}}};
}

Vector<Vec2> FloorPatch::rectangle(float width, float depth)
{
    return Blocker::box({}, {width, depth}).corners;
}

float StairPatch::slopeLength() const
{
    return std::hypot(stair.totalRun(), stair.totalRise());
}

StairPatch StairPatch::throughRisers(const std::string& newId) const
{
    auto result = *this;
    result.id = newId;
    result.foot = {foot.pointAlong(0.f, stair.totalRise(), stair.totalRun()),
                   -foot.forward,
                   -foot.up};
    result.stair.run = stair.rise;
    result.stair.rise = stair.run;

    // The slope is walked from its other end, so right becomes left.
    for (auto& blocker: result.blockers)
        for (auto& corner: blocker.corners)
            corner = {-corner.x, slopeLength() - corner.y};

    return result;
}

float CurvedPatch::arcLength() const
{
    return radius * std::abs(angle);
}

const Portal* PatchEdge::portalAt(float along) const
{
    for (const auto& portal: portals)
        if (along >= portal.start - SurfacePatch::skin
            && along <= portal.end + SurfacePatch::skin)
            return &portal;

    return nullptr;
}

SurfacePatch::SurfacePatch(const FloorPatch& floor)
    : id(floor.id)
    , transitional(floor.transitional)
    , frame(floor.frame.orthonormalized())
    , levelPerSlope(std::cos(floor.slope))
    , risePerSlope(std::sin(floor.slope))
{
    addEdges(floor.corners, floor.blockers);
}

SurfacePatch::SurfacePatch(const StairPatch& stair)
    : id(stair.id)
    , transitional(stair.transitional)
    , frame(stair.foot.orthonormalized())
    , levelPerSlope(stair.stair.totalRun() / stair.slopeLength())
    , risePerSlope(stair.stair.totalRise() / stair.slopeLength())
    , stepRun(stair.stair.run)
    , stepRise(stair.stair.rise)
    , stepCount(stair.stair.stepCount)
{
    addEdges(stripCorners(stair.stair.width, stair.slopeLength()), stair.blockers);
}

SurfacePatch::SurfacePatch(const CurvedPatch& curve)
    : id(curve.id)
    , transitional(curve.transitional)
    , frame(curve.start.orthonormalized())
    , curvature(std::copysign(1.f / curve.radius, curve.angle))
{
    addEdges(stripCorners(curve.width, curve.arcLength()), curve.blockers);
}

void SurfacePatch::addEdges(const Vector<Vec2>& corners,
                            const Vector<Blocker>& blockers)
{
    addLoop(corners, -1);

    for (auto i = 0; i < blockers.size(); ++i)
    {
        firstEdgeOfBlocker.add(edges.size());
        addLoop(blockers[i].corners, i);
    }

    firstEdgeOfBlocker.add(edges.size());
}

void SurfacePatch::addLoop(const Vector<Vec2>& corners, int blocker)
{
    // Corners keep their order, so that edge i starts at corner i or ends there.
    auto isCounterClockwise = signedArea(corners) > 0.f;
    auto isOutline = blocker < 0;

    for (auto i = 0; i < corners.size(); ++i)
    {
        auto from = corners[i];
        auto to = corners[(i + 1) % corners.size()];

        if (isCounterClockwise != isOutline)
            std::swap(from, to);

        auto edge = PatchEdge {};
        edge.from = from;
        edge.length = distance(from, to);
        edge.tangent = normalize(to - from);
        edge.outward = {edge.tangent.y, -edge.tangent.x};
        edge.blocker = blocker;
        edges.add(edge);
    }
}

int SurfacePatch::firstEdge(int blocker) const
{
    return blocker < 0 ? 0 : firstEdgeOfBlocker[blocker];
}

int SurfacePatch::edgeCount(int blocker) const
{
    return firstEdgeOfBlocker[blocker + 1] - firstEdge(blocker);
}

Frame SurfacePatch::axesAt(const Vec2& position) const
{
    if (curvature == 0.f)
        return frame.movedTo(frame.pointAlong(
            position.x, position.y * risePerSlope, position.y * levelPerSlope));

    auto angle = position.y * curvature;
    auto sine = std::sin(angle);
    auto cosine = std::cos(angle);
    auto halfSine = std::sin(angle * 0.5f);

    return {frame.pointAlong(
                position.x, 2.f * halfSine * halfSine / curvature, sine / curvature),
            frame.up * cosine - frame.forward * sine,
            frame.forward * cosine + frame.up * sine};
}

Vec3 SurfacePatch::treadPointAt(const Vec2& position) const
{
    if (stepCount == 0)
        return axesAt(position).position;

    // The foot and the top edge belong to the first and last steps.
    auto level = position.y * levelPerSlope;
    auto step = std::clamp((int) std::floor(level / stepRun), 0, stepCount - 1);

    return frame.pointAlong(position.x, stepRise * (float) (step + 1), level);
}

Vec2 SurfacePatch::closestTo(const Vec3& world) const
{
    auto offset = world - frame.position;
    auto along = dot(offset, frame.right());
    auto level = dot(offset, frame.forward);
    auto height = dot(offset, frame.up);

    if (curvature == 0.f)
        return clampedInside({along, level * levelPerSlope + height * risePerSlope});

    // The angle about the axis, kept near the middle of the sweep.
    auto side = std::copysign(1.f, curvature);
    auto radius = std::abs(1.f / curvature);
    auto middle = edges[(int) EndEdge].from.y * 0.5f / radius;
    auto angle = std::atan2(level, radius - height * side);

    angle += twoPi * std::round((middle - angle) / twoPi);

    return clampedInside({along, angle * radius});
}

bool SurfacePatch::isInside(const Vec2& position, float allowed) const
{
    for (auto i = 0; i < edgeCount(-1); ++i)
        if (dot(position - edges[i].from, edges[i].outward) > allowed)
            return false;

    return true;
}

Vec2 SurfacePatch::clampedInside(const Vec2& position) const
{
    if (isInside(position, 0.f))
        return position;

    auto best = position;
    auto bestDistance = std::numeric_limits<float>::max();

    for (auto i = 0; i < edgeCount(-1); ++i)
    {
        const auto& edge = edges[i];
        auto along = dot(position - edge.from, edge.tangent);
        auto candidate = edge.pointAt(std::clamp(along, 0.f, edge.length));
        auto candidateDistance = distance(candidate, position);

        if (candidateDistance < bestDistance)
        {
            best = candidate;
            bestDistance = candidateDistance;
        }
    }

    return best;
}

Interval SurfacePatch::insideBlocker(int blocker,
                                     const Vec2& from,
                                     const Vec2& direction) const
{
    auto inside = Interval {-std::numeric_limits<float>::max(),
                            std::numeric_limits<float>::max()};

    auto first = firstEdge(blocker);

    for (auto i = first; i < first + edgeCount(blocker); ++i)
    {
        const auto& edge = edges[i];
        auto depth = dot(from - edge.from, edge.outward) - skin;
        auto entering = dot(direction, edge.outward);

        if (std::abs(entering) < 1.e-6f)
        {
            if (depth <= 0.f)
                return {};
        }
        else if (entering > 0.f)
            inside.start = std::max(inside.start, -depth / entering);
        else
            inside.end = std::min(inside.end, -depth / entering);
    }

    return inside.end > inside.start ? inside : Interval {};
}

bool SurfacePatch::isStraight(const PatchEdge& edge) const
{
    return curvature == 0.f || std::abs(edge.tangent.y) < 1.e-4f;
}
} // namespace MissingFigure
