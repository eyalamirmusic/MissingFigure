#include "FollowCamera.h"

#include <Figures/Curves.h>

#include <array>
#include <cmath>
#include <utility>

namespace MissingFigure
{
namespace
{
constexpr auto followFov = radians(45.f);

// The sphere swept to the camera, and the least there must be round it.
constexpr auto comfortRadius = 0.25f;
constexpr auto leastRadius = 0.12f;

constexpr auto studySeconds = 1.3f;
constexpr auto homeRadius = 3.f;
constexpr auto awayRadius = 7.f;

// The ways round the player that are tried for room.
constexpr auto slideStep = radians(15.f);
constexpr auto slidesEachSide = 7;
constexpr auto liftStep = radians(12.f);
constexpr auto leastLift = -3;
constexpr auto mostLift = 4;

// With the camera this near the player is to one side, and beyond the other in the
// middle.
constexpr auto besideWithin = 0.8f;
constexpr auto behindBeyond = 2.2f;

// Before the view turns by itself, and until it does so fully.
constexpr auto untouchedSeconds = 0.8f;
constexpr auto startingSeconds = 0.8f;

// Metres a second the camera may go round the player at.
constexpr auto fastestRound = 2.4f;

// Metres a second; anything over is a cut.
constexpr auto fastestWalk = 4.f;

constexpr auto momentsAhead = (int) FollowCamera::aheadSeconds.size();

// Metres a second the camera comes nearer at.
constexpr auto fastestShortening = 3.7f;

// The same while a turn of the view waits for it, and how far that may be.
constexpr auto hurriedShortening = 7.f;
constexpr auto mostHeldBack = radians(32.f);

// Coming nearer at once by less than this is not seen as a jump.
constexpr auto unnoticedShortening = 0.03f;

// As much of the way to `target` as `seconds` allow, arriving exactly.
float approach(float value,
               float target,
               float easeSeconds,
               float mostPerSecond,
               float seconds,
               float closeEnough = 1.e-4f)
{
    auto left = target - value;

    if (std::abs(left) <= closeEnough)
        return target;

    auto most = mostPerSecond * seconds;
    return value
           + std::clamp(
               left * (1.f - std::exp(-seconds / easeSeconds)), -most, most);
}

// Radians to turn about `up`, leftward positive, from one heading to another.
float yawBetween(const Vec3& from, const Vec3& to, const Vec3& up)
{
    return std::atan2(dot(cross(from, to), up), dot(across(from, up), to));
}

// How far the middle of a shifted picture is above the way the camera looks.
float middlePitch(float verticalFov, float verticalShift)
{
    auto view = CameraView {};
    view.verticalFov = verticalFov;
    view.verticalShift = verticalShift;
    return std::atan(view.middleRise());
}

// From the way the camera looks to the middle of the picture, in its own axes.
Frame toMiddle(float verticalFov, float verticalShift)
{
    if (verticalShift == 0.f)
        return {};

    auto level = Frame {};
    return level.turnedAbout(level.right(), middlePitch(verticalFov, verticalShift));
}
} // namespace

OrbitCamera orbitFrom(const CameraView& view, const Vec3& up, float focusDistance)
{
    auto upright = normalize(up);
    auto rise = std::clamp(dot(view.frame.forward, upright), -1.f, 1.f);
    auto focus = view.frame.position + view.frame.forward * focusDistance;

    auto result = OrbitCamera {};
    result.verticalFov = view.verticalFov;
    result.verticalShift = view.verticalShift;
    result.setBase(Frame::fromUpAndForward(focus, upright, view.frame.forward));
    result.setYawAndPitch(0.f, std::asin(rise));
    result.setDistance(focusDistance);
    return result;
}

FollowCamera::FollowCamera(const OrbitCamera& openingCamera,
                           const Vector<CameraObstacle>& obstaclesToAvoid,
                           const Frame& walker,
                           float followDistance)
    : obstacles(&obstaclesToAvoid)
    , opening(openingCamera)
    , openingWalker(walker)
    , followingDistance(followDistance)
{
    current.follow.reset(Frame::fromUpAndForward(
        walker.position, walker.up, opening.heading().forward));
    current.reach = opening.distance();

    auto atStart = compose(current, {});
    opensClear =
        clearDistance(
            *obstacles, atStart.focus, atStart.back, atStart.distance, comfortRadius)
        >= atStart.distance;

    // About as long a walk as the camera itself has to come.
    auto settled = current;
    settled.opening = 0.f;
    auto behind = compose(settled, {});
    auto placeOf = [](const Rig& rig)
    { return rig.focus + rig.back * rig.distance; };

    auto toSettle = distance(placeOf(atStart), placeOf(behind));
    settlingWalk = std::max(settlingWalk, toSettle);

    // No picture to come out of, so nothing to look through walls for.
    constexpr auto alreadyThere = 0.01f;

    if (toSettle < alreadyThere)
    {
        walked = settlingWalk;
        current.opening = 0.f;
        current.reach = clearDistance(
            *obstacles, behind.focus, behind.back, behind.distance, comfortRadius);
    }

    previous = current;
}

float FollowCamera::clearWith(float held) const
{
    auto state = current;
    state.held = held;

    auto rig = compose(state, wayOf(state));
    auto clear =
        clearDistance(*obstacles, rig.focus, rig.back, rig.arm, leastRadius);
    return mix(rig.arm, clear, rig.solidity);
}

void FollowCamera::holdAside(float enough)
{
    constexpr auto first = radians(0.25f);
    constexpr auto growth = 1.35f;

    auto from = current.held;

    if (clearWith(from) >= enough)
        return;

    for (auto away = first; away <= 2.f * mostHeldBack; away *= growth)
        for (auto tried: {from - away, from + away})
        {
            // Any more and the player would leave the picture.
            if (std::abs(tried) > mostHeldBack || clearWith(tried) < enough)
                continue;

            current.held = tried;
            return;
        }
}

void FollowCamera::letRound(float seconds)
{
    if (current.held == 0.f)
        return;

    auto most =
        std::min(radians(180.f),
                 1.5f * fastestRound / std::max(compose(current, {}).arm, 0.1f));
    auto next = approach(current.held, 0.f, 0.15f, most, seconds, 1.e-3f);

    if (clearWith(next) >= clearWith(current.held) - 1.e-3f)
        current.held = next;
}

void FollowCamera::look(const Vec2& turned)
{
    if (turned == Vec2 {})
        return;

    // Both, so that the picture answers at once.
    auto clearBefore = clearWith(current.held);
    current.follow.turn(turned.x);
    previous.follow.turn(turned.x);

    auto heldBefore = current.held;
    holdAside(clearBefore - unnoticedShortening);
    previous.held = std::clamp(
        previous.held + current.held - heldBefore, -mostHeldBack, mostHeldBack);

    auto framing =
        mix(followPitch + current.tilt, opening.pitch(), current.opening);
    auto pitch = std::clamp(framing + current.lookPitch + turned.y,
                            -OrbitCamera::maximumPitch,
                            OrbitCamera::maximumPitch);
    auto tilt = pitch - framing - current.lookPitch;

    current.lookPitch += tilt;
    previous.lookPitch += tilt;

    isRecentring = false;
    hasLookedInStudy = study > 0.f;
    sinceLook = 0.f;
    followingTurn = 0.f;
}

void FollowCamera::scaleDistance(float factor)
{
    if (study > 0.f)
    {
        current.studyZoom = std::clamp(current.studyZoom * factor, 0.15f, 2.5f);
        return;
    }

    zoom = std::clamp(zoom * factor, 0.4f, 2.5f);

    // Room that is not there is taken back by the walls.
    current.reach *= std::max(factor, 1.f);
    previous.reach *= std::max(factor, 1.f);
}

void FollowCamera::setStandOff(float times, float tilt)
{
    wantedStandOff = times;
    wantedTilt = tilt;
}

void FollowCamera::setReducedRoll(bool isReduced)
{
    current.follow.reducedRoll = isReduced;
    previous.follow.reducedRoll = isReduced;
}

void FollowCamera::setAutomaticFollow(bool isNowAutomatic)
{
    isAutomatic = isNowAutomatic;
    followingTurn = 0.f;
}

void FollowCamera::step(const PlayerInput& input,
                        const Travel& travel,
                        const Frame& walker,
                        float seconds)
{
    constexpr auto unnoticedRoll = 1.e-5f;

    previous = current;
    current.standOff = wantedStandOff;
    current.tilt = wantedTilt;

    auto isCalm = current.follow.reducedRoll || current.lag != Frame {}
                  || current.upright > 0.f;
    auto lastShown = isCalm ? travel.mapped.movedTo({}) * shown() : Frame {};

    if (travel.mapped != Frame {})
    {
        current.sinceStart = travel.mapped * current.sinceStart;
        previous.sinceStart = current.sinceStart;
        previous.carried = travel.mapped;
    }

    if (travel.distance > 0.f || std::abs(current.follow.rollLeft()) > unnoticedRoll)
        current.follow.follow(travel, walker, seconds);

    leaveOpening(travel, walker, seconds);

    auto beforeAsked = isCalm ? shown() : Frame {};
    auto isAsked = isRecentring || input.isStudying || study > 0.f;
    frameStudy(input, walker, seconds);
    recentre(walker, seconds);

    if (isCalm && isAsked)
        lastShown = shown() * beforeAsked.inverse() * lastShown;

    if (input.shouldRecentre && !wasRecentreHeld)
        isRecentring = true;

    wasRecentreHeld = input.shouldRecentre;
    followRound(travel, walker, seconds);
    avoidWalls(walker, seconds);

    if (isCalm)
        turnCalmly(lastShown, seconds);
}

void FollowCamera::leaveOpening(const Travel& travel,
                                const Frame& walker,
                                float seconds)
{
    // Any slower, and a wall cuts in before the camera has come past it.
    constexpr auto fastestLeaving = 5.f;
    constexpr auto easeSeconds = 0.2f;
    constexpr auto hardlyFurther = 3.f;

    if (walked >= settlingWalk || travel.distance <= 0.f)
        return;

    // A picture from hardly further off than the player is followed from is left by
    // itself soon enough.
    auto isFar = opening.distance() > followingDistance + hardlyFurther;

    if (!isLeaving && isFar && study == 0.f)
        isLeaving = isLosing(walker);

    if (isLeaving)
        leavingSpeed =
            approach(leavingSpeed, fastestLeaving, easeSeconds, 1.e3f, seconds);

    walked = std::min(walked + travel.distance + leavingSpeed * seconds,
                      settlingWalk);
}

bool FollowCamera::isLosing(const Frame& walker) const
{
    constexpr auto chestHeight = 0.9f;
    constexpr auto headHeight = 1.55f;
    constexpr auto sightRadius = 0.05f;

    // Walls are kept from between the camera and what it looks at, which until the
    // picture is left is not the player.
    auto still = view(1.f).frame.position;
    auto carried = walker.pointToLocal(still);

    auto isHidden = [&](const Frame& body, const Vec3& eye)
    {
        for (auto height: {headHeight, chestHeight})
        {
            auto from = body.position + body.up * height;
            auto away = distance(from, eye);
            auto way = (eye - from) / away;

            if (clearDistance(*obstacles, from, way, away, sightRadius) >= away)
                return false;
        }

        return true;
    };

    // A picture that never showed the player is left at its own pace.
    if (!expected || isHidden(walker, still))
        return false;

    // The camera does something between staying and swinging round with the player's
    // up.
    return std::ranges::any_of(
        *expected,
        [&](const Frame& body)
        {
            return isHidden(body, still)
                   || isHidden(body, body.pointToWorld(carried));
        });
}

void FollowCamera::followRound(const Travel& travel,
                               const Frame& walker,
                               float seconds)
{
    constexpr auto walkingSpeed = 1.f;
    constexpr auto unhurried = radians(10.f);
    constexpr auto atCorner = radians(65.f);
    constexpr auto towardUs = radians(115.f);
    constexpr auto backAtUs = radians(160.f);
    constexpr auto fastestTurn = radians(110.f);

    sinceLook += seconds;

    auto wanted = 0.f;
    auto speed = travel.distance / seconds;
    turnLeft = 0.f;

    if (isAutomatic && !isRecentring && study == 0.f && speed > 0.f)
    {
        // The way gone and not the way faced, which swings round on turning back.
        const auto& steady = current.follow.steady();
        auto gone = walker.position
                    - travel.mapped.pointToWorld(previous.follow.steady().position);
        auto left = yawBetween(steady.forward, gone, steady.up);
        auto askew = std::abs(left);
        turnLeft = left;

        // Slowly on a straight, quickly at a corner, and not at all for someone
        // who walks up to the camera, or the two would circle.
        auto hurry = easeBetween(unhurried, atCorner, askew);
        auto willing = 1.f - easeBetween(towardUs, backAtUs, askew);
        auto level =
            1.f
            - easeBetween(0.f, radians(12.f), std::abs(current.follow.rollLeft()));
        auto started = ease((sinceLook - untouchedSeconds) / startingSeconds);

        wanted = left / mix(1.7f, 0.42f, hurry) * willing * level * started
                 * clamp01(speed / walkingSpeed) * (1.f - current.opening);

        auto most = std::min(
            fastestTurn, fastestRound / std::max(compose(current, {}).arm, 0.1f));
        wanted = std::clamp(wanted, -most, most);
    }

    followingTurn = approach(followingTurn, wanted, 0.2f, 1.e3f, seconds);

    if (followingTurn != 0.f)
        current.follow.turn(followingTurn * seconds);
}

void FollowCamera::frameStudy(const PlayerInput& input,
                              const Frame& walker,
                              float seconds)
{
    auto change = seconds / studySeconds;
    study = clamp01(study + (input.isStudying ? change : -change));

    if (study == 0.f)
    {
        hasLookedInStudy = false;
        current.studyZoom = 1.f;
    }

    auto home = current.sinceStart * openingWalker;
    auto isUpright = easeBetween(0.6f, 0.95f, dot(home.up, walker.up));
    auto away = distance(home.position, walker.position);
    auto nearHome = isUpright * (1.f - easeBetween(homeRadius, awayRadius, away));
    auto settled = 1.f - ease(walked / settlingWalk);

    current.studied = ease(study);
    current.opening = mix(settled, 1.f, current.studied * nearHome);

    if (!input.isStudying || hasLookedInStudy || nearHome == 0.f)
        return;

    // Round to the composed heading, which the player then keeps.
    auto wanted = current.sinceStart.directionToWorld(opening.heading().forward);
    const auto& steady = current.follow.steady();
    auto left = yawBetween(steady.forward, wanted, steady.up) * nearHome;
    auto turned = approach(0.f, left, 0.3f, radians(80.f), seconds);

    if (turned != 0.f)
        current.follow.turn(turned);

    current.lookPitch =
        approach(current.lookPitch, 0.f, 0.3f, radians(60.f) * nearHome, seconds);
}

void FollowCamera::recentre(const Frame& walker, float seconds)
{
    if (!isRecentring)
        return;

    const auto& steady = current.follow.steady();
    auto left = yawBetween(steady.forward, walker.forward, steady.up);

    current.follow.turn(approach(0.f, left, 0.25f, radians(200.f), seconds));
    current.lookPitch =
        approach(current.lookPitch, 0.f, 0.25f, radians(120.f), seconds);

    isRecentring = std::abs(left) > 1.e-4f || current.lookPitch != 0.f;
}

void FollowCamera::avoidWalls(const Frame& walker, float seconds)
{
    // Out again only when there has been room for a moment, or it would pump; sooner
    // from close by.
    auto trustedSeconds =
        mix(0.08f, 0.35f, easeBetween(besideWithin, behindBeyond, current.reach));

    // The way is chosen from where the camera would be, not from where it was moved
    // to, or the two would chase each other.
    auto plain = compose(current, {});
    auto before = compose(previous, {});
    lookAhead(walker, seconds);

    auto furthest = 0.f;

    for (const auto& offset: ahead)
        furthest = std::max(furthest, length(offset));

    nearby.clear();

    for (const auto& obstacle: *obstacles)
        if (obstacle.distanceTo(plain.focus)
            < plain.distance + comfortRadius + furthest)
            nearby.add(obstacle);

    // Planned for when a turn held back has been made.
    letRound(seconds);
    auto held = std::exchange(current.held, 0.f);
    auto way = roomiestWay();
    auto afterTurn = clearWith(0.f);
    current.held = held;

    // Quicker from close by, where the player is in the way of the picture.
    auto isClose = 1.f - easeBetween(besideWithin, behindBeyond, current.reach);
    auto most = std::min(radians(mix(80.f, 110.f, isClose)),
                         fastestRound / std::max(compose(current, {}).arm, 0.1f));

    auto now = wayOf(current);
    auto next = Way {approach(now.slide, way.slide, 0.3f, most, seconds),
                     approach(now.lift, way.lift, 0.35f, most * 0.8f, seconds)};

    // Never round into a wall: first nearer, then round.
    auto clearOn = [&](const Way& tried)
    {
        auto rig = compose(current, tried);
        auto clear =
            clearDistance(nearby, rig.focus, rig.back, rig.arm, leastRadius + 0.03f);
        return mix(rig.arm, clear, rig.solidity);
    };

    auto wantedArm =
        held == 0.f ? plain.distance : std::min(plain.distance, afterTurn);
    auto isOpen = [&](const Way& tried)
    {
        auto clear = clearOn(tried);
        auto isFree = current.reach < besideWithin
                      || clear >= std::min(current.reach, plain.distance) - 1.e-3f
                      || clear >= clearOn(now);

        if (!isFree)
            wantedArm = std::min(wantedArm, clear);

        return isFree;
    };

    for (const auto& tried:
         {next, Way {next.slide, now.lift}, Way {now.slide, next.lift}})
        if (isOpen(tried))
        {
            current.slide = tried.slide;
            current.lift = tried.lift;
            break;
        }

    auto room = std::min(roomFor(wayOf(current), false), wantedArm);
    auto wasShortened = current.reach < before.distance;

    roomySeconds = room > current.reach ? roomySeconds + seconds : 0.f;

    if (!wasShortened && room >= plain.distance)
        current.reach = plain.distance;
    else if (room < current.reach)
        current.reach = approach(current.reach,
                                 room,
                                 0.12f,
                                 held == 0.f ? fastestShortening : hurriedShortening,
                                 seconds);
    else if (roomySeconds > trustedSeconds)
        current.reach = approach(current.reach, room, 0.7f, 1.8f, seconds);

    // What cuts in is gone round for as long as it takes to come nearer.
    holdAside(std::min(current.reach, plain.distance) - unnoticedShortening);

    // What is left out of the picture at once is only given back by and by.
    current.reach = std::min(current.reach, clearWith(current.held));
}

Frame FollowCamera::shown() const
{
    auto rig = compose(current, wayOf(current));
    auto axis = rig.view.movedTo({});

    if (rig.verticalShift == 0.f)
        return axis;

    return axis * toMiddle(rig.verticalFov, rig.verticalShift);
}

void FollowCamera::turnCalmly(const Frame& from, float seconds)
{
    constexpr auto easeSeconds = 0.3f;
    constexpr auto uprightSeconds = 0.2f;
    constexpr auto unnoticed = 1.e-4f;

    auto isReduced = current.follow.reducedRoll;
    auto angleOf = [](const Frame& turn)
    {
        auto rotation = turn.rotation();
        return 2.f * std::atan2(length(rotation.xyz()), std::abs(rotation.w));
    };

    current.upright = approach(
        current.upright, isReduced ? 1.f : 0.f, uprightSeconds, 4.f, seconds);

    // What is composed is kept up with exactly until it turns too fast, and come
    // back to by and by.
    auto left = std::exp(-seconds / easeSeconds);
    current.lag = angleOf(current.lag) > unnoticed
                      ? interpolate({}, current.lag, left)
                      : Frame {};

    if (!isReduced)
        return;

    auto turn = from.inverse() * shown();
    auto angle = angleOf(turn);
    auto most = calmTurn * seconds;

    if (angle <= most)
        return;

    auto reached = from * interpolate({}, turn, most / angle);
    current.lag = {};
    current.lag = shown().inverse() * reached;

    // The lag turns the camera, and with it the middle of the picture.
    auto rig = compose(current, {});

    if (rig.verticalShift != 0.f)
    {
        auto middle = toMiddle(rig.verticalFov, rig.verticalShift);
        current.lag = middle * current.lag * middle.inverse();
    }
}

void FollowCamera::lookAhead(const Frame& walker, float seconds)
{
    auto focusOf = [](const Frame& frame)
    { return frame.position + frame.up * focusHeight; };

    auto drift =
        (compose(current, {}).focus - compose(previous, {}).focus) / seconds;

    if (length(drift) >= fastestWalk)
        drift = {};

    for (auto moment = 0; moment < momentsAhead; ++moment)
        ahead[moment] = expected ? (focusOf((*expected)[moment]) - focusOf(walker))
                                       * (1.f - current.opening)
                                 : drift * aheadSeconds[(std::size_t) moment];

    for (auto moment = 0; moment < momentsAhead; ++moment)
        turnAhead[moment] =
            std::clamp(followingTurn * aheadSeconds[(std::size_t) moment],
                       std::min(turnLeft, 0.f),
                       std::max(turnLeft, 0.f));

    expected.reset();
}

float FollowCamera::roomFor(const Way& way, bool isPlanning) const
{
    constexpr auto soonEnough = 0.6f;

    auto rig = compose(current, way);
    auto room =
        clearDistance(nearby, rig.focus, rig.back, rig.distance, comfortRadius);

    // A corner about to come between is made way for before it does, by as much as
    // there will not be time for later.
    for (auto moment = 0; moment < momentsAhead; ++moment)
    {
        auto turn = Quat::fromAxisAngle(steady().up, turnAhead[moment]);
        auto later = clearDistance(
            nearby, rig.focus + ahead[moment], turn * rig.back, room, comfortRadius);
        auto spare = aheadSeconds[(std::size_t) moment] - soonEnough;

        if (!isPlanning && spare > 0.f)
            later += spare * fastestShortening * 0.8f;

        room = std::min(room, later);
    }

    return mix(rig.distance, room, rig.solidity);
}

FollowCamera::Way FollowCamera::roomiestWay() const
{
    constexpr auto shoulder = radians(30.f);
    constexpr auto worthTurning = 0.05f;
    constexpr auto roomEnough = 1.f;

    auto usual = compose(current, {}).distance;

    if (roomFor({}, true) >= usual)
        return {};

    // A metre more matters most when there is hardly one, and beyond that it is
    // better to look along the way than round at it.
    auto worthOf = [&](const Way& way)
    {
        auto room = roomFor(way, true);
        auto aside = way.slide / radians(60.f);
        auto above = way.lift / radians(45.f);
        auto change =
            std::abs(way.slide - current.slide) + std::abs(way.lift - current.lift);
        auto beside = 1.f - std::min(std::abs(way.slide) / shoulder, 1.f);
        auto isClose = 1.f - easeBetween(besideWithin, behindBeyond, room);

        // Looking up from below is for when nothing else will do.
        auto steepness = way.lift < 0.f ? 0.75f : 0.3f;

        return 1.f - std::exp(-room) - 0.2f * aside * aside
               - steepness * above * above - 0.25f * beside * isClose
               - worthTurning * change
               - 0.5f * (1.f - std::min(room / roomEnough, 1.f));
    };

    auto best = Way {};
    auto most = worthOf(best);

    for (auto side = -slidesEachSide; side <= slidesEachSide; ++side)
        for (auto up = leastLift; up <= mostLift; ++up)
        {
            auto way = Way {slideStep * (float) side, liftStep * (float) up};
            auto worth = worthOf(way);

            if (worth > most)
            {
                most = worth;
                best = way;
            }
        }

    return best;
}

void FollowCamera::cutTo(const Frame& walker)
{
    auto forward = across(steady().forward, walker.up);

    if (length(forward) < 0.1f)
        forward = walker.forward;

    current.follow.reset(
        Frame::fromUpAndForward(walker.position, walker.up, forward));
    current.slide = 0.f;
    current.lift = 0.f;
    current.held = 0.f;
    current.lag = {};
    current.standOff = wantedStandOff;
    current.tilt = wantedTilt;
    current.reach = compose(current, {}).distance;
    previous = current;
    followingTurn = 0.f;
}

FollowCamera::Rig FollowCamera::compose(const State& state, const Way& way) const
{
    auto base = state.eased();
    auto amount = state.opening;
    auto result = Rig {};

    auto focusUp = base.up;

    if (state.upright > 0.f)
        focusUp = lerp(focusUp,
                       state.carried.directionToWorld(state.follow.steady().up),
                       state.upright);

    result.focus = lerp(base.position + focusUp * focusHeight,
                        state.sinceStart.pointToWorld(opening.target()),
                        amount);

    auto usual = followingDistance * mix(1.f, studyWidening, state.studied)
                 * state.standOff;

    result.distance = std::clamp(mix(usual, opening.distance(), amount) * zoom
                                     * mix(1.f, state.studyZoom, state.studied),
                                 OrbitCamera::minimumDistance,
                                 OrbitCamera::maximumDistance);
    result.arm = std::min(result.distance, state.reach);
    result.verticalFov = mix(followFov, opening.verticalFov, amount);
    result.verticalShift = mix(0.f, opening.verticalShift, amount);
    result.solidity = opensClear ? 1.f : 1.f - amount;

    auto orbit = OrbitCamera {};
    orbit.setBase(base.movedTo(result.focus));

    auto pitch =
        mix(followPitch + state.tilt, opening.pitch(), amount) + state.lookPitch;
    orbit.setYawAndPitch(way.slide + state.held, pitch - way.lift);
    result.view = orbit.toView().frame;
    result.back = -result.view.forward;

    // Close by it looks on along the way past the player, who stays in the picture.
    constexpr auto mostAside = radians(28.f);
    constexpr auto mostBelow = radians(10.f);

    auto past = mix(1.f, 0.15f, easeBetween(besideWithin, behindBeyond, result.arm));
    auto aside = std::clamp(way.slide * past, -mostAside, mostAside);

    // The player is as far from the middle of a shifted picture already.
    auto middle = middlePitch(result.verticalFov, result.verticalShift);
    auto below = std::clamp(way.lift * (past - 0.15f),
                            std::min(-mostBelow - std::min(middle, 0.f), 0.f),
                            std::max(mostBelow - std::max(middle, 0.f), 0.f));
    orbit.setYawAndPitch(way.slide - aside, pitch - way.lift + below);
    result.view = orbit.toView().frame;

    if (openingRoll != 0.f && amount > 0.f)
        result.view =
            result.view.turnedAbout(result.view.forward, openingRoll * amount);

    if (state.lag != Frame {})
    {
        auto back = result.view.directionToLocal(result.back);
        result.view = (result.view.movedTo({}) * state.lag).movedTo(result.focus);
        result.back = result.view.directionToWorld(back);
    }

    return result;
}

FollowCamera::Rig FollowCamera::blended(float blend) const
{
    auto from = compose(previous, wayOf(previous));
    auto to = compose(current, wayOf(current));
    auto result = to;

    if (from.view != to.view)
        result.view = interpolate(from.view, to.view, blend);

    if (from.back != to.back)
        result.back = normalize(lerp(from.back, to.back, blend));

    result.focus = lerp(from.focus, to.focus, blend);
    result.arm = mix(from.arm, to.arm, blend);
    result.verticalFov = mix(from.verticalFov, to.verticalFov, blend);
    result.verticalShift = mix(from.verticalShift, to.verticalShift, blend);
    result.solidity = mix(from.solidity, to.solidity, blend);

    auto clear = clearDistance(
        *obstacles, result.focus, result.back, result.arm, leastRadius);
    result.arm = mix(result.arm, clear, result.solidity);
    return result;
}

CameraView FollowCamera::view(float blend) const
{
    auto rig = blended(blend);
    auto result = CameraView {};
    result.frame = rig.view.movedTo(rig.focus + rig.back * rig.arm);
    result.verticalFov = rig.verticalFov;
    result.verticalShift = rig.verticalShift;
    return result;
}

float FollowCamera::arm(float blend) const
{
    return blended(blend).arm;
}
} // namespace MissingFigure
