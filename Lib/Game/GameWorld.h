#pragma once

#include "GameScene.h"

#include <Journey/Journey.h>

#include <functional>

namespace MissingFigure
{
// What a GameSession is played in.
struct GameWorld
{
    // Must outlive the session.
    const WorldGraph* graph = nullptr;

    // Those that are active decide which scenes there are.
    Vector<PlaceCrossing> crossings;

    // Makes the scene of this name, as the journey has left it.
    std::function<OwningPointer<GameScene>(std::string_view name,
                                           const Journey& journey)>
        openScene;

    // Whether a new journey begins as the player in the court's print.
    bool beginsInThePrint = false;
};

// The court, the canal, the desk, the fields and all that is between them. A new scene
// is added here and its crossings made active in placeCrossings().
GameWorld bookWorld();
} // namespace MissingFigure
