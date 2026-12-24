#include "FieldsLand.h"

#include <algorithm>
#include <cmath>
#include <functional>

namespace MissingFigure
{
namespace
{
Vec3 placed(const Vec2& place, float height, float side)
{
    return {place.x * side, height, place.y};
}

// Strokes on the near water; the far bends are left bare.
FieldsInk waterInk(float z, float side)
{
    auto isBare = FieldsLayout::eyeOverGround.y - z > fieldsPlan(1000.f);
    auto isDay = side < 0.f;

    if (isBare)
        return {.value = isDay ? fieldsPaper : fieldsBlack, .objectId = waterObject};

    return {isDay ? 0.86f : 0.035f, Medium::Woodcut, waterObject};
}

// A strip from bank to bank for each point of either, so no bend is cut short.
void addWater(MeshData& mesh, float side)
{
    constexpr auto acrossPieces = 6;
    const auto& layout = fieldsLayout();
    auto rows = Vector<float> {};

    for (const auto* bank: {&layout.innerBank, &layout.outerBank})
        for (const auto& point: bank->points)
            rows.add(point.y);

    std::sort(rows.begin(), rows.end(), std::greater {});

    auto pointAt = [&](float z, int piece)
    {
        auto share = (float) piece / (float) acrossPieces;
        auto x = std::lerp(layout.innerBank.xAt(z), layout.outerBank.xAt(z), share);
        return placed({x, z}, layout.waterHeightAt({x, z}), side);
    };

    for (auto row = 0; row + 1 < rows.size(); ++row)
    {
        auto south = rows[row];
        auto north = rows[row + 1];

        if (south - north < 1.e-3f)
            continue;

        auto ink = waterInk(north, side);

        for (auto piece = 0; piece < acrossPieces; ++piece)
        {
            auto first = mesh.vertices.size();
            addFieldsFace(mesh,
                          {pointAt(south, piece),
                           pointAt(south, piece + 1),
                           pointAt(north, piece + 1),
                           pointAt(north, piece)},
                          {0.f, 1.f, 0.f},
                          ink);

            // One sheet of marks for the whole river.
            for (auto index = first; index < mesh.vertices.size(); ++index)
            {
                auto& vertex = mesh.vertices[index];
                vertex.surface = {vertex.position.x, -vertex.position.z};
                vertex.normal = {0.f, 1.f, 0.f};
            }
        }
    }
}

// From under the water, over the crest, to under the land. The land runs in below
// it as far as the bank's own line.
Vector<Vec3> dikeSection(const RiverDike& dike, float side)
{
    auto rim = fieldsLayout().heightAt(dike.waterside);
    auto crest = rim + dike.height;
    auto toWater = (dike.waterside - dike.crestNear) * 0.15f;

    return {placed(dike.waterside + toWater, rim - 1.6f, side),
            placed(dike.waterside, rim + 0.02f, side),
            placed(dike.crestNear, crest, side),
            placed(dike.crestFar, crest, side),
            placed(dike.foot, rim - 0.5f, side)};
}

void addDike(MeshData& mesh, const Vector<RiverDike>& dikes, float side)
{
    // Waterline, slope, the road on the crest and the slope to the land. Flat, for
    // marks would break up into beads on faces as narrow as these.
    const float byDay[] = {fieldsBlack, 0.8f, 0.88f, fieldsGrey};
    const float byNight[] = {fieldsBlack, 0.12f, fieldsGrey, fieldsBlack};

    for (auto index = 0; index + 1 < dikes.size(); ++index)
    {
        auto from = dikeSection(dikes[index], side);
        auto to = dikeSection(dikes[index + 1], side);

        for (auto strip = 0; strip + 1 < from.size(); ++strip)
        {
            auto along = normalize(to[strip] - from[strip]);
            auto outward = cross(along, from[strip + 1] - from[strip]);

            if (outward.y < 0.f)
                outward = outward * -1.f;

            addFieldsFace(mesh,
                          {from[strip], to[strip], to[strip + 1], from[strip + 1]},
                          outward,
                          {.value = side < 0.f ? byDay[strip] : byNight[strip],
                           .objectId = dikeObject,
                           .marksAlong = {along.x, along.z}});
        }
    }
}

// Far enough below the fields never to fight with them; it closes the hairline gaps
// where one field meets two.
void addUnderlay(MeshData& mesh, float side)
{
    constexpr auto rings = 14;
    constexpr auto sectors = 24;

    auto pointAt = [&](int ring, int sector)
    {
        auto radius = ring == 0 ? 0.f : 60.f * std::pow(1.55f, (float) (ring - 1));
        auto angle = pi * ((float) sector / (float) sectors - 0.5f);
        auto place = Vec2 {std::cos(angle), std::sin(angle)} * radius;
        auto depth = 3.f + radius * 0.004f;
        auto height = fieldsLayout().waterHeightAt(place) - depth;
        return placed(place, height, side);
    };

    for (auto ring = 0; ring + 1 < rings; ++ring)
        for (auto sector = 0; sector < sectors; ++sector)
            addFieldsFace(
                mesh,
                {pointAt(ring, sector),
                 pointAt(ring + 1, sector),
                 pointAt(ring + 1, sector + 1),
                 pointAt(ring, sector + 1)},
                {0.f, 1.f, 0.f},
                {.value = side < 0.f ? fieldsGrey : 0.2f, .objectId = landObject});
}
} // namespace

void addFieldsRivers(MeshData& mesh)
{
    const auto& layout = fieldsLayout();

    for (auto side: {-1.f, 1.f})
    {
        addUnderlay(mesh, side);
        addWater(mesh, side);
        addDike(mesh, layout.innerDike, side);
        addDike(mesh, layout.outerDike, side);
    }
}
} // namespace MissingFigure
