#include "DeskObjects.h"

#include "DeskLayout.h"
#include "DeskShapes.h"
#include "SolidForm.h"

#include <Core/MeshShapes.h>

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
namespace
{
constexpr auto gravelHeight = 1.14f;

SurfaceStyle styleOf(DeskObject object, float tone, Medium medium)
{
    return {.tone = tone, .medium = medium, .objectId = (std::uint32_t) object};
}

// The same on every machine, for scattering things.
float scatter(int index, int salt)
{
    auto bits = (std::uint32_t) index * 73856093u ^ (std::uint32_t) salt * 19349663u;
    bits ^= bits >> 13;
    bits *= 0x5bd1e995u;
    bits ^= bits >> 15;
    return (float) (bits & 0xffffu) / 65535.f;
}

void addPotAndGravel(MeshData& mesh)
{
    auto frame = DeskLayout::plantPot();
    constexpr auto white = 0.80f;
    constexpr auto ring = 0.45f;

    auto radiusAt = [](float height)
    { return 0.76f + 0.50f * std::pow((height - 0.12f) / 1.16f, 0.72f); };

    auto profile = Profile {{0.66f, 0.02f, 0.5f},
                            {0.68f, 0.f, 0.5f},
                            {0.73f, 0.f, white},
                            {0.755f, 0.05f, white},
                            {0.76f, 0.12f, white}};

    for (auto height: {0.24f, 0.36f, 0.62f, 0.88f, 1.10f})
    {
        auto radius = radiusAt(height);
        profile.add({radius, height - 0.022f, ring});
        profile.add({radius - 0.018f, height, ring});
        profile.add({radius + 0.004f, height + 0.022f, white});
    }

    profile.add({{1.255f, 1.26f, white},
                 {1.27f, 1.33f, white},
                 {1.255f, 1.38f, white},
                 {1.21f, 1.39f, white},
                 {1.17f, 1.36f, 0.6f},
                 {1.13f, 1.25f, 0.5f},
                 {1.06f, 1.05f, 0.5f},
                 {0.99f, 0.90f, 0.3f}});

    addTurned(mesh,
              frame,
              profile,
              72,
              styleOf(DeskObject::PlantPot, white, Medium::Stone),
              radians(40.f));

    addTurned(mesh,
              frame,
              {{0.98f, 0.91f, 0.18f},
               {1.05f, 1.04f, 0.18f},
               {1.04f, 1.07f, 0.18f},
               {0.60f, gravelHeight, 0.18f},
               {0.10f, gravelHeight + 0.02f, 0.18f}},
              40,
              styleOf(DeskObject::Gravel, 0.18f, Medium::Stone));

    constexpr auto pebbleCount = 230;

    for (auto pebble = 0; pebble < pebbleCount; ++pebble)
    {
        // Sunflower spacing, shaken.
        auto reach =
            0.97f * std::sqrt(((float) pebble + 0.5f) / (float) pebbleCount);
        auto angle = 2.39996f * (float) pebble + 0.5f * scatter(pebble, 1);
        auto size = 0.052f + 0.036f * scatter(pebble, 2);
        auto centre = frame.pointAlong(std::cos(angle) * reach,
                                       gravelHeight + 0.01f - 0.04f * reach
                                           + 0.03f * scatter(pebble, 3),
                                       std::sin(angle) * reach);

        auto stone =
            Frame::at(centre)
                .turnedAbout({0.f, 1.f, 0.f}, twoPi * scatter(pebble, 4))
                .turnedAbout({1.f, 0.f, 0.f}, 0.7f * scatter(pebble, 5) - 0.35f);

        addTurned(mesh,
                  stone,
                  {{size * 0.45f, -size * 0.7f, 0.f},
                   {size * 1.1f, -size * 0.1f, 0.24f + 0.2f * scatter(pebble, 6)},
                   {size * 0.8f, size * 0.5f, 0.28f + 0.2f * scatter(pebble, 6)},
                   {size * 0.4f, size * 0.7f, 0.3f + 0.2f * scatter(pebble, 6)}},
                  6,
                  styleOf(DeskObject::Gravel, 0.31f, Medium::Stone));
    }
}

// A stroke of light rather than a solid: as it faces the way the body does, the
// renderer finds no fold there to ink, and the spine stays white.
void addSpine(MeshData& mesh, const Vec3& root, const Vec3& tip, const Vec3& outward)
{
    constexpr auto rootWidth = 0.011f;
    constexpr auto tipWidth = 0.004f;

    auto along = normalize(tip - root);
    auto normal = normalize(outward - along * dot(outward, along));
    auto across = cross(normal, along);

    addPolygon(mesh,
               {root - across * rootWidth,
                tip - across * tipWidth,
                tip + across * tipWidth,
                root + across * rootWidth},
               {root, along, across, {}},
               styleOf(DeskObject::Cactus, 0.95f, Medium::Paper));
}

void addCactus(MeshData& mesh)
{
    constexpr auto radius = 0.86f;
    constexpr auto ribCount = 20;
    constexpr auto rowCount = 13;
    constexpr auto stepsRound = ribCount * 4;
    constexpr auto stepsDown = 22;

    // The study's circle in the picture, held high enough to clear the pot's rim.
    auto centre = pointInPictureAt({0.09f, 0.75f}, 2.25f);
    auto crown = normalize(Vec3 {0.12f, 1.f, -0.05f});
    auto frame = Frame::fromUpAndForward(centre, crown, {0.f, 0.f, -1.f});

    auto pointAt = [&](float fromCrown, float round, float raise)
    {
        auto swell = 1.f + 0.02f * std::cos(round * (float) ribCount)
                               * std::sin(fromCrown);
        auto dip = 1.f - 0.10f * std::exp(-fromCrown * fromCrown * 12.f);
        auto reach = radius * swell + raise;
        return frame.pointAlong(std::cos(round) * std::sin(fromCrown) * reach,
                                std::cos(fromCrown) * reach * dip * 0.97f,
                                std::sin(round) * std::sin(fromCrown) * reach);
    };

    auto loft = Loft {};
    loft.marks = MarksRun::AlongLoops;
    loft.creaseAngle = radians(60.f);
    loft.firstEnd = styleOf(DeskObject::Cactus, 0.36f, Medium::Skin);
    loft.lastEnd = loft.firstEnd;
    loft.styleOf = [](int, int side)
    {
        auto isValley = side % 4 == 1 || side % 4 == 2;
        return styleOf(DeskObject::Cactus, isValley ? 0.24f : 0.36f, Medium::Skin);
    };

    for (auto down = 0; down <= stepsDown; ++down)
    {
        auto fromCrown = 0.05f + (pi - 0.12f) * (float) down / (float) stepsDown;
        auto loop = Vector<Vec3> {};

        for (auto round = 0; round < stepsRound; ++round)
            loop.add(pointAt(
                fromCrown, twoPi * (float) round / (float) stepsRound, 0.f));

        loft.loops.add(loop);
    }

    addLoft(mesh, loft);

    // Clusters of spines along the ribs, spreading and leaning away from the crown.
    for (auto rib = 0; rib < ribCount; ++rib)
        for (auto row = 0; row < rowCount; ++row)
        {
            auto seed = rib * rowCount + row;
            auto fromCrown =
                0.22f + 2.35f * ((float) row + 0.5f * (float) (rib % 2)) / rowCount;
            auto round = twoPi * (float) rib / (float) ribCount;
            auto root = pointAt(fromCrown, round, 0.012f);
            auto outward = normalize(root - centre);
            auto downward = normalize(pointAt(fromCrown + 0.05f, round, 0.f) - root);
            auto sideways = cross(outward, downward);

            for (auto spine = 0; spine < 6; ++spine)
            {
                auto angle = twoPi * ((float) spine + scatter(seed, spine)) / 6.f;
                auto spread = downward * (0.25f + std::cos(angle) * 0.8f)
                              + sideways * (std::sin(angle) * 0.8f);
                auto reach = 0.10f + 0.05f * scatter(seed, spine + 7);

                // Shorter where the ribs crowd together at the crown.
                reach *= std::min(0.35f + 0.8f * std::sin(fromCrown), 1.f);
                addSpine(mesh,
                         root,
                         root + normalize(outward * 0.25f + spread) * reach,
                         outward);
            }
        }

    auto pot = DeskLayout::plantPot().position;
    auto footPlan = (Vec2 {centre.x, centre.z} - Vec2 {pot.x, pot.z}) * 0.62f;
    addTube(mesh,
            {{pot.x + footPlan.x, gravelHeight - 0.1f, pot.z + footPlan.y},
             centre - Vec3 {0.f, 0.55f, 0.f}},
            0.26f,
            16,
            styleOf(DeskObject::Cactus, 0.24f, Medium::Skin));
}

struct Leaf
{
    // In the picture, and how high above the desk.
    Vec2 tip;
    float tipHeight = 2.f;

