#include <Play/PlayPlace.h>
#include <World/FixedTimestep.h>

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <cmath>
#include <cstdio>

using namespace nano;
using namespace MissingFigure;

namespace PlayFormsTests
{
constexpr auto tick = (float) FixedTimestep::secondsPerStep;
constexpr auto toStair = Vec3 {0.f, 0.f, -1.f};
constexpr auto home = Vec3 {0.f, 0.f, 1.f};

PlayableSetup alone()
{
    auto setup = playStudyFormsSetup();
    setup.inhabitants.clear();
    return setup;
}

PlayableSetup withForm(float form)
{
    auto setup = alone();
    setup.playerForms = PlayerForms {.form = form};
    return setup;
}

// The stick that means this way in the world, as the view is.
PlayerInput toward(const PlayablePlace& place, const Vec3& way)
{
    const auto& view = place.heading();
    return {.move = {dot(way, view.right()), dot(way, view.forward)}};
}

float formOnGround(const PlayablePlace& place)
{
    const auto& setup = place.description();
    auto point = place.walker().surfacePoint();
    return setup.playerForms->change(setup.network.axesAt(point).position);
}

// The player alone, in the world.
MeshData drawnPlayer(PlayablePlace& place, float blend = 1.f)
{
    place.bendMeshes(blend);
    auto result = MeshData {};

    for (const auto& instance: place.instances(blend))
        if (instance.meshIndex < 3)
            result.append(place.meshes().dynamicMeshes[instance.meshIndex],
                          instance.transform);

    return result;
}

float highestOf(const MeshData& mesh)
{
    auto highest = -1.e6f;

    for (const auto& vertex: mesh.vertices)
        highest = std::max(highest, vertex.position.y);

    return highest;
}

float lowestOf(const MeshData& mesh)
{
    auto lowest = 1.e6f;

    for (const auto& vertex: mesh.vertices)
        lowest = std::min(lowest, vertex.position.y);

    return lowest;
}

// How far the point of the body that slips least has moved, of those on the ground.
float leastSlip(const MeshData& before, const MeshData& after)
{
    constexpr auto onGround = 0.012f;
    auto least = 1.f;

    for (auto index = 0; index < after.vertices.size(); ++index)
    {
        const auto& from = before.vertices[index].position;
        const auto& to = after.vertices[index].position;

        if (from.y < onGround && to.y < onGround)
            least = std::min(least, distance(from, to));
    }

    return least;
}

bool isSameMesh(const MeshData& a, const MeshData& b)
{
    return std::ranges::equal(a.vertices,
                              b.vertices,
                              [](const MeshVertex& one, const MeshVertex& other)
                              { return one.position == other.position; });
}
} // namespace PlayFormsTests

auto playFormsDefault = test("PlayForms/isAPersonUnlessAskedFor") = []
{
    using namespace PlayFormsTests;
    auto setup = playStudySetup();
    setup.inhabitants.clear();
    check(!setup.playerForms);

    auto place = PlayablePlace {setup};
    auto paces = WalkingPaces {setup.network};
    auto player = Player {setup.network, paces, setup.start, setup.playerLook};
    auto camera = FollowCamera {setup.openingCamera,
                                setup.cameraObstacles,
                                player.walker().frame(),
                                setup.followDistance};
    auto isSame = true;

    check(place.meshes().dynamicMeshes.size() == 1);
    check(place.changingBody() == nullptr);

    // What there was before there were forms, put together by hand.
    for (auto step = 0; step < 6 * 120; ++step)
    {
        auto input = PlayerInput {.move = {step > 300 ? 0.6f : 0.f, 0.8f}};
        auto wish = wishDirection(input.move, camera.steady(), camera.steady().up);
        auto travel = player.step(wish, Vector<Frame> {}, tick);

        // A person, asked for a form, takes no notice.
        if (step == 100)
            place.setPlayerForm(1.f);

        // The place's camera also looks ahead, so it is the walk that is compared.
        auto steered = toward(place, wish);
        camera.step(input, travel, player.walker().frame(), tick);
        place.step(steered, tick);

        isSame = isSame
                 && distance(place.walker().frame().position,
                             player.walker().frame().position)
                        < 1.e-3f
                 && place.playerForm() == 0.f;
    }

    check(isSame);
};

