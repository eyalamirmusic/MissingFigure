#include <Desk/DeskObjects.h>
#include <Desk/DeskPlace.h>
#include <Desk/DeskShapes.h>
#include <Desk/PagePattern.h>

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <tuple>

using namespace nano;
using namespace MissingFigure;

namespace DeskChecks
{
// Faces share their points exactly, so no rounding is needed to pair them.
using PointKey = std::tuple<float, float, float>;
using EdgeKey = std::pair<PointKey, PointKey>;

PointKey keyOf(const Vec3& point)
{
    return {point.x, point.y, point.z};
}

struct Corner
{
    const MeshVertex& vertex(const MeshData& mesh, int offset) const
    {
        return mesh.vertices[(int) mesh.indices[first + offset]];
    }

    int first = 0;
};

// The triangles of each connected piece.
Vector<Vector<Corner>> piecesOf(const MeshData& mesh)
{
    auto numbers = std::map<PointKey, int> {};
    auto parents = Vector<int> {};

    auto rootOf = [&](int number)
    {
        while (parents[number] != number)
            number = parents[number] = parents[parents[number]];

        return number;
    };

    auto numberOf = [&](const Vec3& point)
    {
        auto [entry, isNew] = numbers.try_emplace(keyOf(point), parents.size());

        if (isNew)
            parents.add(entry->second);

        return entry->second;
    };

    for (auto index = 0; index < mesh.indices.size(); index += 3)
    {
        auto corner = Corner {index};
        auto a = numberOf(corner.vertex(mesh, 0).position);

        for (auto offset: {1, 2})
        {
            auto b = numberOf(corner.vertex(mesh, offset).position);
            parents[rootOf(b)] = rootOf(a);
        }
    }

    auto pieces = std::map<int, Vector<Corner>> {};

    for (auto index = 0; index < mesh.indices.size(); index += 3)
    {
        auto corner = Corner {index};
        pieces[rootOf(numberOf(corner.vertex(mesh, 0).position))].add(corner);
    }

    auto result = Vector<Vector<Corner>> {};

    for (const auto& [root, piece]: pieces)
        result.add(piece);

    return result;
}

bool isClosed(const MeshData& mesh, const Vector<Corner>& piece)
{
    auto edges = std::map<EdgeKey, int> {};

    for (const auto& corner: piece)
        for (auto offset = 0; offset < 3; ++offset)
            ++edges[{keyOf(corner.vertex(mesh, offset).position),
                     keyOf(corner.vertex(mesh, (offset + 1) % 3).position)}];

    for (const auto& [edge, count]: edges)
    {
        auto opposite = edges.find({edge.second, edge.first});

        if (opposite == edges.end() || opposite->second != count)
            return false;
    }

    return true;
}

float volumeOf(const MeshData& mesh, const Vector<Corner>& piece)
{
    auto sum = 0.f;
    auto origin = piece[0].vertex(mesh, 0).position;

    for (const auto& corner: piece)
        sum += dot(corner.vertex(mesh, 0).position - origin,
                   cross(corner.vertex(mesh, 1).position - origin,
                         corner.vertex(mesh, 2).position - origin))
               / 6.f;

    return sum;
}

// A drawing: one face's worth of ink, too flat to have an inside.
bool isFlat(const MeshData& mesh, const Vector<Corner>& piece)
{
    const auto& first = piece[0].vertex(mesh, 0);

    for (const auto& corner: piece)
        for (auto offset = 0; offset < 3; ++offset)
        {
            const auto& vertex = corner.vertex(mesh, offset);

            if (std::abs(dot(vertex.position - first.position, first.normal)) > 0.01f
                || dot(vertex.normal, first.normal) < 0.99f)
                return false;
        }

    return true;
}

bool normalsFollowWinding(const MeshData& mesh)
{
    for (auto index = 0; index < mesh.indices.size(); index += 3)
    {
        auto corner = Corner {index};
        const auto& a = corner.vertex(mesh, 0);
        const auto& b = corner.vertex(mesh, 1);
        const auto& c = corner.vertex(mesh, 2);
        auto face = cross(b.position - a.position, c.position - a.position);

        // Slivers have no direction worth asking about.
        if (length(face) < 1.e-6f)
            continue;

        for (const auto* vertex: {&a, &b, &c})
            if (dot(normalize(face), vertex->normal) < 0.4f)
                return false;
    }

    return true;
}

bool marksAreUnitTangents(const MeshData& mesh)
{
    return std::all_of(
        mesh.vertices.begin(),
        mesh.vertices.end(),
        [](const MeshVertex& vertex)
        {
            return std::abs(length(vertex.markDirection) - 1.f) < 2.e-3f
                   && std::abs(length(vertex.normal) - 1.f) < 2.e-3f
                   && std::abs(dot(vertex.markDirection, vertex.normal)) < 5.e-3f;
        });
}

using AddObject = void (*)(MeshData&);

MeshData built(AddObject add)
{
    auto mesh = MeshData {};
    add(mesh);
    return mesh;
}

void checkObject(AddObject add, bool hasDrawing)
{
    auto mesh = built(add);
    auto openPieces = 0;
    auto wrongPieces = 0;

    for (const auto& piece: piecesOf(mesh))
    {
        if (isClosed(mesh, piece))
            wrongPieces += volumeOf(mesh, piece) > 0.f ? 0 : 1;
        else if (isFlat(mesh, piece))
            ++openPieces;
        else
            ++wrongPieces;
    }

    check(!mesh.isEmpty());
    check(wrongPieces == 0);
    check((openPieces > 0) == hasDrawing);
    check(normalsFollowWinding(mesh));
    check(marksAreUnitTangents(mesh));
}

struct Landmark
{
    std::string anchor;
    Vec2 picture;
};

// In pixels of the study's source.
float missOf(const Vec3& point, const Vec2& picture)
{
    auto miss = pictureOf(point) - picture;
    return length(Vec2 {miss.x * 1141.f, miss.y * 991.5f});
}

void checkLandmarks(const Vector<Landmark>& landmarks, float allowedPixels)
{
    for (const auto& landmark: landmarks)
    {
        const auto* anchor = findDeskAnchor(landmark.anchor);
        check(anchor != nullptr);
        check(missOf(anchor->position, landmark.picture) < allowedPixels);
    }
}

// So the landmarks speak for what is drawn and not only for the numbers.
void checkIsOnObject(const Vector<Landmark>& landmarks, AddObject add)
{
    auto mesh = built(add);

    for (const auto& landmark: landmarks)
    {
        auto position = findDeskAnchor(landmark.anchor)->position;
        auto nearest = 1.e6f;

        for (const auto& vertex: mesh.vertices)
            nearest = std::min(nearest, length(vertex.position - position));

        check(nearest < 0.08f);
    }
}
} // namespace DeskChecks

