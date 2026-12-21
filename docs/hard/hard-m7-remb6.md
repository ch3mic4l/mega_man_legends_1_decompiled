# m7-remb6 r1: remh0b review fixes and B3 retries

BASE: `8224d6d9243e1859bbbc1d0fc4743e2fc328e322`; no master merge. The priority addendum was completed in `e2bb40f218239f77929c302c199caa1564fa2ff7` before resuming B3. B3 outcome: **0 promoted, 10 missed, 2 deferred**. All 12 B3 function bodies and fixtures are unchanged byte-for-byte from BASE.

## remh0b review fix

Findings 1-3 of `.team/m7-remh0b-r1-review.md` are fixed: `StgSub348` now has u8 f2/cnt and s16 f4, retaining the 0x22 size assertion; `Stg_init_fixed_position_object` passes `&object->f03` and explains the original duplicate f64/f66 word store; the dead `St08Words70` in walkers_and_painter.c is removed and the remaining H0 description and animated-object names are corrected. No promotion needed demotion and no fixture changed. Normal linked address-resolved comparisons report MATCH for `Stg_init_paired_mover` (372 B), `Stg_near_actor_init`, `Stg_init_fixed_position_object` (268 B), and `Stg_init_animated_object`. `make check` passed; precommit working-file extentlint/xdeclcheck passed for all three files, formlint checked three changed functions clean, and tablecheck checked two units clean. Pre/post-commit branchclash passed against every open lane.

The final range gate also exposed two existing D16 halfword read/modify/write casts in `func_80105718`, the function whose stale initializer name was corrected. Follow-up remh0b review fix `5e12e569c` replaces both with `STG_GET_BYTE_PAIR_HALF` / `STG_SET_BYTE_PAIR_HALF` over the real adjacent, aligned `rec->sub.f2/cnt` byte fields on the same side-effect-free base. This follows the explicit +0x34A computed-pair ruling and its read twin; no u16 view is retained. Normal linked `func_80105718` remains MATCH (1096 B); make check and working-file extentlint/xdeclcheck and range formlint passed before its commit. The earlier final formlint attempt encountered a transient Ninja manifest EOF while make check regenerated it; rerunning sequentially after the build completed passed. The final report records the fresh committed-tip gates, including devicelint and all five linked comparisons.

## B3 procedure and evidence

Read the remstudy B3 conditions, remb1f/remb4f/remb5f/remh0/remh0b prior reports and the 2026-11-11 rulings. Starting make check and make pc-check passed. All baseline commands were `tools/diff.py FUNC --unit UNIT --nonmatching` after `make expected`. Trials compiled one scratch source shape per attempted row, with the pinned unit compiler and -G, then used diff_function against the expected object and current linked addresses (`by_name: false` in every trial). Scratch measurements are not promotions. Each row ran branchclash before its trial or deferral; every target file was conflict-free. The standard final line was `branchclash: OK (59 file(s) in 23764bb2b..HEAD)`; only docs/commands.md conflicts were listed as not counted.

Every attempted row took under 10 seconds of compile/compare time after source inspection and stayed below its 25-minute bound. No permuter, farm run, service command, source restoration, fixture removal, or naming commit was needed. Production B3 source was never changed. Two scratch harness mistakes (typedef insertion after the return type, and matching a call instead of a definition) were corrected before measuring the affected rows; no setup failure is reported as a miss. Legacy compiler/merge simulations used authorized sandbox escalation; a preliminary sandbox formlint failed with the known MASPSX -G0 setup issue and passed when rerun after the build with the compiler path available.

### ID166: `func_801048FC` — `st0b/scene_and_near_actors`

Ruling/condition: Complete actor extent. One bounded new legal hypothesis only; the six-line baseline is not promotion evidence. Do not repeat the previous reverse parts-loop plus toggle trial.

Fresh baseline: 6 differing lines, score 40; `diff: func_801048FC (st0b/scene_and_near_actors) (nonmatching): 6 differing lines (score 40)`.

One hypothesis: Use the unsigned literal directly in the real component loop; retain loop direction, toggle and complete actor extent.

Result: **miss**, 12 differing lines, 2076/2076 B, score 650, address-resolved. Rejected without modifying the original FUNCTIONAL body or fixture.

Commit: none for this B3 row.

branchclash: OK (59 file(s) in 23764bb2b..HEAD); no conflict in `src/ovl/st0b/scene_and_near_actors.c`.

### ID168: `func_80105DF4` — `st0b/scene_and_near_actors`

Ruling/condition: Preserve the real component/index allocation domain; no pointer array outside declared extent. Check the baseline and domain before search.

