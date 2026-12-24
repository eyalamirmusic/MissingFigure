# Relativity: opening-view composition study

**What this is.** Measurements of the composition of M. C. Escher's lithograph *Relativity* (July 1953), and
a 3D block-out fitted to them. It is an openly acknowledged homage: geometry, figures and shading are to be
built from scratch. No scan, crop or trace belongs in the project. Publishing may need the rights holder's
permission. The signature block at top left (0.01-0.07, 0.01-0.05) is not scenery; leave it out.

**Source.** The museum image (1200 x 1153 px), viewed 2026-12-23, rectified to its printed border and read off a
grid. Reading accuracy is about +/-0.002-0.003. **M** = measured in the image, **F** = fitted, **I** = inferred.

**Units.** 2D: (x, y) in 0..1 of the printed area, origin top left. Errors: in units of picture *height*
(0.001 is about 1 px at 1080p). 3D: `u` = one stair rise; 1 u = 0.29 m makes a 6 u adult 1.74 m.

## 1. Aspect ratio (M)

Printed area 1157 x 1095 px: **1.056 : 1**, +/-0.003.

## 2. Projection (M/F)

Straight edges per axis, fitted independently (rms edge miss 0.001-0.002):

| Axis | Edges | Vanishing point (x, y) | Std. dev. |
|---|---|---|---|
| Player's vertical (y) | 19 | (0.518, -1.17) | 0.007, 0.042 |
| Down for group B | 17 | (1.711, 1.100) | 0.034, 0.020 |
| Down for group C | 23 | (-0.685, 1.146) | 0.063, 0.028 |

- The points form a near-equilateral triangle, sides 2.53-2.64 picture heights: true three-point perspective,
  almost symmetric about the picture centre. The three gravities are visually equal.
- **The player's vertical converges upward.** The camera is below the player's floor and looks **up** 30 deg, so
  the player's floors and tread tops are hidden and their undersides show. Do not start from a high
  isometric camera.
- Pinhole with centred principal point: vertical FOV 50.3 deg +/-1.1 from edges alone; 49.3 with the 3D landmarks.
  A free principal point falls at (0.576, 0.425) +/-0.03 and barely improves the fit. Use centred.
- Visible faces have normals **-y, -x or +z** only. Name every surface by normal before modelling it.

## 3. Stair flights (M)

All flights fit **rise = run** (0.94-1.08 fitted separately). That is what lets one gravity's tread be another's riser.

| Flight | 2D course | Steps visible | Runs in | Used by | Underside | Rails |
|---|---|---|---|---|---|---|
| **L**, left diagonal | upper profile (0.193,0.503) to (0.326,0.747); lower tips (0.205,0.558) to (0.370,0.856) | 8 upper, 11 lower | x-y, width along z | A on top, B beneath | yes: the lower zigzag is B's stair | A: (0.005,0.41) up to (0.107,0.355), (0.21,0.41), down to (0.35,0.66); **balusters curl outward at the foot**; second rail behind. B: (0.155,0.505), (0.145,0.565), (0.29,0.835), (0.35,0.845) |
| **R**, right diagonal | upper (0.506,0.733) to (0.692,0.391); lower tips (0.507,0.776) to (0.700,0.430) | 13 / 13 | y-z, width along x | A on top, C beneath | yes: dark/pale chevrons; treads 9-11 curve down as ribs to (0.70-0.75,0.62) | A: (0.51,0.66) to knee (0.677,0.339) to (0.87,0.225). C: thick bar (0.58,0.76) to (0.80,0.365) |
| **T**, top, near-horizontal | lower zigzag y 0.280-0.288, x 0.36-0.72; upper peaks y 0.167 (x<0.50), 0.222 (x>0.56) | 12-13 | x-z, width along y | **B and C on the same steps**, both moving right: B4 descends, C1 climbs | near-black soffit, y 0.29-0.35 | C: (0.405,0.235) to (0.79,0.232), two thin rails below (y 0.253, 0.264); balusters slant up-right |
| **M**, player's | riser right ends (0.624,0.902), (0.604,0.930), (0.585,0.957), (0.565,0.984) | 4, cropped by frame | x-y, width along z | A | no | (0.32,0.985) up to turn (0.497,0.822) |
| **P**, landing to tree | (0.378,0.779) to (0.471,0.903) | 7 | y-z, width along x | A | no; dark side face | turn (0.497,0.822) to (0.387,0.69) |
| **S**, sack-bearer's | (0.49,0.498) to (0.525,0.66), in a recess | 3-4 | recess in -x wall | B | n/a | none |

