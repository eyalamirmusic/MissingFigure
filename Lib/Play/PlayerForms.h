#pragma once

#include <Lizard/LizardModel.h>
#include <Traversal/Walker.h>

#include <functional>
#include <optional>

namespace MissingFigure
{
// A value from 0 to 1, without steps, for a place on the ground in the world.
using GroundField = std::function<float(const Vec3& ground)>;

// 0 up to the plane through `from`, 1 from the one through `to` on, and evenly
// between. People keep their feet best over four metres or more.
GroundField risingBetween(const Vec3& from, const Vec3& to);

// Where PlayablePlace::landPlayer() puts the player down, and the ground there. Known
// beforehand, since a body takes too long to make on the way.
struct PlayerLanding
{
    SurfaceNetwork network;
    WalkerPose pose;

    // As PlayerForms::lizardScale, of whoever lands. Without it, that one.
    std::optional<float> lizardScale;

    // Of walking, to turn into what the ground there has the player be. Without it,
    // as many as anywhere else: ChangingPlayer::metresToChange.
    std::optional<float> metresToChange;
};

// Something else has the player, whose own walking comes to rest meanwhile.
struct PlayerHold
{
    // Under the body, facing as it does.
    Frame frame;

    // For a lizard on ground that is not flat there: where the point this far to the
    // right and ahead of the body lies, at any blend of the coming step.
    std::function<Frame(const Vec2& beside, float blend)> surface;
};

// For a player who is not a person throughout.
struct PlayerForms
{
    // How far the player is a lizard where they stand: 0 a person, 1 a lizard. It is
    // the ground's and has no clock, so walking back undoes it.
    GroundField change;

    // The same everywhere, when there is no `change`.
    float form = 1.f;

    // How far the lizard is a flat drawing in ink. Solid without it.
    GroundField flatness;

    // Darker than any of a page's grays. The objectId is the player look's.
    LizardLook lizard {.pageTone = 0.3f, .hasForkMark = true};

    // Metres a unit of the lizard library: this one is a metre long.
    static constexpr float usualLizardScale = 0.32f;
    float lizardScale = usualLizardScale;

    // Any others that PlayablePlace::setLizardScale() will ask for, made ready ahead.
    Vector<float> otherLizardScales;

    // Only for a place that carries the player off and lands them as a lizard. Takes
    // as long to make as the player does.
    std::optional<PlayerLanding> landing;
};
} // namespace MissingFigure
