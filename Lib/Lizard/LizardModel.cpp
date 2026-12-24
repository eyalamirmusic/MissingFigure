#include "LizardModel.h"

#include "TileOutline.h"

#include <algorithm>
#include <cmath>
#include <span>

namespace MissingFigure
{
namespace
{
// A row across the trunk. `left` and `right` are places on the outline, in corners;
// between two rows neither side passes a corner, so the rows in between stay on it.
struct TrunkStation
{
    float left;
    float right;

    // Rows from here to the next station.
    int steps;

    // The solid animal: how far ahead of its middle, and its section there.
    float ahead;
    float halfWidth;
    float top;
    float bottom;
    float axisHeight;
};

constexpr TrunkStation trunkStations[] = {
    // Head
    {4.f, 3.f, 4, 1.37f, 0.070f, 0.030f, 0.030f, 0.335f},
    {5.f, 2.f, 7, 1.26f, 0.135f, 0.080f, 0.055f, 0.345f},
    {6.f, 1.f, 4, 1.10f, 0.178f, 0.122f, 0.075f, 0.350f},
    {6.5f, 0.f, 3, 1.02f, 0.196f, 0.130f, 0.082f, 0.350f},
    {7.f, 87.f, 4, 0.94f, 0.192f, 0.126f, 0.088f, 0.345f},
    {8.f, 86.f, 3, 0.82f, 0.158f, 0.118f, 0.092f, 0.335f},
    {8.5f, 85.f, 2, 0.75f, 0.150f, 0.120f, 0.096f, 0.325f},
    {8.8f, 84.f, 2, 0.69f, 0.158f, 0.126f, 0.102f, 0.315f},
    // Shoulders
    {9.f, 83.f, 12, 0.63f, 0.172f, 0.135f, 0.110f, 0.305f},
    // Flanks
    {21.f, 69.f, 4, 0.33f, 0.215f, 0.158f, 0.130f, 0.290f},
    {22.f, 68.85f, 4, 0.23f, 0.232f, 0.164f, 0.136f, 0.288f},
    {23.f, 68.45f, 4, 0.13f, 0.243f, 0.168f, 0.140f, 0.286f},
    {24.f, 68.f, 4, 0.03f, 0.248f, 0.169f, 0.142f, 0.285f},
    {25.f, 67.6f, 4, -0.07f, 0.244f, 0.167f, 0.139f, 0.285f},
    {26.f, 67.f, 4, -0.17f, 0.230f, 0.162f, 0.133f, 0.285f},
    // Hips
    {27.f, 66.f, 12, -0.27f, 0.208f, 0.155f, 0.125f, 0.283f},
    // Tail
    {41.f, 56.f, 3, -0.60f, 0.148f, 0.122f, 0.095f, 0.250f},
    {42.f, 55.f, 3, -0.70f, 0.128f, 0.108f, 0.084f, 0.228f},
    {43.f, 54.f, 4, -0.80f, 0.112f, 0.096f, 0.075f, 0.200f},
    {44.f, 53.5f, 4, -0.92f, 0.097f, 0.084f, 0.066f, 0.168f},
    {45.f, 53.f, 4, -1.05f, 0.084f, 0.073f, 0.058f, 0.138f},
    {46.f, 52.6f, 4, -1.19f, 0.071f, 0.062f, 0.050f, 0.110f},
    {47.f, 52.2f, 4, -1.34f, 0.058f, 0.051f, 0.042f, 0.085f},
    {48.f, 52.f, 4, -1.50f, 0.044f, 0.040f, 0.033f, 0.062f},
    {49.f, 51.f, 5, -1.66f, 0.030f, 0.028f, 0.023f, 0.040f},
    {50.f, 50.f, 0, -1.86f, 0.004f, 0.004f, 0.004f, 0.016f}};

constexpr auto shoulderStation = 8;
constexpr auto hipStation = 15;

// Columns across a trunk row. The close ones carry the double line down the spine.
constexpr float flatColumns[] = {
    0.f,    0.035f, 0.14f,  0.225f, 0.26f,  0.295f, 0.37f,  0.445f, 0.465f, 0.485f,
    0.515f, 0.535f, 0.555f, 0.63f,  0.705f, 0.74f,  0.775f, 0.86f,  0.965f, 1.f};
constexpr float solidColumns[] = {
    0.f,    0.075f, 0.155f, 0.225f, 0.265f, 0.305f, 0.365f, 0.42f,  0.45f,  0.483f,
    0.517f, 0.55f,  0.58f,  0.635f, 0.695f, 0.735f, 0.775f, 0.845f, 0.925f, 1.f};
constexpr auto trunkColumns = (int) std::size(flatColumns);
constexpr auto eyeColumn = 4;
constexpr auto nostrilColumn = 6;
constexpr auto spineLineColumn = 8;
constexpr auto eyeAhead = 1.1f;

// The outline's notches would make the double line jagged, so the middles of the
// rows are evened out over this many to either side.
constexpr auto spineEvening = 9;

constexpr auto toeCount = 4;
constexpr auto columnsPerToe = 3;
constexpr auto toeRows = 4;
constexpr auto limbColumns = toeCount * columnsPerToe;

struct LimbStation
{
    float front;
    float back;
};

struct ToeShape
{
    // From the foot's own heading, positive to the inside.
    float angle;
    float length;
};

struct LimbShape
{
    std::span<const LimbStation> stations;
    int steps;

