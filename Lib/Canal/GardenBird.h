#pragma once

#include <Core/MeshData.h>
#include <World/WorldSound.h>

namespace MissingFigure
{
// The relief bird under the garden. It leaves its arch when somebody comes near, out
// through the arcade, along the canal and into the fields. Where it is and how its
// wings are held follow only from the seconds since it let go of the wall.
class GardenBird
{
public:
    // Seconds from the wall to out of sight.
    static constexpr float flight = 27.f;

    static Frame frameAt(float seconds);

    // canalLayout().bird with its wings as they are held then; empty once gone.
    static MeshData meshAt(float seconds);

    // The player's feet, in the canal's coordinates.
    void step(const Vec3& player, float seconds);

    bool isAway() const { return elapsed > 0.f; }
    bool isGone() const { return elapsed >= flight; }

    // Its shape or place changed in the last step.
    bool isMoving() const { return elapsed != elapsedBefore; }

    // Of the last step: coming off the wall, and each stroke of its wings.
    void addSounds(Vector<WorldSound>& sounds) const;

    // Left before, as in a game gone on with: only its arch is there.
    void setGone() { elapsed = elapsedBefore = flight; }

    // Leaves by itself, for pictures.
    void leave() { isCalled = true; }

    Frame frame(float blend = 1.f) const { return frameAt(secondsAt(blend)); }
    MeshData mesh(float blend = 1.f) const { return meshAt(secondsAt(blend)); }

private:
    float secondsAt(float blend) const
    {
        return elapsedBefore + (elapsed - elapsedBefore) * blend;
    }

    float elapsed = 0.f;
    float elapsedBefore = 0.f;
    bool isCalled = false;
};
} // namespace MissingFigure
