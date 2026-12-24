#include "FormsPlace.h"

#include <Figures/Curves.h>

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
namespace
{
constexpr auto stripWidth = 3.2f;
constexpr auto floorDepth = 8.f;
constexpr auto coveRadius = 0.9f;
constexpr auto wallHeight = 2.8f;
constexpr auto topRadius = 0.45f;

// The patches in the order they are walked.
constexpr auto FloorPart = 0;
constexpr auto FrontCove = 1;
constexpr auto FrontWall = 2;
constexpr auto RolledTop = 3;
constexpr auto BackWall = 4;
constexpr auto BackCove = 5;
constexpr auto YardPart = 6;

FloorPatch flatPart(const std::string& id, const Frame& centre, float depth)
{
    auto floor = FloorPatch {};
    floor.id = id;
    floor.frame = centre;
    floor.corners = FloorPatch::rectangle(stripWidth, depth);
    return floor;
}

// Starts at the end of the last part, `depth` long.
FloorPatch flatAfter(const std::string& id, const Frame& end, float depth)
{
    return flatPart(id, end.movedTo(end.pointAlong(0.f, 0.f, depth * 0.5f)), depth);
}

CurvedPatch
    curveAfter(const std::string& id, const Frame& end, float radius, float angle)
{
    auto curve = CurvedPatch {};
    curve.id = id;
    curve.start = end;
    curve.width = stripWidth;
    curve.radius = radius;
    curve.angle = angle;
    return curve;
}

// A patch's surface as rows of quads.
void addRibbon(MeshData& mesh,
               const SurfacePatch& patch,
               float from,
               float to,
               int rows,
               const SurfaceStyle& style)
{
    auto side = stripWidth * 0.5f;

    for (auto row = 0; row < rows; ++row)
    {
        auto near = mix(from, to, (float) row / (float) rows);
        auto far = mix(from, to, (float) (row + 1) / (float) rows);
        auto a = patch.axesAt({0.f, near});
        auto b = patch.axesAt({0.f, far});
        auto right = a.right();

        auto first = addPolygon(mesh,
                                {a.position - right * side,
                                 a.position + right * side,
                                 b.position + right * side,
                                 b.position - right * side},
                                {a.position - right * side,
                                 right,
                                 normalize(b.position - a.position),
                                 {0.f, near}},
                                style);

        for (auto corner = 0; corner < 4; ++corner)
            mesh.vertices[first + corner].normal = corner < 2 ? a.up : b.up;
    }
}
} // namespace

FormsStrip::FormsStrip()
{
    auto end = Frame::at({0.f, 0.f, -floorDepth * 0.5f});
    auto endOf = [&](int patch)
    {
        const auto& surface = network.patch(patch);
        const auto& edge = surface.edges[(int) EndEdge];
        return surface.axesAt((edge.pointAt(0.f) + edge.pointAt(edge.length))
                              * 0.5f);
    };

    network.add(flatPart("floor", {}, floorDepth));
    network.add(curveAfter("front cove", end, coveRadius, halfPi));
    network.add(flatAfter("wall", endOf(FrontCove), wallHeight));
    network.add(curveAfter("top", endOf(FrontWall), topRadius, -pi));
    network.add(flatAfter("back", endOf(RolledTop), wallHeight));
    network.add(curveAfter("back cove", endOf(BackWall), coveRadius, halfPi));
    network.add(flatAfter("yard", endOf(BackCove), 3.f));
    network.joinMatchingEdges();
}

BodyFields FormsStrip::fields() const
{
    auto change = [](const SurfacePoint& point)
    {
        return point.patch == FloorPart ? clamp01((point.position.y - changeStarts)
                                                  / (changeEnds - changeStarts))
                                        : 1.f;
    };

    auto flatness = [](const SurfacePoint& point)
    {
        auto up = point.position.y + wallHeight * 0.5f;

        switch (point.patch)
        {
            case FrontWall:
                return easeBetween(reliefShallows, allInk, up);
            case RolledTop:
                return 1.f;
            case BackWall:
                return easeBetween(reliefShallows, allInk, wallHeight - up);
            default:
                return 0.f;
        }
    };

    return {.change = change, .flatness = flatness};
}

