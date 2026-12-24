#include "GameCapture.h"

// The app's own, so that a capture shows what a player would see.
#include "../MissingFigure/GamePicture.h"

#include <World/FixedTimestep.h>

#include <eacp/Core/Core.h>
#include <eacp/Core/Utils/TemporaryFile.h>

namespace MissingFigure
{
namespace
{
std::string shortNumber(double value)
{
    auto text = std::to_string(value + 0.005);
    return text.substr(0, text.find('.') + 3);
}

// Says when the walk comes to a passage, when the places are exchanged, and when it
// leaves, which are the times to take pictures at.
class PassageLog
{
public:
    explicit PassageLog(const GameSession& gameToFollow)
        : game(gameToFollow)
    {
    }

    void follow(double time)
    {
        auto isInsideNow = Vestibule::isInside(game.player().walker().patchId());

        if (isInsideNow != wasInside)
            print(time, isInsideNow ? "enters the passage" : "leaves the passage");

        if (game.shownScene() != shown)
            print(time, "the places are exchanged");

        wasInside = isInsideNow;
        shown = game.shownScene();
    }

    void print(double time, const std::string& what) const
    {
        eacp::Console::print(
            shortNumber(time) + " s, " + std::string {game.scene().name()} + ", "
            + std::string {game.player().walker().patchId()} + ": " + what);
    }

private:
    const GameSession& game;
    bool wasInside = false;
    int shown = game.shownScene();
};
} // namespace

bool GameCapture::write(const GameWalk& walk) const
{
    auto folder = eacp::TemporaryFile {};
    auto picture = GamePicture {openGame(walk, folder.path())};
    picture.setBounds({0.f, 0.f, (float) width, (float) height});

    auto& game = *picture.session();
    auto walker = GameWalker {game, walk};
    auto log = PassageLog {game};
    auto stem = output.str().substr(0, output.str().rfind(".png"));
    auto steps = 0;

    for (auto index = 0; index < times.size(); ++index)
    {
        auto until =
            (int) ((double) times[index] / FixedTimestep::secondsPerStep + 0.5);

        for (; steps < until; ++steps)
        {
            walker.step((float) FixedTimestep::secondsPerStep);
            log.follow((steps + 1) * FixedTimestep::secondsPerStep);
        }

        picture.showPlace(1.f);
        auto image = picture.renderToImage(1.f);

        if (!image.isValid())
            return false;

        auto number = "-" + std::to_string(1000 + index).substr(1);
        auto file = isNumbered ? eacp::FilePath {stem + number + ".png"} : output;
        image.save(file);
        log.print(times[index], "wrote " + file.str());
    }

    if (hasMap)
    {
        game.toggleMap((float) width / (float) height, 1.f);
        game.update(2.f * GameSession::mapSeconds);
        picture.showPlace(1.f);
        auto image = picture.renderToImage(1.f);

        if (!image.isValid())
            return false;

        image.save(eacp::FilePath {stem + "-map.png"});
    }

    return true;
}
} // namespace MissingFigure
