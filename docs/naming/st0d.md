# Names: st0d

Part of `docs/naming.md` (split by tools/namingsplit.py, m7-namesplit1): the name rows of st0d, each under the heading and table header it had there; the prose of a section is in `docs/naming/notes.md`. A new row goes under its task's heading (add the heading and the table header when the section is new). A link `naming-log.md#x` in a row names a section now in `docs/naming-log/<unit>.md`.

## Names

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0d 0x80109BB0` | `St0d_dispatch_animation_preview` (was `func_80109BB0`) | func | Applied by m7-stgfam5plus6 r1; [source proposal and behaviour](../naming-log/st1a.md#m7-stgfam5plus6-r1-dispatch). Table `D_8010E4D4` (8010E4D4): `St0d_animation_preview_init`, `St0d_animation_preview_step`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st0d 0x8010B010` | `St0d_dispatch_spiral_emitter` (was `func_8010B010`) | func | Applied by m7-stgfam5plus6 r1; [source proposal and behaviour](../naming-log/st1a.md#m7-stgfam5plus6-r1-dispatch). Table `D_801124CC` (801124CC): `Stg_slot_emitter_init`, `Stg_slot_emitter_spiral_step`, `St0d_defer_record_48_free_B27C`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st0d 0x8010B508` | `St0d_dispatch_spread_emitter` (was `func_8010B508`) | func | Applied by m7-stgfam5plus6 r1; [source proposal and behaviour](../naming-log/st1a.md#m7-stgfam5plus6-r1-dispatch). Table `D_801124D8` (801124D8): `Stg_slot_emitter_init`, `Stg_slot_emitter_spread_step`, `St0d_defer_record_48_free_B27C`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st0d 0x801005B8` | `St0d_step_entry_flag_606_transition` | func | Behaviour (m7-stgsingle14 r1). Boat Shop entry table D_8010C33C[0]. Installs D_8010C780 and calls func_80100BA4(1), then consumes flag 0x606 and calls func_80100D54(0xD, 4) to stage the transition. |
| `st0d 0x801012DC` | `St0d_step_boat_shop_spawn_cue` | func | Behaviour (m7-stgsingle14 r1). Boat Shop entry scene table D_8010CEEC + 0x3C, following cue header 0x01180001. Calls func_8001EAE8 with D_8010C888 and func_80017C30(2). D_80098A72 gates clearing the scene state high bit. |
| `st0d 0x80101548` | `St0d_set_boat_shop_entry_request` | func | Behaviour (m7-stgsingle14 r1). The callback at 80100F00 and timed callbacks at 80101118 and 801014F0 pass the three modes. The request at D_800C3558 selects stage 0xD and writes the supplied entry at +0x17 and the fixed destination. |
| `st0d 0x80101A60` | `St0d_step_boat_shop_lake_departure` | func | Behaviour (m7-stgsingle12 r1). D_8010CF54[2] via func_80101608 after the Boat Shop scene. Retires actors, queues CD command (0, 1, 0) and restores the player before requesting st0b entry 2 at (0x3200, -0x262, 0x400) with heading 0x400. See docs/stages.md and the request layout in collide_moji_hud.c. |
| `st0d:func_80101034` | `Stg_finish_boat_shop_repair` | func | Behaviour (m7-stgsingle6 r1). `D_8010C840[2]`, the Boat Shop repair finish callback in the chapter 4 to 5 route in `docs/pc-playthrough.md`. Waits for `D_800C356C == 2`, hands back player control and advances the request. |
| `st0d 0x80101644` | `Stg_step_boat_shop_opening` (was `func_80101644`) | func | Applied by m7-stgapply61 r1 (ruling 23; the proposal of this row; its row in the m7-stgapply61 r1 section below; the D16 hold below has cleared). Proposed. `D_8010CF54` row 0; Boat Shop (`docs/stages.md`), branch on first-visit flag 0x12, place the player, load scene rows and wait for their CD cues. The inherited wide store at StgRec +0xC is a D16 finding. This name awaits a layout-preserving body ruling or repair. |
| `st0d 0x8010129C` | `St0d_step_boat_shop_cue_fade` | func | Applied by m7-stgapply7 r1 (ruling 23; the m7-stgsingle25 r1 proposal; [m7-stgsingle25 r1](../naming-log/st00.md#m7-stgsingle25-r1)). Behaviour (m7-stgsingle25 r1). Cue 6 of the Boat Shop cue table D_8010CEEC. At frame f10 == 0x1E sets mask 0x80 of state and requests fade 0xA (func_80017C30). |
| `st0d 0x80101268` | `St0d_step_cue_free_actor` | func | Applied by m7-stgapply7 r1 (ruling 23; the m7-stgsingle25 r1 proposal; [m7-stgsingle25 r1](../naming-log/st00.md#m7-stgsingle25-r1)). Behaviour (m7-stgsingle25 r1). Cue 5 of the Boat Shop cue table D_8010CEEC. At frame f10 == 0 returns the record at f34 to its pool (func_80031824). |
| `st0d 0x801011CC` | `St0d_cue_place_boat_shop_actor` | func | Applied by m7-stgapply12 r1 (ruling 23; the m7-stgsingle25 r1 proposal; [m7-stgsingle25 r1](../naming-log/st00.md#m7-stgsingle25-r1)). Behaviour (m7-stgsingle25 r1). A cue of the boat shop entry scene table D_8010CEEC (header 0x00E60400): on tick 0 places the record at f24 at (0x84, -0x1DD, -0x104) (pos and the 16.16 position at +0x1C), heading f56 = 0x5C7, and spawns entry D_8010C874 (func_8001EAE8); on tick 0x5A spawns entry D_8010C89C. |
| `st0d 0x80100184` (proposed) | `Stg_install_kind_handlers` | func | One copy of the 21-copy installer family (the m7-stgname12 r1 family row of `Stg_install_kind_handlers`, widened to 21 copies); reconciled in place by m7-stgapply25 r1 (the m7-stgnamesw1 r1 review, finding 1), was `St0d_install_object_handler_tables`. Stores six st0d table addresses in the scratchpad words 0x58..0x6C, no `D_800B5320` clear. A family name: lane3 or lane6 applies it. |
| `st0d 0x80107DDC` | `St0d_run_camera_scene_actor` | func | Applied by m7-stgapply1 r1 (ruling 23; the [m7-stgsingle27 r1](../naming-log/st00.md#m7-stgsingle27-r1) proposal). Behaviour (m7-stgsingle27 r1). Entry of the st0d object handler table at 0x8010BC60. Saves the previous pose, runs St0d_init_camera_scene_actor when f08 is 0 and Stg_camera_scene_step otherwise (both on the sub-record +0x348), queues a hit test (func_80051B68), draws the shadow under f00 mask 2 and restarts or steps the animation selected by fAC. |
| `st0d 0x80109834` | `St0d_step_actor_anim_by_index` | func | Applied by m7-stgapply1 r1 (ruling 23; the [m7-stgsingle27 r1](../naming-log/st00.md#m7-stgsingle27-r1) proposal). Behaviour (m7-stgsingle27 r1). Entry of the st0d object handler table at 0x8010BC70. On f08 0 it registers the model (func_8002F9C4), sets the scale and colour words, fAC = 0, fAD = 0xFF and advances; each frame it saves the previous pose and starts animation fAC when it changed (func_800322A8), else steps the current one (func_80032488). |
| `st0d 0x801029D4` | `St0d_run_boat_shop_script_actor` | func | Applied by m7-stgapply1 r1 (ruling 23; the [m7-stgsingle27 r1](../naming-log/st00.md#m7-stgsingle27-r1) proposal). Behaviour (m7-stgsingle27 r1). The handler at D_8010BC90. Saves the previous pose, calls D_8010D5D8[f03] (func_80102AD4 or St0d_step_boat_shop_timed_actor) with Scene_work and the two-cursor script record at f4E0, steps the model row scripts (Stg_step_model_row_script_pair_3F, func_801036E0) and restarts or steps the animation fAC. |
| `st0d 0x8010964C` | `St0d_init_bobbing_mover_params` | func | Applied by m7-stgapply1 r1 (ruling 23; the [m7-stgsingle27 r1](../naming-log/st00.md#m7-stgsingle27-r1) proposal). Behaviour (m7-stgsingle27 r1). Called by func_8010957C on f08 0 (st0d object table entry 0x8010BC6C) with the sub-record +0x348, which func_80109714 then uses to move forward, turn and bob pos.y on a sine table. Registers the model and sets scale and colour, then fills the sub-record: speed f0C*10, bob amplitude f0D*10, turn rate (s8)f0E*10, period (s8)f0F, phase 0 and base y pos.y. |
| `st0d 0x80103CB8` | `St0d_step_model_row_script_7E` | func | Applied by m7-stgapply12 r1 (ruling 23; the m7-stgsingle27 r1 proposal; [m7-stgsingle27 r1](../naming-log/st00.md#m7-stgsingle27-r1)). Behaviour (m7-stgsingle27 r1). Called each frame by func_80103828 with the sub-record at f4E0. The single-cursor form of Stg_step_model_row_script_pair_7E: steps the byte script at f04 by index fE (0x7E holds, 0x7F loops to 0) and, when the current byte changes, calls func_8002D320 on the model at f88 for row 0xC000B with the delta func_8002D404(b, 0x1F, 0x21, 8). |
| `st0d 0x801019B4` | `St0d_step_boat_shop_opening_skippable` | func | Applied by m7-stgapply7 r1 (ruling 23; the m7-stgsingle27 r1 proposal; [m7-stgsingle27 r1](../naming-log/st00.md#m7-stgsingle27-r1)). Behaviour (m7-stgsingle27 r1). Entry 1 of D_8010CF54, after Stg_step_boat_shop_opening and before St0d_step_boat_shop_lake_departure. Latches a skip press (func_8001DE84) into state bit 1, runs the scene callback fA4[1] while f08 is not 0xFF and, on a skip without state bit 0x80, requests fade 8 (func_80017C30) and moves to the next phase; then steps the scene script (func_8001EC0C, func_8001F070). |
| `st0d 0x80102168` | `St0d_init_boat_shop_actor_scripts` | func | Applied by m7-stgapply7 r1 (ruling 23; the m7-stgsingle27 r1 proposal; [m7-stgsingle27 r1](../naming-log/st00.md#m7-stgsingle27-r1)). Behaviour (m7-stgsingle27 r1). Entry 0 of D_8010D440, before St0d_step_boat_shop_actor_motion_cues and St0d_step_boat_shop_actor_scene_cues. Sets f00 mask 2, registers the model, sets the scale and colour words, fAC = 0x10, fAD = 0xFF, then starts script 0 on both cursors of the script record (func_8010283C, func_80102864), clears f09 and advances f08. |
| `st0d 0x80101118` | `St0d_cue_place_pair_and_set_entry` | func | Applied by m7-stgapply12 r1 (ruling 23; the m7-stgsingle27 r1 proposal; [m7-stgsingle27 r1](../naming-log/st00.md#m7-stgsingle27-r1)). Behaviour (m7-stgsingle27 r1). Cue 1 of the Boat Shop entry scene table D_8010CEEC (header 0x00B40100). On tick f10 0 places the f24 actor at (0xAE, -0x18A, -0x105) and the f28 actor at (0x56, -0x1DD, -0x14B), both pos and 16.16 position, heading 0x400, then calls St0d_set_boat_shop_entry_request(0, 2). |
| `st0d 0x80101BE8` | `St0d_cue_free_actors_and_load_3` | func | Applied by m7-stgapply7 r1 (ruling 23; the m7-stgsingle27 r1 proposal; [m7-stgsingle27 r1](../naming-log/st00.md#m7-stgsingle27-r1)). Behaviour (m7-stgsingle27 r1). A cue of the Boat Shop scene table D_8010D258 (after the empty func_80101BE0). On tick f10 0 clears mask 2 of the player f00, frees the f2C and f30 actors (func_80031824), spawns entry D_8010CF74 (func_8001EAE8) and calls St0d_load_boat_shop_stage_request(3). |
| `st0d 0x801014F0` | `St0d_cue_clear_flag_2_and_set_entry` | func | Applied by m7-stgapply7 r1 (ruling 23; the m7-stgsingle27 r1 proposal; [m7-stgsingle27 r1](../naming-log/st00.md#m7-stgsingle27-r1)). Behaviour (m7-stgsingle27 r1). Cue of the Boat Shop entry scene table D_8010CEEC (header 0x005F0401, script 1 row 4). On tick f10 0 clears mask 2 of the f28 actor f00; on tick 0x3C calls St0d_set_boat_shop_entry_request(2, 0). |
| `st0d 0x801014A8` | `St0d_cue_swap_actor_flag_2` | func | Applied by m7-stgapply7 r1 (ruling 23; the m7-stgsingle27 r1 proposal; [m7-stgsingle27 r1](../naming-log/st00.md#m7-stgsingle27-r1)). Behaviour (m7-stgsingle27 r1). Cue of the Boat Shop entry scene table D_8010CEEC (header 0x017C0301, script 1 row 3). On tick f10 0 sets mask 2 of the f28 actor f00 and clears mask 2 of the f2C actor f00. |
| `st0d 0x80102AD4` | `St0d_dispatch_boat_shop_actor_state` | func | Applied by m7-stgapply7 r1 (ruling 23; the m7-stgsingle27 r1 proposal; [m7-stgsingle27 r1](../naming-log/st00.md#m7-stgsingle27-r1)). Behaviour (m7-stgsingle27 r1). Entry 0 of D_8010D5D8, called by St0d_run_boat_shop_script_actor. Calls D_8010D5E0[f08] (func_80102B14, then the boat shop timed and walk cue handlers) with the record, Scene_work and the script record. |
| `st0d 0x8010146C` | `St0d_cue_clear_flag_2_and_turn_actor` | func | Applied by m7-stgapply7 r1 (ruling 23; the m7-stgsingle27 r1 proposal; [m7-stgsingle27 r1](../naming-log/st00.md#m7-stgsingle27-r1)). Behaviour (m7-stgsingle27 r1). Cue of the Boat Shop entry scene table D_8010CEEC (header 0x01900201, script 1 row 2). On tick f10 0 clears mask 2 of the f28 actor f00 and sets the f2C actor heading f56 to 0x872. |
| `st0d 0x80102B14` (type) | `St0dVertexRec` (`vtx`) | type | behaviour (m7-matchsweep4 r1; extent cut to 20 in m7-matchsweep4fix r1): 20 eight-byte vertices from +0x180 whose pad halfword `func_80102B14` sets to a brightness (0x4210, 0xC210); 0x220..0x2C7 opaque (`pad220`), no handler of the kind reads it |
| `st0d 0x801060A4` | `func_801060A4` (retained) | func | m7-solsw11 r1: random action chooser; actor identity unknown; readable action/countdown locals and three-field tail; FUNCTIONAL (D7 countdowns pointer refused, m7-mfdemote1b) |

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0d 0x80108468`, `st0a 0x80108334`, `st0b 0x80109CB0`, `st17 0x80101A14` | `Stg_rowtab_create` | func | behaviour: allocates a record with `func_80031418`, initialises it as a table of 1..6 rows: a contiguous tag-byte array (record + 0x8C + row) and, 0x80 bytes apart from record + 0x9C, eight 0x10-byte entries per row whose bytes +0..+7 are written (the table's reader is not identified), returns it or NULL |

### The m7-ovlbig1 r1 conversions (lane 3, 2026-10-25): names kept

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `st0d 0x80101644` | same | func | kept: the start-up state machine of an st0d record (state byte f05); the caller was not seen, so no name |

### m7-stageasm7-r1 (2026-10-29)

| Address | New name | Kind | Source |
|---|---|---|---|
| `st0d 0x801042D0` | same; parameters `rec`, `aim`, local `fx` | func | behaviour: FUNCTIONAL (372 B vs 364 B device-free, test `st0d_func_801042D0.c`, twin `st0b 0x80111E90`); starts an aim state: position copied into the aim record (`aim`) shifted << 16, entry table picked by f03, two effect slots, row table at +0x14; no name proposed |

### m7-stageasm27-r2 naming pass

| `st0d 0x8010A670` | `func_8010A670` kept (no honest name yet) | func | MATCHING (m7-macretry1 r1): spawns a linked child record, then resets the record's matrix at +0x18 and turns it about Y by f0F. Local `child` already readable. Which object it is is not known. |
| `st0d 0x801060A4` | `Stg_near_mode2_pick` (was `func_`) | func | m7-stgname4 r1: behaviour: state 1 of the near-actor mode-2 table (Stg_near_mode2_run): draws a step from D_8010E31C (rand): 0 walk (state 2 or 3 by f35E; run speed and animation 2 with f0D mask 0x08, else walk), 1 pause (state 4, idle animation), 2 turn around (f364 = f56 + 0x800, state 5); sets the countdown f350 from a random entry of the chosen D_8010E32C row. FAKEMATCH(countdown-row): rename only, body unchanged |

| `st0d 0x80100BA4` | `Stg_configure_boat_shop_tile` | func | Applied by m7-stgapply1 r1 (ruling 23; the m7-stgsingle4 proposal). The area setups call it to set the tile state and create the case-specific actors. `Map_cell_tile` indexes components at indices 0 and 2 through a halfword pointer cast from `StgPos`. |
| `st0d 0x8010134C` | `Stg_place_boat_shop_scene_actors` (proposed) | func | `D_8010CEEC[8]` callback at 0x8010CF30 places three actors, frees a fourth and repositions the second actor at pass 0x82. The scene's pointers still need proof of successful allocation and lifetime. |

### m7-solsw136 r1

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `st0d func_80102068` | `func_80102068` (retained) | func | Behaviour (m7-solsw127 r1): Copies the actor motion to its previous-frame fields, dispatches D_8010D440[f08] with its init cursor, then updates the animation when fAC changes. The actor kind is unidentified, and the st17 family member is outside this pool. |
| `st0d func_80103828` | `func_80103828` (retained) | func | Behaviour (m7-solsw127 r1): Copies actor motion to its previous-frame fields, calls the state and init-script steps, then updates animation when fAC changes. The actor kind is unidentified; the function and shared globals retain their address names. |

### m7-retry16e r2

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `st0d 0x80108468` | `Stg_rowtab_create` | func | kept (m7-frc2, MATCHING now; the name and the long comment stand). Locals already readable. |

| `st0d 0x80109498` | `func_80109498` | func | kept (m7-rul111i r2, MATCHING): Writes a spark quad from the life-indexed UV table and the supplied color. It runs only in the first two phases; the spark family has no established name. |
| `st0d 0x80104C9C` | `Stg_step_stage_exit_when_bound` (was `func_80104C9C`) | func | named by m7-stgapply43 r1 (both copies with st0b `func_8011285C`, one commit; the row in its section at the end of this file; the "camera" entry is the stage request). Earlier: kept (m7-remb1f r1, MATCHING): runs the player handover/camera sequence; its actor kind is unidentified. Locals `player`, `sound_id`, `set_flag_id`, `test_flag_id`, `camera_entry` replace register names. Camera fields and tables keep offset names pending field identity. |
| `st0d 0x8010A670` | `func_8010A670` | func | kept (m7-remb1f r1, MATCHING): allocates the companion record, copies its pose and initializes the parent matrix. Existing `rec` and `child` are descriptive; actor identity and dispatch role are unidentified, so global and field names remain. |
| `st0d 0x8010390C` | `Stg_step_scene_animation` | func | behaviour (m7-remh0 r1, MATCHING): advances the animation script against the scene phase/tick, applies movement and yaw, and selects the next script. Locals `fixed_step`, `position_step`, `scene_tick` describe their values; actor identity, script tables and shared fields retain offset names. |
| `st0d 0x80109944` | `St0d_animation_preview_init` | func | behaviour (m7-partstore1 r1, MATCHING): initializes the kind 0x55 preview actor and its selector. [Dispatch and field proof](../hard/hard-m7-partstore1.md#st0d-animation-preview) |
| `st0d 0x80101F14` | `St0d_animation_preview_setup` | func | st0d body allocates kind 0x55 with func_80031418 and configures camera and player state; kind-to-preview dispatch in docs/hard/hard-m7-partstore1.md, st0d animation preview |
| `st0d 0x80109A38` | `St0d_animation_preview_step` | func | st0d D_8010E4D4[1] via func_80109BB0, kind 0x55; setup is St0d_animation_preview_init; dispatch and +0x360 selector in docs/hard/hard-m7-partstore1.md |
| `st0d 0x80101E74` | `St0d_set_preview_player_pose` | func | st0d direct call from St0d_animation_preview_setup; savedFix, savedPos and savedRot offsets in include/plwork.h; Actor_step_scripted_pose reads them in player mode 3 |

### m7-stgfn1 r1: stage FUNCTIONAL functions named

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0d 0x80108040` | `Stg_camera_scene_step` (was `func_80108040`) | func (FUNCTIONAL) | m7-stgfn1 r1: behaviour: proposal in its comment applied. |

### m7-stgfn2 r1: stage FUNCTIONAL functions named

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0d 0x8010B29C` | `Stg_draw_slot_pair_spiral` | func (proposed) | not applied: m7-stgfn2fix r1 took st0d's rename back. The rename edits the call in its MATCHING caller `func_8010B08C`, which brings that caller into the lint range, and the caller forms its `tab` byte view (`rec + 0x28`) before the `rsin`/`rcos` calls (devicelint D7 early-address); formed at its use it does not match (9 to 22 differing lines in 8 measured forms), so the rename waits for a task that repairs or demotes the caller. Same family and behaviour as st0b's row. |
| `st0d:func_80103474` | `St0d_step_boat_shop_timed_actor` | func | Behaviour (m7-stgsingle8 r1). D_8010D5D8[1] via func_801029D4. func_80103690 and func_801036B8 start the two script cursors, with separate entries selected by the Boat Shop scene counter f10. |
| `st0d:func_80102628` | `St0d_step_boat_shop_actor_scene_cues` | func | Behaviour (m7-stgsingle8 r1). D_8010D440[2] via func_80102068. The scene phase and tick at f09 and f10 select animations 0x17 through 0x1A and scripts through func_8010283C and func_80102864. |
| `st0d:func_80102210` | `St0d_step_boat_shop_actor_motion_cues` | func | Behaviour (m7-stgsingle8 r1). D_8010D440[1] via func_80102068; selects animations 0x11 through 0x16, moves through func_8002FEA4 and starts scripts through func_8010283C and func_80102864. Stage 13 is the Boat Shop in docs/stages.md. |
| `st0d:func_80102F88` | `St0d_step_boat_shop_actor_walk_cues` | func | Behaviour (m7-stgsingle8 r1). D_8010D5E0[2] via func_80102AD4; follows D_800C4C48 and calls func_80103690 and func_801036B8 for the paired scripts. Movement in phases 1 and 2 uses the Z position and func_8002FEA4. |

### m7-stgpair1 r1: stage families of 2 or 3 copies named

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0d 0x801050E8` | `Stg_circle_around_start_point` (was `func_801050E8`) | func | m7-stgpair1 r1: behaviour: a table handler: on f08 0 the centre, radius (f0D * 10) and signed step (f0E, f0F) go to the area at +0xCC; then each call advances the angle and places pos at centre + radius * (rsin, rcos), with RotMatrixYXZ and ScaleMatrix. |

### m7-stgpair3 r1: stage families of 2 or 3 copies named

| `st0d 0x8010B29C` | `Stg_draw_slot_pair_spiral` | func (proposed) | not applied: m7-stgfn2fix r1 took st0d's rename back. The rename edits the call in its MATCHING caller `func_8010B08C`, which brings that caller into the lint range, and the caller forms its `tab` byte view (`rec + 0x28`) before the `rsin`/`rcos` calls (devicelint D7 early-address); formed at its use it does not match (9 to 22 differing lines in 8 measured forms), so the rename waits for a task that repairs or demotes the caller. Same family and behaviour as st0b's row. |
| `st0d:func_80103474` | `St0d_step_boat_shop_timed_actor` | func | Behaviour (m7-stgsingle8 r1). D_8010D5D8[1] via func_801029D4. func_80103690 and func_801036B8 start the two script cursors, with separate entries selected by the Boat Shop scene counter f10. |
| `st0d:func_80102628` | `St0d_step_boat_shop_actor_scene_cues` | func | Behaviour (m7-stgsingle8 r1). D_8010D440[2] via func_80102068. The scene phase and tick at f09 and f10 select animations 0x17 through 0x1A and scripts through func_8010283C and func_80102864. |
| `st0d:func_80102210` | `St0d_step_boat_shop_actor_motion_cues` | func | Behaviour (m7-stgsingle8 r1). D_8010D440[1] via func_80102068; selects animations 0x11 through 0x16, moves through func_8002FEA4 and starts scripts through func_8010283C and func_80102864. Stage 13 is the Boat Shop in docs/stages.md. |
| `st0d:func_80102F88` | `St0d_step_boat_shop_actor_walk_cues` | func | Behaviour (m7-stgsingle8 r1). D_8010D5E0[2] via func_80102AD4; follows D_800C4C48 and calls func_80103690 and func_801036B8 for the paired scripts. Movement in phases 1 and 2 uses the Z position and func_8002FEA4. |
| `st0d:func_80100F00` | `St0d_step_scene_callback_until_input` | func | Behaviour (m7-stgsingle9 r1). D_8010C840[1] waits for readiness, installs D_8010CEEC and runs its callback until the input gate from func_8001DE84 or the 0xFF advance sentinel. |
| `st0d:func_80107EF8` | `St0d_init_camera_scene_actor` | func | Behaviour (m7-stgsingle9 r1). The enclosing update calls this at f08 zero and Stg_camera_scene_step thereafter. Registers the model according to f0C, aligns it to the ground with func_80048E6C and loads the five scene arguments by variant. |
| `st0d:func_80102C00` | `St0d_step_boat_shop_timed_actor_cues` | func | Behaviour (m7-stgsingle9 r1). D_8010D5E0[1] via func_80102AD4 follows func_80102B14 and precedes St0d_step_boat_shop_actor_walk_cues. Reads the common scene phase and tick to set animation, model and movement cues. |
| `st0d:func_80100DF0` | `St0d_step_boat_repair_scene_start` | func | Applied by m7-stgapply17 r1 (ruling 23; the m7-stgsingle9 r1 proposal; its D16 store is now a named macro, driven by the functest stgapply17_d16). m7-stgsingle9 r1. D_8010C840[0] installs the repair scene records and waits for player readiness before requesting CD item 0x12. Extentlint flagged the existing word view over f0C and raw player flag read. |
| `st0d:func_80101C64` | `St0d_step_boat_shop_entry_fade` | func | Applied by m7-stgapply7 r1 (ruling 23; the m7-stgsingle9 r1 proposal). m7-stgsingle9 r1. D_8010D258[5] queues entry 5 and fades at 0xFE. The existing raw access to Player_work byte 0 triggers extentlint. |
| `st0d:func_80101D3C` | `St0d_step_boat_shop_entry_short_fade` | func | Applied by m7-stgapply7 r1 (ruling 23; the m7-stgsingle9 r1 proposal). m7-stgsingle9 r1. D_8010D430[1] queues entry 5 and fades at 0xDD. The existing raw access to Player_work byte 0 triggers extentlint. |

### m7-stgpair2 r1: stage families of 2 or 3 copies named

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0d 0x80104444` | `Stg_aim_state_follow_path` (was `func_80104444`) | func | m7-stgpair2 r1: as the st0b row (identical 956 B asm) |
| `st0d 0x80104800` | `Stg_aim_load_path_step` (was `func_80104800`) | func | m7-stgpair2 r1: as the st0b row (identical 332 B asm) |
| `st0d 0x8010134C` | `St0d_place_boat_shop_entry_actors` (was `func_8010134C`) | func | Behaviour (m7-stgsingle18 r1). Boat Shop entry scene table D_8010CEEC + 0x44, after cue header 0x02440101 (script 1, row 1; St0d_step_boat_shop_spawn_cue is row 0). On the first tick it places the scene's f24, f28 and f2C actors (position, 16.16 position, f56) and defers the f30 actor's free; at tick 0x82 it moves the f28 actor again. |
| `st0d 0x801006EC` | `St0d_step_first_visit_flag_11_transition` (was `func_801006EC`) | func | Behaviour (m7-stgsingle18 r1). Area 4 of the Boat Shop area table D_8010C33C, beside St0d_step_entry_flag_606_transition at [0]. While scene flag 0x11 is clear it sets it, starts transition 0x20 through func_8001DDE4 and selects flag 0x2EA in the 0x2E0..0x2EB group (func_8001E390, the st0d first-time setup in its row). |
| `st0d 0x8010072C` | `St0d_step_entry_flag_605_transition` (was `func_8010072C`) | func | Behaviour (m7-stgsingle18 r1). Area 0 of the Boat Shop area table D_8010C354. Step 0 spawns list D_8010C788 and runs func_80100BA4(2); step 1 waits for scene flag 0x605, then starts transition 0x22 and marks the step 0xFF. |
| `st0d 0x80101E04` | `St0d_load_boat_shop_stage_request` | func | Applied by m7-stgapply17 r1 (ruling 23; the m7-stgsingle18 r1 proposal; the caller func_80101644's D16 store is now a named macro, driven by the functest stgapply17_d16). Not applied (m7-stgsingle18fix r1): its caller func_80101644 holds a D16 cast-wide store at +0xC of StgRec; the name waits for a separately reviewed caller fix. Behaviour (m7-stgsingle18 r1). Writes the Stg_req record (collide_moji_hud.c layout): mode -1, stage 0xD, destination (0x700, -0x25C, -0x4AA), the given entry, b18/b19 = 0xFF, the same field set St19_load_stage_request writes for st19. Callers func_80101644, func_80101BE8, func_80101C64 and func_80101D3C pass entries 3 and 5. |
| `st0d 0x80100D54` | `St0d_set_stage_entry_request` (was `func_80100D54`) | func | Behaviour (m7-stgsingle18 r1). Writes the Stg_req record: mode 2, the given stage and entry, zero destination and angle, b19 = 0xA, b18 = 2 (the values St0d_set_boat_shop_entry_request mode 2 uses). Its caller St0d_step_entry_flag_606_transition passes stage 0xD, entry 4. |

### m7-stgpair6 r1: proposals for stage families of 2 or 3 copies (ruling 21: no code change)

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0d:func_801088C8` | `Stg_spark_groups_step_six` | func | Applied by m7-stgapply55 r1 (ruling 23; this m7-stgpair6 r1 proposal, all four copies of family 357 in one commit with st17 `0x80101E74`, the fourth copy `tools/families.py --extent` finds; the section `m7-stgapply55 r1` below lists them). m7-stgpair6 r1: as the st0a row (identical 452 B asm). |
| `st0d:func_80108A8C` (applied by m7-stgapply67 r1: the family-358 row at the end of this table) | `Stg_spark_groups_step` | func | m7-stgpair6 r1: as the st0a row (identical 444 B asm). |
| `st0d:func_8010288C` | `Stg_step_model_row_script_pair_7E` | func | m7-stgpair6 r1 (328 B, 2 copies): behaviour: called once a frame by its stage step (st0d `src/ovl/st0d/boat_shop_scenes.c:1222`; m7-stgpair6fix r1, review #3); each call steps two byte-script cursors of the sub-record (scripts f04/f08, each with its index): 0x7E holds, 0x7F loops to 0; when the current byte changes, `func_8002D320` (main: copy a model row with a delta) on the record's model at f88 for rows 0x110010 or 0x130012 with the delta `func_8002D404(b, 0x2A, 0x33, 6)`. Applied by m7-stgunblock8 r1 from m7-stgpair6 r1; identifier-only, original MATCHING body retained. |
| `st0d:func_801036E0` | `Stg_step_model_row_script_pair_3F` (was `func_801036E0`) | func | named by m7-stgunblock4 r1 (family 806, every copy in one commit; ruling 23); the proposal: m7-stgpair6 r1 (328 B, 2 copies): behaviour: the same step as the row above with hold byte 0x3F and the delta `func_8002D404(b, 0x33, 0x37, 5)`; called once a frame by its stage step (`src/ovl/st0d/boat_shop_scenes.c:1546`), each call stepping two byte-script cursors (m7-stgpair6fix r1, review #3). |

### m7-stgpair7 r1: proposals for stage families of 2 or 3 copies (ruling 21: no code change)

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0d:func_8010AF94` | `Stg_slot_emitter_run_variant` | func | named by m7-stgapply38 r1 (all 2 copies, one commit; the proposal of m7-stgpair7 r1; ruling 23). m7-stgpair7 r1: as the st0b row (identical 124 B asm). |
| `st0d:func_8010B04C` | `Stg_slot_emitter_init` | func | named by m7-stgapply43 r1 (all 2 copies, one commit; the proposal of m7-stgpair7 r1; ruling 23). m7-stgpair7 r1: as the st0b row (identical 64 B asm). |
| `st0d:func_8010B08C` | `Stg_slot_emitter_spiral_step` | func (FUNCTIONAL) | kept a proposal by m7-stgapply43 r1 (its rename, ea1fd02fb0, undone in the next commit: st0d `func_8010B08C` carries a devicelint D7 early-address finding at BASE, so the rename would bring an inherited finding into the range). m7-stgpair7 r1: as the st0b row (identical 496 B asm). Applied by m7-stgunblock8 r1 from m7-stgpair7 r1; original C retained FUNCTIONAL after the measured inherited-device retry. |
| `st0d:func_8010B544` (proposed; applied by m7-stgapply15 r1) | `Stg_slot_emitter_spread_step` | func | m7-stgpair7 r1: as the st0b row (identical 420 B asm). |
| `st0d:func_8010B9B8` | `Stg_slot_emitter_single_step` | func | named by m7-stgapply38 r1 (all 2 copies, one commit; the proposal of m7-stgpair7 r1; ruling 23). m7-stgpair7 r1: as the st0b row (identical 400 B asm). |
| `st0d:func_8010BB48` | `Stg_draw_slot_single` | func | named by m7-stgapply43 r1 (all 2 copies, one commit; the proposal of m7-stgpair7 r1; ruling 23). m7-stgpair7 r1: as the st0b row (identical 264 B asm). |

### m7-stgpair8 r1: proposals for stage families of 2 or 3 copies (ruling 21: no code change)

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0d:func_80104A48` (proposed; applied by m7-stgapply15 r1) | `Stg_hover_bob_frame_update` | func | m7-stgpair8 r1: as the st0b row (identical 408 B asm). |
| `st0d:func_80103D74` | `Stg_variant_dispatch` | func | named by m7-stgapply43 r1 (all 2 copies, one commit; the proposal of m7-stgpair8 r1; ruling 23). m7-stgpair8 r1: as the st0b row (identical 60 B asm). |
| `st0d:func_80109714` | `Stg_step_oscillating_actor` (was `func_80109714`) | func | named by m7-stgunblock4 r1 with the `st0b:func_8010AF98` copy (family 828); the proposal: m7-stgpair8 r1: as the st0b row (identical 288 B asm). |

### m7-stgpair9 r1: proposals for stage families of 2 or 3 copies (ruling 21: no code change)

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0d:func_80103FF4` | `Stg_bob_accelerate_step` | func | named by m7-stgapply43 r1 (all 2 copies, one commit; the proposal of m7-stgpair9 r1; ruling 23). m7-stgpair9 r1: same family as the st0b row (400 B; see the section note on the relocation mask). |
| `st0d:func_80104184` | `Stg_aim_frame_update` | func | named by m7-stgapply43 r1 (all 2 copies, one commit; the proposal of m7-stgpair9 r1; ruling 23). m7-stgpair9 r1: same family as the st0b row (332 B; see the section note on the relocation mask). |
| `st0d:func_80103DB0` | `Stg_bob_accelerate_frame_update` | func | named by m7-stgapply43 r1 (all 2 copies, one commit; the proposal of m7-stgpair9 r1; ruling 23). m7-stgpair9 r1: same family as the st0b row (300 B; see the section note on the relocation mask). |
| `st0d:func_80103EDC` | `Stg_bob_init_spawn_fx_pair` | func | named by m7-stgapply36 r1 (all 2 copies, one commit; the proposal of m7-stgpair9 r1, source below; ruling 23). m7-stgpair9 r1: same family as the st0b row (280 B; see the section note on the relocation mask). |
| `st0d:func_80104F40` | `Stg_bob_frame_update_no_hit` | func | named by m7-stgapply38 r1 (all 2 copies, one commit; the proposal of m7-stgpair9 r1; ruling 23). m7-stgpair9 r1: same family as the st0b row (280 B; see the section note on the relocation mask). |
| `st0d:func_8010494C` | `Stg_actor_queue_near_pair` | func | named by m7-stgapply43 r1 (all 2 copies, one commit; the proposal of m7-stgpair9 r1; ruling 23). m7-stgpair9 r1: same family as the st0b row (252 B; see the section note on the relocation mask). |

### m7-stgpair10 r1: proposals for stage families of 2 or 3 copies (ruling 21: no code change)

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0d:func_80104BE0` | `Stg_hover_bob_init` | func | named by m7-stgapply36 r1 (all 2 copies, one commit; the proposal of m7-stgpair10 r1, source below; ruling 23). m7-stgpair10 r1: same family as the st0b row (188 B; see the section note on the relocation mask). Its f10 table: `D_8010DC08`. |
| `st0d:func_80105058` | `Stg_bob_hover_or_hold` | func | named by m7-stgapply38 r1 (all 2 copies, one commit; the proposal of m7-stgpair10 r1; ruling 23). m7-stgpair10 r1: same family as the st0b row (144 B; see the section note on the relocation mask). |

| Members (overlay:function; "(row)" = has a row) | Size (one copy) | Rows |
|---|---|---|
| `st0d:func_80102068` (row), `st17:func_80108A28` | 256 B | rows for the members marked (row) only |

### m7-stgname15 r1: proposals for stage families of 4 or more copies (ruling 21 still in force)

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0d 0x80100454`, `0x80100534`, `0x80100668`, `0x801007B0` | `St0d_spawn_list_and_set_flags_7E1_7E3_C30C`, `_C324`, `_C33C`, `_C354` (was `func_`) | func | Applied by m7-stgapply37 r1 (ruling 23; the m7-stgname15 r1 proposal, all four copies in one commit; each address checked as slot 1 of its table, in the order given). m7-stgname15 r1 (family 396, 132 B, four copies, all in st0d, the Boat Shop; m7-stgname14 r1 left this family for a name per table slot): behaviour: when f05 == 0 it spawns the list (`func_8001DF10`; D_8010C778 for the first three, D_8010C790 for the fourth), then, as two separate tests, sets scene flag 0x7E1 (`func_8001DA8C`, proposed `Sce_flag_set`) when `Sce_flag_test(0x31) == 0` and flag 0x7E3 when `Sce_flag_test(0x32) == 0`, and adds 1 to f05; with f05 != 0 it does nothing. Each is slot 1 (+0x4) of its entry table (D_8010C30C, D_8010C324, D_8010C33C, D_8010C354; slot 0 of D_8010C33C and D_8010C354 are `St0d_step_entry_flag_606_transition` and `St0d_step_entry_flag_605_transition`). File: st0d `text.c`. |
| `st0d 0x80100834`, `0x801008E4`, `0x80100994`, `0x80100A44`, `0x80100AF4` | `St0d_spawn_list_and_tile_mode_3_<table>`: `_C36C`, `_C384`, `_C39C`, `_C3B4`, `_C3CC` (was `func_`) | func | Applied by m7-stgapply39 r1 (ruling 23; the m7-stgname15 r1 proposal, all five copies in one commit; each address checked as slot 0 of its table, in the order given). m7-stgname15 r1 (family 323, 92 B, five copies, all in st0d; left by m7-stgname14 r1 as above): behaviour: when f04 == 0 it spawns its list (D_8010C798 for the first two, then D_8010C7A8, D_8010C7B8, D_8010C7C8), calls `func_80100BA4(3)` (`Stg_configure_boat_shop_tile`, proposal: mode 3 makes the case-3 actor with f0D = 2 and sets the tile key) and adds 1 to f04; with f04 != 0 it does nothing. Slot 0 of D_8010C36C, D_8010C384, D_8010C39C, D_8010C3B4, D_8010C3CC. File: st0d `text.c`. |
| `st0d 0x80100890`, `0x80100940`, `0x801009F0`, `0x80100AA0`, `0x80100B50` | `St0d_spawn_list_once_<table>`: `_C36C`, `_C384`, `_C39C`, `_C3B4`, `_C3CC` (was `func_`) | func | Applied by m7-stgapply39 r1 (ruling 23; the m7-stgname15 r1 proposal, all five copies in one commit; each address checked as slot 1 of its table, in the order given). m7-stgname15 r1 (family 326, 84 B, five copies, all in st0d; left by m7-stgname14 r1 as above): behaviour: when f05 == 0 it spawns its list (D_8010C7A0 for the first two, then D_8010C7B0, D_8010C7C0, D_8010C7D0) and adds 1 to f05; with f05 != 0 it does nothing. Slot 1 (+0x4) of the same five tables as the row above. File: st0d `text.c`. |

### m7-stgapply19 r1: new stage families of 2 or 3 copies, proposed and applied (ruling 23, live claims only)

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0d 0x801003F8`, `st0d 0x801004D8` | `St0d_spawn_area_list_and_boat_shop_mode_0_once_a`, `_b` | func | proposed and named by m7-stgapply19 r1 (92 B, 2 copies, one unit, `text.c`; slot 0 of the area handler tables `D_8010C30C` and `D_8010C324`). Behaviour: once (f04 0 -> 1): spawns the area actor list `D_8010C770` (`func_8001DF10`) and sets the boat-shop record up in mode 0 (`Stg_configure_boat_shop_tile(0)`). |

### m7-extfam1 r1: the family name on the unnamed copies `tools/families.py --extent` finds

| Address | Name | Kind | Evidence |
|---|---|---|---|
| `st0d 0x8010B29C` | `Stg_draw_slot_pair_spiral` (was `func_8010B29C`) | func (family) | m7-extfam1 r1: same masked body as the named copies st0b (`tools/families.py --extent`). Draws two effect packets on a growing circle around the record (the slot pair spiral). FUNCTIONAL like the st0b copy, with its own functest (moved to `st0d_Stg_draw_slot_pair_spiral.c`); named with `--allow-asm` as the st0b copy was. |

### m7-stgapply49 r1: single-copy st00-st0f renames (item 3, new names, 2026-11-24)

| Old | New | Kind | Source |
|---|---|---|---|
| `st0d:func_80102B14` | `St0d_init_boat_shop_script_actor` | func | m7-stgapply49 r1 (236 B, `text.c`; new, item 3; converted by m7-matchsweep4 r1, which also typed `St0dVertexRec`). State 0 of `D_8010D5E0` = {this, `St0d_step_boat_shop_timed_actor_cues`, `St0d_step_boat_shop_actor_walk_cues`}, the table `St0d_dispatch_boat_shop_actor_state` runs for `St0d_run_boat_shop_script_actor`: flag 2, scale/colour, the 20 vertex shades (+0x180, the last 0xC210), animation 1, clears the script record's first two halfwords, starts its two script cursors (`func_80103690`, `func_801036B8`, as in `St0d_step_boat_shop_timed_actor`), next state. Functest moved to `src/pc/functest/st0d_St0d_init_boat_shop_script_actor.c` |

### m7-stgapply51 r1: single-copy st00-st0f renames (item 3 new names and one m7-stgnamesw1 r1 pool row, 2026-11-24)

| Old | New | Kind | Source |
|---|---|---|---|
| `st0d:func_80103828` | `St0d_run_scene_animation_actor` | func | m7-stgapply51 r1 (228 B, `text.c`; new, item 3; its "retained" row (m7-solsw127 r1: the actor kind is unidentified) stays as written: the name is the behaviour). The handler at `D_8010BC94` (its one entry; the per-kind list at `D_8010BE28` points to it), the one-cursor twin of `St0d_run_boat_shop_script_actor` (`D_8010BC90`): saves the previous pose (pos2, fix2, rot2, fAD), steps `Stg_step_scene_animation` with `Scene_work` and the script record at f4E0, steps `St0d_step_model_row_script_7E`, then restarts the animation fAC when it changed (`func_800322A8`), else steps it (`func_80032488`). Declaration in `near_actors_and_awards.c`; functest moved with it. |

### m7-stgapply61 r1: single-copy st00-st0f renames (2026-11-24)

| Old | New | Kind | Source |
|---|---|---|---|
| `st0d:func_80101644` | `Stg_step_boat_shop_opening` | func | m7-stgapply61 r1: the proposal applied (its row above; 880 B, `text.c`). Row 0 of `D_8010CF54`: the Boat Shop's opening (`docs/stages.md`): branches on the first-visit flag 0x12, places the player, loads the scene rows and waits for their CD reads. The +0xC wide store (D16) that held it is now `STG_SET_BYTE_QUAD` (devicelint clean); master's duplicated comment above it was dropped. |

### m7-stgunblock6 r1: new 2- and 3-copy family names (2026-11-25)

| `st0d 0x80102068`, `st17 0x80108A28` | `Stg_step_scene_model_scripts_and_animation` (was st0d `func_80102068`, st17 `func_80108A28`) | func | m7-stgunblock7 r1, proposed and applied; behaviour from both C bodies and table callers, full-extent 256 B masked family (two copies). Saves motion and animation history, calls the f08 scene handler with the +0x4E0 cursor, steps its model-row script pair, then selects or advances the animation. The script step uses the overlay-specific scale pair; the name covers that common operation. D7 FAKEMATCH markers and registered fixtures retained; identifier-only bodies. |

## m7-stgapply74fix r1: group 9

| Symbol | Name | Kind | Source |
|---|---|---|---|
| `st0d:func_80100DB4` | `Stg_dispatch_f04` | func | behaviour: Calls this record's f04-indexed table entry with the record. Per-copy source comment identifies its own tables/callees; suffixes follow address order within the overlay. |
| `st0d:func_80101608` | `Stg_dispatch_f04_b` | func | behaviour: Calls this record's f04-indexed table entry with the record. Per-copy source comment identifies its own tables/callees; suffixes follow address order within the overlay. |

## m7-stgapply74fix r1: group 17

| Symbol | Name | Kind | Source |
|---|---|---|---|
| `st0d:func_8010283C` | `Stg_start_first_script_cursor` | func | behaviour: Starts the first script cursor: clear fE and fC, set fD to -1, and select the indexed script word for f04. Per-copy source comment identifies its own tables/callees; suffixes follow address order within the overlay. |
| `st0d:func_80103690` | `Stg_start_first_script_cursor_b` | func | behaviour: Starts the first script cursor: clear fE and fC, set fD to -1, and select the indexed script word for f04. Per-copy source comment identifies its own tables/callees; suffixes follow address order within the overlay. |
| `st0d:func_80103C90` | `Stg_start_first_script_cursor_c` | func | behaviour: Starts the first script cursor: clear fE and fC, set fD to -1, and select the indexed script word for f04. Per-copy source comment identifies its own tables/callees; suffixes follow address order within the overlay. |

## m7-stgapply74fix r1: group 19

| Symbol | Name | Kind | Source |
|---|---|---|---|
| `st0d:func_80102864` | `Stg_start_second_script_cursor` | func | behaviour: Starts the second script cursor: clear f11 and fF, set f10 to -1, and select the indexed script word for f08. Per-copy source comment identifies its own tables/callees; suffixes follow address order within the overlay. |
| `st0d:func_801036B8` | `Stg_start_second_script_cursor_b` | func | behaviour: Starts the second script cursor: clear f11 and fF, set f10 to -1, and select the indexed script word for f08. Per-copy source comment identifies its own tables/callees; suffixes follow address order within the overlay. |

## m7-stgapply74fix r1: group 446

| Symbol | Name | Kind | Source |
|---|---|---|---|
| `st0d:func_80108758` | `Stg_set_f89_low6` | func | behaviour: Stores the low six bits of value in f89. Per-copy source comment identifies its own tables/callees; suffixes follow address order within the overlay. |

| `st0d 0x80102068`, `st17 0x80108A28` | `Stg_step_scene_model_scripts_and_animation` (was st0d `func_80102068`, st17 `func_80108A28`) | func | m7-stgunblock7 r1, proposed and applied; behaviour from both C bodies and table callers, full-extent 256 B masked family (two copies). Saves motion and animation history, calls the f08 scene handler with the +0x4E0 cursor, steps its model-row script pair, then selects or advances the animation. The script step uses the overlay-specific scale pair; the name covers that common operation. D7 FAKEMATCH markers and registered fixtures retained; identifier-only bodies. |

### m7-stgapply77 r1: remaining f09 phase dispatchers

| `st0d 0x80102068`, `st17 0x80108A28` | `Stg_step_scene_model_scripts_and_animation` (was st0d `func_80102068`, st17 `func_80108A28`) | func | m7-stgunblock7 r1, proposed and applied; behaviour from both C bodies and table callers, full-extent 256 B masked family (two copies). Saves motion and animation history, calls the f08 scene handler with the +0x4E0 cursor, steps its model-row script pair, then selects or advances the animation. The script step uses the overlay-specific scale pair; the name covers that common operation. D7 FAKEMATCH markers and registered fixtures retained; identifier-only bodies. |

## m7-stgfam5plus5 r1: st0d individually evidenced wrappers

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0d 0x8010B27C` | `St0d_defer_record_48_free_B27C` (was `func_8010B27C`) | func | Applied by m7-stgfam5plus5 r1. New individual census name: sole direct callee `func_80031988`; releases its record to that pool, no constant arguments. Address suffix distinguishes this unit's wrappers. Callee semantics in `src/main/pool_bearing.c`. |

### m7-namepass1 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0d 0x8010B97C` | `St0d_dispatch_single_slot_emitter` (was `func_8010B97C`) | func | Behaviour (m7-namepass1 r1). The linked `D_801124E4` table selects the handler by `f08`. The handlers initialize the emitter, run the single-slot step and defer release. |
| `st0d 0x80107C94` | `Stg_near_stand_anim` (was `func_80107C94`) | func | Behaviour (m7-namepass1 r1). Near-actor stand and idle handlers store the result in fAC. Returns animation index 1 for low-byte kind 0x11 and 0 otherwise. All 13 in-scope copies have the same 16 linked bytes. |

### m7-namepass6 r1

| Address | Name | Kind | Source |
| --- | --- | --- | --- |
| `st0d 0x80101110` | `St0d_step_boat_shop_entry_cue_00_idle` (was `func_80101110`) | func | Behaviour (m7-namepass6 r1): the handler of row 0 of script 0 (cue header 0x00AA0000, word 1) in D_8010CEEC, the Boat Shop entry scene table that St0d_step_scene_callback_until_input installs at fA4 and runs each frame (existing comment of St0d_place_boat_shop_entry_actors). Empty body. Row naming as st06's message scene cue idles (namepass2): cue header byte 0 = script, byte 1 = row. |
| `st0d 0x801011BC` | `St0d_step_boat_shop_entry_cue_02_idle` (was `func_801011BC`) | func | Behaviour (m7-namepass6 r1): row 2 of script 0 (cue header 0x003C0200, word 5) in D_8010CEEC, after St0d_cue_place_pair_and_set_entry. Empty body. |
| `st0d 0x801011C4` | `St0d_step_boat_shop_entry_cue_03_idle` (was `func_801011C4`) | func | Behaviour (m7-namepass6 r1): row 3 of script 0 (cue header 0x01680300, word 7) in D_8010CEEC, before St0d_cue_place_boat_shop_actor. Empty body (a separate function from row 2's). |
| `st0d 0x80101BE0` | `St0d_step_boat_shop_first_visit_cue_00_idle` (was `func_80101BE0`) | func | Behaviour (m7-namepass6 r1): row 0 of script 0 (cue header 0x00960000, word 1) in D_8010D258, the table Stg_step_boat_shop_opening state 5 installs when f0B is 0; state 2 sets f0B = 0 when scene flag 0x12 is clear and then sets the flag (the first visit; f0B = 1 picks D_8010D430). Before St0d_cue_free_actors_and_load_3. Empty body. |
| `st0d 0x801053C4` | `St0d_step_kind_25_idle` (was `func_801053C4`) | func | Behaviour (m7-namepass6 r1): entry 0x25 (word 0x8010BEC0) of D_8010BE2C, the kind table Stg_install_kind_handlers stores at scratchpad 0x60; main Actor_step_pool_60 and Scene_release_spawned_actors call entry [kind]. Its other handlers are Stg_variant_dispatch (entry 0x12, word 0x8010BE74) and Stg_circle_around_start_point (entry 0x14, word 0x8010BE7C). Empty body. |

### m7-namepass12 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0d 0x8010E1E4` | `St0d_near_actor_handlers` (was `D_8010E1E4`) | data | `Stg_near_actor_run` at `src/ovl/st0d/near_actors_and_awards.c:410`. The f08 selector dispatches the actor. Named slots include [0] Stg_near_actor_init, [1] Stg_near_actor_step, [2] Stg_near_actor_release. Mirrors `Stg_near_actor_handlers` (family). |
| `st0d 0x8010E214` | `St0d_idle_state_handlers` (was `D_8010E214`) | data | `Stg_idle_run` at `src/ovl/st0d/near_actors_and_awards.c:553`. The state selector dispatches the actor. Named slots include [0] Stg_idle_wait_start, [1] Stg_idle_wait, [2] Stg_idle_action_end, [3] Stg_idle_anim_wait. Mirrors `Stg_idle_state_handlers` (family). |
| `st0d 0x8010E264` | `St0d_near_mode1_state_handlers` (was `D_8010E264`) | data | `Stg_near_mode1_run` at `src/ovl/st0d/near_actors_and_awards.c:615`. The state selector dispatches the actor. Named slots include [0] Stg_near_mode1_begin, [1] Stg_near_mode1_pick, [2] Stg_near_mode1_walk, [3] Stg_near_mode1_wait. Mirrors `Stg_near_mode1_state_handlers` (family). |
| `st0d 0x8010E300` | `St0d_near_mode2_state_handlers` (was `D_8010E300`) | data | `Stg_near_mode2_run` at `src/ovl/st0d/near_actors_and_awards.c:831`. The state selector dispatches the actor. Named slots include [0] Stg_near_mode2_begin, [1] Stg_near_mode2_pick, [2] Stg_near_mode2_walk, [3] Stg_turn_step. Mirrors `Stg_near_mode2_state_handlers` (family). |
| `st0d 0x8010E35C` | `St0d_wander_state_handlers` (was `D_8010E35C`) | data | `Stg_wander_run` at `src/ovl/st0d/near_actors_and_awards.c:1042`. The state selector dispatches the actor. Named slots include [0] Stg_wander_init, [1] Stg_wander_pick, [2] Stg_wander_walk, [3] Stg_wander_wait. Mirrors `Stg_wander_state_handlers` (family). |
| `st0d 0x8010E3C8` | `St0d_near_mode4_step_handlers` (was `D_8010E3C8`) | data | `Stg_near_mode4_run` at `src/ovl/st0d/near_actors_and_awards.c:1271`. The sub.cnt selector dispatches the actor. Named slots include [0] Stg_near_mode4_face_begin, [1] Stg_near_mode4_face_track, [2] Stg_near_mode4_face_anim_wait, [3] Stg_near_mode4_face_end. Mirrors `Stg_near_mode4_step_handlers` (family). |
| `st0d 0x8010E3D8` | `St0d_near_mode5_step_handlers` (was `D_8010E3D8`) | data | `Stg_near_mode5_run` at `src/ovl/st0d/near_actors_and_awards.c:1410`. The sub.cnt selector dispatches the actor. Named slots include [0] Stg_near_mode5_face_begin, [1] Stg_near_mode5_face_track, [2] Stg_near_mode5_face_end. Mirrors `Stg_near_mode5_step_handlers` (family). |
| `st0d 0x8010E3E4` | `St0d_near_mode6_step_handlers` (was `D_8010E3E4`) | data | `Stg_near_mode6_run` at `src/ovl/st0d/near_actors_and_awards.c:1491`. The sub.cnt selector dispatches the actor. Named slots include [0] Stg_near_mode6_begin, [1] Stg_near_mode4_face_track, [2] Stg_near_mode4_face_anim_wait, [3] Stg_near_mode4_face_end. Mirrors `Stg_near_mode6_step_handlers` (family). |
| `st0d 0x8010E3FC` | `St0d_near_mode7_step_handlers` (was `D_8010E3FC`) | data | `Stg_near_mode7_run` at `src/ovl/st0d/near_actors_and_awards.c:1568`. The sub.cnt selector dispatches the actor. Named slots include [0] Stg_near_mode7_camera_begin, [1] Stg_near_mode7_request_post, [2] Stg_near_mode7_face_track, [3] Stg_near_mode7_play_wait. Mirrors `Stg_near_mode7_step_handlers` (family). |
| `st0d 0x8010E410` | `St0d_near_mode8_step_handlers` (was `D_8010E410`) | data | `Stg_near_mode8_run` at `src/ovl/st0d/near_actors_and_awards.c:1678`. The sub.cnt selector dispatches the actor. Named slots include [0] Stg_near_mode8_face_begin, [1] Stg_near_mode8_face_track, [2] Stg_near_mode8_face_end. Mirrors `Stg_near_mode8_step_handlers` (family). |
| `st0d 0x8010E7A4` | `St0d_anim_handlers` (was `D_8010E7A4`) | data | `Stg_anim_run` at `src/ovl/st0d/near_actors_and_awards.c:2859`. The f08 selector dispatches the actor. Named slots include [0] Stg_anim_start, [1] Stg_anim_update. Mirrors `Stg_anim_handlers` (family). |
| `st0d 0x8011244C` | `St0d_award_a_handlers` (was `D_8011244C`) | data | `Stg_award_a_run` at `src/ovl/st0d/near_actors_and_awards.c:2974`. The f08 selector dispatches the actor. Named slots include [0] Stg_award_a_init, [1] Stg_award_a_update, [2] Stg_award_a_end. Mirrors `Stg_award_a_handlers` (family). |
| `st0d 0x80112458` | `St0d_award_a_subtype_handlers` (was `D_80112458`) | data | `Stg_award_a_update` at `src/ovl/st0d/near_actors_and_awards.c:3045`. The f03 selector dispatches the actor. Named slots include [0] Stg_award_a_state_run, [1] Stg_award_a_part_pose, [2] Stg_award_a_part_move. Mirrors `Stg_award_a_subtype_handlers` (family). |
| `st0d 0x80112464` | `St0d_award_a_mode_handlers` (was `D_80112464`) | data | `Stg_award_a_state_run` at `src/ovl/st0d/near_actors_and_awards.c:3076`. The f09 selector dispatches the actor. Named slots include [0] Stg_award_a_wait, [1] Stg_award_a_give, [2] Stg_award_a_turn. Mirrors `Stg_award_a_mode_handlers` (family). |
| `st0d 0x8011248C` | `St0d_award_b_handlers` (was `D_8011248C`) | data | `Stg_award_b_update` at `src/ovl/st0d/near_actors_and_awards.c:3418`. The f08 selector dispatches the actor. Named slots include [0] Stg_award_b_init, [1] Stg_award_b_wait, [2] Stg_award_b_give, [3] Stg_award_b_end. Mirrors `Stg_award_b_handlers` (family). |
| `st0d 0x8010E4D4` | `St0d_animation_preview_handlers` (was `D_8010E4D4`) | data | `St0d_dispatch_animation_preview` at `src/ovl/st0d/near_actors_and_awards.c:2851`. The f08 selector dispatches to [0] St0d_animation_preview_init, [1] St0d_animation_preview_step. |
| `st0d 0x801124CC` | `St0d_spiral_emitter_handlers` (was `D_801124CC`) | data | `St0d_dispatch_spiral_emitter` at `src/ovl/st0d/near_actors_and_awards.c:3573`. The f08 selector dispatches to [0] Stg_slot_emitter_init, [1] Stg_slot_emitter_spiral_step, [2] St0d_defer_record_48_free_B27C. Mirrors `Stg_spiral_emitter_handlers` (family). |
| `st0d 0x801124D8` | `St0d_spread_emitter_handlers` (was `D_801124D8`) | data | `St0d_dispatch_spread_emitter` at `src/ovl/st0d/near_actors_and_awards.c:3732`. The f08 selector dispatches to [0] Stg_slot_emitter_init, [1] Stg_slot_emitter_spread_step, [2] St0d_defer_record_48_free_B27C. Mirrors `Stg_spread_emitter_handlers` (family). |
| `st0d 0x801124E4` | `St0d_single_emitter_handlers` (was `D_801124E4`) | data | `St0d_dispatch_single_slot_emitter` at `src/ovl/st0d/near_actors_and_awards.c:3846`. The f08 selector dispatches to [0] Stg_slot_emitter_init, [1] Stg_slot_emitter_single_step, [2] St0d_defer_record_48_free_B27C. Mirrors `Stg_single_emitter_handlers` (family). |
| `st0d 0x8010D5D8` | Proposal only: `St0d_boat_shop_script_actor_subtype_handlers` for `D_8010D5D8` | data | `St0d_run_boat_shop_script_actor` at `src/ovl/st0d/boat_shop_scenes.c:1537`; selector `f03`. The same identifier occurs in `include/ovl/st0c_decls.h`, `src/ovl/st0c/subgate_scene_and_near_actors.c`. |
| `st0d 0x8010E1F0` | Proposal only: `St0d_near_actor_mode_handlers` for `D_8010E1F0` | data | `Stg_near_actor_step` at `src/ovl/st0d/near_actors_and_awards.c:519`; selector `f09`. The same identifier occurs in `src/ovl/st11/sprite_fx_tile_cube.c`. |

### m7-namepass15 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0d 0x8010E168` | `St0d_near_walk_speeds` (was `D_8010E168`) | data | Family copy (m7-namepass15 r1) of `near_walk_speeds`: one stem per stage-shared role; stem source `Flutter_near_walk_speeds` (docs/naming/st1b.md:320 at BASE); stem choice: one stem; evidence: same role-specific reader `Stg_near_move_speed`, identical bytes; overlay data names carry `St<NN>_` (docs/naming.md, line 37). Old row: none. |
| `st0d 0x8010E224` | `St0d_idle_wait_delays` (was `D_8010E224`) | data | Family copy (m7-namepass15 r1) of `idle_wait_delays`: one stem per stage-shared role; stem source `Flutter_idle_wait_delays` (docs/naming/st1b.md:301 at BASE); stem choice: one stem; evidence: same role-specific reader `Stg_idle_wait_start`, identical bytes; overlay data names carry `St<NN>_` (docs/naming.md, line 37). Old row: none. |
| `st0d 0x8010E1F0` | `St0d_near_actor_mode_handlers` (was `D_8010E1F0`) | data | Family copy (m7-namepass15 r1): one stem per stage-shared role; kept stem `near_actor_mode_handlers` from `St03_near_actor_mode_handlers` (docs/naming/st03.md:628); stem choice: namepass11 st00..st05; evidence: slots. Old row: none (was an address name). |
| `st0d 0x8010E694` | `St0d_anim_scripts` (was `D_8010E694`) | data | Family copy (m7-namepass15 r1): one stem per stage-shared role; kept stem `anim_scripts` from `St14_anim_scripts` (docs/naming/st14.md:470); stem choice: namepass11 st00..st05; evidence: same role-specific reader `Stg_anim_start`; contents differ per unit. Old row: none (was an address name). |
| `st0d 0x8010C3FC` | `St0d_area_handler_rows` (was `D_8010C3FC`) | data | Family copy (m7-namepass15 r1): one stem per stage-shared role; kept stem `area_handler_rows` from `St14_area_handler_rows` (docs/naming/st14.md:469); stem choice: one stem; evidence: same role-specific reader `Stg_area_row_handler_run`; contents differ per unit. Old row: none (was an address name). |

### m7-namepass20 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0d 0x8010BC98` | `St0d_pool_20_handler_rows` (was `D_8010BC98`) | data | Family copy (m7-namepass20 r1) of stem `pool_20_handler_rows`: the same statement in `Stg_install_kind_handlers` at `src/ovl/st0d/boat_shop_scenes.c:55` reads `St14_pool_20_handler_rows` (st14), `St15_pool_20_handler_rows` (st15) in the other copies; identifier-only. |
| `st0d 0x8010BDF0` | `St0d_pool_40_handler_rows` (was `D_8010BDF0`) | data | Family copy (m7-namepass20 r1) of stem `pool_40_handler_rows`: the same statement in `Stg_install_kind_handlers` at `src/ovl/st0d/boat_shop_scenes.c:56` reads `St14_pool_40_handler_rows` (st14), `St15_pool_40_handler_rows` (st15) in the other copies; identifier-only. |
| `st0d 0x8010BE2C` | `St0d_pool_60_handlers` (was `D_8010BE2C`) | data | Family copy (m7-namepass20 r1) of stem `pool_60_handlers`: the same statement in `Stg_install_kind_handlers` at `src/ovl/st0d/boat_shop_scenes.c:57` reads `St14_pool_60_handlers` (st14), `St15_pool_60_handlers` (st15) in the other copies; identifier-only. |
| `st0d 0x8010BEC4` | `St0d_effect_kind_handlers` (was `D_8010BEC4`) | data | Family copy (m7-namepass20 r1) of stem `effect_kind_handlers`: the same statement in `Stg_install_kind_handlers` at `src/ovl/st0d/boat_shop_scenes.c:58` reads `St15_effect_kind_handlers` (st15) in the other copies; identifier-only. |
| `st0d 0x8010BF1C` | `St0d_pool_C0_handlers` (was `D_8010BF1C`) | data | Family copy (m7-namepass20 r1) of stem `pool_C0_handlers`: the same statement in `Stg_install_kind_handlers` at `src/ovl/st0d/boat_shop_scenes.c:59` reads `St14_pool_C0_handlers` (st14), `St15_pool_C0_handlers` (st15) in the other copies; identifier-only. |
| `st0d 0x8010BF30` | `St0d_pool_E0_handlers` (was `D_8010BF30`) | data | Family copy (m7-namepass20 r1) of stem `pool_E0_handlers`: the same statement in `Stg_install_kind_handlers` at `src/ovl/st0d/boat_shop_scenes.c:60` reads `St14_pool_E0_handlers` (st14), `St15_pool_E0_handlers` (st15) in the other copies; identifier-only. |
| `st0d 0x8010C0D4` | `St0d_entry_spawn_lists` (was `D_8010C0D4`) | data | Family copy (m7-namepass20 r1) of stem `entry_spawn_lists`: the same statement in `Stg_entry_setup` at `src/ovl/st0d/boat_shop_scenes.c:103` reads `Flutter_entry_spawn_lists` (st1b), `St16_entry_spawn_lists` (st16), `St1a_entry_spawn_lists` (st1a) in the other copies; identifier-only. |
| `st0d 0x8010C1F4` | `St0d_entry_environment_records` (was `D_8010C1F4`) | data | Family copy (m7-namepass20 r1) of stem `entry_environment_records`: the same statement in `Stg_entry_setup` at `src/ovl/st0d/boat_shop_scenes.c:105` reads `St14_entry_environment_records` (st14), `St15_entry_environment_records` (st15), `St16_entry_environment_records` (st16), `St17_entry_environment_records` (st17) in the other copies; identifier-only. |
| `st0d 0x8010C2E4` | `St0d_environment_blocks` (was `D_8010C2E4`) | data | Family copy (m7-namepass20 r1) of stem `environment_blocks`: the same statement in `Stg_entry_setup` at `src/ovl/st0d/boat_shop_scenes.c:105` reads `St14_environment_blocks` (st14), `St15_environment_blocks` (st15), `St16_environment_blocks` (st16), `St17_environment_blocks` (st17), `St18_environment_blocks` (st18) in the other copies; identifier-only. |
| `st0d 0x8010C2F4` | `St0d_entry_environment_indices` (was `D_8010C2F4`) | data | Family copy (m7-namepass20 r1) of stem `entry_environment_indices`: the same statement in `Stg_entry_setup` at `src/ovl/st0d/boat_shop_scenes.c:105` reads `St15_entry_environment_indices` (st15), `St16_entry_environment_indices` (st16), `St17_entry_environment_indices` (st17), `St18_entry_environment_indices` (st18) in the other copies; identifier-only. |
| `st0d 0x8010E290` | `St0d_near_mode1_action_choices` (was `D_8010E290`) | data | Family copy (m7-namepass20 r1) of stem `near_mode1_action_choices`: the same statement in `Stg_near_mode1_pick` at `src/ovl/st0d/near_actors_and_awards.c:644` reads `Flutter_near_mode1_action_choices` (st1b) in the other copies; identifier-only. |
| `st0d 0x8010E2D0` | `St0d_near_mode1_delays` (was `D_8010E2D0`) | data | Family copy (m7-namepass20 r1) of stem `near_mode1_delays`: the same statement in `Stg_near_mode1_pick` at `src/ovl/st0d/near_actors_and_awards.c:643` reads `Flutter_near_mode1_delays` (st1b) in the other copies; identifier-only. |
| `st0d 0x8010E2F0` | `St0d_near_mode1_turn_delays` (was `D_8010E2F0`) | data | Family copy (m7-namepass20 r1) of stem `near_mode1_turn_delays`: the same statement in `Stg_near_mode1_pick` at `src/ovl/st0d/near_actors_and_awards.c:667` reads `Flutter_near_mode1_turn_delays` (st1b) in the other copies; identifier-only. |
| `st0d 0x8010E31C` | `St0d_near_mode2_action_choices` (was `D_8010E31C`) | data | Family copy (m7-namepass20 r1) of stem `near_mode2_action_choices`: the same statement in `Stg_near_mode2_pick` at `src/ovl/st0d/near_actors_and_awards.c:874` reads `Flutter_near_mode2_action_choices` (st1b) in the other copies; identifier-only. |
| `st0d 0x8010E32C` | `St0d_near_mode2_delays` (was `D_8010E32C`) | data | Family copy (m7-namepass20 r1) of stem `near_mode2_delays`: the same statement in `Stg_near_mode2_pick` at `src/ovl/st0d/near_actors_and_awards.c:873` reads `Flutter_near_mode2_delays` (st1b) in the other copies; identifier-only. |
| `st0d 0x8010E3B8` | `St0d_wander_delays` (was `D_8010E3B8`) | data | Family copy (m7-namepass20 r1) of stem `wander_delays`: the same statement in `Stg_wander_pick` at `src/ovl/st0d/near_actors_and_awards.c:1092` reads `Flutter_wander_delays` (st1b) in the other copies; identifier-only. |
| `st0d 0x8010E388` | `St0d_wander_kind_2A_action_choices` (was `D_8010E388`) | data | Family copy (m7-namepass20 r1) of stem `wander_kind_2A_action_choices`: the same statement in `Stg_wander_pick` at `src/ovl/st0d/near_actors_and_awards.c:1090` reads `Flutter_wander_kind_2A_action_choices` (st1b) in the other copies; identifier-only. |
| `st0d 0x8010E3A8` | `St0d_wander_kind_2A_fast_walk_choices` (was `D_8010E3A8`) | data | Family copy (m7-namepass20 r1) of stem `wander_kind_2A_fast_walk_choices`: the same statement in `Stg_wander_pick` at `src/ovl/st0d/near_actors_and_awards.c:1091` reads `Flutter_wander_kind_2A_fast_walk_choices` (st1b) in the other copies; identifier-only. |
| `st0d 0x8010E378` | `St0d_wander_action_choices` (was `D_8010E378`) | data | Family copy (m7-namepass20 r1) of stem `wander_action_choices`: the same statement in `Stg_wander_pick` at `src/ovl/st0d/near_actors_and_awards.c:1094` reads `Flutter_wander_action_choices` (st1b) in the other copies; identifier-only. |
| `st0d 0x8010E398` | `St0d_wander_fast_walk_choices` (was `D_8010E398`) | data | Family copy (m7-namepass20 r1) of stem `wander_fast_walk_choices`: the same statement in `Stg_wander_pick` at `src/ovl/st0d/near_actors_and_awards.c:1095` reads `Flutter_wander_fast_walk_choices` (st1b) in the other copies; identifier-only. |
| `st0d 0x8010E704` | `St0d_anim_palette_fades` (was `D_8010E704`) | data | Family copy (m7-namepass20 r1) of stem `anim_palette_fades`: the same statement in `Stg_anim_palette_step` at `src/ovl/st0d/near_actors_and_awards.c:2918` reads `St15_anim_palette_fades` (st15), `St16_anim_palette_fades` (st16) in the other copies; identifier-only. |
| `st0d 0x8010E700` | `St0d_anim_palette_bases` (was `D_8010E700`) | data | Family copy (m7-namepass20 r1) of stem `anim_palette_bases`: the same statement in `Stg_anim_palette_step` at `src/ovl/st0d/near_actors_and_awards.c:2909` reads `St1d_anim_palette_bases` (st1d) in the other copies; identifier-only. |
| `st0d 0x8010E702` | `St0d_anim_palette_counts` (was `D_8010E702`) | data | Family copy (m7-namepass20 r1) of stem `anim_palette_counts`: the same statement in `Stg_anim_palette_step` at `src/ovl/st0d/near_actors_and_awards.c:2910` reads `St17_anim_palette_counts` (st17), `St15_anim_palette_counts` (st15) in the other copies; identifier-only. |

### m7-namepass25 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0d 0x8010C1DC` | `St0d_entry_scratchpad50_words` (was `D_8010C1DC`) | data | Family copy (m7-namepass25 r1) of stem `entry_scratchpad50_words`: `Stg_entry_setup` at `src/ovl/st0d/boat_shop_scenes.c:100` copies the entry-indexed word (`D_800C1B61[0]`) to scratchpad 0x50, as `St15_entry_scratchpad50_words` (st15) and `St16_entry_scratchpad50_words` (st16) do in their copies; no stronger meaning claimed; identifier-only. |
| `st0d 0x8010C7D8` | `St0d_scene_lock_slot_ids` (was `D_8010C7D8`) | data | Family copy (m7-namepass25 r1) of stem `scene_lock_slot_ids`: `Stg_entry_finish_tracking_and_flags` at `src/ovl/st0d/boat_shop_scenes.c:115` passes it as the first `Scene_apply_area_lock_rows` argument (slot ids), as `St13_scene_lock_slot_ids` (st13) and `St19_scene_lock_slot_ids` (st19) are passed; identifier-only. |
| `st0d 0x8010C7E0` | `St0d_area_lock_flag_rows` (was `D_8010C7E0`) | data | Family copy (m7-namepass25 r1) of stem `area_lock_flag_rows`: `Stg_entry_finish_tracking_and_flags` at `src/ovl/st0d/boat_shop_scenes.c:115` passes its area-indexed row (`D_800C1B62[0]`) as the second `Scene_apply_area_lock_rows` argument, as `St13_area_lock_flag_rows` (st13) and `St19_area_lock_flag_rows` (st19) are passed; identifier-only. |
| `st0d 0x8010DC88` | `St0d_near_actor_draw_parameters` (was `D_8010DC88`) | data | Family copy (m7-namepass25 r1) of stem `near_actor_draw_parameters` (`tools/families.py --extent`: the same masked asm, this symbol in the same position): `Stg_near_actor_step` at `src/ovl/st0d/near_actors_and_awards.c:506` takes the actor's three-word row (`f02 * 3`); the other copies name it `Flutter_near_actor_draw_parameters` (st1b) and `Museum_near_actor_draw_parameters` (st1c); identifier-only. |
| `st0d 0x8010E4A0` | `St0d_spark_motion_handlers` (was `D_8010E4A0`) | data | Family copy (m7-namepass25 r1) of stem `spark_motion_handlers` (`tools/families.py --extent`: the same masked asm, this symbol in the same position): `Stg_spark_entry_step_and_draw` at `src/ovl/st0d/near_actors_and_awards.c:2446` calls the motion handler this table holds at `f00`; the other copies name it `St17_spark_motion_handlers` (st17); identifier-only. |
| `st0d 0x8010E4B4` | `St0d_spark_packet_writers` (was `D_8010E4B4`) | data | Family copy (m7-namepass25 r1) of stem `spark_packet_writers` (`tools/families.py --extent`: the same masked asm, this symbol in the same position): `Stg_spark_entry_step_and_draw` at `src/ovl/st0d/near_actors_and_awards.c:2448` calls the packet writer this table holds at `f0B`; the other copies name it `St17_spark_packet_writers` (st17); identifier-only. |
| `st0d 0x8010D440` | `St0d_scene_model_script_states` (was `D_8010D440`) | data | Family copy (m7-namepass25 r1) of stem `scene_model_script_states` (`tools/families.py --extent`: the same masked asm, this symbol in the same position): `Stg_step_scene_model_scripts_and_animation` at `src/ovl/st0d/boat_shop_scenes.c:1211` calls the state handler this table holds at `f08`; the other copies name it `St17_scene_model_script_states` (st17); identifier-only. |

### m7-namepass28 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0d 0x8010BFA4` | `St0d_entry_backdrop_lists` (was `D_8010BFA4`) | data | Family copy (m7-namepass28 r1) of stem `entry_backdrop_lists`: `Stg_entry_setup` at `src/ovl/st0d/boat_shop_scenes.c:84` passes the entry's word to `Backdrop_load_layers`, as `St12_`/`St16_`/`St18_`/`St19_`/`St1a_entry_backdrop_lists` do; identifier only |
| `st0d 0x8010DC14` | `St0d_stage_exit_message_ids` (was `D_8010DC14`) | data | Twin copies in st0b and st0d (m7-namepass28 r1; same function, same statement, both in this group): `Stg_step_stage_exit_when_bound` (state 1 of the hover-bob actor, the second entry of its state table) reads the word at the record's f0D and, unless 0x7FFFFFFF, passes it to `func_80053A08(0, id)` (proposed `Moji_start_stage_message`, docs/naming/main-80040000.md) before the exit at `src/ovl/st0d/near_actors_and_awards.c:196`; identifier only |
| `st0d 0x8010DC28` | `St0d_stage_exit_set_flags` (was `D_8010DC28`) | data | Twin copies in st0b and st0d (m7-namepass28 r1; same function, same statement, both in this group): `Stg_step_stage_exit_when_bound` reads the word at f0D and, unless 0x7FFFFFFF, sets that scene flag through `func_8001DA8C` (the proposed `Sce_flag_set`) in state 5 (values 0x605 or none) at `src/ovl/st0d/near_actors_and_awards.c:197`; identifier only |
| `st0d 0x8010DC74` | `St0d_stage_exit_test_flags` (was `D_8010DC74`) | data | Twin copies in st0b and st0d (m7-namepass28 r1; same function, same statement, both in this group): `Stg_step_stage_exit_when_bound` reads the word at f0D and tests it with `Sce_flag_test`: set starts the fade (`Fade_start_task(0xA)`) and the exit, clear cancels it (values 0x604/0x605) at `src/ovl/st0d/near_actors_and_awards.c:198`; identifier only |
| `st0d 0x8010DC60` | `St0d_stage_exit_entries` (was `D_8010DC60`) | data | Twin copies in st0b and st0d (m7-namepass28 r1; same function, same statement, both in this group): `Stg_step_stage_exit_when_bound` reads the PS1 address at f0D (0x7FFFFFFF = none) and copies that stage-exit entry (halfwords at 0..6, bytes at 8, 9, 0xA) into the stage request (`Stage_request_stage`, `Stage_request_entry`) at `src/ovl/st0d/near_actors_and_awards.c:257`; identifier only |
| `st0d 0x8010DBCC` | `St0d_bob_variant_frame_updates` (was `D_8010DBCC`) | data | Twin copies in st0b and st0d (m7-namepass28 r1; same function, same statement, both in this group): `Stg_variant_dispatch` calls the entry at the record's f03 with the sub-record at +0xCC; the five entries are `Stg_bob_accelerate_frame_update`, `Stg_aim_frame_update` (x2), `Stg_hover_bob_frame_update`, `Stg_bob_frame_update_no_hit` (local asm data listing) at `src/ovl/st0d/boat_shop_scenes.c:2192`; identifier only |
| `st0d 0x8010DBE0` | `St0d_bob_accelerate_state_handlers` (was `D_8010DBE0`) | data | Twin copies in st0b and st0d (m7-namepass28 r1; same function, same statement, both in this group): `Stg_bob_accelerate_frame_update` calls the entry at f08 (`Stg_bob_init_spawn_fx_pair`, `Stg_bob_accelerate_step`) at `src/ovl/st0d/boat_shop_scenes.c:2202`; identifier only |
| `st0d 0x8010DBE8` | `St0d_aim_state_handlers` (was `D_8010DBE8`) | data | Twin copies in st0b and st0d (m7-namepass28 r1; same function, same statement, both in this group): `Stg_aim_frame_update` calls the entry at f08 (`Stg_aim_state_start`, `Stg_aim_state_follow_path`) at `src/ovl/st0d/boat_shop_scenes.c:2313`; identifier only |
| `st0d 0x8010DBF0` | `St0d_hover_bob_state_handlers` (was `D_8010DBF0`) | data | Twin copies in st0b and st0d (m7-namepass28 r1; same function, same statement, both in this group): `Stg_hover_bob_frame_update` calls the entry at f08 (`Stg_hover_bob_init`, `Stg_step_stage_exit_when_bound`) at `src/ovl/st0d/boat_shop_scenes.c:2578`; identifier only |
| `st0d 0x8010DBF8` | `St0d_bob_no_hit_state_handlers` (was `D_8010DBF8`) | data | Twin copies in st0b and st0d (m7-namepass28 r1; same function, same statement, both in this group): `Stg_bob_frame_update_no_hit` calls the entry at f08 (`Stg_bob_init_spawn_fx_pair`, `Stg_bob_hover_or_hold`) at `src/ovl/st0d/near_actors_and_awards.c:289`; identifier only |
| `st0d 0x8010D7D0` | `St0d_aim_path_variant1` (was `D_8010D7D0`) | data | Twin copies in st0b and st0d (m7-namepass28 r1; same function, same statement, both in this group): `Stg_aim_state_start` gives the aim record this 12-byte path-step table when the record's f03 is 1 (the other variant gets `aim_path_default`); `Stg_aim_load_path_step` loads its first entry at `src/ovl/st0d/boat_shop_scenes.c:2378`; identifier only |
| `st0d 0x8010DA34` | `St0d_aim_path_default` (was `D_8010DA34`) | data | Twin copies in st0b and st0d (m7-namepass28 r1; same function, same statement, both in this group): `Stg_aim_state_start` gives the aim record this 12-byte path-step table when f03 is not 1 at `src/ovl/st0d/boat_shop_scenes.c:2378`; identifier only |
| `st0d 0x8010DB90` | `St0d_aim_second_path` (was `D_8010DB90`) | data | Twin copies in st0b and st0d (m7-namepass28 r1; same function, same statement, both in this group): `Stg_aim_state_follow_path` switches the aim record to this 12-byte path-step table when the record comes within 0x40 of `aim_second_path_trigger_pos` (f09 0), and a negative next-step byte jumps to its entry `next & 0x7F` at `src/ovl/st0d/boat_shop_scenes.c:2467`; identifier only |
| `st0d 0x8010DC00` | `St0d_aim_second_path_trigger_pos` (was `D_8010DC00`) | data | Twin copies in st0b and st0d (m7-namepass28 r1; same function, same statement, both in this group): `Stg_aim_state_follow_path` measures `Math_horizontal_distance` from the record to this position; under 0x40 (once, f09 0) the aim record moves onto `aim_second_path` at `src/ovl/st0d/boat_shop_scenes.c:2441`; identifier only |

### m7-namepass34 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0d 0x8010C3E4` | `St0d_idle_area_entry_handlers` (was `D_8010C3E4`) | data | Row of `St0d_area_handler_rows` for areas 0, 1, 11, 12, 13, 14 (its words 0, 1, 11, 12, 13, 14 point here): `Stg_area_row_handler_run` at `src/ovl/st0d/boat_shop_scenes.c:124` calls the handler at `[area][entry]` while flag 0x1FF is set, so this row holds the per-entry handlers of those areas; entries (asm data listing): [0] Scene_idle_handler, [1] Scene_idle_handler, [2] Scene_idle_handler, [3] Scene_idle_handler, [4] Scene_idle_handler, [5] Scene_idle_handler; no C user (reached through the row table only); identifier-only |
| `st0d 0x8010C30C` | `St0d_area2_entry_handlers` (was `D_8010C30C`) | data | Row of `St0d_area_handler_rows` for area 2 (its word 2 points here): `Stg_area_row_handler_run` at `src/ovl/st0d/boat_shop_scenes.c:124` calls the handler at `[area][entry]` while flag 0x1FF is set, so this row holds the per-entry handlers of that area; entries (asm data listing): [0] St0d_spawn_area_list_and_boat_shop_mode_0_once_a, [1] St0d_spawn_list_and_set_flags_7E1_7E3_C30C, [2] Scene_idle_handler, [3] Scene_idle_handler, [4] Scene_idle_handler, [5] 0x00000000; users in C: src/ovl/st0d/boat_shop_scenes.c; identifier-only |
| `st0d 0x8010C324` | `St0d_area3_entry_handlers` (was `D_8010C324`) | data | Row of `St0d_area_handler_rows` for area 3 (its word 3 points here): `Stg_area_row_handler_run` at `src/ovl/st0d/boat_shop_scenes.c:124` calls the handler at `[area][entry]` while flag 0x1FF is set, so this row holds the per-entry handlers of that area; entries (asm data listing): [0] St0d_spawn_area_list_and_boat_shop_mode_0_once_b, [1] St0d_spawn_list_and_set_flags_7E1_7E3_C324, [2] Scene_idle_handler, [3] Scene_idle_handler, [4] Scene_idle_handler, [5] Scene_idle_handler; users in C: src/ovl/st0d/boat_shop_scenes.c; identifier-only |
| `st0d 0x8010C33C` | `St0d_area4_entry_handlers` (was `D_8010C33C`) | data | Row of `St0d_area_handler_rows` for area 4 (its word 4 points here): `Stg_area_row_handler_run` at `src/ovl/st0d/boat_shop_scenes.c:124` calls the handler at `[area][entry]` while flag 0x1FF is set, so this row holds the per-entry handlers of that area; entries (asm data listing): [0] St0d_step_entry_flag_606_transition, [1] St0d_spawn_list_and_set_flags_7E1_7E3_C33C, [2] Scene_idle_handler, [3] Scene_idle_handler, [4] St0d_step_first_visit_flag_11_transition, [5] Scene_idle_handler; users in C: src/ovl/st0d/boat_shop_scenes.c; identifier-only |
| `st0d 0x8010C354` | `St0d_area5_entry_handlers` (was `D_8010C354`) | data | Row of `St0d_area_handler_rows` for area 5 (its word 5 points here): `Stg_area_row_handler_run` at `src/ovl/st0d/boat_shop_scenes.c:124` calls the handler at `[area][entry]` while flag 0x1FF is set, so this row holds the per-entry handlers of that area; entries (asm data listing): [0] St0d_step_entry_flag_605_transition, [1] St0d_spawn_list_and_set_flags_7E1_7E3_C354, [2] Scene_idle_handler, [3] Scene_idle_handler, [4] Scene_idle_handler, [5] Scene_idle_handler; users in C: src/ovl/st0d/boat_shop_scenes.c; identifier-only |
| `st0d 0x8010C36C` | `St0d_area6_entry_handlers` (was `D_8010C36C`) | data | Row of `St0d_area_handler_rows` for area 6 (its word 6 points here): `Stg_area_row_handler_run` at `src/ovl/st0d/boat_shop_scenes.c:124` calls the handler at `[area][entry]` while flag 0x1FF is set, so this row holds the per-entry handlers of that area; entries (asm data listing): [0] St0d_spawn_list_and_tile_mode_3_C36C, [1] St0d_spawn_list_once_C36C, [2] Scene_idle_handler, [3] Scene_idle_handler, [4] Scene_idle_handler, [5] Scene_idle_handler; no C user (reached through the row table only); identifier-only |
| `st0d 0x8010C384` | `St0d_area7_entry_handlers` (was `D_8010C384`) | data | Row of `St0d_area_handler_rows` for area 7 (its word 7 points here): `Stg_area_row_handler_run` at `src/ovl/st0d/boat_shop_scenes.c:124` calls the handler at `[area][entry]` while flag 0x1FF is set, so this row holds the per-entry handlers of that area; entries (asm data listing): [0] St0d_spawn_list_and_tile_mode_3_C384, [1] St0d_spawn_list_once_C384, [2] Scene_idle_handler, [3] Scene_idle_handler, [4] Scene_idle_handler, [5] Scene_idle_handler; no C user (reached through the row table only); identifier-only |
| `st0d 0x8010C39C` | `St0d_area8_entry_handlers` (was `D_8010C39C`) | data | Row of `St0d_area_handler_rows` for area 8 (its word 8 points here): `Stg_area_row_handler_run` at `src/ovl/st0d/boat_shop_scenes.c:124` calls the handler at `[area][entry]` while flag 0x1FF is set, so this row holds the per-entry handlers of that area; entries (asm data listing): [0] St0d_spawn_list_and_tile_mode_3_C39C, [1] St0d_spawn_list_once_C39C, [2] Scene_idle_handler, [3] Scene_idle_handler, [4] Scene_idle_handler, [5] Scene_idle_handler; no C user (reached through the row table only); identifier-only |
| `st0d 0x8010C3B4` | `St0d_area9_entry_handlers` (was `D_8010C3B4`) | data | Row of `St0d_area_handler_rows` for area 9 (its word 9 points here): `Stg_area_row_handler_run` at `src/ovl/st0d/boat_shop_scenes.c:124` calls the handler at `[area][entry]` while flag 0x1FF is set, so this row holds the per-entry handlers of that area; entries (asm data listing): [0] St0d_spawn_list_and_tile_mode_3_C3B4, [1] St0d_spawn_list_once_C3B4, [2] Scene_idle_handler, [3] Scene_idle_handler, [4] Scene_idle_handler, [5] Scene_idle_handler; no C user (reached through the row table only); identifier-only |
| `st0d 0x8010C3CC` | `St0d_area10_entry_handlers` (was `D_8010C3CC`) | data | Row of `St0d_area_handler_rows` for area 10 (its word 10 points here): `Stg_area_row_handler_run` at `src/ovl/st0d/boat_shop_scenes.c:124` calls the handler at `[area][entry]` while flag 0x1FF is set, so this row holds the per-entry handlers of that area; entries (asm data listing): [0] St0d_spawn_list_and_tile_mode_3_C3CC, [1] St0d_spawn_list_once_C3CC, [2] Scene_idle_handler, [3] Scene_idle_handler, [4] Scene_idle_handler, [5] Scene_idle_handler; no C user (reached through the row table only); identifier-only |

### m7-lane8carry3 r1

| Address | Name | Kind | Evidence |
|---|---|---|---|
| `st0d 0x8010E490` | `St0d_spark_group_kinds` (was `D_8010E490`) | data | The spark dispatcher selects a handler by kind and passes it the group record and row block at `src/ovl/st0d/near_actors_and_awards.c:2212`. |
| `st0d 0x8010E4C0` | `St0d_aged_spark_texture_u` (was `D_8010E4C0`) | data | The sprite writer selects the base texture U by spark life divided by four at `src/ovl/st0d/near_actors_and_awards.c:2629`. |
| `st0d 0x8011247C` | `St0d_award_a_roll_angles` (was `D_8011247C`) | data | The award actor selects one of eight angles for RotMatrixZ at `src/ovl/st0d/near_actors_and_awards.c:3284`. |

## m7-subrec5 r1: sub-record types for PS1-layout sites (2026-12-05)

New file-local types only; no existing name changed.

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0d src/ovl/st0d/near_actors_and_awards.c` (type) | `St0dModelRec` (`mtx`, `fAC`) | type | behaviour: the model matrix at 0x8C and the drawn position copy at 0xAC (`Stg_bob_frame_update_no_hit`, `Stg_circle_around_start_point`). |
| `st0d src/ovl/st0d/near_actors_and_awards.c` (type) | `St0dEmitterRec` (`x`, `y`, `z`, `slots`) | type | behaviour: the slot emitter's draw centre halfwords at 0x1C..0x20 and its 2-byte slot entries from 0x28 (`Stg_slot_emitter_spread_step`, `Stg_slot_emitter_single_step`). |
| `st0d src/ovl/st0d/near_actors_and_awards.c` (existing type) | `St05Orb` | type | no change: the award records' sibling handlers (`Stg_award_a_update`, `_turn`, `_part_spawn`, `_part_pose`, `_part_move`, `_ready`, `Stg_award_b_update`, `_init`, `_ready`) now reach `m[]`, `f3E`, `f44`, `f48`, `f4C` through the view `Stg_award_a_init` already used. |

## m7-subrechdr1 r1: shared-header members read in this unit

| Address | Name | Kind | Source |
|---|---|---|---|
| `include/ovl/stgrec.h` (StgSubTail member) | `StgSubTail.centre_z` | field | The halfword at +0x10 of the 0x348 tail (StgRec f354.z), padding in `StgSubTail` until now. Every overlay's `Stg_wander_walk` (18) reads it with `lh` and clamps pos.z to it plus or minus `f16`, as it clamps pos.x to f354.x plus or minus f35C: the z of the wander centre (m7-subrechdr1). |

## m7-subrec109 r1: text.c sub-record sites through existing shared types (2026-12-09)

No new type, field or name; no existing name changed. `src/ovl/st0d/boat_shop_scenes.c` only.

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0d src/ovl/st0d/boat_shop_scenes.c` (existing type) | `SceneRec` (`f08`, `f09`, `f10`) | type | no change to `include/scene.h`: `St0d_step_boat_shop_actor_motion_cues` now reads the scene record's bytes +8 / +9 and its counter word +0x10 through it, as `Stg_step_scene_animation` in the same file already does; `St0d_step_boat_shop_actor_scene_cues` and `St0d_step_boat_shop_timed_actor_cues` hold the scene record as `SceneRec *` instead of `StgRec *` (the same `f09` / `f10` offsets, widths and signs); `Stg_bob_accelerate_step` reads the counter through the `(SceneRec *)D_800C4C48` view `include/scene.h` describes. The halfword reads at +4 and +8 stay raw and tagged (a `u16` over the `s32` state word and over the `f08` / `f09` byte pair). |
| `st0d src/ovl/st0d/boat_shop_scenes.c` (existing type) | `StgMove` (`fix`) | type | no change to `include/ovl/stgrec.h`: `St0d_cue_place_pair_and_set_entry` and `St0d_cue_place_boat_shop_actor` store the placed actors' 16.16 position through `((StgMove *)t)->fix`, the view `Stg_bob_accelerate_step` and `Stg_hover_bob_frame_update` use in the same file. |
| `st0d src/ovl/st0d/boat_shop_scenes.c` (existing member) | `StgRec.pos` | field | no change: `Stg_actor_queue_near_pair` copies the record's position as `rec->pos`. |
## m7-subrec101 r1: reuse the unsigned slot-entry view

`Stg_slot_emitter_init` now uses the existing file-local `StgPair` cursor for both
unsigned byte clears at entry offsets 0 and 1, advancing by one two-byte entry.
The declaration moved before the initializer; no type, field or existing name was
added or renamed. The owner-relative +0x28 base and its PS1-layout tag remain.
The signed `Stg115570Slot.step` view is not used for these unsigned stores.
The six FAKEMATCH bodies, codegen-warned lines and callee owner extents are kept.

### m7-gname3 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0d 0x8010C778` | `St0d_flags_7E1_7E3_spawn_list` (was `D_8010C778`) | data | behaviour: `text.c:148` The handlers at 148, 174 and 215 spawn this list before testing 0x31 and 0x32 to set 0x7E1 and 0x7E3. |
| `st0d 0x8010C770` | `St0d_boat_shop_mode_0_spawn_list` (was `D_8010C770`) | data | behaviour: `text.c:135` Both calls at 135 and 163 precede boat shop tile mode 0. |
| `st0d 0x8010C798` | `St0d_boat_shop_mode_3_spawn_list` (was `D_8010C798`) | data | behaviour: `text.c:278` Both calls at 278 and 297 precede boat shop tile mode 3. |
| `st0d 0x8010C780` | `St0d_flag_606_spawn_list` (was `D_8010C780`) | data | behaviour: `text.c:196` St0d_step_entry_flag_606_transition passes this list to Scene_spawn_list. |
| `st0d 0x8010C84C` | `St0d_boat_repair_spawn_pair` (was `D_8010C84C`) | data | behaviour: `text.c:498` Boat repair starts by spawning records at this address and +0x14. |
| `st0d 0x8010C8B0` | `St0d_boat_repair_camera_script` (was `D_8010C8B0`) | data | behaviour: `text.c:495` Boat repair installs these words after Camera_init_scene_motion and steps the camera script. |
| `st0d 0x8010CF54` | `St0d_boat_shop_opening_states` (was `D_8010CF54`) | data | behaviour: `text.c:826` Stg_dispatch_f04_b indexes by f04, with the shop opening in row zero. |
| `st0d 0x8010CF88` | `St0d_boat_shop_opening_spawn_pair` (was `D_8010CF88`) | data | behaviour: `text.c:900` The opening spawns this record and the next at +0x14. |
| `st0d 0x8010D5D8` | `St0d_boat_shop_actor_kind_handlers` (was `D_8010D5D8`) | data | behaviour: `text.c:1537` The script actor selects a three-argument handler by f03. |
| `st0d 0x8010D5E0` | `St0d_boat_shop_actor_state_handlers` (was `D_8010D5E0`) | data | behaviour: `text.c:1550` St0d_dispatch_boat_shop_actor_state calls the handler selected by f08. |

### m7-gname9 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0d 0x801000F0` | `St0d_shared_actor_scale` (was `D_801000F0`) | data | behaviour: `src/ovl/st0d/boat_shop_scenes.c:2212,2325,2589` and `near_actors_and_awards.c:307` copy this rodata VECTOR as the `ScaleMatrix` scale in `Stg_bob_accelerate_frame_update`, `Stg_aim_frame_update`, `Stg_hover_bob_frame_update`, and `Stg_bob_frame_update_no_hit`; sibling stem `St0b_shared_actor_scale`. |
| `st0d 0x80100118` | `St0d_circle_scale` (was `D_80100118`) | data | behaviour: `src/ovl/st0d/near_actors_and_awards.c:358` copies this rodata VECTOR as the `ScaleMatrix` scale in `Stg_circle_around_start_point`; sibling stem `St12_circle_scale`. |
| `st0d 0x8010DB98` | `St0d_aim_second_path_initial_f04` (was `D_8010DB98`) | data | behaviour: `src/ovl/st0d/boat_shop_scenes.c:2505` loads this u16 into `aim->f04` when `Stg_aim_state_follow_path` switches onto `St0d_aim_second_path` with `first->f00` nonzero; sibling stem `St0b_aim_second_path_initial_f04`. |
| `st0d 0x8010DC08` | `St0d_hover_bob_reach_box` (was `D_8010DC08`) | data | behaviour: `src/ovl/st0d/boat_shop_scenes.c:2620` stores the PS1 address of this data into `rec->f10` in `Stg_hover_bob_init`; sibling stem `St0b_hover_bob_reach_box`. |
| `st0d 0x8010E1D8` | `St0d_near_actor_reach_box` (was `D_8010E1D8`) | data | behaviour: `src/ovl/st0d/near_actors_and_awards.c:482` stores the PS1 address of this data into `actor->f10` in `Stg_near_actor_init`; sibling stem `St04_near_actor_reach_box`. |
| `st0d 0x80112470` | `St0d_award_a_reach_box` (was `D_80112470`) | data | behaviour: `src/ovl/st0d/near_actors_and_awards.c:3040` stores the PS1 address of this data into `ORB->f10` in `Stg_award_a_init`; sibling stem `St04_award_a_reach_box`. |
| `st0d 0x8011249C` | `St0d_award_b_reach_box` (was `D_8011249C`) | data | behaviour: `src/ovl/st0d/near_actors_and_awards.c:3459` stores the PS1 address of this data into `rec->f10` in `Stg_award_b_init`; sibling stem `St04_award_b_reach_box`. |
| `st0d 0x801124C0` | `St0d_emitter_variant_handlers` (was `D_801124C0`) | data | behaviour: `src/ovl/st0d/near_actors_and_awards.c:3575` indexes this handler table by `f03` in `Stg_slot_emitter_run_variant`; sibling stem `St0b_emitter_variant_handlers`. |
| `st0d 0x801124A8` | `St0d_spiral_emitter_distances` (was `D_801124A8`) | data | behaviour: `src/ovl/st0d/near_actors_and_awards.c:3657` indexes this s32 distance table by `rec->f0D` in `Stg_slot_emitter_spiral_step`; sibling stem `St0b_spiral_emitter_distances`. |
| `st0d 0x801124B8` | `St0d_spiral_emitter_heights` (was `D_801124B8`) | data | behaviour: `src/ovl/st0d/near_actors_and_awards.c:3661` subtracts `St0d_spiral_emitter_heights[rec->f0D]` from the emitter Y coordinate in `Stg_slot_emitter_spiral_step`; sibling stem `St0b_spiral_emitter_heights`. |
| `st0d 0x801124B0` | `St0d_spiral_emitter_packet_word_6_bases` (was `D_801124B0`) | data | behaviour: `src/ovl/st0d/near_actors_and_awards.c:3738,3752` indexes this s32 table by `rec->f0D` to compute `packet[6]` in `Stg_draw_slot_pair_spiral`; sibling stem `St0b_spiral_emitter_packet_word_6_bases`. |
| `st0d 0x8010D570` | `St0d_first_script_cursor_scripts` (was `D_8010D570`) | data | behaviour: `src/ovl/st0d/boat_shop_scenes.c:1447` indexes this u32 script table by `index` into `init->f04` in `Stg_start_first_script_cursor`; sibling stem `St1a_first_script_cursor_scripts`. |
| `st0d 0x8010D5A8` | `St0d_second_script_cursor_scripts` (was `D_8010D5A8`) | data | behaviour: `src/ovl/st0d/boat_shop_scenes.c:1458` indexes this u32 script table by `index` into `init->f08` in `Stg_start_second_script_cursor`; sibling stem `St1a_second_script_cursor_scripts`. |
| `st0d 0x8010D714` | `St0d_first_script_cursor_scripts_b` (was `D_8010D714`) | data | behaviour: `src/ovl/st0d/boat_shop_scenes.c:1940` indexes this u32 script table by `index` into `init->f04` in `Stg_start_first_script_cursor_b`; sibling stem `St1a_first_script_cursor_scripts_b`. |
| `st0d 0x8010D748` | `St0d_second_script_cursor_scripts_b` (was `D_8010D748`) | data | behaviour: `src/ovl/st0d/boat_shop_scenes.c:1951` indexes this u32 script table by `index` into `init->f08` in `Stg_start_second_script_cursor_b`; sibling stem `St1a_second_script_cursor_scripts_b`. |
| `st0d 0x8010D7B8` | `St0d_first_script_cursor_scripts_c` (was `D_8010D7B8`) | data | behaviour: `src/ovl/st0d/boat_shop_scenes.c:2157` indexes this u32 script table by `index` into `init->f04` in `Stg_start_first_script_cursor_c`; sibling stem `St1a_first_script_cursor_scripts_c`. |
| `st0d 0x8010E41C` | `St0d_camera_scene_actor_reach_box` (was `D_8010E41C`) | data | behaviour: `src/ovl/st0d/near_actors_and_awards.c:1910` stores the PS1 address of this data into `rec->f10` in `St0d_init_camera_scene_actor`. |
| `st0d 0x8010E428` | `St0d_camera_scene_messages` (was `D_8010E428`) | data | behaviour: `src/ovl/st0d/near_actors_and_awards.c:1917` indexes this u32 table by `rec->f0D` to populate `St0dSceneArgs.message` in `St0d_init_camera_scene_actor`. |
| `st0d 0x8010E43C` | `St0d_camera_scene_release_flags` (was `D_8010E43C`) | data | behaviour: `src/ovl/st0d/near_actors_and_awards.c:1918` indexes this u32 table by `rec->f0D` to populate `St0dSceneArgs.on_release` in `St0d_init_camera_scene_actor`. |
| `st0d 0x8010E47C` | `St0d_camera_scene_condition_flags` (was `D_8010E47C`) | data | behaviour: `src/ovl/st0d/near_actors_and_awards.c:1919` indexes this u32 table by `rec->f0D` to populate `St0dSceneArgs.condition` in `St0d_init_camera_scene_actor`. |
| `st0d 0x8010E468` | `St0d_camera_scene_camera_entries` (was `D_8010E468`) | data | behaviour: `src/ovl/st0d/near_actors_and_awards.c:1921` indexes this u32 table by `rec->f0D` to populate `St0dSceneArgs.camera` (PS1 address of `St0dCamEnt`) in `St0d_init_camera_scene_actor`. |
| `st0d 0x8010C788` | `St0d_flag_605_spawn_list` (was `D_8010C788`) | data | behaviour: `src/ovl/st0d/boat_shop_scenes.c:243` `St0d_step_entry_flag_605_transition` (area 5 entry 0) passes this list to `Scene_spawn_list` before tile mode 2 and waiting on flag 0x605. |
| `st0d 0x8010C790` | `St0d_area5_flags_7E1_7E3_spawn_list` (was `D_8010C790`) | data | behaviour: `src/ovl/st0d/boat_shop_scenes.c:262` `St0d_spawn_list_and_set_flags_7E1_7E3_C354` (area 5 entry 1) passes `&St0d_area5_flags_7E1_7E3_spawn_list` to `Scene_spawn_list` before testing 0x31/0x32 to set 0x7E1/0x7E3. |
| `st0d 0x8010C7A0` | `St0d_area6_area7_once_spawn_list` (was `D_8010C7A0`) | data | behaviour: `src/ovl/st0d/boat_shop_scenes.c:289,306` `St0d_spawn_list_once_C36C` (area 6 entry 1) and `St0d_spawn_list_once_C384` (area 7 entry 1) pass this list to `Scene_spawn_list`. |
| `st0d 0x8010C7A8` | `St0d_area8_tile_mode_3_spawn_list` (was `D_8010C7A8`) | data | behaviour: `src/ovl/st0d/boat_shop_scenes.c:315` `St0d_spawn_list_and_tile_mode_3_C39C` (area 8 entry 0) passes this list to `Scene_spawn_list` before `Stg_configure_boat_shop_tile(3)`. |
| `st0d 0x8010C7B0` | `St0d_area8_once_spawn_list` (was `D_8010C7B0`) | data | behaviour: `src/ovl/st0d/boat_shop_scenes.c:325` `St0d_spawn_list_once_C39C` (area 8 entry 1) passes this list to `Scene_spawn_list`. |
| `st0d 0x8010C7B8` | `St0d_area9_tile_mode_3_spawn_list` (was `D_8010C7B8`) | data | behaviour: `src/ovl/st0d/boat_shop_scenes.c:334` `St0d_spawn_list_and_tile_mode_3_C3B4` (area 9 entry 0) passes this list to `Scene_spawn_list` before `Stg_configure_boat_shop_tile(3)`. |
| `st0d 0x8010C7C0` | `St0d_area9_once_spawn_list` (was `D_8010C7C0`) | data | behaviour: `src/ovl/st0d/boat_shop_scenes.c:344` `St0d_spawn_list_once_C3B4` (area 9 entry 1) passes this list to `Scene_spawn_list`. |
| `st0d 0x8010C7C8` | `St0d_area10_tile_mode_3_spawn_list` (was `D_8010C7C8`) | data | behaviour: `src/ovl/st0d/boat_shop_scenes.c:353` `St0d_spawn_list_and_tile_mode_3_C3CC` (area 10 entry 0) passes this list to `Scene_spawn_list` before `Stg_configure_boat_shop_tile(3)`. |
| `st0d 0x8010C7D0` | `St0d_area10_once_spawn_list` (was `D_8010C7D0`) | data | behaviour: `src/ovl/st0d/boat_shop_scenes.c:363` `St0d_spawn_list_once_C3CC` (area 10 entry 1) passes this list to `Scene_spawn_list`. |
| `st0d 0x80100004` | `St0d_boat_shop_tile_pos` (was `D_80100004`) | data | behaviour: `src/ovl/st0d/boat_shop_scenes.c:382` `Stg_configure_boat_shop_tile` copies this `StgPos` and passes it to `Map_cell_tile` for `Stage_idx_swap_node`. |
| `st0d 0x8010C840` | `St0d_boat_repair_state_handlers` (was `D_8010C840`) | data | behaviour: `src/ovl/st0d/boat_shop_scenes.c:464` `Stg_dispatch_f04` indexes this handler table by `obj->f04` (`St0d_step_boat_repair_scene_start`, `St0d_step_scene_callback_until_input`, `Stg_finish_boat_shop_repair`). |
| `st0d 0x8010C8FC` | `St0d_boat_repair_cue_table` (was `D_8010C8FC`) | data | behaviour: `src/ovl/st0d/boat_shop_scenes.c:496` `St0d_step_boat_repair_scene_start` installs this cue handler table in `rec->fA4` alongside `St0d_boat_repair_camera_script`. |
| `st0d 0x8010C90C` | `St0d_boat_shop_entry_camera_script` (was `D_8010C90C`) | data | behaviour: `src/ovl/st0d/boat_shop_scenes.c:541` `St0d_step_scene_callback_until_input` installs this camera script in `D_800BC7F0` alongside `St0d_boat_shop_entry_cue_table`. |
| `st0d 0x8010CEEC` | `St0d_boat_shop_entry_cue_table` (was `D_8010CEEC`) | data | behaviour: `src/ovl/st0d/boat_shop_scenes.c:542` `St0d_step_scene_callback_until_input` installs this Boat Shop entry cue table in `ctl->fA4`. |
| `st0d 0x8010C874` | `St0d_boat_shop_actor_cue_0_spawn_record` (was `D_8010C874`) | data | behaviour: `src/ovl/st0d/boat_shop_scenes.c:663` `St0d_cue_place_boat_shop_actor` passes `&St0d_boat_shop_actor_cue_0_spawn_record` to `Scene_spawn_record` when `f10 == 0`. |
| `st0d 0x8010C89C` | `St0d_boat_shop_actor_cue_5A_spawn_record` (was `D_8010C89C`) | data | behaviour: `src/ovl/st0d/boat_shop_scenes.c:666` `St0d_cue_place_boat_shop_actor` passes `&St0d_boat_shop_actor_cue_5A_spawn_record` to `Scene_spawn_record` when `f10 == 0x5A`. |
| `st0d 0x8010C888` | `St0d_boat_shop_spawn_cue_record` (was `D_8010C888`) | data | behaviour: `src/ovl/st0d/boat_shop_scenes.c:692` `St0d_step_boat_shop_spawn_cue` passes `&St0d_boat_shop_spawn_cue_record` to `Scene_spawn_record` on tick 0. |
| `st0d 0x8010CF60` | `St0d_boat_shop_opening_init_spawn_record` (was `D_8010CF60`) | data | behaviour: `src/ovl/st0d/boat_shop_scenes.c:874` `Stg_step_boat_shop_opening` (case 2) passes this record to `Scene_spawn_record` before `St0d_load_boat_shop_stage_request(5)`. |
| `st0d 0x8010D000` | `St0d_boat_shop_first_visit_intro_camera_script` (was `D_8010D000`) | data | behaviour: `src/ovl/st0d/boat_shop_scenes.c:898` `Stg_step_boat_shop_opening` (case 3, `f0B == 0`, first visit) installs this camera script in `D_800BC7F0`. |
| `st0d 0x8010D278` | `St0d_boat_shop_repeat_visit_intro_camera_script` (was `D_8010D278`) | data | behaviour: `src/ovl/st0d/boat_shop_scenes.c:904` `Stg_step_boat_shop_opening` (case 3, `f0B != 0`, repeat visit) installs this camera script in `D_800BC7F0`. |
| `st0d 0x8010D04C` | `St0d_boat_shop_opening_intro_cue_table` (was `D_8010D04C`) | data | behaviour: `src/ovl/st0d/boat_shop_scenes.c:899,905` `Stg_step_boat_shop_opening` (case 3, both `f0B == 0` and `f0B != 0`) installs this cue table in `rec->fA4`. |
| `st0d 0x8010D05C` | `St0d_boat_shop_first_visit_camera_script` (was `D_8010D05C`) | data | behaviour: `src/ovl/st0d/boat_shop_scenes.c:940` `Stg_step_boat_shop_opening` (case 5, `f0B == 0`, first visit) installs this camera script in `D_800BC7F0`. |
| `st0d 0x8010D258` | `St0d_boat_shop_first_visit_cue_table` (was `D_8010D258`) | data | behaviour: `src/ovl/st0d/boat_shop_scenes.c:941` `Stg_step_boat_shop_opening` (case 5, `f0B == 0`, first visit) installs this cue table in `rec->fA4`. |
| `st0d 0x8010D2C4` | `St0d_boat_shop_repeat_visit_camera_script` (was `D_8010D2C4`) | data | behaviour: `src/ovl/st0d/boat_shop_scenes.c:943` `Stg_step_boat_shop_opening` (case 5, `f0B != 0`, repeat visit) installs this camera script in `D_800BC7F0`. |
| `st0d 0x8010D430` | `St0d_boat_shop_repeat_visit_cue_table` (was `D_8010D430`) | data | behaviour: `src/ovl/st0d/boat_shop_scenes.c:944` `Stg_step_boat_shop_opening` (case 5, `f0B != 0`, repeat visit) installs this cue table in `rec->fA4`. |
| `st0d 0x8010CF74` | `St0d_boat_shop_load_3_spawn_record` (was `D_8010CF74`) | data | behaviour: `src/ovl/st0d/boat_shop_scenes.c:1036` `St0d_cue_free_actors_and_load_3` passes `&St0d_boat_shop_load_3_spawn_record` to `Scene_spawn_record` on tick 0 before `St0d_load_boat_shop_stage_request(3)`. |
| `st0d 0x8010CFB0` | `St0d_boat_shop_fade_tick_0_spawn_pair` (was `D_8010CFB0`) | data | behaviour: `src/ovl/st0d/boat_shop_scenes.c:1054-1055,1075-1076` `St0d_step_boat_shop_entry_fade` and `St0d_step_boat_shop_entry_short_fade` spawn this record and `+ 0x14` on tick 0. |
| `st0d 0x8010CFD8` | `St0d_boat_shop_fade_tick_5A_spawn_pair` (was `D_8010CFD8`) | data | behaviour: `src/ovl/st0d/boat_shop_scenes.c:1059-1060,1080-1081` `St0d_step_boat_shop_entry_fade` and `St0d_step_boat_shop_entry_short_fade` spawn this record and `+ 0x14` on tick 0x5A. |

### m7-frenb1 r1 (row P2)

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0d` view of a 0x14-byte sub-record | `StgOscTab` (was `StgTabRec`) | type | `.team/m7-renameplan2-r1-report.md` row P2 and its decision bullet (the StgTabRec split; hdr2:184-187): src/ovl/st0d/near_actors_and_awards.c (Stg_step_oscillating_actor and its caller) is a non-script user of StgTabRec, now its own view type in include/ovl/stgrec.h with the same placeholder members |

### m7-frenb3 r1 (row S)

| Address | Name | Kind | Source |
|---|---|---|---|
| `St0dModelRec.fAC` | `model_pos` (was `fAC`) | field | `.team/m7-renameplan1fix1-r1-report.md` row S (grp2:212); sites: `src/ovl/st0d/near_actors_and_awards.c` |

### m7-frenb3 r1 (row R4)

| Address | Name | Kind | Source |
|---|---|---|---|
| `StgScriptCur.f04` | `first_script` (was `f04`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R4 (F163); sites: `src/ovl/st0a/shots_and_particles.c`, `src/ovl/st0d/boat_shop_scenes.c`, `src/ovl/st16/flight_actors_fx.c`, `src/ovl/st17/group_06_scripts.c`, `src/ovl/st17/scene_text_groups.c`, `src/ovl/st17/multi_phase_actor.c`, `src/ovl/st17/orbit_actor.c`, `src/ovl/st1a/actor_chaser.c` |
| `StgScriptCur.f08` | `second_script` (was `f08`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R4 (F163); sites: `src/ovl/st0a/shots_and_particles.c`, `src/ovl/st0d/boat_shop_scenes.c`, `src/ovl/st16/flight_actors_fx.c`, `src/ovl/st17/group_06_scripts.c`, `src/ovl/st17/scene_text_groups.c`, `src/ovl/st17/multi_phase_actor.c`, `src/ovl/st17/orbit_actor.c`, `src/ovl/st1a/actor_chaser.c` |
| `StgScriptCur.f10` | `second_previous` (was `f10`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R4 (F163); sites: `src/ovl/st0a/shots_and_particles.c`, `src/ovl/st0d/boat_shop_scenes.c`, `src/ovl/st16/flight_actors_fx.c`, `src/ovl/st17/group_06_scripts.c`, `src/ovl/st17/scene_text_groups.c`, `src/ovl/st17/multi_phase_actor.c`, `src/ovl/st17/orbit_actor.c`, `src/ovl/st1a/actor_chaser.c` |
| `StgScriptCur.f11` | `second_index` (was `f11`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R4 (F163); sites: `src/ovl/st0a/shots_and_particles.c`, `src/ovl/st0d/boat_shop_scenes.c`, `src/ovl/st16/flight_actors_fx.c`, `src/ovl/st17/group_06_scripts.c`, `src/ovl/st17/scene_text_groups.c`, `src/ovl/st17/multi_phase_actor.c`, `src/ovl/st17/orbit_actor.c`, `src/ovl/st1a/actor_chaser.c` |
| `StgScriptCur.fC` | `first_value` (was `fC`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R4 (F163); sites: `src/ovl/st0a/shots_and_particles.c`, `src/ovl/st0d/boat_shop_scenes.c`, `src/ovl/st16/flight_actors_fx.c`, `src/ovl/st17/group_06_scripts.c`, `src/ovl/st17/scene_text_groups.c`, `src/ovl/st17/multi_phase_actor.c`, `src/ovl/st17/orbit_actor.c`, `src/ovl/st1a/actor_chaser.c` |
| `StgScriptCur.fD` | `first_previous` (was `fD`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R4 (F163); sites: `src/ovl/st0a/shots_and_particles.c`, `src/ovl/st0d/boat_shop_scenes.c`, `src/ovl/st16/flight_actors_fx.c`, `src/ovl/st17/group_06_scripts.c`, `src/ovl/st17/scene_text_groups.c`, `src/ovl/st17/multi_phase_actor.c`, `src/ovl/st17/orbit_actor.c`, `src/ovl/st1a/actor_chaser.c` |
| `StgScriptCur.fE` | `first_index` (was `fE`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R4 (F163); sites: `src/ovl/st0a/shots_and_particles.c`, `src/ovl/st0d/boat_shop_scenes.c`, `src/ovl/st16/flight_actors_fx.c`, `src/ovl/st17/group_06_scripts.c`, `src/ovl/st17/scene_text_groups.c`, `src/ovl/st17/multi_phase_actor.c`, `src/ovl/st17/orbit_actor.c`, `src/ovl/st1a/actor_chaser.c` |
| `StgScriptCur.fF` | `second_value` (was `fF`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R4 (F163); sites: `src/ovl/st0a/shots_and_particles.c`, `src/ovl/st0d/boat_shop_scenes.c`, `src/ovl/st16/flight_actors_fx.c`, `src/ovl/st17/group_06_scripts.c`, `src/ovl/st17/scene_text_groups.c`, `src/ovl/st17/multi_phase_actor.c`, `src/ovl/st17/orbit_actor.c`, `src/ovl/st1a/actor_chaser.c` |

### m7-frenb3 r1 (row R4F+)

| Address | Name | Kind | Source |
|---|---|---|---|
| `StgInit.f00` | `frame` (was `f00`) | field (StgInitA and StgInitB are typedef aliases of StgInit) | `.team/m7-renameplan2-r1-report.md` row R4F+ (hdr3:91–109); sites: `include/ovl/stgrec.h`, `src/ovl/st0d/boat_shop_scenes.c`, `src/ovl/st16/flight_actors_fx.c`, `src/ovl/st17/scene_text_groups.c`, `src/ovl/st1a/ground_actors.c` |
| `StgInit.f02` | `anim_entry` (was `f02`) | field (StgInitA and StgInitB are typedef aliases of StgInit) | `.team/m7-renameplan2-r1-report.md` row R4F+ (hdr3:91–109); sites: `include/ovl/stgrec.h`, `src/ovl/st0d/boat_shop_scenes.c`, `src/ovl/st16/flight_actors_fx.c`, `src/ovl/st17/scene_text_groups.c`, `src/ovl/st17/orbit_actor.c`, `src/ovl/st1a/ground_actors.c`, `src/ovl/st1a/actor_chaser.c` |
| `StgInit.f04` | `first_script` (was `f04`) | field (StgInitA and StgInitB are typedef aliases of StgInit) | `.team/m7-renameplan2-r1-report.md` row R4F+ (hdr3:91–109); sites: `include/ovl/stgrec.h`, `src/ovl/st0d/boat_shop_scenes.c`, `src/ovl/st16/flight_actors_fx.c`, `src/ovl/st17/group_06_scripts.c`, `src/ovl/st17/scene_text_groups.c`, `src/ovl/st17/multi_phase_actor.c`, `src/ovl/st17/orbit_actor.c`, `src/ovl/st1a/ground_actors.c`, `src/ovl/st1a/actor_chaser.c`, `src/ovl/st1a/foe_combat.c` |
| `StgInit.f08` | `second_script` (was `f08`) | field (StgInitA and StgInitB are typedef aliases of StgInit) | `.team/m7-renameplan2-r1-report.md` row R4F+ (hdr3:91–109); sites: `include/ovl/stgrec.h`, `src/ovl/st0d/boat_shop_scenes.c`, `src/ovl/st16/flight_actors_fx.c`, `src/ovl/st17/group_06_scripts.c`, `src/ovl/st17/scene_text_groups.c`, `src/ovl/st17/multi_phase_actor.c`, `src/ovl/st17/orbit_actor.c`, `src/ovl/st1a/ground_actors.c`, `src/ovl/st1a/actor_chaser.c`, `src/ovl/st1a/foe_combat.c` |
| `StgInit.f10` | `second_previous` (was `f10`) | field (StgInitA and StgInitB are typedef aliases of StgInit) | `.team/m7-renameplan2-r1-report.md` row R4F+ (hdr3:91–109); sites: `include/ovl/stgrec.h`, `src/ovl/st0d/boat_shop_scenes.c`, `src/ovl/st16/flight_actors_fx.c`, `src/ovl/st17/group_06_scripts.c`, `src/ovl/st17/scene_text_groups.c`, `src/ovl/st17/multi_phase_actor.c`, `src/ovl/st17/orbit_actor.c`, `src/ovl/st1a/ground_actors.c`, `src/ovl/st1a/actor_chaser.c`, `src/ovl/st1a/foe_combat.c` |
| `StgInit.f11` | `second_index` (was `f11`) | field (StgInitA and StgInitB are typedef aliases of StgInit) | `.team/m7-renameplan2-r1-report.md` row R4F+ (hdr3:91–109); sites: `include/ovl/stgrec.h`, `src/ovl/st0d/boat_shop_scenes.c`, `src/ovl/st16/flight_actors_fx.c`, `src/ovl/st17/group_06_scripts.c`, `src/ovl/st17/scene_text_groups.c`, `src/ovl/st17/multi_phase_actor.c`, `src/ovl/st17/orbit_actor.c`, `src/ovl/st1a/ground_actors.c`, `src/ovl/st1a/actor_chaser.c`, `src/ovl/st1a/foe_combat.c` |
| `StgInit.fC` | `first_value` (was `fC`) | field (StgInitA and StgInitB are typedef aliases of StgInit) | `.team/m7-renameplan2-r1-report.md` row R4F+ (hdr3:91–109); sites: `include/ovl/stgrec.h`, `src/ovl/st0d/boat_shop_scenes.c`, `src/ovl/st16/flight_actors_fx.c`, `src/ovl/st17/group_06_scripts.c`, `src/ovl/st17/scene_text_groups.c`, `src/ovl/st17/multi_phase_actor.c`, `src/ovl/st17/orbit_actor.c`, `src/ovl/st1a/ground_actors.c`, `src/ovl/st1a/actor_chaser.c`, `src/ovl/st1a/foe_combat.c` |
| `StgInit.fD` | `first_previous` (was `fD`) | field (StgInitA and StgInitB are typedef aliases of StgInit) | `.team/m7-renameplan2-r1-report.md` row R4F+ (hdr3:91–109); sites: `include/ovl/stgrec.h`, `src/ovl/st06/intro_cue_steps.c`, `src/ovl/st0d/boat_shop_scenes.c`, `src/ovl/st16/flight_actors_fx.c`, `src/ovl/st17/group_06_scripts.c`, `src/ovl/st17/scene_text_groups.c`, `src/ovl/st17/multi_phase_actor.c`, `src/ovl/st17/orbit_actor.c`, `src/ovl/st1a/ground_actors.c`, `src/ovl/st1a/actor_chaser.c`, `src/ovl/st1a/foe_combat.c` |
| `StgInit.fE` | `first_index` (was `fE`) | field (StgInitA and StgInitB are typedef aliases of StgInit) | `.team/m7-renameplan2-r1-report.md` row R4F+ (hdr3:91–109); sites: `include/ovl/stgrec.h`, `src/ovl/st06/intro_cue_steps.c`, `src/ovl/st0d/boat_shop_scenes.c`, `src/ovl/st16/flight_actors_fx.c`, `src/ovl/st17/group_06_scripts.c`, `src/ovl/st17/scene_text_groups.c`, `src/ovl/st17/multi_phase_actor.c`, `src/ovl/st17/orbit_actor.c`, `src/ovl/st1a/ground_actors.c`, `src/ovl/st1a/actor_chaser.c`, `src/ovl/st1a/foe_combat.c` |
| `StgInit.fF` | `second_value` (was `fF`) | field (StgInitA and StgInitB are typedef aliases of StgInit) | `.team/m7-renameplan2-r1-report.md` row R4F+ (hdr3:91–109); sites: `include/ovl/stgrec.h`, `src/ovl/st0d/boat_shop_scenes.c`, `src/ovl/st16/flight_actors_fx.c`, `src/ovl/st17/group_06_scripts.c`, `src/ovl/st17/scene_text_groups.c`, `src/ovl/st17/multi_phase_actor.c`, `src/ovl/st17/orbit_actor.c`, `src/ovl/st1a/ground_actors.c`, `src/ovl/st1a/actor_chaser.c`, `src/ovl/st1a/foe_combat.c` |

### m7-frenb4 r1 (row hSTG)

| Address | Name | Kind | Source |
|---|---|---|---|
| `StgSpark.f8` | `radius` (was `f8`) | field | `.team/m7-renameplan2-r1-report.md` row hSTG (hdr4:199–207); sites: `include/ovl/stgrec.h`, `src/ovl/st0d/near_actors_and_awards.c` |
| `StgSpark.fA` | `x` (was `fA`) | field | `.team/m7-renameplan2-r1-report.md` row hSTG (hdr4:199–207); sites: `include/ovl/stgrec.h`, `src/ovl/st0d/near_actors_and_awards.c` |
| `StgSpark.fC` | `y` (was `fC`) | field | `.team/m7-renameplan2-r1-report.md` row hSTG (hdr4:199–207); sites: `include/ovl/stgrec.h`, `src/ovl/st0d/near_actors_and_awards.c` |
| `StgSpark.fE` | `z` (was `fE`) | field | `.team/m7-renameplan2-r1-report.md` row hSTG (hdr4:199–207); sites: `include/ovl/stgrec.h`, `src/ovl/st0d/near_actors_and_awards.c` |

### m7-frenb4 r1 (row hFX)

| Address | Name | Kind | Source |
|---|---|---|---|
| `StgFx.kind` | `flag` (was `kind`) | field | `.team/m7-renameplan2-r1-report.md` row hFX (hdr2:52–63); sites: `include/ovl/stgrec.h`, `src/ovl/st0d/boat_shop_scenes.c` |
| `StgFx.f2` | `kind` (was `f2`) | field | `.team/m7-renameplan2-r1-report.md` row hFX (hdr2:52–63); sites: `include/ovl/stgrec.h`, `src/ovl/st0d/boat_shop_scenes.c` |
| `StgFx.f06` | `mask` (was `f06`) | field | `.team/m7-renameplan2-r1-report.md` row hFX (hdr2:52–63); sites: `include/ovl/stgrec.h`, `src/ovl/st0d/boat_shop_scenes.c` |

### m7-frenb4 r1 (row hTAIL)

| Address | Name | Kind | Source |
|---|---|---|---|
| `StgSubTail.f8` | `countdown` (was `f8`) | field | `.team/m7-renameplan2-r1-report.md` row hTAIL (hdr3:150–164; st17 uses checked); sites: `include/ovl/stgrec.h`, `src/ovl/st0d/near_actors_and_awards.c` |
| `StgSubTail.fA` | `home_heading` (was `fA`) | field | `.team/m7-renameplan2-r1-report.md` row hTAIL (hdr3:150–164; st17 uses checked); sites: `include/ovl/stgrec.h`, `src/ovl/st0d/near_actors_and_awards.c` |

### m7-frenb4 r1 (row C)

| Address | Name | Kind | Source |
|---|---|---|---|
| `St05Orb.f0A` | `state` (was `f0A`) | field | `.team/m7-renameplan1fix1-r1-report.md` row C (st04:66); sites: `src/ovl/st0d/near_actors_and_awards.c` |
| `St05Orb.f10` | `reach_box` (was `f10`) | field | `.team/m7-renameplan1fix1-r1-report.md` row C (st04:70); sites: `src/ovl/st0d/near_actors_and_awards.c` |
| `St05Orb.f3E` | `spawn_flag` (was `f3E`) | field | `.team/m7-renameplan1fix1-r1-report.md` row C (st04:71); sites: `src/ovl/st0d/near_actors_and_awards.c` |
| `St05Orb.f40` | `colour` (was `f40`) | field | `.team/m7-renameplan1fix1-r1-report.md` row C (st04:72); sites: `src/ovl/st0d/near_actors_and_awards.c` |
| `St05Orb.f4C` | `near_slots` (was `f4C`) | field | `.team/m7-renameplan1fix1-r1-report.md` row C (st04:75); sites: `src/ovl/st0d/near_actors_and_awards.c` |

### m7-frenb4 r1 (row R2)

| Address | Name | Kind | Source |
|---|---|---|---|
| `StgChoiceTail.f16` | `turn_phase` (was `f16`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R2 (F+§1); sites: `src/ovl/st0d/near_actors_and_awards.c` |
| `StgSub348.fA` | `home_heading` (was `fA`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R2 (F128–129); sites: `src/ovl/st0d/near_actors_and_awards.c` |
| `StgSub348.f20` | `near_range` (was `f20`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R2 (F128–129); sites: `src/ovl/st0d/near_actors_and_awards.c` |
| `StgSubBox.f8` | `countdown` (was `f8`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R2 (st03+§1); sites: `src/ovl/st0d/near_actors_and_awards.c` |
| `StgSubBox.f14` | `box_extent_x` (was `f14`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R2 (st03+§1); sites: `src/ovl/st0d/near_actors_and_awards.c` |
| `StgSubBox.f16` | `box_extent_z` (was `f16`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R2 (st03+§1); sites: `src/ovl/st0d/near_actors_and_awards.c` |
| `StgSubBox.f1E` | `state_after_turn` (was `f1E`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R2 (st03+§1); sites: `src/ovl/st0d/near_actors_and_awards.c` |

### m7-frenb4 r1 (row hSR)

| Address | Name | Kind | Source |
|---|---|---|---|
| `SceneRec.f08` | `first_selector` (was `f08`) | field | `.team/m7-renameplan2-r1-report.md` row hSR (hdr4:282); sites: `include/scenerec.h`, `src/ovl/st0d/boat_shop_scenes.c` |
| `SceneRec.f09` | `second_selector` (was `f09`) | field | `.team/m7-renameplan2-r1-report.md` row hSR (hdr4:282); sites: `include/scenerec.h`, `src/ovl/st0d/boat_shop_scenes.c` |
| `SceneRec.f10` | `record_frames` (was `f10`) | field | `.team/m7-renameplan2-r1-report.md` row hSR (hdr4:282); sites: `include/scenerec.h`, `src/ovl/st0d/boat_shop_scenes.c` |
| `SceneRec.fA4` | `script_record` (was `fA4`) | field | `.team/m7-renameplan2-r1-report.md` row hSR (hdr2:97–115); sites: `include/scenerec.h`, `src/ovl/st0d/boat_shop_scenes.c` |
