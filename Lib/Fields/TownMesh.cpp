#include "TownMesh.h"

#include <Core/MeshShapes.h>

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
namespace
{
constexpr auto upward = Vec3 {0.f, 1.f, 0.f};

// How much of its tone the renderer leaves a surface under a light straight above.
float lightKept(const Vec3& normal)
{
    constexpr auto shadowLevel = 0.3f;
    auto wrapped = normal.y * 0.5f + 0.5f;
    auto direct = wrapped * (1.5f - wrapped * 0.5f);
    auto bounce = std::max(-normal.y, 0.f) * 0.07f;
    return shadowLevel + (1.f - shadowLevel) * std::min(direct + bounce, 1.f);
}

Vec3 middleOf(const Vector<Vec3>& points)
{
    auto middle = Vec3 {};

    for (const auto& point: points)
        middle += point / (float) points.size();

    return middle;
}

Vec3 mirrored(const Vec3& vector)
{
    return {-vector.x, vector.y, vector.z};
}
} // namespace

Vec3 TownPlot::at(float ahead, float aside, float up) const
{
    return Vec3 {origin.x, ground + up, origin.y} + direction(ahead, aside);
}

Vec3 TownPlot::direction(float ahead, float aside) const
{
    return {along.x * ahead + along.y * aside,
            0.f,
            along.y * ahead - along.x * aside};
}

TownPlot TownPlot::movedBy(float ahead, float aside) const
{
    auto place = at(ahead, aside, 0.f);
    return {{place.x, place.z}, along, ground};
}

TownPlot TownPlot::turnedBy(float degrees) const
{
    auto angle = radians(degrees);
    auto turned = direction(std::cos(angle), std::sin(angle));
    return {origin, {turned.x, turned.z}, ground};
}

TownPlot TownPlot::between(const Vec2& from, const Vec2& to)
{
    return {from, normalize(to - from), 0.f};
}

Vec3 TownWallFace::at(float sideways, float up, float out) const
{
    return foot + across * sideways + upward * up + outward * out;
}

TownWallFace
    TownWallFace::between(const Vec3& a, const Vec3& b, const Vec3& outward)
{
    auto across = normalize(b - a);
    auto facing = cross(across, MissingFigure::upward);

    if (dot(facing, outward) < 0.f)
        facing = facing * -1.f;

    return {(a + b) * 0.5f, across, facing};
}

void TownMesh::noteInks(const TownInk& ink)
{
    while (vertexInks.size() < mesh.vertices.size())
        vertexInks.add(ink);
}

void TownMesh::addFace(const Vector<Vec3>& corners,
                       const Vec3& outward,
                       const TownInk& ink)
{
    auto normal = Vec3 {};

    for (auto index = 1; index + 1 < corners.size(); ++index)
        normal +=
            cross(corners[index] - corners[0], corners[index + 1] - corners[0]);

    if (length(normal) < 1.e-5f)
        return;

    normal = normalize(normal);
    auto ordered = corners;

    if (dot(normal, outward) < 0.f)
    {
        std::reverse(ordered.begin(), ordered.end());
        normal = normal * -1.f;
    }

    // Courses run level, and on from one face of a wall to the next in its plane.
    auto isSteep = std::abs(normal.y) < 0.97f;
    auto along = isSteep ? normalize(cross(upward, normal)) : Vec3 {1.f, 0.f, 0.f};
    along = normalize(along - normal * dot(along, normal));

    addPolygon(mesh,
               ordered,
               {{}, along, cross(normal, along), {}},
               {1.f, ink.medium, objectId});
    noteInks(ink);
}

