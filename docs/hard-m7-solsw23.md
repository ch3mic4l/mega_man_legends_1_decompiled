# m7-solsw23 r1: bounded FUNCTIONAL to MATCHING retries

0 promoted / 3 fresh misses / 14 untried beyond measurement and history screening.
All 17 assigned functions were measured with `tools/diff.py FUNC --unit UNIT --nonmatching`.
All production source, FUNCTIONAL guards, fixtures, symbols and compiler settings remain unchanged.
Conversion work ended at 22:21 PST on 2026-11-03, before the 00:30 cutoff, after the fresh permitted leads below failed.
No permuter, farm job or local PC test ran.

## Measurement method

Base: `dd2602acd7127e8f5c5a43c43ede1c70d640f485`.
The loader file has an explicit **-G0** override in `config/compilers.yaml`; all assigned overlays use **-G0**.
Missing comparison objects were generated with `make expected`. The sandbox compiler failure
(`MASPSX: Warning, no input from stdin`, then `FileNotFoundError: '-G0'`) supplied no scores.
Successful compiler measurements and `make check` ran outside the sandbox, in this worktree.

Fresh probes used the repository's `gprobe.compile_c` and `diff.diff_function` with the original unit's
configured compiler settings and current linked ELF. Scratch sources and objects lived under `/tmp/m7-solsw23`.
Each was measured both with the whole file NON_MATCHING and with only the selected function made plain C.
These modes are reported separately: smaller plain-mode relocation figures are not source-form improvements.
No scratch assembly or game bytes are committed.

## Fresh forms

### main `func_8001A6DC`

The interpolation's signed divide by 128 was written as an explicit negative-value correction:
`if (d < 0) d += 127; return a + (d >> 7);`.
A second form returned the corrected shift directly from the negative arm, leaving the other return after it.
Both preserve rounding toward zero; neither adds a scheduling barrier or extends an argument's lifetime.
Both measure **11 lines / score 549 / 96 versus 104 B** in whole-file NON_MATCHING mode,
identical to baseline; selected-function plain mode is **9 / 539 / 96 versus 104 B**, also baseline.
The original saved-index/first-result allocation remains unresolved. The empty-do hit in farmperm3/swfix21
remains refused by the 11-03 empty-block ruling. No new source retained. About 2 focused minutes including history.

### st0c `func_80101E90`

The real typed effect tail already serves distinct fields, satisfying the 10-26 subrecord rule.
Two new ways to publish its adjusted shadow position were measured, without the earlier empty-block or
one-use-pointer devices:

| Form | Whole-file NON_MATCHING and selected plain result | Bytes C / target |
| --- | --- | --- |
| Baseline aggregate copy then y adjustment | 7 lines / score 285 | 640 / 644 |
| Snapshot `StgPos shadow = actor->pos`, adjust local y, then publish the aggregate | 26 / 1203 | 672 / 644 |
| Assign the four real x/y/z/w fields, adjusting y directly from the actor | 17 / 1870 | 636 / 644 |

The local snapshot is initialized and fully consumed; it is not frame padding or a partial/unset vector.
Neither form matches. The baseline call-argument scheduling after the shadow store remains unresolved.
Prior aggregate/`-=`/memcpy attempts in stagerule1 and solsw11 were not repeated.
No source retained. About 2 focused minutes including history.

### main `func_80019210`

The initializer's inner loop was written as a typed `POLY_G4 *` cursor over the two real elements of one
buffer row, retaining its two-iteration counter. This tests the 11-01 typed-array-cursor ruling; the asm advances
the inner primitive address. The redundant band alias was removed, and the final countdown became a plain
subtract-one, removing the existing dead `(disp_buf = 1)` assignment as well.

The combined natural form gives **64 lines / score 1295 / 696 versus 692 B** in whole-file NON_MATCHING mode;
selected-function plain mode is **59 / 1260 / 696 versus 692 B**. Baseline is respectively **36 / 205 / 692 B**
and **15 / 90 / 692 B**. It does not improve the display-pointer/ring-offset allocation.
No source retained. Earlier declaration/read reorders and row-pointer attempts in mainninth2/retry3a were not repeated.
About 2 focused minutes including history.

## Measured inventory and history decisions

"Untried" means no fresh source form was compiled in this attempt; measurement and history screening were completed.
The previously untried-by-Sol group was examined before the three retry entries at the end of the pool.
Times for inventory-only entries were less than one focused minute each, with shared measurement work.

