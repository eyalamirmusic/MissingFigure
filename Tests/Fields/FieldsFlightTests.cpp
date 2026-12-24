#include "DrawnGround.h"

#include <Fields/PlayableFields.h>

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <iostream>

using namespace nano;
using namespace MissingFigure;

namespace FieldsFlightChecks
{
using FieldsWalkChecks::DrawnGround;

// Over every roof and under the sky.
constexpr auto overEverything = 1000.f;

float distanceToTriangle(const Vec3& point,
                         const Vec3& a,
                         const Vec3& b,
                         const Vec3& c)
{
    auto normal = cross(b - a, c - a);
    auto squared = lengthSquared(normal);

    auto isWithin = squared > 1.e-12f;

    for (auto [from, to]: {std::pair {a, b}, std::pair {b, c}, std::pair {c, a}})
        isWithin = isWithin && dot(cross(to - from, point - from), normal) >= 0.f;

    if (isWithin)
        return std::abs(dot(point - a, normal)) / std::sqrt(squared);

    auto nearest = 1.e6f;

    for (auto [from, to]: {std::pair {a, b}, std::pair {b, c}, std::pair {c, a}})
    {
        auto along = to - from;
        auto share = std::clamp(dot(point - from, along)
                                    / std::max(lengthSquared(along), 1.e-12f),
                                0.f,
                                1.f);
        nearest = std::min(nearest, distance(point, from + along * share));
    }

    return nearest;
}

// From the nearest of the tiles and the free birds, as drawn.
float nearestOfFlocks(const PlayablePlace& place, const Vec3& point)
{
    auto nearest = 1.e6f;

    for (const auto& instance: place.instances(1.f))
    {
        const auto& mesh = place.meshes().dynamicMeshes[instance.meshIndex];

        if (mesh.vertices.empty()
            || mesh.vertices[0].objectId < FieldsFlocks::firstObject)
            continue;

        auto local = instance.transform.pointToLocal(point);
        auto at = [&](int index)
        { return mesh.vertices[(int) mesh.indices[index]].position; };

        for (auto index = 0; index < mesh.indices.size(); index += 3)
            nearest = std::min(
                nearest,
                distanceToTriangle(local, at(index), at(index + 1), at(index + 2)));
    }

    return nearest;
}

struct Landing
{
    Vec3 place;
    std::string patch;
};

void checkFlights(int rate)
{
    auto place = PlayableFields {fieldsPlayableSetup(fieldsArrival())};
    auto ground = DrawnGround {place.description().staticMesh};
    auto pilot = FieldsPilot {fieldsFlights()};
    auto seconds = 1.f / (float) rate;
    auto landings = Vector<Landing> {};

    auto flown = 0.f;
    auto highest = 0.f;
    auto overGround = 1.e6f;
    auto flockClear = 1.e6f;
    auto cameraClear = 1.e6f;
    auto cameraOver = 1.e6f;
    auto nearestPrintEye = 1.e6f;
    auto mostMoved = 0.f;
    auto lastEye = place.cameraView(1.f).frame.position;
    auto slowestStep = 0.f;

    for (auto step = 0; step < 900 * rate && !pilot.isDone(); ++step)
    {
        auto wasInAir = place.isInAir();
        auto input = pilot.input(place);
        auto began = std::chrono::steady_clock::now();
        place.step(input, seconds);
        auto stepped = std::chrono::steady_clock::now();

        using Milliseconds = std::chrono::duration<float, std::milli>;
        slowestStep = std::max(slowestStep, Milliseconds {stepped - began}.count());

        auto body = place.playerFrame().position;
        auto eye = place.cameraView(1.f).frame.position;

        if (wasInAir && !place.isInAir())
            landings.add({body, place.walker().patchId()});

        if (place.isInAir())
        {
            flown += seconds;
            highest = std::max(highest, body.y);
            overGround =
                std::min(overGround, body.y - ground.below(body, overEverything));
            nearestPrintEye = std::min(
                nearestPrintEye,
                distance(eye, fieldsReferenceCamera().frame.position));
            mostMoved = std::max(mostMoved, distance(eye, lastEye) / seconds);
        }

        lastEye = eye;
        cameraOver = std::min(cameraOver, eye.y - ground.below(eye, eye.y + 3.f));

        if (step % (rate / 5) == 0)
        {
            place.bendMeshes(1.f);
            auto middle = body + Vec3 {0.f, 1.f, 0.f};
            flockClear = std::min(flockClear, nearestOfFlocks(place, middle));
            cameraClear = std::min(cameraClear, nearestOfFlocks(place, eye));
        }
    }

    std::cout << rate << " Hz: " << flown << " s in the air, up to " << highest
              << ", over ground " << overGround << ", flocks " << flockClear
              << " off, camera " << cameraClear << " off and " << cameraOver
              << " over ground, " << nearestPrintEye << " from the print's eye, "
              << mostMoved << " m/s; slowest step " << slowestStep
              << " ms\n";

    if (!pilot.isDone())
    {
        auto body = place.playerFrame().position;
        std::cout << "stuck at " << body.x << " " << body.y << " " << body.z << " on "
                  << place.walker().patchId() << "\n";
    }

    for (const auto& landing: landings)
        std::cout << "landed at " << landing.place.x << " " << landing.place.y << " "
                  << landing.place.z << " on " << landing.patch << "\n";

    check(pilot.isDone());
    check(landings.size() == 2);

    if (landings.size() == 2)
    {
        check(landings[0].place.x < -5.f);
        check(landings[1].place.x > 5.f);
    }

    check(overGround > -0.02f);
    check(cameraOver > 0.1f);
    check(flockClear > 0.95f * FieldsFlocks::clearance);
    check(cameraClear > 0.95f * FieldsFlocks::clearance);
    check(nearestPrintEye < 15.f);
    check(mostMoved < 40.f);
}
} // namespace FieldsFlightChecks

