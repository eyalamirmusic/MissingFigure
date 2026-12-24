#include <Lizard/LizardMesh.h>
#include <Lizard/LizardPuff.h>
#include <Lizard/TileOutline.h>

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <new>
#include <utility>

using namespace nano;
using namespace MissingFigure;

namespace LizardChecks
{
std::atomic<int> allocationCount {0};

struct Walk
{
    LizardSurface surface() const
    {
        return [this](const Vec2& offset)
        { return LizardGround {body.pointAlong(offset.x, 0.f, offset.y), body.up}; };
    }

    void step(float distance, float turn, float seconds)
    {
        if (turn == 0.f)
            body.position += body.forward * distance;
        else
        {
            auto radius = distance / turn;
            auto left = -body.right();
            body.position += left * (radius * (1.f - std::cos(turn)))
                             + body.forward * (radius * std::sin(turn));
            body = body.turnedAbout(body.up, turn);
        }

        gait.advance(surface(), {distance, turn, seconds});
    }

    Frame body;
    LizardGait gait {surface()};
};

Vec2 fromAbove(const MeshVertex& vertex)
{
    return {vertex.position.x, -vertex.position.z};
}

Vector<Vec2> contourOf(const LizardMesh& lizard)
{
    auto result = Vector<Vec2> {};

    for (auto index: lizard.contour())
        result.add(fromAbove(lizard.data().vertices[index]));

    return result;
}

float areaOf(const Vec2& a, const Vec2& b, const Vec2& c)
{
    return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
}

// A raised leg may pass over the flank in the view from above, as it does in life;
// only edges that meet there are a crossing.
int crossingsIn(const LizardMesh& lizard)
{
    constexpr auto meetingGap = 0.02f;

    auto loop = contourOf(lizard);
    auto count = loop.size();

    auto heightAt = [&](int index)
    {
        auto contour = lizard.contour();
        return lizard.data()
            .vertices[contour[(std::size_t) (index % count)]]
            .position.y;
    };

    auto crossings = 0;

    for (auto first = 0; first < count; ++first)
        for (auto second = first + 2; second < count; ++second)
        {
            if (first == 0 && second == count - 1)
                continue;

            const auto& a = loop[first];
            const auto& b = loop[(first + 1) % count];
            const auto& c = loop[second];
            const auto& d = loop[(second + 1) % count];

            // Pieces of one straight edge only seem to cross, by rounding.
            auto areOpposite = [](float one, float other)
            {
                return std::min(one, other) < -1.e-7f
                       && std::max(one, other) > 1.e-7f;
            };

            if (areOpposite(areaOf(a, b, c), areaOf(a, b, d))
                && areOpposite(areaOf(c, d, a), areaOf(c, d, b)))
            {
                auto gap = std::abs(heightAt(first) + heightAt(first + 1)
                                    - heightAt(second) - heightAt(second + 1))
                           * 0.5f;

                if (gap > meetingGap)
                    continue;

                if (crossings < 3)
                    std::printf("  crossing %d/%d at %.3f %.3f, %.3f apart\n",
                                first,
                                second,
                                a.x,
                                a.y,
                                gap);

                ++crossings;
            }
        }

    return crossings;
}

float distanceToOutline(const Vec2& point)
{
    auto nearest = 1.e9f;

    for (auto corner = 0; corner < tileCornerCount; ++corner)
    {
        auto start = tileOutline()[corner];
        auto edge = tileOutline()[(corner + 1) % tileCornerCount] - start;
        auto along =
            std::clamp(dot(point - start, edge) / lengthSquared(edge), 0.f, 1.f);
        nearest = std::min(nearest, distance(point, start + edge * along));
    }

    return nearest;
}

int degenerateIn(const MeshData& mesh)
{
    auto result = 0;

    for (auto index = 0; index < mesh.indices.size(); index += 3)
    {
        auto a = mesh.vertices[(int) mesh.indices[index]].position;
        auto b = mesh.vertices[(int) mesh.indices[index + 1]].position;
        auto c = mesh.vertices[(int) mesh.indices[index + 2]].position;

        if (length(cross(b - a, c - a)) < 1.e-7f)
        {
            if (result++ < 3)
                std::printf("  thin triangle %d at %.3f %.3f %.3f\n",
                            index / 3,
                            a.x,
                            a.y,
                            a.z);
        }
    }

    return result;
}

bool isSame(const MeshData& a, const MeshData& b, float allowed)
{
    for (auto index = 0; index < a.vertices.size(); ++index)
    {
        const auto& first = a.vertices[index];
        const auto& second = b.vertices[index];

        if (!nearlyEqual(first.position, second.position, allowed)
            || !nearlyEqual(first.normal, second.normal, allowed * 20.f)
            || std::abs(first.tone - second.tone) > allowed)
            return false;
    }

    return a.vertices.size() == b.vertices.size();
}

LizardPose poseOf(const LizardEmergence& emergence)
{
    return {.emergence = emergence};
}

int foldedIn(const LizardMesh& lizard)
{
    const auto& mesh = lizard.data();
    auto result = 0;

    for (auto index = 0; index < mesh.indices.size() / 2; index += 3)
    {
        auto corner = [&](int offset)
        { return fromAbove(mesh.vertices[(int) mesh.indices[index + offset]]); };

        if (areaOf(corner(0), corner(1), corner(2)) <= 0.f)
        {
            if (result++ < 5)
                std::printf("  folded at %.3f %.3f\n", corner(0).x, corner(0).y);
        }
    }

    return result;
}
} // namespace LizardChecks

