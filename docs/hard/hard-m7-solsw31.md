# m7-solsw31 r1: bounded FUNCTIONAL to MATCHING retries

Base: `dd2602acd7127e8f5c5a43c43ede1c70d640f485`. Outcome: **0 promoted / 3 fresh misses / 14 untried source forms**.
All 17 pool functions were measured and screened against their earlier hard logs and swarm reports. Untried means no new source form,
not unmeasured. All production sources and existing fixtures remain byte-for-byte unchanged from the base.
All measurements use the configured compiler pipeline, without setting changes: `start_menu.c` has an approved -G0 cut and overlays
use -G0. No permuter, farm test, local pc-test, claims change, merge, push or queue operation was used.

## Fresh attempts

### st1e `func_80102FD8` (first candidate; approximately 2 focused minutes)

Read `hard-m7-sweep96.md`, the stageasm21/33/49/53 and stagesingle3 records, retry10b, and prior solsw5/18 dispositions before editing.
The original's row-zero predecessor read lies in `sprites[194].tpage`, immediately before `list`. Negative indexing of `list` remains
refused. Neither trial below accesses `list[-1]` or uses the old `&obj->f28` scalar-based sub-record spelling.

| New combined form | Differing lines | Score | Built / target bytes |
| --- | ---: | ---: | ---: |
| Baseline, guarded predecessor read | 62 | 847 | 524 / 512 |
| Explicit `row > 0` selection between `list[row - 1][3]` and `sprites[194].tpage` | 41 | 890 | 532 / 512 |
| Honest containing `St1eScrollObject` with `scroll` at +0x28, plus enclosing-object character read of the predecessor | 51 | 778 | 492 / 512 |

The second trial combines a new containing-record spelling with the already logged enclosing-object byte access; the byte access alone
is not a new discovery. The scroll pointer accesses three real fields, under the typed-subrecord ruling. The explicit sprite read
models the original's dead boundary read without crossing an inner array bound. Both fail exact matching; the original guarded source
was restored. The byte-read combination reproduces the previous 492-byte allocation wall. No exact assembly family was found.

### st08 `func_80105F1C` (approximately 1 focused minute)

Read stageasm25, stagesingle1, retry2a and prior solsw3/20 reports. Their typed-tail-only and isolated independent-store-order trials
were not replayed. New combination: existing `StgSubHit` for its `hits` field and its correctly typed pass to `func_80105B9C`, with
the complete bounce velocity/state tail duplicated in both sign arms. This uses the 11-02 field-plus-typed-pass and complete-arm
duplication rulings. There is no additional alias pointer or read carried across a store.

Baseline: **4 differing lines / score 310, 416 / 420 bytes**. New complete-arm form: **8 lines / score 335, 416 / 420 bytes**.
The argument-register and missing-instruction differences remain; the original source was restored. No exact assembly family was found.

### main `func_80060618` (approximately 1 focused minute)

Read `hard-ptrorder.md`'s START-DOWN notes, maintwentysecond1, mainbig5, mainrule1, retry11a/b and prior solsw4/21 dispositions.
The refused one-iteration loop and previously logged integer-width, nested-case and shared-tail forms were not replayed.

| New form | Differing lines | Score | Built / target bytes |
| --- | ---: | ---: | ---: |
| Baseline | 29 | 358 | 1256 / 1256 |
| One `s32 value` reused for the mutually exclusive case-2 flags and case-3 list position | 36 | 403 | 1256 / 1256 |
| Complete case-3 choice initialization arms, duplicating the `ST(4)` store | 55 | 928 | 1264 / 1256 |

The first trial uses the 11-02 dead-value reuse ruling: no old value survives its replacement, and list positions are byte values.
The second uses complete-arm duplication, with no intervening call or volatile access. Neither matches; the original source was restored.

## Measured pool and history screening

Distances are initial `tools/diff.py FUNC --unit UNIT --nonmatching` results with current linked ELFs; they include same-unit call
relocation differences. Fresh trials rebuilt the guarded PS1 unit before the scratch comparison, so no by-name/stale-ELF figures
are mixed into the table. The legacy compiler requires execution outside the sandbox's 32-bit syscall filter; its flags are unchanged.
Shared setup, scoring and history screening took approximately four minutes. A zero below means no focused source-form trial.
Every unchanged body is the one at the base SHA above; no FUNCTIONAL fixture was removed or changed.

