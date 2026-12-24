#include "TributaryCourse.h"

#include "FieldsGround.h"

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
namespace
{
constexpr auto head = Vec2 {-44.f, -167.5f};
constexpr auto cottageBend = Vec2 {-86.f, -167.5f};
constexpr auto fenceBend = Vec2 {-98.f, -147.5f};
constexpr auto mouthZ = -140.5f;
constexpr auto underLand = -0.05f;

// The blockers' own room beyond the toe.
constexpr auto clear = 0.1f;

Vec3 raised(const Vec2& place, float height)
{
    return {place.x, height, place.y};
}

class CourseBuilder
{
public:
    StreamCourse build()
    {
        layStations();
        findCrest();
        addFloors();
        addFootprint();
        addPath();
        return std::move(course);
    }

private:
    void add(const Vec2& centre, const Vec2& flow)
    {
        auto station = StreamStation {};
        station.centre = centre;
        station.flow = flow;
        station.right = {-flow.y, flow.x};
        station.water = StreamCourse::waterHeight;
        station.bank = StreamCourse::bankHeight;
        station.toe = underLand;

        if (!course.stations.empty())
        {
            const auto& last = course.stations.back();
            station.metres = last.metres + distance(last.centre, centre);
        }

        course.stations.add(station);
    }

    int last() const { return course.stations.size() - 1; }

    // From as far before the corner as after it.
    void addBend(const Vec2& corner, const Vec2& in, const Vec2& out, float reach)
    {
        constexpr auto pieces = 6;
        auto from = corner - in * reach;
        auto to = corner + out * reach;

        for (auto piece = 1; piece <= pieces; ++piece)
        {
            auto t = (float) piece / (float) pieces;
            auto s = 1.f - t;
            add(from * (s * s) + corner * (2.f * s * t) + to * (t * t),
                normalize(in * s + out * t));
        }
    }

    void layStations()
    {
        constexpr auto rampHalf = 0.9f;
        constexpr auto rampMiddle = 10.f;
        constexpr auto cottageReach = 6.f;
        constexpr auto fenceReach = 3.f;

        auto mouth = Vec2 {-fieldsLayout().innerBank.xAt(mouthZ), mouthZ};
        auto first = normalize(cottageBend - head);
        auto second = normalize(fenceBend - cottageBend);
        auto third = normalize(mouth - fenceBend);
        auto firstLength = distance(cottageBend, head);
        auto secondLength = distance(fenceBend, cottageBend);
        auto thirdLength = distance(mouth, fenceBend);

        add(head, first);
        add(head + first * (rampMiddle - rampHalf), first);
        course.ridgeRamp = last();

        for (auto metres:
             {rampMiddle + rampHalf, 18.f, 27.f, firstLength - cottageReach})
            add(head + first * metres, first);

        addBend(cottageBend, first, second, cottageReach);

        // Where the feet of both its ramps lie within one strip of the land.
        constexpr auto bridgeMiddle = 12.95f;
        add(cottageBend + second * (bridgeMiddle - rampHalf), second);
        course.bridge = last();
        add(cottageBend + second * (bridgeMiddle + rampHalf), second);
        add(cottageBend + second * 15.3f, second);
        course.link = last();
        add(cottageBend + second * 19.2f, second);
        course.walkedEnd = last();
        add(cottageBend + second * (secondLength - fenceReach), second);
        addBend(fenceBend, second, third, fenceReach);

        // Over the crest of the dike and down its side into the river.
        auto addMouth = [&](float beyond, float water, float bank, float toe)
        {
            add(fenceBend + third * (thirdLength + beyond), third);
            auto& station = course.stations.back();
            station.water = water;
            station.bank = bank;
            station.toe = toe;
        };

        addMouth(-1.2f, StreamCourse::waterHeight, 0.84f, underLand);
        addMouth(0.f, 0.14f, 0.32f, -0.7f);
        addMouth(0.35f, -0.54f, -0.3f, -1.2f);
        addMouth(2.2f, -0.57f, -0.75f, -1.4f);
    }

    void findCrest()
    {
        const auto& dikes = fieldsLayout().innerDike;
        auto index =
            dikes.getIndexIf([](const RiverDike& dike)
                             { return dike.waterside.y < fieldsCrestSouth; });
        auto crest = [&](const RiverDike& dike)
        { return raised(mirroredAcross(dike.crestFar), dike.height); };

        course.crestEnd = crest(dikes[index]);
        course.crestOnward = crest(dikes[index + 1]);
    }

