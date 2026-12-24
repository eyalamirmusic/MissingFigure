#pragma once

#include "SurfacePatch.h"

#include <optional>
#include <string_view>

namespace MissingFigure
{
struct SurfacePoint
{
    bool operator==(const SurfacePoint&) const = default;

    int patch = -1;
    Vec2 position;
};

struct EdgeName
{
    std::string patch;
    int edge = 0;

    // -1 is the outline; otherwise the edge belongs to this blocker.
    int blocker = -1;
};

// What a walk did, from its start to its end.
struct Travel
{
    SurfacePoint end;

    // Directions in the first patch's coordinates, turned by this, are in the last's.
    Vec2 turned {1.f, 0.f};

    // Moves anything rigidly attached to the walker along with it, through any
    // mapped joins and with the turning of up.
    Frame carried;

    // The part of `carried` that is mapped joins: takes world points beside the
    // walker's old place to beside the new one. The identity on an ordinary walk.
    Frame mapped;

    // Metres walked, and whether a wall or blocker took any of the asked length.
    float distance = 0.f;
    bool touchedWall = false;
};

// The shortest way over one shared edge.
struct Crossing
{
    SurfacePoint leaving;
    SurfacePoint entering;
    Vec2 turned {1.f, 0.f};
    float distance = 0.f;
};

// The walkable patches of a place and how they join. Build it, then only read it:
// joins refer to patches by index.
class SurfaceNetwork
{
public:
    // Each returns the patch's index. Ids must differ.
    int add(const FloorPatch& floor);
    int add(const StairPatch& stair);
    int add(const CurvedPatch& curve);

    // Joins the stretch two edges share. `mapping` takes world points on the first
    // edge to where they are on the second; walking back undoes it. False when the
    // edges do not meet. Blockers across the stretch keep it closed.
    bool join(const EdgeName& first,
              const EdgeName& second,
              const Frame& mapping = {},
              float allowed = defaultTolerance);

    // Joins every stretch still closed where two patches meet edge to edge with the
    // same up. Returns how many. Make the explicit joins first.
    int joinMatchingEdges(float allowed = defaultTolerance);

    // -1 when there is none.
    int find(std::string_view id) const;
    const Vector<SurfacePatch>& patches() const { return surfaces; }
    const SurfacePatch& patch(int index) const { return surfaces[index]; }

    Frame axesAt(const SurfacePoint& point) const;
    Vec3 treadPointAt(const SurfacePoint& point) const;

    // The nearest point whose up agrees with the frame's.
    std::optional<SurfacePoint> closestTo(const Frame& world, float within) const;

    // Walks straight on over the unrolled surface, sliding along walls at the
    // speed left over. `distance` is what an open floor would give.
    Travel
        walk(const SurfacePoint& from, const Vec2& direction, float distance) const;

    // Nothing when the two patches share no edge.
    std::optional<Crossing> cross(const SurfacePoint& from,
                                  const SurfacePoint& to) const;

    static constexpr float defaultTolerance = 0.01f;

private:
    int add(SurfacePatch patch);

    struct EdgeIndex
    {
        int patch = -1;
        int edge = -1;
    };

    std::optional<EdgeIndex> find(const EdgeName& name) const;
    int joinEdges(EdgeIndex first,
                  EdgeIndex second,
                  const Frame& mapping,
                  float allowed,
                  bool needsSameUp);

    Vector<SurfacePatch> surfaces;
};
} // namespace MissingFigure
