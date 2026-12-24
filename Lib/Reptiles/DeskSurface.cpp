#include "DeskSurface.h"

#include <Desk/DeskShapes.h>

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
namespace
{
Frame levelFrame()
{
    // Plans have y toward the viewer; a frame's forward runs away.
    return {{}, {0.f, 1.f, 0.f}, {0.f, 0.f, 1.f}};
}

Plan mirrored(const Plan& plan)
{
    auto result = Plan {};

    for (const auto& point: plan)
        result.add({-point.x, point.y});

    return result;
}

ConvexSolid sketchbookHalf(const Plan& plan)
{
    // levelFrame's right runs to the left.
    return ConvexSolid::prism(DeskObject::Sketchbook,
                              levelFrame(),
                              mirrored(plan),
                              0.f,
                              DeskLayout::pageHeight);
}

ConvexSolid bigBook()
{
    // A slice across the book, pushed out along its spine.
    constexpr auto arcSteps = 14;
    constexpr auto hinge = -1.75f;
    constexpr auto bulge = 0.36f;

    auto book = DeskLayout::bigBook();
    auto size = DeskLayout::bigBookSize;
    auto half = size.y * 0.5f;
    auto slice = Plan {{size.x * 0.5f, 0.f}, {size.x * 0.5f, size.y}};

    for (auto step = 0; step <= arcSteps; ++step)
    {
        auto angle = pi * (float) step / (float) arcSteps;
        slice.add({hinge - bulge * std::pow(std::sin(angle), 0.8f),
                   half + half * std::cos(angle)});
    }

    auto across = Frame {book.position, -book.forward, book.up};
    return ConvexSolid::prism(
        DeskObject::BigBook, across, slice, -size.z * 0.5f, size.z * 0.5f);
}

ConvexSolid setSquare()
{
    auto legs = DeskLayout::setSquareLegs;
    return ConvexSolid::prism(DeskObject::SetSquare,
                              DeskLayout::setSquare(),
                              {{0.f, 0.f}, {legs.x, 0.f}, {0.f, legs.y}},
                              0.f,
                              DeskLayout::setSquareThickness);
}

ConvexSolid dodecahedron()
{
    constexpr auto edge = DeskLayout::dodecahedronEdge;
    constexpr auto narrow = edge * 0.850651f;
    constexpr auto wide = edge * 1.376382f;
    auto frame = DeskLayout::dodecahedron();

    // Four rings of five, from the ground up.
    auto at = [&](int ring, int corner)
    {
        constexpr auto radii = Array<float, 4> {narrow, wide, wide, narrow};
        constexpr auto heights = Array<float, 4> {0.f, narrow, wide, narrow + wide};
        auto angle = radians((ring < 2 ? 0.f : 36.f) + 72.f * (float) corner);
        return frame.pointToWorld({std::sin(angle) * radii[ring],
                                   heights[ring],
                                   std::cos(angle) * radii[ring]});
    };

    auto solid = ConvexSolid {DeskObject::Dodecahedron};
    auto inside = frame.pointAlong(0.f, (narrow + wide) * 0.5f, 0.f);

    for (auto ring: {0, 3})
        solid.addFace({at(ring, 0), at(ring, 1), at(ring, 2), at(ring, 3), at(ring, 4)},
                      inside);

    for (auto side = 0; side < 5; ++side)
    {
        solid.addFace({at(3, side - 1),
                       at(2, side - 1),
                       at(1, side),
                       at(2, side),
                       at(3, side)},
                      inside);
        solid.addFace({at(0, side),
                       at(0, side + 1),
                       at(1, side + 1),
                       at(2, side),
                       at(1, side)},
                      inside);
    }

    return solid;
}

TurnedSolid vessel()
{
    // As the desk's own is turned; a test compares the two.
    const auto wall = Profile {
        {0.70f, 0.f},   {0.86f, 0.f},   {0.89f, 0.04f}, {0.89f, 0.15f},
        {0.87f, 0.19f}, {0.74f, 0.25f}, {0.65f, 0.33f}, {0.66f, 0.42f},
        {0.80f, 0.47f}, {0.85f, 0.52f}, {0.85f, 0.60f}, {0.80f, 0.65f},
        {0.82f, 0.70f}, {0.98f, 0.92f}, {1.08f, 1.20f}, {1.11f, 1.24f},
        {1.11f, 1.29f}, {1.12f, 1.55f}, {1.17f, 1.90f}, {1.24f, 2.06f},
        {1.38f, 2.17f}, {1.46f, 2.21f}, {1.48f, 2.27f}, {1.46f, 2.32f},
        {1.40f, 2.33f}, {1.30f, 2.29f}, {1.17f, 2.16f}, {1.09f, 1.92f},
        {1.04f, 1.55f}, {0.95f, 1.20f}};

    auto section = Plan {{0.f, 0.f}};

    for (const auto& point: roundedProfile(wall, 1))
        section.add({point.radius, point.height});

    section.add({0.f, wall.back().height});
    return {DeskObject::Vessel, DeskLayout::vessel().position, section};
}

// One skin over both, rounded where they meet at an angle. Things that lie flat on
// each other keep their own heights.
DeskReach joined(const DeskReach& one, const DeskReach& other, float corner)
{
    const auto& nearer = one.distance <= other.distance ? one : other;
    const auto& further = one.distance <= other.distance ? other : one;
    auto reach =
        corner * std::clamp(1.f - dot(nearer.normal, further.normal), 0.f, 1.f);
    auto apart = further.distance - nearer.distance;

    if (apart >= reach)
        return nearer;

    auto share = (reach - apart) / reach;
    auto normal = lerp(nearer.normal, further.normal, share * 0.5f);

    if (lengthSquared(normal) < 1.e-4f)
        return nearer;

    return {nearer.distance - share * share * reach * 0.25f,
            normalize(normal),
            nearer.object};
}

Vec3 along(const Vec3& direction, const Vec3& normal)
{
    return normalize(direction - normal * dot(direction, normal));
}
} // namespace

