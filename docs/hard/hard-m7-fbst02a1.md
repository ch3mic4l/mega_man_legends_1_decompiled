# m7-fbst02a1: st02 F134 / F136 / F137, the fburn no-ruling levers

Task m7-fbst02a1 r1 (lane6, BASE `4500ad92eb`, 2026-12-08). Three st02 FUNCTIONAL rows and the untried levers of the fburn prep
note. Every figure is `tools/diff.py FUNC --unit st02/opening_flight_scene --nonmatching --by-name` in an MJS job at BASE (the job writes each
variant into its own clone's `src/ovl/st02/opening_flight_scene.c`, compiles and compares, then restores the file; nothing in git changes).
Before each lever the logged forms were checked: `docs/hard/hard-m7-fablepass10.md:19` (F134: one step local, phase placements,
volatile view, plain global), `hard-m7-opuspass4-variants.md:193-320` (F136/F137: counter pointer local, 12 lines then),
`hard-m7-fnlstage3-variants.md:270`, `hard-m7-fnlstage6-variants.md:3152`, `hard-m7-nearretry3.md:15`, `hard-m7-ovlretry1.md:129`,
`hard-m7-ovlretry2.md:53`, `hard-m7-stgpromo1/3/4.md`, `hard-m7-permsweep4.md:15-17,127-131`. None logs two step locals, the accum
store after the colour, a record view of `D_800BBA90`, a pre-increment of the counter or a cursor pointer for the backstep.

Trial jobs (MJS, rev `4500ad92eb`): `261208-104946-5675b6` (trial 1: verdict parse error in the harness, no figures, rerun as
trial 2), `261208-110326-828fee` (trial 2: F134 matrix, F136/F137 L3), `261208-110457-327c22` (trial 3: F136/F137 L3 x pointer
forms), `261208-111736-922efd` (trial 4: F136 tweaks of the best form), `261208-111901-6dcd31` (trial 5: F134 L3).

## F134 `Stg_scene_phase_step` (360 B, committed body 10 lines, score 650)

| Lever | Forms | Result |
|---|---|---|
| L2 + L4: accum store early / after the colour / last; colour read back, `u8 color`, `s32 color`; `u32 phase` or `s32 phase` with `(u32)phase >> 16` | 18 with the display pointer local | 10 lines (650) every one: no change |
| same, display word as a plain global | 18 | 26 (790) |
| L1: both steps as initialized block locals, display step first or phase step first, `s32` or `u32`, with the display pointer local, x the 18 tails above | 72 | 24 (1175, 352 B) or 26 (1205, 352 B) |
| L1 without the display pointer local (the note's variant) | 72 | 28 (1380, 352 B) |
| L3: a file-local `StgDispRec` (0x38 bytes, `s32 f08`) view over `D_800BBA90`: record pointer and `disp[0]/disp[1].f08` | 1 | 30 (815) |
| L3: `&((StgDispRec *)&D_800BBA90)->f08` as the display pointer, `[1].f08` for the second | 1 | 16 (680) |
| L3: display pointer and `display_y[14]` (one stride on) | 1 | 14 (670) |
| L3: record pointer, `disp++` between the two | 1 | 30 (815) |
| L3: record pointer, display pointer `&disp->f08`, `disp[1].f08` | 1 | 30 (815) |

The step locals move the two constants, but the phase word's load still comes after the second display word's load: the
committed form's one difference (the accum load two slots late) stays and the locals add the 352 B shape fablepass10 logged.
**F134 stays FUNCTIONAL, body unchanged** (no form under 10 lines). The record view also needs a fake view over three s8 externs
([M1]), so it could not have landed as MATCHING anyway.

## F136 `Stg_step_sequences_ab` / F137 `Stg_step_sequences_cd` (360 B; committed body at BASE 39 lines, 3658, 356 B)

The brief's figure was 46 lines; at BASE the comparison gives 39 for both twins (trial 2, `F136_base`, `F137_base`).

| Lever | Forms (each on both twins, `s16` and `s32` duration) | Result |
|---|---|---|
| L3: `++` on the counter, counter global `s16`: statement form `count = ++tick` and inline form `if (++tick == (entry = ...)->ticks)` | 4 | 39 (3658): no change |
| L3 with the `u16` counter and a `(s16)` cast | 4 | 39 (3658) |
| L3 with the counter's address in a local (`u16 *counter` / `s16 *counter`), all three accesses through it | 6 | 21 (1888) |
| the committed statements with the counter pointer (opuspass4's form, then 12 lines on a different body) | 2 | 21 (1888) |
| any of the above plus the backstep through `volatile u32 *cursor_p = &cursor; *cursor_p += duration * 4` | 18 | **21 (758)** with the counter pointer, 39 (2528) without |
| best form, cursor pointer set before the duration read or between read and test | 12 | 24 (1630, 352 B) |
| best form, duration read through `entry` | 4 | 24 (1065, 360 B) |
| best form, `*cursor_p = *cursor_p + ...`, `<< 2`, declaration orders | 8 | 21 (758) |

What is left in the best form: the duration lands in `v1`, not `a0` (the target moves `rec` to `s0` first), so the shift is not
taken into the branch's delay slot and the backstep's registers differ; the prologue's two stores swap. **Committed as FUNCTIONAL,
39 -> 21 lines, both twins** (`d131bcba7b`); functests unchanged. Not MATCHING: 356 B.

Linked comparison at `d131bcba7b` (MJS `261208-112243-4dbc92`, `tools/diff.py FUNC --unit st02/opening_flight_scene --nonmatching`): F136 36
lines (853), F137 30 lines (813), against 46 for both at BASE (the brief's figure; the permuter preparation at `5f245e705b` gives F137
46 linked too). The by-name figures above are 21 for both. Functests `st02_Stg_step_sequences_ab` (5027 checks) and `_cd` (4664
checks) PASS at `d131bcba7b` (MJS `261208-112952-f3453e`); `make check` green there (`261208-112200-95260c`).

## Permuter (L4)

| Function | Start | Preparation | Search (28 min, 8 cores) | Best | Taken |
|---|---|---|---|---:|---|
| F137 | committed BASE form (`5f245e705b`), start score 4182 | `261208-105052-805380` | `261208-110618-db8a21` | 1950 | no: far above the new form's 762 |
| F136 | the committed best form (`bbd0463c73` = `d131bcba7b`'s code), start score 762 | `261208-113035-c72d50` | `261208-113419-6b5fa2` | 130 | no: devices (below) |

F137's preparation now succeeds: `StgSeqEnt` sits above both guards, so the permsweep4 start-file failure
(`hard-m7-permsweep4.md:131`) is gone. F136's 130 is built on a plain (not volatile) pointer to the volatile cursor for the backstep
(the refused direction of fablepass10fix1), a parked constant (`count = 1; count = *counter + count`) and a one-use `&rec->f88`
pointer ([P13], [M1]); not taken. Its plain pieces were measured on both twins (trial 6, MJS `261208-120337-d7446e` at
`bbd0463c73`): `count` as `u32` or `s32` 21 (758, no change); the comparison reversed (`entry->ticks == (s16)count`) 23 (778) with
any count type. The second-best output (240) uses the cursor's own `+=` for the second backstep with a temp for the duration: no plain
piece left that the trials above did not cover.

## Result

- F134: stays FUNCTIONAL, unchanged (10 lines; every lever 10 or worse).
- F136, F137: FUNCTIONAL, 46 -> 36 and 46 -> 30 linked lines (39 -> 21 by name), committed `d131bcba7b`; 356 B, not MATCHING.
- Left: the note's F136 lever 1 (cursor declared plain, volatile views in the setters) needs a user ruling (not in scope here).
