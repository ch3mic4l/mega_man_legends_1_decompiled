# Names: st1c

Part of `docs/naming.md` (split by tools/namingsplit.py, m7-namesplit1): the name rows of st1c, each under the heading and table header it had there; the prose of a section is in `docs/naming/notes.md`. A new row goes under its task's heading (add the heading and the table header when the section is new). A link `naming-log.md#x` in a row names a section now in `docs/naming-log/<unit>.md`.

## Names

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1c 0x80102F50` | `Museum_wait_receptionist_talk` | func | Behaviour (m7-stgsingle2 r1). `st1c:D_8010446C[0]`; interaction target `D_800B5334` and the transitions to slots 1 and 2. |
| `st1c 0x80100234` | `Museum_setup_entry_gallery` | func | Behaviour (m7-stgsingle2 r1). `st1c:D_80103C3C`; area 0 list traced in `docs/pc-playthrough.md`, “The crystal's visitor”. |
| `st1c 0x80103178` | `Museum_step_relic_donation` | func | Behaviour (m7-stgsingle2 r1). `st1c:D_8010446C[2]`; flag pair 0x54B+i and 0x38+i; the donation route in `docs/pc-playthrough.md`, “The crystal's visitor”. |
| `st1c 0x80102FD0` | `Museum_step_receptionist_intro` | func | Behaviour (m7-stgsingle2 r1). `st1c:D_8010446C[1]`; selected by `func_80102F50` while flag 0x40 is clear. |
| `st1c 0x801034C8` | `Museum_step_relic_display` | func | Behaviour (m7-stgsingle2 r1). `st1c:D_801037E4[0x22]`; upper gallery setup spawns kind 0x22 for each flag at 0x38+i and stores i in f0C. The position, heading and message come from that index. |
| `st1c 0x80102E3C` | `Museum_init_receptionist` | func | Behaviour (m7-stgsingle2 r1). `st1c:D_80104478[0]`; slot 1 is the receptionist dispatcher through `D_8010446C` (intro and donation). |
| `st1c 0x801002B0` | `Museum_setup_upper_gallery` | func | Behaviour (m7-stgsingle2 r1). `st1c:D_80103C5C`; kind 0x22 and relic index written to new objects. Area 1 and its score bands are traced in `docs/pc-playthrough.md`, “The crystal's visitor”. |

### m7-farmhits14 r1 (2026-10-25): st1c, names kept

| Unit addr | Name | Kind | Source |
|---|---|---|---|
| st1c `0x80102FD0` | same | func | kept (MATCHING): four-state cutscene step of a stage object (camera hold 0x92 above it via `Camera_move_start_scene_hold`, `func_8003A13C` waits, `Camera_move_end_scene_restore`, back to state 0), then the common step `func_80032488` unless state 1 or 3 finished. Parameter `obj`, local `look` (the four-word camera target). No name: what the object is is not read |

### m7-stageasm27-r2 naming pass

| `st1c 0x8010001C` | `Stg_install_object_tables` | func | Stores six object table addresses in scratchpad 0x58..0x6C and clears D_800B5320. Identical to the st16 copy in the family scan. |
| `st1c 0x80100360` | `St1c_scene_flag_score_band` | func | Totals the weights of set scene flags 0x38..0x3F and returns the 0..3 band used by two scene handlers. |
| `st1c 0x80103C8C` | `St1c_scene_flag_weights` | data | The score helper indexes this byte table directly by scene flag. |
| `st1c 0x80102DF8` | `St1c_first_set_flag_index_54B` | func | Returns the first set flag's index relative to 0x54B, or 0xFF when all eight are clear. |
| `st1c 0x80103400` | `Museum_step_receptionist_run` (was `func_`) | func | m7-stgname3fix r1: behaviour: slot 1 of `D_80104478` (slot 0 `Museum_init_receptionist`, whose row calls slot 1 the receptionist dispatcher): runs the step handler by f09 from `D_8010446C` (`Museum_wait_receptionist_talk` 0, `Museum_step_receptionist_intro` 1, `Museum_step_relic_donation` 2); one copy of the f09 dispatcher family |
| `st1c 0x801010C0` | `Stg_near_mode2_pick` (was `func_`) | func | m7-stgname4 r1: behaviour: state 1 of the near-actor mode-2 table (Stg_near_mode2_run): draws a step from D_80104360 (rand): 0 walk (state 2 or 3 by f35E; run speed and animation 2 with f0D mask 0x08, else walk), 1 pause (state 4, idle animation), 2 turn around (f364 = f56 + 0x800, state 5); sets the countdown f350 from a random entry of the chosen D_80104370 row. FAKEMATCH(countdown-row): rename only, body unchanged |

### m7-solsw136 r1

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `st1c 0x80102D50` | `Stg_player_in_front_box` | func | the same function as st05 `0x8010FD68`, st0c `0x80105620` and st12 `0x80104470`, which carry this name (identical asm, `tools/families.py`): the player lies in a box in front of the object, half-size `margin`. MATCHING; m7-names33 r1: the rename stays in st1c (its nine call sites and three declarations, all in text.c) |

### m7-stgpair10 r1: proposals for stage families of 2 or 3 copies (ruling 21: no code change)

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1c 0x8010345C` (was `func_8010345C`) | `Stg_actor_run_state_queue_shadow` | func | Applied by m7-stgapply26 r1 (ruling 23; every copy of the family; the m7-stgpair10 r1 proposal, not faulted by its review). Proposal text: m7-stgpair10 r1: same family as the st08 row (108 B; see the section note on the relocation mask). Its tables: subkind 2 (not 1) of kind 74 (`D_80103644` = `D_80103650[74]`; word 1 is 0); state table `D_80104478` (0 `Museum_init_receptionist`, 1 `Museum_step_receptionist_run`, 2 `func_8010343C`). |

