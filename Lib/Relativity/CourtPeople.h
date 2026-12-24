#pragma once

#include "RelativityScene.h"

#include <Play/Footing.h>
#include <Traversal/Route.h>
#include <World/Place.h>

#include <optional>

namespace MissingFigure
{
// The upright middle of someone, to keep people of any gravity out of each other.
struct BodyLine
{
    static BodyLine of(const Frame& frame, float scale = 1.f);

    Vec3 low;
    Vec3 high;
};

// From `from` to the nearest point of `to`, between their middles.
Vec3 wayBetween(const BodyLine& from, const BodyLine& to);

// The others of the opening picture, who begin in its poses and go about their day.
// Each sets out from their place in the picture, comes back to it from the same side
// and waits there, so that the picture is whole again every `dayLength` seconds.
class CourtPeople
{
public:
    // Adds everyone's meshes to `meshes`.
    explicit CourtPeople(Vector<MeshData>& meshes);

    void step(const BodyLine& player, float seconds);

    // Those of `meshes` that changed.
    Vector<int> bend(float blend, Vector<MeshData>& meshes);
    void addInstances(float blend, Vector<MeshInstance>& instances) const;

    void addSounds(const Vec3& ear, Vector<WorldSound>& sounds) const;

    int size() const { return people.size(); }
    const std::string& id(int index) const;
    const Frame& frame(int index) const { return people[index].current.placement; }
    BodyLine body(int index) const;

    // In their place in the picture, and in its pose.
    bool isInPicture(int index) const;

    // Of one round of someone's walk without anyone in the way; 0 for who stays put.
    float roundSeconds(int index) const { return people[index].roundLength; }

    static constexpr float dayLength = 60.f;

    // Before the first of them moves.
    static constexpr float stillness = 2.f;

private:
    struct Moment
    {
        Frame placement;
        Frame prop;
        FigurePose pose;
    };

    struct Walk
    {
        Route route;
        float speed = 0.9f;
        float delay = 0.f;
        float period = dayLength;

        // Where on the route the picture has them.
        double home = 0.0;

        // At the near and the far end of a way walked back again.
        float pauseAtStart = 0.f;
        float pauseAtEnd = 0.f;
        bool isLoop = false;
    };

    struct Person
    {
        explicit Person(const RelativityFigure& description);

        PosedFigure posed;
        Figure figure;
        std::optional<Walk> walk;

        // Someone of an earlier index to walk beside, and where.
        int beside = -1;
        Frame offset;

        // Those who stay look about them, between these.
        FigurePose otherPose;
        float lookPeriod = 0.f;
        float lookFrom = 0.f;
        float lookSeconds = 0.f;

        // Metres since setting out; how fast; how long to stand yet.
        double walked = 0.0;
        float pace = 0.f;
        float standing = 0.f;
        int turnsTaken = 0;
        bool isOut = false;
        int daysBegun = 0;
        float roundLength = 0.f;

        // Metres to the right of the route, to let the player by; which side was
        // chosen, if any; and for how long there has been no getting on.
        float aside = 0.f;
        float side = 0.f;
        float heldUp = 0.f;

        // How far from the picture's pose into the walk's own.
        float awake = 0.f;

        double mealSeconds = 0.0;
        Vector<WorldSound> tableSounds;

        Moment previous;
        Moment current;
        FigurePose drawn;
        bool isDrawn = false;
        int bodyMesh = 0;
        int propMesh = -1;
    };

    void planWalks();
    void planLooks();
    void measureRounds();

    void stepWalk(int index, const BodyLine* player, float seconds);
    bool startsNow(const Person& person) const;
    double nextHalt(const Person& person) const;
    void stepStay(Person& person, float seconds);
    void place(Person& person, const Frame& frame, float seconds);
    void finish(Person& person);
    Frame routeFrame(const Person& person, double walked) const;

    // Where someone on the way there is drawn, part of them still in the picture.
    Frame shownAt(const Person& person, const Frame& frame) const;
    float makeWay(Person& person, const BodyLine& player, float seconds) const;
    bool canStand(int index, const Frame& frame, const BodyLine* player) const;
    bool isBlocked(int index, const Frame& next, const BodyLine* player) const;

    WalkingPaces paces;
    Vector<Person> people;
    double clock = 0.0;
};
} // namespace MissingFigure
