#include <Figures/Figure.h>
#include <Figures/Props.h>

#include <NanoTest/NanoTest.h>

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <map>
#include <new>
#include <tuple>

using namespace nano;
using namespace MissingFigure;

namespace FigureChecks
{
thread_local int allocationCount = 0;
}

// Counts for the whole test program, so that a case can ask for none.
void* operator new(std::size_t size)
{
    ++FigureChecks::allocationCount;

    if (auto* memory = std::malloc(size == 0 ? 1 : size))
        return memory;

    throw std::bad_alloc {};
}

void operator delete(void* memory) noexcept
{
    std::free(memory);
}

void operator delete(void* memory, std::size_t) noexcept
{
    std::free(memory);
}

namespace FigureChecks
{
constexpr auto everyActivity = Array<Activity, 10> {Activity::Free,
                                                    Activity::SitOnChair,
                                                    Activity::SitOnStep,
                                                    Activity::SitReading,
                                                    Activity::LeanOnRail,
                                                    Activity::EatAtTable,
                                                    Activity::CarryTray,
                                                    Activity::CarryBasket,
                                                    Activity::CarrySack,
                                                    Activity::ArmRoundCompanion};

using PointKey = std::tuple<long, long, long>;

PointKey keyOf(const Vec3& point)
{
    constexpr auto scale = 2.e4f;
    return {std::lround(point.x * scale),
            std::lround(point.y * scale),
            std::lround(point.z * scale)};
}

bool isClosed(const MeshData& mesh)
{
    auto edges = std::map<std::pair<PointKey, PointKey>, int> {};

    for (auto index = 0; index < mesh.indices.size(); index += 3)
        for (auto corner = 0; corner < 3; ++corner)
        {
            auto from = (int) mesh.indices[index + corner];
            auto to = (int) mesh.indices[index + (corner + 1) % 3];
            ++edges[{keyOf(mesh.vertices[from].position),
                     keyOf(mesh.vertices[to].position)}];
        }

    for (const auto& [edge, count]: edges)
    {
        auto opposite = edges.find({edge.second, edge.first});

        if (count != 1 || opposite == edges.end() || opposite->second != 1)
            return false;
    }

    return !edges.empty();
}

float volumeOf(const MeshData& mesh)
{
    auto sum = 0.f;

    for (auto index = 0; index < mesh.indices.size(); index += 3)
    {
        const auto& a = mesh.vertices[(int) mesh.indices[index]].position;
        const auto& b = mesh.vertices[(int) mesh.indices[index + 1]].position;
        const auto& c = mesh.vertices[(int) mesh.indices[index + 2]].position;
        sum += dot(a, cross(b, c)) / 6.f;
    }

    return sum;
}

// The share of triangles whose corner normals all agree with the winding.
float outwardShare(const MeshData& mesh, float leastAgreement)
{
    auto agreeing = 0;

    for (auto index = 0; index < mesh.indices.size(); index += 3)
    {
        const auto& a = mesh.vertices[(int) mesh.indices[index]];
        const auto& b = mesh.vertices[(int) mesh.indices[index + 1]];
        const auto& c = mesh.vertices[(int) mesh.indices[index + 2]];
        auto face =
            normalize(cross(b.position - a.position, c.position - a.position));

        auto isOutward = dot(face, a.normal) > leastAgreement
                         && dot(face, b.normal) > leastAgreement
                         && dot(face, c.normal) > leastAgreement;
        agreeing += isOutward ? 1 : 0;    }

    return (float) agreeing / (float) mesh.triangleCount();
}

bool hasUnitTangents(const MeshData& mesh)
{
    for (const auto& vertex: mesh.vertices)
        if (std::abs(length(vertex.normal) - 1.f) > 2.e-3f
            || std::abs(length(vertex.markDirection) - 1.f) > 2.e-3f
            || std::abs(dot(vertex.normal, vertex.markDirection)) > 0.02f)
            return false;

    return true;
}

// Heights along a straight way: level, nine treads up, then level again.
float stairHeight(float along)
{
    constexpr auto run = 0.3f;
    constexpr auto rise = 0.18f;
    return rise * (float) std::clamp((int) std::floor(along / run) + 1, 0, 9);
}

float levelGround(float)
{
    return 0.f;
}

// The even slope a body is carried up a stair on.
float rampHeight(float along)
{
    return 0.6f * std::clamp(along + 0.15f, 0.f, 2.7f);
}

struct Road
{
    Frame origin;
    float (*ground)(float) = levelGround;
    float (*carried)(float) = levelGround;
    float direction = 1.f;

