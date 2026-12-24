#include "SurfaceForm.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <numeric>
#include <utility>

namespace MissingFigure
{
namespace
{
constexpr auto openSideLight = 0.075f;
constexpr auto cornerSideLight = -0.2f;
constexpr auto mostWander = 0.043f;

// Metres across a face where the modelling begins and where it is all there.
constexpr auto leastModelledBreadth = 0.45f;
constexpr auto modelledBreadth = 1.f;

constexpr auto samplesPerSide = 6;
constexpr auto sideReach = 1.1f;

struct Bounds
{
    void include(const Vec3& point)
    {
        low = {std::min(low.x, point.x),
               std::min(low.y, point.y),
               std::min(low.z, point.z)};
        high = {std::max(high.x, point.x),
                std::max(high.y, point.y),
                std::max(high.z, point.z)};
    }

    bool isWithin(float reach, const Bounds& other) const
    {
        return low.x - reach < other.high.x && other.low.x - reach < high.x
               && low.y - reach < other.high.y && other.low.y - reach < high.y
               && low.z - reach < other.high.z && other.low.z - reach < high.z;
    }

    float middleSize() const
    {
        auto size = high - low;
        return std::max(std::min(size.x, size.y),
                        std::min(std::max(size.x, size.y), size.z));
    }

    Vec3 low {1.e9f, 1.e9f, 1.e9f};
    Vec3 high {-1.e9f, -1.e9f, -1.e9f};
};

struct Face
{
    void include(const MeshVertex& vertex)
    {
        bounds.include(vertex.position);
        low = {std::min(low.x, vertex.surface.x), std::min(low.y, vertex.surface.y)};
        high = {std::max(high.x, vertex.surface.x),
                std::max(high.y, vertex.surface.y)};
        normalSum = normalSum + vertex.normal;
        ++vertexCount;
    }

    float breadth() const
    {
        auto across = std::min(high.x - low.x, high.y - low.y);

        // A pipe's normals cancel out; it is as broad as it is thick.
        if (length(normalSum) < (float) vertexCount * 0.3f)
            across /= pi;

        return std::min(across, bounds.middleSize());
    }

    Bounds bounds;
    Vec2 low {1.e9f, 1.e9f};
    Vec2 high {-1.e9f, -1.e9f};
    Vec3 normalSum;
    int vertexCount = 0;
    int firstVertex = 0;
    bool isFlat = true;

    // The largest triangle, for finding a point from its surface coordinates.
    std::array<Vec3, 3> corners;
    std::array<Vec2, 3> cornerSurface;
    float cornerArea = 0.f;
};

float eased(float from, float to, float value)
{
    auto amount = std::clamp((value - from) / (to - from), 0.f, 1.f);
    return amount * amount * (3.f - 2.f * amount);
}

float crossOf(const Vec2& a, const Vec2& b)
{
    return a.x * b.y - a.y * b.x;
}

// Which vertices belong to one another; each set is known by one of its own.
struct VertexSets
{
    explicit VertexSets(int size)
    {
        parents.resize(size);
        std::iota(parents.begin(), parents.end(), 0);
    }

    int find(int vertex)
    {
        while (parents[vertex] != vertex)
        {
            parents[vertex] = parents[parents[vertex]];
            vertex = parents[vertex];
        }

        return vertex;
    }

    void join(int a, int b) { parents[find(a)] = find(b); }

