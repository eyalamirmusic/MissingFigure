#include "Figure.h"

#include "Curves.h"

namespace MissingFigure
{
namespace
{
constexpr auto handsChangeSeconds = 0.7f;
constexpr auto legsChangeSeconds = 1.1f;
} // namespace

Figure::Figure(const FigureLook& look)
    : figureBody(look)
    , walk(figureBody.skeleton())
{
    sinceChange = legsChangeSeconds;
    solve();
}

void Figure::placeAt(const Frame& frame, const GroundHeight& ground)
{
    placement = frame;
    walk.placeAt(frame, ground);
    sinceChange = legsChangeSeconds;
    solve();
}

void Figure::advance(const Frame& frame, float seconds, const GroundHeight& ground)
{
    placement = frame;
    current.seconds += seconds;
    sinceChange = std::min(sinceChange + seconds, legsChangeSeconds);

    if (usesOwnLegs(current.activity))
        walk.placeAt(frame, ground);
    else
        walk.advance(frame, seconds, ground);

    solve();
}

void Figure::carry(const Frame& mapping)
{
    placement = mapping * placement;
    walk.carry(mapping);
}

void Figure::setActivity(Activity newActivity, bool isImmediate)
{
    if (newActivity == current.activity)
        return;

    auto hadOwnLegs = usesOwnLegs(current.activity);
    auto hasOwnLegs = usesOwnLegs(newActivity);

    before = targets;
    legsChange = hadOwnLegs || hasOwnLegs;
    sinceChange = isImmediate ? legsChangeSeconds : 0.f;
    current.activity = newActivity;
    current.seconds = 0.f;

    if (hadOwnLegs && !hasOwnLegs && !isImmediate)
    {
        // Gets up from where the feet are.
        auto feet = PerSide<Frame> {};

        for (auto side: {Side::Left, Side::Right})
        {
            const auto& foot = targets.lower.feet[(int) side];
            auto sole = foot.ankle;
            sole.y = 0.f;
            feet[(int) side] =
                placement * Frame::fromRotation(sole, foot.rotation);
        }

        walk.placeAt(placement, feet);
    }

    if (isImmediate)
        solve();
}

Frame Figure::propFrame() const
{
    return propPlacement(skeleton(), skeleton().place(solved), current.activity);
}

void Figure::solve()
{
    current.groundLevel = walk.groundLevel();
    current.walkAmount = walk.walkAmount();
    current.armSwing = walk.armSwing();
    current.climbLean = walk.climbLean();

    auto lower = usesOwnLegs(current.activity) ? lowerBodyFor(skeleton(), current)
                                               : walk.lowerBody();

    if (legsChange && sinceChange < legsChangeSeconds)
        lower = interpolate(
            before.lower, lower, ease(sinceChange / legsChangeSeconds));

    auto upper = upperBodyFor(skeleton(), lower, current);
    auto seconds = legsChange ? legsChangeSeconds : handsChangeSeconds;

    if (sinceChange < seconds)
        upper = interpolate(before.upper, upper, ease(sinceChange / seconds));

    targets = {upper, lower};
    solved = solvePose(skeleton(), targets);
}
} // namespace MissingFigure
