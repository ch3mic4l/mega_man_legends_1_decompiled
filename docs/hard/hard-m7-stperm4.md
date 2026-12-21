# m7-stperm4 r1: stage permuter sweep

BASE: `e222eb0e575283fc81c2c1614d8c61873ae9f714` (clean Step 0 fast-forward from `839b0a2939`).

All 19 BASE figures below are fresh linked `tools/diff.py FUNC --unit UNIT/file --nonmatching` measurements. No by-name fallback. No game source edited. Four semantic/layout exclusions; 15 functions x 3 seeds completed through Servbot local job `j2440`. Search: 25m per job, deadline 1800 s, placement any, 2 cores, 1G; 45 clients, four preparation slots. Farm scheduling decides placement.

Live-claim test: read-only `servbot ls --all --json`, all six lane claim files plus master inspected; no live claim overlaps these seven files. demfunc1 is merged and released. fnltriage2fix2 claims different files. Historical farm references in prior hard logs did not establish a same-body run since 2026-11-19; no recent-run exclusion claimed.

| Row | Function / unit | Bytes | BASE lines / score | Permuter best | Outcome / new class |
|---|---|---:|---|---|---|
| P035 | `st05:St05_step_ground_wave` | 440 | 1 differing line (score 5) | no improved output; imported start linked 1 lines / score 5 | Normal-unit linked MATCH with the current body. The full-unit line is placement drift. At the time, the early flag address, low-RAM view and residue copy required a legal form. Current tier: [FAKEMATCH](hard-m7-permimport1.md) in `6433b4f8c9` (440 B, linked MATCH). |
| P036 | `st05:Stg_spawn_player_orbit_shot` | 368 | 5 differing lines (score 25) | no improved output; imported start linked 14 lines / score 70 | Attempt complete: nonzero linked result; retains FUNCTIONAL / C. |
| P118 | `st13:Stg_ground_obj_run` | 828 | 5 differing lines (score 25) | no improved output; imported start linked 5 lines / score 25 | Normal-unit linked MATCH with the current body. The full-unit lines are placement drift. Overlapping tail stores and the incompatible position view still require a legal form. FUNCTIONAL / C. |
| P165 | `st1a:Stg_colour_fade_step` | 436 | 8 differing lines (score 40) | score 0; linked 0 lines / score 0 (seed 1) | Refused hit: incompatible callee return prototype (P5); linked MATCH, retains FUNCTIONAL / C. |
| P166 | `st1a:Stg_colour_fade_step_alt` | 436 | 8 differing lines (score 40) | score 0; linked 0 lines / score 0 (seed 1) | Refused hit: incompatible callee return prototype (P5); linked MATCH, retains FUNCTIONAL / C. |
| P117 | `st13:Stg_actor_reaction_run` | 184 | 10 differing lines, size 176 vs 184 bytes (score 494) | score 25; linked 4 lines / score 30 (seed 1) | Attempt complete: nonzero linked result; retains FUNCTIONAL / C. |
| P038 | `st05:Stg_route_check_entry` | 456 | 10 differing lines (score 100) | score 60; linked 7 lines / score 85 (seed 1) | Attempt complete: nonzero linked result; retains FUNCTIONAL / C. |
| P131 | `st14:func_8010D9F8` | 56 | 12 differing lines, size 8 vs 56 bytes (score 1200) | not run | Authorized exclusion: M39 stale-jal tail; docs/lane-rules-history.md:1061-1063; docs/hard/hard-m7-swpromo3.md:158 interior entry cannot link independently. |
| P163 | `st1a:St1a_init_carrier_attachment` | 480 | 12 differing lines (score 200) | no improved output; imported start linked 13 lines / score 205 | Historical start scored zero because stack differences were masked. Strict start score 170 in permimport1. FUNCTIONAL / C. |
| P030 | `st05:St05_step_tossed_bounce` | 784 | 12 differing lines, size 796 vs 784 bytes (score 755) | score 360; linked 27 lines / score 425 (seed 1) | Attempt complete: nonzero linked result; retains FUNCTIONAL / C. |
| P116 | `st13:func_8010D9F8` | 60 | 13 differing lines, size 8 vs 60 bytes (score 1300) | not run | Authorized exclusion: M39 stale-jal tail; docs/lane-rules-history.md:1061-1063; standalone C cannot retain the assembly entry frame. |
| P164 | `st1a:St1a_spawn_heading_effects_and_fade` | 420 | 20 differing lines (score 254) | no improved output; imported start linked 25 lines / score 279 | Historical start scored zero because stack differences were masked. Strict start score 234 in permimport1. FUNCTIONAL / C. |
| P033 | `st05:Stg_landing_sequence_step` | 792 | 20 differing lines, size 788 vs 792 bytes (score 440) | score 230; linked 39 lines / score 350 (seed 1) | Attempt complete: nonzero linked result; retains FUNCTIONAL / C. |
| P115 | `st13:Stg_chase_player_timed` | 208 | 21 differing lines, size 264 vs 208 bytes (score 1630) | score 870; linked 16 lines / score 995 (seed 2) | Attempt complete: nonzero linked result; retains FUNCTIONAL / C. |
| P162 | `st1a:St1a_step_spinning_fade` | 300 | 22 differing lines (score 1650) | not run | Authorized exclusion: owning draw-region layout/callee contract required; docs/hard/hard-m7-swpromo3.md:62,186. Permuting current raw view cannot validate its layout. |
| P139 | `st17:St17_init_random_drift_motion` | 668 | 24 differing lines, size 664 vs 668 bytes (score 215) | not run | Authorized exclusion: raw +BC/+C8 word stores and slot-byte view need owning region types; docs/hard/hard-m7-swpromo3.md:39,163; docs/hard/hard-m7-promo1.md:28. |
| P150 | `st19:Stg_route_turn_advance` | 424 | 25 differing lines, size 428 vs 424 bytes (score 1213) | score 580; linked 31 lines / score 668 (seed 1) | Attempt complete: nonzero linked result; retains FUNCTIONAL / C. |
| P130 | `st14:St14_spawn_crossing_fx` | 112 | 27 differing lines, size 160 vs 112 bytes (score 1857) | score 1135; linked 21 lines / score 1257 (seed 3) | Attempt complete: nonzero linked result; retains FUNCTIONAL / C. |
| P034 | `st05:St05_step_dash_to_point_face_player` | 956 | 27 differing lines (score 330) | score 90; linked 43 lines / score 259 (seed 2) | Attempt complete: nonzero linked result; retains FUNCTIONAL / C. |

