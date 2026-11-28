# m7-stperm4 r1: stage permuter sweep

BASE: `e222eb0e575283fc81c2c1614d8c61873ae9f714` (clean Step 0 fast-forward from `839b0a2939`).

All 19 BASE figures below are fresh linked `tools/diff.py FUNC --unit UNIT/file --nonmatching` measurements. No by-name fallback. No game source edited. Four semantic/layout exclusions; 15 functions x 3 seeds launched through Servbot local job `j2440`. Search: 25m per job, deadline 1800 s, placement any, 2 cores, 1G; 45 clients, four preparation slots. Farm scheduling decides placement.

Live-claim test: read-only `servbot ls --all --json`, all six lane claim files plus master inspected; no live claim overlaps these seven files. demfunc1 is merged and released. fnltriage2fix2 claims different files. Historical farm references in prior hard logs did not establish a same-body run since 2026-11-19; no recent-run exclusion claimed.

| Row | Function / unit | Bytes | BASE lines / score | Permuter best | Outcome / new class |
|---|---|---:|---|---|---|
| P035 | `st05:St05_step_ground_wave` | 440 | 1 differing line (score 5) | pending j2440 | Farm attempt pending; retains FUNCTIONAL / C until legal linked proof. |
| P036 | `st05:Stg_spawn_player_orbit_shot` | 368 | 5 differing lines (score 25) | pending j2440 | Farm attempt pending; retains FUNCTIONAL / C until legal linked proof. |
| P118 | `st13:Stg_ground_obj_run` | 828 | 5 differing lines (score 25) | pending j2440 | Farm attempt pending; retains FUNCTIONAL / C until legal linked proof. |
| P165 | `st1a:Stg_colour_fade_step` | 436 | 8 differing lines (score 40) | pending j2440 | Farm attempt pending; retains FUNCTIONAL / C until legal linked proof. |
| P166 | `st1a:Stg_colour_fade_step_alt` | 436 | 8 differing lines (score 40) | pending j2440 | Farm attempt pending; retains FUNCTIONAL / C until legal linked proof. |
| P117 | `st13:Stg_actor_reaction_run` | 184 | 10 differing lines, size 176 vs 184 bytes (score 494) | pending j2440 | Farm attempt pending; retains FUNCTIONAL / C until legal linked proof. |
| P038 | `st05:Stg_route_check_entry` | 456 | 10 differing lines (score 100) | pending j2440 | Farm attempt pending; retains FUNCTIONAL / C until legal linked proof. |
| P131 | `st14:func_8010D9F8` | 56 | 12 differing lines, size 8 vs 56 bytes (score 1200) | not run | Authorized exclusion: M39 stale-jal tail; docs/lane-rules-history.md:1061-1063; docs/hard/hard-m7-swpromo3.md:158 interior entry cannot link independently. |
| P163 | `st1a:St1a_init_carrier_attachment` | 480 | 12 differing lines (score 200) | pending j2440 | Farm attempt pending; retains FUNCTIONAL / C until legal linked proof. |
| P030 | `st05:St05_step_tossed_bounce` | 784 | 12 differing lines, size 796 vs 784 bytes (score 755) | pending j2440 | Farm attempt pending; retains FUNCTIONAL / C until legal linked proof. |
| P116 | `st13:func_8010D9F8` | 60 | 13 differing lines, size 8 vs 60 bytes (score 1300) | not run | Authorized exclusion: M39 stale-jal tail; docs/lane-rules-history.md:1061-1063; standalone C cannot retain the assembly entry frame. |
| P164 | `st1a:St1a_spawn_heading_effects_and_fade` | 420 | 20 differing lines (score 254) | pending j2440 | Farm attempt pending; retains FUNCTIONAL / C until legal linked proof. |
| P033 | `st05:Stg_landing_sequence_step` | 792 | 20 differing lines, size 788 vs 792 bytes (score 440) | pending j2440 | Farm attempt pending; retains FUNCTIONAL / C until legal linked proof. |
| P115 | `st13:Stg_chase_player_timed` | 208 | 21 differing lines, size 264 vs 208 bytes (score 1630) | pending j2440 | Farm attempt pending; retains FUNCTIONAL / C until legal linked proof. |
| P162 | `st1a:St1a_step_spinning_fade` | 300 | 22 differing lines (score 1650) | not run | Authorized exclusion: owning draw-region layout/callee contract required; docs/hard/hard-m7-swpromo3.md:62,186. Permuting current raw view cannot validate its layout. |
| P139 | `st17:St17_init_random_drift_motion` | 668 | 24 differing lines, size 664 vs 668 bytes (score 215) | not run | Authorized exclusion: raw +BC/+C8 word stores and slot-byte view need owning region types; docs/hard/hard-m7-swpromo3.md:39,163; docs/hard/hard-m7-promo1.md:28. |
| P150 | `st19:Stg_route_turn_advance` | 424 | 25 differing lines, size 428 vs 424 bytes (score 1213) | pending j2440 | Farm attempt pending; retains FUNCTIONAL / C until legal linked proof. |
| P130 | `st14:St14_spawn_crossing_fx` | 112 | 27 differing lines, size 160 vs 112 bytes (score 1857) | pending j2440 | Farm attempt pending; retains FUNCTIONAL / C until legal linked proof. |
| P034 | `st05:St05_step_dash_to_point_face_player` | 956 | 27 differing lines (score 330) | pending j2440 | Farm attempt pending; retains FUNCTIONAL / C until legal linked proof. |

## Carried

All 19 substantive near misses remain unresolved at this checkpoint. Four exclusions require the named frame/layout work before retry; the 15 farm rows require collection, candidate inspection and normal linked comparisons. No promotion or family propagation claimed. The fnltriage2 source report is untouched.

## Resume

Job: `j2440`; log `/home/chris/.local/share/servbot/jobs/j2440/out.log`; ledger `/home/chris/.cache/mml-tmp/stperm4/sweep.tsv`; work `/home/chris/.cache/mml-tmp/stperm4/work`. Collect all results, inspect hits against P13/P4/P5, retain fixtures, apply in-pool families only, perform per-function checks and naming commits for any promotions. Then final P19/C11 checks, release claim in last commit, reportfill, scratch cleanup, reportlint last, terminal status only after every check has a result.
