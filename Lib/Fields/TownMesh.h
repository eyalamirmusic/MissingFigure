#pragma once

#include "FieldsInk.h"

namespace MissingFigure
{
// What a part of a town is printed in, by day and by night: the same block with its
// inks exchanged.
struct TownInk
{
    float byDay = fieldsPaper;
    float byNight = fieldsBlack;
    Medium medium = Medium::Woodcut;

    bool operator==(const TownInk&) const = default;
};

namespace TownInks
{
constexpr auto plaster = TownInk {0.98f, 0.03f};
constexpr auto brick = TownInk {0.74f, 0.09f};
constexpr auto tiles = TownInk {0.4f, 0.24f};
constexpr auto slate = TownInk {0.2f, 0.13f};
constexpr auto thatch = TownInk {0.52f, 0.3f};

// The stone along the tops of gables and walls, which draws their outline by night.
constexpr auto coping = TownInk {0.92f, 0.52f, Medium::Paper};
constexpr auto frame = TownInk {0.95f, 0.2f, Medium::Paper};
constexpr auto litPane = TownInk {0.03f, 0.97f, Medium::Paper};
constexpr auto darkPane = TownInk {0.05f, 0.01f, Medium::Paper};
constexpr auto lamp = TownInk {0.03f, 0.97f, Medium::Paper};
constexpr auto timber = TownInk {0.1f, 0.4f, Medium::Paper};
constexpr auto tarred = TownInk {0.06f, 0.05f, Medium::Paper};
constexpr auto bark = TownInk {0.1f, 0.12f, Medium::Paper};
constexpr auto paving = TownInk {0.86f, 0.3f, Medium::Paper};
constexpr auto quayWall = TownInk {0.45f, 0.12f};
constexpr auto leaves = TownInk {0.24f, 0.17f};
constexpr auto canvas = TownInk {0.9f, 0.45f, Medium::Paper};
} // namespace TownInks

// A place on the ground with a way to go from it. Points are measured ahead, aside
// to the left, and up.
struct TownPlot
{
    Vec3 at(float ahead, float aside, float up) const;
    Vec3 direction(float ahead, float aside) const;
    TownPlot movedBy(float ahead, float aside) const;

    // To the left.
    TownPlot turnedBy(float degrees) const;

    static TownPlot between(const Vec2& from, const Vec2& to);

    Vec2 origin;
    Vec2 along {1.f, 0.f};
    float ground = 0.f;
};

// A flat piece of wall: where things on it are placed.
struct TownWallFace
{
    Vec3 at(float across, float up, float out) const;

    // Between two points on the ground, looking the way `outward` roughly does.
    static TownWallFace between(const Vec3& a, const Vec3& b, const Vec3& outward);

    Vec3 foot;
    Vec3 across;
    Vec3 outward;
    Vec3 upward {0.f, 1.f, 0.f};
};

// One town as built on the night side, each vertex with both its inks. Both towns
// come out of it, so one is the other's mirror whatever is built.
class TownMesh
{
public:
    // What is built from here on is outlined against all that was built before.
    void startObject() { ++objectId; }

    // Flat and convex, its corners in either order.
    void addFace(const Vector<Vec3>& corners,
                 const Vec3& outward,
                 const TownInk& ink);

    // A convex face made solid.
    void
        addSlab(const Vector<Vec3>& face, const Vec3& thickness, const TownInk& ink);

    // Between two opposite corners measured on the plot.
    void addBox(const TownPlot& plot,
                const Vec3& from,
                const Vec3& to,
                const TownInk& ink);

    // Square, without ends worth looking at.
    void addBeam(const Vec3& from,
                 const Vec3& to,
                 float thickness,
                 const TownInk& ink);

    // Sides between two level rings of as many corners, open above and below.
    void addWalls(const Vector<Vec3>& low,
                  const Vector<Vec3>& high,
                  const TownInk& ink);

    // Turned about a plumb line: each point of the outline a radius and a height,
    // going up. Closed at the top. `unevenness` is a share of the radius, for the
    // crowns of trees, whose marks go up them and not around.
    void addRound(const Vec3& foot,
                  const Vector<Vec2>& outline,
                  int sides,
                  const TownInk& ink,
                  bool isSmooth = true,
                  float unevenness = 0.f);

    // A flat sheet on a wall, square or with a pointed head.
    void addPanel(const TownWallFace& wall,
                  float across,
                  float up,
                  const Vec2& size,
                  float out,
                  const TownInk& ink,
                  bool isPointed = false);

    // The day town lies where x is below 0.
    void appendTo(MeshData& target, float side) const;

    const MeshData& built() const { return mesh; }
    const Vector<TownInk>& inks() const { return vertexInks; }

private:
    void noteInks(const TownInk& ink);

    MeshData mesh;
    Vector<TownInk> vertexInks;
    std::uint32_t objectId = 16;
};
} // namespace MissingFigure
