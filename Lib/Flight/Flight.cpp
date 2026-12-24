#include "Flight.h"

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
namespace
{
constexpr auto gravity = 9.81f;

// The world's own step fits in one part.
constexpr auto longestPart = 0.01f;

constexpr auto turnEase = 0.3f;
constexpr auto climbEase = 0.45f;
constexpr auto speedEase = 0.8f;
constexpr auto effortEase = 0.25f;

// A height limit is approached at the rate that would take this long to reach it.
// Below about 7 climbEase it would be overshot.
constexpr auto heightEase = 3.2f;

// Metres per second gained for each metre per second of descent.
constexpr auto speedFromDescent = 0.3f;

// A glide within these looks like one bird's landing.
constexpr auto quickestGlide = 3.f;
constexpr auto longestGlide = 10.f;
constexpr auto mostGlideTurn = 0.6f;
constexpr auto glideSamples = 24;
constexpr auto glidesTried = 8;

// Peak speed over mean speed of an eased descent.
constexpr auto easedPeak = 1.875f;

float angleTo(float yaw, const Vec3& offset)
{
    return std::atan2(dot(offset, leftOf(yaw)), dot(offset, forwardOf(yaw)));
}

Vec3 across(const Vec3& from, const Vec3& to)
{
    return {to.x - from.x, 0.f, to.z - from.z};
}

float mix(float from, float to, float amount)
{
    return from + (to - from) * amount;
}
} // namespace

float FlightLimits::turningRadius() const
{
    return (cruiseSpeed + speedFromDescent * std::max(diveRate, landingRate))
           / turnRate;
}

// Critically damped.
void Flight::Eased::approach(float target, float seconds, float easeSeconds)
{
    auto rate = 1.f / easeSeconds;
    auto away = value - target;
    auto moved = (change + rate * away) * seconds;
    auto left = std::exp(-rate * seconds);

    value = target + (away + moved) * left;
    change = (change - rate * moved) * left;
}

Flight::Flight(const SurfaceNetwork& network,
               const Airspace& airspaceToUse,
               const FlightLimits& limitsToUse)
    : airspace(airspaceToUse)
    , limits(limitsToUse)
    , ground(network, airspaceToUse)
{
}

void Flight::start(const Frame& from, float speedToStartWith)
{
    currentPhase = FlightPhase::Flying;
    position = from.position;
    yaw = std::atan2(-from.forward.x, -from.forward.z);
    turning = {};
    climbing = {};
    forwardSpeed = {speedToStartWith};
    effort = {};
    aim.reset();
}

void Flight::requestLanding()
{
    if (currentPhase != FlightPhase::Flying)
        return;

    currentPhase = FlightPhase::Seeking;
    chooseAim();
}

void Flight::cancelLanding()
{
    if (currentPhase == FlightPhase::Seeking)
        currentPhase = FlightPhase::Flying;
}

std::optional<Vec3> Flight::landingSpot() const
{
    if (currentPhase == FlightPhase::Approaching
        || currentPhase == FlightPhase::Landed)
        return glide.spot();

    return {};
}

std::optional<float> Flight::secondsToLanding() const
{
    if (!landingSpot())
        return {};

    return std::max(0.f, glide.duration() - glideTime);
}

void Flight::step(const FlightInput& input, float seconds)
{
    auto held = FlightInput {std::clamp(input.steer, -1.f, 1.f),
                             std::clamp(input.climb, -1.f, 1.f)};
    auto parts = (int) std::ceil(seconds / longestPart);

    for (auto i = 0; i < parts; ++i)
        advance(held, seconds / (float) parts);
}

void Flight::advance(const FlightInput& input, float seconds)
{
    if (currentPhase == FlightPhase::Seeking && findGlide())
        currentPhase = FlightPhase::Approaching;

    if (currentPhase == FlightPhase::Landed)
        effort.approach(0.f, seconds, effortEase);
    else if (currentPhase == FlightPhase::Approaching)
        glideDown(seconds);
    else if (currentPhase == FlightPhase::Seeking && aim)
        fly(wishToLand(input), seconds);
    else
        fly({-input.steer * limits.turnRate,
             input.climb * (input.climb > 0.f ? limits.climbRate : limits.diveRate)},
            seconds);
}