| Unit | Function | Initial lines / score / unequal bytes | Result | Focused minutes | Disposition / prior evidence |
| --- | --- | --- | --- | ---: | --- |
| st1e/sprite_scroll_textures | `func_80102FD8` | 62 / 847 / 524:512 | unchanged; miss | ~2 | Defined boundary and containing-view trials above; negative array index still refused. |
| st1a/actor_chaser | `func_80116C10` | 1 / 5 | unchanged; untried | 0 | One distinct field in held +0x4E0 pointer; stagefam1, stagerule1, solsw17. Repeated flags accesses do not satisfy D7. |
| st1a/actor_chaser | `func_80117B0C` | 2 / 10 | unchanged; untried | 0 | Load-base register mismatch; stageasm24, stagesingle4, swfixst1a. Extra-argument/cast workaround remains refused. |
| st08/near_actors | `func_80105F1C` | 4 / 310 / 416:420 | unchanged; miss | ~1 | Typed hit block plus complete bounce arms above; original baseline restored. |
| st1a/actor_chaser | `func_80116874` | 21 / 1234 / 304:316 | unchanged; untried | 0 | Early +0x4E0 address; stagefam2, stagerule1, solsw4/17. Typed-pass exception would need an out-of-pool callee change. |
| main/start_menu | `func_80060618` | 29 / 358 | unchanged; miss | ~1 | Dead-value reuse and choice-arm trials above; no empty-loop scheduling boundary. |
| shl_04/follow_effect | `func_800D8AE4` | 37 / 793 | unchanged; untried | 0 | Original 0x90 versus C 0x78 frame; full +0x20..+0x37 gap lacks one covering sibling. devsweep2, leftover1, stageasm54, solsw14/17. |
| st03/area_spawns_and_forest_scenes | `func_80100BF8` | 37 / 1132 / 728:724 | unchanged; untried | 0 | Register/reload scheduling; stagesingle1, solsw22. No extra argument to the void callee or scalar-array alias workaround. |
| st08/near_actors | `func_80103ED0` | 38 / 704 / 540:552 | unchanged; untried | 0 | One-use wait-table address across calls, D7/F354; stagesingle1, solsw20/22. Arm duplication does not authorize that address lifetime. |
| st12/walker_route_actor | `func_80106F28` | 44 / 1952 / 436:424 | unchanged; untried | 0 | Route-heading registers, shared tail and frame; stagefam5, stagerule1, solsw17/22. No fresh covered form selected. |
| st12/walker_route_actor | `func_80105DA0` | 50 / 1073 / 440:472 | unchanged; untried | 0 | Parked arithmetic zero remains a device; stagefam5, retry10b, solsw5/17. Named-mask ruling does not cover it. |
| main/start_menu | `func_8006227C` | 53 / 4005 / 248:236 | unchanged; untried | 0 | Quotient and packet scheduling; mainrule1, solsw4/21. Goto retry already logged. |
| main/start_menu | `func_80062118` | 59 / 1295 / 340:356 | unchanged; untried | 0 | Sprite cursor folding; mainretry3, solsw4/21. Typed sprite, split number calls and cursor forms already logged. |
| main/start_menu | `func_80062028` | 60 / 3495 / 252:240 | unchanged; untried | 0 | Digit-loop constants and frame; mainold1, solsw4/21. Structured/goto and hoisting forms already logged. |
| main/start_menu | `func_80061E0C` | 90 / 3661 / 552:540 | unchanged; untried | 0 | Packet/tag scheduling and entry-pointer register; mainrule1, solsw4/21. Prior typed forms exhausted. |
| main/start_menu | `func_80061C50` | 96 / 5235 / 412:444 | unchanged; untried | 0 | Packet address folding/allocation; mainsecond2, solsw4/21. No new covered form selected. |
| main/start_menu | `func_80061A2C` | 111 / 7778 / 528:548 | unchanged; untried | 0 | Folded packet bases and frame; mainretry4, solsw4/21. Typed vertex/advance forms already logged. |

## Exact families (all copies untouched)

`tools/families.py` finds these pool memberships. No form was promoted, so no port was made.

- 316 B, st1a `func_80116874`: other copy st13 `func_80100CA0`.
- 248 B, st1a `func_80116C10`: other copy st13 `func_8010103C`.
- 472 B, st12 `func_80105DA0`: other copies st03 `Stg_intro_step`, st08 `func_80108D18`, st10 `Stg_intro_step`, st13 `func_80110E1C`, st1b `Stg_intro_step`.
- 424 B, st12 `func_80106F28`: other copies st03 `func_8011137C`, st05 `func_80123878`, st06 `func_8011FC94`, st08 `func_8010B0A0`, st0c `func_80109974`, st19 `func_8010B64C`, st1b `func_8010A380`.
- 552 B, st08 `func_80103ED0`: other copies st03 `func_80108EC0`, st04 `func_80103498`, st05 `func_8010E73C`, st06 `func_8010A684`, st0a `func_80105D54`, st0b `func_801085DC`, st0c `func_80103FF4`, st0d `func_80106708`, st0f `func_801022B0`, st10 `func_80103674`, st11 `func_80102930`, st12 `func_80102E44`, st13 `func_8010A250`, st19 `func_801021B0`, st1a `func_8010A87C`, st1b `func_80103820`, st1c `func_80101724`.

## Questions

None. No uncertain form is proposed as MATCHING. The task report records final exact-revision checks.
