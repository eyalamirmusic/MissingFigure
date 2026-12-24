#include "Tributary.h"

#include "FieldsFlight.h"
#include "FieldsLand.h"

#include <Core/MeshShapes.h>
#include <Figures/Curves.h>

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
namespace
{
constexpr auto bridgeObject = std::uint32_t {952};
constexpr auto worldUp = Vec3 {0.f, 1.f, 0.f};

// Of the way down out of the sky, below the lowest flight.
constexpr auto skyHeight = 24.f;
constexpr auto fallStart = 1.6f;

// From 0, nothing, to 1.
struct Growth
{
    float banks = 1.f;
    float water = 1.f;
    float bridge = 1.f;
};

Growth growthAt(float seconds)
{
    return {.banks = easeBetween(Tributary::riseSeconds, 9.5f, seconds),
            .water = easeBetween(8.5f, 11.f, seconds),
            .bridge = easeBetween(10.5f, Tributary::wholeSeconds, seconds)};
}

// All of it comes up out of the land together, crests first.
float sunk(const Growth& growth)
{
    constexpr auto whole = 1.6f;
    return (1.f - growth.banks) * -whole;
}

float waterAt(const StreamStation& station, const Growth& growth)
{
    constexpr auto empty = 0.6f;
    return station.water - (1.f - growth.water) * empty + sunk(growth);
}

class StreamBuilder
{
public:
    explicit StreamBuilder(const Growth& growthToUse)
        : growth(growthToUse)
    {
    }

    MeshData build()
    {
        addWater();
        addBanks();
        addRamps();
        addLink();

        if (growth.bridge > 0.f)
        {
            addBridge();
            addPath();
        }

        return std::move(mesh);
    }

private:
    static FieldsInk earth(float value)
    {
        return {.value = value, .objectId = dikeObject};
    }

    void addTop(const Vector<Vec3>& corners, const FieldsInk& ink)
    {
        addFieldsFace(mesh, corners, worldUp, ink);
    }

    void addWater()
    {
        constexpr auto reach = StreamCourse::waterReach;

        auto addPiece =
            [&](const Vector<Vec3>& corners, const StreamStation& station)
        {
            auto first = mesh.vertices.size();
            addTop(corners,
                   {.value = 0.86f,
                    .medium = Medium::Woodcut,
                    .objectId = waterObject,
                    .marksAlong = station.flow});

            // One sheet of marks for the whole stream.
            for (auto index = first; index < mesh.vertices.size(); ++index)
            {
                auto& vertex = mesh.vertices[index];
                auto from =
                    Vec2 {vertex.position.x, vertex.position.z} - station.centre;
                vertex.surface = {station.metres + dot(from, station.flow),
                                  dot(from, station.right)};
                vertex.normal = worldUp;
            }
        };

        for (auto index = 0; index + 1 < stations.size(); ++index)
        {
            const auto& a = stations[index];
            const auto& b = stations[index + 1];
            addPiece({a.aside(reach, waterAt(a, growth)),
                      a.aside(-reach, waterAt(a, growth)),
                      b.aside(-reach, waterAt(b, growth)),
                      b.aside(reach, waterAt(b, growth))},
                     a);
        }

        const auto& first = stations[0];
        auto pool = Vector<Vec3> {};

        for (auto piece = 0; piece <= headPieces; ++piece)
            pool.add(roundHead(piece, reach, waterAt(first, growth)));

        addPiece(pool, first);
    }

    static Vec3 roundHead(int piece, float reach, float height)
    {
        const auto& first = streamCourse().stations[0];
        auto angle = pi * (float) piece / (float) headPieces;
        auto place =
            first.centre
            + (first.right * std::cos(angle) - first.flow * std::sin(angle)) * reach;
        return {place.x, height, place.y};
    }

    // From below the water, over the crest, to the land, one place after another as
    // `pointAt` has them for a distance and a height.
    template <typename From, typename To>
    void addBank(const StreamStation& a,
                 const StreamStation& b,
                 const From& fromAt,
                 const To& toAt)
    {
        auto down = sunk(growth);

        auto section = [&](const StreamStation& station, const auto& pointAt)
        {
            return Array<Vec3, 5> {
                pointAt(1.25f, station.water - 0.5f + down),
                pointAt(1.75f, station.water + 0.05f + down),
                pointAt(StreamCourse::crestNear, station.bank + down),
                pointAt(StreamCourse::crestFar, station.bank + down),
                pointAt(StreamCourse::toeReach, station.toe + down)};
        };

        auto from = section(a, fromAt);
        auto to = section(b, toAt);
        const float tones[] = {fieldsBlack, 0.8f, 0.9f, fieldsGrey};

        for (auto strip = 0; strip < 4; ++strip)
            addTop({from[strip], to[strip], to[strip + 1], from[strip + 1]},
                   earth(tones[strip]));
    }

