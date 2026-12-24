#include "UploadedMesh.h"

#include <algorithm>

namespace MissingFigure
{
using namespace eacp::GPU;

void SceneBounds::include(const Vec3& point)
{
    low = {std::min(low.x, point.x),
           std::min(low.y, point.y),
           std::min(low.z, point.z)};
    high = {std::max(high.x, point.x),
            std::max(high.y, point.y),
            std::max(high.z, point.z)};
}

int sortGlassLast(const MeshData& mesh, Vector<std::uint32_t>& sorted)
{
    auto isGlass = [&](int index)
    {
        const auto& vertex = mesh.vertices[(int) mesh.indices[index]];
        return vertex.mediumId == (std::uint32_t) Medium::Glass;
    };

    sorted.clear();
    sorted.reserve(mesh.indices.size());

    auto addTriangles = [&](bool wantsGlass)
    {
        for (auto index = 0; index + 2 < mesh.indices.size(); index += 3)
            if (isGlass(index) == wantsGlass)
                for (auto corner = 0; corner < 3; ++corner)
                    sorted.add(mesh.indices[index + corner]);
    };

    addTriangles(false);
    auto opaqueCount = sorted.size();
    addTriangles(true);

    return opaqueCount;
}

void StaticMesh::upload(const MeshData& mesh)
{
    auto sorted = Vector<std::uint32_t> {};
    auto opaqueCount = sortGlassLast(mesh, sorted);

    opaque = {0, opaqueCount};
    glass = {opaqueCount, sorted.size() - opaqueCount};
    bounds = {};

    for (const auto& vertex: mesh.vertices)
        bounds.include(vertex.position);

    if (sorted.empty())
        return;

    auto& device = Device::shared();
    vertices.emplace(device.makeBuffer(describeForm(mesh, FormDetail::Full),
                                       BufferUsage::Vertex));
    indices.emplace(device.makeBuffer(sorted, BufferUsage::Index));
}

void DynamicMesh::upload(const MeshData& mesh)
{
    if (form.update(mesh))
    {
        auto opaqueCount = sortGlassLast(mesh, sortedIndices);
        opaque = {0, opaqueCount};
        glass = {opaqueCount, sortedIndices.size() - opaqueCount};
    }

    if (sortedIndices.empty())
        return;

    current = findFreeSlot();

    const auto& described = form.vertices();
    write(slots[current].vertices,
          BufferUsage::Vertex,
          described.data(),
          (std::int64_t) described.size() * (std::int64_t) sizeof(FormVertex));
    write(slots[current].indices,
          BufferUsage::Index,
          sortedIndices.data(),
          (std::int64_t) sortedIndices.size()
              * (std::int64_t) sizeof(std::uint32_t));
    slots[current].wasDrawn = false;
}

void DynamicMesh::markDrawn()
{
    slots[current].lastDrawnFrame = Device::shared().frameIndex();
    slots[current].wasDrawn = true;
}

int DynamicMesh::findFreeSlot()
{
    auto frame = Device::shared().frameIndex();

    for (auto index = 0; index < slots.size(); ++index)
    {
        const auto& slot = slots[index];

        if (!slot.wasDrawn
            || slot.lastDrawnFrame + StreamingBuffers::framesInFlight <= frame)
            return index;
    }

    slots.create();
    return slots.size() - 1;
}

void DynamicMesh::write(std::optional<Buffer>& buffer,
                        BufferUsage usage,
                        const void* data,
                        std::int64_t bytes)
{
    if (!buffer || buffer->size() < bytes)
    {
        // Room to grow, but none on the first go: most meshes never do.
        auto room = buffer ? bytes + bytes / 2 : bytes;
        buffer.emplace(
            Device::shared(), nullptr, room, usage, BufferStorage::Streaming);
        ++madeCount;
    }

    // findFreeSlot() has seen to it that no frame reads this any more.
    buffer->updateUnordered(data, bytes);
}
} // namespace MissingFigure
