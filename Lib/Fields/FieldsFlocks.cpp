#include "FieldsFlocks.h"

#include "FieldMarks.h"
#include "FieldsInk.h"
#include "FieldsLayout.h"

#include <Core/SceneLight.h>

#include <algorithm>
#include <cmath>
#include <iterator>
#include <map>

namespace MissingFigure
{
namespace
{
// Of a tile's fill, and of what is drawn in it.
struct TileInks
{
    float fill = fieldsGrey;
    float mark = fieldsBlack;

    // Times the width furrows are drawn with on a plain field.
    float furrows = 0.f;
};

struct TileStage
{
    float depth = 0.f;
    float tilt = 0.f;
    TileInks inks;
};

// By middle level, from 1; light and dark by turns. Each is nearer than the one
// before by about the same factor, so that tiles shrink evenly from a field to a
// bird on their way to the eye.
constexpr TileStage stages[] = {{211.f, 2.5f, {fieldsGrey, fieldsPaper, 0.35f}},
                                {225.f, 5.f, {fieldsGrey, fieldsBlack, 1.7f}},
                                {165.f, 14.f, {fieldsGrey, fieldsPaper, 0.9f}},
                                {105.f, 26.f, {fieldsGrey, fieldsBlack, 2.f}},
                                {62.f, 36.f, {fieldsPaper, fieldsBlack, 1.f}},
                                {36.f, 44.f, {fieldsBlack, fieldsGrey, 1.1f}},
                                {22.f, 50.f, {fieldsPaper, fieldsBlack, 0.f}},
                                {15.f, 50.f, {fieldsBlack, fieldsPaper, 0.f}},
                                {13.f, 50.f, {fieldsPaper, fieldsBlack, 0.f}},
                                {12.f, 50.f, {fieldsBlack, fieldsPaper, 0.f}}};

const TileStage& stageAt(int middleLevel)
{
    return stages[std::clamp(middleLevel - 1, 0, (int) std::size(stages) - 1)];
}

// The way a tile or a bird shows its back.
Vec3 outwardAt(float tilt)
{
    return {0.f, std::cos(tilt), std::sin(tilt)};
}

float distanceToSegment(const Vec2& point, const Vec2& from, const Vec2& to)
{
    auto along = to - from;
    auto share = std::clamp(
        dot(point - from, along) / std::max(dot(along, along), 1.e-12f), 0.f, 1.f);
    return length(point - from - along * share);
}
} // namespace

FieldsTilePose FieldsTilePose::atLevel(int middleLevel)
{
    const auto& stage = stageAt(middleLevel);
    return {stage.depth, radians(stage.tilt)};
}

// Cuts one tile: a back and a belly over its outline, and the wall between them.
class FieldsFlocks::TileCutter
{
public:
    TileCutter(FieldsFlocks& flocksToUse,
               const FieldAddress& address,
               std::uint32_t objectId)
        : flocks(flocksToUse)
        , tile(fieldsLattice().tiling().tile(address))
        , middleLevel(FieldTiling::middleLevel(address))
        , pose(FieldsTilePose::atLevel(middleLevel))
        , outward(outwardAt(pose.tilt))
    {
        auto middle = (tile.beak + tile.tail) * 0.5f;
        planeOffset = pose.depth * dot(rayAt(middle), outward);
        unit = FieldsLattice::rowHeight / fieldsRowScale() * pose.depth;

        // A clod of the field under a flat top, then a body round on both sides.
        auto grown = smoothRamp(0.1f, 0.95f, tile.progress);
        backRoundness = 0.1f * grown;
        bellyRoundness = std::lerp(0.16f, 0.1f, grown);
        wall = std::lerp(0.045f, 0.014f, grown);
        lift = 0.24f * grown;
        beat = 0.11f * smoothRamp(0.35f, 0.95f, tile.progress);

        vertex.markDirection = {1.f, 0.f, 0.f};
        vertex.mediumId = (std::uint32_t) Medium::Paper;
        vertex.objectId = objectId;
    }

