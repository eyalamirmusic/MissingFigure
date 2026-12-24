#include "CourtGardens.h"

#include "DiningSet.h"
#include "GardenPlants.h"

#include <Core/MeshShapes.h>

#include <algorithm>
#include <cmath>
#include <functional>

namespace MissingFigure
{
namespace
{
constexpr auto groundThickness = 1.4f * courtUnit;

// Garden soil lies this far under the sill, clear of the masonry's own floor.
constexpr auto soilDrop = 0.01f;

constexpr auto wallHeight = 2.3f * courtUnit;
constexpr auto wallThickness = 0.9f * courtUnit;

// Above the garden floor, so the study's table top is table height from it.
constexpr auto platformHeight = 0.8f * courtUnit;

Vec3 studyPoint(float x, float y, float z)
{
    return Vec3 {x, y, z} * courtUnit;
}

// A place in a garden's plan, in study units along right and forward.
Vec2 plan(float alongRight, float alongForward)
{
    return Vec2 {alongRight, alongForward} * courtUnit;
}

Frame studyFrame(const Vec3& studyPosition,
                 CourtGravity gravity,
                 const Vec3& forward)
{
    return Frame::fromUpAndForward(
        studyPosition * courtUnit, courtUp(gravity), forward);
}

// One garden: its frame is in the middle of its opening, looking out, at the court's
// own floor behind the wall. No edge of it lies in a face of the building.
struct GardenSite
{
    std::string name;
    CourtGroundId ground = CourtGroundId::DinersGarden;
    CourtGravity gravity = CourtGravity::A;
    Frame frame;

    // The plan's edges in study units.
    float left = -8.f;
    float right = 8.f;
    float near = 0.f;
    float depth = 16.f;
};

class GardensBuilder
{
public:
    explicit GardensBuilder(const CourtGardensOptions& options)
        : seed(options.seed)
        , nextId(options.firstObjectId)
    {
    }

    CourtGardens build()
    {
        addDinersGarden();
        addCouplesGarden();
        addLeanersGarden();
        addTreeGarden();
        addDiningPlace();
        addPlanter();
        addDoors();

        result.nextObjectId = nextId;
        return std::move(result);
    }

private:
    using Paint = std::function<void(MeshData&, std::uint32_t objectId)>;

    // Each piece draws its own numbers, so changing one never moves another.
    GardenRandom randomFor(int salt) const
    {
        return GardenRandom {seed * 2654435761u + (std::uint32_t) salt * 40503u};
    }

    CourtFurnishing& add(const std::string& name,
                         const Frame& placement,
                         CourtGravity gravity,
                         const Paint& paint)
    {
        auto& item = result.furnishings.create();
        item.name = name;
        item.placement = placement;
        item.gravity = gravity;
        item.objectId = nextId++;
        paint(item.mesh, item.objectId);
        return item;
    }

    // `size` is along right, up and forward; the box stands on `foot`.
    void block(const std::string& name,
               CourtGravity gravity,
               const Frame& foot,
               const Vec3& size)
    {
        result.blockers.add({name,
                             gravity,
                             foot.movedTo(foot.pointAlong(0.f, size.y * 0.5f, 0.f)),
                             size});
    }

    void addGroundOutline(CourtGroundId id,
                          CourtGravity gravity,
                          const Frame& frame,
                          const Vector<Vec2>& outline,
                          float height)
    {
        auto& ground = result.grounds.create();
        ground.id = id;
        ground.gravity = gravity;

        for (const auto& corner: outline)
            ground.corners.add(frame.pointAlong(corner.x, height, corner.y));
    }

    static Frame placeIn(const GardenSite& site, const Vec2& at, float turn = 0.f)
    {
        auto placed =
            site.frame.movedTo(site.frame.pointAlong(at.x, -soilDrop, at.y));
        return placed.turnedAbout(site.frame.up, turn);
    }

