#include "BirdModel.h"

#include "BirdShape.h"
#include "BirdSkinBuilder.h"

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
using namespace BirdShape;

namespace
{
// The right wing's middle line, bent; a point goes with the place on it that it is
// abreast of. Lengths are for a bird of length 1.
class WingBend
{
public:
    explicit WingBend(const BirdPose& pose)
    {
        auto place = Vec3 {hinge, wingHeight, wingAxis};

        for (auto index = 0; index < count; ++index)
        {
            auto& node = nodes[index];
            node = nodeAt(pose, hinge + spacing * (float) index);

            // By the direction halfway along each piece.
            auto halfway = nodeAt(pose, hinge + spacing * ((float) index + 0.5f));
            node.place = place;
            place += halfway.out * spacing;
        }
    }

    Vec3 operator()(const Vec3& rest) const
    {
        if (rest.x <= hinge)
            return rest;

        auto along = std::min((rest.x - hinge) / spacing, (float) count - 1.001f);
        auto index = (int) along;
        auto share = along - (float) index;
        const auto& from = nodes[index];
        const auto& to = nodes[index + 1];

        auto up = rest.y - wingHeight;
        auto aft = rest.z - wingAxis;
        return lerp(from.place, to.place, share) + lerp(from.up, to.up, share) * up
               + lerp(from.aft, to.aft, share) * aft;
    }

private:
    struct Node
    {
        Vec3 place;
        Vec3 out;
        Vec3 up;
        Vec3 aft;
    };

    static Node nodeAt(const BirdPose& pose, float out)
    {
        auto lift = pose.shoulderLift * smooth(hinge, elbow, out)
                    + pose.handLift * smooth(0.27f, 0.55f, out)
                    + pose.tipLift * smooth(0.5f, 0.92f, out);
        auto sweep = pose.handSweep * smooth(0.24f, 0.6f, out);
        auto twist = pose.twist * smooth(0.15f, 0.9f, out);

        auto turned = Quat::fromAxisAngle({0.f, 0.f, 1.f}, lift)
                      * Quat::fromAxisAngle({0.f, 1.f, 0.f}, -sweep)
                      * Quat::fromAxisAngle({1.f, 0.f, 0.f}, twist);

        auto node = Node {};
        node.out = turned * Vec3 {1.f, 0.f, 0.f};
        node.up = turned * Vec3 {0.f, 1.f, 0.f};
        node.aft = turned * Vec3 {0.f, 0.f, 1.f};
        return node;
    }

    static constexpr int count = 64;
    static constexpr float spacing = 0.92f / (float) (count - 1);

    Array<Node, count> nodes;
};

Vec3 bodyBent(Vec3 rest, const BirdPose& pose)
{
    auto along = rest.z + middle;
    rest.y += pose.neckLift * (1.f - smooth(0.08f, 0.42f, along))
              + pose.tailLift * smooth(0.72f, 1.f, along);
    return rest;
}

Vec3 wingBent(const Vec3& rest, const WingBend& bend)
{
    if (rest.x >= 0.f)
        return bend(rest);

    auto bent = bend({-rest.x, rest.y, rest.z});
    return {-bent.x, bent.y, bent.z};
}

struct AnchorPlace
{
    Vec3 rest;
    bool isOnWing = false;
};

AnchorPlace restOf(BirdAnchor anchor)
{
    auto axis = [](float along)
    {
        return AnchorPlace {
            (bodyPoint(along, halfPi) + bodyPoint(along, -halfPi)) * 0.5f};
    };

    auto wing = [](const Vec3& place, bool isLeft) {
        return AnchorPlace {{isLeft ? -place.x : place.x, place.y, place.z}, true};
    };

    auto foot = [](float side)
    { return AnchorPlace {{side * 0.014f, -0.004f, 0.8f - middle}}; };

    constexpr auto shoulderPlace = Vec3 {hinge, wingHeight, wingAxis};
    constexpr auto elbowPlace = Vec3 {elbow, wingHeight, wingAxis};
    constexpr auto wristPlace = Vec3 {wrist, wingHeight, wingAxis - 0.04f};

    switch (anchor)
    {
        case BirdAnchor::BeakTip:
            return axis(0.f);
        case BirdAnchor::Head:
            return axis(0.09f);
        case BirdAnchor::NeckRoot:
            return axis(0.38f);
        case BirdAnchor::LeftShoulder:
        case BirdAnchor::RightShoulder:
            return wing(shoulderPlace, anchor == BirdAnchor::LeftShoulder);
        case BirdAnchor::LeftElbow:
        case BirdAnchor::RightElbow:
            return wing(elbowPlace, anchor == BirdAnchor::LeftElbow);
        case BirdAnchor::LeftWrist:
        case BirdAnchor::RightWrist:
            return wing(wristPlace, anchor == BirdAnchor::LeftWrist);
        case BirdAnchor::LeftWingTip:
        case BirdAnchor::RightWingTip:
            return wing(trailingEdge(0.97f), anchor == BirdAnchor::LeftWingTip);
        case BirdAnchor::TailRoot:
            return axis(0.82f);
        case BirdAnchor::TailTip:
            return axis(1.f);
        case BirdAnchor::LeftFoot:
            return foot(-1.f);
        case BirdAnchor::RightFoot:
            return foot(1.f);
    }

    return {};
}
} // namespace