auto tDeskCamera = test("Desk/pictureCoordinatesAgreeWithTheCamera") = []
{
    auto matrix = deskReferenceCamera().toView().viewProjectionMatrix(
        DeskLayout::pictureAspect);
    auto point = Vec3 {2.3f, 1.7f, -3.1f};
    auto clip = matrix * Vec4 {point.x, point.y, point.z, 1.f};
    auto picture = pictureOf(point);

    check(std::abs((clip.x / clip.w + 1.f) * 0.5f - picture.x) < 1.e-4f);
    check(std::abs((1.f - clip.y / clip.w) * 0.5f - picture.y) < 1.e-4f);
    check(length(pointInPictureAt(picture, point.y) - point) < 1.e-3f);
};

// Each allowance is the study's worst error for that object plus a few pixels.

auto tDeskPage = test("Desk/pageCornersFallWhereThePrintHasThem") = []
{
    const auto corners =
        Vector<DeskChecks::Landmark> {{"page-left", {0.03f, 0.57f}},
                                      {"page-near", {0.59f, 0.96f}},
                                      {"page-right", {0.97f, 0.26f}},
                                      {"page-far", {0.49f, 0.04f}}};

    DeskChecks::checkLandmarks(corners, 7.f);
};

auto tDeskBook = test("Desk/bigBookFallsWhereThePrintHasIt") = []
{
    const auto corners =
        Vector<DeskChecks::Landmark> {{"book-near-right", {0.96f, 0.65f}},
                                      {"book-near-left", {0.69f, 0.72f}},
                                      {"book-far-right", {0.81f, 0.31f}},
                                      {"book-far-left", {0.56f, 0.35f}}};

    DeskChecks::checkLandmarks(corners, 21.f);
    DeskChecks::checkIsOnObject({corners[0], corners[2]}, addBigBook);
};

auto tDeskSetSquare = test("Desk/setSquareFallsWhereThePrintHasIt") = []
{
    const auto corners =
        Vector<DeskChecks::Landmark> {{"set-square-corner", {0.67f, 0.50f}},
                                      {"set-square-foot", {0.87f, 0.38f}},
                                      {"set-square-apex", {0.45f, 0.09f}}};

    DeskChecks::checkLandmarks(corners, 9.f);
    DeskChecks::checkLandmarks({{"set-square-hole", {0.71f, 0.36f}}}, 9.f);
    DeskChecks::checkIsOnObject(corners, addSetSquare);
};