    Frame at(float along) const
    {
        return Frame::fromUpAndForward(
            origin.pointAlong(0.f, carried(along), along),
            origin.up,
            origin.forward * direction);
    }

    void advance(Figure& figure, float along, float seconds) const
    {
        auto frame = at(along);
        auto height = [&](float forward, float)
        { return ground(along + direction * forward) - carried(along); };

        figure.advance(frame, seconds, height);
    }

    void place(Figure& figure, float along) const
    {
        auto height = [&](float forward, float)
        { return ground(along + direction * forward) - carried(along); };

        figure.placeAt(at(along), height);
    }
};

struct SoleDrift
{
    float ball = 0.f;
    float heel = 0.f;
    float offGround = 0.f;
    int plants = 0;
};

// Follows the bones, not the gait's own idea of where the feet are.
SoleDrift measureDrift(const Road& road, float from, float to, float speed)
{
    auto figure = Figure {};
    road.place(figure, from);

    struct Mark
    {
        bool isSet = false;
        Vec3 at;
    };

    auto balls = PerSide<Mark> {};
    auto heels = PerSide<Mark> {};
    auto drift = SoleDrift {};

    constexpr auto seconds = 1.f / 120.f;
    auto way = to > from ? 1.f : -1.f;
    auto along = from;

    while ((to - along) * way > 0.f)
    {
        along += speed * seconds * way;
        road.advance(figure, along, seconds);
        drift.plants += figure.footPlants().size();

        auto joints = figure.skeleton().place(figure.pose());

        for (auto side: {Side::Left, Side::Right})
        {
            auto index = (int) side;
            auto state = figure.gait().foot(side);
            auto foot = joints.position(jointOn(side, Joint::LeftFoot));
            auto turn = joints.rotation(jointOn(side, Joint::LeftFoot));

            auto toWorld = [&](const Vec3& local)
            { return figure.frame().pointToWorld(local); };

            auto ball = toWorld(joints.position(jointOn(side, Joint::LeftToes)));
            auto heel = toWorld(
                foot
                + turn
                      * Vec3 {0.f,
                              -figure.skeleton().ankleHeight(),
                              figure.skeleton().heelLength()});

            auto follow = [](Mark& mark, bool isDown, const Vec3& now, float& worst)
            {
                if (isDown && mark.isSet)
                    worst = std::max(worst, length(now - mark.at));
                if (isDown && !mark.isSet)
                    mark.at = now;
                mark.isSet = isDown;
            };

            follow(balls[index],
                   !state.isSwinging && state.pitch <= 0.f,
                   ball,
                   drift.ball);
            follow(heels[index],
                   !state.isSwinging && state.pitch >= 0.f,
                   heel,
                   drift.heel);

            if (!state.isSwinging && state.pitch <= 0.f)
            {
                auto local = road.origin.pointToLocal(ball);
                auto height = local.y - figure.skeleton().ballHeight();
                drift.offGround = std::max(
                    drift.offGround, std::abs(height - road.ground(-local.z)));
            }
        }
    }

    return drift;
}

void checkPlanted(const Road& road, float from, float to, float speed, int plants)
{
    auto drift = measureDrift(road, from, to, speed);

    std::printf("  drift: ball %.2f mm, heel %.2f mm, off the ground %.2f mm, "
                "%d plants\n",
                drift.ball * 1000.f,
                drift.heel * 1000.f,
                drift.offGround * 1000.f,
                drift.plants);

    check(drift.ball < 0.002f);
    check(drift.heel < 0.002f);
    check(drift.offGround < 0.002f);
    check(drift.plants >= plants);
}

Road stairsUp()
{
    return {{}, stairHeight, rampHeight, 1.f};
}

Road stairsDown()
{
    return {{}, stairHeight, rampHeight, -1.f};
}

float largestJointGap(const Figure& a, const Figure& b)
{
    auto first = a.skeleton().place(a.pose());
    auto second = b.skeleton().place(b.pose());
    auto gap = 0.f;

    for (auto joint = 0; joint < jointCount; ++joint)
        gap = std::max(gap,
                       length(first.positions[joint] - second.positions[joint]));

    return gap;
}

// Calls back after every step of a walk that starts, climbs, stops and turns.
void takeVariedWalk(Figure& figure,
                    const std::function<void()>& afterStep,
                    const Frame& origin = {})
{
    auto road = Road {origin, stairHeight, rampHeight, 1.f};
    road.place(figure, -2.f);

    constexpr auto seconds = 1.f / 120.f;
    auto along = -2.f;
    auto speed = 0.f;

    for (auto step = 0; step < 900; ++step)
    {
        auto wanted = step < 700 ? (along < -0.3f ? 1.5f : 0.75f) : 0.f;
        speed += std::clamp(wanted - speed, -4.f * seconds, 4.f * seconds);
        along += speed * seconds;
        road.advance(figure, along, seconds);
        afterStep();
    }

    auto frame = figure.frame();

    for (auto step = 0; step < 240; ++step)
    {
        frame = frame.turnedAbout(frame.up, 1.6f * seconds);
        auto height = [](float, float) { return 0.f; };
        figure.advance(frame, seconds, height);
        afterStep();
    }
}
} // namespace FigureChecks

