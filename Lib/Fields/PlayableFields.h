#pragma once

#include "FieldsCrossing.h"
#include "FieldsFlight.h"
#include "FieldsFlocks.h"
#include "Tributary.h"

namespace MissingFigure
{
// The fields on foot and from the air, from one of the named spots of FieldsGround.
// Its moving parts are the flocks, for PlayableFields to move.
PlayableSetup fieldsPlayableSetup(const Frame& start, bool hasStream = false);

class PlayableFields : public PlayablePlace
{
public:
    // From fieldsPlayableSetup(). Walks the tour by itself while no key is held.
    explicit PlayableFields(PlayableSetup setupToUse,
                            const Vector<RouteStop>& tour = {});

    void step(const PlayerInput& input, float seconds) override;
    Vector<int> bendMeshes(float blend) override;

    // Reaches the sky.
    CameraView cameraView(float blend) const override;
    SceneLight light() const override;

    // The rivers, from their banks.
    Ambience ambience() const override;

    // The two joined flights, and the sky they enclose.
    const FieldsCrossing& crossing() const { return joinedFlights; }
    std::optional<EnclosedSky> takeEnclosedSky()
    {
        return joinedFlights.takeEnclosedSky();
    }

    // What that sky becomes, by itself as soon as it is enclosed.
    const Tributary& tributary() const { return stream; }
    void beginStream(const EnclosedSky& sky) { stream.begin(sky); }

    // Of what is walked on now.
    FieldsStream groundStream() const { return ground; }

private:
    void stepStream(float seconds);

    struct Moment
    {
        float seconds = 0.f;
        Vector<float> shares;
    };

    Vector<float> sharesNow() const;

    GuidedWalk walk;
    Vector<MeshData> flocks;

    // Its parts are after the flocks', and the stream's the last of the setup's.
    FieldsCrossing joinedFlights;
    Vector<MeshData> crossingMeshes;
    Tributary stream;
    Vector<MeshData> streamMeshes;
    FieldsStream ground = FieldsStream::None;
    Moment before;
    Moment now;
};

// Starting on the day dike.
OwningPointer<Place> makePlayableFields();

// From the arrival point round by both dikes and the ridge.
OwningPointer<Place> makeFieldsWalk();

// From the ridge, through fieldsFlights().
OwningPointer<Place> makeFieldsFlight();

// From the ridge, through fieldsCrossingFlight().
OwningPointer<Place> makeFieldsCrossing();

// With the stream already there, from the ridge.
OwningPointer<Place> makeFieldsStream();

// The same, walked along and over it from the mill gate.
OwningPointer<Place> makeFieldsStreamWalk();

// Watched from the ridge, or from over the front fields, as it comes down out of a sky
// like that of fieldsCrossingFlight().
OwningPointer<Place> makeFieldsStreamChange(bool isFromTheAir);
} // namespace MissingFigure
