#include "CourtParts.h"

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
namespace
{
constexpr auto cornerWallFace = 5.f;
constexpr auto centreWallTone = 0.96f;
constexpr auto cornerWallTone = 0.76f;

// The round vault over the left flight. Its axis runs back toward the garden.
constexpr auto vaultCentre = Vec2 {-0.8f, 12.08f};
constexpr auto vaultRadius = 5.8f;
constexpr auto vaultLeft = -8.f;
constexpr auto vaultLip = 5.9f;
constexpr auto vaultTop = 18.f;

// From the foot at the corner to the crown, then level: whoever climbs the flight
// needs the height, so the left haunch stands only behind them.
void addStairArch(Outline& outline)
{
    outline.add({cornerWallFace, 13.f});
    addArc(outline, vaultCentre, {vaultRadius, vaultRadius}, 12.f, 90.f, 24);
    outline.add({vaultLeft, 17.9f});
}

// The vault's left haunch, and the dark wall that closes it round the garden's arch.
void addTreeVault(CourtBuilder& builder)
{
    constexpr auto tone = 0.3f;

    auto barrel = Outline {{vaultLip, 13.f}};
    addStairArch(barrel);
    barrel.add({{vaultLeft, vaultTop}, {vaultLip, vaultTop}});

    builder.beginElement("tree vault");
    builder.addExtrusion(CourtAxis::Z,
                         courtBackWall - 0.3f,
                         -0.9f,
                         barrel,
                         {.all = tone, .right = 0.5f});

    // Inside the barrel above, and along the middle of the flight below.
    constexpr auto top = vaultTop - 0.05f;
    auto onFlight = [](float x) { return Vec2 {x, 3.9f - x}; };

    auto left = vaultLeft + 0.1f;
    auto foot = vaultCentre.x - vaultRadius;

    auto haunch = Outline {onFlight(foot), onFlight(left), {left, top}};
    haunch.add({vaultCentre.x, top});
    addArc(haunch, vaultCentre, {vaultRadius, vaultRadius}, 90.f, 180.f, 24);

    builder.addExtrusion(CourtAxis::Z,
                         -6.7f,
                         -4.5f,
                         haunch,
                         {.all = tone, .front = 0.45f});

    builder.beginElement("tree vault end");
    builder.addExtrusion(CourtAxis::Z,
                         courtBackWall - 0.15f,
                         -6.62f,
                         {onFlight(-2.f),
                          onFlight(left),
                          {left, top},
                          {10.f, top},
                          {10.f, 5.9f}},
                         {.all = 0.25f, .down = 0.3f, .front = 0.3f},
                         {treeArchOpening(0.12f)});
}

// The pale wall over the left flight, its torn edge a stair seen from the side.
void addCentreWall(CourtBuilder& builder)
{
    auto tones = FaceTones {
        .all = 0.7f, .left = 0.9f, .down = 0.3f, .front = centreWallTone};

    // The part the vault cuts, its curve dark all the way down.
    auto lower = Outline {};
    addStairArch(lower);
    lower.add({{vaultLeft, readerFloor}, {cornerWallFace, readerFloor}});

    auto lowerTones = tones;
    lowerTones.left = 0.25f;
    lowerTones.down = 0.25f;
    builder.addExtrusion(CourtAxis::Z, -0.9f, 0.f, lower, lowerTones);

    auto outline =
        Outline {{cornerWallFace, readerFloor}, {-1.85f, readerFloor}};

    for (auto step = 4; step >= 0; --step)
    {
        auto x = -3.55f + 0.34f * (float) step;
        outline.add({x + 0.34f, 27.1f - 1.1f * (float) step});
        outline.add({x, 27.1f - 1.1f * (float) step});
    }

    outline.add({-3.55f, 28.2f});
    outline.add({-3.3f, 28.2f});
    outline.add({-3.3f, 36.2f});
    outline.add({5.f, 36.2f});

    builder.addExtrusion(CourtAxis::Z, -0.9f, 0.f, outline, tones);
}

// The two walls meet in a corner only high up; lower down one bends into the other.
void addCornerBend(CourtBuilder& builder)
{
    constexpr auto arcSteps = 8;

    struct Level
    {
        float y = 0.f;
        float radius = 1.f;

        // Beside the recess, which the print's wall darkens toward.
        float tone = cornerWallTone;
    };

    auto rings = Vector<LoftRing> {};

    // The radii stay inside the stair arch at the foot.
    for (const auto& [y, radius, tone]: Vector<Level> {{13.9f, 0.1f, 0.3f},
                                                       {14.9f, 0.6f, 0.3f},
                                                       {15.75f, 1.f, 0.3f},
                                                       {17.f, 1.2f, 0.32f},
                                                       {19.5f, 1.2f, 0.45f},
                                                       {21.5f, 0.9f, 0.6f},
                                                       {22.75f, 0.4f},
                                                       {23.8f, 0.05f}})
    {
        auto& ring = rings.create();

        for (auto step = 0; step <= arcSteps; ++step)
        {
            auto amount = (float) step / arcSteps;
            auto angle = halfPi * amount;
            ring.add({{cornerWallFace - radius + radius * std::sin(angle),
                       y,
                       radius - radius * std::cos(angle)},
                      centreWallTone + (tone - centreWallTone) * amount});
        }

        ring.add({{cornerWallFace + 0.4f, y, radius}, tone});
        ring.add({{cornerWallFace + 0.4f, y, -0.4f}, tone});
        ring.add({{cornerWallFace - radius, y, -0.4f}, tone});
    }

    builder.addLoft(rings, {0.f, 0.f, 1.f});
}

// Between the stair and the reader's floor: a vault below, a floor above.
void addReaderFloor(CourtBuilder& builder)
{
    auto outline = Outline {{vaultLeft, vaultTop},
                            {vaultLeft, readerFloor},
                            {10.2f, readerFloor},
                            {10.2f, 16.9f},
                            {vaultLip, 16.9f},
                            {vaultLip, vaultTop}};

    builder.beginElement("reader's floor");
    builder.addExtrusion(CourtAxis::Z,
                         courtBackWall - 0.3f,
                         -0.9f,
                         outline,
                         {.all = 0.5f, .down = 0.2f, .up = 0.8f});

    addTreeVault(builder);

    builder.beginElement("reader's ledge");
    builder.addBox({-8.6f, 17.8f, 0.f},
                   {-3.6f, readerFloor, 2.3f},
                   {.all = 0.86f, .down = 0.4f});

    builder.beginElement("reader's seat");
    builder.addBox({-5.6f, readerFloor, 0.3f}, {-3.9f, 20.4f, 1.9f}, {.all = 0.8f});
}

// Where the corner wall turns away behind the right flight. Points are (z, y).
struct WallTurn
{
    Vec2 edge;

