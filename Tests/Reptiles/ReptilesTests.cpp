#include <Desk/DeskPlace.h>
#include <Lizard/TileOutline.h>
#include <Reptiles/ReptilesPlace.h>

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <cmath>
#include <cstdio>

using namespace nano;
using namespace MissingFigure;

namespace ReptileChecks
{
// Of a flat animal, where the tail ends.
constexpr auto tailCorner = 50;

struct PrintedAnimal
{
    // In the study's picture coordinates.
    Vec2 nose;
    Vec2 tail;

    // Degrees clockwise from straight away from the viewer.
    float heading = 0.f;
    bool isSolid = true;
};

const Array<PrintedAnimal, 8>& printedAnimals()
{
    static const auto printed = Array<PrintedAnimal, 8> {
        PrintedAnimal {{0.39f, 0.79f}, {0.33f, 0.63f}, 158.f, false},
        PrintedAnimal {{0.54f, 0.67f}, {0.44f, 0.81f}, 33.f, false},
        PrintedAnimal {{0.75f, 0.58f}, {0.58f, 0.69f}, 67.f},
        PrintedAnimal {{0.71f, 0.41f}, {0.80f, 0.58f}, -20.f},
        PrintedAnimal {{0.55f, 0.20f}, {0.68f, 0.38f}, -43.f},
        PrintedAnimal {{0.33f, 0.07f}, {0.52f, 0.16f}, -57.f},
        PrintedAnimal {{0.13f, 0.27f}, {0.20f, 0.09f}, -168.f},
        PrintedAnimal {{0.20f, 0.46f}, {0.13f, 0.32f}, 159.f, false}};

    return printed;
}

// Of the picture's height.
float pictureGap(const Vec2& one, const Vec2& other)
{
    auto apart = one - other;
    return length(Vec2 {apart.x * DeskLayout::pictureAspect, apart.y});
}

int tailVertex(const LizardMesh& lizard)
{
    static const auto found = [&]
    {
        auto ground = LizardSurface {
            [](const Vec2& offset)
            { return LizardGround {{offset.x, 0.f, -offset.y}}; }};
        auto flat = LizardMesh {};
        flat.update(ground,
                    LizardGait {ground},
                    {.emergence = LizardEmergence::uniform(0.f)});

        auto nearest = 0;
        auto smallest = 1.e6f;

        for (auto vertex: lizard.contour())
        {
            const auto& at = flat.data().vertices[vertex].position;
            auto gap = length(Vec2 {at.x, -at.z} - tileOutline()[tailCorner]);

            if (gap < smallest)
            {
                smallest = gap;
                nearest = vertex;
            }
        }

        return nearest;
    }();

    return found;
}

// An animal alone on the round, posed as the place poses its own.
struct Walker
{
    explicit Walker(double start, const CircuitErrand& errandToUse = {})
        : distance(start)
        , errand(errandToUse)
        , gait(route.footGround(start))
    {
    }

    void walk(double by)
    {
        distance += by;
        gait.advance(route.footGround(distance),
                     {.distance = (float) by, .seconds = 1.f / 60.f});
    }

    const MeshData& bent()
    {
        auto pose = route.poseAt(distance, errand);
        auto station = route.stationUnder(distance, errand);
        auto page = LizardSurface {};

        if (station >= 0)
        {
            page = [&](const Vec2& offset)
            { return route.stations()[station].drawnAt(offset); };
            pose.page = &page;
        }

        return lizard.update(route.bodyGround(distance), gait, pose);
    }

    const ReptileCircuit& route = deskCircuit();
    double distance;
    CircuitErrand errand;
    LizardGait gait;
    LizardMesh lizard;
};

struct Box
{
    explicit Box(const MeshData& mesh)
    {
        for (const auto& vertex: mesh.vertices)
        {
            low = min(low, vertex.position);
            high = max(high, vertex.position);
        }
    }

    bool isNear(const Box& other) const
    {
        constexpr auto margin = 0.05f;
        auto gap = max(low - other.high, other.low - high);
        return std::max({gap.x, gap.y, gap.z}) < margin;
    }

