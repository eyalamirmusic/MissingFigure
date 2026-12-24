#include <Core/MeshShapes.h>
#include <Render/SceneView.h>
#include <Render/SurfaceForm.h>
#include <Render/ToneFlicker.h>

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <cmath>

using namespace nano;
using namespace MissingFigure;

namespace RenderTests
{
constexpr auto imageSize = 320;

struct Picture
{
    // Red over the middle of the picture, `share` of each side.
    double meanTone(double share = 0.75) const
    {
        auto from = (int) (imageSize * (1.0 - share) * 0.5);
        auto to = imageSize - from;
        auto sum = 0.0;

        for (auto y = from; y < to; ++y)
            for (auto x = from; x < to; ++x)
                sum += image.at(x, y).r;

        return sum / ((double) (to - from) * (double) (to - from));
    }

    // How far the middle strays from its mean, so an empty pattern shows.
    double spread() const
    {
        auto mean = meanTone();
        auto sum = 0.0;

        for (auto y = imageSize / 4; y < imageSize * 3 / 4; ++y)
            for (auto x = imageSize / 4; x < imageSize * 3 / 4; ++x)
                sum += std::abs(image.at(x, y).r - mean);

        return sum / (imageSize * imageSize / 4.0);
    }

    eacp::Graphics::Image image;
};

// A wall across the view, facing it.
MeshData makeWall(const SurfaceStyle& style)
{
    auto mesh = MeshData {};
    addBox(mesh, Frame::at({0.f, 0.f, -0.5f}), {60.f, 60.f, 1.f}, style);
    return mesh;
}

CameraView lookFrom(float distance, float tilt = 0.f)
{
    auto camera = CameraView {};
    camera.frame = Frame::at({0.f, 0.f, distance});

    if (tilt != 0.f)
    {
        auto turned = camera.frame.turnedAbout({0.f, 1.f, 0.f}, tilt);
        camera.frame = turned.movedTo(turned.forward * -distance);
    }

    return camera;
}

struct Stage
{
    explicit Stage(const MeshData& mesh)
    {
        // Straight at the wall, so its tone is all that sets the value.
        view.sceneRenderer().setLight({.towardLight = {0.f, 0.f, 1.f}});
        view.sceneRenderer().setStaticMesh(mesh);
    }

    Picture take(ScenePass pass, const CameraView& camera)
    {
        view.sceneRenderer().setShownPass(pass);
        view.show(camera, {});
        return {view.renderToPixels(imageSize, imageSize)};
    }

