# m7-solsw61 r1: bounded MATCHING retries

Base: `3c69430867bcdab6420bfcbf159948317a40d3cb`, branch `solsw61`.
Result: **0 promoted / 3 fresh misses / 13 measured and history-screened without a fresh form**.
The two ASM functions remain ASM; the fourteen FUNCTIONAL functions retain their original bodies and fixtures.
All temporary production-source edits were restored exactly. No compiler setting, shared declaration,
claim, symbol, fixture or source file outside the pool changed. No permuter, farm test or local PC test ran.

## Measurement conditions

`make expected` supplied the initially absent expected objects. All sixteen entries were measured
with `tools/diff.py FUNC --unit UNIT --nonmatching`, at the configured overlay `-O2 -G0` settings.
An ASM-side result compares assembly, not a C implementation. In particular, the initial A59C MATCH
and CBE4 seven-line relocation difference are not C conversion results.
The sandboxed legacy compiler produced no assembly; successful measurements used the approved
outside-sandbox compiler path. Those setup failures are excluded from all figures.

Fresh probes compile only the selected body as ordinary C, retaining the other FUNCTIONAL bodies'
assembly, using `tools/diff.py FUNC --unit UNIT -G 0 --by-name`. Source edits make the linked ELF
stale, so these are explicitly by-name measurements, never linked byte-identity claims.
Each candidate is compared with its control in the same mode. Two invalid pointer-probe preparations
were corrected before measurement; they are not source-form results.

The main-only D1 measurement approvals for `func_80018534` and `func_8001246C` do not apply:
neither function nor any main file belongs to this pool. No setting was measured or changed.

## Priority miss: st06 func_8011A59C (572 B)

Approximately 5 active minutes, excluding shared setup and checks.
Prior evidence: `hard-m7-families12.md`, `hard-m7-stageasm3.md`, `hard-m7-stagefam2.md`,
`hard-m7-stageasmfam1.md`, and prior solsw25/42/45/47 hard logs.
The current st05 `func_8012A16C` body was used only as a family-seed control, not claimed as a new form.
Previously logged direction-width, axis-cell, speed/separation reuse and product-narrowing forms
were not replayed as fresh attempts. No padding, cancelling operation or fake pointer use was added.

| Form | By-name lines / score | Built / expected B |
| --- | ---: | ---: |
| Current family seed | 22 / 340 | 572 / 572 |
| Initialize the two typed views at their first field access | 57 / 770 | 564 / 572 |
| Complete near/far arms, each with its target-speed clamp and mask-0x02 update | 57 / 1775 | 604 / 572 |

The first new form keeps declarations C89-compatible and performs the view assignments immediately
before their first real accesses. The second applies the 11-02 complete-arm duplication ruling;
the near arm retains the mask-0x04 update and target reset after its mask-0x02 update.
Both preserve the existing nearest-distance guard and final distance store. Neither matches.
The seed's remaining differences include the cell/base register rotation, extra product move and
last speed-load order. Best measured C remains the 22-line control; original ASM restored.

## Priority miss: st06 func_8011CBE4 (720 B)

Approximately 3 active minutes. Prior: `hard-m7-families9.md`, `hard-m7-stageasm3.md`,
`hard-m7-stageasmfam1.md`, and prior solsw42/45.
The current st05 `func_801214A0` body is the seed control. The already-logged sequential
x/z distance and early z-position snapshot forms were not repeated.

| Form | By-name lines / score | Built / expected B |
| --- | ---: | ---: |
| Current family seed | 59 / 2175 | 716 / 720 |
| Existing real StgSubCC fields for route address, index, flags, target speed and distance | 59 / 2175 | 716 / 720 |
| Reuse consumed route-mode value as the subsequent acceleration limit | 80 / 3745 | 716 / 720 |

