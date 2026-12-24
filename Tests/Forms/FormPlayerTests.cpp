#include <Forms/FormsPlace.h>
#include <Forms/LizardPlayer.h>

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <new>

using namespace nano;
using namespace MissingFigure;

namespace FormPlayerChecks
{
std::atomic<int> allocationCount {0};

constexpr auto tick = 1.f / 120.f;

const FormsStrip& strip()
{
    static const auto result = FormsStrip {};
    return result;
}

FormPlayer playerAt(const WalkerPose& pose)
{
    return {strip().network, pose, {}, strip().fields()};
}

// Straight on, whichever way that has come to be.
void walkOn(PlayerBody& body, float seconds, float step = tick)
{
    for (auto left = seconds; left > step * 0.5f; left -= step)
        body.step(body.frame(1.f).forward, step);
}

void rest(PlayerBody& body, float seconds)
{
    for (auto left = seconds; left > 0.f; left -= tick)
        body.step({}, tick);
}

bool isWhole(const MeshData& mesh)
{
    return std::ranges::all_of(mesh.vertices,
                               [](const MeshVertex& vertex)
                               {
                                   const auto& p = vertex.position;
                                   return std::isfinite(p.x + p.y + p.z)
                                          && length(p) < 100.f;
                               });
}

struct Drawing
{
    explicit Drawing(PlayerBody& bodyToDraw)
        : body(bodyToDraw)
    {
        body.addMeshes(meshes);
    }

    // In the world.
    MeshData draw(float blend = 1.f)
    {
        body.bend(blend, meshes);
        auto instances = Vector<MeshInstance> {};
        body.addInstances(instances);
        auto result = MeshData {};
        result.append(meshes[instances[0].meshIndex], instances[0].transform);
        return result;
    }

    PlayerBody& body;
    Vector<MeshData> meshes;
};

// A floor, a cove that goes on past upright, and a ceiling that leans back over.
SurfaceNetwork overhang(float width = 3.f)
{
    auto network = SurfaceNetwork {};
    auto floor = FloorPatch {};
    floor.id = "floor";
    floor.corners = FloorPatch::rectangle(width, 4.f);
    network.add(floor);

    auto cove = CurvedPatch {};
    cove.id = "cove";
    cove.start = Frame::at({0.f, 0.f, -2.f});
    cove.width = width;
    cove.radius = 0.9f;
    cove.angle = radians(150.f);
    network.add(cove);

    auto leaning = FloorPatch {};
    auto end = network.patch(1).axesAt({0.f, cove.arcLength()});
    leaning.id = "leaning";
    leaning.frame = end.movedTo(end.pointAlong(0.f, 0.f, 2.f));
    leaning.corners = FloorPatch::rectangle(width, 4.f);
    network.add(leaning);
    network.joinMatchingEdges();
    return network;
}
} // namespace FormPlayerChecks

void* operator new(std::size_t size)
{
    ++FormPlayerChecks::allocationCount;

    if (auto* memory = std::malloc(size == 0 ? 1 : size))
        return memory;

    throw std::bad_alloc {};
}

void operator delete(void* memory) noexcept
{
    std::free(memory);
}

void operator delete(void* memory, std::size_t) noexcept
{
    std::free(memory);
}

auto formsWalkTheStrip = test("Forms/keepsLeftOnTheLeftAllTheWay") = []
{
    using namespace FormPlayerChecks;
    auto player = playerAt(FormsStrip::start());
    auto drawing = Drawing {player};
    auto isLeft = true;
    auto isUp = true;
    auto isJoined = true;
    auto before = player.cameraHints(1.f);

    for (auto step = 0; step < 24 * 120; ++step)
    {
        walkOn(player, tick);
        auto body = player.frame(1.f);
        auto hand = player.leftForefoot();
        auto place = body.pointToLocal(hand.position);
        isLeft = isLeft && place.x < -0.02f;

        // On the way over the top it may look round the edge at the ground.
        isUp = isUp && (player.change() < 1.f || dot(hand.up, body.up) > -0.1f);

        auto hints = player.cameraHints(1.f);
        isJoined = isJoined && std::abs(hints.distance - before.distance) < 0.02f
                   && std::abs(hints.focusHeight - before.focusHeight) < 0.02f
                   && std::abs(hints.pitch - before.pitch) < 0.02f;
        before = hints;

        if (step % 97 == 0)
            check(isWhole(drawing.draw(0.4f)));
    }

    check(isLeft);
    check(isUp);
    check(isJoined);
    check(player.walker().patchId() == "yard");
    check(player.change() == 1.f && player.flatness() == 0.f);
};

