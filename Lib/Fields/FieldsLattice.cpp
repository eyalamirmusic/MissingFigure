#include "FieldsLattice.h"

#include "FieldsLayout.h"

#include <algorithm>
#include <cmath>
#include <iterator>

namespace MissingFigure
{
namespace
{
// Of each level: straight edges, bowed ones, a silhouette, an eye, feathers.
constexpr float levelProgress[] = {0.f, 0.08f, 0.2f, 0.4f, 0.66f, 0.78f, 0.92f, 1.f};
} // namespace

const Vector<FieldsLattice::MeasuredJunction>& FieldsLattice::measured()
{
    // The study's V and W on even levels, its U and T on odd ones.
    static const auto junctions =
        Vector<MeasuredJunction> {{0, 0, {0.487f, 0.827f}},
                                  {1, 0, {0.603f, 0.827f}},
                                  {-1, 1, {0.415f, 0.731f}},
                                  {0, 1, {0.542f, 0.754f}},
                                  {0, 2, {0.455f, 0.656f}},
                                  {1, 2, {0.592f, 0.667f}},
                                  {-1, 3, {0.440f, 0.560f}},
                                  {0, 3, {0.547f, 0.580f}},
                                  {0, 4, {0.443f, 0.493f}},
                                  {1, 4, {0.562f, 0.510f}},
                                  {-1, 5, {0.452f, 0.389f}},
                                  {0, 5, {0.560f, 0.411f}},
                                  {0, 6, {0.433f, 0.328f}},
                                  {1, 6, {0.550f, 0.348f}},
                                  {-1, 7, {0.464f, 0.227f}},
                                  {0, 7, {0.572f, 0.246f}},
                                  {0, 8, {0.435f, 0.163f}},
                                  {1, 8, {0.539f, 0.183f}},
                                  {-1, 9, {0.465f, 0.060f}},
                                  {0, 9, {0.572f, 0.080f}}};

    return junctions;
}

float FieldsLattice::progressAt(int level)
{
    constexpr auto last = (int) std::size(levelProgress) - 1;
    return levelProgress[std::clamp(level, 0, last)];
}

FieldsLattice::FieldsLattice()
    : fields(progressAt)
{
    const auto& junctions = measured();

    for (auto level = 0; level <= lastMeasuredLevel; ++level)
    {
        const auto& left = junctions[2 * level];
        const auto& right = junctions[2 * level + 1];
        auto place =
            fields.junction(left.column, level).x / FieldLattice::drawnWidth;
        auto step = right.seen - left.seen;
        rows.add({left.seen - step * place, step});
    }
}

FieldsLattice::Row FieldsLattice::rowAt(int level) const
{
    auto nearest = level;

    while (nearest < 0)
        nearest += 2;

    while (nearest > lastMeasuredLevel)
        nearest -= 2;

    auto row = rows[nearest];
    row.start.y -= rowHeight * 0.5f * (float) (level - nearest);
    return row;
}

Vec2 FieldsLattice::toPicture(const Vec2& drawn) const
{
    auto level = drawn.y * 2.f;
    auto below = std::floor(level);
    auto share = level - below;
    auto low = rowAt((int) below);
    auto high = rowAt((int) below + 1);

    // Rows are not quite above one another. Eased, no edge kinks at a junction.
    auto start = lerp(low.start, high.start, smoothRamp(0.f, 1.f, share));
    start.y = std::lerp(low.start.y, high.start.y, share);
    auto step = lerp(low.step, high.step, smoothRamp(0.f, 1.f, share));
    return start + step * (drawn.x / FieldLattice::drawnWidth);
}

Vec2 FieldsLattice::junction(int column, int level) const
{
    return toPicture(fields.junction(column, level));
}

const FieldsLattice& fieldsLattice()
{
    static const auto lattice = FieldsLattice {};
    return lattice;
}

Vec3 fieldsRay(const Vec2& seen)
{
    static const auto camera = fieldsReferenceCamera();
    auto clip = Vec2 {2.f * seen.x - 1.f, 1.f - 2.f * seen.y};
    return camera.pointAt(clip, 1.f, FieldsLayout::printAspect)
           - camera.frame.position;
}
} // namespace MissingFigure
