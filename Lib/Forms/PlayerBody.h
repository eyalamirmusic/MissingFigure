#pragma once

#include <Core/MeshData.h>
#include <Lizard/LizardEmergence.h>
#include <Traversal/Walker.h>

#include <functional>

namespace MissingFigure
{
// A value the place gives to every point that can be walked on, 0 to 1 and without
// steps.
using SurfaceField = std::function<float(const SurfacePoint&)>;

struct BodyFields
{
    float changeAt(const SurfacePoint& point) const
    {
        return change ? change(point) : 0.f;
    }

    float flatnessAt(const SurfacePoint& point) const
    {
        return flatness ? flatness(point) : 0.f;
    }

    // 0 a person, 1 a lizard. Everywhere 0 when there is none.
    SurfaceField change;

    // 0 solid, 1 a drawing in ink. Felt by each part of the animal where it is.
    SurfaceField flatness;
};

// What suits the body it is now, for whoever holds the camera. Ease nothing: it
// already changes with where the body is.
struct CameraHints
{
    // Over the ground, of what to look at.
    float focusHeight = 1.35f;
    float distance = 3.6f;

    // Radians, down below zero.
    float pitch = radians(-14.f);
};

struct BodyPlant
{
    // A shoe or hind foot, a hand or forefoot.
    LizardLimb limb = LizardLimb::LeftFore;
    Vec3 position;

    // 0 to 1, as loud as it should be; and whether it is still a shoe.
    float strength = 1.f;
    bool isShoe = false;
};

// Whatever the player is at present, steered over a network. Something to draw,
// something to follow, and the same left hand throughout.
class PlayerBody
{
public:
    virtual ~PlayerBody() = default;

    // `wish` is in the world and at most 1 long. Never draws or bends anything.
    virtual Travel step(const Vec3& wish, float seconds) = 0;

    // Back to the last place that was not on a curve. False when already there.
    virtual bool retreat() = 0;

    virtual const Walker& walker() const = 0;

    // On the ground under the body; `blend` from the last step but one to the last.
    virtual Frame frame(float blend) const = 0;
    virtual CameraHints cameraHints(float blend) const = 0;

    // Adds the meshes it will ever be drawn with. Once, before the rest.
    virtual void addMeshes(Vector<MeshData>& meshes) = 0;

    // Bends the one in use to where it is, and gives its index, or -1 when it was
    // there already. Allocates nothing.
    virtual int bend(float blend, Vector<MeshData>& meshes) = 0;

    // As last bent.
    virtual void addInstances(Vector<MeshInstance>& instances) const = 0;

    // From the last step.
    virtual Span<const BodyPlant> footPlants() const = 0;

    // Under the middle of the body: 0 solid, 1 ink.
    virtual float flatness() const = 0;

    // 0 a person, 1 a lizard.
    virtual float change() const = 0;

    // Where the left hand or forefoot is, up out of the ground: the marked one,
    // which is the left one in every form and on every face of a sheet.
    virtual Frame leftForefoot() const = 0;
};
} // namespace MissingFigure