### m7-stgnamesw1 r1: st00-st0f single-copy proposals from the Opus naming swarm (opusswarm1, proposals only)

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1c:func_801001D0` | `Stg_clear_entry_word` | func | Applied in m7-stgapply74fix r1; NEW-BETTER family wording where an older actor-specific proposal differed. Behaviour: Clears the shared entry word D_800989FC after entry setup. Earlier proposal evidence retained: m7-stgnamesw1 r1 (family of the st07 / st0e rows above, found by the check; 16 B): the same one-store body `D_800989FC` = 0, the shared entry word; one name for all ten copies. |

## m7-stgfam5plus5 r1: st1c individually evidenced wrappers

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1c 0x8010343C` | `St1c_defer_record_3C0_free_343C` (was `func_8010343C`) | func | Applied by m7-stgfam5plus5 r1. New individual census name: sole direct callee `func_80031824`; releases its record to that pool, no constant arguments. Address suffix distinguishes this unit's wrappers. Callee semantics in `src/main/game_80031618.c`. |

### m7-namepass10 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1c 0x80103650` | `Museum_pool_20_handler_rows` (was `D_80103650`) | data | `Stg_install_object_tables`, `src/ovl/st1c/museum.c:38`, installs the pool dispatch table in scratchpad slot 0x58; main indexes it in src/main/game_800155A4.c:1091. |
| `st1c 0x80103790` | `Museum_pool_40_handler_rows` (was `D_80103790`) | data | `Stg_install_object_tables`, `src/ovl/st1c/museum.c:39`, installs the pool dispatch table in scratchpad slot 0x5C; main indexes it in src/main/game_800155A4.c:1105. |
| `st1c 0x801037A4` | `Museum_pool_60_handlers` (was `D_801037A4`) | data | `Stg_install_object_tables`, `src/ovl/st1c/museum.c:40`, installs the pool dispatch table in scratchpad slot 0x60; main indexes it in src/main/game_800155A4.c:1140. |
| `st1c 0x801037A8` | `Museum_stage_effect_kind_handlers` (was `D_801037A8`) | data | `Stg_install_object_tables`, `src/ovl/st1c/museum.c:41`, installs the pool dispatch table in scratchpad slot 0x64; main indexes it in src/main/game_800155A4.c:1162. |
| `st1c 0x801037E0` | `Museum_pool_C0_handlers` (was `D_801037E0`) | data | `Stg_install_object_tables`, `src/ovl/st1c/museum.c:42`, installs the pool dispatch table in scratchpad slot 0x68; main indexes it in src/main/game_800155A4.c:1193. |
| `st1c 0x801037E4` | `Museum_pool_E0_handlers` (was `D_801037E4`) | data | `Stg_install_object_tables`, `src/ovl/st1c/museum.c:43`, installs the pool dispatch table in scratchpad slot 0x6C; main indexes it in src/main/game_800155A4.c:1207. |
| `st1c 0x801038C0` | `Museum_entry_spawn_lists` (was `D_801038C0`) | data | `Stg_entry_setup`, `src/ovl/st1c/museum.c:79`, passes the selected spawn list to func_8002EA50 (src/main/game_8002D004.c:947). |
| `st1c 0x80103998` | `Museum_environment_blocks` (was `D_80103998`) | data | `Stg_entry_setup`, `src/ovl/st1c/museum.c:81`, selects an eight-byte environment block and a forty-byte entry record for Scene_apply_environment. |
| `st1c 0x80103A18` | `Museum_entry_environment_block_indices` (was `D_80103A18`) | data | `Stg_entry_setup`, `src/ovl/st1c/museum.c:81`, selects an eight-byte environment block and a forty-byte entry record for Scene_apply_environment. |
| `st1c 0x80103948` | `Museum_entry_environment_records` (was `D_80103948`) | data | `Stg_entry_setup`, `src/ovl/st1c/museum.c:81`, selects an eight-byte environment block and a forty-byte entry record for Scene_apply_environment. |
| `st1c 0x80103C84` | `Museum_area_handler_rows` (was `D_80103C84`) | data | `Stg_area_row_handler_run`, `src/ovl/st1c/museum.c:101`, selects a handler row by scene, then an entry by area. |
| `st1c 0x80104228` | `Museum_near_actor_handlers` (was `D_80104228`) | data | `Stg_near_actor_run`, `src/ovl/st1c/museum.c:181`, calls the indexed handler; linked slots [0] Stg_near_actor_init, [1] Stg_near_actor_step. |
| `st1c 0x80103CCC` | `Museum_near_actor_draw_parameters` (was `D_80103CCC`) | data | `Stg_near_actor_step`, `src/ovl/st1c/museum.c:283`, uses near actor draw parameters: shape = D_80103CCC[actor->f02];. |
| `st1c 0x80104234` | `Museum_near_actor_mode_handlers` (was `D_80104234`) | data | `Stg_near_actor_step`, `src/ovl/st1c/museum.c:293`, calls the indexed handler; linked slots [0] Stg_idle_run, [1] Stg_near_mode1_run. |
| `st1c 0x80104258` | `Museum_idle_state_handlers` (was `D_80104258`) | data | `Stg_idle_run`, `src/ovl/st1c/museum.c:327`, calls the indexed handler; linked slots [0] Stg_idle_wait_start, [1] Stg_idle_wait. |
| `st1c 0x80104268` | `Museum_idle_wait_delays` (was `D_80104268`) | data | `Stg_idle_wait_start`, `src/ovl/st1c/museum.c:336`, uses idle wait delays: u8 *row = D_80104268[r->f0E & 3];. |
| `st1c 0x801042A8` | `Museum_near_mode1_state_handlers` (was `D_801042A8`) | data | `Stg_near_mode1_run`, `src/ovl/st1c/museum.c:390`, calls the indexed handler; linked slots [0] Stg_near_mode1_begin, [1] Stg_near_mode1_pick. |
| `st1c 0x80104314` | `Museum_near_mode1_delays` (was `D_80104314`) | data | `Stg_near_mode1_pick`, `src/ovl/st1c/museum.c:419`, uses near mode1 delays: u8 *row = D_80104314[0];. |
| `st1c 0x801042D4` | `Museum_near_mode1_action_choices` (was `D_801042D4`) | data | `Stg_near_mode1_pick`, `src/ovl/st1c/museum.c:420`, uses near mode1 action choices: u8 *idx = D_801042D4 + ((u8)r->f0D & 0x30);. |
| `st1c 0x80104334` | `Museum_near_mode1_turn_delays` (was `D_80104334`) | data | `Stg_near_mode1_pick`, `src/ovl/st1c/museum.c:443`, uses near mode1 turn delays: row = D_80104334;. |
| `st1c 0x80104344` | `Museum_near_mode2_state_handlers` (was `D_80104344`) | data | `Stg_near_mode2_run`, `src/ovl/st1c/museum.c:611`, calls the indexed handler; linked slots [0] Stg_near_mode2_begin, [1] Stg_near_mode2_pick. |
| `st1c 0x80104370` | `Museum_near_mode2_delays` (was `D_80104370`) | data | `Stg_near_mode2_pick`, `src/ovl/st1c/museum.c:643`, uses near mode2 delays: u8 *delay_row = D_80104370[0];. |
| `st1c 0x80104360` | `Museum_near_mode2_action_choices` (was `D_80104360`) | data | `Stg_near_mode2_pick`, `src/ovl/st1c/museum.c:644`, uses near mode2 action choices: s32 choice = D_80104360[rand() & 0xF];. |
| `st1c 0x801043CC` | `Museum_wander_kind_2A_action_choices` (was `D_801043CC`) | data | `Stg_wander_pick`, `src/ovl/st1c/museum.c:862`, uses wander kind 2A action choices: row = D_801043CC;. |
| `st1c 0x801043EC` | `Museum_wander_kind_2A_fast_walk_choices` (was `D_801043EC`) | data | `Stg_wander_pick`, `src/ovl/st1c/museum.c:863`, uses wander kind 2A fast walk choices: away = D_801043EC;. |
| `st1c 0x801043FC` | `Museum_wander_delays` (was `D_801043FC`) | data | `Stg_wander_pick`, `src/ovl/st1c/museum.c:864`, uses wander delays: wait = D_801043FC; . |
| `st1c 0x801043BC` | `Museum_wander_action_choices` (was `D_801043BC`) | data | `Stg_wander_pick`, `src/ovl/st1c/museum.c:866`, uses wander action choices: row = D_801043BC;. |
| `st1c 0x801043DC` | `Museum_wander_fast_walk_choices` (was `D_801043DC`) | data | `Stg_wander_pick`, `src/ovl/st1c/museum.c:867`, uses wander fast walk choices: away = D_801043DC;. |
| `st1c 0x8010441C` | `Museum_near_mode5_step_handlers` (was `D_8010441C`) | data | `Stg_near_mode5_run`, `src/ovl/st1c/museum.c:1182`, calls the indexed handler; linked slots [0] Stg_near_mode5_face_begin, [1] Stg_near_mode5_face_track. |
| `st1c 0x80104428` | `Museum_near_mode6_step_handlers` (was `D_80104428`) | data | `Stg_near_mode6_run`, `src/ovl/st1c/museum.c:1263`, calls the indexed handler; linked slots [0] Stg_near_mode6_begin, [1] Stg_near_mode4_face_track. |
| `st1c 0x80104440` | `Museum_near_mode7_step_handlers` (was `D_80104440`) | data | `Stg_near_mode7_run`, `src/ovl/st1c/museum.c:1337`, calls the indexed handler; linked slots [0] Stg_near_mode7_camera_begin, [1] Stg_near_mode7_request_post. |
| `st1c 0x80104454` | `Museum_near_mode8_step_handlers` (was `D_80104454`) | data | `Stg_near_mode8_run`, `src/ovl/st1c/museum.c:1449`, calls the indexed handler; linked slots [0] Stg_near_mode8_face_begin, [1] Stg_near_mode8_face_track. |
| `st1c 0x801041AC` | `Museum_near_walk_speeds` (was `D_801041AC`) | data | `Stg_near_move_speed`, `src/ovl/st1c/museum.c:1577`, uses near walk speeds: return D_801041AC[r->f02];. |
| `st1c 0x8010446C` | `Museum_receptionist_mode_handlers` (was `D_8010446C`) | data | `Museum_step_receptionist_run`, `src/ovl/st1c/museum.c:1836`, calls the indexed handler; linked slots [0] Museum_wait_receptionist_talk, [1] Museum_step_receptionist_intro. |
| `st1c 0x80104478` | `Museum_receptionist_handlers` (was `D_80104478`) | data | `Stg_actor_run_state_queue_shadow`, `src/ovl/st1c/museum.c:1850`, calls the indexed handler; linked slots [0] Museum_init_receptionist, [1] Museum_step_receptionist_run. |
| `st1c 0x80104484` | `Museum_relic_display_x` (was `D_80104484`) | data | `Museum_step_relic_display`, `src/ovl/st1c/museum.c:1881`, uses relic display x: display->f38.x = D_80104484[display->f0C * 4];. |
| `st1c 0x80104486` | `Museum_relic_display_y` (was `D_80104486`) | data | `Museum_step_relic_display`, `src/ovl/st1c/museum.c:1882`, uses relic display y: display->f38.y = D_80104486[display->f0C * 4];. |
| `st1c 0x80104488` | `Museum_relic_display_z` (was `D_80104488`) | data | `Museum_step_relic_display`, `src/ovl/st1c/museum.c:1883`, uses relic display z: display->f38.z = D_80104488[display->f0C * 4];. |
| `st1c 0x8010448A` | `Museum_relic_display_yaw` (was `D_8010448A`) | data | `Museum_step_relic_display`, `src/ovl/st1c/museum.c:1890`, uses relic display yaw: rot.vy = D_8010448A[display->f0C * 4];. |
| `st1c 0x80103644` | `Museum_pool_20_kind_4A_subhandlers` (was `D_80103644`) | data | `Stg_install_object_tables`, `src/ovl/st1c/museum.c:38`, installs the pool 20 table; row at kind 4A, subkind 0, points to Stg_near_actor_run; Actor_step_pool_20 performs both lookups. |
| `st1c 0x801044C4` | `Museum_relic_display_keys` (was `D_801044C4`) | data | `Museum_step_relic_display`, `src/ovl/st1c/museum.c:1877`, passes the selected relic byte as the key for the stage object table lookup at src/main/game_8002D004.c:1393. |

