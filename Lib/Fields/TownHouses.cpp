#include "TownHouses.h"

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
namespace
{
constexpr auto storeyHeight = 2.6f;
constexpr auto gableThickness = 0.35f;

// Below any ground it stands on.
constexpr auto footing = -0.4f;

// Going up: how far to each side the gable reaches, and at what height.
Vector<Vec2> gableOutline(const TownHouse& house)
{
    auto half = house.width * 0.5f;
    auto rise = house.ridge - house.eaves;
    auto outline = Vector<Vec2> {{half, footing}, {half, house.eaves + 0.1f}};

    if (house.gable == TownGable::Spout)
    {
        outline.add({0.45f, house.ridge + 0.15f});
        outline.add({0.45f, house.ridge + 0.65f});
    }
    else if (house.gable == TownGable::Neck)
    {
        auto neck = half * 0.42f;
        auto shoulder = house.eaves + rise * 0.62f;
        outline.add({half * 0.86f, house.eaves + rise * 0.2f});
        outline.add({half * 0.6f, house.eaves + rise * 0.45f});
        outline.add({neck * 1.06f, shoulder});
        outline.add({neck, shoulder});
        outline.add({neck, house.ridge + 0.35f});
        outline.add({neck * 1.2f, house.ridge + 0.35f});
        outline.add({neck * 1.2f, house.ridge + 0.5f});
        outline.add({neck * 0.35f, house.ridge + 0.95f});
    }
    else
    {
        constexpr auto steps = 4;

        for (auto step = 0; step < steps; ++step)
        {
            auto reach = half * (1.f - (float) step / (float) steps);
            auto top =
                house.eaves + 0.5f + rise * (float) (step + 1) / (float) steps;
            outline.add({reach, step == 0 ? house.eaves + 0.1f : outline.back().y});
            outline.add({reach, top});
        }
    }

    return outline;
}

// A wall as thick as a brick is long, whose top stands clear of the roof behind it.
void addGable(TownMesh& mesh, const TownPlot& plot, const TownHouse& house)
{
    auto outline = gableOutline(house);
    auto thickness = plot.direction(gableThickness, 0.f);

    // Laid along everything that looks at the sky.
    auto addCoping = [&](const Vec2& from, const Vec2& to, float side)
    {
        auto a = plot.at(-0.06f, from.x * side, from.y);
        auto b = plot.at(-0.06f, to.x * side, to.y);
        auto rise = Vec3 {0.f, 0.12f, 0.f};
        mesh.addSlab({a, b, b + rise, a + rise},
                     plot.direction(gableThickness + 0.12f, 0.f),
                     TownInks::coping);
    };

    for (auto index = 0; index + 1 < outline.size(); ++index)
    {
        const auto& low = outline[index];
        const auto& high = outline[index + 1];

        if (high.y - low.y > 1.e-3f)
            mesh.addSlab({plot.at(0.f, -low.x, low.y),
                          plot.at(0.f, low.x, low.y),
                          plot.at(0.f, high.x, high.y),
                          plot.at(0.f, -high.x, high.y)},
                         thickness,
                         house.walls);

        if (low.x - high.x > 1.e-3f)
            for (auto side: {-1.f, 1.f})
                addCoping(low, high, side);
    }

    const auto& peak = outline.back();
    addCoping({-peak.x, peak.y}, peak, 1.f);
}

void addDoor(TownMesh& mesh,
             const TownWallFace& wall,
             float across,
             int seed,
             float stepDepth = 0.7f)
{
    auto isLit = fieldsRandom(seed, 3, 71) > 0.45f;
    mesh.addPanel(wall, across, 0.f, {1.3f, 2.75f}, 0.04f, TownInks::frame);
    mesh.addPanel(wall, across, 0.2f, {1.f, 1.85f}, 0.07f, TownInks::timber);
    mesh.addPanel(wall,
                  across,
                  2.2f,
                  {1.f, 0.42f},
                  0.07f,
                  isLit ? TownInks::litPane : TownInks::darkPane);

    auto step = Vector<Vec3> {wall.at(across - 0.8f, footing, 0.01f),
                              wall.at(across + 0.8f, footing, 0.01f),
                              wall.at(across + 0.8f, 0.3f, 0.01f),
                              wall.at(across - 0.8f, 0.3f, 0.01f)};
    mesh.addSlab(step, wall.outward * stepDepth, TownInks::coping);
}

// Windows in even bays, storey over storey.
void addStoreys(TownMesh& mesh,
                const TownWallFace& wall,
                float width,
                float eaves,
                bool hasDoor,
                int seed)
{
    auto bays = std::max(1, (int) std::floor((width - 0.5f) / 1.45f));
    auto pitch = (width - 0.5f) / (float) bays;
    auto storeys = std::max(1, (int) std::floor((eaves + 0.35f) / storeyHeight));
    auto doorBay = fieldsRandom(seed, 0, 17) < 0.5f ? 0 : bays - 1;

    for (auto storey = 0; storey < storeys; ++storey)
        for (auto bay = 0; bay < bays; ++bay)
        {
            auto across = ((float) bay - (float) (bays - 1) * 0.5f) * pitch;

            if (storey == 0 && hasDoor && bay == doorBay)
            {
                addDoor(mesh, wall, across, seed);
                continue;
            }

            auto isLit = fieldsRandom(bay * 7 + storey, seed, 29) < 0.6f;
            auto size = Vec2 {0.86f, storey == 0 ? 1.55f : 1.35f};
            auto up = 0.85f + storeyHeight * (float) storey;
            addTownWindow(mesh, wall, across, up, size, isLit);
        }
}

void addChimney(TownMesh& mesh, const TownPlot& foot, float bottom, float top)
{
    mesh.addBox(foot, {-0.4f, -0.32f, bottom}, {0.4f, 0.32f, top}, TownInks::brick);
    mesh.addBox(foot,
                {-0.48f, -0.4f, top},
                {0.48f, 0.4f, top + 0.14f},
                TownInks::coping);
}

TownWallFace
    wallAt(const TownPlot& plot, const Vec2& from, const Vec2& to, const Vec3& out)
{
    return TownWallFace::between(
        plot.at(from.x, from.y, 0.f), plot.at(to.x, to.y, 0.f), out);
}

// Four walls without a top, on a plan of its two ends and its half width.
void addBody(TownMesh& mesh,
             const TownPlot& plot,
             float from,
             float to,
             float half,
             float eaves,
             const TownInk& ink)
{
    auto ring = [&](float up)
    {
        return Vector<Vec3> {plot.at(from, -half, up),
                             plot.at(to, -half, up),
                             plot.at(to, half, up),
                             plot.at(from, half, up)};
    };

    mesh.addWalls(ring(footing), ring(eaves), ink);
}

void addPeak(TownMesh& mesh,
             const TownPlot& plot,
             float ahead,
             float half,
             float eaves,
             float ridge,
             float faces,
             const TownInk& ink)
{
    mesh.addFace({plot.at(ahead, -half, eaves),
                  plot.at(ahead, half, eaves),
                  plot.at(ahead, 0.f, ridge)},
                 plot.direction(faces, 0.f),
                 ink);
}
} // namespace

