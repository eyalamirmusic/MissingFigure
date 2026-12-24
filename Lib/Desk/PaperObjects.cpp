#include "DeskObjects.h"

#include "DeskLayout.h"
#include "DeskShapes.h"

#include <Core/MeshShapes.h>

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
namespace
{
SurfaceStyle styleOf(DeskObject object, float tone, Medium medium)
{
    return {.tone = tone, .medium = medium, .objectId = (std::uint32_t) object};
}

float mix(float from, float to, float amount)
{
    return from + (to - from) * amount;
}

Vec2 mix(const Vec2& from, const Vec2& to, float amount)
{
    return from + (to - from) * amount;
}

float smoothStep(float from, float to, float value)
{
    auto amount = std::clamp((value - from) / (to - from), 0.f, 1.f);
    return amount * amount * (3.f - 2.f * amount);
}

// How far a layer stands back from the ones around it, so its edge shows.
float layerInset(int layer)
{
    constexpr auto steps = Array<float, 5> {0.f, 0.022f, 0.006f, 0.030f, 0.012f};
    return steps[layer % 5];
}

struct PageBlock
{
    Vec2 gutterStart;
    Vec2 gutterEnd;
    Vec2 outerStart;
    Vec2 outerEnd;
    float tone = 0.84f;

    // Lifts the outer end's corner, where the leaves have come loose.
    float curl = 0.f;
};

void addSketchbookHalf(MeshData& mesh, const PageBlock& block)
{
    constexpr auto layerCount = 5;
    constexpr auto boardTop = 0.04f;
    auto layerHeight = (DeskLayout::pageHeight - boardTop) / (float) layerCount;
    auto acrossLength = length(block.outerStart - block.gutterStart);
    auto alongLength = length(block.gutterEnd - block.gutterStart);

    for (auto layer = 0; layer < layerCount; ++layer)
    {
        auto inset = layerInset(layer + 1);

        auto shape = [&](float s, float t, float level)
        {
            // Finer toward the gutter and the outer edge, where the leaves bend.
            auto across = t * t * (3.f - 2.f * t);
            auto along = mix(inset / alongLength, 1.f - inset / alongLength, s);
            across *= 1.f - inset / acrossLength;

            auto place = mix(mix(block.gutterStart, block.gutterEnd, along),
                             mix(block.outerStart, block.outerEnd, along),
                             across);

            auto height = boardTop + layerHeight * ((float) layer + level);
            auto toGutter = across * acrossLength / 0.09f;
            height *= 1.f - 0.6f * std::exp(-toGutter * toGutter);

            auto toCorner = length(place - block.outerEnd);
            auto lift = 1.f - smoothStep(0.f, 0.72f, toCorner);
            height += block.curl * lift * lift * ((float) layer + level * 0.4f);

            return Vec3 {place.x, height, place.y};
        };

        auto isTop = layer == layerCount - 1;
        auto edgeTone = layer % 2 == 0 ? 0.78f : 0.5f;

        addSheet(mesh,
                 shape,
                 {.stepsAcrossS = block.curl > 0.f ? 44 : 1,
                  .stepsAcrossT = block.curl > 0.f ? 40 : 24,
                  .face = styleOf(DeskObject::Sketchbook,
                                  isTop ? block.tone : 0.7f,
                                  Medium::Paper),
                  .edge = styleOf(DeskObject::Sketchbook, edgeTone, Medium::Paper)});
    }
}

// Pages between boards, their back edge following the spine's curve and their fore
// edge hollowed to match.
void addBigBookPages(MeshData& mesh, const Frame& frame)
{
    constexpr auto layerCount = 17;
    constexpr auto board = 0.09f;
    auto bottom = board;
    auto top = DeskLayout::bigBookSize.y - board;
    auto halfDepth = DeskLayout::bigBookSize.z * 0.5f - 0.10f;

    for (auto layer = 0; layer < layerCount; ++layer)
    {
        auto inset = layerInset(layer);

        auto shape = [&](float s, float t, float level)
        {
            auto amount = ((float) layer + level) / (float) layerCount;
            auto bulge = std::sqrt(
                std::max(0.f, 1.f - (2.f * amount - 1.f) * (2.f * amount - 1.f)));
            auto back = -1.60f - 0.30f * bulge;
            auto fore = 1.70f - 0.13f * bulge - inset;

            return frame.pointToWorld({mix(back, fore, t),
                                       mix(bottom, top, amount),
                                       mix(halfDepth, -halfDepth, s)
                                           * (1.f - inset / halfDepth)});
        };

        addSheet(mesh,
                 shape,
                 {.stepsAcrossS = 1,
                  .stepsAcrossT = 1,
                  .face = styleOf(DeskObject::BigBook, 0.7f, Medium::Paper),
                  .edge = styleOf(DeskObject::BigBook,
                                  layer % 2 == 0 ? 0.66f : 0.42f,
                                  Medium::Paper)});
    }
}

// The rounded back, thin as cloth over card, creased where the boards hinge.
void addBigBookSpine(MeshData& mesh, const Frame& frame)
{
    auto height = DeskLayout::bigBookSize.y;
    auto halfDepth = DeskLayout::bigBookSize.z * 0.5f;
    constexpr auto thickness = 0.06f;
    constexpr auto arcSteps = 14;

    auto outer = Plan {{-1.625f, height - 0.005f},
                       {-1.665f, height - 0.055f},
                       {-1.71f, height - 0.055f},
                       {-1.75f, height - 0.005f}};

    for (auto step = 1; step < arcSteps; ++step)
    {
        auto angle = pi * (float) step / (float) arcSteps;
        outer.add({-1.75f - 0.36f * std::pow(std::sin(angle), 0.8f),
                   height * 0.5f + (height * 0.5f - 0.005f) * std::cos(angle)});
    }

    outer.add({-1.75f, 0.005f});
    outer.add({-1.625f, 0.005f});

    auto section = outer;
    section.add({-1.625f, 0.075f});
    section.add({-1.75f, 0.075f});

    for (auto step = arcSteps - 1; step > 0; --step)
    {
        auto angle = pi * (float) step / (float) arcSteps;
        section.add({-1.75f - (0.36f - thickness) * std::pow(std::sin(angle), 0.8f),
                     height * 0.5f + (height * 0.5f - 0.12f) * std::cos(angle)});
    }

    section.add({-1.75f, height - 0.115f});
    section.add({-1.625f, height - 0.115f});

    auto loft = Loft {};
    loft.marks = MarksRun::AlongLoops;
    loft.firstEnd = styleOf(DeskObject::BigBook, 0.35f, Medium::Cloth);
    loft.lastEnd = loft.firstEnd;
    loft.styleOf = [&](int, int side)
    {
        auto isGroove = side <= 2 || side == 6 || side == 14;
        return styleOf(
            DeskObject::BigBook, isGroove ? 0.17f : 0.51f, Medium::Cloth);
    };

    for (auto along: {halfDepth, -halfDepth})
    {
        auto loop = Vector<Vec3> {};

        for (const auto& point: section)
            loop.add(frame.pointToWorld({point.x, point.y, along}));

        loft.loops.add(loop);
    }

    addLoft(mesh, loft);
}

struct LeafFan
{
    // -1 opens to the left, 1 to the right.
    float side = 1.f;
    float width = 1.4f;
    float steepest = 0.5f;
    int leafCount = 8;
    float pageTone = 0.6f;
    float edgeTone = 0.7f;
};

// One open half of the small book: leaves fanned up from the gutter, and writing.
void addLeafFan(MeshData& mesh, const Frame& frame, const LeafFan& fan)
{
    constexpr auto pageLength = 2.30f;
    constexpr auto lowest = radians(3.f);

    auto shapeOf = [&](float leaf, float along, float across, float lift)
    {
        auto amount = leaf / (float) fan.leafCount;
        auto angle = mix(lowest, fan.steepest, amount);

        // Leaves spring up near the binding, then lie over.
        angle *= 1.f + 0.16f * (1.f - across) * amount;

        auto reach = mix(0.035f, fan.width, across);
        auto outward = Vec2 {std::cos(angle) * reach, std::sin(angle) * reach};
        outward = outward + Vec2 {-std::sin(angle), std::cos(angle)} * lift;

        return frame.pointToWorld({outward.x * fan.side,
                                   0.06f + outward.y,
                                   mix(-0.05f, -pageLength, along)});
    };

    for (auto leaf = 0; leaf < fan.leafCount; ++leaf)
    {
        auto isTop = leaf == fan.leafCount - 1;
        auto uneven = 0.035f * layerInset(leaf) / 0.03f;

        auto shape = [&](float s, float t, float level)
        {
            return shapeOf((float) leaf + level * 0.72f,
                           mix(uneven * 0.3f, 1.f - uneven * 0.3f, s),
                           t * (1.f - uneven),
                           0.f);
        };

        addSheet(mesh,
                 shape,
                 {.stepsAcrossS = 1,
                  .stepsAcrossT = 8,
                  .face = styleOf(DeskObject::SmallBook,
                                  isTop ? fan.pageTone : fan.pageTone * 0.7f,
                                  Medium::Paper),
                  .edge = styleOf(DeskObject::SmallBook,
                                  leaf % 2 == 0 ? fan.edgeTone
                                                : fan.edgeTone * 0.72f,
                                  Medium::Paper)});
    }

    // Lines of writing, broken into words, lying on the curve of the top leaf.
    constexpr auto lineCount = 17;
    constexpr auto pieceCount = 14;
    auto topLeaf = (float) fan.leafCount - 1.f + 0.72f;
    auto style = styleOf(DeskObject::SmallBook, 0.22f, Medium::Paper);

    for (auto line = 0; line < lineCount; ++line)
        for (auto piece = 0; piece < pieceCount; ++piece)
        {
            auto isLastLineEnd = line == lineCount - 1 && piece > 6;

            if ((line * 5 + piece * 3 + line * piece) % 7 == 0 || isLastLineEnd)
                continue;

            auto amount = fan.side > 0.f ? (float) line : (float) (lineCount - line);
            auto away = mix(0.10f, 0.90f, amount / (float) lineCount);
            auto start = mix(0.16f, 0.88f, (float) piece / (float) pieceCount);
            auto end = start + 0.72f / (float) pieceCount * 0.84f;

            auto corners =
                Vector<Vec3> {shapeOf(topLeaf, away, start, 0.008f),
                              shapeOf(topLeaf, away, end, 0.008f),
                              shapeOf(topLeaf, away + 0.013f, end, 0.008f),
                              shapeOf(topLeaf, away + 0.013f, start, 0.008f)};

            if (fan.side < 0.f)
                std::reverse(corners.begin(), corners.end());

            auto u = normalize(corners[1] - corners[0]);
            auto normal =
                normalize(cross(corners[1] - corners[0], corners[2] - corners[0]));
            addPolygon(mesh, corners, {corners[0], u, cross(normal, u), {}}, style);
        }
}

void addDrawnFrame(MeshData& mesh,
                   const Frame& frame,
                   const Plan& outline,
                   float width,
                   const SurfaceStyle& style)
{
    addDrawnPieces(mesh, frame, innerBorder(outline, width), {.surface = style});
}

// An oval of white elastic, half on the cover and half slipped off over its edge.
void addElasticLoop(MeshData& mesh, const SurfaceStyle& style)
{
    constexpr auto steps = 48;
    constexpr auto sides = 8;
    constexpr auto radius = 0.026f;

    auto centreAt = [](int step)
    {
        auto angle = twoPi * (float) step / (float) steps;
        auto along = std::cos(angle);
        auto across = std::sin(angle);

        // In the picture, where the cover's edge runs along u + v = 1.2.
        auto place = Vec2 {0.282f + 0.018f * along + 0.011f * across,
                           0.925f + 0.021f * along - 0.0125f * across};
        auto fallen = smoothStep(0.004f, 0.034f, place.x + place.y - 1.2f);

        return pointInPictureAt(
            place, mix(DeskLayout::matchbookSize.y + radius, radius, fallen));
    };

    auto loft = Loft {};
    loft.isRing = true;
    loft.creaseAngle = radians(60.f);
    loft.marks = MarksRun::AlongLoops;
    loft.styleOf = [&](int, int) { return style; };

    for (auto step = 0; step < steps; ++step)
    {
        auto along = normalize(centreAt(step + 1) - centreAt(step - 1));
        auto across = normalize(cross(along, {0.f, 1.f, 0.f}));
        auto up = cross(across, along);
        auto loop = Vector<Vec3> {};

        for (auto side = 0; side < sides; ++side)
        {
            auto angle = twoPi * (float) side / (float) sides;
            loop.add(centreAt(step)
                     + (across * std::cos(angle) + up * std::sin(angle)) * radius);
        }

        loft.loops.add(loop);
    }

    addLoft(mesh, loft);
}
} // namespace

