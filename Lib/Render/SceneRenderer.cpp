#include "SceneRenderer.h"

#include "GlassShaders.h"
#include "InkShaders.h"
#include "SceneTargets.h"
#include "SurfaceShaders.h"
#include "UploadedMesh.h"
#include "ValueShaders.h"

#include <algorithm>
#include <cassert>
#include <cmath>

namespace MissingFigure
{
namespace
{
// A scene that fits in one shadow map this far each way keeps the same one however
// the camera moves; a larger one has it follow the camera in whole texels.
constexpr auto mostShadowExtent = 18.f;
constexpr auto shadowFocusDistance = 9.f;

// Clear glass takes only this much of the light.
constexpr auto glassShade = 0.3f;

enum class Drawn
{
    Opaque,
    Glass,
    All
};

template <typename Mesh>
IndexRange rangeOf(const Mesh& mesh, Drawn drawn)
{
    if (drawn == Drawn::Opaque)
        return mesh.opaque;

    if (drawn == Drawn::Glass)
        return mesh.glass;

    return {0, mesh.opaque.count + mesh.glass.count};
}
} // namespace

std::optional<ScenePass> findScenePass(std::string_view name)
{
    struct Named
    {
        std::string_view name;
        ScenePass pass;
    };

    constexpr Named passes[] = {{"final", ScenePass::Final},
                                {"value", ScenePass::Value},
                                {"normals", ScenePass::Normals},
                                {"marks", ScenePass::Marks},
                                {"edges", ScenePass::Edges},
                                {"ids", ScenePass::Ids},
                                {"depth", ScenePass::Depth}};

    for (const auto& named: passes)
        if (named.name == name)
            return named.pass;

    return {};
}

struct SceneRenderer::Native
{
    explicit Native(int sampleCount)
    {
        surfaceShader.prepare(SceneTargets::surfacePipeline());
        occlusionShader.prepareFor(SceneTargets::occlusionFormat);
        occlusionBlurShader.prepareFor(SceneTargets::occlusionFormat);
        valueShader.prepareFor(SceneTargets::valueFormat);
        inkShader.prepareFor(SceneTargets::pictureFormat);
        inspectShader.prepareFor(SceneTargets::pictureFormat);
        resolveShader.prepare(sampleCount, true);

        auto settings = Blocks::ShadowMapSettings {};
        settings.size = 4096;
        shadowMap.setSettings(settings);
        casterShader.prepare(shadowMap.makeCasterPipeline());

        settings.size = 2048;
        settings.filter = Blocks::ShadowFilter::Off;
        glassShadowMap.setSettings(settings);
        glassShader.prepare(SceneTargets::glassPipeline());
    }

    bool hasGlass(Span<const MeshInstance> instances) const
    {
        return !staticMesh.glass.isEmpty()
               || std::any_of(
                   instances.begin(),
                   instances.end(),
                   [&](const MeshInstance& instance)
                   { return !dynamicMeshes[instance.meshIndex].glass.isEmpty(); });
    }

    template <typename Shader>
    void drawScene(eacp::GPU::RenderPass& pass,
                   Shader& shader,
                   Span<const MeshInstance> instances,
                   Drawn drawn)
    {
        auto draw = [&](const auto& mesh, const Mat4& model)
        {
            auto range = rangeOf(mesh, drawn);

            if (range.isEmpty())
                return;

            shader.model = model;
            pass.bind(shader, mesh.vertexBuffer());
            pass.drawIndexed(mesh.indexBuffer(),
                             range.count,
                             eacp::GPU::IndexFormat::UInt32,
                             range.first);
        };

        draw(staticMesh, Mat4 {});

        for (const auto& instance: instances)
        {
            assert(instance.meshIndex >= 0
                   && instance.meshIndex < dynamicMeshes.size());
            draw(dynamicMeshes[instance.meshIndex], instance.transform.toMatrix());
        }
    }

    void markDrawn(Span<const MeshInstance> instances)
    {
        for (const auto& instance: instances)
        {
            auto& mesh = dynamicMeshes[instance.meshIndex];

            if (!rangeOf(mesh, Drawn::All).isEmpty())
                mesh.markDrawn();
        }
    }

    void fitShadow(const CameraView& camera, bool isGlassShown)
    {
        const auto& bounds = staticMesh.bounds;
        auto radius = bounds.radius() + 1.f;
        auto fitsWhole = radius <= mostShadowExtent && !bounds.isEmpty();
        auto extent = fitsWhole ? radius : mostShadowExtent;
        auto middle = camera.pointAt({}, shadowFocusDistance, 1.f);
        auto focus = fitsWhole ? bounds.centre() : middle;

        auto settings = shadowMap.getSettings();
        settings.halfExtent = extent;
        settings.depthRange =
            2.f * (radius + length(focus - bounds.centre())) + 2.f * extent;

        auto texel = 2.f * extent / (float) settings.size;
        settings.filterRadiusTexels =
            std::clamp(light.shadowSoftness / texel, 1.5f, 7.f);
        settings.normalOffsetTexels = settings.filterRadiusTexels * 0.6f + 1.f;

        shadowMap.setSettings(settings);
        shadowMap.fitAround(normalize(light.towardLight), focus);

        // Off, it is a single texel. Once glass has been seen it stays.
        settings.size = glassShadowMap.getSettings().size;
        settings.filterRadiusTexels =
            std::max(1.5f, settings.filterRadiusTexels * 0.5f);
        settings.normalOffsetTexels = settings.filterRadiusTexels * 0.6f + 1.f;

        if (!isGlassShown && !glassShadowMap.isEnabled())
            settings.filter = Blocks::ShadowFilter::Off;

        glassShadowMap.setSettings(settings);
        glassShadowMap.fitAround(normalize(light.towardLight), focus);
    }

