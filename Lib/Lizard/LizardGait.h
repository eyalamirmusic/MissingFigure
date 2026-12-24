#pragma once

#include "LizardEmergence.h"

#include <functional>

namespace MissingFigure
{
struct LizardGround
{
    Vec3 position;
    Vec3 normal {0.f, 1.f, 0.f};
};

// The ground at an offset from the middle of the body, x to its right and y ahead,
// measured along the surface. Answers are in the space the mesh is wanted in, which
// must not move with the animal: planted feet are remembered there.
using LizardSurface = std::function<LizardGround(const Vec2& offset)>;

struct LizardStep
{
    // Along the surface; negative backs up.
    float distance = 0.f;

    // Radians, positive to the left.
    float turn = 0.f;

    float seconds = 0.f;
};

struct LizardFootPlant
{
    LizardLimb limb = LizardLimb::LeftFore;
    LizardGround ground;

    // 1 at a walk, less when an unfinished step is set down.
    float strength = 1.f;
};

struct LizardFoot
{
    LizardGround ground;

    // A unit vector along the surface, the way the toes point.
    Vec3 heading {0.f, 0.f, -1.f};

    // Above the ground.
    float height = 0.f;
};

// Where the feet are and how the spine bends. Opposite feet of the two ends step
// together. Driven by distance alone, so it looks the same at any frame rate; time
// only sets down a foot left in the air when the animal stops.
class LizardGait
{
public:
    LizardGait() = default;
    explicit LizardGait(const LizardSurface& surface) { stand(surface); }

    // Puts all four feet down here, forgetting where they were.
    void stand(const LizardSurface& surface);

    // `surface` is the ground around the body after the step.
    void advance(const LizardSurface& surface, const LizardStep& step);

    // From the last advance(), oldest first.
    Span<const LizardFootPlant> footPlants() const;

    const LizardFoot& foot(LizardLimb limb) const { return feet[(int) limb]; }
    bool isPlanted(LizardLimb limb) const;

    // Nothing moves until the next step.
    bool isSettled() const { return rest >= 1.f; }

    // Radians through the stride; 0 as the left forefoot lands.
    float strideAngle() const;

    // Of the path the body follows, in radians per unit; positive to the left.
    float bend() const { return pathBend; }

private:
    struct Phase
    {
        double cycle = 0.0;
        bool isSwinging = false;

        // Which end of the swing is a remembered foothold.
        bool startIsKnown = true;
        LizardGround known;
        Vec3 knownHeading {0.f, 0.f, -1.f};
    };

    double stridePosition(int limb) const;
    double distanceToEvent(int limb, bool isForward) const;
    void crossEvent(int limb,
                    bool isForward,
                    const LizardSurface& surface,
                    const LizardStep& stillToGo);
    void placeFeet(const LizardSurface& surface);
    void addPlant(int limb, const LizardGround& ground, float strength);

    static constexpr auto mostPlants = 16;

    Array<Phase, lizardLimbCount> phases;
    Array<LizardFoot, lizardLimbCount> feet;
    Array<LizardFootPlant, mostPlants> plants;
    int plantCount = 0;

    double travelled = 0.0;
    float rest = 1.f;
    float pathBend = 0.f;
};
} // namespace MissingFigure