## Candidate decisions and linked evidence

All 45 ledger rows reached done; local collector j2440 exited 0. A farm worker timeout rc=124 at 1500 seconds is the intended search budget, not a failed collection. Each job deadline was 1800 seconds. Scores are permuter scores; linked line counts are measured separately with tools/diff.py's diff_function/verdict, the normal unit target, current linked ELF and original symbols (no by-name fallback). The selected lowest-score output from each function was compiled through its saved compile.sh; where no output existed, the imported base.c was measured. This is a candidate survey, not promotion proof. Imported starts can differ from the original translation unit (context reduction); retain the original BASE column as the actual production-body result.

Both fade functions: all three score-zero outputs changed a real void callee to an integer return type. Stg_colour_fade_step seeds 1/2/3 change Fog_set_far_color_and_near to char, func_800318D8 to int, and func_800318D8 to volatile unsigned int respectively; seed 1 also introduces a narrow assignment temporary. Stg_colour_fade_step_alt seeds 1/2/3 change func_800318D8 to short, Fog_set_far_color_and_near to unsigned char (and remove an argument cast), and Fog_set_far_color_and_near to short. Actual definitions: src/main/game_800358F0.c:512 and src/main/game_80031618.c:172, both void. P5 incompatible-call and M11 shared prototype rule refuse every hit. No prototype repair, body edit, promotion or family propagation was made.

