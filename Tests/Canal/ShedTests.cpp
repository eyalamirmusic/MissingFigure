#include <Canal/CanalPlan.h>
#include <Canal/GardenBird.h>
#include <Canal/PlayableCanal.h>
#include <Game/Vestibule.h>
#include <Traversal/Walker.h>

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <cmath>
#include <iostream>
#include <set>
#include <string>

using namespace nano;
using namespace MissingFigure;

namespace ShedChecks
{
using End = Vestibule::End;

constexpr auto nothing = 1.e6f;

Vestibule passageWith(End end)
{
    auto shed = VestibuleDoor {.name = "shed"};
    auto other = VestibuleDoor {.name = "elsewhere"};
    return end == End::Near ? Vestibule {shed, other} : Vestibule {other, shed};
}

Frame placeOf(End end)
{
    if (end == End::Near)
        return canalLayout().fieldsDoor;

    // As the crossing of the shore's page has it.
    return Vestibule::fromFarDoor(canalLayout().findAnchor("exit.fields")->frame,
                                  0.92f);
}

// The first stop walked to that is not reached, or none.
int firstMissed(Walker& walker, const Vector<Vec3>& stops, int rate)
{
    for (auto index = 0; index < stops.size(); ++index)
    {
        auto isThere = false;

        for (auto step = 0; step < 15 * rate && !isThere; ++step)
        {
            auto wish = stops[index] - walker.frame().position;
            isThere = length(wish) < 0.05f;

            if (!isThere)
                walker.advance(normalize(wish), 1.2f, 1.f / (float) rate);
        }

        if (!isThere)
            return index;
    }

    return -1;
}

// Metres along a unit direction to the first triangle.
float reachOf(const MeshData& mesh, const Vec3& from, const Vec3& way)
{
    auto nearest = nothing;

    for (auto index = 0; index < mesh.indices.size(); index += 3)
    {
        const auto& a = mesh.vertices[(int) mesh.indices[index]].position;
        auto ab = mesh.vertices[(int) mesh.indices[index + 1]].position - a;
        auto ac = mesh.vertices[(int) mesh.indices[index + 2]].position - a;
        auto over = cross(way, ac);
        auto size = dot(ab, over);

        if (std::abs(size) < 1.e-9f)
            continue;

        auto offset = from - a;
        auto side = cross(offset, ab);
        auto u = dot(offset, over) / size;
        auto v = dot(way, side) / size;
        auto along = dot(ac, side) / size;

        if (u >= 0.f && v >= 0.f && u + v <= 1.f && along >= 0.f)
            nearest = std::min(nearest, along);
    }

    return nearest;
}

float nearestObstacle(const Vector<CameraObstacle>& obstacles, const Vec3& point)
{
    auto least = nothing;

    for (const auto& obstacle: obstacles)
        least = std::min(least, obstacle.distanceTo(point));

    return least;
}

float reachOf(const Vector<CameraObstacle>& obstacles,
              const Vec3& from,
              const Vec3& way,
              float farthest)
{
    auto along = 0.f;

    while (along < farthest)
    {
        auto clear = nearestObstacle(obstacles, from + way * along);

        if (clear < 0.001f)
            return along;

        along += clear;
    }

    return nothing;
}

float distanceToSide(const Vec3& point, const Vec3& from, const Vec3& to)
{
    auto side = to - from;
    auto size = std::max(dot(side, side), 1.e-12f);
    auto share = std::clamp(dot(point - from, side) / size, 0.f, 1.f);
    return distance(point, from + side * share);
}

float nearestStone(const MeshData& mesh, const Vec3& point)
{
    auto least = nothing;

    for (auto index = 0; index < mesh.indices.size(); index += 3)
    {
        const auto& a = mesh.vertices[(int) mesh.indices[index]].position;
        const auto& b = mesh.vertices[(int) mesh.indices[index + 1]].position;
        const auto& c = mesh.vertices[(int) mesh.indices[index + 2]].position;
        least = std::min({least,
                          distanceToSide(point, a, b),
                          distanceToSide(point, b, c),
                          distanceToSide(point, c, a)});

        auto normal = cross(b - a, c - a);

        if (length(normal) < 1.e-9f)
            continue;

        normal = normalize(normal);
        auto away = dot(point - a, normal);
        auto isOver = dot(cross(b - a, point - a), normal) >= 0.f
                      && dot(cross(c - b, point - b), normal) >= 0.f
                      && dot(cross(a - c, point - c), normal) >= 0.f;

        if (isOver)
            least = std::min(least, std::abs(away));
    }

    return least;
}

// Only what is near the shed.
MeshData stoneByTheShed()
{
    using namespace CanalPlan;
    const auto& stone = canalLayout().stone;
    auto result = stone;
    result.indices.clear();

    for (auto index = 0; index < stone.indices.size(); index += 3)
    {
        auto low = Vec3 {nothing, nothing, nothing};
        auto high = -low;

        for (auto next = 0; next < 3; ++next)
        {
            const auto& corner =
                stone.vertices[(int) stone.indices[index + next]].position;
            low = {std::min(low.x, corner.x), 0.f, std::min(low.z, corner.z)};
            high = {std::max(high.x, corner.x), 0.f, std::max(high.z, corner.z)};
        }

        if (high.x > eastWall && low.x < lane.to && -low.z > shedDepth.from - 3.f
            && -high.z < mill.to)
            for (auto next = 0; next < 3; ++next)
                result.indices.add(stone.indices[index + next]);
    }

    return result;
}

struct Visit
{
    bool isDone = false;
    float clearance = nothing;
    float mostMoved = 0.f;
    std::set<std::string> patches;
};

Visit visit(PlayableCanal& place, const Vector<RouteStop>& stops, int rate)
{
    auto result = Visit {};
    auto walk = GuidedWalk {stops};
    auto last = place.cameraView(1.f).frame.position;

    for (auto step = 0; step < 120 * rate && !walk.isDone(); ++step)
    {
        place.step({walk.move(place)}, 1.f / (float) rate);
        result.patches.insert(place.walker().patchId());

        auto eye = place.cameraView(1.f).frame.position;
        auto clear = nearestObstacle(place.description().cameraObstacles, eye);

        if (clear <= 0.f && result.clearance > 0.f)
            std::cout << "in an obstacle at " << eye.x << " " << eye.y << " "
                      << eye.z << " from " << place.walker().patchId() << "\n";

        result.clearance = std::min(result.clearance, clear);
        result.mostMoved = std::max(result.mostMoved, distance(eye, last));
        last = eye;
    }

    result.isDone = walk.isDone();

    if (!result.isDone)
        std::cout << "stuck on " << place.walker().patchId() << "\n";

    return result;
}
} // namespace ShedChecks

