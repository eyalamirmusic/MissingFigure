#pragma once

#include "FollowCamera.h"

#include <Forms/PlayerBody.h>

namespace MissingFigure
{
// Makes a FollowCamera, which is meant for a person, suit a body that is lower and
// wants to be seen from nearer, as that body changes.
class BodyFraming
{
public:
    explicit BodyFraming(const CameraHints& hints);

    // How far off to begin with, given the distance for a person.
    static float distanceFor(const CameraHints& hints, float personDistance);

    // Where a person would stand for the camera to look at this body.
    static Frame seen(const Frame& body, const CameraHints& hints);

    // Before the camera's own step.
    void step(FollowCamera& camera,
              const CameraHints& hints,
              const PlayerInput& input,
              float seconds);

    // The player's own wish, on top.
    void scaleDistance(FollowCamera& camera, float factor);

private:
    void apply(FollowCamera& camera);

    float startDistance;
    float bodyScale = 1.f;
    float ownScale = 1.f;

    // What the camera has been asked for so far.
    float applied = 1.f;

    // While the camera may be in a study it takes a distance for the study's.
    float sinceStudy = 1.e3f;
};
} // namespace MissingFigure
