# The Plumb House: opening-scene composition study

**What this is.** An original design for the game's opening place. It is *not* a measurement or
reconstruction of M. C. Escher's "Relativity": that print was not downloaded, traced or measured for
this document, and nothing below should be described as matching it. It serves the same gameplay needs
(three gravities, shared stairs, three exits, a reversible walk into a book) with its own layout,
people, props and name.

**Status of the numbers.** Every 2D coordinate is a computed projection of the 3D block-out in
section 4 through the camera in section 2, checked with a ray cast of the boxes at 320x180.
Nothing has been checked in the engine yet.

## 1. Idea

An open corner of a tall house, seen from outside it. The floor and two walls meet at one point, and
each of the three surfaces is somebody's ground. In mid-air hangs **the Knot**: one bronze ring with
three plumb lines, each falling a different way. It teaches the rule of the place at a glance.

- **Y people** (down = -y, the player's group): a paved quay round a sunken basin with a ferry punt.
- **X people** (down = -x): a print shop on the left wall, with bench, press and a tall bookcase.
- **Z people** (down = -z): a roof terrace on the back wall, with two chimneys and a bell frame.

Each edge between two surfaces is filled by one broad 45-degree flight. One group's tread is the
other group's riser, so every flight is walked by two groups.

## 2. Frame, coordinates and camera

- Right-handed, metres, y up. x runs right along the back wall, z runs out along the left wall.
  The corner of the house is the origin; the interior is the positive octant, 14 m a side.
- Frame 16:9. Screen coordinates are 0..1, origin top left.
- Camera position `(17.5, 12.5, 19.0)`, target `(4.8, 4.75, 4.6)`, vertical FOV **47**, roll 0.
  Pitch -22.0, yaw 41.4 left of -z.
- Vanishing points: x axis `(-0.291, 0.036)`, y axis `(0.5, 3.349)`, z axis `(1.115, 0.036)`.
- Other aspect ratios: hold the vertical FOV; the side margins are plain paper and can be cropped.

## 3. Composition

- A pale floor, a mid-grey left wall and a dark back wall form a three-part field meeting at
  `(0.487, 0.577)`. About a quarter of the frame is bare paper at the sides.
- The Knot sits at `(0.498, 0.481)`, almost dead centre, with its three lines making a wide Y.
- Two flights splay outward low on the left and right; the third is compact and high in the centre.
- The basin is the largest dark shape near the bottom, so the ferry reads as a pale lozenge on it.
- The player stands lower left of centre, beside the basin and in front of flight A.

## 4. Block-out (axis-aligned boxes)

Ranges are `x | y | z`. Tone is the material's base luminance, 0 black to 1 paper.

### Shell

| Piece | Range | Tone |
|---|---|---|
| Floor, less basin | 0..14 / -0.6..0 / 0..14 | .62 |
| Basin opening | 6.5..11.5 / down to -1.2 / 5..9 | |
| Water surface | top at y = -0.5 | .12 |
| Left wall | -0.6..0 / 0..14 / 0..14 | .50 |
| Back wall | 0..14 / 0..14 / -0.6..0 | .36 |

### Flights (riser = going = 0.30, width 2.4, solid beneath)

| Flight | Edge filled | Extent | Steps | Step i is the box | Users |
|---|---|---|---|---|---|
| A | floor / left wall | z 8..10.4, reach 3.6 | 12 | x 0..3.6-0.3i, y 0.3i..0.3i+0.3 | Y climbs toward -x; X climbs toward -y |
| B | floor / back wall | x 9..11.4, reach 4.2 | 14 | z 0..4.2-0.3i, y 0.3i..0.3i+0.3 | Y climbs toward -z; Z climbs toward -y |
| C | left / back wall | y 7.2..9.6, reach 3.0 | 10 | x 0..3.0-0.3i, z 0.3i..0.3i+0.3 | X climbs toward -z; Z climbs toward -x |

i counts from 0. Tone A .80, B .74, C .70. Rails: bronze rod, radius 0.025, 0.95 above the tread
line, on the outer side only (A at z = 10.4, B at x = 11.4, C at y = 9.6), broken where a gallery joins.
A flight shared by two groups needs one rail per group, on the two different "above" sides. The rails
were not in the ray cast; check them in engine.

### Galleries and doors

| Piece | Range | Leads to |
|---|---|---|
| Gallery A | 0..1.5 / 3.3..3.6 / 10.4..13.6 | off the side of flight A's top, for Y |
| Door A | on x = 0, y 3.6..5.8, z 11.6..12.8 | shop interior |
| Gallery B | 11.4..14 / 3.9..4.2 / 0..1.5 | off the side of flight B's top, for Y |
| Door B | on z = 0, x 12.2..13.4, y 4.2..6.4 | roof stair |
| Gallery C | 2.7..3.0 / 9.6..12 / 0..1.5 | off flight C's top, for X (stands on x = 3.0) |
| Door C | on z = 0, x 3.0..5.2, y 10.2..11.4 | loft; upright for X |
| Mill gate | on x = 0, y 0..2.6, z 4.6..6.2 | the mill; upright for Y |

Door reveals are .04-.05, the darkest architecture. Cut real openings at least 0.6 deep.

### Props

| Prop | Range | Up | Tone |
|---|---|---|---|
| Print bench top | 0.8..0.95 / 4.6..6.6 / 4.2..5.2 (add legs to x = 0) | +x | .78 |
| Press | 0..1.7 / 5.0..6.2 / 1.9..3.0 | +x | .22 |
| Bookcase | 0..2.2 / 8.6..10.8 / 4.0..4.6 | +x | .30 |
| Chimney 1 | 5.0..5.8 / 9.2..10.0 / 0..1.8 | +z | .55 |
| Chimney 2 | 6.4..7.0 / 9.4..10.0 / 0..1.3 | +z | .55 |
| Bell posts | x 5.2..5.4 and 7.0..7.2 / 4.4..4.6 / 0..2.4 | +z | .20 |
| Bell beam | 5.2..7.2 / 4.4..4.6 / 2.4..2.6 | +z | .20 |
| Bell | 5.9..6.5 / 4.2..4.8 / 1.6..2.3 | +z | .15 |
| Ferry punt | 7.2..9.4 / -0.5..-0.15 / 6.2..7.2 | +y | .70 |
| Crate | 12.3..13.2 / 0..0.9 / 2.4..3.3 | +y | .45 |
| Knot ring | centre (5.6, 5.6, 5.6), 0.4 across | | .10 |
| Plumb lines | from the ring to 1.6 on each axis, 0.04 thick | | .10 |
| Bobs | 1.1..1.6 along each line, 0.3 across | | .10 |

Close off the backs of both walls and put rooms behind the doors, so an orbit finds solid building.

## 5. People: 12, including the player

1.75 m tall, long belted coats, short capes and broad flat-brimmed hats that hide the face. Same
silhouette family for everyone; the player differs only by an empty satchel. Tone .25 overall, with a
paper-pale hat brim so they separate from the back wall. "Foot" is the 3D contact point.

| # | Person | Up | Foot 3D | Foot 2D | Head 2D | Doing |
|---|---|---|---|---|---|---|
| P | Player | +y | 6.0, 0, 10.6 | .387 .918 | .383 .824 | standing, facing the Knot |
| 1 | Ferryman | +y | 8.0, -0.15, 6.7 | .534 .856 | .535 .768 | poling the punt, facing -x |
| 2 | Porter | +y | 2.25, 1.5, 9.8 | .326 .722 | .320 .633 | climbing A with a rolled chart |
| 3 | Gate keeper | +y | 1.0, 0, 5.4 | .410 .675 | .407 .601 | holding a key ring, facing +x |
| 4 | Gallery reader | +y | 0.9, 3.6, 12.2 | .218 .641 | .208 .540 | reading while walking toward -z |
| 5 | Printer | +x | 0, 7.0, 4.7 | .396 .336 | .430 .351 | inking at the bench end, facing -y |
| 6 | Paper carrier | +x | 0.9, 2.85, 8.4 | .334 .601 | .367 .631 | climbing A with a ream |
| 7 | Bookcase tender | +x | 0, 9.7, 5.2 | .379 .198 | .414 .207 | reaching for a volume, facing -z |
| 8 | Bell ringer | +z | 6.2, 3.6, 0 | .613 .506 | .585 .532 | hand on the bell rope, facing +y |
| 9 | Sweep | +z | 6.1, 8.6, 0 | .620 .259 | .590 .272 | brush on shoulder, facing the chimneys |
| 10 | Stair walker | +z | 10.2, 2.25, 2.1 | .684 .669 | .656 .710 | descending B toward +y |
| 11 | Lamp bearer | +z | 1.35, 8.4, 1.8 | .480 .253 | .445 .265 | climbing C, lit lantern |

Five Y, three X and four Z. Porter (2) and paper carrier (6) share flight A in different gravities:
that pairing is the clearest demonstration of the rule, so keep both visible at the opening instant.

## 6. Landmark projections (acceptance targets)

| Landmark | 3D | 2D |
|---|---|---|
| House corner | 0, 0, 0 | .487 .577 |
| Floor far right | 14, 0, 0 | .821 .809 |
| Floor near left | 0, 0, 14 | .164 .856 |
| Wall edge at top | 0, 14, 0 | .485 -.044 (out of frame) |
| A foot | 3.6, 0, 8 and 10.4 | .402 .779; .340 .844 |
| A top | 0, 3.6, 8 and 10.4 | .326 .544; .260 .586 |
| B foot | 9 and 11.4, 0, 4.2 | .609 .804; .680 .864 |
| B top | 9 and 11.4, 4.2, 0 | .686 .514; .758 .549 |
| C on back wall | 3, 7.2 and 9.6, 0 | .545 .309; .547 .191 |
| C on left wall | 0, 7.2 and 9.6, 3 | .431 .311; .428 .193 (second hidden by bookcase) |
| Basin back corners | 6.5 and 11.5, 0, 5 | .531 .768 (hidden by ferryman); .670 .892 |
| Basin front corners | 6.5 and 11.5, 0, 9 | .442 .879; .589 1.048 (out of frame) |
| Knot | 5.6, 5.6, 5.6 | .498 .481 |
| Bobs: y, x, z | tips at 1.1 | .498 .713; .399 .425; .584 .419 |
| Mill gate | 0, 0, 6.2 and 0, 2.6, 4.6 | .376 .673; .405 .538 |
| Door A corner | 0, 5.8, 11.6 | .210 .488 |
| Door B corner | 12.2, 6.4, 0 | .796 .439 |
| Door C corner | 5.2, 11.4, 0 | .602 .100 |
| Press corner | 1.7, 6.2, 3.0 | .465 .373 |
| Bookcase corner | 2.2, 10.8, 4.6 | .437 .141 |
| Chimney 1 corner | 5.8, 10, 1.8 | .584 .190 |
| Bell corner | 6.5, 4.8, 2.3 | .585 .485 |
| Crate corner | 13.2, 0.9, 3.3 | .759 .840 |

Engine test: project these points with the live camera; each should land within 0.002.

## 7. Tone

Mean luminance of the box render, 16 columns by 9 rows, top row first. Flat shading: base tone times
1.0 on +y faces, .80 on +x faces, .62 on +z faces; background .97. No cast shadows or hatching, so
treat it as a target for large masses only.

```
.82 .40 .40 .40 .40 .40 .40 .36 .28 .21 .22 .22 .22 .22 .42 .97
.95 .41 .40 .40 .40 .40 .26 .39 .37 .23 .25 .22 .22 .22 .59 .97
.97 .53 .40 .40 .40 .40 .34 .40 .38 .23 .22 .22 .22 .22 .76 .97
.97 .67 .40 .40 .40 .40 .39 .26 .22 .22 .22 .22 .22 .23 .92 .97
.97 .81 .35 .32 .40 .41 .40 .35 .21 .20 .24 .30 .16 .29 .97 .97
.97 .94 .40 .38 .61 .42 .23 .51 .43 .28 .37 .55 .40 .61 .97 .97
.97 .97 .54 .42 .50 .60 .62 .59 .59 .62 .48 .55 .24 .69 .97 .97
.97 .97 .70 .56 .61 .61 .52 .50 .36 .42 .56 .54 .56 .91 .97 .97
.97 .97 .95 .66 .62 .62 .56 .52 .26 .16 .48 .62 .80 .97 .97 .97
```

- Dark shapes: back wall, basin water, door B, door A, mill gate.
- Light shapes: left and right paper margins, quay floor, flight A treads, flight B treads.

## 8. Marks and colour

Proposed look: a two-ink print on warm paper. Paper `#F1E9DA`, main ink deep blue-green `#17343A`,
and a sparing second ink, rust `#B4532A`, for the Knot, the bell and the lantern only.
Spacings are for a 1080-pixel-high frame and are starting guesses to tune by eye.

| Surface | Mark | Spacing |
|---|---|---|
| Quay floor | long strokes along x, broken at slab joints | 9-11 px |
| Left wall | strokes along y, lightly wavering, like planed board | 6-7 px |
| Back wall | cross-hatch at 45 degrees plus strokes along x, like slate | 4-5 px |
| Treads / risers | treads nearly bare; risers with strokes along the width | 12 / 5 px |
| Water | horizontal lines that part around the punt | 3-4 px |
| Coats | short strokes following the folds | 4 px |
| Paper, books | fine parallel lines along the leaves | 2-3 px |
| Openings | solid ink, with a hatched edge about 0.2 m wide | |

Anchor hatching to surfaces, not the screen, so it stays put as the camera moves.

## 9. Play hooks

1. **Ferry:** down to the basin edge and onto the punt with the ferryman.
2. **Mill gate:** past the gate keeper, straight to the mill.
3. **Reader:** up flight A, along gallery A after person 4, through door A into the shop.

**Changing gravity.** Replace the last 2.4 m of the wall beyond gallery A's door with a quarter-round
cove, radius 2.4, on which down turns smoothly from -y to -x. Nobody else's gravity changes.

**Into the book.** From the shop the player reaches the bookcase. The shelf edge and the leaves of a
half-pulled volume line up with the 0.30 steps of flight C behind it. Walking alongside, step pitch
shrinks from 0.30 to page thickness and the case upright rounds into a spine. Drive it from distance
walked, so it reverses at any point.

## 10. Known gaps

- People were tested as 0.5 m square columns. Poses, hats and carried items are untested.
- Rails, bench legs, the cove and rooms behind doors are described but not modelled or ray cast.
- X and Z people span only .054-.067 of frame height-equivalents against .074-.103 for Y people. If
  they read too small, enlarge the props near them or move the camera in; do not scale the people.
- The camera is outside the 14 m shell. The follow camera needs its own path in from this view.
