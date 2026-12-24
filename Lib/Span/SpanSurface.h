#pragma once

#include "SpanPattern.h"

namespace MissingFigure
{
// The back face is the one that ends up as the stair. The front looks out over the
// canal, and ends up underneath.
enum class SheetFace
{
    Back,
    Roll,
    Front
};

// Everything about the panel that a fold's progress decides.
struct SpanPose
{
    // Of the sheet along treads and along risers, up from level.
    float treadAngle = halfPi;
    float riserAngle = halfPi;

    // Each 0 to 1.
    float creaseInk = 0.f;
    float relief = 0.f;
    float straightening = 0.f;
};

// The folding sheet as a surface: where each point of it is, for any progress.
//
// `u` is metres from the left edge as seen on the back, on both faces, so it always
// points the same way. `v` is metres up the sheet from the hinge; on the roll it is
// metres over the top from back to front.
class SpanSurface
{
public:
    SpanSurface(const SpanPlan& planToUse, const SpanPattern& patternToUse);

    SpanPose poseAt(float progress) const;

    // The creature's contact frame in the world. Forward is always on along the way
    // up the back, over the roll and down the front, and right is always toward
    // greater u, so a walker keeps its heading and its handedness all the way.
    // Turns evenly across a crease.
    Frame frameAt(SheetFace face, float u, float v, float progress) const;

    // The same way round as one unbroken distance from the hinge on the back.
    float pathLength() const;
    Frame frameAlong(float u, float path, float progress) const;
    float toPath(SheetFace face, float v) const;

    float rollLength() const;

    // In the panel's own frame: x right of the middle, y up, z back from the water.
    // Below is on the front face, `relief` further out than the plain sheet.
    Vec3 pointAbove(const Vec2& sheet, const SpanPose& pose) const;
    Vec3 pointBelow(const Vec2& sheet, float relief, const SpanPose& pose) const;

    // `turn` runs from the back (0) to the front (1).
    Vec3 pointOnRoll(float u, float turn, const SpanPose& pose) const;

    // The furthest the folding sheet ever reaches past where it comes to rest.
    float overreach() const;

    static constexpr float creaseSoftness = 0.03f;

private:
    struct Profile
    {
        Vec2 above;
        Vec2 towardFront;
        Vec2 below;
    };

    SpanPose poseAt(float progress, float leaningAngle) const;
    float overreach(float leaningAngle) const;
    Profile profileAt(float v, float relief, const SpanPose& pose) const;
    bool isRiser(float v) const;
    float angleAt(float v, const SpanPose& pose) const;
    float softAngleAt(float v, const SpanPose& pose) const;
    float depthAt(float v) const;
    Vec3 toPanel(float u, const Vec2& profile) const;

    SpanPlan plan;
    SpanPattern pattern;

    // How far the whole leaf leans before the rows part. Chosen to clear the bank.
    float leaningAngle = 0.f;
};
} // namespace MissingFigure
