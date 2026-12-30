# Names: st1b

Part of `docs/naming.md` (split by tools/namingsplit.py, m7-namesplit1): the name rows of st1b, each under the heading and table header it had there; the prose of a section is in `docs/naming/notes.md`. A new row goes under its task's heading (add the heading and the table header when the section is new). A link `naming-log.md#x` in a row names a section now in `docs/naming-log/<unit>.md`.

## Names

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1b 0x8010BE80` | `St1b_dispatch_five_tile_animation` (was `func_8010BE80`) | func | Applied by m7-stgfam5plus6 r1; [source proposal and behaviour](../naming-log/st1a.md#m7-stgfam5plus6-r1-dispatch). Table `D_80113E48` (80113E48): `Stg_five_tile_anim_init`, `Stg_five_tile_anim_step`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st1b 0x8010C1C0` | `St1b_dispatch_life_refill` (was `func_8010C1C0`) | func | Applied by m7-stgfam5plus6 r1; [source proposal and behaviour](../naming-log/st1a.md#m7-stgfam5plus6-r1-dispatch). Table `D_80113E50` (80113E50): `Stg_set_mode_1`, `Stg_life_refill_wait_flag`, `Stg_life_refill_run`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st1b 0x801065AC` | `St1b_step_scene_cue_actor` (was `func_801065AC`) | func | Applied by m7-stgfam5plus6 r1; [source proposal and behaviour](../naming-log/st1a.md#m7-stgfam5plus6-r1-actor-loops). At f08 zero calls `Flutter_init_actor_model_a`; every frame calls `Flutter_step_scene_actor_cue` and `func_8002C8CC(record,0x32,0x2AB,0)`. Name describes the complete actor loop, not a new model semantic. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st1b 0x80106DBC` | `St1b_step_animated_actor_model` (was `func_80106DBC`) | func | Applied by m7-stgfam5plus6 r1; [source proposal and behaviour](../naming-log/st1a.md#m7-stgfam5plus6-r1-actor-loops). At f08 zero calls `Flutter_init_actor_model_b`; every frame calls `Stg_actor_run_step_and_animate_c` and `func_8002C8CC(record,0x32,0x2AB,0)`. Name describes the complete actor loop, not a new model semantic. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st1b 0x80108D3C` | `St1b_step_vertex_cue_actor` (was `func_80108D3C`) | func | Applied by m7-stgfam5plus6 r1; [source proposal and behaviour](../naming-log/st1a.md#m7-stgfam5plus6-r1-actor-loops). At f08 zero calls `Flutter_init_actor_vertex_cues`; every frame calls `Stg_step_scheduled_animation` and `func_8002C8CC(record,0x32,0x2AB,0)`. Name describes the complete actor loop, not a new model semantic. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st1b 0x801051F4` | `Flutter_step_group_actor_vertical_drop` | func | Behaviour (m7-stgsingle5 r1). Linked handler `D_8010E6F8[1]`, called through the group dispatcher at 0x80105290. Updates f20 and f46, the fixed-point position and speed. |
| `st1b 0x80109748` | `Flutter_init_scene_animation_tracks` | func | Behaviour (m7-stgsingle5 r1). First-update call in `func_80109B84`; sets the `D_80113EBC` and `D_80113EC0` track bases used by `func_80109600`. |
| `st1b 0x80104EF4` | `Flutter_step_group_actor_animation` | func | Behaviour (m7-stgsingle5 r1). Linked callback at 0x8010C5A4 in `D_8010C584`. The callback dispatches through `D_8010E6EC[f08]` with the address of the saved height at f328. |
| `st1b:func_80101FBC` (proposed) | `Flutter_cue_02_step_scene_49_actors` | func | Behaviour (m7-stgsingle2 r1). `D_8010DF28` cue 2 changes actors' modes and starts the fade. The scene slot 5 pointer is loaded by casting across the declared `StgPos` halfwords at +0x38. |
| `st1b:func_8010208C` (proposed) | `Flutter_cue_03_step_scene_49_actors` | func | Behaviour (m7-stgsingle2 r1). `D_8010DF28` cue 3 releases earlier actors and starts new modes. It also reads the slot 5 pointer through a cast across the `StgPos` halfwords at +0x38. |
| `st1b:func_80101724` (proposed) | `Flutter_cue_01_step_scene_48_actor_2` | func | Behaviour (m7-stgsingle2 r1). `D_8010DD68` cue 1 advances and resets actor slot 2. Its `PS1_P_LOW` access to slot 5 still reads the address by casting across `StgPos` at +0x38. The low-RAM write is documented in `docs/playthrough/4-maingate-ending.md`. |
| `st1b 0x8010218C` | `Flutter_cue_05_advance_scene_49_actor_0` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010DF28` cue 5; increments the state of the actor linked at 0x24. |
| `st1b:func_801051F4` (proposed) | `Flutter_step_actor_rise` | func | Behaviour (m7-stgsingle2 r1). `D_8010E6F8[1]` updates Y and vertical velocity. Formlint matched widening the state local to s32 and removing a u8 cast. The naming pass keeps both forms. |
| `st1b 0x80106C2C` | `Flutter_step_actor_retreat` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010E794[5]` via `func_80106D54`; `func_8002FEA4` applies -0x40 along the actor's facing. |
| `st1b 0x801066F4` | `Flutter_init_facing_dialogue_actor` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010E788[0]`; computes heading delta via `func_80031BEC` for the interaction logic in `func_80106810`. |
| `st1b 0x80106604` | `Flutter_update_facing_dialogue_actor` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010C5C0[5]`; dispatches the setup, dialogue and release handlers in `D_8010E788`. |
| `st1b 0x801064E4` | `Flutter_step_scene_actor_cue` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010C5B8[0]` via `func_801065AC`; the 32-entry cycle in `D_8010E724` or the static bytes in `D_8010E764` fill fFC after dispatch through `D_8010E768`. |
| `st1b:func_801060F8` (applied in m7-stgapply9 r1) | `Flutter_step_linked_actor_anim_08` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010E71C[1]`; checks the f98 link while `func_8010617C` updates the actor. `D_8010E71C[1]` waits on the linked actor after starting animation 8. Formlint found two plain matching rewrites (widen the local to u32 and remove a byte cast); both are outside this naming pass. |
| `st1b 0x80109988` | `Flutter_step_actor_anim_7_to_8` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010EA40[5]`; its last movement waits for the actor linked at f98 to have f00 == 0x11. |
| `st1b:func_80109228` (proposed) | `Flutter_step_talk_actor_turn` | func | Behaviour (m7-stgsingle2 r1). Talk state 1 adjusts heading toward the player. Halfword reads and stores cast across the declared f4E0 byte array. |
| `st1b:func_801092C8` (proposed) | `Flutter_step_talk_actor_anim_09` | func | Behaviour (m7-stgsingle2 r1). Talk state 2 continues turning and waits for the animation signal. Its exit clears a flag through a halfword cast into f4E0. |
| `st1b 0x80109358` | `Flutter_restore_talk_actor_heading` (was `func_80109358`) | func | Behaviour (m7-stgsingle13 r1). Linked D_8010E92C[3] through Flutter_run_talk_actor_state. Turns toward the stored heading through func_80031D5C and restores the saved animation when the step is zero or story flag 0x4E is set. |
| `st1b:func_80109084` (proposed) | `Flutter_set_actor_idle_timer` | func | Behaviour (m7-stgsingle2 r1). Uses rand() and D_8010E91C to seed the idle timer through a halfword cast into f4E0[8]. |
| `st1b:func_801090D0` (proposed) | `Flutter_count_actor_idle_timer` | func | Behaviour (m7-stgsingle2 r1). Counts down the timer at f4E0[8] through halfword casts and selects animation 9 at zero. |
| `st1b:func_801093EC` (applied in m7-stgapply9 r1) | `Flutter_begin_target_actor_talk` | func | Behaviour (m7-stgsingle2 r1). Matches the address against D_800B5334 and sets the talk mode. Changes the flags through a halfword cast at f4E0[0]. |
| `st1b 0x80108EDC` | `Flutter_step_talk_actor` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010E8FC[1]`; samples the interaction latch, dispatches `D_8010E908`, refreshes animation and queues a hit test through `func_80051B68` when allowed. |
| `st1b 0x80109844` | `Flutter_step_actor_walk_anim_02` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010EA40[1]`; moves along the actor's heading via `func_8002FEA4`. |
| `st1b 0x80102148` | `Flutter_cue_04_set_scene_49_actor_bytes` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010DF28` cue 4, actor link 0x30. |
| `st1b 0x801018AC` | `Flutter_cue_04_place_scene_48_actor_4` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010DD68` cue 4, actor link 0x34. |
| `st1b 0x801017B0` | `Flutter_cue_02_place_scene_48_actor_2` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010DD68` cue 2, actor link 0x2C. |
| `st1b 0x801018E8` | `Flutter_cue_05_set_scene_48_pair_mode` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010DD68` cue 5, actor links 0x30 and 0x34. |
| `st1b 0x80101AF8` | `Flutter_cue_0D_set_scene_48_pair_modes` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010DD68` cue 0x0D, actor links 0x28 and 0x2C. |
| `st1b 0x80101EFC` | `Flutter_cue_01_step_scene_49_actor_3` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010DF28` cue 1; slot 3 is the scene link at 0x30. |
| `st1b 0x80101A1C` | `Flutter_cue_0A_step_scene_48_actor_4` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010DD68`, cue 0x0A; actor slot 4 at scene work offset 0x34. |
| `st1b 0x80101920` | `Flutter_cue_06_place_scene_48_pair` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010DD68`, cue 6; writes both actor links at offsets 0x28 and 0x2C. |
| `st1b 0x80101A9C` | `Flutter_cue_0B_step_scene_48_actor_3` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010DD68`, cue 0x0B; follows the actor link at 0x30. |
| `st1b 0x80100724` | `Flutter_end_scene_dialogue` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010C574[2]`; runs after `Flutter_step_scene_dialogue`. |
| `st1b:func_8010915C` (proposed) | `Flutter_begin_actor_talk_turn` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010E92C[0]`, reached after the interaction check in `func_801093EC`. `func_80031BEC` measures heading change toward the player. Entry 0 in `D_8010E92C` saves the heading and animation before the actor turns. Formlint found three byte-identical cast removals; a naming pass cannot change those expressions. |
| `st1b 0x80108E2C` | `Flutter_init_talk_actor` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010E8FC[0]`; clears motion fields and saves the heading before starting animation 0. |
| `st1b 0x80108D94` | `Flutter_update_talk_actor` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010C600[1]` dispatches `D_8010E8FC`; both calls to `func_8002D320` pass zero delta for record pairs 0x10/0x11 and 0x12/0x13. |
| `st1b 0x80109120` | `Flutter_run_talk_actor_state` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010E908[1]` dispatches the turn, facing and return states in `D_8010E92C` through `f4E0[3]`. |
| `st1b 0x80101400` | `Flutter_check_entry_7_story` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010D950[7]`; flags 0x238/0x239 and 0x2A/0x249 select `D_8010D988` and `D_8010DA8C` respectively. |
| `st1b 0x80100E64` | `Flutter_setup_area_6_scene` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010D12C`, `D_8010D150`, `D_8010D174` and `D_8010D198` slot 6, selected by `func_80100A6C` via `D_8010D204[7..10]`. |
| `st1b 0x80100C68` | `Flutter_setup_story_area_2` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010D1BC[2]` in the chapter 4 and 11 table; list `D_8010D948` and tracked actor release `func_8001E20C` in `src/main/scene_script.c`. |
| `st1b 0x801014E4` | `Flutter_check_entry_8_story` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010D950[8]`; clears 0x22D or calls the actor-row selector `func_8010157C`, then sets flag 0x1FF. |
| `st1b 0x80100CFC` | `Flutter_check_story_area_6_scene` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010D1BC[6]` in the chapter 4 and 11 table; the one-time gate is scene flag 0x33. |
| `st1b 0x80100B84` | `Flutter_step_area_1_story` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010D1BC[1]`; chapter 4 and 11 area 1 table, with Roll and flag 0x4E traced for chapter 11 in `docs/playthrough/4-maingate-ending.md`, “Stage 27 in chapter 11”. |
| `st1b 0x801021BC` | `Flutter_begin_ending_departure` (was `func_801021BC`) | func | Behaviour (m7-stgsingle15 r1). The main scene table D_80089024[0x49] selects func_801022D4, which calls this at state 4. Retires the previous actors, installs D_8010DF28 and D_8010DDC8, spawns the six D_8010DEB0 actor rows and records the clear time. The departure is traced in docs/playthrough/4-maingate-ending.md. Uses the scene controller's typed countdown in its caller and resolves the m7-stgsingle2 proposal. |
| `st1b 0x80101B30` | `Flutter_cue_0E_place_scene_48_actors` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010DD68`, cue 0x0E at 0x8010DDB8; links at 0x28–0x34, with delayed mode changes on frames 5, 0x3C and 0x41. |
| `st1b 0x801017E8` | `Flutter_cue_03_update_scene_48_pair` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010DD68`, cue 3 at 0x8010DD78; scene work links at 0x2C and 0x30. |
| `st1b 0x80101984` | `Flutter_cue_07_update_scene_48_actor` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010DD68`, cue 7 at 0x8010DD98; it accesses only the link to slot 3 at scene work offset 0x30. |
| `st1b:func_80101CB0` | `Flutter_step_post_maingate_scene` | func | Behaviour (m7-stgsingle13 r1). `Flutter_step_area_1_story` starts scene 0x48. The main scene update calls `D_80089024[0x48]` at 0x80089144, which queues the CD cue, starts the script and restores player control and life. [Chapter 11 playthrough](../playthrough/4-maingate-ending.md#main-gate-on-to-the-ending-and-the-front-half-begun-m7-segroute9-r1). |
| `st1b:func_801022D4` (applied in m7-stgapply2 r1) | `Flutter_step_ending_departure` | func | Behaviour (m7-stgsingle2 r1). Scene 0x49 leads to the ending. This handler writes a word across the declared byte fields at +0x0C (D16). |
| `st1b:func_80106810` (applied in m7-stgapply2 r1) | `Flutter_step_facing_dialogue` | func | Behaviour (m7-stgsingle2 r1). D_8010E788[1] steps the player-facing dialogue. m7-stgsingle15 r1 replaced the D16 store with the player byte-quad macro and typed the saved heading at +0x442. The camera hold still copies the fourth stack word through PS1_RESIDUE. |
| `st1b 0x801004B4` | `Flutter_step_scene_dialogue` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010C574[1]`; message IDs and re-entry request in `text.c`, camera object in `src/main/scene_script.c`. |
| `st1b 0x80100378` | `Flutter_begin_scene_dialogue` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010C574[0]`; player and camera stores in `text.c`, paired with `Flutter_step_scene_dialogue` at slot 1. |
| `st1b 0x8010026C` | `Flutter_finish_uptown_departure` | func | Behaviour (m7-stgsingle2 r1). Destination stage `STAGE_UPTOWN` in `include/stage_id.h`; request fields and flag write in `st1b/flutter_story_scenes.c`, and `func_80101250` consumes flag 0x22D. |
| `st1b 0x80101250` | `Flutter_check_uptown_return_scene` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010D950[0]`; scene 0x54 call and 0x22D gate shared with `Flutter_finish_uptown_departure`. |
| `st1b 0x80107DCC` | `Stg_intro_step` | func | m7-names64 r1 |
| `st1b 0x8010C3EC` | `Stg_step_exit_to_stage16_on_scene_flag` (was `func_8010C3EC`) | func | named by m7-stgapply43 r1 (both copies with st13 `func_801150F4`, one commit; the row in its section at the end of this file). Earlier: m7-rul111h r1: stage-change handler; owning actor identity unproven. Readable parameters/locals; [log](../naming-log/st0b.md#m7-rul111h-r1). |
| `st1b 0x801031BC` | `func_801031BC` (retained) | func | m7-retry7c r1: random action chooser; actor identity unknown; readable action/countdown locals and three-field tail; MATCHING |

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1b 0x801034FC`, `st03 0x80108B9C`, `st04 0x80103174`, `st05 0x8010E418`, `st06 0x8010A360`, `st08 0x80103BAC`, `st0a 0x80105A30`, `st0b 0x801082B8`, `st0c 0x80103CD0`, `st0d 0x801063E4`, `st0f 0x80101F8C`, `st10 0x80103350`, `st11 0x8010260C`, `st12 0x80102B20`, `st13 0x80109F2C`, `st19 0x80101E8C`, `st1a 0x8010A558`, `st1c 0x80101400` | `Stg_turn_step` | func | behaviour: mode handler that turns the record's heading f56 by the signed turn `func_80031D5C` returns (sign set by f362), flips the tail flags and ends in state 1 when the turn is 0 or a countdown runs out, or starts state 6 when the overlay's hit-test helper (called with `obj, 0x40, 0x64`; `func_80104E4C` in the st1b representative, a different address in each overlay, named in that copy's comment) reports a hit; reached through the overlay's handler table |
| `st1b 0x8010AD68`, `st03 0x80111D64`, `st05 0x80124260`, `st06 0x8012067C`, `st08 0x8010BA88`, `st0c 0x8010A35C`, `st12 0x80107910`, `st19 0x8010C034` | `Stg_facing_check` | func | behaviour: handler for the record that is the player's selection (`D_800B5334`): clears the selection and, when the player's heading `D_800B5206` is within 0x180 of the record's f56, starts `func_80063BC8` (stage 0x1B, state 0 to 1) or sets `D_800C1B91` (any other stage) |

### The headers-pass-14 st1b conversion (m7-headers14 r1, 2026-10-16): name kept

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `st1b 0x801079C0` | same | func | kept: the same per-frame step of a walking stage object as `st03 0x8010EC54` (see that row; callees `func_801084A0` hit check, `func_80108654` ready check, `func_80108558`/`func_80108424`/`func_801085E4` move/steer passes, in the order of st03's `func_8010F734`, `F8E8`, `F7EC`, `F6B8`, `F878`); parameter `obj`, the comment above the function is the st03 one |

### The T9zl conversions (m7-card-t9zl r1, 2026-10-18): names kept

| Old | New | Kind | Why |
|---|---|---|---|
| `st1b 0x801054DC` and its copies `st08 0x80106910`, `st03 0x8010BB0C`, `st06 0x8010C698`, `st10 0x8010558C`, `st0a 0x801077D4`, `st12 0x801046B8` | same | func | kept: the state handler of a ground-walking actor (states 0..6 and 8 in `f08`; locals `actor`, `probe`, `ground_y`, `turn_8`) |

### m7-stageasm7-r1 (2026-10-29)

| Address | New name | Kind | Source |
|---|---|---|---|
| `st1b 0x80107FB4` | same; parameter `rec`, locals `speed`, `decel`, `contact` (carried over from st10) | func | MATCHING (556 B, family copy of `st10 0x8010925C`); comment carried over, no name proposed (what the actor is is not shown) |

### m7-stageasm27-r2 naming pass

| `st1b 0x801087C4`, `st1e 0x80101F54` | `Stg_apply_slot5_vertex_pair_10` (was `func_`) | func | m7-stgname4 r1: behaviour: the copies of st18 `Stg_apply_slot5_vertex_pair_10` (same code, the overlay's own vertex-script words): resets the tick and applies the script byte to 0x110010 |
| `st1b 0x80108820`, `st1e 0x80101FB0` | `Stg_apply_slot5_vertex_pair_12` (was `func_`) | func | m7-stgname4 r1: behaviour: the copies of st18 `Stg_apply_slot5_vertex_pair_12` (same code, the overlay's own vertex-script words) |
| `st1b 0x80109420`, `st1e 0x80102760` | `Stg_apply_slot6_vertex_pair_10` (was `func_`) | func | m7-stgname4 r1: behaviour: the copies of st18 `Stg_apply_slot6_vertex_pair_10` (same code, the overlay's own vertex-script words) |
| `st1b 0x8010947C`, `st1e 0x801027BC` | `Stg_apply_slot6_vertex_pair_12` (was `func_`) | func | m7-stgname4 r1: behaviour: the copies of st18 `Stg_apply_slot6_vertex_pair_12` (same code, the overlay's own vertex-script words) |
| `st1b 0x80108BE8` | `Stg_start_animation_11` (was `func_`) | func | m7-stgname4 r1: behaviour: the copies of st18 `Stg_start_animation_11` (same code, in overlays that hold one copy; overlays with two or more copies keep `func_`): at state 0 starts animation 0x11 (func_800322A8(rec, 0x11, 0)) and steps the state |
| `st1b 0x801031BC` | `Stg_near_mode2_pick` (was `func_`) | func | m7-stgname4 r1: behaviour: state 1 of the near-actor mode-2 table (Stg_near_mode2_run): draws a step from D_8010E5EC (rand): 0 walk (state 2 or 3 by f35E; run speed and animation 2 with f0D mask 0x08, else walk), 1 pause (state 4, idle animation), 2 turn around (f364 = f56 + 0x800, state 5); sets the countdown f350 from a random entry of the chosen D_8010E5FC row. FAKEMATCH(countdown-row): rename only, body unchanged |

| `st1b 0x80104FE4` | `Flutter_init_bobbing_actor` | func | Behaviour (m7-stgsingle7 r1). Linked `D_8010E6EC[0]`, called by `Flutter_step_group_actor_animation`. Initializes the actor and saves its undisturbed Y in the halfword at f328. |
| `st1b 0x80105078` | `Flutter_step_bobbing_actor` | func | Behaviour (m7-stgsingle7 r1). Linked `D_8010E6EC[1]`. Advances the sine phase, offsets the saved Y and converts fixed-point coordinates through `func_80030150`. |
| `st1b 0x8010915C` | `Flutter_begin_actor_talk_turn` | func | Behaviour (m7-stgsingle10 r1). D_8010E92C[0]; setup phase reached from Flutter_run_talk_actor_state. |
| `st1b 0x80109228` | `Flutter_step_talk_actor_turn` | func | Behaviour (m7-stgsingle10 r1). D_8010E92C[1]; flag mask 0x200000 selects animation 9. |
| `st1b 0x801092C8` | `Flutter_step_talk_actor_anim_09` | func | Behaviour (m7-stgsingle10 r1). D_8010E92C[2]; entered by step 1 after selecting clip 9. |
| `st1b 0x80108AEC` | `Flutter_init_actor_vertex_cues` | func | Behaviour (m7-stgsingle10 r1). Called by func_80108D3C, the callback at 0x8010C5FC. Its table cursors feed Stg_apply_slot5_vertex_pair_10 and _12 through func_801089A4. |
| `st1b 0x80101724` | `Flutter_cue_01_step_scene_48_actor_2` | func | Behaviour (m7-stgsingle10 r1). D_8010DD68 slot 1 (0x8010DD6C). Actor slot 5 is empty in this scene, as documented in docs/playthrough/4-maingate-ending.md. |
| `st1b 0x80101FBC` | `Flutter_cue_02_step_scene_49_actor_group` | func | Behaviour (m7-stgsingle10 r1). D_8010DF28 slot 2 (word at 0x8010DF34). The tick tests govern actor slots 1, 2, 4 and 5. |
| `st1b 0x8010208C` | `Flutter_cue_03_switch_scene_49_actor_group` | func | Behaviour (m7-stgsingle10 r1). D_8010DF28 slot 3 (word at 0x8010DF3C). Calls func_8003187C on slots 1 and 2 and func_80031824 on slots 4 and 5. |

### m7-stgpair1 r1: stage families of 2 or 3 copies named

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1b 0x8010AF9C` | `Stg_circle_around_start_point` (was `func_8010AF9C`) | func | m7-stgpair1 r1: behaviour: a table handler: on f08 0 the centre, radius (f0D * 10) and signed step (f0E, f0F) go to the area at +0xCC; then each call advances the angle and places pos at centre + radius * (rsin, rcos), with RotMatrixYXZ and ScaleMatrix. |

### m7-stgpair2 r1: stage families of 2 or 3 copies named

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1b 0x80109084` | `Flutter_set_actor_idle_timer` (was `func_80109084`) | func | Behaviour (m7-stgsingle15 r1). Flutter_step_talk_actor reaches D_8010E910[0] through the idle state dispatcher. Picks a delay of 30 to 150 ticks from D_8010E91C, sets animation 0 and selects the countdown state. Resolves the m7-stgsingle2 proposal. |
| `st1b 0x801090D0` | `Flutter_count_actor_idle_timer` (was `func_801090D0`) | func | Behaviour (m7-stgsingle15 r1). D_8010E910[1] decrements the idle timer set by D_8010E910[0]. At zero it selects animation 9 and advances to the state that waits for the animation to finish. Resolves the m7-stgsingle2 proposal. |

### m7-stgpair5 r1: stage families of 2 or 3 copies named

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1b 0x8010BB34` | `Stg_tile_script_step` (was `func_8010BB34`) | func | m7-stgpair5 r1: as the st13 row (identical 544 B asm); tables D_80113CAC, D_80113BFC, D_80113CFC, f08 table D_80113CBC, caller `func_8010B9DC`; parameter `obj` -> `rec` |
| `st1b 0x8010BEBC` | `Stg_five_tile_anim_init` (was `func_8010BEBC`) | func | m7-stgpair5 r1: as the st13 row (identical 236 B asm); f08 table D_80113E48; `obj` -> `rec`, `r` -> `record_bytes` |
| `st1b 0x8010BFA8` | `Stg_five_tile_anim_step` (was `func_8010BFA8`) | func | m7-stgpair5 r1: as the st13 row (identical 536 B asm); f08 table D_80113E48; `obj` -> `rec` |
| `st1b 0x8010C208` | `Stg_life_refill_wait_flag` (was `func_8010C208`) | func | m7-stgpair5 r1: as the st13 row (identical 60 B asm); f08 table D_80113E50; `obj` -> `rec` |
| `st1b 0x8010C244` | `Stg_life_refill_run` (was `func_8010C244`) | func | m7-stgpair5 r1: as the st13 row (identical 424 B asm); f08 table D_80113E50 (refill call at 0x8010C310); `obj` -> `rec` |
| `st1b:func_8010B9DC` | `Stg_tile_script_event_run` | func | named by m7-stgapply36 r1 (all 3 copies, one commit; the proposal of m7-stgpair5 r1 (deferred by m7-stgpair5fix r1 for the D16 store, now `STG_SET_BYTE_QUAD`), source below; ruling 23). m7-stgpair5fix r1: deferred to a proposal (review m7-stgpair5 r1 #2: the inherited D16 word store at PL_WORK +0xC stays until a form repair); was m7-stgpair5 r1: as the st13 row (the same masked instruction fingerprint, 344 B each; not byte-identical: the three raw hashes differ); f08 table D_80113CC4, request helper `func_8010BD54`; the parameter stays `obj` (`Stg_tile_script_step(obj)`) |

### m7-stgname11 r1: stage families of 4 or more copies named

| Address | Name | Kind | Source |
|---|---|---|---|
| st1b `func_80107114`, st1d `func_8010965C` | (not renamed) | func | m7-stgname11 r1: the last free copies of the `Stg_talk_npc_wait_select` (18 copies) and `Stg_chase_player_timed` (5 copies) families, but each unit already has a function of that name (st1b 0x80105C1C, st1d 0x8010E278), so each needs a distinct name tied to its own caller (st1b: slot of the table D_8010E7B0 via func_80106F04; st1d: `Stg_actor_update_fade`). Owner: a later stgname round. |

### m7-stgsingle24 r1: st10-st1f single-function proposals (ruling 21)

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1b 0x80101C00` | `Flutter_start_post_maingate_scene_script` (proposed) | func | Behaviour (m7-stgsingle24 r1): only caller `Flutter_step_post_maingate_scene` case 3. Calls `func_8001E6C0(0, 0, 0)`, `func_8001F20C(D_8010DD68, D_8010DB10)` (proposed `Scene_start_script`) and `func_8001EAE8` on seven 0x14-byte entries of `D_8010DCF0`. Ruling 21 (user 2026-11-22): a proposal only; the file has other lanes' claim rows (namepreflight), so no code change. |
| `st1b 0x80106498` | `St1b_start_animation_1B` (applied in m7-stgapply2 r1) | func | Behaviour (m7-stgsingle24 r1): slot 7 of `D_8010E768` (f09 dispatch). State 0 calls `func_800322A8(obj, 0x1B, 0)` and increments state; the pattern of the `Stg_start_animation_N` family with a constant no other copy has, hence the unit prefix. Ruling 21 (user 2026-11-22): a proposal only; the file has other lanes' claim rows (namepreflight), so no code change. **Status (2026-11-23, m7-stgapply5 r1):** applied as a rename in m7-stgapply2 r1 under ruling 23 (user 2026-11-22 21:15, live claims only). The ruling-21 "proposal only", "no code change" or revert wording above is dated history, not the current state. |

### m7-stgpair8 r1: proposals for stage families of 2 or 3 copies (ruling 21: no code change)

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1b 0x8010706C` (was `func_8010706C`) | `Stg_actor_init_on_floor` | func | Applied by m7-stgapply22 r1 (ruling 23; the m7-stgpair8 r1 proposal). Proposal text: m7-stgpair8 r1: same family as the st03 row (168 B under the family tool's relocation mask). |

### m7-stgpair9 r1: proposals for stage families of 2 or 3 copies (ruling 21: no code change)

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1b 0x80106F04` (was `func_80106F04`) | `Stg_talk_object_step` | func | Applied by m7-stgapply22 r1 (ruling 23; the m7-stgpair9 r1 proposal). Proposal text: m7-stgpair9 r1: same family as the st03 row (360 B; see the section note on the relocation mask). |

### m7-stgpair10 r1: proposals for stage families of 2 or 3 copies (ruling 21: no code change)

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1b:func_80100A6C` | `Stg_run_area_scene_handler` | func | named by m7-stgapply10 r1 (with the st05 copy). m7-stgpair10 r1: same family as the st05 row (196 B; see the section note on the relocation mask). Its tables: `D_8010D950` (the flag-clear handlers, for example `Flutter_check_entry_7_story`), `D_8010D204` (the per-selector rows); stage hook `D_80088FA8[0x1B]` (0x80089014). |
| `st1b 0x8010B8E8` (was `func_8010B8E8`) | `Stg_tile_script_init` | func | Applied by m7-stgapply26 r1 (ruling 23; every copy of the family; the m7-stgpair10 r1 proposal, not faulted by its review). Proposal text: m7-stgpair10 r1: same family as the st03 row (176 B; see the section note on the relocation mask). Its tables: keys `D_80113BF0`, scripts `D_80113CAC`; slot 0 of `D_80113CBC` / `D_80113CC4`. |
| `st1b 0x8010BD54` (was `func_8010BD54`) | `Stg_tile_event_post_request` | func | Applied by m7-stgapply26 r1 (ruling 23; every copy of the family; the m7-stgpair10 r1 proposal, not faulted by its review). Proposal text: m7-stgpair10 r1: same family as the st03 row (168 B; see the section note on the relocation mask). Caller st1b `func_8010B9DC`. |
| `st1b 0x8010BDFC` (was `func_8010BDFC`) | `Stg_tile_event_choices_done` | func | Applied by m7-stgapply26 r1 (ruling 23; every copy of the family; the m7-stgpair10 r1 proposal, not faulted by its review). Proposal text: m7-stgpair10 r1: same family as the st03 row (132 B; see the section note on the relocation mask). |
| `st1b 0x80109B84` (was `func_80109B84`) | `Stg_track_actor_frame_update` | func | Applied by m7-stgapply26 r1 (ruling 23; the m7-stgpair10 r1 proposal; the st1e copy's local is `u32` since 230fd4e90a, so the range is formlint-clean at this BASE; the local `kind` (f09, the phase) is `phase`). Proposal text: m7-stgpair10 r1 (108 B, 2 copies): behaviour: variant 0 of a two-entry f03 table (st1b `D_8010C600[0]`, slot 1 `Flutter_update_talk_actor`; the table is slot 6 of the kind table `D_8010C79C`, stored at scratchpad +0x5C; st1e `D_80103DC4[0]`, the only entry, slot 6 of `D_80103F3C`): when f08 is 0 calls the init (st1b `Flutter_init_scene_animation_tracks`, which increments f08; st1e `func_80102A88`); then always runs the step (st1b `func_80109B14`: `D_8010EA40[f09]`; when f0D is 0 applies fix to pos, `func_80030150`, and steps the animation, `func_80032488`; then the track step `func_80109600`; st1e `func_80102D70`); last, when f09 is neither 0 nor 5, queues the shadow `func_8002C8CC`(rec, 0x32, 0x2AB, 0). Reverted to a proposal by m7-stgapply22fix r1 (review m7-stgapply22-r1 #1): m7-stgapply22 r1 renamed the pair while the st1e copy's range was not lint-clean at its BASE `79bb74938b` (formlint PLAIN MATCHES: the `u8` local `kind` has a plain `u32` form that also matches, as the st1b copy's); the byte-identical `u32` fix 230fd4e90a stays, so a later round may reapply the pair from a lint-clean BASE. |
| `st1b 0x8010B998` (was `func_8010B998`) | `Stg_tile_script_wait_flag_60D` | func | Applied by m7-stgapply26 r1 (ruling 23; every copy of the family; the m7-stgpair10 r1 proposal, not faulted by its review). Proposal text: m7-stgpair10 r1: same family as the st03 row (68 B; see the section note on the relocation mask). Its table: `D_80113CC4[1]` (next slot `func_8010B9DC`). |

### m7-stgname15 r1: proposals for stage families of 4 or more copies (ruling 21 still in force)

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1b 0x8010887C`, `st1e 0x8010200C` | `Stg_step_slot5_vertex_scripts` (was `func_`; applied by m7-stgfam5plus1 r1, all ten copies) | func | m7-stgname15 r1 (family 90): behaviour: the same two-cursor step (dur == 0 nothing; dur < 0 cursor += dur * 4 and restart; dur > 0 count up, on counter == dur cursor += 4 and restart) with the restarts `Stg_apply_slot5_vertex_pair_10` and `Stg_apply_slot5_vertex_pair_12`, the st18 `func_80100878` proposal's name (same callees). Cursors st1b D_80113E94/D_80113E9C (counters D_80113E98/D_80113EA0), st1e D_801098E8/D_801098F0; run last by st1b `func_801089A4`, st1e `func_80102134`. Files: st1b `walker_talk_actor.c`, st1e `text.c`. |
| `st1b 0x801094D8`, `st1e 0x80102818` | `Stg_step_slot6_vertex_scripts` (was `func_`; applied by m7-stgfam5plus1 r1, all ten copies) | func | m7-stgname15 r1 (family 90): behaviour: as the row above with the restarts `Stg_apply_slot6_vertex_pair_10` and `Stg_apply_slot6_vertex_pair_12` (st18 `func_801013D4`'s proposal name). Cursors st1b D_80113EAC/D_80113EB4, st1e D_80109900/D_80109908; run last by st1b `func_80109600`, st1e `func_80102940`. Same files. |

### m7-stgsingle26 r1: more st10-st1f single-function proposals (ruling 21)

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1b 0x80106400` | `Stg_start_animation_1D` (applied in m7-stgapply2 r1) | func | Behaviour (m7-stgsingle26 r1): `D_8010E768[5]` (slot 3 is `Stg_start_animation_18`). At state 0 it starts animation 0x1D and sets state++, the same shape as the `Stg_start_animation_<hex>` set. It is a single: only the constant differs from those. Ruling 21 (user 2026-11-22): a proposal only; the file has other lanes' claim rows (namepreflight), so no code change. **Status (2026-11-23, m7-stgapply5 r1):** applied as a rename in m7-stgapply2 r1 under ruling 23 (user 2026-11-22 21:15, live claims only). The ruling-21 "proposal only", "no code change" or revert wording above is dated history, not the current state. |

### m7-stgapply15 r1: new stage families of 2 or 3 copies, proposed and applied (ruling 23, live claims only)

| `st1b 0x80106228`, `st1b 0x80106A54` | `Flutter_init_actor_model_a`, `Flutter_init_actor_model_b` | func | proposed and named by m7-stgapply15 r1 (92 B, 2 copies, one unit: `npcs_and_scene_anims.c` and `facing_dialogue.c`; `_a`/`_b` in address order). Behaviour: the state-0 init that an object-loop handler runs while f08 is 0 (`_a` from `func_801065AC`, `_b` from `func_80106DBC`): f00 \|= 2, the model set-up `func_8002F9C4(rec, 0)`, scale 0x200 (f158 = 0x02000200, scale z 0x200), colour 0x4210, then f08++. The functests follow the rename (`st1b_Flutter_init_actor_model_a.c`, `_b.c`). |

### m7-stgnamesw1 r1: st00-st0f single-copy proposals from the Opus naming swarm (opusswarm1, proposals only)

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1b:func_80107FA4` | `Stg_walker_enter_step` | func | Applied in m7-stgapply74fix r1; NEW-BETTER family wording where an older actor-specific proposal differed. Behaviour: Selects walker step mode: f08 = 1 and f09 = 0. Earlier proposal evidence retained: m7-stgnamesw1 r1 (family of the st03 row above, found by the check; 16 B): the same body f08 = 1, f09 = 0, slot 5 of the walker f08 table whose slot 1 is `Stg_walker_step`; one name for all six copies (st08 `0x80108EF0` replaced in place). |

### m7-stgapply22 r1: new stage families of 2 or 3 copies, proposed and applied (ruling 23, live claims only)

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1b 0x8010644C`, `st1b 0x80106BE0` | `Stg_start_animation_1A_a`, `Stg_start_animation_1A_b` | func | named by m7-stgapply22 r1 (ruling 23): the two st1b copies of st18 `Stg_start_animation_1A` (`0x80100EB0`, row above; its log row deferred the other overlays' copies), 76 B, 3 copies under the family tool's relocation mask, with a per-copy suffix in st1b, which holds two. While state is 0, `func_800322A8`(rec, 0x1A, 0) and state++. Tables: `D_8010E768[6]` (`_a`), `D_8010E794[4]` (`_b`); st18 `D_801024A8[10]`. |

### m7-stgapply28 r1: new names for 2- and 3-copy stage families (ruling 23, live claims only)

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1b 0x80105108` | `Flutter_init_actor_model_anim_0_a` (was `func_80105108`) | func | named by m7-stgapply28 r1 (ruling 23): state-0 init of the object-loop handler `func_801052F8` (`D_8010C608[10][0]`): f00 |= 2, model set-up `func_8002F9C4(rec, 0)`, scale 0x200 and colour 0x4210, animation 0 (`func_800322A8`), f08++. 112 B, 2 copies, both in st1b (`_a`/`_b` in address order, the vocabulary of `Flutter_init_actor_model_a/_b`, the same init without the animation, m7-stgapply15 r1). Functest renamed with it. |
| `st1b 0x8010603C` | `Flutter_init_actor_model_anim_0_b` (was `func_8010603C`) | func | named by m7-stgapply28 r1 (ruling 23): state-0 init of the object-loop handler `func_801061E4` (`D_8010C608[17][0]`); same family as `Flutter_init_actor_model_anim_0_a` (112 B); its fixture is the second unit of that functest. |

### m7-extfam3 r1: same-unit family copies by the suffix rule

| Symbol | Name | Kind | Source |
|---|---|---|---|
| `st1b 0x8010631C`, `st1b 0x80106B94` | `Stg_start_animation_17` (was `func_8010631C`), `Stg_start_animation_17_b` (was `func_80106B94`) | func (family) | m7-extfam3 r1 (suffix rule): same masked body (76 B) as the named copies st02, st18 |
| `st1b 0x801063B4`, `st1b 0x80106D08` | `Stg_start_animation_19` (was `func_801063B4`), `Stg_start_animation_19_b` (was `func_80106D08`) | func (family) | m7-extfam3 r1 (suffix rule): same masked body (76 B) as the named copies st02, st18 |
| `st1b 0x80109104` | `Stg_idle_anim_wait_b` (was `func_80109104`) | func (family) | m7-extfam3 r1 (suffix rule): same masked body (28 B) as the named copies st03, st04, st05, st06, st08, st0a, st0b, st0c, st0d, st0f, st10, st11, st12, st13, st19, st1a, st1b, st1c |

## m7-stgapply74fix r1: group 112

| Symbol | Name | Kind | Source |
|---|---|---|---|
| `st1b:func_801052F8` | `Stg_init_and_run_object` | func | behaviour: Object-loop handler: calls its initializer when f08 is zero, then calls its per-frame step on the same record. Per-copy source comment identifies its own tables/callees; suffixes follow address order within the overlay. |
| `st1b:func_801061E4` | `Stg_init_and_run_object_b` | func | behaviour: Object-loop handler: calls its initializer when f08 is zero, then calls its per-frame step on the same record. Per-copy source comment identifies its own tables/callees; suffixes follow address order within the overlay. |

## m7-stgapply74fix r1: group 4

| Symbol | Name | Kind | Source |
|---|---|---|---|
| `st1b:func_80109048` | `Stg_dispatch_state` | func | behaviour: Calls this record's state-indexed table entry with the record. Per-copy source comment identifies its own tables/callees; suffixes follow address order within the overlay. |

## m7-stgapply74fix r1: group 9

| Symbol | Name | Kind | Source |
|---|---|---|---|
| `st1b:func_8010076C` | `Stg_dispatch_f04` | func | behaviour: Calls this record's f04-indexed table entry with the record. Per-copy source comment identifies its own tables/callees; suffixes follow address order within the overlay. |

## m7-stgapply74fix r1: group 198

| Symbol | Name | Kind | Source |
|---|---|---|---|
| `st1b:func_8010C1FC` | `Stg_set_mode_1` | func | behaviour: Sets the mode byte f08 to 1. Per-copy source comment identifies its own tables/callees; suffixes follow address order within the overlay. |

### m7-stgapply77 r1: subtype dispatch family

| Address | Name | Kind | Source |
| --- | --- | --- | --- |
| `st1b 0x80109BF0` | `Stg_dispatch_subtype` (was `func_80109BF0`) | func | m7-solsw88 r1 subtype-dispatch proposal; this copy selects `D_8010EA5C[f03]`. |

## m7-stgfam5plus5 r1: st1b individually evidenced wrappers

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1b 0x801050E8` | `St1b_defer_record_3C0_free_50E8` (was `func_801050E8`) | func | Applied by m7-stgfam5plus5 r1. New individual census name: sole direct callee `func_80031824`; releases its record to that pool, no constant arguments. Address suffix distinguishes this unit's wrappers. Callee semantics in `src/main/pool_bearing.c`. |
| `st1b 0x80106A34` | `St1b_defer_record_3C0_free_6A34` (was `func_80106A34`) | func | Applied by m7-stgfam5plus5 r1. New individual census name: sole direct callee `func_80031824`; releases its record to that pool, no constant arguments. Address suffix distinguishes this unit's wrappers. Callee semantics in `src/main/pool_bearing.c`. |
| `st1b 0x801079A0` | `St1b_defer_record_3C0_free_79A0` (was `func_801079A0`) | func | Applied by m7-stgfam5plus5 r1. New individual census name: sole direct callee `func_80031824`; releases its record to that pool, no constant arguments. Address suffix distinguishes this unit's wrappers. Callee semantics in `src/main/pool_bearing.c`. |
| `st1b 0x80109028` | `St1b_defer_class40_free_9028` (was `func_80109028`) | func | Applied by m7-stgfam5plus5 r1. New individual census name: sole direct callee `Pool_defer_class40_free`; releases its record to that pool, no constant arguments. Address suffix distinguishes this unit's wrappers. Callee semantics in `src/main/pool_bearing.c`. |
| `st1b 0x8010A054` | `St1b_defer_record_10C_free_A054` (was `func_8010A054`) | func | Applied by m7-stgfam5plus5 r1. New individual census name: sole direct callee `func_800318D8`; releases its record to that pool, no constant arguments. Address suffix distinguishes this unit's wrappers. Callee semantics in `src/main/pool_bearing.c`. |
| `st1b 0x8010AF7C` | `St1b_defer_record_10C_free_AF7C` (was `func_8010AF7C`) | func | Applied by m7-stgfam5plus5 r1. New individual census name: sole direct callee `func_800318D8`; releases its record to that pool, no constant arguments. Address suffix distinguishes this unit's wrappers. Callee semantics in `src/main/pool_bearing.c`. |

### m7-namepass2 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1b 0x8010B278` | `Stg_dispatch_tile_cube_state` (was `func_8010B278`) | func | Behaviour: The record state f08 indexes D_8010EB24, whose first linked handler is Stg_tile_cube_init. Same dispatch and handler family as st05 Stg_dispatch_tile_cube_state. |
| `st1b 0x80104DAC` | `Stg_near_stand_anim` (was `func_80104DAC`) | func | Behaviour: The near-actor stand handlers store this animation index in fAC. Kind 0x11 in the low byte selects animation 1 and every other kind selects 0. Same body and use as st10 Stg_near_stand_anim. |
| `st1b 0x80100CE4` | `Flutter_step_story_area_03_idle` (was `func_80100CE4`) | func | Behaviour: The linked story area table selects this empty callback at D_8010D1BC word 3 (zero-based word offsets). |
| `st1b 0x80100CEC` | `Flutter_step_story_area_04_idle` (was `func_80100CEC`) | func | Behaviour: The linked story area table selects this empty callback at D_8010D1BC word 4 (zero-based word offsets). |
| `st1b 0x80100CF4` | `Flutter_step_story_area_05_idle` (was `func_80100CF4`) | func | Behaviour: The linked story area table selects this empty callback at D_8010D1BC word 5 (zero-based word offsets). |
| `st1b 0x80100D68` | `Flutter_step_story_area_07_idle` (was `func_80100D68`) | func | Behaviour: The linked story area table selects this empty callback at D_8010D1BC word 7 (zero-based word offsets). |
| `st1b 0x80100D70` | `Flutter_step_story_area_08_idle` (was `func_80100D70`) | func | Behaviour: The linked story area table selects this empty callback at D_8010D1BC word 8 (zero-based word offsets). |
| `st1b 0x80100E5C` | `Flutter_step_area_05_idle` (was `func_80100E5C`) | func | Behaviour: The linked area table selects this empty callback at D_8010D12C word 5, D_8010D150 word 5, D_8010D198 word 5 (zero-based word offsets). |
| `st1b 0x80100F34` | `Flutter_step_area_08_idle` (was `func_80100F34`) | func | Behaviour: The linked area table selects this empty callback at D_8010D12C word 8, D_8010D150 word 8, D_8010D174 word 8, D_8010D198 word 8 (zero-based word offsets). |
| `st1b 0x8010B890` | `Stg_step_tile_cube_state_05_idle` (was `func_8010B890`) | func | Behaviour: The linked tile cube state table selects this empty callback at D_8010EB24 word 5 (zero-based word offsets). |
| `st1b 0x8010B898` | `Stg_step_tile_cube_state_06_idle` (was `func_8010B898`) | func | Behaviour: The linked tile cube state table selects this empty callback at D_8010EB24 word 6 (zero-based word offsets). |

### m7-namepass7 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1b 0x8010B890` | `Stg_idle_tile_cube_5` (was `Stg_step_tile_cube_state_05_idle`) | func | Behaviour. D_8010EB24[5] returns immediately. Its table shares [0] Stg_tile_cube_init, [2] Stg_tile_cube_flatten with st10 D_801148E8. Same eight-byte body as round 1 st10 `Stg_idle_tile_cube_5`. |
| `st1b 0x8010B898` | `Stg_idle_tile_cube_6` (was `Stg_step_tile_cube_state_06_idle`) | func | Behaviour. D_8010EB24[6] returns immediately. Its table shares [0] Stg_tile_cube_init, [2] Stg_tile_cube_flatten with st10 D_801148E8. Same eight-byte body as round 1 st10 `Stg_idle_tile_cube_6`. |
| `st1b 0x8010021C` | `Flutter_idle_scene_row_00` (was `func_8010021C`) | func | Behaviour. The row at D_8010C560 + 4 has header 0xFFFF0000, this callback at +4, then a 0xFF/null end row. st04 D_8010BFD8 and st07 D_80105E1C have the same header and terminator. St04_step_player_message_scene and Title_step_intro_load install those rows and call their +4 handlers. The st1b trigger is unknown. |

### m7-namepass10 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1b 0x8010C574` | `Flutter_scene_dialogue_handlers` (was `D_8010C574`) | data | `Stg_dispatch_f04`, `src/ovl/st1b/flutter_story_scenes.c:244`, calls the indexed handler; linked slots [0] Flutter_begin_scene_dialogue, [1] Flutter_step_scene_dialogue. |
| `st1b 0x8010C608` | `Flutter_pool_20_handler_rows` (was `D_8010C608`) | data | `Stg_install_object_tables`, `src/ovl/st1b/flutter_story_scenes.c:249`, installs the pool dispatch table in scratchpad slot 0x58; main indexes it in src/main/game_states.c:1091. |
| `st1b 0x8010C79C` | `Flutter_pool_40_handler_rows` (was `D_8010C79C`) | data | `Stg_install_object_tables`, `src/ovl/st1b/flutter_story_scenes.c:250`, installs the pool dispatch table in scratchpad slot 0x5C; main indexes it in src/main/game_states.c:1105. |
| `st1b 0x8010C80C` | `Flutter_stage_effect_kind_handlers` (was `D_8010C80C`) | data | `Stg_install_object_tables`, `src/ovl/st1b/flutter_story_scenes.c:252`, installs the pool dispatch table in scratchpad slot 0x64; main indexes it in src/main/game_states.c:1162. |
| `st1b 0x8010C810` | `Flutter_pool_C0_handlers` (was `D_8010C810`) | data | `Stg_install_object_tables`, `src/ovl/st1b/flutter_story_scenes.c:253`, installs the pool dispatch table in scratchpad slot 0x68; main indexes it in src/main/game_states.c:1193. |
| `st1b 0x8010C8C4` | `Flutter_entry_backdrop_layers` (was `D_8010C8C4`) | data | `Stg_entry_setup`, `src/ovl/st1b/flutter_story_scenes.c:278`, passes the current entry’s layer list to Backdrop_load_layers. |
| `st1b 0x8010CB18` | `Flutter_entry_spawn_lists` (was `D_8010CB18`) | data | `Stg_entry_setup`, `src/ovl/st1b/flutter_story_scenes.c:316`, passes the selected spawn list to func_8002EA50 (src/main/model_tables.c:947). |
| `st1b 0x8010CF08` | `Flutter_environment_blocks` (was `D_8010CF08`) | data | `Stg_entry_setup`, `src/ovl/st1b/flutter_story_scenes.c:318`, selects an eight-byte environment block and a forty-byte entry record for Scene_apply_environment. |
| `st1b 0x8010D108` | `Flutter_entry_environment_block_indices` (was `D_8010D108`) | data | `Stg_entry_setup`, `src/ovl/st1b/flutter_story_scenes.c:318`, selects an eight-byte environment block and a forty-byte entry record for Scene_apply_environment. |
| `st1b 0x8010CDA0` | `Flutter_entry_environment_records` (was `D_8010CDA0`) | data | `Stg_entry_setup`, `src/ovl/st1b/flutter_story_scenes.c:318`, selects an eight-byte environment block and a forty-byte entry record for Scene_apply_environment. |
| `st1b 0x8010D950` | `Flutter_area_scene_handlers` (was `D_8010D950`) | data | `Stg_run_area_scene_handler`, `src/ovl/st1b/flutter_story_scenes.c:334`, calls the indexed handler; linked slots [0] Flutter_check_uptown_return_scene, [1] Stg_flag_1FF_set_with_flags_7E2_7E8_slot_1. |
| `st1b 0x8010D204` | `Flutter_area_handler_rows` (was `D_8010D204`) | data | `Stg_run_area_scene_handler`, `src/ovl/st1b/flutter_story_scenes.c:340`, selects a row with the scene byte and calls its area handler. |
| `st1b 0x8010DF58` | `Flutter_near_actor_draw_parameters` (was `D_8010DF58`) | data | `Stg_near_actor_step`, `src/ovl/st1b/near_actor_modes.c:196`, uses near actor draw parameters: shape = D_8010DF58 + actor->f02 * 3;. |
| `st1b 0x8010E4E4` | `Flutter_idle_state_handlers` (was `D_8010E4E4`) | data | `Stg_idle_run`, `src/ovl/st1b/near_actor_modes.c:238`, calls the indexed handler; linked slots [0] Stg_idle_wait_start, [1] Stg_idle_wait. |
| `st1b 0x8010E4F4` | `Flutter_idle_wait_delays` (was `D_8010E4F4`) | data | `Stg_idle_wait_start`, `src/ovl/st1b/near_actor_modes.c:245`, uses idle wait delays: u8 *row = D_8010E4F4[obj->f0E & 3];. |
| `st1b 0x8010E534` | `Flutter_near_mode1_state_handlers` (was `D_8010E534`) | data | `Stg_near_mode1_run`, `src/ovl/st1b/near_actor_modes.c:296`, calls the indexed handler; linked slots [0] Stg_near_mode1_begin, [1] Stg_near_mode1_pick. |
| `st1b 0x8010E5A0` | `Flutter_near_mode1_delays` (was `D_8010E5A0`) | data | `Stg_near_mode1_pick`, `src/ovl/st1b/near_actor_modes.c:321`, uses near mode1 delays: u8 *row = D_8010E5A0[0];. |
| `st1b 0x8010E560` | `Flutter_near_mode1_action_choices` (was `D_8010E560`) | data | `Stg_near_mode1_pick`, `src/ovl/st1b/near_actor_modes.c:322`, uses near mode1 action choices: u8 *idx = D_8010E560 + ((u8)obj->f0D & 0x30);. |
| `st1b 0x8010E5C0` | `Flutter_near_mode1_turn_delays` (was `D_8010E5C0`) | data | `Stg_near_mode1_pick`, `src/ovl/st1b/near_actor_modes.c:349`, uses near mode1 turn delays: row = D_8010E5C0;. |
| `st1b 0x8010E5D0` | `Flutter_near_mode2_state_handlers` (was `D_8010E5D0`) | data | `Stg_near_mode2_run`, `src/ovl/st1b/near_actor_modes.c:517`, calls the indexed handler; linked slots [0] Stg_near_mode2_begin, [1] Stg_near_mode2_pick. |
| `st1b 0x8010E5FC` | `Flutter_near_mode2_delays` (was `D_8010E5FC`) | data | `Stg_near_mode2_pick`, `src/ovl/st1b/near_actor_modes.c:558`, uses near mode2 delays: u8 *countdowns = D_8010E5FC[0];. |
| `st1b 0x8010E5EC` | `Flutter_near_mode2_action_choices` (was `D_8010E5EC`) | data | `Stg_near_mode2_pick`, `src/ovl/st1b/near_actor_modes.c:559`, uses near mode2 action choices: s32 action = D_8010E5EC[rand() & 0xF];. |
| `st1b 0x8010E62C` | `Flutter_wander_state_handlers` (was `D_8010E62C`) | data | `Stg_wander_run`, `src/ovl/st1b/near_actor_modes.c:728`, calls the indexed handler; linked slots [0] Stg_wander_init, [1] Stg_wander_pick. |
| `st1b 0x8010E658` | `Flutter_wander_kind_2A_action_choices` (was `D_8010E658`) | data | `Stg_wander_pick`, `src/ovl/st1b/near_actor_modes.c:772`, uses wander kind 2A action choices: row = D_8010E658;. |
| `st1b 0x8010E678` | `Flutter_wander_kind_2A_fast_walk_choices` (was `D_8010E678`) | data | `Stg_wander_pick`, `src/ovl/st1b/near_actor_modes.c:773`, uses wander kind 2A fast walk choices: away = D_8010E678;. |
| `st1b 0x8010E688` | `Flutter_wander_delays` (was `D_8010E688`) | data | `Stg_wander_pick`, `src/ovl/st1b/near_actor_modes.c:774`, uses wander delays: wait = D_8010E688; . |
| `st1b 0x8010E648` | `Flutter_wander_action_choices` (was `D_8010E648`) | data | `Stg_wander_pick`, `src/ovl/st1b/near_actor_modes.c:776`, uses wander action choices: row = D_8010E648;. |
| `st1b 0x8010E668` | `Flutter_wander_fast_walk_choices` (was `D_8010E668`) | data | `Stg_wander_pick`, `src/ovl/st1b/near_actor_modes.c:777`, uses wander fast walk choices: away = D_8010E668;. |
| `st1b 0x8010E698` | `Flutter_near_mode4_step_handlers` (was `D_8010E698`) | data | `Stg_near_mode4_run`, `src/ovl/st1b/near_actor_modes.c:961`, calls the indexed handler; linked slots [0] Stg_near_mode4_face_begin, [1] Stg_near_mode4_face_track. |
| `st1b 0x8010E6A8` | `Flutter_near_mode5_step_handlers` (was `D_8010E6A8`) | data | `Stg_near_mode5_run`, `src/ovl/st1b/near_actor_modes.c:1095`, calls the indexed handler; linked slots [0] Stg_near_mode5_face_begin, [1] Stg_near_mode5_face_track. |
| `st1b 0x8010E6B4` | `Flutter_near_mode6_step_handlers` (was `D_8010E6B4`) | data | `Stg_near_mode6_run`, `src/ovl/st1b/near_actor_modes.c:1174`, calls the indexed handler; linked slots [0] Stg_near_mode6_begin, [1] Stg_near_mode4_face_track. |
| `st1b 0x8010E6CC` | `Flutter_near_mode7_step_handlers` (was `D_8010E6CC`) | data | `Stg_near_mode7_run`, `src/ovl/st1b/near_actor_modes.c:1254`, calls the indexed handler; linked slots [0] Stg_near_mode7_camera_begin, [1] Stg_near_mode7_request_post. |
| `st1b 0x8010E6E0` | `Flutter_near_mode8_step_handlers` (was `D_8010E6E0`) | data | `Stg_near_mode8_run`, `src/ovl/st1b/near_actor_modes.c:1354`, calls the indexed handler; linked slots [0] Stg_near_mode8_face_begin, [1] Stg_near_mode8_face_track. |
| `st1b 0x8010E438` | `Flutter_near_walk_speeds` (was `D_8010E438`) | data | `Stg_near_move_speed`, `src/ovl/st1b/near_actor_modes.c:1490`, uses near walk speeds: return D_8010E438[obj->f02];. |
| `st1b 0x8010E6EC` | `Flutter_group_actor_handlers` (was `D_8010E6EC`) | data | `Flutter_step_group_actor_animation`, `src/ovl/st1b/near_actor_modes.c:1530`, calls the indexed handler; linked slots [0] Flutter_init_bobbing_actor, [1] Flutter_step_bobbing_actor. |
| `st1b 0x8010E6F8` | `Flutter_group_actor_mode_handlers` (was `D_8010E6F8`) | data | `Stg_actor_run_step_and_animate_a`, `src/ovl/st1b/near_actor_modes.c:1631`, calls the indexed handler; linked slots [0] Stg_step_sine_height, [1] Flutter_step_group_actor_vertical_drop. |
| `st1b 0x8010E708` | `Flutter_npc_rise_away_handlers` (was `D_8010E708`) | data | `Stg_npc_rise_away_run`, `src/ovl/st1b/npcs_and_scene_anims.c:390`, calls the indexed handler; linked slots [0] Stg_npc_rise_away_init, [1] Stg_npc_rise_away_step. |
| `st1b 0x8010E71C` | `Flutter_linked_actor_animation_handlers` (was `D_8010E71C`) | data | `Stg_actor_run_step_and_animate_b`, `src/ovl/st1b/npcs_and_scene_anims.c:477`, calls the indexed handler; linked slots [0] Stg_start_animation_1_a, [1] Flutter_step_linked_actor_anim_08. |
| `st1b 0x8010E768` | `Flutter_scene_actor_cue_handlers` (was `D_8010E768`) | data | `Flutter_step_scene_actor_cue`, `src/ovl/st1b/npcs_and_scene_anims.c:575`, calls the indexed handler; linked slots [0] Stg_scene_start_animation_15_a, [1] Stg_scene_start_animation_16_a. |
| `st1b 0x8010E788` | `Flutter_facing_dialogue_actor_handlers` (was `D_8010E788`) | data | `Flutter_update_facing_dialogue_actor`, `src/ovl/st1b/npcs_and_scene_anims.c:607`, calls the indexed handler; linked slots [0] Flutter_init_facing_dialogue_actor, [1] Flutter_step_facing_dialogue. |
| `st1b 0x8010E794` | `Flutter_scene_animation_handlers` (was `D_8010E794`) | data | `Stg_actor_run_step_and_animate_c`, `src/ovl/st1b/facing_dialogue.c:186`, calls the indexed handler; linked slots [0] Stg_start_animation_14, [1] Stg_scene_start_animation_15_b. |
| `st1b 0x8010E7C0` | `Flutter_leash_obj_handlers` (was `D_8010E7C0`) | data | `Stg_leash_obj_run`, `src/ovl/st1b/leash_obj.c:124`, calls the indexed handler; linked slots [0] Stg_leash_obj_init, [1] Stg_leash_obj_wander. |
| `st1b 0x8010E7E0` | `Flutter_walker_handlers` (was `D_8010E7E0`) | data | `Stg_walker_run`, `src/ovl/st1b/leash_obj.c:277`, calls the indexed handler; linked slots [0] Stg_walker_init, [1] Stg_walker_step. |
| `st1b 0x8010E8E0` | `Flutter_scheduled_animation_handlers` (was `D_8010E8E0`) | data | `Stg_step_scheduled_animation`, `src/ovl/st1b/walker_talk_actor.c:656`, calls the indexed handler; linked slots [0] Stg_start_animation_10, [1] Stg_start_animation_11. |
| `st1b 0x8010E8FC` | `Flutter_talk_actor_handlers` (was `D_8010E8FC`) | data | `Flutter_update_talk_actor`, `src/ovl/st1b/walker_talk_actor.c:677`, calls the indexed handler; linked slots [0] Flutter_init_talk_actor, [1] Flutter_step_talk_actor. |
| `st1b 0x8010E908` | `Flutter_talk_actor_mode_handlers` (was `D_8010E908`) | data | `Flutter_step_talk_actor`, `src/ovl/st1b/walker_talk_actor.c:726`, calls the indexed handler; linked slots [0] Stg_dispatch_state, [1] Flutter_run_talk_actor_state. |
| `st1b 0x8010E910` | `Flutter_idle_timer_handlers` (was `D_8010E910`) | data | `Stg_dispatch_state`, `src/ovl/st1b/walker_talk_actor.c:749`, calls the indexed handler; linked slots [0] Flutter_set_actor_idle_timer, [1] Flutter_count_actor_idle_timer. |
| `st1b 0x8010E92C` | `Flutter_talk_actor_state_handlers` (was `D_8010E92C`) | data | `Flutter_run_talk_actor_state`, `src/ovl/st1b/walker_talk_actor.c:807`, calls the indexed handler; linked slots [0] Flutter_begin_actor_talk_turn, [1] Flutter_step_talk_actor_turn. |
| `st1b 0x8010EA40` | `Flutter_walk_animation_mode_handlers` (was `D_8010EA40`) | data | `Stg_step_scheduled_animation_b`, `src/ovl/st1b/route_actor.c:72`, calls the indexed handler; linked slots [0] Stg_start_animation_1_b, [1] Flutter_step_actor_walk_anim_02. |
| `st1b 0x8010EA5C` | `Flutter_route_and_facing_actor_kinds` (was `D_8010EA5C`) | data | `Stg_dispatch_subtype`, `src/ovl/st1b/route_actor.c:101`, calls the indexed handler; linked slots [0] Stg_route_actor_run, [1] Stg_facing_actor_run. |
| `st1b 0x8010EA64` | `Flutter_route_actor_handlers` (was `D_8010EA64`) | data | `Stg_route_actor_run`, `src/ovl/st1b/route_actor.c:112`, calls the indexed handler; linked slots [0] Stg_route_actor_init, [1] Stg_route_actor_step. |
| `st1b 0x8010EA74` | `Flutter_route_actor_mode_handlers` (was `D_8010EA74`) | data | `Stg_route_actor_step`, `src/ovl/st1b/route_actor.c:175`, calls the indexed handler; linked slots [0] Stg_route_aim_point, [1] Stg_route_walk_to_point. |
| `st1b 0x8010EA88` | `Flutter_facing_actor_handlers` (was `D_8010EA88`) | data | `Stg_facing_actor_run`, `src/ovl/st1b/route_tiles_refill.c:243`, calls the indexed handler; linked slots [0] Stg_facing_actor_init, [1] Stg_facing_check. |
| `st1b 0x8010EB24` | `Flutter_tile_cube_handlers` (was `D_8010EB24`) | data | `Stg_dispatch_tile_cube_state`, `src/ovl/st1b/route_tiles_refill.c:436`, calls the indexed handler; linked slots [0] Stg_tile_cube_init, [1] Stg_tile_cube_wait_event_set. |
| `st1b 0x80113E48` | `St1b_five_tile_animation_handlers` (was `D_80113E48`) | data | `St1b_dispatch_five_tile_animation`, `src/ovl/st1b/route_tiles_refill.c:793`, calls the indexed handler; linked slots [0] Stg_five_tile_anim_init, [1] Stg_five_tile_anim_step. |
| `st1b 0x80113E50` | `St1b_life_refill_handlers` (was `D_80113E50`) | data | `St1b_dispatch_life_refill`, `src/ovl/st1b/route_tiles_refill.c:857`, calls the indexed handler; linked slots [0] Stg_set_mode_1, [1] Stg_life_refill_wait_flag. |
| `st1b 0x8010C580` | `Flutter_pool_20_kind_05_subhandlers` (was `D_8010C580`) | data | `Stg_install_object_tables`, `src/ovl/st1b/flutter_story_scenes.c:249`, installs the pool 20 table; row at kind 05, subkind 0, points to Stg_near_actor_run; Actor_step_pool_20 performs both lookups. |
| `st1b 0x8010C584` | `Flutter_pool_20_kind_0A_subhandlers` (was `D_8010C584`) | data | `Stg_install_object_tables`, `src/ovl/st1b/flutter_story_scenes.c:249`, installs the pool 20 table; row at kind 0A, subkind 0, points to Stg_init_and_run_object; Actor_step_pool_20 performs both lookups. |
| `st1b 0x8010C5A8` | `Flutter_pool_20_kind_10_subhandlers` (was `D_8010C5A8`) | data | `Stg_install_object_tables`, `src/ovl/st1b/flutter_story_scenes.c:249`, installs the pool 20 table; row at kind 10, subkind 0, points to Stg_actor_slot_run; Actor_step_pool_20 performs both lookups. |
| `st1b 0x8010C5AC` | `Flutter_pool_20_kind_11_subhandlers` (was `D_8010C5AC`) | data | `Stg_install_object_tables`, `src/ovl/st1b/flutter_story_scenes.c:249`, installs the pool 20 table; row at kind 11, subkind 0, points to Stg_init_and_run_object_b; Actor_step_pool_20 performs both lookups. |
| `st1b 0x8010C5B4` | `Flutter_pool_20_kind_13_subhandlers` (was `D_8010C5B4`) | data | `Stg_install_object_tables`, `src/ovl/st1b/flutter_story_scenes.c:249`, installs the pool 20 table; row at kind 13, subkind 0, points to Stg_near_actor_run; Actor_step_pool_20 performs both lookups. |
| `st1b 0x8010C5B8` | `Flutter_pool_20_kind_14_subhandlers` (was `D_8010C5B8`) | data | `Stg_install_object_tables`, `src/ovl/st1b/flutter_story_scenes.c:249`, installs the pool 20 table; row at kind 14, subkind 0, points to St1b_step_scene_cue_actor; Actor_step_pool_20 performs both lookups. |
| `st1b 0x8010C5C0` | `Flutter_pool_20_kind_25_subhandlers` (was `D_8010C5C0`) | data | `Stg_install_object_tables`, `src/ovl/st1b/flutter_story_scenes.c:249`, installs the pool 20 table; row at kind 25, subkind 0, points to St1b_step_animated_actor_model; Actor_step_pool_20 performs both lookups. |
| `st1b 0x8010C5D8` | `Flutter_pool_20_kind_2D_subhandlers` (was `D_8010C5D8`) | data | `Stg_install_object_tables`, `src/ovl/st1b/flutter_story_scenes.c:249`, installs the pool 20 table; row at kind 2D, subkind 0, points to Stg_near_actor_run; Actor_step_pool_20 performs both lookups. |
| `st1b 0x8010C5DC` | `Flutter_pool_20_kind_30_subhandlers` (was `D_8010C5DC`) | data | `Stg_install_object_tables`, `src/ovl/st1b/flutter_story_scenes.c:249`, installs the pool 20 table; row at kind 30, subkind 0, points to Stg_near_actor_run; Actor_step_pool_20 performs both lookups. |
| `st1b 0x8010C5E0` | `Flutter_pool_20_kind_39_subhandlers` (was `D_8010C5E0`) | data | `Stg_install_object_tables`, `src/ovl/st1b/flutter_story_scenes.c:249`, installs the pool 20 table; row at kind 39, subkind 0, points to Stg_near_actor_run; Actor_step_pool_20 performs both lookups. |
| `st1b 0x8010C5E8` | `Flutter_pool_20_kind_44_subhandlers` (was `D_8010C5E8`) | data | `Stg_install_object_tables`, `src/ovl/st1b/flutter_story_scenes.c:249`, installs the pool 20 table; row at kind 44, subkind 0, points to Stg_near_actor_run; Actor_step_pool_20 performs both lookups. |
| `st1b 0x8010C5EC` | `Flutter_pool_20_kind_45_subhandlers` (was `D_8010C5EC`) | data | `Stg_install_object_tables`, `src/ovl/st1b/flutter_story_scenes.c:249`, installs the pool 20 table; row at kind 45, subkind 0, points to Stg_near_actor_run; Actor_step_pool_20 performs both lookups. |
| `st1b 0x8010C5F0` | `Flutter_pool_20_kind_49_subhandlers` (was `D_8010C5F0`) | data | `Stg_install_object_tables`, `src/ovl/st1b/flutter_story_scenes.c:249`, installs the pool 20 table; row at kind 49, subkind 0, points to Stg_near_actor_run; Actor_step_pool_20 performs both lookups. |
| `st1b 0x8010C5F4` | `Flutter_pool_20_kind_4E_subhandlers` (was `D_8010C5F4`) | data | `Stg_install_object_tables`, `src/ovl/st1b/flutter_story_scenes.c:249`, installs the pool 20 table; row at kind 4E, subkind 0, points to Stg_leash_obj_run; Actor_step_pool_20 performs both lookups. |
| `st1b 0x8010C5F8` | `Flutter_pool_20_kind_62_subhandlers` (was `D_8010C5F8`) | data | `Stg_install_object_tables`, `src/ovl/st1b/flutter_story_scenes.c:249`, installs the pool 20 table; row at kind 62, subkind 0, points to Stg_walker_run; Actor_step_pool_20 performs both lookups. |
| `st1b 0x8010C5FC` | `Flutter_pool_40_kind_05_subhandlers` (was `D_8010C5FC`) | data | `Stg_install_object_tables`, `src/ovl/st1b/flutter_story_scenes.c:250`, installs the pool 40 table; row at kind 05, subkind 0, points to St1b_step_vertex_cue_actor; Actor_step_pool_40 performs both lookups. |
| `st1b 0x8010C600` | `Flutter_pool_40_kind_06_subhandlers` (was `D_8010C600`) | data | `Stg_install_object_tables`, `src/ovl/st1b/flutter_story_scenes.c:250`, installs the pool 40 table; row at kind 06, subkind 0, points to Stg_track_actor_frame_update; Actor_step_pool_40 performs both lookups. |
| `st1b 0x8010DAA0` | `Flutter_area_lock_ids` (was `D_8010DAA0`) | data | `Stg_entry_finish_tracking_and_flags`, `src/ovl/st1b/flutter_story_scenes.c:326`, passes the ids to Scene_apply_area_lock_rows (src/main/scene_script.c:274). |
| `st1b 0x8010DAA8` | `Flutter_area_lock_flag_rows` (was `D_8010DAA8`) | data | `Stg_entry_finish_tracking_and_flags`, `src/ovl/st1b/flutter_story_scenes.c:326`, passes the flag rows to Scene_apply_area_lock_rows (src/main/scene_script.c:274). |
| `st1b 0x8010D940` | `Flutter_story_area_1_spawns` (was `D_8010D940`) | data | `Flutter_step_area_1_story`, `src/ovl/st1b/flutter_story_scenes.c:364`, passes the list to Scene_spawn_list during area setup. |
| `st1b 0x8010D948` | `Flutter_story_area_2_spawns` (was `D_8010D948`) | data | `Flutter_setup_story_area_2`, `src/ovl/st1b/flutter_story_scenes.c:385`, passes the list to Scene_spawn_list during area setup. |
| `st1b 0x8010D900` | `Flutter_scene_07_area_02_spawns` (was `D_8010D900`) | data | `St1b_spawn_list_set_FF_D12C_2`, `src/ovl/st1b/flutter_story_scenes.c:446`, scene handler row 7, area slot 2, calls Scene_spawn_list with this list. |
| `st1b 0x8010D920` | `Flutter_scene_07_area_05_spawns` (was `D_8010D920`) | data | `Flutter_setup_area_6_scene`, `src/ovl/st1b/flutter_story_scenes.c:463`, scene handler row 7, area slot 5, calls Scene_spawn_list with this list. |
| `st1b 0x8010D928` | `Flutter_scene_07_area_07_spawns` (was `D_8010D928`) | data | `St1b_spawn_list_set_FF_D12C_7`, `src/ovl/st1b/flutter_story_scenes.c:472`, scene handler row 7, area slot 7, calls Scene_spawn_list with this list. |
| `st1b 0x8010D8C8` | `Flutter_scene_07_area_08_spawns` (was `D_8010D8C8`) | data | `St1b_spawn_list_set_FF_D150_0`, `src/ovl/st1b/flutter_story_scenes.c:484`, scene handler row 7, area slot 8, calls Scene_spawn_list with this list. |
| `st1b 0x8010D8E8` | `Flutter_scene_08_area_01_spawns` (was `D_8010D8E8`) | data | `St1b_spawn_list_set_FF_D150_1`, `src/ovl/st1b/flutter_story_scenes.c:492`, scene handler row 8, area slot 1, calls Scene_spawn_list with this list. |
| `st1b 0x8010D908` | `Flutter_scene_08_area_02_spawns` (was `D_8010D908`) | data | `St1b_spawn_list_set_FF_D150_2`, `src/ovl/st1b/flutter_story_scenes.c:500`, scene handler row 8, area slot 2, calls Scene_spawn_list with this list. |
| `st1b 0x8010D8D0` | `Flutter_scene_09_area_00_spawns` (was `D_8010D8D0`) | data | `St1b_spawn_list_set_FF_D174_0`, `src/ovl/st1b/flutter_story_scenes.c:508`, scene handler row 9, area slot 0, calls Scene_spawn_list with this list. |
| `st1b 0x8010D910` | `Flutter_scene_09_area_02_spawns` (was `D_8010D910`) | data | `St1b_spawn_list_set_FF_D174_2`, `src/ovl/st1b/flutter_story_scenes.c:524`, scene handler row 9, area slot 2, calls Scene_spawn_list with this list. |
| `st1b 0x8010D8D8` | `Flutter_scene_0A_area_00_spawns` (was `D_8010D8D8`) | data | `St1b_spawn_list_set_FF_D198_0`, `src/ovl/st1b/flutter_story_scenes.c:548`, scene handler row 10, area slot 0, calls Scene_spawn_list with this list. |
| `st1b 0x8010D8F8` | `Flutter_scene_0A_area_01_spawns` (was `D_8010D8F8`) | data | `St1b_spawn_list_set_FF_D198_1`, `src/ovl/st1b/flutter_story_scenes.c:556`, scene handler row 10, area slot 1, calls Scene_spawn_list with this list. |
| `st1b 0x8010D918` | `Flutter_scene_0A_area_02_spawns` (was `D_8010D918`) | data | `St1b_spawn_list_set_FF_D198_2`, `src/ovl/st1b/flutter_story_scenes.c:564`, scene handler row 10, area slot 2, calls Scene_spawn_list with this list. |
| `st1b 0x8010D974` | `Flutter_timed_spawn_records` (was `D_8010D974`) | data | `Flutter_check_uptown_return_scene`, `src/ovl/st1b/flutter_story_scenes.c:580`, selects twenty-byte spawn records by base and iteration index. |
| `st1b 0x8010DA8C` | `Flutter_entry_7_flag_249_spawn` (was `D_8010DA8C`) | data | `Flutter_check_entry_7_story`, `src/ovl/st1b/flutter_story_scenes.c:627`, queues the spawn before setting flag 0x249. |
| `st1b 0x8010D988` | `Flutter_entry_7_flag_239_spawn` (was `D_8010D988`) | data | `Flutter_check_entry_7_story`, `src/ovl/st1b/flutter_story_scenes.c:632`, queues the spawn after setting flag 0x239. |
| `st1b 0x8010DB0C` | `Flutter_entry_8_timed_spawn_counts` (was `D_8010DB0C`) | data | `Stg_advance_flags_23A_23B_by_timer_and_spawn`, `src/ovl/st1b/flutter_story_scenes.c:705`, selects the count by the two-bit timer state for entry 8. |
| `st1b 0x8010DB08` | `Flutter_timed_spawn_counts` (was `D_8010DB08`) | data | `Stg_advance_flags_23A_23B_by_timer_and_spawn`, `src/ovl/st1b/flutter_story_scenes.c:708`, selects the count by the two-bit timer state for the default entries. |
| `st1b 0x8010DD68` | `Flutter_post_maingate_script` (was `D_8010DD68`) | data | `Stg_start_scene_script_and_spawn_7`, `src/ovl/st1b/flutter_story_scenes.c:1018`, passes the first record to Scene_start_script. |
| `st1b 0x8010DB10` | `Flutter_post_maingate_script_stop_word` (was `D_8010DB10`) | data | `Stg_start_scene_script_and_spawn_7`, `src/ovl/st1b/flutter_story_scenes.c:1018`, passes the stop word to Scene_start_script. |
| `st1b 0x8010DCF0` | `Flutter_post_maingate_spawn_records` (was `D_8010DCF0`) | data | `Stg_start_scene_script_and_spawn_7`, `src/ovl/st1b/flutter_story_scenes.c:1019`, passes successive twenty-byte entries to Scene_spawn_record. |
| `st1b 0x8010DF28` | `Flutter_ending_departure_script` (was `D_8010DF28`) | data | `Flutter_begin_ending_departure`, `src/ovl/st1b/flutter_story_scenes.c:1274`, passes the first record to Scene_start_script. |
| `st1b 0x8010DDC8` | `Flutter_ending_departure_stop_word` (was `D_8010DDC8`) | data | `Flutter_begin_ending_departure`, `src/ovl/st1b/flutter_story_scenes.c:1274`, passes the stop word to Scene_start_script. |
| `st1b 0x8010DEB0` | `Flutter_ending_departure_spawn_records` (was `D_8010DEB0`) | data | `Flutter_begin_ending_departure`, `src/ovl/st1b/flutter_story_scenes.c:1275`, passes successive twenty-byte entries to Scene_spawn_record. |
| `st1b 0x80113E64` | `Flutter_talk_camera_target` (was `D_80113E64`) | data | `Stg_talk_npc_wait_select`, `src/ovl/st1b/npcs_and_scene_anims.c:332`, passes the actor-derived position to Camera_move_start_scene_hold. |
| `st1b 0x8010E7B0` | `Flutter_talk_object_states` (was `D_8010E7B0`) | data | `Stg_state_dispatch_frame_update`, `src/ovl/st1b/facing_dialogue.c:207`, calls the state slot whose linked target is Stg_talk_object_step. |
| `st1b 0x80113E74` | `Flutter_second_talk_camera_target` (was `D_80113E74`) | data | `Stg_talk_npc_wait_select_b`, `src/ovl/st1b/leash_obj.c:109`, passes the second talk actor’s position to Camera_move_start_scene_hold. |
| `st1b 0x80113E94` | `Flutter_slot5_pair_10_script_cursor` (was `D_80113E94`) | data | `Stg_step_slot5_vertex_scripts`, `src/ovl/st1b/walker_talk_actor.c:535`, reads the script duration through this cursor and advances it by four bytes per entry. |
| `st1b 0x80113E98` | `Flutter_slot5_pair_10_elapsed_ticks` (was `D_80113E98`) | data | `Stg_step_slot5_vertex_scripts`, `src/ovl/st1b/walker_talk_actor.c:543`, increments elapsed ticks through this address until they reach the entry duration. |
| `st1b 0x80113E9C` | `Flutter_slot5_pair_12_script_cursor` (was `D_80113E9C`) | data | `Stg_step_slot5_vertex_scripts`, `src/ovl/st1b/walker_talk_actor.c:553`, reads the script duration through this cursor and advances it by four bytes per entry. |
| `st1b 0x80113EA0` | `Flutter_slot5_pair_12_elapsed_ticks` (was `D_80113EA0`) | data | `Stg_step_slot5_vertex_scripts`, `src/ovl/st1b/walker_talk_actor.c:561`, increments elapsed ticks through this address until they reach the entry duration. |
| `st1b 0x8010E864` | `Flutter_slot5_pair_10_scripts` (was `D_8010E864`) | data | `Stg_trigger_slot5_vertex_scripts`, `src/ovl/st1b/walker_talk_actor.c:581`, the cue index selects the vertex script installed into the matching pair cursor. |
| `st1b 0x8010E870` | `Flutter_slot5_pair_12_scripts` (was `D_8010E870`) | data | `Stg_trigger_slot5_vertex_scripts`, `src/ovl/st1b/walker_talk_actor.c:587`, the cue index selects the vertex script installed into the matching pair cursor. |
| `st1b 0x80113EA8` | `Flutter_slot5_pair_12_cue_cursor` (was `D_80113EA8`) | data | `Stg_trigger_slot5_vertex_scripts`, `src/ovl/st1b/walker_talk_actor.c:589`, advances to the next six-byte cue after both scene keys match. |
| `st1b 0x8010E87C` | `Flutter_slot5_pair_10_scene_48_cues` (was `D_8010E87C`) | data | `Flutter_init_actor_vertex_cues`, `src/ovl/st1b/walker_talk_actor.c:606`, initializes the cue cursor for this vertex pair. |
| `st1b 0x8010E89C` | `Flutter_slot5_pair_12_scene_48_cues` (was `D_8010E89C`) | data | `Flutter_init_actor_vertex_cues`, `src/ovl/st1b/walker_talk_actor.c:607`, initializes the cue cursor for this vertex pair. |
| `st1b 0x8010E8C0` | `Flutter_slot5_pair_10_default_cues` (was `D_8010E8C0`) | data | `Flutter_init_actor_vertex_cues`, `src/ovl/st1b/walker_talk_actor.c:609`, initializes the cue cursor for this vertex pair. |
| `st1b 0x8010E8CC` | `Flutter_slot5_pair_12_default_cues` (was `D_8010E8CC`) | data | `Flutter_init_actor_vertex_cues`, `src/ovl/st1b/walker_talk_actor.c:610`, initializes the cue cursor for this vertex pair. |
| `st1b 0x8010E91C` | `Flutter_talk_actor_idle_delays` (was `D_8010E91C`) | data | `Flutter_set_actor_idle_timer`, `src/ovl/st1b/walker_talk_actor.c:778`, loads the indexed delay into the talk actor idle timer. |
| `st1b 0x80113EAC` | `Flutter_slot6_pair_10_script_cursor` (was `D_80113EAC`) | data | `Stg_step_slot6_vertex_scripts`, `src/ovl/st1b/walker_talk_actor.c:923`, reads the script duration through this cursor and advances it by four bytes per entry. |
| `st1b 0x80113EB8` | `Flutter_slot6_pair_12_elapsed_ticks` (was `D_80113EB8`) | data | `Stg_step_slot6_vertex_scripts`, `src/ovl/st1b/walker_talk_actor.c:949`, increments elapsed ticks through this address until they reach the entry duration. |
| `st1b 0x8010E990` | `Flutter_slot6_pair_10_scripts` (was `D_8010E990`) | data | `Stg_trigger_slot6_vertex_scripts`, `src/ovl/st1b/walker_talk_actor.c:969`, the cue index selects the vertex script installed into the matching pair cursor. |
| `st1b 0x80113EBC` | `Flutter_slot6_pair_10_cue_cursor` (was `D_80113EBC`) | data | `Stg_trigger_slot6_vertex_scripts`, `src/ovl/st1b/walker_talk_actor.c:971`, advances to the next six-byte cue after both scene keys match. |
| `st1b 0x8010E9A0` | `Flutter_slot6_pair_12_scripts` (was `D_8010E9A0`) | data | `Stg_trigger_slot6_vertex_scripts`, `src/ovl/st1b/walker_talk_actor.c:975`, the cue index selects the vertex script installed into the matching pair cursor. |
| `st1b 0x80113EC0` | `Flutter_slot6_pair_12_cue_cursor` (was `D_80113EC0`) | data | `Stg_trigger_slot6_vertex_scripts`, `src/ovl/st1b/walker_talk_actor.c:977`, advances to the next six-byte cue after both scene keys match. |
| `st1b 0x8010E9B0` | `Flutter_slot6_pair_10_scene_48_cues` (was `D_8010E9B0`) | data | `Flutter_init_scene_animation_tracks`, `src/ovl/st1b/walker_talk_actor.c:992`, initializes the cue cursor for this vertex pair. |
| `st1b 0x8010E9D0` | `Flutter_slot6_pair_12_scene_48_cues` (was `D_8010E9D0`) | data | `Flutter_init_scene_animation_tracks`, `src/ovl/st1b/walker_talk_actor.c:993`, initializes the cue cursor for this vertex pair. |
| `st1b 0x8010EA14` | `Flutter_slot6_pair_10_default_cues` (was `D_8010EA14`) | data | `Flutter_init_scene_animation_tracks`, `src/ovl/st1b/walker_talk_actor.c:995`, initializes the cue cursor for this vertex pair. |
| `st1b 0x8010EA28` | `Flutter_slot6_pair_12_default_cues` (was `D_8010EA28`) | data | `Flutter_init_scene_animation_tracks`, `src/ovl/st1b/walker_talk_actor.c:996`, initializes the cue cursor for this vertex pair. |
| `st1b 0x8010EA98` | `Flutter_route_points` (was `D_8010EA98`) | data | `Stg_route_aim_point`, `src/ovl/st1b/route_actor.c:254`, measures distance and bearing between eight-byte route points. |
| `st1b 0x8010EB40` | `Flutter_tile_vertex_0_v_offsets` (was `D_8010EB40`) | data | `Stg_tile_cube_flatten`, `src/ovl/st1b/route_tiles_refill.c:542`, subtracts the per-quad offset from this vertex V byte. |
| `st1b 0x8010EB41` | `Flutter_tile_vertex_1_v_offsets` (was `D_8010EB41`) | data | `Stg_tile_cube_flatten`, `src/ovl/st1b/route_tiles_refill.c:544`, subtracts the per-quad offset from this vertex V byte. |
| `st1b 0x8010EB42` | `Flutter_tile_vertex_2_v_offsets` (was `D_8010EB42`) | data | `Stg_tile_cube_flatten`, `src/ovl/st1b/route_tiles_refill.c:546`, subtracts the per-quad offset from this vertex V byte. |
| `st1b 0x8010EB43` | `Flutter_tile_vertex_3_v_offsets` (was `D_8010EB43`) | data | `Stg_tile_cube_flatten`, `src/ovl/st1b/route_tiles_refill.c:547`, subtracts the per-quad offset from this vertex V byte. |
| `st1b 0x80113CD0` | `Flutter_tile_variant_state_rows` (was `D_80113CD0`) | data | `Stg_variant_state_dispatch`, `src/ovl/st1b/route_tiles_refill.c:621`, selects a handler row by variant, then calls the state entry. |
| `st1b 0x80113BF0` | `Flutter_tile_script_node_keys` (was `D_80113BF0`) | data | `Stg_tile_script_init`, `src/ovl/st1b/route_tiles_refill.c:630`, resolves the selected HED node key with func_8003AC24. |
| `st1b 0x80113D01` | `Flutter_tile_strip_0_ticks` (was `D_80113D01`) | data | `Stg_five_tile_anim_init`, `src/ovl/st1b/route_tiles_refill.c:812`, seeds the strip countdown from the duration byte in its first frame record. |
| `st1b 0x80113D3B` | `Flutter_tile_strip_1_ticks` (was `D_80113D3B`) | data | `Stg_five_tile_anim_init`, `src/ovl/st1b/route_tiles_refill.c:813`, seeds the strip countdown from the duration byte in its first frame record. |
| `st1b 0x80113D75` | `Flutter_tile_strip_2_ticks` (was `D_80113D75`) | data | `Stg_five_tile_anim_init`, `src/ovl/st1b/route_tiles_refill.c:814`, seeds the strip countdown from the duration byte in its first frame record. |
| `st1b 0x80113DAF` | `Flutter_tile_strip_3_ticks` (was `D_80113DAF`) | data | `Stg_five_tile_anim_init`, `src/ovl/st1b/route_tiles_refill.c:815`, seeds the strip countdown from the duration byte in its first frame record. |
| `st1b 0x80113DE9` | `Flutter_tile_strip_4_ticks` (was `D_80113DE9`) | data | `Stg_five_tile_anim_init`, `src/ovl/st1b/route_tiles_refill.c:816`, seeds the strip countdown from the duration byte in its first frame record. |
| `st1b 0x80113D00` | `Flutter_tile_strip_frames` (was `D_80113D00`) | data | `Stg_five_tile_anim_step`, `src/ovl/st1b/route_tiles_refill.c:838`, selects the frame by strip and animation index. |
| `st1b 0x80113E40` | `Flutter_tile_strip_node_indices` (was `D_80113E40`) | data | `Stg_five_tile_anim_step`, `src/ovl/st1b/route_tiles_refill.c:842`, selects the node passed to Stage_node_pair_read. |
| `st1b 0x80113E38` | `Flutter_tile_strip_rows` (was `D_80113E38`) | data | `Stg_five_tile_anim_step`, `src/ovl/st1b/route_tiles_refill.c:843`, selects the same UV row for reading and writing. |
| `st1b 0x80113E24` | `Flutter_tile_strip_u_bases` (was `D_80113E24`) | data | `Stg_five_tile_anim_step`, `src/ovl/st1b/route_tiles_refill.c:844`, adds the selected frame offset to each vertex U byte. |
| `st1b 0x80113E5C` | `Flutter_stage16_exit_flags` (was `D_80113E5C`) | data | `Stg_step_exit_to_stage16_on_scene_flag`, `src/ovl/st1b/route_tiles_refill.c:962`, tests the entry flag before requesting the stage 0x16 transition. |
| `st1b 0x8010E724` | `Flutter_animated_scene_cues` (was `D_8010E724`) | data | `Flutter_step_scene_actor_cue`, `src/ovl/st1b/npcs_and_scene_anims.c:581`, indexes a 32-frame cue row by cue selector and frame. |
| `st1b 0x8010E764` | `Flutter_static_scene_cues` (was `D_8010E764`) | data | `Flutter_step_scene_actor_cue`, `src/ovl/st1b/npcs_and_scene_anims.c:589`, selects the static cue value when cue animation is disabled. |
| `st1b 0x8010E7D0` | `Flutter_ground_height_jitter` (was `D_8010E7D0`) | data | `Stg_leash_obj_hover`, `src/ovl/st1b/leash_obj.c:242`, loads one of eight offsets for the ground-height adjustment. |
| `st1b 0x8010EA90` | `Flutter_route_segment_origins` (was `D_8010EA90`) | data | `Stg_route_point_event`, `src/ovl/st1b/route_tiles_refill.c:128`, measures the distance from this selected point to the point two entries ahead. |
| `st1b 0x8010EAA0` | `Flutter_route_segment_targets` (was `D_8010EAA0`) | data | `Stg_route_curve_to_point`, `src/ovl/st1b/route_tiles_refill.c:189`, measures distance from the actor position to the selected target point. |
| `st1b 0x80113CAC` | `Flutter_tile_scripts` (was `D_80113CAC`) | data | `Stg_tile_script_step`, `src/ovl/st1b/route_tiles_refill.c:718`, selects a script of duration and tile index byte pairs. |
| `st1b 0x80113CFC` | `Flutter_tile_script_pair_indices` (was `D_80113CFC`) | data | `Stg_tile_script_step`, `src/ovl/st1b/route_tiles_refill.c:720`, selects the node pair for the replacement UV row. |
| `st1b 0x80113BFC` | `Flutter_tile_script_uv_rows` (was `D_80113BFC`) | data | `Stg_tile_script_step`, `src/ovl/st1b/route_tiles_refill.c:735`, copies the UV bytes indexed by the current tile into the node pair. |

#### Proposals held in m7-namepass10 r1

| Address | Proposed data name | Reader and reason held |
|---|---|---|
| D_8010C7B8 | Flutter_pool_60_handlers | Stg_install_object_tables at src/ovl/st1b/flutter_story_scenes.c:251. same address spelling in st0c, st0d (cross-overlay proposal). |
| D_8010C884 | Flutter_pool_E0_handlers | Stg_install_object_tables at src/ovl/st1b/flutter_story_scenes.c:254. same address spelling in st04 (cross-overlay proposal). |
| D_8010E4B4 | Flutter_near_actor_handlers | Stg_near_actor_run at src/ovl/st1b/near_actor_modes.c:118. same address spelling in st0d (cross-overlay proposal). |
| D_8010E4C0 | Flutter_near_actor_mode_handlers | Stg_near_actor_step at src/ovl/st1b/near_actor_modes.c:208. same address spelling in st0d (cross-overlay proposal). |
| D_8010E700 | Flutter_actor_slot_handlers | Stg_actor_slot_run at src/ovl/st1b/near_actor_modes.c:1667. same address spelling in st0d (cross-overlay proposal). |
| D_80113EA4 | Flutter_slot5_pair_10_cue_cursor | Stg_trigger_slot5_vertex_scripts at src/ovl/st1b/walker_talk_actor.c:583. same address spelling in st10 (cross-overlay proposal). |
| D_80113EB0 | Flutter_slot6_pair_10_elapsed_ticks | Stg_step_slot6_vertex_scripts at src/ovl/st1b/walker_talk_actor.c:931. same address spelling in st10 (cross-overlay proposal). |
| D_80113EB4 | Flutter_slot6_pair_12_script_cursor | Stg_step_slot6_vertex_scripts at src/ovl/st1b/walker_talk_actor.c:941. same address spelling in st10 (cross-overlay proposal). |
| D_80113E84 | St1b_selection_camera_hold_point | Stg_walker_wait_select at src/ovl/st1b/walker_talk_actor.c:421. Done in m7-gname4 as St1b_selection_camera_hold_point. |
| D_8010D8C0 | Flutter_scene_07_area_00_spawns | St1b_spawn_list_set_FF_D12C_0 at src/ovl/st1b/flutter_story_scenes.c:430. Done in m7-p3sweep1. |
| D_8010D8E0 | Flutter_scene_07_area_01_spawns | St1b_spawn_list_set_FF_D12C_1 at src/ovl/st1b/flutter_story_scenes.c:438. Done in m7-p3sweep1. |
| D_8010D8F0 | Flutter_scene_09_area_01_spawns | St1b_spawn_list_set_FF_D174_1 at src/ovl/st1b/flutter_story_scenes.c:516. Done in m7-p3sweep1. |

### m7-namepass15 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1b 0x8010E7D0` | `St1b_ground_height_jitter` (was `Flutter_ground_height_jitter`) | data | Family copy (m7-namepass15 r1) of `ground_height_jitter`: one stem per stage-shared role; stem source `Flutter_ground_height_jitter` (docs/naming/st1b.md:430 at BASE); stem choice: one stem; evidence: same role-specific reader `Stg_leash_obj_hover`, identical bytes; overlay data names carry `St<NN>_` (docs/naming.md, line 37). Old row: docs/naming/st1b.md:430. |
| `st1b 0x8010E438` | `St1b_near_walk_speeds` (was `Flutter_near_walk_speeds`) | data | Family copy (m7-namepass15 r1) of `near_walk_speeds`: one stem per stage-shared role; stem source `Flutter_near_walk_speeds` (docs/naming/st1b.md:320 at BASE); stem choice: one stem; evidence: same role-specific reader `Stg_near_move_speed`, identical bytes; overlay data names carry `St<NN>_` (docs/naming.md, line 37). Old row: docs/naming/st1b.md:320. |
| `st1b 0x8010E4F4` | `St1b_idle_wait_delays` (was `Flutter_idle_wait_delays`) | data | Family copy (m7-namepass15 r1) of `idle_wait_delays`: one stem per stage-shared role; stem source `Flutter_idle_wait_delays` (docs/naming/st1b.md:301 at BASE); stem choice: one stem; evidence: same role-specific reader `Stg_idle_wait_start`, identical bytes; overlay data names carry `St<NN>_` (docs/naming.md, line 37). Old row: docs/naming/st1b.md:301. |
| `st1b 0x8010E4E4` | `St1b_idle_state_handlers` (was `Flutter_idle_state_handlers`) | data | Family copy (m7-namepass15 r1): one stem per stage-shared role; kept stem `idle_state_handlers` from `St03_idle_state_handlers` (docs/naming/st03.md:629); stem choice: namepass11 st00..st05; evidence: slots. Old row: docs/naming/st1b.md:300. |
| `st1b 0x8010E4B4` | `St1b_near_actor_handlers` (was `D_8010E4B4`) | data | Family copy (m7-namepass15 r1): one stem per stage-shared role; kept stem `near_actor_handlers` from `St03_near_actor_handlers` (docs/naming/st03.md:627); stem choice: namepass11 st00..st05; evidence: slots. Old row: none (was an address name). |
| `st1b 0x8010E534` | `St1b_near_mode1_state_handlers` (was `Flutter_near_mode1_state_handlers`) | data | Family copy (m7-namepass15 r1): one stem per stage-shared role; kept stem `near_mode1_state_handlers` from `St03_near_mode1_state_handlers` (docs/naming/st03.md:630); stem choice: namepass11 st00..st05; evidence: slots. Old row: docs/naming/st1b.md:302. |
| `st1b 0x8010E5D0` | `St1b_near_mode2_state_handlers` (was `Flutter_near_mode2_state_handlers`) | data | Family copy (m7-namepass15 r1): one stem per stage-shared role; kept stem `near_mode2_state_handlers` from `St03_near_mode2_state_handlers` (docs/naming/st03.md:631); stem choice: namepass11 st00..st05; evidence: slots. Old row: docs/naming/st1b.md:306. |
| `st1b 0x8010E698` | `St1b_near_mode4_step_handlers` (was `Flutter_near_mode4_step_handlers`) | data | Family copy (m7-namepass15 r1): one stem per stage-shared role; kept stem `near_mode4_step_handlers` from `St03_near_mode4_step_handlers` (docs/naming/st03.md:633); stem choice: namepass11 st00..st05; evidence: slots. Old row: docs/naming/st1b.md:315. |
| `st1b 0x8010E6A8` | `St1b_near_mode5_step_handlers` (was `Flutter_near_mode5_step_handlers`) | data | Family copy (m7-namepass15 r1): one stem per stage-shared role; kept stem `near_mode5_step_handlers` from `St03_near_mode5_step_handlers` (docs/naming/st03.md:634); stem choice: namepass11 st00..st05; evidence: slots. Old row: docs/naming/st1b.md:316. |
| `st1b 0x8010E6B4` | `St1b_near_mode6_step_handlers` (was `Flutter_near_mode6_step_handlers`) | data | Family copy (m7-namepass15 r1): one stem per stage-shared role; kept stem `near_mode6_step_handlers` from `St03_near_mode6_step_handlers` (docs/naming/st03.md:635); stem choice: namepass11 st00..st05; evidence: slots. Old row: docs/naming/st1b.md:317. |
| `st1b 0x8010E6CC` | `St1b_near_mode7_step_handlers` (was `Flutter_near_mode7_step_handlers`) | data | Family copy (m7-namepass15 r1): one stem per stage-shared role; kept stem `near_mode7_step_handlers` from `St03_near_mode7_step_handlers` (docs/naming/st03.md:636); stem choice: namepass11 st00..st05; evidence: slots. Old row: docs/naming/st1b.md:318. |
| `st1b 0x8010E6E0` | `St1b_near_mode8_step_handlers` (was `Flutter_near_mode8_step_handlers`) | data | Family copy (m7-namepass15 r1): one stem per stage-shared role; kept stem `near_mode8_step_handlers` from `St03_near_mode8_step_handlers` (docs/naming/st03.md:637); stem choice: namepass11 st00..st05; evidence: slots. Old row: docs/naming/st1b.md:319. |
| `st1b 0x8010E62C` | `St1b_wander_state_handlers` (was `Flutter_wander_state_handlers`) | data | Family copy (m7-namepass15 r1): one stem per stage-shared role; kept stem `wander_state_handlers` from `St03_wander_state_handlers` (docs/naming/st03.md:632); stem choice: namepass11 st00..st05; evidence: slots. Old row: docs/naming/st1b.md:309. |
| `st1b 0x8010E700` | `D_8010E700` (kept; proposal only) | data | Not a family copy of `St00_actor_slot_handlers` (m7-namepass15fix1 r1, review m7-namepass15 r1 P2 #1): this table's two slots are [`Stg_roaming_npc_step`, `Stg_talk_npc_step`], st00's are [`Stg_interactive_object_state`, `Stg_interactive_object_run`]; the shared reader `Stg_actor_slot_run` is a generic dispatcher. The m7-namepass15 rename to `St1b_actor_slot_handlers` is reverted; the address name stays. Proposal: `St1b_roaming_npc_slot_handlers` (not applied). |
| `st1b 0x8010E4C0` | `St1b_near_actor_mode_handlers` (was `D_8010E4C0`) | data | Family copy (m7-namepass15 r1): one stem per stage-shared role; kept stem `near_actor_mode_handlers` from `St03_near_actor_mode_handlers` (docs/naming/st03.md:628); stem choice: namepass11 st00..st05; evidence: slots. Old row: none (was an address name). |
| `st1b 0x80113E64` | `St1b_talk_camera_target` (was `Flutter_talk_camera_target`) | data | Family copy (m7-namepass15 r1) of `talk_camera_target`: one stem per stage-shared role; stem source `Flutter_talk_camera_target` (docs/naming/st1b.md:386 at BASE); stem choice: one stem; evidence: same role-specific reader `Stg_talk_npc_wait_select`, identical bytes; overlay data names carry `St<NN>_` (docs/naming.md, line 37). Old row: docs/naming/st1b.md:386. |
| `st1b 0x8010EB40` | `St1b_tile_vertex_0_v_offsets` (was `Flutter_tile_vertex_0_v_offsets`) | data | Family copy (m7-namepass15 r1) of `tile_vertex_0_v_offsets`: one stem per stage-shared role; stem source `Flutter_tile_vertex_0_v_offsets` (docs/naming/st1b.md:412 at BASE); stem choice: one stem; evidence: same role-specific reader `Stg_tile_cube_flatten`, `Stg_tile_cube_restore`, identical bytes; overlay data names carry `St<NN>_` (docs/naming.md, line 37). Old row: docs/naming/st1b.md:412. |
| `st1b 0x8010E708` | `St1b_npc_rise_away_handlers` (was `Flutter_npc_rise_away_handlers`) | data | Family copy (m7-namepass15 r1): one stem per stage-shared role; kept stem `npc_rise_away_handlers` from `St03_npc_rise_away_handlers` (docs/naming/st03.md:642); stem choice: namepass11 st00..st05; evidence: slots. Old row: docs/naming/st1b.md:323. |
| `st1b 0x8010EB24` | `St1b_tile_cube_handlers` (was `Flutter_tile_cube_handlers`) | data | Family copy (m7-namepass15 r1): one stem per stage-shared role; kept stem `tile_cube_handlers` from `St03_tile_cube_handlers` (docs/naming/st03.md:660); stem choice: namepass11 st00..st05; evidence: slots. Old row: docs/naming/st1b.md:340. |
| `st1b 0x8010E7C0` | `St1b_leash_obj_handlers` (was `Flutter_leash_obj_handlers`) | data | Family copy (m7-namepass15 r1): one stem per stage-shared role; kept stem `leash_obj_handlers` from `St03_leash_obj_handlers` (docs/naming/st03.md:648); stem choice: namepass11 st00..st05; evidence: slots. Old row: docs/naming/st1b.md:328. |
| `st1b 0x8010EA90` | `St1b_route_segment_origins` (was `Flutter_route_segment_origins`) | data | Family copy (m7-namepass15 r1) of `route_segment_origins`: one stem per stage-shared role; stem source `Flutter_route_segment_origins` (docs/naming/st1b.md:431 at BASE); stem choice: one stem; evidence: same slot handlers; overlay data names carry `St<NN>_` (docs/naming.md, line 37). Old row: docs/naming/st1b.md:431. |
| `st1b 0x8010EA98` | `St1b_route_points` (was `Flutter_route_points`) | data | Family copy (m7-namepass15 r1) of `route_points`: one stem per stage-shared role; stem source `Flutter_route_points` (docs/naming/st1b.md:411 at BASE); stem choice: one stem; evidence: same role-specific reader `Stg_route_aim_point`, `Stg_route_turn_advance`, identical bytes; overlay data names carry `St<NN>_` (docs/naming.md, line 37). Old row: docs/naming/st1b.md:411. |
| `st1b 0x8010EAA0` | `St1b_route_segment_targets` (was `Flutter_route_segment_targets`) | data | Family copy (m7-namepass15 r1) of `route_segment_targets`: one stem per stage-shared role; stem source `Flutter_route_segment_targets` (docs/naming/st1b.md:432 at BASE); stem choice: one stem; evidence: same role-specific reader `Stg_route_curve_to_point`, identical bytes; overlay data names carry `St<NN>_` (docs/naming.md, line 37). Old row: docs/naming/st1b.md:432. |
| `st1b 0x8010EA88` | `St1b_facing_actor_handlers` (was `Flutter_facing_actor_handlers`) | data | Family copy (m7-namepass15 r1): one stem per stage-shared role; kept stem `facing_actor_handlers` from `St03_facing_actor_handlers` (docs/naming/st03.md:656); stem choice: namepass11 st00..st05; evidence: slots. Old row: docs/naming/st1b.md:339. |
| `st1b 0x8010EA64` | `St1b_route_actor_handlers` (was `Flutter_route_actor_handlers`) | data | Family copy (m7-namepass15 r1): one stem per stage-shared role; kept stem `route_actor_handlers` from `St03_route_actor_handlers` (docs/naming/st03.md:654); stem choice: namepass11 st00..st05; evidence: slots. Old row: docs/naming/st1b.md:337. |
| `st1b 0x8010EA74` | `St1b_route_actor_mode_handlers` (was `Flutter_route_actor_mode_handlers`) | data | Family copy (m7-namepass15 r1): one stem per stage-shared role; kept stem `route_actor_mode_handlers` from `St03_route_actor_mode_handlers` (docs/naming/st03.md:655); stem choice: namepass11 st00..st05; evidence: slots. Old row: docs/naming/st1b.md:338. |
| `st1b 0x8010E7E0` | `St1b_walker_handlers` (was `Flutter_walker_handlers`) | data | Family copy (m7-namepass15 r1): one stem per stage-shared role; kept stem `walker_handlers` from `St03_walker_handlers` (docs/naming/st03.md:649); stem choice: namepass11 st00..st05; evidence: slots. Old row: docs/naming/st1b.md:329. |
| `st1b 0x80113E74` | `St1b_second_talk_camera_target` (was `Flutter_second_talk_camera_target`) | data | Family copy (m7-namepass15 r1) of `second_talk_camera_target`: one stem per stage-shared role; stem source `Flutter_second_talk_camera_target` (docs/naming/st1b.md:388 at BASE); stem choice: one stem; evidence: same role-specific reader `Stg_talk_npc_wait_select_b`, identical bytes; overlay data names carry `St<NN>_` (docs/naming.md, line 37). Old row: docs/naming/st1b.md:388. |
| `st1b 0x80113CAC` | `St1b_tile_scripts` (was `Flutter_tile_scripts`) | data | Family copy (m7-namepass15 r1) of `tile_scripts`: one stem per stage-shared role; stem source `Flutter_tile_scripts` (docs/naming/st1b.md:433 at BASE); stem choice: one stem; evidence: same role-specific reader `Stg_tile_script_event_run`; contents differ per unit; overlay data names carry `St<NN>_` (docs/naming.md, line 37). Old row: docs/naming/st1b.md:433. |
| `st1b 0x80113CD0` | `St1b_tile_variant_state_rows` (was `Flutter_tile_variant_state_rows`) | data | Family copy (m7-namepass15 r1) of `tile_variant_state_rows`: one stem per stage-shared role; stem source `Flutter_tile_variant_state_rows` (docs/naming/st1b.md:416 at BASE); stem choice: one stem; evidence: same role-specific reader `Stg_variant_state_dispatch`; contents differ per unit; overlay data names carry `St<NN>_` (docs/naming.md, line 37). Old row: docs/naming/st1b.md:416. |

### m7-namepass21 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1b 0x8010CD7C` | `St1b_entry_scratchpad50_words` (was `D_8010CD7C`) | data | behaviour: `Stg_entry_setup` (`src/ovl/st1b/flutter_story_scenes.c:272`). Entry-indexed word copied to scratchpad 0x50; no stronger interpretation claimed. Existing pointer forms are retained. |
| `st1b 0x8010C7B8` | `St1b_pool_60_handlers` (was `D_8010C7B8`) | data | behaviour: `Stg_install_object_tables` (`src/ovl/st1b/flutter_story_scenes.c:248`). Installed at scratchpad 0x60; read by `Actor_step_pool_60` (`src/main/game_states.c:1127`) through scratchpad 0x60. |
| `st1b 0x8010C884` | `St1b_pool_E0_handlers` (was `D_8010C884`) | data | behaviour: `Stg_install_object_tables` (`src/ovl/st1b/flutter_story_scenes.c:248`). Installed at scratchpad 0x6C; read by `Actor_step_pool_E0` (`src/main/game_states.c:1194`) through scratchpad 0x6C. |

### m7-namepass24 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1b 0x8010E700` | `St1b_npc_variant_handlers` (was `D_8010E700`) | data | Dispatch: `Stg_actor_slot_run` (`src/ovl/st1b/near_actor_modes.c:1667`) calls a slot of it through `PS1_FN`. Slots: [0] Stg_roaming_npc_step, [1] Stg_talk_npc_step. Indexed by the record's variant byte f03. |
| `st1b 0x80113CBC` | `St1b_tile_script_plain_states` (was `D_80113CBC`) | data | Reached through `St1b_tile_variant_state_rows`[0x0], `St1b_tile_variant_state_rows`[0x2] (words of that row table equal to this address in the linked image). Slots: [0] Stg_tile_script_init, [1] Stg_tile_script_step. Same layout as st13 `St13_tile_script_plain_states`. |
| `st1b 0x80113CC4` | `St1b_tile_script_flag_60D_states` (was `D_80113CC4`) | data | Reached through `St1b_tile_variant_state_rows`[0x1] (words of that row table equal to this address in the linked image). Slots: [0] Stg_tile_script_init, [1] Stg_tile_script_wait_flag_60D, [2] Stg_tile_script_event_run. Same layout as st13 `St13_tile_script_flag_60D_states`. |

### m7-namepass32 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1b 0x80113EB0` | `Flutter_slot6_pair_10_elapsed_ticks` (was `D_80113EB0`) | data | Family copy (st18 `St18_vertex6_script_10_ticks`; st1b's own `Flutter_slot6_pair_10_script_cursor` and `Flutter_slot6_pair_12_elapsed_ticks` are its siblings): tick counter compared with the entry's duration, cleared by Stg_apply_slot6_vertex_pair_10; reader `Stg_step_slot6_vertex_scripts` (`src/ovl/st1b/walker_talk_actor.c:931`); identifier-only. |
| `st1b 0x80113EB4` | `Flutter_slot6_pair_12_script_cursor` (was `D_80113EB4`) | data | Family copy (st18 `St18_vertex6_script_12`): cursor into four-byte script entries that the step function advances; Stg_trigger_slot6_vertex_scripts loads it from `Flutter_slot6_pair_12_scripts`; reader `Stg_step_slot6_vertex_scripts` (`src/ovl/st1b/walker_talk_actor.c:941`); identifier-only. |
| `st1b 0x80113EA4` | `Flutter_slot5_pair_10_cue_cursor` (was `D_80113EA4`) | data | Family copy (st1e `Ending_slot5_pair_10_cue_cursor`, st18 `St18_vertex5_schedule_10`; st1b's own `Flutter_slot5_pair_12_cue_cursor` is its twin): address of the next six-byte scene cue, moved on by 6 when the cue fires; reader `Stg_trigger_slot5_vertex_scripts` (`src/ovl/st1b/walker_talk_actor.c:579`); identifier-only. |
| `st1b 0x8010EB08` | `St1b_route_actor_message_ids` (was `D_8010EB08`) | data | behaviour: `Stg_route_actor_step` (`src/ovl/st1b/route_actor.c:192`) passes entry [f26 of the +0xCC sub-record] as the id of `func_80053A08(0, id)` (the message call `St0b_stage_exit_message_ids` feeds, m7-namepass28) when the player's f71 is negative; prefix as st1b's `St1b_route_actor_mode_handlers`; identifier-only. |

## m7-subrec46 r1: st1b `route_tiles_refill.c` sub-record sites typed (2026-12-08)

`St1bRoute` (the route block at record + 0xCC) moves unchanged from `route_actor.c` into the new overlay header
`include/ovl/st1b_route.h`, included by both st1b route files (the same move as m7-subrec41's `St12Route`; the two route types are
identical in layout and names: a carry for a later unification, not done here). One new field; the rest reuse existing types.
Opcodes from the MJS object dump at `1461086ab8` (job 261208-062843-9f9ff4).

| Type / field | Readers | Source |
|---|---|---|
| `St1bRoute.link_bits` (new, u8, 0x22 = StgRec +0xEE; `PS1_LAYOUT` 0x22 -> 0x24) | `Stg_route_point_event` (`lbu 34(s1)` x4, bit tests 1/2/4/8), `Stg_route_actor_check_links` (`lbu 238(a0)` x4, read-modify-write `&= ~bit`); writer `Stg_route_actor_init` (`sb 238(a0)`, 0xF) | bit i: linked object i (the addresses at 0x00..0x0C of the block) is alive; check_links clears it when the object's byte 2 is no longer 0x33 |
| `St1bRoute.point` (existing, u8, 0x20) | now also `Stg_route_point_event` (`lbu 236(s0)`, `lbu 32(s1)`), `Stg_route_curve_to_point` (`lbu 32(s1)` x2), writer `Stg_route_actor_init` (`sb 236(s0)`) | as `Stg_route_turn_advance` |
| `StgRec.fCC`/`.fD0`/`.fD4` (shared, s32 words) | `Stg_route_actor_check_links` (`lw 204/208/212(a0)`, the linked records' addresses; `lw` has no sign) | existing fields at the same offset and width |

Kept tagged (no field with two reader functions, [M33]): +0xDC/+0xE0 (s32, only `Stg_route_walk_to_point` reads), +0xEA (s16, only
walk reads), +0xED (s8, only `Stg_route_point_event` reads), +0xEF (u8, only point_event reads), +0xD8 (StgRec has `u8 fD8` there);
the +0xAC position stores (no reader); the codegen-commented `Stg_facing_check` halfword; the callee owner extents (+0x8C/+0x54/+0x18
matrices and vectors, +0x1C words, +3, `&f38`); the tile-cube vertex walk and the five-tile strip bytes (skipped: G14/G15/G16); the
`D_800B51C4` lines; the typed view casts and type-definition comments.

## m7-subrechdr1 r1: shared-header members read in this unit

| Address | Name | Kind | Source |
|---|---|---|---|
| `include/ovl/stgrec.h` (StgSubTail member) | `StgSubTail.centre_z` | field | The halfword at +0x10 of the 0x348 tail (StgRec f354.z), padding in `StgSubTail` until now. Every overlay's `Stg_wander_walk` (18) reads it with `lh` and clamps pos.z to it plus or minus `f16`, as it clamps pos.x to f354.x plus or minus f35C: the z of the wander centre (m7-subrechdr1). |

## m7-subrec106 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `route_tiles_refill.c`, vertex record at `St1bFade.f44` | `St1bTileVertex` | type | File-local 0xC-byte view. `Stg_tile_cube_flatten` and `Stg_tile_cube_restore` both read offsets 1, 3, 5 and 7 with `lbu` and write with `sb` (MJS opcode evidence 261209-123439-fa9a12). The original byte stride is retained; all other bytes remain padding. |
| `St1bTileVertex` +1/+3/+5/+7 | `f01`, `f03`, `f05`, `f07` | field | Four `u8` fields, each read by both cube steps and updated by its existing offset table. Neutral offset names preserve the observed unsigned byte access without assigning further semantics. |

The vertex typing above was attempted, then withdrawn in this attempt after MJS
261209-181412-311d76: subreclint could not tie either reader's object loads to
the record for any of the four fields (0 proven readers). The original raw
unsigned accesses and PS1-layout tags are retained. No St1bTileVertex type or
fields land; the opcode observations alone did not satisfy the reader proof.

## m7-subrec178 r1: st1b `text.c` first-pass subrec survey (2026-12-11)

Surveyed all 11 `PS1-layout` lines in `src/ovl/st1b/flutter_story_scenes.c` (0 FAKEMATCH, 0 `#ifdef NON_MATCHING`, 0 `INCLUDE_ASM`, 0 `D_800B51C4`, 0 `D_8009884C`):
- 2 comment/declaration lines: `extern u8 D_800BC730[]` (line 124) and the `St1bReq` typedef comment (line 127).
- 1 base-pointer local to `D_800BC730` (`u8 *camera = D_800BC730;`, line 147) and 8 raw `u32` word accesses (`camera + 0x10/+0x14/+0x18/+0x40` `+=` and `=`, lines 171-174 and 176-179) in `Flutter_step_scene_dialogue`.

No new types or fields landed; all 11 `PS1-layout` lines stay raw and tagged:
- No shared header type for `D_800BC730` exists on `mml1-1.0` (`include/`), and shared headers are not edited in this pass.
- A file-local view of `D_800BC730` fails `tools/subreclint.py` `[M33]`: `Flutter_step_scene_dialogue` is the only reading function of `D_800BC730` in `src/ovl/st1b/flutter_story_scenes.c` (`Flutter_begin_scene_dialogue` only writes `D_800BC740..48` and `D_800BC770..78` via externs), and `camera` is a local pointer to global `D_800BC730` rather than an ABI parameter register (0 proven readers in-file).
- Carry: a shared-header `CamObj` type for `D_800BC730` (`eye[3]` at `+0x10..+0x18`, plus `+0x40` if unified with `Camera_step_scene_script` and `Flutter_step_scene_dialogue`, respecting `u32` vs `s32` `cast-sign`).

## m7-subrec183 r1: st1b `leash_obj.c` first-pass subrec typing (2026-12-11)

Surveyed all 8 `PS1-layout` lines in `src/ovl/st1b/leash_obj.c` (0 FAKEMATCH, 0 `#ifdef NON_MATCHING`, 0 `INCLUDE_ASM`, 0 `D_800B51C4`, 0 `D_8009884C`):
- Typed 4 `PS1-layout` lines using existing shared views from `include/ovl/stgrec.h` (no new file-local types or fields added):
  - `Stg_leash_obj_return_home`: replaced `(u8 *)obj + 0x364`, `(SVECTOR *)((u8 *)obj + 0x364)`, `STG_SET_HALF_PAIR_WORD(obj->f350, obj->f352, distance)`, and `*(s32 *)((u8 *)obj + 0x350)` with `((StgLeashRec *)obj)->home` (`StgPos` at `+0x364`) and `((StgLeashRec *)obj)->home_dist` (`s32` at `+0x350`).
  - `Stg_walker_run`: replaced `*(u32 *)((u8 *)t + 0xC) = 0` with `t->fC = 0` (`StgSubTail.fC`, `u32` at `+0x0C` of `+0x348`, matching `StgRec +0x354`).
- Kept 4 `PS1-layout` lines raw and tagged:
  - `Stg_walker_run` line 278: `t = (StgSubTail *)((u8 *)obj + 0x348)` — base cast to existing shared view `StgSubTail`.
  - `Stg_walker_run` line 291: `*(StgPos *)((u8 *)t + 0x14) = ((StgMove *)obj)->pos` — write-only `StgPos` copy at `obj + 0x35C` (`t + 0x14`); `StgSubTail` has individual `s16` fields `f14..f1A` (no shared `StgPos` member) and 0 readers in this file.
  - `Stg_walker_init` line 314: `*(u16 *)((u8 *)obj + 0x15A) = packed_value` — write-only `u16` store at `+0x15A`; `StgScale.y` is `s16` (signedness mismatch), 0 readers in this file, and part of a `matching form:` descending store block.
  - `Stg_walker_init` line 318: `*(StgPos *)((u8 *)obj + 0x36C) = obj->pos` — write-only `StgPos` copy at `+0x36C`; no shared `StgPos` member at `+0x36C` and 0 readers in this file.
- Carry: shared-header `StgPos` views at `StgRec +0x35C` (walker `t + 0x14`) or `+0x36C` if another st1b file reads them; no remaining in-file subrec work in `src/ovl/st1b/leash_obj.c`.

### m7-subrec133 r1

First sub-record typing pass over `src/ovl/st1b/walker_talk_actor.c` (`PS1-layout` 30 -> 29 after the fix round m7-subrec133fix1 r1; 30 -> 28
before it). No new type or field: every typed site uses a
shared type (`StgSteerSub` of `include/ovl/stgsteer.h`, `StgProbeRec` of `include/ovl/stgrec.h`) at the same offset, width
and sign. No function or global is renamed. The 2 FAKEMATCH bodies and the 7 `D_800B51C4` lines are untouched.

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1b` site | `Stg_walker_wake_when_near`: `((StgSteerSub *)((u8 *)obj + 0x348))->dist = distance` | existing field (`StgSteerSub.dist`, `u32` at +0x08 of the 0x348 block) | m7-subrec133 r1: was `*(u32 *)((u8 *)obj + 0x350) =` (`sw`); `Stg_walker_step` stores the same word through `sub->dist`. The base cast keeps its tag. |
| `st1b` site | `Stg_walker_check_player_behind`: `((StgSteerSub *)((u8 *)r + 0x348))->dist < 0x64` | existing field (`StgSteerSub.dist`, `u32`) | m7-subrec133 r1: was `*(u32 *)((u8 *)r + 0x350)` (`lw`, unsigned compare). The base cast keeps its tag. |
| `st1b` site | `Stg_walker_turn_back_after_hits`, `Stg_walker_check_player_behind`: `((StgSteerSub *)((u8 *)obj + 0x348))->heading =` | existing field (`StgSteerSub.heading`, `s16` at +0x02) | m7-subrec133 r1: were `*(s16 *)((u8 *)obj + 0x34A) =` (`sh`). The base casts keep their tags. |
| `st1b` site | `Stg_walker_check_player_behind`: `*(StgWords4 *)((u8 *)r + 0x1C) = *(StgWords4 *)((u8 *)r + 0x34)` | kept for signedness (not typed) | m7-subrec133fix1 r1 (review P2): the BASE form is back, with its `PS1-layout` tag. `StgWords4` holds `u32 w[4]` (`include/ovl/st1b_decls.h`); `StgMove.fix` (+0x1C) and `fix2` (+0x34) are `StgPos32`, four `s32` members, so the r1 copy through them changed the four words' access type from unsigned to signed (same bytes: four `lw`, four `sw`). |
| `st1b` site | `Stg_walker_check_player_behind`: `((StgProbeRec *)r)->probe = ((StgProbeRec *)r)->f180[0]` | existing fields (`StgProbeRec.probe` at +0xC4, `f180[0]` at +0x180) | m7-subrec133 r1: was a `StgPos` copy from +0x180 to +0xC4 (eight bytes, `lwl`/`lwr`/`swl`/`swr`); `Actor_probe_target_direction`, called three lines below, reads the +0xC4 position (the header's own description of this view). |

Kept raw and tagged (29 lines): the `StgWords4` copy from +0x34 to +0x1C in `Stg_walker_check_player_behind` (`:491`, kept for
signedness, row above); the base casts to `StgSteerSub` and `StgTail348` (`:30`, `:245`, `:325`) and the four typed lines above
whose cast from `+0x348` keeps the tag (`:146`, `:469`, `:483`, `:501`); the owner extent `(SVECTOR *)((u8 *)rec + 0x44)` passed to
`Contact_reflect_speed` (`:275`); `sub->f4 = 0xB4` (`:346`, a single store) and the `StgPos` store at +0x24 of the block (`:349`, NEEDED:
the form through `StgSteerSub.target` changed the bytes, trial MJS 261210-045354-564e8e); the three codegen-commented halfword reads at
+0x180/+0x182/+0x184 of `Stg_walker_wait_select` (`:421`..`:423`, protected); the byte read at +0xAC (`:492`, `lbu`; `StgRec.anim_id` is
`s8`); the eight script-cursor duration halfwords (`:535`..`:565`, `:923`..`:953`) and the four scene-record compares (`:580`, `:586`,
`:968`, `:974`), not reached in this pass; the `StgMotionArr` call line (`:658`); and the f4E0 flag halfword (`:896`, a single site).

## m7-subrec178 r1: st1b `text.c` first-pass subrec survey (2026-12-11)

Surveyed all 11 `PS1-layout` lines in `src/ovl/st1b/flutter_story_scenes.c` (0 FAKEMATCH, 0 `#ifdef NON_MATCHING`, 0 `INCLUDE_ASM`, 0 `D_800B51C4`, 0 `D_8009884C`):
- 2 comment/declaration lines: `extern u8 D_800BC730[]` (line 124) and the `St1bReq` typedef comment (line 127).
- 1 base-pointer local to `D_800BC730` (`u8 *camera = D_800BC730;`, line 147) and 8 raw `u32` word accesses (`camera + 0x10/+0x14/+0x18/+0x40` `+=` and `=`, lines 171-174 and 176-179) in `Flutter_step_scene_dialogue`.

No new types or fields landed; all 11 `PS1-layout` lines stay raw and tagged:
- No shared header type for `D_800BC730` exists on `mml1-1.0` (`include/`), and shared headers are not edited in this pass.
- A file-local view of `D_800BC730` fails `tools/subreclint.py` `[M33]`: `Flutter_step_scene_dialogue` is the only reading function of `D_800BC730` in `src/ovl/st1b/flutter_story_scenes.c` (`Flutter_begin_scene_dialogue` only writes `D_800BC740..48` and `D_800BC770..78` via externs), and `camera` is a local pointer to global `D_800BC730` rather than an ABI parameter register (0 proven readers in-file).
- Carry: a shared-header `CamObj` type for `D_800BC730` (`eye[3]` at `+0x10..+0x18`, plus `+0x40` if unified with `Camera_step_scene_script` and `Flutter_step_scene_dialogue`, respecting `u32` vs `s32` `cast-sign`).

## m7-subrec183 r1: st1b `leash_obj.c` first-pass subrec typing (2026-12-11)

Surveyed all 8 `PS1-layout` lines in `src/ovl/st1b/leash_obj.c` (0 FAKEMATCH, 0 `#ifdef NON_MATCHING`, 0 `INCLUDE_ASM`, 0 `D_800B51C4`, 0 `D_8009884C`):
- Typed 4 `PS1-layout` lines using existing shared views from `include/ovl/stgrec.h` (no new file-local types or fields added):
  - `Stg_leash_obj_return_home`: replaced `(u8 *)obj + 0x364`, `(SVECTOR *)((u8 *)obj + 0x364)`, `STG_SET_HALF_PAIR_WORD(obj->f350, obj->f352, distance)`, and `*(s32 *)((u8 *)obj + 0x350)` with `((StgLeashRec *)obj)->home` (`StgPos` at `+0x364`) and `((StgLeashRec *)obj)->home_dist` (`s32` at `+0x350`).
  - `Stg_walker_run`: replaced `*(u32 *)((u8 *)t + 0xC) = 0` with `t->fC = 0` (`StgSubTail.fC`, `u32` at `+0x0C` of `+0x348`, matching `StgRec +0x354`).
- Kept 4 `PS1-layout` lines raw and tagged:
  - `Stg_walker_run` line 278: `t = (StgSubTail *)((u8 *)obj + 0x348)` — base cast to existing shared view `StgSubTail`.
  - `Stg_walker_run` line 291: `*(StgPos *)((u8 *)t + 0x14) = ((StgMove *)obj)->pos` — write-only `StgPos` copy at `obj + 0x35C` (`t + 0x14`); `StgSubTail` has individual `s16` fields `f14..f1A` (no shared `StgPos` member) and 0 readers in this file.
  - `Stg_walker_init` line 314: `*(u16 *)((u8 *)obj + 0x15A) = packed_value` — write-only `u16` store at `+0x15A`; `StgScale.y` is `s16` (signedness mismatch), 0 readers in this file, and part of a `matching form:` descending store block.
  - `Stg_walker_init` line 318: `*(StgPos *)((u8 *)obj + 0x36C) = obj->pos` — write-only `StgPos` copy at `+0x36C`; no shared `StgPos` member at `+0x36C` and 0 readers in this file.
- Carry: shared-header `StgPos` views at `StgRec +0x35C` (walker `t + 0x14`) or `+0x36C` if another st1b file reads them; no remaining in-file subrec work in `src/ovl/st1b/leash_obj.c`.

## m7-subrec156 r1: existing signed flag fields

`npcs_and_scene_anims.c` reuses the shared `StgRec.f107`, `fFF` and `f103` signed-byte
fields in `Stg_set_slot2_flag` and `Stg_set_slot01_flags`. Their original `s8`
stores (`sb`, survey MJS 261210-064142-06b89c) preserve offset, width and sign;
no new type, field or name is introduced. The byte-identical record is
`make check` MJS 261211-004050-f7bd36 (exit 0) at lane commit 3bb92efeee.

The direct signed-halfword field trial for `Stg_npc_set_turn_rate` changed
codegen (8 differing lines, score 285, same MJS job); its original raw stores
and tags remain NEEDED. `Stg_roaming_npc_step` retains its unsigned tail
accesses: the shared fields are signed, and only one function reads those
unsigned lanes. Callee owner extents and both frozen `D_800B51C4` lines remain
unchanged. No shared header or other st1b file is edited.

## Route point switch (m7-routesub1)

In `route_tiles_refill.c`, `Stg_route_point_event` now switches on `sub->point`
through the existing `St1bRoute` pointer at owner +0xCC. The event and
`Stg_route_curve_to_point` each read the unsigned byte at route +0x20
with `lbu`. The distance words, countdown and cue flag still lack two
reader functions in this file.

## m7-subrec234 r1 — scene triggers and talk setup in `walker_talk_actor.c`

`Stg_trigger_slot5_vertex_scripts` and `Stg_trigger_slot6_vertex_scripts`
read the scene through the shared `SceneRec`. Both entry lists compare the
unsigned halfword at +8 (`lhu`) with `STG_GET_BYTE_PAIR_HALF` on the adjacent
`u8` fields `f08` and `f09`. The first list keeps the original frame global.
The second reads the signed word `f1C` (`lw`). The sentinel still tests only
the first byte of `SceneEnt.f0`.

`Flutter_begin_target_actor_talk` uses the file's `FlutterTalkWork` at actor
+0x4E0 for the unsigned step byte at +3 (`sb`) and flags halfword at +0
(`lhu`/`sh`). `Flutter_step_talk_actor_turn` and
`Flutter_step_talk_actor_anim_09` both read these same two fields.
The BASE opcode survey was MJS 261213-064721-465a13.

The four-byte script entries keep their original cursor conversions. A trial
record matched the linked code, but subreclint could not prove the readers
through the global cursors. No type or member was added.

## Route point switch (m7-routesub1)

In `route_tiles_refill.c`, `Stg_route_point_event` now switches on `sub->point`
through the existing `St1bRoute` pointer at owner +0xCC. The event and
`Stg_route_curve_to_point` each read the unsigned byte at route +0x20
with `lbu`. The distance words, countdown and cue flag still lack two
reader functions in this file.

### m7-gname4 r1 — batch E

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1b 0x80113E84` | `St1b_selection_camera_hold_point` (was `D_80113E84`) | data | behaviour: Copies the selected record’s coordinates with Y reduced by 32 for Camera_move_start_scene_hold. (`src/ovl/st1b/walker_talk_actor.c:421`) |
| `st1b 0x8010E818` | `St1b_scale_by_f0E` (was `D_8010E818`) | data | behaviour: Stg_walker_init uses signed f0E to select the halfword copied to all three scale components. (`src/ovl/st1b/leash_obj.c:309`) |

### m7-p3sweep1 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1b 0x8010D938` | `Flutter_scene_04_0B_area_00_spawns` (was `D_8010D938`; originally spelled `Flutter_scene_04_11_area_00_spawns`, fixed in `m7-p3sweep2 r1`) | data | behaviour: St1b_spawn_list_D938_once passes this list to Scene_spawn_list before incrementing f04. (`src/ovl/st1b/flutter_story_scenes.c:347`) |
| `st1b 0x8010D8C0` | `Flutter_scene_07_area_00_spawns` (was `D_8010D8C0`) | data | behaviour: St1b_spawn_list_set_FF_D12C_0 spawns this list on first entry. (`src/ovl/st1b/flutter_story_scenes.c:430`) |
| `st1b 0x8010D8E0` | `Flutter_scene_07_area_01_spawns` (was `D_8010D8E0`) | data | behaviour: St1b_spawn_list_set_FF_D12C_1 spawns this list on first entry. (`src/ovl/st1b/flutter_story_scenes.c:438`) |
| `st1b 0x8010D8F0` | `Flutter_scene_09_area_01_spawns` (was `D_8010D8F0`) | data | behaviour: St1b_spawn_list_set_FF_D174_1 spawns this list on first entry. (`src/ovl/st1b/flutter_story_scenes.c:516`) |

The four spawn list names from batch E follow the scene and area indices
used by `Stg_run_area_scene_handler`. Rows 4 and 0xB of
`Flutter_area_handler_rows` both select 0x8010D1BC, whose area 0 handler
spawns the list at 0x8010D938. Row 7 selects 0x8010D12C (areas 0 and 1)
and row 9 selects 0x8010D174 (area 1).

### m7-p3sweep2 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1b 0x8010D938` | `Flutter_scene_04_0B_area_00_spawns` (was `Flutter_scene_04_11_area_00_spawns`) | data | behaviour: hex row index `0B` matching siblings `0A`; rows 4 and 0xB of `Flutter_area_handler_rows` both select `0x8010D1BC`, whose area 0 handler `St1b_spawn_list_D938_once` passes this list to `Scene_spawn_list`. (`src/ovl/st1b/flutter_story_scenes.c:347`) |

### m7-gname12 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1b 0x801001D8` | `St1b_circle_scale` (was `D_801001D8`) | data | behaviour: `src/ovl/st1b/route_tiles_refill.c:383` `Stg_circle_around_start_point` copies this `VECTOR` into `scale` for `ScaleMatrix`; matches sibling stem `St12_circle_scale` / `St0d_circle_scale`. |
| `st1b 0x8010E4A8` | `St1b_near_actor_reach_box` (was `D_8010E4A8`) | data | behaviour: `src/ovl/st1b/near_actor_modes.c:166` `Stg_near_actor_init` stores its address in `actor->f10`; matches sibling stem `St0b_near_actor_reach_box` / `St05_near_actor_reach_box`. |
| `st1b 0x8010E710` | `St1b_talk_npc_collision_bounds` (was `D_8010E710`) | data | behaviour: `src/ovl/st1b/near_actor_modes.c:1689` `Stg_talk_npc_setup` stores its address in `obj->f78`; matches sibling stem `St0c_talk_npc_collision_bounds` / `St05_talk_npc_collision_bounds`. |
| `st1b 0x8010E7B4` | `St1b_floor_actor_reach_box` (was `D_8010E7B4`) | data | behaviour: `src/ovl/st1b/leash_obj.c:88` `Stg_actor_init_on_floor` stores its address in `obj->f10`; matches sibling stem `St03_floor_actor_reach_box`. |
| `st1b 0x8010E800` | `St1b_walker_reach_box` (was `D_8010E800`) | data | behaviour: `src/ovl/st1b/leash_obj.c:319` `Stg_walker_init` stores its address in `obj->f10`; matches sibling stem `St03_walker_reach_box` / `St13_walker_reach_box`. |
| `st1b 0x8010E80C` | `St1b_walker_collision_bounds` (was `D_8010E80C`) | data | behaviour: `src/ovl/st1b/leash_obj.c:312` `Stg_walker_init` stores its address in `obj->f78`; matches sibling stem `St03_walker_collision_bounds` / `St10_walker_collision_bounds`. |
| `st1b 0x8010E8F0` | `St1b_flutter_talk_actor_reach_box` (was `D_8010E8F0`) | data | behaviour: `src/ovl/st1b/walker_talk_actor.c:686` `Flutter_init_talk_actor` stores its address in `actor->f10`. |
| `st1b 0x8010EB0C` | `St1b_route_and_facing_collision_bounds` (was `D_8010EB0C`) | data | behaviour: `src/ovl/st1b/route_actor.c:152` `Stg_route_actor_init` and `src/ovl/st1b/route_tiles_refill.c:275` `Stg_facing_actor_init` store its address in `obj->f78`; matches sibling stem `St05_route_and_facing_collision_bounds` / `St19_route_and_facing_collision_bounds`. |
| `st1b 0x8010EB18` | `St1b_route_and_facing_reach_box` (was `D_8010EB18`) | data | behaviour: `src/ovl/st1b/route_actor.c:153` `Stg_route_actor_init` and `src/ovl/st1b/route_tiles_refill.c:276` `Stg_facing_actor_init` store its address in `obj->f10`; matches sibling stem `St05_route_and_facing_reach_box` / `St19_route_and_facing_reach_box`. |

### m7-frenb1 r1 (row P1)

| Address | Name | Kind | Source |
|---|---|---|---|
| `TitleCtl.f38` | `slots[5]` (was `f38`) | field | `.team/m7-renameplan2-r1-report.md` row P1; sites: `include/ovl/titlectl.h`, `src/ovl/st1b/flutter_story_scenes.c` |

### m7-frenb1 r1 (row P2)

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1b` view of a 0x14-byte sub-record | `St1bFlutterTab` (was `StgTabRec`) | type | `.team/m7-renameplan2-r1-report.md` row P2 and its decision bullet (the StgTabRec split; hdr2:184-187): src/ovl/st1b/walker_talk_actor.c:685, :697 (the flutter talk actor) is a non-script user of StgTabRec, now its own view type in include/ovl/stgrec.h with the same placeholder members |

### m7-frenb2 r1 (row hFADE)

| Address | Name | Kind | Source |
|---|---|---|---|
| `St1bFade.f08` | `mode` (was `f08`) | field | `.team/m7-renameplan2-r1-report.md` row hFADE (hdr3:207–217); sites: `include/ovl/st1b_decls.h`, `src/ovl/st1b/route_tiles_refill.c` |
| `St1bFade.f0B` | `flatten_step` (was `f0B`) | field | `.team/m7-renameplan2-r1-report.md` row hFADE (hdr3:207–217); sites: `include/ovl/st1b_decls.h`, `src/ovl/st1b/route_tiles_refill.c` |
| `St1bFade.f0C` | `yaw_quarters` (was `f0C`) | field | `.team/m7-renameplan2-r1-report.md` row hFADE (hdr3:207–217); sites: `include/ovl/st1b_decls.h`, `src/ovl/st1b/route_tiles_refill.c` |
| `St1bRoute.f1A` | `turn_angle` (was `f1A`) | field | `.team/m7-renameplan2-r1-report.md` row hFADE (hdr5:34); sites: `include/ovl/st1b_route.h`, `src/ovl/st1b/route_actor.c` |
| `St1bRoute.f1C` | `half_turn_angle` (was `f1C`) | field | `.team/m7-renameplan2-r1-report.md` row hFADE (hdr5:34); sites: `include/ovl/st1b_route.h`, `src/ovl/st1b/route_actor.c` |
| `St1bFade.f44` | `uv_rows` (was `f44`) | field | `.team/m7-renameplan2-r1-report.md` row hFADE (hdr3:207–217); sites: `include/ovl/st1b_decls.h`, `src/ovl/st1b/route_tiles_refill.c` |

### m7-frenb4 r1 (row hSTG)

| Address | Name | Kind | Source |
|---|---|---|---|
| `StgSteerSub.fC` | `state_flags` (was `fC`) | field | `.team/m7-renameplan2-r1-report.md` row hSTG (hdr5:44); sites: `include/ovl/stgsteer.h`, `src/ovl/st1b/walker_talk_actor.c` |

### m7-frenb4 r1 (row hCC)

| Address | Name | Kind | Source |
|---|---|---|---|
| `StgSubCC.f25` | `message_latched` (was `f25`) | field | `.team/m7-renameplan2-r1-report.md` row hCC (hdr3:69–90); sites: `include/ovl/stgrec.h`, `src/ovl/st1b/route_actor.c` |
| `StgSubCC.f26` | `message_index` (was `f26`) | field | `.team/m7-renameplan2-r1-report.md` row hCC (hdr3:69–90); sites: `include/ovl/stgrec.h`, `src/ovl/st1b/route_actor.c` |

### m7-frenb4 r1 (row hTAIL)

| Address | Name | Kind | Source |
|---|---|---|---|
| `StgSubTail.f8` | `countdown` (was `f8`) | field | `.team/m7-renameplan2-r1-report.md` row hTAIL (hdr3:150–164; st17 uses checked); sites: `include/ovl/stgrec.h`, `src/ovl/st1b/near_actor_modes.c` |
| `StgSubTail.fA` | `home_heading` (was `fA`) | field | `.team/m7-renameplan2-r1-report.md` row hTAIL (hdr3:150–164; st17 uses checked); sites: `include/ovl/stgrec.h`, `src/ovl/st1b/near_actor_modes.c` |
| `StgTail348.f4` | `timer` (was `f4`) | field | `.team/m7-renameplan2-r1-report.md` row hTAIL (hdr3:136–149); sites: `include/ovl/stgrec.h`, `src/ovl/st1b/walker_talk_actor.c` |

### m7-frenb4 r1 (row R5)

| Address | Name | Kind | Source |
|---|---|---|---|
| `SceneEnt.f0` | `scene_key` (was `f0`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R5 (F194); sites: `include/ovl/st1b_decls.h`, `src/ovl/st1b/walker_talk_actor.c` |
| `SceneEnt.f2` | `scene_word_key` (was `f2`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R5 (F194); sites: `include/ovl/st1b_decls.h`, `src/ovl/st1b/walker_talk_actor.c` |
| `SceneEnt.f4` | `script_index` (was `f4`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R5 (F194); sites: `include/ovl/st1b_decls.h`, `src/ovl/st1b/walker_talk_actor.c` |

### m7-frenb4 r1 (row C)

| Address | Name | Kind | Source |
|---|---|---|---|
| `St05Cube.f03` | `variant` (was `f03`) | field | `.team/m7-renameplan1fix1-r1-report.md` row C (hdr1:58); sites: `include/ovl/st1b_decls.h`, `src/ovl/st1b/route_tiles_refill.c` |
| `St05Cube.f08` | `mode` (was `f08`) | field | `.team/m7-renameplan1fix1-r1-report.md` row C (hdr1:59); sites: `include/ovl/st1b_decls.h`, `src/ovl/st1b/route_tiles_refill.c` |
| `St05Cube.f0C` | `yaw_quarters` (was `f0C`) | field | `.team/m7-renameplan1fix1-r1-report.md` row C (hdr1:60); sites: `include/ovl/st1b_decls.h`, `src/ovl/st1b/route_tiles_refill.c` |
| `St05Cube.f14` | `model` (was `f14`) | field | `.team/m7-renameplan1fix1-r1-report.md` row C (hdr1:61); sites: `include/ovl/st1b_decls.h`, `src/ovl/st1b/route_tiles_refill.c` |
| `St05Cube.f44` | `uv_rows` (was `f44`) | field | `.team/m7-renameplan1fix1-r1-report.md` row C (hdr1:63); sites: `include/ovl/st1b_decls.h`, `src/ovl/st1b/route_tiles_refill.c` |
| `St05Cube.f00` | `flag` (was `f00`) | field | `.team/m7-renameplan1fix1-r1-report.md` row C (hdr1:57); sites: `include/ovl/st1b_decls.h`, `src/ovl/st1b/route_tiles_refill.c` |

### m7-frenb4 r1 (row R2)

| Address | Name | Kind | Source |
|---|---|---|---|
| `StgChoiceTail.f16` | `turn_phase` (was `f16`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R2 (F+§1); sites: `src/ovl/st1b/near_actor_modes.c` |
| `StgSub348.fA` | `home_heading` (was `fA`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R2 (F128–129); sites: `include/ovl/st1b_decls.h`, `src/ovl/st1b/near_actor_modes.c` |
| `StgSub348.f20` | `near_range` (was `f20`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R2 (F128–129); sites: `include/ovl/st1b_decls.h`, `src/ovl/st1b/near_actor_modes.c` |
| `StgSubBox.f8` | `countdown` (was `f8`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R2 (st03+§1); sites: `src/ovl/st1b/near_actor_modes.c` |
| `StgSubBox.f14` | `box_extent_x` (was `f14`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R2 (st03+§1); sites: `src/ovl/st1b/near_actor_modes.c` |
| `StgSubBox.f16` | `box_extent_z` (was `f16`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R2 (st03+§1); sites: `src/ovl/st1b/near_actor_modes.c` |
| `StgSubBox.f1E` | `state_after_turn` (was `f1E`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R2 (st03+§1); sites: `src/ovl/st1b/near_actor_modes.c` |

### m7-frenb4 r1 (row hSR)

| Address | Name | Kind | Source |
|---|---|---|---|
| `SceneRec.f08` | `first_selector` (was `f08`) | field | `.team/m7-renameplan2-r1-report.md` row hSR (hdr4:282); sites: `include/scenerec.h`, `src/ovl/st1b/flutter_story_scenes.c`, `src/ovl/st1b/walker_talk_actor.c` |
| `SceneRec.f09` | `second_selector` (was `f09`) | field | `.team/m7-renameplan2-r1-report.md` row hSR (hdr4:282); sites: `include/scenerec.h`, `src/ovl/st1b/walker_talk_actor.c` |
| `SceneRec.f0C` | `countdown` (was `f0C`) | field | `.team/m7-renameplan2-r1-report.md` row hSR (hdr4:282); sites: `include/scenerec.h`, `src/ovl/st1b/flutter_story_scenes.c`, `src/ovl/st1b/near_actor_modes.c` |
| `SceneRec.f1C` | `script_second_selector_frames` (was `f1C`) | field | `.team/m7-renameplan2-r1-report.md` row hSR (hdr4:282); sites: `include/scenerec.h`, `src/ovl/st1b/walker_talk_actor.c` |
| `SceneRec.fA4` | `script_record` (was `fA4`) | field | `.team/m7-renameplan2-r1-report.md` row hSR (hdr2:97–115); sites: `include/scenerec.h`, `src/ovl/st1b/flutter_story_scenes.c`, `src/ovl/st1b/near_actor_modes.c` |