    void drawShadow(eacp::GPU::Frame& frame,
                    Span<const MeshInstance> instances,
                    bool isGlassShown)
    {
        casterShader.lightViewProjection = shadowMap.getLightViewProjection();

        {
            auto pass = shadowMap.beginCasterPass(frame, "shadow");
            drawScene(pass, casterShader, instances, Drawn::Opaque);
        }

        if (!isGlassShown)
            return;

        casterShader.lightViewProjection = glassShadowMap.getLightViewProjection();
        auto pass = glassShadowMap.beginCasterPass(frame, "glass shadow");
        drawScene(pass, casterShader, instances, Drawn::Glass);
    }

    void drawSurfaces(eacp::GPU::Frame& frame,
                      const CameraView& camera,
                      float aspect,
                      Span<const MeshInstance> instances)
    {
        surfaceShader.viewProjection = camera.viewProjectionMatrix(aspect);
        auto pass = targets.beginSurfacePass(frame);

        // To inspect a glass is to look at its nearest surface.
        drawScene(pass,
                  surfaceShader,
                  instances,
                  isInspecting() ? Drawn::All : Drawn::Opaque);
    }

    void drawGlass(eacp::GPU::Frame& frame,
                   const CameraView& camera,
                   float aspect,
                   float unit,
                   Span<const MeshInstance> instances)
    {
        // Highlights lie to the upper left, as from a window behind the reader.
        auto right = camera.frame.right();
        auto up = camera.frame.up;
        auto showsMarks =
            shownPass == ScenePass::Final || shownPass == ScenePass::Marks;

        glassShader.viewProjection = camera.viewProjectionMatrix(aspect);
        glassShader.eye = camera.frame.position;
        glassShader.towardHighlight = normalize(up * 0.12f - right);
        glassShader.besideHighlight = normalize(up + right * 0.12f);
        glassShader.texelsPerUnit = unit;
        glassShader.showsMarks = showsMarks ? 1.f : 0.f;

        auto pass = targets.beginGlassPass(frame);
        drawScene(pass, glassShader, instances, Drawn::Glass);
    }

    void drawOcclusion(eacp::GPU::Frame& frame,
                       const CameraView& camera,
                       float aspect)
    {
        auto size = targets.size();
        occlusionShader.rays.set(camera, aspect);
        occlusionShader.surface = *targets.surface;
        occlusionShader.depth = *targets.surface;
        occlusionShader.surfaceSize =
            Vec3 {size.x, size.y, size.x / targets.occlusionSize().x};

        {
            auto pass =
                frame.beginPass(*targets.rawOcclusion, {.label = "occlusion"});
            pass.draw(occlusionShader);
        }

        occlusionBlurShader.occlusion = *targets.rawOcclusion;
        occlusionBlurShader.lastTexel = targets.occlusionSize() - Vec2 {1.f, 1.f};
        auto pass = frame.beginPass(*targets.occlusion, {.label = "occlusion blur"});
        pass.draw(occlusionBlurShader);
    }

    void drawValue(eacp::GPU::Frame& frame,
                   const CameraView& camera,
                   float aspect,
                   bool isGlassShown)
    {
        auto toward = normalize(light.towardLight);

        valueShader.rays.set(camera, aspect);
        valueShader.shadow.set(shadowMap);
        valueShader.glassShadow.set(glassShadowMap);
        valueShader.glassShade = isGlassShown ? glassShade : 0.f;
        valueShader.surface = *targets.surface;
        valueShader.depth = *targets.surface;
        valueShader.occlusion = *targets.occlusion;
        valueShader.towardLight = toward;
        valueShader.besideLight = anyPerpendicular(toward);
        valueShader.shadowLevel = light.shadowLevel;
        valueShader.shadowStrength = light.shadowStrength;
        valueShader.paperTone = paperTone;

        auto pass = frame.beginPass(*targets.value, {.label = "value"});
        pass.draw(valueShader);
    }