A short zigzag at (0.35-0.375, 0.33-0.44) continues T's underside behind the reader (I).

## 4. Platforms, walls, openings, props (M; tone 0 black .. 1 paper)

| Element | Extent | Normal | Tone |
|---|---|---|---|
| Ceiling, left and centre | x 0-0.60, y 0-0.20; right edge (0.43,0.01) to (0.575,0.133) | -y | 0.36 |
| Ceiling, right band | (0.57,0.21), (0.84,0.01), (0.85,0.15), (0.765,0.205) | -y | 0.42 |
| Ceiling opening to B's colonnade | between those; two bays centred (0.51,0.05), (0.57,0.10); three pointed posts along x at (0.527,0.17), (0.583,0.11), (0.667,0.05), another at (0.79,0.02); two rails | | 0.90 |
| Upper B arch (couple) | crown (0.10,0.10), top (0.20,0.015), sill (0.315,0.08) to (0.245,0.155) | -y | 0.86 |
| Lower B arch (leaner) | crown (0.017,0.27), top (0.08,0.178), sill (0.163,0.27) to (0.138,0.365) | +z | 0.87 |
| B rail: four ball-ended posts | balls (0.247,0.17), (0.233,0.225), (0.222,0.28), (0.158,0.34) | posts along x | mid |
| Box beside T | (0.318,0.20), (0.365,0.225), (0.350,0.355), (0.297,0.325); black underside to (0.237,0.383) | +z | 0.46 |
| Centre-left wall | x 0.24-0.484, y 0.31-0.60; brightest near (0.44,0.38) | +z | 0.76 |
| Centre-right wall | x 0.484-0.68, y 0.31-0.66; corner line (0.4845,0.32) to (0.473,0.685) | -x | 0.67 |
| C window with stone arch | (0.483,0.40), (0.56,0.355), crown (0.585,0.37), (0.489,0.44) | in -x | 0.3 |
| Tree arch (A), low sun | dark vault crown (0.36,0.535), foot (0.473,0.66); opening to (0.413,0.68), sill (0.326,0.747) to (0.381,0.762) | in +z | vault 0.2-0.5, sky 0.87 |
| Left vault under A's walk | (0.05,0.497), (0.10,0.468), (0.183,0.55) | in +z | 0.2 |
| Barred window | x 0-0.10, y 0.62-1.0; edge (0.10,0.65) to (0.022,0.99); cross-bars y 0.74, 0.87 | in +z | 0.20-0.45 |
| Low-left B door | arch crown (0.083,0.93), lintel (0.118,0.876) to (0.278,0.90), foot y 0.975-0.993; voussoirs 0.02 wide | in +z | 0.19 |
| Tower | left edge (0.837,0.097) to (0.886,0.284); cornice (0.81,0.085) to (0.915,0.005) | -x | 0.75-0.85 |
| Tower door, balcony | arch x 0.888-0.955, top y 0.062; rail (0.874,0.165) to (0.971,0.10); floor (0.898,0.243) to (0.992,0.187) | in -x | 0.15 |
| Dark door behind A5 | (0.765,0.205), (0.85,0.15), (0.885,0.28) | | 0.15 |
| Great right arch | (0.715,0.425), (0.75,0.385), (0.82,0.345), (0.90,0.33), then straight to (0.985,0.70) | in -x | 0.19-0.25 |
| C garden | (0.795,0.567), (0.91,0.523), (0.975,0.68), (0.985,0.76), (0.965,0.842), (0.83,0.87) | in -x | 0.85 |
| C terrace rail | posts (0.742,0.63) to ball (0.803,0.604); (0.753,0.735) to (0.817,0.713); (0.765,0.84) to (0.836,0.82) | posts along +z | mid on 0.83 |
| Table, two chairs | top (0.875,0.67), (0.93,0.715), (0.95,0.823), (0.89,0.80); chairs (0.82-0.89, 0.65-0.70), (0.81-0.89, 0.71-0.77); bread, plates, glass | | outline |
| Small tree in round bed | bed (0.85,0.60), trunk to (0.90,0.585), crown (0.93,0.60) | | dark on paper |
| C door ajar in dark wall | lintel (0.573,0.824) to (0.708,0.79), sill (0.575,0.893) to (0.71,0.86); pale leaf | in -x | 0.19; wall 0.39 |
| Lower-right rail and planter | post balls (0.71,0.90), (0.785,0.918), (0.855,0.935); pot (0.83-0.90, 0.92-0.97), flowers to (0.955,0.97) | C | dark on 0.81 |

