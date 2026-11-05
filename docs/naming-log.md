# Naming log

Per-task naming notes, split off `docs/naming.md` on 2026-11-03 (that file holds the rules and the `## Names` table). Each
section records the names one task or review round gave, kept or proposed. New sections go at the end of this file.
`tools/rename.py` never rewrites this file: it records old names on purpose.

## m7-stageasm26 r3 review descriptions (2026-10-30)

Restored the pre-r2 behaviour and FUNCTIONAL rationale for shl_0d `func_800D8988`, shl_02 `func_800D8854`, shl_0b `func_800D8D14`, st03 `func_801134F4`, st12 `func_801019EC` and st15 `func_801003A0`. The assembly-derived functests replace the old byte-identity-only evidence; removed scheduling devices remain removed. Existing symbol and field names are retained.

## m7-stageasm35 cell-edge turn (2026-10-30)

| Address | Name | Kind | Evidence |
|---|---|---|---|
| `st06 0x8011C694` | kept; `rec`, `dispatch_arg`, `side`, `direction`, `cell`; `blend`, `edge_x`, `edge_z` | func / fields | Advances the cell-edge turn and returns to state 1. The object's identity is uncertain, so the public symbol remains unchanged. |

## m7-stageasm35 effect and state driver (2026-10-30)

| Address | Name | Kind | Evidence |
|---|---|---|---|
| `st06 0x80114F48` | kept; `owner`, `Stg06EffectWords.words` | func / view | Starts the joint-4 effect and clears its first output word. The effect identity is uncertain. |
| `st06 0x80115F34` | kept; `hdr` | func / parameter | Dispatches the state handler, conditionally animates and then steps the +0x4E0 sub-record. The public symbol remains pending object identification. |

## m7-stageasm35 st19 release (2026-10-30)

| Address | Name | Kind | Evidence |
|---|---|---|---|
| `st19 0x80104E94` | kept; `actor`, `Stg19ReleaseState.release_flags` | func / field | Animation and sound precede a conditional linked-record release. Its object identity is uncertain; +0x34D is a release flag byte. |

## m7-stageasm35 st19 stage-state step (2026-10-30)

| Address | Name | Kind | Evidence |
|---|---|---|---|
| `st19 0x80113460` | kept; `actor`, `St19Rec14` | func / record | Starts animation 6 in state zero and steps the sub-record in global stages 10 and 30. The sub-record's field meanings remain uncertain. |

## m7-stageasm35 child matrix update (2026-10-30)

| Address | Name | Kind | Evidence |
|---|---|---|---|
| `st06 0x80120968` | `Stg_child_refresh_or_release`; `child`, `owner`, `owner_state`, `owner_flags` | func / locals | Rebuilds the child's matrix when the owner's selected index and flag pick it; ends the child when its bit is clear in the owner's live mask. A behaviour name (m7-stagesingle1-r2, 2026-11-01); the object's identity is still open. |

## m7-stageasm35 cell phase advance (2026-10-30)

| Address | Name | Kind | Evidence |
|---|---|---|---|
| `st06 0x8011C5E0`, `0x8011C694` | kept; `rec`, `dispatch_arg`, `cell->dir` | func / fields | The phase handler selects a cell before advancing f09; the turn handler reads the same typed cell direction byte at +0xD8. The table ABI keeps its unused second argument. |

## m7-stageasm35 angle target step (2026-10-30)

| Address | Name | Kind | Evidence |
|---|---|---|---|
| `st0e 0x80106898` | kept; `actor` | func / parameter | Steps the angle words at +0x54/+0x56 until +0x56 equals the signed target at +0xD6. The helper and object identity remain uncertain. |

## m7-stageasm35 cutscene lift (2026-10-30)

| Address | Name | Kind | Evidence |
|---|---|---|---|
| `st06 0x80104344` | `Stg_advance_player_entry1`; `hdr`, `player` | func / locals | Moves the saved 16.16 position and its integer copy 5 units along z each frame; frame 0x96 requests stage 6, entry 1. A behaviour name (m7-stagesingle1-r1, 2026-11-01); the cutscene identity is still open. |

## m7-stageasm35 entry-four cutscene lift (2026-10-30)

| Address | Name | Kind | Evidence |
|---|---|---|---|
| `st06 0x80105234` | `Stg_advance_player_entry4`; `hdr`, `player` | func / locals | Twin of `Stg_advance_player_entry1` requesting stage 6, entry 4 (m7-stagesingle1-r1, 2026-11-01). |
| m7-stageasm36 | st1a `func_8010E470`, `func_80128F2C`, `func_801292AC`; st1d `func_80100920` | landing impulse, spark update, line emission and damage/effect dispatch; names remain proposals pending stronger object identity evidence |

## m7-stageasm37 carried overlay families (2026-10-31)

