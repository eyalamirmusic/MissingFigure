#include "Vestibule.h"

#include <algorithm>
#include <cmath>
#include <optional>

namespace MissingFigure
{
namespace
{
constexpr auto halfWidth = 0.7f;
constexpr auto height = 2.2f;
constexpr auto wall = 0.15f;

// Where the narrow doorways end and the stretch to the left lies.
constexpr auto doorDepth = 0.3f;
constexpr auto turnFrom = 1.7f;
constexpr auto turnTo = turnFrom + halfWidth * 2.f;
constexpr auto farFace = Vestibule::onwardLength;
constexpr auto farLeft = -Vestibule::turnLength;

// Above the ground of either place, so that only one of them is seen.
constexpr auto floorLevel = 0.005f;
constexpr auto cutLevel = 0.003f;

// Of the walked ground, clear of the walls by the player's breadth.
constexpr auto walkHalfWidth = 0.45f;
constexpr auto usualDoorHalfWidth = VestibuleDoor {}.halfWidth;
constexpr auto usualDoorWalk = 0.27f;
constexpr auto doorWalkDepth = 0.55f;

constexpr auto insideName = std::string_view {".vestibule."};

float walkHalfWidthAt(const VestibuleDoor& door)
{
    return std::min(usualDoorWalk + (door.halfWidth - usualDoorHalfWidth),
                    walkHalfWidth);
}

// Along the frame's right, up and forward.
struct Block
{
    Vec3 middle() const { return (low + high) * 0.5f; }
    Vec3 size() const { return high - low; }

    bool overlaps(const Block& other) const
    {
        return low.x < other.high.x && other.low.x < high.x && low.y < other.high.y
               && other.low.y < high.y && low.z < other.high.z
               && other.low.z < high.z;
    }

