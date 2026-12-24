#include "LizardMesh.h"

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
namespace
{
constexpr auto firstKnot = 1.5f;
constexpr auto lastKnot = -2.f;
constexpr auto shoulderAhead = 0.49f;
constexpr auto hipAhead = -0.42f;
constexpr auto girdleSpan = shoulderAhead - hipAhead;
constexpr auto spineSway = 0.075f;

float smoothBetween(float from, float to, float value)
{
    auto amount = std::clamp((value - from) / (to - from), 0.f, 1.f);
    return amount * amount * (3.f - 2.f * amount);
}

// First the outline alone moves, then the body fills it, then the legs lift it.
float contourStage(float emergence)
{
    return smoothBetween(0.f, 0.45f, emergence);
}

float volumeStage(float emergence)
{
    return smoothBetween(0.2f, 0.8f, emergence);
}

float standingStage(float emergence)
{
    return smoothBetween(0.65f, 1.f, emergence);
}

float mix(float from, float to, float amount)
{
    return from + (to - from) * amount;
}

struct SpineCurve
{
    // Beside the straight line through the body, for a point this far ahead.
    float sideways(float ahead) const
    {
        auto swing = sway * std::cos(strideAngle);
        auto slope = pi / girdleSpan;

        if (ahead > shoulderAhead)
        {
            // The head keeps looking where the animal is going.
            auto past = ahead - shoulderAhead;
            auto turned = std::max(0.f, past - 0.15f);
            return swing * slope * past * std::exp(-past * 3.f)
                   - headTurn * turned * turned * 1.1f;
        }

        if (ahead < hipAhead)
        {
            auto past = hipAhead - ahead;
            return sway * slope * past / (1.f + 0.7f * past)
                   * std::cos(strideAngle - 2.4f * past);
        }

        auto middle = (shoulderAhead + hipAhead) * 0.5f;
        return -swing * std::cos(slope * (ahead - middle));
    }

    Vec2 at(float ahead) const
    {
        auto angle = bend * ahead;
        auto isStraight = std::abs(angle) < 1.e-4f;
        auto onPath = isStraight ? Vec2 {-0.5f * angle * ahead, ahead}
                                 : Vec2 {(std::cos(angle) - 1.f) / bend,
                                         std::sin(angle) / bend};
        auto right = Vec2 {std::cos(angle), std::sin(angle)};
        return onPath + right * sideways(ahead);
    }

    float sway = 0.f;
    float strideAngle = 0.f;
    float bend = 0.f;
    float headTurn = 0.f;
};

float knotAhead(int knot, int knotCount)
{
    return mix(firstKnot, lastKnot, (float) knot / (float) (knotCount - 1));
}

Vec3 mixSmoothly(const Vec3& before,
                 const Vec3& from,
                 const Vec3& to,
                 const Vec3& after,
                 float amount)
{
    auto square = amount * amount;
    auto cube = square * amount;
    return (before * (2.f * square - cube - amount)
            + from * (2.f - 5.f * square + 3.f * cube)
            + to * (amount + 4.f * square - 3.f * cube) + after * (cube - square))
           * 0.5f;
}

Vec3 across(const Vec3& value, const Vec3& axis)
{
    return normalize(value - axis * dot(value, axis));
}

// A leg from the trunk through its joint and ankle to the roots of the toes, with
// the corners rounded off.
struct LegPath
{
    Vec3 cornered(float along) const
    {
        if (along < elbowAlong)
            return lerp(shoulder, elbow, std::max(0.f, along) / elbowAlong);

        if (along < ankleAlong)
            return lerp(
                elbow, ankle, (along - elbowAlong) / (ankleAlong - elbowAlong));

        return lerp(
            ankle, palm, std::min(1.f, (along - ankleAlong) / (1.f - ankleAlong)));
    }

    Vec3 at(float along) const
    {
        constexpr auto rounding = 0.1f;
        return (cornered(along - rounding) + cornered(along) * 2.f
                + cornered(along + rounding))
               * 0.25f;
    }

    static constexpr auto elbowAlong = 0.42f;
    static constexpr auto ankleAlong = 0.82f;

