#include "CanalPlace.h"

#include "CanalPlan.h"
#include "PlayableCanal.h"

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
namespace
{
constexpr auto wheelSpeed = 0.42f;

enum CanalMesh
{
    PanelMesh,
    PanelDetailMesh,
    WheelMesh,
    BirdMesh
};

class CanalPlace final : public Place
{
public:
    CanalPlace(const CameraView& viewToUse, bool spanBuilt, bool birdLeaves)
        : view(viewToUse)
    {
        if (birdLeaves)
            bird.leave();

        const auto& layout = canalLayout();
        const auto& panel = canalSpanPanel();
        auto fold = spanBuilt ? 1.f : 0.f;

        placeMeshes.staticMesh = layout.stone;
        placeMeshes.staticMesh.append(layout.water);
        placeMeshes.dynamicMeshes.add(panel.sheetMesh(fold, spanBuilt));
        placeMeshes.dynamicMeshes.add(panel.detailMesh(fold, spanBuilt));
        placeMeshes.dynamicMeshes.add(layout.wheel);
        placeMeshes.dynamicMeshes.add(layout.bird);
    }

    const PlaceMeshes& meshes() const override { return placeMeshes; }

    void step(const PlayerInput&, float seconds) override
    {
        lastWheelAngle = wheelAngle;
        wheelAngle += wheelSpeed * seconds;
        bird.step({}, seconds);
    }

    Vector<int> bendMeshes(float blend) override
    {
        if (!bird.isMoving())
            return {};

        placeMeshes.dynamicMeshes[(int) BirdMesh] = bird.mesh(blend);
        return {BirdMesh};
    }

    void look(const Vec2& turnBy) override
    {
        auto turned = view.frame.turnedAbout({0.f, 1.f, 0.f}, turnBy.x);
        auto tilted = turned.turnedAbout(turned.right(), turnBy.y);
        view.frame = tilted.up.y > 0.1f ? tilted : turned;
    }

    void scaleDistance(float) override {}

    CameraView cameraView(float) const override { return view; }

    Vector<MeshInstance> instances(float blend) const override
    {
        const auto& layout = canalLayout();
        auto angle = lastWheelAngle + (wheelAngle - lastWheelAngle) * blend;

        // The current under the wheel runs toward +z and takes its paddles along.
        auto wheel =
            layout.wheelFrame.turnedAbout(layout.wheelFrame.right(), -angle);
        const auto& panel = canalSpanPanel().frame();

        auto result = Vector<MeshInstance> {
            {PanelMesh, panel}, {PanelDetailMesh, panel}, {WheelMesh, wheel}};

        if (!bird.isGone())
            result.add({BirdMesh, bird.frame(blend)});

        return result;
    }

    Ambience ambience() const override { return {0.8f, 0.f}; }

private:
    PlaceMeshes placeMeshes;
    CameraView view;
    float wheelAngle = 0.f;
    float lastWheelAngle = 0.f;
    GardenBird bird;
};

CameraView lookingFrom(const Vec3& eye, const Vec3& target, float degrees)
{
    auto view = CameraView {};
    auto level = cross(target - eye, {0.f, 1.f, 0.f});
    auto up = normalize(cross(level, target - eye));
    view.frame = Frame::fromUpAndForward(eye, up, target - eye);
    view.verticalFov = radians(degrees);
    view.nearPlane = 0.12f;
    view.farPlane = 260.f;
    return view;
}
} // namespace

OwningPointer<Place>
    makeCanalPlace(const CameraView& view, bool spanBuilt, bool birdLeaves)
{
    return OwningPointer<Place> {new CanalPlace(view, spanBuilt, birdLeaves)};
}

