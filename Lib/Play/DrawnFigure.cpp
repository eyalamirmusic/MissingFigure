#include "DrawnFigure.h"

#include <Figures/Curves.h>
#include <Figures/Props.h>

namespace MissingFigure
{
namespace
{
// Exactly the one frame when nothing moves.
Frame between(const Frame& from, const Frame& to, float blend)
{
    return from == to ? to : interpolate(from, to, blend);
}
} // namespace

DrawnFigure::DrawnFigure(const Figure& figure,
                         std::uint32_t objectId,
                         Vector<MeshData>& meshes)
    : body(meshes.size())
{
    meshes.add(figure.body().restMesh());

    if (figure.holdsProp())
    {
        prop = meshes.size();
        meshes.add(propMesh(figure.activity(), objectId));
    }

    jumpTo(figure);
}

void DrawnFigure::hold(const FigurePose& pose)
{
    heldPose = pose;
    held = 1.f;
    current.pose = pose;
    previous.pose = pose;
}

void DrawnFigure::letGo(float seconds)
{
    constexpr auto wakingSeconds = 0.7f;

    held = std::max(held - seconds / wakingSeconds, 0.f);
}

DrawnFigure::Moment DrawnFigure::momentOf(const Figure& figure) const
{
    auto result = Moment {figure.frame(), {}, figure.pose()};

    if (held > 0.f)
        result.pose =
            held < 1.f ? interpolate(result.pose, heldPose, ease(held)) : heldPose;

    if (figure.holdsProp())
        result.prop = figure.propFrame();

    return result;
}

void DrawnFigure::follow(const Figure& figure, const Frame& mapping)
{
    previous = current;
    current = momentOf(figure);

    if (mapping != Frame {})
        previous.placement = mapping * previous.placement;
}

void DrawnFigure::jumpTo(const Figure& figure)
{
    current = momentOf(figure);
    previous = current;
}

bool DrawnFigure::bend(const Figure& figure, float blend, Vector<MeshData>& meshes)
{
    auto pose = previous.pose == current.pose
                    ? current.pose
                    : interpolate(previous.pose, current.pose, blend);

    if (isDrawn && pose == drawn)
        return false;

    figure.body().deform(pose, meshes[body]);
    drawn = pose;
    isDrawn = true;
    return true;
}

void DrawnFigure::addInstances(float blend, Vector<MeshInstance>& instances) const
{
    auto placement = between(previous.placement, current.placement, blend);
    instances.add({body, placement});

    if (prop >= 0)
        instances.add(
            {prop, placement * between(previous.prop, current.prop, blend)});
}
} // namespace MissingFigure