    // How far short of the edge, along the wall, the turn begins.
    float reach = 1.f;
};

// Away from the wall, for the way from one edge point to another.
Vec2 beyondEdge(const Vector<WallTurn>& turns, int index)
{
    const auto& from = turns[std::max(index - 1, 0)].edge;
    const auto& to = turns[std::min(index + 1, turns.size() - 1)].edge;
    auto along = normalize(to - from);
    return {along.y, -along.x};
}

Vec2 turnStart(const Vector<WallTurn>& turns, int index)
{
    return turns[index].edge - beyondEdge(turns, index) * turns[index].reach;
}

// From the wall's face round to its edge, `depth` behind it, as a shell.
void addWallTurn(CourtBuilder& builder,
                 const Vector<WallTurn>& turns,
                 float depth,
                 float thickness)
{
    constexpr auto steps = 12;

    auto rings = Vector<LoftRing> {};

    for (auto index = 0; index < turns.size(); ++index)
    {
        const auto& turn = turns[index];
        auto beyond = beyondEdge(turns, index);
        auto& ring = rings.create();

        auto pointAt = [&](int step, float behind)
        {
            auto angle = halfPi * (float) step / steps;
            auto across =
                turn.edge
                - beyond * (turn.reach * (1.f - std::sin(angle)) + behind);
            auto x = cornerWallFace + depth * (1.f - std::cos(angle));
            return LoftPoint {{x + behind * 0.6f, across.y, across.x},
                              cornerWallTone};
        };

        for (auto step = 0; step <= steps; ++step)
            ring.add(pointAt(step, 0.f));

        for (auto step = steps; step >= 0; --step)
            ring.add(pointAt(step, thickness));
    }

    builder.addLoft(rings, {-1.f, 0.f, 0.f});
}

// The wall group B walks on, over the right flight.
void addCornerWall(CourtBuilder& builder)
{
    auto jamb = Vector<WallTurn> {{{4.2f, 11.f}, 0.3f}, {{4.2f, 17.3f}, 0.3f}};

    // High enough to walk under on the flight, so it can close the way behind.
    auto vault = Vector<WallTurn> {{{4.2f, 17.3f}, 0.3f},
                                   {{4.9f, 18.5f}, 0.7f},
                                   {{5.9f, 19.6f}, 0.9f},
                                   {{7.2f, 20.7f}, 1.1f},
                                   {{8.6f, 22.f}, 1.6f},
                                   {{10.f, 23.3f}, 2.2f},
                                   {{11.4f, 24.8f}, 2.f},
                                   {{12.8f, 26.3f}, 0.8f},
                                   {{13.2f, 26.9f}, 0.3f}};

    auto outline = Outline {{-0.9f, 6.f},
                            {0.f, 6.f},
                            {0.f, 9.f},
                            {2.75f, 9.f},
                            {2.75f, 10.f},
                            {3.75f, 10.f},
                            {3.75f, 11.f},
                            turnStart(jamb, 0)};

    for (auto index = 0; index < vault.size(); ++index)
        outline.add(turnStart(vault, index));

    outline.add({{11.5f, 27.5f},
                 {9.8f, 28.2f},
                 {8.3f, 28.9f},
                 {7.f, 29.7f},
                 {7.f, 36.2f},
                 {-0.9f, 36.2f}});

    // For group C, whose floor is toward the back wall.
    auto window = exchanged(archOpening(24.75f, 27.75f, 0.5f, 8.2f));
    auto recess = rectangle({1.2f, 11.75f}, {3.8f, 21.5f});

    // One object with the centre wall, so that no line is drawn where they join.
    builder.beginElement("corner wall");
    addCentreWall(builder);
    addCornerBend(builder);
    builder.addExtrusion(CourtAxis::X,
                         cornerWallFace,
                         cornerWallFace + 0.9f,
                         outline,
                         {.all = 0.6f, .left = cornerWallTone, .down = 0.45f},
                         {window, recess});
    addWallTurn(builder, jamb, 0.9f, 0.05f);
    addWallTurn(builder, vault, 5.f, 0.4f);

    builder.beginElement("corner window");
    builder.addExtrusion(CourtAxis::X,
                         5.9f,
                         8.4f,
                         rectangle({-0.4f, 24.1f}, {8.9f, 28.9f}),
                         {.all = 0.3f},
                         {rectangle({0.2f, 24.4f}, {8.6f, 28.1f})});
    builder.addBox({8.4f, 24.1f, -0.4f}, {8.9f, 28.9f, 8.9f}, {.all = 0.3f});
}

// Group B's stair down into the corner wall.
void addRecessStair(CourtBuilder& builder)
{
    auto tones = FaceTones {.all = 0.4f, .left = 0.66f, .down = 0.25f};

    builder.beginElement("recess stair");
    builder.addExtrusion(CourtAxis::Z,
                         1.1f,
                         3.9f,
                         {{5.9f, 9.f},
                          {7.7f, 9.f},
                          {7.7f, 22.3f},
                          {5.9f, 22.3f},
                          {5.9f, 21.5f},
                          {5.55f, 21.5f},
                          {5.55f, 19.1f},
                          {6.1f, 19.1f},
                          {6.1f, 16.7f},
                          {6.65f, 16.7f},
                          {6.65f, 14.3f},
                          {7.2f, 14.3f},
                          {7.2f, 11.75f},
                          {5.9f, 11.75f}},
                         tones);
    builder.addBox({5.9f, 9.f, 0.8f}, {7.7f, 22.3f, 1.2f}, tones);
    builder.addBox({5.9f, 9.f, 3.8f}, {7.7f, 22.3f, 4.2f}, tones);
}

void addBoxBesideTopFlight(CourtBuilder& builder)
{
    builder.beginElement("box");
    builder.addBox({-6.5f, 27.f, courtBackWall - 0.3f},
                   {-3.25f, 36.2f, -0.75f},
                   {.all = 0.46f, .left = 0.62f, .down = 0.05f});
}

// Everything on the far side of the right flight, down to the court.
void addDarkBlock(CourtBuilder& builder)
{
    auto side = Outline {{-8.f, courtFooting},
                         {12.5f, courtFooting},
                         {12.5f, 18.7f},
                         {14.75f, 18.7f},
                         {14.75f, 36.2f},
                         {-8.f, 36.2f}};

    auto tones = FaceTones {
        .all = 0.6f, .left = 0.39f, .down = 0.25f, .up = 0.7f, .front = 0.83f};
    auto inside = tones;
    inside.left = 0.18f;
    inside.front = 0.5f;

    builder.beginElement("dark wall");
    builder.addExtrusion(CourtAxis::X,
                         10.f,
                         10.8f,
                         side,
                         tones,
                         {rectangle({2.75f, 3.f}, {10.f, 5.85f}),
                          bookDoorOpening()});

    constexpr auto behindBookDoor = bookDoorFace + 0.2f;
    builder.addExtrusion(CourtAxis::X,
                         10.8f,
                         behindBookDoor,
                         side,
                         inside,
                         {rectangle({2.2f, 2.2f}, {10.8f, 6.6f}),
                          bookDoorOpening()});
    builder.addExtrusion(CourtAxis::X,
                         behindBookDoor,
                         14.f,
                         side,
                         inside,
                         {rectangle({2.2f, 2.2f}, {10.8f, 6.6f})});
    builder.addExtrusion(CourtAxis::X, 14.f, 17.f, side, inside);
}

// The floor at the head of the right flight; beneath it, the great arch.
void addUpperLanding(CourtBuilder& builder)
{
    builder.beginElement("upper landing");
    builder.addExtrusion(CourtAxis::X,
                         5.f,
                         17.f,
                         {{14.75f, 21.f},
                          {14.75f, 18.f},
                          {15.1f, 18.35f},
                          {15.6f, 18.8f},
                          {16.4f, 19.4f},
                          {17.5f, 19.85f},
                          {19.f, 20.1f},
                          {20.6f, 20.1f},
                          {22.f, 19.8f},
                          {23.2f, 19.4f},
                          {24.3f, 18.9f},
                          {24.3f, 21.f}},
                         {.all = 0.8f, .down = 0.18f});

    auto side = rectangle({14.75f, 20.5f}, {24.f, 36.2f});

    builder.beginElement("upper wall");
    builder.addExtrusion(CourtAxis::X,
                         11.8f,
                         12.8f,
                         side,
                         {.all = 0.45f},
                         {archOpening(16.7f, 21.6f, 21.f, 33.f)});
    builder.addExtrusion(CourtAxis::X,
                         12.8f,
                         15.8f,
                         side,
                         {.all = 0.14f},
                         {rectangle({16.f, 21.f}, {22.3f, 34.f})});
    builder.addExtrusion(CourtAxis::X, 15.8f, 17.f, side, {.all = 0.14f});
}

void addTower(CourtBuilder& builder)
{
    auto pale = FaceTones {.all = 0.6f, .left = 0.82f, .down = 0.4f, .up = 0.8f};
    auto inside = FaceTones {.all = 0.3f,
                             .left = 0.17f,
                             .right = 0.7f,
                             .down = 0.2f,
                             .up = 0.6f,
                             .front = 0.6f};

    builder.beginElement("tower");
    auto core = pale;
    core.left = 0.25f;
    builder.addExtrusion(CourtAxis::X,
                         5.f,
                         6.f,
                         rectangle({24.3f, courtFooting}, {34.f, 20.f}),
                         pale,
                         {archOpening(29.9f, 31.9f, 3.f, 12.f)});
    builder.addBox({6.f, courtFooting, 24.3f}, {17.f, 20.f, 34.f}, core);
    builder.addBox({5.f, 20.f, 24.f}, {17.f, 21.f, 34.f}, pale);
    builder.addExtrusion(CourtAxis::X,
                         5.f,
                         6.2f,
                         rectangle({24.f, 20.5f}, {34.f, 31.5f}),
                         pale,
                         {archOpening(25.7f, 28.5f, 21.f, 30.7f)});
    builder.addExtrusion(CourtAxis::X,
                         15.8f,
                         17.f,
                         rectangle({24.f, 21.f}, {34.f, 31.5f}),
                         inside,
                         {archOpening(27.f, 31.f, 24.f, 29.5f)});
    builder.addExtrusion(CourtAxis::Z,
                         24.f,
                         25.2f,
                         rectangle({6.2f, 20.5f}, {15.8f, 31.5f}),
                         inside,
                         {archOpening(7.2f, 10.2f, 21.f, 28.5f)});
    builder.addBox({6.2f, 21.f, 32.8f}, {15.8f, 31.5f, 34.f}, inside);

    builder.beginElement("cornice");
    builder.addBox({4.7f, 31.5f, 23.7f}, {17.3f, 32.1f, 34.3f}, pale);
    builder.addBox({4.3f, 32.1f, 23.1f}, {17.7f, 32.9f, 34.7f}, pale);
    builder.addBox({4.7f, 32.9f, 23.5f}, {17.3f, 33.4f, 34.3f}, pale);

    builder.beginElement("balcony");
    builder.addBox({3.f, 20.4f, 25.5f}, {5.f, 21.f, 29.25f}, pale);
    builder.addExtrusion(CourtAxis::Z,
                         26.f,
                         26.6f,
                         {{5.f, 20.4f}, {3.4f, 20.4f}, {4.2f, 19.3f}, {5.f, 18.7f}},
                         pale);
    builder.addExtrusion(CourtAxis::Z,
                         28.2f,
                         28.8f,
                         {{5.f, 20.4f}, {3.4f, 20.4f}, {4.2f, 19.3f}, {5.f, 18.7f}},
                         pale);
}
} // namespace

void addCourtWalls(CourtBuilder& builder)
{
    addReaderFloor(builder);
    addCornerWall(builder);
    addRecessStair(builder);
    addBoxBesideTopFlight(builder);
    addDarkBlock(builder);
    addUpperLanding(builder);
    addTower(builder);
}
} // namespace MissingFigure
