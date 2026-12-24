#include "DeskAnimals.h"

#include "DeskSite.h"
#include "PassingPlaces.h"

#include <BookPassage/PassagePath.h>
#include <Figures/Curves.h>
#include <Play/Footing.h>

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
namespace
{
// Of the desk's meshes, which has the room among them; the site has its own.
constexpr auto firstAnimalMesh = 1;

// The visitor slows down over the last of the way.
constexpr auto slowingFrom = leastGap + 0.12f;

// And looks from here on for a way round whoever comes towards them.
constexpr auto givingWayFrom = 0.9f;

// Seconds, at least.
constexpr auto goesBackFor = 0.75f;

// Calls back with the way from one bead to the visitor's along the ground, unit
// length, and how much of the going that way is over: 1 at the least gap.
template <typename Callback>
void forEachTouch(const Vector<BodyBeads>& animals,
                  const BodyBeads& visitor,
                  const Vec3& up,
                  const Callback& callback)
{
    for (const auto& animal: animals)
        for (auto one = 0; one < BodyBeads::count; ++one)
            for (auto two = 0; two < BodyBeads::count; ++two)
            {
                auto apart = distance(visitor.middles[two], animal.middles[one]);
                auto gap = apart - animal.radii[one] - visitor.radii[two];

                if (gap >= slowingFrom)
                    continue;

                auto away = across(deskToSite(visitor.middles[two])
                                       - deskToSite(animal.middles[one]),
                                   up);

                if (length(away) < 1.e-3f)
                    continue;

                auto share = (slowingFrom - gap) / (slowingFrom - leastGap);
                callback(normalize(away), std::clamp(share, 0.f, 1.f));
            }
}

// Without what would go into them.
Vec3 shortOf(const Vector<BodyBeads>& animals,
             const BodyBeads& visitor,
             const Vec3& up,
             Vec3 way)
{
    // What is left beside one may go into the next.
    constexpr auto rounds = 3;

    for (auto round = 0; round < rounds; ++round)
        forEachTouch(animals,
                     visitor,
                     up,
                     [&](const Vec3& away, float share)
                     { way = way - away * (std::min(dot(way, away), 0.f) * share); });

    return way;
}

// Metres to the `side`, across the `ahead`, until all that is ahead is passed.
float asideOf(const Vector<BodyBeads>& animals,
              const BodyBeads& visitor,
              const Vec3& ahead,
              const Vec3& side)
{
    auto here = deskToSite(visitor.middles[0]);
    auto result = 0.f;

    for (const auto& animal: animals)
        for (auto bead = 0; bead < BodyBeads::count; ++bead)
        {
            auto offset = deskToSite(animal.middles[bead]) - here;
            auto room = (animal.radii[bead] + visitor.radii[0] + leastGap)
                        * passageDeskScale;

            if (dot(offset, ahead) > -room)
                result = std::max(result, dot(offset, side) + room);
        }

    return result;
}

// Whether there is ground beside them, all the way past.
bool isOpenTo(const Vector<BodyBeads>& animals,
              const BodyBeads& visitor,
              const SurfacePoint& from,
              const Vec3& side,
              const Vec3& ahead)
{
    auto metres = asideOf(animals, visitor, ahead, side);
    auto onwards = asideOf(animals, visitor, ahead, ahead);

    const auto& network = deskSite().network;
    auto axes = network.axesAt(from);
    auto first = network.walk(from, patchDirection(axes, side), metres);
    auto beside = network.axesAt(first.end);

    if (dot(beside.position - axes.position, side) < 0.9f * metres - 0.02f)
        return false;

    auto way = first.carried.directionToWorld(ahead);
    auto next = network.walk(first.end, patchDirection(beside, way), onwards);
    return next.distance > 0.8f * onwards;
}

// Where the visitor's body comes nearest to one of them.
struct Touch
{
    // In desk units.
    float gap = 1.e6f;