#### Proposals held in m7-namepass10 r1

| Address | Proposed data name | Reader and reason held |
|---|---|---|
| D_80103C3C | Museum_entry_gallery_spawn_lists | Museum_setup_entry_gallery at src/ovl/st1c/museum.c:115. same address spelling in st16 (cross-overlay proposal). |
| D_80103C5C | Museum_upper_gallery_spawn_lists | Museum_setup_upper_gallery at src/ovl/st1c/museum.c:134. same address spelling in st16 (cross-overlay proposal). |
| D_801043A0 | Museum_wander_state_handlers | Stg_wander_run at src/ovl/st1c/museum.c:813. same address spelling in st1e (cross-overlay proposal). |
| D_8010440C | Museum_near_mode4_step_handlers | Stg_near_mode4_run at src/ovl/st1c/museum.c:1044. same address spelling in st1e (cross-overlay proposal). |

### m7-namepass15 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1c 0x801041AC` | `St1c_near_walk_speeds` (was `Museum_near_walk_speeds`) | data | Family copy (m7-namepass15 r1) of `near_walk_speeds`: one stem per stage-shared role; stem source `Flutter_near_walk_speeds` (docs/naming/st1b.md:320 at BASE); stem choice: one stem; evidence: same role-specific reader `Stg_near_move_speed`, identical bytes; overlay data names carry `St<NN>_` (docs/naming.md, line 37). Old row: docs/naming/st1c.md:92. |
| `st1c 0x80104268` | `St1c_idle_wait_delays` (was `Museum_idle_wait_delays`) | data | Family copy (m7-namepass15 r1) of `idle_wait_delays`: one stem per stage-shared role; stem source `Flutter_idle_wait_delays` (docs/naming/st1b.md:301 at BASE); stem choice: one stem; evidence: same role-specific reader `Stg_idle_wait_start`, identical bytes; overlay data names carry `St<NN>_` (docs/naming.md, line 37). Old row: docs/naming/st1c.md:75. |
| `st1c 0x80104258` | `St1c_idle_state_handlers` (was `Museum_idle_state_handlers`) | data | Family copy (m7-namepass15 r1): one stem per stage-shared role; kept stem `idle_state_handlers` from `St03_idle_state_handlers` (docs/naming/st03.md:629); stem choice: namepass11 st00..st05; evidence: slots. Old row: docs/naming/st1c.md:74. |
| `st1c 0x80104228` | `St1c_near_actor_handlers` (was `Museum_near_actor_handlers`) | data | Family copy (m7-namepass15 r1): one stem per stage-shared role; kept stem `near_actor_handlers` from `St03_near_actor_handlers` (docs/naming/st03.md:627); stem choice: namepass11 st00..st05; evidence: slots. Old row: docs/naming/st1c.md:71. |
| `st1c 0x801042A8` | `St1c_near_mode1_state_handlers` (was `Museum_near_mode1_state_handlers`) | data | Family copy (m7-namepass15 r1): one stem per stage-shared role; kept stem `near_mode1_state_handlers` from `St03_near_mode1_state_handlers` (docs/naming/st03.md:630); stem choice: namepass11 st00..st05; evidence: slots. Old row: docs/naming/st1c.md:76. |
| `st1c 0x80104344` | `St1c_near_mode2_state_handlers` (was `Museum_near_mode2_state_handlers`) | data | Family copy (m7-namepass15 r1): one stem per stage-shared role; kept stem `near_mode2_state_handlers` from `St03_near_mode2_state_handlers` (docs/naming/st03.md:631); stem choice: namepass11 st00..st05; evidence: slots. Old row: docs/naming/st1c.md:80. |
| `st1c 0x8010440C` | `St1c_near_mode4_step_handlers` (was `D_8010440C`) | data | Family copy (m7-namepass15 r1): one stem per stage-shared role; kept stem `near_mode4_step_handlers` from `St03_near_mode4_step_handlers` (docs/naming/st03.md:633); stem choice: namepass11 st00..st05; evidence: slots. Old row: none (was an address name). |
| `st1c 0x8010441C` | `St1c_near_mode5_step_handlers` (was `Museum_near_mode5_step_handlers`) | data | Family copy (m7-namepass15 r1): one stem per stage-shared role; kept stem `near_mode5_step_handlers` from `St03_near_mode5_step_handlers` (docs/naming/st03.md:634); stem choice: namepass11 st00..st05; evidence: slots. Old row: docs/naming/st1c.md:88. |
| `st1c 0x80104428` | `St1c_near_mode6_step_handlers` (was `Museum_near_mode6_step_handlers`) | data | Family copy (m7-namepass15 r1): one stem per stage-shared role; kept stem `near_mode6_step_handlers` from `St03_near_mode6_step_handlers` (docs/naming/st03.md:635); stem choice: namepass11 st00..st05; evidence: slots. Old row: docs/naming/st1c.md:89. |
| `st1c 0x80104440` | `St1c_near_mode7_step_handlers` (was `Museum_near_mode7_step_handlers`) | data | Family copy (m7-namepass15 r1): one stem per stage-shared role; kept stem `near_mode7_step_handlers` from `St03_near_mode7_step_handlers` (docs/naming/st03.md:636); stem choice: namepass11 st00..st05; evidence: slots. Old row: docs/naming/st1c.md:90. |
| `st1c 0x80104454` | `St1c_near_mode8_step_handlers` (was `Museum_near_mode8_step_handlers`) | data | Family copy (m7-namepass15 r1): one stem per stage-shared role; kept stem `near_mode8_step_handlers` from `St03_near_mode8_step_handlers` (docs/naming/st03.md:637); stem choice: namepass11 st00..st05; evidence: slots. Old row: docs/naming/st1c.md:91. |
| `st1c 0x801043A0` | `St1c_wander_state_handlers` (was `D_801043A0`) | data | Family copy (m7-namepass15 r1): one stem per stage-shared role; kept stem `wander_state_handlers` from `St03_wander_state_handlers` (docs/naming/st03.md:632); stem choice: namepass11 st00..st05; evidence: slots. Old row: none (was an address name). |
| `st1c 0x80104234` | `St1c_near_actor_mode_handlers` (was `Museum_near_actor_mode_handlers`) | data | Family copy (m7-namepass15 r1): one stem per stage-shared role; kept stem `near_actor_mode_handlers` from `St03_near_actor_mode_handlers` (docs/naming/st03.md:628); stem choice: namepass11 st00..st05; evidence: slots. Old row: docs/naming/st1c.md:73. |

