#include "DiningSet.h"

#include <Core/MeshShapes.h>

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
namespace
{
constexpr auto clothThickness = 0.008f;
constexpr auto topThickness = 0.035f;

float tableTopHeight(const TableShape& shape)
{
    return shape.height - clothThickness;
}

// Rounded-off rectangle corners, counter-clockwise seen from above, each with the
// way out from the cloth and how far round the edge it is.
struct HemPoint
{
    Vec3 position;
    Vec3 outward;
    float travelled = 0.f;
};

Vector<HemPoint> hemPath(const TableShape& shape, float radius)
{
    constexpr auto cornerSteps = 7;
    constexpr auto edgeSteps = 13;

    auto halfWidth = shape.width * 0.5f - radius;
    auto halfDepth = shape.depth * 0.5f - radius;
    auto path = Vector<HemPoint> {};

    for (auto corner = 0; corner < 4; ++corner)
    {
        auto isRight = corner == 0 || corner == 3;
        auto isFar = corner < 2;
        auto centre = localPoint(
            isRight ? halfWidth : -halfWidth, 0.f, isFar ? halfDepth : -halfDepth);

        for (auto step = 0; step <= cornerSteps; ++step)
        {
            auto angle = halfPi * ((float) corner + (float) step / cornerSteps);
            auto outward = localPoint(std::cos(angle), 0.f, std::sin(angle));
            path.add({centre + outward * radius, outward, 0.f});
        }

        // The next corner starts straight across from this one's end.
        auto from = path.back();
        auto run = corner % 2 == 0 ? halfWidth * 2.f : halfDepth * 2.f;
        auto along = cross(Vec3 {0.f, 1.f, 0.f}, from.outward);

        for (auto step = 1; step < edgeSteps; ++step)
            path.add({from.position + along * (run * (float) step / edgeSteps),
                      from.outward,
                      0.f});
    }

    for (auto index = 1; index < path.size(); ++index)
        path[index].travelled =
            path[index - 1].travelled
            + distance(path[index].position, path[index - 1].position);

    return path;
}
} // namespace

void addDiningTable(MeshData& mesh,
                    const TableShape& shape,
                    const SurfaceStyle& style)
{
    auto top = tableTopHeight(shape);
    auto width = shape.width - 0.06f;
    auto depth = shape.depth - 0.06f;

    addBox(mesh,
           Frame::at({0.f, top - topThickness * 0.5f, 0.f}),
           {width, topThickness, depth},
           style);

    auto legSide = width * 0.5f - 0.1f;
    auto legFront = depth * 0.5f - 0.1f;
    auto apronTop = top - topThickness + 0.005f;
    auto apronHeight = 0.09f;

    for (auto side: {-1.f, 1.f})
    {
        addBox(mesh,
               Frame::at({side * legSide, apronTop - apronHeight * 0.5f, 0.f}),
               {0.025f, apronHeight, legFront * 2.f},
               style);
        addBox(mesh,
               Frame::at({0.f, apronTop - apronHeight * 0.5f, side * legFront}),
               {legSide * 2.f, apronHeight, 0.025f},
               style);

        for (auto end: {-1.f, 1.f})
        {
            auto height = apronTop + 0.01f;
            addLathe(mesh,
                     Frame::at({side * legSide, 0.f, end * legFront}),
                     {{0.022f, 0.f},
                      {0.028f, 0.03f},
                      {0.02f, 0.06f},
                      {0.027f, height * 0.3f},
                      {0.034f, height * 0.55f},
                      {0.022f, height * 0.72f},
                      {0.036f, height * 0.78f},
                      {0.036f, height}},
                     12,
                     style);
        }
    }
}

void addTableCloth(MeshData& mesh,
                   const TableShape& shape,
                   const SurfaceStyle& style)
{
    constexpr auto bendRadius = 0.02f;
    constexpr auto fall = 0.3f;

    auto path = hemPath(shape, 0.05f);
    auto whole = path.back().travelled
                 + distance(path.back().position, path.front().position);
    auto foldCount = std::round(whole / 0.26f);

    // `inward` is how far under the outer skin the ring lies.
    auto ringAt = [&](float out, float down, float inward)
    {
        auto ring = ClosedRing {};

        for (const auto& point: path)
        {
            auto turn = twoPi * point.travelled / whole;
            auto phase = foldCount * turn + std::sin(turn * 5.f);
            auto fold = 0.5f + 0.5f * std::sin(phase);
            auto hang = down / fall;
            auto flare = hang * (0.01f + 0.05f * fold);
            auto hem = hang * hang * 0.012f * std::sin(turn * 7.f);

            ring.add(point.position + point.outward * (out + flare - inward)
                     + Vec3 {0.f, shape.height - down - hem, 0.f});
        }

        return ring;
    };

    auto skin = Vector<ClosedRing> {};
    auto steps = Vector<Vec2> {{-bendRadius, 0.f},
                               {-bendRadius * 0.3f, bendRadius * 0.3f},
                               {0.f, bendRadius},
                               {0.f, fall * 0.35f},
                               {0.f, fall * 0.7f},
                               {0.f, fall}};

    // Up inside from under the table's top, round the hem, and over the top.
    for (auto index = 0; index < steps.size(); ++index)
    {
        auto down = std::max(steps[index].y, clothThickness);
        skin.add(ringAt(steps[index].x, down, clothThickness));
    }

    for (auto index = steps.size() - 1; index >= 0; --index)
        skin.add(ringAt(steps[index].x, steps[index].y, 0.f));

    addRings(mesh, skin, style);
}