    void addGround(const GardenSite& site)
    {
        auto outline = Vector<Vec2> {plan(site.left, site.near),
                                     plan(site.right, site.near),
                                     plan(site.right, site.depth),
                                     plan(site.left, site.depth)};

        add(site.name + " ground",
            placeIn(site, {}),
            site.gravity,
            [&](MeshData& mesh, std::uint32_t objectId)
            {
                addSlab(
                    mesh,
                    {},
                    outline,
                    -groundThickness,
                    0.f,
                    {.tone = 0.96f, .medium = Medium::Paper, .objectId = objectId});
            });

        addGroundOutline(site.ground, site.gravity, site.frame, outline, -soilDrop);
    }

    // Uneven flags set along the points.
    void addPath(const GardenSite& site, const Vector<Vec2>& points, int salt)
    {
        auto random = randomFor(salt);
        auto flags = Vector<Vec2> {};

        for (auto index = 1; index < points.size(); ++index)
        {
            auto run = points[index] - points[index - 1];
            auto steps = std::max(1, (int) std::round(length(run) / 0.44f));

            for (auto step = 0; step < steps; ++step)
                flags.add(points[index - 1] + run * ((float) step / (float) steps));
        }

        add(site.name + " path",
            placeIn(site, {}),
            site.gravity,
            [&](MeshData& mesh, std::uint32_t objectId)
            {
                for (auto index = 0; index < flags.size(); ++index)
                    addFlag(mesh, flags, index, objectId, random);
            });
    }

    static void addFlag(MeshData& mesh,
                        const Vector<Vec2>& flags,
                        int index,
                        std::uint32_t objectId,
                        GardenRandom& random)
    {
        const auto& centre = flags[index];
        auto next = std::min(index + 1, flags.size() - 1);
        auto along = normalize(flags[next] - flags[next - 1]);
        auto across = Vec2 {-along.y, along.x};
        auto longHalf = random.between(0.17f, 0.2f);
        auto wideHalf = random.between(0.27f, 0.36f);
        auto shift = random.between(-0.05f, 0.05f);
        auto start = random.between(0.f, 1.f);

        // Any points in order round an ellipse make a convex flag.
        constexpr auto corners = 9;
        auto outline = Vector<Vec2> {};

        for (auto corner = 0; corner < corners; ++corner)
        {
            auto jitter = random.between(-0.32f, 0.32f);
            auto angle = twoPi * ((float) corner + start + jitter) / corners;
            outline.add(centre + along * (longHalf * std::cos(angle))
                        + across * (wideHalf * std::sin(angle) + shift));
        }

        addSlab(mesh,
                {},
                outline,
                -0.03f,
                0.014f,
                {.tone = random.between(0.8f, 0.9f), .objectId = objectId},
                across);
    }

    // Down one side, along the far end and back up the other.
    void addGardenWall(const GardenSite& site, bool hasLeft, bool hasRight)
    {
        auto inset = wallThickness * 0.5f / courtUnit;
        auto far = site.depth - inset;
        auto points = Vector<Vec2> {};

        if (hasLeft)
            points.add(plan(site.left + inset, 1.2f));

        points.add(plan(site.left + (hasLeft ? inset : 0.f), far));
        points.add(plan(site.right - (hasRight ? inset : 0.f), far));

        if (hasRight)
            points.add(plan(site.right - inset, 1.2f));

        auto name = site.name + " wall";
        auto placement = placeIn(site, {});

        add(name,
            placement,
            site.gravity,
            [&](MeshData& mesh, std::uint32_t objectId)
            {
                auto body = SurfaceStyle {.tone = 0.84f, .objectId = objectId};
                auto cap = SurfaceStyle {.tone = 0.95f, .objectId = objectId};

                for (auto index = 1; index < points.size(); ++index)
                    addWallRun(mesh, points[index - 1], points[index], body, cap);

                for (const auto& point: points)
                    addPier(mesh, point, body, cap);
            });

        for (auto index = 1; index < points.size(); ++index)
        {
            auto run = wallFrame(points[index - 1], points[index]);
            block(name,
                  site.gravity,
                  placement * run,
                  {wallThickness,
                   wallHeight,
                   distance(points[index - 1], points[index])});
        }
    }