| Address | Name | Kind | Evidence |
|---|---|---|---|
| `st0e 0x8010DF54` | kept; `effect`, `owner`, `entry`, `spark`, `brightness` | func / locals | Four spark entries follow an owner and feed the existing line helper; expired entries consume the stage row and RNG. The scene-specific effect identity is unconfirmed. |
| `st0e 0x8010E424` | kept; `rec`, `row_index`, `phase`, `move` | func / locals | MATCHING since m7-stagebig1 (st09's indexed form). Scene-flagged texture scroll rows emit two wrapping strips; the direction byte selects phase addition or subtraction. Texture identity is unconfirmed. |
| `st06 0x80108520` | kept; `object`, `actor`, `actor_bytes` | func / locals | Saves the actor transform and dispatches its state, with independent collision and effect bits. Actor identity is unconfirmed. |
| `st19 0x8010A924` | kept; `effect`, `row`, `time`, `start`, `age`, `height` | func / locals | Expanding ring rows emit packets in an open time window and update count and width at its terminal time. Scene identity is unconfirmed. |
| `st19 0x8010ABC0` | kept; `record`, `effect`, `row`, `start`, `age`, `height_limit` | func / locals | Ring rows rise and fade before retiring at their terminal time; table words have distinct time, radius, angle and height roles. Scene identity is unconfirmed. |

| m7-stageasm39 | st06 `0x80114DC4` kept; `saved`, `distance`, `frames_left` | func / locals | Saved-position countdown and occupancy-mask update; actor identity remains unknown. |

| m7-stageasm39 | st19 `0x80104548` kept; `owner_bytes`, `owner`, `target`, `saved_position`, `turn` | func / locals | Target-following position and heading step; scene-specific object identity remains unknown. |

| m7-stageasm39 | st0e `0x801080AC` kept; `object`, `velocity` | func / locals | Spin-down, marker clear and heading-selected reset effect; object identity is unknown. |
| m7-stageasm39 | st0e `0x80105228` kept; `object`, `motion`, `descriptors`, `descriptor`, `kind`, `index` | func / locals | Active-motion initialization and descriptor-kind lookup; object identity is unknown. |
| m7-stageasm39 | st0e `0x80107C94` kept; `object`, `scale`, `spawn_position`, `matrix`, `marker` | func / locals | Damageable-object and marker setup with a heading-selected effect; object and effect identities remain unknown. |

| m7-stageasm42 | st1d `0x80111AF0` → `Stg_tile_restore_tick`; `obj` retained | func / parameter | Class-0x35 tile return countdown, matrix rotation, expiry sound and saved IDX node restoration. Existing shared `StgRec` fields keep their established names. |

| m7-stageasm45 | st14 `0x801132F4` → `Stg_test_flag529_scene_zero`; `rec`, `flag` | func / locals | behaviour: Returns 1 only when scene flag 0x529 is set and the scene record byte is zero. Scene-byte meaning remains unknown; the shared scene global keeps its established name. |

| Task | Symbol / proposed name | Scope | Evidence |
| --- | --- | --- | --- |
| m7-famport2 r2 | `Stg_effect_bind_famport` → `Stg_effect_bind_pos` | PC bridge | behaviour: Binds a stage effect record to its position through the typed two-argument effect call. |
| m7-famport2 r2 | st0c `func_80109974` → `Stg_route_turn_step` (proposal) | FUNCTIONAL | behaviour: turns the route walker, dispatches arrival/contact work, then refreshes its bearing. Local vectors and the record parameter now have descriptive names. |
| m7-famport2 r2 | st0c `func_80101E90`, st10 `func_80101510`, st11 `func_801007CC` → `Stg_actor_effect_step` (proposal) | FUNCTIONAL family | behaviour: saves transforms, dispatches state, updates animation/timers and runs collision/effect work. Typed `actor`, `object`, `actor_bytes` and `random` locals expose their roles. |
| m7-famport2 r2 | st11 `func_801090A8` → `Stg_texture_scroll_step` (proposal) | MATCHING since m7-stagebig1 | behaviour: flags select rows whose texture strips move with phase wrap; typed rows, buffer and GPU packets document storage and work. |
| m7-famport2 r2 | st0d `func_80108040` → `Stg_camera_scene_step` (proposal) | FUNCTIONAL | behaviour: holds/restores player control around dialogue and fades, sets a scene flag and optionally publishes a camera request. Typed record/player/entry locals and copied argument words retain the actual scene ABI. |

| `func_801072D0` (st0c), `func_80106FF4` (st10), `func_80105C0C` (st11) | `Stg_timed_retreat_step` | C + asm-derived functest: countdown movement opposite heading, ground following and repeating sound; MATCHING (m7-famport3) |

| `func_80108690` (st0c), `func_801083B4` (st10), `func_80106FCC` (st11) | `Stg_step_angle_away` | behaviour: step the stored angle away by 0x20 above the distance threshold; MATCHING (m7-famport3) |
| `func_801086E8` (st0c), `func_8010840C` (st10), `func_80107024` (st11) | `Stg_step_angle_toward` | behaviour: step the stored angle toward its target by up to 0x20; MATCHING (m7-famport3) |
| m7-stageasm33 | st05 `0x80115430` / `0x801157E4` kept; `rec`, `route`, `row`, `dx`, `dz`, `direction`, `turn`; `St05WalkSub` / `St05WalkRow` and their route fields | funcs / locals / layout | Two identical route-following steps; table roles are not distinguished, so exported names stay numeric. Named fields describe the 0x308 sub-record and 0x14-byte linked rows; shared record/global names stay unchanged. |

### m7-stageasm49-r1 naming pass

| Address / overlay | Proposed name | Kind | Evidence |
|---|---|---|---|
| st09 `0x801174E0` | `Stg_scroll_vram_strips` | func (proposed) | MATCHING since m7-stagebig1 (with st0e `func_8010E424`, st11 `func_801090A8`, st14 `func_80112868`; test `st14_func_80112868`); enabled strip scroll packets, active display OT links and phase update. The comment and `rec`, `row_index`, `phase`, `packet` locals describe observed roles. Owning object and shared globals retain their existing names. |
| st09 `0x80106B78` | `Stg_turn_toward_player` (was `func_80106B78`) | func | behaviour (m7-stageasm49 r1, MATCHING): updates the facing toward the player with a maximum step of 32 and sets the tail completion flag below that step. `rec`, `tail` and `step` express the roles; the owning object and unnamed tail fields remain unknown. Renamed through `tools/rename.py`, including its fixture. |
| st04 `0x801076F0` | `Stg_pick_weighted_branch` | func | behaviour: sums the three byte weights of row +0x384 of `D_8010CA9C` until the sum passes the low nibble of +0x34A, then sets `f09` (3, or 5 with sub flags mask 0x40 set / cleared); `func_80106A24` calls it for f09 3 and 4. MATCHING (m7-stagesingle1 r1), renamed with the four steps; `D_8010CA9C` keeps its name (only this user, the rows' meaning is unknown) |
| st02 `0x801018DC` | `Stg_scene_pair_start` (was `func_801018DC`); `scene`, `spawn_pos`, `bits` | func / locals | behaviour (m7-stagesingle1-r1, MATCHING; name proposed at m7-stageasm51): on the first frame clears bit 1 of the byte at f28, places two markers with `func_80104448` and starts mode 3; on frame 0x3B it fades in. The scene's identity is still open. |
| st05 `0x80106564` | `Title_intro_camera_request`; `h` | func / param | Title state handler: starts stage program 10, waits for the fade, fills the intro camera request and clears `h->f00`. MATCHING under user ruling Q3 (m7-stagesingle1-r2, 2026-11-01); the parameter stays `h`, the title-controller convention; the camera globals keep their names. |
| st05 `0x80125F34` | `Stg_route_point_reached` (was `func_80125F34`); `obj`, `entry`, `px`, `pz` | func / locals | behaviour (m7-stagesingle1-r3, MATCHING): 1 when the object is within 0x200 of its route point on x and z (byte pair of `D_801322CC`/`D_801322CD` times 256, picked by the first byte of `D_801322E4[state]`); its caller `func_80125D68` turns toward the same point and then sets `f09` to 2. The tables keep their names (the route format is not decoded). Renamed through `tools/rename.py`. |
| st05 `0x8010CE38` | `Stg_steer_with_ground_limit` | func (proposed) | FUNCTIONAL; steers toward the player, restores saved motion on collision or the signed height limit, then checks tail completion and animation sound. `collision_flags`, `result` and `tail` replace register names. |

| st08 `0x80108040` | `Stg_init_animated_object` (was `func_80108040`; proposal `Stg_init_scripted_motion` dropped: no script is read); `rec` | func / param | behaviour (m7-stagesingle1-r3, MATCHING): state 0 of `D_80113B3C` (`func_8010859C`); registers the record, clears its motion words, scale 0x200 and colour 0x4210, saved and fixed-point copies of position and rotation, animation `D_80113B1C[0]`, f10 = `D_80113B24`, state 1. Renamed through `tools/rename.py`. |

| st08 `0x80106254` | `Stg_init_inward_slide` (was `func_80106254`); `rec`, `sub`, `child`, `x0`..`z1` | func / locals | behaviour (proposed at m7-stageasm49; MATCHING since m7-stagesingle1 r5, renamed in the r5 fix round): init state of an object placed on a random side (x = +-0x2BC, z = 0x258) facing inward (f56 0x400 / 0xC00) with its x speed f44 pointing to the middle (-+0x1E), so it slides across. `sub` is the typed +0x348 block (`StgInward348`), `child` the optional object that gets the record's address at +0x44, `x0`..`z1` one temporary per axis for the two fix/fix2 updates. Renamed through `tools/rename.py`, including its fixture. |

| st08 `0x8010C784` | keeps `func_8010C784`; `rec` (was `arg0`), `obj` (was `arg1`), `flags`, `bearing`, `hit` | params / locals | behaviour (MATCHING since m7-stagesingle1 r5): per-frame step of a thrown object, a `D_801140F4` handler; `obj` is the record's near object (`func_80036294`), `flags` the word at +0xBC that picks the aim (the player at `D_800B51C4` or the point at +0xC4), `bearing` the angle to it, `hit` the collision result before the bounce. The name stays `func_`: what is thrown and by whom was not seen on screen, and the end branch (f0D == 2, sound 0x16B / 0x16C, a field of `obj` bumped, the record freed) is read from the code alone. |

| st05 `func_80101420` | `Title_finish_player_handoff` (proposal) | Title setup waits on player/CD/scene gates, then places and releases the player with its camera. FUNCTIONAL interior-pointer and residue form retained. m7-stageasm49. |

| st04 `func_801061D8` | `Stg_run_actor_handoff` (proposal) | Runs the scripted actor/camera sequence and restores player control; FUNCTIONAL body retained. |

| st05 `0x801139EC` | `Stg_init_actor_companion` (was `func_801139EC`); `obj`, `sub`, `ground` | func / locals | behaviour (proposed at m7-stagesingle1 r5, renamed in the r5 fix round, MATCHING): initializes a table-driven actor, its companion (type 0x1A) and, for kind 2, an optional extra child; details in the `st05:Stg_init_actor_companion` paragraph above. |

| `st05 0x8011EB14` | `Stg_init_animation_block` | func | Initializes current/previous animation flags and movement, then dispatches the first state; matched typed block, 152 B. |

| `st05 0x8011CC64` | proposal: `Stg_spawn_radial_probe_effect` | func | Spawns the state-scaled effect and clears the actor flag after distance/collision checks; retained FUNCTIONAL. |

| st08 `func_80101604` | `Stg_update_timed_pad_gate` (proposal) | func | m7-stageasm49: advances the 900-frame scene gate, spawns each 300 frames and applies player/stick pad masks; FUNCTIONAL, symbol retained. |

| st08 `func_801082F0` | `Stg_run_camera_hold_scene` (proposal) | func | m7-stageasm49: four-state camera hold, control restore and animation restart; FUNCTIONAL, symbol retained. |

| st05 `0x8011C09C` | `Stg_run_periodic_spawn` | func | m7-stageasm49 MATCH: gates the actor animation, spawns every fourth count and selects the final turn step. Genuine `St05SpawnCycle` fields replace the single-field D7 pointer. |

| st05 `func_80110214` | `Stg_run_turn_countdown` (proposal) | func / locals | Timed player-facing phases; `rec`, `countdown`, `player`, `state`, `frames_left`, `angle` describe observed roles. FUNCTIONAL devices remain; signed-shift UB fixed in r2 (unsigned cast). |

| st05 `func_80116A2C` | `Stg_init_support_choice_actor` (proposal) | func / locals | Registers and initializes a positioned actor, its support block and first animation frame; `rec` and `support` describe observed roles. Concrete object identity remains unknown. |

| st05 `func_8011CE1C` | `Stg_spawn_player_orbit_shot` (proposal) | func / locals | Allocated child launch around the player; `child`, `target`, `heading`, `cosine`, `sine`, `radius` describe the observed fields and arithmetic. Remains FUNCTIONAL. |
| st08 `func_80105F1C` | `Stg_update_bouncing_actor` (proposal) | func / locals | Motion history, position, bounce and draw update; `rec` and genuine `motion` view describe their roles. Two-line FUNCTIONAL near miss. |

| st08 `0x80105D54` | `Stg_react_or_slide_actor` (was `func_80105D54`); `rec`, `heading`, `child`, `count`, `tail` | func / locals | behaviour (m7-stagesingle1-r3, MATCHING): a waiting object's frame; on bit 0x20000000 of its word +0x350 it plays sound 0x160, counts the event in `D_800C4C58` (Scene_work+0x10), spawns a `func_80031518` record (kind 0x21), sets f44/f46/f48 along the bearing to the player and advances `f09`; otherwise it slides `pos.x` down by 0x14 to 0. What the object is was not read. Renamed through `tools/rename.py`. |

| st08 `0x8010BECC` | `Stg_react_with_periodic_effect` (was `func_8010BECC`); `rec`, `count`, `bearing`, `spark`, `spark2` | func / locals | behaviour (m7-stagesingle1-r3, MATCHING): the twin of `Stg_react_or_slide_actor` for the record with its hit word at +0xBC and state `f08`; every fifth `D_800C4C58` count spawns a `func_80031418` record (kind 8), the others a `func_80031518` one (kind 0x21). Renamed through `tools/rename.py`. |
| st00 `0x8010606C` | `Stg_init_bobbing_object` (was `func_8010606C`); `rec`, `scale`, `wave`, `period` | func / locals | behaviour (m7-stagesingle1-r3, MATCHING): state 0 of `func_8010602C`; places a bobbing object from its row `D_8011BF60[f03]`, sets scale 0x200 and colour 0x4210, arms the `StgWave` at 0x1E0 (step = 0x1000 / period) that `func_80106218` runs. Renamed through `tools/rename.py`. |
| st00 `0x801010C4` | kept (`func_801010C4`); `ctl` | func / param | behaviour (m7-stagesingle1-r3, MATCHING under ruling Q3): the stage-0 title controller's states 0..7; state 7 sets the D_800C3560 block, starts sound 0x604 and queues a CD request. The name stays `func_` like its siblings st01 `func_8010049C` and st05 `func_80103B10`: the screen is not identified. `ctl` came from m7-swfix16. |
| st08 `0x801055A4` | kept (`func_801055A4`); `rec` | func / param | behaviour (m7-stagesingle1-r3, MATCHING; device comments dropped): init state of one of a pair of moving objects (f03 = 0 or 1); places it, sets its motion words, spawns a linked helper record via `func_80031734`. The object is not identified, so the name stays `func_`. |
| st08 `0x80105718` | kept (`func_80105718`); `rec` | func / param | behaviour (m7-stagesingle1-r3, MATCHING, plain compound updates replace three steering locals): update of the same pair; in scene state 5 a loop of two legs and two half turns; on bit 0x08000000 of its flag word (set by `func_800341BC`) object 0 raises and object 1 lowers the scene byte +0x0A by byte +0x0B plus one. Name stays `func_` until the scene byte is identified. |

| `st13 0x80102280` | kept; proposal `Stg_update_hit_actor` | func | Handles actor hit flags, recoil, motion history and lifetime; descriptive locals retained without promoting the device body. |

| `st04 0x80106C5C` | `Stg_follow_waypoint_loop` (proposal) | func | Stageasm49 retry retained FUNCTIONAL; readable actor, tail, waypoint index, ground height, collision and position locals. Existing comment explains the movement and four-row waypoint loop. |

| `st05 0x8011B0B4` | kept; proposal `Stg_run_landing_sequence` | func | Stageasm49 retry retained FUNCTIONAL; comment and cycle_words, segment, pitch and counter locals describe the animation/landing sequence. |

| `st05 0x8011B534` | kept; proposal `Stg_blend_and_turn_to_player` | func | Stageasm49 retry retained FUNCTIONAL; short state/heading comment and cycle_block, player, contact, bearing, turn_units, blended_heading, blend_step and turn_direction locals. |

| `st1e/text` `func_80100D84` | `Stg_reset_linked_records` | proposed func | behaviour: reset linked records and clear their mask 0x02; m7-stageasm53: FUNCTIONAL name proposal; assembly side retained; unknown actor/global roles keep existing symbols |

| `st05/text_80116F7C` `func_801188C0` | `Stg_step_collision_motion` | proposed func | behaviour: step actor motion and collision response; m7-stageasm53: FUNCTIONAL name proposal; assembly side retained; unknown actor/global roles keep existing symbols |

| `st05/text_8011A194` `func_8011D1E0` | `Stg_step_route_turn` | proposed func | behaviour: choose route movement and turn states; m7-stageasm53: FUNCTIONAL name proposal; assembly side retained; unknown actor/global roles keep existing symbols |
| `st05/text_8011A194` `func_8011EFF8` | `Stg_step_animation_state` | proposed func | behaviour: advance actor animation modes and frame tables; m7-stageasm53: FUNCTIONAL name proposal; assembly side retained; unknown actor/global roles keep existing symbols |
| `st05/text_8011A194` `func_80128FC8` | `Stg_step_turning_matrix` | proposed func | behaviour: step actor heading and matrix rotation; m7-stageasm53: family rename needs the same name in foreign overlays; deferred to preserve lane ownership; unknown actor/global roles keep existing symbols |

| `st05/text_8010C8A0` `func_8010E244` | `Stg_step_turn_countdowns` | proposed func | behaviour: advance movement and two turn countdowns; m7-stageasm53: FUNCTIONAL name proposal; assembly side retained; unknown actor/global roles keep existing symbols |

| `st09/text_8010A13C` `func_801110E8` | `Stg_turn_toward_player` | proposed func | behaviour: turn toward the player over twelve steps; m7-stageasm53: family rename needs the same name in foreign overlays; deferred to preserve lane ownership; unknown actor/global roles keep existing symbols |

| `st08/text_801077AC` `func_80108F00` | `Stg_step_steering_motion` | proposed func | behaviour: advance actor steering motion and decay; m7-stageasm53: family rename needs the same name in foreign overlays; deferred to preserve lane ownership; unknown actor/global roles keep existing symbols; measured unsigned-byte cast retained (1 differing line) |

| `st08/text_8010B248` `func_8010F32C` | `Stg_unpack_record_bytes` | proposed func | behaviour: unpack record words into consecutive bytes; m7-stageasm53: family rename needs the same name in foreign overlays; deferred to preserve lane ownership; unknown actor/global roles keep existing symbols |

| `st13/text` `func_80102600` | `Stg_step_throw_hit` | proposed func | behaviour: handle throw and hit flags with signed lifetime; m7-stageasm53: family rename needs the same name in foreign overlays; deferred to preserve lane ownership; unknown actor/global roles keep existing symbols; measured unsigned-byte cast retained (1 differing line) |
## m7-mainold1 r1

| Symbol / field | Name | Source |
| --- | --- | --- |
| `func_8005D528` | `Hud_close_gauge_on_timeout` (proposal) | behaviour: idle timeout changes gauge state 1/2 to 3 with six animation steps unless the inhibit byte is 1. MATCHING; external callers are outside this task's 21-function ownership, so the symbol rename stays a proposal. |
| `HudRec` +0x0F | `close_inhibit` | behaviour: `func_8005D528` blocks the close transition only when this byte is 1. Existing full 0x24-byte HUD record; no layout change. |
| `D_800BBD78` | `Hud_work` (proposal) | behaviour: six 0x24-byte HUD records, reset by `func_8005C258`; other users are outside the pool. |

| st14 `0x8010F7BC` (`func_8010F7BC`) | `Stg_countdown_gate_step` | func | behaviour: table-driven countdown calls the effect with a signed table argument, reloads its timer after the call, then enters the next state when the pointed gate byte is zero and fA7 is set. MATCHING (m7-stageasm51); timer/count/gate fields and countdown/count locals named. |
| st14 `0x8010C5D4` (`func_8010C5D4`) | `Stg_snapshot_anim_step`; `gStgSnapshotHandlers` | func / data | behaviour: snapshots animation and transform, dispatches the state, selects or advances animation, then runs the mask 0x08 update. MATCHING (m7-stageasm51); real +328 flags/random record and readable locals. |
| m7-stageasm51 | st02 `func_80100524` → `Stg_scene_phase_step`; `func_80100694` → `Stg_scene_link_flags_init`; `func_80100B6C` → `Stg_scene_pair_spawn`; `func_80100F88` → `Stg_scene_effect_step`; `func_801018DC` → `Stg_scene_pair_start` | proposed, FUNCTIONAL | behaviour: first-frame record/display setup, linked flags, paired spawns and timed effects; `scene` and `phase` locals clarify their roles. Shared globals retain their uncertain scene roles. |
| m7-stageasm51 | st02 `func_8010469C` → `Stg_glow_quads_draw`; `func_80105AB8` → `Stg_rotating_effect_step` | proposed, FUNCTIONAL | behaviour: textured glow quads and rotating falling effect; named entry, quad, scale, matrix and fixed angle locals. Packet scheduling and unused-frame devices prevent promotion. |
| m7-stageasm51 | st14 `func_8010CDB0` → `Stg_group_motion_step`; `func_8010E03C` → `Stg_handler_block_step` | proposed, FUNCTIONAL | behaviour: group movement sequence and handler dispatch followed by the +500 block update. Named actor/group/direction and update-block locals; shared table meanings remain uncertain. E03C retains its documented early pointer device. |
| m7-stageasm51 | st15 `func_80101DF8` → `Stg_scene_control_init` | proposed, FUNCTIONAL | behaviour: initializes the actor control words, animation, six brightness slots and phase before advancing state. `rec`, `control`, and slot locals describe the real records; the two-word control record fields have distinct roles. |
| m7-stageasm51 | st03 `func_8010AFC0` → `Stg_player_dialog_step` | proposed, FUNCTIONAL | behaviour: player-bound dialogue state sequence, turns, animations and release. Named actor, player and turn-step locals; target/source copies retain their actual vector type. Specific dialogue context is not established. |
| `st1d 0x8010E384` | `Stg_state_tint_step` | func | MATCHING: completed family name; runs D_80114E94[state], then counts the hold byte down or advances and packs the three tint channels when f03 is 2. Locals obj/ramp/hold/tint describe their use; shared record fields and table keep their names. |
| `st1a 0x80117658` | same | func | kept (MATCHING): conditional action 0xD with post-call state-byte increment, otherwise func_80032488. The semantic role of fA7 and the action is still unknown, as for its st13 0x80101A84 sibling; rec and the short behaviour comment remain. The early single-use pointer has been removed. |

| `shl_0b 0x800D8D14` | `Shl_update_timed_effect` | func | Device-free MATCHING; moves and tints the effect, updates its contact box, and frees it when its typed lifetime tail expires. |

| `shl_02 0x800D8854` | `Shl_initialize_aimed_shot` | func / locals | Device-free MATCHING; initializes the embedded matrix and velocity using the player aim, spread and speed settings. `shot`, `rotation` and `direction` describe the record and transform roles. |

| `support 0x801D9388` | proposal: `Support_build_weapon_records` | func / locals | Builds the forty records for the weapon menu; readable record index, scale and selection locals. Remains FUNCTIONAL with an independent callback-sensitive fixture. |

| `st12 0x801019EC` | proposal: `Stg_update_rotating_model` | func / locals | Initializes the display state, composes pitch and kind-dependent yaw, then dispatches the active handler. Readable header, rotation, rotation matrix and yaw locals; remains FUNCTIONAL. |

| `shl_03 0x800D8A7C` | proposal: `Shl_update_accelerating_shot` | func / locals | Updates shot motion, impact, lifetime and alternating trail emission; `record`, `shot`, `flight` and `previous_age` describe the distinct views and counter. Remains FUNCTIONAL. |

| `shl_05 func_800D8928` | proposal: `Shl_initialize_scaled_shot` | func / locals | Readable shot, direction, rotation, velocity and matrix locals describe the initialization. Remains FUNCTIONAL. |

| `shl_06 func_800D8A6C` | proposal: `Shl_update_cycling_shot` | func / locals | Readable header and shot locals distinguish the handler argument from its motion record. Remains FUNCTIONAL. |

| `shl_06 func_800D8854` | proposal: `Shl_spawn_spread_shots` | func / locals | Readable shot, aim, spread and child locals describe the allocation and launch sequence. Remains FUNCTIONAL. |

| `support 0x801D9C74` | proposal: `Support_update_weapon_list` | func / locals | Updates weapon-menu records and draws the cursor, gauges and panels; readable selection, record, primitive and link locals. Remains FUNCTIONAL with the independent overlap fixture. |

| `support 0x801DA7DC` | proposal: `Support_draw_weapon_gauge` | func / locals | Draws a scroll-scaled weapon gauge; readable length, row offset, highlight, primitive, texture and link locals. Remains FUNCTIONAL with the independent overlap fixture. |

| `st02 0x80101CC0` | proposal: `Stg_update_start_scene` | func / locals | FUNCTIONAL (m7-stageasm54 r2): short scene-handler comment, `scene` and `cd_extra` describe the record and ignored routine-1 queue word. Public rename waits for a shared scene identity; globals and offset fields retain their existing names. |

## m7-names8 r1: lane4 overlay comments and local names (2026-11-01)

| Source | Name / disposition | Kind | Evidence and scope |
| --- | --- | --- | --- |
| st1a `0x80106FBC` (`func_80106FBC`) | `Stg_sequence_pair_select_first` | func, MATCHING | Selects D_801314EC[index] into the first SeqPair sequence address and clears its cursor and outputs. |
| st1a `0x80106FF4` (`func_80106FF4`) | `Stg_sequence_pair_select_second` | func, MATCHING | Selects D_8013154C[index] into the second SeqPair sequence address and clears its cursor and outputs. |
| st1a `0x8010702C` (`func_8010702C`) | `Stg_sequence_pair_step` | func, MATCHING | Steps both sequences using hold/restart markers and copies current bytes to the paired outputs and player bytes. All three symbol consumers, including declarations and PC doubles, follow the names. |
| st1a (8 files) | other names unchanged | comments / locals | 89 short comments; locals or parameters named in 149 functions (242 mappings). Five site comments in `text_80105278.c` record measured form evidence, and PS1-layout tags in `text.c` cover the second sequence block. Unknown actor, event, table and field meanings keep their names; no code, layout or type change. |
| st1d (7 files) | other names unchanged | comments / locals | 16 short comments; locals or parameters named in 37 functions (90 mappings). Unknown meanings keep their names; no code, layout or type change. |
| st0b (3 files) | other names unchanged | comments / locals | 16 short comments; locals or parameters named in 16 functions (29 mappings). Unknown meanings keep their names; no code, layout or type change. |
| st14 (5 files) | other names unchanged | comments / locals | 10 short comments; locals or parameters named in 7 functions (11 mappings). Unknown meanings keep their names; no code, layout or type change. |

## m7-stagefam1 r1: shared actor setup

| Source | Name | Kind | Evidence |
| --- | --- | --- | --- |
| st09 `0x8010D5C0`, st14 `0x8010B714`, st1a `0x8010D7E8` | `Stg_actor_init` | func, FUNCTIONAL | One comment and local names (parameter `actor`, local `type_flags`) across all three identical setup routines. Initialises shield/motion, life and descriptor flags, then animation/state. FUNCTIONAL again in r2 (the r1 view type `ActorMotionWords` was a device); tests `st09_`/`st14_`/`st1a_Stg_actor_init.c`. |
| st09 `0x8010AEEC`, st0e `0x80102724`, st13 `0x8010C93C`, st14 `0x80109040`, st1d `0x80108670` | `Stg_actor_variant_init` | func, FUNCTIONAL | Shared variant setup; parameter `obj`, locals `actor`, `block` (the +0x348 bytes), `type_life`, `type_flags`. FUNCTIONAL again in r2 (the r1 view type `VariantBlock` was a device); equivalence: byte identity of the r1 MATCHING form (no functest). |
| st09 `0x8010D248`, st0e `0x80104A80`, st13 `0x8010EC98`, st14 `0x8010B39C`, st1d `0x8010A9CC` / `0x8010F5DC` | `Stg_actor_reaction_begin` / `Stg_actor_reaction_begin_alt` | func, FUNCTIONAL | Shared reaction setup; `actor`, `tint` (the +0x64 bytes) and `reaction` (the +0x348 bytes; st13's copy has no `reaction` local). The second st1d copy has `_alt` because both symbols share one overlay. FUNCTIONAL again in r2 (the r1 view type `ActorBlock` was a device); test `st13_Stg_actor_reaction_begin.c`, the others by byte identity. |
| st09 `0x8010C7F4`, st0e `0x8010402C`, st13 `0x8010E244`, st14 `0x8010A948`, st1d `0x80109F78` / `0x8010EB88` | `Stg_actor_fade_step` / `Stg_actor_fade_step_alt` | func, MATCHING | One colour-fade step of the shared stage actor (m7-stagefam8 r1): starts animation 5 (fAC, func_800322A8), state 6, packs the 5-bit channels +0x64..+0x66 into f15E with bit 15 set and counts +0x66 up to 0x10, then raises +0x64/+0x65 by 4 until +0x64 is 0x10. Locals `fade` (the +0x64 `StgBytes64` view), `tint`. What f15E colours is not read, so the name says only "fade step". The second st1d copy is `_alt` because both share one overlay; functests keep their file names. |
| st09 `0x8010C8BC`, st0e `0x801040F4`, st13 `0x8010E30C`, st14 `0x8010AA10`, st1d `0x8010A040` / `0x8010EC50` | `Stg_actor_face_player_fade` / `Stg_actor_face_player_fade_alt` | func, MATCHING | Per-frame step of the shared stage actor (m7-stagefam8 r1): f56 (heading) += func_80031BEC(pos, D_800B51C4 = `Player_work`+0x14, the player position, f56, limit f382), state = 0 once fA7 == -1, then the `Stg_actor_fade_step` colour fade on +0x64..+0x66 into f15E. Locals `fade`, `turn`, `tint`. Replaces the proposed `Stg_actor_turn_fade` (st14 row above): "face player" is what the turn targets. The second st1d copy is `_alt`; functests keep their file names. |
| st09 `0x8010C4A4`, st0e `0x80103CDC`, st13 `0x8010DEF4`, st14 `0x8010A5F8`, st1d `0x80109C28` | `Stg_actor_update_fade` | func, MATCHING | Per-frame update of the shared stage actor (m7-stagefam8 r1): while fA6 == 0 sets f382 = 0x20 and runs the overlay's turn-and-move callee (st09 func_8010BED8, st0e func_80103710, st13 func_8010D928, st14 func_8010A02C, st1d func_8010965C); in f03 state 2 the `Stg_actor_fade_step` colour fade on +0x64..+0x66 into f15E; on fA7 == -1, state 2 sets f09 = 8 and state 0, any other state resets f09/f44, +0x382/+0x386 and fCA/fCB. Parameter `actor` (st09/st0e, `u8 *`) or `rec`; locals `fade`, `group` (the +0x348 bytes), `flags` (the +0xC4 bytes), `tint`. Takes the proposed st14 name and closes the st13 "same" row above. Functest files keep their names (`st13_func_8010DEF4.c`, `st14_func_8010A5F8.c`, `st1d_func_80109C28.c`, `stagefam8_340.c`). |

## m7-stagefam4 r1: 476-byte actor setup family

| Source | Name / disposition | Kind | Evidence and scope |
| --- | --- | --- | --- |
| st09 `0x801088B0`; st00 `0x80104A08` | keep; shared name remains a proposal | func | st09 now MATCHING, st00 remains FUNCTIONAL. The setup role is known but the actor's identity and shared fields are not; preserve the real byte-pointer / StgRec dispatch signatures and existing symbols. st09 has a short behaviour comment and locals actor, effect and hit_points; Stg09Obj is the existing two-word embedded effect state, with field meanings still unknown. The unmatched foreign copy is unchanged. |

## m7-stagesingle4 r1: single-copy stage FUNCTIONALs (lane4)

| Source | Name / disposition | Kind | Evidence and scope |
| --- | --- | --- | --- |
| st1a `0x80119320`, `0x80119714` | keep `func_` | func | the init and per-tick update of a foe record (life f6E, block at +0x440); the foe's kind is not known, so no `Subsys_verb_noun` name. Locals `anim` (fAC, the animation number) and `entry` (the D_80132DE4 value stored in f78). The new `static inline` helper `Foe_set_tint` (no symbol) sets the colour halfword of the 16 vectors from 0x180; func_8011C260 writes the same halfwords with 0x7FFF. |
| st1a `0x801146D8` | keep `func_` | func | the per-tick script of an actor driven by the scene record (states f08 0..7 keyed on the scene counter word); which actor is not known. Locals `scene` (the scene record), `sub_rec` (f4E0), `anim` (fAC). |
| st1a `0x8011BC80` | keep `func_` | func | spawns one object (f02 = 0x13) from the `func_80031498` pool and rounds its position; which object is not known. Local `obj`; comment refreshed. |
| st1a `0x80105DD8`, `0x8010693C` | keep `func_` | func | first-tick stage-event steps that clear bit 1 of the player's f00 and of a linked flag byte and set bit 1 of others; which events is not known. Local `pl` (the player). Comments refreshed. (The r1 helper `Stg_flags_clear` was dropped with the review fix: both functions are FUNCTIONAL again.) |
| st1a `0x8012ABE0` | keep `func_` | func | grey fade step of a stage effect: counts the shade f0D down to 0, writes into f18 the signed weighted sum of the shade on three channels with code 0x2E and moves the effect; which effect is not known. Local `shade`. The `static inline` helper `Stg_rgb_code_sum` (no symbol; r1 `Stg_rgb_code_word`, renamed by the r1 review) returns r + g * 0x100 + b * 0x10000 + code * 0x1000000: a GPU colour word only for channels 0..255, since a negative shade borrows into the bytes above (-1 gives 0x2DFEFEFF, not 0x2EFFFFFF). |
| include/scene.h | `SceneRec` | type | a typed view of the scene record `Scene_work` (D_800C4C48): f04 the state word, f08/f09 the bytes at D_800C4C50/51, f10 the scene counter word, f1C, f24 (offsets from the existing PS1-layout reads in st0b, st07, st1b and st19); main keeps its scalar declarations. |

## m7-stagesingle4 r2: lane4 MATCHes (2026-11-01)

| Source | Name / disposition | Kind | Evidence and scope |
| --- | --- | --- | --- |
| st09 `0x80105870` | keep `func_` | func | the set-up of a stage 9 actor (MATCHING in r2); which actor is not known, so the proposal `Stg09_actor_init_a` stays a proposal. Comment moved onto the function; local `hit_points`. The type `StgWords35C` (`include/ovl/stgrec.h`, no symbol) is the word view of StgRec 0x35C/0x360 (over f35C..f362) the function clears (r2 review fix; was `Stg09TailWords` from +0x348). |
| st0e `0x80102104` | keep `func_` | func | the set-up of a stage 0e actor that ends by running its per-frame handler `func_801021D4` once (MATCHING by user ruling Q2); which actor is not known. Comment added; locals `actor` (was `arg0`) and `hit_points` (was `t`). |
| st1a `0x8012AD08` | keep `func_` | func | the particle emitter step (row in the stagefam section above; MATCHING by user ruling Q1); its comment and locals `emitter`, `fx` stand. |
| st1a `0x8011BA74` | keep `func_` | func | the halo effect set-up and vertical step of an actor (MATCHING by user ruling Q5); which actor is not known. Its comment and locals (`actor` the sub-record at +0x440, `effect`, `height`, `ground`) stand; the sine scale is commented at the call. |
| st0e `0x80104F10` | keep `func_` | func | the per-frame step of a stage 0e object, the twin of st05 `func_8010C37C` (MATCHING in r3: its chase record typed as `StgChase348`); which object is not known, so the stageasm27-r2 proposal `St0e_update_animation` stays a proposal. Comment added; locals `obj` (was `arg0`), `anim` (was `temp_a1`, the animation byte fAC) and `chase` (was `temp_s1`, then `tail`: the 0x10-byte chase record at +0x348 that func_8003648C advances). The type `StgChase348` (`include/ovl/stgrec.h`, no symbol) is that record and its result word `hit` at +0x358 (r3). |

## m7-stagefam7 r1: 520-byte spark ring family

| Source | Name / disposition | Kind | Evidence and scope |
| --- | --- | --- | --- |
| st0b `0x80115270`; st0e `0x8010DC00` | keep; shared name `Stg_spawn_spark_arc` remains a proposal | func | Both MATCHING with one shared comment (a ring of `count` sparks from angle `start` towards `end` around `pos`). Kept as `func_`: the effect each spark is (kind 0 / other, the tables' rows) is not known, and the unlisted 0x1000 siblings st0b `func_80115068` / st0e `func_8010D9F8` name these functions in their comments. Locals kind, idx, count, pos, start, end, angle, step, fx, row. |
| st0b, st0e `StgSparkHead` / `StgSparkRow` | new types | type | `StgSparkHead`: the twelve bytes (0x0C) both row types begin with (`speed` read by both arms through the common initial sequence; f2/f4/f6/f8 meanings unknown). `StgSparkRow`: the union of the head and the two row types. Tables D_8011BD6C/D_8011BE0C (st0b), D_80110B3C/D_80110BDC (st0e) keep their names: the unlisted siblings read them too. |

## m7-stagefam6 r1: 348-byte player placement pair

| Source | Name / disposition | Kind | Evidence and scope |
| --- | --- | --- | --- |
| st17 `0x80115274`, `0x801153D0` | keep `func_` | func, MATCHING | Both call `func_80115C24`, put the player at one fixed position and rotation, copy them to the `*2` copies and reset the record to `f08 = 1`. No C caller (they are reached through data), and the two share one body in one overlay, so which entry each serves is unknown; a name waits for the table that holds them. Parameter `rec` and local `pl` already readable. |

## m7-stagefam6 r1: 188-byte title-record step pair

| Source | Name / disposition | Kind | Evidence and scope |
| --- | --- | --- | --- |
| st07 `0x80100ED0`, `0x80101810` | keep `func_` | func, MATCHING | Step handlers of a title-scene record: when `f10` is 0 they reset the `D_800C3560` block (`func_80100D38(5)` / `func_80101678(5)`), clear bit 1 of the byte `f24` points to and bits 0..1 of byte 0 of title records 0, 2, 4, 5 and 6. Reached through data like their unnamed sibling handlers, and the two share one body, so a name waits for the table that holds them. Parameter `h` already readable. |

## m7-stagesingle2 r1: st0b effect emitter

| Source | Name / disposition | Kind | Evidence and scope |
| --- | --- | --- | --- |
| st0b `0x80106E4C` | keep `func_` | func, MATCHING | Every 16th tick allocates a kind-5 effect record and starts it at the record's position; also moves a point 0x1000 ahead along heading `f56`. The effect and the object kind are not known from the code, so no name. |
| `StgSub380` +0x48, +0x50, +0xDC | `fx_pos`, `fx_fix`, `fx_timer` | fields | `func_80106E4C` copies pos/fix to +0x48/+0x50 and moves them (`func_8002FFC4`); +0xDC is the modulo-16 counter it tests and steps, which `func_801045F8` clears. |
| st0b `0x8010B6D8` | keep `func_`; local `kind_x4` | func, MATCHING; local | Initialises a record and its group block (halfwords at 0x14..0x28, the sub-record at +0x3C) from `f56` and `f0C`..`f0F`. `kind_x4` is byte 8 of the per-kind record `D_80098844[f02]` times 4, copied to `f6E`, `fB0` and `fB2`. What the object is cannot be told from the code, so the function keeps `func_`. |
| st0b `0x8010D118` | keep `func_`; local `kind_x16` | func, MATCHING; local | Initialises a record and its group block (fields 0x14..0x3C, the record at +0x40 set up by `func_80036478(…, 0xB, 0)`) from `f0C`..`f0E`. `kind_x16` is byte 0xB of the per-kind record `D_80098844[f02]` times 16, copied to `f6E`, `fB0` and `fB2`. What the object is cannot be told from the code, so the function keeps `func_`. |
| st0b `0x80106278` | keep `func_`; type `StgSpawnSeq` (`step`, `wait`), `StgSub380.seq`; local `wait_left` | func, MATCHING; type; field; local | A four-step sequence at record +0x43C: wait until `func_80031EF0` sees the player ahead, spawn a child record (kept in `StgSub380.f60`), hold it at the record while flag 0x800 is set, then count `wait` (byte 0xD of the per-kind table row) down and reset. `step` is the state byte, `wait` the countdown of the last step, `wait_left` its decremented value. What the object is cannot be told from the code, so the function keeps `func_`. |
| st0a `0x8010E8A0` | keep `func_`; type `StgF440Blk` (`flags`, `turn`, `facing`), `StgRecF440.blk`; locals `blk`, `pl` | func, MATCHING; type; field; local | A view test of the player: bit 7 of `flags` is cleared when D_800B5226 is set and D_800B5270 is this record, or when `func_80031DCC` puts the player's `fix` inside the windows around `facing` (base) and D_800B5206[0]; otherwise bit 7 is set and `turn` goes round by 0x800. `facing` is the window base, `turn` the angle flipped. What the object is cannot be told from the code, so the function keeps `func_`. |

## m7-stagesingle2 r2: st0a teardown

| Source | Name / disposition | Kind | Evidence and scope |
| --- | --- | --- | --- |
| st0a `0x8010CB1C` | keep `func_`; type `StgLinks440` (`part`, `child`); parameter `rec`, local `links` | func, MATCHING; type; fields; locals | Teardown of a record with two child records (+0x528, +0x52C: byte +0xA set to 2) and two parts (+0x4C0, +0x4C4: handed to the `func_800318D8` pool), then the record itself goes back to its pool (`func_8003187C`). Reached only through the wrapper `func_8010F0D4`; the object kind is not shown, and the pools stay unnamed (the m7-g0unit1 paragraph above), so the function keeps `func_`. |

## m7-stagesingle2 r2: st0b fading effect step

| Source | Name / disposition | Kind | Evidence and scope |
| --- | --- | --- | --- |
| st0b `0x80114A14` | keep `func_`; locals `mv` (the position/speed halfwords at +0x2C), `fade` (f0B), `grey`, `frame` (f09 + 1), `scale` | func, MATCHING; locals | An effect step called through the handler table `D_8011BD50`: it moves two position/speed pairs, fades the colour word f40 to a grey of f0B << 2 with code 0x02 while f0B counts down, frees the record once a position goes negative and otherwise builds a scale matrix and a Y rotation from f09. The effect it draws is not identified, so the function keeps `func_`. |
| st0b `0x80114DAC` | keep `func_`; locals `countdown` (the byte at +0x0A), `size`, `grey` | func, MATCHING; locals | Entry 5 of the same handler table `D_8011BD50`: f09 counts up and the countdown down; at 0 the record goes back to the 0x48-byte pool (`func_80031988`), otherwise a kind-4 record grows with f09 and the colour word f40 fades to a grey of countdown << 3. The effect is not identified, so the function keeps `func_`. |
| main `0x8002CB18` | keep `func_`; locals `count` (`D_800987D8`), `packed` (the halfword at +6, then the one at +8: Q1), `spread` (bits 12-15 of +6, shifted to the angle half-width), `angle` (bits 0-11 of +6) | func, MATCHING; locals | Drains the quad queue `D_800ACE00` that `func_8002CA10` fills: each record goes to `func_8002CBDC` (radius = bits 0-13 of +8, the fan from angle - spread to angle + spread, fade +0xA), bits 14-15 of +8 become the new +6, then the count is cleared. What the quads show on screen was not seen, so no name. MATCHING (m7-mainrule1 r2; the reused local is ruling Q1, user 2026-11-02) |
| main `0x800664BC` | keep `func_`; locals `game` (was `w`: the `ResetWork` view of Game_work), `rec` (`D_800C3558`) | func, MATCHING; locals | Resets about 25 fields of Game_work to their start values and sets the mode byte `D_800C3570` (0xFF, or 2 outside stage 0 when flag 0x80 of +0x82 is clear), then byte 0x15 of `D_800C3558` to 1. `func_80015634` calls it when bit 0 of +0x82 is clear and `func_80065AA8` otherwise; what that bit means (new game vs a loaded save?) is not proven, so no name. MATCHING (m7-mainrule1 r2; the one-use pointer is ruling Q2, user 2026-11-02) |
| st03 `0x8010B6D0` | keep `func_`; locals `rec`, `m` (the StgMove view of `rec`) | func, MATCHING; locals | A state step of the f08 machine: it clears the record's motion block, sets its colour words and facing 0x800, places it at (-0x9C0, -1, -0x5277) with both 16.16 copies, runs the frame setup and animation 0 and advances f08. Which actor it places is not identified, so the function keeps `func_`. |
| st05 `0x80101A70` | keep `func_`; parameter `loader`, local `tile` (the two full-screen fade tiles at `D_80137DC0`); `D_8012E7E8` keeps its splat name, sized in the symbol config as the seven 0x14-byte text-block records (r5: replaces splat's `D_8012E7FC`, the second record) | func, MATCHING; locals | The title loader's set-up after its CD read (state 4 of `func_801017C4`): six text blocks, two grey semi-transparent full-screen tiles, the text and handler tables, flags cleared (m7-stagesingle1 r4). |
| st07 `0x801047E0` | keep `func_`; parameter `fx` (the StgFx record), local `n` (the countdown f0E) | func, MATCHING; params, locals | Entry 0 of the effect handler table `D_80106C1C` (sibling of entry 1 below it in the source): mirrors D_800C4C50 == 1 into bit 1, counts f0E down while moving f1E and f24 by the old count's thirds and sixths, then hands the record to `func_80031988`. What the effect draws is not identified, so the function keeps `func_` (m7-stagesingle1 r4). |
| st04 `0x80106C5C` | keep `func_` (the `Stg_follow_waypoint_loop` proposal above stays a proposal); parameter `actor`, locals `tail`, `waypoint_index`, `collision`, `ground_height`, `delta_y`, `offset_x`, `offset_z` | func, MATCHING; locals | The sentinel's gate tour through the four 8-byte waypoint boxes at `D_8010CA7C` (m7-stagesingle1 r4: MATCHING). |
| st05 `0x8011EFF8` | keep `func_`; parameter `rec`, local `animation_state` (the StgAnimBlk at +0x500) | func, MATCHING; comment | The per-mode animation script of a stage object (m7-stagesingle1-r6, MATCHING): restart on f0D, first-frame setup of fAC/f0C/D_80137F84, then flag-bit toggles at fixed f04 counts; the modes' meanings are unknown, so no name. |
| `st03 0x801134F4`, `st05 0x8012D61C` | `Stg_anim_palette_step` | func | the family row above (all six once-`func_` copies of F68 MATCHING since m7-stagerule1: the st00 one-store body, parameter `StgAnim *`); named now with the family name. |
| `st0a 0x8010037C` | `Stg_entry_setup` | func | the family's skeleton (the `Stg_entry_setup` rows above; FUNCTIONAL since m7-stagerule1 r2, see the r2 section below): the entry-specific part sets the player's f44E to 1. |
| `st0a 0x8010B710`, `st0a 0x8010B768` | `Stg_step_angle_away`, `Stg_step_angle_toward` | func | the st0c/st10/st11 famport3 pair (same names there); st0a's copies MATCHING since m7-stagerule1 (F403/F404). |
| `st0a 0x8010A350` | `Stg_timed_retreat_step` | func | the st0c/st10/st11 famport3 family (same name there; typed `StgSub2E8` body); st0a's copy MATCHING since m7-stagerule1 (F378). |
| `st0a 0x801131C4`, `st11 0x801076F8`, `st17 0x801128C4` | `Stg_shot_init` | func | the st05 `Stg_shot_init` family (F189: aim from the player's or the shot's heading, random spread, velocity from the unit vector); MATCHING since m7-stagerule1 (11-01 store order). The st0c `0x8010A5E0` and st10 `0x8010AF9C` copies keep `func_` for now (not this lane's diff). |
| `st09 0x8010E7BC`, `st13 0x8010F310`, `st1a 0x8010E9E4` | `Stg_ground_obj_init` | func | behaviour (F465, all three copies, MATCHING since m7-stagerule1): spawn set-up of a ground object: clears its motion fields, heading from f0C, the per-kind record `D_80098844[f02]` gives the size bytes, pos.y snapped to the ground height (`func_80048E6C`), animation 5 started, the spawn position saved at +0x398. What the object is is not read. |
| `st0a 0x80108478`, `st0b 0x80109DF4`, `st0d 0x801085AC`, `st17 0x80101B58` | `Stg_row_table_alloc` | func | behaviour (F350, all four copies MATCHING; three since m7-stagerule1): allocates a record (`func_80031418`, NULL on failure); kinds 0, 1 and 3 get a row table at +0x88 (constants by kind, the actor's f01, 8 entries per row starting at `entry_val`), any other kind frees the record (`func_80031824`) and returns NULL. |
| actor tail `+0x348` (F193 effect dispatchers) | `StgEffectStepTail` | type | Assembly-derived 0x38-byte subrecord: flags/random halfword, countdown, shadow position, two effect words and release timer. `func_800341BC` consumes both effect words; size and member offsets are asserted. |

## m7-stagerule2 r1: effect dispatcher family

| Source | Name / disposition | Kind | Evidence and scope |
| --- | --- | --- | --- |
| F193: st06 `0x80108520`, st0a `0x80101F80`, st0c `0x80101E90`, st10 `0x80101510`, st11 `0x801007CC` | propose `Stg_actor_effect_step`; keep `func_` | func, FUNCTIONAL; locals; fields | Per-frame transform snapshots, state-table dispatch, animation and collision, countdown/release timer and shadow effect. `actor`, `tail`, `control.random`, `countdown`, `shadow` and `effect_words` describe the assembly accesses. Callers extend beyond these five bodies, so the shared function name remains a proposal. |
| F436: st13 `0x80108090` | propose `Stg_row_spawn_walk`; keep `func_` | func, FUNCTIONAL | Walks typed spawn rows, carries the skip latch across kind 0x20 rows, allocates actor/effect records and copies row fields. `rec`, `table`, `row`, `obj` and `skip` retain their behavioral names. The existing family proposal remains shared with st0e/st14; callers outside this body keep the numeric symbol. |
| F129: st03 `0x8011137C` | propose `Stg_route_heading_step`; keep `func_` | func, FUNCTIONAL; locals | Reads the route heading and waypoint, turns the actor, adjusts forward speed and calls movement/transition handlers. `facing`, `heading` and `gap` identify angle roles. Family callers outside this body keep the numeric function symbol. |
| F339: st0e `0x8010E424`, st14 `0x80112868` | keep `func_`; no new name | func, MATCHING | Superseded: both are MATCHING on master since m7-stagebig1 as copies of st09 `func_801174E0` (proposed `Stg_scroll_vram_strips`; locals per the st0e row above). The stagerule2 FUNCTIONAL form was dropped in the merge. |
| F348: st0a `0x8010B548`, st10 `0x801081EC`, st11 `0x80106E04` | propose `Stg_pitch_target_step`; keep `func_` | func, FUNCTIONAL; locals | Tracks a watched word, recalculates pitch from actor/player position when it changes, otherwise steps toward the target. `actor`, `player`, `previous`, `target`, `current`, `from` and `to` identify roles. The existing short comment applies to each copy; cross-lane callers retain numeric symbols. |

### A/B test absol: next-cell selection (2026-11-02)

| Address | Name | Kind | Source |
|---|---|---|---|
| `st08 0x8010A54C`, `st06 0x8011CFE8`, `st05 0x801218A4` | `Stg_cell_select_next` (was `func_8010A54C`, `func_8011CFE8`, `func_801218A4`) | func | behaviour, MATCHING: the track-start and cell-boundary callers select the next cell, either by stepping the type-6 sequence or trying random transitions. Shared name for the identical family; readable locals and short comments. The first halfword of each 8-byte `D_80113B8C` / `D_8012B23C` / `D_80131CEC` row is a sequence length; other columns are unread, so the globals keep their names. Shared record fields retain offset names because their uses outside this track view differ. The st05 caller fixture keeps its recording double through `FUNCTEST_OVL_DOUBLES`. |

### m7-leftover2 r1 (lane4)

| Address | Name | Kind | Source |
|---|---|---|---|
| shl_03 `0x800D8A7C` | `Shl03_update_shot` | func | behaviour: advances shot motion/history, collision and trail; contact or age limit frees it. MATCHING; globals and shared record fields retain offset names because their full roles cross this lane. |
| shl_04 `0x800D8894` | `Shl04_update_follow` | func | behaviour: follows the near-object position, handles contact, rotates/re-registers while active and frees when its gates fail. MATCHING; shared fields retain offset names. |
| shl_06 `0x800D8A6C` | `Shl06_update_shot` | func | behaviour: advances shot motion/history, collision and six glow sizes; contact or age limit frees it. MATCHING; the size table and shared fields retain offset names because their other users lie beyond this function. |

## m7-stagerule1 r2: reviewed family demotions

| Source | Name / disposition | Kind | Evidence and scope |
| --- | --- | --- | --- |
| F18: st03 `0x80108EC0`, st12 `0x80102E44` | propose `Stg_idle_choice_step`; keep `func_` | func, FUNCTIONAL; locals | Kind-specific random action, animation, home-box test, next pause and state. `enemy`, `box`, `row`, `away` and `action` retain their roles; short comments replace the old walkthrough. State meanings and tables are not fully decoded, so the shared function name remains a proposal. |
| F354: st0a `0x8010037C`, st11 `0x8010011C` | keep st0a `Stg_entry_setup`; propose same for st11 | func, FUNCTIONAL | Scratchpad rectangle/table setup followed by spawn/block/controller calls; `entry`, `off`, `x`, `y`, `w` and `h` retain their geometric roles. st11's old st17/title description is corrected. The st11 public symbol remains numeric to keep callers outside this review unchanged. |
| F499: st03 `0x80113DB8`, st13 `0x8011465C` | propose `Stg_anim_rows_init`; keep `func_` | func, FUNCTIONAL; locals | Two HED lookups with free-on-failure, then five animation row counters/countdowns and step advance. Both use `rec`, `bytes`, `key` and `key2`. Shared fields and table globals keep offset/address names because their other uses are outside this bounded pass. |
| F534: st13 `0x8010405C` | propose `Stg_heading_ease`; keep `func_` | func, FUNCTIONAL; locals | `actor` and `angle` replace argument/register names; direct target reads retain the real `StgSubCC` view. The heading/easing behavior is known, but other callers and siblings keep numeric symbols. |
| F730: st09 `0x801088B0` | keep `func_`; `actor`, `effect`, `hit_points` retained | func, FUNCTIONAL; locals | Existing short comment describes kind-derived initialization, scene-flag hiding, ground placement and animation. Actor identity and descriptor contents remain undecoded; no speculative global or field names. F274's existing locals/comments were reviewed and its ruling citation was updated separately. |

### st04 / st05 readability pass (m7-names14 r1)

Short human comments were added to empty handlers and three FUNCTIONAL route helpers; default local and parameter names were replaced throughout the eligible functions in these overlays. Function, data and field symbols otherwise stay: the stage-object identities and the wider roles of their dispatch and data tables are not established by the bodies. Empty handlers keep their names because the table slots belong to different objects. No type, access form or executable expression changes in this pass.

| Address | Name | Kind | Source |
|---|---|---|---|
| `st05 0x8012114C` | `Stg_route_check_entry` | func (proposed) | FUNCTIONAL: tests the current route-entry cell, prepares its turn position and direction, and returns whether the entry was reached; mask 0xE0 equal to 0x40 selects the next entry and returns 0. Live name stays `func_8012114C` |
| `st05 0x801214A0` | `Stg_route_update_speed` | func (proposed) | FUNCTIONAL: route distance and mode select braking flags; adjusts speed f44 and acceleration f4C toward target fDC. Live name stays `func_801214A0` |
| `st05 0x8012A16C` | `Stg_route_check_separation` | func (proposed) | FUNCTIONAL: for matching axis cells, accepts a nearer signed separation, can reduce the target speed, and sets proximity masks 0x02/0x04. Live name stays `func_8012A16C` |

The `Stg_player_in_front_box` family already has named copies on master. The st04 copy `func_80104AC4` remains unnamed here: family member files are changed on lane3, lane4, swfix and lane6, so the task's family ownership rule defers the complete rename. Other symbol names remain proposals or unknown rather than expanding this pass into another lane's files or executable lint repairs. The task report lists the exact skipped functions and the existing access/prototype findings that defer their local renames.

### m7-lastasm1 r1 (decomp)
| Address | Name | Kind | Source |
|---|---|---|---|
| `0x80062CF0` | same | func | kept: the 14-row cursor step of a debug-text menu (the twin of `func_80063058`), writes the chosen row to Player_work f170/f172; what the row chooses is not identified |
| `0x800392CC` | same | func | kept: the scene camera's held step (behind the player, distance blended to 0x4B0/0x190 by pad bit 1); the camera block `D_800A3958` and its caller `func_80038894` are unnamed, so no subsystem name yet |

Locals and types: `ModeMenuRec` / `ModeMenuSub` (the record and its cursor part, PS1-layout); `sel`, `pl`, `sub` are role names (`func_80062CF0` is FUNCTIONAL since m7-lastasm1 r1fix: its only matching form held the row's flag word in a temp across the `D_800987D4` store, a refused device). `D_80098700` (the key-repeat counter) keeps its name: only this function is C among its readers. `func_800392CC`: `cam` is the camera block (PS1-layout); `n` is the blend counter after the step; `D_80097D4C/50/54` keep their names (blend flag, counter, goal: only this function reads them).

### m7-retry4a naming pass

| Address | Name | Kind | Source |
|---|---|---|---|
| `st05 0x8012B948` | kept; `rec`, `index`, `count`, `distance`, `unused` | func | MATCHING with the shared original frame slot. Sends one table-derived value to `func_8005C224`; the value purpose, table identities and calling state remain unknown, so function and globals retain their names. The existing assembly-derived fixture stays enabled. |

### m7-retry4a random selector family naming pass

| Address | Name | Kind | Source |
|---|---|---|---|
| st05 `0x8010E0D8`, st08 `0x8010386C`, st0f `0x80101C4C`, st1c `0x801010C0` | `func_` kept; proposed `Stg_pick_action_delay` | func | Behaviour: selector-dependent state increments and animation/speed updates, followed by a random row value in the tail countdown. The actor and the meanings of the three rows are unknown; the subsystem-specific name remains a proposal. The other fourteen family copies are busy. Locals are `rec`, `tail`, `delay_row`, `choice`; no global or shared field is renamed without evidence. MATCHING, with the existing st0f/st1c fixtures retained. |
### m7-singlerule1 r1: stage muzzle shot, first hit and screen flash

| Address | Name | Kind | Source |
|---|---|---|---|
| st19 `0x8010601C` | `St19_fire_muzzle` | func, FUNCTIONAL; locals | Behaviour: a positive selected shot count fires from actor point 4 or 7, starts piece motion toward the player, spawns a kind-3 effect, and advances the selector. Parameters/locals are `actor`, `shot_work`, `player`, `piece`, `effect_origin`, `effect`, `muzzle_index`, `remaining`. The actor's identity and the other uses of its shared fields are unknown; shared globals/fields retain their names. |
| st17 `0x8010A7E4` | `St17_apply_first_hit` | func, MATCHING; locals | Behaviour: the first nonzero low-24-bit near-object hit reduces f6E, requests sound 0xA0, sets f15E, and starts the cursor effect group when life runs out. Parameter/local names are `actor`, `entry_offset`, `hit`, `hit_mask`. The other word in each hit entry and the shared record fields have broader, unproven roles, so their global/field names stay. |
| st1a `0x801022DC` | `St1a_draw_screen_flash` | func, MATCHING; locals | Behaviour: chooses a shade/mode byte from the flat stride-7 table and, if nonzero, emits a full-screen tile plus draw-mode packet. Local names include `random_value`, `shade_table`, `shade_row`, `tile`, `draw_mode`, `next_primitive`, `ordering_table`, `shade_mode`, `mode`, `grey`. The broader table sequence and shared buffer global retain their names. The existing header declaration and wrapper-signature key follow the function rename. |

## m7-names13 r1: lane4 stage comments and local names (2026-11-02)

The pass keeps function, global and field symbols unchanged. Names below follow declared record views, explicit casts, table indices and direct uses; unknown object and table roles retain their address or offset names. Family names already present on master are deferred where the other lane branches overlap family files. No executable tokens, types, declaration order, layouts or compiler options change. Existing codegen evidence is retained; measured NEEDED comments cover 268 form variants at 224 sites. PLAIN MATCHES simplifications need executable edits and remain follow-up work under this task's no-code-change rule.

| Source | Name / disposition | Kind | Evidence and scope |
| --- | --- | --- | --- |
| `st10/text.c` | symbols unchanged | comments / locals | 3 new human comments; local or parameter names in 59 functions (63 identifier mappings). |
| `st10/text_8010558C.c` | symbols unchanged | comments / locals | 1 new human comment; local or parameter names in 30 functions (49 identifier mappings). |
| `st10/text_80108C68.c` | symbols unchanged | comments / locals | 4 new human comments; local or parameter names in 38 functions (65 identifier mappings). |
| `st10/text_8010C1E8.c` | symbols unchanged | comments / locals | 0 new human comments; local or parameter names in 19 functions (24 identifier mappings). |
| `st10/text_8010DFB8.c` | symbols unchanged | comments / locals | 0 new human comments; local or parameter names in 6 functions (6 identifier mappings). |
| `st10/text_8010EB64.c` | symbols unchanged | comments / locals | 0 new human comments; local or parameter names in 3 functions (3 identifier mappings). |
| `st11/text.c` | symbols unchanged | comments / locals | 0 new human comments; local or parameter names in 49 functions (51 identifier mappings). |
| `st11/text_801041A4.c` | symbols unchanged | comments / locals | 0 new human comments; local or parameter names in 29 functions (47 identifier mappings). |
| `st11/text_80107EF8.c` | symbols unchanged | comments / locals | 2 new human comments; local or parameter names in 13 functions (15 identifier mappings). |
| `st11/text_80108DA4.c` | symbols unchanged | comments / locals | 0 new human comments; local or parameter names in 1 function (1 identifier mapping). |
| `st12/text.c` | symbols unchanged | comments / locals | 7 new human comments; local or parameter names in 27 functions (32 identifier mappings). |
| `st12/text_801018E8.c` | symbols unchanged | comments / locals | 1 new human comment; local or parameter names in 41 functions (42 identifier mappings). |
| `st12/text_801046B8.c` | symbols unchanged | comments / locals | 0 new human comments; local or parameter names in 15 functions (29 identifier mappings). |
| `st12/text_80105994.c` | symbols unchanged | comments / locals | 0 new human comments; local or parameter names in 14 functions (32 identifier mappings). |
| `st12/text_801070D0.c` | symbols unchanged | comments / locals | 0 new human comments; local or parameter names in 6 functions (12 identifier mappings). |
| `st17/text.c` | symbols unchanged | comments / locals | 10 new human comments; local or parameter names in 7 functions (9 identifier mappings). |
| `st17/text_80100F10.c` | symbols unchanged | comments / locals | 0 new human comments; local or parameter names in 1 function (1 identifier mapping). |
| `st17/text_80101130.c` | symbols unchanged | comments / locals | 0 new human comments; local or parameter names in 11 functions (14 identifier mappings). |
| `st17/text_80101E74.c` | symbols unchanged | comments / locals | 3 new human comments; local or parameter names in 12 functions (24 identifier mappings). |
| `st17/text_80102D3C.c` | symbols unchanged | comments / locals | 0 new human comments; local or parameter names in 7 functions (13 identifier mappings). |
| `st17/text_801039E0.c` | symbols unchanged | comments / locals | 0 new human comments; local or parameter names in 16 functions (23 identifier mappings). |
| `st17/text_80105A0C.c` | symbols unchanged | comments / locals | 0 new human comments; local or parameter names in 16 functions (32 identifier mappings). |
| `st17/text_80106B70.c` | symbols unchanged | comments / locals | 0 new human comments; local or parameter names in 4 functions (9 identifier mappings). |
| `st17/text_8010702C.c` | symbols unchanged | comments / locals | 0 new human comments; local or parameter names in 23 functions (44 identifier mappings). |
| `st17/text_80108BD4.c` | symbols unchanged | comments / locals | 0 new human comments; local or parameter names in 4 functions (11 identifier mappings). |
| `st17/text_80109334.c` | symbols unchanged | comments / locals | 42 new human comments; local or parameter names in 44 functions (84 identifier mappings). |
| `st17/text_8010C36C.c` | symbols unchanged | comments / locals | 3 new human comments; local or parameter names in 82 functions (168 identifier mappings). |
| `st17/text_8011552C.c` | symbols unchanged | comments / locals | 6 new human comments; local or parameter names in 52 functions (58 identifier mappings). |
| `st17/text_80119474.c` | symbols unchanged | comments / locals | 19 new human comments; local or parameter names in 19 functions (21 identifier mappings). |
| `st1b/text.c` | symbols unchanged | comments / locals | 7 new human comments; local or parameter names in 45 functions (76 identifier mappings). |
| `st1b/text_801022D4.c` | symbols unchanged | comments / locals | 0 new human comments; local or parameter names in 52 functions (57 identifier mappings). |
| `st1b/text_801054DC.c` | symbols unchanged | comments / locals | 0 new human comments; local or parameter names in 26 functions (40 identifier mappings). |
| `st1b/text_80106810.c` | symbols unchanged | comments / locals | 0 new human comments; local or parameter names in 9 functions (10 identifier mappings). |
| `st1b/text_80106F04.c` | symbols unchanged | comments / locals | 0 new human comments; local or parameter names in 10 functions (16 identifier mappings). |
| `st1b/text_801079C0.c` | symbols unchanged | comments / locals | 0 new human comments; local or parameter names in 39 functions (53 identifier mappings). |
| `st1b/text_80109988.c` | symbols unchanged | comments / locals | 0 new human comments; local or parameter names in 9 functions (20 identifier mappings). |
| `st1b/text_8010A528.c` | symbols unchanged | comments / locals | 2 new human comments; local or parameter names in 24 functions (37 identifier mappings). |

## m7-stagebig2 r1: 1,328-byte turning-actor mode handler family

| Source | Name / disposition | Kind | Evidence and scope |
| --- | --- | --- | --- |
| st0a `0x801099DC`, st0c `0x8010695C`, st10 `0x80106680`, st11 `0x80105298` | keep `func_` | func, MATCHING | The mode handler (`f03 & 0xF`, modes 0..2) of an actor with a turning part: turns the heading `f56` toward the player with `func_80031BEC` (mode 2 by the signed byte `f0E`), then the part angle at sub-record +0x44, with sounds 0xDB / 0xDC while each turns; modes 1 and 2 also move at speed 0xA0, then the per-frame step runs. Which actor it is was not seen, so no name. Parameter `actor` (was `r`), locals `sub`, `mode`, `turn`, `side`, `ang`, `ground_y` (the `func_80048E6C` height), `hit` (the `func_8004B414` mask). st0a's `StgSub2E8` names `countdown` / `sound_timer` / `side_sound_timer` (+0x46 / +0x48 / +0x49) as the other three copies already did. |

## m7-stagebig2 r1: 804-byte burst attack handler family

| Source | Name / disposition | Kind | Evidence and scope |
| --- | --- | --- | --- |
| st0a `0x8010A02C`, st0c `0x80106FAC`, st10 `0x80106CD0`, st11 `0x801058E8` | keep `func_` | func, MATCHING | The attack step its caller runs in state 3 (the caller sets the tail's timer 3, cooldown 0 and clears flag bits 0xA first): when `fAD` lags `fAC` and the cooldown is 0, it passes `fAC` to `func_80032304` and fires a pool object (kind 3) from the part at `f180[1]` with sound 0xDD along heading `f56` + `turn`, sets the player work's `fC4` 0x2000 further on and adds an effect (kind 3) on the shot; otherwise losing bit 2 of `func_80030628` restores the saved mode and state with cooldown 0x1E. Which actor it is was not seen, so no name. Parameter `actor` (was `r`); locals `sub`, `pl`, `shot`, `fx` kept. |
| `StgBurstTail` (+0x2E8 tail, 0x54 bytes) | `turn` +0x44, `mode` +0x48, `resume_mode` / `resume_state` +0x4C / +0x4D, `flags` +0x4E, `timer` +0x52, `cooldown` +0x53 | type, fields | Taken over from the old st0c FUNCTIONAL; each copy defines it once. `turn` is added to the heading, `resume_*` are written back to `f09` / `state`, `cooldown` is reset to 0x1E and counted down here, `timer` is tested for 0 and decremented. `f32E`, `f332`, `f338` stay unnamed (not read here). |

## m7-retry1a r1: stage actor set-up family (st1a, st09)

| Source | Name / disposition | Kind | Evidence and scope |
| --- | --- | --- | --- |
| st1a `0x8010E9E4`, st09 `0x8010E7BC` | `Stg_ground_obj_init` (named by m7-stagerule1) | func, MATCHING | Set-up of a stage actor (`StgRec`) with the sub-record at +0x348: the hit points from byte +8 of the per-kind record `D_80098844[f02]` (times 16, into the life f6E and fB0 / fB2), pos.y on the ground (`func_80048E6C`), animation 5. Which actor it sets up is unknown. Locals `hit_points`, `ground_y`, `kind_rec`. st13 `func_8010F310` (same asm) is in a file lane6 changes and is left alone |

### m7-retry3a r1 (lane6, 2026-11-03): names kept

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `main 0x8001B33C` | same | func | kept, FUNCTIONAL (m7-names16-r1fix2): starts every used one of the four 8-byte sound slots at `D_80098AF8` (by access number alone when the mode byte +2 is 0, else with the sequence number at +4); its siblings (`func_8001AEF0` and the other slot walkers) and the callees `func_80070114` / `_SsSndPlay_8007013c` are not named yet, so a name would be a guess. Locals `slots` (the `SepSlot` view of the table, as in its siblings) and `i` (slot index); the matching asm's sequence cursor runs past the table (`docs/hard-m7-retry3a.md`). |

### m7-retry5a palette fade naming pass

| Address | Name | Kind | Source |
|---|---|---|---|
| `st00 0x80119580` | `Stg_anim_palette_fade` proposed | func | MATCHING; the function interpolates sixteen palette colours by elapsed animation ticks, or copies the previous palette once. Renaming is deferred because its declarations are in lane3/lane4-owned st00 files. Local names describe palette slot, colours, channels and timing. The shared palette globals retain their names; their broader ownership is not established. |

### m7-retry5a actor dialogue naming pass

| Address | Name | Kind | Source |
|---|---|---|---|
| `st03 0x8010AFC0` | `Stg_player_dialog_step` proposed | func | MATCHING; player-bound dialogue sequence with messages, turning, animation and release. Actor identity and the fixed target's broader role are unknown. Actor/player/turn-step locals are role names. Global and offset field names stay until their broader meanings are established. Rename deferred because the fixture registration files are busy in lane3/lane4; the original fixture name and registrations remain. |

### m7-retry11a stage effect setup naming pass

| Address | Name | Kind | Source |
|---|---|---|---|
| `main 0x800433FC` | `func_` kept | func | MATCHING; state 0 of a stage effect, dispatched by `func_800433C0`. The effect identity and offset fields' broader meanings are unknown. `rec` is the effect record and `near_obj` the object selected by its near-object id. Existing assembly-derived fixture retained; no global or shared field rename. |

## m7-retry11b r1

`Contact_move_target` keeps its established behaviour name. Shortened the comment and named the object part index, probe mode, target record, current/previous positions and collision result. Original sibling `func_8004BDC8` alone leaves sp+0x10..0xAF unused: its 0xC8 frame saves only at +0xB0..0xC0, forms no stack address, and calls functions with at most three arguments. It covers both complete unused intervals of `Contact_move_target`, +0x20..0x37 and +0x78..0x87. No union of siblings or artificial C frame is used. The original byte identity and the fresh normal-link MATCH (404 B) support promotion; no standalone equivalence fixture exists and no new PC-model claim is made. Reversing local/parameter names and removing comments preserves every C token.

`func_80030D30` retains its symbol because the proposed name would reach other lanes' callers. Named the positional/calculation work array and frame gap, and shortened the human comment. The original 0x40 frame uses +0x10..0x1B and saves +0x28..0x3F; its entire +0x1C..0x27 unused interval is covered by `func_8003EEC0` alone (original 0x50 frame, saves +0x40..0x4F, no formed stack address, calls of at most four arguments). The unsigned low-word products and subtraction preserve the existing defined-output domain; the independent 64-bit instruction-model fixture remains registered, including endpoint/product-wrap cases and excluding the original divide trap. Normal-link MATCH: 440 B. Reversing local names and stripping comments preserves every C token.

## m7-retry7a: linked st06 slot

| Address | Name | Kind | Source |
|---|---|---|---|
| st06 `0x80119B78` | `Stg_linked_slot_create` | func | MATCHING: allocates a type-0x20 slot, registers its index, links it to the owner and copies position/facing. Called for indices 3..6; the game role and other record fields are uncertain. Existing assembly-derived fixture retained. |

## m7-retry7a: Stg_stage_slots_create family

| Address | Name | Kind | Source |
|---|---|---|---|
| st05 `0x80129ACC`, st06 `0x80119EFC`, st08 `0x8010F024` | `Stg_stage_slots_create` | func | MATCHING family: selects the count-table row from stage/entry state, creates pool slots and records their addresses, or releases its own record for an unsupported selection. The object role is uncertain; globals keep their established names. |

## m7-retry7b r1

The free shot initializers share the established family name `Stg_shot_init`.

- st0a and st11 `Stg_shot_init`: already named by the lane6 merge (m7-stagerule1); the merge kept master's names and locals and ported only lane4's overflow-free `u32` arithmetic.
  The st11 fixture is master's `st11_Stg_shot_init.c`, with lane4's extra edge vectors folded in.

- st05 `Stg_shot_init`: established function name retained; short behavior comment and readable shot, rotation, matrix, vector and coordinate locals. The independent scale-field stores cite the 11-01 ruling.

- st10 `func_8010AF9C`: renamed to the shared family name; short behavior comment and readable shot, rotation, matrix, vector and coordinate locals. The independent scale-field stores cite the 11-01 ruling.


## m7-retry7c r1

The 364-byte random-action family now uses a genuine three-field `StgChoiceTail` in all 16 free copies. Each has a short behavior comment, `action` and `countdowns` locals, and the tail fields `countdown` and `heading`. The f35E field keeps its offset name; its meaning and the actor identity are not known, so function and global address names remain. No shared record field was renamed.

Copies: st03 `func_8010885C`, st04 `func_80102E34`, st05 `func_8010E0D8`, st06 `func_8010A020`, st08 `func_8010386C`, st0a `func_801056F0`, st0b `func_80107F78`, st0c `func_80103990`, st0f `func_80101C4C`, st10 `func_80103010`, st11 `func_801022CC`, st12 `func_801027E0`, st19 `func_80101B4C`, st1a `func_8010A218`, st1b `func_801031BC`, st1c `func_801010C0`. The st0d/st13 files are busy and untouched. Existing equivalence fixtures remain registered; their stable function names need no harness edit.

Merge note (orchestrator, 2026-11-03): master already held st05 `func_8010E0D8`, st06 `func_8010A020`, st08 `func_8010386C`, st0c `func_80103990`, st0f `func_80101C4C` and st1c `func_801010C0` as MATCHING in the two-field `StgSubTail` form (farmhits 57bbd89db / 7219fd79e). The merge keeps master's form for those six, so ten copies use `StgChoiceTail`. The st03 `func_80108EC0` question is answered in `docs/lane-rules.md`: it stays FUNCTIONAL.

## m7-retry10b r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x80101DF8` | same (st15) | func | kept: initialises a stage record (f158/f15C constants, `func_800322A8(rec, 0, 0)`, the six f180 entries' brightness 0x4210 with bit 15 on entry 3, f0E/f0F cleared, f08 stepped); what the record is in st15 is not identified, so no name |
| `0x80100AE8` | same (st18) | func | kept: the init handler of an st18 stage record (scratch cleared, f158/f15C constants, the two schedule cursors `D_801078C4`/`D_801078C8` set to their tables, 24 brightness halfwords 0x4210, f08 stepped); what the record controls is not identified, so no name |

Locals: `rec` (the `StgRec`), `i` (the f180 entry, counting down), `bright` (the fill brightness 0x4210, the 11-01 named-constant local). The old `St15InitControl` view is gone; the function now uses the `StgRec` fields.

`func_80100AE8` locals: `r` (the `StgRec`), `i` (the entry, counting down), `bright` (the 11-01 named-constant local). The cursors `D_801078C4`/`D_801078C8` keep their names: what their tables schedule is not identified.

## m7-copies1 r1

Spark packet store-order family (03deb3d60, naming pass e5346d711). No function, global or field names; no `docs/naming.md` rows.

- st0a `func_801091F0`, `func_80109294`; st17 `func_801028D0`, `func_80106848`; st0d `func_801093C8`: parameters `spark`
  (or `entry` with a local `StgSpark *spark` where the table passes another type) and `color`; locals `packet` (the
  `func_8002D464` packet, a `PS1-layout` word view) and `base` (the texture base from the stage table), the names
  st0d `func_80109324` got in m7-retry6a.
- Short comments: the 164 B copies fill a sprite packet (color minus step * 0x10101, position, fE and f8, constants);
  the 208 B copies add a texture base in words 3, 5, 7 and 9. The `(u16)` read of f8 carries a comment (zero-extended).


## m7-solsw1 r1

`func_800534E0` is MATCHING through a typed carried-vector pointer with three distinct coordinate fields. Its comment describes the contact helpers' translation and rotation work; parameters and locals now name the object, position vectors, matrix and turns. `Contact_carry_position` is proposed in `docs/naming.md`. The symbol remains because the complete rename would edit `src/pc/functest/` outside the pool. Shared fields retain their existing names and offsets. No standalone fixture exists for this function; the existing callers' fixtures and typed recording-double hooks remain registered.

## m7-solsw2 r1

- Main `func_8003B4BC`: retained readable `stage`, `record`, `group`, `row`, `word`, `shift` and `choice`; shortened the behaviour comment after promotion. `Stage_choice_increment` stays proposed because its PC fixture identifiers are outside the source pool. D_80089F04/D_800BD3B8 keep address names: the signed group selection and packed choices are established, their wider ownership is not. Existing assembly-derived fixture retained.
- Main `func_8003B540`: `rec` becomes `record` and `sh` becomes `shift`; kept the parameter types and declaration order. Short comment documents the signed group and unmasked state. `Stage_choice_set` stays proposed because callers and PC fixtures lie outside the pool. The two tables retain address names for the same ownership reason as the increment function; the assembly-derived setter fixture remains.
- Main `func_8003A538`: short behaviour comment; locals are `matrix`, `entry`, `slot_index`, `block_words`, `words`, `header_word`, `twice_count` and `item_word`. The header pointer becomes the item-word cursor after its header value is read (11-02 dead-value reuse). `Light_stage_models` stays proposed because callers/PC fixtures lie outside the pool; lighting globals retain address names. Existing assembly-derived fixture retained.
- Main `func_8003A744`: short behaviour comment; retained `matrix`, `address_mask`, `header_word` and `twice_count`, with `slot_index`, `header_slot`, `words` and `item_word` for the cursors. Named non-const address mask is set once before the loop (11-01 ruling; const is six lines off). `Light_fixed_models` stays proposed because callers/PC fixtures are outside the pool. Existing assembly-derived fixture retained; lighting globals keep address names pending wider ownership evidence.

## m7-retry10c r1

`func_80067B7C` (main, MATCHING): name kept. It turns the 30 Hz frame counter `D_800C1B24` into h:mm:ss and writes six digit glyphs from `D_8008D028` to `D_80097FF4..FB`. Locals: `sec`, `min`, `hr`, and `d` (the current digit, reused for each lookup). The proposal `Save_timer_write_clock` is dropped: nothing proves the clock text belongs to the save screen (the only caller is an st15 stage step). The globals keep their address names.

`func_800679B8` (main, MATCHING): name kept. The twin of `func_80067B7C` on the frame counter `D_800C1B1C`: it stores the six h:mm:ss digits at `D_80098800..05` and their glyphs at `D_80097FD4..DB`. Locals: `sec`, `min`, `hr`, `d` (the current digit). The only caller is in `game_800155A4.c`; the globals keep their address names.

## m7-solsw3 r1

`st1a func_8011C260` keeps its symbol: the damage reaction is clear, but the foe kind and descriptor table are not identified.
The comment is shortened to its inputs, effects and return value. Locals name the hit sub-record, hit word, damage,
threshold test and pad-fill loop. No globals or shared fields are renamed.


## m7-soltest1 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st13 0x80102280` | (name kept) | func | Steps a stage actor, starts recoil from the player's yaw, releases it on contact, or advances motion and screen position; the actor kind is unknown, so no function name is inferred. |

The short comment states the behavior and the unknown actor identity. Locals are
`rec`, `hit_effect`, `player_yaw`, `contact_flags`, `frames_alive` and
`shared_frame`. `D_800B5206[0]` remains the shared address alias of
`Player_work.rot.y`; the frame tables and stage-dependent record fields retain
their existing names. No global, field, type or function symbol is renamed.
The existing independent fixture remains registered under its stable name.

## m7-solsw32 r1

`main:Actor_seek_target` is MATCHING with one typed cursor for the fourth pool's 0x50-byte slots.
Its existing behaviour name stays; the comment describes selection and the stored PS1 address.
Locals name the actor, probe position, zero angles, best distance, target address and candidates.
Pool globals keep their D_ names because their actor identities are not established; no shared field is renamed.
Reversing the local renames and removing comments proves token identity to the conversion commit.
The existing independent fixture and its registration remain unchanged; execution belongs to the orchestrator.

## m7-solsw30 r1

`st05:func_801090AC` keeps its address name because the stage object and its completion flag are not identified. The short comment describes the state-0 reset (clears record f350) and the position-based turn step. Its parameter and locals are `record`, `sub` and `turn_step`; shared fields and the player-storage symbol retain their established names. FUNCTIONAL (review r1: the MATCH re-spelled the f350 store through `StgTail348`, D7 unchanged, restored); byte identity at 359cd9866 stays the equivalence proof. The out-of-pool st03 copy is unchanged.

## m7-solsw12 r1

`st09 func_80118DC0` keeps its symbol: the code shows a state handler that spawns an effect, fades and scales a record, then releases it, but does not identify the stage object. The short comment describes those effects; locals `hit_kind`, `effect` and `scale` replace `hit`, `fx` and `t`. The halfwords at actor +0x2C keep their offset forms (`f2C`, `p2C + 2`) because their broader meaning is unknown. `D_8011E4FC` keeps its name: these growing scale components have other users. No symbol or shared-field rename, so no names-table row. Reversing the three local names and removing comments preserves every function C token. The function is FUNCTIONAL (review r1: the D7 one-use pointer `p2C`); these names are in its PC body, and the PS1 build is `INCLUDE_ASM`. No standalone functest exists; its byte identity at 359cd9866 is the equivalence evidence. The st00 family copy `func_80114170` is outside the pool and untouched.

## m7-solsw11 r1

st0d `func_801060A4` retains its address name: the code shows a random action chooser, but does not identify the actor. Locals are `rec`, `tail`, `action` and `countdowns`. The short comment describes the state/animation changes, heading and second random countdown. The descriptor and countdown tables, and the uncertain f16 tail field, retain their names. The independent `st0d_func_801060A4` fixture remains registered and unchanged.

## m7-solsw13 r1

st04 `func_801061D8` is MATCHING after `8b86f4fd3`. Its short comment describes the scripted player/camera sequence, cancellation and actor release. The actor is not identified, so the function and its globals keep their names; the kept-name row is in `docs/naming.md`.

Locals `target_pos`, `heading_delta` and `shared_frame` identify the position target, heading correction and shared unused frame slot. The existing `rec`, `camera`, `player` and `status` already describe their roles. No field type or symbol is changed. The independent `st04_func_801061D8` fixture is retained for the orchestrator's tests.

## m7-solsw20 r1

Main `func_80013578` has a short comment describing title task kind 0's stage toggle, sub-index clear, transition byte and main-task restart. The parameter `task` already names its role; there are no locals. `Title_toggle_stage` stays proposed in `docs/naming.md` because the symbol and fixture rename reaches `src/pc/functest/` outside the source pool. `D_800C1B61` and `D_800C1B92` keep their established names pending a wider naming pass. The assembly-derived fixture in `main_task_controls.c` remains registered, including its aliased task-byte cases; no fixture or harness file was changed.

## m7-solsw22 r1

st06 `func_80117BF0` keeps its symbol because the stage object's identity is not established. Its short comment describes the turn, child launch and f0C wait. Parameters and locals now read `obj`, `player`, `child`, `tail` and `turn`; the typed tail documents its field offsets and PS1 child address. Shared record fields and globals retain their established names. The narrow turn local keeps its measured NEEDED comment. No standalone functest existed for this function; the exact original-byte match remains its equivalence evidence.


## m7-solsw16 r1 (review fixes)

- Reaction family: st0e `Stg_actor_reaction_begin`, st1d `Stg_actor_reaction_begin` and `Stg_actor_reaction_begin_alt` retain their symbols, readable `actor`, `reaction` and `tint` locals, and short animation/heading/tint comments. All three are restored to the base FUNCTIONAL bodies with byte pointers and StgRec heading accesses. The private ReactionTail view is removed: rerouting a base-addressed heading access did not remove D7. Original historical byte-identity equivalence comments remain; there are no standalone fixtures to retire.

- Variant initializer family: st0e/st1d `Stg_actor_variant_init` retains its name, short descriptor/motion/animation comment, and readable `actor`, `block`, `type_life` and `type_flags` locals. Both are restored to the base FUNCTIONAL bodies, including the original descriptor-flags temporary and store order. VariantTail is removed; +0x385 again uses StgRec and +0x384 keeps its uncertain offset access. Original historical byte-identity equivalence comments remain; neither copy has a standalone fixture.

- st1d `func_8010D27C`: retains the short initialization comment and the `h` to `actor_bytes`, `sub` to `tail`, and `v` to `type_life` renames in its restored FUNCTIONAL body. The actor kind and descriptor table retain their address names. VariantTail is removed and the original StgRec/byte-offset accesses return. The independent assembly-derived fixture `st1d_func_8010D27C` remains registered and unchanged.

## m7-solsw18 r1

`st13 func_8011465C` keeps its symbol because the animation record's stage object kind is unknown. Its short comment describes node lookup and counter initialization; locals now name the record bytes and the first/second node addresses. The countdown tables retain address names because their wider ownership is not established. The independent assembly-derived fixture `st13_func_8011465C` and its registration are retained unchanged; the orchestrator runs the suites.

`st1a func_80122A24` also keeps its symbol because the stage object kind is unknown. Its four-line comment describes the countdown and direction effects; locals name the effect count/index. Shared field and table names stay unchanged. Review round 1 restores FUNCTIONAL: sp+0x10..0x27 is unexplained, and `func_80122448` has live locals there rather than the same empty slot. The frame local and split color temporaries are removed. The existing `st1a_func_80122A24` fixture and registration remain unchanged.


## m7-solsw24 r1

- Main `func_80039630`: added a short camera-state comment. Existing role names `camera`, `cam_dist` and `unused` remain; the lint-required heading snapshot is named `heading`. `Camera_target_start` is proposed in `docs/naming.md`; callers and PC fixture consumers are outside this task's pool, so the symbol is not renamed. `D_800A3958` remains the shared camera block, with its existing `CameraWork` field names and layout contract; player-coordinate externs and the shared distance word retain their established names. The assembly-derived fixture remains registered and unchanged.

## m7-solsw6 r1

`func_80020A4C` is MATCHING (ad770aa7b), with its existing equivalence fixture kept.
The proposed name is `Map_window_draw`; the symbol stays because the PC fixture and
recording doubles are outside the worker's source pool. Its short comment describes
the mode-1 window draw and queue/bitmap work. Locals `x`/`y` are `col`/`row`,
`x0`/`y0` are `first_col`/`first_row`, and `x1`/`y1` are `col_end`/`row_end`;
`pos` and `tile` already name their roles. Shared globals keep their names.

## m7-solsw7 r1

No MATCHING promotions: thirteen fresh retries missed and three other pool
functions were audited without a new form. All FUNCTIONAL bodies and fixtures
remain unchanged. No symbol, global, field, or local rename landed; no names-table
row or [sym] commit is needed. Evidence: `docs/hard-m7-solsw7.md`.

## m7-solsw8 r1

No MATCHING promotions. The 21-function loader pool remains FUNCTIONAL;
the two fresh retries are recorded in `docs/hard-m7-solsw8.md`.
No new naming pass, symbol rename, names-table row, or fixture retirement.

## m7-solsw9 r1

No FUNCTIONAL function reached MATCHING in this retry pass. No symbol, parameter,
local, field or comment changes were retained, and no names-table rows were added.

## m7-solsw10 r1

No functions were promoted from FUNCTIONAL to MATCHING. All scratch forms were
restored, so no naming pass or names-table row was added. Existing names, comments
and proposals stay as they were. The measurements are in `docs/hard-m7-solsw10.md`.

## m7-solsw14 r1

No FUNCTIONAL function became MATCHING. No naming pass, symbol change or
names-table row was needed; the existing function comments and locals remain.
The nine-function census and four fresh retries are in `hard-m7-solsw14.md`.

## m7-solsw23 r1

No function was promoted: 17 pool functions were measured and history-screened; fresh interpolation-rounding,
shadow-position and typed-band-cursor forms all missed. All FUNCTIONAL bodies, comments, names and fixtures
remain unchanged. There is no new names-table row or naming commit. Retry evidence is in `docs/hard-m7-solsw23.md`.


## m7-solsw25 r1

All 17 owned FUNCTIONAL entries were measured and history-screened. Five fresh
retries produced no closer form or MATCHING promotion; every production body
and existing fixture remains unchanged. No naming pass, symbol rename, new
name proposal or names-table row is due. The retry forms, earlier-attempt
boundaries and complete family census are in `docs/hard-m7-solsw25.md`.

## m7-solsw26 r1

No MATCHING promotions: six fresh retries missed and eleven other pool entries were measured and
history-screened. Production source and existing names remain unchanged; no new name or naming-table row.
Details: `docs/hard-m7-solsw26.md`.

## m7-solsw27 r1

No function was promoted: four fresh retries missed and thirteen entries were
measured and screened against prior attempts. Existing FUNCTIONAL names, local
names, comments and fixtures are unchanged. No new name or naming-table row is
proposed; there is no newly finished function requiring a `[sym]` commit.

## m7-solsw28 r1

No MATCHING promotion resulted from the five fresh retries and twelve screened
functions. Existing function/local names, comments, proposed names and fixtures
remain unchanged. No naming-table row or `[sym]` commit is needed for this attempt.
Search measurements and family scope are in `docs/hard-m7-solsw28.md`.

## m7-solsw31 r1

No FUNCTIONAL-to-MATCHING promotion was retained. All trial source edits were restored; existing comments, local names, symbols, naming-table rows and fixtures remain unchanged. The fresh misses and measured pool are recorded in `docs/hard-m7-solsw31.md`; no separate `[sym]` commit is needed.

## m7-solsw34 r1

No function was promoted. All trial source edits were restored, so no naming pass or names-table row
was required. The exact st05 byte-test candidate remains a ruling question in `docs/hard-m7-solsw34.md`.

## m7-solsw36 r1

No MATCHING promotion survived this retry pass, so no naming pass is due. The
two SUPPORT trials were restored. Function, global, field and local names and
all existing comments remain unchanged; no names-table row was added.

## m7-solsw37 r1

No functions reached MATCHING in this retry. No naming pass, name-table row,
source comment, local rename, symbol rename or fixture change was made.

## m7-solsw38 r1

No MATCHING promotions: all 16 assigned FUNCTIONAL functions keep their names,
comments, locals and fixtures. Five functions received fresh scratch trials;
none matched in an allowed form. No naming-table row or symbol change is due.
See `docs/hard-m7-solsw38.md` for measurements and the screened exclusions.

## m7-solsw5 r1

st15 `func_801003A0`: the r1 naming pass (`parent`, `child`, `lock_clear`, the file-local `StgCompoundLinks` view with `child38`) belonged to the MATCHING form refused in the fix round (f38 union ruling, user 2026-11-03) and was dropped with it. The function is back to master's FUNCTIONAL form, comment and names; no name changed.


## m7-solsw15 r1

No function reached a legal MATCHING form. No new names, field renames or naming-table rows were added;
all existing comments, locals and fixtures remain unchanged. Retry figures and rejected forms are recorded
in `docs/hard-m7-solsw15.md`.


## m7-solsw19 r1

No function reached MATCHING. The three retried bodies and all other pool functions retain
their existing names, comments, types and fixtures. No naming-table row or symbol change
was made; retry measurements are in `docs/hard-m7-solsw19.md`.

## m7-solsw21 r1

No function was promoted in the 34-entry retry pool. All production bodies, existing names,
and fixtures remain unchanged; no naming pass or names-table row is required. Fresh misses
and the complete measured survey are recorded in `docs/hard-m7-solsw21.md`.

## m7-solsw42 r1

st03 `func_80113DB8` keeps its symbol: its node-loading and animation-row setup
are understood, but the stage object kind and countdown table ownership are not.
It has a short behavior comment and readable `record_bytes`, `first_node` and
`second_node` locals. Its existing assembly-derived fixture stays registered.
No shared global or field names changed; the names-table row is in `docs/naming.md`.

## m7-solsw50 r1

`main:func_8003BE6C` is MATCHING after removing its redundant actor-pointer local.
The naming pass calls its restore selector `restore_save` and the staged-image view
`save_image`, and supplies a short behavior comment. `Actor_reset_stage` is a proposal
in the names table: completing the symbol rename would edit PC fixtures outside the
source pool. Unknown fields and globals keep their existing names. The registered
assembly-derived fixture remains unchanged. Reversing the two scoped renames and
stripping comments proves token identity with the conversion commit.

## m7-solsw53 r1

`main:func_80065384` stays FUNCTIONAL: its matching form (hoisted `i = 0` plus a
sum cursor) was refused in review as a placement device. The FUNCTIONAL body keeps
the readable `word`, `seed_hi` and `seed_lo` locals and a comment describing the
block layout and checksums. `Save_image_seal` is a certain behaviour name, recorded
as proposed in `docs/naming.md`: applying it would change PC callers and fixture
files outside this task's source pool. No global or field needs a new name.

## m7-solsw39 r1

No functions promoted or renamed. All 17 pool entries keep their existing
names, comments and fixtures; no names-table row is added. The measured
misses and prior-only exclusions are in `docs/hard-m7-solsw39.md`.

## m7-solsw40 r1

No MATCHING promotions. All 17 pool functions retain their original bodies,
comments, locals, symbols and fixtures. Four fresh misses and thirteen
history-screened entries are recorded in `docs/hard-m7-solsw40.md`.
No naming pass, names-table row or fixture retirement was needed.

## m7-solsw41 r1

No MATCHING promotions: five fresh retries missed; twelve other pool functions
were measured and history-screened without a new source form. All production
bodies and fixtures remain unchanged. No naming pass, symbol rename, names-table
row or [sym] commit is needed. Evidence: `docs/hard-m7-solsw41.md`.


## m7-solsw44 r1

No MATCHING promotions: five fresh misses and twelve measured/history-screened functions remain
FUNCTIONAL. No symbol, local, parameter, field or comment change is retained, and no names-table
row or [sym] commit is needed. The bounded probes and family exclusions are in
`docs/hard-m7-solsw44.md`; existing equivalence fixtures remain unchanged.


## m7-solsw45 r1

No pool function became MATCHING. Source comments, locals, symbols, name-table rows and fixtures remain unchanged.
The five fresh misses and twelve measured/history-screened entries are recorded in `docs/hard-m7-solsw45.md`.

## m7-solsw46 r1

No pool function reached MATCHING. No symbol, local, parameter, field or human-comment
change was retained; no names-table row or fixture retirement was needed.

## m7-solsw48 r1

No MATCHING promotions: four fresh misses and twelve functions screened without
a new source form. All sixteen FUNCTIONAL bodies and existing fixtures remain
unchanged. No symbol, global, field, parameter, or local rename landed; no
names-table row or [sym] commit is needed. Evidence: `docs/hard-m7-solsw48.md`.

## m7-solsw49 r1

No MATCHING promotions: 6 fresh misses and 10 entries screened without a new form.
All sixteen FUNCTIONAL bodies and their existing fixtures remain at the base.
No naming pass, symbol rename, names-table row or fixture retirement is needed.
The measured forms and family boundaries are in `docs/hard-m7-solsw49.md`.

## m7-solsw51 r1

No MATCHING promotions. All 16 pool functions retain their original FUNCTIONAL
bodies, comments and names; the seven fresh misses are recorded in
`docs/hard-m7-solsw51.md`. No symbol, local, field, names-table row or fixture change
was retained, so there is no finished-function naming pass or `[sym]` commit.

## m7-solsw52 r1

No MATCHING promotions. All 16 pool functions retain their existing FUNCTIONAL
bodies and fixtures; the three fresh misses are recorded in `docs/hard-m7-solsw52.md`.
No symbol, global, field or local rename, names-table row, or fixture retirement
is due, so there is no conversion or `[sym]` commit.

## m7-solsw54 r1

No MATCHING promotions. All sixteen pool functions remain FUNCTIONAL; the two
fresh misses are recorded in `docs/hard-m7-solsw54.md`. No source changes, symbol
renames, names-table rows, fixture retirements or [sym] commit were needed.
`Contact_move_target` keeps its established behaviour name. Shortened the comment and named the object part index, probe mode, target record, current/previous positions and collision result. Original sibling `func_8004BDC8` alone leaves sp+0x10..0xAF unused: its 0xC8 frame saves only at +0xB0..0xC0, forms no stack address, and calls functions with at most three arguments. It covers both complete unused intervals of `Contact_move_target`, +0x18..0x37 and +0x78..0x87. No union of siblings or artificial C frame is used. The original byte identity and the fresh normal-link MATCH (404 B) support promotion; no standalone equivalence fixture exists and no new PC-model claim is made. Reversing local/parameter names and removing comments preserves every C token.

## m7-retry11c r1

No functions were promoted or changed. The shl_04 matching scratch form needs a ruling on whether the different shl_06 shot initializer counts as a sibling for its unused frame slot; it is not retained. No naming-table rows or source naming pass are warranted. The complete census, new rejected component/store orders, family ownership and frame evidence are in `docs/hard-m7-retry11c.md`.

## m7-solsw56 r1

No function reached MATCHING. All production source trials were restored, so no
naming pass or names-table row is due. Existing names, comments, locals and
fixtures remain unchanged. Measurements are in `docs/hard-m7-solsw56.md`.

## m7-solsw57 r1

No MATCHING promotions. All sixteen pool functions retain their existing names,
comments, locals and fixtures; no naming-table row or symbol change is due.
Three fresh scratch retries missed. See `docs/hard-m7-solsw57.md` for their
measurements and the thirteen history-screened entries.

## m7-solsw60 r1

No MATCHING promotions. All 16 assigned FUNCTIONAL functions retain their names,
comments, locals and fixtures. Three functions received fresh scratch trials;
none matched in a device-free form. No naming-table row or symbol change is due.
Measurements and screened exclusions are in `docs/hard-m7-solsw60.md`.

## m7-solsw61 r1

No MATCHING promotions. The two ASM and fourteen FUNCTIONAL pool functions keep
all existing names, comments, locals and fixtures. Three functions received new
scratch forms; none matched. No naming-table row or symbol change is due.
Measurements and prior-form exclusions: `docs/hard-m7-solsw61.md`.

## m7-solsw64 r1

No MATCHING promotions: all 16 pool functions retain their names, comments,
locals and fixtures. Seven functions received fresh scratch forms; none matched
in an allowed form. No naming-table row or symbol change is due. Measurements
and the nine screened exclusions are in `docs/hard-m7-solsw64.md`.

## m7-solsw65 r1

No promotions or newly finished functions. All sixteen FUNCTIONAL bodies and their
existing comments, readable locals, names and fixtures remain unchanged. No new
names-table row or `[sym]` commit is due. Retry evidence: `docs/hard-m7-solsw65.md`.

## m7-solsw66 r1

No MATCHING promotions: all 16 pool functions keep their existing names,
comments, locals and fixtures. Four functions received fresh scratch forms;
none matched. No naming-table row or symbol change is due. Measurements and
screened exclusions are in `docs/hard-m7-solsw66.md`.

## m7-solsw67 r1

No MATCHING promotion resulted from four fresh investigations and twelve screened
entries. All source, function/local names, comments, proposed names and fixtures
remain unchanged; no names-table row or separate `[sym]` commit is due.
Measurements and family scope are in `docs/hard-m7-solsw67.md`.

## m7-solsw68 r1

No MATCHING promotions: the sixteen measured pool entries retain their names,
comments, locals and tiers (one ASM, fifteen FUNCTIONAL). Two functions received
fresh scratch trials; none matched in an allowed form. No naming-table row,
symbol change or fixture change is due. Measurements and screened exclusions
are recorded in `docs/hard-m7-solsw68.md`.

## m7-solsw69 r1

No MATCHING promotions. All 15 pool functions keep their names, comments,
locals and fixtures. Fresh trials on three functions missed; no naming pass,
names-table row or symbol change is due. Measurements and prior-form exclusions
are recorded in `docs/hard-m7-solsw69.md`.

## m7-solsw70 r1

No MATCHING promotion or new FUNCTIONAL implementation landed. All fifteen pool
functions retain their names, comments, locals, guards and existing fixtures.
No naming pass or names-table row is due; retry evidence is in
`docs/hard-m7-solsw70.md`.

## m7-retry7d r1

The three st0b spark packet writers (`func_8010AB6C`, `func_8010AC10`, `func_8010ACE0`) have short behavior comments and readable locals. The naming changes for st0b `func_80114E5C` and st0e `func_8010D7EC` were dropped with the refused packet view; both functions retain their base names and comments. The packet primitives and effect identities are not established, so function, field and global address names remain. Narrowing comments record formlint's measured alternatives. The existing two-word handler signatures remain intact; no ABI changes or fixture registration changes were needed.

The additional st0b `func_80113324` promotion has its own subsequent naming commit: a short behavior comment and readable object, coordinate-entry and corner-coordinate locals. Its genuine five-element source array and assembly-derived fixture remain intact. The owning actor is not identified, so function, field and coordinate-table names remain unchanged.

## m7-retry13a r1

All eight assigned stage functions remain unchanged FUNCTIONAL. No newly allowed, unlogged form was found, so there is no conversion or naming pass and no new names-table row. Fresh measurements, the applicable refusals, earlier attempts and free/busy family members are recorded in `docs/hard-m7-retry13a.md`. Existing behavior names, comments, locals and fixtures remain intact.

## m7-retry10d r1

`func_80062118` (main, MATCHING): name kept (what the two numbers are is not identified). It draws a framed pair of numbers on the START screen from the scratchpad primitive cursor. Locals: `prim_slot` (scratchpad +0x70), `p` (cursor), `head` (first primitive), `first`/`second` (the two drawn values), `digits` (the packet after the sprite, where the digits start), `disp_slot` (`D_80098934`), `pad` (the frame slot shared with `func_8005CCF4`/`func_8001BB4C`).

## m7-lockmask1 r1 (swfix)
| Address | Name | Kind | Source |
|---|---|---|---|
| st08 `0x801082F0` | same | func | kept: MATCHING since m7-lockmask1 (`lock_clear` mask local, 11-03 ruling); the proposal `Stg_run_camera_hold_scene` (m7-stageasm49) waits: renaming moves its functest key in `src/pc/functest/main.c` / `functest.h`, which other lanes are changing |
| st1a `0x80105DD8` | same | func | kept: a first-tick stage-event step (clears mask 0x02 on the player and on the flag byte at +0x54); which event is not read |
| st1a `0x8010693C` | same | func | kept: the same kind of first-tick event step (mask 0x02 cleared at the player and f24, set at f28 and f2C); which event is not read |
| st1a `0x8010441C` | same | func | kept: the timed player-camera entry (stages the camera, then releases both lock bits with mask 0x02); renaming would move its functest key in `src/pc/functest/main.c` / `functest.h`, which other lanes are changing |

Locals: `rec`, `pl`, `target`, `cam` (st08) and `rec`, `pl` (st1a) and `record`, `player`, `y`, `flags` (st1a `func_8010441C`) are role names; `lock_clear` is the ~2 mask the asm holds in its own register.

## m7-retry9b r1

Two functions became MATCHING (st17 `func_8010A7E4`, st02 `func_80100B6C`). Both already had readable locals and parameters; their
comments were checked against the code. st02 `func_80100B6C`'s comment said it "starts the 0x40/0x80 effect": `func_8002EE90(0x40, 0x80)`
kills the actors of pool mask 0x40 (`include/gamehelpers.h`), so the comment now says that. **Neither is renamed**: the objects
they serve are unknown, so a `Subsys_verb_noun` would be a guess. Their globals keep `D_` for the same reason.

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `st17 0x8010A7E4` | same | func | kept: hit check of an unknown st17 object (takes the first 24-bit hit value of `D_80122AC8` off `f6E`) |
| `st02 0x80100B6C` | same | func | kept: first-frame setup step of an unknown st02 scene handler |

## m7-retry13c r1

st06 `func_801067CC` became MATCHING. Its locals are now `pass` and `spawn_rec`, and its comment states what the asm does and why the
loop is a goto. **It is not renamed**: it is step 0 of an st06 scene handler whose object is unknown, so a `Subsys_verb_noun` would be
a guess. `D_800BC7F0`, `D_80124434`, `D_80124484` and `D_801245B0` keep `D_` for the same reason.

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `st06 0x801067CC` | same | func | kept: step-0 handler of an unknown st06 scene record (spawns two actors, clears flag 0x20 in byte 6) |

## m7-retry12a r1

- st13 `func_80106E8C` (ed43c148e): short comment (stage record set-up, draw constants, one of two fixed spawns by f0C; twins
  st0e `func_8010B21C`, st14 `func_8010335C`). Parameter `rec` and local `spawn_pos` already readable; no function, global or
  field names (the record and the callees are not understood well enough); no `docs/naming.md` rows.

## m7-retry13d r1

- main `func_800131FC` (25d1919a1, MATCHING): a short comment (the body of task 0: it clears its two-byte record, then each frame
  calls the state handler from `D_80080894` and yields). The record type is `TaskStateRec` with fields `state` and `sub`
  (the handlers read and step them, for example `func_8001326C`'s `state`), and the handler type is `TaskStateFn`. The
  function, `D_80098B1C` and `D_80080894` keep their default names: only entry 1 of the table (`func_800133D8`, title) has
  been traced, which is not enough for an honest name for the whole loop. No `docs/naming.md` rows.

## m7-retry14a r1

All eight assigned entries remain unchanged FUNCTIONAL after the ruling/history audit
and fresh linked-resolver measurements (`docs/hard-m7-retry14a.md`). No completed
conversion, new name, source-comment change or naming-table row; no `[sym]` commit.

## m7-retry14b r1

No function finished or promoted: all seven pool entries remain FUNCTIONAL and
their source, existing comments and names are unchanged. Eight fresh scratch
forms and the screened barriers are recorded in `docs/hard-m7-retry14b.md`.
No rename, proposed name, field/global name, or `docs/naming.md` row was added;
there is no new naming pass or `[sym]` commit to perform.

## Historical narrative moved during m7-solsw92

These notes are unchanged from `897f4a11d:docs/naming.md`. Existing name-table rows remain there; only narrative moved to keep the file below 512 KiB.

### Historical naming note 1

`st05:func_801126CC` (FUNCTIONAL with test, m7-card-t9zd; 1,164 B, `text_80111F80.c`) keeps its name (**proposed** `Stg_turn_shoot_substate`, source: behaviour; it turns a vector of the object toward the player and drops a shot; which stage object it belongs to is not known, so the C keeps `func_` until it matches): sub-state 3 of the sub-record at +0x328 (an entry of the sub-state table `D_80131398`), the part that turns toward the player's record (`D_800B51B0`, kept at +0x54) and drops a shot: state 0 starts it, 1 picks the side (the vector index 3 or 5 in `f3A`), 2 and 3 turn the heading (limit 0x20, `func_80031BEC`) and the pitch (limit 0x10, `func_80031CA4`), 3 makes the shot object (`func_80031518`: kind 0x40 or 0x41 by the side, sound 0xE3), 4 counts down and steps `D_80138024` modulo 3. Parameter `obj`, locals `sub`, `yaw`, `pitch`, `kind`, `ang`. Which stage object it is was not read.

### Historical naming note 2

`support:func_801D99CC` (FUNCTIONAL with test, m7-card-t9zd; 680 B, `text.c`) keeps its name (**proposed** `Support_roll_enhance_choice`, source: behaviour and its caller `func_801DAB58`, proposed `Support_roll_enhance_weapon`; the C keeps `func_` until it matches): step 5 of `func_801DAB58`, the choice step of "Enhance Weapon": the pad moves the column (0..4, wrapping) of the chosen weapon, each move prices the part (ten times a halfword of `D_8008D8EC`, through `func_8005C224`) and starts the text of the column; the confirm keys check the Zenny with `func_8004327C` (argument the negated price) and start the entry 0x85 (too few) or 0x86 (enough, the price kept in `D_801DC2A0`). Locals `moved`, `pad`, `price`, `entry`, `col`, `position`. `func_8005C224`, `func_8004327C` and `func_80036470` (clears the byte +7 of an 8-byte block) have shared declarations in `gamehelpers.h`.

### Historical naming note 3

`main:Moji_sub_00_frame_unfold` and `main:Moji_sub_08_frame_unfold` (were `func_8005A874` and `func_8005B98C`; MATCHING, m7-lane6big16; 772 B each, `game_800485E4.c`) **renamed** with `tools/rename.py` (m7-lane6big16): the draw handlers `D_8008AAC0[0]` (0x8008AAC0) and `D_8008AAC0[8]` (0x8008AAE0) of the same table as `Moji_sub_01_frame_anim`, indexed by the sub-opcode `slot->endIdx`; the two are the same asm, so the same C. Behaviour: the open/close animation of a window frame as a strip: phase `b7D` 0 saves flag 0x08000000 in `saved80`, sets the step `step85` to 8 and the corners `quad[0..7]` to a zero-height strip with a margin read from the third byte of the command (`w6C`); phase 1 unfolds the strip vertically by the step until it reaches the full height, then restores the saved flag and sets the final corners; phase 2 folds it again and clears the visible flags when the edges cross. Parameter `m`, local `margin`. `MojiSlot` fields named in the same pass: `saved80`, `step85`.

### Historical naming note 4

Six functions converted by m7-userpath57, each with a header comment and readable locals in its own `[sym]` commit: `st00 0x801164A8` (the tipping-over state of a breakable stage object; locals `mat`, `w`, `sc`, `elapsed`, `cosTilt`, `fx`), `0x80116658` (its wait state), `0x8011668C` (the state that spawns one effect behind the object), `0x801073F0` (the check of `func_80106B10`'s state 2: asks `func_80030418` whether the player is blocked toward the record), `main 0x8005C150` (starts a stage text message: parameters `kind`, `mode`, `arg`, `slot`) and `st00 0x80115DF4` (a countdown state; the halfword at +0x20 follows the counter). **None is renamed**: the record kinds behind them are not identified by the code (the names would be guesses; `func_80106B10` is "an interactive stage object" only). The five userpath56 review fixes changed no names.

### Historical naming note 5

m7-swfix7 (swfix lane): the functions converted this round got comments and readable locals and parameters ("The naming pass" above): st05 `func_801052D8` (the title controller's step handler; `c`, `pl`, `cb`), st1a `func_8010CBD4` (a state handler of a stage object; `pl`, `flags`, `dest`, `delay`, `mode`) and the ground-height follower `func_8010758C` (st1b) with its seven copies in st0c `func_80108B10`, st08 `func_80107EC8`, st10 `func_80108834`, st12 `func_80105560`, st03 `func_8010E820`, st06 `func_80115E04` and st0a `func_8010BB90` (`ground`, `g`, `y`, `jit`, `lim`; the comment names the table of jitters). **None is renamed**: the first two are a step handler and a state handler of objects whose identity is not read from the code, and the follower's role (an actor that keeps near the ground height with a random wobble) is a reading of the arithmetic, not an attested name. The record fields keep their offset names.

### Historical naming note 6

m7-swfix8 (swfix lane, main's easiest functions): the functions converted this round got comments and readable locals and parameters ("The naming pass" above): `main func_8001F20C` (`records`, `stop_word`), the actor action steps `func_8003F498` / `func_8003F4E8` / `func_8003F538` / `func_8003F588` (`rec`), `func_80040B34` (`rec`), `func_80044998` (`rec`, `owner`, `block`, `word`) and the five state handlers of `game_envelope.c` (`func_8006890C`, `func_80068A24`, `func_80068998`, `func_80068AB0`, `func_80068B3C`; `rec`, `sub`, `first`, `f` the flag byte read as an `s32`). **None is renamed**: the four action steps and `func_80040B34` belong to actor actions whose names are not read (the animation numbers 0x33..0x36 and the mode bytes are the only evidence), the five handlers put the sub-records at +0x24/+0x28/+0x2C of a record in states whose meaning is unknown (the flag bits 0 and 1 and the states 1, 6 and 8 are readings, not attested), and `func_8001F20C` starts a scene script whose record format is only partly read. Fields keep their offset names. The artificial forms carry their codegen comments (`func_8006890C`: the `s32 f` flag read and the separate `first` pointer; `func_80068998`, `func_80068AB0`: the sub-record at +0x24 reached without a variable).

### Historical naming note 7

Six st05 functions converted by m7-card-t9zt got a header comment and readable locals ("The naming pass" above), `func_8011C5D8`'s and the five others' in their own `[sym]` commits. `func_80102BDC` (the intro scene's phase handler): parameter `scene`, local `actor` (the object at f24). `func_8010301C` (the scene's script step, FUNCTIONAL): parameter `scene`. `func_8012CC84`, `func_8012CEB8`, `func_8012CFDC` (steps of the spark and trail effect records of the pool dispatcher `func_800172F4`): parameter `rec` (a `StgRec`: the tables `D_80137AB0` / `D_80137AC0` call the steps as `StgFn`, `tablecheck`), seen as an effect record through the file-local macro `FX` (a local `StgFx *` costs 12 bytes), local `child` (the record a step spawns), `age` / `life` (the counters at f09 / f0E). The names of the functions stay: "spark" and "trail" are guesses from the colour words and the lifetimes (no source attests them).

### Historical naming note 8

Six functions converted by m7-userpath58 (the names below are proposals for the ones left as `func_`; `func_80056610` is renamed in `c7dde896`): `st00 0x80105DEC` (the hit reaction of an actor slot whose group sits at +0x348, the twin of `func_801041B0`; locals named for the damage, the step counter and the bearing), `main 0x80061224` (the bubble sort of the 32 list bytes at player record +0x454 by the key byte +7 of the 8-byte rows at 0x8008FE60; proposed `Pl_list_sort_by_key`, its three siblings `func_80060F84`, `func_80061064`, `func_80061144` sort by the bytes +4, +5, +6), `0x80059728` (a two-way answer `MojiCmdFn`: slot 0x8008ACA4, opcode (0x8008ACA4 - 0x8008A91C) / 4 = 0xE2, the DC slot being 0x8008AC8C; proposed `Moji_cmd_E2_two_way_answer`), `0x800566CC` (a `MojiDrawFn` of opcode 0xE5, slot 0x8008AE58 minus 0x8008AAC4 over 4; proposed `Moji_draw_E5_list_text_request`, FUNCTIONAL), `0x800598C8` (the two-way answer with a list swap, opcode 0xE4, slot 0x8008ACAC; proposed `Moji_cmd_E4_two_way_swap_answer`, FUNCTIONAL, so left under its address until a rename also moves its test) and `0x80056610` (`Moji_draw_E3_scenario_text_request`, opcode 0xE3, slot 0x8008AE50). `func_80061320` takes no argument (the asm overwrites `a0` at once). Sources: the handler tables `0x8008AAC4` (draw) and `0x8008A91C` (command), the C of the neighbours already named (`Moji_cmd_DC_list_choice_answer`, `Moji_draw_DE_list_text_request`, `Moji_draw_E0_call_by_list_answer`).

### Historical naming note 9

Six functions converted by m7-userpath59 (nothing is renamed; the names are proposals): `main 0x80061320` (adds the four stat bytes of the rows at 0x8008FE64.. for the picked entries of the 2 or, with scene event 0x526, 3 players and clamps the four sums at player record +0x4FC..+0x4FF to 7; proposed `Pl_stat_total_update`; locals `pl`, `count`, `entry`, `ofs`), `0x8005A634` (the answer command with a list swap, the sibling of `Moji_cmd_E4_two_way_swap_answer`; opcode not identified; FUNCTIONAL, so left under its address until a rename also moves its test), `0x80060F84`, `0x80061064`, `0x80061144` (the three siblings of `func_80061224`, `Pl_list_sort_by_key`: the same sort of the 32 list bytes at +0x454 by the row byte +4, +5, +6; proposed `Pl_list_sort_by_key4/5/6`) and `st00 0x80115BD8` (a countdown step of an st00 actor: byte +0x0B from 8 to 0, then the step byte +0x08 + 1, `func_800398E0(0x1E)` and sound 0x118 at +0x38; the halfword +0x20 follows the count; the actor is not identified, so the name stays). Sources: the C of the neighbours already named and the callers' tables (`func_80059728`, the EA handler `func_80054E54`).

### Historical naming note 10

Twelve main functions converted by m7-swfix9 got their comments and readable locals and parameters ("The naming pass" above); **none is renamed**, because the code shows what each does to which words but not what the records and flags are for:
the six ground-class halfword setters `func_8001FB54`, `func_8001FB8C`, `func_8001FCA4`, `func_8001FD3C`, `func_8001FD90`, `func_8001FDE4` (`game_8001F23C.c`: a switch on the Game_work byte at +0x52, the entry point index, storing sprite/tile numbers in halfwords at 0x80098212.. whose users are not read),
`func_80033500` (clears a 25-entry colour table and sets flag 0x40 of an actor record; its only known caller is st1a `func_8011C620`, asm), `func_80012424` (toggles the debug flag `D_80097864` on a pad combination), `func_8001319C` (clears fields of the running thread slot),
`func_800424D4` and `func_80042528` (fill a command header and copy a position or an 8-byte entry from an actor record) and `func_800482A8` (a handler step testing three button masks). The one-line behaviour is in each comment.

### Historical naming note 11

Six functions converted by m7-userpath60 (nothing is renamed; the names are proposals): `st00 0x80115C4C` (a waiting step of an actor: scene flag 0x61F sets countdown 0x40, advances the step, sets flag 0x60A and plays sound 0x119; propose `Stg_wait_flag_step` once the actor is identified), `st00 0x80115E48` (the empty step: `Stg_step_none`), `st00 0x801053B8` (the five-phase approach-and-turn handler of a +0x348 actor slot: `Stg_slot_approach_state`), `st00 0x80105D10` (reaction pick by the nibble of +0x34A: `Stg_slot_react_pick`, the twin of `func_80103FAC`), `st00 0x801050E8` (the chasing state of a +0x348 actor slot: `Stg_slot_chase_state`, the twin of `func_80104E64`), `main 0x80047148` (first-row twin of `func_80047228`: `Anim_set_first_row`). The locals are `s` (the group), `pl` (the player record), `sub`, `hit`, `h`, `d`, `y`, `step`, `sum`, `i`, `r`, `entry_off`, `rows`, `tab`. No sources attest these; they stay `func_` names until the actors they drive are identified.

### Historical naming note 12

Twelve main functions converted by m7-swfix10 got their comments and readable locals and parameters ("The naming pass" above); **none is renamed**, because the code shows what each does to which words but not what the records and flags are for:
`func_80012F24` (frees a thread slot and closes its thread: `ThreadSlot.state`/`handle`; the callers are not read), `func_8001E390` (sets one scene flag of 0x2E0..0x2EB and clears the rest), `func_8001E3F0` (steps the fade level `D_800C1B70` by `D_800891B4[which]`, clamped 0..0xFF, then `func_800179FC`),
`func_8001DFEC` (spawns one 0x14-byte record of a list and copies its table slot), `func_8006849C` and `func_80068CE0` (state handlers of the `StateRec` family; `word0C` and `wordA4` are new prefix fields whose meaning is unknown),
`func_80019AA4`, `func_80019A70`, `func_80019AE0`, `func_8001FC50` (a halfword set from a scene flag), `func_80036A88` (far colour and fog start, kept for `func_80036B00`; the parameters are `r`, `g`, `b`, `near`) and `func_80044A00` (a stage effect record's second step).

### Historical naming note 13

Twelve main functions converted by m7-swfix11 got their comments and readable locals and parameters ("The naming pass" above); **none is renamed**, because the code shows what each does to which words but not what the records are for:
`func_800629F0` (copies the first pad record's edge and state halfwords to `D_800C4C14`/`D_800C4C16`, then calls the handler `D_8008DBD4[D_800C4C18]` on the block `D_800C4C10`; the block and the mode byte are not read elsewhere),
`func_80062C6C` and `func_80062A50` (set up / clear the same `ChannelBlock`, the type named for its five 8-byte channels; both run the five handlers of `D_8008DBE0`, `func_80062A50` also starts the texts `D_8008CACC`/`D_8008CAD0` in message slots 0 and 1),
`func_80068290` and `func_80068BE4` (state handlers of the `StateRec` family: sub-record states 0xB / 0 and 9 / 0xA with flag bit 1; `StateSub.w20` is a new prefix field whose meaning is unknown),
`func_80047CD8` (steps a record through the 8-byte rows of `D_8008A6C8`, the sibling of `func_80047C84`; the rows' meaning is unknown), `func_800130D0` (the development PC-link loader for the running thread's slot; `ThreadSlot.entry` +0x14 and `.image` +0x1C are new fields, named for their use there),
`func_800459C0` (state 6 of the effect-record dispatcher `func_8004569C`, the twin of `func_8004678C`), `func_80045AB4` (the body of `func_80046890`), `func_80045BC8` (pick-up box test against the player and a second target `D_800B57B8..BC`),
`func_8001F8DC` (sets `D_800981D0`/`D_800981D2` by the stage number; what they select is not known) and `func_80042A40` (the phase step of a player-record action, the shorter sibling of `func_80042770`).

### Historical naming note 14

Six overlay functions converted by m7-sweep63 got their comments and readable locals ("The naming pass" above): `st0f 0x801000CC`, `st1c 0x8010008C`, `st02 0x801000B0`, `st14 0x80100250`, `st1e 0x8010011C`, `st12 0x8010023C`. **None is renamed**: each is the draw set-up of the title controller's entry `D_800C1B61` (the siblings of the FUNCTIONAL `st01 0x80100098`, `st07 0x801000B0`, `st03 0x80100524`, `st05 0x801008F4`), and the code shows what it writes to the scratchpad (0x40..0x4C, 0x50) but not which screen of the title or stage it belongs to. Locals: `entry` (the entry byte), `off` (8 * entry, the byte offset in the rectangle table; reused for the entry's word, the form that matches), `x`, `y`, `w`, `h` (the rectangle), `extra` (the pointer to the table word stored at 0x50, a matching form), `entry2` (the entry byte read again after `func_8002EA50`), `rect` (st1e: the pointer to the entry's x byte made before the call). The table at `0x80164004` is `STAGE_RECT_TABLE` in `include/memmap.h` with the `STAGE_RECT_X/Y/W/H/WORD` views in `include/ovl/stgrect.h` (name tentative).

### Historical naming note 15

Six functions converted by m7-sweep64 got their comments and readable locals ("The naming pass" above); **none is renamed**. `main:func_8001997C` (the stage hook next to `func_800199A4`: what 0x29 and 0x108 stand for is unknown); `main:func_8001DF10(list)` (the spawn-list loop of which `func_8001DFEC` is one step: `list` the spawn list, `rec` the record, `slot`, `word` the actor address; name kept: the overlays call it with their spawn lists, what the lists are called is not known); `st12:func_801003C8` and `st0f:func_80100E3C` (`arg0` the controller record, `obj` the spawned object, `flags` the byte of `D_800B526D`, Player_work + 0xBD) have no honest name before the title controller's entry table is read; `st15:func_8010009C` and `st16:func_8010010C` are the draw set-up of the title entry, as in sweep63 (`off`, `x y w h`, `entry`, `extra`). Sources: `docs/hard-m7-sweep64.md`.

### Historical naming note 16

Twelve overlay functions converted by m7-swfix13 have their comments and readable parameters and locals ("The naming pass" above); **none is renamed**, because the code shows the tests and stores but not which stage object or effect each belongs to:
st06 `func_80102288` (`which`, the twin of st04 `func_8010207C` / st09 `func_80100D14`), st02 `func_80103704` (`h`, a stage record's set-up), st05 `func_80105E2C` (`slot`, the twin of `func_80105F2C`), st04 `func_80107850` (`rec`: the selected-object reaction), st03 `func_8010E4D8` / `func_8010E950` and st05 `func_80116578` (`h`: per-frame wrappers of one-entry object tables), st02 `func_8010554C` (`fx`: an effect that follows its parent's position), st03 `func_8010C6A8` (`rec`: an init step), st00 `func_801159F8` (`rec`, `entry`, the `StgBoxEnt` view `box`: whether the record's point lies in the entry's box), st00 `func_80115D38` (`rec`: the player-in-box state step that sets scene flag 0x607) and st03 `func_8010A4EC` (`rec`, `dist`, `range`: whether the record, moved by the vector func_80030058 makes from `dist` and its angle, lies within `range` of the player). No global or field got a name: the tables (`D_80117178`, `D_80117198`, `D_801317DC`, `D_8011CAB8`, `D_801170F8`) are shared with handlers this task did not read.

### Historical naming note 17

Eleven overlay functions converted from FUNCTIONAL by m7-swfix14 keep their comments (written when they became FUNCTIONAL, the codegen notes updated at the conversion) and have readable parameters and locals ("The naming pass" above); **none is renamed**, because the code shows the tests and stores but not which stage object, effect or screen each belongs to:
st00 `func_80115B64` (`obj`, `words`: a state step that waits for scene flag 0x607), st07 `func_80102B28` (`obj`: an object's set-up, then its per-frame position copies), st01 `func_80100A70` (`obj` (not read), `row`, `depth`, `color`, `prim_ptr`, `cur_db`, `p`, `db`: one textured quad linked into the display buffer), st00 `func_801171CC` (`step`: an effect record's motion), st05 `func_80116A2C` and `func_8010FE4C` (`obj`, `sub`, `pos`: two stage-object inits, rows above), st00 `func_80117368` (`e`: the effect spawner, kept short as in its neighbours), st07 `func_801000B0` (`off`: the rectangle table offset, then the entry's word; `extra`), st00 `func_8010A844` (`obj`, `grp`, `life`, `height`, `tbl`, `kind`), st05 `func_80118FF8` (`o`, `s`, `e`: the object, its sub-block and its start entry, as its comment names them) and `func_8011E92C` (`obj`, `q`, `prev`, `cur`, `val`). No global or field got a name: the tables they read (`D_8009884C`, `D_80131910`, `D_80131B10`, `D_80105658`, `D_80105760`) have other users this task did not read.

### Historical naming note 18

T9zy (m7-card-t9zy, r3 review P3): `main:Moji_cmd_A5_aim_camera` (was `func_80055868`; MATCHING, 528 B, a Moji script command: aim the camera at the script's target) has a header comment and the names `slot` (the `MojiSlot`), `look` (the target vector, with the script's height added; four words, the fourth `PS1_RESIDUE`), `from` (the target's position as an `SVECTOR`, for the bearing to the player), `distance` / `yaw` (the distance and goal-turn arguments handed to the camera start; were `a` / `b`), `request` (the pointer local that keeps `D_800987B0` in a saved register; the byte at `request[1]` is the script's request argument; was `q`) and `pl` (the player); `distance = (yaw = ...)` is kept because it steers the register choice (permuter score 0). The opcode is 0xA5: it is the 33rd entry from 0x8008AB2C (the command table's first entry, `Moji_cmd_84_wait_stop`, is opcode 0x84), between `func_800557B8` (0xA4) and `Moji_cmd_A6_stage_jump` (0xA6).

### Historical naming note 19

Six functions converted by m7-sweep65 got their comments and readable locals ("The naming pass" above); **none is renamed**. `st16:func_80102DBC` (starts the animation script of the object: its entry and its first entry are read twice, as the original does; the neighbours `func_801030B4`/`func_80102E58` step it) and `st1c:func_80102E3C` (the object initialisation in the `StgMove` view) have header comments. `st0d:func_801001EC`, `st17:func_8010059C`, `st18:func_80100074` and `st1d:func_801002F8` are the title entry's draw set-up of sweep63/64, with the comment of `st15:func_8010009C`; they stay `func_` names like their siblings (the family's role is understood, but the controller functions around them are not yet named, and one name for six copies needs the swarm's agreement on the title controller's names).

### Historical naming note 20

The five functions converted by m7-sweep66 (`st1d:func_8011276C`, `st13:func_80100350`, `st0b:func_801003E4`, `st0e:func_80100174`, `st19:func_801005CC`) and the twin of the first, `st16:func_80102DBC` (sweep65), got their readable parameters and locals ("The naming pass" above; types, statement order and the matching-form comments unchanged, `make check` identical). **None is renamed**, for two reasons that rest on the code, not on the swarm:
- The four title draw set-ups are one family with `st0d:func_801001EC`, `st17:func_8010059C`, `st18:func_80100074`, `st1d:func_801002F8`, `st15:func_8010009C` and the copies in the other overlays that use `STAGE_CLEAR_FIRST` (21 overlays in all); each copies one entry of the rectangle table to the scratchpad, picks its spawn list and record and calls the controller's next step. They differ in the entry-specific side effects (`D_800B55FE`, `D_800C1B88..8A`, the player byte f44E, flag 0x31D, the sound request 0x642), so one name for the set would claim more than is read. The name for the entry's role, "the title entry D_800C1B61 selects", is the same in all of their comments, but what screen of the title the entry stands for (and so what the set-up prepares) is not read; the functions the set-up ends in (`func_80100570`, `func_801004D8`, `func_8010030C`, `func_80100780`) are the controller's next step and stay `func_` too. The set of copies is renamed together or not at all ("A family's copies ... share one name"), and most copies are not touched by this task.
- The animation start (`st1d`, `st16` and the other eight MATCHING copies) is one family of 17 copies in 16 overlays (`StgAnim` users, with the overlay's per-tick step next to each: `func_80112A64` in st1d, `func_801030B4` in st16). The behaviour is understood ("starts the animation script of the object"), so the family is named `Stg_anim_start` in the r4 follow-up (row above): all ten MATCHING copies in one `[sym]` commit, the six `INCLUDE_ASM` copies keep `func_` until they are C. The per-tick steps are not named in that commit (they are a separate family).

### Historical naming note 21

`st03:func_8010D400`, `st0c:func_80100C18`, `st0c:func_80105620` and main's `func_80039FAC` / `func_80039E18` have a header comment each and role names for their parameters and locals. The t9zz review (P3) asked for the names to be applied: st0c's `func_80105620` is st05's `Stg_player_in_front_box` (the same C, T9zv: the same routine in the two overlays), and `func_80039FAC` / `func_80039E18` are a pair (hold the scene bytes and start the camera move; restore them and start the camera on the player), named after what they do, not after what the held scene state is for. The three renames went through `tools/rename.py`, each in its own `[sym]` commit with the newly exposed formlint findings of the renamed callers resolved. `st03:func_8010D400` is FUNCTIONAL: its parameter is `rec`, the human comment sits above its conditional, and the name is a proposal until it matches.

### Historical naming note 22

Seven functions of `src/main/game_80031618.c` were made MATCHING by m7-g0unit1 (the unit compiled at `-G0`, D1 amendment 2026-10-26) and got their comments and readable parameters and locals ("The naming pass" above): `func_80031824`, `func_8003187C`, `func_800318D8`, `func_80031930`, `func_800319F4`, `func_80031A4C` (parameter `rec`, the record handed back to its pool; `bits` in the last two) and `func_800317AC` (parameter `no`, the slot number; `rec`). **None is renamed**: all seven are slot operations of the actor pools (a pending-bit word plus an in-use word per pool, `Actor_pools_each` and `Pool_free_below_entry_area` walk the same pools), but what each pool holds (companions, effects, debris, ...) is not shown by these functions, and the 20-odd callers in the overlays would only get a guessed name. MATCH kept, `make check` identical.

## m7-solsw92 r1

Naming pass for the eight assigned shell files, based at `897f4a11d`. No gameplay expressions, layouts or declarations in shared headers change. External-family and FUNCTIONAL names remain proposals. Uncertain shared fields and model-command data retain offset/address names.

- shl_02: five functions inspected; existing aimed-shot initializer and collision-helper names retained. Three function-name proposals; local record name clarified and comments shortened. Named the local state table.

- shl_06: comments and local names checked throughout; certain local operations and tables named. FUNCTIONAL and external-family names remain proposals; unused hooks keep address names. The paired trail helper is recorded in its separate family commit.

- shl_03: comments and local names checked throughout; certain local operations and tables named. FUNCTIONAL and external-family names remain proposals; unused hooks keep address names. The paired trail helper is recorded in its separate family commit.

- shl_04: comments and local names checked throughout; certain local operations and tables named. FUNCTIONAL and external-family names remain proposals; unused hooks keep address names. The paired trail helper is recorded in its separate family commit.

- shl_07: comments and local names checked throughout; certain local operations and tables named. FUNCTIONAL and external-family names remain proposals; unused hooks keep address names. The paired trail helper is recorded in its separate family commit.

- shl_08: comments and local names checked throughout; certain local operations and tables named. FUNCTIONAL and external-family names remain proposals; unused hooks keep address names. The paired trail helper is recorded in its separate family commit.

- shl_05 comments/locals, part 1: clarified record and temporary roles; shortened the human summaries. Types, operators, constants and shared declarations are unchanged.

- shl_05 comments/locals, part 2: clarified record and temporary roles; shortened the human summaries. Types, operators, constants and shared declarations are unchanged.

- shl_09 comments/locals, part 1: clarified record and temporary roles; shortened the human summaries. Types, operators, constants and shared declarations are unchanged.

- shl_09 comments/locals, part 2: clarified record and temporary roles; shortened the human summaries. Types, operators, constants and shared declarations are unchanged.

- shl_05: comments and local names checked throughout; certain local operations and tables named. FUNCTIONAL and external-family names remain proposals; unused hooks keep address names. The paired trail helper is recorded in its separate family commit.

- shl_09: comments and local names checked throughout; certain local operations and tables named. FUNCTIONAL and external-family names remain proposals; unused hooks keep address names. The paired trail helper is recorded in its separate family commit.

- shl_09: comments and local names checked throughout; certain local operations and tables named. FUNCTIONAL and external-family names remain proposals; unused hooks keep address names. The paired trail helper is recorded in its separate family commit.

- Two names are deferred after source-form review: shl_07 `func_800D8840` cites only another overlay for unused sp+0x10..0x27; shl_09 `func_800D8884` writes a word through the two-byte `fBC` field (extentlint). Their original symbols, body expressions and tiers are preserved; the proposed names await source-form fixes.

- Paired trail helper: shl_03 `func_800D8CF4` and shl_06 `func_800D8CC0` share `Shl_spawn_trail_effect`; the PC wrapper and shl_03 double list moved with the name.

- shl_02 final naming scope: retained original locals/parameters at sites whose lint cleanup needs a body edit, per the orchestrator instruction. Other names and comments remain. Added figures only for NEEDED comments where required. No type, expression or layout changes.

- shl_03 final naming scope: retained original locals/parameters at sites whose lint cleanup needs a body edit, per the orchestrator instruction. Other names and comments remain. Added figures only for NEEDED comments where required. No type, expression or layout changes.

- shl_04 final naming scope: retained original locals/parameters at sites whose lint cleanup needs a body edit, per the orchestrator instruction. Other names and comments remain. Added figures only for NEEDED comments where required. No type, expression or layout changes.

- shl_07 final naming scope: retained original locals/parameters at sites whose lint cleanup needs a body edit, per the orchestrator instruction. Other names and comments remain. Added figures only for NEEDED comments where required. No type, expression or layout changes.

- shl_08 final naming scope: retained original locals/parameters at sites whose lint cleanup needs a body edit, per the orchestrator instruction. Other names and comments remain. Added figures only for NEEDED comments where required. No type, expression or layout changes.

- shl_09 final naming scope: retained original locals/parameters at sites whose lint cleanup needs a body edit, per the orchestrator instruction. Other names and comments remain. Added figures only for NEEDED comments where required. No type, expression or layout changes.

The orchestrator explicitly prohibited both the enclosing-record word-cast patch and form cleanups. Saved, unapplied: `.team/m7-solsw92-extent-body-fix.patch` and `.team/m7-solsw92-formlint-body-fixes.patch`. Seven functions had 22 local/parameter mappings restored; the dispatcher and initializer already had original local names. The subsequent Astra review required the selecting function, data and callee renames to be reverted as well; the rollback below completes that closure.

### F01 dispatch family

All members from `tools/families.py` after `make expected` (including the pool members):

`main:func_800433C0`, `main:func_80043F34`, `main:func_8004495C`, `main:func_80044AB0`, `main:func_80044C58`, `main:func_80045074`, `main:func_80045238`, `main:func_8004569C`, `main:func_80047318`, `main:func_80047D9C`, `main:func_80048354`, `st00:func_801116DC`, `st00:func_80114424`, `st00:func_80115A4C`, `st00:func_80115E70`, `st00:func_80116B7C`, `st00:func_80118AE0`, `st00:func_80118FB8`, `st00:func_80119398`, `st00:func_80119800`, `st01:func_801008C0`, `st02:func_80104264`, `st02:func_80105D20`, `st03:func_80107B84`, `st03:func_8010A594`, `st03:func_8010B930`, `st03:func_8010C66C`, `st03:func_8010D0F4`, `st03:func_8010D968`, `st03:func_8010FB38`, `st03:func_80112C94`, `st03:func_801132BC`, `st03:func_801133B4`, `st03:func_80113D7C`, `st03:func_801140BC`, `st04:func_8010215C`, `st04:func_80104B6C`, `st04:func_80105474`, `st04:func_801089B8`, `st04:func_80108FE0`, `st04:func_80109FA0`, `st04:func_8010A248`, `st05:func_8010BBC0`, `st05:func_8010D400`, `st05:func_8010FE10`, `st05:func_801169F0`, `st05:func_80117344`, `st05:func_80120A68`, `st05:func_801253B0`, `st05:func_80125600`, `st05:func_80127154`, `st05:func_801272B0`, `st05:func_801278D8`, `st05:func_801279D0`, `st05:func_80128AD0`, `st05:func_80129A90`, `st05:func_8012B078`, `st05:func_8012D4DC`, `st06:func_80109348`, `st06:func_8010BDEC`, `st06:func_8010BE28`, `st06:func_8010DA68`, `st06:func_8010DAA4`, `st06:func_8010E0E0`, `st06:func_80111EA8`, `st06:func_80112C24`, `st06:func_80112C60`, `st06:func_8011370C`, `st06:func_80113748`, `st06:func_8011494C`, `st06:func_80118CE4`, `st06:func_80118EB0`, `st06:func_801194D8`, `st06:func_80119EC0`, `st06:func_8011AD50`, `st06:func_8011AFD0`, `st06:func_8011B5B4`, `st06:func_8011C1AC`, `st06:func_8011F2B0`, `st06:func_801208B0`, `st07:func_80102AB0`, `st07:func_80102D48`, `st07:func_801030FC`, `st07:func_80103810`, `st07:func_801043B4`, `st07:func_80104EF4`, `st08:func_80102B94`, `st08:func_80109710`, `st08:func_8010CB78`, `st08:func_8010E028`, `st08:func_8010EFE8`, `st08:func_80110BA0`, `st08:func_80111608`, `st08:func_801119F0`, `st08:func_80111D24`, `st09:func_8010D584`, `st09:func_80113A00`, `st09:func_80115D78`, `st09:func_80116BD8`, `st09:func_801170B0`, `st09:func_8011720C`, `st09:func_80117488`, `st09:func_80117878`, `st0a:func_80104A18`, `st0a:func_8011025C`, `st0a:func_801127C0`, `st0a:func_80113A68`, `st0a:func_80113D54`, `st0b:func_801072A0`, `st0b:func_8010CC58`, `st0b:func_8010E8A0`, `st0b:func_8010FA3C`, `st0b:func_801116E0`, `st0b:func_801134F0`, `st0b:func_80114324`, `st0b:func_801147FC`, `st0b:func_801154F4`, `st0b:func_801159EC`, `st0b:func_80115E60`, `st0b:func_80116134`, `st0b:func_80116304`, `st0b:func_801166EC`, `st0b:func_80117ED0`, `st0c:func_80102CB8`, `st0c:func_8010B028`, `st0d:func_801053CC`, `st0d:func_80109BB0`, `st0d:func_80109BEC`, `st0d:func_80109FD4`, `st0d:func_8010B010`, `st0d:func_8010B508`, `st0d:func_8010B97C`, `st0e:func_80104DBC`, `st0e:func_80105FF4`, `st0e:func_80107C58`, `st0e:func_801085D4`, `st0e:func_80109058`, `st0e:func_80109AE8`, `st0e:func_80109DB0`, `st0e:func_8010AC74`, `st0e:func_8010B164`, `st0e:func_8010BCA0`, `st0e:func_8010BF78`, `st0e:func_8010DE08`, `st0e:func_8010E3CC`, `st0e:func_8010E7BC`, `st0f:func_80100F74`, `st10:func_80102338`, `st10:func_80104D48`, `st10:func_80109A6C`, `st10:func_8010B760`, `st10:func_8010CC10`, `st10:func_8010EB28`, `st11:func_801015F4`, `st11:func_80107EBC`, `st11:func_80108394`, `st11:func_80109050`, `st12:func_801012B8`, `st12:func_80101B08`, `st13:func_80100B70`, `st13:func_80101D3C`, `st13:func_80102E04`, `st13:func_801037B8`, `st13:func_80104618`, `st13:func_80104B2C`, `st13:func_80104F54`, `st13:func_80105A20`, `st13:func_801068E4`, `st13:func_80106DD4`, `st13:func_80107DA0`, `st13:func_80108F14`, `st13:func_80113C58`, `st13:func_80114620`, `st13:func_80114960`, `st13:func_80114B8C`, `st14:func_80101198`, `st14:func_80101C28`, `st14:func_80101EF0`, `st14:func_80102DB4`, `st14:func_801032A4`, `st14:func_80104EDC`, `st14:func_801053B4`, `st14:func_8010585C`, `st14:func_8010B6D8`, `st14:func_8010E9DC`, `st14:func_80110934`, `st14:func_80111FB8`, `st14:func_80112428`, `st14:func_80112810`, `st14:func_80112C00`, `st15:func_80102080`, `st16:func_80102D80`, `st17:func_8010534C`, `st17:func_8010A4F4`, `st17:func_8010FAE0`, `st17:func_80110C7C`, `st17:func_80113858`, `st17:func_80113BE0`, `st17:func_80114374`, `st17:func_80114D94`, `st19:func_80100E74`, `st19:func_801076E8`, `st19:func_80108F20`, `st19:func_8010A0BC`, `st19:func_8010C268`, `st19:func_8010D718`, `st19:func_8010E7B8`, `st19:func_8010F5EC`, `st19:func_8010FB00`, `st19:func_8010FE88`, `st1a:func_80109540`, `st1a:func_8010D7AC`, `st1a:func_80116744`, `st1a:func_8011FA80`, `st1a:func_8011FCA4`, `st1a:func_80120FEC`, `st1a:func_8012192C`, `st1a:func_8012222C`, `st1a:func_80124024`, `st1a:func_801284A4`, `st1a:func_801289B8`, `st1a:func_80128DE0`, `st1a:func_801293E0`, `st1a:func_801295C0`, `st1a:func_80129810`, `st1a:func_80129A24`, `st1a:func_80129D28`, `st1a:func_8012A0DC`, `st1a:func_8012A6F4`, `st1a:func_8012B4FC`, `st1a:func_8012B8E4`, `st1b:func_801024E4`, `st1b:func_8010B278`, `st1b:func_8010BE80`, `st1b:func_8010C1C0`, `st1c:func_801003E8`, `st1d:func_8010FEBC`, `st1d:func_80110870`, `st1d:func_80112258`, `st1d:func_80112730`, `st1d:func_80112B18`, `st1e:func_80102F68`, `st1e:func_80103378`, `shl_04:func_800D8804`, `shl_07:func_800D8804`, `shl_09:func_800D8848`, `shl_09:func_800D8A5C`, `shl_09:func_800D8E2C`, `shl_0c:func_800D8804`, `shl_0d:func_800D8804`.

### F02 dispatch family

All members from `tools/families.py` after `make expected` (including the pool members):

`main:func_800437A8`, `st05:func_80126940`, `st06:func_8011448C`, `st0a:func_80113174`, `st0c:func_8010A590`, `st10:func_8010AF4C`, `st11:func_801076A8`, `st17:func_80112874`, `st1a:func_801277C4`, `shl_02:func_800D8804`, `shl_03:func_800D8804`, `shl_06:func_800D8804`, `shl_08:func_800D8804`, `shl_0a:func_800D8804`, `shl_0b:func_800D8804`.

This is an opcode family, with relocation targets masked. The `Stg_dispatch_and_queue_contact` proposal applies to the copies whose follow-up call is `func_80051BAC`. The st06 and st1a members call different helpers; the orchestrator must compare behavior before assigning a shared name.

- Orchestrator comment review, shl_02-review-comments: restored the original comments beside the new summaries; updated only explicit renamed identifiers. Comment and C member tokens were audited separately; ordinary English was preserved.

- Orchestrator comment review, shl_03-review-comments: restored the original comments beside the new summaries; updated only explicit renamed identifiers. Comment and C member tokens were audited separately; ordinary English was preserved.

- Orchestrator comment review, shl_04-review-comments: restored the original comments beside the new summaries; updated only explicit renamed identifiers. Comment and C member tokens were audited separately; ordinary English was preserved.

- Orchestrator comment review, shl_05-review-comments-0: restored the original comments beside the new summaries; updated only explicit renamed identifiers. Comment and C member tokens were audited separately; ordinary English was preserved.

- Orchestrator comment review, shl_05-review-comments-6: restored the original comments beside the new summaries; updated only explicit renamed identifiers. Comment and C member tokens were audited separately; ordinary English was preserved.

- Orchestrator comment review, shl_06-review-comments: restored the original comments beside the new summaries; updated only explicit renamed identifiers. Comment and C member tokens were audited separately; ordinary English was preserved.

- Orchestrator comment review, shl_07-review-comments: restored the original comments beside the new summaries; updated only explicit renamed identifiers. Comment and C member tokens were audited separately; ordinary English was preserved.

- Orchestrator comment review, shl_08-review-comments: restored the original comments beside the new summaries; updated only explicit renamed identifiers. Comment and C member tokens were audited separately; ordinary English was preserved.

- Orchestrator comment review, shl_09-review-comments-0: restored the original comments beside the new summaries; updated only explicit renamed identifiers. Comment and C member tokens were audited separately; ordinary English was preserved.

- Orchestrator comment review, shl_09-review-comments-9: restored the original comments beside the new summaries; updated only explicit renamed identifiers. Comment and C member tokens were audited separately; ordinary English was preserved.

### Orchestrator review audit

All 345 original pool comments are retained beside the new summaries, with only explicit identifier references updated. Original C member tokens and member references in the retained comments are unchanged. Three mechanically renamed comment derivatives were corrected without replacing English prose; short ambiguous original local references have an adjacent spelling note where needed. The 86 new names-table Source cells are complete sentences and escape literal pipes. No function, global, local, type, expression or layout changed in these review commits.

- Review rollback, shl_03: deferred 1 function names and 1 data names as proposals. Reverted their symbol and PC consumers, including renamed callees that selected the flagged bodies. The flagged definitions now equal the base verbatim; all comments remain.

- Review rollback, shl_07: deferred 1 function names and 1 data names as proposals. Reverted their symbol and PC consumers, including renamed callees that selected the flagged bodies. The flagged definitions now equal the base verbatim; all comments remain.

- Review rollback, shl_08: deferred 4 function names and 2 data names as proposals. Reverted their symbol and PC consumers, including renamed callees that selected the flagged bodies. The flagged definitions now equal the base verbatim; all comments remain.

- Review rollback, shl_09: deferred 6 function names and 1 data names as proposals. Reverted their symbol and PC consumers, including renamed callees that selected the flagged bodies. The flagged definitions now equal the base verbatim; all comments remain.

Final review counts: 66 functions reviewed; 27 function definitions renamed, 31 function-name proposals, five existing names retained and three empty hooks unnamed. There are 23 named globals and five data-name proposals. The three shared-field proposals remain. The saved body patches are unapplied; required range lints are rerun on the final revision.
