#pragma once

#include "CourtGravity.h"

#include <Core/CameraView.h>
#include <Core/MeshData.h>
#include <Core/SceneLight.h>

#include <cstdint>
#include <string>
#include <string_view>

namespace MissingFigure
{
// Convex and level, its corners counter-clockwise seen from its own up.
struct CourtFloor
{
    std::string id;
    CourtGravity gravity = CourtGravity::A;
    Vector<Vec3> corners;
};

// Tread `step` is at (step + 1) * rise above the foot and runs from step * run to
// (step + 1) * run along forward, so the last one is level with the upper floor.
struct CourtFlight
{
    Vec3 pointOn(int step, float acrossFromMiddle, float alongStep) const;

    std::string id;
    CourtGravity gravity = CourtGravity::A;

    // The middle of the first riser's base; climbs along forward.
    Frame foot;
    float run = courtUnit;
    float rise = courtUnit;
    int stepCount = 0;
    float width = 1.f;
};

// A quarter of a hollow cylinder that carries a floor up into a wall.
struct CourtCove
{
    // 0 at the level edge to 1 at the other; across is from the middle, along
    // cross(forward, up). The frame's up is the surface's.
    Frame frameAt(float amount, float across) const;

    std::string id;
    CourtGravity from = CourtGravity::A;
    CourtGravity to = CourtGravity::B;

    // The middle of the lower edge, facing up the curve.
    Frame start;
    float radius = 1.f;
    float width = 1.f;
};

// Standing places: up is the group's, forward the way it faces.
struct CourtAnchor
{
    std::string id;
    CourtGravity gravity = CourtGravity::A;
    Frame frame;

    // The surface it stands on.
    std::string surface;
};

// One closed solid's stretch of the mesh.
struct CourtSolid
{
    std::string element;
    std::uint32_t objectId = 0;
    int firstIndex = 0;
    int indexCount = 0;
};

struct CourtLayout
{
    const CourtFloor* findFloor(std::string_view id) const;
    const CourtFlight* findFlight(std::string_view id) const;
    const CourtAnchor* findAnchor(std::string_view id) const;

    MeshData mesh;
    Vector<CourtSolid> solids;

    Vector<CourtFloor> floors;
    Vector<CourtFlight> flights;

    // From the court's floor into the cloister wall, for group B's way.
    CourtCove cove;

    // From behind the near landing into the wall under the right flight, for group C's.
    CourtCove recessCove;

    // From the garden's walk into the diners' garden, which is group C's too.
    CourtCove gardenCove;

    Vector<CourtAnchor> anchors;
};

// Built once, on first use.
const CourtLayout& courtLayout();

// The print's own proportions, width over height.
constexpr auto courtReferenceAspect = 1.056f;

// The opening camera. Wider pictures keep its vertical field, so the top rail and
// the lowest foot stay in and the sides extend; narrower ones widen it instead.
CameraView courtReferenceView(float aspect = courtReferenceAspect);

// The print has no sun: planes differ by the way they face, and nothing throws more
// than a trace of a shadow.
SceneLight courtLight();
} // namespace MissingFigure