## 5. Figures (M; group from body axis and support)

**16 figures: A 6, B 6, C 4.** Down in the image: A = bottom, B = lower right, C = lower left. All have blank
ovoid heads and hatched, close-fitting clothes.

| # | Head | Feet | Pose, facing, load |
|---|---|---|---|
| **A1 player** | (0.55,0.81) | (0.525,0.987), (0.555,0.957) | from behind, climbing away, leaning forward, right hand by thigh; belted tunic; nothing carried |
| A2 | (0.073,0.325) | hidden, ~(0.045,0.455) | from behind, moving left, left hand on rail |
| A3 | (0.255,0.455) | ~(0.25,0.598) | on L, largely behind the rail; one arm trails up the rail, rear foot on the step above |
| A4 | (0.62,0.422) | (0.6235,0.53) | on R, from behind, climbing; left hand on the rail below |
| A5 | (0.793,0.225) | (0.82,0.315) | facing us, leaning over the landing rail, both hands on it |
| A6 | (0.345,0.368) | (0.28,0.452), (0.30,0.462) | seated on a block, facing us, reading a book at (0.325,0.415) |
| B1, B2 | (0.138,0.083), (0.133,0.12) | (0.228,0.138), (0.22,0.172) | couple, arms linked, walking away; B2 in a long skirt |
| B3 | (0.105,0.225) | hidden | leaning on the arch sill; hands (0.178,0.225), (0.165,0.265) |
| B4 | (0.357,0.139) | (0.455,0.20), other hidden | on T, striding right, hands free |
| B5 | (0.435,0.443) | (0.507,0.51), (0.503,0.472) | sack over the shoulder, back to us, entering stair S |
| B6 | (0.162,0.836) | (0.295,0.858) | on L's underside, basket on the arm (0.21,0.87), other hand on hip |
| C1 | (0.517,0.19) | (0.44,0.255), behind the rail | on T, climbing right, hand on rail (0.54,0.235) |
| C2 | (0.70,0.67) | ~(0.583,0.70) | attendant on R's underside, tray, bottle and glasses (0.69,0.73), hand on bar (0.61,0.70) |
| C3, C4 | (0.932,0.67), (0.917,0.735) | under the table | seated diners facing each other; C4's chair back toward us |

A6 is the one doubtful assignment: the torso leans about 30 deg toward C's up, but the hanging shins and the bench
suit A. Build A6 as A, leaning right.

## 6. Tonal layout (M; blurred and thresholded)

Mean tone 0.52; about 24% of the area is dark (<0.35) and 24% light (>0.70). The rest is hatched mid-tone.