    // On the ground halfway between, forward along the run.
    static Frame wallFrame(const Vec2& from, const Vec2& to)
    {
        auto middle = (from + to) * 0.5f;
        auto run = to - from;
        return Frame::fromUpAndForward(localPoint(middle.x, 0.f, middle.y),
                                       {0.f, 1.f, 0.f},
                                       localPoint(run.x, 0.f, run.y));
    }

    static void addWallRun(MeshData& mesh,
                           const Vec2& from,
                           const Vec2& to,
                           const SurfaceStyle& body,
                           const SurfaceStyle& cap)
    {
        auto frame = wallFrame(from, to);
        auto run = distance(from, to);
        auto capHeight = 0.07f;
        auto side = wallThickness * 0.5f;
        auto end = run * 0.5f;

        addSlab(mesh,
                frame,
                {{-side, -end}, {side, -end}, {side, end}, {-side, end}},
                -0.02f,
                wallHeight - capHeight,
                body);

        auto half = side + 0.035f;
        auto base = wallHeight - capHeight;

        // A saddle-backed coping, so rain runs off and the top edge draws.
        auto lying =
            Frame::fromUpAndForward(frame.position, frame.forward, frame.up);
        addSlab(mesh,
                lying,
                {{-half, base},
                 {half, base},
                 {half, base + 0.035f},
                 {0.f, wallHeight + 0.02f},
                 {-half, base + 0.035f}},
                -run * 0.5f,
                run * 0.5f,
                cap,
                {0.f, 1.f});
    }

    static void addPier(MeshData& mesh,
                        const Vec2& at,
                        const SurfaceStyle& body,
                        const SurfaceStyle& cap)
    {
        auto foot = localPoint(at.x, 0.f, at.y);
        auto side = wallThickness + 0.12f;
        auto height = wallHeight + 0.09f;
        auto up = Vec3 {0.f, 1.f, 0.f};

        addBox(mesh,
               Frame::at(foot + up * (height * 0.5f - 0.015f)),
               {side, height + 0.03f, side},
               body);
        addBox(mesh,
               Frame::at(foot + up * (height + 0.035f)),
               {side + 0.07f, 0.05f, side + 0.07f},
               cap);

        auto ball = Vector<Vec2> {{0.05f, 0.f}, {0.035f, 0.03f}};

        for (auto step = 1; step < 7; ++step)
        {
            auto angle = pi * (float) step / 7.f;
            ball.add({0.1f * std::sin(angle), 0.13f - 0.1f * std::cos(angle)});
        }

        addLathe(mesh, Frame::at(foot + up * (height + 0.055f)), ball, 14, cap);
    }

    void addTreeAt(const GardenSite& site,
                   const std::string& name,
                   const Vec2& at,
                   const TreeShape& shape,
                   const FoliageStyle& foliage,
                   int salt)
    {
        auto random = randomFor(salt);
        auto placement = placeIn(site, at);

        add(name,
            placement,
            site.gravity,
            [&](MeshData& mesh, std::uint32_t objectId)
            {
                auto style = foliage;
                style.objectId = objectId;
                addTree(mesh, {}, shape, style, random);
            });

        auto side = shape.trunkRadius * 3.f;
        block(name, site.gravity, placement, {side, shape.height * 0.5f, side});
    }

    struct Bush
    {
        // Study units.
        Vec2 at;
        float radius = 1.8f;
        float height = 2.6f;
    };

    void addBushes(const GardenSite& site, const Vector<Bush>& bushes, int salt)
    {
        for (auto index = 0; index < bushes.size(); ++index)
        {
            const auto& bush = bushes[index];
            auto random = randomFor(salt + index);
            auto name = site.name + " bush " + std::to_string(index + 1);
            auto radius = bush.radius * courtUnit;
            auto height = bush.height * courtUnit;
            auto placement = placeIn(site, bush.at * courtUnit);

            add(name,
                placement,
                site.gravity,
                [&](MeshData& mesh, std::uint32_t objectId)
                {
                    addBush(mesh,
                            {},
                            radius,
                            height,
                            7,
                            {.objectId = objectId},
                            random);
                });

            block(name,
                  site.gravity,
                  placement,
                  {radius * 1.7f, height, radius * 1.7f});
        }
    }

