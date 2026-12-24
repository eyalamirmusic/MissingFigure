#pragma once

#include <Core/MeshData.h>

namespace MissingFigure
{
// A mesh's vertex as the renderer uploads it: with what it could work out about the
// face the vertex is part of. A face is all the triangles that meet with one normal
// and one run of surface coordinates, so a vault is a single face and a stair many.
struct FormVertex : MeshVertex
{
    // The face's lowest surface coordinates, then its highest; metres.
    Vec4 extent {};

    // How much lighter each side of the face is, in the order of `extent`: above 0
    // at an open edge, below 0 where another surface rises from it.
    Vec4 sideLight {};

    // The shortest way across the face, in metres, and no more than widestBreadth.
    float breadth = widestBreadth;

    // How far the tone wanders over the face, as a share of it, and what faceDrift
    // averages there: without that the face would not keep its own tone.
    float wander = 0.f;
    float averageDrift = 0.f;

    // Broad enough for anything drawn on it.
    static constexpr auto widestBreadth = 4.f;
};

// How the drift is made, for the shader and for averaging it here: two octaves of
// lattice noise.
struct FaceDrift
{
    float cell = 1.f;
    float share = 1.f;
    int seedOffset = 0;
};

inline constexpr FaceDrift faceDrift[] = {{3.1f, 0.65f, 0}, {1.3f, 0.35f, 4096}};

enum class FormDetail
{
    // Looks for what stands at every side of a broad stone face.
    Full,

    // Leaves the sides alone; quick enough for a mesh that changes each frame.
    WithoutSides
};

Vector<FormVertex> describeForm(const MeshData& mesh, FormDetail detail);

// describeForm() without sides, for a mesh that deforms. The form is worked out again
// only when the triangles, the surface coordinates or the media change: marks belong
// to the surface, so bending it leaves them as they are.
class FormCache
{
public:
    // Returns whether the form was worked out again.
    bool update(const MeshData& mesh);

    const Vector<FormVertex>& vertices() const { return described; }

private:
    bool hasSameSurface(const MeshData& mesh) const;

    Vector<FormVertex> described;
    Vector<std::uint32_t> indices;
};
} // namespace MissingFigure