void addSketchbook(MeshData& mesh)
{
    const auto& page = DeskLayout::sketchbook();

    auto board = roundedPlan(
        insetPlan(
            {page.leftCorner, page.nearCorner, page.rightCorner, page.farCorner},
            -0.07f),
        0.07f);
    addSlab(mesh,
            {},
            board,
            0.f,
            0.04f,
            0.012f,
            styleOf(DeskObject::Sketchbook, 0.28f, Medium::Cloth));

    addSketchbookHalf(mesh,
                      {.gutterStart = page.gutterLeft,
                       .gutterEnd = page.gutterRight,
                       .outerStart = page.leftCorner,
                       .outerEnd = page.nearCorner,
                       .tone = 0.84f});
    addSketchbookHalf(mesh,
                      {.gutterStart = page.gutterLeft,
                       .gutterEnd = page.gutterRight,
                       .outerStart = page.farCorner,
                       .outerEnd = page.rightCorner,
                       .tone = 0.78f,
                       .curl = 0.055f});
}

void addPageMargin(MeshData& mesh)
{
    constexpr auto side = DeskLayout::marginWidth * 0.5f;
    constexpr auto length = DeskLayout::marginLength;

    auto start = DeskLayout::margin();
    auto height = DeskLayout::pageHeight;

    // A slab's plan has y toward the viewer, against forward.
    addSlab(mesh,
            start.movedTo(start.pointAlong(0.f, -height, 0.f)),
            rectanglePlan({-side, -length}, {side, 0.f}),
            0.f,
            height,
            0.012f,
            styleOf(DeskObject::Sketchbook, 0.78f, Medium::Paper));

    auto drawing = start.movedTo(start.pointAlong(0.f, 0.006f, 0.f));
    auto ink = styleOf(DeskObject::Sketchbook, 0.2f, Medium::Cloth);

    for (auto end: {-1.f, 1.f})
        for (auto inward: {0.16f, 0.27f})
        {
            auto across = end * (side - inward);
            auto half = inward < 0.2f ? 0.022f : 0.009f;
            addDrawnPieces(
                mesh,
                drawing,
                {rectanglePlan({across - half, -length + 0.02f}, {across + half, 0.f})},
                {.surface = ink});
        }
}

