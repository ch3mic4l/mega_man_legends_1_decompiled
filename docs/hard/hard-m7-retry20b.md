# m7-retry20b: stage FUNCTIONALs of 600 B or less (st1e, st02, st10, st13)

Lane 5, task m7-retry20b r1, base `37029f7f9`. Figures are `tools/diff.py --nonmatching` differing lines / score against the
target; "shift only" means every line is a branch or `jal` address or a relocation spelling.

Gained 8 MATCHING: st1e `func_80101930` (plain store order), `func_80101CB8`, `func_80101600` + `func_80101844`, st02
`func_801028C8`, st10 `Stg_near_actor_init` (all `STG_SET_SCALEZ_COLOUR`), st13 `func_80100DDC`, `func_801012E8` (typed +0x4E0
tail, as their st1a copies).

## Retried and missed

| Unit | Function | Figures | Form tried | Why it stays |
|---|---|---|---|---|
| st1e/ending_scene | `func_8010227C`, `func_80102A88` | 6-7 lines (230), 112 / 116 B | macro + plain `f158`: all 24 orders of the four stores (`func_80102A88`) | MATCH only with `f158` written through a cast byte offset as well (refused, D14 family): the plain field store moves the constant build; no plain order reaches 116 B. Family st15 `func_80100FF0`, st18 `func_80101644` |
| st02/opening_flight_scene | `func_80102D54` | best 11 lines (270) | macro + plain `f158`: all 120 orders of the five independent stores | as above: the current form keeps `f158` through a byte offset (cast word store, refused) |
| st02/opening_flight_scene | `func_80100F88` | 8 lines (190), best order 6 (180) | all 720 orders of the first six independent stores | three `sw zero` cannot be scheduled before `sb zero,0xA` from any order tried; the mask/`-3` register question is open from earlier rows |
| st10/area_spawns_and_near_actors | `Stg_near_actor_init` st13 copy | not touched | n/a | `src/ovl/st13/objects_and_actors.c` is changed by branch `decomp`, so the copy was left; the macro form should port there |

## Measured, known blockers, no new form

| Unit | Function | Figures | Blocker |
|---|---|---|---|
| st13/stage_entry_and_ruins_foes | `func_8010405C` | 5 (225), 2 lines plain | one field through one `+0xCC` pointer read twice (D7, same field twice) |
| st13/stage_entry_and_ruins_foes | `func_8010103C`, `func_80103C20` | 1 (5), shift only | one-use raw pointer held across a call (D7) |
| st13/stage_entry_and_ruins_foes | `func_80102C7C` | MATCH (device) | field stored back to itself (D2) |
| st1e/ending_scene | `Stg_entry_setup` | MATCH (device) | F354 early pointer (refused 2026-11-03) |
| st02/opening_flight_scene | `func_80103704` | 2 (10) | third argument to a two-parameter callee (refused 2026-11-02) |
| st02/opening_flight_scene | `func_80100694` | 15 (625); 8 (140) with parked constant | constant parked in a register (D4) |
| st10/area_spawns_and_near_actors | `func_801054B8`, `func_80104D84`, `func_80101384` | 2 (10), 4 (20), MATCH (device) | the +0x15C store takes the macro, but the other word stores (sub-record, +0x350, +0x64, +0x44, +0x48, +0xA halfword) stay cast stores over typed fields (refused 2026-11-03 and 11-04) |
| st10/area_spawns_and_near_actors | `func_80103010` | 17 (85), shift only | early row pointer before `rand()` (D7). The MATCHING copies st06 `func_8010A020`, st0c `func_80103990`, st1a `func_8010A218`, st1b `func_801031BC` hold the same form: see the report's question |
| st13/actor4e0 | `func_80112638` | MATCH (device) | D7 early address; st00 copy `func_8010B4B0` is MATCHING with the same form, off limits here |
| st13/walker | `func_801119CC` | 6 (30) | cast stores through an offset view (20 sites) |

## Not retried in this pass

Earlier lanes' rows already cover these and no new lever applied: st1e `func_80100D84`; st02 `Stg_entry_setup`, `func_80100524`,
`func_80102ADC`, `func_8010348C`; st13 `func_80103B44`, `func_80100CA0`; st10 `func_80101F5C`; st10/npcs_and_shooters `func_801080E8`,
`func_80107940`, `func_801081EC`; st13/walker `func_80110E1C`; st10/walker_and_shots `Stg_intro_step`. No function needed
either open form (one-shot passed pointer, `STG_SET_HALF_PAIR`).