    // Between two stations and two distances aside.
    void addFloor(const std::string& name,
                  int station,
                  float from,
                  float to,
                  float fromHeight,
                  float toHeight)
    {
        const auto& a = course.stations[station];
        const auto& b = course.stations[station + 1];
        course.floors.add({"fields.stream." + name,
                           {a.aside(from, fromHeight),
                            a.aside(to, toHeight),
                            b.aside(to, toHeight),
                            b.aside(from, fromHeight)}});
    }

    void addFloors()
    {
        constexpr auto bank = StreamCourse::bankHeight;
        constexpr auto near = StreamCourse::walkNear;
        constexpr auto far = StreamCourse::crestFar;
        constexpr auto foot = StreamCourse::rampReach;

        for (auto index = 0; index < course.walkedEnd; ++index)
            addFloor("bank." + std::to_string(index), index, near, far, bank, bank);

        auto bridge = course.bridge;
        addFloor("landing", bridge, -near, -far, bank, bank);
        addFloor("bridge.dike", bridge, near, 0.f, bank, course.bridgeHeight);
        addFloor("bridge.mill", bridge, 0.f, -near, course.bridgeHeight, bank);
        addFloor("ramp.ridge", course.ridgeRamp, far, foot, bank, fieldsGroundLift);
        addFloor("ramp.dike", bridge, far, foot, bank, fieldsGroundLift);
        addFloor("ramp.mill", bridge, -far, -foot, bank, fieldsGroundLift);

        auto from = course.stations[course.link].aside(far, bank);
        auto to = course.stations[course.link + 1].aside(far, bank);
        course.floors.add({"fields.stream.link.north",
                           {course.crestEnd, course.crestOnward, from}});
        course.floors.add({"fields.stream.link.south", {course.crestEnd, from, to}});
    }

    void addFootprint()
    {
        constexpr auto reach = StreamCourse::toeReach + clear;
        const auto& stations = course.stations;

        auto addPiece = [&](int station, float from, float to)
        {
            const auto& a = stations[station];
            const auto& b = stations[station + 1];
            course.footprint.add(
                {a.aside(from), a.aside(to), b.aside(to), b.aside(from)});
        };

        for (auto index = 0; index < last(); ++index)
            addPiece(index, reach, -reach);

        auto round = GroundOutline {};
        constexpr auto pieces = 6;

        for (auto piece = 0; piece <= pieces; ++piece)
        {
            auto angle = pi * (float) piece / (float) pieces;
            const auto& first = stations[0];
            round.add(
                first.centre
                + (first.right * std::cos(angle) - first.flow * std::sin(angle))
                      * reach);
        }

        course.footprint.add(round);

        constexpr auto far = StreamCourse::crestFar;
        constexpr auto foot = StreamCourse::rampReach;
        addPiece(course.ridgeRamp, far, foot);
        addPiece(course.bridge, far, foot);
        addPiece(course.bridge, -far, -foot);

        // The link, and the corner it would cut off between dike, fence and stream.
        course.footprint.add({{-110.5f, -162.5f},
                              {-96.3f, -157.5f},
                              {-94.f, -150.f},
                              {-98.f, -148.5f},
                              {-110.f, -156.f}});
    }

    void addPath()
    {
        const auto& a = course.stations[course.bridge];
        const auto& b = course.stations[course.bridge + 1];
        auto foot = -StreamCourse::rampReach;
        auto gate = fieldsArrival();
        auto outside = gate.position - gate.forward * 3.8f;
        course.path = {(a.aside(foot) + b.aside(foot)) * 0.5f,
                       {-76.5f, -143.f},
                       {gate.position.x, gate.position.z},
                       {outside.x, outside.z}};
    }

    StreamCourse course;
};
} // namespace

Vec3 StreamStation::aside(float metresAside, float height) const
{
    return raised(aside(metresAside), height);
}

const StreamCourse& streamCourse()
{
    static const auto course = CourseBuilder {}.build();
    return course;
}

bool isInStreamCourse(const Vec3& place, float margin)
{
    auto here = Vec2 {place.x, place.z};

    auto isIn = [&](const GroundOutline& outline)
    {
        auto turn = outlineArea(outline) < 0.f ? -1.f : 1.f;

        for (auto index = 0; index < outline.size(); ++index)
        {
            const auto& from = outline[index];
            auto along = normalize(outline[(index + 1) % outline.size()] - from);
            auto outward = Vec2 {along.y, -along.x} * turn;

            if (dot(here - from, outward) > margin)
                return false;
        }

        return true;
    };

    const auto& footprint = streamCourse().footprint;
    return std::any_of(footprint.begin(), footprint.end(), isIn);
}
} // namespace MissingFigure
