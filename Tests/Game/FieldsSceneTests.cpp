#include <Canal/PlayableCanal.h>
#include <Fields/FieldsArrival.h>
#include <Game/GameSession.h>
#include <Play/GuidedWalk.h>

#include <NanoTest/NanoTest.h>
#include <eacp/Core/Utils/Files.h>
#include <eacp/Core/Utils/TemporaryFile.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>

using namespace nano;
using namespace MissingFigure;

namespace FieldsSceneChecks
{
constexpr auto way = "field-shed";

template <typename Item>
Vector<Item> reversed(const Vector<Item>& items)
{
    auto result = Vector<Item> {};

    for (auto index = items.size() - 1; index >= 0; --index)
        result.add(items[index]);

    return result;
}

Vector<RouteStop> intoTheShed()
{
    const auto tour = canalShedTour();
    return {tour[12], tour[6], tour[7], tour[8]};
}

// From the gate to a little way along the day dike.
Vector<RouteStop> upTheDike()
{
    auto result = Vector<RouteStop> {};
    auto onDike = 0;

    for (const auto& stop: fieldsTour())
    {
        result.add(stop);

        if (stop.patch.starts_with("fields.dike.") && ++onDike == 6)
            break;
    }

    return result;
}

// Over the same places, with stops of its own.
Vector<RouteStop> downFromTheDike()
{
    const auto& network = fieldsNetwork();
    auto points = Vector<Vec3> {};

    for (const auto& stop: reversed(upTheDike()))
        points.add(
            network.axesAt({network.find(stop.patch), stop.position}).position);

    return fieldsRoute(points);
}

struct Folder
{
    Folder() { eacp::Files::createDirectories(folder.path()); }

    GameOptions options() const { return {.save = folder.path() / "fields.json"}; }

    // As a game was left before there were any fields.
    void standInTheYard(bool isSpanBuilt) const
    {
        auto route = intoTheShed();
        auto facing = normalize(route[1].position - route[0].position);

        auto record = JourneyRecord {};
        record.stand = {"canal.mill", {route[0].patch, route[0].position, facing}};
        record.safeStand = record.stand;

        auto journey = Journey {worldGraph(), record};

        if (isSpanBuilt)
            journey.recordSpan({SpanState::Built, 1.f});

        check(saveJourney(journey, *options().save));
    }

    eacp::TemporaryFile folder;
};

// In the passage's frame, which has the same numbers in both places.
struct Moment
{
    explicit Moment(GameSession& game)
    {
        game.bendMeshes(1.f);
        auto toPassage = game.scene().vestibule(way).inverse();
        const auto& player = game.player();
        feet = toPassage * player.walker().frame();
        camera = toPassage * player.cameraView(1.f).frame;

        // As it is drawn, through whichever place is shown.
        auto view = game.cameraView(1.f);
        auto shown = game.meshes().dynamicMeshes.size();
        auto toShownPassage = shownPassage(game).inverse();
        picture = toShownPassage * view.frame;
        light = toShownPassage.directionToWorld(game.light().towardLight);
        nearPlane = view.nearPlane;

        for (const auto& each: game.instances(1.f))
            check(each.meshIndex < shown);
    }

    static const Frame& shownPassage(const GameSession& game)
    {
        auto index = game.shownScene();
        auto isStoodIn = &game.meshes(index) == &game.scene().meshes();

        if (isStoodIn)
            return game.scene().vestibule(way);

        // The other one's, which only this test asks for.
        static const auto canal = canalLayout().fieldsDoor;
        static const auto fields = Vestibule::fromFarDoor(fieldsBarnDoor(), 0.f);
        return game.scene().name() == "canal" ? fields : canal;
    }

    Frame feet;
    Frame camera;
    Frame picture;
    Vec3 light;
    float nearPlane = 0.f;
};

struct Watch
{
    Watch(GameSession& gameToWatch, int rate)
        : game(gameToWatch)
        , seconds(1.f / (float) rate)
        , last(game)
        , shown(game.shownScene())
    {
    }

    bool isInPassage() const
    {
        return Vestibule::isInside(game.player().walker().patchId());
    }

    void step(const Vec2& move)
    {
        game.step({.move = move}, seconds);
        time += seconds;

        for (const auto& sound: game.takeSounds())
        {
            paperSteps += sound.kind == Audio::SoundKind::FootstepPaper;
            stoneSteps += sound.kind == Audio::SoundKind::FootstepStone;
        }

        auto now = Moment {game};
        auto speed = [&](const Frame& before, const Frame& after)
        { return distance(before.position, after.position) / seconds; };

        feet = std::max(feet, speed(last.feet, now.feet));

        if (auto moved = speed(last.camera, now.camera); moved > camera)
        {
            camera = moved;
            fastestAt = time;
            fastestOn = game.player().walker().patchId();
        }

        turn = std::max(turn,
                        std::acos(std::clamp(dot(last.picture.forward,
                                                 now.picture.forward),
                                             -1.f,
                                             1.f))
                            / seconds);

        // What is drawn is what is played, whichever place is shown round it.
        check(distance(now.picture.position, now.camera.position) < 0.002f);
        check(dot(now.picture.forward, now.camera.forward) > 0.99999f);

        if (game.shownScene() != shown)
        {
            ++swaps;
            check(distance(last.light, now.light) < 0.01f);
            checkHidden();
        }

        checkNearPlane(now);
        shown = game.shownScene();
        last = now;
    }

