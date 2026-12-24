#include "SceneParts.h"

#include <cassert>

namespace MissingFigure
{
namespace
{
constexpr auto A = CourtGravity::A;
constexpr auto B = CourtGravity::B;
constexpr auto C = CourtGravity::C;

const auto right = Vec3 {1.f, 0.f, 0.f};
const auto above = Vec3 {0.f, 1.f, 0.f};
const auto near = Vec3 {0.f, 0.f, 1.f};

Vec3 study(float x, float y, float z)
{
    return Vec3 {x, y, z} * courtUnit;
}

class FigureList
{
public:
    explicit FigureList(const Vector<RelativitySeat>& seatsToUse)
        : seats(seatsToUse)
    {
    }

    Vector<RelativityFigure> build()
    {
        addPlayersPeople();
        addRightwardPeople();
        addOutwardPeople();
        return std::move(figures);
    }

private:
    // `foot` is in the study's units.
    RelativityFigure& add(const std::string& id,
                          CourtGravity gravity,
                          const Vec3& foot,
                          const Vec3& facing,
                          std::string_view surface,
                          float scale = 1.f)
    {
        auto number = (std::uint32_t) figures.size();
        auto& figure = figures.create();
        figure.id = id;
        figure.gravity = gravity;
        figure.scale = scale;
        figure.look = FigureLook::varied(1953u + number, firstFigureId + number);
        figure.look.stature = FigureSkeleton::defaultStature * scale;

        // Paler than the walls' shaded sides, darker than their lit ones.
        figure.look.skinTone = 1.f;
        figure.look.topTone *= 1.2f;
        figure.look.trouserTone *= 1.7f;
        figure.look.shoeTone *= 1.5f;
        figure.surface = std::string {surface};
        figure.frame =
            Frame::fromUpAndForward(foot * courtUnit, courtUp(gravity), facing);

        if (const auto* flight = courtLayout().findFlight(surface))
            setOnSlope(figure.frame, *flight);

        return figure;
    }

    static void setOnSlope(Frame& frame, const CourtFlight& flight)
    {
        auto fromFoot = frame.position - flight.foot.position;
        auto along = dot(fromFoot, flight.foot.forward);
        auto level = dot(fromFoot, flight.foot.up);
        frame.position +=
            flight.foot.up * (along * flight.rise / flight.run - level);
    }

    void setActivity(RelativityFigure& figure, Activity activity)
    {
        figure.activity = activity;

        if (hasProp(activity))
            figure.propObjectId = firstPropId + nextProp++;
    }

    void addPlayersPeople()
    {
        auto& player = add("A1", A, {-1.4f, -2.f, 11.1f}, right, "near.stair");
        player.look = {.skinTone = 0.8f,
                       .topTone = 0.52f,
                       .trouserTone = 0.5f,
                       .shoeTone = 0.36f,
                       .hasCuffMark = true,
                       .objectId = player.look.objectId};
        player.bearing = {.lean = radians(14.f), .headTurn = -radians(25.f)};
        player.steps.add({Side::Left, study(-1.75f, -2.f, 10.8f)});
        player.steps.add({Side::Right, study(-0.75f, -1.f, 11.5f)});
        player.holds.add({.side = Side::Right,
                          .point = study(-1.75f, 0.75f, 12.2f),
                          .fingers = {0.1f, -1.f, 0.1f},
                          .palm = {-0.3f, 0.f, 1.f},
                          .elbow = {1.f, 0.f, 0.6f},
                          .curl = 0.3f});

        auto& walker =
            add("A2", A, {-16.75f, 15.f, -1.4f}, -right, "left.landing", 1.1f);
        walker.holds.add({.side = Side::Left, .point = study(-18.f, 20.1f, -0.17f)});

        auto& descending =
            add("A3", A, {-8.3f, 12.f, -0.95f}, right, "left.stair", 1.2f);
        descending.approach = 1.f;
        descending.holds.add({.side = Side::Right,
                              .point = study(-9.9f, 19.f, -0.17f),
                              .fingers = {0.1f, 0.6f, 1.f},
                              .palm = {0.3f, -1.f, 0.6f},
                              .elbow = {1.f, -0.5f, 0.f}});

        auto& climbing =
            add("A4", A, {5.75f, 16.f, 9.35f}, near, "right.stair", 1.1f);
        climbing.approach = 1.f;
        climbing.holds.add(
            {.side = Side::Right, .point = study(5.12f, 18.7f, 8.8f)});

        auto& leaning = add("A5", A, {5.95f, 21.f, 20.5f}, -right, "upper.landing");
        leaning.bearing = {.lean = radians(16.f), .headNod = radians(14.f)};

        for (auto side: {Side::Left, Side::Right})
            leaning.holds.add(
                {.side = side,
                 .point = study(5.12f, 24.33f, 20.5f - 1.25f * signOf(side)),
                 .fingers = {-0.3f * signOf(side), -0.2f, -1.f},
                 .elbow = {signOf(side), -0.4f, 0.4f}});

        auto& reader = add("A6",
                           A,
                           {-5.2f, 18.25f, 1.45f},
                           {-1.f, 0.f, 0.45f},
                           "reader.ledge",
                           1.08f);
        reader.bearing.lean = -radians(5.f);
        setActivity(reader, Activity::SitReading);
        reader.furniture.chairHeight = 2.15f * courtUnit;
        reader.seat = "reader's seat";
    }

