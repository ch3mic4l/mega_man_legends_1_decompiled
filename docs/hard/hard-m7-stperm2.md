# m7-stperm2 r1: stage near-miss census and authorized skips

Worktree `/home/chris/MML1-swfix`, branch `swfix`; BASE `4c73ea4a454d33776faf0bb2c245c37d6c1fc81f` (Step 0: master already merged).

All 12 rows remain class C and FUNCTIONAL (4,332 B); 0 promotions. Fresh measurements below use linked `tools/diff.py FUNC --unit UNIT/FILE --nonmatching` at the unchanged BASE game sources. No source body, fixture, name, or tier changed by this task.

## Eligibility and measurements

| Row / function | Bytes | BASE linked lines / score | Farm best score / lines | Outcome and evidence |
|---|---:|---|---|---|
| P061 `st09:Stg_actor_reaction_run` | 184 | 1 differing line (score 5) | not submitted; no fresh search | Authorized skip (brief Do 2, non-codegen): one-field raw +0x348 view; real-member repair misses by two lines. fnltriage2 `P061, line 73` in `/home/chris/MML1-lane3/docs/hard/hard-m7-fnltriage2.md`; P13/P4/P5 apply. Retain FUNCTIONAL, class C. |
| P059 `st09:Stg_slot_hit_reaction` | 576 | 1 differing line (score 200) | not submitted; no fresh search | Authorized skip (brief Do 2, non-codegen): descriptor extent unproved and early vector pointer across calls. fnltriage2 `P059, line 71` in `/home/chris/MML1-lane3/docs/hard/hard-m7-fnltriage2.md`; P13/P4/P5 apply. Retain FUNCTIONAL, class C. |
| P064 `st09:Stg_enemy_hit_step` | 384 | 4 differing lines (score 20) | not submitted; no fresh search | Authorized skip (brief Do 2, non-codegen): raw tail view, word-over-halfwords and descriptor extent. fnltriage2 `P064, line 76` in `/home/chris/MML1-lane3/docs/hard/hard-m7-fnltriage2.md`; P13/P4/P5 apply. Retain FUNCTIONAL, class C. |
| P069 `st0a:Stg_launch_from_third_point` | 260 | 6 differing lines (score 30) | not submitted; no fresh search | Authorized skip (brief Do 2, non-codegen): word-over-members and incompatible aggregate views. fnltriage2 `P069, line 81` in `/home/chris/MML1-lane3/docs/hard/hard-m7-fnltriage2.md`; P13/P4/P5 apply. Retain FUNCTIONAL, class C. |
| P106 `st11:Stg_launch_from_third_point` | 260 | 6 differing lines (score 30) | retained start: score 30 / linked 6 lines; no better candidate | Eligible: fnltriage2 P106 records a codegen miss; source has changed beyond renames since the 2026-11-22 farm run, so the recent-run skip is unavailable. Hand u32 clears at +0x08/+0x0C must pass the refused-forms gate before a hit can promote. Three seeds completed without an improved candidate. Retain FUNCTIONAL, class C. |
| P057 `st09:St09_init_ground_offset_actor` | 356 | 6 differing lines (score 130) | not submitted; no fresh search | Authorized skip (brief Do 2, non-codegen): signed indexing and split unsized tables lack defined extent. fnltriage2 `P057, line 69` in `/home/chris/MML1-lane3/docs/hard/hard-m7-fnltriage2.md`; P13/P4/P5 apply. Retain FUNCTIONAL, class C. |
| P083 `st0c:Stg_launch_from_third_point` | 260 | 7 differing lines (score 35) | `smv7mqha`: score none; linked candidate lines not recorded | Authorized skip (brief Do 2): farm run on 2026-11-22, `docs/hard/hard-m7-ovlretry2.md:136`; 25 min, deadline 1800 s, where any. Definition tokens identical to `a15d6c7ea0` after call renames only: none. Retain FUNCTIONAL, class C. |
| P103 `st10:Stg_launch_from_third_point` | 260 | 7 differing lines (score 35) | `smv74h8c`: score none; linked candidate lines not recorded | Authorized skip (brief Do 2): farm run on 2026-11-22, `docs/hard/hard-m7-ovlretry2.md:137`; 25 min, deadline 1800 s, where any. Definition tokens identical to `a15d6c7ea0` after call renames only: none. Retain FUNCTIONAL, class C. |
| P070 `st0a:Stg_track_player_pitch` | 456 | 17 differing lines (score 110) | `smwt6lyt`: score 60; linked candidate lines not recorded | Authorized skip (brief Do 2): farm run on 2026-11-22, `docs/hard/hard-m7-ovlretry2.md:33`; 25 min, deadline 1800 s, where any. Definition tokens identical to `a15d6c7ea0` after call renames only: `func_80030D30` → `Math_compute_launch_pitch`, `func_8010B7C0` → `Stg_retarget_angle_away`, `func_8010B804` → `Stg_retarget_angle_toward`. Retain FUNCTIONAL, class C. |
| P084 `st0c:Stg_track_player_pitch` | 456 | 17 differing lines (score 110) | `smwo8ssf`: score 60; linked candidate lines not recorded | Authorized skip (brief Do 2): farm run on 2026-11-22, `docs/hard/hard-m7-ovlretry2.md:34`; 25 min, deadline 1800 s, where any. Definition tokens identical to `a15d6c7ea0` after call renames only: `func_80030D30` → `Math_compute_launch_pitch`, `func_80108740` → `Stg_retarget_angle_away`, `func_80108784` → `Stg_retarget_angle_toward`. Retain FUNCTIONAL, class C. |
| P104 `st10:Stg_track_player_pitch` | 456 | 17 differing lines (score 110) | `smx4184r`: score 55; linked candidate lines not recorded | Authorized skip (brief Do 2): farm run on 2026-11-22, `docs/hard/hard-m7-ovlretry2.md:31`; 25 min, deadline 1800 s, where any. Definition tokens identical to `a15d6c7ea0` after call renames only: `func_80030D30` → `Math_compute_launch_pitch`, `func_80108464` → `Stg_retarget_angle_away`, `func_801084A8` → `Stg_retarget_angle_toward`. Retain FUNCTIONAL, class C. |
| P108 `st12:Stg_route_turn_advance` | 424 | 24 differing lines, size 428 vs 424 bytes (score 1208) | `smwfflhz`: score 580; linked candidate lines not recorded | Authorized skip (brief Do 2): farm run on 2026-11-22, `docs/hard/hard-m7-ovlretry2.md:61`; 25 min, deadline 1800 s, where any. Definition tokens identical to `a15d6c7ea0` after call renames only: `func_801075FC` → `Stg_route_actor_hit_on_contact`, `func_80031198` → `Bearing_between_svec`. Retain FUNCTIONAL, class C. |

