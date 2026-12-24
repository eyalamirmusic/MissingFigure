#include "TownLandmarks.h"

#include <cmath>

namespace MissingFigure
{
namespace
{
// Of a bluff river vessel: how far along from the stern, how wide as a share of the
// widest, and how high its side stands over the middle's.
struct HullStation
{
    float along;
    float width;
    float sheer;
};

constexpr HullStation stations[] = {{0.f, 0.42f, 0.4f},
                                    {0.05f, 0.7f, 0.33f},
                                    {0.16f, 0.94f, 0.18f},
                                    {0.35f, 1.f, 0.03f},
                                    {0.65f, 1.f, 0.05f},
                                    {0.84f, 0.94f, 0.26f},
                                    {0.95f, 0.66f, 0.46f},
                                    {1.f, 0.2f, 0.58f}};

class BoatBuilder
{
public:
    BoatBuilder(TownMesh& meshToFill,
                const TownPlot& plotToUse,
                const TownBoat& boatToBuild)
        : mesh(meshToFill)
        , plot(plotToUse.movedBy(-boatToBuild.length * 0.5f, 0.f))
        , boat(boatToBuild)
        , half(boatToBuild.length * 0.155f)
        , freeboard(boatToBuild.kind == TownBoatKind::Barge ? 0.6f : 0.8f)
    {
    }

    void addAll()
    {
        addHull();

        if (boat.kind == TownBoatKind::Tug)
            addTugHouse();
        else
            addRig();
    }

private:
    static constexpr auto bulwark = 0.3f;

    Vec3 rail(const HullStation& station, float side, float inside) const
    {
        return plot.at(station.along * boat.length,
                       (half * station.width - inside) * side,
                       freeboard + station.sheer);
    }

    // Its side, a pale strake along the top, the inside of the bulwark and the deck.
    void addHull()
    {
        mesh.startObject();
        constexpr auto up = Vec3 {0.f, 1.f, 0.f};
        constexpr auto count = (int) std::size(stations);

        for (auto index = 0; index + 1 < count; ++index)
        {
            const auto& from = stations[index];
            const auto& to = stations[index + 1];

            for (auto side: {-1.f, 1.f})
            {
                auto outward = plot.direction(0.f, side);
                auto a = rail(from, side, 0.f);
                auto b = rail(to, side, 0.f);
                auto lowA = rail(from, side, half * from.width * 0.2f);
                auto lowB = rail(to, side, half * to.width * 0.2f);
                lowA.y = lowB.y = plot.ground - 0.5f;

                mesh.addFace({lowA, lowB, b - up * 0.22f, a - up * 0.22f},
                             outward,
                             TownInks::tarred);
                mesh.addFace({a - up * 0.22f, b - up * 0.22f, b, a},
                             outward,
                             TownInks::coping);

                auto inA = rail(from, side, 0.1f);
                auto inB = rail(to, side, 0.1f);
                mesh.addFace({a, b, inB, inA}, up, TownInks::coping);
                mesh.addFace({inA, inB, inB - up * bulwark, inA - up * bulwark},
                             outward * -1.f,
                             TownInks::tarred);
            }

            mesh.addFace({rail(from, -1.f, 0.1f) - up * bulwark,
                          rail(to, -1.f, 0.1f) - up * bulwark,
                          rail(to, 1.f, 0.1f) - up * bulwark,
                          rail(from, 1.f, 0.1f) - up * bulwark},
                         up,
                         TownInks::paving);
        }

        for (auto end: {0, count - 1})
        {
            auto left = rail(stations[end], 1.f, 0.f);
            auto right = rail(stations[end], -1.f, 0.f);
            auto lowLeft = rail(stations[end], 1.f, half * 0.1f);
            auto lowRight = rail(stations[end], -1.f, half * 0.1f);
            lowLeft.y = lowRight.y = plot.ground - 0.5f;
            mesh.addFace({left, right, lowRight, lowLeft},
                         plot.direction(end == 0 ? -1.f : 1.f, 0.f),
                         TownInks::tarred);
        }

        // The rudder.
        mesh.addBox(plot,
                    {-0.7f, -0.06f, -0.5f},
                    {0.05f, 0.06f, freeboard + 0.55f},
                    TownInks::timber);
    }

