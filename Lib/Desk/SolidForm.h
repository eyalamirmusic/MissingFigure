#pragma once

#include <Core/MeshData.h>

namespace MissingFigure
{
// A solid given as points shared between faces. Neighbouring faces that meet at
// less than the crease angle are shaded as one smooth surface. Faces only have to
// agree on their winding: the whole form is turned right side out when appended.
class SolidForm
{
public:
    struct Corner
    {
        int point = 0;
        Vec2 surface;
    };

    explicit SolidForm(float creaseAngleToUse = radians(35.f));

    int addPoint(const Vec3& point);

    // Convex. Marks follow `along` as nearly as each corner's tangent plane allows.
    void addFace(const Vector<Corner>& corners,
                 const Vec3& along,
                 const SurfaceStyle& style);

    // Any simple, flat outline. Surface coordinates are measured on its plane.
    void addFlatFace(const Vector<int>& outline,
                     const Vec3& along,
                     const SurfaceStyle& style);

    void appendTo(MeshData& mesh) const;

private:
    struct Triangle
    {
        Array<Corner, 3> corners;
        Vec3 along;
        SurfaceStyle style;

        // Twice the area long.
        Vec3 normal;
    };

    void addTriangle(const Corner& a,
                     const Corner& b,
                     const Corner& c,
                     const Vec3& along,
                     const SurfaceStyle& style);

    float signedVolume() const;

    Vector<Vec3> points;
    Vector<Triangle> triangles;
    float creaseCosine;
};
} // namespace MissingFigure