### m7-namepass21 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1c 0x80103940` | `St1c_entry_scratchpad50_words` (was `D_80103940`) | data | behaviour: `Stg_entry_setup` (`src/ovl/st1c/museum.c:56`). Entry-indexed word copied to scratchpad 0x50; no stronger interpretation claimed. Existing pointer forms are retained. |

### m7-xfamname1 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1c 0x80102CB0` | `Stg_near_stand_anim` (was `func_80102CB0`) | func | Applied by m7-xfamname2 r1. The selector returns 1 when the low byte of the kind equals 0x11 and 0 otherwise (`src/ovl/st1c/museum.c:1545`). `Stg_idle_wait_start` stores the result in anim_id. All 18 linked copies of the 16-byte function now use this name. |

### m7-xfamname2 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1c 0x80102CB0` | `Stg_near_stand_anim` (was `func_80102CB0`) | func | `Stg_idle_wait_start` selects the standing animation with this 16-byte stage function. It returns 1 when the low byte equals 0x11 and 0 otherwise. (`src/ovl/st1c/museum.c:335`, `:1545`) |

## m7-subrechdr1 r1: shared-header members read in this unit

| Address | Name | Kind | Source |
|---|---|---|---|
| `include/ovl/stgrec.h` (StgSubTail member) | `StgSubTail.centre_z` | field | The halfword at +0x10 of the 0x348 tail (StgRec f354.z), padding in `StgSubTail` until now. Every overlay's `Stg_wander_walk` (18) reads it with `lh` and clamps pos.z to it plus or minus `f16`, as it clamps pos.x to f354.x plus or minus f35C: the z of the wander centre (m7-subrechdr1). |

