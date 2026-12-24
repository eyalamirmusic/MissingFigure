#include "FigureBodyBuilder.h"

#include "Curves.h"

#include <Core/MeshShapes.h>

#include <cmath>
#include <map>
#include <tuple>

// Everything here is modelled at the default stature; finish() scales it.
namespace MissingFigure
{
namespace
{
constexpr auto torsoColumns = 24;
constexpr auto legColumns = 16;
constexpr auto armColumns = 14;
constexpr auto thumbColumns = 10;

constexpr auto armFirstColumn = 4;
constexpr auto armLastColumn = 8;

float powerOf(float value, float exponent)
{
    return std::copysign(std::pow(std::abs(value), 2.f / exponent), value);
}

struct TorsoRow
{
    float y;
    float halfWidth;
    float front;
    float back;
    float centre = 0.f;
    float exponent = 2.f;

    // How much higher the back of the row is than its front, to the metre.
    float tilt = 0.f;
};

constexpr auto hemRow = 2;
constexpr auto armRow = 14;
constexpr auto collarRow = 20;

// From the crotch to the crown. A repeated height is a hem or a collar.
const Vector<TorsoRow>& torsoRows()
{
    static const auto rows = Vector<TorsoRow> {
        {0.835f, 0.163f, 0.092f, 0.116f, 0.f, 2.3f},
        {0.878f, 0.167f, 0.097f, 0.120f, 0.f, 2.3f},
        {0.884f, 0.167f, 0.097f, 0.119f, 0.f, 2.3f},
        {0.880f, 0.171f, 0.102f, 0.124f, 0.f, 2.3f},
        {0.912f, 0.1675f, 0.1035f, 0.119f, 0.f, 2.3f},
        {0.945f, 0.1615f, 0.102f, 0.111f, 0.f, 2.3f},
        {0.980f, 0.153f, 0.100f, 0.101f, 0.f, 2.3f},
        {1.015f, 0.1455f, 0.098f, 0.093f, 0.f, 2.3f},
        {1.050f, 0.1395f, 0.0965f, 0.088f, 0.f, 2.3f},
        {1.085f, 0.138f, 0.096f, 0.087f, 0.f, 2.3f},
        {1.120f, 0.140f, 0.098f, 0.089f, 0.f, 2.3f},
        {1.155f, 0.145f, 0.102f, 0.0935f, 0.f, 2.3f},
        {1.190f, 0.150f, 0.1055f, 0.100f, 0.f, 2.3f},
        {1.227f, 0.155f, 0.1085f, 0.105f, 0.f, 2.3f},
        {1.265f, 0.158f, 0.109f, 0.109f, 0.f, 2.3f},
        {1.315f, 0.160f, 0.106f, 0.111f, 0.f, 2.3f},
        {1.365f, 0.153f, 0.096f, 0.108f, 0.f, 2.2f},
        {1.408f, 0.132f, 0.079f, 0.096f, 0.f, 2.1f},
        {1.430f, 0.097f, 0.063f, 0.079f, 0.004f, 2.f, 0.1f},
        {1.442f, 0.069f, 0.054f, 0.064f, 0.009f, 2.f, 0.25f},
        {1.456f, 0.0610f, 0.050f, 0.059f, 0.008f, 2.f, 0.3f},
        {1.452f, 0.0560f, 0.0445f, 0.053f, 0.008f, 2.f, 0.3f},

        // The neck, leaning forward to the head.
        {1.470f, 0.0535f, 0.0440f, 0.0520f, 0.004f, 2.f, 0.3f},
        {1.490f, 0.0530f, 0.0465f, 0.0530f, 0.f, 2.f, 0.35f},

        // The jaw climbs from the chin to below the ear.
        {1.502f, 0.0560f, 0.0800f, 0.0550f, 0.f, 2.f, 0.25f},
        {1.510f, 0.0618f, 0.0900f, 0.0605f, 0.f, 2.f, 0.2f},
        {1.521f, 0.0660f, 0.0915f, 0.0680f, 0.f, 2.f, 0.15f},
        {1.534f, 0.0684f, 0.0922f, 0.0765f, 0.f, 2.05f, 0.1f},
        {1.547f, 0.0699f, 0.0930f, 0.0840f, 0.f, 2.1f, 0.05f},
        {1.560f, 0.0711f, 0.0935f, 0.0905f, 0.f, 2.1f},
        {1.574f, 0.0721f, 0.0935f, 0.0955f, 0.f, 2.1f},
        {1.589f, 0.0732f, 0.0930f, 0.0992f, 0.f, 2.1f},
        {1.604f, 0.0745f, 0.0945f, 0.1015f, 0.f, 2.1f},
        {1.620f, 0.0755f, 0.0932f, 0.1022f, 0.f, 2.1f},
        {1.636f, 0.0745f, 0.0895f, 0.1005f, 0.f, 2.05f},
        {1.651f, 0.0702f, 0.0835f, 0.0955f},
        {1.664f, 0.0650f, 0.0755f, 0.0875f},
        {1.675f, 0.0580f, 0.0660f, 0.0772f},
        {1.684f, 0.0493f, 0.0555f, 0.0652f},
        {1.691f, 0.0395f, 0.0440f, 0.0520f},
        {1.6965f, 0.0265f, 0.0295f, 0.0350f}};
    return rows;
}

float bellOf(float distance, float width)
{
    auto share = distance / width;
    return std::exp(-share * share);
}

// How far the face stands out from its row: a nose, the hollows of the eyes and a
// chin, no more than a sculptor's first cuts.
float faceRelief(const Vec3& position)
{
    struct Cut
    {
        float y;
        float ridge;
    };

    constexpr Array<Cut, 7> nose {{1.606f, 0.f},
                                  {1.589f, 0.0035f},
                                  {1.574f, 0.0085f},
                                  {1.560f, 0.0125f},
                                  {1.545f, 0.005f},
                                  {1.530f, 0.0012f},
                                  {1.510f, 0.f}};
    auto ridge = 0.f;

    for (auto cut = 0; cut + 1 < nose.size(); ++cut)
        if (position.y <= nose[cut].y && position.y > nose[cut + 1].y)
            ridge = mix(nose[cut + 1].ridge,
                        nose[cut].ridge,
                        (position.y - nose[cut + 1].y)
                            / (nose[cut].y - nose[cut + 1].y));

    auto eyes = bellOf(std::abs(position.x) - 0.035f, 0.016f)
                * bellOf(position.y - 1.588f, 0.013f);
    auto chin = bellOf(position.x, 0.024f)
                * (bellOf(position.y - 1.493f, 0.010f)
                   - bellOf(position.y - 1.511f, 0.008f));

    return ridge * bellOf(position.x, 0.0135f) - 0.0055f * eyes + 0.0035f * chin;
}

struct ArmRow
{
    float along;

