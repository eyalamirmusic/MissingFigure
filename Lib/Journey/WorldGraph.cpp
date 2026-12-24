#include "WorldGraph.h"

#include <cassert>

namespace MissingFigure
{
namespace
{
template <typename Item>
const Item* findById(const Vector<Item>& items, std::string_view id)
{
    for (const auto& item: items)
        if (item.id == id)
            return &item;

    return nullptr;
}

// "mill" starts "mill.door" but not "millpond".
bool startsPatch(std::string_view start, std::string_view patch)
{
    if (start.empty())
        return true;

    return patch.starts_with(start)
           && (patch.size() == start.size() || patch[start.size()] == '.');
}
} // namespace

bool WorldPath::joins(std::string_view a, std::string_view b) const
{
    return (from == a && to == b) || (from == b && to == a);
}

std::string_view WorldPath::otherEnd(std::string_view place) const
{
    if (place == from)
        return to;

    if (place == to)
        return from;

    return {};
}

bool isOpen(const WorldPath& path, const WorldChanges& changes)
{
    return path.opensWith.empty() || changes.contains(path.opensWith);
}

void WorldGraph::add(const WorldDistrict& district)
{
    for (const auto& place: district.places)
    {
        assert(findPlace(place.id) == nullptr);
        allPlaces.add(place);
    }

    for (const auto& path: district.paths)
    {
        assert(findPath(path.id) == nullptr);
        assert(findPlace(path.from) != nullptr && findPlace(path.to) != nullptr);
        allPaths.add(path);
    }

    allDistricts.add(district);
}

const WorldPlace* WorldGraph::findPlace(std::string_view id) const
{
    return findById(allPlaces, id);
}

const WorldPath* WorldGraph::findPath(std::string_view id) const
{
    return findById(allPaths, id);
}

const WorldPath* WorldGraph::pathBetween(std::string_view a,
                                         std::string_view b) const
{
    for (const auto& path: allPaths)
        if (path.joins(a, b))
            return &path;

    return nullptr;
}

const WorldPlace* WorldGraph::placeOfPatch(std::string_view scene,
                                           std::string_view patch) const
{
    const WorldPlace* best = nullptr;
    auto longest = -1;

    for (const auto& place: allPlaces)
    {
        if (place.scene != scene)
            continue;

        for (const auto& start: place.patches)
        {
            if ((int) start.size() > longest && startsPatch(start, patch))
            {
                best = &place;
                longest = (int) start.size();
            }
        }
    }

    return best;
}

bool WorldGraph::knowsChange(std::string_view change) const
{
    for (const auto& path: allPaths)
        if (!change.empty() && path.opensWith == change)
            return true;

    for (const auto& district: allDistricts)
        if (district.changes.contains(std::string {change}))
            return true;

    return false;
}

Vector<std::string> WorldGraph::route(std::string_view from,
                                      std::string_view to,
                                      const WorldChanges& changes) const
{
    struct Reached
    {
        std::string_view place;
        const WorldPath* path = nullptr;
        int previous = -1;
    };

    if (findPlace(from) == nullptr || findPlace(to) == nullptr)
        return {};

    auto reached = Vector<Reached> {{from}};

    auto isReached = [&](std::string_view place)
    {
        for (const auto& one: reached)
            if (one.place == place)
                return true;

        return false;
    };

    for (auto index = 0; index < reached.size() && !isReached(to); ++index)
    {
        auto place = reached[index].place;

        for (const auto& path: allPaths)
        {
            auto next = path.otherEnd(place);

            if (!next.empty() && isOpen(path, changes) && !isReached(next))
                reached.add({next, &path, index});
        }
    }

    auto result = Vector<std::string> {};

    for (auto last = 0; last < reached.size(); ++last)
        if (reached[last].place == to)
            for (auto at = last; reached[at].path != nullptr;
                 at = reached[at].previous)
                result.insert(0, reached[at].path->id);

    return result;
}
} // namespace MissingFigure
