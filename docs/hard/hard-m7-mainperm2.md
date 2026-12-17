# m7-mainperm2: main/support class C farm sweep

BASE: `8bbf932551c3d727c350e83fdb91f6d9fd7e10d9`; initial LIVE claim `0a19f31106e8013cb0b6bad631671699b5bee2c1`.

60 assigned rows: 46 freshly measured at BASE and 14 excluded above 1,000 B. Of the 46 measured rows, 31 qualify for same-body prior-farm exclusions and 15 received fresh two-seed searches. The original sweep (Servbot j2436) completed 26 seed searches and had two preparation failures. The fix round (j2450) completed four more searches, covering both original preparation failures and the withdrawn Sound_init exclusion. Zero promotions, zero production edits, zero fixture edits. All rows remain FUNCTIONAL.

Every submitted job used scheduler placement (`--where any`), two cores, 25 minutes (1,500 seconds), deadline 1,800 seconds, and independent random seed. Client concurrency 64, preparation slots 4, queue allowance 7,200 seconds. Sweep wrapper exit 0 means terminal ledger states, not successful preparation of every row.

## Pool dispositions

| Function (unit) | Bytes | Fresh BASE linked figure | Permuter best / prior evidence | Outcome |
|---|---:|---|---|---|
| `Memory_range_zero` (`main/game_80017618`) | 20 | diff: Memory_range_zero (main/game_80017618) (nonmatching): 2 differing lines, size 24 vs 20 bytes (score 105) | Same-body prior farm: docs/hard/hard-m7-mainretry7.md:18 at 12a1629aea (`func_800177CC`) | Authorized exclusion: brief step 2 same-body run since 2026-11-19 |
| `Stack_restore_scratchpad` (`main/game_800155A4`) | 24 | diff: Stack_restore_scratchpad (main/game_800155A4) (nonmatching): 4 differing lines, size 8 vs 24 bytes (score 400) | Same-body prior farm: docs/hard/hard-m7-mainretry7.md:19 at 12a1629aea (`Stack_restore_scratchpad`) | Authorized exclusion: brief step 2 same-body run since 2026-11-19 |
| `Memory_range_clear` (`main/game_80017618`) | 24 | diff: Memory_range_clear (main/game_80017618) (nonmatching): 4 differing lines, size 28 vs 24 bytes (score 115) | Same-body prior farm: docs/hard/hard-m7-mainretry7.md:21 at 12a1629aea (`Memory_range_clear`) | Authorized exclusion: brief step 2 same-body run since 2026-11-19 |
| `Stack_restore_high` (`main/game_80017618`) | 24 | diff: Stack_restore_high (main/game_80017618) (nonmatching): 4 differing lines, size 8 vs 24 bytes (score 400) | Same-body prior farm: docs/hard/hard-m7-mainretry7.md:20 at 12a1629aea (`Stack_restore_high`) | Authorized exclusion: brief step 2 same-body run since 2026-11-19 |
| `Stack_switch_scratchpad` (`main/game_800155A4`) | 32 | diff: Stack_switch_scratchpad (main/game_800155A4) (nonmatching): 6 differing lines, size 8 vs 32 bytes (score 600) | Same-body prior farm: docs/hard/hard-m7-mainretry7.md:22 at 12a1629aea (`Stack_switch_scratchpad`) | Authorized exclusion: brief step 2 same-body run since 2026-11-19 |
| `Memory_range_is_clear` (`main/game_80017618`) | 40 | diff: Memory_range_is_clear (main/game_80017618) (nonmatching): 3 differing lines (score 210) | Same-body prior farm: docs/hard/hard-m7-mainretry7.md:23 at 12a1629aea (`Memory_range_is_clear`) | Authorized exclusion: brief step 2 same-body run since 2026-11-19 |
| `Memory_clear_mask_bits` (`main/game_80017618`) | 52 | diff: Memory_clear_mask_bits (main/game_80017618) (nonmatching): 7 differing lines (score 65) | Same-body prior farm: docs/hard/hard-m7-mainretry7.md:24 at 12a1629aea (`Memory_clear_mask_bits`) | Authorized exclusion: brief step 2 same-body run since 2026-11-19 |
| `Memory_copy_blocks16` (`main/game_80017618`) | 56 | diff: Memory_copy_blocks16 (main/game_80017618) (nonmatching): 18 differing lines, size 80 vs 56 bytes (score 930) | Same-body prior farm: docs/hard/hard-m7-mainretry7.md:25 at 12a1629aea (`Memory_copy_blocks16`) | Authorized exclusion: brief step 2 same-body run since 2026-11-19 |
| `Boot_start_title_task` (`main/game`) | 64 | diff: Boot_start_title_task (main/game) (nonmatching): 9 differing lines, size 52 vs 64 bytes (score 345) | Same-body prior farm: docs/hard/hard-m7-mainretry7.md:26 at 12a1629aea (`Boot_start_title_task`) | Authorized exclusion: brief step 2 same-body run since 2026-11-19 |
| `Stack_switch_high` (`main/game_80017618`) | 80 | diff: Stack_switch_high (main/game_80017618) (nonmatching): 20 differing lines, size 8 vs 80 bytes (score 2200) | seed 1: score 1900, job 017whcxm; seed 2: score 1900, job 017werbk | Attempt: no zero-score candidate; FUNCTIONAL retained |
| `func_800176DC` (`main/game_80017618`) | 88 | diff: func_800176DC (main/game_80017618) (nonmatching): 28 differing lines, size 116 vs 88 bytes (score 1150) | Same-body prior farm: docs/hard/hard-m7-mainretry7.md:29 at 12a1629aea (`func_800176DC`) | Authorized exclusion: brief step 2 same-body run since 2026-11-19 |
| `Bearing_step_toward_angle` (`main/game_80031618`) | 112 | diff: Bearing_step_toward_angle (main/game_80031618) (nonmatching): 8 differing lines (score 105) | Same-body prior farm: docs/hard/hard-m7-mainretry7.md:30 at 12a1629aea (`Bearing_step_toward_angle`) | Authorized exclusion: brief step 2 same-body run since 2026-11-19 |
| `Cd_flush_marked_image_pages` (`main/game_80017618`) | 152 | diff: Cd_flush_marked_image_pages (main/game_80017618) (nonmatching): 38 differing lines, size 120 vs 152 bytes (score 4320) | Same-body prior farm: docs/hard/hard-m7-mainretry7.md:35 at 12a1629aea (`Cd_flush_marked_image_pages`) | Authorized exclusion: brief step 2 same-body run since 2026-11-19 |
| `Sound_stop_used_slots` (`main/game_80017618`) | 168 | diff: Sound_stop_used_slots (main/game_80017618) (nonmatching): 20 differing lines, size 152 vs 168 bytes (score 682) | seed 1: score 545, job 018jb0ke; seed 2: score 545, job 018ix0jm | Attempt: no zero-score candidate; FUNCTIONAL retained |
| `Actor_aim_turn_step` (`main/game_8003BE40`) | 192 | diff: Actor_aim_turn_step (main/game_8003BE40) (nonmatching): 27 differing lines, size 184 vs 192 bytes (score 752) | Same-body prior farm: docs/hard/hard-m7-mainretry7.md:39 at 12a1629aea (`func_80042094`) | Authorized exclusion: brief step 2 same-body run since 2026-11-19 |
| `Cd_read_buffer_start` (`main/game_80017618`) | 228 | diff: Cd_read_buffer_start (main/game_80017618) (nonmatching): 30 differing lines, size 232 vs 228 bytes (score 1303) | Same-body prior farm: docs/hard/hard-m7-mainretry7.md:41 at 12a1629aea (`Cd_read_buffer_start`) | Authorized exclusion: brief step 2 same-body run since 2026-11-19 |
| `Start_pair_digits_draw` (`main/game_8005ECE0`) | 236 | diff: Start_pair_digits_draw (main/game_8005ECE0) (nonmatching): 53 differing lines, size 248 vs 236 bytes (score 4005) | Same-body prior farm: docs/hard/hard-m7-mainretry7.md:42 at 12a1629aea (`Start_pair_digits_draw`) | Authorized exclusion: brief step 2 same-body run since 2026-11-19 |
| `Start_strip_digits_draw` (`main/game_8005ECE0`) | 240 | diff: Start_strip_digits_draw (main/game_8005ECE0) (nonmatching): 60 differing lines, size 252 vs 240 bytes (score 3495) | Same-body prior farm: docs/hard/hard-m7-mainretry7.md:43 at 12a1629aea (`Start_strip_digits_draw`) | Authorized exclusion: brief step 2 same-body run since 2026-11-19 |
| `Actor_test_pool_room` (`main/game_800358F0`) | 244 | diff: Actor_test_pool_room (main/game_800358F0) (nonmatching): 43 differing lines, size 240 vs 244 bytes (score 2410) | Same-body prior farm: docs/hard/hard-m7-mainretry7.md:44 at 12a1629aea (`Actor_test_pool_room`) | Authorized exclusion: brief step 2 same-body run since 2026-11-19 |
| `Fade_draw_overlay` (`main/game_80017618`) | 268 | diff: Fade_draw_overlay (main/game_80017618) (nonmatching): 24 differing lines, size 260 vs 268 bytes (score 310) | Same-body prior farm: docs/hard/hard-m7-mainretry7.md:45 at 12a1629aea (`Fade_draw_overlay`) | Authorized exclusion: brief step 2 same-body run since 2026-11-19 |
| `Stage_effect_pickup_test` (`main/game_80043F34`) | 296 | diff: Stage_effect_pickup_test (main/game_80043F34) (nonmatching): 7 differing lines (score 35) | seed 1: score none, job 018bh0ah; seed 2: score none, job 018bimk8 | Farm starts at score 0 but linked BASE differs by 7 lines; existing bound overrun remains refused (source comment, mainpromo6). |
| `func_80031F84` (`main/game_80031618`) | 308 | diff: func_80031F84 (main/game_80031618) (nonmatching): 5 differing lines (score 25) | seed 1: score 0, job 018r5lrj; seed 2: score 0, job 018r0g7q | Seed 1 narrows quadrants from s32 to unsigned short (M27); seed 2 inserts unsigned short new_var = quadrants (P13 narrow copy). Both refused; no linked promotion claimed. |
| `Shadow_queue_actor_unclamped` (`main/game_8002C794`) | 312 | diff: Shadow_queue_actor_unclamped (main/game_8002C794) (nonmatching): 64 differing lines, size 304 vs 312 bytes (score 2170) | Same-body prior farm: docs/hard/hard-m7-mainretry7.md:51 at 12a1629aea (`Shadow_queue_actor_unclamped`) | Authorized exclusion: brief step 2 same-body run since 2026-11-19 |
| `Screen_curtain_draw` (`main/game_800155A4`) | 324 | diff: Screen_curtain_draw (main/game_800155A4) (nonmatching): 74 differing lines, size 328 vs 324 bytes (score 3919) | Same-body prior farm: docs/hard/hard-m7-mainretry7.md:52 at 12a1629aea (`Screen_curtain_draw`) | Authorized exclusion: brief step 2 same-body run since 2026-11-19 |
| `func_8002C8CC` (`main/game_8002C794`) | 324 | diff: func_8002C8CC (main/game_8002C794) (nonmatching): 61 differing lines, size 312 vs 324 bytes (score 2137) | seed 1: score 1065, job 045c42fr, 27 saved diff lines; seed 2: score 1070, job 045zhxvv, 47 saved diff lines | Attempt: both searches ran using the scratch alias; FUNCTIONAL retained |
| `Pool_flush_pending_frees` (`main/game_80031618`) | 328 | diff: Pool_flush_pending_frees (main/game_80031618) (nonmatching): 42 differing lines (score 1510) | seed 1: score 840, job 0192e6y8; seed 2: score 940, job 01925a80 | Attempt: no zero-score candidate; FUNCTIONAL retained |
| `Cd_supervise` (`main/game_80017618`) | 336 | diff: Cd_supervise (main/game_80017618) (nonmatching): 37 differing lines, size 340 vs 336 bytes (score 875) | seed 1: score 185, job 0196wamj; seed 2: score 185, job 0197ik22 | Attempt: no zero-score candidate; FUNCTIONAL retained |
| `Camera_build_eye` (`main/game_8001DDE4`) | 368 | diff: Camera_build_eye (main/game_8001DDE4) (nonmatching): 63 differing lines, size 364 vs 368 bytes (score 2503) | Same-body prior farm: docs/hard/hard-m7-mainretry7.md:56 at 12a1629aea (`func_8001E550`) | Authorized exclusion: brief step 2 same-body run since 2026-11-19 |
| `Score_records_init` (`main/game_80064060`) | 396 | diff: Score_records_init (main/game_80064060) (nonmatching): 76 differing lines, size 372 vs 396 bytes (score 3285) | Same-body prior farm: docs/hard/hard-m7-mainretry7.md:58 at 12a1629aea (`func_80067E6C`) | Authorized exclusion: brief step 2 same-body run since 2026-11-19 |
| `Nearobj_collide_pairs` (`main/game_8003450C`) | 416 | diff: Nearobj_collide_pairs (main/game_8003450C) (nonmatching): 51 differing lines (score 2893) | Same-body prior farm: docs/hard/hard-m7-mainretry7.md:61 at 12a1629aea (`Nearobj_collide_pairs`) | Authorized exclusion: brief step 2 same-body run since 2026-11-19 |
| `Sound_init` (`main/game_80017618`) | 436 | diff: Sound_init (main/game_80017618) (nonmatching): 38 differing lines (score 950) | seed 1: score 130, job 0459gnfd, 30 saved diff lines; seed 2: score 130, job 0459cohd, 28 saved diff lines | Attempt: exclusion withdrawn because de50f09079 changed the clear loop after the cited runs; FUNCTIONAL retained |
| `Player_start_hit_effect` (`main/game_8003545C`) | 452 | diff: Player_start_hit_effect (main/game_8003545C) (nonmatching): 17 differing lines, size 432 vs 452 bytes (score 1000) | Same-body prior farm: docs/hard/hard-m7-mainretry7.md:70 at 12a1629aea (`Player_start_hit_effect`) | Authorized exclusion: brief step 2 same-body run since 2026-11-19 |
| `Start_bar_draw` (`main/game_8005ECE0`) | 548 | diff: Start_bar_draw (main/game_8005ECE0) (nonmatching): 20 differing lines (score 900) | seed 1: score 140, job 019iherz; seed 2: score 210, job 019iaov4 | Attempt: no zero-score candidate; FUNCTIONAL retained |
| `Actor_pools_update_distances` (`main/game_800358F0`) | 552 | diff: Actor_pools_update_distances (main/game_800358F0) (nonmatching): 58 differing lines, size 520 vs 552 bytes (score 3075) | Same-body prior farm: docs/hard/hard-m7-mainretry7.md:79 at 12a1629aea (`Actor_pools_update_distances`) | Authorized exclusion: brief step 2 same-body run since 2026-11-19 |
| `Camera_scene_reset` (`main/game_80037534`) | 588 | diff: Camera_scene_reset (main/game_80037534) (nonmatching): 8 differing lines (score 245) | seed 1: score 380, job 019lyxqh; seed 2: score 410, job 019m5lp2 | Attempt: no zero-score candidate; FUNCTIONAL retained |
| `StgFx_step_effect` (`main/game_80043F34`) | 592 | diff: StgFx_step_effect (main/game_80043F34) (nonmatching): 43 differing lines, size 576 vs 592 bytes (score 1335) | Same-body prior farm: docs/hard/hard-m7-mainretry7.md:83 at 12a1629aea (`StgFx_step_effect`) | Authorized exclusion: brief step 2 same-body run since 2026-11-19 |
| `Stage_idx_break_cell_step` (`main/game_80037534`) | 648 | diff: Stage_idx_break_cell_step (main/game_80037534) (nonmatching): MATCH | seed 1: score 40, job 019xys6i; seed 2: score 40, job 019y3y6g | BASE MATCH retained FUNCTIONAL: refused IDX/scratch/frame shaping (mainpromo7). |
| `Cd_state_read_range` (`main/game_80017618`) | 688 | diff: Cd_state_read_range (main/game_80017618) (nonmatching): 61 differing lines, size 680 vs 688 bytes (score 1155) | seed 1: score 595, job 01a27v9y; seed 2: score 595, job 01a27ih2 | Attempt: no zero-score candidate; FUNCTIONAL retained |
| `Math_steer_direction` (`main/actor_anim`) | 696 | diff: Math_steer_direction (main/actor_anim) (nonmatching): 99 differing lines, size 780 vs 696 bytes (score 3508) | Same-body prior farm: docs/hard/hard-m7-mainretry7.md:89 at 12a1629aea (`Math_steer_direction`) | Authorized exclusion: brief step 2 same-body run since 2026-11-19 |
| `Player_step_request` (`main/game_80063BA8`) | 704 | diff: Player_step_request (main/game_80063BA8) (nonmatching): MATCH | seed 1: score none, job 01ad7uln; seed 2: score none, job 01ad7q2o | BASE MATCH retained FUNCTIONAL: unresolved request-table bound (mainpromo7). |
| `Actor_action_aim_target` (`main/game_8003BE40`) | 712 | diff: Actor_action_aim_target (main/game_8003BE40) (nonmatching): 1 differing line (score 200) | Same-body prior farm: docs/hard/hard-m7-mainretry7.md:94 at 12a1629aea (`func_8003EEC0`) | Authorized exclusion: brief step 2 same-body run since 2026-11-19 |
| `StgFx_spray` (`main/game_80043F34`) | 764 | diff: StgFx_spray (main/game_80043F34) (nonmatching): 24 differing lines (score 146) | Same-body prior farm: docs/hard/hard-m7-mainretry7.md:98 at 12a1629aea (`StgFx_spray`) | Authorized exclusion: brief step 2 same-body run since 2026-11-19 |
| `Load_screen_spin_step` (`main/game_80017618`) | 796 | diff: Load_screen_spin_step (main/game_80017618) (nonmatching): 156 differing lines, size 812 vs 796 bytes (score 6773) | Same-body prior farm: docs/hard/hard-m7-mainretry7.md:102 at 12a1629aea (`Load_screen_spin_step`) | Authorized exclusion: brief step 2 same-body run since 2026-11-19 |
| `Effect_scale_start` (`main/game_80047318`) | 848 | diff: Effect_scale_start (main/game_80047318) (nonmatching): 71 differing lines, size 868 vs 848 bytes (score 3948) | Same-body prior farm: docs/hard/hard-m7-mainretry7.md:104 at 12a1629aea (`Effect_scale_start`) | Authorized exclusion: brief step 2 same-body run since 2026-11-19 |
| `Camera_build_orbit_matrix` (`main/game_80037534`) | 880 | diff: Camera_build_orbit_matrix (main/game_80037534) (nonmatching): 40 differing lines (score 1050) | seed 1: score 1230, job 01ahrwj4; seed 2: score 1230, job 01ahng6o | Attempt: no zero-score candidate; FUNCTIONAL retained |
| `Support_draw_weapon_gauge` (`support/text`) | 892 | diff: Support_draw_weapon_gauge (support/text) (nonmatching): 196 differing lines, size 856 vs 892 bytes (score 11631) | seed 1: score 5845, job 01bhc2z4; seed 2: score 6205, job 01atgvt1 | Attempt: no zero-score candidate; FUNCTIONAL retained |
| `Sound_mixer_step` (`main/game_80017618`) | 1024 | Not measured: size exclusion | Not launched | Authorized exclusion: brief step 2 (>1,000 B) |
| `Stage_pickup_spray` (`main/game_80043F34`) | 1028 | Not measured: size exclusion | Not launched | Authorized exclusion: brief step 2 (>1,000 B) |
| `Fx_grid_draw` (`main/game_80064060`) | 1040 | Not measured: size exclusion | Not launched | Authorized exclusion: brief step 2 (>1,000 B) |
| `Effect_scale_step_fade` (`main/game_80047318`) | 1064 | Not measured: size exclusion | Not launched | Authorized exclusion: brief step 2 (>1,000 B) |
| `Stage_idx_apply_choices` (`main/game_80037534`) | 1068 | Not measured: size exclusion | Not launched | Authorized exclusion: brief step 2 (>1,000 B) |
| `Debug_draw_crash_screen` (`main/game`) | 1228 | Not measured: size exclusion | Not launched | Authorized exclusion: brief step 2 (>1,000 B) |
| `Start_down_menu_step` (`main/game_8005ECE0`) | 1256 | Not measured: size exclusion | Not launched | Authorized exclusion: brief step 2 (>1,000 B) |
| `Stage_fade_step` (`main/game_80043F34`) | 1296 | Not measured: size exclusion | Not launched | Authorized exclusion: brief step 2 (>1,000 B) |
| `Nearobj_pick_screen_centre` (`main/game_8003450C`) | 1444 | Not measured: size exclusion | Not launched | Authorized exclusion: brief step 2 (>1,000 B) |
| `Load_screen_close_ring` (`main/game_80017618`) | 1624 | Not measured: size exclusion | Not launched | Authorized exclusion: brief step 2 (>1,000 B) |
| `Actor_anim_decode_frames` (`main/actor_anim`) | 1996 | Not measured: size exclusion | Not launched | Authorized exclusion: brief step 2 (>1,000 B) |
| `Nearobj_pair_collide` (`main/game_8003450C`) | 2060 | Not measured: size exclusion | Not launched | Authorized exclusion: brief step 2 (>1,000 B) |
| `Support_draw_weapon_list` (`support/text`) | 2920 | Not measured: size exclusion | Not launched | Authorized exclusion: brief step 2 (>1,000 B) |
| `Cd_state_read_chunks` (`main/game_80017618`) | 3236 | Not measured: size exclusion | Not launched | Authorized exclusion: brief step 2 (>1,000 B) |

