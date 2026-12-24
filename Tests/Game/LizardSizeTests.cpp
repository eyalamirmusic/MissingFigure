#include <Canal/PlayableCanal.h>
#include <Game/GameSession.h>

#include <NanoTest/NanoTest.h>
#include <eacp/Core/Utils/Files.h>
#include <eacp/Core/Utils/TemporaryFile.h>

#include <cstdio>

using namespace nano;
using namespace MissingFigure;

namespace LizardSizeChecks
{
constexpr auto shoreWay = "margin-shore";
constexpr auto atTheDesk = PlayerForms::usualLizardScale;
constexpr auto atThePanel = CanalPuzzle::lizardScale;
constexpr auto tick = 1.f / 60.f;

struct Folder
{
    Folder() { eacp::Files::createDirectories(folder.path()); }

    GameOptions options() const { return {.save = folder.path() / "size.json"}; }

    void beginOnTheTowpath() const
    {
        auto stop = canalStop("towpath.west", {-6.5f, 0.f, 5.f});
        auto record = JourneyRecord {};
        record.stand = {"canal.towpath",
                        {stop.patch, stop.position, {0.f, 1.f}},
                        PlayerForm::Person};
        record.safeStand = record.stand;
        check(saveJourney(Journey {worldGraph(), record}, *options().save));
    }

    eacp::TemporaryFile folder;
};

float sizeIn(const GameSession& game)
{
    return game.player().changingBody()->form().lizardSize();
}

float formIn(const GameSession& game)
{
    return game.player().playerForm();
}

struct Walk
{
    static constexpr auto longest = 60.f;

    void step(const PlayerInput& input)
    {
        auto form = formIn(game);
        auto size = sizeIn(game);
        auto wasCarried = isCarried();
        game.step(input, tick);
        game.bendMeshes(1.f);

        if (sizeIn(game) == size)
            return;

        ++changes;
        isSeen |= form > 0.f || formIn(game) > 0.f || wasCarried;
    }

    bool isCarried() const
    {
        return game.missingSpan() && game.missingSpan()->isCarrying();
    }

    // To the left of the passage's near door and onward from it.
    void through(const Vector<Vec2>& stops)
    {
        for (const auto& stop: stops)
        {
            auto time = 0.f;

            for (; time < longest; time += tick)
            {
                const auto& at = game.scene().vestibule(shoreWay);
                auto way = at.pointToWorld({-stop.x, 0.f, -stop.y})
                           - game.player().walker().frame().position;

                if (length(way) < 0.25f)
                    break;

                const auto& view = game.player().heading();
                way = normalize(way);
                step({.move = {dot(way, view.right()), dot(way, view.forward)}});
            }

            check(time < longest);
        }
    }

    void along(const Vector<RouteStop>& stops)
    {
        auto walk = GuidedWalk {stops};

        for (auto time = 0.f; time < longest * 2.f; time += tick)
        {
            auto move = walk.move(game.player());

            if (walk.isDone())
                return;

            step({.move = move});
        }

        check(false);
    }

    GameSession& game;
    int changes = 0;
    bool isSeen = false;
};

const Vector<Vec2>& ontoTheMargin()
{
    static const auto stops = Vector<Vec2> {{4.2f, 11.f},
                                            {4.2f, 6.f},
                                            {4.2f, 4.4f},
                                            {4.2f, 2.4f},
                                            {0.f, 2.4f},
                                            {0.f, 0.4f},
                                            {0.f, -1.2f}};
    return stops;
}

const Vector<Vec2>& ontoTheShore()
{
    static const auto stops = Vector<Vec2> {
        {0.f, 0.4f}, {0.f, 2.4f}, {4.2f, 2.4f}, {4.2f, 4.4f}, {4.2f, 6.f}};
    return stops;
}

void checkResumed(GameSession& game, const Folder& folder, float size)
{
    check(game.save());
    auto resumed = GameSession {folder.options()};
    check(resumed.scene().name() == game.scene().name());
    check(sizeIn(resumed) == size);
}
} // namespace LizardSizeChecks

using namespace LizardSizeChecks;

auto lizardSizes = test("Game/lizardIsAsLargeAsEachPlaceWants") = []
{
    auto folder = Folder {};
    folder.beginOnTheTowpath();
    auto game = GameSession {folder.options()};
    auto walk = Walk {game};
    check(game.scene().name() == "canal");
    check(sizeIn(game) == atThePanel);

    // Through the page as it is on the desk.
    walk.through(ontoTheMargin());
    check(game.scene().name() == "desk");
    check(formIn(game) == 1.f);
    check(sizeIn(game) == atTheDesk);
    check(walk.changes == 1);
    checkResumed(game, folder, atTheDesk);

    // Still so out of it, until there is a person again.
    walk.through(ontoTheShore());
    check(game.scene().name() == "canal");
    check(formIn(game) > 0.f);
    check(sizeIn(game) == atTheDesk);
    checkResumed(game, folder, atTheDesk);
    walk.through({{4.2f, 11.f}});
    check(formIn(game) == 0.f);
    check(sizeIn(game) == atThePanel);
    check(walk.changes == 2);

    auto puzzle = CanalPuzzleWalk {};
    auto wasOnPanel = false;

    for (auto time = 0.f; time < 150.f && !puzzle.isDone(); time += tick)
    {
        walk.step(puzzle.next(game.player(), *game.missingSpan(), tick));

        if (wasOnPanel || !game.player().walker().patchId().starts_with("panel."))
            continue;

        wasOnPanel = true;
        check(formIn(game) == 1.f);
        check(sizeIn(game) == atThePanel);
        checkResumed(game, folder, atThePanel);
    }

    check(wasOnPanel);
    check(puzzle.isDone());
    check(game.missingSpan()->isBuilt());
    check(sizeIn(game) == atThePanel);
    check(walk.changes == 2);

    // Whoever landed is another body, which has to change as well.
    walk.along({canalStop("far.stair", {0.2f, 3.06f, -5.f}),
                canalStop("far.tread", {0.2f, 1.36f, -3.4f}),
                canalStop("span.head", {0.2f, 1.36f, -3.15f}),
                canalStop("span.stair", {0.2f, 0.f, -1.5f}),
                canalStop("span.foot", {0.2f, 0.f, -0.1f}),
                canalStop("span.threshold", {0.2f, 0.f, 0.3f}),
                canalStop("service.ledge", {0.f, 0.f, 2.6f}),
                canalStop("towpath.west", {-1.f, 0.f, 5.4f})});
    walk.through(ontoTheMargin());
    check(game.scene().name() == "desk");
    check(formIn(game) == 1.f);
    check(sizeIn(game) == atTheDesk);
    check(walk.changes == 3);
    checkResumed(game, folder, atTheDesk);

    check(!walk.isSeen);
};
