#include "FieldMarks.h"
#include "FieldsLand.h"
#include "FieldsLattice.h"

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
namespace
{
constexpr auto skySectors = 24;
constexpr auto skyBands = 10;
constexpr auto skyFoot = -0.08f;
constexpr auto dayStrokes = 90;

// `turn` runs from north, below zero, to south; `rise` up from the horizon.
Vec3 skyPoint(float turn, float rise, float radius, float side)
{
    auto level = std::cos(rise) * radius;
    return {side * std::cos(turn) * level,
            std::sin(rise) * radius,
            std::sin(turn) * level};
}

void addPatch(MeshData& mesh, const Vector<Vec3>& corners, float value)
{
    auto middle = (corners[0] + corners[2]) * 0.5f;
    auto first = mesh.vertices.size();
    addFieldsFace(
        mesh, corners, middle * -1.f, {.value = value, .objectId = skyObject});

    // Lit like level paper.
    for (auto index = first; index < mesh.vertices.size(); ++index)
        mesh.vertices[index].normal = fieldsTowardLight;
}

void addHalf(MeshData& mesh, float side)
{
    constexpr auto radius = FieldsLayout::skyRadius;
    auto value = side < 0.f ? fieldsPaper : fieldsBlack * 0.6f;

    for (auto sector = 0; sector < skySectors; ++sector)
    {
        auto from = pi * ((float) sector / (float) skySectors - 0.5f);
        auto to = pi * ((float) (sector + 1) / (float) skySectors - 0.5f);

        for (auto band = 0; band < skyBands; ++band)
        {
            auto riseAt = [](int edge)
            { return std::lerp(skyFoot, halfPi, (float) edge / (float) skyBands); };

            auto low = riseAt(band);
            auto high = riseAt(band + 1);
            addPatch(mesh,
                     {skyPoint(from, low, radius, side),
                      skyPoint(to, low, radius, side),
                      skyPoint(to, high, radius, side),
                      skyPoint(from, high, radius, side)},
                     value);
        }
    }
}

struct SkyStroke
{
    Vec3 at(float share, float aside) const
    {
        // Those in the print are level in its picture, which looks north; the rest
        // keep their height above the horizon.
        auto isInPrint = turn < -0.25f * pi;
        auto own = std::lerp(from, to, share);
        auto bend = isInPrint ? std::sin(own) / std::sin(turn) : 1.f;
        auto height = std::atan(std::tan(rise) * bend) + aside;
        return skyPoint(own, height, FieldsLayout::skyRadius * 0.95f, -1.f);
    }

    float turn = 0.f;
    float rise = 0.f;
    float from = 0.f;
    float to = 0.f;
};

void addStroke(MeshData& mesh, int index)
{
    auto stroke = SkyStroke {};
    stroke.turn = std::lerp(-halfPi, halfPi, fieldsRandom(index, 2, 5));
    stroke.rise = 0.045f + 0.5f * std::pow(fieldsRandom(index, 1, 5), 1.3f);

    // The strokes keep out of the birds' way, who are fewer just over the horizon.
    auto flockReach = stroke.rise < 0.11f ? 0.36f : 0.75f;
    auto reach = 0.05f + 0.09f * fieldsRandom(index, 3, 5);
    stroke.from = std::max(stroke.turn - reach, -halfPi + flockReach);
    stroke.to = std::min(stroke.turn + reach, halfPi - flockReach);

    if (stroke.to - stroke.from < reach)
        return;

    // In three pieces, as the arch of a long one is not quite flat.
    auto half = 0.0008f + 0.0008f * fieldsRandom(index, 4, 5);
    const float shares[] = {0.f, 0.3f, 0.7f, 1.f};
    const float halves[] = {half * 0.5f, half, half, half * 0.5f};

    for (auto piece = 0; piece < 3; ++piece)
        addPatch(mesh,
                 {stroke.at(shares[piece], -halves[piece]),
                  stroke.at(shares[piece + 1], -halves[piece + 1]),
                  stroke.at(shares[piece + 1], halves[piece + 1]),
                  stroke.at(shares[piece], halves[piece])},
                 fieldsBlack);
}

// The lattice of the flocks, carried on over the top of the sky and down to the
// southern horizon in rows of the same height. Its lowest rows lie behind the
// flocks' own.
class SkyFlock
{
public:
    explicit SkyFlock(MeshData& meshToUse)
        : mesh(meshToUse)
    {
    }