    bool holds(const Vec3& point) const
    {
        constexpr auto margin = 0.05f;
        auto out = max(low - point, point - high);
        return std::max({out.x, out.y, out.z}) < margin;
    }

    Vec3 low {1.e6f, 1.e6f, 1.e6f};
    Vec3 high {-1.e6f, -1.e6f, -1.e6f};
};

// How deep the vertices of one lie under the skin of the other.
float overlap(const MeshData& one, const MeshData& other)
{
    constexpr auto near = 0.12f;

    auto box = Box {other};
    auto deepest = 0.f;

    for (auto index = 0; index < one.vertices.size(); index += 3)
    {
        const auto& point = one.vertices[index].position;

        if (!box.holds(point))
            continue;

        auto nearestSquare = near * near;
        auto depth = 0.f;

        for (const auto& vertex: other.vertices)
        {
            auto apart = point - vertex.position;
            auto square = lengthSquared(apart);

            if (square < nearestSquare)
            {
                nearestSquare = square;
                depth = -dot(apart, vertex.normal);
            }
        }

        deepest = std::max(deepest, depth);
    }

    return deepest;
}

float distanceToTriangle(const Vec3& point,
                         const Vec3& a,
                         const Vec3& b,
                         const Vec3& c)
{
    auto normal = normalize(cross(b - a, c - a));
    auto height = dot(point - a, normal);
    auto flat = point - normal * height;
    auto isInside = true;
    auto nearest = 1.e6f;

    for (auto [from, to]: {std::pair {a, b}, {b, c}, {c, a}})
    {
        auto edge = to - from;
        isInside = isInside && dot(cross(edge, flat - from), normal) >= 0.f;
        auto amount = std::clamp(
            dot(point - from, edge) / std::max(lengthSquared(edge), 1.e-9f),
            0.f,
            1.f);
        nearest = std::min(nearest, length(from + edge * amount - point));
    }

    return isInside ? std::abs(height) : nearest;
}

float distanceToMesh(const Vec3& point, const MeshData& mesh)
{
    auto nearest = 1.e6f;

    auto at = [&](int index) -> const Vec3&
    { return mesh.vertices[(int) mesh.indices[index]].position; };

    for (auto index = 0; index < mesh.indices.size(); index += 3)
    {
        const auto& a = at(index);
        const auto& b = at(index + 1);
        const auto& c = at(index + 2);
        auto low = min(a, min(b, c)) - point;
        auto high = point - max(a, max(b, c));
        auto out = max(low, high);

        if (std::max({out.x, out.y, out.z}) < nearest)
            nearest = std::min(nearest, distanceToTriangle(point, a, b, c));
    }

    return nearest;
}

bool isOverFingerHole(const Vec3& point)
{
    auto plate = DeskLayout::setSquare();
    auto local = plate.pointToLocal(point);
    auto gap = Vec2 {local.x, -local.z} - DeskLayout::fingerHole;
    return length(gap) < DeskLayout::fingerHoleRadius + 0.05f;
}
} // namespace ReptileChecks

auto tReptilesPrint = test("Reptiles/startsWhereThePrintHasThem") = []
{
    using namespace ReptileChecks;

    // The study's own worst error is 0.022 of the picture. The first two animals are
    // on their way out of the page, and trail their tails to where the print's are.
    constexpr auto noseMargin = 0.022f + 0.015f;
    constexpr auto tailMargin = 0.06f;
    constexpr auto trailingTailMargin = 0.02f;

    auto place = ReptilesPlace {};
    const auto& animals = place.company().animals();
    check(animals.size() == 8);

    auto partlyIn = 0;

    for (auto index = 0; index < animals.size(); ++index)
    {
        const auto& printed = printedAnimals()[index];
        const auto& lizard = place.lizard(index);
        auto tip = lizard.data().vertices[tailVertex(lizard)].position;

        check(pictureGap(pictureOf(lizard.snout().position), printed.nose)
              < noseMargin);
        check(pictureGap(pictureOf(tip), printed.tail)
              < (index < 2 ? trailingTailMargin : tailMargin));

        auto toNose = lizard.snout().position - tip;
        auto heading = std::atan2(toNose.x, -toNose.z);
        auto turned = std::remainder(heading - radians(printed.heading), twoPi);
        check(std::abs(turned) < radians(28.f));

        auto emergence =
            deskCircuit().emergence(animals[index].distance, animals[index].errand);
        check(!animals[index].isFlat());
        check((emergence >= 1.f) == printed.isSolid);
        partlyIn += emergence < 1.f ? 1 : 0;
    }

    check(partlyIn == 3);

    // The one on the polyhedron rests, its breath in the air.
    check(animals[5].stillToRest > 0.f);
    check(place.instances(1.f).size() == 1 + 8 + 1);
};

