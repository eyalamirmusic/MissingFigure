#include <BirdChange/BirdChange.h>

#include <Figures/Figure.h>

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <map>

using namespace nano;
using namespace MissingFigure;

namespace BirdChangeChecks
{
using Clock = std::chrono::steady_clock;

float millisecondsSince(Clock::time_point start)
{
    return std::chrono::duration<float, std::milli>(Clock::now() - start).count();
}

BirdChange& sharedChange()
{
    static auto change = []
    {
        auto start = Clock::now();
        auto made = BirdChange {};
        std::printf("BirdChange: made in %.0f ms, %d vertices, %d triangles\n",
                    millisecondsSince(start),
                    made.data().vertices.size(),
                    made.data().triangleCount());
        return made;
    }();

    return change;
}

// Standing, and in two parts of a stride, with the bird gliding and at both ends of
// its stroke.
Vector<BirdStance> stances()
{
    auto standing = sharedChange().standing();
    auto result = Vector<BirdStance> {standing};
    auto figure = Figure {};
    figure.placeAt({});
    auto frame = Frame {};

    for (auto step = 1; step <= 120; ++step)
    {
        frame.position.z -= 1.4f / 60.f;
        figure.advance(frame, 1.f / 60.f);

        if (step == 100 || step == 116)
        {
            auto stance = standing;
            stance.walk = figure.pose();
            auto beat = step == 100 ? 0.25f : 0.75f;
            stance.bird = birdPoseAt(beat * birdBeatSeconds, 1.f);
            stance.birdFrame = Frame::at({0.2f, 2.f, -0.5f})
                                   .turnedAbout({0.f, 1.f, 0.f}, 0.3f)
                                   .turnedAbout({0.f, 0.f, 1.f}, 0.2f);
            result.add(stance);
        }
    }

    return result;
}

float distanceToTriangle(const Vec3& p, const Vec3& a, const Vec3& b, const Vec3& c)
{
    auto normal = cross(b - a, c - a);
    auto size = lengthSquared(normal);

    if (size > 1.e-16f)
    {
        auto inside = [&](const Vec3& from, const Vec3& to)
        { return dot(cross(to - from, p - from), normal) >= 0.f; };

        if (inside(a, b) && inside(b, c) && inside(c, a))
            return std::abs(dot(p - a, normal)) / std::sqrt(size);
    }

    auto toEdge = [&](const Vec3& from, const Vec3& to)
    {
        auto line = to - from;
        auto size = lengthSquared(line);
        auto along =
            size > 0.f ? std::clamp(dot(p - from, line) / size, 0.f, 1.f) : 0.f;
        return length(p - from - line * along);
    };

    return std::min({toEdge(a, b), toEdge(b, c), toEdge(c, a)});
}

// How far the furthest of some of one mesh's vertices is from another's surface.
float furthestFrom(const MeshData& vertices, int step, const MeshData& other)
{
    auto furthest = 0.f;

    for (auto index = 0; index < vertices.vertices.size(); index += step)
    {
        auto nearest = 1.e9f;

        for (auto side = 0; side < other.indices.size(); side += 3)
        {
            auto corner = [&](int offset) -> const Vec3&
            { return other.vertices[(int) other.indices[side + offset]].position; };
            nearest = std::min(nearest,
                               distanceToTriangle(vertices.vertices[index].position,
                                                  corner(0),
                                                  corner(1),
                                                  corner(2)));
        }

        furthest = std::max(furthest, nearest);
    }

    return furthest;
}

MeshData birdOf(const BirdStance& stance)
{
    auto result = MeshData {};
    result.append(sharedChange().bird().meshAt(stance.bird), stance.birdFrame);
    return result;
}

// What can be wrong with the skin on the way, in shares of its whole area.
struct Faults
{
    // Facing against the skin right round them.
    float flipped = 0.f;

    int withoutArea = 0;

    // Of an edge, against the longer of what it is on the two bodies.
    float mostStretched = 0.f;
};

Faults faultsOf(const MeshData& mesh, const MeshData& person, const MeshData& bird)
{
    auto result = Faults {};
    auto whole = 0.f;

    for (auto index = 0; index < mesh.indices.size(); index += 3)
    {
        auto at = [&](const MeshData& from, int side) -> const Vec3&
        { return from.vertices[(int) from.indices[index + side]].position; };

        auto facing =
            cross(at(mesh, 1) - at(mesh, 0), at(mesh, 2) - at(mesh, 0));
        auto area = length(facing);
        auto normal = Vec3 {};
        whole += area;
        result.withoutArea += area > 0.f ? 0 : 1;

        for (auto side = 0; side < 3; ++side)
        {
            normal += mesh.vertices[(int) mesh.indices[index + side]].normal;
            auto next = (side + 1) % 3;
            auto usual = std::max(distance(at(person, side), at(person, next)),
                                  distance(at(bird, side), at(bird, next)));
            result.mostStretched =
                std::max(result.mostStretched,
                         distance(at(mesh, side), at(mesh, next)) - usual);
        }

        if (dot(facing, normal) < 0.f)
            result.flipped += area;
    }

    result.flipped /= whole;
    return result;
}
} // namespace BirdChangeChecks

