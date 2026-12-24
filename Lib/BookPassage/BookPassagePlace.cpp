#include "BookPassagePlace.h"

#include <Play/GuidedWalk.h>

namespace MissingFigure
{
PlayableSetup bookPassageSetup()
{
    const auto& passage = bookPassage();

    auto setup = PlayableSetup {};
    setup.staticMesh = passage.mesh;
    setup.network = passage.network;
    setup.cameraObstacles = passage.cameraObstacles;
    setup.start = {"passage.landing", {}, {0.f, 1.f}};

    // From outside the turn, with both ends in the picture.
    auto middle = passageSection(passageLength * 0.5f);
    setup.openingCamera.setBase(
        {middle.pointAlong(1.f, 0.9f, 0.f), middle.up, middle.right()});
    setup.openingCamera.setYawAndPitch(0.f, radians(-20.f));
    setup.openingCamera.setDistance(15.f);

    setup.ambience.room = 0.35f;
    return setup;
}

const Vector<NamedView>& bookpassageNamedViews()
{
    static const auto views = Vector<NamedView> {
        {"book-passage",
         "A flight of stairs that turns, along its length, into a book's pages",
         [] {
             return OwningPointer<Place> {new PlayablePlace {bookPassageSetup()}};
         }},
        {"book-passage-walk",
         "The same, walked through by itself",
         []
         {
             return OwningPointer<Place> {
                 new GuidedPlace {bookPassageSetup(), passageWalk()}};
         }}};

    return views;
}
} // namespace MissingFigure