BirdLook BirdLook::dark(std::uint32_t objectId)
{
    return {.featherTone = 0.16f,
            .cutTone = 0.95f,
            .beakTone = 0.34f,
            .eyeRingTone = 1.f,
            .objectId = objectId};
}

BirdLook BirdLook::light(std::uint32_t objectId)
{
    return {.objectId = objectId};
}

BirdModel::BirdModel(const BirdLook& look)
    : appearance(look)
    , rest(BirdSkinBuilder {look}.build())
{
    for (auto& point: rest.points)
        point *= look.length;

    for (auto& vertex: rest.vertices)
        vertex.surface *= look.length;
}

void BirdModel::deform(const BirdPose& pose, MeshData& mesh) const
{
    if (mesh.vertices.size() != rest.vertices.size()
        || mesh.indices.size() != rest.indices.size())
    {
        mesh.vertices.resize(rest.vertices.size());
        mesh.indices = rest.indices;
    }

    auto bend = WingBend {pose};
    auto size = appearance.length;

    auto placeOf = [&](int point)
    {
        auto place = rest.points[point] / size;
        return (rest.wingShares[point] > 0.f ? wingBent(place, bend)
                                             : bodyBent(place, pose))
               * size;
    };

    for (auto index = 0; index < rest.vertices.size(); ++index)
    {
        const auto& from = rest.vertices[index];
        auto& to = mesh.vertices[index];
        to.position = placeOf(from.point);
        to.normal = {};
        to.markDirection = placeOf(from.after) - placeOf(from.before);
        to.surface = from.surface;
        to.tone = from.tone;
        to.mediumId = (std::uint32_t) Medium::Woodcut;
        to.objectId = appearance.objectId;
    }

    // Every face counts by its area, for all the vertices that share the normal.
    for (auto index = 0; index < rest.indices.size(); index += 3)
    {
        auto a = (int) rest.indices[index];
        auto b = (int) rest.indices[index + 1];
        auto c = (int) rest.indices[index + 2];
        const auto& corner = mesh.vertices[a].position;
        auto facing = cross(mesh.vertices[b].position - corner,
                            mesh.vertices[c].position - corner);

        for (auto vertex: {a, b, c})
            mesh.vertices[rest.vertices[vertex].normalOwner].normal += facing;
    }

    for (auto index = 0; index < rest.vertices.size(); ++index)
    {
        auto& vertex = mesh.vertices[index];
        auto owner = rest.vertices[index].normalOwner;

        // An owner comes before those it lends to.
        vertex.normal = owner == index ? normalize(vertex.normal)
                                       : mesh.vertices[owner].normal;

        auto across = vertex.normal * dot(vertex.markDirection, vertex.normal);
        auto along = vertex.markDirection - across;
        auto isClear = length(along) > 1.e-5f * size;
        vertex.markDirection =
            isClear ? normalize(along) : anyPerpendicular(vertex.normal);
    }
}

MeshData BirdModel::meshAt(const BirdPose& pose) const
{
    auto mesh = MeshData {};
    deform(pose, mesh);
    return mesh;
}

Vec3 BirdModel::pointAt(int point, const BirdPose& pose) const
{
    auto place = rest.points[point] / appearance.length;
    return (rest.wingShares[point] > 0.f ? wingBent(place, WingBend {pose})
                                         : bodyBent(place, pose))
           * appearance.length;
}

Vec3 BirdModel::anchor(BirdAnchor anchor, const BirdPose& pose) const
{
    auto place = restOf(anchor);
    return (place.isOnWing ? wingBent(place.rest, WingBend {pose})
                           : bodyBent(place.rest, pose))
           * appearance.length;
}
} // namespace MissingFigure