void addBigBook(MeshData& mesh)
{
    constexpr auto board = 0.09f;
    auto frame = DeskLayout::bigBook();
    auto size = DeskLayout::bigBookSize;

    // The print's cloth is grain, and quieter than ours would be woven.
    auto cloth = styleOf(DeskObject::BigBook, 0.39f, Medium::Paper);
    auto cover = roundedPlan(
        rectanglePlan({-1.615f, -size.z * 0.5f}, {size.x * 0.5f, size.z * 0.5f}),
        0.05f);

    addSlab(mesh, frame, cover, 0.f, board, 0.02f, cloth);
    addSlab(mesh, frame, cover, size.y - board, size.y, 0.02f, cloth);
    addBigBookPages(mesh, frame);
    addBigBookSpine(mesh, frame);

    auto drawing = frame.movedTo(frame.pointToWorld({0.f, size.y + 0.006f, 0.f}));
    auto ink = styleOf(DeskObject::BigBook, 0.13f, Medium::Cloth);
    auto field =
        rectanglePlan({-1.615f, -size.z * 0.5f}, {size.x * 0.5f, size.z * 0.5f});

    addDrawnFrame(mesh, drawing, insetPlan(field, 0.19f), 0.05f, ink);
    addDrawnFrame(mesh, drawing, insetPlan(field, 0.33f), 0.022f, ink);
}