auto tDeskDodecahedron = test("Desk/dodecahedronFallsWhereThePrintHasIt") = []
{
    const auto corners =
        Vector<DeskChecks::Landmark> {{"dodecahedron-near-left", {0.36f, 0.16f}},
                                      {"dodecahedron-near-right", {0.46f, 0.18f}},
                                      {"dodecahedron-right", {0.51f, 0.12f}},
                                      {"dodecahedron-far", {0.44f, 0.07f}},
                                      {"dodecahedron-left", {0.34f, 0.11f}}};

    DeskChecks::checkLandmarks(corners, 25.f);
    DeskChecks::checkIsOnObject(corners, addDodecahedron);
};

auto tDeskMatchbook = test("Desk/matchbookFallsWhereThePrintHasIt") = []
{
    auto frame = DeskLayout::matchbook();
    auto half = DeskLayout::matchbookSize * 0.5f;
    auto top = DeskLayout::matchbookSize.y;

    check(DeskChecks::missOf(frame.pointAlong(-half.x, top, -half.z), {0.18f, 0.92f})
          < 10.f);
    check(DeskChecks::missOf(frame.pointAlong(half.x, top, -half.z), {0.23f, 0.97f})
          < 10.f);
    check(DeskChecks::missOf(frame.pointAlong(half.x, top, half.z), {0.33f, 0.87f})
          < 10.f);
    check(DeskChecks::missOf(frame.pointAlong(-half.x, top, half.z), {0.28f, 0.82f})
          < 10.f);
};

auto tDeskSolids = test("Desk/everyObjectIsClosedAndFacesOutward") = []
{
    DeskChecks::checkObject(addDesk, false);
    DeskChecks::checkObject(addRoom, false);
    DeskChecks::checkObject(addSketchbook, false);
    DeskChecks::checkObject(addPageMargin, true);
    DeskChecks::checkObject(addBigBook, true);
    DeskChecks::checkObject(addSmallBook, true);
    DeskChecks::checkObject(addSetSquare, false);
    DeskChecks::checkObject(addDodecahedron, false);
    DeskChecks::checkObject(addVessel, true);
    DeskChecks::checkObject(addBottle, false);
    DeskChecks::checkObject(addGlass, false);

    // The cactus's spines are flat strokes.
    DeskChecks::checkObject(addPlantPot, true);
    DeskChecks::checkObject(addMatchbook, true);
};

auto tDeskAbove = test("Desk/nothingSinksIntoTheDesk") = []
{
    auto lowest = 0.f;

    for (const auto& vertex: buildDeskMesh().vertices)
        lowest = std::min(lowest, vertex.position.y);

    check(lowest > -1.e-4f);
};

auto tDeskRoom = test("Desk/thePrintSeesOnlyTheDesktopOfTheRoom") = []
{
    auto room = DeskChecks::built(addRoom);
    auto eye = deskReferenceCamera().toView().frame.position;
    auto smallest = Vec3 {};
    auto largest = Vec3 {};

    for (const auto& vertex: room.vertices)
    {
        const auto& at = vertex.position;
        smallest = {std::min(smallest.x, at.x),
                    std::min(smallest.y, at.y),
                    std::min(smallest.z, at.z)};
        largest = {std::max(largest.x, at.x),
                   std::max(largest.y, at.y),
                   std::max(largest.z, at.z)};
    }

    // Wherever the orbit camera goes, it stays indoors.
    check(largest.y > OrbitCamera::maximumDistance + 5.f);
    check(std::min(largest.x, -smallest.x) > OrbitCamera::maximumDistance + 3.f);
    check(std::min(largest.z, -smallest.z) > OrbitCamera::maximumDistance + 3.f);
    check(eye.z < largest.z);

    // The picture's corners all fall on the desktop.
    for (auto u: {0.f, 1.f})
        for (auto v: {0.f, 1.f})
        {
            auto corner = pointInPictureAt({u, v}, 0.f);
            check(std::abs(corner.x) < 15.f);
            check(corner.z > -13.f && corner.z < 11.f);
        }
};

auto tDeskPencil = test("Desk/hexagonsAreFainterThanTheLizards") = []
{
    for (auto index = 0; index < pageTileCount(); ++index)
    {
        auto mesh = MeshData {};
        addPageTile(mesh, index);

        // Fill, pencil and ink, all of one object so that no seam is outlined.
        auto tones = std::map<float, int> {};

        for (const auto& vertex: mesh.vertices)
        {
            ++tones[vertex.tone];
            check(vertex.objectId == firstPageTileObjectId + (std::uint32_t) index);
        }

        auto tone = tileAt(index).tone;
        check(tones.size() <= 3);

        for (const auto& [own, count]: tones)
            check(own < 0.2f || own > tone * 0.6f);
    }
};

