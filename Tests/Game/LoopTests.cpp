#include <DeskPlace/DeskSite.h>
#include <Game/GameSession.h>
#include <Relativity/PlayableRelativity.h>

#include <NanoTest/NanoTest.h>
#include <eacp/Core/Utils/Files.h>
#include <eacp/Core/Utils/TemporaryFile.h>

#include <algorithm>
#include <cmath>
#include <cstdio>

using namespace nano;
using namespace MissingFigure;

namespace LoopChecks
{
constexpr auto shoreWay = "margin-shore";

template <typename Item>
Vector<Item> reversed(const Vector<Item>& items)
{
    auto result = Vector<Item> {};

    for (auto index = items.size() - 1; index >= 0; --index)
        result.add(items[index]);

    return result;
}

// To the left of a near door and onward from it, to well out of the far one.
Vector<Vec2> onward()
{
    return {{0.f, 0.4f}, {0.f, 2.4f}, {4.2f, 2.4f}, {4.2f, 4.4f}, {4.2f, 6.f}};
}

Vector<Vec2> backward()
{
    auto stops = reversed(onward());
    stops.add({0.f, -1.2f});
    return stops;
}

struct Folder
{
    Folder() { eacp::Files::createDirectories(folder.path()); }

    GameOptions options() const { return {.save = folder.path() / "loop.json"}; }

    eacp::TemporaryFile folder;
};

// In the frame of the passage walked to, which has the same numbers in both places.
struct Moment
{
    Vec3 feet;
    Vec3 eye;
    Vec3 looking;

    // Of what is drawn, as in DeskSceneTests: which mesh, the mean of its points and
    // the middle of the box round them.
    int mesh = -1;
    Vec3 body;
    Vec3 box;
    float low = 0.f;
    float high = 0.f;
    float form = 0.f;
    bool isDrawn = false;
};

Moment momentOf(GameSession& game, const std::string& path)
{
    game.bendMeshes(1.f);

    const auto& player = game.player();
    auto feet = player.walker().frame();
    auto camera = player.cameraView(1.f).frame;
    auto toPassage = game.scene().vestibule(path).inverse();

    auto result = Moment {};
    result.feet = toPassage.pointToWorld(feet.position);
    result.eye = toPassage.pointToWorld(camera.position);
    result.looking = toPassage.directionToWorld(camera.forward);
    result.form = player.playerForm();

    auto low = Vec3 {1.e6f, 1.e6f, 1.e6f};
    auto high = low * -1.f;
    result.low = 1.e6f;
    result.high = -1.e6f;

    for (const auto& each: player.instances(1.f))
    {
        const auto& vertices =
            player.meshes().dynamicMeshes[each.meshIndex].vertices;
        auto sum = Vec3 {};
        result.isDrawn = true;

        for (const auto& vertex: vertices)
        {
            auto world = each.transform.pointToWorld(vertex.position);
            auto height = dot(world - feet.position, feet.up);
            result.low = std::min(result.low, height);
            result.high = std::max(result.high, height);

            auto place = toPassage.pointToWorld(world);
            sum += place;
            low = {std::min(low.x, place.x),
                   std::min(low.y, place.y),
                   std::min(low.z, place.z)};
            high = {std::max(high.x, place.x),
                    std::max(high.y, place.y),
                    std::max(high.z, place.z)};
        }

        result.mesh = each.meshIndex;
        result.body = sum / (float) vertices.size();
    }

    result.box = (low + high) * 0.5f;
    return result;
}

struct Most
{
    void keep(float candidate, float time)
    {
        if (candidate <= value)
            return;

        value = candidate;
        at = time;
    }

    float value = 0.f;
    float at = 0.f;
};

struct Watch
{
    Watch(GameSession& gameToWatch, float rate, const std::string& firstPath)
        : game(gameToWatch)
        , seconds(1.f / rate)
        , path(firstPath)
        , last(momentOf(game, path))
        , shown(game.shownScene())
    {
    }

    bool isInPassage() const
    {
        return Vestibule::isInside(game.player().walker().patchId());
    }

    // Must be a passage of the scene stood in.
    void head(const std::string& nextPath)
    {
        path = nextPath;
        last = momentOf(game, path);
    }