    void addBanks()
    {
        for (auto side: {-1.f, 1.f})
        {
            auto beside = [&](const StreamStation& station)
            {
                return [&, side](float reach, float height)
                { return station.aside(reach * side, height); };
            };

            for (auto index = 0; index + 1 < stations.size(); ++index)
                addBank(stations[index],
                        stations[index + 1],
                        beside(stations[index]),
                        beside(stations[index + 1]));
        }

        for (auto piece = 0; piece < headPieces; ++piece)
        {
            auto at = [](int number)
            {
                return [number](float reach, float height)
                { return roundHead(number, reach, height); };
            };

            addBank(stations[0], stations[0], at(piece), at(piece + 1));
        }
    }

    Vec3 lowered(Vec3 point) const
    {
        point.y += sunk(growth);
        return point;
    }

    void addRamps()
    {
        for (const auto& floor: streamCourse().floors)
        {
            if (floor.id.find("ramp") == std::string::npos)
                continue;

            auto high = Vector<Vec3> {};
            auto low = Vector<Vec3> {};

            for (const auto& corner: floor.corners)
            {
                high.add(lowered(corner));
                low.add(lowered({corner.x, -0.1f, corner.z}));
            }

            addFieldsMass(mesh, low, high, earth(0.9f));
        }
    }

    void addLink()
    {
        const auto& course = streamCourse();

        for (const auto& floor: course.floors)
            if (floor.id.find("link") != std::string::npos)
                addTop({lowered(floor.corners[0]),
                        lowered(floor.corners[1]),
                        lowered(floor.corners[2])},
                       earth(0.9f));

        // Down to the land on both sides.
        auto addSide = [&](const Vec3& from, const Vec3& to, float away)
        {
            constexpr auto run = StreamCourse::toeReach - StreamCourse::crestFar;
            auto along = normalize(Vec3 {to.x - from.x, 0.f, to.z - from.z});
            auto outward = cross(along, worldUp) * (away * run);
            auto foot = [&](const Vec3& top)
            { return Vec3 {top.x + outward.x, -0.05f, top.z + outward.z}; };
            addTop(
                {lowered(from), lowered(to), lowered(foot(to)), lowered(foot(from))},
                earth(fieldsGrey));
        };

        constexpr auto far = StreamCourse::crestFar;
        constexpr auto bank = StreamCourse::bankHeight;
        addSide(course.crestOnward, stations[course.link].aside(far, bank), -1.f);
        addSide(course.crestEnd, stations[course.link + 1].aside(far, bank), 1.f);
    }

    // Out from either bank until the halves meet.
    void addBridge()
    {
        constexpr auto near = StreamCourse::walkNear;
        constexpr auto thickness = 0.24f;
        constexpr auto railHeight = 0.85f;
        const auto& a = stations[streamCourse().bridge];
        const auto& b = stations[streamCourse().bridge + 1];

        auto wood = SurfaceStyle {
            .tone = 0.25f, .medium = Medium::Paper, .objectId = bridgeObject};

        auto addBar = [&](const Vec3& from, const Vec3& to, float size)
        {
            auto way = to - from;
            auto aside = std::abs(normalize(way).y) > 0.9f
                             ? Vec3 {a.flow.x, 0.f, a.flow.y}
                             : worldUp;
            addBox(mesh,
                   Frame::fromUpAndForward((from + to) * 0.5f, aside, way),
                   {size, size, length(way)},
                   wood);
        };

        for (auto side: {-1.f, 1.f})
        {
            auto end = mix(near, 0.f, growth.bridge);
            auto endHeight = mix(
                StreamCourse::bankHeight, StreamCourse::bridgeHeight, growth.bridge);
            auto high =
                Vector<Vec3> {a.aside(near * side, StreamCourse::bankHeight),
                              a.aside(end * side, endHeight),
                              b.aside(end * side, endHeight),
                              b.aside(near * side, StreamCourse::bankHeight)};
            auto low = high;

            for (auto& corner: low)
                corner.y -= thickness;

            addFieldsMass(
                mesh, low, high, {.value = 0.93f, .objectId = bridgeObject});

            // Both rails, a little outside of what is walked on.
            for (auto isFar: {false, true})
            {
                const auto& station = isFar ? b : a;
                auto out = station.flow * (isFar ? 0.06f : -0.06f);
                auto shift = Vec3 {out.x, 0.f, out.y};
                auto from = high[isFar ? 3 : 0] + shift;
                auto to = high[isFar ? 2 : 1] + shift;
                auto up = worldUp * (railHeight * growth.bridge);
                addBar(from - worldUp * 0.2f, from + up, 0.11f);
                addBar(from + up, to + up, 0.09f);
                addBar(from + up * 0.5f, to + up * 0.5f, 0.06f);
                addBar(to - worldUp * 0.2f, to + up, 0.09f);
            }
        }
    }

