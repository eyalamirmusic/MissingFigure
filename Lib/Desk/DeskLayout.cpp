#include "DeskLayout.h"

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
namespace
{
constexpr auto referenceEye = Vec3 {0.f, 34.83f, 34.37f};
constexpr auto referenceFov = radians(14.13f);

// Tips the plate until it rests on the edge of the dodecahedron's top.
constexpr auto setSquareTilt = radians(23.72f);

Vec2 crossingOf(const Vec2& a, const Vec2& b, const Vec2& c, const Vec2& d)
{
    auto along = b - a;
    auto other = d - c;
    return a + along * (cross2(c - a, other) / cross2(along, other));
}

Frame turnedLeft(const Vec3& position, float degrees)
{
    return Frame::at(position).turnedAbout({0.f, 1.f, 0.f}, radians(degrees));
}

Vector<Vec3> raised(const Plan& plan, float height)
{
    auto result = Vector<Vec3> {};

    for (const auto& point: plan)
        result.add({point.x, height, point.y});

    // Plans of the desk run counter-clockwise with y toward the viewer.
    if (signedArea(plan) > 0.f)
        std::reverse(result.begin(), result.end());

    return result;
}

Vector<Vec3>
    regularOutline(const Frame& frame, float radius, float height, int sides)
{
    auto result = Vector<Vec3> {};

    for (auto side = 0; side < sides; ++side)
    {
        auto angle = twoPi * ((float) side + 0.5f) / (float) sides;
        result.add(frame.pointAlong(
            std::cos(angle) * radius, height, std::sin(angle) * radius));
    }

    return result;
}

Vector<Vec3> dodecahedronTopOutline()
{
    constexpr auto radius = DeskLayout::dodecahedronEdge * 0.850651f;
    auto frame = DeskLayout::dodecahedron();
    auto result = Vector<Vec3> {};

    for (auto corner = 0; corner < 5; ++corner)
    {
        auto angle = radians(36.f + 72.f * (float) corner);
        result.add(
            frame.pointToWorld({std::sin(angle) * radius,
                                DeskLayout::dodecahedronTop - DeskLayout::pageHeight,
                                std::cos(angle) * radius}));
    }

    return result;
}

Vector<DeskAnchor> buildAnchors()
{
    using namespace DeskLayout;

    auto anchors = Vector<DeskAnchor> {};
    const auto& page = sketchbook();

    auto addPageCorner = [&](const char* name, const Vec2& corner)
    { anchors.add({name, {corner.x, pageHeight, corner.y}}); };

    addPageCorner("page-left", page.leftCorner);
    addPageCorner("page-near", page.nearCorner);
    addPageCorner("page-right", page.rightCorner);
    addPageCorner("page-far", page.farCorner);
    addPageCorner("page-gutter-left", page.gutterLeft);
    addPageCorner("page-gutter-right", page.gutterRight);

    auto book = bigBook();
    auto halfWidth = bigBookSize.x * 0.5f;
    auto halfDepth = bigBookSize.z * 0.5f;
    auto top = bigBookSize.y;

    anchors.add({"book-top", book.pointAlong(0.f, top, 0.f)});
    anchors.add({"book-near-left", book.pointAlong(-halfWidth, top, -halfDepth)});
    anchors.add({"book-near-right", book.pointAlong(halfWidth, top, -halfDepth)});
    anchors.add({"book-far-right", book.pointAlong(halfWidth, top, halfDepth)});
    anchors.add({"book-far-left", book.pointAlong(-halfWidth, top, halfDepth)});

    auto plate = setSquare();
    auto face = setSquareThickness;

    anchors.add({"set-square-corner", plate.pointAlong(0.f, face, 0.f)});
    anchors.add({"set-square-foot", plate.pointAlong(setSquareLegs.x, face, 0.f)});
    anchors.add({"set-square-apex", plate.pointAlong(0.f, face, setSquareLegs.y)});
    anchors.add(
        {"set-square-hole", plate.pointAlong(fingerHole.x, face, fingerHole.y)});

    anchors.add({"dodecahedron-top",
                 dodecahedron().pointAlong(0.f, dodecahedronTop - pageHeight, 0.f)});

    auto topCorners = dodecahedronTopOutline();
    anchors.add({"dodecahedron-near-right", topCorners[0]});
    anchors.add({"dodecahedron-right", topCorners[1]});
    anchors.add({"dodecahedron-far", topCorners[2]});
    anchors.add({"dodecahedron-left", topCorners[3]});
    anchors.add({"dodecahedron-near-left", topCorners[4]});

    anchors.add({"vessel-rim", vessel().pointAlong(0.f, 2.32f, 0.f)});
    anchors.add({"small-book-gutter", smallBook().position});
    anchors.add({"bottle-top", bottle().pointAlong(0.f, 4.93f, 0.f)});
    anchors.add({"glass-rim", glass().pointAlong(0.f, 1.33f, 0.f)});
    anchors.add({"plant-pot-rim", plantPot().pointAlong(0.f, 1.39f, 0.f)});
    anchors.add({"matchbook-top", matchbook().pointAlong(0.f, 0.21f, 0.f)});
    anchors.add({"margin", margin().position});
    anchors.add({"margin-end", margin().pointAlong(0.f, 0.f, marginLength)});
    anchors.add({"puff", {-2.84f, 4.35f, -3.57f}});

    return anchors;
}

Vector<WalkableSurface> buildWalkables()
{
    using namespace DeskLayout;

    auto book = bigBook();
    auto plate = setSquare();
    auto halfWidth = bigBookSize.x * 0.5f;
    auto halfDepth = bigBookSize.z * 0.5f;
    auto top = bigBookSize.y;
    auto face = setSquareThickness;
    auto matches = matchbook();
    auto matchesHalf = matchbookSize * 0.5f;

    return {
        {"desk",
         raised({{-15.f, -13.f}, {15.f, -13.f}, {15.f, 11.f}, {-15.f, 11.f}}, 0.f)},
        {"page-patterned", raised(patternedHalf(), pageHeight)},
        {"page-blank", raised(blankHalf(), pageHeight)},
        {"book-cover",
         {book.pointAlong(-halfWidth, top, -halfDepth),
          book.pointAlong(halfWidth, top, -halfDepth),
          book.pointAlong(halfWidth, top, halfDepth),
          book.pointAlong(-halfWidth, top, halfDepth)}},
        {"set-square",
         {plate.pointAlong(0.f, face, 0.f),
          plate.pointAlong(setSquareLegs.x, face, 0.f),
          plate.pointAlong(0.f, face, setSquareLegs.y)}},
        {"dodecahedron-top", dodecahedronTopOutline()},
        {"vessel-rim", regularOutline(vessel(), 1.42f, 2.32f, 12)},
        {"matchbook",
         {matches.pointAlong(-matchesHalf.x, matchbookSize.y, -matchesHalf.z),
          matches.pointAlong(matchesHalf.x, matchbookSize.y, -matchesHalf.z),
          matches.pointAlong(matchesHalf.x, matchbookSize.y, matchesHalf.z),
          matches.pointAlong(-matchesHalf.x, matchbookSize.y, matchesHalf.z)}}};
}
} // namespace

