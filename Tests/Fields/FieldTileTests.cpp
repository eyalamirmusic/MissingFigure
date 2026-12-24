#include <Fields/FieldMarks.h>
#include <Fields/FieldTile.h>
#include <Fields/FieldsPlace.h>

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <cmath>
#include <map>
#include <tuple>

using namespace nano;
using namespace MissingFigure;

namespace FieldChecks
{
constexpr auto stageCount = 11;

float stage(int index)
{
    return (float) index / (float) (stageCount - 1);
}

FieldTiling steadyTiling(float progress, const FieldLattice& lattice = {})
{
    return FieldTiling {[progress](int) { return progress; }, lattice};
}

// From fields at level 1 to birds after this many rows.
FieldTiling risingTiling(int rows)
{
    return FieldTiling {[rows](int level)
                        { return (float) (level - 1) / (float) (2 * rows); }};
}

// Fields at both ends, birds halfway.
FieldTiling hillTiling(int rows)
{
    return FieldTiling {[rows](int level)
                        {
                            auto way = (float) (level - 1) / (float) (2 * rows - 3);
                            return 1.f - std::abs(2.f * way - 1.f);
                        }};
}

float cross(const Vec2& a, const Vec2& b)
{
    return a.x * b.y - a.y * b.x;
}

float turnOf(const Vec2& a, const Vec2& b, const Vec2& c)
{
    return cross(b - a, c - a);
}

float areaOf(const Vector<Vec2>& outline)
{
    auto area = 0.f;

    for (auto index = 1; index + 1 < outline.size(); ++index)
        area += turnOf(outline[0], outline[index], outline[index + 1]) * 0.5f;

    return area;
}

bool contains(const Vector<Vec2>& outline, const Vec2& point)
{
    auto isInside = false;

    for (auto index = 0; index < outline.size(); ++index)
    {
        auto a = outline[index];
        auto b = outline[(index + 1) % outline.size()];

        if ((a.y > point.y) != (b.y > point.y)
            && point.x < std::lerp(a.x, b.x, (point.y - a.y) / (b.y - a.y)))
            isInside = !isInside;
    }

    return isInside;
}

// Whether two sides that share no corner touch.
bool crossesItself(const Vector<Vec2>& outline)
{
    auto count = outline.size();

    for (auto first = 0; first < count; ++first)
        for (auto second = first + 2; second < count; ++second)
        {
            if (first == 0 && second == count - 1)
                continue;

            auto a = outline[first];
            auto b = outline[first + 1];
            auto c = outline[second];
            auto d = outline[(second + 1) % count];

            if (turnOf(a, b, c) * turnOf(a, b, d) <= 0.f
                && turnOf(c, d, a) * turnOf(c, d, b) <= 0.f
                && std::max(a.x, b.x) >= std::min(c.x, d.x)
                && std::max(c.x, d.x) >= std::min(a.x, b.x)
                && std::max(a.y, b.y) >= std::min(c.y, d.y)
                && std::max(c.y, d.y) >= std::min(a.y, b.y))
                return true;
        }

    return false;
}

Vector<FieldTile> patchOf(const FieldTiling& tiling, int columns, int rows)
{
    auto result = Vector<FieldTile> {};

    for (auto row = 0; row < rows; ++row)
        for (auto column = 0; column < columns; ++column)
            for (auto colour: {FieldColour::Light, FieldColour::Dark})
                result.add(tiling.tile({column, row, colour}));

    return result;
}

// Compared exactly: a shared edge has to be the same numbers.
using Side = std::tuple<float, float, float, float>;

std::map<Side, int> sidesOf(const Vector<FieldTile>& tiles)
{
    auto result = std::map<Side, int> {};

    for (const auto& tile: tiles)
        for (auto index = 0; index < tile.outline.size(); ++index)
        {
            auto from = tile.outline[index];
            auto to = tile.outline[(index + 1) % tile.outline.size()];
            ++result[{from.x, from.y, to.x, to.y}];
        }

    return result;
}

void checkNeighboursShareSides(const FieldTiling& tiling, int rows)
{
    constexpr auto columns = 5;
    auto tiles = patchOf(tiling, columns, rows);
    auto sides = sidesOf(tiles);
    auto isEachUsedOnce = true;
    auto isEachShared = true;

    for (const auto& [side, count]: sides)
        isEachUsedOnce = isEachUsedOnce && count == 1;

    for (const auto& tile: tiles)
    {
        auto [column, row, colour] = tile.address;

        if (column == 0 || column == columns - 1 || row == 0 || row == rows - 1)
            continue;

        for (auto index = 0; index < tile.outline.size(); ++index)
        {
            auto from = tile.outline[index];
            auto to = tile.outline[(index + 1) % tile.outline.size()];
            isEachShared =
                isEachShared && sides.contains({to.x, to.y, from.x, from.y});
        }
    }

    check(isEachUsedOnce);
    check(isEachShared);
}

void checkEveryPointIsCoveredOnce(const FieldTiling& tiling, int rows)
{
    constexpr auto columns = 6;
    auto tiles = patchOf(tiling, columns, rows);
    auto wrong = 0;

    for (auto y = 1.013f; y < (float) rows - 1.f; y += 0.0371f)
        for (auto x = 2.007f; x < 4.f; x += 0.0293f)
        {
            auto covering =
                std::count_if(tiles.begin(),
                              tiles.end(),
                              [&](const FieldTile& tile)
                              { return contains(tile.outline, {x, y}); });

            if (covering != 1)
                ++wrong;
        }

    check(wrong == 0);
}

void checkTriangles(const FieldTile& tile)
{
    auto triangles = triangulateField(tile.outline);
    auto total = 0.f;
    auto isEachForward = true;

    for (auto corner = 0; corner < triangles.size(); corner += 3)
    {
        auto area = 0.5f
                    * turnOf(tile.outline[triangles[corner]],
                             tile.outline[triangles[corner + 1]],
                             tile.outline[triangles[corner + 2]]);
        total += area;
        isEachForward = isEachForward && area > -1.e-6f;
    }

    check(triangles.size() == 3 * (tile.outline.size() - 2));
    check(isEachForward);
    check(std::abs(total - areaOf(tile.outline)) < 1.e-4f);
}
} // namespace FieldChecks

