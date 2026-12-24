#include <Play/PlayFlightPlace.h>
#include <Play/PlayPlace.h>

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>

using namespace nano;
using namespace MissingFigure;

namespace FlyingPlayerTests
{
constexpr auto rates = std::array {30.f, 60.f, 144.f};

// What a flight is watched for, step by step.
struct Watched
{
    explicit Watched(float rate, PlayableSetup setup = playFlightSetup())
        : place(std::move(setup))
        , seconds(1.f / rate)
        , view(place.cameraView(1.f))
        , body(place.playerFrame())
    {
    }

    PlayerInput toward(const Vec3& way) const
    {
        auto heading = place.heading();
        return {.move = {dot(way, heading.right()), dot(way, heading.forward)}};
    }

    void step(const PlayerInput& input)
    {
        auto formBefore = place.flyingPlayer()->form();
        place.step(input, seconds);
        elapsed += seconds;

        auto form = place.flyingPlayer()->form();
        auto here = place.playerFrame();
        auto seen = place.cameraView(1.f);

        formRate = std::max(formRate, std::abs(form - formBefore) / seconds);
        bodySpeed = std::max(bodySpeed,
                             distance(here.position, body.position) / seconds);
        turnRate = std::max(turnRate, angle(here, body) / seconds);

        // The camera's own motion, against the body's.
        auto carried = seen.frame.position - here.position;
        auto before = view.frame.position - body.position;
        cameraSpeed = std::max(cameraSpeed, distance(carried, before) / seconds);
        cameraTurn = std::max(cameraTurn, angle(seen.frame, view.frame) / seconds);
        lean = std::max(lean, std::abs(dot(seen.frame.right(), {0.f, 1.f, 0.f})));

        // What is drawn as one step ends is what the next begins with.
        auto begins = place.cameraView(0.f);
        seam = std::max(seam, distance(begins.frame.position, view.frame.position));

        watchPicture(seen, here);
        view = seen;
        body = here;
    }

    void watchPicture(const CameraView& seen, const Frame& here)
    {
        for (auto height: {0.3f, 1.35f, 1.7f})
        {
            auto local =
                seen.frame.pointToLocal(here.pointAlong(0.f, height, 0.f));
            auto tall = std::tan(seen.verticalFov * 0.5f) * -local.z;

            isInPicture &= local.z < 0.f && std::abs(local.y) < tall
                           && std::abs(local.x) < tall * 16.f / 9.f;
        }

        isInPicture &= place.isPlayerDrawn(1.f);
    }

    static float angle(const Frame& a, const Frame& b)
    {
        auto turn = a.rotation().conjugate() * b.rotation();
        return 2.f * std::atan2(length(turn.xyz()), std::abs(turn.w));
    }

    // False when it took longer than this.
    bool until(const std::function<bool()>& isDone,
               const std::function<PlayerInput()>& input,
               float mostSeconds)
    {
        for (auto spent = 0.f; spent < mostSeconds; spent += seconds)
        {
            if (isDone())
                return true;

            step(input());
        }

        return isDone();
    }

    void hold(const PlayerInput& input, float forSeconds)
    {
        for (auto spent = 0.f; spent < forSeconds; spent += seconds)
            step(input);
    }

    bool takeOff(const Vec3& out = {0.f, 0.f, -1.f})
    {
        return until([&] { return place.isInAir(); },
                     [&] { return toward(out); },
                     12.f);
    }

    bool land(const PlayerInput& input = {})
    {
        auto held = input;
        held.shouldInteract = true;
        return until([&] { return !place.isInAir(); }, [&] { return held; }, 60.f);
    }

    bool isWholePerson() const
    {
        auto feet = place.playerFrame();
        auto point = place.walker().surfacePoint();
        auto ground = place.description().network.axesAt(point);
        return !place.isInAir() && place.flyingPlayer()->form() == 0.f
               && !place.flyingPlayer()->isSeen(1.f)
               && distance(feet.position, ground.position) < 1.e-3f
               && dot(feet.up, ground.up) > 0.9999f;
    }

    void checkSmooth(const char* name) const
    {
        printf("%s: form %.2f/s, body %.1f m/s %.2f rad/s, camera %.1f m/s "
               "%.2f rad/s, lean %.3f, seam %.4f, %.1f s\n",
               name,
               formRate,
               bodySpeed,
               turnRate,
               cameraSpeed,
               cameraTurn,
               lean,
               seam,
               elapsed);
        check(formRate < 0.7f);
        check(bodySpeed < 11.5f);

        // A walker turns this fast on the spot.
        check(turnRate < 7.1f);
        check(cameraSpeed < 6.f);
        check(cameraTurn < 1.f);
        check(seam < 1.e-3f);
        check(isInPicture);
    }

    PlayablePlace place;
    float seconds;
    CameraView view;
    Frame body;

