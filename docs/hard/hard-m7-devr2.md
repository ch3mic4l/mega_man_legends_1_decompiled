# m7-devr2 r2: corrected D7 allowances and the 0x308 view

Tools-only work on lane4, 2026-11-11. The r2 review base is
`c191fb9193f366610fcd188ad2e8c52d17bc49f5`; the r1 merge/census tool base is
`811d3b3dfb5bdb82d93dcf32eaad78eacd203fa3`. Lint implementation and tests are
`d3bcf06fb7bd2bdf2637d125ddbd04f3725147b8`, corrected by r2
`4e57d2a9212b369e456f1e699fbbf6e37ad9555c`. No game source or shared header
was changed, and the other worktrees were read only.

## D7 contract

R1 remains clean when a typed field address or typed sub-area view has no call
between its initialization and use. R2 now accepts a local initialized once at
its declaration to `&rec->member`, of that member's own declared type, with one
textual read and at most one intervening call on any path. Member types come
from the file and headers; unknown types, arrays, signedness or qualifier
mismatches, casts and offset views cannot establish this exception. A compound
assignment such as `sub->flags |= 1` is one occurrence; `*p = *p + 1` is two.
Assembly evidence and an honest view remain review requirements; a comment
alone does not suppress this check.

The task explicitly says to refuse a pointer held across more than one call.
Some other lanes' R2 annotations describe two or four calls. This implementation
follows the task's one-call limit and records those sites below for the
orchestrator to reconcile; it does not silently exempt an annotation.

Exclusive `if`/`else` arms take their maximum call count. Calls in conditions,
declaration initializers and indirect calls count. A loop containing a call or
an unproved jump cannot establish a one-call bound. A switch sums calls across
arms conservatively because of fallthrough. Unknown macros count as possible
calls; known field macros and PS1/GTE intrinsics retain expression treatment.

D7 retains the original single-use-statement boundary: a base used in multiple
statements or cases is outside D7, independently of the R2 exception.
`MEMMAP_PTR`, `PS1_KUSEG_P` and `SCRATCHPAD` are address expressions, not
intervening calls; a real call inside their arguments still counts.

The older 2026-10-26 exemption for typed sub-records accessing two distinct
fields is retained. In particular, a pair macro naming two real fields already
passes through that exemption; this task does not reclassify it as R2. Existing
base-address snapshots and reassignment handling are also retained.

Regression coverage in `tests/test_devicelint.py`:

| Form | Tests |
| --- | --- |
| R1 typed member, array decay, typed offset view, no call | `test_d7_r1_typed_field_or_view_without_call`, `test_d7_r1_cast_expression_is_not_an_intervening_call` |
| R2 scalar/record member of its exact declared type, one call | `test_d7_r2_real_member_type_after_one_call`, `test_d7_r2_exact_member_type_from_header`, `test_d7_r2_declared_signedness_and_qualifiers` |
| Exclusive calls, call-free switch, initializer/callback call | `test_d7_r2_exclusive_calls_are_one_call_per_path`, `test_d7_r2_call_free_switch_before_exclusive_calls_is_clean`, `test_d7_r2_initializer_or_indirect_one_call_is_clean` |
| Refused raw byte offset, cast, different type, view, late assignment | `test_d7_r2_raw_cast_wrong_type_view_or_late_set_still_flagged` |
| R2 refuses multiple occurrences; multi-statement bases keep pre-r1 behavior | `test_d7_r2_multiple_occurrences_do_not_get_exception`, `test_d7_raw_pointer_used_twice_after_the_call_gets_no_r2_exception`, `test_d7_a_base_pointer_used_through_the_function_is_clean`, `test_d7_pointer_local_base_near_misses_stay_clean` |
| Address macros are not calls; nested real calls still count | `test_d7_memmap_address_macros_are_not_calls` |
| Refused multiple calls, nested calls, call loop, unknown macro | `test_d7_r2_multiple_calls_still_flagged` |
| Cannot prove the exception after reassignment or without type information | `test_d7_r2_reassigned_pointer_does_not_get_exception`, `test_d7_r2_missing_type_information_still_flagged` |

## Whole-tree census (r2 correction)

This supersedes the r1 census: D7 remains an address held for one use statement,
not a general check on multi-use bases. R2 separately requires one occurrence.
The restored guard removes the 331 out-of-scope lane4 findings introduced by
r1. No game source, shared header or foreign worktree was changed.