void TownMesh::addSlab(const Vector<Vec3>& face,
                       const Vec3& thickness,
                       const TownInk& ink)
{
    auto middle = middleOf(face);
    auto far = Vector<Vec3> {};

    for (const auto& corner: face)
        far.add(corner + thickness);

    addFace(face, thickness * -1.f, ink);
    addFace(far, thickness, ink);

    for (auto index = 0; index < face.size(); ++index)
    {
        auto next = (index + 1) % face.size();
        addFace({face[index], face[next], far[next], far[index]},
                (face[index] + face[next]) * 0.5f - middle,
                ink);
    }
}

void TownMesh::addBox(const TownPlot& plot,
                      const Vec3& from,
                      const Vec3& to,
                      const TownInk& ink)
{
    addSlab({plot.at(from.x, from.y, from.z),
             plot.at(to.x, from.y, from.z),
             plot.at(to.x, to.y, from.z),
             plot.at(from.x, to.y, from.z)},
            {0.f, to.z - from.z, 0.f},
            ink);
}

void TownMesh::addBeam(const Vec3& from,
                       const Vec3& to,
                       float thickness,
                       const TownInk& ink)
{
    auto along = normalize(to - from);
    auto isPlumb = std::abs(along.y) > 0.99f;
    auto aside =
        normalize(cross(isPlumb ? Vec3 {1.f, 0.f, 0.f} : upward, along)) * thickness;
    auto over = normalize(cross(along, aside)) * thickness;
    auto corner = from - aside * 0.5f - over * 0.5f;
    addSlab({corner, corner + aside, corner + aside + over, corner + over},
            to - from,
            ink);
}

void TownMesh::addWalls(const Vector<Vec3>& low,
                        const Vector<Vec3>& high,
                        const TownInk& ink)
{
    auto middle = middleOf(low);

    for (auto index = 0; index < low.size(); ++index)
    {
        auto next = (index + 1) % low.size();
        addFace({low[index], low[next], high[next], high[index]},
                (low[index] + low[next]) * 0.5f - middle,
                ink);
    }
}

void TownMesh::addRound(const Vec3& foot,
                        const Vector<Vec2>& outline,
                        int sides,
                        const TownInk& ink,
                        bool isSmooth,
                        float unevenness)
{
    auto seed = (int) std::floor(foot.x * 7.f) + (int) std::floor(foot.z * 131.f);
    auto widest = 0.f;

    for (const auto& point: outline)
        widest = std::max(widest, point.x);

    auto pointAt = [&](int ring, int side)
    {
        auto wrapped = (side + sides) % sides;
        auto angle = twoPi * (float) wrapped / (float) sides;
        auto wobble = (fieldsRandom(wrapped, ring, seed) - 0.5f) * 2.f * unevenness;
        auto radius = outline[ring].x * (1.f + wobble);
        return foot
               + Vec3 {std::cos(angle) * radius,
                       outline[ring].y,
                       std::sin(angle) * radius};
    };

    auto last = outline.size() - 1;
    auto top = Vector<Vec3> {};

    for (auto side = 0; side < sides; ++side)
        top.add(pointAt(last, side));

    if (!isSmooth)
    {
        for (auto ring = 0; ring < last; ++ring)
        {
            auto low = Vector<Vec3> {};
            auto high = Vector<Vec3> {};

            for (auto side = 0; side < sides; ++side)
            {
                low.add(pointAt(ring, side));
                high.add(pointAt(ring + 1, side));
            }

            // A level step has no outside but above.
            if (outline[ring + 1].y - outline[ring].y > 1.e-3f)
            {
                addWalls(low, high, ink);
                continue;
            }

            auto faces = outline[ring + 1].x < outline[ring].x ? 1.f : -1.f;

            for (auto side = 0; side < sides; ++side)
            {
                auto next = (side + 1) % sides;
                addFace({low[side], low[next], high[next], high[side]},
                        upward * faces,
                        ink);
            }
        }

        addFace(top, upward, ink);
        return;
    }

    auto first = (std::uint32_t) mesh.vertices.size();
    auto climbed = 0.f;

    for (auto ring = 0; ring <= last; ++ring)
    {
        auto below = std::max(ring - 1, 0);
        auto above = std::min(ring + 1, last);
        climbed += length(outline[ring] - outline[below]);

        for (auto side = 0; side <= sides; ++side)
        {
            auto angle = twoPi * (float) side / (float) sides;
            auto around = Vec3 {-std::sin(angle), 0.f, std::cos(angle)};
            auto climb = pointAt(above, side) - pointAt(below, side);
            auto swing = pointAt(ring, side + 1) - pointAt(ring, side - 1);

            // At a point there is no way around but the ring's own.
            auto isPoint = length(swing) < 1.e-3f;
            auto normal =
                normalize(cross(climb, isPoint ? around : normalize(swing)));

            auto vertex = MeshVertex {};
            vertex.position = pointAt(ring, side);
            vertex.normal = normal;
            auto level = normalize(normal * dot(around, normal) - around);
            auto isLeafy = unevenness > 0.f;
            vertex.markDirection = isLeafy ? cross(normal, level) : level;
            vertex.surface = isLeafy ? Vec2 {climbed, angle * widest}
                                     : Vec2 {-angle * widest, climbed};
            vertex.mediumId = (std::uint32_t) ink.medium;
            vertex.objectId = objectId;
            mesh.addVertex(vertex);
        }
    }

    auto ringSize = (std::uint32_t) sides + 1u;

    for (auto ring = 0u; ring < (std::uint32_t) last; ++ring)
        for (auto side = 0u; side < (std::uint32_t) sides; ++side)
        {
            auto low = first + ring * ringSize + side;
            auto high = low + ringSize;
            mesh.addTriangle(low, high, high + 1);
            mesh.addTriangle(low, high + 1, low + 1);
        }

    noteInks(ink);
    addFace(top, upward, ink);
}

