#pragma once

#include <Core/Maths.h>

#include <string>
#include <string_view>

namespace MissingFigure
{
// What a place is drawn as on the map.
enum class MapEmblem
{
    // Only its paths show.
    None,
    StairTriangle,
    Garden,
    LowDoor,
    OpenBook,
    TiledPage,
    CurlingMargin,
    Bridge,
    Mill,
    BrokenStair,
    LizardPanel,
    BirdArch,
    DayAndNight,

    // The span: drawn along the bends of the paths it is made of.
    Crease
};

// Metres on the sheet, x right and y up from its middle.
struct MapSpot
{
    MapEmblem emblem = MapEmblem::None;
    Vec2 middle;
    float size = 0.12f;

    // Where the player's outline is while they are here.
    Vec2 stand;
};

struct WorldPlace
{
    // Saved, so never renamed.
    std::string id;
    std::string district;

    // The simulated place it is part of, and an anchor of that place's layout to
    // arrive at. The anchor may be empty.
    std::string scene;
    std::string anchor;

    // The walkable patches it is made of, by the start of their dotted ids. The
    // longest match wins, and an empty one takes the rest of the scene.
    Vector<std::string> patches;

    MapSpot map;
};

// A way between two places, always open in both directions or in neither.
struct WorldPath
{
    bool joins(std::string_view a, std::string_view b) const;

    // Empty when the place is at neither end.
    std::string_view otherEnd(std::string_view place) const;

    std::string id;
    std::string from;
    std::string to;

    // The permanent change that opens it; empty when it always was.
    std::string opensWith;

    // Where a path between two scenes leaves each of them.
    std::string fromAnchor;
    std::string toAnchor;

    // What the drawn path passes through on its way.
    Vector<Vec2> bends;

    // Part of the emblem of the place at one end rather than a path of its own.
    bool isDrawnByPlace = false;
};

using WorldChanges = Vector<std::string>;

struct WorldDistrict
{
    Vector<WorldPlace> places;
    Vector<WorldPath> paths;

    // The permanent changes that open no path.
    WorldChanges changes;

    // Water on the map, from end to end; empty when there is none.
    Vector<Vec2> river;
    float riverWidth = 0.f;
};

// The places there are and how they join: the one answer for the player, the
// inhabitants and the map. A later district is one more add().
class WorldGraph
{
public:
    void add(const WorldDistrict& district);

    const Vector<WorldPlace>& places() const { return allPlaces; }
    const Vector<WorldPath>& paths() const { return allPaths; }
    const Vector<WorldDistrict>& districts() const { return allDistricts; }

    // Null when there is none.
    const WorldPlace* findPlace(std::string_view id) const;
    const WorldPath* findPath(std::string_view id) const;
    const WorldPath* pathBetween(std::string_view a, std::string_view b) const;
    const WorldPlace* placeOfPatch(std::string_view scene,
                                   std::string_view patch) const;

    bool knowsChange(std::string_view change) const;

    // The path ids to follow, fewest first. Empty when there is no way.
    Vector<std::string> route(std::string_view from,
                              std::string_view to,
                              const WorldChanges& changes) const;

    // Where a new journey begins.
    const WorldPlace& start() const { return allPlaces.front(); }

private:
    Vector<WorldDistrict> allDistricts;
    Vector<WorldPlace> allPlaces;
    Vector<WorldPath> allPaths;
};

bool isOpen(const WorldPath& path, const WorldChanges& changes);

// The lizard pressed into the canal's panel, and the stair it became.
constexpr auto spanBuiltChange = "canal.span-built";

// The white bird has let go of its arch under the garden.
constexpr auto birdFlownChange = "canal.bird-flown";

// The sky between the two joined flights has become a stream in the fields.
constexpr auto streamRisenChange = "fields.stream-risen";

// The court, the desk, the canal and the fields.
const WorldGraph& worldGraph();
} // namespace MissingFigure