Fresh baseline: 23 differing lines, score 810; `diff: func_80105DF4 (st0b/scene_and_near_actors) (nonmatching): 23 differing lines, size 752 vs 748 bytes (score 810)`.

One hypothesis: Express states zero/one as an initialization guard and early return; preserve unbounded PS1_P indexing and fallthrough work.

Result: **miss**, 30 differing lines, 748/748 B, score 1615, address-resolved. Rejected without modifying the original FUNCTIONAL body or fixture.

Commit: none for this B3 row.

branchclash: OK (59 file(s) in 23764bb2b..HEAD); no conflict in `src/ovl/st0b/scene_and_near_actors.c`.

### ID62: `func_8011B534` — `st05/stage_objects`

Ruling/condition: Preserve the f56 load/store order. No dummy do/while boundary, cancel-step or temporary for -1. The earlier hard log explicitly left the goto form untried.

Fresh baseline: 27 differing lines, score 330; `diff: func_8011B534 (st05/stage_objects) (nonmatching): 27 differing lines (score 330)`.

One hypothesis: Use explicit branch reconvergence for contact, retaining the direction store before each heading load; no cancel step or -1 temp.

Result: **miss**, 27 differing lines, 956/956 B, score 330, address-resolved. Rejected without modifying the original FUNCTIONAL body or fixture.

Commit: none for this B3 row.

branchclash: OK (59 file(s) in 23764bb2b..HEAD); no conflict in `src/ovl/st05/stage_objects.c`.

### ID65: `func_8011DE74` — `st05/stage_objects`

Ruling/condition: An honest two-field +520/+524 view is allowed; no invented shared-header field or fake one-field alias. The signed narrow loop counter retains its existing asm rationale.

Fresh baseline: 13 differing lines, score 65; `diff: func_8011DE74 (st05/stage_objects) (nonmatching): 13 differing lines (score 65)`.

One hypothesis: Traverse the actual 16-slot pool with a typed advancing cursor, retaining the s16 counter; use the honest two-word tail only after the last call.

Result: **miss**, 28 differing lines, 312/352 B, score 1570, address-resolved. Rejected without modifying the original FUNCTIONAL body or fixture.

Commit: none for this B3 row.

branchclash: OK (59 file(s) in 23764bb2b..HEAD); no conflict in `src/ovl/st05/stage_objects.c`.

### ID69: `func_8012114C` — `st05/stage_objects`

Ruling/condition: Only a new legal source shape warrants retry of the exhausted CC-cell allocation search; do not re-run widths, declaration permutations or reused direction locals.

Fresh baseline: 10 differing lines, score 100; `diff: func_8012114C (st05/stage_objects) (nonmatching): 10 differing lines (score 100)`.

One hypothesis: Express low-bit turn parity with XOR, preserving the same byte reloads and bounded edge delta; no second family farm.

Result: **miss**, 31 differing lines, 452/456 B, score 1995, address-resolved. Rejected without modifying the original FUNCTIONAL body or fixture.

Commit: none for this B3 row.

branchclash: OK (59 file(s) in 23764bb2b..HEAD); no conflict in `src/ovl/st05/stage_objects.c`.

### ID122: `func_80109DF4` — `st08/walkers_and_painter`

Ruling/condition: Twin of study ID105: one representative and no second family farm before a legal improvement. The XOR experiment is the same single family hypothesis as ID69.

Fresh baseline: 6 differing lines, score 80; `diff: func_80109DF4 (st08/walkers_and_painter) (nonmatching): 6 differing lines (score 80)`.

One hypothesis: Express low-bit turn parity with XOR, preserving the same byte reloads and bounded edge delta; no second family farm.

Result: **miss**, 30 differing lines, 452/456 B, score 1990, address-resolved. Rejected without modifying the original FUNCTIONAL body or fixture.

Commit: none for this B3 row.

branchclash: OK (59 file(s) in 23764bb2b..HEAD); no conflict in `src/ovl/st08/walkers_and_painter.c`.

### ID152: `func_8010B444` — `st0a/woods_boss`

Ruling/condition: Prior farm exhausted; quad clears do not help. Defer rather than repeat the tail a0/s0 search.

Fresh baseline: 7 differing lines, score 35; `diff: func_8010B444 (st0a/woods_boss) (nonmatching): 7 differing lines (score 35)`.

Result: **deferred**, unchanged FUNCTIONAL. No trial because the study excludes another exhausted search and there is no new legal hypothesis.

Commit: none for this B3 row.

branchclash: OK (59 file(s) in 23764bb2b..HEAD); no conflict in `src/ovl/st0a/woods_boss.c`.

### ID184: `func_80117B14` — `st0b/lake_encounter`

Ruling/condition: Trigger comparison/load-order search exhausted; prior j422 yielded only devices. No automatic repeat.

