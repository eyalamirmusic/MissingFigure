#include "GardenPlants.h"

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
namespace
{
constexpr auto goldenAngle = 2.39996323f;
constexpr auto worldUp = Vec3 {0.f, 1.f, 0.f};

// Even over a sphere, from the top down.
Vec3 spreadDirection(int index, int count)
{
    auto height = 1.f - 2.f * ((float) index + 0.5f) / (float) count;
    auto across = std::sqrt(1.f - height * height);
    auto angle = goldenAngle * (float) index;
    return {across * std::cos(angle), height, across * std::sin(angle)};
}

SurfaceStyle woodStyle(const FoliageStyle& style)
{
    return {
        .tone = style.twigTone, .medium = Medium::Paper, .objectId = style.objectId};
}

SurfaceStyle leafStyle(const FoliageStyle& style)
{
    return {
        .tone = style.leafTone, .medium = Medium::Paper, .objectId = style.objectId};
}

struct Spray
{
    Vec3 base;
    Vec3 direction;
    float length = 0.5f;

    // How far the tip sinks, as a share of the length.
    float droop = 0.2f;
};

// A twig with leaves in turn down either side and one at its tip.
void addSpray(MeshData& mesh,
              const Spray& spray,
              const FoliageStyle& style,
              GardenRandom& random)
{
    auto direction = normalize(spray.direction);
    auto pointAt = [&](float along)
    {
        return spray.base + direction * (spray.length * along)
               - worldUp * (spray.length * spray.droop * along * along);
    };

    auto thick = std::min(0.011f, spray.length * 0.02f);
    addTaperedTube(mesh,
                   {pointAt(0.f), pointAt(0.35f), pointAt(0.7f), pointAt(1.f)},
                   {thick, thick * 0.8f, thick * 0.6f, thick * 0.4f},
                   4,
                   woodStyle(style));

    auto sideways = cross(direction, worldUp);
    sideways = length(sideways) > 0.2f ? normalize(sideways)
                                       : anyPerpendicular(direction);
    auto face = cross(sideways, direction);
    auto tilt = random.between(-0.7f, 0.7f);
    auto across = sideways * std::cos(tilt) + face * std::sin(tilt);
    auto broad = cross(across, direction);

    auto addOne = [&](float along, float side, float size)
    {
        auto heading = direction * (side == 0.f ? 1.f : 0.75f) + across * side
                       - worldUp * (spray.droop * along);
        addLeaf(mesh,
                {.base = pointAt(along),
                 .direction = heading,
                 .roughNormal = broad + across * (side * 0.3f),
                 .length = style.leafLength * size,
                 .width = style.leafWidth * size,
                 .isDetailed = true},
                leafStyle(style));
    };

    auto count =
        std::max(3, (int) std::round(spray.length / (style.leafLength * 0.55f)));

    for (auto leaf = 0; leaf < count; ++leaf)
    {
        auto along = 0.22f + 0.72f * (float) leaf / (float) count;
        auto side = leaf % 2 == 0 ? 0.8f : -0.8f;
        addOne(along, side, random.between(0.8f, 1.05f) * (1.15f - along * 0.4f));
    }

    addOne(0.98f, 0.f, 0.8f);
}

struct Fork
{
    Vec3 base;
    Vec3 direction;
    float length = 0.7f;
    float radius = 0.05f;
    int levelsLeft = 3;
};

// Crooked, and nearly as thick at its tips as where it leaves the trunk.
void addFork(MeshData& mesh,
             const Fork& fork,
             const SurfaceStyle& bark,
             GardenRandom& random)
{
    auto direction = normalize(fork.direction);
    auto bend = random.direction() * (fork.length * 0.12f);
    auto middle = fork.base + direction * (fork.length * 0.5f) + bend;
    auto end = fork.base + direction * fork.length;
    auto tip = fork.radius * 0.8f;

    addTaperedTube(mesh, {fork.base, middle, end}, {fork.radius, tip, tip}, 6, bark);

    if (fork.levelsLeft == 0)
        return;

    auto across = normalize(cross(direction, random.direction()));

    for (auto side: {-1.f, 1.f})
        addFork(mesh,
                {.base = side < 0.f ? middle : end - direction * (tip * 0.5f),
                 .direction = direction + across * (side * 0.95f),
                 .length = fork.length * random.between(0.65f, 0.8f),
                 .radius = tip,
                 .levelsLeft = fork.levelsLeft - 1},
                bark,
                random);
}
} // namespace

