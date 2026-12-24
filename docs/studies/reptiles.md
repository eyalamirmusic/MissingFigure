# Reptiles (1943): measured composition study

**Status: measured.** Source: the museum JPEG linked in the brief (served at 1200 x 1052 px; no larger
size came back). Points were read by eye from 2x to 5x gridded crops: about ±2 px on hard corners, ±5 px on
soft or occluded ones (1 px = 0.001). Anything tagged *(est.)* was judged, not measured.

**2D coordinates** `(u,v)`: 0..1 over the printed area, origin top left.
**3D coordinates** `(x,y,z)`: right-handed, y up, desk y = 0, +x right, +z toward the viewer.
**1 unit = one hexagon edge of the page pattern** (about 82 px at the picture centre). A reptile is about 3 units long.
**Yaw**: degrees counter-clockwise seen from above, about +y. **Heading**: degrees clockwise from
"away from viewer" (-z), so 90 = right, 180 = toward viewer.

## 1. Printed area

- Crop: x 24.5..1165.5, y 29.5..1021 (px), i.e. **1141 x 991.5**. `u=(x-24.5)/1141`, `v=(y-29.5)/991.5`.
- **Aspect 1.151 : 1.** Corners are rounded, radius about 0.035 of the width.
- The date and monogram sit inside the area at (0.03,0.93)-(0.07,0.97). Leave them out; plain desk there.

## 2. Projection

| | Adopted | Uncertainty |
|---|---|---|
| Pitch below horizontal | **45.4°** | ±4° |
| Vertical FOV | **14.1°** (horizontal 16.2°) | 10°..22° fit almost equally well |
| Horizon | v = -3.6, far above the frame | -2.5..-6 |
| Roll | 0 (assumed) | principal point assumed at the picture centre |

The print is **not one consistent perspective**. Pitch each thing asks for:
page pattern alone 59°, sketchbook outline 53°, big book 51°, JOB booklet 43°, bottle and glass rims
35°..38°, dodecahedron 33°. The bottle has truly vertical sides, with no third vanishing point.
A long lens is adopted because wide ones make the bottle lean: its worst error is 84 px at 28° FOV,
56 px at 22°, 38 px at 18°, 24 px at 14°.

## 3. Objects

Light comes from the **front left**, fairly low; shadows run right and slightly away from the viewer.
Light travel direction *(est.)*: (0.6, -0.5, -0.6). Tone = luminance, 0 black..1 white; bare paper is 0.84.

