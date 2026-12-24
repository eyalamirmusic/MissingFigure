#pragma once

#include "DeskSurface.h"

#include <Desk/PagePattern.h>
#include <Lizard/LizardMesh.h>

namespace MissingFigure
{
// A tile that lies along the route, where an animal can leave the page or go back.
struct CircuitStation
{
    // On the page, which way the tile's own drawing has it: x to the lizard's right,
    // y ahead, from the tile's middle. Stops where the drawing is cut off.
    LizardGround drawnAt(const Vec2& offset) const;

    // An animal whose body is here is all in the page.
    double distance = 0.0;

    // From there on to the tile's middle.
    double toMiddle = 0.0;

    // How the drawn tail trails an animal that has stirred, as LizardPose has it.
    float tailSwing = 0.f;
    float tailSize = 1.f;

    int tile = 0;
    TileGray gray = TileGray::Middle;
    float tone = 0.66f;

    // The page's own turn and stretch of the drawing.
    Vec2 middle;
    Vec2 right;
    Vec2 ahead;
};

// The stations an animal last left and will next enter; -1 is none, or not yet.
struct CircuitErrand
{
    int from = -1;
    int to = -1;
};

// The round over the desk as one closed line, measured by how far a body has gone.
// Distances may run on past the length. Everything here depends on distance and the
// errand alone, so going back is the same round read the other way.
class ReptileCircuit
{
public:
    explicit ReptileCircuit(const DeskSurface& surfaceToUse);

    double length() const { return total; }

    // 0 to the length.
    double wrapped(double distance) const;

    // From one place on to another, 0 to the length.
    double onwards(double from, double to) const { return wrapped(to - from); }

    // Of the body's middle. Forward runs along the route.
    Frame bodyAt(double distance) const;

    // Along the route rather than straight on, so an animal bends with it.
    LizardSurface bodyGround(double distance) const;

    // The same, down on the things themselves.
    LizardSurface footGround(double distance) const;

    // The place on the round that comes nearest.
    double nearestDistance(const Vec3& point) const;

    const Vector<CircuitStation>& stations() const { return allStations; }

    // On top of the polyhedron, where every animal rests.
    double summit() const { return summitDistance; }

    // The part of the way over which an animal rises or sinks.
    static constexpr auto emergenceLength = 1.2;

    // 0 flat to 1 solid. Between them it is either rising or sinking.
    float emergence(double distance, const CircuitErrand& errand) const;

    // `page` is where a part still flat is drawn; point the pose at it.
    LizardPose poseAt(double distance, const CircuitErrand& errand) const;

    // The station whose tile an animal here is partly in, or -1.
    int stationUnder(double distance, const CircuitErrand& errand) const;

private:
    struct Sample
    {
        Vec3 position;
        Vec3 up;
    };

    Sample sampleAt(double distance) const;
    double sinceLeaving(double distance, const CircuitErrand& errand) const;
    double untilEntering(double distance, const CircuitErrand& errand) const;

    void lay();
    void addStations();

    const DeskSurface& surface;

    // On the ground, evenly spaced.
    Vector<Sample> samples;
    double total = 0.0;

    Vector<CircuitStation> allStations;
    double summitDistance = 0.0;
};

// Made at the first call, on deskSurface().
const ReptileCircuit& deskCircuit();
} // namespace MissingFigure
