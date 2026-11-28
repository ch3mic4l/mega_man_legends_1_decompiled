# m7-mainperm1 r1: farm permuter sweep

Worktree: `/home/chris/MML1-swfix`, branch `swfix`.
BASE: `4c46b912b12874372062e76279f11ec53c31f058` (clean master merge, byte-identical check passed).

70 class C rows in the three assigned units: 33 at most 1,000 B; 37 larger rows excluded by P11/P15. Fresh BASE comparisons below use `tools/diff.py FUNC --unit UNIT --nonmatching` with current linked ELF and regenerated expected objects. Prior exclusions compare exact definition tokens with the actual run-date commit, following the hard-log rename history. No game body edited.

Sweep: 18 functions, three seeds each; 54 concurrent clients, 2 cores per farm job, `--where any --time 25m --deadline 1800 --queue-wait 7200`. Completed: all 54 clients done (Servbot j2435 exit 0). No promotions or game-body edits. Farm scores use the standalone permuter context and are not linked comparisons.

| Function | Unit | Bytes | BASE figure | Permuter best | Outcome / evidence |
|---|---|---|---|---|---|
| `Table_copy_row8` | `main/game_8002D004` | 76 | diff: Table_copy_row8 (main/game_8002D004) (nonmatching): MATCH | score 0; lines not reported by permuter | FUNCTIONAL retained: BASE MATCH still uses the unclassed two-word local copy (P13/M14; fnltriage1); no registered functest for FAKEMATCH. |
| `Moji_cmd_call_selected` | `main/game_800485E4` | 112 | diff: Moji_cmd_call_selected (main/game_800485E4) (nonmatching): 10 differing lines, size 120 vs 112 bytes (score 510) | score 0; lines not reported by permuter | FUNCTIONAL retained: all three zero-score seeds change func_8001DA8C from void to incompatible return types (seeds 1/2 volatile unsigned int, seed 3 unsigned char); seed 1 also adds a narrow scheduling copy (P13). No legal hit. |
| `Model_draw_jointed_pools_unflagged` | `main/game_8002D004` | 144 | diff: Model_draw_jointed_pools_unflagged (main/game_8002D004) (nonmatching): 12 differing lines, size 136 vs 144 bytes (score 698) | not rerun | Excluded: previous farm on identical body; docs/hard/hard-m7-mainretry7.md:34 at 5ebb00584dbae24d3ebbbdf3a6f07ec5d1e86b60 (2026-11-22); identical definition tokens |
| `Moji_frame_step` | `main/game_800485E4` | 304 | diff: Moji_frame_step (main/game_800485E4) (nonmatching): 24 differing lines, size 296 vs 304 bytes (score 2130) | not rerun | Excluded: previous farm on identical body; docs/hard/hard-m7-mainretry7.md:49 at 5ebb00584dbae24d3ebbbdf3a6f07ec5d1e86b60 (2026-11-22); identical definition tokens |
| `Map_draw_queued_tiles` | `main/game_800203A8` | 380 | diff: Map_draw_queued_tiles (main/game_800203A8) (nonmatching): 11 differing lines (score 255) | not rerun | Excluded: previous farm on identical body; docs/hard/hard-m7-mainretry7.md:57 at 5ebb00584dbae24d3ebbbdf3a6f07ec5d1e86b60 (2026-11-22); identical definition tokens |
| `Map_walk_models_mode01` | `main/game_800203A8` | 416 | diff: Map_walk_models_mode01 (main/game_800203A8) (nonmatching): 22 differing lines (score 823) | not rerun | Excluded: previous farm on identical body; docs/hard/hard-m7-mainretry7.md:59 at 5ebb00584dbae24d3ebbbdf3a6f07ec5d1e86b60 (2026-11-22); identical definition tokens |
| `Map_walk_models_mode23` | `main/game_800203A8` | 416 | diff: Map_walk_models_mode23 (main/game_800203A8) (nonmatching): 22 differing lines (score 823) | not rerun | Excluded: previous farm on identical body; docs/hard/hard-m7-mainretry7.md:60 at 5ebb00584dbae24d3ebbbdf3a6f07ec5d1e86b60 (2026-11-22); identical definition tokens |
| `Tile_draw_by_depth` | `main/game_800203A8` | 424 | diff: Tile_draw_by_depth (main/game_800203A8) (nonmatching): 24 differing lines, size 420 vs 424 bytes (score 820) | score 6445; lines not reported by permuter | FUNCTIONAL retained: no zero-score result; production body unchanged. |
| `Model_draw_jointed_pools` | `main/game_800203A8` | 432 | diff: Model_draw_jointed_pools (main/game_800203A8) (nonmatching): 79 differing lines, size 364 vs 432 bytes (score 7797) | not rerun | Excluded: previous farm on identical body; docs/hard/hard-m7-mainretry7.md:63 at 5ebb00584dbae24d3ebbbdf3a6f07ec5d1e86b60 (2026-11-22); identical definition tokens |
| `Mesh_draw_gouraud_tris` | `main/game_800203A8` | 436 | diff: Mesh_draw_gouraud_tris (main/game_800203A8) (nonmatching): 49 differing lines, size 416 vs 436 bytes (score 1440) | not rerun | Excluded: previous farm on identical body; docs/hard/hard-m7-mainretry7.md:65 at 5ebb00584dbae24d3ebbbdf3a6f07ec5d1e86b60 (2026-11-22); identical definition tokens |
| `func_8004B414` | `main/game_800485E4` | 440 | diff: func_8004B414 (main/game_800485E4) (nonmatching): 24 differing lines, size 408 vs 440 bytes (score 1635) | score 865; lines not reported by permuter | FUNCTIONAL retained: no zero-score result; production body unchanged. |
| `Table_lookup_entry` | `main/game_8002D004` | 444 | diff: Table_lookup_entry (main/game_8002D004) (nonmatching): 7 differing lines (score 35) | score 10; no improvement over standalone base; lines not reported by permuter | FUNCTIONAL retained: no zero-score result; production body unchanged. |
| `Map_clip_diamond` | `main/game_800485E4` | 448 | diff: Map_clip_diamond (main/game_800485E4) (nonmatching): 87 differing lines, size 428 vs 448 bytes (score 4895) | score 2820; lines not reported by permuter | FUNCTIONAL retained: no zero-score result; production body unchanged. |
| `func_8005382C` | `main/game_800485E4` | 476 | diff: func_8005382C (main/game_800485E4) (nonmatching): 18 differing lines (score 98) | not rerun | Excluded: previous farm on identical body; docs/hard/hard-m7-mainretry7.md:71 at 5ebb00584dbae24d3ebbbdf3a6f07ec5d1e86b60 (2026-11-22); identical definition tokens |
| `Mesh_draw_gouraud_quads` | `main/game_800203A8` | 484 | diff: Mesh_draw_gouraud_quads (main/game_800203A8) (nonmatching): 31 differing lines, size 464 vs 484 bytes (score 1360) | not rerun | Excluded: previous farm on identical body; docs/hard/hard-m7-mainretry7.md:72 at 5ebb00584dbae24d3ebbbdf3a6f07ec5d1e86b60 (2026-11-22); identical definition tokens |
| `Actor_draw_all` | `main/game_800203A8` | 500 | diff: Actor_draw_all (main/game_800203A8) (nonmatching): 32 differing lines (score 355) | score 225; no improvement over standalone base; lines not reported by permuter | FUNCTIONAL retained: no zero-score result; production body unchanged. |
| `Hud_draw_weapon_gauge` | `main/game_800485E4` | 520 | diff: Hud_draw_weapon_gauge (main/game_800485E4) (nonmatching): 62 differing lines, size 504 vs 520 bytes (score 1338) | score 790; lines not reported by permuter | FUNCTIONAL retained: no zero-score result; production body unchanged. |
| `Moji_build_window_prims` | `main/game_800485E4` | 556 | diff: Moji_build_window_prims (main/game_800485E4) (nonmatching): 51 differing lines, size 552 vs 556 bytes (score 2970) | not rerun | Excluded: previous farm on identical body; docs/hard/hard-m7-mainretry7.md:80 at 5ebb00584dbae24d3ebbbdf3a6f07ec5d1e86b60 (2026-11-22); identical definition tokens |
| `Map_ground_height` | `main/game_800485E4` | 572 | diff: Map_ground_height (main/game_800485E4) (nonmatching): 58 differing lines, size 592 vs 572 bytes (score 1977) | not rerun | Excluded: previous farm on identical body; docs/hard/hard-m7-mainretry7.md:81 at 5ebb00584dbae24d3ebbbdf3a6f07ec5d1e86b60 (2026-11-22); identical definition tokens |
| `Moji_cmd_E4_answer_swap` | `main/game_800485E4` | 636 | diff: Moji_cmd_E4_answer_swap (main/game_800485E4) (nonmatching): 33 differing lines, size 628 vs 636 bytes (score 557) | score 190; lines not reported by permuter | FUNCTIONAL retained: no zero-score result; production body unchanged. |
| `Pool_reset_actor_pools` | `main/game_8002D004` | 680 | diff: Pool_reset_actor_pools (main/game_8002D004) (nonmatching): 116 differing lines, size 548 vs 680 bytes (score 6820) | score 6095; lines not reported by permuter | FUNCTIONAL retained: no zero-score result; production body unchanged. |
| `Map_probe_trigger_part` | `main/game_800485E4` | 696 | diff: Map_probe_trigger_part (main/game_800485E4) (nonmatching): 54 differing lines, size 728 vs 696 bytes (score 1112) | score 0; lines not reported by permuter | FUNCTIONAL retained: zero-score hit replaces overlap-safe snapshot with direct aggregate copy (known 0xBC overlap regression), parks scratchpad constant, and wraps loop in F1; F1 alone does not legalize the other changes. |
| `Map_wall_resolve_diagonal` | `main/game_800485E4` | 724 | diff: Map_wall_resolve_diagonal (main/game_800485E4) (nonmatching): 14 differing lines (score 70) | score 0; lines not reported by permuter | FUNCTIONAL retained: zero-score hit adds dx++; dx--; cancelling operations (M1/P13), no allowed FAKEMATCH class. |
| `Effect_draw_queued_squares` | `main/game_8002D004` | 740 | diff: Effect_draw_queued_squares (main/game_8002D004) (nonmatching): 125 differing lines, size 824 vs 740 bytes (score 6927) | score 17215; lines not reported by permuter | FUNCTIONAL retained: no zero-score result; production body unchanged. |
| `Map_clip_octagon` | `main/game_800485E4` | 764 | diff: Map_clip_octagon (main/game_800485E4) (nonmatching): 138 differing lines, size 700 vs 764 bytes (score 5965) | score 5660; lines not reported by permuter | FUNCTIONAL retained: no zero-score result; production body unchanged. |
| `Map_probe_ceiling` | `main/game_800485E4` | 764 | diff: Map_probe_ceiling (main/game_800485E4) (nonmatching): 106 differing lines, size 768 vs 764 bytes (score 3627) | score 2085; lines not reported by permuter | FUNCTIONAL retained: no zero-score result; production body unchanged. |
| `Scene_draw_step` | `main/game_800203A8` | 852 | diff: Scene_draw_step (main/game_800203A8) (nonmatching): 111 differing lines, size 812 vs 852 bytes (score 4351) | score 14470; lines not reported by permuter | FUNCTIONAL retained: no zero-score result; production body unchanged. |
| `func_80048EA4` | `main/game_800485E4` | 872 | diff: func_80048EA4 (main/game_800485E4) (nonmatching): 66 differing lines, size 904 vs 872 bytes (score 1207) | score 90; lines not reported by permuter | FUNCTIONAL retained: no zero-score result; production body unchanged. |
| `Moji_cmd_B8_answer_list_build` | `main/game_800485E4` | 928 | diff: Moji_cmd_B8_answer_list_build (main/game_800485E4) (nonmatching): 74 differing lines (score 2538) | not rerun | Excluded: previous farm on identical body; docs/hard/hard-m7-mainretry7.md:108 at 5ebb00584dbae24d3ebbbdf3a6f07ec5d1e86b60 (2026-11-22); identical definition tokens |
| `Player_draw_prepare` | `main/game_800203A8` | 932 | diff: Player_draw_prepare (main/game_800203A8) (nonmatching): 116 differing lines, size 860 vs 932 bytes (score 4905) | score 9380; lines not reported by permuter | FUNCTIONAL retained: no zero-score result; production body unchanged. |
| `Effect_draw_radial_mesh` | `main/game_800203A8` | 936 | diff: Effect_draw_radial_mesh (main/game_800203A8) (nonmatching): 140 differing lines, size 908 vs 936 bytes (score 6110) | not rerun | Excluded: previous farm on identical body; docs/hard/hard-m7-mainretry7.md:110 at 5ebb00584dbae24d3ebbbdf3a6f07ec5d1e86b60 (2026-11-22); identical definition tokens |
| `Model_block_draw` | `main/game_8002D004` | 984 | diff: Model_block_draw (main/game_8002D004) (nonmatching): 214 differing lines, size 992 vs 984 bytes (score 14197) | not rerun | Excluded: previous farm on identical body; docs/hard/hard-m7-mainretry7.md:111 at 5ebb00584dbae24d3ebbbdf3a6f07ec5d1e86b60 (2026-11-22); identical definition tokens |
| `Mesh_draw_colour_attributes` | `main/game_800203A8` | 996 | diff: Mesh_draw_colour_attributes (main/game_800203A8) (nonmatching): 151 differing lines (score 3201) | not rerun | Excluded: previous farm on identical body; docs/hard/hard-m7-mainretry7.md:112 at 5ebb00584dbae24d3ebbbdf3a6f07ec5d1e86b60 (2026-11-22); identical definition tokens |
| `Map_edge_move_nearer` | `main/game_800485E4` | 1032 | not required: size exclusion | not rerun | Excluded: over 1,000 B; FUNCTIONAL-first (P15). |
| `func_80049C54` | `main/game_800485E4` | 1036 | not required: size exclusion | not rerun | Excluded: over 1,000 B; FUNCTIONAL-first (P15). |
| `Model_draw_jointed_block` | `main/game_800203A8` | 1072 | not required: size exclusion | not rerun | Excluded: over 1,000 B; FUNCTIONAL-first (P15). |
| `Model_draw_block_bounded` | `main/game_800203A8` | 1088 | not required: size exclusion | not rerun | Excluded: over 1,000 B; FUNCTIONAL-first (P15). |
| `func_8002EA50` | `main/game_8002D004` | 1088 | not required: size exclusion | not rerun | Excluded: over 1,000 B; FUNCTIONAL-first (P15). |
| `Map_wall_probe` | `main/game_800485E4` | 1112 | not required: size exclusion | not rerun | Excluded: over 1,000 B; FUNCTIONAL-first (P15). |
| `Hud_step` | `main/game_800485E4` | 1128 | not required: size exclusion | not rerun | Excluded: over 1,000 B; FUNCTIONAL-first (P15). |
| `Map_edge_move` | `main/game_800485E4` | 1136 | not required: size exclusion | not rerun | Excluded: over 1,000 B; FUNCTIONAL-first (P15). |
| `Map_trigger_lookup` | `main/game_800485E4` | 1140 | not required: size exclusion | not rerun | Excluded: over 1,000 B; FUNCTIONAL-first (P15). |
| `Mesh_draw_textured` | `main/game_800203A8` | 1152 | not required: size exclusion | not rerun | Excluded: over 1,000 B; FUNCTIONAL-first (P15). |
| `Effect_draw_queued_sprites` | `main/game_8002D004` | 1172 | not required: size exclusion | not rerun | Excluded: over 1,000 B; FUNCTIONAL-first (P15). |
| `Model_draw_jointed_unflagged` | `main/game_8002D004` | 1252 | not required: size exclusion | not rerun | Excluded: over 1,000 B; FUNCTIONAL-first (P15). |
| `func_8002EE90` | `main/game_8002D004` | 1304 | not required: size exclusion | not rerun | Excluded: over 1,000 B; FUNCTIONAL-first (P15). |
| `Moji_cmd_CE_name_entry` | `main/game_800485E4` | 1316 | not required: size exclusion | not rerun | Excluded: over 1,000 B; FUNCTIONAL-first (P15). |
| `Backdrop_draw_layers` | `main/game_800203A8` | 1320 | not required: size exclusion | not rerun | Excluded: over 1,000 B; FUNCTIONAL-first (P15). |
| `Model_draw_billboard` | `main/game_800203A8` | 1344 | not required: size exclusion | not rerun | Excluded: over 1,000 B; FUNCTIONAL-first (P15). |
| `Model_split_quad` | `main/game_800203A8` | 1344 | not required: size exclusion | not rerun | Excluded: over 1,000 B; FUNCTIONAL-first (P15). |
| `Model_split_quad_copy` | `main/game_800203A8` | 1344 | not required: size exclusion | not rerun | Excluded: over 1,000 B; FUNCTIONAL-first (P15). |
| `Tile_split_quad` | `main/game_800203A8` | 1344 | not required: size exclusion | not rerun | Excluded: over 1,000 B; FUNCTIONAL-first (P15). |
| `Contact_test_object` | `main/game_800485E4` | 1568 | not required: size exclusion | not rerun | Excluded: over 1,000 B; FUNCTIONAL-first (P15). |
| `Contact_push_out` | `main/game_800485E4` | 1620 | not required: size exclusion | not rerun | Excluded: over 1,000 B; FUNCTIONAL-first (P15). |
| `Map_draw_tiles` | `main/game_800203A8` | 1700 | not required: size exclusion | not rerun | Excluded: over 1,000 B; FUNCTIONAL-first (P15). |
| `Tile_draw` | `main/game_800203A8` | 1740 | not required: size exclusion | not rerun | Excluded: over 1,000 B; FUNCTIONAL-first (P15). |
| `Mesh_draw_sequential_colours` | `main/game_800203A8` | 1744 | not required: size exclusion | not rerun | Excluded: over 1,000 B; FUNCTIONAL-first (P15). |
| `Mesh_draw_indexed_colours` | `main/game_800203A8` | 1796 | not required: size exclusion | not rerun | Excluded: over 1,000 B; FUNCTIONAL-first (P15). |
| `Map_collide_move` | `main/game_800485E4` | 1820 | not required: size exclusion | not rerun | Excluded: over 1,000 B; FUNCTIONAL-first (P15). |
| `Moji_cmd_E9_number_entry` | `main/game_800485E4` | 1828 | not required: size exclusion | not rerun | Excluded: over 1,000 B; FUNCTIONAL-first (P15). |
| `Tile_draw_subdivided` | `main/game_800203A8` | 1848 | not required: size exclusion | not rerun | Excluded: over 1,000 B; FUNCTIONAL-first (P15). |
| `Moji_draw_window_background` | `main/game_800485E4` | 1964 | not required: size exclusion | not rerun | Excluded: over 1,000 B; FUNCTIONAL-first (P15). |
| `Moji_run_windows` | `main/game_800485E4` | 1980 | not required: size exclusion | not rerun | Excluded: over 1,000 B; FUNCTIONAL-first (P15). |
| `Model_draw_entry_mode0` | `main/game_800203A8` | 1988 | not required: size exclusion | not rerun | Excluded: over 1,000 B; FUNCTIONAL-first (P15). |
| `Model_draw_entry_mode3` | `main/game_800203A8` | 1988 | not required: size exclusion | not rerun | Excluded: over 1,000 B; FUNCTIONAL-first (P15). |
| `Model_draw_entry_mode1` | `main/game_800203A8` | 2072 | not required: size exclusion | not rerun | Excluded: over 1,000 B; FUNCTIONAL-first (P15). |
| `Stage_trigger_test` | `main/game_800485E4` | 2256 | not required: size exclusion | not rerun | Excluded: over 1,000 B; FUNCTIONAL-first (P15). |
| `Model_draw_entry_mode2` | `main/game_800203A8` | 2412 | not required: size exclusion | not rerun | Excluded: over 1,000 B; FUNCTIONAL-first (P15). |
| `Map_part_slope_height` | `main/game_800485E4` | 3116 | not required: size exclusion | not rerun | Excluded: over 1,000 B; FUNCTIONAL-first (P15). |
| `Map_part_collide` | `main/game_800485E4` | 9532 | not required: size exclusion | not rerun | Excluded: over 1,000 B; FUNCTIONAL-first (P15). |

