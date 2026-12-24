#include <Canal/PlayableCanal.h>
#include <Game/GameSession.h>

#include <NanoTest/NanoTest.h>
#include <eacp/Core/Utils/Files.h>
#include <eacp/Core/Utils/TemporaryFile.h>

using namespace nano;
using namespace MissingFigure;

namespace StandingUpReloadChecks
{
// As Tests/Canal has it.
constexpr auto personWithin = 1.3f;

struct Folder
{
    Folder()
    {
        eacp::Files::createDirectories(folder.path());
        auto stop = canalStop("towpath.west", {-6.5f, 0.f, 5.f});
        auto record = JourneyRecord {};
        record.stand = {"canal.towpath",
                        {stop.patch, stop.position, {0.f, 1.f}},
                        PlayerForm::Person};
        record.safeStand = record.stand;
        check(saveJourney(Journey {worldGraph(), record}, *options().save));
    }

    GameOptions options() const { return {.save = folder.path() / "stand.json"}; }

    eacp::TemporaryFile folder;
};

void goOnward(GameSession& game, float tick)
{
    const auto& view = game.player().heading();
    auto way = Vec3 {0.f, 0.f, -1.f};
    game.step({.move = {dot(way, view.right()), dot(way, view.forward)}}, tick);
    game.bendMeshes(1.f);
}

void checkReloads(float rate, bool isReduced)
{
    auto folder = Folder {};
    auto game = GameSession {folder.options()};
    auto tick = 1.f / rate;
    game.setReducedRoll(isReduced);
    auto walk = CanalPuzzleWalk {};

    for (auto time = 0.f; time < 90.f && !game.missingSpan()->isBuilt();
         time += tick)
        game.step(walk.next(game.player(), *game.missingSpan(), tick), tick);

    check(game.missingSpan()->isBuilt());
    auto walked = 0.f;

    // Still wholly a lizard, on the way, and nearly there.
    for (auto formLeft: {1.f, 0.7f, 0.3f})
    {
        for (auto time = 0.f;
             time < 12.f && game.player().playerForm() > formLeft;
             time += tick)
        {
            auto from = game.player().walker().frame().position;
            goOnward(game, tick);
            walked += distance(from, game.player().walker().frame().position);
        }

        auto form = game.player().playerForm();
        check(form > 0.f && form <= formLeft);
        check(walked < personWithin);
        game.step({}, tick);
        check(game.save());

        // Comes back as the ground has them there, and stays so.
        auto resumed = GameSession {folder.options()};
        auto here = game.player().walker().frame().position;
        auto there = resumed.player().walker().frame().position;
        check(distance(here, there) < 0.05f);
        check(resumed.player().playerForm() == 0.f);

        for (auto time = 0.f; time < 1.f; time += tick)
        {
            goOnward(resumed, tick);
            check(resumed.player().playerForm() == 0.f);
        }
    }
}
} // namespace StandingUpReloadChecks

using namespace StandingUpReloadChecks;

auto standingUpReloaded = test("Game/reloadingOnTheNewSpanIsAPerson") = []
{
    for (auto rate: {30.f, 144.f})
        for (auto isReduced: {false, true})
            checkReloads(rate, isReduced);
};
