#include "TileOutline.h"

#include <cmath>
#include <span>

namespace MissingFigure
{
namespace
{
constexpr auto halfRootThree = 0.8660254037844386f;

constexpr Vec2 hexagon[] = {{0.f, 1.f},
                            {-halfRootThree, 0.5f},
                            {-halfRootThree, -0.5f},
                            {0.f, -1.f},
                            {halfRootThree, -0.5f},
                            {halfRootThree, 0.5f}};

constexpr Vec2 headAndLeftArm[] = {{-0.05f, 1.12f},
                                   {-0.11f, 1.25f},
                                   {-0.19f, 1.34f},
                                   {-0.28f, 1.34f},
                                   {-0.38f, 1.21f},
                                   {-0.46f, 1.02f},
                                   {-0.44f, 0.86f},
                                   {-0.42f, 0.70f},
                                   {-0.42f, 0.50f},
                                   {-0.52f, 0.41f},
                                   {-0.57f, 0.47f},
                                   {-0.67f, 0.41f},
                                   {-0.71f, 0.48f},
                                   {-0.82f, 0.55f}};

constexpr Vec2 leftHindFoot[] = {{-0.80f, -0.66f},
                                 {-0.78f, -0.84f},
                                 {-0.86f, -0.98f},
                                 {-0.80f, -1.12f},
                                 {-0.70f, -1.04f},
                                 {-0.66f, -1.17f},
                                 {-0.56f, -1.06f},
                                 {-0.48f, -1.12f},
                                 {-0.46f, -0.84f},
                                 {-0.36f, -0.74f},
                                 {-0.20f, -0.74f},
                                 {-0.08f, -0.80f},
                                 {0.f, -0.90f}};

constexpr Vec2 rightFlank[] = {{0.86f, -0.32f},
                               {0.80f, -0.18f},
                               {0.73f, -0.25f},
                               {0.64f, -0.13f},
                               {0.55f, -0.25f},
                               {0.48f, -0.38f},
                               {0.41f, -0.50f},
                               {0.32f, -0.62f},
                               {0.31f, -0.42f},
                               {0.33f, -0.20f},
                               {0.38f, 0.02f},
                               {0.47f, 0.20f},
                               {0.60f, 0.34f},
                               {0.75f, 0.42f}};

// A third of a turn counter-clockwise.
Vec2 turnedAbout(const Vec2& centre, const Vec2& point)
{
    auto offset = point - centre;
    return centre
           + Vec2 {-0.5f * offset.x - halfRootThree * offset.y,
                   halfRootThree * offset.x - 0.5f * offset.y};
}

struct OutlineBuilder
{
    void add(const Vec2& corner) { corners[count++] = corner; }

    void addEdge(const Vec2& start, std::span<const Vec2> inside)
    {
        add(start);

        for (const auto& corner: inside)
            add(corner);
    }

    // The same edge turned about its start, walked back from its far end.
    void addTurnedEdge(const Vec2& centre,
                       std::span<const Vec2> inside,
                       const Vec2& end)
    {
        add(turnedAbout(centre, end));

        for (auto index = inside.size(); index > 0; --index)
            add(turnedAbout(centre, inside[index - 1]));
    }

    Array<Vec2, tileCornerCount> corners;
    int count = 0;
};

Array<Vec2, tileCornerCount> buildOutline()
{
    auto builder = OutlineBuilder {};
    builder.addEdge(hexagon[0], headAndLeftArm);
    builder.addTurnedEdge(hexagon[2], leftHindFoot, hexagon[3]);
    builder.addEdge(hexagon[2], leftHindFoot);
    builder.addTurnedEdge(hexagon[4], rightFlank, hexagon[5]);
    builder.addEdge(hexagon[4], rightFlank);
    builder.addTurnedEdge(hexagon[0], headAndLeftArm, hexagon[1]);
    return builder.corners;
}
} // namespace

const Array<Vec2, tileCornerCount>& tileOutline()
{
    static const auto outline = buildOutline();
    return outline;
}

Vec2 tileOutlinePoint(float corner)
{
    auto whole = (int) std::floor(corner);
    auto amount = corner - (float) whole;
    auto index = ((whole % tileCornerCount) + tileCornerCount) % tileCornerCount;
    const auto& outline = tileOutline();

    if (amount <= 0.f)
        return outline[index];

    return lerp(outline[index], outline[(index + 1) % tileCornerCount], amount);
}
} // namespace MissingFigure