DeskSurface::DeskSurface()
{
    auto things = MeshData {};
    addVessel(things);

    solids = {sketchbookHalf(DeskLayout::patternedHalf()),
              sketchbookHalf(DeskLayout::blankHalf()),
              bigBook(),
              setSquare(),
              dodecahedron(),
              ConvexSolid::boxAround(things, DeskObject::LightBox),
              ConvexSolid::boxAround(things, DeskObject::Packet)};

    turned = {vessel()};
}

DeskReach DeskSurface::reach(const Vec3& point, float corner) const
{
    auto result = DeskReach {.distance = point.y};

    for (const auto& solid: solids)
        result = joined(result, solid.reach(point), corner);

    for (const auto& solid: turned)
        result = joined(result, solid.reach(point), corner);

    return result;
}

Vec3 DeskSurface::raisedTo(const Vec3& point, float height, float corner) const
{
    constexpr auto mostSteps = 12;
    constexpr auto closeEnough = 2.e-4f;

    auto result = point;

    for (auto step = 0; step < mostSteps; ++step)
    {
        auto here = reach(result, corner);
        auto off = here.distance - height;
        result = result - here.normal * off;

        if (std::abs(off) < closeEnough)
            break;
    }

    return result;
}

LizardGround DeskSurface::groundUnder(const Vec3& raised,
                                      const DeskRounding& rounding) const
{
    auto here = reach(raised, rounding.corner);
    return {raised - here.normal * here.distance, here.normal};
}

LizardGround DeskSurface::nearest(const Vec3& point,
                                  const DeskRounding& rounding) const
{
    return groundUnder(raisedTo(point, rounding.edge, rounding.corner), rounding);
}

Frame DeskSurface::walked(const Frame& body,
                          float distance,
                          float turn,
                          const DeskRounding& rounding) const
{
    constexpr auto stride = 0.08f;

    auto stepCount = std::max(1, (int) std::ceil(std::abs(distance) / stride));
    auto step = distance / (float) stepCount;
    auto frame = body.turnedAbout(body.up, turn * 0.5f);

    for (auto index = 0; index < stepCount; ++index)
    {
        auto raised = frame.pointAlong(0.f, rounding.edge, step);
        auto ground = groundUnder(raisedTo(raised, rounding.edge, rounding.corner),
                                  rounding);

        // Carries the heading over the edge rather than past it.
        auto forward = rotationBetween(frame.up, ground.normal) * frame.forward;
        frame = {ground.position, ground.normal, along(forward, ground.normal)};
    }

    return frame.turnedAbout(frame.up, turn * 0.5f);
}

LizardSurface DeskSurface::around(const Frame& body,
                                  const DeskRounding& rounding) const
{
    return [this, body, rounding](const Vec2& offset) -> LizardGround
    {
        auto ahead = walked(body, offset.y, 0.f, rounding);
        auto toSide = Frame {ahead.position, ahead.up, ahead.right()};
        auto there = walked(toSide, offset.x, 0.f, rounding);
        return {there.position, there.up};
    };
}

const DeskSurface& deskSurface()
{
    static const auto surface = DeskSurface {};
    return surface;
}
} // namespace MissingFigure