    Vector<int> parents;
};

using VertexKey = std::array<int, 9>;

// The same for vertices that differ only by rounding.
VertexKey keyOf(const MeshVertex& vertex)
{
    auto step = [](float value, float perUnit)
    { return (int) std::lround(value * perUnit); };

    return {(int) vertex.objectId,
            step(vertex.position.x, 1000.f),
            step(vertex.position.y, 1000.f),
            step(vertex.position.z, 1000.f),
            step(vertex.normal.x, 50.f),
            step(vertex.normal.y, 50.f),
            step(vertex.normal.z, 50.f),
            step(vertex.surface.x, 500.f),
            step(vertex.surface.y, 500.f)};
}

VertexSets joinFaces(const MeshData& mesh)
{
    struct Keyed
    {
        VertexKey key;
        int vertex = 0;
    };

    auto sets = VertexSets {mesh.vertices.size()};
    auto keyed = Vector<Keyed> {};
    keyed.reserve(mesh.vertices.size());

    for (auto index = 0; index < mesh.vertices.size(); ++index)
        keyed.add({keyOf(mesh.vertices[index]), index});

    std::sort(keyed.begin(),
              keyed.end(),
              [](const Keyed& a, const Keyed& b) { return a.key < b.key; });

    for (auto index = 1; index < keyed.size(); ++index)
        if (keyed[index].key == keyed[index - 1].key)
            sets.join(keyed[index].vertex, keyed[index - 1].vertex);

    for (auto index = 0; index + 2 < mesh.indices.size(); index += 3)
    {
        sets.join((int) mesh.indices[index], (int) mesh.indices[index + 1]);
        sets.join((int) mesh.indices[index], (int) mesh.indices[index + 2]);
    }

    return sets;
}

struct Triangle
{
    // Whether a ray of length 1 along `ray` meets it, from either side.
    bool isHit(const Vec3& from, const Vec3& ray) const
    {
        auto across = cross(ray, edgeB);
        auto facing = dot(edgeA, across);

        if (std::abs(facing) < 1.e-9f)
            return false;

        auto offset = from - corner;
        auto a = dot(offset, across) / facing;
        auto turned = cross(offset, edgeA);
        auto b = dot(ray, turned) / facing;
        auto along = dot(edgeB, turned) / facing;
        return a >= 0.f && b >= 0.f && a + b <= 1.f && along > 0.f && along <= 1.f;
    }

    Vec3 corner;
    Vec3 edgeA;
    Vec3 edgeB;
    Bounds bounds;
};

Vector<Triangle> trianglesOf(const MeshData& mesh)
{
    auto result = Vector<Triangle> {};

    for (auto index = 0; index + 2 < mesh.indices.size(); index += 3)
    {
        auto cornerAt = [&](int corner)
        { return mesh.vertices[(int) mesh.indices[index + corner]].position; };

        auto& triangle = result.create();
        triangle.corner = cornerAt(0);
        triangle.edgeA = cornerAt(1) - cornerAt(0);
        triangle.edgeB = cornerAt(2) - cornerAt(0);

        for (auto corner = 0; corner < 3; ++corner)
            triangle.bounds.include(cornerAt(corner));
    }

    return result;
}

// Finds what a short ray meets without trying every triangle.
class TriangleTree
{
public:
    explicit TriangleTree(Vector<Triangle> trianglesToUse)
        : triangles(std::move(trianglesToUse))
    {
        if (!triangles.empty())
            build(0, triangles.size());
    }

    bool isEmpty() const { return triangles.empty(); }

    // As Triangle::isHit(), for any of them.
    bool isHit(const Vec3& from, const Vec3& ray) const
    {
        auto swept = Bounds {};
        swept.include(from);
        swept.include(from + ray);
        return !isEmpty() && isHitUnder(0, swept, from, ray);
    }

private:
    struct Node
    {
        Bounds bounds;

        // A leaf's triangles.
        int first = 0;
        int count = 0;

        // The other child comes straight after its parent.
        int farChild = 0;
    };

    static constexpr auto mostInLeaf = 4;

    int build(int first, int count)
    {
        auto bounds = Bounds {};

        for (auto index = first; index < first + count; ++index)
        {
            bounds.include(triangles[index].bounds.low);
            bounds.include(triangles[index].bounds.high);
        }

        auto node = nodes.size();
        nodes.add({bounds, first, count, 0});

        if (count <= mostInLeaf)
            return node;

        auto size = bounds.high - bounds.low;
        auto axis = size.x >= size.y && size.x >= size.z ? &Vec3::x
                    : size.y >= size.z                   ? &Vec3::y
                                                         : &Vec3::z;
        auto middle = triangles.begin() + first + count / 2;

        std::nth_element(triangles.begin() + first,
                         middle,
                         triangles.begin() + first + count,
                         [axis](const Triangle& a, const Triangle& b)
                         {
                             return a.bounds.low.*axis + a.bounds.high.*axis
                                    < b.bounds.low.*axis + b.bounds.high.*axis;
                         });

        build(first, count / 2);
        auto farChild = build(first + count / 2, count - count / 2);
        nodes[node].farChild = farChild;
        nodes[node].count = 0;
        return node;
    }

    bool isHitUnder(int index,
                    const Bounds& swept,
                    const Vec3& from,
                    const Vec3& ray) const
    {
        const auto& node = nodes[index];

        // Farther than rounding can move a hit.
        if (!node.bounds.isWithin(1.e-3f, swept))
            return false;

        if (node.count == 0)
            return isHitUnder(index + 1, swept, from, ray)
                   || isHitUnder(node.farChild, swept, from, ray);

        for (auto triangle = node.first; triangle < node.first + node.count;
             ++triangle)
            if (triangles[triangle].isHit(from, ray))
                return true;

        return false;
    }