    SceneView view;
};

bool keepsTone(const SurfaceStyle& style, float distance, float tilt = 0.f)
{
    auto stage = Stage {makeWall(style)};
    auto camera = lookFrom(distance, tilt);
    auto value = stage.take(ScenePass::Value, camera).meanTone();
    auto ink = stage.take(ScenePass::Final, camera).meanTone();

    // A flat value is itself rounded to a step of the image's 255.
    return std::abs(ink - value) <= value * 0.03 + 0.5 / 255.0;
}

// Fills the picture exactly, with a pier rising from it just out of sight.
MeshData makeCornerWall(Medium medium)
{
    auto style = SurfaceStyle {.tone = 0.6f, .medium = medium};
    auto mesh = MeshData {};
    addBox(mesh, Frame::at({0.f, 0.f, -0.5f}), {3.f, 3.f, 1.f}, style);
    addBox(mesh, Frame::at({-1.75f, 0.f, 0.f}), {0.5f, 3.f, 2.f}, style);
    return mesh;
}

double jointDepthAt(Stage& stage, float distance)
{
    auto picture = stage.take(ScenePass::Marks, lookFrom(distance));
    auto perMetre = (float) imageSize / (2.f * distance * std::tan(radians(22.5f)));

    auto rowTone = [&](float height)
    {
        auto row = imageSize / 2 - (int) std::lround(height * perMetre);
        auto sum = 0.0;

        for (auto y = row - 1; y <= row; ++y)
            for (auto x = 0; x < imageSize; ++x)
                sum += picture.image.at(x, y).r;

        return sum / (2.0 * imageSize);
    };

    auto courses = (int) ((float) imageSize * 0.5f / perMetre / 0.3f) - 1;
    auto sum = 0.0;

    for (auto course = -courses; course <= courses; ++course)
        sum +=
            rowTone(((float) course + 0.5f) * 0.3f) - rowTone((float) course * 0.3f);

    return sum / (double) (courses * 2 + 1);
}

// How much darker the wall is along its courses than halfway between them. Taken from
// `distance` outward, so that no hatching line falls on a course every time.
double jointDepth(const MeshData& mesh, float distance)
{
    constexpr auto places = 12;
    auto stage = Stage {mesh};
    auto sum = 0.0;

    for (auto place = 0; place < places; ++place)
        sum += jointDepthAt(stage, distance * (1.f + (float) place * 0.023f));

    return sum / places;
}

// Dark on the left of the middle, light on the right.
MeshData makeSplitWall()
{
    auto mesh = MeshData {};
    addBox(mesh,
           Frame::at({-15.f, 0.f, -0.5f}),
           {30.f, 60.f, 1.f},
           {.tone = 0.1f, .objectId = 1});
    addBox(mesh,
           Frame::at({15.f, 0.f, -0.5f}),
           {30.f, 60.f, 1.f},
           {.tone = 0.9f, .objectId = 2});
    return mesh;
}

// A closed glass, so that a ray through it meets a front and a back wall.
void addSolidGlass(MeshData& mesh, const Vec3& base, std::uint32_t objectId)
{
    addCylinder(mesh,
                Frame::at(base),
                0.8f,
                2.f,
                48,
                {.tone = 0.9f, .medium = Medium::Glass, .objectId = objectId});
}

double meanOver(const eacp::Graphics::Image& image, int fromX, int toX)
{
    auto sum = 0.0;

    for (auto y = 140; y < 180; ++y)
        for (auto x = fromX; x < toX; ++x)
            sum += image.at(x, y).r;

    return sum / ((toX - fromX) * 40.0);
}

// About as many triangles as a figure has, bent by `phase` and standing at `x`.
MeshData makeFigureSizedMesh(float x, float phase, Medium medium = Medium::Cloth)
{
    constexpr auto columns = 50;
    auto mesh = MeshData {};

    for (auto row = 0; row <= columns; ++row)
        for (auto column = 0; column <= columns; ++column)
        {
            auto across = (float) column / columns - 0.5f;
            auto up = (float) row / columns - 0.5f;
            auto vertex = MeshVertex {};
            vertex.position = {x + across, up, 0.1f * std::sin(phase + up * 6.f)};
            vertex.normal = {0.f, 0.f, 1.f};
            vertex.markDirection = {1.f, 0.f, 0.f};
            vertex.surface = {across, up};
            vertex.tone = 0.5f;
            vertex.mediumId = (std::uint32_t) medium;
            vertex.objectId = 7;
            mesh.addVertex(vertex);
        }

    for (auto row = 0; row < columns; ++row)
        for (auto column = 0; column < columns; ++column)
        {
            auto corner = (std::uint32_t) (row * (columns + 1) + column);
            auto above = corner + columns + 1;
            mesh.addTriangle(corner, corner + 1, above + 1);
            mesh.addTriangle(corner, above + 1, above);
        }

    return mesh;
}

int byteOf(float channel)
{
    return (int) std::lround(channel * 255.f);
}
} // namespace RenderTests

auto tRenderStill = test("Render/aStillFrameIsBitIdentical") = []
{
    auto mesh = RenderTests::makeWall({.tone = 0.6f});
    addBox(mesh, Frame::at({0.f, 0.f, 0.5f}), {1.f, 1.f, 1.f}, {.tone = 0.3f});

    auto stage = RenderTests::Stage {mesh};
    auto camera = RenderTests::lookFrom(5.f, 0.4f);
    auto first = stage.take(ScenePass::Final, camera);
    auto second = stage.take(ScenePass::Final, camera);

    check(first.image.isValid());
    check(first.image == second.image);

    auto again = RenderTests::Stage {mesh};
    check(first.image == again.take(ScenePass::Final, camera).image);
};

