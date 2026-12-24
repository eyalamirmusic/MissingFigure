#include "FigureBody.h"

#include "FigureBodyBuilder.h"

#include <cmath>

namespace MissingFigure
{
namespace
{
// A rigid motion as a unit dual quaternion, which blends without pinching a
// bent knee or a twisted wrist.
struct DualQuat
{
    Quat real;
    Quat dual;
};

DualQuat motionOf(const Quat& rotation, const Vec3& from, const Vec3& to)
{
    auto shift = to - rotation * from;
    auto dual =
        Quat {shift.x * 0.5f, shift.y * 0.5f, shift.z * 0.5f, 0.f} * rotation;
    return {rotation, dual};
}

void addScaled(Quat& sum, const Quat& value, float weight)
{
    sum.x += value.x * weight;
    sum.y += value.y * weight;
    sum.z += value.z * weight;
    sum.w += value.w * weight;
}

Quat scaled(const Quat& value, float factor)
{
    return {value.x * factor, value.y * factor, value.z * factor, value.w * factor};
}

struct RigidMotion
{
    explicit RigidMotion(const DualQuat& motion)
    {
        const auto& q = motion.real;
        const auto& d = motion.dual;

        across = {1.f - 2.f * (q.y * q.y + q.z * q.z),
                  2.f * (q.x * q.y + q.z * q.w),
                  2.f * (q.x * q.z - q.y * q.w)};
        up = {2.f * (q.x * q.y - q.z * q.w),
              1.f - 2.f * (q.x * q.x + q.z * q.z),
              2.f * (q.y * q.z + q.x * q.w)};
        back = {2.f * (q.x * q.z + q.y * q.w),
                2.f * (q.y * q.z - q.x * q.w),
                1.f - 2.f * (q.x * q.x + q.y * q.y)};

        auto twice = d.xyz() * q.w - q.xyz() * d.w + cross(q.xyz(), d.xyz());
        shift = twice * 2.f;
    }

    Vec3 turn(const Vec3& v) const
    {
        return {across.x * v.x + up.x * v.y + back.x * v.z,
                across.y * v.x + up.y * v.y + back.y * v.z,
                across.z * v.x + up.z * v.y + back.z * v.z};
    }

    Vec3 across;
    Vec3 up;
    Vec3 back;
    Vec3 shift;
};

float variation(std::uint32_t seed, std::uint32_t channel)
{
    auto bits = seed * 747796405u + channel * 2891336453u + 277803737u;
    bits = ((bits >> 16) ^ bits) * 0x45d9f3bu;
    bits = ((bits >> 16) ^ bits) * 0x45d9f3bu;
    bits = (bits >> 16) ^ bits;
    return (float) (bits & 0xffffu) / 32767.5f - 1.f;
}
} // namespace

FigureLook FigureLook::varied(std::uint32_t seed, std::uint32_t objectId)
{
    auto look = FigureLook {};
    look.stature += 0.07f * variation(seed, 0);
    look.girth += 0.07f * variation(seed, 1);
    look.skinTone += 0.04f * variation(seed, 2);
    look.topTone += 0.13f * variation(seed, 3);
    look.trouserTone += 0.11f * variation(seed, 4);
    look.shoeTone += 0.06f * variation(seed, 5);
    look.objectId = objectId;
    return look;
}

FigureBody::FigureBody(const FigureLook& look)
    : bones(look.stature)
{
    FigureBodyBuilder {look, bones}.buildInto(*this);
}

void FigureBody::deform(const FigurePose& pose, MeshData& mesh) const
{
    if (mesh.vertices.size() != rest.vertices.size()
        || mesh.indices.size() != rest.indices.size())
        mesh = rest;

    auto placed = bones.place(pose);
    auto motions = PerJoint<DualQuat> {};

    for (auto joint = 0; joint < jointCount; ++joint)
    {
        auto rotation = placed.rotations[joint];
        const auto& parent = motions[(int) parentOf((Joint) joint)].real;

        if (joint > 0 && dot(rotation, parent) < 0.f)
            rotation = scaled(rotation, -1.f);

        motions[joint] = motionOf(rotation,
                                  bones.restPosition((Joint) joint),
                                  placed.positions[joint]);
    }

    const auto* influence = influences.getVector().data();
    const auto* source = rest.vertices.getVector().data();
    auto* target = mesh.vertices.getVector().data();
    auto count = rest.vertices.size();

    for (auto index = 0; index < count; ++index)
    {
        const auto& weighting = influence[index];
        auto blended = motions[weighting.joints[0]];

        if (weighting.count > 1)
        {
            auto sum = DualQuat {{0.f, 0.f, 0.f, 0.f}, {0.f, 0.f, 0.f, 0.f}};

            for (auto slot = 0; slot < weighting.count; ++slot)
            {
                const auto& motion = motions[weighting.joints[slot]];
                addScaled(sum.real, motion.real, weighting.weights[slot]);
                addScaled(sum.dual, motion.dual, weighting.weights[slot]);
            }

            auto inverseLength = 1.f / std::sqrt(dot(sum.real, sum.real));
            blended = {scaled(sum.real, inverseLength),
                       scaled(sum.dual, inverseLength)};
        }

        auto motion = RigidMotion {blended};
        const auto& from = source[index];
        auto& to = target[index];

        to.position = motion.turn(from.position) + motion.shift;
        to.normal = motion.turn(from.normal);
        to.markDirection = motion.turn(from.markDirection);
    }
}
} // namespace MissingFigure
