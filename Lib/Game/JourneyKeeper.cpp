#include "JourneyKeeper.h"

#include <eacp/Core/Utils/Files.h>
#include <eacp/Core/Utils/Logging.h>

#include <chrono>

namespace MissingFigure
{
namespace
{
bool write(const Journey& journey, const eacp::FilePath& path)
{
    eacp::Files::createDirectories(path.parentDirectory());

    if (saveJourney(journey, path))
        return true;

    eacp::LOG("The journey could not be saved to ", path.str());
    return false;
}
} // namespace

JourneyKeeper::JourneyKeeper(const std::optional<eacp::FilePath>& saveTo)
    : path(saveTo)
{
}

JourneyKeeper::~JourneyKeeper()
{
    finish();
}

void JourneyKeeper::changed(const Journey& journey, bool isNews)
{
    auto wasNews = waiting && waiting->isNews;
    waiting.emplace(Task {journey, isNews || wasNews});
    poll();
}

void JourneyKeeper::poll()
{
    using namespace std::chrono_literals;

    if (running.valid() && running.wait_for(0s) == std::future_status::ready)
        take();

    if (!running.valid() && waiting)
        begin();
}

void JourneyKeeper::begin()
{
    running = std::async(std::launch::async,
                         [task = std::move(*waiting), path = path]
                         {
                             if (task.isNews && path)
                                 write(task.journey, *path);

                             return printMap(task.journey);
                         });
    waiting.reset();
}

void JourneyKeeper::take()
{
    latest = running.get();
    ++prints;
}

void JourneyKeeper::finish()
{
    while (running.valid() || waiting)
    {
        if (!running.valid())
            begin();

        take();
    }
}

bool JourneyKeeper::saveNow(const Journey& journey)
{
    finish();
    return !path || write(journey, *path);
}
} // namespace MissingFigure
