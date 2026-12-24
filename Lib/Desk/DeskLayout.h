#pragma once

#include "PlanShapes.h"

#include <World/OrbitCamera.h>

#include <string>
#include <string_view>

namespace MissingFigure
{
// Where everything stands, from docs/studies/reptiles.md: the desk top is y = 0, +z
// runs toward the viewer, and one unit is an edge of the page's hexagons.
namespace DeskLayout
{
// The page, and the big book's cover where the study has it. The book rests on the
// page, so it is thinner than the study's by the page's height.
constexpr auto pageHeight = 0.18f;
constexpr auto coverHeight = 1.07f;
constexpr auto dodecahedronTop = 3.12f;
constexpr auto pictureAspect = 1.151f;

struct Sketchbook
{
    // On the desk's plan; the gutter splits the patterned half from the blank one.
    Vec2 leftCorner;
    Vec2 nearCorner;
    Vec2 rightCorner;
    Vec2 farCorner;
    Vec2 gutterLeft;
    Vec2 gutterRight;
};

const Sketchbook& sketchbook();

Plan patternedHalf();
Plan blankHalf();

// The blank half's margin runs on from the page's far right edge, past the end of
// the still life. The frame is on the page's edge, forward the way it leads.
Frame margin();
constexpr auto marginWidth = 2.4f;
constexpr auto marginLength = 5.6f;
Plan marginStrip();

// Each frame stands on what the thing rests on, up its own up, forward away from
// the viewer.
Frame bigBook();
constexpr auto bigBookSize = Vec3 {3.61f, coverHeight - pageHeight, 6.03f};

// Lies on its covers, open, its gutter running away along forward.
Frame smallBook();

// The right angle's lower corner; right runs along the short leg, forward up the
// long one, and up is off the plate's face.
Frame setSquare();
constexpr auto setSquareLegs = Vec2 {3.41f, 5.91f};
constexpr auto setSquareThickness = 0.1f;

// Across the short leg, up the long one.
constexpr auto fingerHole = Vec2 {1.49f, 1.30f};
constexpr auto fingerHoleRadius = 0.225f;

// Its lowest face's centre, forward opposite the face turned to the viewer.
Frame dodecahedron();
constexpr auto dodecahedronEdge = 1.3202f;

Frame vessel();
Frame plantPot();
Frame bottle();
Frame glass();
Frame matchbook();
constexpr auto matchbookSize = Vec3 {0.97f, 0.21f, 1.85f};
} // namespace DeskLayout

// The print's own camera: a long lens, looking down at the page.
OrbitCamera deskReferenceCamera();

// Picture coordinates run 0 to 1 over the printed area, from its top left.
Vec2 pictureOf(const Vec3& point);
Vec3 pointInPictureAt(const Vec2& picture, float height);

struct DeskAnchor
{
    std::string name;
    Vec3 position;
};

const Vector<DeskAnchor>& deskAnchors();

// Null when there is none.
const DeskAnchor* findDeskAnchor(std::string_view name);

// The round the reptiles walk, closed: the last point leads back to the first
// through the flat tiling.
const Vector<Vec3>& reptileCircuit();

// Flat, convex, counter-clockwise seen from its outer side.
struct WalkableSurface
{
    std::string name;
    Vector<Vec3> corners;
};

const Vector<WalkableSurface>& deskWalkables();
} // namespace MissingFigure