    void cut()
    {
        auto inks = stageAt(middleLevel).inks;
        auto isBird = tile.progress > 0.55f;

        // Grey underneath, to be told from both skies, but for the black birds: a
        // field with the plough's black through it, a white bird with its feathers.
        auto isBlack = isBird && !tile.isLight();
        auto under = TileInks {.fill = isBlack ? fieldsBlack : fieldsGrey,
                               .mark = isBlack ? fieldsPaper : fieldsBlack,
                               .furrows = isBird ? 0.f : 2.2f};

        addSide(inks.fill, Side::Back);
        addSide(under.fill, Side::Belly);
        addWall();
        addMarks(inks, Side::Back);
        addMarks(under, Side::Belly);
    }

private:
    enum class Side
    {
        Back,
        Belly
    };

    // Picture heights to metres, one metre deep.
    static float fieldsRowScale()
    {
        return 1.f / (fieldsRay({0.5f, 0.f}).y - fieldsRay({0.5f, 1.f}).y);
    }

    static Vec3 rayAt(const Vec2& drawn)
    {
        return fieldsRay(fieldsLattice().toPicture(drawn));
    }

    float inside(const Vec2& drawn) const
    {
        auto nearest = 1.f;
        auto count = tile.outline.size();

        for (auto index = 0; index < count; ++index)
            nearest = std::min(nearest,
                               distanceToSegment(drawn,
                                                 tile.outline[index],
                                                 tile.outline[(index + 1) % count]));

        return nearest;
    }

    // Flat ink whichever way the tile hangs: undoes the renderer's light from
    // straight above.
    void setInk(float value, Side side)
    {
        vertex.normal = side == Side::Back ? outward : outward * -1.f;
        auto facing = dot(vertex.normal, fieldsTowardLight);
        auto wrapped = facing * 0.5f + 0.5f;
        auto reached = wrapped * (1.5f - wrapped * 0.5f)
                       + std::max(-facing, 0.f) * 0.07f;

        // Paper with something to spare, so that neighbours close by leave no gray
        // on it.
        auto wanted = value == fieldsPaper ? 1.3f : value;
        vertex.tone = wanted / std::lerp(SceneLight {}.shadowLevel, 1.f, reached);
    }

    // `lifted` is in rows of the lattice, off the side it lies on.
    std::uint32_t add(const Vec2& drawn, Side side, float depthInside, float lifted)
    {
        auto joint = Joint {};
        joint.ray = rayAt(drawn);

        auto rounding = std::min(depthInside / 0.13f, 1.f);
        rounding = (side == Side::Back ? backRoundness : bellyRoundness)
                   * std::sqrt(rounding * (2.f - rounding));

        auto outOnWing = drawn.y * 2.f - (float) middleLevel;
        auto raised = outOnWing * outOnWing;
        auto toward = lift * raised;
        toward += side == Side::Back ? rounding + lifted : -wall - rounding - lifted;

        joint.depth = planeOffset / dot(joint.ray, outward) - unit * toward;
        joint.beat = unit * beat * raised;
        joint.phase =
            1.3f * (float) tile.address.column + 0.9f * (float) middleLevel;
        joint.tile = (int) (vertex.objectId - firstObject);

        flocks.joints.add(joint);
        vertex.surface = drawn * unit;
        return flocks.tileMesh.addVertex(vertex);
    }

    void addTriangle(std::uint32_t a, std::uint32_t b, std::uint32_t c, Side side)
    {
        if (side == Side::Back)
            flocks.tileMesh.addTriangle(a, b, c);
        else
            flocks.tileMesh.addTriangle(a, c, b);
    }

    // Edges across the tile are parted in the middle, which is where it is thickest.
    void addSide(float value, Side side)
    {
        setInk(value, side);
        auto count = tile.outline.size();
        auto triangles = triangulateField(tile.outline);
        auto first = (std::uint32_t) flocks.tileMesh.vertices.size();
        auto middles = std::map<std::pair<int, int>, std::uint32_t> {};

        for (const auto& point: tile.outline)
            add(point, side, 0.f, 0.f);

        auto isOutline = [&](int a, int b)
        { return (a + 1) % count == b || (b + 1) % count == a; };

        auto middleOf = [&](int a, int b)
        {
            auto key = std::pair {std::min(a, b), std::max(a, b)};

            if (auto found = middles.find(key); found != middles.end())
                return found->second;

            auto point = (tile.outline[a] + tile.outline[b]) * 0.5f;
            auto index = add(point, side, inside(point), 0.f);
            middles[key] = index;
            return index;
        };

        for (auto corner = 0; corner < triangles.size(); corner += 3)
        {
            // Round the triangle with the middles of its inner edges, each of which
            // may start the fan.
            auto ring = Vector<std::uint32_t> {};
            auto start = 0;

            for (auto edge = 0; edge < 3; ++edge)
            {
                auto a = triangles[corner + edge];
                auto b = triangles[corner + (edge + 1) % 3];
                ring.add(first + (std::uint32_t) a);

                if (!isOutline(a, b))
                {
                    start = ring.size();
                    ring.add(middleOf(a, b));
                }
            }

            for (auto step = 1; step + 1 < ring.size(); ++step)
                addTriangle(ring[start],
                            ring[(start + step) % ring.size()],
                            ring[(start + step + 1) % ring.size()],
                            side);
        }
    }

