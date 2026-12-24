# Day and Night: composition study for "The fields"

**What this is.** Measurements of M. C. Escher's *Day and Night* (February 1938) and a ground plan fitted to them,
plus a short section on *Metamorphosis II*. It is an openly acknowledged homage: everything is to be built from
scratch, and no scan, crop or trace belongs in the project. The monogram at top right (0.945-0.975, 0-0.03) is not
scenery; leave it out.

**Source.** The museum images linked in the design doc, viewed 2026-12-24: 1200 x 716 px and, for the strip,
1200 x 656 px. No larger copy was offered. Reading accuracy is about +/-0.002, worse (+/-0.005) on soft bank lines.
The museum's page gives the medium: woodcut in black and grey, two blocks, 39.1 x 67.7 cm.
**M** = measured, **F** = fitted, **I** = inferred, **P** = our proposal, not in the print.

**Units.** 2D: (x, y) in 0..1 of the picture *inside* the black border, origin top left. Errors and line spacings are in
picture *heights* (0.001 is about 1 px at 1080p). Tone: 0 = the print's black, 1 = its paper, linear in the image's sRGB
pixel values (not in light).

## 1. Proportions (M)

Inside the border 1153 x 662 px: **1.742 : 1**. Including the border, which is 0.009 heights thick: 1.724.
At 16:9 the print fits with 1% to spare each side. Never crop its sides: the outer river bends are at x 0.013 and 0.987.

**Mirror axis x = 0.500 +/-0.002.** The land is one half drawn twice, mirrored, with day and night inks exchanged.
Paired landmarks agree to about 0.005. The birds mirror only in their outer silhouettes.

## 2. Camera (F)

- **Horizon y = 0.113**, visible as a line on the day side, x 0-0.20 and 0.35-0.39. On the night side it is not drawn.
- **The nearest fields are a square grid turned 45 deg.** Nine corners of the front fields fit a right-angled grid with
  rms 0.0015, max 0.004. Right angles are the key assumption: they set the distance from eye to picture at
  0.95 +/-0.01 heights. Two weak checks agree: the mills' round feet measure 0.81 +/-0.1 high to wide against 0.79
  predicted, and a fit with the horizon left free puts it at 0.07 +/-0.08.
- **Every upright in the print is plumb**: spires, house corners, mills, poplars. A camera pitched down cannot do that.
  Escher's picture plane is vertical, with the horizon near its top edge.

Two cameras see the ground plan of section 7 **identically**. Only things with height differ.

| | **R1**, works with today's `CameraView` | **R2**, faithful; needs a vertical lens shift |
|---|---|---|
| Eye | (0, 100, 0) | (0, 109.7, 45.0) |
| Direction | -z, **pitch -24.2 deg**, no roll | -z, pitch 0 |
| Vertical FOV | **60.4 deg** | 55.9 deg, picture centre shifted down 0.387 heights |
| Horizontal FOV at 1.742 | 90.7 deg | 85.4 deg |
| Uprights at the spires | lean outward **21.6 deg** | plumb |

R2 needs one new number in `CameraView::projectionMatrix`. Recommended before the towns are judged; the ground can be
built first. A longer lens lowers R1's lean but turns the square fields into long diamonds: rejected.

Projection, for checking. R1: with X, Y, Z in metres, w = 0.4104 (100-Y) - 0.9119 Z,
x = 0.5 + 0.8599 X / (1.7417 w), y = 0.5 - 0.8599 (0.9119 (Y-100) - 0.4104 Z) / w.
R2: w = 45.0 - Z, x = 0.5 + 0.943 X / (1.7417 w), y = 0.113 + 0.943 (109.66-Y) / w.

## 3. Landmarks (M)

| Landmark | Day | Night |
|---|---|---|
| Far river bend, outer / inner bank | (0.013,0.195) / (0.054,0.188) | (0.987,0.185) / (0.943,0.190) |
| Near river bend, tip of the outer land | (0.173,0.472) | (0.829,0.462) |
| Near river bend, bank toward the centre | (0.290,0.505) | (0.713,0.505) |
| Cape with trees below it | (0.150,0.555) | (0.855,0.565) |
| Bridge, land end / town end | (0.042,0.660) / (0.113,0.800) | (0.958,0.660) / (0.885,0.800) |
| Church spire, tip | (0.1325,0.700) | (0.8685,0.700) |
| Church, foot of the apse | (0.148,0.863) | (0.8455,0.855) |
| Town quay, front corner / outer corner | (0.1645,0.954) / (0.036,0.925) | (0.8345,0.951) / (0.963,0.915) |
| Windmill, centre of foot / top of cap | (0.295,0.862) / (0.293,0.812) | (0.706,0.863) / (0.7065,0.808) |
| Lead bird, beak tip | (0.048,0.203) | (0.954,0.203) |
| Main road, top end | (0.318,0.725) | (0.683,0.730) |
| Apex where both roads meet | (0.502,0.985) | same |

