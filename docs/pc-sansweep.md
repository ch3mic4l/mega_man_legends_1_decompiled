# PC port: sanitizer sweep of every stage start (m7-sansweep1)

Task m7-sansweep1 r1 (lane swfix, 2026-11-11). The 145 starts of decomp's lowcur1/stagefix3 list (one save card per stage, area and
spawn position, 27 stages) were each run for 20,000 frames under ASan+UBSan, with the six Continue presses (`cd:9+400` START,
`cd:9+700` DOWN, CROSS at `cd:9+800/1100/1300/1500`).

**Summary.** 138 starts reach the frame bound with no sanitizer report. There is one distinct report, R1: an ASan
stack-buffer-overflow in st06 that hits 2 starts. It is fixed, and both starts now reach the bound clean. The 5 other stops are the
two known card artifacts K1 and K2, where the PS1 stops too. UBSan reported nothing and LeakSanitizer reported no leaks. No
suppressions exist, so none was hit.

## Method

- **Program.** `pc_game` from the sanitizer tree (`make pc-san`, `-fsanitize=address,undefined`) of master at `1a73671ce`.
  - It was built in a scratch worktree on the farm (`tools/pc/pc_farm_build.py`, gcc 13.3, glibc 2.38).
  - That build had one local change: `-fsanitize-recover=undefined` in place of `-fno-sanitize-recover=undefined`. With it, UBSan
    goes on after a report (`UBSAN_OPTIONS=halt_on_error=0`) while ASan still stops at its first report.
  - The binary links only UBSan's recovering handlers (no `__ubsan_handle_*_abort`).
- **Runtime options.**
  - `ASAN_OPTIONS=detect_leaks=1:strict_string_checks=1:detect_stack_use_after_return=1`.
  - `UBSAN_OPTIONS=print_stacktrace=1:halt_on_error=0`.
  - `MML_PC_MISSING=abort`, no audio, a state sample every 250 passes (`--jev-log --jev-step 250`).
- **Where it ran.** One 8-core farm job ran 8 starts at a time: 145 starts in 15 min 41 s.
- **Cards.** The cards are game data. They were never committed and were removed from the farm afterwards.
- **Re-runs after the fix.** The two R1 starts were run again on this branch's own sanitizer build, which halts on UBSan.

## Results

"Frames reached" is the end pass for a run that ended, or the last 250-pass sample before an ASan stop.

| stage | starts (area) | frames reached | sanitizer reports / stops |
|---|---|---|---|
| 0 | 3 (1, 2, 3) | 20,001 | none |
| 1 | 4 (0, 1, 2, 3) | 20,001 | none |
| 2 | 4 (0, 1, 2, 3) | 20,001 | none |
| 3 | 9 (0, 1, 2, 3, 4, 5, 6, 7, 8) | 20,001 | none |
| 4 | 6 (0, 1, 2, 3, 4, 5) | 20,001 | none |
| 5 | 5 (0, 1, 2, 3, 4) | 20,001 | none |
| 6 | 6 (0, 1, 2, 3, 4, 5) | >5,000 (ASan stop) / 8,706 / 20,001 | area 0: ASan R1 (fixed) after 5,000; area 2: ASan R1 (fixed) after 5,000; area 5: stop K1 at 8,706 |
| 8 | 6 (0, 1, 2, 3, 4, 5) | 20,001 | none |
| 9 | 9 (0, 1, 2, 3, 4, 5, 6, 7, 8) | 20,001 | none |
| 10 | 1 (0) | 20,001 | none |
| 11 | 8 (0, 1, 2, 3, 4, 5, 6, 7) | 20,001 | none |
| 12 | 4 (0, 1, 2, 3) | 20,001 | none |
| 13 | 3 (0, 1, 4) | 20,001 | none |
| 14 | 3 (0, 1, 2) | 20,001 | none |
| 15 | 4 (0, 1, 2, 3) | 20,001 | none |
| 16 | 6 (0, 1, 2, 3, 4, 5) | 20,001 | none |
| 17 | 1 (0) | 20,001 | none |
| 18 | 5 (0, 1, 2, 3, 4) | 5,059 / 20,001 | area 1: stop K2 at 5,059; area 2: stop K2 at 5,059; area 3: stop K2 at 5,059; area 4: stop K2 at 5,059 |
| 19 | 14 (0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13) | 20,001 | none |
| 20 | 5 (0, 1, 2, 3, 4) | 20,001 | none |
| 22 | 3 (0, 1, 2) | 20,001 | none |
| 23 | 4 (0, 1, 2, 3) | 20,001 | none |
| 24 | 3 (0, 1, 2) | 20,001 | none |
| 25 | 4 (0, 1, 2, 3) | 20,001 | none |
| 26 | 17 (0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16) | 20,001 | none |
| 28 | 2 (0, 1) | 20,001 | none |
| 29 | 6 (0, 1, 2, 3, 4, 5) | 20,001 | none |

