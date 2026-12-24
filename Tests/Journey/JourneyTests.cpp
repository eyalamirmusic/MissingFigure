#include <Canal/CanalLayout.h>
#include <Court/CourtLayout.h>
#include <Journey/JourneyFile.h>
#include <Journey/MapCamera.h>

#include <NanoTest/NanoTest.h>
#include <eacp/Core/Utils/Files.h>
#include <eacp/Core/Utils/TemporaryFile.h>

#include <algorithm>
#include <cmath>
#include <filesystem>

using namespace nano;
using namespace MissingFigure;

namespace JourneyChecks
{
namespace Files = eacp::Files;

// A directory of its own, gone with it.
struct SaveFolder
{
    SaveFolder() { Files::createDirectories(folder.path()); }

    eacp::FilePath file() const { return folder.path() / "journey.json"; }

    eacp::TemporaryFile folder;
};

Journey explored()
{
    auto journey = Journey {};
    journey.arriveAt("court.book-landing");
    journey.arriveAt("desk.page");
    journey.arriveAt("desk.margin");
    journey.arriveAt("canal.towpath");
    journey.stand({"canal.panel",
                   {"service.ledge", {0.3f, -2.4f}, {0.6f, 0.8f}},
                   PlayerForm::Ink},
                  true);
    return journey;
}

Journey everywhere()
{
    auto journey = Journey {};
    journey.commit(spanBuiltChange);

    for (const auto& place: worldGraph().places())
        journey.arriveAt(place.id);

    return journey;
}

// Printed ink within this distance of a point of the sheet.
int inkNear(const MapPrint& print, const Vec2& point, float within)
{
    auto count = 0;

    for (const auto& vertex: print.mesh.vertices)
    {
        auto place = Vec2 {vertex.position.x, -vertex.position.z};

        if (vertex.tone < 0.5f && distance(place, point) < within)
            ++count;
    }

    return count;
}

bool isSame(const MeshData& a, const MeshData& b)
{
    auto isSameVertex = [](const MeshVertex& one, const MeshVertex& other)
    { return one.position == other.position && one.tone == other.tone; };

    return a.indices == b.indices && a.vertices.size() == b.vertices.size()
           && std::equal(a.vertices.begin(),
                         a.vertices.end(),
                         b.vertices.begin(),
                         isSameVertex);
}
} // namespace JourneyChecks

using namespace JourneyChecks;

auto tJourneyConnected = test("Journey/everyPlaceIsReachedWithNoPuzzleSolved") = []
{
    const auto& graph = worldGraph();

    for (const auto& place: graph.places())
    {
        auto needsSpan = place.id == "canal.span" || place.id == "canal.underside";
        auto isStart = place.id == graph.start().id;

        auto before = graph.route(graph.start().id, place.id, {});
        check(before.empty() == (needsSpan || isStart), place.id);

        auto after = graph.route(graph.start().id, place.id, {spanBuiltChange});
        check(after.empty() == isStart, place.id);
    }
};

auto tJourneyCircuit = test("Journey/theDomesticCircuitClosesWithoutTheSpan") = []
{
    // Leave by the book and come home by the low door without retracing a path.
    const auto& graph = worldGraph();
    auto stops = Vector<std::string> {"court.stairs",
                                      "court.book-landing",
                                      "desk.page",
                                      "desk.margin",
                                      "canal.towpath",
                                      "court.mill-door",
                                      "court.stairs"};

    for (auto index = 0; index + 1 < stops.size(); ++index)
    {
        const auto* path = graph.pathBetween(stops[index], stops[index + 1]);
        check(path != nullptr && path->opensWith.empty());
    }
};

auto tJourneyReverses = test("Journey/everyPathIsWalkedBothWays") = []
{
    const auto& graph = worldGraph();

    for (const auto& changes: {WorldChanges {}, WorldChanges {spanBuiltChange}})
    {
        for (const auto& path: graph.paths())
        {
            auto there = graph.route(path.from, path.to, changes);
            auto back = graph.route(path.to, path.from, changes);
            check(there.size() == back.size(), path.id);

            if (isOpen(path, changes))
            {
                check(there == Vector<std::string> {path.id});
                check(back == there);
            }
        }
    }
};

