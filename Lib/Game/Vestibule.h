#pragma once

#include <Play/CameraObstacle.h>
#include <Traversal/SurfaceNetwork.h>

#include <string>
#include <string_view>

namespace MissingFigure
{
// What one end of a vestibule is like.
struct VestibuleDoor
{
    // The patches at this end are "<name>.vestibule.*", which is saved. No two doors of
    // the whole game share a name.
    std::string name;

    float height = 1.9f;
    float halfWidth = 0.525f;

    // How far inside the place's own opening the jambs stand, and how much wider and
    // higher they are, for an opening that has a surround of its own.
    float setBack = 0.004f;
    float clearance = 0.f;

    // Metres out of the door in which the place is cut away too.
    float cutBeyond = 0.05f;

    // The camera may come this much closer to a low lintel than to anything else, or
    // it would have to go through the door inside the player's head.
    float lintelLeeway = 0.f;

    // A door of boards, standing open against the wall inside.
    bool hasLeaf = false;
};

struct VestibuleStyle
{
    SurfaceStyle walls {.tone = 0.5f, .objectId = 950};
    SurfaceStyle floor {.tone = 0.62f, .objectId = 951};
    SurfaceStyle ceiling {.tone = 0.4f, .objectId = 952};
};

// The closed passage between two places. It is the same in both of them and turns
// twice, so from its middle neither end can be seen and the place around it can be
// exchanged.
//
// Its frame is on the ground in the near doorway, facing out of the near place. It
// goes onward, then to the left, then onward again to the far door.
class Vestibule
{
public:
    enum class End
    {
        Near,
        Far
    };

    Vestibule() = default;
    Vestibule(const VestibuleDoor& nearDoor,
              const VestibuleDoor& farDoor,
              const VestibuleStyle& styleToUse = {});

    const VestibuleDoor& door(End end) const { return doors[(int) end]; }

    // The length of the stretch to the left, and what is met at its middle.
    static constexpr float turnLength = 4.2f;
    static constexpr float middle = turnLength * 0.5f;

    // From one door to the other.
    static constexpr float onwardLength = 4.8f;

    // The frame, from someone's place in front of the far door, facing out of the
    // passage.
    static Frame fromFarDoor(const Frame& outsideDoor, float distanceToDoor);

    // Metres to the left of the near door.
    static float leftOf(const Frame& vestibule, const Vec3& point);

    MeshData mesh() const;
    void addObstacles(Vector<CameraObstacle>& obstacles, const Frame& at) const;

    // Cuts the passage out of whatever stands there.
    void cutOut(MeshData& mesh, const Frame& at) const;
    void cutOut(Vector<CameraObstacle>& obstacles, const Frame& at) const;

    // Adds the half that belongs to one end, joined to a floor of its place.
    // False when that floor has no straight edge along the door.
    bool addGround(SurfaceNetwork& ground,
                   End end,
                   const Frame& at,
                   const std::string& floor) const;

    // Both halves of the turn, each where it is in its own place, joined in the
    // middle. They have the numbers they have in the grounds of the two places, which
    // is what a changing player needs to go from one to the other.
    SurfaceNetwork middleGround(const SurfaceNetwork& nearGround,
                                const Frame& inNear,
                                const SurfaceNetwork& farGround,
                                const Frame& inFar) const;

    // Whether a patch is in any vestibule, or at this end of this one.
    static bool isInside(std::string_view patch);
    bool isAt(End end, std::string_view patch) const;

private:
    std::string patchId(End end, std::string_view part) const;
    void addTurn(SurfaceNetwork& ground, End end, const Frame& at) const;

    Array<VestibuleDoor, 2> doors;
    VestibuleStyle style;
};
} // namespace MissingFigure
