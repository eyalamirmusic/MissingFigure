#include "BridgePuzzle.h"

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
namespace
{
constexpr auto smallestWish = 0.2f;

// Of the angle between a wish and the way in, inside which it is a push.
constexpr auto pushCosine = 0.5f;

// Drawing in slows down as it arrives, but does arrive.
constexpr auto drawRate = 4.f;
constexpr auto slowestDraw = 0.06f;
constexpr auto fastestDraw = 0.45f;
constexpr auto slowestTurn = 0.5f;
constexpr auto fastestTurn = 3.f;

constexpr auto closingPerSecond = 4.f;

// What is left of an error, the same at any tick length.
float shrunk(float error, float slowest, float fastest, float seconds)
{
    auto floor = slowest / drawRate;
    auto left = (error + floor) * std::exp(-drawRate * seconds) - floor;
    return std::max({left, error - fastest * seconds, 0.f});
}

float headingBetween(float from, float to)
{
    return std::remainder(to - from, twoPi);
}
} // namespace

BridgePuzzle::BridgePuzzle(const SpanPanel& panelToUse)
    : panel(&panelToUse)
{
    auto opening = panel->opening();
    target = {SheetFace::Back, opening.position, opening.heading};
}

void BridgePuzzle::update(const BridgeInput& input, float seconds)
{
    justPressed = false;

    if (current != BridgePhase::Folding && current != BridgePhase::Built)
    {
        if (!input.contact)
        {
            letGo();
            isLeftAlone = false;
            current = BridgePhase::Idle;
        }
        else if (held)
            holdOn(input, seconds);
        else
            approach(input);
    }
    else
        mechanism.update(seconds);

    if (mechanism.state() == SpanState::Built)
        current = BridgePhase::Built;

    closeNotch(held ? held : input.contact, seconds);
}

void BridgePuzzle::approach(const BridgeInput& input)
{
    const auto& contact = *input.contact;
    auto push = pushOf(input.wish);
    current = BridgePhase::Idle;

    if (contact.face == SheetFace::Roll
        || distance(contact.position, target.position) > drawDistance)
    {
        isLeftAlone = false;
        return;
    }

    if (contact.face == SheetFace::Front)
        current = BridgePhase::Mismatched;

    if (push == Push::Inward || input.isActionPressed)
        isLeftAlone = false;

    if (push == Push::Away || isLeftAlone || !isWithinDraw(contact))
        return;

    // The walker has already moved this tick; drawing in begins with the next.
    held = contact;
    isPressWanted = input.isActionPressed;

    if (contact.face == SheetFace::Back)
        current = BridgePhase::Registering;
}

void BridgePuzzle::holdOn(const BridgeInput& input, float seconds)
{
    auto push = pushOf(input.wish);

    if (push == Push::Away)
    {
        letGo();
        isLeftAlone = true;

        // What the walker did with the wish stands.
        current = input.contact->face == SheetFace::Front ? BridgePhase::Mismatched
                                                          : BridgePhase::Idle;
        return;
    }

    drawIn(seconds);

    if (held->face == SheetFace::Front)
    {
        current = BridgePhase::Mismatched;
        return;
    }

    isPressWanted = isPressWanted || input.isActionPressed;

    if (mechanism.state() == SpanState::Untouched)
    {
        current = BridgePhase::Registering;

        auto registration = registrationOf(*held);
        auto isPushing = push == Push::Inward && registration.fits;
        pushedFor = isPushing ? pushedFor + seconds : 0.f;

        if ((isPressWanted || pushedFor >= pushSeconds)
            && mechanism.beginPress(registration))
            current = BridgePhase::Pressing;

        return;
    }

    mechanism.update(seconds);

    if (mechanism.state() == SpanState::Folding)
    {
        held = target;
        justPressed = true;
        current = BridgePhase::Folding;
    }
}

void BridgePuzzle::letGo()
{
    mechanism.retreat();
    held.reset();
    isPressWanted = false;
    pushedFor = 0.f;
}

void BridgePuzzle::drawIn(float seconds)
{
    auto offset = held->position - target.position;
    auto away = length(offset);

    if (away > 0.f)
        held->position =
            target.position
            + offset * (shrunk(away, slowestDraw, fastestDraw, seconds) / away);

    auto turn = headingBetween(target.heading, held->heading);
    auto left = shrunk(std::abs(turn), slowestTurn, fastestTurn, seconds);
    held->heading = target.heading + std::copysign(left, turn);
}

void BridgePuzzle::closeNotch(const std::optional<PanelContact>& contact,
                              float seconds)
{
    auto wanted = 0.f;

    if (mechanism.isImpressed() || current == BridgePhase::Folding)
        wanted = 1.f;
    else if (contact)
    {
        auto closeness = registrationOf(*contact).closeness;
        auto press = mechanism.press();
        wanted = contact->face == SheetFace::Front
                     ? closeness
                     : closeness * (restingClosed + (1.f - restingClosed) * press);
    }

    // Letting go of a press reopens it without a jump.
    auto most = closingPerSecond * seconds;
    closed += std::clamp(wanted - closed, -most, most);
}

BridgePuzzle::Push BridgePuzzle::pushOf(const Vec3& wish) const
{
    // Both faces lie in one plane and share the way in.
    auto way = frameOf(target);
    auto flat = wish - way.up * dot(wish, way.up);
    auto strength = length(flat);

    if (strength < smallestWish)
        return Push::None;

    return dot(flat, way.forward) >= pushCosine * strength ? Push::Inward
                                                           : Push::Away;
}

bool BridgePuzzle::isWithinDraw(const PanelContact& contact) const
{
    return std::abs(headingBetween(contact.heading, target.heading)) <= drawHeading;
}

SpanRegistration BridgePuzzle::registrationOf(const PanelContact& contact) const
{
    return panel->registration(contact.face, contact.position, contact.heading);
}

bool BridgePuzzle::isCarrying() const
{
    return held
           && (current == BridgePhase::Folding || current == BridgePhase::Built);
}

Frame BridgePuzzle::frameOf(const PanelContact& contact) const
{
    auto frame =
        panel->frameAt(contact.face, contact.position.x, contact.position.y, fold());
    return frame.turnedAbout(frame.up, contact.heading);
}

Frame BridgePuzzle::carriedFrame() const
{
    return frameOf(held.value_or(target));
}

void BridgePuzzle::finishPeeling()
{
    if (isReadyToPeel())
        held.reset();
}

BridgeSave BridgePuzzle::save() const
{
    return {current == BridgePhase::Folding || current == BridgePhase::Built};
}

void BridgePuzzle::restore(const BridgeSave& saved)
{
    letGo();
    isLeftAlone = false;
    justPressed = false;

    auto state = saved.isBuilt ? SpanState::Built : SpanState::Untouched;
    mechanism.restore({state, saved.isBuilt ? 1.f : 0.f});
    current = saved.isBuilt ? BridgePhase::Built : BridgePhase::Idle;
    closed = saved.isBuilt ? 1.f : 0.f;
}
} // namespace MissingFigure
