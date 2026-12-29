# Names: st1e

Part of `docs/naming.md` (split by tools/namingsplit.py, m7-namesplit1): the name rows of st1e, each under the heading and table header it had there; the prose of a section is in `docs/naming/notes.md`. A new row goes under its task's heading (add the heading and the table header when the section is new). A link `naming-log.md#x` in a row names a section now in `docs/naming-log/<unit>.md`.

## Names

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1e 0x80102F68` | `St1e_dispatch_sprite_scroll` (was `func_80102F68`) | func | Applied by m7-stgfam5plus6 r1; [source proposal and behaviour](../naming-log/st1a.md#m7-stgfam5plus6-r1-dispatch). Table `D_801058DC` (801058DC): `Stg_init_sprite_scroll`, `Stg_scroll_sprite_list`, `Stg_finish_sprite_scroll`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st1e 0x80102708` | `St1e_step_vertex_schedule_actor` (was `func_80102708`) | func | Applied by m7-stgfam5plus6 r1; [source proposal and behaviour](../naming-log/st1a.md#m7-stgfam5plus6-r1-actor-loops). At f08 zero calls `Stg_init_vertex_schedules_a`; every frame calls `Stg_step_scheduled_animation` and `func_8002C8CC(record,0x32,0x2AB,0)`. Name describes the complete actor loop, not a new model semantic. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st1e 0x80101600` | `Ending_step_kind_2D_effect` | func | Behaviour (m7-stgsingle5 r1). `D_80103DC8[0x2D]` points to `D_80103DB0`; word 0 calls this handler. It selects clip 0 or 1 from f09 and calls `func_8002C8CC` under mask 0x02. |
| `st1e 0x80101844` | `Ending_step_kind_5C_effect` | func | Behaviour (m7-stgsingle5 r1). `D_80103DC8[0x5C]` points to `D_80103DBC`; word 0 calls this handler. It selects clip 0 or 1 from f09 and calls `func_8002C8CC` under mask 0x02. |
| `st1e 0x80101554` | `Ending_step_kind_26_effect` | func | Behaviour (m7-stgsingle5 r1). `D_80103DC8[0x26]` points to `D_80103DA8`; word 0 calls this handler. It starts clip 1 and calls `func_8002C8CC` under mask 0x02. |
| `st1e 0x801016EC` | `Ending_step_kind_34_effect` | func | Behaviour (m7-stgsingle5 r1). `D_80103DC8[0x34]` points to `D_80103DB4`; word 0 calls this handler. It starts clip 1 and calls `func_8002C8CC` under mask 0x02. |
| `st1e 0x80101798` | `Ending_step_kind_38_effect` | func | Behaviour (m7-stgsingle5 r1). `D_80103DC8[0x38]` points to `D_80103DB8`; word 0 calls this handler. It starts clip 1 and calls `func_8002C8CC` under mask 0x02. |
| `st1e 0x80101350` | `Ending_step_kind_09_effect` | func | Behaviour (m7-stgsingle5 r1). `D_80103DC8[0x09]` points to `D_80103D98`; word 0 calls this handler. It starts clip 1 and calls `func_8002C8CC` under mask 0x02. |
| `st1e 0x801013FC` | `Ending_step_kind_13_effect` | func | Behaviour (m7-stgsingle5 r1). `D_80103DC8[0x13]` points to `D_80103DA0`; word 0 calls this handler. It starts clip 1 and calls `func_8002C8CC` under mask 0x02. |
| `st1e 0x801014A8` | `Ending_step_kind_17_effect` | func | Behaviour (m7-stgsingle5 r1). `D_80103DC8[0x17]` points to `D_80103DA4`; word 0 calls this handler. It starts clip 1 and calls `func_8002C8CC` under mask 0x02. |
| `st1e 0x80101E3C` | `Ending_refresh_model_and_step_actor` | func | Behaviour (m7-stgsingle5 r1). Linked `D_80104A4C[1]` in `Ending_step_actor_pose`. Entry mode setup also calls it directly. |
| `st1e 0x801005B0` | `Ending_cue_0C_set_modes_and_advance_actor` | func | Behaviour (m7-stgsingle5 r1). Linked words 0x80104994 and 0x80104998 in the `D_8010496C` cue table. |
| `st1e 0x80100664` | `Ending_cue_0E_set_modes_and_advance_actor` | func | Behaviour (m7-stgsingle5 r1). Linked words 0x801049A4 and 0x801049A8 in `D_8010496C`. |
| `st1e:func_80101E28` (proposed) | `Ending_step_actor_rot_z` | func | Behaviour (m7-stgsingle2 r1). `st1e:D_80104A38[4]`; rotation vector at record +0x54 in `src/main/actor_anim.c` and `StgMove`. Removing the existing `(u16)` cast is a PLAIN MATCH (formlint). |
| `st1e 0x80100530` | `Ending_cue_0A_set_actor_modes` | func | Behaviour (m7-stgsingle2 r1). `st1e:D_8010496C[0x0A]`; two actor mode stores in `text.c`. |
| `st1e 0x80100780` | `Ending_cue_11_set_actor_modes` | func | Behaviour (m7-stgsingle2 r1). `st1e:D_8010496C[0x11]`; two actor mode stores in `text.c`. |
| `st1e 0x80100C2C` | `Ending_cue_17_set_actor_modes` | func | Behaviour (m7-stgsingle2 r1). `st1e:D_8010496C[0x17]`; two actor mode stores in `text.c`. |
| `st1e 0x80100C64` | `Ending_cue_18_place_actor` | func | Behaviour (m7-stgsingle2 r1). `st1e:D_8010496C[0x18]`; actor coordinate and mode stores in `text.c`. |
| `st1e 0x80101B5C` | `Ending_move_actor_forward_slow` | func | Behaviour (m7-stgsingle2 r1). `st1e:D_80104A24[1]`; speed argument to `func_8002FEA4` in `text.c`. |
| `st1e 0x8010061C` | `Ending_cue_0D_advance_actor` | func | Behaviour (m7-stgsingle2 r1). `st1e:D_8010496C[0x0D]`; actor state and flag stores in `text.c`. |
| `st1e 0x80101BAC` | `Ending_turn_and_move_actor` | func | Behaviour (m7-stgsingle2 r1). `st1e:D_80104A24[3]`; motion offsets in `StgMove`, and `func_8002FEA4` in `src/main/model_tables.c`. |
| `st1e 0x801006E0` | `Ending_cue_0F_place_actor` | func | Behaviour (m7-stgsingle2 r1). `st1e:D_8010496C[0x0F]`; actor position, heading and mode stores in `text.c`. |
| `st1e 0x80101CB8` | `Ending_init_entry_mode_actor` | func | Behaviour (m7-stgsingle2 r1). `st1e:D_80104A4C[0]`; scale and colour stores and call to `func_80101E3C`. |
| `st1e 0x801004F8` | `Ending_cue_09_set_actor_modes` | func | Behaviour (m7-stgsingle2 r1). `st1e:D_8010496C[0x09]`; two actor mode stores in `text.c`. |
| `st1e 0x80101AF0` | `Ending_init_forward_actor` | func | Behaviour (m7-stgsingle2 r1). Init call in `func_80101C74`; the actor's movement table is `st1e:D_80104A24`. |
| `st1e 0x80100720` | `Ending_cue_10_set_actor_modes` | func | Behaviour (m7-stgsingle2 r1). `st1e:D_8010496C[0x10]`; initial mode stores and delayed state advance in `text.c`. |
| `st1e 0x801002F0` | `Ending_start_scene` | func | Behaviour (m7-stgsingle2 r1). `st1e:D_8010440C[11]` selects `D_801043D4`; transition 0x4C and the observed Roll-and-credits route in `docs/pc-ahead.md`. |
| `st1e 0x80101CF8` | `Ending_start_actor_anim_02_at_3B` | func | Behaviour (m7-stgsingle2 r1). `st1e:D_80104A38[0]`; `func_800322A8` selects animation and entry in `src/main/actor_anim.c`. |
| `st1e 0x80100568` | `Ending_cue_0B_advance_actor` | func | Behaviour (m7-stgsingle2 r1). `st1e:D_8010496C[0x0B]`; initial flag clear and state advance in `text.c`. |
| `st1e 0x80100998` | `Ending_cue_14_start_actor_pair` | func | Behaviour (m7-stgsingle2 r1). `st1e:D_8010496C[0x14]`; flag, coordinate and delayed mode writes in `text.c`. |
| `st1e 0x80100A14` | `Ending_cue_15_reposition_actors` | func | Behaviour (m7-stgsingle2 r1). `st1e:D_8010496C[0x15]`; coordinate, heading and mode stores in `text.c`. |
| `st1e 0x80100E60` | `Ending_cue_1B_set_actor_pose` | func | Behaviour (m7-stgsingle2 r1). `st1e:D_8010496C[0x1B]`; entry request and actor stores in `text.c`. |
| `st1e:func_801005B0` (proposed) | `Ending_cue_0C_set_actor_modes` | func | Behaviour (m7-stgsingle2 r1). `st1e:D_8010496C[0x0C]`; initial mode assignments and later state advance in `text.c`. Removing either of two existing `(u8)` casts is a PLAIN MATCH (formlint). |
| `st1e:func_80101E3C` (proposed) | `Ending_run_actor_entry_mode` | func | Behaviour (m7-stgsingle2 r1). `st1e:D_80104A4C[1]` and call from the initial state; `func_8002F9C4` uses `ENTRY_TABLE_STAGE` in `src/main/model_tables.c`. The existing call passes the address of the first byte where the callee expects the record (extentlint); the form needs a separate change. |
| `st1e 0x801008F0` | `Ending_cue_13_set_actor_flags` | func | Behaviour (m7-stgsingle2 r1). `st1e:D_8010496C[0x13]`; six flag writes at frame zero in `text.c`. |
| `st1e 0x801003A0` | `Ending_cue_07_place_actor` | func | Behaviour (m7-stgsingle2 r1). `st1e:D_8010496C[0x07]`; entry request, fixed-point coordinate stores and actor flag writes in `text.c`. |
| `st1e 0x801022F0` | `Ending_step_actor_anim_10` | func | Behaviour (m7-stgsingle2 r1). `st1e:D_80104E1C[0]`; `func_80102698` gates the actor position and animation updates on the f0D byte. |
| `st1e 0x80101EC4` | `Ending_step_actor_pose` | func | Behaviour (m7-stgsingle2 r1). `st1e:D_80103DAC` object loop; `D_80104A4C` state dispatch, `func_80030150` and animation steps in `src/main/actor_anim.c`. |
| `st1e 0x80100664` | `Ending_cue_0E_set_actor_modes` | func (proposed) | Behaviour (m7-stgsingle2 r1). `st1e:D_8010496C[0x0E]` sets three modes and advances one actor later. `formlint` matched two cast removals. The naming pass leaves the body as written. |
| `st1e 0x80102AFC` | `Ending_chain_actor_anim_01` | func | Behaviour (m7-stgsingle2 r1). Ending object animation table `st1e:D_801052D4[0]` and the three animation starts in `sprite_scroll_textures.c`. |
| `st1e 0x80102ED8` | `Ending_queue_fixed_shadow` | func | Behaviour (m7-stgsingle2 r1). Ending object table at `st1e:0x8010418C`; `func_8002CA10` queues the position for `Shadow_draw_queued_quad` in `src/main/shadow.c`. |
| `st1e 0x80102E4C` | `Ending_init_shadow_position` | func | Behaviour (m7-stgsingle2 r1). One-time call from `Ending_queue_fixed_shadow`; selected D_801052EC triplet in `sprite_scroll_textures.c`. |
| `st1e 0x80102C04` | `Ending_step_actor_anim_04` | func | Behaviour (m7-stgsingle2 r1). Ending object animation table `st1e:D_801052D4[2]`; pose setup in `src/main/actor_anim.c:func_80032304`. |
| `st1e 0x80100C9C` | `Ending_cue_19_toggle_actor_motion` | func | Behaviour (m7-stgsingle2 r1). Cue 0x19 of D_8010496C times motion flag f0D in the two linked actors and switches the f30 actor to mode 4. |
| `st1e 0x8010238C` | `Ending_step_actor_anim_11` | func | Behaviour (m7-stgsingle2 r1). Slot 1 of D_80104E1C starts animation 0x11 and uses the animation byte to time motion gating and X movement. |
| `st1e 0x8010258C` | `Ending_step_actor_anim_13` | func | Behaviour (m7-stgsingle2 r1). Slot 3 of D_80104E1C chains animations 0x13 to 0x15 at animation-byte values 0x18 and 0x0B. |
| `st1e 0x8010043C` | `Ending_cue_08_set_actor_modes` | func | Behaviour (m7-stgsingle2 r1). Cue 0x08 of D_8010496C requests entry 1 and sets linked modes 0, 0 and 2 before advancing the f2C actor at frame 0xBA. |
| `st1e 0x80100ED4` | `Ending_step_script_close` | func | Behaviour (m7-stgsingle2 r1). Final cue 0x1C of D_8010496C sequences CD work and effects through f05, then advances f04. |
| `st1e 0x80100A90` | `Ending_cue_16_set_actor_modes` | func | Behaviour (m7-stgsingle2 r1). Cue 0x16 of D_8010496C requests entry 1, sets three linked actors' modes and advances the f28 actor at frame 0x78. |
| `st1e 0x801007B8` | `Ending_cue_12_spawn_effects` | func | Behaviour (m7-stgsingle2 r1). Cue 0x12 of D_8010496C requests entry 2 and attempts eleven kind 0x2A effect allocations. |
| `st1e 0x80102468` | `Ending_step_actor_anim_12` | func | Behaviour (m7-stgsingle2 r1). Slot 2 of D_80104E1C starts animation 0x12 and gates the motion update through f0D. |
| `st1e St1eScroll +0x06` | `St1eScroll.line_in_row` (keeps `h`) | field | proposed (m7-solsw91 fix 1): within-row line counter read/reset/advanced by `func_80102FD8`; member spelling unchanged. |
| `st1e 0x801033B4` | `Stg_anim_start` | func | proposed (m7-solsw91): Loads script/first command by script_id, initializes duration/image/ticks, then enters state 1. |
| `st1e 0x80103450` | `Stg_anim_update` | func | proposed (m7-solsw91): Counts shown ticks, advances expired entries, requests release on end, and updates the palette. |
| `st1e 0x801034B8` | `Stg_anim_palette_step` | func | proposed (m7-solsw91): Blends previous/current RGB15 palettes by shown/entry ticks, or copies the previous palette once. |
| `st1e 0x801036AC` | `Stg_anim_advance` | func | proposed (m7-solsw91): Advances/jumps a four-byte command list, returns -1 at timed end, and reloads duration/image. |
| `st1e 0x80103760` | `Stg_spawn_node_animators` | func | superseded: the family is `Stg_texture_spawn_set` (applied by m7-stgapply26 r1, the m7-stgpair7 r1 row below). Was proposed (m7-solsw91): Allocates five kind-6 nodes indexed 0..4, loads stage-selected node headers, propagates mask 0x20, releases spawner. |
| `st1e 0x80103858` | `Stg_step_node_pair4_cycle` | func | proposed (m7-solsw91): Node sublist 0, pair 4: mask 0x18 of the incremented counter selects four even bytes in table row 0. |
| `st1e 0x801038E4` | `Stg_step_node_pair4_sequence` | func | proposed (m7-solsw91): Node sublist 0, pair 4: a 14-frame cell/tick sequence updates four even bytes of table row 0. |
| `st1e 0x801039C4` | `Stg_step_node_pair5_sequence` | func | proposed (m7-solsw91): Node sublist 0, pair 5: a five-frame cell/tick sequence updates four even bytes of table row 0. |
| `st1e 0x80103AA4` | `Stg_step_node_pair6_sequence` | func | proposed (m7-solsw91): Node sublist 0, pair 6: a nine-frame cell/tick sequence updates four even bytes of table row 0. |
| `st1e 0x80103B84` | `Stg_step_node_pair7_sequence` | func | proposed (m7-solsw91): Node sublist 0, pair 7: a 12-frame sequence on a six-column sheet updates coordinate bytes in table rows 0 and 1. |
| `st1e 0x80102FA4` | `Stg_init_sprite_scroll` | func | behaviour (m7-solsw91): D_801058DC state 0 clears scroll control/counters; pool dispatcher; no family; `rename.py`. |
| `st1e 0x801031D8` | `Stg_finish_sprite_scroll` | func | behaviour (m7-solsw91): D_801058DC state 2 increments scene byte +5 and releases scroll record; no family; `rename.py`. |
| `st1e 0x8010320C` | `Stg_draw_scroll_sprite` | func | behaviour (m7-solsw91): called three times per row by the pool scroll; emits/links an FT4 from sprite UVs; no family; `rename.py`. |
| `st1e 0x80105330` | `Stg_scroll_sprite_data` | data | behaviour (m7-solsw91): 195 four-byte sprite entries then 168 four-byte scroll rows; users confined to pool and its PC fixture; `rename.py`. |
| `st1e 0x801000AC` | `Stg_install_object_tables` | func | behaviour (m7-names62 r1): Installs six object-table addresses in scratchpad 0x58..0x6C and clears D_800B5320. |
| `st1e 0x8010029C` | `Stg_dispatch_entry_controller` | func | proposed (m7-solsw91): Stage/entry bytes select a nested handler table; invokes it on D_800989F8. |
| `st1e 0x80101118` | `Scene_call_active_handler` | func | proposed (m7-solsw91): Unless f08 is 0xFF, calls word 1 of the callback table at fA4 on the record. |
| `st1e 0x80101158` | `Stg_step_scene_controller` | func | behaviour (m7-names62 r1): Waits for player/fade/cue, starts the script, steps callbacks, then prepares a stage-0x15 request. |
| `st1e 0x80101930` | `Stg_spawn_radial_effect_38` | func | behaviour (m7-names62 r1): Allocates kind 0x38 and stores its center x/z, zero radius, heading and radial speed. |
| `st1e 0x801019C0` | `Stg_step_radial_effect` | func | behaviour (m7-names62 r1): Grows fDC by fE0; positions x/z around fCC/fD4 using sine/cosine of fDE; updates position and matrix. |
| `st1e 0x8010033C` | `Stg_request_entry` | func | behaviour (m7-solsw91): stage 0x1E + entry request; `stgreq_ids.h`, six pool callers; `rename.py`. |
| `st1e 0x80101078` | `Stg_start_scene_script` | func | behaviour (m7-solsw91): state 3 of `Stg_step_scene_controller`; starts D_8010496C, spawns 12 actors + kind-6 effect; `rename.py`. |

### The sweep95 conversions (m7-sweep95 r1, 2026-10-26): names kept

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `st1e 0x80102FD8` | `Stg_scroll_sprite_list` | func | proposed (m7-solsw91, FUNCTIONAL): three sprites per row, 18 frames per line, stop at row 0xA5; guarded dead read; own fixture. |

### m7-stageasm27-r2 naming pass

| `st1e 0x80101E28` | `Ending_step_actor_z_rotation` | func | Behaviour (m7-stgsingle10 r1). D_80104A38[4] in Ending_refresh_model_and_step_actor. Ending_step_actor_pose calls func_800334C4 in mode 4, which builds the pose from the X, Y and Z angle halfwords at +0x54, +0x56 and +0x58. |

## Per-task naming notes

| `st1e/ending_scene` `func_80100D84` | `Stg_reset_linked_records` | func | adopted m7-remb3 r1 (MATCHING, fixture removed); see the m7-remb3 adoption row below. At frame zero requests entry 5, resets f24 and clears mask 0x02 in three linked records. |

### m7-retry16e r2

| `st1e 0x80100D84` | `Stg_reset_linked_records` (was `func_80100D84`) | func | behaviour (m7-remb3 r1, MATCHING): At f10 == 0, requests entry 5, clears mask 0x02 in three linked records and resets the f24 record pose, scale and action. Adopts the existing proposed name; linked actor roles remain unidentified. |

### m7-stgfn1 r1: stage FUNCTIONAL functions named

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1e 0x80102FD8` | `Stg_scroll_sprite_list` (was `func_80102FD8`) | func (FUNCTIONAL) | m7-stgfn1 r1: behaviour: the earlier proposal (its `docs/naming.md` row or its comment) applied. |

### m7-stgpair7 r1: proposals for stage families of 2 or 3 copies (ruling 21: no code change)

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1e 0x80103760` (was `func_80103760`) | `Stg_texture_spawn_set` | func | Applied by m7-stgapply26 r1 (ruling 23; all three copies; the m7-stgpair7 r1 proposal, its review P3 #2 fixed on BASE by m7-stgpair8/9 r1; the copies are one family under the relocation mask, not identical bytes). Proposal text: m7-stgpair7 r1: as the st02 row (identical 248 B asm). Supersedes the st1e proposal `Stg_spawn_node_animators` (m7-solsw91, the `st1e 0x80103760` row above): one byte-identical body takes one name, and the earlier st02 proposal and the st02 copy's own comment (`src/ovl/st02/flight_motion.c`) already say texture spawn set; the family decision also supersedes the st1e copy's own comment, which proposes `Stg_spawn_node_animators` (`src/ovl/st1e/sprite_scroll_textures.c`); m7-stgpair8 r1, stgpair7 review P3 #2; attribution corrected m7-stgpair9 r1, stgpair8 review P3 #1. |

### m7-stgpair10 r1: proposals for stage families of 2 or 3 copies (ruling 21: no code change)

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1e 0x80102DE0` (was `func_80102DE0`) | `Stg_track_actor_frame_update` | func | Applied by m7-stgapply26 r1 (ruling 23; the m7-stgpair10 r1 proposal; the st1e copy's local is `u32` since 230fd4e90a, so the range is formlint-clean at this BASE; the local `kind` (f09, the phase) is `phase`). Proposal text: m7-stgpair10 r1: same family as the st1b row (108 B; see the section note on the relocation mask). Its tables: `D_80103DC4[0]` (slot 6 of `D_80103F3C`, scratchpad +0x5C); callees `func_80102A88` (init) and `func_80102D70` (step). Reverted to a proposal by m7-stgapply22fix r1 (review m7-stgapply22-r1 #1): m7-stgapply22 r1 renamed the pair while the st1e copy's range was not lint-clean at its BASE `79bb74938b` (formlint PLAIN MATCHES: the `u8` local `kind` has a plain `u32` form that also matches, as the st1b copy's); the byte-identical `u32` fix 230fd4e90a stays, so a later round may reapply the pair from a lint-clean BASE. |
| `st1e:func_80101B84` | `Stg_actor_move_forward_fast` | func | named by m7-stgapply8 r1 (all 2 copies; the proposal of m7-stgpair10 r1, source below; ruling 23; m7-stgapply3 r1 applied and reverted it before). m7-stgpair10 r1: same family as the st15 row (40 B; see the section note on the relocation mask). Its table: `D_80104A24[2]` (dispatcher `func_80101C0C`). |
| `st1e 0x80101BF4` (was `func_80101BF4`) | `Stg_scene_actor_slide_neg_z` | func | Applied by m7-stgapply22 r1 (ruling 23; the m7-stgpair10 r1 proposal). Proposal text: m7-stgpair10 r1: same family as the st02 row (24 B; see the section note on the relocation mask). Its table: `D_80104A24[4]`, indexed by f09 in `func_80101C0C` (fix copied to pos only when f0D is 0). |

### m7-stgnamesw1 r1: st00-st0f single-copy proposals from the Opus naming swarm (opusswarm1, proposals only)

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1e:func_8010028C` | `Stg_clear_entry_word` | func | Applied in m7-stgapply74fix r1; NEW-BETTER family wording where an older actor-specific proposal differed. Behaviour: Clears the shared entry word D_800989FC after entry setup. Earlier proposal evidence retained: m7-stgnamesw1 r1 (family of the st07 / st0e rows above, found by the check; 16 B): the same one-store body `D_800989FC` = 0, the shared entry word; one name for all ten copies. |

### m7-stgapply30 r1: 4+-copy stage families, proposed and applied (ruling 23, live claims only)

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1e 0x8010227C`, `st1e 0x80102A88` | `Stg_init_vertex_schedules_a`, `Stg_init_vertex_schedules_b` | func | m7-stgapply30 r1 (proposed and applied; the st1e copies of the row above, same body): `_a` sets the cursors `D_801098F8` / `D_801098FC` (handler `func_80102708`), `_b` the cursors `D_80109910` / `D_80109914` (handler `Stg_track_actor_frame_update`); the suffix follows the address order. |

## m7-stgapply74fix r1: group 112

| Symbol | Name | Kind | Source |
|---|---|---|---|
| `st1e:func_80101C74` | `Stg_init_and_run_object` | func | behaviour: Object-loop handler: calls its initializer when f08 is zero, then calls its per-frame step on the same record. Per-copy source comment identifies its own tables/callees; suffixes follow address order within the overlay. |

## m7-stgfam5plus5 r1: st1e individually evidenced wrappers

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1e 0x80101EA4` | `St1e_defer_record_3C0_free_1EA4` (was `func_80101EA4`) | func | Applied by m7-stgfam5plus5 r1. New individual census name: sole direct callee `func_80031824`; releases its record to that pool, no constant arguments. Address suffix distinguishes this unit's wrappers. Callee semantics in `src/main/pool_bearing.c`. |

### m7-namepass2 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1e 0x80101B54` | `Ending_step_actor_movement_mode_00_idle` (was `func_80101B54`) | func | Behaviour: The linked actor movement mode table selects this empty callback at D_80104A24 word 0 (zero-based word offsets). |

### m7-namepass10 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1e 0x80103DC8` | `Ending_pool_20_handler_rows` (was `D_80103DC8`) | data | `Stg_install_object_tables`, `src/ovl/st1e/ending_scene.c:46`, installs the pool dispatch table in scratchpad slot 0x58; main indexes it in src/main/game_states.c:1091. |
| `st1e 0x80103F3C` | `Ending_pool_40_handler_rows` (was `D_80103F3C`) | data | `Stg_install_object_tables`, `src/ovl/st1e/ending_scene.c:47`, installs the pool dispatch table in scratchpad slot 0x5C; main indexes it in src/main/game_states.c:1105. |
| `st1e 0x80103F58` | `Ending_pool_60_handlers` (was `D_80103F58`) | data | `Stg_install_object_tables`, `src/ovl/st1e/ending_scene.c:48`, installs the pool dispatch table in scratchpad slot 0x60; main indexes it in src/main/game_states.c:1140. |
| `st1e 0x8010403C` | `Ending_stage_effect_kind_handlers` (was `D_8010403C`) | data | `Stg_install_object_tables`, `src/ovl/st1e/ending_scene.c:49`, installs the pool dispatch table in scratchpad slot 0x64; main indexes it in src/main/game_states.c:1162. |
| `st1e 0x801040C8` | `Ending_pool_C0_handlers` (was `D_801040C8`) | data | `Stg_install_object_tables`, `src/ovl/st1e/ending_scene.c:50`, installs the pool dispatch table in scratchpad slot 0x68; main indexes it in src/main/game_states.c:1193. |
| `st1e 0x801040E4` | `Ending_pool_E0_handlers` (was `D_801040E4`) | data | `Stg_install_object_tables`, `src/ovl/st1e/ending_scene.c:51`, installs the pool dispatch table in scratchpad slot 0x6C; main indexes it in src/main/game_states.c:1207. |
| `st1e 0x80104190` | `Ending_entry_backdrop_layers` (was `D_80104190`) | data | `Stg_entry_setup`, `src/ovl/st1e/ending_scene.c:77`, passes the current entry’s layer list to Backdrop_load_layers. |
| `st1e 0x80104238` | `Ending_entry_spawn_lists` (was `D_80104238`) | data | `Stg_entry_setup`, `src/ovl/st1e/ending_scene.c:95`, passes the selected spawn list to func_8002EA50 (src/main/model_tables.c:947). |
| `st1e 0x801043B8` | `Ending_entry_environment_block_indices` (was `D_801043B8`) | data | `Stg_entry_setup`, `src/ovl/st1e/ending_scene.c:97`, selects an eight-byte environment block and a forty-byte entry record for Scene_apply_environment. |
| `st1e 0x80104288` | `Ending_entry_environment_records` (was `D_80104288`) | data | `Stg_entry_setup`, `src/ovl/st1e/ending_scene.c:97`, selects an eight-byte environment block and a forty-byte entry record for Scene_apply_environment. |
| `st1e 0x80104A38` | `Ending_model_actor_mode_handlers` (was `D_80104A38`) | data | `Ending_refresh_model_and_step_actor`, `src/ovl/st1e/ending_scene.c:1190`, calls the indexed handler; linked slots [0] Ending_start_actor_anim_02_at_3B, [1] Stg_start_animation_1_a. |
| `st1e 0x80104A4C` | `Ending_actor_pose_handlers` (was `D_80104A4C`) | data | `Ending_step_actor_pose`, `src/ovl/st1e/ending_scene.c:1204`, calls the indexed handler; linked slots [0] Ending_init_entry_mode_actor, [1] Ending_refresh_model_and_step_actor. |
| `st1e 0x80104E1C` | `Ending_scheduled_animation_handlers` (was `D_80104E1C`) | data | `Stg_step_scheduled_animation`, `src/ovl/st1e/ending_scene.c:1474`, calls the indexed handler; linked slots [0] Ending_step_actor_anim_10, [1] Ending_step_actor_anim_11. |
| `st1e 0x801052D4` | `Ending_chain_animation_handlers` (was `D_801052D4`) | data | `Stg_step_scheduled_animation_b`, `src/ovl/st1e/sprite_scroll_textures.c:180`, calls the indexed handler; linked slots [0] Ending_chain_actor_anim_01, [1] Stg_start_animation_1_b. |
| `st1e 0x801052EC` | `Ending_shadow_positions` (was `D_801052EC`) | data | `Ending_init_shadow_position`, `src/ovl/st1e/sprite_scroll_textures.c:215`, copies the XYZ triple selected by f03 into the fixed shadow position. |
| `st1e 0x801058DC` | `St1e_sprite_scroll_handlers` (was `D_801058DC`) | data | `St1e_dispatch_sprite_scroll`, `src/ovl/st1e/sprite_scroll_textures.c:254`, calls the indexed handler; linked slots [0] Stg_init_sprite_scroll, [1] Stg_scroll_sprite_list. |
| `st1e 0x80105BB0` | `Ending_anim_handlers` (was `D_80105BB0`) | data | `Stg_anim_run`, `src/ovl/st1e/sprite_scroll_textures.c:451`, calls the indexed handler; linked slots [0] Stg_anim_start, [1] Stg_anim_update. |
| `st1e 0x80105AA0` | `Ending_anim_scripts` (was `D_80105AA0`) | data | `Stg_anim_start`, `src/ovl/st1e/sprite_scroll_textures.c:465`, selects anim scripts by script ID (same record indexing as st02). |
| `st1e 0x80105B0C` | `Ending_anim_palette_bases` (was `D_80105B0C`) | data | `Stg_anim_palette_step`, `src/ovl/st1e/sprite_scroll_textures.c:505`, selects anim palette bases by script ID (same record indexing as st02). |
| `st1e 0x80105B10` | `Ending_anim_palette_fades` (was `D_80105B10`) | data | `Stg_anim_palette_step`, `src/ovl/st1e/sprite_scroll_textures.c:506`, selects anim palette fades by script ID (same record indexing as st02). |
| `st1e 0x80105B0E` | `Ending_anim_palette_counts` (was `D_80105B0E`) | data | `Stg_anim_palette_step`, `src/ovl/st1e/sprite_scroll_textures.c:507`, selects anim palette counts by script ID (same record indexing as st02). |
| `st1e 0x80105C34` | `Ending_texture_kind_handlers` (was `D_80105C34`) | data | `Stg_texture_update`, `src/ovl/st1e/sprite_scroll_textures.c:768`, calls the indexed handler; linked slots [0] Stg_texture_cycle_pair4, [1] Stg_texture_sequence_pair4. |
| `st1e 0x80103D98` | `Ending_pool_20_kind_09_subhandlers` (was `D_80103D98`) | data | `Stg_install_object_tables`, `src/ovl/st1e/ending_scene.c:46`, installs the pool 20 table; row at kind 09, subkind 0, points to Ending_step_kind_09_effect; Actor_step_pool_20 performs both lookups. |
| `st1e 0x80103D9C` | `Ending_pool_20_kind_0A_subhandlers` (was `D_80103D9C`) | data | `Stg_install_object_tables`, `src/ovl/st1e/ending_scene.c:46`, installs the pool 20 table; row at kind 0A, subkind 0, points to Stg_init_and_run_object; Actor_step_pool_20 performs both lookups. |
| `st1e 0x80103DA0` | `Ending_pool_20_kind_13_subhandlers` (was `D_80103DA0`) | data | `Stg_install_object_tables`, `src/ovl/st1e/ending_scene.c:46`, installs the pool 20 table; row at kind 13, subkind 0, points to Ending_step_kind_13_effect; Actor_step_pool_20 performs both lookups. |
| `st1e 0x80103DA4` | `Ending_pool_20_kind_17_subhandlers` (was `D_80103DA4`) | data | `Stg_install_object_tables`, `src/ovl/st1e/ending_scene.c:46`, installs the pool 20 table; row at kind 17, subkind 0, points to Ending_step_kind_17_effect; Actor_step_pool_20 performs both lookups. |
| `st1e 0x80103DA8` | `Ending_pool_20_kind_26_subhandlers` (was `D_80103DA8`) | data | `Stg_install_object_tables`, `src/ovl/st1e/ending_scene.c:46`, installs the pool 20 table; row at kind 26, subkind 0, points to Ending_step_kind_26_effect; Actor_step_pool_20 performs both lookups. |
| `st1e 0x80103DAC` | `Ending_pool_20_kind_27_subhandlers` (was `D_80103DAC`) | data | `Stg_install_object_tables`, `src/ovl/st1e/ending_scene.c:46`, installs the pool 20 table; row at kind 27, subkind 0, points to Ending_step_actor_pose; Actor_step_pool_20 performs both lookups. |
| `st1e 0x80103DB0` | `Ending_pool_20_kind_2D_subhandlers` (was `D_80103DB0`) | data | `Stg_install_object_tables`, `src/ovl/st1e/ending_scene.c:46`, installs the pool 20 table; row at kind 2D, subkind 0, points to Ending_step_kind_2D_effect; Actor_step_pool_20 performs both lookups. |
| `st1e 0x80103DB4` | `Ending_pool_20_kind_34_subhandlers` (was `D_80103DB4`) | data | `Stg_install_object_tables`, `src/ovl/st1e/ending_scene.c:46`, installs the pool 20 table; row at kind 34, subkind 0, points to Ending_step_kind_34_effect; Actor_step_pool_20 performs both lookups. |
| `st1e 0x80103DB8` | `Ending_pool_20_kind_38_subhandlers` (was `D_80103DB8`) | data | `Stg_install_object_tables`, `src/ovl/st1e/ending_scene.c:46`, installs the pool 20 table; row at kind 38, subkind 0, points to Ending_step_kind_38_effect; Actor_step_pool_20 performs both lookups. |
| `st1e 0x80103DBC` | `Ending_pool_20_kind_5C_subhandlers` (was `D_80103DBC`) | data | `Stg_install_object_tables`, `src/ovl/st1e/ending_scene.c:46`, installs the pool 20 table; row at kind 5C, subkind 0, points to Ending_step_kind_5C_effect; Actor_step_pool_20 performs both lookups. |
| `st1e 0x80103DC0` | `Ending_pool_40_kind_05_subhandlers` (was `D_80103DC0`) | data | `Stg_install_object_tables`, `src/ovl/st1e/ending_scene.c:47`, installs the pool 40 table; row at kind 05, subkind 0, points to St1e_step_vertex_schedule_actor; Actor_step_pool_40 performs both lookups. |
| `st1e 0x80103DC4` | `Ending_pool_40_kind_06_subhandlers` (was `D_80103DC4`) | data | `Stg_install_object_tables`, `src/ovl/st1e/ending_scene.c:47`, installs the pool 40 table; row at kind 06, subkind 0, points to Stg_track_actor_frame_update; Actor_step_pool_40 performs both lookups. |
| `st1e 0x8010496C` | `Ending_scene_script` (was `D_8010496C`) | data | `Stg_start_scene_script`, `src/ovl/st1e/ending_scene.c:742`, passes the first record to Scene_start_script. |
| `st1e 0x8010444C` | `Ending_scene_script_stop_word` (was `D_8010444C`) | data | `Stg_start_scene_script`, `src/ovl/st1e/ending_scene.c:742`, passes the stop word to Scene_start_script. |
| `st1e 0x8010487C` | `Ending_scene_spawn_records` (was `D_8010487C`) | data | `Stg_start_scene_script`, `src/ovl/st1e/ending_scene.c:743`, passes successive twenty-byte entries to Scene_spawn_record. |
| `st1e 0x801098F8` | `Ending_slot5_pair_10_cue_cursor` (was `D_801098F8`) | data | `Stg_trigger_slot5_vertex_scripts`, `src/ovl/st1e/ending_scene.c:1307`, advances to the next six-byte cue after both scene keys match. |
| `st1e 0x80104CA8` | `Ending_slot5_pair_12_scripts` (was `D_80104CA8`) | data | `Stg_trigger_slot5_vertex_scripts`, `src/ovl/st1e/ending_scene.c:1311`, the cue index selects the vertex script installed into the matching pair cursor. |
| `st1e 0x801098FC` | `Ending_slot5_pair_12_cue_cursor` (was `D_801098FC`) | data | `Stg_trigger_slot5_vertex_scripts`, `src/ovl/st1e/ending_scene.c:1313`, advances to the next six-byte cue after both scene keys match. |
| `st1e 0x80104CFC` | `Ending_slot5_pair_10_cues` (was `D_80104CFC`) | data | `Stg_init_vertex_schedules_a`, `src/ovl/st1e/ending_scene.c:1331`, initializes the cue cursor for this vertex pair. |
| `st1e 0x80104D8C` | `Ending_slot5_pair_12_cues` (was `D_80104D8C`) | data | `Stg_init_vertex_schedules_a`, `src/ovl/st1e/ending_scene.c:1332`, initializes the cue cursor for this vertex pair. |
| `st1e 0x80105098` | `Ending_slot6_pair_10_scripts` (was `D_80105098`) | data | `Stg_trigger_slot6_vertex_scripts`, `src/ovl/st1e/ending_scene.c:1567`, the cue index selects the vertex script installed into the matching pair cursor. |
| `st1e 0x80109910` | `Ending_slot6_pair_10_cue_cursor` (was `D_80109910`) | data | `Stg_trigger_slot6_vertex_scripts`, `src/ovl/st1e/ending_scene.c:1569`, advances to the next six-byte cue after both scene keys match. |
| `st1e 0x801050EC` | `Ending_slot6_pair_12_scripts` (was `D_801050EC`) | data | `Stg_trigger_slot6_vertex_scripts`, `src/ovl/st1e/ending_scene.c:1573`, the cue index selects the vertex script installed into the matching pair cursor. |
| `st1e 0x80109914` | `Ending_slot6_pair_12_cue_cursor` (was `D_80109914`) | data | `Stg_trigger_slot6_vertex_scripts`, `src/ovl/st1e/ending_scene.c:1575`, advances to the next six-byte cue after both scene keys match. |
| `st1e 0x80105164` | `Ending_slot6_pair_10_cues` (was `D_80105164`) | data | `Stg_init_vertex_schedules_b`, `src/ovl/st1e/ending_scene.c:1593`, initializes the cue cursor for this vertex pair. |
| `st1e 0x801051E8` | `Ending_slot6_pair_12_cues` (was `D_801051E8`) | data | `Stg_init_vertex_schedules_b`, `src/ovl/st1e/ending_scene.c:1594`, initializes the cue cursor for this vertex pair. |
| `st1e 0x80105BB8` | `Ending_texture_node_keys` (was `D_80105BB8`) | data | `Stg_texture_spawn_set`, `src/ovl/st1e/sprite_scroll_textures.c:582`, resolves a HED node for each spawned texture animator; opening flight uses the first five keys. |
| `st1e 0x80105BE1` | `Ending_texture_pair4_durations` (was `D_80105BE1`) | data | `Stg_texture_sequence_pair4`, `src/ovl/st1e/sprite_scroll_textures.c:632`, compares elapsed ticks against the selected frame duration. |
| `st1e 0x80105BE0` | `Ending_texture_frame_cells` (was `D_80105BE0`) | data | `Stg_texture_sequence_pair4`, `src/ovl/st1e/sprite_scroll_textures.c:639`, uses the selected frame cell to compute the texture coordinate offset. |
| `st1e 0x80105BFD` | `Ending_texture_pair5_durations` (was `D_80105BFD`) | data | `Stg_texture_sequence_pair5`, `src/ovl/st1e/sprite_scroll_textures.c:661`, compares elapsed ticks against the selected frame duration. |
| `st1e 0x80105C09` | `Ending_texture_pair6_durations` (was `D_80105C09`) | data | `Stg_texture_sequence_pair6`, `src/ovl/st1e/sprite_scroll_textures.c:691`, compares elapsed ticks against the selected frame duration. |
| `st1e 0x80105C1D` | `Ending_texture_pair7_durations` (was `D_80105C1D`) | data | `Stg_texture_sequence_pair7`, `src/ovl/st1e/sprite_scroll_textures.c:721`, compares elapsed ticks against the selected frame duration. |
| `st1e 0x80105C1C` | `Ending_texture_pair7_cells` (was `D_80105C1C`) | data | `Stg_texture_sequence_pair7`, `src/ovl/st1e/sprite_scroll_textures.c:728`, computes the column and row of the selected cell on the six-column sheet. |

#### Proposals held in m7-namepass10 r1

| Address | Proposed data name | Reader and reason held |
|---|---|---|
| D_801043A0 | Ending_environment_blocks | Stg_entry_setup at src/ovl/st1e/ending_scene.c:97. same address spelling in st1c (cross-overlay proposal). |
| D_8010440C | Ending_area_handler_rows | Stg_area_row_handler_run at src/ovl/st1e/ending_scene.c:117. same address spelling in st1c (cross-overlay proposal). |
| D_80104A24 | Ending_actor_movement_modes | Stg_actor_run_step_and_animate at src/ovl/st1e/ending_scene.c:1116. same address spelling in st0f (cross-overlay proposal). |
| D_801098E8 | Ending_slot5_pair_10_script_cursor | Stg_step_slot5_vertex_scripts at src/ovl/st1e/ending_scene.c:1241. unscoped consumer config/lint_baseline/extentlint.ovl.st1e.yaml. |
| D_801098EC | Ending_slot5_pair_10_elapsed_ticks | Stg_step_slot5_vertex_scripts at src/ovl/st1e/ending_scene.c:1249. unscoped consumer config/lint_baseline/extentlint.ovl.st1e.yaml. |
| D_801098F0 | Ending_slot5_pair_12_script_cursor | Stg_step_slot5_vertex_scripts at src/ovl/st1e/ending_scene.c:1259. unscoped consumer config/lint_baseline/extentlint.ovl.st1e.yaml. |
| D_801098F4 | Ending_slot5_pair_12_elapsed_ticks | Stg_step_slot5_vertex_scripts at src/ovl/st1e/ending_scene.c:1267. unscoped consumer config/lint_baseline/extentlint.ovl.st1e.yaml. |
| D_80104C54 | Ending_slot5_pair_10_scripts | Stg_trigger_slot5_vertex_scripts at src/ovl/st1e/ending_scene.c:1305. same address spelling in st0f (cross-overlay proposal). |
| D_80109900 | Ending_slot6_pair_10_script_cursor | Stg_step_slot6_vertex_scripts at src/ovl/st1e/ending_scene.c:1520. unscoped consumer config/lint_baseline/extentlint.ovl.st1e.yaml. |
| D_80109904 | Ending_slot6_pair_10_elapsed_ticks | Stg_step_slot6_vertex_scripts at src/ovl/st1e/ending_scene.c:1528. same address spelling in st11 (cross-overlay proposal). |
| D_80109908 | Ending_slot6_pair_12_script_cursor | Stg_step_slot6_vertex_scripts at src/ovl/st1e/ending_scene.c:1538. unscoped consumer config/lint_baseline/extentlint.ovl.st1e.yaml. |
| D_8010990C | Ending_slot6_pair_12_elapsed_ticks | Stg_step_slot6_vertex_scripts at src/ovl/st1e/ending_scene.c:1546. unscoped consumer config/lint_baseline/extentlint.ovl.st1e.yaml. |

### m7-namepass15 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1e 0x80105C34` | `St1e_texture_handlers` (was `Ending_texture_kind_handlers`) | data | Family copy (m7-namepass15 r1): one stem per stage-shared role; kept stem `texture_handlers` from `St17_texture_handlers` (docs/naming/st17.md:584); stem choice: namepass11 st00..st05; evidence: slots. Old row: docs/naming/st1e.md:177. |
| `st1e 0x80105BB8` | `St1e_texture_node_keys` (was `Ending_texture_node_keys`) | data | Family copy (m7-namepass15 r1) of `texture_node_keys`: one stem per stage-shared role; stem source `Ending_texture_node_keys` (docs/naming/st1e.md:204 at BASE); stem choice: one stem; evidence: same role-specific reader `Stg_texture_spawn_set`, identical bytes; overlay data names carry `St<NN>_` (docs/naming.md, line 37). Old row: docs/naming/st1e.md:204. |
| `st1e 0x80105BE0` | `St1e_texture_frame_cells` (was `Ending_texture_frame_cells`) | data | Family copy (m7-namepass15 r1) of `texture_frame_cells`: one stem per stage-shared role; stem source `Ending_texture_frame_cells` (docs/naming/st1e.md:206 at BASE); stem choice: one stem; evidence: same role-specific reader `Stg_texture_sequence_pair4` and the other `Stg_texture_sequence_pair*` readers, identical bytes; overlay data names carry `St<NN>_` (docs/naming.md, line 37). Old row: docs/naming/st1e.md:206. |
| `st1e 0x80105C1C` | `St1e_texture_pair7_cells` (was `Ending_texture_pair7_cells`) | data | Family copy (m7-namepass15 r1) of `texture_pair7_cells`: one stem per stage-shared role; stem source `Ending_texture_pair7_cells` (docs/naming/st1e.md:210 at BASE); stem choice: one stem; evidence: same role-specific reader `Stg_texture_sequence_pair7`, identical bytes; overlay data names carry `St<NN>_` (docs/naming.md, line 37). Old row: docs/naming/st1e.md:210. |
| `st1e 0x80105B10` | `St1e_anim_palette_fades` (was `Ending_anim_palette_fades`) | data | Family copy (m7-namepass15 r1): one stem per stage-shared role; kept stem `anim_palette_fades` from `St15_anim_palette_fades` (docs/naming/st15.md:166); stem choice: ; evidence: same reader `Stg_anim_palette_step`, identical bytes. Old row: docs/naming/st1e.md:175. |
| `st1e 0x80105AA0` | `St1e_anim_scripts` (was `Ending_anim_scripts`) | data | Family copy (m7-namepass15 r1): one stem per stage-shared role; kept stem `anim_scripts` from `St14_anim_scripts` (docs/naming/st14.md:470); stem choice: namepass11 st00..st05; evidence: same role-specific reader `Stg_anim_start`; contents differ per unit. Old row: docs/naming/st1e.md:173. |
| `st1e 0x80105BB0` | `St1e_anim_handlers` (was `Ending_anim_handlers`) | data | Family copy (m7-namepass15 r1): one stem per stage-shared role; kept stem `anim_handlers` from `St00_anim_handlers` (docs/naming/st00.md:982); stem choice: namepass11 st00..st05; evidence: slots. Old row: docs/naming/st1e.md:172. |
| `st1e 0x8010440C` | `St1e_area_handler_rows` (was `D_8010440C`) | data | Family copy (m7-namepass15 r1): one stem per stage-shared role; kept stem `area_handler_rows` from `St14_area_handler_rows` (docs/naming/st14.md:469); stem choice: one stem; evidence: same role-specific reader `Stg_area_row_handler_run`; contents differ per unit. Old row: none (was an address name). |
| `st1e 0x80105B0C` | `St1e_anim_palette_bases` (was `Ending_anim_palette_bases`) | data | Family copy (m7-namepass15 r1) of `anim_palette_bases`: one stem per stage-shared role; stem source `Stg_anim_palette_bases` (docs/naming/st02.md:33 at BASE); stem choice: ; evidence: same reader `Stg_anim_palette_step`, identical bytes; overlay data names carry `St<NN>_` (docs/naming.md, line 37). Old row: docs/naming/st1e.md:174. |
| `st1e 0x80105330` | `St1e_scroll_sprite_data` (was `Stg_scroll_sprite_data`) | data | Unit prefix (m7-namepass15 r1): overlay data names carry `St<NN>_` (docs/naming.md, line 37); the role is unchanged. Old row: docs/naming/st1e.md:74. |

### m7-namepass21 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1e 0x8010426C` | `St1e_entry_scratchpad50_words` (was `D_8010426C`) | data | behaviour: `Stg_entry_setup` (`src/ovl/st1e/ending_scene.c:69`). Entry-indexed word copied to scratchpad 0x50; no stronger interpretation claimed. Existing pointer forms are retained. |

### m7-namepass24 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1e 0x80104A24` | `St1e_actor_movement_handlers` (was `D_80104A24`) | data | Dispatch: `Stg_actor_run_step_and_animate` (`src/ovl/st1e/ending_scene.c:1116`) calls a slot of it through `PS1_FN`. Slots: [0] Ending_step_actor_movement_mode_00_idle, [1] Ending_move_actor_forward_slow, [2] Stg_actor_move_forward_fast, [3] Ending_turn_and_move_actor, [4] Stg_scene_actor_slide_neg_z. |

### m7-namepass32 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1e 0x801043A0` | `St1e_environment_blocks` (was `D_801043A0`) | data | Family copy of stem `environment_blocks` (m7-namepass20 r1, e.g. `St15_environment_blocks`): the same statement passes `&table[index * 8]` as Scene_apply_environment's first argument; reader `Stg_entry_setup` (`src/ovl/st1e/ending_scene.c:97`); identifier-only. |
| `st1e 0x80104C54` | `Ending_slot5_pair_10_scripts` (was `D_80104C54`) | data | Family copy (st1b `Flutter_slot5_pair_10_scripts`, st18 `St18_vertex5_scripts_10`; st1e's own `Ending_slot5_pair_12_scripts` is its twin): entry [f4 of the fired cue] goes into `Ending_slot5_pair_10_script_cursor`; reader `Stg_trigger_slot5_vertex_scripts` (`src/ovl/st1e/ending_scene.c:1305`); identifier-only. |
| `st1e 0x801098E8` | `Ending_slot5_pair_10_script_cursor` (was `D_801098E8`) | data | Family copy (st1b `Flutter_slot5_pair_10_script_cursor`, st18 `St18_vertex5_script_10`): cursor into four-byte script entries (duration halfword at +2) that the step function advances or jumps; Stg_apply_slot5_vertex_pair_10 shows its byte; reader `Stg_step_slot5_vertex_scripts` (`src/ovl/st1e/ending_scene.c:1241`); identifier-only. |
| `st1e 0x801098EC` | `Ending_slot5_pair_10_elapsed_ticks` (was `D_801098EC`) | data | Family copy (st1b `Flutter_slot5_pair_10_elapsed_ticks`, st18 `St18_vertex5_script_10_ticks`): tick counter compared with the entry's duration, cleared when the pair is applied; reader `Stg_step_slot5_vertex_scripts` (`src/ovl/st1e/ending_scene.c:1249`); identifier-only. |
| `st1e 0x801098F0` | `Ending_slot5_pair_12_script_cursor` (was `D_801098F0`) | data | Family copy (st1b `Flutter_slot5_pair_12_script_cursor`, st18 `St18_vertex5_script_12`): the second cursor of the slot-5 pair; reader `Stg_step_slot5_vertex_scripts` (`src/ovl/st1e/ending_scene.c:1259`); identifier-only. |
| `st1e 0x801098F4` | `Ending_slot5_pair_12_elapsed_ticks` (was `D_801098F4`) | data | Family copy (st1b `Flutter_slot5_pair_12_elapsed_ticks`, st18 `St18_vertex5_script_12_ticks`): the second cursor's tick counter; reader `Stg_step_slot5_vertex_scripts` (`src/ovl/st1e/ending_scene.c:1267`); identifier-only. |
| `st1e 0x80109900` | `Ending_slot6_pair_10_script_cursor` (was `D_80109900`) | data | Family copy (st1b `Flutter_slot6_pair_10_script_cursor`, st18 `St18_vertex6_script_10`): the slot-6 pair's first cursor; reader `Stg_step_slot6_vertex_scripts` (`src/ovl/st1e/ending_scene.c:1520`); identifier-only. |
| `st1e 0x80109904` | `Ending_slot6_pair_10_elapsed_ticks` (was `D_80109904`) | data | Family copy (st18 `St18_vertex6_script_10_ticks`; st1b `Flutter_slot6_pair_10_elapsed_ticks`, this task): the slot-6 first cursor's tick counter; reader `Stg_step_slot6_vertex_scripts` (`src/ovl/st1e/ending_scene.c:1528`); identifier-only. |
| `st1e 0x80109908` | `Ending_slot6_pair_12_script_cursor` (was `D_80109908`) | data | Family copy (st18 `St18_vertex6_script_12`; st1b `Flutter_slot6_pair_12_script_cursor`, this task): the slot-6 second cursor; reader `Stg_step_slot6_vertex_scripts` (`src/ovl/st1e/ending_scene.c:1538`); identifier-only. |
| `st1e 0x8010990C` | `Ending_slot6_pair_12_elapsed_ticks` (was `D_8010990C`) | data | Family copy (st1b `Flutter_slot6_pair_12_elapsed_ticks`, st18 `St18_vertex6_script_12_ticks`): the slot-6 second cursor's tick counter; reader `Stg_step_slot6_vertex_scripts` (`src/ovl/st1e/ending_scene.c:1546`); identifier-only. |

## m7-subrec113 r1: sub-record typing in `text.c` (first pass)

No new type; the converted sites use fields of shared types (`TitleCtl` f38/f3C/f44/f48/f4C/f50 for the ending cues'
scene-controller address words, `StgRec` f00/f02/f06/f0F for the kind-6 effect `Stg_start_scene_script` takes from
`Pool_take_classC0_object`). PS1-layout tags 39 -> 24 (two of the 15 removed were comment-only tags on already typed `f1C` stores).
Opcodes from the built st1e `text.c` object (MJS 261209-122309-70452b, at `97ef0b4547`).

Kept raw: the vertex-script entry duration in `Stg_step_slot5_vertex_scripts` / `Stg_step_slot6_vertex_scripts`
(`PS1_P_LOW(s16, cursor)[1]`, `lh` at +2, 8 tags). A file-local 4-byte entry type was tried (`342599ad72`) and reverted
(`81506acebe`): its accesses go through `PS1_P_LOW` on a global cursor word, which `tools/subreclint.py` cannot map to a load,
so neither field had two provable readers ([M33]; MJS 261209-124111-9880be, 2 findings).

### m7-frenb1 r1 (row P1)

| Address | Name | Kind | Source |
|---|---|---|---|
| `TitleCtl.obj` | `slots[0]` (was `obj`) | field | `.team/m7-renameplan2-r1-report.md` row P1; sites: `include/ovl/titlectl.h`, `src/ovl/st1e/ending_scene.c` |
| `TitleCtl.f28` | `slots[1]` (was `f28`) | field | `.team/m7-renameplan2-r1-report.md` row P1; sites: `include/ovl/titlectl.h`, `src/ovl/st1e/ending_scene.c` |
| `TitleCtl.f2C` | `slots[2]` (was `f2C`) | field | `.team/m7-renameplan2-r1-report.md` row P1; sites: `include/ovl/titlectl.h`, `src/ovl/st1e/ending_scene.c` |
| `TitleCtl.obj2` | `slots[3]` (was `obj2`) | field | `.team/m7-renameplan2-r1-report.md` row P1; sites: `include/ovl/titlectl.h`, `src/ovl/st1e/ending_scene.c` |
| `TitleCtl.f34` | `slots[4]` (was `f34`) | field | `.team/m7-renameplan2-r1-report.md` row P1; sites: `include/ovl/titlectl.h`, `src/ovl/st1e/ending_scene.c` |
| `TitleCtl.f38` | `slots[5]` (was `f38`) | field | `.team/m7-renameplan2-r1-report.md` row P1; sites: `include/ovl/titlectl.h`, `src/ovl/st1e/ending_scene.c` |
| `TitleCtl.f3C` | `slots[6]` (was `f3C`) | field | `.team/m7-renameplan2-r1-report.md` row P1; sites: `include/ovl/titlectl.h`, `src/ovl/st1e/ending_scene.c` |
| `TitleCtl.f40` | `slots[7]` (was `f40`) | field | `.team/m7-renameplan2-r1-report.md` row P1; sites: `include/ovl/titlectl.h`, `src/ovl/st1e/ending_scene.c` |
| `TitleCtl.f44` | `slots[8]` (was `f44`) | field | `.team/m7-renameplan2-r1-report.md` row P1; sites: `include/ovl/titlectl.h`, `src/ovl/st1e/ending_scene.c` |
| `TitleCtl.f48` | `slots[9]` (was `f48`) | field | `.team/m7-renameplan2-r1-report.md` row P1; sites: `include/ovl/titlectl.h`, `src/ovl/st1e/ending_scene.c` |
| `TitleCtl.f4C` | `slots[10]` (was `f4C`) | field | `.team/m7-renameplan2-r1-report.md` row P1; sites: `include/ovl/titlectl.h`, `src/ovl/st1e/ending_scene.c` |
| `TitleCtl.f50` | `slots[11]` (was `f50`) | field | `.team/m7-renameplan2-r1-report.md` row P1; sites: `include/ovl/titlectl.h`, `src/ovl/st1e/ending_scene.c` |
| `TitleCtl.cb` | `fA4` (was `cb`) | field | `.team/m7-renameplan2-r1-report.md` row P1; sites: `include/ovl/titlectl.h`, `src/ovl/st1e/ending_scene.c` |

### m7-frenb4 r1 (row hFX)

| Address | Name | Kind | Source |
|---|---|---|---|
| `StgFx.kind` | `flag` (was `kind`) | field | `.team/m7-renameplan2-r1-report.md` row hFX (hdr2:52–63); sites: `include/ovl/stgrec.h`, `src/ovl/st1e/ending_scene.c` |
| `StgFx.f2` | `kind` (was `f2`) | field | `.team/m7-renameplan2-r1-report.md` row hFX (hdr2:52–63); sites: `include/ovl/stgrec.h`, `src/ovl/st1e/ending_scene.c` |
| `StgFx.f06` | `mask` (was `f06`) | field | `.team/m7-renameplan2-r1-report.md` row hFX (hdr2:52–63); sites: `include/ovl/stgrec.h`, `src/ovl/st1e/ending_scene.c` |
| `StgFxNode.kind` | `flag` (was `kind`) | field | `.team/m7-renameplan2-r1-report.md` row hFX (hdr4:34–49); sites: `include/ovl/stgrec.h`, `src/ovl/st1e/sprite_scroll_textures.c` |
| `StgFxNode.f2` | `kind` (was `f2`) | field | `.team/m7-renameplan2-r1-report.md` row hFX (hdr4:34–49); sites: `include/ovl/stgrec.h`, `src/ovl/st1e/sprite_scroll_textures.c` |
| `StgFxNode.f06` | `mask` (was `f06`) | field | `.team/m7-renameplan2-r1-report.md` row hFX (hdr4:34–49); sites: `include/ovl/stgrec.h`, `src/ovl/st1e/sprite_scroll_textures.c` |
| `StgFxNode.f1C` | `hed_node` (was `f1C`) | field | `.team/m7-renameplan2-r1-report.md` row hFX (hdr4:34–49); sites: `include/ovl/stgrec.h`, `src/ovl/st1e/sprite_scroll_textures.c` |

### m7-frenb4 r1 (row R5)

| Address | Name | Kind | Source |
|---|---|---|---|
| `SceneEnt.f0` | `scene_key` (was `f0`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R5 (F194); sites: `src/ovl/st1e/ending_scene.c` |
| `SceneEnt.f2` | `scene_word_key` (was `f2`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R5 (F194); sites: `src/ovl/st1e/ending_scene.c` |
| `SceneEnt.f4` | `script_index` (was `f4`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R5 (F194); sites: `src/ovl/st1e/ending_scene.c` |

### m7-frenb4 r1 (row hSR)

| Address | Name | Kind | Source |
|---|---|---|---|
| `SceneRec.f00` | `active` (was `f00`) | field | `.team/m7-renameplan2-r1-report.md` row hSR (hdr4:282); sites: `include/scenerec.h`, `src/ovl/st1e/ending_scene.c`, `src/pc/functest/Hud_step.c` |
| `SceneRec.f08` | `first_selector` (was `f08`) | field | `.team/m7-renameplan2-r1-report.md` row hSR (hdr4:282); sites: `include/scenerec.h`, `src/ovl/st1e/ending_scene.c` |
| `SceneRec.f0C` | `countdown` (was `f0C`) | field | `.team/m7-renameplan2-r1-report.md` row hSR (hdr4:282); sites: `include/scenerec.h`, `src/ovl/st1e/ending_scene.c` |
| `SceneRec.f10` | `record_frames` (was `f10`) | field | `.team/m7-renameplan2-r1-report.md` row hSR (hdr4:282); sites: `include/scenerec.h`, `src/ovl/st1e/ending_scene.c` |
| `SceneRec.fA4` | `script_record` (was `fA4`) | field | `.team/m7-renameplan2-r1-report.md` row hSR (hdr2:97–115); sites: `include/scenerec.h`, `src/ovl/st1e/ending_scene.c` |