auto tRenderMarksShow = test("Render/marksAreThereToBeSeen") = []
{
    for (auto medium: {Medium::Stone, Medium::Woodcut})
    {
        auto stage = RenderTests::Stage {
            RenderTests::makeWall({.tone = 0.5f, .medium = medium})};
        auto camera = RenderTests::lookFrom(4.f);
        check(stage.take(ScenePass::Value, camera).spread() < 0.005);
        check(stage.take(ScenePass::Final, camera).spread() > 0.03);
    }
};

auto tRenderTones = test("Render/marksAverageToTheValue") = []
{
    for (auto medium: {Medium::Stone,
                       Medium::Wood,
                       Medium::Skin,
                       Medium::Cloth,
                       Medium::Scales,
                       Medium::Glass,
                       Medium::Paper,
                       Medium::PlainStone,
                       Medium::Woodcut})
        for (auto tone: {0.15f, 0.35f, 0.55f, 0.75f, 0.92f})
            check(RenderTests::keepsTone({.tone = tone, .medium = medium}, 4.f));
};

auto tRenderDistances = test("Render/marksAverageToTheValueAtAnyDistance") = []
{
    for (auto distance: {0.7f, 2.3f, 9.f, 21.f})
        for (auto tone: {0.3f, 0.7f})
        {
            check(RenderTests::keepsTone({.tone = tone}, distance));
            check(RenderTests::keepsTone({.tone = tone}, distance, 1.f));
        }
};

auto tRenderOctaves = test("Render/toneHoldsAcrossAnOctave") = []
{
    for (auto medium: {Medium::Stone, Medium::Woodcut})
    {
        auto stage = RenderTests::Stage {
            RenderTests::makeWall({.tone = 0.5f, .medium = medium})};
        auto lowest = 1.0;
        auto highest = 0.0;

        // Two doublings of the distance pass every octave change there is.
        for (auto step = 0; step <= 16; ++step)
        {
            auto distance = 3.f * std::exp2((float) step / 8.f);
            auto tone = stage.take(ScenePass::Final, RenderTests::lookFrom(distance))
                            .meanTone();
            lowest = std::min(lowest, tone);
            highest = std::max(highest, tone);
        }

        check(highest - lowest < lowest * 0.02);
    }
};

auto tRenderModelling = test("Render/modellingKeepsTheAuthoredTone") = []
{
    // Wood is shaded alike and never modelled.
    auto camera =
        RenderTests::lookFrom(1.5f / std::tan(MissingFigure::radians(22.5f)));
    auto meanOf = [&](Medium medium)
    {
        auto stage = RenderTests::Stage {RenderTests::makeCornerWall(medium)};
        return stage.take(ScenePass::Value, camera).meanTone(1.0);
    };

    auto plain = meanOf(Medium::Wood);
    check(std::abs(meanOf(Medium::Stone) - plain) < plain * 0.03);
    check(std::abs(meanOf(Medium::PlainStone) - plain) < plain * 0.03);

    auto stage = RenderTests::Stage {RenderTests::makeCornerWall(Medium::Stone)};
    auto value = stage.take(ScenePass::Value, camera).image;
    auto middle = RenderTests::imageSize / 2;

    // Dark at the pier, light at the edge with nothing beyond it.
    check(value.at(40, middle).r < value.at(middle, middle).r - 0.01f);
    check(value.at(RenderTests::imageSize - 8, middle).r
          > value.at(middle, middle).r + 0.005f);
};

auto tRenderJoints = test("Render/jointsFadeBeforeTheyAreTooThin") = []
{
    auto wall = RenderTests::makeWall({.tone = 0.55f});
    check(RenderTests::jointDepth(wall, 3.f) > 0.035);

    // Under 1.5 pixels wide from 6.2 metres on. What is left is the hatching's.
    check(std::abs(RenderTests::jointDepth(wall, 6.5f)) < 0.018);

    auto boards = RenderTests::makeWall({.tone = 0.55f, .medium = Medium::Wood});
    check(std::abs(RenderTests::jointDepth(boards, 3.f)) < 0.018);

    auto plain =
        RenderTests::makeWall({.tone = 0.55f, .medium = Medium::PlainStone});
    check(std::abs(RenderTests::jointDepth(plain, 3.f)) < 0.018);
};

