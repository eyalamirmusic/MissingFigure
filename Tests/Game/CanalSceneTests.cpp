#include <Canal/PlayableCanal.h>
#include <Game/CanalScene.h>
#include <Game/GameSession.h>

#include <NanoTest/NanoTest.h>
#include <eacp/Core/Utils/Files.h>
#include <eacp/Core/Utils/TemporaryFile.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>

using namespace nano;
using namespace MissingFigure;

namespace CanalSceneChecks
{
using Clock = std::chrono::steady_clock;

struct Folder
{
    Folder() { eacp::Files::createDirectories(folder.path()); }

    GameOptions options() const { return {.save = folder.path() / "canal.json"}; }

    void begin(const std::string& place,
               const RouteStop& stop,
               const WorldChanges& changes = {}) const
    {
        auto record = JourneyRecord {};
        record.changes = changes;
        record.stand = {
            place, {stop.patch, stop.position, {0.f, 1.f}}, PlayerForm::Person};
        record.safeStand = record.stand;
        check(saveJourney(Journey {worldGraph(), record}, *options().save));
    }

    eacp::TemporaryFile folder;
};

// The canal's coordinates, in which z falls across the water.
RouteStop onTowpath()
{
    return canalStop("towpath.west", {-6.5f, 0.f, 5.f});
}

RouteStop pastTheSpan()
{
    return canalStop("terrace.walk", {0.f, 3.06f, -7.8f});
}

struct Fastest
{
    void see(GameSession& game, float seconds)
    {
        auto bodyNow = game.player().playerFrame().position;
        auto eyeNow = game.cameraView(1.f).frame.position;

        if (hasSeen)
        {
            body = std::max(body, distance(bodyNow, bodyBefore) / seconds);
            eye = std::max(eye, distance(eyeNow, eyeBefore) / seconds);
        }

        bodyBefore = bodyNow;
        eyeBefore = eyeNow;
        hasSeen = true;
    }

    void took(Clock::duration time, const std::string& patch)
    {
        auto milliseconds = std::chrono::duration<double, std::milli>(time).count();
        total += milliseconds;
        ++steps;

        if (milliseconds > worst)
        {
            worst = milliseconds;
            worstOn = patch;
        }
    }

    double total = 0.0;
    double worst = 0.0;
    std::string worstOn;
    int steps = 0;

