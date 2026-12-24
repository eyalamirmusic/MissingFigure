#include <Relativity/RelativityPlace.h>

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <set>
#include <string>

using namespace nano;
using namespace MissingFigure;

namespace RelativityChecks
{
constexpr auto noHit = 1.e9f;

struct Hit
{
    float along = noHit;

    // Whether the ray leaves a solid there.
    bool isLeaving = false;
};

template <typename Callable>
void forEachHit(const MeshData& mesh,
                const Vec3& from,
                const Vec3& direction,
                Callable&& callable)
{
    for (auto index = 0; index < mesh.indices.size(); index += 3)
    {
        const auto& a = mesh.vertices[(int) mesh.indices[index]].position;
        auto ab = mesh.vertices[(int) mesh.indices[index + 1]].position - a;
        auto ac = mesh.vertices[(int) mesh.indices[index + 2]].position - a;

        auto p = cross(direction, ac);
        auto determinant = dot(ab, p);

        if (std::abs(determinant) < 1.e-10f)
            continue;

        auto offset = from - a;
        auto u = dot(offset, p) / determinant;

        if (u < 0.f || u > 1.f)
            continue;

        auto q = cross(offset, ab);
        auto v = dot(direction, q) / determinant;
        auto along = dot(ac, q) / determinant;

        if (v >= 0.f && u + v <= 1.f && along > 0.f)
            callable(Hit {along, determinant < 0.f});
    }
}

float distanceToMesh(const MeshData& mesh, const Vec3& from, const Vec3& direction)
{
    auto nearest = noHit;
    forEachHit(mesh,
               from,
               direction,
               [&](const Hit& hit) { nearest = std::min(nearest, hit.along); });
    return nearest;
}

// Everything is a closed solid, so a ray leaves one more than it enters.
bool isInsideSolid(const MeshData& mesh, const Vec3& point)
{
    auto depth = 0;
    forEachHit(mesh,
               point,
               normalize(Vec3 {0.417f, 0.733f, 0.538f}),
               [&](const Hit& hit) { depth += hit.isLeaving ? 1 : -1; });
    return depth > 0;
}

const Vector<PosedFigure>& inhabitants()
{
    static const auto all = []
    {
        auto result = Vector<PosedFigure> {};

        for (const auto& figure: relativityScene().figures)
            result.add(PosedFigure {figure});

        return result;
    }();

    return all;
}

Vec3 jointInCourt(const PosedFigure& person, Joint joint)
{
    return person.description().frame.pointToWorld(person.joints().position(joint));
}

// The middle of the head, a little over its joint.
Vec3 headInCourt(const PosedFigure& person)
{
    auto head = person.joints().frame(Joint::Head);
    auto middle =
        head.pointAlong(0.f, 0.09f * person.figure().skeleton().scale(), 0.f);
    return person.description().frame.pointToWorld(middle);
}

Vec3 soleInCourt(const PosedFigure& person, Side side)
{
    const auto& skeleton = person.figure().skeleton();
    auto foot = person.joints().frame(jointOn(side, Joint::LeftFoot));
    auto sole = foot.pointAlong(0.f, -skeleton.ankleHeight(), 0.05f);
    return person.description().frame.pointToWorld(sole);
}

Vec2 project(const Vec3& position)
{
    auto matrix = courtReferenceView().viewProjectionMatrix(courtReferenceAspect);
    auto clip = matrix * Vec4 {position.x, position.y, position.z, 1.f};
    return {0.5f + 0.5f * clip.x / clip.w, 0.5f - 0.5f * clip.y / clip.w};
}

float pictureDistance(const Vec2& a, const Vec2& b)
{
    return length(Vec2 {(a.x - b.x) * courtReferenceAspect, a.y - b.y});
}

struct Measured
{
    std::string id;
    Vec2 head;

    // Of the study's own block-out, with 0.012 to spare.
    float headAllowed;