## Farm evidence

Five non-codegen skips (1,760 B), six qualifying recent-farm skips (2,312 B), one eligible row (260 B). P106 gets three fresh random seeds, 25 minutes each, deadline 1800 s, where any, 4 cores each. Prior runs are evidence for the brief's skip rule, not fresh attempts. `none` is the historical score field, not a zero score or a linked match. Fresh sweep ledger: `.team/m7-stperm2-r1-sweep.tsv`; work under `/home/chris/.cache/mml-tmp/stperm2`. Servbot j2439 exited 0. All three farm searches reached their 1500 s time budget (worker rc=124, normal budget stop); no candidate improved the starting score 30. Ledger score `none` means no saved improved candidate, not a match. The final random-trial scores were 30, 30, and 445; these are not best scores. The retained starting form remains linked 6 lines / score 30. Client logs are preserved as `.team/m7-stperm2-r1-seed{1,2,3}.log`.

| Job ID | State/Outcome | Deadline |
|---|---|---|
| 01j6d75c (seed 1) | Completed budget; no improvement; 19,361 iterations, 370 compile errors; final trial 30 | 1800 s |
| 01j5pp3w (seed 2) | Completed budget; no improvement; 17,262 iterations, 367 compile errors; final trial 30 | 1800 s |
| 01j5kj8i (seed 3) | Completed budget; no improvement; 13,480 iterations, 288 compile errors; final trial 445 | 1800 s |
| smv7mqha | Historical completed search, no hit; score none (`hard-m7-ovlretry2.md:136`) | 1800 s |
| smv74h8c | Historical completed search, no hit; score none (`hard-m7-ovlretry2.md:137`) | 1800 s |
| smwt6lyt | Historical completed search, no hit; score 60 (`hard-m7-ovlretry2.md:33`) | 1800 s |
| smwo8ssf | Historical completed search, no hit; score 60 (`hard-m7-ovlretry2.md:34`) | 1800 s |
| smx4184r | Historical completed search, no hit; score 55 (`hard-m7-ovlretry2.md:31`) | 1800 s |
| smwfflhz | Historical completed search, no hit; score 580 (`hard-m7-ovlretry2.md:61`) | 1800 s |

## Claims and live test

LIVE claim committed as `f908aadc53` before this file. Read-only `servbot ls` on 2026-11-27 showed stperm1 running on coder3, stperm3 on coder6, and mainperm1 parked on swfix. Their pools do not overlap these files; mainperm1 remains parked and its work was preserved. Matching claim rows for demfake1 and demfunc1 are released. No conflicting LIVE claim covers a pool file.

## Carried

The five non-codegen rows need the typed layout, bounds or registered split-macro repairs listed above before any promotion; none is licensed by a lower score. The other six remain codegen leads with the recorded recent farm outcomes. P106 remains a codegen lead after three fresh seeds without improvement; its hand word clears still require the refused-forms gate before promotion. No fresh hit or current-task source repair is claimed. The orchestrator can carry these exact class C / linked BASE figures into fnltriage2; its hard log was not edited.

## Evidence and limits

Raw BASE output: `.team/m7-stperm2-r1-base-PNNN.txt`; structured census `.team/m7-stperm2-r1-pool.json`; historical token comparisons `.team/m7-stperm2-r1-history-proof.txt` in this worktree. Initial sandbox comparisons failed before producing a figure; the retained figures were rerun outside the sandbox and every row exited 1 with an ordinary differing-lines verdict. Scores are comparison metrics, not functional correctness evidence. No tests or synthetic fixtures were added. Task scratch removed after preserving the three client logs and ledger. The branch advanced during parking through other tasks and master merges; this task changes only its hard log and claim. All pool game files are unchanged from BASE.