    float body = 0.f;
    float eye = 0.f;
    Vec3 bodyBefore;
    Vec3 eyeBefore;
    bool hasSeen = false;
};

// Until `phase` is reached, or with none until the walk is over.
bool solve(GameSession& game,
           float rate,
           Fastest& fastest,
           std::optional<BridgePhase> phase = {})
{
    constexpr auto longest = 150.f;

    auto walk = CanalPuzzleWalk {};
    auto seconds = 1.f / rate;

    for (auto time = 0.f; time < longest; time += seconds)
    {
        if (phase ? game.missingSpan()->phase() == *phase : walk.isDone())
            return true;

        auto input = walk.next(game.player(), *game.missingSpan(), seconds);
        auto begun = Clock::now();
        game.step(input, seconds);
        game.bendMeshes(1.f);
        fastest.took(Clock::now() - begun, game.player().walker().patchId());
        fastest.see(game, seconds);
    }

    std::printf("  stuck on %s\n", game.player().walker().patchId().c_str());
    return false;
}

bool walkAlong(GameSession& game, const Vector<RouteStop>& stops, float rate)
{
    auto walk = GuidedWalk {stops};

    for (auto time = 0.f; time < 90.f; time += 1.f / rate)
    {
        auto move = walk.move(game.player());

        if (walk.isDone())
            return true;

        game.step({.move = move}, 1.f / rate);
        game.bendMeshes(1.f);
    }

    std::printf("  stuck on %s\n", game.player().walker().patchId().c_str());
    return false;
}

Vector<RouteStop> backOverTheSpan()
{
    return {canalStop("far.stair", {0.2f, 3.06f, -5.f}),
            canalStop("far.tread", {0.2f, 1.36f, -3.4f}),
            canalStop("span.head", {0.2f, 1.36f, -3.15f}),
            canalStop("span.stair", {0.2f, 0.f, -1.5f}),
            canalStop("span.foot", {0.2f, 0.f, -0.1f}),
            canalStop("span.threshold", {0.2f, 0.f, 0.3f}),
            canalStop("service.ledge", {0.f, 0.f, 2.6f}),
            canalStop("towpath.west", {-1.f, 0.f, 5.4f})};
}

bool hasStair(const SurfaceNetwork& ground)
{
    return ground.find("span.stair") >= 0;
}

Journey savedIn(const Folder& folder)
{
    return loadJourney(*folder.options().save).journey;
}

// In the room under the garden: too far from the bird to disturb it, and beside it.
RouteStop farFromTheBird()
{
    return canalStop("under.garden", {-1.f, -0.79f, -6.5f});
}

RouteStop besideTheBird()
{
    return canalStop("under.garden", {3.5f, -0.79f, -7.4f});
}

bool isBirdOnTheWall(const GameSession& game)
{
    const auto& onTheWall = canalLayout().birdFrame.position;

    for (const auto& instance: game.instances(1.f))
        if (distance(instance.transform.position, onTheWall) < 1.e-4f)
            return true;

    return false;
}

void wait(GameSession& game, float seconds)
{
    for (auto time = 0.f; time < seconds; time += 1.f / 30.f)
        game.step({}, 1.f / 30.f);
}

void checkSolved(float rate)
{
    auto folder = Folder {};
    folder.begin("canal.towpath", onTowpath());

    {
        auto game = GameSession {folder.options()};
        auto fastest = Fastest {};
        check(!hasStair(game.scene().ground()));
        check(solve(game, rate, fastest));

        check(game.missingSpan()->isBuilt());
        check(game.player().walker().patchId() == "terrace.walk");
        check(game.player().playerForm() == 0.f);
        check(hasStair(game.scene().ground()));
        check(hasStair(game.player().description().network));
        check(game.journey().hasChange(spanBuiltChange));

        std::printf("  at %.0f Hz: body %.2f m/s, eye %.2f m/s\n",
                    rate,
                    fastest.body,
                    fastest.eye);
        std::printf("  a step takes %.2f ms, at most %.2f ms on %s\n",
                    fastest.total / fastest.steps,
                    fastest.worst,
                    fastest.worstOn.c_str());
        check(fastest.body < 2.f);
        check(fastest.eye < 14.f);

        // And home over it, a person all the way.
        check(walkAlong(game, backOverTheSpan(), rate));
        check(game.player().playerForm() == 0.f);
        check(game.save());
    }

    auto again = GameSession {folder.options()};
    check(again.missingSpan() == nullptr);
    check(hasStair(again.scene().ground()));
    check(again.player().walker().patchId() == "towpath.west");

    auto over = backOverTheSpan();
    std::reverse(over.begin(), over.end());
    over.add(pastTheSpan());
    check(walkAlong(again, over, rate));
    check(again.player().playerForm() == 0.f);
}

struct Folded
{
    float seconds = 0.f;
    WalkerPose end;
    float form = 0.f;
};

// With reduced roll from this many seconds into the fold on; from the start of the
// game below 0, and with none never.
Folded foldWith(float rate, std::optional<float> reducedFrom)
{
    constexpr auto longest = 20.f;

    auto folder = Folder {};
    folder.begin("canal.towpath", onTowpath());
    auto game = GameSession {folder.options()};
    auto fastest = Fastest {};
    auto result = Folded {};
    game.setReducedRoll(reducedFrom && *reducedFrom < 0.f);
    check(solve(game, rate, fastest, BridgePhase::Folding));

    while (!game.missingSpan()->isBuilt() && result.seconds < longest)
    {
        if (reducedFrom && result.seconds >= *reducedFrom)
            game.setReducedRoll(true);

        game.step({}, 1.f / rate);
        result.seconds += 1.f / rate;
    }

    wait(game, 2.f);
    check(game.missingSpan()->isBuilt());
    check(!game.missingSpan()->isCarrying());
    check(game.missingSpan()->fold(1.f) == 1.f);
    check(game.journey().hasChange(spanBuiltChange));
    check(hasStair(game.scene().ground()));

    result.end = game.player().walker().pose();
    result.form = game.player().playerForm();
    return result;
}
} // namespace CanalSceneChecks