auto tJourneyShortcut = test("Journey/theSpanIsAShorterWay") = []
{
    const auto& graph = worldGraph();
    auto around = graph.route("canal.panel", "canal.far-stair", {});
    auto across = graph.route("canal.panel", "canal.far-stair", {spanBuiltChange});
    check(around.size() == 3);
    check(across == Vector<std::string> {"span-foot", "span-head"});
};

auto tJourneyAnchors = test("Journey/namesAnchorsAndPatchesThePlacesHave") = []
{
    const auto& graph = worldGraph();

    auto hasAnchor = [](const std::string& scene, const std::string& anchor)
    {
        return scene == "court"
                   ? courtLayout().findAnchor(anchor) != nullptr
                   : scene == "canal" && canalLayout().findAnchor(anchor) != nullptr;
    };

    for (const auto& place: graph.places())
        check(place.anchor.empty() || hasAnchor(place.scene, place.anchor),
              place.id);

    for (const auto& path: graph.paths())
    {
        const auto& from = graph.findPlace(path.from)->scene;
        const auto& to = graph.findPlace(path.to)->scene;
        check(path.fromAnchor.empty() || hasAnchor(from, path.fromAnchor), path.id);
        check(path.toAnchor.empty() || hasAnchor(to, path.toAnchor), path.id);
    }

    for (const auto& anchor: canalLayout().anchors)
        check(graph.placeOfPatch("canal", anchor.patch) != nullptr, anchor.id);

    auto placeAt = [&](std::string_view patch)
    { return graph.placeOfPatch("canal", patch)->id; };

    check(placeAt("towpath.west") == "canal.towpath");
    check(placeAt("mill.stair.lower") == "canal.mill");
    check(placeAt("span.stair") == "canal.span");
    check(placeAt("span.underside") == "canal.underside");
    check(placeAt("span.threshold") == "canal.panel");
    check(graph.placeOfPatch("nowhere", "towpath") == nullptr);
};

auto tJourneyLater = test("Journey/aLaterDistrictIsOnlyMoreData") = []
{
    auto graph = worldGraph();
    graph.add(
        {.places = {{.id = "fields.dyke", .district = "fields"}},
         .paths = {
             {.id = "garden-gate", .from = "court.garden", .to = "fields.dyke"}}});

    check(graph.route("desk.page", "fields.dyke", {}).size() == 4);
    check(!printMap(Journey {graph}).mesh.isEmpty());
};

auto tJourneyOnce = test("Journey/aChangeIsCommittedOnce") = []
{
    auto journey = explored();
    const auto& foot = *worldGraph().findPath("span-foot");

    check(!journey.isOpen(foot));
    check(!journey.isDiscovered(foot));
    check(!journey.arriveAt("canal.panel"));

    check(journey.commit(spanBuiltChange));
    check(!journey.commit(spanBuiltChange));
    check(journey.record().changes.size() == 1);
    check(journey.isOpen(foot));
    check(journey.isDiscovered(foot));
    check(!journey.isWalked(foot));

    check(!journey.commit("canal.no-such-thing"));
    check(!journey.arriveAt("no.such-place"));

    check(journey.arriveAt("canal.span"));
    check(journey.isWalked(foot));
    check(!journey.arriveAt("canal.panel"));

    // Nothing takes it back.
    check(!journey.recordSpan({SpanState::Folding, 0.5f}));
    check(journey.record().span.state == SpanState::Built);
};

auto tJourneyBird = test("Journey/aChangeThatOpensNothingIsSavedToo") = []
{
    auto folder = SaveFolder {};
    auto journey = explored();
    auto paths = journey.record().paths;

    check(journey.commit(birdFlownChange));
    check(!journey.commit(birdFlownChange));
    check(journey.record().paths == paths);

    check(saveJourney(journey, folder.file()));
    check(loadJourney(folder.file()).journey.hasChange(birdFlownChange));
};