## m7-subrec150 r1: first sub-record typing pass in `text.c`

No new types or fields; no renames. Existing shared types reused, each at the offset, width and signedness of the original access
(`make check` byte-identical at the commit):

| Function | Site | Type and field | Access |
|---|---|---|---|
| `Museum_setup_upper_gallery` | spawned display +0x02, +0x00 | `StgRec.f02`, `StgRec.f00` (`u8`; the E0 pool object cast once, as st04, st08, st09 and st1a cast `Pool_take_classE0_object`'s result; its step handler `Museum_step_relic_display` reads it as `StgRec`) | `sb`; `lbu`/`sb` |
| `Stg_near_actor_step` | record +0x16 | `StgRec.pos.y` (`s16`), as the other overlays' copies of the family (`actor->pos.y = ground_y`) | `sh` |
| `Museum_step_relic_display` | record +0x03 passed to `func_8002F9C4` | `&StgRec.f03` (`u8`; `Table_lookup_entry` reads one byte through the key), as `Stg_near_actor_init` in this file | `addiu` |

Kept raw and tagged (19 lines at the tip): `Museum_setup_upper_gallery`'s `u8` store at +0xC (`StgRec.f0C` is `s8`: signedness
lesson); the base casts of the 0x348 tail to its views wider than `StgRec.sub` (`StgSub348`, `StgSubTail`, file-local `StgSubBox`:
extent lesson) and their two comment lines; `Stg_near_mode2_walk`'s tail +0x1A reread (codegen comment, protected) and its `StgPos`
copy from tail +0xC (`StgSubTail.fC` is a `u32`; `r->f354` is another base register); the countdowns of `Stg_near_mode1_wait`,
`Stg_near_mode2_wait` and `Stg_wander_wait` (`lhu` on the halfword +0x350 while `StgRec.f350` is `s16`, as m7-subrec127 found in st0c);
`Stg_player_in_front_box`'s `VECTOR` halfword reads (comment line); `Museum_step_relic_display`'s `MATRIX` at +0x18 (an owner extent
handed to `RotMatrixYXZ` and `ScaleMatrix`, over `pos.z` and `f1C`..`f34` of `StgRec`). The FAKEMATCH bodies (2) are untouched.