    // Corners of the outline at the tips of the toes and between, inside first.
    Array<float, toeCount> tips;
    Array<float, toeCount + 1> valleys;

    std::span<const ToeShape> toes;
    std::span<const float> radii;
};

constexpr LimbStation leftForeStations[] = {{9.f, 21.f},
                                            {10.f, 20.7f},
                                            {11.f, 20.45f},
                                            {12.f, 20.2f},
                                            {13.f, 20.f},
                                            {14.f, 19.8f},
                                            {15.f, 19.6f},
                                            {15.5f, 19.5f}};
constexpr LimbStation rightForeStations[] = {
    {83.f, 69.f}, {82.f, 70.f}, {81.f, 71.f}, {80.f, 72.f}, {79.5f, 72.3f}};
constexpr LimbStation leftHindStations[] = {{27.f, 41.f},
                                            {28.f, 40.f},
                                            {29.f, 39.f},
                                            {30.f, 38.3f},
                                            {31.f, 38.f},
                                            {31.4f, 37.5f}};
constexpr LimbStation rightHindStations[] = {
    {66.f, 56.f}, {65.f, 56.4f}, {64.f, 57.f}, {63.f, 57.15f}, {62.5f, 57.3f}};

constexpr ToeShape foreToes[] = {{radians(44.f), 0.120f},
                                 {radians(14.f), 0.170f},
                                 {radians(-14.f), 0.175f},
                                 {radians(-44.f), 0.135f}};
constexpr ToeShape hindToes[] = {{radians(36.f), 0.120f},
                                 {radians(12.f), 0.180f},
                                 {radians(-12.f), 0.215f},
                                 {radians(-40.f), 0.165f}};

// Evenly spaced from the trunk to the roots of the toes.
constexpr float foreRadii[] = {0.115f, 0.088f, 0.063f, 0.058f, 0.050f, 0.062f};
constexpr float hindRadii[] = {0.135f, 0.114f, 0.080f, 0.064f, 0.054f, 0.064f};

constexpr auto palmHalfWidth = 0.075f;
constexpr auto palmLength = 0.07f;

LimbShape limbShape(LizardLimb limb)
{
    switch (limb)
    {
        case LizardLimb::LeftFore:
            return {leftForeStations,
                    2,
                    {16.f, 17.f, 18.f, 19.f},
                    {15.5f, 16.5f, 17.5f, 18.5f, 19.5f},
                    foreToes,
                    foreRadii};
        case LizardLimb::RightFore:
            return {rightForeStations,
                    4,
                    {79.f, 78.f, 76.f, 73.f},
                    {79.5f, 78.5f, 77.f, 74.f, 72.3f},
                    foreToes,
                    foreRadii};
        case LizardLimb::LeftHind:
            return {leftHindStations,
                    3,
                    {32.f, 33.f, 35.f, 37.f},
                    {31.4f, 32.5f, 34.f, 36.f, 37.5f},
                    hindToes,
                    hindRadii};
        case LizardLimb::RightHind:
            break;
    }

    return {rightHindStations,
            4,
            {62.f, 60.f, 59.f, 58.f},
            {62.5f, 61.f, 59.5f, 58.5f, 57.3f},
            hindToes,
            hindRadii};
}

float mix(float from, float to, float amount)
{
    return from + (to - from) * amount;
}

float mixSmoothly(float before, float from, float to, float after, float amount)
{
    auto square = amount * amount;
    auto cube = square * amount;
    return 0.5f
           * (2.f * from + (to - before) * amount
              + (2.f * before - 5.f * from + 4.f * to - after) * square
              + (3.f * from - before - 3.f * to + after) * cube);
}

float sampleEvenly(std::span<const float> values, float along)
{
    auto position = std::clamp(along, 0.f, 1.f) * (float) (values.size() - 1);
    auto index = std::min((int) position, (int) values.size() - 2);
    return mix(values[(std::size_t) index],
               values[(std::size_t) index + 1],
               position - (float) index);
}

float mixTones(float from, float to, float amount)
{
    return mix(from, to, std::clamp(amount, 0.f, 1.f));
}

struct Section
{
    float ahead;
    float halfWidth;
    float top;
    float bottom;
    float axisHeight;
};

Section sectionAt(int station, float amount)
{
    constexpr auto last = (int) std::size(trunkStations) - 1;
    const auto& before = trunkStations[std::max(0, station - 1)];
    const auto& from = trunkStations[station];
    const auto& to = trunkStations[std::min(last, station + 1)];
    const auto& after = trunkStations[std::min(last, station + 2)];

    auto smoothly = [&](float TrunkStation::* value)
    {
        return mixSmoothly(
            before.*value, from.*value, to.*value, after.*value, amount);
    };

    return {smoothly(&TrunkStation::ahead),
            smoothly(&TrunkStation::halfWidth),
            smoothly(&TrunkStation::top),
            smoothly(&TrunkStation::bottom),
            smoothly(&TrunkStation::axisHeight)};
}

class LizardModelBuilder
{
public:
    explicit LizardModelBuilder(const LizardLook& lookToUse)
        : look(lookToUse)
    {
    }

