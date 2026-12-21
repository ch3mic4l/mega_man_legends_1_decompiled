# m7-solsw33 r1: bounded FUNCTIONAL to MATCHING retries

Base: `dd2602acd`. Pool: 17 functions. Result: 0 promoted, 2 fresh retries
without an authorized promotion, 15 screened but not retried. Every production
source and existing fixture is restored exactly to the base. No compiler change,
permuter, farm job, or local PC function-test suite was used.

Main pool files use the configured `-G32`; the overlays use `-G0`. Baselines use
`tools/diff.py FUNC --nonmatching`, with `--unit` for duplicate names. Edited-source
probes use `--by-name`; the origin-copy candidate also passes full `make check`.
The sandboxed 32-bit compiler emitted no assembly, causing MASPSX's misleading
`FileNotFoundError: '-G0'` / `'-G32'`; compiler measurements and builds were rerun
outside the sandbox. `make expected` supplied the initially absent expected objects.

## st00 func_80105DEC: first priority, unchanged pending question

Earlier records: `hard-m7-devsweep2.md`, `hard-m7-devsweep3.md`,
`hard-m7-userpath58.md`, `hard-m7-userpath59.md`, `hard-m7-stagefam4.md`,
`hard-m7-stagerule1.md`, and the solsw3/w19 reports under `.team/prior/`.
Those describe the one-pass `to_origin` address held across calls. The direct
`&origin` spelling was already measured and was not repeated alone.

The retained FUNCTIONAL body matches, but its early pointer remains refused.
Fresh forms measured, about 8 minutes including the full byte check:

| Form | Differing lines | Score | Built / expected B |
| --- | ---: | ---: | ---: |
| One-element origin array, no pointer local, pass the array | 16 | 567 | 564 / 576 |
| Const one-element origin array, no pointer local | 16 | 567 | 564 / 576 |
| Origin declared and initialized only in the origin-bearing branch | 38 | 1275 | 564 / 576 |
| Four explicit zero field stores through `to_origin` | 30 | 2546 | 552 / 576 |
| Whole-vector copy through `to_origin`, then the existing typed pass | 0 | 0 | 576 / 576 |

The explicit field-store probe first had declarations after statements, which
the C90 compiler rejected. The table records its corrected successful compilation.

The last form is reproducible from the base with these changes inside the function:

```c
static const SVECTOR zero_origin = {0, 0, 0, 0};
SVECTOR origin;
SVECTOR *to_origin = &origin;
/* Keep the existing grp, hit_word and bearing declarations in their order. */
s32 damage; /* replaces the initialized damage declaration */
/* After all declarations, before the existing damage test: */
*to_origin = zero_origin;
damage = *hit_word & 0xFFFFFF;
```

All remaining statements stay as in the base. Removing only this function's
NON_MATCHING/INCLUDE_ASM block and its fallback `D_801000CC` definition also yielded
`diff: func_80105DEC (st00/leaping_actors) (by name): MATCH`. The normal PS1 C build
passed `make check`: all 251 files byte-identical, full BIN and track 1 SHA-1
identical, -G tripwire and shift census green. This was a temporary candidate
check, not a committed promotion or evidence for any other candidate.

**Question Q1:** does initializing the real local vector through a whole-record
assignment, then passing that same typed pointer to `func_80031198`, qualify as
two honest uses under the 10-26 / 11-02 typed-pointer rulings? Those rulings
explicitly cover distinct fields, or a field plus a typed pass, but do not
explicitly address a whole-record write plus a pass. The pointer still survives
opaque calls. No extra field read, redundant initialization, or artificial use
was added to manufacture eligibility. Until this case is ruled on, the exact
candidate is not committed as MATCHING; all source edits were restored.

Family copy outside the pool: st09 `func_80109C94`, 576 B, unchanged.

## main func_800131FC: unchanged

Earlier records: `hard-m7-devsweep1.md`, `hard-m7-mainretry1.md`,
`hard-m7-retry3a.md`, and `.team/prior/hard-m7-solsw9.md` / solsw20's census.
Direct `for`, goto, handler-table locals, and the task-pointer variant were
already tried; those were not replayed. The baseline's 7 lines / score 35 /
112 B retain the refused parked zero index.

Fresh real `do { dispatch; yield; } while (1)` and `while (1)` with the state
indexed directly, without a state-copy local, both give 21 lines / score 989 /
120 vs 112 B by name. These are real loops, with no empty boundary or parked
constant. They do not reproduce the target's separately materialized state
addresses and hoisted handler table. About 2 minutes. Restored the base body.

## Complete census and screened dispositions

Figures below are fresh NON_MATCHING baselines, not claims of authorized matches.
The other 15 functions received history/ruling screening only (about 6 minutes
shared); repeating the documented forms would add no new evidence.

