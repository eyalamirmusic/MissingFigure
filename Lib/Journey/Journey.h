#pragma once

#include "WorldGraph.h"

#include <Span/SpanMechanism.h>
#include <Traversal/Walker.h>

namespace MissingFigure
{
enum class PlayerForm
{
    Person,
    Lizard,
    Ink
};

struct JourneyStand
{
    bool operator==(const JourneyStand&) const = default;

    // A WorldPlace's id.
    std::string place;

    // On that place's scene. The patch may be gone since the save was made, and is
    // empty before the first step; the place's anchor will do then.
    WalkerPose pose;
    PlayerForm form = PlayerForm::Person;
};

// Everything that is saved. Ids this version does not know stay in the lists, so a
// save survives a visit to an older or newer book.
struct JourneyRecord
{
    bool operator==(const JourneyRecord&) const = default;

    Vector<std::string> places;
    Vector<std::string> paths;
    Vector<std::string> walked;
    WorldChanges changes;
    JourneyStand stand;
    JourneyStand safeStand;
    SpanSave span;
};

// What the player has found and changed. The graph must outlive it.
class Journey
{
public:
    explicit Journey(const WorldGraph& graphToUse = worldGraph());

    // Puts right whatever was interrupted: a fold comes back finished with the
    // player on their safe stand, a press undone.
    Journey(const WorldGraph& graphToUse, const JourneyRecord& saved);

    const WorldGraph& graph() const { return *world; }
    const JourneyRecord& record() const { return saved; }

    // Discovers the place and the open paths that leave it, and walks the open path
    // from where the player was, if one leads here. True when anything was new, so
    // it is time to save. An unknown place changes nothing.
    bool arriveAt(std::string_view place);

    // True the first time only, and never for a change the graph does not know.
    bool commit(std::string_view change);

    // Follows the mechanism; commits spanBuiltChange when the fold is done.
    bool recordSpan(const SpanSave& span);

    // Every step or so; `isSafe` when Walker::safePose() is where they are. True
    // when they came to a new place.
    bool stand(const JourneyStand& now, bool isSafe);

    bool isDiscovered(const WorldPlace& place) const;
    bool isDiscovered(const WorldPath& path) const;
    bool isWalked(const WorldPath& path) const;
    bool isOpen(const WorldPath& path) const;
    bool hasChange(std::string_view change) const;

    // The place the player is in.
    const WorldPlace& place() const;

private:
    bool revealPaths();

    const WorldGraph* world;
    JourneyRecord saved;
};
} // namespace MissingFigure
