#include "ReptilesPlace.h"

#include <Desk/DeskPlace.h>

#include <algorithm>

namespace MissingFigure
{
namespace
{
constexpr auto firstLizardObjectId = std::uint32_t {240};
constexpr auto puffObjectId = std::uint32_t {239};

// Which of the company lies down on the summit now, or -1.
int breathing(const ReptileCompany& company)
{
    const auto& animals = company.animals();

    for (auto index = 0; index < animals.size(); ++index)
        if (LizardPuff::isVisible(animals[index].sinceSummit
                                  - ReptileCompany::breathAfter))
            return index;

    return -1;
}

float skinToneOf(TileGray gray)
{
    return gray == TileGray::Dark ? 0.54f : 0.62f;
}

OrbitCamera cameraAt(const Vec3& target, float yaw, float pitch, float distance)
{
    auto camera = OrbitCamera {};
    camera.setTarget(target);
    camera.setYawAndPitch(radians(yaw), radians(pitch));
    camera.setDistance(distance);
    camera.verticalFov = radians(32.f);
    return camera;
}
} // namespace

ReptilesPlace::ReptilesPlace(const OrbitCamera& cameraToUse)
    : camera(cameraToUse)
    , reptiles(deskCircuit())
    , puff(0.92f, puffObjectId)
{
    auto tiles = Vector<int> {};

    for (const auto& station: deskCircuit().stations())
        tiles.add(station.tile);

    placeMeshes.staticMesh = buildDeskMesh(tiles);

    auto& meshes = placeMeshes.dynamicMeshes;
    meshes.add(buildRoomMesh());
    firstTileMesh = meshes.size();

    for (auto tile: tiles)
        addPageTile(meshes.create(), tile);

    firstLizardMesh = meshes.size();
    auto count = reptiles.animals().size();
    lizards.reserve(count);

    for (auto index = 0; index < count; ++index)
    {
        auto gray = reptiles.animals()[index].gray;
        auto tone = gray == TileGray::Dark ? 0.44f : 0.66f;
        lizards.create(
            LizardLook {.pageTone = tone,
                        .skinTone = skinToneOf(gray),
                        .objectId = firstLizardObjectId + (std::uint32_t) index});
        meshes.add(lizards.back().data());
        drawn.create();
    }

    puffMesh = meshes.size();
    meshes.add(puff.data());
    bendMeshes(1.f);
}

void ReptilesPlace::step(const PlayerInput&, float seconds)
{
    reptiles.step(seconds);
}

void ReptilesPlace::look(const Vec2& turnBy)
{
    camera.turn(turnBy.x, turnBy.y);
}

void ReptilesPlace::scaleDistance(float factor)
{
    camera.setDistance(camera.distance() * factor);
}

CameraView ReptilesPlace::cameraView(float) const
{
    auto view = camera.toView();

    // As the desk's: depth enough to keep the drawing apart from its paper.
    view.nearPlane = std::max(view.nearPlane, camera.distance() * 0.05f);
    return view;
}

bool ReptilesPlace::isPuffVisible() const
{
    return breathing(reptiles) >= 0;
}

Vector<MeshInstance> ReptilesPlace::instances(float) const
{
    auto result = Vector<MeshInstance> {{.meshIndex = 0}};
    const auto& animals = reptiles.animals();

    for (auto index = 0; index < animals.size(); ++index)
        result.add({.meshIndex = animals[index].isFlat()
                                     ? firstTileMesh + animals[index].flatAt
                                     : firstLizardMesh + index});

    if (isPuffVisible())
        result.add({.meshIndex = puffMesh});

    return result;
}

void ReptilesPlace::bendLizard(int index)
{
    const auto& animal = reptiles.animals()[index];
    const auto& route = reptiles.route();
    auto pose = route.poseAt(animal.distance, animal.errand);
    auto station = route.stationUnder(animal.distance, animal.errand);
    auto page = LizardSurface {};

    if (station >= 0)
    {
        page = [&tile = route.stations()[station]](const Vec2& offset)
        { return tile.drawnAt(offset); };
        pose.page = &page;
    }

    auto& mesh = placeMeshes.dynamicMeshes[firstLizardMesh + index];
    mesh.vertices =
        lizards[index]
            .update(route.bodyGround(animal.distance), animal.gait, pose)
            .vertices;
}

Vector<int> ReptilesPlace::bendMeshes(float)
{
    auto changed = Vector<int> {};
    const auto& animals = reptiles.animals();

    for (auto index = 0; index < animals.size(); ++index)
    {
        const auto& animal = animals[index];
        auto& last = drawn[index];
        auto isStill = last.distance == animal.distance
                       && last.errand.from == animal.errand.from
                       && last.errand.to == animal.errand.to && last.isSettled;

        if (animal.isFlat() || isStill)
            continue;

        last = {animal.distance, animal.errand, animal.gait.isSettled()};
        bendLizard(index);
        changed.add(firstLizardMesh + index);
    }

    auto resting = breathing(reptiles);

    if (resting >= 0 || isPuffDrawn)
    {
        auto age = resting < 0 ? LizardPuff::duration
                               : animals[resting].sinceSummit
                                     - ReptileCompany::breathAfter;
        auto snout = lizards[std::max(resting, 0)].snout();
        placeMeshes.dynamicMeshes[puffMesh].vertices =
            puff.update(snout, age).vertices;
        changed.add(puffMesh);
        isPuffDrawn = resting >= 0;
    }

    return changed;
}

Vector<WorldSound> ReptilesPlace::takeSounds()
{
    constexpr auto armsLength = 2.5f;

    auto result = reptiles.takeSounds();
    auto eye = camera.toView().frame.position;
    auto scale = std::min(1.f, armsLength / camera.distance());

    for (auto& sound: result)
        sound.position = eye + (sound.position - eye) * scale;

    return result;
}

Ambience ReptilesPlace::ambience() const
{
    return {.room = 0.35f};
}

const Vector<NamedView>& reptilesNamedViews()
{
    auto openWith = [](const OrbitCamera& camera)
    {
        return [camera]
        { return OwningPointer<Place> {new ReptilesPlace(camera)}; };
    };

    static const auto views = Vector<NamedView> {
        {"reptiles",
         "The desk with its reptiles on their round, as printed",
         openWith(deskReferenceCamera())},
        {"reptiles-rising",
         "Low over the page, by the lizard on its way out of it",
         openWith(cameraAt({-0.3f, 0.3f, 3.9f}, 24.f, -27.f, 10.f))},
        {"reptiles-book",
         "From behind the big book, over the set square to the page",
         openWith(cameraAt({1.7f, 1.2f, 0.2f}, 118.f, -24.f, 14.f))}};

    return views;
}
} // namespace MissingFigure
