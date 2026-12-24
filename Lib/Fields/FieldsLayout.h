#pragma once

#include <Core/CameraView.h>

#include <string>

namespace MissingFigure
{
// The land of Day and Night, after section 7 of docs/studies/day-and-night.md, in
// world metres. The study's plan is enlarged by planScale so that people and houses,
// drawn small to suit a level camera, return to life size.
//
// A Vec2 here is a place on the ground: x to the right, y the world's z. The land is
// symmetric, so all places are on the night side, x above 0, and mirroredAcross()
// takes them to the day side. The river road, the dikes and the town are repeated
// there; only the inks are exchanged.
constexpr auto fieldsPlanScale = 1.3f;

constexpr Vec2 fieldsPlan(float x, float z)
{
    return {x * fieldsPlanScale, z * fieldsPlanScale};
}

constexpr float fieldsPlan(float metres)
{
    return metres * fieldsPlanScale;
}

constexpr Vec2 mirroredAcross(const Vec2& place)
{
    return {-place.x, place.y};
}

struct FieldsLandmark
{
    std::string name;

    // On the night side.
    Vec3 position;

    // In the print: 0 to 1 from the top left, inside its border.
    Vec2 seenByDay;
    Vec2 seenByNight;

    // Picture heights.
    float allowed = 0.01f;
};

// A bank from south to north, its z falling all the way.
struct RiverBank
{
    // Straight between points.
    float xAt(float z) const;

    Vector<Vec2> points;
};

struct RiverDike
{
    // The bank's own line, then the inner edge of the crest, its outer edge and the
    // foot on the land.
    Vec2 waterside;
    Vec2 crestNear;
    Vec2 crestFar;
    Vec2 foot;

    // Of the crest over the land.
    float height = 0.f;
};

struct FieldsLayout
{
    // The ridge, and the far rim that brings the edge of the world up to the
    // reference eye, so that its horizon is where the print has it.
    float heightAt(const Vec2& place) const;
    float waterHeightAt(const Vec2& place) const;

    // Whether heightAt() may bend here.
    bool isOnRidge(const Vec2& place) const;

    // On the side of the river toward the middle of the picture, then beyond it.
    RiverBank innerBank;
    RiverBank outerBank;

    // One for each point of the bank.
    Vector<RiverDike> innerDike;
    Vector<RiverDike> outerDike;

    Vector<FieldsLandmark> landmarks;

    // Where four fields meet in the front, and where the print has it. These are
    // not mirrored.
    Vector<FieldsLandmark> frontCorners;

    // Counter-clockwise from above.
    Vector<Vec2> townIsland;

    static constexpr auto waterDepth = 0.6f;

    // Where both roads meet, and the way each goes: `right` along the right road,
    // `left` along the left one.
    static constexpr auto apex = fieldsPlan(0.f, -73.5f);
    static Vec2 frontPlace(float right, float left);

    // Distances of the front field borders along the two roads, from the apex.
    static constexpr float rightBorders[] = {
        0.f, fieldsPlan(16.f), fieldsPlan(38.5f), fieldsPlan(60.f)};
    static constexpr float leftBorders[] = {
        0.f, fieldsPlan(21.5f), fieldsPlan(53.5f), fieldsPlan(60.f)};

    static constexpr auto roadWidth = fieldsPlan(3.f);
    static constexpr auto churchTower = fieldsPlan(102.f, -105.5f);
    static constexpr auto churchApse = fieldsPlan(89.f, -93.5f);
    static constexpr auto spireHeight = fieldsPlan(16.f);
    static constexpr auto mill = fieldsPlan(52.5f, -93.f);
    static constexpr auto millHeight = fieldsPlan(8.f);
    static constexpr auto millRadius = fieldsPlan(2.5f);
    static constexpr auto bridgeTownEnd = fieldsPlan(107.f, -105.5f);
    static constexpr auto bridgeLandEnd = fieldsPlan(160.f, -144.f);
    static constexpr auto roadTop = fieldsPlan(57.f, -123.f);

    // A low swell across the middle, behind the last true fields, where they are to
    // rise into birds.
    static constexpr auto ridgeMiddle = fieldsPlan(0.f, -160.f);
    static constexpr auto ridgeReach = fieldsPlan(62.f, 27.f);
    static constexpr auto ridgeHeight = 5.f;

    static constexpr auto eyeHeight = fieldsPlan(109.7f);
    static constexpr auto eyeOverGround = fieldsPlan(0.f, 45.f);

    // From the origin: where the rim starts to rise, where it is level again, and
    // the sky.
    static constexpr auto rimStart = 8000.f;
    static constexpr auto rimEnd = 13000.f;
    static constexpr auto skyRadius = 15000.f;

    // Beyond the sky from anywhere in the land. A camera's near plane should be no
    // closer than closestNearPlane, or depth is too coarse at this reach.
    static constexpr auto farPlane = 17000.f;
    static constexpr auto closestNearPlane = 0.25f;

    static constexpr auto printAspect = 1.742f;
};

// Built once, on first use.
const FieldsLayout& fieldsLayout();

// Where the print is seen from: level, with the picture slid down over the land.
CameraView fieldsReferenceCamera();

// Where a view sees a point, 0 to 1 from the picture's top left.
Vec2 placeInPicture(const CameraView& camera, const Vec3& point, float aspect);
} // namespace MissingFigure