## Seed results (retained summary before scratch deletion)

Permuter scores are not tools/diff.py scores. The lines column is the number of physical lines in the saved permuter diff.txt, including context and headers, not a linked differing-instruction count. Candidates were never installed; nonzero results are search evidence only.

| Function | Seed | State | Farm job | Best score | Saved diff.txt lines | Farm terminal result |
|---|---:|---|---|---:|---:|---|
| `Stack_switch_high` | 1 | done | 017whcxm | 1900 | 12 | permute_farm: job 017whcxm on newfarm: node=newfarm cpus=2 rc=124 secs=1500 peak_kb=260788 |
| `Stack_switch_high` | 2 | done | 017werbk | 1900 | 11 | permute_farm: job 017werbk on big-box: node=big-box cpus=2 rc=124 secs=1500 peak_kb=259864 |
| `Sound_stop_used_slots` | 1 | done | 018jb0ke | 545 | 17 | permute_farm: job 018jb0ke on newfarm: node=newfarm cpus=2 rc=124 secs=1500 peak_kb=259916 |
| `Sound_stop_used_slots` | 2 | done | 018ix0jm | 545 | 15 | permute_farm: job 018ix0jm on big-box: node=big-box cpus=2 rc=124 secs=1500 peak_kb=263328 |
| `Stage_effect_pickup_test` | 1 | done | 018bh0ah | none | N/A | permute_farm: job 018bh0ah on newfarm: node=newfarm cpus=2 rc=0 secs=1 peak_kb=15432 |
| `Stage_effect_pickup_test` | 2 | done | 018bimk8 | none | N/A | permute_farm: job 018bimk8 on newfarm: node=newfarm cpus=2 rc=0 secs=1 peak_kb=14712 |
| `func_80031F84` | 1 | done | 018r5lrj | 0 | 11 | permute_farm: job 018r5lrj on newfarm: node=newfarm cpus=2 rc=0 secs=37 peak_kb=224440 |
| `func_80031F84` | 2 | done | 018r0g7q | 0 | 22 | permute_farm: job 018r0g7q on newfarm: node=newfarm cpus=2 rc=0 secs=39 peak_kb=211340 |
| `func_8002C8CC` | 1 | failed | none | N/A | N/A | preparation failed; no farm job |
| `func_8002C8CC` | 2 | failed | none | N/A | N/A | preparation failed; no farm job |
| `Pool_flush_pending_frees` | 1 | done | 0192e6y8 | 840 | 35 | permute_farm: job 0192e6y8 on chris-box: node=chris-box cpus=2 rc=124 secs=1500 peak_kb=267224 |
| `Pool_flush_pending_frees` | 2 | done | 01925a80 | 940 | 22 | permute_farm: job 01925a80 on newfarm: node=newfarm cpus=2 rc=124 secs=1500 peak_kb=260660 |
| `Cd_supervise` | 1 | done | 0196wamj | 185 | 29 | permute_farm: job 0196wamj on chris-box: node=chris-box cpus=2 rc=124 secs=1500 peak_kb=278164 |
| `Cd_supervise` | 2 | done | 0197ik22 | 185 | 20 | permute_farm: job 0197ik22 on newfarm: node=newfarm cpus=2 rc=124 secs=1500 peak_kb=260084 |
| `Start_bar_draw` | 1 | done | 019iherz | 140 | 27 | permute_farm: job 019iherz on newfarm: node=newfarm cpus=2 rc=124 secs=1501 peak_kb=263988 |
| `Start_bar_draw` | 2 | done | 019iaov4 | 210 | 18 | permute_farm: job 019iaov4 on newfarm: node=newfarm cpus=2 rc=124 secs=1501 peak_kb=240348 |
| `Camera_scene_reset` | 1 | done | 019lyxqh | 380 | 16 | permute_farm: job 019lyxqh on newfarm: node=newfarm cpus=2 rc=124 secs=1500 peak_kb=263924 |
| `Camera_scene_reset` | 2 | done | 019m5lp2 | 410 | 17 | permute_farm: job 019m5lp2 on newfarm: node=newfarm cpus=2 rc=124 secs=1500 peak_kb=262668 |
| `Stage_idx_break_cell_step` | 1 | done | 019xys6i | 40 | 24 | permute_farm: job 019xys6i on newfarm: node=newfarm cpus=2 rc=124 secs=1500 peak_kb=264060 |
| `Stage_idx_break_cell_step` | 2 | done | 019y3y6g | 40 | 26 | permute_farm: job 019y3y6g on big-box: node=big-box cpus=2 rc=124 secs=1500 peak_kb=264104 |
| `Cd_state_read_range` | 1 | done | 01a27v9y | 595 | 27 | permute_farm: job 01a27v9y on newfarm: node=newfarm cpus=2 rc=124 secs=1500 peak_kb=262968 |
| `Cd_state_read_range` | 2 | done | 01a27ih2 | 595 | 27 | permute_farm: job 01a27ih2 on newfarm: node=newfarm cpus=2 rc=124 secs=1500 peak_kb=263664 |
| `Player_step_request` | 1 | done | 01ad7uln | none | N/A | permute_farm: job 01ad7uln on chris-box: node=chris-box cpus=2 rc=124 secs=1500 peak_kb=281352 |
| `Player_step_request` | 2 | done | 01ad7q2o | none | N/A | permute_farm: job 01ad7q2o on chris-box: node=chris-box cpus=2 rc=124 secs=1500 peak_kb=303132 |
| `Camera_build_orbit_matrix` | 1 | done | 01ahrwj4 | 1230 | 31 | permute_farm: job 01ahrwj4 on newfarm: node=newfarm cpus=2 rc=124 secs=1500 peak_kb=240016 |
| `Camera_build_orbit_matrix` | 2 | done | 01ahng6o | 1230 | 15 | permute_farm: job 01ahng6o on chris-box: node=chris-box cpus=2 rc=124 secs=1500 peak_kb=271648 |
| `Support_draw_weapon_gauge` | 1 | done | 01bhc2z4 | 5845 | 169 | permute_farm: job 01bhc2z4 on newfarm: node=newfarm cpus=2 rc=124 secs=1500 peak_kb=265324 |
| `Support_draw_weapon_gauge` | 2 | done | 01atgvt1 | 6205 | 82 | permute_farm: job 01atgvt1 on aramis-farm: node=aramis-farm cpus=2 rc=124 secs=1500 peak_kb=267884 |

