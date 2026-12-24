#include "DrawnGround.h"

#include <Fields/FieldsLand.h>
#include <Fields/PlayableFields.h>
#include <Flight/LandingGround.h>

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <iostream>
#include <set>
#include <string>

using namespace nano;
using namespace MissingFigure;

namespace TributaryChecks
{
using FieldsWalkChecks::DrawnGround;

bool isSame(const MeshData& a, const MeshData& b)
{
    if (a.vertices.size() != b.vertices.size() || a.indices != b.indices)
        return false;

    for (auto index = 0; index < a.vertices.size(); ++index)
        if (distance(a.vertices[index].position, b.vertices[index].position) > 0.f
            || a.vertices[index].tone != b.vertices[index].tone)
            return false;

    return true;
}

bool isSame(const SurfaceNetwork& a, const SurfaceNetwork& b)
{
    if (a.patches().size() != b.patches().size())
        return false;

    for (auto index = 0; index < a.patches().size(); ++index)
        if (a.patch(index).id != b.patch(index).id
            || a.patch(index).edges.size() != b.patch(index).edges.size())
            return false;

    return true;
}

// What the place shows of the stream: the only part that starts with water.
MeshData drawnStream(PlayableFields& place)
{
    place.bendMeshes(1.f);
    auto result = MeshData {};

    for (const auto& mesh: place.meshes().dynamicMeshes)
        if (!mesh.isEmpty() && mesh.vertices[0].objectId == waterObject)
            result.append(mesh);

    return result;
}

EnclosedSky someSky()
{
    return {{{0.f, -208.f},
             {-110.f, -190.f},
             {-125.f, -110.f},
             {-90.f, -30.f},
             {0.f, 0.f},
             {120.f, -60.f},
             {125.f, -140.f},
             {60.f, -200.f}},
            {0.f, 0.f}};
}

// A player's way on foot, with what is under their feet as they go.
struct Walked
{
    bool isDone = false;
    float mostOff = 0.f;
    float metres = 0.f;
    float cameraClear = 1.e6f;
    float fastestEye = 0.f;
    std::set<std::string> patches;
};

Walked walkAll(PlayablePlace& place, const Vector<RouteStop>& stops, int rate)
{
    auto result = Walked {};
    auto walk = GuidedWalk {stops};
    auto drawn = place.description().staticMesh;
    drawn.append(tributaryMesh());
    auto ground = DrawnGround {drawn};
    auto seconds = 1.f / (float) rate;
    auto last = place.walker().frame().position;
    auto lastEye = place.cameraView(1.f).frame.position;

    for (auto step = 0; step < 1500 * rate && !walk.isDone(); ++step)
    {
        place.step({walk.move(place)}, seconds);

        auto feet = place.description().network.treadPointAt(
            place.walker().surfacePoint());
        auto least = 1.e6f;

        for (auto aside: {-0.03f, 0.f, 0.03f})
            least = std::min(
                least,
                std::abs(feet.y
                         - ground.below(feet + Vec3 {aside, 0.f, aside},
                                        feet.y + 0.3f)));

        if (least > result.mostOff + 0.02f)
            std::cout << "off " << least << " at " << feet.x << " " << feet.y << " "
                      << feet.z << " on " << place.walker().patchId() << "\n";

        auto eye = place.cameraView(1.f).frame.position;

        for (const auto& obstacle: place.description().cameraObstacles)
            result.cameraClear =
                std::min(result.cameraClear, obstacle.distanceTo(eye));

        result.mostOff = std::max(result.mostOff, least);
        result.metres += distance(place.walker().frame().position, last);
        result.fastestEye =
            std::max(result.fastestEye, distance(eye, lastEye) / seconds);
        result.patches.insert(place.walker().patchId());
        last = place.walker().frame().position;
        lastEye = eye;
    }

    result.isDone = walk.isDone();

    if (!result.isDone)
        std::cout << "stuck on " << place.walker().patchId() << " at " << last.x
                  << " " << last.y << " " << last.z << "\n";

    std::cout << rate << " Hz: " << result.metres << " m by the stream, feet off "
              << result.mostOff << ", camera clear " << result.cameraClear
              << ", fastest " << result.fastestEye << " m/s\n";
    return result;
}

void checkWays(int rate)
{
    auto place = PlayableFields {fieldsPlayableSetup(fieldsArrival(), true)};
    check(place.tributary().isThere());

    // Both ways over the bridge, the bank and the link, then the old round.
    auto walked = walkAll(place, fieldsStreamWalk(), rate);
    check(walked.isDone);
    check(walked.mostOff < 0.09f);
    check(walked.cameraClear > 0.f);
    check(walked.fastestEye < 9.6f);

    for (const auto* id: {"fields.stream.bridge.dike",
                          "fields.stream.bridge.mill",
                          "fields.stream.ramp.ridge",
                          "fields.stream.ramp.mill",
                          "fields.stream.link.north"})
        check(walked.patches.count(id) == 1);

    auto toured = walkAll(place, fieldsTour(FieldsStream::There), rate);
    check(toured.isDone);
    check(toured.mostOff < 0.09f);
    check(toured.cameraClear > 0.f);
    check(toured.patches.count("fields.stream.ramp.dike") == 1);
}

// Follows what is drawn from step to step.
struct Watched
{
    Watched(PlayableFields& placeToWatch, int rateToUse)
        : place(placeToWatch)
        , rate(rateToUse)
    {
        meshes.resize(Tributary::partCount);
        last.resize(Tributary::partCount);
    }

