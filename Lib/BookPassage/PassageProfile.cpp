#include "PassageProfile.h"

#include <Court/CourtGravity.h>
#include <Desk/DeskLayout.h>

#include <algorithm>
#include <cmath>
#include <iterator>

namespace MissingFigure
{
namespace
{
// The drawn book, in the desk's units and across from its middle; as addBigBook()
// has it, and the tests hold this to that.
namespace Drawn
{
constexpr auto boardFront = DeskLayout::bigBookSize.x * 0.5f;
constexpr auto boardBack = -1.615f;
constexpr auto height = DeskLayout::bigBookSize.y;
constexpr auto boardHeight = 0.09f;
constexpr auto bevel = 0.02f;
constexpr auto pagesShort = 0.10f;
constexpr auto arcSteps = 14;

float bulgeAt(float amount)
{
    auto offMiddle = 2.f * amount - 1.f;
    return std::sqrt(std::max(0.f, 1.f - offMiddle * offMiddle));
}

float insetOf(int layer)
{
    constexpr auto insets = Array<float, 5> {0.f, 0.022f, 0.006f, 0.030f, 0.012f};
    return insets[layer % 5];
}

float foreEdge(int layer, float amount)
{
    return 1.70f - 0.13f * bulgeAt(amount) - insetOf(layer);
}

float backEdge(float amount)
{
    return -1.60f - 0.30f * bulgeAt(amount);
}
} // namespace Drawn

// Where something that far across the drawn book is from its foot.
float across(float drawnX)
{
    return (Drawn::boardFront - drawnX) * passageDeskScale;
}

namespace Stair
{
constexpr auto run = courtUnit;
constexpr auto layer = courtUnit / (float) layersPerStep;
constexpr auto height = courtUnit * (float) passageStepCount;

// The top step is a landing up to the newel.
constexpr auto back = height + 0.6f;
constexpr auto newelHeight = height + 0.4f;
constexpr auto newelDepth = 0.46f;
} // namespace Stair

// The top one is one step alone.
int stepOf(int piece)
{
    return piece / layersPerStep;
}

// The changes, one after another but overlapping, in shares of the way.
float backAmount(float along)
{
    return passageEase(along, 0.15f, 0.9f);
}

float heightAmount(float along)
{
    return passageEase(along, 0.2f, 0.88f);
}

float splitAmount(float along)
{
    return passageEase(along, 0.06f, 0.44f);
}

// The lower steps draw in first, and the cover comes over the pages last.
float stackAmount(int piece, float along)
{
    auto late = 0.1f * (float) piece / (float) upperBoardPiece;
    return passageEase(along, 0.22f + late, 0.78f + late);
}

float toneAmount(int piece, float along)
{
    auto shift = 0.06f * unevenness(piece + 40);
    return passageEase(along, 0.24f + shift, 0.68f + shift);
}

// Loose leaves in the middle of the way, closed at either end.
float looseness(float along)
{
    return passageEase(along, 0.12f, 0.42f) * (1.f - passageEase(along, 0.6f, 0.9f));
}

float swayOf(int piece, float along, float metres)
{
    auto phase = pi * unevenness(piece + 90);
    return std::sin(along / metres * twoPi + phase);
}

// Of the boundary under a piece; the one over the last is the top.
float levelAt(int boundary, float along)
{
    auto stair = Stair::layer * (float) boundary;

    if (boundary == passagePieceCount - 1)
        stair = Stair::height;

    constexpr auto pages = Drawn::height - 2.f * Drawn::boardHeight;
    auto book = Drawn::boardHeight
                + pages * (float) (boundary - 1) / (float) pageLayerCount;

    if (boundary == 0)
        book = 0.f;

    if (boundary == passagePieceCount - 1)
        book = Drawn::height;

    return mixed(stair, book * passageDeskScale, heightAmount(along));
}

float bookFront(int piece, float amountUp)
{
    if (pieceKind(piece) != PieceKind::Pages)
        return 0.f;

    auto layer = piece - 1;
    return across(
        Drawn::foreEdge(layer, ((float) layer + amountUp) / (float) pageLayerCount));
}

// A step's three layers come apart into treads a third as deep before the whole
// draws in to the book's edge.
float frontAt(int piece, float amountUp, float along)
{
    auto step = Stair::run * (float) stepOf(piece);
    auto leaves = Stair::run / (float) layersPerStep * (float) piece;
    auto apart = mixed(step, leaves, splitAmount(along));
    auto sway = 0.02f * looseness(along) * swayOf(piece, along, 4.1f);

    return mixed(apart, bookFront(piece, amountUp), stackAmount(piece, along)) + sway;
}

PieceOutline boardOutline(int piece, float along)
{
    auto bottom = levelAt(piece, along);
    auto top = levelAt(piece + 1, along);
    auto front = frontAt(piece, 0.f, along);
    auto back = mixed(Stair::back, across(Drawn::boardBack), backAmount(along));

    // Never quite nothing, so that the corners stay apart.
    auto bevel = mixed(0.0004f,
                       Drawn::bevel * passageDeskScale,
                       passageEase(along, 0.4f, 0.88f));

    return {{front + bevel, bottom},
            {back - bevel, bottom},
            {back, bottom + bevel},
            {back, top - bevel},
            {back - bevel, top},
            {front + bevel, top},
            {front, top - bevel},
            {front, bottom + bevel}};
}

// How much of its height a layer gives up along its fore-edge.
float gapOf(int piece, float along)
{
    auto share = 0.46f + 0.16f * unevenness(piece + 7);
    share += 0.10f * swayOf(piece + 30, along, 5.3f);
    return share * looseness(along);
}

constexpr auto stripCount = 4;

PieceOutline pagesOutline(int piece, float along)
{
    constexpr auto leafDepth = 0.5f;

    auto layer = piece - 1;
    auto bottom = levelAt(piece, along);
    auto top = levelAt(piece + 1, along);
    auto thickness = top - bottom;
    auto open = gapOf(piece, along) * thickness;

    auto low = frontAt(piece, 0.f, along);
    auto high = frontAt(piece, 1.f, along);
    auto above = frontAt(piece + 1, 0.f, along);
    auto knee = std::max(high, above) + leafDepth;

    auto backAt = [&](float amountUp)
    {
        auto amount = ((float) layer + amountUp) / (float) pageLayerCount;
        return mixed(
            Stair::back, across(Drawn::backEdge(amount)), backAmount(along));
    };

    auto outline = PieceOutline {{low, bottom},
                                 {backAt(0.f), bottom},
                                 {backAt(1.f), top},
                                 {knee, top}};

    for (auto strip = 0; strip < stripCount; ++strip)
    {
        auto down = (float) strip / (float) stripCount;
        outline.add({mixed(high, low, down), mixed(top - open, bottom, down)});
    }

    return outline;
}

float powerOf(float value, float exponent)
{
    return std::copysign(std::pow(std::abs(value), exponent), value);
}

// The shell round the back, whose inside is shut at the court.
PieceOutline bindingOutline(float along)
{
    auto amount = backAmount(along);
    auto outline = PieceOutline {};

    auto add = [&](const Vec2& stair, const Vec2& drawn)
    {
        outline.add(
            {mixed(stair.x, across(drawn.x), amount),
             mixed(stair.y, drawn.y * passageDeskScale, heightAmount(along))});
    };

    constexpr auto height = Drawn::height;
    constexpr auto shoulder = 0.09f;

    // From the hinge at the foot, out round the back and up to the top...
    add({Stair::back, 0.f}, {-1.625f, 0.005f});
    add({Stair::back + shoulder, 0.f}, {-1.75f, 0.005f});

    for (auto step = Drawn::arcSteps - 1; step > 0; --step)
    {
        auto angle = pi * (float) step / (float) Drawn::arcSteps;
        auto stair =
            Vec2 {Stair::back + shoulder
                      + (Stair::newelDepth - shoulder)
                            * std::pow(std::sin(angle), 0.35f),
                  Stair::newelHeight * 0.5f * (1.f + powerOf(std::cos(angle), 0.35f))};

        add(stair,
            {-1.75f - 0.36f * std::pow(std::sin(angle), 0.8f),
             height * 0.5f + (height * 0.5f - 0.005f) * std::cos(angle)});
    }

    add({Stair::back + shoulder, Stair::newelHeight}, {-1.75f, height - 0.005f});
    add({Stair::back + shoulder * 0.7f, Stair::newelHeight},
        {-1.71f, height - 0.055f});
    add({Stair::back + shoulder * 0.4f, Stair::newelHeight},
        {-1.665f, height - 0.055f});
    add({Stair::back, Stair::newelHeight}, {-1.625f, height - 0.005f});

    // ... and down the inside again.
    auto insideAt = [](int index)
    {
        constexpr auto count = 2 * 2 + Drawn::arcSteps - 1;
        return Vec2 {Stair::back,
                     Stair::height
                         * (1.f - (float) (index + 1) / (float) (count + 1))};
    };

    add(insideAt(0), {-1.625f, height - 0.115f});
    add(insideAt(1), {-1.75f, height - 0.115f});

    for (auto step = 1; step < Drawn::arcSteps; ++step)
    {
        auto angle = pi * (float) step / (float) Drawn::arcSteps;
        add(insideAt(step + 1),
            {-1.75f - 0.30f * std::pow(std::sin(angle), 0.8f),
             height * 0.5f + (height * 0.5f - 0.12f) * std::cos(angle)});
    }

    add(insideAt(Drawn::arcSteps + 1), {-1.75f, 0.075f});
    add(insideAt(Drawn::arcSteps + 2), {-1.625f, 0.075f});

    return outline;
}

// Sides of the binding, from its foot: a step to the hinge, the back, and the same
// again at the top before the inside begins.
constexpr auto firstBackSide = 1;
constexpr auto lastBackSide = firstBackSide + Drawn::arcSteps - 1;
constexpr auto lastOutsideSide = lastBackSide + 3;

// Finer lines within each layer, for as long as the leaves are loose.
float strataAt(int side, float along)
{
    constexpr auto shades = Array<float, stripCount> {0.05f, -0.17f, 0.08f, -0.12f};
    auto shown =
        passageEase(along, 0.16f, 0.46f) * (1.f - passageEase(along, 0.72f, 0.96f));
    return shades[side] * shown;
}
} // namespace

float unevenness(int seed)
{
    auto wave = std::sin((float) seed * 12.9898f + 4.137f) * 437.585f;
    return (wave - std::floor(wave)) * 2.f - 1.f;
}

PieceKind pieceKind(int piece)
{
    if (piece == 0)
        return PieceKind::LowerBoard;

    if (piece == upperBoardPiece)
        return PieceKind::UpperBoard;

    return piece == bindingPiece ? PieceKind::Binding : PieceKind::Pages;
}

PieceOutline pieceOutline(int piece, float along)
{
    auto inside = std::clamp(along, 0.f, passageLength);

    switch (pieceKind(piece))
    {
        case PieceKind::Pages:
            return pagesOutline(piece, inside);

        case PieceKind::Binding:
            return bindingOutline(inside);

        case PieceKind::LowerBoard:
        case PieceKind::UpperBoard:
            break;
    }

    return boardOutline(piece, inside);
}

SideKind sideKind(int piece, int side)
{
    switch (pieceKind(piece))
    {
        case PieceKind::Pages:
        {
            constexpr auto kinds = Array<SideKind, 4> {
                SideKind::Under, SideKind::Back, SideKind::Tread, SideKind::Tread};
            return side < 4 ? kinds[side] : SideKind::Front;
        }

        case PieceKind::Binding:
            return SideKind::Round;

        case PieceKind::LowerBoard:
        case PieceKind::UpperBoard:
            break;
    }

    if (side == 0)
        return SideKind::Under;

    if (side <= 3)
        return SideKind::Back;

    return side == 4 ? SideKind::Tread : SideKind::Front;
}

float sideTone(int piece, int side, bool isAtEnd, float along)
{
    constexpr auto stoneTread = 0.86f;
    constexpr auto stoneRiser = 0.72f;

    auto kind = sideKind(piece, side);
    auto amount = toneAmount(piece, along);

    if (pieceKind(piece) == PieceKind::Binding)
    {
        auto isGroove = side < firstBackSide || side > lastBackSide;
        auto isInside = side > lastOutsideSide;
        return mixed(isInside ? 0.5f : 0.8f, isGroove ? 0.17f : 0.51f, amount);
    }

    auto stone = kind == SideKind::Front   ? stoneRiser
                 : kind == SideKind::Tread ? stoneTread
                                           : 0.5f;

    if (pieceKind(piece) != PieceKind::Pages)
        return mixed(stone, 0.39f, amount);

    if (kind != SideKind::Front)
    {
        // Between the leaves it grows dark.
        auto isDeep = kind != SideKind::Tread || side == 2 || !isAtEnd;
        auto shaded = mixed(0.7f, isDeep ? 0.12f : 0.74f, looseness(along));
        return mixed(stone, shaded, amount);
    }

    auto edge = (piece - 1) % 2 == 0 ? 0.66f : 0.42f;
    return mixed(stone, edge, amount) + strataAt(side - 4, along);
}

float endTone(int piece, float along)
{
    constexpr auto stone = 0.76f;
    auto amount = toneAmount(piece, along);

    if (pieceKind(piece) == PieceKind::Binding)
        return mixed(stone, 0.35f, amount);

    if (pieceKind(piece) != PieceKind::Pages)
        return mixed(stone, 0.39f, amount);

    return mixed(stone, (piece - 1) % 2 == 0 ? 0.66f : 0.42f, amount);
}

Medium pieceMedium(int piece, float along)
{
    auto share = along / passageLength;
    auto stoneEnds = 0.34f + 0.12f * unevenness(piece + 11);
    auto paperBegins = 0.56f + 0.1f * unevenness(piece + 23);

    if (share < stoneEnds)
        return Medium::Stone;

    if (pieceKind(piece) == PieceKind::Binding)
        return Medium::Cloth;

    return share < paperBegins ? Medium::Skin : Medium::Paper;
}

float pieceOverrun(int piece)
{
    switch (pieceKind(piece))
    {
        case PieceKind::Pages:
            return (Drawn::pagesShort + Drawn::insetOf(piece - 1)) * passageDeskScale;

        case PieceKind::Binding:
            return 0.f;

        case PieceKind::LowerBoard:
        case PieceKind::UpperBoard:
            break;
    }

    // Fills the drawn boards' rounded corners.
    return 0.07f * passageDeskScale;
}

float passageDepth(float along)
{
    auto deepest = 0.f;

    for (const auto& corner: pieceOutline(bindingPiece, along))
        deepest = std::max(deepest, corner.x);

    return deepest;
}
} // namespace MissingFigure
