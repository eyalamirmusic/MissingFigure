#pragma once

#include <Journey/JourneyFile.h>
#include <Journey/MapPrint.h>

#include <future>
#include <optional>

namespace MissingFigure
{
// Writes the journey down and prints its map whenever it changes, away from the
// thread that draws.
class JourneyKeeper
{
public:
    // Without a path nothing is ever written.
    explicit JourneyKeeper(const std::optional<eacp::FilePath>& saveTo);
    ~JourneyKeeper();

    JourneyKeeper(const JourneyKeeper&) = delete;
    JourneyKeeper& operator=(const JourneyKeeper&) = delete;

    // `isNews` when it is worth saving; otherwise only the map differs.
    void changed(const Journey& journey, bool isNews);

    // Now and then: takes what is done and begins what waits.
    void poll();

    // Until everything is written and printed.
    void finish();

    // False when a save could not be written, and nothing newer was since.
    bool saveNow(const Journey& journey);

    bool canSave() const { return path.has_value(); }

    const MapPrint& print() const { return latest; }

    // Counts up with each new print.
    int printCount() const { return prints; }

private:
    struct Task
    {
        Journey journey;
        bool isNews = false;
    };

    void begin();
    void take();

    std::optional<eacp::FilePath> path;
    std::optional<Task> waiting;
    std::future<MapPrint> running;
    MapPrint latest;
    int prints = 0;
};
} // namespace MissingFigure
