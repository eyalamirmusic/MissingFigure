#pragma once

#include "GuidedWalk.h"

#include <World/NamedViews.h>

namespace MissingFigure
{
// A floor with a stair up to a landing, and a cove bending up into a wall that is
// itself walked on. Four people live there. For trying out what every place shares.
PlayableSetup playStudySetup();

// Up the stair and back, then over the cove, about on the wall and home again.
const Vector<RouteStop>& playStudyWalk();

// The same with a player who is a person at the start and a lizard by the stair, and
// a walk there and back.
PlayableSetup playStudyFormsSetup();
const Vector<RouteStop>& playStudyFormsWalk();

class PlayStudyPlace final : public PlayablePlace
{
public:
    PlayStudyPlace();
};

// "play-study", "play-study-lizard" and "play-flight", and each with "-walk", going by
// itself.
const Vector<NamedView>& playNamedViews();
} // namespace MissingFigure
