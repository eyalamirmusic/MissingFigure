#pragma once

#include "CanalLayout.h"
#include "CanalPuzzle.h"
#include "GardenBird.h"

#include <Play/GuidedWalk.h>

namespace MissingFigure
{
// The moving parts of canalPlayableSetup(), in order. The sheet and its detail are in
// canalSpanPanel().frame(), which they keep.
namespace CanalPart
{
constexpr auto panelSheet = 0;
constexpr auto panelDetail = 1;
constexpr auto wheel = 2;
constexpr auto bird = 3;
} // namespace CanalPart

// Its inhabitants, in order.
namespace CanalPerson
{
constexpr auto sackCarrier = 0;
constexpr auto quayLeaner = 1;
constexpr auto benchReader = 2;
constexpr auto trayAttendant = 3;
} // namespace CanalPerson

// The canal on foot: its people, its sounds, and what the camera stays out of.
PlayableSetup canalPlayableSetup(bool spanBuilt);

// Everything solid; the panel is the folded sheet or the finished stair.
Vector<CameraObstacle> canalObstacles(bool spanBuilt);
// The attendant's way: round by the mill, or over the span.
Vector<RouteStop> canalTrayRoute(bool spanBuilt);

// A stop at a world point.
RouteStop canalStop(const std::string& patch, const Vec3& place);

// Over the bridge and behind the mill to the worn tread and, once the span is built,
// back across it to the start.
Vector<RouteStop> canalTour(bool spanBuilt);

// From the towpath onto the finished span, down beside it to the landing under its
// last tread, and into the room under the garden, up to its birds.
Vector<RouteStop> canalGardenTour();

// From the towpath over the bridge into the yard's shed, up to its inner door, and
// out into the yard again.
Vector<RouteStop> canalShedTour();

class PlayableCanal final : public PlayablePlace
{
public:
    // Walks the tour by itself while no key is held.
    explicit PlayableCanal(bool startsBuilt, const Vector<RouteStop>& tour = {});

    void step(const PlayerInput& input, float seconds) override;
    CameraView cameraView(float blend) const override;
    Vector<int> bendMeshes(float blend) override;

    // Also shortens the fold, at any time, to the same end.
    void setReducedRoll(bool isReduced) override;

    // Its people, the span and the bird.
    Vector<WorldSound> takeSounds() override;

    // The water is loudest at the wheel.
    Ambience ambience() const override;

    // Walks to the panel and builds the span by itself while no key is held.
    void solveByItself();
    bool isSolving() const { return solving && !solving->isDone(); }

    // None when the span was there from the start.
    const CanalPuzzle* missingSpan() const { return puzzle.get(); }

    // The span at any point of its fold, 0 to 1. To be looked at only.
    void showFold(float fold, bool isImpressed);

    // Shows the finished span and opens it to everyone, wherever they are but on the
    // panel. The puzzle does so by itself.
    bool finishSpan();
    bool isSpanBuilt() const { return !puzzle || puzzle->isBuilt(); }

    // It leaves when the player comes into the room under the garden.
    const GardenBird& gardenBird() const { return bird; }

private:
    PlayableCanal(OwningPointer<CanalPuzzle> puzzleToPlay,
                  const Vector<RouteStop>& tour);

    OwningPointer<CanalPuzzle> puzzle;
    GuidedWalk walk;
    std::optional<CanalPuzzleWalk> solving;
    GardenBird bird;
    Vector<WorldSound> birdSounds;

    // As last drawn.
    float shownFold = 0.f;
    bool isShownImpressed = false;
    bool isBirdShownGone = false;
};

OwningPointer<PlayableCanal> makePlayableCanal(bool spanBuilt);
} // namespace MissingFigure
