#pragma once

#include "TownMesh.h"

namespace MissingFigure
{
enum class TownGable
{
    // Straight up the roof, with a block at its peak.
    Spout,
    Stepped,

    // A tall middle between curved shoulders.
    Neck
};

struct TownHouse
{
    float width = 5.f;
    float depth = 7.f;
    float eaves = 5.2f;
    float ridge = 7.8f;
    TownGable gable = TownGable::Stepped;
    TownInk walls = TownInks::plaster;
    TownInk roof = TownInks::tiles;
    int seed = 0;

    // Whether the sides stand clear, and are to have windows.
    bool isOpenLeft = false;
    bool isOpenRight = false;
};

// The plot is at the middle of the front, and goes into the house.
void addTownHouse(TownMesh& mesh, const TownPlot& plot, const TownHouse& house);

// Houses wall to wall. The plot is at the row's start with the fronts to its right.
struct TownRow
{
    float length = 20.f;
    int count = 4;
    float depth = 7.f;
    int seed = 0;
};

void addTownRow(TownMesh& mesh, const TownPlot& plot, const TownRow& row);

// Low and wide, under a roof that comes down over its walls. The plot is at its
// middle, along the ridge.
struct TownFarm
{
    Vec2 half {5.f, 3.4f};
    float eaves = 3.f;
    float ridge = 6.6f;
    TownInk walls = TownInks::plaster;
    TownInk roof = TownInks::thatch;

    // Great doors in one end instead of windows and a chimney.
    bool isBarn = false;
};

void addTownFarm(TownMesh& mesh, const TownPlot& plot, const TownFarm& farm);

// A window with its frame and glazing bars; `isLit` counts only by night.
void addTownWindow(TownMesh& mesh,
                   const TownWallFace& wall,
                   float across,
                   float up,
                   const Vec2& size,
                   bool isLit);

// Two slopes along the plot from `from` to `to`, as thick as a hand, which reach
// `overhang` past the walls on every side.
struct TownRoof
{
    float from = 0.f;
    float to = 1.f;
    float half = 1.f;
    float eaves = 3.f;
    float ridge = 5.f;
    float overhang = 0.f;
};

void addTownRoof(TownMesh& mesh,
                 const TownPlot& plot,
                 const TownRoof& roof,
                 const TownInk& ink);
} // namespace MissingFigure