    Vec3 shoulder;
    Vec3 elbow;
    Vec3 ankle;
    Vec3 palm;
};

Vec3 jointBetween(const Vec3& start,
                  const Vec3& end,
                  float upperLength,
                  float lowerLength,
                  const Vec3& toward)
{
    auto chord = end - start;
    auto reach = length(chord);

    if (reach < 1.e-4f)
        return start;

    auto stretch = std::max(1.f, reach / (0.98f * (upperLength + lowerLength)));
    auto upper = upperLength * stretch;
    auto lower = lowerLength * stretch;
    auto along = chord / reach;
    auto foot =
        std::clamp((upper * upper - lower * lower + reach * reach) / (2.f * reach),
                   -upper,
                   upper);
    auto height = std::sqrt(std::max(0.f, upper * upper - foot * foot));
    return start + along * foot + across(toward, along) * height;
}
} // namespace

LizardMesh::Turn::Turn(float angle)
    : cosine(std::cos(angle))
    , sine(std::sin(angle))
{
}

Vec3 LizardMesh::Turn::apply(const Vec3& value, const Vec3& normal) const
{
    return value * cosine + cross(normal, value) * sine
           + normal * (dot(normal, value) * (1.f - cosine));
}

LizardMesh::LizardMesh(const LizardLook& look)
    : model(buildLizardModel(look))
{
    auto count = model.vertices.size();
    mesh.vertices.resize(count);
    mesh.indices = model.indices;
    solid.resize(count);
    normals.resize(count);
    rootPulls.resize(count);
    flat.resize(model.flatPoints.size());
    layTailRows();
    spine.resize(model.trunkRows.size());
    blends.resize(model.blendRows.size());

    for (auto index = 0; index < count; ++index)
    {
        auto& vertex = mesh.vertices[index];
        vertex.surface = model.surfaces[index];
        vertex.mediumId = (std::uint32_t) Medium::Scales;
        vertex.objectId = look.objectId;
    }

    auto page =
        LizardSurface {[](const Vec2& offset)
                       { return LizardGround {{offset.x, 0.f, -offset.y}}; }};
    update(page, LizardGait {page}, {});
}

Span<const int> LizardMesh::contour() const
{
    return {model.contour.getVector().data(), model.contour.getSize()};
}

const MeshData& LizardMesh::update(const LizardSurface& surface,
                                   const LizardGait& gait,
                                   const LizardPose& pose)
{
    placeSpine(surface, gait, pose);
    placeTrunk();

    for (auto limb = 0; limb < lizardLimbCount; ++limb)
        placeLimb((LizardLimb) limb, gait, pose);

    swingTail(pose);
    placeFlat(pose.page != nullptr ? *pose.page : surface);
    turnRows(0, spine.size());

    for (const auto& limb: model.limbs)
        turnRows(limb.firstBlendRow, limb.rows.size());

    pullLimbRoots();
    blendVertices();
    updateNormals();
    return mesh;
}

