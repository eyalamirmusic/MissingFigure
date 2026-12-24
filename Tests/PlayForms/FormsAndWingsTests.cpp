#include <Figures/Curves.h>
#include <Play/PlayFlightPlace.h>
#include <Play/PlayPlace.h>

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <functional>

using namespace nano;
using namespace MissingFigure;

namespace FormsAndWingsTests
{
constexpr auto rates = std::array {30.f, 144.f};
constexpr auto toRiver = Vec3 {0.f, 0.f, -1.f};
constexpr auto inland = Vec3 {0.f, 0.f, 1.f};
constexpr auto smallLizard = 0.21f;

// A lizard far from the river on either bank, a person by the stairs and jetties.
float formOfFields(const Vec3& ground)
{
    return clamp01((std::abs(ground.z) - 24.f) / 5.f);
}

PlayableSetup bothSetup()
{
    auto setup = playFlightSetup();
    setup.playerForms = PlayerForms {.change = formOfFields};
    setup.playerForms->otherLizardScales = {smallLizard};
    return setup;
}

// The same land as another scene of a game would have it, without any flying.
PlayableSetup flightlessSetup()
{
    auto setup = bothSetup();
    setup.wings->airspace = {};
    setup.wings->takeOffs.clear();
    return setup;
}

GroundChange groundOf(const PlayableSetup& setup)
{
    return {.network = setup.network,
            .cameraObstacles = setup.cameraObstacles,
            .airspace = setup.wings->airspace,
            .takeOffs = setup.wings->takeOffs};
}

struct Drawn
{
    int mesh = -1;
    Vector<Vec3> points;
};

Drawn drawnPlayer(PlayablePlace& place, float blend)
{
    place.bendMeshes(blend);
    auto result = Drawn {};

    for (const auto& instance: place.instances(blend))
    {
        result.mesh = instance.meshIndex;

        for (const auto& vertex:
             place.meshes().dynamicMeshes[instance.meshIndex].vertices)
            result.points.add(instance.transform.pointToWorld(vertex.position));
    }

    return result;
}

std::pair<Vec3, Vec3> bounds(const Drawn& drawn)
{
    auto low = drawn.points[0];
    auto high = low;

    for (const auto& point: drawn.points)
    {
        low = min(low, point);
        high = max(high, point);
    }

    return {low, high};
}

// How far apart two pictures of the player are: point by point in one skin, and by
// their outlines where one skin takes over from another.
float apart(const Drawn& from, const Drawn& to)
{
    if (from.mesh != to.mesh)
    {
        auto [low, high] = bounds(from);
        auto [lowAfter, highAfter] = bounds(to);
        return std::max(distance(low, lowAfter), distance(high, highAfter));
    }

    auto most = 0.f;

    for (auto index = 0; index < to.points.size(); ++index)
        most = std::max(most, distance(from.points[index], to.points[index]));

    return most;
}

class Journey
{
public:
    Journey(float rate, PlayableSetup setup)
        : place(std::move(setup))
        , seconds(1.f / rate)
        , body(place.playerFrame())
        , view(place.cameraView(1.f))
        , drawn(drawnPlayer(place, 1.f))
    {
    }

    PlayerInput toward(const Vec3& way) const
    {
        auto heading = place.heading();
        return {.move = {dot(way, heading.right()), dot(way, heading.forward)}};
    }

    float bird() const
    {
        return place.flyingPlayer() ? place.flyingPlayer()->form() : 0.f;
    }

    float lizard() const { return place.playerForm(); }
    float lizardSize() const { return place.changingBody()->form().lizardSize(); }

    void step(const PlayerInput& input)
    {
        auto birdBefore = bird();
        auto lizardBefore = lizard();
        place.step(input, seconds);

        birdRate = std::max(birdRate, std::abs(bird() - birdBefore) / seconds);
        lizardRate =
            std::max(lizardRate, std::abs(lizard() - lizardBefore) / seconds);
        isOneThing = isOneThing && (bird() == 0.f || lizard() == 0.f);

        auto here = place.playerFrame();
        auto seen = place.cameraView(1.f);
        bodySpeed =
            std::max(bodySpeed, distance(here.position, body.position) / seconds);

        auto offset = seen.frame.position - here.position;
        auto offsetBefore = view.frame.position - body.position;
        cameraSpeed =
            std::max(cameraSpeed, distance(offset, offsetBefore) / seconds);
        cameraTurn = std::max(cameraTurn, angle(seen.frame, view.frame) / seconds);

        // What is drawn as one step ends is what the next begins with.
        auto begins = drawnPlayer(place, 0.f);
        auto ends = drawnPlayer(place, 1.f);
        auto& seams = birdBefore > 0.f || bird() > 0.f || place.isInAir()
                          ? asBird
                          : onFoot;
        seams.camera = std::max(seams.camera,
                                distance(place.cameraView(0.f).frame.position,
                                         view.frame.position));
        seams.skin = std::max(seams.skin, apart(drawn, begins));
        skinSpeed = std::max(skinSpeed, apart(begins, ends) / seconds);
        swaps += drawn.mesh != ends.mesh ? 1 : 0;

        body = here;
        view = seen;
        drawn = std::move(ends);
    }