## Reports and stops

- **R1: ASan stack-buffer-overflow, a WRITE of size 4 in `Stage_node_pair_read` (`src/main/model_tables.c:459`).**
  - Call path: ← st06 `func_8011ADD0` (`src/ovl/st06/flyers_and_routes.c:1771`) ← `Actor_step_pool_C0` ← `func_80015DB4` ←
    `Game_play_state`.
  - First seen: stage 6 areas 0 and 2, between passes 5,000 and 5,250.
  - **Cause.** `Stage_node_pair_read` builds a four-word descriptor (`Word4`) at its first argument. `func_8011ADD0` declared that buffer as
    `s32 words[3]`.
  - **What the PS1 does.** The asm puts `words` at `sp+0x18` and `s0` at `sp+0x28`, so the fourth word lands in an unused frame slot
    at `sp+0x24`. It is harmless there. On the PC it writes past the array.
  - **Other callers.** Every other caller (st02, st08, st17, st18, st1b, st1e) already passes `s32[4]`.
  - **Fix.** `words[4]` (commit `3c4e7148c`, one line). `make check` is unchanged (byte-identical). After the fix, stage 6 areas 0
    and 2 run to pass 20,001 with no report.
- **K1: stage 6 area 5 stops at pass 8,706 (known card artifact).**
  - The PC stops on `ps1_to_host: 0x87654321` in `Table_lookup_entry` ← `func_8002F9C4` ← st06 `func_8011E7E8`. This is not a sanitizer
    report. The plain build stops at the same place.
  - docs/pc-stagecards.md on master already explains it: Redux misses the same entry lookup at pass 8,702 and stops with a store
    address error on the game's own not-found trap.
- **K2: stage 18 areas 1 to 4 stop at pass 5,059 (known card artifact).**
  - The PC stops on `pc_ps1_fn: R4: ... is not a function entry`.
  - The cause is the one-word entry table of `docs/hard/hard-m7-sweep72.md`: these areas do not exist.

## How to reproduce

Build the sanitizer tree with UBSan recovering, then run each start with the options above. The command per start:

```
build/pc-san/pc_game --cue disks/us/MML.cue --exe-sha1 <exe sha1> --card1 <card> --card1-scratch \
  --press cd:9+400 START --press cd:9+700 DOWN --press cd:9+800 CROSS --press cd:9+1100 CROSS \
  --press cd:9+1300 CROSS --press cd:9+1500 CROSS --frames 20000 --no-audio --jev-log build/sw/<tag>.jev --jev-step 250
```

- To get UBSan recovering, set `SAN_LINK_FLAGS` in `tools/pc/configure_pc.py` to `-fsanitize-recover=undefined`, in a scratch copy
  only.
- The cards come from decomp's lowcur1 card list (`docs/pc-stagecards.md`).

## With play (m7-sanplay1)

Task m7-sanplay1 r1 (lane swfix, 2026-11-11). The same 145 starts, now with **seeded random play** after the Continue: two seeds per
start, 290 runs, each 20,000 passes of random input (passes 5,400 to 25,399; every start is in play by pass 5,250) under ASan+UBSan.

**Summary.** 271 runs reach the frame bound. The 290 runs give 16 distinct reports, from 6 causes. Two causes are fixed here, byte-identically:
- R16: a NULL second spawn, in st17 and its st0b/st05 twins.
- R4-R13: a UBSan object-size finding in st1a.

Three causes (R1, R2/R3, R15) are already fixed on master. This branch is 127 master commits behind `1a73671ce`, which sansweep1 ran.
One cause (R14) is left as a proposed task. The other stops are K1 and K2 again. No LeakSanitizer report, no hang, no assert.

### Method

