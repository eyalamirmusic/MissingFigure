#include "SceneParts.h"

namespace MissingFigure
{
namespace
{
// The faces the opening view shows; there are no others in it.
const auto leftward = Vec3 {-1.f, 0.f, 0.f};
const auto downward = Vec3 {0.f, -1.f, 0.f};
const auto outward = Vec3 {0.f, 0.f, 1.f};
const auto every = Vec3 {};
} // namespace

// The ratios of the print's mean tone on a face to ours under courtLight(), rounded.
const Vector<ToneChange>& toneChanges()
{
    static const auto changes = Vector<ToneChange> {
        {"back wall", outward, 0.87f},
        {"back wall", downward, 1.9f},
        {"mill door stones", every, 0.9f},
        {"mill door", every, 0.65f},
        {"barred room", every, 1.75f},
        {"left landing", outward, 0.8f},
        {"left landing", downward, 2.4f},
        {"left flight", leftward, 0.75f},
        {"left flight", outward, 1.06f},
        {"left flight", downward, 1.7f},
        {"corner landing", leftward, 0.88f},
        {"middle flight", outward, 0.75f},
        {"near flight", leftward, 0.45f},
        {"near flight", outward, 1.f},
        {"reader's floor", downward, 2.8f},
        {"reader's floor", leftward, 1.4f},
        {"reader's stair", every, 0.8f},
        {"reader's ledge", outward, 0.8f},
        {"reader's ledge", downward, 1.6f},
        {"reader's seat", every, 0.75f},

        {"ceiling", downward, 1.3f},
        {"box", leftward, 1.35f},
        {"box", outward, 1.3f},
        {"box", downward, 6.5f},
        {"top flight", leftward, 0.86f},
        {"top flight", downward, 2.2f},

        {"right flight", leftward, 0.8f},
        {"right flight", outward, 0.85f},
        {"right flight", downward, 2.5f},
        {"curved ribs", every, 1.35f},
        {"dark wall", outward, 1.05f},
        {"upper wall", leftward, 0.7f},
        {"upper landing", leftward, 1.08f},
        {"upper landing", downward, 1.5f},
        {"tower", leftward, 1.05f},
        {"tower", outward, 0.8f},
        {"cornice", leftward, 0.9f},
        {"balcony", leftward, 0.75f},
        {"garden wall", leftward, 1.3f},
        {"garden wall foot", every, 0.52f},
        {"recess stair", leftward, 0.5f},

        {"terrace door", every, 0.75f},
        {"terrace door surround", every, 0.6f},

        // Iron drawn as pale bars with a dark edge.
        {"left rail", every, 2.3f},
        {"left rail, far side", every, 1.7f},
        {"reader's balustrade", every, 2.1f},
        {"box posts", every, 1.7f},
        {"near rail", every, 2.4f},
        {"lower right rail", every, 1.8f},
        {"terrace rail", every, 1.4f},
        {"right rail", every, 2.4f},
        {"right bar", every, 2.6f},
        {"top rail", every, 2.7f},
        {"balcony rail", every, 2.f},
        {"colonnade rail", every, 2.f},

        // Gardens are mostly bare paper.
        {"couple's garden wall", every, 1.8f},
        {"leaner's garden wall", every, 1.3f},
        {"diners' garden wall", every, 1.2f},
        {"diners' garden ground", every, 1.1f},
        {"diners' garden path", every, 1.2f},
        {"diners' platform", every, 1.15f},
        {"dining table", every, 2.f},
        {"chair C3", every, 1.5f},
        {"chair C4", every, 1.5f},
    };

    return changes;
}
} // namespace MissingFigure