    // Along the ground, unit length.
    Vec3 away;
};

Touch nearestTouch(const Vector<BodyBeads>& animals,
                   const BodyBeads& visitor,
                   const Vec3& up)
{
    auto result = Touch {};

    for (const auto& animal: animals)
        for (auto one = 0; one < BodyBeads::count; ++one)
            for (auto two = 0; two < BodyBeads::count; ++two)
            {
                auto apart = visitor.middles[two] - animal.middles[one];
                auto gap = length(apart) - animal.radii[one] - visitor.radii[two];
                auto away = across(deskToSite(visitor.middles[two])
                                       - deskToSite(animal.middles[one]),
                                   up);

                if (gap < result.gap && length(away) > 1.e-3f)
                    result = {gap, normalize(away)};
            }

    return result;
}

// Whether nothing but an animal would keep them from going on.
bool canGoOn(const SurfacePoint& from, const Vec3& ahead)
{
    constexpr auto metres = 0.5f;

    const auto& network = deskSite().network;
    auto way = patchDirection(network.axesAt(from), ahead);
    return network.walk(from, way, metres).distance > 0.3f * metres;
}

// 1 to go round them on the right, -1 on the left, 0 where neither has the ground.
int sideToPass(const Vector<BodyBeads>& animals,
               const BodyBeads& visitor,
               const SurfacePoint& from,
               const Touch& touch,
               const Vec3& ahead,
               const Vec3& up)
{
    auto right = cross(ahead, up);
    auto toRight = asideOf(animals, visitor, ahead, right);
    auto toLeft = asideOf(animals, visitor, ahead, -right);

    // The side it is on already, and the shorter way when that is neither.
    auto leaning = dot(touch.away, right);
    auto isRightFirst =
        std::abs(leaning) > 0.1f ? leaning > 0.f : toRight < toLeft + 0.05f;
    auto isRightOpen = isOpenTo(animals, visitor, from, right, ahead);
    auto isLeftOpen = isOpenTo(animals, visitor, from, -right, ahead);

    if (!isRightOpen && !isLeftOpen)
        return 0;

    auto goesRight = isRightFirst ? isRightOpen : !isLeftOpen;
    return goesRight ? 1 : -1;
}

// The edge of the ground may turn a way beside them into one that goes into them.
Vec3 heldByGround(const Vector<BodyBeads>& animals,
                  const BodyBeads& visitor,
                  const SurfacePoint& from,
                  const Vec3& up,
                  const Vec3& way)
{
    // About as far as in one step.
    constexpr auto metres = 0.05f;

    if (length(way) < 1.e-3f)
        return way;

    const auto& network = deskSite().network;
    auto axes = network.axesAt(from);
    auto travel =
        network.walk(from, patchDirection(axes, normalize(way)), metres);

    if (!travel.touchedWall)
        return way;

    auto moved = (network.axesAt(travel.end).position - axes.position) / metres;
    auto held = 0.f;
    forEachTouch(animals,
                 visitor,
                 up,
                 [&](const Vec3& away, float share)
                 {
                     if (dot(moved, away) < -0.01f)
                         held = std::max(held, share);
                 });

    return way * (1.f - held);
}
} // namespace

DeskAnimals::DeskAnimals()
{
    // The site's has the passage in it.
    desk.ownMeshes().staticMesh = {};
}

void DeskAnimals::addMeshes(Vector<MeshData>& meshes)
{
    const auto& own = desk.meshes().dynamicMeshes;
    firstMesh = meshes.size();

    for (auto index = firstAnimalMesh; index < own.size(); ++index)
    {
        meshes.add(own[index]);

        for (auto& vertex: meshes.back().vertices)
            placeOnSite(vertex);
    }
}

void DeskAnimals::step(const Frame& visitor, float form, float seconds)
{
    auto beads = visitorBeads(visitor, form);
    desk.company().setVisitor(&beads);
    desk.company().setLetBy(asideFor > 0.f ? askedBack : -1, isBeside);
    desk.company().setGivingWay(askedBackFor > 0.f ? askedBack : -1);
    desk.step({}, seconds);
    askedBackFor = std::max(askedBackFor - seconds, 0.f);
    asideFor = std::max(asideFor - seconds, 0.f);
}

void DeskAnimals::step(float seconds)
{
    askedBackFor = 0.f;
    asideFor = 0.f;
    desk.company().setLetBy(-1, false);
    desk.company().setGivingWay(-1);
    desk.company().setVisitor(nullptr);
    desk.step({}, seconds);
}