    void step(const PlayerInput& input)
    {
        auto wasGround = place.groundStream();
        auto was = place.playerFrame().position;
        auto began = std::chrono::steady_clock::now();
        place.step(input, 1.f / (float) rate);
        auto ended = std::chrono::steady_clock::now();
        auto took = std::chrono::duration<float, std::milli> {ended - began}.count();

        if (place.groundStream() != wasGround)
        {
            slowestChange = std::max(slowestChange, took);
            check((int) place.groundStream() > (int) wasGround);
            changes += 1;
        }

        auto here = place.playerFrame().position;
        fastest = std::max(fastest, distance(here, was) * (float) rate);

        // The player's own copy of the stream, as drawn by the end of the step.
        auto stream = place.tributary();
        stream.bend(1.f, meshes);

        for (auto part = 0; part < meshes.size(); ++part)
        {
            const auto& mesh = meshes[part];

            if (mesh.vertices.size() == last[part].vertices.size())
                for (auto index = 0; index < mesh.vertices.size(); ++index)
                    mostMoved =
                        std::max(mostMoved,
                                 distance(mesh.vertices[index].position,
                                          last[part].vertices[index].position)
                                     * (float) rate);
        }

        // Whoever is on foot is never in what has come up.
        if (!place.isInAir() && !meshes[0].isEmpty())
        {
            auto id = place.walker().patchId();
            isEverUnder |= id.find("fields.stream") == std::string::npos
                           && isInStreamCourse(here, -0.02f) && here.y < 0.5f;
        }

        last = meshes;
    }

    PlayableFields& place;
    int rate;
    Vector<MeshData> meshes;
    Vector<MeshData> last;
    int changes = 0;
    float slowestChange = 0.f;
    float fastest = 0.f;
    float mostMoved = 0.f;
    bool isEverUnder = false;
};

void checkIsWhole(PlayableFields& place)
{
    auto there = PlayableFields {fieldsPlayableSetup(fieldsArrival(), true)};
    check(place.tributary().isThere());
    check(place.groundStream() == FieldsStream::There);
    check(there.groundStream() == FieldsStream::There);
    check(isSame(place.description().network, there.description().network));
    check(place.description().cameraObstacles.size()
          == there.description().cameraObstacles.size());

    check(isSame(drawnStream(place), tributaryMesh()));
    check(isSame(drawnStream(there), tributaryMesh()));

    // Nothing is left of the sky, and nothing written again.
    auto meshes = Vector<MeshData> {};
    meshes.resize(Tributary::partCount);
    auto stream = place.tributary();
    check(!stream.bend(0.5f, meshes));

    auto opened = Tributary {};
    opened.finish();
    check(opened.bend(0.5f, meshes));
    check(meshes[1].isEmpty());
}

void checkAfterFlight(int rate)
{
    auto place = PlayableFields {fieldsPlayableSetup(fieldsTakeOff())};
    auto pilot = FieldsPilot {{fieldsCrossingFlight()}};
    auto watched = Watched {place, rate};
    auto begunInAir = false;

    for (auto step = 0; step < 240 * rate && !pilot.isDone(); ++step)
    {
        watched.step(pilot.input(place));

        if (!place.crossing().enclosedSky())
            check(!place.tributary().hasBegun());
        else
            begunInAir |= place.isInAir() && place.tributary().hasBegun();
    }

    for (auto step = 0; step < 20 * rate; ++step)
        watched.step({});

    std::cout << rate << " Hz after the flight: " << watched.changes
              << " changes of ground, the slowest " << watched.slowestChange
              << " ms; drawn moved at most " << watched.mostMoved << " m/s\n";

    check(pilot.isDone());
    check(begunInAir);
    check(watched.changes >= 1);
    check(watched.changes <= 2);
    check(!watched.isEverUnder);
    check(watched.mostMoved < 80.f);
    checkIsWhole(place);

    // Once only.
    auto before = place.tributary().ground();
    place.beginStream(someSky());
    place.step({}, 1.f / (float) rate);
    check(place.tributary().isThere());
    check(place.tributary().ground() == before);
}

// On foot in the middle of where the stream is to be.
void checkInItsWay(int rate)
{
    const auto& course = streamCourse();
    const auto& station = course.stations[course.ridgeRamp + 2];
    auto start = Frame::fromUpAndForward(station.aside(0.f, fieldsGroundLift),
                                         {0.f, 1.f, 0.f},
                                         {0.f, 0.f, 1.f});
    auto place = PlayableFields {fieldsPlayableSetup(start)};
    auto watched = Watched {place, rate};
    place.beginStream(someSky());

    for (auto step = 0; step < 12 * rate; ++step)
        watched.step({});

    // It waits over their head, and they are free to go.
    check(place.groundStream() == FieldsStream::None);
    check(!place.tributary().isThere());
    check(watched.meshes[0].isEmpty());
    check(!watched.meshes[1].isEmpty());

    auto walk = GuidedWalk {fieldsRoute({start.position,
                                         station.aside(-9.f, fieldsGroundLift)})};

    for (auto step = 0; step < 20 * rate; ++step)
        watched.step({walk.move(place)});

    check(walk.isDone());
    check(watched.changes == 2);
    check(!watched.isEverUnder);
    check(watched.fastest < 6.f);
    checkIsWhole(place);

    // From there by the bridge or round the head, to the ridge.
    auto home = GuidedWalk {fieldsRoute({station.aside(-9.f, fieldsGroundLift),
                                         {-34.f, 0.f, -160.f},
                                         {-34.f, 0.f, -178.f},
                                         fieldsTakeOff().position},
                                        FieldsStream::There)};

    for (auto step = 0; step < 90 * rate && !home.isDone(); ++step)
        watched.step({home.move(place)});

    check(home.isDone());
}

float routeLength(const Vector<RouteStop>& stops, FieldsStream stream)
{
    const auto& network = fieldsNetwork(stream);
    auto metres = 0.f;
    auto last = std::optional<Vec3> {};

    for (const auto& stop: stops)
    {
        auto here =
            network.axesAt({network.find(stop.patch), stop.position}).position;
        metres += last ? distance(*last, here) : 0.f;
        last = here;
    }

    return metres;
}
} // namespace TributaryChecks