- diff: St05_step_ground_wave (st05/stage_objects) (nonmatching): 1 differing line (score 5)
- diff: Stg_spawn_player_orbit_shot (st05/stage_objects) (nonmatching): 14 differing lines (score 70)
- diff: Stg_ground_obj_run (st13/objects_and_actors) (nonmatching): 5 differing lines (score 25)
- diff: Stg_colour_fade_step (st1a/boss_and_shots) (nonmatching): MATCH
- diff: Stg_colour_fade_step_alt (st1a/boss_and_shots) (nonmatching): MATCH
- diff: Stg_actor_reaction_run (st13/objects_and_actors) (nonmatching): 4 differing lines (score 30)
- diff: Stg_route_check_entry (st05/stage_objects) (nonmatching): 7 differing lines (score 85)
- diff: St1a_init_carrier_attachment (st1a/boss_and_shots) (nonmatching): 13 differing lines (score 205)
- diff: St05_step_tossed_bounce (st05/paprika_and_talkers) (nonmatching): 27 differing lines, size 788 vs 784 bytes (score 425)
- diff: St1a_spawn_heading_effects_and_fade (st1a/boss_and_shots) (nonmatching): 25 differing lines (score 279)
- diff: Stg_landing_sequence_step (st05/stage_objects) (nonmatching): 39 differing lines, size 788 vs 792 bytes (score 350)
- diff: Stg_chase_player_timed (st13/objects_and_actors) (nonmatching): 16 differing lines, size 228 vs 208 bytes (score 995)
- diff: Stg_route_turn_advance (st19/proximity_actor_shots) (nonmatching): 31 differing lines, size 420 vs 424 bytes (score 668)
- diff: St14_spawn_crossing_fx (st14/boss_and_lake_group) (nonmatching): 21 differing lines, size 136 vs 112 bytes (score 1257)
- diff: St05_step_dash_to_point_face_player (st05/stage_objects) (nonmatching): 43 differing lines (score 259)

## Farm ledger