| Dark | Centre | Area | Light | Centre | Area |
|---|---|---|---|---|---|
| Great right arch recess | (0.86,0.45) | 2.6% | Tower and R's side face | (0.89,0.29) | 3.4% |
| Top-left ceiling corner | (0.09,0.11) | 2.1% | Low-left wall by the B door | (0.13,0.81) | 2.3% |
| Ceiling above B4 | (0.40,0.13) | 1.9% | Centre-left wall | (0.46,0.38) | 2.2% |
| Low-left B door | (0.17,0.93) | 1.6% | C garden | (0.92,0.74) | 1.9% |
| Right ceiling and door by A5 | (0.76,0.19) | 1.5% | Upper B arch | (0.19,0.11) | 1.6% |

Next: dark T soffit (0.55,0.31) 1.4%; light L side face (0.25,0.64) 1.5%, lower-right C floor (0.73,0.96) 1.2%, lower B
arch (0.11,0.27) 1.2%. Blacks ring the picture, light sits in the middle and in the openings. Edges darken in the
outer 0.01-0.02. The player is mid-dark against a pale wall.

## 7. Hatching (M)

**Rule: hatch lines follow the two world axes lying in the surface,** so they converge to the section 2 vanishing
points. Hatch in world or surface space, never screen space. Angles are clockwise from horizontal at the sample.

| Surface | Directions | Spacing (picture heights) |
|---|---|---|
| Ceilings (-y) | x and z axes: 36-43 and 138-147 deg | 0.003-0.005, both strong |
| +z walls | x axis 16-31 deg, plus y ~96-104 | 0.004-0.006 |
| -x walls | z axis 152-163 deg, plus y ~70-87 | 0.003-0.005; pale tower 0.004-0.006, broken strokes |
| Vault soffits | along and across the vault: 156, 64 deg | 0.003-0.004, denser with depth |
| Deep recesses, stair undersides | near-solid, faint cross-lines | 0.004-0.006 |
| Pale stone side faces | sparse, broken x/y or z/y lines | 0.005-0.006 |
| Garden ground | short separate ticks, no cross-hatch | irregular |
| Figures | curved rings across limbs and torso | ~0.003-0.004 |

Tone comes from line weight and a second direction, not from closer spacing.

## 8. 3D block-out (F)

**Frame.** Right-handed, y up for the player. Gravity down: **A = -y, B = +x, C = -z.** Origin: where M meets the
landing. 1 u = one step.

**Camera.** Eye (-27.2, -6.1, 36.5); target (1.21, 17.75, 6.04); forward (0.5918, 0.4970, -0.6346): pitch +29.8 deg,
yaw 47.0 deg from +x toward -z. **Vertical FOV 49.3 deg** at aspect 1.056 (horizontal 51.7). Roll 0.7 deg, raising the
camera's right side. Roll 0 is acceptable; its cost is in the error table. On wider displays keep the vertical FOV and extend sideways.

### Planes and boxes

