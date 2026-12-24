#pragma once

#include "Skeleton.h"

namespace MissingFigure
{
// What a posture asks of the body, in the figure's own frame. Hands and feet are
// asked for by place, so they hold still while everything between them blends.
struct FootTarget
{
    Vec3 ankle;
    Quat rotation;
    Quat toes;
    Vec3 kneeToward {0.f, 0.f, -1.f};
};

struct HandTarget
{
    Vec3 wrist;
    Quat rotation;
    Vec3 elbowToward {0.f, 0.f, 1.f};

    // Radians at each of the two finger joints.
    float curl = 0.2f;
    float thumbCurl = 0.f;
};

struct UpperBodyTargets
{
    Quat chest;
    Quat head;
    PerSide<HandTarget> hands;
};

struct LowerBodyTargets
{
    Vec3 pelvis;
    Quat pelvisRotation;
    PerSide<FootTarget> feet;
};

struct BodyTargets
{
    UpperBodyTargets upper;
    LowerBodyTargets lower;
};

UpperBodyTargets
    interpolate(const UpperBodyTargets& a, const UpperBodyTargets& b, float amount);

LowerBodyTargets
    interpolate(const LowerBodyTargets& a, const LowerBodyTargets& b, float amount);

// Knees and elbows bend toward their hints and nowhere else. A target out of
// reach is reached for.
FigurePose solvePose(const FigureSkeleton& skeleton, const BodyTargets& targets);

// The shoulder a hand hangs from, once the pelvis and the chest are set.
Vec3 shoulderPosition(const FigureSkeleton& skeleton,
                      const BodyTargets& targets,
                      Side side);

// The hand's rotation from where its fingers point and its palm faces.
Quat handRotation(const FigureSkeleton& skeleton,
                  Side side,
                  const Vec3& fingers,
                  const Vec3& palm);

// An arm hanging from its shoulder. Radians: `forward` swings the whole arm,
// `outward` holds it off the body and `bend` flexes the elbow.
HandTarget hangingHand(const FigureSkeleton& skeleton,
                       const BodyTargets& targets,
                       Side side,
                       float forward,
                       float outward,
                       float bend);
} // namespace MissingFigure
