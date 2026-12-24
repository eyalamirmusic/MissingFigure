#include <DeskPlace/DeskSite.h>
#include <Game/GameSession.h>
#include <Relativity/PlayableRelativity.h>

#include <NanoTest/NanoTest.h>
#include <eacp/Core/Utils/Files.h>
#include <eacp/Core/Utils/TemporaryFile.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>

using namespace nano;
using namespace MissingFigure;

namespace DeskSceneChecks
{
constexpr auto bookWay = std::string_view {"book-landing"};
constexpr auto onwardSpeed = 1.3f;

// To the left of the court's door and onward from it, from the court to the landing.
const Vector<Vec2>& passageStops()
{
    static const auto stops = Vector<Vec2> {{0.f, -1.2f},
                                            {0.f, 0.4f},
                                            {0.f, 2.4f},
                                            {4.2f, 2.4f},
                                            {4.2f, 4.4f},
                                            {4.2f, 6.f}};
    return stops;
}

// Down the stair, over the page, off it and along the desk.
Vector<RouteStop> walkAbout()
{
    constexpr auto farEnough = 3;

    auto result = Vector<RouteStop> {};
    auto onDesk = 0;

    for (const auto& stop: deskSite().walkOut)
    {
        result.add(stop);

        if (stop.patch == "desk" && ++onDesk == farEnough)
            break;
    }

    return result;
}

template <typename Item>
Vector<Item> reversed(const Vector<Item>& items)
{
    auto result = Vector<Item> {};

    for (auto index = items.size() - 1; index >= 0; --index)
        result.add(items[index]);

    return result;
}

struct Folder
{
    Folder() { eacp::Files::createDirectories(folder.path()); }

    GameOptions options() const { return {.save = folder.path() / "desk.json"}; }

    eacp::TemporaryFile folder;
};

// Everything in the crossing's own frame, which has the same numbers in both places.
struct Moment
{
    Vec3 feet;
    Vec3 eye;
    Vec3 looking;

    // Of what is drawn: which mesh, the mean of its points, the middle of the box round
    // them, which is the same for any mesh, and its reach below and above the feet.
    int mesh = -1;
    Vec3 body;
    Vec3 box;
    float low = 0.f;
    float high = 0.f;
    bool isDrawn = false;

