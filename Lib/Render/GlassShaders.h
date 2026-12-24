#pragma once

#include "ShaderParts.h"

namespace MissingFigure
{
// Draws every wall of every glass, near and far, over one another. What each leaves is
// multiplied or added, so their order does not matter; SceneTargets::glass says how.
//
// Clear glass takes almost no ink: it darkens where it is dark itself, bends sharply
// or turns away from the eye, and leaves a few highlights bare.
struct GlassShader final : eacp::GPU::ShaderProgram
{
    GlassShader();

    void define() override;

    eacp::GPU::Uniform<eacp::GPU::Float4x4> viewProjection;
    eacp::GPU::Uniform<eacp::GPU::Float4x4> model;
    eacp::GPU::Uniform<eacp::GPU::Float3> eye;

    // World space, across the picture: where the highlights lie on a round form.
    eacp::GPU::Uniform<eacp::GPU::Float3> towardHighlight;
    eacp::GPU::Uniform<eacp::GPU::Float3> besideHighlight;

    // As InkShader's.
    eacp::GPU::Uniform<eacp::GPU::Float> texelsPerUnit;
    eacp::GPU::Uniform<eacp::GPU::Float> showsMarks;

    EACP_SHADER(viewProjection,
                model,
                eye,
                towardHighlight,
                besideHighlight,
                texelsPerUnit,
                showsMarks)

private:
    // How bare the paper is left, 0 to 1.
    eacp::GPU::Float highlight(const eacp::GPU::Float3& normal,
                               const eacp::GPU::Float3& position,
                               const eacp::GPU::Float3& towardEye);
};
} // namespace MissingFigure