    Vec3 low;
    Vec3 high;
};

Vec3 alongFrame(const Frame& frame, const Vec3& point)
{
    auto local = frame.pointToLocal(point);
    return {local.x, local.y, -local.z};
}

float part(const Vec3& vector, int axis)
{
    return axis == 0 ? vector.x : axis == 1 ? vector.y : vector.z;
}

using Doors = Array<VestibuleDoor, 2>;

// As the camera has them.
Doors raisedAtLintel(Doors doors)
{
    for (auto& door: doors)
        door.height += door.lintelLeeway;

    return doors;
}

Vector<Block> hollowsOf(const Doors& doors)
{
    const auto& near = doors[0];
    const auto& far = doors[1];

    return {
        {{-near.halfWidth, cutLevel, -near.cutBeyond},
         {near.halfWidth, near.height, doorDepth}},
        {{-halfWidth, cutLevel, doorDepth}, {halfWidth, height, turnTo}},
        {{farLeft - halfWidth, cutLevel, turnFrom}, {-halfWidth, height, turnTo}},
        {{farLeft - halfWidth, cutLevel, turnTo},
         {farLeft + halfWidth, height, farFace - doorDepth}},
        {{farLeft - far.halfWidth, cutLevel, farFace - doorDepth},
         {farLeft + far.halfWidth, far.height, farFace + far.cutBeyond}}};
}

void addDoorway(Vector<Block>& blocks,
                float left,
                float from,
                float to,
                const VestibuleDoor& door)
{
    constexpr auto outer = halfWidth + wall;
    auto halfOpening = door.halfWidth + door.clearance;
    auto opening = door.height + door.clearance;

    blocks.add(Block {{left - outer, 0.f, from}, {left - halfOpening, height, to}});
    blocks.add(Block {{left + halfOpening, 0.f, from}, {left + outer, height, to}});
    blocks.add(Block {{left - halfOpening, opening, from},
                      {left + halfOpening, height, to}});
}

Vector<Block> wallsOf(const Doors& doors)
{
    constexpr auto far = farLeft - halfWidth;
    constexpr auto farFrom = farFace - doorDepth;

    auto result = Vector<Block> {
        {{halfWidth, 0.f, doorDepth}, {halfWidth + wall, height, turnTo}},
        {{-halfWidth - wall, 0.f, doorDepth}, {-halfWidth, height, turnFrom}},
        {{far, 0.f, turnFrom - wall}, {-halfWidth - wall, height, turnFrom}},
        {{farLeft + halfWidth + wall, 0.f, turnTo},
         {halfWidth + wall, height, turnTo + wall}},
        {{far - wall, 0.f, turnFrom - wall}, {far, height, farFrom}},
        {{farLeft + halfWidth, 0.f, turnTo},
         {farLeft + halfWidth + wall, height, farFrom}}};

    addDoorway(result, 0.f, doors[0].setBack, doorDepth, doors[0]);
    addDoorway(result, farLeft, farFrom, farFace - doors[1].setBack, doors[1]);
    return result;
}

Vector<Block> floorsOf(const Doors& doors)
{
    auto near = doors[0].halfWidth;
    auto far = doors[1].halfWidth;

    return {{{farLeft - halfWidth - wall, -wall, 0.1f},
             {halfWidth + wall, floorLevel, farFace - 0.1f}},
            {{-near, -wall, 0.f}, {near, floorLevel, 0.1f}},
            {{farLeft - far, -wall, farFace - 0.1f},
             {farLeft + far, floorLevel, farFace}}};
}

Block ceiling()
{
    return {{farLeft - halfWidth - wall, height, 0.1f},
            {halfWidth + wall, height + wall, farFace - 0.1f}};
}

void addBlock(MeshData& mesh, const Block& block, const SurfaceStyle& style)
{
    auto middle = block.middle();
    addBox(mesh,
           Frame::at(Frame {}.pointAlong(middle.x, middle.y, middle.z)),
           block.size(),
           style);
}

// Against the right wall, beginning this far onward.
void addDoorLeaf(MeshData& mesh, const VestibuleDoor& door, float left, float from)
{
    constexpr auto boards = 6;
    auto board = door.halfWidth * 2.f / (float) boards;
    auto right = left + halfWidth - 0.02f;

    for (auto index = 0; index < boards; ++index)
    {
        auto near = from + board * (float) index;
        auto tone = 0.36f + (index % 2 == 0 ? 0.f : 0.05f);
        addBlock(mesh,
                 {{right - 0.05f, 0.03f, near},
                  {right, door.height - 0.01f, near + board}},
                 {.tone = tone, .medium = Medium::Wood, .objectId = 953});
    }

    for (auto share: {0.2f, 0.78f})
        addBlock(mesh,
                 {{right - 0.07f, door.height * share, from + 0.12f},
                  {right - 0.045f,
                   door.height * share + 0.05f,
                   from + door.halfWidth * 2.f - 0.02f}},
                 {.tone = 0.12f, .objectId = 954});
}

using Corners = Vector<MeshVertex>;

MeshVertex between(const MeshVertex& a, const MeshVertex& b, float share)
{
    auto result = a;
    result.position = a.position + (b.position - a.position) * share;
    result.normal = normalize(a.normal + (b.normal - a.normal) * share);
    result.surface = a.surface + (b.surface - a.surface) * share;
    result.tone = a.tone + (b.tone - a.tone) * share;
    return result;
}

struct Split
{
    Corners outside;
    Corners inside;
};

Split splitAt(
    const Corners& corners, const Frame& frame, int axis, float level, float outward)
{
    auto result = Split {};

    auto beyond = [&](const MeshVertex& vertex)
    { return (part(alongFrame(frame, vertex.position), axis) - level) * outward; };

    for (auto index = 0; index < corners.size(); ++index)
    {
        const auto& corner = corners[index];
        const auto& next = corners[(index + 1) % corners.size()];
        auto here = beyond(corner);
        auto there = beyond(next);

        (here > 0.f ? result.outside : result.inside).add(corner);

        if ((here > 0.f) == (there > 0.f))
            continue;

        auto crossing = between(corner, next, here / (here - there));
        result.outside.add(crossing);
        result.inside.add(crossing);
    }

    return result;
}

// What is left of a polygon outside a block.
void cutFrom(Vector<Corners>& pieces, const Frame& frame, const Block& block)
{
    auto kept = Vector<Corners> {};

    for (const auto& piece: pieces)
    {
        auto inside = piece;
        auto outside = Vector<Corners> {};

        for (auto axis = 0; axis < 3 && inside.size() >= 3; ++axis)
        {
            for (auto isHigh: {false, true})
            {
                auto level = part(isHigh ? block.high : block.low, axis);
                auto split =
                    splitAt(inside, frame, axis, level, isHigh ? 1.f : -1.f);

                if (split.outside.size() >= 3)
                    outside.add(split.outside);

                inside = split.inside;

                if (inside.size() < 3)
                    break;
            }
        }

        if (inside.size() < 3)
            kept.add(piece);
        else
            for (const auto& each: outside)
                kept.add(each);
    }

    pieces = kept;
}

Block boundsOf(const Vec3& a, const Vec3& b, const Vec3& c)
{
    return {{std::min({a.x, b.x, c.x}),
             std::min({a.y, b.y, c.y}),
             std::min({a.z, b.z, c.z})},
            {std::max({a.x, b.x, c.x}),
             std::max({a.y, b.y, c.y}),
             std::max({a.z, b.z, c.z})}};
}

// Nothing for a box that is not square to the frame.
std::optional<Block> blockOf(const CameraObstacle& obstacle, const Frame& frame)
{
    auto half = Vec3 {};

    for (const auto& side: {obstacle.centre.right() * obstacle.size.x,
                            obstacle.centre.up * obstacle.size.y,
                            obstacle.centre.forward * obstacle.size.z})
    {
        auto local = frame.directionToLocal(side) * 0.5f;
        auto size = Vec3 {std::abs(local.x), std::abs(local.y), std::abs(local.z)};

        if (std::max({size.x, size.y, size.z}) < length(size) * 0.9999f)
            return std::nullopt;

        half += size;
    }

    auto middle = alongFrame(frame, obstacle.centre.position);
    return Block {middle - half, middle + half};
}

CameraObstacle obstacleOf(const Block& block, const Frame& frame)
{
    auto middle = block.middle();
    return {frame.movedTo(frame.pointAlong(middle.x, middle.y, middle.z)),
            block.size()};
}

void cutFrom(Vector<Block>& pieces, const Block& hollow)
{
    constexpr auto thinnest = 0.01f;
    auto kept = Vector<Block> {};

    for (auto piece: pieces)
    {
        if (!piece.overlaps(hollow))
        {
            kept.add(piece);
            continue;
        }

        auto keep = [&](const Block& block)
        {
            auto size = block.size();

            if (std::min({size.x, size.y, size.z}) > thinnest)
                kept.add(block);
        };

        auto slice = [&](float Vec3::* axis)
        {
            auto below = piece;
            below.high.*axis = std::min(piece.high.*axis, hollow.low.*axis);
            keep(below);

            auto above = piece;
            above.low.*axis = std::max(piece.low.*axis, hollow.high.*axis);
            keep(above);

            piece.low.*axis = std::max(piece.low.*axis, hollow.low.*axis);
            piece.high.*axis = std::min(piece.high.*axis, hollow.high.*axis);
        };

        slice(&Vec3::x);
        slice(&Vec3::y);
        slice(&Vec3::z);
    }

    pieces = kept;
}

FloorPatch walkway(const std::string& id,
                   const Frame& at,
                   const Vec2& low,
                   const Vec2& high)
{
    auto floor = FloorPatch {};
    floor.id = id;
    floor.frame = at;
    floor.corners = {low, {high.x, low.y}, high, {low.x, high.y}};
    return floor;
}

// Takes up a number, far below anything.
void addSpare(SurfaceNetwork& ground, const std::string& id)
{
    auto nowhere = Frame::at({0.f, -10000.f, 0.f});
    ground.add(walkway(id, nowhere, {0.f, 0.f}, {0.1f, 0.1f}));
}

struct DoorEdge
{
    EdgeName name;