using namespace CanalSceneChecks;

auto canalSolved30 =
    test("Game/missingSpanIsBuiltAndSavedAt30") = [] { checkSolved(30.f); };

auto canalSolved144 =
    test("Game/missingSpanIsBuiltAndSavedAt144") = [] { checkSolved(144.f); };

auto canalReduced = test("Game/reducedRollShortensTheFoldToTheSameEnd") = []
{
    for (auto rate: {30.f, 144.f})
    {
        auto usual = foldWith(rate, {});
        check(std::abs(usual.seconds - SpanMechanism::foldSeconds) < 0.1f);

        for (auto from: {-1.f, 1.f})
        {
            auto calm = foldWith(rate, from);
            check(calm.seconds < usual.seconds * 0.5f);
            check(calm.end == usual.end);
            check(calm.form == usual.form);
        }
    }
};

auto canalLeftFolding = test("Game/leavingDuringTheFoldComesBackToAStair") = []
{
    auto folder = Folder {};
    folder.begin("canal.towpath", onTowpath());

    {
        auto game = GameSession {folder.options()};
        auto fastest = Fastest {};
        check(solve(game, 60.f, fastest, BridgePhase::Folding));

        for (auto step = 0; step < 60; ++step)
            game.step({}, 1.f / 60.f);

        check(game.missingSpan()->isCarrying());
        check(!game.journey().hasChange(spanBuiltChange));
    }

    auto again = GameSession {folder.options()};
    auto patch = again.player().walker().patchId();
    check(again.journey().hasChange(spanBuiltChange));
    check(hasStair(again.scene().ground()));
    check(again.scene().name() == "canal");
    check(!patch.starts_with("panel."));
};

auto canalBird = test("Game/birdLeavesTheGardenOnce") = []
{
    auto scene = CanalScene {true};
    auto drawn = [&](float blend)
    {
        auto result = Vector<MeshInstance> {};
        scene.addInstances(blend, result);
        return result;
    };
    const auto& onTheWall = canalLayout().birdFrame;
    auto bird = -1;

    for (const auto& instance: drawn(1.f))
        if (distance(instance.transform.position, onTheWall.position) < 1.e-4f)
            bird = instance.meshIndex;

    check(bird >= 0);

    // How many times it was given a new shape.
    auto stepFor = [&](const Frame& player, float seconds)
    {
        auto reshaped = 0;

        for (auto time = 0.f; time < seconds; time += 1.f / 30.f)
        {
            scene.step(player, 1.f / 30.f);
            reshaped += scene.bend(1.f).contains(bird);
        }

        return reshaped;
    };
    auto hasLeft = [&]
    {
        for (const auto& instance: drawn(1.f))
            if (instance.meshIndex == bird)
                return distance(instance.transform.position, onTheWall.position)
                       > 0.1f;

        return true;
    };

    auto inTheRoom = Frame {}.movedTo({3.5f, -0.79f, -7.4f});
    auto away = Frame {}.movedTo(canalLayout().shoreDoor.position);
    auto all = drawn(1.f).size();

    // Nobody near: it stays where it is, however long.
    check(stepFor(away, GardenBird::flight + 1.f) == 0);
    check(!hasLeft());

    check(stepFor(inTheRoom, 2.f) >= 59);
    check(hasLeft());
    check(drawn(1.f).size() == all);

    stepFor(away, GardenBird::flight);
    check(drawn(1.f).size() == all - 1);

    stepFor(inTheRoom, 2.f);
    check(drawn(1.f).size() == all - 1);
};

