#include <Fields/FieldsLand.h>
#include <Fields/FieldsTowns.h>

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <cmath>
#include <cstdio>

using namespace nano;
using namespace MissingFigure;

namespace FieldsTownChecks
{
const TownMesh& town()
{
    static const auto built = buildFieldsTown();
    return built;
}

const Vector<MeshVertex>& vertices()
{
    return town().built().vertices;
}

float errorAt(const Vec3& point, const Vec2& wanted)
{
    auto apart = placeInPicture(
                     fieldsReferenceCamera(), point, FieldsLayout::printAspect)
                 - wanted;
    return std::hypot(apart.x * FieldsLayout::printAspect, apart.y);
}

const FieldsLandmark& landmark(const std::string& name)
{
    const auto& all = fieldsLayout().landmarks;
    return *std::find_if(all.begin(),
                         all.end(),
                         [&](const FieldsLandmark& candidate)
                         { return candidate.name == name; });
}

// The highest built point within some metres of a place on the ground.
Vec3 highestNear(const Vec2& place, float reach)
{
    auto highest = Vec3 {0.f, -100.f, 0.f};

    for (const auto& vertex: vertices())
    {
        const auto& point = vertex.position;

        if (length(Vec2 {point.x, point.z} - place) < reach && point.y > highest.y)
            highest = point;
    }

    return highest;
}

void checkSeenAsPrinted(const std::string& name, const Vec3& point)
{
    const auto& wanted = landmark(name);
    auto byNight = errorAt(point, wanted.seenByNight);
    auto byDay = errorAt({-point.x, point.y, point.z}, wanted.seenByDay);
    std::printf("%s, as built: day %.4f night %.4f\n", name.c_str(), byDay, byNight);
    check(byNight <= wanted.allowed);
    check(byDay <= wanted.allowed);
}

bool isInside(const Vector<Vec2>& outline, const Vec2& place, float margin)
{
    for (auto index = 0; index < outline.size(); ++index)
    {
        auto along =
            normalize(outline[(index + 1) % outline.size()] - outline[index]);
        auto from = place - outline[index];

        if (dot(from, Vec2 {along.y, -along.x}) < margin)
            return false;
    }

    return true;
}

// Metres over the ground from a place to where a dike has come down to the land;
// below zero on the dike.
float clearOfInnerDike(const Vec2& place)
{
    auto nearest = 1.e6f;
    auto result = 1.e6f;

    for (const auto& dike: fieldsLayout().innerDike)
    {
        auto toFoot = place - dike.foot;
        auto away = length(toFoot);

        if (away < nearest)
        {
            nearest = away;
            result = dot(toFoot, normalize(dike.foot - dike.waterside));
        }
    }

    return result;
}

auto tMirror = test("FieldsTowns/nightIsTheDayMirroredWithItsInksExchanged") = []
{
    auto mesh = MeshData {};
    addFieldsBuildings(mesh);
    auto count = town().built().vertices.size();
    auto corners = town().built().indices.size();
    check(mesh.vertices.size() == 2 * count);
    check(mesh.indices.size() == 2 * corners);

    auto isMirrored = [](const Vec3& day, const Vec3& night)
    { return day.x == -night.x && day.y == night.y && day.z == night.z; };

    auto allMirrored = true;
    auto allExchanged = true;

    for (auto index = 0; index < count; ++index)
    {
        const auto& day = mesh.vertices[index];
        const auto& night = mesh.vertices[index + count];
        const auto& ink = town().inks()[index];

        allMirrored = allMirrored && isMirrored(day.position, night.position)
                      && isMirrored(day.normal, night.normal)
                      && isMirrored(day.markDirection, night.markDirection)
                      && day.surface.x == night.surface.x
                      && day.surface.y == night.surface.y
                      && day.objectId == night.objectId
                      && day.mediumId == night.mediumId;

        // Light falls the same on both, so only the ink can tell them apart.
        auto byDay =
            fieldsVertexTone({.value = ink.byDay, .medium = ink.medium});
        auto byNight =
            fieldsVertexTone({.value = ink.byNight, .medium = ink.medium});
        allExchanged = allExchanged
                       && std::abs(day.tone * byNight - night.tone * byDay) < 1.e-4f;
    }

    check(allMirrored);
    check(allExchanged);

    auto isFlipped = true;

    for (auto corner = 0; corner < corners; corner += 3)
        isFlipped =
            isFlipped && mesh.indices[corner] == town().built().indices[corner]
            && mesh.indices[corner + 1] == town().built().indices[corner + 2]
            && mesh.indices[corner + 2] == town().built().indices[corner + 1];

    check(isFlipped);
};

auto tInks = test("FieldsTowns/wallsAreWhiteByDayAndWindowsByNight") = []
{
    check(TownInks::plaster.byDay > 0.9f && TownInks::plaster.byNight < 0.1f);
    check(TownInks::litPane.byDay < 0.1f && TownInks::litPane.byNight > 0.9f);
    check(TownInks::lamp.byDay < 0.1f && TownInks::lamp.byNight > 0.9f);

    auto lit = 0;
    auto dark = 0;

    for (const auto& ink: town().inks())
    {
        lit += ink == TownInks::litPane;
        dark += ink == TownInks::darkPane;
    }

    std::printf("lit panes %d, dark %d\n", lit / 4, dark / 4);
    check(lit > 400);
    check(dark > 200);
};

auto tLandmarks = test("FieldsTowns/spireApseAndMillStandWhereThePrintHasThem") = []
{
    auto spire = highestNear(FieldsLayout::churchTower, 12.f);
    check(std::abs(spire.y - FieldsLayout::spireHeight) < 0.02f);
    checkSeenAsPrinted("church spire, tip", spire);

    auto cap = highestNear(FieldsLayout::mill, 1.5f);
    check(std::abs(cap.y - FieldsLayout::millHeight) < 0.02f);
    checkSeenAsPrinted("mill, top of the cap", cap);

    auto foremost = std::any_of(
        vertices().begin(),
        vertices().end(),
        [](const MeshVertex& vertex)
        {
            const auto& point = vertex.position;
            return point.y < 0.f
                   && length(Vec2 {point.x, point.z} - FieldsLayout::churchApse)
                          < 0.01f;
        });
    check(foremost);
};

auto tSolid = test("FieldsTowns/facesLookTheWayTheyAreLit") = []
{
    const auto& mesh = town().built();
    auto turned = 0;

    for (auto triangle = 0; triangle < mesh.triangleCount(); ++triangle)
    {
        const auto& a = mesh.vertices[mesh.indices[3 * triangle]];
        const auto& b = mesh.vertices[mesh.indices[3 * triangle + 1]];
        const auto& c = mesh.vertices[mesh.indices[3 * triangle + 2]];
        auto normal = cross(b.position - a.position, c.position - a.position);
        turned += dot(normal, a.normal + b.normal + c.normal) < -1.e-5f;
    }

    check(turned == 0);
    std::printf("%d triangles a town\n", mesh.triangleCount());
    check(mesh.triangleCount() < 60000);

    for (const auto& vertex: mesh.vertices)
    {
        auto isSound = std::abs(length(vertex.normal) - 1.f) < 1.e-3f
                       && std::isfinite(vertex.position.y)
                       && std::isfinite(vertex.markDirection.x);

        if (!isSound)
        {
            check(false);
            break;
        }
    }
};

auto tAfloat = test("FieldsTowns/hullsPilesAndQuaysAreInTheWater") = []
{
    const auto& layout = fieldsLayout();
    auto ashore = 0;
    auto aground = 0;

    for (const auto& vertex: vertices())
    {
        const auto& point = vertex.position;

        if (point.y > -0.95f)
            continue;

        auto place = Vec2 {point.x, point.z};
        auto isInRiver = place.x > layout.innerBank.xAt(place.y)
                         && place.x < layout.outerBank.xAt(place.y);
        ashore += !isInRiver;

        // Hulls go down half a metre; quays and piles all the way.
        aground += point.y > -1.5f && isInside(layout.townIsland, place, 0.f);
    }

    check(ashore == 0);
    check(aground == 0);
};

auto tFarms = test("FieldsTowns/farmsStandClearOfDikesAndMill") = []
{
    for (const auto& stead: fieldsFarmsteads())
        for (auto ahead: {-1.f, 1.f})
            for (auto aside: {-1.f, 1.f})
            {
                auto corner = stead.plot.at(stead.farm.half.x * ahead,
                                            stead.farm.half.y * aside,
                                            0.f);
                auto place = Vec2 {corner.x, corner.z};
                std::printf("farm corner %.1f %.1f, %.1f off the dike\n",
                            place.x,
                            place.y,
                            clearOfInnerDike(place));
                check(clearOfInnerDike(place) > 0.3f);
                check(length(place - FieldsLayout::mill)
                      > FieldsLayout::millRadius + 2.f);
            }
};

auto tLandings = test("FieldsTowns/bridgesComeUpToTheTopsOfTheDikes") = []
{
    for (const auto& landing: fieldsBridgeLandings())
    {
        std::printf("landing %.1f %.2f %.1f\n", landing.x, landing.y, landing.z);
        check(landing.y > 0.3f);
        check(landing.y < 2.2f);
    }

    auto away = fieldsBridgeLandings()[0];
    check(length(Vec2 {away.x, away.z} - FieldsLayout::bridgeLandEnd) < 9.f);
};
} // namespace FieldsTownChecks