void addSmallBook(MeshData& mesh)
{
    auto frame = DeskLayout::smallBook();
    auto cloth = styleOf(DeskObject::SmallBook, 0.2f, Medium::Cloth);

    addSlab(mesh,
            frame,
            roundedPlan(rectanglePlan({-1.53f, -2.40f}, {-0.10f, 0.f}), 0.04f),
            0.f,
            0.05f,
            0.012f,
            cloth);
    addSlab(mesh,
            frame,
            roundedPlan(rectanglePlan({0.10f, -2.40f}, {1.44f, 0.f}), 0.04f),
            0.f,
            0.05f,
            0.012f,
            cloth);
    addSlab(mesh,
            frame,
            rectanglePlan({-0.10f, -2.38f}, {0.10f, -0.02f}),
            0.f,
            0.035f,
            0.01f,
            cloth);

    addLeafFan(mesh,
               frame,
               {.side = -1.f,
                .width = 1.42f,
                .steepest = radians(47.f),
                .leafCount = 14,
                .pageTone = 0.42f,
                .edgeTone = 0.74f});
    addLeafFan(mesh,
               frame,
               {.side = 1.f,
                .width = 1.32f,
                .steepest = radians(29.f),
                .leafCount = 10,
                .pageTone = 0.68f,
                .edgeTone = 0.6f});
}