Each before/after pair uses identical frozen inputs from r1: all C/header files
under `src/main`, `src/ovl`, `src/logo`, all `include/` headers and
`config/symbols.us.*.txt`. The 360 recorded input hashes per tree were verified
again against fresh `git archive` exports of the commits below. Keeping these
inputs fixed isolates the lint changes from other lanes' ongoing work.

| Worktree / input commit | All findings before → after | D7 before → after | D7 removed / added |
| --- | --- | --- | --- |
| lane4 `811d3b3dfb5bdb82d93dcf32eaad78eacd203fa3` | 584 → 604 | 0 → 20 | 0 / 20 |
| lane3 `73e10794598ca3ffe1a15e0cf3cbd2f602f781af` | 548 → 566 | 4 → 22 | 2 / 20 |
| swfix `7f60a5fd6d61a243fdc7a824e980c2bbd2fe3164` | 586 → 606 | 2 → 22 | 1 / 21 |
| lane6 `c7d083b35a3f003f5d5b155c0e85652c2deec4fb` | 587 → 610 | 3 → 26 | 0 / 23 |

All non-D7 counts are unchanged within each pair: D4=1, D10=1, D12=2, D15=6;
D16=574 except lane3=534. Other rules have no findings. Every run returned 1
(findings), with no setup errors. The before tool predates r1; after includes
both r1's narrow allowance and r2's corrections.

The removed findings are lane3's st14 `Stg_obj_init_child`
(`stage_objects.c:1420`, use 1441), its st0e sibling
(`switches_and_objects.c:1314`, use 1335), and swfix's st05 `func_801090AC`
(`roamers_and_spawns.c:1802`, use 1822): exact member types and one call per path.

### Newly caught D7 sites: devicelint-sweep leads

Every row below was clean with the pre-r1 tool and is flagged with the r2 tool.
Trees are the frozen inputs above; file paths are relative to each tree root.
Identical file:line/function entries are grouped by tree without dropping any
occurrence. These are triage leads for the orchestrator, not game-code changes
or completed semantic reviews. Counts: lane4 20, lane3 20, swfix 21, lane6 23;
84 tree/site occurrences in 31 rows.

| Tree(s) | File:line | Function |
| --- | --- | --- |
| lane4, lane3, swfix, lane6 | `src/ovl/st03/walkers.c:953` | `func_8011006C` |
| lane4, lane3, swfix, lane6 | `src/ovl/st06/charge_and_path_actors.c:398` | `func_80110AF0` |
| lane4, lane3, swfix, lane6 | `src/ovl/st06/charge_and_path_actors.c:437` | `func_80110BA4` |
| lane4, lane3, swfix, lane6 | `src/ovl/st06/path_movers_and_talkers.c:359` | `func_80111DF0` |
| swfix | `src/ovl/st09/ground_objects.c:1044` | `func_8010BED8` |
| swfix | `src/ovl/st09/ground_objects.c:1738` | `func_8010D3A4` |
| lane4, lane3, lane6 | `src/ovl/st09/ground_objects.c:1745` | `func_8010D3A4` |
| lane4, swfix | `src/ovl/st0d/near_actors_and_awards.c:3569` | `func_8010B08C` |
| lane3, lane6 | `src/ovl/st0d/near_actors_and_awards.c:3576` | `func_8010B08C` |
| lane4, lane3, swfix, lane6 | `src/ovl/st0e/stage_entry_and_cutscene.c:396` | `func_80100B38` |
| lane4, lane3, swfix, lane6 | `src/ovl/st0e/stage_entry_and_cutscene.c:466` | `func_80100D88` |
| lane4, lane3, swfix, lane6 | `src/ovl/st0e/stage_entry_and_cutscene.c:509` | `func_80100EE8` |
| lane6 | `src/ovl/st0e/ruins_actors.c:1137` | `func_80103710` |
| lane6 | `src/ovl/st0e/ruins_actors.c:1832` | `func_80104BDC` |
| lane4, lane3, swfix | `src/ovl/st0e/ruins_actors.c:1840` | `func_80104BDC` |
| lane3 | `src/ovl/st0e/switches_and_objects.c:2473` | `func_8010DE44` |
| lane4, swfix, lane6 | `src/ovl/st0e/switches_and_objects.c:2496` | `func_8010DE44` |
| lane4, lane3, swfix, lane6 | `src/ovl/st13/objects_and_actors.c:4318` | `func_8010CAD4` |
| lane4, lane3, swfix, lane6 | `src/ovl/st13/objects_and_actors.c:5479` | `func_8010EDF4` |
| lane3 | `src/ovl/st14/stage_objects.c:2369` | `func_80105898` |
| lane4, swfix, lane6 | `src/ovl/st14/stage_objects.c:2391` | `func_80105898` |
| lane6 | `src/ovl/st14/interactive_and_patrol_actors.c:1079` | `func_8010A02C` |
| lane6 | `src/ovl/st14/interactive_and_patrol_actors.c:1807` | `func_8010B4F8` |
| lane4, lane3, swfix | `src/ovl/st14/interactive_and_patrol_actors.c:1812` | `func_8010B4F8` |
| lane6 | `src/ovl/st14/interactive_and_patrol_actors.c:2649` | `func_8010CAAC` |
| lane4, lane3, swfix | `src/ovl/st14/interactive_and_patrol_actors.c:2654` | `func_8010CAAC` |
| lane4, lane3, swfix, lane6 | `src/ovl/st14/boss_and_lake_group.c:920` | `func_8010E28C` |
| lane4, lane3, swfix, lane6 | `src/ovl/st14/boss_and_lake_group.c:965` | `func_8010E3EC` |
| lane6 | `src/ovl/st1d/patrol_actors.c:1651` | `func_8010965C` |
| lane4, lane3, swfix, lane6 | `src/ovl/st1d/gunner_and_patrol.c:224` | `func_8010AB28` |
| lane4, lane3, swfix, lane6 | `src/ovl/st1d/enemy_shots.c:228` | `func_8010F738` |

