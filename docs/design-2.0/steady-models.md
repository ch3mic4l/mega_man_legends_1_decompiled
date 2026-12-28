# Steady models: exact corner positions in the new renderer (plan row P3)

Task m7-steady20a. Option `graphics.steady_models`, label "Steady models", off / on, default off.
Code: `src/pc/features/steady_models.c` (the option, the lookup's switch, a corner's exact place), `src/pc/gpu/vk/gpu_vk.c`
(the vertex fill), `src/pc/gpu/vk/shaders/prim.vert`. Tests: `tests/test_pc_steady.py` (synthetic, `make pc-vk-steady-test`),
`tools/pc/steady_check.py` (the game), `tests/test_steady_check.py` (the tool without the game).
Needs: the exact corners' lookup and the kept frame lists ([precise-lookup.md](precise-lookup.md)), the recording points
([gte-record.md](gte-record.md)), scale N in play ([scale-play.md](scale-play.md)).

## What it does

The game rounds every projected corner down to a whole pixel of the original picture. At 4x a corner therefore still moves in
steps of four window pixels, and edges and textures shake while the camera turns. With the option on, the Vulkan renderer
draws a polygon whose corners all have a projection on record at those corners' exact places.

- **All corners or none.** A polygon is drawn exactly only when every corner has a record that still answers and none is
  saturated. Else every corner keeps its whole pixel. There is never a mix within a polygon.
- **Only the picture at scale.** The vertex carries both places (`Vertex.exact`: x, y, view depth, a set flag). The pass at the
  original size, which textures, palettes and reads use, draws the whole-pixel place: that picture is the original's, pixel for
  pixel. The pass at scale reads the exact place (`prim.vert`). At scale 1 there is one pass, the native one, and the option
  does nothing: On is greyed there ("Needs a resolution above the original"). Smooth edges alone (a picture twice as large) is enough.
- **Nothing 2D moves.** Text, the HUD, menus, sprites and full-screen pictures have no projection on record, so they are
  never asked to move. The clip area and the drawing offset are applied as before (the offset is added to the exact place as
  it is to the whole one). A polygon with a corner whose sum with the offset wraps (R14) stays whole-pixel, counted.
- **Off.** One test per pass (`pc_steady_models_pass`). The lookup is not switched on, no record is kept, the renderer gets no
  exact corner: the same words and pixels as before the feature. With the original renderer and in shadow mode the whole row is
  greyed (the option table's `needs`) ("Needs the High resolution renderer") and reads as off.
- **The game never sees it.** Nothing here writes the game's RAM or a GP0 word; the memory hash of every pass, the hash chain
  and the sound are those of the run with the option off (see "Proof").

## A corner's exact place

The record holds the GTE's own result before rounding and the view coordinates with their fraction
(`PcVertex`). The GTE's result is not the exact projection: it multiplies a limited reciprocal (17 bits, a table of 257
entries) by view coordinates it has already cut to whole numbers. Near the camera that is up to 3 original pixels away from
the true projection, and the error changes from pass to pass as the depth changes: a part of the wobble.

`pc_steady_corner` therefore uses the ideal division, `H * view x / view depth`, in place of the GTE's product: the record's
x plus the difference of the two. It falls back to the record's own x and y (counted as "the GTE's own") when H is not on
record, when the depth is outside 1..65535, when the GTE's division overflowed (at or behind its near limit) or when the GTE
had to clip a view coordinate to 16 bits.

Half a pixel is then taken off x and y. The game cuts a place down to its whole pixel, so on average its corners lie half a
pixel up and left of the exact ones; with the half taken off, an exact polygon lies around its whole-pixel one and not half
a pixel beside the 2D picture.

