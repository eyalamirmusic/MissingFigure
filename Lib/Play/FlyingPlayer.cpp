#include "FlyingPlayer.h"

#include <Figures/Curves.h>

#include <algorithm>
#include <cmath>
#include <utility>

namespace MissingFigure
{
namespace
{
// Over this much of the way to a take-off the arms rise, to this much of a bird.
constexpr auto runUp = 2.5f;
constexpr auto runUpForm = 0.24f;

// The line is as good as walked over.
constexpr auto reach = 0.45f;
constexpr auto sameHeight = 0.5f;

// For the whole change, at its quickest and on the way down.
constexpr auto changeSeconds = 1.5f;
constexpr auto landingSeconds = 2.4f;

// What is left to fold on the ground.
constexpr auto touchdownForm = 0.16f;

// A stick moved by less than this is still held.
constexpr auto sameHold = 0.35f;
constexpr auto meant = 0.5f;

constexpr auto lowestReached = 1.f;
constexpr auto diveToLand = 0.5f;

constexpr auto flyingDistance = 2.5f;
constexpr auto flyingTilt = radians(-9.f);

// Slowly enough that the camera never backs away from where it was.
constexpr auto standOffSeconds = 2.4f;
constexpr auto comeNearSeconds = 3.f;

constexpr auto leanShare = 0.15f;
constexpr auto leanSeconds = 0.4f;
constexpr auto chaseSeconds = 0.45f;

constexpr auto leastBeat = 0.12f;

const auto worldUp = Vec3 {0.f, 1.f, 0.f};

BirdLook lookFor(const PlayerWings& wings, const FigureLook& person)
{
    auto result = wings.look;
    result.objectId = person.objectId;
    return result;
}

// How many have begun: the wings are highest a quarter of the way through one.
float downstrokes(float wingSeconds)
{
    return std::floor(wingSeconds / birdBeatSeconds - 0.25f);
}
} // namespace

FlyingPlayer::FlyingPlayer(const SurfaceNetwork& networkToUse,
                           const PlayerWings& wingsToUse,
                           const FigureLook& look,
                           const Frame& standing)
    : network(&networkToUse)
    , wings(&wingsToUse)
    , change(look, lookFor(wingsToUse, look), wingsToUse.counterpart)
    , overGround(change.standing().birdFrame)
{
    findGround();
    now.bird = overGround;
    stopAt(standing);
}

void FlyingPlayer::findGround()
{
    flying.reset();

    if (wings->takeOffs.empty())
        return;

    if (wings->madeAhead)
        flying = *wings->madeAhead;
    else
        flying.emplace(*network, wings->airspace, wings->limits);
}

void FlyingPlayer::stopAt(const Frame& ground)
{
    inAir = false;
    guide.reset();
    guidedVelocity.reset();
    heldMove.reset();
    turnLeft = 0.f;
    away = 0.f;
    now = {.body = ground, .bird = overGround, .walk = now.walk};
    before = now;
}

Vec2 FlyingPlayer::walkingMove(const Vec2& held)
{
    if (heldMove && distance(held, *heldMove) > sameHold)
        heldMove.reset();

    if (!heldMove)
        return held;

    return {0.f, held.y > meant ? held.y : 0.f};
}

// 1 at the line and 0 a run-up before it, or beside it, or facing away.
float FlyingPlayer::nearness(const TakeOffSpot& spot, const Frame& walker)
{
    constexpr auto besideIt = 0.5f;

    auto place = spot.frame.pointToLocal(walker.position);

    if (std::abs(place.y) > sameHeight || dot(walker.up, worldUp) < 0.999f)
        return 0.f;

    auto aside = std::abs(place.x) - spot.width * 0.5f;
    auto facing = dot(walker.forward, spot.frame.forward);

    return place.z < -reach ? 0.f
                            : clamp01(1.f - place.z / runUp)
                                  * clamp01(1.f - aside / besideIt)
                                  * easeBetween(0.2f, 0.8f, facing);
}

float FlyingPlayer::raisedAt(const Frame& walker) const
{
    auto most = 0.f;

    for (const auto& spot: wings->takeOffs)
        most = std::max(most, nearness(spot, walker));

    return runUpForm * most;
}

bool FlyingPlayer::leavesAt(const Frame& walker, const Vec3& wish) const
{
    return std::ranges::any_of(
        wings->takeOffs,
        [&](const TakeOffSpot& spot)
        {
            auto place = spot.frame.pointToLocal(walker.position);
            return place.z < reach && std::abs(place.x) < spot.width * 0.5f
                   && nearness(spot, walker) > 0.5f
                   && dot(wish, spot.frame.forward) > meant;
        });
}

void FlyingPlayer::changeToward(float wanted, float seconds)
{
    auto most = seconds / changeSeconds;
    now.form += std::clamp(wanted - now.form, -most, most);
}

void FlyingPlayer::beatWings(float effort, float seconds)
{
    now.effort = effort;
    now.wingSeconds = now.form > 0.f ? now.wingSeconds + seconds : 0.f;
    isBeating = effort > leastBeat && now.form > 0.5f
                && downstrokes(now.wingSeconds) > downstrokes(before.wingSeconds);
}

void FlyingPlayer::walk(PlayerOnFoot& player,
                        const Travel& travel,
                        const Vec3& wish,
                        const PlayerInput& input,
                        float seconds)
{
    before = now;

    if (travel.mapped != Frame {})
        before.body = travel.mapped * before.body;

    auto canTakeOff = player.canTakeOff();
    now.body = player.placement();
    now.bird = overGround;
    now.walk = player.walkingPose();
    now.lean *= std::exp(-seconds / leanSeconds);
    changeToward(canTakeOff ? raisedAt(now.body) : 0.f, seconds);
    beatWings(now.effort * std::exp(-seconds / leanSeconds), seconds);
    standOff(seconds);
    isLanding = false;
    wasInteracting = input.shouldInteract;

    // Whoever still holds what they landed with has not asked for another flight.
    if (heldMove || !canTakeOff || !leavesAt(now.body, wish))
        return;

    flying->start(now.body, player.speed());
    player.leaveGround();
    inAir = true;
    heldMove = input.move;
    wasClimbing = false;
    divingAtLowest = 0.f;
    turnLeft = 0.f;
}

FlightInput FlyingPlayer::steering(const PlayerInput& input, float seconds)
{
    if (heldMove && distance(input.move, *heldMove) > sameHold)
        heldMove.reset();

    // What was held to leave the ground goes on meaning straight ahead.
    auto move = heldMove ? Vec2 {} : input.move;
    auto phase = flying->phase();

    auto isClimbing = move.y > meant;
    auto isTouching = input.shouldInteract && !wasInteracting;
    auto isLowest =
        flying->frame().position.y < wings->airspace.lowest + lowestReached;
    auto isDiving = move.y < -meant && isLowest && phase == FlightPhase::Flying;

    divingAtLowest = isDiving ? divingAtLowest + seconds : 0.f;

    if (phase == FlightPhase::Seeking
        && (isTouching || (isClimbing && !wasClimbing)))
        flying->cancelLanding();
    else if (isTouching || divingAtLowest > diveToLand)
        flying->requestLanding();

    wasInteracting = input.shouldInteract;
    wasClimbing = isClimbing;
    return {.steer = move.x, .climb = move.y};
}

float FlyingPlayer::formInAir() const
{
    auto left = flying->secondsToLanding();
    return left ? clamp01(touchdownForm + *left / landingSeconds) : 1.f;
}

Frame FlyingPlayer::turnBehind(float turned, float seconds)
{
    turnLeft += turned;
    auto turn = turnLeft * (1.f - std::exp(-seconds / chaseSeconds));
    turnLeft -= turn;
    return Frame::fromRotation({}, Quat::fromAxisAngle(worldUp, turn));
}

Frame FlyingPlayer::flyGuided(const FlightGuide& course,
                              const PlayerInput& input,
                              float seconds)
{
    constexpr auto comeRoundSeconds = 0.35f;

    auto way = normalize(course.velocity);
    auto level = normalize(Vec3 {way.x, 0.f, way.z});
    auto onCourse = Frame::fromUpAndForward(
        course.position, normalize(worldUp - way * way.y), way);
    onCourse = onCourse.turnedAbout(way, course.bank);

    if (!guidedVelocity)
        offCourse = onCourse.movedTo({}).inverse()
                    * (now.body * now.bird).movedTo({});

    offCourse = interpolate(
        offCourse, {}, 1.f - std::exp(-seconds / comeRoundSeconds));
    guidedVelocity = course.velocity;

    // Ready for the hand to take over, with whatever that holds now meaning nothing.
    flying->start(Frame::fromUpAndForward(course.position, worldUp, level),
                  length(Vec3 {course.velocity.x, 0.f, course.velocity.z}));
    heldMove = input.move;
    wasInteracting = input.shouldInteract;
    wasClimbing = false;
    divingAtLowest = 0.f;
    return onCourse * offCourse;
}

Travel FlyingPlayer::fly(PlayerOnFoot& player,
                         const PlayerInput& input,
                         float seconds)
{
    before = now;
    auto course = std::exchange(guide, std::nullopt);
    auto flown = Frame {};

    if (course)
        flown = flyGuided(*course, input, seconds);
    else
    {
        guidedVelocity.reset();
        flying->step(steering(input, seconds), seconds);
        flown = flying->frame();
    }

    // Finishes its stride, and stands ready to land once nobody sees it.
    if (before.form >= 1.f)
        player.standInAir();
    else
        player.treadAir(seconds);

    auto bank = course ? course->bank : flying->bank();
    auto effort = course ? course->effort : flying->wingEffort();
    now.body =Frame::fromUpAndForward(flown.position, worldUp, flown.forward);
    now.bird = now.body.inverse() * flown;
    now.bird.position = overGround.position;
    now.walk = player.walkingPose();
    now.lean += (leanShare * (isCalm ? 0.f : bank) - now.lean)
                * (1.f - std::exp(-seconds / leanSeconds));
    changeToward(formInAir(), seconds);
    beatWings(effort, seconds);
    standOff(seconds);

    isLanding = flying->phase() == FlightPhase::Landed && player.comeDown(now.body);

    if (isLanding)
    {
        inAir = false;
        now.body = player.placement();
        heldMove = input.move;
    }

    auto forward = before.body.directionToLocal(now.body.forward);
    auto travel = Travel {};
    travel.end = player.walker().surfacePoint();
    travel.distance = distance(now.body.position, before.body.position);
    travel.carried = turnBehind(std::atan2(-forward.x, -forward.z), seconds);
    return travel;
}

Vec3 FlyingPlayer::velocity() const
{
    if (guidedVelocity)
        return *guidedVelocity;

    return now.body.forward * flying->speed() + worldUp * flying->climbRate();
}

void FlyingPlayer::standOff(float seconds)
{
    auto left = inAir ? flying->secondsToLanding() : std::optional {0.f};
    auto wanted = left ? clamp01(*left / comeNearSeconds) : 1.f;
    auto most = seconds / standOffSeconds;
    away += std::clamp(wanted - away, -most, most);
}

float FlyingPlayer::cameraDistance() const
{
    return mix(1.f, flyingDistance, ease(away));
}

float FlyingPlayer::cameraTilt() const
{
    return flyingTilt * ease(away);
}

float FlyingPlayer::cameraLean(float blend) const
{
    return mix(before.lean, now.lean, blend);
}

void FlyingPlayer::addMesh(Vector<MeshData>& meshes)
{
    mesh = meshes.size();
    meshes.add(change.data());
}

bool FlyingPlayer::isSeen(float blend) const
{
    return mix(before.form, now.form, blend) > 0.f;
}

int FlyingPlayer::bend(float blend, Vector<MeshData>& meshes)
{
    auto effort = mix(before.effort, now.effort, blend);
    auto seconds = mix(before.wingSeconds, now.wingSeconds, blend);

    meshes[mesh].vertices =
        change
            .update(mix(before.form, now.form, blend),
                    {.walk = interpolate(before.walk, now.walk, blend),
                     .bird = birdPoseAt(seconds, effort),
                     .birdFrame = interpolate(before.bird, now.bird, blend)},
                    divide.seenFrom(instance(blend).transform))
            .vertices;
    return mesh;
}

MeshInstance FlyingPlayer::instance(float blend) const
{
    return {mesh, interpolate(before.body, now.body, blend)};
}
} // namespace MissingFigure