void addChair(MeshData& mesh, const SurfaceStyle& style)
{
    auto legSide = chairWidth * 0.5f - 0.025f;
    auto legFront = chairDepth * 0.5f - 0.025f;
    auto seatThickness = 0.03f;

    addBox(mesh,
           Frame::at({0.f, chairSeatHeight - seatThickness * 0.5f, 0.f}),
           {chairWidth, seatThickness, chairDepth},
           style);

    // The posts lean away from the sitter above the seat.
    auto postAt = [&](float side, float height)
    {
        auto lean = std::max(0.f, height - chairSeatHeight) * 0.16f;
        return localPoint(side * legSide, height, -legFront - lean);
    };

    for (auto side: {-1.f, 1.f})
    {
        addLathe(mesh,
                 Frame::at(localPoint(side * legSide, 0.f, legFront)),
                 {{0.014f, 0.f},
                  {0.021f, 0.12f},
                  {0.016f, 0.2f},
                  {0.022f, 0.3f},
                  {0.022f, chairSeatHeight - 0.01f}},
                 10,
                 style);

        addTaperedTube(mesh,
                       {postAt(side, 0.f),
                        postAt(side, chairSeatHeight),
                        postAt(side, chairBackHeight - 0.03f),
                        postAt(side, chairBackHeight)},
                       {0.017f, 0.021f, 0.018f, 0.01f},
                       10,
                       style);

        addTube(mesh,
                {localPoint(side * legSide, 0.17f, legFront),
                 localPoint(side * legSide, 0.17f, -legFront)},
                0.011f,
                8,
                style);
    }

    addTube(mesh,
            {localPoint(-legSide, 0.25f, legFront),
             localPoint(legSide, 0.25f, legFront)},
            0.011f,
            8,
            style);

    // Slats bow round the sitter's back.
    for (auto height: {0.62f, 0.75f, 0.88f})
    {
        constexpr auto steps = 6;
        auto outer = Vector<Vec2> {};
        auto inner = Vector<Vec2> {};
        auto middle = -legFront - (height - chairSeatHeight) * 0.16f;

        for (auto step = 0; step <= steps; ++step)
        {
            auto across = (float) step * 2.f / steps - 1.f;
            auto bow = 0.03f * (across * across - 1.f);
            outer.add({-across * legSide, middle + bow - 0.007f});
            inner.add({-across * legSide, middle + bow + 0.007f});
        }

        // Lying down, the band's far side is the slat's top.
        auto lying = Frame::fromUpAndForward(
            {0.f, height, 0.f}, localPoint(0.f, 0.f, 1.f), {0.f, 1.f, 0.f});
        addUprightBand(
            mesh,
            lying,
            {.outer = outer, .inner = inner, .near = -0.032f, .far = 0.032f},
            style);
    }
}

void addPlate(MeshData& mesh, const SurfaceStyle& style)
{
    addLathe(mesh,
             {},
             {{0.065f, 0.f},
              {0.07f, 0.004f},
              {0.125f, 0.017f},
              {0.128f, 0.021f},
              {0.09f, 0.013f},
              {0.076f, 0.007f}},
             28,
             style);
}

void addBottle(MeshData& mesh, const SurfaceStyle& style)
{
    addLathe(mesh,
             {},
             {{0.037f, 0.f},
              {0.041f, 0.005f},
              {0.041f, 0.17f},
              {0.036f, 0.2f},
              {0.02f, 0.235f},
              {0.0145f, 0.26f},
              {0.0145f, 0.3f},
              {0.0175f, 0.302f},
              {0.0175f, 0.315f},
              {0.011f, 0.316f},
              {0.011f, 0.33f}},
             20,
             style);
}

void addWineGlass(MeshData& mesh, const SurfaceStyle& style)
{
    addLathe(mesh,
             {},
             {{0.033f, 0.f},
              {0.033f, 0.003f},
              {0.006f, 0.009f},
              {0.0045f, 0.07f},
              {0.02f, 0.083f},
              {0.034f, 0.11f},
              {0.033f, 0.15f},
              {0.031f, 0.15f},
              {0.031f, 0.111f},
              {0.017f, 0.088f}},
             18,
             style);
}

void addLoaf(MeshData& mesh, const SurfaceStyle& style)
{
    constexpr auto rings = 9;
    constexpr auto halfLength = 0.15f;
    auto points = Vector<Vec3> {};
    auto radii = Vector<float> {};

    for (auto ring = 0; ring < rings; ++ring)
    {
        auto along = ((float) ring * 2.f / (rings - 1) - 1.f) * 0.985f;
        points.add({along * halfLength, 0.032f, 0.f});
        radii.add(0.032f * std::pow(1.f - along * along, 0.35f));
    }

    addTaperedTube(mesh, points, radii, 14, style);

    auto slash = style;
    slash.tone = 0.3f;

    for (auto index = -2; index <= 2; ++index)
        addLeaf(mesh,
                {.base = {(float) index * 0.045f - 0.014f, 0.0605f, 0.018f},
                 .direction = {0.7f, 0.f, -1.f},
                 .roughNormal = {0.f, 1.f, 0.f},
                 .length = 0.044f,
                 .width = 0.01f},
                slash);
}
} // namespace MissingFigure