auto tReptilesSkin = test("Reptiles/surfaceIsTheDesksOwn") = []
{
    // Nothing of what can be climbed stands out of the skin.
    auto mesh = buildDeskMesh();
    auto worst = 0.f;

    for (const auto& vertex: mesh.vertices)
    {
        auto object = (DeskObject) vertex.objectId;
        auto isClimbed = object == DeskObject::BigBook
                         || object == DeskObject::SetSquare
                         || object == DeskObject::Dodecahedron
                         || object == DeskObject::Vessel
                         || object == DeskObject::LightBox
                         || object == DeskObject::Packet;

        if (isClimbed)
            worst = std::max(worst, deskSurface().reach(vertex.position).distance);
    }

    check(worst < 0.03f);
};

auto tReptilesFree = test("Reptiles/surfaceCarriesAWalkerAnywhere") = []
{
    // From the page over the spine onto the cover, by no route.
    auto body = Frame::fromUpAndForward({0.9f, DeskLayout::pageHeight, 3.f},
                                        {0.f, 1.f, 0.f},
                                        DeskLayout::bigBook().right());

    for (auto step = 0; step < 200; ++step)
    {
        auto next = deskSurface().walked(body, 0.015f, 0.f);
        check(length(next.position - body.position) < 0.06f);
        check(dot(next.up, body.up) > 0.95f);

        // Only the inside corner at the spine's foot is filled in.
        check(std::abs(deskSurface().reach(next.position).distance) < 0.18f);
        body = next;
    }

    check(std::abs(body.position.y - DeskLayout::coverHeight) < 0.01f);
    check(body.up.y > 0.99f);

    auto around = deskSurface().around(body);
    auto beside = around({0.4f, 0.3f});
    auto expected = body.pointAlong(0.4f, 0.f, 0.3f);
    check(length(beside.position - expected) < 0.01f);
};

auto tReptilesSmooth = test("Reptiles/routeIsSmoothAllTheWayRound") = []
{
    const auto& route = deskCircuit();
    constexpr auto spacing = 0.01;

    auto before = route.bodyAt(0.0);

    for (auto distance = spacing; distance < route.length() + 0.5;
         distance += spacing)
    {
        auto here = route.bodyAt(distance);
        check(length(here.position - before.position) < 0.035f);
        check(dot(here.up, before.up) > std::cos(0.09f));
        check(dot(here.forward, before.forward) > std::cos(0.14f));
        before = here;
    }

    // Reading it backwards is the same round.
    auto here = route.bodyAt(4.0);
    check(nearlyEqual(route.bodyAt(4.0 - route.length()), here));
};

auto tReptilesFeet = test("Reptiles/feetStandOnTheThingsThemselves") = []
{
    using namespace ReptileChecks;

    auto mesh = buildDeskMesh();
    mesh.append(buildRoomMesh());

    auto walker = Walker {0.0};
    auto worst = 0.f;
    auto steps = (int) (walker.route.length() / 0.02);

    for (auto step = 0; step < steps; ++step)
    {
        walker.walk(0.02);

        for (const auto& plant: walker.gait.footPlants())
        {
            const auto& at = plant.ground.position;
            check(std::abs(deskSurface().reach(at).distance) < 0.03f);

            if (!isOverFingerHole(at))
                worst = std::max(worst, distanceToMesh(at, mesh));
        }
    }

    // The cover's hinge is a groove that the skin runs straight over.
    check(worst < 0.06f);
};