    Vec3 forefoot;
    float form = 0.f;
};

Moment momentOf(GameSession& game)
{
    game.bendMeshes(1.f);

    const auto& player = game.player();
    auto feet = player.walker().frame();
    auto camera = player.cameraView(1.f).frame;
    auto toPassage = game.scene().vestibule(bookWay).inverse();

    auto result = Moment {};
    result.feet = toPassage.pointToWorld(feet.position);
    result.eye = toPassage.pointToWorld(camera.position);
    result.looking = toPassage.directionToWorld(camera.forward);
    result.form = player.playerForm();
    result.forefoot =
        toPassage.pointToWorld(player.changingBody()->leftForefoot().position);

    for (const auto& each: player.instances(1.f))
    {
        const auto& vertices = player.meshes().dynamicMeshes[each.meshIndex].vertices;
        auto low = Vec3 {1.e6f, 1.e6f, 1.e6f};
        auto high = low * -1.f;
        result.low = 1.e6f;
        result.high = -1.e6f;
        result.isDrawn = true;

        for (const auto& vertex: vertices)
        {
            auto world = each.transform.pointToWorld(vertex.position);
            auto height = dot(world - feet.position, feet.up);
            result.low = std::min(result.low, height);
            result.high = std::max(result.high, height);

            auto place = toPassage.pointToWorld(world);
            result.body += place;
            low = {std::min(low.x, place.x),
                   std::min(low.y, place.y),
                   std::min(low.z, place.z)};
            high = {std::max(high.x, place.x),
                    std::max(high.y, place.y),
                    std::max(high.z, place.z)};
        }

        result.mesh = each.meshIndex;
        result.box = (low + high) * 0.5f;
        result.body = result.body / (float) vertices.size();
    }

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
    Watch(GameSession& gameToWatch, float rate)
        : game(gameToWatch)
        , seconds(1.f / rate)
        , last(momentOf(game))
        , shown(game.shownScene())
    {
    }

    bool isInPassage() const
    {
        return Vestibule::isInside(game.player().walker().patchId());
    }

    void step(const Vec2& move)
    {
        auto wasInside = isInPassage();
        game.step({.move = move}, seconds);
        time += seconds;

        auto now = momentOf(game);
        feet.keep(distance(last.feet, now.feet) / seconds, time);
        eye.keep(distance(last.eye, now.eye) / seconds, time);
        turn.keep(std::acos(std::clamp(dot(last.looking, now.looking), -1.f, 1.f))
                      / seconds,
                  time);
        change.keep(std::abs(now.form - last.form) / seconds, time);

        if (last.isDrawn && now.isDrawn)
        {
            // What jumps takes both along; a reaching limb or a fold only one.
            auto byBox = distance(last.box, now.box) / seconds;
            auto byMean = last.mesh == now.mesh
                              ? distance(last.body, now.body) / seconds
                              : byBox;
            auto& most = game.scene().name() == "court" ? bodyInCourt : body;
            most.keep(std::min(byBox, byMean), time);
        }

        if (wasInside && isInPassage())
        {
            changedInside =
                std::max(changedInside, std::abs(now.form - last.form));
            fastestInside = std::max(fastestInside,
                                     distance(last.feet, now.feet) / seconds);
        }

        if (now.isDrawn && isInPassage())
        {
            lowest = std::min(lowest, now.low);
            highest = std::max(highest, now.high);
        }

        // A forefoot is down for most of a stride.
        if (now.form == 1.f && distance(last.feet, now.feet) > 0.5f * seconds)
        {
            ++crawled;
            planted += distance(last.forefoot, now.forefoot) < 0.05f * seconds;
        }

        if (game.shownScene() != shown)
            ++swaps;

        shown = game.shownScene();
        last = now;
    }

    // Round the corners of the passage, looking where they go.
    void through(const Vector<Vec2>& stops)
    {
        for (const auto& stop: stops)
        {
            auto left = [&] { return stop - Vec2 {-last.feet.x, -last.feet.z}; };

            while (length(left()) > 0.2f && time < longest)
            {
                auto way = left();
                const auto& at = game.scene().vestibule(bookWay);
                auto wanted = normalize(at.right() * -way.x + at.forward * way.y);
                const auto& heading = game.player().heading();
                auto toLeft = std::atan2(-dot(wanted, heading.right()),
                                         dot(wanted, heading.forward));
                auto most = 2.4f * seconds;
                game.look({std::clamp(toLeft, -most, most), 0.f});
                step({0.f, 1.f});
            }
        }
    }

    void along(const Vector<RouteStop>& stops)
    {
        auto walk = GuidedWalk {stops};
        auto until = std::min(longest, time + 200.f);

        while (time < until)
        {
            auto move = walk.move(game.player());

            if (walk.isDone())
                return;

            step(move);
        }

        isStuck = true;
    }

    void print(const char* name) const
    {
        std::printf("  %s, %.0f s: feet %.2f m/s at %.1f, body %.2f at %.1f, "
                    "camera %.2f at %.1f, turns %.2f rad/s at %.1f\n",
                    name,
                    time,
                    feet.value,
                    feet.at,
                    body.value,
                    body.at,
                    eye.value,
                    eye.at,
                    turn.value,
                    turn.at);
        std::printf("  body in the court %.2f m/s at %.1f; in the passage: "
                    "%.2f to %.2f m, %.2f m/s; planted %.2f\n",
                    bodyInCourt.value,
                    bodyInCourt.at,
                    lowest,
                    highest,
                    fastestInside,
                    (float) planted / (float) std::max(crawled, 1));
    }

    static constexpr auto longest = 500.f;

    GameSession& game;
    float seconds;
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
    int crawled = 0;
    int planted = 0;
};

bool isDiscovered(const Journey& journey, const std::string& place)
{
    return journey.record().places.contains(place);
}

bool isWalked(const Journey& journey, const std::string& path)
{
    return journey.isWalked(*journey.graph().findPath(path));
}

void checkResumed(const GameSession& game, const GameOptions& options)
{
    auto resumed = GameSession {options};
    auto was = game.player().walker().frame();
    auto is = resumed.player().walker().frame();

    check(resumed.scene().name() == "desk");
    check(distance(was.position, is.position) < 0.01f);
    check(dot(was.forward, is.forward) > 0.999f);
    check(resumed.player().playerForm() == 1.f);
    check(resumed.journey().place().id == "desk.page");
}

void checkThereAndBack(float rate)
{
    auto folder = Folder {};
    auto game = GameSession {folder.options()};
    auto watch = Watch {game, rate};
    auto toDoor = walkTo("exit.book.door");
    auto about = walkAbout();

    check(game.scene().name() == "court");
    check(!isDiscovered(game.journey(), "desk.page"));

    watch.along(toDoor);
    check(watch.last.form == 0.f);
    watch.through(passageStops());
    check(game.scene().name() == "desk");
    check(watch.last.form == 0.f);
    check(watch.swaps == 1);
    check(isDiscovered(game.journey(), "desk.page"));
    check(isWalked(game.journey(), "book-landing"));

    watch.along(about);
    check(game.player().walker().patchId() == "desk");
    check(watch.last.form == 1.f);
    check(game.journey().record().stand.form == PlayerForm::Lizard);
    check(game.save());
    checkResumed(game, folder.options());

    watch.along(reversed(about));
    check(watch.last.form == 0.f);
    watch.through(reversed(passageStops()));
    check(game.scene().name() == "court");
    check(game.journey().place().id == "court.book-landing");
    check(game.journey().record().stand.form == PlayerForm::Person);
    check(watch.swaps == 2);

    watch.print(rate < 100.f ? "at 30 Hz" : "at 144 Hz");
    check(!watch.isStuck);
    check(watch.time < Watch::longest);
    check(watch.changedInside == 0.f);
    check(watch.fastestInside < onwardSpeed * 1.05f);
    check(watch.feet.value < 2.2f);
    check(watch.body.value < 3.5f);
    check(watch.bodyInCourt.value < 7.f);
    check(watch.eye.value < 11.f);
    check(watch.lowest > -0.1f);
    check(watch.highest < 2.f);

    // Down for 0.62 of each stride, less the steps in which it lands or leaves.
    constexpr auto strideMetres = 0.96f * 0.32f;
    auto stridePerStep = 1.68f / rate / strideMetres;
    check((float) watch.planted > (0.55f - stridePerStep) * (float) watch.crawled);
}

struct Bounds
{
    bool overlaps(const Bounds& other) const
    {
        return low.x < other.high.x && other.low.x < high.x && low.y < other.high.y
               && other.low.y < high.y && low.z < other.high.z
               && other.low.z < high.z;
    }