auto tJourneyWalks = test("Journey/onlyOpenPathsAreWalked") = []
{
    auto journey = Journey {};
    journey.arriveAt("canal.panel");
    journey.arriveAt("canal.span");
    check(journey.record().walked.empty());
};

auto tJourneyRoundTrip = test("Journey/aSaveComesBackTheSame") = []
{
    auto folder = SaveFolder {};
    auto journey = explored();
    journey.recordSpan({SpanState::Built, 1.f});
    journey.stand({"canal.span",
                   {"span.stair", {0.1f, 1.f / 3.f}, {0.f, -1.f}},
                   PlayerForm::Lizard},
                  false);

    check(loadJourney(folder.file()).result == JourneyLoad::Fresh);
    check(saveJourney(journey, folder.file()));

    auto loaded = loadJourney(folder.file());
    check(loaded.result == JourneyLoad::Loaded);
    check(loaded.canSave());
    check(loaded.journey.record() == journey.record());
    check(loaded.journey.record().safeStand.pose.patch == "service.ledge");

    // A second generation too, in a folder that was not there.
    auto deeper = folder.folder.path() / "books/first/journey.json";
    check(saveJourney(loaded.journey, deeper));
    check(Files::readFile(deeper) == Files::readFile(folder.file()));
};

auto tJourneyFold = test("Journey/anInterruptedFoldComesBackComplete") = []
{
    auto folder = SaveFolder {};

    auto resumed = [&](const SpanSave& span)
    {
        auto journey = explored();
        auto carried = journey.record().stand;
        carried.pose = {"sheet", {0.2f, 0.4f}, {0.f, 1.f}};
        journey.stand(carried, false);
        journey.recordSpan(span);
        saveJourney(journey, folder.file());
        return loadJourney(folder.file()).journey;
    };

    auto folding = resumed({SpanState::Folding, 0.4f});
    check(folding.record().span == SpanSave {SpanState::Built, 1.f});
    check(folding.hasChange(spanBuiltChange));
    check(folding.record().stand.pose.patch == "service.ledge");

    auto pressing = resumed({SpanState::Pressing, 0.f});
    check(pressing.record().span == SpanSave {});
    check(!pressing.hasChange(spanBuiltChange));
    check(pressing.record().stand.pose.patch == "service.ledge");
};

auto tJourneyUnknown = test("Journey/unknownIdsAreKeptAndIgnored") = []
{
    auto parsed = parseJourney(R"({
        "version": 1,
        "places": ["court.stairs", "tower.top", 7, "desk.page"],
        "walked": ["sky-bridge"],
        "changes": ["tower.lit"],
        "player": {"place": "tower.top", "form": "bird", "patch": "roof",
                   "position": [1], "heading": [0, 0]}
    })");
    check(parsed.has_value());

    auto journey = Journey {worldGraph(), parsed->record};
    check(journey.place().id == "court.stairs");
    check(journey.isDiscovered(*worldGraph().findPlace("desk.page")));
    check(!printMap(journey).mesh.isEmpty());

    auto again = parseJourney(printJourney(journey.record()));
    check(again->record.places.contains("tower.top"));
    check(again->record.walked.contains("sky-bridge"));
    check(again->record.changes.contains("tower.lit"));
};

auto tJourneyInterrupted = test("Journey/anInterruptedWriteLeavesTheOldSave") = []
{
    namespace fs = std::filesystem;

    auto folder = SaveFolder {};
    check(saveJourney(Journey {}, folder.file()));
    auto old = Files::readFile(folder.file());

    // What a crash halfway leaves: part of the new file under its temporary name.
    auto half = printJourney(explored().record());
    Files::writeFile(folder.folder.path() / "journey.json.tmp",
                     std::string_view {half}.substr(0, half.size() / 2));
    check(loadJourney(folder.file()).result == JourneyLoad::Loaded);
    check(Files::readFile(folder.file()) == old);

    // Nowhere to write the new one.
    auto directory = fs::path {folder.folder.path().str()};
    fs::permissions(directory, fs::perms::owner_read | fs::perms::owner_exec);
    auto wasSaved = saveJourney(explored(), folder.file());
    fs::permissions(directory, fs::perms::owner_all);

    check(Files::readFile(folder.file())
          == (wasSaved ? printJourney(explored().record()) : old));
};

