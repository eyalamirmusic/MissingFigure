#include "LizardGait.h"

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
namespace
{
constexpr auto strideLength = 0.96;

// The part of a stride a foot spends on the ground.
constexpr auto duty = 0.62;

// How far ahead of its resting place a foot lands, and how far behind it leaves.
constexpr auto lead = (float) (strideLength * duty * 0.5);

constexpr auto swingHeight = 0.12f;
constexpr auto secondsToRest = 0.3f;
constexpr auto distanceToLeaveRest = 0.1f;
constexpr auto bendDistance = 0.45f;
constexpr auto tightestBend = 0.85f;

// Turning on the spot steps as if the feet had walked round this far out.
constexpr auto turnRadius = 0.6f;

// Diagonal pairs share a phase. A little past landing, so that a standing animal has
// one forefoot well forward and all four down.
constexpr double phaseOffsets[] = {0.05, 0.55, 0.55, 0.05};

constexpr Vec2 restingPlaces[] = {
    {-0.47f, 0.62f}, {0.47f, 0.62f}, {-0.50f, -0.45f}, {0.50f, -0.45f}};

float outward(int limb)
{
    return limb % 2 == 0 ? -1.f : 1.f;
}

Vec2 toesHeading(int limb)
{
    auto isFore = limb < 2;
    auto angle = isFore ? radians(24.f) : radians(38.f);
    return {outward(limb) * std::sin(angle), std::cos(angle)};
}

Vec2 turned(const Vec2& value, float angle)
{
    auto cosine = std::cos(angle);
    auto sine = std::sin(angle);
    return {value.x * cosine - value.y * sine, value.x * sine + value.y * cosine};
}

// Where a point beside the body now lies, given how the body has moved since.
Vec2 carriedBy(const LizardStep& moved, const Vec2& offset)
{
    auto isStraight = std::abs(moved.turn) < 1.e-4f;
    auto back = isStraight ? Vec2 {0.f, moved.distance}
                           : Vec2 {1.f - std::cos(moved.turn), std::sin(moved.turn)}
                                 * (moved.distance / moved.turn);
    return turned(offset, -moved.turn) - back;
}

struct Foothold
{
    LizardGround ground;
    Vec3 heading;
};

Foothold
    footholdAt(const LizardSurface& surface, const Vec2& offset, const Vec2& heading)
{
    constexpr auto reach = 0.05f;

    auto ground = surface(offset);
    auto ahead = surface(offset + heading * reach).position - ground.position;
    auto along = ahead - ground.normal * dot(ahead, ground.normal);
    return {ground, normalize(along)};
}

float smooth(float amount)
{
    return amount * amount * (3.f - 2.f * amount);
}
} // namespace

double LizardGait::stridePosition(int limb) const
{
    return travelled / strideLength + phaseOffsets[limb];
}

double LizardGait::distanceToEvent(int limb, bool isForward) const
{
    const auto& phase = phases[limb];
    auto event = phase.cycle;

    if (isForward)
        event += phase.isSwinging ? 1.0 : duty;
    else
        event += phase.isSwinging ? duty : 0.0;

    auto strides = event - stridePosition(limb);
    return std::max(0.0, (isForward ? strides : -strides) * strideLength);
}

void LizardGait::stand(const LizardSurface& surface)
{
    travelled = 0.0;
    rest = 1.f;
    pathBend = 0.f;
    plantCount = 0;

    for (auto limb = 0; limb < lizardLimbCount; ++limb)
    {
        // Not as far apart as in mid-stride.
        auto inStance = (float) (phaseOffsets[limb] / duty);
        auto offset =
            restingPlaces[limb] + Vec2 {0.f, lead * (0.4f - 0.8f * inStance)};
        auto hold = footholdAt(surface, offset, toesHeading(limb));
        phases[limb] = {.known = hold.ground, .knownHeading = hold.heading};
    }

    placeFeet(surface);
}

void LizardGait::addPlant(int limb, const LizardGround& ground, float strength)
{
    if (plantCount < mostPlants)
        plants[plantCount++] = {(LizardLimb) limb, ground, strength};
}