auto tRenderNarrow = test("Render/narrowFacesHaveNoJoints") = []
{
    auto broad = MeshData {};
    addBox(broad, {}, {4.f, 3.f, 0.5f}, {});

    for (const auto& vertex: describeForm(broad, FormDetail::Full))
        check(std::abs(vertex.normal.z) > 0.5f ? vertex.breadth > 1.f
                                               : vertex.breadth <= 0.5f);

    auto pipe = MeshData {};
    addTube(pipe, {{0.f, 0.f, 0.f}, {3.f, 2.f, 1.f}}, 0.2f, 24, {});

    for (const auto& vertex: describeForm(pipe, FormDetail::Full))
        check(vertex.breadth < 0.45f && vertex.wander == 0.f);
};

auto tRenderFlicker = test("Render/marksHoldStillAsTheCameraMoves") = []
{
    for (auto tone: {0.35f, 0.75f})
        for (auto isOrbit: {true, false})
        {
            auto stage = RenderTests::Stage {RenderTests::makeWall({.tone = tone})};
            auto flicker = ToneFlicker {};

            for (auto frame = 0; frame < 16; ++frame)
            {
                auto moved = (float) frame;
                auto camera =
                    isOrbit ? RenderTests::lookFrom(6.f, 0.5f + moved * 0.006f)
                            : RenderTests::lookFrom(6.f * (1.f - moved * 0.008f));

                flicker.addFrame({camera,
                                  stage.take(ScenePass::Value, camera).image,
                                  stage.take(ScenePass::Marks, camera).image,
                                  stage.take(ScenePass::Depth, camera).image});
            }

            check(flicker.mean() > 0.0);
            check(flicker.mean() < 0.0025);
            check(flicker.percentile(0.99) < 0.01);
        }
};

auto tRenderIds = test("Render/idsAndDepthAreWrittenExactly") = []
{
    auto mesh = RenderTests::makeWall({.medium = Medium::Wood, .objectId = 42});
    addBox(mesh,
           Frame::at({0.f, 0.f, 0.5f}),
           {1.f, 1.f, 1.f},
           {.medium = Medium::Scales, .objectId = 200});

    auto stage = RenderTests::Stage {mesh};
    auto camera = RenderTests::lookFrom(6.25f);
    auto middle = RenderTests::imageSize / 2;

    auto ids = stage.take(ScenePass::Ids, camera).image;
    check(RenderTests::byteOf(ids.at(middle, middle).r) == 200);
    check(RenderTests::byteOf(ids.at(middle, middle).g) == (int) Medium::Scales);
    check(RenderTests::byteOf(ids.at(20, 20).r) == 42);
    check(RenderTests::byteOf(ids.at(20, 20).g) == (int) Medium::Wood);

    auto depth = stage.take(ScenePass::Depth, camera).image;
    auto metresAt = [&](int x, int y)
    {
        auto pixel = depth.at(x, y);
        return (float) RenderTests::byteOf(pixel.r) + pixel.g;
    };

    check(std::abs(metresAt(middle, middle) - 5.25f) < 0.01f);
    check(std::abs(metresAt(20, 20) - 6.25f) < 0.01f);
};

auto tRenderShift = test("Render/shiftSlidesEveryPassAlike") = []
{
    // Small enough for one shadow map to hold, whatever the camera looks at.
    auto mesh = MeshData {};
    addBox(mesh, Frame::at({0.f, 0.f, -0.5f}), {12.f, 12.f, 1.f}, {.tone = 0.7f});
    addBox(mesh, Frame::at({0.3f, -0.7f, 0.5f}), {1.f, 1.2f, 1.f}, {.tone = 0.8f});

    auto stage = RenderTests::Stage {mesh};
    stage.view.sceneRenderer().setLight({.towardLight = {-0.5f, 0.6f, 0.7f}});

    auto plain = RenderTests::lookFrom(6.25f);
    auto shifted = plain;
    shifted.verticalShift = -0.25f;

    // Whole texels of every target, and clear of what lies out of the picture.
    constexpr auto slide = RenderTests::imageSize / 4;
    constexpr auto margin = 40;

    for (auto pass: {ScenePass::Depth,
                     ScenePass::Normals,
                     ScenePass::Value,
                     ScenePass::Marks,
                     ScenePass::Edges,
                     ScenePass::Final})
    {
        auto before = stage.take(pass, plain);
        auto after = stage.take(pass, shifted);
        auto differing = 0;
        auto moved = 0;
        auto compared = 0;

        for (auto y = margin; y < RenderTests::imageSize - slide - margin; ++y)
            for (auto x = margin; x < RenderTests::imageSize - margin; ++x)
            {
                auto to = after.image.at(x, y);
                auto isUnlike = [&](const auto& from)
                {
                    return std::max(std::abs(from.r - to.r), std::abs(from.g - to.g))
                           > 4.f / 255.f;
                };

                differing += isUnlike(before.image.at(x, y + slide)) ? 1 : 0;
                moved += isUnlike(before.image.at(x, y)) ? 1 : 0;
                ++compared;
            }

        check(differing * 200 < compared);

        // There was something in the picture to slide.
        check(moved * 200 > compared);
    }
};

