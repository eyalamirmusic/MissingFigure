#include "TownLandmarks.h"

#include <cmath>
#include <iterator>

namespace MissingFigure
{
namespace
{
constexpr auto footing = -0.4f;

class ChurchBuilder
{
public:
    ChurchBuilder(TownMesh& meshToFill,
                  const TownPlot& plotToUse,
                  const TownChurch& churchToBuild)
        : mesh(meshToFill)
        , plot(plotToUse)
        , church(churchToBuild)
        , naveEnd(churchToBuild.length - 4.7f)
    {
    }

    void addAll()
    {
        addAisles();
        addNave();
        addApse();
        addTower();
        addSpire();
    }

private:
    static constexpr auto naveHalf = 2.7f;
    static constexpr auto aisleEaves = 3.9f;
    static constexpr auto aisleTop = 5.6f;
    static constexpr auto naveEaves = 7.1f;
    static constexpr auto naveRidge = 10.4f;
    static constexpr auto apseEaves = 6.5f;
    static constexpr auto towerTop = 11.6f;

    TownWallFace
        wall(const Vec2& from, const Vec2& to, float ahead, float aside) const
    {
        return TownWallFace::between(plot.at(from.x, from.y, 0.f),
                                     plot.at(to.x, to.y, 0.f),
                                     plot.direction(ahead, aside));
    }

    // A pointed window in its stone, with a mullion up the middle.
    void addLancet(const TownWallFace& face,
                   float across,
                   float up,
                   const Vec2& size,
                   const TownInk& pane = TownInks::litPane)
    {
        auto frame = size + Vec2 {0.3f, 0.32f};
        mesh.addPanel(
            face, across, up - 0.14f, frame, 0.04f, TownInks::frame, true);
        mesh.addPanel(face, across, up, size, 0.07f, pane, true);
        mesh.addPanel(face,
                      across,
                      up,
                      {0.08f, size.y - 0.12f},
                      0.09f,
                      TownInks::frame);
    }

    // Leans on a wall at `ahead`, `aside`, which looks toward `outward`.
    void addButtress(const Vec3& foot, const Vec3& outward, float top)
    {
        auto across = normalize(cross(outward, {0.f, 1.f, 0.f})) * 0.3f;
        auto profile = Vector<Vec3> {foot + Vec3 {0.f, footing, 0.f},
                                     foot + outward * 0.95f
                                         + Vec3 {0.f, footing, 0.f},
                                     foot + outward * 0.8f
                                         + Vec3 {0.f, top * 0.72f, 0.f},
                                     foot + Vec3 {0.f, top, 0.f}};

        for (auto& point: profile)
            point -= across;

        mesh.addSlab(profile, across * 2.f, TownInks::plaster);
    }

    void addAisles()
    {
        constexpr auto half = TownChurch::aisleHalf;
        constexpr auto bays = 5;
        auto start = TownChurch::towerHalf - 0.5f;
        auto pitch = (naveEnd - start) / (float) bays;

        for (auto side: {-1.f, 1.f})
        {
            mesh.startObject();

            // Open to the nave, and under a roof that leans on it.
            auto section = Vector<Vec3> {plot.at(start, half * side, footing),
                                         plot.at(start, half * side, aisleEaves),
                                         plot.at(start, naveHalf * side, aisleTop),
                                         plot.at(start, naveHalf * side, footing)};
            mesh.addSlab(
                section, plot.direction(naveEnd - start, 0.f), TownInks::plaster);

            auto face = wall(
                {start, half * side}, {naveEnd, half * side}, 0.f, side);
            auto endFace = wall({naveEnd, half * side},
                                {naveEnd, naveHalf * side},
                                1.f,
                                0.f);
            addLancet(endFace, 0.f, 1.2f, {0.7f, 1.9f});

            for (auto bay = 0; bay < bays; ++bay)
            {
                auto across = ((float) bay - (float) (bays - 1) * 0.5f) * pitch;
                auto isDoor = bay == 1 && side > 0.f;
                addLancet(face,
                          across,
                          isDoor ? 0.f : 1.1f,
                          isDoor ? Vec2 {1.3f, 2.7f} : Vec2 {1.05f, 2.2f},
                          isDoor ? TownInks::timber : TownInks::litPane);
            }

            for (auto pier = 0; pier <= bays; ++pier)
                addButtress(plot.at(start + 0.35f
                                        + (naveEnd - start - 0.7f) * (float) pier
                                              / (float) bays,
                                    half * side,
                                    0.f),
                            plot.direction(0.f, side),
                            aisleEaves - 0.3f);

            mesh.startObject();
            constexpr auto over = 0.25f;
            constexpr auto fall = (aisleTop - aisleEaves) / (half - naveHalf);
            mesh.addSlab({plot.at(start, naveHalf * side, aisleTop),
                          plot.at(naveEnd + over, naveHalf * side, aisleTop),
                          plot.at(naveEnd + over,
                                  (half + over) * side,
                                  aisleEaves - over * fall),
                          plot.at(start,
                                  (half + over) * side,
                                  aisleEaves - over * fall)},
                         {0.f, 0.15f, 0.f},
                         TownInks::slate);
        }
    }

