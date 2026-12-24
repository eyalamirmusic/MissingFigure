#include <Core/MeshShapes.h>

#include <NanoTest/NanoTest.h>

#include <cmath>
#include <map>
#include <tuple>

using namespace nano;
using namespace MissingFigure;

namespace MeshChecks
{
using PointKey = std::tuple<long, long, long>;

PointKey keyOf(const Vec3& point)
{
    constexpr auto scale = 1.e4f;
    return {std::lround(point.x * scale),
            std::lround(point.y * scale),
            std::lround(point.z * scale)};
}

// Every edge is shared by exactly two triangles, running opposite ways.
bool isClosed(const MeshData& mesh)
{
    auto edges = std::map<std::pair<PointKey, PointKey>, int> {};

    for (auto index = 0; index < mesh.indices.size(); index += 3)
        for (auto corner = 0; corner < 3; ++corner)
        {
            auto from = mesh.indices[index + corner];
            auto to = mesh.indices[index + (corner + 1) % 3];
            ++edges[{keyOf(mesh.vertices[(int) from].position),
                     keyOf(mesh.vertices[(int) to].position)}];
        }

    for (const auto& [edge, count]: edges)
    {
        auto opposite = edges.find({edge.second, edge.first});

        if (count != 1 || opposite == edges.end() || opposite->second != 1)
            return false;
    }

    return !edges.empty();
}

float volumeOf(const MeshData& mesh)
{
    auto sum = 0.f;

    for (auto index = 0; index < mesh.indices.size(); index += 3)
    {
        const auto& a = mesh.vertices[(int) mesh.indices[index]].position;
        const auto& b = mesh.vertices[(int) mesh.indices[index + 1]].position;
        const auto& c = mesh.vertices[(int) mesh.indices[index + 2]].position;
        sum += dot(a, cross(b, c)) / 6.f;
    }

    return sum;
}

// With a closed mesh of positive volume, agreeing with the winding is outward.
bool normalsFollowWinding(const MeshData& mesh)
{
    for (auto index = 0; index < mesh.indices.size(); index += 3)
    {
        const auto& a = mesh.vertices[(int) mesh.indices[index]];
        const auto& b = mesh.vertices[(int) mesh.indices[index + 1]];
        const auto& c = mesh.vertices[(int) mesh.indices[index + 2]];
        auto face =
            normalize(cross(b.position - a.position, c.position - a.position));

        for (const auto* vertex: {&a, &b, &c})
            if (dot(face, vertex->normal) < 0.7f)
                return false;
    }

    return true;
}

bool marksAreUnitTangents(const MeshData& mesh)
{
    for (const auto& vertex: mesh.vertices)
        if (std::abs(length(vertex.markDirection) - 1.f) > 1.e-3f
            || std::abs(length(vertex.normal) - 1.f) > 1.e-3f)
            return false;

    return true;
}

void checkSolid(const MeshData& mesh, float expectedVolume, float allowed = 0.01f)
{
    check(isClosed(mesh));
    check(normalsFollowWinding(mesh));
    check(marksAreUnitTangents(mesh));
    check(std::abs(volumeOf(mesh) - expectedVolume) <= expectedVolume * allowed);
}

Frame askew()
{
    return Frame::fromUpAndForward(
        {1.f, 2.f, -3.f}, {1.f, 0.3f, 0.1f}, {0.f, 1.f, 0.4f});
}
} // namespace MeshChecks

auto tStairSoffit = test("Stair/soffitFlightIsClosedAndFacesOutward") = []
{
    auto stair = StairFlight {};
    auto mesh = MeshData {};
    addStairFlight(mesh, {}, stair, {});

    auto slope = std::sqrt(stair.run * stair.run + stair.rise * stair.rise);
    auto drop = stair.thickness * slope / stair.run;
    auto steps = (float) stair.stepCount * stair.run * stair.rise * 0.5f;

    MeshChecks::checkSolid(mesh, stair.width * (steps + drop * stair.totalRun()));
};

auto tStairSolid = test("Stair/solidFlightIsClosedAndFacesOutward") = []
{
    auto stair = StairFlight {};
    stair.underside = StairUnderside::Solid;

    auto mesh = MeshData {};
    addStairFlight(mesh, {}, stair, {});

    auto count = (float) stair.stepCount;
    auto section = stair.run * stair.rise * count * (count + 1.f) * 0.5f;

    MeshChecks::checkSolid(mesh, stair.width * section);
};