auto formsWalkBack = test("Forms/isThePersonAgainAfterWalkingBack") = []
{
    using namespace FormPlayerChecks;
    auto player = playerAt(FormsStrip::start());

    while (player.change() < 1.f)
        walkOn(player, tick);

    // Turn about and go home; backing up all the way would do as well.
    auto home = Vec3 {0.f, 0.f, 1.f};

    for (auto step = 0; step < 14 * 120; ++step)
        player.step(home, tick);

    check(player.change() == 0.f);
    rest(player, 2.f);

    auto drawing = Drawing {player};
    auto mesh = drawing.draw();
    auto person = Figure {FormLooks {}.person};
    person.placeAt(player.frame(1.f));
    auto highest = 0.f;

    for (const auto& vertex: mesh.vertices)
        highest = std::max(highest, vertex.position.y);

    check(std::abs(highest - 1.7f) < 0.03f);
    check(mesh.vertices.size() == person.body().restMesh().vertices.size());
};

auto formsRates = test("Forms/goesAsFarAtAnyFrameRate") = []
{
    using namespace FormPlayerChecks;
    auto ends = Vector<Vec3> {};
    auto changes = Vector<float> {};

    for (auto rate: {30, 60, 144})
    {
        auto player = playerAt(FormsStrip::start());
        auto step = 1.f / (float) rate;

        // Along, off to the side, and along again, into the change.
        for (auto index = 0; index < 4 * rate; ++index)
        {
            auto isAside = index >= rate && index < rate + rate / 2;
            player.step(isAside ? normalize(Vec3 {0.7f, 0.f, -1.f})
                                : Vec3 {0.f, 0.f, -1.f},
                        step);
        }

        ends.add(player.frame(1.f).position);
        changes.add(player.change());
    }

    check(changes[0] > 0.3f);

    for (auto index: {0, 1})
    {
        check(distance(ends[index], ends[2]) < 0.03f);
        check(std::abs(changes[index] - changes[2]) < 0.01f);
    }
};

auto formsFeet = test("Forms/feetStayWhereTheyArePut") = []
{
    using namespace FormPlayerChecks;
    auto player = LizardPlayer {
        strip().network, {"front cove", {0.f, 0.f}, {0.f, 1.f}}, {}, 0.32f, {}};
    auto before = Array<Frame, lizardLimbCount> {};
    auto wasPlanted = Array<bool, lizardLimbCount> {};
    wasPlanted.fill(false);
    auto most = 0.f;
    auto plants = 0;

    for (auto step = 0; step < 14 * 120; ++step)
    {
        walkOn(player, tick);
        plants += (int) player.footPlants().size();

        for (auto index = 0; index < lizardLimbCount; ++index)
        {
            auto limb = (LizardLimb) index;
            auto foot = player.body().foot(limb);
            auto isPlanted = player.body().gait().isPlanted(limb);

            if (isPlanted && wasPlanted[index])
                most =
                    std::max(most, distance(foot.position, before[index].position));

            before[index] = foot;
            wasPlanted[index] = isPlanted;
        }
    }

    check(most < 1.e-4f);
    check(plants > 40);
};