auto tJourneyDamaged = test("Journey/aDamagedFileIsSetAside") = []
{
    auto whole = printJourney(explored().record());
    auto cases = Vector<std::string> {whole.substr(0, whole.size() / 2),
                                      "",
                                      "[]",
                                      "{}",
                                      R"({"version": "one", "places": []})",
                                      R"({"version": 0, "places": []})",
                                      R"({"version": 1})"};

    for (const auto& text: cases)
    {
        auto folder = SaveFolder {};
        Files::writeFile(folder.file(), text);

        auto loaded = loadJourney(folder.file());
        check(loaded.result == JourneyLoad::Damaged, text);
        check(loaded.canSave());
        check(loaded.journey.record() == Journey {}.record());
        check(!Files::exists(folder.file()));
        check(Files::readFile(loaded.setAside) == text);

        // The next one does not land on the first.
        Files::writeFile(folder.file(), "again");
        check(loadJourney(folder.file()).setAside != loaded.setAside);
        check(Files::readFile(loaded.setAside) == text);
    }
};

auto tJourneyNewer = test("Journey/aNewerFileIsKeptAndRead") = []
{
    auto folder = SaveFolder {};
    auto text = std::string {R"({"version": 9, "ink": {"left": 3},
        "places": ["court.stairs", "canal.mill"], "player": {"place": "canal.mill"}})"};
    Files::writeFile(folder.file(), text);

    auto loaded = loadJourney(folder.file());
    check(loaded.result == JourneyLoad::Newer);
    check(loaded.canSave());
    check(loaded.journey.place().id == "canal.mill");
    check(Files::readFile(loaded.setAside) == text);

    check(saveJourney(loaded.journey, folder.file()));
    check(loadJourney(folder.file()).result == JourneyLoad::Loaded);
    check(Files::readFile(loaded.setAside) == text);
};

auto tJourneyUndiscovered = test("Journey/undiscoveredPlacesDrawNothing") = []
{
    auto start = printMap(Journey {});
    auto all = printMap(everywhere());

    for (const auto& place: worldGraph().places())
    {
        auto within = place.map.size * 0.3f;
        check(inkNear(all, place.map.middle, within) > 0, place.id);

        if (place.id != worldGraph().start().id)
            check(inkNear(start, place.map.middle, within) == 0, place.id);
    }

    // Most of the first sheet is bare.
    check(inkNear(start, {0.35f, -0.1f}, 0.25f) == 0);
};

auto tJourneyGrows = test("Journey/eachPlaceAddsToThePrint") = []
{
    auto journey = Journey {};
    journey.commit(spanBuiltChange);

    for (const auto& place: worldGraph().places())
    {
        if (place.id == worldGraph().start().id)
            continue;

        auto within = place.map.size * 0.3f;
        auto before = inkNear(printMap(journey), place.map.middle, within);
        journey.arriveAt(place.id);
        auto after = inkNear(printMap(journey), place.map.middle, within);
        check(after > 0 && after >= before, place.id);
    }
};

auto tJourneySpan = test("Journey/theSpanChangesTheMap") = []
{
    auto journey = explored();
    const auto& span = *worldGraph().findPlace("canal.span");
    auto before = printMap(journey);

    journey.recordSpan({SpanState::Folding, 0.5f});
    check(isSame(printMap(journey).mesh, before.mesh));

    journey.recordSpan({SpanState::Built, 1.f});
    auto after = printMap(journey);
    check(!isSame(after.mesh, before.mesh));
    check(inkNear(after, span.map.middle, 0.03f)
          > inkNear(before, span.map.middle, 0.03f) + 20);
};

auto tJourneySame = test("Journey/thePrintIsAlwaysTheSame") = []
{
    auto journey = everywhere();
    auto print = printMap(journey);
    check(isSame(print.mesh, printMap(journey).mesh));

    auto loaded =
        Journey {worldGraph(), parseJourney(printJourney(journey.record()))->record};
    check(isSame(print.mesh, printMap(loaded).mesh));
};

