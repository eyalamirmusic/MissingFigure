#pragma once

#include <Core/MeshData.h>

namespace MissingFigure
{
// The print's flat inks.
constexpr auto fieldsPaper = 0.95f;
constexpr auto fieldsGrey = 0.58f;
constexpr auto fieldsBlack = 0.03f;

struct FieldsInk
{
    // The mean tone a level surface comes out with, whatever the medium does.
    float value = fieldsGrey;

    // Woodcut rules the tone in black and paper; Paper leaves it flat.
    Medium medium = Medium::Paper;
    std::uint32_t objectId = 1;
    Vec2 marksAlong {1.f, 0.f};
};

// Straight down, so that level ground and the sky keep exactly the tones they are
// given, and night can lie beside day under the one light.
constexpr auto fieldsTowardLight = Vec3 {0.f, 1.f, 0.f};

float fieldsVertexTone(const FieldsInk& ink);

// From 0 to 1, always the same for the same three numbers.
float fieldsRandom(int x, int y, int salt);

// A flat convex face, its corners in either order; `outward` picks its front.
void addFieldsFace(MeshData& mesh,
                   const Vector<Vec3>& corners,
                   const Vec3& outward,
                   const FieldsInk& ink);

// Sides and top between two level rings of as many corners. Closed but for its
// underside, which is meant to stand in the ground.
void addFieldsMass(MeshData& mesh,
                   const Vector<Vec3>& low,
                   const Vector<Vec3>& high,
                   const FieldsInk& ink);

// Convex outlines on the ground.
using GroundOutline = Vector<Vec2>;

// The part with dot(normal, place) no more than `limit`; empty if there is none.
GroundOutline
    clipOutline(const GroundOutline& outline, const Vec2& normal, float limit);

// Below zero for an outline that is counter-clockwise from above.
float outlineArea(const GroundOutline& outline);
} // namespace MissingFigure
