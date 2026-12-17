# m7-functd7: overlay FUNCTIONALs retried under the D7 ruling (2026-10-27)

Ruling: a named typed sub-record pointer reaching 2+ distinct fields is MATCHING; a one-field or one-use pointer stays the device.
Result of r1: 2 MATCHING (`func_801028BC` st0e, `func_8010B084` st09, via `StgBytes64`), the rest below stay FUNCTIONAL.

| Function(s) | Unit | Figure | Why it stays |
|---|---|---|---|
| `func_8010A9CC` (st1d), `func_8010B39C`, `func_8010EC98`, `func_8010F5DC` (st09), `func_80104A80` (st0e), `func_8010D248` (st09) | blk64 family | typed `bytes64` view plus inlined single-use `blk348`/`sub[0x3F]` pointer: 168 vs 180 B, 8 differing lines (`func_80104A80`: 156 vs 180 B, permuter score 669) | the second pointer is a one-use device; `StgBytes64` alone does not remove it |
| `func_8010405C` (st13), `func_80106898`, `func_8011661C` | st13, others | pointer inlined: 2 differing lines each; permuter 30 min, no score 0 | one field (+0xD6) through one use: still the device (2026-10-27 ruling) |
| st09 `func_8010BED8` group (6) | st09 | inlined: 264 vs 268 B, 4 differing lines | single-use pointer |
| `func_80106278` | st0e | inlined: 716 vs 728 B | single-use pointer |
| `func_80116A2C` | | overlapping stores plus a `PS1_ORDER` barrier | store-order device, not a pointer shape |
| `func_80106254` | | early-read device | not a pointer shape |
| `func_8010A9EC` | | permuter already run (score 280) | register-allocation figure |
| about 30 others | various | m7-d7conv1 "single use, stays FUNCTIONAL", D10 store order, D5/D8, rodata-link | rows in `docs/hard/hard-m7-devsweep2.md` / `docs/hard/hard-m7-farmhits23.md` stand |

Hit rate: 2 of about 40 tries; stopped early (brief: stop when the rate is near zero).

## r2 (2026-10-27): main list, then the overlay list from where r1 stopped

Result of r2: 3 MATCHING (`func_8001F3C8`, `func_80022FD4` main; `func_8011925C` st1a via a typed `StgFoeFlags` sub-record, 2 fields), the rest below stay FUNCTIONAL.
`StgFoeFlags` is a `union {u32 w; u16 h;}` flags view plus `f18`: it reaches 3 distinct accesses, but the union is the one point a reviewer may object to.

Main list (21 entries; 2 MATCHING, 19 skipped). Figures are bytes of C vs original unless stated.

| Function | Figure | Why it stays |
|---|---|---|
| `func_8002D4B8` | | `[]` extern count: `lui` address form, not a pointer shape |
| `Stage_choice_set` | | negated-index operand order |
| `func_8005D8C4` | | branch layout, needs an empty `do {} while (0)` |
| `func_80031734` | | `Pool_classE0_in_use` `lui` vs `$gp`, pool base register: D1 `-G` wall |
| `func_8001B33C` | | prologue store scheduling |
| `func_80037440` | | `Actor_effect_counts_by_class` is used both as `$gp` words and as a byte array |
| `Moji_cmd_D9_choice_answer` | | parked flag-word locals |
| `func_80031F84` | | never-assigned local read (UB) |
| `Moji_cmd_A5_aim_camera` | | stack-residue word and casts |
| `func_8004B414` | 18 lines best, permuter 200 | volatile first-read device |
| `func_8005CCF4` | 73 lines, 504 vs 520 B | register allocation, frame 0x38 vs 0x30 |
| `Map_cells_around_point` | 48 lines, 488 vs 480 B, score 3082-3092 | `s32` retype made no difference |
| `func_80061C50` | 96 lines, 412 vs 444 B, score 5235 | |
| `StgFx_refill_spray_entries` | 23 lines, 524 vs 528 B, score 1180 | D1 `-G` boundary |
| `func_800640F0` | 81 lines, 564 vs 540 B, score 3495 | its source comment is stale (says 6 lines) |
| `func_8001DA8C` | 50 lines, 584 vs 580 B | cc1 cross-jumps the call tails |
| `func_8002EA50` | 92 lines, 964 vs 1088 B, score 5700 | |
| `func_8002F420` | | `[]` externs `lui` form plus a cc1 CSE gap |
| `func_8005E144` | 141 lines | register choice only |

Overlay entries (all one use or one field of the early pointer; the asm confirms the pointer is formed early in a saved register and read once):

| Function(s) | Unit | Figure | Why it stays |
|---|---|---|---|
| `Stg_turn_toward_player` | st09 | `rec->sub.flags` direct: 192 vs 204 B, score 369 | single use |
| `func_8010E94C` | st09 | direct: 220 vs 232 B, score 374 | single use |
| `func_8010F7BC` | st14 | `rec+0x4E0`, one use (+0x94) | single use |
| `func_80105C0C` (st11), `func_801072D0` (st0c), `func_8010A350` (st0a), `func_80106FF4` (st10) | | `rec+0x2E8`, one use (+0x46) | single use |
| `func_8010B6D0` (st0e), `func_80106380` (st0e) | | `&rec->f2C` one use; `rec+0xCC` one use (+8) | single use |
| `row` family: `func_8010885C` st03, `func_80102E34` st04, `func_8010E0D8` st05, `func_8010386C` st08, `func_801056F0` st0a, `func_80107F78` st0b, `func_801060A4` st0d, `func_80101C4C` st0f, `func_80103010` st10, `func_801022CC` st11, `func_801027E0` st12, `func_80109BEC` st13, `func_80101B4C` st19, `func_801010C0` st1c | | `StgSubTail *t = rec+0x348` taken before `rand()`, used once (`t->f8`); f35E/f364 go through `$s0` | single use |
| `func_8010E8A0` (st0a), `func_80101A84` (st13), `func_80103858`, `func_80104364` (st0b), `func_8010787C` (st17), `func_8010D124` (st1a) | | pointer passed once, one field, or `*p` read-modify-write of one field | single use / one field |
| `func_8010D6EC` (st09), `func_8010F4A0` (st13), `func_8010EB74` (st1a) | | `sub` used once (passed to a call, or `flags` test) | single use |

Hit rate r2: 3 of about 55 tries (main 2 of 21, overlay 1 of about 35); stopped at the cap (about 25 tries in a row with no match since `func_8011925C`).

The former st06 `func_80114DC4` blocker is resolved with multiple typed saved-record field accesses; see `docs/hard/hard-m7-stageasm39.md`.
