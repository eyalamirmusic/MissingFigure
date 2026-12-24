#include "CanalPuzzle.h"

#include "CanalPlan.h"
#include "PlayableCanal.h"

#include <Figures/Curves.h>

#include <cassert>
#include <cmath>
#include <utility>

namespace MissingFigure
{
using namespace CanalPlan;

namespace
{
// On the way to the panel, and as far to the sides as the pier goes.
constexpr auto personUntil = -4.9f;
constexpr auto lizardFrom = -0.6f;
constexpr auto pierEnd = 2.f;

// Metres up the panel, from the first feet on it to all of the body.
constexpr auto solidUntil = 0.08f;
constexpr auto inkFrom = 0.7f;
constexpr auto nearPanel = 0.1f;

constexpr auto corbelPatch = "spur.corbel";

// Of the coves from the ground up to either face, so that nothing turns at once.
constexpr auto coveRadius = 0.16f;
constexpr auto marginMiddle =
    -spanHalfWidth + (PanelGround::edgeInset + SpanPattern::margin) * 0.5f;

CurvedPatch cove(const std::string& id, float d, const Vec3& toPanel)
{
    auto patch = CurvedPatch {};
    patch.id = id;
    patch.start = Frame::fromUpAndForward(
        at(marginMiddle, quay, d), {0.f, 1.f, 0.f}, toPanel);
    patch.width = SpanPattern::margin - PanelGround::edgeInset;
    patch.radius = coveRadius;
    patch.angle = halfPi;
    return patch;
}

bool addPanelGround(SurfaceNetwork& network, const PanelGround& panelGround)
{
    auto isJoined = panelGround.addTo(network);
    network.add(cove("panel.back.foot", -coveRadius, {0.f, 0.f, -1.f}));
    network.add(cove("panel.front.foot",
                     SpanPlan::thickness + coveRadius,
                     {0.f, 0.f, 1.f}));

    // Level with the spur and with the foot of the panel, whose front is out over
    // the water by its thickness.
    auto across = Range {spur.to - 0.06f, corbel.to};
    auto depth = Range {SpanPlan::thickness + coveRadius, corbelDepth.to};
    auto floor = FloorPatch {};
    floor.id = corbelPatch;
    floor.frame = Frame::at(at(across.middle(), quay, depth.middle()));
    floor.corners = FloorPatch::rectangle(across.length(), depth.length());
    network.add(floor);

    auto join = [&](const EdgeName& from, const EdgeName& to)
    { isJoined = network.join(from, to) && isJoined; };

    join({"spur", RightEdge}, {corbelPatch, LeftEdge});
    join({corbelPatch, StartEdge}, {"panel.front.foot", StartEdge});
    join({"panel.front.foot", EndEdge}, panelGround.bottomEdge(SheetFace::Front));
    join({"span.threshold", EndEdge}, {"panel.back.foot", StartEdge});
    join({"panel.back.foot", EndEdge}, panelGround.bottomEdge(SheetFace::Back));
    return isJoined;
}

const SurfaceNetwork& standingNetwork()
{
    static const auto network = []
    {
        auto result = canalNetwork(false, coveRadius);
        [[maybe_unused]] auto isJoined = addPanelGround(
            result, PanelGround {canalSpanPanel(), coveRadius});
        assert(isJoined);
        return result;
    }();

    return network;
}

RouteStop puzzleStop(const std::string& patch, const Vec3& place)
{
    const auto& network = standingNetwork();
    return {patch, network.patch(network.find(patch)).closestTo(place)};
}

PlayerInput toward(const PlayablePlace& place, const Vec3& way)
{
    const auto& view = place.heading();
    return {.move = {dot(way, view.right()), dot(way, view.forward)}};
}

float openingHeight()
{
    return canalSpanPanel().opening().position.y;
}
} // namespace

GroundChange canalGround(CanalSpan span)
{
    if (span == CanalSpan::Built)
        return {canalNetwork(true),
                canalObstacles(true),
                {{CanalPerson::trayAttendant, canalTrayRoute(true)}}};

    return {standingNetwork(),
            canalObstacles(span == CanalSpan::Folding),
            {}};
}

CanalPuzzle::CanalPuzzle(Grounds groundsToUse)
    : grounds(std::move(groundsToUse))
    , panelGround(canalSpanPanel(), coveRadius)
    , puzzle(canalSpanPanel())
    , hasStair(std::make_shared<bool>(false))
{
}

void CanalPuzzle::prepare(PlayableSetup& setup) const
{
    auto standing = grounds(CanalSpan::Standing);
    setup.network = std::move(standing.network);
    setup.cameraObstacles = std::move(standing.cameraObstacles);

    auto forms = PlayerForms {};
    forms.lizardScale = lizardScale;

    auto nearer = risingBetween(at(0.f, 0.f, personUntil), at(0.f, 0.f, lizardFrom));
    forms.change = [nearer, hasStair = hasStair](const Vec3& ground)
    {
        auto isOnPier = std::abs(ground.x) < pierSide && -ground.z < pierEnd;
        return *hasStair || !isOnPier ? 0.f : nearer(ground);
    };

    forms.flatness = [hasStair = hasStair](const Vec3& ground)
    {
        auto isOnPanel =
            std::abs(ground.x) < spanHalfWidth && std::abs(ground.z) < nearPanel;
        return *hasStair || !isOnPanel
                   ? 0.f
                   : easeBetween(solidUntil, inkFrom, ground.y);
    };

    // Where the lizard comes to lie never depends on how it went in.
    const auto& panel = canalSpanPanel();
    auto opening = panel.opening();
    auto lying =
        panel.frameAt(SheetFace::Back, opening.position.x, opening.position.y, 1.f);

    auto landing = PlayerLanding {};
    landing.network = grounds(CanalSpan::Built).network;
    landing.lizardScale = lizardScale;
    landing.metresToChange = metresToStandUp;
    auto walker = Walker {landing.network};
    [[maybe_unused]] auto isPlaced =
        walker.placeNear(lying.turnedAbout(lying.up, opening.heading));
    assert(isPlaced);
    landing.pose = walker.pose();
    forms.landing = std::move(landing);
    setup.playerForms = std::move(forms);
}

void CanalPuzzle::step(PlayablePlace& place, const PlayerInput& input, float seconds)
{
    auto isPressed = input.shouldInteract && !wasActionHeld;
    wasActionHeld = input.shouldInteract;
    foldBefore = puzzle.fold();

    if (*hasStair)
        return;

    auto bridge = BridgeInput {.isActionPressed = isPressed};
    const auto& view = place.heading();
    bridge.wish = wishDirection(input.move, view, view.up);

    if (place.playerForm() >= 1.f)
        bridge.contact = panelGround.contactOf(place.walker().pose());

    puzzle.update(bridge, seconds);
    sounds.follow(puzzle, foldBefore);

    if (puzzle.isCarrying() && !isOpenToView)
        isOpenToView = place.changeGround(grounds(CanalSpan::Folding));

    if (puzzle.isReadyToPeel() && place.landPlayer(grounds(CanalSpan::Built)))
    {
        puzzle.finishPeeling();
        *hasStair = true;
        return;
    }

    if (puzzle.isHolding())
        hold(place);
}

void CanalPuzzle::hold(PlayablePlace& place) const
{
    auto held = PlayerHold {puzzle.carriedFrame(), nullptr};

    // The lizard bends with the sheet it lies on.
    if (puzzle.isCarrying())
        held.surface = [contact = puzzle.contact(),
                        from = foldBefore,
                        to = puzzle.fold()](const Vec2& beside, float blend)
        {
            auto cosine = std::cos(contact.heading);
            auto sine = std::sin(contact.heading);
            auto on = contact.position
                      + Vec2 {beside.x * cosine - beside.y * sine,
                              beside.x * sine + beside.y * cosine};
            return canalSpanPanel()
                .frameAt(contact.face, on.x, on.y, mix(from, to, blend));
        };

    place.holdPlayer(std::move(held));
}

float CanalPuzzle::fold(float blend) const
{
    return mix(foldBefore, puzzle.fold(), blend);
}

void CanalPuzzle::finish(PlayablePlace& place)
{
    // From what it is here to a person, as they walk on.
    place.setPlayerForm(0.f);
    place.setPlayerForm({});
    puzzle.restore({.isBuilt = true});
    foldBefore = 1.f;
    *hasStair = true;
}

CanalPuzzleWalk::CanalPuzzleWalk()
    : toFront({puzzleStop("towpath.west", at(-2.1f, quay, -5.4f)),
               puzzleStop("service.ledge", at(-2.1f, quay, -1.f)),
               puzzleStop("spur.neck", at(-2.f, quay, -0.3f)),
               puzzleStop("spur", at(-1.7f, quay, 0.4f)),
               puzzleStop(corbelPatch, at(marginMiddle, quay, 0.34f))})
    , panelGround(canalSpanPanel(), coveRadius)
    , away({canalStop("span.stair", at(-0.4f, farTread, 2.6f)),
            canalStop("span.head", at(-0.2f, farTread, spanReach - 0.05f)),
            canalStop("far.tread", at(0.f, farTread, farTreadDepth.middle())),
            canalStop("far.stair", at(0.f, terrace, 5.f)),
            canalStop("terrace.walk", at(0.f, terrace, 7.8f))})
{
}

void CanalPuzzleWalk::goOn(Stage next)
{
    stage = next;
    sinceStage = 0.f;
}

PlayerInput CanalPuzzleWalk::next(const PlayablePlace& place,
                                  const CanalPuzzle& puzzle,
                                  float seconds)
{
    constexpr auto tryFor = 3.f;
    constexpr auto leaveFor = 0.6f;
    constexpr auto inward = Vec3 {1.f, 0.f, 0.f};

    sinceStage += seconds;

    auto along = [&](GuidedWalk& walk, Stage after) -> PlayerInput
    {
        auto move = walk.move(place);

        if (walk.isDone())
            goOn(after);

        // Round every corner the view comes after, as a player would bring it.
        auto facing = dot(place.walker().frame().forward, place.heading().forward);
        return {.move = move, .shouldRecentre = facing < 0.8f};
    };

    auto contact = panelGround.contactOf(place.walker().pose());

    switch (stage)
    {
        case Stage::ToFront:
            return along(toFront, Stage::ClimbFront);

        case Stage::ClimbFront:
            if (contact && contact->position.y >= openingHeight())
                goOn(Stage::TryFront);

            return toward(place, normalize(Vec3 {0.f, 1.f, 1.f}));

        case Stage::TryFront:
            if (sinceStage > tryFor)
                goOn(Stage::LeaveFront);

            return toward(place, inward);

        case Stage::LeaveFront:
            if (sinceStage > leaveFor)
                goOn(Stage::ToBack);

            return toward(place, -inward);

        case Stage::ToBack:
        {
            if (!contact)
                return {};

            if (contact->face == SheetFace::Back
                && contact->position.y <= openingHeight())
                goOn(Stage::Enter);

            // Every face counts its forward from the back over to the front.
            auto on = canalSpanPanel().frameAt(
                contact->face, contact->position.x, contact->position.y, 0.f);
            return toward(place, -on.forward);
        }

        case Stage::Enter:
            if (puzzle.phase() == BridgePhase::Registering)
            {
                goOn(Stage::Ride);
                return {.shouldInteract = true};
            }

            return toward(place, inward);

        case Stage::Ride:
            if (puzzle.isBuilt())
                goOn(Stage::Leave);

            return {};

        case Stage::Leave:
            return along(away, Stage::Done);

        case Stage::Done:
            break;
    }

    return {};
}
} // namespace MissingFigure
