# m7-solsw62 r1: bounded FUNCTIONAL to MATCHING retries

Base: `3c69430867bcdab6420bfcbf159948317a40d3cb`. Branch: `solsw62`.
Result: **0 promoted / 2 fresh misses / 14 untried after measurement and history screening**.
All 16 pool functions were scored at their configured overlay **-G0**.
All production sources, tiers, declarations, fixtures, compiler settings and names remain unchanged.
No permuter, farm test, local pc-test, merge, push, claims edit or queue action ran.

## Method and scope

`make expected` generated missing expected objects. The sandbox blocks the legacy compiler; its MASPSX
`FileNotFoundError: '-G0'` output produced no score. Successful measurements used approved execution
outside the sandbox, in this worktree, with the original configured pipeline and no flag changes.
Initial census: `tools/diff.py FUNC --unit UNIT --nonmatching`, with current linked-symbol resolution.
Fresh trials used `gprobe.compile_c` and `diff.diff_function`, full-file NON_MATCHING, the original
unit settings, expected object, linked ELF and original-symbol resolver. Scratch C, objects and diffs
live only under `/tmp/m7-solsw62`; production C was never edited. Each fresh set includes its own control.
Figures are differing lines / score / generated:original bytes. Scores from other compilation modes
in earlier reports are not claimed as improvements here. Shared setup/history time is separate from
focused source trials (about 1 minute for the shadow step and 2 minutes for the route step).

## Fresh misses

### st05 func_8010A9EC: about 1 focused minute

The 11-02 fully-consumed-local reuse ruling permits one neutral `s32 value` to hold the mode,
then the signed countdown and unsigned countdown in their separate uses. The old value is never
read after replacement; all stores stay in order. The mode originates from an unsigned byte,
so its redundant nonnegative test is omitted. A second form extends this reuse to the final
shadow-height subtraction after the complete eight-byte snapshot, retaining the original
dependent store order. No load is carried across an unrelated store or opaque call.

| Form | Lines / score | Generated:original B |
|---|---:|---:|
| Control | 6 / 280 | 640:644 |
| Mode and two countdown values share one consumed local | 22 / 568 | 632:644 |
| Same local also computes the final shadow-height update | 24 / 578 | 632:644 |

Neither matches. The historical memcpy, aggregate-local and direct field-copy forms were not
repeated. Earlier empty blocks or moving the y subtraction before the overlapping snapshot
remain refused. The original body and fixture remain untouched.

### st1b func_8010A380: about 2 focused minutes

The heading gap is fully consumed before the speed-update branch. Reuse that local for each
complete speed arm, then write f44 once before movement. Also measure unsigned halfword
operands for the modular halfword store. Separately combine the same shared speed-store
form with the existing family narrow-heading body; that historical body is a control,
not a new technique. Finally reuse the consumed gap/speed local for the final bearing result.
All calls retain their prototypes and order. No old gap/speed value survives its next assignment;
the 11-02 dead-value-reuse ruling applies. No frame gap or extra pointer is introduced.

| Form | Lines / score | Generated:original B |
|---|---:|---:|
| Current pool body control | 44 / 1952 | 436:424 |
| Shared speed store using the consumed gap local | 56 / 3202 | 440:424 |
| Same, unsigned halfword operands | 56 / 2422 | 440:424 |
| Historical narrow-heading family body control | 24 / 1208 | 428:424 |
| Narrow headings plus shared speed-store/local reuse | 38 / 2608 | 432:424 |
| Same local also holds final bearing result | 38 / 2608 | 432:424 |

No fresh combination matches or improves its corresponding control. The narrow-heading
control alone is closer than the current pool body, but that known family form is not a new
MATCHING conversion and was not retained as a FUNCTIONAL rewrite.

## Complete pool census

Every unchanged code body is at the base SHA above. Untried means no fresh source form,
not unmeasured; those rows were checked against the listed earlier logs/reports.
Existing byte-matching device bodies remain guarded FUNCTIONAL.

