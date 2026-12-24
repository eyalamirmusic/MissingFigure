#pragma once

#include <Core/MeshData.h>

namespace MissingFigure
{
// The breath let out while resting on the polyhedron: two thin jets from the
// nostrils and a small cloud, in a few strokes that are drawn, drift and are gone.
class LizardPuff
{
public:
    explicit LizardPuff(float tone = 0.92f, std::uint32_t objectId = 0);

    static constexpr auto duration = 2.6f;
    static bool isVisible(float age) { return age > 0.f && age < duration; }

    // `age` is in seconds since the breath began. Allocates nothing. Outside its
    // duration the strokes have no size.
    const MeshData& update(const Frame& snout, float age);

    const MeshData& data() const { return mesh; }

private:
    MeshData mesh;
};
} // namespace MissingFigure
