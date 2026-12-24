#include "MeshData.h"

namespace MissingFigure
{
std::uint32_t MeshData::addVertex(const MeshVertex& vertex)
{
    vertices.add(vertex);
    return (std::uint32_t) vertices.size() - 1;
}

void MeshData::addTriangle(std::uint32_t a, std::uint32_t b, std::uint32_t c)
{
    indices.add(a);
    indices.add(b);
    indices.add(c);
}

void MeshData::append(const MeshData& other, const Frame& placement)
{
    auto firstVertex = (std::uint32_t) vertices.size();
    auto vertexCount = other.vertices.size();
    auto indexCount = other.indices.size();

    for (auto index = 0; index < vertexCount; ++index)
    {
        auto vertex = other.vertices[index];
        vertex.position = placement.pointToWorld(vertex.position);
        vertex.normal = placement.directionToWorld(vertex.normal);
        vertex.markDirection = placement.directionToWorld(vertex.markDirection);
        vertices.add(vertex);
    }

    for (auto index = 0; index < indexCount; ++index)
        indices.add(firstVertex + other.indices[index]);
}
} // namespace MissingFigure