void Flight::fly(const Wish& wish, float seconds)
{
    auto turnBefore = turning.value;
    auto climbBefore = climbing.value;
    auto speedBefore = forwardSpeed.value;

    turning.approach(keptInside(wish.turnRate), seconds, turnEase);
    climbing.approach(keptBetweenHeights(wish.climbRate), seconds, climbEase);
    forwardSpeed.approach(
        limits.cruiseSpeed - speedFromDescent * climbing.value, seconds, speedEase);

    auto turned = 0.5f * (turnBefore + turning.value) * seconds;
    auto moved = 0.5f * (speedBefore + forwardSpeed.value) * seconds;
    auto risen = 0.5f * (climbBefore + climbing.value) * seconds;

    position += forwardOf(yaw + 0.5f * turned) * moved + Vec3 {0.f, risen, 0.f};
    yaw = std::remainder(yaw + turned, twoPi);

    auto pushing = 1.f - forwardSpeed.value / limits.cruiseSpeed;
    auto lifting = climbing.value / limits.climbRate;
    effort.approach(
        std::clamp(std::max(pushing, lifting), 0.f, 1.f), seconds, effortEase);
}

void Flight::glideDown(float seconds)
{
    glideTime += seconds;

    auto now = glide.at(glideTime);
    position = now.position;
    yaw = std::remainder(now.yaw, twoPi);
    turning = {now.turnRate};
    climbing = {now.climbRate};
    forwardSpeed = {now.speed};

    // Beats against the fall as it slows, and folds before it stands.
    auto left = 1.f - glideTime / glide.duration();
    auto slowed = 1.f - now.speed / limits.cruiseSpeed;
    effort.approach(std::clamp(slowed * std::min(1.f, 4.f * left), 0.f, 1.f),
                    seconds,
                    effortEase);

    if (glideTime >= glide.duration())
        currentPhase = FlightPhase::Landed;
}

// Turning in a full circle towards the middle stays inside for as long as that
// circle does. So the less room it has, the more of that turn is taken.
float Flight::keptInside(float wishedTurnRate) const
{
    auto here = levelOf(position);
    auto middle = airspace.nearestOnLine(here);
    auto homeAngle =
        angleTo(yaw, {middle.x - position.x, 0.f, middle.y - position.z});
    auto side = std::copysign(1.f, homeAngle);

    auto radius = limits.turningRadius();
    auto centre = position + leftOf(yaw) * (side * radius);

    // What is flown before a turn has begun.
    auto delay = 2.f * turnEase * limits.turnRate * radius;
    auto room = airspace.room(levelOf(centre)) - radius - delay;
    auto urgency = std::clamp(1.f - room / radius, 0.f, 1.f);
    auto homeward =
        side * limits.turnRate * std::min(1.f, std::abs(homeAngle) / 0.6f);

    return mix(wishedTurnRate, homeward, urgency);
}

float Flight::keptBetweenHeights(float wishedClimbRate) const
{
    auto least = (airspace.lowest - position.y) / heightEase;
    auto most = (airspace.highest - position.y) / heightEase;
    auto kept = std::clamp(wishedClimbRate, least, most);

    return std::clamp(kept, -limits.diveRate, limits.climbRate);
}

// The ground nearest to where a glide begun now would end.
void Flight::chooseAim()
{
    aim.reset();

    auto best = 0.f;

    for (const auto& spot: ground.spots())
    {
        auto ahead = 0.5f * limits.cruiseSpeed * shortestGlideSeconds(spot.y);
        auto away = length(across(position + forwardOf(yaw) * ahead, spot));

        if (!aim || away < best)
        {
            aim = spot;
            best = away;
        }
    }
}

