#include <BirdForm/BirdModel.h>

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <set>
#include <utility>

using namespace nano;
using namespace MissingFigure;

namespace BirdChecks
{
using Edge = std::pair<int, int>;

constexpr auto efforts = {0.f, 0.35f, 0.7f, 1.f};
constexpr auto phases = 24;

BirdModel birdOf(BirdDetail detail)
{
    auto look = BirdLook::light(1);
    look.detail = detail;
    return BirdModel {look};
}

template <typename Action>
void forEveryBird(Action&& action)
{
    for (auto detail: {BirdDetail::Near, BirdDetail::Far})
        action(birdOf(detail));
}

template <typename Action>
void forEveryPose(Action&& action)
{
    action(BirdPose {});

    for (auto effort: efforts)
        for (auto phase = 0; phase < phases; ++phase)
            action(birdPoseAt(birdBeatSeconds * (float) phase / (float) phases,
                              effort));
}

Array<int, 3> trianglePoints(const BirdSkin& skin, int triangle)
{
    auto result = Array<int, 3> {};

    for (auto corner = 0; corner < 3; ++corner)
        result[corner] =
            skin.vertices[(int) skin.indices[triangle * 3 + corner]].point;

    return result;
}

// To which triangle each directed edge belongs.
std::map<Edge, int> edgesOf(const BirdSkin& skin)
{
    auto edges = std::map<Edge, int> {};

    for (auto triangle = 0; triangle < skin.indices.size() / 3; ++triangle)
    {
        auto points = trianglePoints(skin, triangle);

        for (auto corner = 0; corner < 3; ++corner)
            check(edges
                      .try_emplace({points[corner], points[(corner + 1) % 3]},
                                   triangle)
                      .second);
    }

    return edges;
}

Vec3 facingOf(const MeshData& mesh, int triangle)
{
    const auto& a = mesh.vertices[(int) mesh.indices[triangle * 3]].position;
    const auto& b = mesh.vertices[(int) mesh.indices[triangle * 3 + 1]].position;
    const auto& c = mesh.vertices[(int) mesh.indices[triangle * 3 + 2]].position;
    return cross(b - a, c - a);
}
} // namespace BirdChecks

using namespace BirdChecks;

auto tBirdClosed = test("Bird/skinIsClosedAndInOnePiece") = []
{
    forEveryBird(
        [](const BirdModel& bird)
        {
            const auto& skin = bird.skin();
            auto edges = edgesOf(skin);
            std::printf("  %d triangles, %d vertices, %d points\n",
                        bird.triangleCount(),
                        skin.vertices.size(),
                        skin.points.size());

            for (const auto& [edge, triangle]: edges)
                check(edges.contains({edge.second, edge.first}));

            // Every point is used, and a sphere has two more faces and points than
            // edges: there is no second piece and no handle.
            auto used = std::set<int> {};

            for (const auto& vertex: skin.vertices)
                used.insert(vertex.point);

            check((int) used.size() == skin.points.size());
            check(skin.points.size() - (int) edges.size() / 2 + bird.triangleCount()
                  == 2);
        });
};

auto tBirdFaces = test("Bird/noFaceFlipsOrCollapsesInAnyPose") = []
{
    forEveryBird(
        [](const BirdModel& bird)
        {
            auto mesh = MeshData {};
            auto disagreeing = 0;
            auto collapsed = 0;
            auto flipped = 0;
            auto smallest = 1.f;

            auto rest = bird.meshAt({});

            forEveryPose(
                [&](const BirdPose& pose)
                {
                    bird.deform(pose, mesh);
                    auto volume = 0.f;

                    for (auto triangle = 0; triangle < mesh.triangleCount();
                         ++triangle)
                    {
                        auto facing = facingOf(mesh, triangle);
                        auto before = facingOf(rest, triangle);
                        auto normal = Vec3 {};
                        auto longest = 0.f;

                        for (auto corner = 0; corner < 3; ++corner)
                        {
                            const auto& own = mesh.vertices[(
                                int) mesh.indices[triangle * 3 + corner]];
                            const auto& next = mesh.vertices[(
                                int) mesh.indices[triangle * 3 + (corner + 1) % 3]];
                            normal += own.normal;
                            longest = std::max(
                                longest, length(next.position - own.position));
                        }

                        const auto& first =
                            mesh.vertices[(int) mesh.indices[triangle * 3]];
                        volume += dot(first.position, facing) / 6.f;

                        // The height over the longest side, in metres.
                        auto height = length(facing) / longest;
                        smallest = std::min(smallest, height);
                        collapsed += height < 2.e-4f ? 1 : 0;
                        disagreeing += dot(facing, normal) <= 0.f ? 1 : 0;

                        // No pose turns any part of the bird by a right angle.
                        flipped += dot(facing, before) <= 0.f ? 1 : 0;
                    }

                    check(volume > 0.1f);
                });

            std::printf("  thinnest %.5f m; %d collapsed, %d against their "
                        "normals, %d turned over\n",
                        smallest,
                        collapsed,
                        disagreeing,
                        flipped);
            check(collapsed == 0);
            check(disagreeing == 0);
            check(flipped == 0);
        });
};