    // Edge on from the reference eye.
    void addWall()
    {
        setInk(fieldsBlack, Side::Belly);
        auto count = tile.outline.size();
        auto first = (std::uint32_t) flocks.tileMesh.vertices.size();

        for (const auto& point: tile.outline)
        {
            add(point, Side::Back, 0.f, 0.f);
            add(point, Side::Belly, 0.f, 0.f);
        }

        for (auto index = 0; index < count; ++index)
        {
            auto here = first + 2u * (std::uint32_t) index;
            auto next = first + 2u * (std::uint32_t) ((index + 1) % count);
            flocks.tileMesh.addTriangle(here, here + 1, next + 1);
            flocks.tileMesh.addTriangle(here, next + 1, next);
        }
    }

    void addMarks(const TileInks& inks, Side side)
    {
        const auto& lattice = fieldsLattice().tiling().lattice();
        setInk(inks.mark, side);

        if (inks.furrows > 0.f)
        {
            // The print keeps its furrows longer than the outline keeps its field.
            auto ploughed = tile;
            ploughed.progress = 0.f;

            for (auto furrow: fieldFurrows(ploughed, lattice))
            {
                furrow.width *= inks.furrows;
                addStroke(furrow, side);
            }
        }

        // Those at the sides are birds a little sooner.
        auto marked = tile;
        marked.progress += tile.address.column != 0 ? 0.2f : 0.f;

        for (const auto& feather: featherLines(marked, lattice))
            addStroke(feather, side);

        if (auto eye = fieldEye(marked, lattice); eye.radius > 0.f)
            addEye(eye, side);
    }

    void addStroke(const FieldStroke& stroke, Side side)
    {
        constexpr auto pieces = 6;
        auto along = stroke.to - stroke.from;
        auto aside =
            Vec2 {-along.y, along.x} * (0.5f * stroke.width / length(along));
        auto first = (std::uint32_t) flocks.tileMesh.vertices.size();

        for (auto piece = 0; piece <= pieces; ++piece)
        {
            auto share = (float) piece / (float) pieces;
            auto swell = std::min({share * 5.f, (1.f - share) * 5.f, 1.f});
            auto middle = stroke.from + along * share;

            for (auto to: {-1.f, 1.f})
            {
                auto place = middle + aside * (to * swell);
                add(place, side, inside(place), markLift);
            }
        }

        for (auto piece = 0u; piece < pieces; ++piece)
        {
            auto here = first + 2u * piece;
            addTriangle(here, here + 2, here + 3, side);
            addTriangle(here, here + 3, here + 1, side);
        }
    }

    void addEye(const FieldEye& eye, Side side)
    {
        constexpr auto corners = 14u;
        auto middle = add(eye.centre, side, inside(eye.centre), markLift);

        for (auto corner = 0u; corner < corners; ++corner)
        {
            auto angle = twoPi * (float) corner / (float) corners;
            auto place = eye.centre
                         + Vec2 {std::cos(angle), std::sin(angle)} * eye.radius;
            add(place, side, inside(place), markLift);
        }

        for (auto corner = 0u; corner < corners; ++corner)
            addTriangle(middle,
                        middle + 1 + corner,
                        middle + 1 + (corner + 1) % corners,
                        side);
    }

    static constexpr auto markLift = 0.006f;

    FieldsFlocks& flocks;
    FieldTile tile;
    int middleLevel;
    FieldsTilePose pose;
    Vec3 outward;
    MeshVertex vertex;

    // Of the tile's plane from the eye.
    float planeOffset = 0.f;

