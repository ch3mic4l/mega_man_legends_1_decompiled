# 2.0 design study: 60 FPS by interpolated drawing, game logic at 30

Study only: options and a recommendation, no code. Read at the lane tree `1572b6418f` (`mml1-2.0` `9997f8d6fb` plus the
first renderer stage, m7-vkbase1); the line numbers below are that tree's. The user's fixed answer is GPU-Q5/Q5b
(2026-12-06): a menu option **30 FPS (original)** / **60 FPS**; 60 is drawing in-between pictures from the last two game
passes; the game's logic stays at 30 passes a second, unchanged; 30 FPS is the exact 1.0 output; a 60-tick logic is out.
It builds on [renderer.md](renderer.md) (R1, R2), [renderer-plan.md](renderer-plan.md) ("What R1 must keep open", items
3, 4 and 6; tasks V7 to V10, P1 to P6), [controls.md](controls.md) (mouse aim, risk 3) and
[options-menu.md](options-menu.md) (the row `graphics.frame_rate`). The records were originally named from the C before [record-census.md](record-census.md) merged.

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
| **Camera** | The view rotation and translation: eight words at scratchpad `0x08..0x27`, built by `Camera_build_orbit_matrix` (called from `Camera_scene_step`) and loaded into the GTE by `Scene_draw_step`; the cull and depth translation at `0x30..0x38`; the angles `Camera_view_yaw`, `Camera_view_angles` and `Camera_position_block`. | `src/main/camera.c`; `src/main/world_draw.c:1674`, `:1675`, `:1685` | C |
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
| Effect sprites, squares, shadows | by producer and generation (the primitive address can change every pass, see N11 below), shadows by the actor that queued them | carry the key from submission to projection, otherwise use rule 2 for shadow world points at equal scale and rule 3 for sprite and square corners |
| Backdrop layers | yes, as a 2D shift by half the scroll change | a hook in `Backdrop_draw_layers` naming the layer and its scroll |
| HUD, text windows, menus, fade, debug text, the map window's 2D | **never** | every primitive of the 8-entry table outside the main table's chain and outside a hooked backdrop chain |
| The inner points of a cut-up tile or map model face (`Tile_split_quad`, `Model_split_quad`) | yes, as the face's corners are | `PC_HOOK(interp_split)` before they are projected; if a corner of the face did not fit its halfword they stay still, as that corner does |
| 3D points computed by hand (the radial mesh) | no: drawn at the newest position | no GTE record (R2's "miss") |
| A camera cut, a scene camera jump | **never**: the pass is shown as it is | (a) the camera's change from the previous pass is over a limit (eye movement, yaw or pitch); (b) a hook in the functions that place the camera outright: `Camera_scene_reset`, `Camera_reset_to_player`, `Camera_start_player`, `Camera_reset_behind_player`, the restore case of `Camera_run_queued_command` |
| A teleport of one object | **never** for that object | its origin moved more than a limit in world space; or its slot was taken anew (a generation counter bumped by a hook in the `Pool_take_*` functions, `src/main/pool_alloc.c:43` to `:119`); or it has no previous transform |
| Stage and area changes, loading screens, movies, boot | **never**: interpolation is off for the pass and the presenter follows the game's own flip | any of: `Frame_skip_scene_draw`, `Frame_skip_draw_otag` or `Frame_skip_put_env` set (`src/main/cd_loader.c:610`; `src/main/game.c:172`, `:167`); `Frame_prim_bank` not 0; the stage number changed; a 24-bit display mode; the walked list does not begin with the buffer's full clear; no camera record was made this pass (nothing 3D was drawn) |

**The two limits** come from separate captures. Camera placements and motion
overlap even at zero displacement (see Camera fallback below). A missed cut
smears one picture. Rejecting fast motion repeats one picture for 16.7 ms.
The object limit awaits keyed motion data.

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
  2. treat an unkeyed world point as fixed, allowing composition rounding: previous = previous camera x inverse of this camera x this
     view-space position. Use rule 3 for non-world inputs and when scale changes on an unscaled form;
  3. no record, missing keyed history, a reused slot, a cut, a teleport, or an ineligible pass: previous = newest.
     These exclusions take precedence over both transforms.
- **Why this needs no pairing:** every vertex of the newest list carries what it needs; a face that was culled or a tile
  that was outside the window one pass earlier still gets a correct in-between position. Things appear and vanish
  half a pass early at most. The other way round, a tile that left the picture with the newest pass is not in its list
  at all: see "The picture's edge" below.
- **Backdrop:** both passes' sprite chains are drawn, the older shifted forward by half the scroll change and the newer
  shifted back by half; where both cover they are the same picture, and together they leave no bare strip at the edge.
- **Delay:** +16.7 ms against the same capture point; see "Present point" for the net figure.
- **Artefacts:** (1) Rule 2 follows camera motion for an unkeyed world point at equal scale. The object’s own motion
  steps at 30 Hz. (2) Depth order, culling and the detail level are the
  newest pass's: a face seen edge-on may show half a pass early. (3) Screen points made by hand (the radial
  mesh) stay still. The inner points of cut-up faces did too until 2026-12-26: beside their moved corners a turning
  camera then bent walls into zigzags and opened holes in the ground. Their thin gap triangles are made
  anew for each picture in between: see "The gaps of a cut-up face" below. (4) Stages drawn at a scale (scratchpad byte `0x74`) have view space in other units;
  the camera record carries the scale. (5) Animated textures still step at 30.
- **Game-state risk: low.** Hooks read; the records live outside `ps1ram`; the game cannot observe the renderer.
  The proof is the same as P1's: the RAM hash per pass is equal with the feature on and off.
- **Size:** 12 to 16 coder-days. **From the renderer:** V7 (presenter), V8, V9 (the 2D / 3D tag), V10 (the kept list),
  P1 to P3 and P5 (records, lookup, precise positions, the misses); a second vertex attribute (previous position) and
  one push constant (t); a picture target of its own for in-between pictures (renderer-plan item 3: never VRAM). The
  previous position is also what P6 needs for motion vectors: P6 should be built on this resolver.

#### The kept list, as N4 reads it

V10 is built (`src/pc/gpu/vk/framelist.h`; [renderer-plan.md](renderer-plan.md), "The kept frame lists"). The 60 FPS
task asks for "this frame's list with other vertex positions" like this:

- **When.** Right after the flip that ends pass N, list 1 (`framelist_info(1)`, the previous list) is pass N's whole
  list and stays unchanged until the next flip. It must be `FRAMELIST_WHOLE` and `replayable`; a partial list (the
  renderer was just switched), none, or one over the ceiling means no in-between picture for this pass: show the pass
  as it is (rule 3's "not eligible").
- **What.** Walk the entries with `framelist_entry` and `framelist_words`. A `FRAMELIST_DRAW` entry's words are the
  PS1 packet's (colour and command, then per vertex the position word and, by the command's bits, a texture or colour
  word); `vertices` says how many; `framelist_state` gives the area, offset, window, mask, page and blend it was drawn
  under. The entry's own copy of the words is what to draw from: the arena behind `source` is the game's and is
  already being rewritten by pass N+1.
- **Other positions.** Vertex v of an entry was read by the game from `source` + its word index; that address is the
  key R2's records are found by (gterec20a: `pc_precise_lookup(address, screen word)`), and `record[v]` holds the
  record's id once P2 fills it at the moment the entry is added (`framelist_last`; the lookup must happen then: it
  answers for the current addresses only, and pass N+1 writes over them). N4
  resolves each record to its previous position (N3) and gives the renderer both positions and t as vertex data; the
  position word in the list is never changed, so the list stays the proof of what the game drew. An entry with
  `record[v]` = 0 keeps its own position (no motion).
