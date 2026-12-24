#include "FieldsPlace.h"

#include "FieldMarks.h"
#include "FieldsLandPlace.h"
#include "FieldsLayout.h"
#include "FieldsTowns.h"
#include "PlayableFields.h"

#include <Core/MeshShapes.h>

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
namespace
{
constexpr auto stageCount = 11;
constexpr auto columnCount = 17;

constexpr auto paperTone = 0.86f;
constexpr auto paperMargin = 60.f;
constexpr auto tileLift = 0.02f;
constexpr auto markLift = 0.03f;
constexpr auto firstTileObjectId = std::uint32_t {10};

// The light rows are the stages, from a field at the bottom to a bird at the top.
float stageProgress(int level)
{
    return std::clamp(
        (float) (level - 1) / (float) (2 * (stageCount - 1)), 0.f, 1.f);
}

Vec3 onPaper(const Vec2& point, float lift)
{
    return {point.x, lift, -point.y};
}

SurfacePlane paperPlane(float lift)
{
    return {onPaper({}, lift), {1.f, 0.f, 0.f}, {0.f, 0.f, -1.f}, {}};
}

SurfaceStyle inkOf(float tone, std::uint32_t objectId)
{
    return {.tone = tone, .medium = Medium::Paper, .objectId = objectId};
}

// Two grays of field, which part into paper and ink.
float fillTone(const FieldTile& tile)
{
    auto parted = smoothRamp(0.f, 0.85f, tile.progress);
    return tile.isLight() ? std::lerp(0.62f, 1.f, parted)
                          : std::lerp(0.36f, 0.03f, parted);
}

float markTone(const FieldTile& tile)
{
    // Black furrows on a dark field, pale cuts in a dark bird.
    auto isCut = !tile.isLight() && tile.progress > 0.6f;
    return isCut ? 0.95f : 0.04f;
}

void addFill(MeshData& mesh,
             const FieldTile& tile,
             const Vector<int>& triangles,
             const SurfaceStyle& style)
{
    auto first = (std::uint32_t) mesh.vertices.size();

    for (const auto& point: tile.outline)
    {
        auto vertex = MeshVertex {};
        vertex.position = onPaper(point, tileLift);
        vertex.normal = {0.f, 1.f, 0.f};
        vertex.markDirection = {1.f, 0.f, 0.f};
        vertex.surface = point;
        vertex.tone = style.tone;
        vertex.mediumId = (std::uint32_t) style.medium;
        vertex.objectId = style.objectId;
        mesh.addVertex(vertex);
    }

    for (auto corner = 0; corner < triangles.size(); corner += 3)
        mesh.addTriangle(first + (std::uint32_t) triangles[corner],
                         first + (std::uint32_t) triangles[corner + 1],
                         first + (std::uint32_t) triangles[corner + 2]);
}

void addStroke(MeshData& mesh, const FieldStroke& stroke, const SurfaceStyle& style)
{
    auto along = stroke.to - stroke.from;
    auto side = Vec2 {-along.y, along.x} * (0.5f * stroke.width / length(along));
    auto early = stroke.from + along * 0.25f;
    auto late = stroke.from + along * 0.75f;

    addPolygon(mesh,
               {onPaper(stroke.from, markLift),
                onPaper(early - side, markLift),
                onPaper(late - side, markLift),
                onPaper(stroke.to, markLift),
                onPaper(late + side, markLift),
                onPaper(early + side, markLift)},
               paperPlane(markLift),
               style);
}

void addEye(MeshData& mesh, const FieldEye& eye, const SurfaceStyle& style)
{
    constexpr auto sides = 14;
    auto corners = Vector<Vec3> {};

    for (auto index = 0; index < sides; ++index)
    {
        auto angle = twoPi * (float) index / (float) sides;
        corners.add(onPaper(
            eye.centre + Vec2 {std::cos(angle), std::sin(angle)} * eye.radius,
            markLift));
    }

    addPolygon(mesh, corners, paperPlane(markLift), style);
}

void addTile(MeshData& mesh,
             const FieldTile& tile,
             const FieldLattice& lattice,
             const Vector<int>& triangles,
             std::uint32_t objectId)
{
    addFill(mesh, tile, triangles, inkOf(fillTone(tile), objectId));

    // Of the tile's own object, or the renderer would outline every mark.
    auto ink = inkOf(markTone(tile), objectId);

    for (const auto& furrow: fieldFurrows(tile, lattice))
        addStroke(mesh, furrow, ink);

    for (const auto& feather: featherLines(tile, lattice))
        addStroke(mesh, feather, ink);

    if (auto eye = fieldEye(tile, lattice); eye.radius > 0.f)
        addEye(mesh, eye, ink);
}

MeshData buildTilesMesh()
{
    auto mesh = MeshData {};
    addQuad(mesh,
            {},
            paperMargin,
            paperMargin,
            {.tone = paperTone, .medium = Medium::Paper, .objectId = 1});

    auto tiling = FieldTiling {stageProgress};
    auto objectId = firstTileObjectId;

    auto addRow = [&](int row, FieldColour colour)
    {
        auto triangles = triangulateField(tiling.tile({0, row, colour}).outline);

        for (auto column = 0; column < columnCount; ++column)
            addTile(mesh,
                    tiling.tile({column, row, colour}),
                    tiling.lattice(),
                    triangles,
                    objectId++);
    };

    for (auto row = 0; row < stageCount; ++row)
        addRow(row, FieldColour::Light);

    for (auto row = 0; row <= stageCount; ++row)
        addRow(row, FieldColour::Dark);

    return mesh;
}

class FieldsPlace final : public Place
{
public:
    FieldsPlace() { placeMeshes.staticMesh = buildTilesMesh(); }