    static float angle(const Frame& a, const Frame& b)
    {
        auto turn = a.rotation().conjugate() * b.rotation();
        return 2.f * std::atan2(length(turn.xyz()), std::abs(turn.w));
    }

    bool until(const std::function<bool()>& isDone,
               const std::function<PlayerInput()>& input,
               float mostSeconds)
    {
        for (auto spent = 0.f; spent < mostSeconds && !isDone(); spent += seconds)
            step(input());

        return isDone();
    }

    bool walkUntil(const std::function<bool()>& isDone, const Vec3& way)
    {
        return until(isDone, [&] { return toward(way); }, 60.f);
    }

    void hold(const PlayerInput& input, float forSeconds)
    {
        for (auto spent = 0.f; spent < forSeconds; spent += seconds)
            step(input);
    }

    bool takeOff()
    {
        return walkUntil([&] { return place.isInAir(); }, toRiver);
    }

    bool land()
    {
        return until([&] { return !place.isInAir(); },
                     [] { return PlayerInput {.shouldInteract = true}; },
                     60.f);
    }

    bool isWholePerson() const
    {
        auto feet = place.playerFrame().position;
        auto ground = place.walker().frame().position;
        return !place.isInAir() && bird() == 0.f && lizard() == 0.f
               && !place.flyingPlayer()->isSeen(0.f)
               && distance(feet, ground) == 0.f;
    }

    void checkSmooth(const char* name) const
    {
        printf("%s at %.0f Hz: bird %.2f/s, lizard %.2f/s, body %.1f m/s, camera "
               "%.1f m/s %.2f rad/s, skin %.1f m/s, %d swaps; seams of camera and "
               "skin %.4f %.4f as a bird, %.4f %.4f on foot\n",
               name,
               1.f / seconds,
               birdRate,
               lizardRate,
               bodySpeed,
               cameraSpeed,
               cameraTurn,
               skinSpeed,
               swaps,
               asBird.camera,
               asBird.skin,
               onFoot.camera,
               onFoot.skin);
        check(isOneThing);
        check(birdRate < 0.7f);
        check(lizardRate < 0.5f);
        check(bodySpeed < 11.5f);
        check(cameraSpeed < 6.f);
        check(cameraTurn < 1.5f);
        check(asBird.camera < 1.e-3f);
        check(asBird.skin < 1.e-3f);

        // The flight, and a wing tip's beat on top.
        check(skinSpeed < 30.f);
    }

    // Metres between the end of one step and the beginning of the next.
    struct Seams
    {
        float camera = 0.f;
        float skin = 0.f;
    };

    PlayablePlace place;
    float seconds;
    Seams asBird;
    Seams onFoot;

private:
    Frame body;
    CameraView view;
    Drawn drawn;

    float birdRate = 0.f;
    float lizardRate = 0.f;
    float bodySpeed = 0.f;
    float cameraSpeed = 0.f;
    float cameraTurn = 0.f;
    float skinSpeed = 0.f;
    int swaps = 0;
    bool isOneThing = true;
};
} // namespace FormsAndWingsTests

