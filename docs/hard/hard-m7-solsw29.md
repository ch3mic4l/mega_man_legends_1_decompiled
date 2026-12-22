# m7-solsw29 r1: FUNCTIONAL to MATCHING retries

Base: `dd2602acd7127e8f5c5a43c43ede1c70d640f485`. All 17 pool functions were
scored under their configured compiler settings: overlays `-G0`, and both main
pool files have explicit `-G0` cuts in `config/compilers.yaml`. No compiler
settings, prototypes, fixtures, claims or production source were retained as
changes. No permuter, farm tests or local PC tests ran.

Result: **0 promoted / 4 misses / 13 untried**. Untried means scored and screened
against history/rulings, without measuring a new C form. Existing zero-diff
bodies with refused forms remain FUNCTIONAL. Conversion work ended at about
22:29 PST on November 3, before the next 00:30 deadline.

## Measurements and new forms

Initial figures use `tools/diff.py FUNC --unit UNIT --nonmatching` with a current
linked ELF. New forms use `--nonmatching --by-name` because source edits make
the normal link stale. Separate baseline measurements in that same mode are
listed below; address-resolved and by-name counts are not interchangeable.
Each script restored its original pool file in a `finally` block. All sizes are
built / expected; minutes are approximate active work, excluding shared setup,
history screening and final checks.

### main func_8001E4C4: miss, about 2 minutes

Read `hard-m7-swfix21`, `hard-m7-maineighteenth1`, `hard-m7-mainretry3` and
`hard-m7-farmperm4`. Did not repeat their counter types, loop shapes,
postincrements or refused self-assignment form.

Fresh forms: a named `const s32 skipped_entry = 0xFF` sentinel, its non-const
counterpart, an explicit skip arm that advances the cursors/counter and
continues, and complete cursor/counter updates in both if/else arms. The
sentinel follows the 11-01 named-constant rule (the original holds 0xFF in s3
across the loop); complete arms follow the 11-02 duplication ruling. Every
form still gives **6 differing lines / score 38 / 140:140 B**, also matching
the initial address-resolved baseline figures. Counter and second-pointer
register allocation remains different. Original source restored.

### st0b func_80105DF4: miss, about 4 minutes

Read `hard-m7-swarm31`, `hard-m7-stageasm29/44/55`, `hard-m7-stagesingle2`,
`hard-ptrorder` and the earlier swarm census. Did not repeat the raw alias
heading store, cached heading or heading-before-position recipe.

The original starts the cooldown immediately after successful allocation,
before initializing the projectile. Measured that placement, also with an
explicit signed base-angle cast at the first turn call. Separately measured
a whole `StgRec *shot` in place of the mixed `StgMove *`/`StgRec *` accesses,
with the existing `StgMotionArr` arrays passed to the indexed motion callee;
then combined that pointer form with the early cooldown. These use actual
record fields/arrays, without a dummy access or one-use pointer. The cooldown
placement follows the original successful-spawn branch; it is not claimed as
an independent-store permutation across the intervening position reads.

| Form | By-name lines / score | Bytes |
|---|---:|---:|
| Baseline | 22 / 805 | 752 / 748 |
| Cooldown at successful spawn | 31 / 1709 | 744 / 748 |
| Same, signed base-angle cast | 31 / 1709 | 744 / 748 |
| Whole projectile record and array call arguments | 22 / 805 | 752 / 748 |
| Whole record plus early cooldown | 31 / 1709 | 744 / 748 |

No improvement or exact match; original source restored. The initial
address-resolved baseline is 23 lines / score 810 / 752:748 B.

### main func_8001E968: miss, about 2 minutes

Read `hard-m7-swfix25/26/27` and `hard-m7-mainninth1`. Did not repeat their
local-declaration orders, helper extraction, direct early returns, table-store
orders or forbidden nested one-shot do blocks.

New forms assign the result pointer as soon as each allocation succeeds,
first retaining `p` for the stores, then using `act` for the successful arm's
stores. There is no new call, load or memory-store reordering; the alias-sensitive
halfword read remains before the zero stores. Both forms give **48 lines /
score 1888 / 388:384 B**, against a same-mode baseline **25 / 133 / 384:384 B**.
The initial address-resolved baseline is **26 / 143 / 384:384 B**. Neither
form matches; original source restored.

### st0b func_801058E4: miss, about 2 minutes

Read `hard-m7-stageasm44/48/55`, `hard-m7-stagesingle2`, and the historical
waypoint/component recipe in `hard.md`. Did not repeat the recorded index,
heading/distance reuse, countdown, table-load or waypoint-address variants.

Under the 11-02 complete-arm ruling, measured a full speed store in each
near/far branch instead of the shared store reached by a goto, for both states.
Then kept the old `speed` as the input and stored `speed - 0x40` / `speed + 0x20`
directly instead of reassigning the local. The second form uses ordinary C
arithmetic and introduces no scheduler boundary.