## Historical body proof

For the 31 historical exclusions, each function is pinned by its address in `config/symbols.us.main.txt`. Comparing against 12a1629aea (mainretry7) or c10434e398 (permsweep1), function, data-symbol and local identifiers differ; no literal, type or operator token differs. Every cited row records a completed farm run since 2026-11-19.

## Acceptance and carried work

- `func_80031F84`: Seed 1 narrows quadrants from s32 to unsigned short (M27); seed 2 inserts unsigned short new_var = quadrants (P13 narrow copy). Both refused; no linked promotion claimed.
- `Stage_effect_pickup_test`: Farm starts at score 0 but linked BASE differs by 7 lines; existing bound overrun remains refused (source comment, mainpromo6).
- `Stage_idx_break_cell_step`: BASE MATCH retained FUNCTIONAL: refused IDX/scratch/frame shaping (mainpromo7).
- `Player_step_request`: BASE MATCH retained FUNCTIONAL: unresolved request-table bound (mainpromo7).
- `func_8002C8CC` (original attempt): both imports failed before submission: `extern s32 Shadow_queue_count_view[] _permuter_ignore_line __asm__("Shadow_queue_count");`, importer reports syntax error before `_permuter_ignore_line` around line 895. This did not prevent fresh searches: the scratch-only alias workaround is documented in `docs/hard/hard-m7-mainretry7.md:165-172` and applied in m7-mainperm2fix r1 below. A general importer repair is optional tooling work, not a blocker. The original preparation failure is not a completed farm search.
- All other nonzero results remain uninstalled. No candidate is accepted merely for its lower permuter score. No naming pass is due because nothing was promoted.

