# m7-retry8c: lane 3 second FUNCTIONAL retries in st14 and st05 under the 11-01..11-03 rulings

Lane 3, task m7-retry8c r1, base `ea8f106aa`. The pool is the FUNCTIONALs in st14 `interactive_and_patrol_actors.c` and the four in st05
`leashed_route_actors.c`, closest first. Each function was checked against its logged device to see whether a ruling from
2026-11-01..03 (or an older ruling not yet applied to it) now allows the form. Forms already refused in `docs/hard*.md` were not
re-tried. Families come from `tools/families.py`; none of the pool's family copies were changed (see the table at the end).
Scores are `tools/diff.py --nonmatching` scores.

## Now MATCHING

| Function | Ruling | Note |
| --- | --- | --- |
| st05 `func_80116A2C` | 10-26 typed sub-record view (four distinct field uses: `flags`, `f4`, `pos`, `fA`) | The +0x348 tail is typed as a local `StgSupport348` (PS1-layout, 0x14 bytes). The overlapping `*(u32 *)&rec->f15C` word plus `rec->f15E` halfword store is the form `stgrec.h` documents for f15C and has MATCHING precedents (st1a `func_8010CA38`, `func_801131DC`, `func_80119320`, `Stg_near_actor_init`; st19 `group_actors.c`). The PS1-layout word/halfword clears at +0x44/+0x48/+0x0A follow st1a `foe_combat.c`. The view and the f15C word are based on the record (`(u8 *)rec + OFF`, PS1-layout) for extentlint. `PS1_ORDER()` before the position copy is a PC-only barrier (no PS1 effect). Functest kept (15700 checks PASS). |

Earlier logs called this function a device (`hard-m7-functd7.md`, `hard-m7-devsweep2.md`, `hard-m7-stageasm49.md`,
`hard-m7-stagesingle1.md`, `hard-ptrorder.md`, master's `hard-m7-retry4a.md`): those versions held a raw `u8 *` tail pointer used
for one field. The typed view uses it for four distinct fields, which the 10-26 ruling allows.

`StgSupport348` has the same layout as master's `StgEffectStepTail` (not on this branch's base): at the merge, replace the local
type with it. Master also renamed things in `leashed_route_actors.c`, so a conflict in this file is expected there.

## Unchanged FUNCTIONAL

| Function | Score | Why unchanged |
| --- | --- | --- |
| st14 `func_8010BCD8` | 5 | D7: `s1 = r + 0x348` held only for the same +0x35C field (counts as one use, retry5a). No newer ruling covers it. |
| st14 `func_8010B840` | 30 | The typed `StgChase348` form (address of `chase` passed to a `void *` helper + the `hit` store) is still the open retry5a question; not committed. |
| st14 `func_8010C39C` | 185 | The target keeps `lbu state` after `sh f4E`; only the refused do{}while(0) reload boundary (11-03) reproduces it. |
| st05 `func_80115430`, `func_801157E4` | 958 | An 8-byte frame gap (0x30 vs 0x28) with no sibling covering it (11-01/11-02: refused), plus store/register drift. |
| st14 `func_801087E0`, `Stg_actor_variant_init`, `func_8010A02C`, `Stg_actor_reaction_begin` | — | Their logged D7 / carry-temp forms are refused (10-26 single-use pointer, 11-02 carry temp across a store); no 11-01..03 ruling covers them. |
| st14 `Stg_actor_init` | 1705 | Not tried in depth: far from a match, and the pool time went to the closer functions. |
| st05 `func_80113E6C` | 2430 | Not tried in depth, for the same reason. |

st14 `func_8010AF40` is still `#ifdef NON_MATCHING` on this base but is already MATCHING on master (stagerule1), so it was not
redone.

## Families (`tools/families.py`)

| Pool function | Copies (not changed) |
| --- | --- |
| st14 `func_801087E0` | st00 `func_80107060`, st09 `func_8010A68C`, st0e `func_801019DC`, st13 `func_8010C0DC`, st1a `func_8010D124`, st1d `func_80113788` |
| st14 `Stg_actor_reaction_begin` | st09, st0e, st13, st1d (and st1d `_alt`) |
| st14 `Stg_actor_variant_init` | st09, st0e, st13, st1d |
| st14 `func_8010A02C` | st09 `func_8010BED8`, st0e `func_80103710`, st1d `func_8010965C` / `func_8010E278` |
| st14 `func_8010B840` | st09 `func_8010D6EC`, st1a `func_8010D914` |
| st14 `Stg_actor_init` | st09, st1a |
| st14 `func_8010BCD8` | st09 `func_8010DB84`, st1a `func_8010DDAC` |
| st14 `func_8010C39C` | st09 `func_8010E248`, st1a `func_8010E470` |
| st05 `func_80116A2C`, `func_80113E6C` | none |

## Questions

1. st14 `func_8010B840` (retry5a question, still open): does a typed `StgChase348 *tail` whose `chase` array address goes to the
   `void *` helper `func_8003648C`, plus the distinct `tail->hit` store, count as two field uses under the 10-26 ruling? If yes,
   the function and its st09/st1a copies can be retried.