using namespace FigureChecks;

auto tFigureMesh = test("Figures/bodyIsClosedAndFacesOutward") = []
{
    auto plain = FigureBody {};
    auto player = FigureBody {{.hasCuffMark = true}};

    std::printf("  %d triangles, %d vertices\n",
                plain.restMesh().triangleCount(),
                plain.restMesh().vertices.size());

    for (const auto* body: {&plain, &player})
    {
        const auto& mesh = body->restMesh();
        check(isClosed(mesh));

        // All but the sharp corners where a thumb or the mark's strokes join.
        check(outwardShare(mesh, 0.f) > 0.99f);
        check(outwardShare(mesh, 0.5f) > 0.96f);
        check(hasUnitTangents(mesh));

        std::printf("  %.1f litres, %.4f and %.4f outward\n",
                    volumeOf(mesh) * 1000.f,
                    outwardShare(mesh, 0.f),
                    outwardShare(mesh, 0.5f));

        // About the volume of a slight adult.
        check(volumeOf(mesh) > 0.045f && volumeOf(mesh) < 0.085f);
    }

    check(player.restMesh().triangleCount() > plain.restMesh().triangleCount());
    check(plain.restMesh().triangleCount() >= 4000);
    check(plain.restMesh().triangleCount() <= 6500);
};

auto tFigurePosedMesh = test("Figures/posedBodyStaysClosedAndOutward") = []
{
    auto figure = Figure {};
    auto mesh = MeshData {};

    for (auto activity: everyActivity)
    {
        figure.setActivity(activity, true);
        figure.writeMesh(mesh);
        check(hasUnitTangents(mesh));
        check(volumeOf(mesh) > 0.04f);

        auto share = outwardShare(mesh, 0.f);
        check(share > 0.96f);

        if (share < 0.99f)
            std::printf("  activity %d: %.3f outward\n", (int) activity, share);
    }
};