| Object | Key 2D points | Tone / material | Contact shadow |
|---|---|---|---|
| **Sketchbook**, open, two halves | outer L (0.03,0.57), near (0.59,0.96), R (0.97,0.26), top (0.49,0.04). Gutter (0.29,0.28)→(0.57,0.45), then under the book. Near half patterned, far half blank | paper 0.84 flat; far half 0.78, falling to 0.66 in shadow. Dark cover edge about 0.01 thick on the near-left side; loose leaves curl at the R corner | thin dark line along near-right edge |
| **Big book**, spine left, cover up | cover: near-L (0.69,0.72), near-R (0.96,0.65), back-R (0.81,0.31), back-L (0.56,0.35). Base: (0.69,0.79), (0.96,0.71). Round spine bulges to (0.55,0.38) | cloth 0.39, double dark border inset; spine 0.51 with two dark hinge grooves; page block 0.56 | right side, 0.25, a broad band to u=1 |
| **Set square** 30-60-90 | apex (0.45,0.09) under R6; right angle (0.67,0.50); 60° corner (0.87,0.38). Finger hole (0.71,0.36), 0.03 wide, lit crescent on its right | near black 0.29; left edge is a **bright strip** 0.01 wide | soft, on far paper, to the right |
| **Dodecahedron** | top A(0.36,0.16) B(0.46,0.18) C(0.51,0.12) D(0.44,0.07) E(0.34,0.11). Front face A, B, (0.48,0.28), (0.40,0.34), (0.32,0.27). Others: (0.30,0.18), (0.29,0.26), (0.54,0.29), (0.41,0.39), (0.50,0.37) | paper-like, flat per face: front **0.76**, left 0.61, lower-left 0.53, lower-right 0.39, top 0.35, right **0.26** | narrow, right and below, on the paper |
| **Vessel** (turned metal mortar) | rim box (0.07,0.08)-(0.29,0.22); foot box from (0.12,0.30) to (0.25,0.33) | bands 0.44, black accents 0.25, thin bright rim and ring highlights | right, onto page corner |
| ...light box in it | (0.29,0.07) top, (0.31,0.09), (0.29,0.16), (0.21,0.20), (0.23,0.11) | white faces, one gray end | - |
| ...dark packet in it | (0.16,0.07), (0.19,0.11), (0.11,0.18), (0.09,0.14) | dark with pale edge and lettering | - |
| **Small book**, standing open in a V | gutter bottom (0.82,0.26) to top (0.84,0.12). Left cover (0.71,0.26)-(0.74,0.12); left page corners (0.79,0.05), (0.75,0.20). Right page (0.91,0.08), (0.90,0.23); right cover (0.93,0.28)-(0.93,0.13) | left page 0.42 in shade, right page 0.65 with text; page fans striped | right, dark 0.25 |
| **Bottle**, stoneware | body u 0.79..0.93; base v 0.92; glaze line dips from v 0.71 at the left to 0.74 at centre; neck u 0.83..0.89, v 0.58..0.63; cork top v 0.54 | body 0.75 fading to 0.21 at right; brown glaze above the line with a slanted highlight at (0.85,0.67); cork 0.6 | right, to the frame, v 0.80..0.90 |
| **Glass** | rim box (0.73,0.80)-(0.81,0.86); base v 0.94 | mostly **desk tone** 0.49; drawn by its double rim, thick base, small highlights | small, right |
| **Plant pot** | rim right (0.26,0.77), rim bottom v 0.86, base v 0.90 | white 0.80, four thin rings; gravel 0.31 | right, under the JOB booklet |
| ...cactus | ball centre (0.09,0.75), radius 0.063 of width | 0.44, white spines over dark | - |
| ...aloe | centre (0.18,0.67). Tips: (0.02,0.64) (0.20,0.53) (0.29,0.56) (0.30,0.60) (0.32,0.63) (0.33,0.69) (0.30,0.70) (0.19,0.77) (0.15,0.81) | dark 0.25..0.4, one pale edge per leaf | - |
| **JOB booklet** | (0.18,0.92) (0.23,0.97) (0.33,0.87) (0.28,0.82) | black 0.25, gray lettering and frame; white paper edge near-left; white elastic loop at (0.26,0.90)-(0.30,0.95) | right |

Desktop: mottled mid gray, 0.47 left and front, 0.50 back, 0.42 right.

## 4. The reptile circuit

Eight stages are visible at once. L and R are the **reptile's own** left and right. 2D is nose / tail tip.

| # | Nose / tail | Heading | Length | Stands on | State and pose |
|---|---|---|---|---|---|
| R1 | (0.39,0.79) / merged near (0.33,0.63) | 158 | 2.6 visible | page, near edge | **Mostly flat** mid-gray tile. Head rounded and shaded, left foreleg solid and stepping off the page to (0.32,0.79) on the desk. Trunk is still line and tint |
| R2 | (0.54,0.67) / (0.44,0.81) | 33 | 2.5 visible | page | **Front solid, tail flat** (dark tile). Right fore (0.56,0.73) and right hind (0.50,0.79) planted on blank paper; left legs still in the pattern |
| R3 | (0.75,0.58) / (0.58,0.69) | 67 | 2.8 | page to book | Solid. Climbs the spine: tail and hind foot (0.64,0.71) low, forefeet (0.69,0.56) and (0.71,0.64) on the cover, body tilted up |
| R4 | (0.71,0.41) / (0.80,0.58) | -20 | 3.2 | book cover | Solid, walking. Tail curls to the reptile's left. Feet (0.72,0.48) (0.75,0.39) (0.76,0.52) (0.82,0.48) |
| R5 | (0.55,0.20) / (0.68,0.38) | -43 | 2.9 | set square | Solid, climbing the slope. Left fore grips the bright edge at (0.55,0.26); others (0.63,0.20) (0.61,0.37) (0.68,0.32). Tail straight |
| R6 | (0.33,0.07) / (0.52,0.16) | -57 | 3.3 | dodecahedron top | Solid, resting, head raised past the left vertex. Left fore hooks over the front edge at (0.35,0.16); left hind (0.43,0.16). **Puff**: two thin jets from the nostrils (0.34,0.07) to a small cloud (0.26,0.01)-(0.33,0.06) |
| R7 | (0.13,0.27) / (0.20,0.09) | -168 | 3.6 | vessel contents and rim | Solid, coming down head first. Forefeet on the rim (0.10,0.19) (0.18,0.21); left hind on the light box (0.21,0.18); head hangs outside; tail curls up |
| R8 | (0.20,0.46) / (0.13,0.32) | 159 | 3.1 | desk to page | **Tail and right legs solid, head flat.** Right fore (0.16,0.46) and right hind (0.14,0.38) on the desk side; left hind (0.24,0.36) already a tile. Scales fade to outline from tail to head |