namespace DeskLayout
{
const Sketchbook& sketchbook()
{
    static const auto built = []
    {
        auto result = Sketchbook {};
        result.leftCorner = {-6.40f, 1.40f};
        result.nearCorner = {1.17f, 7.23f};
        result.rightCorner = {6.98f, -4.08f};
        result.farCorner = {-0.21f, -8.60f};

        auto gutter = Vec2 {-3.12f, -3.67f};
        auto further = Vec2 {2.64f, 0.43f};
        result.gutterLeft =
            crossingOf(result.leftCorner, result.farCorner, gutter, further);
        result.gutterRight =
            crossingOf(result.nearCorner, result.rightCorner, gutter, further);
        return result;
    }();

    return built;
}

Plan patternedHalf()
{
    const auto& page = sketchbook();
    return {page.leftCorner, page.nearCorner, page.gutterRight, page.gutterLeft};
}

Plan blankHalf()
{
    const auto& page = sketchbook();
    return {page.gutterLeft, page.gutterRight, page.rightCorner, page.farCorner};
}

Frame margin()
{
    // Between the small book and the big one.
    constexpr auto fromCorner = 0.05f + marginWidth * 0.5f;

    const auto& page = sketchbook();
    auto edge = normalize(page.nearCorner - page.rightCorner);
    auto middle = page.rightCorner + edge * fromCorner;
    return {{middle.x, pageHeight, middle.y},
            {0.f, 1.f, 0.f},
            {edge.y, 0.f, -edge.x}};
}

Plan marginStrip()
{
    auto start = margin();
    auto result = Plan {};

    auto add = [&](float side, float along)
    {
        auto point = start.pointAlong(side * marginWidth * 0.5f, 0.f, along);
        result.add({point.x, point.z});
    };

    add(-1.f, 0.f);
    add(1.f, 0.f);
    add(1.f, marginLength);
    add(-1.f, marginLength);
    return result;
}

Frame bigBook()
{
    return turnedLeft({3.47f, pageHeight, 1.07f}, 14.7f);
}

Frame smallBook()
{
    return turnedLeft({4.82f, pageHeight, -4.05f}, -5.f);
}

Frame setSquare()
{
    auto level = turnedLeft({2.28f, coverHeight, 1.09f}, 33.4f);
    return level.turnedAbout(level.right(), setSquareTilt);
}

Frame dodecahedron()
{
    return turnedLeft({-1.09f, pageHeight, -3.24f}, -9.9f);
}

Frame vessel()
{
    return Frame::at({-4.57f, 0.f, -3.85f});
}

Frame plantPot()
{
    return Frame::at({-4.35f, 0.f, 5.50f});
}

Frame bottle()
{
    return Frame::at({4.43f, 0.f, 5.58f});
}

Frame glass()
{
    // The study's place cuts into the bottle, so it stands a little aside.
    return Frame::at({3.30f, 0.f, 6.40f});
}

Frame matchbook()
{
    return turnedLeft({-3.12f, 0.f, 6.25f}, -42.6f);
}
} // namespace DeskLayout