void LizardMesh::placeSpine(const LizardSurface& surface,
                            const LizardGait& gait,
                            const LizardPose& pose)
{
    auto standing = standingStage(pose.emergence.at(
                        0.5f * (lizardShoulderStation + lizardHipStation)))
                    * (1.f - 0.6f * pose.crouch);
    auto curve = SpineCurve {.sway = spineSway * standing,
                             .strideAngle = gait.strideAngle(),
                             .bend = gait.bend(),
                             .headTurn = pose.headTurn};

    auto raw = Array<LizardGround, knotCount> {};

    for (auto knot = 0; knot < knotCount; ++knot)
        raw[knot] = surface(curve.at(knotAhead(knot, knotCount)));

    // A body is too stiff to follow an edge exactly, but never sinks into one.
    auto soften = [](const auto& from, auto& to, bool staysAbove)
    {
        for (auto knot = 0; knot < knotCount; ++knot)
        {
            auto reach = std::min({knot, knotCount - 1 - knot, 2});
            auto position = Vec3 {};
            auto normal = Vec3 {};
            auto total = 0.f;

            for (auto offset = -reach; offset <= reach; ++offset)
            {
                auto weight = 3.f - (float) std::abs(offset);
                position += from[knot + offset].position * weight;
                normal += from[knot + offset].normal * weight;
                total += weight;
            }

            to[knot] = {position / total, normalize(normal)};

            if (staysAbove)
            {
                auto below =
                    dot(from[knot].position - to[knot].position, to[knot].normal);
                to[knot].position += to[knot].normal * std::max(0.f, below);
            }
        }
    };

    auto softened = Array<LizardGround, knotCount> {};
    soften(raw, softened, true);
    soften(softened, knots, false);

    auto rowCount = spine.size();
    constexpr auto knotSpacing = (firstKnot - lastKnot) / (float) (knotCount - 1);

    for (auto row = 0; row < rowCount; ++row)
    {
        const auto& shape = model.trunkRows[row];
        auto position = (firstKnot - shape.ahead) / knotSpacing;
        auto knot = std::clamp((int) position, 1, knotCount - 3);
        auto amount = position - (float) knot;
        auto& result = spine[row];

        result.ground.position = mixSmoothly(knots[knot - 1].position,
                                             knots[knot].position,
                                             knots[knot + 1].position,
                                             knots[knot + 2].position,
                                             amount);
        result.ground.normal = normalize(mixSmoothly(knots[knot - 1].normal,
                                                     knots[knot].normal,
                                                     knots[knot + 1].normal,
                                                     knots[knot + 2].normal,
                                                     amount));

        auto emergence = pose.emergence.at(shape.along);
        auto lifted = standingStage(emergence) * (1.f - pose.crouch);
        auto lying = shape.bellyDepth + 0.01f;
        auto neck = std::max(0.f, shape.ahead - 0.45f);
        auto height = mix(lying, std::max(lying, shape.axisHeight), lifted)
                      + pose.headLift * neck * neck * 0.42f;

        result.centre = result.ground.position + result.ground.normal * height;
        blends[row] = {.ground = result.ground,
                       .contour = contourStage(emergence),
                       .volume = volumeStage(emergence)};
    }

    for (auto row = 0; row < rowCount; ++row)
    {
        auto& result = spine[row];
        const auto& before = spine[std::max(0, row - 2)].centre;
        const auto& after = spine[std::min(rowCount - 1, row + 2)].centre;
        result.ahead = normalize(before - after);
        result.right = normalize(cross(result.ahead, result.ground.normal));
        result.up = cross(result.right, result.ahead);
    }

    const auto& snout = spine[4];
    snoutFrame = {snout.centre + snout.up * 0.05f + snout.ahead * 0.05f,
                  snout.up,
                  snout.ahead};
}

void LizardMesh::placeTrunk()
{
    for (const auto& point: model.trunkPoints)
    {
        const auto& row = spine[point.row];
        solid[point.vertex] = row.centre + row.right * point.right
                              + row.ahead * point.ahead + row.up * point.up;
    }
}