MeshData FormsStrip::mesh() const
{
    auto mesh = MeshData {};
    auto side = stripWidth * 0.5f;
    auto stone =
        SurfaceStyle {.tone = 0.88f, .medium = Medium::Stone, .objectId = 1};
    auto wall = SurfaceStyle {.tone = 0.84f, .medium = Medium::Stone, .objectId = 2};
    auto paper =
        SurfaceStyle {.tone = 0.97f, .medium = Medium::Paper, .objectId = 3};
    const auto& patches = network.patches();
    auto arc = [](float radius, float angle) { return radius * angle; };

    addRibbon(
        mesh, patches[FloorPart], -floorDepth * 0.5f, floorDepth * 0.5f, 1, stone);
    addRibbon(mesh, patches[FrontCove], 0.f, arc(coveRadius, halfPi), 20, wall);

    // The margin is paper, laid where the relief has all but gone.
    auto half = wallHeight * 0.5f;
    auto paperFrom = 1.3f - half;
    addRibbon(mesh, patches[FrontWall], -half, paperFrom, 1, wall);
    addRibbon(mesh, patches[FrontWall], paperFrom, half, 1, paper);
    addRibbon(mesh, patches[RolledTop], 0.f, arc(topRadius, pi), 32, paper);
    addRibbon(mesh, patches[BackWall], -half, -paperFrom, 1, paper);
    addRibbon(mesh, patches[BackWall], -paperFrom, half, 1, wall);
    addRibbon(mesh, patches[BackCove], 0.f, arc(coveRadius, halfPi), 20, wall);
    addRibbon(mesh, patches[YardPart], -1.5f, 1.5f, 1, stone);

    // The two ends of the wall, seen from its sides.
    for (auto end: {-1.f, 1.f})
    {
        auto outline = Vector<Vec3> {};

        for (auto step = 0; step <= 32; ++step)
        {
            auto along = arc(topRadius, pi) * (float) step / 32.f;
            outline.add(patches[RolledTop].axesAt({0.f, along}).position
                        + Vec3 {side * end, 0.f, 0.f});
        }

        auto front = outline.front();
        auto back = outline.back();
        outline.add({back.x, 0.f, back.z});
        outline.add({front.x, 0.f, front.z});

        auto addSide = [&](Vector<Vec3> corners)
        {
            auto normal = cross(corners[1] - corners[0], corners[2] - corners[0]);

            if (normal.x * end < 0.f)
                std::reverse(corners.begin(), corners.end());

            addPolygon(
                mesh,
                corners,
                {{side * end, 0.f, 0.f}, {0.f, 0.f, -end}, {0.f, 1.f, 0.f}, {}},
                wall);
        };

        addSide(outline);

        for (auto cove: {FrontCove, BackCove})
        {
            auto isFront = cove == FrontCove;
            auto length = arc(coveRadius, halfPi);
            auto foot = patches[cove].axesAt({0.f, isFront ? length : 0.f}).position;
            foot = {side * end, 0.f, foot.z};

            for (auto step = 0; step < 20; ++step)
            {
                auto shift = Vec3 {side * end, 0.f, 0.f};
                auto a = patches[cove].axesAt({0.f, length * (float) step / 20.f});
                auto b =
                    patches[cove].axesAt({0.f, length * (float) (step + 1) / 20.f});
                addSide({foot, a.position + shift, b.position + shift});
            }
        }
    }

    // Courses of relief to either side of the way, growing shallow as they rise.
    for (auto patch: {FrontWall, BackWall})
        for (auto row = 0; row < 7; ++row)
        {
            auto up = 0.1f + 0.24f * (float) row;
            auto depth = mix(0.075f, 0.004f, easeBetween(0.f, 1.5f, up));
            auto along = patch == FrontWall ? up + 0.1f - half : half - up - 0.1f;

            for (auto column = 0; column < 2; ++column)
                for (auto end: {-1.f, 1.f})
                {
                    auto shift = row % 2 == 0 ? 0.f : 0.12f;
                    auto across = end * (0.85f + 0.4f * (float) column + shift);
                    auto axes = patches[patch].axesAt({across, along});
                    addBox(mesh,
                           axes.movedTo(axes.pointAlong(0.f, depth * 0.5f, 0.f)),
                           {0.37f, depth, 0.21f},
                           {.tone = 0.8f, .objectId = 10u + (std::uint32_t) row});
                }
        }

    return mesh;
}