    // Laid from the bridge on.
    void addPath()
    {
        constexpr auto half = 0.8f;
        constexpr auto height = 0.08f;
        constexpr auto pieces = 40;

        const auto& points = streamCourse().path;
        auto whole = 0.f;

        for (auto index = 0; index + 1 < points.size(); ++index)
            whole += distance(points[index], points[index + 1]);

        auto placeAt = [&](float metres)
        {
            auto index = 0;

            while (index + 2 < points.size()
                   && metres > distance(points[index], points[index + 1]))
            {
                metres -= distance(points[index], points[index + 1]);
                ++index;
            }

            return points[index]
                   + normalize(points[index + 1] - points[index]) * metres;
        };

        auto edgesAt = [&](int piece)
        {
            auto metres = whole * growth.bridge * (float) piece / (float) pieces;
            auto way = normalize(placeAt(std::min(metres + 0.8f, whole))
                                 - placeAt(std::max(metres - 0.8f, 0.f)));
            auto aside = Vec2 {-way.y, way.x} * half;
            auto place = placeAt(metres);
            return Array<Vec3, 2> {
                Vec3 {place.x + aside.x, height, place.y + aside.y},
                Vec3 {place.x - aside.x, height, place.y - aside.y}};
        };

        for (auto piece = 0; piece < pieces; ++piece)
        {
            auto from = edgesAt(piece);
            auto to = edgesAt(piece + 1);
            addTop({from[0], from[1], to[1], to[0]},
                   {.value = fieldsPaper, .objectId = roadObject});
        }
    }

    static constexpr auto headPieces = 8;

    const Vector<StreamStation>& stations = streamCourse().stations;
    Growth growth;
    MeshData mesh;
};

MeshData streamMesh(const Growth& growth)
{
    return StreamBuilder {growth}.build();
}

int nearestOf(const GroundOutline& outline, const Vec2& place)
{
    auto nearest = 0;

    for (auto index = 0; index < outline.size(); ++index)
        if (distance(outline[index], place) < distance(outline[nearest], place))
            nearest = index;

    return nearest;
}

constexpr auto skyPieces = 72;

// From one corner of an outline on to another, in equal steps.
Vector<Vec2> evenly(const GroundOutline& outline, int from, int to, int onward)
{
    auto points = Vector<Vec2> {outline[from]};

    for (auto index = from; index != to;)
    {
        index = (index + onward + outline.size()) % outline.size();
        points.add(outline[index]);
    }

    auto whole = 0.f;

    for (auto index = 0; index + 1 < points.size(); ++index)
        whole += distance(points[index], points[index + 1]);

    auto result = Vector<Vec2> {};
    auto index = 0;
    auto passed = 0.f;

    for (auto piece = 0; piece <= skyPieces; ++piece)
    {
        auto wanted = whole * (float) piece / (float) skyPieces;

        while (index + 2 < points.size()
               && passed + distance(points[index], points[index + 1]) < wanted)
        {
            passed += distance(points[index], points[index + 1]);
            ++index;
        }

        auto next = points[std::min(index + 1, points.size() - 1)];
        auto leg = std::max(distance(points[index], next), 1.e-4f);
        auto share = clamp01((wanted - passed) / leg);
        result.add(points[index] + (next - points[index]) * share);
    }

    return result;
}

// Between the stations.
StreamStation stationAt(float metres)
{
    const auto& stations = streamCourse().stations;
    auto next = 1;

    while (next + 1 < stations.size() && stations[next].metres < metres)
        ++next;

    const auto& a = stations[next - 1];
    const auto& b = stations[next];
    auto share = clamp01((metres - a.metres) / (b.metres - a.metres));

    auto result = a;
    result.centre = a.centre + (b.centre - a.centre) * share;
    result.right = normalize(a.right + (b.right - a.right) * share);
    result.water = mix(a.water, b.water, share);
    result.bank = mix(a.bank, b.bank, share);
    return result;
}
} // namespace

