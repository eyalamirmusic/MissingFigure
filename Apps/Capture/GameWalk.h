#pragma once

#include <Fields/FieldsFlight.h>
#include <Game/GameSession.h>

namespace MissingFigure
{
// A walk through one of the game's passages, from a place well before it to one after.
struct GameWalk
{
    // To the left of a crossing's near door and onward from it.
    struct Passage
    {
        std::string path;
        Vector<Vec2> stops;
    };

    std::string name;
    std::string description;

    // Where it begins; without one, where a new game does.
    std::optional<JourneyStand> start;

    // Over the fields, before all else, as FieldsPilot has them. From wherever the last
    // comes down the walk goes on by these places, instead of `before`, as soon as the
    // stream is there.
    Vector<Vector<Vec3>> flights;
    Vector<Vec3> homeward;

    Vector<RouteStop> before;
    Passage passage;
    Vector<RouteStop> after;
};

const Vector<GameWalk>& gameWalks();
const GameWalk* findGameWalk(std::string_view name);

// Begins where the walk does. The player's own journey is neither read nor written;
// the session may save in `folder`, which should outlive it and then go.
OwningPointer<GameSession> openGame(const GameWalk& walk,
                                    const eacp::FilePath& folder);

// Plays a session as someone on the walk would, who stands still at its end.
class GameWalker
{
public:
    GameWalker(GameSession& gameToPlay, const GameWalk& walkToTake);

    void step(float seconds);

private:
    enum class Leg
    {
        Flights,
        Before,
        Passage,
        After
    };

    Vec2 moveThroughPassage(float seconds);
    Vec2 nextMove(float seconds);
    PlayerInput nextInput(float seconds);

    GameSession& game;
    GameWalk::Passage passage;
    FieldsPilot pilot;
    Vector<Vec3> homeward;
    GuidedWalk before;
    GuidedWalk after;
    Leg leg = Leg::Flights;
    int nextStop = 0;
};
} // namespace MissingFigure
