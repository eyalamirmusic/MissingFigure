#pragma once

#include "SurfaceMatch.h"

#include <Core/MeshData.h>
#include <Figures/Skeleton.h>
#include <Lizard/LizardModel.h>

namespace MissingFigure
{
// A mesh whose vertices at one place are one point.
struct WeldedMesh
{
    explicit WeldedMesh(const MeshData& mesh);

    Vector<Vec3> points;

    // For each vertex of the mesh, and one vertex for each point.
    Vector<int> pointOf;
    Vector<int> vertexOf;
    Vector<Array<int, 3>> triangles;
};

// The two bodies with one line drawn round each, parting back from belly: from the
// snout along the left of the neck, round the left arm by its fingers, down the
// flank, round the left leg by its toes, to the tip of the tail, and home on the
// right. On the person the snout is the face and the tail the seam at the seat.
struct MatchedBodies
{
    SkinToMatch person;
    SkinToMatch lizard;
};

// `person` stands at rest and `lizard` stands on level ground.
MatchedBodies matchBodies(const WeldedMesh& person,
                          const FigureSkeleton& skeleton,
                          const MeshData& lizard,
                          const LizardModel& model);

// The vertices over the left forefoot where the player's mark is, as one fork.
struct ForkVertices
{
    int stem = 0;
    int parting = 0;

    // Toward the inner toes and the outer ones, from the parting out.
    Array<Array<int, 2>, 2> branches;
};

ForkVertices forkOf(const LizardModel& model);
} // namespace MissingFigure
