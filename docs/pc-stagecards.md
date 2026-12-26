# PC port: a playable card for each stage (m7-stagecard1, 2026-11-11)

Problem P3 of the playthrough survey (lane6's `docs/pc-playthrough.md`, milestone 15): a card made with `pc_game --save-stage N`
keeps stage 0's start position, so Continue loads stage N's overlay with the player at stage 0's coordinates, and in most stages
the player falls through a void. The stage sweep proved that every overlay loads, not that the stages play. This task makes
the forged card start at a real spawn point of stage N. Runs and pictures stay under `build/` (game output, never committed);
no coordinate taken from the disc is written in this file.

## Where Continue puts the player

The save keeps the player's position and angle. `Save_image_build` copies Player_work `+0x14` (x, y, z and the fourth halfword,
eight bytes) to the image's `+0x1C0` and `rot.y` (`+0x56`) to `+0x1C8`. On a load the unpacker `func_80065AA8` copies them into the
spawn record `Stage_request`: the point `D_800C3560..64` (from the image's `+0x1C0`, `Save_image_player_position_block`), the angle `D_800C356A` (from
`+0x1C8`), the stage `Stage_request_stage` and the area `Stage_request_entry` (the save's `Game_stage` and `D_800C1B61[0]`). It also clears
`D_800C356D`. Main state 2 (`Game_spawn_state`, step 0) then puts the player at the spawn record's point and angle
(`Player_place_at_spawn`). Because `D_800C356D` is 0, the stage's `Stg_entry_setup` passes `place` = 0 to `func_8002EA50`, and the
stage's own spawn list does not move the player again. So the point and the area the save holds are where Continue starts.
A door transfer fills the same record from the door entry, and a scripted entry (place set) uses the spawn list.

So the fix is on the card side only, and it changes no game code:
- **`pc_game --save-pos X,Y,Z,ANG`** (`src/pc/game/pc_main.c`) sets `pl->pos.x/y/z` and `pl->rot.y` just before the packer, as
  `--save-stage` sets `Game_stage` and `--save-entry` sets the area byte `D_800C1B61[0]`. It is given once, or once per
  `--save-at`. The live values are put back after each save. `tools/pc/game_run.py` passes it on.
- **`tools/pc/stage_spawns.py`** finds the points. It reads the matching build's overlays (`build/us/ovl/stNN.bin` and `.elf`,
  identical to the disc's; read at run time only) and the two per-area tables that each stage's `Stg_entry_setup` names in its
  C. The **door lists** are the tables put in scratchpad 0x50: 0x18-byte `Stg_ent` records, where byte `+6` is the destination
  stage, `+7` the destination area and `+0x10..+0x16` the destination point and angle, which `Stage_trigger_test` copies into the
  spawn record. The **spawn lists** are the tables passed to `func_8002EA50`: 0x14-byte records, and a kind-0x00 record for
  player 0 is where a scripted entry puts the player (angle = byte `+7` × 16). Each table ends at the next symbol of the ELF.
  The candidates of stage N are its own spawn-list player entries, then every door entry of all 31 overlays that leads into
  stage N, sorted by area. `args N auto` gives `--save-entry A --save-pos X,Y,Z,ANG` for candidate 0, except where `AUTO_PICK`
  names another one (stages 22 and 24 → 1, "Stops" below).
- **`SSWEEP_SPAWN=auto tools/pc/ssweep.sh N`** builds the card from those options. During Continue it logs the player's state
  line every 250 passes (`--jev-log`), dumps a picture at pass 19,500, and ends its line with the verdict.

A stage that no table names a point of gets one `fallback` candidate: area 0 at the origin (0, -1, 0). It is not a table's
point, and the table marks it.

## Verdict

`stage_spawns.py verdict` reads the `S pass=...` lines. It takes the play samples: game state 3, in the stage the run ended in.
**STANDS** means the second half of those samples moves y by at most 64. **FALLS** means y moves more than that (a fall through a
void runs y over the whole s16 range, -32,000 to +31,000, again and again). **NOT IN PLAY** means fewer than four play samples.
A run that ends outside state 3 after standing gets `then left play: state S from pass P` added. The positions in the table are
the last play sample's. A y below -1 means the floor under the spawn point is higher than the point: the player was put on that
floor and stood there.

## The table (20,000 frames from Continue, `SSWEEP_SPAWN=auto`)

Tree: `70bbe4480` plus this task's tools (no game code changed), 2026-11-11, headless (`--no-audio`), 8 stages at a time.
"start" is the candidate `auto` picked (its index and source, from `stage_spawns.py list N`); "window" is the last play sample's window
(`0x13 + stage`) and, where the run ended in another stage, that stage. Stage 22 was swept with `SSWEEP_SPAWN=0` first (area 0: a
scene moved the player to stage 19), then with 1 and 2; `auto` now picks 1 for it.

Of the 31 stages, 1, 2 and 7 fall at the origin fallback; m7-stagefix2 found they are not play stages (title, a scene stage, the
attract demo and story scenes). Of the 28 play stages:
- **26 stand in play for the full 20,000 frames at a table start**: stages 0, 3, 4, 5, 6 and 8 to 28 (22 and 24 at area 1, `auto`).
- **Stage 29** stands at its table start, but enemies kill the player: game over (state 9) from pass 7,000 to the end of the run,
  so it is in play only until then (stop 3).
- **Stage 30** stands for the full 20,000 frames, but at the origin fallback, not at a point a table names (stop 6).

So 27 stages stay in play with a steady y to the frame bound, 26 of them from a table start (m7-lowcur1, the stagecard1 review's
count). Stage 24 area 0 no longer stops (m7-stagefix2: its scene runs to stage 27, as on Redux). The pale sheet of stage 23 and the
transfers of stage 22 are what Redux shows too ("Stops 1, 2, 4 and 5 against Redux" below).

| stage | overlay | start (candidate) | area | Continue, 20,000 frames | verdict | window | note |
|---|---|---|---|---|---|---|---|
| 0 | st00 | 0: spawn st00 area 1 | 1 | frame bound | STANDS | 0x00000013 | the New Game area (area 1 of the first ruin) |
| 1 | st01 | 0: fallback (origin) | 0 | frame bound | FALLS | 0x00000014 | **not a play stage**: the title screen (m7-stagefix2, stop 1) |
| 2 | st02 | 0: fallback (origin) | 0 | frame bound | FALLS | 0x00000015 | **not a play stage**: a scene stage, entered from stage 0's controller (m7-stagefix2, stop 1) |
| 3 | st03 | 0: spawn st03 area 0 | 0 | frame bound | STANDS | 0x00000016 |  |
| 4 | st04 | 0: spawn st04 area 0 | 0 | frame bound | STANDS | 0x00000017 |  |
| 5 | st05 | 0: spawn st05 area 0 | 0 | frame bound | STANDS | 0x00000018 | the stage moves the player at once (a scene); stands where it leaves the player |
| 6 | st06 | 0: spawn st06 area 0 | 0 | frame bound | STANDS | 0x00000019 |  |
| 7 | st07 | 0: fallback (origin) | 0 | frame bound | FALLS | 0x0000001A | **not a play stage**: the attract demo and story scenes (title controller), entered from the title, stage 10 and stage 25 (m7-stagefix2, stop 1) |
| 8 | st08 | 0: spawn st08 area 0 | 0 | frame bound | STANDS | 0x0000001B |  |
| 9 | st09 | 0: spawn st09 area 0 | 0 | frame bound | STANDS | 0x0000001C |  |
| 10 | st0a | 0: spawn st0a area 0 | 0 | frame bound | STANDS | 0x0000001D |  |
| 11 | st0b | 0: spawn st0b area 0 | 0 | frame bound | STANDS | 0x0000001E | the area-0 spawn point at the room's centre puts the player on top of a console; it stands there |
| 12 | st0c | 0: spawn st0c area 0 | 0 | frame bound | STANDS | 0x0000001F |  |
| 13 | st0d | 0: spawn st0d area 0 | 0 | frame bound | STANDS | 0x00000020 |  |
| 14 | st0e | 0: spawn st0e area 0 | 0 | frame bound | STANDS | 0x00000021 |  |
| 15 | st0f | 0: spawn st0f area 0 | 0 | frame bound | STANDS | 0x00000022 |  |
| 16 | st10 | 0: spawn st10 area 0 | 0 | frame bound | STANDS | 0x00000023 |  |
| 17 | st11 | 0: spawn st11 area 0 | 0 | frame bound | STANDS | 0x00000024 |  |
| 18 | st12 | 0: spawn st12 area 0 | 0 | frame bound | STANDS | 0x00000025 |  |
| 19 | st13 | 0: spawn st13 area 0 | 0 | frame bound | STANDS | 0x00000026 |  |
| 20 | st14 | 0: spawn st14 area 0 | 0 | frame bound | STANDS | 0x00000027 |  |
| 21 | st15 | 0: spawn st15 area 0 | 0 | frame bound | STANDS | 0x00000028 |  |
| 22 | st16 | 1: spawn st16 area 1 | 1 | frame bound (`SSWEEP_SPAWN=1` run) | STANDS | 0x00000029 | area 1 (auto); areas 0 and 2 run a scene that transfers to stage 19 (area 11) / 27 (area 6) within ~1,500 passes (both stand there); Redux does the same at the same passes (m7-stagefix2, stop 5) |
| 23 | st17 | 0: spawn st17 area 0 | 0 | frame bound | STANDS | 0x0000002A | stands; the pale semi-transparent sheet over the lower half is the stage's own: Redux shows it too (m7-stagefix2, stop 4) |
| 24 | st18 | 1: spawn st18 area 1 | 1 | frame bound | STANDS | 0x0000002B | area 1 (auto); area 0 stopped (SIGSEGV in `st18:Stg_step_slot5_vertex_scripts`) until m7-stagefix2: it now runs a scene and moves to stage 27 (area 6) at pass ~8,000, as on Redux (stop 2) |
| 25 | st19 | 0: spawn st19 area 0 | 0 | frame bound | STANDS | 0x0000002C |  |
| 26 | st1a | 0: spawn st1a area 0 | 0 | frame bound | STANDS | 0x0000002D |  |
| 27 | st1b | 0: spawn st1b area 0 | 0 | frame bound | STANDS | 0x0000002E |  |
| 28 | st1c | 0: spawn st1c area 0 | 0 | frame bound | STANDS | 0x0000002F |  |
| 29 | st1d | 0: spawn st1d area 0 | 0 | frame bound | STANDS, then game over (state 9 from pass 7,000) | 0x00000030 | stands, is attacked and dies: game over (state 9) from pass 7,000, then the headless hang of P2 |
| 30 | st1e | 0: fallback (origin) | 0 | frame bound | STANDS | 0x00000031 | no table names a point: the fallback origin stands (a forest) |

## Stops, and the proposed fix tasks

Each stop is written as a proposed task; none of them is fixed here (game code is out of this task's scope).

1. **Stages 1, 2 and 7: no table names a point (FALLS).** No overlay's door list has an entry whose destination stage is 1, 2
   or 7, and their own spawn lists have no player-0 record. So these stages are entered some other way: by a scene or an event
   that fills the spawn record `Stage_request` itself (stage `Stage_request_stage`, point `D_800C3560`), or by a door list that the two table
   symbols don't cover. The origin fallback is over a void, and the player falls through it for the whole run.
   *Proposed task:* find the writers of `Stage_request_stage` / `D_800C3560` that set stage 1, 2 or 7 (main and every overlay's C; a Redux
   write watch on `Stage_request_stage` during a playthrough that reaches them is the fallback). Add their points to `stage_spawns.py` as a
   third source. If no code names a point, use a ground point read from the stage's collision map at run time.
2. **Stage 24 (st18), area 0: SIGSEGV.** Continue into area 0 stops in `st18:Stg_step_slot5_vertex_scripts` (`src/ovl/st18/takeoff.c:389`), reading
   `PS1_P(s16, D_801078B4)[1]`. The cursors `D_801078B4`, `D_801078B8` and `D_801078BC` are all still 0 there. Call path:
   `Game_play_state` → `func_80015DB4` → `Actor_step_pool_40` → `func_801010FC` → `func_801009A0` → `Stg_step_slot5_vertex_scripts`. On the PS1 a 0
   cursor reads low RAM and goes on; on the PC `PS1_P(T, 0)` is NULL. A save made in the game probably never reaches area 0 with
   the cursors unset (a scene sets them on the way in), but a card can. *Proposed task:* in Redux, Continue from the same card
   (`SSWEEP_SPAWN=0 tools/pc/ssweep.sh 24`'s card) and see what the PS1 reads at the 0 cursor and whether area 0 then runs. Then
   either map low RAM for `PS1_P(T, 0)` reads (a PC-side change), or add a `PC_HOOK` at that site. `auto` uses area 1 until then.
3. **Stage 29 (st1d): game over from pass 7,000.** The player stands at the start, enemies attack it and kill it; the run then
   sits in state 9 (game over). The headless game-over stall is the playthrough survey's P2, so this is not a new stop.
   *Proposed task:* none beyond P2. To play the stage from a card, pick a start away from the enemies (`stage_spawns.py list 29`,
   `SSWEEP_SPAWN=K`), or give the card a full life and weapon state.
4. **Stage 23 (st17): a pale sheet over the lower half of the picture.** The player stands, but the picture at pass 19,500 has
   a pale semi-transparent layer over its lower half in both sweeps. This could be the stage's own effect (water, glass, a fog
   plane) or a blend-mode fault of `gpu_soft`. *Proposed task:* take the same picture in Redux from the same card and compare;
   if they differ, it is a GPU task.
5. **Stage 22 (st16), areas 0 and 2: a scene moves the player on.** Within about 1,000 passes, Continue into area 0 ends in
   stage 19 and area 2 ends in stage 27, standing in both. That is most likely the game's own scripted transfer (a cut-scene
   stage), not a PC fault. *Proposed task (small):* confirm the same transfer in Redux from the same cards. `auto` uses area 1,
   which stays in stage 22.
6. **Stage 30 (st1e): standing at a fallback point.** No table names a point of stage 30 either, but the origin happens to be
   over ground (a forest), so it stands. It belongs with task 1: a real start point would make the card honest.

## Stops 1, 2, 4 and 5 against Redux (m7-stagefix2, 2026-11-11)

The same forged cards (`SSWEEP_SPAWN=0` for stage 24, `0` and `2` for stage 22, `auto` for stage 23) were continued in PCSX-Redux
(interpreter, soft GPU, the SCPH-7001 BIOS) with the sweep's presses at the same game moments (`cd:9+K`), a state line every 250 passes
and the display area at the same `pass:P` moments as `pc_game --dump-at`. Pictures and logs stay under `build/` (game output).

- **Stop 1 (stages 1, 2, 7): not play stages.** None has a player spawn record or a door in or out (also counting doors whose
  destination point is all zero, which `stage_spawns.py` skips); the game enters each by code that fills the request record
  `Stage_request` itself (stage `Stage_request_stage`, area `Stage_request_entry`, point and angle 0):
  - Stage 1 (`st01`) is the title screen. Only the title task `Title_toggle_stage` (`src/main/game.c`) sets it (it toggles `Game_stage`
    between 1 and 7, area 0). A New Game run goes from stage 1 straight to stage 0.
  - Stage 7 (`st07`, 8 areas) runs the title controller (`TitleCtl`), not stage records: the attract demo from the title task, and
    the story scenes that stage 10 (`st0a` `boss_exit.c`, area 5) and stage 25 (`st19` `func_80111FE4`, area = its argument)
    transfer to; `st07` moves between its own areas the same way.
  - Stage 2 (`st02`, 4 areas) is a scene stage: stage 0's controller `func_8010194C` (`st00` `scene_cues.c`, its step 7) sends the
    player there (area 0), and its entry picks one of its scenes by scene flags (`St02_start_transition_by_scene_flag`).
  So a card into them starts a scene, not play; the origin fallback is what the game itself uses, and the "FALLS" verdict only says
  the player record is not standing on anything there. The table marks the three "not a play stage".
- **Stop 2 (stage 24, area 0): fixed.** On Redux the cursors `D_801078B4` and `D_801078BC` (and the slot-6 pair `D_801078CC` /
  `D_801078D4`) are 0 at the first 245 calls of `st18:Stg_step_slot5_vertex_scripts` (pass 5,059 on); the PS1 reads the halfword at address 2,
  which is 0 (low RAM holds `03 00 00 00` there), so nothing steps; the schedule then matches and sets the cursors, and area 0 runs
  on. The cursors are 0 on every fresh load of the overlay (zero words in its data), so any entry into area 0 reads them, not only
  a forged card. The steppers now read the cursor through `PS1_P_LOW`, as the st00/st02 copies of the family do (a plain cast on
  the PS1; `make check` byte-identical). The PC then plays the same scene as Redux and both move the player to stage 27, area 6, at
  (-64, -1, 192), angle 2048, between pass 8,000 and 8,250; the pictures at pass 6,000 / 7,500 / 9,000 differ in 0.8 / 0.0 / 0.4 %
  of pixels. `auto` keeps area 1, which stays in stage 24.
  *Census of the same pattern* (a cursor that is 0 at load and read every frame before a schedule sets it): the stepper family has 15
  copies; st00 (3) and st02 (2) already use `PS1_P_LOW`, st18 (2) now does, and 8 MATCHING copies still read through `PS1_P`: st07
  `Stg_step_timed_tracks` / `Stg_step_timed_tracks_b`, st15 `St15_step_vertex_scripts_0F_12` / `St15_step_vertex_scripts_10_13`, st1b `Stg_step_slot5_vertex_scripts` / `Stg_step_slot6_vertex_scripts`, st1e
  `Stg_step_slot5_vertex_scripts` / `Stg_step_slot6_vertex_scripts` (4 reads each). Each would stop the same way when its object runs before its first match;
  m7-lowcur1 moved all 8 to `PS1_P_LOW` (PS1 byte-identical, still MATCHING), and the functest `stepper_low_cursor` runs the 10
  `PS1_P_LOW` copies outside st00/st02 with 0 cursors (with `PS1_P` each stops with SIGSEGV at its first read). No card start of
  stages 7, 21, 27 or 30 (every area) runs these 8: their objects belong to scenes a card does not start. Their
  setters (one per cursor) read through the cursor only after a match or a step, and the halfword at address 2 is 0, so they never
  see a low cursor. The broad upper bound: 273 `PS1_P` sites in 108 functions read through 111 globals that are 0 at load (method in
  the m7-stagefix2 report); most are set by an init before any read.
- **Stop 5 (stage 22, areas 0 and 2): equal, closed.** Redux runs the same scene and transfers at the same passes: area 0 to stage
  19 (area 11) between 5,750 and 6,250, area 2 to stage 27 (area 6) between 6,000 and 6,500, both at (-64, -1, 192). The state
  lines match the PC's at every 250-pass sample. The picture at pass 5,500 (the airship shot) is the same shot; 24 % of pixels
  differ by shading on the moving green foreground plane (6.5 % by more than 24 levels), 1.6 % at pass 7,000.
- **Stop 4 (stage 23, the pale sheet): equal, closed.** Redux shows the same pale semi-transparent sheet over the lower half from
  the same card: the stage's own effect, not a `gpu_soft` fault. At pass 5,500 1.5 % of pixels differ (0.3 % by more than 24 levels);
  at pass 10,000 12.7 % differ, almost all in the back-wall panel at the top left, whose brightness pulses (a phase difference
  of that animation, not the sheet).

## Every area from a card, against Redux (m7-lowcur1 sweep, m7-stagefix3, 2026-11-11)

m7-lowcur1 continued a forged card at one point of every area of every stage (the first `stage_spawns.py` candidate of each area,
the origin fallback where there is none): 145 starts, plus 23 for stages 7, 21, 27 and 30 (20,000 frames each). Its stops were
continued in Redux from the same cards (the presses and state lines of the stagefix2 runs, with breakpoints on the functions involved).
After m7-stagefix3, **138 of the 145** starts reach the frame bound (137 before) and **22 of the 23** (21 before):
- **st17 `func_80117B08` (stage 23, area 3): fixed.** Redux calls it once with all 16 bytes of its script cursor `D_80122B68` 0
  (pass 5,652) and reads byte 1 of low RAM (0); the scene then sets the scripts and goes on. The cursor is 0 on a fresh load of the
  overlay, so this is a real path. Its four script reads and those of its st19 twin `func_80111C6C` go through `PS1_P_LOW`
  (PS1 byte-identical, both MATCHING; functest `script_low_cursor`). The PC then follows Redux: 15 equal samples (stage and
  position, pass 5,000 to 8,500).
- **Stage 2, areas 2 and 3 (SIGSEGV in `RotMatrixYXZ` from `Actor_pose_build_yxz`): a real path, fixed on lane6.** Redux calls
  `Actor_pose_build_yxz` with the slot `0x8009F4C8` from st02 `func_80102990` in the stage's scene. st02 declared it `Actor_pose_build_yxz(s32)`
  and passed `PS1_A(rec)`, a raw address in a pointer parameter on the PC. lane6's m7-pcplay3 (`53ff2b3da`) makes the fix (pass the
  record); with the same change both cards stand in stage 3 at the frame bound. These two starts still stop on this branch.