auto tBirdVertices = test("Bird/normalsAndMarksAreUnitAndSquare") = []
{
    forEveryBird(
        [](const BirdModel& bird)
        {
            auto mesh = MeshData {};

            forEveryPose(
                [&](const BirdPose& pose)
                {
                    bird.deform(pose, mesh);

                    for (const auto& vertex: mesh.vertices)
                    {
                        check(std::abs(length(vertex.normal) - 1.f) < 1.e-3f);
                        check(std::abs(length(vertex.markDirection) - 1.f)
                              < 1.e-3f);
                        check(std::abs(dot(vertex.normal, vertex.markDirection))
                              < 1.e-3f);
                    }
                });
        });
};

auto tBirdMirror = test("Bird/leftMirrorsRight") = []
{
    forEveryBird(
        [](const BirdModel& bird)
        {
            auto mesh = MeshData {};

            forEveryPose(
                [&](const BirdPose& pose)
                {
                    bird.deform(pose, mesh);

                    // Triangles come in pairs, the left one wound the other way.
                    for (auto index = 0; index < mesh.indices.size(); index += 6)
                        for (auto corner = 0; corner < 3; ++corner)
                        {
                            const auto& right =
                                mesh.vertices[(int) mesh.indices[index + corner]];
                            const auto& left = mesh.vertices[(
                                int) mesh.indices[index + 3 + (3 - corner) % 3]];

                            auto across = right.position;
                            across.x = -across.x;
                            check(length(across - left.position) < 1.e-5f);
                            check(right.tone == left.tone);

                            auto normal = right.normal;
                            normal.x = -normal.x;
                            check(length(normal - left.normal) < 2.e-3f);
                        }

                    for (auto anchor = (int) BirdAnchor::LeftShoulder;
                         anchor <= (int) BirdAnchor::LeftWingTip;
                         anchor += 2)
                    {
                        auto left = bird.anchor((BirdAnchor) anchor, pose);
                        auto right = bird.anchor((BirdAnchor) (anchor + 1), pose);
                        left.x = -left.x;
                        check(length(left - right) < 1.e-5f);
                    }
                });
        });
};

auto tBirdContour = test("Bird/outlinePartsBackFromBelly") = []
{
    forEveryBird(
        [](const BirdModel& bird)
        {
            const auto& skin = bird.skin();
            auto edges = edgesOf(skin);
            auto cut = std::set<Edge> {};
            auto count = skin.contour.size();

            for (auto index = 0; index < count; ++index)
            {
                auto edge =
                    Edge {skin.contour[index], skin.contour[(index + 1) % count]};
                check(edges.contains(edge));
                cut.insert(edge);
                cut.insert({edge.second, edge.first});
            }

            auto once = std::set<int> {skin.contour.begin(), skin.contour.end()};
            check((int) once.size() == count);

            // All that can be reached from the left of it without crossing it.
            auto reached = std::set<int> {};
            auto waiting =
                Vector<int> {edges[Edge {skin.contour[0], skin.contour[1]}]};
            reached.insert(waiting[0]);

            for (auto next = 0; next < waiting.size(); ++next)
            {
                auto points = trianglePoints(skin, waiting[next]);

                for (auto corner = 0; corner < 3; ++corner)
                {
                    auto edge = Edge {points[(corner + 1) % 3], points[corner]};

                    if (!cut.contains(edge) && reached.insert(edges[edge]).second)
                        waiting.add(edges[edge]);
                }
            }

            auto share = (float) reached.size() / (float) bird.triangleCount();
            check(share > 0.4f && share < 0.6f);

            auto highest = 0;
            auto lowest = 0;

            for (auto point = 0; point < skin.points.size(); ++point)
            {
                if (skin.points[point].y > skin.points[highest].y)
                    highest = point;

                if (skin.points[point].y < skin.points[lowest].y)
                    lowest = point;
            }

            for (auto triangle: reached)
                for (auto point: trianglePoints(skin, triangle))
                    check(point != lowest);
        });
};