    // Onward from the vestibule's frame.
    float onward = 0.f;
};

// The first edge met on the way from the middle of a place to its door.
std::optional<DoorEdge> findDoorEdge(const SurfacePatch& patch,
                                     Vestibule::End end,
                                     const Frame& at,
                                     float doorWalkHalfWidth)
{
    auto isNear = end == Vestibule::End::Near;
    auto way = isNear ? 1.f : -1.f;
    auto left = isNear ? 0.f : farLeft;
    auto best = std::optional<DoorEdge> {};

    for (auto index = 0; index < patch.edges.size(); ++index)
    {
        const auto& edge = patch.edges[index];
        auto from = alongFrame(at, patch.axesAt(edge.pointAt(0.f)).position);
        auto to = alongFrame(at, patch.axesAt(edge.pointAt(edge.length)).position);
        auto axes = patch.axesAt(edge.pointAt(0.f));
        auto outward = axes.right() * edge.outward.x + axes.forward * edge.outward.y;

        auto spansDoor = std::min(from.x, to.x) <= left - doorWalkHalfWidth
                         && std::max(from.x, to.x) >= left + doorWalkHalfWidth;

        if (!spansDoor || std::abs(from.z - to.z) > 0.001f
            || dot(outward, at.forward) * way < 0.999f)
            continue;

        if (best && (best->onward - from.z) * way < 0.f)
            continue;

        auto first = patch.firstEdge(edge.blocker);
        best = DoorEdge {{patch.id, index - first, edge.blocker}, from.z};
    }

    return best;
}
} // namespace

Vestibule::Vestibule(const VestibuleDoor& nearDoor,
                     const VestibuleDoor& farDoor,
                     const VestibuleStyle& styleToUse)
    : style(styleToUse)
{
    doors[0] = nearDoor;
    doors[1] = farDoor;
}

std::string Vestibule::patchId(End end, std::string_view part) const
{
    return door(end).name + std::string {insideName} + std::string {part};
}

Frame Vestibule::fromFarDoor(const Frame& outsideDoor, float distanceToDoor)
{
    return outsideDoor.movedTo(
        outsideDoor.pointAlong(turnLength, 0.f, -distanceToDoor - onwardLength));
}

float Vestibule::leftOf(const Frame& vestibule, const Vec3& point)
{
    return -vestibule.pointToLocal(point).x;
}

MeshData Vestibule::mesh() const
{
    auto mesh = MeshData {};

    for (const auto& block: wallsOf(doors))
        addBlock(mesh, block, style.walls);

    for (const auto& block: floorsOf(doors))
        addBlock(mesh, block, style.floor);

    addBlock(mesh, ceiling(), style.ceiling);

    if (doors[0].hasLeaf)
        addDoorLeaf(mesh, doors[0], 0.f, doorDepth + 0.03f);

    if (doors[1].hasLeaf)
        addDoorLeaf(mesh,
                    doors[1],
                    farLeft,
                    farFace - doorDepth - doors[1].halfWidth * 2.f - 0.03f);

    return mesh;
}

void Vestibule::addObstacles(Vector<CameraObstacle>& obstacles,
                             const Frame& at) const
{
    for (const auto& block: wallsOf(raisedAtLintel(doors)))
        obstacles.add(obstacleOf(block, at));

    for (const auto& block: floorsOf(doors))
        obstacles.add(obstacleOf(block, at));

    obstacles.add(obstacleOf(ceiling(), at));
}

void Vestibule::cutOut(MeshData& mesh, const Frame& at) const
{
    const auto hollows = hollowsOf(doors);
    auto kept = Vector<std::uint32_t> {};
    kept.reserve(mesh.indices.size());
    auto added = Vector<Corners> {};

    for (auto first = 0; first < mesh.indices.size(); first += 3)
    {
        auto corner = [&](int index) -> const MeshVertex&
        { return mesh.vertices[(int) mesh.indices[first + index]]; };

        auto bounds = boundsOf(alongFrame(at, corner(0).position),
                               alongFrame(at, corner(1).position),
                               alongFrame(at, corner(2).position));
        auto pieces = Vector<Corners> {};

        for (const auto& hollow: hollows)
        {
            if (!bounds.overlaps(hollow))
                continue;

            if (pieces.empty())
                pieces.add(Corners {corner(0), corner(1), corner(2)});

            cutFrom(pieces, at, hollow);

            if (pieces.empty())
                break;
        }

        auto isTouched = std::any_of(hollows.begin(),
                                     hollows.end(),
                                     [&](const Block& hollow)
                                     { return bounds.overlaps(hollow); });

        if (isTouched)
            for (const auto& piece: pieces)
                added.add(piece);
        else
            for (auto index = 0; index < 3; ++index)
                kept.add(mesh.indices[first + index]);
    }

    mesh.indices = std::move(kept);

    for (const auto& piece: added)
    {
        auto first = mesh.addVertex(piece[0]);

        for (auto index = 1; index < piece.size(); ++index)
            mesh.addVertex(piece[index]);

        for (auto index = 1; index + 1 < piece.size(); ++index)
            mesh.addTriangle(first,
                             first + (std::uint32_t) index,
                             first + (std::uint32_t) index + 1);
    }
}

void Vestibule::cutOut(Vector<CameraObstacle>& obstacles, const Frame& at) const
{
    auto kept = Vector<CameraObstacle> {};
    const auto rooms = hollowsOf(raisedAtLintel(doors));

    for (const auto& obstacle: obstacles)
    {
        auto block = blockOf(obstacle, at);
        auto isHollowed = [&](const Block& hollow)
        { return block->overlaps(hollow); };

        if (!block || !std::any_of(rooms.begin(), rooms.end(), isHollowed))
        {
            kept.add(obstacle);
            continue;
        }

        auto pieces = Vector<Block> {*block};

        for (const auto& room: rooms)
            cutFrom(pieces, room);

        for (const auto& piece: pieces)
            kept.add(obstacleOf(piece, at));
    }

    obstacles = kept;
}

bool Vestibule::addGround(SurfaceNetwork& ground,
                          End end,
                          const Frame& at,
                          const std::string& floor) const
{
    auto index = ground.find(floor);

    if (index < 0)
        return false;

    auto doorWalk = walkHalfWidthAt(door(end));
    auto edge = findDoorEdge(ground.patch(index), end, at, doorWalk);

    if (!edge)
        return false;

    constexpr auto turnLow = turnFrom + halfWidth - walkHalfWidth;
    constexpr auto turnHigh = turnTo - halfWidth + walkHalfWidth;
    constexpr auto farInner = farFace - doorWalkDepth;

    const auto doorPatch = patchId(end, "door");
    const auto passagePatch = patchId(end, "passage");
    const auto turnPatch = patchId(end, "turn");

    // Near turns have even numbers and far ones odd, so no two that meet in the
    // middle ever have the same.
    if (ground.patches().size() % 2 != (int) end)
        addSpare(ground, patchId(end, "spare"));

    addTurn(ground, end, at);

    if (end == End::Near)
    {
        ground.add(walkway(passagePatch,
                           at,
                           {-walkHalfWidth, doorWalkDepth},
                           {walkHalfWidth, turnLow}));
        ground.add(walkway(
            doorPatch, at, {-doorWalk, edge->onward}, {doorWalk, doorWalkDepth}));

        return ground.join(edge->name, {doorPatch, StartEdge})
               && ground.join({doorPatch, EndEdge}, {passagePatch, StartEdge})
               && ground.join({passagePatch, EndEdge}, {turnPatch, StartEdge});
    }

    ground.add(walkway(passagePatch,
                       at,
                       {farLeft - walkHalfWidth, turnHigh},
                       {farLeft + walkHalfWidth, farInner}));
    ground.add(walkway(doorPatch,
                       at,
                       {farLeft - doorWalk, farInner},
                       {farLeft + doorWalk, edge->onward}));

    return ground.join(edge->name, {doorPatch, EndEdge})
           && ground.join({doorPatch, StartEdge}, {passagePatch, EndEdge})
           && ground.join({passagePatch, StartEdge}, {turnPatch, EndEdge});
}

void Vestibule::addTurn(SurfaceNetwork& ground, End end, const Frame& at) const
{
    constexpr auto low = turnFrom + halfWidth - walkHalfWidth;
    constexpr auto high = turnTo - halfWidth + walkHalfWidth;

    if (end == End::Near)
        ground.add(walkway(
            patchId(end, "turn"), at, {-middle, low}, {walkHalfWidth, high}));
    else
        ground.add(walkway(patchId(end, "turn"),
                           at,
                           {farLeft - walkHalfWidth, low},
                           {-middle, high}));
}

SurfaceNetwork Vestibule::middleGround(const SurfaceNetwork& nearGround,
                                       const Frame& inNear,
                                       const SurfaceNetwork& farGround,
                                       const Frame& inFar) const
{
    const auto nearTurn = patchId(End::Near, "turn");
    const auto farTurn = patchId(End::Far, "turn");
    auto nearNumber = nearGround.find(nearTurn);
    auto farNumber = farGround.find(farTurn);
    auto ground = SurfaceNetwork {};

    for (auto number = 0; number <= std::max(nearNumber, farNumber); ++number)
    {
        if (number == nearNumber)
            addTurn(ground, End::Near, inNear);
        else if (number == farNumber)
            addTurn(ground, End::Far, inFar);
        else
            addSpare(ground, "spare." + std::to_string(number));
    }

    ground.join(
        {nearTurn, LeftEdge}, {farTurn, RightEdge}, inFar * inNear.inverse());
    return ground;
}

bool Vestibule::isInside(std::string_view patch)
{
    return patch.find(insideName) != std::string_view::npos;
}

bool Vestibule::isAt(End end, std::string_view patch) const
{
    const auto& name = door(end).name;
    return patch.starts_with(name)
           && patch.substr(name.size()).starts_with(insideName);
}
} // namespace MissingFigure
