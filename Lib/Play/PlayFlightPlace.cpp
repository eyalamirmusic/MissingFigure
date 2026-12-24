#include "PlayFlightPlace.h"

namespace MissingFigure
{
namespace
{
constexpr auto jettyWidth = 4.f;
constexpr auto jettyLength = 6.f;
constexpr auto jettyEnd = 6.f;
constexpr auto stepsUp = 12;

constexpr auto fieldWidth = 56.f;
constexpr auto fieldDepth = 42.f;
constexpr auto slabThickness = 0.5f;

// On one bank, seen from the river: everything is laid out along its own forward,
// which is the way out over the water.
struct Bank
{
    // The point this far back from the middle of the river.
    Frame at(float back, float height) const
    {
        return Frame::fromUpAndForward(
            out * -back + Vec3 {0.f, height, 0.f}, {0.f, 1.f, 0.f}, out);
    }

    StairPatch stair() const
    {
        auto result = StairPatch {};
        result.id = "stair" + side;
        result.stair.width = 2.f;
        result.stair.stepCount = stepsUp;
        result.foot =
            at(jettyEnd + jettyLength + result.stair.totalRun(), 0.f);
        return result;
    }

    FloorPatch jetty() const
    {
        auto result = FloorPatch {};
        result.id = "jetty" + side;
        result.frame =
            at(jettyEnd + jettyLength * 0.5f, stair().stair.totalRise());
        result.corners = FloorPatch::rectangle(jettyWidth, jettyLength);
        return result;
    }

    float fieldStart() const
    {
        return jettyEnd + jettyLength + stair().stair.totalRun();
    }

    FloorPatch field() const
    {
        auto result = FloorPatch {};
        result.id = "field" + side;
        result.frame = at(fieldStart() + fieldDepth * 0.5f, 0.f);
        result.corners = FloorPatch::rectangle(fieldWidth, fieldDepth);
        return result;
    }

    TakeOffSpot takeOff() const
    {
        return {.frame = at(jettyEnd, stair().stair.totalRise()),
                .width = jettyWidth};
    }