MeshData tributaryMesh()
{
    return streamMesh({});
}

GroundChange fieldsGroundWith(FieldsStream stream)
{
    auto wings = fieldsWings();
    return {.network = fieldsNetwork(stream),
            .cameraObstacles = fieldsObstacles(stream),
            .routes = {},
            .airspace = wings.airspace,
            .takeOffs = wings.takeOffs};
}

Frame fieldsStreamOutlook()
{
    auto top = fieldsTakeOff();
    auto way = streamCourse().stations[streamCourse().ridgeRamp + 3].aside(0.f, 0.f)
               - top.position;
    return Frame::fromUpAndForward(top.position, worldUp, {way.x, 0.f, way.z});
}

Vector<Vec3> fieldsWayByTheBank()
{
    constexpr auto beside = StreamCourse::rampReach + 1.f;
    constexpr auto onBank = (StreamCourse::walkNear + StreamCourse::crestFar) * 0.5f;
    constexpr auto bank = StreamCourse::bankHeight;

    const auto& course = streamCourse();

    auto middle = [&](int station, float aside, float height)
    {
        return (course.stations[station].aside(aside, height)
                + course.stations[station + 1].aside(aside, height))
               * 0.5f;
    };

    auto result = Vector<Vec3> {middle(course.ridgeRamp, beside, fieldsGroundLift),
                                middle(course.ridgeRamp, onBank, bank)};

    for (auto station = course.ridgeRamp + 1; station <= course.bridge; ++station)
        result.add(course.stations[station].aside(onBank, bank));

    result.add(middle(course.bridge, onBank, bank));
    result.add(middle(course.bridge, -beside, fieldsGroundLift));
    result.add(fieldsArrival().position);
    return result;
}

Vector<RouteStop> fieldsStreamWalk()
{
    const auto& course = streamCourse();
    auto points = Vector<Vec3> {fieldsArrival().position};

    auto middle = [&](int station, float aside, float height)
    {
        const auto& a = course.stations[station];
        const auto& b = course.stations[station + 1];
        points.add((a.aside(aside, height) + b.aside(aside, height)) * 0.5f);
    };

    constexpr auto beside = StreamCourse::rampReach + 1.f;
    constexpr auto onBank = (StreamCourse::walkNear + StreamCourse::crestFar) * 0.5f;
    constexpr auto bank = StreamCourse::bankHeight;

    auto overBridge = [&](bool isToDike)
    {
        middle(course.bridge, isToDike ? -beside : onBank, isToDike ? 0.03f : bank);
        middle(course.bridge, isToDike ? onBank : -beside, isToDike ? bank : 0.03f);
    };

    // On the dike's crest, a little past where the link comes up to it.
    const auto& dikes = fieldsLayout().innerDike;
    auto first = dikes.getIndexIf([](const RiverDike& dike)
                                  { return dike.waterside.y < fieldsCrestSouth; });
    auto addCrest = [&](int index, float beyond)
    {
        const auto& from = dikes[index];
        const auto& to = dikes[index + 1];
        auto a = mirroredAcross((from.crestNear + from.crestFar) * 0.5f);
        auto b = mirroredAcross((to.crestNear + to.crestFar) * 0.5f);
        auto place = a + (b - a) * beyond;
        points.add({place.x, mix(from.height, to.height, beyond), place.y});
    };

    auto addLink = [&]
    {
        auto end = course.stations[course.link].aside(StreamCourse::crestFar, bank);
        points.add((course.crestEnd + course.crestOnward + end) * (1.f / 3.f));
    };

    overBridge(true);
    middle(course.link, onBank, bank);
    addLink();
    addCrest(first + 1, 0.f);
    addCrest(first + 2, 0.4f);
    addCrest(first + 1, 0.f);
    addLink();
    middle(course.link, onBank, bank);

    for (auto station = course.bridge; station > course.ridgeRamp; --station)
        points.add(course.stations[station].aside(onBank, bank));

    middle(course.ridgeRamp, onBank, bank);
    middle(course.ridgeRamp, beside, 0.03f);

    // Short of the line there, over which one would fly.
    auto shoulder = fieldsTakeOff().pointAlong(0.f, 0.f, 14.f);
    points.add({shoulder.x,
                fieldsLayout().heightAt({shoulder.x, shoulder.z}) + fieldsGroundLift,
                shoulder.z});
    middle(course.ridgeRamp, beside, 0.03f);
    middle(course.ridgeRamp, onBank, bank);

    for (auto station = course.ridgeRamp + 1; station <= course.bridge; ++station)
        points.add(course.stations[station].aside(onBank, bank));

    overBridge(false);
    points.add(fieldsArrival().position);
    return fieldsRoute(points, FieldsStream::There);
}

