#pragma once

#include "ShaderParts.h"

namespace MissingFigure
{
// Lays the ink: marks that add up to the value they stand on, then edges.
struct InkShader final : FullscreenProgram
{
    InkShader();

    void define() override;

    eacp::GPU::Uniform<eacp::GPU::Texture2D> surface;
    eacp::GPU::Uniform<eacp::GPU::Texture2D> markPlace;
    eacp::GPU::Uniform<eacp::GPU::Texture2D> markTurn;
    eacp::GPU::Uniform<eacp::GPU::Texture2D> object;
    eacp::GPU::Uniform<eacp::GPU::TextureDepth2D> depth;
    eacp::GPU::Uniform<eacp::GPU::Texture2D> value;
    eacp::GPU::Uniform<eacp::GPU::Texture2D> glass;

    eacp::GPU::Uniform<eacp::GPU::Float2> planes;
    eacp::GPU::Uniform<eacp::GPU::Float2> lastTexel;

    // Texels of this pass in the unit the marks are measured in: a pixel of the
    // picture, or a point on a display that packs more than one into it.
    eacp::GPU::Uniform<eacp::GPU::Float> texelsPerUnit;

    // 1 or 0, for looking at a pass alone.
    eacp::GPU::Uniform<eacp::GPU::Float> showsTone;
    eacp::GPU::Uniform<eacp::GPU::Float> showsMarks;
    eacp::GPU::Uniform<eacp::GPU::Float> showsEdges;
    eacp::GPU::Uniform<eacp::GPU::Float> showsGlass;

    EACP_SHADER(surface,
                markPlace,
                markTurn,
                object,
                depth,
                value,
                glass,
                planes,
                lastTexel,
                texelsPerUnit,
                showsTone,
                showsMarks,
                showsEdges,
                showsGlass)

private:
    // How much an edge darkens the texel: by how dark the darker side is, so pale
    // planes meet almost without a line.
    eacp::GPU::Float edgeInk(const eacp::GPU::Float2& place,
                             const eacp::GPU::Float4& ownSurface,
                             const eacp::GPU::Float& ownDepth,
                             const eacp::GPU::Float& ownValue);

    // The line inside a glass where one or more of its walls end, 0 to 1. It never
    // falls outside, so there is nothing around a glass that is not the picture.
    eacp::GPU::Float glassLine(const eacp::GPU::Float2& place,
                               const eacp::GPU::Float& ownWalls);

    // `tone` as seen through the glass.
    eacp::GPU::Float throughGlass(const eacp::GPU::Float2& place,
                                  const eacp::GPU::Float4& ownGlass,
                                  const eacp::GPU::Float& tone,
                                  const eacp::GPU::Float& ownValue);
};

// Shows the G-buffer: normals as colours, ids as exact bytes (object in red,
// medium in green), or the distance in metres (whole in red, the rest in green).
struct InspectShader final : FullscreenProgram
{
    InspectShader();

    void define() override;

    eacp::GPU::Uniform<eacp::GPU::Texture2D> surface;
    eacp::GPU::Uniform<eacp::GPU::Texture2D> object;
    eacp::GPU::Uniform<eacp::GPU::TextureDepth2D> depth;
    eacp::GPU::Uniform<eacp::GPU::Float2> planes;
    eacp::GPU::Uniform<eacp::GPU::Int> shown;

    EACP_SHADER(surface, object, depth, planes, shown)
};

// Averages the finished picture down onto the caller's frame.
struct ResolveShader final : FullscreenProgram
{
    ResolveShader();

    void define() override;

    eacp::GPU::Uniform<eacp::GPU::Texture2D> picture;

    // A quarter of a frame pixel, in the picture's own coordinates.
    eacp::GPU::Uniform<eacp::GPU::Float2> quarterPixel;

    EACP_SHADER(picture, quarterPixel)
};
} // namespace MissingFigure
