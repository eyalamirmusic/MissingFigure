#pragma once

#include "SurfaceNetwork.h"

namespace MissingFigure
{
struct RouteStop
{
    std::string patch;
    Vec2 position;
};

enum class RouteKind
{
    // From the last stop straight on to the first.
    Loop,
    ThereAndBack
};

// Stops walked in order at a steady pace. Where someone is depends only on the time
// asked for, so nothing drifts and any moment can be looked up.
class Route
{
public:
    // Each stop must be on the same patch as the one before or on one joined to it.
    // Blockers are not avoided. An unusable route is not valid and has no length.
    Route(const SurfaceNetwork& networkToUse,
          const Vector<RouteStop>& stops,
          RouteKind kind,
          float turnDistance = 0.5f);

    bool isValid() const { return !legs.empty(); }

    // Of one whole round, there and back.
    float length() const { return (float) roundLength; }

    SurfacePoint pointAt(double metresWalked) const;

    // On the walked surface, as Walker::frame. Turns are spread over the turn
    // distance around each corner.
    Frame frameAt(double metresWalked) const;

    // A pace may be negative, or start part of the way round.
    Frame frameAtTime(double seconds, float speed, double startMetres = 0.0) const;

private:
    // Straight and on one patch.
    struct Leg
    {
        int patch = -1;
        Vec2 from;
        Vec2 heading;
        float length = 0.f;

        // Takes headings on the leg before to this one's patch.
        Vec2 turned {1.f, 0.f};

        // Metres into the round.
        double start = 0.0;

        // How far to turn at the start, in radians, and over what distance.
        float corner = 0.f;
        float cornerLength = 0.f;
    };

    struct Place
    {
        int leg = 0;
        float along = 0.f;
    };

    bool addWay(const SurfacePoint& from, const SurfacePoint& to, Vec2& turned);
    void addLeg(const SurfacePoint& from, const Vec2& to, Vec2& turned);
    void measure(float turnDistance);
    Place find(double metresWalked) const;

    const SurfaceNetwork* network;
    Vector<Leg> legs;
    double roundLength = 0.0;
};
} // namespace MissingFigure
