#include <CourtGardens/CourtGardens.h>
#include <CourtGardens/DiningSet.h>

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdio>
#include <map>
#include <set>
#include <tuple>

using namespace nano;
using namespace MissingFigure;

namespace CourtGardensTests
{
const CourtGardens& sample()
{
    static const auto gardens = buildCourtGardens();
    return gardens;
}

const Frame& placementOf(std::string_view name)
{
    return sample().findFurnishing(name)->placement;
}

bool isNear(const Vec3& metres, const Vec3& study, float allowedUnits = 0.05f)
{
    return distance(metres, study * courtUnit) < allowedUnits * courtUnit;
}

float lowestPoint(const MeshData& mesh)
{
    auto lowest = 1.e6f;

    for (const auto& vertex: mesh.vertices)
        lowest = std::min(lowest, vertex.position.y);

    return lowest;
}

float highestPoint(const MeshData& mesh)
{
    auto highest = -1.e6f;

    for (const auto& vertex: mesh.vertices)
        highest = std::max(highest, vertex.position.y);

    return highest;
}

// Every edge is used as often one way as the other, by position alone.
bool isClosed(const MeshData& mesh)
{
    using Key = std::tuple<int, int, int>;
    auto balance = std::map<std::pair<Key, Key>, int> {};

    auto keyOf = [&](std::uint32_t index)
    {
        const auto& point = mesh.vertices[(int) index].position;

        // Adding zero folds the two signed zeros together.
        return Key {std::bit_cast<int>(point.x + 0.f),
                    std::bit_cast<int>(point.y + 0.f),
                    std::bit_cast<int>(point.z + 0.f)};
    };

    for (auto index = 0; index < mesh.indices.size(); index += 3)
        for (auto side = 0; side < 3; ++side)
        {
            auto from = keyOf(mesh.indices[index + side]);
            auto to = keyOf(mesh.indices[index + (side + 1) % 3]);

            if (from < to)
                ++balance[{from, to}];
            else
                --balance[{to, from}];
        }

    return std::all_of(balance.begin(),
                       balance.end(),
                       [](const auto& edge) { return edge.second == 0; });
}

double signedVolume(const MeshData& mesh)
{
    auto volume = 0.0;
    auto origin = mesh.vertices[0].position;

    for (auto index = 0; index < mesh.indices.size(); index += 3)
    {
        auto corner = [&](int offset)
        {
            return mesh.vertices[(int) mesh.indices[index + offset]].position
                   - origin;
        };
        volume += dot(corner(0), cross(corner(1), corner(2))) / 6.0;
    }

    return volume;
}

// How many triangles face away from their own vertices' normals.
int disagreeingTriangles(const MeshData& mesh)
{
    auto count = 0;

    for (auto index = 0; index < mesh.indices.size(); index += 3)
    {
        const auto& a = mesh.vertices[(int) mesh.indices[index]];
        const auto& b = mesh.vertices[(int) mesh.indices[index + 1]];
        const auto& c = mesh.vertices[(int) mesh.indices[index + 2]];
        auto face = cross(b.position - a.position, c.position - a.position);

        if (dot(face, a.normal + b.normal + c.normal) <= 0.f)
            ++count;
    }

    return count;
}

bool hasSoundVertices(const MeshData& mesh, std::uint32_t objectId)
{
    return std::all_of(
        mesh.vertices.begin(),
        mesh.vertices.end(),
        [&](const MeshVertex& vertex)
        {
            return std::abs(length(vertex.normal) - 1.f) < 1.e-3f
                   && std::abs(length(vertex.markDirection) - 1.f) < 1.e-3f
                   && std::abs(dot(vertex.normal, vertex.markDirection)) < 1.e-2f
                   && vertex.tone >= 0.f && vertex.tone <= 1.f
                   && vertex.objectId == objectId;
        });
}

bool isSame(const MeshData& a, const MeshData& b)
{
    return a.indices.size() == b.indices.size()
           && std::equal(a.indices.begin(), a.indices.end(), b.indices.begin())
           && a.vertices.size() == b.vertices.size()
           && std::equal(a.vertices.begin(),
                         a.vertices.end(),
                         b.vertices.begin(),
                         [](const MeshVertex& one, const MeshVertex& other)
                         {
                             return one.position == other.position
                                    && one.normal == other.normal
                                    && one.tone == other.tone;
                         });
}

void checkSolid(const std::string& name, const MeshData& mesh)
{
    auto isSound = isClosed(mesh) && signedVolume(mesh) > 0.0
                   && disagreeingTriangles(mesh) == 0;

    if (!isSound)
        std::printf("%s: closed %d volume %f disagreeing %d\n",
                    name.c_str(),
                    (int) isClosed(mesh),
                    signedVolume(mesh),
                    disagreeingTriangles(mesh));

    check(isSound);
}

auto tPlacements = test("CourtGardens/placementsMatchTheStudy") = []
{
    // Study: table corners (15.25,11), (14.5,5.25), (20,5.25), (20,10) at z 16.
    auto shape = TableShape {};
    auto top = placementOf("dining table");
    top.position = top.pointAlong(0.f, 2.7f * courtUnit, 0.f);

    auto corner = [&](float right, float forward)
    {
        return top.pointAlong(
            right * shape.width * 0.5f, 0.f, forward * shape.depth * 0.5f);
    };

    check(isNear(corner(-1.f, -1.f), {15.25f, 11.f, 16.f}, 0.75f));
    check(isNear(corner(1.f, -1.f), {14.5f, 5.25f, 16.f}, 0.75f));
    check(isNear(corner(1.f, 1.f), {20.f, 5.25f, 16.f}, 0.75f));
    check(isNear(corner(-1.f, 1.f), {20.f, 10.f, 16.f}, 0.75f));
    check(std::abs(top.position.z - 16.f * courtUnit) < 1.e-4f);

    auto planter = placementOf("planter").position;
    check(isNear(planter, {12.f, -0.25f, 13.5f}, 0.2f));

    check(isNear(placementOf("diners' garden ground").position,
                 {15.5f, 10.25f, 12.5f}));

    // Clear of the walls they are seen through, at the floors behind them.
    check(isNear(placementOf("couple's garden ground").position,
                 {-10.25f, 36.55f, 2.125f}));
    check(isNear(placementOf("leaner's garden ground").position,
                 {-9.5f, 28.125f, -8.f}));
    check(isNear(placementOf("tree garden ground").position, {3.025f, 9.5f, -8.f}));
    check(
        isNear(placementOf("mill door surround").position, {-0.5f, 0.375f, -6.75f}));
    check(
        isNear(placementOf("terrace door surround").position, {10.f, 4.375f, 2.f}));
    check(isNear(placementOf("tower door surround").position, {5.f, 21.f, 27.f}));
};

auto tGravity = test("CourtGardens/everyPieceStandsInItsOwnGravity") = []
{
    for (const auto& item: sample().furnishings)
        check(distance(item.placement.up, courtUp(item.gravity)) < 1.e-4f);

    for (const auto& door: sample().doors)
        check(distance(door.hinge.up, courtUp(door.gravity)) < 1.e-4f);

    check(sample().findFurnishing("dining table")->gravity == CourtGravity::C);
    check(sample().findFurnishing("planter")->gravity == CourtGravity::C);
    check(sample().findFurnishing("couple's garden ground")->gravity
          == CourtGravity::B);
    check(sample().findFurnishing("leaner's garden ground")->gravity
          == CourtGravity::B);
    check(sample().findFurnishing("arch tree")->gravity == CourtGravity::A);
    check(sample().findDoor("mill door")->gravity == CourtGravity::B);
    check(sample().findDoor("terrace door")->gravity == CourtGravity::C);
    check(sample().findDoor("tower door")->gravity == CourtGravity::A);
};

auto tStands = test("CourtGardens/furnitureStandsOnItsGround") = []
{
    const auto& gardens = sample();
    auto heightOf = [&](CourtGroundId id)
    {
        for (const auto& ground: gardens.grounds)
            if (ground.id == id)
                return dot(ground.corners[0], courtUp(ground.gravity));

        return -1.e6f;
    };

    auto platform = heightOf(CourtGroundId::DinersPlatform);

    for (const auto* name: {"dining table", "chair C3", "chair C4"})
    {
        const auto* item = gardens.findFurnishing(name);
        auto foot = dot(item->placement.position, item->placement.up)
                    + lowestPoint(item->mesh);
        check(std::abs(foot - platform) < 1.e-3f);
    }

    auto clothTop = placementOf("table cloth").position.z
                    + highestPoint(gardens.findFurnishing("table cloth")->mesh);

    for (const auto* name:
         {"plate C3", "plate C4", "glass C3", "glass C4", "bottle", "bread"})
    {
        const auto* item = gardens.findFurnishing(name);
        auto foot = item->placement.position.z + lowestPoint(item->mesh);
        check(std::abs(foot - clothTop) < 2.e-3f);
    }

    for (const auto& [name, id]:
         {std::pair {"arch tree", CourtGroundId::TreeGarden},
          std::pair {"couple's near tree", CourtGroundId::CouplesGarden},
          std::pair {"leaner's tree", CourtGroundId::LeanersGarden},
          std::pair {"diners' far tree", CourtGroundId::DinersGarden}})
    {
        const auto* tree = gardens.findFurnishing(name);
        auto foot = dot(tree->placement.position, tree->placement.up);
        check(std::abs(foot - heightOf(id)) < 1.e-3f);
        check(lowestPoint(tree->mesh) < 0.f && lowestPoint(tree->mesh) > -0.1f);
    }
};

auto tSolid = test("CourtGardens/solidsAreClosedAndFaceOutward") = []
{
    for (const auto& item: sample().furnishings)
        checkSolid(item.name, item.mesh);

    for (const auto& door: sample().doors)
        checkSolid(door.name, door.leaf);
};

auto tVertices = test("CourtGardens/verticesCarryMarksAndTheirOwnObjectId") = []
{
    const auto& gardens = sample();
    auto ids = std::set<std::uint32_t> {};

    for (const auto& item: gardens.furnishings)
    {
        check(hasSoundVertices(item.mesh, item.objectId));
        ids.insert(item.objectId);
    }

    for (const auto& door: gardens.doors)
    {
        check(hasSoundVertices(door.leaf, door.objectId));
        ids.insert(door.objectId);
    }

    check((int) ids.size() == gardens.furnishings.size() + gardens.doors.size());

    auto moved = buildCourtGardens({.firstObjectId = 500});
    check(moved.furnishings[0].objectId == 500);
    check(moved.nextObjectId == 500 + (std::uint32_t) ids.size());
};

auto tSeed = test("CourtGardens/aSeedAlwaysGrowsTheSameGarden") = []
{
    auto again = buildCourtGardens();
    auto other = buildCourtGardens({.seed = 7});
    const auto& first = sample();

    for (auto index = 0; index < first.furnishings.size(); ++index)
        check(isSame(first.furnishings[index].mesh, again.furnishings[index].mesh));

    check(!isSame(first.findFurnishing("arch tree")->mesh,
                  other.findFurnishing("arch tree")->mesh));
};

auto tBudget = test("CourtGardens/staysInsideTheTriangleBudget") = []
{
    auto scenery = 0;

    for (const auto& item: sample().furnishings)
        for (const auto* part: {"garden", "tree", "round bed", "low sun"})
            if (item.name.find(part) != std::string::npos)
            {
                scenery += item.mesh.triangleCount();
                break;
            }

    // Foliage is open: more leaves than this close up into black.
    check(scenery > 5000 && scenery < 30000);
    check(sample().triangleCount() < 75000);
};

auto tGrounds = test("CourtGardens/groundsAreConvexFlatAndNumberedOnce") = []
{
    auto ids = std::set<int> {};

    for (const auto& ground: sample().grounds)
    {
        ids.insert((int) ground.id);
        auto up = courtUp(ground.gravity);
        auto count = ground.corners.size();

        for (auto index = 0; index < count; ++index)
        {
            const auto& a = ground.corners[index];
            const auto& b = ground.corners[(index + 1) % count];
            const auto& c = ground.corners[(index + 2) % count];
            check(dot(cross(b - a, c - b), up) > 0.f);
            check(std::abs(dot(b - a, up)) < 1.e-3f);
        }
    }

    check((int) ids.size() == sample().grounds.size());
};

auto tBlockers = test("CourtGardens/blockersStandWhereTheirPieceDoes") = []
{
    for (const auto& blocker: sample().blockers)
    {
        const auto* item = sample().findFurnishing(blocker.furnishing);
        check(item != nullptr);
        auto up = courtUp(blocker.gravity);
        auto foot = dot(blocker.centre.position, up) - blocker.size.y * 0.5f;
        check(std::abs(foot - dot(item->placement.position, up)) < 1.e-3f);
    }
};

auto tDoorSwing = test("CourtGardens/doorSwingsAboutItsHinge") = []
{
    for (const auto& door: sample().doors)
    {
        auto side = door.hingeSide == DoorHinge::Left ? 1.f : -1.f;
        auto freeEdge = Vec3 {side * door.leafSize.x, 1.f, 0.f};
        auto onHinge = Vec3 {0.f, 1.f, 0.f};

        auto shut = door.leafPlacement(0.f);
        auto open = door.leafPlacement(halfPi);

        check(nearlyEqual(shut, door.hinge));
        check(distance(shut.pointToWorld(onHinge), open.pointToWorld(onHinge))
              < 1.e-4f);
        check(std::abs(
                  distance(shut.pointToWorld(freeEdge), open.pointToWorld(freeEdge))
                  - door.leafSize.x * std::sqrt(2.f))
              < 1.e-3f);

        // Opened, the free edge has gone through the wall and not come out of it.
        auto swung = open.pointToWorld(freeEdge) - open.pointToWorld(onHinge);
        check(std::abs(dot(swung, door.hinge.forward) - door.leafSize.x) < 1.e-3f);
    }
};

auto tDoorFits = test("CourtGardens/shutLeavesFillTheirSurround") = []
{
    for (const auto& door: sample().doors)
        for (const auto& vertex: door.leaf.vertices)
        {
            auto along =
                vertex.position.x * (door.hingeSide == DoorHinge::Left ? 1.f : -1.f);

            // The hinge barrels stand a finger's width past the edge.
            check(along > -0.02f && along < door.leafSize.x + 1.e-3f);
            check(vertex.position.y > 0.f
                  && vertex.position.y < door.leafSize.y + 1.e-3f);
        }
};
} // namespace CourtGardensTests