    static GardenSite dinersSite()
    {
        return {.name = "diners' garden",
                .ground = CourtGroundId::DinersGarden,
                .gravity = CourtGravity::C,
                .frame = studyFrame(
                    {15.5f, 10.25f, 12.5f}, CourtGravity::C, {1.f, 0.f, 0.f}),
                .left = -16.f,
                .right = 8.5f,
                .near = 1.02f,
                .depth = 17.f};
    }

    // Runs out over the sill, so the near chair has room behind it.
    static Vector<Vec2> platformOutline()
    {
        return {plan(-3.8f, -3.1f),
                plan(5.7f, -3.1f),
                plan(5.7f, 6.1f),
                plan(-3.8f, 6.1f)};
    }

    void addDinersGarden()
    {
        auto site = dinersSite();
        addGround(site);
        addGardenWall(site, true, true);

        // The small tree of the study, in its round bed.
        auto bedAt = plan(-6.9f, 5.4f);
        auto bedName = std::string {"round bed"};
        auto bed = placeIn(site, bedAt);

        add(bedName,
            bed,
            site.gravity,
            [&](MeshData& mesh, std::uint32_t objectId)
            {
                addLathe(mesh,
                         {},
                         {{0.4f, -0.02f},
                          {0.4f, 0.13f},
                          {0.42f, 0.14f},
                          {0.42f, 0.18f},
                          {0.33f, 0.18f},
                          {0.33f, 0.14f}},
                         28,
                         {.tone = 0.86f, .objectId = objectId});
                addLathe(
                    mesh,
                    {},
                    {{0.332f, 0.1f}, {0.325f, 0.15f}, {0.1f, 0.18f}},
                    28,
                    {.tone = 0.4f, .medium = Medium::Paper, .objectId = objectId});
            });
        block(bedName, site.gravity, bed, {0.8f, 0.18f, 0.8f});

        addTreeAt(site,
                  "small tree",
                  bedAt,
                  {.height = 1.42f,
                   .crownRadius = {0.45f, 0.42f},
                   .trunkRadius = 0.034f,
                   .branchCount = 6,
                   .spraysPerBranch = 2,
                   .sprayLength = 0.36f},
                  {.leafLength = 0.19f, .leafWidth = 0.09f},
                  11);

        addTreeAt(site,
                  "diners' far tree",
                  plan(-10.5f, 12.5f),
                  {.height = 3.4f,
                   .crownRadius = {1.05f, 0.95f},
                   .lean = {0.2f, -0.1f}},
                  {},
                  12);

        addBushes(site,
                  {{{-1.5f, 13.9f}, 2.1f, 2.7f},
                   {{2.2f, 14.3f}, 1.5f, 2.f},
                   {{6.f, 13.2f}, 1.8f, 3.f},
                   {{-13.4f, 6.5f}, 1.6f, 2.2f},
                   {{6.4f, 8.2f}, 1.3f, 1.8f}},
                  100);

        addPath(site,
                {plan(-5.2f, 1.f),
                 plan(-4.9f, 5.5f),
                 plan(-3.8f, 9.f),
                 plan(-5.6f, 12.f),
                 plan(-6.4f, 14.8f)},
                13);
    }