auto tFigureProps = test("Figures/propsAreClosedAndFaceOutward") = []
{
    for (auto activity: everyActivity)
    {
        auto mesh = propMesh(activity, 7);
        check(mesh.isEmpty() == !hasProp(activity));

        if (mesh.isEmpty())
            continue;

        check(isClosed(mesh));
        check(volumeOf(mesh) > 0.f);
        check(outwardShare(mesh, 0.f) > 0.999f);
        check(hasUnitTangents(mesh));
    }
};

auto tFigureStanceFlat = test("Figures/plantedFootHoldsOnTheFlat") = []
{
    for (auto speed: {0.5f, 1.4f, 2.4f})
        checkPlanted({}, 0.f, 8.f, speed, 8);
};

auto tFigureStanceUp = test("Figures/plantedFootHoldsGoingUpstairs") = []
{ checkPlanted(stairsUp(), -1.5f, 4.f, 0.8f, 10); };

auto tFigureStanceDown = test("Figures/plantedFootHoldsGoingDownstairs") = []
{ checkPlanted(stairsDown(), 4.f, -1.5f, 0.8f, 10); };

auto tFigureTrailingFoot = test("Figures/trailingFootStaysLowGoingDownstairs") = []
{
    auto road = stairsDown();
    auto figure = Figure {};
    road.place(figure, 3.2f);

    auto mostBent = 0.f;
    auto highest = 0.f;

    for (auto along = 3.2f; along > 0.3f; along -= 0.8f / 120.f)
    {
        road.advance(figure, along, 1.f / 120.f);
        auto joints = figure.skeleton().place(figure.pose());
        auto ankle = PerSide<float> {};

        for (auto side: {Side::Left, Side::Right})
        {
            auto hip = joints.position(jointOn(side, Joint::LeftThigh));
            auto knee = joints.position(jointOn(side, Joint::LeftShin));
            auto foot = joints.position(jointOn(side, Joint::LeftFoot));
            auto bend = dot(normalize(knee - hip), normalize(foot - knee));
            mostBent = std::max(mostBent, std::acos(std::clamp(bend, -1.f, 1.f)));
            ankle[(int) side] = foot.y;
        }

        highest = std::max(highest, std::abs(ankle[0] - ankle[1]));
    }

    std::printf("  knee bends %.0f degrees, ankle %.0f mm over the other\n",
                mostBent * 180.f / pi,
                highest * 1000.f);

    // One tread, and what the heel rises as the foot rolls off it.
    check(highest < 0.28f);
    check(mostBent < radians(110.f));
};

auto tFigureEveryTread =test("Figures/climberUsesEveryTread") = []
{
    for (auto isUp: {true, false})
    {
        auto road = isUp ? stairsUp() : stairsDown();
        auto figure = Figure {};
        auto along = isUp ? -1.f : 3.7f;
        auto used = std::map<int, int> {};
        road.place(figure, along);

        while (isUp ? along < 3.4f : along > -0.8f)
        {
            along += (isUp ? 0.8f : -0.8f) / 120.f;
            road.advance(figure, along, 1.f / 120.f);

            for (const auto& plant: figure.footPlants())
                ++used[(int) std::lround(plant.position.y / 0.18f)];
        }

        for (auto tread = 1; tread < 9; ++tread)
            check(used[tread] == 1);
    }
};