OrbitCamera deskReferenceCamera()
{
    auto camera = OrbitCamera {};
    camera.setTarget({});
    camera.setYawAndPitch(0.f, -std::atan2(referenceEye.y, referenceEye.z));
    camera.setDistance(length(referenceEye));
    camera.verticalFov = referenceFov;
    return camera;
}

Vec2 pictureOf(const Vec3& point)
{
    static const auto view = deskReferenceCamera().toView();
    auto local = view.frame.pointToLocal(point);
    auto scale = 0.5f / (std::tan(referenceFov * 0.5f) * -local.z);

    return {0.5f + local.x * scale / DeskLayout::pictureAspect,
            0.5f - local.y * scale};
}

Vec3 pointInPictureAt(const Vec2& picture, float height)
{
    static const auto view = deskReferenceCamera().toView();
    auto reach = 2.f * std::tan(referenceFov * 0.5f);
    auto ray = view.frame.directionToWorld(
        {(picture.x - 0.5f) * reach * DeskLayout::pictureAspect,
         (0.5f - picture.y) * reach,
         -1.f});

    return view.frame.position + ray * ((height - view.frame.position.y) / ray.y);
}

const Vector<DeskAnchor>& deskAnchors()
{
    static const auto anchors = buildAnchors();
    return anchors;
}

const DeskAnchor* findDeskAnchor(std::string_view name)
{
    for (const auto& anchor: deskAnchors())
        if (anchor.name == name)
            return &anchor;

    return nullptr;
}

const Vector<Vec3>& reptileCircuit()
{
    static const auto circuit = Vector<Vec3> {
        {-2.36f, 0.18f, 2.40f},  {-1.54f, 0.18f, 3.74f},  {-1.42f, 0.18f, 4.75f},
        {-0.77f, 0.18f, 4.99f},  {-0.23f, 0.18f, 4.04f},  {0.58f, 0.18f, 2.88f},
        {1.11f, 0.18f, 3.21f},   {1.79f, 0.18f, 3.20f},   {1.95f, 0.70f, 3.10f},
        {2.20f, 1.07f, 3.00f},   {3.28f, 1.07f, 2.30f},   {3.98f, 1.07f, 2.33f},
        {3.82f, 1.07f, 0.63f},   {2.92f, 1.07f, -0.53f},  {2.51f, 1.67f, -0.38f},
        {1.57f, 2.31f, -1.46f},  {0.73f, 2.83f, -2.29f},  {0.30f, 3.12f, -2.64f},
        {-1.17f, 3.12f, -3.39f}, {-2.20f, 3.12f, -3.75f}, {-2.97f, 3.65f, -3.74f},
        {-4.20f, 2.75f, -3.40f}, {-4.85f, 2.45f, -3.58f}, {-5.25f, 2.32f, -2.65f},
        {-5.75f, 1.10f, -2.90f}, {-5.40f, 0.f, -2.95f},   {-4.61f, 0.18f, -2.04f},
        {-4.24f, 0.18f, -0.43f}, {-3.40f, 0.18f, 1.00f}};

    return circuit;
}

const Vector<WalkableSurface>& deskWalkables()
{
    static const auto surfaces = buildWalkables();
    return surfaces;
}
} // namespace MissingFigure
