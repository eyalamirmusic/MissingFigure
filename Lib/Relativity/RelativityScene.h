#pragma once

#include "GardenParts.h"
#include "PosedFigure.h"

#include <string_view>

namespace MissingFigure
{
// One object's stretch of the static mesh.
struct RelativityObject
{
    std::string name;
    std::uint32_t objectId = 0;
    int firstIndex = 0;
    int indexCount = 0;
};

// A way for some of the inhabitants, as ids of the court's floors and flights in
// the order they are walked. One stop means a stroll about that floor.
struct RelativityRoute
{
    std::string id;
    Vector<std::string> figures;
    Vector<std::string> surfaces;

    // Walk back the same way instead of leaving by the far end.
    bool isThereAndBack = true;
};

// The whole opening instant, in metres. The floors and flights are courtLayout()'s.
struct RelativityScene
{
    const RelativityFigure* findFigure(std::string_view id) const;
    const RelativityObject* findObject(std::string_view name) const;
    const RelativitySeat* findSeat(std::string_view name) const;

    MeshData staticMesh;
    Vector<RelativityObject> objects;

    // The leaves alone; their surrounds are in the static mesh.
    Vector<RelativityDoor> doors;

    // A1, the player, first.
    Vector<RelativityFigure> figures;

    Vector<RelativityRoute> routes;

    // Furniture and planting on the court's floors, for Traversal.
    Vector<RelativityBlocker> blockers;
    Vector<RelativitySeat> seats;
    Vector<RelativityGround> grounds;
};

// Built once, on first use.
const RelativityScene& relativityScene();
} // namespace MissingFigure