| Function / seed | Job ID | State/Outcome | Deadline |
|---|---|---|---|
| st05:St05_step_ground_wave / 1 | 01vavfsv | done; worker rc=0, 2 s; best none | 1800 s |
| st05:St05_step_ground_wave / 2 | 01unc761 | done; worker rc=0, 1 s; best none | 1800 s |
| st05:St05_step_ground_wave / 3 | 01vaute6 | done; worker rc=0, 1 s; best none | 1800 s |
| st05:Stg_spawn_player_orbit_shot / 1 | 01unbtot | done; worker rc=124, 1500 s; best none | 1800 s |
| st05:Stg_spawn_player_orbit_shot / 2 | 01v6sqjv | done; worker rc=124, 1500 s; best none | 1800 s |
| st05:Stg_spawn_player_orbit_shot / 3 | 01v6xgdo | done; worker rc=124, 1500 s; best none | 1800 s |
| st13:Stg_ground_obj_run / 1 | 01vpddo6 | done; worker rc=0, 1 s; best none | 1800 s |
| st13:Stg_ground_obj_run / 2 | 01vpfdou | done; worker rc=0, 2 s; best none | 1800 s |
| st13:Stg_ground_obj_run / 3 | 01vtb55a | done; worker rc=0, 1 s; best none | 1800 s |
| st1a:Stg_colour_fade_step / 1 | 01vtbmjw | done; worker rc=0, 10 s; best 0 | 1800 s |
| st1a:Stg_colour_fade_step / 2 | 01w8qm03 | done; worker rc=0, 4 s; best 0 | 1800 s |
| st1a:Stg_colour_fade_step / 3 | 01ww9hnv | done; worker rc=0, 37 s; best 0 | 1800 s |
| st1a:Stg_colour_fade_step_alt / 1 | 01wd2xeu | done; worker rc=0, 1 s; best 0 | 1800 s |
| st1a:Stg_colour_fade_step_alt / 2 | 01wcyno8 | done; worker rc=0, 24 s; best 0 | 1800 s |
| st1a:Stg_colour_fade_step_alt / 3 | 01wrm3rl | done; worker rc=0, 2 s; best 0 | 1800 s |
| st13:Stg_actor_reaction_run / 1 | 01xjk6ul | done; worker rc=124, 1500 s; best 25 | 1800 s |
| st13:Stg_actor_reaction_run / 2 | 01ww4lgi | done; worker rc=124, 1500 s; best 25 | 1800 s |
| st13:Stg_actor_reaction_run / 3 | 01xarfcj | done; worker rc=124, 1500 s; best 25 | 1800 s |
| st05:Stg_route_check_entry / 1 | 01xg0be4 | done; worker rc=124, 1500 s; best 60 | 1800 s |
| st05:Stg_route_check_entry / 2 | 01xgej6s | done; worker rc=124, 1501 s; best 60 | 1800 s |
| st05:Stg_route_check_entry / 3 | 01xr2glt | done; worker rc=124, 1500 s; best 60 | 1800 s |
| st1a:St1a_init_carrier_attachment / 1 | 01xzgqcs | done; worker rc=0, 1 s; best none | 1800 s |
| st1a:St1a_init_carrier_attachment / 2 | 01xz6kj2 | done; worker rc=0, 1 s; best none | 1800 s |
| st1a:St1a_init_carrier_attachment / 3 | 01y2gwul | done; worker rc=0, 2 s; best none | 1800 s |
| st05:St05_step_tossed_bounce / 1 | 01y90ayu | done; worker rc=124, 1500 s; best 360 | 1800 s |
| st05:St05_step_tossed_bounce / 2 | 01yhevot | done; worker rc=124, 1500 s; best 490 | 1800 s |
| st05:St05_step_tossed_bounce / 3 | 01z5mex9 | done; worker rc=124, 1500 s; best 565 | 1800 s |
| st1a:St1a_spawn_heading_effects_and_fade / 1 | 01ylidrk | done; worker rc=0, 2 s; best none | 1800 s |
| st1a:St1a_spawn_heading_effects_and_fade / 2 | 01yotyha | done; worker rc=0, 2 s; best none | 1800 s |
| st1a:St1a_spawn_heading_effects_and_fade / 3 | 01z0z9vx | done; worker rc=0, 2 s; best none | 1800 s |
| st05:Stg_landing_sequence_step / 1 | 01zswp5f | done; worker rc=124, 1500 s; best 230 | 1800 s |
| st05:Stg_landing_sequence_step / 2 | 01z5iemd | done; worker rc=124, 1500 s; best none | 1800 s |
| st05:Stg_landing_sequence_step / 3 | 01zkl1f6 | done; worker rc=124, 1500 s; best 230 | 1800 s |
| st13:Stg_chase_player_timed / 1 | 01zqf8f4 | done; worker rc=124, 1500 s; best 915 | 1800 s |
| st13:Stg_chase_player_timed / 2 | 01zqd538 | done; worker rc=124, 1500 s; best 870 | 1800 s |
| st13:Stg_chase_player_timed / 3 | 0203z3hd | done; worker rc=124, 1500 s; best 915 | 1800 s |
| st19:Stg_route_turn_advance / 1 | 0208fesf | done; worker rc=124, 1500 s; best 580 | 1800 s |
| st19:Stg_route_turn_advance / 2 | 0208du2s | done; worker rc=124, 1500 s; best 580 | 1800 s |
| st19:Stg_route_turn_advance / 3 | 020bqnka | done; worker rc=124, 1500 s; best 580 | 1800 s |
| st14:St14_spawn_crossing_fx / 1 | 020n0h2q | done; worker rc=124, 1500 s; best 1310 | 1800 s |
| st14:St14_spawn_crossing_fx / 2 | 021er1n0 | done; worker rc=124, 1500 s; best 1205 | 1800 s |
| st14:St14_spawn_crossing_fx / 3 | 020r73z9 | done; worker rc=124, 1500 s; best 1135 | 1800 s |
| st05:St05_step_dash_to_point_face_player / 1 | 020vt1z4 | done; worker rc=124, 1500 s; best 110 | 1800 s |
| st05:St05_step_dash_to_point_face_player / 2 | 0217c6rd | done; worker rc=124, 1500 s; best 90 | 1800 s |
| st05:St05_step_dash_to_point_face_player / 3 | 021axd4b | done; worker rc=124, 1500 s; best 110 | 1800 s |

## Carried

All 19 functions remain FUNCTIONAL (8408 B); zero promotions. Four exclusions require the cited frame/layout work. The two fade rows require a hit with the real void prototypes. P035 and P118 are normal-unit linked matches needing legal forms. P163 and P164 are masked-stack starts addressed by strict scoring in permimport1. P036 retains its separate context discrepancy: 14 linked differing lines at the imported start versus 5 at BASE. Other rows need further code-generation work using the recorded linked figures; no recent-run exclusion asserted. Nonzero family attempts (reaction and route handlers) provide no propagatable hit for other pools. No game body, fixture or shared-RAM test changed; fnltriage2 hard log untouched. All 45 jobs and all mandatory pool dispositions are complete; substantive matching remains open. Task scratch is removed after retaining this evidence.