| Function | NON_MATCHING lines / score | C / target B | Outcome and prior evidence |
| --- | --- | --- | --- |
| main `func_800177CC` | 2 / 105 | 24 / 20 | Untried: inclusive postincrement comparison needs an extra pointer copy. hard.md, swfix16, mainretry3 and farmperm3 already cover direct, goto, recursive and one-past forms. |
| main `func_800177E0` | 4 / 115 | 28 / 24 | Untried: same pointer-copy residual; unset-pointer and changed-program hits remain refused. hard.md, mainretry3, mainrule1. |
| main `func_8001782C` | 7 / 65 | 52 / 52 | Untried: register-only residual; simpler complement and redundant algebra forms already logged in mainretry3, swfix21/22. No new mask ruling removes the redundant algebra. |
| st0c `func_801028DC` | 3 / 15 | 388 / 388 | Untried: one-use +0xCC address across calls. Three displayed differences include relocation drift, not an eligible match. stagefam3, stagerule1, solsw11. |
| st0c `func_80101E90` | 7 / 285 | 640 / 644 | Fresh miss above; typed-tail rule does not resolve shadow/call scheduling. |
| main `func_8001A6DC` | 11 / 549 | 96 / 104 | Fresh miss above; no empty do-while boundary introduced. |
| main `func_8001AA8C` | 13 / 455 | 460 / 460 | Untried: the sound-state address held across SsSeqPlay serves one store. maintenth1, mainretry3 and solsw8; the 11-03 loads-only exception does not cover an address. |
| main `func_800176A4` | 18 / 930 | 80 / 56 | Untried: whole-block load/store order and loop copies; explicit, aggregate and postincrement forms exhausted in mainretry2, mainretry3 and farmperm4. Partial overlap must remain correct. |
| main `func_800176DC` | 28 / 1150 | 116 / 88 | Untried: same eight-word scheduling issue. mainretry3 already measured named blocks and aggregate snapshots; no repeat. |
| main `func_8001A968` | 35 / 1135 | 288 / 292 | Untried: voice/count loop allocation; typed-command, loop rotation and narrowing forms logged in swfix20, mainsecond4 and mainretry3. |
| main `func_80019210` | 36 / 205 | 692 / 692 | Fresh miss above; no parked constant, tail assignment or row-address device retained. |
| main `func_80017734` | 38 / 4320 | 120 / 152 | Untried: original inlined eight-word loop and hand-assembly frame; mainretry2/mainold1 already cover the straightforward forms. |
| main `func_80019DE0` | 39 / 955 | 436 / 436 | Untried: volume/clear scheduling and slot-loop setup. retry3a/solsw8 already tried the named volume and combined empty-slot constants. |
| main `func_80018BB8` | 170 / 2455 | 1620 / 1624 | Untried: large ring-draw register/scheduling residual; lane6, lane4i, mainbig5 and d1lane1. No compiler-setting change authorized. |
| st06 `func_8010DD70` | MATCH / 0 | 280 / 280 | Untried retry: overlapping word/halfword stores remain explicitly refused. stagefam6, stageasm47, solsw22. Independent-store ruling applies to distinct fields. |
| st06 `func_8010E234` | MATCH / 0 | 280 / 280 | Untried retry: same refused overlap form and history. |
| st0d `func_801042D0` | 22 / 548 | 364 / 372 | Untried retry: allocator argument/call setup; families3, famport3/4, stagefam3, solsw20. Do not change the real three-argument allocator ABI. |

## Exact-copy families and boundaries

`tools/families.py --json` confirms these assigned overlay families. No promotion was available to port:

- 644 B: assigned st0c `func_80101E90`; outside the pool: st05 `func_8010A9EC`, st06 `Stg_actor_shadow_step`, st0a `Stg_actor_shadow_step`, st10 `Stg_actor_shadow_step`, st11 `func_801007CC`.
- 388 B: assigned st0c `func_801028DC`; outside: st05 `func_8010B438`, st06 `func_80108F6C`, st0a `func_801029CC`, st10 `func_80101F5C`, st11 `func_80101218`.
- 280 B: assigned st06 `func_8010DD70` and `func_8010E234`; outside: st06 `func_8010C0F4` and `func_80112F34`.
- 372 B: assigned st0d `func_801042D0`; outside: st0b `func_80111E90`.

The family lookup was checked by unit and function together; same-address names in other overlays are not pool members.
No foreign source or protected function was changed. No fixture was retired. With no promotion, no naming row or [sym] commit is needed.
No new ruling question remains: the measured fresh forms miss, and the retained blockers already have explicit rulings.