auto tShedVisit = test("Canal/theShedIsVisitedOnFootBeforeTheSpanIsBuilt") = []
{
    using namespace ShedChecks;

    for (auto rate: {30, 144})
    {
        auto place = makePlayableCanal(false);
        auto there = visit(*place, canalShedTour(), rate);
        std::cout << rate << " Hz: clearance " << there.clearance << ", moved "
                  << there.mostMoved * (float) rate << " m/s\n";
        check(there.isDone);
        check(there.clearance > 0.f);
        check(there.mostMoved * (float) rate < 9.6f);
        check(there.patches.contains("mill.shed.door"));
        check(there.patches.contains("mill.shed"));
        check(place->walker().patchId() == "mill.yard");
        check(!place->isSpanBuilt());
    }
};

auto tShedGround = test("Canal/theShedIsWalkedUpToItsInnerDoorAndNoFarther") = []
{
    using namespace ShedChecks;

    const auto& door = canalLayout().fieldsDoor;

    for (auto rate: {30, 144})
    {
        for (auto spanBuilt: {false, true})
        {
            const auto network = canalNetwork(spanBuilt);
            auto walker = Walker {network};
            check(walker.placeNear(canalLayout().findAnchor("mill.yard")->frame));

            auto edge = door.pointAlong(0.f, 0.f, -0.22f);
            auto way = Vector<Vec3> {door.pointAlong(0.f, 0.f, -3.2f),
                                     door.pointAlong(0.f, 0.f, -1.6f),
                                     edge};
            check(firstMissed(walker, way, rate) == -1);
            check(walker.patchId() == "mill.shed");

            for (auto step = 0; step < rate; ++step)
                walker.advance(door.forward, 1.2f, 1.f / (float) rate);

            check(distance(walker.frame().position, edge) < 0.06f);

            std::reverse(way.begin(), way.end());
            check(firstMissed(walker, way, rate) == -1);
            check(walker.patchId() == "mill.yard");
        }
    }
};

