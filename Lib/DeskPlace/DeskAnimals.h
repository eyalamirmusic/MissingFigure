#pragma once

#include <Reptiles/ReptilesPlace.h>

#include <optional>

namespace MissingFigure
{
// The animals of the print on their round, at the size of deskSite(), with someone
// among them for whom they wait.
class DeskAnimals
{
public:
    DeskAnimals();

    // Once, with the list that bend() and addInstances() are then about.
    void addMeshes(Vector<MeshData>& meshes);

    // `visitor` is on the ground under the player's body, who is this much a lizard.
    void step(const Frame& visitor, float form, float seconds);

    // For animals on their own.
    void step(float seconds);

    // The visitor's wish without what would take them into an animal. Whoever walks at
    // one that comes towards them goes round it, or steps aside to let it by. Where the
    // ground is too narrow for that the animal goes back, for as long as they keep
    // walking at it, and they follow the round to where it is wide enough. Unless they
    // see to all that themselves.
    enum class Meeting
    {
        GivesWay,
        OnlyStops
    };

    Vec3 wayPast(const Frame& visitor,
                 float form,
                 const Vec3& wish,
                 Meeting meeting = Meeting::GivesWay) const;

    // The least room between the visitor and any animal, in metres.
    float roomLeft(const Frame& visitor, float form) const;

    // Along the ground, straight away from the nearest of them. Unit length.
    Vec3 wayFromNearest(const Frame& visitor, float form) const;

    // Whether the nearest of them is on its way where the visitor faces.
    bool goesAlong(const Frame& visitor, float form) const;

    // Returns the indices of the meshes that changed.
    Vector<int> bend(Vector<MeshData>& meshes);
    void addInstances(Vector<MeshInstance>& instances) const;

    void addSounds(Vector<WorldSound>& sounds);

    const ReptileCompany& company() const { return desk.company(); }

private:
    // Towards where an animal gets by, or against the round to where there is such a
    // place. Unit length or less.
    std::optional<Vec3> wayAside(const Frame& visitor, double along) const;
    Vec3 wayAgainstRound(const Frame& visitor, double along) const;

    ReptilesPlace desk;
    int firstMesh = 0;

    // Whom wayPast() has asked to go back, and for how many seconds more, so that it
    // does not waver.
    mutable int askedBack = -1;
    mutable float askedBackFor = 0.f;

    // The same for stepping aside, and which PassingPlace and side that is.
    mutable double placeTaken = 0.0;
    mutable int sideTaken = 0;
    mutable bool isBeside = false;
    mutable float asideFor = 0.f;
};
} // namespace MissingFigure