    LizardModel build()
    {
        buildTrunk();

        for (auto limb = 0; limb < lizardLimbCount; ++limb)
            buildLimb((LizardLimb) limb);

        layFlatMarks();
        addBellyTriangles();
        findContour();
        return std::move(model);
    }

private:
    using Row = Vector<int>;

    struct Point
    {
        Vec2 flat;
        int blendRow = 0;

        // On the outline, so shared by the back and the belly.
        bool isRim = false;
        float flatInk = 0.f;
        float backTone = 1.f;
        float bellyTone = 1.f;
        Vec2 surface;
    };

    int addVertex(const Point& point, float side)
    {
        constexpr auto inkHeight = 0.004f;

        auto rimInk = point.isRim ? 0.55f : 0.f;
        auto ink = std::max(point.flatInk, rimInk);
        auto index = model.vertices.size();
        auto isBelly = side < 0.f;
        auto height = isBelly ? 0.25f : point.isRim ? 0.6f : 1.f;

        model.vertices.add({.flatPoint = model.flatPoints.size() - 1,
                            .blendRow = point.blendRow,
                            .side = side,
                            .inkHeight = height * inkHeight,
                            .flatTone = mixTones(look.pageTone, 0.1f, ink),
                            .solidTone = isBelly ? point.bellyTone : point.backTone,
                            .before = index,
                            .after = index});
        model.surfaces.add(point.surface);
        return index;
    }

    // Returns the back's vertex; bellyOf() gives the other.
    int addPoint(const Point& point)
    {
        model.flatPoints.add(point.flat);
        auto back = addVertex(point, 1.f);
        belly.add(back);

        if (!point.isRim)
        {
            belly[back] = addVertex(point, -1.f);
            belly.add(belly[back]);
        }

        return back;
    }

    int bellyOf(int back) const { return belly[back]; }

    // A stem down the wrist that parts in two at the toes.
    bool isInFork(LizardLimb limb, int rowsFromToes, int column) const
    {
        if (!look.hasForkMark || limb != LizardLimb::LeftFore)
            return false;

        auto fromMiddle = std::abs(column - limbColumns / 2);
        constexpr int partings[] = {2, 1, 0, 0};
        return rowsFromToes < (int) std::size(partings)
               && fromMiddle == partings[rowsFromToes];
    }

    void linkAlong(int before, int after)
    {
        for (auto [first, second]:
             {Pair {before, after}, Pair {bellyOf(before), bellyOf(after)}})
        {
            model.vertices[first].after = second;
            model.vertices[second].before = first;
        }
    }

    Vec2 flatAt(int back) const
    {
        return model.flatPoints[model.vertices[back].flatPoint];
    }

    float flatArea(int a, int b, int c) const
    {
        auto along = flatAt(b) - flatAt(a);
        auto across = flatAt(c) - flatAt(a);
        return along.x * across.y - along.y * across.x;
    }

    void addTriangle(int a, int b, int c)
    {
        if (a == b || b == c || c == a)
            return;

        for (auto index: {a, b, c})
            model.indices.add((std::uint32_t) index);
    }

    // Between neighbouring rows, whose columns run from the animal's left as `sense`
    // is 1, or from its right as it is -1.
    void joinRows(const Row& first,
                  const Row& second,
                  int sense,
                  bool fansOut = false)
    {
        for (auto column = 0; column + 1 < first.size(); ++column)
        {
            auto a = first[column];
            auto b = second[column];
            auto c = second[column + 1];
            auto d = first[column + 1];

            if (sense < 0)
                std::swap(b, d);

            auto usual = std::min(flatArea(a, b, c), flatArea(a, c, d));
            auto other = std::min(flatArea(a, b, d), flatArea(b, c, d));
            auto hasPoint = b == c || c == d;

            // A triangle wholly on the outline would have no thickness under it.
            auto isFlap = [&](int first, int second, int third)
            {
                return bellyOf(first) == first && bellyOf(second) == second
                       && bellyOf(third) == third;
            };
            auto usualFlaps = isFlap(a, b, c) || isFlap(a, c, d);
            auto otherFlaps = isFlap(a, b, d) || isFlap(b, c, d);
            auto isUsual = usualFlaps == otherFlaps ? usual >= other : otherFlaps;

            // Creases that part toward the toes, as the fork does.
            if (fansOut && !usualFlaps && !otherFlaps
                && std::min(usual, other) > 1.e-5f)
                isUsual = column >= (first.size() - 1) / 2;

            if (hasPoint || isUsual)
            {
                addTriangle(a, b, c);
                addTriangle(a, c, d);
            }
            else
            {
                addTriangle(a, b, d);
                addTriangle(b, c, d);
            }
        }
    }