    void drawInk(eacp::GPU::Frame& frame,
                 const CameraView& camera,
                 float unit,
                 bool isGlassShown)
    {
        auto showsTone = shownPass != ScenePass::Edges;
        auto showsMarks =
            shownPass == ScenePass::Final || shownPass == ScenePass::Marks;
        auto showsEdges =
            shownPass == ScenePass::Final || shownPass == ScenePass::Edges;

        inkShader.surface = *targets.surface;
        inkShader.markPlace = *targets.markPlace;
        inkShader.markTurn = *targets.markTurn;
        inkShader.object = *targets.object;
        inkShader.depth = *targets.surface;
        inkShader.value = *targets.value;
        inkShader.planes = Vec2 {camera.nearPlane, camera.farPlane};
        inkShader.lastTexel = targets.size() - Vec2 {1.f, 1.f};
        inkShader.texelsPerUnit = unit;
        inkShader.showsTone = showsTone ? 1.f : 0.f;
        inkShader.showsMarks = showsMarks ? 1.f : 0.f;
        inkShader.showsEdges = showsEdges ? 1.f : 0.f;
        inkShader.glass = *targets.glass;
        inkShader.showsGlass = isGlassShown ? 1.f : 0.f;

        auto pass = frame.beginPass(*targets.picture, {.label = "ink"});
        pass.draw(inkShader);
    }

    void drawInspection(eacp::GPU::Frame& frame, const CameraView& camera)
    {
        inspectShader.surface = *targets.surface;
        inspectShader.object = *targets.object;
        inspectShader.depth = *targets.surface;
        inspectShader.planes = Vec2 {camera.nearPlane, camera.farPlane};
        inspectShader.shown = shownPass == ScenePass::Normals ? 0
                              : shownPass == ScenePass::Ids   ? 1
                                                              : 2;

        auto pass = frame.beginPass(*targets.picture, {.label = "inspection"});
        pass.draw(inspectShader);
    }

    bool isInspecting() const
    {
        return shownPass == ScenePass::Normals || shownPass == ScenePass::Ids
               || shownPass == ScenePass::Depth;
    }

    CasterShader casterShader;
    SurfaceShader surfaceShader;
    GlassShader glassShader;
    OcclusionShader occlusionShader;
    OcclusionBlurShader occlusionBlurShader;
    ValueShader valueShader;
    InkShader inkShader;
    InspectShader inspectShader;
    ResolveShader resolveShader;

    Blocks::ShadowMap shadowMap;
    Blocks::ShadowMap glassShadowMap;
    SceneTargets targets;

    StaticMesh staticMesh;
    Vector<DynamicMesh> dynamicMeshes;
    SceneLight light;
    float paperTone = 0.93f;
    ScenePass shownPass = ScenePass::Final;
};

SceneRenderer::SceneRenderer(int drawableSampleCount)
    : impl(drawableSampleCount)
{
}

SceneRenderer::~SceneRenderer() = default;

void SceneRenderer::setStaticMesh(const MeshData& mesh)
{
    impl->staticMesh.upload(mesh);
}

void SceneRenderer::setDynamicMeshes(Span<const MeshData> meshes)
{
    impl->dynamicMeshes.clear();

    for (const auto& mesh: meshes)
        impl->dynamicMeshes.create().upload(mesh);
}

void SceneRenderer::updateDynamicMesh(int meshIndex, const MeshData& mesh)
{
    impl->dynamicMeshes[meshIndex].upload(mesh);
}

int SceneRenderer::dynamicBuffersMade() const
{
    auto total = 0;

    for (const auto& mesh: impl->dynamicMeshes)
        total += mesh.buffersMade();

    return total;
}

void SceneRenderer::setLight(const SceneLight& light)
{
    impl->light = light;
}

void SceneRenderer::setPaperTone(float tone)
{
    impl->paperTone = tone;
}

void SceneRenderer::setShownPass(ScenePass pass)
{
    impl->shownPass = pass;
}

void SceneRenderer::render(eacp::GPU::Frame& frame,
                           const CameraView& camera,
                           Span<const MeshInstance> instances)
{
    auto size = frame.pixelSize();
    auto width = (int) std::lround(size.x);
    auto height = (int) std::lround(size.y);

    if (width < 1 || height < 1)
        return;

    auto aspect = size.x / size.y;
    auto& targets = impl->targets;

    auto isGlassShown = !impl->isInspecting() && impl->hasGlass(instances);

    targets.fit(width, height, isGlassShown);
    impl->markDrawn(instances);
    impl->fitShadow(camera, isGlassShown);
    impl->drawShadow(frame, instances, isGlassShown);
    impl->drawSurfaces(frame, camera, aspect, instances);
    impl->drawOcclusion(frame, camera, aspect);
    impl->drawValue(frame, camera, aspect, isGlassShown);

    auto texelsPerPixel = targets.size().x / size.x;
    auto unit = texelsPerPixel * std::max(1.f, frame.backingScale());

    if (isGlassShown)
        impl->drawGlass(frame, camera, aspect, unit, instances);

    if (impl->isInspecting())
        impl->drawInspection(frame, camera);
    else
        impl->drawInk(frame, camera, unit, isGlassShown);

    // With as many texels as pixels there is nothing to average.
    auto spread = std::min(1.f, texelsPerPixel - 1.f) * 0.25f;
    impl->resolveShader.picture = *targets.picture;
    impl->resolveShader.quarterPixel = Vec2 {spread / size.x, spread / size.y};

    auto pass = frame.beginPass({.label = "resolve"});
    pass.draw(impl->resolveShader);
}
} // namespace MissingFigure
