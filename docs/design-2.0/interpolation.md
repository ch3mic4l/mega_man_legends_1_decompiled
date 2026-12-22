# 2.0 design study: 60 FPS by interpolated drawing, game logic at 30

Study only: options and a recommendation, no code. Read at the lane tree `1572b6418f` (`mml1-2.0` `9997f8d6fb` plus the
first renderer stage, m7-vkbase1); the line numbers below are that tree's. The user's fixed answer is GPU-Q5/Q5b
(2026-12-06): a menu option **30 FPS (original)** / **60 FPS**; 60 is drawing in-between pictures from the last two game
passes; the game's logic stays at 30 passes a second, unchanged; 30 FPS is the exact 1.0 output; a 60-tick logic is out.
It builds on [renderer.md](renderer.md) (R1, R2), [renderer-plan.md](renderer-plan.md) ("What R1 must keep open", items
3, 4 and 6; tasks V7 to V10, P1 to P6), [controls.md](controls.md) (mouse aim, risk 3) and
[options-menu.md](options-menu.md) (the row `graphics.frame_rate`). `record-census.md` is not merged, so the records are
named from the C.

## Summary

1. **Recommended: draw the newest pass's primitive list a second time with every 3D vertex moved part of the way back to
   where it was one pass earlier** (option B below, R2's vertex records extended). "Where it was" is worked out per
   vertex from two **transforms**, not by pairing primitives: for the world (tiles, map models, anything without its own
   record) the previous pass's camera; for a moving object the transform its record had one pass earlier. No primitive of
   one pass has to be matched to a primitive of the other.
2. **The game's draw side cannot be run a second time** (option A): it is not separate from the logic. The logic fills
   the shadow and effect queues and draws the HUD; the draw steps empty those queues, turn effect records into
   primitives in place, set each record's on-screen flag and advance the backdrop scroll. Rejected.
3. **Pairing primitives of two passes in 2D** (option C) needs no vertex records and little code, but map tiles share
   their textures, so wrong pairs are common, and they show as polygons flying across the screen. Kept only as the
   fallback idea for 2D layers; not recommended for 3D.
4. **Delay.** Blending two known passes shows the newest pass one screen refresh (16.7 ms) later than it could be shown.
   Today's PC path already holds every finished picture for two refreshes before showing it (the game's double
   buffer). If the 60 FPS presenter shows pictures from the moment the list is walked, the newest pass is on screen
   **one refresh earlier than today**, in-between picture included. So 60 FPS can be made with no added input delay
   (question 1).
5. **Never interpolated:** camera cuts, teleports, stage and area changes, loading screens, movies, the HUD, text and
   menus. Cuts are found by a measured limit on the camera's change per pass plus hooks at the functions that place the
   camera outright; a wrong decision either way costs one picture of 16.7 ms, so the limit does not need to be perfect.
6. **Size:** 12 to 16 coder-days after the renderer's V7 to V10 and P1 to P5. The previous-position data is the same
   data the FSR 2/3 motion vectors need (P6): build it once.

## How it works today

"C" = read in our C; "doc" = taken from a project document. Nothing here was measured in a run.

### One pass, and when its picture is seen

| Claim | Where | Read as |
|---|---|---|
| The frame loop waits until `scratchpad[1]` vblanks have passed, then sets the display and draw environment of the buffer filled in the previous pass and walks that pass's ordering table (`DrawOTag`), samples the pads, flips to the other buffer, clears its tables and runs the threads. | `src/main/game.c:155` to `:188` | C |
| `scratchpad[1]` is 2 in play (30 passes a second) and 4 in the game-over state (15 a second); the wait is "at least", so a long pass takes 3 vblanks. | `src/main/game.c:246`, `:900`; `src/main/game_states.c:750`, `:820`; `src/pc/runtime/hooks.c:117` to `:121` | C |
| The two buffers are 320x240 at y = 0 and y = 256; each buffer's display environment shows the **other** buffer than its draw environment fills; the draw environment clears to black first (`isbg` 1). | `src/main/game.c:263` to `:266`, `:271` to `:277` | C |
| On the PC the picture is presented once per vblank from the display area of VRAM; the vblank's present runs inside the wait, before the pass top that follows it. | `src/pc/game/frontend.c:402` to `:451`; `src/pc/runtime/hooks.c:57` to `:61` | C |
| One play pass (`Game_step_frame`) runs logic first (`Player_step_input`, the actor pools, `Hud_step`, effects, `Camera_scene_step`), then the draw steps `Scene_draw_step`, `Backdrop_draw_layers`, `Actor_draw_all`, `Model_draw_jointed_pools`, then links the 4096-entry main table behind slot 4 of the buffer's 8-entry table. | `src/main/game_states.c:401` to `:433` | C |
| After the threads the same pass draws text windows, screen effects and the fade into the 8-entry table. | `src/main/game.c:190` to `:197` | C |

Timeline for a pass N of two vblanks; V is the vblank at which the top of pass N+1 runs:

| Vblank | The game | Seen on the PC today |
|---|---|---|
| V-2 | top of pass N: pads sampled, logic N, table N built | |
| V | top of pass N+1: table N drawn into the hidden buffer | pass N-1 (from V+1) |
| V+2 | top of pass N+2: the buffer holding pass N becomes the display | pass N-1 |
| V+3, V+4 | | **pass N** |

So a button sampled at V-2 is first seen at V+3: five vblanks, about 83 ms, of which two vblanks are the double buffer
holding a finished picture. (On the console the display switches at V+2 and the picture is scanned out from there; the
PC's present of V+2 runs just before that switch. Read from the code, not measured.)

### Where each drawn value is last known before projection

| What | Last known as | Where | Read as |
|---|---|---|---|
| **Camera** | The view rotation and translation: eight words at scratchpad `0x08..0x27`, built by `Camera_build_orbit_matrix` (called from `Camera_scene_step`) and loaded into the GTE by `Scene_draw_step`; the cull and depth translation at `0x30..0x38`; the angles `Camera_view_yaw`, `Camera_view_angles` and `Camera_position_block`. | `src/main/camera.c:381`, `:672`; `src/main/world_draw.c:1674`, `:1675`, `:1685` | C |
| **Map tiles** | Not stored per pass: a tile is a grid cell (x, y), its record's height and the camera. Which cells are drawn is decided each pass from the camera angles (`Map_draw_tiles`), a reach test per cell (`Map_cell_cull`) and three detail bands by depth (`Tile_draw_by_depth`); near tiles are queued (`Map_tile_queue`) and drawn subdivided, their inner points averaged in shifted XYZ and projected again (`Tile_split_quad`). | `src/main/world_draw.c:344`, `:618`, `:666`, `:933`, `:1220` | C |
| **Map models** | Two visibility bitmaps at `STAGE_CLEAR_LOW_FIRST` set by the tile walk, then the model walks by scene mode (scratchpad byte `0x75`). Static in the world. | `src/main/world_draw.c:1731` to `:1757`, `:2235`, `:3134` | C |
| **Mega Man** | `Player_work` (`PL_WORK`): one matrix per body part at `+0x1C8` (0x20 bytes each) and one offset at `+0x3A8`; `Player_draw_mesh_parts` multiplies each with the camera matrix into scratchpad `0xC0` and loads that as the GTE rotation and translation. The second record `D_800B57A4` goes the same way. | `src/main/world_draw.c:3589` to `:3598`, `:3642` to `:3687` | C |
| **Jointed models** (bones) | Records of `Pool_class40_records` (4 of 0x5A4 bytes) and `D_8009F108` (16 of 0x3C0): position `+0x14`, joint count `+0xF9`, joint offsets `+0x180`, joint matrices `+0x1E8` / `+0x240`; composed with the camera into scratchpad `0xC0` per joint. The mesh is picked by depth (three levels). | `src/main/world_draw.c:4105`, `:4156`, `:4226`, `:4227` | C |
| **Placed models** | The record's 3x3 matrix `+4` and position `+0x24`, composed into scratchpad `0xC0` / `0xD4`; mesh by depth. | `src/main/world_draw.c:4577`, `:4663`, `:4664` | C |
| **Pool actors** | Slots of `Pool_child_effect_records`, `Pool_class60_records` (0x10C bytes, position block `+0x88`), `Pool_class80_records` (0x48, `+0x14`) and `Pool_classE0_records` (0x50), each drawn by a handler of `Model_slot_draw_handlers` (billboards, placed models, the coloured stage models). | `src/main/world_draw.c:4355`, `:4389`, `:4406`, `:4435`, `:4805` | C |
| **Effects** | Sprite records queued by the effect logic (`Effect_take_sprite_primitive`): position `+8` / `+0x10`, radius `+0x18`; the record itself becomes the primitive. Corners are the rotated centre plus and minus the radius, projected with an identity matrix. The radial mesh takes its centre from a `Pool_class60_records` slot (`+0xAC`) and computes its screen points by hand. | `src/main/model_tables.c:175`, `:224`, `:493`; `src/main/world_draw.c:1687` to `:1698`, `:3486` | C |
| **Shadows** | Queue records written by the logic (`Shadow_queue_actor`: the actor's x, ground height, z, heading), drawn as one quad each by `Shadow_draw_queue`. | `src/main/shadow.c:82`, `:134`, `:178` | C |
| **2D: backdrop** | Eleven 0x38-byte records at `D_800BBA90`: scroll words `+4` / `+8`, advanced **inside the draw step** from the camera's yaw and movement; drawn as 32x32 sprites over the screen into a slot of the 8-entry table. | `src/main/world_draw.c:1454`, `:1493`, `:1494`, `:1519` to `:1527` | C |
| **2D: HUD, text, fade** | Built straight as screen-space primitives in the 8-entry table by `Hud_step` (inside the logic), `Moji_run_windows`, `Screen_fx_step`, `Fade_draw_overlay`. | `src/main/collide_moji_hud.c:4663`, `:8582`; `src/main/game.c:192` to `:196` | C |

Two facts decide the design:

- **The draw side writes game state.** `Model_draw_jointed` sets the record's on-screen bit (`src/main/world_draw.c:4190`);
  the draw steps empty the shadow, effect and tile queues (`src/main/shadow.c:150`, `src/main/model_tables.c:248`,
  `src/main/world_draw.c:351`); the backdrop step advances its scroll; every step stores its timing
  (`src/main/world_draw.c:1684`, `:3604`); the PC's CPU-time model counts each projection (`src/pc/gte/gte.c:605`).
- **Primitive addresses do not identify anything across passes.** Packets come from a moving cursor (scratchpad `0x70`)
  in one of two primitive areas (`src/main/game.c:186`, `:187`), so the same tile's packet sits at another address in
  the next pass. R2's table, keyed by the address a screen word is stored to, links a vertex record to its primitive
  **within** a pass only.

## What is interpolated, what never is, and how each is told apart

| Class | Interpolated? | How it is recognised |
|---|---|---|
| World geometry: tiles, map models, anything 3D without an object key | yes, by the camera: previous position = previous camera applied to the same world point | a vertex with a GTE record whose primitive hangs in the main table's chain (the run linked behind slot 4: `src/main/game_states.c:431`) |
| Mega Man's parts, joints of jointed models, placed models, pool actors | yes, by the object's own previous transform | an object key set by a hook where the composed matrix is loaded: (record address, part or joint number, the slot's generation) |
| Effect sprites, squares, shadows | yes: sprites by their record address (it is stable while the effect lives), shadows by the actor that queued them | key hooks in `Effect_draw_queued_sprites` and `Shadow_queue_actor`; without a key: as world geometry |
| Backdrop layers | yes, as a 2D shift by half the scroll change | a hook in `Backdrop_draw_layers` naming the layer and its scroll |
| HUD, text windows, menus, fade, debug text, the map window's 2D | **never** | every primitive of the 8-entry table outside the main table's chain and outside a hooked backdrop chain |
| 3D points computed by hand (the radial mesh, split-tile points without records) | no: drawn at the newest position | no GTE record (R2's "miss") |
| A camera cut, a scene camera jump | **never**: the pass is shown as it is | (a) the camera's change from the previous pass is over a limit (eye movement, yaw or pitch); (b) a hook in the functions that place the camera outright: `Camera_scene_reset`, `Camera_reset_to_player`, `Camera_start_player`, `Camera_reset_behind_player`, the restore case of `Camera_run_queued_command` (`src/main/camera.c:555`, `:1106`, `:1356`, `:1554`, `:1190`) |
| A teleport of one object | **never** for that object | its origin moved more than a limit in world space; or its slot was taken anew (a generation counter bumped by a hook in the `Pool_take_*` functions, `src/main/pool_alloc.c:43` to `:119`); or it has no previous transform |
| Stage and area changes, loading screens, movies, boot | **never**: interpolation is off for the pass and the presenter follows the game's own flip | any of: `Frame_skip_scene_draw`, `Frame_skip_draw_otag` or `Frame_skip_put_env` set (`src/main/cd_loader.c:610`; `src/main/game.c:172`, `:167`); `Frame_prim_bank` not 0; the stage number changed; a 24-bit display mode; the walked list does not begin with the buffer's full clear; no camera record was made this pass (nothing 3D was drawn) |

**The two limits** (camera, object) are set from a capture, not guessed: a tool logs the camera's change and every keyed
object's movement per pass over the release chain's replay and prints the distribution; ordinary motion and cuts are far
apart (the follow camera's scripted turn is at most `0x60` of `0x1000` a pass, `src/main/camera.c:672` comment; a cut
moves the eye across a room). A cut taken for motion gives one smeared in-between picture; fast motion taken for a cut
gives one repeated picture. Both last 16.7 ms.

**Textures and palettes** are not blended: the in-between picture samples VRAM as it is when the newest list is drawn.

## Options

All are PC-only: code in `src/pc/features/` and `src/pc/gpu/vk/`, `PC_HOOK()` lines in game C, no write to game memory.
The 30 FPS setting draws exactly as before; the software renderer has no 60 FPS (the menu row is greyed out with
"Needs the High resolution renderer", as [options-menu.md](options-menu.md) already says).

Common to all three: they blend two **known** passes, so the newest pass is fully shown one refresh later than its
capture would allow: **+16.7 ms** for a pass of two vblanks, +33 ms for one of three, +50 ms in the 15-a-second
game-over state. (Drawing ahead of the newest pass instead, with no delay, overshoots at every change of direction and
is not what the user chose.)

### A. Run the game's draw steps again with blended transforms

Between two passes the PC would write blends of the two passes' camera and object records into game memory, call
`Scene_draw_step`, `Actor_draw_all` and the others into a spare primitive area and table, and put everything back.

- **Delay:** +16.7 ms. **Artefacts:** the fewest in principle: culling, detail levels and depth order are recomputed for
  the in-between view.
- **Game-state risk: high.** Every write listed under "The draw side writes game state" must be saved and restored, in
  main and in each overlay's own draw code; a missed one changes the game. The queues the draw steps need are filled by
  the **logic** (shadows, effect sprites, the HUD), so a second draw has nothing to draw for them unless the logic
  runs again, which is exactly what must not happen. The CPU-time model would have to be told not to count.
- **Size:** 25 to 40 coder-days, most of it proving that nothing leaks. **From the renderer:** only a second list per
  pass. **Verdict: rejected.**

### B. Blend recorded vertices (R2's table, extended): recommended

The renderer keeps the decoded primitive list of the newest pass (renderer-plan item 4, V10) and draws it again for the
in-between picture with each 3D vertex at `previous + t * (newest - previous)`, t = 1/2 for a two-vblank pass.

- **The record (P1, extended).** Per projected vertex, beside the sub-pixel x, y and depth: its position in view space
  before the divide (the GTE has it: `src/pc/gte/gte.c:433`) and the number of the transform in force. A **transform**
  is the GTE's rotation and translation as last loaded; the hook at the load site may attach an object key to it.
  One more hook records the camera: the block at scratchpad `0x08` when `Scene_draw_step` or `Scene_view_draw` loads it.
- **The previous position, by rule, first that applies:**
  1. the vertex's transform has an object key and the previous pass had a transform with the same key and generation:
     apply the previous transform to the vertex's own model-space input (the record keeps the input vector);
  2. only an unkeyed point is taken as fixed in the world: previous = previous camera x inverse of this camera x this
     view-space position;
  3. no record, missing keyed history, a reused slot, a cut, a teleport, or an ineligible pass: previous = newest.
     These exclusions take precedence over both transforms.
- **Why this needs no pairing:** every vertex of the newest list carries what it needs; a face that was culled or a tile
  that was outside the window one pass earlier still gets a correct in-between position. Things appear and vanish
  half a pass early at most.
- **Backdrop:** both passes' sprite chains are drawn, the older shifted forward by half the scroll change and the newer
  shifted back by half; where both cover they are the same picture, and together they leave no bare strip at the edge.
- **Delay:** +16.7 ms against the same capture point; see "Present point" for the net figure.
- **Artefacts:** (1) An object without a key hook moves in steps of 30 a second over a smooth background (rule 2 is
  wrong for it by its own movement per pass, usually a few pixels). (2) Depth order, culling and the detail level are the
  newest pass's: a face seen edge-on may show half a pass early. (3) Split-tile inner points and other hand-made
  screen points snap until P5 records them; near floor tiles are a large part of the picture, so P5's tile work is
  needed before 60 FPS looks right. (4) Stages drawn at a scale (scratchpad byte `0x74`) have view space in other units;
  the camera record carries the scale. (5) Animated textures still step at 30.
- **Game-state risk: low.** Hooks read; the records live outside `ps1ram`; the game cannot observe the renderer.
  The proof is the same as P1's: the RAM hash per pass is equal with the feature on and off.
- **Size:** 12 to 16 coder-days. **From the renderer:** V7 (presenter), V8, V9 (the 2D / 3D tag), V10 (the kept list),
  P1 to P3 and P5 (records, lookup, precise positions, the misses); a second vertex attribute (previous position) and
  one push constant (t); a picture target of its own for in-between pictures (renderer-plan item 3: never VRAM). The
  previous position is also what P6 needs for motion vectors: P6 should be built on this resolver.

### C. Pair primitives of two passes and blend their screen corners

Works on the two kept lists alone: pair each primitive of the newest pass with one of the previous pass by opcode,
texture page, palette, texture corners, colour and nearness in the table, and blend the paired corners in 2D.

- **Delay:** +16.7 ms. **Artefacts:** map tiles and model faces reuse the same texture cells many times in one picture,
  and the set of drawn tiles changes with the camera, so the pairing is often wrong or missing: a wrong pair is a
  polygon stretched across the screen for one picture, a missing one snaps. Whole-pixel corners blend with a wobble.
- **Game-state risk:** none (no hook at all). **Size:** 6 to 9 coder-days, then open-ended tuning.
- **From the renderer:** V7, V8, V10 only; no R2. **Verdict:** not for 3D. Its one sound use, 2D chains whose order
  is fixed, is covered more simply by the backdrop hook of B.

### Present point (applies to B; question 1)

| | In-between of N-1 and N seen at | Pass N seen at | Against today (pass N at V+3) |
|---|---|---|---|
| **P0: at the game's flip**, as the 30 FPS path does | V+3 | V+4 | 16.7 ms later |
| **P1: from the walk** (recommended) | V+1 | V+2 | **16.7 ms earlier** |

P1 uses renderer-plan item 3: the presenter shows its own picture, not VRAM's display area. When the game walks table N
at V the renderer draws it into VRAM as the game says (VRAM keeps the console's meaning) and also draws the in-between
picture and the picture of N into its own targets, shown at V+1 and V+2. The game is not changed and cannot tell. A pass
that is not eligible (table above) is shown by the game's own flip as today; changing between the two timings repeats or
drops one picture, and that only happens at loads and movies. A third point, walking table N at the **end** of pass N,
would gain two more vblanks but would draw before the uploads the game makes at the next top
(`Cd_flush_marked_image_pages`, `src/main/game.c:171`): not proposed.

**Uneven passes.** The length of the next pass is not known when the in-between is drawn, so t advances by one over the
number of vblanks the **previous** interval took (2, 3 or 4) and stops at 1: the motion from N-1 to N is replayed in
the time it took, one interval late.

## Mouse aim and input delay

- [controls.md](controls.md): mouse motion is summed between passes and lands once per pass, as a heading written at
  the pass top; the camera follows behind Mega Man. With 60 FPS the view turns in two steps of half the amount instead
  of one, so a mouse turn looks twice as smooth; the game still **answers** 30 times a second (shots, hits and
  movement are per pass).
- **Delay from mouse to picture:** today about 83 ms to the first picture of the pass that used the motion (timeline
  above). 60 FPS at P0: the first sign of the turn (the in-between) at the same moment as today, the full turn 16.7 ms
  later. 60 FPS at P1: the first sign 33 ms earlier than today, the full turn 16.7 ms earlier. The crosshair
  (CTL-Q1) is 2D and is never interpolated; it sits at the newest pass's place.
- **Not proposed: turning the picture by mouse motion the game has not yet used** (a late turn of the view about Mega
  Man at present time). It needs no new data (view-space positions and the focus point are recorded), but it shows a
  view the game never computed: tiles outside the game's window are missing at the screen edge, and the crosshair and
  the shot would disagree with the picture for one pass. It also bends CTL-Q2 ("Keep the camera as is"). Question 2.

## Records it reads, by name

All read-only, at hook time, never written. From the C (the census document is not merged):

- **Frame:** `Display_buffers` (`GameDB`), `Main_ordering_tables`, `Player0_ordering_tables`, `Player1_ordering_tables`,
  `Frame_skip_scene_draw`, `Frame_skip_draw_otag`, `Frame_skip_put_env`, `Frame_prim_bank`, scratchpad bytes 0 (buffer)
  and 1 (vblanks per pass), the stage number, `Scene_work.active` (a cutscene runs; logged with the limits, not a rule).
- **Camera:** the view block at scratchpad `0x08..0x27`, the scale byte `0x74`,
  the scene mode byte `0x75`; `Camera_work` (`CameraWork`: mode `+4`, state `+5`, blend counter `+0xA`) for the log only.
- **Mega Man:** `Player_work` and `D_800B57A4` (`PL_WORK`): part matrices `+0x1C8`, part offsets `+0x3A8`.
- **Jointed models:** `Pool_class40_records`, `D_8009F108`: position `+0x14`, joints `+0xF9`, `+0x180`, `+0x1E8` /
  `+0x240`.
- **Pool actors:** `Pool_child_effect_records`, `Pool_class60_records`, `Pool_class80_records`, `Pool_classE0_records`:
  the slot address, its flag and kind bytes, the position block; placed-model records (`StgModelRec`: `+4`, `+0x24`).
- **Effects and shadows:** `Effect_sprite_queue` and its records (`+8`, `+0x10`, `+0x18`); the shadow queue (`QueueRec`)
  with the actor address that `Shadow_queue_actor` is given.
- **Backdrop:** the records at `D_800BBA90` (flags `+0`, scroll `+4`, `+8`, `+0xC`, `+0xE`, table slot `+0x2F`).

When the census lands, these names are checked against it and the object keys follow its record kinds.

## Recommendation

Build **B** with present point **P1**, the option off by default (`graphics.frame_rate = 30`, the 1.0 picture), in this
order: the pass-eligibility and cut rules first (they are pure functions of recorded values and can be tested without a
GPU), then the world-only version (rule 2 for everything: the camera is smooth, objects step), then object keys for
Mega Man, jointed and placed models, then pool actors, effects, shadows and the backdrop. The world-only version is
already most of the gain, because in this game the camera turns with Mega Man.

What would change it: if R2's records miss too much in real stages (P2's hit rate), C could carry the rest in 2D; if
the user prefers the picture's timing to stay as 1.0's, P0 costs 16.7 ms.

### Tests

1. **State:** the release chain's replay with 60 FPS on ends every milestone in the same state as with it off, and the
   RAM hash per pass is equal (the feature writes nothing the game reads).
2. **30 FPS is untouched:** with the option at 30 the renderer's frames are byte-equal to the frames before this work.
3. **Identity:** the in-between draw at t = 1 is pixel-equal to the plain draw of the newest list; with a camera that
   did not move and no keyed object, any t gives the same picture.
4. **Midpoint:** synthetic scenes for `pc_gpuvkcmp`: one quad under a moving camera, one keyed object moving; the
   in-between corners are the expected midpoints to a tenth of a pixel.
5. **Cuts:** a replay over named cuts (the opening scene, a door, a stage load, each `Camera_reset_to_player` site in
   reach): no interpolated pass spans one; the limits' distribution table is on record.
6. **Coverage:** per stage, the share of 3D vertices by rule (object key, world, none), as P2 does for hits.
7. **Pacing:** the per-vblank log shows one distinct picture per vblank in play, over passes of 2, 3 and 4 vblanks, and
   the fall-back to the game's flip at a load.
8. **The user's look:** a walk and a mouse turn in two stages, and the two flicker spots, at 30 and at 60.

### Tasks (at most a day each)

"Owns" as in the renderer plan; game files get only `PC_HOOK()` lines; `make check` stays byte-identical.

| Id | Task | Owns | Needs | Done when |
|---|---|---|---|---|
| N1 | Pass eligibility and cut rules as one module of pure functions, with unit tests; the per-pass log line | `src/pc/features/interp/eligible.c` (new) | none | tests green without a GPU |
| N2 | Record extension: view-space position, input vector, transform number; the camera hook in `Scene_draw_step` and `Scene_view_draw` | `src/pc/features/precise/record.c`, hook lines in `src/main/world_draw.c` | P1 | RAM-hash test equal; record sizes on record |
| N3 (done) | Pure previous-position resolver and screen blend, rules 1–3 | `src/pc/features/interp/resolve.c` and `.h` | N1 | Synthetic camera and object twins below |
| N4 | The in-between draw: the kept list drawn with a previous-position attribute and t into its own target | `src/pc/gpu/vk/framelist.c`, `shaders/prim.vert`, `gpu_vk.c` (vertex fill) | V10, P3, N3 | test 3 |
| N5 | Presenter pacing: P1, t per vblank from the last interval, fall-back to the game's flip; the per-vblank log | `src/pc/gpu/vk/present.c`, `src/pc/features/interp/pace.c` (new) | V7, N1, N4 | test 7 |
| N6 | The option row `graphics.frame_rate` wired (`now`), greyed out without the Vulkan renderer | `src/pc/features/option_table.c` row, `src/pc/features/interp/option.c` (new) | N5, the options-menu task | tests 1 and 2 in a job |
| N7 | Limits from a capture: the tool, the replay run, the two limits and their table in this note | `tools/pc/interp_census.py` (new), this note | N1, N2 | test 5 |
| N8 | Object keys 1: Mega Man's parts, jointed models' joints, placed models; generation hooks in the `Pool_take_*` functions; rule 1 | hook lines in `src/main/world_draw.c`, `src/main/pool_alloc.c`; `resolve.c` | N3 | test 4's object scene; test 6 for one stage |
| N9 | Object keys 2: the `Model_slot_draw_handlers` handlers, effect sprites and squares, shadows (the actor address kept beside the queue, outside game memory) | hook lines in `src/main/world_draw.c`, `src/main/model_tables.c`, `src/main/shadow.c` | N8 | test 6 |
| N10 | Backdrop layers: the hook, the two-chain draw | hook line in `src/main/world_draw.c`, `framelist.c` | N4 | a turning camera shows no step in the sky and no bare strip |
| N11 | Overlay census: which overlay files load GTE transforms themselves (six files use the GTE) and `Model_draw_jointed_st17`; key hooks where an object moves | a census in this note, hook lines in the named overlay files | N8 | every stage's test 6 share on record |
| N12 | Mouse aim with the 2.0 scheme at 60: the look check, and the delay figures measured with the per-vblank log | this note, [controls.md](controls.md) | N5, the controls task | measured figures replace the read ones above |

N3 uses synthetic inputs ahead of N2. N2 supplies records and N8 supplies the first real keys. N4 and N5 wait for V7 and V10. N8, N9 and N10 own different hook
lines of the same game files: one coder takes them in turn. P6 (motion vectors) should start after N3 and use it.

### N3 inputs for N2

| Input to `pc_interp_resolve` | What the recorder or caller supplies |
|---|---|
| `PcInterpVertex.view`, `newest` | Copy P1's signed MAC44 divided by 4096, unclipped x and y in pixels, and packed SXY. On a miss set recorded false, supply the actual screen point and zero-initialize unused fields. |
| `model`, `current` | Capture three signed 16-bit input components before RTPS or for each RTPT vertex. Unpack P1 transform words 0–4 low half first, nine signed row-major 4.12 entries, then words 5–7 as signed 32-bit translations. |
| `keyed`, `previous`, `object` | Treat unsupported forms as misses until key hooks land. For a key look up the prior composed transform by object and part, NULL on miss. Pass N1's pc_interp_object result using world origins and the generation comparison. Never reuse a stale slot as scenery. |
| `PcInterpCamera.view`, `shift`, `mode` | Both passes’ scratchpad matrix at 0x08 (including view.tr at 0x1C), scale byte 0x74 and mode byte 0x75. Only submit unkeyed records that satisfy rule 2 below. |
| `h`, `offset`, pass verdict | Both passes' projection distance (control 26 low half), signed 16.16 OFX and OFY (24–25) at projection, and N1's pc_interp_eligible result. P1 alone lacks the old projection parameters. Use the usual SF=1, LM=0 path. Treat unsupported projections or wrapped inputs as misses. |

In `Camera_build_orbit_matrix`, 0x30 is the cull and depth translation, computed without scaling.
`Tile_draw_by_depth` and `Map_draw_queued_tiles` use it for tests, switch to view.tr at 0x1C
for faces and restore 0x30 afterwards (world_draw.c:711–713,965–967). Both tile paths shift the
cell and corner separately. For a fixed world point W on a tile or map model without wrap or
scale-dependent rounding, V = R (2^s W) + T with s = shift & 31 and T = view.tr. Thus the old point is
T_old + 2^(s_old − s_now) R_old adj(R_now) (V_now − T_now) / det(R_now).
Even without scale the rounded matrix need not be orthonormal. The transpose alone loses precision.
The raw 4096 divisors cancel. A singular current matrix, changed scene mode or result outside signed
44-bit Q12 freezes the point. Keyed transforms already contain scale, so apply the previous one directly.

The signed integer model products and translation fit int64. Binary64 represents all MAC44 inputs,
integer cofactors and the determinant exactly (six products of three signed halves take under 49 bits).
World inversion uses binary64 for the remaining products and division, rounding the displacement once
to Q12, nearest with ties away from zero. Equal transforms reuse the record exactly. The measurement
below covers quantized camera rotations, with no accuracy guarantee for nearly singular arbitrary matrices.

Drop motion if either endpoint has floor(z) ≤ floor(H/2), the RTPS divide overflow boundary.
At t=0 project the old point with signed IR saturation after flooring, SZ limited to 65535, the GTE
UNR reciprocal and 16.16 offsets. Keep the unclipped pixel coordinates and floor and clamp SXY to
[-1024,1023]. At t=1 copy all newest fields verbatim. Between them interpolate homogeneous endpoints
(x d, y d, d) with d = z / 2^s and divide by blended depth. This preserves the recorder's projection
rounding at either end and avoids applying IR steps again during motion. With changing intrinsics
this defines the transition between the two projected rays. Rule 3 copies the newest point at every t.

### N3 synthetic measurements

`tests/test_interp_resolve.py` projects both passes forward with integer arithmetic and computes
the midpoint with Python fractions. All 100,000 prior Q12 positions and both screen endpoints
matched exactly, including packed SXY (zero observed pixel error at t=0 and t=1).
The table gives Euclidean midpoint error in pixels against the reference rounded to binary64.
The 4× column scales the same coordinates by four. These tests use no GPU or game data.

| Rule and seed | Vertices | 1× max / mean | 4× max / mean |
|---|---:|---:|---:|
| World, 0x4E33 | 50,000 | 6.35529e-14 / 5.67453e-15 | 2.54211e-13 / 2.26981e-14 |
| Object, 0x4E34 | 50,000 | 6.35529e-14 / 5.58876e-15 | 2.54211e-13 / 2.23550e-14 |

## Open questions for the user

1. **When the 60 FPS picture is shown.** P1 shows each pass one refresh earlier than the 1.0 picture timing (and the
   in-between before it); P0 keeps the game's timing and shows each pass one refresh later than today. Sound is not
   moved in either. *Recommendation:* P1. The 30 FPS setting keeps the 1.0 timing whichever is chosen.
2. **A late mouse turn of the picture** (the view turned at present time by motion the game has not used yet).
   *Recommendation:* no; it shows a view the game did not compute and goes against "Keep the camera as is". Look again
   only if N12's check finds the mouse feel lacking at 60.

## Evidence

- Code reading only (`grep`, file reads) at the tree named at the top: `src/main/game.c`, `game_states.c`,
  `world_draw.c`, `camera.c`, `model_tables.c`, `shadow.c`, `pool_alloc.c`, `collide_moji_hud.c`, `cd_loader.c`;
  `src/pc/runtime/hooks.c`, `src/pc/game/frontend.c`, `src/pc/psyq/libgpu.c`, `src/pc/gpu/gpu_classic.c`,
  `src/pc/gte/gte.c`. Function comments were taken as the description of each function's fields; the cited lines were
  opened for the facts the design rests on (the frame loop, the pass's call order, the draw-side writes, the present).
- **Not checked:** the overlays' own draw code (N11); whether a scene script moves the camera by any path other than
  the `Camera_*` functions listed; how the stage draw handlers of `Model_slot_draw_handlers` compose their matrices
  beyond the three read; the delay figures (N12 measures them); how often a pass takes 3 vblanks in play.
- **Not run:** no build, no emulator, no capture; no source file was changed.

## Projection sites and exceptions for N8–N11

Paths below are relative to src/main unless prefixed with ovl/ (relative to src).
This inventory includes both C arms and the wait variants in include/gte.h:283,284,301,304.
R is the view rotation at 0x08, T = view.tr at 0x1C, C the cull and depth translation at 0x30.
Matrices below include their Q12 divisor. V is the pre-floor RTPS accumulator in view units.
L = 2^s. Brackets denote signed halfword stores, floor denotes the intermediate MAC shift.
For a part with matrix B, position P and local vertex u, define
J(B,P,u) = sat16(floor(R B_raw)) u / 4096 + T + floor(R P).
The first term uses the IR columns saved by RTIR. The second uses RTV0's MACs.
Treat wrapped coordinates as misses. For each exception use rule 3 until a suitable key or
specialized reconstruction exists. A keyed part uses rule 1 with the actual composed transform.

| Projection site | Rotation, translation and input scale | V and disposition |
|---|---|---|
| world_draw.c:802,829 (Tile_draw), world_draw.c:1056,1087 (Tile_draw_subdivided) | R,T. Shift cell by s and signed oriented XZ bytes by s + high nibble k. | V = R [L cell + 2^(s+k) corner] + T. Rule 2. |
| world_draw.c:1269,1284 (tile split) | R,T. Average shifted XYZ pairs with arithmetic >> 1, repeat for center. | V = R midpoint + T. Rule 2 when midpoint/L agrees. N8–N11 exception for scale-dependent truncation. |
| world_draw.c:1927,1947,2444,2464,2774,2794,3322,3342 (map modes 0–3) | R,T. Shift origin by s, packed deltas (signed XZ, unsigned Y) by s+k. | V = R [L origin + 2^(s+k) (x,−y,z)] + T. Rule 2. |
| world_draw.c:2142,2157,3042,3057 (model splits) | R,T. Same shifted 3D midpoint construction. | V = R midpoint + T. Same rule and exception as tile splits. |
| shadow.c:233,261 | R,T after :225. Ground center scaled by L, offsets from integer sine and cosine times radius shifted right by 12−s, opposite pair reflected. | V = R [L center ± floor(L offset)] + T. Rule 2 for fixed geometry and equal normalized offsets. Moving shadows and rounding changes are exceptions. |
| world_draw.c:3716,3723,3766,3775,3790 (player), world_draw.c:4006,4266 (joint blocks), actor_math.c:78 (unflagged block) | Composed rotation and translation J, no additional shift. Player :3666–3680, joint :3957–3969 and :4215–4227, unflagged :96–106. | V = J(B,P,u) for the stored part. Exception, key by part. |
| world_draw.c:4712,4757,4776 (placed) | Composed J after shifting both matrix and position at :4610–4623. | V = J([L B],[L P],u). Exception, key even for stationary objects where composition rounds. |
| world_draw.c:4899,4938,4951,5070,5116,5126,5253,5297,5305 (stage color paths) | Composed J with stored record matrix and position, no extra shift. | V = J(B,P,u). Exception, key by record. |
| world_draw.c:4524 (billboard) | Identity, zero. Center D = floor(R P + C) at s=0, otherwise floor(R [L P] + T). Size scaled by L before optional Q12 turn. | V = [D + screen-facing offset]. Exception, reconstruct around center including the two reflected screen points. |
| model_tables.c:295,416 (sprite) and model_tables.c:538 (square) | Identity and zero for sprites, Effect_square_matrix (E,F) for squares. D = floor(R P + T), no shift. | V = [D ± (r,r,0)] or E [D ± (r,r,0)] + F. Third input is center. Exception, other corners mix projected halves. |
| model_tables.c:333,451 (line) | R,T, two stored endpoints without shift, third input unused for packet coordinates. | V = R P + T. Rule 2 for fixed endpoints with constant scale. Moving or differently scaled inputs are exceptions. |
| world_draw.c:1692 (radial center) | R,T, stored vector without shift. | V = R P + T. Exception, only anchors a hand-built screen mesh. |

| Non-packet projection | Rotation, translation, scale and V | Use |
|---|---|---|
| world_draw.c:3913,4171,4591, model_jointed_unflagged.c:64, shadow.c:190 | R,C, unshifted V = R P + C | Origin depth, visibility, detail or fog |
| world_draw.c:3836,4814,4981,5166, model_tables.c:267,393 | R,T, unshifted V = R P + T | Player ordering depth and shading, stage depth, sprite screen bounds |
| nearobj_collide.c:300,319,397,416, nearobj_slots.c:79 | R,T, unshifted V = R P + T | Selection by depth and screen window, discarded slot results |
| ovl/st00/ruin_objects.c:825,835,845, ovl/st09/tile_triggers_and_shootables.c:613,623,633,1071,1081,1091,1426,1436,1446 | R,T, unshifted V = R P + T | Player and edge visibility comparisons |
| ovl/st0e/switches_and_objects.c:2095,2105,2115, ovl/st13/objects_and_actors.c:2049,2059,2069, ovl/st14/stage_objects.c:1891,1901,1911, ovl/st1a/quad_actors_shutters.c:934,944,954,1827,1837,1847 | R,T, unshifted V = R P + T | Same projected edge tests |
