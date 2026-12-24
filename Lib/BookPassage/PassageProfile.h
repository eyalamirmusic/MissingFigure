#pragma once

#include "PassagePath.h"

#include <Core/MeshData.h>

namespace MissingFigure
{
// The flight and the book as one family: the same twenty pieces, each with the same
// corners, wherever the way is cut across. Two boards hold seventeen layers of pages
// and a binding goes round their back. At the court three layers lie flush in each
// riser, the upper board is the top step and the binding a newel behind it.
enum class PieceKind
{
    LowerBoard,
    Pages,
    UpperBoard,
    Binding
};

constexpr auto pageLayerCount = 17;
constexpr auto passagePieceCount = pageLayerCount + 3;
constexpr auto bindingPiece = passagePieceCount - 1;
constexpr auto upperBoardPiece = passagePieceCount - 2;

PieceKind pieceKind(int piece);

// Every step of the stair is this many layers high.
constexpr auto layersPerStep = 3;
constexpr auto passageStepCount = 7;

// Corners in metres, x into the stone from the foot and y up; counter-clockwise for
// someone walking to the desk.
using PieceOutline = Vector<Vec2>;

PieceOutline pieceOutline(int piece, float along);

// How much of an outline's side is seen as what: the marks are measured up a front,
// into a tread and round the binding.
enum class SideKind
{
    Front,
    Tread,
    Under,
    Back,
    Round
};

SideKind sideKind(int piece, int side);

// Of the side from corner `side` to the next, at its beginning or its end.
float sideTone(int piece, int side, bool isAtEnd, float along);
float endTone(int piece, float along);

// Stone, then grain with a few lines left, then paper or cloth. No two pieces change
// over at the same place.
Medium pieceMedium(int piece, float along);

// How far past passageLength a piece runs, into the drawn book: its pages begin a
// little inside its boards.
float pieceOverrun(int piece);

// How deep the whole is, from the foot to the back of the binding.
float passageDepth(float along);

// -1 to 1, the same for the same seed.
float unevenness(int seed);
} // namespace MissingFigure