void addMatchbook(MeshData& mesh)
{
    auto frame = DeskLayout::matchbook();
    auto half = DeskLayout::matchbookSize * 0.5f;
    auto top = DeskLayout::matchbookSize.y;
    auto cover = rectanglePlan({-half.x, -half.z}, {half.x, half.z});
    auto black = styleOf(DeskObject::Matchbook, 0.2f, Medium::Cloth);
    auto paper = styleOf(DeskObject::Matchbook, 0.82f, Medium::Paper);

    addSlab(mesh, frame, roundedPlan(cover, 0.03f), 0.f, 0.035f, 0.01f, black);
    addSlab(
        mesh, frame, insetPlan(cover, 0.035f), 0.035f, top - 0.035f, 0.004f, paper);
    addSlab(mesh, frame, roundedPlan(cover, 0.03f), top - 0.035f, top, 0.01f, black);

    // A band and a small device of our own where the print has a maker's name.
    auto drawing = frame.movedTo(frame.pointToWorld({0.f, top + 0.006f, 0.f}));
    auto gray = styleOf(DeskObject::Matchbook, 0.5f, Medium::Cloth);
    addDrawnFrame(mesh, drawing, insetPlan(cover, 0.09f), 0.03f, gray);

    for (auto along: {-0.42f, 0.f, 0.42f})
    {
        auto lozenge = Plan {{0.f, along - 0.17f},
                             {0.24f, along},
                             {0.f, along + 0.17f},
                             {-0.24f, along}};
        addDrawnFrame(mesh, drawing, lozenge, 0.055f, gray);
    }

    addElasticLoop(mesh, paper);
}
} // namespace MissingFigure