    // Either foot; zero where the print hides them.
    Vec2 foot;
};

const Vector<Measured>& study()
{
    static const auto measured = Vector<Measured> {
        {"A1", {0.55f, 0.81f}, 0.032f, {0.525f, 0.987f}},
        {"A2", {0.073f, 0.325f}, 0.028f, {}},
        {"A3", {0.255f, 0.455f}, 0.046f, {0.25f, 0.598f}},
        {"A4", {0.62f, 0.422f}, 0.020f, {0.6235f, 0.53f}},
        {"A5", {0.793f, 0.225f}, 0.016f, {0.82f, 0.315f}},
        {"A6", {0.345f, 0.368f}, 0.016f, {0.28f, 0.452f}},
        {"B1", {0.138f, 0.083f}, 0.018f, {0.228f, 0.138f}},
        {"B2", {0.133f, 0.12f}, 0.018f, {0.22f, 0.172f}},
        {"B3", {0.105f, 0.225f}, 0.016f, {}},
        {"B4", {0.357f, 0.139f}, 0.017f, {0.455f, 0.20f}},
        {"B5", {0.435f, 0.443f}, 0.017f, {0.507f, 0.51f}},
        {"B6", {0.162f, 0.836f}, 0.035f, {0.295f, 0.858f}},
        {"C1", {0.517f, 0.19f}, 0.016f, {}},
        {"C2", {0.70f, 0.67f}, 0.034f, {0.583f, 0.70f}},
        {"C3", {0.932f, 0.67f}, 0.016f, {}},

        // Sits on the gardens' chair, which is not quite where the study has them.
        {"C4", {0.917f, 0.735f}, 0.024f, {}},
    };

    return measured;
}

const PosedFigure& person(std::string_view id)
{
    for (const auto& candidate: inhabitants())
        if (candidate.description().id == id)
            return candidate;

    return inhabitants().front();
}

bool isSeated(const PosedFigure& person)
{
    return !person.description().seat.empty();
}
} // namespace RelativityChecks

using namespace RelativityChecks;

auto tRelativityGroups = test("Relativity/sixteenPeopleInThreeGravities") = []
{
    auto counts = Array<int, 3> {};

    for (const auto& figure: relativityScene().figures)
    {
        ++counts[(int) figure.gravity];
        check(distance(figure.frame.up, courtUp(figure.gravity)) < 1.e-3f);
        check(figure.id[0] == "ABC"[(int) figure.gravity]);
    }

    check(relativityScene().figures.size() == 16);
    check(counts[0] == 6 && counts[1] == 6 && counts[2] == 4);

    const auto& player = relativityScene().figures.front();
    check(player.id == "A1" && player.look.hasCuffMark && player.scale == 1.f);
};

auto tRelativityStanding = test("Relativity/everyoneIsHeldUpByTheirOwnGround") = []
{
    const auto& mesh = relativityScene().staticMesh;

    for (const auto& person: inhabitants())
    {
        const auto& about = person.description();
        auto down = -about.frame.up;

        if (isSeated(person))
        {
            auto pelvis = jointInCourt(person, Joint::Pelvis);
            auto drop = distanceToMesh(mesh, pelvis, down);
            check(drop > 0.05f && drop < 0.2f * about.scale);
            continue;
        }

        auto lowest = noHit;

        for (auto side: {Side::Left, Side::Right})
        {
            constexpr auto lift = 0.25f;
            auto sole = soleInCourt(person, side);
            auto drop = distanceToMesh(mesh, sole - down * lift, down) - lift;
            check(drop > -0.05f);
            lowest = std::min(lowest, std::abs(drop));
        }

        // A heel may be rolling off the ground.
        constexpr auto allowed = 0.045f;

        if (lowest >= allowed)
            std::printf("%s stands %.3f m off\n", about.id.c_str(), lowest);

        check(lowest < allowed);
    }
};

auto tRelativityComposition =
    test("Relativity/peopleProjectWhereThePrintHasThem") = []
{
    for (const auto& measured: study())
    {
        const auto& who = person(measured.id);
        auto head = project(headInCourt(who));
        auto error = pictureDistance(head, measured.head);
        auto footError = 0.f;

        if (measured.foot.x > 0.f)
            footError =
                std::min(pictureDistance(project(soleInCourt(who, Side::Left)),
                                         measured.foot),
                         pictureDistance(project(soleInCourt(who, Side::Right)),
                                         measured.foot));

        auto isPlaced = error < measured.headAllowed && footError < 0.035f;

        if (!isPlaced)
            std::printf("%s head %.3f,%.3f off %.3f, foot off %.3f\n",
                        measured.id.c_str(),
                        head.x,
                        head.y,
                        error,
                        footError);

        check(isPlaced);
    }
};