auto formsAndWingsJourney = test("FormsAndWings/isEverythingInOneJourney") = []
{
    using namespace FormsAndWingsTests;

    for (auto rate: rates)
    {
        auto journey = Journey {rate, flightlessSetup()};
        auto& place = journey.place;
        auto flying = bothSetup();
        auto flightless = flightlessSetup();

        // A lizard and a person again, on ground nobody flies from.
        check(journey.isWholePerson());
        check(journey.walkUntil([&] { return journey.lizard() == 1.f; }, inland));
        check(journey.walkUntil([&] { return journey.lizard() == 0.f; }, toRiver));
        journey.walkUntil([&]
                          { return place.playerFrame().position.z < 6.2f; },
                          toRiver);
        journey.hold(journey.toward(toRiver), 1.f);
        check(!place.isInAir());
        check(journey.bird() == 0.f);

        // Right on what becomes a take-off, and back for a run-up.
        check(place.changeGround(groundOf(flying)));
        check(place.description().wings->takeOffs.size() == 2);
        check(journey.walkUntil([&]
                                { return place.playerFrame().position.z > 10.f; },
                                inland));
        check(journey.takeOff());

        // In the air everything else waits.
        auto largeLizard = journey.lizardSize();
        place.setLizardScale(smallLizard);
        place.setPlayerForm(1.f);
        check(!place.changeGround(groundOf(flightless)));
        check(!place.landPlayer(groundOf(flightless)));
        check(place.description().wings->takeOffs.size() == 2);
        journey.hold({.move = {0.f, 0.5f}}, 4.f);
        check(place.isInAir());
        check(journey.bird() == 1.f);
        check(journey.lizardSize() == largeLizard);
        check(!place.changeGround(groundOf(flightless)));
        place.setPlayerForm(std::nullopt);
        check(journey.land());

        // Standing where they came down, whatever the ground has there.
        journey.hold({}, 1.f);
        check(journey.isWholePerson());
        check(journey.lizardSize() == smallLizard);
        auto landed = place.playerFrame().position;
        check(landed.z < -15.f);
        check(place.changeGround(groundOf(flightless)));
        check(place.description().wings->takeOffs.empty());

        check(journey.walkUntil([&] { return journey.lizard() == 1.f; }, toRiver));
        check(formOfFields(place.playerFrame().position) == 1.f);
        check(journey.walkUntil([&] { return journey.lizard() == 0.f; }, inland));
        journey.hold({}, 0.5f);
        check(journey.isWholePerson());
        journey.checkSmooth("journey");

        // On foot it is as smooth as for someone who never had wings.
        auto plain = bothSetup();
        plain.wings.reset();
        auto walk = Journey {rate, std::move(plain)};
        check(walk.walkUntil([&] { return walk.lizard() == 1.f; }, inland));
        check(walk.walkUntil([&] { return walk.lizard() == 0.f; }, toRiver));
        walk.walkUntil([&]
                       { return walk.place.playerFrame().position.z < 6.2f; },
                       toRiver);
        walk.hold(walk.toward(toRiver), 1.f);

        // And as the smaller lizard, as soon as walking allows.
        walk.place.setLizardScale(smallLizard);
        walk.place.setPlayerForm(1.f);
        check(walk.walkUntil([&] { return walk.lizard() == 1.f; }, inland));
        walk.place.setPlayerForm(0.f);
        check(walk.walkUntil([&] { return walk.lizard() == 0.f; }, toRiver));
        walk.checkSmooth("without wings");
        check(journey.onFoot.camera < walk.onFoot.camera * 1.1f + 1.e-3f);
        check(journey.onFoot.skin < walk.onFoot.skin * 1.1f + 1.e-3f);
    }
};

auto formsAndWingsOwner = test("FormsAndWings/isOneAtATimeWhateverIsAsked") = []
{
    using namespace FormsAndWingsTests;

    for (auto rate: rates)
    {
        // Asked to be a lizard with the arms already up.
        auto journey = Journey {rate, bothSetup()};
        auto& place = journey.place;
        check(journey.walkUntil([&] { return journey.bird() > 0.1f; }, toRiver));
        place.setPlayerForm(1.f);
        check(!place.landPlayer(groundOf(flightlessSetup())));
        check(journey.takeOff());
        journey.hold({}, 3.f);
        check(journey.land());
        journey.hold({}, 1.f);
        check(journey.isWholePerson());
        check(journey.walkUntil([&] { return journey.lizard() == 1.f; }, toRiver));
        journey.checkSmooth("asked");

        // Turning back from the take-off into one.
        auto back = Journey {rate, bothSetup()};
        check(back.walkUntil([&] { return back.bird() > 0.1f; }, toRiver));
        back.place.setPlayerForm(1.f);
        check(back.walkUntil([&] { return back.lizard() == 1.f; }, inland));
        check(back.bird() == 0.f);
        back.checkSmooth("back");

        // The take-off is gone with the arms up.
        auto gone = Journey {rate, bothSetup()};
        check(gone.walkUntil([&] { return gone.bird() > 0.1f; }, toRiver));
        check(gone.place.changeGround(groundOf(flightlessSetup())));
        gone.hold(gone.toward(toRiver), 3.f);
        check(gone.isWholePerson());
        gone.checkSmooth("gone");
    }
};

auto formsAndWingsLizard = test("FormsAndWings/lizardsDoNotFly") = []
{
    using namespace FormsAndWingsTests;

    for (auto form: {0.4f, 1.f})
    {
        auto setup = bothSetup();
        setup.playerForms = PlayerForms {.form = form};
        auto journey = Journey {30.f, std::move(setup)};
        check(journey.walkUntil(
            [&] { return journey.place.playerFrame().position.z < 6.2f; }, toRiver));
        journey.hold(journey.toward(toRiver), 2.f);
        check(!journey.place.isInAir());
        check(journey.bird() == 0.f);
    }
};