The typed view has several distinct actual fields, satisfying the 10-26 sub-record rule; no extra
access was manufactured. The reuse follows the 11-02 disjoint-lifetime rule: every route-mode read
finishes before the acceleration-limit assignment. It introduces no carried load across a store.
All three drafts naturally allocate the original 0x20 frame, without a frame-gap local. Thus the
older frame-only exclusion is not the whole current boundary: initial load/register choices,
absolute-distance scheduling and branch tails still differ. No match; original ASM restored.

## Fresh miss: st06 func_8011EEBC (760 B)

Approximately 2 active minutes. Prior: `hard-m7-stagesingle1.md` row 56/r6,
`hard-m7-retry7b.md`, `hard-ptrorder.md`'s function entry, and prior solsw22/35/45.
No parked 0xF mask was introduced: the target does not keep that constant in a dedicated register.
The existing hit sub-record type was included in each ordinary-context probe.

| Form | By-name lines / score | Built / expected B |
| --- | ---: | ---: |
| Unchanged body, ordinary-context control | 4 / 310 | 756 / 760 |
| Signed shift for the height's bits 8..11, removing the unsigned halfword cast | 10 / 355 | 756 / 760 |
| Reuse consumed damage local for the signed z-offset shift | 8 / 345 | 756 / 760 |

For the first new form, masking bits 8..11 gives the same result for either signed or unsigned
halfword right shift. The second applies the 11-02 consumed-value reuse rule: damage is dead
before the random-offset path, and the assigned value is consumed by the next offset expression.
Neither improves the control. The target's signed-halfword shift pair and register selection remain
unresolved. Original FUNCTIONAL body and fixture retained.

## Complete pool census and unchanged boundaries

Initial figures below are whole-unit NON_MATCHING measurements with the fresh linked ELF.
A MATCH can still contain a refused device. Zero fresh-form minutes means scored and history-screened,
not omitted from the census. Every code body remains at base commit `3c69430867bcdab6420bfcbf159948317a40d3cb`.

| Function / unit | Initial lines / score; built / expected B | Result / fresh minutes | Boundary and earlier evidence |
| --- | --- | --- | --- |
| func_8011A59C / st06 | ASM; seed 22 / 340; 572 / 572 | miss / 5 | Two fresh forms above; remains ASM. |
| func_8011CBE4 / st06 | ASM; seed 59 / 2175; 716 / 720 | miss / 3 | Typed route fields and disjoint-value reuse miss; remains ASM. |
| func_8011C0CC / st06 | 8 / 50; 224 / 224 | untried / 0 | Index/object saved-register swap. Real four-pair record, table cursor, loop index, UV reuse and independent packet-store forms already tried. No new form selected. `hard-m7-stagefam6.md`, `hard-m7-families15.md`, prior solsw3/13/21/35/45/47. |
| func_8011CEB4 / st06 | 21 / 780; 304 / 308 | untried / 0 | Ground-height callee copies all eight probe bytes; omitting its fourth halfword is invalid. Whole-copy/pad-value probes already logged. `hard-m7-stagefam2.md`, `hard-m7-stageasm3.md`, prior solsw22/45. |
| func_8011DEA8 / st06 | MATCH; 244 / 244 | untried / 0 | Position self-stores remain D2; the non-const reused-mask ruling does not authorize them. `hard-m7-stagefam4.md`, prior solsw22/45/49/50. |
| func_8011EEBC / st06 | 6 / 320; 756 / 760 | miss / 2 | Two new random-offset forms above; signed shift/register mismatch remains. |
| func_8011FC94 / st06 | 30 / 1493; 420 / 424 | untried / 0 | Narrow heading, typed route, shared arrival/tail and reload forms already tried; frame and facing/heading schedules remain. `hard-m7-stagefam5.md`, prior solsw45. |
| func_80116104 / st09 | MATCH; 220 / 220 | untried / 0 | Early CC address serves one D4 access across a call; D7 remains refused. `hard-m7-stagefam2.md`, prior solsw47. |
| func_801161E0 / st09 | MATCH; 268 / 268 | untried / 0 | Early CC address serves only EC flags across calls; no second honest field use. `hard-m7-stagefam2.md`, prior solsw47. |
| func_8011661C / st09 | MATCH; 168 / 168 | untried / 0 | Repeated D6 reads count as one distinct field under the 11-02 ruling; old early-pointer form stays FUNCTIONAL. `hard-m7-stagefam2.md`, prior solsw47. |
| Stg_intro_step / st03 | 50 / 1073; 440 / 472 | untried / 0 | Always-zero turn arithmetic is not the reused-mask exception. `hard-m7-stagefam5.md`, `hard-m7-retry10b.md`, prior solsw47/53/54. |
| func_8011137C / st03 | 25 / 1213; 428 / 424 | untried / 0 | Typed route/narrow heading/reload/tail forms already tried. Prior solsw54 inspected actual route siblings: neither original 0x28 frame covers the gap from this original 0x48 frame. No union of sibling slots. `hard-m7-stagefam5.md`, prior solsw54. |
| func_80111458 / st19 | 10 / 725; 256 / 268 | untried / 0 | Field reload versus global-store scheduling remains; raw-offset reload/range-test devices refused. Complete switch-arm duplication already misses. `hard-m7-stageasm41.md`, prior solsw13/24/42. |
| func_80111B1C / st19 | 23 / 1115; 236 / 236 | untried / 0 | Typed rows/cursors, store orders, chained sentinels and index/flag reuse already miss; no empty reload barrier. `hard-m7-stageasm4.md`, prior solsw13/24/42. |
| func_80101420 / st05 | MATCH; 712 / 712 | untried / 0 | Interior player-mode pointer and PS1 residue remain; real full-player/defined-fourth-word forms already miss. `hard-m7-devsweep2.md`, `hard-m7-stageasm49.md`, `hard-m7-stagesingle1.md`, prior solsw29. |
| Stg_intro_step / st1b | 50 / 1073; 440 / 472 | untried / 0 | Same always-zero turn-arithmetic family as owned st03 F060; current rulings do not permit it. `hard-m7-stagefam5.md`, `hard-m7-retry10b.md`, prior solsw47. |