Flattening order: at R8 head and left side go first, tail and right side last. At R1/R2 the head and
leading foreleg rise first, tail last.

## 5. Page tessellation

**Symmetry p3.** The construction hexagons are drawn on the page in thin black line. One reptile = one hexagon
in area. Three gray values, one per orientation: white 0.82, mid 0.66, dark 0.44. Three-fold centres sit at
*alternate* hexagon vertices; the translation cell holds three reptiles. Three heads meet at one class of centre.

Pattern plane: `(p,q)`, p right, q **down** the page, unit hexagon edge, pointy-top hexagon at (0,0).

- Lattice vectors: `a=(2.598,-1.5)`, `b=(0,3)`, length 3. In the picture near the centre: a is about (+0.18,-0.09), b about (0,+0.20).
- Measured hexagon vertices at (0,0): top (0.370,0.440), then clockwise (0.430,0.475) (0.431,0.551) (0.364,0.579) (0.305,0.543) (0.307,0.474).
- Desk mapping, **regular** hexagons: `x=-1.82+p`, `z=0.36+q`, yaw -2.6°. Error median 10.5 px, max 20.7.
- Desk mapping, **as drawn** (recommended texture transform): `x=-1.842+0.968p+0.002q`, `z=0.309+0.066p+1.140q`.
  Error median 3.3 px, max 6.7. It stretches the art 14% toward the viewer.
- Patterned area, clip polygon: (0.27,0.29) (0.57,0.45) (0.59,0.57) (0.54,0.66) (0.44,0.81) (0.06,0.56) (0.24,0.34). **Everything else on the page stays blank.** The lower right is the largest light shape in the print.
- Each tile has a double line along the spine, two eyes and toe strokes. A two-line handwritten note sits at (0.44,0.81); leave blank or invent one.

### Original tile (authored for the game, not traced)

Unit hexagon, **x right, y up**. Vertices counter-clockwise from the top: V0(0,1) V1(-.866,.5) V2(-.866,-.5) V3(0,-1) V4(.866,-.5) V5(.866,.5); .866 = sqrt(3)/2 exactly.
Interior points only; add the end vertices.

```
A  V0->V1: (-.05,1.12)(-.11,1.25)(-.19,1.34)(-.28,1.34)(-.38,1.21)(-.46,1.02)(-.44,.86)(-.42,.70)(-.42,.50)(-.52,.41)(-.57,.47)(-.67,.41)(-.71,.48)(-.82,.55)
B  V2->V3: (-.80,-.66)(-.78,-.84)(-.86,-.98)(-.80,-1.12)(-.70,-1.04)(-.66,-1.17)(-.56,-1.06)(-.48,-1.12)(-.46,-.84)(-.36,-.74)(-.20,-.74)(-.08,-.80)(0,-.90)
C  V4->V5: (.86,-.32)(.80,-.18)(.73,-.25)(.64,-.13)(.55,-.25)(.48,-.38)(.41,-.50)(.32,-.62)(.31,-.42)(.33,-.20)(.38,.02)(.47,.20)(.60,.34)(.75,.42)
```

`X'` = X rotated **+120° (counter-clockwise)** about its first vertex: A' runs V0->V5, B' V2->V1, C' V4->V3.
Closed outline: **A, reversed B', B, reversed C', C, reversed A'** (88 points).
Head at V0, forelegs near V1 and V5, hind legs near V2 and V4, tail runs from V3 to a tip at (1.243,-.913).
Snout (-.24,1.34). The foreleg at V1 ends in a rounded stump; draw its toes as interior strokes.

Placement that matches the print. Rotate counter-clockwise, move to the centre, repeat by the lattice
(y-up, so `p=x`, `q=-y`; lattice (2.598,1.5) and (0,3)):

| Gray | Rotation | Centre (x,y) | Heads in the picture |
|---|---|---|---|
| mid | 180° | (0,0) | down, toward viewer |
| white | 60° | (.866,-1.5) | left |
| dark | 300° | (-.866,-1.5) | up-right |