auto tBirdBeat = test("Bird/beatLoopsWithoutAJump") = []
{
    auto bird = birdOf(BirdDetail::Near);
    auto before = MeshData {};
    auto after = MeshData {};

    auto furthest = [&](const BirdPose& from, const BirdPose& to)
    {
        bird.deform(from, before);
        bird.deform(to, after);
        auto result = 0.f;

        for (auto index = 0; index < before.vertices.size(); ++index)
            result = std::max(result,
                              length(after.vertices[index].position
                                     - before.vertices[index].position));

        return result;
    };

    for (auto effort: efforts)
    {
        // Over many beats, and before time began.
        for (auto beat: {-3, 1, 2, 40})
            for (auto phase: {0.f, 0.3f, 0.77f})
                check(furthest(birdPoseAt(birdBeatSeconds * phase, effort),
                               birdPoseAt(birdBeatSeconds * ((float) beat + phase),
                                          effort))
                      < 2.e-3f);

        // The step over the end of a beat is like those beside it.
        constexpr auto step = birdBeatSeconds / 200.f;
        auto stepAt = [&](float seconds)
        {
            return furthest(birdPoseAt(seconds, effort),
                            birdPoseAt(seconds + step, effort));
        };

        auto over = stepAt(birdBeatSeconds - step * 0.5f);
        auto beside = std::max(stepAt(birdBeatSeconds - step * 2.f),
                               stepAt(birdBeatSeconds + step));
        check(over < beside * 1.1f + 1.e-5f);
    }

    // Nor does a change of effort jump, at any moment.
    for (auto phase = 0; phase < phases; ++phase)
    {
        auto seconds = birdBeatSeconds * (float) phase / (float) phases;
        check(furthest(birdPoseAt(seconds, 0.5f), birdPoseAt(seconds, 0.51f))
              < 0.05f);
    }
};

auto tBirdStroke = test("Bird/effortSetsTheStroke") = []
{
    auto bird = birdOf(BirdDetail::Far);
    auto travelOf = [&](float effort)
    {
        auto lowest = 100.f;
        auto highest = -100.f;

        for (auto phase = 0; phase < phases; ++phase)
        {
            auto pose = birdPoseAt(birdBeatSeconds * (float) phase / phases, effort);
            auto height = bird.anchor(BirdAnchor::RightWingTip, pose).y;
            lowest = std::min(lowest, height);
            highest = std::max(highest, height);
        }

        return highest - lowest;
    };

    check(travelOf(0.f) < 0.2f);
    check(travelOf(0.f) < travelOf(0.5f));
    check(travelOf(0.5f) < travelOf(1.f));
    check(travelOf(1.f) > 1.5f);
};

auto tBirdAnchors = test("Bird/anchorsLieOnTheBird") = []
{
    auto bird = birdOf(BirdDetail::Near);
    auto beak = bird.anchor(BirdAnchor::BeakTip);
    auto tail = bird.anchor(BirdAnchor::TailTip);
    check(std::abs(tail.z - beak.z - 3.f) < 0.01f);

    forEveryPose(
        [&](const BirdPose& pose)
        {
            auto mesh = bird.meshAt(pose);

            for (auto index = 0; index < birdAnchorCount; ++index)
            {
                auto place = bird.anchor((BirdAnchor) index, pose);
                auto nearest = 100.f;

                for (const auto& vertex: mesh.vertices)
                    nearest = std::min(nearest, length(vertex.position - place));

                // The deepest is inside the root of the neck.
                check(nearest < 0.16f);
            }

            check(length(mesh.vertices[0].position
                         - bird.pointAt(bird.skin().vertices[0].point, pose))
                  < 1.e-5f);
        });
};
