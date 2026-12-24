#include "DeskScene.h"

#include <cassert>

namespace MissingFigure
{
namespace
{
Frame vestibuleOnDesk()
{
    auto outside = deskSite().courtDoor.frame;
    outside.forward = -outside.forward;
    return Vestibule::fromFarDoor(outside, 0.f);
}
} // namespace

DeskScene::DeskScene()
{
    const auto& site = deskSite();
    drawnMeshes.staticMesh = site.staticMesh;

    roomMesh = drawnMeshes.dynamicMeshes.size();
    drawnMeshes.dynamicMeshes.add(site.room);
    animals.addMeshes(drawnMeshes.dynamicMeshes);
    animals.bend(drawnMeshes.dynamicMeshes);

    addVestibule(
        placeCrossing("book-landing"), vestibuleOnDesk(), site.courtDoor.patch);
    addVestibule(
        placeCrossing("margin-shore"), site.marginDoor.frame, site.marginDoor.patch);
    [[maybe_unused]] auto isJoined = openVestibules(site.network, site.obstacles);
    assert(isJoined);
}

void DeskScene::step(const Frame& player, float seconds)
{
    auto form = deskForm(player.position);
    animals.step(player, form, seconds);
    pace.step(player, animals.roomLeft(player, form), seconds);
}

Vector<int> DeskScene::bend(float)
{
    return animals.bend(drawnMeshes.dynamicMeshes);
}

void DeskScene::addInstances(float, Vector<MeshInstance>& instances) const
{
    instances.add({.meshIndex = roomMesh});
    animals.addInstances(instances);
    addVestibuleInstances(instances);
}

Vec3 DeskScene::wayPast(const Frame& player, const Vec3& wish) const
{
    return animals.wayPast(player, deskForm(player.position), wish);
}

void DeskScene::addSounds(const Vec3&, Vector<WorldSound>& sounds)
{
    animals.addSounds(sounds);
}

Ambience DeskScene::ambience(const Vec3&) const
{
    return {0.f, 0.35f};
}

float DeskScene::farPlane() const
{
    return deskFarPlane;
}

GroundField DeskScene::playerForm() const
{
    return &deskForm;
}

WalkerPose DeskScene::arrivalAt(std::string_view) const
{
    return deskSite().start;
}
} // namespace MissingFigure