**Verified by script** on the numbers above: no self-intersection; area 2.598076 = hexagon area; all 1904 edge
segments within radius 6 are used by exactly two tiles. Rendered and inspected: reads clearly as a lizard, and in
place the white tile's snout and tail tip land about 19 px and 35 px from the print's.

## 6. Tone

Mean luminance x 100, 16 columns (u) by 16 rows (v), top left first. Overall mean **0.49**.
Pixel percentiles 1/25/50/75/99: 0.16, 0.35, 0.47, 0.62, 0.85. True black hardly occurs.

```
55 50 49 49 56 48 49 51 49 49 50 49 48 47 48 53
51 43 42 46 59 41 43 55 74 63 50 48 49 44 51 44
47 45 40 50 56 54 49 37 43 76 77 57 43 45 53 32
46 48 45 45 48 70 76 50 34 45 50 62 50 56 45 29
46 48 41 36 46 65 77 54 32 43 34 40 61 58 59 43
48 51 46 50 66 51 52 39 44 43 34 30 27 48 75 41
48 51 50 58 50 52 64 62 71 48 30 38 30 27 39 41
47 54 54 70 65 57 61 62 53 52 35 35 41 30 29 40
49 67 53 66 68 61 65 50 58 62 39 37 37 35 27 38
48 54 54 45 46 53 73 71 62 76 50 40 36 46 27 31
45 41 37 39 48 52 67 68 64 76 44 38 41 62 27 26
50 43 29 30 40 55 55 52 55 81 60 48 55 59 28 36
47 35 27 29 29 40 55 55 72 84 76 45 50 75 35 40
50 53 43 36 22 40 47 73 84 84 63 50 46 68 34 25
51 53 55 26 32 44 48 51 69 78 49 49 38 55 39 41
55 50 50 45 47 48 48 52 51 52 53 51 46 46 46 48
```

Connected areas after a 4 px blur; % of the picture, box, mean tone.

| Dark (< 0.28) | Light (> 0.73) |
|---|---|
| 1. Shadow right of book and bottle: 3.5%, (0.86,0.12)-(1,0.91), 0.23 | 1. Blank page, lower right: 4.1%, (0.45,0.50)-(0.68,0.94), 0.83 |
| 2. Aloe, gravel, JOB booklet: 2.5%, (0.10,0.63)-(0.33,0.96), 0.23 | 2. Dodecahedron front face: 1.7%, (0.33,0.17)-(0.47,0.33), 0.77 |
| 3. Set square: 1.6% below the threshold, (0.63,0.21)-(0.87,0.48), 0.26 | 3. Blank far half, top: 1.5%, (0.46,0.07)-(0.72,0.21), 0.80 |
| 4. Dodecahedron right face: 0.5%, (0.46,0.16)-(0.55,0.29), 0.24 | 4. White tile, centre: 0.9%, (0.34,0.52)-(0.50,0.71), 0.80 |
| 5. Set square top, under R6's tail: 0.3%, (0.49,0.14)-(0.61,0.22), 0.26 | 5. White tile, left: 0.7%, (0.17,0.41)-(0.31,0.57), 0.80 |

Bottle body and the far paper under the small book follow at 0.6% each.

## 7. Mark-making

Direction in the picture, degrees counter-clockwise from +u, from a structure tensor. Coherence: 0 = pure grain,
1 = pure parallel line. Spacing *(est.)* from 5x crops; at 1200 px the finest marks are at the limit of the scan.

| Material | Direction | Coherence | Marks |
|---|---|---|---|
| Desktop | none | 0.12-0.18 | crayon grain, blobs 2-3 px, sd 0.08. No lines |
| Blank paper | none | - | bare, sd 0.00. Grain only where shadow falls |
| Mid tile | about 97° | 0.55 | short parallel strokes along the body, 3-4 px apart, light |
| Dark tile | about 114° | 0.31 | denser strokes over grain, about 2-3 px |
| Dodecahedron faces | none, or along the face | 0.12-0.14 | even grain, one value per face, no outlines. Right face shows strokes at 122° (0.55) |
| Set square | none | 0.14 | dense dark grain, small pale flecks |
| Book cover | none | 0.09 | cloth grain; borders are solid dark line pairs |
| Book spine | 110°, along it | 0.82 | long strokes 3-4 px apart, highlight ridge between grooves |
| Page blocks | 11°, along the sheets | 0.67 | fine lines 3-5 px apart, uneven weight |
| Bottle | 93°, vertical | 0.39 | soft grain, smooth cylinder falloff, dark right third |
| Reptile skin | rows across the back | - | rectangular scutes 6-9 px, each with a lit upper left and dark lower right; small round scales on legs |
| Cactus | radial from its crown at (0.10,0.71) | - | white spine clusters on dark |
| Metal vessel | around the axis | - | smooth bands with sharp thin highlights |

