#include "TownLandmarks.h"

#include <cmath>

namespace MissingFigure
{
namespace
{
constexpr auto bodySides = 16;
constexpr auto stageHeight = 2.4f;
constexpr auto stageReach = 1.35f;

class MillBuilder
{
public:
    MillBuilder(TownMesh& meshToFill,
                const TownPlot& plotToUse,
                const TownMill& millToBuild)
        : mesh(meshToFill)
        , plot(plotToUse)
        , mill(millToBuild)
        , shoulder(millToBuild.height * 0.77f)
        , neck(millToBuild.radius * 0.64f)
    {
    }

    void addAll()
    {
        addBody();
        addStage();
        addCap();
        addSails();
    }

private:
    float radiusAt(float up) const
    {
        return std::lerp(mill.radius, neck, up / shoulder);
    }

    Vec3 around(float degrees, float radius, float up) const
    {
        auto angle = radians(degrees);
        return plot.at(std::cos(angle) * radius, std::sin(angle) * radius, up);
    }

    void addBody()
    {
        mesh.startObject();
        mesh.addRound(plot.at(0.f, 0.f, 0.f),
                      {{radiusAt(-0.4f), -0.4f},
                       {radiusAt(shoulder * 0.5f), shoulder * 0.5f},
                       {neck, shoulder}},
                      bodySides,
                      TownInks::plaster);

        for (auto degrees: {20.f, 110.f, 200.f, 290.f})
        {
            auto isDoor = degrees == 20.f;

            if (isDoor)
                addOpening(degrees, 0.05f, {1.1f, 2.1f}, TownInks::timber);
            else
                addOpening(degrees, 0.8f, {0.75f, 1.f}, TownInks::litPane);

            addOpening(degrees,
                       stageHeight + 0.4f,
                       isDoor ? Vec2 {0.9f, 1.8f} : Vec2 {0.7f, 1.f},
                       isDoor ? TownInks::timber : TownInks::litPane);
            addOpening(degrees, 6.1f, {0.6f, 0.8f}, TownInks::litPane);
        }
    }

    // Stands out from the round of the wall, like a dormer's cheek.
    void addOpening(float degrees, float up, const Vec2& size, const TownInk& ink)
    {
        auto way = radians(degrees);
        auto outward = plot.direction(std::cos(way), std::sin(way));
        auto across = cross({0.f, 1.f, 0.f}, outward);
        auto foot = plot.at(0.f, 0.f, 0.f);
        auto half = size.x * 0.5f + 0.1f;
        auto front = radiusAt(up) + 0.05f;
        auto corner = [&](float side, float height)
        { return foot + across * (half * side) + Vec3 {0.f, height, 0.f}; };

        mesh.addSlab({corner(-1.f, up - 0.1f),
                      corner(1.f, up - 0.1f),
                      corner(1.f, up + size.y + 0.1f),
                      corner(-1.f, up + size.y + 0.1f)},
                     outward * front,
                     TownInks::frame);

        auto face = TownWallFace {foot + outward * front, across, outward};
        mesh.addPanel(face, 0.f, up, size, 0.03f, ink);

        if (ink == TownInks::litPane)
            mesh.addPanel(face,
                          0.f,
                          up + size.y * 0.5f,
                          {size.x, 0.07f},
                          0.05f,
                          TownInks::frame);
    }

    // The gallery the miller sets the sails from.
    void addStage()
    {
        constexpr auto posts = 16;
        auto outer = radiusAt(stageHeight) + stageReach;
        auto inner = radiusAt(stageHeight) - 0.2f;
        mesh.startObject();

        for (auto post = 0; post < posts; ++post)
        {
            auto from = 360.f * (float) post / (float) posts;
            auto to = 360.f * (float) (post + 1) / (float) posts;

            mesh.addSlab({around(from, inner, stageHeight - 0.14f),
                          around(from, outer, stageHeight - 0.14f),
                          around(to, outer, stageHeight - 0.14f),
                          around(to, inner, stageHeight - 0.14f)},
                         {0.f, 0.14f, 0.f},
                         TownInks::coping);

            auto rail = outer - 0.08f;
            mesh.addBeam(around(from, rail, stageHeight),
                         around(from, rail, stageHeight + 0.9f),
                         0.09f,
                         TownInks::timber);

            for (auto height: {0.45f, 0.9f})
                mesh.addBeam(around(from, rail, stageHeight + height),
                             around(to, rail, stageHeight + height),
                             0.08f,
                             TownInks::timber);

            if (post % 2 == 0)
                mesh.addBeam(around(from, radiusAt(0.9f) - 0.1f, 0.9f),
                             around(from, outer - 0.2f, stageHeight - 0.1f),
                             0.16f,
                             TownInks::timber);
        }
    }

    void addCap()
    {
        mesh.startObject();
        auto rise = mill.height - shoulder;
        mesh.addRound(plot.at(0.f, 0.f, 0.f),
                      {{neck * 1.02f, shoulder - 0.15f},
                       {neck * 1.16f, shoulder - 0.05f},
                       {neck * 1.12f, shoulder + rise * 0.35f},
                       {neck * 0.86f, shoulder + rise * 0.68f},
                       {neck * 0.42f, shoulder + rise * 0.93f},
                       {neck * 0.05f, mill.height}},
                      bodySides,
                      TownInks::thatch);

        // From the back of the cap down to the stage.
        mesh.startObject();
        auto tail = plot.at(-radiusAt(stageHeight) - stageReach + 0.35f,
                            0.f,
                            stageHeight + 0.1f);

        for (auto side: {-1.f, 1.f})
            mesh.addBeam(plot.at(-neck * 0.7f, neck * 0.7f * side, shoulder + 0.7f),
                         tail,
                         0.16f,
                         TownInks::timber);
    }

    void addSails()
    {
        mesh.startObject();
        auto height = shoulder + 0.8f;
        auto ahead = neck + 1.35f;
        auto hub = plot.at(ahead, 0.f, height);
        mesh.addBeam(plot.at(0.f, 0.f, height),
                     plot.at(ahead + 0.3f, 0.f, height),
                     0.45f,
                     TownInks::timber);

        constexpr auto reach = 5.9f;
        constexpr auto bars = 10;

        for (auto blade = 0; blade < 4; ++blade)
        {
            auto angle = radians(33.f) + halfPi * (float) blade;
            auto along = plot.direction(0.f, std::cos(angle))
                         + Vec3 {0.f, std::sin(angle), 0.f};
            auto across = plot.direction(0.f, -std::sin(angle))
                          + Vec3 {0.f, std::cos(angle), 0.f};
            auto at = [&](float out, float aside)
            { return hub + along * out + across * aside; };

            mesh.addBeam(hub, at(reach, 0.f), 0.24f, TownInks::timber);
            mesh.addBeam(at(1.1f, 1.25f), at(reach, 1.25f), 0.1f, TownInks::timber);
            mesh.addBeam(
                at(1.1f, 0.65f), at(reach, 0.65f), 0.07f, TownInks::timber);

            for (auto bar = 0; bar <= bars; ++bar)
            {
                auto out = std::lerp(1.1f, reach - 0.05f, (float) bar / bars);
                mesh.addBeam(
                    at(out, -0.3f), at(out, 1.25f), 0.09f, TownInks::timber);
            }
        }
    }

    TownMesh& mesh;
    TownPlot plot;
    TownMill mill;
    float shoulder;
    float neck;
};
} // namespace

void addTownMill(TownMesh& mesh, const TownPlot& plot, const TownMill& mill)
{
    MillBuilder {mesh, plot, mill}.addAll();
}
} // namespace MissingFigure