**River.** From the horizon near x 0.11 it swings out almost to the frame, back in to x 0.29, then out behind the town.
Each river is about 0.12 wide at mid-height. A narrow branch leaves the outer bank near y 0.31, another the inner bank at
(0.29,0.45). A canal runs between town and mill, down to the bottom edge near x 0.32.

**Town.** A walled island quay, x 0.035-0.235: a church with a polygonal apse facing us, its spire behind and outward,
about 20 gabled houses of 2-3 storeys, trees, moored sailing boats, two tiny people on the quay at (0.125,0.93). Links: the
long bridge outward, a short one to the mill side at (0.22,0.79). By night the same houses are black with small paper windows.

**Traffic.** Day: a steam tug, smoking, at (0.24,0.57) tows three vessels toward (0.14,0.72). Night: the same train, each
with one white lamp at its masthead.

**Also:** a barn at (0.24,0.94) and its mirror; tree-lined roads on the outer land, (0.133,0.355) to (0.04,0.65); a
cottage at each road's top end; orchards at the outer edges, y 0.47-0.52; poplars in threes and fours.

## 4. Tone (M)

Mean 0.45: day half 0.59, night half 0.32. Smoothed at 0.03 heights, 37% of the area is dark (<0.35) and 20% light (>0.70).

| Mass | Centre | Area | Mean tone |
|---|---|---|---|
| Night river | (0.83,0.52) | 6.7% | **0.09** |
| Day river | (0.17,0.52) | 6.7% | **0.83** |
| Day fields outside the river | (0.07,0.46) | 5.2% | **0.59** |
| Night fields outside the river | (0.93,0.46) | 5.2% | **0.36** |
| Night sky, birds excluded | (0.79,0.06) | 5.1% | **0.02** |
| Day sky, birds excluded | (0.20,0.05) | 4.5% | **0.89** |
| Far fields, day / night | (0.25,0.24) / (0.75,0.24) | 4.4% each | 0.73 / 0.23 |

The outlines are ours, so areas are good to about 10%. Read at a squint, night sky, river, far land and town are **one**
connected dark, 26% of the picture at 0.16; the day has a matching light of 13% at 0.86.

**Three inks, not a grey scale.** Paper 1.0, a **flat grey at 0.58** (spread 0.03), black 0. Share of pixels:

| Half | Black (<0.3) | Grey (0.4-0.7) | Paper (>0.85) |
|---|---|---|---|
| Day | 25% | 25% | 30% |
| Night | 55% | 27% | 7% |

**Day to night is an exchange, never a gradient.**

- **Sky.** Paper with a few black strokes on the left (0.89), solid black on the right (0.02). It has no intermediate tone.
  The change happens between x 0.39 and 0.57, wholly inside the interlocked birds: the white sky closes into white
  birds, the black birds open out into black sky.
- **Land.** Same line drawing, inks exchanged. Day: thin black lines on paper, or on grey nearer to us. Night: grey, crossed
  by thick black horizontal lines. Far land goes 0.73 to 0.23 across the picture; near fields only 0.59 to 0.36.
- **Bottom centre.** By y 0.90 both sides are the same flat grey. This is the only neutral place in the picture.
- **Roads** 0.83 by day, flat grey by night. **White birds** are the only large pure paper on the night side; the black birds
  are the only large solid black on the upper day side.

## 5. How the fields become birds (M)

**The lattice belongs to the picture, not to the ground.** Four tiles meet at each junction:

| Row | V | T | U | W |
|---|---|---|---|---|
| 1 | (0.435,0.163) | (0.572,0.080) | (0.465,0.060) | (0.539,0.183) |
| 2 | (0.433,0.328) | (0.572,0.246) | (0.464,0.227) | (0.550,0.348) |
| 3 | (0.443,0.493) | (0.560,0.411) | (0.452,0.389) | (0.562,0.510) |
| 4 | (0.455,0.656) | (0.547,0.580) | (0.440,0.560) | (0.592,0.667) |
| 5 | (0.487,0.827) | (0.542,0.754) | (0.415,0.731) | (0.603,0.827) |
| 6 | apex | (0.548,0.908) | (0.440,0.885) | |