void* operator new(std::size_t size)
{
    ++LizardChecks::allocationCount;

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

auto tLizardFlat = test("Lizard/flatStateIsTheTileOutline") = []
{
    auto walk = LizardChecks::Walk {};
    auto lizard = LizardMesh {};
    lizard.update(walk.surface(),
                  walk.gait,
                  LizardChecks::poseOf(LizardEmergence::uniform(0.f)));

    auto contour = LizardChecks::contourOf(lizard);

    for (const auto& point: contour)
        check(LizardChecks::distanceToOutline(point) < 1.e-4f);

    for (const auto& corner: tileOutline())
        check(std::any_of(contour.begin(),
                          contour.end(),
                          [&](const Vec2& point)
                          { return distance(point, corner) < 1.e-4f; }));

    auto area = 0.f;

    for (auto index = 0; index < contour.size(); ++index)
        area += 0.5f
                * LizardChecks::areaOf(
                    {}, contour[index], contour[(index + 1) % contour.size()]);

    check(std::abs(area - 2.598076f) < 1.e-3f);
    check(LizardChecks::foldedIn(lizard) == 0);

    for (const auto& vertex: lizard.data().vertices)
        check(vertex.position.y > 0.f && vertex.position.y < 0.005f);
};

auto tLizardSolid = test("Lizard/solidIsClosedWithNormalsOutward") = []
{
    auto walk = LizardChecks::Walk {};
    auto lizard = LizardMesh {};
    const auto& mesh = lizard.update(walk.surface(), walk.gait, {});
    std::printf(
        "  %d triangles, %d vertices\n", mesh.triangleCount(), mesh.vertices.size());

    auto edges = std::map<std::pair<std::uint32_t, std::uint32_t>, int> {};
    auto volume = 0.f;
    auto agreeing = 0;

    for (auto index = 0; index < mesh.indices.size(); index += 3)
    {
        auto corners = Array<MeshVertex, 3> {};

        for (auto corner = 0; corner < 3; ++corner)
        {
            corners[corner] = mesh.vertices[(int) mesh.indices[index + corner]];
            ++edges[{mesh.indices[index + corner],
                     mesh.indices[index + (corner + 1) % 3]}];
        }

        auto facing = cross(corners[1].position - corners[0].position,
                            corners[2].position - corners[0].position);
        volume += dot(corners[0].position, facing) / 6.f;

        auto normal = corners[0].normal + corners[1].normal + corners[2].normal;
        agreeing += dot(facing, normal) > 0.f ? 1 : 0;
    }

    for (const auto& [edge, count]: edges)
    {
        check(count == 1);
        check(edges.contains({edge.second, edge.first}));
    }

    check(volume > 0.08f);
    check(agreeing == mesh.triangleCount());

    for (const auto& vertex: mesh.vertices)
    {
        check(std::abs(length(vertex.normal) - 1.f) < 1.e-3f);
        check(std::abs(length(vertex.markDirection) - 1.f) < 1.e-3f);
        check(std::abs(dot(vertex.normal, vertex.markDirection)) < 1.e-3f);
        check(vertex.position.y > 0.f);
    }
};

auto tLizardStages = test("Lizard/everyStageIsCleanAndKeepsItsTopology") = []
{
    auto walk = LizardChecks::Walk {};
    auto lizard = LizardMesh {};
    auto indices = lizard.data().indices;
    auto count = lizard.data().vertices.size();

    using Maker = LizardEmergence (*)(float);

    for (auto maker: {Maker {&LizardEmergence::uniform},
                      Maker {&LizardEmergence::risingHeadFirst},
                      Maker {&LizardEmergence::sinkingHeadFirst}})
        for (auto step = 0; step <= 20; ++step)
        {
            const auto& mesh =
                lizard.update(walk.surface(),
                              walk.gait,
                              LizardChecks::poseOf(maker((float) step / 20.f)));
            check(mesh.indices == indices);
            check(mesh.vertices.size() == count);

            auto thin = LizardChecks::degenerateIn(mesh);
            auto crossings = LizardChecks::crossingsIn(lizard);

            if (thin + crossings > 0)
                std::printf(
                    "  step %d: %d thin, %d crossings\n", step, thin, crossings);

            check(thin == 0);
            check(crossings == 0);
        }
};

auto tLizardPartial = test("Lizard/forefeetAreSolidWhileTheTailIsInThePage") = []
{
    auto walk = LizardChecks::Walk {};
    auto lizard = LizardMesh {};
    auto emergence = LizardEmergence::risingHeadFirst(0.58f);

    check(emergence.at(0.f) == 1.f);
    check(emergence.limb(LizardLimb::LeftFore) == 1.f);
    check(emergence.at(1.f) == 0.f);

    lizard.update(walk.surface(), walk.gait, LizardChecks::poseOf(emergence));

    auto highest = 0.f;
    auto tailHeight = 0.f;

    for (const auto& vertex: lizard.data().vertices)
    {
        highest = std::max(highest, vertex.position.y);

        if (vertex.position.x > 0.95f && vertex.position.z > 0.f)
            tailHeight = std::max(tailHeight, vertex.position.y);
    }

    check(highest > 0.3f);
    check(tailHeight < 0.006f);
};

auto tLizardLeavesTile = test("Lizard/tailStaysOnItsTileAsTheBodyMovesOff") = []
{
    auto walk = LizardChecks::Walk {};
    auto page =
        LizardSurface {[](const Vec2& offset)
                       { return LizardGround {{offset.x, 0.f, -offset.y}}; }};
    auto lizard = LizardMesh {};
    walk.step(0.2f, 0.f, 0.1f);

    auto pose = LizardChecks::poseOf(LizardEmergence::risingHeadFirst(0.45f));
    pose.page = &page;
    lizard.update(walk.surface(), walk.gait, pose);

    auto tip = tileOutline()[50];
    auto contour = LizardChecks::contourOf(lizard);
    check(std::any_of(contour.begin(),
                      contour.end(),
                      [&](const Vec2& point)
                      { return distance(point, tip) < 1.e-4f; }));
    check(LizardChecks::crossingsIn(lizard) == 0);
};

auto tLizardTrailing = test("Lizard/trailingTailStaysWhole") = []
{
    auto walk = LizardChecks::Walk {};
    auto lizard = LizardMesh {};

    for (auto swing: {radians(38.f), radians(75.f)})
        for (auto out: {0.f, 0.22f, 0.4f, 0.6f, 0.8f})
            for (auto step = 0; step <= 5; ++step)
            {
                auto trailing = (float) step / 5.f;
                auto pose =
                    LizardChecks::poseOf(LizardEmergence::risingHeadFirst(out));
                pose.tailSwing = swing * trailing;
                pose.tailSize = 1.f - 0.5f * trailing;
                pose.tailEvened = trailing;
                const auto& mesh = lizard.update(walk.surface(), walk.gait, pose);

                check(LizardChecks::degenerateIn(mesh) == 0);
                check(LizardChecks::crossingsIn(lizard) == 0);
                check(out > 0.f || LizardChecks::foldedIn(lizard) == 0);
            }
};

auto tLizardMarks = test("Lizard/marksRunStraightOnTheDrawing") = []
{
    auto walk = LizardChecks::Walk {};
    auto lizard = LizardMesh {};
    const auto& mesh =
        lizard.update(walk.surface(),
                      walk.gait,
                      LizardChecks::poseOf(LizardEmergence::uniform(0.f)));
    auto edges = 0;
    auto unstretched = 0;

    for (auto index = 0; index < mesh.indices.size(); ++index)
    {
        auto next = index % 3 == 2 ? index - 2 : index + 1;
        const auto& from = mesh.vertices[(int) mesh.indices[index]];
        const auto& to = mesh.vertices[(int) mesh.indices[next]];
        auto drawn =
            distance(LizardChecks::fromAbove(from), LizardChecks::fromAbove(to));
        ++edges;
        unstretched +=
            std::abs(distance(from.surface, to.surface) - drawn) < 1.e-3f ? 1 : 0;
    }

    // All but where the legs' marks meet the body's.
    check(unstretched > edges * 9 / 10);
};

auto tLizardReverse = test("Lizard/backingIntoThePageRetracesTheWayOut") = []
{
    auto walk = LizardChecks::Walk {};
    auto lizard = LizardMesh {};
    auto stages = Vector<MeshData> {};

    for (auto step = 0; step <= 20; ++step)
        stages.add(
            lizard.update(walk.surface(),
                          walk.gait,
                          LizardChecks::poseOf(LizardEmergence::risingHeadFirst(
                              (float) step / 20.f))));

    for (auto step = 20; step >= 0; --step)
    {
        lizard.update(walk.surface(),
                      walk.gait,
                      LizardChecks::poseOf(
                          LizardEmergence::risingHeadFirst((float) step / 20.f)));
        check(LizardChecks::isSame(lizard.data(), stages[step], 0.f));
    }
};

auto tLizardPlanted = test("Lizard/plantedFeetDoNotSlide") = []
{
    auto walk = LizardChecks::Walk {};
    auto lizard = LizardMesh {};
    auto before = walk.gait;
    auto plants = 0;

    // The soles, found as the lowest points standing still.
    lizard.update(walk.surface(), walk.gait, {});
    auto previous = lizard.data();

    for (auto step = 0; step < 900; ++step)
    {
        walk.step(0.006f, step > 400 ? 0.004f : 0.f, 1.f / 120.f);
        lizard.update(walk.surface(), walk.gait, {});
        plants += (int) walk.gait.footPlants().size();

        auto lastPlants = walk.gait.footPlants();
        auto down = 0;

        for (auto limb = 0; limb < lizardLimbCount; ++limb)
        {
            auto which = (LizardLimb) limb;
            auto justLanded = std::any_of(lastPlants.begin(),
                                          lastPlants.end(),
                                          [&](const LizardFootPlant& plant)
                                          { return plant.limb == which; });
            down += walk.gait.isPlanted(which) ? 1 : 0;

            if (walk.gait.isPlanted(which) && !justLanded)
                check(walk.gait.foot(which).ground.position
                      == before.foot(which).ground.position);
        }

        check(down >= 2);

        if (step % 50 == 7)
        {
            auto held = 0;

            for (auto index = 0; index < previous.vertices.size(); ++index)
                held += previous.vertices[index].position
                                == lizard.data().vertices[index].position
                            ? 1
                            : 0;

            check(held > 100);
        }

        previous = lizard.data();
        before = walk.gait;
    }

    // Four landings to every stride.
    check(plants >= 20 && plants <= 28);
};

auto tLizardDiagonals = test("Lizard/diagonalFeetLandTogether") = []
{
    auto walk = LizardChecks::Walk {};
    auto pairs = 0;

    for (auto step = 0; step < 400; ++step)
    {
        walk.step(0.01f, 0.f, 0.01f);
        auto plants = walk.gait.footPlants();

        if (plants.size() == 0)
            continue;

        check(plants.size() == 2);
        check((int) plants[0].limb + (int) plants[1].limb == 3);
        ++pairs;
    }

    check(pairs >= 7);
};

auto tLizardSides = test("Lizard/leftStaysLeft") = []
{
    auto walk = LizardChecks::Walk {};
    auto marked = LizardMesh {LizardLook {.hasForkMark = true}};
    auto plain = LizardMesh {};

    for (auto amount: {0.f, 0.5f, 1.f})
    {
        auto pose = LizardChecks::poseOf(LizardEmergence::uniform(amount));
        const auto& mesh = marked.update(walk.surface(), walk.gait, pose);
        const auto& other = plain.update(walk.surface(), walk.gait, pose);
        auto markedCount = 0;

        for (auto index = 0; index < mesh.vertices.size(); ++index)
            if (std::abs(mesh.vertices[index].tone - other.vertices[index].tone)
                > 0.1f)
            {
                ++markedCount;
                check(mesh.vertices[index].position.x < -0.3f);
                check(mesh.vertices[index].position.z < 0.f);
            }

        check(markedCount >= 4);
    }

    auto left = walk.gait.foot(LizardLimb::LeftHind).ground.position;
    auto right = walk.gait.foot(LizardLimb::RightHind).ground.position;
    check(left.x < -0.3f && right.x > 0.3f);
};

auto tLizardRates = test("Lizard/poseIsTheSameAtEveryFrameRate") = []
{
    auto poseAt = [](int rate, float turnPerUnit)
    {
        auto walk = LizardChecks::Walk {};
        auto seconds = 1.f / (float) rate;
        auto distance = 1.1f * seconds;

        for (auto step = 0; step < rate * 3; ++step)
            walk.step(distance, distance * turnPerUnit, seconds);

        auto lizard = LizardMesh {};
        lizard.update(walk.surface(), walk.gait, {});
        return lizard.data();
    };

    for (auto turn: {0.f, 0.5f})
    {
        auto slow = poseAt(30, turn);
        check(LizardChecks::isSame(slow, poseAt(60, turn), 1.e-3f));
        check(LizardChecks::isSame(slow, poseAt(144, turn), 1.e-3f));
    }
};

auto tLizardBacksUp = test("Lizard/walkingBackReturnsToTheSamePose") = []
{
    auto walk = LizardChecks::Walk {};
    auto lizard = LizardMesh {};

    for (auto step = 0; step < 200; ++step)
        walk.step(0.01f, 0.f, 0.01f);

    auto there = lizard.update(walk.surface(), walk.gait, {});

    for (auto step = 0; step < 150; ++step)
        walk.step(0.01f, 0.f, 0.01f);

    for (auto step = 0; step < 150; ++step)
        walk.step(-0.01f, 0.f, 0.01f);

    lizard.update(walk.surface(), walk.gait, {});
    check(LizardChecks::isSame(there, lizard.data(), 1.e-3f));
};

auto tLizardSettles = test("Lizard/standingStillSettlesCompletely") = []
{
    auto walk = LizardChecks::Walk {};
    auto lizard = LizardMesh {};

    for (auto step = 0; step < 77; ++step)
        walk.step(0.01f, 0.f, 0.01f);

    auto settling = 0;

    for (auto step = 0; step < 100; ++step)
    {
        walk.step(0.f, 0.f, 0.01f);
        settling += (int) walk.gait.footPlants().size();
    }

    check(walk.gait.isSettled());
    check(settling == 2);

    for (auto limb = 0; limb < lizardLimbCount; ++limb)
        check(walk.gait.foot((LizardLimb) limb).height == 0.f);

    auto still = lizard.update(walk.surface(), walk.gait, {});
    walk.step(0.f, 0.f, 10.f);
    lizard.update(walk.surface(), walk.gait, {});
    check(LizardChecks::isSame(still, lizard.data(), 0.f));
    check(walk.gait.footPlants().size() == 0);
};

auto tLizardClimbs = test("Lizard/bodyFollowsTheSurfaceOverAnEdge") = []
{
    // Up a slope, over the top and along the level.
    auto ahead = 0.f;
    auto surface = LizardSurface {
        [&](const Vec2& offset)
        {
            auto along = ahead + offset.y;
            auto slope = Vec3 {0.f, 0.6f, -0.8f};
            auto isOnSlope = along < 0.f;
            auto position = (isOnSlope ? slope : Vec3 {0.f, 0.f, -1.f}) * along
                            + Vec3 {offset.x, 0.f, 0.f};
            auto normal = isOnSlope ? Vec3 {0.f, 0.8f, 0.6f} : Vec3 {0.f, 1.f, 0.f};
            return LizardGround {position, normal};
        }};

    ahead = -2.5f;
    auto gait = LizardGait {surface};
    auto lizard = LizardMesh {};

    for (auto step = 0; step < 400; ++step)
    {
        ahead += 0.0125f;
        gait.advance(surface, {.distance = 0.0125f, .seconds = 0.01f});

        if (step % 10 != 0)
            continue;

        const auto& mesh = lizard.update(surface, gait, {});
        check(LizardChecks::degenerateIn(mesh) == 0);

        // Nothing goes far into the ground, even at the edge.
        for (const auto& vertex: mesh.vertices)
        {
            const auto& at = vertex.position;
            auto depth = std::max(at.y, dot(at, Vec3 {0.f, 0.8f, 0.6f}));
            check(depth > -0.05f);
        }
    }
};

auto tLizardNoAllocation = test("Lizard/updatesAllocateNothing") = []
{
    auto walk = LizardChecks::Walk {};
    auto lizard = LizardMesh {};
    auto puff = LizardPuff {};
    auto surface = walk.surface();
    constexpr auto frames = 600;

    auto before = LizardChecks::allocationCount.load();
    auto start = std::chrono::steady_clock::now();
    auto middle = start;

    for (auto frame = 0; frame < frames * 2; ++frame)
    {
        if (frame == frames)
            middle = std::chrono::steady_clock::now();

        auto progress = frame < frames ? (float) frame / (float) frames : 1.f;
        walk.body.position += walk.body.forward * 0.01f;
        walk.gait.advance(surface, {.distance = 0.01f, .seconds = 0.01f});
        lizard.update(
            surface,
            walk.gait,
            LizardChecks::poseOf(LizardEmergence::risingHeadFirst(progress)));
        puff.update(lizard.snout(), progress * LizardPuff::duration);
    }

    auto end = std::chrono::steady_clock::now();
    check(LizardChecks::allocationCount.load() == before);

    auto milliseconds = [](auto duration)
    { return std::chrono::duration<double, std::milli>(duration).count() / frames; };

    std::printf("  %.3f ms emerging, %.3f ms solid\n",
                milliseconds(middle - start),
                milliseconds(end - middle));
};

auto tLizardPuff = test("Lizard/puffIsDrawnAndGoesAway") = []
{
    auto puff = LizardPuff {};
    auto snout = Frame::at({1.f, 2.f, 3.f});

    auto inkIn = [&]
    {
        auto total = 0.f;
        const auto& mesh = puff.data();

        for (auto index = 0; index < mesh.indices.size(); index += 3)
        {
            auto a = mesh.vertices[(int) mesh.indices[index]].position;
            auto b = mesh.vertices[(int) mesh.indices[index + 1]].position;
            auto c = mesh.vertices[(int) mesh.indices[index + 2]].position;
            total += length(cross(b - a, c - a)) * 0.5f;
        }

        return total;
    };

    puff.update(snout, 0.f);
    check(inkIn() < 1.e-6f);
    puff.update(snout, LizardPuff::duration * 0.5f);
    check(inkIn() > 0.01f && inkIn() < 0.2f);

    for (const auto& vertex: puff.data().vertices)
        check(distance(vertex.position, snout.position) < 0.8f);

    puff.update(snout, LizardPuff::duration);
    check(inkIn() < 1.e-6f);
};
