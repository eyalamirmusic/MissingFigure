#include "PassageParts.h"

#include <Desk/DeskLayout.h>

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
namespace
{
BookPassage buildPassage()
{
    auto passage = BookPassage {};
    addPassageGround(passage);
    addPassageStack(passage);
    addPassageSurfaces(passage);
    return passage;
}

Vector<RouteStop> buildWalk()
{
    auto stops = Vector<RouteStop> {};

    // Each patch's origin is in its middle.
    for (const auto& patch: bookPassage().network.patches())
        stops.add({patch.id, {}});

    return stops;
}
} // namespace

bool PassageEnd::contains(const Vec3& feet) const
{
    constexpr auto below = 0.1f;

    auto local = frame.pointToLocal(feet);
    return std::abs(local.x) <= size.x * 0.5f && std::abs(local.z) <= size.z * 0.5f
           && local.y >= -below && local.y <= size.y;
}

Frame PassageEnd::joint() const
{
    return frame.movedTo(frame.pointAlong(0.f, 0.f, size.z * 0.5f));
}

const PassageEnd* BookPassage::findEnd(std::string_view name) const
{
    for (const auto& end: ends)
        if (end.name == name)
            return &end;

    return nullptr;
}

const BookPassage& bookPassage()
{
    static const auto passage = buildPassage();
    return passage;
}

Frame passageDesk()
{
    // The foot of the book's fore-edge at its far end, going the way the walk does.
    auto book = DeskLayout::bigBook();
    auto foot = book.pointAlong(
        DeskLayout::bigBookSize.x * 0.5f, 0.f, DeskLayout::bigBookSize.z * 0.5f);
    auto there =
        Frame::fromUpAndForward(foot * passageDeskScale, book.up, -book.forward);

    return passageSection(passageLength) * there.inverse();
}

float passageAlong(const Vec3& feet)
{
    constexpr auto beyond = 10.f;

    // Outside the turn a point is ahead of every section before its own.
    auto low = -beyond;
    auto high = passageLength + beyond;

    for (auto step = 0; step < 32; ++step)
    {
        auto middle = (low + high) * 0.5f;
        auto section = passageSection(middle);

        if (dot(feet - section.position, section.forward) > 0.f)
            low = middle;
        else
            high = middle;
    }

    return (low + high) * 0.5f;
}

float passageChange(float along)
{
    return passageEase(
        along, passageChangeStart / passageLength, passageChangeEnd / passageLength);
}

BodyFields passageBodyFields()
{
    auto fields = BodyFields {};
    fields.change = [](const SurfacePoint& point)
    {
        const auto& network = bookPassage().network;
        return passageChange(passageAlong(network.axesAt(point).position));
    };
    return fields;
}

const Vector<RouteStop>& passageWalk()
{
    static const auto stops = buildWalk();
    return stops;
}
} // namespace MissingFigure
