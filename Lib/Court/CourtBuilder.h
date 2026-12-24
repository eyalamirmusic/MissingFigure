#pragma once

#include "CourtLayout.h"

#include <optional>

namespace MissingFigure
{
// Tones by the way a surface faces; `all` serves the directions not given.
struct FaceTones
{
    float toneFor(const Vec3& normal) const;

    float all = 0.7f;
    std::optional<float> left;
    std::optional<float> right;
    std::optional<float> down;
    std::optional<float> up;
    std::optional<float> back;
    std::optional<float> front;
};

// The axis an outline is drawn out along. An X outline gives (z, y), a Y outline
// (x, z) and a Z outline (x, y).
enum class CourtAxis
{
    X,
    Y,
    Z
};

using Outline = Vector<Vec2>;

Outline rectangle(const Vec2& corner, const Vec2& opposite);

// A round-headed opening standing on y = foot.
Outline archOpening(float left, float right, float foot, float crown);

// Half an ellipse, or any part of one, by angle from +x.
void addArc(Outline& outline,
            const Vec2& centre,
            const Vec2& radii,
            float fromDegrees,
            float toDegrees,
            int segments);

// The outline with its two coordinates exchanged.
Outline exchanged(const Outline& outline);

struct LoftPoint
{
    Vec3 position;
    float tone = 0.7f;
};

using LoftRing = Vector<LoftPoint>;

// Adds closed solids to a layout. Takes the study's units and writes metres.
class CourtBuilder
{
public:
    explicit CourtBuilder(CourtLayout& layoutToFill)
        : layout(layoutToFill)
    {
    }

    // What follows belongs to a new element, with an objectId of its own.
    void beginElement(std::string_view name);

    void addBox(const Vec3& corner, const Vec3& opposite, const FaceTones& tones);

    // Outlines and holes may wind either way. Holes must not touch each other or the
    // outline.
    void addExtrusion(CourtAxis axis,
                      float from,
                      float to,
                      const Outline& outline,
                      const FaceTones& tones,
                      const Vector<Outline>& holes = {});

    // Skins equal closed rings, each counter-clockwise seen from the next, and caps
    // the ends. The marks are those of a wall facing `facing`, so that a surface
    // curving out of one carries its marks on.
    void addLoft(const Vector<LoftRing>& rings, const Vec3& facing);

    void addTube(const Vector<Vec3>& points,
                 float radius,
                 float tone,
                 int sides = 10);

    // Turned about the line from `base` along `up`: (radius, height), bottom first.
    void addTurned(const Vec3& base,
                   const Vec3& up,
                   const Vector<Vec2>& profile,
                   float tone,
                   int sides = 16);

    // A post that ends in a ball `length` from its base.
    void addBallPost(const Vec3& base,
                     const Vec3& up,
                     float length,
                     float radius,
                     float tone);

    // A handrail with thin balusters down to the matching point of `foot`, `spacing`
    // apart along the rail.
    void addBalustrade(const Vector<Vec3>& rail,
                       const Vector<Vec3>& foot,
                       float spacing,
                       float tone,
                       float railRadius = 0.13f);

private:
    void finishSolid(const MeshData& solid);
    SurfaceStyle styled(float tone) const;

    CourtLayout& layout;
    std::string element;
    std::uint32_t objectId = 1000;
};
} // namespace MissingFigure