| Unit / function | Baseline lines / score / generated:original B | Result / reason | Earlier evidence |
|---|---|---|---|
| `st0b/scene_and_near_actors: func_8010179C` | 0 / 0 / 200:200 (device body) | Untried: D10: raw +0x24 link load pins memory order across reset stores. Typed link and all independent child-store orders already measured; the early-load-before-call ruling does not cover these stores. | docs/hard/hard-m7-stagesingle2.md; prior solsw19/29 |
| `st0b/scene_and_near_actors: func_8010295C` | 0 / 0 / 332:332 (device body) | Untried: D7: saved array-decay subrecord address has one pass after animation. A type alone supplies no second distinct-field use. | docs/hard/hard-m7-stagesingle2.md; prior solsw19/29 |
| `st0b/scene_and_near_actors: func_80103858` | 0 / 0 / 104:104 (device body) | Untried: D7: +0x4E0 address survives animation for one pass. Direct-address and guard-return forms already logged. | docs/hard/hard-m7-stagesingle2.md; prior solsw19/29 |
| `st0b/scene_and_near_actors: func_80104364` | 0 / 0 / 160:160 (device body) | Untried: D7: +0x4E0 address survives two calls for one pass. No honest second field use. | docs/hard/hard-m7-stagesingle2.md; prior solsw19/29 |
| `st0b/scene_and_near_actors: func_801048FC` | 6 / 40 / 2076:2076 | Untried: Brightness constant, toggle forms, complete arms, value reuse and independent-store combinations already measured. Remaining toggle load/branch register differs. | docs/hard.md (swfix4); docs/hard/hard-m7-stagesingle2.md; prior solsw5/19/29 |
| `st0b/scene_and_near_actors: func_80105DF4` | 23 / 810 / 752:748 | Untried: Raw alias heading store remains refused. Early cooldown, signed base angle, whole projectile and real array arguments already measured; no fresh covered form selected. | docs/hard/hard-m7-stagesingle2.md; prior hard-m7-solsw29.md |
| `st0b/scene_and_near_actors: func_801071D0` | 11 / 271 / 196:200 | Untried: Original has an extra outgoing +0x10 store and 0x30 frame; keep the real three-argument Stg_rowtab_create ABI. A frame gap alone cannot recreate the store. No invented arguments or unused pad. | docs/hard/hard-m7-stageasm55.md; docs/hard/hard-m7-stagesingle2.md; prior solsw19/29 |
| `st0a/woods_boss: func_8010AC9C` | 38 / 3595 / 368:316 | Untried: Prior real control/scale views and independent stores reach 2 / 60 / 316 B; remaining early table-load carry across a store remains refused. | docs/hard/hard-m7-stagefam3.md; prior solsw12/37 |
| `st0a/woods_boss: func_8010B0A8` | 141 / 9750 / 832:716 | Untried: Direct vector/position unions and real multi-field control forms already measured; prior best 62 / 3503 / 724:716 B still misses. No new covered source form selected. | docs/hard/hard-m7-families5.md; docs/hard/hard-m7-families7.md; docs/hard/hard-m7-stagefam3.md; prior solsw12/37 |
| `st0a/woods_boss: func_8010B548` | 101 / 4669 / 492:456 | Untried: Direct callee arrays, control record, signed/unsigned headings and independent-read orders already measured; prior best-size form 43 / 893 / 456:456 B still misses. | docs/hard/hard-m7-stagefam3.md; prior solsw12/37 |
| `st05/near_actors: func_8010CE38` | 0 / 0 / 396:396 (device body) | Untried: D7: only one saved tail field is read. A casted motion-helper pass is not a correctly typed second use; no foreign callee/header change is allowed. | docs/hard/hard-m7-devsweep2.md; docs/hard/hard-m7-retry4a.md; prior solsw21/28 |
| `st05/near_actors: func_8010E73C` | 38 / 704 / 540:552 | Untried: D7/F354: wait-table address survives opaque random calls for one lookup. Explicit retry7c ruling refuses it; arm duplication does not change that lifetime. | docs/lane-rules.md (retry7c); docs/hard/hard-m7-retry4a.md; prior solsw21/28 |
| `st19/text_80112D00: func_80113048` | 1 / 5 / 236:236 | Untried: D7: saved +0x4E0 address has one final pass. Its single relocation difference is not evidence of a device-free match. | docs/hard/hard-m7-stageasm41.md; prior solsw5/18/28 |
| `st19/text_80112D00: func_80113460` | 12 / 539 / 120:132 | Untried: Direct final-use address is already device-free but misses 12 lines; the byte-matching early one-use address stays refused. Switch/condition alternatives already logged. | docs/hard/hard-m7-stageasm41.md; prior solsw5/18/28 |
| `st05/roamers_and_spawns: func_8010A9EC` | 6 / 280 / 640:644 | Miss: New dead-value reuse measurements below; preserve dependent shadow-copy/y-update order. | docs/hard/hard-m7-stagerule1.md; docs/hard-ptrorder.md; prior solsw2/11/23/38 |
| `st1b/text_80109988: func_8010A380` | 44 / 1952 / 436:424 | Miss: New shared speed-store/local-reuse combinations below; no extra frame local or altered ABI. | docs/hard/hard-m7-stagefam5.md; docs/hard/hard-m7-retry10b.md; prior solsw22/31/34/35 |

## Current exact families

`tools/families.py --json` lists the following members outside this pool. None was changed
or ported because no form became MATCHING. Other pool functions have no family row in that output.

| Size B | Pool member | Members outside pool |
|---:|---|---|
| 424 | st1b:func_8010A380 | st03:func_8011137C, st05:func_80123878, st06:func_8011FC94, st08:func_8010B0A0, st0c:func_80109974, st12:func_80106F28, st19:func_8010B64C |
| 644 | st05:func_8010A9EC | st06:Stg_actor_shadow_step, st0a:Stg_actor_shadow_step, st0c:func_80101E90, st10:Stg_actor_shadow_step, st11:func_801007CC |
| 552 | st05:Stg_wander_pick | st03:Stg_wander_pick, st04:Stg_wander_pick, st06:Stg_wander_pick, st08:Stg_wander_pick, st12:Stg_wander_pick |
| 716 | st0a:func_8010B0A8 | st0c:func_80108028, st10:func_80107D4C, st11:func_80106964 |
| 456 | st0a:func_8010B548 | st0c:func_801084C8, st10:func_801081EC, st11:func_80106E04 |
| 316 | st0a:func_8010AC9C | st0c:func_80107C1C, st10:func_80107940, st11:func_80106558 |

## Disposition

No new ruling question or D1 compiler-setting measurement applies to this pool.
No function became MATCHING, so no naming pass or fixture retirement applies.
Conversion work stopped at approximately 01:41 PST on 2026-11-04, before the 03:35 cutoff,
after the new covered combinations failed. Final check results and exact review/tested SHA
are recorded in `.team/m7-solsw62-report.md`.
