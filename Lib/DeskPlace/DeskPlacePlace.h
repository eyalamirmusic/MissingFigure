#pragma once

#include "DeskAnimals.h"
#include "DeskSite.h"

#include <Play/GuidedWalk.h>
#include <World/NamedViews.h>

#include <optional>

namespace MissingFigure
{
// The ground of deskSite() for a player who starts at the court's end as a person.
// Without its meshes, which DeskVisit draws.
PlayableSetup deskPlaceSetup();

// The desk to walk about on, among its animals.
class DeskVisit final : public Place
{
public:
    // With stops, walks them by itself while no key is held.
    explicit DeskVisit(const PlayableSetup& setup = deskPlaceSetup(),
                       const Vector<RouteStop>& stopsToReach = {});

    const PlaceMeshes& meshes() const override { return drawn; }
    void step(const PlayerInput& input, float seconds) override;
    void look(const Vec2& turnBy) override { player.look(turnBy); }
    void scaleDistance(float factor) override { player.scaleDistance(factor); }
    void setReducedRoll(bool isReduced) override
    {
        player.setReducedRoll(isReduced);
    }

    CameraView cameraView(float blend) const override;
    Frame listener(float blend) const override { return player.listener(blend); }
    Vector<MeshInstance> instances(float blend) const override;
    Vector<int> bendMeshes(float blend) override;
    Vector<WorldSound> takeSounds() override;
    Ambience ambience() const override { return player.ambience(); }

    const PlayablePlace& visitor() const { return player; }
    const DeskAnimals& inhabitants() const { return animals; }

    // True when there were no stops.
    bool isWalkDone() const { return !walk || walk->isDone(); }

private:
    // Where the walk goes on to, or out of the way of an animal it met head on:
    // each would wait for the other.
    Vec2 guided(float seconds);

    // Nobody looks round for a walk by itself, not even where it doubles back.
    void lookAhead(float seconds);

    // Takes up the walk from wherever that has led.
    void resumeWalk();
    void keepPlaceInWalk();

    float heldUp = 0.f;
    float givingWay = 0.f;

    // Of `stops`, the first on the patch last come to.
    int stopOnPatch = 0;
    Vector<RouteStop> stops;

    PlayablePlace player;
    DeskAnimals animals;
    DeskPace pace;
    std::optional<GuidedWalk> walk;

    PlaceMeshes drawn;
    int playerMeshes = 0;
    int roomMesh = 0;
};

// "desk", and "desk-walk", which walks by itself.
const Vector<NamedView>& deskplaceNamedViews();
} // namespace MissingFigure