auto tShedWalls = test("Canal/theShedsObstaclesAreWhereItsWallsAre") = []
{
    using namespace ShedChecks;
    using namespace CanalPlan;

    const auto stone = stoneByTheShed();
    const auto obstacles = canalObstacles(false);
    const auto outside = (shedHigh + yard) * 0.5f;
    constexpr auto mostOff = 0.12f;
    auto worst = 0.f;

    // From within, and from each side but the parapet's.
    auto places = Vector<Vec3> {
        at(shedEntrance, yard + 1.5f, shedRoomDepth.middle()),
        at(shedRoom.to - 0.4f, yard + 1.3f, shedRoomDepth.middle()),
        at(shedEntrance, yard + 1.4f, shedDepth.to + 1.2f),
        at(shed.middle() + 1.f, yard + 2.f, shedDepth.to + 1.2f),
        at(shed.to + 1.2f, outside, shedDepth.middle()),
        at(shed.middle(), outside, shedDepth.from - 1.2f)};

    for (const auto& place: places)
    {
        check(nearestObstacle(obstacles, place) > 0.1f);

        for (auto turn = 0; turn < 48; ++turn)
        {
            for (auto rise: {-0.7f, -0.3f, 0.f, 0.35f, 0.8f})
            {
                constexpr auto near = 2.2f;
                auto angle = twoPi * ((float) turn + 0.37f) / 48.f;
                auto way =
                    normalize(Vec3 {std::cos(angle), rise, std::sin(angle)});
                auto seen = reachOf(stone, place, way);
                auto held = reachOf(obstacles, place, way, near + 0.5f);

                // Each surface met has the other close by, though a line that grazes
                // an edge may miss it.
                auto off = 0.f;

                if (seen < near)
                    off = std::max(off,
                                   nearestObstacle(obstacles, place + way * seen));

                if (held < near)
                    off = std::max(off, nearestStone(stone, place + way * held));

                if (off > mostOff)
                    std::cout << "from " << place.x << " " << place.y << " "
                              << place.z << " toward " << way.x << " " << way.y
                              << " " << way.z << ": seen " << seen << ", held "
                              << held << "\n";

                worst = std::max(worst, off);
            }
        }
    }

    std::cout << "Shed: obstacles off by at most " << worst << " m\n";
    check(worst <= mostOff);

    // A body's breadth of room everywhere it may stand.
    const auto network = canalNetwork(false);

    for (const auto* id: {"mill.shed.door", "mill.shed"})
    {
        const auto& patch = network.patch(network.find(id));

        for (const auto& edge: patch.edges)
        {
            for (auto share: {0.02f, 0.3f, 0.5f, 0.7f, 0.98f})
            {
                auto feet = patch.axesAt(edge.pointAt(edge.length * share)).position;

                // The yard's own edge is nearer to its parapet.
                if (-feet.z > bridge.from)
                    continue;

                auto chest = feet + Vec3 {0.f, 1.2f, 0.f};

                for (auto turn = 0; turn < 16; ++turn)
                {
                    auto angle = twoPi * (float) turn / 16.f;
                    auto way = Vec3 {std::cos(angle), 0.f, std::sin(angle)};
                    check(reachOf(stone, chest, way) > 0.16f);
                }
            }
        }
    }
};