### m7-gname8 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1c 0x80103C3C` | `St1c_entry_gallery_score_band_spawn_lists` (was `D_80103C3C`) | data | `Museum_setup_entry_gallery` passes the base plus eight times the score band to `Scene_spawn_list` (`text.c:115`). |
| `st1c 0x80103C5C` | `St1c_upper_gallery_score_band_spawn_lists` (was `D_80103C5C`) | data | `Museum_setup_upper_gallery` selects the spawn list at eight times the score band before the relic loop (`text.c:134`). |
| `st1c 0x8010421C` | `St1c_near_actor_reach_box` (was `D_8010421C`) | data | `Stg_near_actor_init` stores this address at +0x10 for the reach test (`text.c:245`), as in st06 and st13. |
| `st1c 0x80104460` | `St1c_receptionist_reach_box` (was `D_80104460`) | data | `Museum_init_receptionist` sets the +0x10 reach address before advancing f08 (`text.c:1675`). |
| `st1c 0x801044CC` | `St1c_relic_display_reach_box` (was `D_801044CC`) | data | `Museum_setup_upper_gallery` allocates E0 displays (`text.c:138`). `Museum_step_relic_display` sets flag bits 1 and 2 and the +0x10 reach address (`text.c:1876,1884`). |

In `src/main/game_8003BE40.c`, `Actor_seek_target` passes the +0x10 owner word (lines 3135 and 3150) to `Actor_probe_reach_box` for actors (3193, 3203, 3213) and E0 slots (3233). The probe treats it as a `ReachBox` address at line 3264.