auto playFormsPosition = test("PlayForms/isWhatTheGroundSays") = []
{
    using namespace PlayFormsTests;
    auto place = PlayablePlace {alone()};
    auto isGrounds = true;
    auto isRising = true;
    auto before = place.playerForm();
    check(before == 0.f);

    for (auto step = 0; step < 9 * 120; ++step)
    {
        place.step(toward(place, toStair), tick);
        isGrounds = isGrounds && place.playerForm() == formOnGround(place);
        isRising = isRising && place.playerForm() >= before;
        before = place.playerForm();
    }

    check(isGrounds);
    check(isRising);
    check(before == 1.f);

    // Time alone changes nothing.
    auto middle = PlayablePlace {alone()};

    while (middle.playerForm() < 0.5f)
        middle.step(toward(middle, toStair), tick);

    for (auto step = 0; step < 120; ++step)
        middle.step({}, tick);

    auto form = middle.playerForm();
    auto mesh = drawnPlayer(middle);

    for (auto step = 0; step < 5 * 120; ++step)
        middle.step({}, tick);

    check(form > 0.5f && form < 0.7f);
    check(middle.playerForm() == form);
    check(drawnPlayer(middle).vertices.size() == mesh.vertices.size());
};

auto playFormsBack = test("PlayForms/walksBackIntoAPerson") = []
{
    using namespace PlayFormsTests;
    auto place = PlayablePlace {alone()};
    auto isGrounds = true;

    for (auto step = 0; step < 9 * 120; ++step)
        place.step(toward(place, toStair), tick);

    check(place.playerForm() == 1.f);
    check(highestOf(drawnPlayer(place)) < 0.4f);

    for (auto step = 0; step < 14 * 120 && place.playerForm() > 0.f; ++step)
    {
        place.step(toward(place, home), tick);
        isGrounds = isGrounds && place.playerForm() == formOnGround(place);
    }

    check(isGrounds);
    check(place.playerForm() == 0.f);

    for (auto step = 0; step < 3 * 120; ++step)
        place.step({}, tick);

    // The very body of someone who never was anything else, standing there.
    auto person = Figure {place.description().playerLook};
    person.placeAt(place.walker().frame());
    auto standing = MeshData {};
    auto mesh = person.body().restMesh();
    person.writeMesh(mesh);
    standing.append(mesh, person.frame());

    auto drawn = drawnPlayer(place);
    check(drawn.vertices.size() == standing.vertices.size());
    check(std::abs(highestOf(drawn) - highestOf(standing)) < 0.02f);
};

auto playFormsRates = test("PlayForms/keepsItsFeetAtAnyRate") = []
{
    using namespace PlayFormsTests;

    for (auto rate: {30, 60, 144})
    {
        auto place = PlayablePlace {alone()};
        auto step = 1.f / (float) rate;
        auto before = drawnPlayer(place);
        auto lastForm = 0.f;
        auto worst = 0.f;
        auto deepest = 0.f;
        auto floating = 0.f;

        auto walk = [&](const Vec3& way, float seconds)
        {
            for (auto index = 0; index < (int) (seconds * (float) rate); ++index)
            {
                place.step(toward(place, way), step);
                auto mesh = drawnPlayer(place);
                auto form = place.playerForm();
                deepest = std::min(deepest, lowestOf(mesh));
                floating = std::max(floating, lowestOf(mesh));

                auto isBetween = form > 0.02f && form < 0.98f && lastForm > 0.02f
                                 && lastForm < 0.98f;

                if (isBetween && before.vertices.size() == mesh.vertices.size())
                    worst = std::max(worst, leastSlip(before, mesh) / step);

                before = std::move(mesh);
                lastForm = form;
            }
        };

        walk(toStair, 9.f);
        check(place.playerForm() == 1.f);
        walk(home, 12.f);
        check(place.playerForm() == 0.f);

        std::printf("PlayForms: at %d Hz the best foot slips %.0f mm/s at worst, "
                    "%.1f mm under and %.1f mm over the floor\n",
                    rate,
                    worst * 1000.f,
                    -deepest * 1000.f,
                    floating * 1000.f);

        // As Tests/Forms allows: 8 mm in a thirtieth of a second.
        check(worst < 0.24f);
        check(deepest > -0.02f);
        check(floating < 0.012f);
    }
};

