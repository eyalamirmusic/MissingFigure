#include <Figures/Curves.h>
#include <Relativity/CourtGround.h>
#include <Relativity/CourtObstacles.h>
#include <Relativity/PlayableRelativity.h>
#include <Relativity/RelativityScene.h>

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <limits>

using namespace nano;
using namespace MissingFigure;

namespace BookDoorChecks
{
// Along the door's right, up and forward, in metres.
struct Block
{
    Vec3 low;
    Vec3 high;
};

const Frame& door()
{
    return findCourtExit("exit.book.door")->frame;
}

// Lib/Game's Vestibule with its walls, floor and roof, past the depth of the opening.
Vector<Block> passage()
{
    return {{{-0.85f, -0.15f, 0.3f}, {0.85f, 2.35f, 3.25f}},
            {{-5.05f, -0.15f, 1.55f}, {0.85f, 2.35f, 3.25f}},
            {{-5.05f, -0.15f, 1.55f}, {-3.35f, 2.35f, 4.8f}}};
}

bool isInPassage(const Vec3& point)
{
    auto local = door().pointToLocal(point);

    for (const auto& block: passage())
        if (local.x > block.low.x && local.x < block.high.x && local.y > block.low.y
            && local.y < block.high.y && -local.z > block.low.z
            && -local.z < block.high.z)
            return true;

    return false;
}

bool isInStone(const Vec3& point)
{
    for (const auto& obstacle: courtObstacles())
        if (obstacle.distanceTo(point) <= 0.001f)
            return true;

    return false;
}

struct Seen
{
    float away = std::numeric_limits<float>::infinity();
    int firstIndex = -1;
};

Seen lookAlong(const Vec3& from, const Vec3& direction)
{
    const auto& mesh = relativityScene().staticMesh;
    auto seen = Seen {};

    for (auto index = 0; index < mesh.indices.size(); index += 3)
    {
        const auto& a = mesh.vertices[(int) mesh.indices[index]].position;
        auto ab = mesh.vertices[(int) mesh.indices[index + 1]].position - a;
        auto ac = mesh.vertices[(int) mesh.indices[index + 2]].position - a;
        auto p = cross(direction, ac);
        auto determinant = dot(ab, p);

        if (std::abs(determinant) < 1.e-10f)
            continue;

        auto offset = from - a;
        auto u = dot(offset, p) / determinant;
        auto q = cross(offset, ab);
        auto v = dot(direction, q) / determinant;
        auto away = dot(ac, q) / determinant;

        if (u >= 0.f && v >= 0.f && u + v <= 1.f && away > 0.f && away < seen.away)
            seen = {away, index};
    }

    return seen;
}
} // namespace BookDoorChecks

using namespace BookDoorChecks;

auto tBookDoorEdge = test("Relativity/theBookDoorHasAStraightEdgeAndIsShut") = []
{
    constexpr auto passageHalfWidth = 0.27f;

    const auto& ground = playersGround();
    const auto& last = walkTo("exit.book.door").back();
    auto from = SurfacePoint {ground.find(last.patch), last.position};
    auto wall = door().pointToLocal(ground.axesAt(from).position);

    check(last.patch == "reader.room");
    check(std::abs(wall.x) < 0.01f && std::abs(wall.y) < 0.001f);

    for (auto across: {-passageHalfWidth, 0.f, passageHalfWidth})
    {
        // Facing the door is patch +x.
        auto start =
            SurfacePoint {from.patch, from.position + Vec2 {-0.3f, -across}};
        auto travel = ground.walk(start, {1.f, 0.f}, 3.f);
        auto end = door().pointToLocal(ground.axesAt(travel.end).position);

        check(travel.touchedWall && travel.end.patch == from.patch);
        check(std::abs(end.x - across) < 0.01f);
        check(std::abs(end.z - (1.8f * courtUnit + bodyRadius)) < 0.01f);
    }

    // The leaf stands in the opening.
    auto eye = door().pointAlong(0.3f, 1.2f, -0.5f);
    check(std::abs(lookAlong(eye, door().forward).away - 0.5f) < 0.06f);
};

auto tBookDoorEnclosed = test("Relativity/theBookPassageLiesInSolidStone") = []
{
    constexpr auto steps = 12;
    auto open = 0;

    for (const auto& block: passage())
        for (auto a = 0; a <= steps; ++a)
            for (auto b = 0; b <= steps; ++b)
                for (auto c = 0; c <= steps; ++c)
                {
                    auto share = [&](int step) { return (float) step / steps; };
                    auto point = door().pointAlong(
                        mix(block.low.x, block.high.x, share(a)),
                        mix(block.low.y, block.high.y, share(b)),
                        mix(block.low.z, block.high.z, share(c)));

                    if (isInStone(point))
                        continue;

                    if (open++ == 0)
                    {
                        auto study = point / courtUnit;
                        std::printf("open at %.2f %.2f %.2f\n",
                                    study.x,
                                    study.y,
                                    study.z);
                    }
                }

    check(open == 0);
};

auto tBookDoorClear = test("Relativity/nobodyWalksWhereTheBookPassageGoes") = []
{
    constexpr auto personHeight = 1.7f;
    constexpr auto steps = 10;

    for (const auto& patch: peoplesGround().patches())
    {
        const auto& edges = patch.edges;
        auto isClear = true;

        for (auto across = 0; across <= steps; ++across)
            for (auto along = 0; along <= steps; ++along)
            {
                // Every patch has four edges, all the way round.
                auto share = (float) across / steps;
                auto low = edges[0].pointAt(edges[0].length * share);
                auto high = edges[2].pointAt(edges[2].length * (1.f - share));
                auto axes =
                    patch.axesAt(low + (high - low) * ((float) along / steps));

                for (auto height: {0.f, personHeight * 0.5f, personHeight})
                    isClear &= !isInPassage(axes.position + axes.up * height);
            }

        if (!isClear)
            std::printf("%s runs into the passage\n", patch.id.c_str());

        check(edges.size() >= 4);
        check(isClear);
    }
};

auto tBookDoorSight = test("Relativity/theOpeningViewShowsNothingOfTheBookDoor") = []
{
    constexpr auto columns = 160;
    constexpr auto rows = 90;
    constexpr auto aspect = 16.f / 9.f;

    const auto& scene = relativityScene();
    auto view = courtReferenceView(aspect);
    auto halfHeight = std::tan(view.verticalFov * 0.5f);
    auto shown = 0;

    for (auto name: {"book door", "book door stones", "book house"})
        check(scene.findObject(name) != nullptr);

    for (auto column = 0; column < columns; ++column)
        for (auto row = 0; row < rows; ++row)
        {
            auto x = (((float) column + 0.5f) / columns * 2.f - 1.f) * aspect;
            auto y = ((float) row + 0.5f) / rows * 2.f - 1.f;
            auto way = view.frame.pointAlong(x * halfHeight, y * halfHeight, 1.f)
                       - view.frame.position;
            auto seen = lookAlong(view.frame.position, normalize(way));

            for (auto name: {"book door", "book door stones", "book house"})
            {
                const auto* object = scene.findObject(name);

                if (seen.firstIndex < object->firstIndex
                    || seen.firstIndex >= object->firstIndex + object->indexCount)
                    continue;

                auto study = (view.frame.position + normalize(way) * seen.away)
                             / courtUnit;
                std::printf("%s in sight at %.2f %.2f %.2f\n",
                            name,
                            study.x,
                            study.y,
                            study.z);
                ++shown;
            }
        }

    std::printf("the book door is in %d of %d looks\n", shown, columns * rows);
    check(shown == 0);
};
