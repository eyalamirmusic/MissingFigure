#include "Steering.h"

#include <Figures/Curves.h>
#include <Traversal/Turn.h>

#include <algorithm>
#include <cassert>
#include <cmath>

namespace MissingFigure
{
namespace
{
// Asked for a way this far off its heading, a crawling animal backs up, and goes on
// doing so until the way is well to its side.
const auto backsBeyond = std::cos(radians(130.f));
const auto turnsWithin = std::cos(radians(95.f));
constexpr auto crawlsAbove = 0.4f;

// Backing is slower and more careful.
constexpr auto backingShare = 0.7f;

Vec2 inPatch(const Frame& axes, const Vec3& world)
{
    return {dot(world, axes.right()), dot(world, axes.forward)};
}
} // namespace

Handling Handling::person()
{
    return {};
}

Handling Handling::lizard(float metresPerUnit)
{
    return {.speed = 2.1f * metresPerUnit,
            .acceleration = 9.f * metresPerUnit,
            .turnSpeed = 3.f,
            .crawl = 1.f};
}

Handling Handling::between(const Handling& from, const Handling& to, float amount)
{
    return {.speed = mix(from.speed, to.speed, amount),
            .acceleration = mix(from.acceleration, to.acceleration, amount),
            .turnSpeed = mix(from.turnSpeed, to.turnSpeed, amount),
            .crawl = mix(from.crawl, to.crawl, amount)};
}

Steering::Steering(const SurfaceNetwork& networkToUse, const WalkerPose& start)
    : surfaces(&networkToUse)
    , walking(networkToUse)
{
    [[maybe_unused]] auto isPlaced = walking.place(start);
    assert(isPlaced);
}

Steered Steering::step(const Vec3& wish, const Handling& handling, float seconds)
{
    auto before = walking.frame();
    auto asked = std::min(1.f, length(wish));
    auto way = asked > 0.f ? normalize(wish) : before.forward;
    auto ahead = dot(way, before.forward);

    if (asked > 0.f)
        isBacking = handling.crawl > crawlsAbove
                    && ahead < (isBacking ? turnsWithin : backsBeyond);

    if (asked > 0.f)
    {
        // Turns without going anywhere.
        walking.turnSpeed = handling.turnSpeed;
        walking.advance(isBacking ? -way : way, 0.f, seconds);
    }

    auto turned = walking.frame();
    auto facing = turned.forward * (isBacking ? -1.f : 1.f);
    auto towards = std::max(0.f, dot(facing, way));
    auto pace = handling.speed * asked;
    auto crawled = facing * (pace * towards * (isBacking ? backingShare : 1.f));
    auto wanted = lerp(way * pace, crawled, handling.crawl);

    // An animal low on its feet does not slide sideways as it turns.
    auto along = turned.forward * dot(velocity, turned.forward);
    velocity = lerp(velocity, along, handling.crawl);

    auto change = wanted - velocity;
    auto most = handling.acceleration * seconds;
    auto size = length(change);
    velocity = size <= most ? wanted : velocity + change * (most / size);

    auto speed = length(velocity);
    last = {};
    last.travel.end = walking.surfacePoint();
    last.turn = std::atan2(dot(cross(before.forward, turned.forward), before.up),
                           dot(before.forward, turned.forward));

    if (speed > 0.f)
    {
        // So slow a turn is none.
        walking.turnSpeed = 1.e-9f;
        last.travel = walking.advance(velocity / speed, speed, seconds);
    }

    auto gone = last.travel.carried.directionToWorld(velocity);
    auto axes = surfaces->axesAt(walking.surfacePoint());

    if (last.travel.distance > 0.f)
    {
        last.along = last.travel.distance
                     * std::clamp(dot(velocity / speed, turned.forward), -1.f, 1.f);
        wayBack = normalize(inPatch(axes, gone)) * -1.f;
    }

    velocity = gone;
    return last;
}

bool Steering::retreat()
{
    auto before = walking.pose();

    if (!walking.returnToSafePose() || walking.pose() == before)
        return false;

    stop();
    return true;
}

void Steering::stop()
{
    velocity = {};
    isBacking = false;
    last = {};
}

bool Steering::comeDown(const Frame& where)
{
    if (!walking.placeNear(where))
        return false;

    stop();
    return true;
}

Steering::Place Steering::placeAt(float blend) const
{
    auto left = 1.f - std::clamp(blend, 0.f, 1.f);

    if (left <= 0.f || isStill())
        return here();

    auto now = walking.frame();
    auto back =
        surfaces->walk(walking.surfacePoint(), wayBack, last.travel.distance * left);
    auto heading = inPatch(surfaces->axesAt(walking.surfacePoint()), now.forward);
    heading = turnedBy(turnedBy(heading, turnOf(-last.turn * left)), back.turned);

    // Through a mapped join the way back leads out of the world the player is in.
    if (back.mapped != Frame {})
        return here();

    auto axes = surfaces->axesAt(back.end);
    return {back.end,
            {axes.position,
             axes.up,
             normalize(axes.right() * heading.x + axes.forward * heading.y)}};
}
} // namespace MissingFigure
