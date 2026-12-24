#include "SceneTargets.h"

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
using namespace eacp::GPU;

namespace
{
constexpr auto mostTexels = 12'500'000.0;

Texture
    makeTarget(int width, int height, TextureFormat format, bool hasDepth = false)
{
    auto descriptor = TextureDescriptor {};
    descriptor.width = width;
    descriptor.height = height;
    descriptor.format = format;
    descriptor.renderTarget = true;
    descriptor.depth = hasDepth;
    descriptor.sampleableDepth = hasDepth;
    descriptor.clearColor = eacp::Graphics::Color {0.f, 0.f, 0.f, 0.f};
    return Device::shared().makeTexture(descriptor);
}
} // namespace

RenderPipelineDescriptor SceneTargets::surfacePipeline()
{
    auto descriptor = RenderPipelineDescriptor {};
    descriptor.colorFormat = pixelFormatFor(surfaceFormat);
    descriptor.extraColorTargets.add({.format = pixelFormatFor(markPlaceFormat)});
    descriptor.extraColorTargets.add({.format = pixelFormatFor(markTurnFormat)});
    descriptor.extraColorTargets.add({.format = pixelFormatFor(objectFormat)});
    descriptor.depth = true;
    descriptor.cullMode = CullMode::Back;
    return descriptor;
}

RenderPipelineDescriptor SceneTargets::glassPipeline()
{
    auto blend = BlendState {};
    blend.enabled = true;
    blend.sourceColor = BlendFactor::Zero;
    blend.destinationColor = BlendFactor::SourceColor;
    blend.sourceAlpha = BlendFactor::One;
    blend.destinationAlpha = BlendFactor::One;

    auto descriptor = RenderPipelineDescriptor {};
    descriptor.colorFormat = pixelFormatFor(glassFormat);
    descriptor.blend = blend;
    descriptor.depth = true;
    descriptor.depthWrite = false;

    // The foot of a glass lies in the plane of the table, which then always wins.
    descriptor.depthBias.constant = 4.f;
    descriptor.depthBias.slopeScale = 2.f;
    return descriptor;
}

float SceneTargets::scaleFor(int frameWidth, int frameHeight)
{
    auto pixels = std::max(1.0, (double) frameWidth * (double) frameHeight);
    return (float) std::clamp(std::sqrt(mostTexels / pixels), 1.0, 2.0);
}

void SceneTargets::fit(int frameWidth, int frameHeight, bool hasGlass)
{
    auto scale = scaleFor(frameWidth, frameHeight);
    auto newWidth = std::max(1, (int) std::lround((float) frameWidth * scale));
    auto newHeight = std::max(1, (int) std::lround((float) frameHeight * scale));

    auto glassWidth = hasGlass ? newWidth : 1;
    auto glassHeight = hasGlass ? newHeight : 1;
    auto hasRoom = [&]
    {
        return glass
               && (!hasGlass
                   || (glass->width() == glassWidth
                       && glass->height() == glassHeight));
    };

    if (!hasRoom())
        glass.emplace(makeTarget(glassWidth, glassHeight, glassFormat));

    if (newWidth == width && newHeight == height)
        return;

    width = newWidth;
    height = newHeight;
    occlusionWidth = std::max(1, width / 2);
    occlusionHeight = std::max(1, height / 2);

    surface.emplace(makeTarget(width, height, surfaceFormat, true));
    markPlace.emplace(makeTarget(width, height, markPlaceFormat));
    markTurn.emplace(makeTarget(width, height, markTurnFormat));
    object.emplace(makeTarget(width, height, objectFormat));
    rawOcclusion.emplace(
        makeTarget(occlusionWidth, occlusionHeight, occlusionFormat));
    occlusion.emplace(makeTarget(occlusionWidth, occlusionHeight, occlusionFormat));
    value.emplace(makeTarget(width, height, valueFormat));
    picture.emplace(makeTarget(width, height, pictureFormat));
}

RenderPass SceneTargets::beginSurfacePass(eacp::GPU::Frame& frame)
{
    const Texture* targets[] = {&*surface, &*markPlace, &*markTurn, &*object};

    auto descriptor = RenderPassDescriptor {};
    descriptor.clearColor = eacp::Graphics::Color {0.f, 0.f, 0.f, 0.f};
    descriptor.depthAction = DepthAction::Keep;
    descriptor.label = "surface";
    return frame.beginMultiTargetPass(targets, descriptor);
}

RenderPass SceneTargets::beginGlassPass(eacp::GPU::Frame& frame)
{
    auto descriptor = RenderPassDescriptor {};
    descriptor.clearColor = eacp::Graphics::Color {1.f, 1.f, 1.f, 0.f};
    descriptor.depthAction = DepthAction::Resume;
    descriptor.depthTarget.texture = &*surface;
    descriptor.label = "glass";
    return frame.beginPass(*glass, descriptor);
}

Vec2 SceneTargets::size() const
{
    return {(float) width, (float) height};
}

Vec2 SceneTargets::occlusionSize() const
{
    return {(float) occlusionWidth, (float) occlusionHeight};
}
} // namespace MissingFigure
