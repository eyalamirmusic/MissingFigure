#include "MeshShapes.h"

#include <cassert>
#include <cmath>

namespace MissingFigure
{
namespace
{
MeshVertex styledVertex(const SurfaceStyle& style)
{
    auto vertex = MeshVertex {};
    vertex.tone = style.tone;
    vertex.mediumId = (std::uint32_t) style.medium;
    vertex.objectId = style.objectId;
    return vertex;
}

Vector<Vec3> withoutRepeats(const Vector<Vec3>& corners)
{
    auto result = Vector<Vec3> {};

    for (const auto& corner: corners)
        if (result.empty() || result.back() != corner)
            result.add(corner);

    while (result.size() > 1 && result.back() == result.front())
        result.resize(result.size() - 1);

    return result;
}
} // namespace

int addPolygon(MeshData& mesh,
               const Vector<Vec3>& corners,
               const SurfacePlane& plane,
               const SurfaceStyle& style)
{
    auto firstVertex = mesh.vertices.size();
    auto distinct = withoutRepeats(corners);

    if (distinct.size() < 3)
        return firstVertex;

    auto vertex = styledVertex(style);
    vertex.normal = normalize(cross(plane.u, plane.v));
    vertex.markDirection = plane.u;

    for (const auto& corner: distinct)
    {
        auto offset = corner - plane.origin;

        vertex.position = corner;
        vertex.surface =
            plane.offset + Vec2 {dot(offset, plane.u), dot(offset, plane.v)};
        mesh.addVertex(vertex);
    }

    auto first = (std::uint32_t) firstVertex;

    for (auto corner = 2u; corner < (std::uint32_t) distinct.size(); ++corner)
        mesh.addTriangle(first, first + corner - 1, first + corner);

    return firstVertex;
}

void addQuad(MeshData& mesh,
             const Frame& centre,
             float width,
             float depth,
             const SurfaceStyle& style)
{
    auto x = width * 0.5f;
    auto z = depth * 0.5f;

    addPolygon(mesh,
               {centre.pointAlong(-x, 0.f, -z),
                centre.pointAlong(x, 0.f, -z),
                centre.pointAlong(x, 0.f, z),
                centre.pointAlong(-x, 0.f, z)},
               {centre.position, centre.right(), centre.forward, {}},
               style);
}

void addBox(MeshData& mesh,
            const Frame& centre,
            const Vec3& size,
            const SurfaceStyle& style)
{
    auto right = centre.right();
    auto up = centre.up;
    auto forward = centre.forward;
    auto half = size * 0.5f;

    auto addFace = [&](const Vec3& u, const Vec3& v, float halfU, float halfV)
    {
        auto normal = cross(u, v);
        auto reach = std::abs(dot(normal, right)) * half.x
                     + std::abs(dot(normal, up)) * half.y
                     + std::abs(dot(normal, forward)) * half.z;
        auto middle = centre.position + normal * reach;

        addPolygon(mesh,
                   {middle - u * halfU - v * halfV,
                    middle + u * halfU - v * halfV,
                    middle + u * halfU + v * halfV,
                    middle - u * halfU + v * halfV},
                   {middle, u, v, {}},
                   style);
    };

    addFace(forward, up, half.z, half.y);
    addFace(-forward, up, half.z, half.y);
    addFace(right, up, half.x, half.y);
    addFace(-right, up, half.x, half.y);
    addFace(right, forward, half.x, half.z);
    addFace(right, -forward, half.x, half.z);
}

Vec3 StairFlight::topOfStep(int step) const
{
    return {0.f, rise * (float) (step + 1), -run * ((float) step + 0.5f)};
}

void addStairFlight(MeshData& mesh,
                    const Frame& foot,
                    const StairFlight& stair,
                    const SurfaceStyle& style)
{
    auto right = foot.right();
    auto up = foot.up;
    auto forward = foot.forward;
    auto halfWidth = stair.width * 0.5f;

    auto slopeLength = std::sqrt(stair.run * stair.run + stair.rise * stair.rise);
    auto soffitDrop = stair.thickness * slopeLength / stair.run;
    auto isSolid = stair.underside == StairUnderside::Solid;

    auto along = [&](int step) { return stair.run * (float) step; };
    auto innerHeight = [&](int step) { return stair.rise * (float) step; };
    auto lowerHeight = [&](int step)
    { return isSolid ? 0.f : innerHeight(step) - soffitDrop; };

    auto point = [&](float side, float height, float distance)
    { return foot.pointAlong(side * halfWidth, height, distance); };

    auto slope = normalize(forward * stair.run + up * stair.rise);
    auto undersideSlope = isSolid ? forward : slope;

    // The front below the first tread's foot; nothing on a solid stair.
    addPolygon(mesh,
               {point(-1.f, lowerHeight(0), 0.f),
                point(1.f, lowerHeight(0), 0.f),
                point(1.f, 0.f, 0.f),
                point(-1.f, 0.f, 0.f)},
               {foot.position, right, up, {}},
               style);

    for (auto step = 0; step < stair.stepCount; ++step)
    {
        auto near = along(step);
        auto far = along(step + 1);
        auto bottom = innerHeight(step);
        auto top = innerHeight(step + 1);

        // Unrolled over risers and treads, so the grain runs on up the flight.
        auto travelled = (stair.run + stair.rise) * (float) step;

        addPolygon(mesh,
                   {point(-1.f, bottom, near),
                    point(1.f, bottom, near),
                    point(1.f, top, near),
                    point(-1.f, top, near)},
                   {foot.pointAlong(0.f, bottom, near), right, up, {0.f, travelled}},
                   style);

        addPolygon(mesh,
                   {point(-1.f, top, near),
                    point(1.f, top, near),
                    point(1.f, top, far),
                    point(-1.f, top, far)},
                   {foot.pointAlong(0.f, top, near),
                    right,
                    forward,
                    {0.f, travelled + stair.rise}},
                   style);

        addPolygon(
            mesh,
            {point(1.f, lowerHeight(step), near),
             point(-1.f, lowerHeight(step), near),
             point(-1.f, lowerHeight(step + 1), far),
             point(1.f, lowerHeight(step + 1), far)},
            {foot.pointAlong(0.f, lowerHeight(0), 0.f), -right, undersideSlope, {}},
            style);

        for (auto side: {-1.f, 1.f})
        {
            auto plane = SurfacePlane {foot.pointAlong(side * halfWidth, 0.f, 0.f),
                                       slope * side,
                                       cross(right, slope),
                                       {}};

            auto stepSide = Vector<Vec3> {point(side, bottom, near),
                                          point(side, top, far),
                                          point(side, top, near)};
            auto slabSide = Vector<Vec3> {point(side, lowerHeight(step), near),
                                          point(side, lowerHeight(step + 1), far),
                                          point(side, top, far),
                                          point(side, bottom, near)};

            if (side < 0.f)
            {
                std::swap(stepSide[0], stepSide[1]);
                std::swap(slabSide[0], slabSide[1]);
                std::swap(slabSide[2], slabSide[3]);
            }

            addPolygon(mesh, stepSide, plane, style);
            addPolygon(mesh, slabSide, plane, style);
        }
    }

    auto last = stair.stepCount;

    addPolygon(mesh,
               {point(1.f, lowerHeight(last), along(last)),
                point(-1.f, lowerHeight(last), along(last)),
                point(-1.f, innerHeight(last), along(last)),
                point(1.f, innerHeight(last), along(last))},
               {foot.pointAlong(0.f, 0.f, along(last)), -right, up, {}},
               style);
}

void addArchedWall(MeshData& mesh,
                   const Frame& base,
                   const ArchedWall& wall,
                   const SurfaceStyle& style)
{
    auto right = base.right();
    auto up = base.up;
    auto radius = wall.openingWidth * 0.5f;
    auto halfWidth = wall.width * 0.5f;
    auto halfDepth = wall.depth * 0.5f;

    assert(wall.height > wall.springHeight + radius && halfWidth > radius);

    auto arch = Vector<Vec2> {};

    for (auto segment = 0; segment <= wall.archSegments; ++segment)
    {
        auto angle = pi * (1.f - (float) segment / (float) wall.archSegments);
        arch.add({radius * std::cos(angle),
                  wall.springHeight + radius * std::sin(angle)});
    }

    // Exactly on the jambs, whatever the sine of pi rounds to.
    arch.front() = {-radius, wall.springHeight};
    arch.back() = {radius, wall.springHeight};

    // Corners in (right, up), counter-clockwise seen from behind the frame.
    auto addFaces = [&](const Array<Vec2, 4>& corners)
    {
        auto near = Vector<Vec3> {};
        auto far = Vector<Vec3> {};

        for (auto index = 0; index < 4; ++index)
        {
            const auto& nearCorner = corners[index];
            const auto& farCorner = corners[3 - index];
            near.add(base.pointAlong(nearCorner.x, nearCorner.y, -halfDepth));
            far.add(base.pointAlong(farCorner.x, farCorner.y, halfDepth));
        }

        addPolygon(mesh, near, {base.position, right, up, {}}, style);
        addPolygon(mesh, far, {base.position, -right, up, {}}, style);
    };

    auto addPier = [&](float from, float to)
    {
        addFaces({Vec2 {from, 0.f},
                  Vec2 {to, 0.f},
                  Vec2 {to, wall.springHeight},
                  Vec2 {from, wall.springHeight}});
        addFaces({Vec2 {from, wall.springHeight},
                  Vec2 {to, wall.springHeight},
                  Vec2 {to, wall.height},
                  Vec2 {from, wall.height}});
    };

    addPier(-halfWidth, -radius);
    addPier(radius, halfWidth);

    for (auto segment = 0; segment < wall.archSegments; ++segment)
    {
        const auto& from = arch[segment];
        const auto& to = arch[segment + 1];
        addFaces({from, to, Vec2 {to.x, wall.height}, Vec2 {from.x, wall.height}});
    }

    auto outline = Vector<Vec2> {{-halfWidth, 0.f}, {-radius, 0.f}};
    auto archStart = outline.size();

    for (const auto& corner: arch)
        outline.add(corner);

    outline.add({radius, 0.f});
    outline.add({halfWidth, 0.f});
    outline.add({halfWidth, wall.springHeight});
    outline.add({halfWidth, wall.height});

    for (auto segment = wall.archSegments; segment >= 0; --segment)
        outline.add({arch[segment].x, wall.height});

    outline.add({-halfWidth, wall.height});
    outline.add({-halfWidth, wall.springHeight});

    auto travelled = 0.f;

    for (auto index = 0; index < outline.size(); ++index)
    {
        const auto& from = outline[index];
        const auto& to = outline[(index + 1) % outline.size()];
        auto step = normalize(to - from);
        auto direction = right * step.x + up * step.y;

        auto first = addPolygon(mesh,
                                {base.pointAlong(from.x, from.y, halfDepth),
                                 base.pointAlong(to.x, to.y, halfDepth),
                                 base.pointAlong(to.x, to.y, -halfDepth),
                                 base.pointAlong(from.x, from.y, -halfDepth)},
                                {base.pointAlong(from.x, from.y, 0.f),
                                 direction,
                                 -base.forward,
                                 {travelled, 0.f}},
                                style);

        travelled += distance(from, to);

        auto isOnArch = index >= archStart && index < archStart + wall.archSegments;

        if (!isOnArch)
            continue;

        auto inwardAt = [&](const Vec2& corner)
        {
            return normalize(right * -corner.x
                             + up * (wall.springHeight - corner.y));
        };

        mesh.vertices[first].normal = inwardAt(from);
        mesh.vertices[first + 1].normal = inwardAt(to);
        mesh.vertices[first + 2].normal = inwardAt(to);
        mesh.vertices[first + 3].normal = inwardAt(from);
    }
}

void addCylinder(MeshData& mesh,
                 const Frame& base,
                 float radius,
                 float height,
                 int sides,
                 const SurfaceStyle& style)
{
    addTube(mesh,
            {base.position, base.pointAlong(0.f, height, 0.f)},
            radius,
            sides,
            style);
}

void addTube(MeshData& mesh,
             const Vector<Vec3>& points,
             float radius,
             int sides,
             const SurfaceStyle& style)
{
    auto path = withoutRepeats(points);

    if (path.size() < 2 || sides < 3)
        return;

    auto lastPoint = path.size() - 1;

    auto tangentAt = [&](int index)
    {
        auto before = index > 0 ? normalize(path[index] - path[index - 1]) : Vec3 {};
        auto after =
            index < lastPoint ? normalize(path[index + 1] - path[index]) : Vec3 {};
        return normalize(before + after);
    };

    auto tangent = tangentAt(0);
    auto normal = anyPerpendicular(tangent);
    auto travelled = 0.f;
    auto firstVertex = (std::uint32_t) mesh.vertices.size();
    auto ringSize = (std::uint32_t) sides + 1;

    auto startRing = Vector<Vec3> {};
    auto endRing = Vector<Vec3> {};
    auto vertex = styledVertex(style);

    for (auto index = 0; index <= lastPoint; ++index)
    {
        auto nextTangent = tangentAt(index);
        normal = rotationBetween(tangent, nextTangent) * normal;
        normal = normalize(normal - nextTangent * dot(normal, nextTangent));
        tangent = nextTangent;

        auto across = cross(tangent, normal);

        if (index > 0)
            travelled += distance(path[index], path[index - 1]);

        for (auto side = 0; side <= sides; ++side)
        {
            // The seam's two columns must land on the same points exactly.
            auto angle = twoPi * (float) (side % sides) / (float) sides;
            auto outward = normal * std::cos(angle) + across * std::sin(angle);

            vertex.position = path[index] + outward * radius;
            vertex.normal = outward;
            vertex.markDirection = cross(tangent, outward);
            vertex.surface = {radius * twoPi * (float) side / (float) sides,
                              travelled};
            mesh.addVertex(vertex);

            if (side < sides && index == 0)
                startRing.add(vertex.position);

            if (side < sides && index == lastPoint)
                endRing.add(vertex.position);
        }
    }

    for (auto ring = 0u; ring < (std::uint32_t) lastPoint; ++ring)
        for (auto side = 0u; side < (std::uint32_t) sides; ++side)
        {
            auto lower = firstVertex + ring * ringSize + side;
            auto upper = lower + ringSize;
            mesh.addTriangle(lower, lower + 1, upper + 1);
            mesh.addTriangle(lower, upper + 1, upper);
        }

    auto addCap = [&](Vector<Vec3> ring, const Vec3& centre, const Vec3& outward)
    {
        auto u = normalize(ring.front() - centre);
        addPolygon(mesh, ring, {centre, u, cross(outward, u), {}}, style);
    };

    addCap(endRing, path.back(), tangentAt(lastPoint));

    auto reversedStart = Vector<Vec3> {};

    for (auto index = startRing.size() - 1; index >= 0; --index)
        reversedStart.add(startRing[index]);

    addCap(reversedStart, path.front(), -tangentAt(0));
}
} // namespace MissingFigure
