#pragma once

#include "Skeleton.h"

#include <Core/MeshData.h>

namespace MissingFigure
{
// What tells one inhabitant from another.
struct FigureLook
{
    // Someone a little taller or broader, in slightly different grays; the same
    // seed is always the same person.
    static FigureLook varied(std::uint32_t seed, std::uint32_t objectId);

    float stature = FigureSkeleton::defaultStature;

    // Multiplies every thickness.
    float girth = 1.f;

    float skinTone = 0.9f;
    float topTone = 0.64f;
    float trouserTone = 0.41f;
    float shoeTone = 0.24f;

    // The small forked line on the player's left cuff.
    bool hasCuffMark = false;

    std::uint32_t objectId = 0;
};

// One closed skin over the whole body, modelled once and then bent by a pose.
class FigureBody
{
public:
    explicit FigureBody(const FigureLook& look = {});

    const FigureSkeleton& skeleton() const { return bones; }
    const MeshData& restMesh() const { return rest; }

    // In the figure's own frame. Allocates only when `mesh` is not already a copy
    // of this body.
    void deform(const FigurePose& pose, MeshData& mesh) const;

private:
    struct Influence
    {
        Array<std::uint8_t, 4> joints;
        Array<float, 4> weights;
        int count = 1;
    };

    FigureSkeleton bones;
    MeshData rest;
    Vector<Influence> influences;

    friend class FigureBodyBuilder;
};
} // namespace MissingFigure