using namespace TributaryChecks;

auto tStreamWaysSlow = test("Fields/theStreamIsWalkedBothWaysAtThirty") = []
{ checkWays(30); };

auto tStreamWaysFast =
    test("Fields/theStreamIsWalkedBothWaysAtOneHundredAndFortyFour") = []
{ checkWays(144); };

auto tStreamComesSlow = test("Fields/theSkyBecomesAStreamAtThirty") = []
{ checkAfterFlight(30); };

auto tStreamComesFast =
    test("Fields/theSkyBecomesAStreamAtOneHundredAndFortyFour") = []
{ checkAfterFlight(144); };

auto tStreamWaitsSlow = test("Fields/theStreamWaitsForWhoStandsInItAtThirty") = []
{ checkInItsWay(30); };

auto tStreamWaitsFast =
    test("Fields/theStreamWaitsForWhoStandsInItAtOneHundredAndFortyFour") = []
{ checkInItsWay(144); };

auto tStreamBefore = test("Fields/thereIsNoStreamBeforeTheFlights") = []
{
    auto place = PlayableFields {fieldsPlayableSetup(fieldsArrival())};
    auto meshes = Vector<MeshData> {};
    meshes.resize(Tributary::partCount);

    for (auto step = 0; step < 60; ++step)
        place.step({}, 1.f / 60.f);

    auto stream = place.tributary();
    stream.bend(1.f, meshes);
    check(meshes[0].isEmpty() && meshes[1].isEmpty());
    check(!stream.hasBegun());
    check(place.groundStream() == FieldsStream::None);
    check(place.description().network.find("fields.stream.landing") < 0);

    // The patches that are there before keep their numbers and places.
    const auto& before = fieldsNetwork();

    for (auto stage: {FieldsStream::Rising, FieldsStream::There})
        for (auto index = 0; index < before.patches().size(); ++index)
        {
            const auto& a = before.patch(index);
            const auto& b = fieldsNetwork(stage).patch(index);
            check(a.id == b.id);
            check(distance(a.axesAt({}).position, b.axesAt({}).position) < 1.e-5f);
        }
};

auto tStreamLanding = test("Fields/nobodyLandsInTheStream") = []
{
    for (auto stage: {FieldsStream::None, FieldsStream::Rising, FieldsStream::There})
    {
        auto ground = LandingGround {fieldsNetwork(stage), fieldsWings().airspace};
        auto inIt = std::count_if(ground.spots().begin(),
                                  ground.spots().end(),
                                  [](const Vec3& spot)
                                  { return isInStreamCourse(spot, 0.3f); });
        std::cout << ground.spots().size() << " spots to land on, " << inIt
                  << " in the stream\n";
        check(ground.spots().size() > 1000);
        check(inIt == 0);
    }
};

