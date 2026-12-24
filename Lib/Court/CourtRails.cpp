#include "CourtParts.h"

namespace MissingFigure
{
namespace
{
constexpr auto iron = 0.3f;

const auto upForA = Vec3 {0.f, 1.f, 0.f};
const auto upForB = Vec3 {-1.f, 0.f, 0.f};
const auto upForC = Vec3 {0.f, 0.f, 1.f};

void addLeftFlightRails(CourtBuilder& builder)
{
    builder.beginElement("left rail");
    builder.addBalustrade({{-33.8f, 20.f, -0.17f},
                           {-15.75f, 20.f, -0.17f},
                           {-10.75f, 19.75f, -0.17f},
                           {-2.3f, 11.f, -0.17f}},
                          {{-33.8f, 15.7f, -0.17f},
                           {-15.75f, 15.7f, -0.17f},
                           {-10.75f, 14.9f, -0.17f},
                           {-2.3f, 6.5f, -0.17f}},
                          1.05f,
                          iron);

    // The last balusters curl out over the foot.
    for (auto index = 0; index < 3; ++index)
    {
        auto x = -2.3f + 0.42f * (float) index;
        auto top = 11.f - 0.75f * (float) index;

        auto head = Vec3 {x - 0.42f, top + 0.5f, -0.17f};
        auto out = Vec3 {x + 0.9f, top - 0.6f, 1.f};
        auto back = Vec3 {x + 0.9f, 8.f, 0.8f};
        auto foot = Vec3 {x + 0.1f, 6.f, -0.17f};
        auto curl = Vector<Vec3> {};

        for (auto point = 0; point <= 12; ++point)
        {
            auto amount = (float) point / 12.f;
            auto first = lerp(head, out, amount);
            auto middle = lerp(out, back, amount);
            auto last = lerp(back, foot, amount);
            curl.add(lerp(lerp(first, middle, amount),
                          lerp(middle, last, amount),
                          amount));
        }

        builder.addTube(curl, 0.07f, iron, 6);
    }

    builder.beginElement("left rail, far side");
    builder.addBalustrade({{-7.6f, 16.1f, -6.45f}, {-2.3f, 10.9f, -6.45f}},
                          {{-7.6f, 11.8f, -6.45f}, {-2.3f, 6.5f, -6.45f}},
                          1.05f,
                          iron);

    builder.beginElement("reader's balustrade");
    builder.addBalustrade({{-13.2f, 18.6f, -4.45f},
                           {-10.f, 21.7f, -4.45f},
                           {-7.85f, 21.7f, -4.45f},
                           {-7.85f, 21.7f, -0.15f}},
                          {{-13.2f, 15.2f, -4.45f},
                           {-10.f, 18.f, -4.45f},
                           {-7.85f, 18.f, -4.45f},
                           {-7.85f, 18.f, -0.15f}},
                          1.05f,
                          iron);

    for (auto z: {-4.45f, -0.4f})
        builder.addBallPost({-7.85f, 18.f, z}, upForA, 4.4f, 0.17f, iron);
}

// Group B's handrail along the steps under the left flight. Its four measured points
// are set on a line just inside the steps' near end.
void addLeftUndersideRail(CourtBuilder& builder)
{
    constexpr auto z = -0.3f;
    constexpr auto pale = 0.72f;

    auto head = Vec3 {-12.25f, 12.1f, z};
    auto foot = Vec3 {-4.26f, 3.4f, z};

    // The steps' inner corners lie on x + y = 2.75.
    auto treadBeside = [](float y) { return 2.75f - y + 0.6f; };
    auto halfway = [&](const Vec3& point)
    { return Vec3 {(point.x + treadBeside(point.y)) * 0.5f, point.y, z}; };

    builder.beginElement("left underside rail");
    builder.addTube(
        {{-12.3f, 14.7f, z}, head, foot, {-1.3f, 3.48f, z}}, 0.17f, pale);
    builder.addTube(
        {halfway(lerp(head, foot, 0.08f)), halfway(lerp(head, foot, 0.95f))},
        0.08f,
        pale,
        6);

    for (auto amount: {0.08f, 0.32f, 0.56f, 0.8f})
    {
        auto top = lerp(head, foot, amount);
        builder.addTube({top, {treadBeside(top.y), top.y, z}}, 0.08f, pale, 6);
    }
}

// Group B's ball posts stand on the side of the box.
void addBoxPosts(CourtBuilder& builder)
{
    builder.beginElement("box posts");

    for (auto y: {35.f, 31.6f, 28.2f})
        builder.addBallPost({-6.4f, y, -1.6f}, upForB, 4.f, 0.17f, 0.4f);

    builder.addBallPost({-6.4f, 27.6f, -6.1f}, upForB, 4.9f, 0.17f, 0.4f);

    for (auto x: {-9.4f, -8.f})
        builder.addTube(
            {{x, 35.7f, -1.6f}, {x, 28.2f, -1.6f}, {x, 27.6f, -6.1f}}, 0.08f, 0.4f);
}

void addLowerRails(CourtBuilder& builder)
{
    // It turns at the foot of the middle flight and follows the near one down.
    auto turn = Vec3 {0.12f, 3.25f, 7.25f};

    builder.beginElement("near rail");
    builder.addBalustrade({{0.12f, 10.3f, 0.12f}, turn, {-7.6f, -2.8f, 7.2f}},
                          {{0.12f, 5.6f, 0.12f},
                           {0.12f, -0.3f, 7.25f},
                           {-7.6f, -8.2f, 7.2f}},
                          1.1f,
                          iron,
                          0.17f);
    builder.addBallPost({0.12f, -0.2f, 7.25f}, upForA, 4.f, 0.22f, iron);

    // Group C's, standing out from the wall under the landing.
    builder.beginElement("lower right rail");

    for (auto x: {0.55f, 4.7f, 9.1f, 13.5f})
        builder.addBallPost({x, -0.45f, 13.4f}, upForC, 3.3f, 0.2f, iron);

    for (auto z: {15.f, 16.f})
        builder.addTube({{0.55f, -0.45f, z}, {15.6f, -0.45f, z}}, 0.09f, iron);

    builder.beginElement("terrace rail");

    for (auto y: {12.5f, 7.8f, 3.6f})
        builder.addBallPost({10.5f, y, 12.4f}, upForC, 3.2f, 0.2f, 0.4f);

    for (auto z: {13.6f, 14.8f})
        builder.addTube({{10.5f, 16.9f, z}, {10.5f, 0.6f, z}}, 0.09f, 0.4f);
}

void addRightFlightRails(CourtBuilder& builder)
{
    builder.beginElement("right rail");
    builder.addTube(
        {{4.75f, 12.2f, 2.8f}, {4.75f, 14.1f, 4.4f}, {5.12f, 14.6f, 4.9f}},
        0.13f,
        iron);
    builder.addBalustrade({{5.12f, 14.6f, 4.9f},
                           {5.12f, 24.2f, 14.1f},
                           {5.12f, 24.2f, 23.9f}},
                          {{5.12f, 10.7f, 4.9f},
                           {5.12f, 20.f, 14.1f},
                           {5.12f, 20.8f, 23.9f}},
                          1.05f,
                          iron);

    // Group C's bar under the same flight.
    builder.beginElement("right bar");
    builder.addTube({{5.15f, 6.75f, 7.25f}, {5.15f, 19.5f, 20.f}}, 0.24f, iron);

    for (auto step = 0; step < 12; step += 2)
    {
        auto y = 7.5f + (float) step;
        builder.addTube(
            {{5.15f, y, y - 4.4f}, {5.15f, y, y + 0.5f}}, 0.08f, iron, 6);
    }

    builder.addTube({{5.15f, 19.5f, 20.f}, {5.15f, 20.3f, 20.f}}, 0.24f, iron);
}

void addTopFlightRails(CourtBuilder& builder)
{
    auto railZ = [](float x) { return x + 10.7f; };
    constexpr auto y = 29.62f;

    builder.beginElement("top rail");
    builder.addTube({{-5.f, y, railZ(-5.f)}, {8.25f, y, railZ(8.25f)}}, 0.14f, iron);

    for (auto lower: {1.f, 1.7f})
        builder.addTube(
            {{-4.4f, y, railZ(-4.4f) - lower}, {8.25f, y, railZ(8.25f) - lower}},
            0.07f,
            iron,
            6);

    for (auto step = 0; step < 13; ++step)
    {
        auto x = -3.75f + (float) step;
        builder.addTube({{x, y, 1.9f + (float) step}, {x, y, railZ(x)}},
                        0.075f,
                        iron,
                        6);
    }
}

void addUpperRails(CourtBuilder& builder)
{
    builder.beginElement("balcony rail");
    builder.addBalustrade({{5.f, 25.f, 25.65f},
                           {3.12f, 25.f, 25.65f},
                           {3.12f, 25.f, 29.1f},
                           {5.f, 25.f, 29.1f}},
                          {{5.f, 20.9f, 25.65f},
                           {3.12f, 20.9f, 25.65f},
                           {3.12f, 20.9f, 29.1f},
                           {5.f, 20.9f, 29.1f}},
                          0.6f,
                          iron);
}
} // namespace

void addCourtRails(CourtBuilder& builder)
{
    addLeftFlightRails(builder);
    addLeftUndersideRail(builder);
    addBoxPosts(builder);
    addLowerRails(builder);
    addRightFlightRails(builder);
    addTopFlightRails(builder);
    addUpperRails(builder);
}
} // namespace MissingFigure