    // Seen through the ceiling's arch, with the couple walking out into it.
    void addCouplesGarden()
    {
        auto site = GardenSite {.name = "couple's garden",
                                .ground = CourtGroundId::CouplesGarden,
                                .gravity = CourtGravity::B,
                                .frame = studyFrame({-10.25f, 36.55f, 2.125f},
                                                    CourtGravity::B,
                                                    {0.f, 1.f, 0.f}),
                                .left = -8.875f,
                                .right = 6.f,
                                .depth = 20.f};
        addGround(site);
        addGardenWall(site, false, true);

        addTreeAt(site,
                  "couple's near tree",
                  plan(-2.5f, 6.4f),
                  {.height = 3.1f,
                   .crownRadius = {0.95f, 0.85f},
                   .lean = {-0.15f, 0.1f},
                   .branchCount = 6},
                  {},
                  21);

        addBushes(site,
                  {{{-3.4f, 16.6f}, 2.f, 2.6f},
                   {{-3.6f, 9.8f}, 1.5f, 1.9f},
                   {{3.6f, 15.6f}, 1.4f, 2.8f}},
                  200);

        addPath(site,
                {plan(-0.5f, 0.9f),
                 plan(-3.6f, 1.9f),
                 plan(-6.6f, 3.4f),
                 plan(-6.9f, 7.f),
                 plan(-5.6f, 11.f),
                 plan(-6.2f, 15.5f)},
                22);
    }

    // Round the corner from the couple's and one step above it.
    void addLeanersGarden()
    {
        auto site = GardenSite {.name = "leaner's garden",
                                .ground = CourtGroundId::LeanersGarden,
                                .gravity = CourtGravity::B,
                                .frame = studyFrame({-9.5f, 28.125f, -8.f},
                                                    CourtGravity::B,
                                                    {0.f, 0.f, -1.f}),
                                .left = -8.f,
                                .right = 27.625f,
                                .depth = 20.f};
        addGround(site);
        addGardenWall(site, true, true);

        addTreeAt(site,
                  "leaner's tree",
                  plan(7.2f, 10.5f),
                  {.height = 3.3f,
                   .crownRadius = {1.05f, 0.9f},
                   .trunkRadius = 0.09f,
                   .lean = {0.15f, 0.f},
                   .isBare = true},
                  {},
                  31);

        addBushes(site,
                  {{{4.f, 16.8f}, 1.9f, 2.5f},
                   {{12.5f, 16.6f}, 2.1f, 3.f},
                   {{20.8f, 4.4f}, 1.7f, 2.4f}},
                  300);

        addPath(site,
                {plan(0.f, 1.f),
                 plan(1.2f, 6.f),
                 plan(4.f, 9.f),
                 plan(9.5f, 13.6f),
                 plan(16.f, 14.5f)},
                32);
    }

    // Beyond the vault at the foot of the player's stair, looked up into from below.
    void addTreeGarden()
    {
        auto site = GardenSite {.name = "tree garden",
                                .ground = CourtGroundId::TreeGarden,
                                .gravity = CourtGravity::A,
                                .frame = studyFrame({3.025f, 9.5f, -8.f},
                                                    CourtGravity::A,
                                                    {0.f, 0.f, -1.f}),
                                .left = -9.f,
                                .right = 17.f,
                                .depth = 21.f};
        addGround(site);
        addGardenWall(site, true, true);

        addTreeAt(site,
                  "arch tree",
                  plan(5.9f, 7.6f),
                  {.height = 3.5f,
                   .crownRadius = {1.1f, 1.f},
                   .trunkRadius = 0.08f,
                   .lean = {0.25f, 0.1f},
                   .branchCount = 11},
                  {.leafLength = 0.36f, .leafWidth = 0.24f},
                  41);

        addBushes(
            site, {{{10.5f, 15.f}, 2.f, 3.2f}, {{-3.f, 10.f}, 1.7f, 2.5f}}, 400);

        addPath(site, {plan(0.f, 1.f), plan(0.4f, 7.f), plan(6.f, 14.f)}, 42);

        // Far enough off to stay low whatever arch it is seen through.
        auto sun = site.frame;
        sun.position =
            site.frame.pointAlong(35.f * courtUnit, 0.f, 52.f * courtUnit);
        add("low sun",
            sun,
            site.gravity,
            [&](MeshData& mesh, std::uint32_t objectId)
            {
                auto facing =
                    Frame::fromUpAndForward({0.f, 21.5f * courtUnit, 0.f},
                                            localPoint(-0.57f, -0.1f, -0.82f),
                                            {0.f, 1.f, 0.f});
                auto radius = 2.3f * courtUnit;
                addLathe(
                    mesh,
                    facing,
                    {{radius * 0.96f, -0.02f},
                     {radius, 0.f},
                     {radius * 0.96f, 0.02f}},
                    48,
                    {.tone = 1.f, .medium = Medium::Paper, .objectId = objectId});
            });
    }