### m7-frenb3 r1 (row S)

| Address | Name | Kind | Source |
|---|---|---|---|
| `St1cMotionRec.f10` | `reach_box` (was `f10`) | field | `.team/m7-renameplan1fix1-r1-report.md` row S (grp2:225); sites: `src/ovl/st1c/museum.c` |

### m7-frenb4 r1 (row hTAIL)

| Address | Name | Kind | Source |
|---|---|---|---|
| `StgSubTail.f8` | `countdown` (was `f8`) | field | `.team/m7-renameplan2-r1-report.md` row hTAIL (hdr3:150–164; st17 uses checked); sites: `include/ovl/stgrec.h`, `src/ovl/st1c/museum.c` |
| `StgSubTail.fA` | `home_heading` (was `fA`) | field | `.team/m7-renameplan2-r1-report.md` row hTAIL (hdr3:150–164; st17 uses checked); sites: `include/ovl/stgrec.h`, `src/ovl/st1c/museum.c` |

### m7-frenb4 r1 (row R2)

| Address | Name | Kind | Source |
|---|---|---|---|
| `StgSub348.fA` | `home_heading` (was `fA`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R2 (F128–129); sites: `src/ovl/st1c/museum.c` |
| `StgSub348.f20` | `near_range` (was `f20`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R2 (F128–129); sites: `src/ovl/st1c/museum.c` |
| `StgSubBox.f8` | `countdown` (was `f8`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R2 (st03+§1); sites: `src/ovl/st1c/museum.c` |
| `StgSubBox.f14` | `box_extent_x` (was `f14`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R2 (st03+§1); sites: `src/ovl/st1c/museum.c` |
| `StgSubBox.f16` | `box_extent_z` (was `f16`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R2 (st03+§1); sites: `src/ovl/st1c/museum.c` |
| `StgSubBox.f1E` | `state_after_turn` (was `f1E`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R2 (st03+§1); sites: `src/ovl/st1c/museum.c` |