## Exact families and ownership

`tools/families.py --json` was run against this tree. No unsuccessful form was ported.
All members below outside the pool remained untouched; no exact family was reported for the other entries.

| Family B | Pool members | Other members |
| --- | --- | --- |
| 572 | st06 func_8011A59C | st05 func_8012A16C; st08 func_8010F6C4 |
| 720 | st06 func_8011CBE4 | st05 func_801214A0; st08 func_8010A148 |
| 224 | st06 func_8011C0CC | st0b func_8010F3B8; st10 func_8010A584; st17 func_801105F8; st19 func_80109A38 |
| 308 | st06 func_8011CEB4 | st05 func_80121770; st08 func_8010A418 |
| 244 | st06 func_8011DEA8 | st00 func_80110070; st05 func_80122764; st09 func_80113878; st0a func_80112638; st0b func_80111558; st13 func_80102C7C; st14 func_801107AC; shl_05 func_800D935C |
| 424 | st03 func_8011137C; st06 func_8011FC94 | st05 func_80123878; st08 func_8010B0A0; st0c func_80109974; st12 func_80106F28; st19 func_8010B64C; st1b func_8010A380 |
| 472 | st03 Stg_intro_step; st1b Stg_intro_step | st08 func_80108D18; st10 Stg_intro_step; st12 func_80105DA0; st13 func_80110E1C |
| 220 | st09 Stg_start_hit_knockback | st0e Stg_start_hit_knockback; st13 func_80103B44 |
| 268 | st09 func_801161E0 | st0e func_8010645C; st13 func_80103C20 |
| 168 | st09 Stg_leaper_turn_back_step | st0e Stg_leaper_turn_back_step; st13 Stg_leaper_turn_back_step |

No new ruling question is required: no unapproved form is retained as MATCHING.
Conversion trials ended at 01:42 PST, before the 03:35 cutoff; remaining forms are exhausted or excluded
by the cited history/rulings. No naming change is due because no function was promoted.