auto birdChangeStarts = test("BirdChange/liesOnThePersonAtTheStart") = []
{
    using namespace BirdChangeChecks;
    auto& change = sharedChange();

    for (const auto& stance: stances())
    {
        const auto& mesh = change.update(0.f, stance);
        auto person = MeshData {};
        change.person().deform(stance.walk, person);

        check(furthestFrom(mesh, 17, person) < 1.e-4f);
        check(furthestFrom(person, 3, mesh) < 1.e-4f);
    }
};

auto birdChangeEnds = test("BirdChange/liesOnTheBirdAtTheEnd") = []
{
    using namespace BirdChangeChecks;
    auto& change = sharedChange();

    for (const auto& stance: stances())
    {
        const auto& mesh = change.update(1.f, stance);
        auto bird = birdOf(stance);

        check(furthestFrom(mesh, 17, bird) < 1.e-4f);
        check(furthestFrom(bird, 3, mesh) < 1.e-4f);
    }
};

auto birdChangeTones = test("BirdChange/hasTheInkOfEachBodyAtItsEnd") = []
{
    using namespace BirdChangeChecks;
    auto& change = sharedChange();
    auto stance = change.standing();

    for (const auto& vertex: change.update(0.f, stance).vertices)
        check(vertex.mediumId != (std::uint32_t) Medium::Woodcut
              && vertex.tone > 0.2f);

    for (const auto& vertex: change.update(1.f, stance).vertices)
        check(vertex.mediumId == (std::uint32_t) Medium::Woodcut);
};

auto birdChangeStaysWhole = test("BirdChange/staysOneWholeSkin") = []
{
    using namespace BirdChangeChecks;
    auto& change = sharedChange();

    // Closed by its points, wherever they are: every edge has its other side.
    auto edges = std::map<std::pair<int, int>, int> {};
    const auto& indices = change.data().indices;

    for (auto index = 0; index < indices.size(); index += 3)
        for (auto side = 0; side < 3; ++side)
            ++edges[{change.pointOfVertex((int) indices[index + side]),
                     change.pointOfVertex((int) indices[index + (side + 1) % 3])}];

    check(std::ranges::all_of(
        edges,
        [&](const auto& entry)
        {
            auto [from, to] = entry.first;
            return entry.second == 1 && from != to && edges.contains({to, from});
        }));

    for (const auto& stance: stances())
    {
        auto person = change.update(0.f, stance);
        auto bird = change.update(1.f, stance);

        for (auto stage = 0; stage <= 10; ++stage)
        {
            const auto& mesh = change.update((float) stage * 0.1f, stance);
            auto faults = faultsOf(mesh, person, bird);

            std::printf("BirdChange: %.1f flipped %.3f%%, no area %d, over %.3f m\n",
                        (float) stage * 0.1f,
                        faults.flipped * 100.f,
                        faults.withoutArea,
                        faults.mostStretched);

            check(faults.flipped < 0.005f);
            check(faults.withoutArea == 0);
            check(faults.mostStretched < 0.05f);

            for (const auto& vertex: mesh.vertices)
            {
                check(std::isfinite(lengthSquared(vertex.position)));
                check(std::abs(length(vertex.normal) - 1.f) < 1.e-3f);
                check(std::abs(length(vertex.markDirection) - 1.f) < 1.e-3f);
            }
        }
    }
};

auto birdChangeNothingJumps = test("BirdChange/movesEvenlyWithItsProgress") = []
{
    using namespace BirdChangeChecks;
    auto& change = sharedChange();

    // A jump would be as long in a short step as in a long one.
    auto furthestMove = [&](const BirdStance& stance, int steps)
    {
        auto before = change.update(0.f, stance);
        auto most = 0.f;

        for (auto step = 1; step <= steps; ++step)
        {
            const auto& mesh = change.update((float) step / (float) steps, stance);

            for (auto index = 0; index < mesh.vertices.size(); ++index)
                most = std::max(most,
                                distance(mesh.vertices[index].position,
                                         before.vertices[index].position));

            before = mesh;
        }

        return most;
    };

    for (const auto& stance: stances())
    {
        auto coarse = furthestMove(stance, 100);
        auto fine = furthestMove(stance, 800);
        std::printf("BirdChange: furthest move in 1%% %.1f mm, in 1/8%% %.2f mm\n",
                    coarse * 1000.f,
                    fine * 1000.f);

        // A wing tip has more than two metres to go.
        check(coarse < 0.12f);
        check(fine < coarse * 0.16f);
    }
};

auto birdChangeGoesBack = test("BirdChange/goesBackThroughTheSameMeshes") = []
{
    using namespace BirdChangeChecks;
    auto& change = sharedChange();
    auto stance = stances().back();
    auto going = change.update(0.4f, stance);
    change.update(0.9f, stance);
    const auto& back = change.update(0.4f, stance);

    for (auto index = 0; index < back.vertices.size(); ++index)
    {
        check(back.vertices[index].position == going.vertices[index].position);
        check(back.vertices[index].tone == going.vertices[index].tone);
    }
};

auto birdChangeCost = test("BirdChange/reportsWhatAnUpdateTakes") = []
{
    using namespace BirdChangeChecks;
    auto& change = sharedChange();
    auto stance = change.standing();
    constexpr auto count = 200;
    auto start = Clock::now();

    for (auto step = 0; step < count; ++step)
        change.update((float) step / (float) count, stance);

    auto each = millisecondsSince(start) / (float) count;
    std::printf("BirdChange: an update takes %.2f ms\n", each);
    check(each < 20.f);
};