    void addCabin(float from, float to, float width, float top)
    {
        auto deck = freeboard - bulwark;
        mesh.startObject();
        mesh.addBox(plot,
                    {from * boat.length, -half * width, deck},
                    {to * boat.length, half * width, top},
                    TownInks::plaster);
        mesh.addBox(plot,
                    {from * boat.length - 0.12f, -half * width - 0.12f, top},
                    {to * boat.length + 0.12f, half * width + 0.12f, top + 0.12f},
                    TownInks::coping);
    }

    void addPorts(float from, float to, float width, float up)
    {
        for (auto side: {-1.f, 1.f})
        {
            auto face = TownWallFace::between(
                plot.at(from * boat.length, half * width * side, 0.f),
                plot.at(to * boat.length, half * width * side, 0.f),
                plot.direction(0.f, side));
            auto reach = (to - from) * boat.length;

            for (auto across: {-0.25f, 0.25f})
                mesh.addPanel(face,
                              across * reach,
                              up,
                              {0.4f, 0.35f},
                              0.05f,
                              TownInks::litPane);
        }
    }

    // A lantern big enough to be seen from where the print is, though the train is
    // far out on the river.
    void addLamp(const Vec3& place)
    {
        auto size = boat.kind == TownBoatKind::Moored ? 0.3f : 0.62f;
        mesh.addRound(place,
                      {{size * 0.25f, 0.f},
                       {size, size * 0.5f},
                       {size, size * 1.7f},
                       {size * 0.25f, size * 2.2f}},
                      6,
                      TownInks::lamp,
                      false);
    }

    void addRig()
    {
        auto isMoored = boat.kind == TownBoatKind::Moored;
        addCabin(0.12f, 0.3f, 0.6f, freeboard + 0.75f);
        addPorts(0.12f, 0.3f, 0.6f, freeboard + 0.25f);

        // The hatches over the hold.
        mesh.addBox(plot,
                    {boat.length * 0.36f, -half * 0.62f, freeboard - bulwark},
                    {boat.length * 0.58f, half * 0.62f, freeboard + 0.3f},
                    TownInks::brick);

        mesh.startObject();
        auto mastAt = boat.length * 0.64f;
        auto top = boat.length * (isMoored ? 0.92f : 0.62f);
        auto masthead = plot.at(mastAt, 0.f, top);
        mesh.addBeam(plot.at(mastAt, 0.f, 0.f), masthead, 0.2f, TownInks::timber);
        mesh.addBeam(plot.at(boat.length * 0.98f, 0.f, freeboard + 0.5f),
                     masthead - Vec3 {0.f, 0.3f, 0.f},
                     0.06f,
                     TownInks::timber);

        for (auto side: {-1.f, 1.f})
            mesh.addBeam(plot.at(mastAt - 0.6f, half * side * 0.96f, freeboard),
                         masthead - Vec3 {0.f, 0.3f, 0.f},
                         0.06f,
                         TownInks::timber);

        addLamp(masthead);

        if (isMoored)
        {
            mesh.startObject();
            auto gooseneck = plot.at(mastAt - 0.2f, 0.f, freeboard + 1.35f);
            auto end = plot.at(boat.length * 0.08f, 0.f, freeboard + 1.75f);
            mesh.addBeam(gooseneck, end, 0.14f, TownInks::timber);
            auto lift = Vec3 {0.f, 0.27f, 0.f};
            mesh.addBeam(gooseneck + lift,
                         gooseneck + (end - gooseneck) * 0.92f + lift,
                         0.38f,
                         TownInks::canvas);
        }

        // Leeboards, folded up along the sides.
        for (auto side: {-1.f, 1.f})
        {
            auto aside = (half + 0.03f) * side;
            auto ahead = boat.length * 0.6f;
            mesh.addSlab({plot.at(ahead, aside, freeboard - 0.05f),
                          plot.at(ahead - 0.5f, aside, freeboard - 0.02f),
                          plot.at(ahead - 2.4f, aside, freeboard - 0.35f),
                          plot.at(ahead - 2.2f, aside, freeboard - 0.72f),
                          plot.at(ahead - 0.2f, aside, freeboard - 0.4f)},
                         plot.direction(0.f, 0.09f * side),
                         TownInks::frame);
        }
    }