auto tReptilesOutside = test("Reptiles/bodiesStayOutOfThings") = []
{
    using namespace ReptileChecks;

    auto walker = Walker {0.0};
    auto steps = (int) (walker.route.length() / 0.02);
    auto deepest = 0.f;

    for (auto step = 0; step < steps; ++step)
    {
        walker.walk(0.02);

        if (step % 5 != 0)
            continue;

        const auto& mesh = walker.bent();

        for (auto index = 0; index < mesh.vertices.size(); index += 3)
        {
            auto depth =
                -deskSurface().reach(mesh.vertices[index].position).distance;

            deepest = std::max(deepest, depth);
        }
    }

    // A third of the belly's depth, and only where it lies over the packet's edge.
    check(deepest < 0.11f);
};

auto tReptilesBack = test("Reptiles/goingBackRetracesTheWay") = []
{
    using namespace ReptileChecks;

    // Out of the page and up the book, then all the way back into it.
    const auto& station = deskCircuit().stations()[2];
    auto walker = Walker {station.distance - 1.0, {.from = 2}};
    constexpr auto stride = 1.0 / 64.0;

    for (auto step = 0; step < 64; ++step)
        walker.walk(stride);

    auto seen = Vector<Vector<MeshVertex>> {};

    for (auto step = 0; step < 256; ++step)
    {
        if (step % 32 == 0)
            seen.add(walker.bent().vertices);

        walker.walk(stride);
    }

    auto worst = 0.f;

    for (auto step = 255; step >= 0; --step)
    {
        walker.walk(-stride);

        if (step % 32 != 0)
            continue;

        const auto& now = walker.bent().vertices;
        const auto& then = seen[step / 32];

        for (auto index = 0; index < now.size(); ++index)
            worst = std::max(worst,
                             length(now[index].position - then[index].position));
    }

    check(worst < 0.001f);
};

auto tReptilesHandover = test("Reptiles/flatAnimalIsItsTile") = []
{
    using namespace ReptileChecks;

    const auto& stations = deskCircuit().stations();

    for (auto index = 0; index < stations.size(); ++index)
    {
        const auto& station = stations[index];
        const auto& tile = tileAt(station.tile);
        auto isWithinPage = [&](const Vec3& point)
        { return contains(drawnRegion(), {point.x, point.z}); };

        for (auto isLeaving: {false, true})
        {
            auto errand =
                isLeaving ? CircuitErrand {.from = index} : CircuitErrand {.to = index};
            auto walker = Walker {station.distance, errand};
            const auto& mesh = walker.bent();
            auto worst = 0.f;

            for (const auto& corner: tile.outline)
            {
                if (!isWithinPage(corner))
                    continue;

                auto nearest = 1.e6f;

                for (auto vertex: walker.lizard.contour())
                    nearest = std::min(
                        nearest, length(mesh.vertices[vertex].position - corner));

                worst = std::max(worst, nearest);
            }

            check(worst < 0.015f);

            // Lies in the page, and never past where the drawing is cut off.
            for (const auto& vertex: mesh.vertices)
            {
                check(std::abs(vertex.position.y - DeskLayout::pageHeight) < 0.02f);
                auto inward = Vec3 {-1.f, 0.f, 2.f} - vertex.position;
                check(isWithinPage(vertex.position + inward * 0.002f));
            }
        }
    }
};

