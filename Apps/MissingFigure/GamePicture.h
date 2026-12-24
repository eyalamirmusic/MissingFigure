#pragma once

#include <Game/GameSession.h>
#include <Render/SceneRenderer.h>

namespace MissingFigure
{
// Draws a single place, or the whole game: its places and its map each with a renderer
// that has everything uploaded before it is needed.
class GamePicture : public eacp::GPU::GPUView
{
public:
    explicit GamePicture(OwningPointer<Place> placeToShow);
    explicit GamePicture(OwningPointer<GameSession> sessionToShow);

    // What the next frame draws. `blend` is FixedTimestep's.
    void showPlace(float blend);

    void render(eacp::GPU::Frame& frame) override;

    Place& shownPlace() { return *place; }

    // Null for a single place.
    GameSession* session() { return game; }

private:
    GamePicture();
    void addRenderer(const PlaceMeshes& meshes);
    void warmUp(eacp::GPU::Frame& frame);
    void showMap();

    OwningPointer<Place> place;
    GameSession* game = nullptr;

    Vector<OwningPointer<SceneRenderer>> renderers;
    SceneRenderer mapRenderer;
    int shownPrint = 0;
    bool isWarm = false;

    CameraView camera;
    Vector<MeshInstance> instances;
};
} // namespace MissingFigure