## 8. Block-out

**Camera**: position **(0, 34.83, 34.37)**, target **(0, 0, 0)**, up +y, vertical FOV **14.13°**, aspect **1.151**. Distance 48.9.
On a wider window keep the vertical FOV and centre the 1.151 frame.

| Object | Position | Size | Rotation / notes |
|---|---|---|---|
| Sketchbook quad, top y=0.18 | L(-6.40,1.40) near(1.17,7.23) R(6.98,-4.08) top(-0.21,-8.60) as (x,z) | sides 9.6, 12.7, 8.5, 11.7 | **Not a rectangle** (corners 96°, 80°, 95°, 90°). Gutter (-3.12,-3.67)→(2.64,0.43) and on. Raise the far half slightly |
| Pattern clip on the page, (x,z) | (-3.40,-3.56) (0.99,-0.69) (1.16,1.35) (0.59,2.73) (-0.76,5.07) (-5.96,1.15) | - | close along the page's left edge |
| Big book, centre (3.47, z 1.07) | base y=0 (it sinks through the page; raise by 0.18 if physical) | w 3.61, depth 6.03, h 1.07 | yaw 14.7°. Rounded spine bulges about 0.3 left |
| Set square, right-angle corner (2.28,1.17,1.09) | 60° corner (5.13,1.17,-0.79), apex (-0.68,3.61,-3.40) | legs 3.41 and 5.91, thickness 0.1 | yaw 33.4°, tilt 24.4° about the short leg. **At 22.8° it touches** the dodecahedron edge BC (apex (-0.72,3.46,-3.46), apex error 9 px) |
| ...finger hole | (2.79, 2.0, -0.31) *(est. height, project onto plate)* | diameter 0.45 | |
| Dodecahedron, regular, face down | centre x -1.09, z -3.24 | edge 1.40, height 3.12 | yaw -9.9° from "a top edge faces the viewer" |
| Vessel | x -4.57, z -3.85 | h 2.32, foot r 0.89, rim r 1.48 | light box from (-4.1,2.5,-2.7) to (-2.95,3.7,-3.75); packet corners (-4.79,3.4,-4.07) (-4.27,3.4,-3.25) (-5.84,2.5,-3.65) *(heights est.)* |
| Small book, gutter foot (4.82,0.18,-4.05) | wing tips (3.30,-4.07) and (6.24,-3.80) as (x,z) | h 2.40, wings 1.51, 1.44 | almost flat open; page fans add the V, about 0.5 thick each |
| Bottle | x 4.43, z 5.58 | h 4.93; body r 0.88 to y 2.95; neck r 0.37, y 3.67..4.44; cork r 0.28 | upright |
| Glass | x 3.40, z 6.33 | h 1.33, r 0.50 | thick base 0.2 |
| Plant pot | x -4.35, z 5.50 | h 1.39, base r 0.74, rim r 1.27 | |
| ...cactus / aloe | (-5.17,1.5,5.28) / (-4.06,1.7,4.27) | r 0.88 / leaves 1.5..2.3 | *(heights est.)* |
| JOB booklet | x -3.12, z 6.25 | 0.97 x 1.85 x 0.21 | yaw -42.6° |

**Reptiles** (nose; mid-back; tail tip). y is the supporting surface; add about 0.35 for the back.

