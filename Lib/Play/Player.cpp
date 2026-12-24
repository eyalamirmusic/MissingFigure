#include "Player.h"

#include "PersonalSpace.h"

#include <cassert>

namespace MissingFigure
{
namespace
{
constexpr auto samePlace = 0.02f;
} // namespace

Player::Player(const SurfaceNetwork& networkToUse,
               const WalkingPaces& pacesToUse,
               const WalkerPose& start,
               const FigureLook& look)
    : network(&networkToUse)
    , paces(&pacesToUse)
    , walking(networkToUse)
    , body(look)
{
    walking.turnSpeed = 7.f;

    [[maybe_unused]] auto isPlaced = walking.place(start);
    assert(isPlaced);

    body.placeAt(walking.frame(), footing());
}

Footing Player::footing() const
{
    return {*network, walking.surfacePoint(), walking.frame()};
}

Vec3 Player::roundOthers(const Vec3& heading, const Vector<Frame>& others) const
{
    return wayRoundOthers(walking.frame(), heading, others);
}

Travel Player::step(const Vec3& wish, const Vector<Vec3>& others, float seconds)
{
    auto standing = Vector<Frame> {};

    for (const auto& other: others)
        standing.add({other, {}, {}});

    return step(wish, standing, seconds);
}

Travel Player::step(const Vec3& wish, const Vector<Frame>& others, float seconds)
{
    auto wanted =
        roundOthers(wish * paces->on(walking.surfacePoint().patch), others);
    auto change = wanted - velocity;
    auto most = acceleration * seconds;
    auto size = length(change);

    velocity = size <= most ? wanted : velocity + change * (most / size);

    // Late in slowing down there may be more left than there is room for.
    velocity = roundOthers(velocity, others);

    auto speed = length(velocity);
    auto travel = Travel {};
    travel.end = walking.surfacePoint();

    // Standing still is left exactly as it is.
    if (speed > 0.f)
        travel = walking.advance(velocity / speed, speed, seconds);

    velocity = travel.carried.directionToWorld(velocity);

    if (travel.mapped != Frame {})
        body.carry(travel.mapped);

    body.advance(walking.frame(), seconds, footing());
    return travel;
}

bool Player::hasGround(const Frame& before) const
{
    return network->closestTo(before, samePlace).has_value();
}

void Player::findGround(const Frame& before)
{
    [[maybe_unused]] auto isPlaced = walking.placeNear(before, samePlace);
    assert(isPlaced);
}

bool Player::comeDown(const Frame& where)
{
    if (!walking.placeNear(where))
        return false;

    standStill();
    return true;
}

void Player::standStill()
{
    velocity = {};
    body.placeAt(walking.frame(), footing());
}

bool Player::retreat()
{
    auto before = walking.pose();

    if (!walking.returnToSafePose() || walking.pose() == before)
        return false;

    velocity = {};
    body.placeAt(walking.frame(), footing());
    return true;
}
} // namespace MissingFigure