    void step(const Vec2& move)
    {
        auto wasInside = isInPassage();

        // On the desk everything about the player is as much faster.
        auto pace = wasInside ? 1.f : std::max(1.f, game.scene().playerPace());
        game.step({.move = move}, seconds);
        time += seconds;

        auto now = momentOf(game, path);
        auto speed = [&](const Vec3& before, const Vec3& after)
        { return distance(before, after) / (seconds * pace); };

        feet.keep(speed(last.feet, now.feet), time);
        eye.keep(speed(last.eye, now.eye), time);
        change.keep(std::abs(now.form - last.form) / seconds, time);
        turn.keep(std::acos(std::clamp(dot(last.looking, now.looking), -1.f, 1.f))
                      / seconds,
                  time);

        if (last.isDrawn && now.isDrawn)
        {
            // What jumps takes both along; a reaching limb or a fold only one.
            auto byBox = speed(last.box, now.box);
            auto byMean = last.mesh == now.mesh ? speed(last.body, now.body) : byBox;
            auto& most = game.scene().name() == "court" ? bodyInCourt : body;
            most.keep(std::min(byBox, byMean), time);
        }

        if (wasInside && isInPassage())
        {
            changedInside = std::max(changedInside, std::abs(now.form - last.form));
            fastestInside = std::max(fastestInside, speed(last.feet, now.feet));
        }

        if (now.isDrawn && isInPassage())
        {
            lowest = std::min(lowest, now.low);
            highest = std::max(highest, now.high);
        }

        if (game.scene().name() == "canal")
        {
            grown += std::max(0.f, now.form - last.form);
            shrunk += std::max(0.f, last.form - now.form);
        }

        swaps += game.shownScene() != shown;
        shown = game.shownScene();
        last = now;
    }

    // Round the corners of a passage, looking where they go.
    void through(const std::string& passage, const Vector<Vec2>& stops)
    {
        head(passage);

        for (const auto& stop: stops)
        {
            auto left = [&] { return stop - Vec2 {-last.feet.x, -last.feet.z}; };
            auto until = time + longestStretch;

            while (length(left()) > 0.2f && time < until)
            {
                auto way = left();
                const auto& at = game.scene().vestibule(path);
                auto wanted = normalize(at.right() * -way.x + at.forward * way.y);
                const auto& heading = game.player().heading();
                auto toLeft = std::atan2(-dot(wanted, heading.right()),
                                         dot(wanted, heading.forward));
                auto most = 2.4f * seconds;
                game.look({std::clamp(toLeft, -most, most), 0.f});
                step({0.f, 1.f});
            }

            isStuck |= time >= until;
        }
    }

    void along(const Vector<RouteStop>& stops)
    {
        auto walk = GuidedWalk {stops};
        auto until = time + longestStretch * (float) stops.size();

        while (time < until)
        {
            auto move = walk.move(game.player());

            if (walk.isDone())
                return;

            step(move);
        }

        isStuck = true;
    }

    void checkSmooth(const char* name) const
    {
        std::printf("  %s, %.0f s: feet %.2f m/s at %.1f, body %.2f at %.1f, in the "
                    "court %.2f at %.1f, camera %.2f at %.1f\n",
                    name,
                    time,
                    feet.value,
                    feet.at,
                    body.value,
                    body.at,
                    bodyInCourt.value,
                    bodyInCourt.at,
                    eye.value,
                    eye.at);
        std::printf("  turns %.2f rad/s at %.1f, form %.2f in a second at %.1f; in "
                    "the passages: %.2f to %.2f m, %.2f m/s\n",
                    turn.value,
                    turn.at,
                    change.value,
                    change.at,
                    lowest,
                    highest,
                    fastestInside);

        check(!isStuck);
        check(changedInside == 0.f);
        check(fastestInside < 1.3f * 1.05f);
        check(feet.value < 2.2f);
        check(body.value < 3.5f);
        check(bodyInCourt.value < 7.f);
        check(eye.value < 11.f);
        check(change.value < 2.f / 4.2f);
        check(lowest > -0.1f);
        check(highest < 2.f);
    }

    static constexpr auto longestStretch = 40.f;

    GameSession& game;
    float seconds;
    std::string path;
    Moment last;
    int shown;
    int swaps = 0;
    float time = 0.f;
    bool isStuck = false;

    Most feet;
    Most body;

