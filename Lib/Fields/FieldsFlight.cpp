#include "FieldsFlight.h"

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
namespace
{
// Of the line that is flown from, past the middle of the ridge: whoever only walks up
// there and back stays on the ground.
constexpr auto pastTheMiddle = 2.f;
constexpr auto lineWidth = 8.f;

TakeOffSpot takeOffSpot()
{
    auto top = fieldsTakeOff();
    return {.frame = top.movedTo(top.position + top.forward * pastTheMiddle),
            .width = lineWidth};
}
} // namespace

PlayerWings fieldsWings()
{
    auto wings = PlayerWings {};

    // Over the spires, and up to a little above the print's own eye.
    wings.airspace = {.from = FieldsLayout::eyeOverGround,
                      .to = {0.f, -210.f},
                      .radius = 190.f,
                      .lowest = 30.f,
                      .highest = FieldsLayout::eyeHeight + 6.f};

    // The whole land is crossed in a quarter of a minute, and climbed over in as much.
    wings.limits = {.cruiseSpeed = 16.f,
                    .turnRate = 0.5f,
                    .climbRate = 7.f,
                    .diveRate = 9.f,
                    .landingRate = 6.f};
    wings.takeOffs.add(takeOffSpot());

    // For FieldsCrossing.
    wings.counterpart = BirdLook::light();
    return wings;
}

FieldsPilot::FieldsPilot(const Vector<Vector<Vec3>>& flightsToMake)
    : flights(flightsToMake)
{
}

PlayerInput FieldsPilot::input(const PlayablePlace& place)
{
    if (place.isInAir())
    {
        wasInAir = true;
        walk.reset();
        return isDone() ? PlayerInput {} : steer(place);
    }

    if (wasInAir)
    {
        wasInAir = false;
        ++landed;
        next = 0;
    }

    return isDone() ? PlayerInput {} : goToRidge(place);
}

PlayerInput FieldsPilot::steer(const PlayablePlace& place)
{
    constexpr auto nearEnough = 25.f;
    constexpr auto fullTurn = 0.4f;
    constexpr auto fullClimb = 8.f;

    const auto& way = flights[landed];
    auto body = place.playerFrame();

    if (next < way.size()
        && length(levelOf(way[next]) - levelOf(body.position)) < nearEnough)
        ++next;

    if (next >= way.size())
        return {.shouldInteract = true};

    auto toward = body.pointToLocal(way[next]);
    auto angle = std::atan2(toward.x, -toward.z);
    return {.move = {std::clamp(angle / fullTurn, -1.f, 1.f),
                     std::clamp(toward.y / fullClimb, -1.f, 1.f)}};
}

PlayerInput FieldsPilot::goToRidge(const PlayablePlace& place)
{
    constexpr auto runUp = 3.5f;

    auto line = takeOffSpot().frame;

    auto isStreamThere =
        place.description().network.find("fields.stream.landing") >= 0;

    if (!walk)
        walk.emplace(fieldsRoute({place.playerFrame().position,
                                  line.position - line.forward * runUp},
                                 isStreamThere ? FieldsStream::There
                                               : FieldsStream::None));

    if (auto move = walk->move(place); !walk->isDone())
        return {.move = move};

    auto view = place.heading();
    return {.move = {dot(line.forward, view.right()),
                     dot(line.forward, view.forward)}};
}

Vector<Vector<Vec3>> fieldsFlights()
{
    return {{{-95.f, 45.f, -208.f},
             {-140.f, 75.f, -130.f},
             {-120.f, 115.f, -20.f},
             {-75.f, 140.f, 100.f},
             {0.f, 142.f, 190.f},
             {15.f, 142.f, 110.f},
             {0.f, 142.f, 50.f},
             {-60.f, 120.f, 5.f},
             {-130.f, 85.f, -10.f},
             {-95.f, 55.f, 75.f},
             {-75.f, 45.f, 0.f}},
            {{-60.f, 45.f, -215.f},
             {-60.f, 60.f, -300.f},
             {0.f, 65.f, -345.f},
             {80.f, 60.f, -320.f},
             {135.f, 50.f, -245.f},
             {100.f, 42.f, -190.f}}};
}
} // namespace MissingFigure