Vec3 DeskAnimals::wayPast(const Frame& visitor,
                          float form,
                          const Vec3& wish,
                          Meeting meeting) const
{
    const auto& animals = company().animals();
    const auto& up = visitor.up;
    auto beads = visitorBeads(visitor, form);
    auto speed = length(wish);
    auto near = Vector<BodyBeads> {};
    auto facing = Vector<BodyBeads> {};

    if (speed < 1.e-3f)
        return wish;

    auto ahead = wish / speed;

    const auto& route = company().route();
    auto here = 0.0;

    // Not from beside it, nor from behind.
    auto metWithin = 4.0;
    auto met = -1;

    // Until its tail has gone by.
    constexpr auto toBehind = 1.9;
    auto isPassing = false;
    auto isAskedPassing = false;

    for (auto index = 0; index < animals.size(); ++index)
    {
        if (animals[index].isFlat())
            continue;

        auto animal = company().beadsOf(index);

        // Whoever has been asked back is not let out of sight so soon.
        auto isAsked =
            index == askedBack && (askedBackFor > 0.f || asideFor > 0.f);

        if (animal.gapTo(beads) >= (isAsked ? 1.5f : 1.f) * givingWayFrom)
            continue;

        near.add(animal);

        // Whoever goes the same way is followed.
        auto heading = deskToSite(animal.middles[0]) - deskToSite(animal.middles[2]);

        if (!isAsked && dot(normalize(heading), ahead) >= 0.5f)
            continue;

        if (facing.empty())
            here = route.nearestDistance(siteToDesk(visitor).position);

        // Nor is whoever turns round after all kept from it.
        if (isAsked && dot(deskToSite(route.bodyAt(here)).forward, ahead) > 0.3f)
            continue;

        facing.add(animal);
        auto apart = route.onwards(animals[index].distance, here);

        if (apart < metWithin || apart > route.length() - toBehind)
        {
            isPassing = true;
            isAskedPassing |= isAsked;
        }

        if (apart < metWithin)
        {
            metWithin = apart;
            met = index;
        }
    }

    // Then it is about the next one.
    if (!isAskedPassing)
        asideFor = 0.f;

    auto askBack = [&]
    {
        askedBack = met;
        askedBackFor = goesBackFor;
    };

    if (near.empty())
        return wish;

    auto way = shortOf(near, beads, up, wish);
    auto point = deskSite().network.closestTo(visitor, 0.1f);

    if (!point)
        return way;

    // Otherwise each would wait for the other.
    auto touch = nearestTouch(facing, beads, up);

    // Whoever has begun to let one by goes on with that.
    auto hasBegun = isPassing && (asideFor > 0.f || askedBackFor > 0.f);

    if (meeting == Meeting::GivesWay && !facing.empty()
        && (hasBegun || dot(touch.away, ahead) < -0.1f || !canGoOn(*point, ahead)))
    {
        // Beside what is too narrow there is no way round either.
        auto turn = hasBegun || !passingPlaceAt(here).isWide()
                        ? 0
                        : sideToPass(facing, beads, *point, touch, ahead, up);

        if (turn != 0)
        {
            // What is lost ahead goes to the side.
            auto side = cross(up, touch.away) * (float) turn;
            auto lost = speed - dot(shortOf(facing, beads, up, wish), ahead);
            way += side * (lost - std::min(dot(way, side), 0.f));
        }
        else if (isPassing)
        {
            if (auto aside = wayAside(visitor, here))
            {
                asideFor = goesBackFor;
                isBeside = roomToPasser(beads, placeTaken) > roomToLetBy;
                askedBackFor = 0.f;
                askedBack = isAskedPassing || met < 0 ? askedBack : met;
                way = *aside * speed;
            }
            else if (met >= 0)
            {
                askBack();
                way = wayAgainstRound(visitor, here) * speed;
            }
        }

        way = shortOf(near, beads, up, way);

        if (length(way) > speed)
            way = normalize(way) * speed;
    }

    way = heldByGround(near, beads, *point, up, way);

    // Caught between it and where the ground ends.
    if (meeting == Meeting::GivesWay && met >= 0 && asideFor <= 0.f
        && length(way) < 0.2f * speed)
        askBack();

    return way;
}

std::optional<Vec3> DeskAnimals::wayAside(const Frame& visitor, double along) const
{
    constexpr auto stride = 0.2;

    // Slows down over the last metres to where it waits.
    constexpr auto slowingOver = 0.3f;

    auto awayFrom = [&](const std::optional<Vec3>& place)
    { return place ? distance(*place, visitor.position) : 1.e6f; };

    if (asideFor <= 0.f)
    {
        // No further back than half a body.
        constexpr auto furthestBack = 0.3;
        auto back = 0.0;

        while (back < furthestBack && !passingPlaceAt(along + back).isWide())
            back += 0.1;

        const auto& place = passingPlaceAt(along + back);

        if (!place.isWide())
            return {};

        placeTaken = along + back;
        sideTaken = awayFrom(place.beside[0]) < awayFrom(place.beside[1]) ? 0 : 1;
    }

    auto wayTo = [&](const Vec3& place)
    { return across(place - visitor.position, visitor.up); };

    // Beside it first, and then on past it as long as there is room for that.
    constexpr auto nearEnough = 0.4f;
    auto way = wayTo(*passingPlaceAt(placeTaken).beside[sideTaken]);

    if (length(way) < nearEnough)
        if (const auto& next = passingPlaceAt(placeTaken - stride).beside[sideTaken])
        {
            placeTaken -= stride;
            way = wayTo(*next);
        }

    // There it turns along the round, out of the way with its nose and tail. The
    // smallest step turns a walker.
    constexpr auto arrived = 0.12f;
    constexpr auto turningStep = 0.02f;

    auto round = across(deskToSite(company().route().bodyAt(placeTaken)).forward,
                        visitor.up);
    round = round / std::max(length(round), 1.e-3f);
    if (length(way) < arrived)
        return -round * turningStep;

    return way / std::max(length(way), slowingOver);
}

