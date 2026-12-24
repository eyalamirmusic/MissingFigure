#pragma once

#include "ShaderParts.h"

#include <EACPModelsBlocks/Shadows/ShadowReceiver.h>

#include <Core/CameraView.h>

namespace MissingFigure
{
// Turns a place on the picture and its depth back into a point.
struct CameraRays
{
    void set(const CameraView& camera, float aspect);

    // World space, one metre in front of the eye along the view.
    eacp::GPU::Float3 rayThrough(const eacp::GPU::Float2& clip) const;

    void visit(eacp::GPU::ShaderVisitor& visitor);

    eacp::GPU::Uniform<eacp::GPU::Float3> eye;
    eacp::GPU::Uniform<eacp::GPU::Float3> ahead;
    eacp::GPU::Uniform<eacp::GPU::Float3> toRightEdge;
    eacp::GPU::Uniform<eacp::GPU::Float3> toTopEdge;
    eacp::GPU::Uniform<eacp::GPU::Float2> planes;
};

// How much of the open air around each point nearby surfaces leave: 1 is all.
struct OcclusionShader final : FullscreenProgram
{
    OcclusionShader();

    void define() override;
    void reflectMembers(eacp::GPU::ShaderVisitor& visitor) override;

    CameraRays rays;
    eacp::GPU::Uniform<eacp::GPU::Texture2D> surface;
    eacp::GPU::Uniform<eacp::GPU::TextureDepth2D> depth;

    // Of the surface targets, in texels, then of one texel of this pass in those.
    eacp::GPU::Uniform<eacp::GPU::Float3> surfaceSize;
};

// Averages out OcclusionShader's 4x4 pattern without crossing an edge.
struct OcclusionBlurShader final : FullscreenProgram
{
    OcclusionBlurShader();

    void define() override;

    eacp::GPU::Uniform<eacp::GPU::Texture2D> occlusion;
    eacp::GPU::Uniform<eacp::GPU::Float2> lastTexel;

    EACP_SHADER(occlusion, lastTexel)
};

// The picture in plain tone: what the marks then have to add up to.
struct ValueShader final : FullscreenProgram
{
    ValueShader();

    void define() override;
    void reflectMembers(eacp::GPU::ShaderVisitor& visitor) override;

    CameraRays rays;
    Blocks::ShadowReceiverUniforms shadow;
    eacp::GPU::Uniform<eacp::GPU::Texture2D> surface;
    eacp::GPU::Uniform<eacp::GPU::TextureDepth2D> depth;
    eacp::GPU::Uniform<eacp::GPU::Texture2D> occlusion;
    eacp::GPU::Uniform<eacp::GPU::Float3> towardLight;

    // Across the light, so that two planes turned from it still differ.
    eacp::GPU::Uniform<eacp::GPU::Float3> besideLight;
    eacp::GPU::Uniform<eacp::GPU::Float> shadowLevel;
    eacp::GPU::Uniform<eacp::GPU::Float> shadowStrength;

    // What the glass's shadow takes of the light; 0 where there is no glass.
    Blocks::ShadowReceiverUniforms glassShadow;
    eacp::GPU::Uniform<eacp::GPU::Float> glassShade;
    eacp::GPU::Uniform<eacp::GPU::Float> paperTone;
};
} // namespace MissingFigure