const Vector<NamedView>& canalNamedViews()
{
    using CanalPlan::at;

    auto opened = [](const CameraView& view, bool spanBuilt)
    { return [view, spanBuilt] { return makeCanalPlace(view, spanBuilt); }; };

    // Those with a tour walk it by themselves, for pictures of any moment.
    auto onFoot = [](bool spanBuilt, bool isGuided)
    {
        return [spanBuilt, isGuided]
        {
            auto tour = isGuided ? canalTour(spanBuilt) : Vector<RouteStop> {};
            return OwningPointer<Place> {new PlayableCanal {spanBuilt, tour}};
        };
    };

    auto solved = []
    {
        auto canal = OwningPointer<PlayableCanal> {new PlayableCanal {false}};
        canal->solveByItself();
        return OwningPointer<Place> {std::move(canal)};
    };

    auto withBird = [](const CameraView& view)
    { return [view] { return makeCanalPlace(view, true, true); }; };

    auto toGarden = []
    { return OwningPointer<Place> {new PlayableCanal {true, canalGardenTour()}}; };

    auto toShed = []
    { return OwningPointer<Place> {new PlayableCanal {false, canalShedTour()}}; };

    static const auto views = Vector<NamedView> {
        {"canal-shed-walk",
         "Over the bridge into the shed behind the mill yard, and out, by itself",
         toShed},
        {"canal-yard",
         "The mill yard and the shed behind the gap in its parapet",
         opened(lookingFrom(at(15.7f, 3.f, -15.8f), at(11.4f, 2.1f, -18.4f), 64.f),
                false)},
        {"canal-shed",
         "The shed from the low land south of the yard",
         opened(lookingFrom(at(20.5f, 3.f, -31.f), at(12.4f, 2.f, -21.5f), 50.f),
                false)},
        {"canal-shed-door",
         "From the shed's entrance to the shut door at its back",
         opened(
             lookingFrom(at(10.8f, 2.65f, -18.2f), at(10.75f, 2.05f, -20.4f), 74.f),
             false)},
        {"canal-puzzle-walk",
         "To the panel, over its top and across the span it becomes, by itself",
         solved},
        {"canal",
         "The canal on foot: a stair that ends over the water, and a long way round",
         onFoot(false, false)},
        {"canal-walk-built",
         "The canal on foot, with the missing span built",
         onFoot(true, false)},
        {"canal-tour",
         "The long way round to the far stair, walked by itself",
         onFoot(false, true)},
        {"canal-tour-built",
         "The same, and back over the finished span",
         onFoot(true, true)},
        {"canal-towpath",
         "The missing span from the towpath: a stair that ends over the water",
         opened(lookingFrom(at(-12.4f, 2.7f, -5.5f), at(-1.3f, 0.6f, 1.2f), 45.f),
                false)},
        {"canal-ledge",
         "The panel's back from the service ledge",
         opened(lookingFrom(at(1.3f, 1.9f, -7.4f), at(0.1f, 2.1f, 0.f), 50.f),
                false)},
        {"canal-far-stair",
         "Down the far stair to the panel's front, the spur and the mill",
         opened(lookingFrom(at(-0.5f, 5.3f, 8.1f), at(0.9f, 1.3f, -1.f), 54.f),
                false)},
        {"canal-below",
         "Under the finished span, from the landing it opened",
         opened(lookingFrom(at(-2.5f, -0.1f, 3.5f), at(0.7f, 0.65f, 1.7f), 58.f),
                true)},
        {"canal-built",
         "The finished span from the towpath",
         opened(lookingFrom(at(-7.8f, 2.4f, -3.4f), at(0.3f, 0.7f, 2.2f), 42.f),
                true)},
        {"canal-birds",
         "The bird wall under the garden",
         opened(lookingFrom(at(0.6f, 0.9f, 5.5f), at(3.f, 0.75f, 9.2f), 56.f),
                true)},
        {"canal-garden",
         "Over the finished span to the birds under the garden, by itself",
         toGarden},
        {"canal-bird-leaving",
         "The bird wall as one of them leaves it",
         withBird(lookingFrom(at(2.2f, 0.9f, 5.6f), at(3.9f, 0.6f, 9.2f), 62.f))},
        {"canal-bird-away",
         "Out of the room under the garden, after the bird",
         withBird(lookingFrom(at(4.4f, 0.95f, 8.3f), at(5.2f, 0.9f, 0.f), 50.f))},
        {"canal-page",
         "The desk's page on the wall at the towpath's west end",
         opened(lookingFrom(at(-7.9f, 1.8f, -5.9f), at(-13.4f, 1.75f, -6.7f), 48.f),
                false)},
        {"canal-quay",
         "Back along the towpath to the low door and the desk's margin",
         opened(lookingFrom(at(-1.f, 2.4f, -3.6f), at(-10.5f, 1.4f, -7.6f), 54.f),
                false)}};

    return views;
}
} // namespace MissingFigure