- **Where.** Into the in-between picture's own target, never VRAM (renderer-plan item 3): start from the display
  rectangle as it was when pass N began, then draw the entries whose drawing area lies in pass N's display buffer.
  `framelist_replay`'s filter (`draw`) skips the rest: uploads, copies and fills into texture pages are already in
  VRAM when the in-between picture is drawn, and must not be sent again. `framelist_replay` itself sends unchanged
  words to a GP0 receiver (the equality test's path); N4 adds a second walker beside it that fills the Vulkan vertex
  buffer directly, from the same entries.
- **What it cannot give.** Two passes without a flip between them are one list (the game showed neither alone). A
  frame over the ceiling (16,384 entries or 2,097,152 words: a load) has no usable list. Fills, uploads and copies
  inside the display buffer (the screen clear, a film frame, a framebuffer effect) are entries in draw order and must be
  drawn at their place in the order, unmoved.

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

## N11 source census

### Share routed through main

Run `.venv/bin/python tools/pc/overlay_draw_sites.py` in MJS. Each fraction
counts calls to main / all identified 3D submission calls in that overlay's C,
including alternative source arms. Stage calls queue shadows or allocate sprite
and line primitives for main to project. No stage has a local 3D draw call.
Exclude the shade tests below, 2D links and two inline Effect_sprite_queue
stores (Stg_tile_trigger_wait in 00 and 09, also consumed in main).
An em dash means no calls to count. Main's own pool walks can still draw a
whole stage. The tool prints main, inline, GTE and link counts in that order.

| Stage | Share | Stage | Share | Stage | Share | Stage | Share |
|---|---|---|---|---|---|---|---|
| 00 | 14/14 | 08 | 18/18 | 10 | 10/10 | 18 | — |
| 01 | — | 09 | 16/16 | 11 | 6/6 | 19 | 11/11 |
| 02 | 1/1 | 0a | 23/23 | 12 | 6/6 | 1a | 29/29 |
| 03 | 20/20 | 0b | 17/17 | 13 | 9/9 | 1b | 13/13 |
| 04 | 9/9 | 0c | 9/9 | 14 | 9/9 | 1c | 2/2 |
| 05 | 33/33 | 0d | 10/10 | 15 | — | 1d | 8/8 |
| 06 | 31/31 | 0e | 9/9 | 16 | — | 1e | 11/11 |
| 07 | 9/9 | 0f | 3/3 | 17 | 15/15 | support | 4/4 |

Shell 05 has 1/1 (landing_shot.c Shl05_dispatch_and_register_shot, shadow),
08 has 2/2 (trail below), 02–04, 06–07 and 09–0d have none.
### Test 6: what still moves at 30, stage by stage

Measured from the running game, not from the source census above: `tools/pc/stage_steps.py play` replays the recorded routes with
60 FPS on, and `pc_game --steps-log` looks every primitive the game draws up in the very answers the in-between picture is made from.
No renderer and no card is needed; a run that draws the in-between pictures gives the same numbers. 58 routes, all figures
measured at `e33e1af2c7`; every stage 0 to 30 is reached. A stage is only as well covered as its routes: what they never meet (a foe that is not fought) is not in the table.

- **With a place before**: of all corners that moved in the picture, those whose place in the pass before is known, so that they move at 60.
- **Blended**: passes that have an in-between picture at all. The rest are cuts, menus and loading, where there is nothing between.
- **Handlers**: different game handlers that stepped an object. **Slots reused**: another object in the same slot one pass later; the slot's
  generation keeps the two apart, so none of them is joined.

| Stage | Passes | Blended | Moved corners | With a place before | Handlers | Slots reused | What steps most (share of the stage's stepping picture) |
|---|---:|---:|---:|---:|---:|---:|---|
| 0 Opening ruin | 117588 | 37.4 % | 30915483 | 99.71 % | 45 | 1808 | `Stg_init_or_step_object_f` 78 %, outside the drawers 21 % |
| 1 Title | 200099 | 84.5 % | 7098338 | 98.74 % | 3 | 0 | outside the drawers 89 %, `St01_dispatch_title_picture` 11 % |
| 2 Opening flight | 8998 | 96.8 % | 2842866 | 99.69 % | 13 | 114 | `Stg_glow_update` 52 %, `St02_step_sequence_actor_cd` 34 %, `Stg_animated_actor_frame_update` 8 % |
| 3 Cardon Forest | 67293 | 94.9 % | 34431107 | 99.07 % | 29 | 2091 | `Stg_near_actor_run` 34 %, outside the drawers 23 %, `Stg_dispatch_tile_cube_state` 13 % |
| 4 Apple Market | 63138 | 86.0 % | 25617776 | 95.88 % | 30 | 0 | `Stg_near_actor_run` 69 %, outside the drawers 16 %, `Stg_dispatch_tile_cube_state` 10 % |
| 5 Downtown | 92884 | 92.8 % | 73864651 | 95.09 % | 56 | 1712 | `St05_step_attack_actor_shadow` 29 %, `Stg_update_actor_and_companion` 18 %, `Stg_dispatch_track_actor_state` 15 % |
| 6 City Hall | 98430 | 69.0 % | 61331940 | 94.62 % | 58 | 405 | `St06_step_actor_with_variant_dispatch` 48 %, `St06_step_flyer_modes` 20 %, `St06_table_cue_actor_update` 11 % |
| 7 Attract demo | 13135 | 90.6 % | 2276268 | 87.60 % | 15 | 90 | `St07_dispatch_scheduled_actor_alt` 89 %, `St07_dispatch_scheduled_actor` 10 % |
| 8 Uptown | 36465 | 62.2 % | 29949509 | 98.42 % | 20 | 0 | `Stg_dispatch_track_actor_state` 37 %, `Stg_dispatch_subtype` 32 %, `Stg_dispatch_tile_cube_state` 15 % |
| 9 Ruins | 7824 | 87.0 % | 5511174 | 98.11 % | 15 | 100 | `Stg_run_state_clear_f35C` 41 %, `St09_obj_squash_run_E5CC` 34 %, `Stg_kind_actor_step` 13 % |
| 10 Clozer Woods | 100235 | 93.5 % | 166564709 | 91.38 % | 25 | 3387 | `St0a_woods_boss_obj_call` 90 % |
| 11 Lake Jyun | 79181 | 98.0 % | 92490409 | 85.04 % | 43 | 2903 | `Stg_variant_dispatch` 37 %, `St0b_dispatch_matrix_effect` 23 %, `St0b_step_multipart_clear_damage` 11 % |
| 12 South Cardon | 47876 | 43.8 % | 21255182 | 99.10 % | 17 | 42 | `Stg_dispatch_subtype` 53 %, `Stg_turning_actor_run` 21 %, `Stg_turn_z_variant_update` 18 % |
| 13 Boat Shop | 73187 | 96.0 % | 23780856 | 97.64 % | 18 | 0 | `Stg_slot_emitter_run_variant` 43 %, `Stg_variant_dispatch` 31 %, `Stg_near_actor_run` 12 % |
| 14 Cardon Ruins | 63680 | 98.3 % | 49294771 | 98.06 % | 28 | 199 | `Stg_obj_squash_run` 47 %, `Stg_dispatch_subtype` 12 %, `St0e_dispatch_spawned_child_actor_state` 12 % |
| 15 City Hall | 549 | 78.5 % | 317089 | 98.08 % | 4 | 0 | `Stg_near_actor_run` 100 % |
| 16 Yass Plateau | 1985 | 93.6 % | 2807710 | 98.87 % | 14 | 150 | `Stg_turning_actor_run` 92 %, outside the drawers 6 % |
| 17 Clozer Woods | 1223 | 88.6 % | 2946350 | 99.85 % | 10 | 0 | `Stg_turning_actor_run` 100 % |
| 18 Main Gate | 7059 | 87.8 % | 9342465 | 99.16 % | 8 | 0 | `St12_step_actor_model_matrix` 82 %, `Stg_walker_run` 16 % |
| 19 Clozer Ruins | 60155 | 91.0 % | 36366388 | 91.27 % | 35 | 1302 | `Stg_obj_squash_run` 41 %, `St13_dispatch_actor_chaser` 36 %, `Stg_dispatch_subtype_b` 10 % |
| 20 Lake Ruins | 200851 | 98.3 % | 101653892 | 93.99 % | 28 | 340 | `St14_dispatch_boss_combat` 42 %, `Stg_obj_squash_run` 28 %, `Stg_dispatch_subtype` 7 % |
| 21 Epilogue | 5098 | 96.5 % | 727780 | 93.33 % | 7 | 0 | `Stg_init_and_run_object_b` 82 %, `Stg_init_and_run_object` 10 %, `Stg_init_and_run_object_d` 6 % |
| 22 Flutter's flight | 3349 | 91.2 % | 733303 | 99.73 % | 9 | 131 | outside the drawers 46 %, `Stg_step_height_and_flight_phase` 36 %, `Stg_animated_actor_frame_update_a` 13 % |
| 23 Air battle | 30087 | 98.1 % | 17323850 | 79.38 % | 53 | 293 | `St17_group_12_dispatch_f03_variant` 45 %, `St17_effect_rows_run` 20 %, `St17_step_entry_actor` 9 % |
| 24 Flutter's takeoff | 9117 | 93.4 % | 1405575 | 99.90 % | 6 | 0 | `Stg_build_object_matrix` 99 % |
| 25 Old City | 26161 | 90.9 % | 27897728 | 93.21 % | 29 | 70 | `St19_step_actor_with_attachment_flash` 49 %, `St19_step_actor_with_eight_brightness_updates` 29 %, `Stg_actor_phase_update` 8 % |
| 26 Main Gate | 89192 | 96.1 % | 65025230 | 87.80 % | 59 | 4235 | `MainGate_step_kind_16_actor` 25 %, `St1a_dispatch_indexed_near_effect` 17 %, outside the drawers 10 % |
| 27 Cardon Forest | 38349 | 73.5 % | 14205839 | 99.52 % | 26 | 0 | `Stg_dispatch_subtype` 47 %, `St1b_step_scene_cue_actor` 20 %, outside the drawers 16 % |
| 28 Museum | 2179 | 92.6 % | 176113 | 96.72 % | 3 | 0 | `Stg_near_actor_run` 100 % |
| 29 Sub-City | 90438 | 94.9 % | 113097771 | 91.30 % | 26 | 1885 | `Stg_gunner_run` 37 %, `Stg_linked_part_run` 21 %, `Stg_actor_variant_run` 17 % |
| 30 Ending | 14061 | 99.2 % | 1312465 | 79.49 % | 15 | 0 | `St1e_dispatch_sprite_scroll` 97 % |

**Live handlers seen.**

| Stage | Live handlers (group/index, as the game's tables select them) |
|---:|---|
| 0 | 10/81, 20/00, 20/03, 20/0a, 20/19, 20/1d, 20/1f, 20/35, 40/02, 40/04, 40/05, 40/08, 60/06, 60/0a, 80/00, 80/02, 80/03, 80/04, 80/05, 80/06, 80/09, 80/80, 80/82, 80/83, 80/87, a0/00, a0/03, a0/04, a0/06, a0/09, c0/01, c0/03, c0/04, c0/21, e0/00, e0/01, e0/02, e0/03, e0/05, e0/06, e0/07, e0/08 |
| 1 | 20/00, 20/0a, c0/20 |
| 2 | 20/0a, 20/27, 40/05, 40/06, 40/07, 80/00, 80/01, 80/07, a0/00, a0/07, c0/04, c0/06, e0/0d |
| 3 | 20/00, 20/05, 20/06, 20/09, 20/10, 20/11, 20/13, 20/24, 20/25, 20/26, 20/45, 20/4e, 60/0c, 60/0e, 60/11, 60/15, 80/00, 80/83, a0/00, a0/83, e0/0b, e0/38 |
| 4 | 20/00, 20/05, 20/06, 20/09, 20/0d, 20/0f, 20/11, 20/13, 20/15, 20/16, 20/2a, 20/30, 20/39, 20/3a, 20/42, 20/45, 20/47, 20/49, 20/4c, 20/53, 60/2c, c0/16, e0/0b, e0/19, e0/1c |
| 5 | 10/81, 10/8b, 20/00, 20/05, 20/07, 20/09, 20/0c, 20/10, 20/11, 20/13, 20/15, 20/1a, 20/1c, 20/22, 20/24, 20/28, 20/2a, 20/30, 20/32, 20/38, 20/39, 20/3a, 20/42, 20/4e, 40/00, 40/09, 60/01, 60/04, 60/06, 60/0d, 60/2e, 80/0b, 80/80, 80/82, 80/83, 80/84, 80/85, 80/87, a0/0b, a0/80, a0/83, a0/84, c0/04, e0/0b, e0/0e, e0/0f, e0/18, e0/19, e0/1d |
| 6 | 10/81, 10/8b, 20/00, 20/05, 20/09, 20/0b, 20/0d, 20/0f, 20/10, 20/14, 20/16, 20/20, 20/22, 20/23, 20/24, 20/25, 20/26, 20/28, 20/2a, 20/2d, 20/2f, 20/30, 20/32, 20/3a, 20/3f, 20/42, 20/44, 20/4e, 40/0b, 40/0d, 60/04, 60/06, 60/0f, 60/10, 60/11, 60/29, 60/2d, 80/0c, 80/80, 80/82, 80/83, 80/87, a0/80, a0/83, c0/07, c0/08, e0/0a, e0/0b, e0/13, e0/1d |
| 7 | 20/00, 20/0b, 20/28, 20/2b, 40/09, 40/0b, 80/08, 80/0d, c0/04, e0/14 |
| 8 | 10/80, 20/09, 20/10, 20/13, 20/2d, 20/30, 20/3a, 20/42, 20/49, 20/4a, 20/4e, 20/50, 20/64, 60/04, 60/11, 60/2f, e0/0b, e0/18, e0/19, e0/1d |
| 9 | 10/81, 20/03, 20/13, 20/19, 20/35, 60/06, 80/80, 80/82, 80/83, 80/87, c0/0e, c0/21, e0/00, e0/21, e0/2f |
| 10 | 10/81, 20/00, 20/0b, 20/12, 20/33, 40/01, 40/0b, 60/01, 60/02, 60/03, 60/06, 60/2e, 80/00, 80/0f, 80/80, 80/82, 80/83, 80/85, a0/00, a0/80, a0/83, c0/0d, e0/12 |
| 11 | 10/81, 20/11, 20/12, 20/1d, 20/2b, 20/2c, 20/31, 20/32, 40/09, 40/0b, 40/0c, 60/00, 60/01, 60/02, 60/06, 60/10, 60/12, 60/20, 80/05, 80/0b, 80/0f, 80/10, 80/11, 80/15, 80/19, 80/80, 80/82, 80/83, a0/0b, a0/10, a0/11, a0/80, a0/82, a0/83, c0/04, c0/09, c0/0c, e0/15 |
| 12 | 10/81, 10/8b, 20/00, 20/13, 20/33, 20/3b, 60/01, 60/11, 60/2e, 80/05, 80/0f, 80/80, 80/82, 80/83, 80/85, 80/87, e0/15 |
| 13 | 20/00, 20/09, 20/11, 20/13, 20/1d, 20/38, 20/3a, 20/42, 20/46, 40/05, 40/06, 40/0e, 60/12, 60/14, 80/15, c0/04, e0/19, e0/1c |
| 14 | 10/81, 10/8b, 20/35, 20/37, 20/3e, 40/05, 60/1a, 60/1b, 60/1c, 60/1e, 60/2a, 80/11, 80/18, 80/80, 80/82, 80/87, a0/11, a0/82, c0/0e, c0/13, c0/21, e0/00, e0/08, e0/16, e0/17, e0/2c, e0/2f |
| 15 | 20/09, 20/13, 20/44, 20/53 |
| 16 | 20/33, 20/3b, 60/01, 60/2d, 60/2e, 80/0b, 80/0f, 80/80, 80/83, 80/85, e0/0b, e0/18, e0/19, e0/1c |
| 17 | 20/11, 20/33, 60/01, 60/2e, 80/0f, 80/80, 80/85, c0/0e, e0/0b, e0/28 |
| 18 | 20/10, 20/13, 20/4e, 20/62, 60/14, 80/05, e0/0b, e0/20 |
| 19 | 10/80, 10/81, 10/88, 20/05, 20/11, 20/25, 20/35, 20/37, 20/43, 40/04, 40/11, 60/05, 60/06, 60/09, 60/13, 80/0f, 80/13, 80/80, 80/82, 80/83, 80/87, a0/13, a0/83, c0/04, c0/10, c0/11, c0/14, c0/18, c0/1c, c0/21, e0/00, e0/27, e0/2b, e0/2c, e0/2f |
| 20 | 10/81, 20/03, 20/35, 20/37, 20/3d, 20/4b, 40/05, 40/15, 40/17, 60/09, 60/1a, 60/23, 60/28, 80/0f, 80/17, 80/18, 80/80, 80/82, 80/87, c0/04, c0/0e, c0/17, c0/21, e0/00, e0/16, e0/2c, e0/2d, e0/2f |
| 21 | 20/00, 20/0a, 20/5f, 20/60, 40/09, 40/0b, c0/04 |
| 22 | 20/0a, 20/27, 40/06, 80/06, a0/06, c0/04 |
| 23 | 10/81, 20/00, 20/0a, 20/12, 20/27, 20/32, 20/4f, 20/66, 40/03, 40/06, 40/09, 40/0a, 40/0b, 40/0f, 40/12, 60/00, 60/01, 60/02, 60/07, 80/00, 80/12, 80/14, 80/16, 80/1a, 80/80, 80/82, 80/83, a0/00, a0/80, c0/04, c0/06, c0/0a, c0/1b |
| 24 | 20/0a, 40/05, 40/06, 80/0e, c0/0b, e0/1b |
| 25 | 10/81, 10/88, 20/00, 20/40, 20/41, 20/42, 20/63, 40/09, 40/0a, 40/0b, 60/00, 60/01, 60/02, 80/00, 80/05, 80/0f, 80/1b, 80/1f, 80/80, 80/82, 80/83, a0/0f, a0/80, a0/83, e0/0b |
| 26 | 10/81, 20/03, 20/11, 20/30, 20/35, 20/3d, 20/43, 20/49, 20/57, 20/58, 20/5a, 20/5b, 20/5d, 40/05, 40/06, 40/09, 40/0b, 40/11, 40/13, 40/16, 60/01, 60/09, 60/1a, 60/30, 60/32, 60/33, 60/34, 60/35, 80/0f, 80/18, 80/1c, 80/1d, 80/1e, 80/20, 80/21, 80/80, 80/82, 80/83, 80/87, a0/1c, a0/1d, a0/21, a0/80, c0/04, c0/19, c0/21, e0/00, e0/26, e0/29, e0/2f, e0/31, e0/36, e0/37, e0/3a, e0/3b |
| 27 | 20/05, 20/0a, 20/10, 20/11, 20/13, 20/14, 20/25, 20/2d, 20/49, 20/4e, 20/62, 40/05, 40/06, 60/11, 60/14, c0/10, c0/11, c0/14, c0/1c, e0/0b |
| 28 | 20/13, 20/44, 20/4a |
| 29 | 10/81, 10/88, 20/03, 20/0e, 20/35, 20/37, 20/48, 20/57, 20/59, 20/67, 40/14, 60/01, 60/09, 80/0f, 80/80, 80/82, 80/83, 80/87, a0/82, a0/83, c0/04, c0/1a, c0/21, e0/00, e0/34, e0/35 |
| 30 | 20/09, 20/0a, 20/13, 20/17, 20/26, 20/27, 20/2d, 20/34, 20/38, 20/5c, 40/05, 40/06, 80/22, c0/06, e0/2a |

**After the limits** (m7-limits60x20a, measured on the same 58 routes at `b45fc9d7ca`; the table above and the next one are from before it). The picture that
steps: the boxes of all primitives that step, in pixels, added up over the passes with an in-between picture, against the whole picture of
those passes. Boxes that lie over each other count each, so it is a measure to compare by and no true share of the screen.

| Stage | Before | After | Gone | Stage | Before | After | Gone | Stage | Before | After | Gone |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 0 | 0.75 % | 0.22 % | 70 % | 11 | 22.26 % | 3.99 % | 82 % | 22 | 0.16 % | 0.16 % | 0 % |
| 1 | 0.35 % | 0.35 % | 0 % | 12 | 3.67 % | 0.23 % | 94 % | 23 | 43.13 % | 11.64 % | 73 % |
| 2 | 0.10 % | 0.07 % | 28 % | 13 | 2.41 % | 1.22 % | 49 % | 24 | 0.42 % | 0.00 % | 99 % |
| 3 | 0.34 % | 0.20 % | 41 % | 14 | 2.38 % | 0.34 % | 86 % | 25 | 11.45 % | 0.22 % | 98 % |
| 4 | 2.58 % | 0.44 % | 83 % | 15 | 2.62 % | 0.31 % | 88 % | 26 | 10.19 % | 1.22 % | 88 % |
| 5 | 4.42 % | 0.18 % | 96 % | 16 | 4.19 % | 0.33 % | 92 % | 27 | 0.59 % | 0.34 % | 42 % |
| 6 | 8.39 % | 0.28 % | 97 % | 17 | 5.05 % | 0.09 % | 98 % | 28 | 0.03 % | 0.00 % | 95 % |
| 7 | 10.05 % | 0.02 % | 100 % | 18 | 0.90 % | 0.13 % | 85 % | 29 | 9.50 % | 0.24 % | 98 % |
| 8 | 1.45 % | 0.25 % | 83 % | 19 | 8.20 % | 0.40 % | 95 % | 30 | 12.89 % | 12.46 % | 3 % |
| 9 | 1.11 % | 0.24 % | 78 % | 20 | 2.89 % | 0.33 % | 89 % |  |  |  |  |
| 10 | 26.45 % | 0.57 % | 98 % | 21 | 4.71 % | 0.04 % | 99 % |  |  |  |  |

All stages together, 13.1 % of what stepped before still steps (8,037 million box pixels before, 1,053 million after). By cause, before: no limit 87.8 %,
no key 7.0 %, no record 4.0 %, over the limit 0.9 %, a new part 0.3 %. After: no key 53.3 %, no record 30.4 %, over the limit 14.5 %, a new part
1.8 %, no limit 0. The box pixels over a limit or of a new part
went up, from 98 to 172 million. That is the player (6 before, 80 after; all other kinds together 92 before and 92 after): a limb that turns by
more than a quarter turn in one pass is refused now and goes along with the body. The table before had no limit for turning, and halfway along
the straight line such a limb is drawn too short.
Little changed in stages 1, 22 and 30, which had next to nothing without a limit: in stage 1 most of the rest is over a limit it had before, in stage 22
it is of several causes, and in stage 30 the ending's scrolling picture has no record. Stage 23 still steps most
among the played ones (11.64 %), for its effect rows and sparks.

**What stepped before the limits, by what a player would notice.** Sorted by the picture it covers times how long; only what moves by itself. Standing scenery
is not here: when only the camera moves it is redrawn for the in-between picture like everything else.

Each row was looked at in the game's picture at the route and pass named (the original renderer, the thing's box drawn in). "No box" means that
the recorder gave no place in that very pass: the words come from the picture and the function together. Share: of everything that steps, all stages together.

| Share | Function | Stages | What the player sees | Cause | Looked at |
|---:|---|---|---|---|---|
| 21.4 % | `St0a_woods_boss_obj_call` | 10 | the boss of the Clozer Woods, the big yellow machine | no limit | `card-earned-woods-license` 7126 |
| 6.7 % | `Stg_variant_dispatch` | 11, 13 | the boat on the lake and at the quay | no limit | `card-lake-chained-chapter7` 56611 |
| 5.5 % | `St17_group_12_dispatch_f03_variant` | 23 | the enemy's huge green airship beside the deck, with the big round eye between its guns | no limit | `card-lake-earned-mb-city-gauge` 12390 |
| 4.1 % | `Stg_obj_squash_run` | 9, 14, 19, 20, 26 | the ruins' doors while they open and close | no limit | `card-lake-chained-chapter7` 83863 |
| 3.8 % | `St0b_dispatch_matrix_effect` | 11 | the light effect on the boat's deck | no limit | `card-lake-chained-chapter7` 57237 |
| 3.1 % | `Stg_gunner_run` | 26, 29 | the green gunner robots | no limit | `card-lake-earned-mb-maingate-door-omega` 19315 |
| 2.6 % | `St06_step_actor_with_variant_dispatch` | 6 | the pink, orange and purple machines that fly over the streets at City Hall and drop black bombs | no limit | `card-cityhall-unforged-heal` 12550 |
| 2.5 % | `Stg_slot_emitter_run_variant` | 11, 13 | the spray at the boat's bow | no key | `card-lake-chained-chapter7` 56596 |
| 2.4 % | `St17_effect_rows_run` | 23 | sparks and fire on the big airship | no key | `card-lake-earned-mb-city-gauge` 14856 |
| 2.3 % | `St14_dispatch_boss_combat` | 20 | the boss of the Lake Ruins, tall, with spiked arms | no limit | `card-lake-earned-mb-boss-won` 10856 |
| 2.1 % | `MainGate_step_kind_16_actor` | 26 | the clawed machine with the long spine | no limit | `seg_lake_earned_mb_maingate_omega_through` 22355 |
| 2.1 % | `Stg_spark_class_run` | 10, 11, 23 | sparks and puffs of fire | no key | `card-lake-earned-mb-city-gauge` 13902 |
| 1.9 % | `St0b_step_multipart_clear_damage` | 11 | the purple boss of the lake with the yellow eyes, as tall as the picture | no limit | `card-lake-earned-mb-ruins` 27095 |
| 1.7 % | `Stg_actor_variant_run` | 14, 19, 20, 29 | robots of the ruins and the Sub-City | no limit | `card-lake-earned-mb-street3-out` 5136 |
| 1.7 % | `St1e_dispatch_sprite_scroll` | 30 | the ending's names scrolling up the black screen | drawn straight to the screen | `seg_lake_earned_mb_maingate_omega_through` 58285 |
| 1.7 % | `Stg_linked_part_run` | 29 | a part of the large dark machine beside the green gunners in the Sub-City (the box holds a gunner too) | no limit | `card-lake-earned-mb-street3-out` 5985 |
| 1.6 % | `St13_dispatch_actor_chaser` | 19 | the group of foes with three life gauges in the Clozer Ruins | no limit | `card-lake-earned-mb-clozer-boss` 6562 |
| 1.4 % | `St1a_dispatch_indexed_near_effect` | 26 | the glowing red and yellow ball of the last fight | no limit | `seg_lake_earned_mb_maingate_omega_through` 30650 |
| 1.3 % | `Stg_near_actor_run` | 3, 4, 5, 6, 8, 13, 15, 18, 19, 25, 27, 28 | people of the town, here a man walking past | no limit | `card-lake-earned-mb-ruins` 5993 |
| 1.3 % | `St19_step_actor_with_attachment_flash` | 25 | the big white robot of the Old City | no limit | `card-lake-earned-mb-uptown-win` 19166 |
| 1.2 % | `St1d_actor_and_child_run` | 29 | a robot with a second one joined to it in the Sub-City, small and far away; near, at the left edge, not told apart | no limit | `card-lake-earned-mb-street3-out` 5166 |
| 1.1 % | `Stg_dispatch_subtype` | 8, 12, 14, 20, 27 | the orange van driving | no limit | `card-earned-cardon-arrival-survey` 19365 |
| 1.1 % | `St17_step_entry_actor` | 23 | the small yellow and red airship flying in (no box) | no limit | `card-lake-earned-mb-city-gauge` 5534 |
| 1.1 % | `St06_step_flyer_modes` | 6 | the machine with the orange pilot before City Hall | no limit | `card-cityhall-unforged-heal` 28052 |
| 1.1 % | `St05_step_attack_actor_shadow` | 5 | the giant red walking machine in Downtown | no limit | `card-attack-unforged-win` 28000 |
| 1.1 % | `Stg_turning_actor_run` | 10, 12, 16, 17 | the big grey machine with the skull, close to the camera in the woods | no limit | `card-earned-woods-license` 5176 |
| 1.0 % | `St07_dispatch_scheduled_actor_alt` | 7 | the green pirate in the scene | no limit | `card-lake-chained-chapter7` 124850 |
| 0.9 % | `Backdrop_draw_layers`, `Moji_draw_window_background` | 1; 4, 6, 19, 20 | the sky of the title's town views when it jumps; a text window opening | jump; drawn straight to the screen | `card-attack-unforged-win` 2803 |
| 0.8 % | `Stg_dispatch_track_actor_state` | 5, 6, 8 | the cars and trucks in the streets | no limit | `card-lake-earned-life-ruins-survey` 11617 |
| 0.8 % | `St17_step_model_actor_and_register_near` | 23 | the airship ahead of the deck | no limit | `card-lake-earned-mb-clozer-air-first` 18041 |
| 0.7 % | `St19_step_actor_with_eight_brightness_updates` | 25 | the second big robot of the Old City | no limit | `card-lake-earned-mb-uptown-win` 19149 |
| 0.7 % | `Stg_update_actor_and_companion` | 5 | a big red machine rolling into the Downtown street | no limit | `card-attack-unforged-win` 7710 |
| 0.6 % | `Stg_actor_variant_run_alt` | 29 | the tall pink machine in the Sub-City street | no limit | `card-lake-earned-mb-street3` 5286 |
| 0.6 % | `St06_table_cue_actor_update` | 6 | an actor of the City Hall scenes, close up | no limit | `card-cityhall-unforged-heal` 31269 |
| 0.6 % | `St0a_update_timed_scene_actor` | 10 | the green pirate in the woods' scene | no limit | `card-earned-woods-license` 5491 |
| 0.5 % | `St1a_dispatch_velocity_trail` | 26 | the bright columns of light in the last fight | no limit | `seg_lake_earned_mb_maingate_omega_through` 30900 |
| 0.5 % | `Stg_actor_phase_update` | 20, 25 | the brown block that stands up in the Lake Ruins | no limit | `card-lake-chained-chapter7` 107179 |
| 0.5 % | `St17_dispatch_group_orbit_actor` | 23 | the flying machine of the air battle | no limit | `card-lake-earned-mb-city-gauge` 21154 |
| 0.5 % | `Stg_dispatch_subtype_b` | 6, 19, 23, 25 | the floor he stands on in the ruins (a lift) | no limit | `card-lake-earned-mb-clozer-active-flutter` 9005 |
| 0.5 % | `St1a_dispatch_carried_shot_effect` | 26 | a shot carried by the clawed machine | no limit | `seg_lake_earned_mb_maingate_omega_through` 22494 |
| 0.5 % | `Effect_draw_radial_mesh` | 26 | the burst of light in the same fight | drawn straight to the screen | `seg_lake_earned_mb_maingate_omega_through` 22564 |
| 0.5 % | `Stg_ground_obj_run` | 19, 26 | the small tower-shaped foe in the corridors of the Main Gate | no limit | `card-lake-earned-mb-maingate-omega-gauge` 6028 |

Together that is about 87 % of what steps. No function below the table has more than 0.5 %; `stage_steps.py table` prints them all. Input
at random (62 runs, two in every stage) found three more, which the routes hardly meet, all in stage 9: `St09_step_ground_offset_actor`,
`Stg_actor_with_children_frame` and `St09_dispatch_leaper`, all without a limit. By cause, all stages together: no limit 87.7 %, no key 7.0 %,
no record (lines, pieces drawn straight to the screen) 4.0 %, a jump over its limit 0.9 %, a part new in this pass 0.3 %.

**Why.** By far the most was one cause: `continuous()` in `src/pc/features/interp/between.c` blends a model only when its kind is in a table
of measured limits, and that table was measured on the opening and the boss of stage 0 alone. Since m7-limits60x20a every kind the routes
draw has its row, made by one rule from the recorded steps ("The limits" under "N8 consumer contract").

**What was repaired.** A shadow, trail, ring or quad whose place in the game code declared no part number (`PC_HOOK(key_part, n);`, as in N9).
Primitives counted on the same routes, before and after:

| Stage | Place | Kind | Stepped before | Of the repaired: smooth now | Still without a key |
|---:|---|---|---:|---:|---:|
| 2 | `St02_step_tumbling_arc_fx` | shadow | 49 | 98 | 0 |
| 5 | `Stg_sprite_drop_step` | shadow | 253 | 253 | 0 |
| 6 | `Stg_step_jittered_quad_effect` | effect sprite | 256033 | 302817 | 0 |
| 6 | `Actor_step_pool_20` | shadow | 19781 | 27462 | 0 |
| 6 | `Stg_update_flyer` | shadow | 1103 | 1123 | 0 |
| 10 | `Stg_ring_rows_emit_expand` | effect sprite | 26256 | 24846 | 0 |
| 10 | `Stg_ring_rows_emit_fade` | effect sprite | 33882 | 33933 | 0 |
| 10 | `Stg_row_prims_emit` | effect sprite | 6072 | 6306 | 0 |
| 10 | `St0a_update_scaled_model` | shadow | 297 | 1785 | 0 |
| 10 | `St0a_woods_homing_object_obj_call` | shadow | 10680 | 12483 | 6 |
| 10 | `Stg_sprite_drop_step` | shadow | 259 | 260 | 0 |
| 11 | `St0b_draw_homing_trail_quads` | effect sprite | 16605 | 18108 | 5 |
| 11 | `Stg_homing_shot_draw_quads` | effect sprite | 53565 | 62714 | 8 |
| 11 | `Stg_object_step_then_fill_packet` | effect sprite | 28968 | 28973 | 24 |
| 11 | `Stg_ring_rows_emit_expand` | effect sprite | 11422 | 10541 | 0 |
| 11 | `Stg_ring_rows_emit_fade` | effect sprite | 4838 | 4866 | 0 |
| 11 | `Stg_row_prims_emit` | effect sprite | 1124 | 1066 | 0 |
| 12 | `Stg_sprite_drop_step` | shadow | 515 | 517 | 0 |
| 14 | `Stg_hoverer_run` | shadow | 33145 | 52539 | 0 |
| 16 | `Stg_sprite_drop_step` | shadow | 317 | 317 | 0 |
| 17 | `Stg_sprite_drop_step` | shadow | 30 | 30 | 0 |
| 20 | `Stg_hoverer_run` | shadow | 5527 | 9560 | 0 |
| 23 | `St17_draw_interpolated_sparks` | effect sprite | 1014 | 4905 | 0 |
| 23 | `St17_draw_sphere_quads` | effect sprite | 18121 | 19229 | 0 |
| 23 | `Stg_homing_shot_draw_quads` | effect sprite | 1296 | 1453 | 0 |
| 23 | `Stg_ring_rows_emit_expand` | effect sprite | 2654 | 2502 | 0 |
| 23 | `Stg_ring_rows_emit_fade` | effect sprite | 4283 | 4293 | 0 |
| 23 | `Stg_row_prims_emit` | effect sprite | 576 | 576 | 0 |
| 25 | `St19_sparks_step_draw` | effect sprite | 25129 | 24786 | 0 |
| 25 | `Stg_homing_shot_draw_quads` | effect sprite | 862 | 965 | 0 |
| 25 | `Stg_ring_rows_emit_expand` | effect sprite | 7540 | 7053 | 0 |
| 25 | `Stg_ring_rows_emit_fade` | effect sprite | 3924 | 3929 | 0 |
| 25 | `Stg_row_prims_emit` | effect sprite | 1664 | 1678 | 0 |
| 25 | `Stg_sprite_drop_step` | shadow | 255 | 255 | 0 |
| 26 | `MainGate_draw_spark_quads` | effect sprite | 3843 | 8929 | 0 |
| 26 | `St1a_draw_packet_row` | effect sprite | 3393 | 4455 | 0 |
| 26 | `Stg_draw_radial_bands` | effect sprite | 11794 | 11103 | 0 |
| 26 | `Stg_hoverer_run` | shadow | 8555 | 9140 | 0 |
| 26 | `Stg_sprite_drop_step` | shadow | 1235 | 1252 | 0 |
| 29 | `Stg_sprite_drop_step` | shadow | 6046 | 6047 | 0 |
| 30 | `Ending_queue_fixed_shadow` | shadow | 1901 | 1948 | 0 |

**Not repaired, each needs something new** (the recommendation in brackets):

- Sparks of `Stg_spark_class_run` and `St17_effect_rows_run` (stages 10, 11, 23): a spark's slot is used again by a new spark in the same
  record, so its number alone would join two sparks (a birth mark beside the slot, set where the spark is started).
- `Stg_draw_slot_*` of stages 11 and 13: the writer is not told which slot it draws (the slot's number handed over by its caller).
- The shadow of the leaper of stages 9, 14 and 19 (`Stg_leaper_frame_update`): when it picks its next move the game steps it twice in one pass and
  queues two shadows of one record, so it loses its key from then on (a rule for which of the two counts).
- Lines (`Stg_fx_spark_line`, `Shl08_draw_trail`): the kind is off because no pair was ever seen right (declare parts, then prove it in a run).
- Pieces drawn straight to the screen (`Effect_draw_radial_mesh`, the scrolling pictures of stage 30, the title's strip): they have no
  place in the world to blend (their own corners from the pass before, as the sky has its own rule).

### The six files that load the GTE

Paths below are under `src/ovl/`. All nine routines load the view at scratch +8, then use
MVMVA and RTPS three times each. They compare the player's depth with an interpolated
edge depth and check whether its screen x lies between the endpoints. The result is a
shade at +0x40 (0x02404040 or 0x808080). **None emits a face or saves screen vertices
for drawing.** Leave these tests on the logic pass. A projection alone must not claim a
primitive. Use the owning slot and generation when its model actually draws.

| File | Function (first load line) |
|---|---|
| st00/ruin_objects.c | Stg_tile_trigger_update (815) |
| st09/tile_triggers_and_shootables.c | Stg_tile_trigger_update (603), St09_obj_squash_run_E5CC (1062), Stg_obj_squash_run (1417) |
| st0e/switches_and_objects.c | Stg_obj_squash_run (2085) |
| st13/objects_and_actors.c | Stg_obj_squash_run (2039) |
| st14/stage_objects.c | Stg_obj_squash_run (1881) |
| st1a/quad_actors_shutters.c | Stg_obj_squash_run (924), MainGate_shade_tile_companion (1817) |

### Where the model key belongs

In `src/main/world_draw.c`, carry pool, slot, allocation generation and handler
from the four indirect calls in `Actor_draw_pools_10C` (child/60 +0x88),
`Actor_draw_pool_48` and `Actor_draw_pool_50` (80/E0 +0x14). Clear it on return,
including early culls. Reject a changed model or submesh. R,T below are the view at +8.

| Handler | Projection and later hook |
|---|---|
| Model_draw_billboard (4435) | Transform +8 centre with R and +0x30 translation, retransform scaled centre with T when scaled. Save view centre and size before the identity load at 4495. RTPT uses view corners, so identity alone loses motion. Synthesized opposite corners need reconstruction or rule 3. |
| Model_draw_placed (4577) | Cull +0x24 with +0x30 translation. Scale position and +4 matrix by the stage shift. Key the final +0xC0 load (4663) before Mesh_draw_textured. |
| Stg_model_draw_colour_attributes (slot 4, 4805), Stg_model_draw_indexed_colours (5, 4972), Stg_model_draw_sequential_colours (6, 5157) | Cull rec->pos with R,T, select near/mid/far at 0x2BD/0x709. Like placed, form R × rotation column by column and R × position + T, here without the shift. Key +0xC0 at 4854/5021/5206 before the corresponding Mesh_draw_* call. Include pos.pad when flag 0x20 selects a block. Colour indexing does not change the transform. |
| Model_draw_jointed_st17 (3900) | Two calls in Model_draw_jointed_pools (4123/4139), class40 or D_8009F108. +0x14 tests visibility. For each enabled joint i, JOINT_TURN uses +0x240 or +0x1E8, translation is R × offset[i] (+0x180) + T. Key the final +0xC0 load before Model_draw_block_bounded by pool, slot, generation and i. |

`src/main/model_tables.c` allocates `Effect_take_sprite_primitive` and
`Effect_take_line_primitive` from the current scratch +0x70 cursor. Save the source
slot, generation and element index beside the queue at allocation or inline append
(e.g. st00/ruin_objects.c Stg_tile_trigger_wait), consume at Effect_draw_queued_sprites
or Effect_draw_queued_squares. Never pair by queue order. In `src/main/shadow.c`
track the actor at Shadow_queue_actor and its unclamped sibling. Shadow_queue_at_ground
needs the caller's owner when the position is temporary.

In shl_08/homing_shot.c, Shl08_draw_trail packs **both z values** alongside
saved xy pairs. These are 3D lines, but segment number measures age. The copies
at lines 139–142 move the old head to +0xD4, then on successive updates to
+0xDC, +0xE4 and +0xEC. The oldest sample drops out. A surviving sample
changes slots and brightness, and allocation may skip a segment. Neither
allocation site declares a part. Leave all four lines unkeyed until there
is a way to carry sample identities through the shift.
In support/support_screen.c, Support_draw_models passes SUPPORT_CMD_A/B to
Model_draw_jointed. Use buffer identity plus model lifetime and joint. In
Support_draw_weapon_list tag Model_draw_placed with record_index (0–39) and
item identity. Cut on menu entry or record rebinding. Support_interpolate_view
feeds Support_draw_view → Scene_view_draw directly, a separate camera from play.

### Packet positions without a vertex record

Use rule 3 at these packet writers. The identifiers describe what a future 2D
hook could track if needed. Never match a screen corner just because it equals
the output of a recent projection.

| File and function | What determines screen xy |
|---|---|
| st01/title_screen.c St01_draw_title_strip, st1e/sprite_scroll_textures.c Stg_draw_scroll_sprite | Picture and row, or scroll mode, sprite index and supplied y |
| st02/flight_motion.c Stg_glow_draw, Stg_burst_draw | Effect slot/generation and glow entry scale about (160,120), or burst slot/generation and stored x,y with changing extents |
| st1a/effects.c Stg_step_spinning_sprite, st1a/main_gate_scenes.c MainGate_draw_red_fan | Effect slot/generation and integrated xy/turn, or supplied centre and radius with segment 0–23 |
| support/support_screen.c Support_draw_weapon_list and Support_draw_weapon_gauge | Panel position, list row and gauge segment. Keep UI separate from the placed models. |

Full-screen tiles and draw modes stay on the current pass (st00/stage_entry_and_intro_cues.c,
st02/opening_flight_scene.c, st0a/woods_scenes_and_hopper.c, st0b/lake_entry_scenes.c,
st1a/main_gate_scenes.c, st0b/scene_and_near_actors.c, st1a/finale_scene.c and st17's
St17_draw_screen_tint, St17_draw_screen_flash and St17_draw_subtractive_fade_tile).
st05/title_intro_raid_scenes.c St05_draw_title_loader_background_tile copies prepared packets.
Stg_vram_strip_scroll (09/0e/11/14) and st0b/lake_encounter.c Stg_scroll_vram_strips
link VRAM moves, with no vertices to blend.

### Camera paths outside the reset list

**How to repeat the count.** In the C bodies under `src/main` and `src/ovl`,
strip comments and group calls by Camera_* callee and caller (file and function).
Count a pair once across branches and repeated calls. Start outside Camera_*
so internal helpers do not count again. Exclude the two queries get_shot_pitch
and is_blending. This gives **447 pairs across 20 entry points** including
queued changes. The names below omit Camera_.

| Path | Callers per entry point | Decision |
|---|---|---|
| Script | init_scene_motion 89, step_scene_script 105 | Cut on placement, keep continuous motion. |
| Dialogue and handoff | move_start 5, move_start_scene_hold 59, move_end_scene_restore 63, set_move_start 1 | Keep blends, cut on a new starting pose or restore. |
| Reset | reset_behind_player 7, reset_to_player 57, scene_reset 2, start_player 5 | Cut. |
| Follow and aim in main/actor_actions.c | replace_queued_command 2, reset_aim_view 2, reset_follow_state 2, set_aim_pitch 1 | Check the applied command and final pose. Cut on the first direct aim heading, even during a position blend. Keep subsequent tracking. |
| Frame and view | scene_step 1 (Game_step_frame), aim_at_target 1 (Title_update_scene_frame), build_orbit_matrix 1 (Scene_view_draw) | Keep each view separate and cut on a change of view. |
| Area | translate 1 (Game_play_state) | Cut as described below. |
| Shake | set_shake_from_distance 38, set_shake_offset 5 | Keep decaying shake eligible. |

The shake calls come from main/{actor_actions,camera,effect_scale_radial,stage_fx}.c
and overlays shl_03, st00, st05, st06, st09, st0a, st0b, st0d, st14, st17, st19
and st1a. Check direct writes separately, including stores through aliases of
Camera_eye_object and Camera_work, motion words, position and view offsets.
Exclude reads and script pointer selection (including the two Scene_door
phases in collide_moji_hud.c). Outside Camera_* the main writers are
Game_play_state and camera.c's func_80039CA0 (yaw and pitch offsets).
The overlay table groups **32 writer functions** (5, 4, 6, 4 and 13 in row
order). These can also call helpers, so the counts overlap.

**CUT on an area change without a fade.** In `src/main/game_states.c`, step 2 of
`Game_play_state` handles `spawn->mode == -1`. Outside a scene it adds the
spawn displacement to `Camera_position_block`, calls `Camera_translate` and
shifts the surviving objects with `Pool_free_or_shift(0x1FE, vec)`. The view
can look continuous even though the previous transforms use the old origin.
I recommend discarding the previous camera and object poses for this pass.
That also covers the active-scene branch, which frees objects instead of
shifting them. Translating the history would require tracking every survivor.

| Caller | Interpolation decision |
|---|---|
| `src/main/collide_moji_hud.c` Moji_cmd_A5_aim_camera | Both Camera_move_start_scene_hold and Camera_move_start blend toward a target. Keep the blend eligible. Cut when the restore starts the player camera. |
| st03/area_spawns_and_forest_scenes.c Stg_step_city_gate_unlock_scene and Stg_step_citizens_card_scene, st06/license_scene.c Stg_city_hall_step_scene, st08/near_actors.c Stg_step_painter_scene | Keep Camera_move_start blends eligible. Check direct replacements separately in the writer table below. |
| st05/title_intro_raid_scenes.c St05_finish_title_player_handoff | Cut at Camera_move_end_scene_restore and Camera_set_move_start. Blend from the newly seeded pose on subsequent passes. |

`src/main/scene_script.c` Camera_init_scene_motion seeds the eye. Camera_step_scene_script
can replace position, orbit or target (10, 11, 15 hex), change follow/aim (03–06, 14)
or set rates (12, 13, 16) which advance even while stopped. Camera_build_eye also
follows Scene_slot_actors and chooses Camera_set_orbit_view or Camera_aim_scene_at_point.
Mark discontinuities at vector replacements and changes of subject, including slot reuse.
Changing D_800BC7F0 alone only selects commands. Check the final view delta too, since
overlays can write Camera_eye_object directly. Keep continuous pans eligible.

| Direct placement or motion | Overlay writers |
|---|---|
| Vertical movement and sway | st00/ruin_objects.c St00_step_fall_to_y0_then_land_fx, St00_tick_scroll_and_spawn_side_effects and St00_scroll_back_16_and_advance_a/b, st00/stage_entry_and_intro_cues.c St00_step_cue_callback_with_scroll_sway |
| Shot setup | st03/area_spawns_and_forest_scenes.c Stg_step_forest_north_scene, st05/stage_objects.c St05_step_actor_camera_cut and st1b/flutter_story_scenes.c Flutter_begin_scene_dialogue replace position and angles. st04/gate_tour_actors.c St04_step_face_player_message sets Camera_work blend position, distance, yaw, pitch and weight for dialogue. |
| Eye and orbit words | st03/area_spawns_and_forest_scenes.c Stg_step_forest_turn_scene, st04/gate_tour_actors.c Stg_step_north_gate_camera, st05/tossed_object.c St05_step_scene_670, st06/license_scene.c Stg_city_hall_step_scene (also increments), st0d/boat_shop_scenes.c St0d_animation_preview_setup, st1b/flutter_story_scenes.c Flutter_step_scene_dialogue |
| Tracking or staged shots | st05/roamers_and_spawns.c Stg_step_downtown_camera_scene, st08/near_actors.c Stg_step_painter_scene, st08/walkers_and_painter.c Stg_step_actor_introduction, st08/area_spawns_and_score_scene.c Stg_update_score_scene |
| Offset shake (D_800BC7D4 is y) | st02/opening_flight_scene.c Stg_scene_step_start, st05/title_intro_raid_scenes.c Title_step_disc_loader, st0b/scene_and_near_actors.c St0b_step_scene_cue_color_flash and St0b_step_cued_jitter, st17/air_battle_timeline.c St17_cue_06_request_entry_1_with_jitter, st19/cutscene_cues.c phases 00–05 including St19_step_phase_03_linked_actor_cues |

### N7 camera placement sites

The observer records the incoming pass. Each bit below records execution, even
when the replacement pose equals the previous pose. A stage or area change
also invalidates the pair. Paths start at `src/`. The observer injects these
markers only in its disposable build. The presenter should set
`PcInterpPass.camera_reset` for a placement and clear it at the pass boundary.

| Bits | File and line | Placement, in bit order |
|---|---|---|
| 0–4 | main/camera.c | Camera_scene_reset, Camera_reset_to_player, Camera_start_player (also Camera_move_end_scene_restore), Camera_reset_behind_player, Camera_run_queued_command restore |
| 5–8 | main/camera.c | Camera_set_move_start, Camera_reset_aim_view home copy, Camera_reset_follow_state pitch and distance, Camera_set_follow_pose |
| 9 | main/scene_script.c:372 | Camera_init_scene_motion seeds the scripted camera |
| 10–17 | main/scene_script.c:606,610,614,618,622,626,635,640 | Camera_step_scene_script commands 03, 04, 05, 06, 10, 11, 14, 15 hex. Count even repeated subject and mode selections conservatively. Rate commands remain motion. |
| 18 | main/game_states.c:270 | Game_play_state seamless area transfer |
| 19–20 | ovl/st06/license_scene.c:356,390 | Stg_city_hall_step_scene replaces the eye twice |
| 21 | ovl/st04/gate_tour_actors.c:892 | St04_step_face_player_message sets the talk shot |
| 22–23 | main/scene_script.c:400,411 | Camera_set_motion_position, Camera_set_motion_angles |
| 24–25 | ovl/st03/area_spawns_and_forest_scenes.c:2115,2269 | Stg_step_forest_turn_scene, Stg_step_forest_north_scene |
| 26 | ovl/st04/gate_tour_actors.c:277 | Stg_step_north_gate_camera |
| 27–29 | ovl/st05/stage_objects.c:7292, tossed_object.c:859, roamers_and_spawns.c:254 | St05_step_actor_camera_cut, St05_step_scene_670, Stg_step_downtown_camera_scene setup. See bit 43 for tracking entry. |
| 30–33 | ovl/st08/near_actors.c:204,260, walkers_and_painter.c:268, area_spawns_and_score_scene.c:912 | Stg_step_painter_scene twice, Stg_step_actor_introduction, Stg_update_score_scene |
| 34–35 | ovl/st0d/boat_shop_scenes.c:1170, ovl/st1b/flutter_story_scenes.c:109 | St0d_animation_preview_setup, Flutter_begin_scene_dialogue |
| 36 | main/camera.c | First follow pass after the scene releases control (Camera_follow_frames == 1). Covers mode-only endings without a separate reset. |
| 37 | main/camera.c | First direct aim heading. All three branches share one entry state across the transition, endpoint and settled tracking. |
| 38 | main/camera.c | First locked position and heading in Camera_step_behind_player. Apply the player step test during lock. |
| 39–40 | main/camera.c | First direct target heading in case 2 and first direct player heading in the default follow arm. Apply the player step test in the latter. |
| 41 | ovl/st08/walkers_and_painter.c:328 | Second shot in Stg_step_actor_introduction. |
| 42 | main/camera.c | Idle pitch reset in Camera_reset_aim_view. |
| 43 | ovl/st05/roamers_and_spawns.c:288 | First downtown tracking update after a gap. |
| 44–45 | main/camera.c | Player or target position tracking resumes after another path. Bit 36 already covers initial follow. |
| 46 | main/camera.c | First direct aim position after blending. Heading entry (37) can precede it by eight passes. |
| 47 | main/scene_script.c:355–357,669–671 and tests/pc_interp_census.c | Script target overflow or look-at origin crossing a signed boundary with a half turn. |

A single mask can include both a seed and the direct writes that follow it.
Count the pair once. Compare only consecutive single-view passes of the same
run. The overlap ledger gives run, destination pass, stage, area, scene flag,
squared eye distance, absolute shortest yaw and pitch changes and all matching
sites. Unmarked entries distinguish ongoing scene motion from ordinary play.
This measures agreement with the placement rule. It cannot detect an unknown
writer whose movement also falls inside the fallback limits.

### Camera fallback

**N4 follow cuts.** For adjacent single-view passes in the same map, keep
the existing entry bits. The player's placement is cut at run time, by the
rule below, and has no hook of its own. Also compare the player positions sampled at
`Camera_scene_step` after the queued command. When the destination
follows the player (normal 5 or first 36, turning 7, locked 38, default
40), take each signed 16-bit modular difference and sum its square in
64 bits. Above 128², show the new picture immediately, even inside the
camera limits. Equality is motion. Keep continuous falls when the step differs
from the preceding step by at most three units (gravity adds three each pass).
A fall passes 128 after some 43 passes (`seg_clozer_key535`, passes 5154 to
5172, falls 126 to 180 a pass): without that exception the window would be back
at 30 pictures a second until the landing.
Path 37 (aim) is outside the rule on purpose: it sets the aim heading even while
the position still blends, so the step of the player says nothing of the step of
the camera there. Bit 46 guards the later switch to direct position. Scripted shots and target tracking
can hold still while the player moves elsewhere.

Across the played runs, after map and bit cuts, the fastest followed
step apart from the known Flutter restore is an Uptown run. In
`card-lake-chained-chapter7` at 32463, UP is held before the jump at
32470. The player and eye both move (104, 2, 7), length √10869 ≈ 104.25.
The next two steps are 52 units each. Rounding up to the next power of
two leaves 23.75 units of margin. Turning and locked maxima are 77.67
and 68.07. In contrast, `Flutter_step_post_maingate_scene`
(`ovl/st1b/flutter_story_scenes.c:1054–1059`) saves (−3648, −1, −135).
The step from (0, −1, 0) occurs **after** bit 36, on path 5 at pass
79797 of `seg_ch9_clozer_mb_ending`. All seven copies are caught cuts.

On consecutive path 5 passes also cut when shortest yaw exceeds 512
and the destination consumed no horizontal mouse turn. This catches
eight copies of the Clozer lift snap without cutting deliberate flicks.
In `seg_clozer_boss_card` at 133652 the player stays at (256, −1154,
−2335). The lift sets saved facing to 0x7ff in
`Stg_entry_object_wait_player_use` (`ovl/st13/objects_and_actors.c:757–767`).
`Player_step_input` restores rotation with the pose (actor_actions.c:175–202).
The facing is inferred from code. The captured yaw sequence checks it.
Adding 0x800 gives 4095, so from 1044 the shorter arc goes down 1045.
`Camera_yaw_limit` snaps to 4095 + 512 modulo
4096 = 511. The following steps to 383, 287 and 215 match the stationary
turn rate. Only the initial 533-unit turn is a cut.

Run `tools/pc/interp_census.py` after the PS1 and PC builds. The charged
manifest supplied 373 runs, including generated cards and Continue chains.
Opening, snap turns (96 handler passes) and 500% aim bring that to 376.
Split off a run when the player's signed modular Y step is greater than
1024 downward for 128 consecutive passes. That travels more than two full
16-bit spans without landing. This catches 25 runs, including the 21 void
falls that generated 157,626 rejections at 1024 / 96 before the player test.
The stage Continue
cards retain a start position without a floor (see ../pc-stagecards.md).
The player rule flags 294,906 fall pairs as jumps. Keep that column
separate. It contains stageNN-continue for NN = 02, 04–09, 11–16,
19, 20, 22–26, 28 and 30, plus `card-lake-earned-life-clozer-air-win-survey`,
`card-lake-earned-mb-city-gauge` and `card-lake-earned-mb-clozer-air-win`.
The 351 remaining runs have 9,708,381 passes, 351 starts and 877,750
other passes without one view on both sides. Of 8,830,280 comparable
pairs, 120,516 are cuts including the 15 observed follow cuts.
The unmarked play maximum is 1393 / 1488 / 126 (Euclidean eye rounded
up, absolute shortest yaw and pitch, independent maxima).

A false rejection repeats one picture for 16.7 ms. Minimize integer eye
distance first, then integer angle, allowing at most one false rejection
per thousand comparable pairs overall and one per hundred separately
for runs entering aim (path 37) and the mouse replay. The flick column
adds a separate one-percent budget to the ruling for consumed flicks.
Count each pair once per applicable column. Only unmarked motion can
be falsely rejected. The last column never enters the budget.

| Eye | Angle | Played (8830280) | Aim (6606846) | Mouse (657) | Flick (20) | Fall (485663) |
|---:|---:|---:|---:|---:|---:|---:|
| 64 | 64 | 114032 | 89925 | 83 | 20 | 10037 |
| 64 | 96 | 91505 | 68191 | 68 | 20 | 9882 |
| 64 | 128 | 90321 | 67007 | 68 | 20 | 9882 |
| 64 | 256 | 90311 | 66997 | 68 | 20 | 9882 |
| 128 | 64 | 74989 | 68782 | 78 | 20 | 331 |
| 128 | 96 | 34362 | 32666 | 40 | 20 | 79 |
| 128 | 128 | 9081 | 7431 | 24 | 20 | 77 |
| 128 | 256 | 9071 | 7421 | 24 | 20 | 77 |
| 256 | 64 | 72267 | 66312 | 78 | 20 | 289 |
| 256 | 96 | 30267 | 29472 | 40 | 20 | 7 |
| 256 | 128 | 856 | 603 | 20 | 20 | 5 |
| 256 | 256 | 406 | 351 | 20 | 20 | 0 |
| 512 | 64 | 72239 | 66284 | 78 | 20 | 289 |
| 512 | 96 | 30239 | 29444 | 40 | 20 | 7 |
| 512 | 128 | 802 | 575 | 20 | 20 | 5 |
| 512 | 256 | 325 | 305 | 20 | 20 | 0 |
| 1024 | 64 | 71954 | 65999 | 78 | 20 | 289 |
| 1024 | 96 | 29954 | 29159 | 40 | 20 | 7 |
| 1024 | 128 | 517 | 290 | 20 | 20 | 5 |
| 1024 | 256 | 40 | 20 | 20 | 20 | 0 |
| 1393 | 1488 | 0 | 0 | 0 | 0 | 0 |
| 1392 | 2048 | 2 | 0 | 2 | 2 | 0 |
| 1393 | 1487 | 20 | 0 | 20 | 20 | 0 |

Overall and with aim alone added, 130 / 128 fits. The mouse replay
raises that to 989 / 1488. The 20 alternating ±2000 flicks at 500%
sensitivity permit zero rejections. They force 1393 / 1488 even when
searching beyond the grid. Accept equality. Use modular eye differences
per axis, keeping object displacement full width with its own 1024 limit.
The worst false rejection rate is zero per minute across all 351 runs.
The 8,709,764 motion pairs split into 6,005,543 ordinary play pairs
and 2,704,221 scene pairs. Scene maxima are 694 / 1207 / 79.
The overlap ledger covers 7,675,657 pairs
across 1,883 distinct motion triples.

The 451 rows in `tests/camera_stores.tsv` classify main and overlay stores.
The independent address scan distinguishes eye-object z at +0x18 from
the unused work field at the same offset. The score scene seeds z under
bit 33 and then pans to a clamp. The overlap ledger records every shared
triple with its destination and sites. The outlier audit reconstructs all
fields, including raw and wrapped displacements and signed angles.

In `seg_ch9_clozer_mb_ending` the scripted target stays at (5, −700, 0)
with rate (0, 0, 0). Before orbit reconstruction the look-at origin is
(0, −700, z). Its z decreases by 16 each pass. At 91041 and 95137 it
wraps from −32756 to 32764, one 65536 / 16 period apart. The displayed
eye stays at (0, −700, 0) but yaw flips from 2048 to 0. Mark both as cuts.
At 93087–93090 z runs through 28, 12, −4, −20 and yaw through 3981,
3839, 2632, 2208. The closest sampled horizontal distance is √41,
so the 142, 1207 and 424 steps are continuous motion past the target.

## Recommendation

Build **B** with present point **P1**, the option off by default (`graphics.frame_rate = 30`, the 1.0 picture), in this
order: the pass-eligibility and cut rules first (they are pure functions of recorded values and can be tested without a
GPU), then the world-only version (rule 2 for world points, rule 3 for other inputs or scale changes on unscaled forms), then object keys for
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
| N2 (done) | Record extension: view-space position, input vector, transform number; the camera hook in `Scene_draw_step` and `Scene_view_draw` | `src/pc/features/precise/record.c`, hook lines in `src/main/world_draw.c:1619,1686`, two passes in `src/pc/features/interp/history.c` and `history.h` | P1 | RAM-hash test equal; record sizes on record |
| N3 (done) | Pure previous-position resolver and screen blend, rules 1–3 | `src/pc/features/interp/resolve.c` and `.h` | N1 | Synthetic camera and object twins below |
| N4 | Replay the kept list into a private target with corners blended on the CPU | `src/pc/features/interp/between.c`, `gpu_select.c`, `gpu_vk.c` | V10, P3, N3 | test 3 |
| N5 (done) | Presenter pacing: P1, t per vblank from the last interval, fall-back to the game's flip; the per-vblank log | `src/pc/gpu/vk/present.c`, `src/pc/features/interp/pace.c` (new) | V7, N1, N4 | test 7 |
| N6 (done) | The option row `graphics.frame_rate` wired (`now`), greyed out without the Vulkan renderer | `src/pc/features/options/option_table.c` row, `src/pc/features/interp/frame_rate.c` | N5, the options-menu task | tests 1 and 2 in a job |
| N7 (camera measured, object pending) | Limits from a capture, replay run and tables | `tools/pc/interp_census.py`, this note | N1, N2 | test 5 |
| N8 | Object keys 1: Mega Man's parts, jointed models' joints, placed models; generation hooks in the `Pool_take_*` functions; rule 1 | hook lines in `src/main/world_draw.c`, `src/main/pool_alloc.c`; `resolve.c` | N3 | test 4's object scene; test 6 for one stage |
| N9 | Object keys 2: the `Model_slot_draw_handlers` handlers, effect sprites and squares, shadows (the actor address kept beside the queue, outside game memory) | hook lines in `src/main/world_draw.c`, `src/main/model_tables.c`, `src/main/shadow.c` | N8 | test 6 |
| N10 (done) | Backdrop layers: the hooks, the shifted chain and its added tiles | hook lines in `src/main/world_draw.c`, `src/pc/features/interp/backdrop.c`, `gpu_select.c` | N4 | a turning camera shows no step in the sky and no bare strip |
| N11 | Overlay census: which overlay files load GTE transforms themselves (six files use the GTE) and `Model_draw_jointed_st17`; key hooks where an object moves | a census in this note, hook lines in the named overlay files | N8 | every stage's test 6 share on record |
| N12 | Mouse aim with the 2.0 scheme at 60: the look check, and the delay figures measured with the per-vblank log | this note, [controls.md](controls.md) | N5, the controls task | measured figures replace the read ones above |

N3 uses synthetic inputs ahead of N2. N2 supplies records and N8 supplies the first real keys. N4 and N5 wait for V7 and V10. N8, N9 and N10 own different hook
lines of the same game files: one coder takes them in turn. P6 (motion vectors) should start after N3 and use it.

### N5 timing decision

```
After walk N at V, read each cell left to right from V+1 through
the present immediately BEFORE the next walk. Row p is the previous
interval, column q the actual next interval. Digit d means d/p of
N-1 to N, N means N itself (p/p), D means the current display (0/1).

p / q    1      2      3      4      5
1        N      NN     NNN    NNNN   NNNNN
2        1      1N     1NN    1NNN   1NNNN
3        1      12     12N    12NN   12NNN
4        1      12     123    123N   123NN
5        1      12     123    1234   1234N
fallback D      DD     DDD    DDDD   DDDDD
reset    HOLD if available, otherwise D
no flip  D until a flipped display walk

Chosen here
Trust the supplied pair verdict. Rows 1 and 5 exercise OK timing
in isolation. Today's evaluator rejects those intervals (D row).
Drop the unshown suffix on early replacement. Hold N on a late
walk. No spare refresh can fit the suffix and no future endpoint
is available to replace a hold. On OK to display, N is repeated
if reached, otherwise the flip completes N after skipping any
remaining interior steps. Display to OK drops the previous full
endpoint and begins motion from it immediately, avoiding a stall.
Reset cancels pending steps and preserves the pass floor. Pause, focus
loss and missed walks with a confirmed flip preserve the picture. A missed
walk that did not flip, or may not have, resets with picture_lost=true. HOLD preserves the
last available picture, including a blend, with 0/1 and the latest ID.
A renderer switch loses the target. DISPLAY seeds a new one.

The picture never goes back a pass between losses. A renderer switch or
a pass without a flip starts the order again. Supply flipped from the
actual PutDispEnv call, independently of the pair reason. A walk without
a flip loses the picture even if another reason masks skip-env. Present
the current display with FIRST until a flipped display walk anchors
timing again. A flipped skip-env can itself be that walk. Before any
walk the ID is 0 and the reason FIRST.

Start or resume with FIRST or another display reason and a positive
interval. OK without a measured predecessor gives PC_PACE_NO_PAIR.
The anchor interval never drives t. Count presents to the next walk.
While anchored an increasing jump gives PC_PACE_PASS_GAP, so reset
before reporting a gap. Repeated and decreasing IDs remain invalid.
```

### N3 inputs for N2

| Input to `pc_interp_resolve` | What the recorder or caller supplies |
|---|---|
| `PcInterpVertex.view`, `newest` | Copy P1's signed MAC44 divided by 4096, unclipped x and y in pixels, and packed SXY. On a miss set recorded false, supply the actual screen point and zero-initialize unused fields. |
| `model`, `current` | Capture three signed 16-bit input components before RTPS or for each RTPT vertex. Unpack P1 transform words 0–4 low half first, nine signed row-major 4.12 entries, then words 5–7 as signed 32-bit translations. |
| `keyed`, `previous`, `object` | Use rule 2 for unkeyed world points at equal scale, including composed parts. For a key look up the prior composed transform by object and part, NULL on miss. Pass N1's pc_interp_object result using world origins and the generation comparison. Never reuse a stale slot as scenery. |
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

Where an endpoint has floor(z) ≤ floor(H/2) the RTPS divide overflows and stops at 131071/65536: the
corner stands on the screen as if at depth H/2, also when it is behind the camera. It moves like any
other, with d taken from max(z, H/2) (`pc_interp_depth`). Until 2026-12-26 such a corner kept its newest
place while its neighbours moved, and a wall close to the camera came apart from the next one: a thin
black gap in the picture in between when he turned beside a wall. A corner whose place a pass earlier was beyond
-1024 to 1023 stayed where it was too, until the same day; it moves now.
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
- **Still unmeasured:** the delay figures (N12), frequency of three-vblank passes. (Runtime coverage: measured, "Test 6" above.)
- The original study ran no build, emulator or capture. N11 above adds static source evidence only.

## Projection sites and exceptions for N8–N11

Paths below are relative to src/main unless prefixed with ovl/ (relative to src).
This inventory includes both C arms and the wait variants in include/gte.h:283,284,301,304.
R is the view rotation at 0x08, T = view.tr at 0x1C, C the cull and depth translation at 0x30.
Matrices below include their Q12 divisor. V is the pre-floor RTPS accumulator in view units.
L = 2^s. Brackets denote signed halfword stores, floor denotes the intermediate MAC shift.
For a part with matrix B, position P and local vertex u, define
J(B,P,u) = sat16(floor(R B_raw)) u / 4096 + T + floor(R P).
The first term uses the IR columns saved by RTIR. The second uses RTV0's MACs.
Treat wrapped coordinates as misses. At equal scale, rule 2 treats each unkeyed world point as fixed
up to composition rounding. This includes players, joints, placed and stage models, shadows and lines.
Rule 3 holds sprites, squares, billboard corners and the radial centre still. It also holds unscaled
forms on a scale change. A keyed part uses rule 1 with the actual composed transform.

| Projection site | Rotation, translation and input scale | V and disposition |
|---|---|---|
| world_draw.c:802,829 (Tile_draw), world_draw.c:1056,1087 (Tile_draw_subdivided) | R,T. Shift cell by s and signed oriented XZ bytes by s + high nibble k. | V = R [L cell + 2^(s+k) corner] + T. Rule 2. |
| world_draw.c:1269,1284 (tile split) | R,T. Average shifted XYZ pairs with arithmetic >> 1, repeat for center. | V = R midpoint + T. Rule 2 when midpoint/L agrees. N8–N11 exception for scale-dependent truncation. |
| world_draw.c:1927,1947,2444,2464,2774,2794,3322,3342 (map modes 0–3) | R,T. Shift origin by s, packed deltas (signed XZ, unsigned Y) by s+k. | V = R [L origin + 2^(s+k) (x,−y,z)] + T. Rule 2. |
| world_draw.c:2142,2157,3042,3057 (model splits) | R,T. Same shifted 3D midpoint construction. | V = R midpoint + T. Same rule and exception as tile splits. |
| shadow.c:233,261 | R,T after :225. Ground center scaled by L, offsets from integer sine and cosine times radius shifted right by 12−s, opposite pair reflected. | V = R [L center ± floor(L offset)] + T. Rule 2 at equal scale. Shadow motion steps until keyed. |
| world_draw.c:3716,3723,3766,3775,3790 (player), world_draw.c:4006,4266 (joint blocks), actor_math.c:78 (unflagged block) | Composed rotation and translation J, no additional shift. Player :3666–3680, joint :3957–3969 and :4215–4227, unflagged :96–106. | V = J(B,P,u) for the stored part. Rule 2 at equal scale, later key by part. |
| world_draw.c:4712,4757,4776 (placed) | Composed J after shifting both matrix and position at :4610–4623. | V = J([L B],[L P],u). Rule 2 despite composition rounding, later key by placement. |
| world_draw.c:4899,4938,4951,5070,5116,5126,5253,5297,5305 (stage color paths) | Composed J with stored record matrix and position, no extra shift. | V = J(B,P,u). Rule 2 at equal scale, later key by record. |
| world_draw.c:4524 (billboard) | Identity, zero. Center D = floor(R P + C) at s=0, otherwise floor(R [L P] + T). Size scaled by L before optional Q12 turn. | V = [D + screen-facing offset]. Exception, reconstruct around center including the two reflected screen points. |
| model_tables.c:295,416 (sprite) and model_tables.c:538 (square) | Identity and zero for sprites, Effect_square_matrix (E,F) for squares. D = floor(R P + T), no shift. | V = [D ± (r,r,0)] or E [D ± (r,r,0)] + F. Third input is center. Exception, other corners mix projected halves. |
| model_tables.c:333,451 (line) | R,T, two stored endpoints without shift, third input unused for packet coordinates. | V = R P + T. Rule 2 at equal scale even for moving lines. Rule 3 on scale change. |
| world_draw.c:1692 (radial center) | R,T, stored vector without shift. | V = R P + T. Exception, only anchors a hand-built screen mesh. |

| Non-packet projection | Rotation, translation, scale and V | Use |
|---|---|---|
| world_draw.c:3913,4171,4591, model_jointed_unflagged.c:64, shadow.c:190 | R,C, unshifted V = R P + C | Origin depth, visibility, detail or fog |
| world_draw.c:3836,4814,4981,5166, model_tables.c:267,393 | R,T, unshifted V = R P + T | Player ordering depth and shading, stage depth, sprite screen bounds |
| nearobj_collide.c:300,319,397,416, nearobj_slots.c:79 | R,T, unshifted V = R P + T | Selection by depth and screen window, discarded slot results |
| ovl/st00/ruin_objects.c:825,835,845, ovl/st09/tile_triggers_and_shootables.c:613,623,633,1072,1082,1092,1427,1437,1447 | R,T, unshifted V = R P + T | Player and edge visibility comparisons |
| ovl/st0e/switches_and_objects.c:2095,2105,2115, ovl/st13/objects_and_actors.c:2049,2059,2069, ovl/st14/stage_objects.c:1891,1901,1911, ovl/st1a/quad_actors_shutters.c:934,944,954,1827,1837,1847 | R,T, unshifted V = R P + T | Same projected edge tests |

### N4 developer draw

`pc_game --renderer vulkan --between-draw` enables key collection before
boot. At frame top, before the primitive bank and keys rotate, the resolver
records answers for the ordering table about to be walked. The flip selects
the answers for the preceding walk. A list number mismatch drops the draw.
The renderer copies polygon words before changing their coordinates. With
Steady models it also supplies the adjusted exact corners. Unpaired corners
keep the current position.

The private target starts from the saved GPU images at the start of the
list. Replay applies the recorded writes and restores each draw's environment.
The game still presents the live target. The developer switch fixes t at
one half and leaves the timing decision to N5. Only the explicit diagnostic
switches in [the PC commands](../commands/pc.md) request pixel readback for
twins and contact sheets.

### N5 and N6 as built

`graphics.frame_rate` = 60 with the `high` renderer (m7-pace60x20a). The game's
logic, its timing and its sound do not know of it.

| Part | File | What it does |
|---|---|---|
| the choice | `interp/show.c` | pure: which picture each present shows, from what the frame loop did; `pace.c` gives t |
| the driver | `interp/frame_rate.c` | the option (read in one function), the hooks, the log |
| the drawing | `interp/between.c`, `gpu_select_between_walk` | the list just walked, once more for each t, with moved corners |
| the copies | `gpu_vk_between_seeds` | 1 to 3 private copies of the VRAM at the flip, one for each picture in between |
| the window | `vkpresent_draw_vram`, `step` | an in-between picture straight from the device, or the game's own |

**The order.** The pass N is walked at vblank V, right after the flip to N-1.
`PC_HOOK(walked)` then draws the in-between pictures at once. With p presents
between two walks the window shows k/p of the way from N-1 to N at V+k and N
itself at V+p, out of the buffer it was drawn in, before the game's own flip
turns to it. At 30 the window shows N from V+p+1 on.

**The gaps of a cut-up face.** `Tile_split_quad`, `Model_split_quad` and `Model_split_quad_copy` send a near face as
four quads. The middle of a side is rounded for itself and can fall inside the straight side of an uncut neighbour. The
game closes the gaps of its own picture with up to four thin triangles, only where NCLIP says there is one. Half way
between two pictures other sides gape: bright lines across the grass, dark ones across a wall. So `gaps()` in
`between.c` finds the four quads of a face in the list by their records (`PcSample.inner`), tests each side at its place
in the picture in between and adds the triangle that is missing, with the quads' own colour, texture and state. A
triangle the game sent whose gap is closed half way is left out: on see-through water it would be blended twice.
`tests/test_pc_between.py` (`cut-up`) holds it to random camera steps.

Farther away the map itself has such triangles: where a tile of four quads meets a tile of one quad, a face on the two
ends of the shared side and its middle. It has no area, and `Tile_draw` culls it unless the finished picture has a gap
there. Half way the gap can be open although neither finished picture has it: a white line far off on the grass while
the camera turned. `flat_faces()` keeps the culled ones with their places, `flat_find()` draws those that are open. The
game made no packet for them, so the quad on the middle lends colour, state and the texture of that side (test `cut-map`).

**A wall in front of the player.** `Model_draw_entry_mode1` and `_mode2` make a map model face nearer than the player
see-through when its corners reach over the middle of the picture (x 151 to 169, y 121 to 159). When the camera swings, a
wall can cross the middle in one step: neither finished picture has it there, but half way it stood solid over the player
(seen on 2026-12-26 in a turn on the third Sub-City street). `PC_HOOK(interp_veil)` marks the faces the game may ask about;
`veiled()` in `between.c` asks the same questions at the places half way, at the four corners of the whole face when it is
cut up. The game's questions about depth (all of the face nearer than the player, some kinds nearer than 0x181 besides) are
asked half way too, so the hook marks every face that may be asked, wherever it is. A face that is see-through in the newest
picture stays so (tests `wall`, `wall-cut`).

**An object that turns solid.** The game also makes whole objects see-through while they stand before the player (a booth in
the third Sub-City street), and solid in the pass that has them beside him. Such a booth moved 150 pixels in one pass of a fast
turn, so half way it was still before the player, and solid (seen on 2026-12-26). `clear_parts()` in `between.c` notes how the
pass before drew each object; half way it is see-through if either finished picture has it so. Every face that was sent must have
been see-through: a solid body with a pane of glass stays solid (test `fade`).

**The picture's edge.** The game does not send a tile that lies outside the picture. When the camera turns, a tile of
pass N-1 that is outside in pass N is therefore missing in N's list, and half way back a bare strip showed at the side
it left by (seen in the town, the arena and the shop street on 2026-12-26). `between.c` looks for such polygons in the
list of N-1: world polygons without an object key that lie wholly beyond one side of the picture for N's camera and did
not for N-1's. It draws them among N's own by depth, under the HUD, moved like all others. One that went for another
reason (a door that opened) lies inside N's picture and is not drawn. There is room for 1,024 a pass; `between:
edge-polygons=... left-out=...` at the end of a run counts them.

**An object without a sure place in the pass before** (new, jumped past the limits of the N8 contract, or of a kind that
table does not list) is drawn in its newest pose, standing where it is in the world: only the camera's own movement is
taken back. Until 2026-12-26 it kept its place in the picture instead, and a door tore off its wall by some six pixels
whenever the camera turned. Its own movement therefore still comes 30 times a second. Not for squares, sprites and
shadows, nor for an object drawn at another scale than the camera's (`stand` in `between.c`). If the object itself did not jump and
only a part changed its pose too far, that part takes its newest pose and goes the object's own step with it: left standing, an arm hung
up to 30 units beside the body of whoever ran.

**When it is late or odd** the window shows the game's own display, the picture
of 30 FPS, and never an older pass than it showed before:

| What happened | Reason in the log |
|---|---|
| 1 or more than 4 vblanks between two walks | `interval` |
| the first pass after a start, a switch or a gap | `first` |
| a menu page, a movie, a loading screen, a skipped scene, another stage or area, a cut of the camera | the names of `eligible.c` |
| a vblank that showed nothing (fast loading), a list or a copy not whole | `reset` |
| the pass was not walked, or the display not turned | `skip-otag`, `skip-env` |

A display that is blank, 24 bits deep (a movie) or not 320 x 240 is always shown
as it is.

**The row** is greyed without the `high` renderer (`Needs the High resolution
renderer`), in a window Vulkan does not have (`This window cannot show it`) and
after a copy did not fit (`Too little graphics memory. Lower the resolution.`).
The renderer itself goes on then.

**Displays of another rate.** The window is given 60 pictures a second whatever
the display does. What the display makes of them depends on the presentation
mode, and the program takes the first of these the driver offers
(`present_mode`, `src/pc/gpu/vk/present.c`): MAILBOX, IMMEDIATE, FIFO. The table
is the MAILBOX one, a model and no measurement: at each refresh of its own the
display shows the newest picture (`tests/test_interp_show.py`,
`test_display_rates`).

| Display, MAILBOX | Of the 60 pictures a second | Each stays for |
|---|---|---|
| 50 Hz | 50 are seen, every sixth is left out | 1 refresh |
| 60 Hz | all | 1 |
| 75 Hz | all | 1 or 2, uneven |
| 120 Hz | all | 2 |
| 144 Hz | all | 2 or 3, uneven |

No mode and no rate shows a picture out of order. More than 60 pictures a second are not made.

- **IMMEDIATE** does not wait for a refresh: each picture is on the display from the
  moment it is handed over, so all 60 are seen in part at any rate, with a tear where
  the display was reading. The times are the pacer's, not the display's.
- **FIFO** shows every picture, in order, each for at least one refresh, and none is
  replaced by a newer one. At 60 Hz and above that gives the table's stays, up to a
  few refreshes later. A display slower than 60 Hz cannot take 60 a second: the queue
  fills, and `acquire` waits for a free image, 20 ms at most (`IMAGE_TIMEOUT_NS`). Up
  to that the game is held back to the display's rate (at 50 Hz to about 50 vertical
  blanks a second); if no image came in 20 ms the picture is left out and the next
  ones do not wait. The 30 row is under the same rule: it hands over 60 pictures a
  second too, each twice.

Measured on an RTX 5080 with a 60 Hz output (a headless desktop; it offers MAILBOX, FIFO_LATEST_READY and FIFO, no
IMMEDIATE, so that mode has no row), 1,405 pictures a row, the time from one picture handed over to the next in ms (MJS
261225-195812-f53870):

| Mode | Resolution | Pictures a second | 1% | Median | 99% | Most |
|---|---|---|---|---|---|---|
| MAILBOX | 1x | 60.00 | 15.32 | 16.65 | 17.95 | 18.93 |
| MAILBOX | 4x | 60.00 | 15.14 | 16.64 | 19.18 | 20.49 |
| FIFO | 1x | 60.00 | 15.80 | 16.67 | 17.56 | 18.52 |
| FIFO | 4x | 60.00 | 15.07 | 16.69 | 18.28 | 19.25 |

**Owners of records.** `Pool_take_*` and `Pool_free` tell the key tables who has
which record from the start of the program on, also at 30, or a switch during
play would meet records nobody knows. That writes nothing the game reads.

`tools/pc/frame_rate_play.py` plays the game's replays at 30, at 60 and switched
at random and judges RAM, sound and every picture of the window.

With `--pixels` it also compares the pixels of each picture in between with a second drawing of the same two passes at the
same time, made by a run at 30 after its flip: one run for the pictures half way, and one each for the thirds and quarters
where a pass lasted three or four blanks. A picture without that second drawing is a fault, never a pass; without `--pixels`,
and outside its passes, the `window` line says that only the order was checked. The second drawing shares the code that moves the corners,
so it finds a picture of another pass, another time or a repeated one, not a wrong rule in that code: that is held against
fixed places by `tests/test_interp_resolve.py`, `tests/test_interp_history.py` and `tests/test_pc_between.py`.

**Changed while playing.** The corner records the pictures in between move by have several users (`PcPreciseUser`,
`precise/lookup.h`), and each gives back only its own part: until 2026-12-27 the upscaler's text layers, which rest at 60,
switched them off for all, and after 30 to 60 with FSR 1 on the 3D stood still in every picture in between. Changing the
resolution or Steady models still clears the records of the pass in hand (`gpu_select_reset_history`), and changing the upscaler
the kept lists alone (`gpu_select_restart_lists`), so a pass or two after a change have no picture in between. `tools/pc/frame_rate_options.py` holds runs with changed rows
against runs that had the last choice from the start.

**Special weapons at 60.** `tools/pc/frame_rate_weapons.py` gives him each weapon the equip menu can (`Start_down_menu_step`:
slot 0, or 2 to 13) at the same pass of all three runs and has him fire it: tapped, held, with the lock-on, turning,
walking. The handler is the one `Weapon_dispatch_special` takes from `Weapon_special_handlers` for the slot.

| Slot | Weapon | Handler entered |
|---|---|---|
| 0 | nothing equipped (the kick) | `Weapon_step_special_attack` |
| 2 | Machine Buster | `Weapon_step_special_attack` |
| 3 | Powered Buster | `Weapon_step_special_recoil` |
| 4 | Drill Arm | `Weapon_step_sustained_special` |
| 5 | Grenade Arm | `Weapon_step_special_attack` |
| 6 | Spread Buster | `Weapon_step_special_attack` |
| 7 | Vacuum Arm | `Weapon_step_sustained_special` |
| 8 | Active Buster | `Weapon_step_special_attack` |
| 9 | Blade Arm | `Weapon_step_special_lunge` |
| 10 | Grand Grenade | `Weapon_step_special_attack` |
| 11 | Splash Mine | `Weapon_step_special_attack` |
| 12 | Shield Arm | `Weapon_step_sustained_special` |
| 13 | Shining Laser | `Weapon_step_sustained_special` |

**Input delay**, from the logs (2026-12-25; the replay `button-text` and 300 random passes, 1,389 passes of two
vertical blanks), counted from the walk of pass N-1, after which the pads for N are read:

| | First picture with the input in it | The finished pass |
|---|---|---|
| 30 FPS | 5 vertical blanks | 5 |
| 60 FPS | 3 | 4 |

**What a picture in between costs** on an RTX 5080: 32 passes with it and 32 without by turns, 60 pairs, three runs
(lowest and highest median), in ms. The list is a made-up one
(`bench-pairs` in `tests/pc_between.c`), not a scene of the game.

| Resolution | No quads | 1,500 quads |
|---|---|---|
| 2x | 0.044 to 0.045 | 0.48 to 0.51 |
| 4x | 0.062 to 0.064 | 0.57 to 0.58 |

**The whole picture in scenes of the game**, RTX 5080, 30 and 60 by turns in one job, unpaced: the
time from one picture to the next, in ms, median / worst 1% / most (MJS 261227-092925-dbfef7).

| Scene | Resolution | 30 FPS | 60 FPS |
|---|---|---|---|
| town walk | 1x | 2.33 / 4.68 / 17.51 | 3.01 / 7.26 / 10.29 |
| town walk | 2x | 2.33 / 4.18 / 17.36 | 3.00 / 6.83 / 8.34 |
| town walk | 3x | 2.35 / 4.17 / 16.99 | 3.12 / 7.74 / 14.76 |
| town walk | 4x | 2.34 / 4.12 / 16.68 | 3.11 / 6.63 / 7.76 |
| town walk | 6x | 2.38 / 4.36 / 17.22 | 3.25 / 7.14 / 9.32 |
| town walk | 8x | 2.53 / 4.45 / 17.63 | 3.54 / 7.85 / 9.79 |
| arena fight | 1x | 2.21 / 5.05 / 21.36 | 2.46 / 6.00 / 11.17 |
| arena fight | 2x | 2.36 / 6.92 / 21.59 | 2.57 / 6.47 / 7.07 |
| arena fight | 3x | 2.14 / 6.87 / 20.80 | 2.51 / 6.54 / 6.81 |
| arena fight | 4x | 2.05 / 6.77 / 18.49 | 2.44 / 6.22 / 6.97 |
| arena fight | 6x | 2.26 / 6.96 / 18.76 | 2.54 / 6.60 / 7.26 |
| arena fight | 8x | 2.10 / 6.93 / 19.29 | 2.44 / 6.58 / 7.19 |
| shop street | 1x | 2.37 / 4.20 / 17.33 | 3.12 / 4.71 / 5.59 |
| shop street | 2x | 2.18 / 4.00 / 16.87 | 3.03 / 4.38 / 5.13 |
| shop street | 3x | 2.16 / 4.05 / 16.97 | 3.03 / 4.72 / 5.36 |
| shop street | 4x | 2.32 / 4.11 / 18.37 | 3.18 / 5.24 / 6.28 |
| shop street | 6x | 2.18 / 4.00 / 16.67 | 3.07 / 5.35 / 6.23 |
| shop street | 8x | 2.18 / 4.11 / 16.50 | 3.10 / 5.98 / 6.55 |

A picture has 16.67 ms at 60 a second. At 60 no picture of the three scenes took longer at any resolution, up to 8x: on
this card there is none at which 60 a second is no longer reached. At 30 one picture a run did (17 of the 18 runs, 21.6 ms
at most). Most of the time is the processor's (medians of 1.8 to 2.8 ms), which is why the resolution hardly shows.

The same on an **RTX 2080** in another computer, where the processor's part took longer too (MJS 261227-100415-6dc2a5; other sizes
were not measured there):

| Scene | Resolution | 30 FPS | 60 FPS | Pictures over 16.67 ms at 60 |
|---|---|---|---|---|
| town walk | 1x | 3.45 / 8.58 / 19.14 | 4.82 / 13.47 / 23.47 | 3 of 1,586 |
| town walk | 4x | 3.96 / 9.26 / 16.34 | 5.72 / 20.36 / 24.57 | 111 of 1,586 |
| arena fight | 1x | 2.98 / 11.18 / 18.84 | 3.40 / 10.26 / 11.45 | 0 |
| arena fight | 4x | 3.37 / 13.09 / 25.72 | 4.24 / 15.47 / 15.98 | 0 |
| shop street | 1x | 3.77 / 7.40 / 18.06 | 4.96 / 8.95 / 10.93 | 0 |
| shop street | 4x | 2.63 / 6.09 / 17.29 | 4.04 / 11.09 / 12.40 | 0 |

There 60 is not held everywhere at 4x: 7 % of the pictures of the town walk took longer, each a picture in between that waits
for the game's pass and its own drawing one after the other (medians of those pictures: 9.1 and 9.8 ms). The one long picture at 30 is on this
card the last pass of the second stretch at 30 in every run (14 to 22 ms in the game's own part); why is not known.

A loading screen keeps the last pass N on the display: `Load_screen_begin_step` points both display records at the
buffer N was drawn in, and nothing is drawn or cleared after that. The log has no number for that picture, so the tool
takes the first picture after N-1 for it and compares the pixels.

**A skipped scene** (`tests/frame_rate_window_game.py`; the scene after the first ruin's boss, because START in the
opening is the game's own way out, without a prompt or a fast run). The prompt opens and its ring fills by the vertical blank, not by
the pass, so a finished pass that 60 shows one blank early has the prompt of that blank. While the scene runs fast the
window is black and is drawn 30 times a second by the wall clock (`UNPACED_NS`, `src/pc/sdl/video.c`), at 30 FPS too: two
runs of one input differ there in when the black picture comes, never in what it is.

### N8 consumer contract

Twin criterion: with identical presses, every Jev pass must have the same raw
state line as BASE, both disabled and enabled, without exceptions.

N4 calls `pc_interp_keys_enable(true)` for capture. Ordinary play leaves
keys disabled. At a composed transform load copy
`*pc_interp_key_current()` and `*pc_interp_key_origin()` if present.
`pc_interp_key_previous(&key, &origin)` returns the previous composed
transform and writes its stored origin only on a hit. Consume it before the
next pass boundary. A missing key or transform takes the ordinary fallback.
Call `pc_keys_cut()` for additional discontinuities identified by N1.
Frame rotation, loading flags, stage/area changes, camera resets and pool
resets are handled here. No records survive a missed pass.

At the joint sites (2 and 3), the stored coordinates already carry the
draw scale. Save scratchpad byte 0x74 with each sample at transform load.
The key API returns raw coordinates and does not retain that byte. Divide
each component by `1 << scale` using that sample's own scale before taking
a difference, preserving fractional units. Player (1) and placed (4) origins
use scale zero here. Do not divide the actor's world position. Missing scale
history means snap. A scale change grants no extra motion allowance.

A key hit proves identity only. N7 must first snap the whole object on an
explicit placement or cut, missing history or an unmeasured kind. Otherwise
take the largest absolute component of the change in world position, the same
of the change of the part's offset from that position (subtract the vectors
before taking magnitudes), and how far the part turned or changed its size.
Each has a limit per kind ("The limits" below); equality passes. Over the
first limit the whole object snaps. Over the second or third the part alone
takes its newest pose, and goes the object's own way with it.

**The limits** (m7-limits60x20a; before it, six times the kind's root p95 and
a part limit set by hand, on 26 kinds of the opening). They are made by
`stage_steps.py choose` from the records of every part of every model in every
pass (`play --parts`) of the 58 routes that together reach all 31 stages
(five folders of 11, 11, 12, 12 and 12 routes; a folder that is empty or cut off is refused):

1. A step GOES ON when it is one of three or more in a row, at most three
   passes apart, each within half of the larger one of the step before it. That is
   movement. The limit is the largest such step, rounded up: no factor, no margin.
2. Every larger step came alone: placed anew, a slot used again, a scene's cut,
   a pose changed in one pass. It is refused. The tool prints the smallest one.
3. The object's own step can also jump by LESS than it moves elsewhere: from
   standing to standing, in one pass. It counts as a jump unless the same life
   takes that same step three times (its gait), or the kind often goes on at that very
   speed (one pace; "often": 1 % of its steady steps, within one unit). Steps of
   up to 4 units, or up to a quarter of the limit, are not looked at.
   Such a kind gets a fourth figure, the limit FROM REST, just under its smallest jump. A longer step is accepted, up to the
   first limit, only when it is like the object's step in the very pass before (apart by at most half of the larger one, as in 1):
   the jump comes from standing, the movement goes on. Its first pace beyond that figure is shown at 30, one pass.
4. The turn is measured on the three axes of the part's matrix with the camera
   taken out: how far the end of an axis went, against its length. It ends at 1.41, a
   quarter round. The corners go straight from place to place, so a part half round
   would fall together in the picture between, and from a quarter on nothing
   tells which way it turned.
5. Not below 1 unit (the smallest step the game has) and 0.02 of turn (what the
   matrices' rounding makes).

For the second and third limit the refused steps begin close above the
accepted ones: a pose that changes in one pass has every size. There the limit says only up
to where a steady movement was seen; what is refused is shown at 30, in its
newest pose, on an object that moves at 60.

All 182 kinds the routes draw have a row, in order of how many parts were drawn (tool output at `d7f34e0c3e`). "Goes on to" is the
largest steady step, "next" the smallest refused one above it: between the two nothing was seen. The nine kinds in
which a jump lies inside the movement, and their limit from rest:

| Kind | Jumps inside the movement | Smallest | Moving models faster than it | Limit from rest |
|---|---:|---:|---:|---:|
| 00/00 | 2 | 55 | 390 of 361532 (0.1 %) | 54 |
| 20/03 | 33 | 10 | 23520 of 186422 (12.6 %) | 9 |
| 20/1c | 1 | 14 | 11770 of 11815 (99.6 %) | 13 |
| 20/20 | 1 | 23 | 251 of 11777 (2.1 %) | 22 |
| 20/43 | 3 | 21 | 110 of 2478 (4.4 %) | 20 |
| 20/4e | 6 | 8 | 3890 of 25835 (15.1 %) | 7 |
| 40/00 | 1 | 268 | 22 of 406 (5.4 %) | 267 |
| 60/34 | 17 | 38 | 5654 of 23542 (24.0 %) | 37 |
| e0/03 | 1 | 19 | 275 of 1186 (23.2 %) | 18 |

| Kind | Stages | Limits root, part, turn/100, from rest | Root: goes on to | Root: next | Part: goes on to | Part: next | Turn: goes on to | Turn: next | Refused |
|---|---:|---|---:|---:|---:|---:|---:|---:|---:|
| 00/00 | 29 | 180, 89, 141, 54 | 180 | 183 | 89 | 91 | 1.999 | 1.41 | 0.729 % |
| 20/00 | 13 | 72, 32, 141 | 72 | 191 | 32 | 33 | 1.73 | 1.411 | 0.106 % |
| 20/03 | 5 | 72, 45, 141, 9 | 72 | none seen | 45 | 46 | 1.967 | 1.418 | 1.373 % |
| e0/2f | 5 | 1, 1, 7 | 0 | none seen | 0 | none seen | 0.0627 | none seen | 0.000 % |
| 40/01 | 1 | 31, 263, 141 | 31 | none seen | 263 | 325 | 1.75 | 1.632 | 0.069 % |
| 20/37 | 4 | 46, 79, 141 | 46 | none seen | 79 | 80 | 1.927 | 1.417 | 0.022 % |
| 20/42 | 6 | 3, 13, 53 | 3 | none seen | 13 | 14 | 0.526 | 0.5335 | 0.149 % |
| 20/11 | 9 | 1, 4, 91 | 0 | none seen | 4 | 5 | 0.9008 | 0.9245 | 7.068 % |
| 20/3d | 2 | 40, 49, 105 | 40 | 76 | 49 | 50 | 1.047 | 1.051 | 0.034 % |
| 20/13 | 12 | 60, 20, 62 | 60 | none seen | 20 | 21 | 0.6189 | 0.633 | 0.209 % |
| 40/0b | 8 | 10, 33, 115 | 10 | 34 | 33 | 34 | 1.148 | 1.166 | 0.005 % |
| 40/05 | 9 | 147, 49, 128 | 147 | 200 | 49 | 52 | 1.279 | 1.295 | 0.022 % |
| 20/30 | 5 | 4, 9, 66 | 4 | 40 | 8.75 | 10 | 0.6512 | 0.6679 | 0.062 % |
| 20/09 | 8 | 50, 5, 48 | 50 | none seen | 5 | 6 | 0.4762 | 0.495 | 0.059 % |
| 20/0a | 9 | 160, 5, 6 | 160 | 636 | 5 | 22 | 0.05217 | 0.501 | 0.015 % |
| 20/24 | 3 | 5, 6, 29 | 5 | none seen | 6 | 7 | 0.2889 | 0.2982 | 0.077 % |
| 20/05 | 6 | 28, 10, 81 | 28 | 315 | 10 | 11 | 0.8069 | 0.811 | 0.107 % |
| 40/09 | 7 | 51, 64, 141 | 51 | 64 | 64 | 65 | 1.439 | 1.42 | 0.016 % |
| 20/3a | 5 | 4, 5, 25 | 4 | none seen | 5 | 6 | 0.2464 | 0.2506 | 0.208 % |
| 40/06 | 8 | 44, 62, 107 | 44 | 96 | 62 | 96 | 1.065 | 1.105 | 0.033 % |
| 20/33 | 4 | 10, 24, 8 | 10 | none seen | 24 | 26 | 0.07951 | 0.08659 | 0.002 % |
| 20/25 | 4 | 4, 8, 35 | 4 | none seen | 8 | 9 | 0.3413 | 0.3505 | 0.249 % |
| 20/57 | 2 | 20, 45, 73 | 20 | 21 | 45 | 46 | 0.723 | 0.7301 | 0.096 % |
| 20/1d | 3 | 33, 12, 71 | 33 | 39 | 12 | none seen | 0.7052 | none seen | 0.022 % |
| 40/16 | 1 | 133, 298, 141 | 133 | none seen | 298 | 300 | 1.999 | 1.412 | 0.310 % |
| 20/22 | 2 | 4, 12, 26 | 4 | 6 | 12 | 13 | 0.2502 | 0.261 | 0.175 % |
| 40/14 | 1 | 24, 98, 74 | 24 | none seen | 98 | none seen | 0.7304 | 0.887 | 0.004 % |
| 20/35 | 7 | 51, 1, 54 | 51 | none seen | 0 | 8 | 0.5365 | none seen | 0.006 % |
| 20/14 | 2 | 1, 2, 26 | 0 | none seen | 2 | 3 | 0.254 | 0.7495 | 0.002 % |
| 20/15 | 2 | 3, 5, 22 | 3 | none seen | 5 | 6 | 0.2116 | 0.2425 | 0.209 % |
| e0/0b | 10 | 1, 1, 2 | 0 | none seen | 0 | none seen | 1.572e-16 | none seen | 0.000 % |
| e0/19 | 5 | 1, 1, 2 | 0 | none seen | 0 | none seen | 0.0003679 | none seen | 0.000 % |
| 40/17 | 1 | 120, 244, 102 | 120 | none seen | 244 | 246 | 1.011 | 1.033 | 0.016 % |
| 20/20 | 1 | 64, 98, 96, 22 | 64 | none seen | 98 | none seen | 0.9566 | 1.014 | 0.078 % |
| 20/43 | 2 | 56, 62, 101, 20 | 56 | 61 | 62 | 64 | 1.002 | 1.014 | 0.380 % |
| 40/13 | 1 | 99, 62, 78 | 99 | 256 | 62 | 63.5 | 0.7768 | 0.8296 | 0.075 % |
| 20/48 | 1 | 24, 20, 56 | 24 | none seen | 20 | 21 | 0.5596 | 0.5601 | 0.456 % |
| 60/1a | 3 | 20, 1, 10 | 20 | 21 | 0 | none seen | 0.0932 | none seen | 0.006 % |
| 40/0c | 1 | 48, 123, 141 | 48 | 5734 | 123 | 138 | 1.53 | none seen | 0.043 % |
| e0/17 | 1 | 8, 1, 13 | 8 | none seen | 0 | none seen | 0.1229 | 0.9963 | 0.004 % |
| e0/01 | 1 | 1, 1, 7 | 0 | none seen | 0 | none seen | 0.0627 | none seen | 0.000 % |
| 20/3e | 1 | 88, 26, 141 | 88 | none seen | 26 | 27 | 1.967 | 1.411 | 1.152 % |
| 40/12 | 1 | 110, 6, 2 | 110 | 5054 | 6 | 76 | 0.003416 | 0.04942 | 0.000 % |
| 20/63 | 1 | 30, 23, 110 | 30 | none seen | 23 | 24 | 1.092 | 1.103 | 0.111 % |
| 40/11 | 2 | 112, 134, 141 | 112 | 115 | 134 | 135 | 1.859 | 1.412 | 0.242 % |
| 20/1a | 1 | 38, 79, 81 | 38 | 51 | 79 | 223 | 0.8097 | 0.8292 | 0.032 % |
| 20/49 | 4 | 3, 5, 28 | 3 | none seen | 5 | 6 | 0.2762 | 0.2837 | 0.209 % |
| 20/02 | 1 | 32, 68, 106 | 32 | 46 | 68 | 69 | 1.053 | 1.065 | 0.418 % |
| 20/38 | 3 | 4, 3, 11 | 4 | none seen | 3 | 4 | 0.1055 | 0.1106 | 0.034 % |
| 60/04 | 3 | 56, 1, 9 | 56 | none seen | 0 | none seen | 0.08781 | 0.1484 | 0.024 % |
| 20/4a | 2 | 50, 16, 81 | 50 | 93 | 16 | 18 | 0.8074 | 0.8316 | 0.019 % |
| e0/34 | 1 | 1, 1, 2 | 0 | none seen | 0 | none seen | 1.572e-16 | none seen | 0.000 % |
| 20/41 | 1 | 8, 96, 13 | 8 | 13 | 96 | 106 | 0.126 | 0.2035 | 0.233 % |
| 20/23 | 1 | 39, 126, 72 | 39 | none seen | 126 | 145 | 0.7186 | 1.066 | 0.011 % |
| 20/10 | 6 | 16, 2, 96 | 16 | none seen | 2 | 6 | 0.96 | none seen | 0.142 % |
| 20/67 | 1 | 108, 104, 141 | 108 | none seen | 104 | 105 | 1.93 | 1.445 | 0.105 % |
| 20/1c | 1 | 38, 83, 60, 13 | 38 | none seen | 83 | 113 | 0.5939 | 1.082 | 0.262 % |
| e0/35 | 1 | 1, 1, 7 | 0 | none seen | 0 | none seen | 0.0627 | none seen | 0.000 % |
| 20/44 | 2 | 1, 4, 22 | 0 | none seen | 4 | none seen | 0.2136 | none seen | 0.000 % |
| 60/12 | 2 | 60, 1, 7 | 60 | 68 | 0 | none seen | 0.06172 | none seen | 0.004 % |
| 20/4e | 6 | 8, 1, 35, 7 | 8 | 9 | 0 | none seen | 0.3467 | none seen | 12.587 % |
| 20/45 | 2 | 1, 2, 28 | 0 | none seen | 2 | 3 | 0.2746 | none seen | 0.015 % |
| 20/4b | 1 | 60, 56, 141 | 60 | 87 | 56 | 59 | 1.853 | 1.422 | 1.243 % |
| 20/62 | 2 | 8, 6, 119 | 8 | none seen | 6 | 7 | 1.184 | 1.204 | 0.385 % |
| 20/40 | 1 | 56, 33, 11 | 56 | 200 | 33 | 35 | 0.1037 | 0.5901 | 0.025 % |
| 20/2b | 2 | 7, 3, 26 | 7 | 12 | 3 | 3.75 | 0.2513 | 0.4997 | 2.048 % |
| e0/08 | 2 | 1, 1, 12 | 0 | none seen | 0 | none seen | 0.1167 | 2 | 0.009 % |
| 20/3b | 2 | 1, 10, 33 | 0 | none seen | 10 | none seen | 0.3282 | 0.4373 | 0.015 % |
| 20/2c | 1 | 46, 11, 44 | 46 | none seen | 11 | 20 | 0.4354 | 0.5905 | 0.015 % |
| e0/1c | 3 | 1, 1, 2 | 0 | none seen | 0 | none seen | 1.57e-16 | none seen | 0.000 % |
| 20/59 | 1 | 24, 11, 2 | 24 | none seen | 11 | none seen | 0.01338 | none seen | 0.000 % |
| e0/18 | 3 | 1, 1, 2 | 0 | none seen | 0 | none seen | 1.665e-16 | 0.5 | 0.000 % |
| 20/2d | 4 | 5, 8, 27 | 5 | 620 | 8 | 9 | 0.2692 | 0.2714 | 0.225 % |
| 20/64 | 1 | 3, 4, 18 | 3 | none seen | 4 | 7 | 0.1773 | 0.2095 | 0.123 % |
| 80/10 | 1 | 1, 1, 100 | 0 | none seen | 0 | none seen | 1 | none seen | 0.000 % |
| 20/19 | 1 | 55, 30, 141 | 55 | 90 | 30 | 31 | 1.487 | 1.485 | 0.935 % |
| 20/1f | 1 | 4, 1, 7 | 4 | none seen | 0 | none seen | 0.06409 | none seen | 0.000 % |
| e0/2d | 1 | 8, 1, 2 | 8 | none seen | 0 | none seen | 1.57e-16 | none seen | 0.000 % |
| 20/2a | 3 | 32, 10, 116 | 32 | 1024 | 10 | 11 | 1.157 | 1.19 | 0.492 % |
| 40/08 | 1 | 2, 10, 24 | 2 | none seen | 10 | 11 | 0.2359 | 0.3113 | 0.050 % |
| 20/16 | 2 | 24, 16, 96 | 24 | none seen | 16 | 17 | 0.9504 | 1.018 | 0.246 % |
| 20/0f | 2 | 20, 18, 59 | 20 | none seen | 18 | 24 | 0.5873 | 0.6284 | 0.021 % |
| 20/0d | 2 | 24, 19, 77 | 24 | none seen | 19 | 20 | 0.7639 | 0.7889 | 0.316 % |
| 40/0f | 1 | 96, 127, 19 | 96 | none seen | 127 | 176 | 0.1845 | 0.2555 | 0.029 % |
| 40/15 | 1 | 16, 86, 128 | 16 | none seen | 86 | 88 | 1.271 | 1.46 | 0.115 % |
| 20/32 | 4 | 336, 8, 32 | 336 | 5504 | 8 | 9 | 0.3131 | 0.4882 | 0.106 % |
| 40/02 | 1 | 32, 66, 79 | 32 | none seen | 66 | 73 | 0.7899 | 1.865 | 0.017 % |
| 20/4c | 1 | 1, 4, 22 | 0 | none seen | 4 | none seen | 0.2189 | none seen | 0.000 % |
| 40/04 | 2 | 96, 70, 141 | 96 | 200 | 70 | 71 | 1.413 | 1.413 | 1.685 % |
| 80/80 | 16 | 1, 1, 100 | 0 | none seen | 0 | none seen | 1 | none seen | 0.000 % |
| 20/28 | 3 | 32, 16, 80 | 32 | 5524 | 16 | 17 | 0.7949 | 0.8149 | 1.011 % |
| 20/06 | 2 | 24, 17, 117 | 24 | none seen | 17 | 18 | 1.165 | 1.172 | 1.378 % |
| 20/47 | 1 | 1, 2, 54 | 0 | none seen | 2 | 3 | 0.5338 | none seen | 0.068 % |
| 80/1d | 1 | 40, 1, 100 | 40 | 630 | 0 | none seen | 1 | none seen | 0.021 % |
| 60/23 | 1 | 1, 1, 2 | 0 | none seen | 0 | none seen | 0.002455 | none seen | 0.000 % |
| 20/26 | 3 | 4, 8, 29 | 4 | none seen | 8 | 9 | 0.2846 | 0.3835 | 0.104 % |
| 40/07 | 1 | 1, 8, 15 | 0 | none seen | 8 | none seen | 0.1473 | none seen | 0.000 % |
| 40/0d | 1 | 63, 182, 78 | 63 | 2641 | 182 | 196 | 0.7755 | none seen | 0.000 % |
| 40/00 | 1 | 400, 189, 97, 267 | 400 | none seen | 189 | 192 | 0.9659 | 1.084 | 0.528 % |
| e0/16 | 2 | 1, 1, 6 | 0 | none seen | 0 | none seen | 0.0529 | 0.8753 | 0.025 % |
| 20/0e | 1 | 30, 1, 11 | 30 | 848 | 0 | none seen | 0.1017 | none seen | 0.008 % |
| 60/00 | 3 | 61, 1, 81 | 61 | none seen | 0 | none seen | 0.8082 | 1.051 | 0.169 % |
| e0/03 | 1 | 73, 1, 58, 18 | 73 | 200 | 0 | none seen | 0.5752 | 0.6347 | 0.123 % |
| 60/34 | 1 | 128, 1, 141, 37 | 128 | 142 | 0 | none seen | 1.477 | 1.586 | 3.315 % |
| 20/39 | 2 | 1, 1, 2 | 0 | none seen | 0 | none seen | 0.002961 | none seen | 0.000 % |
| e0/36 | 1 | 1, 1, 4 | 0 | none seen | 0 | none seen | 0.03144 | 0.5 | 0.000 % |
| 40/0e | 1 | 3, 5, 18 | 3 | none seen | 4.5 | 5.5 | 0.1702 | 0.2271 | 0.017 % |
| e0/0e | 1 | 1, 1, 2 | 0 | none seen | 0 | none seen | 0.002771 | none seen | 0.000 % |
| 60/1e | 1 | 1, 1, 2 | 0 | none seen | 0 | none seen | 0.002565 | none seen | 0.000 % |
| 20/50 | 1 | 1, 1, 2 | 0 | none seen | 0 | none seen | 0.002885 | none seen | 0.000 % |
| 20/53 | 2 | 1, 6, 59 | 0 | none seen | 6 | none seen | 0.5853 | none seen | 0.000 % |
| 60/1c | 1 | 1, 1, 11 | 0 | none seen | 0 | none seen | 0.1074 | none seen | 0.000 % |
| 60/11 | 5 | 49, 1, 4 | 49 | none seen | 0 | none seen | 0.03371 | none seen | 0.000 % |
| e0/0a | 1 | 1, 1, 2 | 0 | none seen | 0 | none seen | 1.57e-16 | none seen | 0.000 % |
| 20/5d | 1 | 16, 16, 54 | 16 | 128 | 16 | 75 | 0.5305 | 0.5579 | 0.029 % |
| 20/27 | 4 | 1, 1, 44 | 0 | none seen | 0 | none seen | 0.4335 | 0.5001 | 0.015 % |
| e0/21 | 1 | 1, 1, 7 | 0 | none seen | 0 | none seen | 0.06259 | none seen | 0.000 % |
| 20/66 | 1 | 20, 1, 2 | 20 | none seen | 0 | none seen | 0.0004407 | none seen | 0.000 % |
| 20/58 | 1 | 1, 1, 7 | 0 | none seen | 0.5 | none seen | 0.06188 | 0.5001 | 0.056 % |
| 60/0f | 1 | 12, 1, 2 | 12 | none seen | 0 | none seen | 0.006935 | none seen | 0.000 % |
| 20/60 | 1 | 1, 1, 2 | 1 | none seen | 0 | none seen | 0.009751 | none seen | 0.000 % |
| 60/15 | 1 | 1, 1, 2 | 0 | none seen | 0 | none seen | 0.002827 | none seen | 0.000 % |
| e0/38 | 1 | 1, 1, 2 | 0 | none seen | 0 | none seen | 0.002827 | none seen | 0.000 % |
| 60/0c | 1 | 96, 1, 9 | 96 | none seen | 0 | none seen | 0.08918 | none seen | 0.000 % |
| 10/8b | 4 | 44, 1, 2 | 44 | none seen | 0 | 3 | 0.002105 | none seen | 1.603 % |
| 20/0c | 1 | 12, 8, 81 | 12 | none seen | 8 | none seen | 0.807 | 0.84 | 0.044 % |
| 40/0a | 2 | 1, 1, 10 | 0 | none seen | 0 | none seen | 0.09311 | 0.5004 | 0.000 % |
| 20/5f | 1 | 1, 1, 5 | 1 | none seen | 0 | none seen | 0.0451 | none seen | 0.000 % |
| 20/31 | 1 | 2, 1, 2 | 2 | none seen | 0 | none seen | 0.006579 | none seen | 0.000 % |
| e0/27 | 1 | 12, 1, 2 | 12 | none seen | 0 | none seen | 1.57e-16 | none seen | 0.000 % |
| 60/2c | 1 | 1, 1, 2 | 0 | none seen | 0 | none seen | 0.002694 | none seen | 0.000 % |
| e0/02 | 1 | 1, 1, 2 | 0 | none seen | 0 | none seen | 0.01028 | 0.5 | 0.000 % |
| e0/1b | 1 | 1, 1, 17 | 0 | none seen | 0 | none seen | 0.1609 | none seen | 0.000 % |
| 60/13 | 1 | 36, 3, 77 | 36 | 88 | 3 | 4 | 0.7667 | 0.8533 | 0.487 % |
| 60/1b | 1 | 1, 1, 5 | 0 | none seen | 0 | none seen | 0.04649 | none seen | 0.000 % |
| 60/2f | 1 | 1, 1, 2 | 0 | none seen | 0 | none seen | 0.002691 | none seen | 0.000 % |
| e0/07 | 1 | 1, 1, 2 | 0 | none seen | 0 | none seen | 1.241e-16 | none seen | 0.000 % |
| 20/0b | 3 | 198, 1, 2 | 198 | none seen | 0 | none seen | 0.002491 | none seen | 0.000 % |
| e0/20 | 1 | 2, 1, 2 | 2 | none seen | 0 | none seen | 0.003665 | none seen | 0.000 % |
| 20/5b | 1 | 2, 1, 2 | 2 | 25 | 0 | none seen | 0.002415 | 0.5002 | 0.000 % |
| e0/37 | 1 | 1, 1, 4 | 0 | none seen | 0 | none seen | 0.03128 | none seen | 0.000 % |
| 60/33 | 1 | 56, 1, 100 | 56 | none seen | 0 | none seen | 1 | 1.067 | 0.600 % |
| 60/2e | 5 | 100, 1, 2 | 100 | none seen | 0 | 5 | 0.0003534 | none seen | 0.180 % |
| 60/2d | 2 | 1, 1, 2 | 0 | none seen | 0 | none seen | 0.002694 | none seen | 0.000 % |
| 60/0a | 1 | 110, 1, 88 | 110 | 202 | 0 | none seen | 0.8797 | 1.265 | 0.451 % |
| 20/5c | 1 | 1, 1, 6 | 0 | none seen | 1 | 2 | 0.05087 | none seen | 0.028 % |
| e0/26 | 1 | 4, 1, 4 | 4 | none seen | 0 | none seen | 0.03142 | 0.2498 | 0.343 % |
| 60/32 | 1 | 100, 1, 100 | 100 | none seen | 0 | none seen | 1 | none seen | 0.000 % |
| 20/3f | 1 | 1, 1, 2 | 0 | none seen | 0 | none seen | 0 | none seen | 0.000 % |
| 20/17 | 1 | 1, 1, 8 | 0 | none seen | 1 | none seen | 0.07791 | none seen | 0.000 % |
| 20/34 | 1 | 1, 7, 15 | 0 | none seen | 7 | none seen | 0.1484 | none seen | 0.000 % |
| 20/5a | 1 | 1, 1, 2 | 0 | none seen | 0 | 35 | 0 | 0.675 | 0.000 % |
| 60/10 | 2 | 336, 1, 2 | 336 | none seen | 0 | 8 | 0.002518 | none seen | 1.520 % |
| 20/07 | 1 | 18, 1, 18 | 18 | none seen | 0 | none seen | 0.1763 | 0.5 | 0.000 % |
| e0/12 | 1 | 8, 1, 2 | 8 | none seen | 0 | none seen | 0.002254 | none seen | 0.000 % |
| 80/16 | 1 | 7, 1, 100 | 7 | none seen | 0 | none seen | 1 | none seen | 0.000 % |
| e0/31 | 1 | 32, 1, 2 | 32 | none seen | 0 | none seen | 0 | 0.5 | 0.000 % |
| 80/1b | 1 | 1, 1, 2 | 0 | none seen | 0 | none seen | 0 | none seen | 0.000 % |
| e0/2a | 1 | 1, 1, 2 | 0 | none seen | 0 | none seen | 0 | none seen | 0.000 % |
| a0/80 | 7 | 1, 1, 100 | 0 | none seen | 0 | none seen | 1 | none seen | 0.000 % |
| 60/35 | 1 | 1, 1, 2 | 0 | none seen | 0 | none seen | 0 | none seen | 0.000 % |
| 60/0e | 1 | 52, 1, 10 | 52 | none seen | 0 | none seen | 0.09402 | 1.996 | 0.000 % |
| 60/03 | 1 | 50, 1, 2 | 50 | none seen | 0 | none seen | 0.002553 | none seen | 0.000 % |
| e0/15 | 2 | 2, 1, 3 | 2 | none seen | 0 | none seen | 0.02632 | none seen | 0.000 % |
| 20/4f | 1 | 1, 1, 4 | 0 | none seen | 0 | none seen | 0.03499 | none seen | 0.000 % |
| e0/14 | 1 | 5, 1, 11 | 5 | 507 | 0 | none seen | 0.1001 | 0.3906 | 1.603 % |
| e0/0f | 1 | 1, 1, 20 | 0 | none seen | 0 | none seen | 0.1971 | none seen | 0.000 % |
| 10/88 | 3 | 101, 1, 2 | 101 | none seen | 0 | none seen | 0.002557 | none seen | 0.000 % |
| 60/30 | 1 | 96, 1, 43 | 96 | none seen | 0 | none seen | 0.421 | none seen | 0.000 % |
| e0/29 | 1 | 5, 1, 2 | 5 | none seen | 0 | none seen | 0.0003473 | none seen | 0.000 % |
| a0/1d | 1 | 40, 1, 100 | 40 | none seen | 0 | none seen | 1 | none seen | 0.000 % |
| 60/14 | 3 | 5, 1, 3 | 5 | none seen | 0 | none seen | 0.0236 | none seen | 0.000 % |
| e0/3b | 1 | 4, 1, 2 | 4 | none seen | 0 | none seen | 0 | none seen | 0.000 % |
| a0/10 | 1 | 1, 1, 100 | 0 | none seen | 0 | none seen | 1 | none seen | 0.000 % |
| 20/2f | 1 | 340, 3, 8 | 340 | none seen | 3 | 6 | 0.07281 | none seen | 0.191 % |
| e0/05 | 1 | 1, 1, 2 | 0 | none seen | 0 | none seen | 1.243e-16 | none seen | 0.000 % |
| 20/46 | 1 | 1, 8, 43 | 0 | none seen | 8 | none seen | 0.4283 | none seen | 0.000 % |
| e0/3a | 1 | 1, 1, 2 | 0 | none seen | 0 | none seen | 0 | none seen | 0.000 % |
| 60/0d | 1 | 60, 1, 2 | 60 | none seen | 0 | none seen | 0.002338 | none seen | 0.000 % |
| 60/29 | 1 | 80, 1, 20 | 80 | none seen | 0 | none seen | 0.1987 | none seen | 0.000 % |
| e0/0d | 1 | 52, 1, 12 | 52 | none seen | 0 | none seen | 0.1167 | none seen | 0.000 % |
| 80/17 | 1 | 1, 1, 48 | 0 | none seen | 0 | none seen | 0.4706 | 1 | 16.667 % |

The replay audit of Kattelox (`tests/interp_keys_game.py`) keeps bounds of
its own, fixed by hand before (`LIMITS` and `root_limit` there: six times the root p95, at most
256), so that bad pairs cannot raise their own thresholds and the game's table
does not judge itself. Motion within the bounds can still
hide a replacement if both allocation observers miss it.

These Kattelox snaps show the current pose unchanged. Pass numbers belong
only to the replay test. N7 never uses them to decide whether to blend.
Only 16190 changes scale. The flight references below are in
`src/ovl/st02/opening_flight_scene.c`.

| Kind | Passes (inclusive) | Root step | Hits per pass | Cause |
|---|---|---:|---|---|
| 20/1f | 1378–1385, 1485–1492, 1580–1587 | 4 | 1 first, then 2 in each run | cause unknown, shown as it is |
| 40/05 | 16190 | 651 | 18 | `St00_cue_set_actor_modes_8_and_0` (`src/ovl/st00/scene_cues.c:398`) sets Z from −341 to −992. |
| 20/0a | 18198 | 1633 | 2 | cause unknown, shown as it is. None of the four flight stores that zero the `f30` record (711, 750, 778, 963) runs on this pass or the one before. |
| 40/05 | 18858 | 264 | 18 | Flight cue `St02_place_flight_actor_and_step_modes` (385–387) sets Z from −88 to −352. |
| 20/0a | 20658 | 636 | 2 | `St02_step_flight_reset_and_effect_ramp` (778–780) zeroes the `f30` record's position: X from −636 to zero. |
| 40/05 | 21197 | 270 | 18 | Flight cue `St02_flight_scene_E_1_place_actor_mode_7` (883–886) sets Z from −144 to −414. |
| 40/06 | 21861–21865 | 44 | 18 | `St02_scene_move_z_until_frame_17` (2346) adds 44 to fixed-point Z on each animation step. |
| 00/00 | 22272 | 4584 | 18 | `Stg_step_forest_arrival_scene` (`src/ovl/st03/area_spawns_and_forest_scenes.c:970`, state 2) places the player at (−4584, −1, 1431). Its state 4 store (1005) runs on 22441 and moves nothing; the skip store (1097) never runs. |

The causes of 20658 and 22272 come from one logged run: the audit build logs
the seven candidate stores (`NOTES` in `tests/interp_keys_game.py`) with their
pass, and the test is red unless exactly the named store ran on the listed
pass or the one before (`STORES_AT`). Each flight store ran at most once: 711
on 20478, 778 on 20658, 963 on 21497, 750 never.

The audit's part limits were set by hand above the replay's largest change of part
offset, which the audit's `distribution` line prints beside each limit
(`relative max/limit`). The margin is not a rule: it runs from 0 (40/07: 8 of
8) to 85 units (40/06: 43 of 128; 20/1d: 12 of 96), and a part-only jump
inside it stays green there.

The draw number distinguishes repeated appearances of one part in submission
order. A player part uses its mesh ordinal, bone and vertex address. A joint
uses its index, selected block and model head, independent of distance LOD.
Placed meshes use the containing slot, model head and selected mesh. The
uncalled unflagged sweep and records without a known allocation are counted
misses. Other slot handlers and queued shadows belong to N9.

### N9 as built: element keys

N9 hands the N8 store (`src/pc/features/interp/keys.c`) one key per drawn
element of six more sites. The owner, its generation and the element's identity
live in the store, never in game memory; the game C has `PC_HOOK()` lines only.

**The rule: a wrong pair is worse than no pair.** An element's key is what the
game itself tells it apart by, never a count of what its owner queued before
it. An element without a certain identity gets no key: it is drawn as the
original draws it, without an in-between place, and is counted by reason.

| Site | Hook at the drawer | Owner | `key.part` |
|---|---|---|---|
| billboard | `Model_draw_billboard`, at its last load before the packets | the slot whose model block the handler was given | 0 (the picture word is `key.model`) |
| stage | the three `Stg_model_draw_*` handlers, before the mesh call | the same | the handler's number (4, 5, 6); the mesh is `key.mesh` |
| sprite, line | `Effect_draw_queued_sprites`, per entry (a line is the entry whose type is not 1) | the actor a pool walk was stepping when the allocator returned the packet | the number the place declared (`PC_HOOK(key_part, n);` on the line before the call), with the place in `key.where`; no declaration: no key |
| square | `Effect_draw_queued_squares`, per entry | the same | the same (the kind is off: nothing calls the drawer) |
| shadow | `Shadow_draw_queue`, per record | the record the writer was given (`Shadow_queue_actor`, `Shadow_queue_actor_unclamped`), or the stepped actor for `Shadow_queue_at_ground` | a record's own shadow: 0, the record is the identity; `Shadow_queue_at_ground`: the declared number and place, as a sprite |

The owner is saved where the element is queued and used up where it is drawn:

- The eight pool walks of `src/main/game_states.c` (nine indirect calls) name
  the actor being stepped before each call and clear it after.
- `Effect_take_sprite_primitive` and `Effect_take_line_primitive` record the
  packet's address and queue place for that actor. The three shadow writers
  record the queue place and the twelve bytes of the record just written.
- A record is believed at the drawer only in the pass it was written in, and
  only if it still names what the game draws: the same packet address, or the
  same twelve bytes. Nothing is ever paired by queue order or by a count.
- **Identity.** A record's shadow is told by its record. Every other queued
  element is told by the place that queued it and the number the game's own
  code gives it there: the line before the call declares it
  (`PC_HOOK(key_part, n);`, `n` the game's part index or 0 for a place with
  one element). The places that declare today: the pickup's sprite
  (`src/main/stage_fx.c`), the shadow of the tumbling thing in the opening
  flight (`src/ovl/st02/flight_motion.c`), the body shadow and the four part shadows of
  the st05 landing actor (`src/ovl/st05/stage_objects.c`, parts 0 and 3, 6,
  9, 12), and the shadows, trails, rings and quads of stages 5, 6, 0a to 0c, 0e,
  10, 11, 14, 17, 19, 1a, 1d and 1e that N11 names ("What was repaired"). Every place is listed in [element-sites.md](element-sites.md), which
  `tools/pc/elemcensus.py` makes from the game C and checks (a declaration not
  directly before its call, a constant number in a loop, a writer whose
  address is taken, an append outside the writers).
- **What the declaration cannot promise is checked as the game runs.** One
  owner, place and number twice in a pass: the place queues several elements
  its number does not tell apart, and none of its elements gets a key for the
  rest of the run (`ambiguous`). A record with two shadows in a pass: neither
  gets a key, nor any later one of that record until its slot is taken anew.
  A model drawn twice in a pass by a pool drawer (billboard, stage): neither
  draw gets a key and the next pass cannot join the first.
- **A kind carries keys only when a run of the real game has shown its pairs
  right.** One table in `keys.c` (`kinds[]`) holds a switch and a reason per
  kind; `PROVEN` in `tests/interp_elements_game.py` names the run of each kind
  that is on, and `tests/test_interp_elements.py` holds the two lists against
  each other. Off today: lines (every place of the real game that queues one
  declares no part, so no pair of a line has been seen) and squares (nothing
  calls `Effect_draw_queued_squares`).

An element without a sure owner gets no key, is drawn at its new place and is
counted under one of seven names (`PcInterpElementReason`):

| Name | Meaning |
|---|---|
| `no_step_owner` | queued while no pool walk was stepping an actor |
| `no_record` | no record of this pass fits the entry: a shadow record was rewritten after its writer, or the entry is left from an earlier pass |
| `unknown_owner` | the owner has no allocation generation (not seen by an allocator hook, or it queued after its own free in the same step) |
| `full` | the pass store is full |
| `no_identity` | queued at a position by a place that declares no part |
| `ambiguous` | its identity was in the pass twice (see above) |
| `kind_withheld` | its kind's switch is off |

A consumer reads a hit as the table in `keys.h` says (origin and `transform.tr`
per site). A key is a statement of identity only: a joined element that moved
far (a shadow whose ground changed height, an actor a scene placed elsewhere)
is still the same element, and the consumer decides whether to blend or snap.

**Inline sprites (N11).** Two overlay files append to the effect queue themselves,
without the allocator: `src/ovl/st00/ruin_objects.c` and
`src/ovl/st09/tile_triggers_and_shootables.c`. Each Stg_tile_trigger_wait queues
one corner sprite at most. Both require f0D == 4 and f03 != 0 together. No shipped spawn row has both (MJS 261223-120903-8f7665). The overlay_sprite hook supplies its own record,
site and part 0. Byte +9 cycles through colours. It does not identify a part.
The same generation, site and part must survive to join. An unregistered
record gets unknown_owner even inside a known actor's step.

Game_stage and the area byte are checked at frame start and again before
each draw. A change calls pc_keys_cut, clearing both passes even for an
unchanged slot. Loading frames cut too. Game_init_state and Title_start_scene
also reset the pools through Pool_reset_actor_pools and key_reset. Ordinary
area entry need not reset every pool. Model_draw_jointed_st17 already uses
the N8 AIR site around Model_draw_block_bounded, with joint i and its mesh.

**Shadows of an earlier pass.** The fight route draws 64 shadows whose record
was written in an earlier pass (no writer wrote that queue place in the pass
it was drawn in; which scene does it is not named). They get `no_record` and no key; the observer counts them by itself
(`shadow_stale=64` in its `N9` line, with `shadow_changed` and
`queue_unrecorded` for the other two causes, both 0 on the two routes).

**Proof** (`tests/interp_keys_game.py` with `tests/interp_elements_game.py`,
an MJS game-data job; the synthetic half is `tests/test_interp_elements.py`).
Two routes from boot: the Kattelox replay of N8 and `config/pc_play_death.press`
(a fight in the ruin, GAME OVER, the attract demo, the title). On each:

- the state chain of the build with the hooks compiled out, of keys off and of
  keys on is equal line for line (the instrumented build's too);
- an observer that never reads the store gives the expected key of every drawn
  element: the owner from the allocators' returns and the pool walks' calls, a
  packet by its address, a shadow by its queue place with the actor's x and z
  as a check. Key, join and reason must agree element by element, and the
  per-site counts at the end;
- per site and owner kind, the largest move of a joined element in one pass is
  held against a limit frozen from the measuring run (`LIMITS`). A longer move
  is red unless `REVIEWED` lists that pass and size with its count and a cause
  class (`ground`, `placed`, `unknown`) that the pair's own values must fit. A
  kind without a limit and a limit without its kind are both red;
- the observer's expected identity of a queued element comes from its own
  names of the declared places (`PARTS` in `tests/interp_elements_game.py`,
  written from the game's code by hand, never read from the `key_part` lines)
  and never from a count: an element at an unnamed place must have no key, and
  a key that the same owner's other named element had a pass before is a
  **wrong pair** (`N9 wrong pair`, counted apart from the mismatches);
- planted faults of the store, one binary each, must end the observer red:
  on these two routes two shadows swapped (`shadows_swapped`), a freed slot's
  next owner given its predecessor's generation (`slot_rejoined`) and a queue
  record written one place late (`queue_record_shifted`).

**Scenes** (`N9_SCENE=name`, one MJS job each; `SCENES` in
`tests/interp_keys_game.py`). A scene is the last entry of a chain of the
release check's cards (`config/release_charged.yaml`), played to its end by the
build without the hooks, keys off, keys on and the observer: the four state
chains must be equal line for line, and the observer green. A scene has no
table of limits; its figures are printed.

Equal chains do not say that the scene happened: four runs whose save failed
alike are equal too. So each of the four runs of the last entry is also judged
by the release check's own rules for that entry (`release_check.judge`, the
judging part of `run_one`: the exit, the frame bound or the save, every press
gone down, the facts at their passes, the card's files and seals). The run
goes to its own end and its state log holds every pass, the last fact's
included (a run bound by N frames holds N+1 lines: the top of pass N+1 is
logged before the bound ends it; exactly that count is required, or for the
entry that ends at its save the stated least). The scene's line names what was judged; an entry that states no
fact and no card is printed as not judged and the job ends red (none of the
eighteen is such an entry). Two planted failures (`N9_SCENE_PLANT=1`, table
`SCENE_PLANTS`) leave out the entry's last presses in every binary alike and
must be refused with equal chains: `start` without the two START presses
(`gmode=3, expected 4`), `save` without the presses of the second save (the
card keeps its one file).

The card judged is the one the run wrote (`card_written`). The `save` entry
plays on from a copy of the first card, and the 2.0 program never changes the
file it is given: it writes to that file's `-2.0` sibling (`card20_path`). Read
from the copy, the second save could not be seen at all (the first whole run of
the scene was refused for a save that had happened, with the planted failure's
own text); and a sibling left by the run before would be played and judged in
place of the next run's. So the sibling is removed before each of the four
runs and judged after it; a run that writes none is refused (`card was not
written`).

| Scene | Entry | What it holds |
|---|---|---|
| `attack` | `route-attack_robots` | stage 5, two robots brought down |
| `landing` | `route-attack_unforged` | the whole attack: the st05 landing actor's body and part shadows (the declared places 2 and 3), pickups' sprites, up to three queue elements in a pass |
| `continue` | `attack-unforged-win-continue` | Continue from the title into stage 5 |
| `gameover` | `death-continue-title` | GAME OVER, then Continue |
| `weapon` | `seg_maingate_win` | a special weapon at the Main Gate's boss: 17,306 sprites and 10,967 lines, all from places without a declaration (`no_identity`) |
| `boss` | `seg_lake_bosskill` | the Lake Jyun sub-gate's boss: 8,456 lines (`no_identity`), 396 pickup sprites keyed, two queue elements in a pass |
| `start` | `pause-return` | the START screen opened and closed |
| `shop` | `card-road-stage10` | the Junk Shop, the START screen's equipping, the road (the entry ends at its save, below its frame count in passes: at least 30300) |
| `save` | `support-save2` | the SUPPORT screen and the game's own save |
| `cityhall` | `card-cityhall-unforged-heal` | N11's repaired places of stage 6 (ends at its save: at least 53600) |
| `woods` | `card-forest-entrance-unforged` | N11's of stage 0a, the boss of the Cardon woods (ends at its save: at least 50600) |
| `cardon` | `card-cardon-chapter4` | N11's of stages 0c and 0e (ends at its save: at least 51400) |
| `lake` | `card-lake-chained-chapter7` | N11's of stages 0b and 14 (ends at its save: at least 133900) |
| `airship` | `card-lake-earned-mb-city-gauge` | N11's of stage 17 (ends at its save: at least 43400) |
| `uptown` | `card-lake-earned-mb-uptown-win` | N11's of stage 19 (ends at its save: at least 31900) |
| `street` | `card-lake-earned-mb-street2` | N11's of stage 1d (ends at its save: at least 27600) |
| `omega` | `card-lake-earned-mb-maingate-door-omega` | N11's of stage 1a (ends at its save: at least 29800) |
| `ending` | `seg_lake_earned_mb_maingate_omega_through` | N11's of stages 1a and 1e, played to the end |

Two plants run in a scene:

- `queue_shifted` (an element joined to the record of its queue neighbour) in
  `boss`, which holds two queue elements in a pass;
- `count_identity` (the fault of the first review: an element told from its
  owner's others by how many the owner queued before it) in `landing`. The
  landing actor queues its body shadow under one flag (0x100) and its four
  part shadows under another (0x80), but the game's code sets and clears the
  two together, so on a played route the first never goes while the others
  stay. The reviewed fault's scene is therefore made in the real scene by the
  observer's game C: in the binaries `first_dropped` and `count_identity` the
  body shadow is left out on every odd pass (`N9_DROP_FIRST`). `first_dropped`
  is the store as it is and must stay green with the scene counted
  (`first_gone` 1,511, no wrong pair); `count_identity` must be red **with
  wrong pairs** (12,093, the first at pass 27970: the body shadow's key is the
  key the part shadow of part 3 had a pass before).

Six more plants run against the synthetic test only (`SYNTHETIC_ONLY`:
`many_forgotten`, `record_twice_forgotten`, `declaration_waits`,
`twice_numbered`, `kind_on`, `ended_owner_refused`); every plant, the game ones
too, must fail the synthetic test (`test_planted_fault`). The synthetic test
gives each element a number of its own in the scene's table, apart from the
order it is queued in, and plays one owner's first element removed, one in the
middle removed, two swapped and one added in front.

The measuring mode (`N9_MEASURE=1`, with `N9_CENSUS=name=press:end,...` for
other routes) prints every histogram and tries every judgement; it always
exits 3 and is never a verdict.

**What the real game does not show.** No pair of a line: the lines of the
`boss` and `weapon` scenes come from places that declare no part, so the kind
is off. No square: nothing calls its drawer. No place that queues one owner,
place and number twice in a pass (`many` is 0 on every route and scene; the
game run refuses to pass the day one does while `many_forgotten` is still
synthetic-only). The landing actor's first shadow never goes by itself (above).

### N10 as built: the backdrop at 60

`src/pc/features/interp/backdrop.c`. Two hooks in `Backdrop_draw_layers` read each layer's record: one after its scroll step and
before the wrap, one when its chain of sprites is finished. The PS1 build has neither.

- **The way of a layer** is settled when the game draws it. A drifting layer moved by its own step. A layer that follows the camera
  gets a new scroll each pass: up and down it is compared before the wrap (a fast look moves it further than a low layer is high),
  sideways the shorter way round is taken, because a whole turn of the camera is exactly the layer's width. A layer that stands still
  has no way. Three scripts slide a layer besides: the opening flight by 0x15555 (1.33 pixels) a pass, the Main Gate's arena scene by
  0.67, the title's picture by one pixel every third pass. Up to two pixels a pass are therefore part of the way of a layer that does
  not follow the camera.
- **The picture in between** takes the layer's own sprites from the kept list, each moved by the same whole pixels. Behind the
  layer's last sprite, under the same drawing state, come the tiles that the move brings into view; their pictures are taken from a
  copy of the layer's table, round its wrap. There is no second chain in the game's memory.
- **Left at the game's place, and counted by reason**: `first` (not drawn in the pass before), `changed` (other tiles, another
  size or another way of moving), `jump` (more than two pixels from where its movement leads: a script put it there), `far` (exactly
  half a turn at once), `odd` (a place outside the layer: the title's picture ends 11 pixels left of its own edge, and the game leaves
  that strip bare). A cut has no picture in between at all.
- **Which layers there are**: `tools/pc/backdrop_census.py` reads every overlay's table from the split asm. The largest layer has
  80 x 64 tiles.
- **Checks**: `tests/test_pc_backdrop.py` compares the picture in between with the game's own drawing of a layer standing at that
  place, every pixel; `tools/pc/backdrop_play.py` does the twin run in the game and `tools/pc/backdrop_check.py` judges its log.
