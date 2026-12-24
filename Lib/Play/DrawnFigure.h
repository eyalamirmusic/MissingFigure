#pragma once

#include <Figures/Figure.h>
#include <World/Place.h>

namespace MissingFigure
{
// A figure's meshes in a place, drawn between two steps.
class DrawnFigure
{
public:
    // Adds the body, and what is in its hands, to `meshes`.
    DrawnFigure(const Figure& figure,
                std::uint32_t objectId,
                Vector<MeshData>& meshes);

    // Once per step, after the figure's. The mapping is that of a join gone through.
    void follow(const Figure& figure, const Frame& mapping = {});

    // Without anything in between: after a cut.
    void jumpTo(const Figure& figure);

    // Draws this pose instead of the figure's own, from now on. What is in the hands
    // stays where the figure has it.
    void hold(const FigurePose& pose);

    // Once per step to let go of it, before follow().
    void letGo(float seconds);

    // Bends the body's mesh to where it is. False when it already was.
    bool bend(const Figure& figure, float blend, Vector<MeshData>& meshes);

    void addInstances(float blend, Vector<MeshInstance>& instances) const;

    int bodyMesh() const { return body; }

private:
    struct Moment
    {
        Frame placement;
        Frame prop;
        FigurePose pose;
    };

    Moment momentOf(const Figure& figure) const;

    Moment previous;
    Moment current;
    FigurePose heldPose;
    float held = 0.f;
    FigurePose drawn;
    bool isDrawn = false;

    int body = 0;
    int prop = -1;
};
} // namespace MissingFigure
