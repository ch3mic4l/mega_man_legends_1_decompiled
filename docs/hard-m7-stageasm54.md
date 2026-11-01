# m7-stageasm54 r1: unowned overlay FUNCTIONAL retries

Step 0 measured before any follow-up code edit, at merge `ee95f50d9`. Master merge passed `make check` and `make pc-check` before follow-up work. All builds use the configured overlay -G0. `tools/diff.py FUNC --unit UNIT --nonmatching`, `tools/dupes.py --list`, and `tools/families.py --json` supplied the baseline and family membership; master source forms were inspected for the matching-copy exception. Symbol sizes come from the expected ELF and nonmatching diff. No compiler flag was changed.

| Function | Overlay | Start lines | Built / expected B | Latest hard record and prior attempt | Excluded? |
|---|---|---:|---:|---|---|
| `func_801019EC` | st12 | 56 | 312 / 284 | stageasm46 inventory; stageasm26 typed matrices/extents, removed frame area: 56 lines | no; no active foreign exact family or support D1 entry found |
| `func_801027E0` | st12 | 22 | 352 / 364 | hard-m7-stageasm46.md: active family excluded; no retry | yes: st04/st05/st08/st0c/st0d/st10/st11/st13/st1a: master st0c/st1a MATCHING forms retain single-use saved tail pointer (D7), cannot port device |
| `func_80105DA0` | st12 | 50 | 440 / 472 | hard-m7-stageasm46.md: active family excluded; no retry | yes: st08 80108D18, st10 80109074, st13 80110E1C: none MATCHING on master |
| `func_80106F28` | st12 | 44 | 436 / 424 | hard-m7-stageasm46.md: active family excluded; no retry | yes: st05 80123878, st08 8010B0A0, st0c 80109974: none MATCHING on master |
| `func_80107DCC` | st1b | 50 | 440 / 472 | hard-m7-stageasm46.md: active family excluded; no retry | yes: same family as st12 80105DA0 |
| `func_8010A380` | st1b | 44 | 436 / 424 | hard-m7-stageasm46.md: active family excluded; no retry | yes: same family as st12 80106F28 |
| `func_801010C0` | st1c | 22 | 352 / 364 | hard-m7-stageasm46.md: active family excluded; no retry | yes: same random-state family as st12 801027E0; master forms retain D7 |
| `func_800D8854` | shl_02 | 101 | 1204 / 1016 | stageasm46 inventory; stageasm26 typed matrix and wrapped products; no setup-order device | no; no active foreign exact family or support D1 entry found |
| `func_800D8A7C` | shl_03 | 74 | 624 / 496 | stageasm46 inventory; stageasm26 typed copy/wrapping, removed frame pad | no; no active foreign exact family or support D1 entry found |
| `func_800D8894` | shl_04 | 12 | 356 / 356 | stageasm46 inventory; stageasm26 removed isolated frame pad | no; no active foreign exact family or support D1 entry found |
| `func_800D8AE4` | shl_04 | 37 | 352 / 352 | stageasm46 inventory; stageasm26 typed views/wrapping, removed frame pad | no; no active foreign exact family or support D1 entry found |
| `func_800D8928` | shl_05 | 194 | 824 / 616 | stageasm46 inventory; stageasm26 defined record views, removed cancelling flag operation | no; no active foreign exact family or support D1 entry found |
| `func_800D935C` | shl_05 | 38 | 220 / 244 | hard-m7-stageasm46.md: active family excluded; no retry | yes: st05 80122764, st09 80113878, st13 80102C7C: none MATCHING on master |
| `func_800D8854` | shl_06 | 56 | 544 / 536 | stageasm46 inventory; stageasm26 typed extents, removed frame pad, preserves RNG order | no; no active foreign exact family or support D1 entry found |
| `func_800D8A6C` | shl_06 | 74 | 580 / 448 | stageasm46 inventory; stageasm26 typed extents/copy/wrapping, removed frame pad | no; no active foreign exact family or support D1 entry found |
| `func_800D8D14` | shl_0b | 12 | 328 / 336 | stageasm46 inventory; stageasm26 removed timer scheduling; farmhits25 already searched (no repeat) | no; no active foreign exact family or support D1 entry found |
| `func_801D8490` | support | 8 | 148 / 148 | hard-m7-farmhits25.md; swfix13/15 natural index/order forms; 45 min permuter no hit (no repeat) | no; no active foreign exact family or support D1 entry found |
| `func_801D9388` | support | 0 | 380 / 380 | hard-m7-farmhits22.md; devsweep2 D10 early read, parked constant; no fixture | no; no active foreign exact family or support D1 entry found |
| `func_801D9C74` | support | 640 | 2444 / 2920 | hard-m7-farmhits22.md; swfix15 helper form; ptrorder structured state/tag probes, no permuter | no; no active foreign exact family or support D1 entry found |
| `func_801DA7DC` | support | 213 | 632 / 892 | hard-m7-farmhits22.md; swfix15 explicit primitive rewrite 141/129 lines, two-quad loop worse; prior permuters no valid hit | no; no active foreign exact family or support D1 entry found |
| `func_80101CC0` | st02 | 28 | 792 / 792 | hard-m7-stageasm51.md; natural body 28 lines, synthetic fixture rejected zero a2 assumption (580 failures); no fixture retained | no; no active foreign exact family or support D1 entry found |

