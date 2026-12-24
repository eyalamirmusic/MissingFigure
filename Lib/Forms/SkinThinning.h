#pragma once

#include <Core/Maths.h>

namespace MissingFigure
{
// A closed skin that lies on two bodies at once. Its triangles go by corners, which
// are points told apart where two sides of a seam meet.
struct SkinToThin
{
    // For each point, in metres.
    Vector<Vec3> onFirst;
    Vector<Vec3> onSecond;
    Vector<char> isKept;

    // The point of each corner.
    Vector<int> pointOf;
    Vector<Array<int, 3>> triangles;
};

// Takes out points that hardly show on either body, sliding each along an edge into
// a neighbour, and leaves the triangles that remain. The skin stays closed, seams
// stay where they are, and no point ends further than `tolerance` from the flats
// that met in it.
void thinSkin(SkinToThin& skin, float tolerance);
} // namespace MissingFigure