    void addNave()
    {
        mesh.startObject();
        auto start = TownChurch::towerHalf - 0.5f;
        auto section = Vector<Vec3> {plot.at(start, -naveHalf, footing),
                                     plot.at(start, naveHalf, footing),
                                     plot.at(start, naveHalf, naveEaves),
                                     plot.at(start, 0.f, naveRidge),
                                     plot.at(start, -naveHalf, naveEaves)};
        mesh.addSlab(
            section, plot.direction(naveEnd - start, 0.f), TownInks::plaster);

        constexpr auto bays = 5;
        auto pitch = (naveEnd - start) / (float) bays;

        for (auto side: {-1.f, 1.f})
            for (auto bay = 0; bay < bays; ++bay)
                mesh.addPanel(wall({start, naveHalf * side},
                                   {naveEnd, naveHalf * side},
                                   0.f,
                                   side),
                              ((float) bay - (float) (bays - 1) * 0.5f) * pitch,
                              5.95f,
                              {0.95f, 0.95f},
                              0.05f,
                              TownInks::litPane,
                              true);

        mesh.startObject();
        constexpr auto over = 0.3f;
        constexpr auto fall = (naveRidge - naveEaves) / naveHalf;

        for (auto side: {-1.f, 1.f})
        {
            auto edge = (naveHalf + over) * side;
            auto eaves = naveEaves - over * fall;
            mesh.addSlab({plot.at(start, edge, eaves),
                          plot.at(naveEnd, edge, eaves),
                          plot.at(naveEnd, 0.f, naveRidge),
                          plot.at(start, 0.f, naveRidge)},
                         {0.f, 0.16f, 0.f},
                         TownInks::tiles);
        }
    }

    // Three sides of it show two windows each way about the corner that looks at us.
    void addApse()
    {
        mesh.startObject();
        const Vec2 plan[] = {{naveEnd - 0.3f, -naveHalf},
                             {naveEnd + 2.6f, -naveHalf * 0.86f},
                             {church.length, 0.f},
                             {naveEnd + 2.6f, naveHalf * 0.86f},
                             {naveEnd - 0.3f, naveHalf}};
        auto low = Vector<Vec3> {};
        auto high = Vector<Vec3> {};
        auto eaves = Vector<Vec3> {};
        auto middle = Vec2 {naveEnd, 0.f};

        for (const auto& corner: plan)
        {
            low.add(plot.at(corner.x, corner.y, footing));
            high.add(plot.at(corner.x, corner.y, apseEaves));

            auto over = middle + (corner - middle) * 1.09f;
            eaves.add(plot.at(over.x, over.y, apseEaves - 0.15f));
        }

        mesh.addWalls(low, high, TownInks::plaster);

        for (auto side = 0; side + 1 < (int) std::size(plan); ++side)
        {
            auto centre = (plan[side] + plan[side + 1]) * 0.5f - middle;
            auto face = wall(plan[side], plan[side + 1], centre.x, centre.y);
            addLancet(face, 0.f, 1.4f, {1.15f, 4.2f});
        }

        for (auto corner: {1, 3})
        {
            auto outward = normalize(plan[corner] - middle);
            addButtress(plot.at(plan[corner].x, plan[corner].y, 0.f),
                        plot.direction(outward.x, outward.y),
                        apseEaves - 0.8f);
        }

        mesh.startObject();
        auto peak = plot.at(naveEnd - 0.3f, 0.f, naveRidge - 0.1f);

        for (auto side = 0; side + 1 < eaves.size(); ++side)
        {
            auto next = side + 1;
            auto outward = (eaves[side] + eaves[next]) * 0.5f
                           - plot.at(naveEnd - 0.3f, 0.f, 0.f);
            mesh.addFace(
                {eaves[side], eaves[next], peak}, outward, TownInks::tiles);
            mesh.addFace({eaves[side], eaves[next], high[next], high[side]},
                         {0.f, -1.f, 0.f},
                         TownInks::tiles);
        }
    }

