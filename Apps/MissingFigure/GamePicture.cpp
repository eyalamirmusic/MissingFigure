#include "GamePicture.h"

namespace MissingFigure
{
GamePicture::GamePicture()
    : mapRenderer(sampleCount())
{
    setDepth(true);
}

GamePicture::GamePicture(OwningPointer<Place> placeToShow)
    : GamePicture()
{
    place = std::move(placeToShow);
    addRenderer(place->meshes());
    showPlace(1.f);
}

GamePicture::GamePicture(OwningPointer<GameSession> sessionToShow)
    : GamePicture()
{
    game = sessionToShow.get();
    place = std::move(sessionToShow);

    for (auto scene = 0; scene < game->sceneCount(); ++scene)
        addRenderer(game->meshes(scene));

    showPlace(1.f);
}

void GamePicture::addRenderer(const PlaceMeshes& meshes)
{
    auto& renderer = renderers.add(
        OwningPointer<SceneRenderer> {new SceneRenderer {sampleCount()}});
    renderer->setStaticMesh(meshes.staticMesh);
    renderer->setDynamicMeshes(meshes.dynamicMeshes);
}

void GamePicture::showPlace(float blend)
{
    showMap();
    camera = place->cameraView(blend);

    if (game != nullptr && game->isSheetShown())
        return;

    auto& renderer = *renderers[game != nullptr ? game->shownScene() : 0];

    for (auto mesh: place->bendMeshes(blend))
        renderer.updateDynamicMesh(mesh, place->meshes().dynamicMeshes[mesh]);

    renderer.setLight(place->light());
    instances = place->instances(blend);
}

void GamePicture::showMap()
{
    if (game == nullptr || shownPrint == game->mapPrintCount())
        return;

    if (shownPrint == 0)
    {
        auto meshes = Vector<MeshData> {};
        meshes.add(game->mapMesh());
        mapRenderer.setDynamicMeshes(meshes);
    }
    else
        mapRenderer.updateDynamicMesh(0, game->mapMesh());

    shownPrint = game->mapPrintCount();
}

// Each renderer makes its targets with its first picture. These are all drawn over.
void GamePicture::warmUp(eacp::GPU::Frame& frame)
{
    isWarm = true;

    if (game == nullptr)
        return;

    const auto nobody = Vector<MeshInstance> {};

    for (auto& renderer: renderers)
        renderer->render(frame, camera, nobody);

    mapRenderer.render(frame, camera, nobody);
}

void GamePicture::render(eacp::GPU::Frame& frame)
{
    if (!isWarm)
        warmUp(frame);

    if (game != nullptr && game->isSheetShown() && shownPrint > 0)
    {
        auto sheet = game->mapSheet();
        auto lying = Vector<MeshInstance> {};
        lying.add({0, sheet});
        mapRenderer.setLight(mapLight(sheet));
        mapRenderer.render(frame, camera, lying);
        return;
    }

    renderers[game != nullptr ? game->shownScene() : 0]->render(
        frame, camera, instances);
}
} // namespace MissingFigure