| Element | Placement |
|---|---|
| Left/back wall, +z | z = -6.75, x from -20 to 5, y -2 to 35.75 |
| Centre wall, +z | z = 0, x -9.6 to 5, y 13 to ~34; its lower part is L's side face |
| Centre wall, -x | x = 5, z 0 to ~14; corner (5, y, 0); ledge line y = 11.75. The tower continues this plane |
| Tower, -x | x = 5, z >= 24, y up to cornice 31.5; door y 27.3-30.3, z 25.8-28.2 |
| Balcony | floor y = 21, x 3 to 5, z 25.5 to 29.25; rail 4 u |
| Ceiling, -y | y = 35.75 |
| Ceiling opening | (x,z): (-9.1,11.8), (4.5,8), (4.5,24.8), (-4.7,15.7) |
| Upper B arch, in ceiling | sill x = -10.75, z -1 to 5.25; crown x = -17.8 |
| Lower B arch, in z = -6.75 | sill x = -11.75, y 25 to 31.25; crown x = -18.5, y 27; top (-16.9, 33.9) |
| Box beside T | x -6.5 to -3.25, y from 27 up, z -6.75 to -0.75 |
| Landing | y = 0, x from 0, z 7 to 13.5 |
| Tree arch | vault from z = 0 (crown (-0.5,17.25), foot (5.1,13)) to z = -6.75 (sill y 9.5, x 1.25-4.8, crown y 19) |
| Left vault | front (-16.5,13.3), (-14.9,15.2), (-10.9,13.1) at z = 0, through to z = -6.75 |
| B door, in z = -6.75 | x -8.25 to -0.5, y -1.5 to 2.25, crown x = -9.3; its up is -x |
| Barred window, in z = -6.75 | x < -10.75, y from -2 to 11 |
| C window, in x = 5 | y 24.75 to 27.75, z 0.5 to 7.5; its up is +z |
| Recess S, in x = 5 | y 11.75 to 21.5, z 1.2 to 3.8 |
| Dark wall, -x | x = 10, z 2 to 12.5, y -2 to 13; C door y 3 to 5.75, z 2 to 10 |
| Great right arch, in x = 5 | (y,z): (18.9,15.6), (19.9,17.5), (20.1,20.9), (18.9,24.3), then down at z = 24.3 |
| C terrace floor, +z | z = 12.5, x 10 to 15.5, y -1 to 17; posts x 10.5, y 12.5, 7.8, 3.6, 3 u long |
| C garden, in x = 15.5 | y 3.25 to 17.25, floor z = 12.5, crown z ~20 at y 9.5; ground continues to x ~30 |
| Table | z = 16: (15.25,11), (14.5,5.25), (20,5.25), (20,10) in (x,y) |
| Lower-right C floor, +z | z = 13.5, x -3 to 12, y below 0; posts at x 0, 4.4, 8.3; pot (12,-0.25,14) |

### Flights (k = 0, 1, 2 ...)

| Flight | Step corner | k | Width | Rails |
|---|---|---|---|---|
| L top (A) | (-10+k, 14-k, 0) | 0-7; landing y = 15 left of it | z -6.75 to 0 | (-15.75,20,0), (-10.75,19.75,0), (-2.3,11,0) |
| L underside (B) | (-10+k, 13-k, 0) | 0-10 | same slab, 1 u thick | plane z ~2.5 |
| P (A) | (0, 6-0.86k, k) | 0-7 | x 0 to 5 | (0,10.3,0) to (0,3.25,7.25) |
| M (A) | (-k, -k, z) | 0-3, continue to ~8 below frame | z 7 to 13.5 | (0,3.25,7.25) to (-7.25,-2.5,7) |
| R top (A) | (5, 9+k, 2.75+k) | 0-12; landing y = 21 to z = 24 | x 5 to 10 | 3 u high; knee (5,24,14.75) |
| R underside (C) | (5, 7+k, 2.75+k) | 0-12 | same slab, 2 u thick | (5,6.75,7.25) to (5,19.5,20) |
| T (B, C) | (-4.25+k, y, 2+k) | 0-12 | y 29.5 to 37.25 for k <= 5, to 33.25 beyond | (-5,29.5,5.75) to (8.25,29.5,18.75) |

T is a bridge: soffit y = 29.5, concave back edge through (x,z) (-0.2,1.8), (2.3,5.1), (5.7,7). The pale walls rise behind it.

### Figures: foot point; body axis A +y, B -x, C +z; head centre 5.5 u along it

A1 (-2.5,-2.5,12), A2 (-16.75,15.25,-1), A3 (-7.5,12,-0.5), A4 (6,16.5,9.5), A5 (5.25,21,20.5), B1 (-10.5,40,-4.5),
B2 (-10.25,38,-5.25), B4 (-2.25,34,5), B5 (5.25,21.75,2.5), B6 (-1,3.5,-5), C1 (-2,31,4.75), C2 (7,10,5.75).
By head: A6 (-5,24.25,1.5) with feet (-7.5,18.25,1.5); B3 (-15,32,-6.75); C3 (18,11.25,17.5); C4 (18,8.75,16).

### Error of the rounded block-out (picture heights, roll 0.7 deg)