- **st07 `Stg_entry_setup` (stage 7, areas 5 and 7, `ps1_to_host: 0x000000ff`).** `D_80105658` has 7 entries, so area 7 reads the
  word after it (0xFF). From area 5 the scene moves to area 7 (Redux pass 5,050) and `func_80022FD4` returns before it reads the
  table (`D_800C356C` -1, `D_800C4C48` nonzero); the PC now passes the word through `PS1_P_LOW` (PC-only FUNCTIONAL body), and the
  area 5 card follows Redux (15 equal samples; areas 5, 7, 5, 6, then stage 6). A card straight into area 7 stops on Redux too
  (load address error in `func_80022FD4`): **a card artifact**; the PC stops later in the same area.
- **Stage 6, area 5 (`ps1_to_host: 0x87654321` in `Table_lookup_entry`): a card artifact.** Redux misses the same entry lookup at
  pass 8,702 (area 2 by then; the record at `0x8009CF88`, kind 0x60, sub 0x0F, key 0, table `0x8016C000` of 47 entries) and stops
  with a store address error on the not-found trap. The PC stops at the same moment, as the PS1 does.
  Cause (m7-place61520a): in chapter 0 the area's handler sets flag 0x630 and starts scene 0x12 (`St06_start_scene_12_once_by_flag_630`), which
  goes on to area 2. With 0x630 set area 2 loads the file of the raid's end (0x61, `Stage_set_city_hall_sound_ids`); flag 0x641, which the end of
  the fight sets before scene 0x11, is clear on the card, so `Stg_city_hall_step_raid_scenes` starts the raid, whose actor 0x60/0x0F only the file 0x5F
  has. The game enters area 5 only from scene 0x11: no door leads there. `lock_shots.py` takes this place's card from chapter 1.
- **Stage 18, areas 1 to 4:** the known one-word entry table (`docs/hard/hard-m7-sweep72.md`); these areas do not exist.

## How to reproduce

```
make && make pc-game
mkdir -p build/pc/sc/final
seq 0 30 | SSWEEP_OUT=build/pc/sc/final SSWEEP_SPAWN=auto nice xargs -P 8 -I{} tools/pc/ssweep.sh {} 20000 300
.venv/bin/python tools/pc/stage_spawns.py list 24        # every candidate of a stage; SSWEEP_SPAWN=K picks one
```

Each stage takes 20 to 60 s. The cards are `build/pc/cards/up61sN.mcd`. Run each stage once at a time: two runs of the same
stage share that card and the picture.
