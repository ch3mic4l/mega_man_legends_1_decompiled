# m7-stperm3 r1 stage farm sweep

BASE: `0a19f31106e8013cb0b6bad631671699b5bee2c1` (Step 0 merge: already up to date).
Pool: 13 FUNCTIONAL functions, 4196 B. Live claim committed as `2e13cd5b40`.

## Inventory and eligibility

All 13 fresh BASE comparisons used the full objdiff unit and `--nonmatching`; their exact outputs are temporarily in task scratch as PNNN-base.diff. Initial segment-only `--unit` attempts failed with exit 2; corrected full-unit comparisons below all returned exit 1 (a measured near miss).

Live claims were checked with `servbot ls --all --json`: parked cdphase8 and mainperm2, running stperm1/stperm2/r4kongap1 name no pool function; all older overlapping rows are done. No file skipped for ownership.

The four recent-farm exclusions retain the same function definitions as completed swpromo6 (compared after whitespace removal against commit `d430bc0f730370761efa3def82f2c985afb9b70f`). All 13 pool definitions also agree at that commit. P181 gets a fresh run because the older farm note describes a typed trial and does not establish a farm run of this precise retained body. The old >10-line retry exclusions do not apply to this fresh farm brief.

| Row | Function | Bytes | Fresh BASE lines / score | Eligibility / result |
|---|---|---:|---|---|
| P156 | `st1a:St1a_actor_init_with_owner` | 76 | St1a_actor_init_with_owner (st1a/actor_chaser) (nonmatching): 1 differing line (score 5) | Recent same-body farm yhooturz, 1800 s, no improvement: docs/hard/hard-m7-swpromo6.md:8-9 (2026-11-26). |
| P181 | `st1d:Stg_init_object_with_children` | 404 | Stg_init_object_with_children (st1d/gunner_and_patrol) (nonmatching): 1 differing line (score 5) | Farm best score 0; standalone candidate: 1 differing lines, score 5. FUNCTIONAL; no admissible exact match. The current body matches linked in the normal unit and needs a legal form. The full-unit difference is an absolute jump operand changed by placement drift. |
| P178 | `st1d:Stg_init_actor_with_children` | 968 | Stg_init_actor_with_children (st1d/patrol_actors) (nonmatching): 3 differing lines (score 30) | Unproved signed descriptor selector bounds over three real rows; a defined in-array candidate already linked MATCH. Permuter cannot establish authored bounds: docs/hard/hard-m7-swpromo5.md:53; fnltriage2 P178. |
| P143 | `st18:St18_play_four_frame_uv_anim_once` | 172 | St18_play_four_frame_uv_anim_once (st18/takeoff) (nonmatching): 6 differing lines (score 42) | Farm best score 0; standalone candidate: 9 differing lines, score 57. FUNCTIONAL; no admissible exact match. The historical start scored zero because stack differences were masked. Strict scoring starts at 42 in permimport1. Its later zero candidate still needs a legal frame form. |
| P135 | `st17:St17_cursor_effect_start` | 280 | St17_cursor_effect_start (st17/orbit_actor) (nonmatching): 9 differing lines (score 244) | Farm best score 115; standalone candidate: 6 differing lines, score 129, size 284 vs 280 B. FUNCTIONAL; no admissible exact match. |
| P127 | `st14:Stg_actor_reaction_run` | 184 | Stg_actor_reaction_run (st14/interactive_and_patrol_actors) (nonmatching): 10 differing lines, size 176 vs 184 bytes (score 494) | Recent same-body reaction farm (four jobs yfj25423/yfidnp0z/yfidppy4/yfid861e), 1800 s, no improvement: docs/hard/hard-m7-swpromo6.md:8-9. |
| P179 | `st1d:Stg_actor_reaction_run` | 184 | Stg_actor_reaction_run (st1d/gunner_and_patrol) (nonmatching): 10 differing lines, size 176 vs 184 bytes (score 494) | Recent same-body reaction farm (four jobs yfj25423/yfidnp0z/yfidppy4/yfid861e), 1800 s, no improvement: docs/hard/hard-m7-swpromo6.md:8-9. |
| P182 | `st1d:Subcity_step_actor_choose_turn` | 184 | Subcity_step_actor_choose_turn (st1d/enemy_shots) (nonmatching): 10 differing lines, size 176 vs 184 bytes (score 494) | Recent same-body choose farm (four jobs yfj25423/yfidnp0z/yfidppy4/yfid861e), 1800 s, no improvement: docs/hard/hard-m7-swpromo6.md:8-9. |
| P145 | `st19:St19_choose_direction` | 616 | St19_choose_direction (st19/near_actors_and_gun_foes) (nonmatching): 12 differing lines (score 450) | Farm best score 0; standalone candidate: 12 differing lines, score 60. MATCHING, 616 B: signed 16-bit choice; normal linked `diff.py` MATCH, commit `feb0c1bf65`, naming `3d147c4eb0`. |
| P173 | `st1a:Stg_player_in_box` | 104 | Stg_player_in_box (st1a/terminal_messages) (nonmatching): 17 differing lines (score 405) | Farm best score 150; standalone candidate: 18 differing lines, score 170. FUNCTIONAL; no admissible exact match. |
| P128 | `st14:Stg_actor_init` | 300 | Stg_actor_init (st14/interactive_and_patrol_actors) (nonmatching): 24 differing lines, size 292 vs 300 bytes (score 1690) | Farm best score 800; standalone candidate: 19 differing lines, score 890, size 304 vs 300 B. FUNCTIONAL; no admissible exact match. |
| P174 | `st1b:Stg_route_turn_advance` | 424 | Stg_route_turn_advance (st1b/route_actor) (nonmatching): 24 differing lines, size 428 vs 424 bytes (score 1208) | Farm best score 580; standalone candidate: 31 differing lines, score 668, size 420 vs 424 B. FUNCTIONAL; no admissible exact match. |
| P154 | `st1a:Stg_actor_init` | 300 | Stg_actor_init (st1a/ground_actors) (nonmatching): 25 differing lines, size 292 vs 300 bytes (score 1705) | Farm best score 755; standalone candidate: 31 differing lines, score 895, size 304 vs 300 B. FUNCTIONAL; no admissible exact match. |

