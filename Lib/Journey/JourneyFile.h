#pragma once

#include "Journey.h"

#include <eacp/Core/Utils/FilePath.h>

#include <optional>

namespace MissingFigure
{
constexpr auto journeyVersion = 1;

// Indented JSON.
std::string printJourney(const JourneyRecord& record);

struct ParsedJourney
{
    int version = 0;
    JourneyRecord record;
};

// Nothing when it is not a journey. A newer one gives what this version can read;
// single entries that make no sense are left out.
std::optional<ParsedJourney> parseJourney(std::string_view text);

// Writes beside the file and renames over it, so there is always a whole one. False
// when it could not, and then the old one is untouched.
bool saveJourney(const Journey& journey, const eacp::FilePath& path);

enum class JourneyLoad
{
    // There was no file.
    Fresh,
    Loaded,

    // A new journey; the file could not be read.
    Damaged,

    // Written by a later version; holds what this one understood.
    Newer
};

struct LoadedJourney
{
    // False when a file that should be kept could not be moved out of the way.
    // Saving would then lose it.
    bool canSave() const;

    Journey journey;
    JourneyLoad result = JourneyLoad::Fresh;

    // Where a damaged or newer file now is.
    eacp::FilePath setAside;
};

// Never throws. Save soon after a Newer one: its file has moved.
LoadedJourney loadJourney(const eacp::FilePath& path,
                          const WorldGraph& graph = worldGraph());
} // namespace MissingFigure