    Vec3 low {1.e6f, 1.e6f, 1.e6f};
    Vec3 high {-1.e6f, -1.e6f, -1.e6f};
};

Bounds boundsOf(const PlaceCrossing& crossing, const GameScene& scene)
{
    auto result = Bounds {};
    const auto& at = scene.vestibule(crossing.path);

    for (const auto& vertex: crossing.vestibule.mesh().vertices)
    {
        auto place = at.pointToWorld(vertex.position);
        result.low = {std::min(result.low.x, place.x),
                      std::min(result.low.y, place.y),
                      std::min(result.low.z, place.z)};
        result.high = {std::max(result.high.x, place.x),
                       std::max(result.high.y, place.y),
                       std::max(result.high.z, place.z)};
    }

    return result;
}
} // namespace DeskSceneChecks

using namespace DeskSceneChecks;

auto deskThere30 =
    test("Game/courtToTheDeskAndBackAt30") = [] { checkThereAndBack(30.f); };

auto deskThere144 =
    test("Game/courtToTheDeskAndBackAt144") = [] { checkThereAndBack(144.f); };

auto deskApart = test("Game/bookPassageIsNotInTheSamePlaceTwice") = []
{
    const auto& crossing = placeCrossing(bookWay);
    auto world = bookWorld();
    auto court = world.openScene("court", Journey {});
    auto desk = world.openScene("desk", Journey {});
    check(!boundsOf(crossing, *court).overlaps(boundsOf(crossing, *desk)));
};

auto deskPaceAtDoors = test("Game/deskIsWalkedAtTheUsualPaceAtItsDoors") = []
{
    const auto& site = deskSite();
    check(DeskPace::at(site.courtDoor.frame) == 1.f);
    check(DeskPace::at(site.marginDoor.frame) == 1.f);

    auto fastest = 1.f;

    for (const auto& stop: site.walkOut)
    {
        auto patch = site.network.find(stop.patch);
        auto place = site.network.axesAt({patch, stop.position});
        fastest = std::max(fastest, DeskPace::at(place));
    }

    check(fastest > 2.f);
};

auto deskIdle = test("Game/onlyReachablePlacesTakeTime") = []
{
    using Clock = std::chrono::steady_clock;
    constexpr auto steps = 1200;

    auto measure = [&](GameSession& game)
    {
        auto begun = Clock::now();

        for (auto step = 0; step < steps; ++step)
        {
            game.step({.move = {0.f, step % 240 < 120 ? 1.f : -1.f}}, 1.f / 120.f);
            game.bendMeshes(1.f);
        }

        return std::chrono::duration<double, std::milli>(Clock::now() - begun).count()
               / steps;
    };

    auto without = bookWorld();

    for (auto& crossing: without.crossings)
        crossing.isActive = crossing.path == "low-door";

    auto begun = Clock::now();
    auto small = GameSession {{}, without};
    auto between = Clock::now();
    auto whole = GameSession {};
    auto done = Clock::now();
    auto milliseconds = [](Clock::duration time)
    { return std::chrono::duration<double, std::milli>(time).count(); };

    check(small.sceneCount() == 2);
    check(whole.sceneCount() == 4);
    std::printf("  opening: %.0f ms with two places, %.0f ms with all\n",
                milliseconds(between - begun),
                milliseconds(done - between));

    auto alone = measure(small);
    auto together = measure(whole);
    std::printf("  a step in the court: %.3f ms without, %.3f ms with\n",
                alone,
                together);

    // Generous, for a busy machine.
    check(together < alone * 2.0 + 1.0);
};
