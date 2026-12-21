# m7-remb1f r1: farmhits remainder batch

2026-11-11. Task mml-m7-remb1f-r1. BASE `449b26535216cef74de9ecbe1cbebaf14583813a` (clean `git merge --no-ff master`). All ten rows were still FUNCTIONAL after the merge. Three promoted; six regalloc cases unchanged; one H0 skip. Manual trials stayed within the 25-minute per-function limit.

Carry Q1 (2026-11-11): “a store written ahead of independent stores that the asm makes first, when the asm loads its value before those stores and that load cannot move above them (a may-alias read by the cc1 rule).” The statement order preserves the asm's load dependencies without carry temps.

Pair terms: “Both fields on the same base, adjacent, the pair aligned”; computed-pair amendment (2026-11-10): “the two fields and the value as arguments; one word store on PS1, two plain stores of the halves on PC.” No MATRIX-padding store. The class-d rows have no blanket device exemption: plain defined C and real allocation extents remain required. A typed view must use at least two honest fields; a new shared-header layout is outside this task.

| ID | Function | Fresh baseline | Result / bounded work |
|---|---|---|---|
| 198 | st0d `func_80104C9C` | Guarded C MATCH, 676/676 B | Q1: `camera_entry+6` may alias camera globals; plain `D_800C356A` assignment before independent byte stores. Promoted, linked MATCH. `995d9b2dd`; naming `765c617f2`. |
| 203 | st0d `func_8010A670` | 8 lines, 220/216 B, score 290 | Q1: rec/child bases may alias; asm loads f00 before child f03 and f38.y before child +09/+0B/+44. Temp-free first assignments MATCH, 216 B; existing computed f44/f46 pair retained. `336347da1`; naming `765c617f2`. |
| 75 | st05 `func_8012916C` | Guarded C MATCH, 216/216 B | Q1 removes f00 carry; computed child f44/f46 pair and constant parent pos.z/pos.w pair, actual f1C..f34 scalar stores. No MATRIX-padding store. Promoted, linked MATCH, 216 B. `963ef6fe0`; naming `79f48ff82`. |
| 202 | st0d `func_80109944` | Guarded C MATCH, 244/244 B | SKIP: H0 gate. Current header has s32 f70 and only u8 f74; +74 word clear needs +75..+77 real fields. No header change, no partial promotion; source unchanged. |
| 105 | st06 `func_8011C890` | 6 lines, 456/456 B, score 80 | Same sub->dir a0/v1 reload residual. Single authorized farm permuter c55ixm51 / j1053 completed, 8 cores/1800 s/NFS: best score 60, no zero-score result. No returned form adopted; source and fixture unchanged. |
| 166 | st0b `func_801048FC` | 6 lines, 2076/2076 B, score 40 | Complete actor/tail allocation retained. One bounded natural reverse do-loop plus plain toggle ternary: 19 lines, 2064/2076 B, score 835. Restored byte-for-byte; no second farm. |
| 168 | st0b `func_80105DF4` | 23 lines, 752/748 B, score 810 | Far after baseline/domain audit: preserve the full turret block and PS1_P unbounded-index address domain. No bounded array substituted, no new legal hypothesis, no farm. Unchanged FUNCTIONAL. |
| 62 | st05 `func_8011B534` | 27 lines, 956/956 B, score 330 | Baseline and prior-case audit (docs/hard.md state-handler entry). Remainder is f56 scheduling; no new ruling fits. Do/while boundary, cancel-step and -1 scheduling temp stay refused. No repeated exhausted search; unchanged FUNCTIONAL. |
| 65 | st05 `func_8011DE74` | 13 lines, 352/352 B, score 65 | Honest two-field +520/+524 tail view remeasured: 17 lines, 364/352 B, score 380. Restored byte-for-byte. No invented one-field alias or unauthorized header fields; unchanged FUNCTIONAL. |
| 69 | st05 `func_8012114C` | 10 lines, 456/456 B, score 100 | Existing typed CC-cell form; prior search exhausted. No new legal shape identified, no repeated farm. Unchanged FUNCTIONAL. |

## Completed bounded farm result

Only permuter run: `.venv/bin/python /tmp/m7-remb1f-r1/farm.py func_8011C890 --unit st06/flyers_and_routes --time 30m --cores 8 --where nfs --out /tmp/m7-remb1f-r1/farm105`, recorded as j1053. The wrapper provides the known task ID instead of calling `servbot current`; repository tools are unchanged. Farm c55ixm51 on big-box reached the 1800-second bound (worker rc=124; collector exit 0): 250,856 iterations, 3,681 compile errors, best score 60. No zero-score source was returned. The score-60 result splits the edge-x expression into an extra local and still does not match, so it was not adopted.

All nine returned diffs were inspected. In particular, score 65 reads `new_var` uninitialized in the else arm; score 70-2 changes the unsigned shift to a signed left shift; score 70-6 changes the helper's return declaration. These are not promotion candidates. Remaining expression splits, narrow casts/masks, and extra locals also did not match; no further search or farm run was made. ID105 retains its original six-line/score-80 FUNCTIONAL source and its fixture byte-for-byte.

Baseline/experiment logs: `/tmp/m7-remb1f-r1/base-ID.log`, `try-166.log`, `try-65.log`; linked promotion checks `198-diff.log`, `203-diff.log`, `75-diff.log`. The nonmatching drafts' guarded MATCH baselines were not treated as promotion evidence.

No farm TEST was submitted: lane-tip test belongs to the orchestrator. Three MATCHING promotions remain; six misses stay FUNCTIONAL and ID202 stays skipped under H0. No questions for the orchestrator beyond the recorded shared-header prerequisite.