    std::string side;
    Vec3 out;
};

const auto nearBank = Bank {"-near", {0.f, 0.f, -1.f}};
const auto farBank = Bank {"-far", {0.f, 0.f, 1.f}};

void addField(MeshData& mesh, const Bank& bank, std::uint32_t firstId)
{
    constexpr auto across = 7;
    constexpr auto along = 5;
    constexpr auto width = fieldWidth / (float) across;
    constexpr auto depth = fieldDepth / (float) along;

    for (auto row = 0; row < along; ++row)
        for (auto column = 0; column < across; ++column)
        {
            auto isDark = (row + column) % 2 == 1;
            auto middle =
                bank.at(bank.fieldStart() + depth * ((float) row + 0.5f), 0.f);
            auto aside = width * ((float) column + 0.5f) - fieldWidth * 0.5f;

            addBox(mesh,
                   middle.movedTo(
                       middle.pointAlong(aside, -slabThickness * 0.5f, 0.f)),
                   {width, slabThickness, depth},
                   {.tone = isDark ? 0.5f : 0.95f,
                    .medium = Medium::PlainStone,
                    .objectId =
                        firstId + (std::uint32_t) (row * across + column)});
        }
}

void addJetty(MeshData& mesh, const Bank& bank, std::uint32_t firstId)
{
    constexpr auto thickness = 0.3f;

    auto stair = bank.stair();
    auto top = bank.jetty().frame;

    addStairFlight(
        mesh, stair.foot, stair.stair, {.tone = 0.88f, .objectId = firstId});
    addBox(mesh,
           top.movedTo(top.pointAlong(0.f, -thickness * 0.5f, 0.f)),
           {jettyWidth, thickness, jettyLength},
           {.tone = 0.85f, .objectId = firstId + 1});

    for (auto side: {-1.f, 1.f})
        for (auto ahead: {-2.4f, 2.4f})
            addBox(mesh,
                   top.movedTo(top.pointAlong(side * 1.6f, -1.6f, ahead)),
                   {0.3f, 2.7f, 0.3f},
                   {.tone = 0.6f, .objectId = firstId + 2});
}

MeshData flightMesh()
{
    auto mesh = MeshData {};

    addField(mesh, nearBank, 100);
    addField(mesh, farBank, 200);
    addJetty(mesh, nearBank, 1);
    addJetty(mesh, farBank, 11);
    addQuad(mesh,
            Frame::at({0.f, -0.3f, 0.f}),
            1600.f,
            1600.f,
            {.tone = 0.72f, .medium = Medium::PlainStone, .objectId = 21});
    return mesh;
}

const TakeOffSpot& nearestTakeOff(const PlayablePlace& place)
{
    const auto& spots = place.description().wings->takeOffs;
    auto best = 0;

    for (auto index = 1; index < spots.size(); ++index)
    {
        auto awayFrom = [&](int spot)
        {
            return distance(spots[spot].frame.position,
                            place.playerFrame().position);
        };

        if (awayFrom(index) < awayFrom(best))
            best = index;
    }

    return spots[best];
}
} // namespace

PlayableSetup playFlightSetup()
{
    auto setup = PlayableSetup {};
    setup.staticMesh = flightMesh();

    auto wings = PlayerWings {};
    wings.airspace = {
        .from = {0.f, 25.f}, .to = {0.f, -25.f}, .radius = 55.f, .highest = 30.f};

    for (const auto& bank: {nearBank, farBank})
    {
        setup.network.add(bank.field());
        setup.network.add(bank.stair());
        setup.network.add(bank.jetty());
        addObstacle(setup.cameraObstacles, bank.field());
        addObstacle(setup.cameraObstacles, bank.stair());
        addObstacle(setup.cameraObstacles, bank.jetty());
        wings.takeOffs.add(bank.takeOff());
    }

    setup.network.joinMatchingEdges();
    setup.wings = wings;

    setup.start = {"jetty-near", {0.f, -2.f}, {0.f, 1.f}};
    setup.openingCamera.setTarget({0.f, 3.4f, 9.f});
    setup.openingCamera.setYawAndPitch(radians(28.f), radians(-14.f));
    setup.openingCamera.setDistance(8.f);
    return setup;
}

void GuidedFlight::planWalk(const PlayablePlace& place)
{
    const auto& patch = place.walker().patchId();
    side = patch.substr(patch.find('-'));

    auto stops = Vector<RouteStop> {};

    if (patch == "field" + side)
        stops.add({"field" + side, {0.f, fieldDepth * 0.5f - 0.6f}});

    if (patch != "jetty" + side)
        stops.add({"stair" + side, {0.f, 1.5f}});

    stops.add({"jetty" + side, {0.f, 0.f}});
    walk.emplace(stops);
}

PlayerInput GuidedFlight::input(const PlayablePlace& place, float seconds)
{
    if (place.isInAir())
    {
        walk.reset();
        aloft += seconds;

        if (aloft < 2.f)
            return {.move = {0.f, 1.f}};

        if (aloft < 4.f)
            return {.move = {0.f, 0.6f}};

        if (aloft < 9.f)
            return {.move = {side == "-near" ? 0.8f : -0.8f, 0.f}};

        return {.shouldInteract = aloft > 10.f};
    }

    aloft = 0.f;

    if (!walk)
        planWalk(place);

    // Up to the jetty, and then on over its end.
    const auto& onJetty = place.walker().patchId();

    if (auto move = walk->move(place); onJetty != "jetty" + side)
        return {.move = move};

    auto view = place.heading();
    auto way = nearestTakeOff(place).frame.forward;
    return {.move = {dot(way, view.right()), dot(way, view.forward)}};
}

GuidedFlightPlace::GuidedFlightPlace()
    : PlayablePlace(playFlightSetup())
{
}

void GuidedFlightPlace::step(const PlayerInput& input, float seconds)
{
    auto guided = guide.input(*this, seconds);

    if (input.move != Vec2 {})
        guided.move = input.move;

    guided.isStudying = input.isStudying;
    guided.shouldRecentre = input.shouldRecentre;
    guided.shouldRetreat = input.shouldRetreat;
    PlayablePlace::step(guided, seconds);
}
} // namespace MissingFigure