void addTree(MeshData& mesh,
             const Vec3& foot,
             const TreeShape& shape,
             const FoliageStyle& style,
             GardenRandom& random)
{
    auto crown =
        foot
        + localPoint(shape.lean.x, shape.height - shape.crownRadius.y, shape.lean.y);
    auto bark = woodStyle(style);
    bark.tone = 0.85f;

    auto trunk = Vector<Vec3> {};
    auto trunkRadii = Vector<float> {};
    constexpr auto trunkSteps = 6;

    for (auto step = 0; step <= trunkSteps; ++step)
    {
        auto along = (float) step / trunkSteps;
        auto wander = std::sin(along * 5.f) * shape.trunkRadius * 0.9f;
        auto point = lerp(foot, crown, along);

        // Leans late, so the foot leaves the ground upright.
        point.x = foot.x + (crown.x - foot.x) * along * along + wander;
        point.z = foot.z + (crown.z - foot.z) * along * along - wander * 0.6f;

        trunk.add(point);
        auto flare = step == 0 ? 1.45f : 1.f;
        trunkRadii.add(shape.trunkRadius * flare * (1.f - 0.62f * along));
    }

    trunk.front().y -= 0.03f;
    addTaperedTube(mesh, trunk, trunkRadii, 8, bark);

    for (auto branch = 0; branch < shape.branchCount; ++branch)
    {
        auto outward = spreadDirection(branch, shape.branchCount);
        auto reach = random.between(0.5f, 0.75f);
        auto end = crown
                   + Vec3 {outward.x * shape.crownRadius.x,
                           outward.y * shape.crownRadius.y,
                           outward.z * shape.crownRadius.x}
                         * reach;

        auto joint = trunk[3 + branch % 3];

        if (shape.isBare)
        {
            addFork(mesh,
                    {.base = joint,
                     .direction = end - joint,
                     .length = shape.crownRadius.x * 0.55f,
                     .radius = shape.trunkRadius * 0.45f},
                    bark,
                    random);
            continue;
        }

        auto elbow = lerp(joint, end, 0.55f);
        elbow.y -= distance(joint, end) * 0.12f;
        auto thick = shape.trunkRadius * 0.4f;
        addTaperedTube(mesh,
                       {joint, elbow, end},
                       {thick, thick * 0.7f, thick * 0.35f},
                       5,
                       bark);

        auto ahead = normalize(end - elbow);

        for (auto spray = 0; spray < shape.spraysPerBranch; ++spray)
        {
            auto along = (float) (spray + 1) / (float) shape.spraysPerBranch;
            auto isTip = spray + 1 == shape.spraysPerBranch;
            auto apart = isTip ? 0.25f : 0.95f;
            addSpray(mesh,
                     {.base = lerp(elbow, end, along),
                      .direction = ahead + random.direction() * apart,
                      .length = shape.sprayLength * random.between(0.75f, 1.1f)},
                     style,
                     random);
        }
    }
}

void addBush(MeshData& mesh,
             const Vec3& foot,
             float radius,
             float height,
             int sprayCount,
             const FoliageStyle& style,
             GardenRandom& random)
{
    for (auto spray = 0; spray < sprayCount; ++spray)
    {
        auto angle = goldenAngle * (float) spray;
        auto outerness = std::sqrt(((float) spray + 0.5f) / (float) sprayCount);
        auto spoke = Vec3 {std::cos(angle), 0.f, std::sin(angle)};
        auto top = height * (1.f - 0.45f * outerness) * random.between(0.85f, 1.f);
        auto way = worldUp * top + spoke * (radius * outerness);

        addSpray(mesh,
                 {.base = foot + spoke * (radius * 0.2f * outerness)
                          - worldUp * 0.02f,
                  .direction = way,
                  .length = length(way),
                  .droop = 0.25f * outerness},
                 style,
                 random);
    }
}

void addPotFlowers(MeshData& mesh,
                   const Vec3& soil,
                   float radius,
                   float height,
                   const FoliageStyle& style,
                   GardenRandom& random)
{
    constexpr auto leafCount = 9;

    for (auto index = 0; index < leafCount; ++index)
    {
        auto angle = goldenAngle * (float) index;
        auto spoke = Vec3 {std::cos(angle), 0.f, std::sin(angle)};
        auto outerness = std::sqrt(((float) index + 0.5f) / leafCount);
        auto base = soil + spoke * (radius * 0.75f * outerness);

        addLeaf(mesh,
                {.base = base - worldUp * 0.02f,
                 .direction = worldUp + spoke * (0.25f + outerness * 0.8f),
                 .roughNormal = worldUp - spoke,
                 .length = height * random.between(0.5f, 0.75f),
                 .width = style.leafWidth,
                 .isDetailed = true},
                leafStyle(style));
    }

    constexpr auto flowerCount = 5;

    for (auto index = 0; index < flowerCount; ++index)
    {
        auto angle = goldenAngle * (float) index + 0.6f;
        auto outerness = std::sqrt(((float) index + 0.3f) / flowerCount);
        auto spoke = Vec3 {std::cos(angle), 0.f, std::sin(angle)};
        auto base = soil + spoke * (radius * 0.4f * outerness) - worldUp * 0.02f;
        auto head = soil + spoke * (radius * 1.6f * outerness)
                    + worldUp * (height * random.between(0.75f, 1.05f));
        auto bend = lerp(base, head, 0.6f) + worldUp * (height * 0.08f);

        addTaperedTube(mesh,
                       {base, bend, head},
                       {0.007f, 0.006f, 0.005f},
                       5,
                       woodStyle(style));

        auto face = normalize(worldUp * 0.8f + spoke * (0.4f + outerness));
        auto across = anyPerpendicular(face);
        auto other = cross(face, across);
        constexpr auto petalCount = 9;

        for (auto petal = 0; petal < petalCount; ++petal)
        {
            auto turn = twoPi * (float) petal / petalCount;
            auto out = across * std::cos(turn) + other * std::sin(turn);
            addLeaf(mesh,
                    {.base = head + out * 0.015f,
                     .direction = out + face * 0.2f,
                     .roughNormal = face,
                     .length = 0.12f,
                     .width = 0.075f},
                    leafStyle(style));
        }

        addLathe(
            mesh,
            Frame::fromUpAndForward(head, face, across),
            {{0.015f, -0.004f}, {0.034f, 0.006f}, {0.015f, 0.022f}},
            8,
            {.tone = 0.35f, .medium = Medium::Paper, .objectId = style.objectId});
    }
}
} // namespace MissingFigure
