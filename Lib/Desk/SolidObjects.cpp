#include "DeskObjects.h"

#include "DeskLayout.h"
#include "DeskShapes.h"
#include "SolidForm.h"

#include <Core/MeshShapes.h>

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
namespace
{
// Low enough for the renderer's shadows, fitted to the still life, not to reach it.
constexpr auto floorHeight = -25.5f;

SurfaceStyle styleOf(DeskObject object, float tone, Medium medium)
{
    return {.tone = tone, .medium = medium, .objectId = (std::uint32_t) object};
}

float mix(float from, float to, float amount)
{
    return from + (to - from) * amount;
}

// Where a ray from `from` at `angle` leaves the convex outline.
Vec2 edgeAlong(const Plan& outline, const Vec2& from, float angle)
{
    auto ray = Vec2 {std::cos(angle), std::sin(angle)};
    auto nearest = 1.e6f;

    for (auto index = 0; index < outline.size(); ++index)
    {
        const auto& a = outline[index];
        auto edge = outline[(index + 1) % outline.size()] - a;
        auto facing = cross2(ray, edge);

        if (std::abs(facing) < 1.e-6f)
            continue;

        auto distance = cross2(a - from, edge) / facing;

        if (distance > 0.f)
            nearest = std::min(nearest, distance);
    }

    return from + ray * nearest;
}
} // namespace

void addDesk(MeshData& mesh)
{
    // Worn mid gray grain; the print gives the desktop no lines.
    auto under = styleOf(DeskObject::Desk, 0.36f, Medium::Wood);
    auto top = MeshData {};

    addSlab(top,
            {},
            roundedPlan(rectanglePlan({-15.2f, -13.2f}, {15.2f, 11.2f}), 0.5f, 5),
            -0.85f,
            0.f,
            0.1f,
            styleOf(DeskObject::Desk, 0.5f, Medium::Paper));
    splitLongEdges(top, 0.4f);

    // Softly mottled, darker to the right and a little lighter at the back.
    for (auto& vertex: top.vertices)
    {
        auto place = Vec2 {vertex.position.x, vertex.position.z};
        auto mottle = planNoise(place * 0.6f) * 0.04f
                      + planNoise(place * 1.4f + Vec2 {31.f, 17.f}) * 0.05f;
        auto toRight = std::clamp((place.x - 3.f) / 5.f, 0.f, 1.f);
        auto toBack = std::clamp(-place.y / 9.f, 0.f, 1.f);
        vertex.tone = 0.55f + mottle - 0.05f * toRight + 0.02f * toBack;
    }

    mesh.append(top);

    addSlab(mesh,
            {},
            rectanglePlan({-13.6f, 9.1f}, {13.6f, 9.6f}),
            -3.2f,
            -0.85f,
            0.04f,
            under);
    addSlab(mesh,
            {},
            rectanglePlan({-13.6f, -11.6f}, {13.6f, -11.1f}),
            -3.2f,
            -0.85f,
            0.04f,
            under);

    for (auto side: {-13.35f, 13.35f})
        addSlab(mesh,
                {},
                rectanglePlan({side - 0.25f, -10.2f}, {side + 0.25f, 8.2f}),
                -3.2f,
                -0.85f,
                0.04f,
                under);

    const auto leg = Profile {{0.45f, floorHeight, 0.36f},
                              {0.55f, floorHeight + 0.1f, 0.36f},
                              {0.60f, floorHeight + 1.f, 0.36f},
                              {0.40f, floorHeight + 1.5f, 0.36f},
                              {0.62f, -14.f, 0.36f},
                              {0.80f, -6.f, 0.36f},
                              {0.62f, -5.f, 0.36f},
                              {0.95f, -4.6f, 0.36f},
                              {0.95f, -4.3f, 0.36f},
                              {0.70f, -4.f, 0.36f},
                              {0.95f, -3.7f, 0.36f},
                              {0.95f, -0.85f, 0.36f}};

    for (auto x: {-13.3f, 13.3f})
        for (auto z: {-11.1f, 9.1f})
            addTurned(
                mesh, Frame::at({x, 0.f, z}), roundedProfile(leg, 1), 28, under);
}

