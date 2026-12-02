# Names: st0f

Part of `docs/naming.md` (split by tools/namingsplit.py, m7-namesplit1): the name rows of st0f, each under the heading and table header it had there; the prose of a section is in `docs/naming/notes.md`. A new row goes under its task's heading (add the heading and the table header when the section is new). A link `naming-log.md#x` in a row names a section now in `docs/naming-log/<unit>.md`.

## Names

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0f 0x801040E0` | `St0f_step_npc_face_player_set_flag_204` | func | Applied by m7-stgapply1 r1 (ruling 23; the [m7-stgsingle25 r1](naming-log.md#m7-stgsingle25-r1) proposal). Behaviour (m7-stgsingle25 r1). Entry 1 of D_8010612C (a variant of func_80103F60). It switches on f08: init (func_801043CC), wait (func_80104490), turn f56 toward the player (func_80031BEC) and, once it faces them and func_8003A13C() is 0, posts the player request func_80063BC8(&pos, 3, 0, 1) and starts animation 8; it waits for D_80098A58 mask 0x08000000 to clear, then calls Camera_move_end_scene_restore; it frees the player (Player_work fBD &= 0xBF, f00 OR-assign 2), resets f08 = 1 and f03 = 0, and sets scene flag 0x204 (func_8001DA8C). Each call ends with func_80051B68(r, 1, -1, 0). |
| `st0f 0x8010005C` | `St0f_install_scratchpad_tables` | func | Applied by m7-stgapply59 r1 (with family 101, the section `m7-stgapply59 r1` below). Earlier not applied (m7-stgsingle25 r1, ruling 21 of 2026-11-22: its file carries other lanes' claim rows, so the name waits here; [m7-stgsingle25 r1](naming-log.md#m7-stgsingle25-r1)). Behaviour (m7-stgsingle25 r1). Stores the addresses of D_80104840, D_801049C0, D_801049DC, D_80104A24, D_80104A28 and D_80104A2C in the scratchpad words 0x58..0x6C and clears D_800B5320 (as St17_install_scratchpad_tables). |
| `st0f 0x801043CC` | `St0f_init_talk_npc` | func | Applied by m7-stgapply12 r1 (ruling 23; the m7-stgsingle27 r1 proposal; [m7-stgsingle27 r1](naming-log.md#m7-stgsingle27-r1)). Behaviour (m7-stgsingle27 r1). Case 0 of func_80103F60, St0f_step_npc_face_player_set_flag_204 and Stg_step_city_hall_message_21 (the three st0f NPCs that turn to the player and talk). Registers the record (func_8002F9C4), sets heading 0xC00, scale words 0x1D7, drops pos.y and f20 onto the floor height from func_80048E6C, clears scene flag 0x223 and starts animation 0. |
| `st0f 0x80103C28` | `St0f_init_turn_sequence_actor` | func | Applied by m7-stgsingle32 r1; reviewed proposal and source: Previously not applied (m7-stgsingle27 r1, ruling 21 of 2026-11-22: its file carries other lanes' claim rows, so the name waits here; [m7-stgsingle27 r1](naming-log.md#m7-stgsingle27-r1)). Behaviour (m7-stgsingle27 r1). Case 0 of Stg_step_player_turn_sequence. Registers the record (func_8002F9C4), copies f56 into the sub-record flags, sets scale words 0x200 and colour 0x4210, drops pos.y and f20 onto the floor height from func_80048E6C, points f10 at D_801060F8, starts animation 0 and clears state.|

### m7-stageasm27-r2 naming pass

| `st0f 0x80100E3C` | `Stg_step_city_hall_return_entry` (superseded by `Stg_step_city_hall_entry_transition`, m7-stgsingle34 r1) | func | Behaviour (m7-stgsingle3 r1). Entry callback at `0x80104E28`: checks the unlock count and scene flags, spawns the return-scene records and sets the player and record flags. The raw callback record and object byte need layout review. |
| `st0f 0x80101C4C` | `Stg_near_mode2_pick` (was `func_`) | func | m7-stgname4 r1: behaviour: state 1 of the near-actor mode-2 table (Stg_near_mode2_run): draws a step from D_80105FF4 (rand): 0 walk (state 2 or 3 by f35E; run speed and animation 2 with f0D mask 0x08, else walk), 1 pause (state 4, idle animation), 2 turn around (f364 = f56 + 0x800, state 5); sets the countdown f350 from a random entry of the chosen D_80106004 row. FAKEMATCH(countdown-row): rename only, body unchanged |

| `st0f 0x80100E3C` | `Stg_step_city_hall_entry_transition` (was `func_80100E3C`) | func | Applied by m7-stgsingle34 r1; proposal m7-stgsingle4 r1 (956f0b7da0). Body and caller evidence: `D_80104E24[1]` introduces the entry actors and switches the area handler through flag 0x1FF. The first spawn can return null before the kind-byte write. |
| `st0f 0x80103E08` | `Stg_select_city_hall_turn_dialogue` | func | Applied by m7-stgsingle32 r1; reviewed m7-stgsingle4 r1 proposal and source: `Stg_step_player_turn_sequence` uses the return value as the dialogue index. Its required call-site edit exposes the caller's D7 early address of `rec->sub`.|

### m7-retry16e r2

| `st0f 0x80103A74` | `Stg_step_player_turn_sequence` | func | behaviour (m7-remh0 r1, MATCHING): turns toward the player, waits for the scene camera, turns back toward the saved sub-record yaw, and restores player flags. `pl` becomes `player`; `rec`, `sub`, `turn`, `phase` already describe their roles. Actor identity and shared fields retain offset names. |
| `st0f 0x80104264` | `Stg_step_city_hall_message_21` | func | st0f D_8010612C[2] through func_80103E70; requests stage-message entry 0x21 via func_80063BC8 and sets flags 0x223, 0x214 and 0x24C before restoring player control |
| `st0f 0x801045C0` | `Stg_select_city_hall_dialogue` | func | st0f func_80103F60 passes the result to func_80063BC8 with text slot 0; selects the message from scene flags and the two stage-record checks func_80104798 and func_801047D8 |

### m7-stgpair3 r1: stage families of 2 or 3 copies named

| `st0f:func_80104798` | `St0f_test_city_hall_choice_120` | func | Behaviour (m7-stgsingle9 r1). Stg_select_city_hall_dialogue checks this before offering the later entries. func_8003B2D4 reads the choice bitmap for the City Hall record 0x120, gated by flag 0x1E. |
| `st0f:func_801047D8` | `St0f_test_downtown_choice_26` | func | Behaviour (m7-stgsingle9 r1). Stg_select_city_hall_dialogue checks this before offering the later choices. func_8003B2D4 reads the choice bitmap for the Downtown record 0x26, gated by flag 0x27. |
| `st0f:func_801004AC` | `St0f_step_finish_scene_phase` | func | Behaviour (m7-stgsingle9 r1). D_80104D34[3] sends either starting phase 0 or 1 directly to f04 == 0xFF, the terminal sentinel also written by other callbacks in the unit. |

### m7-stgpair4 r1: stage families of 2 or 3 copies named

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0f 0x80100DD0` | `St0f_flag_1FF_set_with_flags_27_207_spawn` | func | Applied by m7-stgapply7 r1 (ruling 23; the m7-stgsingle21fix r1 proposal; [m7-stgsingle21fix r1](naming-log.md#m7-stgsingle21fix-r1)). Behaviour (m7-stgsingle21 r1). Area 0 of the flag table D_80104E24 (areas 2 and 3 are Stg_flag_1FF_set, lane6 m7-stgname1): with D_800989FC byte 0 clear, flags 0x27 and 0x207 set and 0x545 clear it spawns D_80106104 through func_8001EB98 (the proposed Scene_spawn_preserving_slot); then 0x1FF, returns 0. Named like St0c_flag_1FF_set_with_flag_21B_spawn. |

### m7-stgpair10 r1: proposals for stage families of 2 or 3 copies (ruling 21: no code change)

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0f 0x80103F60` (was `func_80103F60`) | `Stg_talk_npc_step_via_request` | func | Applied by m7-stgapply26 r1 (ruling 23; every copy of the family; the m7-stgpair10 r1 proposal, not faulted by its review). Proposal text: m7-stgpair10 r1: same family as the st04 row (384 B; see the section note on the relocation mask and the st04 row on the jump-table piece). Its tables: `D_8010612C[0]` (run by `func_80103E70`; slot 1 is the variant `func_801040E0`); callees: init `func_801043CC`, wait `func_80104490` (st0f's copy of `Stg_talk_npc_wait_select`), message `Stg_select_city_hall_dialogue`. |

### m7-stgname15 r1: proposals for stage families of 4 or more copies (ruling 21 still in force)

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0f 0x801002FC`, `0x801003A8`, `0x80100580`, `0x80100684`, `0x80100788`, `0x8010088C`, `0x80100988`, `0x80100A84`, `0x80100B80`, `0x80100C7C`, `0x80100D78` | `St0f_spawn_list_early_set_FF_4D24_0`, `St0f_spawn_list_early_set_FF_4D24_3`, then `St0f_spawn_list_early_set_FF_<table>_3` for the rest: `_4D44_3`, `_4D54_3`, `_4D64_3`, `_4D74_3`, `_4D84_3`, `_4D94_3`, `_4DA4_3`, `_4DB4_3`, `_4DC4_3` (was `func_801002FC`, `func_801003A8`, `func_80100580`, `func_80100684`, `func_80100788`, `func_8010088C`, `func_80100988`, `func_80100A84`, `func_80100B80`, `func_80100C7C`, `func_80100D78`; renamed by m7-stgapply16 r1, all 11 copies of the masked-hash family in one commit; the suffix is the low half of the step table that holds the copy and the slot in it, since one unit holds eleven copies) | func | m7-stgname15 r1 (family 80, 88 B, eleven copies, all in st0f, none named or proposed before): behaviour: an area step: when the record's f04 (read as `s32`) is 0 or 1 (`0 <= f04 < 2`) it calls main `func_8001DF10` (`Scene_spawn_list`, m7-mainname4 proposal) on its list and sets f04 = 0xFF; any other f04 does nothing. Lists in address order: D_80105860, D_80105868, D_80105870 (two copies), D_80105878 (two), D_80105880 (two), D_801058E0, D_801058E8, D_801058F0. Slots: D_80104D24 +0x0 and +0xC, then +0xC of D_80104D44, D_80104D54, ..., D_80104DC4 (0x10 apart). File: st0f `text.c`. |
| `st0f 0x80100400`, `0x801004D4`, `0x801005D8`, `0x801006DC`, `0x801007E0`, `0x801008E4`, `0x801009E0`, `0x80100ADC`, `0x80100BD8`, `0x80100CD4` | `St0f_spawn_list_early_set_E1_<table>_0`: `_4D34_0`, `_4D44_0`, `_4D54_0`, `_4D64_0`, `_4D74_0`, `_4D84_0`, `_4D94_0`, `_4DA4_0`, `_4DB4_0`, `_4DC4_0` (was `func_80100400`, `func_801004D4`, `func_801005D8`, `func_801006DC`, `func_801007E0`, `func_801008E4`, `func_801009E0`, `func_80100ADC`, `func_80100BD8`, `func_80100CD4`; renamed by m7-stgapply16 r1, all 10 copies of the masked-hash family in one commit) | func | m7-stgname15 r1 (family 104, 88 B, ten copies, all in st0f, none named or proposed before): behaviour: the family 80 step (row above) that sets f04 = 0xE1 instead of 0xFF after the spawn (guard `0 <= f04 < 2`). Lists: D_80105888, D_801058A0 (four copies), D_801058A8 (two), D_801058B0, D_801058B8, D_801058C0; each is slot 0 of the step table its suffix names (D_80104D34..D_80104DC4). File: st0f `text.c`. |

### m7-namepass1 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0f 0x8010383C` | `Stg_near_stand_anim` (was `func_8010383C`) | func | Behaviour (m7-namepass1 r1). Near-actor stand and idle handlers store the result in fAC. Returns animation index 1 for low-byte kind 0x11 and 0 otherwise. All 13 in-scope copies have the same 16 linked bytes. |

### m7-namepass4 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0f 0x80100354` | `St0f_idle_area_entry_4D24_1` (was `func_80100354`) | func | Behaviour: Slot 1 of the area list table D_80104D24 returns without spawning a list. |
| `st0f 0x80100458` | `St0f_idle_area_entry_4D34_1` (was `func_80100458`) | func | Behaviour: Slot 1 of the area list table D_80104D34 returns without spawning a list. |
| `st0f 0x8010052C` | `St0f_idle_area_entry_4D44_1` (was `func_8010052C`) | func | Behaviour: Slot 1 of the area list table D_80104D44 returns without spawning a list. |
| `st0f 0x80100630` | `St0f_idle_area_entry_4D54_1` (was `func_80100630`) | func | Behaviour: Slot 1 of the area list table D_80104D54 returns without spawning a list. |
| `st0f 0x80100734` | `St0f_idle_area_entry_4D64_1` (was `func_80100734`) | func | Behaviour: Slot 1 of the area list table D_80104D64 returns without spawning a list. |
| `st0f 0x80100838` | `St0f_idle_area_entry_4D74_1` (was `func_80100838`) | func | Behaviour: Slot 1 of the area list table D_80104D74 returns without spawning a list. |

### m7-namepass12 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0f 0x80105EBC` | `St0f_near_actor_handlers` (was `D_80105EBC`) | data | `Stg_near_actor_run` at `src/ovl/st0f/text.c:597`. The f08 selector dispatches the actor. Named slots include [0] Stg_near_actor_init, [1] Stg_near_actor_step, [2] Stg_near_actor_release. Mirrors `Stg_near_actor_handlers` (family). |
| `st0f 0x80105EC8` | `St0f_near_actor_mode_handlers` (was `D_80105EC8`) | data | `Stg_near_actor_step` at `src/ovl/st0f/text.c:711`. The f09 selector dispatches the actor. Named slots include [0] Stg_idle_run, [1] Stg_near_mode1_run, [2] Stg_near_mode2_run, [3] Stg_wander_run. Mirrors `Stg_near_actor_mode_handlers` (family). |
| `st0f 0x80105EEC` | `St0f_idle_state_handlers` (was `D_80105EEC`) | data | `Stg_idle_run` at `src/ovl/st0f/text.c:744`. The state selector dispatches the actor. Named slots include [0] Stg_idle_wait_start, [1] Stg_idle_wait, [2] Stg_idle_action_end, [3] Stg_idle_anim_wait. Mirrors `Stg_idle_state_handlers` (family). |
| `st0f 0x80105F3C` | `St0f_near_mode1_state_handlers` (was `D_80105F3C`) | data | `Stg_near_mode1_run` at `src/ovl/st0f/text.c:808`. The state selector dispatches the actor. Named slots include [0] Stg_near_mode1_begin, [1] Stg_near_mode1_pick, [2] Stg_near_mode1_walk, [3] Stg_near_mode1_wait. Mirrors `Stg_near_mode1_state_handlers` (family). |
| `st0f 0x80105FD8` | `St0f_near_mode2_state_handlers` (was `D_80105FD8`) | data | `Stg_near_mode2_run` at `src/ovl/st0f/text.c:1030`. The state selector dispatches the actor. Named slots include [0] Stg_near_mode2_begin, [1] Stg_near_mode2_pick, [2] Stg_near_mode2_walk, [3] Stg_turn_step. Mirrors `Stg_near_mode2_state_handlers` (family). |
| `st0f 0x80106034` | `St0f_wander_state_handlers` (was `D_80106034`) | data | `Stg_wander_run` at `src/ovl/st0f/text.c:1232`. The state selector dispatches the actor. Named slots include [0] Stg_wander_init, [1] Stg_wander_pick, [2] Stg_wander_walk, [3] Stg_wander_wait. Mirrors `Stg_wander_state_handlers` (family). |
| `st0f 0x801060A0` | `St0f_near_mode4_step_handlers` (was `D_801060A0`) | data | `Stg_near_mode4_run` at `src/ovl/st0f/text.c:1463`. The sub.cnt selector dispatches the actor. Named slots include [0] Stg_near_mode4_face_begin, [1] Stg_near_mode4_face_track, [2] Stg_near_mode4_face_anim_wait, [3] Stg_near_mode4_face_end. Mirrors `Stg_near_mode4_step_handlers` (family). |
| `st0f 0x801060B0` | `St0f_near_mode5_step_handlers` (was `D_801060B0`) | data | `Stg_near_mode5_run` at `src/ovl/st0f/text.c:1601`. The sub.cnt selector dispatches the actor. Named slots include [0] Stg_near_mode5_face_begin, [1] Stg_near_mode5_face_track, [2] Stg_near_mode5_face_end. Mirrors `Stg_near_mode5_step_handlers` (family). |
| `st0f 0x801060BC` | `St0f_near_mode6_step_handlers` (was `D_801060BC`) | data | `Stg_near_mode6_run` at `src/ovl/st0f/text.c:1682`. The sub.cnt selector dispatches the actor. Named slots include [0] Stg_near_mode6_begin, [1] Stg_near_mode4_face_track, [2] Stg_near_mode4_face_anim_wait, [3] Stg_near_mode4_face_end. Mirrors `Stg_near_mode6_step_handlers` (family). |
| `st0f 0x801060E8` | `St0f_near_mode8_step_handlers` (was `D_801060E8`) | data | `Stg_near_mode8_run` at `src/ovl/st0f/text.c:1871`. The sub.cnt selector dispatches the actor. Named slots include [0] Stg_near_mode8_face_begin, [1] Stg_near_mode8_face_track, [2] Stg_near_mode8_face_end. Mirrors `Stg_near_mode8_step_handlers` (family). |
| `st0f 0x801060D4` | Proposal only: `St0f_near_mode7_step_handlers` for `D_801060D4` | data | `Stg_near_mode7_run` at `src/ovl/st0f/text.c:1760`; selector `sub.cnt`. The same identifier occurs in `src/ovl/st07/text.c`. |

### m7-namepass15 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0f 0x80105E40` | `St0f_near_walk_speeds` (was `D_80105E40`) | data | Family copy (m7-namepass15 r1) of `near_walk_speeds`: one stem per stage-shared role; stem source `Flutter_near_walk_speeds` (docs/naming/st1b.md:320 at BASE); stem choice: one stem; evidence: same role-specific reader `Stg_near_move_speed`, identical bytes; overlay data names carry `St<NN>_` (docs/naming.md, line 37). Old row: none. |
| `st0f 0x80105EFC` | `St0f_idle_wait_delays` (was `D_80105EFC`) | data | Family copy (m7-namepass15 r1) of `idle_wait_delays`: one stem per stage-shared role; stem source `Flutter_idle_wait_delays` (docs/naming/st1b.md:301 at BASE); stem choice: one stem; evidence: same role-specific reader `Stg_idle_wait_start`, identical bytes; overlay data names carry `St<NN>_` (docs/naming.md, line 37). Old row: none. |
| `st0f 0x801060D4` | `St0f_near_mode7_step_handlers` (was `D_801060D4`) | data | Family copy (m7-namepass15 r1): one stem per stage-shared role; kept stem `near_mode7_step_handlers` from `St03_near_mode7_step_handlers` (docs/naming/st03.md:636); stem choice: namepass11 st00..st05; evidence: slots. Old row: none (was an address name). |
| `st0f 0x801061A0` | `St0f_talk_camera_target` (was `D_801061A0`) | data | Family copy (m7-namepass15 r1) of `talk_camera_target`: one stem per stage-shared role; stem source `Flutter_talk_camera_target` (docs/naming/st1b.md:386 at BASE); stem choice: one stem; evidence: same role-specific reader `Stg_talk_npc_wait_select`, identical bytes; overlay data names carry `St<NN>_` (docs/naming.md, line 37). Old row: none. |
| `st0f 0x801061B0` | `St0f_second_talk_camera_target` (was `D_801061B0`) | data | Family copy (m7-namepass15 r1) of `second_talk_camera_target`: one stem per stage-shared role; stem source `Flutter_second_talk_camera_target` (docs/naming/st1b.md:388 at BASE); stem choice: one stem; evidence: same role-specific reader `Stg_talk_npc_wait_select_b`, identical bytes; overlay data names carry `St<NN>_` (docs/naming.md, line 37). Old row: none. |

### m7-namepass20 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0f 0x80104B24` | `St0f_entry_spawn_lists` (was `D_80104B24`) | data | Family copy (m7-namepass20 r1) of stem `entry_spawn_lists`: the same statement in `Stg_entry_setup` at `src/ovl/st0f/text.c:86` reads `St15_entry_spawn_lists` (st15), `St18_entry_spawn_lists` (st18), `St19_entry_spawn_lists` (st19) in the other copies; identifier-only. |
| `st0f 0x80104C64` | `St0f_entry_environment_records` (was `D_80104C64`) | data | Family copy (m7-namepass20 r1) of stem `entry_environment_records`: the same statement in `Stg_entry_setup` at `src/ovl/st0f/text.c:88` reads `St14_entry_environment_records` (st14), `St15_entry_environment_records` (st15), `St16_entry_environment_records` (st16), `St17_entry_environment_records` (st17) in the other copies; identifier-only. |
| `st0f 0x80104D04` | `St0f_environment_blocks` (was `D_80104D04`) | data | Family copy (m7-namepass20 r1) of stem `environment_blocks`: the same statement in `Stg_entry_setup` at `src/ovl/st0f/text.c:88` reads `St14_environment_blocks` (st14), `St15_environment_blocks` (st15), `St16_environment_blocks` (st16), `St17_environment_blocks` (st17), `St18_environment_blocks` (st18) in the other copies; identifier-only. |
| `st0f 0x80104D14` | `St0f_entry_environment_indices` (was `D_80104D14`) | data | Family copy (m7-namepass20 r1) of stem `entry_environment_indices`: the same statement in `Stg_entry_setup` at `src/ovl/st0f/text.c:88` reads `St15_entry_environment_indices` (st15), `St16_entry_environment_indices` (st16), `St17_entry_environment_indices` (st17), `St18_entry_environment_indices` (st18) in the other copies; identifier-only. |
| `st0f 0x80105960` | `St0f_near_actor_draw_parameters` (was `D_80105960`) | data | Family copy (m7-namepass20 r1) of stem `near_actor_draw_parameters`: the same statement in `Stg_near_actor_step` at `src/ovl/st0f/text.c:700` reads `Flutter_near_actor_draw_parameters` (st1b) in the other copies; identifier-only. |
| `st0f 0x80105F68` | `St0f_near_mode1_action_choices` (was `D_80105F68`) | data | Family copy (m7-namepass20 r1) of stem `near_mode1_action_choices`: the same statement in `Stg_near_mode1_pick` at `src/ovl/st0f/text.c:838` reads `Flutter_near_mode1_action_choices` (st1b) in the other copies; identifier-only. |
| `st0f 0x80105FA8` | `St0f_near_mode1_delays` (was `D_80105FA8`) | data | Family copy (m7-namepass20 r1) of stem `near_mode1_delays`: the same statement in `Stg_near_mode1_pick` at `src/ovl/st0f/text.c:837` reads `Flutter_near_mode1_delays` (st1b) in the other copies; identifier-only. |
| `st0f 0x80105FC8` | `St0f_near_mode1_turn_delays` (was `D_80105FC8`) | data | Family copy (m7-namepass20 r1) of stem `near_mode1_turn_delays`: the same statement in `Stg_near_mode1_pick` at `src/ovl/st0f/text.c:861` reads `Flutter_near_mode1_turn_delays` (st1b) in the other copies; identifier-only. |
| `st0f 0x80105FF4` | `St0f_near_mode2_action_choices` (was `D_80105FF4`) | data | Family copy (m7-namepass20 r1) of stem `near_mode2_action_choices`: the same statement in `Stg_near_mode2_pick` at `src/ovl/st0f/text.c:1064` reads `Flutter_near_mode2_action_choices` (st1b) in the other copies; identifier-only. |
| `st0f 0x80106004` | `St0f_near_mode2_delays` (was `D_80106004`) | data | Family copy (m7-namepass20 r1) of stem `near_mode2_delays`: the same statement in `Stg_near_mode2_pick` at `src/ovl/st0f/text.c:1063` reads `Flutter_near_mode2_delays` (st1b) in the other copies; identifier-only. |
| `st0f 0x80106090` | `St0f_wander_delays` (was `D_80106090`) | data | Family copy (m7-namepass20 r1) of stem `wander_delays`: the same statement in `Stg_wander_pick` at `src/ovl/st0f/text.c:1283` reads `Flutter_wander_delays` (st1b) in the other copies; identifier-only. |
| `st0f 0x80106060` | `St0f_wander_kind_2A_action_choices` (was `D_80106060`) | data | Family copy (m7-namepass20 r1) of stem `wander_kind_2A_action_choices`: the same statement in `Stg_wander_pick` at `src/ovl/st0f/text.c:1281` reads `Flutter_wander_kind_2A_action_choices` (st1b) in the other copies; identifier-only. |
| `st0f 0x80106080` | `St0f_wander_kind_2A_fast_walk_choices` (was `D_80106080`) | data | Family copy (m7-namepass20 r1) of stem `wander_kind_2A_fast_walk_choices`: the same statement in `Stg_wander_pick` at `src/ovl/st0f/text.c:1282` reads `Flutter_wander_kind_2A_fast_walk_choices` (st1b) in the other copies; identifier-only. |
| `st0f 0x80106050` | `St0f_wander_action_choices` (was `D_80106050`) | data | Family copy (m7-namepass20 r1) of stem `wander_action_choices`: the same statement in `Stg_wander_pick` at `src/ovl/st0f/text.c:1285` reads `Flutter_wander_action_choices` (st1b) in the other copies; identifier-only. |
| `st0f 0x80106070` | `St0f_wander_fast_walk_choices` (was `D_80106070`) | data | Family copy (m7-namepass20 r1) of stem `wander_fast_walk_choices`: the same statement in `Stg_wander_pick` at `src/ovl/st0f/text.c:1286` reads `Flutter_wander_fast_walk_choices` (st1b) in the other copies; identifier-only. |

### m7-namepass25 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0f 0x80104C54` | `St0f_entry_scratchpad50_words` (was `D_80104C54`) | data | Family copy (m7-namepass25 r1) of stem `entry_scratchpad50_words`: `Stg_entry_setup` at `src/ovl/st0f/text.c:83` copies the entry-indexed word (`D_800C1B61[0]`) to scratchpad 0x50, as `St15_entry_scratchpad50_words` (st15) and `St16_entry_scratchpad50_words` (st16) do in their copies; no stronger meaning claimed; identifier-only. |
| `st0f 0x801058F8` | `St0f_scene_lock_slot_ids` (was `D_801058F8`) | data | Family copy (m7-namepass25 r1) of stem `scene_lock_slot_ids`: `Stg_entry_finish_tracking_and_flags` at `src/ovl/st0f/text.c:97` passes it as the first `Scene_apply_area_lock_rows` argument (slot ids), as `St13_scene_lock_slot_ids` (st13) and `St19_scene_lock_slot_ids` (st19) are passed; identifier-only. |
| `st0f 0x80105900` | `St0f_area_lock_flag_rows` (was `D_80105900`) | data | Family copy (m7-namepass25 r1) of stem `area_lock_flag_rows`: `Stg_entry_finish_tracking_and_flags` at `src/ovl/st0f/text.c:97` passes its area-indexed row (`D_800C1B62[0]`) as the second `Scene_apply_area_lock_rows` argument, as `St13_area_lock_flag_rows` (st13) and `St19_area_lock_flag_rows` (st19) are passed; identifier-only. |
