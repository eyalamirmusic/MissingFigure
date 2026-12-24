#pragma once

#include <Court/CourtLayout.h>
#include <Figures/Figure.h>

#include <optional>
#include <string>

namespace MissingFigure
{
// A hand that has hold of something fixed. `point` is in the court, under the palm;
// the directions are in the figure's own frame.
struct HandHold
{
    Side side = Side::Right;
    Vec3 point;
    Vec3 fingers {0.f, -0.25f, -1.f};
    Vec3 palm {0.f, -1.f, 0.f};
    Vec3 elbow {0.f, -0.4f, 1.f};
    float curl = 0.7f;
};

// A foot set down on this point of the court, its toes along the figure's forward.
struct FootHold
{
    Side side = Side::Left;
    Vec3 point;
};

// What a posture adds to its activity. Radians, about the figure's own axes:
// forward, to its right, and round to its left.
struct Bearing
{
    float lean = 0.f;
    float tilt = 0.f;
    float turn = 0.f;
    float headNod = 0.f;
    float headTurn = 0.f;
};

struct RelativityFigure
{
    // "A1" to "C4", as in the study.
    std::string id;
    CourtGravity gravity = CourtGravity::A;
    FigureLook look;

    // Of the look's stature over an ordinary one.
    float scale = 1.f;

    Activity activity = Activity::Free;
    Furniture furniture;
    Companion companion;

    // Another figure's id, a RelativitySeat's name, or empty.
    std::string companionId;
    std::string seat;

    // The court surface or the RelativityGround it is on, and its place there: on a
    // flight, on the line through the steps' inner corners, as a Walker has it.
    std::string surface;
    Frame frame;

    // Metres walked to come here, which is where the stride comes from.
    float approach = 0.f;

    Bearing bearing;
    Vector<HandHold> holds;

    // Instead of the stride; the first one bears the weight.
    Vector<FootHold> steps;

    // To the ankles, over the trousers.
    bool hasSkirt = false;

    // The prop's own, or 0 when there is none.
    std::uint32_t propObjectId = 0;
};

// The ground a figure on this flight feels, relative to its frame.
float heightOverFlight(const CourtFlight& flight,
                       const Frame& frame,
                       float localForward,
                       float localRight);

// A figure of the opening picture, posed.
class PosedFigure
{
public:
    explicit PosedFigure(const RelativityFigure& descriptionToUse);

    const RelativityFigure& description() const { return about; }

    // Its walk has already brought it here; go on from this.
    const Figure& figure() const { return body; }

    // The figure's pose with the bearing and the holds.
    const FigurePose& pose() const { return posed; }
    JointPlacements joints() const { return body.skeleton().place(posed); }

    MeshData mesh() const;

    // In any other pose, skirt and all.
    void writeMesh(const FigurePose& pose, MeshData& mesh) const;

    // In the figure's own frame.
    MeshData prop() const;
    Frame propFrame() const;

private:
    void walkUp();
    void solve();

    RelativityFigure about;
    Figure body;
    FigurePose posed;
};
} // namespace MissingFigure
