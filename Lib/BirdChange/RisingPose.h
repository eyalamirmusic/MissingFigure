#pragma once

#include <BirdForm/BirdPose.h>
#include <Figures/Skeleton.h>

namespace MissingFigure
{
// The person on the way to lying along the bird: the arms go up and out while they
// still stand, then the body leans forward from the shoulders and the legs trail.
struct RisingPose
{
    FigurePose person;

    // The bird as this body carries it, upright along the back until it leans.
    Frame bird;

    // Radians the bird's neck is bent down, so that it looks ahead all the while.
    float neckBend = 0.f;
};

// `stage` runs 0, exactly `walk`, to 1, where the body lies along `birdFrame`.
RisingPose poseOnTheWayUp(const FigureSkeleton& skeleton,
                          const FigurePose& walk,
                          const Frame& birdFrame,
                          const BirdPose& birdPose,
                          float birdLength,
                          float stage);
} // namespace MissingFigure