auto tFigureKnees = test("Figures/kneesNeverBendBackwards") = []
{
    auto figure = Figure {};
    auto leastForward = 1.f;

    auto look = [&]
    {
        auto joints = figure.skeleton().place(figure.pose());

        for (auto side: {Side::Left, Side::Right})
        {
            auto hip = joints.position(jointOn(side, Joint::LeftThigh));
            auto knee = joints.position(jointOn(side, Joint::LeftShin));
            auto ankle = joints.position(jointOn(side, Joint::LeftFoot));
            auto line = normalize(ankle - hip);
            auto out = (knee - hip) - line * dot(knee - hip, line);
            auto forward = joints.rotation(jointOn(side, Joint::LeftFoot))
                           * Vec3 {0.f, 0.3f, -1.f};
            leastForward = std::min(leastForward, dot(out, forward));
        }
    };

    takeVariedWalk(figure, look);

    for (auto activity: everyActivity)
    {
        figure.setActivity(activity);

        for (auto step = 0; step < 150; ++step)
        {
            figure.advance(figure.frame(), 1.f / 120.f);
            look();
        }
    }

    check(leastForward > 0.f);
};

auto tFigureBones = test("Figures/bonesKeepTheirLength") = []
{
    auto figure = Figure {};
    auto worst = 0.f;

    auto look = [&]
    {
        const auto& skeleton = figure.skeleton();
        auto joints = skeleton.place(figure.pose());

        for (auto index = 1; index < jointCount; ++index)
        {
            auto joint = (Joint) index;
            auto parent = parentOf(joint);
            auto now = length(joints.position(joint) - joints.position(parent));
            worst =
                std::max(worst, std::abs(now - skeleton.boneLength(parent, joint)));
        }
    };

    takeVariedWalk(figure, look);
    check(worst < 1.e-5f);
};

auto tFigureTray = test("Figures/trayStaysLevelWhileWalking") = []
{
    auto figure = Figure {};
    figure.setActivity(Activity::CarryTray, true);

    auto worstTilt = 0.f;
    auto worstHands = 0.f;
    auto worstGap = 0.f;

    auto look = [&]
    {
        auto joints = figure.skeleton().place(figure.pose());
        auto left = joints.position(Joint::LeftHand);
        auto right = joints.position(Joint::RightHand);
        auto acrossHands = normalize(right - left);

        auto upright = std::min(1.f, figure.propFrame().up.y);
        worstTilt = std::max(worstTilt, std::acos(upright));
        worstHands = std::max(worstHands, std::abs(std::asin(acrossHands.y)));
        worstGap = std::max(worstGap,
                            std::abs(length(right - left)
                                     - 0.35f * figure.skeleton().scale()));
    };

    takeVariedWalk(figure, look);
    check(worstTilt < radians(2.f));
    check(worstHands < radians(2.f));
    check(worstGap < 0.002f);
};

auto tFigureSettles = test("Figures/standingSettlesToAFixedPose") = []
{
    auto figure = Figure {};
    auto road = Road {};
    auto along = 0.f;

    for (auto step = 0; step < 217; ++step)
    {
        along += 1.4f / 120.f;
        road.advance(figure, along, 1.f / 120.f);
    }

    for (auto step = 0; step < 360; ++step)
        road.advance(figure, along, 1.f / 120.f);

    auto settled = figure.pose();
    check(figure.gait().isStanding());

    for (auto step = 0; step < 240; ++step)
    {
        road.advance(figure, along, 1.f / 120.f);
        check(figure.pose() == settled);
        check(figure.footPlants().empty());
    }
};

auto tFigureStairRest = test("Figures/standingSettlesAnywhereOnAStair") = []
{
    for (auto place = 0; place < 12; ++place)
    {
        auto figure = Figure {};
        auto road = stairsUp();
        auto along = 0.5f + 0.1f * (float) place;
        road.place(figure, along - 0.8f);

        for (auto step = 0; step < 120; ++step)
            road.advance(
                figure, along - 0.8f + 0.8f * (float) step / 119.f, 1.f / 120.f);

        for (auto step = 0; step < 480; ++step)
            road.advance(figure, along, 1.f / 120.f);

        check(figure.gait().isStanding());
    }
};