void addRoom(MeshData& mesh)
{
    constexpr auto ceilingHeight = 72.f;
    constexpr auto reach = 64.f;
    constexpr auto thickness = 2.f;
    constexpr auto side = 2.f * (reach + thickness);
    constexpr auto beyond = reach + thickness * 0.5f;
    constexpr auto wallHeight = ceilingHeight - floorHeight;
    constexpr auto middle = (floorHeight + ceilingHeight) * 0.5f;

    // The walls turned from the light are drawn paler, so that all stay quiet.
    auto addWall = [&](const Vec3& centre, const Vec3& size, float tone)
    {
        addBox(mesh,
               Frame::at(centre),
               size,
               styleOf(DeskObject::Room, tone, Medium::Paper));
    };

    addWall({0.f, middle, -beyond}, {side, wallHeight, thickness}, 0.6f);
    addWall({0.f, middle, beyond}, {side, wallHeight, thickness}, 1.f);
    addWall({-beyond, middle, 0.f}, {thickness, wallHeight, side}, 1.f);
    addWall({beyond, middle, 0.f}, {thickness, wallHeight, side}, 0.6f);
    addWall(
        {0.f, ceilingHeight + thickness * 0.5f, 0.f}, {side, thickness, side}, 1.f);

    // Shadows only reach the desk top, so the desk's own is drawn on the floor,
    // off to the right and back, away from the light.
    auto floor = MeshData {};
    addBox(floor,
           Frame::at({0.f, floorHeight - thickness * 0.5f, 0.f}),
           {side, thickness, side},
           styleOf(DeskObject::Room, 0.46f, Medium::Paper));
    splitLongEdges(floor, 4.f);

    for (auto& vertex: floor.vertices)
    {
        auto pastX = std::max(std::abs(vertex.position.x - 9.f) - 12.f, 0.f);
        auto pastZ = std::max(std::abs(vertex.position.z + 9.f) - 9.f, 0.f);
        auto out = std::min(length(Vec2 {pastX, pastZ}) / 9.f, 1.f);
        vertex.tone -= 0.2f * (1.f - out * out * (3.f - 2.f * out));
    }

    mesh.append(floor);
}

void addSetSquare(MeshData& mesh)
{
    constexpr auto sides = 48;
    constexpr auto bevel = 0.018f;
    constexpr auto thickness = DeskLayout::setSquareThickness;

    auto frame = DeskLayout::setSquare();
    auto legs = DeskLayout::setSquareLegs;
    auto hole = DeskLayout::fingerHole;
    auto outline = Plan {{0.f, 0.f}, {legs.x, 0.f}, {0.f, legs.y}};

    // The long edge has the widest bevel, for the strip of light along it.
    constexpr auto litBevel = 0.055f;
    auto inner = insetPlan(outline, bevel);
    inner[0].x = litBevel;
    inner[2].y -= (litBevel - inner[2].x) * legs.y / legs.x;
    inner[2].x = litBevel;

    // Rays from the hole: evenly round it, and one through every corner.
    auto angles = Vector<float> {};

    for (auto side = 0; side < sides; ++side)
        angles.add(twoPi * (float) side / (float) sides);

    for (const auto& corner: outline)
    {
        auto offset = corner - hole;
        auto angle = std::atan2(offset.y, offset.x);
        angles.add(angle < 0.f ? angle + twoPi : angle);
    }

    std::sort(angles.begin(), angles.end());

    auto addLoop = [&](Loft& loft, auto&& pointFor, float height)
    {
        auto loop = Vector<Vec3> {};

        for (auto angle: angles)
        {
            auto point = pointFor(angle);
            loop.add(frame.pointAlong(point.x, height, point.y));
        }

        loft.loops.add(loop);
    };

    auto outerAt = [&](float angle) { return edgeAlong(outline, hole, angle); };

    // The outline's point carried over, so that corners meet corners.
    auto innerAt = [&](float angle)
    {
        auto point = outerAt(angle);
        return inner[0] + (inner[1] - inner[0]) * (point.x / legs.x)
               + (inner[2] - inner[0]) * (point.y / legs.y);
    };

    auto holeAt = [&](float angle)
    {
        return hole
               + Vec2 {std::cos(angle), std::sin(angle)}
                     * DeskLayout::fingerHoleRadius;
    };

    auto loft = Loft {};
    loft.isRing = true;
    loft.creaseAngle = radians(15.f);

    // Both faces of the plate, stroked along its long edge.
    loft.flatBands = {3, 5};
    loft.flatMarks = frame.forward;

    addLoop(loft, innerAt, 0.f);
    addLoop(loft, outerAt, bevel);
    addLoop(loft, outerAt, thickness - bevel);
    addLoop(loft, innerAt, thickness);
    addLoop(loft, holeAt, thickness);
    addLoop(loft, holeAt, 0.f);

    loft.styleOf = [&](int band, int side)
    {
        auto from = angles[side];
        auto to = side + 1 < angles.size() ? angles[side + 1] : angles[0] + twoPi;
        auto isLongEdge = outerAt((from + to) * 0.5f).x < 0.001f;
        auto tone = 0.2f;

        // The long edge catches the light, and so does the hole's far wall.
        if (band < 3 && isLongEdge)
            tone = 0.95f;
        else if (band == 4)
            tone = 0.7f;

        return styleOf(DeskObject::SetSquare, tone, Medium::Paper);
    };

    addLoft(mesh, loft);
}

