#include <DeskPlace/DeskSite.h>
#include <Game/Crossing.h>

#include <NanoTest/NanoTest.h>

#include <cmath>
#include <cstdio>

using namespace nano;
using namespace MissingFigure;

namespace HousingChecks
{
struct Housed
{
    const PlaceCrossing& crossing;
    Vestibule::End end;
    Frame at;
    const DeskSite::Door& door;
    const CameraObstacle& housing;
};

Vector<Housed> housedDoors()
{
    const auto& site = deskSite();
    auto outside = site.courtDoor.frame;
    outside.forward = -outside.forward;

    return {{placeCrossing("book-landing"),
             Vestibule::End::Far,
             Vestibule::fromFarDoor(outside, 0.f),
             site.courtDoor,
             site.housings[0]},
            {placeCrossing("margin-shore"),
             Vestibule::End::Near,
             site.marginDoor.frame,
             site.marginDoor,
             site.housings[1]}};
}

bool isWalkable(const SurfacePatch& patch, const Vec2& position)
{
    if (!patch.isInside(position, 0.f))
        return false;

    for (auto blocker = 0; blocker < patch.blockerCount(); ++blocker)
    {
        auto first = patch.firstEdge(blocker);
        auto isBlocked = true;

        for (auto edge = first; edge < first + patch.edgeCount(blocker); ++edge)
            isBlocked = isBlocked
                        && dot(position - patch.edges[edge].from,
                               patch.edges[edge].outward)
                               >= 0.f;

        if (isBlocked)
            return false;
    }

    return true;
}

// Nothing solid between a place just outside the door and one just inside it.
bool isOpen(const MeshData& mesh, const Frame& door)
{
    auto from = door.pointAlong(0.1f, 1.f, -0.3f);
    auto way = door.forward * 0.5f;

    for (auto index = 0; index + 2 < mesh.indices.size(); index += 3)
    {
        const auto& a = mesh.vertices[(int) mesh.indices[index]].position;
        auto one = mesh.vertices[(int) mesh.indices[index + 1]].position - a;
        auto other = mesh.vertices[(int) mesh.indices[index + 2]].position - a;
        auto across = cross(way, other);
        auto scale = dot(one, across);

        if (std::abs(scale) < 1.e-9f)
            continue;

        auto u = dot(from - a, across) / scale;
        auto turned = cross(from - a, one);
        auto v = dot(way, turned) / scale;
        auto along = dot(other, turned) / scale;

        if (u >= 0.f && v >= 0.f && u + v <= 1.f && along >= 0.f && along <= 1.f)
            return false;
    }

    return true;
}
} // namespace HousingChecks

using namespace HousingChecks;

auto tHousingEncloses = test("DeskPlace/housingsEncloseThePassages") = []
{
    for (const auto& housed: housedDoors())
    {
        auto half = housed.housing.size * 0.5f;
        auto most = Vec3 {-100.f, -100.f, -100.f};

        for (const auto& vertex: housed.crossing.vestibule.mesh().vertices)
        {
            auto world = housed.at.pointToWorld(vertex.position);
            auto local = housed.housing.centre.pointToLocal(world);
            most.x = std::max(most.x, std::abs(local.x) - half.x);
            most.y = std::max(most.y, std::abs(local.y) - half.y);
            most.z = std::max(most.z, std::abs(local.z) - half.z);
        }

        std::printf("  %s: outside by %.3f %.3f %.3f\n",
                    housed.crossing.path.c_str(),
                    most.x,
                    most.y,
                    most.z);
        check(most.x < 0.f);
        check(most.y < 0.f);
        check(most.z < 0.f);
    }
};

auto tHousingDoor = test("DeskPlace/housingsHaveADoorThatOpens") = []
{
    for (const auto& housed: housedDoors())
    {
        auto mesh = deskSite().staticMesh;
        auto ground = deskSite().network;
        check(!isOpen(mesh, housed.door.frame));

        housed.crossing.vestibule.cutOut(mesh, housed.at);
        check(isOpen(mesh, housed.door.frame));
        check(housed.crossing.vestibule.addGround(
            ground, housed.end, housed.at, housed.door.patch));
    }
};

auto tHousingGround = test("DeskPlace/noGroundInsideTheHousings") = []
{
    const auto& network = deskSite().network;
    constexpr auto step = 0.1f;
    constexpr auto inset = 0.05f;

    for (const auto& housed: housedDoors())
    {
        const auto& housing = housed.housing;
        auto half = housing.size * 0.5f;

        for (const auto& patch: network.patches())
        {
            auto found = 0;

            for (auto x = inset - half.x; x < half.x - inset; x += step)
                for (auto z = inset - half.z; z < half.z - inset; z += step)
                {
                    auto place = housing.centre.pointAlong(x, 0.f, z);
                    auto onPatch = patch.closestTo(place);
                    auto there = patch.axesAt(onPatch).position;
                    auto local = housing.centre.pointToLocal(there);

                    if (std::abs(local.x - x) < 0.01f
                        && std::abs(local.z + z) < 0.01f
                        && std::abs(local.y) <= half.y + 0.01f
                        && isWalkable(patch, onPatch))
                        ++found;
                }

            if (found > 0)
                std::printf("  %s: %d places on %s\n",
                            housed.crossing.path.c_str(),
                            found,
                            patch.id.c_str());

            check(found == 0);
        }
    }
};
