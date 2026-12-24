#pragma once

#include "BodyContours.h"

namespace MissingFigure
{
// Where the two bodies are, both already in the space the skin is wanted in.
struct FormSkinSource
{
    // Metres a unit of a lizard about as large as it is ever seen.
    static constexpr float usualScale = 0.4f;

    const MeshData& person;
    float personScale = 1.f;

    const MeshData& lizard;
    Frame lizardFrame;
    float lizardScale = 1.f;

    // Holds the tail up behind the seat it grows from, while that is still high.
    float tailLift = 0.f;
};

// The person's skin and the lizard's as one: every point of it knows its place on
// both, hand on forefoot, shoe on hind foot, face on snout, seat on tail.
class FormSkin
{
public:
    // `person` stands at rest; `standing` is the lizard on level ground.
    FormSkin(const MeshData& person,
             const FigureSkeleton& skeleton,
             const MeshData& standing,
             const LizardLook& lizardLook);

    // The skin's own part of a mesh, which may have more after it.
    void addTo(MeshData& mesh) const;

    // `stage` 0 lies on the person and 1 on the lizard. The tail goes first, then
    // the head, carried by the person's neck, and the trunk and legs last.
    void placePoints(const FormSkinSource& source, float stage);

    // After placePoints() with the same: the way out of the skin at every point,
    // and all of the skin's part of the mesh.
    void writeMesh(const FormSkinSource& source, float stage, MeshData& mesh);

    int vertexCount() const { return corners.size(); }
    int triangleCount() const { return triangles.size(); }
    const Vector<Vec3>& points() const { return positions; }

    // The skin where the lizard has this vertex, and the way out.
    Vec3 pointAtLizardVertex(int vertex) const;
    Vec3 normalAtLizardVertex(int vertex) const;

    // The way out over the whole fork, and at one vertex of it as far as that
    // agrees: one of them may lie on the edge of the cuff, which faces the hand.
    Vec3 forkNormal() const;
    Vec3 forkNormalAt(int vertex) const;

    const ForkVertices& fork() const { return forkVertices; }

private:
    // A vertex of the skin: a point, and the person's vertices round it, which
    // differ from side to side of a seam.
    struct Corner
    {
        int point = 0;
        Array<int, 3> personVertices;
    };

    struct Timing
    {
        // Of the stage: when the point starts to leave the person, when it is all
        // lizard, and when the cloth over it is half scales.
        float start = 0.f;
        float finish = 1.f;
        float turning = 0.5f;

        // How far to either side of that its tone is on the way.
        float toning = 0.14f;

        // How much of the source's tailLift: most at the root, less at the tip.
        float lift = 0.f;

        // How far the person's neck still carries it: wholly in the head.
        float carried = 0.f;
    };

    void addCorners(const MeshData& person,
                    const Vector<MatchedTriangle>& matched);
    void thin(const MeshData& standing);
    void timePoints(const LizardModel& model);
    void findNeck(const FigureSkeleton& skeleton);

    Vec3 onLizard(const FormSkinSource& source, int point) const;

    // From the lizard's neck to where the person's still is.
    Vec3 neckOffset(const FormSkinSource& source, float stage) const;

    WeldedMesh welded;
    ForkVertices forkVertices;

    // Of each point on both bodies, and three points for each triangle.
    Vector<MatchedPoint> places;
    Vector<Array<int, 3>> triangles;

    Vector<Corner> corners;
    Vector<std::uint32_t> indices;
    Vector<Timing> timings;
    Vector<int> pointOfLizardVertex;
    Vector<int> neck;

    Vector<Vec3> personPoints;
    Vector<Vec3> positions;
    Vector<Vec3> normals;
};
} // namespace MissingFigure