## Farm results and measurement limits

Servbot local job j2438 completed with exit 0. All 24 jobs completed with farm rc=0; three independent random seeds per eligible row, each with 1500 s search and deadline 1800 s, `--where any`. P181 already matches linked in the normal unit with the current body. P143 starts at zero under the historical scorer because it masks stack differences. The standalone figures above compare each prepared best candidate object against the expected full-unit object with the unit's linked symbol addresses; translation-unit relocation differences can add lines. Only the promoted normal linked build is an exact-match claim. For st19 the unpromoted scratch trial was 10 lines / score 50 (relocations); the normal linked build is MATCH, and make check passed. No changes to the other 12 bodies were kept.

Retained evidence (gitignored, lane6): `.team/stperm3-evidence/sweep.tsv`, `measurements.json`, one directory per eligible function containing candidate C, candidate object, linked.diff, and all three client logs. The scratch work was copied here before cleanup. The original 13 BASE diffs are retained in `.team/stperm3-evidence/base/`.

| Job ID | State/Outcome | Deadline |
|---|---|---:|
| 01i9uy0u | done, rc=0; st1d:Stg_init_object_with_children#1; best score 0 | 1800 s |
| 01hlzn1v | done, rc=0; st1d:Stg_init_object_with_children#2; best score 0 | 1800 s |
| 01j0hezh | done, rc=0; st1d:Stg_init_object_with_children#3; best score 0 | 1800 s |
| 01hlyq98 | done, rc=0; st18:St18_play_four_frame_uv_anim_once#1; best score 0 | 1800 s |
| 01i1decp | done, rc=0; st18:St18_play_four_frame_uv_anim_once#2; best score 0 | 1800 s |
| 01i1cytg | done, rc=0; st18:St18_play_four_frame_uv_anim_once#3; best score 0 | 1800 s |
| 01ihurg6 | done, rc=0; st17:St17_cursor_effect_start#1; best score 115 | 1800 s |
| 01ii2ibn | done, rc=0; st17:St17_cursor_effect_start#2; best score 115 | 1800 s |
| 01it2h68 | done, rc=0; st17:St17_cursor_effect_start#3; best score 115 | 1800 s |
| 01j693ge | done, rc=0; st19:St19_choose_direction#1; best score 0 | 1800 s |
| 01j5uqz5 | done, rc=0; st19:St19_choose_direction#2; best score 0 | 1800 s |
| 01jdza88 | done, rc=0; st19:St19_choose_direction#3; best score 0 | 1800 s |
| 01jh9q7q | done, rc=0; st1a:Stg_player_in_box#1; best score 230 | 1800 s |
| 01jo8ai8 | done, rc=0; st1a:Stg_player_in_box#2; best score 150 | 1800 s |
| 01job8zu | done, rc=0; st1a:Stg_player_in_box#3; best score 150 | 1800 s |
| 01jvg5no | done, rc=0; st14:Stg_actor_init#1; best score 800 | 1800 s |
| 01jzbwsq | done, rc=0; st14:Stg_actor_init#2; best score 800 | 1800 s |
| 01k7j8ae | done, rc=0; st14:Stg_actor_init#3; best score 800 | 1800 s |
| 01k7c4zd | done, rc=0; st1b:Stg_route_turn_advance#1; best score 580 | 1800 s |
| 01kb51da | done, rc=0; st1b:Stg_route_turn_advance#2; best score 580 | 1800 s |
| 01kee3pj | done, rc=0; st1b:Stg_route_turn_advance#3; best score 580 | 1800 s |
| 01kmljf6 | done, rc=0; st1a:Stg_actor_init#1; best score 755 | 1800 s |
| 01kqzxc7 | done, rc=0; st1a:Stg_actor_init#2; best score 800 | 1800 s |
| 01kqp7o6 | done, rc=0; st1a:Stg_actor_init#3; best score 755 | 1800 s |

## Family results

No accepted hit in a repeated family. P128/P154 actor-init candidates remain nonzero (800/755), and P127/P179 reaction copies are authorized same-body recent-farm exclusions. P174 route-turn best 580 is not a hit; st03/st12 owners must not apply it as a match. No other task's file was edited. All remaining code-generation rows retain fnltriage2 class C; P145 becomes plain MATCHING, 616 B. P178 remains the bounds exclusion rather than a code-generation search.

## Carried

Twelve pool functions remain FUNCTIONAL (3580 B): seven code-generation rows were attempted without an admissible linked hit, four have authorized recent-farm exclusions, and P178 still needs authored signed-selector bounds. No fixture was edited and none is represented as newly verified. No FAKEMATCH was added. The raw st1d source offset and unsupported selector bounds remain unresolved; no unruled device was promoted. st19's existing registered equivalence fixture is retained; the orchestrator tests the final lane tip.