auto formsFeetInChange = test("Forms/shoesHardlySlipInTheChange") = []
{
    using namespace FormPlayerChecks;
    auto player = playerAt(FormsStrip::start());
    auto drawing = Drawing {player};
    auto before = MeshData {};
    auto worst = 0.f;

    // Whatever of the body is lowest is what stands on the floor.
    while (player.change() < 1.f)
    {
        walkOn(player, tick * 4.f);
        auto mesh = drawing.draw();

        if (player.change() > 0.02f && player.change() < 0.98f
            && before.vertices.size() == mesh.vertices.size())
        {
            auto least = 1.f;

            for (auto index = 0; index < mesh.vertices.size(); ++index)
                if (mesh.vertices[index].position.y < 0.012f
                    && before.vertices[index].position.y < 0.012f)
                    least = std::min(least,
                                     distance(mesh.vertices[index].position,
                                              before.vertices[index].position));

            worst = std::max(worst, least < 1.f ? least : 0.f);
        }

        before = mesh;
    }

    std::printf("Forms: the best foot slips %.1f mm in 33 ms at worst\n",
                worst * 1000.f);
    check(worst < 0.008f);
};

auto formsSettle = test("Forms/standsStillAnywhere") = []
{
    using namespace FormPlayerChecks;

    for (auto along: {-3.f, -0.4f, 0.7f, 1.8f, 2.6f, 3.4f})
    {
        auto player = playerAt({"floor", {0.f, along - 0.3f}});
        auto drawing = Drawing {player};
        walkOn(player, 0.4f);
        rest(player, 2.5f);
        auto settled = drawing.draw();
        rest(player, 0.5f);

        check(player.bend(0.5f, drawing.meshes) == -1);
        auto later = drawing.draw();
        auto isSame = later.vertices.size() == settled.vertices.size();

        for (auto index = 0; isSame && index < later.vertices.size(); ++index)
            isSame =
                later.vertices[index].position == settled.vertices[index].position;

        check(isSame);
    }
};

auto formsTurn = test("Forms/turnsAndBacksUpEverywhere") = []
{
    using namespace FormPlayerChecks;

    struct Spot
    {
        const char* patch;
        float along;
    };

    for (auto spot: {Spot {"front cove", 0.7f},
                     Spot {"wall", -1.f},
                     Spot {"wall", 0.f},
                     Spot {"top", 0.7f},
                     Spot {"back", -0.5f},
                     Spot {"back cove", 0.7f}})
    {
        auto player = LizardPlayer {strip().network,
                                    {spot.patch, {0.f, spot.along}, {0.f, 1.f}},
                                    {},
                                    0.32f,
                                    strip().fields()};
        auto drawing = Drawing {player};
        auto start = player.frame(1.f);

        // Back, without turning round.
        for (auto step = 0; step < 90; ++step)
            player.step(-player.frame(1.f).forward, tick);

        auto after = player.frame(1.f);
        check(distance(after.position, start.position) > 0.15f);
        check(isWhole(drawing.draw(0.3f)));

        // All the way round on the spot.
        auto turned = 0.f;

        for (auto step = 0; step < 4 * 120; ++step)
        {
            auto here = player.frame(1.f);
            player.step((here.right() * 0.9f + here.forward * 0.1f) * 0.5f, tick);
            auto now = player.frame(1.f);
            turned +=
                std::acos(std::clamp(dot(here.forward, now.forward), -1.f, 1.f));
        }

        check(turned > twoPi);
        check(isWhole(drawing.draw(0.7f)));
    }
};

auto formsOverhang = test("Forms/walksWhereThePlaceLeansOver") = []
{
    using namespace FormPlayerChecks;
    auto network = overhang();
    auto player = LizardPlayer {network, {"floor", {0.f, 0.f}}, {}};
    auto drawing = Drawing {player};
    walkOn(player, 9.f);

    check(player.walker().patchId() == "leaning");
    check(player.frame(1.f).up.y < -0.8f);
    check(isWhole(drawing.draw()));

    // Hanging under it, not poking through.
    auto body = player.frame(1.f);
    auto deepest = 0.f;

    for (const auto& vertex: drawing.draw().vertices)
        deepest = std::min(deepest, dot(vertex.position - body.position, body.up));

    check(deepest > -0.01f);
};