auto tRenderGlassSplit =test("Render/glassShowsWhatIsBehindIt") = []
{
    auto wall = RenderTests::makeSplitWall();
    auto camera = RenderTests::lookFrom(6.f);
    auto bare = RenderTests::Stage {wall};
    auto behind = bare.take(ScenePass::Final, camera).image;

    auto glazed = wall;
    RenderTests::addSolidGlass(glazed, {0.f, -1.f, 1.5f}, 5);
    RenderTests::addSolidGlass(glazed, {0.3f, -1.f, 2.2f}, 6);
    auto stage = RenderTests::Stage {glazed};
    auto seen = stage.take(ScenePass::Final, camera).image;

    check(seen == stage.take(ScenePass::Final, camera).image);

    // Through both glasses, clear of the highlights at their left. The light comes
    // from the eye, so their shadows lie on the wall just behind them.
    auto dark = RenderTests::meanOver(seen, 150, 158);
    auto light = RenderTests::meanOver(seen, 162, 185);
    check(std::abs(dark - RenderTests::meanOver(behind, 150, 158)) < 0.06);
    check(light > RenderTests::meanOver(behind, 162, 185) * 0.7);
    check(light > dark * 4.0);

    // Nothing outside them: no box and no halo.
    auto change = 0.f;

    for (auto y = 100; y < 220; ++y)
        for (auto x: {20, 50, 300, 310})
            change = std::max(change, std::abs(seen.at(x, y).r - behind.at(x, y).r));

    check(change < 0.02f);
};

auto tRenderGlassOrder = test("Render/glassNeedsNoOrder") = []
{
    auto pictureOf = [](bool isNearFirst)
    {
        auto mesh = RenderTests::makeSplitWall();
        RenderTests::addSolidGlass(mesh, {0.f, -1.f, isNearFirst ? 3.f : 1.5f}, 5);
        RenderTests::addSolidGlass(mesh, {0.f, -1.f, isNearFirst ? 1.5f : 3.f}, 5);
        auto stage = RenderTests::Stage {mesh};
        return stage.take(ScenePass::Final, RenderTests::lookFrom(6.f)).image;
    };

    auto one = pictureOf(true);
    auto other = pictureOf(false);
    auto most = 0.f;

    for (auto y = 0; y < RenderTests::imageSize; ++y)
        for (auto x = 0; x < RenderTests::imageSize; ++x)
            most = std::max(most, std::abs(one.at(x, y).r - other.at(x, y).r));

    // The products round in their own order.
    check(most < 0.01f);
};

auto tRenderGlassIds = test("Render/glassGivesItsNearestSurface") = []
{
    auto mesh = RenderTests::makeSplitWall();
    addBox(mesh,
           Frame::at({0.f, 0.f, 1.f}),
           {1.f, 1.f, 1.f},
           {.tone = 0.9f, .medium = Medium::Glass, .objectId = 9});

    auto stage = RenderTests::Stage {mesh};
    auto camera = RenderTests::lookFrom(6.25f);
    auto middle = RenderTests::imageSize / 2;
    auto id = stage.take(ScenePass::Ids, camera).image.at(middle, middle);
    check(RenderTests::byteOf(id.r) == 9);
    check(RenderTests::byteOf(id.g) == (int) Medium::Glass);

    auto depth = stage.take(ScenePass::Depth, camera).image.at(middle, middle);
    auto metres = (float) RenderTests::byteOf(depth.r) + depth.g;
    check(std::abs(metres - 4.75f) < 0.01f);
};

