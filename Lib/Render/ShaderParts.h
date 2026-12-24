#pragma once

#include "MeshVertexValues.h"

#include <EACPModelsBlocks/Program/ComposedProgram.h>
#include <EACPModelsBlocks/Program/FullscreenTriangle.h>

// What the renderer's shaders share.
namespace MissingFigure
{
namespace Blocks = EACPModels::Blocks;

// Reads the pass's own texel of the textures before it.
class FullscreenProgram : public Blocks::ComposedProgram
{
public:
    FullscreenProgram() { setVertices(Blocks::fullscreenCorners); }

    void prepareFor(eacp::GPU::TextureFormat format);

protected:
    // Clip space x and y, y up.
    eacp::GPU::Float2 coverTarget();
    eacp::GPU::Float2 texel() { return fragmentCoordinate().xy(); }
};

// A unit vector in the square -1 to 1, and back.
eacp::GPU::Float2 packUnitVector(const eacp::GPU::Float3& direction);
eacp::GPU::Float3 unpackUnitVector(const eacp::GPU::Float2& packed);

// Metres in front of the eye for a depth value; `planes` is near, then far.
eacp::GPU::Float distanceOfDepth(const eacp::GPU::Float& depth,
                                 const eacp::GPU::Float2& planes);

// Two independent values from 0 to 1 for a lattice point.
eacp::GPU::Float2 hashLattice(const eacp::GPU::Int& x,
                              const eacp::GPU::Int& y,
                              const eacp::GPU::Int& seed);

// Two independent smooth fields, -1 to 1 and 0 on average, a unit to the cell.
eacp::GPU::Float2 latticeNoise(const eacp::GPU::Float2& place,
                               const eacp::GPU::Int& seed);

// 0 to 1 with no slope at either end.
eacp::GPU::Float eased(const eacp::GPU::Float& amount);

// The Medium and the breadth of the face in metres, in the one channel there is.
eacp::GPU::Float packMedium(const eacp::GPU::Float& medium,
                            const eacp::GPU::Float& breadth);
eacp::GPU::Float mediumOf(const eacp::GPU::Float& packed);
eacp::GPU::Float breadthOf(const eacp::GPU::Float& packed);

// A Medium lies above this, packed or not, from `medium` on.
constexpr float mediumsFrom(Medium medium)
{
    return (float) medium - 0.5f;
}
} // namespace MissingFigure