auto tJourneySheet = test("Journey/thePrintStaysOnItsSheet") = []
{
    const auto& mesh = printMap(everywhere()).mesh;
    check(mesh.triangleCount() < 400000);

    for (const auto& vertex: mesh.vertices)
    {
        check(std::isfinite(vertex.position.x + vertex.position.y));
        check(std::abs(vertex.position.x) <= mapSheetSize.x * 0.5f);
        check(std::abs(vertex.position.z) <= mapSheetSize.y * 0.5f);
        check(vertex.position.y >= 0.f && vertex.position.y < 0.01f);
    }

    for (auto index = 0; index < mesh.indices.size(); index += 3)
    {
        auto corner = [&](int offset)
        { return mesh.vertices[(int) mesh.indices[index + offset]].position; };

        auto across = cross(corner(1) - corner(0), corner(2) - corner(0));
        check(across.y > -1.e-9f);
    }
};

auto tJourneyForms = test("Journey/thePlayerIsDrawnInTheirForm") = []
{
    auto journey = Journey {};
    auto prints = Vector<MapPrint> {};

    for (auto form: {PlayerForm::Person, PlayerForm::Lizard, PlayerForm::Ink})
    {
        journey.stand({"court.stairs", {}, form}, false);
        prints.add(printMap(journey));
        check(prints.back().player == worldGraph().start().map.stand);
        check(inkNear(prints.back(), prints.back().player, 0.04f) > 20);
    }

    check(!isSame(prints[0].mesh, prints[1].mesh));
    check(!isSame(prints[1].mesh, prints[2].mesh));
};

auto tJourneyStream = test("Journey/theStreamIsDrawnOnceItIsThere") = []
{
    auto journey = Journey {};
    journey.stand({"fields.land", {}}, false);
    auto before = printMap(journey);
    check(journey.commit(streamRisenChange));
    check(!journey.commit(streamRisenChange));
    check(!isSame(before.mesh, printMap(journey).mesh));
};

auto tJourneyCamera = test("Journey/closingTheMapReturnsTheSameView") = []
{
    auto present = CameraView {};
    present.frame = Frame::fromUpAndForward({12.3f, -4.5f, 6.7f},
                                            normalize(Vec3 {0.2f, 0.9f, 0.3f}),
                                            {0.4f, 0.1f, -1.f});
    present.verticalFov = 0.71f;

    auto camera = MapCamera {present, {-0.2f, 0.13f}, 1.6f};
    auto closed = camera.viewAt(0.f);
    check(closed.frame == present.frame);
    check(closed.verticalFov == present.verticalFov);
    check(closed.nearPlane == present.nearPlane);
    check(closed.farPlane == present.farPlane);

    auto previous = present.frame;

    for (auto step = 1; step <= 400; ++step)
    {
        auto view = camera.viewAt((float) step / 400.f);
        check(view.frame.up == present.frame.up);
        check(view.frame.forward == present.frame.forward);

        // Ever backward, and never a jump.
        auto moved = view.frame.position - previous.position;
        check(length(moved) < 0.03f);
        check(dot(moved, present.frame.forward) < 1.e-6f);
        previous = view.frame;
    }

    // The player is in the middle when the paper appears.
    auto clip = [&](float progress, const Vec2& point)
    {
        auto world = camera.sheet().pointAlong(point.x, 0.f, point.y);
        auto place = camera.viewAt(progress).viewProjectionMatrix(1.6f)
                     * Vec4 {world.x, world.y, world.z, 1.f};
        return Vec3 {place.x / place.w, place.y / place.w, place.z / place.w};
    };

    auto met = clip(MapCamera::passing, {-0.2f, 0.13f});
    check(std::abs(met.x) < 0.01f && std::abs(met.y) < 0.01f);
    check(met.z > 0.f && met.z < 1.f);

    // And the whole sheet, right way up, at the end.
    auto corner = clip(1.f, mapSheetSize * 0.5f);
    check(corner.x > 0.6f && corner.x < 1.f);
    check(corner.y > 0.6f && corner.y < 1.f);
};
