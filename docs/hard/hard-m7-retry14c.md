# hard.md continued: m7-retry14c

## m7-retry14c r1 (decomp, 2026-11-04): FUNCTIONAL retries in st1d, st13, st09, st06 under the 11-01..11-04 rulings

Pool: st1d `enemy_shots.c` `Stg_actor_reaction_begin_alt`; st13 `text.c` `func_80103C20`, `func_8010103C`;
st09 `tile_triggers_and_shootables.c` `func_80118DC0`; st09 `leapers.c` `func_801161E0`, `func_8011661C`, `func_80116104`;
the 244 B family last (st13 `func_80102C7C`, st09 `func_80113878`, st06 `func_8011DEA8`). Free files only.
Figures are `tools/diff.py --nonmatching` on a fresh ELF and fresh `expected/` (merge `cf9cbcda5`). The 1-6
"differing lines" of `func_80103C20`, `func_8010103C` and `func_80118DC0` are `j` targets and `%hi` relocations
shifted with the function's start address in the NON_MATCHING object; the instructions themselves are byte-identical.
No function was made MATCHING: each matches only with a device that a ruling refuses, and none of the 11-01..11-04
rulings opens a form that avoids it.

| Function | File | Figures | Why it stays | Next |
|---|---|---|---|---|
| `Stg_actor_reaction_begin_alt` | st1d/enemy_shots | MATCH (device form) | the `actor + 0x348` pointer is set in `s2` in the prologue, held across both `func_800322A8` calls and used once (`sb 0x3F(s2)`, i.e. f387; the f380 stores go through `s0`). The `actor + 0x64` tint pointer (`s1`, three bytes) would pass the 11-03 sub-object ruling, but the 0x348 one does not: D7, refused (10-26 d7conv1, 11-02 "same field twice = still D7"); no second distinct field of the 0x348 sub-record is reached through it, so the 10-26 typed-sub-record ruling does not apply; the heading/hold reroute was refused earlier (`hard-m7-solsw16.md`, `hard-m7-solsw42.md`, `hard-m7-stagerule1.md`) | none |
| `func_80103C20` | st13/stage_entry_and_ruins_foes | MATCH (device form; `j` target shift only) | `rec + 0xCC` is set in `s1` in the first call's delay slot and used once (`+0x20` = 0xEC, `\|= 2`); the `\|= 1` and `\|= 4` updates of the same word 0xEC go through `s0`, so the pointer names no sub-object with two distinct fields: D7 (`hard-m7-retry12a.md`) | none |
| `func_8010103C` | st13/stage_entry_and_ruins_foes | MATCH (device form; `j` target shift only) | same shape: `rec + 0x4E0` in `s1`, used once at `+0x14` = 0x4F4 while the other 0x4F4 accesses go through `s0`: D7 (`hard-m7-retry12a.md`) | none |
| `func_80118DC0` | st09/tile_triggers_and_shootables | MATCH (device form; 4 `j` targets + 2 `%hi` relocations shifted) | `rec + 0x2C` in `s1` from the prologue, read once (`lhu 0x2(s1)`, bit 0, into `func_80047228`); the `&= 0xFFF7` of 0x2C goes through `s0`; the typed `Stg09Flags2C` pair was refused in solsw12 review r1: D7 | none |
| `func_801161E0` | st09/leapers | MATCH (device form) | logged D7 `rec + 0xCC` pointer local (one field); no new ruling covers it | none |
| `func_8011661C` | st09/leapers | MATCH (device form) | logged D7 `rec + 0xCC` pointer read at `+0xA` (0xD6) once; the plain form's permuter best was 10 (earlier lane); the st13 twin `func_8010405C` is FUNCTIONAL for the same pointer | none |
| `func_80116104` | st09/leapers | MATCH (device form) | logged D7 `rec + 0xCC` pointer local (one field) | none |
| `func_80102C7C` | st13/stage_entry_and_ruins_foes | MATCH (device form) | the target reads `pos.y`/`pos.z` (`lhu 0x16/0x18`) between the fix-word updates and writes them back unchanged (`sh 0x16/0x18`), and `pos.x` likewise (`lhu 0x14`, `sh 0x14` in the `jr` delay slot): only position self-stores give that load/store shape. D2, refused (`hard-m7-devsweep1.md`, `hard-m7-retry12a.md`); the plain form is 38 lines, 220 / 244 B (`hard-m7-stagefam4.md`) and the family permuter run is logged in devsweep1 | report question (any honest spelling of a position write-back?) |
| `func_80113878` | st09/slam_and_throwables | MATCH (device form) | same asm as `func_80102C7C`: D2 | as above |
| `func_8011DEA8` | st06/flyers_and_routes | MATCH (device form) | same asm as `func_80102C7C`: D2 | as above |

Family copies not touched (busy files, listed only): st00 `func_80110070`, st05 `func_80122764`, st0b `func_80111558`,
st14 `func_801107AC`; also st0a `func_80112638` and shl_05 `func_800D935C` (both FUNCTIONAL, plain form 38 lines).
