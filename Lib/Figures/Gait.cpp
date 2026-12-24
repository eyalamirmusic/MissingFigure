#include "Gait.h"

#include "Curves.h"

#include <cmath>

namespace MissingFigure
{
namespace
{
// Below this a figure is standing, or creeping so slowly that the clock helps.
constexpr auto leastSpeed = 0.02f;
constexpr auto clockedBelow = 0.15f;
constexpr auto settlingStepSeconds = 0.42f;

// Turning on the spot counts as walking round a circle of this radius.
constexpr auto turningRadius = 0.35f;
constexpr auto turningRoad = 0.24f;

// A second.
constexpr auto fastestTurningSteps = 7.f;

constexpr auto fullWalkSpeed = 1.15f;
constexpr auto treadStride = 0.31f;
constexpr auto fullTreadRise = 0.17f;

// Of a stride, how far ahead of the body a foot lands.
constexpr auto leadShare = 0.47f;

// Both feet are down for this share of a step.
constexpr auto bothFeetShare = 0.2f;
constexpr auto rollBegins = 0.58f;

constexpr auto heelStrikePitch = radians(18.f);
constexpr auto toeFirstPitch = radians(-14.f);
constexpr auto toeOffPitch = radians(-52.f);
constexpr auto turnout = radians(6.f);

constexpr auto sameTread = 0.02f;

// From the ground under the body: what a foot would rather not go beyond, and what it
// never does.
constexpr auto furthestTread = 0.6f;
constexpr auto deepestGround = -2.f;

float rollShare(float stepsSinceLanding)
{
    return easeBetween(rollBegins, 1.f + bothFeetShare, stepsSinceLanding);
}

// -1 for a step down a tread or more, 1 for a step up one.
float riseOf(float from, float to, float scale)
{
    return std::clamp((to - from) / (0.15f * scale), -1.f, 1.f);
}

float easedRise(float from, float to, float share, float scale)
{
    auto rise = riseOf(from, to, scale);

    // Up early, so the shoe clears the nose of the tread.
    if (rise > 0.f)
        return mix(from, to, ease(std::pow(share, 1.f - 0.45f * rise)));

    // Down in two drops, low over the tread in between, where the other foot is.
    auto drops =
        0.5f * (easeBetween(0.16f, 0.52f, share) + easeBetween(0.62f, 1.f, share));
    return mix(from, to, mix(ease(share), drops, -rise));
}

// The foot is already moving as the toe leaves, and slows to its landing. Going
// down, it is out over the next tread sooner.
float swingForward(float share, float rise)
{
    auto pushOff = 0.6f - 0.6f * std::min(rise, 0.f);
    return share
           * (pushOff + share * (3.f - 2.f * pushOff + share * (pushOff - 2.f)));
}

float lift(float share)
{
    return ease(4.f * share * (1.f - share));
}

float softMinimum(float a, float b, float softness)
{
    auto least = std::min(a, b);
    auto gap = std::abs(a - b) / softness;
    return least - softness * std::log1p(std::exp(-gap));
}
} // namespace

GroundHeight GroundHeight::level()
{
    static constexpr auto flat = [](float, float) { return 0.f; };
    return GroundHeight {flat};
}

Gait::Gait(const FigureSkeleton& skeletonToUse)
    : skeleton(skeletonToUse)
{
    landings.reserve(16);
    placeAt(Frame {}, GroundHeight::level());
}

void Gait::placeAt(const Frame& frame, const GroundHeight& ground)
{
    groundFrame = frame;
    body = frame;

    auto feet = PerSide<Frame> {};

    for (auto side: {Side::Left, Side::Right})
        feet[(int) side] =
            footingNear(side, restingPlace(side), frame.forward, 0.f, ground);

    placeAt(frame, feet);
}

void Gait::placeAt(const Frame& frame, const PerSide<Frame>& feet)
{
    groundFrame = frame;
    body = frame;
    planted = feet;
    isStepping = false;
    progress = 1.f;
    pace = 0.f;
    slopeBefore = 0.f;
    slopeNow = 0.f;
    landedPitch = 0.f;
    rolledAlready = 0.f;
    hipsHeld = 0.f;
    hipHeight = lowerBody().pelvis.y;
    landings.clear();
}

void Gait::advance(const Frame& frame, float seconds, const GroundHeight& ground)
{
    landings.clear();

    auto hasJumped = length(frame.position - body.position) > skeleton.scale()
                     || dot(frame.up, body.up) < 0.5f;

    if (hasJumped)
    {
        placeAt(frame, ground);
        return;
    }

    groundFrame = frame;

    if (seconds <= 0.f)
    {
        body = frame;
        return;
    }

    auto start = body;
    auto done = 0.f;
    auto travel = across(frame.position - start.position, frame.up);
    auto distance = length(travel);
    auto turned = length(frame.forward - start.forward);

    auto motion = Motion {};
    motion.speed = distance / seconds;
    motion.effort = std::max(motion.speed, turned * turningRadius / seconds);

    if (motion.speed < leastSpeed)
        motion.speed = 0.f;
    else
        motion.direction = travel / distance;

    constexpr auto mostStepsAtOnce = 6;

    for (auto pass = 0; pass < mostStepsAtOnce && done < 1.f; ++pass)
    {
        if (!isStepping && wantsToStep(motion, ground))
            beginStep(motion, ground);

        auto part = 1.f - done;
        auto gained = 0.f;
        auto isLanding = false;

        if (isStepping)
        {
            auto rate = stepRate(motion) * seconds;
            auto untilLanding = rate > 0.f ? (1.f - progress) / rate : 2.f;

            isLanding = untilLanding <= part;
            part = std::min(part, untilLanding);
            gained = rate * part;
        }

        done = isLanding ? done + part : 1.f;
        body = done >= 1.f ? frame : interpolate(start, frame, done);

        pace = paceAfter(part * seconds, motion.speed);

        if (motion.speed == 0.f && pace < 0.004f)
            pace = 0.f;

        if (!isStepping)
            continue;

        progress = isLanding ? 1.f : std::min(1.f, progress + gained);
        steer(motion, ground);

        if (isLanding)
            land();
    }

    holdHips(start, seconds, isStepping ? stepRate(motion) : 0.f);
}

float Gait::stepRate(const Motion& motion) const
{
    // The feet have to keep up with the way the body goes, but not with how fast it
    // spins: a step hurried by that slams down before the hips can follow.
    auto byRoad = std::max(motion.speed / stepRoad,
                           std::min(motion.effort / stepRoad, fastestTurningSteps));
    auto byClock = 1.f - clamp01(motion.effort / clockedBelow);
    return byRoad + byClock / settlingStepSeconds;
}

void Gait::holdHips(const Frame& before, float seconds, float rate)
{
    hipsHeld = 0.f;
    auto free = lowerBody().pelvis.y;
    auto velocity = (body.position - before.position) / seconds;
    auto last = hipHeight - dot(velocity, body.up) * seconds;
    auto rising = last + fastestHipRise * skeleton.scale() * seconds;
    auto falling = hipsComingDown(last, velocity, seconds, rate);

    hipsHeld = std::max(0.f, free - std::min(rising, falling));
    hipHeight = lowerBody().pelvis.y;
}

float Gait::paceAfter(float seconds, float speed) const
{
    return pace + (speed - pace) * (1.f - std::exp(-seconds / 0.13f));
}

float Gait::hipsComingDown(float last,
                           const Vec3& velocity,
                           float seconds,
                           float rate)
{
    // Always the same places in a step, so that none comes in from one side.
    constexpr auto samples = 20;

    auto most = 1.e6f;

    if (rate <= 0.f)
        return most;

    auto bodyNow = body;
    auto progressNow = progress;
    auto paceNow = pace;
    auto speed = length(across(velocity, body.up));

    for (auto sample = 1; sample <= samples; ++sample)
    {
        auto then = (float) sample / (float) samples;

        if (then <= progressNow)
            continue;

        auto wait = (then - progressNow) / rate;
        pace = paceNow;
        pace = paceAfter(wait, speed);
        progress = then;
        body.position = bodyNow.position + velocity * wait;

        // Easily if there is time, and otherwise evenly over what there is.
        auto needed = lowerBody().pelvis.y + dot(velocity, body.up) * wait;
        auto fall = std::max(easyHipFall * skeleton.scale(),
                             (last - needed) / (wait + seconds));
        most = std::min(most, needed + fall * wait);
    }

    body = bodyNow;
    progress = progressNow;
    pace = paceNow;

    // What is only foreseen may turn out otherwise, so it has a limit.
    return std::max(most, last - fastestHipFall * skeleton.scale() * seconds);
}

void Gait::carry(const Frame& mapping)
{
    for (auto* frame:
         {&groundFrame, &body, &planted[0], &planted[1], &landing.placement})
        *frame = mapping * *frame;

    landing.wish = mapping.pointToWorld(landing.wish);
    landingCorrection = mapping.directionToWorld(landingCorrection);
}

bool Gait::wantsToStep(const Motion& motion, const GroundHeight& ground) const
{
    if (motion.speed > 0.f)
        return true;

    auto isAtEase = [&](Side side)
    {
        const auto& foot = planted[(int) side];
        auto size = skeleton.scale();

        auto isNear = [&](const Vec3& place)
        {
            auto off = foot.position - place;
            return std::abs(dot(off, body.forward)) < 0.09f * size
                   && std::abs(dot(off, body.right())) < 0.045f * size;
        };

        if (dot(foot.forward, body.forward) < std::cos(radians(24.f)))
            return false;

        auto resting = restingPlace(side);
        return isNear(resting)
               || isNear(
                   footingNear(side, resting, body.forward, 0.f, ground).position);
    };

    return !isAtEase(Side::Left) || !isAtEase(Side::Right);
}

Side Gait::nextFoot(const Motion& motion) const
{
    if (motion.speed > 0.f && pace > 0.05f)
        return otherSide(swinging);

    auto need = [&](Side side)
    {
        const auto& foot = planted[(int) side];

        if (motion.speed > 0.f)
            return dot(body.position - foot.position, motion.direction);

        return length(across(foot.position - restingPlace(side), body.up))
               + 0.2f * (1.f - dot(foot.forward, body.forward));
    };

    auto next = otherSide(swinging);
    return need(swinging) > need(next) + 0.01f ? swinging : next;
}

float Gait::strideFor(const Motion& motion, float slope) const
{
    auto facing = dot(motion.direction, body.forward);
    auto stride = std::min(0.32f + 0.27f * motion.speed, 0.8f)
                  * mix(0.6f, facing > 0.f ? 1.f : 0.7f, std::abs(facing));

    return mix(stride,
               std::min(stride, treadStride),
               easeBetween(0.2f, 0.4f, std::abs(slope)))
           * skeleton.scale();
}

Vec3 Gait::restingPlace(Side side) const
{
    auto behind = side == Side::Left ? -0.010f : 0.030f;
    return body.position
           + (body.right() * (signOf(side) * 0.088f) - body.forward * behind)
                 * skeleton.scale();
}

float Gait::heightAt(const Vec3& world, const GroundHeight& ground) const
{
    auto local = groundFrame.pointToLocal(world);
    return ground(-local.z, local.x);
}

float Gait::slopeAlong(const Vec3& direction, const GroundHeight& ground) const
{
    auto size = skeleton.scale();
    auto ahead = heightAt(body.position + direction * (0.45f * size), ground);
    auto behind = heightAt(body.position - direction * (0.15f * size), ground);
    auto rise = ahead - behind;

    return std::abs(rise) < 1.5f * size ? rise / (0.6f * size) : 0.f;
}

Frame Gait::footingNear(Side side,
                        const Vec3& wish,
                        const Vec3& searchAlong,
                        float slope,
                        const GroundHeight& ground) const
{
    constexpr Array<float, 5> alongShoe {-0.04f, 0.015f, 0.07f, 0.125f, 0.19f};
    constexpr auto searchSteps = 13;
    constexpr auto searchSpacing = 0.02f;

    auto size = skeleton.scale();
    auto forward =
        Quat::fromAxisAngle(body.up, -signOf(side) * turnout) * body.forward;

    struct Hold
    {
        int samples = 0;
        float height = 0.f;
    };

    auto holdAt = [&](float shift)
    {
        auto place = wish + searchAlong * (shift * size);
        auto heights = Array<float, 5> {};
        auto top = -1.e9f;

        for (auto sample = 0; sample < alongShoe.size(); ++sample)
        {
            heights[sample] =
                heightAt(place + forward * (alongShoe[sample] * size), ground);
            top = std::max(top, heights[sample]);
        }

        auto held = 0;

        for (auto height: heights)
            held += top - height < sameTread * size ? 1 : 0;

        auto holdsMiddle = top - heights[2] < sameTread * size;
        auto isHeld = holdsMiddle && held >= 3 && top > deepestGround;
        return Hold {isHeld ? held : 0, top};
    };

    auto best = Hold {};
    auto bestCost = 1.e9f;
    auto bestShift = 0.f;

    auto consider = [&](float shift)
    {
        auto hold = holdAt(shift);

        if (hold.samples == 0)
            return;

        // A foot may overhang the tread a little, but prefers not to, and a
        // climber takes the next tread rather than the same one again.
        auto cost = std::abs(shift)
                    + (float) (alongShoe.size() - hold.samples) * 0.03f;
        const auto& support = planted[(int) otherSide(swinging)];

        // Only where there is nothing nearer to the body's own height.
        if (std::abs(hold.height) > furthestTread * size)
            cost += 1.f;

        if (std::abs(slope) > 0.35f
            && std::abs(hold.height - localHeight(support.position)) < 0.03f)
            cost += 0.1f;

        if (cost < bestCost)
        {
            best = hold;
            bestCost = cost;
            bestShift = shift;
        }
    };

    for (auto step = 0; step < searchSteps && bestCost > 0.f; ++step)
    {
        consider((float) step * searchSpacing);
        consider(-(float) step * searchSpacing);
    }

    // Where there is no ground the foot stays as high as the one that stands: it
    // would take the whole body down with it.
    if (best.samples == 0)
    {
        auto under = heightAt(wish, ground);
        const auto& support = planted[(int) otherSide(swinging)];
        auto level =
            isStepping ? groundFrame.pointToLocal(support.position).y : 0.f;
        best.height = under <= GroundHeight::noGround * 0.5f
                          ? level
                          : std::max(deepestGround, under);
    }

    // Back toward the wish as far as the hold is as good, so the place does not
    // depend on where the search happened to look.
    if (bestShift != 0.f)
    {
        auto good = bestShift;
        auto worse = bestShift - std::copysign(searchSpacing, bestShift);

        for (auto halving = 0; halving < 13; ++halving)
        {
            auto middle = 0.5f * (good + worse);
            auto hold = holdAt(middle);
            auto isAsGood = hold.samples == best.samples
                            && std::abs(hold.height - best.height) < 1.e-3f;
            (isAsGood ? good : worse) = middle;
        }

        bestShift = good;
    }

    auto local = groundFrame.pointToLocal(wish + searchAlong * (bestShift * size));
    local.y = best.height;

    return Frame::fromUpAndForward(
        groundFrame.pointToWorld(local), body.up, forward);
}

void Gait::beginStep(const Motion& motion, const GroundHeight& ground)
{
    swinging = nextFoot(motion);

    if (pace < 0.05f)
    {
        landedPitch = 0.f;
        rolledAlready = 0.f;
    }

    isStepping = true;
    progress = 0.f;
    landingCorrection = {};
    turnCorrection = 0.f;
    correctedFrom = 0.f;
    levelCorrection = 0.f;

    const auto& support = planted[(int) otherSide(swinging)];

    if (motion.speed > 0.f)
    {
        // Already on a stair the stride is a tread's; until then it is a walk's.
        auto isOnStair = std::abs(slopeNow) > 0.3f;
        auto slope = isOnStair ? slopeAlong(motion.direction, ground) : 0.f;
        auto stride = strideFor(motion, slope);
        auto supportAhead = dot(support.position - body.position, motion.direction);

        // After a longer step the lead shrinks over a few, not at once.
        auto leadFor = [&](float length)
        {
            auto lead = length * leadShare;
            auto longest = 0.4f * skeleton.scale();
            return lead
                   + 0.6f * std::max(0.f, std::min(supportAhead, longest) - lead);
        };

        auto lead = leadFor(stride);

        // The foot settles on a real tread, and the step is made as long as the
        // body then has to go to be the same way behind it.
        auto plan = [&]
        {
            landing.forwardOfBody = std::clamp(
                supportAhead + stride, lead + 0.25f * stride, lead + stride);
            landing.placement = footingNear(
                swinging, wishFor(motion), motion.direction, slope, ground);

            return localHeight(landing.placement.position)
                   - localHeight(support.position);
        };

        auto rise = plan();
        auto tread = std::min(stride, treadStride * skeleton.scale());

        // Coming onto a stair, no tread is stepped over; the stride is cut short.
        for (auto cut: {0.5f, 0.f})
            if (std::abs(rise) > 0.24f && stride > tread)
            {
                stride = mix(tread, stride, cut);
                lead = leadFor(stride);
                slope = cut > 0.f ? 0.f : std::copysign(1.f, rise);
                rise = plan();
            }

        auto found =
            dot(landing.placement.position - body.position, motion.direction);
        stepRoad = std::max(found - lead, 0.2f * stride);
        landing.forwardOfBody = lead;
        landing.slope = slope;
        landing.wish = wishFor(motion) + motion.direction * stepRoad;
    }
    else
    {
        stepRoad = turningRoad * skeleton.scale();
        landing.forwardOfBody = 0.f;
        landing.slope = 0.f;
        landing.wish = restingPlace(swinging);
        landing.placement =
            footingNear(swinging, landing.wish, body.forward, 0.f, ground);
    }

    auto rise = localHeight(landing.placement.position)
                - localHeight(support.position);
    slopeBefore = slopeNow;
    slopeNow = std::clamp(rise / (fullTreadRise * skeleton.scale()), -1.f, 1.f);

    setClearance(ground);
}

Vec3 Gait::wishFor(const Motion& motion) const
{
    auto sideways = std::abs(dot(motion.direction, body.right()));
    auto width = (0.058f + 0.06f * sideways) * skeleton.scale();
    return body.position + motion.direction * landing.forwardOfBody
           + body.right() * (signOf(swinging) * width);
}

void Gait::steer(const Motion& motion, const GroundHeight& ground)
{
    constexpr auto settledAfter = 0.9f;

    if (progress > settledAfter)
        return;

    auto isMoving = motion.speed > 0.f;
    auto wish = isMoving ? wishFor(motion)
                               + motion.direction * (stepRoad * (1.f - progress))
                         : restingPlace(swinging);

    auto turnedAway = dot(landing.placement.forward, body.forward)
                      < std::cos(turnout + radians(4.f));
    auto hasMoved =
        length(across(wish - landing.wish, body.up)) > 0.02f * skeleton.scale();

    if (!turnedAway && !hasMoved)
        return;

    auto place = footingNear(swinging,
                             wish,
                             isMoving ? motion.direction : body.forward,
                             landing.slope,
                             ground);

    // Too late for the hips to come down to a lower tread than they were going to.
    constexpr auto lowerTreadUntil = 0.7f;
    auto lower = localHeight(landing.placement.position)
                 - localHeight(place.position);

    if (progress > lowerTreadUntil && lower > sameTread * skeleton.scale())
        return;

    auto before = swingingPlacement();
    auto levelWas = groundLevel();

    landing.wish = wish;
    landing.placement = place;

    landingCorrection = {};
    turnCorrection = 0.f;
    levelCorrection = 0.f;
    correctedFrom = progress;

    auto after = swingingPlacement();
    landingCorrection = before.position - after.position;

    auto turn = dot(cross(after.forward, before.forward), body.up);
    turnCorrection = std::asin(std::clamp(turn, -1.f, 1.f));
    levelCorrection = levelWas - groundLevel();
}

void Gait::land()
{
    auto theta = pitchOf(swinging);

    planted[(int) swinging] = landing.placement;
    isStepping = false;
    landedPitch = theta;
    rolledAlready = rollShare(1.f);
    landings.add({swinging, landing.placement.position, pace});
}

void Gait::setClearance(const GroundHeight& ground)
{
    auto size = skeleton.scale();
    clearance = 0.035f * size;

    auto from = localHeight(planted[(int) swinging].position);
    auto to = localHeight(landing.placement.position);

    constexpr auto samples = 9;
    auto rise = riseOf(from, to, size);
    auto fall = std::max(0.f, -rise);
    auto isDown = fall > 0.5f;

    auto groundUnder = [&](const Frame& place, float along)
    { return heightAt(place.position + place.forward * (along * size), ground); };

    for (auto sample = 1; sample + 1 < samples; ++sample)
    {
        auto share = (float) sample / (float) samples;
        auto place = interpolate(planted[(int) swinging],
                                 landing.placement,
                                 swingForward(share, rise));
        auto top = std::min(from, to);

        // Going down, the toes point and carry the heel above the ball.
        auto pointed = std::sin(
            mix(0.65f * toeOffPitch, toeFirstPitch, easeBetween(0.f, 0.8f, share))
            * -fall * walkAmount());

        for (auto along: {-0.04f, 0.08f, 0.19f})
        {
            // Where the foot will stand under the nose of a tread, it has to come
            // past it in any case.
            if (isDown && share > 0.6f
                && groundUnder(landing.placement, along) > to + 0.03f * size)
                continue;

            auto aboveBall = std::max(0.f, skeleton.ballLength() - along * size);
            top = std::max(top, groundUnder(place, along) - aboveBall * pointed);
        }

        auto needed = top + 0.02f * size - easedRise(from, to, share, size);
        clearance = std::max(clearance, needed / std::max(lift(share), 0.35f));
    }

    clearance = std::min(clearance, 0.3f * size);
}

float Gait::localHeight(const Vec3& world) const
{
    return body.pointToLocal(world).y;
}

float Gait::groundLevel() const
{
    auto between = [](float a, float b)
    { return std::min(a, b) + 0.13f * std::abs(a - b); };

    const auto& moving = planted[(int) swinging];
    const auto& support = planted[(int) otherSide(swinging)];
    auto supportHeight = localHeight(support.position);
    auto before = between(localHeight(moving.position), supportHeight);

    if (!isStepping)
        return before;

    auto after = between(supportHeight, localHeight(landing.placement.position));
    auto share = 0.5f * (progress + ease(progress));

    return mix(before, after, share) + levelCorrection * correctionLeft();
}

float Gait::correctionLeft() const
{
    return clamp01((1.f - progress) / (1.f - correctedFrom));
}

float Gait::walkAmount() const
{
    return ease(pace / (fullWalkSpeed * std::sqrt(skeleton.scale())));
}

float Gait::slopeFelt() const
{
    return isStepping ? mix(slopeBefore, slopeNow, ease(progress)) : slopeNow;
}

float Gait::climbLean() const
{
    auto slope = slopeFelt();
    auto lean = slope > 0.f ? radians(11.f) : radians(-1.f);
    return lean * std::abs(slope) * walkAmount();
}

float Gait::armSwing() const
{
    auto forward = std::cos(pi * progress) * walkAmount();
    return swinging == Side::Left ? forward : -forward;
}

float Gait::swingShare() const
{
    return clamp01((progress - bothFeetShare) / (1.f - bothFeetShare));
}

float Gait::pitchOf(Side side) const
{
    auto amount = walkAmount();
    auto onStairPitch = slopeNow > 0.f ? 0.f : toeFirstPitch;
    auto landingPitch =
        mix(heelStrikePitch, onStairPitch, std::abs(slopeNow)) * amount;

    auto toeOff = [&](float slope)
    { return toeOffPitch * (1.f - 0.35f * std::abs(slope)) * amount; };

    if (side != swinging)
    {
        // Rolls up onto the ball as the body goes by.
        if (!isStepping)
            return toeOff(slopeNow) * rollShare(1.f);

        return landedPitch * (1.f - ease(progress / 0.2f))
               + toeOff(slopeNow) * rollShare(progress);
    }

    if (!isStepping)
        return landingPitch;

    auto atLanding = rollShare(1.f);
    auto rolled =
        rolledAlready
        + (rollShare(1.f + progress) - atLanding) / (1.f - atLanding)
              * (1.f - rolledAlready);

    return mix(toeOff(slopeBefore) * rolled,
               landingPitch,
               easeBetween(0.f, 0.8f, swingShare()));
}

float Gait::ankleHeightAt(float pitch) const
{
    auto ankle = skeleton.ankleHeight();
    auto ball = skeleton.ballHeight();

    if (pitch > 0.f)
        return skeleton.heelLength() * std::sin(pitch) + ankle * std::cos(pitch);

    return ball - skeleton.ballLength() * std::sin(pitch)
           + (ankle - ball) * std::cos(pitch);
}

Vec3 Gait::ankleOver(const Frame& placement, float pitch) const
{
    auto pivot =
        pitch > 0.f ? -skeleton.heelLength() : skeleton.ballLength();
    auto arm = pitch > 0.f ? skeleton.ankleHeight()
                           : skeleton.ankleHeight() - skeleton.ballHeight();
    auto along = pivot * (1.f - std::cos(pitch)) - arm * std::sin(pitch);

    return placement.pointAlong(0.f, ankleHeightAt(pitch), along);
}

Frame Gait::swingingPlacement() const
{
    const auto& from = planted[(int) swinging];

    if (!isStepping)
        return from;

    auto share = swingShare();
    auto left = share > 0.f ? correctionLeft() : 0.f;

    auto low = localHeight(from.position);
    auto high = localHeight(landing.placement.position);
    auto size = skeleton.scale();
    auto place = interpolate(
        from, landing.placement, swingForward(share, riseOf(low, high, size)));

    auto local = body.pointToLocal(place.position + landingCorrection * left);
    local.y = easedRise(low, high, share, size) + clearance * lift(share)
              + dot(landingCorrection, body.up) * left;
    place.position = body.pointToWorld(local);

    return place.turnedAbout(body.up, turnCorrection * left);
}

FootState Gait::foot(Side side) const
{
    auto isSwinging = isStepping && side == swinging && swingShare() > 0.f;
    return {side == swinging ? swingingPlacement() : planted[(int) side],
            isSwinging,
            pitchOf(side)};
}

FootTarget Gait::footTarget(Side side) const
{
    auto state = foot(side);
    auto local = body.inverse() * state.placement;
    auto rotation = local.rotation();

    auto target = FootTarget {};
    target.ankle = ankleOver(local, state.pitch);
    target.rotation = rotation * turnX(state.pitch);
    target.toes = state.pitch > 0.f ? target.rotation : rotation;
    target.kneeToward =
        normalize(local.forward + Vec3 {signOf(side) * 0.04f, 0.f, -1.f});
    return target;
}

LowerBodyTargets Gait::lowerBody() const
{
    auto size = skeleton.scale();
    auto amount = walkAmount();
    auto across = std::sin(pi * progress);
    auto swingSign = signOf(swinging);

    auto result = LowerBodyTargets {};

    for (auto side: {Side::Left, Side::Right})
        result.feet[(int) side] = footTarget(side);

    // The hip leads with the leading foot and drops on the unsupported side, and
    // the weight goes over the foot that carries it.
    auto lead = -swingSign * std::cos(pi * progress) * amount;
    result.pelvisRotation =
        turnY(radians(6.f) * lead)
        * turnZ(-swingSign * across * radians(4.f) * amount)
        * turnX(-radians(2.f) * amount - 0.35f * climbLean());

    auto level = groundLevel();
    auto rest = skeleton.restPosition(Joint::Pelvis);
    auto height = level + rest.y - 0.005f * amount * size;

    auto slope = slopeFelt();

    // Forward over the leading foot on the way up.
    result.pelvis = {-swingSign * across * mix(0.03f, 0.018f, amount) * size,
                     0.f,
                     -0.045f * std::max(0.f, slope) * amount * size};

    auto reach = skeleton.legLength() * 0.999f;

    // A climbing knee straightens gently instead of snapping to its stop.
    auto softness =
        (0.0012f + amount * (0.003f + 0.022f * std::abs(slope))) * size;

    for (auto side: {Side::Left, Side::Right})
    {
        const auto& ankle = result.feet[(int) side].ankle;
        auto hip = result.pelvis
                   + result.pelvisRotation
                         * (skeleton.restPosition(jointOn(side, Joint::LeftThigh))
                            - rest);
        auto off = Vec2 {ankle.x - hip.x, ankle.z - hip.z};
        auto up = std::sqrt(std::max(0.01f, reach * reach - lengthSquared(off)));

        height = softMinimum(height, ankle.y + up - hip.y, softness);
    }

    result.pelvis.y = std::max(height, level + 0.55f * size) - hipsHeld;
    return result;
}
} // namespace MissingFigure