// Heads for the aim if it can be reached lined up and with room to descend, and
// otherwise flies on until it can.
Flight::Wish Flight::wishToLand(const FlightInput& input)
{
    if (std::abs(input.steer) > 0.1f)
        chooseAim();

    auto offset = across(position, *aim);
    auto angle = angleTo(yaw, offset);
    auto radius = limits.turningRadius();
    auto centre = leftOf(yaw) * std::copysign(radius, angle);
    auto toCentre = lengthSquared(offset - centre);

    // From the end of the turn towards the aim, however far round that is.
    auto straight = std::sqrt(std::max(0.f, toCentre - radius * radius));
    auto needed = 0.55f * limits.cruiseSpeed * shortestGlideSeconds(aim->y);

    if (straight > needed + 3.f)
        comingAround = true;
    else if (straight == 0.f || (std::abs(angle) > halfPi && straight < needed))
        comingAround = false;

    auto homing = comingAround
                      ? std::clamp(2.f * angle, -limits.turnRate, limits.turnRate)
                      : 0.f;

    return {homing * (1.f - std::abs(input.steer)) - input.steer * limits.turnRate,
            -limits.landingRate};
}

// How long the descent from the lowest height takes.
float Flight::shortestGlideSeconds(float groundHeight) const
{
    return std::max(quickestGlide,
                    easedPeak * (airspace.lowest - groundHeight)
                        / limits.landingRate);
}

LandingGlide::Motion Flight::motion() const
{
    return {position, yaw, turning.value, forwardSpeed.value, climbing.value};
}

bool Flight::findGlide()
{
    if (forwardSpeed.value < 0.8f * limits.cruiseSpeed)
        return false;

    struct Found
    {
        float cost = 0.f;
        LandingGlide glide;
    };

    auto found = Vector<Found> {};
    auto from = motion();

    for (const auto& spot: ground.spots())
    {
        auto candidate = LandingGlide {from, spot};

        if (auto cost = glideCost(candidate))
            found.add({*cost, candidate});
    }

    auto tried = std::min(found.size(), glidesTried);
    std::partial_sort(found.begin(),
                      found.begin() + tried,
                      found.end(),
                      [](const Found& a, const Found& b)
                      { return a.cost < b.cost; });

    for (auto i = 0; i < tried; ++i)
    {
        if (isGlideClear(found[i].glide))
        {
            glide = found[i].glide;
            glideTime = 0.f;
            return true;
        }
    }

    return false;
}

// Straight and short is best. Nothing if a bird would not land that way.
std::optional<float> Flight::glideCost(const LandingGlide& candidate) const
{
    auto seconds = candidate.duration();
    auto longest =
        std::max(longestGlide, 1.3f * shortestGlideSeconds(candidate.spot().y));

    if (!(seconds >= quickestGlide && seconds <= longest))
        return {};

    auto mostTurned = 0.f;

    // The end first: it rules out most spots.
    for (auto i = glideSamples; i > 0; --i)
    {
        auto now = candidate.at(seconds * (float) i / (float) glideSamples);
        auto turned = std::abs(now.yaw - yaw);

        if (turned > mostGlideTurn || std::abs(now.turnRate) > limits.turnRate
            || now.climbRate < -limits.landingRate
            || now.climbRate > limits.climbRate
            || now.position.y < candidate.spot().y - 0.001f)
            return {};

        mostTurned = std::max(mostTurned, turned);
    }

    return mostTurned + 0.05f * seconds;
}

bool Flight::isGlideClear(const LandingGlide& candidate) const
{
    for (auto i = 1; i <= glideSamples; ++i)
    {
        auto now =
            candidate.at(candidate.duration() * (float) i / (float) glideSamples);

        if (airspace.room(levelOf(now.position)) < 0.f
            || !ground.isOpenSky(now.position))
            return false;
    }

    return true;
}

float Flight::bank() const
{
    return std::atan(-turning.value * forwardSpeed.value / gravity);
}

Frame Flight::frame() const
{
    auto pitch = std::atan2(climbing.value, limits.cruiseSpeed);
    auto level = forwardOf(yaw);
    auto forward = level * std::cos(pitch) + Vec3 {0.f, std::sin(pitch), 0.f};
    auto pitched = Frame::fromUpAndForward(position, {0.f, 1.f, 0.f}, level);
    auto lean = bank();

    pitched.up = cross(pitched.right(), forward);
    pitched.forward = forward;

    return Frame::fromUpAndForward(position,
                                   pitched.up * std::cos(lean)
                                       + pitched.right() * std::sin(lean),
                                   forward);
}
} // namespace MissingFigure
