#pragma once

#include "FieldTile.h"

namespace MissingFigure
{
// What is cut or drawn inside a tile, in the plane the tile lies in.

// Straight, widest in the middle and pointed at both ends.
struct FieldStroke
{
    Vec2 from;
    Vec2 to;
    float width = 0.f;
};

// Ploughed along one side of the field, thinning as it turns into a bird.
Vector<FieldStroke> fieldFurrows(const FieldTile& tile, const FieldLattice& lattice);

// Growing forward along the wings, last of all.
Vector<FieldStroke> featherLines(const FieldTile& tile, const FieldLattice& lattice);

// A radius of 0 until the bird has an eye.
struct FieldEye
{
    Vec2 centre;
    float radius = 0.f;
};

FieldEye fieldEye(const FieldTile& tile, const FieldLattice& lattice);
} // namespace MissingFigure
