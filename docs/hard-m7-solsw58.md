# m7-solsw58 r1: bounded MATCHING retries

**0 promoted / 3 fresh misses / 13 untried new forms; all 16 entries measured.**
Base: `3c6943086`. Every pool entry is FUNCTIONAL in this checkout. All production
source and existing fixtures are restored unchanged. A baseline MATCH is not a
promotion: the two zeroes retain refused position self-stores.

Compiler settings are unchanged. The overlays use configured `-G0` / `-O2`;
`src/main/game_80017618.c` has its existing `-G0` file cut. Neither named D1
measure-first exception (`func_80018534`, `func_8001246C`) is in this pool, so
neither setting was measured. No permuter, farm test or local pc-test ran.

## New forms, in selection order

### st09 `func_80114A18` (836 B): typed position uses

Read `hard-m7-families13.md`, `hard-m7-stagefam4.md`, and prior solsw22/39
records first. Earlier scoped SVECTOR-only pointers and declaration permutations
were not replayed. New forms use real `StgPos *` pointers for both positions,
including the x/z separation calculations, and a separate `StgFx *` for the
allocator result. No oversized effect view is used for the actor's position.
These are distinct real vector fields and repeated typed vector arguments,
under the 10-26 typed-subrecord rule. The last form also uses the player's
position pointer for the original saved-position copy.

| Ordinary-build scratch form | Differing lines | Score | Built / target B |
| --- | ---: | ---: | ---: |
| Original body | 5 | 220 | 836 / 836 |
| Typed positions for call arguments and x/z deltas | 35 | 208 | 836 / 836 |
| Also restore the saved position through its typed pointer | 38 | 256 | 836 / 836 |
| Set both typed pointers before saving the player position | 35 | 208 | 836 / 836 |

No match. The typed forms change player/tail register allocation and use the
position bases for coordinate loads where the target uses the whole records.
Restored the original FUNCTIONAL body. Approximately 2 focused minutes.

### st05 `func_8012A16C` (572 B): direction bytes through their actual subrecords

Read `hard-m7-stagefam2.md`, `hard-m7-stageasmfam1.md`,
`hard-m7-stagerule1.md` and prior solsw17/25/42 records. Previous flag-width,
axis-cell, local-reuse and speed-cache forms were not replayed. New forms read
the existing direction bytes through `StgSubCC.pad0C[0..1]`: these are the same
record bytes +0xD8/+0xD9, within the real two-byte member array. The subrecord
pointers also serve the existing distance, speed and flag fields, so this is
not a manufactured second field use or an early one-use pointer.

| Ordinary-build scratch form | Differing lines | Score | Built / target B |
| --- | ---: | ---: | ---: |
| Original body | 22 | 340 | 572 / 572 |
| Own direction bytes through `cell->pad0C` | 22 | 340 | 572 / 572 |
| Both actors' direction bytes through their subrecords | 22 | 340 | 572 / 572 |
| Build the mask in own-actor and other-actor groups | 26 | 470 | 572 / 572 |

No improvement or match. The register allocation and multiply-result tail
remain different. Restored the original body. Approximately 1 focused minute.

### st05 `func_8011D1E0` (928 B): complete movement-tail type

Read `hard.md` (m7-card-t9zp), `hard-m7-stageasm53.md`, and prior solsw17/25/42
records. Previous angle-copy, absolute-gap, alternate-angle and duplicated-arm
forms were not replayed. New file-local scratch type covers the actual tail at
+0x440: flags +0, countdown +4, start vector +0xB8, target vector +0xC0,
mode +0xE8, current index +0xED and wanted index +0xEE. The vector fourth
halfwords are their stored headings. `PS1_LAYOUT` fixes the tail at 0xF0 bytes;
no extra read, call, stack gap or scheduling boundary is introduced.

| Ordinary-build scratch form | Differing lines | Score | Built / target B |
| --- | ---: | ---: | ---: |
| Original body | 77 | 2230 | 920 / 928 |
| Complete typed movement tail | 77 | 2230 | 920 / 928 |
| Case 1: initialize target/vector heading before start/vector heading | 95 | 2780 | 920 / 928 |

The second trial reorders independent stores to the two distinct vectors,
under the 11-01/11-02 field-order rulings. Neither form matches. The original
angle-copy and branch-tail allocation remain different. Restored the original
body and removed the scratch type. Approximately 1 focused minute.

## Entry census and prior-only exclusions

Entry figures use `tools/diff.py FUNC --unit UNIT --nonmatching` with the
configured compiler, compared against fresh expected objects. These differ
from the ordinary-build scratch figures above because other guarded functions
in the same translation unit also become C. Scratch trials enable only the
selected body and use `-G 0 --by-name`; relocation-display differences are not
treated as byte-identity evidence. Every scratch edit is restored in a finally
block. Shared setup/history work is excluded from focused minutes above.

