#pragma once

#include <Core/Maths.h>

#include <functional>

namespace MissingFigure
{
// Fields that become birds, after docs/studies/day-and-night.md. Every tile is the
// one outline: light birds fly right, and the dark ones between them are the same
// bird reflected left and moved half a row, so each flock is the other's gaps.
//
// Only two edges are drawn: the leading one, from a wing's tip to the beak, and the
// trailing one, from a wing's tip to the tail. All four sides of both colours are
// these two or their reflections.

// One step to the next tile of a row, and one to the next row. Any two will do.
struct FieldLattice
{
    float cellArea() const;

    // From the units the bird is drawn in, where a row is 1 high.
    Vec2 toPlane(const Vec2& drawn) const;

    static constexpr auto drawnWidth = 1.12f;

    Vec2 across {drawnWidth, 0.f};
    Vec2 along {0.f, 1.f};
};

enum class FieldColour
{
    Light,
    Dark
};

struct FieldAddress
{
    int column = 0;
    int row = 0;
    FieldColour colour = FieldColour::Light;
};

struct FieldTile
{
    bool isLight() const { return address.colour == FieldColour::Light; }

    FieldAddress address;

    // Of its least changed corner.
    float progress = 0.f;

    // Where four tiles meet: the bird's beak, tail and the ends of its wings.
    Vec2 beak;
    Vec2 tail;
    Vec2 upperWing;
    Vec2 lowerWing;

    // Counter-clockwise, always fieldOutlineSize() points and the same ones for the
    // same place on the bird. Neighbours have the very same points along the edge
    // they share.
    Vector<Vec2> outline;
};

int fieldOutlineSize();

// Junctions lie on levels, two to a row: the light tiles of row r reach from level
// 2r to 2r + 2 and the dark ones from 2r - 1 to 2r + 1.
class FieldTiling
{
public:
    // From 0, a plain field, to 1, a bird.
    using ProgressAtLevel = std::function<float(int level)>;

    explicit FieldTiling(ProgressAtLevel progressToUse,
                         const FieldLattice& latticeToUse = {});

    FieldTile tile(const FieldAddress& address) const;
    Vec2 junction(int column, int level) const;

    const FieldLattice& lattice() const { return fieldLattice; }

    // The level a tile's beak and tail lie on.
    static int middleLevel(const FieldAddress& address);

private:
    float progressAt(int level) const;
    Vec2 drawnJunction(int column, int level) const;
    Vector<Vec2> leadingEdge(int column, int lowerLevel) const;
    Vector<Vec2> trailingEdge(int column, int upperLevel) const;

    ProgressAtLevel progressAtLevel;
    FieldLattice fieldLattice;
};

// Three indices to a triangle, counter-clockwise like the outline. All the tiles of
// one row and colour have the same ones.
Vector<int> triangulateField(const Vector<Vec2>& outline);

float smoothRamp(float from, float to, float value);
} // namespace MissingFigure
