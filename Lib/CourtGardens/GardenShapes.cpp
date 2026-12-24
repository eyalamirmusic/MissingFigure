#include "GardenShapes.h"

#include <Core/MeshShapes.h>

#include <algorithm>
#include <cassert>
#include <cmath>

namespace MissingFigure
{
namespace
{
constexpr auto smoothTurn = 0.7f;

Vec3 polygonNormal(const Vector<Vec3>& corners)
{
    auto sum = Vec3 {};

    for (auto index = 1; index + 1 < corners.size(); ++index)
        sum = sum
              + cross(corners[index] - corners[0], corners[index + 1] - corners[0]);

    return normalize(sum);
}

void addFlat(MeshData& mesh,
             const Vector<Vec3>& corners,
             const Vec3& roughGrain,
             const SurfaceStyle& style)
{
    auto normal = polygonNormal(corners);
    auto grain = roughGrain - normal * dot(roughGrain, normal);

    if (length(grain) < 0.05f)
        grain = corners[1] - corners[0];

    auto u = normalize(grain - normal * dot(grain, normal));
    addPolygon(mesh, corners, {{}, u, cross(normal, u), {}}, style);
}

// Fanned from the middle, since a ring may run dead straight for a while.
void addRingCap(MeshData& mesh, const ClosedRing& ring, const SurfaceStyle& style)
{
    auto normal = polygonNormal(ring);
    auto sum = Vec3 {};

    for (const auto& point: ring)
        sum = sum + point;

    auto middle = sum / (float) ring.size();
    auto spoke = ring[0] - middle;
    auto u = normalize(spoke - normal * dot(spoke, normal));
    auto v = cross(normal, u);

    auto vertex = MeshVertex {};
    vertex.normal = normal;
    vertex.markDirection = u;
    vertex.tone = style.tone;
    vertex.mediumId = (std::uint32_t) style.medium;
    vertex.objectId = style.objectId;

    auto add = [&](const Vec3& position)
    {
        vertex.position = position;
        vertex.surface = {dot(position - middle, u), dot(position - middle, v)};
        return mesh.addVertex(vertex);
    };

    auto centre = add(middle);
    auto first = centre + 1;
    auto count = (std::uint32_t) ring.size();

    for (const auto& point: ring)
        add(point);

    for (auto index = 0u; index < count; ++index)
        mesh.addTriangle(centre, first + index, first + (index + 1) % count);
}
} // namespace

GardenRandom::GardenRandom(std::uint32_t seed)
    : state(seed)
{
}

float GardenRandom::next()
{
    state += 0x9e3779b9u;
    auto mixed = state;
    mixed = (mixed ^ (mixed >> 16)) * 0x21f0aaadu;
    mixed = (mixed ^ (mixed >> 15)) * 0x735a2d97u;
    mixed ^= mixed >> 15;
    return (float) (mixed >> 8) / 16777216.f;
}

float GardenRandom::between(float low, float high)
{
    return low + (high - low) * next();
}

Vec3 GardenRandom::direction()
{
    auto height = between(-1.f, 1.f);
    auto angle = between(0.f, twoPi);
    auto across = std::sqrt(1.f - height * height);
    return {across * std::cos(angle), height, across * std::sin(angle)};
}

void addRings(MeshData& mesh,
              const Vector<ClosedRing>& rings,
              const SurfaceStyle& style)
{
    if (rings.size() < 2)
        return;

    auto sides = rings[0].size();
    auto bandCount = rings.size() - 1;
    auto faceNormals = Vector<Vector<Vec3>> {};

    for (auto band = 0; band < bandCount; ++band)
    {
        auto& normals = faceNormals.create();
        const auto& lower = rings[band];
        const auto& upper = rings[band + 1];

        for (auto side = 0; side < sides; ++side)
        {
            auto next = (side + 1) % sides;
            normals.add(cross(lower[next] - upper[side], upper[next] - lower[side]));
        }
    }

    auto normalAt = [&](int band, int side)
    {
        const auto& normals = faceNormals[band];
        return normalize(normals[(side + sides - 1) % sides]
                         + normals[side % sides]);
    };

    auto travelled = 0.f;

    for (auto band = 0; band < bandCount; ++band)
    {
        auto first = (std::uint32_t) mesh.vertices.size();
        auto bandLength = distance(rings[band][0], rings[band + 1][0]);

        for (auto end = 0; end < 2; ++end)
        {
            const auto& ring = rings[band + end];
            auto neighbour = band + (end == 0 ? -1 : 1);
            auto around = 0.f;

            for (auto side = 0; side <= sides; ++side)
            {
                auto vertex = MeshVertex {};
                vertex.position = ring[side % sides];
                vertex.normal = normalAt(band, side);

                if (neighbour >= 0 && neighbour < bandCount)
                {
                    auto other = normalAt(neighbour, side);

                    if (dot(other, vertex.normal) > smoothTurn)
                        vertex.normal = normalize(vertex.normal + other);
                }

                auto along =
                    ring[(side + 1) % sides] - ring[(side + sides - 1) % sides];
                vertex.markDirection =
                    normalize(along - vertex.normal * dot(along, vertex.normal));

                if (side > 0)
                    around += distance(ring[side % sides], ring[side - 1]);

                vertex.surface = {around, travelled + bandLength * (float) end};
                vertex.tone = style.tone;
                vertex.mediumId = (std::uint32_t) style.medium;
                vertex.objectId = style.objectId;
                mesh.addVertex(vertex);
            }
        }

        travelled += bandLength;
        auto ringSize = (std::uint32_t) sides + 1;

        for (auto side = 0u; side < (std::uint32_t) sides; ++side)
        {
            auto lower = first + side;
            auto upper = lower + ringSize;
            mesh.addTriangle(lower, lower + 1, upper + 1);
            mesh.addTriangle(lower, upper + 1, upper);
        }
    }

    addRingCap(mesh, rings.back(), style);

    auto reversed = ClosedRing {};

    for (auto side = sides - 1; side >= 0; --side)
        reversed.add(rings[0][side]);

    addRingCap(mesh, reversed, style);
}

void addLathe(MeshData& mesh,
              const Frame& base,
              const Vector<Vec2>& profile,
              int sides,
              const SurfaceStyle& style)
{
    auto rings = Vector<ClosedRing> {};

    for (const auto& corner: profile)
    {
        assert(corner.x > 0.f);
        auto& ring = rings.create();

        for (auto side = 0; side < sides; ++side)
        {
            auto angle = twoPi * (float) side / (float) sides;
            ring.add(base.pointAlong(
                corner.x * std::cos(angle), corner.y, corner.x * std::sin(angle)));
        }
    }

    addRings(mesh, rings, style);
}

void addTaperedTube(MeshData& mesh,
                    const Vector<Vec3>& points,
                    const Vector<float>& radii,
                    int sides,
                    const SurfaceStyle& style)
{
    assert(points.size() == radii.size() && points.size() > 1);

    auto last = points.size() - 1;
    auto tangent = normalize(points[1] - points[0]);
    auto normal = anyPerpendicular(tangent);
    auto rings = Vector<ClosedRing> {};

    for (auto index = 0; index <= last; ++index)
    {
        auto next = normalize(points[std::min(index + 1, last)]
                              - points[std::max(index - 1, 0)]);
        normal = rotationBetween(tangent, next) * normal;
        normal = normalize(normal - next * dot(normal, next));
        tangent = next;

        auto across = cross(tangent, normal);
        auto& ring = rings.create();

        for (auto side = 0; side < sides; ++side)
        {
            auto angle = twoPi * (float) side / (float) sides;
            ring.add(points[index]
                     + (normal * std::cos(angle) + across * std::sin(angle))
                           * radii[index]);
        }
    }

    addRings(mesh, rings, style);
}

void addSlab(MeshData& mesh,
             const Frame& frame,
             const Vector<Vec2>& outline,
             float bottom,
             float top,
             const SurfaceStyle& style,
             const Vec2& grain)
{
    auto worldGrain = frame.directionToWorld(localPoint(grain.x, 0.f, grain.y));
    auto count = outline.size();
    auto above = Vector<Vec3> {};
    auto below = Vector<Vec3> {};

    for (auto index = 0; index < count; ++index)
    {
        const auto& corner = outline[index];
        const auto& opposite = outline[count - 1 - index];
        above.add(frame.pointAlong(corner.x, top, corner.y));
        below.add(frame.pointAlong(opposite.x, bottom, opposite.y));
    }

    addFlat(mesh, above, worldGrain, style);
    addFlat(mesh, below, worldGrain, style);

    for (auto index = 0; index < count; ++index)
    {
        const auto& from = outline[index];
        const auto& to = outline[(index + 1) % count];
        auto lowerFrom = frame.pointAlong(from.x, bottom, from.y);
        auto lowerTo = frame.pointAlong(to.x, bottom, to.y);

        addFlat(mesh,
                {lowerFrom,
                 lowerTo,
                 frame.pointAlong(to.x, top, to.y),
                 frame.pointAlong(from.x, top, from.y)},
                lowerTo - lowerFrom,
                style);
    }
}

void addUprightBand(MeshData& mesh,
                    const Frame& frame,
                    const UprightBand& band,
                    const SurfaceStyle& style)
{
    assert(band.outer.size() == band.inner.size());

    auto count = band.outer.size();
    auto nearPoint = [&](const Vec2& corner)
    { return frame.pointAlong(corner.x, corner.y, band.near); };
    auto farPoint = [&](const Vec2& corner)
    { return frame.pointAlong(corner.x, corner.y, band.far); };

    auto segments = band.isClosed ? count : count - 1;

    for (auto index = 0; index < segments; ++index)
    {
        auto next = (index + 1) % count;
        const auto& outerFrom = band.outer[index];
        const auto& outerTo = band.outer[next];
        const auto& innerFrom = band.inner[index];
        const auto& innerTo = band.inner[next];
        auto along = nearPoint(outerTo) - nearPoint(outerFrom);

        auto addFace = [&](const Vector<Vec3>& corners)
        { addFlat(mesh, corners, along, style); };

        addFace({nearPoint(outerFrom),
                 nearPoint(innerFrom),
                 nearPoint(innerTo),
                 nearPoint(outerTo)});
        addFace({farPoint(outerTo),
                 farPoint(innerTo),
                 farPoint(innerFrom),
                 farPoint(outerFrom)});
        addFace({nearPoint(outerFrom),
                 nearPoint(outerTo),
                 farPoint(outerTo),
                 farPoint(outerFrom)});
        addFace({nearPoint(innerTo),
                 nearPoint(innerFrom),
                 farPoint(innerFrom),
                 farPoint(innerTo)});
    }

    if (band.isClosed)
        return;

    auto addEnd = [&](const Vec2& from, const Vec2& to)
    {
        addFlat(mesh,
                {nearPoint(from), farPoint(from), farPoint(to), nearPoint(to)},
                frame.right(),
                style);
    };

    addEnd(band.outer.front(), band.inner.front());
    addEnd(band.inner.back(), band.outer.back());
}

void addLeaf(MeshData& mesh, const Leaf& leaf, const SurfaceStyle& style)
{
    auto direction = normalize(leaf.direction);
    auto rough = leaf.roughNormal - direction * dot(leaf.roughNormal, direction);
    auto normal =
        length(rough) > 1.e-3f ? normalize(rough) : anyPerpendicular(direction);
    auto side = cross(direction, normal) * (leaf.width * 0.5f);

    auto at = [&](float along, float across, float lift)
    {
        return leaf.base + direction * (leaf.length * along) + side * across
               + normal * (leaf.length * lift);
    };

    auto outline = leaf.isDetailed ? Vector<Vec3> {at(0.f, 0.f, 0.f),
                                                   at(0.36f, 0.95f, 0.f),
                                                   at(1.f, 0.f, 0.f),
                                                   at(0.6f, -0.8f, 0.f),
                                                   at(0.2f, -0.8f, 0.f)}
                                   : Vector<Vec3> {at(0.f, 0.f, 0.f),
                                                   at(0.4f, 1.f, 0.f),
                                                   at(1.f, 0.f, 0.f),
                                                   at(0.4f, -1.f, 0.f)};
    auto count = (std::uint32_t) outline.size();

    for (auto face: {1.f, -1.f})
    {
        auto vertex = MeshVertex {};
        vertex.normal = normal * face;
        vertex.markDirection = direction;
        vertex.tone = style.tone;
        vertex.mediumId = (std::uint32_t) style.medium;
        vertex.objectId = style.objectId;

        auto across = cross(vertex.normal, direction);

        auto add = [&](const Vec3& position)
        {
            auto offset = position - leaf.base;
            vertex.position = position;
            vertex.surface = {dot(offset, direction), dot(offset, across)};
            return mesh.addVertex(vertex);
        };

        auto middle = 0u;

        if (face > 0.f)
            middle = add(at(0.42f, 0.f, 0.06f));

        auto first = (std::uint32_t) mesh.vertices.size();

        for (const auto& corner: outline)
            add(corner);

        // Ridged above and flat beneath.
        if (face < 0.f)
        {
            for (auto index = 2u; index < count; ++index)
                mesh.addTriangle(first, first + index, first + index - 1);

            continue;
        }

        for (auto index = 0u; index < count; ++index)
        {
            mesh.addTriangle(middle, first + index, first + (index + 1) % count);
        }
    }
}
} // namespace MissingFigure