    float elapsed = 0.f;
    float formRate = 0.f;
    float bodySpeed = 0.f;
    float turnRate = 0.f;
    float cameraSpeed = 0.f;
    float cameraTurn = 0.f;
    float lean = 0.f;
    float seam = 0.f;
    bool isInPicture = true;
};

MeshData drawnPlayer(PlayablePlace& place, float blend)
{
    place.bendMeshes(blend);
    auto result = MeshData {};

    for (const auto& instance: place.instances(blend))
        result.append(place.meshes().dynamicMeshes[instance.meshIndex],
                      instance.transform);

    return result;
}

// Between points of one skin that has moved.
float furthestMoved(const MeshData& from, const MeshData& to)
{
    auto most = 0.f;

    for (auto index = 0; index < to.vertices.size(); ++index)
        most = std::max(most,
                        distance(from.vertices[index].position,
                                 to.vertices[index].position));

    return most;
}

std::pair<Vec3, Vec3> bounds(const MeshData& mesh)
{
    auto low = mesh.vertices[0].position;
    auto high = low;

    for (const auto& vertex: mesh.vertices)
    {
        low = min(low, vertex.position);
        high = max(high, vertex.position);
    }

    return {low, high};
}
} // namespace FlyingPlayerTests

auto tFliesTwice = test("FlyingPlayer/fliesLandsWalksAndFliesAgain") = []
{
    using namespace FlyingPlayerTests;

    for (auto rate: rates)
    {
        auto watched = Watched {rate};
        auto& place = watched.place;
        auto start = place.playerFrame().position;

        check(watched.takeOff());
        watched.hold({.move = {0.f, 1.f}}, 5.f);
        check(place.flyingPlayer()->form() == 1.f);
        check(place.playerFrame().position.y > 7.f);
        check(watched.land());
        watched.hold({}, 1.f);
        check(watched.isWholePerson());

        auto landed = place.playerFrame().position;
        check(distance(landed, start) > 20.f);
        watched.hold({.move = {0.f, 1.f}}, 2.f);
        check(distance(landed, place.playerFrame().position) > 1.f);
        check(watched.isWholePerson());

        // By itself to the nearest jetty, and off it again.
        auto guide = GuidedFlight {};
        auto guided = [&] { return guide.input(place, watched.seconds); };
        check(watched.until([&] { return place.isInAir(); }, guided, 90.f));
        check(watched.until([&] { return !place.isInAir(); }, guided, 60.f));
        watched.hold({}, 1.f);
        check(watched.isWholePerson());
        watched.checkSmooth("twice");
    }
};

auto tTurnsBack = test("FlyingPlayer/turnsBackAtOnce") = []
{
    using namespace FlyingPlayerTests;

    for (auto rate: rates)
    {
        // Before the end of the jetty, the arms come down again.
        auto watched = Watched {rate};
        auto& place = watched.place;
        check(watched.until([&]
                            { return place.flyingPlayer()->form() > 0.15f; },
                            [&] { return watched.toward({0.f, 0.f, -1.f}); },
                            8.f));
        watched.until([&] { return watched.isWholePerson(); },
                      [&] { return watched.toward({0.f, 0.f, 1.f}); },
                      3.f);
        check(watched.isWholePerson());

        // And in the air by pulling back, once the ground is left.
        check(watched.takeOff());
        check(watched.until([&] { return !place.isInAir(); },
                            [] { return PlayerInput {.move = {0.f, -1.f}}; },
                            60.f));

        // Still held, which is no wish to walk.
        auto landed = place.playerFrame().position;
        watched.hold({.move = {0.f, -1.f}}, 1.f);
        check(watched.isWholePerson());
        check(distance(landed, place.playerFrame().position) < 0.01f);
        watched.checkSmooth("back");
    }
};

auto tLandsEarly = test("FlyingPlayer/landsWheneverAsked") = []
{
    using namespace FlyingPlayerTests;

    for (auto rate: rates)
        for (auto after: {0.f, 0.5f, 1.2f, 3.f, 8.f})
            for (auto steer: {-1.f, 0.f, 1.f})
            {
                auto watched = Watched {rate};
                check(watched.takeOff());
                watched.hold({.move = {steer, 0.f}}, after);
                check(watched.land({.move = {steer, 0.f}}));
                watched.hold({}, 0.6f);
                check(watched.isWholePerson());
                watched.checkSmooth("early");
            }
};

auto tCalledOff = test("FlyingPlayer/fliesOnWhenLandingIsCalledOff") = []
{
    using namespace FlyingPlayerTests;

    auto watched = Watched {60.f};
    auto& place = watched.place;
    check(watched.takeOff());
    watched.hold({}, 0.5f);
    watched.hold({.shouldInteract = true}, 0.1f);
    check(place.flyingPlayer()->flight().phase() == FlightPhase::Seeking);
    watched.hold({.move = {0.f, 1.f}}, 0.1f);
    check(place.flyingPlayer()->flight().phase() == FlightPhase::Flying);
    watched.hold({}, 10.f);
    check(place.isInAir());
    watched.checkSmooth("called off");
};