| Function | Baseline lines / score; built / expected B | Disposition and earlier evidence |
| --- | --- | --- |
| st00 `func_80105DEC` | MATCH; 576 / 576 | Fresh retry above; Q1 unresolved. |
| main `func_80011C90` | 59 / 1934; 620 / 628 | Untried: entry/debug trap and volatile-counter addressing; D1 cuts/settings forbidden. `hard-m7-mainfix1.md`, prior solsw9/w20. |
| main `Frame_vsync_cb` | 7 / 340; 36 / 40 | Untried: volatile-counter absolute addressing versus -G32 base commoning; no authorized compiler cut. `hard-m7-mainretry3.md`, `hard-m7-mainfix1.md`. |
| main `func_80012BC4` | 29 / 1445; 192 / 188 | Untried: TCB/gp allocation; per-slot reload, cursor and named status constant already tried. `hard-m7-mainretry3.md`, `hard-m7-mainninth1.md`, prior solsw9. |
| main `func_800131FC` | 7 / 35; 112 / 112 | Fresh loop retry above; baseline zero-index device remains refused. |
| main `func_800133D8` | 9 / 345; 52 / 64 | Untried: D1 absolute-store boundary, compiler/file changes forbidden. `hard-m7-mainrule1.md`, `hard-m7-mainfix1.md`. |
| main `func_800137D4` | 13 / 275; 188 / 188 | Untried: table-address operand/register order. Typed rows, integer addresses, index locals and whole-table record already tried. `hard-m7-mainretry3.md`, `hard-m7-mainninth1.md`, prior solsw9. |
| main `func_800329D4` | 474 / 45212; 2008 / 1996 | Untried: large unpack/dispatch rewrite, no new allowed mask, early-load or frame form. `hard-m7-mainrule1.md`, prior solsw10/w17. |
| main `Actor_bone_pose_build` | MATCH; 512 / 512 | Untried: unused 8-byte pad at sp+0x30..0x37, no qualifying single sibling with that empty slot. `hard-m7-devsweep2.md`, `hard-m7-mainsecond2.md`. |
| main `func_80033F04` | 98 / 3498; 780 / 696 | Untried: scalar/array addressing and the refused one-member record view. `hard-m7-mainsecond4.md`, prior solsw10/w17. |
| st0a `func_80110AC4` | 164 / 11095; 656 / 668 | Untried: packet/copy scheduling; defined current body retained. `hard-m7-retry7b.md`, prior solsw21. |
| st0a `func_80110D60` | 110 / 2340; 764 / 764 | Untried: defined ring-vector copies, frame/register and call scheduling. `hard-m7-retry7b.md`, prior solsw21. |
| st0a `func_80112638` | 38 / 1605; 220 / 244 | Untried: exact old form stores position back to itself, refused D2. `hard-m7-devsweep1.md`, `hard-m7-retry7b.md`. |
| st1a `func_80124158` | 105 / 3746; 1216 / 1216 | Untried: stage-watch control flow/allocation; typed controller and field/local variants already tried. `hard-m7-stagefam1.md`, prior solsw13/w20. |
| st1a `func_80125E80` | 145 / 6532; 892 / 932 | Untried: spawn-pass allocation/loops, map/tile and fake frame-copy attempts already logged. `hard-m7-stagefam2.md`, prior solsw13/w20. |
| st06 `func_80103438` | 47 / 950; 708 / 728 | Untried: closer forms mix views of Player_work; existing single-view body retained. `hard-m7-stagesingle1.md`, `hard-m7-retry2a.md`. |
| st0f `func_80103A74` | 40 / 1623; 452 / 436 | Untried: old matching form's one-field tail pointer survives calls; no second distinct field. Defined vector copies retained. `hard-m7-stagesingle2.md`, prior solsw22. |

For `Actor_bone_pose_build`, the actual pose-composition siblings were checked in original
assembly. `Actor_joint_pose_build` has a live MATRIX at sp+0x18..0x37;
`func_80033D80` has a live MATRIX at sp+0x20..0x3F. Neither supplies the same empty
sp+0x30..0x37 slot. A live matrix overlapping those offsets is not evidence of
the shared dead slot required by `docs/compiler.md` section 7. No pad was promoted
and no unrelated function was selected just for its frame size.

## Family inventory outside the pool

`tools/families.py --json` identified these copies; none was edited:

- `Frame_vsync_cb`: LOGO `Logo_vsync_cb` (40 B).
- st00 `func_80105DEC`: st09 `func_80109C94` (576 B).
- st0a `func_80112638`: st00 `func_80110070`, st05 `func_80122764`,
  st06 `func_8011DEA8`, st09 `func_80113878`, st0b `func_80111558`,
  st13 `func_80102C7C`, st14 `func_801107AC`, shl_05 `func_800D935C` (244 B).
- st1a `func_80124158`: st00 `func_80111810`, st09 `func_801179AC`,
  st0e `func_8010918C`, st13 `func_80105088`, st14 `func_801012CC`,
  st1d `func_801109A4` (1216 B).
- st1a `func_80125E80`: st09 `func_8011A09C`, st0e `func_8010D448`,
  st13 `func_80108B70`, st14 `func_80104B38` (932 B).
- st0a `func_80110D60`: st0b `func_80110540`, st17 `func_80111780`,
  st19 `func_8010ABC0` (764 B).
- st0a `func_80110AC4`: st0b `func_801102A4`, st17 `func_801114E4`,
  st19 `func_8010A924` (668 B).

No family has a second pool member, so there is no in-pool port. No promotion
means no naming pass or names-table/naming-log entry is due. Final check results,
the review tip and the tested SHA are in `.team/m7-solsw33-report.md`.
