# The Missing Figure

A third-person 3D walk through a book of prints: C++20 on
[eacp](https://github.com/eyalamirmusic/eacp). The design is
`The-Missing-Figure-EACP.md` (over 50 KB: read the section you need).

## Build, test, run

Never build on the MacBook. Edit here, then sync and build on `studio`:

```sh
rsync -rlpc --exclude .git --exclude '/build*' --exclude captures \
    ~/Code/MissingFigure/ studio:Code/MissingFigure/

ssh studio 'cd ~/Code/MissingFigure &&
    cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo > build/configure.log 2>&1 &&
    cmake --build build > build/build.log 2>&1; grep -E "error:|warning:" build/build.log; tail -n 3 build/build.log'

ssh studio 'cd ~/Code/MissingFigure && ctest --test-dir build --output-on-failure | tail -n 20'
```

Use `-rlpc`, not `-a`: `-a` keeps the original edit time, so a file edited before the
last build but synced after it looks old to ninja and is silently not recompiled.

rsync does not delete: remove a renamed or deleted file on `studio` by hand, or the
source globs still find it. Do not add `--delete` while other agents are syncing.

Look at a change with a capture, which needs no window and works over ssh:

```sh
ssh studio 'cd ~/Code/MissingFigure &&
    build/Apps/Capture/Capture --view stair --size 1280x720 --out captures/stair.png'
scp studio:Code/MissingFigure/captures/stair.png <temp dir>
```

`Capture` options:

- `--list` names the views; `--view <name>` picks one.
- `--time <seconds>` simulates first.
- `--pass <name>` shows one stage of the picture: `final`, `value`, `normals`, `marks`,
  `edges`, `ids` or `depth`.
- `--game <walk>` pictures the game walking by itself (`court-to-canal`,
  `court-to-desk`, `desk-to-court`, `fields-flight`, `canal-to-fields`,
  `fields-to-canal`) at `--time`, and prints when it changes place.
- `--map` pictures the map.
- `--times 30,31.5,32` with `--game` takes several pictures in one walk, written as
  `<out>-000.png`, `-001.png` and so on.
- `--frames <count>` also times that many frames on the GPU and prints each pass.

The app is `build/Apps/MissingFigure/MissingFigure.app`. Run
`Contents/MacOS/MissingFigure` inside it for its options:

- With no `--view` it is the game, saved in the app data folder. Try it with
  `--save <temporary path>` or `--no-save`; `--new-game` ignores what was saved.
- `--view <name>` opens a view, `--list` names them.
- `--volume <0 to 1>`, `--mute`; `--log-audio` logs the sound every second.
- `--walk` walks forward without a key.

`ctest -R <pattern>` matches a test's group, not its executable: `Desk`, not
`FigureDesk`, for `Tests/Desk`.

## Rules

- Leave work staged; commit or push only when asked.
- Style: `.clang-format` (eacp's), Allman braces, 85 columns, `auto` for locals but not
  return types, long names, few comments. Containers are eacp's (`Vector`, `Array`,
  `Span`, `OwningPointer`), never `<mutex>` in a header.
- Tests are NanoTest cases named `Group/whatItChecks`. Their files may be built as one
  unit: put helpers in a namespace of the file's own.
- `Lib/Core` and `Lib/World` never include GPU or window headers. `Lib/Render` never
  includes `Lib/World`.
- `MissingFigure::Frame` is a placement; eacp's drawing frame is `eacp::GPU::Frame`.
- Dependencies are pinned commits in `CMake/Find*.cmake`; eacp is found first.

## Layout

Each directory has its own `CMakeLists.txt` that globs its sources, so adding a file
needs no CMake edit. A new `Lib/<Name>/` or `Tests/<Name>/` with a `CMakeLists.txt` is
picked up too. Headers are included as `<Core/Frame.h>`.

- `Lib/Core` (`figure-core`): `Frame`, `CameraView`, `MeshData`, `MeshShapes`.
- `Lib/World` (`figure-world`): the simulation. A print is a `Place`, opened by a
  `NamedView`; `OrbitCamera`, `FixedTimestep`, and the bring-up `StairStudy`.
- `Lib/Traversal` (`figure-traversal`): walking on surfaces of any up. `Walker` on a
  `SurfaceNetwork`; `FollowFrame` is what the camera hangs from
  (`OrbitCamera::setBase`).
- `Lib/Desk` (`figure-desk`): the desk of *Reptiles*, view `reptiles`.
- `Lib/DeskPlace`: that desk to walk on, joined to the book stair (`Lib/BookPassage`).
  Its ground is `Lib/Reptiles/DeskGround.h`. Views `desk`, `desk-walk`.
- `Lib/BridgePuzzle`: the rules and ground of the canal's folding panel. `CanalPuzzle` in
  `Lib/Canal` plays it. View `canal-puzzle-walk`.
- `Lib/Forms`: the body between person and lizard; `PlayableSetup::playerForms` turns it on.
- `Lib/Places` (`figure-places`): every view `Capture` and the app can open. Add a place
  by adding its name to the list in its `CMakeLists.txt`. The place libraries depend on
  `figure-world`, never on this.
- `Lib/Figures`, `Lib/Lizard`, `Lib/Span`: the people, the lizards and the folding
  stair, as meshes and motion on `figure-core` alone.
- `Lib/Play` (`figure-play`): a place to walk about in. Fill in a `PlayableSetup` and
  open a `PlayablePlace`; `PlayPlace.cpp` is the example, views `play-study` and
  `play-study-walk` (which walks by itself, for `--time` captures).
  `PlayableSetup::wings` lets the player fly; views `play-flight`, `play-flight-walk`.
- `Lib/Flight` (`figure-flight`): flying as a bird, `Flight` in an `Airspace`, landing
  on a `SurfaceNetwork`; hand over with `Walker::placeNear(flight.frame())`.
- `Lib/BirdForm` (`figure-bird-form`): the bird, `BirdModel` and `birdPoseAt`, on core
  alone. View `bird-study`.
- `Lib/BirdChange` (`figure-bird-change`): the body between person and bird. View
  `bird-change`.
- `Lib/Fields` (`figure-fields`): *Day and Night*; numbers in `FieldsLayout.h`, ground
  and named spots in `FieldsGround.h`. Views `fields`, `fields-play`, `fields-walk`,
  `fields-tiles`. `FieldsCrossing` (the two joined flights), `Tributary` (the stream)
  and `FieldsArrival` (barn door, only in the game); views `fields-fly`,
  `fields-crossing`, `fields-stream`.
- `Lib/Render` (`figure-render`): `SceneRenderer` turns meshes, instances and a
  `CameraView` into a picture and owns all its passes; `SceneView` is the `GPUView`.
- `Lib/Audio`: sound.
- `Lib/Game` (`figure-game`): `GameSession`, the places as one game with its map and
  save. A `GameScene` is a place without its player, who is one `PlayablePlace` for the
  whole game; places are exchanged inside a `Vestibule`, joined by `placeCrossings()`.
  The fields are joined here too; a `GameScene` with `playerWings()` can be flown in.
- `Apps/MissingFigure`: the window, input and frame loop. `Apps/Capture`: PNGs.

Conventions: right-handed, +y up in a default frame, -z forward, metres and radians;
triangles counter-clockwise from outside, back faces culled; clip depth 0 to 1.

## Docs

Read `docs/studies/<print>.md` when building or judging that print.