void addDodecahedron(MeshData& mesh)
{
    constexpr auto edge = DeskLayout::dodecahedronEdge;
    constexpr auto narrow = edge * 0.850651f;
    constexpr auto wide = edge * 1.376382f;

    // The print keeps each face to one value. These are not its values but what our
    // light turns into them: front 0.76, left 0.61, lower left 0.53, lower right
    // 0.39, top 0.35 and right 0.26.
    constexpr auto upperTones = Array<float, 5> {0.82f, 0.35f, 0.36f, 0.42f, 0.60f};
    constexpr auto lowerTones = Array<float, 5> {0.95f, 0.40f, 0.40f, 0.50f, 0.74f};

    auto frame = DeskLayout::dodecahedron();
    auto form = SolidForm {radians(10.f)};

    // Four rings of five, each corner counted round from the viewer to the right.
    auto addRing = [&](float radius, float height, float firstAngle)
    {
        for (auto corner = 0; corner < 5; ++corner)
        {
            auto angle = radians(firstAngle + 72.f * (float) corner);
            form.addPoint(frame.pointToWorld(
                {std::sin(angle) * radius, height, std::cos(angle) * radius}));
        }
    };

    addRing(narrow, 0.f, 0.f);
    addRing(wide, narrow, 0.f);
    addRing(wide, wide, 36.f);
    addRing(narrow, narrow + wide, 36.f);

    auto at = [](int ring, int corner) { return ring * 5 + (corner + 5) % 5; };

    // Even grain, but for the right face's strokes at 122 degrees in the picture.
    auto strokes = Vec3 {-0.35f, 0.85f, -0.4f};
    auto style = [](float tone, bool isStroked = false)
    {
        return styleOf(DeskObject::Dodecahedron,
                       tone,
                       isStroked ? Medium::Stone : Medium::Paper);
    };

    form.addFlatFace({at(0, 4), at(0, 3), at(0, 2), at(0, 1), at(0, 0)},
                     frame.right(),
                     style(0.25f));
    form.addFlatFace({at(3, 0), at(3, 1), at(3, 2), at(3, 3), at(3, 4)},
                     frame.right(),
                     style(0.34f));

    for (auto side = 0; side < 5; ++side)
    {
        form.addFlatFace({at(3, side - 1),
                          at(2, side - 1),
                          at(1, side),
                          at(2, side),
                          at(3, side)},
                         strokes,
                         style(upperTones[side], side == 1));
        form.addFlatFace({at(0, side),
                          at(0, side + 1),
                          at(1, side + 1),
                          at(2, side),
                          at(1, side)},
                         strokes,
                         style(lowerTones[side]));
    }

    form.appendTo(mesh);
}

