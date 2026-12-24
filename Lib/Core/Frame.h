#pragma once

#include "Maths.h"

namespace MissingFigure
{
// A rigid placement. Local axes are +x right, +y up, -z forward, so the default
// frame is the identity. `up` and `forward` are kept orthonormal by the makers.
struct Frame
{
    // Keeps `up` exactly and turns `forward` into the plane across it.
    static Frame fromUpAndForward(const Vec3& position,
                                  const Vec3& up,
                                  const Vec3& roughForward);

    static Frame fromRotation(const Vec3& position, const Quat& rotation);

    static Frame at(const Vec3& position);

    Vec3 right() const;

    Vec3 pointToWorld(const Vec3& local) const;
    Vec3 pointToLocal(const Vec3& world) const;
    Vec3 directionToWorld(const Vec3& local) const;
    Vec3 directionToLocal(const Vec3& world) const;

    // The world point this far along right, up and forward.
    Vec3 pointAlong(float alongRight, float alongUp, float alongForward) const;

    // inverse().pointToWorld(p) is pointToLocal(p).
    Frame inverse() const;

    Frame movedTo(const Vec3& newPosition) const;
    Frame turnedAbout(const Vec3& worldAxis, float radians) const;
    Frame orthonormalized() const;

    Quat rotation() const;
    Mat4 toMatrix() const;

    bool operator==(const Frame&) const = default;

    Vec3 position;
    Vec3 up {0.f, 1.f, 0.f};
    Vec3 forward {0.f, 0.f, -1.f};
};

// (parent * child).pointToWorld(p) is parent.pointToWorld(child.pointToWorld(p)).
Frame operator*(const Frame& parent, const Frame& child);

Frame interpolate(const Frame& from, const Frame& to, float amount);

bool nearlyEqual(const Frame& a, const Frame& b, float allowed = 1.e-4f);

// Any unit vector across `direction`.
Vec3 anyPerpendicular(const Vec3& direction);

// The shortest turn taking one unit vector onto another.
Quat rotationBetween(const Vec3& from, const Vec3& to);
} // namespace MissingFigure