using namespace FieldChecks;

auto tFieldStages = test("Fields/aLightAndADarkTileFillTheCellAtEveryStage") = []
{
    for (auto index = 0; index < stageCount; ++index)
    {
        auto tiling = steadyTiling(stage(index));
        auto light = areaOf(tiling.tile({0, 0, FieldColour::Light}).outline);
        auto dark = areaOf(tiling.tile({0, 0, FieldColour::Dark}).outline);

        check(std::abs(light + dark - tiling.lattice().cellArea()) < 1.e-4f);
        check(std::abs(light - dark) < 1.e-4f);
    }
};

auto tFieldSimple = test("Fields/noOutlineCrossesItself") = []
{
    for (auto index = 0; index < stageCount; ++index)
        for (auto colour: {FieldColour::Light, FieldColour::Dark})
            check(!crossesItself(
                steadyTiling(stage(index)).tile({0, 0, colour}).outline));

    for (auto rows: {10, 5})
        for (const auto& tile: patchOf(risingTiling(rows), 1, rows + 2))
            check(!crossesItself(tile.outline));
};

auto tFieldShared = test("Fields/neighboursHaveTheVerySamePointsAlongTheirEdge") = []
{
    for (auto index = 0; index < stageCount; ++index)
        checkNeighboursShareSides(steadyTiling(stage(index)), 4);

    checkNeighboursShareSides(risingTiling(10), 12);
    checkNeighboursShareSides(risingTiling(5), 7);
    checkNeighboursShareSides(hillTiling(12), 12);
};

auto tFieldCovered = test("Fields/everyPointIsInExactlyOneTile") = []
{
    for (auto index = 0; index < stageCount; ++index)
        checkEveryPointIsCoveredOnce(steadyTiling(stage(index)), 4);

    checkEveryPointIsCoveredOnce(risingTiling(10), 12);
    checkEveryPointIsCoveredOnce(risingTiling(5), 7);
};

auto tFieldHill = test("Fields/changingRowsStillFillTheirCells") = []
{
    // Alike at both ends, so what the first row leaves out the last one adds.
    constexpr auto rows = 12;
    auto tiling = hillTiling(rows);
    auto total = 0.f;

    for (const auto& tile: patchOf(tiling, 1, rows))
        total += areaOf(tile.outline);

    check(std::abs(total - tiling.lattice().cellArea() * (float) rows) < 1.e-3f);
};