### Annotated R2 sites requiring orchestrator triage

The following six annotated sites still give D7 after the one-use guard is
restored. Their intervening calls cannot establish the task's one-call R2
exception. Calls listed are source calls; switch fallthrough and jumps are
conservatively bounded by the tool, not claimed as exact runtime path counts.

| Tree | File:line | Function | Calls before use / reason |
| --- | --- | --- | --- |
| lane3 | `src/ovl/st0e/switches_and_objects.c:1242` | `func_8010B6D0` | `Sce_flag_test`, `func_8001A050`, `func_8001DA8C`; up to three in an arm |
| lane3 | `src/ovl/st14/stage_objects.c:1349` | `func_80103810` | Same three calls as the st0e sibling |
| swfix | `src/ovl/st09/ground_objects.c:2504` | `func_8010E94C` | `func_800302E4`, `func_8010F8E8`; also a goto/label prevents proving a one-call bound |
| lane6 | `src/ovl/st03/forest_script_dialog.c:376` | `func_8010AA28` | `Sce_flag_test`, `func_8001DCD0`; switch conservatively counted |
| lane6 | `src/ovl/st03/forest_script_dialog.c:436` | `func_8010AB8C` | `Sce_flag_test`, `func_8001DCD0`; switch conservatively counted |
| lane6 | `src/ovl/st1a/ground_actors.c:1364` | `func_8010EB74` | `func_800302E4`, `func_8010FB10` |

Two further sites named in the r2 brief also retain multi-call R2 annotations,
but **do not give D7 after the requested guard restoration**. The r1 report's
claim that they were previously D7 was incorrect. Both read `*scale_word` in a
condition and then modify it in another statement, so they were clean before
r1 and are clean again now; R2 is not granted. They are included explicitly
for the orchestrator's annotation triage, rather than falsely reported as hits.

| Tree | File:line | Function | Result |
| --- | --- | --- | --- |
| lane3 | `src/ovl/st0e/switches_and_objects.c:1369` | `func_8010B9D0` | Multi-statement base; multi-call annotation remains for triage |
| lane3 | `src/ovl/st14/stage_objects.c:1477` | `func_80103B10` | Multi-statement base; multi-call annotation remains for triage |