void addVessel(MeshData& mesh)
{
    auto frame = DeskLayout::vessel();
    auto metal = styleOf(DeskObject::Vessel, 0.44f, Medium::Stone);
    constexpr auto bright = 0.86f;
    constexpr auto band = 0.44f;
    constexpr auto dark = 0.22f;

    const auto profile = Profile {{0.70f, 0.f, dark},    {0.86f, 0.f, dark},
                                  {0.89f, 0.04f, band},  {0.89f, 0.15f, bright},
                                  {0.87f, 0.19f, band},  {0.74f, 0.25f, dark},
                                  {0.65f, 0.33f, dark},  {0.66f, 0.42f, band},
                                  {0.80f, 0.47f, bright}, {0.85f, 0.52f, band},
                                  {0.85f, 0.60f, bright}, {0.80f, 0.65f, dark},
                                  {0.82f, 0.70f, band},  {0.98f, 0.92f, band},
                                  {1.08f, 1.20f, dark},  {1.11f, 1.24f, bright},
                                  {1.11f, 1.29f, band},  {1.12f, 1.55f, band},
                                  {1.17f, 1.90f, dark},  {1.24f, 2.06f, band},
                                  {1.38f, 2.17f, dark},  {1.46f, 2.21f, bright},
                                  {1.48f, 2.27f, bright}, {1.46f, 2.32f, band},
                                  {1.40f, 2.33f, band},  {1.30f, 2.29f, dark},
                                  {1.17f, 2.16f, dark},  {1.09f, 1.92f, dark},
                                  {1.04f, 1.55f, dark},  {0.95f, 1.20f, dark}};

    addTurned(mesh, frame, roundedProfile(profile, 1), 72, metal, radians(50.f));

    // A box of white card leaning out over the rim, its end in shade.
    {
        auto along = normalize(Vec3 {0.83f, 0.52f, 0.17f});
        auto sideways = normalize(cross(along, {0.f, 1.f, 0.f}));
        auto outward = normalize(cross(sideways, along));
        auto size = Vec3 {1.98f, 0.34f, 1.12f};
        auto end = Vec3 {-2.70f, 3.02f, -4.18f};
        auto corner = [&](float a, float b, float c)
        {
            return end - along * (size.x * a) + outward * (size.y * b)
                   + sideways * (size.z * c);
        };

        auto form = SolidForm {radians(10.f)};

        for (auto a: {0.f, 1.f})
            for (auto [b, c]:
                 {std::pair {0.f, 0.f}, {1.f, 0.f}, {1.f, 1.f}, {0.f, 1.f}})
                form.addPoint(corner(a, b, c));

        auto white = styleOf(DeskObject::LightBox, 0.82f, Medium::Paper);
        auto gray = styleOf(DeskObject::LightBox, 0.48f, Medium::Paper);

        form.addFlatFace({0, 1, 2, 3}, sideways, gray);
        form.addFlatFace({7, 6, 5, 4}, sideways, gray);

        for (auto side = 0; side < 4; ++side)
        {
            auto next = (side + 1) % 4;
            form.addFlatFace({side, side + 4, next + 4, next}, along, white);
        }

        form.appendTo(mesh);
    }

    // The dark packet slants from a spool standing in the vessel down to the rim.
    auto spool = Frame::at({-4.79f, 0.f, -3.52f});
    addTurned(mesh,
              spool,
              roundedProfile({{0.28f, 1.21f, 0.5f},
                              {0.33f, 1.24f, 0.5f},
                              {0.33f, 1.38f, 0.3f},
                              {0.22f, 1.42f, 0.4f},
                              {0.22f, 2.57f, 0.3f},
                              {0.33f, 2.61f, 0.6f},
                              {0.33f, 2.75f, 0.6f},
                              {0.28f, 2.78f, 0.4f}},
                             1),
              24,
              styleOf(DeskObject::Spool, 0.5f, Medium::Wood));

    auto across = normalize(Vec3 {0.52f, 0.f, 0.82f});
    auto down = normalize(Vec3 {-0.90f, -0.86f, 0.571f});
    auto packetUp = normalize(cross(across, down));

    if (packetUp.y < 0.f)
        packetUp = -packetUp;

    auto packet = Frame::fromUpAndForward({-4.53f, 3.31f, -3.66f}, packetUp, -down);
    auto cover = rectanglePlan({-0.485f, 0.f}, {0.485f, 1.50f});
    auto black = styleOf(DeskObject::Packet, 0.2f, Medium::Cloth);
    auto pale = styleOf(DeskObject::Packet, 0.78f, Medium::Paper);

    addSlab(mesh, packet, cover, 0.f, 0.03f, 0.008f, black);
    addSlab(mesh, packet, insetPlan(cover, 0.025f), 0.03f, 0.17f, 0.005f, pale);
    addSlab(mesh, packet, cover, 0.17f, 0.20f, 0.008f, black);

    auto drawing = packet.movedTo(packet.pointToWorld({0.f, 0.206f, 0.f}));
    auto gray = styleOf(DeskObject::Packet, 0.52f, Medium::Cloth);
    addDrawnPieces(mesh,
                   drawing,
                   innerBorder(insetPlan(cover, 0.07f), 0.025f),
                   {.surface = gray});

    for (auto line = 0; line < 3; ++line)
    {
        auto at = mix(0.35f, 0.75f, (float) line / 2.f);
        addDrawnPolygon(mesh,
                        drawing,
                        rectanglePlan({-0.28f, at}, {0.28f, at + 0.08f}),
                        {.surface = gray});
    }
}