auto tRetreats = test("FlyingPlayer/retreatsToWhereItLeftTheGround") = []
{
    using namespace FlyingPlayerTests;

    auto watched = Watched {60.f};
    auto& place = watched.place;
    check(watched.takeOff());
    auto left = place.walker().frame().position;
    watched.hold({}, 4.f);
    place.step({.shouldRetreat = true}, watched.seconds);
    check(watched.isWholePerson());
    check(distance(place.playerFrame().position, left) < 1.e-3f);
    check(distance(place.cameraView(1.f).frame.position, left) < 5.f);
};

auto tCalm = test("FlyingPlayer/keepsTheHorizonLevelWithReducedRoll") = []
{
    using namespace FlyingPlayerTests;

    for (auto isReduced: {false, true})
    {
        auto watched = Watched {60.f};
        watched.place.setReducedRoll(isReduced);
        check(watched.takeOff());
        watched.hold({.move = {1.f, 0.f}}, 8.f);
        check(watched.land());
        watched.checkSmooth(isReduced ? "calm" : "usual");

        if (isReduced)
        {
            check(watched.lean < 1.e-3f);
            check(watched.cameraTurn < FollowCamera::calmTurn + 0.05f);
        }
        else
            check(watched.lean > 0.03f && watched.lean < 0.1f);
    }
};

auto tSkin = test("FlyingPlayer/isOneSkinThatNeverJumps") = []
{
    using namespace FlyingPlayerTests;

    auto watched = Watched {60.f};
    auto& place = watched.place;
    auto last = MeshData {};
    auto lastForm = 0.f;
    auto most = 0.f;
    auto mostSwap = 0.f;
    auto swaps = 0;
    auto lowest = 1.e6f;

    auto look = [&]
    {
        auto drawn = drawnPlayer(place, 1.f);
        auto form = place.flyingPlayer()->form();

        if (!last.isEmpty() && last.vertices.size() == drawn.vertices.size())
            most = std::max(most, furthestMoved(last, drawn));
        else if (!last.isEmpty())
        {
            // From the person's own body to the skin, or back, at one moment.
            constexpr auto moment = 0.002f;
            auto person = form > 0.f ? last : drawn;
            auto skin = drawnPlayer(place, form > 0.f ? moment : 1.f - moment);
            check(skin.vertices.size() != person.vertices.size());

            auto [low, high] = bounds(skin);
            auto [lowBefore, highBefore] = bounds(person);
            mostSwap = std::max(
                {mostSwap, distance(low, lowBefore), distance(high, highBefore)});
            ++swaps;
            check(std::min(form, lastForm) == 0.f);
        }

        auto feet = place.playerFrame().position.y;
        lowest = std::min(lowest, bounds(drawn).first.y - feet);
        last = drawn;
        lastForm = form;
    };

    auto lookOn = [&](const std::function<bool()>& isDone, bool shouldLand)
    {
        for (auto step = 0; step < 3000 && !isDone(); ++step)
        {
            auto input = place.isInAir()
                             ? PlayerInput {.shouldInteract = shouldLand}
                             : watched.toward({0.f, 0.f, -1.f});
            watched.step(input);
            look();
        }
    };

    lookOn([&] { return place.isInAir(); }, false);
    lookOn([&] { return place.flyingPlayer()->form() == 1.f; }, false);
    lookOn([&] { return !place.isInAir(); }, true);

    for (auto step = 0; step < 40; ++step)
    {
        watched.step({});
        look();
    }

    printf("skin: %.3f m a step, %.3f m where it is taken on, %.3f m under foot\n",
           most,
           mostSwap,
           lowest);

    // A wing tip beats at about 15 metres a second on top of the flight.
    check(most < 0.3f);
    check(swaps == 2);
    check(mostSwap < 0.005f);
    check(lowest > -0.05f);
    check(watched.isWholePerson());
};

auto tSounds = test("FlyingPlayer/isHeardBeatingItsWings") = []
{
    using namespace FlyingPlayerTests;

    auto watched = Watched {60.f};
    check(watched.takeOff());
    watched.place.takeSounds();
    watched.hold({}, 3.f);

    auto beats = 0;

    for (const auto& sound: watched.place.takeSounds())
    {
        check(sound.kind == Audio::SoundKind::WingBeat);
        ++beats;
    }

    printf("%d beats in 3 s\n", beats);
    check(beats >= 2 && beats <= 4);
};

auto tOnlyAsked = test("FlyingPlayer/isOnlyThereWhereAskedFor") = []
{
    using namespace FlyingPlayerTests;

    auto plain = playFlightSetup();
    plain.wings.reset();
    auto place = PlayablePlace {plain};
    check(place.flyingPlayer() == nullptr);
    check(place.meshes().dynamicMeshes.size() == 1);

    for (auto step = 0; step < 600; ++step)
        place.step({.move = {0.f, 1.f}}, 1.f / 60.f);

    check(!place.isInAir());
};
