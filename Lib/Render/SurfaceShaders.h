#pragma once

#include "ShaderParts.h"

namespace MissingFigure
{
// Draws a mesh into the shadow map.
struct CasterShader final : eacp::GPU::ShaderProgram
{
    CasterShader();

    void define() override;

    eacp::GPU::Uniform<eacp::GPU::Float4x4> lightViewProjection;
    eacp::GPU::Uniform<eacp::GPU::Float4x4> model;

    EACP_SHADER(lightViewProjection, model)
};

// Mark coordinates and their derivatives over a texel, across it and down.
struct SurfaceMarks
{
    eacp::GPU::Float2 place;
    eacp::GPU::Float2 turnX;
    eacp::GPU::Float2 turnY;
};

// From MeshVertex's position, markDirection and surface, all in the fragment stage.
SurfaceMarks surfaceMarks(const eacp::GPU::Float3& place,
                          const eacp::GPU::Float3& markDirection,
                          const eacp::GPU::Float2& surface);

// Writes what the later passes know a surface by; SceneTargets names the targets.
// The tone it writes is already modelled across the face. Both draw FormVertex.
//
// Mark coordinates are the vertex's surface coordinates in metres, turned so that x
// always runs along MeshVertex::markDirection. Their screen derivatives go with
// them, which gives the marks' direction and spacing on the picture.
struct SurfaceShader final : eacp::GPU::ShaderProgram
{
    SurfaceShader();

    void define() override;

    eacp::GPU::Uniform<eacp::GPU::Float4x4> viewProjection;
    eacp::GPU::Uniform<eacp::GPU::Float4x4> model;

    EACP_SHADER(viewProjection, model)
};
} // namespace MissingFigure