auto tFieldTriangles = test("Fields/trianglesFillTheOutlineAndFaceOneWay") = []
{
    for (auto index = 0; index < stageCount; ++index)
        for (auto colour: {FieldColour::Light, FieldColour::Dark})
            checkTriangles(steadyTiling(stage(index)).tile({0, 0, colour}));

    for (const auto& tile: patchOf(risingTiling(10), 1, 12))
        checkTriangles(tile);
};

auto tFieldLattice = test("Fields/aSlantingLatticeIsFilledToo") = []
{
    // The print's own: 6 degrees down to the right, in picture heights.
    auto lattice = FieldLattice {{0.186f, -0.02f}, {0.f, 0.166f}};
    auto tiling = steadyTiling(1.f, lattice);
    auto area = 0.f;

    for (const auto& tile: patchOf(tiling, 1, 1))
        area += areaOf(tile.outline);

    check(std::abs(area - lattice.cellArea()) < 1.e-5f);
    checkNeighboursShareSides(tiling, 4);
    checkTriangles(tiling.tile({0, 0, FieldColour::Dark}));
};

auto tFieldPlain = test("Fields/aFieldIsADiamondAndABirdSweepsItsWingsBack") = []
{
    auto field = steadyTiling(0.f).tile({0, 0, FieldColour::Light});
    auto bird = steadyTiling(1.f).tile({0, 0, FieldColour::Light});
    auto darkBird = steadyTiling(1.f).tile({0, 0, FieldColour::Dark});

    auto diamond =
        Vector<Vec2> {field.lowerWing, field.beak, field.upperWing, field.tail};
    check(std::abs(areaOf(diamond) - areaOf(field.outline)) < 1.e-5f);
    check(std::abs(field.upperWing.x - (field.beak.x + field.tail.x) * 0.5f)
          < 1.e-5f);

    check(bird.upperWing.x < bird.tail.x && bird.tail.x < bird.beak.x);
    check(darkBird.upperWing.x > darkBird.tail.x
          && darkBird.tail.x > darkBird.beak.x);
    check(bird.outline.size() == field.outline.size());
    check(bird.outline.size() == fieldOutlineSize());
};

auto tFieldMarks = test("Fields/marksStayInsideAndFeathersFollowFurrows") = []
{
    auto tiling = risingTiling(10);

    for (const auto& tile: patchOf(tiling, 1, 12))
    {
        auto furrows = fieldFurrows(tile, tiling.lattice());
        auto feathers = featherLines(tile, tiling.lattice());
        auto eye = fieldEye(tile, tiling.lattice());

        for (const auto& strokes: {furrows, feathers})
            for (const auto& stroke: strokes)
                for (auto part = 0; part <= 8; ++part)
                    check(
                        contains(tile.outline,
                                 lerp(stroke.from, stroke.to, (float) part / 8.f)));

        for (auto turn = 0; eye.radius > 0.f && turn < 8; ++turn)
        {
            auto angle = twoPi * (float) turn / 8.f;
            check(contains(tile.outline,
                           eye.centre
                               + Vec2 {std::cos(angle), std::sin(angle)}
                                     * (eye.radius * 1.5f)));
        }

        check(tile.progress > 0.3f || (!furrows.empty() && feathers.empty()));
        check(tile.progress > 0.5f || eye.radius == 0.f);
        check(tile.progress < 0.99f
              || (furrows.empty() && !feathers.empty() && eye.radius > 0.f));
    }
};

auto tFieldView = test("Fields/everythingInTheViewFacesUp") = []
{
    auto place = fieldsNamedViews().front().open();
    const auto& mesh = place->meshes().staticMesh;
    auto downward = 0;

    for (auto corner = 0; corner < mesh.indices.size(); corner += 3)
    {
        auto a = mesh.vertices[(int) mesh.indices[corner]].position;
        auto b = mesh.vertices[(int) mesh.indices[corner + 1]].position;
        auto c = mesh.vertices[(int) mesh.indices[corner + 2]].position;

        if (cross(b - a, c - a).y < -1.e-6f)
            ++downward;
    }

    check(!mesh.isEmpty());
    check(downward == 0);
};
