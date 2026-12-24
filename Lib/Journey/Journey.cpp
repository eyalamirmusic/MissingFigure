#include "Journey.h"

namespace MissingFigure
{
Journey::Journey(const WorldGraph& graphToUse)
    : world(&graphToUse)
{
    saved.stand.place = world->start().id;
    saved.safeStand = saved.stand;
    arriveAt(saved.stand.place);
}

Journey::Journey(const WorldGraph& graphToUse, const JourneyRecord& savedToUse)
    : world(&graphToUse)
    , saved(savedToUse)
{
    auto wasOnTheMove = saved.span.state == SpanState::Pressing
                        || saved.span.state == SpanState::Folding;

    if (world->findPlace(saved.safeStand.place) == nullptr)
    {
        saved.safeStand = {};
        saved.safeStand.place = world->start().id;
    }

    if (wasOnTheMove || world->findPlace(saved.stand.place) == nullptr)
        saved.stand = saved.safeStand;

    auto mechanism = SpanMechanism {};
    mechanism.restore(saved.span);

    if (saved.changes.contains(spanBuiltChange))
        saved.span = {SpanState::Built, 1.f};
    else
        recordSpan(mechanism.save());

    saved.places.addIfNotThere(world->start().id);
    arriveAt(saved.stand.place);
}

bool Journey::arriveAt(std::string_view id)
{
    const auto* place = world->findPlace(id);

    if (place == nullptr)
        return false;

    const auto* path = world->pathBetween(saved.stand.place, id);
    auto isNew = saved.places.addIfNotThere(place->id);

    if (path != nullptr && isOpen(*path))
        isNew |= saved.walked.addIfNotThere(path->id);

    saved.stand.place = place->id;
    return revealPaths() || isNew;
}

bool Journey::commit(std::string_view change)
{
    if (!world->knowsChange(change) || hasChange(change))
        return false;

    saved.changes.add(std::string {change});

    if (change == spanBuiltChange)
        saved.span = {SpanState::Built, 1.f};

    revealPaths();
    return true;
}

bool Journey::recordSpan(const SpanSave& span)
{
    // What is printed stays printed.
    if (hasChange(spanBuiltChange))
        return false;

    saved.span = span;
    return span.state == SpanState::Built && commit(spanBuiltChange);
}

bool Journey::stand(const JourneyStand& now, bool isSafe)
{
    if (world->findPlace(now.place) == nullptr)
        return false;

    auto isNew = now.place != saved.stand.place && arriveAt(now.place);
    saved.stand = now;

    if (isSafe)
        saved.safeStand = now;

    return isNew;
}

bool Journey::isDiscovered(const WorldPlace& place) const
{
    return saved.places.contains(place.id);
}

bool Journey::isDiscovered(const WorldPath& path) const
{
    return saved.paths.contains(path.id);
}

bool Journey::isWalked(const WorldPath& path) const
{
    return saved.walked.contains(path.id);
}

bool Journey::isOpen(const WorldPath& path) const
{
    return MissingFigure::isOpen(path, saved.changes);
}

bool Journey::hasChange(std::string_view change) const
{
    return saved.changes.contains(std::string {change});
}

const WorldPlace& Journey::place() const
{
    const auto* place = world->findPlace(saved.stand.place);
    return place != nullptr ? *place : world->start();
}

bool Journey::revealPaths()
{
    auto isNew = false;

    for (const auto& path: world->paths())
        if (isOpen(path)
            && (saved.places.contains(path.from) || saved.places.contains(path.to)))
            isNew |= saved.paths.addIfNotThere(path.id);

    return isNew;
}
} // namespace MissingFigure
