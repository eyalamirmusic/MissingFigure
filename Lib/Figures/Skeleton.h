#pragma once

#include <Core/Frame.h>

namespace MissingFigure
{
enum class Side
{
    Left,
    Right
};

constexpr Side otherSide(Side side)
{
    return side == Side::Left ? Side::Right : Side::Left;
}

// Along the figure's own right.
constexpr float signOf(Side side)
{
    return side == Side::Left ? -1.f : 1.f;
}

// Parents come before their children, and each left joint just before its right.
enum class Joint
{
    Pelvis,
    Spine,
    Chest,
    Neck,
    Head,
    LeftClavicle,
    RightClavicle,
    LeftUpperArm,
    RightUpperArm,
    LeftForearm,
    RightForearm,
    LeftHand,
    RightHand,
    LeftFingers,
    RightFingers,
    LeftFingertips,
    RightFingertips,
    LeftThumb,
    RightThumb,
    LeftThigh,
    RightThigh,
    LeftShin,
    RightShin,
    LeftFoot,
    RightFoot,
    LeftToes,
    RightToes
};

constexpr int jointCount = 27;

template <typename Value>
using PerJoint = Array<Value, jointCount>;

template <typename Value>
using PerSide = Array<Value, 2>;

constexpr Joint jointOn(Side side, Joint leftJoint)
{
    return (Joint) ((int) leftJoint + (int) side);
}

Joint parentOf(Joint joint);

// Where every joint is, in the figure's own frame.
struct JointPlacements
{
    const Vec3& position(Joint joint) const { return positions[(int) joint]; }
    const Quat& rotation(Joint joint) const { return rotations[(int) joint]; }
    Frame frame(Joint joint) const;

    PerJoint<Vec3> positions;
    PerJoint<Quat> rotations;
};

// Each rotation is about its joint and relative to its parent; all identity is the
// rest pose the body is modelled in, standing with the arms held a little out.
struct FigurePose
{
    Quat& rotation(Joint joint) { return rotations[(int) joint]; }
    const Quat& rotation(Joint joint) const { return rotations[(int) joint]; }

    bool operator==(const FigurePose&) const = default;

    PerJoint<Quat> rotations;

    // From where the pelvis rests.
    Vec3 pelvisOffset;
};

FigurePose interpolate(const FigurePose& from, const FigurePose& to, float amount);

// The rest positions, in a frame on the ground between the feet: +x right, +y up,
// -z the way the figure faces.
class FigureSkeleton
{
public:
    static constexpr float defaultStature = 1.7f;

    explicit FigureSkeleton(float statureToUse = defaultStature);

    const Vec3& restPosition(Joint joint) const { return rest[(int) joint]; }
    float boneLength(Joint from, Joint to) const;

    JointPlacements place(const FigurePose& pose) const;

    // Down the arm at rest, and the way the elbow's hinge points.
    Vec3 restArmDirection(Side side) const;
    Vec3 restArmHinge(Side side) const;

    float stature() const { return height; }

    // 1 for the default stature.
    float scale() const { return height / defaultStature; }

    // From the point of the sole under the ankle.
    float ankleHeight() const { return 0.085f * scale(); }
    float heelLength() const { return 0.045f * scale(); }
    float ballLength() const { return 0.135f * scale(); }
    float ballHeight() const { return 0.02f * scale(); }

    float legLength() const;
    float armLength() const;

private:
    float height;
    PerJoint<Vec3> rest;
};
} // namespace MissingFigure
