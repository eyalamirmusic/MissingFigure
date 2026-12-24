#include "SurfaceLizard.h"

#include <Traversal/Turn.h>

#include <algorithm>
#include <cmath>
#include <functional>
#include <limits>

namespace MissingFigure
{
namespace
{
// Ahead of the middle of the body, in the library's units.
constexpr auto snoutAhead = 1.37f;
constexpr auto tailAhead = -1.86f;

constexpr Vec2 limbPlaces[] = {
    {-0.47f, 0.62f}, {0.47f, 0.62f}, {-0.50f, -0.45f}, {0.50f, -0.45f}};

// Slower than this towards an edge counts as along it.
constexpr auto alongside = 1.e-4f;

// More joins than a body ever lies across.
constexpr auto mostLegs = 64;

// In a corner between two patches the side of each may lead into the other for ever.
// Where several patches meet, a few legs without length are in order.
constexpr auto mostIdleLegs = 8;
constexpr auto leastProgress = 1.e-6f;

struct Way
{
    const PatchEdge* edge = nullptr;
    const Portal* portal = nullptr;
    float distance = std::numeric_limits<float>::max();
    float along = 0.f;
};

Way wayTo(const PatchEdge& edge, float reach, const Vec2& from, const Vec2& wish)
{
    auto place = from + wish * reach;
    auto along = std::clamp(dot(place - edge.from, edge.tangent), 0.f, edge.length);
    return {&edge, edge.portalAt(along), reach, along};
}

// Where a straight line leaves the patch.
Way wayOut(const SurfacePatch& patch, const Vec2& from, const Vec2& wish)
{
    auto first = Way {};

    for (auto index = 0; index < patch.edgeCount(-1); ++index)
    {
        const auto& edge = patch.edges[index];
        auto leaving = dot(wish, edge.outward);

        if (leaving <= alongside)
            continue;

        auto reach = std::max(dot(edge.from - from, edge.outward) / leaving, 0.f);

        if (reach < first.distance)
            first = wayTo(edge, reach, from, wish);
    }

    return first;
}

// The same, or where it goes over onto something standing on the patch. What cannot
// be climbed there is not in the way.
Way wayOn(const SurfacePatch& patch, const Vec2& from, const Vec2& wish)
{
    auto first = wayOut(patch, from, wish);

    for (auto blocker = 0; blocker < patch.blockerCount(); ++blocker)
    {
        auto inside = patch.insideBlocker(blocker, from, wish);

        if (inside.length() <= 0.f || inside.start < 0.f)
            continue;

        auto entry = Way {};
        auto start = patch.firstEdge(blocker);

        for (auto index = start; index < start + patch.edgeCount(blocker); ++index)
        {
            const auto& edge = patch.edges[index];
            auto entering = dot(wish, edge.outward);

            if (entering <= alongside)
                continue;

            auto reach =
                std::max(dot(edge.from - from, edge.outward) / entering, 0.f);

            if (entry.edge == nullptr || reach > entry.distance)
                entry = wayTo(edge, reach, from, wish);
        }

        if (entry.portal != nullptr && entry.distance < first.distance)
            first = entry;
    }

    return first;
}
} // namespace

// Walls do not stop it: past the side of a patch it goes on beside the patch, as if
// that were wider, and folds and curves along with it. So what lies there keeps its
// shape and moves as smoothly as the rest.
struct SurfaceLizard::Ground::Reach
{
    Reach(const SurfaceNetwork& networkToUse, const SurfacePoint& from)
        : network(networkToUse)
        , end(from)
    {
    }

    void go(const Vec2& way)
    {
        wish = normalize(way);
        remaining = length(way);

        auto idle = 0;
        auto leftBefore = remaining;

        while (legs < mostLegs && idle < mostIdleLegs && remaining > 0.f)
        {
            ++legs;
            idle = leftBefore - remaining > leastProgress ? 0 : idle + 1;
            leftBefore = remaining;
            const auto& patch = network.patch(end.patch);
            auto ahead = wayOn(patch, end.position, wish);
            auto reach = std::min(ahead.distance, remaining);
            end.position += wish * reach;
            remaining -= reach;

            if (remaining <= 0.f)
                return;

            if (ahead.portal != nullptr)
                enter(ahead);
            else if (!followSide(patch, *ahead.edge))
                break;
        }

        beyond += wish * std::max(remaining, 0.f);
    }

    // Along the edge, noting how far beside it.
    bool followSide(const SurfacePatch& patch, const PatchEdge& edge)
    {
        auto speed = dot(wish, edge.tangent);

        if (std::abs(speed) <= alongside)
            return false;

        auto direction = speed > 0.f ? edge.tangent : -edge.tangent;
        speed = std::abs(speed);

        auto ahead = wayOut(patch, end.position, direction);
        auto reach = std::min(ahead.distance, remaining * speed);
        auto spent = std::min(reach / speed, remaining);
        end.position += direction * reach;
        beyond += wish * spent - direction * reach;
        remaining = reach < ahead.distance ? 0.f : remaining - spent;

        if (remaining > 0.f && ahead.portal != nullptr)
            enter(ahead);

        return remaining <= 0.f || ahead.portal != nullptr;
    }

    void enter(const Way& way)
    {
        const auto& portal = *way.portal;
        const auto& entering = network.patch(portal.patch).edges[portal.edge];
        auto along = std::clamp(way.along, portal.start, portal.end);
        auto turn = turnBetween(way.edge->tangent, -entering.tangent);

        end = {portal.patch, entering.pointAt(portal.otherStart - along)};
        wish = normalize(turnedBy(wish, turn));
        beyond = turnedBy(beyond, turn);

        if (portal.mapping != Frame {})
            mapped = portal.mapping * mapped;
    }

