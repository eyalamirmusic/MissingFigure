#include "PlayPlace.h"

#include "PlayFlightPlace.h"

#include <cmath>

namespace MissingFigure
{
namespace
{
constexpr auto floorSize = 8.f;
constexpr auto slabThickness = 0.2f;
constexpr auto coveRadius = 1.2f;
constexpr auto wallHeight = 4.f;

const auto dinerSpot = Frame {{2.6f, 0.f, 2.2f}, {0.f, 1.f, 0.f}, {-1.f, 0.f, 0.f}};
constexpr auto tableAhead = 0.62f;

FloorPatch
    rectangle(const std::string& id, const Frame& centre, float width, float depth)
{
    auto floor = FloorPatch {};
    floor.id = id;
    floor.frame = centre;
    floor.corners = FloorPatch::rectangle(width, depth);
    return floor;
}

FloorPatch studyFloor()
{
    auto floor = rectangle("floor", {}, floorSize, floorSize);
    floor.blockers.add(Blocker::box({2.2f, -2.2f}, {1.5f, 1.1f}));
    return floor;
}

StairPatch studyStair()
{
    auto stair = StairPatch {};
    stair.id = "stair";
    stair.foot.position = {-1.5f, 0.f, -floorSize * 0.5f};
    stair.stair.width = 1.6f;
    return stair;
}

FloorPatch studyLanding()
{
    auto stair = studyStair();
    auto centre = stair.foot.pointAlong(
        0.f, stair.stair.totalRise(), stair.stair.totalRun() + 1.25f);
    return rectangle("landing", Frame::at(centre), 4.f, 2.5f);
}

CurvedPatch studyCove()
{
    auto cove = CurvedPatch {};
    cove.id = "cove";
    cove.start = {{floorSize * 0.5f, 0.f, 0.f}, {0.f, 1.f, 0.f}, {1.f, 0.f, 0.f}};
    cove.width = floorSize;
    cove.radius = coveRadius;
    return cove;
}

FloorPatch studyWall()
{
    return rectangle(
        "wall",
        {{floorSize * 0.5f + coveRadius, coveRadius + wallHeight * 0.5f, 0.f},
         {-1.f, 0.f, 0.f},
         {0.f, 1.f, 0.f}},
        floorSize,
        wallHeight);
}

void addSlab(MeshData& mesh, const FloorPatch& floor, const SurfaceStyle& style)
{
    auto width = floor.corners[2].x - floor.corners[0].x;
    auto depth = floor.corners[2].y - floor.corners[0].y;
    auto middle = floor.frame.pointAlong(0.f, -slabThickness * 0.5f, 0.f);

    addBox(mesh, floor.frame.movedTo(middle), {width, slabThickness, depth}, style);
}

// The curve itself, a skin over the corner behind it.
void addCove(MeshData& mesh, const CurvedPatch& cove, const SurfaceStyle& style)
{
    constexpr auto segments = 24;

    auto patch = SurfacePatch {cove};
    auto side = cove.width * 0.5f;
    auto length = cove.arcLength();
    auto right = cove.start.right();

    auto top = [&](float along) { return patch.axesAt({0.f, along}); };
    auto below = [&](float along)
    { return top(along).pointAlong(0.f, -slabThickness, 0.f); };

    for (auto segment = 0; segment < segments; ++segment)
    {
        auto from = length * (float) segment / (float) segments;
        auto to = length * (float) (segment + 1) / (float) segments;
        auto a = top(from);
        auto b = top(to);
        auto along = normalize(b.position - a.position);

        auto first = addPolygon(mesh,
                                {a.position - right * side,
                                 a.position + right * side,
                                 b.position + right * side,
                                 b.position - right * side},
                                {a.position, right, along, {0.f, from}},
                                style);

        for (auto corner = 0; corner < 4; ++corner)
            mesh.vertices[first + corner].normal = corner < 2 ? a.up : b.up;

        auto c = below(from);
        auto d = below(to);

        addPolygon(
            mesh,
            {c + right * side, c - right * side, d - right * side, d + right * side},
            {c, -right, normalize(d - c), {}},
            style);

        for (auto end: {-1.f, 1.f})
        {
            auto shift = right * (side * end);
            auto corners = Vector<Vec3> {
                a.position + shift, b.position + shift, d + shift, c + shift};

            if (end > 0.f)
                corners = {
                    c + shift, d + shift, b.position + shift, a.position + shift};

            auto u = cove.start.forward * -end;
            addPolygon(
                mesh, corners, {a.position + shift, u, cove.start.up, {}}, style);
        }
    }
}

void addDinnerTable(MeshData& mesh)
{
    auto wood = SurfaceStyle {.tone = 0.5f, .medium = Medium::Wood, .objectId = 20};
    auto at = [](float right, float up, float ahead)
    { return dinerSpot.movedTo(dinerSpot.pointAlong(right, up, ahead)); };

    addBox(mesh, at(0.f, 0.72f, tableAhead), {0.9f, 0.04f, 0.8f}, wood);

    for (auto right: {-0.38f, 0.38f})
        for (auto ahead: {-0.33f, 0.33f})
            addBox(mesh,
                   at(right, 0.35f, tableAhead + ahead),
                   {0.05f, 0.7f, 0.05f},
                   wood);

    auto plate =
        SurfaceStyle {.tone = 0.95f, .medium = Medium::Skin, .objectId = 21};
    addCylinder(mesh, at(0.02f, 0.74f, 0.36f), 0.11f, 0.02f, 24, plate);

    auto chair =
        SurfaceStyle {.tone = 0.42f, .medium = Medium::Wood, .objectId = 22};
    addBox(mesh, at(0.f, 0.43f, -0.02f), {0.42f, 0.04f, 0.42f}, chair);
    addBox(mesh, at(0.f, 0.7f, -0.25f), {0.42f, 0.5f, 0.04f}, chair);

    for (auto right: {-0.18f, 0.18f})
        for (auto ahead: {-0.2f, 0.16f})
            addBox(mesh, at(right, 0.205f, ahead), {0.04f, 0.41f, 0.04f}, chair);
}

MeshData studyMesh()
{
    auto mesh = MeshData {};
    auto stair = studyStair();

    addSlab(mesh, studyFloor(), {.tone = 0.78f, .objectId = 1});
    addStairFlight(mesh, stair.foot, stair.stair, {.tone = 0.9f, .objectId = 2});
    addSlab(mesh, studyLanding(), {.tone = 0.88f, .objectId = 3});
    addCove(mesh, studyCove(), {.tone = 0.8f, .objectId = 4});
    addSlab(mesh, studyWall(), {.tone = 0.84f, .objectId = 5});
    addDinnerTable(mesh);

    return mesh;
}

Vector<Inhabitant> studyInhabitants()
{
    auto people = Vector<Inhabitant> {};

    auto& waiter = people.create();
    waiter.look = FigureLook::varied(3, 101);
    waiter.activity = Activity::CarryTray;
    waiter.route = {{"floor", {-3.f, -3.2f}},
                    {"floor", {0.6f, -3.2f}},
                    {"floor", {0.6f, 1.4f}},
                    {"floor", {-3.f, 1.4f}}};
    waiter.routeKind = RouteKind::Loop;
    waiter.startMetres = 1.6f;

    auto& climber = people.create();
    climber.look = FigureLook::varied(5, 102);
    climber.activity = Activity::CarryBasket;
    climber.route = {{"floor", {1.8f, 2.6f}},
                     {"floor", {-1.2f, 3.4f}},
                     {"stair", {0.35f, 1.4f}},
                     {"landing", {0.35f, 0.f}},
                     {"landing", {1.4f, 0.4f}}};
    climber.startMetres = 4.f;
    climber.speed = 0.95f;

    auto& wallWalker = people.create();
    wallWalker.look = FigureLook::varied(8, 103);
    wallWalker.activity = Activity::CarrySack;
    wallWalker.route = {{"wall", {-2.8f, -0.9f}},
                        {"wall", {2.8f, -0.9f}},
                        {"wall", {2.8f, 1.1f}},
                        {"wall", {-2.8f, 1.1f}}};
    wallWalker.routeKind = RouteKind::Loop;
    wallWalker.startMetres = 2.f;

    auto& diner = people.create();
    diner.look = FigureLook::varied(12, 104);
    diner.activity = Activity::EatAtTable;
    diner.spot = dinerSpot;

    return people;
}
} // namespace

PlayableSetup playStudySetup()
{
    auto setup = PlayableSetup {};
    setup.staticMesh = studyMesh();

    setup.network.add(studyFloor());
    setup.network.add(studyStair());
    setup.network.add(studyLanding());
    setup.network.add(studyCove());
    setup.network.add(studyWall());
    setup.network.joinMatchingEdges();

    addObstacle(setup.cameraObstacles, studyFloor());
    addObstacle(setup.cameraObstacles, studyStair());
    addObstacle(setup.cameraObstacles, studyLanding());
    addObstacle(setup.cameraObstacles, studyCove());
    addObstacle(setup.cameraObstacles, studyWall());

    setup.start = {"floor", {-0.6f, -1.6f}, {0.f, 1.f}};

    setup.openingCamera.setTarget({0.9f, 1.3f, -0.9f});
    setup.openingCamera.setYawAndPitch(radians(-30.f), radians(-19.f));
    setup.openingCamera.setDistance(12.f);

    setup.inhabitants = studyInhabitants();
    setup.ambience.room = 0.35f;
    return setup;
}

PlayableSetup playStudyFormsSetup()
{
    auto setup = playStudySetup();

    // Only those who keep out of the way.
    setup.inhabitants.eraseIf(
        [](const Inhabitant& person)
        {
            return person.activity == Activity::CarryTray
                   || person.activity == Activity::CarryBasket;
        });

    // Across the floor toward the stair.
    setup.playerForms = PlayerForms {
        .change = risingBetween({0.f, 0.f, 2.2f}, {0.f, 0.f, -2.f})};
    setup.start = {"floor", {-0.6f, -3.2f}, {0.f, 1.f}};

    setup.openingCamera.setTarget({-0.6f, 1.2f, 3.2f});
    setup.openingCamera.setYawAndPitch(radians(-25.f), radians(-16.f));
    setup.openingCamera.setDistance(4.f);
    return setup;
}

const Vector<RouteStop>& playStudyFormsWalk()
{
    static const auto stops =
        Vector<RouteStop> {{"floor", {-0.6f, 3.f}}, {"floor", {-0.6f, -3.2f}}};
    return stops;
}

const Vector<RouteStop>& playStudyWalk()
{
    static const auto stops = Vector<RouteStop> {{"floor", {-1.6f, 2.8f}},
                                                 {"stair", {-0.2f, 1.f}},
                                                 {"landing", {-0.2f, 0.2f}},
                                                 {"stair", {-0.2f, 1.f}},
                                                 {"floor", {-1.6f, 2.8f}},
                                                 {"floor", {2.6f, 0.4f}},
                                                 {"cove", {0.f, 0.9f}},
                                                 {"wall", {0.f, -0.2f}},
                                                 {"wall", {1.2f, 0.3f}},
                                                 {"wall", {0.f, -0.2f}},
                                                 {"cove", {0.f, 0.9f}},
                                                 {"floor", {2.6f, 0.4f}},
                                                 {"floor", {-0.6f, -1.6f}}};
    return stops;
}

PlayStudyPlace::PlayStudyPlace()
    : PlayablePlace(playStudySetup())
{
}

const Vector<NamedView>& playNamedViews()
{
    static const auto views = Vector<NamedView> {
        {"play-study",
         "A stair, a cove and a wall to walk on, with four people",
         [] { return OwningPointer<Place> {new PlayStudyPlace}; }},
        {"play-study-walk",
         "The same, walked through by itself",
         []
         {
             return OwningPointer<Place> {
                 new GuidedPlace {playStudySetup(), playStudyWalk()}};
         }},
        {"play-study-lizard",
         "The same floor, across which the player becomes a lizard",
         []
         {
             return OwningPointer<Place> {
                 new PlayablePlace {playStudyFormsSetup()}};
         }},
        {"play-study-lizard-walk",
         "There and back over that floor by itself",
         []
         {
             return OwningPointer<Place> {
                 new GuidedPlace {playStudyFormsSetup(), playStudyFormsWalk()}};
         }},
        {"play-flight",
         "Two fields over a river, with a jetty on each to fly from as a bird",
         []
         { return OwningPointer<Place> {new PlayablePlace {playFlightSetup()}}; }},
        {"play-flight-walk",
         "From one field to the other and back by itself",
         [] { return OwningPointer<Place> {new GuidedFlightPlace}; }}};

    return views;
}
} // namespace MissingFigure
