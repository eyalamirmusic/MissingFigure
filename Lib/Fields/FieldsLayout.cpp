#include "FieldsLayout.h"

#include "FieldTile.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <utility>

namespace MissingFigure
{
namespace
{
constexpr auto piecesPerBankSegment = 6;

// The study's points, with a way south behind the reference eye and north to the rim
// that it does not have.
constexpr Vec2 innerBankPlan[] = {
    {7000.f, 12000.f}, {3000.f, 5000.f},  {1100.f, 1700.f},  {400.f, 600.f},
    {170.f, 220.f},    {95.f, 80.f},      {60.f, 10.f},      {42.f, -30.f},
    {37.f, -55.f},     {39.f, -72.f},     {45.f, -77.f},     {59.f, -90.f},
    {79.f, -106.f},    {89.f, -131.f},    {87.f, -153.f},    {90.f, -179.f},
    {102.f, -219.f},   {133.f, -276.f},   {187.f, -345.f},   {271.f, -436.f},
    {358.f, -517.f},   {538.f, -683.f},   {820.f, -969.f},   {1136.f, -1334.f},
    {1594.f, -1944.f}, {2298.f, -3187.f}, {7000.f, -9800.f}, {12000.f, -16700.f}};

constexpr Vec2 outerBankPlan[] = {
    {10500.f, 12000.f}, {4600.f, 6000.f},  {1900.f, 2200.f},  {850.f, 900.f},
    {430.f, 360.f},     {290.f, 150.f},    {225.f, 40.f},     {200.f, -20.f},
    {184.f, -60.f},     {172.f, -95.f},    {163.f, -125.f},   {160.f, -146.f},
    {151.f, -159.f},    {151.f, -189.f},   {174.f, -243.f},   {208.f, -292.f},
    {286.f, -382.f},    {373.f, -459.f},   {529.f, -605.f},   {815.f, -878.f},
    {1134.f, -1216.f},  {2349.f, -2750.f}, {3386.f, -4655.f}, {7150.f, -9800.f},
    {12300.f, -16700.f}};

// Through every point, turning back nowhere between them.
RiverBank bankThrough(Span<const Vec2> plan)
{
    auto count = (int) plan.size();
    auto slopes = Vector<float> {};
    auto tangents = Vector<float> {};

    for (auto index = 0; index + 1 < count; ++index)
        slopes.add((plan[index + 1].x - plan[index].x)
                   / (plan[index + 1].y - plan[index].y));

    for (auto index = 0; index < count; ++index)
    {
        auto before = slopes[std::max(index - 1, 0)];
        auto after = slopes[std::min(index, count - 2)];
        auto turnsBack = before * after <= 0.f;
        tangents.add(turnsBack ? 0.f : 2.f * before * after / (before + after));
    }

    auto bank = RiverBank {};

    for (auto index = 0; index + 1 < count; ++index)
    {
        const auto& from = plan[index];
        const auto& to = plan[index + 1];
        auto rise = to.y - from.y;

        for (auto piece = 0; piece < piecesPerBankSegment; ++piece)
        {
            auto t = (float) piece / (float) piecesPerBankSegment;
            auto s = 1.f - t;
            auto x = from.x * s * s * (1.f + 2.f * t)
                     + to.x * t * t * (1.f + 2.f * s)
                     + tangents[index] * rise * t * s * s
                     - tangents[index + 1] * rise * t * t * s;
            bank.points.add(fieldsPlan(x, from.y + rise * t));
        }
    }

    bank.points.add(fieldsPlan(plan[count - 1].x, plan[count - 1].y));
    return bank;
}

// Full along the river, low along the canal and the bay before the town, and sinking
// into a plain bank far away, where it is drawn wider to be seen at all.
Vector<RiverDike> dikeAlong(const RiverBank& bank, float landward)
{
    auto dikes = Vector<RiverDike> {};
    auto count = bank.points.size();

    for (auto index = 0; index < count; ++index)
    {
        const auto& place = bank.points[index];
        auto along = normalize(bank.points[std::min(index + 1, count - 1)]
                               - bank.points[std::max(index - 1, 0)]);
        auto inland = Vec2 {-along.y, along.x};

        if (inland.x * landward < 0.f)
            inland = inland * -1.f;

        auto away = length(place - FieldsLayout::eyeOverGround);
        auto isRiver = smoothRamp(fieldsPlan(-108.f), fieldsPlan(-150.f), place.y);
        auto fades = smoothRamp(fieldsPlan(500.f), fieldsPlan(1400.f), away);
        auto fullness = std::lerp(0.3f, 1.f, isRiver);
        auto breadth = fullness * std::max(1.f, away / 700.f);

        dikes.add({place,
                   place + inland * (3.4f * breadth),
                   place + inland * (8.4f * breadth),
                   place + inland * (13.5f * breadth),
                   std::lerp(2.1f * fullness, 0.3f, fades)});
    }

    return dikes;
}

Vec3 onGround(const Vec2& place, float height = 0.f)
{
    return {place.x, height, place.y};
}

void addLandmarks(FieldsLayout& layout)
{
    auto add = [&](const std::string& name,
                   const Vec3& position,
                   const Vec2& byDay,
                   const Vec2& byNight)
    { layout.landmarks.add({name, position, byDay, byNight}); };

    auto addGround = [&](const std::string& name,
                         const Vec2& plan,
                         const Vec2& byDay,
                         const Vec2& byNight)
    { add(name, onGround(fieldsPlan(plan.x, plan.y)), byDay, byNight); };

    // On the banks as they are built, at the places the study gives.
    auto addBank = [&](const std::string& name,
                       const RiverBank& bank,
                       float planZ,
                       const Vec2& byDay,
                       const Vec2& byNight)
    {
        auto z = fieldsPlan(planZ);
        add(name, onGround({bank.xAt(z), z}), byDay, byNight);
    };

    addBank("far bend, outer bank",
            layout.outerBank,
            -1300.f,
            {0.013f, 0.195f},
            {0.987f, 0.185f});
    addBank("far bend, inner bank",
            layout.innerBank,
            -1315.f,
            {0.054f, 0.188f},
            {0.943f, 0.190f});
    addBank("near bend, outer land tip",
            layout.outerBank,
            -247.f,
            {0.173f, 0.472f},
            {0.829f, 0.462f});
    addBank("near bend, central bank",
            layout.innerBank,
            -219.f,
            {0.290f, 0.505f},
            {0.713f, 0.505f});

    add("bridge, land end",
        onGround(FieldsLayout::bridgeLandEnd),
        {0.042f, 0.660f},
        {0.958f, 0.660f});
    add("bridge, town end",
        onGround(FieldsLayout::bridgeTownEnd),
        {0.113f, 0.800f},
        {0.885f, 0.800f});
    add("church, foot of the apse",
        onGround(FieldsLayout::churchApse),
        {0.148f, 0.863f},
        {0.8455f, 0.855f});
    add("church spire, tip",
        onGround(FieldsLayout::churchTower, FieldsLayout::spireHeight),
        {0.1325f, 0.700f},
        {0.8685f, 0.700f});
    add("mill, foot",
        onGround(FieldsLayout::mill),
        {0.295f, 0.862f},
        {0.706f, 0.863f});
    add("mill, top of the cap",
        onGround(FieldsLayout::mill, FieldsLayout::millHeight),
        {0.293f, 0.812f},
        {0.7065f, 0.808f});
    addGround(
        "quay, front corner", {76.f, -78.f}, {0.1645f, 0.954f}, {0.8345f, 0.951f});
    addGround(
        "quay, outer corner", {110.f, -83.f}, {0.036f, 0.925f}, {0.963f, 0.915f});
    add("main road, top end",
        onGround(FieldsLayout::roadTop),
        {0.318f, 0.725f},
        {0.683f, 0.730f});
    add("apex of the roads",
        onGround(FieldsLayout::apex),
        {0.502f, 0.985f},
        {0.502f, 0.985f});
}

// The junctions of the study's section 5 that lie on true fields.
void addFrontCorners(FieldsLayout& layout)
{
    auto add = [&](const std::string& name, int right, int left, const Vec2& seen)
    {
        auto place = FieldsLayout::frontPlace(FieldsLayout::rightBorders[right],
                                              FieldsLayout::leftBorders[left]);
        layout.frontCorners.add({name, onGround(place), seen, seen});
    };

    add("T6", 1, 0, {0.548f, 0.908f});
    add("U6", 0, 1, {0.440f, 0.885f});
    add("V5", 1, 1, {0.487f, 0.827f});
    add("W5", 2, 0, {0.603f, 0.827f});
    add("T5", 2, 1, {0.542f, 0.754f});
    add("U5", 1, 2, {0.415f, 0.731f});
}

FieldsLayout buildLayout()
{
    auto layout = FieldsLayout {};
    layout.innerBank = bankThrough({innerBankPlan, std::size(innerBankPlan)});
    layout.outerBank = bankThrough({outerBankPlan, std::size(outerBankPlan)});
    layout.innerDike = dikeAlong(layout.innerBank, -1.f);
    layout.outerDike = dikeAlong(layout.outerBank, 1.f);

    layout.townIsland = {fieldsPlan(76.f, -78.f),
                         fieldsPlan(110.f, -83.f),
                         fieldsPlan(118.f, -93.f),
                         fieldsPlan(108.f, -106.f),
                         fieldsPlan(85.f, -106.f),
                         fieldsPlan(66.f, -89.f)};

    addLandmarks(layout);
    addFrontCorners(layout);
    return layout;
}

float rimHeight(const Vec2& place)
{
    return FieldsLayout::eyeHeight
           * smoothRamp(FieldsLayout::rimStart, FieldsLayout::rimEnd, length(place));
}

// 0 in the middle, 1 at the foot.
float awayFromRidge(const Vec2& place)
{
    auto from = place - FieldsLayout::ridgeMiddle;
    return length(Vec2 {from.x / FieldsLayout::ridgeReach.x,
                        from.y / FieldsLayout::ridgeReach.y});
}
} // namespace

float RiverBank::xAt(float z) const
{
    auto next = std::find_if(points.begin() + 1,
                             points.end() - 1,
                             [&](const Vec2& point) { return point.y <= z; });
    const auto& to = *next;
    const auto& from = *(next - 1);
    return std::lerp(from.x, to.x, (z - from.y) / (to.y - from.y));
}

float FieldsLayout::heightAt(const Vec2& place) const
{
    auto swell = 1.f - smoothRamp(0.f, 1.f, awayFromRidge(place));
    return ridgeHeight * swell + rimHeight(place);
}

float FieldsLayout::waterHeightAt(const Vec2& place) const
{
    return rimHeight(place) - waterDepth;
}

bool FieldsLayout::isOnRidge(const Vec2& place) const
{
    return awayFromRidge(place) < 1.f;
}

Vec2 FieldsLayout::frontPlace(float right, float left)
{
    constexpr auto diagonal = 0.70710678f;
    return apex + Vec2 {(right - left) * diagonal, -(right + left) * diagonal};
}

const FieldsLayout& fieldsLayout()
{
    static const auto layout = buildLayout();
    return layout;
}

CameraView fieldsReferenceCamera()
{
    auto camera = CameraView {};
    camera.frame.position =
        onGround(FieldsLayout::eyeOverGround, FieldsLayout::eyeHeight);
    camera.verticalFov = radians(55.9f);
    camera.verticalShift = -0.387f;
    camera.nearPlane = 5.f;
    camera.farPlane = FieldsLayout::farPlane;
    return camera;
}

Vec2 placeInPicture(const CameraView& camera, const Vec3& point, float aspect)
{
    auto clip =
        camera.viewProjectionMatrix(aspect) * Vec4 {point.x, point.y, point.z, 1.f};
    return {0.5f + 0.5f * clip.x / clip.w, 0.5f - 0.5f * clip.y / clip.w};
}
} // namespace MissingFigure
