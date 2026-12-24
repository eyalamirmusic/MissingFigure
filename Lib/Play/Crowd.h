#pragma once

#include "Footing.h"
#include "PlayableSetup.h"

#include <optional>

namespace MissingFigure
{
// Everyone in a place but the player. Each keeps to a timetable that depends on time
// alone. Someone in the way is stepped round or waited for, and the time is then made
// up, so that they are soon where they would have been.
class Crowd
{
public:
    // All must outlive it.
    Crowd(const SurfaceNetwork& networkToUse,
          const WalkingPaces& pacesToUse,
          const Vector<Inhabitant>& inhabitants);

    void step(const Vec3& player, float seconds);

    // The same for a player who may have another gravity than those they meet.
    void step(const Frame& player, float seconds);

    // Someone who waits keeps quite still, and their timetable with them, until told
    // to go on. Whoever walks beside them waits too.
    void setWaiting(int index, bool shouldWait);
    bool isWaiting(int index) const;

    // After what the network holds has been replaced. False, changing nothing, when
    // someone would lose their way or a new route is not one.
    bool findGround(const Vector<NewRoute>& newRoutes);

    // Whether someone has still to come to where their new route begins.
    bool isAwaitingRoute(int index) const
    {
        return people[index].turnOff.has_value();
    }

    int size() const { return people.size(); }
    const Figure& figure(int index) const { return people[index].figure; }
    const Inhabitant& description(int index) const { return *people[index].is; }

    // Where each stands, in order.
    const Vector<Vec3>& positions() const { return standing; }

    // The same with their ups.
    const Vector<Frame>& frames() const { return placed; }

    // Moments in the last step at which someone eating used the table.
    struct TableSound
    {
        int person = 0;
        bool isGlass = false;
    };

    const Vector<TableSound>& tableSounds() const { return heardAtTables; }

private:
    // Along a route.
    struct Progress
    {
        double metres = 0.0;
        float pace = 0.f;
    };

    struct Way
    {
        Vector<RouteStop> stops;
        RouteKind kind = RouteKind::ThereAndBack;
    };

    // Where a new route leaves the old one, in metres along each.
    struct TurnOff
    {
        Way way;
        Route route;
        double leaving = 0.0;
        double joining = 0.0;
    };

    struct Person
    {
        const Inhabitant* is;
        Figure figure;
        std::optional<Route> route;

        Progress planned;
        Progress actual;

        // Metres to the right of the route, and which side was chosen, if any.
        float aside = 0.f;
        float side = 0.f;

        int follower = -1;
        double seconds = 0.0;

        Way way {};
        std::optional<TurnOff> turnOff {};
        bool isWaiting = false;
    };

    struct Standing
    {
        SurfacePoint point;
        Frame frame;
    };

    struct Clearance
    {
        float aside = 0.f;
        float pace = 1.f;
    };

    // The first place ahead where `to` runs along `from`, the same way.
    static std::optional<TurnOff> findTurnOff(const Route& from,
                                              double metres,
                                              const Route& to,
                                              const Way& way);

    Standing standingAt(const Route& route, double metres, float aside) const;
    float followerOffset(const Person& person) const;
    float speedAt(const Person& person, double metres) const;
    void advance(Progress& progress, float wantedPace, float seconds) const;

    Clearance lookAhead(int index, const Frame& player);
    bool comesTooNear(int index,
                      double metres,
                      float aside,
                      const Frame& player) const;

    void walk(int index, const Frame& player, float seconds);
    void moveTo(int index, const Standing& place, float seconds, bool isPlacing);
    void sit(int index, float seconds);

    const SurfaceNetwork* network;
    const WalkingPaces* paces;
    Vector<Person> people;
    Vector<Vec3> standing;
    Vector<Frame> placed;
    Vector<TableSound> heardAtTables;
};
} // namespace MissingFigure