void addTownWindow(TownMesh& mesh,
                   const TownWallFace& wall,
                   float across,
                   float up,
                   const Vec2& size,
                   bool isLit)
{
    mesh.addPanel(wall,
                  across,
                  up - 0.09f,
                  size + Vec2 {0.18f, 0.18f},
                  0.03f,
                  TownInks::frame);
    mesh.addPanel(wall,
                  across,
                  up,
                  size,
                  0.045f,
                  isLit ? TownInks::litPane : TownInks::darkPane);

    mesh.addPanel(wall, across, up, {0.07f, size.y}, 0.055f, TownInks::frame);
    mesh.addPanel(
        wall, across, up + size.y * 0.6f, {size.x, 0.07f}, 0.055f, TownInks::frame);
}

void addTownRoof(TownMesh& mesh,
                 const TownPlot& plot,
                 const TownRoof& roof,
                 const TownInk& ink)
{
    constexpr auto thickness = 0.16f;
    auto drop = (roof.ridge - roof.eaves) / roof.half * roof.overhang;
    auto from = roof.from - roof.overhang;
    auto to = roof.to + roof.overhang;

    for (auto side: {-1.f, 1.f})
    {
        auto edge = (roof.half + roof.overhang) * side;
        auto eaves = roof.eaves - drop;
        mesh.addSlab({plot.at(from, edge, eaves),
                      plot.at(to, edge, eaves),
                      plot.at(to, 0.f, roof.ridge),
                      plot.at(from, 0.f, roof.ridge)},
                     {0.f, thickness, 0.f},
                     ink);
    }
}

