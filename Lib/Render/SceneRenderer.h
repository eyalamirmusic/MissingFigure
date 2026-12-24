#pragma once

#include <Core/CameraView.h>
#include <Core/MeshData.h>
#include <Core/SceneLight.h>

#include <eacp/GPU/GPU.h>

#include <optional>
#include <string_view>

namespace MissingFigure
{
// What the renderer leaves in the frame: the picture, or one step toward it.
enum class ScenePass
{
    Final,

    // Tone alone, without marks or edges.
    Value,

    // World space, -1 to 1 as 0 to 1.
    Normals,

    // Final without its edges, and its edges alone on white.
    Marks,
    Edges,

    // The object id's low byte in red, the Medium in green; blue is bare paper.
    Ids,

    // Metres from the eye: whole ones in red's 255 steps, the rest in green.
    Depth
};

// Names are the enumerators' in lower case.
std::optional<ScenePass> findScenePass(std::string_view name);

// Draws a whole picture into the frame it is given. It opens its own passes, so
// callers hold none open and do not care how many there are.
class SceneRenderer
{
public:
    // `drawableSampleCount` is GPUView::sampleCount(); the view needs depth.
    explicit SceneRenderer(int drawableSampleCount);
    ~SceneRenderer();

    void setStaticMesh(const MeshData& mesh);

    // Replaces the list MeshInstance::meshIndex picks from.
    void setDynamicMeshes(Span<const MeshData> meshes);

    // For a shape that deforms, such as a figure flattening into a print. Cheap
    // enough for every frame: buffers are used again, and the marks' form is only
    // worked out anew when the triangles or surface coordinates change.
    void updateDynamicMesh(int meshIndex, const MeshData& mesh);

    // Every buffer the dynamic meshes have made; it settles within a few frames.
    int dynamicBuffersMade() const;

    void setLight(const SceneLight& light);
    void setPaperTone(float tone);

    void setShownPass(ScenePass pass);

    void render(eacp::GPU::Frame& frame,
                const CameraView& camera,
                Span<const MeshInstance> instances);

private:
    struct Native;
    eacp::Pimpl<Native> impl;
};
} // namespace MissingFigure