auto tReptilesTiles = test("Reptiles/tilesAreEitherFlatOrOut") = []
{
    auto place = ReptilesPlace {};
    const auto& stations = deskCircuit().stations();

    // The page that never changes leaves every such tile out.
    for (const auto& vertex: place.meshes().staticMesh.vertices)
        for (const auto& station: stations)
            check(vertex.objectId
                  != firstPageTileObjectId + (std::uint32_t) station.tile);

    auto handovers = 0;
    auto drawnBefore = Vector<int> {};
    drawnBefore.resize(stations.size());

    for (auto second = 0; second < 600; ++second)
        for (auto tick = 0; tick < 4; ++tick)
        {
            place.step({}, 0.25f);
            const auto& animals = place.company().animals();

            for (auto station = 0; station < stations.size(); ++station)
            {
                auto drawn = 0;
                auto emerging = 0;

                for (const auto& animal: animals)
                {
                    drawn += animal.flatAt == station ? 1 : 0;
                    emerging += !animal.isFlat()
                                        && deskCircuit().stationUnder(
                                               animal.distance, animal.errand)
                                               == station
                                    ? 1
                                    : 0;
                }

                check(drawn + emerging <= 1);
                handovers += drawn != drawnBefore[station] ? 1 : 0;
                drawnBefore[station] = drawn;
            }

            // Each animal is one thing on the desk, a drawing or a body.
            auto shown = place.instances(1.f).size();
            check(shown == 1 + animals.size() || shown == 2 + animals.size());
        }

    check(handovers > 20);
};

auto tReptilesLap = test("Reptiles/lapEndsInAMatchingTile") = []
{
    auto company = ReptileCompany {deskCircuit()};
    const auto& stations = deskCircuit().stations();
    auto lastTile = Vector<int> {};
    auto laps = 0;

    for (const auto& animal: company.animals())
        lastTile.add(animal.errand.from);

    for (auto step = 0; step < 1200; ++step)
    {
        auto before = company.animals();
        company.step(0.5f);

        for (auto index = 0; index < before.size(); ++index)
        {
            const auto& animal = company.animals()[index];

            if (!animal.isFlat() || before[index].isFlat())
                continue;

            const auto& now = stations[animal.flatAt];
            check(now.gray == animal.gray);

            if (lastTile[index] >= 0)
            {
                const auto& then = stations[lastTile[index]];
                check(tileAt(now.tile).rotation == tileAt(then.tile).rotation);
                check(now.tone == then.tone);
                check(now.gray == TileGray::Dark || now.tile != then.tile);
                ++laps;
            }

            lastTile[index] = animal.flatAt;
        }
    }

    check(laps >= 10);
};

auto tReptilesApart = test("Reptiles/animalsNeverPassThroughEachOther") = []
{
    using namespace ReptileChecks;

    auto place = ReptilesPlace {};
    const auto& animals = place.company().animals();
    auto deepest = 0.f;

    for (auto second = 0; second < 600; ++second)
    {
        place.bendMeshes(1.f);

        for (auto one = 0; one < animals.size(); ++one)
            for (auto other = 0; other < animals.size(); ++other)
            {
                const auto& mesh = place.lizard(one).data();
                const auto& next = place.lizard(other).data();

                if (one == other || animals[one].isFlat()
                    || animals[other].isFlat() || !Box {mesh}.isNear(Box {next}))
                    continue;

                deepest = std::max(deepest, overlap(mesh, next));
            }

        place.step({}, 1.f);
    }

    check(deepest < 0.03f);

    // And nobody waits for ever.
    for (const auto& animal: animals)
        check(animal.lastStation >= 0);
};