void addTownHouse(TownMesh& mesh, const TownPlot& plot, const TownHouse& house)
{
    auto half = house.width * 0.5f;
    mesh.startObject();
    addGable(mesh, plot, house);
    addBody(
        mesh, plot, gableThickness, house.depth, half, house.eaves, house.walls);
    addPeak(mesh,
            plot,
            house.depth,
            half,
            house.eaves,
            house.ridge,
            1.f,
            house.walls);

    auto front =
        wallAt(plot, {0.f, -half}, {0.f, half}, plot.direction(-1.f, 0.f));
    addStoreys(mesh, front, house.width, house.eaves, true, house.seed);

    // The loft: a hatch under the beam that goods are hoisted by.
    auto loft = house.eaves + 0.3f;
    addTownWindow(mesh,
                  front,
                  0.f,
                  loft,
                  {0.8f, 1.05f},
                  fieldsRandom(house.seed, 5, 91) < 0.35f);
    mesh.addBeam(plot.at(0.1f, 0.f, house.ridge - 0.45f),
                 plot.at(-0.8f, 0.f, house.ridge - 0.45f),
                 0.16f,
                 TownInks::timber);

    auto back = wallAt(plot,
                       {house.depth, -half},
                       {house.depth, half},
                       plot.direction(1.f, 0.f));
    addStoreys(mesh, back, house.width, house.eaves, true, house.seed + 400);
    addTownWindow(mesh,
                  back,
                  0.f,
                  loft,
                  {0.7f, 0.9f},
                  fieldsRandom(house.seed, 6, 91) < 0.35f);

    for (auto side: {-1.f, 1.f})
        if (side < 0.f ? house.isOpenRight : house.isOpenLeft)
        {
            auto wall = wallAt(plot,
                               {gableThickness, half * side},
                               {house.depth, half * side},
                               plot.direction(0.f, side));
            auto length = house.depth - gableThickness;
            auto seed = house.seed + (side < 0.f ? 600 : 800);
            addStoreys(mesh, wall, length, house.eaves, false, seed);
        }

    mesh.startObject();
    addTownRoof(mesh,
                plot,
                {.from = gableThickness,
                 .to = house.depth + 0.05f,
                 .half = half,
                 .eaves = house.eaves,
                 .ridge = house.ridge},
                house.roof);

    mesh.startObject();
    auto isLeft = fieldsRandom(house.seed, 8, 13) < 0.5f;
    addChimney(mesh,
               plot.movedBy(house.depth * 0.72f, half * (isLeft ? 0.3f : -0.3f)),
               house.eaves,
               house.ridge + 0.75f);
}