void addBottle(MeshData& mesh)
{
    constexpr auto pale = 0.75f;
    constexpr auto glaze = 0.42f;
    constexpr auto cork = 0.62f;

    const auto profile = Profile {
        {0.70f, 0.02f, 0.4f},   {0.72f, 0.f, 0.4f},      {0.80f, 0.f, pale},
        {0.86f, 0.04f, pale},   {0.88f, 0.12f, pale},    {0.88f, 2.40f, pale},
        {0.88f, 2.68f, 0.3f, 0.2f}, {0.883f, 2.72f, glaze, 0.2f},
        {0.88f, 2.98f, glaze},  {0.86f, 3.10f, glaze},   {0.79f, 3.26f, glaze},
        {0.67f, 3.40f, glaze},  {0.53f, 3.51f, glaze},   {0.42f, 3.60f, glaze},
        {0.375f, 3.70f, 0.3f},  {0.37f, 3.78f, glaze},   {0.37f, 4.05f, glaze},
        {0.39f, 4.10f, 0.3f},   {0.445f, 4.14f, glaze},  {0.46f, 4.22f, glaze},
        {0.46f, 4.36f, glaze},  {0.44f, 4.42f, glaze},   {0.39f, 4.44f, 0.25f},
        {0.29f, 4.42f, 0.2f},   {0.265f, 4.40f, cork},   {0.285f, 4.86f, cork},
        {0.275f, 4.92f, cork},  {0.25f, 4.93f, cork}};

    addTurned(mesh,
              DeskLayout::bottle(),
              profile,
              64,
              styleOf(DeskObject::Bottle, pale, Medium::Stone),
              radians(45.f));
}

void addGlass(MeshData& mesh)
{
    constexpr auto body = 0.49f;
    constexpr auto light = 0.86f;
    constexpr auto dark = 0.27f;

    const auto profile = Profile {
        {0.34f, 0.f, dark},   {0.39f, 0.01f, light}, {0.42f, 0.05f, body},
        {0.43f, 0.15f, dark}, {0.435f, 0.19f, body}, {0.46f, 0.55f, body},
        {0.49f, 1.05f, body}, {0.498f, 1.26f, dark}, {0.50f, 1.30f, light},
        {0.488f, 1.33f, light}, {0.468f, 1.33f, dark}, {0.452f, 1.30f, body},
        {0.44f, 1.05f, body}, {0.41f, 0.50f, body},  {0.38f, 0.28f, light},
        {0.33f, 0.22f, body}, {0.25f, 0.20f, body}};

    addTurned(mesh,
              DeskLayout::glass(),
              profile,
              48,
              styleOf(DeskObject::Glass, body, Medium::Glass),
              radians(50.f));
}
} // namespace MissingFigure
