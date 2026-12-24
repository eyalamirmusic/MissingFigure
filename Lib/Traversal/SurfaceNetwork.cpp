#include "SurfaceNetwork.h"

#include "Turn.h"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <limits>

namespace MissingFigure
{
namespace
{
constexpr auto skin = SurfacePatch::skin;
constexpr auto unlimited = std::numeric_limits<float>::max();

// Slower than this towards an edge counts as along it.
constexpr auto alongside = 1.e-6f;

// Above any real walk's count of joins and corners; only stops a runaway.
constexpr auto maximumLegs = 100000;

// In a corner between two patches the side of each may lead into the other for ever.
constexpr auto maximumIdleLegs = 16;
constexpr auto leastProgress = 1.e-6f;

struct EdgeHit
{
    bool isWithin(float reach) const { return edge != nullptr && distance <= reach; }
    const Portal* portal() const { return edge->portalAt(along); }

    const PatchEdge* edge = nullptr;
    float distance = unlimited;
    float along = 0.f;
};

EdgeHit firstHit(const SurfacePatch& patch, const Vec2& from, const Vec2& direction)
{
    auto hit = EdgeHit {};

    for (auto i = 0; i < patch.edgeCount(-1); ++i)
    {
        const auto& edge = patch.edges[i];
        auto leaving = dot(direction, edge.outward);

        if (leaving <= alongside)
            continue;

        auto reach = std::max(dot(edge.from - from, edge.outward) / leaving, 0.f);

        if (reach < hit.distance)
            hit = {&edge, reach, 0.f};
    }

    for (auto blocker = 0; blocker < patch.blockerCount(); ++blocker)
    {
        auto inside = patch.insideBlocker(blocker, from, direction);

        // One that starts behind means standing inside: let the walker out.
        if (inside.length() <= 0.f || inside.start < 0.f)
            continue;

        auto entry = EdgeHit {nullptr, 0.f, 0.f};
        auto first = patch.firstEdge(blocker);

        for (auto i = first; i < first + patch.edgeCount(blocker); ++i)
        {
            const auto& edge = patch.edges[i];
            auto entering = dot(direction, edge.outward);

            if (entering <= alongside)
                continue;

            auto reach = dot(edge.from - from, edge.outward) / entering;

            if (entry.edge == nullptr || reach > entry.distance)
                entry = {&edge, reach, 0.f};
        }

        entry.distance = std::max(entry.distance, 0.f);

        if (entry.edge != nullptr && entry.distance < hit.distance)
            hit = entry;
    }

    if (hit.edge != nullptr)
    {
        auto point = from + direction * hit.distance;
        auto along = dot(point - hit.edge->from, hit.edge->tangent);
        hit.along = std::clamp(along, 0.f, hit.edge->length);
    }

    return hit;
}

bool isWallHere(const EdgeHit& hit)
{
    return hit.isWithin(skin) && hit.portal() == nullptr;
}

struct Slide
{
    Vec2 direction;

    // Of the wished speed. 0 when there is no way to go.
    float speed = 0.f;

