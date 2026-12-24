#pragma once

#include "Activities.h"
#include "FigureBody.h"
#include "Gait.h"

namespace MissingFigure
{
// One inhabitant: a body, its walk and what it is busy with. Placed by a frame on
// the ground under it, whose up is its own up, whichever way that is.
class Figure
{
public:
    explicit Figure(const FigureLook& look = {});

    void placeAt(const Frame& frame,
                 const GroundHeight& ground = GroundHeight::level());

    // Once per simulation step, with where the figure has come to. The walk
    // follows from how far that is.
    void advance(const Frame& frame,
                 float seconds,
                 const GroundHeight& ground = GroundHeight::level());

    // Before the advance() that goes through a mapped join, with its mapping, so
    // that the step goes on.
    void carry(const Frame& mapping);

    // Eases over unless `isImmediate`.
    void setActivity(Activity newActivity, bool isImmediate = false);
    Activity activity() const { return current.activity; }

    // Before the activity that uses them.
    void setFurniture(const Furniture& furniture) { current.furniture = furniture; }
    void setCompanion(const Companion& companion) { current.companion = companion; }

    const FigureBody& body() const { return figureBody; }
    const FigureSkeleton& skeleton() const { return figureBody.skeleton(); }
    const Gait& gait() const { return walk; }
    const Frame& frame() const { return placement; }

    // For drawing between two steps, interpolate two of these.
    const FigurePose& pose() const { return solved; }

    // Bends `mesh` into the current pose, in the figure's own frame.
    void writeMesh(MeshData& mesh) const { figureBody.deform(solved, mesh); }

    bool holdsProp() const { return hasProp(current.activity); }

    // In the figure's own frame; see Props.h for what to draw there.
    Frame propFrame() const;

    // Feet that came down in the last advance().
    const Vector<FootPlant>& footPlants() const { return walk.footPlants(); }

private:
    void solve();

    FigureBody figureBody;
    Gait walk;
    Frame placement;

    ActivityInput current;
    BodyTargets targets;
    FigurePose solved;

    // What the figure is easing over from.
    BodyTargets before;
    float sinceChange = 0.f;
    bool legsChange = false;
};
} // namespace MissingFigure
