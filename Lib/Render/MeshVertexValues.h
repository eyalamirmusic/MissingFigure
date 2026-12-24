#pragma once

#include <Core/MeshData.h>

#include <eacp/GPU/GPU.h>

// Lets a shader read MeshVertex::mediumId and objectId as a UInt vertexInput.
EACP_SHADER_VALUE(std::uint32_t, UInt)

static_assert(eacp::GPU::VertexFormatOf<std::uint32_t>::value
              == eacp::GPU::VertexFormat::UInt);