- **Basis, bird rows:** a = (0.107, 0.020), b = (0, 0.166) in picture coordinates; in heights a = (0.186, 0.020), falling
  6 deg to the right, b = (0, 0.166). One cell holds one white and one black tile.
- **b barely changes from top to bottom:** 0.165 +/-0.005 over all 19 steps. Horizontally the tiles widen: U to T is 0.107
  in rows 1-4 and 0.127 in row 5; V to W is 0.104, 0.117, 0.119, 0.137, 0.116.
- **Outside the middle the flock loosens:** beak-to-beak is 0.116 on the black side, 0.11-0.12 on the white side, and the
  last step to each lead bird is **0.155**, with the lead halfway between two rows.
- The white tile of row n has corners U, T (the beak) and V of row n, and V of row n-1 above. The black tile has V (the
  beak), T and W of row n, and T of row n+1 below.

| Row of tiles (centre y) | White tile | Tone | Black tile | Tone |
|---|---|---|---|---|
| 0.08-0.16 | full bird, eye, feather lines, paper | 0.90 | solid bird, eye, a few white feather cuts | 0.11 |
| 0.25-0.33 | full bird; at the centre faint land lines cross its lower wing | 0.9 | bird crossed by grey streaks, land shows through | 0.26 |
| 0.41-0.50 | bird outline, eye and wing curve only, filled with diagonal field lines | 0.76 | left: hatched bird with an eye; centre: no eye, a wavy field | 0.17 / 0.35 |
| 0.58-0.66 | no eye; wavy edges, pale furrows on grey | 0.62 | wavy edges, black furrows on grey | 0.36 |
| 0.74-0.83 | nearly square, slight S in the edges | 0.56 | nearly square | 0.37 |
| 0.90 | square, **flat grey, no lines** | 0.58 | (road) | |

The order going up: straight edge, S-curve edge, silhouette, eye, wing line, feathers, then loss of field tone. The furrows
become feathers last. Tiles leave the lattice sideways as **free birds** against landscape: 7 full black fly left, 7 full white
fly right. Cropped wings at the top edge, (0.42,0.03) and (0.56,0.01), show that the pattern goes on.

**What this means in 3D.** Rows with y > 0.73 are true square fields on the ground. Above that, equal steps in the picture would
need ground tiles growing without limit: rows V5, V4, V3, V2, V1 lie at z = -100, -145, -227, -436, about -2000. So the
tiles must **leave the ground** between y 0.66 and 0.33 (P, section 7).

## 6. Line character (M, with I for the tool)

| Surface | Marks | Spacing |
|---|---|---|
| Day river | long black horizontal strokes on paper, swelling and tapering, broken; none in the far bend | 0.009, 0.008 near the town |
| Night river | black, with thin pale horizontal cuts; solid black in the far bend | 0.005 |
| Day sky | a few long horizontal strokes, more toward the top; the lowest third nearly bare | irregular |
| Night sky | none | |
| Night far land | horizontal black and grey bands right across the field boundaries | 0.006 |
| Pale centre fields | paper cuts in flat grey, rising to the right | about 0.011 |
| Dark centre fields | black furrows on grey, falling to the right, following the tile's long edge | 0.006 to 0.017 (nearest) |
| Other crops | dots, dashes, grids, small tufts; one pattern per field | |

**Unlike the lithographs** (*Relativity*, *Reptiles*): no grain and no soft modelling; no cross-hatching to make tone. Tone is
line width against a flat ink. Every edge is hard. Lines taper to points and stop. On water, sky and far land they are
horizontal in the *picture*, so they carry distance, not form; only the near fields' furrows follow the ground. Nothing fades
with distance: far edges are as crisp and black as near ones, only thinner. There are no cast shadows across the land.

## 7. Ground-plan block-out (F)

**Assumptions.** Flat ground at y = 0, water level with it. Origin below R1's eye, view along -z. The front fields are
square-cornered. The **scale is chosen**: R1 at 100 m makes the quay figures 1.7 m, a three-storey house 8 m, poplars
11-17 m. The plan is symmetric: use +X for night, -X for day.