    const PlaceMeshes& meshes() const override { return placeMeshes; }

    void step(const PlayerInput&, float) override {}

    void look(const Vec2& turnBy) override
    {
        centre += Vec2 {-turnBy.x, turnBy.y} * height;
    }

    void scaleDistance(float factor) override
    {
        height = std::clamp(height * factor, 1.f, 60.f);
    }

    CameraView cameraView(float) const override
    {
        auto view = CameraView {};
        view.frame.position = onPaper(centre, height);
        view.frame.up = {0.f, 0.f, -1.f};
        view.frame.forward = {0.f, -1.f, 0.f};
        view.verticalFov = radians(30.f);
        view.nearPlane = height * 0.5f;
        view.farPlane = height * 1.5f;
        return view;
    }

    Vector<MeshInstance> instances(float) const override { return {}; }

    SceneLight light() const override
    {
        return {.towardLight = {0.f, 1.f, 0.f}, .shadowStrength = 0.f};
    }

private:
    PlaceMeshes placeMeshes;

    // Of the picture, in the tiles' plane.
    Vec2 centre {FieldLattice::drawnWidth * 0.5f * (float) columnCount,
                 0.5f * (float) stageCount};
    float height = 24.f;
};
} // namespace

const Vector<NamedView>& fieldsNamedViews()
{
    static const auto views = Vector<NamedView> {
        {"fields-tiles",
         "Fields becoming birds of both colours, a stage to a row",
         [] { return OwningPointer<Place> {new FieldsPlace()}; }},
        {"fields",
         "Day and Night's two rivers, from where the print is seen",
         [] { return makeFieldsLandPlace(fieldsReferenceCamera()); }},
        {"fields-dike",
         "On the dike by the day river",
         [] { return makeFieldsLandPlace(fieldsDikeCamera(false)); }},
        {"fields-dike-night",
         "On the dike by the night river",
         [] { return makeFieldsLandPlace(fieldsDikeCamera(true)); }},
        {"fields-flight",
         "Over the land from day into night",
         [] { return makeFieldsLandPlace(fieldsFlightCamera()); }},
        {"fields-town",
         "The day town, from across its canal",
         [] { return makeFieldsLandPlace(fieldsTownCamera(false)); }},
        {"fields-town-night",
         "The night town, from across its canal",
         [] { return makeFieldsLandPlace(fieldsTownCamera(true)); }},
        {"fields-town-flight",
         "Low over the mill toward the day town",
         [] { return makeFieldsLandPlace(fieldsTownFlightCamera()); }},
        {"fields-rising",
         "Beside the fields that leave the land and become birds",
         [] { return makeFieldsLandPlace(fieldsRisingCamera()); }},
        {"fields-ridge",
         "Under them on the ridge, looking back",
         [] { return makeFieldsLandPlace(fieldsRidgeCamera()); }},
        {"fields-play",
         "The dikes, the front fields and the ridge to walk on",
         [] { return makePlayableFields(); }},
        {"fields-walk",
         "The same from the mill, walked round by itself",
         [] { return makeFieldsWalk(); }},
        {"fields-fly",
         "The same from the air, flown and landed on by itself, twice",
         [] { return makeFieldsFlight(); }},
        {"fields-crossing",
         "Out over the day as the dark bird and back over the night as the light one",
         [] { return makeFieldsCrossing(); }},
        {"fields-stream",
         "The stream those flights leave behind, from the ridge",
         [] { return makeFieldsStream(); }},
        {"fields-stream-walk",
         "By its bridge from the mill, along its bank to the ridge and back by itself",
         [] { return makeFieldsStreamWalk(); }},
        {"fields-stream-change",
         "The sky coming down to be that stream, from the ridge, by itself",
         [] { return makeFieldsStreamChange(false); }},
        {"fields-stream-air",
         "The same from the air, looking down on where it comes",
         [] { return makeFieldsStreamChange(true); }}};

    return views;
}
} // namespace MissingFigure
