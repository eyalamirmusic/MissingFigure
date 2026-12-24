#include <Forms/FormChange.h>

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <tuple>

using namespace nano;
using namespace MissingFigure;

namespace FormChangeChecks
{
FormChange& sharedChange()
{
    static auto change = FormChange {{.hasCuffMark = true, .objectId = 900},
                                     {.objectId = 900, .hasForkMark = true}};
    return change;
}

LizardSurface level()
{
    return [](const Vec2& offset)
    { return LizardGround {{offset.x, 0.f, -offset.y}}; };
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
        auto along =
            lengthSquared(line) > 0.f
                ? std::clamp(dot(p - from, line) / lengthSquared(line), 0.f, 1.f)
                : 0.f;
        return length(p - from - line * along);
    };

    return std::min({toEdge(a, b), toEdge(b, c), toEdge(c, a)});
}

// How far the furthest of some of one mesh's vertices is from another's surface.
float furthestFrom(const MeshData& vertices,
                   int count,
                   int step,
                   const MeshData& other)
{
    auto furthest = 0.f;

    for (auto index = 0; index < count; index += step)
    {
        auto nearest = 1.e9f;
        const auto& place = vertices.vertices[index].position;

        for (auto corner = 0; corner < other.indices.size(); corner += 3)
            nearest = std::min(
                nearest,
                distanceToTriangle(
                    place,
                    other.vertices[(int) other.indices[corner]].position,
                    other.vertices[(int) other.indices[corner + 1]].position,
                    other.vertices[(int) other.indices[corner + 2]].position));

        furthest = std::max(furthest, nearest);
    }

    return furthest;
}

MeshData walkingPerson(const FormStance& stance)
{
    auto result = MeshData {};
    FigureBody {{.objectId = 900}}.deform(stance.walk, result);
    return result;
}

MeshData solidLizard(float scale)
{
    auto lizard = LizardMesh {{.objectId = 900, .hasForkMark = true}};
    auto result = lizard.update(level(), LizardGait {level()}, {});

    for (auto& vertex: result.vertices)
        vertex.position *= scale;

    return result;
}

bool isClosed(const MeshData& mesh, int triangleCount)
{
    auto welded = std::map<std::tuple<float, float, float>, int> {};
    auto points = Vector<int> {};

    for (const auto& vertex: mesh.vertices)
    {
        const auto& p = vertex.position;
        points.add(
            welded.try_emplace({p.x, p.y, p.z}, (int) welded.size()).first->second);
    }

    auto edges = std::map<std::pair<int, int>, int> {};

    for (auto index = 0; index < triangleCount * 3; index += 3)
        for (auto corner = 0; corner < 3; ++corner)
        {
            auto from = points[(int) mesh.indices[index + corner]];
            auto to = points[(int) mesh.indices[index + (corner + 1) % 3]];

            if (from != to)
                ++edges[{from, to}];
        }

    return std::ranges::all_of(
        edges,
        [&](const auto& entry)
        {
            auto back = edges.find({entry.first.second, entry.first.first});
            return back != edges.end() && back->second == entry.second;
        });
}
} // namespace FormChangeChecks

auto formsStartsAsThePerson = test("Forms/liesOnThePersonAtTheStart") = []
{
    using namespace FormChangeChecks;
    auto& change = sharedChange();
    auto stance = change.standing(0.f);
    auto mesh = change.update(0.f, stance);
    auto person = walkingPerson(stance);

    // Each on the other's surface, so neither has anything more.
    check(furthestFrom(mesh, change.skinVertexCount(), 17, person) < 2.e-5f);
    check(furthestFrom(person, person.vertices.size(), 1, mesh) < 2.e-5f);
};

auto formsEndsAsTheLizard = test("Forms/liesOnTheLizardAtTheEnd") = []
{
    using namespace FormChangeChecks;
    auto& change = sharedChange();
    auto mesh = change.update(1.f, change.standing(1.f));
    auto lizard = solidLizard(change.lizardScale(1.f));

    check(furthestFrom(mesh, change.skinVertexCount(), 17, lizard) < 2.e-5f);
    check(furthestFrom(lizard, lizard.vertices.size(), 3, mesh) < 2.e-5f);
};

auto formsSkinStaysClosed = test("Forms/staysOneClosedSkin") = []
{
    using namespace FormChangeChecks;
    auto& change = sharedChange();

    for (auto stage = 0; stage < 20; ++stage)
    {
        auto progress = (float) stage / 19.f;
        const auto& mesh = change.update(progress, change.standing(progress));
        check(isClosed(mesh, change.skinTriangleCount()));

        for (const auto& vertex: mesh.vertices)
        {
            check(std::isfinite(vertex.position.x + vertex.position.y
                                + vertex.position.z));
            check(std::abs(length(vertex.normal) - 1.f) < 1.e-3f);
        }
    }
};

auto formsNothingJumps = test("Forms/nothingJumpsInTheChange") = []
{
    using namespace FormChangeChecks;
    auto& change = sharedChange();
    auto before = change.update(0.f, change.standing(0.f));
    auto most = 0.f;

    for (auto step = 1; step <= 100; ++step)
    {
        auto progress = (float) step * 0.01f;
        const auto& mesh = change.update(progress, change.standing(progress));

        for (auto index = 0; index < mesh.vertices.size(); ++index)
            most = std::max(most,
                            distance(mesh.vertices[index].position,
                                     before.vertices[index].position));

        before = mesh;
    }

    std::printf("Forms: furthest move in 1%%: %.1f mm, %d vertices, %d triangles\n",
                most * 1000.f,
                before.vertices.size(),
                before.triangleCount());
    check(most < 0.02f);
};

auto formsGoesBackTheSame = test("Forms/goesBackThroughTheSameMeshes") = []
{
    using namespace FormChangeChecks;
    auto& change = sharedChange();
    auto going = Vector<MeshData> {};

    for (auto step = 0; step <= 10; ++step)
    {
        auto progress = (float) step * 0.1f;
        going.add(change.update(progress, change.standing(progress)));
    }

    for (auto step = 10; step >= 0; --step)
    {
        auto progress = (float) step * 0.1f;
        const auto& mesh = change.update(progress, change.standing(progress));
        auto isSame = true;

        for (auto index = 0; index < mesh.vertices.size(); ++index)
        {
            const auto& a = mesh.vertices[index];
            const auto& b = going[step].vertices[index];
            isSame = isSame && a.position == b.position && a.normal == b.normal
                     && a.tone == b.tone && a.mediumId == b.mediumId;
        }

        check(isSame);
    }
};