## Conditional pool 3

At merged master, st05 8012A16C/8012114C/801214A0 are FUNCTIONAL and 801218A4 is ASM; st08 8010F6C4/80109DF4/8010A148/8010A54C and st09 8010C4A4/8010C8BC are ASM. Thus st06 8011A59C/8011C890/8011CBE4/8011CFE8 and st0e 80103CDC/801040F4 remain untouched.

## Retry results

| Function / overlay | Start -> end lines | Form | End built / expected B | Result |
|---|---:|---|---:|---|
| `Shl_update_timed_effect` (800D8D14) / shl_0b | 12 -> 0 | MATCHING | 336 / 336 | Actual embedded `ShlFxTail` at +0xCC; saved typed pointer serves the tint and wrapped lifetime accesses. Else-local pointer was 12 lines / 340 B, before-call pointer is exact. Existing assembly fixture: 1,120 checks. No repeated permuter. |
| `func_801D9388` / support | 0 -> 0 | FUNCTIONAL | 380 / 380 | Added independent 144-check fixture first, with all 53 calls snapshotted and callee effects that force reloads; increment-by-two mutant fails. Natural constants, late selection read and real direction symbol: 37 lines, 388 B; walked records: 40 / 396 B. Neither retained. Removing the initial key write changes what flag callbacks observe and was rejected. Existing parked constant and cross-object direction indexing prevent promotion. |
| `func_800D8894` / shl_04 | 12 -> 12 | FUNCTIONAL | 356 / 356 | Remaining differences are frame offsets. A word timer was 21 / 352 B, unsigned-halfword timer 20 / 356 B; merged guards remained 12 / 356 B. No frame pad added; no body change. |
| `func_801019EC` / st12 | 56 -> 23 | FUNCTIONAL | 284 / 284 | Initialize the real matrix union through eight words, including its padding, then pass its matrix member to the real callees. Byte-clear loops caused the extra code. Existing assembly fixture checks both whole matrices, call order and handler dispatch. Frame offsets and store scheduling remain different; removing the state-2 arm was worse (37 / 288 B). |
| `func_800D8A7C` / shl_03 | 74 -> 45 | FUNCTIONAL | 504 / 496 | Real `StgMove` history copies and a position union with an actual four-halfword array replace byte-copy loops and the temporary impact coordinate array. Named components are also used to update the position; no address-only view. Existing fixture: 622 checks, all branches and call order; history-copy mutant fails. Frame, branch and store scheduling remain different. Inline position view was 48 / 492 B; sharing the free tail 57 / 516 B. |
| `func_800D8A6C` / shl_06 | 74 -> 40 | FUNCTIONAL | 464 / 448 | Real motion-history copies, typed display-position stores and inline record arguments remove copy loops and an extra saved alias. Existing fixture: 432 checks, all branches/call order; history-copy mutant fails. Frame and store scheduling remain different; split table access preserves the true one-word first object extent. No cross-object array view. |
| `Shl_initialize_aimed_shot` (800D8854) / shl_02 | 101 -> 0 | MATCHING | 1016 / 1016 | Calls the real matrix callees on the complete embedded matrix, with typed motion-history copies. Existing independent fixture strengthened to check each matrix argument points into the record: 290 checks. Matrix-only probe was 50 / 1012 B. Historical flags-first/table-last setup order was initially overlooked; the retained form initializes the state and table before enabling flags and still matches. No permuter. |
| `func_800D8928` / shl_05 | 194 -> 51 | FUNCTIONAL | 564 / 616 | Passes the actual fixed-point and position arrays within the motion record to both conversions, replacing temporary copies; typed display stores retain the actual object extent. Strengthened independent fixture: 432 checks, including the four record argument addresses; velocity-shift mutant fails. Frame matches; store scheduling and table reloads differ. |
| `func_800D8854` / shl_06 | 56 -> 50 | FUNCTIONAL | 544 / 536 | Compute the signed random spread before reloading and adding the record heading, consistently in all six spawn arms. This preserves callback-visible reloads and RNG/allocation order. Existing fixture covers levels, allocation masks and callback changes; spread-offset mutant fails. Grouped inline expression was worse (62 / 544 B). Frame offsets and scalar aim remain different; no pad added. |
