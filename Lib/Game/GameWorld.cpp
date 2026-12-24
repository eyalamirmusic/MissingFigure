#include "GameWorld.h"

#include "CanalScene.h"
#include "CourtScene.h"
#include "DeskScene.h"
#include "FieldsScene.h"

namespace MissingFigure
{
namespace
{
OwningPointer<GameScene> openBookScene(std::string_view name, const Journey& journey)
{
    if (name == "court")
        return OwningPointer<GameScene> {new CourtScene};

    if (name == "desk")
        return OwningPointer<GameScene> {new DeskScene};

    if (name == "canal")
        return OwningPointer<GameScene> {new CanalScene {
            journey.hasChange(spanBuiltChange), journey.hasChange(birdFlownChange)}};

    if (name == "fields")
        return OwningPointer<GameScene> {
            new FieldsScene {journey.hasChange(streamRisenChange)}};

    return {};
}
} // namespace

GameWorld bookWorld()
{
    return {.graph = &worldGraph(),
            .crossings = placeCrossings(),
            .openScene = openBookScene,
            .beginsInThePrint = true};
}
} // namespace MissingFigure