auto tShedPassage = test("Canal/aPassageOpensTheFieldsDoorAndIsHiddenInTheShed") = []
{
    using namespace ShedChecks;
    using namespace CanalPlan;

    const auto& door = canalLayout().fieldsDoor;
    const auto stone = stoneByTheShed();
    auto before = door.pointAlong(0.1f, 1.f, -0.3f);
    check(reachOf(stone, before, door.forward) < 0.31f);

    // East over the low land, and never over the canal.
    check(shed.from > eastWall);
    check(dot(door.right(), {-1.f, 0.f, 0.f}) > 0.999f);

    for (auto end: {End::Near, End::Far})
    {
        auto passage = passageWith(end);
        auto place = placeOf(end);
        auto mesh = passage.mesh();
        auto low = Vec3 {nothing, nothing, nothing};
        auto high = -low;

        for (const auto& vertex: mesh.vertices)
        {
            auto point = place.pointToWorld(vertex.position);
            auto depth = -point.z;
            low = {std::min(low.x, point.x),
                   std::min(low.y, point.y),
                   std::min(low.z, depth)};
            high = {std::max(high.x, point.x),
                    std::max(high.y, point.y),
                    std::max(high.z, depth)};
            check(point.y < shedRoofAt(depth) - 0.05f);
        }

        std::cout << "Passage: x " << low.x << " to " << high.x << ", y " << low.y
                  << " to " << high.y << ", d " << low.z << " to " << high.z << "\n";
        check(low.x > shed.from + 0.1f && high.x < shed.to - 0.1f);
        check(low.z > shedDepth.from + 0.1f);
        check(high.z < shedRoomDepth.from + 0.001f);

        auto opened = stone;
        passage.cutOut(opened, place);
        opened.append(mesh, place);

        for (auto x: {-0.51f, -0.41f, -0.2f, 0.01f, 0.23f, 0.41f, 0.51f})
            for (auto y: {0.02f, 0.35f, 0.9f, 0.97f, 1.47f, 1.88f})
                check(reachOf(opened, door.pointAlong(x, y, -0.3f), door.forward)
                      > 1.6f);

        for (auto spanBuilt: {false, true})
        {
            auto network = canalNetwork(spanBuilt);
            check(passage.addGround(network, end, place, "mill.shed"));

            auto obstacles = canalObstacles(spanBuilt);
            passage.cutOut(obstacles, place);
            passage.addObstacles(obstacles, place);

            for (auto onward = -3.f; onward < 2.4f; onward += 0.05f)
                check(nearestObstacle(obstacles, door.pointAlong(0.f, 1.4f, onward))
                      > 0.4f);

            for (auto rate: {30, 144})
            {
                auto walker = Walker {network};
                check(walker.placeNear(
                    canalLayout().findAnchor("exit.fields")->frame));

                auto way = Vector<Vec3> {door.pointAlong(0.f, 0.f, 0.8f),
                                         door.pointAlong(0.f, 0.f, 2.4f),
                                         door.pointAlong(-1.9f, 0.f, 2.4f)};
                check(firstMissed(walker, way, rate) == -1);
                check(passage.isAt(end, walker.patchId()));

                auto back = Vector<Vec3> {way[1],
                                          way[0],
                                          door.pointAlong(0.f, 0.f, -1.f),
                                          door.pointAlong(0.f, 0.f, -3.f)};
                check(firstMissed(walker, back, rate) == -1);
                check(walker.patchId() == "mill.yard");
            }
        }
    }
};

auto tShedBird = test("Canal/theBirdKeepsWellClearOfTheShed") = []
{
    using namespace CanalPlan;

    const auto size = Vec3 {shed.length() + shedEaves * 2.f,
                            shedHigh + shedRoof - bed,
                            shedDepth.length() + shedEaves * 2.f};
    const auto shedBox = CameraObstacle {
        Frame::at(at(shed.middle(), bed + size.y * 0.5f, shedDepth.middle())),
        size};
    auto least = ShedChecks::nothing;

    for (auto seconds = 0.f; seconds < GardenBird::flight; seconds += 0.05f)
        least = std::min(least,
                         shedBox.distanceTo(GardenBird::frameAt(seconds).position));

    std::cout << "Bird: " << least << " m from the shed\n";
    check(least > 2.f);
};
