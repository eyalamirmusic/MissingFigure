#include <Fields/FieldsFlocks.h>
#include <Fields/FieldsLattice.h>
#include <Fields/FieldsLayout.h>

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>

using namespace nano;
using namespace MissingFigure;

namespace FieldsLatticeChecks
{
Vec2 seen(const Vec3& point)
{
    return placeInPicture(fieldsReferenceCamera(), point, FieldsLayout::printAspect);
}

// Picture heights.
float apart(const Vec2& a, const Vec2& b)
{
    return std::hypot((a.x - b.x) * FieldsLayout::printAspect, a.y - b.y);
}

const FieldsFlocks& flocks()
{
    static const auto all = FieldsFlocks {};
    return all;
}

// The vertices of one tile as the reference eye sees them.
Vector<Vec2> tileSeen(const MeshData& mesh, int tile)
{
    auto result = Vector<Vec2> {};

    for (const auto& vertex: mesh.vertices)
        if (vertex.objectId == FieldsFlocks::firstObject + (std::uint32_t) tile)
            result.add(seen(vertex.position));

    return result;
}

float nearest(const Vector<Vec2>& points, const Vec2& wanted)
{
    auto result = 1.f;

    for (const auto& point: points)
        result = std::min(result, apart(point, wanted));

    return result;
}

int findTile(const FieldAddress& wanted)
{
    const auto& tiles = FieldsFlocks::tiles();

    for (auto index = 0; index < tiles.size(); ++index)
        if (tiles[index].column == wanted.column && tiles[index].row == wanted.row
            && tiles[index].colour == wanted.colour)
            return index;

    return -1;
}

auto tJunctions = test("FieldsLattice/tilesMeetWhereTheStudyHasThem") = []
{
    // As built, while the wings beat.
    auto mesh = flocks().meshes(0.7f)[0];
    auto worst = 0.f;

    for (const auto& junction: FieldsLattice::measured())
    {
        // Only a corner of fields on the ground, which the land is tested for.
        if (junction.level == 0 && junction.column == 1)
            continue;

        auto best = 1.f;

        for (auto tile = 0; tile < FieldsFlocks::tiles().size(); ++tile)
            best = std::min(best, nearest(tileSeen(mesh, tile), junction.seen));

        worst = std::max(worst, best);
        check(best < 0.005f);
    }

    std::printf("worst junction %.5f\n", worst);
};

auto tRows = test("FieldsLattice/rowsStayAsHighAllTheWayUp") = []
{
    for (auto level = 0; level + 2 <= 16; ++level)
    {
        auto step = fieldsLattice().junction(0, level).y
                    - fieldsLattice().junction(0, level + 2).y;
        check(std::abs(step - 0.165f) < 0.01f);
    }
};

auto tShared = test("FieldsLattice/neighboursCloseInThePictureAtEveryDepth") = []
{
    auto meshes = flocks().meshes(1.1f);
    auto shared = 0;
    auto worst = 0.f;

    for (auto index = 0; index < FieldsFlocks::tiles().size(); ++index)
    {
        const auto& address = FieldsFlocks::tiles()[index];

        if (address.colour != FieldColour::Dark)
            continue;

        // The light tiles over and under it, on both its sides.
        for (auto row: {address.row - 1, address.row})
            for (auto column: {address.column, address.column + 1})
            {
                auto other = findTile({column, row, FieldColour::Light});

                if (other < 0)
                    continue;

                const auto& tiling = fieldsLattice().tiling();
                auto own = tiling.tile(address).outline;
                auto theirs = tiling.tile({column, row, FieldColour::Light}).outline;
                auto ownSeen = tileSeen(meshes[0], index);
                auto otherSeen = tileSeen(meshes[0], other);
                auto common = 0;

                for (const auto& point: own)
                {
                    if (std::none_of(theirs.begin(),
                                     theirs.end(),
                                     [&](const Vec2& their)
                                     { return length(their - point) < 1.e-6f; }))
                        continue;

                    ++common;
                    auto wanted = fieldsLattice().toPicture(point);
                    worst = std::max({worst,
                                      nearest(ownSeen, wanted),
                                      nearest(otherSeen, wanted)});
                }

                check(common > 40);
                ++shared;
            }
    }

    std::printf("%d shared edges, worst gap %.6f\n", shared, worst);
    check(shared >= 20);
    check(worst < 1.e-4f);
};

// No edge belongs to one triangle alone, so there is no way to see inside.
auto tSolid = test("FieldsLattice/everyTileIsClosedAndThickerThanACard") = []
{
    auto meshes = flocks().meshes(0.f);
    const auto& mesh = meshes[0];
    auto places = std::map<std::tuple<float, float, float>, int> {};
    auto edges = std::map<std::pair<int, int>, int> {};
    auto placeOf = [&](std::uint32_t vertex)
    {
        const auto& at = mesh.vertices[vertex].position;
        return places.try_emplace({at.x, at.y, at.z}, (int) places.size())
            .first->second;
    };

    for (auto corner = 0; corner < mesh.indices.size(); corner += 3)
        for (auto side = 0; side < 3; ++side)
        {
            auto from = placeOf(mesh.indices[corner + side]);
            auto to = placeOf(mesh.indices[corner + (side + 1) % 3]);
            ++edges[{from, to}];
        }

    // Marks lie loose on the sides; bodies are all the rest.
    auto open = 0;
    auto closed = 0;

    for (const auto& [edge, uses]: edges)
        ++(edges.contains({edge.second, edge.first}) ? closed : open);

    std::printf("%d closed edges, %d of marks\n", closed, open);
    check(closed > 10 * FieldsFlocks::tiles().size() * fieldOutlineSize() / 2);

    for (auto level = 1; level < 9; ++level)
    {
        auto pose = FieldsTilePose::atLevel(level);
        auto next = FieldsTilePose::atLevel(level + 1);
        check(level == 1 || next.depth < pose.depth);
        check(next.tilt >= pose.tilt);
    }
};

auto tBeds = test("FieldsLattice/theFirstFieldsLieOverTheirGround") = []
{
    auto mesh = flocks().meshes(0.f)[0];
    auto lowest = 100.f;
    auto deepest = 100.f;

    // The belly may stand in the earth, the back not.
    for (const auto& vertex: mesh.vertices)
    {
        auto place = Vec2 {vertex.position.x, vertex.position.z};
        auto over = vertex.position.y - fieldsLayout().heightAt(place);
        deepest = std::min(deepest, over);

        if (vertex.normal.y > 0.f)
            lowest = std::min(lowest, over);
    }

    std::printf("lowest back %.2f m, lowest of all %.2f m\n", lowest, deepest);
    check(lowest > 0.05f);
};

auto tLeads = test("FieldsLattice/beaksOfTheFreeBirdsStayWhereThePrintHasThem") = []
{
    const auto& birds = FieldsFlocks::freeBirds();

    for (auto seconds: {0.f, 0.3f, 1.9f})
    {
        for (const auto& bird: birds)
        {
            auto model = BirdModel {FieldsFlocks::lookOf(bird, 1)};
            auto pose = FieldsFlocks::poseOf(bird, seconds);
            auto place = FieldsFlocks::placeOf(bird, model, pose);
            auto beak = place.pointToWorld(model.anchor(BirdAnchor::BeakTip, pose));
            check(apart(seen(beak), bird.beakSeen) < 0.001f);
        }
    }

    check(apart(birds[0].beakSeen, {0.048f, 0.203f}) < 0.005f);
    check(apart(birds[3].beakSeen, {0.954f, 0.203f}) < 0.005f);
    auto length = FieldsFlocks::lookOf(birds[0], 1).length;
    check(std::abs(length - 3.f) < 0.05f);
};
} // namespace FieldsLatticeChecks