void LizardMesh::placeLimb(LizardLimb limb,
                           const LizardGait& gait,
                           const LizardPose& pose)
{
    const auto& shape = model.limbs[(int) limb];
    const auto& foot = gait.foot(limb);
    const auto& trunk = spine[shape.rootTrunkRow];
    auto isFore = limb == LizardLimb::LeftFore || limb == LizardLimb::RightFore;
    auto isLeft = limb == LizardLimb::LeftFore || limb == LizardLimb::LeftHind;
    auto outside = trunk.right * (isLeft ? -1.f : 1.f);

    auto trunkEmergence =
        pose.emergence.at(model.trunkRows[shape.rootTrunkRow].along);
    auto footEmergence = pose.emergence.limb(limb);

    const auto& up = foot.ground.normal;
    auto toes = across(foot.heading, up);
    auto inside = cross(toes, up) * (isLeft ? 1.f : -1.f);
    auto sole =
        foot.ground.position + up * (foot.height * standingStage(footEmergence));

    auto path = LegPath {};
    path.ankle = sole + up * 0.062f - toes * 0.055f;
    path.palm = sole + up * 0.037f + toes * 0.062f;

    for (auto vertex: shape.rootRing)
        path.shoulder += solid[vertex];

    path.shoulder /= (float) shape.rootRing.size();
    path.shoulder += (trunk.centre - path.shoulder) * 0.15f;

    auto toward =
        trunk.up * 0.9f + outside * 0.55f + trunk.ahead * (isFore ? -0.6f : 0.6f);

    // Straighter while the body still lies low, or the leg would fold on itself.
    auto standing = mix(0.8f, 1.f, standingStage(trunkEmergence));
    auto upperLength = (isFore ? 0.275f : 0.3f) * standing;
    auto lowerLength = (isFore ? 0.275f : 0.29f) * standing;
    path.elbow =
        jointBetween(path.shoulder, path.ankle, upperLength, lowerLength, toward);

    struct Ring
    {
        Vec3 centre;
        Vec3 front;
        Vec3 up;
    };

    constexpr auto mostRows = 32;
    auto rings = Array<Ring, mostRows> {};
    auto rowCount = shape.rows.size();

    for (auto row = 0; row < rowCount; ++row)
    {
        auto along = shape.rows[row].along;
        auto axis = normalize(path.at(along + 0.08f) - path.at(along - 0.08f));
        auto front = across(
            lerp(trunk.ahead, inside, smoothBetween(0.5f, 0.95f, along)), axis);

        rings[row] = {
            path.at(along), front, isLeft ? cross(front, axis) : cross(axis, front)};

        auto emergence = mix(trunkEmergence, footEmergence, along);
        blends[shape.firstBlendRow + row] = {
            .ground = {lerp(trunk.ground.position, foot.ground.position, along),
                       normalize(lerp(trunk.ground.normal, up, along))},
            .contour = contourStage(emergence),
            .volume = volumeStage(emergence)};
    }

    for (const auto& point: shape.points)
    {
        const auto& ring = rings[point.row];
        auto onLeg = ring.centre + ring.front * point.front + ring.up * point.up;

        if (point.rootWeight > 0.f)
        {
            auto atRoot = solid[point.rootVertex] + ring.centre - path.shoulder;
            onLeg = lerp(onLeg, atRoot, point.rootWeight);
        }

        solid[point.vertex] = onLeg;
    }

    for (const auto& point: shape.footPoints)
        solid[point.vertex] = sole + inside * point.place.x + toes * point.place.y
                              + up * point.place.z;
}

Vec2 LizardMesh::SwungRow::apply(const Vec2& point) const
{
    auto offset = point - from;

    if (evened > 0.f)
    {
        auto share = dot(offset, across) / std::max(1.e-9f, lengthSquared(across));
        offset = lerp(offset, evenedAcross * share, evened);
    }

    return to
           + Vec2 {offset.x * cosine - offset.y * sine,
                   offset.x * sine + offset.y * cosine};
}

void LizardMesh::layTailRows()
{
    constexpr auto evening = 8;
    auto rowCount = model.trunkRows.size();
    swungRows.resize(rowCount);

    for (auto row = 0; row < rowCount; ++row)
    {
        const auto& ends = model.blendRows[row];
        const auto& left = model.flatPoints[model.vertices[ends.first].flatPoint];
        const auto& right = model.flatPoints[model.vertices[ends.last].flatPoint];
        swungRows[row].from = (left + right) * 0.5f;
        swungRows[row].across = right - left;
    }

    for (auto row = 0; row < rowCount; ++row)
    {
        auto& result = swungRows[row];
        auto reach = std::min({row, rowCount - 1 - row, evening});
        auto total = 0.f;

        for (auto offset = -reach; offset <= reach; ++offset)
        {
            auto weight = (float) (reach + 1 - std::abs(offset));
            result.evenedFrom += swungRows[row + offset].from * weight;
            result.evenedAcross += swungRows[row + offset].across * weight;
            total += weight;
        }

        result.evenedFrom /= total;
        result.evenedAcross /= total;
    }
}

