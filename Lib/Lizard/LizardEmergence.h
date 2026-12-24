#pragma once

#include <Core/Maths.h>

namespace MissingFigure
{
enum class LizardLimb
{
    LeftFore,
    RightFore,
    LeftHind,
    RightHind
};

constexpr auto lizardLimbCount = 4;

// How far each part has come out of the page: 0 flat ink, 1 solid. It is a plain
// value: the same one always gives the same animal, whichever way it was reached.
struct LizardEmergence
{
    static LizardEmergence uniform(float amount);

    // Progress 0 to 1 runs from flat to solid with the head leading; run it
    // backwards to back into the page.
    static LizardEmergence risingHeadFirst(float progress);

    // Progress 0 to 1 runs from solid to flat with the head leading, as an animal
    // walks down into the pattern.
    static LizardEmergence sinkingHeadFirst(float progress);

    // `along` runs from the snout (0) to the tip of the tail (1).
    float at(float along) const;

    float limb(LizardLimb which) const { return limbs[(int) which]; }
    void setLimb(LizardLimb which, float amount) { limbs[(int) which] = amount; }

    bool operator==(const LizardEmergence&) const = default;

    // Evenly spaced from the snout to the tip of the tail.
    static constexpr auto stationCount = 13;
    Array<float, stationCount> stations;

    // At the toes; a leg runs from its shoulder's or hip's value to this.
    Array<float, lizardLimbCount> limbs;
};

// Where the girdles are, as LizardEmergence::at() counts.
constexpr auto lizardShoulderStation = 0.27f;
constexpr auto lizardHipStation = 0.57f;
} // namespace MissingFigure