void addTownRow(TownMesh& mesh, const TownPlot& plot, const TownRow& row)
{
    // To the left of the way the row goes is into its houses.
    auto shares = Vector<float> {};
    auto whole = 0.f;

    for (auto index = 0; index < row.count; ++index)
    {
        shares.add(0.85f + 0.3f * fieldsRandom(index, row.seed, 41));
        whole += shares.back();
    }

    auto start = 0.f;
    auto gable = (int) (fieldsRandom(row.seed, 1, 43) * 3.f);

    for (auto index = 0; index < row.count; ++index)
    {
        auto random = [&](int salt) { return fieldsRandom(index, row.seed, salt); };
        auto house = TownHouse {};
        house.width = row.length * shares[index] / whole;
        house.depth = row.depth;
        house.seed = row.seed * 16 + index;

        // No two alike side by side.
        gable = (gable + 1 + (random(47) < 0.4f ? 1 : 0)) % 3;
        house.gable = (TownGable) gable;
        house.eaves = random(53) < 0.3f ? 4.9f : 5.3f + 0.7f * random(59);
        house.ridge = house.eaves + house.width * (0.5f + 0.1f * random(61));
        house.walls = random(67) < 0.35f ? TownInks::brick : TownInks::plaster;
        house.roof = random(73) < 0.4f ? TownInks::slate : TownInks::tiles;

        // The row's left is ahead for a house, whose own left is then toward the
        // row's start.
        house.isOpenLeft = index == 0;
        house.isOpenRight = index == row.count - 1;
        auto middle = plot.movedBy(start + house.width * 0.5f, 0.f);
        addTownHouse(mesh, middle.turnedBy(90.f), house);
        start += house.width;
    }
}

void addTownFarm(TownMesh& mesh, const TownPlot& plot, const TownFarm& farm)
{
    const auto& half = farm.half;
    mesh.startObject();
    addBody(mesh, plot, -half.x, half.x, half.y, farm.eaves, farm.walls);

    for (auto end: {-1.f, 1.f})
    {
        addPeak(mesh,
                plot,
                half.x * end,
                half.y,
                farm.eaves,
                farm.ridge,
                end,
                farm.walls);

        auto wall = wallAt(plot,
                           {half.x * end, -half.y},
                           {half.x * end, half.y},
                           plot.direction(end, 0.f));

        if (farm.isBarn)
        {
            mesh.addPanel(wall, 0.f, 0.f, {3.2f, 3.1f}, 0.04f, TownInks::frame);

            for (auto leaf: {-1.f, 1.f})
                mesh.addPanel(wall,
                              leaf * 0.72f,
                              0.f,
                              {1.38f, 2.95f},
                              0.07f,
                              TownInks::timber);

            addTownWindow(
                mesh, wall, 0.f, farm.eaves + 1.1f, {0.8f, 0.8f}, end > 0.f);
        }
        else
        {
            for (auto across: {-1.2f, 1.2f})
                addTownWindow(
                    mesh, wall, across * half.y / 3.4f, 0.8f, {0.95f, 1.2f}, true);

            addTownWindow(
                mesh, wall, 0.f, farm.eaves + 0.6f, {0.8f, 0.9f}, end < 0.f);
        }
    }

    for (auto side: {-1.f, 1.f})
    {
        auto wall = wallAt(plot,
                           {-half.x, half.y * side},
                           {half.x, half.y * side},
                           plot.direction(0.f, side));

        if (!farm.isBarn)
        {
            // One may walk close by it.
            addDoor(mesh, wall, 0.f, (int) side + 5, 0.3f);

            for (auto across: {-0.66f, -0.33f, 0.33f, 0.66f})
                addTownWindow(mesh,
                              wall,
                              across * half.x,
                              0.8f,
                              {0.9f, 1.1f},
                              across * side > 0.f);
        }
        else
            for (auto across: {-0.6f, 0.f, 0.6f})
                addTownWindow(
                    mesh, wall, across * half.x, 1.1f, {0.8f, 0.6f}, across == 0.f);
    }

    mesh.startObject();
    addTownRoof(mesh,
                plot,
                {.from = -half.x,
                 .to = half.x,
                 .half = half.y,
                 .eaves = farm.eaves,
                 .ridge = farm.ridge,
                 .overhang = 0.25f},
                farm.roof);

    if (!farm.isBarn)
    {
        mesh.startObject();
        addChimney(mesh,
                   plot.movedBy(half.x * 0.6f, 0.f),
                   farm.ridge - 0.8f,
                   farm.ridge + 0.9f);
    }
}
} // namespace MissingFigure
