#include "Crowd.h"

#include "BodyAxis.h"

#include <Figures/Curves.h>

#include <cassert>
#include <cmath>

namespace MissingFigure
{
namespace
{
// Between two people passing, and the least there ever is.
constexpr auto passingRoom = 0.65f;
constexpr auto leastRoom = 0.5f;

// How far ahead someone in the way is noticed, and how near they are waited for.
constexpr auto noticedAhead = 2.4f;
constexpr auto noticedBehind = 0.5f;
constexpr auto waitedForAhead = 1.05f;
constexpr auto levelsApart = 1.8f;

constexpr auto asideSpeed = 0.7f;
constexpr auto mostAside = 1.2f;
constexpr auto paceChange = 2.5f;

// After this long, the other side is tried.
constexpr auto patience = 1.2f;

// So that walkers are in mid-stride as the place opens.
constexpr auto walkInSteps = 120;
constexpr auto walkInStep = 1.f / 120.f;

// As the hands of someone eating go round.
constexpr auto mouthfulSeconds = 5.5;
} // namespace

Crowd::Crowd(const SurfaceNetwork& networkToUse,
             const WalkingPaces& pacesToUse,
             const Vector<Inhabitant>& inhabitants)
    : network(&networkToUse)
    , paces(&pacesToUse)
{
    for (const auto& description: inhabitants)
    {
        auto index = people.size();
        auto person = Person {&description, Figure {description.look}, {}, {}, {}};
        auto companion = description.companion;

        if (description.walksBeside >= 0)
        {
            assert(description.walksBeside < index);
            auto& leader = people[description.walksBeside];
            leader.follower = index;
            companion.side = otherSide(leader.is->companion.side);
            companion.distance = leader.is->companion.distance;
        }
        else if (!description.route.empty())
        {
            person.route.emplace(*network, description.route, description.routeKind);
            assert(person.route->isValid());
            person.way = {description.route, description.routeKind};

            if (!person.route->isValid())
                person.route.reset();
        }

        person.figure.setFurniture(description.furniture);
        person.figure.setCompanion(companion);
        person.figure.setActivity(description.activity, true);

        if (person.route)
        {
            person.planned.pace = description.speed;
            person.planned.metres =
                (double) (description.startMetres - description.speed);
            person.actual = person.planned;
        }

        people.add(std::move(person));
        standing.add(description.spot.position);
        placed.add(description.spot);
    }

    for (auto index = 0; index < people.size(); ++index)
    {
        auto& person = people[index];

        if (person.route)
        {
            moveTo(index,
                   standingAt(*person.route, person.actual.metres, 0.f),
                   0.f,
                   true);
        }
        else if (person.is->walksBeside < 0)
        {
            person.seconds = person.is->startSeconds;
            person.figure.placeAt(person.is->spot);
            person.figure.advance(person.is->spot, person.is->startSeconds);
        }
    }

    // Nobody else is there yet.
    auto nowhere = Frame {{1.e6f, 1.e6f, 1.e6f}, {}, {}};

    for (auto step = 0; step < walkInSteps; ++step)
        for (auto index = 0; index < people.size(); ++index)
            if (people[index].route)
                walk(index, nowhere, walkInStep);

    for (auto index = 0; index < people.size(); ++index)
        if (people[index].is->startsWaiting)
            setWaiting(index, true);
}

void Crowd::setWaiting(int index, bool shouldWait)
{
    auto& person = people[index];
    person.isWaiting = shouldWait;

    // Setting out again takes a moment.
    if (shouldWait)
    {
        person.planned.pace = 0.f;
        person.actual.pace = 0.f;
    }
}

bool Crowd::isWaiting(int index) const
{
    auto leader = people[index].is->walksBeside;
    return people[index].isWaiting || (leader >= 0 && people[leader].isWaiting);
}

void Crowd::step(const Vec3& player, float seconds)
{
    step(Frame {player, {}, {}}, seconds);
}

void Crowd::step(const Frame& player, float seconds)
{
    heardAtTables.clear();

    for (auto index = 0; index < people.size(); ++index)
    {
        if (people[index].isWaiting)
            continue;

        if (people[index].route)
            walk(index, player, seconds);
        else if (people[index].is->walksBeside < 0)
            sit(index, seconds);
    }
}

void Crowd::sit(int index, float seconds)
{
    auto& person = people[index];

    // Everyone else keeps still.
    if (person.is->activity != Activity::EatAtTable)
        return;

    auto before = person.seconds / mouthfulSeconds;
    person.seconds += (double) seconds;
    auto after = person.seconds / mouthfulSeconds;

    person.figure.advance(person.is->spot, seconds);

    for (auto moment: {0.12, 0.8})
    {
        auto mouthful = std::floor(after - moment);

        if (mouthful > std::floor(before - moment))
            heardAtTables.add(
                {index, moment > 0.5 && std::fmod(mouthful, 3.0) == 0.0});
    }
}

Crowd::Standing
    Crowd::standingAt(const Route& route, double metres, float aside) const
{
    auto result = Standing {route.pointAt(metres), route.frameAt(metres)};

    if (aside == 0.f)
        return result;

    auto right = patchDirection(network->axesAt(result.point), result.frame.right());
    auto travel = network->walk(
        result.point, right * std::copysign(1.f, aside), std::abs(aside));

    result.point = travel.end;
    result.frame = travel.carried * result.frame;
    return result;
}

float Crowd::followerOffset(const Person& person) const
{
    if (person.follower < 0)
        return 0.f;

    return signOf(person.is->companion.side) * person.is->companion.distance;
}

float Crowd::speedAt(const Person& person, double metres) const
{
    return person.is->speed * paces->shareOn(person.route->pointAt(metres).patch);
}

void Crowd::advance(Progress& progress, float wantedPace, float seconds) const
{
    auto most = paceChange * seconds;
    progress.pace += std::clamp(wantedPace - progress.pace, -most, most);
    progress.metres += (double) (progress.pace * seconds);
}

Crowd::Clearance Crowd::lookAhead(int index, const Frame& player)
{
    auto& person = people[index];
    auto result = Clearance {};
    auto line = person.route->frameAt(person.actual.metres);
    auto offset = followerOffset(person);
    auto middle = offset * 0.5f;
    auto halfWidth = std::abs(offset) * 0.5f;
    auto needed = passingRoom + halfWidth;
    auto nearest = noticedAhead;
    auto isSomeoneThere = false;

    auto consider = [&](const Frame& someone, bool isWaitedFor)
    {
        // Of someone who lies across the way, what comes nearest it.
        auto other = someone.position;

        if (!standAlike(line, someone))
        {
            auto way = shortestWay(BodyAxis::of(line), BodyAxis::of(someone));

            if (length(way) > noticedAhead)
                return;

            other = line.position + way;
        }

        auto local = line.pointToLocal(other);
        auto ahead = -local.z;
        auto across = local.x - middle;

        if (std::abs(local.y) > levelsApart || ahead < -noticedBehind
            || ahead > noticedAhead || std::abs(across) >= needed)
            return;

        isSomeoneThere = true;

        if (std::abs(ahead) < nearest)
        {
            nearest = std::abs(ahead);

            if (person.side == 0.f)
                person.side = across > 0.03f ? -1.f : 1.f;

            result.aside = std::clamp(across + person.side * needed,
                                      -mostAside - halfWidth,
                                      mostAside + halfWidth);
        }

        auto isInTheWay =
            std::abs(across - person.aside) < leastRoom + 0.05f + halfWidth;

        if (isWaitedFor && ahead > 0.f && ahead < waitedForAhead && isInTheWay)
            result.pace = std::min(result.pace,
                                   clamp01((ahead - leastRoom - 0.1f)
                                           / (waitedForAhead - leastRoom - 0.1f)));
    };

    consider(player, true);

    for (auto other = 0; other < people.size(); ++other)
        if (other != index && other != person.follower)
            consider(placed[other],
                     other < index || !people[other].route
                         || people[other].isWaiting);

    if (!isSomeoneThere && std::abs(person.aside) < 0.02f)
        person.side = 0.f;

    return result;
}

bool Crowd::comesTooNear(int index,
                         double metres,
                         float aside,
                         const Frame& player) const
{
    const auto& person = people[index];

    auto between = [](const Frame& one, const Frame& other)
    {
        return standAlike(one, other)
                   ? distance(one.position, other.position)
                   : length(shortestWay(BodyAxis::of(one), BodyAxis::of(other)));
    };

    auto isBlocked = [&](const Frame& from, const Frame& to)
    {
        auto isCloser = [&](const Frame& other)
        {
            auto after = between(to, other);
            return after < leastRoom && after < between(from, other);
        };

        if (isCloser(player))
            return true;

        for (auto other = 0; other < people.size(); ++other)
            if (other != index && other != person.follower
                && isCloser(placed[other]))
                return true;

        return false;
    };

    if (isBlocked(placed[index], standingAt(*person.route, metres, aside).frame))
        return true;

    if (person.follower < 0)
        return false;

    auto beside = standingAt(*person.route, metres, aside + followerOffset(person));
    return isBlocked(placed[person.follower], beside.frame);
}

void Crowd::walk(int index, const Frame& player, float seconds)
{
    constexpr auto closeEnough = 1.e-3;

    auto& person = people[index];
    advance(person.planned, speedAt(person, person.planned.metres), seconds);

    // The same place a whole round on.
    auto round = (double) person.route->length();

    while (person.planned.metres - person.actual.metres > round)
    {
        person.actual.metres += round;

        if (person.turnOff)
            person.turnOff->leaving += round;
    }

    auto clearance = lookAhead(index, player);
    auto late = (float) (person.planned.metres - person.actual.metres);
    auto hurry = 1.f + std::clamp(late * 0.5f, 0.f, 0.3f);
    auto next = person.actual;

    advance(next, speedAt(person, next.metres) * clearance.pace * hurry, seconds);

    if (clearance.pace == 1.f
        && std::abs(person.planned.metres - next.metres) < closeEnough)
        next = person.planned;

    auto shift = clearance.aside - person.aside;
    auto mostShift = asideSpeed * seconds;
    auto eased = shift * (1.f - std::exp(-seconds / 0.25f));
    auto aside = std::abs(shift) < 1.e-4f
                     ? clearance.aside
                     : person.aside + std::clamp(eased, -mostShift, mostShift);

    auto isFree = [&](double metres, float sideways)
    { return !comesTooNear(index, metres, sideways, player); };

    auto stay = Progress {person.actual.metres, 0.f};

    if (isFree(next.metres, aside))
    {
        person.actual = next;
        person.aside = aside;
    }
    else if (isFree(stay.metres, aside))
    {
        person.actual = stay;
        person.aside = aside;
    }
    else if (isFree(next.metres, person.aside))
    {
        person.actual = next;
    }
    else
    {
        person.actual = stay;
    }

    person.seconds = person.actual.pace < 0.05f ? person.seconds + seconds : 0.0;

    if (person.seconds > patience)
    {
        person.side = -person.side;
        person.seconds = 0.0;
    }

    if (person.turnOff && person.actual.metres >= person.turnOff->leaving)
    {
        auto shift = person.turnOff->joining - person.turnOff->leaving;
        person.actual.metres += shift;
        person.planned.metres += shift;
        person.route.emplace(std::move(person.turnOff->route));
        person.way = std::move(person.turnOff->way);
        person.turnOff.reset();
    }

    moveTo(index,
           standingAt(*person.route, person.actual.metres, person.aside),
           seconds,
           false);
}

void Crowd::moveTo(int index, const Standing& place, float seconds, bool isPlacing)
{
    auto move = [&](int which, const Standing& to)
    {
        auto& figure = people[which].figure;
        auto ground = Footing {*network, to.point, to.frame};

        if (isPlacing)
            figure.placeAt(to.frame, ground);
        else
            figure.advance(to.frame, seconds, ground);

        standing[which] = to.frame.position;
        placed[which] = to.frame;
    };

    const auto& person = people[index];
    move(index, place);

    if (person.follower >= 0)
        move(person.follower,
             standingAt(*person.route,
                        person.actual.metres,
                        person.aside + followerOffset(person)));
}

std::optional<Crowd::TurnOff> Crowd::findTurnOff(const Route& from,
                                                 double metres,
                                                 const Route& to,
                                                 const Way& way)
{
    constexpr auto spacing = 0.1f;

    auto runsAlong = [&](double leaving, double joining)
    {
        for (auto further: {0.0, 0.2, 0.4})
        {
            auto old = from.frameAt(leaving + further);
            auto now = to.frameAt(joining + further);

            if (distance(old.position, now.position) > 0.01f
                || dot(old.forward, now.forward) < 0.999f
                || dot(old.up, now.up) < 0.999f)
                return false;
        }

        return true;
    };

    auto places = Vector<Frame> {};

    for (auto along = 0.f; along < to.length(); along += spacing)
        places.add(to.frameAt((double) along));

    for (auto ahead = 0.f; ahead < from.length(); ahead += spacing)
    {
        auto leaving = metres + (double) ahead;
        auto here = from.frameAt(leaving);

        for (auto index = 0; index < places.size(); ++index)
        {
            const auto& there = places[index];

            if (distance(here.position, there.position) > spacing)
                continue;

            auto left = dot(here.position - there.position, there.forward);
            auto joining = (double) ((float) index * spacing + left);

            if (runsAlong(leaving, joining))
                return TurnOff {way, to, leaving, joining};
        }
    }

    return {};
}

bool Crowd::findGround(const Vector<NewRoute>& newRoutes)
{
    constexpr auto samePlace = 0.05f;

    struct Found
    {
        std::optional<Route> route;
        std::optional<TurnOff> turnOff;
    };

    auto found = Vector<Found> {};

    for (auto index = 0; index < people.size(); ++index)
    {
        const auto& person = people[index];
        auto& result = found.create();

        if (!person.route)
            continue;

        result.route.emplace(*network, person.way.stops, person.way.kind);

        if (!result.route->isValid()
            || std::abs(result.route->length() - person.route->length()) > samePlace)
            return false;

        auto metres = person.actual.metres;
        auto now = standingAt(*result.route, metres, person.aside).frame;

        if (distance(now.position, standing[index]) > samePlace)
            return false;

        auto wanted = std::optional<Way> {};

        if (person.turnOff)
            wanted = person.turnOff->way;

        for (const auto& candidate: newRoutes)
            if (candidate.inhabitant == index)
                wanted = Way {candidate.stops, candidate.kind};

        if (!wanted)
            continue;

        auto route = Route {*network, wanted->stops, wanted->kind};

        if (!route.isValid())
            return false;

        result.turnOff = findTurnOff(*result.route, metres, route, *wanted);
    }

    for (auto index = 0; index < people.size(); ++index)
    {
        people[index].route = std::move(found[index].route);
        people[index].turnOff = std::move(found[index].turnOff);
    }

    return true;
}
} // namespace MissingFigure