The other annotated sites were checked too: lane3's two `Stg_obj_init_child`
sites and swfix st05 `func_801090AC` are clean through R2. swfix st11
`func_80101218` and lane6 st05 `func_8010CE38`, st0a `func_801029CC`, st0c
`func_801028DC`, st10 `func_80101F5C` are clean through the older multi-field
exemption; their pair macros name two distinct fields. Across the frozen
foreign trees, all 16 explicit D7 R2 annotations were inspected: six flagged,
two multi-statement bases, three newly accepted R2, five older exemptions.
No foreign code was changed.

### Reproduction and provenance

Archive `include`, `src/main`, `src/ovl`, `src/logo` and `config` from each input
commit above into a scratch root. Save `git show REV:tools/devicelint.py` as
`tools/before.py` or `tools/after.py` inside that root, then run there:

```sh
/home/chris/MML1-lane4/.venv/bin/python tools/before.py --tree src/main src/ovl src/logo > before.log 2>&1
/home/chris/MML1-lane4/.venv/bin/python tools/after.py --tree src/main src/ovl src/logo > after.log 2>&1
```

Before revision: `811d3b3dfb5bdb82d93dcf32eaad78eacd203fa3`; SHA256
`4d7f8c274eeb883a8cc223a574721a01b108df2d3e56bbc0b0322b5539a3983d`.
After revision: `4e57d2a9212b369e456f1e699fbbf6e37ad9555c`; SHA256
`302db0ca636c6873288b306dca166b0000f0e98c1ef70bf3293d862c2890ab8d`.
Count finding lines by `[Dn `, not process exit status. Compute additions and
removals from D7 `(file, line, function)` sets within each frozen tree.
Local evidence: `/tmp/m7-devr2-r2/census/{lane4,lane3,swfix,lane6}/{before,after}.log`,
`counts.json` (all sites and rule counts) and `snapshots.json` (360 input hashes
per tree; SHA256 `1ab0992665193b77acd8543e883e75b2fdadc2f21eb95ebebda7282773f40da6`).
The local reproduction driver is `/tmp/m7-devr2-r2/census.py`.

## One view of StgRec 0x308..0x30F

Keep lane6's **`StgArea308`**, declared in `include/ovl/stgrec.h:133` of the
lane6 input above. It already has four users, a named struct tag, and member
names matching `StgRec`'s offsets. Both views have exactly these same eight
bytes and signedness; this is a naming consolidation, not a layout change.

| Relative offset | StgRec offset | Retained field | swfix field to rename |
| --- | --- | --- | --- |
| 0x0 | 0x308 | `u16 f308` | `f0` |
| 0x2 | 0x30A | `u16 f30A` | `f2` |
| 0x4 | 0x30C | `s16 f30C` | `f4` |
| 0x6 | 0x30E | `s16 f30E` | `f6` |

Retain `typedef struct StgArea308 { ... } StgArea308;` and exactly one
`PS1_LAYOUT(StgArea308, 0x8);`. Existing lane6 users stay as they are:

| File under `src/ovl/` | Function |
| --- | --- |
| `st00/interactive_objects.c` | `func_80107060` |
| `st0e/ruins_actors.c` | `func_801019DC` |
| `st14/interactive_and_patrol_actors.c` | `func_801087E0` |
| `st1a/ground_actors.c` | `func_8010D124` |

At the second lane's merge, regardless of merge order:

1. Drop the duplicate `StgHalves308` typedef and its `PS1_LAYOUT` assertion
   (swfix header lines 653..662); retain the `StgArea308` declaration above.
2. In swfix's `src/ovl/st09/ground_objects.c`, `func_8010A68C`, and
   `src/ovl/st1d/interactive_object.c`, `func_80113788`, rename the local's declared
   type and cast from `StgHalves308` to `StgArea308`. Update the removed
   header's view documentation to describe the retained type if that prose
   is kept. The local name `grp` can stay.
3. For those view objects only, map `f0 → f308`, `f2 → f30A`, `f4 → f30C`,
   `f6 → f30E`. The actual store in both functions becomes
   `STG_SET_HALF_PAIR(grp->f30C, grp->f30E, 2, 0x48C)` instead of
   `STG_SET_HALF_PAIR(grp->f4, grp->f6, 2, 0x48C)`. Do not rename unrelated
   records' fields. The byte-offset cast and PS1-layout evidence stay intact.

The orchestrator applies and checks that merge rename. This task edits none
of these headers or users and makes no claim of having built the future merge.