auto formsAndWingsRetreat = test("FormsAndWings/retreatsOutOfTheAir") = []
{
    using namespace FormsAndWingsTests;

    auto journey = Journey {60.f, bothSetup()};
    auto& place = journey.place;
    check(journey.takeOff());
    auto left = place.walker().frame().position;
    journey.hold({}, 3.f);
    place.step({.shouldRetreat = true}, journey.seconds);
    check(journey.isWholePerson());
    check(distance(place.playerFrame().position, left) < 1.e-3f);
    check(distance(place.cameraView(1.f).frame.position, left) < 6.f);

    // Off again, as if nothing had been.
    for (auto step = 0; step < 60; ++step)
        place.step(journey.toward(inland), journey.seconds);

    for (auto step = 0; step < 600 && !place.isInAir(); ++step)
        place.step(journey.toward(toRiver), journey.seconds);

    check(place.isInAir());
};

auto formsAndWingsUnused = test("FormsAndWings/changesNothingWithoutATakeOff") = []
{
    using namespace FormsAndWingsTests;

    auto plain = playStudyFormsSetup();
    auto winged = plain;
    winged.wings = PlayerWings {};

    auto place = PlayablePlace {std::move(plain)};
    auto other = PlayablePlace {std::move(winged)};
    auto isSame = true;
    auto mostForm = 0.f;

    // The bird's is one more, after the player's others.
    check(other.meshes().dynamicMeshes.size()
          == place.meshes().dynamicMeshes.size() + 1);

    auto samePicture = [&]
    {
        auto blend = 0.4f;
        place.bendMeshes(blend);
        other.bendMeshes(blend);
        auto ones = place.instances(blend);
        auto others = other.instances(blend);

        if (ones.size() != others.size()
            || place.cameraView(blend).frame != other.cameraView(blend).frame)
            return false;

        for (auto index = 0; index < ones.size(); ++index)
        {
            const auto& one =
                place.meshes().dynamicMeshes[ones[index].meshIndex].vertices;
            const auto& two =
                other.meshes().dynamicMeshes[others[index].meshIndex].vertices;

            if (ones[index].transform != others[index].transform
                || !std::ranges::equal(one,
                                       two,
                                       [](const MeshVertex& a, const MeshVertex& b)
                                       {
                                           return a.position == b.position
                                                  && a.normal == b.normal;
                                       }))
                return false;
        }

        return true;
    };

    for (auto step = 0; step < 20 * 60; ++step)
    {
        auto input = PlayerInput {.move = {0.f, step < 700 ? 1.f : -1.f}};
        place.step(input, 1.f / 60.f);
        other.step(input, 1.f / 60.f);
        isSame = isSame && samePicture();
        mostForm = std::max(mostForm, place.playerForm());
    }

    check(isSame);
    check(mostForm == 1.f);
};

auto formsAndWingsCosts = test("FormsAndWings/isMadeOnceAndExchangedAtOnce") = []
{
    using namespace FormsAndWingsTests;
    using Clock = std::chrono::steady_clock;

    auto since = [](Clock::time_point begun)
    {
        return std::chrono::duration<double, std::milli>(Clock::now() - begun)
            .count();
    };

    auto plain = bothSetup();
    plain.wings.reset();

    auto begun = Clock::now();
    auto without = PlayablePlace {std::move(plain)};
    auto plainTime = since(begun);

    begun = Clock::now();
    auto place = PlayablePlace {flightlessSetup()};
    auto wingedTime = since(begun);

    begun = Clock::now();
    auto change = BirdChange {};
    auto skinTime = since(begun);

    auto toFlying = groundOf(bothSetup());
    auto toFlightless = groundOf(flightlessSetup());

    begun = Clock::now();
    check(place.changeGround(std::move(toFlying)));
    auto flyingTime = since(begun);

    begun = Clock::now();
    check(place.changeGround(std::move(toFlightless)));
    auto flightlessTime = since(begun);

    const auto& skin = place.meshes().dynamicMeshes[3];
    printf("made in %.0f ms without wings, %.0f with (%.0f a skin); %d vertices "
           "%zu bytes, %d indices; ground exchanged in %.2f ms to fly over, %.2f "
           "ms otherwise\n",
           plainTime,
           wingedTime,
           skinTime,
           (int) skin.vertices.size(),
           skin.vertices.size() * sizeof(MeshVertex),
           (int) skin.indices.size(),
           flyingTime,
           flightlessTime);
    check(place.meshes().dynamicMeshes.size() == 4);
};