auto tFigureRates = test("Figures/sameRoadGivesTheSamePoseAtAnyRate") = []
{
    for (auto isStair: {false, true})
    {
        auto road = isStair ? stairsUp() : Road {};
        auto speed = isStair ? 0.8f : 1.4f;
        auto start = isStair ? -1.f : 0.f;

        auto walkAt = [&](int rate, float seconds)
        {
            auto figure = Figure {};
            road.place(figure, start);
            auto steps = (int) std::lround(seconds * (float) rate);

            for (auto step = 1; step <= steps; ++step)
                road.advance(figure,
                             start + speed * (float) step / (float) rate,
                             1.f / (float) rate);

            return figure;
        };

        auto worst = 0.f;

        for (auto seconds: {0.5f, 1.f, 1.5f, 2.f, 2.5f, 3.5f})
        {
            auto usual = walkAt(60, seconds);
            worst = std::max(worst, largestJointGap(usual, walkAt(30, seconds)));
            worst = std::max(worst, largestJointGap(usual, walkAt(144, seconds)));
        }

        std::printf("  largest gap between rates %.2f mm\n", worst * 1000.f);
        check(worst < 0.003f);
    }
};

auto tFigureSmooth = test("Figures/motionHasNoJumps") = []
{
    auto figure = Figure {};
    auto last = JointPlacements {};
    auto isFirst = true;
    auto fastest = 0.f;

    // In the world, since the body is carried along.
    auto look = [&]
    {
        auto joints = figure.skeleton().place(figure.pose());

        for (auto& position: joints.positions)
            position = figure.frame().pointToWorld(position);

        for (auto joint = 0; joint < jointCount && !isFirst; ++joint)
            fastest = std::max(
                fastest, length(joints.positions[joint] - last.positions[joint]));

        last = joints;
        isFirst = false;
    };

    takeVariedWalk(figure, look);
    std::printf("  walking, fastest joint %.1f mm a step\n", fastest * 1000.f);

    // A foot swinging at about 7 m/s.
    check(fastest < 0.06f);
    fastest = 0.f;

    for (auto activity: everyActivity)
    {
        figure.setActivity(activity);

        for (auto step = 0; step < 150; ++step)
        {
            figure.advance(figure.frame(), 1.f / 120.f);
            look();
        }
    }

    std::printf("  changing activity, %.1f mm a step\n", fastest * 1000.f);
    check(fastest < 0.03f);
};

auto tFigureInterpolate = test("Figures/poseInterpolationIsContinuous") = []
{
    auto from = Figure {};
    auto to = Figure {};
    to.setActivity(Activity::SitReading, true);

    const auto& skeleton = from.skeleton();

    auto widest = [&](const FigurePose& a, const FigurePose& b)
    {
        auto first = skeleton.place(a);
        auto second = skeleton.place(b);
        auto gap = 0.f;

        for (auto joint = 0; joint < jointCount; ++joint)
            gap = std::max(
                gap, length(first.positions[joint] - second.positions[joint]));

        return gap;
    };

    check(widest(interpolate(from.pose(), to.pose(), 0.f), from.pose()) < 1.e-4f);
    check(widest(interpolate(from.pose(), to.pose(), 1.f), to.pose()) < 1.e-4f);

    auto last = from.pose();

    for (auto step = 1; step <= 100; ++step)
    {
        auto pose = interpolate(from.pose(), to.pose(), (float) step / 100.f);
        check(widest(last, pose) < 0.03f);
        last = pose;
    }
};

auto tFigureAllocations = test("Figures/nothingIsAllocatedOnceWarm") = []
{
    auto figure = Figure {{.hasCuffMark = true}};
    auto mesh = MeshData {};
    figure.writeMesh(mesh);

    auto road = stairsUp();
    road.place(figure, -1.f);
    allocationCount = 0;

    for (auto step = 0; step < 600; ++step)
    {
        if (step % 60 == 0)
            figure.setActivity(everyActivity[step / 60]);

        road.advance(figure, -1.f + 0.006f * (float) step, 1.f / 120.f);
        figure.writeMesh(mesh);
    }

    check(allocationCount == 0);
};

