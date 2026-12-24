#include "BirdSkinBuilder.h"

#include "BirdShape.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace MissingFigure
{
using namespace BirdShape;

namespace
{
constexpr auto secondaryCount = 7;
constexpr auto primaryCount = 8;

// The outward place where the arm's feathers end and the hand's begin.
constexpr auto handFrom = 0.5f;

// The wing line runs between these two places in the list of chords.
constexpr auto wingLineAt = 3;
constexpr auto featherFrom = 0.42f;

constexpr auto beakBase = 0.055f;

// Marks converge where the form narrows, as if ruled along it.
constexpr auto roundScale = 0.05f;
constexpr auto spanScale = 0.95f;

constexpr auto eyeRing = 5;
constexpr auto eyeColumn = 2;

float mix(float from, float to, float amount)
{
    return from + (to - from) * amount;
}
} // namespace

float BirdSkinBuilder::Rib::outwardAt(float chord) const
{
    auto opening = 0.025f + 0.05f * std::max(0.f, (chord - featherFrom) / 0.58f);
    auto apart = mix(0.06f, opening, smooth(0.36f, 0.52f, chord));
    return outward + side * featherWidth * apart;
}

float BirdSkinBuilder::Rib::shortening() const
{
    auto fromMiddle = std::abs(2.f * place - 1.f);
    auto depth = mix(0.035f, 0.17f, smooth(0.45f, 0.95f, outward));
    return depth * std::pow(fromMiddle, 2.4f);
}

BirdSkinBuilder::BirdSkinBuilder(const BirdLook& lookToUse)
    : look(lookToUse)
    , isNear(lookToUse.detail == BirdDetail::Near)
{
}

BirdSkin BirdSkinBuilder::build()
{
    chooseLayout();
    addRibs();
    addBody();
    addWing();
    addTailEnd();
    addContour();
    return std::move(skin);
}

void BirdSkinBuilder::chooseLayout()
{
    auto before = Vector<float> {0.03f, 0.07f, 0.115f, 0.2f, 0.33f};
    auto after = Vector<float> {0.76f, 0.86f, 1.f};
    chords = {0.18f, 0.66f};
    columns = 12;

    if (isNear)
    {
        before = {0.007f, 0.02f, 0.038f, beakBase, 0.066f,
                  0.08f,  0.094f, 0.108f, 0.124f, 0.145f,
                  0.17f,  0.205f, 0.245f, 0.285f, 0.32f,
                  0.355f, 0.385f, 0.41f};
        after = {0.7f,  0.735f, 0.77f, 0.8f,  0.83f, 0.86f,
                 0.89f, 0.92f,  0.95f, 0.98f, 1.f};
        chords = {0.03f, 0.1f, 0.22f, 0.37f, 0.4f, 0.54f, 0.7f, 0.86f, 0.96f};
        columns = 24;
    }

    rings = before;
    openingFrom = rings.size();

    for (auto chord: chords)
        rings.add(mix(wingFrom, wingTo, chord));

    openingTo = rings.size() - 1;

    for (auto ring: after)
        rings.add(ring);
}

void BirdSkinBuilder::addRibs()
{
    if (!isNear)
    {
        for (auto outward: {0.f, 0.18f, 0.34f, 0.48f, 0.62f, 0.76f, 0.89f, 1.f})
            ribs.add({.outward = outward});

        return;
    }

    constexpr auto featherCount = secondaryCount + primaryCount;

    auto edgeOf = [](int feather)
    {
        if (feather <= secondaryCount)
            return handFrom * (float) feather / (float) secondaryCount;

        return mix(handFrom,
                   1.f,
                   (float) (feather - secondaryCount) / (float) primaryCount);
    };

    for (auto feather = 0; feather < featherCount; ++feather)
    {
        auto from = edgeOf(feather);
        auto width = edgeOf(feather + 1) - from;

        ribs.add({.outward = from,
                  .side = feather == 0 ? 0.f : 1.f,
                  .featherWidth = width,
                  .place = 0.f});

        for (auto place: {0.12f, 0.29f, 0.5f, 0.71f, 0.88f})
            ribs.add({.outward = from + width * place,
                      .featherWidth = width,
                      .place = place});

        auto isLast = feather == featherCount - 1;
        ribs.add({.outward = from + width,
                  .side = isLast ? 0.f : -1.f,
                  .featherWidth = width,
                  .place = 1.f,
                  .opensGap = !isLast});
    }
}

int BirdSkinBuilder::addPoint(const Vec3& position, float wingShare)
{
    auto addOne = [&](const Vec3& place)
    {
        skin.points.add(place);
        skin.wingShares.add(wingShare);
        mirrorOf.add(skin.points.size() - 1);
        return skin.points.size() - 1;
    };

    constexpr auto onMiddle = 1.e-6f;

    if (std::abs(position.x) < onMiddle)
        return addOne({0.f, position.y, position.z});

    auto right = addOne(position);
    auto left = addOne({-position.x, position.y, position.z});
    mirrorOf[right] = left;
    mirrorOf[left] = right;
    return right;
}

void BirdSkinBuilder::addTriangle(const Corner& a,
                                  const Corner& b,
                                  const Corner& c,
                                  float tone)
{
    auto vertexFor = [&](const Corner& corner, bool isLeft)
    {
        auto point = isLeft ? mirrored(corner.point) : corner.point;
        const auto& surface = corner.surface;
        auto key =
            VertexKey {point, (int) corner.sheet, surface.x, surface.y, tone};
        auto [found, isNew] = vertexOf.try_emplace(key, skin.vertices.size());

        if (isNew)
        {
            auto [owner, isFirst] = normalOwnerOf.try_emplace(
                {point, (int) corner.sheet}, skin.vertices.size());
            skin.vertices.add(
                {.point = point,
                 .normalOwner = owner->second,
                 .before = isLeft ? mirrored(corner.before) : corner.before,
                 .after = isLeft ? mirrored(corner.after) : corner.after,
                 .surface = surface,
                 .tone = tone});
        }

        skin.indices.add((std::uint32_t) found->second);
    };

    vertexFor(a, false);
    vertexFor(b, false);
    vertexFor(c, false);

    vertexFor(a, true);
    vertexFor(c, true);
    vertexFor(b, true);
}

void BirdSkinBuilder::addQuad(const Corner& a,
                              const Corner& b,
                              const Corner& c,
                              const Corner& d,
                              float tone)
{
    addTriangle(a, b, c, tone);
    addTriangle(a, c, d, tone);
}

int BirdSkinBuilder::ringPoint(int ring, int column) const
{
    return bodyPoints[ring * columns + (column + columns) % columns];
}

// The points inside the opening are left out.
bool BirdSkinBuilder::isInOpening(int ring, int column) const
{
    return ring > openingFrom && ring < openingTo && column == 0;
}

bool BirdSkinBuilder::isEye(int ring, int column) const
{
    return isNear && ring == eyeRing + 1 && column == eyeColumn;
}

BirdSkinBuilder::Corner BirdSkinBuilder::bodyCorner(int ring, int column) const
{
    auto corner = Corner {};
    corner.point = ringPoint(ring, column);

    auto neighbour = [&](int other)
    {
        auto isThere = other >= 0 && other < rings.size()
                       && !isInOpening(other, column) && !isEye(other, column);
        return isThere ? ringPoint(other, column) : corner.point;
    };

    corner.before = ring == 0 ? beakTip : neighbour(ring - 1);
    corner.after = neighbour(ring + 1);

    auto around = twoPi * (float) column / (float) columns;
    corner.surface = {rings[ring], around * roundScale};
    return corner;
}

void BirdSkinBuilder::addBody()
{
    beakTip = addPoint(bodyPoint(0.f, 0.f), 0.f);
    auto quarter = columns / 4;

    for (auto ring = 0; ring < rings.size(); ++ring)
    {
        auto first = bodyPoints.size();

        for (auto column = 0; column < columns; ++column)
            bodyPoints.add(-1);

        for (auto column = -quarter; column <= quarter; ++column)
        {
            if (isInOpening(ring, column) || isEye(ring, column))
                continue;

            auto around = twoPi * (float) column / (float) columns;
            auto place = bodyPoint(rings[ring], around);

            if (std::abs(column) == quarter)
                place.x = 0.f;

            // Feathers with rounded ends across the tail.
            if (isNear && column % 2 == 0)
                place.z -= 0.009f * smooth(0.95f, 1.f, rings[ring]);

            auto point = addPoint(place, 0.f);
            bodyPoints[first + (column + columns) % columns] = point;
            bodyPoints[first + (columns / 2 - column + columns) % columns] =
                mirrored(point);
        }
    }

    auto sheetOf = [&](int ring, int column)
    {
        constexpr auto tailFrom = 0.84f;

        if (rings[ring] < tailFrom)
            return Sheet::Round;

        return column >= 0 ? Sheet::Back : Sheet::Belly;
    };

    for (auto column = -quarter; column < quarter; ++column)
    {
        auto tip = bodyCorner(0, column);
        tip.after = tip.point;
        tip.point = tip.before = beakTip;
        tip.surface.x = 0.f;
        addTriangle(tip, bodyCorner(0, column + 1), bodyCorner(0, column), look.beakTone);
    }

    for (auto ring = 0; ring + 1 < rings.size(); ++ring)
        for (auto column = -quarter; column < quarter; ++column)
        {
            if (ring >= openingFrom && ring < openingTo
                && (column == -1 || column == 0))
                continue;

            if (isNear && (ring == eyeRing || ring == eyeRing + 1)
                && (column == eyeColumn - 1 || column == eyeColumn))
                continue;

            auto isBeak = isNear && rings[ring + 1] <= beakBase + 1.e-4f;
            auto corners = Array<Corner, 4> {bodyCorner(ring, column),
                                             bodyCorner(ring, column + 1),
                                             bodyCorner(ring + 1, column + 1),
                                             bodyCorner(ring + 1, column)};

            corners[0].sheet = corners[1].sheet = sheetOf(ring, column);
            corners[2].sheet = corners[3].sheet = sheetOf(ring + 1, column);

            addQuad(corners[0],
                    corners[1],
                    corners[2],
                    corners[3],
                    isBeak ? look.beakTone : look.featherTone);
        }

    if (isNear)
        addEye();
}

// In place of the four faces round one point of the head: a ring and a pupil.
void BirdSkinBuilder::addEye()
{
    constexpr auto sides = 16;
    constexpr auto front = eyeRing;
    constexpr auto back = eyeRing + 2;
    constexpr auto low = eyeColumn - 1;
    constexpr auto high = eyeColumn + 1;

    // Counter-clockwise from outside, as the head is seen facing right.
    auto edge = Vector<Corner> {bodyCorner(front, eyeColumn),
                                bodyCorner(front, high),
                                bodyCorner(front + 1, high),
                                bodyCorner(back, high),
                                bodyCorner(back, eyeColumn),
                                bodyCorner(back, low),
                                bodyCorner(front + 1, low),
                                bodyCorner(front, low)};

    auto along = rings[front + 1];
    auto around = twoPi * (float) eyeColumn / (float) columns;
    auto pointsOf = [&](float radius, float raised)
    {
        // As it is felt here, where the columns are parted.
        constexpr auto headRadius = 0.032f;
        auto result = Vector<Corner> {};

        for (auto side = 0; side < sides; ++side)
        {
            // From the front, by way of the top.
            auto turn = twoPi * (float) side / (float) sides;
            auto place = Vec2 {along - radius * std::cos(turn),
                               around + radius / headRadius * std::sin(turn)};
            auto position = bodyPoint(place.x, place.y);
            position.x += raised;

            auto corner = Corner {};
            corner.point = addPoint(position, 0.f);
            corner.before = edge[0].point;
            corner.after = edge[4].point;
            corner.surface = {place.x, place.y * roundScale};
            result.add(corner);
        }

        return result;
    };

    auto rim = pointsOf(0.0074f, 0.0003f);
    auto pupil = pointsOf(0.0042f, 0.0012f);

    for (auto part = 0; part < edge.size(); ++part)
    {
        const auto& corner = edge[part];
        const auto& next = edge[(part + 1) % edge.size()];
        const auto& own = rim[part * 2];
        const auto& between = rim[part * 2 + 1];
        const auto& last = rim[(part * 2 + 2) % sides];

        addTriangle(corner, between, own, look.featherTone);
        addTriangle(corner, next, between, look.featherTone);
        addTriangle(next, last, between, look.featherTone);
    }

    auto centre = pupil[0];
    auto middle = bodyPoint(along, around);
    middle.x += 0.0018f;
    centre.point = addPoint(middle, 0.f);
    centre.surface = {along, around * roundScale};

    for (auto side = 0; side < sides; ++side)
    {
        auto next = (side + 1) % sides;
        addQuad(rim[side], rim[next], pupil[next], pupil[side], look.eyeRingTone);
        addTriangle(pupil[side], pupil[next], centre, look.pupilTone);
    }
}

// Joins the back to the belly at the end of the tail.
void BirdSkinBuilder::addTailEnd()
{
    auto last = rings.size() - 1;
    auto quarter = columns / 4;

    auto cornerAt = [&](int column)
    {
        auto corner = bodyCorner(last, column);
        corner.sheet = Sheet::Cap;
        return corner;
    };

    addTriangle(cornerAt(0), cornerAt(1), cornerAt(-1), look.featherTone);

    for (auto column = 1; column < quarter; ++column)
        addQuad(cornerAt(column),
                cornerAt(column + 1),
                cornerAt(-column - 1),
                cornerAt(-column),
                look.featherTone);
}

float BirdSkinBuilder::chordAt(int place) const
{
    auto count = chords.size();

    if (place == 0)
        return 0.f;

    if (place <= count)
        return chords[place - 1];

    if (place == count + 1)
        return 1.f;

    return chords[2 * count + 1 - place];
}

int BirdSkinBuilder::loopPoint(int rib, int place) const
{
    place = (place + loopSize()) % loopSize();

    if (rib >= 0)
        return wingPoints[rib * loopSize() + place];

    auto count = chords.size();

    if (place == 0)
        return ringPoint(openingFrom, 0);

    if (place <= count)
        return ringPoint(openingFrom + place - 1, 1);

    if (place == count + 1)
        return ringPoint(openingTo, 0);

    return ringPoint(openingFrom + 2 * count + 1 - place, -1);
}

Vec3 BirdSkinBuilder::ribPosition(const Rib& rib, int place) const
{
    auto chord = chordAt(place);

    // The wing line is cut to a point at both ends.
    if (isNear && (chord == chords[wingLineAt] || chord == chords[wingLineAt + 1]))
    {
        auto middleOfLine = (chords[wingLineAt] + chords[wingLineAt + 1]) * 0.5f;
        auto breadth = 0.12f
                       + 0.88f * smooth(0.f, 0.3f, rib.outward)
                             * (1.f - smooth(0.6f, 1.f, rib.outward));
        chord = mix(middleOfLine, chord, breadth);
    }

    auto outward = rib.outwardAt(chord);
    auto isFeather = smooth(0.5f, 1.f, chord);
    auto reached = isNear ? chord * (1.f - rib.shortening() * isFeather) : chord;

    auto from = leadingEdge(outward);
    auto position = from + (trailingEdge(outward) - from) * reached;
    position.y += wingArch(outward, chord);

    // Each feather lies a little over the next.
    if (isNear)
        position.y += (0.5f - rib.place) * 0.0028f * smooth(0.4f, 0.75f, chord);

    auto isEdge = place == 0 || place == chords.size() + 1;

    if (!isEdge)
        position.y += wingThickness(outward, chord)
                      * (place <= chords.size() ? 1.f : -1.f);

    return position;
}

BirdSkinBuilder::Corner
    BirdSkinBuilder::wingCorner(int rib, int place, bool isBelly) const
{
    auto trailing = chords.size() + 1;
    place = (place + loopSize()) % loopSize();

    // Toward the leading edge the places fall on the back and rise on the belly.
    auto ahead = isBelly ? place + 1 : place - 1;
    auto behind = isBelly ? place - 1 : place + 1;

    auto corner = Corner {};
    corner.point = loopPoint(rib, place);
    corner.before = place == 0 ? corner.point : loopPoint(rib, ahead);
    corner.after = place == trailing ? corner.point : loopPoint(rib, behind);

    // Without the points that round them, the leading edge is as sharp as the other,
    // and so is the turn from the body into the wing.
    auto isSharp = isNear ? rib >= 0 && place == trailing
                          : rib < 0 || place == 0 || place == trailing;

    if (isSharp)
        corner.sheet = isBelly ? Sheet::Belly : Sheet::Back;

    if (place == 0 && isBelly)
        corner.after = loopPoint(rib, -1);

    auto outward = rib < 0 ? -0.03f : ribs[rib].outwardAt(chordAt(place));
    auto chordLength =
        length(trailingEdge(outward) - leadingEdge(outward)) * chordAt(place);

    // Clear of the marks of the body and of the other side.
    corner.surface = {chordLength, outward * spanScale + (isBelly ? 3.f : 2.f)};
    return corner;
}

void BirdSkinBuilder::addWing()
{
    for (const auto& rib: ribs)
        for (auto place = 0; place < loopSize(); ++place)
            wingPoints.add(addPoint(ribPosition(rib, place), 1.f));

    auto count = chords.size();
    auto last = ribs.size() - 1;

    auto toneOf = [&](int rib, int place)
    {
        if (!isNear || rib < 0)
            return look.featherTone;

        auto isBelly = place > count;
        auto chord = isBelly ? 2 * count + 1 - place : place;
        auto outward = ribs[rib].outward;
        auto isWingLine =
            chord == wingLineAt + 1 && outward > 0.05f && outward < 0.93f;
        auto isGap = ribs[rib].opensGap && chord > wingLineAt + 2;
        return isWingLine || isGap ? look.cutTone : look.featherTone;
    };

    for (auto rib = -1; rib < last; ++rib)
        for (auto place = 0; place < loopSize(); ++place)
        {
            auto isBelly = place > count;
            addQuad(wingCorner(rib, place, isBelly),
                    wingCorner(rib, place + 1, isBelly),
                    wingCorner(rib + 1, place + 1, isBelly),
                    wingCorner(rib + 1, place, isBelly),
                    toneOf(rib, place));
        }

    // The outer side of the last feather.
    auto cornerAt = [&](int place)
    {
        auto corner = wingCorner(last, place, place > count + 1);
        corner.sheet = Sheet::Cap;
        return corner;
    };

    addTriangle(cornerAt(0), cornerAt(1), cornerAt(-1), look.featherTone);

    for (auto place = 1; place < count; ++place)
        addQuad(cornerAt(place),
                cornerAt(place + 1),
                cornerAt(-place - 1),
                cornerAt(-place),
                look.featherTone);

    addTriangle(
        cornerAt(count), cornerAt(count + 1), cornerAt(count + 2), look.featherTone);
}

void BirdSkinBuilder::addContour()
{
    auto right = Vector<int> {};
    auto trailing = chords.size() + 1;
    auto last = ribs.size() - 1;

    for (auto ring = 0; ring <= openingFrom; ++ring)
        right.add(ringPoint(ring, 0));

    for (auto rib = 0; rib < last; ++rib)
        right.add(loopPoint(rib, 0));

    for (auto place = 0; place <= trailing; ++place)
        right.add(loopPoint(last, place));

    for (auto rib = last - 1; rib >= 0; --rib)
        right.add(loopPoint(rib, trailing));

    for (auto ring = openingTo; ring < rings.size(); ++ring)
        right.add(ringPoint(ring, 0));

    for (auto column = 1; column < columns / 4; ++column)
        right.add(ringPoint(rings.size() - 1, column));

    skin.contour.add(beakTip);

    for (auto point: right)
        skin.contour.add(mirrored(point));

    skin.contour.add(ringPoint(rings.size() - 1, columns / 4));

    for (auto index = right.size() - 1; index >= 0; --index)
        skin.contour.add(right[index]);
}
} // namespace MissingFigure