auto tReptilesGiveWay = test("Reptiles/whoeverIsAskedBacksUp") = []
{
    using namespace ReptileChecks;

    constexpr auto secondsBack = 6;
    constexpr auto secondsAfter = 20;
    constexpr auto tick = (float) ReptileCompany::secondsPerTick;

    auto deepest = 0.f;
    auto slid = 0.f;
    auto furthest = 0.0;
    auto steepest = 0.f;
    auto spacing = deskCircuit().length();

    for (auto after = 0; after < 120; after += 24)
        for (auto asked = 0; asked < 8; ++asked)
        {
            auto place = ReptilesPlace {};
            auto& company = place.company();
            const auto& animals = company.animals();
            const auto& route = company.route();
            company.step((float) after);

            if (animals[asked].isFlat())
                continue;

            auto start = animals[asked].distance;
            auto gone = 0.0;

            for (auto step = 0; step < (secondsBack + secondsAfter) * 60; ++step)
            {
                auto before = animals;
                auto isAsked = step < secondsBack * 60;
                company.setGivingWay(isAsked ? asked : -1);
                company.step(tick);

                for (auto index = 0; index < animals.size(); ++index)
                {
                    const auto& was = before[index];
                    const auto& now = animals[index];

                    if (was.isFlat() || now.isFlat())
                        continue;

                    auto moved = std::remainder(now.distance - was.distance,
                                                route.length());
                    gone += index == asked && isAsked ? moved : 0.0;

                    if (was.speed < 0.f)
                        steepest =
                            std::max(steepest, std::abs(now.speed - was.speed));

                    // Never back into the page.
                    if (moved < 0.0)
                        check(route.emergence(now.distance, now.errand) == 1.f);

                    for (auto limb = 0; limb < lizardLimbCount; ++limb)
                        if (auto which = (LizardLimb) limb;
                            !was.gait.isSettled() && !now.gait.isSettled()
                            && was.gait.isPlanted(which)
                            && now.gait.isPlanted(which))
                            slid = std::max(
                                slid,
                                distance(was.gait.foot(which).ground.position,
                                         now.gait.foot(which).ground.position));

                    for (const auto& other: animals)
                        if (&other != &now && !other.isFlat())
                            spacing = std::min(
                                spacing,
                                route.onwards(now.distance, other.distance));
                }

                if (step % 120 != 0)
                    continue;

                place.bendMeshes(1.f);

                for (auto one = 0; one < animals.size(); ++one)
                    for (auto other = 0; other < one; ++other)
                        if (const auto &mesh = place.lizard(one).data(),
                            &next = place.lizard(other).data();
                            !animals[one].isFlat() && !animals[other].isFlat()
                            && Box {mesh}.isNear(Box {next}))
                            deepest = std::max(deepest, overlap(mesh, next));
            }

            furthest = std::min(furthest, gone);

            // And then on its way again.
            if (!animals[asked].isFlat() && gone < -1.0)
                check(route.onwards(start + gone, animals[asked].distance) > 1.0);
        }

    std::printf("  back by up to %.2f, feet slide %.4f, bodies %.3f deep, "
                "speed changes by %.3f, spacing %.2f\n",
                -furthest,
                slid,
                deepest,
                steepest,
                spacing);
    check(furthest < -2.5);
    check(slid < 1.e-4f);
    check(deepest < 0.03f);

    // As the print sets out, two of them are nearer than they ever are later.
    check(spacing > 2.85);
};

auto tReptilesRates = test("Reptiles/sameAtEveryFrameRate") = []
{
    auto companyAt = [](int rate)
    {
        auto company = ReptileCompany {deskCircuit()};

        for (auto step = 0; step < rate * 90; ++step)
            company.step(1.f / (float) rate);

        return company.animals();
    };

    auto expected = companyAt(60);

    for (auto rate: {30, 144})
    {
        auto animals = companyAt(rate);

        for (auto index = 0; index < animals.size(); ++index)
        {
            check(animals[index].distance == expected[index].distance);
            check(animals[index].flatAt == expected[index].flatAt);
            check(animals[index].gait.strideAngle()
                  == expected[index].gait.strideAngle());
        }
    }
};

auto tReptilesSounds = test("Reptiles/feetAndPageAreHeard") = []
{
    auto place = ReptilesPlace {};
    auto feet = 0;
    auto rustles = 0;

    for (auto second = 0; second < 120; ++second)
    {
        place.step({}, 1.f);

        for (const auto& sound: place.takeSounds())
        {
            auto heard = heardFrom(place.listener(1.f), sound);
            check(heard.gain > 0.f && heard.gain < 0.6f);
            check(heard.distance < 4.f);
            feet += sound.kind == Audio::SoundKind::LizardFoot ? 1 : 0;
            rustles += sound.kind == Audio::SoundKind::PageRustle ? 1 : 0;
        }
    }

    check(feet > 200);
    check(rustles >= 2);
};
