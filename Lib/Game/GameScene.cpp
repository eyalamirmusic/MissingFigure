#include "GameScene.h"

#include <cassert>

namespace MissingFigure
{
const Frame& GameScene::vestibule(std::string_view path) const
{
    auto index =
        doors.getIndexIf([&](const Door& door) { return door.path == path; });
    assert(index >= 0);
    return doors[index].frame;
}

bool GameScene::hasVestibule(std::string_view path) const
{
    return doors.getIndexIf([&](const Door& door) { return door.path == path; })
           >= 0;
}

void GameScene::addVestibule(const PlaceCrossing& crossing,
                             const Frame& at,
                             const std::string& floor)
{
    auto end =
        crossing.from.scene == name() ? Vestibule::End::Near : Vestibule::End::Far;
    assert(crossing.at(end).scene == name());

    crossing.vestibule.cutOut(drawnMeshes.staticMesh, at);
    doors.add({crossing.path,
               crossing.vestibule,
               end,
               at,
               floor,
               drawnMeshes.dynamicMeshes.size()});
    drawnMeshes.dynamicMeshes.add(crossing.vestibule.mesh());
}

std::optional<WalkerPose> GameScene::resumedAt(const WalkerPose& saved) const
{
    if (walkedGround.find(saved.patch) < 0)
        return std::nullopt;

    return saved;
}

bool GameScene::openVestibules(SurfaceNetwork ground,
                               Vector<CameraObstacle> obstacles)
{
    takeGround(std::move(ground), std::move(obstacles));
    return addVestibulesTo(walkedGround, solids);
}

void GameScene::takeGround(SurfaceNetwork ground, Vector<CameraObstacle> obstacles)
{
    walkedGround = std::move(ground);
    solids = std::move(obstacles);
}

bool GameScene::addVestibulesTo(SurfaceNetwork& ground,
                                Vector<CameraObstacle>& obstacles) const
{
    auto isJoined = true;

    for (const auto& door: doors)
    {
        isJoined &=
            door.vestibule.addGround(ground, door.end, door.frame, door.floor);
        door.vestibule.cutOut(obstacles, door.frame);
    }

    for (const auto& door: doors)
        door.vestibule.addObstacles(obstacles, door.frame);

    return isJoined;
}

void GameScene::addVestibuleInstances(Vector<MeshInstance>& instances) const
{
    for (const auto& door: doors)
        instances.add({door.mesh, door.frame});
}
} // namespace MissingFigure
