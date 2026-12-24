#pragma once

#include "CourtBuilder.h"

namespace MissingFigure
{
// All in the study's frame and units: one unit is a stair rise.
constexpr auto courtGround = -9.f;
constexpr auto courtFooting = -9.5f;
constexpr auto courtCeiling = 35.75f;
constexpr auto courtBackWall = -6.75f;
constexpr auto readerFloor = 18.25f;

// The face of the wall under the right flight, and the curve at its foot, which the near
// landing hides from the opening view.
constexpr auto recessWall = 2.75f;
constexpr auto recessRadius = 1.8f;

// The diners' ground, the player's path along its foot, and the curve between them. It
// begins past the diners' platform and runs to the end of the path's landing.
constexpr auto gardenWall = 12.5f;
constexpr auto gardenPath = 3.25f;
constexpr auto gardenRadius = 1.8f;
constexpr auto gardenCoveStart = 21.8f;

// The way out to the tree garden, through the back wall and the vault's end, which
// stands `inset` proud of the wall all round so that the two never share a face.
inline Outline treeArchOpening(float inset = 0.f)
{
    return archOpening(
        -3.8f + inset, 6.4f - inset, 9.5f + inset, 17.18f - inset);
}

// The door at the end of the room behind the reader, set back in the dark wall: that
// far, what lies beyond is out of sight through the garden's arch. The opening is a
// hair wider and higher than the leaf.
constexpr auto bookDoorFace = 11.6f;
constexpr auto bookDoorMiddle = -3.4f;
constexpr auto bookDoorHalfWidth = 1.83f;
constexpr auto bookDoorHeight = 6.58f;

// (z, y), down to under the sill.
inline Outline bookDoorOpening()
{
    return rectangle({bookDoorMiddle - bookDoorHalfWidth, readerFloor - 0.15f},
                     {bookDoorMiddle + bookDoorHalfWidth,
                      readerFloor + bookDoorHeight});
}

void addCourtStairs(CourtBuilder& builder);
void addCourtWalls(CourtBuilder& builder);
void addCourtOpenings(CourtBuilder& builder);
void addCourtRails(CourtBuilder& builder);
void addCourtSurroundings(CourtBuilder& builder);
void addBookDoor(CourtBuilder& builder);

// The surfaces to walk on and the places to stand, in metres.
void addCourtSurfaces(CourtLayout& layout);
void addCourtAnchors(CourtLayout& layout);
} // namespace MissingFigure
