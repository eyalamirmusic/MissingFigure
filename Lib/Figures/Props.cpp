#include "Props.h"

#include "Curves.h"

#include <Core/MeshShapes.h>

#include <cmath>

namespace MissingFigure
{
namespace
{
// Where a loft is sliced: a point on its middle line, and its size there.
struct Slice
{
    Vec3 centre;
    Vec2 halfSize;

    // Of the slice; cross(across, deep) is the way the loft climbs.
    Vec3 across {0.f, 0.f, 1.f};
    Vec3 deep {1.f, 0.f, 0.f};
};

struct LoftShape
{
    Vector<Slice> slices;
    int sides = 24;
    float exponent = 2.f;

    // Neighbouring bands meeting at less than this shade as one surface.
    float smoothBelow = radians(40.f);
};

float powerOf(float value, float exponent)
{
    return std::copysign(std::pow(std::abs(value), 2.f / exponent), value);
}

// Closed when the first and last slices have no size. A hollow vessel goes up
// outside and comes back down inside.
void addLoft(MeshData& mesh, const LoftShape& shape, const SurfaceStyle& style)
{
    const auto& slices = shape.slices;
    auto bands = slices.size() - 1;

    auto pointAt = [&](int slice, int side)
    {
        auto angle = twoPi * (float) (side % shape.sides) / (float) shape.sides;
        const auto& at = slices[slice];
        return at.centre
               + at.across
                     * (powerOf(std::cos(angle), shape.exponent) * at.halfSize.x)
               + at.deep
                     * (powerOf(std::sin(angle), shape.exponent) * at.halfSize.y);
    };

    auto faceNormal = [&](int band, int side)
    {
        auto diagonal = pointAt(band + 1, side + 1) - pointAt(band, side);
        auto other = pointAt(band + 1, side) - pointAt(band, side + 1);
        return cross(diagonal, other);
    };

    auto bandNormal = [&](int band, int side)
    {
        return normalize(faceNormal(band, side)
                         + faceNormal(band, side + shape.sides - 1));
    };

    auto normalAt = [&](int band, int edge, int side)
    {
        auto normal = bandNormal(band, side);
        auto neighbour = edge == 0 ? band - 1 : band + 1;

        if (neighbour < 0 || neighbour >= bands)
            return normal;

        auto next = bandNormal(neighbour, side);
        return dot(normal, next) > std::cos(shape.smoothBelow)
                   ? normalize(normal + next)
                   : normal;
    };

    auto along = 0.f;

    for (auto band = 0; band < bands; ++band)
    {
        auto length0 = length(pointAt(band + 1, 0) - pointAt(band, 0));
        auto first = (std::uint32_t) mesh.vertices.size();

        for (auto side = 0; side <= shape.sides; ++side)
            for (auto edge = 0; edge < 2; ++edge)
            {
                const auto& slice = slices[band + edge];
                auto size = slice.halfSize;
                auto turn = (float) side / (float) shape.sides;
                auto normal = normalAt(band, edge, side);
                auto angle = twoPi * turn;
                auto round = slice.across * -std::sin(angle)
                             + slice.deep * std::cos(angle);
                auto mark = across(round, normal);

                auto vertex = MeshVertex {};
                vertex.position = pointAt(band + edge, side);
                vertex.normal = normal;
                vertex.markDirection = lengthSquared(mark) > 1.e-8f
                                           ? normalize(mark)
                                           : anyPerpendicular(normal);
                vertex.surface = {(turn - 0.5f) * pi * (size.x + size.y),
                                  along + (float) edge * length0};
                vertex.tone = style.tone;
                vertex.mediumId = (std::uint32_t) style.medium;
                vertex.objectId = style.objectId;
                mesh.addVertex(vertex);
            }

        along += length0;

        auto isPoint = [&](int slice)
        { return slices[slice].halfSize == Vec2 {}; };

        for (auto side = 0; side < shape.sides; ++side)
        {
            auto corner = first + (std::uint32_t) side * 2;

            if (!isPoint(band))
                mesh.addTriangle(corner, corner + 2, corner + 3);
            if (!isPoint(band + 1))
                mesh.addTriangle(corner, corner + 3, corner + 1);
        }
    }
}

struct Outline
{
    float radius;
    float height;
};

// An outline spun about the upright through `base`.
void addTurned(MeshData& mesh,
               const Vec3& base,
               const Vector<Outline>& outline,
               int sides,
               const SurfaceStyle& style)
{
    auto shape = LoftShape {};
    shape.sides = sides;

    for (const auto& point: outline)
        shape.slices.add(Slice {base + Vec3 {0.f, point.height, 0.f},
                                {point.radius, point.radius}});

    addLoft(mesh, shape, style);
}
} // namespace

void addTrayWithGlasses(MeshData& mesh, std::uint32_t objectId)
{
    auto wood = SurfaceStyle {0.5f, Medium::Wood, objectId};
    auto glass = SurfaceStyle {0.72f, Medium::Glass, objectId};
    auto bottle = SurfaceStyle {0.3f, Medium::Glass, objectId};

    auto tray = LoftShape {};
    tray.exponent = 6.f;
    tray.sides = 40;
    tray.slices = {{{0.f, 0.f, 0.f}, {0.f, 0.f}},
                   {{0.f, 0.f, 0.f}, {0.140f, 0.210f}},
                   {{0.f, 0.030f, 0.f}, {0.150f, 0.222f}},
                   {{0.f, 0.030f, 0.f}, {0.143f, 0.215f}},
                   {{0.f, 0.009f, 0.f}, {0.134f, 0.204f}},
                   {{0.f, 0.009f, 0.f}, {0.f, 0.f}}};
    addLoft(mesh, tray, wood);

    constexpr auto floor = 0.0095f;

    addTurned(mesh,
              {-0.07f, floor, -0.02f},
              {{0.f, 0.f},
               {0.037f, 0.f},
               {0.039f, 0.012f},
               {0.039f, 0.135f},
               {0.036f, 0.155f},
               {0.024f, 0.178f},
               {0.0145f, 0.196f},
               {0.013f, 0.245f},
               {0.0165f, 0.247f},
               {0.0165f, 0.260f},
               {0.f, 0.260f}},
              20,
              bottle);

    for (const auto& place: {Vec3 {0.045f, floor, -0.055f},
                             Vec3 {0.125f, floor, -0.01f},
                             Vec3 {0.045f, floor, 0.055f}})
        addTurned(mesh,
                  place,
                  {{0.f, 0.f},
                   {0.026f, 0.f},
                   {0.033f, 0.095f},
                   {0.0305f, 0.095f},
                   {0.0245f, 0.010f},
                   {0.f, 0.010f}},
                  16,
                  glass);
}

void addOpenBook(MeshData& mesh, std::uint32_t objectId)
{
    auto cover = SurfaceStyle {0.25f, Medium::Cloth, objectId};
    auto paper = SurfaceStyle {0.95f, Medium::Paper, objectId};

    for (auto sign: {-1.f, 1.f})
    {
        // Each half slopes up from the spine to its outer edge.
        auto slope = radians(11.f);
        auto half = Frame::fromRotation({}, turnZ(sign * slope));

        addBox(mesh,
               half * Frame::at({sign * 0.0775f, -0.002f, 0.f}),
               {0.154f, 0.004f, 0.222f},
               cover);
        addBox(mesh,
               half * Frame::at({sign * 0.0745f, 0.0065f, 0.f}),
               {0.146f, 0.0125f, 0.210f},
               paper);
    }
}

void addBasket(MeshData& mesh, std::uint32_t objectId)
{
    auto wicker = SurfaceStyle {0.58f, Medium::Wood, objectId};
    constexpr auto rim = -0.155f;
    constexpr auto depth = 0.165f;

    auto bowl = LoftShape {};
    bowl.sides = 28;

    auto level = [&](float share, float along, float across)
    {
        bowl.slices.add(
            Slice {{0.f, rim - depth * (1.f - share), 0.f}, {along, across}});
    };

    level(0.f, 0.f, 0.f);
    level(0.f, 0.125f, 0.082f);
    level(0.15f, 0.148f, 0.098f);
    level(0.5f, 0.166f, 0.109f);
    level(0.94f, 0.172f, 0.112f);
    level(0.95f, 0.179f, 0.118f);
    level(1.f, 0.179f, 0.118f);
    level(1.f, 0.163f, 0.103f);
    level(0.5f, 0.155f, 0.099f);
    level(0.08f, 0.120f, 0.077f);
    level(0.08f, 0.f, 0.f);
    addLoft(mesh, bowl, wicker);

    auto handle = Vector<Vec3> {};
    constexpr auto pieces = 14;

    for (auto piece = 0; piece <= pieces; ++piece)
    {
        auto angle = pi * (float) piece / (float) pieces;
        auto rise = std::pow(std::max(0.f, std::sin(angle)), 0.75f);
        handle.add({0.f,
                    (rim - 0.018f) * (1.f - rise),
                    std::cos(angle) * 0.168f});
    }

    addTube(mesh, handle, 0.0085f, 8, wicker);
}

void addSack(MeshData& mesh, std::uint32_t objectId)
{
    auto cloth = SurfaceStyle {0.72f, Medium::Cloth, objectId};

    // From the gathered end in the fist, over the shoulder and down the back.
    auto sack = LoftShape {};
    sack.sides = 22;
    sack.exponent = 2.3f;
    sack.smoothBelow = radians(75.f);

    sack.slices = {{{0.000f, 0.022f, -0.240f}, {0.f, 0.f}},
                   {{0.000f, 0.030f, -0.232f}, {0.022f, 0.022f}},
                   {{0.000f, 0.048f, -0.205f}, {0.030f, 0.026f}},
                   {{0.000f, 0.068f, -0.180f}, {0.021f, 0.019f}},
                   {{0.002f, 0.092f, -0.140f}, {0.040f, 0.032f}},
                   {{0.000f, 0.122f, -0.075f}, {0.072f, 0.055f}},
                   {{-0.006f, 0.138f, 0.005f}, {0.102f, 0.076f}},
                   {{-0.014f, 0.115f, 0.095f}, {0.130f, 0.100f}},
                   {{-0.022f, 0.050f, 0.170f}, {0.152f, 0.118f}},
                   {{-0.028f, -0.040f, 0.215f}, {0.166f, 0.126f}},
                   {{-0.030f, -0.130f, 0.225f}, {0.168f, 0.124f}},
                   {{-0.030f, -0.205f, 0.220f}, {0.150f, 0.105f}},
                   {{-0.030f, -0.245f, 0.215f}, {0.100f, 0.066f}},
                   {{-0.030f, -0.258f, 0.213f}, {0.f, 0.f}}};

    auto last = sack.slices.size() - 1;

    // Every slice is cut square to the line down the middle of the sack.
    for (auto index = 0; index <= last; ++index)
    {
        auto way = sack.slices[std::min(index + 1, last)].centre
                   - sack.slices[std::max(index - 1, 0)].centre;
        way.x = 0.f;

        auto& slice = sack.slices[index];
        slice.across = {1.f, 0.f, 0.f};
        slice.deep = cross(normalize(way), slice.across);
    }

    addLoft(mesh, sack, cloth);
}

void addSpoon(MeshData& mesh, std::uint32_t objectId)
{
    // From the tip of the bowl back along the handle.
    auto spoon = LoftShape {};
    spoon.sides = 10;
    spoon.smoothBelow = radians(75.f);

    auto cut = [&](float back, float height, float across, float deep)
    {
        spoon.slices.add(Slice {{0.f, height, back},
                                {across, deep},
                                {1.f, 0.f, 0.f},
                                {0.f, 1.f, 0.f}});
    };

    cut(-0.138f, 0.000f, 0.f, 0.f);
    cut(-0.136f, 0.000f, 0.0070f, 0.0018f);
    cut(-0.127f, -0.002f, 0.0140f, 0.0038f);
    cut(-0.112f, -0.003f, 0.0172f, 0.0050f);
    cut(-0.096f, -0.002f, 0.0145f, 0.0042f);
    cut(-0.084f, 0.001f, 0.0068f, 0.0030f);
    cut(-0.074f, 0.004f, 0.0034f, 0.0028f);
    cut(-0.030f, 0.006f, 0.0034f, 0.0028f);
    cut(0.020f, 0.002f, 0.0050f, 0.0024f);
    cut(0.050f, -0.001f, 0.0066f, 0.0022f);
    cut(0.056f, -0.001f, 0.f, 0.f);

    addLoft(mesh, spoon, {0.45f, Medium::Glass, objectId});
}

MeshData propMesh(Activity activity, std::uint32_t objectId)
{
    auto mesh = MeshData {};

    switch (activity)
    {
        case Activity::EatAtTable:
            addSpoon(mesh, objectId);
            break;
        case Activity::CarryTray:
            addTrayWithGlasses(mesh, objectId);
            break;
        case Activity::CarryBasket:
            addBasket(mesh, objectId);
            break;
        case Activity::CarrySack:
            addSack(mesh, objectId);
            break;
        case Activity::SitReading:
            addOpenBook(mesh, objectId);
            break;
        default:
            break;
    }

    return mesh;
}
} // namespace MissingFigure