auto formsNarrow = test("Forms/keepsItsShapeOnGroundNarrowerThanItself") = []
{
    using namespace FormPlayerChecks;
    auto wide = overhang();
    auto narrow = overhang(0.15f);
    auto furthest = 0.f;

    // Every way round, on the flat, over the join and on the curve.
    for (const auto& start: {WalkerPose {"floor", {0.03f, 0.5f}},
                             WalkerPose {"floor", {0.03f, 1.8f}},
                             WalkerPose {"cove", {0.03f, 0.2f}},
                             WalkerPose {"cove", {0.03f, 1.2f}}})
        for (auto turn = 0; turn < 16; ++turn)
        {
            auto pose = start;
            auto angle = twoPi * (float) turn / 16.f;
            pose.heading = {std::sin(angle), std::cos(angle)};

            auto bent = [&](const SurfaceNetwork& network)
            {
                auto place = Steering {network, pose}.placeAt(1.f);
                auto lizard = SurfaceLizard {network, {}};
                lizard.stand(place, 0.32f);
                return lizard.bend(place, {}).vertices;
            };

            auto expected = bent(wide);
            auto drawn = bent(narrow);
            check(drawn.size() == expected.size());

            for (auto index = 0; index < drawn.size(); ++index)
                furthest = std::max(
                    furthest,
                    distance(drawn[index].position, expected[index].position));
        }

    check(furthest < 0.001f);
};

auto formsFlatness = test("Forms/canBeSolidBeforeAndInkBehind") = []
{
    using namespace FormPlayerChecks;
    auto place = Steering {strip().network, {"wall", {0.f, -0.2f}, {0.f, -1.f}}};
    auto lizard = SurfaceLizard {strip().network, {}};
    lizard.stand(place.placeAt(1.f), 0.32f);

    // Heading down out of the margin.
    auto emergence = lizard.emergenceAt(place.placeAt(1.f), strip().fields());
    check(emergence.limb(LizardLimb::LeftFore) > 0.5f);
    check(emergence.limb(LizardLimb::LeftHind) < 0.35f);
    check(emergence.stations[0] > emergence.stations[12] + 0.5f);

    // All ink, it still stands a little out of the paper.
    auto flat = LizardPlayer {strip().network,
                              {"wall", {0.f, 1.1f}, {0.f, 1.f}},
                              {},
                              0.32f,
                              strip().fields()};
    auto drawing = Drawing {flat};
    auto body = flat.frame(1.f);
    auto highest = 0.f;

    for (const auto& vertex: drawing.draw().vertices)
        if (vertex.position.y < 3.6f)
            highest =
                std::max(highest, dot(vertex.position - body.position, body.up));

    check(flat.flatness() == 1.f);
    check(highest > 0.001f && highest < 0.004f);
};

auto formsAllocate = test("Forms/allocatesNothingOnceUnderWay") = []
{
    using namespace FormPlayerChecks;
    auto player = playerAt(FormsStrip::start());
    auto meshes = Vector<MeshData> {};
    player.addMeshes(meshes);

    for (auto step = 0; step < 20; ++step)
    {
        walkOn(player, tick);
        player.bend(0.5f, meshes);
    }

    auto before = allocationCount.load();
    auto frames = 0;
    auto slowest = 0.0;
    auto whole = 0.0;

    while (player.walker().patchId() != "back")
    {
        auto start = std::chrono::steady_clock::now();
        walkOn(player, tick);
        walkOn(player, tick);
        player.bend(0.5f, meshes);
        auto spent = std::chrono::duration<double, std::milli>(
                         std::chrono::steady_clock::now() - start)
                         .count();
        slowest = std::max(slowest, spent);
        whole += spent;
        ++frames;
    }

    auto allocated = allocationCount.load() - before;
    std::printf(
        "Forms: %.2f ms a frame, %.2f at most; %d allocations in %d frames\n",
        whole / frames,
        slowest,
        allocated,
        frames);
    check(allocated == 0);
    check(whole / frames < 6.0);
};