| Element | Night side position (m) |
|---|---|
| Road apex | (0.4, -73.5); the two roads leave it at exactly 45 deg left and right, going away |
| Field corners along the right road, from the apex | 16, 38.5, 59 m; lane ends at the cottage |
| Field corners along the left road, from the apex | 21.5, 53.5, 61 m. A full field is about 22 m square, the front one 16 x 21.5 |
| Main road, top end | (57, -123); width about 4 (I) |
| Lane from there | (55,-125), (56,-141), (57,-154), (43,-164), (42,-172), (26,-185) |
| River road | (88,-139), (86,-167), (89,-197), (102,-245), (118,-271), (124,-292), (137,-467), (177,-1021) |
| River, bank toward the centre | (89,-131), (87,-153), (90,-179), (102,-219), (133,-276), (187,-345), (271,-436), (358,-517), (538,-683), (820,-969), (1136,-1334), (1594,-1944), (2298,-3187) |
| River, outer bank | (160,-146), (151,-159), (151,-189), (174,-243), (208,-292), (286,-382), (373,-459), (529,-605), (815,-878), (1134,-1216), (2349,-2750), (3386,-4655) |
| Canal, mill side | (79,-106), (59,-90), (45,-77), (39,-72) |
| Town island | (110,-83), (76,-78), (66,-89), (85,-106), (108,-106), (118,-93) |
| Church; spire | apse foot (89,-93.5); tower (102,-105.5) |
| Windmill | centre (52.5,-93), foot about 5 m across |
| Bridge | (107,-105.5) to (160,-144) |

Heights: spire 20, mill cap 10, front houses 8 for R1; **16, 8 and 6 for R2**. If R2 is adopted, enlarge the whole plan and
eye by about 1.3 so that people and houses return to life size.

**Reach.** The river is a true plan out to several kilometres and `CameraView`'s default far plane is 200 m. Beyond about 600 m a
painted or compressed backdrop is enough (P); the player's walkable part is 240 m wide and 220 m deep.

**The flock (P).** Hang each tile on the ray through its picture position, so the lattice closes exactly at the reference view.
Its size follows its distance d from the eye, measured along the view direction:

| Tile row (centre y) | d (m) | Note |
|---|---|---|
| above 0.35, free birds | 10 | a lead bird, 0.147 wide in the picture, is 3.0 m from beak to tail |
| 0.41-0.50 | 25 | |
| 0.58 | 70 | |
| 0.66 and below | on the ground, 174 at V4, 132 at V5 | fields |

Position (R1): eye + d [ F + ((x-0.5) 1.742 R + (0.5-y) U) / 0.860 ], with F, R, U the view's forward, right and up. From
elsewhere this reads as a flight of tiles rising from the fields. The depths are free; only the rays are not.

### Error of the rounded, symmetric plan (picture heights)

| Landmark | (X, Y, Z) | Projected, night | Error, day | Error, night |
|---|---|---|---|---|
| Far bend, outer bank | (1215,0,-1300) | (0.989,0.190) | 0.0063 | 0.0061 |
| Far bend, inner bank | (1115,0,-1315) | (0.944,0.189) | 0.0038 | 0.0018 |
| Near bend, outer land tip | (177,0,-247) | (0.828,0.467) | 0.0053 | 0.0053 |
| Near bend, central bank | (103,0,-219) | (0.711,0.505) | 0.0022 | 0.0031 |
| Bridge, land end | (160,0,-144) | (0.958,0.660) | 0.0006 | 0.0006 |
| Bridge, town end | (107,0,-105.5) | (0.885,0.800) | 0.0036 | 0.0002 |
| Church apse foot | (89,0,-93.5) | (0.848,0.860) | 0.0079 | 0.0062 |
| Mill foot | (52.5,0,-93) | (0.706,0.862) | 0.0017 | 0.0007 |
| Quay, front corner | (76,0,-78) | (0.835,0.954) | 0.0017 | 0.0027 |
| Quay, outer corner | (110,0,-83) | (0.965,0.921) | 0.0047 | 0.0071 |
| Main road, top end | (57,0,-123) | (0.684,0.729) | 0.0046 | 0.0019 |
| River road bend | (118,0,-269) | (0.703,0.442) | 0.0035 | 0.0028 |
| **Spire tip, R1** | (102,20,-105.5) | (0.890,0.698) | **0.040** | **0.038** |
| Spire tip, R2 | (102,16,-105.5) | (0.867,0.700) | 0.001 | 0.003 |
| Mill cap, R1 | (52.5,10,-93) | (0.713,0.810) | 0.011 | 0.011 |
| Mill cap, R2 | (52.5,8,-93) | (0.706,0.808) | 0.004 | 0.001 |
| Nine field corners | above | | median 0.0016 | max 0.0044 |

