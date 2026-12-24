# The Missing Figure

**A third-person game in the world of M. C. Escher’s prints**  
*Build prompt for Eyal and the coding agent working in his [eacp](https://github.com/eyalamirmusic/eacp) project*

> **Progress as of 24 December 2026: work is paused.** The court (*Relativity*), the book stair, the desk (*Reptiles*), the canal with its bridge puzzle and the fields (*Day and Night*) are joined into one loop. See [Progress](#progress) at the end for what works, what is unfinished and how to resume.

Build a continuous, explorable 3D world in which the player can stand inside a particular Escher print, recognize it from the arrangement of the smallest everyday things, then walk somewhere the paper could never show.

**The first playable frame is *Relativity*. You are the figure at the bottom of the stairs.**

At first you might think the image is still. Then one of the two people on the upper flight takes a step. The other walks in the same direction. One is going up and the other is going down. In a sideways garden on the right, two people go on eating. You take a step. The view shifts just enough to reveal the underside of the stair overhead.

There is no introduction. Leave the player time to see it.

## What takes precedence

1. **Fidelity to the individual prints.** Reconstruct the composition, proportion, viewpoint, handling of light, exact kind of mark, domestic detail and human behavior of each work. Let a player familiar with Escher recognize *which print* they have entered without a title or explanation.
2. **Coherence in motion.** At a particular vantage the composition should come together with extraordinary precision. Away from it the space can read differently. Every reachable angle must disclose a complete world with a comprehensible local rule.
3. **The player is part of the puzzle.** Where you go determines what you become. Your body, its position, its dimensionality or its orientation completes something already latent in the image.
4. **Freedom.** People can roam, follow a creature, abandon an experiment and return from another direction. Solving changes the geography. Every major district has an approach independent of its local puzzle.

When a new mechanic would damage a familiar composition, move the mechanic beyond an arch, around a page edge or onto the back of a structure. Preserve the print. Keep the places between the prints under the same artistic discipline.

Work in the repository. Inspect the checkout, briefly state how you will build the first playable section, then implement, run, capture and refine it. The working title, puzzles, controls, routes and production order below are design proposals. Tune them in play while preserving the four priorities above. Start by proving the two most demanding qualities together, a faithful image and the freedom to step inside it.

## 1 · How to look at the references

Each linked **title opens the artwork itself**. The adjacent museum link supplies context and a second way to see it. Look at the actual images before modeling. If an image host is unavailable, try the museum page. If both fail, flag the missing reference and keep that study provisional. Use the links for reference only. Construct the playable geometry, creatures, drawings and shading in the game. Keep the build independent of remote images.

For every work, save a reproducible camera position, projection, player pose, arrangement of inhabitants and lighting state. Call this the **reference view**. It is an ordinary attainable view of the live world. You can walk into it, leave it, look behind you and come back. Allow a player to compose the view again voluntarily. Never take the camera away to force the resemblance.

### The first four studies

| Open the original | What to reconstruct |
| --- | --- |
| [Relativity · 1953](https://www.escherinhetpaleis.nl/_next/image?q=75&url=https%3A%2F%2Fstoragezoomaprd.blob.core.windows.net%2Fescher-production-silverstripe-assets-public%2FUploads%2FMasterpiece%2F389-relativiteit.webp&w=3840) · [Museum](https://www.escherinhetpaleis.nl/en/about-escher/masterpieces/relativity) | Near-square architectural composition, the triangular arrangement of flights, three directions of gravity and bright glimpses of ordinary outdoor life. Study the July lithograph, including the hatching on the undersides of the stairs. |
| [Reptiles · 1943](https://www.escherinhetpaleis.nl/_next/image?q=75&url=https%3A%2F%2Fstoragezoomaprd.blob.core.windows.net%2Fescher-production-silverstripe-assets-public%2FUploads%2FMasterpiece%2F327-reptielen.webp&w=3840) · [Museum](https://www.escherinhetpaleis.nl/en/about-escher/masterpieces/reptiles) | The entire diagonal desktop still life. Follow the changing silhouette, texture, scale and contact shadow as an animal leaves the page, makes a circuit and reenters it. |
| [Metamorphosis II · 1939–40](https://www.escherinhetpaleis.nl/_next/image?q=75&url=https%3A%2F%2Fstoragezoomaprd.blob.core.windows.net%2Fescher-production-silverstripe-assets-public%2FUploads%2FMasterpiece%2F320-metamorphose-ii.webp&w=3840) · [Museum](https://www.escherinhetpaleis.nl/en/about-escher/masterpieces/metamorphose-ii) | Read the long strip across its full length. See how checkerboard, reptiles, hexagons, insects, fish, birds, cubes, town, chessboard and letters can share edges. The enlarged bands in the museum image are details of one continuous work. |
| [Day and Night · 1938](https://www.escherinhetpaleis.nl/_next/image?q=75&url=https%3A%2F%2Fstoragezoomaprd.blob.core.windows.net%2Fescher-production-silverstripe-assets-public%2FUploads%2FMasterpiece%2F303-dag-en-nacht.webp&w=3840) · [Museum](https://www.escherinhetpaleis.nl/en/about-escher/masterpieces/day-and-night) | Preserve both river bends, the two towns low in the image, the small windmills, the field boundaries and the opposed flights. Follow the dark birds toward the pale left and the white birds toward the dark right. |

### The emotional register

The word is **objective**. Draw the impossible with the care one would give an architectural survey or a specimen. Nobody in this world performs astonishment. The person carrying a tray has a practical reason to be on that stair. People read, garden, sit in pairs, lean over a railing and go home. Let them finish those actions when the camera is elsewhere.

Keep the world clean, dark and black and white. In a dark interior, give the eye plenty of bare paper in a doorway. In a bright composition, allow the picture to breathe. Preserve the actual distribution of light and dark in each work. Handle the originally colored works, including *Möbius Strip II*, *Circle Limit III* and *Metamorphosis II*, by assigning deliberate gray values and separate hatch directions to their inks. Preserve every figure–ground distinction. Avoid an automatic desaturation that merges adjacent shapes.

Resist gothic scenery, ruined temples, atmospheric mist, dramatic spotlights, glowing outlines, magical dust, modern lens effects, generic cartoon contours and ornamental symbols. The strangeness comes from having enough precise visual evidence to be certain of two incompatible things at once.

### Make the marks describe the material

- **Lithograph.** Build smooth fields of tone from fine, uneven granular deposits. Use directional linework where the print uses it. A stone vault has broad modeled shade and the squaring of masonry. Skin has softer transitions. The tiny scales on a solid reptile catch individual flecks of light. A glass is described largely by what is left unmarked.
- **Woodcut.** Design the black and white masses first. Carve light into solid black with tapered cuts. Let the width and spacing of the cuts turn a wing or articulate the slope of a field. Preserve crisp interlocking silhouettes all the way into the distance.
- **Value and edge.** Reserve the deepest blacks for the shapes that anchor that particular print. Separate planes with the narrowest change of value that works. At the same distance, a rail against daylight may be nearly solid black while the edge of a pale stone against another stone may nearly disappear.
- **Motion.** Attach hatch paths to the local form and grain to stable coordinates. When a forearm rotates, its marks travel with it. When it flattens, those marks converge into the flat design. Filter fine lines into their average tone before they shimmer. A stationary frame must settle completely.
- **Composition.** Give the source print its proper proportions. On a widescreen display, first fit the complete near-square *Relativity* composition inside the view, then build restrained lateral continuations. Preserve the top rail and bottom foot. Never stretch a print to fill the monitor. Exclude paper borders, collector marks and signatures from the scenery.

## 2 · The first two places

### Relativity — enter as the lowest walker

Block the scene from the image outward. Set up a crop of the printed area. Mark these relationships before deciding the dimensions of a single step.

- A walker seen from behind rises from just right of bottom center. The foreground rail climbs diagonally from the lower edge into the middle. This is the player. Give them the same unremarkable clothing, rounded blank head, proportions and tonal weight as their neighbors.
- A nearly horizontal stair runs across the upper part of the picture. Preserve the opposing use of its steps by two people moving in the same screen direction. Model the thin rail, alternating pale tread ends and the dark arch underneath.
- The long flight from the right and the descending diagonal on the left enclose an irregular triangle of open space. Leave room for the smaller flights and the figure seated near the center. The darkness behind a landing is as carefully shaped as the landing.
- Keep the pale paired openings and walking couple high on the left, the seated diners in the sideways garden low on the right, the planter and projecting rail at the lower right, and the dark foreshortened door low on the left. Match the relative sizes of the gardens and the masonry.
- Establish three mutually perpendicular local down directions. Give the inhabitants a consistent relationship to the floors, garden soil, furniture and crockery of their own world. On a shared stair, a tread for one person can be a riser for another. Count and place the figures from the reference at the opening instant. The player takes an existing place in this arrangement.

Start wide enough to read the whole print. On movement, let the follow distance shorten at the pace of the walk. From the initial landing, the player can widen the composition again with the study control. An orbit from the top must reveal solid architecture, the backs of the garden walls and working doors.

Provide three routes immediately. Follow the diners’ attendant toward the garden. Take the low doorway toward the mill. Or follow a reader past a balustrade to the back of the seated figure’s book. Around the far side of a return, where the masonry already curves, a continuous path can carry the player into another gravity frame. The inhabitants keep their own directions.

**First transition.** From the landing, the parallel edges of a flight and the layered edges of the open book coincide. Walk beside them. The stone risers gradually acquire the fine stratification of paper. The newel turns into the rounded end of a binding. By the time you come around it the flight is the fore-edge of a book on a desk. Glance back between the leaves and the original stair remains visible. Keep the change reversible, including halfway through. The transformation takes place in the walk.

### Reptiles — the tabletop must be a complete still life

Find the view looking obliquely down at the desk. Place the open patterned page diagonally through the lower middle. Balance the cactus and pointed leaves in their pot at lower left against the stoppered bottle and small glass at lower right. Set the thick book and dark triangular set square on the right, the little open book high on the right, the faceted dodecahedron above the page and the vessel of small objects high on the left. Match the original tonal intervals between pale paper, dark book cover and softly mottled desktop. The depth of a book, the thickness of its pages and the weight of the bottle matter as much as the creature.

Trace a complete circuit. At the bottom of the page a pale flat figure acquires a rounded snout, planted feet, scales and weight. It climbs the book, scrambles up the inclined set square, rests on the polyhedron, passes the vessel and sinks into the page again on the left. Retain the little puff at the high point with the same matter-of-fact restraint as a line on paper. Show several stages of the circuit simultaneously. Each creature moves at its own unhurried pace.

Let the player join the circuit at any point they can reach. The walking figure’s hands touch the surface, the back lowers, a seam extends into a tail and a slight fork in a cuff line reappears as the shape of two scales on the left forefoot. Use that quiet correspondence to keep track of the player. Let a player stand with the forefeet still solid and the hindquarters already in the tessellation. They can reverse there.

The patterned page is a traversable surface. When flat, move along its tiling and take a free place in the pattern. As an animal rises, let the adjacent contours resolve in the same order as in the print. Keep the broad lit paper blank where the original leaves it blank.

**Second transition.** The margin beyond the page continues past the edge of the still life. Drawn borders deepen into the masonry courses of a canal. Beyond a turn, the paper is large enough to form a retaining wall. This is where an original puzzle can grow without changing the objects on the desk.

## 3 · An original passage between the prints — The missing span

This passage belongs beyond the tabletop, outside both reference views. Use it to teach a new interaction. Never label it as an Escher work.

### 1. Give the canal a shape

The canal turns around a narrow stone pier. At the bend a staircase on the opposite bank descends into empty air. Its lowest tread is worn smooth. On the near bank, a wall is tiled with reptiles. One is missing. A sliver of light falls through the opening.

Place a flexible patterned panel along the canal lip. Its obvious face looks out over the water. A narrow stone spur to one side lets the player approach that face safely. The reverse faces a service ledge on land. A path around the canal and the mill already reaches the far stair from above. Connect it back to the low door in *Relativity*. A player can ignore the puzzle, find the other end of the missing span and come back.

### 2. Become the right kind of mark

Offer both approaches. The page from *Reptiles* brings the player onto the pier as a lizard. On the mill approach, pavement joints change into scales and the walking figure lowers into the same form. A solid lizard can climb the stone relief. As the relief shallows, its shadow closes up and the animal becomes a black ink silhouette.

A narrow paper margin runs along both faces, over the rolled top and past the opening. The flat lizard can follow that margin and enter adjacent open cells. Use a tiny raised ink edge and a restrained shift of framing near a grazing view to keep the body legible.

### 3. Make the first attempt informative

The missing reptile is a real cutout through the flexible panel. Place the cutout immediately beside the margin on both faces. Design an unmistakably asymmetric silhouette with a hooked tail and one bent foreleg.

An approach from the obvious side almost works. As the head settles into the notch, the tail falls on the wrong side of a neighboring animal. Let it rest there while the player examines the mismatch. Rotating in the plane cannot fit a reflected silhouette. Never flash a failure symbol.

A line of ants disappears around the rolled top edge. Following them takes the lizard continuously around that edge and onto the back of the same sheet. Its left forefoot stays its left forefoot. The opening, viewed from the reverse face, has the correct handedness. Through the hole you can now see the worn step across the water. A player who first approached from the garden may discover this side first. Honor that shortcut.

Make the difference between turning the camera and carrying the body around the sheet physically obvious. Orbiting reveals the answer. Traversing the curl changes which face the player occupies.

### 4. Let the player print the bridge

Approach the reverse opening headfirst. As the contours come into agreement, ease the body into registration. Accept generous position and heading tolerances. Show the last few millimeters closing by letting daylight narrow around the toes. Allow a retreat until the final press. A deliberate forward movement into the final notch, or the contextual press action, completes the impression. No precision aiming or waiting.

The tail joins two loose ends of a black line. Follow the consequence in this order, within a single continuous view.

1. A crease runs from the tip of the tail along the row of interlocking backs. The line was present on the wall from the beginning.
2. The panel pivots out over the water along its bottom edge like a leaf of a book. Carry the lizard on its upper face. Place the hinge so the reverse face turns upward. Keep the fixed side margins and the towpath clear.
3. Alternate rows rise and settle into treads. The far edge meets the worn step across the canal. The lizard peels free from its own impression, leaving a permanent black shape in the paper.
4. The next row of scales straightens into paving joints. The player walks upright again. A familiar attendant from the garden takes the new route with a tray.

Give the moving panel actual thickness, a clean hinge, supports and a finished underside. Build the final stair profile backward from the two landings. Use a folded strip with enough developed length to accommodate each rise and run. Carry the avatar by its local contact coordinates throughout the fold. Keep the camera movable. Offer a reduced-motion setting that shortens the fold and preserves the same spatial result.

### 5. Reward the second look

From the bridge, the black reptiles form the steps. From the towpath, the white spaces between them have gained depth and become the undersides of birds with spread wings. Their wings are the brackets carrying the steps. Design that shared boundary first. A white bird’s shoulder must already be visible as the bend in a black reptile’s flank before the fold.

Under the last tread on the far bank, a new recessed landing leads to the **underside of the garden**, a small area that previously had no entrance. There, one white bird peels free of the relief and glides into the distant fields. Its absence leaves a small, impeccably finished arch. This is the first suggestion of the next journey.

The player has earned a shortcut, new terrain and a new understanding of a familiar shape. Keep the long route intact. The attendant can now be seen from underneath crossing the canal.

## 4 · Grow the world across the other works

Build the places below into the same geography. The first paragraph of each entry identifies what matters in the image. The second proposes an interaction and a lasting change outside its defining view. Preserve this distinction in production.

### The fields · Metamorphosis II and Day and Night

Use the [long strip](https://www.escherinhetpaleis.nl/_next/image?q=75&url=https%3A%2F%2Fstoragezoomaprd.blob.core.windows.net%2Fescher-production-silverstripe-assets-public%2FUploads%2FMasterpiece%2F320-metamorphose-ii.webp&w=3840) as the model for changing meaning across distance. Use the [paired rivers](https://www.escherinhetpaleis.nl/_next/image?q=75&url=https%3A%2F%2Fstoragezoomaprd.blob.core.windows.net%2Fescher-production-silverstripe-assets-public%2FUploads%2FMasterpiece%2F303-dag-en-nacht.webp&w=3840) as the destination. Follow a white wing out of the bridge district and let its feathers lengthen into the striped furrows of the near fields. The rivers should be recognizable from their banks before the full high view is visible.

On the ridge a field tapers to a beak. The player's arms extend into the dark wings of a bird. Fly left with the black birds, then land through a gap in the pale fields. Travel through the adjoining tile as its white counterpart and rise with the returning flock. The two paths enclose a previously shapeless piece of sky. It acquires banks, becomes a tributary on the map and provides a water route to the mill. A player can always land early and walk along a dike.

### [Waterfall · 1961](https://www.escherinhetpaleis.nl/_next/image?q=75&url=https%3A%2F%2Fstoragezoomaprd.blob.core.windows.net%2Fescher-production-silverstripe-assets-public%2FUploads%2FMasterpiece%2F439-waterval.webp&w=1920) · [Museum](https://www.escherinhetpaleis.nl/en/about-escher/masterpieces/waterfall)

Match the two unequal tower assemblies, distinct polyhedra, long pale terraces in the distance, dark wheel house, zigzag watercourse, foreground growths like enlarged moss and the quiet domestic terrace to the right. Keep the falling water narrow and almost linear. A spectator following the water should find no single bend at which the impossible is announced.

From the mill path, enter the patterned current as a slender dark fish. At a fork, watch an ordinary leaf come past a second time. Follow its path through the entire circuit and turn into the mill’s return gutter from upstream. Your wake completes an interrupted spiral on the wheel hub. The wheel’s dry return side unfolds into a walkable stair up to the rooftops. Keep the original flow running and allow the player to leave at any basin.

### [Ascending and Descending · 1960](https://www.escherinhetpaleis.nl/_next/image?q=75&url=https%3A%2F%2Fstoragezoomaprd.blob.core.windows.net%2Fescher-production-silverstripe-assets-public%2FUploads%2FImageBlock%2Fklimmen-en-dalen_cat435-e1652961353984.jpg&w=2048) · [Museum](https://www.escherinhetpaleis.nl/en/about-escher/escher-today/ascending-and-descending)

Preserve the elevated diagonal view, square inner void, tiled hipped roof at one end, narrow belfry at the other, two opposed files of walkers and the isolated observers below. The ordinary stairs and open arcades underneath give the rooftop paradox its credibility. Keep the pale empty expanse around the mass.

Become one of the walkers. A break in each file passes the same window at a different height. Walk with either file and step aside at the window. Seen from below, you occupy the empty place between them. A landing projects from the shared sill to the bell tower. Walkers continue their circuit. Side exits and places to rest remain available on every lap.

### [Möbius Strip II · 1963](https://www.escherinhetpaleis.nl/_next/image?q=75&url=https%3A%2F%2Fstoragezoomaprd.blob.core.windows.net%2Fescher-production-silverstripe-assets-public%2FUploads%2FMasterpiece%2F441-band-van-mobius-ii-1.jpg&w=1920) · [Museum](https://www.escherinhetpaleis.nl/en/about-escher/masterpieces/mobius-strip-ii)

Reconstruct the upright figure eight, open squared lattice, delicate edge hatching and heavy segmented bodies wrapping over its apparent inside and outside. Keep the background nearly empty. Use the contrast between the dark abdomen and the lighter lattice to retain the separation originally supplied by the colored inks.

The railing of the bell tower becomes the lattice. Walk onto it as an ant. A small chipped crossbar is visible beside a broken spur. Follow the center line for one circuit and arrive at the same crossbar with the local transverse direction reversed. Walk to the spur from this orientation to connect the tower to the underside of the garden. A second full circuit restores the starting frame. The player can reverse at every step.

### [Convex and Concave · 1955](https://www.escherinhetpaleis.nl/_next/image?q=75&url=https%3A%2F%2Fstoragezoomaprd.blob.core.windows.net%2Fescher-production-silverstripe-assets-public%2FUploads%2FMasterpiece%2F399-hol-en-bol.webp&w=3840) · [Museum](https://www.escherinhetpaleis.nl/en/about-escher/masterpieces/convex-and-concave)

Study the competing readings of the paired vaults, stairs and columns. Keep the shell low in the center, ladders at the sides, suspended patterned cloth and small people in the windows. Their placement argues for different interpretations of depth.

Approach the central shell along the top of a stair. Follow its fluted edge over a lip as a lizard. On the other side the surface cradles you like a bowl. Occupy the small hollow between the two readings and the patterned cloth rolls down into a traversable surface connecting the vaults to the gallery. Both approaches remain solid when the camera moves.

### [Three Worlds · 1955](https://api.nga.gov/iiif/7faea3bb-ce83-4c60-ac0f-00be13b4df4c/full/%21800%2C800/0/default.jpg) · [Museum](https://www.escherinhetpaleis.nl/en/about-escher/masterpieces/three-worlds)

Fill the frame with the pond. Three dark trunks descend from the upper edge as reflections, leaves lie sharply on the surface, and the fish is barely visible below it. Avoid a horizon line. Give the submerged fish the softest edges and the floating leaves the sharpest.

A pale leaf carries the player’s printed outline. Drift it over a fork in a reflected branch. As the leaf turns, the outline underneath resolves into the fish. Swim along the submerged counterpart of the branch to where it meets the bank. That bank now has a root stair running beneath the water to the circular basin. The trees, leaves and fish all exist simultaneously. Moving the camera alone never moves the leaf.

### [Circle Limit III · 1959](https://api.nga.gov/iiif/61013722-d236-440e-99c5-0d8390bf81d8/full/%21800%2C800/0/default.jpg) · [Museum](https://www.nga.gov/artworks/61280-circle-limit-iii)

Preserve the circular boundary, interlocked fins, pale stripes, star-like meeting points and extraordinary increase in density toward the rim. Separate the original ink families by value and by the direction of the marks inside each fin.

Enter as one of the fish. From the bank, the successive fish appear smaller. From inside the current, each neighbor is comparable to you in size. Follow the pale stripe through a diminishing family of fish, then leave at a marked three-way junction and return along another family. The completed line on the map becomes a channel to the harbor. The mathematical boundary is never a destination the player has to reach.

### [Print Gallery · 1956](https://www.escherinhetpaleis.nl/_next/image?q=75&url=https%3A%2F%2Fstoragezoomaprd.blob.core.windows.net%2Fescher-production-silverstripe-assets-public%2FUploads%2FMasterpiece%2F410-prentententoonstelling.webp&w=3840) · [Museum](https://www.escherinhetpaleis.nl/en/about-escher/masterpieces/print-gallery)

Keep the large observer low on the left, the harbor and ship, the sweeping distortion of the window bars, the rising mass of houses on the right, the gallery folded back into the street and the quiet unprinted center. Protect that center from icons, effects and explanation.

Walk the quay into the building whose print you were just looking at. Through the glass, see your own smaller movement at the same instant. Follow the bending mullion until it becomes the frame of the picture in front of the visitor. Step into the visitor’s position. A street in the print now ends at the actual gallery entrance, giving a second route home. Show the bridge in every visible version of the harbor if the player has built it.

### [Drawing Hands · 1948](https://api.nga.gov/iiif/23668001-95b1-4dec-a91d-eb302249918e/full/%21800%2C800/0/default.jpg) · [Museum](https://www.escherinhetpaleis.nl/en/about-escher/masterpieces/drawing-hands)

Keep the angled sheet, four fastenings, fine cuff outlines, convincing anatomy, pencil grips and soft, heavy cast shadows. The most important few centimeters are the transition from a nearly empty cuff outline into a wrist with tendons, weight and volume.

The figure shrinks into a stroke on a cuff. Follow the line toward the wrist until the controllable body is the hand. Guide its pencil along the incomplete edge of the other sleeve. That hand gains the volume to draw the edge under your own wrist. When the two strokes meet, they become opposite rails of a physical connection between the desk and the gallery. Let the player inspect this bridge from underneath.

### [Hand with Reflecting Sphere · 1935](https://www.escherinhetpaleis.nl/_next/image?q=75&url=https%3A%2F%2Fstoragezoomaprd.blob.core.windows.net%2Fescher-production-silverstripe-assets-public%2FUploads%2FMasterpiece%2F268-hand-met-spiegelende-bol-zelfportret-in-bolspiegel.webp&w=1920) · [Museum](https://www.escherinhetpaleis.nl/en/about-escher/masterpieces/hand-with-reflecting-sphere)

Preserve the large supporting hand, near-circular boundary, bowed bookshelves at the left, far window, chairs, ceiling and extraordinary enlargement of the fingers near the glass. Let the hand carry the weight. The reflected room should have the mundane specificity of a real study.

Here the player assumes the role of the printmaker. Seat an original, unnamed artist with the sphere in hand. Keep the player present in third person through the reflection as the camera comes close. The room curves around the observer. There, on the desk behind the seated figure, is the page from *Reptiles*. On its surface is the route the player actually took.

Lean to see between the reflected fingers. An apparent white nick on one finger is the fork in the opening walker’s cuff, now a tiny stair. Bring it over the reflected edge of the page. The reflection closes the last gap in the map, a new banister appears in the first court and the small walker there takes one step. Lower the sphere. The player can get up, walk back into the world and use that very banister.

This encounter can be discovered from the gallery or from the desk. It works with an incomplete map. Leave the missing connections visible as unprinted paper. The player can return at any time and see what else has appeared.

## 5 · One map with several ways home

Build a permanent network first. The connections below work in both directions without solving anything. They describe adjacency, never a required itinerary.

- **The domestic circuit** goes from *Relativity* through the reading landing to *Reptiles*, along the page margin to the canal, around the mill and back through the low door.
- **The landscape circuit** branches from the upper garden into the fields, follows the river to the pond and the basin, then rejoins the mill along the harbor wall. The gallery has a street entrance here.
- **The roof circuit** leaves the court through the vaults, passes the roof procession and the lattice, and returns by the outer gallery stairs. A side passage connects the gallery’s workroom to the drawing table and the study.

Let new routes cross these circuits. A completed print may also disclose a place that did not exist before. The bridge, its inhabited underside, the mill stair and the route through the reflection should make the geography feel materially different.

Open the map by pulling back from the player’s present contour. Render an evolving black-and-white print generated from the actual connections. Keep the player’s location as a small break in a line matching their current silhouette. Use the tail-shaped crease for the canal crossing. The same line should appear in the architecture, the map and the printmaker’s reflected page.

The player should be able to tell a known route from a possible one by following the ink. Let an unfinished contour suggest a possibility. Leave genuinely undiscovered paper empty. No percentages, padlocks, currency, quest pins or checklist. Closing the map returns to the exact pose and camera. A solved connection persists on revisit and reload. An unfinished puzzle is safe to leave at any point.

## 6 · How it feels to control

Keep the same small set of verbs throughout. Default to desktop keyboard and mouse with equivalent gamepad control. Respect the project’s existing input conventions if available.

| Intention | Keyboard and mouse | Controller | Behavior |
| --- | --- | --- | --- |
| Travel | W A S D | Left stick | Walk, crawl, glide, swim or follow a line according to the current surface. |
| Look | Mouse | Right stick | Orbit freely around the controlled body. Maintain a useful distance through narrow arches. |
| Study | Hold right mouse button, wheel to adjust distance | Hold left trigger, adjust with right stick vertically | Widen toward the whole composition or lean closer to a particular mark. Release smoothly. |
| Touch or settle | E | South face button | Press into a shape, rest on a sill, hold a pencil or lift a sphere. Let posture explain the opportunity. |
| View the print | M | View button | Open and close the evolving map. |
| Retreat | Reverse movement, or Escape for pause options | Reverse stick, or Menu | Back out of an unfinished action. Include a return to the last grounded position for recovery. |

There is no transformation menu. Steer into the next form by choosing a surface. Put transitions in stretches long enough to turn around. Preserve the direction of travel under held input. As gravity changes, carry the player’s frame along the surface and ease camera roll separately. Offer reduced roll, adjustable sensitivity and a voluntary recenter. Keep third-person visibility through the reflection, the map and the flat sections.

Give each form a convincing gait. A walker transfers weight and plants the foot. A lizard braces on diagonally opposite limbs, spine bending through the shoulders and hips. An ant grips the narrow bars with alternating groups of three legs. A bird folds its wings before the wing edges settle into field boundaries. A fish turns through its whole length. Between forms, align the parts that share outlines. Avoid a dissolve, burst of light, instant mesh swap or rubbery interpolation of unrelated vertices.

## 7 · Engineering the impossible in eacp

Use [eyalamirmusic/eacp](https://github.com/eyalamirmusic/eacp) as the application and graphics foundation. Read the project’s instructions, [consumer guide](https://github.com/eyalamirmusic/eacp/blob/develop/Docs/Consuming.md), [GPU guide](https://github.com/eyalamirmusic/eacp/blob/develop/Lib/eacp/GPU/README.md) and relevant [GPU examples](https://github.com/eyalamirmusic/eacp/tree/develop/Apps/GPU). The checkout in front of you takes precedence if the API has changed.

- **Bring-up.** Reuse an existing application target if present. For a new standalone consumer, follow the C++20 and CMake 3.31+ setup in the guide. Use the local eacp checkout if supplied, otherwise pin a tested revision. Check `EACP_HAS_GPU` after package discovery. Use `eacp_add_app`, link the needed modules including `eacp-gpu`, and keep the world simulation testable separately. Start with a depth-tested lit stair and a working orbit before building a general engine.
- **Rendering.** Follow the actual `GPUView`, `Frame`, render pass and typed C++ `ShaderProgram` examples. Use ordinary opaque meshes for most of the world. Give surfaces authored tone ranges, a local direction field for marks, surface coordinates and a medium. Render a clean grayscale value pass first. Add selective creases, lit grain, cut lines and hatching. Compare the passes separately. Keep UI out of the image by default.
- **Spatial continuity.** Build ordinary solids wherever possible. Use connected local coordinate systems where a single Euclidean model would contradict the print. For a loop stair, construct ascending runs in adjoining local spaces and connect the final landing to the first. Look through that join from both sides. Transform position, orientation, movement, local down, lighting references and visible geometry using the same mapping. Apply the inverse on retreat. The camera may still be in the earlier space after the avatar crosses. Render the two portions consistently and clip crossing geometry at the actual boundary.
- **Water and recursion.** Carry surface direction and accumulated travel distance continuously across water joins. Track a particular leaf all the way back. For the gallery, render nested views of the same simulation state using a bounded number of offscreen passes. Finish subpixel detail with a stable density of marks. Avoid a conspicuous black rectangle or a second independently running world. Preserve the white center of the source composition.
- **Curvature and scale.** In the circular basin, use a hyperbolic disk for horizontal distances and a local frame centered near the swimmer. A Poincaré disk with line element `ds = 2R |dz| / (1 − |z|²)` is a useful starting point. Recenter before precision degrades. Keep motion, clearance and camera following in local units. For the ribbon identify `(u + 2π, v)` with `(u, −v)`. Transport the contact frame through the twist. Check one and two circuits with an asymmetric test mark.
- **Optics.** Model the reflecting sphere as a convex mirror. Compute a reflected direction from each visible surface point and sample the actual study, including the moving hand and the seated player. Start with a live local cube map, then refine close-range parallax if the fingertips or books slide. If a reflected detail is selectable, resolve the selection through the same reflected direction. Keep distortion specific to the glass or the warped gallery.
- **Transformations.** Author related curves and shared boundaries for each family of shapes. Use the same edge samples for adjacent tiles. Preserve the correspondence from toe to contour and wing to field. Drive shape, contact surface, gait and shading from the same continuous progress along a route. If a panel folds, move its collision and its inhabitants with the rendered surface.
- **Durability.** Save stable identifiers for discovered paths, permanent changes, the player’s surface and form, plus a safe return pose. Commit a new route once. If interrupted during the bridge fold, recover to a complete safe state on one side of the change. Keep old paths valid. Have the map and inhabitants consult the same connections used for traversal.

Target smooth 60 fps at 1080p on the chosen development desktop. Treat that as a profiling goal. Record the actual device, resolution, frame times and costly views. Lower reflection refresh rate and subpixel detail before sacrificing the ink silhouettes or the stability of the camera.

## 8 · Build and judge it in this order

### First milestone — a moving print

Build *Relativity* to the point that a person can press one key, see the lower walker take a step and believe that the print was alive all along. Deliver the whole starting composition, ordinary inhabitants, a shared stair, a playable change of down, an alternate route, free orbit and an unobstructed way home. Spend the first serious art pass here.

### Second milestone — a complete playable circuit

Continue through the book into *Reptiles*. Build the full tabletop, reversible emergence from the page, the optional canal puzzle, both ways around the canal, a working map, persistent change and the return to the original court. Make this small district convincing enough to show without explanation. Test it both with and without solving the puzzle.

### Expansion — one connected work at a time

Extend the fields and mill, then the roof and ribbon, the pond and disk, the gallery and study. Retain the independent approaches in Section 5. Complete a place’s imagery, traversal, return journey and change to the world together. If the session ends partway through, leave a runnable game and state which places are playable. Do not count a backdrop or a text description as a completed district.

### Visual acceptance test for every print

1. **Compare at the same crop.** Set the live reference view beside the museum image at equal size. Mask signatures and margins. Check the outer silhouette, the five largest light and dark shapes, the relationships between at least six chosen landmarks, the horizon or competing axes, and the scale of the figures. Adjust the architecture and camera before adding detail.
2. **Compare at three scales.** At thumbnail size, the distribution of ink should read like the original. At normal size, stair rhythms, furniture, foliage, hands and poses should explain the space. At 200%, marks should follow the form. Inspect any place that looks like smooth gray plastic under a printed texture.
3. **Inspect the first movement.** Record the first ten seconds with no cuts. Watch the nearest foot, distant hatching, railing intersections, cast shadows and moving reflections. Check that no element glides across its support, pops into view or changes tone because the camera turned.
4. **Leave the famous view.** Walk several steps sideways. Stand beneath the central object, inspect its reverse, turn around and return. Include an oblique view in every review. No missing backs, exposed gaps, view-triggered changes of collision or forced camera snaps.
5. **Test recognition without the name.** Show the frame without a caption. If the reaction is only “an Escher-like staircase,” find which specific relationships from *Relativity* are absent. Restore those relationships before inventing more detail.

### Functional acceptance test

- Traverse the starting circuit without touching a puzzle. Abandon the first attempt on both faces of the paper. Approach from the garden first. Finish it, walk both ways across the new span, go beneath it, then reload and verify the map and the attendant’s route.
- Reverse at several intermediate stages of every change in body, gravity and scale. Hold a direction through a join at multiple frame rates. Verify stable orientation and contact, including when the camera crosses separately.
- Follow a leaf for a full water circuit, an ant for two ribbon circuits and the gallery visitor through nested views. Verify that the same persistent change appears wherever that part of the world is visible.
- Report the exact build and run commands, controls, tested platforms, captures, measured performance, known departures from the prints and any remaining work. Include the specific visual mismatch you would fix next. Never claim a visual comparison or test you could not perform.

**The final test**  
Stand still in the opening court after returning from the study. The room is familiar. A person carrying a tray walks past on the far side of a rail that used to be a line on the page. The player knows how to get there.

## Progress

*As of 24 December 2026; work is paused for playing by hand.*

**In one line:** court, book stair, desk, canal, fields and home are one loop; nobody has played or listened to it by hand.

### State of the files

- All 45 test groups passed on the Mac Studio.
- The tests walk the whole loop in one session at 30 and 144 Hz with the bridge puzzle solved, and at 30 Hz without it.

### Run it on the Mac Studio

```sh
cd ~/Code/MissingFigure
build/Apps/MissingFigure/MissingFigure.app/Contents/MacOS/MissingFigure
```

| Option | Effect |
| --- | --- |
| none | The game: starts in the court or resumes the save |
| `--new-game`, `--save <path>`, `--no-save` | Start over, use another save file, or do not save |
| `--view <name>`, `--list` | Open one place without saving, or list them (`relativity`, `reptiles`, `desk`, `canal`, `canal-puzzle-walk`, `canal-garden`, `fields-play`, `play-study`) |
| `--volume <0..1>`, `--mute`, `--reduced-roll` | Sound and horizon settings |

| Action | Keyboard and mouse | Gamepad |
| --- | --- | --- |
| Walk, look | WASD, mouse | Left stick, right stick |
| Study | Hold right mouse button, wheel | Left trigger, right stick |
| Recentre | R | Press right stick |
| Map, pause | M, Escape | View, Menu |
| Step back off a curve | Backspace | East button |
| Interact | E (presses the lizard into the opening; walking on does the same) | South button |

Building, testing and captures are described in `CLAUDE.md`.

### What exists

| Part | State |
| --- | --- |
| *Relativity* court | Playable. 16 people, all three gravities walkable, routes to the mill door, book, garden and shared top stair. A new cove leads to the diners' garden and terrace (view `relativity-terrace`); only the top stair in the third gravity cannot be reached |
| Closed passages | Any number of places can be joined, without a cut: court to canal, court to book stair and desk, desk to canal, canal to fields |
| Book stair | Playable. The treads turn into the pages of the big book, and the person becomes a lizard at its end |
| *Reptiles* desk | Playable as a lizard: the whole circuit, the open tabletop and the page's margin. The eight animals wait for the player, back up on narrow ground and cannot be walked through; the player steps aside for them |
| Canal and mill | Playable, both the long way round and over the built bridge |
| Bridge puzzle | Playable in the canal and in the game, from the first attempt at the front to crossing as a person, with sounds. The built bridge and the bird's flight are saved (`canal.bird-flown`; an old save shows the bird once more). `--reduced-roll` shortens the fold from 7 s to 1.2 s and caps the camera's own turning at 1 rad/s. After the fold the player is a person again within 1.2 m |
| Under the garden | A room under the far bank, open once the bridge is built. One white bird leaves its arch and flies out over the fields |
| Person to lizard | Used on the book stair, the desk and the canal. It follows the player's position, so it runs backwards when they turn round. The lizard is 0.21 at the canal and its shore door and 0.32 at the desk; the size changes only while wholly a person |
| Stairs | The person's hips drop at most 2.2 m/s on ordinary stairs (3.5 before) |
| Camera | Has a lens shift (`CameraView::verticalShift`), carried by `OrbitCamera` and `FollowCamera` but not by `Lib/Journey/MapCamera` |
| The fields (*Day and Night*) | Finished and joined to the game: mill yard, shed, passage, barn, dikes, ridge (study in `docs/studies/day-and-night.md`) |
| Flight | From the ridge as the dark bird, after the dark flock to a bird-shaped gap, through it as the white bird, and home. A/D steer, W climbs, S dives, E lands. One player has both lizard and bird |
| Stream | The sky enclosed on the flight becomes a permanent, saved stream, with a bank walk and a bridge to the mill gate |
| Map, saving, pause | Connected to the game. A save made in mid-air resumes at the take-off line. `Capture --map` pictures the map |
| Ink look | Stone, cloth, scales, paper and clear glass |
| Sound | Connected. Nobody has listened to it |

### Measured

- Checked on macOS only (Mac Studio, M4 Max). The sound library also passed its tests on Linux.
- GPU time at 1920x1080 on 24 December, on a machine busy with other work: `relativity-still` 9.3 ms, `reptiles` 9.9, `canal` 8.5, `desk` 9.9, `fields` 5.9, `fields-play` 6.9. The canal was 6.7 ms before: measure it again on a quiet machine.
- `Capture` holds about 785 MB of resident memory (640 before the fields) and a whole run takes about 2.2 s. All scenes stay loaded, so each new place adds memory.
- The desk's round takes about 4.5 minutes as the lizard, which moves up to 2.5 times faster on open, level desk.
- Court against the print: mean tone 0.525 against 0.526, and 0.80 correlation on a 12x12 brightness grid. This was measured before the round vault, plain walls and lighter stair, and has not been repeated.

### Known departures from the prints

- ***Relativity*:** a railed gallery was added to reach the top stair. Part of it shows at the upper right as a light stair, where the print has a dark ceiling and door.
- ***Reptiles*:** both tails of the lizards leaving the page are within 2% of the picture height of their place (R1, R2). Furthest off are R8 at 5.6%, R4 at 4.6%, R5 at 4.5% and R3 at 2.5%. The print has no single consistent perspective, so some objects sit slightly off. The animals queue behind each other a lot.
- **Bridge:** the steps are bands of paper carrying lizards, not lizard-shaped plates. The player's lizard is wider than the panel's margin, so its tail and a paw stick out over the edge, and it is hard to pick out against the black lizards.

### Not checked

- Playing by hand: mouse, keyboard and gamepad feel, and M and Escape in the real window. Everything so far was walked by tests and looked at in captures.
- Pictures of the bridge puzzle and the bird inside the game. Both were only pictured in the canal's own views.
- All sound: recognisability, balance and footstep loudness.
- Windows, and the game itself on Linux.

### What is left

1. Play the whole loop by hand and listen to it, including the puzzle sounds, the flight and quick turns on stairs.
2. *Waterfall* next, then the other prints of section 4. None is started.
3. Smaller faults:
   - During the crossing an extra pair of wings shows for about half a second.
   - The leading flock is out of frame just after take-off.
   - The stream's coming is mostly out of view in the real flight, and from the ridge it is partly behind the cottage.
   - A stuck test walk once showed a 1 m camera jump on `fields.front`.
   - Swimming in the stream waits for the fish form of *Waterfall*.
   - Routes in the court still drop the person's hips at up to 4.8 m/s.
   - Swinging feet clip step edges by up to 13 cm.
   - A foot or tail shows through a step while changing on the bridge.
   - Desk animals that are backing up overlap by up to 9 cm, and holding forward on the polyhedron can mean 30 s of waiting.
   - The terrace passage beside the platform leaves only 13 cm for the walker's centre.
   - The swung tail of lizard R1 leaves blank paper.
   - Mast lamps in the fields are too large close up.
   - The night spire nearly merges with the river.

One decision: *Metamorphosis II* has no stretch where fields turn into birds (its birds come from fish and become cubes), so the first version of the fields is built from *Day and Night* alone.

### Escher's rights

Escher's work is still under copyright. All geometry, figures and shading here were made from scratch and no scan is in the project. The source is public under the MIT licence, which gives no rights to Escher's work; releasing or selling the game may still need permission from the rights holder.

### Notes for whoever resumes

- `docs/studies/relativity.md` and `docs/studies/reptiles.md` hold the measurements of the two prints. `docs/studies/plumb-house.md` is an unused alternative scene and can be deleted.
- Copy files to the Mac Studio with `rsync -rlpc`, never `-a`: `-a` keeps old edit times and the build then skips changed files.
