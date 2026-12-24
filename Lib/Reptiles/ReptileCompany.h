#pragma once

#include "BodyBeads.h"
#include "ReptileCircuit.h"

#include <World/WorldSound.h>

namespace MissingFigure
{
// One animal on the round: where it is, where it is going, and its feet.
struct Reptile
{
    bool isFlat() const { return flatAt >= 0; }

    double distance = 0.0;
    CircuitErrand errand;
    LizardGait gait;

    // The station whose tile it is, while it lies in the page as a drawing.
    int flatAt = -1;

    // Where it last lay, or -1. It goes to another when its gray has one.
    int lastStation = -1;

    // Goes back to a tile of the same gray.
    TileGray gray = TileGray::Middle;

    // Units a second on the level.
    float pace = 0.4f;

    // Negative while it backs up.
    float speed = 0.f;

    // Seconds.
    float stillToRest = 0.f;

    // Since it lay down on the summit; negative before the first time.
    float sinceSummit = -1.f;

    // Has passed the summit since it left the page, so it may go back in.
    bool hasMadeRound = false;
};

// All the animals of the print, each at its own pace. None passes another that is
// out of the page: it waits.
class ReptileCompany
{
public:
    explicit ReptileCompany(const ReptileCircuit& circuitToUse);

    // Moves on in ticks of its own, so any step gives the same.
    void step(float seconds);

    const Vector<Reptile>& animals() const { return reptiles; }
    const ReptileCircuit& route() const { return circuit; }

    // The animal in the station's tile as a drawing, or -1 when the tile is empty.
    int animalFlatAt(int station) const;

    // Someone else on the desk, for whom the animals wait as for each other; null
    // when there is nobody out of the page. Asked for again at every step.
    void setVisitor(const BodyBeads* beads);

    // Has this animal hurry by the visitor, who steps aside for it; -1 for none. Once
    // they are out of the way they are passed closer.
    void setLetBy(int index, bool isOutOfTheWay)
    {
        letBy = index;
        goesCloser = isOutOfTheWay;
    }

    // Has this animal back along the round until it is asked no more, and those close
    // behind it too; -1 for none. It stops where it would be back in the page.
    void setGivingWay(int index) { givingWay = index; }

    // The station whose tile the visitor has taken, or -1.
    void setVisitorStation(int station) { visitorStation = station; }

    // Whether the tile is empty and no animal is on its way in or out.
    bool isOpen(int station) const;

    // Of an animal that is not flat.
    BodyBeads beadsOf(int index) const;

    // As the surface answers: in desk space. Oldest first.
    Vector<WorldSound> takeSounds();

    static constexpr auto secondsPerTick = 1.0 / 60.0;

    // From one body's middle to the next, a little over an animal's length.
    static constexpr auto closest = 3.3;

    // The same while they back up, when they bunch: about as the print has them.
    static constexpr auto closestBacking = 2.9;

    // One breath, let out once it has lain down.
    static constexpr auto breathAfter = 1.1f;

private:
    void tick();
    void moveOn(int index);
    void lieDown(Reptile& reptile, int station);
    void chooseTile(int index);
    bool canRise(int index) const;

    // The next that is out of the page, or -1, and how far on that is.
    int animalAhead(int index) const;
    double gapAhead(int index) const;

    // While partly in the page it is drawn on its way to the middle of the tile.
    double drawnAhead(double distance, const CircuitErrand& errand) const;

    // How far it can go before it has to wait.
    double roomAhead(int index) const;

    // The same, before the visitor.
    double roomToVisitor(int index) const;

    // Whether it goes back, for the visitor or for one ahead that does.
    bool isBacking(int index) const;

    // How far it can go back: neither into the page nor into whoever is behind.
    double roomBehind(int index) const;
    BodyBeads beadsAt(double distance, const CircuitErrand& errand) const;
    void addFootsteps(const Reptile& reptile);

    const ReptileCircuit& circuit;
    BodyBeads visitor;
    bool hasVisitor = false;
    int letBy = -1;
    bool goesCloser = false;
    int visitorStation = -1;
    int givingWay = -1;
    Vector<Reptile> reptiles;
    Vector<WorldSound> sounds;
    double owed = 0.0;
    int footstepCount = 0;
};
} // namespace MissingFigure