    // Neither door is seen from where the places are exchanged.
    void checkHidden() const
    {
        auto obstacles = Vector<CameraObstacle> {};
        placeCrossing(way).vestibule.addObstacles(obstacles, {});

        for (auto blend: {0.f, 1.f})
        {
            auto eye = game.scene().vestibule(way).pointToLocal(
                game.player().cameraView(blend).frame.position);
            check(std::abs(-eye.x - Vestibule::middle) < 0.4f);

            for (auto across: {-0.5f, 0.f, 0.5f})
            {
                for (auto up: {0.3f, 1.f, 1.8f})
                {
                    for (const auto& end:
                         {Vec3 {across, up, 0.1f},
                          Vec3 {across - Vestibule::turnLength,
                                up,
                                -Vestibule::onwardLength - 0.1f}})
                    {
                        auto away = distance(end, eye);
                        check(clearDistance(
                                  obstacles, eye, (end - eye) / away, away, 0.f)
                              < away - 0.05f);
                    }
                }
            }
        }
    }

    // It never cuts into the walls of the passage.
    void checkNearPlane(const Moment& now)
    {
        static const auto walls = []
        {
            auto result = Vector<CameraObstacle> {};
            placeCrossing(way).vestibule.addObstacles(result, {});
            return result;
        }();

        // From the axis to a corner of a wide picture.
        constexpr auto corner = 1.32f;
        auto clear = 1.e6f;

        for (const auto& wall: walls)
            clear = std::min(clear, wall.distanceTo(now.camera.position));

        spare = std::min(spare, clear - now.nearPlane * corner);
    }

    void through(const Vector<Vec2>& stops)
    {
        for (const auto& stop: stops)
        {
            auto left = [&]
            {
                return stop
                       - Vec2 {-last.feet.position.x, -last.feet.position.z};
            };
            auto until = time + longest;

            while (length(left()) > 0.2f && time < until)
            {
                auto onward = left();
                const auto& at = game.scene().vestibule(way);
                auto wanted =
                    normalize(at.right() * -onward.x + at.forward * onward.y);
                const auto& heading = game.player().heading();
                auto toLeft = std::atan2(-dot(wanted, heading.right()),
                                         dot(wanted, heading.forward));
                auto most = 2.4f * seconds;
                game.look({std::clamp(toLeft, -most, most), 0.f});
                step({0.f, 1.f});
            }

            check(time < until);
        }
    }

    void along(const Vector<RouteStop>& stops)
    {
        auto walk = GuidedWalk {stops};
        auto until = time + 3.f * longest;

        while (time < until)
        {
            auto move = walk.move(game.player());

            if (walk.isDone())
                return;

            step(move);
        }

        std::printf("  stuck on %s\n",
                    std::string {game.player().walker().patchId()}.c_str());
        check(false, "never arrives");
    }

    static constexpr auto longest = 40.f;

    GameSession& game;
    float seconds;
    Moment last;
    int shown;
    int swaps = 0;
    int paperSteps = 0;
    int stoneSteps = 0;
    float time = 0.f;
    float feet = 0.f;
    float camera = 0.f;
    float fastestAt = 0.f;
    std::string fastestOn;
    float turn = 0.f;
    float spare = 1.f;
};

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
    check(resumed.journey().place().id == game.journey().place().id);
}

// Yard, shed, passage, gate and dike, and all the way back.
void checkThereAndBack(int rate, bool isSpanBuilt)
{
    auto folder = Folder {};
    folder.standInTheYard(isSpanBuilt);
    auto game = GameSession {folder.options()};
    check(game.scene().name() == "canal");
    check(game.player().walker().patchId() == "mill.yard");
    check((game.scene().ground().find("span.stair") >= 0) == isSpanBuilt);
    check(!game.journey().record().places.contains(std::string {"fields.land"}));

    auto watch = Watch {game, rate};
    watch.along(intoTheShed());
    check(game.scene().name() == "canal");
    check(watch.paperSteps == 0);

    watch.through({{0.f, 0.4f}, {0.f, 2.4f}, {4.2f, 2.4f}});
    check(watch.isInPassage());
    check(game.scene().name() == "fields");
    checkResumed(game, folder);

    watch.through({{4.2f, 4.4f}, {4.2f, 7.6f}});
    check(game.player().walker().patchId() == "fields.front");
    check(game.journey().place().id == "fields.land");
    check(watch.swaps == 1);

    watch.stoneSteps = 0;
    watch.along(upTheDike());
    check(watch.stoneSteps == 0);
    check(watch.paperSteps > 20);
    check(game.player().walker().patchId().starts_with("fields.dike."));
    check(game.cameraView(1.f).farPlane == FieldsLayout::farPlane);
    check(game.cameraView(1.f).nearPlane == FieldsLayout::closestNearPlane);
    check(game.journey().isWalked(*worldGraph().findPath(way)));
    checkResumed(game, folder);

    watch.along(downFromTheDike());
    watch.through({{4.2f, 6.4f},
                   {4.2f, 4.4f},
                   {4.2f, 2.4f},
                   {0.f, 2.4f},
                   {0.f, 0.4f},
                   {0.f, -0.6f}});
    check(game.scene().name() == "canal");
    check(game.player().walker().patchId() == "mill.shed");
    check(watch.swaps == 2);
    check(game.cameraView(1.f).nearPlane == CameraView {}.nearPlane);

    watch.along(reversed(intoTheShed()));
    check(game.journey().place().id == "canal.mill");
    checkResumed(game, folder);

    std::printf("  %d Hz: %.0f s, feet %.2f m/s, camera %.2f m/s at %.1f s on %s, "
                "turns %.2f rad/s, %.3f m to spare before the near plane\n",
                rate,
                watch.time,
                watch.feet,
                watch.camera,
                watch.fastestAt,
                watch.fastestOn.c_str(),
                watch.turn,
                watch.spare);
    check(watch.feet < 2.2f);

    // At its fastest round the corner in the barn, as round those of the court.
    check(watch.camera < 12.5f);
    check(watch.spare > 0.f);
}