- **Program.** `pc_game` from the sanitizer tree of swfix `183c4ea0e`, built on the farm (`pc_farm_build.py --cpus 8`, gcc 13.3), with
  UBSan recovering (`-fsanitize-recover=undefined`, scratch copy only), as in the first sweep. Options as above, `--jev-step 100`.
- **Input.** The six Continue presses, then a press script per run from a small seeded generator (button timings only; Python
  `random.Random(seed)`, seed `1000 * s + n` for seed s = 1, 2 and start number n = 1..145 in the list's order). Four overlapping tracks:
  - d-pad moves (UP mostly, diagonals, DOWN, LEFT/RIGHT sidesteps) held 10-120 passes;
  - L1/R1 turns;
  - fire (SQUARE), lock-on fire (R2+SQUARE held 20-120), jump (CROSS), CIRCLE, TRIANGLE, L2/R2;
  - START or SELECT every 1,200-3,000 passes, with 2-8 menu presses and a closing press.

  About 1,100 presses per run. `walkgen.py` and the Jev/doorroute walkers need a live loop or other legs. A plain press script runs
  in one farm job.
- **Where it ran.** One 8-core farm job, 8 runs at a time: 290 runs in 38 min 25 s.
- **What the play reached.** In 259 runs the game entered state 4 (the sub-screen or menu). In 68 runs the stage changed (a door or an
  area exit). In 56 runs health reached 0.

### Results (per stage, both seeds)

"Bound" is the run reaching pass 25,400. A stop's pass is the last 100-pass state sample before it.

| stage | areas | runs | bound | health 0 | sub-screen | stage changed | other ends |
|---|---|---|---|---|---|---|---|
| 0 | 3 | 6 | 6 | 3 | 6 | 0 | - |
| 1 | 4 | 8 | 8 | 0 | 0 | 0 | - |
| 2 | 4 | 8 | 4 | 0 | 0 | 0 | areas 2, 3 (both seeds): R15 at 5,000 (stage load, before input) |
| 3 | 9 | 18 | 18 | 0 | 18 | 0 | - |
| 4 | 6 | 12 | 12 | 0 | 12 | 0 | - |
| 5 | 5 | 10 | 10 | 2 | 10 | 3 | - |
| 6 | 6 | 12 | 10 | 2 | 10 | 4 | area 5: K1 at 6,200 / 7,400 |
| 8 | 6 | 12 | 12 | 0 | 12 | 0 | - |
| 9 | 9 | 18 | 18 | 6 | 18 | 6 | - |
| 10 | 1 | 2 | 2 | 0 | 2 | 0 | - |
| 11 | 8 | 16 | 16 | 0 | 16 | 2 | - |
| 12 | 4 | 8 | 8 | 0 | 8 | 0 | - |
| 13 | 3 | 6 | 6 | 0 | 6 | 2 | - |
| 14 | 3 | 6 | 6 | 2 | 6 | 2 | - |
| 15 | 4 | 8 | 8 | 0 | 8 | 2 | - |
| 16 | 6 | 12 | 12 | 0 | 12 | 0 | - |
| 17 | 1 | 2 | 2 | 0 | 2 | 0 | - |
| 18 | 5 | 10 | 2 | 0 | 2 | 0 | areas 1-4 (both seeds): K2 at 5,000 |
| 19 | 14 | 28 | 28 | 11 | 28 | 12 | - |
| 20 | 5 | 10 | 10 | 7 | 10 | 7 | - |
| 22 | 3 | 6 | 6 | 0 | 6 | 4 | - |
| 23 | 4 | 8 | 6 | 0 | 6 | 0 | area 3 (both seeds): R1 at 5,600 |
| 24 | 3 | 6 | 4 | 0 | 4 | 0 | area 0 (both seeds): R2 + R3 at 5,000 (stage load, before input) |
| 25 | 4 | 8 | 8 | 0 | 8 | 0 | - |
| 26 | 17 | 34 | 33 | 17 | 33 | 17 | area 13 seed 1: R14 at 6,800; area 2 seed 2: R4-R13 (UBSan, run went on to the bound) |
| 28 | 2 | 4 | 4 | 0 | 4 | 1 | - |
| 29 | 6 | 12 | 12 | 6 | 12 | 6 | - |

### Distinct reports

| id | kind | top frames | file:line (HEAD) | first |
|---|---|---|---|---|
| R1 | ASan SEGV, read at 0x1 | st17 `func_80117B08` ← `func_80116D94` ← `Scene_step_transition` | src/ovl/st17/air_battle_timeline.c:1532 | stage 23 area 3, 5,600 |
| R2 | ASan SEGV, read at 0x2 | st18 `Stg_step_slot5_vertex_scripts` ← `func_801010FC` ← `Actor_step_pool_40` | src/ovl/st18/takeoff.c:389 | stage 24 area 0, 5,000 |
| R3 | UBSan load of null pointer (s16) | same as R2 | src/ovl/st18/takeoff.c:389 | stage 24 area 0, 5,000 |
| R4-R13 | UBSan load/store "with insufficient space for an object" (u32, s8, u8; 10 sites) | st1a `func_801024A8` ← `func_8010358C` ← `Scene_step_transition` | src/ovl/st1a/main_gate_scenes.c:1272-1287 | stage 26 area 2, seed 2 |
| R14 | ASan SEGV, read at the RAM image + 0x200000 | `Moji_draw_89_color` ← `Moji_run_windows` (the text command dispatch) ← `Game_run_frame_loop` | src/main/collide_moji_hud.c:5153 | stage 26 area 13, 6,800 |
| R15 | ASan SEGV, wild read | `RotMatrixYXZ` ← `Actor_pose_build_yxz` ← `Actor_step_pool_20` | src/pc/psyq/libgte.c:211 | stage 2 areas 2 and 3, 5,000 |
| R16 | UBSan member access within null `StgRec`, then ASan SEGV at 0x14 | `func_8001A050` ← st17 `func_80104900` ← `func_801036EC` | src/ovl/st17/part_motion_particles.c:777 | stage 23 area 3 on master (behind R1 here) |

### Per report

- **R1, R2/R3, R15: fixed on master.** All three are wild reads of the PC build that master's later tasks already fixed. That is why
  sansweep1, on master `1a73671ce`, never saw them. Master's sanitizer binary runs stage 2 area 2 and stage 24 area 0 to pass 5,600 with
  no report.
  - R15, stage 2: `Actor_pose_build_yxz` got the record's PS1 address as an `s32`. Master passes the record pointer (m7-pcplay3).
  - R2/R3, st18: a vertex-script cursor that is still 0 is read through. Master reads low RAM with `PS1_P_LOW` (m7-stagefix2).
  - R1, st17: the script addresses are 0 before their first set. Master uses `PS1_P_LOW` (m7-stagefix3).
  - Merging master brings all three. Nothing was changed here.
- **R16: fixed.**
  - **Seen on master only.** On master the stage 23 area 3 runs get past R1 and stop here: a UBSan "member access within null
    pointer of type `StgRec`", then an ASan SEGV at address 0x14.
  - **Cause.** st17 `func_80104900` makes two spawns and calls `func_8001A050(0xD0, &o->pos)` when either succeeded. `o` is the
    second spawn, which is NULL when the pool was full. The asm tests only the counter (`beqz s3`) and passes `s1 + 0x14`. So the
    PS1 queues sound 0xD0 with the 8 bytes at RAM 0x14 as its position, and the PC dereferences NULL + 0x14.
  - **Twins.** st0b `func_8010D6AC` and st05 `func_8011986C` (`o2`) have the same unchecked call, also only `beqz s2`.
  - **Fix.** `&PS1_LOW_IF_NULL(StgRec, o)->pos` at all three sites: the 11-10 NULL-guard macro, whose PS1 code is unchanged. All
    three functions still MATCH, and `make check` is byte-identical.
  - No Redux check: the asm decides it (no null test), and what the PS1 reads at 0x14 only places a sound.
- **R4-R13: fixed.**
  - **Cause.** st1a `func_801024A8` views the 0x10-byte cursor block at `D_80139700` as `StgScriptCur`, through
    `(StgScriptCur *)&D_80139700`, but `D_80139700` is declared as one `u8`. The memory is right: the overlay's data sits in the RAM
    image at its PS1 address. Each field past byte 0 is still an access outside the declared object, which is UB (UBSan object-size).
  - **Fix.** `PS1_P(StgScriptCur, PS1_A(&D_80139700))`, the form the st17 and st19 copies of this function already use. The function
    still MATCHES, and `make check` is byte-identical.
- **R14: left, proposed task.**
  - **What happens.** In stage 26 areas 12 and 13, the area's message data at `STAGE_MSG_DATA` (0x80153000) is all zero after the
    Continue. Area 0 has it.
  - A stage request opens a window on that data (`Player_step_request` → `func_80053A08` → `Moji_start_slot_message`), so the text is 0x80153000
    itself. The parser walks about 36 KB of RAM as text and meets byte 0xF3. The original's command table really maps 0xF3 to
    `Moji_draw_89_color`: `Moji_command_handlers[0xF3]` = 0x80054694 in the EXE's data.
  - That handler reads `draw[1]` with `draw` = 0x801FFFFF, which is RAM 0x200000. On the PS1 that is the RAM mirror, so it reads
    RAM 0. On the PC it is past the image.
  - **Proposed task, size S-M.** Continue the stage 26 area 13 card on Redux and read 0x80153000 at pass 5,600.
    - If it is zero there too, this is a card artifact like K1/K2: the forged save is in an area the game loads no message data for.
      The PC may still want the 2 MB KSEG0 mirror for such reads, a `ps1_to_host` design question (`docs/pc-port.md`).
    - If Redux has the data, a PC loader path misses the area's message file. That is a real bug to trace from the area load.
  - **Answer (m7-gpures2 item 0, 2026-11-11): a card artifact.** The w26a13, w26a12 and w26a0 cards were continued on Redux
    (black box, `-interpreter -softgpu`, the Continue presses above, the jev probe's RAM watch every 100 passes) and on the PC (gdb at
    pass 5,600):

    | card | Redux, 0x80153000 at pass 5,600 | PC, same pass |
    |---|---|---|
    | stage 26 area 13 | no message data: the words `8410 8410 ...`, unchanged from pass 10 | all zero |
    | stage 26 area 12 | the same as area 13 | all zero |
    | stage 26 area 0 (control) | the message table `01D2 01EA 0256 030B ...`, from pass 5,200 | the same table |

    Neither side loads message data for areas 12 and 13 from this card, so the empty data is a forged-card artifact like K1/K2.
    The bytes left there differ: Redux keeps `8410` words that are there from its first samples at pass 10, before the game writes
    anything. The one CPU store Redux logs there (write watch, passes 0-4,000) runs at pc 0x8004F858 before the game's first
    frame, when that RAM still holds the BIOS shell's code. So it is most likely boot residue of the real BIOS, which the PC's BIOS
    HLE does not reproduce (not proven). On Redux the parser therefore meets byte 0x84 at once and takes another path. The PC's
    path to `Moji_draw_89_color` cannot happen on the PS1 with this card.
  - **The 8 MB mirror (applied, m7-gpures2).** Independently of the card, `ps1_to_host` now maps the RAM mirrors through the first
    8 MB (`docs/pc-port/address-translation.md`, "Address translation"). The R14 read is `PS1_P(u8, slot->draw)[1]`, a host pointer stepped past
    the image, not an address translated at 0x80200000, so the mirror alone does not change R14 (by reading the code; the run was not repeated). Changing
    that game C to translate `slot->draw + 1` is left out: it is a MATCHING function, and the state cannot happen on the PS1 (above).
- **K1, K2.** As in the first sweep. This build reports K1 as `ps1_to_host: address 0x87654321` and K2 as `pc_ps1_fn: R4`.

### Before and after

The runs before are the sweep's. The runs after use a farm sanitizer build of the fix commits, with UBSan recovering. That build also
had master's R1 patch, applied temporarily so the stage 23 runs get past R1.

| run | before (HEAD `183c4ea0e`) | after (`d51f42e4c` + master's R1 patch) |
|---|---|---|
| stage 23 area 3, seeds 1 and 2 | R1 at 5,600 (on master: R16 at the same point) | bound 25,400, no report. Under gdb, seed 1 takes R16's NULL path 14 times by pass 8,000 (`ps1_to_host_low(0)` from `func_80104900`) |
| stage 26 area 2, seed 2 | R4-R13 (10 UBSan sites), bound | bound 25,400, no report |
| stage 26 area 13, seed 1 | R14 at 6,800 | R14 at 6,800 (left: proposed task) |

### How to reproduce

As above, plus `--press-file presses/<run>.txt --frames 25400 --jev-step 100`. The generator is described in "Method". The cards and
press scripts stay local or on the farm, and are never committed.

## Story cards (m7-sanstory1)

Task m7-sanstory1 r1 (lane swfix, 2026-11-11). The sanplay1 sweep started every stage from a forged **stage** card: chapter 0, no
story flags, no items, so most of the story state never ran. This sweep plays the same way from lane3's **story cards**: the four story
points m7-ahead1 used, each with the player placed at every area entry of its stage.

**Summary.** All 48 runs reach the frame bound. They give one new distinct report (two sites), a UBSan array bound in st1a, fixed here
byte-identically. No ASan report, no LeakSanitizer report, no hang, no assert, no `ps1_to_host` or `pc_ps1_fn` stop. The sanplay1
reports R4-R13 and R16, fixed earlier on this branch, did not come back. m7-ahead2's later story points were not available yet.

### Method

- **Cards.** lane3's `tools/pc/story_card.py` (lane3 `7d8a02cd6`, read-only scratch worktree, removed afterwards) applied to
  sanplay1's area cards: `--chapter N` only, no flags, as ahead1. The stage, area and point stay those of the area card
  (`docs/pc-stagecards.md`). The area-0 cards are byte-identical to ahead1's four verified cards.

  | story point | stage / chapter | areas | runs |
  |---|---|---|---|
  | Cardon | 14 / 3 | 0, 1, 2 | 6 |
  | Lake Jyun | 13 / 4 | 0, 1, 4 | 6 |
  | Clozer Sub-Gate | 10 / 6 | 0 | 2 |
  | Main Gate | 26 / 8 | 0-16 | 34 |

- **Program and input.** As sanplay1: the sanitizer `pc_game` of swfix `6c7e61a83`, built on the farm with UBSan recovering (scratch
  copy only), the six Continue presses, then sanplay1's seeded press generator for passes 5,400 to 25,399. Seeds `1000 * s + n`,
  s = 3, 4 (new seeds, not sanplay1's) and n = 1..24, the card's place in the list.
- **Where it ran.** One 8-core farm job, 48 runs in 6 min 57 s.

### Results

| story point | runs | bound | health 0 | sub-screen | stage changed | reports |
|---|---|---|---|---|---|---|
| Cardon | 6 | 6 | 4 | 6 | 4 (one door to stage 12; three only after health 0) | - |
| Lake Jyun | 6 | 6 | 0 | 6 | 3 (doors to stages 8 and 11) | - |
| Clozer Sub-Gate | 2 | 2 | 0 | 2 | 2 (to stage 17) | - |
| Main Gate | 34 | 34 | 17 | 34 | 18 (17 after health 0, one door to stage 18) | area 2, both seeds: S1 |

In Main Gate areas 10 to 16 the play stays in states 3 and 4 (no fight, no door) in both seeds.

### S1: UBSan index 11 out of bounds for `SVECTOR [11]` (fixed)

- **Where.** st1a `func_80123260` ← `func_80123154` ← `func_80017210`, `src/ovl/st1a/boss_and_shots.c` 3281 and 3282 (`6c7e61a83`): the
  x and z reads of `PS1_P(StgRec, part->fF0)->f180[part->f0D]`. Main Gate area 2 at chapter 8, both seeds; seed 3 between passes
  9,200 and 9,300, in a fight (health 16, lock-on fire). The chapter-0 card of the same area (sanplay1) never reached it.
- **Cause.** The function steps one part of a multi-part object. The part's index f0D picks an 8-byte vector of the owner's table at
  +0x180, and this owner kind has more parts than StgRec's `f180[11]` declares (the function's own comment has parts from 8 up). Part 11
  reads +0x1D8, inside the same owner record: the PS1 reads the same bytes, so this is a C bound only, not a behaviour difference.
- **Fix (`9a910db30`).** A view `StgPartOwner` (a 0x180-byte head and an open `SVECTOR vec[0]` table, the GNU form cc1 2.7.2
  accepts) for the three reads of the owner's table. MATCH, `make check` byte-identical. A `u32 + 0x180` form flipped one `addu`.
  StgRec's own `f180[11]` stays: per-kind record types are post-1.0 work.
- **After.** A farm sanitizer build of `9a910db30` (UBSan recovering) ran all 48 runs again in one job (7 min 3 s): all reach the
  bound with no report, and every run's state log (`--jev-log`, every 100 passes) is byte-identical to the run before the fix.

### How to reproduce

As sanplay1, with the story cards above and `--card1 <story card>`. The cards, press scripts and logs stay local or on the farm, and
are never committed.

## Route (m7-sanroute1)

Task m7-sanroute1 r1 (lane swfix, 2026-11-11). sanplay1 and sanstory1 played random presses from forged cards. This sweep follows the
real playthrough route instead (`docs/pc-playthrough.md`): New Game through the first ruin, Kattelox, the city, the sub-gate, City Hall,
Tron and Paprika, and Roll's card, with the scenes, talks, shop, doors and story flags the route sets. It adds the game's own save and
Continue, and death and GAME OVER, all under ASan+UBSan.

**Summary.** 152 runs, about 3.6 million passes. Every run reaches its end (the save moment or the frame bound). There are **no
sanitizer reports**: no ASan, no UBSan, no LeakSanitizer. There is no hang, no assert and no `ps1_to_host` or `pc_ps1_fn` stop.
Every route replay ends where lane6 recorded it (the same stage, position and health), so the route plays on this tree.
Nothing needed fixing. One open observation (O1, below) is about the title after GAME OVER. It is not a sanitizer finding.

### Method

- **Program.** The sanitizer `pc_game` of swfix `4b8f33fc3` (the master merge), built on the farm with UBSan recovering, as in sanplay1
  (`pc_farm_build.py --cpus 8`, job chts7c70, PASS, gcc 13.3; the recover flag was a temporary edit, reverted after the pack). Options
  as sanplay1: `MML_PC_MISSING=abort`, `--no-audio`, `--jev-log --jev-step 100`; UBSan `halt_on_error=0`.
- **Route files.** lane6's tip `33fb558e4` (read-only scratch worktree, removed afterwards), because master does not have the route past
  the city yet. There are 15 files, and each is a prefix of the next (area2 ⊂ barrier ⊂ area3 ⊂ kattelox ⊂ {citygate, stage12,
  stage4 ⊂ northgate ⊂ subgate ⊂ husband ⊂ uptown ⊂ cityhall ⊂ mayor}), except `flutter2`, which ends mayor's walk its own way.
  Master's `pc_play_savepoint.press` and `pc_play_savepoint_load.press` were used too.
- **Phase A, the route.** Each file was replayed from New Game, and at its documented end pass (the milestone) `--save-at pass:P 0`
  saved a card of the live state. There were also `pc_play_death.press` (to the title after GAME OVER, 7,000 passes) and the
  save-point card (`pc_play_citygate.press` saved at pass 26,560 by the support car, as m7-pcsave1). 16 runs in one 8-core job
  (ci72xqq0), 5 min 28 s.
- **Phase B, play from each milestone.** For each of the 14 milestone cards: the six Continue presses, then 5,000 passes of sanplay1's
  seeded random play (passes 5,400 to 10,399), seeds `1000*s + n` with s = 5, 6. Also:
  - The game's own save: `pc_play_savepoint.press` on the save-point card, writing file 2.
  - Two death runs: `pc_play_death.press`, then the flutter2 card in slot 1 and random play from pass 11,800.
  - lane3's m7-ahead2 cards (below), 20,000 passes each, as sanstory1.

  125 runs in one job (cifoq5gx, with phase C), 15 min 42 s.
- **Phase C, save and Continue.** `pc_play_savepoint_load.press`: Continue from file 2, then save file 3. Plus two runs with 5,000
  passes of random play after it (seeds 5021, 6021).
- **Phase D, death.** `pc_play_death.press` with four milestone cards in slot 1 (flutter2, mayor, husband, kattelox), then 15,000
  passes of random play from the title after GAME OVER, seeds s = 9, 10. 8 runs (cj7sru8e), 74 s.
- **ahead2 cards.** lane3's m7-ahead2 r1 report and cards existed, but the task was still open (no commits). Its forged cards in lane3's
  `build/pc/ahead/m7-ahead2-r1/` (cases v2 to v9) were used. Story points that sanstory1 already played (14/3, 13/4, 10/6, 26/8) were
  dropped, leaving one card per stage, area and chapter: 47 cards, two seeds each (s = 7, 8).

### Results

| part | runs | passes each | end reached | reports | what the play reached |
|---|---|---|---|---|---|
| A: route replays to each milestone | 14 | 4,350 - 90,850 | 14 saves | - | every end pose = lane6's (e.g. flutter2 (6274, -1, 20746) in stage 3, hp 56, pass 90,850) |
| A: death | 1 | 7,000 | bound | - | hp 0, GAME OVER (state 9), attract at 3,829, title at 6,453 |
| A: save-point card | 1 | 26,560 | save | - | stage 3 by the support car |
| B: milestones x 2 seeds | 28 | 10,400 | 28 bound | - | each Continue loads its own stage (0, 3, 4, 5, 6, 9, 12); 2 stage changes, 3 deaths (area3 x2, subgate s5) |
| B: save (file 2) | 1 | 12,500 | bound | - | SUPPORT screen (state 5), save |
| B: death, then play | 2 | 16,800 | bound | - | s5: Continue from the flutter2 card on the second title (stage 3 at pass 13,553), then play; s6: New Game |
| C: Continue file 2, save file 3 | 3 | 15,000 / 20,000 | bound | - | Continue, state 5, save; then play in stage 3 |
| D: death, then play | 8 | 21,500 | bound | - | each one: a New Game from the first title after GAME OVER, then play in stage 0 |
| B: ahead2 story points | 94 | 25,400 | 94 bound | - | below |

The cards after the saves are valid (`tools/pc/savesum_check.py`): the save-point card holds DASH00, after phase B DASH00-01, after
phase C DASH00-02, all sealed correctly (as in m7-pcsave1).

| ahead2 story point (stage / chapter) | areas | runs | bound | health 0 | sub-screen | stage changed |
|---|---|---|---|---|---|---|
| 11 / 5 | 2 | 4 | 4 | 2 | 4 | 2 |
| 11 / 6 | 8 | 16 | 16 | 0 | 16 | 0 |
| 12 / 3 | 4 | 8 | 8 | 2 | 8 | 2 |
| 17 / 6 | 1 | 2 | 2 | 0 | 2 | 0 |
| 19 / 7 | 14 | 28 | 28 | 9 | 28 | 9 |
| 20 / 6 | 5 | 10 | 10 | 8 | 10 | 7 |
| 26 / 9, 10, 11 | 10 | 20 | 20 | 4 | 20 | 4 |
| 29 / 9, 10 | 2 | 4 | 4 | 4 | 4 | 4 |
| 30 / 11 | 1 | 2 | 2 | 0 | 0 | 2 |

None of these runs stopped or reported. The forged-card artifacts K1 and K2 (stage 6 area 5, stage 18) are not in these card sets.

### O1: the first title after GAME OVER (answered by m7-gotitle1: the game's own behaviour, not a sanitizer finding)

After `pc_play_death.press`, the game goes from GAME OVER to the attract demo (pass 3,829) and then to the title (pass 6,453, stage 1
window 0x14). On this first title:
- START at pass 6,560, 6,895 (`cd:32+400`), 7,000 or 7,500 does not open the menu. Pictures 150 to 400 passes later still show
  "PRESS START BUTTON".
- A CROSS starts a New Game at once. The title goes to the attract demo about 1,500 passes after it appears. The boot title stays up
  for over 3,000 passes.
- On the second title, after one more attract cycle, the random presses of seed 5 reached Continue (START, DOWN 101 passes later,
  CROSS 23 after that). That run is the one death → GAME OVER → Continue in this sweep.

**Answer (m7-gotitle1, 2026-11-11): Redux does the same; the "first title" is the opening intro.** The title object (`Title_task_rec`,
kind byte +0, step +1) was traced on both sides after the same death from the same card. After GAME OVER the attract demo runs, then
the title task starts by itself and shows "PRESS START BUTTON" (kind 2) for 900 passes (PC 5,522 to 6,422), with `Game_stage` still 7
then 0. Then it times out to the opening intro ("In a world covered by endless...", stage 1 window 0x14), which is what the sweep called
the title at 6,453. START on the intro skips it back to the title task, which shows "PRESS START" again; a second START opens the
menu. CROSS does nothing on the intro (PC, one run); on the title it opens the menu like START (pad mask 0x4008), and a second CROSS
picks New Game, the first entry: that is the sweep's "CROSS starts a New Game". The boot does the same (the intro at pass 143; the boot recipes' first START skips it). Details, figures and the press recipe
that reaches Continue after GAME OVER: `docs/pc-playthrough.md`, "Continue after GAME OVER".

### How to reproduce

As sanplay1, with the press files above. The milestone cards come from `--save-at pass:P 0 --save-card NAME`. The save-point card
comes from the `--save-entry 1 --save-pos -3306,-1,1664,1024 --save-car 3,1` options of m7-pcsave1. The cards, press scripts and logs
stay local or on the farm, and are never committed.
