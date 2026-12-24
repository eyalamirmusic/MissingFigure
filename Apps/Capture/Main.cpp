#include "GameCapture.h"

#include <Places/PlaceRegistry.h>
#include <Render/SceneView.h>
#include <Render/ToneFlicker.h>
#include <World/FixedTimestep.h>

#include <eacp/Core/App/Args.h>
#include <eacp/Core/Core.h>

#include <chrono>
#include <limits>
#include <optional>

using namespace eacp;

namespace
{
struct PixelSize
{
    int width = 0;
    int height = 0;
};

std::optional<PixelSize> parseSize(const std::string& text)
{
    auto parts = Strings::split(text, 'x');

    if (parts.size() != 2)
        return {};

    auto width = Strings::tryParseInt(parts[0]);
    auto height = Strings::tryParseInt(parts[1]);
    auto isUsable = [](const std::optional<int>& side)
    { return side && *side > 0 && *side <= 16384; };

    if (!isUsable(width) || !isUsable(height))
        return {};

    return PixelSize {*width, *height};
}

void listViews()
{
    for (const auto& view: MissingFigure::namedViews())
        Console::print(view.name + "  " + view.description);

    Console::print("");
    Console::print("Walks for --game:");

    for (const auto& walk: MissingFigure::gameWalks())
        Console::print(walk.name + "  " + walk.description);
}

// Empty unless they are all times, each later than the one before.
Vector<float> parseTimes(const std::string& text)
{
    auto times = Vector<float> {};

    for (const auto& part: Strings::split(text, ','))
    {
        auto time = Strings::tryParseFloat(part);

        // Written so that it also refuses what is not a number.
        if (!time || !(*time >= 0.f && *time <= 3600.f)
            || (!times.empty() && *time <= times.back()))
            return {};

        times.add(*time);
    }

    return times;
}

void printLoadTime(std::chrono::steady_clock::time_point start, int triangles)
{
    auto passed = std::chrono::duration<double, std::milli> {
        std::chrono::steady_clock::now() - start};
    Console::print("Load " + std::to_string(passed.count()) + " ms, "
                   + std::to_string(triangles) + " static triangles");
}

void printFrameTime(MissingFigure::SceneView& view, PixelSize size, int frames)
{
    auto total = 0.0;
    auto least = std::numeric_limits<double>::max();
    auto passes = Vector<GPU::PassTiming> {};

    for (auto frame = 0; frame < frames; ++frame)
    {
        view.renderToPixels(size.width, size.height);
        const auto& timings = GPU::Device::shared().lastFrameTimings();
        total += timings.milliseconds;

        // The least disturbed frame says the most on a machine doing other work.
        if (timings.milliseconds < least)
        {
            least = timings.milliseconds;
            passes = timings.passes;
        }
    }

    Console::print("GPU " + std::to_string(total / (double) frames)
                   + " ms a frame, at least " + std::to_string(least));

    for (const auto& pass: passes)
        Console::print("  " + pass.label + " " + std::to_string(pass.milliseconds));
}

enum class Motion
{
    Orbit,
    Dolly
};

std::optional<Motion> parseMotion(const std::string& name)
{
    if (name == "orbit")
        return Motion::Orbit;

    if (name == "dolly")
        return Motion::Dolly;

    return {};
}

// Slow enough to follow a mark by eye. Leaves the frames beside `output`.
void captureMotion(MissingFigure::SceneView& view,
                   MissingFigure::Place& place,
                   Motion motion,
                   PixelSize size,
                   const std::string& output)
{
    using MissingFigure::ScenePass;

    constexpr auto frameCount = 24;
    constexpr auto turnPerFrame = 0.006f;
    constexpr auto scalePerFrame = 0.994f;

    auto flicker = MissingFigure::ToneFlicker {};
    auto stem = output.substr(0, output.rfind(".png"));

    for (auto frame = 0; frame < frameCount; ++frame)
    {
        view.show(place.cameraView(1.f), place.instances(1.f));

        auto render = [&](ScenePass pass)
        {
            view.sceneRenderer().setShownPass(pass);
            return view.renderToPixels(size.width, size.height);
        };

        flicker.addFrame({place.cameraView(1.f),
                          render(ScenePass::Value),
                          render(ScenePass::Marks),
                          render(ScenePass::Depth)});

        auto number = std::to_string(100 + frame).substr(1);
        render(ScenePass::Final).save(FilePath {stem + "-" + number + ".png"});

        if (motion == Motion::Orbit)
            place.look({turnPerFrame, 0.f});
        else
            place.scaleDistance(scalePerFrame);
    }

    Console::print("Flicker, mean " + std::to_string(flicker.mean()) + ", 99% under "
                   + std::to_string(flicker.percentile(0.99)) + ", most "
                   + std::to_string(flicker.percentile(1.0)));
}

int capture(int argc, char* argv[])
{
    auto viewName = MissingFigure::namedViews().front().name;
    auto sizeText = std::string {"1280x720"};
    auto output = FilePath {"captures/view.png"};
    auto seconds = 0.f;
    auto passName = std::string {"final"};
    auto timedFrames = 0;
    auto motionName = std::string {};
    auto gameName = std::string {};
    auto timesText = std::string {};
    auto hasMap = false;
    auto shouldList = false;

    auto parser = Args::Parser {"Capture", "Renders a named view to a PNG."};
    parser.option("--view", viewName, "The named view to render");
    parser.option("--size", sizeText, "The image's size in pixels, WxH");
    parser.option("--out", output, "The PNG to write");
    parser.option("--time", seconds, "Seconds to simulate first").atLeast(0.f);
    parser.option(
        "--pass", passName, "final, value, normals, marks, edges, ids or depth");
    parser.option("--frames", timedFrames, "Also time the load and this many frames")
        .atLeast(0);
    parser.option("--motion",
                  motionName,
                  "orbit or dolly: write 24 frames and measure the marks' flicker");
    parser.option("--game",
                  gameName,
                  "Instead of a view, the game walking by itself; see --list");
    parser.option("--times",
                  timesText,
                  "With --game: rising seconds, such as 30,31.5; numbers the files");
    parser.flag(
        "--map", hasMap, "With --game: at the end also the map, as -map.png");
    parser.flag("--list", shouldList, "List the views and walks and exit");

    if (auto exitCode = parser.exitCodeFor(parser.parse(argc, argv)))
        return *exitCode;

    if (shouldList)
    {
        listViews();
        return 0;
    }

    const auto* named = MissingFigure::findNamedView(viewName);

    if (named == nullptr)
        return parser.fail("no view named '" + viewName + "'; see --list");

    auto size = parseSize(sizeText);

    if (!size)
        return parser.fail("--size must be WxH, such as 1280x720");

    auto shownPass = MissingFigure::findScenePass(passName);

    if (!shownPass)
        return parser.fail("no pass named '" + passName + "'");

    auto motion = parseMotion(motionName);

    if (!motionName.empty() && !motion)
        return parser.fail("no motion named '" + motionName + "'");

    if (gameName.empty() && !timesText.empty())
        return parser.fail("--times needs --game");

    if (!gameName.empty())
    {
        const auto* walk = MissingFigure::findGameWalk(gameName);

        if (walk == nullptr)
            return parser.fail("no walk named '" + gameName + "'; see --list");

        if (motion || timedFrames > 0 || passName != "final")
            return parser.fail("--game takes no --pass, --frames or --motion");

        auto isNumbered = !timesText.empty();
        auto times = isNumbered ? parseTimes(timesText) : Vector<float> {seconds};

        if (times.empty())
            return parser.fail("--times must be rising seconds, such as 30,31.5");

        auto game = MissingFigure::GameCapture {.times = times,
                                                .width = size->width,
                                                .height = size->height,
                                                .output = output,
                                                .isNumbered = isNumbered,
                                                .hasMap = hasMap};
        return game.write(*walk) ? 0 : parser.fail("the game could not be rendered");
    }

    using Timestep = MissingFigure::FixedTimestep;

    auto place = named->open();
    auto steps = (int) ((double) seconds / Timestep::secondsPerStep + 0.5);

    for (auto step = 0; step < steps; ++step)
        place->step({}, (float) Timestep::secondsPerStep);

    place->bendMeshes(1.f);

    auto view = MissingFigure::SceneView {};
    const auto& meshes = place->meshes();
    auto loadStart = std::chrono::steady_clock::now();
    view.sceneRenderer().setLight(place->light());
    view.sceneRenderer().setStaticMesh(meshes.staticMesh);
    view.sceneRenderer().setDynamicMeshes(meshes.dynamicMeshes);

    if (timedFrames > 0)
        printLoadTime(loadStart, meshes.staticMesh.triangleCount());

    if (motion)
    {
        captureMotion(view, *place, *motion, *size, output.str());
        return 0;
    }

    view.sceneRenderer().setShownPass(*shownPass);
    view.show(place->cameraView(1.f), place->instances(1.f));

    auto image = view.renderToPixels(size->width, size->height);

    if (timedFrames > 0)
        printFrameTime(view, *size, timedFrames);

    if (!image.isValid())
        return parser.fail("the view could not be rendered");

    image.save(output);
    Console::print("Wrote " + output.str());

    return 0;
}
} // namespace

int main(int argc, char* argv[])
{
    return Apps::runConsole(argc, argv, [&] { return capture(argc, argv); });
}