    void addTugHouse()
    {
        addCabin(0.4f, 0.7f, 0.62f, freeboard + 1.f);
        addPorts(0.4f, 0.7f, 0.62f, freeboard + 0.4f);
        addCabin(0.56f, 0.7f, 0.5f, freeboard + 2.5f);
        addPorts(0.56f, 0.7f, 0.5f, freeboard + 1.75f);

        mesh.startObject();
        mesh.addRound(plot.at(boat.length * 0.47f, 0.f, 0.f),
                      {{0.42f, freeboard + 0.9f},
                       {0.42f, freeboard + 3.6f},
                       {0.5f, freeboard + 3.65f},
                       {0.5f, freeboard + 3.95f}},
                      10,
                      TownInks::timber,
                      false);

        auto mast = plot.at(boat.length * 0.74f, 0.f, 0.f);
        auto masthead = mast + Vec3 {0.f, freeboard + 4.2f, 0.f};
        mesh.addBeam(mast, masthead, 0.14f, TownInks::timber);
        addLamp(masthead);
    }

    TownMesh& mesh;
    TownPlot plot;
    TownBoat boat;
    float half;
    float freeboard;
};
} // namespace

void addTownBoat(TownMesh& mesh, const TownPlot& plot, const TownBoat& boat)
{
    BoatBuilder {mesh, plot, boat}.addAll();
}

void addTownTree(TownMesh& mesh, const Vec3& foot, const TownTree& tree)
{
    mesh.startObject();
    auto girth = tree.height * (tree.isPoplar ? 0.02f : 0.03f);
    auto fork = tree.height * (tree.isPoplar ? 0.14f : 0.32f);
    mesh.addRound(
        foot,
        {{girth * 1.5f, -0.4f}, {girth, fork * 0.4f}, {girth, fork * 1.4f}},
        6,
        TownInks::bark);

    auto addLeaves = [&](const Vec3& middle, float low, float high, float widest)
    {
        constexpr auto rings = 7;
        auto outline = Vector<Vec2> {};

        for (auto ring = 0; ring <= rings; ++ring)
        {
            auto t = (float) ring / (float) rings;

            // A poplar is full near the ground and pointed; others are round.
            auto swell = std::sin(pi * std::pow(t, tree.isPoplar ? 0.62f : 0.9f));
            auto radius = widest * std::pow(std::max(swell, 0.f), 0.7f);
            outline.add({std::max(radius, 0.03f), std::lerp(low, high, t)});
        }

        mesh.addRound(middle, outline, 11, TownInks::leaves, true, 0.13f);
    };

    mesh.startObject();

    if (tree.isPoplar)
    {
        addLeaves(foot, fork, tree.height, tree.height * 0.115f);
        return;
    }

    // Boughs all around a taller middle.
    constexpr auto boughs = 5;
    addLeaves(foot, fork * 1.15f, tree.height, tree.height * 0.24f);

    for (auto bough = 0; bough < boughs; ++bough)
    {
        auto random = [&](int salt)
        { return fieldsRandom(bough, (int) std::floor(foot.x * 3.f), salt); };

        mesh.startObject();
        auto angle = twoPi * ((float) bough + 0.5f * random(1)) / (float) boughs;
        auto out = tree.height * (0.17f + 0.04f * random(2));
        auto low = std::lerp(fork, tree.height * 0.5f, random(3));
        addLeaves(foot + Vec3 {std::cos(angle) * out, 0.f, std::sin(angle) * out},
                  low,
                  low + tree.height * 0.36f,
                  tree.height * (0.15f + 0.03f * random(4)));
    }
}
} // namespace MissingFigure