auto canalBirdSaved = test("Game/birdStaysGoneAfterAReload") = []
{
    // Left two seconds into its flight, and long after it.
    for (auto seconds: {2.f, GardenBird::flight + 2.f})
    {
        auto folder = Folder {};
        folder.begin("canal.underside", farFromTheBird(), {spanBuiltChange});
        auto drawn = 0;

        {
            auto game = GameSession {folder.options()};
            wait(game, 1.f);
            check(game.player().walker().patchId() == "under.garden");
            check(isBirdOnTheWall(game));
        }

        // Having been in its room is not enough.
        check(!savedIn(folder).hasChange(birdFlownChange));

        {
            auto game = GameSession {folder.options()};
            check(isBirdOnTheWall(game));
            drawn = game.instances(1.f).size();

            check(walkAlong(game, {besideTheBird()}, 30.f));
            wait(game, seconds);
            check(!isBirdOnTheWall(game));
        }

        check(savedIn(folder).hasChange(birdFlownChange));

        auto again = GameSession {folder.options()};
        check(!isBirdOnTheWall(again));
        check(again.instances(1.f).size() == drawn - 1);

        wait(again, 2.f);
        check(!isBirdOnTheWall(again));
        check(again.instances(1.f).size() == drawn - 1);
    }
};

auto canalBirdOldSave = test("Game/saveFromBeforeTheBirdWasSavedStillLoads") = []
{
    auto folder = Folder {};
    eacp::Files::writeFile(*folder.options().save, R"({
        "version": 1,
        "places": ["court.stairs", "canal.towpath", "canal.underside"],
        "changes": ["canal.span-built"],
        "player": {"place": "canal.towpath", "form": "person",
                   "patch": "towpath.west", "position": [0, 0], "heading": [0, 1]}
    })");

    auto loaded = loadJourney(*folder.options().save);
    check(loaded.result == JourneyLoad::Loaded);
    check(loaded.journey.hasChange(spanBuiltChange));
    check(!loaded.journey.hasChange(birdFlownChange));

    auto game = GameSession {folder.options()};
    check(game.scene().name() == "canal");
    check(game.player().walker().patchId() == "towpath.west");
    check(hasStair(game.scene().ground()));
    check(isBirdOnTheWall(game));
};

auto canalUnsolved = test("Game/unsolvedSpanStaysAsItWas") = []
{
    auto folder = Folder {};
    folder.begin("canal.towpath", onTowpath());

    {
        auto game = GameSession {folder.options()};

        // Up to the panel as a lizard, and away again without pressing.
        check(walkAlong(game,
                        {canalStop("towpath.west", {-1.f, 0.f, 5.4f}),
                         canalStop("service.ledge", {-1.f, 0.f, 1.2f}),
                         canalStop("span.threshold", {-1.02f, 0.f, 0.3f})},
                        60.f));
        check(game.player().playerForm() == 1.f);
        check(game.journey().record().stand.form != PlayerForm::Person);

        for (auto step = 0; step < 30; ++step)
            game.step({.shouldInteract = step % 2 == 0}, 1.f / 60.f);

        check(walkAlong(game,
                        {canalStop("service.ledge", {-0.8f, 0.f, 2.f}),
                         canalStop("towpath.west", {-3.f, 0.f, 5.6f})},
                        60.f));
        check(game.player().playerForm() == 0.f);
        check(!hasStair(game.scene().ground()));
        check(game.save());
    }

    check(!savedIn(folder).hasChange(spanBuiltChange));

    auto again = GameSession {folder.options()};
    check(again.missingSpan() != nullptr);
    check(again.missingSpan()->phase() == BridgePhase::Idle);
    check(!hasStair(again.scene().ground()));
};