auto tDeskPlate = test("Desk/setSquareLeansOnTheDodecahedron") = []
{
    auto plate = DeskLayout::setSquare();
    auto onEdge = [&](float amount)
    {
        auto from = findDeskAnchor("dodecahedron-near-right")->position;
        auto to = findDeskAnchor("dodecahedron-right")->position;
        return plate.pointToLocal(from + (to - from) * amount);
    };

    // The plate's own long edge is where local x is 0; right of it lies the plate.
    auto closest = 1.e6f;

    for (auto step = 0; step <= 100; ++step)
        if (auto point = onEdge((float) step / 100.f); point.x >= 0.f)
            closest = std::min(closest, -point.y);

    check(closest > -1.e-3f);
    check(closest < 0.02f);
};

auto tDeskTiles = test("Desk/neighbouringTilesShareEdgesExactly") = []
{
    auto edges = std::map<DeskChecks::EdgeKey, int> {};

    for (auto index = 0; index < pageTileCount(); ++index)
    {
        const auto& outline = tileAt(index).outline;
        check(outline.size() == 88);

        for (auto point = 0; point < outline.size(); ++point)
            ++edges[{DeskChecks::keyOf(outline[point]),
                     DeskChecks::keyOf(outline[(point + 1) % outline.size()])}];
    }

    // Shared edges run one way in each tile, so none is walked the same way twice.
    for (const auto& [edge, count]: edges)
        check(count == 1);

    auto surrounded = 0;

    for (auto index = 0; index < pageTileCount(); ++index)
    {
        const auto& outline = tileAt(index).outline;
        auto shared = 0;

        for (auto point = 0; point < outline.size(); ++point)
            shared += edges.contains(
                          {DeskChecks::keyOf(outline[(point + 1) % outline.size()]),
                           DeskChecks::keyOf(outline[point])})
                          ? 1
                          : 0;

        surrounded += shared == outline.size() ? 1 : 0;
    }

    check(surrounded >= 2);
};

auto tDeskTilesInside = test("Desk/drawnTilesStayInsideThePage") = []
{
    auto mesh = MeshData {};

    for (auto index = 0; index < pageTileCount(); ++index)
        addPageTile(mesh, index);

    addPageConstruction(mesh);

    auto half = insetPlan(DeskLayout::patternedHalf(), 0.03f);
    auto outside = 0;

    for (const auto& vertex: mesh.vertices)
    {
        outside += contains(half, {vertex.position.x, vertex.position.z}) ? 0 : 1;
        check(vertex.normal.y > 0.999f);
    }

    check(outside == 0);
    check(DeskChecks::normalsFollowWinding(mesh));
};

auto tDeskTileLookup = test("Desk/tilesAreFoundByPointAndGray") = []
{
    auto counts = std::map<TileGray, int> {};

    for (auto index = 0; index < pageTileCount(); ++index)
    {
        const auto& tile = tileAt(index);
        check(tile.index == index);
        check(nearestTile(tile.centre).index == index);
        ++counts[tile.gray];
    }

    check(counts[TileGray::White] >= 3);
    check(counts[TileGray::Middle] >= 4);
    check(counts[TileGray::Dark] >= 4);
};

auto tDeskWalkables = test("Desk/walkableSurfacesAreFlatConvexAndFaceUp") = []
{
    for (const auto& surface: deskWalkables())
    {
        const auto& corners = surface.corners;
        auto count = corners.size();
        auto normal = normalize(
            cross(corners[1] - corners[0], corners[2] - corners[1]));

        check(normal.y > 0.7f);

        for (auto index = 0; index < count; ++index)
        {
            auto before = corners[(index + 1) % count] - corners[index];
            auto after = corners[(index + 2) % count] - corners[(index + 1) % count];
            check(dot(cross(before, after), normal) > 0.f);
            check(std::abs(dot(corners[index] - corners[0], normal)) < 1.e-3f);
        }
    }
};

auto tDeskPlace = test("Desk/placeOpensAtTheReferenceView") = []
{
    auto place = deskNamedViews()[0].open();
    auto view = place->cameraView(1.f);

    check(length(view.frame.position - Vec3 {0.f, 34.83f, 34.37f}) < 1.e-3f);
    check(std::abs(view.verticalFov - radians(14.13f)) < 1.e-5f);
    check(!place->meshes().staticMesh.isEmpty());

    auto whole = buildDeskMesh();
    auto without = buildDeskMesh({0});
    check(without.triangleCount() < whole.triangleCount());
};