void TownMesh::addPanel(const TownWallFace& wall,
                        float across,
                        float up,
                        const Vec2& size,
                        float out,
                        const TownInk& ink,
                        bool isPointed)
{
    auto half = size.x * 0.5f;
    auto corners = Vector<Vec3> {wall.at(across - half, up, out),
                                 wall.at(across + half, up, out)};

    if (isPointed)
    {
        auto spring = up + size.y - size.x * 0.95f;
        corners.add(wall.at(across + half, spring, out));
        corners.add(wall.at(across + half * 0.68f, spring + size.x * 0.55f, out));
        corners.add(wall.at(across, up + size.y, out));
        corners.add(wall.at(across - half * 0.68f, spring + size.x * 0.55f, out));
        corners.add(wall.at(across - half, spring, out));
    }
    else
    {
        corners.add(wall.at(across + half, up + size.y, out));
        corners.add(wall.at(across - half, up + size.y, out));
    }

    addFace(corners, wall.outward, ink);
}

void TownMesh::appendTo(MeshData& target, float side) const
{
    auto isDay = side < 0.f;
    auto first = (std::uint32_t) target.vertices.size();

    for (auto index = 0; index < mesh.vertices.size(); ++index)
    {
        auto vertex = mesh.vertices[index];
        const auto& ink = vertexInks[index];
        auto value = isDay ? ink.byDay : ink.byNight;
        vertex.tone = fieldsVertexTone({.value = value, .medium = ink.medium})
                      / lightKept(vertex.normal);

        if (isDay)
        {
            vertex.position = mirrored(vertex.position);
            vertex.normal = mirrored(vertex.normal);
            vertex.markDirection = mirrored(vertex.markDirection);
        }

        target.addVertex(vertex);
    }

    for (auto corner = 0; corner < mesh.indices.size(); corner += 3)
    {
        auto a = first + mesh.indices[corner];
        auto b = first + mesh.indices[corner + 1];
        auto c = first + mesh.indices[corner + 2];

        if (isDay)
            target.addTriangle(a, c, b);
        else
            target.addTriangle(a, b, c);
    }
}
} // namespace MissingFigure