    void addDiningPlace()
    {
        auto site = dinersSite();
        auto gravity = site.gravity;

        add("diners' platform",
            site.frame,
            gravity,
            [&](MeshData& mesh, std::uint32_t objectId)
            {
                addSlab(mesh,
                        {},
                        platformOutline(),
                        -0.03f,
                        platformHeight,
                        {.tone = 0.93f, .objectId = objectId});
            });
        addGroundOutline(CourtGroundId::DinersPlatform,
                         gravity,
                         site.frame,
                         platformOutline(),
                         platformHeight);

        // The study's four corners, squared up.
        auto table = Frame::fromUpAndForward(
            studyPoint(17.4f, 7.9f, 13.3f), courtUp(gravity), {0.993f, -0.12f, 0.f});
        auto shape = TableShape {.height = 2.7f * courtUnit};
        auto wood = [](std::uint32_t objectId)
        {
            return SurfaceStyle {
                .tone = 0.55f, .medium = Medium::Wood, .objectId = objectId};
        };

        add("dining table",
            table,
            gravity,
            [&](MeshData& mesh, std::uint32_t objectId)
            { addDiningTable(mesh, shape, wood(objectId)); });
        block("dining table",
              gravity,
              table,
              {shape.width, shape.height, shape.depth});

        add("table cloth",
            table,
            gravity,
            [&](MeshData& mesh, std::uint32_t objectId)
            {
                addTableCloth(
                    mesh,
                    shape,
                    {.tone = 0.97f, .medium = Medium::Cloth, .objectId = objectId});
            });

        // C4 has their back to the opening; C3 sits round the corner on the left.
        auto nearSeat = table.movedTo(table.pointAlong(0.f, 0.f, -0.98f));
        auto sideSeat = Frame::fromUpAndForward(
            table.pointAlong(-1.0f, 0.f, -0.05f), table.up, table.right());

        addChairAt("chair C4", nearSeat);
        addChairAt("chair C3", sideSeat);

        auto onCloth = [&](float alongRight, float alongForward, float turn)
        {
            return table
                .movedTo(table.pointAlong(alongRight, shape.height, alongForward))
                .turnedAbout(table.up, turn);
        };

        auto china = [](MeshData& mesh, std::uint32_t objectId)
        {
            addPlate(mesh,
                     {.tone = 1.f, .medium = Medium::Paper, .objectId = objectId});
        };
        auto glass = [](MeshData& mesh, std::uint32_t objectId)
        {
            addWineGlass(
                mesh,
                {.tone = 0.62f, .medium = Medium::Glass, .objectId = objectId});
        };

        add("plate C4", onCloth(0.f, -0.52f, 0.f), gravity, china);
        add("plate C3", onCloth(-0.53f, -0.05f, 0.f), gravity, china);
        add("glass C4", onCloth(0.21f, -0.36f, 0.f), gravity, glass);
        add("glass C3", onCloth(-0.36f, -0.24f, 0.f), gravity, glass);

        add("bottle",
            onCloth(0.08f, 0.06f, 0.f),
            gravity,
            [](MeshData& mesh, std::uint32_t objectId)
            {
                addBottle(
                    mesh,
                    {.tone = 0.18f, .medium = Medium::Glass, .objectId = objectId});
            });

        add("bread",
            onCloth(0.36f, 0.24f, 0.5f),
            gravity,
            [](MeshData& mesh, std::uint32_t objectId)
            {
                addLoaf(
                    mesh,
                    {.tone = 0.68f, .medium = Medium::Paper, .objectId = objectId});
            });
    }

