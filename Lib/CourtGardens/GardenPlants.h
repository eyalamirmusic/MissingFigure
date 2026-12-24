#pragma once

#include "GardenShapes.h"

namespace MissingFigure
{
// Every plant has its origin where its stem leaves the ground, in the mesh's frame.
// They are drawn as the print draws them: pale leaves in outline on dark twigs, with
// the paper showing between.

struct FoliageStyle
{
    // Much smaller, and the outlines close up into black.
    float leafLength = 0.28f;
    float leafWidth = 0.14f;
    float leafTone = 1.f;
    float twigTone = 0.65f;
    std::uint32_t objectId = 0;
};

struct TreeShape
{
    float height = 3.5f;

    // Of the crown, across and up.
    Vec2 crownRadius {1.f, 0.9f};
    float trunkRadius = 0.07f;

    // How far the crown stands from over the foot.
    Vec2 lean;
    int branchCount = 7;
    int spraysPerBranch = 3;
    float sprayLength = 0.6f;

    // Branches fork to their tips, without a leaf.
    bool isBare = false;
};

void addTree(MeshData& mesh,
             const Vec3& foot,
             const TreeShape& shape,
             const FoliageStyle& style,
             GardenRandom& random);

// Sprays fanning out of the ground.
void addBush(MeshData& mesh,
             const Vec3& foot,
             float radius,
             float height,
             int sprayCount,
             const FoliageStyle& style,
             GardenRandom& random);

// Long arching leaves with daisies above them.
void addPotFlowers(MeshData& mesh,
                   const Vec3& soil,
                   float radius,
                   float height,
                   const FoliageStyle& style,
                   GardenRandom& random);
} // namespace MissingFigure
