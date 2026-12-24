#include "FieldMarks.h"

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
namespace
{
constexpr auto furrowWidth = 0.024f;
constexpr auto featherWidth = 0.015f;
constexpr auto eyeRadius = 0.019f;

// Clear of the tile's edge, which has a line of its own.
constexpr auto edgeMargin = 0.03f;
constexpr auto shortestFurrow = 0.08f;

// The tip is kept off the wing's edge: joined to its notch, a line reads as more of
// the neighbour's ink and breaks the silhouette.
struct Feather
{
    Vec2 tip;
    Vec2 root;
};

// From the light bird's beak, in the units it is drawn in.
constexpr Vec2 eyeFromBeak {-0.175f, 0.025f};
constexpr Feather feathers[] = {{{-1.42f, 0.318f}, {-1.14f, 0.365f}},
                                {{-1.27f, 0.243f}, {-0.99f, 0.290f}},
                                {{-1.12f, 0.168f}, {-0.84f, 0.215f}},
                                {{-1.15f, -0.287f}, {-0.93f, -0.300f}},
                                {{-1.00f, -0.212f}, {-0.79f, -0.222f}}};

Vec2 fromBeak(const FieldTile& tile, const FieldLattice& lattice, const Vec2& offset)
{
    return tile.beak
           + lattice.toPlane({tile.isLight() ? offset.x : -offset.x, offset.y});
}

float cross(const Vec2& a, const Vec2& b)
{
    return a.x * b.y - a.y * b.x;
}

// Where the line enters and leaves the outline by turns, in lengths of `direction`.
Vector<float> crossings(const Vector<Vec2>& outline,
                        const Vec2& through,
                        const Vec2& direction)
{
    auto result = Vector<float> {};

    for (auto index = 0; index < outline.size(); ++index)
    {
        auto from = outline[index] - through;
        auto to = outline[(index + 1) % outline.size()] - through;
        auto fromSide = cross(direction, from);
        auto toSide = cross(direction, to);

        if ((fromSide > 0.f) == (toSide > 0.f))
            continue;

        auto point = lerp(from, to, fromSide / (fromSide - toSide));
        result.add(dot(point, direction) / dot(direction, direction));
    }

    std::sort(result.begin(), result.end());
    return result;
}
} // namespace

Vector<FieldStroke> fieldFurrows(const FieldTile& tile, const FieldLattice& lattice)
{
    auto result = Vector<FieldStroke> {};
    auto unit = length(lattice.along);
    auto width =
        furrowWidth * unit * (1.f - smoothRamp(0.35f, 0.75f, tile.progress));

    if (width < furrowWidth * unit * 0.2f)
        return result;

    auto side = tile.beak - tile.lowerWing;
    auto direction = side * (1.f / length(side));
    auto height = tile.upperWing - tile.lowerWing;
    auto count = tile.isLight() ? 10 : 8;
    auto margin = edgeMargin * unit;

    for (auto furrow = -count; furrow < 2 * count; ++furrow)
    {
        auto through =
            tile.lowerWing + height * (((float) furrow + 0.5f) / (float) count);
        auto ends = crossings(tile.outline, through, direction);

        for (auto index = 0; index + 1 < ends.size(); index += 2)
        {
            auto from = ends[index] + margin;
            auto to = ends[index + 1] - margin;

            if (to - from > shortestFurrow * unit)
                result.add(
                    {through + direction * from, through + direction * to, width});
        }
    }

    return result;
}

Vector<FieldStroke> featherLines(const FieldTile& tile, const FieldLattice& lattice)
{
    auto result = Vector<FieldStroke> {};
    auto grown = smoothRamp(0.72f, 0.97f, tile.progress);

    // Shorter ones are only specks.
    if (grown < 0.35f)
        return result;

    for (const auto& feather: feathers)
        result.add({fromBeak(tile, lattice, feather.tip),
                    fromBeak(tile, lattice, lerp(feather.tip, feather.root, grown)),
                    featherWidth * length(lattice.along)});

    return result;
}

FieldEye fieldEye(const FieldTile& tile, const FieldLattice& lattice)
{
    auto opened = smoothRamp(0.55f, 0.75f, tile.progress);

    if (opened < 0.4f)
        return {};

    return {fromBeak(tile, lattice, eyeFromBeak),
            eyeRadius * length(lattice.along) * opened};
}
} // namespace MissingFigure
