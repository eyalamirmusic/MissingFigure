#pragma once

#include "BodyTargets.h"

namespace MissingFigure
{
enum class Activity
{
    // Standing, or walking when moved.
    Free,

    SitOnChair,
    SitOnStep,
    SitReading,
    LeanOnRail,
    EatAtTable,

    // Walking or standing with the hands taken.
    CarryTray,
    CarryBasket,
    CarrySack,
    ArmRoundCompanion
};

// What the figure uses, in metres above the ground it stands on. Seats are right
// above the figure's frame, with the feet in front.
struct Furniture
{
    float chairHeight = 0.45f;

    // Two risers above the tread the feet are on.
    float stepSeatHeight = 0.36f;
    float tableHeight = 0.74f;

    float railHeight = 0.95f;
    float railAhead = 0.36f;
};

struct Companion
{
    // Which side the companion walks on; that arm goes round.
    Side side = Side::Right;
    float distance = 0.40f;

    // Round the shoulders, or lower round the waist, so a pair can hold each
    // other.
    bool isRoundWaist = false;
};

struct ActivityInput
{
    Activity activity = Activity::Free;
    Furniture furniture;
    Companion companion;

    // Seconds into an activity that repeats.
    float seconds = 0.f;

    // From the gait.
    float groundLevel = 0.f;
    float walkAmount = 0.f;
    float armSwing = 0.f;
    float climbLean = 0.f;
};

// Whether the activity settles the legs itself instead of leaving them to walk.
bool usesOwnLegs(Activity activity);

LowerBodyTargets lowerBodyFor(const FigureSkeleton& skeleton,
                              const ActivityInput& input);

UpperBodyTargets upperBodyFor(const FigureSkeleton& skeleton,
                              const LowerBodyTargets& lower,
                              const ActivityInput& input);

// Whether there is something in the hands to draw.
bool hasProp(Activity activity);

// Where the prop is, in the figure's own frame, given the solved pose. Trays and
// baskets keep their up whatever the body does.
Frame propPlacement(const FigureSkeleton& skeleton,
                    const JointPlacements& joints,
                    Activity activity);
} // namespace MissingFigure