auto tFigureGravity = test("Figures/anyGravityGivesTheSamePose") = []
{
    for (const auto& origin:
         {Frame::fromUpAndForward({1.f, 2.f, 3.f}, {1.f, 0.f, 0.f}, {0.f, 0.f, 1.f}),
          Frame::fromUpAndForward(
              {0.f, 5.f, 0.f}, {0.f, -1.f, 0.f}, {1.f, 0.f, 0.f}),
          Frame::fromUpAndForward(
              {-2.f, 0.f, 1.f}, {0.4f, 0.5f, -0.7f}, {1.f, 0.f, 0.3f})})
    {
        auto upright = Vector<FigurePose> {};
        auto figure = Figure {};
        takeVariedWalk(figure, [&] { upright.add(figure.pose()); });

        auto tipped = Figure {};
        auto step = 0;
        auto worst = 0.f;

        auto compare = [&]
        {
            auto expected = tipped.skeleton().place(upright[step++]);
            auto found = tipped.skeleton().place(tipped.pose());

            for (auto joint = 0; joint < jointCount; ++joint)
                worst = std::max(
                    worst,
                    length(expected.positions[joint] - found.positions[joint]));
        };

        takeVariedWalk(tipped, compare, origin);
        std::printf("  largest gap %.2f mm\n", worst * 1000.f);
        check(worst < 0.003f);
    }
};

auto tFigurePlants = test("Figures/footPlantsAlternateOnTheGround") = []
{
    auto figure = Figure {};
    auto road = Road {};
    auto plants = Vector<FootPlant> {};

    for (auto step = 0; step < 600; ++step)
    {
        road.advance(figure, 1.4f * (float) step / 120.f, 1.f / 120.f);

        for (const auto& plant: figure.footPlants())
            plants.add(plant);
    }

    // Seven metres at a natural seventy centimetres a step.
    check(plants.size() >= 9 && plants.size() <= 12);

    for (auto index = 1; index < plants.size(); ++index)
    {
        check(plants[index].foot != plants[index - 1].foot);
        check(std::abs(plants[index].position.y) < 1.e-4f);
        check(plants[index].position.z < plants[index - 1].position.z);
    }
};

auto tFigureLooks = test("Figures/variedLooksDifferButStayOrdinary") = []
{
    auto first = FigureLook::varied(1, 5);
    auto second = FigureLook::varied(2, 6);
    check(first.topTone != second.topTone);
    check(FigureLook::varied(1, 5).stature == first.stature);

    for (auto seed = 0u; seed < 50u; ++seed)
    {
        auto look = FigureLook::varied(seed, seed);
        check(look.stature > 1.6f && look.stature < 1.8f);
        check(look.skinTone > look.topTone && look.topTone > look.shoeTone);
    }
};

auto tFigureCost = test("Figures/deformingIsCheap") = []
{
    auto figure = Figure {};
    auto mesh = MeshData {};
    auto road = Road {};
    figure.writeMesh(mesh);

    constexpr auto rounds = 400;
    using Clock = std::chrono::steady_clock;
    auto microseconds = [](Clock::duration time)
    { return std::chrono::duration<double, std::micro>(time).count() / rounds; };

    auto moving = Clock::duration {};
    auto bending = Clock::duration {};

    for (auto step = 0; step < rounds; ++step)
    {
        auto start = Clock::now();
        road.advance(figure, 0.0117f * (float) step, 1.f / 120.f);
        auto moved = Clock::now();
        figure.writeMesh(mesh);
        moving += moved - start;
        bending += Clock::now() - moved;
    }

    std::printf("  advance %.1f us, writeMesh %.1f us\n",
                microseconds(moving),
                microseconds(bending));

    // Generous, since a test machine may be busy or unoptimized.
    check(microseconds(bending) < 5000.0);
};