**How much this proves.** The field corners are a real test (18 coordinates, 8 fitted numbers). The other ground points were
placed by back-projection, so their errors show only rounding and the print's own left-right differences. The lead birds are
placed on their rays and have no independent error. No occlusion or surface render has been done.

**Uncertain.** The absolute scale (+/-25%); all depths beyond about 500 m, where 0.005 in the picture is 50 m or more; road and river
widths under the birds; where the town's hidden back edge runs; anything outside the frame.

## 8. What must not be lost

1. Both rivers, whole, with both bends; the mirror symmetry; the towns low in the outer corners.
2. White birds go right into night, black birds go left into day. Each flock *is* the other's sky.
3. The sky changes only through the birds. No gradient, dusk, mist or glow.
4. The flat grey square at the bottom centre, where neither colour has won.
5. The unbroken chain from that square to a feathered bird, with the lattice step constant.
6. The lead birds, alone, well ahead of the rest, over the far river bends.
7. Plumb buildings, lit windows and masthead lamps; the tug and its tow; ordinary farm work in every field.

## 9. What to simplify

- Build one half and mirror it; exchange the inks by side.
- Far fields (beyond the near bend): boundary lines on a plane, no geometry. Trees there are flat tufts.
- About 8 crop patterns shared among all fields; 4-5 house shapes per town, one church, one mill, one barn, one boat.
- One bird mesh per colour with a morph from square tile to bird; five stages cover section 5.
- Leave out reflections except short dark ones under boats and banks.

## 10. *Metamorphosis II*: checkerboard to bird (M)

**The strip has no landscape of fields.** Squares turn into *reptiles*; birds come much later, out of *fish*, and end as
*cubes*. Square to field to bird is found only in *Day and Night*. Take from the strip how a contour changes, not a field.
Positions below run 0..1 along the museum's enlarged second and third bands, not along the whole strip.

| Band 2 | What happens | Band 3 | What happens |
|---|---|---|---|
| to 0.40 | squares framed by lettering | 0.50-0.65 | fish lose their detail to blank white; the black gaps grow wings, then an eye |
| 0.40-0.45 | plain black and white squares, 6 per strip height | 0.65-0.75 | black birds complete; a small red bird grows in each white gap |
| 0.45-0.50 | corners stay put, edges bow | 0.75-0.85 | black, white and red birds tile together |
| 0.50-0.55 | edges break into limbs | 0.85-0.92 | eyes and feathers go, outlines straighten |
| 0.55-0.65 | reptiles with inner drawing | 0.95 on | three plain rhombs: cubes |

Rules that carry over: junctions stay fixed while edges move; the outline changes before any inner drawing appears; one
colour's figure completes while its neighbour is still blank; detail leaves in the reverse order. Red needs its own grey (it
measures 0.4-0.5 in two small samples) and its own hatch direction.

## 11. Acceptance

Capture the reference view at aspect 1.742 and measure inside the frame.

| # | Check | Limit |
|---|---|---|
| 1 | Horizon | y 0.113 +/-0.005, level |
| 2 | Section 3 ground landmarks | each within 0.010 heights, median under 0.005 |
| 3 | Spire tips and mill caps | R2: within 0.010. R1: 0.045 and 0.015, noted as a known fault |
| 4 | Lattice junctions of section 5 | each within 0.005; vertical step 0.165 +/-0.008 |
| 5 | Lead beak tips | within 0.005 of (0.048,0.203) and (0.954,0.203) |
| 6 | Mass tones of section 4 | each within 0.07; both skies within 0.04 |
| 7 | Halves | day minus night mean 0.28 +/-0.05 |
| 8 | Bottom centre field | 0.58 +/-0.04, no lines |
| 9 | Inks | in flat areas only 0, 0.58 and 1, each +/-0.04; no gradient in the sky |
| 10 | Bird count | 7 full birds of each colour, plus the row 3 tiles that still show an eye |
| 11 | Line pitch | day river 0.009, night river 0.005, each +/-0.002, horizontal in the picture |
| 12 | Walking away and back | the picture closes again to the limits above; no tile jumps |
