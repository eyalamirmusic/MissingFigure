#pragma once

#include "FieldsGap.h"
#include "LeadingFlock.h"
#include "SkyOutline.h"

#include <Play/PlayablePlace.h>

#include <optional>

namespace MissingFigure
{
// The sky between the two joined flights.
struct EnclosedSky
{
    // World x and z, counter-clockwise from above and never touching itself.
    GroundOutline outline;

    // On it, where dark became light.
    Vec2 crossedAt;
};

// The two joined flights: from the ridge over the day as the dark bird, down through
// the gap in the pale fields, up out of the field beside it as the light one, and over
// the night back to the ridge.
//
// Under the land all is black, and there the dark bird is only ground; what of it has
// gone through the surface is light, so that the land's own surface parts the inks.
// The light field ahead is the light bird already, and closes in on the player until
// it is them.
//
// Any landing or retreat ends an attempt, and the next flight starts as the dark bird.
// The way is only open to that one: behind the light bird both fields close.
class FieldsCrossing
{
public:
    enum class Stage
    {
        // On the ground, or flying as the dark bird.
        Dark,
        Crossing,
        Light,

        // Still flying as the light one.
        Enclosed
    };

    FieldsCrossing();

    // Before each step of the place, which needs fieldsWings(). Going down is asked
    // for by landing or by diving, anywhere before the gap and turned toward it.
    void step(PlayablePlace& place, const PlayerInput& input, float seconds);

    Stage stage() const { return current; }

    // The latest, from when the light bird is back at the ridge.
    const std::optional<EnclosedSky>& enclosedSky() const { return enclosed; }

    // The same, once for each time it is done.
    std::optional<EnclosedSky> takeEnclosedSky();

    // How open the dark field is, 0 to 1.
    float openness() const { return now.open; }

    // Two fields and two flocks, all placed in the world.
    static constexpr auto partCount = 4;
    void bend(float blend,
              const Vec3& player,
              const Vec3& eye,
              Vector<MeshData>& meshes);

    // Of the flocks' and the fields' meshes.
    static constexpr auto firstObject = std::uint32_t {3800};

private:
    // Cubic between knots, for the bird itself.
    struct Knot
    {
        float seconds = 0.f;
        Vec3 place;
        Vec3 velocity;
    };

    struct Course
    {
        Vec3 place;
        Vec3 velocity;
        Vec3 acceleration;
    };

    struct Moment
    {
        float open = 0.f;

        // The light field, on its way to being the bird.
        Frame field;
        float fieldSize = 1.f;
    };

    bool isWayDown(const PlayablePlace& place, const PlayerInput& input) const;
    void goDown(const PlayablePlace& place);
    void flyAcross(PlayablePlace& place, float seconds);
    void stepLightField(const Course& course);
    void stepFlocks(const PlayablePlace& place, bool isThrough, float seconds);
    void follow(const PlayablePlace& place);
    void startAgain(PlayablePlace& place);
    Course courseAt(float seconds) const;

    Stage current = Stage::Dark;
    Array<Knot, 5> knots;
    float crossingSeconds = 0.f;
    float bank = 0.f;
    float effort = 0.f;

    SkyPath out;
    SkyPath back;
    std::optional<EnclosedSky> enclosed;
    bool isNew = false;
    bool wasInteracting = false;

    MeshData darkField;
    MeshData lightField;
    LeadingFlock darkFlock;
    LeadingFlock lightFlock;
    Moment before;
    Moment now;
};

// For FieldsPilot: the whole of it in one flight, landing by the ridge.
Vector<Vec3> fieldsCrossingFlight();
} // namespace MissingFigure
