#include "ReptileCompany.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace MissingFigure
{
namespace
{
// Paces by which the animals differ, so that they never fall into step.
constexpr auto paces =
    Array<float, 8> {0.40f, 0.46f, 0.43f, 0.50f, 0.45f, 0.38f, 0.48f, 0.42f};

constexpr auto summitRest = 7.5f;
constexpr auto pageRest = 9.f;

// Lets the feet fall where they would after walking up.
constexpr auto runUp = 2.4;

// The print's eight, by where the middle of the body is.
struct PrintedPlace
{
    Vec3 middle;
    TileGray gray = TileGray::Middle;
    int from = -1;
    int to = -1;
    bool hasMadeRound = false;
};

Vector<PrintedPlace> printedPlaces()
{
    return {{{-1.83f, 0.18f, 3.86f}, TileGray::Middle, 1},
            {{-0.32f, 0.18f, 4.06f}, TileGray::Dark, 2},
            {{2.10f, 1.05f, 2.93f}},
            {{3.86f, 1.07f, 0.82f}},
            {{1.60f, 2.30f, -1.48f}, TileGray::Dark},
            {{-1.12f, 3.12f, -3.36f}, TileGray::Middle, -1, -1, true},
            {{-5.23f, 2.75f, -2.84f}, TileGray::Middle, -1, -1, true},
            {{-4.42f, 0.18f, -1.75f}, TileGray::Middle, -1, 0, true}};
}

// 0 to 1, the same for the same number.
float scattered(int number)
{
    auto value = std::sin((float) number * 12.9898f) * 43758.547f;
    return value - std::floor(value);
}
} // namespace

ReptileCompany::ReptileCompany(const ReptileCircuit& circuitToUse)
    : circuit(circuitToUse)
{
    for (const auto& place: printedPlaces())
    {
        auto reptile = Reptile {};
        reptile.distance = circuit.nearestDistance(place.middle);
        reptile.errand = {place.from, place.to};
        reptile.lastStation = place.from;
        reptile.gray = place.gray;
        reptile.pace = paces[reptiles.size()];
        reptile.hasMadeRound = place.hasMadeRound;

        constexpr auto steps = 120;
        auto start = reptile.distance - runUp;
        reptile.gait.stand(circuit.footGround(start));

        for (auto step = 1; step <= steps; ++step)
            reptile.gait.advance(
                circuit.footGround(start + runUp * (double) step / steps),
                {.distance = (float) (runUp / steps), .seconds = 0.02f});

        reptiles.add(reptile);
    }

    // The one on the polyhedron is resting, its breath still in the air.
    auto& resting = reptiles[5];
    resting.distance = circuit.summit();
    constexpr auto alreadyRested = 1.9f;
    resting.stillToRest = summitRest - alreadyRested;
    resting.sinceSummit = alreadyRested;
}

void ReptileCompany::step(float seconds)
{
    // Steps are floats, and must not fall a tick short of the same time.
    constexpr auto rounding = 1.e-5;

    owed += (double) seconds;

    while (owed > secondsPerTick - rounding)
    {
        tick();
        owed -= secondsPerTick;
    }
}

int ReptileCompany::animalFlatAt(int station) const
{
    for (auto index = 0; index < reptiles.size(); ++index)
        if (reptiles[index].flatAt == station)
            return index;

    return -1;
}

Vector<WorldSound> ReptileCompany::takeSounds()
{
    return std::exchange(sounds, {});
}

void ReptileCompany::tick()
{
    for (auto index = 0; index < reptiles.size(); ++index)
        moveOn(index);
}

int ReptileCompany::animalAhead(int index) const
{
    auto gap = circuit.length();
    auto result = -1;

    for (auto other = 0; other < reptiles.size(); ++other)
    {
        if (other == index || reptiles[other].isFlat())
            continue;

        auto ahead =
            circuit.onwards(reptiles[index].distance, reptiles[other].distance);

        if (ahead < gap)
        {
            gap = ahead;
            result = other;
        }
    }

    return result;
}

double ReptileCompany::gapAhead(int index) const
{
    auto next = animalAhead(index);
    return next < 0 ? circuit.length()
                    : circuit.onwards(reptiles[index].distance,
                                      reptiles[next].distance);
}

bool ReptileCompany::isBacking(int index) const
{
    // Early enough to be under way when the one ahead has come up.
    constexpr auto notice = 0.5;

    if (givingWay < 0 || reptiles[givingWay].isFlat() || reptiles[index].isFlat())
        return false;

    // Whoever is on its way into the page finishes that.
    const auto& reptile = reptiles[index];

    if (reptile.errand.to >= 0
        && circuit.stationUnder(reptile.distance, reptile.errand)
               == reptile.errand.to)
        return false;

    if (index == givingWay)
        return true;

    // Ends at the latest with the one that was asked.
    return gapAhead(index) < closest + notice && isBacking(animalAhead(index));
}

double ReptileCompany::roomBehind(int index) const
{
    constexpr auto stride = 0.1;

    const auto& reptile = reptiles[index];
    auto room = circuit.length();

    for (auto other = 0; other < reptiles.size(); ++other)
    {
        const auto& behind = reptiles[other];

        if (other == index || behind.isFlat())
            continue;

        auto gap = circuit.onwards(behind.distance, reptile.distance);
        auto drawn = std::max(0.0, drawnAhead(behind.distance, behind.errand));
        room = std::min(room, gap - drawn - closestBacking);
    }

    if (reptile.errand.from >= 0)
    {
        const auto& station = circuit.stations()[reptile.errand.from];
        auto out = circuit.onwards(station.distance, reptile.distance);
        room = std::min(room, out - ReptileCircuit::emergenceLength);
    }

    if (hasVisitor)
    {
        auto gap = beadsAt(reptile.distance - stride, reptile.errand).gapTo(visitor);

        if (gap < leastGap + 0.1f && gap < beadsOf(index).gapTo(visitor))
            return 0.0;
    }

    return std::max(room, 0.0);
}

double ReptileCompany::roomAhead(int index) const
{
    const auto& reptile = reptiles[index];
    auto gap = gapAhead(index);
    auto room = gap - closest;

    if (reptile.errand.to < 0)
        return room;

    // The head is drawn further on than it walks, so the tile has to be clear
    // before any of the animal goes in.
    const auto& station = circuit.stations()[reptile.errand.to];
    auto toStation = circuit.onwards(reptile.distance, station.distance);
    auto toEdge = toStation - ReptileCircuit::emergenceLength;
    auto isClear = gap > toStation + std::max(0.0, station.toMiddle) + closest;
    return toEdge >= 0.0 && !isClear ? std::min(room, toEdge) : room;
}

void ReptileCompany::setVisitor(const BodyBeads* beads)
{
    hasVisitor = beads != nullptr;

    if (hasVisitor)
        visitor = *beads;
}

bool ReptileCompany::isOpen(int station) const
{
    if (station == visitorStation)
        return false;

    return std::none_of(
        reptiles.begin(),
        reptiles.end(),
        [&](const Reptile& animal)
        {
            return animal.flatAt == station || animal.errand.to == station
                   || (!animal.isFlat()
                       && circuit.stationUnder(animal.distance, animal.errand)
                              == station);
        });
}

BodyBeads ReptileCompany::beadsOf(int index) const
{
    return beadsAt(reptiles[index].distance, reptiles[index].errand);
}

double ReptileCompany::drawnAhead(double distance, const CircuitErrand& errand) const
{
    auto station = circuit.stationUnder(distance, errand);
    return station < 0 ? 0.0
                       : circuit.stations()[station].toMiddle
                             * (1.0 - (double) circuit.emergence(distance, errand));
}

BodyBeads ReptileCompany::beadsAt(double distance, const CircuitErrand& errand) const
{
    auto drawn = drawnAhead(distance, errand);

    return BodyBeads::along(
        [&](float ahead)
        { return circuit.bodyAt(distance + drawn + (double) ahead); });
}

double ReptileCompany::roomToVisitor(int index) const
{
    constexpr auto lookAhead = 8;
    constexpr auto stride = 0.1;

    // To brake in, and for the visitor to come a little nearer.
    auto wanted = letBy >= 0 && goesCloser ? roomToLetBy : leastGap + 0.1f;

    if (!hasVisitor)
        return circuit.length();

    const auto& reptile = reptiles[index];
    auto gapAt = [&](int step)
    {
        return beadsAt(reptile.distance + stride * (double) step, reptile.errand)
            .gapTo(visitor);
    };

    auto before = gapAt(0);

    if (before > 2.f)
        return circuit.length();

    for (auto step = 1; step <= lookAhead; ++step)
    {
        auto gap = gapAt(step);

        // Too near already, it may still go on its way out.
        if (gap < wanted && gap < before)
            return stride * (double) (step - 1);

        before = gap;
    }

    return circuit.length();
}

bool ReptileCompany::canRise(int index) const
{
    // What comes up behind needs some way to stop.
    constexpr auto notice = 0.6;

    const auto& reptile = reptiles[index];
    const auto& station = circuit.stations()[reptile.flatAt];
    auto drawnFurtherOn = std::max(0.0, station.toMiddle);

    for (auto other = 0; other < reptiles.size(); ++other)
    {
        if (other == index || reptiles[other].isFlat())
            continue;

        auto ahead = circuit.onwards(reptile.distance, reptiles[other].distance);

        if (ahead < closest + drawnFurtherOn
            || circuit.length() - ahead < closest + notice)
            return false;
    }

    return !hasVisitor
           || beadsAt(reptile.distance, reptile.errand).gapTo(visitor)
                  > leastGap + 0.1f;
}

void ReptileCompany::chooseTile(int index)
{
    // Far enough off to have the whole of the way in still to go.
    constexpr auto notice = 0.8;

    auto& reptile = reptiles[index];

    if (!reptile.hasMadeRound || reptile.errand.to >= 0)
        return;

    const auto& stations = circuit.stations();

    for (auto station = 0; station < stations.size(); ++station)
    {
        auto isOnlyOne =
            std::none_of(stations.begin(),
                         stations.end(),
                         [&](const CircuitStation& other)
                         {
                             return other.gray == reptile.gray
                                    && other.tile != stations[station].tile;
                         });

        auto toStation =
            circuit.onwards(reptile.distance, stations[station].distance);
        auto isNear = toStation > ReptileCircuit::emergenceLength
                      && toStation < ReptileCircuit::emergenceLength + notice;

        auto isTaken = std::any_of(
            reptiles.begin(),
            reptiles.end(),
            [&](const Reptile& other)
            {
                return other.flatAt == station || other.errand.to == station
                       || (&other != &reptile
                           && circuit.stationUnder(other.distance, other.errand)
                                  == station);
            });

        isTaken = isTaken || station == visitorStation;

        if (isNear && !isTaken && stations[station].gray == reptile.gray
            && (isOnlyOne || reptile.lastStation != station))
            reptile.errand.to = station;
    }
}

void ReptileCompany::lieDown(Reptile& reptile, int station)
{
    reptile.distance = circuit.stations()[station].distance;
    reptile.flatAt = station;
    reptile.lastStation = station;
    reptile.errand = {station, -1};
    reptile.hasMadeRound = false;
    reptile.sinceSummit = -1.f;
    reptile.stillToRest = pageRest;
    reptile.speed = 0.f;
}

void ReptileCompany::moveOn(int index)
{
    constexpr auto seconds = (float) secondsPerTick;
    constexpr auto creep = 0.05f;
    constexpr auto unhurried = 0.5f;

    auto& reptile = reptiles[index];

    if (reptile.sinceSummit >= 0.f)
        reptile.sinceSummit += seconds;

    if (reptile.stillToRest > 0.f)
        reptile.stillToRest -= seconds;

    if (reptile.isFlat())
    {
        if (reptile.stillToRest > 0.f || !canRise(index))
            return;

        reptile.flatAt = -1;
        sounds.add({.kind = Audio::SoundKind::PageRustle,
                    .position = circuit.bodyAt(reptile.distance).position,
                    .gain = 0.3f,
                    .variation = scattered(++footstepCount) - 0.5f});
        return;
    }

    chooseTile(index);

    // No rest for whoever is in the visitor's way.
    auto isInTheWay = index == letBy || index == givingWay;

    if (isInTheWay)
        reptile.stillToRest = 0.f;

    auto toSummit = reptile.hasMadeRound
                        ? circuit.length()
                        : circuit.onwards(reptile.distance, circuit.summit());
    auto toTile =
        reptile.errand.to < 0
            ? circuit.length()
            : circuit.onwards(reptile.distance,
                              circuit.stations()[reptile.errand.to].distance);
    auto toStop = std::min(toSummit, toTile);
    auto room = std::min({roomAhead(index),
                          roomToVisitor(index),
                          isInTheWay ? toTile : toStop});
    auto isResting = reptile.stillToRest > 0.f;

    // Slower where it has to climb, either way.
    auto steepness = 1.f - std::abs(circuit.bodyAt(reptile.distance).up.y);
    constexpr auto hurry = 0.8f;
    auto pace = index == letBy ? hurry : reptile.pace;
    auto wanted = pace * (1.f - 0.35f * steepness)
                  * std::clamp((float) room / unhurried, 0.f, 1.f);
    wanted = isResting || room <= 0.0 ? 0.f : std::max(wanted, creep);

    auto backwards = 0.0;

    // One pace for all, so that those behind keep out of the way.
    if (isBacking(index))
    {
        constexpr auto backingPace = 0.5f;

        backwards = roomBehind(index);
        wanted = -backingPace * (1.f - 0.35f * steepness)
                 * std::clamp((float) backwards / 0.2f, 0.f, 1.f);

        // Only as fast as they come on.
        if (index == givingWay && hasVisitor)
            wanted *= std::clamp(
                (0.9f - beadsOf(index).gapTo(visitor)) / 0.3f, 0.f, 1.f);
    }
    else if (reptile.speed < 0.f)
        backwards = roomBehind(index);

    reptile.speed += std::clamp(wanted - reptile.speed, -0.02f, 0.012f);

    auto moved = std::clamp((double) (reptile.speed * seconds),
                            -backwards,
                            std::max(0.0, isResting ? 0.0 : room));
    auto hasArrived = moved >= toStop;
    reptile.distance = circuit.wrapped(reptile.distance + moved);

    if (moved == 0.0)
        reptile.speed = 0.f;

    if (moved != 0.0 || !reptile.gait.isSettled())
    {
        reptile.gait.advance(circuit.footGround(reptile.distance),
                             {.distance = (float) moved, .seconds = seconds});
        addFootsteps(reptile);
    }

    if (!hasArrived)
        return;

    if (moved >= toTile)
        lieDown(reptile, reptile.errand.to);
    else if (isInTheWay)
    {
        reptile.hasMadeRound = true;
        reptile.errand.from = -1;
    }
    else
    {
        reptile.distance = circuit.summit();
        reptile.hasMadeRound = true;
        reptile.errand.from = -1;
        reptile.stillToRest = summitRest;
        reptile.sinceSummit = 0.f;
        reptile.speed = 0.f;
    }
}

void ReptileCompany::addFootsteps(const Reptile& reptile)
{
    auto pose = circuit.poseAt(reptile.distance, reptile.errand);

    for (const auto& plant: reptile.gait.footPlants())
    {
        // A foot still in the page makes no sound.
        auto weight = pose.emergence.limb(plant.limb);

        if (weight < 0.5f)
            continue;

        auto object = deskSurface().reach(plant.ground.position).object;
        auto isPaper = object == DeskObject::Sketchbook
                       || object == DeskObject::LightBox
                       || object == DeskObject::Dodecahedron;

        sounds.add({.kind = Audio::SoundKind::LizardFoot,
                    .position = plant.ground.position,
                    .gain = (isPaper ? 0.35f : 0.5f) * plant.strength * weight,
                    .variation = (isPaper ? 0.35f : -0.35f)
                                 + 0.4f * (scattered(++footstepCount) - 0.5f)});
    }
}
} // namespace MissingFigure
