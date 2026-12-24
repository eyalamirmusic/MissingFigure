#pragma once

#include "GardenShapes.h"

namespace MissingFigure
{
// Every piece has its origin on whatever it stands on, +y up.

struct TableShape
{
    // Along right and forward.
    float width = 1.5f;
    float depth = 1.48f;

    // To the top of the cloth.
    float height = 0.78f;
};

void addDiningTable(MeshData& mesh,
                    const TableShape& shape,
                    const SurfaceStyle& style);

// Shares the table's origin and lies over it with a fluted fall all round.
void addTableCloth(MeshData& mesh,
                   const TableShape& shape,
                   const SurfaceStyle& style);

inline constexpr auto chairSeatHeight = 0.46f;
inline constexpr auto chairWidth = 0.46f;
inline constexpr auto chairDepth = 0.44f;
inline constexpr auto chairBackHeight = 0.98f;

// Faces forward; the back stands behind the sitter.
void addChair(MeshData& mesh, const SurfaceStyle& style);

void addPlate(MeshData& mesh, const SurfaceStyle& style);
void addBottle(MeshData& mesh, const SurfaceStyle& style);
void addWineGlass(MeshData& mesh, const SurfaceStyle& style);

// A long loaf along right, with slashes across the crust.
void addLoaf(MeshData& mesh, const SurfaceStyle& style);
} // namespace MissingFigure