using namespace FieldsFlightChecks;

auto tFieldsFlightSlow = test("Fields/bothSidesAreFlownToAtThirtyStepsASecond") = []
{ checkFlights(30); };

auto tFieldsFlightFast =
    test("Fields/bothSidesAreFlownToAtOneHundredAndFortyFour") = []
{ checkFlights(144); };

auto tFieldsAirspace = test("Fields/nothingStandsAsHighAsTheLowestFlight") = []
{
    auto setup = fieldsPlayableSetup(fieldsArrival());
    auto ground = DrawnGround {setup.staticMesh};
    const auto& air = setup.wings->airspace;
    auto highest = Vec3 {};

    for (auto x = -190.f; x <= 190.f; x += 0.5f)
    {
        for (auto z = -400.f; z <= 250.f; z += 0.5f)
        {
            if (air.room({x, z}) < 0.f)
                continue;

            auto top = ground.below({x, 0.f, z}, overEverything);

            if (top > highest.y)
                highest = {x, top, z};
        }
    }

    std::cout << "highest thing " << highest.y << " at " << highest.x << " "
              << highest.z << "\n";
    check(highest.y < air.lowest - 4.f);
    check(air.radius > 3.f * setup.wings->limits.turningRadius());

    for (const auto& spot: {fieldsArrival(),
                            fieldsLanding(),
                            fieldsDikeWalk(false),
                            fieldsDikeWalk(true)})
        check(air.room(levelOf(spot.position)) > 5.f);
};

// Asked for anywhere, whichever way one flies.
auto tFieldsEarlyLanding =
    test("Fields/anEarlyLandingIsAlwaysOnLevelOpenGround") = []
{
    constexpr auto rate = 60;

    auto setup = fieldsPlayableSetup(fieldsArrival());
    auto ground = DrawnGround {setup.staticMesh};
    const auto& network = setup.network;
    const auto& wings = *setup.wings;
    auto flight = Flight {network, wings.airspace, wings.limits};
    auto longest = 0.f;
    auto lowest = 1.e6f;
    auto count = 0;
    auto onDikes = Array<int, 2> {};
    auto inFront = Array<int, 2> {};

    for (auto x = -150.f; x <= 150.f; x += 50.f)
    {
        for (auto z = -350.f; z <= 200.f; z += 50.f)
        {
            if (wings.airspace.room({x, z}) < 0.f)
                continue;

            auto turn = twoPi * 0.3f * (float) count;
            auto height = count % 3 == 0 ? wings.airspace.highest : 45.f;
            flight.start(
                Frame::at({x, height, z}).turnedAbout({0.f, 1.f, 0.f}, turn),
                wings.limits.cruiseSpeed);
            flight.requestLanding();
            ++count;

            auto step = 0;

            while (flight.phase() != FlightPhase::Landed && step < 120 * rate)
            {
                flight.step({}, 1.f / (float) rate);
                ++step;

                auto place = flight.frame().position;
                auto over = place.y - ground.below(place, overEverything);

                if (over < std::min(lowest, -0.02f))
                    std::cout << "in something, " << over << " at " << place.x << " "
                              << place.y << " " << place.z << "\n";

                lowest = std::min(lowest, over);
            }

            check(flight.phase() == FlightPhase::Landed);
            longest = std::max(longest, (float) step / (float) rate);

            auto spot = flight.frame();
            auto on = network.closestTo(spot, 0.02f);
            check(on.has_value());

            if (!on)
                continue;

            check(!network.patch(on->patch).transitional);
            check(network.axesAt(*on).up.y > 0.99999f);

            auto side = spot.position.x < 0.f ? 0 : 1;
            onDikes[side] +=
                network.patch(on->patch).id.find("dike.") != std::string::npos;
            inFront[side] += spot.position.z > -145.f;
        }
    }

    std::cout << count << " landings, " << longest << " s at most, " << lowest
              << " over what is drawn; on the dikes " << onDikes[0] << " and "
              << onDikes[1] << ", in the front fields " << inFront[0] << " and "
              << inFront[1] << "\n";
    check(lowest > -0.02f);
    check(longest < 60.f);

    for (auto side: {0, 1})
    {
        check(onDikes[side] > 0);
        check(inFront[side] > 0);
    }
};