FormsStudyPlace::FormsStudyPlace(bool walksAlone, Watching watchingToUse)
    : player(strip.network, FormsStrip::start(), {}, strip.fields())
    , isAlone(walksAlone)
    , watching(watchingToUse)
{
    placeMeshes.staticMesh = strip.mesh();
    player.addMeshes(placeMeshes.dynamicMeshes);
    follow.reset(player.frame(1.f));
    followBefore = follow;
}

void FormsStudyPlace::step(const PlayerInput& input, float seconds)
{
    auto isRetreating = input.shouldRetreat && !wasRetreatHeld;
    wasRetreatHeld = input.shouldRetreat;

    if (isRetreating && player.retreat())
    {
        follow.reset(player.frame(1.f));
        followBefore = follow;
        return;
    }

    auto wish = isAlone
                    ? player.frame(1.f).forward
                    : wishDirection(input.move, follow.steady(), follow.steady().up);
    auto travel = player.step(wish, seconds);

    followBefore = follow;
    follow.follow(travel, player.frame(1.f), seconds);

    for (const auto& plant: player.footPlants())
        sounds.add({.kind = plant.isShoe ? Audio::SoundKind::FootstepStone
                                         : Audio::SoundKind::LizardFoot,
                    .position = plant.position,
                    .gain = plant.strength * (1.f - player.flatness())});
}

void FormsStudyPlace::look(const Vec2& turnBy)
{
    follow.turn(turnBy.x);
    followBefore.turn(turnBy.x);
    lookPitch = std::clamp(lookPitch + turnBy.y, radians(-50.f), radians(60.f));
}

void FormsStudyPlace::scaleDistance(float factor)
{
    zoom = std::clamp(zoom * factor, 0.4f, 3.f);
}

CameraView FormsStudyPlace::cameraView(float blend) const
{
    auto hints = player.cameraHints(blend);
    auto base = interpolate(followBefore.eased(), follow.eased(), blend);
    auto body = player.frame(blend);

    if (watching == Watching::Beside)
    {
        // Upright, whatever the body stands on.
        auto view = CameraView {};
        auto focus = body.position + body.up * (0.6f * hints.focusHeight);
        view.frame.position = focus + Vec3 {-1.5f * hints.distance, 0.12f, 0.f};
        view.frame.forward = {1.f, 0.f, 0.f};
        view.frame.position.y += 0.25f;
        view.verticalFov = radians(36.f);
        return view;
    }

    auto orbit = OrbitCamera {};
    orbit.setBase(base.movedTo(body.position + body.up * hints.focusHeight));
    orbit.setDistance(hints.distance * zoom);

    // Low on the wall there is no room behind the body, so the camera goes out
    // over its back, no further than it must to stay clear of the floor.
    constexpr auto lowest = 0.25f;
    auto pitch = hints.pitch + lookPitch;
    auto view = CameraView {};

    for (auto raised = 0; raised < 160; ++raised)
    {
        orbit.setYawAndPitch(0.f, pitch - radians(0.5f) * (float) raised);
        view = orbit.toView();

        if (view.frame.position.y >= lowest)
            break;
    }

    view.nearPlane = 0.03f;
    return view;
}

Vector<int> FormsStudyPlace::bendMeshes(float blend)
{
    auto bent = player.bend(blend, placeMeshes.dynamicMeshes);
    return bent >= 0 ? Vector<int> {bent} : Vector<int> {};
}

Vector<MeshInstance> FormsStudyPlace::instances(float) const
{
    auto result = Vector<MeshInstance> {};
    player.addInstances(result);
    return result;
}

Vector<WorldSound> FormsStudyPlace::takeSounds()
{
    return std::exchange(sounds, {});
}

const Vector<NamedView>& formsNamedViews()
{
    using Watching = FormsStudyPlace::Watching;

    static const auto views = []
    {
        auto result = Vector<NamedView> {
            {"forms-study",
             "From person to lizard, up a wall as ink and down its back",
             [] { return OwningPointer<Place> {new FormsStudyPlace}; }},
            {"forms-study-walk",
             "The same, walked by itself",
             [] { return OwningPointer<Place> {new FormsStudyPlace {true}}; }},
            {"forms-study-beside",
             "The same, seen from beside",
             []
             {
                 return OwningPointer<Place> {
                     new FormsStudyPlace {true, Watching::Beside}};
             }}};

        for (const auto& view: formsStagesNamedViews())
            result.add(view);

        return result;
    }();

    return views;
}
} // namespace MissingFigure