| Landmark set | n | Median | Max | Worst point: measured, projected |
|---|---|---|---|---|
| L underside tips / wall ends | 11 / 4 | 0.0030 / 0.0017 | 0.0101 / 0.0019 | k10 (0.370,0.856), (0.378,0.861) |
| L top | 8 | 0.0024 | 0.0044 | k0 (0.210,0.535), (0.206,0.538) |
| P | 6 | 0.0046 | 0.0097 | k0 (0.378,0.779), (0.383,0.787) |
| M right / left ends | 4 / 3 | 0.0042 / 0.0073 | 0.0133 / **0.0151** | left k0 (0.475,0.925), (0.489,0.922) |
| R underside tips / wall ends | 13 / 3 | 0.0029 / 0.0039 | 0.0061 / 0.0060 | k6 (0.604,0.600), (0.602,0.606) |
| R top | 13 | 0.0020 | 0.0053 | k0 (0.506,0.733), (0.509,0.729) |
| T zigzag, inner / outer | 12 / 11 | 0.0014 / 0.0027 | 0.0020 / 0.0040 | (0.443,0.287), (0.441,0.290) |
| T upper peaks | 6 | ~0.001 | 0.0022 | (0.486,0.167), (0.484,0.166) |
| R landing at tower; cornice | 2 | | 0.0039; 0.0078 | cornice (0.837,0.097), (0.844,0.095) |
| R rail knee; end | 2 | | 0.0140; 0.0040 | knee (0.677,0.339), (0.690,0.336) |
| Balcony | 4 | 0.0041 | 0.0060 | rail left (0.874,0.165), (0.877,0.160) |
| C terrace edge; garden corners | 2; 4 | ~0.006 | 0.0070; 0.0059 | (0.733,0.625), (0.739,0.627) |
| Centre corner; ceiling/wall line; box | 2; 2; 3 | ~0.003 | 0.0071; 0.0027; 0.0036 | (0.4835,0.40), (0.478,0.396) |
| **Structure, all** | **115** | **0.0026** | **0.0151** | 90th percentile 0.006 |
| Openings, rails, props | 28 | 0.0020 | 0.0072 | placed by back-projection |
| Figures: feet and 5.5 u heads | 29 | 0.0045 | **0.0344** | A3 head |
| *Roll 0:* structure; openings; figures | | 0.0049; 0.0053; 0.0068 | 0.0202; 0.0097; 0.0374 | |

The structure row is a real test: 115 points share about 35 plane positions. The openings row is not: each point was
back-projected onto an assumed plane, so a low error shows only that the rounding is harmless.

Figure heads: A1 0.020, A2 0.016, A3 0.034, A4 0.008, A5 0.004, B1 0.006, B2 0.006, B4 0.005, B5 0.005, B6 0.023,
C1 0.004, C2 0.022; A6, B3, C3, C4 under 0.004 (placed by head).

### What does not fit

1. **Figure sizes vary.** Drawn length over a 6 u adult: A1 0.85 and A5 0.89 (both bend forward), B5 0.93, B2 0.94, A4 and
   B4 1.03, C1 1.06, A2 1.10, B6 1.17, **A3 and C2 1.21**. Pose first, then allow up to 1.2 scale on A3, C2 and B6.
2. **M and P are a little compressed** (P's rise is 0.86 u). With uniform steps the lower centre drifts by up to 0.015.
3. **R's rail knee** is 0.014 left of a rail at constant height. Bend the rail, not the stair.
4. **T rises 1.5 u above the ceiling plane.** Cut a slot in the ceiling, or set the ceiling at 37.25 and move the upper-left wall
   to z = -8.4.
5. **The vertical vanishing point differs:** -1.17 from edges alone, -1.40 in the block-out. Long verticals near the
   left and right frame lean slightly less than drawn.
6. **Some depths are chosen, not measured:** the box, balcony projection, C door reveal, table, garden scenery, and
   everything beyond the ceiling opening or behind the camera. T is tied to the rest only by equal step size.
7. **Not modelled numerically:** the curved ribs under R, the zigzag behind A6, and the colonnade bays. Fit them by eye.
8. **Checked as points only.** No occlusion or surface render has been done. First engine check: a flat-shaded view
   at aspect 1.056 against the section 3-5 coordinates.
