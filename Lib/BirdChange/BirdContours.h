#pragma once

#include <BirdForm/BirdModel.h>
#include <Forms/BodyContours.h>

namespace MissingFigure
{
// The person and the bird with one line drawn round each, parting back from belly:
// from the face along the left of the neck, down the thumb's side of the arm, round
// the fingers and home along the little one's, down the flank and the outside of the
// left leg, round the shoe, up its inside to the fork, and back on the right. On the
// bird that is its outline from the beak, the arm the whole wing and each leg one
// half of the tail.
struct PersonAndBird
{
    SkinToMatch person;
    SkinToMatch bird;
};

// `person` stands at rest.
PersonAndBird matchPersonAndBird(const WeldedMesh& person,
                                 const FigureSkeleton& skeleton,
                                 const BirdSkin& bird,
                                 float birdLength);
} // namespace MissingFigure