    // Half thicknesses front to back, and across toward the body.
    float deep;
    float thick;
    float exponent = 2.f;
};

constexpr auto cuffRow = 22;
constexpr auto thumbRow = 24;

// From the shoulder to the knuckles, closest where the sleeve folds.
const Vector<ArmRow>& armRows()
{
    static const auto rows = Vector<ArmRow> {{0.030f, 0.0560f, 0.0510f},
                                             {0.052f, 0.0550f, 0.0505f},
                                             {0.075f, 0.0535f, 0.0495f},
                                             {0.100f, 0.0505f, 0.0475f},
                                             {0.125f, 0.0475f, 0.0455f},
                                             {0.150f, 0.0452f, 0.0433f},
                                             {0.175f, 0.0435f, 0.0417f},
                                             {0.198f, 0.0420f, 0.0406f},
                                             {0.220f, 0.0410f, 0.0400f},
                                             {0.240f, 0.0405f, 0.0397f},
                                             {0.259f, 0.0403f, 0.0398f},
                                             {0.278f, 0.0405f, 0.0400f},
                                             {0.297f, 0.0409f, 0.0400f},
                                             {0.316f, 0.0409f, 0.0398f},
                                             {0.335f, 0.0404f, 0.0393f},
                                             {0.355f, 0.0392f, 0.0383f},
                                             {0.378f, 0.0374f, 0.0365f},
                                             {0.403f, 0.0352f, 0.0341f},
                                             {0.428f, 0.0330f, 0.0314f},
                                             {0.454f, 0.0312f, 0.0288f},
                                             {0.480f, 0.0300f, 0.0270f},
                                             {0.505f, 0.0315f, 0.0280f},
                                             {0.516f, 0.0320f, 0.0280f},
                                             {0.512f, 0.0250f, 0.0200f},
                                             {0.545f, 0.0290f, 0.0180f, 2.3f},
                                             {0.570f, 0.0365f, 0.0175f, 2.4f},
                                             {0.597f, 0.0405f, 0.0170f, 2.5f},
                                             {0.632f, 0.0405f, 0.0150f, 2.5f}};
    return rows;
}

// Where the shoulder joint is on the right, and mirrored on the left.
Vec3 shoulderOn(Side side)
{
    return {signOf(side) * 0.158f, 1.375f, 0.004f};
}

struct LegRow
{
    float y;
    float halfWidth;
    float front;
    float back;
    float centre = 0.f;
};

const Vector<LegRow>& legRows()
{
    static const auto rows =
        Vector<LegRow> {{0.785f, 0.0800f, 0.0880f, 0.0960f, 0.0020f},
                        {0.758f, 0.0787f, 0.0867f, 0.0912f, 0.0010f},
                        {0.730f, 0.0770f, 0.0850f, 0.0862f, 0.0000f},
                        {0.700f, 0.0746f, 0.0832f, 0.0820f, -0.0010f},
                        {0.667f, 0.0718f, 0.0808f, 0.0778f, -0.0020f},
                        {0.633f, 0.0688f, 0.0775f, 0.0733f, -0.0026f},
                        {0.600f, 0.0658f, 0.0738f, 0.0690f, -0.0030f},
                        {0.571f, 0.0632f, 0.0701f, 0.0652f, -0.0030f},
                        {0.544f, 0.0610f, 0.0670f, 0.0620f, -0.0030f},
                        {0.519f, 0.0593f, 0.0646f, 0.0595f, -0.0030f},
                        {0.495f, 0.0581f, 0.0630f, 0.0578f, -0.0026f},
                        {0.471f, 0.0571f, 0.0612f, 0.0570f, -0.0016f},
                        {0.447f, 0.0565f, 0.0587f, 0.0580f, 0.0000f},
                        {0.422f, 0.0562f, 0.0565f, 0.0607f, 0.0020f},
                        {0.394f, 0.0561f, 0.0549f, 0.0643f, 0.0041f},
                        {0.358f, 0.0556f, 0.0535f, 0.0668f, 0.0055f},
                        {0.315f, 0.0542f, 0.0523f, 0.0657f, 0.0058f},
                        {0.270f, 0.0512f, 0.0510f, 0.0612f, 0.0050f},
                        {0.228f, 0.0486f, 0.0497f, 0.0567f, 0.0043f},
                        {0.190f, 0.0465f, 0.0490f, 0.0533f, 0.0038f},
                        {0.156f, 0.0453f, 0.0488f, 0.0510f, 0.0033f},
                        {0.124f, 0.0450f, 0.0494f, 0.0500f, 0.0027f},
                        {0.092f, 0.0460f, 0.0510f, 0.0500f, 0.0020f}};
    return rows;
}

// Folds stand this far out of the cloth and sink as far into it, and are this
// much paler and darker for it.
constexpr auto deepestFold = 0.0033f;
constexpr auto foldShade = 0.27f;

// From a trough at -1 to a crest at 1, narrower at the crest as cloth is.
float creaseOf(float turns)
{
    auto wave = std::cos(turns * twoPi);
    return wave * std::abs(wave) * 0.4f + wave * 0.6f;
}

// These answer in shares of `deepestFold`; `angle` is as the column's.
float torsoFold(const Vec3& position)
{
    auto sideways = std::abs(position.x);

    // Slack over the hips, crossing at the back and pulled up at the sides.
    auto slack =
        easeBetween(0.93f, 1.0f, position.y) * easeBetween(1.17f, 1.08f, position.y);
    auto waist = creaseOf((position.y - 1.05f + 0.35f * position.x
                           + 1.6f * sideways * sideways)
                          / 0.098f)
                 * slack * (position.z > 0.f ? 0.9f : 0.6f);

    // Fanning out of the armpit across the chest and the back.
    auto away = Vec2 {0.165f - sideways, position.y - 1.285f};
    auto spread = std::atan2(away.y, std::max(away.x, 0.001f));
    auto armpit =
        creaseOf(spread / 0.95f + 0.2f) * bellOf(length(away) - 0.055f, 0.05f);

    return waist + armpit;
}

float sleeveFold(float along, float angle)
{
    auto lateral = std::cos(angle);
    auto front = 0.5f - 0.5f * std::sin(angle);

    auto elbow = creaseOf((along - 0.292f + 0.012f * lateral) / 0.064f)
                 * bellOf(along - 0.292f, 0.062f) * mix(0.35f, 1.f, front);
    auto armpit = creaseOf((along - 0.085f - 0.03f * std::sin(angle)) / 0.075f)
                  * bellOf(along - 0.085f, 0.04f) * (0.45f - 0.35f * lateral);

    return elbow + armpit;
}

float trouserFold(float y, float angle)
{
    auto inner = 0.5f + 0.5f * std::cos(angle);
    auto front = std::sin(angle);
    auto back = 0.5f - 0.5f * front;

    auto knee = creaseOf((y - 0.487f + 0.016f * std::cos(angle)) / 0.082f)
                * bellOf(y - 0.487f, 0.075f) * mix(0.3f, 1.15f, back);
    auto crotch = creaseOf((y - 0.745f + 0.075f * inner) / 0.095f)
                  * bellOf(y - 0.735f, 0.06f) * inner * 1.1f;
    auto ankle = creaseOf((y - 0.155f + 0.012f * front) / 0.07f)
                 * bellOf(y - 0.155f, 0.045f) * 0.75f;

    return knee + crotch + ankle;
}

// A slice of the shoe between its top front and its lower back, in y and z.
struct ShoeRow
{
    Vec2 top;
    Vec2 bottom;
    float halfWidth;
    float exponent = 2.f;
};

const Vector<ShoeRow>& shoeRows()
{
    static const auto rows =
        Vector<ShoeRow> {{{0.097f, -0.040f}, {0.097f, 0.042f}, 0.036f},
                         {{0.084f, -0.050f}, {0.058f, 0.053f}, 0.036f},
                         {{0.076f, -0.063f}, {0.026f, 0.056f}, 0.035f, 2.2f},
                         {{0.069f, -0.080f}, {0.002f, 0.044f}, 0.035f, 2.5f},
                         {{0.061f, -0.099f}, {0.000f, 0.012f}, 0.036f, 2.8f},
                         {{0.053f, -0.122f}, {0.000f, -0.032f}, 0.039f, 2.8f},
                         {{0.046f, -0.146f}, {0.000f, -0.080f}, 0.044f, 2.8f},
                         {{0.040f, -0.170f}, {0.000f, -0.122f}, 0.046f, 2.8f},
                         {{0.036f, -0.194f}, {0.000f, -0.168f}, 0.0435f, 2.6f},
                         {{0.030f, -0.212f}, {0.002f, -0.200f}, 0.0355f, 2.4f}};
    return rows;
}

// How far a point of the torso follows the arm rather than the chest.
float shoulderAmount(const Vec3& position)
{
    return easeBetween(0.07f, 0.17f, std::abs(position.x))
           * easeBetween(1.25f, 1.36f, position.y);
}

// Cloth is drawn along the form, never in rings, and breaks where it is sewn:
// down the side, under the arm and inside the leg.
constexpr auto topWeave = Weave {radians(52.f), 18, true};
constexpr auto sleeveWeave = Weave {radians(66.f), 7};
constexpr auto trouserWeave = Weave {radians(72.f), 18, true};
constexpr auto legWeave = Weave {radians(72.f), 13};
constexpr auto shoeWeave = Weave {radians(20.f), 13};
constexpr auto headWeave = Weave {radians(58.f), 18};
constexpr auto handWeave = Weave {radians(68.f), 7};
constexpr auto digitWeave = Weave {radians(68.f), 0};
} // namespace

FigureBodyBuilder::FigureBodyBuilder(const FigureLook& lookToUse,
                                     const FigureSkeleton& skeletonToUse)
    : look(lookToUse)
    , skeleton(skeletonToUse)
{
}

void FigureBodyBuilder::buildInto(FigureBody& body)
{
    addTorsoAndHead();

    for (auto side: {Side::Left, Side::Right})
    {
        addArm(side);
        addLeg(side);
    }

    relax();
    finish(body);

    if (look.hasCuffMark)
        addCuffMark(body);
}

FigureBodyBuilder::Weights FigureBodyBuilder::only(Joint joint)
{
    auto weights = Weights {};
    weights.fill(0.f);
    weights[(int) joint] = 1.f;
    return weights;
}

FigureBodyBuilder::Weights
    FigureBodyBuilder::blend(Joint from, Joint to, float amount)
{
    auto weights = only(from);
    weights[(int) from] = 1.f - amount;
    weights[(int) to] += amount;
    return weights;
}

FigureBodyBuilder::Weights FigureBodyBuilder::torsoWeights(const Vec3& position)
{
    if (position.y < 0.96f)
        return hipWeights(position);

    if (position.y < 1.1f)
        return blend(
            Joint::Pelvis, Joint::Spine, easeBetween(0.95f, 1.1f, position.y));

    // The chin belongs to the head as much as the nape behind it to the neck.
    auto level =
        position.y - 0.35f * position.z * easeBetween(1.42f, 1.47f, position.y);

    if (level > 1.47f)
        return blend(Joint::Neck, Joint::Head, easeBetween(1.465f, 1.51f, level));

    if (level > 1.41f)
        return blend(Joint::Chest, Joint::Neck, easeBetween(1.405f, 1.475f, level));

    auto weights =
        blend(Joint::Spine, Joint::Chest, easeBetween(1.1f, 1.25f, position.y));
    auto side = position.x < 0.f ? Side::Left : Side::Right;
    auto shoulder = 0.75f * shoulderAmount(position);

    for (auto& weight: weights)
        weight *= 1.f - shoulder;

    weights[(int) jointOn(side, Joint::LeftUpperArm)] += shoulder * 0.55f;
    weights[(int) jointOn(side, Joint::LeftClavicle)] += shoulder * 0.45f;
    return weights;
}

FigureBodyBuilder::Weights FigureBodyBuilder::hipWeights(const Vec3& position)
{
    auto thighs = easeBetween(0.95f, 0.77f, position.y);

    // The seat stays with the pelvis longer than the front of the hip.
    thighs *= mix(1.f, 0.8f, easeBetween(0.f, 0.1f, position.z));

    auto right = easeBetween(-0.05f, 0.05f, position.x);
    auto weights = only(Joint::Pelvis);
    weights[(int) Joint::Pelvis] = 1.f - thighs;
    weights[(int) Joint::RightThigh] = thighs * right;
    weights[(int) Joint::LeftThigh] = thighs * (1.f - right);
    return weights;
}

int FigureBodyBuilder::addPoint(const Vec3& position,
                                const Weights& weights,
                                float relaxing)
{
    auto index = skin.size();
    skin.add({position, weights, index, index, relaxing});
    return index;
}

FigureBodyBuilder::Ring FigureBodyBuilder::ringOf(Vector<int> points,
                                                  float along) const
{
    auto ring = Ring {};
    ring.points = std::move(points);
    ring.along = along;

    for (auto index = 0; index < ring.size(); ++index)
    {
        auto next = ring.points[(index + 1) % ring.size()];
        ring.perimeter +=
            length(skin[next].position - skin[ring.points[index]].position);
    }

    return ring;
}

void FigureBodyBuilder::linkRound(const Ring& ring)
{
    for (auto index = 0; index < ring.size(); ++index)
    {
        auto point = ring.points[index];
        auto next = ring.points[(index + 1) % ring.size()];
        skin[point].nextAround = next;
        skin[next].previousAround = point;
    }
}

FigureBodyBuilder::Ring FigureBodyBuilder::addRing(const Vector<Vec3>& positions,
                                                   const Weights& weights,
                                                   float along,
                                                   float relaxing)
{
    auto points = Vector<int> {};

    for (const auto& position: positions)
        points.add(addPoint(position, weights, relaxing));

    auto ring = ringOf(points, along);
    linkRound(ring);
    return ring;
}

void FigureBodyBuilder::addBand(
    const Ring& from, const Ring& to, int segment, Part part, bool isReversed)
{
    auto corner = [&](const Ring& ring, int end)
    {
        auto size = ring.size();
        auto panel = weave.hasTwoSeams ? size / 2 : size;
        auto fromSeam = (segment - weave.seam + size) % panel + end;
        auto share = ((float) fromSeam - 0.5f * (float) panel) / (float) size;
        return Corner {ring.points[(segment + end) % size],
                       {share * ring.perimeter, ring.along}};
    };

    auto face = Face {};
    face.part = part;
    face.weave = weave;

    face.corners[0] = corner(from, 0);
    face.corners[1] = corner(from, 1);
    face.corners[2] = corner(to, 1);
    face.corners[3] = corner(to, 0);

    if (isReversed)
        std::swap(face.corners[1], face.corners[3]);

    faces.add(face);
}

void FigureBodyBuilder::joinRings(const Ring& from,
                                  const Ring& to,
                                  Part part,
                                  bool isReversed)
{
    for (auto segment = 0; segment < from.size(); ++segment)
        addBand(from, to, segment, part, isReversed);
}

void FigureBodyBuilder::closeRing(const Ring& ring,
                                  const Vec3& tip,
                                  const Weights& weights,
                                  Part part,
                                  bool isReversed)
{
    auto point = addPoint(tip, weights, 0.f);
    skin[point].previousAround = ring.points[0];
    skin[point].nextAround = ring.points[ring.size() / 2];

    auto end = Ring {};
    end.points.assign((std::size_t) ring.size(), point);
    end.along = ring.along + length(tip - skin[ring.points[0]].position);

    joinRings(ring, end, part, isReversed);
}

void FigureBodyBuilder::addTorsoAndHead()
{
    const auto& rows = torsoRows();
    auto rings = Vector<Ring> {};

    for (auto row = 0; row < rows.size(); ++row)
    {
        const auto& shape = rows[row];
        auto positions = Vector<Vec3> {};
        auto isTop = row > hemRow && row < collarRow;
        auto isHead = row > collarRow + 3;
        auto girth = isHead ? 1.f : look.girth;

        for (auto column = 0; column < torsoColumns; ++column)
        {
            auto angle = twoPi * (float) column / (float) torsoColumns;
            auto facing = std::cos(angle);
            auto depth = facing > 0.f ? shape.front : shape.back;
            auto position = Vec3 {powerOf(std::sin(angle), shape.exponent)
                                      * shape.halfWidth * girth,
                                  shape.y,
                                  -powerOf(facing, shape.exponent) * depth * girth};

            position.y += shape.tilt * position.z;

            if (isHead && facing > 0.f)
                position.z -= faceRelief(position);

            if (isTop)
                position += normalize(Vec3 {position.x, 0.f, position.z})
                            * (torsoFold(position) * deepestFold);

            position.z += shape.centre;
            positions.add(position);
        }

        auto isByArm = row >= armRow - 1 && row <= armRow + 4;
        auto ring = addRing(positions, only(Joint::Pelvis), shape.y);

        for (auto column = 0; column < torsoColumns; ++column)
        {
            auto& point = skin[ring.points[column]];
            point.weights = torsoWeights(point.position);

            if (isTop)
                point.shade = foldShade * torsoFold(point.position);
            else if (row <= hemRow)
                point.shade = -0.18f;

            auto sideways = std::abs(point.position.x);

            if (isByArm)
                point.relaxing = easeBetween(0.05f, 0.13f, sideways);
            else if (row == 0)
                point.relaxing = 0.8f;
        }

        rings.add(ring);
    }

    auto isOpening = [](int row, int column)
    {
        auto isBeside = [&](int first, int last)
        { return column >= first && column < last; };

        return row >= armRow && row < armRow + 3
               && (isBeside(armFirstColumn, armLastColumn)
                   || isBeside(torsoColumns - armLastColumn,
                               torsoColumns - armFirstColumn));
    };

    for (auto row = 0; row + 1 < rows.size(); ++row)
    {
        auto part = row < hemRow       ? Part::Trousers
                    : row <= collarRow ? Part::Top
                                       : Part::Skin;

        weave = part == Part::Skin       ? headWeave
                : part == Part::Trousers ? trouserWeave
                                         : topWeave;

        for (auto column = 0; column < torsoColumns; ++column)
            if (!isOpening(row, column))
            {
                addBand(rings[row], rings[row + 1], column, part, true);
                faces.back().isHem = row == hemRow || row == collarRow;
            }
    }

    closeRing(
        rings.back(), {0.f, 1.7f, 0.002f}, only(Joint::Head), Part::Skin, true);

    torsoFoot = rings[0];

    for (auto side: {Side::Left, Side::Right})
    {
        // Out over the shoulder, down the back, under and up the front.
        constexpr Array<Array<int, 2>, armColumns> around {{3, 6},
                                                           {3, 7},
                                                           {3, 8},
                                                           {2, 8},
                                                           {1, 8},
                                                           {0, 8},
                                                           {0, 7},
                                                           {0, 6},
                                                           {0, 5},
                                                           {0, 4},
                                                           {1, 4},
                                                           {2, 4},
                                                           {3, 4},
                                                           {3, 5}};
        auto points = Vector<int> {};

        for (const auto& place: around)
        {
            auto column = side == Side::Right ? place[1] : torsoColumns - place[1];
            points.add(rings[armRow + place[0]].points[column]);
        }

        armOpenings[(int) side] = ringOf(points, 0.f);
    }

    constexpr Array<float, 3> crotchDepth {0.062f, 0.004f, -0.052f};
    constexpr Array<float, 3> crotchHeight {0.812f, 0.800f, 0.812f};

    for (auto index = 0; index < 3; ++index)
    {
        auto position = Vec3 {0.f, crotchHeight[index], crotchDepth[index]};
        crotch[index] = addPoint(position, hipWeights(position), 0.3f);
        skin[crotch[index]].nextAround = torsoFoot.points[6];
        skin[crotch[index]].previousAround = torsoFoot.points[18];
    }
}

void FigureBodyBuilder::addArm(Side side)
{
    auto isReversed = side == Side::Left;
    auto sign = signOf(side);
    auto shoulder = shoulderOn(side);
    auto direction = skeleton.restArmDirection(side);
    auto outward = skeleton.restArmHinge(side) * sign;
    auto on = [&](Joint left) { return jointOn(side, left); };

    auto weightsAt = [&](float along)
    {
        if (along < 0.14f)
            return blend(on(Joint::LeftClavicle),
                         on(Joint::LeftUpperArm),
                         easeBetween(-0.06f, 0.08f, along));
        if (along < 0.4f)
            return blend(on(Joint::LeftUpperArm),
                         on(Joint::LeftForearm),
                         easeBetween(0.225f, 0.335f, along));
        if (along < 0.59f)
            return blend(on(Joint::LeftForearm),
                         on(Joint::LeftHand),
                         easeBetween(0.502f, 0.572f, along));

        return blend(on(Joint::LeftHand),
                     on(Joint::LeftFingers),
                     easeBetween(0.61f, 0.65f, along));
    };

    const auto& rows = armRows();
    auto rings = Vector<Ring> {};

    for (auto row = 0; row < rows.size(); ++row)
    {
        const auto& shape = rows[row];
        auto girth = row > cuffRow ? 1.f : look.girth;
        auto centre = shoulder + direction * shape.along;
        auto positions = Vector<Vec3> {};

        for (auto column = 0; column < armColumns; ++column)
        {
            auto angle = twoPi * (float) column / (float) armColumns;
            auto thick = powerOf(std::cos(angle), shape.exponent) * shape.thick;
            auto deep = powerOf(std::sin(angle), shape.exponent) * shape.deep;
            auto place = outward * (thick * girth) + Vec3 {0.f, 0.f, deep * girth};

            if (row < cuffRow)
                place += normalize(place)
                         * (sleeveFold(shape.along, angle) * deepestFold);

            positions.add(centre + place);
        }

        auto relaxing = row == 0 ? 0.8f : row == 1 ? 0.5f : row == 2 ? 0.2f : 0.f;
        auto ring =
            addRing(positions, weightsAt(shape.along), shape.along, relaxing);

        for (auto column = 0; column < armColumns && row < cuffRow; ++column)
            skin[ring.points[column]].shade =
                foldShade
                * sleeveFold(shape.along,
                             twoPi * (float) column / (float) armColumns);

        rings.add(ring);
    }

    weave = sleeveWeave;
    joinRings(armOpenings[(int) side], rings[0], Part::Top, isReversed);

    for (auto row = 0; row + 1 < rings.size(); ++row)
    {
        weave = row <= cuffRow ? sleeveWeave : handWeave;
        auto isByThumb = row >= thumbRow && row < thumbRow + 2;

        for (auto column = 0; column < armColumns; ++column)
            if (!isByThumb || column < 9 || column >= 12)
            {
                addBand(rings[row],
                        rings[row + 1],
                        column,
                        row <= cuffRow ? Part::Top : Part::Skin,
                        isReversed);
                faces.back().isHem = row == cuffRow;
            }
    }

    addThumb(side, rings);
    addFingers(side, rings.back());
}

void FigureBodyBuilder::addFingers(Side side, const Ring& knuckles)
{
    auto isReversed = side == Side::Left;
    auto alongArm = skeleton.restArmDirection(side);
    auto outward = skeleton.restArmHinge(side) * signOf(side);
    auto on = [&](Joint left) { return jointOn(side, left); };

    // The skin between two digits, back of the hand to palm.
    auto addWebbing = [&](int backColumn, int palmColumn)
    {
        auto webbing = Array<int, 2> {};

        for (auto index = 0; index < 2; ++index)
        {
            auto between = lerp(skin[knuckles.points[backColumn]].position,
                                skin[knuckles.points[palmColumn]].position,
                                (float) (index + 1) / 3.f);
            webbing[index] = addPoint(between + alongArm * 0.005f,
                                      blend(on(Joint::LeftHand),
                                            on(Joint::LeftFingers),
                                            0.6f),
                                      0.f);
            skin[webbing[index]].shade = -0.35f;
        }

        return webbing;
    };

    auto byForefinger = addWebbing(13, 8);
    auto byLittleFinger = addWebbing(1, 6);
    weave = digitWeave;

    struct Slice
    {
        float along;
        float depth;
        float deep;
        float thick;
    };

    auto addDigit = [&](const Vector<int>& points,
                        float firstAngle,
                        const Vector<Slice>& slices,
                        float tip)
    {
        auto previous = ringOf(points, 0.632f);
        auto count = previous.size();

        auto weightsAt = [&](float along)
        {
            return blend(on(Joint::LeftFingers),
                         on(Joint::LeftFingertips),
                         easeBetween(0.66f, 0.69f, along));
        };

        auto middleOf = [&](float along, float depth)
        {
            // Never quite straight: the fingertips lie toward the palm.
            return shoulderOn(side) + alongArm * along
                   - outward * ((along - 0.632f) * 0.14f)
                   + Vec3 {0.f, 0.f, depth};
        };

        for (const auto& slice: slices)
        {
            auto positions = Vector<Vec3> {};

            for (auto column = 0; column < count; ++column)
            {
                auto angle = firstAngle + twoPi * (float) column / (float) count;
                positions.add(
                    middleOf(slice.along, slice.depth)
                    + outward * (powerOf(std::cos(angle), 2.3f) * slice.thick)
                    + Vec3 {
                        0.f, 0.f, powerOf(std::sin(angle), 2.3f) * slice.deep});
            }

            auto ring = addRing(positions, weightsAt(slice.along), slice.along);
            joinRings(previous, ring, Part::Skin, isReversed);
            previous = ring;
        }

        closeRing(previous,
                  middleOf(tip, slices.back().depth),
                  only(on(Joint::LeftFingertips)),
                  Part::Skin,
                  isReversed);
    };

    auto pointsOf = [&](std::initializer_list<int> columns)
    {
        auto points = Vector<int> {};

        for (auto column: columns)
            points.add(knuckles.points[column]);

        return points;
    };

    auto forefinger = pointsOf({8, 9, 10, 11, 12, 13});
    forefinger.add(byForefinger[0]);
    forefinger.add(byForefinger[1]);

    auto middleFingers = pointsOf({13, 0, 1});
    middleFingers.add(byLittleFinger[0]);
    middleFingers.add(byLittleFinger[1]);

    for (auto column: {6, 7, 8})
        middleFingers.add(knuckles.points[column]);

    middleFingers.add(byForefinger[1]);
    middleFingers.add(byForefinger[0]);

    auto littleFinger = pointsOf({1, 2, 3, 4, 5, 6});
    littleFinger.add(byLittleFinger[1]);
    littleFinger.add(byLittleFinger[0]);

    addDigit(forefinger,
             radians(157.5f),
             {{0.650f, -0.0295f, 0.0098f, 0.0110f},
              {0.671f, -0.0290f, 0.0092f, 0.0102f},
              {0.690f, -0.0278f, 0.0082f, 0.0090f},
              {0.701f, -0.0270f, 0.0056f, 0.0062f}},
             0.7055f);

    addDigit(middleFingers,
             radians(-36.f),
             {{0.650f, -0.0005f, 0.0180f, 0.0122f},
              {0.674f, -0.0010f, 0.0172f, 0.0112f},
              {0.696f, -0.0014f, 0.0154f, 0.0097f},
              {0.709f, -0.0020f, 0.0102f, 0.0066f}},
             0.7145f);

    addDigit(littleFinger,
             radians(-22.5f),
             {{0.648f, 0.0288f, 0.0092f, 0.0104f},
              {0.664f, 0.0280f, 0.0086f, 0.0095f},
              {0.679f, 0.0268f, 0.0076f, 0.0083f},
              {0.688f, 0.0260f, 0.0052f, 0.0056f}},
             0.692f);
}

void FigureBodyBuilder::addThumb(Side side, const Vector<Ring>& handRings)
{
    constexpr Array<Array<int, 2>, thumbColumns> around {{0, 9},
                                                         {0, 10},
                                                         {0, 11},
                                                         {0, 12},
                                                         {1, 12},
                                                         {2, 12},
                                                         {2, 11},
                                                         {2, 10},
                                                         {2, 9},
                                                         {1, 9}};
    auto isReversed = side == Side::Left;
    auto points = Vector<int> {};

    for (const auto& place: around)
        points.add(handRings[thumbRow + place[0]].points[place[1]]);

    auto previous = ringOf(points, 0.f);

    auto alongArm = skeleton.restArmDirection(side);
    auto outward = skeleton.restArmHinge(side) * signOf(side);
    auto root = shoulderOn(side) + alongArm * 0.571f - outward * 0.003f
                + Vec3 {0.f, 0.f, -0.030f};
    auto direction =
        normalize(alongArm * 0.86f + Vec3 {0.f, 0.f, -0.44f} - outward * 0.3f);
    auto towardWrist = normalize(across(-alongArm, direction));
    auto towardBack = normalize(across(outward, direction));

    constexpr Array<Vec2, 4> slices {
        {0.014f, 0.0142f}, {0.031f, 0.0120f}, {0.049f, 0.0108f}, {0.062f, 0.0078f}};

    weave = digitWeave;

    auto weights = only(jointOn(side, Joint::LeftThumb));
    auto base =
        blend(jointOn(side, Joint::LeftHand), jointOn(side, Joint::LeftThumb), 0.6f);

    for (auto slice = 0; slice < slices.size(); ++slice)
    {
        auto positions = Vector<Vec3> {};

        for (auto column = 0; column < thumbColumns; ++column)
        {
            auto angle = twoPi * ((float) column - 1.5f) / (float) thumbColumns;
            positions.add(root + direction * slices[slice].x
                          + (towardWrist * std::cos(angle)
                             + towardBack * std::sin(angle))
                                * slices[slice].y);
        }

        auto ring =
            addRing(positions, slice == 0 ? base : weights, slices[slice].x);
        joinRings(previous, ring, Part::Skin, isReversed);
        previous = ring;
    }

    closeRing(previous, root + direction * 0.068f, weights, Part::Skin, isReversed);
}

void FigureBodyBuilder::addLeg(Side side)
{
    auto isReversed = side == Side::Left;
    auto sign = signOf(side);
    auto on = [&](Joint left) { return jointOn(side, left); };

    auto points = Vector<int> {};

    for (auto column = 0; column <= torsoColumns / 2; ++column)
        points.add(
            torsoFoot.points[side == Side::Right
                                 ? column
                                 : (torsoColumns - column) % torsoColumns]);

    points.add(crotch[0]);
    points.add(crotch[1]);
    points.add(crotch[2]);

    weave = legWeave;

    constexpr auto sole = 0.96f;
    auto previous = ringOf(points, sole - 0.82f);

    // Toward the other leg at zero, then round by the front.
    auto angleOf = [](int column)
    { return twoPi * (float) (column - 14) / (float) legColumns; };

    for (auto row = 0; row < legRows().size(); ++row)
    {
        const auto& shape = legRows()[row];
        auto hipToAnkle = easeBetween(0.95f, 0.05f, shape.y);
        auto centreX = sign * mix(0.086f, 0.076f, hipToAnkle);
        auto positions = Vector<Vec3> {};

        for (auto column = 0; column < legColumns; ++column)
        {
            auto angle = angleOf(column);
            auto front = std::sin(angle);
            auto depth = front > 0.f ? shape.front : shape.back;
            auto place =
                Vec3 {-sign * std::cos(angle) * shape.halfWidth * look.girth,
                      0.f,
                      -front * depth * look.girth};
            place += normalize(place) * (trouserFold(shape.y, angle) * deepestFold);
            positions.add(place + Vec3 {centreX, shape.y, shape.centre});
        }

        auto weights = blend(on(Joint::LeftShin),
                             on(Joint::LeftThigh),
                             easeBetween(0.415f, 0.535f, shape.y));

        if (shape.y < 0.2f)
            weights = blend(on(Joint::LeftFoot),
                            on(Joint::LeftShin),
                            easeBetween(0.04f, 0.13f, shape.y));

        auto relaxing = row == 0 ? 0.7f : row == 1 ? 0.35f : row == 2 ? 0.1f : 0.f;
        auto ring = addRing(positions, weights, sole - shape.y, relaxing);

        for (auto column = 0; column < legColumns; ++column)
            skin[ring.points[column]].shade =
                foldShade * trouserFold(shape.y, angleOf(column));

        if (shape.y > 0.65f)
            for (auto point: ring.points)
            {
                auto hip = hipWeights(skin[point].position);
                auto crossing = side == Side::Left ? Joint::RightThigh
                                                   : Joint::LeftThigh;
                hip[(int) on(Joint::LeftThigh)] += hip[(int) crossing];
                hip[(int) crossing] = 0.f;
                skin[point].weights = hip;
            }

        joinRings(previous, ring, Part::Trousers, isReversed);
        previous = ring;
    }

    auto along = sole - legRows().back().y;
    auto lastMiddle = Vec2 {legRows().back().y, 0.f};

    for (auto row = 0; row < shoeRows().size(); ++row)
    {
        const auto& shape = shoeRows()[row];
        auto middle = (shape.top + shape.bottom) * 0.5f;
        auto reach = (shape.top - shape.bottom) * 0.5f;
        auto positions = Vector<Vec3> {};

        for (auto column = 0; column < legColumns; ++column)
        {
            auto angle = angleOf(column);
            auto place = middle + reach * powerOf(std::sin(angle), shape.exponent);

            // Fuller toward the big toe.
            auto isInner = std::cos(angle) > 0.f;
            auto width = shape.halfWidth * (isInner ? 0.96f : 1.f);

            positions.add({sign * 0.076f
                               - sign * powerOf(std::cos(angle), shape.exponent)
                                     * width,
                           std::max(0.f, place.x),
                           place.y});
        }

        along += length(middle - lastMiddle);
        lastMiddle = middle;

        auto weights = row == 0 ? blend(on(Joint::LeftFoot),
                                        on(Joint::LeftShin),
                                        easeBetween(0.04f, 0.13f, 0.092f))
                                : blend(on(Joint::LeftFoot),
                                        on(Joint::LeftToes),
                                        easeBetween(-0.105f, -0.150f, middle.y));

        auto ring = addRing(positions, weights, along);
        auto firstFace = faces.size();
        weave = row == 0 ? legWeave : shoeWeave;
        joinRings(
            previous, ring, row == 0 ? Part::Trousers : Part::Shoes, isReversed);
        previous = ring;

        for (auto face = firstFace; face < faces.size(); ++face)
            faces[face].isHem = row == 0;
    }

    closeRing(previous,
              {sign * 0.076f, 0.015f, -0.222f},
              only(on(Joint::LeftToes)),
              Part::Shoes,
              isReversed);
}

void FigureBodyBuilder::relax()
{
    auto neighbours = Vector<Vector<int>> {};
    neighbours.resize((std::size_t) skin.size());

    for (const auto& face: faces)
        for (auto corner = 0; corner < 4; ++corner)
        {
            auto from = face.corners[corner].point;
            auto to = face.corners[(corner + 1) % 4].point;

            if (from != to)
            {
                neighbours[from].addIfNotThere(to);
                neighbours[to].addIfNotThere(from);
            }
        }

    constexpr auto passes = 7;

    for (auto pass = 0; pass < passes; ++pass)
    {
        auto before = skin;

        for (auto index = 0; index < skin.size(); ++index)
        {
            auto& point = skin[index];
            auto amount = point.relaxing * 0.5f;

            if (amount <= 0.f)
                continue;

            auto share = 1.f / (float) neighbours[index].size();
            auto middle = Vec3 {};
            auto weights = Weights {};
            weights.fill(0.f);

            for (auto other: neighbours[index])
            {
                middle += before[other].position * share;

                for (auto joint = 0; joint < jointCount; ++joint)
                    weights[joint] += before[other].weights[joint] * share;
            }

            point.position = lerp(point.position, middle, amount);

            for (auto joint = 0; joint < jointCount; ++joint)
                point.weights[joint] =
                    mix(point.weights[joint], weights[joint], amount);
        }
    }
}

Vec2 FigureBodyBuilder::marksAt(const Corner& corner, const Weave& faceWeave)
{
    auto round = corner.surface.x;
    auto along = corner.surface.y;
    auto cosine = std::cos(faceWeave.turn);
    auto sine = std::sin(faceWeave.turn);
    auto run = round * cosine + along * sine;
    auto across = along * cosine - round * sine;

    // A hand's strokes bow and drift; ruled ones would be a pattern in the cloth.
    across += 0.0028f * std::sin(run * 13.f + across * 9.f)
              + 0.0016f * std::sin(run * 31.f - across * 23.f + 1.3f);

    return {run, across};
}

// Turns every vertex's mark direction to where the surface's first axis runs.
void FigureBodyBuilder::followMarks(MeshData& mesh)
{
    auto runs = Vector<Vec3> {};
    runs.resize((std::size_t) mesh.vertices.size());

    for (auto index = 0; index + 2 < mesh.indices.size(); index += 3)
    {
        auto at = [&](int corner) { return (int) mesh.indices[index + corner]; };
        const auto& origin = mesh.vertices[at(0)];
        const auto& first = mesh.vertices[at(1)];
        const auto& second = mesh.vertices[at(2)];

        auto turnA = first.surface - origin.surface;
        auto turnB = second.surface - origin.surface;
        auto area = turnA.x * turnB.y - turnA.y * turnB.x;
        auto run = (first.position - origin.position) * turnB.y
                   - (second.position - origin.position) * turnA.y;

        for (auto corner = 0; corner < 3; ++corner)
            runs[at(corner)] += area < 0.f ? -run : run;
    }

    for (auto index = 0; index < mesh.vertices.size(); ++index)
    {
        auto& vertex = mesh.vertices[index];
        auto run = across(runs[index], vertex.normal);

        if (lengthSquared(run) > 1.e-14f)
            vertex.markDirection = normalize(run);
    }
}

void FigureBodyBuilder::finish(FigureBody& body)
{
    auto scale = skeleton.scale();
    constexpr auto partCount = 4;

    // Faces shade as one surface only within a part, and a hem on its own.
    auto surfaceOf = [](const Face& face)
    { return (int) face.part + (face.isHem ? partCount : 0); };

    auto normals = Vector<Vec3> {};
    normals.resize((std::size_t) (skin.size() * partCount * 2));

    auto normalOf = [&](int point, int surface) -> Vec3&
    { return normals[point * partCount * 2 + surface]; };

    for (const auto& face: faces)
    {
        auto position = [&](int corner)
        { return skin[face.corners[corner].point].position; };

        auto area =
            cross(position(2) - position(0), position(3) - position(1)) * 0.5f;

        for (auto corner = 0; corner < 4; ++corner)
        {
            auto isRepeated = face.corners[corner].point
                              == face.corners[(corner + 3) % 4].point;
            if (!isRepeated)
                normalOf(face.corners[corner].point, surfaceOf(face)) += area;
        }
    }

    constexpr Array<Medium, 4> mediums {
        Medium::Skin, Medium::Cloth, Medium::Cloth, Medium::Cloth};
    auto tones = Array<float, 4> {
        look.skinTone, look.topTone, look.trouserTone, look.shoeTone};

    using Key = std::tuple<int, int, float, float>;
    auto known = std::map<Key, std::uint32_t> {};

    auto vertexFor = [&](const Corner& corner, const Face& face, int surface)
    {
        auto part = face.part;
        auto marks = marksAt(corner, face.weave);
        auto key = Key {corner.point, surface, marks.x, marks.y};
        auto found = known.find(key);

        if (found != known.end())
            return found->second;

        const auto& point = skin[corner.point];
        auto normal = normalize(normalOf(corner.point, surface));
        auto round = across(skin[point.nextAround].position
                                - skin[point.previousAround].position,
                            normal);

        auto vertex = MeshVertex {};
        vertex.position = point.position * scale;
        vertex.normal = normal;
        vertex.markDirection = lengthSquared(round) > 1.e-10f
                                   ? normalize(round)
                                   : anyPerpendicular(normal);
        vertex.surface = marks * scale;
        vertex.tone = clamp01(tones[(int) part] * (1.f + point.shade));
        vertex.mediumId = (std::uint32_t) mediums[(int) part];
        vertex.objectId = look.objectId;

        auto influence = FigureBody::Influence {};
        auto weights = point.weights;
        auto sum = 0.f;
        influence.count = 0;
        influence.joints.fill(0);
        influence.weights.fill(0.f);

        for (auto slot = 0; slot < 4; ++slot)
        {
            auto heaviest = 0;

            for (auto joint = 1; joint < jointCount; ++joint)
                if (weights[joint] > weights[heaviest])
                    heaviest = joint;

            if (weights[heaviest] < 0.01f)
                break;

            influence.joints[slot] = (std::uint8_t) heaviest;
            influence.weights[slot] = weights[heaviest];
            sum += weights[heaviest];
            weights[heaviest] = 0.f;
            ++influence.count;
        }

        for (auto& weight: influence.weights)
            weight /= sum;

        body.influences.add(influence);

        auto index = body.rest.addVertex(vertex);
        known.emplace(key, index);
        return index;
    };

    for (const auto& face: faces)
    {
        const auto& corners = face.corners;
        auto at = [&](int corner)
        { return vertexFor(corners[corner], face, surfaceOf(face)); };

        auto addIfWhole = [&](int a, int b, int c)
        {
            if (corners[a].point != corners[b].point
                && corners[b].point != corners[c].point
                && corners[c].point != corners[a].point)
                body.rest.addTriangle(at(a), at(b), at(c));
        };

        addIfWhole(0, 1, 2);
        addIfWhole(0, 2, 3);
    }

    followMarks(body.rest);
}

void FigureBodyBuilder::addCuffMark(FigureBody& body)
{
    auto side = Side::Left;
    auto shoulder = skeleton.restPosition(jointOn(side, Joint::LeftUpperArm));
    auto direction = skeleton.restArmDirection(side);
    auto outward = skeleton.restArmHinge(side) * signOf(side);
    auto scale = skeleton.scale();

    // On the back of the sleeve, where whoever follows can see it.
    auto onSleeve = [&](float along, float angle)
    {
        auto swell = 0.0008f + easeBetween(0.48f, 0.505f, along) * 0.0013f;
        auto thick = (0.0275f * look.girth + swell) * std::cos(angle);
        auto deep = (0.0305f * look.girth + swell) * std::sin(angle);
        return shoulder
               + (direction * along + outward * thick + Vec3 {0.f, 0.f, deep})
                     * scale;
    };

    constexpr auto middle = 0.75f;
    constexpr auto radius = 0.0019f;
    auto style = SurfaceStyle {0.06f, Medium::Cloth, look.objectId};
    auto mark = MeshData {};

    addTube(mark,
            {onSleeve(0.504f, middle), onSleeve(0.480f, middle)},
            radius * scale,
            6,
            style);

    for (auto turn: {-1.f, 1.f})
        addTube(mark,
                {onSleeve(0.481f, middle),
                 onSleeve(0.468f, middle + turn * 0.24f),
                 onSleeve(0.452f, middle + turn * 0.42f)},
                radius * scale,
                6,
                style);

    auto influence = FigureBody::Influence {};
    influence.joints.fill((std::uint8_t) jointOn(side, Joint::LeftForearm));
    influence.weights.fill(0.f);
    influence.weights[0] = 1.f;

    for (auto vertex = 0; vertex < mark.vertices.size(); ++vertex)
        body.influences.add(influence);

    body.rest.append(mark);
}
} // namespace MissingFigure
