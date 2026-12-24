#pragma once

#include <Core/MeshData.h>

#include <cstdint>

namespace MissingFigure
{
// The same numbers from the same seed on every machine.
class GardenRandom
{
public:
    explicit GardenRandom(std::uint32_t seed);

    // From 0 up to, but not including, 1.
    float next();
    float between(float low, float high);
    Vec3 direction();

private:
    std::uint32_t state;
};

// A point in a piece's own frame.
inline Vec3 localPoint(float alongRight, float alongUp, float alongForward)
{
    return {alongRight, alongUp, -alongForward};
}

using ClosedRing = Vector<Vec3>;

// Skins rings of equal size, each counter-clockwise seen from the last, and caps
// both ends. Rounds the shading except across sharp turns.
void addRings(MeshData& mesh,
              const Vector<ClosedRing>& rings,
              const SurfaceStyle& style);

// Turns (radius, height) pairs, run from the foot up, about the frame's up.
void addLathe(MeshData& mesh,
              const Frame& base,
              const Vector<Vec2>& profile,
              int sides,
              const SurfaceStyle& style);

void addTaperedTube(MeshData& mesh,
                    const Vector<Vec3>& points,
                    const Vector<float>& radii,
                    int sides,
                    const SurfaceStyle& style);

// A convex (right, forward) outline, counter-clockwise seen from above, between two
// heights. Marks follow `grain`, in the same two axes.
void addSlab(MeshData& mesh,
             const Frame& frame,
             const Vector<Vec2>& outline,
             float bottom,
             float top,
             const SurfaceStyle& style,
             const Vec2& grain = {1.f, 0.f});

// The band between two (right, up) paths of equal length, both clockwise seen from
// behind the frame, from `near` to `far` along forward.
struct UprightBand
{
    Vector<Vec2> outer;
    Vector<Vec2> inner;
    float near = 0.f;
    float far = 0.1f;
    bool isClosed = false;
};

void addUprightBand(MeshData& mesh,
                    const Frame& frame,
                    const UprightBand& band,
                    const SurfaceStyle& style);

struct Leaf
{
    Vec3 base;
    Vec3 direction;
    Vec3 roughNormal;
    float length = 0.1f;
    float width = 0.05f;

    // A rounder outline for leaves seen close to.
    bool isDetailed = false;
};

// A thin closed solid.
void addLeaf(MeshData& mesh, const Leaf& leaf, const SurfaceStyle& style);
} // namespace MissingFigure
