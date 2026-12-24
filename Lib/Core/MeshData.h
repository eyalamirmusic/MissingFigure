#pragma once

#include "Frame.h"

#include <cstdint>

namespace MissingFigure
{
// What a surface is drawn as; picks the marks, not the tone.
enum class Medium : std::uint32_t
{
    Stone,
    Wood,
    Skin,
    Cloth,
    Scales,
    Glass,
    Paper,

    // Stone without joints between its blocks.
    PlainStone,
    Woodcut
};

struct SurfaceStyle
{
    float tone = 0.8f;
    Medium medium = Medium::Stone;
    std::uint32_t objectId = 0;
};

// Uploaded to the GPU as it is.
struct MeshVertex
{
    Vec3 position;
    Vec3 normal;

    // The unit tangent the hatching follows.
    Vec3 markDirection;

    // World units along the surface, fixed to the form so marks travel with it.
    Vec2 surface;

    // 0 black to 1 paper white.
    float tone = 1.f;
    std::uint32_t mediumId = 0;
    std::uint32_t objectId = 0;
};

// Triangles wound counter-clockwise seen from outside.
struct MeshData
{
    bool isEmpty() const { return indices.empty(); }
    int triangleCount() const { return indices.size() / 3; }

    // Returns the vertex's index.
    std::uint32_t addVertex(const MeshVertex& vertex);
    void addTriangle(std::uint32_t a, std::uint32_t b, std::uint32_t c);

    void append(const MeshData& other, const Frame& placement = {});

    Vector<MeshVertex> vertices;
    Vector<std::uint32_t> indices;
};

// A mesh from a renderer's or a place's list, drawn where `transform` puts it.
struct MeshInstance
{
    int meshIndex = 0;
    Frame transform;
};
} // namespace MissingFigure
