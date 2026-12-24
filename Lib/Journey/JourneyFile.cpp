#include "JourneyFile.h"

#include <Miro/Json.h>
#include <eacp/Core/Utils/Files.h>

#include <array>
#include <cmath>
#include <exception>
#include <limits>

namespace MissingFigure
{
namespace
{
namespace Json = Miro::Json;
namespace Files = eacp::Files;

template <typename Value>
struct Named
{
    Value value;
    const char* name;
};

constexpr auto formNames =
    std::array {Named<PlayerForm> {PlayerForm::Person, "person"},
                Named<PlayerForm> {PlayerForm::Lizard, "lizard"},
                Named<PlayerForm> {PlayerForm::Ink, "ink"}};

constexpr auto spanNames =
    std::array {Named<SpanState> {SpanState::Untouched, "untouched"},
                Named<SpanState> {SpanState::Pressing, "pressing"},
                Named<SpanState> {SpanState::Folding, "folding"},
                Named<SpanState> {SpanState::Built, "built"}};

template <typename Names, typename Value>
std::string nameOf(const Names& names, Value value)
{
    for (const auto& named: names)
        if (named.value == value)
            return named.name;

    return names.front().name;
}

template <typename Names, typename Value>
void readName(const Names& names, const Json::Value* json, Value& value)
{
    if (json == nullptr || !json->isString())
        return;

    for (const auto& named: names)
        if (json->asString() == named.name)
            value = named.value;
}

// The shortest decimal that reads back as the same float: 0.3, not
// 0.30000001192092896.
double decimalOf(float value)
{
    for (auto scale = 1.0; scale < 1.e10; scale *= 10.0)
    {
        auto candidate = std::round((double) value * scale) / scale;

        if ((float) candidate == value)
            return candidate;
    }

    return value;
}

Json::Value toJson(const Vec2& value)
{
    return Json::Array {decimalOf(value.x), decimalOf(value.y)};
}

Json::Value toJson(const Vector<std::string>& ids)
{
    auto result = Json::Array {};

    for (const auto& id: ids)
        result.add(id);

    return result;
}

Json::Value toJson(const JourneyStand& stand)
{
    auto result = Json::Object {};
    result["place"] = stand.place;
    result["form"] = nameOf(formNames, stand.form);
    result["patch"] = stand.pose.patch;
    result["position"] = toJson(stand.pose.position);
    result["heading"] = toJson(stand.pose.heading);
    return result;
}

void read(const Json::Value* json, std::string& text)
{
    if (json != nullptr && json->isString())
        text = json->asString();
}

bool read(const Json::Value* json, float& number)
{
    if (json == nullptr || !json->isNumber()
        || std::abs(json->asNumber()) > std::numeric_limits<float>::max())
        return false;

    number = (float) json->asNumber();
    return true;
}

bool read(const Json::Value* json, Vec2& point)
{
    if (json == nullptr || !json->isArray() || json->asArray().size() != 2)
        return false;

    auto result = Vec2 {};

    if (!read(&json->asArray()[0], result.x) || !read(&json->asArray()[1], result.y))
        return false;

    point = result;
    return true;
}

void read(const Json::Value* json, Vector<std::string>& ids)
{
    if (json == nullptr || !json->isArray())
        return;

    for (const auto& id: json->asArray())
        if (id.isString())
            ids.addIfNotThere(id.asString());
}

void read(const Json::Value* json, JourneyStand& stand)
{
    if (json == nullptr || !json->isObject())
        return;

    const auto& object = json->asObject();
    read(Json::find(object, "place"), stand.place);
    readName(formNames, Json::find(object, "form"), stand.form);
    read(Json::find(object, "patch"), stand.pose.patch);

    // Half a position is worse than none.
    if (!read(Json::find(object, "position"), stand.pose.position))
        stand.pose.patch.clear();

    auto heading = Vec2 {};

    if (read(Json::find(object, "heading"), heading) && length(heading) > 1.e-3f)
        stand.pose.heading =
            std::abs(length(heading) - 1.f) < 1.e-5f ? heading : normalize(heading);
}

void read(const Json::Value* json, SpanSave& span)
{
    if (json == nullptr || !json->isObject())
        return;

    const auto& object = json->asObject();
    readName(spanNames, Json::find(object, "state"), span.state);

    if (read(Json::find(object, "progress"), span.progress))
        span.progress = std::fmin(std::fmax(span.progress, 0.f), 1.f);
}

std::optional<ParsedJourney> readJourney(std::string_view text)
{
    const auto json = Json::parse(text);

    if (!json.isObject())
        return {};

    const auto& object = json.asObject();
    const auto* version = Json::find(object, "version");
    const auto* places = Json::find(object, "places");

    if (version == nullptr || !version->isInteger() || version->asInteger() < 1
        || version->asInteger() > std::numeric_limits<int>::max())
        return {};

    auto result = ParsedJourney {.version = (int) version->asInteger()};

    // Without its places it is something else, unless a later version moved them.
    if (result.version <= journeyVersion
        && (places == nullptr || !places->isArray()))
        return {};

    auto& record = result.record;
    read(places, record.places);
    read(Json::find(object, "paths"), record.paths);
    read(Json::find(object, "walked"), record.walked);
    read(Json::find(object, "changes"), record.changes);
    read(Json::find(object, "player"), record.stand);
    read(Json::find(object, "safe"), record.safeStand);
    read(Json::find(object, "span"), record.span);
    return result;
}

eacp::FilePath moveAside(const eacp::FilePath& path, const std::string& suffix)
{
    auto target = Files::nonexistentSibling(path.withSuffix(suffix));
    return Files::isFile(path) && Files::moveFile(path, target) ? target
                                                                : eacp::FilePath {};
}
} // namespace

std::string printJourney(const JourneyRecord& record)
{
    auto span = Json::Object {};
    span["state"] = nameOf(spanNames, record.span.state);
    span["progress"] = decimalOf(record.span.progress);

    auto root = Json::Object {};
    root["version"] = journeyVersion;
    root["places"] = toJson(record.places);
    root["paths"] = toJson(record.paths);
    root["walked"] = toJson(record.walked);
    root["changes"] = toJson(record.changes);
    root["player"] = toJson(record.stand);
    root["safe"] = toJson(record.safeStand);
    root["span"] = span;
    return Json::print(Json::Value {root}, 4) + "\n";
}

std::optional<ParsedJourney> parseJourney(std::string_view text)
{
    try
    {
        return readJourney(text);
    }
    catch (const std::exception&)
    {
        return {};
    }
}

bool saveJourney(const Journey& journey, const eacp::FilePath& path)
{
    try
    {
        auto folder = path.parentDirectory();

        if (!folder.empty() && !Files::createDirectories(folder))
            return false;

        Files::writeFileAtomically(path, printJourney(journey.record()));
        return true;
    }
    catch (const std::exception&)
    {
        return false;
    }
}

bool LoadedJourney::canSave() const
{
    return result == JourneyLoad::Fresh || result == JourneyLoad::Loaded
           || !setAside.empty();
}

LoadedJourney loadJourney(const eacp::FilePath& path, const WorldGraph& graph)
{
    if (!Files::exists(path))
        return {Journey {graph}, JourneyLoad::Fresh, {}};

    auto parsed = std::optional<ParsedJourney> {};

    try
    {
        parsed = parseJourney(Files::readFile(path));
    }
    catch (const std::exception&)
    {
    }

    if (!parsed)
        return {Journey {graph}, JourneyLoad::Damaged, moveAside(path, ".damaged")};

    auto journey = Journey {graph, parsed->record};

    if (parsed->version > journeyVersion)
        return {journey,
                JourneyLoad::Newer,
                moveAside(path, ".version-" + std::to_string(parsed->version))};

    return {journey, JourneyLoad::Loaded, {}};
}
} // namespace MissingFigure
