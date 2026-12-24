#pragma once

#include "SurfaceForm.h"

#include <eacp/GPU/GPU.h>

#include <optional>

namespace MissingFigure
{
struct SceneBounds
{
    void include(const Vec3& point);

    bool isEmpty() const { return low.x > high.x; }
    Vec3 centre() const { return isEmpty() ? Vec3 {} : (low + high) * 0.5f; }
    float radius() const { return isEmpty() ? 1.f : length(high - low) * 0.5f; }

    Vec3 low {1.e9f, 1.e9f, 1.e9f};
    Vec3 high {-1.e9f, -1.e9f, -1.e9f};
};

struct IndexRange
{
    bool isEmpty() const { return count == 0; }

    int first = 0;
    int count = 0;
};

// The mesh's indices with every triangle of glass after the last that is not.
// Returns how many come before the glass.
int sortGlassLast(const MeshData& mesh, Vector<std::uint32_t>& sorted);

// A mesh that is uploaded once.
struct StaticMesh
{
    void upload(const MeshData& mesh);

    const eacp::GPU::Buffer& vertexBuffer() const { return *vertices; }
    const eacp::GPU::Buffer& indexBuffer() const { return *indices; }

    SceneBounds bounds;
    IndexRange opaque;
    IndexRange glass;

private:
    std::optional<eacp::GPU::Buffer> vertices;
    std::optional<eacp::GPU::Buffer> indices;
};

// A mesh that may change every frame. It goes round a few sets of buffers, and never
// writes to one that a frame still on the GPU may be reading.
class DynamicMesh
{
public:
    void upload(const MeshData& mesh);

    const eacp::GPU::Buffer& vertexBuffer() const
    {
        return *slots[current].vertices;
    }

    const eacp::GPU::Buffer& indexBuffer() const { return *slots[current].indices; }

    // Call for every frame that draws the mesh.
    void markDrawn();

    // How many it has ever made, replaced ones included.
    int buffersMade() const { return madeCount; }

    IndexRange opaque;
    IndexRange glass;

private:
    struct Slot
    {
        std::optional<eacp::GPU::Buffer> vertices;
        std::optional<eacp::GPU::Buffer> indices;
        std::uint64_t lastDrawnFrame = 0;
        bool wasDrawn = false;
    };

    int findFreeSlot();
    void write(std::optional<eacp::GPU::Buffer>& buffer,
               eacp::GPU::BufferUsage usage,
               const void* data,
               std::int64_t bytes);

    FormCache form;
    Vector<std::uint32_t> sortedIndices;
    Vector<Slot> slots;
    int current = 0;
    int madeCount = 0;
};
} // namespace MissingFigure
