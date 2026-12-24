#include "DeskPlace.h"

#include "DeskObjects.h"
#include "PagePattern.h"

#include <algorithm>

namespace MissingFigure
{
namespace
{
class DeskPlace final : public Place
{
public:
    explicit DeskPlace(const OrbitCamera& cameraToUse)
        : camera(cameraToUse)
    {
        placeMeshes.staticMesh = buildDeskMesh();
        placeMeshes.dynamicMeshes.add(buildRoomMesh());
    }

    const PlaceMeshes& meshes() const override { return placeMeshes; }

    void step(const PlayerInput&, float) override {}

    void look(const Vec2& turnBy) override { camera.turn(turnBy.x, turnBy.y); }

    void scaleDistance(float factor) override
    {
        camera.setDistance(camera.distance() * factor);
    }

    CameraView cameraView(float) const override
    {
        auto view = camera.toView();

        // The long lens stands far off, where a close near plane would leave too
        // little depth to keep the drawing apart from its paper.
        view.nearPlane = std::max(view.nearPlane, camera.distance() * 0.05f);
        return view;
    }

    Vector<MeshInstance> instances(float) const override
    {
        return {MeshInstance {}};
    }

private:
    PlaceMeshes placeMeshes;
    OrbitCamera camera;
};
} // namespace

MeshData buildDeskMesh(const Vector<int>& missingTiles, const Vec3& smallBookMovedBy)
{
    auto mesh = MeshData {};

    addSketchbook(mesh);
    addPageConstruction(mesh);
    addBigBook(mesh);

    auto smallBook = MeshData {};
    addSmallBook(smallBook);
    mesh.append(smallBook, Frame::at(smallBookMovedBy));

    addSetSquare(mesh);
    addDodecahedron(mesh);
    addVessel(mesh);
    addBottle(mesh);
    addGlass(mesh);
    addPlantPot(mesh);
    addMatchbook(mesh);

    for (auto tile = 0; tile < pageTileCount(); ++tile)
        if (!missingTiles.contains(tile))
            addPageTile(mesh, tile);

    return mesh;
}

MeshData buildRoomMesh()
{
    auto mesh = MeshData {};
    addDesk(mesh);
    addRoom(mesh);
    return mesh;
}

OwningPointer<Place> makeDeskPlace(const OrbitCamera& camera)
{
    return OwningPointer<Place> {new DeskPlace(camera)};
}

const Vector<NamedView>& deskNamedViews()
{
    static const auto views =
        Vector<NamedView> {{"reptiles",
                            "The desk with the open sketchbook, as printed",
                            [] { return makeDeskPlace(); }}};

    return views;
}
} // namespace MissingFigure