void Tributary::begin(const EnclosedSky& sky)
{
    if (isBegun || sky.outline.size() < 3)
        return;

    const auto& outline = sky.outline;
    auto ridge = fieldsTakeOff().position;
    auto from = nearestOf(outline, {ridge.x, ridge.z});
    auto to = nearestOf(outline, sky.crossedAt);

    if (from == to)
        to = (from + outline.size() / 2) % outline.size();

    // Out over the day, which is counter-clockwise from above.
    out = evenly(outline, from, to, 1);
    back = evenly(outline, from, to, -1);
    isBegun = true;
}

void Tributary::finish()
{
    isBegun = true;
    now = wholeSeconds;
    before = now;
}

void Tributary::step(float seconds, bool isCourseClear)
{
    before = now;

    if (!isBegun)
        return;

    auto limit = isCourseClear || now > riseSeconds ? wholeSeconds : riseSeconds;
    now = std::min(now + seconds, limit);
}

FieldsStream Tributary::ground() const
{
    if (!isBegun)
        return FieldsStream::None;

    return isThere() ? FieldsStream::There : FieldsStream::Rising;
}

bool Tributary::bend(float blend, Vector<MeshData>& meshes)
{
    auto seconds = isBegun ? mix(before, now, blend) : 0.f;

    if (seconds == bentAt)
        return false;

    bentAt = seconds;
    meshes[0] = seconds > riseSeconds ? streamMesh(growthAt(seconds)) : MeshData {};
    meshes[1] = isBegun ? skyAt(seconds) : MeshData {};
    return true;
}

MeshData Tributary::skyAt(float seconds) const
{
    constexpr auto strands = 9;
    constexpr auto lying = 0.12f;

    auto mesh = MeshData {};
    auto growth = growthAt(seconds);
    auto shown = easeBetween(0.f, fallStart, seconds)
                 * (1.f - easeBetween(9.f, 11.f, seconds));

    if (shown <= 0.f || out.empty())
        return mesh;

    auto down = easeBetween(fallStart, riseSeconds, seconds);
    auto whole = streamCourse().stations.back().metres;

    for (auto strand = 0; strand < strands; ++strand)
    {
        // 1 on the way out, -1 on the way back.
        auto across = 1.f - 2.f * (float) strand / (float) (strands - 1);
        auto isEdge = strand == 0 || strand == strands - 1;
        auto points = Vector<Vec3> {};

        for (auto piece = 0; piece <= skyPieces; ++piece)
        {
            auto station = stationAt(whole * (float) piece / (float) skyPieces);
            auto sky =
                back[piece] + (out[piece] - back[piece]) * ((across + 1.f) * 0.5f);
            auto aside = across * (isEdge ? 2.7f : StreamCourse::waterReach);
            auto settled =
                isEdge ? station.bank + sunk(growth) : waterAt(station, growth);
            auto land = station.aside(aside);
            auto place = sky + (land - sky) * down;
            points.add({place.x,
                        mix(skyHeight, std::max(settled + 0.04f, lying), down),
                        place.y});
        }

        auto half = mix(isEdge ? 1.5f : 0.5f, isEdge ? 0.4f : 0.1f, down) * shown;
        auto sideAt = [&](int piece)
        {
            auto way = points[std::min(piece + 1, skyPieces)]
                       - points[std::max(piece - 1, 0)];
            way.y = 0.f;
            auto reach = std::max(length(way), 1.e-4f);
            return Vec3 {-way.z, 0.f, way.x} * (half / reach);
        };

        // The dark bird's way and the light one's, and the sky between in strokes of
        // both, to be seen over any field.
        auto ink = FieldsInk {.value = strand % 2 == 0 && strand + 1 < strands
                                           ? fieldsBlack
                                           : fieldsPaper,
                              .objectId = isEdge ? dikeObject : waterObject};

        for (auto piece = 0; piece < skyPieces; ++piece)
        {
            auto from = sideAt(piece);
            auto to = sideAt(piece + 1);
            auto corners = Vector<Vec3> {points[piece] - from,
                                         points[piece] + from,
                                         points[piece + 1] + to,
                                         points[piece + 1] - to};
            addFieldsFace(mesh, corners, worldUp, ink);
            addFieldsFace(mesh, corners, -worldUp, ink);
        }
    }

    return mesh;
}
} // namespace MissingFigure
