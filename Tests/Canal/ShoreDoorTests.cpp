#include <Canal/CanalPlan.h>
#include <Canal/PlayableCanal.h>
#include <Game/Vestibule.h>
#include <Traversal/Walker.h>

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <cmath>
#include <string>

using namespace nano;
using namespace MissingFigure;

namespace ShoreDoorChecks
{
using End = Vestibule::End;

Vestibule passageWith(End end)
{
    auto shore = VestibuleDoor {.name = "shore"};
    auto other = VestibuleDoor {.name = "elsewhere"};
    return end == End::Near ? Vestibule {shore, other} : Vestibule {other, shore};
}

Frame placeOf(End end)
{
    auto door = canalLayout().shoreDoor;

    if (end == End::Near)
        return door;

    return Vestibule::fromFarDoor({door.position, door.up, -door.forward}, 0.f);
}

// The first stop walked to that is not reached, or none.
int firstMissed(Walker& walker, const Vector<Vec3>& stops)
{
    constexpr auto seconds = 1.f / 60.f;

    for (auto index = 0; index < stops.size(); ++index)
    {
        auto isThere = false;

        for (auto step = 0; step < 900 && !isThere; ++step)
        {
            auto wish = stops[index] - walker.frame().position;
            isThere = length(wish) < 0.04f;

            if (!isThere)
                walker.advance(normalize(wish), 1.2f, seconds);
        }

        if (!isThere)
            return index;
    }

    return -1;
}

bool isCrossedBy(const Vec3& a,
                 const Vec3& b,
                 const Vec3& c,
                 const Vec3& from,
                 const Vec3& way)
{
    auto toB = b - a;
    auto toC = c - a;
    auto across = cross(way, toC);
    auto size = dot(toB, across);

    if (std::abs(size) < 1.e-9f)
        return false;

    auto start = from - a;
    auto alongB = dot(start, across) / size;
    auto turned = cross(start, toB);
    auto alongC = dot(way, turned) / size;
    auto along = dot(toC, turned) / size;
    return alongB >= 0.f && alongC >= 0.f && alongB + alongC <= 1.f && along >= 0.f
           && along <= 1.f;
}

// Surfaces met on lines straight through the doorway, from outside to well within.
int surfacesInTheWay(const MeshData& mesh)
{
    const auto& door = canalLayout().shoreDoor;
    auto way = door.forward * 1.6f;
    auto count = 0;

    for (auto x: {-0.51f, -0.41f, -0.2f, 0.01f, 0.23f, 0.41f, 0.51f})
        for (auto y: {0.02f, 0.29f, 0.9f, 0.95f, 1.5f, 1.88f})
        {
            auto from = door.pointAlong(x, y, -0.3f);

            for (auto index = 0; index < mesh.indices.size(); index += 3)
            {
                auto corner = [&](int next)
                {
                    return mesh.vertices[(int) mesh.indices[index + next]].position;
                };

                if (isCrossedBy(corner(0), corner(1), corner(2), from, way))
                    ++count;
            }
        }

    return count;
}
} // namespace ShoreDoorChecks

auto tShoreEdge = test("Canal/theShoreDoorIsWalkedUpToFromTheTowpath") = []
{
    const auto& door = canalLayout().shoreDoor;
    const auto network = canalNetwork(false);
    auto walker = Walker {network};
    check(walker.placeNear(canalLayout().findAnchor("door.relativity")->frame));

    // The floor ends straight across the door, 0.22 m before its face.
    auto edge = door.pointAlong(0.f, 0.f, -0.22f);
    check(ShoreDoorChecks::firstMissed(walker, {edge}) == -1);
    check(walker.patchId() == "towpath.west");

    for (auto step = 0; step < 60; ++step)
        walker.advance(door.forward, 1.2f, 1.f / 60.f);

    check(distance(walker.frame().position, edge) < 0.06f);

    const auto* anchor = canalLayout().findAnchor("margin.desk");
    check(distance(anchor->frame.position, door.pointAlong(0.f, 0.f, -0.92f))
          < 0.001f);
};

auto tShorePassage = test("Canal/aPassageOpensTheShoreDoorAndJoinsItsFloor") = []
{
    using namespace ShoreDoorChecks;

    const auto& door = canalLayout().shoreDoor;
    check(surfacesInTheWay(canalLayout().stone) > 0);

    for (auto end: {End::Near, End::Far})
    {
        auto passage = passageWith(end);
        auto place = placeOf(end);

        auto stone = canalLayout().stone;
        passage.cutOut(stone, place);
        stone.append(passage.mesh(), place);
        check(surfacesInTheWay(stone) == 0);

        for (auto spanBuilt: {false, true})
        {
            auto network = canalNetwork(spanBuilt);
            check(passage.addGround(network, end, place, "towpath.west"));

            auto walker = Walker {network};
            check(walker.placeNear(canalLayout().findAnchor("margin.desk")->frame));

            auto inside = Vector<Vec3> {door.pointAlong(0.f, 0.f, 0.8f),
                                        door.pointAlong(0.f, 0.f, 2.4f),
                                        door.pointAlong(-1.9f, 0.f, 2.4f)};
            check(firstMissed(walker, inside) == -1);
            check(passage.isAt(end, walker.patchId()));

            auto back = Vector<Vec3> {inside[1],
                                      inside[0],
                                      door.pointAlong(0.f, 0.f, -1.5f)};
            check(firstMissed(walker, back) == -1);
            check(walker.patchId() == "towpath.west");

            auto obstacles = canalObstacles(spanBuilt);
            passage.cutOut(obstacles, place);
            passage.addObstacles(obstacles, place);

            for (auto onward = -0.5f; onward < 2.4f; onward += 0.05f)
                for (const auto& obstacle: obstacles)
                    check(obstacle.distanceTo(door.pointAlong(0.f, 1.4f, onward))
                          > 0.4f);
        }
    }
};

auto tShoreHidden = test("Canal/thePassageIsHiddenInTheLeanTo") = []
{
    using namespace CanalPlan;

    for (auto end: {Vestibule::End::Near, Vestibule::End::Far})
    {
        auto mesh = ShoreDoorChecks::passageWith(end).mesh();
        auto place = ShoreDoorChecks::placeOf(end);

        for (const auto& vertex: mesh.vertices)
        {
            auto point = place.pointToWorld(vertex.position);
            auto depth = -point.z;
            check(point.x > leanTo.from && point.x < sheetFace + 0.001f);
            check(depth > leanToDepth.from && depth < leanToDepth.to);
            check(point.y < leanToLow);
        }
    }
};