auto tStairAskew = test("Stair/flightIsTheSameInAnyFrame") = []
{
    auto stair = StairFlight {};
    auto level = MeshData {};
    auto built = MeshData {};
    auto placed = MeshData {};

    addStairFlight(level, {}, stair, {});
    addStairFlight(built, MeshChecks::askew(), stair, {});
    placed.append(level, MeshChecks::askew());

    check(built.indices == placed.indices);

    for (auto index = 0; index < built.vertices.size(); ++index)
    {
        const auto& a = built.vertices[index];
        const auto& b = placed.vertices[index];
        check(nearlyEqual(a.position, b.position, 1.e-4f));
        check(nearlyEqual(a.normal, b.normal, 1.e-4f));
        check(nearlyEqual(a.markDirection, b.markDirection, 1.e-4f));
        check(nearlyEqual(a.surface, b.surface, 1.e-4f));
    }
};

auto tStairTreads = test("Stair/treadsRiseByRunAndRise") = []
{
    auto stair = StairFlight {};
    auto mesh = MeshData {};
    addStairFlight(mesh, {}, stair, {});

    for (auto step = 0; step < stair.stepCount; ++step)
    {
        auto top = stair.topOfStep(step);
        auto corners = 0;

        for (const auto& vertex: mesh.vertices)
            if (vertex.normal.y > 0.99f
                && std::abs(vertex.position.y - top.y) < 1.e-4f
                && std::abs(std::abs(vertex.position.z - top.z) - stair.run * 0.5f)
                       < 1.e-4f)
                ++corners;

        check(corners == 4);
    }
};

auto tBox = test("MeshShapes/boxIsClosedAndFacesOutward") = []
{
    auto mesh = MeshData {};
    addBox(mesh, {}, {1.f, 2.f, 3.f}, {});
    MeshChecks::checkSolid(mesh, 6.f);
};

auto tQuad = test("MeshShapes/quadFacesItsFramesUp") = []
{
    auto mesh = MeshData {};
    auto frame = MeshChecks::askew();
    addQuad(mesh, frame, 2.f, 1.f, {});

    check(mesh.triangleCount() == 2);
    check(MeshChecks::normalsFollowWinding(mesh));
    check(nearlyEqual(mesh.vertices[0].normal, frame.up, 1.e-4f));
};

auto tArch = test("MeshShapes/archedWallIsClosedAndFacesOutward") = []
{
    auto wall = ArchedWall {};
    auto mesh = MeshData {};
    addArchedWall(mesh, {}, wall, {});

    auto radius = wall.openingWidth * 0.5f;
    auto opening =
        wall.openingWidth * wall.springHeight + pi * radius * radius * 0.5f;

    MeshChecks::checkSolid(mesh, wall.depth * (wall.width * wall.height - opening));
};

auto tCylinder = test("MeshShapes/cylinderIsClosedAndFacesOutward") = []
{
    auto mesh = MeshData {};
    addCylinder(mesh, {}, 0.5f, 2.f, 48, {});
    MeshChecks::checkSolid(mesh, pi * 0.25f * 2.f);
};

auto tTube = test("MeshShapes/bentTubeIsClosedAndFacesOutward") = []
{
    auto points = Vector<Vec3> {
        {0.f, 0.f, 0.f}, {0.f, 1.f, 0.f}, {0.5f, 1.8f, 0.f}, {1.f, 2.f, 0.8f}};
    auto mesh = MeshData {};
    addTube(mesh, points, 0.05f, 16, {});

    check(MeshChecks::isClosed(mesh));
    check(MeshChecks::normalsFollowWinding(mesh));
    check(MeshChecks::marksAreUnitTangents(mesh));
    check(MeshChecks::volumeOf(mesh) > 0.f);
};

auto tMeshStyle = test("MeshShapes/styleReachesEveryVertex") = []
{
    auto mesh = MeshData {};
    addBox(mesh,
           {},
           {1.f, 1.f, 1.f},
           {.tone = 0.25f, .medium = Medium::Cloth, .objectId = 9});

    for (const auto& vertex: mesh.vertices)
    {
        check(vertex.tone == 0.25f);
        check(vertex.mediumId == (std::uint32_t) Medium::Cloth);
        check(vertex.objectId == 9);
    }
};