    // How far the middle rises over the straight line to the tip.
    float arch = 0.5f;
    float halfWidth = 0.2f;
    float tone = 0.32f;
};

// A channelled, tapering leaf with one pale margin.
void addLeaf(MeshData& mesh, const Vec3& heart, const Leaf& leaf)
{
    constexpr auto steps = 14;

    auto tip = pointInPictureAt(leaf.tip, leaf.tipHeight);
    auto out = normalize(Vec3 {tip.x - heart.x, 0.f, tip.z - heart.z});
    auto root = heart + out * 0.07f;
    auto bend = (root + tip) * 0.5f + Vec3 {0.f, leaf.arch * 1.6f, 0.f};

    auto centreAt = [&](float amount)
    {
        auto left = 1.f - amount;
        return root * (left * left) + bend * (2.f * left * amount)
               + tip * (amount * amount);
    };

    // Across the leaf, one unit being its half width.
    const auto section = Plan {{-1.f, 0.30f},
                               {-0.60f, -0.02f},
                               {0.f, -0.20f},
                               {0.60f, -0.02f},
                               {1.f, 0.30f},
                               {0.92f, 0.40f},
                               {0.50f, 0.14f},
                               {0.f, 0.02f},
                               {-0.50f, 0.14f},
                               {-0.92f, 0.40f}};

    auto loft = Loft {};
    loft.marks = MarksRun::AlongLoops;
    loft.creaseAngle = radians(50.f);
    loft.firstEnd = styleOf(DeskObject::Aloe, leaf.tone, Medium::Skin);
    loft.lastEnd = loft.firstEnd;

    // The margin away from the light's side is left pale.
    auto side = normalize(cross(out, {0.f, 1.f, 0.f}));
    auto isRightPale = side.z > 0.f;

    loft.styleOf = [&](int, int edge)
    {
        auto isPale = isRightPale ? edge == 4 || edge == 5 : edge == 9 || edge == 8;
        auto tone = isPale ? 0.72f : edge > 4 ? leaf.tone : leaf.tone * 0.75f;
        return styleOf(DeskObject::Aloe, tone, Medium::Skin);
    };

    for (auto step = 0; step <= steps; ++step)
    {
        auto amount = (float) step / (float) steps;
        auto along = normalize(centreAt(std::min(amount + 0.01f, 1.f))
                               - centreAt(std::max(amount - 0.01f, 0.f)));
        auto up = normalize(cross(side, along));

        // Full a third of the way out, then drawn down to a point.
        auto width = leaf.halfWidth * (1.05f + 1.1f * amount)
                     * std::pow(1.f - amount, 0.85f);
        width = std::max(width, 0.006f);

        auto loop = Vector<Vec3> {};

        for (const auto& point: section)
            loop.add(centreAt(amount) + side * (point.x * width)
                     + up * (point.y * width));

        loft.loops.add(loop);
    }

    addLoft(mesh, loft);
}

void addAloe(MeshData& mesh)
{
    auto heart = pointInPictureAt({0.187f, 0.69f}, 1.95f);

    addTurned(mesh,
              Frame::at({heart.x, 0.f, heart.z}),
              {{0.10f, gravelHeight - 0.1f, 0.25f},
               {0.13f, gravelHeight + 0.1f, 0.25f},
               {0.19f, heart.y - 0.2f, 0.25f},
               {0.15f, heart.y + 0.05f, 0.25f},
               {0.05f, heart.y + 0.18f, 0.25f}},
              14,
              styleOf(DeskObject::Aloe, 0.25f, Medium::Skin));

    // The nine tips the study measured, then the shorter leaves between them.
    const auto leaves = Vector<Leaf> {{{0.02f, 0.64f}, 2.55f, 0.55f, 0.16f, 0.30f},
                                      {{0.20f, 0.53f}, 3.25f, 0.20f, 0.17f, 0.36f},
                                      {{0.29f, 0.56f}, 3.00f, 0.40f, 0.17f, 0.30f},
                                      {{0.30f, 0.60f}, 2.70f, 0.45f, 0.16f, 0.27f},
                                      {{0.32f, 0.63f}, 2.40f, 0.55f, 0.18f, 0.34f},
                                      {{0.33f, 0.69f}, 1.95f, 0.65f, 0.17f, 0.28f},
                                      {{0.30f, 0.70f}, 2.05f, 0.35f, 0.16f, 0.25f},
                                      {{0.19f, 0.77f}, 1.75f, 0.55f, 0.18f, 0.36f},
                                      {{0.15f, 0.81f}, 1.90f, 0.75f, 0.17f, 0.30f},
                                      {{0.04f, 0.665f}, 2.70f, 0.55f, 0.18f, 0.35f},
                                      {{0.10f, 0.58f}, 3.05f, 0.30f, 0.16f, 0.27f},
                                      {{0.145f, 0.565f}, 3.15f, 0.25f, 0.15f, 0.31f},
                                      {{0.245f, 0.56f}, 3.20f, 0.25f, 0.15f, 0.26f},
                                      {{0.262f, 0.745f}, 1.75f, 0.45f, 0.16f, 0.29f},
                                      {{0.175f, 0.60f}, 2.95f, 0.12f, 0.13f, 0.40f},
                                      {{0.225f, 0.61f}, 2.90f, 0.12f, 0.13f, 0.37f}};

    for (const auto& leaf: leaves)
        addLeaf(mesh, heart, leaf);
}
} // namespace

void addPlantPot(MeshData& mesh)
{
    addPotAndGravel(mesh);
    addCactus(mesh);
    addAloe(mesh);
}
} // namespace MissingFigure