    // Where walking off the head of a stair lifts it at once.
    Most bodyInCourt;
    Most eye;
    Most turn;
    Most change;
    float changedInside = 0.f;
    float fastestInside = 0.f;
    float lowest = 0.f;
    float highest = 0.f;

    // All the changes of form in the canal, towards the lizard and towards the person.
    float grown = 0.f;
    float shrunk = 0.f;
};

bool isNear(float value, float expected)
{
    return std::abs(value - expected) < 0.01f;
}

void checkMap(const GameSession& game)
{
    const auto& journey = game.journey();

    for (const auto* place: {"court.book-landing",
                             "court.mill-door",
                             "desk.page",
                             "desk.margin",
                             "canal.towpath"})
        check(journey.record().places.contains(std::string {place}));

    for (const auto* path: {"book-landing", "margin-shore", "low-door"})
        check(journey.isWalked(*journey.graph().findPath(path)));
}

void checkResumed(GameSession& game, const Folder& folder)
{
    check(game.save());

    auto resumed = GameSession {folder.options()};
    auto was = game.player().walker().frame();
    auto is = resumed.player().walker().frame();
    check(resumed.scene().name() == game.scene().name());
    check(resumed.player().walker().patchId() == game.player().walker().patchId());
    check(distance(was.position, is.position) < 0.01f);
    check(dot(was.forward, is.forward) > 0.999f);
    check(std::abs(resumed.player().playerForm() - game.player().playerForm())
          < 0.01f);
    check(resumed.journey().place().id == game.journey().place().id);
}

// Past the end of the margin there and in front of it, which the passage's own stops
// begin with.
Vector<RouteStop> fromTheMargin()
{
    auto result = Vector<RouteStop> {};

    for (auto index = 1; index < deskSite().walkBack.size(); ++index)
        result.add(deskSite().walkBack[index]);

    return result;
}

// Along the towpath to the front of the low door, by the passage out of the page.
const Vec2 beforeLowDoor {2.2f, 11.2f};

void checkLoopByTheBook()
{
    auto folder = Folder {};
    auto game = GameSession {folder.options()};
    auto watch = Watch {game, 30.f, "book-landing"};
    check(!game.journey().record().places.contains(std::string {"desk.margin"}));

    watch.along(walkTo("exit.book.door"));
    watch.through("book-landing", onward());
    check(game.scene().name() == "desk");
    check(watch.swaps == 1);
    check(watch.last.form == 0.f);

    watch.head(shoreWay);
    watch.along(reversed(deskSite().walkBack));
    check(game.journey().place().id == "desk.margin");
    check(watch.last.form == 1.f);

    watch.through(shoreWay, onward());
    check(game.scene().name() == "canal");
    check(game.journey().place().id == "canal.towpath");
    check(watch.swaps == 2);
    checkResumed(game, folder);

    watch.through(shoreWay, {beforeLowDoor});
    check(watch.last.form == 0.f);

    watch.through("low-door", backward());
    check(game.scene().name() == "court");
    check(game.journey().record().stand.form == PlayerForm::Person);
    check(watch.swaps == 3);

    // A person again, once and for good.
    check(watch.grown == 0.f);
    check(isNear(watch.shrunk, 1.f));
    checkMap(game);
    watch.checkSmooth("by the book");
}

void checkLoopByTheCanal()
{
    auto folder = Folder {};
    auto game = GameSession {folder.options()};
    auto watch = Watch {game, 30.f, "low-door"};

    watch.along(walkTo("exit.mill"));
    watch.through("low-door", onward());
    check(game.scene().name() == "canal");
    check(watch.swaps == 1);
    check(watch.last.form == 0.f);

    watch.through(shoreWay, {beforeLowDoor});
    check(watch.last.form == 0.f);
    watch.through(shoreWay, backward());
    check(game.scene().name() == "desk");
    check(game.journey().place().id == "desk.margin");
    check(game.journey().record().stand.form == PlayerForm::Lizard);
    check(watch.last.form == 1.f);
    check(watch.swaps == 2);
    checkResumed(game, folder);

    watch.head("book-landing");
    watch.along(fromTheMargin());
    check(watch.last.form == 0.f);
    watch.through("book-landing", backward());
    check(game.scene().name() == "court");
    check(game.journey().record().stand.form == PlayerForm::Person);
    check(watch.swaps == 3);

    check(isNear(watch.grown, 1.f));
    check(watch.shrunk == 0.f);
    checkMap(game);
    watch.checkSmooth("by the canal");
}

// Saved at the end of the margin, facing its door.
void standOnTheMargin(const Folder& folder)
{
    const auto& door = deskSite().marginDoor;
    const auto& stop = deskSite().walkBack[0];
    const auto& network = deskSite().network;
    const auto& margin = network.patch(network.find(door.patch));
    auto way = normalize(margin.closestTo(door.frame.position) - stop.position);

    auto record = JourneyRecord {};
    record.stand = {
        "desk.margin", {stop.patch, stop.position, way}, PlayerForm::Lizard};
    record.safeStand = record.stand;
    check(saveJourney(Journey {worldGraph(), record}, *folder.options().save));
}

void checkShoreAlone(float rate)
{
    auto folder = Folder {};
    standOnTheMargin(folder);
    auto game = GameSession {folder.options()};
    check(game.scene().name() == "desk");

    auto watch = Watch {game, rate, shoreWay};
    check(watch.last.form == 1.f);

    // In the canal's half of the passage, and saved there.
    watch.through(shoreWay, {{0.f, 0.4f}, {0.f, 2.4f}, {4.2f, 2.4f}});
    check(watch.isInPassage());
    check(game.scene().name() == "canal");
    check(watch.last.form == 1.f);
    checkResumed(game, folder);

    watch.through(shoreWay, {{4.2f, 4.4f}, {4.2f, 6.f}, {4.2f, 11.f}});
    check(watch.last.form == 0.f);
    check(watch.grown == 0.f);
    check(isNear(watch.shrunk, 1.f));
    check(watch.swaps == 1);

    watch.through(shoreWay, backward());
    check(game.scene().name() == "desk");
    check(watch.last.form == 1.f);
    check(isNear(watch.grown, 1.f));
    check(isNear(watch.shrunk, 1.f));
    check(watch.swaps == 2);
    watch.checkSmooth(rate < 100.f ? "the shore at 30 Hz" : "the shore at 144 Hz");
}

struct Bounds
{
    void add(const Vec3& point)
    {
        low = {std::min(low.x, point.x),
               std::min(low.y, point.y),
               std::min(low.z, point.z)};
        high = {std::max(high.x, point.x),
                std::max(high.y, point.y),
                std::max(high.z, point.z)};
    }

