#include "CourtPeople.h"

#include "CourtGround.h"

#include <Figures/Curves.h>

#include <algorithm>
#include <cassert>
#include <cmath>
#include <utility>

namespace MissingFigure
{
namespace
{
// Between the middles of two people, and of someone and the player.
constexpr auto leastRoom = 0.52f;
constexpr auto roomForPlayer = 0.47f;

// To the side, for someone coming the other way, and how fast.
constexpr auto passingRoom = 0.74f;
constexpr auto asideSpeed = 0.55f;
constexpr auto patience = 1.5f;

constexpr auto gathering = 1.1f;
constexpr auto braking = 1.3f;

// To leave the picture's pose, and what is left to walk when taking it up again.
constexpr auto wakingSeconds = 0.9f;
constexpr auto settlingMetres = 0.4f;

constexpr auto mouthfulSeconds = 5.5;
constexpr auto hearing = 14.f;

struct WalkPlan
{
    std::string id;
    Vector<RouteStop> stops;
    float speed = 0.9f;
    float delay = 0.f;
    float period = CourtPeople::dayLength;
    float pauseAtStart = 1.5f;
    float pauseAtEnd = 1.5f;
    bool isLoop = false;
    float turnDistance = 0.5f;
};

// Ways through the figures' own places on the suggested routes. The two on the shared
// stair keep apart because C, who sets out first, stays ahead on the way out and
// behind on the way back.
Vector<WalkPlan> walkPlans()
{
    constexpr auto still = CourtPeople::stillness;

    return {
        {.id = "C1",
         .stops = {courtStop("top.foot.C", {-3.7f, 31.8f, 2.f}),
                   courtStop("top.stair.C", {-1.75f, 31.8f, 3.5f}),
                   courtStop("top.stair.C", {1.8f, 31.f, 7.f}),
                   courtStop("top.landing.C", {9.4f, 31.f, 14.f})},
         .speed = 1.f,
         .delay = still,
         .period = 30.f,
         .pauseAtEnd = 5.5f},
        {.id = "B4",
         .stops = {courtStop("top.head.B", {-4.25f, 34.7f, 0.2f}),
                   courtStop("top.stair.B", {-1.25f, 34.9f, 3.9f}),
                   courtStop("top.stair.B", {-1.f, 34.7f, 4.6f}),
                   courtStop("top.stair.B", {1.6f, 32.f, 6.8f}),
                   courtStop("top.stair.B.low", {4.f, 31.7f, 10.f}),
                   courtStop("top.foot.B", {7.75f, 31.5f, 13.6f})},
         .speed = 0.85f,
         .delay = still + 1.3f,
         .period = 30.f,
         .pauseAtEnd = 0.8f},
        {.id = "C2",
         .stops = {courtStop("right.underside", {7.2f, 13.f, 8.f}),
                   courtStop("right.underside", {7.4f, 10.2f, 5.75f}),
                   // No lower, which is head height for those behind the landing.
                   courtStop("right.wall", {7.5f, 7.6f, 2.75f}),
                   courtStop("right.wall", {8.95f, 7.f, 2.75f})},
         .speed = 0.8f,
         .delay = still + 4.f,
         .period = 30.f},
        {.id = "B1",
         .stops = {courtStop("couple.floor", {-10.25f, 40.f, -4.5f}),
                   courtStop("couple.floor", {-10.25f, 40.5f, -4.8f}),
                   courtStop("couple.floor", {-10.25f, 43.f, -4.2f}),
                   courtStop("couple.floor", {-10.25f, 48.6f, -4.2f}),
                   courtStop("couple.floor", {-10.25f, 48.9f, 2.6f}),
                   courtStop("couple.floor", {-10.25f, 41.4f, 2.6f})},
         .speed = 0.85f,
         .delay = still + 3.f,
         .period = 20.f,
         .isLoop = true,
         .turnDistance = 1.1f},
        {.id = "B5",
         .stops = {courtStop("recess.foot", {7.2f, 13.9f, 2.5f}),
                   courtStop("recess.stair", {5.f, 21.75f, 2.5f}),
                   courtStop("corner.wall", {5.f, 24.2f, 2.5f}),
                   courtStop("corner.wall", {5.f, 24.2f, 4.9f}),
                   courtStop("corner.wall.side", {5.f, 22.4f, 5.f})},
         .speed = 0.75f,
         .delay = still + 5.f,
         .period = 30.f},
        {.id = "B6",
         .stops = {courtStop("left.underside", {0.f, 8.3f, -5.f}),
                   courtStop("left.underside", {0.f, 4.2f, -5.4f}),
                   courtStop("left.wall.head", {0.f, 1.5f, -5.4f}),
                   courtStop("left.wall", {0.f, -4.f, -3.f}),
                   courtStop("left.wall", {0.f, -4.8f, 0.5f})},
         .speed = 0.75f,
         .delay = still + 6.f,
         .period = 30.f},
        {.id = "A2",
         .stops = {courtStop("left.landing", {-14.6f, 15.f, -1.4f}),
                   courtStop("left.landing", {-29.f, 15.f, -1.4f}),
                   courtStop("left.landing", {-31.f, 15.f, -4.f})},
         .speed = 0.95f,
         .delay = still + 9.f},
        {.id = "A3",
         .stops = {courtStop("left.landing.edge", {-12.1f, 15.f, -3.1f}),
                   courtStop("left.stair", {-10.2f, 14.f, -1.3f}),
                   courtStop("left.stair", {-8.3f, 12.f, -0.95f}),
                   courtStop("left.stair", {-4.f, 8.f, -1.3f}),
                   courtStop("corner.landing", {1.5f, 6.f, -3.f}),
                   courtStop("corner.landing", {4.6f, 6.f, -3.6f})},
         .speed = 0.95f,
         .delay = still + 3.5f,
         .period = 30.f,
         .pauseAtEnd = 1.f},
        {.id = "A4",
         .stops = {courtStop("right.foot", {8.8f, 9.f, 0.5f}),
                   courtStop("right.stair.low", {8.8f, 10.f, 3.6f}),
                   courtStop("right.stair", {8.4f, 11.f, 5.4f}),
                   courtStop("right.stair", {5.75f, 13.f, 7.6f}),
                   courtStop("right.stair", {5.75f, 16.f, 9.35f}),
                   courtStop("right.stair", {6.1f, 20.f, 14.f}),
                   courtStop("upper.landing", {8.6f, 21.f, 17.f}),
                   courtStop("upper.landing", {10.4f, 21.f, 19.f})},
         .speed = 0.9f,
         .delay = still + 8.f},
    };
}

struct LookPlan
{
    std::string id;
    float headTurn = 0.f;
    float headNod = 0.f;
    float period = 20.f;
    float from = 8.f;
    float seconds = 5.f;
};

const Vector<LookPlan>& lookPlans()
{
    static const auto plans = Vector<LookPlan> {
        {"A5", radians(-35.f), radians(4.f), 20.f, 9.f, 6.f},
        {"A6", radians(8.f), radians(9.f), 15.f, 6.f, 5.f},
        {"B3", radians(30.f), radians(-6.f), 30.f, 13.f, 7.f}};

    return plans;
}

float remainderOf(double value, double divisor)
{
    return (float) (value - std::floor(value / divisor) * divisor);
}

Frame between(const Frame& from, const Frame& to, float amount)
{
    return from == to ? to : interpolate(from, to, amount);
}

FigurePose between(const FigurePose& from, const FigurePose& to, float amount)
{
    return from == to ? to : interpolate(from, to, amount);
}

// As far to the right as the ground there allows.
Frame besideRoute(const Frame& frame, float aside)
{
    if (aside == 0.f)
        return frame;

    const auto& ground = playersGround();
    auto point = ground.closestTo(frame, 0.1f);

    if (!point)
        return frame;

    auto way = patchDirection(ground.axesAt(*point),
                              frame.right() * std::copysign(1.f, aside));
    return ground.walk(*point, way, std::abs(aside)).carried * frame;
}
} // namespace

BodyLine BodyLine::of(const Frame& frame, float scale)
{
    return {frame.position + frame.up * (0.35f * scale),
            frame.position + frame.up * (1.5f * scale)};
}

Vec3 wayBetween(const BodyLine& from, const BodyLine& to)
{
    auto a = from.high - from.low;
    auto b = to.high - to.low;
    auto apart = from.low - to.low;
    auto aa = dot(a, a);
    auto bb = dot(b, b);
    auto ab = dot(a, b);
    auto aApart = dot(a, apart);
    auto bApart = dot(b, apart);
    auto spread = aa * bb - ab * ab;

    auto s = spread > 1.e-6f ? clamp01((ab * bApart - aApart * bb) / spread) : 0.f;
    auto t = clamp01((ab * s + bApart) / bb);
    s = clamp01((ab * t - aApart) / aa);

    return to.low + b * t - (from.low + a * s);
}

CourtPeople::Person::Person(const RelativityFigure& description)
    : posed(description)
    , figure(posed.figure())
{
    current.placement = description.frame;
    current.pose = posed.pose();

    if (hasProp(description.activity))
        current.prop = posed.propFrame();

    previous = current;
}

CourtPeople::CourtPeople(Vector<MeshData>& meshes)
    : paces(peoplesGround())
{
    for (const auto& description: relativityScene().figures)
    {
        // The player.
        if (description.id == "A1")
            continue;

        auto& person = people.create(description);
        person.bodyMesh = meshes.size();
        meshes.add(person.posed.mesh());

        if (description.propObjectId != 0)
        {
            person.propMesh = meshes.size();
            meshes.add(person.posed.prop());
        }
    }

    planWalks();
    planLooks();
    measureRounds();
}

void CourtPeople::planWalks()
{
    for (const auto& plan: walkPlans())
    {
        auto index = people.getIndexIf([&](const Person& person)
                                       { return person.posed.description().id
                                                == plan.id; });
        auto& person = people[index];
        auto kind = plan.isLoop ? RouteKind::Loop : RouteKind::ThereAndBack;
        auto route =
            Route {peoplesGround(), plan.stops, kind, plan.turnDistance};
        assert(route.isValid());

        // Passed twice on a way there and back, but only once in this direction.
        const auto& at = person.posed.description().frame;
        auto nearest = 1.e9f;
        auto home = 0.0;

        for (auto metres = 0.0; metres < (double) route.length(); metres += 0.005)
        {
            auto frame = route.frameAt(metres);
            auto away = distance(frame.position, at.position);

            if (away < nearest && dot(frame.forward, at.forward) > 0.6f)
            {
                nearest = away;
                home = metres;
            }
        }

        person.walk.emplace(Walk {route,
                                  plan.speed,
                                  plan.delay,
                                  plan.period,
                                  home,
                                  plan.pauseAtStart,
                                  plan.pauseAtEnd,
                                  plan.isLoop});
    }

    for (auto index = 0; index < people.size(); ++index)
    {
        const auto& about = people[index].posed.description();

        for (auto other = 0; other < index; ++other)
        {
            const auto& leader = people[other].posed.description();

            if (about.companionId != leader.id || !people[other].walk)
                continue;

            people[index].beside = other;
            people[index].offset = leader.frame.inverse() * about.frame;
        }
    }
}

void CourtPeople::planLooks()
{
    for (const auto& plan: lookPlans())
        for (auto& person: people)
        {
            auto about = person.posed.description();

            if (about.id != plan.id)
                continue;

            about.bearing.headTurn += plan.headTurn;
            about.bearing.headNod += plan.headNod;
            person.otherPose = PosedFigure {about}.pose();
            person.lookPeriod = plan.period;
            person.lookFrom = plan.from;
            person.lookSeconds = plan.seconds;
        }
}

void CourtPeople::measureRounds()
{
    constexpr auto step = 1.f / 60.f;

    for (auto index = 0; index < people.size(); ++index)
    {
        if (!people[index].walk)
            continue;

        auto before = people[index];
        auto& person = people[index];
        person.isOut = true;

        while (person.isOut && person.roundLength < dayLength * 2.f)
        {
            auto halt = nextHalt(person);
            auto patch = person.walk->route
                             .pointAt(person.walk->home + person.walked)
                             .patch;
            auto wanted = person.walk->speed * paces.shareOn(patch);
            auto left = (float) (halt - person.walked);
            wanted = std::min(wanted, std::sqrt(2.f * braking * left) + 0.02f);
            person.pace += std::min(wanted - person.pace, gathering * step);
            person.walked += std::min(left, person.pace * step);
            person.roundLength += step;

            if (person.walked >= halt)
                finish(person);

            person.roundLength += std::exchange(person.standing, 0.f);
        }

        before.roundLength = person.roundLength;
        person = before;
    }
}

const std::string& CourtPeople::id(int index) const
{
    return people[index].posed.description().id;
}

BodyLine CourtPeople::body(int index) const
{
    return BodyLine::of(frame(index), people[index].posed.description().scale);
}

bool CourtPeople::isInPicture(int index) const
{
    const auto& person = people[index];

    if (person.beside >= 0)
        return isInPicture(person.beside);

    return !person.isOut && person.awake == 0.f;
}

Frame CourtPeople::routeFrame(const Person& person, double walked) const
{
    return person.walk->route.frameAt(person.walk->home + walked);
}

Frame CourtPeople::shownAt(const Person& person, const Frame& frame) const
{
    return between(person.posed.description().frame, frame, ease(person.awake));
}

// In metres since setting out: the ends of the way, and then home.
double CourtPeople::nextHalt(const Person& person) const
{
    const auto& walk = *person.walk;
    auto length = (double) walk.route.length();

    if (walk.isLoop || person.turnsTaken >= 2)
        return length;

    auto half = length * 0.5;
    auto isOutward = walk.home < half;
    auto first = isOutward ? half - walk.home : length - walk.home;
    return person.turnsTaken == 0 ? first : first + half;
}

// Having come to where nextHalt() said.
void CourtPeople::finish(Person& person)
{
    const auto& walk = *person.walk;
    person.walked = nextHalt(person);
    person.pace = 0.f;

    if (walk.isLoop || person.turnsTaken >= 2)
    {
        person.isOut = false;
        person.walked = 0.0;
        person.turnsTaken = 0;
        return;
    }

    auto isAtEnd = (walk.home < (double) walk.route.length() * 0.5)
                   == (person.turnsTaken == 0);
    person.standing = isAtEnd ? walk.pauseAtEnd : walk.pauseAtStart;
    ++person.turnsTaken;
}

bool CourtPeople::startsNow(const Person& person) const
{
    const auto& walk = *person.walk;
    auto day = (int) std::floor(clock / (double) walk.period);

    return day >= person.daysBegun && person.awake == 0.f
           && remainderOf(clock, walk.period) >= walk.delay
           && remainderOf(clock, walk.period) < walk.delay + 1.f;
}

bool CourtPeople::isBlocked(int index,
                            const Frame& next,
                            const BodyLine* player) const
{
    const auto& person = people[index];
    auto scale = person.posed.description().scale;
    auto now = body(index);
    auto then = BodyLine::of(next, scale);

    auto isTooNear = [&](const BodyLine& other, float room)
    {
        auto after = length(wayBetween(then, other));
        return after < room && after < length(wayBetween(now, other)) - 1.e-6f;
    };

    if (player != nullptr && isTooNear(*player, roomForPlayer))
        return true;

    for (auto other = 0; other < people.size(); ++other)
    {
        auto isTogether = other == index || people[other].beside == index
                          || person.beside == other;

        if (!isTogether && isTooNear(body(other), leastRoom))
            return true;
    }

    return false;
}

bool CourtPeople::canStand(int index,
                           const Frame& frame,
                           const BodyLine* player) const
{
    if (isBlocked(index, shownAt(people[index], frame), player))
        return false;

    for (auto other = index + 1; other < people.size(); ++other)
        if (people[other].beside == index
            && isBlocked(other, frame * people[other].offset, player))
            return false;

    return true;
}

// How far aside to be after this step.
float CourtPeople::makeWay(Person& person,
                           const BodyLine& player,
                           float seconds) const
{
    constexpr auto noticedAhead = 3.2f;
    constexpr auto noticedBehind = 0.7f;
    constexpr auto levelsApart = 1.2f;

    auto line = routeFrame(person, person.walked);
    auto local = line.pointToLocal(player.low);
    auto wanted = 0.f;

    // On the shared stair two may cross high over the steps between them.
    auto away = length(wayBetween(BodyLine::of(line), player));

    if (person.isOut && (std::abs(local.y) < levelsApart || away < levelsApart)
        && -local.z < noticedAhead && -local.z > -noticedBehind
        && std::abs(local.x) < passingRoom)
    {
        if (person.side == 0.f)
            person.side = local.x > 0.f ? -1.f : 1.f;

        wanted = local.x + person.side * passingRoom;
    }
    else if (person.aside == 0.f)
    {
        person.side = 0.f;
    }

    auto most = asideSpeed * seconds;
    return person.aside + std::clamp(wanted - person.aside, -most, most);
}

void CourtPeople::place(Person& person, const Frame& frame, float seconds)
{
    const auto& ground = peoplesGround();
    const auto& posed = person.posed;

    if (auto point = ground.closestTo(frame, 0.1f))
        person.figure.advance(frame, seconds, Footing {ground, *point, frame});
    else
        person.figure.advance(frame, seconds);

    auto amount = ease(person.awake);
    person.current.placement =
        between(posed.description().frame, frame, amount);
    person.current.pose = between(posed.pose(), person.figure.pose(), amount);

    if (amount == 0.f)
    {
        person.current.placement = posed.description().frame;
        person.current.pose = posed.pose();
    }

    if (person.propMesh >= 0)
        person.current.prop =
            amount == 0.f
                ? posed.propFrame()
                : between(posed.propFrame(), person.figure.propFrame(), amount);
}

void CourtPeople::stepWalk(int index, const BodyLine* player, float seconds)
{
    auto& person = people[index];
    const auto& walk = *person.walk;

    if (!person.isOut && startsNow(person))
    {
        person.isOut = true;
        person.daysBegun = (int) std::floor(clock / (double) walk.period) + 1;
    }

    person.standing = std::max(person.standing - seconds, 0.f);

    auto aside = makeWay(person, *player, seconds);

    if (aside != person.aside
        && canStand(index,
                    besideRoute(routeFrame(person, person.walked), aside),
                    player))
        person.aside = aside;

    if (person.isOut && person.standing == 0.f)
    {
        auto halt = nextHalt(person);
        auto left = (float) (halt - person.walked);
        auto patch = walk.route.pointAt(walk.home + person.walked).patch;
        auto wanted = std::min(walk.speed * paces.shareOn(patch),
                               std::sqrt(2.f * braking * left) + 0.02f);
        auto pace =
            person.pace + std::min(wanted - person.pace, gathering * seconds);
        auto next = person.walked + (double) std::min(left, pace * seconds);
        auto frame = besideRoute(routeFrame(person, next), person.aside);

        if (!canStand(index, frame, player))
        {
            person.pace = 0.f;
            person.heldUp += seconds;

            // Perhaps there is more room on the other side.
            if (person.heldUp > patience)
            {
                person.side = -person.side;
                person.heldUp = 0.f;
            }
        }
        else
        {
            person.heldUp = 0.f;
            person.pace = pace;
            person.walked = next;

            if (person.walked >= halt)
                finish(person);
        }
    }

    // Into the walk's own pose, and back into the picture's over the last steps.
    auto isSettling =
        !person.isOut
        || (nextHalt(person) == (double) walk.route.length()
            && nextHalt(person) - person.walked < (double) settlingMetres);
    auto change = seconds / wakingSeconds;
    auto before = person.awake;
    person.awake = clamp01(person.awake + (isSettling ? -change : change));

    auto frame = besideRoute(routeFrame(person, person.walked), person.aside);

    // The picture's place may be taken: not until it is free.
    if (isBlocked(index, shownAt(person, frame), player))
        person.awake = before;

    place(person, frame, seconds);

    for (auto other = index + 1; other < people.size(); ++other)
    {
        auto& companion = people[other];

        if (companion.beside != index)
            continue;

        companion.awake = person.awake;
        place(companion, frame * companion.offset, seconds);
    }
}

void CourtPeople::stepStay(Person& person, float seconds)
{
    const auto& about = person.posed.description();

    if (about.activity == Activity::EatAtTable)
    {
        auto before = person.mealSeconds / mouthfulSeconds;
        person.mealSeconds += (double) seconds;
        auto after = person.mealSeconds / mouthfulSeconds;

        person.figure.advance(about.frame, seconds);
        person.current.pose = person.figure.pose();
        person.current.prop = person.figure.propFrame();

        for (auto moment: {0.12, 0.8})
        {
            auto mouthful = std::floor(after - moment);

            if (mouthful <= std::floor(before - moment))
                continue;

            auto isGlass = moment > 0.5 && std::fmod(mouthful, 3.0) == 0.0;
            person.tableSounds.add(
                {.kind = isGlass ? Audio::SoundKind::CrockeryClink
                                 : Audio::SoundKind::Cutlery,
                 .position = about.frame.pointAlong(
                     0.f, about.furniture.tableHeight, 0.35f),
                 .gain = 0.45f,
                 .variation = about.id == "C3" ? -0.1f : 0.1f});
        }

        return;
    }

    if (person.lookPeriod == 0.f)
        return;

    constexpr auto turning = 1.1f;
    auto since = remainderOf(clock, person.lookPeriod) - person.lookFrom;
    auto amount = easeBetween(0.f, turning, since)
                  * (1.f
                     - easeBetween(person.lookSeconds - turning,
                                   person.lookSeconds,
                                   since));

    person.current.pose =
        amount == 0.f ? person.posed.pose()
                      : between(person.posed.pose(), person.otherPose, amount);
}

void CourtPeople::step(const BodyLine& player, float seconds)
{
    clock += (double) seconds;

    for (auto& person: people)
    {
        person.previous = person.current;
        person.tableSounds.clear();
    }

    for (auto index = 0; index < people.size(); ++index)
    {
        if (people[index].walk)
            stepWalk(index, &player, seconds);
        else if (people[index].beside < 0)
            stepStay(people[index], seconds);
    }
}

Vector<int> CourtPeople::bend(float blend, Vector<MeshData>& meshes)
{
    auto changed = Vector<int> {};

    for (auto& person: people)
    {
        auto pose = between(person.previous.pose, person.current.pose, blend);

        if (person.isDrawn ? pose == person.drawn : pose == person.posed.pose())
            continue;

        person.posed.writeMesh(pose, meshes[person.bodyMesh]);
        person.drawn = pose;
        person.isDrawn = true;
        changed.add(person.bodyMesh);
    }

    return changed;
}

void CourtPeople::addInstances(float blend, Vector<MeshInstance>& instances) const
{
    for (const auto& person: people)
    {
        auto placement =
            between(person.previous.placement, person.current.placement, blend);
        instances.add({person.bodyMesh, placement});

        if (person.propMesh >= 0)
            instances.add({person.propMesh,
                           placement
                               * between(person.previous.prop,
                                         person.current.prop,
                                         blend)});
    }
}

void CourtPeople::addSounds(const Vec3& ear, Vector<WorldSound>& sounds) const
{
    for (auto index = 0; index < people.size(); ++index)
    {
        const auto& person = people[index];

        if (distance(person.current.placement.position, ear) > hearing)
            continue;

        for (const auto& sound: person.tableSounds)
            sounds.add(sound);

        if (person.awake == 0.f)
            continue;

        auto pitch = 0.1f * (float) (index % 5 - 2);
        auto isFirst = true;

        for (const auto& plant: person.figure.footPlants())
        {
            sounds.add({.kind = Audio::SoundKind::FootstepStone,
                        .position = plant.position,
                        .gain = 0.5f * mix(0.4f, 1.f, clamp01(plant.speed / 1.2f)),
                        .variation = pitch + 0.15f * signOf(plant.foot)});

            // The tray answers every other step.
            if (person.figure.activity() == Activity::CarryTray && isFirst
                && plant.foot == Side::Left)
                sounds.add({.kind = Audio::SoundKind::CrockeryClink,
                            .position = plant.position
                                        + person.current.placement.up * 1.1f,
                            .gain = 0.3f,
                            .variation = pitch});

            isFirst = false;
        }
    }
}
} // namespace MissingFigure
