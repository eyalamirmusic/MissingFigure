#include "FieldsCrossing.h"

#include "FieldsFlight.h"

#include <Figures/Curves.h>

#include <cmath>
#include <utility>

namespace MissingFigure
{
namespace
{
// Where the way down may be asked for, and how it is flown.
constexpr auto nearest = 25.f;
constexpr auto farthest = 95.f;
constexpr auto highestStart = 62.f;
constexpr auto widestTurn = radians(60.f);

constexpr auto crossingSpeed = 10.5f;
constexpr auto deepest = -5.5f;
constexpr auto climbOutSeconds = 5.f;
constexpr auto climbOutMetres = 66.f;

// Either side of straight across, so that the way bends evenly.
constexpr auto bend = radians(17.f);

// Of the light field, from as it lies to as good as the bird.
constexpr auto closeInSeconds = 1.1f;
constexpr auto birdLength = 3.f;

constexpr auto backAtRidge = 45.f;

const auto worldUp = Vec3 {0.f, 1.f, 0.f};

Vec3 levelled(const Vec3& way)
{
    return normalize(Vec3 {way.x, 0.f, way.z});
}

Vec3 acrossGap()
{
    const auto& gap = fieldsGap();
    return levelled(gap.light.frame.position - gap.dark.frame.position);
}

Vec3 turnedLeft(const Vec3& way, float angle)
{
    return turnY(angle) * way;
}

Vec3 wayIn()
{
    return turnedLeft(acrossGap(), -bend);
}

Vec3 wayOut()
{
    return turnedLeft(acrossGap(), bend);
}

Vec3 endOfClimb()
{
    auto end = fieldsGap().light.frame.position + wayOut() * climbOutMetres;
    end.y = fieldsWings().airspace.lowest + 4.f;
    return end;
}

// Over the day river and round, down at the gap and on into the black.
Vector<Vec3> darkWay()
{
    const auto& gap = fieldsGap().dark.frame.position;
    auto ridge = fieldsTakeOff().position;
    auto in = wayIn();

    // First where someone on the ridge has them against the sky.
    return {ridge + Vec3 {-42.f, 7.f, 0.f},
            {-80.f, 26.f, -196.f},
            {-114.f, 34.f, -162.f},
            {-126.f, 34.f, -110.f},
            {-112.f, 34.f, -55.f},
            gap - in * 62.f + Vec3 {0.f, 31.f, 0.f},
            gap - in * 26.f + Vec3 {0.f, 15.f, 0.f},
            gap,
            gap + in * 9.f + Vec3 {0.f, -5.f, 0.f},
            gap + in * 24.f + Vec3 {0.f, -8.f, 0.f}};
}

// How far along it they wait for whoever has not started down.
constexpr auto beforeGap = 84.f;

Vector<Vec3> lightWay()
{
    auto end = endOfClimb();
    auto ridge = fieldsTakeOff().position;

    return {end,
            end + wayOut() * 30.f,
            {128.f, 34.f, -75.f},
            {125.f, 34.f, -125.f},
            {92.f, 34.f, -170.f},
            {48.f, 32.f, -198.f},
            ridge + Vec3 {4.f, 25.f, 0.f},
            ridge + Vec3 {-30.f, 26.f, 4.f}};
}

BirdLook farLook(BirdLook look)
{
    look.detail = BirdDetail::Far;
    return look;
}
} // namespace

FieldsCrossing::FieldsCrossing()
    : darkField(fieldsGapLid(fieldsGap().dark, firstObject))
    , lightField(fieldsGapLid(fieldsGap().light, firstObject + 1))
    , darkFlock(farLook(BirdLook::dark(firstObject + 10)), darkWay())
    , lightFlock(farLook(BirdLook::light(firstObject + 20)), lightWay())
{
    now.field = fieldsGap().light.frame;
    before = now;
}

std::optional<EnclosedSky> FieldsCrossing::takeEnclosedSky()
{
    return std::exchange(isNew, false) ? enclosed : std::nullopt;
}

bool FieldsCrossing::isWayDown(const PlayablePlace& place,
                               const PlayerInput& input) const
{
    constexpr auto dive = -0.5f;

    auto isAsked =
        (input.shouldInteract && !wasInteracting) || input.move.y < dive;

    if (!isAsked || now.open < 1.f
        || place.flyingPlayer()->flight().phase() == FlightPhase::Approaching)
        return false;

    auto body = place.playerFrame();
    auto toGap = fieldsGap().dark.frame.position - body.position;
    toGap.y = 0.f;
    auto metres = length(toGap);

    return metres > nearest && metres < farthest && body.position.y < highestStart
           && dot(toGap, body.forward) > std::cos(widestTurn) * metres
           && dot(toGap, wayIn()) > 0.f;
}

void FieldsCrossing::goDown(const PlayablePlace& place)
{
    const auto& flyer = *place.flyingPlayer();
    const auto& gap = fieldsGap();
    auto from = flyer.body().position + worldUp * flyer.birdHeight();
    auto into = gap.dark.frame.position;
    auto up = gap.light.frame.position;
    auto middle = (into + up) * 0.5f;
    middle.y = deepest;

    auto fall = from.y - into.y;
    auto down = std::max({distance(from, into) * 1.1f / 13.f, fall / 6.f, 1.5f});
    auto half = distance(into, up) * 0.5f / crossingSpeed;

    knots[0] = {0.f, from, flyer.velocity()};
    knots[1] = {down, into, wayIn() * crossingSpeed + worldUp * -6.f};
    knots[2] = {down + half, middle, acrossGap() * crossingSpeed};
    knots[3] = {down + 2.f * half, up, wayOut() * crossingSpeed + worldUp * 6.f};
    knots[4] = {knots[3].seconds + climbOutSeconds,
                endOfClimb() + worldUp * flyer.birdHeight(),
                wayOut() * fieldsWings().limits.cruiseSpeed};

    crossingSeconds = 0.f;
    bank = flyer.flight().bank();
    effort = flyer.wingEffort();
    current = Stage::Crossing;
}

FieldsCrossing::Course FieldsCrossing::courseAt(float seconds) const
{
    auto piece = 0;

    while (piece < 3 && seconds > knots[piece + 1].seconds)
        ++piece;

    const auto& from = knots[piece];
    const auto& to = knots[piece + 1];
    auto whole = to.seconds - from.seconds;
    auto t = clamp01((seconds - from.seconds) / whole);
    auto leaving = from.velocity * whole;
    auto arriving = to.velocity * whole;
    auto away = to.place - from.place;
    auto square = away * 3.f - leaving * 2.f - arriving;
    auto cube = away * -2.f + leaving + arriving;

    return {from.place + (leaving + (square + cube * t) * t) * t,
            (leaving + (square * 2.f + cube * (3.f * t)) * t) / whole,
            (square * 2.f + cube * (6.f * t)) / (whole * whole)};
}

void FieldsCrossing::flyAcross(PlayablePlace& place, float seconds)
{
    constexpr auto gravity = 9.81f;
    constexpr auto bankSeconds = 0.35f;
    constexpr auto levelOutSeconds = 1.2f;

    crossingSeconds += seconds;
    auto end = knots[4].seconds;
    auto course = courseAt(crossingSeconds);
    auto toEnd = ease((end - crossingSeconds) / levelOutSeconds);
    auto right = cross(levelled(course.velocity), worldUp);
    auto lean = std::atan(dot(course.acceleration, right) / gravity);

    // Gliding down and through, beating up out of it.
    auto rising = clamp01(course.velocity.y / 6.f) * 0.9f;
    auto eased = 1.f - std::exp(-seconds / bankSeconds);
    bank = mix(bank, lean, eased);
    effort = mix(effort, rising, eased);

    auto height = place.flyingPlayer()->birdHeight();
    place.guideFlight({.position = course.place - worldUp * height,
                       .velocity = course.velocity,
                       .bank = bank * toEnd,
                       .effort = effort * toEnd});

    auto isUnder = crossingSeconds > knots[2].seconds;
    place.divideInk(
        isUnder ? InkDivide::everywhere()
                : InkDivide::beyond({0.f, FieldsGap::surface, 0.f}, worldUp * -1.f));

    stepLightField(course);

    if (crossingSeconds >= end)
        current = Stage::Light;
}

void FieldsCrossing::stepLightField(const Course& course)
{
    const auto& lying = fieldsGap().light;
    auto toOpen = knots[3].seconds - crossingSeconds;

    if (toOpen >= closeInSeconds)
        return;

    auto way = normalize(course.velocity);
    auto bird = Frame::fromUpAndForward(
        course.place, normalize(worldUp - way * way.y), way);
    auto closed = ease(1.f - toOpen / closeInSeconds);
    auto asBird = birdLength / length(lying.tile.beak - lying.tile.tail);

    now.field = interpolate(lying.frame, bird, closed);
    now.fieldSize = toOpen > 0.f ? mix(1.f, asBird * 0.8f, closed) : 0.f;
}

void FieldsCrossing::follow(const PlayablePlace& place)
{
    auto here = levelOf(place.playerFrame().position);
    auto isOut = current == Stage::Dark
                 || (current == Stage::Crossing
                     && crossingSeconds <= knots[2].seconds);
    auto& path = isOut ? out : back;

    // Both come to where one becomes the other.
    if (!isOut && back.points().empty() && !out.points().empty())
        back.add(out.points().back());

    constexpr auto between = 3.f;

    if (path.points().empty() || length(here - path.points().back()) > between)
        path.add(here);

    if (current != Stage::Light || out.points().empty()
        || length(here - out.points()[0]) > backAtRidge)
        return;

    current = Stage::Enclosed;
    auto crossedAt = back.points()[0];

    if (auto outline = skyBetween(out, back); !outline.empty())
    {
        enclosed = {std::move(outline), crossedAt};
        isNew = true;
    }
}

void FieldsCrossing::startAgain(PlayablePlace& place)
{
    current = Stage::Dark;
    out.clear();
    back.clear();
    place.divideInk({});
}

void FieldsCrossing::step(PlayablePlace& place,
                          const PlayerInput& input,
                          float seconds)
{
    constexpr auto openSeconds = 1.5f;

    before = now;

    const auto& flyer = *place.flyingPlayer();

    if (!place.isInAir())
    {
        // What is left of the wings folds in the inks it came with.
        if (flyer.form() == 0.f || current == Stage::Dark)
            startAgain(place);
    }
    else
    {
        if (current == Stage::Dark && isWayDown(place, input))
            goDown(place);

        if (current == Stage::Crossing)
            flyAcross(place, seconds);

        follow(place);
    }

    auto isThrough =
        current == Stage::Crossing && crossingSeconds > knots[3].seconds;
    auto isOpen =
        place.isInAir() && !isThrough
        && (current == Stage::Dark || current == Stage::Crossing);
    auto most = seconds / openSeconds;
    now.open += std::clamp((isOpen ? 1.f : 0.f) - now.open, -most, most);

    if (current != Stage::Crossing)
    {
        now.field = fieldsGap().light.frame;

        if (now.fieldSize < 1.f)
            before.field = now.field;

        now.fieldSize = std::min(now.fieldSize + most, 1.f);
    }

    stepFlocks(place, isThrough, seconds);
    wasInteracting = input.shouldInteract;
}

void FieldsCrossing::stepFlocks(const PlayablePlace& place,
                                bool isThrough,
                                float seconds)
{
    // They gather beyond the ridge for whoever is on the ground.
    constexpr auto gathering = 10.f;

    auto body = place.playerFrame().position;
    auto isLight =
        isThrough || current == Stage::Light || current == Stage::Enclosed;
    auto wayDown = darkFlock.way().length();
    auto limit = !place.isInAir()             ? gathering
                 : current == Stage::Crossing ? wayDown
                                              : wayDown - beforeGap;
    auto isAhead =
        darkFlock.metresAlong() > (place.isInAir() ? wayDown - 1.f : 40.f);

    darkFlock.step(body, !isLight && !isAhead, limit, seconds);
    lightFlock.step(
        body, place.isInAir() && isLight, lightFlock.way().length(), seconds);
}

void FieldsCrossing::bend(float blend,
                          const Vec3& player,
                          const Vec3& eye,
                          Vector<MeshData>& meshes)
{
    auto lay =
        [](const MeshData& field, const Frame& frame, float size, MeshData& mesh)
    {
        mesh = {};

        if (size <= 0.f)
            return;

        mesh.append(field);

        for (auto& vertex: mesh.vertices)
        {
            vertex.position = frame.pointToWorld(vertex.position * size);
            vertex.normal = frame.directionToWorld(vertex.normal);
            vertex.markDirection = frame.directionToWorld(vertex.markDirection);
        }
    };

    auto open = ease(mix(before.open, now.open, blend));
    lay(darkField, fieldsGap().dark.frame, 1.f - open, meshes[0]);
    lay(lightField,
        interpolate(before.field, now.field, blend),
        mix(before.fieldSize, now.fieldSize, blend),
        meshes[1]);

    darkFlock.bend(blend, {player, eye}, meshes[2]);
    lightFlock.bend(blend, {player, eye}, meshes[3]);
}

Vector<Vec3> fieldsCrossingFlight()
{
    auto down = fieldsGap().dark.frame.position;

    return {{-85.f, 40.f, -195.f},
            {-122.f, 38.f, -130.f},
            {-105.f, 36.f, -45.f},
            {down.x, 5.f, down.z},
            {130.f, 38.f, -75.f},
            {122.f, 38.f, -140.f},
            {84.f, 38.f, -182.f},
            {30.f, 38.f, -208.f},
            {-20.f, 40.f, -212.f}};
}
} // namespace MissingFigure
