#include "SceneView.h"

namespace MissingFigure
{
SceneView::SceneView()
    : renderer(sampleCount())
{
    setDepth(true);
}

void SceneView::show(const CameraView& newCamera,
                     const Vector<MeshInstance>& newInstances)
{
    camera = newCamera;
    instances = newInstances;
}

void SceneView::render(eacp::GPU::Frame& frame)
{
    renderer.render(frame, camera, instances);
}

eacp::Graphics::Image SceneView::renderToPixels(int width, int height)
{
    setBounds({0.f, 0.f, (float) width, (float) height});
    return renderToImage(1.f);
}
} // namespace MissingFigure
