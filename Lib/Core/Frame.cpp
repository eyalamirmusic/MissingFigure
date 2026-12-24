#include "Frame.h"

#include <cmath>

namespace MissingFigure
{
Frame Frame::fromUpAndForward(const Vec3& position,
                              const Vec3& up,
                              const Vec3& roughForward)
{
    auto unitUp = normalize(up);
    auto across = roughForward - unitUp * dot(roughForward, unitUp);

    if (lengthSquared(across) < 1.e-10f)
        across = anyPerpendicular(unitUp);

    return {position, unitUp, normalize(across)};
}

Frame Frame::fromRotation(const Vec3& position, const Quat& rotation)
{
    return fromUpAndForward(
        position, rotation * Vec3 {0.f, 1.f, 0.f}, rotation * Vec3 {0.f, 0.f, -1.f});
}

Frame Frame::at(const Vec3& position)
{
    auto result = Frame {};
    result.position = position;
    return result;
}

Vec3 Frame::right() const
{
    return cross(forward, up);
}

Vec3 Frame::pointToWorld(const Vec3& local) const
{
    return position + directionToWorld(local);
}

Vec3 Frame::pointToLocal(const Vec3& world) const
{
    return directionToLocal(world - position);
}

Vec3 Frame::directionToWorld(const Vec3& local) const
{
    return right() * local.x + up * local.y - forward * local.z;
}

Vec3 Frame::directionToLocal(const Vec3& world) const
{
    return {dot(world, right()), dot(world, up), -dot(world, forward)};
}

Vec3 Frame::pointAlong(float alongRight, float alongUp, float alongForward) const
{
    return pointToWorld({alongRight, alongUp, -alongForward});
}

Frame Frame::inverse() const
{
    return {pointToLocal({}),
            directionToLocal({0.f, 1.f, 0.f}),
            directionToLocal({0.f, 0.f, -1.f})};
}

Frame Frame::movedTo(const Vec3& newPosition) const
{
    return {newPosition, up, forward};
}

Frame Frame::turnedAbout(const Vec3& worldAxis, float radians) const
{
    auto turn = Quat::fromAxisAngle(worldAxis, radians);
    return fromUpAndForward(position, turn * up, turn * forward);
}

Frame Frame::orthonormalized() const
{
    return fromUpAndForward(position, up, forward);
}

Quat Frame::rotation() const
{
    return Quat::fromMat4(toMatrix());
}

Mat4 Frame::toMatrix() const
{
    auto sideways = right();
    auto result = Mat4 {};

    result.setColumn(0, {sideways.x, sideways.y, sideways.z, 0.f});
    result.setColumn(1, {up.x, up.y, up.z, 0.f});
    result.setColumn(2, {-forward.x, -forward.y, -forward.z, 0.f});
    result.setColumn(3, {position.x, position.y, position.z, 1.f});

    return result;
}

Frame operator*(const Frame& parent, const Frame& child)
{
    return Frame::fromUpAndForward(parent.pointToWorld(child.position),
                                   parent.directionToWorld(child.up),
                                   parent.directionToWorld(child.forward));
}

Frame interpolate(const Frame& from, const Frame& to, float amount)
{
    return Frame::fromRotation(lerp(from.position, to.position, amount),
                               slerp(from.rotation(), to.rotation(), amount));
}

bool nearlyEqual(const Frame& a, const Frame& b, float allowed)
{
    return nearlyEqual(a.position, b.position, allowed)
           && nearlyEqual(a.up, b.up, allowed)
           && nearlyEqual(a.forward, b.forward, allowed);
}

Vec3 anyPerpendicular(const Vec3& direction)
{
    auto helper =
        std::abs(direction.y) < 0.9f ? Vec3 {0.f, 1.f, 0.f} : Vec3 {1.f, 0.f, 0.f};

    return normalize(cross(direction, helper));
}

Quat rotationBetween(const Vec3& from, const Vec3& to)
{
    auto cosine = dot(from, to);

    if (cosine < -0.99999f)
        return Quat::fromAxisAngle(anyPerpendicular(from), pi);

    auto axis = cross(from, to);
    return normalize(Quat {axis.x, axis.y, axis.z, 1.f + cosine});
}
} // namespace MissingFigure