The resumed worktree includes interleaved stperm3/namecarry1 commits and a master merge while this task was parked. Those changes are not attributed to this sweep. fnltriage1 is updated only in the assigned rows, with fresh BASE linked figures; search scores are recorded here separately.

## Fix-round seed results (m7-mainperm2fix r1)

The searches used lane6 at `0487c73cd7fb015308e751774415f00d467fb67a` and four independently prepared seeds
with `--where any --time 25m --deadline 1800 --cores 2`. Servbot j2450 exited 0. All four farm jobs
used the full 1,500-second budget and returned their best saved candidate. Saved diff line counts include
context and headers.

| Function | Seed | Job ID | State / outcome | Deadline (s) | Best score | Saved diff.txt lines |
|---|---:|---|---|---:|---:|---:|
| `Sound_init` | 1 | 0459gnfd | done, rc=124 at 1500 s | 1800 | 130 | 30 |
| `Sound_init` | 2 | 0459cohd | done, rc=124 at 1500 s | 1800 | 130 | 28 |
| `func_8002C8CC` | 1 | 045c42fr | done, rc=124 at 1500 s | 1800 | 1065 | 27 |
| `func_8002C8CC` | 2 | 045zhxvv | done, rc=124 at 1500 s | 1800 | 1070 | 47 |

`Sound_init`'s old evidence was on c10434e398. Commit de50f09079 retyped `D_80098AD0` as `SeqSlot[5]`
and changed the clear loop to `((u8 *)&D_80098AD0)[i] = 0xFF;`. Both new jobs used that body.

For each `func_8002C8CC` package, `permute.check_target` confirmed identical instructions and relocations
between the scratch alias package's base object and the tree's NON_MATCHING object before submission.
The workaround was applied to the scratch importer input only.
