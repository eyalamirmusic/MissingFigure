#include <Fields/FieldsInk.h>
#include <Fields/FieldsLand.h>
#include <Fields/FieldsLayout.h>

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <cmath>
#include <cstdio>

using namespace nano;
using namespace MissingFigure;

namespace FieldsLandChecks
{
Vec2 seen(const Vec3& point)
{
    return placeInPicture(fieldsReferenceCamera(), point, FieldsLayout::printAspect);
}

Vec3 mirrored(const Vec3& point)
{
    return {-point.x, point.y, point.z};
}

// Picture heights.
float errorAt(const Vec3& point, const Vec2& wanted)
{
    auto apart = seen(point) - wanted;
    return std::hypot(apart.x * FieldsLayout::printAspect, apart.y);
}

float middleValue(Vector<float> values)
{
    std::sort(values.begin(), values.end());
    return values[values.size() / 2];
}

const MeshData& landMesh()
{
    static const auto mesh = []
    {
        auto result = MeshData {};
        addFieldsLand(result);
        return result;
    }();

    return mesh;
}

// Whether a triangle seen from above is over a place, and how high.
bool coversFromAbove(const MeshData& mesh, int triangle, const Vec2& place, float& y)
{
    const auto& a = mesh.vertices[mesh.indices[3 * triangle]].position;
    const auto& b = mesh.vertices[mesh.indices[3 * triangle + 1]].position;
    const auto& c = mesh.vertices[mesh.indices[3 * triangle + 2]].position;
    auto whole = (b.x - a.x) * (c.z - a.z) - (b.z - a.z) * (c.x - a.x);

    // Counter-clockwise from above only.
    if (whole >= 0.f)
        return false;

    auto shareB =
        ((place.x - a.x) * (c.z - a.z) - (place.y - a.z) * (c.x - a.x)) / whole;
    auto shareC =
        ((b.x - a.x) * (place.y - a.z) - (b.z - a.z) * (place.x - a.x)) / whole;

    if (shareB < 0.f || shareC < 0.f || shareB + shareC > 1.f)
        return false;

    y = a.y + (b.y - a.y) * shareB + (c.y - a.y) * shareC;
    return true;
}

// The heights of what one kind of ground lays over a place.
Vector<float> layersAt(const Vec2& place, std::uint32_t object)
{
    const auto& mesh = landMesh();
    auto heights = Vector<float> {};

    for (auto triangle = 0; triangle < mesh.triangleCount(); ++triangle)
    {
        auto y = 0.f;

        if (mesh.vertices[mesh.indices[3 * triangle]].objectId == object
            && coversFromAbove(mesh, triangle, place, y))
            heights.add(y);
    }

    std::sort(heights.begin(), heights.end());
    return heights;
}

auto tLandmarks = test("FieldsLand/landmarksAreWhereThePrintHasThem") = []
{
    auto errors = Vector<float> {};

    for (const auto& landmark: fieldsLayout().landmarks)
    {
        auto byDay = errorAt(mirrored(landmark.position), landmark.seenByDay);
        auto byNight = errorAt(landmark.position, landmark.seenByNight);
        std::printf(
            "%-28s day %.4f night %.4f\n", landmark.name.c_str(), byDay, byNight);

        check(byDay <= landmark.allowed);
        check(byNight <= landmark.allowed);
        errors.add(byDay);
        errors.add(byNight);
    }

    std::printf("median %.4f\n", middleValue(errors));
    check(middleValue(errors) < 0.005f);
};

auto tFrontCorners = test("FieldsLand/frontFieldsMeetAtTheLatticesJunctions") = []
{
    for (const auto& corner: fieldsLayout().frontCorners)
    {
        auto error = errorAt(corner.position, corner.seenByNight);
        std::printf("%s %.4f\n", corner.name.c_str(), error);
        check(error <= 0.006f);
    }
};

auto tHorizon = test("FieldsLand/horizonIsLevelWhereThePrintHasIt") = []
{
    for (auto turn: {-0.7f, -0.3f, 0.f, 0.3f, 0.7f})
    {
        auto place = Vec2 {std::sin(turn), -std::cos(turn)} * 14000.f;
        auto y = seen({place.x, fieldsLayout().heightAt(place), place.y}).y;
        check(std::abs(y - 0.113f) < 0.001f);
    }
};

auto tUprights = test("FieldsLand/uprightsArePlumbInThePicture") = []
{
    const auto& tower = FieldsLayout::churchTower;
    auto foot = seen({tower.x, 0.f, tower.y});
    auto tip = seen({tower.x, FieldsLayout::spireHeight, tower.y});
    check(std::abs(foot.x - tip.x) < 1.e-4f);
};

auto tBanks = test("FieldsLand/banksKeepTheRiverOpenAllTheWay") = []
{
    const auto& layout = fieldsLayout();

    for (const auto* bank: {&layout.innerBank, &layout.outerBank})
    {
        const auto& points = bank->points;

        for (auto index = 0; index + 1 < points.size(); ++index)
            check(points[index + 1].y < points[index].y);

        for (const auto& point: points)
        {
            auto width =
                layout.outerBank.xAt(point.y) - layout.innerBank.xAt(point.y);
            check(width > 25.f);
        }
    }

    for (const auto& corner: layout.townIsland)
    {
        check(corner.x > layout.innerBank.xAt(corner.y) + 3.f);
        check(corner.x < layout.outerBank.xAt(corner.y) - 3.f);
    }
};

auto tCovered = test("FieldsLand/everyPlaceHasOneGroundAndLayersKeepApart") = []
{
    const auto& layout = fieldsLayout();

    for (auto sample = 0; sample < 400; ++sample)
    {
        auto angle = 2.39996f * (float) sample;
        auto radius = 12.f * std::pow(1.0165f, (float) sample);
        auto place =
            Vec2 {std::cos(angle), std::sin(angle)} * radius + Vec2 {0.37f, -150.f};
        auto x = std::abs(place.x);
        auto isWater =
            x > layout.innerBank.xAt(place.y) && x < layout.outerBank.xAt(place.y);

        auto water = layersAt(place, waterObject);
        auto land = layersAt(place, landObject);
        check(water.size() == (isWater ? 1 : 0));

        // The underlay, and the field itself with at most one furrow on it.
        check(land.size() >= (isWater ? 1 : 2));
        check(land.size() <= (isWater ? 1 : 3));

        auto lowest = isWater && !water.empty() ? water[0] : land[1];
        check(lowest - land[0] > 1.f);

        if (land.size() == 3)
            check(land[2] - land[1] > 0.05f);
    }
};

auto tDikes = test("FieldsLand/dikesAreHighAlongTheRiverAndStandClearOfTheMill") = []
{
    const auto& layout = fieldsLayout();

    for (const auto& dike: layout.innerDike)
    {
        auto z = dike.waterside.y;

        if (z < fieldsPlan(-150.f) && z > fieldsPlan(-400.f))
            check(dike.height > 1.9f);

        auto toMill = length(dike.foot - FieldsLayout::mill);
        check(toMill > FieldsLayout::millRadius);
    }
};

auto tSky = test("FieldsLand/skyIsPaperByDayAndBlackByNightWithNothingBetween") = []
{
    auto mesh = MeshData {};
    addFieldsSky(mesh);

    for (const auto& vertex: mesh.vertices)
    {
        check(vertex.tone > 0.9f || vertex.tone < 0.05f);

        // White birds are ahead of the seam, but none has gone as far as this.
        if (vertex.position.x > 0.8f * FieldsLayout::skyRadius)
            check(vertex.tone < 0.05f);
    }
};

auto tInk = test("FieldsLand/woodcutTonesComeOutOfTheRendererAsAsked") = []
{
    for (auto value: {0.03f, 0.2f, 0.5f, 0.83f, 0.97f})
    {
        auto tone = fieldsVertexTone({.value = value, .medium = Medium::Woodcut});
        auto t = std::clamp((tone - 0.12f) / 0.68f, 0.f, 1.f);
        check(std::abs(t * t * (3.f - 2.f * t) - value) < 1.e-3f);
    }
};
} // namespace FieldsLandChecks