    Frame axes() const
    {
        const auto& patch = network.patch(end.patch);
        auto result = patch.axesAt(end.position);
        auto level = patch.axesAt(end.position + beyond);

        if (level.up == result.up)
            return level;

        // Off the end of a curve it goes straight on.
        auto side = patch.axesAt({end.position.x + beyond.x, end.position.y});
        return side.movedTo(side.position + side.forward * beyond.y);
    }

    const SurfaceNetwork& network;
    SurfacePoint end;

    // From there, in the patch's coordinates.
    Vec2 beyond;
    Frame mapped;

    Vec2 wish;
    float remaining = 0.f;
    int legs = 0;
};

SurfaceLizard::Ground::Ground(const SurfaceLizard& ownerToUse,
                              const Steering::Place& placeToUse)
    : owner(ownerToUse)
    , point(placeToUse.point)
{
    auto axes = owner.network->axesAt(point);
    auto inPatch = [&](const Vec3& world)
    { return Vec2 {dot(world, axes.right()), dot(world, axes.forward)}; };

    right = inPatch(placeToUse.frame.right());
    forward = inPatch(placeToUse.frame.forward);
}

SurfaceLizard::Ground::Reach
    SurfaceLizard::Ground::reachTo(const Vec2& offset) const
{
    auto reach = Reach {*owner.network, point};
    reach.go((right * offset.x + forward * offset.y) * owner.size);
    return reach;
}

SurfacePoint SurfaceLizard::Ground::pointAt(const Vec2& offset) const
{
    return reachTo(offset).end;
}

int SurfaceLizard::Ground::legsTo(const Vec2& offset) const
{
    return reachTo(offset).legs;
}

LizardGround SurfaceLizard::Ground::operator()(const Vec2& offset) const
{
    auto reach = reachTo(offset);
    auto axes = reach.axes();
    auto place = axes.position + axes.up * inkHeight;

    // Seen from the side of a mapped join the body is on.
    if (reach.mapped != Frame {})
    {
        auto back = reach.mapped.inverse();
        place = back.pointToWorld(place);
        axes.up = back.directionToWorld(axes.up);
    }

    return {owner.space.pointToLocal(place) / owner.size,
            owner.space.directionToLocal(axes.up)};
}

SurfaceLizard::SurfaceLizard(const SurfaceNetwork& networkToUse,
                             const LizardLook& look)
    : network(&networkToUse)
    , mesh(look)
{
}

void SurfaceLizard::stand(const Steering::Place& place, float metresPerUnit)
{
    size = metresPerUnit;
    space = place.frame;

    auto ground = Ground {*this, place};
    walk.stand(std::cref(ground));
}

void SurfaceLizard::advance(const Steering::Place& place,
                            const Steered& steered,
                            float metresPerUnit,
                            float seconds)
{
    if (steered.travel.mapped != Frame {})
        space = steered.travel.mapped * space;

    if (metresPerUnit != size)
    {
        // Grows about the feet that are down, so they hardly notice.
        auto middle = Vec3 {};
        auto count = 0;

        for (auto limb = 0; limb < lizardLimbCount; ++limb)
            if (walk.isPlanted((LizardLimb) limb))
            {
                middle += walk.foot((LizardLimb) limb).ground.position;
                ++count;
            }

        if (count > 0)
            space.position += space.directionToWorld(middle / (float) count)
                              * (size - metresPerUnit);

        size = metresPerUnit;
    }

    auto ground = Ground {*this, place};
    walk.advance(std::cref(ground),
                 {.distance = steered.along / size,
                  .turn = steered.turn,
                  .seconds = seconds});
}

LizardEmergence SurfaceLizard::emergenceAt(const Steering::Place& place,
                                           const BodyFields& fields) const
{
    if (!fields.flatness)
        return LizardEmergence::uniform(1.f);

    auto result = LizardEmergence {};
    auto ground = Ground {*this, place};
    auto solidAt = [&](const Vec2& offset)
    {
        return std::clamp(1.f - fields.flatnessAt(ground.pointAt(offset)), 0.f, 1.f);
    };

    for (auto station = 0; station < LizardEmergence::stationCount; ++station)
    {
        auto along = (float) station / (float) (LizardEmergence::stationCount - 1);
        result.stations[station] =
            solidAt({0.f, snoutAhead + (tailAhead - snoutAhead) * along});
    }

    for (auto limb = 0; limb < lizardLimbCount; ++limb)
        result.limbs[limb] = solidAt(limbPlaces[limb]);

    return result;
}

const MeshData& SurfaceLizard::bend(const Steering::Place& place,
                                    const BodyFields& fields)
{
    auto ground = Ground {*this, place};
    return mesh.update(
        std::cref(ground), walk, {.emergence = emergenceAt(place, fields)});
}

Frame SurfaceLizard::foot(LizardLimb limb) const
{
    const auto& result = walk.foot(limb);
    auto sole = result.ground.position + result.ground.normal * result.height;
    return Frame::fromUpAndForward(space.pointToWorld(sole * size),
                                   space.directionToWorld(result.ground.normal),
                                   space.directionToWorld(result.heading));
}

int SurfaceLizard::legsTo(const Steering::Place& place, const Vec2& offset) const
{
    return Ground {*this, place}.legsTo(offset);
}

Vec3 SurfaceLizard::plantPosition(const LizardFootPlant& plant) const
{
    return space.pointToWorld(plant.ground.position * size);
}
} // namespace MissingFigure