// Every place round about that is not in it can still be walked to.
auto tStreamCutsNothing = test("Fields/theStreamCutsNobodyOff") = []
{
    constexpr auto west = -112;
    constexpr auto north = -190;
    constexpr auto columns = 90;
    constexpr auto rows = 60;

    for (auto stage: {FieldsStream::Rising, FieldsStream::There})
    {
        const auto& network = fieldsNetwork(stage);
        auto places = Vector<std::optional<SurfacePoint>> {};

        for (auto row = 0; row < rows; ++row)
            for (auto column = 0; column < columns; ++column)
            {
                auto place = Vec3 {(float) (west + column),
                                   fieldsGroundLift,
                                   (float) (north + row)};
                auto height = fieldsLayout().heightAt({place.x, place.z});
                place.y += height;
                auto point = network.closestTo(Frame::at(place), 0.05f);
                places.add(isInStreamCourse(place, 0.1f) ? std::nullopt : point);
            }

        auto reached = Vector<int> {};
        reached.resize(places.size());
        auto start = (-140 - north) * columns + (-50 - west);
        check(places[start].has_value());
        auto open = Vector<int> {start};
        reached[start] = 1;

        while (!open.empty())
        {
            auto here = open.back();
            open.pop_back();

            for (auto [aside, along]: {std::pair {1, 0},
                                       std::pair {-1, 0},
                                       std::pair {0, 1},
                                       std::pair {0, -1}})
            {
                auto column = here % columns + aside;
                auto row = here / columns + along;
                auto next = row * columns + column;

                if (column < 0 || column >= columns || row < 0 || row >= rows
                    || reached[next] || !places[next])
                    continue;

                auto axes = network.axesAt(*places[here]);
                auto goal = network.axesAt(*places[next]).position;
                auto way = goal - axes.position;
                auto end = network
                               .walk(*places[here],
                                     {dot(way, axes.right()), dot(way, axes.forward)},
                                     length(way))
                               .end;

                if (distance(network.axesAt(end).position, goal) < 0.1f)
                {
                    reached[next] = 1;
                    open.add(next);
                }
            }
        }

        auto lost = 0;

        for (auto index = 0; index < places.size(); ++index)
            if (places[index] && !reached[index])
            {
                ++lost;
                std::cout << "cut off: " << west + index % columns << " "
                          << north + index / columns << "\n";
            }

        std::cout << std::count(reached.begin(), reached.end(), 1)
                  << " places reached, " << lost << " cut off\n";
        check(lost == 0);
    }
};

// From the end of the dike's crest, which led nowhere, to the mill gate.
auto tStreamShortens =
    test("Fields/theStreamIsTheShorterWayFromTheDikeToTheMill") = []
{
    const auto& course = streamCourse();
    constexpr auto onBank = 2.7f;
    constexpr auto beside = StreamCourse::rampReach + 1.f;
    auto from = course.crestEnd + Vec3 {-0.6f, 0.02f, -1.f};
    auto gate = fieldsArrival().position;

    auto ofBridge = [&](float aside, float height)
    {
        return (course.stations[course.bridge].aside(aside, height)
                + course.stations[course.bridge + 1].aside(aside, height))
               * 0.5f;
    };

    auto after = fieldsRoute(
        {from,
         (course.crestEnd + course.crestOnward
          + course.stations[course.link].aside(3.4f, 0.86f))
             * (1.f / 3.f),
         (course.stations[course.link].aside(onBank, 0.86f)
          + course.stations[course.link + 1].aside(onBank, 0.86f))
             * 0.5f,
         ofBridge(onBank, 0.86f),
         ofBridge(-beside, 0.03f),
         gate},
        FieldsStream::There);

    // Along the crest to the stairs, down and back.
    auto tour = fieldsTour();
    auto before = Vector<RouteStop> {};

    for (const auto& stop: tour)
    {
        before.add(stop);

        if (stop.patch.find("fields.dike.") == 0)
            break;
    }

    auto metresAfter = routeLength(after, FieldsStream::There);
    auto stairsTop = fieldsNetwork().axesAt(
        {fieldsNetwork().find(before.back().patch), before.back().position});
    auto metresBefore = routeLength(before, FieldsStream::None)
                        + distance(stairsTop.position, from);
    std::cout << "from the dike's end to the mill gate: " << metresBefore
              << " m before, " << metresAfter << " m by the bridge\n";
    check(metresAfter < metresBefore - 8.f);
};