    void addTower()
    {
        constexpr auto half = TownChurch::towerHalf;
        mesh.startObject();
        mesh.addBox(plot,
                    {-half, -half, footing},
                    {half, half, towerTop},
                    TownInks::plaster);

        for (auto ahead: {-1.f, 1.f})
            for (auto aside: {-1.f, 1.f})
                mesh.addBox(plot.movedBy(half * ahead, half * aside),
                            {-0.35f, -0.35f, footing},
                            {0.35f, 0.35f, 7.7f},
                            TownInks::plaster);

        const Vec2 ways[] = {{-1.f, 0.f}, {1.f, 0.f}, {0.f, -1.f}, {0.f, 1.f}};

        for (const auto& way: ways)
        {
            auto aside = Vec2 {way.y, way.x};
            auto face = wall(
                (way - aside) * half, (way + aside) * half, way.x, way.y);

            addLancet(face, -0.75f, 8.5f, {0.8f, 2.4f}, TownInks::darkPane);
            addLancet(face, 0.75f, 8.5f, {0.8f, 2.4f}, TownInks::darkPane);

            // The clock is always lit.
            auto dial = [&](float radius, float out, const TownInk& ink)
            {
                auto rim = Vector<Vec3> {};

                for (auto corner = 0; corner < 12; ++corner)
                {
                    auto angle = twoPi * (float) corner / 12.f;
                    rim.add(face.at(std::cos(angle) * radius,
                                    6.4f + std::sin(angle) * radius,
                                    out));
                }

                mesh.addFace(rim, face.outward, ink);
            };

            if (way.x <= 0.f)
            {
                dial(1.05f, 0.05f, TownInks::frame);
                dial(0.9f, 0.08f, TownInks::lamp);
                mesh.addPanel(
                    face, 0.f, 6.4f, {0.1f, 0.75f}, 0.11f, TownInks::frame);
                mesh.addPanel(
                    face, 0.25f, 6.35f, {0.5f, 0.1f}, 0.11f, TownInks::frame);
            }

            addLancet(face, 0.f, 3.f, {0.8f, 1.9f}, TownInks::litPane);
        }

        auto porch =
            wall({-half, -half}, {-half, half}, -1.f, 0.f);
        addLancet(porch, 0.f, 0.f, {1.7f, 2.75f}, TownInks::timber);

        for (auto height: {4.95f, 7.7f, towerTop})
        {
            constexpr auto out = half + 0.18f;
            mesh.addBox(plot,
                        {-out, -out, height},
                        {out, out, height + 0.22f},
                        TownInks::coping);
        }
    }

    void addSpire()
    {
        mesh.startObject();
        auto foot = plot.at(0.f, 0.f, 0.f);
        auto bottom = towerTop + 0.2f;
        mesh.addRound(foot,
                      {{TownChurch::towerHalf * 0.98f, bottom},
                       {1.72f, bottom + 1.7f},
                       {0.02f, church.spireHeight}},
                      8,
                      TownInks::slate,
                      false);

        mesh.startObject();

        for (auto ahead: {-1.f, 1.f})
            for (auto aside: {-1.f, 1.f})
            {
                constexpr auto reach = TownChurch::towerHalf - 0.35f;
                mesh.addRound(plot.at(reach * ahead, reach * aside, 0.f),
                              {{0.4f, bottom},
                               {0.4f, bottom + 0.9f},
                               {0.02f, bottom + 2.4f}},
                              4,
                              TownInks::coping,
                              false);
            }
    }

    TownMesh& mesh;
    TownPlot plot;
    TownChurch church;
    float naveEnd;
};
} // namespace

void addTownChurch(TownMesh& mesh, const TownPlot& plot, const TownChurch& church)
{
    ChurchBuilder {mesh, plot, church}.addAll();
}
} // namespace MissingFigure
