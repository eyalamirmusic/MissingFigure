#include "SolidForm.h"

#include "PlanShapes.h"

#include <cmath>

namespace MissingFigure
{
namespace
{
Vec3 acrossNormal(const Vec3& direction, const Vec3& normal)
{
    auto across = direction - normal * dot(direction, normal);
    return lengthSquared(across) < 1.e-6f ? anyPerpendicular(normal)
                                          : normalize(across);
}

bool isSameStyle(const MeshVertex& a, const MeshVertex& b)
{
    return a.tone == b.tone && a.mediumId == b.mediumId;
}

bool isSameVertex(const MeshVertex& a, const MeshVertex& b)
{
    return isSameStyle(a, b) && nearlyEqual(a.normal, b.normal, 1.e-3f)
           && nearlyEqual(a.markDirection, b.markDirection, 0.05f)
           && std::abs(a.surface.x - b.surface.x) < 1.e-3f
           && std::abs(a.surface.y - b.surface.y) < 1.e-3f;
}
} // namespace

SolidForm::SolidForm(float creaseAngleToUse)
    : creaseCosine(std::cos(creaseAngleToUse))
{
}

int SolidForm::addPoint(const Vec3& point)
{
    points.add(point);
    return points.size() - 1;
}

void SolidForm::addFace(const Vector<Corner>& corners,
                        const Vec3& along,
                        const SurfaceStyle& style)
{
    for (auto corner = 2; corner < corners.size(); ++corner)
        addTriangle(corners[0], corners[corner - 1], corners[corner], along, style);
}

void SolidForm::addFlatFace(const Vector<int>& outline,
                            const Vec3& along,
                            const SurfaceStyle& style)
{
    auto areaNormal = Vec3 {};

    for (auto index = 0; index < outline.size(); ++index)
        areaNormal = areaNormal
                     + cross(points[outline[index]] - points[outline[0]],
                             points[outline[(index + 1) % outline.size()]]
                                 - points[outline[0]]);

    auto normal = normalize(areaNormal);
    auto u = acrossNormal(along, normal);
    auto v = cross(normal, u);
    auto plan = Plan {};

    for (auto point: outline)
        plan.add({dot(points[point], u), dot(points[point], v)});

    auto corners = triangulate(plan);
    auto cornerAt = [&](int index)
    { return Corner {outline[corners[index]], plan[corners[index]]}; };

    for (auto index = 0; index < corners.size(); index += 3)
        addTriangle(
            cornerAt(index), cornerAt(index + 1), cornerAt(index + 2), along, style);
}

void SolidForm::addTriangle(const Corner& a,
                            const Corner& b,
                            const Corner& c,
                            const Vec3& along,
                            const SurfaceStyle& style)
{
    if (a.point == b.point || b.point == c.point || c.point == a.point)
        return;

    auto triangle = Triangle {};
    triangle.corners[0] = a;
    triangle.corners[1] = b;
    triangle.corners[2] = c;
    triangle.along = along;
    triangle.style = style;
    triangle.normal = cross(points[b.point] - points[a.point],
                            points[c.point] - points[a.point]);
    triangles.add(triangle);
}

float SolidForm::signedVolume() const
{
    auto sum = 0.f;
    auto origin = points.empty() ? Vec3 {} : points[0];

    for (const auto& triangle: triangles)
        sum += dot(points[triangle.corners[0].point] - origin, triangle.normal);

    return sum;
}

void SolidForm::appendTo(MeshData& mesh) const
{
    auto turn = signedVolume() < 0.f ? -1.f : 1.f;
    auto trianglesAt = Vector<Vector<int>> {};
    auto verticesAt = Vector<Vector<std::uint32_t>> {};
    trianglesAt.resize(points.size());
    verticesAt.resize(points.size());

    for (auto index = 0; index < triangles.size(); ++index)
        for (const auto& corner: triangles[index].corners)
            trianglesAt[corner.point].add(index);

    auto smoothNormal = [&](const Triangle& triangle, int point)
    {
        auto size = length(triangle.normal);
        auto own = size > 0.f ? triangle.normal / size : Vec3 {};
        auto sum = Vec3 {};

        for (auto index: trianglesAt[point])
        {
            const auto& other = triangles[index].normal;

            if (dot(own, other) >= creaseCosine * length(other))
                sum = sum + other;
        }

        return normalize(sum) * turn;
    };

    auto vertexFor = [&](const Triangle& triangle, const Corner& corner)
    {
        auto vertex = MeshVertex {};
        vertex.position = points[corner.point];
        vertex.normal = smoothNormal(triangle, corner.point);
        vertex.markDirection = acrossNormal(triangle.along, vertex.normal);
        vertex.surface = corner.surface;
        vertex.tone = triangle.style.tone;
        vertex.mediumId = (std::uint32_t) triangle.style.medium;
        vertex.objectId = triangle.style.objectId;

        for (auto existing: verticesAt[corner.point])
            if (isSameVertex(mesh.vertices[(int) existing], vertex))
                return existing;

        return verticesAt[corner.point].add(mesh.addVertex(vertex));
    };

    for (const auto& triangle: triangles)
    {
        auto a = vertexFor(triangle, triangle.corners[0]);
        auto b = vertexFor(triangle, triangle.corners[1]);
        auto c = vertexFor(triangle, triangle.corners[2]);

        if (turn > 0.f)
            mesh.addTriangle(a, b, c);
        else
            mesh.addTriangle(a, c, b);
    }
}
} // namespace MissingFigure