    void buildTrunk();
    void evenFlatSpine();
    int addTrunkPoint(int row,
                      int column,
                      const Section& section,
                      float opening,
                      const Vec2& left,
                      const Vec2& right);
    void addTrunkPlace(int vertex, int row, float right, float ahead, float up)
    {
        model.trunkPoints.add({vertex, row, right, ahead, up});
    }

    void buildLimb(LizardLimb limb);
    Row addLimbRow(LizardLimb limb, const LimbShape& shape, int row, int rowCount);
    Row addFootRow(LizardLimb limb, const LimbShape& shape, int rowCount);
    void addToe(LizardLimb limb,
                const LimbShape& shape,
                int toe,
                const Row& footRow,
                int blendRow);
    LimbStation limbStationAt(const LimbShape& shape, int row) const;

    void layFlatMarks();
    void addBellyTriangles();
    void findContour();

    struct Pair
    {
        int first;
        int second;
    };

    LizardLook look;
    LizardModel model;
    Vector<int> belly;
    Vector<Row> trunkGrid;
    Array<int, 2> rootRows;
};

int LizardModelBuilder::addTrunkPoint(int row,
                                      int column,
                                      const Section& section,
                                      float opening,
                                      const Vec2& left,
                                      const Vec2& right)
{
    auto angle = opening + solidColumns[column] * (pi - 2.f * opening);
    auto isEdge = column == 0 || column == trunkColumns - 1;
    auto isRim = row == 0 || (isEdge && opening <= 0.f);

    auto across = -std::cos(angle) * section.halfWidth;
    auto raised = std::pow(std::max(0.f, std::sin(angle)), 0.85f);
    auto isTail = section.ahead < -0.6f;
    auto isHead = section.ahead > 0.72f;

    // Rows of plates across the back, light and dark by turns.
    auto isGroove = row % 3 == 0;
    auto isPale = ((int) (solidColumns[column] * 15.f) + row / 3) % 2 == 0;
    auto plateTone = isGroove ? -0.14f : isPale ? 0.13f : -0.07f;
    auto plateHeight = isGroove ? -0.0035f : 0.0025f;
    auto onBack = std::clamp((raised - 0.15f) / 0.35f, 0.f, 1.f);
    auto detail = isHead ? 0.45f : isTail ? 0.8f : 1.f;

    auto backTone =
        look.skinTone + (plateTone * onBack + 0.06f * (1.f - onBack)) * detail;
    auto relief = plateHeight * onBack * detail * std::min(1.f, section.top * 8.f);

    // Eyes sit where the brow turns down to the cheek.
    auto mirrored = std::min(column, trunkColumns - 1 - column);
    auto eyeAlong = section.ahead - eyeAhead;
    auto eyeAcross = (solidColumns[mirrored] - solidColumns[eyeColumn]) * pi * 0.15f;
    auto eyeDistance = std::sqrt(eyeAlong * eyeAlong + eyeAcross * eyeAcross);
    auto eye = std::exp(-eyeDistance * eyeDistance / (0.042f * 0.042f));
    auto lid = std::clamp((eyeDistance - 0.017f) / 0.02f, 0.f, 1.f);
    relief += eye * 0.03f;
    backTone = mix(0.05f, mix(backTone, 0.9f, eye), lid);

    auto isNostril =
        std::abs(section.ahead - 1.325f) < 0.014f && mirrored == nostrilColumn;

    if (isNostril)
        backTone = 0.1f;

    auto isSpineLine = mirrored == spineLineColumn;
    auto lineStart = section.ahead < 0.98f && section.ahead > -1.45f;
    auto isFlatEye = mirrored == eyeColumn && std::abs(eyeAlong) < 0.028f;
    auto flatInk = isFlatEye ? 0.95f : isSpineLine && lineStart ? 0.6f : 0.f;

    // The snout's front edge is an arc.
    auto snout = std::max(0.f, 1.f - (float) row / 4.f);
    auto bulge = std::sin(angle) * 0.045f * snout;

    auto vertex = addPoint(
        {.flat = lerp(left, right, flatColumns[column]),
         .blendRow = row,
         .isRim = isRim,
         .flatInk = flatInk,
         .backTone = std::clamp(backTone, 0.f, 1.f),
         .bellyTone = 0.8f,
         .surface = {-section.ahead, (angle - halfPi) * section.halfWidth}});

    if (row == 0)
    {
        addTrunkPlace(vertex, row, across, bulge, 0.f);
        return vertex;
    }

    auto up = raised * (section.top + relief);
    auto side = across * (1.f + eye * 0.12f);
    addTrunkPlace(vertex, row, side, bulge, isRim ? 0.f : up);

    if (!isRim)
        addTrunkPlace(bellyOf(vertex), row, across, bulge, -raised * section.bottom);

    return vertex;
}

void LizardModelBuilder::buildTrunk()
{
    constexpr auto stationCount = (int) std::size(trunkStations);
    constexpr auto noseAhead = trunkStations[0].ahead;
    constexpr auto length = noseAhead - trunkStations[stationCount - 1].ahead;

    for (auto station = 0; station + 1 < stationCount; ++station)
    {
        const auto& from = trunkStations[station];
        const auto& to = trunkStations[station + 1];
        auto isShoulder = station == shoulderStation;
        auto isHip = station == hipStation;

        if (isShoulder || isHip)
            rootRows[isHip ? 1 : 0] = trunkGrid.size();

        // Where a limb hangs, the row ends on a line through the body instead.
        auto isRoot = isShoulder || isHip;
        auto leftFrom = tileOutlinePoint(from.left);
        auto leftTo = tileOutlinePoint(to.left);
        auto rightFrom = tileOutlinePoint(from.right);
        auto rightTo = tileOutlinePoint(to.right);
        auto rightEnd =
            to.right > from.right ? to.right - (float) tileCornerCount : to.right;

        for (auto step = 0; step < from.steps; ++step)
        {
            auto amount = (float) step / (float) from.steps;
            auto row = trunkGrid.size();
            auto section = sectionAt(station, amount);
            auto left = isRoot ? lerp(leftFrom, leftTo, amount)
                               : tileOutlinePoint(mix(from.left, to.left, amount));
            auto right = isRoot
                             ? lerp(rightFrom, rightTo, amount)
                             : tileOutlinePoint(mix(from.right, rightEnd, amount));

            // The right hip's line is nearly along the first of these rows.
            if (isHip)
                right.y -= 0.03f * std::sin(pi * amount);

            auto widest = isHip ? radians(50.f) : radians(46.f);
            auto opening = isRoot && step > 0
                               ? widest * std::pow(std::sin(pi * amount), 0.95f)
                               : 0.f;

            model.trunkRows.add({.ahead = section.ahead,
                                 .along = (noseAhead - section.ahead) / length,
                                 .axisHeight = section.axisHeight,
                                 .bellyDepth = section.bottom});

            auto& grid = trunkGrid.create();

            for (auto column = 0; column < trunkColumns; ++column)
                grid.add(addTrunkPoint(row, column, section, opening, left, right));
        }
    }

    const auto& tip = trunkStations[stationCount - 1];
    auto lastRow = trunkGrid.size();
    model.trunkRows.add({.ahead = tip.ahead,
                         .along = 1.f,
                         .axisHeight = tip.axisHeight,
                         .bellyDepth = tip.bottom});
    auto tipVertex = addPoint({.flat = tileOutlinePoint(tip.left),
                               .blendRow = lastRow,
                               .isRim = true,
                               .backTone = look.skinTone * 0.8f,
                               .surface = {-tip.ahead, 0.f}});
    addTrunkPlace(tipVertex, lastRow, 0.f, 0.f, 0.f);

    auto& tipRow = trunkGrid.create();

    for (auto column = 0; column < trunkColumns; ++column)
        tipRow.add(tipVertex);

    for (const auto& row: trunkGrid)
        model.blendRows.add({row.front(), row.back()});

    evenFlatSpine();

    for (auto row = 0; row + 1 < trunkGrid.size(); ++row)
    {
        joinRows(trunkGrid[row], trunkGrid[row + 1], 1);

        for (auto column = 0; column < trunkColumns; ++column)
            linkAlong(trunkGrid[row][column], trunkGrid[row + 1][column]);
    }
}

void LizardModelBuilder::evenFlatSpine()
{
    auto rowCount = trunkGrid.size();
    auto middles = Vector<Vec2> {};

    for (const auto& row: trunkGrid)
        middles.add((flatAt(row.front()) + flatAt(row.back())) * 0.5f);

    auto straight = model.flatPoints;
    auto shifts = Vector<Vec2> {};
    shifts.resize(rowCount);

    for (auto row = 1; row + 1 < rowCount; ++row)
    {
        auto reach = std::min({row, rowCount - 1 - row, spineEvening});
        auto middle = Vec2 {};
        auto total = 0.f;

        for (auto offset = -reach; offset <= reach; ++offset)
        {
            auto weight = (float) (reach + 1 - std::abs(offset));
            middle += middles[row + offset] * weight;
            total += weight;
        }

        shifts[row] = middle / total - middles[row];
    }

    auto applyShifts = [&]
    {
        for (auto row = 1; row + 1 < rowCount; ++row)
            for (auto column = 1; column + 1 < trunkColumns; ++column)
            {
                auto fromEdge =
                    std::min(flatColumns[column], 1.f - flatColumns[column]);
                auto share = std::clamp((fromEdge - 0.12f) / 0.3f, 0.f, 1.f);
                share *= share * (3.f - 2.f * share);
                auto point = model.vertices[trunkGrid[row][column]].flatPoint;
                model.flatPoints[point] = straight[point] + shifts[row] * share;
            }
    };

    auto isFolded = [&](int row)
    {
        constexpr auto leastArea = 2.e-6f;
        const auto& first = trunkGrid[row];
        const auto& second = trunkGrid[row + 1];

        for (auto column = 0; column + 1 < trunkColumns; ++column)
        {
            auto a = first[column];
            auto b = second[column];
            auto c = second[column + 1];
            auto d = first[column + 1];

            if (std::min({flatArea(a, b, d),
                          flatArea(a, c, d),
                          flatArea(a, b, c),
                          flatArea(b, c, d)})
                < leastArea)
                return true;
        }

        return false;
    };

    // Rows squeezed between the outline's notches take less of it.
    for (auto pass = 0; pass < 12; ++pass)
    {
        applyShifts();

        for (auto row = 1; row + 2 < rowCount; ++row)
            if (isFolded(row))
            {
                shifts[row] *= 0.7f;
                shifts[row + 1] *= 0.7f;
            }
    }

    applyShifts();
}

LimbStation LizardModelBuilder::limbStationAt(const LimbShape& shape, int row) const
{
    auto station = std::min(row / shape.steps, (int) shape.stations.size() - 2);
    auto amount = (float) (row - station * shape.steps) / (float) shape.steps;
    const auto& from = shape.stations[(std::size_t) station];
    const auto& to = shape.stations[(std::size_t) station + 1];
    return {mix(from.front, to.front, amount), mix(from.back, to.back, amount)};
}

LizardModelBuilder::Row LizardModelBuilder::addLimbRow(LizardLimb limb,
                                                       const LimbShape& shape,
                                                       int row,
                                                       int rowCount)
{
    auto& target = model.limbs[(int) limb];
    auto along = (float) row / (float) rowCount;
    auto station = limbStationAt(shape, row);
    auto front = tileOutlinePoint(station.front);
    auto back = tileOutlinePoint(station.back);
    auto footFront = tileOutlinePoint(shape.valleys[0]);
    auto footBack = tileOutlinePoint(shape.valleys[toeCount]);
    auto radius = sampleEvenly(shape.radii, along);
    auto thickness =
        radius * mix(1.f, 0.6f, std::clamp(along * 4.f - 3.f, 0.f, 1.f));
    auto rootWeight = std::max(0.f, 1.f - along / 0.36f);
    auto isLeft = limb == LizardLimb::LeftFore || limb == LizardLimb::LeftHind;
    auto isFore = limb == LizardLimb::LeftFore || limb == LizardLimb::RightFore;
    auto result = Row {};

    for (auto column = 0; column <= limbColumns; ++column)
    {
        auto across = (float) column / (float) limbColumns;
        auto angle = pi * across;
        auto isRim = column == 0 || column == limbColumns;

        // The rows bend gradually into the line of the toes' roots.
        auto valley = std::min(column / columnsPerToe, toeCount - 1);
        auto inToe =
            (float) (column - valley * columnsPerToe) / (float) columnsPerToe;
        auto footLine = lerp(tileOutlinePoint(shape.valleys[valley]),
                             tileOutlinePoint(shape.valleys[valley + 1]),
                             inToe);
        const auto& ring = target.rootRing;
        auto rootBulge = flatAt(ring[column])
                         - lerp(flatAt(ring.front()), flatAt(ring.back()), across);
        auto flat = lerp(front, back, across)
                    + (footLine - lerp(footFront, footBack, across)) * along * along
                    + rootBulge * ((1.f - along) * (1.f - along));

        auto isBetweenToes = !isRim && column % columnsPerToe == 0;
        auto toeStroke = isBetweenToes && along > 0.8f ? 0.55f : 0.f;

        auto isDark = (row + (column + 1) / 2) % 2 == 0;
        auto raised = std::sin(angle);
        auto tone =
            look.skinTone + (isDark ? -0.08f : 0.06f) * std::min(1.f, raised * 2.f);

        auto isMarked = isInFork(limb, rowCount - row, column);
        auto isByMark = isInFork(limb, rowCount - row, column - 1)
                        || isInFork(limb, rowCount - row, column + 1);
        tone = isMarked ? 0.04f : isByMark ? look.skinTone + 0.15f : tone;

        auto vertex = addPoint(
            {.flat = flat,
             .blendRow = target.firstBlendRow + row,
             .isRim = isRim,
             .flatInk = isMarked ? 0.9f : toeStroke,
             .backTone = tone,
             .bellyTone = 0.78f,
             .surface = {along * (isFore ? 0.62f : 0.7f),
                         (angle - halfPi) * radius * (isLeft ? 1.f : -1.f)}});
        result.add(vertex);

        for (auto index: {vertex, bellyOf(vertex)})
        {
            auto pull = std::max(0.f, 1.f - along / 0.6f);
            model.vertices[index].rootPull = pull * pull * (3.f - 2.f * pull);
            model.vertices[index].root = index == vertex
                                             ? target.rootRing[column]
                                             : bellyOf(target.rootRing[column]);
        }

        auto scale = 1.f + (isDark ? -0.02f : 0.03f) * (along < 0.8f ? 1.f : 0.f);
        auto root = target.rootRing[column];
        auto weight = rootWeight * rootWeight * (3.f - 2.f * rootWeight);
        target.points.add({vertex,
                           row,
                           std::cos(angle) * radius,
                           isRim ? 0.f : raised * thickness * scale,
                           weight,
                           root});

        if (!isRim)
            target.points.add({bellyOf(vertex),
                               row,
                               std::cos(angle) * radius,
                               -raised * thickness,
                               weight,
                               bellyOf(root)});
    }

    return result;
}

LizardModelBuilder::Row LizardModelBuilder::addFootRow(LizardLimb limb,
                                                       const LimbShape& shape,
                                                       int rowCount)
{
    auto& target = model.limbs[(int) limb];
    auto result = Row {};

    for (auto column = 0; column <= limbColumns; ++column)
    {
        auto toe = std::min(column / columnsPerToe, toeCount - 1);
        auto inToe = (float) (column - toe * columnsPerToe) / (float) columnsPerToe;
        auto isRim = column % columnsPerToe == 0;
        auto across = 1.f - 2.f * (float) column / (float) limbColumns;
        auto place =
            Vec3 {across * palmHalfWidth,
                  palmLength - 0.03f * across * across + (isRim ? 0.f : 0.012f),
                  0.022f};
        auto isBranch = isInFork(limb, 0, column);

        auto vertex = addPoint(
            {.flat = lerp(tileOutlinePoint(shape.valleys[toe]),
                          tileOutlinePoint(shape.valleys[toe + 1]),
                          inToe),
             .blendRow = target.firstBlendRow + rowCount,
             .isRim = isRim,
             .flatInk = isBranch ? 0.9f : 0.f,
             .backTone = isBranch ? 0.05f : look.skinTone - (isRim ? 0.2f : 0.f),
             .bellyTone = 0.78f,
             .surface = {0.68f, across * palmHalfWidth}});
        result.add(vertex);

        if (isRim)
        {
            target.footPoints.add({vertex, place});
            continue;
        }

        target.footPoints.add({vertex, {place.x, place.y, 0.05f}});
        target.footPoints.add({bellyOf(vertex), {place.x, place.y, 0.003f}});
    }

    return result;
}

void LizardModelBuilder::addToe(LizardLimb limb,
                                const LimbShape& shape,
                                int toe,
                                const Row& footRow,
                                int blendRow)
{
    // How the claw thins and how the knuckle stands up, from root to tip.
    constexpr float halfWidths[] = {0.f, 0.020f, 0.018f, 0.0135f};
    constexpr float centres[] = {0.f, 0.034f, 0.026f, 0.017f};
    constexpr float halfHeights[] = {0.f, 0.021f, 0.018f, 0.013f};

    auto& target = model.limbs[(int) limb];
    auto first = toe * columnsPerToe;
    auto previous = Row {};

    for (auto column = 0; column <= columnsPerToe; ++column)
        previous.add(footRow[first + column]);

    const auto& form = shape.toes[(std::size_t) toe];
    auto rootAcross = 1.f - 2.f * ((float) toe + 0.5f) / (float) toeCount;
    auto root = Vec2 {rootAcross * palmHalfWidth,
                      palmLength - 0.03f * rootAcross * rootAcross};
    auto direction = Vec2 {std::sin(form.angle), std::cos(form.angle)};
    auto inside = Vec2 {direction.y, -direction.x};
    auto sense =
        limb == LizardLimb::LeftFore || limb == LizardLimb::LeftHind ? 1 : -1;

    for (auto row = 1; row <= toeRows; ++row)
    {
        auto along = (float) row / (float) toeRows;
        auto near =
            tileOutlinePoint(mix(shape.valleys[toe], shape.tips[toe], along));
        auto far =
            tileOutlinePoint(mix(shape.valleys[toe + 1], shape.tips[toe], along));
        auto centre = root + direction * (form.length * along);
        auto surface = Vec2 {0.68f + form.length * along, root.x};
        auto current = Row {};

        if (row == toeRows)
        {
            auto tip = addPoint({.flat = near,
                                 .blendRow = blendRow,
                                 .isRim = true,
                                 .backTone = 0.15f,
                                 .surface = surface});
            target.footPoints.add({tip, {centre.x, centre.y, 0.006f}});

            for (auto column = 0; column <= columnsPerToe; ++column)
                current.add(tip);
        }
        else
        {
            for (auto column = 0; column <= columnsPerToe; ++column)
            {
                auto across = (float) column / (float) columnsPerToe;
                auto isRim = column == 0 || column == columnsPerToe;
                auto offset = std::cos(pi * across) * halfWidths[row];
                auto height = std::sin(pi * across) * halfHeights[row];
                auto place = centre + inside * offset;
                auto isClaw = row == toeRows - 1;

                auto vertex =
                    addPoint({.flat = lerp(near, far, across),
                              .blendRow = blendRow,
                              .isRim = isRim,
                              .backTone = isClaw ? 0.3f : look.skinTone + 0.05f,
                              .bellyTone = 0.7f,
                              .surface = surface + Vec2 {0.f, offset}});
                current.add(vertex);

                target.footPoints.add(
                    {vertex, {place.x, place.y, centres[row] + height}});

                if (!isRim)
                    target.footPoints.add(
                        {bellyOf(vertex),
                         {place.x,
                          place.y,
                          std::max(0.002f, centres[row] - height)}});
            }
        }

        joinRows(previous, current, sense);

        for (auto column = 0; column <= columnsPerToe; ++column)
            linkAlong(previous[column], current[column]);

        previous = current;
    }
}

void LizardModelBuilder::buildLimb(LizardLimb limb)
{
    auto isLeft = limb == LizardLimb::LeftFore || limb == LizardLimb::LeftHind;
    auto isFore = limb == LizardLimb::LeftFore || limb == LizardLimb::RightFore;
    auto shape = limbShape(limb);
    auto rowCount = ((int) shape.stations.size() - 1) * shape.steps;
    auto sense = isLeft ? 1 : -1;
    auto& target = model.limbs[(int) limb];

    auto firstRoot = rootRows[isFore ? 0 : 1];
    target.rootTrunkRow = firstRoot + limbColumns / 2;
    target.firstBlendRow = model.blendRows.size();

    for (auto row = 0; row <= rowCount; ++row)
        target.rows.add({(float) row / (float) rowCount});

    auto rootColumn = isLeft ? 0 : trunkColumns - 1;

    for (auto column = 0; column <= limbColumns; ++column)
    {
        auto root = trunkGrid[firstRoot + column][rootColumn];
        target.rootRing.add(root);
        target.openingVertices.add(root);

        if (bellyOf(root) != root)
            target.openingVertices.add(bellyOf(root));
    }

    auto previous = target.rootRing;
    model.blendRows.add({previous.front(), previous.back()});

    for (auto row = 1; row <= rowCount; ++row)
    {
        auto current = row < rowCount ? addLimbRow(limb, shape, row, rowCount)
                                      : addFootRow(limb, shape, rowCount);
        joinRows(previous, current, sense, row > rowCount - 3);
        model.blendRows.add({current.front(), current.back()});

        // The trunk's own vertices keep their marks along the spine.
        for (auto column = 0; column <= limbColumns; ++column)
        {
            if (row == 1)
            {
                model.vertices[current[column]].before = previous[column];
                model.vertices[bellyOf(current[column])].before =
                    bellyOf(previous[column]);
            }
            else
                linkAlong(previous[column], current[column]);
        }

        previous = current;
    }

    for (auto toe = 0; toe < toeCount; ++toe)
        addToe(limb, shape, toe, previous, target.firstBlendRow + rowCount);
}

void LizardModelBuilder::layFlatMarks()
{
    // The way the solid's surface coordinates run: along `direction`, then to the
    // left of it.
    auto laidAlong = [](const Vec2& point, const Vec2& start, const Vec2& direction)
    {
        auto offset = point - start;
        return LizardModel::FlatMarks {
            {dot(offset, direction),
             offset.y * direction.x - offset.x * direction.y},
            direction};
    };

    for (const auto& vertex: model.vertices)
    {
        auto start = Vec2 {};
        auto direction = Vec2 {0.f, -1.f};

        for (const auto& limb: model.limbs)
        {
            auto lastRow = limb.firstBlendRow + limb.rows.size() - 1;

            if (vertex.blendRow < limb.firstBlendRow || vertex.blendRow > lastRow)
                continue;

            auto middleOf = [&](int row)
            {
                const auto& ends = model.blendRows[row];
                return (flatAt(ends.first) + flatAt(ends.last)) * 0.5f;
            };

            start = middleOf(limb.firstBlendRow);
            direction = normalize(middleOf(lastRow) - start);
        }

        model.flatMarks.add(
            laidAlong(model.flatPoints[vertex.flatPoint], start, direction));
    }
}

void LizardModelBuilder::addBellyTriangles()
{
    auto backCount = model.indices.size();

    for (auto index = 0; index < backCount; index += 3)
        addTriangle(bellyOf((int) model.indices[index]),
                    bellyOf((int) model.indices[index + 2]),
                    bellyOf((int) model.indices[index + 1]));
}

void LizardModelBuilder::findContour()
{
    // An edge of the back with no triangle on its other side is on the outline.
    auto edges = Vector<Pair> {};
    auto backCount = model.indices.size() / 2;

    for (auto index = 0; index < backCount; index += 3)
        for (auto corner = 0; corner < 3; ++corner)
            edges.add({(int) model.indices[index + corner],
                       (int) model.indices[index + (corner + 1) % 3]});

    auto byEnds = [](const Pair& a, const Pair& b)
    { return a.first != b.first ? a.first < b.first : a.second < b.second; };
    std::sort(edges.begin(), edges.end(), byEnds);

    auto next = Vector<int> {};
    next.resize(model.vertices.size(), -1);

    for (const auto& edge: edges)
        if (!std::binary_search(
                edges.begin(), edges.end(), Pair {edge.second, edge.first}, byEnds))
            next[edge.first] = edge.second;

    auto start = trunkGrid[0][0];

    for (auto vertex = start; vertex >= 0; vertex = next[vertex])
    {
        model.contour.add(vertex);

        if (next[vertex] == start || model.contour.size() >= model.vertices.size())
            break;
    }
}
} // namespace

LizardModel buildLizardModel(const LizardLook& look)
{
    return LizardModelBuilder {look}.build();
}
} // namespace MissingFigure
