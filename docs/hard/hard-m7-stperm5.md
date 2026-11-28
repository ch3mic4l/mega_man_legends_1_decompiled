# Wider stage permuter dispositions (m7-stperm5 r1)

BASE: `38f0b77d59e6b2360edb0dce3b334fb1bfe6c44b`, branch `decomp`, worktree `/home/chris/MML1-decomp`.
Step 0 `git merge --no-edit master`: already up to date. No merge conflicts.
LIVE claim: `de03e2c99b`, committed before this log; no pool file on another live claim.
Read-only Servbot live-state check included parked and ready tasks; stperm4 remains live and its files do not overlap this pool.

## Dispositions

The brief item 2 explicitly excludes a row with a farm permuter run since 2026-11-19 on the same body.
All three have such evidence: [ovlretry2](hard-m7-ovlretry2.md), dated 2026-11-22, recorded by
`a15d6c7ea026411323bebd0667b5271c7e139dfe`. Its farm section specifies 25-minute searches, `--where any`,
1800-second deadline, four cores for these >30-line rows. No fresh farm job is needed for these authorized exclusions.
Historical scores below are not fresh measurements and do not imply zero-score hits or promotions.

| fnltriage2 row / function | Expected B | Fresh BASE differing lines / score | Prior farm job / best score | Outcome / class for orchestrator |
|---|---:|---|---|---|
| P019 `st03:St03_step_area_2_scene_select` | 724 | 37 / 1132 (built 728 B) | `smzbtv2l` / 435; ovlretry2:56 | Authorized exclusion: recent same-body farm run; FUNCTIONAL, class C |
| P041 `st05:St05_test_gate_crossed` | 372 | 49 / 1485 | `smx8vcam` / 560; ovlretry2:57 | Authorized exclusion: recent same-body farm run; FUNCTIONAL, class C |
| P024 `st04:St04_step_face_player_message` | 744 | 71 / 2559 | `sntsnwvf` / 855; ovlretry2:70 | Authorized exclusion: recent same-body farm run; FUNCTIONAL, class C |

Fresh figures: `tools/diff.py FUNC --unit UNIT --nonmatching`, using the three units in the table.
Initial sandbox comparisons failed to compile (maspsx received no compiler input); elevated comparisons succeeded.
The source files remained at BASE throughout. No candidate body, fixture, compiler configuration or game code was edited.
Three authorized exclusions / 1840 expected B; zero measured new permuter attempts; zero promotions or demotions.

## Same-body proof

Compared each entire definition from the earlier sweep BASE `4de8a0433f62e4500ae27a2c74565678c4cb18cf`
to this task BASE, brace-balanced from its signature through its closing brace. The st05 definition is byte-for-byte identical.
The st04 definition differs only by `func_80031198` -> `Bearing_between_svec`.
The st03 definition is exactly identical after whole-identifier substitutions (including its comment):
`func_80103AB0` -> `Stg_spawn_list_by_index`, `func_8001DDE4` -> `Scene_start_transition`,
`func_80103CC4` -> `Stg_run_queued_obj_slot`, `func_8001EAE8` -> `Scene_spawn_record`,
`func_8001DCD0` -> `Sce_flag_clear`, `func_80103BA0` -> `Stg_run_queued_obj_handlers`.
All three exact-definition comparisons returned true after those substitutions; no other body difference remained.
Fresh differing-line counts equal the prior sweep starts. Historical permuter best line counts were not recorded;
only their recorded scores are quoted here, without inventing line counts.

## Carried

All three code-generation misses remain class C and FUNCTIONAL. Their prior farm scores did not reach zero;
no repair or legal matching form was found by this task. The fnltriage2 log is left untouched for its owning lane.
No family-copy work arose. No carried finding was assigned by this brief.
