#pragma once

#include "Footing.h"
#include "PlayableSetup.h"
#include "PlayerOnFoot.h"

namespace MissingFigure
{
// The one who is steered: a walker with some weight, and the body on it.
class Player final : public PlayerOnFoot
{
public:
    // The network must outlive it.
    Player(const SurfaceNetwork& networkToUse,
           const WalkingPaces& pacesToUse,
           const WalkerPose& start,
           const FigureLook& look);

    // `wish` is in the world and at most 1 long. `others` are where people stand,
    // whom the player goes round.
    Travel step(const Vec3& wish, const Vector<Vec3>& others, float seconds);

    // The same with the ups of the others, who may have another gravity.
    Travel step(const Vec3& wish, const Vector<Frame>& others, float seconds);

    bool retreat() override;

    // After what the network holds has been replaced, given where the walker was:
    // whether there is still ground in the same place, and onto it.
    bool hasGround(const Frame& before) const;
    void findGround(const Frame& before);

    void leaveGround() override { treading.start(walking.frame(), velocity); }
    void treadAir(float seconds) override { treading.step(body, seconds); }
    void standInAir() override { treading.stand(body); }
    bool comeDown(const Frame& where) override;
    void standStill() override;

    const Walker& walker() const override { return walking; }
    Frame placement() const override { return walking.frame(); }
    const Figure& figure() const { return body; }
    const FigurePose& walkingPose() const override { return body.pose(); }
    float speed() const override { return length(velocity); }
    bool canTakeOff() const override { return true; }

    // Metres a second gained or lost in a second.
    static constexpr float acceleration = 3.2f;

private:
    Vec3 roundOthers(const Vec3& heading, const Vector<Frame>& others) const;
    Footing footing() const;

    const SurfaceNetwork* network;
    const WalkingPaces* paces;
    Walker walking;
    Figure body;

    // In the world, across the walker's up.
    Vec3 velocity;
    Treading treading;
};
} // namespace MissingFigure
