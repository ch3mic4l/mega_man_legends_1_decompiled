# m7-mainperm1 r1: farm permuter sweep

Worktree: `/home/chris/MML1-swfix`, branch `swfix`.
BASE: `4c46b912b12874372062e76279f11ec53c31f058` (clean master merge, byte-identical check passed).

70 class C rows in the three assigned units: 33 at most 1,000 B; 37 larger rows excluded by P11/P15. Fresh BASE comparisons below use `tools/diff.py FUNC --unit UNIT --nonmatching` with current linked ELF and regenerated expected objects. Prior exclusions compare exact definition tokens with the actual run-date commit, following the hard-log rename history. No game body edited.

Sweep: 18 functions, three seeds each; 54 concurrent clients, 2 cores per farm job, `--where any --time 25m --deadline 1800 --queue-wait 7200`. Farm results pending; claim remains LIVE.

| Function | Unit | Bytes | BASE figure | Permuter best | Outcome / evidence |
|---|---|---|---|---|---|
| `Table_copy_row8` | `main/game_8002D004` | 76 | diff: Table_copy_row8 (main/game_8002D004) (nonmatching): MATCH | pending | Pending: fresh three-seed farm sweep; FUNCTIONAL retained until reviewed. |
| `Moji_cmd_call_selected` | `main/game_800485E4` | 112 | diff: Moji_cmd_call_selected (main/game_800485E4) (nonmatching): 10 differing lines, size 120 vs 112 bytes (score 510) | pending | Pending: fresh three-seed farm sweep; FUNCTIONAL retained until reviewed. |
| `Model_draw_jointed_pools_unflagged` | `main/game_8002D004` | 144 | diff: Model_draw_jointed_pools_unflagged (main/game_8002D004) (nonmatching): 12 differing lines, size 136 vs 144 bytes (score 698) | not rerun | Excluded: previous farm on identical body; docs/hard/hard-m7-mainretry7.md:34 at 5ebb00584dbae24d3ebbbdf3a6f07ec5d1e86b60 (2026-11-22); identical definition tokens |
| `Moji_frame_step` | `main/game_800485E4` | 304 | diff: Moji_frame_step (main/game_800485E4) (nonmatching): 24 differing lines, size 296 vs 304 bytes (score 2130) | not rerun | Excluded: previous farm on identical body; docs/hard/hard-m7-mainretry7.md:49 at 5ebb00584dbae24d3ebbbdf3a6f07ec5d1e86b60 (2026-11-22); identical definition tokens |
| `Map_draw_queued_tiles` | `main/game_800203A8` | 380 | diff: Map_draw_queued_tiles (main/game_800203A8) (nonmatching): 11 differing lines (score 255) | not rerun | Excluded: previous farm on identical body; docs/hard/hard-m7-mainretry7.md:57 at 5ebb00584dbae24d3ebbbdf3a6f07ec5d1e86b60 (2026-11-22); identical definition tokens |
| `Map_walk_models_mode01` | `main/game_800203A8` | 416 | diff: Map_walk_models_mode01 (main/game_800203A8) (nonmatching): 22 differing lines (score 823) | not rerun | Excluded: previous farm on identical body; docs/hard/hard-m7-mainretry7.md:59 at 5ebb00584dbae24d3ebbbdf3a6f07ec5d1e86b60 (2026-11-22); identical definition tokens |
| `Map_walk_models_mode23` | `main/game_800203A8` | 416 | diff: Map_walk_models_mode23 (main/game_800203A8) (nonmatching): 22 differing lines (score 823) | not rerun | Excluded: previous farm on identical body; docs/hard/hard-m7-mainretry7.md:60 at 5ebb00584dbae24d3ebbbdf3a6f07ec5d1e86b60 (2026-11-22); identical definition tokens |
| `Tile_draw_by_depth` | `main/game_800203A8` | 424 | diff: Tile_draw_by_depth (main/game_800203A8) (nonmatching): 24 differing lines, size 420 vs 424 bytes (score 820) | pending | Pending: fresh three-seed farm sweep; FUNCTIONAL retained until reviewed. |
| `Model_draw_jointed_pools` | `main/game_800203A8` | 432 | diff: Model_draw_jointed_pools (main/game_800203A8) (nonmatching): 79 differing lines, size 364 vs 432 bytes (score 7797) | not rerun | Excluded: previous farm on identical body; docs/hard/hard-m7-mainretry7.md:63 at 5ebb00584dbae24d3ebbbdf3a6f07ec5d1e86b60 (2026-11-22); identical definition tokens |
| `Mesh_draw_gouraud_tris` | `main/game_800203A8` | 436 | diff: Mesh_draw_gouraud_tris (main/game_800203A8) (nonmatching): 49 differing lines, size 416 vs 436 bytes (score 1440) | not rerun | Excluded: previous farm on identical body; docs/hard/hard-m7-mainretry7.md:65 at 5ebb00584dbae24d3ebbbdf3a6f07ec5d1e86b60 (2026-11-22); identical definition tokens |
| `func_8004B414` | `main/game_800485E4` | 440 | diff: func_8004B414 (main/game_800485E4) (nonmatching): 24 differing lines, size 408 vs 440 bytes (score 1635) | pending | Pending: fresh three-seed farm sweep; FUNCTIONAL retained until reviewed. |
| `Table_lookup_entry` | `main/game_8002D004` | 444 | diff: Table_lookup_entry (main/game_8002D004) (nonmatching): 7 differing lines (score 35) | pending | Pending: fresh three-seed farm sweep; FUNCTIONAL retained until reviewed. |
| `Map_clip_diamond` | `main/game_800485E4` | 448 | diff: Map_clip_diamond (main/game_800485E4) (nonmatching): 87 differing lines, size 428 vs 448 bytes (score 4895) | pending | Pending: fresh three-seed farm sweep; FUNCTIONAL retained until reviewed. |
| `func_8005382C` | `main/game_800485E4` | 476 | diff: func_8005382C (main/game_800485E4) (nonmatching): 18 differing lines (score 98) | not rerun | Excluded: previous farm on identical body; docs/hard/hard-m7-mainretry7.md:71 at 5ebb00584dbae24d3ebbbdf3a6f07ec5d1e86b60 (2026-11-22); identical definition tokens |
| `Mesh_draw_gouraud_quads` | `main/game_800203A8` | 484 | diff: Mesh_draw_gouraud_quads (main/game_800203A8) (nonmatching): 31 differing lines, size 464 vs 484 bytes (score 1360) | not rerun | Excluded: previous farm on identical body; docs/hard/hard-m7-mainretry7.md:72 at 5ebb00584dbae24d3ebbbdf3a6f07ec5d1e86b60 (2026-11-22); identical definition tokens |
| `Actor_draw_all` | `main/game_800203A8` | 500 | diff: Actor_draw_all (main/game_800203A8) (nonmatching): 32 differing lines (score 355) | pending | Pending: fresh three-seed farm sweep; FUNCTIONAL retained until reviewed. |
| `Hud_draw_weapon_gauge` | `main/game_800485E4` | 520 | diff: Hud_draw_weapon_gauge (main/game_800485E4) (nonmatching): 62 differing lines, size 504 vs 520 bytes (score 1338) | pending | Pending: fresh three-seed farm sweep; FUNCTIONAL retained until reviewed. |
| `Moji_build_window_prims` | `main/game_800485E4` | 556 | diff: Moji_build_window_prims (main/game_800485E4) (nonmatching): 51 differing lines, size 552 vs 556 bytes (score 2970) | not rerun | Excluded: previous farm on identical body; docs/hard/hard-m7-mainretry7.md:80 at 5ebb00584dbae24d3ebbbdf3a6f07ec5d1e86b60 (2026-11-22); identical definition tokens |
| `Map_ground_height` | `main/game_800485E4` | 572 | diff: Map_ground_height (main/game_800485E4) (nonmatching): 58 differing lines, size 592 vs 572 bytes (score 1977) | not rerun | Excluded: previous farm on identical body; docs/hard/hard-m7-mainretry7.md:81 at 5ebb00584dbae24d3ebbbdf3a6f07ec5d1e86b60 (2026-11-22); identical definition tokens |
| `Moji_cmd_E4_answer_swap` | `main/game_800485E4` | 636 | diff: Moji_cmd_E4_answer_swap (main/game_800485E4) (nonmatching): 33 differing lines, size 628 vs 636 bytes (score 557) | pending | Pending: fresh three-seed farm sweep; FUNCTIONAL retained until reviewed. |
| `Pool_reset_actor_pools` | `main/game_8002D004` | 680 | diff: Pool_reset_actor_pools (main/game_8002D004) (nonmatching): 116 differing lines, size 548 vs 680 bytes (score 6820) | pending | Pending: fresh three-seed farm sweep; FUNCTIONAL retained until reviewed. |
| `Map_probe_trigger_part` | `main/game_800485E4` | 696 | diff: Map_probe_trigger_part (main/game_800485E4) (nonmatching): 54 differing lines, size 728 vs 696 bytes (score 1112) | pending | Pending: fresh three-seed farm sweep; FUNCTIONAL retained until reviewed. |
| `Map_wall_resolve_diagonal` | `main/game_800485E4` | 724 | diff: Map_wall_resolve_diagonal (main/game_800485E4) (nonmatching): 14 differing lines (score 70) | pending | Pending: fresh three-seed farm sweep; FUNCTIONAL retained until reviewed. |
| `Effect_draw_queued_squares` | `main/game_8002D004` | 740 | diff: Effect_draw_queued_squares (main/game_8002D004) (nonmatching): 125 differing lines, size 824 vs 740 bytes (score 6927) | pending | Pending: fresh three-seed farm sweep; FUNCTIONAL retained until reviewed. |
| `Map_clip_octagon` | `main/game_800485E4` | 764 | diff: Map_clip_octagon (main/game_800485E4) (nonmatching): 138 differing lines, size 700 vs 764 bytes (score 5965) | pending | Pending: fresh three-seed farm sweep; FUNCTIONAL retained until reviewed. |
| `Map_probe_ceiling` | `main/game_800485E4` | 764 | diff: Map_probe_ceiling (main/game_800485E4) (nonmatching): 106 differing lines, size 768 vs 764 bytes (score 3627) | pending | Pending: fresh three-seed farm sweep; FUNCTIONAL retained until reviewed. |
| `Scene_draw_step` | `main/game_800203A8` | 852 | diff: Scene_draw_step (main/game_800203A8) (nonmatching): 111 differing lines, size 812 vs 852 bytes (score 4351) | pending | Pending: fresh three-seed farm sweep; FUNCTIONAL retained until reviewed. |
| `func_80048EA4` | `main/game_800485E4` | 872 | diff: func_80048EA4 (main/game_800485E4) (nonmatching): 66 differing lines, size 904 vs 872 bytes (score 1207) | pending | Pending: fresh three-seed farm sweep; FUNCTIONAL retained until reviewed. |
| `Moji_cmd_B8_answer_list_build` | `main/game_800485E4` | 928 | diff: Moji_cmd_B8_answer_list_build (main/game_800485E4) (nonmatching): 74 differing lines (score 2538) | not rerun | Excluded: previous farm on identical body; docs/hard/hard-m7-mainretry7.md:108 at 5ebb00584dbae24d3ebbbdf3a6f07ec5d1e86b60 (2026-11-22); identical definition tokens |
| `Player_draw_prepare` | `main/game_800203A8` | 932 | diff: Player_draw_prepare (main/game_800203A8) (nonmatching): 116 differing lines, size 860 vs 932 bytes (score 4905) | pending | Pending: fresh three-seed farm sweep; FUNCTIONAL retained until reviewed. |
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