    void addRightwardPeople()
    {
        auto ahead = Vec3 {0.f, 0.35f, -0.94f};

        auto& husband = add("B1", B, {-10.24f, 40.f, -4.5f}, ahead, "couple.floor");
        setActivity(husband, Activity::ArmRoundCompanion);
        husband.companion = {.side = Side::Left, .distance = 0.44f};
        husband.companionId = "B2";
        husband.approach = 0.9f;

        auto& wife =
            add("B2", B, {-10.24f, 38.3f, -5.4f}, ahead, "couple.floor", 0.94f);
        wife.hasSkirt = true;
        setActivity(wife, Activity::ArmRoundCompanion);
        wife.companion = {
            .side = Side::Right, .distance = 0.44f, .isRoundWaist = true};
        wife.companionId = "B1";
        wife.approach = 1.05f;

        auto& leaner = add("B3", B, {-9.5f, 32.8f, -8.6f}, near, "sill.terrace");
        leaner.bearing.lean = radians(12.f);

        for (auto side: {Side::Left, Side::Right})
            leaner.holds.add(
                {.side = side,
                 .point = study(-12.f, 31.7f - 1.1f * signOf(side), -7.3f),
                 .fingers = {-0.2f * signOf(side), -0.5f, -1.f},
                 .elbow = {signOf(side), -0.2f, 0.5f}});

        auto& descending =
            add("B4", B, {-1.25f, 34.9f, 3.9f}, near, "top.stair.B", 1.03f);
        descending.approach = 1.f;

        auto& sackBearer =
            add("B5", B, {5.f, 21.75f, 2.5f}, above, "recess.stair", 0.93f);
        setActivity(sackBearer, Activity::CarrySack);
        sackBearer.approach = 1.f;

        auto& basketBearer =
            add("B6", B, {-1.f, 4.2f, -5.4f}, -above, "left.underside", 1.2f);
        basketBearer.bearing.lean = -radians(6.f);
        setActivity(basketBearer, Activity::CarryBasket);
        basketBearer.approach = 1.f;
        basketBearer.holds.add({.side = Side::Right,
                                .point = study(-4.6f, 2.3f, -4.8f),
                                .fingers = {-1.f, -0.4f, -0.2f},
                                .palm = {0.f, -0.3f, 1.f},
                                .curl = 1.2f});
        basketBearer.holds.add({.side = Side::Left,
                                .point = study(-4.6f, 2.3f, -4.3f),
                                .fingers = {1.f, -0.4f, -0.2f},
                                .palm = {0.f, -0.3f, 1.f},
                                .curl = 1.2f});
    }

    void addOutwardPeople()
    {
        auto& climbing =
            add("C1", C, {-1.75f, 31.8f, 4.f}, right, "top.stair.C", 1.06f);
        climbing.approach = 1.f;
        climbing.holds.add(
            {.side = Side::Right, .point = study(0.1f, 29.62f, 10.95f)});

        auto& attendant =
            add("C2", C, {7.4f, 10.2f, 5.75f}, -above, "right.underside", 1.2f);
        setActivity(attendant, Activity::CarryTray);
        attendant.approach = 1.f;
        attendant.holds.add(
            {.side = Side::Right, .point = study(5.2f, 9.4f, 10.5f)});

        addDiner("C3", "chair C3", 1.f);
        addDiner("C4", "chair C4", 1.08f);
    }

    void addDiner(const std::string& id, std::string_view seatName, float scale)
    {
        for (const auto& seat: seats)
        {
            if (seat.name != seatName)
                continue;

            auto& diner = add(id,
                              C,
                              seat.placement.position / courtUnit,
                              seat.placement.forward,
                              "diners' platform",
                              scale);
            diner.seat = seat.name;
            diner.furniture.chairHeight = chairHeight;
            diner.furniture.tableHeight = tableHeight;
            diner.frame.position -= diner.frame.up * chairHeight;
            setActivity(diner, Activity::EatAtTable);
            return;
        }

        assert(false);
    }

    // Of the gardens' chairs and cloth.
    static constexpr auto chairHeight = 0.46f;
    static constexpr auto tableHeight = 2.7f * courtUnit;

    const Vector<RelativitySeat>& seats;
    Vector<RelativityFigure> figures;
    std::uint32_t nextProp = 0;
};
} // namespace

Vector<RelativityFigure> relativityFigures(const Vector<RelativitySeat>& seats)
{
    return FigureList {seats}.build();
}

Vector<RelativityRoute> relativityRoutes()
{
    return {
        {"top stair, down for B", {"B4"}, {"top.stair.B", "top.stair.B.low"}},
        {"top stair, up for C", {"C1"}, {"top.stair.C", "top.landing.C"}},
        {"attendant", {"C2"}, {"right.underside", "right.wall"}},
        {"couple", {"B1", "B2"}, {"couple.floor"}},
        {"sack bearer", {"B5"}, {"recess.foot", "recess.stair"}},
        {"basket bearer", {"B6"}, {"left.underside", "left.wall.head", "left.wall"}},
        {"left stair",
         {"A2", "A3"},
         {"left.landing", "left.landing.edge", "left.stair", "corner.landing"}},
        {"right stair",
         {"A4"},
         {"right.foot", "right.stair.low", "right.stair", "upper.landing"}},
    };
}
} // namespace MissingFigure
