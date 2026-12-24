#pragma once

#include "Maths.h"

namespace MissingFigure
{
// The one light a scene is drawn by.
struct SceneLight
{
    // World space, toward the light. The light itself is never drawn.
    Vec3 towardLight {-0.45f, 0.8f, 0.4f};

    // What a surface facing away still shows of its tone.
    float shadowLevel = 0.3f;

    // From 0, where nothing keeps the light from anything else and forms are only
    // modelled by the way they turn, to 1, the full shadow of a sun.
    float shadowStrength = 1.f;

    // Metres over which a cast shadow's edge fades. The renderer limits it to what
    // its shadow map can blur.
    float shadowSoftness = 0.045f;
};
} // namespace MissingFigure