    bool overlaps(const Bounds& other) const
    {
        return low.x < other.high.x && other.low.x < high.x && low.y < other.high.y
               && other.low.y < high.y && low.z < other.high.z
               && other.low.z < high.z;
    }

    Vec3 low {1.e6f, 1.e6f, 1.e6f};
    Vec3 high {-1.e6f, -1.e6f, -1.e6f};
};

Bounds shorePassageIn(const char* scene)
{
    auto place = bookWorld().openScene(scene, Journey {});
    const auto& at = place->vestibule(shoreWay);
    auto result = Bounds {};

    for (const auto& vertex: placeCrossing(shoreWay).vestibule.mesh().vertices)
        result.add(at.pointToWorld(vertex.position));

    std::printf("  %s: %.1f %.1f %.1f to %.1f %.1f %.1f\n",
                scene,
                result.low.x,
                result.low.y,
                result.low.z,
                result.high.x,
                result.high.y,
                result.high.z);
    return result;
}
} // namespace LoopChecks

auto loopByTheBook = test("Game/loopByTheBookAndHomeByTheLowDoor") = []
{ LoopChecks::checkLoopByTheBook(); };

auto loopByTheCanal = test("Game/loopByTheLowDoorAndHomeByTheBook") = []
{ LoopChecks::checkLoopByTheCanal(); };

auto loopShore30 = test("Game/marginToTheShoreAndBackAt30") = []
{ LoopChecks::checkShoreAlone(30.f); };

auto loopShore144 = test("Game/marginToTheShoreAndBackAt144") = []
{ LoopChecks::checkShoreAlone(144.f); };

auto loopApart = test("Game/shorePassageIsNotInTheSamePlaceTwice") = []
{
    check(!LoopChecks::shorePassageIn("desk").overlaps(
        LoopChecks::shorePassageIn("canal")));
};