    void addChairAt(const std::string& name, const Frame& placement)
    {
        add(name,
            placement,
            CourtGravity::C,
            [](MeshData& mesh, std::uint32_t objectId)
            {
                addChair(
                    mesh,
                    {.tone = 0.42f, .medium = Medium::Wood, .objectId = objectId});
            });
        block(name,
              CourtGravity::C,
              placement,
              {chairWidth, chairBackHeight, chairDepth + 0.1f});
        result.seats.add(
            {name,
             placement.movedTo(placement.pointAlong(0.f, chairSeatHeight, 0.f))});
    }

    // At the outer corner of the lower-right floor, on a block of its own.
    void addPlanter()
    {
        auto gravity = CourtGravity::C;
        constexpr auto plinthTop = 0.04f;
        auto foot = studyFrame({12.f, -0.25f, 13.5f}, gravity, {1.f, 0.f, 0.f});

        add("planter plinth",
            foot,
            gravity,
            [](MeshData& mesh, std::uint32_t objectId)
            {
                auto style = SurfaceStyle {.tone = 0.8f, .objectId = objectId};
                addBox(mesh,
                       Frame::at({0.f, plinthTop - 0.05f, 0.f}),
                       {0.62f, 0.1f, 0.62f},
                       style);
                addBox(mesh,
                       Frame::at({0.f, -0.22f, 0.f}),
                       {0.52f, 0.3f, 0.52f},
                       style);
            });

        auto pot = foot.movedTo(foot.pointAlong(0.f, plinthTop, 0.f));

        add("planter",
            pot,
            gravity,
            [](MeshData& mesh, std::uint32_t objectId)
            {
                addLathe(mesh,
                         {},
                         {{0.17f, 0.f},
                          {0.18f, 0.02f},
                          {0.18f, 0.05f},
                          {0.13f, 0.09f},
                          {0.17f, 0.15f},
                          {0.235f, 0.33f},
                          {0.25f, 0.5f},
                          {0.245f, 0.56f},
                          {0.28f, 0.58f},
                          {0.285f, 0.63f},
                          {0.27f, 0.65f},
                          {0.235f, 0.65f},
                          {0.225f, 0.6f}},
                         32,
                         {.tone = 0.62f, .objectId = objectId});
                addLathe(
                    mesh,
                    {},
                    {{0.226f, 0.57f}, {0.224f, 0.61f}, {0.05f, 0.625f}},
                    24,
                    {.tone = 0.25f, .medium = Medium::Paper, .objectId = objectId});
            });
        block("planter", gravity, pot, {0.57f, 0.65f, 0.57f});

        auto random = randomFor(61);
        add("planter flowers",
            pot.movedTo(pot.pointAlong(0.f, 0.61f, 0.f)),
            gravity,
            [&](MeshData& mesh, std::uint32_t objectId)
            {
                addPotFlowers(mesh,
                              {},
                              0.22f,
                              0.62f,
                              {.leafWidth = 0.13f, .objectId = objectId},
                              random);
            });
    }

    struct DoorPlace
    {
        std::string name;
        CourtGravity gravity = CourtGravity::A;
        Frame sill;
        DoorShape shape;
        DoorHinge hinge = DoorHinge::Left;
        float surroundTone = 0.7f;
        float leafTone = 0.4f;
        float restAngle = 0.f;
    };

    void addDoor(const DoorPlace& place)
    {
        add(place.name + " surround",
            place.sill,
            place.gravity,
            [&](MeshData& mesh, std::uint32_t objectId)
            {
                addDoorSurround(mesh,
                                place.shape,
                                {.tone = place.surroundTone,
                                 .medium = Medium::Wood,
                                 .objectId = objectId});
            });

        for (auto index = 0; index < place.shape.leafCount; ++index)
        {
            auto isPair = place.shape.leafCount == 2;
            auto side = isPair ? (index == 0 ? DoorHinge::Left : DoorHinge::Right)
                               : place.hinge;

            auto& door = result.doors.create();
            door.name = place.name;

            if (isPair)
                door.name += index == 0 ? " left" : " right";

            door.gravity = place.gravity;
            door.objectId = nextId++;
            door.hingeSide = side;
            door.hinge = place.sill * doorHinge(place.shape, side);
            door.leafSize = doorLeafSize(place.shape);
            door.restAngle = place.restAngle;
            addDoorLeaf(door.leaf,
                        place.shape,
                        side,
                        {.tone = place.leafTone,
                         .medium = Medium::Wood,
                         .objectId = door.objectId});
        }
    }