| Unit / function | Entry lines / score; built:target B | Result / prior boundary |
| --- | --- | --- |
| st05 `func_80122764` | MATCH; 244:244 | Untried: D2 position self-stores; devsweep1, stagefam4, prior solsw17/42. |
| st09 `func_80113878` | MATCH; 244:244 | Untried: same D2 family; stagefam4, prior solsw22/39. |
| st05 `func_8011CC64` | 1 / 5; 440:440 | Untried: prior solsw17's exact typed tail still copies an unwritten position.w through PS1_RESIDUE. Explicit initialization loses the match; unresolved policy is not inferred. |
| st05 `func_80121770` | 3 / 110; 312:308 | Untried: callee consumes all eight probe bytes; fourth-halfword initialization cannot be dropped. Whole-vector and fourth-halfword copies already tried; stagefam2, retry7b, prior solsw42. |
| st09 `func_80114A18` | 3 / 210; 836:836 | Fresh miss above; families13, prior solsw39. |
| st05 `func_8011CE1C` | 5 / 25; 368:368 | Untried: refused raw stores followed by shifted readbacks; honest motion view already measured. devsweep3, stagesingle1, prior solsw17/42. |
| st05 `func_8011B0B4` | 20 / 440; 788:792 | Untried: parked state-5 constant; independent store orders, real-array motion and consumed-local reuse already tried after removing it. retry7a, prior solsw17/25/42. |
| st05 `func_8012A16C` | 25 / 355; 572:572 | Fresh miss above; stagefam2, stageasmfam1, prior solsw25/42. |
| st05 `func_8011B534` | 27 / 330; 956:956 | Untried: direction-byte store versus heading-load schedule. Typed cycle, complete turning arms and consumed-value reuse already tried; stagesingle1, stageasm49, prior solsw25/42. |
| st03 `func_80100BF8` | 37 / 1132; 728:724 | Untried: extra argument to void callee is explicitly refused; scalar-for-array alias is refused. card-t9zx, stagesingle1, prior solsw22. |
| st05 `func_80123878` | 45 / 1957; 436:424 | Untried: typed route, narrow heading, reload and shared-tail forms already tried. No new single-sibling frame evidence; stagefam5, prior solsw17/42. |
| main `func_8001DA8C` | 50 / 1546; 584:580 | Untried: indexed/base-first mask, named-constant combination and call-tail forms already tried. Uninitialized-local result remains refused; swfix21, mainretry3, prior solsw26/39. |
| st13 `func_80110E1C` | 50 / 1073; 440:472 | Untried: zero-register cancelling arithmetic and case-20 carry temp remain refused. retry10b, prior solsw34. |
| st05 `func_801214A0` | 59 / 2175; 716:720 | Untried: unused original 32-byte frame has no established single relevant covering sibling. No pad or compiler workaround; stagefam2, stageasmfam1, prior solsw42. |
| st05 `func_8011D1E0` | 73 / 2210; 920:928 | Fresh miss above; hard.md, stageasm53, prior solsw42. |
| st05 `func_8012478C` | 76 / 4181; 728:772 | Untried: F272 frame/scheduling gap, no one original related sibling covering it. stagebig1, stagefam5, prior solsw42. |

## Exact families outside the pool

Fresh `tools/families.py --json` inventory; every other member below is untouched.
No form matched, so no family port or naming pass was triggered.

| Bytes | Pool members | Other members |
| ---: | --- | --- |
| 244 | st05 `func_80122764`, st09 `func_80113878` | st00 `func_80110070`, st06 `func_8011DEA8`, st0a `func_80112638`, st0b `func_80111558`, st13 `func_80102C7C`, st14 `func_801107AC`, shl_05 `func_800D935C` |
| 308 | st05 `func_80121770` | st06 `func_8011CEB4`, st08 `func_8010A418` |
| 424 | st05 `func_80123878` | st03 `func_8011137C`, st06 `func_8011FC94`, st08 `func_8010B0A0`, st0c `func_80109974`, st12 `func_80106F28`, st19 `func_8010B64C`, st1b `func_8010A380` |
| 472 | st13 `func_80110E1C` | st03 `Stg_intro_step`, st08 `func_80108D18`, st10 `Stg_intro_step`, st12 `func_80105DA0`, st1b `Stg_intro_step` |
| 572 | st05 `func_8012A16C` | st06 `func_8011A59C`, st08 `func_8010F6C4` |
| 720 | st05 `func_801214A0` | st06 `func_8011CBE4`, st08 `func_8010A148` |
| 772 | st05 `func_8012478C` | st03 `func_801125F8`, st0e `func_8010714C`, st14 `func_801115E0`, st1a `func_80120950` |
| 836 | st09 `func_80114A18` | st00 `func_8011085C` |

## Measurement setup and questions

`make expected` supplied initially absent expected objects. Inside the sandbox,
the scratch pipeline fails before producing scores (MASPSX reports no stdin,
then `FileNotFoundError: '-G0'`). Those failures are not measurements. Successful
probes and byte-identity checks use approved outside-sandbox execution of the
unchanged compiler pipeline. No compiler or host setting was changed.

No new ruling question. The previously recorded `func_8011CC64` PS1_RESIDUE
question remains unresolved; its old typed-tail form was neither repeated nor
promoted. Existing FUNCTIONAL fixtures and their registrations remain unchanged
and were not run, as this task delegates suites to the orchestrator.
