# m7-devr2 r1: D7 allowances and the 0x308 view

Tools-only work on lane4, 2026-11-11. BASE is the master merge
`811d3b3dfb5bdb82d93dcf32eaad78eacd203fa3`; lint implementation and tests are
`d3bcf06fb7bd2bdf2637d125ddbd04f3725147b8`. No game source or shared header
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
| Refused two or more occurrences / uses | `test_d7_r2_multiple_occurrences_do_not_get_exception`, `test_d7_raw_pointer_used_twice_after_the_call_stays_flagged` |
| Refused multiple calls, nested calls, call loop, unknown macro | `test_d7_r2_multiple_calls_still_flagged` |
| Cannot prove the exception after reassignment or without type information | `test_d7_r2_reassigned_pointer_does_not_get_exception`, `test_d7_r2_missing_type_information_still_flagged` |

## Whole-tree census

Each before/after pair uses identical frozen inputs: every C/header under
`src/main`, `src/ovl`, `src/logo`, every `include/` header, and
`config/symbols.us.*.txt`. All 360 inputs per tree were verified against the
listed commit's blobs. The symbol files matter to unrelated global-pair D16
checks, so both scripts must be under the snapshot's `tools/` directory.

| Worktree / input commit | All findings before → after | D7 before → after | D7 removed / added |
| --- | --- | --- | --- |
| lane4 `811d3b3dfb5bdb82d93dcf32eaad78eacd203fa3` | 584 → 935 | 0 → 351 | 0 / 351 |
| lane3 `73e10794598ca3ffe1a15e0cf3cbd2f602f781af` | 548 → 897 | 4 → 353 | 2 / 351 |
| swfix `7f60a5fd6d61a243fdc7a824e980c2bbd2fe3164` | 586 → 937 | 2 → 353 | 1 / 352 |
| lane6 `c7d083b35a3f003f5d5b155c0e85652c2deec4fb` | 587 → 941 | 3 → 357 | 0 / 354 |

All non-D7 counts are unchanged within each pair: D4=1, D10=1, D12=2, D15=6;
D16=574 except lane3=534. There are no findings of the other rules.
The increase is intentional detection coverage for the task's refused cases:
nested pointer casts no longer hide offset views, multiple-use raw/scalar or
single-field pointers no longer bypass D7, and initializer/indirect/unknown
macro calls are visible. These additional whole-tree findings are review
leads, not an authorization to change or demote those game functions here.
The range check for this tools-only task has zero game functions/findings.

The removed findings are lane3's st14 `Stg_obj_init_child`
(`text_801011D4.c:1420`, use 1441), its st0e sibling
(`text_80109094.c:1314`, use 1335), and swfix's st05 `func_801090AC`
(`text_801060D4.c:1802`, use 1822). Each has one call per path despite the
exclusive calls appearing more than once in the text.

Annotated-site results on those same inputs:

| Lane / site | Before → after | Reason |
| --- | --- | --- |
| lane3 rul111f: st14 `Stg_obj_init_child` (and st0e sibling) | D7 → clean | Real `u32` member, exact type, one call per path, one use |
| lane3: st14 `func_80103810`, `func_80103B10` (and st0e counterparts) | D7 → D7 | More than one intervening call |
| swfix rul111c: st05 `func_801090AC` | D7 → clean | Real `StgSub`, one call per path |
| swfix rul111c: st09 `func_8010E94C` | D7 → D7 | `func_800302E4` then `func_8010F8E8` |
| swfix rul111c: st11 `func_80101218` | clean → clean | Existing two-field exemption for `STG_GET_BYTE_PAIR_HALF`, not the new R2 exception |
| lane6 rul111e: st03 `func_8010AA28`, `func_8010AB8C`; st1a `func_8010EB74` | D7 → D7 | More than one intervening call |
| lane6 rul111e: st05 `func_8010CE38`; st0a `func_801029CC`, st0c `func_801028DC`, st10 `func_80101F5C` | clean → clean | Existing two-field exemption for `STG_GET_BYTE_PAIR_HALF`, not the new R2 exception |

Reproduce in a scratch directory, using each input commit above and each
version of the tool below. Archive `include`, `src/main`, `src/ovl`, `src/logo`
and `config` from that input commit; save `git show REV:tools/devicelint.py`
as `tools/before.py` or `tools/after.py` inside that archive, then from its root:

```sh
/home/chris/MML1-lane4/.venv/bin/python tools/before.py --tree src/main src/ovl src/logo > before.log 2>&1
/home/chris/MML1-lane4/.venv/bin/python tools/after.py --tree src/main src/ovl src/logo > after.log 2>&1
```

Before tool revision: BASE; SHA256
`4d7f8c274eeb883a8cc223a574721a01b108df2d3e56bbc0b0322b5539a3983d`.
After tool revision: `d3bcf06fb7bd2bdf2637d125ddbd04f3725147b8`; SHA256
`94e7526296d7d2dab4cc8a0e1f33a1c2f96469570b585f4b82b3f6326cb3fd23`.
Both census runs return 1 because they find existing issues. Count finding
lines by their `[Dn ` token, not a clean/fail exit code. Local evidence is in
`/tmp/m7-devr2-census/{lane4,lane3,swfix,lane6}/{before,after}.log` and
`counts.json`; `snapshots.json` contains the 360 input hashes per tree, SHA256
`1ab0992665193b77acd8543e883e75b2fdadc2f21eb95ebebda7282773f40da6`.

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
| `st00/text_80106B10.c` | `func_80107060` |
| `st0e/text_8010148C.c` | `func_801019DC` |
| `st14/text_80108290.c` | `func_801087E0` |
| `st1a/text_8010C530.c` | `func_8010D124` |

At the second lane's merge, regardless of merge order:

1. Drop the duplicate `StgHalves308` typedef and its `PS1_LAYOUT` assertion
   (swfix header lines 653..662); retain the `StgArea308` declaration above.
2. In swfix's `src/ovl/st09/text_8010A13C.c`, `func_8010A68C`, and
   `src/ovl/st1d/text_80113238.c`, `func_80113788`, rename the local's declared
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
