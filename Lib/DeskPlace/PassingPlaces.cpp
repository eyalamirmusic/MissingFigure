#include "PassingPlaces.h"

#include "DeskSite.h"

#include <BookPassage/PassagePath.h>
#include <Play/Footing.h>
#include <Reptiles/ReptileCircuit.h>

#include <algorithm>

namespace MissingFigure
{
namespace
{
constexpr auto placesPerUnit = 10.0;

int placeCount()
{
    static const auto count = (int) (deskCircuit().length() * placesPerUnit);
    return count;
}

int indexAt(double along)
{
    auto index = (int) (deskCircuit().wrapped(along) * placesPerUnit + 0.5);
    return index % placeCount();
}

// One animal at each of the places, as it goes by.
const Vector<BodyBeads>& passers()
{
    static const auto beads = []
    {
        auto result = Vector<BodyBeads> {};

        for (auto index = 0; index < placeCount(); ++index)
            result.add(BodyBeads::along(
                [&](float ahead)
                {
                    return deskCircuit().bodyAt((double) index / placesPerUnit
                                                + (double) ahead);
                }));

        return result;
    }();

    return beads;
}

// The least room to an animal that goes by this place, in desk units.
float roomBeside(const BodyBeads& visitor, int index)
{
    constexpr auto around = 25;
    auto least = 1.e6f;

    for (auto step = -around; step <= around; ++step)
    {
        auto at = (index + step + placeCount()) % placeCount();
        least = std::min(least, passers()[at].gapTo(visitor));
    }

    return least;
}

PassingPlace placeAt(int index)
{
    constexpr auto reach = 1.5f;

    // Metres.
    constexpr auto nearest = 1.2f;
    constexpr auto furthest = 5.f;
    constexpr auto stride = 0.1f;

    const auto& network = deskSite().network;
    auto round = deskToSite(deskCircuit().bodyAt((double) index / placesPerUnit));
    auto result = PassingPlace {};
    auto middle = network.closestTo(round, reach);

    if (!middle)
        return result;

    auto axes = network.axesAt(*middle);
    result.middle = axes.position;

    for (auto side = 0; side < 2; ++side)
    {
        auto way = side == 0 ? round.right() : -round.right();

        // The least that will do; more where there is ground for it.
        auto most = roomToLetBy + 0.01f;
        constexpr auto plenty = 0.13f;

        for (auto metres = nearest; metres < furthest; metres += stride)
        {
            auto travel =
                network.walk(*middle, patchDirection(axes, way), metres);
            auto beside = network.axesAt(travel.end);
            auto along = Frame::fromUpAndForward(
                beside.position, beside.up, round.forward);
            auto across =
                Frame::fromUpAndForward(beside.position, beside.up, way);
            auto facing = roomBeside(visitorBeads(along, 1.f), index);
            auto room =
                std::min(facing, roomBeside(visitorBeads(across, 1.f), index));

            // Where it is tight, for one who has turned along the round again.
            if (facing > plenty && !result.beside[side])
                result.beside[side] = beside.position;

            if (room > most)
            {
                most = room;
                result.beside[side] = beside.position;
            }

            if (room > plenty || travel.touchedWall)
                break;
        }
    }

    return result;
}
} // namespace

BodyBeads visitorBeads(const Frame& visitor, float form)
{
    constexpr auto ahead =
        Array<float, BodyBeads::count> {0.4f, 0.24f, 0.08f, -0.08f, -0.24f, -0.4f};
    constexpr auto person = 0.3f;
    constexpr auto lizard = 0.17f;

    auto radius = (person + (lizard - person) * form) / passageDeskScale;
    auto result = BodyBeads {};

    for (auto index = 0; index < BodyBeads::count; ++index)
    {
        auto at = visitor.pointAlong(0.f, 0.15f, ahead[index] * form);
        result.middles[index] = siteToDesk(visitor.movedTo(at)).position;
        result.radii[index] = radius;
    }

    return result;
}

const PassingPlace& passingPlaceAt(double along)
{
    static const auto places = []
    {
        auto result = Vector<PassingPlace> {};

        for (auto index = 0; index < placeCount(); ++index)
            result.add(placeAt(index));

        return result;
    }();

    return places[indexAt(along)];
}

float roomToPasser(const BodyBeads& visitor, double along)
{
    return roomBeside(visitor, indexAt(along));
}
} // namespace MissingFigure