void LizardMesh::swingTail(const LizardPose& pose)
{
    // The tail bends over its whole length, each row a little more than the last.
    constexpr auto tailStarts = 0.6f;
    constexpr auto tailBendsTo = 0.85f;
    constexpr auto slimsFrom = 0.5f;
    constexpr auto slimsTo = 0.68f;
    constexpr auto evensFrom = 0.5f;
    constexpr auto evensTo = 0.6f;

    auto size = pose.tailSize;

    for (auto row = 0; row < swungRows.size(); ++row)
    {
        auto along = model.trunkRows[row].along;
        auto share = smoothBetween(tailStarts, tailBendsTo, along);
        auto turned = -pose.tailSwing * share;
        auto& result = swungRows[row];
        result.evened = pose.tailEvened * smoothBetween(evensFrom, evensTo, along);

        auto middle = lerp(result.from, result.evenedFrom, result.evened);
        auto to = middle;

        if (row > 0)
        {
            const auto& before = swungRows[row - 1];
            auto step = middle - lerp(before.from, before.evenedFrom, before.evened);
            auto stepSize = mix(1.f, size, share);
            to = before.to
                 + Vec2 {step.x * std::cos(turned) - step.y * std::sin(turned),
                         step.x * std::sin(turned) + step.y * std::cos(turned)}
                       * stepSize;
        }

        // Slender from its root, so that a shorter tail is still a tail.
        auto width = mix(1.f, size, smoothBetween(slimsFrom, slimsTo, along));
        result.to = to;
        result.cosine = std::cos(turned) * width;
        result.sine = std::sin(turned) * width;
    }
}

void LizardMesh::placeFlat(const LizardSurface& surface)
{
    constexpr auto reach = 0.3f;
    pageRight =
        normalize(surface({reach, 0.f}).position - surface({-reach, 0.f}).position);
    pageAhead =
        normalize(surface({0.f, reach}).position - surface({0.f, -reach}).position);

    for (const auto& vertex: model.vertices)
    {
        // The belly shares the back's.
        if (vertex.side < 0.f || blends[vertex.blendRow].volume >= 1.f)
            continue;

        const auto& point = model.flatPoints[vertex.flatPoint];
        auto isTrunk = vertex.blendRow < swungRows.size();
        flat[vertex.flatPoint] =
            surface(isTrunk ? swungRows[vertex.blendRow].apply(point) : point);
    }
}

void LizardMesh::turnRows(int firstRow, int rowCount)
{
    auto isEmerging = [](const BlendRow& row) { return row.contour < 1.f; };

    if (std::none_of(blends.begin() + firstRow,
                     blends.begin() + firstRow + rowCount,
                     isEmerging))
        return;

    auto pageEnd = [&](int vertex)
    { return flat[model.vertices[vertex].flatPoint].position; };

    auto groundEnd = [&](const BlendRow& row, int vertex)
    {
        const auto& normal = row.ground.normal;
        const auto& point = solid[vertex];
        return point - normal * dot(point - row.ground.position, normal);
    };

    for (auto index = firstRow; index < firstRow + rowCount; ++index)
    {
        const auto& ends = model.blendRows[index];
        auto& row = blends[index];
        row.groundMiddle =
            (groundEnd(row, ends.first) + groundEnd(row, ends.last)) * 0.5f;

        // Rows that are out already have no place on the page worth looking up.
        row.pageMiddle = row.volume < 1.f
                             ? (pageEnd(ends.first) + pageEnd(ends.last)) * 0.5f
                             : row.groundMiddle;
    }

    for (auto index = firstRow; index < firstRow + rowCount; ++index)
    {
        auto& row = blends[index];

        if (row.volume >= 1.f)
            continue;

        const auto& ends = model.blendRows[index];
        const auto& normal = row.ground.normal;
        const auto& before = blends[std::max(firstRow, index - 4)];
        const auto& after = blends[std::min(firstRow + rowCount - 1, index + 4)];

        auto angleBetween = [&](const Vec3& from, const Vec3& to)
        { return std::atan2(dot(cross(from, to), normal), dot(from, to)); };

        auto middleOf = [](const BlendRow& other)
        { return lerp(other.pageMiddle, other.groundMiddle, other.contour); };

        auto pageLine = after.pageMiddle - before.pageMiddle;
        auto groundLine = after.groundMiddle - before.groundMiddle;
        auto line = middleOf(after) - middleOf(before);

        auto pageAcross = pageEnd(ends.last) - pageEnd(ends.first);
        auto groundAcross = groundEnd(row, ends.last) - groundEnd(row, ends.first);
        auto pageSkew = angleBetween(pageLine, pageAcross);
        auto groundSkew = angleBetween(groundLine, groundAcross);

        // The short way from one skew to the other.
        auto change = groundSkew - pageSkew;
        change -= twoPi * std::round(change / twoPi);

        row.pageTurn = Turn {angleBetween(pageLine, line) + change * row.contour};
        row.groundTurn =
            Turn {angleBetween(groundLine, line) + change * (row.contour - 1.f)};
    }
}

