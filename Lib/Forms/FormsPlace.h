#pragma once

#include "FormPlayer.h"
#include "FormsStages.h"

#include <Traversal/FollowFrame.h>
#include <World/OrbitCamera.h>

namespace MissingFigure
{
// One strip, walked straight on: a floor, the stretch where the person becomes a
// lizard, a cove, a wall whose relief grows shallow, a margin where the animal is
// flat ink, over the rolled top, and down the back to a yard as a solid animal.
struct FormsStrip
{
    FormsStrip();

    // Along the floor, in its own coordinates.
    static constexpr float changeStarts = -1.4f;
    static constexpr float changeEnds = 2.8f;

    // Up the front wall and down the back one.
    static constexpr float reliefShallows = 0.7f;
    static constexpr float allInk = 1.7f;

    BodyFields fields() const;
    MeshData mesh() const;

    static WalkerPose start() { return {"floor", {0.f, -3.f}}; }

    SurfaceNetwork network;
};

class FormsStudyPlace : public Place
{
public:
    enum class Watching
    {
        // From behind, by the body's own hints.
        Following,

        // Level with the body, from its left.
        Beside
    };

    explicit FormsStudyPlace(bool walksAlone = false,
                             Watching watchingToUse = Watching::Following);

    FormsStudyPlace(const FormsStudyPlace&) = delete;
    FormsStudyPlace& operator=(const FormsStudyPlace&) = delete;

    const PlaceMeshes& meshes() const override { return placeMeshes; }
    void step(const PlayerInput& input, float seconds) override;
    void look(const Vec2& turnBy) override;
    void scaleDistance(float factor) override;
    CameraView cameraView(float blend) const override;
    Vector<MeshInstance> instances(float blend) const override;
    Vector<int> bendMeshes(float blend) override;
    Frame listener(float blend) const override { return player.frame(blend); }
    void setReducedRoll(bool isReduced) override { follow.reducedRoll = isReduced; }
    Vector<WorldSound> takeSounds() override;

    const FormPlayer& body() const { return player; }

private:
    const FormsStrip strip;
    FormPlayer player;
    FollowFrame follow;
    FollowFrame followBefore;
    PlaceMeshes placeMeshes;
    Vector<WorldSound> sounds;

    bool isAlone;
    Watching watching;
    bool wasRetreatHeld = false;
    float lookPitch = 0.f;
    float zoom = 1.f;
};

// "forms-study", the same walked by itself and seen from beside, and the rows of
// stages.
const Vector<NamedView>& formsNamedViews();
} // namespace MissingFigure
