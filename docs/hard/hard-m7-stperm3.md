# m7-stperm3 r1 stage farm sweep

BASE: `0a19f31106e8013cb0b6bad631671699b5bee2c1` (Step 0 merge: already up to date).
Pool: 13 FUNCTIONAL functions, 4196 B. Live claim committed as `2e13cd5b40`.

## Inventory and eligibility

All 13 fresh BASE comparisons used the full objdiff unit and `--nonmatching`; their exact outputs are temporarily in task scratch as PNNN-base.diff. Initial segment-only `--unit` attempts failed with exit 2; corrected full-unit comparisons below all returned exit 1 (a measured near miss).

Live claims were checked with `servbot ls --all --json`: parked cdphase8 and mainperm2, running stperm1/stperm2/r4kongap1 name no pool function; all older overlapping rows are done. No file skipped for ownership.

The four recent-farm exclusions retain the same function definitions as completed swpromo6 (compared after whitespace removal against commit `d430bc0f730370761efa3def82f2c985afb9b70f`). All 13 pool definitions also agree at that commit. P181 gets a fresh run because the older farm note describes a typed trial and does not establish a farm run of this precise retained body. The old >10-line retry exclusions do not apply to this fresh farm brief.

| Row | Function | Bytes | Fresh BASE lines / score | Eligibility / result |
|---|---|---:|---|---|
| P156 | `st1a:St1a_actor_init_with_owner` | 76 | St1a_actor_init_with_owner (st1a/text_80113460) (nonmatching): 1 differing line (score 5) | Recent same-body farm yhooturz, 1800 s, no improvement: docs/hard/hard-m7-swpromo6.md:8-9 (2026-11-26). |
| P181 | `st1d:Stg_init_object_with_children` | 404 | Stg_init_object_with_children (st1d/text_8010A570) (nonmatching): 1 differing line (score 5) | Eligible: three independent random seeds, 25m per job, deadline 1800 s, where any; farm results outstanding. |
| P178 | `st1d:Stg_init_actor_with_children` | 968 | Stg_init_actor_with_children (st1d/text_80105FB0) (nonmatching): 3 differing lines (score 30) | Unproved signed descriptor selector bounds over three real rows; a defined in-array candidate already linked MATCH. Permuter cannot establish authored bounds: docs/hard/hard-m7-swpromo5.md:53; fnltriage2 P178. |
| P143 | `st18:St18_play_four_frame_uv_anim_once` | 172 | St18_play_four_frame_uv_anim_once (st18/text) (nonmatching): 6 differing lines (score 42) | Eligible: three independent random seeds, 25m per job, deadline 1800 s, where any; farm results outstanding. |
| P135 | `st17:St17_cursor_effect_start` | 280 | St17_cursor_effect_start (st17/text_80109334) (nonmatching): 9 differing lines (score 244) | Eligible: three independent random seeds, 25m per job, deadline 1800 s, where any; farm results outstanding. |
| P127 | `st14:Stg_actor_reaction_run` | 184 | Stg_actor_reaction_run (st14/text_80108290) (nonmatching): 10 differing lines, size 176 vs 184 bytes (score 494) | Recent same-body reaction farm (four jobs yfj25423/yfidnp0z/yfidppy4/yfid861e), 1800 s, no improvement: docs/hard/hard-m7-swpromo6.md:8-9. |
| P179 | `st1d:Stg_actor_reaction_run` | 184 | Stg_actor_reaction_run (st1d/text_8010A570) (nonmatching): 10 differing lines, size 176 vs 184 bytes (score 494) | Recent same-body reaction farm (four jobs yfj25423/yfidnp0z/yfidppy4/yfid861e), 1800 s, no improvement: docs/hard/hard-m7-swpromo6.md:8-9. |
| P182 | `st1d:Subcity_step_actor_choose_turn` | 184 | Subcity_step_actor_choose_turn (st1d/text_8010F180) (nonmatching): 10 differing lines, size 176 vs 184 bytes (score 494) | Recent same-body choose farm (four jobs yfj25423/yfidnp0z/yfidppy4/yfid861e), 1800 s, no improvement: docs/hard/hard-m7-swpromo6.md:8-9. |
| P145 | `st19:St19_choose_direction` | 616 | St19_choose_direction (st19/text) (nonmatching): 12 differing lines (score 450) | Eligible: three independent random seeds, 25m per job, deadline 1800 s, where any; farm results outstanding. |
| P173 | `st1a:Stg_player_in_box` | 104 | Stg_player_in_box (st1a/text_8012B97C) (nonmatching): 17 differing lines (score 405) | Eligible: three independent random seeds, 25m per job, deadline 1800 s, where any; farm results outstanding. |
| P128 | `st14:Stg_actor_init` | 300 | Stg_actor_init (st14/text_80108290) (nonmatching): 24 differing lines, size 292 vs 300 bytes (score 1690) | Eligible: three independent random seeds, 25m per job, deadline 1800 s, where any; farm results outstanding. |
| P174 | `st1b:Stg_route_turn_advance` | 424 | Stg_route_turn_advance (st1b/text_80109988) (nonmatching): 24 differing lines, size 428 vs 424 bytes (score 1208) | Eligible: three independent random seeds, 25m per job, deadline 1800 s, where any; farm results outstanding. |
| P154 | `st1a:Stg_actor_init` | 300 | Stg_actor_init (st1a/text_8010C530) (nonmatching): 25 differing lines, size 292 vs 300 bytes (score 1705) | Eligible: three independent random seeds, 25m per job, deadline 1800 s, where any; farm results outstanding. |

## Carried

No game body or fixture has been edited. All pool rows remain FUNCTIONAL. Each unresolved code-generation row needs an admissible exact match; P178 still needs authored selector bounds. Family hits, if any, will be recorded for the other pool owners.