auto playFormsPaces = test("PlayForms/goesAsFarAtAnyRate") = []
{
    using namespace PlayFormsTests;
    auto forms = Vector<float> {};

    for (auto rate: {30, 60, 144})
    {
        auto place = PlayablePlace {alone()};

        for (auto step = 0; step < 3 * rate; ++step)
            place.step(toward(place, toStair), 1.f / (float) rate);

        forms.add(place.playerForm());
    }

    check(forms[2] > 0.3f && forms[2] < 0.9f);
    check(std::abs(forms[0] - forms[2]) < 0.01f);
    check(std::abs(forms[1] - forms[2]) < 0.01f);
};

auto playFormsLizard = test("PlayForms/canBeALizardThroughout") = []
{
    using namespace PlayFormsTests;
    auto place = PlayablePlace {withForm(1.f)};
    auto start = place.walker().frame().position;
    check(highestOf(drawnPlayer(place)) < 0.4f);

    // Far enough to be out of the opening picture.
    for (auto step = 0; step < 9 * 120; ++step)
        place.step(toward(place, toStair), tick);

    auto body = place.walker().frame();
    auto gone = distance(start, body.position);
    check(place.playerForm() == 1.f);
    check(gone > 5.4f && gone < 6.2f);

    // The camera is as low and near as suits it.
    auto view = place.cameraView(1.f).frame;
    check(distance(view.position, body.position) < 2.6f);
    check(view.position.y < 1.2f);

    auto paws = 0;

    for (const auto& sound: place.takeSounds())
        paws += sound.kind == Audio::SoundKind::LizardFoot ? 1 : 0;

    check(paws > 10);
};

auto playFormsClimbs = test("PlayForms/climbsStairsAndWalls") = []
{
    using namespace PlayFormsTests;

    struct Climb
    {
        const char* patch;
        Vec2 start;
        const char* end;
    };

    for (auto climb: {Climb {"floor", {-1.5f, 2.f}, "landing"},
                      Climb {"floor", {2.f, 0.f}, "wall"}})
    {
        auto setup = withForm(1.f);
        auto isWall = std::string {climb.end} == "wall";
        setup.start = {climb.patch,
                       climb.start,
                       isWall ? Vec2 {1.f, 0.f} : Vec2 {0.f, 1.f}};

        auto place = PlayablePlace {setup};
        auto before = place.cameraView(1.f).frame;
        auto most = 0.f;
        auto clearance = 1.e6f;
        auto deepest = 0.f;

        for (auto step = 0; step < 9 * 120; ++step)
        {
            place.step(toward(place, place.walker().frame().forward), tick);
            auto now = place.cameraView(1.f).frame;
            most = std::max(most, distance(now.position, before.position));
            before = now;

            for (const auto& obstacle: setup.cameraObstacles)
                clearance = std::min(clearance, obstacle.distanceTo(now.position));

            if (step % 30 == 0)
                for (const auto& vertex: drawnPlayer(place).vertices)
                    for (const auto& obstacle: setup.cameraObstacles)
                        if (isWall)
                            deepest = std::min(deepest,
                                               obstacle.distanceTo(vertex.position));
        }

        std::printf("PlayForms: up to the %s the camera moves %.1f mm a step at "
                    "most, clear by %.2f m; the body is %.1f mm into the ground\n",
                    climb.end,
                    most * 1000.f,
                    clearance,
                    -deepest * 1000.f);
        check(place.walker().patchId() == climb.end);
        check(most < 0.05f);
        check(clearance > 0.f);
        check(deepest > -0.03f);
    }
};

auto playFormsCamera =test("PlayForms/bringsTheCameraDownEvenly") = []
{
    using namespace PlayFormsTests;
    auto place = PlayablePlace {alone()};
    auto before = place.cameraView(1.f).frame;
    auto most = 0.f;

    auto walk = [&](const Vec3& way, float seconds)
    {
        for (auto step = 0; step < (int) (seconds * 120.f); ++step)
        {
            place.step(toward(place, way), tick);
            auto now = place.cameraView(1.f).frame;
            most = std::max(most, distance(now.position, before.position));
            before = now;
        }

        return distance(before.position, place.walker().frame().position);
    };

    auto low = walk(toStair, 9.f);
    auto high = walk(home, 12.f);

    std::printf("PlayForms: the camera is %.2f m from the lizard and %.2f m from "
                "the person, and moves %.1f mm a step at most\n",
                low,
                high,
                most * 1000.f);
    check(low < 2.6f);
    check(high > 3.f);
    check(most < 0.05f);
};

