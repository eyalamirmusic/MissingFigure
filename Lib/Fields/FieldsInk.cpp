#include "FieldsInk.h"

#include <Core/MeshShapes.h>

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
float fieldsVertexTone(const FieldsInk& ink)
{
    if (ink.medium != Medium::Woodcut)
        return ink.value;

    // Undoes the renderer's smoothstep(0.12, 0.8) on a woodcut.
    auto value = std::clamp(ink.value, 0.f, 1.f);
    auto eased = 0.5f - std::sin(std::asin(1.f - 2.f * value) / 3.f);
    return std::lerp(0.12f, 0.8f, eased);
}

float fieldsRandom(int x, int y, int salt)
{
    auto mixed = (std::uint32_t) x * 0x8da6b343u ^ (std::uint32_t) y * 0xd8163841u
                 ^ (std::uint32_t) salt * 0xcb1ab31fu;
    mixed = (mixed ^ (mixed >> 15u)) * 0x2c1b3c6du;
    mixed = (mixed ^ (mixed >> 12u)) * 0x297a2d39u;
    mixed ^= mixed >> 15u;
    return (float) (mixed & 0xffffu) / 65535.f;
}

void addFieldsFace(MeshData& mesh,
                   const Vector<Vec3>& corners,
                   const Vec3& outward,
                   const FieldsInk& ink)
{
    auto normal = Vec3 {};

    for (auto index = 1; index + 1 < corners.size(); ++index)
        normal +=
            cross(corners[index] - corners[0], corners[index + 1] - corners[0]);

    if (length(normal) < 1.e-6f)
        return;

    normal = normalize(normal);
    auto ordered = corners;

    if (dot(normal, outward) < 0.f)
    {
        std::reverse(ordered.begin(), ordered.end());
        normal = normal * -1.f;
    }

    // Walls are marked level, whatever way they face.
    auto isSteep = std::abs(normal.y) < 0.95f;
    auto wanted = Vec3 {ink.marksAlong.x, 0.f, ink.marksAlong.y};
    auto along = isSteep ? cross({0.f, 1.f, 0.f}, normal)
                         : wanted - normal * dot(wanted, normal);
    along = normalize(along);

    addPolygon(mesh,
               ordered,
               {ordered[0], along, cross(normal, along), {}},
               {fieldsVertexTone(ink), ink.medium, ink.objectId});
}

void addFieldsMass(MeshData& mesh,
                   const Vector<Vec3>& low,
                   const Vector<Vec3>& high,
                   const FieldsInk& ink)
{
    auto count = low.size();
    auto middle = Vec3 {};

    for (const auto& corner: low)
        middle += corner / (float) count;

    for (auto index = 0; index < count; ++index)
    {
        auto next = (index + 1) % count;
        auto outward = (low[index] + low[next]) * 0.5f - middle;
        addFieldsFace(
            mesh, {low[index], low[next], high[next], high[index]}, outward, ink);
    }

    addFieldsFace(mesh, high, {0.f, 1.f, 0.f}, ink);
}

GroundOutline
    clipOutline(const GroundOutline& outline, const Vec2& normal, float limit)
{
    auto kept = GroundOutline {};
    auto count = outline.size();

    for (auto index = 0; index < count; ++index)
    {
        const auto& from = outline[index];
        const auto& to = outline[(index + 1) % count];
        auto fromOver = dot(normal, from) - limit;
        auto toOver = dot(normal, to) - limit;

        if (fromOver <= 0.f)
            kept.add(from);

        if ((fromOver < 0.f && toOver > 0.f) || (fromOver > 0.f && toOver < 0.f))
            kept.add(from + (to - from) * (fromOver / (fromOver - toOver)));
    }

    return kept.size() < 3 ? GroundOutline {} : kept;
}

float outlineArea(const GroundOutline& outline)
{
    auto doubled = 0.f;

    for (auto index = 1; index + 1 < outline.size(); ++index)
    {
        auto a = outline[index] - outline[0];
        auto b = outline[index + 1] - outline[0];
        doubled += a.x * b.y - a.y * b.x;
    }

    return doubled * 0.5f;
}
} // namespace MissingFigure
