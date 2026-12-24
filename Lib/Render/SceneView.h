#pragma once

#include "SceneRenderer.h"

namespace MissingFigure
{
// The view the app shows in a window and Capture renders without one.
class SceneView : public eacp::GPU::GPUView
{
public:
    SceneView();

    void show(const CameraView& newCamera, const Vector<MeshInstance>& newInstances);

    void render(eacp::GPU::Frame& frame) override;

    // The image is exactly this many pixels, whatever the display's scale.
    eacp::Graphics::Image renderToPixels(int width, int height);

    SceneRenderer& sceneRenderer() { return renderer; }

private:
    SceneRenderer renderer;
    CameraView camera;
    Vector<MeshInstance> instances;
};
} // namespace MissingFigure