auto playFormsAsked = test("PlayForms/becomesWhatItsOwnerAsks") = []
{
    using namespace PlayFormsTests;
    auto place = PlayablePlace {withForm(0.f)};
    place.setPlayerForm(1.f);

    // Not on the spot.
    for (auto step = 0; step < 120; ++step)
        place.step({}, tick);

    check(place.playerForm() == 0.f);

    auto before = 0.f;
    auto mostChange = 0.f;

    for (auto step = 0; step < 7 * 120; ++step)
    {
        place.step(toward(place, toStair), tick);
        mostChange = std::max(mostChange, std::abs(place.playerForm() - before));
        before = place.playerForm();
    }

    check(before == 1.f);
    check(mostChange < 0.004f);
    check(highestOf(drawnPlayer(place)) < 0.4f);

    // And back to what the ground has, which is a person.
    place.setPlayerForm({});

    for (auto step = 0; step < 9 * 120; ++step)
        place.step(toward(place, home), tick);

    check(place.playerForm() == 0.f);
    check(highestOf(drawnPlayer(place, 0.5f)) > 1.6f);
};

auto playFormsSize = test("PlayForms/lizardSizeWaitsForAPerson") = []
{
    using namespace PlayFormsTests;
    constexpr auto large = PlayerForms::usualLizardScale;
    constexpr auto small = 0.21f;

    auto setup = withForm(0.f);
    setup.playerForms->otherLizardScales = {small};
    auto place = PlayablePlace {std::move(setup)};
    auto size = [&] { return place.changingBody()->form().lizardSize(); };

    auto walkTo = [&](float form, const Vec3& way)
    {
        place.setPlayerForm(form);

        for (auto step = 0; step < 9 * 120 && place.playerForm() != form; ++step)
            place.step(toward(place, way), tick);

        check(place.playerForm() == form);
    };

    walkTo(0.5f, toStair);
    auto hints = place.changingBody()->cameraHints(1.f);
    place.setLizardScale(small);
    check(size() == large);
    check(place.changingBody()->cameraHints(1.f).distance == hints.distance);

    // Until a step has been taken as a person from its beginning on.
    walkTo(0.f, home);
    check(size() == large);
    place.step({}, tick);
    place.step({}, tick);
    check(size() == small);

    // Nothing of which is seen.
    auto before = drawnPlayer(place);
    place.setLizardScale(large);
    check(size() == large);
    place.setLizardScale(small);
    auto after = drawnPlayer(place);
    check(before.vertices.size() == after.vertices.size());

    for (auto index = 0; index < before.vertices.size(); ++index)
        check(before.vertices[index].position == after.vertices[index].position);

    walkTo(1.f, toStair);
    check(std::abs(place.changingBody()->form().lizardScale(1.f) - small) < 1.e-4f);
    check(highestOf(drawnPlayer(place)) < 0.4f * small / large);
};

auto playFormsGround = test("PlayForms/staysOnGroundThatChanges") = []
{
    using namespace PlayFormsTests;
    auto place = PlayablePlace {withForm(1.f)};
    auto here = place.walker().frame();
    auto setup = place.description();

    check(place.changeGround({setup.network, setup.cameraObstacles, {}}));
    check(place.walker().frame() == here);

    // No ground there at all.
    check(!place.changeGround({SurfaceNetwork {}, {}, {}}));
    place.step(toward(place, toStair), tick);
    check(place.walker().patchId() == "floor");
};

auto playFormsRepeat = test("PlayForms/isTheSameEveryTime") = []
{
    using namespace PlayFormsTests;
    auto one = PlayablePlace {alone()};
    auto other = PlayablePlace {alone()};

    for (auto step = 0; step < 4 * 120; ++step)
    {
        one.step(toward(one, toStair), tick);
        other.step(toward(other, toStair), tick);

        // Drawing in between makes no difference.
        if (step % 7 == 0)
            other.bendMeshes(0.3f);
    }

    check(isSameMesh(drawnPlayer(one), drawnPlayer(other)));
};