| | Nose | Mid | Tail | Feet |
|---|---|---|---|---|
| R1 | -1.42,.18,4.75 | -1.54,.18,3.74 | -2.36,.18,2.40 | LF -2.34,0,4.54 |
| R2 | .58,.40,3.08 | -.23,.18,4.04 | -.77,.18,4.99 | RF .75,.18,3.94; RH .02,.18,4.80 |
| R3 | 3.28,1.07,2.30 | 2.07,1.07,3.07 | 1.11,.18,3.21 | LF 2.56,1.07,2.09; RF 2.72,1.07,3.29; RH 1.79,.18,3.58 |
| R4 | 2.92,1.07,-.53 | 3.82,1.07,.63 | 3.98,1.07,2.33 | LF 3.04,1.07,.78; RF 3.43,1.07,-.76; LH 3.51,1.07,1.43; RH 4.36,1.07,.73 |
| R5 | .73,2.83,-2.29 | 1.57,2.31,-1.46 | 2.51,1.67,-.38 | LF .64,2.53,-1.44; RF 1.74,2.63,-2.43; LH 1.45,1.89,-.28; RH 2.41,1.94,-1.05 |
| R6 | -2.34,3.90,-3.46 | -1.17,3.12,-3.39 | .30,3.12,-2.64 | LF -2.03,3.12,-2.64; RF -1.57,3.12,-4.12; LH -.93,3.12,-2.64 |
| R7 | -5.31,1.40,-2.55 | -4.85,2.32,-3.58 | -4.31,3.0,-4.19 | RF -5.62,2.32,-3.05; LF -4.51,2.32,-2.64; LH -4.10,2.32,-3.29 |
| R8 | -4.24,.18,-.43 | -4.61,.18,-2.04 | -5.34,0,-3.24 | RF -4.79,.18,-.47; RH -5.15,0,-2.02; LH -3.72,.18,-2.26 |

Puff centre (-2.84,4.35,-3.57), about 0.85 wide.

**Circuit**, closed, 29 points, length 33.3. The last leg back to the start runs *through the flat tiling*:

```
(-2.36,.18,2.40)(-1.54,.18,3.74)(-1.42,.18,4.75)(-.77,.18,4.99)(-.23,.18,4.04)(.58,.18,2.88)(1.11,.18,3.21)(1.79,.18,3.20)
(1.95,.70,3.10)(2.20,1.07,3.00)(3.28,1.07,2.30)(3.98,1.07,2.33)(3.82,1.07,.63)(2.92,1.07,-.53)(2.51,1.67,-.38)(1.57,2.31,-1.46)
(.73,2.83,-2.29)(.30,3.12,-2.64)(-1.17,3.12,-3.39)(-2.20,3.12,-3.75)(-2.97,3.65,-3.74)(-4.20,2.75,-3.40)(-4.85,2.45,-3.58)
(-5.25,2.32,-2.65)(-5.75,1.10,-2.90)(-5.40,0,-2.95)(-4.61,.18,-2.04)(-4.24,.18,-.43)(-3.40,.18,1.00)
```

Links between visible reptiles (book turn, dodecahedron to light box, vessel to desk) are inferred, not drawn.

### Reprojection error (source px; divide by 10 for % of picture height)

| Object | Points | Median | Max |
|---|---|---|---|
| Page pattern, regular / as-drawn mapping | 17 | 10.5 / 3.3 | 20.7 / 6.7 |
| Dodecahedron | 13 | 10.1 | 22.3 |
| Big book | 6 | 7.2 | 17.5 (hidden back-left corner) |
| JOB booklet | 5 | 2.2 | 4.6 |
| Set square | 3 | 3.9 | 5.7 |
| Small book | 6 | 7.3 | 9.0 |
| **All 50 points** | 50 | **8.1** | **22.3** |
| Bottle, silhouette sides (fitted at r 0.94, before trimming to 0.88) | 7 | 11 | 24 |
| Pot / vessel / glass, sides | 6-7 each | 7 / 5 / 3 | 10 / 11 / 7 |

The sketchbook quad and the reptiles were back-projected from the picture, so their error is zero **by
construction**. That is not evidence for the camera; reptile depths depend on the assumed surface heights.

### What does not fit

1. **Dodecahedron**: the print shows its top face too narrow and its body too tall for this camera. Keep it regular, or
   scale it 1.11 in y and 0.78 in z (x -1.07, z -2.84, yaw -10.7°): median 4.7, max 11.4 px. The top then rises to
   3.48, so the set square, R6 and the puff would have to rise too.
2. **Sketchbook**: a true rectangle misses its near corner by 47 px, so use the quad.
3. **Page pattern** wants a steeper view than anything standing on it; use the as-drawn mapping.
4. **Bottle** leans outward about 3° on screen; the print has it plumb. Keep it upright in the world.
5. **Round rims** come out rounder than drawn: ellipse ratio about 0.71 here, 0.55..0.62 in the print.
6. **Set square** clears the dodecahedron edge by 0.13 at the fitted tilt; 22.8° closes it.
7. **Cards, packet, cactus and leaves**: heights are estimates; tune them against the 2D points in section 3.