    // Metres to a row of the lattice at this depth, which the rest are shares of.
    float unit = 0.f;
    float backRoundness = 0.f;
    float bellyRoundness = 0.f;
    float wall = 0.f;
    float lift = 0.f;
    float beat = 0.f;
};

const Vector<FieldAddress>& FieldsFlocks::tiles()
{
    static const auto addresses = []
    {
        auto result = Vector<FieldAddress> {};

        // From the one light field in the middle, dark ones lead only to the left
        // and light ones only to the right.
        result.add({0, 0, FieldColour::Light});

        for (auto row = 1; row <= 5; ++row)
        {
            result.add({-1, row, FieldColour::Dark});
            result.add({0, row, FieldColour::Dark});

            if (row < 5)
            {
                result.add({0, row, FieldColour::Light});
                result.add({1, row, FieldColour::Light});
            }
        }

        return result;
    }();

    return addresses;
}

const Vector<FieldsFlocks::FreeBird>& FieldsFlocks::freeBirds()
{
    static const auto birds =
        Vector<FreeBird> {{false, {0.048f, 0.203f}, 11.05f, 32.f, 0.147f, 0.1f},
                          {false, {0.207f, 0.122f}, 12.5f, 20.f, 0.13f, 0.06f},
                          {false, {0.203f, 0.288f}, 14.f, 20.f, 0.13f, 0.16f},
                          {true, {0.954f, 0.203f}, 11.05f, 32.f, 0.147f, 0.12f},
                          {true, {0.803f, 0.122f}, 12.5f, 20.f, 0.13f, 0.18f},
                          {true, {0.803f, 0.288f}, 14.f, 20.f, 0.13f, 0.08f}};

    return birds;
}

BirdLook FieldsFlocks::lookOf(const FreeBird& bird, std::uint32_t objectId)
{
    auto look = bird.isLight ? BirdLook::light(objectId) : BirdLook::dark(objectId);
    auto width = fieldsRay({1.f, 0.f}).x - fieldsRay({0.f, 0.f}).x;
    look.length = bird.lengthSeen * width * bird.depth;
    return look;
}

BirdPose FieldsFlocks::poseOf(const FreeBird& bird, float seconds)
{
    return birdPoseAt(seconds + bird.beats * birdBeatSeconds, bird.effort);
}

Frame FieldsFlocks::placeOf(const FreeBird& bird,
                            const BirdModel& model,
                            const BirdPose& pose)
{
    auto beak = fieldsReferenceCamera().frame.position
                + fieldsRay(bird.beakSeen) * bird.depth;
    auto frame = Frame::fromUpAndForward({},
                                         outwardAt(radians(bird.bank)),
                                         {bird.isLight ? 1.f : -1.f, 0.f, 0.f});
    auto held = frame.directionToWorld(model.anchor(BirdAnchor::BeakTip, pose));
    return frame.movedTo(beak - held);
}

FieldsFlocks::FieldsFlocks()
    : eye(fieldsReferenceCamera().frame.position)
{
    auto objectId = firstObject;

    for (const auto& address: tiles())
        TileCutter {*this, address, objectId++}.cut();

    for (const auto& bird: freeBirds())
        models.add(BirdModel {lookOf(bird, objectId++)});

    measureTiles();
    measureBirds();
}

Vector<MeshData> FieldsFlocks::meshes(float seconds) const
{
    auto result = Vector<MeshData> {};
    result.add(tileMesh);

    for (auto bird = 0; bird < models.size(); ++bird)
        result.add(MeshData {});

    pose(seconds, result);
    return result;
}

Vec3 FieldsFlocks::Reach::toLocal(const Vec3& world) const
{
    auto away = world - centre;
    auto along = Vec3 {0.f, -outward.z, outward.y};
    return {away.x, dot(away, outward), dot(away, along)};
}

void FieldsFlocks::Reach::include(const Vec3& world)
{
    auto local = toLocal(world);
    low = {std::min(low.x, local.x),
           std::min(low.y, local.y),
           std::min(low.z, local.z)};
    high = {std::max(high.x, local.x),
            std::max(high.y, local.y),
            std::max(high.z, local.z)};
}

float FieldsFlocks::Reach::shareNear(const Vec3& place) const
{
    // From this much farther off than it has to, so that it takes its time.
    auto early = std::clamp(0.35f * std::max(high.x - low.x, high.z - low.z),
                            6.f,
                            12.f);
    auto local = toLocal(place);
    auto share = 0.f;

    // A box this much smaller is still beyond the place on one of its axes.
    auto addAxis = [&](float at, float least, float most)
    {
        auto extent = at < 0.f ? -least : most;
        share = std::max(share, (std::abs(at) - clearance) / (extent + early));
    };

    addAxis(local.x, low.x, high.x);
    addAxis(local.y, low.y, high.y);
    addAxis(local.z, low.z, high.z);
    return std::min(share, 1.f);
}

Vec3 FieldsFlocks::jointAt(const Joint& joint, float beaten) const
{
    return eye + joint.ray * (joint.depth - joint.beat * beaten);
}

void FieldsFlocks::measureTiles()
{
    for (const auto& address: tiles())
    {
        auto level = FieldTiling::middleLevel(address);
        auto reach = Reach {};
        auto count = 0.f;

        for (const auto& joint: joints)
        {
            if (joint.tile != reaches.size())
                continue;

            reach.centre += jointAt(joint, 0.f);
            count += 1.f;
        }

        reach.centre = reach.centre / count;
        reach.outward = outwardAt(FieldsTilePose::atLevel(level).tilt);

        // The first has hardly left its field, and lies down in it again.
        if (level == 1)
        {
            constexpr auto sunk = 0.3f;
            auto place = Vec2 {reach.centre.x, reach.centre.z};
            reach.centre.y = fieldsLayout().heightAt(place) - sunk;
        }

        for (const auto& joint: joints)
        {
            if (joint.tile != reaches.size())
                continue;

            for (auto beaten: {-1.f, 1.f})
                reach.include(jointAt(joint, beaten));
        }

        reaches.add(reach);
    }
}

void FieldsFlocks::measureBirds()
{
    constexpr auto moments = 12;

    for (auto index = 0; index < models.size(); ++index)
    {
        const auto& bird = freeBirds()[index];
        auto reach = Reach {};
        reach.centre =
            placeOf(bird, models[index], poseOf(bird, 0.f)).position;

        for (auto moment = 0; moment < moments; ++moment)
        {
            auto pose =
                poseOf(bird, birdBeatSeconds * (float) moment / (float) moments);
            auto frame = placeOf(bird, models[index], pose);

            for (const auto& vertex: models[index].meshAt(pose).vertices)
                reach.include(frame.pointToWorld(vertex.position));
        }

        reaches.add(reach);
    }
}

Vector<float> FieldsFlocks::sharesNear(const Vector<Vec3>& places) const
{
    auto shares = Vector<float> {};

    for (const auto& reach: reaches)
    {
        auto share = 1.f;

        for (const auto& place: places)
            share = std::min(share, reach.shareNear(place));

        shares.add(share);
    }

    return shares;
}

void FieldsFlocks::pose(float seconds,
                        Vector<MeshData>& meshes,
                        const Vector<float>& shares) const
{
    // Slower than a bird's, as they are larger.
    constexpr auto beatSeconds = 2.4f;
    auto turn = twoPi * seconds / beatSeconds;

    for (auto index = 0; index < joints.size(); ++index)
    {
        const auto& joint = joints[index];
        auto beaten = joint.beat > 0.f ? std::sin(turn + joint.phase) : 0.f;
        auto place = jointAt(joint, beaten);

        if (!shares.empty() && shares[joint.tile] < 1.f)
            place = lerp(reaches[joint.tile].centre, place, shares[joint.tile]);

        meshes[0].vertices[index].position = place;
    }

    for (auto bird = 0; bird < models.size(); ++bird)
    {
        auto& mesh = meshes[bird + 1];
        models[bird].deform(poseOf(freeBirds()[bird], seconds), mesh);

        if (shares.empty() || shares[tiles().size() + bird] == 1.f)
            continue;

        for (auto& vertex: mesh.vertices)
            vertex.position = vertex.position * shares[tiles().size() + bird];
    }
}

Vector<MeshInstance> FieldsFlocks::instances(float seconds) const
{
    auto result = Vector<MeshInstance> {};
    result.add({0, {}});

    for (auto index = 0; index < models.size(); ++index)
    {
        const auto& bird = freeBirds()[index];
        result.add(
            {index + 1, placeOf(bird, models[index], poseOf(bird, seconds))});
    }

    return result;
}
} // namespace MissingFigure
