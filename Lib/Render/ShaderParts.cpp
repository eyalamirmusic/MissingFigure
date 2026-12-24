#include "ShaderParts.h"

#include "SurfaceForm.h"

namespace MissingFigure
{
using namespace eacp::GPU;

void FullscreenProgram::prepareFor(TextureFormat format)
{
    prepare({.colorFormat = pixelFormatFor(format)});
}

Float2 FullscreenProgram::coverTarget()
{
    auto position = vertexInput(&Blocks::FullscreenCornerVertex::position);
    setPosition(float4(position, 0.f, 1.f));
    return varying(position);
}

Float2 packUnitVector(const Float3& direction)
{
    auto sum = abs(direction.x()) + abs(direction.y()) + abs(direction.z());
    auto x = direction.x() / sum;
    auto y = direction.y() / sum;

    auto foldedX = (1.f - abs(y)) * select(x >= 0.f, 1.f, -1.f);
    auto foldedY = (1.f - abs(x)) * select(y >= 0.f, 1.f, -1.f);
    auto isBelow = direction.z() < 0.f;

    return float2(select(isBelow, foldedX, x), select(isBelow, foldedY, y));
}

Float3 unpackUnitVector(const Float2& packed)
{
    auto z = 1.f - abs(packed.x()) - abs(packed.y());
    auto fold = max(z * -1.f, 0.f);
    auto x = packed.x() - fold * select(packed.x() >= 0.f, 1.f, -1.f);
    auto y = packed.y() - fold * select(packed.y() >= 0.f, 1.f, -1.f);

    return normalize(float3(x, y, z));
}

Float distanceOfDepth(const Float& depth, const Float2& planes)
{
    auto nearPlane = planes.x();
    auto farPlane = planes.y();
    return nearPlane * farPlane / (farPlane - depth * (farPlane - nearPlane));
}

Float2 hashLattice(const Int& x, const Int& y, const Int& seed)
{
    auto mixed = toUInt(x) * 0x8da6b343u ^ toUInt(y) * 0xd8163841u
                 ^ toUInt(seed) * 0xcb1ab31fu;
    mixed = (mixed ^ (mixed >> 15u)) * 0x2c1b3c6du;
    mixed = (mixed ^ (mixed >> 12u)) * 0x297a2d39u;
    mixed = mixed ^ (mixed >> 15u);

    return unpackUnorm16x2(mixed);
}

Float eased(const Float& amount)
{
    return amount * amount * (3.f - 2.f * amount);
}

Float2 latticeNoise(const Float2& place, const Int& seed)
{
    auto corner = floor(place);
    auto part = place - corner;
    auto x = toInt(corner.x());
    auto y = toInt(corner.y());
    auto partX = eased(part.x());

    auto low = mix(hashLattice(x, y, seed), hashLattice(x + 1, y, seed), partX);
    auto high =
        mix(hashLattice(x, y + 1, seed), hashLattice(x + 1, y + 1, seed), partX);
    return mix(low, high, eased(part.y())) * 2.f - 1.f;
}

// Breadth fills less than half of a step, so that rounding finds the medium.
static constexpr auto breadthPerMetre = 0.45f / FormVertex::widestBreadth;

Float packMedium(const Float& medium, const Float& breadth)
{
    return medium + breadth * breadthPerMetre;
}

Float mediumOf(const Float& packed)
{
    return floor(packed + 0.01f);
}

Float breadthOf(const Float& packed)
{
    return max(packed - mediumOf(packed), 0.f) / breadthPerMetre;
}
} // namespace MissingFigure