Vec3 LizardMesh::drawnBy(const BlendRow& row, int vertex) const
{
    const auto& normal = row.ground.normal;
    auto height = dot(solid[vertex] - row.ground.position, normal);
    auto below = solid[vertex] - normal * height;
    const auto& ink = flat[model.vertices[vertex].flatPoint].position;

    return lerp(row.pageMiddle + row.pageTurn.apply(ink - row.pageMiddle, normal),
                row.groundMiddle
                    + row.groundTurn.apply(below - row.groundMiddle, normal),
                row.contour);
}

void LizardMesh::pullLimbRoots()
{
    for (const auto& limb: model.limbs)
    {
        const auto& legRow = blends[limb.firstBlendRow];

        for (auto root: limb.openingVertices)
        {
            const auto& trunkRow = blends[model.vertices[root].blendRow];
            auto isMoving = trunkRow.volume < 1.f && legRow.volume < 1.f;
            rootPulls[root] =
                isMoving ? drawnBy(trunkRow, root) - drawnBy(legRow, root) : Vec3 {};
        }
    }
}

void LizardMesh::blendVertices()
{
    for (auto index = 0; index < solid.size(); ++index)
    {
        const auto& shape = model.vertices[index];
        const auto& row = blends[shape.blendRow];
        auto& vertex = mesh.vertices[index];

        vertex.tone = mix(shape.flatTone, shape.solidTone, row.volume);

        // As the outline goes, so that the marks stay straight on what it encloses.
        vertex.surface =
            lerp(model.flatMarks[index].surface, model.surfaces[index], row.contour);

        if (row.volume >= 1.f)
        {
            vertex.position = solid[index];
            continue;
        }

        const auto& ink = flat[shape.flatPoint];
        const auto& ground = row.ground;
        auto height = dot(solid[index] - ground.position, ground.normal);
        auto drawn = drawnBy(row, index);

        if (shape.rootPull > 0.f)
            drawn += rootPulls[shape.root] * shape.rootPull;

        vertex.position = drawn + ground.normal * (height * row.volume)
                          + ink.normal * (shape.inkHeight * (1.f - row.volume));
    }
}

void LizardMesh::updateNormals()
{
    for (auto& normal: normals)
        normal = {};

    const auto& indices = mesh.indices;

    for (auto index = 0; index < indices.size(); index += 3)
    {
        auto a = (int) indices[index];
        auto b = (int) indices[index + 1];
        auto c = (int) indices[index + 2];
        const auto& corner = mesh.vertices[a].position;
        auto normal = cross(mesh.vertices[b].position - corner,
                            mesh.vertices[c].position - corner);
        normals[a] += normal;
        normals[b] += normal;
        normals[c] += normal;
    }

    for (auto index = 0; index < normals.size(); ++index)
    {
        const auto& shape = model.vertices[index];
        const auto& row = blends[shape.blendRow];
        auto& vertex = mesh.vertices[index];
        auto normal = normalize(normals[index]);

        // Only what is almost flat needs help: from there on the form shades itself.
        if (row.volume < 1.f)
            normal = normalize(lerp(row.ground.normal * shape.side,
                                    normal,
                                    smoothBetween(0.f, 0.4f, row.volume)));

        auto along = mesh.vertices[shape.after].position
                     - mesh.vertices[shape.before].position;

        if (row.contour < 1.f)
        {
            const auto& direction = model.flatMarks[index].direction;
            along = lerp(pageRight * direction.x + pageAhead * direction.y,
                         normalize(along),
                         row.contour);
        }

        vertex.normal = normal;
        vertex.markDirection = across(along, normal);
    }
}
} // namespace MissingFigure