    void addDoors()
    {
        // Seen from under its sill; the way to the mill.
        addDoor({.name = "mill door",
                 .gravity = CourtGravity::B,
                 .sill = studyFrame(
                     {-0.5f, 0.375f, -6.75f}, CourtGravity::B, {0.f, 0.f, -1.f}),
                 .shape = {.openingWidth = 3.75f * courtUnit,
                           .openingHeight = 8.8f * courtUnit,
                           .archRise = 1.05f * courtUnit},
                 .hinge = DoorHinge::Right,
                 .surroundTone = 0.5f,
                 .leafTone = 0.3f,
                 .restAngle = radians(28.f)});

        // The pale leaf standing ajar in the dark wall.
        addDoor({.name = "terrace door",
                 .gravity = CourtGravity::C,
                 .sill = studyFrame(
                     {10.f, 4.375f, 2.f}, CourtGravity::C, {1.f, 0.f, 0.f}),
                 .shape = {.openingWidth = 2.75f * courtUnit,
                           .openingHeight = 8.f * courtUnit},
                 .hinge = DoorHinge::Left,
                 .surroundTone = 0.6f,
                 .leafTone = 0.92f,
                 .restAngle = radians(38.f)});

        // Its foot is on the balcony, hidden behind the balcony's own floor.
        addDoor(
            {.name = "tower door",
             .gravity = CourtGravity::A,
             .sill = studyFrame({5.f, 21.f, 27.f}, CourtGravity::A, {1.f, 0.f, 0.f}),
             .shape = {.openingWidth = 2.4f * courtUnit,
                       .openingHeight = 9.3f * courtUnit,
                       .archRise = 1.2f * courtUnit},
             .hinge = DoorHinge::Right,
             .surroundTone = 0.45f,
             .leafTone = 0.25f,
             .restAngle = 0.f});

        // The study gives only its outline in the picture; this is that outline on
        // the plane of the dark wall, standing on the landing.
        addDoor({.name = "landing door",
                 .gravity = CourtGravity::A,
                 .sill = studyFrame(
                     {10.f, 21.f, 19.35f}, CourtGravity::A, {1.f, 0.f, 0.f}),
                 .shape = {.openingWidth = 5.f * courtUnit,
                           .openingHeight = 12.7f * courtUnit,
                           .leafCount = 2,
                           .handleHeight = 1.1f},
                 .surroundTone = 0.4f,
                 .leafTone = 0.22f,
                 .restAngle = 0.f});
    }

    CourtGardens result;
    std::uint32_t seed;
    std::uint32_t nextId;
};
} // namespace

Frame CourtDoor::leafPlacement(float openAngle) const
{
    return openedDoor(hinge, hingeSide, openAngle);
}

const CourtFurnishing* CourtGardens::findFurnishing(std::string_view name) const
{
    for (const auto& item: furnishings)
        if (item.name == name)
            return &item;

    return nullptr;
}

const CourtDoor* CourtGardens::findDoor(std::string_view name) const
{
    for (const auto& door: doors)
        if (door.name == name)
            return &door;

    return nullptr;
}

int CourtGardens::triangleCount() const
{
    auto count = 0;

    for (const auto& item: furnishings)
        count += item.mesh.triangleCount();

    for (const auto& door: doors)
        count += door.leaf.triangleCount();

    return count;
}

CourtGardens buildCourtGardens(const CourtGardensOptions& options)
{
    return GardensBuilder {options}.build();
}
} // namespace MissingFigure
