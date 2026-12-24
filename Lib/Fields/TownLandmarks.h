#pragma once

#include "TownMesh.h"

namespace MissingFigure
{
// The plot is at the middle of the tower and goes to the apse, whose foremost corner
// is `length` away. The tip of the spire is the highest point.
struct TownChurch
{
    float length = 23.f;
    float spireHeight = 20.8f;

    static constexpr auto towerHalf = 2.6f;
    static constexpr auto aisleHalf = 4.4f;
};

void addTownChurch(TownMesh& mesh, const TownPlot& plot, const TownChurch& church);

// The plot is at its middle and goes into the wind.
struct TownMill
{
    float radius = 3.25f;
    float height = 10.4f;
};

void addTownMill(TownMesh& mesh, const TownPlot& plot, const TownMill& mill);

enum class TownBoatKind
{
    // Moored, its sail furled along the boom.
    Moored,

    // Under way behind the tug, deep with cargo.
    Barge,
    Tug
};

// The plot is on the water, going to the bow.
struct TownBoat
{
    float length = 11.f;
    TownBoatKind kind = TownBoatKind::Moored;
};

void addTownBoat(TownMesh& mesh, const TownPlot& plot, const TownBoat& boat);

struct TownTree
{
    float height = 7.f;
    bool isPoplar = false;
};

void addTownTree(TownMesh& mesh, const Vec3& foot, const TownTree& tree);
} // namespace MissingFigure