Vec3 DeskAnimals::wayAgainstRound(const Frame& visitor, double along) const
{
    constexpr auto stride = 0.1;
    constexpr auto furthest = 20;

    // Over what only the animals can walk on, to where it can go on.
    for (auto step = 3; step < furthest; ++step)
        if (const auto& next = passingPlaceAt(along - stride * step).middle)
            if (auto way = across(*next - visitor.position, visitor.up);
                length(way) > 0.2f)
                return normalize(way);

    return visitor.forward;
}

float DeskAnimals::roomLeft(const Frame& visitor, float form) const
{
    const auto& animals = company().animals();
    auto beads = visitorBeads(visitor, form);
    auto least = 1.e6f;

    for (auto index = 0; index < animals.size(); ++index)
        if (!animals[index].isFlat())
            least = std::min(least, company().beadsOf(index).gapTo(beads));

    return least * passageDeskScale;
}

Vec3 DeskAnimals::wayFromNearest(const Frame& visitor, float form) const
{
    const auto& animals = company().animals();
    auto least = 1.e6f;
    auto result = -visitor.forward;

    for (auto index = 0; index < animals.size(); ++index)
    {
        if (animals[index].isFlat())
            continue;

        auto animal = company().beadsOf(index);

        if (auto gap = animal.gapTo(visitorBeads(visitor, form)); gap < least)
        {
            least = gap;
            auto nearest = 1.e6f;

            for (const auto& middle: animal.middles)
            {
                auto away = visitor.position - deskToSite(middle);
                away = away - visitor.up * dot(away, visitor.up);

                if (length(away) > 1.e-3f && length(away) < nearest)
                {
                    nearest = length(away);
                    result = normalize(away);
                }
            }
        }
    }

    return result;
}

bool DeskAnimals::goesAlong(const Frame& visitor, float form) const
{
    const auto& animals = company().animals();
    auto beads = visitorBeads(visitor, form);
    auto least = 1.e6f;
    auto result = false;

    for (auto index = 0; index < animals.size(); ++index)
    {
        if (animals[index].isFlat())
            continue;

        auto animal = company().beadsOf(index);
        auto gap = animal.gapTo(beads);

        if (gap >= least)
            continue;

        least = gap;
        auto heading =
            deskToSite(animal.middles[0]) - deskToSite(animal.middles[2]);
        result = animals[index].speed > 0.f
                 && dot(normalize(heading), visitor.forward) > 0.5f;
    }

    return result;
}

Vector<int> DeskAnimals::bend(Vector<MeshData>& meshes)
{
    auto changed = Vector<int> {};

    for (auto index: desk.bendMeshes(1.f))
    {
        const auto& from = desk.meshes().dynamicMeshes[index].vertices;
        auto mesh = firstMesh + index - firstAnimalMesh;
        auto& to = meshes[mesh].vertices;

        for (auto vertex = 0; vertex < from.size(); ++vertex)
        {
            to[vertex] = from[vertex];
            placeOnSite(to[vertex]);
        }

        changed.add(mesh);
    }

    return changed;
}

void DeskAnimals::addInstances(Vector<MeshInstance>& instances) const
{
    for (const auto& instance: desk.instances(1.f))
        if (instance.meshIndex >= firstAnimalMesh)
            instances.add(
                {.meshIndex = firstMesh + instance.meshIndex - firstAnimalMesh});
}

void DeskAnimals::addSounds(Vector<WorldSound>& sounds)
{
    for (auto sound: desk.company().takeSounds())
    {
        sound.position = deskToSite(sound.position);
        sounds.add(sound);
    }
}
} // namespace MissingFigure
