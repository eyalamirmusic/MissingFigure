#include "SceneParts.h"

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
namespace
{
template <typename Item, typename Key>
const Item* findBy(const Vector<Item>& items, Key Item::* key, std::string_view name)
{
    for (const auto& item: items)
        if (item.*key == name)
            return &item;

    return nullptr;
}

float changedTone(std::string_view object, const MeshVertex& vertex)
{
    auto tone = vertex.tone;

    for (const auto& change: toneChanges())
    {
        if (change.object != object)
            continue;

        if (dot(change.facing, change.facing) == 0.f
            || dot(change.facing, vertex.normal) > 0.7f)
            tone *= change.factor;
    }

    // Over 1 is paper even in the shade: the renderer clamps only once it has lit it.
    return tone;
}

class SceneBuilder
{
public:
    RelativityScene build()
    {
        addCourt();
        addGardens();
        scene.figures = relativityFigures(scene.seats);
        scene.routes = relativityRoutes();
        return std::move(scene);
    }

private:
    void addCourt()
    {
        const auto& court = courtLayout();
        newIndexOf.assign(court.mesh.vertices.size(), -1);

        for (const auto& solid: court.solids)
            if (!isLeftOutOfCourt(solid.element))
                addStretch(solid.element,
                           solid.objectId,
                           court.mesh,
                           solid.firstIndex,
                           solid.indexCount);

        addWhole("rightward gallery", addedGalleryId, rightwardGallery().mesh);
    }

    void addWhole(const std::string& name,
                  std::uint32_t objectId,
                  const MeshData& mesh)
    {
        newIndexOf.assign(mesh.vertices.size(), -1);
        addStretch(name, objectId, mesh, 0, mesh.indices.size());
    }

    void addGardens()
    {
        auto parts = gardenParts(firstGardenId);

        for (const auto& piece: parts.pieces)
        {
            auto placed = MeshData {};
            placed.append(piece.mesh, piece.placement);
            addWhole(piece.name, piece.objectId, placed);
        }

        for (auto& door: parts.doors)
            for (auto& vertex: door.leaf.vertices)
                vertex.tone = changedTone(door.name, vertex);

        scene.doors = parts.doors;
        scene.blockers = parts.blockers;
        scene.seats = parts.seats;
        scene.grounds = parts.grounds;
    }

    void addStretch(const std::string& name,
                    std::uint32_t objectId,
                    const MeshData& source,
                    int firstIndex,
                    int indexCount)
    {
        auto& mesh = scene.staticMesh;
        auto start = mesh.indices.size();

        for (auto index = firstIndex; index < firstIndex + indexCount; ++index)
        {
            auto from = (int) source.indices[index];

            if (newIndexOf[from] < 0)
            {
                auto vertex = source.vertices[from];
                vertex.tone = changedTone(name, vertex);
                vertex.objectId = objectId;
                newIndexOf[from] = (int) mesh.addVertex(vertex);
            }

            mesh.indices.add((std::uint32_t) newIndexOf[from]);
        }

        auto& objects = scene.objects;

        if (!objects.empty() && objects.back().objectId == objectId)
            objects.back().indexCount += indexCount;
        else
            objects.add({name, objectId, start, indexCount});
    }

    RelativityScene scene;
    Vector<int> newIndexOf;
};
} // namespace

bool isLeftOutOfCourt(std::string_view element)
{
    return element == "garden ground" || element == "garden boundary"
           || element == "couple's floor" || element == "sill terrace";
}

const RelativityFigure* RelativityScene::findFigure(std::string_view id) const
{
    return findBy(figures, &RelativityFigure::id, id);
}

const RelativityObject* RelativityScene::findObject(std::string_view name) const
{
    return findBy(objects, &RelativityObject::name, name);
}

const RelativitySeat* RelativityScene::findSeat(std::string_view name) const
{
    return findBy(seats, &RelativitySeat::name, name);
}

const RelativityScene& relativityScene()
{
    static const auto scene = SceneBuilder {}.build();
    return scene;
}
} // namespace MissingFigure
