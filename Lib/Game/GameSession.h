#pragma once

#include "GameWorld.h"
#include "JourneyKeeper.h"

#include <Journey/MapCamera.h>
#include <Play/PlayablePlace.h>

#include <memory>

namespace MissingFigure
{
class CanalPuzzle;
class CanalScene;
class CourtOpening;
class FieldsScene;

struct GameOptions
{
    // Nothing is read or written without one.
    std::optional<eacp::FilePath> save;

    // Begins again whatever has been saved; the first save then replaces it.
    bool isNewGame = false;
};

// Where the app keeps the journey.
eacp::FilePath defaultSavePath();

// The whole game as one place. The player is one and the same throughout, and what is
// around them is exchanged where it cannot be seen: in the middle of a vestibule.
class GameSession final : public Place
{
public:
    explicit GameSession(const GameOptions& options = {},
                         const GameWorld& world = bookWorld());

    // The player asks it for their form, so it stays where it is.
    GameSession(const GameSession&) = delete;
    GameSession& operator=(const GameSession&) = delete;

    // Saves.
    ~GameSession() override;

    // Of the scene shown now. Each scene has its own meshes, all there from the start,
    // so that a renderer for each can be made ready ahead.
    const PlaceMeshes& meshes() const override { return meshes(shown); }
    const PlaceMeshes& meshes(int scene) const { return scenes[scene]->meshes(); }
    int sceneCount() const { return scenes.size(); }
    int shownScene() const { return shown; }

    // These do nothing while the world is paused.
    void step(const PlayerInput& input, float seconds) override;
    void look(const Vec2& turnBy) override;
    void scaleDistance(float factor) override;

    CameraView cameraView(float blend) const override;
    Vector<MeshInstance> instances(float blend) const override;
    Vector<int> bendMeshes(float blend) override;
    SceneLight light() const override;
    Frame listener(float blend) const override;
    void setReducedRoll(bool isReduced) override;
    Vector<WorldSound> takeSounds() override;
    Ambience ambience() const override;

    // Once per drawn frame, paused or not: moves the map, and takes its new prints.
    void update(float seconds);

    // Opens the map from the view at `blend`, or turns back wherever it is. `aspect` is
    // the picture's width over its height.
    void toggleMap(float aspect, float blend);
    bool isMapOpen() const { return mapCamera.has_value(); }

    // Draw the map's sheet instead of the scene. It lies in the middle of a world of
    // its own: its layers of ink are too close to be told apart far out in another.
    bool isSheetShown() const;
    const MeshData& mapMesh() const { return keeper.print().mesh; }
    int mapPrintCount() const { return keeper.printCount(); }
    Frame mapSheet() const;

    void setPaused(bool shouldPause) { isHeld = shouldPause; }

    // By the map or by setPaused().
    bool isPaused() const { return isHeld || isMapOpen(); }

    // With the next step: to the last ground that was not a curve.
    void returnToSafePlace() { isReturning = true; }

    // The span's progress, to be remembered; finished, it opens to everyone.
    void recordSpan(const SpanSave& span);

    // False when it should have been saved and could not be.
    bool save();

    const Journey& journey() const { return story; }

    // The scene the player stands in, which is not always the one shown, and the
    // player in its coordinates.
    const GameScene& scene() const { return *scenes[standing]; }
    const PlayablePlace& player() const { return *traveller; }

    // The canal's, or none when its span was there as the game was opened.
    const CanalPuzzle* missingSpan() const;

    // Seconds from the present view to the whole sheet.
    static constexpr float mapSeconds = 1.1f;

private:
    // An active crossing.
    struct Seam
    {
        int sceneAt(Vestibule::End end) const { return scenes[(int) end]; }

        PlaceCrossing crossing;

        // At the near end and the far one.
        Array<int, 2> scenes;
    };

    GameSession(const GameOptions& options,
                const GameWorld& world,
                const LoadedJourney& loaded);

    int sceneNamed(std::string_view name) const;
    int addScene(const GameWorld& world, const std::string& name);
    void openScenes(const GameWorld& world);
    void placePlayer(const WalkerPose& pose, bool isOpening);
    std::optional<PlayerForms> playerForms(const Vec3& start);

    // None in a world without a place to fly in.
    std::optional<PlayerWings> playerWings() const;
    PlayerForm formToSave() const;

    // By a place in the scene stood in.
    float formAt(const Vec3& ground) const;
    float flatnessAt(const Vec3& ground) const;

    // Keeps the player as they are where no ground says what they should be.
    void matchForm();

    // Has the player as large a lizard as the ground here wants.
    void matchLizardScale();

    // All of it that the player moves on.
    GroundChange groundOfScene(int scene) const;

    // Finds which seam a patch is in, and with it the scene stood in.
    void standOn(std::string_view patch);

    // While in a vestibule.
    Vestibule::End endOf(int scene) const;
    int otherScene() const;
    const Frame& passageIn(int scene) const;
    Frame between(int fromScene, int toScene) const;
    GroundChange middleOfSeam() const;

    Vec2 roundPeople(const Vec2& move) const;
    Vec2 pastAnimals(const Vec2& move) const;
    void followCrossing();
    void matchGround();
    bool isInVestibule() const { return seam >= 0; }
    void recordStand();

    // As soon as it leaves, so that a game left during its flight comes back without it.
    void recordBird();

    // What becomes of the sky between the two joined flights, saved as soon as they
    // are done, so that a game left while it comes finds it there.
    void followStream();

    bool isInCanal() const;
    bool isOnPanel() const;

    // Before and after the player's step.
    void stepPuzzle(const PlayerInput& input, float seconds);
    void followPuzzle();

    // Opens the built span to everyone, as soon as that can be done.
    void openSpan();

    // From the coordinates of the scene stood in to those of the one shown.
    Frame toShown() const;

    Journey story;
    JourneyKeeper keeper;

    Vector<OwningPointer<GameScene>> scenes;
    Vector<Seam> seams;

    // Of the scenes, if there.
    CanalScene* canal = nullptr;
    FieldsScene* fields = nullptr;

    // Each scene's; empty for one that has none.
    Vector<GroundField> forms;
    Vector<GroundField> flatnesses;
    float heldForm = 0.f;
    bool isFormGrounds = true;

    OwningPointer<PlayablePlace> traveller;
    std::unique_ptr<CourtOpening> opening;

    int standing = 0;
    int shown = 0;

    // The one whose vestibule the player is in, or -1.
    int seam = -1;

    // Whose ground is walked on; -1 for the middle of the vestibule.
    int groundOf = 0;

    // Where the player's meshes begin in each scene's list, and in whose they are bent.
    Vector<int> playerMeshes;
    int bentIn = -1;

    Vector<WorldSound> sounds;
    bool isSpanWaiting = false;
    bool isStreamWaiting = false;
    bool isReturning = false;
    bool isHeld = false;

    std::optional<MapCamera> mapCamera;
    float mapProgress = 0.f;
    bool isMapClosing = false;
};
} // namespace MissingFigure
