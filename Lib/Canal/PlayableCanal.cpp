#include "PlayableCanal.h"

#include "CanalParts.h"

#include <Figures/Curves.h>

#include <utility>

namespace MissingFigure
{
using namespace CanalPlan;

namespace
{
constexpr auto wheelSpeed = 0.42f;

// What the wheel is heard over, and how near it is all there is to hear.
constexpr auto quietWater = 0.28f;
constexpr auto loudWithin = 4.f;
constexpr auto quietBeyond = 20.f;

// The middles of the walks on the long way.
constexpr auto bridgeMiddle = bridge.middle();
constexpr auto laneMiddle = lane.middle();

Vector<RouteStop> overTheBridge(float aside)
{
    return {canalStop("towpath.east", at(2.f, quay, -9.f)),
            canalStop("towpath.east", at(1.7f, quay, -14.8f)),
            canalStop("towpath.turn", at(1.6f, quay, -15.5f)),
            canalStop("bridge.foot", at(1.8f, quay, bridgeMiddle + aside)),
            canalStop("bridge.stair", at(3.f, quay, bridgeMiddle + aside)),
            canalStop("bridge.deck", at(6.3f, yard, bridgeMiddle + aside)),
            canalStop("mill.yard", at(laneMiddle - aside, yard, bridgeMiddle)),
            canalStop("mill.lane", at(laneMiddle - aside, yard, -13.f)),
            canalStop("mill.stair.lower", at(laneMiddle - aside, yard, -10.f)),
            canalStop("mill.landing", at(laneMiddle - aside, yard, -8.f)),
            canalStop("mill.stair.upper", at(laneMiddle - aside, terrace, -6.f)),
            canalStop("terrace.east", at(laneMiddle - aside, terrace, -3.5f))};
}

Vector<RouteStop> joined(Vector<RouteStop> first, const Vector<RouteStop>& second)
{
    for (const auto& stop: second)
        first.add(stop);

    return first;
}

// Against the last house, facing the water.
constexpr auto benchMiddle = -3.3f;
constexpr auto benchHeight = 0.45f;

void addBench(MeshData& mesh)
{
    auto wood = SurfaceStyle {.tone = 0.62f, .medium = Medium::Wood, .objectId = 71};
    auto depth = Range {houseFront + 0.08f, houseFront + 0.45f};

    addBox(mesh,
           Frame::at(at(benchMiddle, benchHeight - 0.03f, depth.middle())),
           {1.5f, 0.06f, depth.length()},
           wood);

    for (auto x: {-0.6f, 0.6f})
        addBox(mesh,
               Frame::at(at(benchMiddle + x, 0.195f, depth.middle())),
               {0.07f, 0.39f, 0.3f},
               wood);
}

Vector<Inhabitant> canalPeople(bool spanBuilt)
{
    auto acrossWater = Vec3 {0.f, 0.f, -1.f};
    auto people = Vector<Inhabitant> {};

    auto& carrier = people.create();
    carrier.look = FigureLook::varied(5, 911);
    carrier.activity = Activity::CarrySack;
    carrier.route = overTheBridge(-0.45f);
    carrier.startMetres = 9.f;
    carrier.speed = 0.85f;

    auto& leaner = people.create();
    leaner.look = FigureLook::varied(8, 912);
    leaner.activity = Activity::LeanOnRail;
    leaner.spot = {at(2.45f, quay, -0.74f), {0.f, 1.f, 0.f}, acrossWater};
    leaner.furniture.railHeight = 0.85f;
    leaner.startSeconds = 2.f;

    auto& reader = people.create();
    reader.look = FigureLook::varied(12, 913);
    reader.activity = Activity::SitReading;
    reader.spot = {at(benchMiddle + 0.1f, quay, houseFront + 0.3f),
                   {0.f, 1.f, 0.f},
                   acrossWater};
    reader.furniture.chairHeight = benchHeight;
    reader.startSeconds = 1.f;

    auto& attendant = people.create();
    attendant.look = FigureLook::varied(3, 914);
    attendant.activity = Activity::CarryTray;
    attendant.route = canalTrayRoute(spanBuilt);
    attendant.startMetres = 2.f;
    attendant.speed = 0.95f;

    return people;
}

CameraView towpathView()
{
    auto eye = at(-12.4f, 2.7f, -5.5f);
    auto way = at(-1.3f, 0.6f, 1.2f) - eye;
    auto view = CameraView {};
    auto up = Vec3 {0.f, 1.f, 0.f};
    view.frame = Frame::fromUpAndForward(
        eye, normalize(cross(normalize(cross(way, up)), way)), way);
    return view;
}
} // namespace

RouteStop canalStop(const std::string& patch, const Vec3& place)
{
    static const auto network = canalNetwork(true);
    return {patch, network.patch(network.find(patch)).closestTo(place)};
}

Vector<RouteStop> canalTrayRoute(bool spanBuilt)
{
    // Both begin at the low door, and end on the terrace above the far stair.
    auto route = Vector<RouteStop> {
        canalStop("towpath.west", at(lowDoor + 0.3f, quay, -8.8f)),
        canalStop("towpath.west", at(-0.6f, quay, -6.6f))};
    auto stairhead = canalStop("terrace.walk", at(-0.4f, terrace, 7.8f));
    auto end = canalStop("terrace.walk", at(-6.f, terrace, 8.4f));

    if (!spanBuilt)
    {
        route = joined(route, overTheBridge(0.35f));
        route.add(canalStop("terrace.walk", at(15.8f, terrace, 7.8f)));
        route.add(stairhead);
        route.add(end);
        return route;
    }

    route.add(canalStop("service.ledge", at(-0.4f, quay, -2.5f)));
    route.add(canalStop("span.threshold", at(-0.4f, quay, -0.3f)));
    route.add(canalStop("span.foot", at(-0.4f, quay, 0.1f)));
    route.add(canalStop("span.stair", at(-0.4f, quay, 1.5f)));
    route.add(canalStop("span.head", at(-0.4f, farTread, spanReach - 0.05f)));
    route.add(canalStop("far.tread", at(-0.4f, farTread, farTreadDepth.middle())));
    route.add(canalStop("far.stair", at(-0.4f, terrace, 5.f)));
    route.add(stairhead);
    route.add(end);
    return route;
}

Vector<RouteStop> canalTour(bool spanBuilt)
{
    auto tour = joined({canalStop("towpath.west", at(-3.2f, quay, -5.6f)),
                        canalStop("towpath.west", at(0.4f, quay, -7.4f))},
                       overTheBridge(0.f));
    tour.add(canalStop("terrace.walk", at(15.4f, terrace, 8.2f)));
    tour.add(canalStop("terrace.walk", at(0.2f, terrace, 8.f)));
    tour.add(canalStop("far.stair", at(0.2f, terrace, 5.f)));
    tour.add(canalStop("far.tread", at(0.2f, farTread, farTreadDepth.middle())));

    if (!spanBuilt)
        return tour;

    tour.add(canalStop("span.head", at(0.2f, farTread, spanReach - 0.05f)));
    tour.add(canalStop("span.stair", at(0.2f, quay, 1.5f)));
    tour.add(canalStop("span.foot", at(0.2f, quay, 0.1f)));
    tour.add(canalStop("span.threshold", at(0.2f, quay, -0.3f)));
    tour.add(canalStop("service.ledge", at(0.f, quay, -2.6f)));
    tour.add(canalStop("towpath.west", at(-1.f, quay, -5.4f)));
    tour.add(canalStop("towpath.west", at(-6.2f, quay, -5.2f)));
    return tour;
}

Vector<RouteStop> canalGardenTour()
{
    return {canalStop("towpath.west", at(-1.f, quay, -5.4f)),
            canalStop("service.ledge", at(0.3f, quay, -2.6f)),
            canalStop("span.threshold", at(0.6f, quay, -0.3f)),
            canalStop("span.foot", at(0.7f, quay, 0.1f)),
            canalStop("span.stair", at(0.9f, quay, 1.65f)),
            canalStop("under.branch", at(1.5f, quay, 1.95f)),
            canalStop("under.landing", at(1.6f, branchLevel, 2.8f)),
            canalStop("under.stair", at(3.5f, quay, 2.8f)),
            canalStop("under.foot", at(5.4f, underside, 2.8f)),
            canalStop("under.ledge", at(5.f, underside, 4.f)),
            canalStop("under.arch.2", at(4.9f, underside, 4.85f)),
            canalStop("under.garden", at(4.6f, underside, 6.4f)),
            canalStop("under.garden", at(3.5f, underside, 7.4f))};
}

Vector<RouteStop> canalShedTour()
{
    return {
        canalStop("towpath.west", at(0.4f, quay, -7.4f)),
        canalStop("towpath.east", at(1.7f, quay, -14.8f)),
        canalStop("towpath.turn", at(1.6f, quay, -15.5f)),
        canalStop("bridge.foot", at(1.8f, quay, bridgeMiddle)),
        canalStop("bridge.stair", at(3.f, quay, bridgeMiddle)),
        canalStop("bridge.deck", at(6.3f, yard, bridgeMiddle)),
        canalStop("mill.yard", at(shedEntrance, yard, bridgeMiddle)),
        canalStop("mill.shed.door", at(shedEntrance, yard, shedDepth.to)),
        canalStop("mill.shed", at(shedEntrance, yard, shedRoomDepth.from + 0.3f)),
        canalStop("mill.shed", at(shedRoom.to - 0.4f, yard, shedRoomDepth.middle())),
        canalStop("mill.shed", at(shedEntrance, yard, shedRoomDepth.to - 0.4f)),
        canalStop("mill.shed.door", at(shedEntrance, yard, shedDepth.to)),
        canalStop("mill.yard", at(shedEntrance + 1.5f, yard, bridgeMiddle))};
}

PlayableSetup canalPlayableSetup(bool spanBuilt)
{
    const auto& layout = canalLayout();
    const auto& panel = canalSpanPanel();
    auto fold = spanBuilt ? 1.f : 0.f;

    auto setup = PlayableSetup {};
    setup.staticMesh = layout.stone;
    setup.staticMesh.append(layout.water);
    addBench(setup.staticMesh);

    setup.movingParts.add({panel.sheetMesh(fold, spanBuilt), panel.frame()});
    setup.movingParts.add({panel.detailMesh(fold, spanBuilt), panel.frame()});

    // The current under it runs toward +z and takes its paddles along.
    setup.movingParts.add({layout.wheel, layout.wheelFrame, -wheelSpeed});
    setup.movingParts.add({layout.bird, layout.birdFrame});

    setup.network = canalNetwork(spanBuilt);
    setup.cameraObstacles = canalObstacles(spanBuilt);

    auto start = canalStop("towpath.west", at(-6.5f, quay, -5.f));
    setup.start = {start.patch, start.position, {0.96f, 0.28f}};
    setup.openingCamera = orbitFrom(towpathView(), {0.f, 1.f, 0.f}, 13.f);

    setup.inhabitants = canalPeople(spanBuilt);
    setup.ambience = {quietWater, 0.f};
    return setup;
}

namespace
{
PlayableSetup setupFor(const CanalPuzzle* puzzle)
{
    auto setup = canalPlayableSetup(puzzle == nullptr);

    if (puzzle)
        puzzle->prepare(setup);

    return setup;
}

OwningPointer<CanalPuzzle> puzzleFor(bool startsBuilt)
{
    if (startsBuilt)
        return {};

    return OwningPointer<CanalPuzzle> {new CanalPuzzle};
}
} // namespace

PlayableCanal::PlayableCanal(bool startsBuilt, const Vector<RouteStop>& tour)
    : PlayableCanal(puzzleFor(startsBuilt), tour)
{
}

PlayableCanal::PlayableCanal(OwningPointer<CanalPuzzle> puzzleToPlay,
                             const Vector<RouteStop>& tour)
    : PlayablePlace(setupFor(puzzleToPlay.get()))
    , puzzle(std::move(puzzleToPlay))
    , walk(tour)
    , shownFold(puzzle ? 0.f : 1.f)
    , isShownImpressed(!puzzle)
{
}

void PlayableCanal::solveByItself()
{
    if (puzzle)
        solving.emplace();
}

void PlayableCanal::step(const PlayerInput& input, float seconds)
{
    auto guided = input;

    if (input.move == Vec2 {} && !walk.isDone())
    {
        guided.move = walk.move(*this);

        // Round every corner the view comes after, as a player would bring it.
        auto facing = dot(walker().frame().forward, heading().forward);
        guided.shouldRecentre = input.shouldRecentre || facing < 0.8f;
    }

    if (input.move == Vec2 {} && isSolving())
        guided = solving->next(*this, *puzzle, seconds);

    if (puzzle)
        puzzle->step(*this, guided, seconds);

    bird.step(walker().frame().position, seconds);
    bird.addSounds(birdSounds);

    if (bird.isMoving())
        movePart(CanalPart::bird, bird.frame());

    PlayablePlace::step(guided, seconds);
}

Vector<int> PlayableCanal::bendMeshes(float blend)
{
    if (puzzle)
    {
        auto fold = puzzle->fold(blend);

        if (fold != shownFold || puzzle->isImpressed() != isShownImpressed)
            showFold(fold, puzzle->isImpressed());
    }

    if (bird.isAway() && !isBirdShownGone)
    {
        reshapePart(CanalPart::bird, bird.mesh(blend));
        isBirdShownGone = bird.isGone() && !bird.isMoving();
    }

    return PlayablePlace::bendMeshes(blend);
}

void PlayableCanal::setReducedRoll(bool isReduced)
{
    PlayablePlace::setReducedRoll(isReduced);

    if (puzzle)
        puzzle->setReducedMotion(isReduced);
}

Vector<WorldSound> PlayableCanal::takeSounds()
{
    auto result = PlayablePlace::takeSounds();

    if (puzzle)
        for (const auto& sound: puzzle->takeSounds())
            result.add(sound);

    for (const auto& sound: std::exchange(birdSounds, {}))
        result.add(sound);

    return result;
}

CameraView PlayableCanal::cameraView(float blend) const
{
    // Past the end of the fields.
    auto view = PlayablePlace::cameraView(blend);
    view.farPlane = 260.f;
    return view;
}

Ambience PlayableCanal::ambience() const
{
    auto away =
        distance(walker().frame().position, canalLayout().wheelFrame.position);
    auto near = 1.f - easeBetween(loudWithin, quietBeyond, away);
    return {mix(quietWater, 1.f, near), 0.f};
}

void PlayableCanal::showFold(float fold, bool isImpressed)
{
    const auto& panel = canalSpanPanel();
    shownFold = fold;
    isShownImpressed = isImpressed;
    reshapePart(CanalPart::panelSheet, panel.sheetMesh(fold, isImpressed));
    reshapePart(CanalPart::panelDetail, panel.detailMesh(fold, isImpressed));
}

bool PlayableCanal::finishSpan()
{
    if (isSpanBuilt())
        return true;

    if (puzzle->isCarrying() || !changeGround(canalGround(CanalSpan::Built)))
        return false;

    puzzle->finish(*this);
    showFold(1.f, true);
    return true;
}

OwningPointer<PlayableCanal> makePlayableCanal(bool spanBuilt)
{
    return OwningPointer<PlayableCanal> {new PlayableCanal(spanBuilt)};
}
} // namespace MissingFigure
