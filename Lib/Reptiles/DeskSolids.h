#pragma once

#include <Desk/DeskObjects.h>
#include <Desk/PlanShapes.h>

namespace MissingFigure
{
// How far a point is from a thing's skin, negative inside it, and which way is out.
struct DeskReach
{
    float distance = 0.f;
    Vec3 normal {0.f, 1.f, 0.f};
    DeskObject object = DeskObject::Desk;
};

// Further away than this only a lower bound of the distance is worked out.
constexpr auto deskReachLimit = 1.2f;

// Flat faces, wound counter-clockwise seen from outside.
class ConvexSolid
{
public:
    explicit ConvexSolid(DeskObject objectToUse)
        : object(objectToUse)
    {
    }

    // The plan pushed out along the frame's up from `bottom` to `top`.
    static ConvexSolid prism(DeskObject object,
                             const Frame& frame,
                             const Plan& plan,
                             float bottom,
                             float top);

    // The box that the object's part of the mesh fills, whichever way it leans.
    static ConvexSolid boxAround(const MeshData& mesh, DeskObject object);

    // Either way round: `inside` tells which side is out.
    void addFace(const Vector<Vec3>& corners, const Vec3& inside);

    DeskReach reach(const Vec3& point) const;

    DeskObject thing() const { return object; }
    int faceCount() const { return faces.size(); }
    const Vec3& faceNormal(int face) const { return faces[face].normal; }
    Vector<Vec3> faceCorners(int face) const;

private:
    struct Face
    {
        Vec3 normal;
        float offset = 0.f;
        int first = 0;
        int count = 0;
    };

    Vec3 nearestOn(const Face& face, const Vec3& point, float height) const;

    DeskObject object;
    Vector<Face> faces;
    Vector<Vec3> corners;
    Vec3 middle;
    float radius = 0.f;
};

// Turned about the vertical through `foot`. The section is closed, x the radius.
class TurnedSolid
{
public:
    TurnedSolid(DeskObject objectToUse, const Vec3& footToUse, const Plan& section);

    DeskReach reach(const Vec3& point) const;

private:
    DeskObject object;
    Vec3 foot;
    Plan section;
    Vec2 smallest;
    Vec2 largest;
};
} // namespace MissingFigure
