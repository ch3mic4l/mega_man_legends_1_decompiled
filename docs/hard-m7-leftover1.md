# m7-leftover1 r1: FUNCTIONAL and ASM leftovers in shl_03..shl_0d, support, st1b, st1c, logo

Step 0 census at merge `3907fccf3` (master `cba317558`), before any code change. Pool: every FUNCTIONAL or plain ASM
function of the nine units that belongs to no family of two or more copies (`tools/families.py --json`, matched by unit and
name). Lines off and bytes from `tools/diff.py FUNC --unit UNIT --nonmatching` (built / expected B). "Earlier rounds" from
`git grep -n FUNC -- docs/`. Overlays and LOGO build at -G0 (no flag changes in this task).

Excluded as family members (not in the pool): shl_05 `func_800D935C` (9 copies), st1b `func_8010A380` (8), st1b
`func_80107DCC` (6), st1c `func_801010C0` (18). st1b and st1c have no other leftovers.

| overlay | function | bytes | lines off | earlier rounds | permuter run | in / excluded |
|---|---|---:|---:|---|:-:|---|
| support | `func_801D9388` | 380 / 380 | 0 (device C) | devsweep2 (D10 early read + parked constant); stageasm54 (natural constants 37 lines / 388 B; walked records 40 / 396 B) | n | in: 2026-11-01 rulings "array-walking pointer cursor" and "independent store order" are new angles on the direction indexing |
| logo | `Logo_movie_upload` | 176 / 176 | 0 (device C) | devsweep1 (D4 parked constant `one`; plain form 2 lines off) | y | in, short look only: no ruling allows a parked constant; a different natural form of `1 - parity` is the only angle |
| support | `func_801D8490` | 148 / 148 | 8 | swfix13/15/18 (addPrims operands built in swapped a0/a1 order) | y (45 min, best 115) | in: 2026-11-01 empty-paren call / prototype angle on the `addPrims` call |
| shl_04 | `func_800D8894` | 356 / 356 | 12 | stageasm26 (removed isolated pad); D5 frame pad | n | in: only frame offsets differ; check whether the 10-25 shared-sibling-slot ruling applies (shl_04 `func_800D8AE4` has the same pad) |
| logo | `func_80011940` | 292 (ASM; record best 288) | 18 (record) | docs/hard.md (volatile `D_80059BC8`, address re-formed before each of three calls) | y (two runs, best 750) | in: low; volatile is a device, needs a natural reload form |
| shl_0d | `func_800D8988` | 212 / 228 | 19 | review r1 (D7 `arg0 + 0xBC` pointer kept only for a saved register) | n | in: typed sub-record pointer ruling (2+ field uses) to re-check |
| shl_04 | `func_800D8AE4` | 352 / 352 | 37 | stageasm26 (typed views, removed pad); frame offset 0x60 vs 0x48 | n | in: same frame question as `func_800D8894` |
| shl_06 | `func_800D8A6C` | 464 / 448 | 40 | stageasm54 (frame and store scheduling remain) | n | in: store-order ruling |
| shl_03 | `func_800D8A7C` | 504 / 496 | 45 | stageasm26/54 (frame, branch and store scheduling remain) | n | in: store-order ruling |
| shl_06 | `func_800D8854` | 544 / 536 | 50 | stageasm26/54 (frame offsets and scalar aim remain); shl_02 sibling now MATCHING | n | in: shl_02 sibling form + store-order ruling |
| shl_05 | `func_800D8928` | 564 / 616 | 51 | stageasm26/54 (D2 cancelling flag op; frame matches, store scheduling and table reloads differ) | y (best 180) | in: store-order ruling |
| shl_0d | `func_800D8D08` | 804 / 776 | 78 | stageasm26; sweep97 permuter (best 795) | y | in: ranked late |
| support | `func_801DA7DC` | 688 / 892 | 210 | swfix15 (best natural C 129 lines with an explicit primitive rewrite) | n | in: ranked late, not expected within the 3 h box |
| support | `func_801D9C74` | 2784 / 2920 | 634 | swfix (FUNCTIONAL-first, 2.9 KB) | n | in: ranked last, not expected within the 3 h box |
| logo | `func_80011DA8` | 480 (ASM) | n/a | docs/hard.md (matches only with a type pun on the state words 0x80059C50 / 0x80059C54) | n | excluded: overlapping-view device, no 2026-11-01 ruling allows it |

## Results

(filled in per function below as the round goes)