auto tRelativitySight = test("Relativity/noOneThePrintShowsIsHidden") = []
{
    const auto& mesh = relativityScene().staticMesh;
    auto eye = courtReferenceView().frame;

    for (const auto& who: inhabitants())
    {
        auto seen = 0;
        auto tried = 0;

        auto look = [&](const Vec3& target)
        {
            auto way = target - eye.position;
            auto far = length(way);
            ++tried;
            seen += distanceToMesh(mesh, eye.position, way / far) > far - 0.12f;
        };

        auto head = headInCourt(who);
        look(head);

        for (auto across: {-0.07f, 0.07f})
        {
            look(head + eye.right() * across);
            look(head + eye.up * across);
        }

        look(jointInCourt(who, Joint::Neck));
        look(jointInCourt(who, Joint::LeftUpperArm));
        look(jointInCourt(who, Joint::RightUpperArm));

        if (seen * 2 < tried)
            std::printf("%s: %d of %d in sight\n",
                        who.description().id.c_str(),
                        seen,
                        tried);

        check(seen * 2 >= tried);
    }
};

auto tRelativityClear = test("Relativity/noOneIsInsideAWallOrAChair") = []
{
    const auto& mesh = relativityScene().staticMesh;
    auto joints = {Joint::Pelvis,
                   Joint::Chest,
                   Joint::Neck,
                   Joint::Head,
                   Joint::LeftUpperArm,
                   Joint::RightUpperArm,
                   Joint::LeftForearm,
                   Joint::RightForearm,
                   Joint::LeftHand,
                   Joint::RightHand,
                   Joint::LeftShin,
                   Joint::RightShin,
                   Joint::LeftFoot,
                   Joint::RightFoot};

    for (const auto& who: inhabitants())
        for (auto joint: joints)
        {
            auto isInside = isInsideSolid(mesh, jointInCourt(who, joint));

            if (isInside)
                std::printf("%s joint %d is inside something\n",
                            who.description().id.c_str(),
                            (int) joint);

            check(!isInside);
        }
};

auto tRelativityIds = test("Relativity/everyObjectHasAnIdOfItsOwn") = []
{
    const auto& scene = relativityScene();
    auto ids = std::set<std::uint32_t> {};
    auto count = 0;

    auto add = [&](std::uint32_t id)
    {
        check(id != 0);
        ids.insert(id);
        ++count;
    };

    for (const auto& object: scene.objects)
    {
        add(object.objectId);

        for (auto index = 0; index < object.indexCount; ++index)
        {
            auto vertex = (int) scene.staticMesh.indices[object.firstIndex + index];
            check(scene.staticMesh.vertices[vertex].objectId == object.objectId);
        }
    }

    for (const auto& door: scene.doors)
        add(door.objectId);

    for (const auto& figure: scene.figures)
    {
        add(figure.look.objectId);

        if (hasProp(figure.activity))
            add(figure.propObjectId);
    }

    check((int) ids.size() == count);
};

auto tRelativityRoutes = test("Relativity/routesNameTheCourtsOwnSurfaces") = []
{
    const auto& scene = relativityScene();

    for (const auto& route: scene.routes)
    {
        for (const auto& surface: route.surfaces)
            check(courtLayout().findFloor(surface) != nullptr
                  || courtLayout().findFlight(surface) != nullptr);

        for (const auto& id: route.figures)
        {
            const auto* figure = scene.findFigure(id);
            check(figure != nullptr && route.surfaces.contains(figure->surface));
        }
    }

    for (const auto& figure: scene.figures)
        check(figure.companionId.empty()
              || scene.findFigure(figure.companionId) != nullptr);
};

auto tRelativityViews = test("Relativity/thePrintsViewComesFirst") = []
{
    const auto& views = relativityNamedViews();
    check(views.front().name == "relativity");

    auto place = views.front().open();
    check(nearlyEqual(
        place->cameraView(1.f).frame, courtReferenceView().frame, 1.e-3f));
    check(!place->meshes().staticMesh.isEmpty());

    auto triangles = place->meshes().staticMesh.triangleCount();

    for (const auto& mesh: place->meshes().dynamicMeshes)
        triangles += mesh.triangleCount();

    std::printf("%d triangles\n", triangles);
    check(place->instances(1.f).size() == place->meshes().dynamicMeshes.size());
};