    void addAll()
    {
        for (auto level = lowestLevel; level <= highestLevel; ++level)
        {
            auto isLight = level % 2 != 0;
            auto colour = isLight ? FieldColour::Light : FieldColour::Dark;
            auto row = isLight ? (level - 1) / 2 : level / 2;

            // Over the seam both colours close; past it each is alone in the
            // other's sky, and some are ahead of the rest.
            auto ahead = isLight ? 1 : -1;

            for (auto column = -1; column <= 1; ++column)
                addBird({column, row, colour});

            if (level <= FieldsLattice::lastMeasuredLevel + 1)
                continue;

            auto draw = fieldsRandom(level, 1, 11);

            if (draw < 0.6f)
                addBird({2 * ahead, row, colour});

            if (draw < 0.22f)
                addBird({3 * ahead, row, colour});
        }
    }

private:
    // Shares of the sky's distance, far enough apart for depth to tell them where the
    // near plane is close.
    static constexpr auto birdNearness = 0.985f;
    static constexpr auto markNearness = 0.965f;

    static Vec3 place(const Vec2& drawn, float nearness)
    {
        auto ray = fieldsRay(fieldsLattice().toPicture(drawn));

        // Up the seam and out from it, rather than across a flat picture, which has
        // no top.
        auto up = ray.y;
        auto out = std::atan(ray.x);
        auto toward = Vec3 {std::sin(out),
                            std::cos(out) * std::sin(up),
                            -std::cos(out) * std::cos(up)};

        // From the reference eye.
        auto radius = FieldsLayout::skyRadius * nearness;
        auto eye = fieldsReferenceCamera().frame.position;
        auto ahead = dot(eye, toward);
        auto distance =
            std::sqrt(ahead * ahead + radius * radius - dot(eye, eye)) - ahead;
        return eye + toward * distance;
    }

    std::uint32_t addPoint(const Vec2& drawn, float tone, float nearness)
    {
        auto vertex = MeshVertex {};
        vertex.position = place(drawn, nearness);
        vertex.normal = fieldsTowardLight;
        vertex.markDirection = {1.f, 0.f, 0.f};
        vertex.surface = drawn * 1000.f;
        vertex.tone = tone;
        vertex.mediumId = (std::uint32_t) Medium::Paper;
        vertex.objectId = skyObject;
        return mesh.addVertex(vertex);
    }

    void addBird(const FieldAddress& address)
    {
        const auto& tiling = fieldsLattice().tiling();
        auto tile = tiling.tile(address);
        auto paper = tile.isLight() ? fieldsPaper : fieldsBlack * 0.6f;
        auto cuts = tile.isLight() ? fieldsBlack * 0.6f : fieldsPaper;

        addOutline(tile.outline, paper, birdNearness);

        // In its own sky, and low where the flocks are, its marks would be specks.
        auto isLost = address.column * (tile.isLight() ? 1 : -1) < 0
                      && address.row <= 5;

        if (isLost)
            return;

        for (const auto& feather: featherLines(tile, tiling.lattice()))
        {
            auto along = feather.to - feather.from;
            auto side = Vec2 {-along.y, along.x}
                        * (0.5f * feather.width / length(along));
            auto middle = feather.from + along * 0.5f;
            addOutline({feather.from, middle - side, feather.to, middle + side},
                       cuts,
                       markNearness);
        }

        auto eye = fieldEye(tile, tiling.lattice());
        auto round = Vector<Vec2> {};

        for (auto corner = 0; corner < 10; ++corner)
        {
            auto angle = twoPi * (float) corner / 10.f;
            round.add(eye.centre
                      + Vec2 {std::cos(angle), std::sin(angle)} * eye.radius);
        }

        addOutline(round, cuts, markNearness);
    }

    void addOutline(const Vector<Vec2>& outline, float tone, float nearness)
    {
        auto first = (std::uint32_t) mesh.vertices.size();

        for (const auto& point: outline)
            addPoint(point, tone, nearness);

        auto triangles = triangulateField(outline);

        for (auto corner = 0; corner < triangles.size(); corner += 3)
            mesh.addTriangle(first + (std::uint32_t) triangles[corner],
                             first + (std::uint32_t) triangles[corner + 1],
                             first + (std::uint32_t) triangles[corner + 2]);
    }

    // The first row over the horizon, and past the one in the south.
    static constexpr auto lowestLevel = 7;
    static constexpr auto highestLevel = 47;

    MeshData& mesh;
};
} // namespace

// Two inks and nothing between: where they meet over the middle, the paper closes
// into white birds and black ones open out into the night. By day there are a few
// long black strokes, none of them low down.
void addFieldsSky(MeshData& mesh)
{
    addHalf(mesh, -1.f);
    addHalf(mesh, 1.f);
    SkyFlock {mesh}.addAll();

    for (auto index = 0; index < dayStrokes; ++index)
        addStroke(mesh, index);
}
} // namespace MissingFigure