// Metres to the first triangle, or far more.
float reachOf(const MeshData& mesh, const Vec3& from, const Vec3& along)
{
    auto nearest = 1.e6f;

    for (auto index = 0; index < mesh.indices.size(); index += 3)
    {
        const auto& a = mesh.vertices[(int) mesh.indices[index]].position;
        auto ab = mesh.vertices[(int) mesh.indices[index + 1]].position - a;
        auto ac = mesh.vertices[(int) mesh.indices[index + 2]].position - a;
        auto over = cross(along, ac);
        auto size = dot(ab, over);

        if (std::abs(size) < 1.e-9f)
            continue;

        auto offset = from - a;
        auto side = cross(offset, ab);
        auto u = dot(offset, over) / size;
        auto v = dot(along, side) / size;
        auto reach = dot(ac, side) / size;

        if (u >= 0.f && v >= 0.f && u + v <= 1.f && reach >= 0.f)
            nearest = std::min(nearest, reach);
    }

    return nearest;
}

void checkBarn()
{
    using Clock = std::chrono::steady_clock;
    auto begun = Clock::now();
    auto scene = bookWorld().openScene("fields", Journey {});
    auto taken = std::chrono::duration<double, std::milli>(Clock::now() - begun);
    const auto& mesh = scene->meshes().staticMesh;
    std::printf("  opening the fields: %.0f ms, %d triangles\n",
                taken.count(),
                mesh.triangleCount());

    // Out of the door, over the yard and through the gate.
    auto door = fieldsBarnDoor();

    for (auto across: {-0.35f, 0.f, 0.35f})
        for (auto up: {0.15f, 0.6f, 1.2f, 1.8f})
            check(reachOf(mesh, door.pointAlong(across, up, -0.3f), door.forward)
                  > 6.f);

    // Nothing of the passage shows outside the barn.
    constexpr auto barnLength = 8.f;
    auto shell = placeCrossing(way).vestibule.mesh();
    const auto& at = scene->vestibule(way);

    for (const auto& vertex: shell.vertices)
    {
        auto place = at.pointToWorld(vertex.position);
        auto local = door.pointToLocal(place);

        if (-local.z > -0.05f || place.y < door.position.y)
            continue;

        for (const auto& out: {door.right(), -door.right(), -door.forward, door.up})
            check(reachOf(mesh, place, out) < barnLength);
    }
}
} // namespace FieldsSceneChecks

auto fieldsBefore30 = test("Game/canalToTheFieldsAndBackAt30") = []
{ FieldsSceneChecks::checkThereAndBack(30, false); };

auto fieldsBefore144 = test("Game/canalToTheFieldsAndBackAt144") = []
{ FieldsSceneChecks::checkThereAndBack(144, false); };

auto fieldsAfter30 = test("Game/builtSpanToTheFieldsAndBackAt30") = []
{ FieldsSceneChecks::checkThereAndBack(30, true); };

auto fieldsAfter144 = test("Game/builtSpanToTheFieldsAndBackAt144") = []
{ FieldsSceneChecks::checkThereAndBack(144, true); };

auto fieldsBarn = test("Game/barnHidesThePassageAndItsDoorIsClear") = []
{ FieldsSceneChecks::checkBarn(); };

auto fieldsUnknownGround =
    test("Game/unknownGroundInTheFieldsIsReplacedByTheGate") = []
{
    auto folder = FieldsSceneChecks::Folder {};
    auto record = JourneyRecord {};
    record.stand = {"fields.land", {"no.such.patch", {}, {0.f, 1.f}}};
    record.safeStand = record.stand;
    check(saveJourney(Journey {worldGraph(), record}, *folder.options().save));

    auto game = GameSession {folder.options()};
    check(game.scene().name() == "fields");
    check(game.player().walker().patchId() == "fields.front");
};