    // To where the wall ends or opens.
    float room = unlimited;
};

Slide slideAlong(const PatchEdge& edge, const Vec2& from, const Vec2& wish)
{
    auto depth = dot(from - edge.from, edge.outward);
    auto along = dot(from - edge.from, edge.tangent);

    auto isTouching = std::abs(depth) <= skin * 2.f && along >= -skin * 2.f
                      && along <= edge.length + skin * 2.f;

    if (!isTouching || dot(wish, edge.outward) <= alongside
        || edge.portalAt(std::clamp(along, 0.f, edge.length)) != nullptr)
        return {};

    auto speed = dot(wish, edge.tangent);
    auto isForward = speed > 0.f;
    auto slide = Slide {isForward ? edge.tangent : -edge.tangent, std::abs(speed)};

    // An outline's end is the next edge's business.
    if (edge.blocker >= 0)
        slide.room = isForward ? edge.length - along : along;

    for (const auto& portal: edge.portals)
    {
        auto gap = isForward ? portal.start - along : along - portal.end;

        if (gap > 0.f)
            slide.room = std::min(slide.room, gap);
    }

    auto leadsOn = slide.speed > 1.e-4f && slide.room > skin * 0.1f;
    return leadsOn ? slide : Slide {};
}

Slide bestSlide(const SurfacePatch& patch, const Vec2& from, const Vec2& wish)
{
    auto best = Slide {};

    for (const auto& edge: patch.edges)
    {
        auto slide = slideAlong(edge, from, wish);

        if (slide.speed > best.speed
            && !isWallHere(firstHit(patch, from, slide.direction)))
            best = slide;
    }

    return best;
}

Vec2 turnThrough(const PatchEdge& leaving, const PatchEdge& entering)
{
    return turnBetween(leaving.tangent, -entering.tangent);
}

void cutOut(Vector<Interval>& pieces, const Interval& cut)
{
    if (cut.length() <= 0.f)
        return;

    auto kept = Vector<Interval> {};

    for (const auto& piece: pieces)
    {
        auto before = Interval {piece.start, std::min(piece.end, cut.start)};
        auto after = Interval {std::max(piece.start, cut.end), piece.end};

        if (before.length() > 0.f)
            kept.add(before);

        if (after.length() > 0.f)
            kept.add(after);
    }

    pieces = kept;
}

// The stretches of an edge already spoken for.
Vector<Interval> takenFrom(const SurfacePatch& patch, const PatchEdge& edge)
{
    auto taken = Vector<Interval> {};

    for (const auto& portal: edge.portals)
        taken.add({portal.start, portal.end});

    for (auto i = 0; i < patch.blockerCount(); ++i)
        taken.add(patch.insideBlocker(i, edge.from, edge.tangent));

    return taken;
}
} // namespace

int SurfaceNetwork::add(SurfacePatch patch)
{
    assert(find(patch.id) < 0);
    surfaces.add(std::move(patch));
    return surfaces.size() - 1;
}

int SurfaceNetwork::add(const FloorPatch& floor)
{
    return add(SurfacePatch {floor});
}

int SurfaceNetwork::add(const StairPatch& stair)
{
    return add(SurfacePatch {stair});
}

int SurfaceNetwork::add(const CurvedPatch& curve)
{
    return add(SurfacePatch {curve});
}

int SurfaceNetwork::find(std::string_view id) const
{
    return surfaces.getIndexIf([&](const SurfacePatch& patch)
                               { return patch.id == id; });
}

std::optional<SurfaceNetwork::EdgeIndex>
    SurfaceNetwork::find(const EdgeName& name) const
{
    auto index = find(name.patch);

    if (index < 0 || name.blocker < -1
        || name.blocker >= surfaces[index].blockerCount())
        return std::nullopt;

    const auto& surface = surfaces[index];

    if (name.edge < 0 || name.edge >= surface.edgeCount(name.blocker))
        return std::nullopt;

    return EdgeIndex {index, surface.firstEdge(name.blocker) + name.edge};
}

int SurfaceNetwork::joinEdges(EdgeIndex first,
                              EdgeIndex second,
                              const Frame& mapping,
                              float allowed,
                              bool needsSameUp)
{
    auto& patchA = surfaces[first.patch];
    auto& patchB = surfaces[second.patch];
    auto& a = patchA.edges[first.edge];
    auto& b = patchB.edges[second.edge];

    auto worldA = [&](float along)
    { return mapping * patchA.axesAt(a.pointAt(along)); };
    auto worldB = [&](float along) { return patchB.axesAt(b.pointAt(along)); };

    if (patchA.isStraight(a) != patchB.isStraight(b))
        return 0;

    // Where on b the start of a is.
    auto otherStart = b.length;

    if (patchA.isStraight(a))
    {
        auto origin = worldB(0.f).position;
        auto direction = normalize(worldB(b.length).position - origin);
        otherStart = dot(worldA(0.f).position - origin, direction);
        auto otherEnd = dot(worldA(a.length).position - origin, direction);

        // Neighbours run round their shared edge opposite ways.
        if (otherStart - otherEnd < a.length - allowed)
            return 0;
    }
    else if (std::abs(a.length - b.length) > allowed)
        return 0;

    auto shared = Interval {std::max(0.f, otherStart - b.length),
                            std::min(a.length, otherStart)};
    auto shortest = std::max(allowed * 2.f, skin * 4.f);

    if (shared.length() < shortest)
        return 0;

    for (auto i = 0; i <= 4; ++i)
    {
        auto along = shared.start + shared.length() * (float) i * 0.25f;
        auto frameA = worldA(along);
        auto frameB = worldB(otherStart - along);

        if (distance(frameA.position, frameB.position) > allowed)
            return 0;

        if (needsSameUp && dot(frameA.up, frameB.up) < 0.996f)
            return 0;
    }

    auto pieces = Vector<Interval> {shared};

    for (const auto& taken: takenFrom(patchA, a))
        cutOut(pieces, taken);

    for (const auto& taken: takenFrom(patchB, b))
        cutOut(pieces, {otherStart - taken.end, otherStart - taken.start});

    auto made = 0;

    for (const auto& piece: pieces)
    {
        if (piece.length() < shortest)
            continue;

        a.portals.add({piece.start,
                       piece.end,
                       second.patch,
                       second.edge,
                       otherStart,
                       mapping});
        b.portals.add({otherStart - piece.end,
                       otherStart - piece.start,
                       first.patch,
                       first.edge,
                       otherStart,
                       mapping.inverse()});
        ++made;
    }

    return made;
}

bool SurfaceNetwork::join(const EdgeName& first,
                          const EdgeName& second,
                          const Frame& mapping,
                          float allowed)
{
    auto a = find(first);
    auto b = find(second);

    return a && b
           && joinEdges(*a, *b, mapping.orthonormalized(), allowed, false) > 0;
}

int SurfaceNetwork::joinMatchingEdges(float allowed)
{
    auto made = 0;
    auto all = Vector<EdgeIndex> {};

    for (auto patch = 0; patch < surfaces.size(); ++patch)
        for (auto edge = 0; edge < surfaces[patch].edges.size(); ++edge)
            all.add({patch, edge});

    for (auto i = 0; i < all.size(); ++i)
    {
        for (auto j = i + 1; j < all.size(); ++j)
        {
            auto a = all[i];
            auto b = all[j];
            auto aIsOutline = surfaces[a.patch].edges[a.edge].blocker < 0;
            auto bIsOutline = surfaces[b.patch].edges[b.edge].blocker < 0;

            // A curve may close on itself, but a blocker leads only to others.
            auto canMeet = a.patch == b.patch ? aIsOutline && bIsOutline
                                              : aIsOutline || bIsOutline;

            if (canMeet)
                made += joinEdges(a, b, {}, allowed, true);
        }
    }

    return made;
}

Frame SurfaceNetwork::axesAt(const SurfacePoint& point) const
{
    return surfaces[point.patch].axesAt(point.position);
}

Vec3 SurfaceNetwork::treadPointAt(const SurfacePoint& point) const
{
    return surfaces[point.patch].treadPointAt(point.position);
}

std::optional<SurfacePoint> SurfaceNetwork::closestTo(const Frame& world,
                                                      float within) const
{
    auto best = std::optional<SurfacePoint> {};
    auto bestDistance = within;

    for (auto i = 0; i < surfaces.size(); ++i)
    {
        auto point = SurfacePoint {i, surfaces[i].closestTo(world.position)};
        auto axes = axesAt(point);
        auto away = distance(axes.position, world.position);

        if (away <= bestDistance && dot(axes.up, world.up) > 0.7f)
        {
            best = point;
            bestDistance = away;
        }
    }

    return best;
}

Travel SurfaceNetwork::walk(const SurfacePoint& from,
                            const Vec2& direction,
                            float distance) const
{
    auto travel = Travel {};
    travel.end = from;

    auto& position = travel.end.position;
    auto wish = normalize(direction);
    auto remaining = lengthSquared(wish) > 0.f ? distance : 0.f;

    auto idle = 0;
    auto leftBefore = remaining;

    for (auto leg = 0;
         leg < maximumLegs && idle < maximumIdleLegs && remaining > 0.f;
         ++leg)
    {
        idle = leftBefore - remaining > leastProgress ? 0 : idle + 1;
        leftBefore = remaining;

        const auto& patch = surfaces[travel.end.patch];
        auto path = Slide {wish, 1.f};
        auto hit = firstHit(patch, position, wish);

        if (isWallHere(hit))
        {
            travel.touchedWall = true;
            path = bestSlide(patch, position, wish);

            if (path.speed == 0.f)
                break;

            hit = firstHit(patch, position, path.direction);
        }

        auto asked = remaining * path.speed;
        auto reach = std::min({asked, hit.distance, path.room});

        position += path.direction * reach;
        travel.distance += reach;
        remaining = reach == asked ? 0.f : remaining - reach / path.speed;

        if (remaining <= 0.f || !hit.isWithin(reach))
            continue;

        if (auto* portal = hit.portal())
        {
            const auto& entering = surfaces[portal->patch].edges[portal->edge];
            auto along = std::clamp(hit.along, portal->start, portal->end);
            auto turn = turnThrough(*hit.edge, entering);

            travel.end = {portal->patch,
                          entering.pointAt(portal->otherStart - along)};
            travel.turned = normalize(turnedBy(travel.turned, turn));
            wish = normalize(turnedBy(wish, turn));

            if (portal->mapping != Frame {})
                travel.mapped = portal->mapping * travel.mapped;
        }
    }

    position = surfaces[travel.end.patch].clampedInside(position);

    auto start = axesAt(from);
    auto end = axesAt(travel.end);
    auto forward = turnedBy({0.f, 1.f}, travel.turned);

    end.forward = end.right() * forward.x + end.forward * forward.y;
    travel.carried = end * start.inverse();

    return travel;
}

std::optional<Crossing> SurfaceNetwork::cross(const SurfacePoint& from,
                                              const SurfacePoint& to) const
{
    auto best = std::optional<Crossing> {};

    for (const auto& leaving: surfaces[from.patch].edges)
    {
        for (const auto& portal: leaving.portals)
        {
            if (portal.patch != to.patch)
                continue;

            const auto& entering = surfaces[portal.patch].edges[portal.edge];

            // Both points as distances along the shared edge and away from it.
            auto start = from.position - leaving.from;
            auto end = to.position - entering.from;
            auto startAlong = dot(start, leaving.tangent);
            auto endAlong = portal.otherStart - dot(end, entering.tangent);
            auto startAway = std::max(-dot(start, leaving.outward), 0.f);
            auto endAway = std::max(-dot(end, entering.outward), 0.f);
            auto away = startAway + endAway;
            auto share = away > 0.f ? startAway / away : 0.5f;

            auto along = std::clamp(startAlong + (endAlong - startAlong) * share,
                                    portal.start,
                                    portal.end);

            auto crossing = Crossing {};
            crossing.leaving = {from.patch, leaving.pointAt(along)};
            crossing.entering = {to.patch,
                                 entering.pointAt(portal.otherStart - along)};
            crossing.turned = turnThrough(leaving, entering);
            crossing.distance = distance(from.position, crossing.leaving.position)
                                + distance(crossing.entering.position, to.position);

            if (!best || crossing.distance < best->distance)
                best = crossing;
        }
    }

    return best;
}
} // namespace MissingFigure
