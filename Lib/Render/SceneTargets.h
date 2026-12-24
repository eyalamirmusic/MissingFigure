#pragma once

#include "ShaderParts.h"

#include <optional>

namespace MissingFigure
{
// The pictures one frame is made through, all but the last larger than the frame:
// that is what smooths it.
struct SceneTargets
{
    using Format = eacp::GPU::TextureFormat;

    // Normal packed in xy, tone, packMedium(). Its depth plane is the scene's.
    static constexpr auto surfaceFormat = Format::RGBA16Float;

    // Mark coordinates in metres, and their derivatives over a texel in x then y.
    static constexpr auto markPlaceFormat = Format::RG32Float;
    static constexpr auto markTurnFormat = Format::RGBA16Float;

    // The object id and 1, exact below 2^24.
    static constexpr auto objectFormat = Format::R32Float;

    static constexpr auto occlusionFormat = Format::RG16Float;
    static constexpr auto valueFormat = Format::R16Float;
    static constexpr auto pictureFormat = Format::RGB10A2Unorm;

    // All the glass over a texel. Red is the light it lets through and green what its
    // highlights leave of the ink, each a product; alpha is how many walls there are.
    static constexpr auto glassFormat = Format::RGBA16Float;

    static eacp::GPU::RenderPipelineDescriptor surfacePipeline();
    static eacp::GPU::RenderPipelineDescriptor glassPipeline();

    // How many texels stand for a frame pixel on each side: 2, or less where that
    // would come to more texels than are worth drawing.
    static float scaleFor(int frameWidth, int frameHeight);

    // The glass target is a single texel until there is glass to draw.
    void fit(int frameWidth, int frameHeight, bool hasGlass);

    eacp::GPU::RenderPass beginSurfacePass(eacp::GPU::Frame& frame);

    // Behind the surfaces, whose depth it leaves alone.
    eacp::GPU::RenderPass beginGlassPass(eacp::GPU::Frame& frame);

    Vec2 size() const;
    Vec2 occlusionSize() const;

    int width = 0;
    int height = 0;
    int occlusionWidth = 0;
    int occlusionHeight = 0;

    std::optional<eacp::GPU::Texture> surface;
    std::optional<eacp::GPU::Texture> markPlace;
    std::optional<eacp::GPU::Texture> markTurn;
    std::optional<eacp::GPU::Texture> object;
    std::optional<eacp::GPU::Texture> rawOcclusion;
    std::optional<eacp::GPU::Texture> occlusion;
    std::optional<eacp::GPU::Texture> value;
    std::optional<eacp::GPU::Texture> glass;
    std::optional<eacp::GPU::Texture> picture;
};
} // namespace MissingFigure