Fresh baseline: 7 differing lines, score 255; `diff: func_80117B14 (st0b/lake_encounter) (nonmatching): 7 differing lines (score 255)`.

Result: **deferred**, unchanged FUNCTIONAL. No trial because the study excludes another exhausted search and there is no new legal hypothesis.

Commit: none for this B3 row.

branchclash: OK (59 file(s) in 23764bb2b..HEAD); no conflict in `src/ovl/st0b/lake_encounter.c`.

### ID139: `func_80114A18` — `st09/slam_and_throwables`

Ruling/condition: Four searches and all six statement orders exhausted. The new direct-member shape removes the wrong StgFx position view and raw player fixed-position extern; it does not repeat statement permutations.

Fresh baseline: 3 differing lines, score 65; `diff: func_80114A18 (st09/slam_and_throwables) (nonmatching): 3 differing lines (score 65)`.

One hypothesis: Use declared player/actor position members directly at both calls and declared pl->fix; reserve the effect pointer for the actual allocated effect, with no cached field address.

Result: **miss**, 61 differing lines, 812/836 B, score 1309, address-resolved. Rejected without modifying the original FUNCTIONAL body or fixture.

Commit: none for this B3 row.

branchclash: OK (59 file(s) in 23764bb2b..HEAD); no conflict in `src/ovl/st09/slam_and_throwables.c`.

### ID8: `func_8011085C` — `st00/text_8010A9C8`

Ruling/condition: Six statement orders and 120 declarations already exhausted in 105 minutes. Use the same direct-member hypothesis as ID139, with no declaration-order search or farm.

Fresh baseline: 13 differing lines, score 260; `diff: func_8011085C (st00/text_8010A9C8) (nonmatching): 13 differing lines (score 260)`.

One hypothesis: Use declared player/actor position members directly at both calls and declared pl->fix; reserve the effect pointer for the actual allocated effect, with no cached field address.

Result: **miss**, 59 differing lines, 812/836 B, score 1304, address-resolved. Rejected without modifying the original FUNCTIONAL body or fixture.

Commit: none for this B3 row.

branchclash: OK (59 file(s) in 23764bb2b..HEAD); no conflict in `src/ovl/st00/text_8010A9C8.c`.

### ID37: `func_8011137C` — `st03/text_8010EC54`

Ruling/condition: Frame R1 retains the actual signed narrow values tested/stored narrow, with no pad and no reused-live local. Only the final bounded signed delta is changed; related B4 family trials had already missed.

Fresh baseline: 25 differing lines, score 1213; `diff: func_8011137C (st03/text_8010EC54) (nonmatching): 25 differing lines, size 428 vs 424 bytes (score 1213)`.

One hypothesis: Express the final bounded signed speed change as one conditional delta; retain both live signed heading locals and their reloads.

Result: **miss**, 39 differing lines, 428/424 B, score 2508, address-resolved. Rejected without modifying the original FUNCTIONAL body or fixture.

Commit: none for this B3 row.

branchclash: OK (59 file(s) in 23764bb2b..HEAD); no conflict in `src/ovl/st03/text_8010EC54.c`.

### ID56: `func_80116A2C` — `st05/leashed_route_actors`

Ruling/condition: All four source words must be read before any destination store; no partly overlapping aggregate assignment. Keep the later support-position read after the global stores.

Fresh baseline: 25 differing lines, score 1351; `diff: func_80116A2C (st05/leashed_route_actors) (nonmatching): 25 differing lines, size 356 vs 324 bytes (score 1351)`.

One hypothesis: Retain the full aggregate source snapshot but store its four destination members explicitly, before the later support position read.

Result: **miss**, 34 differing lines, 368/324 B, score 1736, address-resolved. Rejected without modifying the original FUNCTIONAL body or fixture.

Commit: none for this B3 row.

branchclash: OK (59 file(s) in 23764bb2b..HEAD); no conflict in `src/ovl/st05/leashed_route_actors.c`.

## Disposition

No new ruling question is needed to land this range. A future retry must supply a new legal source shape, especially for the deferred rows and the position/fixed-position family; a lower scratch score alone will not justify promotion. The only production changes are the remh0b review fixes and the two D16 stores exposed in the touched update function by the final gate. Final exact-tip checks and the review range are recorded in `.team/m7-remb6-r1-report.md`; farm test: lane tip, orchestrator.

Reproduction material: `/tmp/m7-remb6-r1/rows.json`, `baselines.py`, `baselines.json`, `*-baseline.log`, `trials.py`, `results.json`, `*-trial.c`, `*-trial.log`, per-row `*-branchclash.log`, review prechecks and final check logs. Scratch material is local evidence, not committed game code or data.