auto tRenderDynamic = test("Render/aBendingMeshUsesItsBuffersAgain") = []
{
    // Stone has a form to describe; cloth has none.
    for (auto medium: {Medium::Cloth, Medium::Stone})
    {
        auto view = SceneView {};
        auto& renderer = view.sceneRenderer();
        auto camera = RenderTests::lookFrom(4.f);
        auto placeAt = [](int frame) { return (float) (frame % 5) * 0.2f - 0.4f; };
        auto meshAt = [&](int frame)
        {
            return RenderTests::makeFigureSizedMesh(
                placeAt(frame), (float) frame * 0.1f, medium);
        };

        auto meshes = Vector<MeshData> {meshAt(0)};
        renderer.setDynamicMeshes(meshes);
        view.show(camera, {MeshInstance {}});
        renderer.setShownPass(ScenePass::Ids);

        auto warmed = 0;
        auto isLatest = true;

        for (auto frame = 1; frame <= 200; ++frame)
        {
            // Twice in a frame, only the second to be seen.
            renderer.updateDynamicMesh(0, meshAt(frame + 2));
            renderer.updateDynamicMesh(0, meshAt(frame));
            auto image = view.renderToPixels(80, 80);

            // The middle row's run of the mesh, against where it should be.
            auto first = 80;
            auto last = -1;

            for (auto x = 0; x < 80; ++x)
                if (RenderTests::byteOf(image.at(x, 40).r) == 7)
                {
                    first = std::min(first, x);
                    last = std::max(last, x);
                }

            auto middle = ((float) (first + last + 1) * 0.5f - 40.f)
                          * (2.f * 4.f * std::tan(MissingFigure::radians(22.5f)))
                          / 80.f;
            isLatest = isLatest && std::abs(middle - placeAt(frame)) < 0.05f;

            if (frame == 10)
                warmed = renderer.dynamicBuffersMade();
        }

        check(isLatest);
        check(warmed > 0 && warmed <= 8);
        check(renderer.dynamicBuffersMade() == warmed);
    }
};

auto tRenderDynamicEqual = test("Render/anUpdatedMeshLooksLikeANewOne") = []
{
    auto camera = RenderTests::lookFrom(3.f);
    auto take = [&](SceneView& view)
    {
        view.show(camera, {MeshInstance {}});
        return view.renderToPixels(RenderTests::imageSize, RenderTests::imageSize);
    };

    auto bent = Vector<MeshData> {RenderTests::makeFigureSizedMesh(0.1f, 2.f)};
    auto fresh = SceneView {};
    fresh.sceneRenderer().setDynamicMeshes(bent);

    auto smaller = MeshData {};
    addBox(smaller, {}, {1.f, 1.f, 1.f}, {.medium = Medium::Glass});
    auto before = Vector<MeshData> {smaller};
    auto updated = SceneView {};
    updated.sceneRenderer().setDynamicMeshes(before);
    take(updated);
    updated.sceneRenderer().updateDynamicMesh(0, bent[0]);

    check(take(updated) == take(fresh));
};

auto tRenderEdges = test("Render/edgesFollowTheTone") = []
{
    auto darkestEdge = [](float tone)
    {
        auto mesh = RenderTests::makeWall({.tone = 0.95f, .objectId = 1});
        addBox(mesh,
               Frame::at({0.f, 0.f, 0.5f}),
               {1.5f, 1.5f, 1.f},
               {.tone = tone, .objectId = 2});

        auto stage = RenderTests::Stage {mesh};
        auto edges = stage.take(ScenePass::Edges, RenderTests::lookFrom(6.f)).image;
        auto darkest = 1.f;

        for (auto x = 0; x < RenderTests::imageSize; ++x)
            darkest = std::min(darkest, edges.at(x, RenderTests::imageSize / 2).r);

        return darkest;
    };

    check(darkestEdge(0.2f) < 0.35f);
    check(darkestEdge(0.95f) > 0.7f);
};
