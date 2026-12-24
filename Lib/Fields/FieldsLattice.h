#pragma once

#include "FieldTile.h"

namespace MissingFigure
{
// The fields that become birds, where the print has them: section 5 of
// docs/studies/day-and-night.md. The lattice belongs to the picture, 0 to 1 from the
// top left inside its border, and not to the ground: its rows stay as high all the
// way up, so whatever is to fill them has to leave the land.
//
// Levels count up from the near corners of the first light field, two to a row; the
// dark birds' beaks are on the even ones and the light birds' on the odd.
class FieldsLattice
{
public:
    FieldsLattice();

    // Its outlines are in the units the bird is drawn in, for toPicture().
    const FieldTiling& tiling() const { return fields; }

    // One map for the whole picture, so edges shared by two tiles stay shared.
    Vec2 toPicture(const Vec2& drawn) const;

    Vec2 junction(int column, int level) const;
    static float progressAt(int level);

    struct MeasuredJunction
    {
        int column = 0;
        int level = 0;
        Vec2 seen;
    };

    static const Vector<MeasuredJunction>& measured();

    // The highest level the study measures. Above it the rows repeat.
    static constexpr auto lastMeasuredLevel = 9;
    static constexpr auto rowHeight = 0.166f;

private:
    // Where column 0 is at one height, and one step to the next column.
    struct Row
    {
        Vec2 start;
        Vec2 step;
    };

    Row rowAt(int level) const;

    FieldTiling fields;
    Vector<Row> rows;
};

const FieldsLattice& fieldsLattice();

// From the reference eye through a place in the picture, one metre deep.
Vec3 fieldsRay(const Vec2& seen);
} // namespace MissingFigure