| Form | By-name lines / score | Bytes |
|---|---:|---:|
| Baseline | 37 / 680 | 1252 / 1252 |
| Complete speed-update arms | 43 / 1000 | 1256 / 1252 |
| Direct new-speed stores in those arms | 46 / 2195 | 1244 / 1252 |

No exact match; original source restored. The initial address-resolved
baseline is 27 lines / score 630 / 1252:1252 B.

## Complete pool census

All unchanged code is the base revision above. MATCH below means the existing
NON_MATCHING body matches bytes; it is not a promotion.

| Unit | Function | Initial lines / score; bytes | Disposition |
|---|---|---|---|
| st0b/scene_and_near_actors | func_8010179C | MATCH; 200 / 200 | Untried: raw +0x24 link read pins scheduling across resets. Typed link and all child-store orders already logged in stagesingle2 r5; no new allowed angle. |
| st0b/scene_and_near_actors | func_8010295C | MATCH; 332 / 332 | Untried: +0x4E0 array-decay address has one pass after animation. A type cannot supply a second honest use; direct/complete-arm forms already logged. |
| st0b/scene_and_near_actors | func_80103858 | MATCH; 104 / 104 | Untried: single-use +0x4E0 pointer across animation remains D7. Direct-address and guard-return forms already logged. |
| st0b/scene_and_near_actors | func_80104364 | MATCH; 160 / 160 | Untried: same D7 pointer across two calls. No sub-record field use to apply the typed-pointer exception. |
| st0b/scene_and_near_actors | func_80105DF4 | 23 / 810; 752 / 748 | Miss: new forms above. |
| st0b/scene_and_near_actors | func_801071D0 | 11 / 271; 196 / 200 | Untried: 0x30 vs 0x20 frame and outgoing +0x10 store. Keep the real three-argument Stg_rowtab_create ABI; stageasm23/44/48/55 supersede the old extra-argument theory. |
| main/scene_script | func_8001E4C4 | 6 / 38; 140 / 140 | Miss: new forms above. |
| main/scene_script | func_8001E550 | 63 / 2503; 364 / 368 | Untried: original fourth vector word is uninitialized and consumed by the callee. Never-assigned-local UB remains refused; retain the defined zero in the FUNCTIONAL body. |
| main/scene_script | func_8001E968 | 26 / 143; 384 / 384 | Miss: new forms above. |
| st06/leashed_scene_actors | func_80114988 | MATCH; 352 / 352 | Untried: private +0x18..0x27 gap. solsw5's original-sibling audit does not prove one sibling covers all 16 bytes. Do not combine siblings or count a C-only fourth word. |
| st06/leashed_scene_actors | func_80115F34 | 11 / 634; 108 / 116 | Untried: only the earlier single-use sub-record address supplies the saved register. No second honest field access; direct address remains FUNCTIONAL. |
| st05/title_intro_raid_scenes | func_80101420 | MATCH; 712 / 712 | Untried: interior player pointer plus PS1 stack residue. The typed-pass exception does not remove the residue or justify an interior record pointer; retain the existing fixture/body. |
| st0b/scene_and_near_actors | func_801048FC | 6 / 40; 2076 / 2076 | Untried: solsw5/19 already measured named brightness, complete toggle arms, dead-value reuse and independent stores. No distinct new form selected. |
| st0b/scene_and_near_actors | func_801058E4 | 27 / 630; 1252 / 1252 | Miss: new forms above. |
| st09/kind_actors | func_801088B0 | 6 / 130; 476 / 476 | Untried: scalar extern for real D_80098844 array is explicitly refused; prior stagerule1 exhausted independent zero-store orders. |
| st09/kind_actors | func_80109C94 | MATCH; 576 / 576 | Untried: &origin held from the prologue for one later call remains D7. Retain the asm's required rodata definition as well. |
| main/title_menu_draw | Title_menu_tabs_draw | 25 / 1115; 1360 / 1364 | Untried: maintwelfth1 and prior solsw4/22 already cover CLUT branch sense, signed arithmetic and independent packet stores; no new allowed form selected. |

## Families and scope

Current `tools/families.py --json` finds these pool members with copies outside
the pool: `st06:St06_table_cue_actor_update` (116 B) with `st17:St17_timed_paired_script_actor_update`;
`st09:func_801088B0` (476 B) with `st00:func_80104A08`;
`st09:func_80109C94` (576 B) with `st00:func_80105DEC`.
None was promoted, and no copy outside the pool was edited.

No naming pass or fixture retirement is applicable: no function became
MATCHING. No question about an uncovered form is submitted for promotion.

## Environment and validation

`make expected` created the missing comparison objects. Sandbox compiler
attempts failed with MASPSX `FileNotFoundError: '-G0'`; the authorized
outside-sandbox comparisons succeeded. Those setup failures are not source
scores. Final check results and the exact tested revision are in
`.team/m7-solsw29-report.md`.
