#include "LizardPuff.h"

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
namespace
{
// Flat to the picture: x ahead of the snout, y above it, z to the right.
struct Stroke
{
    Vec3 start;
    Vec3 pull;
    Vec3 end;

    // When it begins, as a part of the whole breath.
    float begins;
};

constexpr Stroke strokes[] = {
    {{0.02f, 0.f, -0.03f}, {0.16f, 0.f, -0.05f}, {0.27f, 0.07f, -0.07f}, 0.f},
    {{0.02f, 0.f, 0.03f}, {0.17f, -0.02f, 0.05f}, {0.29f, 0.03f, 0.08f}, 0.03f},
    {{0.27f, 0.10f, -0.07f}, {0.24f, 0.26f, -0.06f}, {0.38f, 0.24f, -0.04f}, 0.14f},
    {{0.37f, 0.23f, -0.03f}, {0.47f, 0.33f, 0.f}, {0.52f, 0.19f, 0.03f}, 0.22f},
    {{0.51f, 0.19f, 0.04f}, {0.60f, 0.08f, 0.07f}, {0.44f, 0.05f, 0.08f}, 0.30f},
    {{0.36f, 0.13f, 0.f}, {0.43f, 0.19f, 0.01f}, {0.44f, 0.11f, 0.03f}, 0.36f}};

constexpr auto strokeCount = (int) std::size(strokes);
constexpr auto ringCount = 12;
constexpr auto sideCount = 4;
constexpr auto strokeRadius = 0.0065f;

// The part of the breath a stroke takes to be drawn, and to be taken up again.
constexpr auto drawingTime = 0.16f;
constexpr auto fadingStarts = 0.52f;

Vec3 pointOn(const Stroke& stroke, float along)
{
    return lerp(lerp(stroke.start, stroke.pull, along),
                lerp(stroke.pull, stroke.end, along),
                along);
}

int ringVertex(int stroke, int ring, int side)
{
    return (stroke * ringCount + ring) * sideCount + side % sideCount;
}
} // namespace

LizardPuff::LizardPuff(float tone, std::uint32_t objectId)
{
    for (auto stroke = 0; stroke < strokeCount; ++stroke)
    {
        for (auto ring = 0; ring < ringCount; ++ring)
            for (auto side = 0; side < sideCount; ++side)
            {
                auto vertex = MeshVertex {};
                vertex.surface = {(float) ring * 0.03f, (float) side * 0.01f};
                vertex.tone = tone;
                vertex.mediumId = (std::uint32_t) Medium::Paper;
                vertex.objectId = objectId;
                mesh.addVertex(vertex);
            }

        // The first and last rings are points, which close the stroke.
        for (auto ring = 0; ring + 1 < ringCount; ++ring)
            for (auto side = 0; side < sideCount; ++side)
            {
                auto a = (std::uint32_t) ringVertex(stroke, ring, side);
                auto b = (std::uint32_t) ringVertex(stroke, ring, side + 1);
                auto c = (std::uint32_t) ringVertex(stroke, ring + 1, side + 1);
                auto d = (std::uint32_t) ringVertex(stroke, ring + 1, side);

                if (ring + 2 < ringCount)
                    mesh.addTriangle(a, c, d);

                if (ring > 0)
                    mesh.addTriangle(a, b, c);
            }
    }

    update({}, 0.f);
}

const MeshData& LizardPuff::update(const Frame& snout, float age)
{
    auto progress = std::clamp(age / duration, 0.f, 1.f);
    auto right = snout.right();

    auto toWorld = [&](const Vec3& value)
    { return snout.forward * value.x + snout.up * value.y + right * value.z; };

    for (auto index = 0; index < strokeCount; ++index)
    {
        const auto& stroke = strokes[index];
        auto drawn = std::clamp((progress - stroke.begins) / drawingTime, 0.f, 1.f);
        auto taken = std::clamp(
            (progress - fadingStarts - stroke.begins * 0.7f) / 0.2f, 0.f, 1.f);
        auto drift = Vec3 {0.05f, 0.07f, 0.f} * (progress * stroke.begins * 2.f);

        for (auto ring = 0; ring < ringCount; ++ring)
        {
            auto inRing = (float) ring / (float) (ringCount - 1);
            auto along = taken + (std::max(drawn, taken) - taken) * inRing;
            auto isEnd = ring == 0 || ring == ringCount - 1;
            auto before = pointOn(stroke, along - 0.02f);
            auto after = pointOn(stroke, along + 0.02f);
            auto axis = normalize(toWorld(after - before));
            auto across = anyPerpendicular(axis);
            auto over = cross(axis, across);
            auto isGone = drawn <= taken;
            auto radius =
                isEnd || isGone
                    ? 0.f
                    : strokeRadius * (0.55f + 0.45f * std::sin(pi * inRing));
            auto centre = snout.position + toWorld(pointOn(stroke, along) + drift);

            for (auto side = 0; side < sideCount; ++side)
            {
                auto angle = twoPi * (float) side / (float) sideCount;
                auto outward = across * std::cos(angle) + over * std::sin(angle);
                auto& vertex = mesh.vertices[ringVertex(index, ring, side)];
                vertex.position = centre + outward * radius;
                vertex.normal = outward;
                vertex.markDirection = axis;
            }
        }
    }

    return mesh;
}
} // namespace MissingFigure