    Vector<Triangle> triangles;
    Vector<Node> nodes;
};

// What stands at the four sides of a flat face, as FormVertex::sideLight.
Vec4 lightSides(const Face& face, const Vec3& normal, const TriangleTree& triangles)
{
    auto edgeA = face.corners[1] - face.corners[0];
    auto edgeB = face.corners[2] - face.corners[0];
    auto turnA = face.cornerSurface[1] - face.cornerSurface[0];
    auto turnB = face.cornerSurface[2] - face.cornerSurface[0];
    auto area = crossOf(turnA, turnB);
    auto alongX = (edgeA * turnB.y - edgeB * turnA.y) / area;
    auto alongY = (edgeB * turnA.x - edgeA * turnB.x) / area;

    auto pointAt = [&](const Vec2& surface)
    {
        auto offset = surface - face.cornerSurface[0];
        return face.corners[0] + alongX * offset.x + alongY * offset.y;
    };

    auto lightAt = [&](const Vec3& edge, const Vec3& outward)
    {
        auto inside = edge - outward * 0.04f + normal * 0.02f;

        if (triangles.isHit(inside, normalize(outward + normal * 0.5f) * sideReach))
            return cornerSideLight;

        // Where another face carries straight on there is no edge at all.
        auto beyond = edge + outward * 0.03f + normal * 0.03f;
        return triangles.isHit(beyond, normal * -0.06f) ? 0.f : openSideLight;
    };

    auto sideOf = [&](const Vec2& from, const Vec2& to, const Vec3& outward)
    {
        auto sum = 0.f;

        for (auto sample = 0; sample < samplesPerSide; ++sample)
        {
            auto along = ((float) sample + 0.5f) / (float) samplesPerSide;
            sum += lightAt(pointAt(from + (to - from) * along), normalize(outward));
        }

        return sum / (float) samplesPerSide;
    };

    auto low = face.low;
    auto high = face.high;

    return {sideOf(low, {low.x, high.y}, -alongX),
            sideOf(low, {high.x, low.y}, -alongY),
            sideOf({high.x, low.y}, high, alongX),
            sideOf({low.x, high.y}, high, alongY)};
}

// As the shaders' hashLattice, its first value.
float hashAt(int x, int y, int seed)
{
    auto mixed = (std::uint32_t) x * 0x8da6b343u ^ (std::uint32_t) y * 0xd8163841u
                 ^ (std::uint32_t) seed * 0xcb1ab31fu;
    mixed = (mixed ^ (mixed >> 15u)) * 0x2c1b3c6du;
    mixed = (mixed ^ (mixed >> 12u)) * 0x297a2d39u;
    mixed = mixed ^ (mixed >> 15u);
    return (float) (mixed & 0xffffu) / 65535.f;
}

float noiseAt(const Vec2& place, int seed)
{
    auto x = std::floor(place.x);
    auto y = std::floor(place.y);
    auto partX = eased(0.f, 1.f, place.x - x);
    auto partY = eased(0.f, 1.f, place.y - y);
    auto rowAt = [&](int row)
    {
        return std::lerp(
            hashAt((int) x, row, seed), hashAt((int) x + 1, row, seed), partX);
    };

    return std::lerp(rowAt((int) y), rowAt((int) y + 1), partY) * 2.f - 1.f;
}

float averageDriftOver(const Face& face, std::uint32_t objectId)
{
    constexpr auto samples = 12;
    auto size = face.high - face.low;
    auto sum = 0.f;

    for (const auto& octave: faceDrift)
        for (auto y = 0; y < samples; ++y)
            for (auto x = 0; x < samples; ++x)
            {
                auto place = Vec2 {
                    face.low.x + size.x * ((float) x + 0.5f) / (float) samples,
                    face.low.y + size.y * ((float) y + 0.5f) / (float) samples};
                sum +=
                    noiseAt(place / octave.cell, (int) objectId + octave.seedOffset)
                    * octave.share;
            }

    return sum / (float) (samples * samples);
}

bool isStone(const MeshVertex& vertex)
{
    return vertex.mediumId == (std::uint32_t) Medium::Stone
           || vertex.mediumId == (std::uint32_t) Medium::PlainStone;
}

bool hasForm(const MeshVertex& vertex)
{
    return isStone(vertex) || vertex.mediumId == (std::uint32_t) Medium::Wood;
}
} // namespace

Vector<FormVertex> describeForm(const MeshData& mesh, FormDetail detail)
{
    auto result = Vector<FormVertex> {};
    result.reserve(mesh.vertices.size());

    for (const auto& vertex: mesh.vertices)
        result.add(FormVertex {vertex});

    if (std::none_of(mesh.vertices.begin(), mesh.vertices.end(), hasForm))
        return result;

    auto sets = joinFaces(mesh);
    auto faceOf = Vector<int> {};
    faceOf.resize(mesh.vertices.size(), -1);
    auto faces = Vector<Face> {};

    for (auto index = 0; index < mesh.vertices.size(); ++index)
    {
        auto root = sets.find(index);

        if (faceOf[root] < 0)
        {
            faceOf[root] = faces.size();
            faces.create().firstVertex = index;
        }

        auto& face = faces[faceOf[root]];
        const auto& vertex = mesh.vertices[index];
        face.include(vertex);
        face.isFlat =
            face.isFlat
            && dot(vertex.normal, mesh.vertices[face.firstVertex].normal) > 0.999f;
    }

    for (auto index = 0; index + 2 < mesh.indices.size(); index += 3)
    {
        auto vertexAt = [&](int corner) -> const MeshVertex&
        { return mesh.vertices[(int) mesh.indices[index + corner]]; };

        auto& face = faces[faceOf[sets.find((int) mesh.indices[index])]];
        auto area = std::abs(crossOf(vertexAt(1).surface - vertexAt(0).surface,
                                     vertexAt(2).surface - vertexAt(0).surface));

        if (area <= face.cornerArea)
            continue;

        face.cornerArea = area;

        for (auto corner = 0; corner < 3; ++corner)
        {
            face.corners[corner] = vertexAt(corner).position;
            face.cornerSurface[corner] = vertexAt(corner).surface;
        }
    }

    auto triangles = TriangleTree {detail == FormDetail::Full ? trianglesOf(mesh)
                                                              : Vector<Triangle> {}};
    auto described = Vector<FormVertex> {};

    for (const auto& face: faces)
    {
        const auto& first = mesh.vertices[face.firstVertex];
        auto& form = described.create();

        if (!hasForm(first))
            continue;

        auto breadth = face.breadth();
        form.extent = {face.low.x, face.low.y, face.high.x, face.high.y};
        form.breadth = std::clamp(breadth, 0.f, FormVertex::widestBreadth);

        if (!isStone(first))
            continue;

        form.wander = mostWander * eased(modelledBreadth, 2.5f, breadth);

        if (form.wander > 0.f)
            form.averageDrift = averageDriftOver(face, first.objectId);

        auto modelled = eased(leastModelledBreadth, modelledBreadth, breadth);

        if (triangles.isEmpty() || !face.isFlat || modelled <= 0.f
            || face.cornerArea <= 1.e-6f)
            continue;

        auto light = lightSides(face, first.normal, triangles);
        form.sideLight = {light.x * modelled,
                          light.y * modelled,
                          light.z * modelled,
                          light.w * modelled};
    }

    for (auto index = 0; index < result.size(); ++index)
    {
        const auto& form = described[faceOf[sets.find(index)]];
        result[index].extent = form.extent;
        result[index].sideLight = form.sideLight;
        result[index].breadth = form.breadth;
        result[index].wander = form.wander;
        result[index].averageDrift = form.averageDrift;
    }

    return result;
}

bool FormCache::hasSameSurface(const MeshData& mesh) const
{
    if (mesh.vertices.size() != described.size()
        || mesh.indices.size() != indices.size())
        return false;

    for (auto index = 0; index < described.size(); ++index)
    {
        const auto& before = described[index];
        const auto& now = mesh.vertices[index];

        if (before.surface.x != now.surface.x || before.surface.y != now.surface.y
            || before.mediumId != now.mediumId || before.objectId != now.objectId)
            return false;
    }

    return std::equal(indices.begin(), indices.end(), mesh.indices.begin());
}

bool FormCache::update(const MeshData& mesh)
{
    if (!hasSameSurface(mesh))
    {
        described = describeForm(mesh, FormDetail::WithoutSides);
        indices = mesh.indices;
        return true;
    }

    for (auto index = 0; index < described.size(); ++index)
        static_cast<MeshVertex&>(described[index]) = mesh.vertices[index];

    return false;
}
} // namespace MissingFigure