void LizardGait::crossEvent(int limb,
                            bool isForward,
                            const LizardSurface& surface,
                            const LizardStep& stillToGo)
{
    auto& phase = phases[limb];

    if (!phase.isSwinging)
    {
        phase.isSwinging = true;
        phase.startIsKnown = isForward;
        phase.cycle -= isForward ? 0.0 : 1.0;
        return;
    }

    auto landing = restingPlaces[limb] + Vec2 {0.f, isForward ? lead : -lead};
    auto hold = footholdAt(surface,
                           carriedBy(stillToGo, landing),
                           turned(toesHeading(limb), -stillToGo.turn));

    phase.isSwinging = false;
    phase.cycle += isForward ? 1.0 : 0.0;
    phase.known = hold.ground;
    phase.knownHeading = hold.heading;
    addPlant(limb, hold.ground, 1.f);
}

void LizardGait::advance(const LizardSurface& surface, const LizardStep& step)
{
    plantCount = 0;

    auto effort = std::abs(step.distance) + std::abs(step.turn) * turnRadius;

    if (effort <= 0.f)
    {
        auto wasSettled = isSettled();
        rest = std::min(1.f, rest + std::max(0.f, step.seconds) / secondsToRest);
        placeFeet(surface);

        if (!wasSettled && isSettled())
            for (auto limb = 0; limb < lizardLimbCount; ++limb)
                if (phases[limb].isSwinging)
                    addPlant(limb, feet[limb].ground, 0.5f);

        return;
    }

    auto isForward = step.distance >= 0.f;
    auto direction = isForward ? 1.0 : -1.0;
    auto left = (double) effort;
    auto bendToward = std::clamp(
        step.turn / effort * (float) direction, -tightestBend, tightestBend);

    rest = std::max(0.f, rest - effort / distanceToLeaveRest);

    while (true)
    {
        auto next = 0;

        for (auto limb = 1; limb < lizardLimbCount; ++limb)
            if (distanceToEvent(limb, isForward) < distanceToEvent(next, isForward))
                next = limb;

        auto toEvent = distanceToEvent(next, isForward);
        auto moved = std::min(left, toEvent);
        travelled += moved * direction;
        left -= moved;
        pathBend += (bendToward - pathBend)
                    * (1.f - std::exp(-(float) moved / bendDistance));

        if (left <= 0.0 && moved < toEvent)
            break;

        auto part = (float) (left / (double) effort);
        crossEvent(next,
                   isForward,
                   surface,
                   {.distance = step.distance * part, .turn = step.turn * part});
    }

    placeFeet(surface);
}

void LizardGait::placeFeet(const LizardSurface& surface)
{
    for (auto limb = 0; limb < lizardLimbCount; ++limb)
    {
        const auto& phase = phases[limb];
        auto& result = feet[limb];

        if (!phase.isSwinging)
        {
            result = {phase.known, phase.knownHeading, 0.f};
            continue;
        }

        auto progress =
            (float) ((stridePosition(limb) - phase.cycle - duty) / (1.0 - duty));
        progress = std::clamp(progress, 0.f, 1.f);
        auto amount = smooth(progress);

        // The end that is not remembered goes by where the body, keeping to its
        // path, will be when the foot comes down, or was when it left.
        constexpr auto swingDistance = (float) (strideLength * (1.0 - duty));
        auto ahead =
            (phase.startIsKnown ? 1.f - progress : -progress) * swingDistance;
        auto pathToHere = LizardStep {.distance = -ahead, .turn = -ahead * pathBend};
        auto reach = Vec2 {0.f, phase.startIsKnown ? lead : -lead};
        auto other = footholdAt(surface,
                                carriedBy(pathToHere, restingPlaces[limb] + reach),
                                turned(toesHeading(limb), -pathToHere.turn));
        auto known = Foothold {phase.known, phase.knownHeading};
        const auto& start = phase.startIsKnown ? known : other;
        const auto& end = phase.startIsKnown ? other : known;

        result.ground.position =
            lerp(start.ground.position, end.ground.position, amount);
        result.ground.normal =
            normalize(lerp(start.ground.normal, end.ground.normal, amount));
        result.heading = normalize(lerp(start.heading, end.heading, amount));
        result.height = swingHeight * std::sin(pi * progress) * (1.f - rest);
    }
}

Span<const LizardFootPlant> LizardGait::footPlants() const
{
    return {plants.data(), (std::size_t) plantCount};
}

bool LizardGait::isPlanted(LizardLimb limb) const
{
    return isSettled() || !phases[(int) limb].isSwinging;
}

float LizardGait::strideAngle() const
{
    auto cycles = travelled / strideLength + phaseOffsets[0];
    return (float) (cycles - std::floor(cycles)) * twoPi;
}
} // namespace MissingFigure