## Farm evidence

54 jobs: three seeds for each of 18 functions, any placement, 1500-second search; deadline 1800 seconds per job. The three no-output functions wrote no improved candidate; Table_copy_row8 started at zero. Table_lookup_entry and Actor_draw_all retain their linked BASE figures (standalone scores are not comparable). Permuter line counts are not emitted; no linked claim is made for rejected hits.

| Function / seed | Job ID | State/Outcome | Deadline |
|---|---|---|---|
| `Table_copy_row8` seed 1 | `0187jvmi` | done; no improved output; final iteration score 0 | 1800 s |
| `Table_copy_row8` seed 2 | `017jik87` | done; no improved output; final iteration score 0 | 1800 s |
| `Table_copy_row8` seed 3 | `017jbv30` | done; no improved output; final iteration score 0 | 1800 s |
| `Moji_cmd_call_selected` seed 1 | `017krf5c` | done; score 0 | 1800 s |
| `Moji_cmd_call_selected` seed 2 | `017zevhz` | done; score 0 | 1800 s |
| `Moji_cmd_call_selected` seed 3 | `017zm0ly` | done; score 0 | 1800 s |
| `Tile_draw_by_depth` seed 1 | `017z7bgx` | done; score 6845 | 1800 s |
| `Tile_draw_by_depth` seed 2 | `01929hlh` | done; score 6445 | 1800 s |
| `Tile_draw_by_depth` seed 3 | `018ejfd9` | done; score 6770 | 1800 s |
| `func_8004B414` seed 1 | `018ez0dm` | done; score 865 | 1800 s |
| `func_8004B414` seed 2 | `018mq2hi` | done; score 865 | 1800 s |
| `func_8004B414` seed 3 | `018ukbnk` | done; score 865 | 1800 s |
| `Table_lookup_entry` seed 1 | `018tzmhm` | done; no improved output; final iteration score 605 | 1800 s |
| `Table_lookup_entry` seed 2 | `0191kyoa` | done; no improved output; final iteration score 210 | 1800 s |
| `Table_lookup_entry` seed 3 | `01999wy3` | done; no improved output; final iteration score 10 | 1800 s |
| `Map_clip_diamond` seed 1 | `0199t37b` | done; score 3520 | 1800 s |
| `Map_clip_diamond` seed 2 | `019ikczk` | done; score 2820 | 1800 s |
| `Map_clip_diamond` seed 3 | `019idj1t` | done; score 3580 | 1800 s |
| `Actor_draw_all` seed 1 | `019pszof` | done; no improved output; final iteration score 2085 | 1800 s |
| `Actor_draw_all` seed 2 | `019pjtl6` | done; no improved output; final iteration score 850 | 1800 s |
| `Actor_draw_all` seed 3 | `019x6npa` | done; no improved output; final iteration score 1000 | 1800 s |
| `Hud_draw_weapon_gauge` seed 1 | `019xb1vf` | done; score 790 | 1800 s |
| `Hud_draw_weapon_gauge` seed 2 | `01atjfdj` | done; score 790 | 1800 s |
| `Hud_draw_weapon_gauge` seed 3 | `01a587th` | done; score 790 | 1800 s |
| `Moji_cmd_E4_answer_swap` seed 1 | `01bpmj10` | done; score 195 | 1800 s |
| `Moji_cmd_E4_answer_swap` seed 2 | `01b1gohw` | done; score 190 | 1800 s |
| `Moji_cmd_E4_answer_swap` seed 3 | `01akx37w` | done; score 195 | 1800 s |
| `Pool_reset_actor_pools` seed 1 | `01b06g10` | done; score 6095 | 1800 s |
| `Pool_reset_actor_pools` seed 2 | `01b7s5ym` | done; score 6095 | 1800 s |
| `Pool_reset_actor_pools` seed 3 | `01bg501w` | done; score 6130 | 1800 s |
| `Map_probe_trigger_part` seed 1 | `01bgobgh` | done; score 50 | 1800 s |
| `Map_probe_trigger_part` seed 2 | `01bp63az` | done; score 0 | 1800 s |
| `Map_probe_trigger_part` seed 3 | `01bwhi2b` | done; score 75 | 1800 s |
| `Map_wall_resolve_diagonal` seed 1 | `01bwical` | done; score 20 | 1800 s |
| `Map_wall_resolve_diagonal` seed 2 | `01c420wp` | done; score 20 | 1800 s |
| `Map_wall_resolve_diagonal` seed 3 | `01c81lv5` | done; score 0 | 1800 s |
| `Effect_draw_queued_squares` seed 1 | `01catzai` | done; score 17215 | 1800 s |
| `Effect_draw_queued_squares` seed 2 | `01czc608` | done; score 17415 | 1800 s |
| `Effect_draw_queued_squares` seed 3 | `01cioc0n` | done; score 17730 | 1800 s |
| `Map_clip_octagon` seed 1 | `01cnni0v` | done; score 5680 | 1800 s |
| `Map_clip_octagon` seed 2 | `01crng07` | done; score 5660 | 1800 s |
| `Map_clip_octagon` seed 3 | `01czogpk` | done; score 5660 | 1800 s |
| `Map_probe_ceiling` seed 1 | `01d3mqr7` | done; score 2390 | 1800 s |
| `Map_probe_ceiling` seed 2 | `01d7cczd` | done; score 2550 | 1800 s |
| `Map_probe_ceiling` seed 3 | `01dfzklr` | done; score 2085 | 1800 s |
| `Scene_draw_step` seed 1 | `01dfo33z` | done; score 14570 | 1800 s |
| `Scene_draw_step` seed 2 | `01dj788k` | done; score 14470 | 1800 s |
| `Scene_draw_step` seed 3 | `01dmo86b` | done; score 14625 | 1800 s |
| `func_80048EA4` seed 1 | `01dz9p8k` | done; score 90 | 1800 s |
| `func_80048EA4` seed 2 | `01dz24dx` | done; score 90 | 1800 s |
| `func_80048EA4` seed 3 | `01dzbm63` | done; score 90 | 1800 s |
| `Player_draw_prepare` seed 1 | `01e298wu` | done; score 10050 | 1800 s |
| `Player_draw_prepare` seed 2 | `01ehyh48` | done; score 9850 | 1800 s |
| `Player_draw_prepare` seed 3 | `01ehwirq` | done; score 9380 | 1800 s |

No-output standalone base scores (permuter.log): Table_copy_row8 0, Table_lookup_entry 10, Actor_draw_all 225. Final iteration scores in the job table are random trials, not the best.