Saturated: the record's place is not within -1..2 pixels of the packet's word (the GTE clipped the word to -1024..1023, or
the word is not that projection's). The polygon keeps its whole pixels ("clipped" in the counts).

## Shared edges: what was measured, and what is left

Two polygons that share an edge, one drawn exactly and one not, do not have the same edge any more. `steady_check.py`
counts, per pass of the turn, the edges two polygons share (the same two position words) and how far their copies are apart.

| scene (the turn) | exact share of the polygons | edges exact + whole-pixel | their copies apart at 4x (largest, mean) | of them reaching the picture | edges between exact polygons | of them with different places (largest at 4x) |
| --- | --- | --- | --- | --- | --- | --- |
| first ruin, R1, 240 passes | 922 permille | 268 | 22.3 px, 5.2 px | 0 | 128678 | 1398 (6.4 px) |
| first ruin, L1 (the other way), 240 passes | 921 permille | 309 | 18.3 px, 6.2 px | 1 (1.3 px) | 127948 | 1114 (6.7 px) |
| boss room, R1, 240 passes | 964 permille | 264 | 19.0 px, 5.3 px | 0 | 128629 | 1596 (6.2 px) |
| boss room, walking (UP), 100 passes | 956 permille | 271 | 21.4 px, 5.3 px | 0 | 51263 | 825 (5.7 px) |
| town, R1, 100 passes | 979 permille | 909 | 13.1 px, 5.8 px | 0 | 67304 | 110 (8.3 px) |

(Revision c549210b6a; MJS 261223-132126-3a9a23, 261223-132157-ec6f19, 261223-132129-b371bc, 261223-132200-be14b3,
261223-132131-10b402. "Reaching the picture": an end of the edge lies within the 320 x 240 picture or 8 pixels around it.)

**Where the mixed edges lie.** Nearly all of them lie outside the picture whole: the whole-pixel side is a polygon that
leaves the screen far enough for the GTE to clip a corner's word, and its shared edge is out there with it. Of 2021 mixed
edges in the five turns, one reached the picture: in the first ruin's turn the other way, pass 130 of the turn, an edge from
(14, 90) to (68, 90) in original pixels, its copies 1.3 px apart at 4x (a third of an original pixel). `steady_check.py`
prints the `shown` part's arguments for the widest such edge of a run (`its picture: --first K --frames 6 --crop ...`); the
task's report names the picture and what it shows.

**What is done about it: nothing is patched; it is a counted leftover.** About one edge a pass in the ruin and the boss room and nine in
the town have an exact and a whole-pixel copy; one in about two thousand of them is on the picture. The whole-pixel side is a polygon with a saturated corner (a large floor or
wall polygon that leaves the screen: codes 24h, 2Ch, 2Eh "clipped") or one built without a projection (2Ah, 2Ch, 38h "no
record"). A neighbour's rule (draw an exact polygon whole-pixel when a neighbour is whole-pixel) was not built, for two
reasons: the renderer draws in the game's order and would have to hold a pass's polygons back to know the neighbours, and
it would put the wobble back into every polygon next to the screen's edge. The better repair is on the other side and belongs
to the recording points: give a clipped polygon's corners their exact place too (the record has the view coordinates; the
place beyond -1024..1023 is the ideal division's), which removes the "clipped" class whole.

Edges between two exact polygons with different places are two different model corners that the game rounded to the same
pixel (a joint of two model parts, each moved by its own matrix): the original drew them as one edge by accident of rounding.
They are up to 2 original pixels apart, on under 1% of the shared edges.

## Texture coordinates

Not built (the brief's item 4). The picture keeps the original's affine texturing: a texture across an exact polygon is
steady but still bends as on the original.

Perspective-correct texturing would take: (1) the view depth per corner, which the vertex already carries (`a_exact.z`);
(2) `prim.vert` writing `gl_Position.w` = depth (and x, y times it) for exact polygons in the pass at scale, so the
rasteriser interpolates u, v and the colour with perspective; (3) a look at every `flat` and integer-grid input of
`prim.frag` (the texture window, the sprite corners) that assumes affine steps; (4) a rule for quads, which the game sends as
two triangles of one affine map and which then need both triangles' depths consistent; (5) a decision on colours: Gouraud
shading would become perspective-correct too unless marked `noperspective`. The native pass must stay affine in every
case. It is a second option, with its own proof.

## Proof and tools

`tools/pc/steady_check.py` (`docs/commands/pc.md`) runs three scenes (`config/pc_steady_ruin_moments.yaml` with
`--press-file config/pc_play_death.press`: the first ruin from power-on, the player in control; `config/pc_steady_moments.yaml`:
the first ruin's boss room and the town from cards) and after each holds R1: a slow turn of the camera.

- `path`: the original renderer, then Vulkan at 4x with the option off, measured and on. Every pass's RAM, the words at the
  GPU's ports, the hash chain, the sound and the pictures at the original size are equal. Every place the program gave is
  held against the one the tool computes itself from the traced record (its own copy of the GTE's division, tested against
  the runtime's). Printed: the distance of the drawn place from the exact one per corner, off and on; the polygons drawn
  exactly per stage and what is not; the shared edges; the time per pass.
  The traces are held against the turn the tool asked for, not against each other only: the program writes a line at the top
  of every pass of the window and a closing line behind it, and prints at its exit how many polygons it asked about there
  and how many the lookup counted by itself. A trace without its end, a pass or a polygon's line fails the part, also when
  both traces lost the same lines; so does a trace the program could not write whole. A base program that is the program
  under test (the same file or a copy of it) is refused before any run.
- `twins`: the definition under random input. **The same input with the option on gives the same RAM on every pass, the same
  words at the GPU's ports, the same sound and the same picture at the original size as with it off; the only thing that
  may differ is the picture at scale.** (Which pixels of it differ is the synthetic test's matter: there every pixel outside
  the exact polygons is held equal.) With
  `--moments config/pc_scale_play_moments.yaml --press-file config/pc_play_death.press` the same over a shop, talking, the
  START screen, the game over and the title.
- `shown`: the window's own pixels over following passes of the turn; a sheet (the same crop of six following passes, off
  above on) and an animated picture, outside the checkout.
- `flat`: no turn; the window's own pixels at a moment, off and on. A moment named by `--flat` (a menu, the game over, the
  title, or the box of a gauge over the scene) must be the same pixel for pixel: nothing flat moves by any part of a pixel.
- `played` (m7-steady20afix1): what a player does that a turn of the camera does not hold. `config/pc_steady_situations.yaml`
  gives each situation a window of passes, more presses and what the run must show there (its *needs*); one replay per
  card holds several. From power-on (`--press-file config/pc_play_death.press`): the opening, START in the ruin and back,
  the buster with no special weapon, lock-on followed by the quick turn (a step back, then CIRCLE: half a turn), the quick
  turn to the side, the turn button. From cards: the woods' boss with Splash Mines, the Main Gate with the Machine Buster,
  the support car's own save (the SUPPORT screen, Save, the card screen). Four runs each: the original renderer, then
  Vulkan at 4x with the option off, measured and on. Judged: the definition below, the native pictures, the whole trace, the
  places (of a long replay only the situations' polygons are kept in memory; every other line of the trace is read, checked
  and counted all the same, and a hash over every polygon's line must be equal in measure and on), and every need **by the state lines of the run itself** (lock, fire, the heading, the shot records, the main
  state): a replay that does not reach its situation fails. `--scheme 2.0` with `config/pc_steady_situations_scheme2.yaml`
  is the same under the other control scheme; there the need of the turn button is the opposite one (L1 pressed and the
  heading must not move: the scheme takes the turn buttons away), which proves the scheme was in force.
  `--base-program` (the integration branch's program, which has neither the lookup nor the scale): it and the program
  under test run once more on the original renderer with the arguments both take, and the RAM hash chain, the sound, the
  state lines and the native pictures must be the same; an output missing on either side fails.
  `--game-arg`, `--vulkan-arg` and `--expect-line` pass more arguments to the game and name a line each Vulkan run must
  print: `--game-arg=--skip-cutscene` with the situation `opening-skip` (the original New Game exit on Start and the first passes after
  it), `--vulkan-arg=--frame-list --vulkan-arg=check:1` (every kept list drawn again and compared).
- `tests/steady_window_game.py` (a script for a game-data job, with gdb): the game in a window at 4x, keys and the window's
  focus sent as SDL events. The option off and on: the player walks, stands still while the window has no focus, walks
  again, START pauses; pads, states, positions and the RAM hash file are the same in both. The planted fault is a third
  run that keeps the focus: there the standing-still check must fail.

A turn is judged by its longest still run: the town draws a new picture only every fourth pass, so the count of moving
passes says little; a turn whose corners stand still for more than 12 following passes has stopped and the scene fails.
The town's turn is 100 passes (`--turn 100`): 110 passes after its moment a scripted talk opens and the camera stops.
`--turn-button L1` turns the other way and `UP` walks: the same judgement under another movement.

`make pc-vk-steady-test` is the synthetic half (`tests/pc_steady.c`): recorded polygons at their exact corners checked pixel
by pixel in the picture at scale, the native picture and everything 2D unchanged, the wrapped corner, a refused place, and
a mutant per rule (`tests/test_pc_steady.py`, `MUTANTS`).

## Developer switches

`--steady-count` (the counts at exit), `--steady-measure` (the lookup and the places as with the option on, nothing drawn
differently), `--steady-trace FILE[@FIRST-LAST]` (one line per polygon asked about, one per pass of the window and a closing line; the
window's totals on stderr at exit: `src/pc/features/steady_models.h`). The option itself is
`--option graphics.steady_models=on`.

## Left for later

- Clipped polygons' exact places (above): removes the edges with two different copies near the screen's edge.
- The depth picture (plan row P4) reads `a_exact.z`; nothing reads it yet.
- Perspective-correct texturing (above).
