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
| st06 `0x80119B78` | `Stg_linked_slot_create` | func | FUNCTIONAL since m7-mfdemote1a (narrow local copies of word params, 11-04); before that MATCHING: allocates a type-0x20 slot, registers its index, links it to the owner and copies position/facing. Called for indices 3..6; the game role and other record fields are uncertain. Existing assembly-derived fixture retained. |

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

Tier note (m7-mfdemote1a, 2026-11-06): st05 `func_8010E0D8`, st08 `func_8010386C`, st0f `func_80101C4C` and st1c `func_801010C0` are FUNCTIONAL: their `delay_row` pointer is formed before `rand()` and held across calls (D7); an integer row selector does not match (the original keeps the row address in s1).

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

Locals: `rec`, `pl`, `target`, `cam` (st08) and `rec`, `pl` (st1a) and `record`, `player`, `y` (st1a `func_8010441C`) are role names; `lock_clear` is the ~2 mask the asm holds in its own register.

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

## m7-solsw97 r1

The clarified conversion deadline is 02:00 PST on 2026-11-05. After resuming,
eight pool functions received fresh bounded source-form trials; all missed.
Result: 0 promoted / 8 fresh misses / 14 screened without a fresh form.
Every production probe was restored. No function finished, so no new name,
proposal row, source-comment change or [sym] commit is due. Existing names,
guards and equivalence fixtures remain. See `docs/hard-m7-solsw97.md` for the
candidate scores, the inline-helper boundary and all exclusion dispositions.
Fix round 1 is done: corrected the E3D0 census disposition and singular minute headings.

## m7-solsw95 r1

All 20 pool functions remain unchanged FUNCTIONAL: nine fresh bounded misses
and eleven history-screened exclusions, recorded in `docs/hard-m7-solsw95.md`.
No function finished or was promoted, so no new name, proposal row, field/global
rename, naming pass or `[sym]` commit is due.
The orchestrator clarified the cutoff as 02:00 on 2026-11-05; conversions resumed
at 21:10 on 2026-11-04 and ended before that cutoff. The earlier audit commit's
cutoff interpretation is superseded, with its history preserved.

## m7-solsw87 r1

Naming pass over finished functions in `st02/text`. Only comments and identifiers change;
types, declaration order and expression tokens are retained. Unknown scene identities keep
their symbols. The shared Names table has only 721 bytes free at the base, so its two
compact index rows link to this per-function evidence, preserving all pre-existing rows.
The report lists every other family copy and all dispositions.

| Function (st02/text) | Name / disposition | Evidence |
|---|---|---|
| `func_80100048` | `Stg_load_scratchpad_tables` (proposed) | Entry setup helper: installs six stage table addresses in scratchpad 0x58..0x6C. |
| `Stg_entry_setup` | skipped | Existing entry setup name/comment retained; body explicitly excluded by the task. |
| `func_80100204` | `Stg_set_entry_scene_flag` (proposed) | Called on the first entry-selection tick: sets scene flag 0x600 via func_8001DA8C and increments D_800989FC. |
| `func_80100238` | `Stg_select_flagged_scene` (proposed) | Entry selection: scans D_80106C28 until 0xFFFF and passes the first enabled row index to func_8001DDE4. |
| `func_801002C8` | `Stg_request_stage2_entry` (proposed) | Scene handlers reset the stage request, selecting stage 2 and the supplied entry; include/stgreq_ids.h identifies both request bytes. |
| `func_8010032C` | `Stg_draw_screen_fill` (proposed) | The start-scene controller draws a screen-sized RGB TILE and DR_MODE from scratchpad 0x70, then links both to the active OT. |
| `func_80100450` | comment / locals only; name retained | Timed linked-record/display control; scene-specific actor/control identities are not established, so no new symbol name. |
| `func_80100524` | `Stg_scene_phase_step` (proposed) | Scene frame zero initializes the linked actor and display controls; frames below 180 interpolate shared phase and brightness. |
| `func_8010068C` | comment / locals only; name retained | Empty handler; caller-specific scene/actor identity is not established, so no new symbol name. |
| `func_80100694` | `Stg_scene_link_flags_init` (proposed) | Scene frame zero clears linked/display flags, initializes effect controls and calls func_80105884 on link f30. |
| `func_80100728` | comment / locals only; name retained | Timed linked-record/display control; scene-specific actor/control identities are not established, so no new symbol name. |
| `func_80100828` | comment / locals only; name retained | Empty handler; caller-specific scene/actor identity is not established, so no new symbol name. |
| `func_80100830` | comment / locals only; name retained | Timed linked-record/display control; scene-specific actor/control identities are not established, so no new symbol name. |
| `func_8010086C` | comment / locals only; name retained | Empty handler; caller-specific scene/actor identity is not established, so no new symbol name. |
| `func_80100874` | comment / locals only; name retained | Timed linked-record/display control; scene-specific actor/control identities are not established, so no new symbol name. |
| `func_801008D8` | comment / locals only; name retained | Timed linked-record/display control; scene-specific actor/control identities are not established, so no new symbol name. |
| `func_80100914` | comment / locals only; name retained | Timed linked-record/display control; scene-specific actor/control identities are not established, so no new symbol name. |
| `func_80100950` | comment / locals only; name retained | Timed linked-record/display control; scene-specific actor/control identities are not established, so no new symbol name. |
| `func_80100970` | comment / locals only; name retained | Timed linked-record/display control; scene-specific actor/control identities are not established, so no new symbol name. |
| `func_801009D4` | comment / locals only; name retained | Timed linked-record/display control; scene-specific actor/control identities are not established, so no new symbol name. |
| `func_801009F4` | comment / locals only; name retained | Timed linked-record/display control; scene-specific actor/control identities are not established, so no new symbol name. |
| `func_80100A28` | comment / locals only; name retained | Timed linked-record/display control; scene-specific actor/control identities are not established, so no new symbol name. |
| `func_80100B6C` | `Stg_scene_pair_spawn` (renamed) | Scene frame zero selects entry 1, updates linked flags and fill controls, then spawns two fixed-position effects. |
| `func_80100C90` | comment / locals only; name retained | Timed linked-record/display control; scene-specific actor/control identities are not established, so no new symbol name. |
| `func_80100D78` | comment / locals only; name retained | Timed linked-record/display control; scene-specific actor/control identities are not established, so no new symbol name. |
| `func_80100E74` | comment / locals only; name retained | Timed linked-record/display control; scene-specific actor/control identities are not established, so no new symbol name. |
| `func_80100EA4` | comment / locals only; name retained | Timed linked-record/display control; scene-specific actor/control identities are not established, so no new symbol name. |
| `func_80100EE4` | comment / locals only; name retained | Timed linked-record/display control; scene-specific actor/control identities are not established, so no new symbol name. |
| `func_80100F80` | comment / locals only; name retained | Empty handler; caller-specific scene/actor identity is not established, so no new symbol name. |
| `func_80100F88` | `Stg_scene_effect_step` (proposed) | Scene frame zero resets linked actors and effect controls; each tick lowers D_800BBC02 and conditionally spawns an effect. |
| `func_801010D4` | comment / locals only; name retained | Timed linked-record/display control; scene-specific actor/control identities are not established, so no new symbol name. |
| `func_80101154` | comment / locals only; name retained | Timed linked-record/display control; scene-specific actor/control identities are not established, so no new symbol name.  Local naming skipped: original identifiers retained because formlint would require a body edit. |
| `func_80101240` | comment / locals only; name retained | Timed linked-record/display control; scene-specific actor/control identities are not established, so no new symbol name.  Local naming skipped: original identifiers retained because formlint would require a body edit. |
| `func_801012A0` | comment / locals only; name retained | Timed linked-record/display control; scene-specific actor/control identities are not established, so no new symbol name. |
| `func_801012E8` | comment / locals only; name retained | Timed linked-record/display control; scene-specific actor/control identities are not established, so no new symbol name. |
| `func_80101420` | comment / locals only; name retained | Timed linked-record/display control; scene-specific actor/control identities are not established, so no new symbol name. |
| `func_801014BC` | comment / locals only; name retained | Timed linked-record/display control; scene-specific actor/control identities are not established, so no new symbol name. |
| `func_80101500` | comment / locals only; name retained | Timed linked-record/display control; scene-specific actor/control identities are not established, so no new symbol name. |
| `func_80101588` | comment / locals only; name retained | Timed linked-record/display control; scene-specific actor/control identities are not established, so no new symbol name. |
| `func_801015B0` | comment / locals only; name retained | Timed linked-record/display control; scene-specific actor/control identities are not established, so no new symbol name. |
| `func_8010176C` | comment / locals only; name retained | Timed linked-record/display control; scene-specific actor/control identities are not established, so no new symbol name. |
| `func_80101800` | comment / locals only; name retained | Timed linked-record/display control; scene-specific actor/control identities are not established, so no new symbol name. |
| `func_8010189C` | comment / locals only; name retained | Timed linked-record/display control; scene-specific actor/control identities are not established, so no new symbol name. |
| `Stg_scene_pair_start` | comment / locals only; name retained | Existing name retained: first frame spawns two markers; frame 0x3B calls the fade helper. |
| `func_801019DC` | comment / locals only; name retained | Timed linked-record/display control; scene-specific actor/control identities are not established, so no new symbol name. |
| `func_80101B2C` | `Stg_scene_init_script` (renamed) | Start-scene setup registers five entries, allocates effect records and installs script D_8010738C. |
| `func_80101C80` | `Stg_scene_call_script_handler` (proposed) | Start-scene tick calls word 1 of the current fA4 script entry unless f08 is 0xFF. |
| `func_80101CC0` | `Stg_scene_step_start` (proposed) | Start-scene state machine waits for player/CD readiness, runs the script and fill, then queues the CD routine and releases the player. |
| `func_80101FD8` | skipped | FUNCTIONAL after D14 demotion; no fixture references this function, so it is outside the finished-function naming pass. |
| `func_80102040` | `Stg_scene_update_actor_transform` (proposed) | Actor tick converts fixed position to pos, updates the record and submits its PS1 address. |
| `func_80102080` | `Stg_scene_init_actor_drift` (proposed) | Actor state initializes three motion words and a byte countdown before advancing state. |
| `func_801020B0` | `Stg_scene_step_actor_drift` (proposed) | D_801074C0 state adds fixed drift and three angular increments, then advances state when the byte countdown ends.  Local naming skipped: original identifiers retained because formlint would require a body edit.  Function-symbol rename reverted: range formlint needs a body edit; original identifiers retained. |
| `func_801021D0` | comment / locals only; name retained | Empty handler; caller-specific scene/actor identity is not established, so no new symbol name. |
| `func_801021D8` | `Stg_scene_step_drifting_actor` (proposed) | D_80107504 mode dispatches D_801074C0[state], copies angular high halves to rotation and converts fixed position. |
| `func_80102244` | `Stg_advance_actor_state` (proposed) | D_801074CC initialization only increments the actor state byte. |
| `func_80102258` | `Stg_scene_move_actor_back` (proposed) | D_801074CC movement state subtracts 0xC977A from fixed Z on each tick. |
| `func_80102270` | comment / locals only; name retained | Empty handler; caller-specific scene/actor identity is not established, so no new symbol name. |
| `func_80102278` | `Stg_scene_step_back_motion` (proposed) | D_80107504 mode dispatches D_801074CC[state] and converts fixed position to pos. |
| `func_801022CC` | `Stg_scene_init_actor_turn` (proposed) | D_801074D8 state arms a 75-tick countdown, clears rotation and advances state. |
| `func_801022F0` | `Stg_scene_step_actor_turn` (proposed) | D_801074D8 state adds 5 to yaw each tick and advances state when the byte countdown expires.  Local naming skipped: original identifiers retained because formlint would require a body edit. |
| `func_80102330` | comment / locals only; name retained | Empty handler; caller-specific scene/actor identity is not established, so no new symbol name. |
| `func_80102338` | `Stg_scene_step_turning_actor` (proposed) | D_80107504 mode dispatches D_801074D8[state], then applies func_8002FEA4 with scale 0x100. |
| `func_80102394` | `Stg_scene_init_actor_spin` (proposed) | D_801074E4 state initializes three angular words and a one-tick countdown, then advances state. |
| `func_801023C0` | `Stg_scene_arm_spin_countdown` (proposed) | D_801074E4 state waits for the byte countdown, then arms 45 ticks and advances state.  Local naming skipped: original identifiers retained because formlint would require a body edit. |
| `func_801023F4` | `Stg_scene_step_actor_spin` (proposed) | D_801074E4 state changes two angular words each tick and advances after rearming the expired byte countdown.  Local naming skipped: original identifiers retained because formlint would require a body edit. |
| `func_80102450` | comment / locals only; name retained | Empty handler; caller-specific scene/actor identity is not established, so no new symbol name. |
| `func_80102458` | `Stg_scene_step_spinning_actor` (renamed) | D_80107504 mode dispatches D_801074E4[state], updates rotation/position and emits paired effects on scratchpad mask 0x03. |
| `func_80102514` | `Stg_scene_init_actor_ascent` (proposed) | D_801074F4 state clears the byte timer and sets angular words before advancing state. |
| `func_80102538` | `Stg_scene_step_actor_ascent` (proposed) | D_801074F4 state raises fixed Y/Z, emits timed effects and advances state after 100 ticks.  Local naming skipped: original identifiers retained because formlint would require a body edit. |
| `func_8010262C` | `Stg_scene_step_actor_departure` (proposed) | D_801074F4 state advances fixed Z, emits effects on odd countdown ticks and advances state at zero. |
| `func_801026E0` | comment / locals only; name retained | Empty handler; caller-specific scene/actor identity is not established, so no new symbol name. |
| `func_801026E8` | `Stg_scene_step_ascending_actor` (proposed) | D_80107504 mode dispatches D_801074F4[state], emits paired effects, then updates rotation and position. |
| `func_801027A8` | `Stg_scene_step_actor_bob` (proposed) | D_80107504 mode increments a signed byte phase, writes sine-derived fixed Y and converts fixed position. |
| `func_80102830` | `Stg_scene_dispatch_moving_actor` (proposed) | Actor update dispatches D_80107504[f09], updates the record and submits its PS1 address. |
| `func_80102888` | `Stg_scene_update_actor` (proposed) | Actor entry initializes on f08 zero, otherwise runs func_80102830. |
| `func_801028C8` | skipped | FUNCTIONAL after D14 demotion; no fixture references this function, so it is outside the finished-function naming pass. |
| `func_80102914` | `Stg_scene_apply_actor_animation` (proposed) | Animation update re-registers and starts animation 0 only when f0C differs from f0D, then records f0C.  Local naming skipped: original identifiers retained because formlint would require a body edit. |
| `func_80102970` | `Stg_release_scene_actor` (proposed) | Calls func_80031824 to mark the scene actor for deferred release from the 0x3C0-byte pool. |
| `func_80102990` | `Stg_scene_update_animated_actor` (proposed) | Actor entry dispatches D_80107520[f08], converts fixed position, updates the record and submits its address. |
| `func_801029F4` | `Stg_start_sequence_a` (proposed) | Trigger func_80102C44 selects D_801075F0[index], resets its tick and starts channels 0x10/0x11 with parameters 0x2A,0x33,6. |
| `func_80102A68` | `Stg_start_sequence_b` (proposed) | Trigger func_80102C44 selects D_80107614[index], resets its tick and starts channels 0x12/0x13 with parameters 0x2A,0x33,6. |
| `func_80102ADC` | `Stg_step_sequences_ab` (proposed) | Scene trigger tick advances two effect sequences, following nonpositive tick backsteps and starting the next effect at each duration. |
| `func_80102C44` | `Stg_step_sequence_triggers` (proposed) | Matches two trigger cursors against Scene_work +8/+0x1C, starts sequences A/B and ticks func_80102ADC. |
| `func_80102D54` | skipped | FUNCTIONAL after D14 demotion; no fixture references this function, so it is outside the finished-function naming pass. |
| `func_80102DDC` | `Stg_scene_start_animation_10` (proposed) | D_801076FC state starts animation 0x10, clears the event count and advances state. |
| `func_80102E1C` | `Stg_scene_wait_four_animation_events` (proposed) | D_801076FC state raises fixed Y and starts animation 0x11 after four occurrences of frame 0x1B. |
| `func_80102EA4` | `Stg_scene_wait_animation_frame_07` (proposed) | D_801076FC state advances when the animation cursor byte is 7. |
| `func_80102ED4` | `Stg_scene_rise_until_frame_11` (proposed) | D_801076FC state raises fixed Y and advances on animation frame 0x11.  Local naming skipped: original identifiers retained because formlint would require a body edit. |
| `func_80102F14` | comment / locals only; name retained | Empty handler; caller-specific scene/actor identity is not established, so no new symbol name. |
| `func_80102F1C` | `Stg_scene_dispatch_actor_state` (proposed) | Actor mode dispatches D_801076FC[state]. |
| `func_80102F58` | `Stg_scene_start_animation_12` (proposed) | Actor mode starts animation 0x12 only in state zero and then advances state. |
| `func_80102FA4` | `Stg_scene_start_animation_13` (proposed) | Actor mode starts animation 0x13 only in state zero and then advances state. |
| `func_80102FF0` | `Stg_scene_start_animation_14` (proposed) | Actor mode starts animation 0x14 only in state zero and then advances state. |
| `func_8010303C` | `Stg_scene_start_animation_15` (proposed) | Actor mode starts animation 0x15 only in state zero and then advances state. |
| `func_80103088` | `Stg_scene_start_animation_16` (proposed) | Actor mode starts animation 0x16 only in state zero and then advances state. |
| `func_801030D4` | `Stg_scene_start_animation_17` (proposed) | Actor mode starts animation 0x17 only in state zero and then advances state. |
| `func_80103120` | `Stg_scene_start_animation_18` (proposed) | Actor mode starts animation 0x18 only in state zero and then advances state. |
| `func_8010316C` | `Stg_scene_start_animation_19` (proposed) | Actor mode starts animation 0x19 only in state zero and then advances state. |
| `func_801031B8` | `Stg_scene_start_animation_1A` (proposed) | D_80107710 state starts animation 0x1A, clears the byte timer and advances state. |
| `func_801031F8` | `Stg_scene_wait_animation_frame_10` (proposed) | D_80107710 state increments the signed byte timer and advances on animation frame 0x10. |
| `func_80103230` | `Stg_scene_advance_until_frame_18` (proposed) | D_80107710 state advances fixed Z and advances state on animation frame 0x18.  Local naming skipped: original identifiers retained because formlint would require a body edit. |
| `func_80103274` | comment / locals only; name retained | Empty handler; caller-specific scene/actor identity is not established, so no new symbol name. |
| `func_8010327C` | `Stg_scene_dispatch_actor_state` (proposed) | Actor mode dispatches D_80107710[state]. |
| `func_801032B8` | `Stg_scene_dispatch_sequence_actor_ab` (proposed) | Actor update dispatches D_80107720[f09] and converts/moves the actor only when f0D is zero. |
| `func_80103320` | `Stg_scene_update_actor` (proposed) | Actor entry initializes A/B sequences on f08 zero, otherwise runs func_801032B8. |
| `func_80103360` | `Stg_scene_step_sequence_actor_ab` (proposed) | Actor entry with f03 zero updates its animation and A/B sequence triggers. |
| `func_801033A4` | `Stg_start_sequence_c` (renamed) | Trigger func_801035F4 selects D_8010781C[index], resets its tick and starts channels 0x10/0x11 with parameters 0x33,0x37,5. |
| `func_80103418` | `Stg_start_sequence_d` (renamed) | Trigger func_801035F4 selects D_80107844[index], resets its tick and starts channels 0x12/0x13 with parameters 0x33,0x37,5. |
| `func_8010348C` | `Stg_step_sequences_cd` (proposed) | Scene trigger tick advances the C/D effect sequences with duration backsteps and starts each next effect. |
| `func_801035F4` | `Stg_step_sequence_triggers` (proposed) | Matches two trigger cursors against Scene_work +8/+0x1C, starts sequences C/D and ticks func_8010348C. |
| `func_80103704` | skipped | FUNCTIONAL after D14 demotion; no fixture references this function, so it is outside the finished-function naming pass. |
| `func_80103788` | `Stg_scene_start_animation_01` (proposed) | Actor mode starts animation 0x01 only in state zero and then advances state. |
| `func_801037D4` | `Stg_scene_arm_animation_07` (proposed) | D_80107994 state starts animation 7, arms a 90-tick countdown and advances state. |
| `func_80103818` | `Stg_scene_wait_animation_frame_1C` (proposed) | D_80107994 state decrements the signed byte countdown and advances on animation frame 0x1C. |
| `func_80103850` | `Stg_scene_advance_link_after_countdown` (proposed) | D_80107994 state decrements the byte countdown and advances the f44-linked record f08 when it expires. |
| `func_8010388C` | comment / locals only; name retained | Empty handler; caller-specific scene/actor identity is not established, so no new symbol name. |
| `func_80103894` | `Stg_scene_start_animation_07` (proposed) | Actor mode starts animation 0x07 only in state zero and then advances state. |
| `func_801038E0` | `Stg_scene_start_animation_02_at_frame_00` (proposed) | Actor state starts animation 0x02 and advances state on animation frame 0x00. |
| `func_80103934` | `Stg_scene_start_animation_04_at_frame_22` (proposed) | Actor state starts animation 0x04 and advances state on animation frame 0x22. |
| `func_80103988` | comment / locals only; name retained | Empty handler; caller-specific scene/actor identity is not established, so no new symbol name. |
| `func_80103990` | `Stg_scene_dispatch_actor_state` (proposed) | Actor mode dispatches D_80107994[state]. |
| `func_801039CC` | `Stg_scene_start_animation_03_at_frame_00` (proposed) | Actor state starts animation 0x03 and advances state on animation frame 0x00. |
| `func_80103A20` | `Stg_scene_start_animation_01_at_frame_00` (proposed) | Actor state starts animation 0x01 and advances state on animation frame 0x00.  Function-symbol rename reverted: range formlint needs a body edit; original identifiers retained. |
| `func_80103A74` | comment / locals only; name retained | Empty handler; caller-specific scene/actor identity is not established, so no new symbol name. |
| `func_80103A7C` | `Stg_scene_dispatch_actor_state` (proposed) | Actor mode dispatches D_801079A0[state]. |
| `func_80103AB8` | `Stg_scene_start_animation_05` (proposed) | Actor mode starts animation 0x05 only in state zero and then advances state. |
| `func_80103B04` | `Stg_scene_start_animation_06` (proposed) | Actor mode starts animation 0x06 only in state zero and then advances state. |
| `func_80103B50` | `Stg_scene_start_animation_07` (proposed) | Actor mode starts animation 0x07 only in state zero and then advances state. |
| `func_80103B9C` | `Stg_scene_start_animation_08` (proposed) | Actor mode starts animation 0x08 only in state zero and then advances state. |
| `func_80103BE8` | `Stg_scene_start_animation_09` (proposed) | D_801079AC state starts animation 9 and advances state.  Local naming skipped: original identifiers retained because formlint would require a body edit. |
| `func_80103C28` | `Stg_scene_wait_animation_frame_12` (proposed) | D_801079AC state advances on animation frame 0x12. |
| `func_80103C58` | `Stg_scene_advance_until_frame_17` (proposed) | D_801079AC state advances fixed Z and advances state on animation frame 0x17.  Local naming skipped: original identifiers retained because formlint would require a body edit. |
| `func_80103C98` | comment / locals only; name retained | Empty handler; caller-specific scene/actor identity is not established, so no new symbol name. |
| `func_80103CA0` | `Stg_scene_dispatch_actor_state` (proposed) | Actor mode dispatches D_801079AC[state]. |
| `func_80103CDC` | `Stg_scene_dispatch_sequence_actor_cd` (proposed) | Actor update dispatches D_801079BC[f09]. |
| `func_80103D18` | `Stg_scene_step_sequence_actor_cd` (proposed) | Actor entry initializes if needed, dispatches its mode, conditionally converts/moves, then updates C/D triggers and linked rotation. |
| `D_8010A5F8` | `Stg_sequence_a_cursor` (proposed data) | stored PS1 cursor selected from D_801075F0; the sequence calls use parameters 0x2A,0x33,6. |
| `D_8010A5FC` | `Stg_sequence_a_tick` (proposed data) | elapsed tick counter reset at selection and each duration boundary; the sequence calls use parameters 0x2A,0x33,6. |
| `D_8010A600` | `Stg_sequence_b_cursor` (proposed data) | stored PS1 cursor selected from D_80107614; the sequence calls use parameters 0x2A,0x33,6. |
| `D_8010A604` | `Stg_sequence_b_tick` (proposed data) | elapsed tick counter reset at selection and each duration boundary; the sequence calls use parameters 0x2A,0x33,6. |
| `D_8010A610` | `Stg_sequence_c_cursor` (proposed data) | stored PS1 cursor selected from D_8010781C; the sequence calls use parameters 0x33,0x37,5. |
| `D_8010A614` | `Stg_sequence_c_tick` (proposed data) | elapsed tick counter reset at selection and each duration boundary; the sequence calls use parameters 0x33,0x37,5. |
| `D_8010A618` | `Stg_sequence_d_cursor` (proposed data) | stored PS1 cursor selected from D_80107844; the sequence calls use parameters 0x33,0x37,5. |
| `D_8010A61C` | `Stg_sequence_d_tick` (proposed data) | elapsed tick counter reset at selection and each duration boundary; the sequence calls use parameters 0x33,0x37,5. |
| `D_8010A608` | `Stg_sequence_a_trigger` (proposed data) | PS1 cursor over 6-byte trigger rows; advances on Scene_work +8/+0x1C match. |
| `D_8010A60C` | `Stg_sequence_b_trigger` (proposed data) | PS1 cursor over 6-byte trigger rows; advances on Scene_work +8/+0x1C match. |
| `D_8010A620` | `Stg_sequence_c_trigger` (proposed data) | PS1 cursor over 6-byte trigger rows; advances on Scene_work +8/+0x1C match. |
| `D_8010A624` | `Stg_sequence_d_trigger` (proposed data) | PS1 cursor over 6-byte trigger rows; advances on Scene_work +8/+0x1C match. |
| `StgHdlRec.fA4` | `script_entry` (proposed field) | Initializer installs D_8010738C; tick reads handler word 1 and controller tests its first byte for 0xFF. |

## Sections moved from naming.md (2026-11-04)

These per-task sections were still being added to `docs/naming.md` after the 2026-11-03 split; moved here unchanged
to keep that file under the hygiene limit. The first table had no heading of its own.

| Address | Name | Kind | Evidence |
|---|---|---|---|
| `st06 0x8011C694` | kept; `rec`, `dispatch_arg`, `side`, `direction`, `cell`; `blend`, `edge_x`, `edge_z` | func / fields | Advances the cell-edge turn and returns to state 1. The object's identity is uncertain, so the public symbol remains unchanged. |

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

### m7-retry7a: linked st06 slot

| Address | Name | Kind | Source |
|---|---|---|---|
| st06 `0x80119B78` | `Stg_linked_slot_create` | func | FUNCTIONAL since m7-mfdemote1a (narrow local copies of word params, 11-04); before that MATCHING: allocates a type-0x20 slot, registers its index, links it to the owner and copies position/facing. Called for indices 3..6; the game role and other record fields are uncertain. Existing assembly-derived fixture retained. |

| Address | Name | Kind | Source |
|---|---|---|---|
| st05 `0x80129ACC`, st06 `0x80119EFC`, st08 `0x8010F024` | `Stg_stage_slots_create` | func | MATCHING family: selects the count-table row from stage/entry state, creates pool slots and records their addresses, or releases its own record for an unsupported selection. The object role is uncertain; globals keep their established names. |

| Address | Name | Kind | Source |
|---|---|---|---|
| st0b `0x8010AB6C`, `0x8010AC10`, `0x8010ACE0` | address names retained | funcs / locals | MATCHING spark packet writers: readable spark, table_value and last_value locals; packet primitive and effect identity remain unknown. D_8011B3D8 is a lifetime-indexed coordinate table, with address name retained. |
| st0b `0x80113324` | address name retained | func / locals | MATCHING five-quad packet writer: obj, entry_index, right_u and bottom_v name their roles. D_8011BC4C holds coordinate pairs; its address name and the function name remain because the owning actor is unidentified. |

## m7-solsw94 r1

After the corrected November 5 cutoff, the lane measured 66 fresh compiled
forms: 15 pool entries were tried and 15 retained their documented exclusions.
No exact match or promotion was found. All functions remain FUNCTIONAL with
their existing source comments, readable names, and equivalence fixtures.
`docs/hard-m7-solsw94.md` records the forms, figures and exclusions. No name,
proposed-name row, field/global rename, fixture retirement, new naming pass,
or `[sym]` commit is due. No `docs/naming.md` row changed.

## m7-solsw88 r1

Audited all 59 definitions in `src/ovl/st02/text_80103D8C.c`: 58 finished functions passed the naming review (56 MATCHING, two FUNCTIONAL with fixtures), seven functions renamed, 29 function proposals, and one untested FUNCTIONAL initializer skipped. The 22 other finished functions retain their existing names because the subsystem or subtype is uncertain, or the established name is already suitable. Eleven pool-only data symbols received names; the two private burst dimensions and `StgFx.f3` remain field-name proposals. The original w/h member tokens and shared header stay unchanged after fix round 1.

Names describe reads, writes and dispatch roles. No executable operations, types, declaration order, layouts or compiler options change. Source comments remain short; existing form evidence stays in place. The C token audit reverses the enumerated identifier edits and confirms equality with the base after stripping comments. Same-file prototypes use the definition's readable parameter names. The PC consumer sweep found no harness or native-data/lint keys for the seven named functions or eleven data symbols, so those files need no edits.

Family proposals use one name per masked family: the orbit/expansion wrappers both propose `Stg_fx_child_update`; the trail/pair wrappers both propose `Stg_fx_source_child_update`; the generic f3 dispatcher proposes `Stg_dispatch_subtype`. The palette helper proposes the established `Stg_anim_palette_step`. Masked structural siblings can have different callees; the report preserves every returned copy and describes the shared behavior without guessing a visible effect identity.

`func_80103F08` remains unchanged FUNCTIONAL: no dedicated equivalence fixture was found, so it is outside the finished-function pass. The existing FUNCTIONAL `func_8010469C` and `func_80105AB8` keep their tiers and fixtures. All baseline matching-form devices are retained under the no-code-change instruction; this task makes no matching promotion or semantic repair.

The m7-names13 unchanged-symbol file census above moved verbatim from naming.md to keep that file below 512 KiB, following the lane rule that per-task notes belong here. No symbol-name row moved. Historical unqualified names in claims/hard notes remain historical references; the renamer's live consumer checks passed. Full per-function evidence, copy inventory, commit IDs and validation are in `.team/m7-solsw88-report.md`. No farm or local PC suite is run by this worker; the orchestrator owns the wave review and suites.

Final lint scope: formlint identifies the existing `u8 tick` locals of `func_80106200`, `func_8010628C` and `func_8010636C` as PLAIN MATCHES when widened to u32. They and the optional cast removals are retained under the explicit no-code-change brief; none is in a renamed function or its callers. Every measured NEEDED site has its figures in a source comment. Extentlint conservatively flags the existing unsigned-byte `hi << 8` in `func_80106054`; its maximum is 65280, so integer promotion is defined. The report records these findings rather than claiming clean lint exits.

Fix round 1 addresses Astra findings 1–4: restores the original StgBurst w/h declarations and accesses, moves height/width to proposals, restores the four long base comments with only identifier references updated, corrects the emitter allocation gate/reset description, restores English prepositions damaged by local renames, and identifies the measured burst cache as u16. No operators, constants, types or operation order change.

Fix round 1 also addresses finding 5: every one of the 49 new naming-table Source cells was rewritten as a complete evidence statement and checked against the bodies. The corrected sources name parent position plus offsets, the texture index/duration tables, the y <= 0 release condition, and the f0D == 0 gate. No existing row from another task changed.

## m7-solsw91 r1

Naming-only audit of `st1e/text.c` and `st1e/text_80102AFC.c`, based on 897f4a11d.
`Stg_request_entry` prepares a stage-0x1E request; `Stg_start_scene_script` starts the script and its twelve actor rows. Both have only pool callers and no reported family after `make expected`. The complete pool dispositions and proposal copy lists are in `.team/m7-solsw91-report.md`.

Local-only follow-up: `temp`/`p` became `obj` in `func_80100998`, `func_80100C9C`; `arg0` became `rec` in `func_80101844`, `func_80101C0C`, `func_80102698`. Existing types, declarations, casts and expressions remain. Their actor identities and clip/state meanings are not decoded, so their function names remain. The existing FUNCTIONAL proposal `Stg_reset_linked_records` is now in `func_80100D84`'s comment; its old "stage timer" description was wrong (`Stg_request_entry(5)` prepares a request).

`func_801005B0` keeps its existing local `temp`: a trial local rename exposed two pre-existing `PLAIN MATCHES` casts. The trial was restored because this brief forbids expression changes; any cast cleanup belongs to a separate code task. Other new NEEDED rereads now carry measured figures in comments.

The names table had only 721 bytes of space below its 512 KiB hygiene limit at the base. Ten existing rows were condensed: three family rows and seven individual entry-setup rows. Their address/name/kind cells remain unchanged. Fix round 1 reconstructs every complete Source from 897f4a11d, gives each row a distinct link and checks four-cell delimiters; the st03 source below preserves `f00 \|= 3` without truncation.

<a id="m7-solsw91-row-01"></a>

Prior evidence for `st00 0x8011983C`, `st02 0x80105D5C`, `st03 0x801133F0`, `st05 0x8012D518`, `st08 0x80111644`, `st0b 0x80116340`, `st0d 0x80109C28`, `st14 0x80112464`, `st15 0x801020BC`, `st16 0x80102DBC`, `st17 0x801143B0`, `st1a 0x8012B538`, `st1d 0x8011276C` / `Stg_anim_start`: behaviour: starts the animation script of a stage object (the `StgAnim` view of `stganim.h`): the script address `D_xxx[f03]` (a per-overlay table of script addresses, indexed by the script number) goes to the first-entry word and the current-entry word, the tick counter starts at 0 for the entry's duration, the current frame's image words are addressed from the first entry's frame index (`D_800AD168` + 2 * index), the overlay's per-tick step (`func_801030B4` in st16, the neighbour of each copy) runs once, a non-zero result hands the object to `func_800319F4` (the animation pool's free), and the state byte f08 becomes 1. Thirteen MATCHING copies (st03 became C after the first ten and took the name in its own commit; the st0b one converted by m7-sweep67, the st08 one by m7-sweep68), the asm identical under masking of the relocations (checked by comparing the masked instruction lists of all 17 copies in the 16 overlays: the thirteen above, the three INCLUDE_ASM ones below and `st00 0x801193D4`); they take the `StgRec *` of the dispatch type, or `StgAnim *` in st00, and differ only in the C spelling that matched. The three copies still `INCLUDE_ASM` keep `func_`: `st07 0x80104F30`, `st13 0x80113C94`, `st1e 0x801033B4` (they take this name when they are C). `st00 0x801193D4` is left out: it is the same code on the `D_8011CF28` scripts but frees through `func_80031988` (the 0x48-byte record pool) where the others call `func_800319F4`, and st00 holds only one name per address; it keeps `func_` until its pool is read

<a id="m7-solsw91-row-02"></a>

Prior evidence for `st01 0x80100098`, `st02 0x801000B0`, `st04 0x80100268`, `st05 0x801008F4`, `st07 0x801000B0`, `st08 0x80100384`, `st09 0x80100398`, `st0b 0x801003E4`, `st0c 0x80100C18`, `st0d 0x801001EC`, `st0e 0x80100174`, `st0f 0x801000CC`, `st10 0x80100354`, `st12 0x8010023C`, `st13 0x80100350`, `st14 0x80100250`, `st15 0x8010009C`, `st16 0x8010010C`, `st17 0x8010059C`, `st18 0x80100074`, `st19 0x801005CC`, `st1a 0x80100768`, `st1b 0x80100818`, `st1c 0x8010008C`, `st1d 0x801002F8`, `st1e 0x8010011C`, `st03 0x80100524` / `Stg_entry_setup`: behaviour: the stage's set-up of the entry `D_800C1B61` selects (the controller calls it once per entry, then its next step): the list `func_80022FD4` gets from the overlay's table, the entry's row of the rectangle table (`stgrect.h`) to scratchpad 0x40..0x47 and its word to 0x48, `STAGE_CLEAR_FIRST` to 0x4C and a word of the entry's table to 0x50, then the spawn list (`func_8002EA50`, with the place `D_800C356D`), the block and record (`func_800371A0`), `func_8005DC10` and the controller's next step. All 26 copies are MATCHING C (the st1b one converted by m7-sweep68, the st1a, st09 and st10 ones by m7-sweep69, the st05 one renamed by m7-sweep69) and have this skeleton; the entry-specific side effects between (scene flags, `D_800B55FE`, `D_800C1B88..8A`, the player's f44E, sound requests) differ per overlay and are in each function's comment. `st03 0x80100524` took the name when it matched (m7-farmhits7, row below), `st00 0x8010038C` when it matched (m7-plain11, row below); what the entry stands for on screen is not read, so the name says only what the code does. They take the name when MATCHING

<a id="m7-solsw91-row-03"></a>

Prior evidence for `st00 0x80119940`, `st0b 0x80116444`, `st0d 0x80109D2C`, `st14 0x80112568`, `st15 0x801021C0`, `st16 0x80102EC0`, `st17 0x801144B4`, `st1a 0x8012B63C`, `st08 0x80111748`, `st1d 0x80112870` / `Stg_anim_palette_step`: behaviour: the per-frame palette step of an animation (the `StgAnim` view of `stganim.h`): the script number selects a row of three halfwords in the overlay's table (the first colour word of the slot's area in main's image-word table `D_800AD168`, the number of colour words, a fade flag); with the flag set each 15-bit colour of the previous image (`prev_image`) is blended toward the one of the current image (`cur_image`) channel by channel by `ticks_shown` of `entry_ticks` and written with bit 15 set, otherwise the previous colours are copied once, when `ticks_shown` is 0, in blocks of 16 colours (`func_800176DC`: the 16-colour palettes). Called by the overlay's per-tick wrapper after the entry's tick count is advanced. Ten MATCHING copies (`st08 0x80111748` converted by m7-sweep70, `st1d 0x80112870` by m7-sweep74, named now); the asm of all 16 copies in the 16 overlays is identical under masking of the relocations and calls (checked by comparing the masked instruction lists of every overlay function's asm with st0b's: 16 equal, one per overlay); `st03 0x801134F4` and `st05 0x8012D61C` took the name in m7-stagerule1 (row below); the others stay `func_`: `st02 0x80105E60`, `st07 0x80105034`, `st13 0x80113D98`, `st1e 0x801034B8` (they take this name when they are C)

<a id="m7-solsw91-row-04"></a>

Prior evidence for `st1a 0x80100768` / `Stg_entry_setup`: the family's skeleton (row above; the 23rd copy, m7-sweep69): the entry-specific part is the player's f44E: 1, except in entries 2, 0xB and 0xF when both bytes of the scene record (`D_800C4C48`, +1) are non-zero (then -1, f170 cleared, f171 = 1, `func_800423A0` / `func_800423C8`); `func_8005DC10` gets the entry's word of `D_8012CF28` here (the st1b copy passes 0). MATCHING

<a id="m7-solsw91-row-05"></a>

Prior evidence for `st09 0x80100398` / `Stg_entry_setup`: the family's skeleton (row above; the 24th copy, m7-sweep69), except that it does not call `func_80022FD4` first: the entry-specific part sets `D_8011D4B2` (entry 0) or `D_8011D542` (entry 1) to 0x1B when the scene `D_800C1B62` is 7 or later, else 3, and `D_8011D67B` (entry 2) to 1 when scene flag 6 is set and flag 0x2C is not, else 0; the player's f44E becomes 1; `func_8005DC10` gets the entry's word of `D_8011BBB4`. MATCHING

<a id="m7-solsw91-row-06"></a>

Prior evidence for `st10 0x80100354` / `Stg_entry_setup`: the family's skeleton (row above; the 25th copy, m7-sweep69): the entry-specific part sets scene flags 0x21B / 0x218 once the earlier flag 0x21A / 0x217 is set and the scene `D_800C1B72` is 0xB or later; in entry 0 the player's f44E becomes 1 (other entries 0) and, when flag 0x21B (else 0x218) is set, the 24 bytes `D_8010F604` (else `D_8010F5EC`) are copied to `D_8010F5D4` and `func_8003AC9C` gets `func_80048C60(D_8010F90C)` with 0x180300 (else 0x180200); `func_8005DC10` gets 0. MATCHING

<a id="m7-solsw91-row-07"></a>

Prior evidence for `st05 0x801008F4` / `Stg_entry_setup`: the family's skeleton (row above; the 26th copy, m7-sweep69; MATCHING since m7-swfix15, named now): the entry-specific part sets the stage flags for entries 0 and 1 (scene flags 0x208 / 0x235 choose `D_800B5320` / `D_800B5321` and `D_800B55FE`; flags 0x214 and 0x24A the two `func_8003AC9C` requests; entry 1 sets `D_800B55FE` when flag 9 is clear), then the draw (`func_8005DC10(0)`) and `func_80106B28`. No other copy has identical masked asm (the skeleton is the family, as in the rows above). Its PC tests moved with the name (`src/pc/functest/st05_Stg_entry_setup.c`, `_dbl.c`)

<a id="m7-solsw91-row-08"></a>

Prior evidence for `st03 0x80100524` / `Stg_entry_setup`: the family's skeleton (row above; the 27th copy, MATCHING since m7-farmhits7: the rectangle table addressed as the constant of `stgrect.h` was all the five-line gap needed, no permuter run; named now): the entry-specific part is the player's byte f44E and the stage flags: with the scene `D_800C1B62` zero, entry 1 asks flag 0x1A (set: Game_work 0x89..0x8B = 3, 1, 0 and `D_800B55FE` = 1; clear and flag 3 clear: `D_800B55FE` = 0 and the player's f00 \|= 3), entries 0 and 2 store whether flag 0x1A is set in f44E; with it non-zero entry 1 sets the three bytes and f44E = 1, entries 0 and 2 f44E = 1; then `func_801007B4`. Locals `rect_off`, `rect_word`, `x y w h`, `pl`. Its PC test moved with the name (`src/pc/functest/st03_Stg_entry_setup.c`)

<a id="m7-solsw91-row-09"></a>

Prior evidence for `st00 0x8010038C` / `Stg_entry_setup`: the family's skeleton (row above; FUNCTIONAL since m7-mfdemote1a (carry-temp word, 11-02; memmap table const, 11-04); before that MATCHING since m7-plain11: the rectangle fields read as each store needs them, the 11-02 field-order ruling; named now): the entry-specific part is the player: entries 0 and 4 stop it (sound 0x604 / 0x605), entry 1 sets its mode bits 0..1 and the byte f44E, entries 2 and 3 only f44E. Local `val` (the entry's offset, then its table word). No PC test (the equivalence was the byte identity at `359cd9866`)

<a id="m7-solsw91-row-10"></a>

Prior evidence for `st06 0x8010051C` / `Stg_entry_setup`: the family's skeleton (row above; the 27th copy, m7-sweep73): the entry-specific part is `D_800B55FE`: 1 in entry 2 of scene `D_800C1B62` == 0, else 0; the next step is `func_801006B8`. MATCHING

Six text.c names remain proposals: the installer, entry dispatcher, active scene callback, scene controller and radial-effect spawn/update helpers. Their comments state the observed behaviour and caller/family boundary; the report lists all reported family members. No function symbol changes in this group.

Radial-spawn parameters/locals are now `center_xz`, `heading`, `radial_speed`, `variant`, `center_z`, `effect`; its updater uses `scale` for the unit scaling vector. The scene callback parameter is `rec`. These are identifier-only substitutions.

The scroll's `D_801058DC` table was read from the built ELF: states 0/1/2 are `func_80102FA4` / `func_80102FD8` / `func_801031D8`. The initializer, completion handler and sprite drawer are now named through `tools/rename.py`; their only resolved callers are in the pool and no family is reported for them. The sprite/list object is `Stg_scroll_sprite_data`; all its consumers are in the pool or its fixture. `config/pc_native_data.yaml` and `config/pc_lint_acknowledged.yaml` contain none of these old keys, so they require no edit. The fixture's source comments moved with the symbol names; its code is unchanged.

The scrolling body remains FUNCTIONAL, with the proposed name in its comment/table row. Its local view uses `scroll`, `line_in_row` and `row_y`; the drawer uses `sprite_index`, `primitive_cursor`, `primitive_address`, `quad`, `display`. Fix round 1 restores the member declaration, offset assertion and accesses to `St1eScroll.h`; `line_in_row` remains a local variable and a proposed field name only. No shared header changed. `func_80102D70` uses `rec` instead of `arg0`.

Ten animation names are proposals because the families extend outside the pool. `Stg_anim_start` and `Stg_anim_palette_step` reuse the established names; others describe the command/palette/tile behaviour. The built D_80105C34 table has the five UV helpers in order (`func_80103858`, `func_801038E4`, `func_801039C4`, `func_80103AA4`, `func_80103B84`). The palette comment's old references to D_8011D10C were copied from another overlay and are corrected to this unit's D_80105B0C/0E/10. Readable palette locals name previous/current colour, channels, tick counts and palette range; the update parameter is `rec`. Command stepping retains its existing `a`/`c` identifiers, as explained below.

A trial `a`/`c` -> `anim`/`cmd` rename in `func_801036AC` exposed extentlint's conservative warning for its existing `u8 hi << 8`. This shift is bounded by 255 * 256 = 65280 and is defined on the PS1/PC int widths, but adding the suggested cast is outside this naming-only scope. The trial body was restored verbatim; the proposal/comment remains, and the report records this deferred local cleanup.

Completed audit: 103 C definitions (75 in text.c, 28 in text_80102AFC.c), five function renames, one data rename and eighteen function proposals (including the two prior FUNCTIONAL proposals retained here). All other function names remain because their owning actor/clip/table meaning is unresolved or their FUNCTIONAL tier lacks a dedicated st1e fixture. Good existing comments and role names were retained. Two local-name trials were restored to respect the no-expression-change brief (`func_801005B0` casts; `func_801036AC` conservative shift lint). No shared header or claim row changed, and Stg_entry_setup's body is verbatim unchanged.

`tools/rename.py` handled all six actual symbols, including PC consumers. Both PC native-data/lint YAML files were checked and had no affected st1e keys; no manual acknowledgement edits were needed. The scoped token audit confirms that all retained source changes are identifiers/comments, and both fixture bodies are unchanged. No local PC suite or farm job was run; wave-level Astra review and suites belong to the orchestrator.

Final name evidence check: `func_8002DC84` selects pair `a3` of node sublist `a2`; the constants 4..7 in the five byte-sequence handlers are pair indices. Their proposals/comments therefore use `Stg_step_node_pair4_cycle` and `Stg_step_node_pair4_sequence` through `Stg_step_node_pair7_sequence`; the spawner is proposed as `Stg_spawn_node_animators`. This avoids assigning an unproved sprite/tile identity to these packed tables. Only comments and name-table evidence changed.

### Fix round 1

Finding 1: restored `St1eScroll.h` in its declaration, offset assertion and all five member accesses. The local `line_in_row` stays. Proposed field name: `St1eScroll.line_in_row` at +0x06, the within-row line counter read/reset/advanced by `func_80102FD8`; it is not applied. Layout and expressions are unchanged.

Finding 2: restored the original seven-line `func_80101158` comment, retaining every state condition, the 30-frame countdown and the request details. Only `func_80101078` became `Stg_start_scene_script` and `0x15 (unread)` became `0x15 (the requested stage)`, as identified by `stgreq_ids.h`. The proposed name and caller boundary have a separate two-line comment.

Finding 3: rebuilt all ten migrated rows as four-cell rows, with uniquely linked, complete original Source text above. The st03 orphan fragment was removed from the table and its missing tail restored in the log, including escaped `f00 \|= 3`. All other migrated rows were checked; none contained another inner pipe. The report enumerates all ten migrations and all naming-table rows changed in this lane.

## Archived names4 wrapper and dispatcher notes

Moved verbatim from naming.md to keep its names table below 512 KiB.

### The names4 one-call pool-release wrappers (m7-names4 r1, 2026-10-27): names kept

206 functions in 90 files of `src/ovl/st00`-`st1e` and the support overlays have one shape: a stage-record parameter handed unchanged to one of six of the seven pool-slot callees of `src/main/game_80031618.c` (`func_80031824`, `func_8003187C`, `func_800318D8`, `func_80031988`, `func_800319F4`, `func_80031A4C`; the seventh, `func_80031930`, has no one-call wrapper among them), which marks the record's slot for deferred release (it sets a pending bit, masked by the pool's in-use word, and leaves the in-use bit set; `func_80031AA4` later clears the in-use bits of the pending words, so no allocation in between can reuse the slot) and clears the record's first byte. Every copy got one comment that names the pool its callee serves, and the parameter is `rec` (the `u8 *arg0` local copy of the old form is gone; the cast is at the call). No function got a name: the seven callees stay `func_` (the paragraph above) and a wrapper named after an unnamed callee would add nothing, so the wrappers stay `func_` too.

Left out on purpose: 27 wrappers whose function another lane (lane4, farmhits, decomp, sw29int) changes in the same hunk range (found by hunk proximity per function, not per file), 15 wrappers whose callee is an overlay-local `func_` (not one of the seven), and 24 wrappers of a different shape (extra call, extra argument, other return). They are candidates for a later family pass.

### The names4 stage-record state-dispatch stubs (m7-names4 r1, 2026-10-27): names kept

219 functions in 89 files of `src/ovl/st00`-`st1e` and the support overlays have one shape: the stage record is the only parameter, and the function calls the handler that a per-overlay table (`D_xxxxxxxx`, a different table in each overlay) holds at the record's state byte `f08` (offset 0x08), with the record as the handler's argument. Every copy got one comment saying so, and the parameter is `obj` (direct call) or `hdr` (header-typed parameter, with the `StgRec *obj` cast as the first local, or the cast inline where the old form had it). The table's own name is kept per copy because it is a different table in each overlay. No function got a name: the handlers are the per-overlay state functions (the names4 stage-object families above name three of them), so the dispatcher has no honest shared name, and `func_` stays.

Left out on purpose: 14 dispatchers whose function another lane changes in the same hunk range (hunk proximity per function), 2 whose body did not match the form (`StgAnim` variants), 2 with a different layout (blank line, extra statement) and 2 that already carried a comment.

### The names4 stage-record dispatch stubs on `state`, `sub.cnt` and `f09` (m7-names4 r1, 2026-10-27): names kept

Three more families of the same shape as the `f08` dispatchers above, differing only in the byte of the stage record that selects the handler from the per-overlay table: 105 copies on `state` (offset 0x0A), 90 on `sub.cnt` (offset 0x34B, the counter in the sub-record at 0x348) and 44 on `f09` (offset 0x09), in 50 files. Each family got one comment naming its selector byte, and the parameter is `obj` (`hdr` where the parameter is header-typed and `obj` is the cast local). The table names stay per copy and no function got a name: as with the `f08` family, the dispatcher has no honest shared name, and `func_` stays.

Left out on purpose: 4 `f09` dispatchers in `st16/text_80100F68.c` that `sw29int` changes in the same hunk range, 1 `f09` variant with three record arguments (`StgFnRec3`) and 5 `state` copies in `st00/text_8010A9C8.c` that already carried an accurate comment.

### The names4 countdown and once-only spawn stubs (m7-names4 r1, 2026-10-27): names kept

Two more overlay families. 54 copies decrement the halfword at offset 0x350 of a stage record and set its state byte (offset 0x0A) to 1 when it reaches zero (`obj`; the 48 copies that read the record as bytes keep their `PS1-layout` comment, `hdr` is the typed parameter); 44 copies run once per record: while the byte `f04` (offset 0x04) is 0 they spawn the objects of a spawn list with `func_8001DF10` (the spawn-list loop, `docs/hard-m7-sweep64.md`) and set `f04` to 0xFF. Both comments say what the stub does and which record fields it touches; no function got a name, because what the countdown waits for and what each list spawns is different in every copy, and `func_` stays.

Left out on purpose: 5 once-only spawn stubs in `st0c/text.c` that `lane4` changes in the same hunk range and 1 `TitleCtl` variant in `st13/text.c` (it names the field `state`, a different record).

### The names4 stage-record dispatch stubs on `f04` (m7-names4 r1, 2026-10-27): names kept

One more dispatcher family, 27 copies in 19 overlay files: the handler comes from the per-overlay table at the stage record's byte `f04` (offset 0x04). Same comment and `obj` parameter as the `f08`, `state`, `sub.cnt` and `f09` dispatchers above; no function got a name, because the dispatcher has no honest shared name, and `func_` stays.

Left out on purpose: 6 copies that `lane4` or `sw29int` change in the same hunk range (for example `func_80100DC0` in `st1a/text.c`), 4 that are not MATCHING yet, and 1 in `st07/text.c` that already carried a comment. The 3 copies in `src/main/game_800485E4.c` were commented by an earlier pass.


## m7-solsw93 r1

Naming-only audit of all 26 finished functions in shl_0a through shl_0d.
Types, expressions, statement order and tiers are preserved. No shared header edits.

- `shl_0a`: 5 functions audited; 1 function name and `Shl_shell_widths` named. 3 proposed function names; dispatcher family kept unnamed. D12 in the untouched flight body defers it and renames of its callees.
- `shl_0b`: 7 functions audited; 5 function names and `Shl_ending_effect_variants` named. 0 proposed function names; dispatcher family kept unnamed. Existing `Shl_update_timed_effect` comment/locals retained; corrected grounded-state timer description.
- `shl_0c`: 6 functions audited; 1 function name and `Shl_record_bearing_half_angles` named. 4 proposed function names; dispatcher family kept unnamed. Existing update/contact plain-form findings defer their names and affected callee/family names.
- `shl_0d`: 8 functions audited; 2 function names landed. 5 proposed function names and proposed data name `Shl_beam_widths`; dispatcher family kept unnamed. Both tested FUNCTIONAL functions retain their symbols and receive proposals/readable locals; shared gate proposal agrees with shl_0c. A final extent finding on the initializer player row defers its name, transform-callee name and width-table name; the initializer body stays exactly at base.

### Fix round 1

Restored the existing base descriptions throughout all four pool files, retaining
renamed C references and the grounded-timer correction. Proposal/defer notes and
NEEDED figures remain additive. Audited all 205 original comment blocks
(42/64/44/55 by file) and prose occurrences for all 58 effective local renames;
English words such as from, at and a retain their ordinary meanings. This round
changes comments only; the nine function names, three data names and proposals
are unchanged.

## m7-solsw89 r1

Naming-only pass over all 143 st07/text definitions: 132 MATCHING and 11 FUNCTIONAL. Existing protected bodies and expression structure are preserved. Body-sensitive sites retain their old identifiers and proposed names under the orchestrator's skip ruling; the deferred extent/formlint patches are not applied. Cross-pool families and renames reaching historical documents, claims or foreign comments remain proposals.

Per the orchestrator's size-cap ruling, full names-table rows are recorded here for relocation at merge. The five concise rows from the earlier naming commit are collected in this same full table. `docs/naming.md` is restored to its range-base content, with no task rows added there.

### Names table rows (to move into docs/naming.md at merge)

| Address | Name | Kind | Source |
|---|---|---|---|
| `st07 0x80100048` | `Stg_set_dispatch_tables` | func | The function installs six stage dispatch table addresses at scratchpad +0x58 through +0x6C. The name is proposed in m7-solsw89 r1 (formerly func_80100048). Family copies lie outside the pool. |
| `st07 0x8010020C` | `Stg_clear_entry_counter` | func | The function clears D_800989FC after Stg_entry_setup finishes draw setup. The name is proposed in m7-solsw89 r1 (formerly func_8010020C). The rename would change protected Stg_entry_setup body and external PC harness. |
| `st07 0x8010021C` | `Title_dispatch_entry` | func | The function dispatches D_80105B40[stage][entry] on D_800989F8. The name is proposed in m7-solsw89 r1 (formerly func_8010021C). Family copies lie outside the pool. |
| `st07 0x80100270` | `Title_play_flagged_sound` | func | With mask 0x80 in D_800C1B92, state zero plays sound 0xA and advances. Its callers and family copies are confined to the pool, so tools/rename.py applied the rename in m7-solsw89 r1 (formerly func_80100270). |
| `st07 0x801002CC` | `Title_play_stage_sound` | func | When the state is zero, the function plays sound 0x24 for stage 6, otherwise 0x16, then advances. Its callers and family copies are confined to the pool, so tools/rename.py applied the rename in m7-solsw89 r1 (formerly func_801002CC). |
| `st07 0x80100330` | `Title_dispatch_state` | func | The function dispatches D_80105B80 by the controller state. The name is proposed in m7-solsw89 r1 (formerly func_80100330). Family copies lie outside the pool. |
| `st07 0x8010036C` | `Title_step_intro_load` | func | The function initializes title records and scripts, loads CD request 0x20000005, then advances after 30 callback frames. The name is proposed in m7-solsw89 r1 (formerly func_8010036C). The rename requires claims rows and historical logs outside this task scope. |
| `st07 0x80100598` | `Title_wait_intro_confirm` | func | The function runs the title callback while waiting for fade completion and confirmation, then selects state 2. The name is proposed in m7-solsw89 r1 (formerly func_80100598). The required formlint caching of c->f0A is an expression rewrite outside the naming-only task. |
| `st07 0x801006D8` | `Title_handoff_game_task` | func | The function waits for the fade, stops CD playback and starts func_80013420 after clearing the title flags. The name is proposed in m7-solsw89 r1 (formerly func_801006D8). The rename reaches a comment in src/ovl/st01/text.c outside the pool. |
| `st07 0x801007E0` | `Title_step_record_hide` | func | The function clears title records 2, 4, 5 and 6 at frame 0xDE and advances D_80108C0C. Its callers and family copies are confined to the pool, so tools/rename.py applied the rename in m7-solsw89 r1 (formerly func_801007E0). |
| `st07 0x80100834` | `Title_set_record_modes` | func | When the counter is zero, the function clears record 0 and selects mode 3 for title records 1, 3 and 7. Its callers and family copies are confined to the pool, so tools/rename.py applied the rename in m7-solsw89 r1 (formerly func_80100834). |
| `st07 0x8010086C` | `Title_spawn_four_effects` | func | The function clears two title records at counter zero; at frame 0x82 allocates four kind-1 effects with staggered positions. Its callers and family copies are confined to the pool, so tools/rename.py applied the rename in m7-solsw89 r1 (formerly func_8010086C). |
| `st07 0x80100944` | `Title_load_record_group_1` | func | When the counter is zero, the function releases the linked object, loads three D_80105BA0 records and resets entry control to 1. Its callers and family copies are confined to the pool, so tools/rename.py applied the rename in m7-solsw89 r1 (formerly func_80100944). |
| `st07 0x801009B8` | `Title_load_record_group_2` | func | When the counter is zero, the function releases linked objects and effect slots, loads D_80105BDC; frame 0x82 spawns two effects. Its callers and family copies are confined to the pool, so tools/rename.py applied the rename in m7-solsw89 r1 (formerly func_801009B8). |
| `st07 0x80100B14` | `Title_load_record_group_3` | func | When the counter is zero, the function releases three linked objects, loads five D_80105C18 records and resets entry control to 3. Its callers and family copies are confined to the pool, so tools/rename.py applied the rename in m7-solsw89 r1 (formerly func_80100B14). |
| `st07 0x80100B98` | `Title_load_record_group_4` | func | When the counter is zero, the function releases five linked objects and effect slots, loads D_80105C7C and resets entry control to 4. Its callers and family copies are confined to the pool, so tools/rename.py applied the rename in m7-solsw89 r1 (formerly func_80100B98). |
| `st07 0x80100C4C` | `Title_load_record_group_5` | func | When the counter is zero, the function releases three linked objects and loads fourteen D_80105CB8 records. Its callers and family copies are confined to the pool, so tools/rename.py applied the rename in m7-solsw89 r1 (formerly func_80100C4C). |
| `st07 0x80100CD4` | `Title_reset_entry_control` | func | The function sets D_800C356F from the argument and resets the D_800C3560 control block, with mode 7 and sentinel bytes. The name is proposed in m7-solsw89 r1 (formerly func_80100CD4). Family copies lie outside the pool. |
| `st07 0x80100D38` | `Title_reset_entry_control` | func | The function resets the same D_800C3560 control block as func_80100CD4; func_80101678 has the identical body. The name is proposed in m7-solsw89 r1 (formerly func_80100D38). Family copies lie outside the pool. |
| `st07 0x80100D9C` | `Title_enable_scene_7_actors` | func | When the counter is zero, the function resets entry control to 7, enables linked actors with distinct modes and sets title record positions. Its callers and family copies are confined to the pool, so tools/rename.py applied the rename in m7-solsw89 r1 (formerly func_80100D9C). |
| `st07 0x80100ED0` | `Title_disable_scene_actors` | func | When the counter is zero, the function resets entry control to 5 and clears mask 0x02 on the linked object and mask 0x03 on five title records. The name is proposed in m7-solsw89 r1 (formerly func_80100ED0). The rename reaches out-of-scope files: docs/hard-m7-families10.md, docs/hard-m7-stagefam6.md. |
| `st07 0x80100F8C` | `Title_step_scene_6_effects` | func | The function initializes scene-6 linked actor modes and five effects, then changes linked actor controls at frames 0x1E and 0x5A. The name is proposed in m7-solsw89 r1 (formerly func_80100F8C). Extentlint finds word views over the f44/f48 halfwords; repairing them requires body edits outside this naming-only task. |
| `st07 0x8010117C` | `Title_step_fx_modes_2_3` | func | The function sets the linked f28 effect mode to 2 at frame zero and 3 at frame 0x96, clearing its substate. Its callers and family copies are confined to the pool, so tools/rename.py applied the rename in m7-solsw89 r1 (formerly func_8010117C). |
| `st07 0x801011C4` | `Title_step_linked_actor_cues` | func | The function changes linked actor modes or states at frames zero, 0xA, 0x3C and 0x41. Its callers and family copies are confined to the pool, so tools/rename.py applied the rename in m7-solsw89 r1 (formerly func_801011C4). |
| `st07 0x80101258` | `Title_step_fx_modes_4_5` | func | The function sets the linked f28 effect mode to 4 at frame zero and 5 at frame 0x3C, clearing its substate. Its callers and family copies are confined to the pool, so tools/rename.py applied the rename in m7-solsw89 r1 (formerly func_80101258). |
| `st07 0x801012A0` | `Title_step_linked_effect_targets` | func | The function changes linked object controls and effect target coordinates at frames zero, 0x1E, 0x28 and 0x3C. The name is proposed in m7-solsw89 r1 (formerly func_801012A0). Extentlint finds word views over the f44/f48 halfwords; repairing them requires body edits outside this naming-only task. |
| `st07 0x8010136C` | `Title_load_scene_records` | func | The function loads ten D_80106164 records and installs camera script D_8010622C and callback D_80106354. Its callers and family copies are confined to the pool, so tools/rename.py applied the rename in m7-solsw89 r1 (formerly func_8010136C). |
| `st07 0x801013F0` | `Title_step_callback` | func | The function calls callback word 1 at fA4 unless the descriptor byte f08 is 0xFF. The name is proposed in m7-solsw89 r1 (formerly func_801013F0). Family copies lie outside the pool. |
| `st07 0x80101430` | `Title_step_scene_19_exit` | func | The function loads CD request 0x20000008, runs the scene callbacks, restores player control and sets scene flag 0x19. The name is proposed in m7-solsw89 r1 (formerly func_80101430). The rename reaches out-of-scope files: docs/hard-m7-devsweep2.md. |
| `st07 0x80101678` | `Title_reset_entry_control` | func | The function resets the D_800C3560 control block exactly as func_80100D38. The name is proposed in m7-solsw89 r1 (formerly func_80101678). Family copies lie outside the pool. |
| `st07 0x801016DC` | `Title_enable_scene_7_uniform_actors` | func | When the counter is zero, the function enables linked actors in mode 1 and sets the same title record positions as func_80100D9C. Its callers and family copies are confined to the pool, so tools/rename.py applied the rename in m7-solsw89 r1 (formerly func_801016DC). |
| `st07 0x80101810` | `Title_disable_scene_actors_alt` | func | The function clears the linked active flag and five title record mode masks, as func_80100ED0, through its local reset helper. The name is proposed in m7-solsw89 r1 (formerly func_80101810). The rename reaches out-of-scope files: docs/hard-m7-stagefam6.md. |
| `st07 0x801018CC` | `Title_start_scene_6_actors` | func | When the counter is zero, the function enables eight linked records, starts actor modes 6 and 2 and spawns five effects. Its callers and family copies are confined to the pool, so tools/rename.py applied the rename in m7-solsw89 r1 (formerly func_801018CC). |
| `st07 0x80101A54` | `Title_step_fx_mode_7` | func | The function clears the linked f28 effect control at counter zero and selects mode 7 at frame 0x50. Its callers and family copies are confined to the pool, so tools/rename.py applied the rename in m7-solsw89 r1 (formerly func_80101A54). |
| `st07 0x80101A98` | `Title_step_actor_modes_3_4` | func | The function clears the f2C object control at counter zero and selects modes 3 and 4 at frames 0x1E and 0x140. Its callers and family copies are confined to the pool, so tools/rename.py applied the rename in m7-solsw89 r1 (formerly func_80101A98). |
| `st07 0x80101AFC` | `Title_step_linked_actor_control` | func | The function coordinates f28 and f2C actor controls using frame cues and the byte reached through the f2C actor f98. Its callers and family copies are confined to the pool, so tools/rename.py applied the rename in m7-solsw89 r1 (formerly func_80101AFC). |
| `st07 0x80101BB8` | `Title_start_fx_mode_6` | func | When the counter is zero, the function sets the f2C effect mode to 6 and clears its substate. Its callers and family copies are confined to the pool, so tools/rename.py applied the rename in m7-solsw89 r1 (formerly func_80101BB8). |
| `st07 0x80101BE0` | `Title_start_fx_mode_9` | func | When the counter is zero, the function sets the f28 effect mode to 9 and clears its substate. Its callers and family copies are confined to the pool, so tools/rename.py applied the rename in m7-solsw89 r1 (formerly func_80101BE0). |
| `st07 0x80101C08` | `Title_start_fx_mode_10` | func | When the counter is zero, the function sets the f28 effect mode to 10 and clears its substate. Its callers and family copies are confined to the pool, so tools/rename.py applied the rename in m7-solsw89 r1 (formerly func_80101C08). |
| `st07 0x80101C30` | `Title_step_actor_mode_7_group` | func | The function starts linked actor controls and headings, then switches group members to mode 7 at timed frame cues. The name is proposed in m7-solsw89 r1 (formerly func_80101C30). Extentlint finds a word view over the f44 halfword; repairing it requires a body edit outside this naming-only task. |
| `st07 0x80101D5C` | `Title_load_scene_records_alt` | func | The function loads ten D_80106394 records and installs camera script D_80106448 and callback D_801065E4. Its callers and family copies are confined to the pool, so tools/rename.py applied the rename in m7-solsw89 r1 (formerly func_80101D5C). |
| `st07 0x80101DE0` | `Title_step_callback` | func | The function calls callback word 1 at fA4 unless f08 is 0xFF, as func_801013F0. The name is proposed in m7-solsw89 r1 (formerly func_80101DE0). Family copies lie outside the pool. |
| `st07 0x80101E20` | `Title_step_scene_54_exit` | func | The function loads CD request 0x20000011, runs the scene callbacks, restores player control and sets scene flag 0x54. Its callers and family copies are confined to the pool, so tools/rename.py applied the rename in m7-solsw89 r1 (formerly func_80101E20). |
| `st07 0x8010205C` | `Stg_dispatch_scene_actor` | func | The function initializes through func_8010212C, preserves motion and dispatches D_8010663C by f0C; main reaches it through ObjCall. The name is proposed in m7-solsw89 r1 (formerly func_8010205C). Main object loops call this handler through ObjCall. |
| `st07 0x8010212C` | `Stg_init_scene_actor` | func | The function initializes actor scale, colour and ground-relative position before func_8010205C dispatches it. The name is proposed in m7-solsw89 r1 (formerly func_8010212C). The function is FUNCTIONAL, so its symbol remains unchanged. |
| `st07 0x801021DC` | `Stg_step_selected_animation` | func | The function starts animation f0D on first f09 step, then advances it through func_80032488. Its callers and family copies are confined to the pool, so tools/rename.py applied the rename in m7-solsw89 r1 (formerly func_801021DC). |
| `st07 0x80102238` | `Stg_step_scaled_actor_radius` | func | The function steps animation f0D and calls func_8002C8CC with radius 0x50 for scale 0x400, otherwise 0x28. Its callers and family copies are confined to the pool, so tools/rename.py applied the rename in m7-solsw89 r1 (formerly func_80102238). |
| `st07 0x801022B8` | `Stg_step_scene_actor_path` | func | The function moves along two segments selected by D_800C4C58, then advances animation and applies radius 0x28. Its callers and family copies are confined to the pool, so tools/rename.py applied the rename in m7-solsw89 r1 (formerly func_801022B8). |
| `st07 0x8010239C` | `Stg_step_actor_motion_80` | func | The function applies func_8002FEA4 with 0x80, then advances animation f0D and applies radius 0x28. Its callers and family copies are confined to the pool, so tools/rename.py applied the rename in m7-solsw89 r1 (formerly func_8010239C). |
| `st07 0x8010241C` | `Stg_step_large_actor_path` | func | The function moves diagonally then along z according to D_800C4C58, advances animation and applies radius 0x50. Its callers and family copies are confined to the pool, so tools/rename.py applied the rename in m7-solsw89 r1 (formerly func_8010241C). |
| `st07 0x80102500` | `Stg_step_delayed_actor_motion` | func | After the scene counter passes 0x4B, the function applies func_8002FEA4 with 0x100, then advances animation and applies radius 0x50. Its callers and family copies are confined to the pool, so tools/rename.py applied the rename in m7-solsw89 r1 (formerly func_80102500). |
| `st07 0x80102590` | `Stg_step_scene_actor_animation` | func | The function uses scene frame ranges to apply motion 0x80 and animation 0x13 at frame 0x7D, then applies radius 0x28. Its callers and family copies are confined to the pool, so tools/rename.py applied the rename in m7-solsw89 r1 (formerly func_80102590). |
| `st07 0x80102678` | `Stg_step_actor_motion_40` | func | The function applies func_8002FEA4 with 0x40, advances animation f0D and applies radius 0x28. Its callers and family copies are confined to the pool, so tools/rename.py applied the rename in m7-solsw89 r1 (formerly func_80102678). |
| `st07 0x801026F8` | `Stg_init_animated_actor` | func | The function initializes model and animation zero, scale and colour, advances f08 and calls func_80102A24. The name is proposed in m7-solsw89 r1 (formerly func_801026F8). The function is FUNCTIONAL, so its symbol remains unchanged. |
| `st07 0x80102760` | `Stg_start_anim_0` | func | When the state is zero, the function starts animation 0 through func_800322A8 and advances state. Later calls do nothing. The name is proposed in m7-solsw89 r1 (formerly func_80102760). Family copies lie outside the pool. |
| `st07 0x801027AC` | `Stg_start_anim_1` | func | When the state is zero, the function starts animation 1 through func_800322A8 and advances state. Later calls do nothing. The name is proposed in m7-solsw89 r1 (formerly func_801027AC). Family copies lie outside the pool. |
| `st07 0x801027F8` | `Stg_start_anim_2` | func | When the state is zero, the function starts animation 2 through func_800322A8 and advances state. The function also sets f110 and f100. Its callers and family copies are confined to the pool, so tools/rename.py applied the rename in m7-solsw89 r1 (formerly func_801027F8). |
| `st07 0x80102854` | `Stg_start_anim_3` | func | When the state is zero, the function starts animation 3 through func_800322A8 and advances state. The function also sets f110. Its callers and family copies are confined to the pool, so tools/rename.py applied the rename in m7-solsw89 r1 (formerly func_80102854). |
| `st07 0x801028A8` | `Stg_start_anim_4` | func | When the state is zero, the function starts animation 4 through func_800322A8 and advances state. Later calls do nothing. The name is proposed in m7-solsw89 r1 (formerly func_801028A8). Family copies lie outside the pool. |
| `st07 0x801028F4` | `Stg_start_anim_5` | func | When the state is zero, the function starts animation 5 through func_800322A8 and advances state. Later calls do nothing. The name is proposed in m7-solsw89 r1 (formerly func_801028F4). Family copies lie outside the pool. |
| `st07 0x80102940` | `Stg_start_anim_6` | func | When the state is zero, the function starts animation 6 through func_800322A8 and advances state. Later calls do nothing. The name is proposed in m7-solsw89 r1 (formerly func_80102940). Family copies lie outside the pool. |
| `st07 0x8010298C` | `Stg_start_anim_7` | func | When the state is zero, the function starts animation 7 through func_800322A8 and advances state. Later calls do nothing. The name is proposed in m7-solsw89 r1 (formerly func_8010298C). Family copies lie outside the pool. |
| `st07 0x801029D8` | `Stg_start_anim_8` | func | When the state is zero, the function starts animation 8 through func_800322A8 and advances state. Later calls do nothing. The name is proposed in m7-solsw89 r1 (formerly func_801029D8). Family copies lie outside the pool. |
| `st07 0x80102A24` | `Stg_step_optional_actor_animation` | func | The function dispatches D_801066A0 by f09, rounds fixed-point coordinates into position halfwords and advances animation only when f0C is zero. Its callers and family copies are confined to the pool, so tools/rename.py applied the rename in m7-solsw89 r1 (formerly func_80102A24). |
| `st07 0x80102A90` | `Stg_release_actor_slot` | func | The function releases a 0x3C0 actor slot through func_80031824. The name is proposed in m7-solsw89 r1 (formerly func_80102A90). Family copies lie outside the pool. |
| `st07 0x80102AB0` | `Stg_dispatch_actor_state` | func | The function dispatches D_801066C4 by f08 on a main object-loop callback. The name is proposed in m7-solsw89 r1 (formerly func_80102AB0). Family copies lie outside the pool. |
| `st07 0x80102AEC` | `Stg_dispatch_actor_kind` | func | The function dispatches D_801066D0 by f03 on a main object-loop callback. The name is proposed in m7-solsw89 r1 (formerly func_80102AEC). Family copies lie outside the pool. |
| `st07 0x80102B28` | `Stg_step_actor_motion_snapshot` | func | The function initializes the model and animation once, then copies position, fixed position and rotation before advancing animation. The name is proposed in m7-solsw89 r1 (formerly func_80102B28). The function is FUNCTIONAL, so its symbol remains unchanged. |
| `st07 0x80102C18` | `Stg_init_animated_actor` | func | The function initializes model, animation zero, scale and colour, advances f08 and calls func_80102CCC. The name is proposed in m7-solsw89 r1 (formerly func_80102C18). The function is FUNCTIONAL, so its symbol remains unchanged. |
| `st07 0x80102C80` | `Stg_start_anim_0` | func | When the state is zero, the function starts animation 0 through func_800322A8 and advances state. Later calls do nothing. The name is proposed in m7-solsw89 r1 (formerly func_80102C80). Family copies lie outside the pool. |
| `st07 0x80102CCC` | `Stg_step_actor_animation` | func | The function dispatches D_801066D4 by f09, rounds fixed-point coordinates into position halfwords and advances animation unconditionally. The name is proposed in m7-solsw89 r1 (formerly func_80102CCC). Family copies lie outside the pool. |
| `st07 0x80102D28` | `Stg_release_large_actor_slot` | func | The function releases a 0x5A4 actor slot through func_8003187C. The name is proposed in m7-solsw89 r1 (formerly func_80102D28). Family copies lie outside the pool. |
| `st07 0x80102D48` | `Stg_dispatch_actor_state` | func | The function dispatches D_801066D8 by f08 on a main object-loop callback. The name is proposed in m7-solsw89 r1 (formerly func_80102D48). Family copies lie outside the pool. |
| `st07 0x80102D84` | `Stg_step_grounded_actor_anim_13` | func | The function initializes the grounded actor with animation 0x13, then preserves motion and advances animation; applies radius 0x30. The name is proposed in m7-solsw89 r1 (formerly func_80102D84). The function is FUNCTIONAL, so its symbol remains unchanged. |
| `st07 0x80102EA8` | `Stg_step_grounded_actor_anim_0` | func | The function initializes the grounded actor with animation zero, then preserves motion and advances animation; applies radius 0x30. The name is proposed in m7-solsw89 r1 (formerly func_80102EA8). The function is FUNCTIONAL, so its symbol remains unchanged. |
| `st07 0x80102FCC` | `Stg_init_animated_actor` | func | The function initializes model, animation zero, scale and colour, advances f08 and calls func_80103080. The name is proposed in m7-solsw89 r1 (formerly func_80102FCC). The function is FUNCTIONAL, so its symbol remains unchanged. |
| `st07 0x80103034` | `Stg_start_anim_0` | func | When the state is zero, the function starts animation 0 through func_800322A8 and advances state. Later calls do nothing. The name is proposed in m7-solsw89 r1 (formerly func_80103034). Family copies lie outside the pool. |
| `st07 0x80103080` | `Stg_step_actor_animation` | func | The function dispatches D_801066E4 by f09, rounds fixed-point coordinates into position halfwords and advances animation unconditionally. The name is proposed in m7-solsw89 r1 (formerly func_80103080). Family copies lie outside the pool. |
| `st07 0x801030DC` | `Stg_release_large_actor_slot` | func | The function releases a 0x5A4 actor slot through func_8003187C. The name is proposed in m7-solsw89 r1 (formerly func_801030DC). Family copies lie outside the pool. |
| `st07 0x801030FC` | `Stg_dispatch_actor_state` | func | The function dispatches D_801066E8 by f08 on a main object-loop callback. The name is proposed in m7-solsw89 r1 (formerly func_801030FC). Family copies lie outside the pool. |
| `st07 0x80103138` | `Stg_restart_track_0F_10` | func | The function clears D_80108C14 and applies the current D_80108C10 command to model entries 0x0F/0x10 through func_8002D320. The name is proposed in m7-solsw89 r1 (formerly func_80103138). Family copies lie outside the pool. |
| `st07 0x80103194` | `Stg_restart_track_11_12` | func | The function clears D_80108C1C and applies the current D_80108C18 command to model entries 0x11/0x12 through func_8002D320. The name is proposed in m7-solsw89 r1 (formerly func_80103194). Family copies lie outside the pool. |
| `st07 0x801031F0` | `Stg_step_timed_tracks` | func | The function steps the two four-byte command streams, following negative duration jumps and advancing completed positive durations. The name is proposed in m7-solsw89 r1 (formerly func_801031F0). Family copies lie outside the pool. |
| `st07 0x80103318` | `Stg_select_scene_tracks` | func | The function matches scene key and counter against two six-byte schedules, selects track scripts and advances both timed tracks. The name is proposed in m7-solsw89 r1 (formerly func_80103318). Family copies lie outside the pool. |
| `st07 0x80103460` | `Stg_init_scene_tracks` | func | The function initializes the model and two schedules chosen by stage 6, advances f08 and calls func_8010377C. The name is proposed in m7-solsw89 r1 (formerly func_80103460). The function is FUNCTIONAL, so its symbol remains unchanged. |
| `st07 0x8010351C` | `Stg_start_anim_0` | func | When the state is zero, the function starts animation 0 through func_800322A8 and advances state. Later calls do nothing. The name is proposed in m7-solsw89 r1 (formerly func_8010351C). Family copies lie outside the pool. |
| `st07 0x80103568` | `Stg_start_anim_1` | func | When the state is zero, the function starts animation 1 through func_800322A8 and advances state. Later calls do nothing. The name is proposed in m7-solsw89 r1 (formerly func_80103568). Family copies lie outside the pool. |
| `st07 0x801035B4` | `Stg_start_anim_1` | func | When the state is zero, the function starts animation 1 through func_800322A8 and advances state. Later calls do nothing. The name is proposed in m7-solsw89 r1 (formerly func_801035B4). Family copies lie outside the pool. |
| `st07 0x80103600` | `Stg_start_anim_2_once` | func | When the state is zero, the function starts animation 2 through func_800322A8 and advances state. Later calls do nothing. The name is proposed in m7-solsw89 r1 (formerly func_80103600). Family copies lie outside the pool. |
| `st07 0x8010364C` | `Stg_start_anim_3_once` | func | When the state is zero, the function starts animation 3 through func_800322A8 and advances state. Later calls do nothing. The name is proposed in m7-solsw89 r1 (formerly func_8010364C). Family copies lie outside the pool. |
| `st07 0x80103698` | `Stg_start_anim_4` | func | When the state is zero, the function starts animation 4 through func_800322A8 and advances state. Later calls do nothing. The name is proposed in m7-solsw89 r1 (formerly func_80103698). Family copies lie outside the pool. |
| `st07 0x801036E4` | `Stg_start_anim_5` | func | When the state is zero, the function starts animation 5 through func_800322A8 and advances state. Later calls do nothing. The name is proposed in m7-solsw89 r1 (formerly func_801036E4). Family copies lie outside the pool. |
| `st07 0x80103730` | `Stg_start_anim_6` | func | When the state is zero, the function starts animation 6 through func_800322A8 and advances state. Later calls do nothing. The name is proposed in m7-solsw89 r1 (formerly func_80103730). Family copies lie outside the pool. |
| `st07 0x8010377C` | `Stg_step_scheduled_actor` | func | The function dispatches D_801068E8 by f09, rounds fixed-point coordinates into position halfwords, optionally advances animation and calls the scene-track selector. Its callers and family copies are confined to the pool, so tools/rename.py applied the rename in m7-solsw89 r1 (formerly func_8010377C). |
| `st07 0x801037F0` | `Stg_release_large_actor_slot` | func | The function releases a 0x5A4 actor slot through func_8003187C. The name is proposed in m7-solsw89 r1 (formerly func_801037F0). Family copies lie outside the pool. |
| `st07 0x80103810` | `Stg_dispatch_actor_state` | func | The function dispatches D_80106908 by f08 on a main object-loop callback. The name is proposed in m7-solsw89 r1 (formerly func_80103810). Family copies lie outside the pool. |
| `st07 0x8010384C` | `Stg_step_scripted_actor` | func | The function initializes a grounded actor and two byte scripts, changes script selection at scene cues and steps the scripts each frame. The name is proposed in m7-solsw89 r1 (formerly func_8010384C). The function is FUNCTIONAL, so its symbol remains unchanged. |
| `st07 0x80103A24` | `Stg_reset_byte_scripts` | func | The function resets both StgSeq script indices and previous values, selecting the two script addresses by n; actor argument is unused. Its callers and family copies are confined to the pool, so tools/rename.py applied the rename in m7-solsw89 r1 (formerly func_80103A24). |
| `st07 0x80103A6C` | `Stg_step_byte_scripts` | func | The function steps both byte scripts, obeying hold 0x7E and loop 0x7F, and applies changed values to model-entry pairs 0x10/0x11 and 0x12/0x13. Its callers and family copies are confined to the pool, so tools/rename.py applied the rename in m7-solsw89 r1 (formerly func_80103A6C). |
| `st07 0x80103BB4` | `Stg_restart_track_10_11` | func | The function clears D_80108C2C and applies the current D_80108C28 command to model entries 0x10/0x11 through func_8002D320. The name is proposed in m7-solsw89 r1 (formerly func_80103BB4). Family copies lie outside the pool. |
| `st07 0x80103C10` | `Stg_restart_track_12_13` | func | The function clears D_80108C34 and applies the current D_80108C30 command to model entries 0x12/0x13 through func_8002D320. The name is proposed in m7-solsw89 r1 (formerly func_80103C10). Family copies lie outside the pool. |
| `st07 0x80103C6C` | `Stg_step_timed_tracks` | func | The function steps the D_80108C28 and D_80108C30 four-byte command streams, handling duration jumps and elapsed durations. The name is proposed in m7-solsw89 r1 (formerly func_80103C6C). Family copies lie outside the pool. |
| `st07 0x80103D94` | `Stg_select_scene_tracks` | func | The function selects D_80106A38 and D_80106AC8 scripts from scene-key/counter schedules and advances the timed tracks. The name is proposed in m7-solsw89 r1 (formerly func_80103D94). Family copies lie outside the pool. |
| `st07 0x80103EDC` | `Stg_init_scene_tracks_alt` | func | The function initializes the model and alternate schedules chosen by stage 6, advances f08 and calls func_80104320. The name is proposed in m7-solsw89 r1 (formerly func_80103EDC). The function is FUNCTIONAL, so its symbol remains unchanged. |
| `st07 0x80103F90` | `Stg_start_anim_0` | func | When the state is zero, the function starts animation 0 through func_800322A8 and advances state. Later calls do nothing. The name is proposed in m7-solsw89 r1 (formerly func_80103F90). Family copies lie outside the pool. |
| `st07 0x80103FDC` | `Stg_start_anim_1` | func | When the state is zero, the function starts animation 1 through func_800322A8 and advances state. Later calls do nothing. The name is proposed in m7-solsw89 r1 (formerly func_80103FDC). Family copies lie outside the pool. |
| `st07 0x80104028` | `Stg_start_anim_2_once` | func | When the state is zero, the function starts animation 2 through func_800322A8 and advances state. Later calls do nothing. The name is proposed in m7-solsw89 r1 (formerly func_80104028). Family copies lie outside the pool. |
| `st07 0x80104074` | `Stg_start_anim_3_once` | func | When the state is zero, the function starts animation 3 through func_800322A8 and advances state. Later calls do nothing. The name is proposed in m7-solsw89 r1 (formerly func_80104074). Family copies lie outside the pool. |
| `st07 0x801040C0` | `Stg_start_anim_4` | func | When the state is zero, the function starts animation 4 through func_800322A8 and advances state. Later calls do nothing. The name is proposed in m7-solsw89 r1 (formerly func_801040C0). Family copies lie outside the pool. |
| `st07 0x8010410C` | `Stg_start_anim_5` | func | When the state is zero, the function starts animation 5 through func_800322A8 and advances state. Later calls do nothing. The name is proposed in m7-solsw89 r1 (formerly func_8010410C). Family copies lie outside the pool. |
| `st07 0x80104158` | `Stg_start_anim_1` | func | When the state is zero, the function starts animation 1 through func_800322A8 and advances state. Later calls do nothing. The name is proposed in m7-solsw89 r1 (formerly func_80104158). Family copies lie outside the pool. |
| `st07 0x801041A4` | `Stg_start_anim_2_once` | func | When the state is zero, the function starts animation 2 through func_800322A8 and advances state. Later calls do nothing. The name is proposed in m7-solsw89 r1 (formerly func_801041A4). Family copies lie outside the pool. |
| `st07 0x801041F0` | `Stg_start_anim_3_once` | func | When the state is zero, the function starts animation 3 through func_800322A8 and advances state. Later calls do nothing. The name is proposed in m7-solsw89 r1 (formerly func_801041F0). Family copies lie outside the pool. |
| `st07 0x8010423C` | `Stg_start_anim_4` | func | When the state is zero, the function starts animation 4 through func_800322A8 and advances state. Later calls do nothing. The name is proposed in m7-solsw89 r1 (formerly func_8010423C). Family copies lie outside the pool. |
| `st07 0x80104288` | `Stg_start_anim_5` | func | When the state is zero, the function starts animation 5 through func_800322A8 and advances state. Later calls do nothing. The name is proposed in m7-solsw89 r1 (formerly func_80104288). Family copies lie outside the pool. |
| `st07 0x801042D4` | `Stg_start_anim_6` | func | When the state is zero, the function starts animation 6 through func_800322A8 and advances state. Later calls do nothing. The name is proposed in m7-solsw89 r1 (formerly func_801042D4). Family copies lie outside the pool. |
| `st07 0x80104320` | `Stg_step_scheduled_actor_alt` | func | The function dispatches D_80106BCC by f09, rounds fixed-point coordinates into position halfwords, optionally advances animation and calls the alternate scene-track selector. Its callers and family copies are confined to the pool, so tools/rename.py applied the rename in m7-solsw89 r1 (formerly func_80104320). |
| `st07 0x80104394` | `Stg_release_large_actor_slot` | func | The function releases a 0x5A4 actor slot through func_8003187C. The name is proposed in m7-solsw89 r1 (formerly func_80104394). Family copies lie outside the pool. |
| `st07 0x801043B4` | `Stg_dispatch_actor_state` | func | The function dispatches D_80106BFC by f08 on a main object-loop callback. The name is proposed in m7-solsw89 r1 (formerly func_801043B4). Family copies lie outside the pool. |
| `st07 0x801043F8` | `Stg_step_swaying_transform` | func | The function oscillates f44 through its state machine while advancing f38.x/y, and resets f09 once f38.x reaches 0x181. Its callers and family copies are confined to the pool, so tools/rename.py applied the rename in m7-solsw89 r1 (formerly func_801043F8). |
| `st07 0x80104520` | `Stg_step_transform_angles` | func | The function adds 0x18 and 0x14 to the angle halfwords at offsets 0x0C and 0x0E. The name is proposed in m7-solsw89 r1 (formerly func_80104520). Extentlint finds halfword views over the f0C/f0E bytes; repairing them requires body edits outside this naming-only task. |
| `st07 0x8010453C` | `Stg_step_scaled_transform` | func | The function initializes the model or dispatches D_80106C08, then builds the scaled rotation matrix at offset 0x18. The name is proposed in m7-solsw89 r1 (formerly func_8010453C). Main object loops call this handler through ObjCall. |
| `st07 0x801046A0` | `Stg_dispatch_effect_variant` | func | The function selects D_80106C14 or D_80106C1C by f0D and dispatches by f3; main calls through ObjCall. The name is proposed in m7-solsw89 r1 (formerly func_801046A0). Family copies lie outside the pool. |
| `st07 0x8010470C` | `Stg_emit_expanding_effect` | func | On every eighth call, the function allocates a kind-3 effect at the source position with a 20-frame lifetime. Its callers and family copies are confined to the pool, so tools/rename.py applied the rename in m7-solsw89 r1 (formerly func_8010470C). |
| `st07 0x801047E0` | `Stg_step_expanding_effect` | func | The function mirrors scene mode 1 into mask 0x02, changes position and size while counting down and releases the effect at zero. The name is proposed in m7-solsw89 r1 (formerly func_801047E0). The rename reaches out-of-scope files: docs/claims.md. |
| `st07 0x80104904` | `Stg_emit_fading_effect` | func | On every eighth call, the function allocates a kind-3 effect with x/z jitter and a 32-frame lifetime. Its callers and family copies are confined to the pool, so tools/rename.py applied the rename in m7-solsw89 r1 (formerly func_80104904). |
| `st07 0x801049F4` | `Stg_step_fading_effect` | func | The function mirrors scene mode 3 with a positive counter into mask 0x02, reduces colour and height until releasing the effect. Its callers and family copies are confined to the pool, so tools/rename.py applied the rename in m7-solsw89 r1 (formerly func_801049F4). |
| `st07 0x80104AB4` | `Stg_init_bobbing_effect` | func | The function initializes effect flags, texture, size and fixed-point size accumulator, then calls func_80104B34. The name is proposed in m7-solsw89 r1 (formerly func_80104AB4). The required formlint cast removal is an expression rewrite outside the naming-only task. |
| `st07 0x80104B34` | `Stg_step_bobbing_effect` | func | The function ramps brightness up and down while changing fixed-point height, size and sine-offset x position. The name is proposed in m7-solsw89 r1 (formerly func_80104B34). Its caller func_80104AB4 exposes a required formlint cast removal; that expression rewrite is outside the naming-only task. |
| `st07 0x80104CD4` | `Stg_release_effect_slot` | func | The function releases a 0x48 effect slot through func_80031988. The name is proposed in m7-solsw89 r1 (formerly func_80104CD4). Family copies lie outside the pool. |
| `st07 0x80104CF4` | `Stg_init_effect_delay` | func | The function chooses a 30..37-frame delay in f0D and advances f08. Its callers and family copies are confined to the pool, so tools/rename.py applied the rename in m7-solsw89 r1 (formerly func_80104CF4). |
| `st07 0x80104D34` | `Stg_step_effect_emitter` | func | The function counts down f0D, allocates a linked type-0x0D effect when possible and reloads the 30..37-frame delay. The name is proposed in m7-solsw89 r1 (formerly func_80104D34). The required formlint widening and cast removal are code changes outside the naming-only task. |
| `st07 0x80104DF0` | `Stg_release_effect_slot` | func | The function releases a 0x48 effect slot through func_80031988. The name is proposed in m7-solsw89 r1 (formerly func_80104DF0). Family copies lie outside the pool. |
| `st07 0x80104E10` | `Stg_dispatch_effect_state` | func | The function dispatches D_80106C24 or D_80106C30 by f08 according to f03; main calls through ObjCall. The name is proposed in m7-solsw89 r1 (formerly func_80104E10). Main object loops call this handler through ObjCall. |
| `st07 0x80104E7C` | `Stg_spawn_effect_0D` | func | The function allocates a kind-1 type-0x0D effect at the supplied position, returning NULL when allocation fails. The name is proposed in m7-solsw89 r1 (formerly func_80104E7C). Renaming this helper changes caller func_80100F8C, whose extentlint findings require out-of-scope body edits. |
| `st07 0x80104EF4` | `Stg_dispatch_actor_state` | func | The function dispatches D_80106F04 by f08 on a main object-loop callback. The name is proposed in m7-solsw89 r1 (formerly func_80104EF4). Family copies lie outside the pool. |
| `st07 0x80104F30` | `Stg_anim_start` | func | The function selects the palette script and initial image, steps its command and marks the record initialized. The name is proposed in m7-solsw89 r1 (formerly func_80104F30). Family copies lie outside the pool. |
| `st07 0x80104FCC` | `Stg_anim_update` | func | The function advances the palette animation when its frame counter passes the duration, releases completed records and draws the palette step. The name is proposed in m7-solsw89 r1 (formerly func_80104FCC). Family copies lie outside the pool. |
| `st07 0x80105034` | `Stg_anim_palette_step` | func | The function interpolates five-bit colour channels between palette images, or copies the prior palette in copy mode. The name is proposed in m7-solsw89 r1 (formerly func_80105034). Family copies lie outside the pool. |
| `st07 0x80105228` | `Stg_anim_advance_entry` | func | The function advances, jumps or stops the palette script command and updates the current and previous image addresses. The name is proposed in m7-solsw89 r1 (formerly func_80105228). Family copies lie outside the pool. |

### Skipped (lint needs a body edit)

The old identifiers are retained at the sites below under the orchestrator ruling. `sp` in `func_80100F8C` is reverted. All other permitted identifier renames and comments remain. Body-edit patches are deferred artifacts only and have not been applied or validated.

| Function | Lint and final source line | Deferred patch |
|---|---|---|
| `func_80100598` | `src/ovl/st07/text.c:246`: formlint: caching c->f0A PLAIN MATCHES; old c retained | `.team/m7-solsw89-formlint-deferred.patch` |
| `func_80100F8C` | `src/ovl/st07/text.c:679`: extentlint: word view crosses f44/f48 halfwords; sp local rename reverted | `.team/m7-solsw89-extent-deferred.patch` |
| `func_801012A0` | `src/ovl/st07/text.c:797`: extentlint: word views cross f44/f48 halfwords; old h/o/fx retained | `.team/m7-solsw89-extent-deferred.patch` |
| `func_80101C30` | `src/ovl/st07/text.c:1212`: extentlint: word view crosses f44 halfword; old h/c1/c2 retained | `.team/m7-solsw89-extent-deferred.patch` |
| `func_80104520` | `src/ovl/st07/text.c:2587`: extentlint: halfword views cross f0C/f0E bytes; old r retained | `.team/m7-solsw89-extent-deferred.patch` |
| `func_80104AB4` | `src/ovl/st07/text.c:2789`: formlint: removal of u8 cast PLAIN MATCHES; old h/fx retained | `.team/m7-solsw89-formlint-deferred.patch` |
| `func_80104B34` | `src/ovl/st07/text.c:2789`: caller func_80104AB4: renaming exposes the cast-removal finding; old symbol/locals retained | `.team/m7-solsw89-formlint-deferred.patch` |
| `func_80104D34` | `src/ovl/st07/text.c:2851`: formlint: u8 n -> u32 and reload-cast removal PLAIN MATCHES; old h/fx/n retained | `.team/m7-solsw89-formlint-deferred.patch` |
| `func_80104E7C` | `src/ovl/st07/text.c:679`: caller func_80100F8C: renaming exposes extent findings; old symbol/pos/fx retained | `.team/m7-solsw89-extent-deferred.patch` |

The full pool disposition, family copy inventory, commit SHAs and final validation evidence are in `.team/m7-solsw89-report.md`. No historical documentation, claims, foreign source or shared header is changed. No PC test suite or farm job is run.

Naming-only changes and the body-edit skips are documented in `.team/m7-solsw89-report.md`; no deferred body patch is applied.

### Fix round 1

Restored all 144 missing base comment blocks at their original token positions, preserving the original wording and changing only references to applied identifiers. New notes remain beside the restored comments. The six plain animation-2/3 starter proposals use `Stg_start_anim_2_once` and `Stg_start_anim_3_once`; the applied setup handlers retain their original chosen names. The five coordinate-conversion descriptions now say that the function rounds fixed-point coordinates into position halfwords. All 140 Source cells contain full evidence sentences and escape literal pipes. An audit confirmed that all 904 member tokens and every executable token are unchanged by this fix.

## m7-solsw98 r1

All 23 assigned FUNCTIONAL functions were scored and history-screened. The
initial six forms and resumed 108 forms across 14 functions produced no
promotion: 0 promoted / 14 fresh misses / 9 excluded without fresh forms.
No production function, global, field, local, comment or fixture changed.
Existing names and proposals remain; no new naming pass, [sym] commit or
names-table row is due. The ranked dispositions, refused-form screening and
all fresh measurements are in `docs/hard-m7-solsw98.md`.

## m7-solsw90 r1

Naming-only pass over st16 text units and st18 text.c from 897f4a11d.

- st16/text.c: transition modes 0x31/0x32 and request code 0x10 named through tools/rename.py; all users lie in the pool. Request 0x0A stays a proposal because its caller func_80100A7C is frozen by the brief.
- st18/text.c: named transition mode 0x30, the five-tick emitter and its spawner, and animation 0x1B-to-0x15 / 0x16 phase handlers. Main actor_anim.c confirms func_800322A8 selects an animation and entry. Radius evidence: spawn saves the low f28 halfword; the emitter copies it into child f40 and func_80100318 uses that radial base. All six have no masked family in the refreshed census. Historical claims rows were left unchanged. Other-unit address-name mentions (st1b header and pc-card-t9) are unrelated.
- st18 object-table slot 5: named both vertex-script addresses, tick counters and scene-trigger cursors. func_80100878 reads signed duration at script +2; func_801009A0 matches the six-byte scene entries and selects scripts; func_801012D8 is object-table slot 5. Only game users are in text.c; the existing init fixture follows the two schedule names. Interpolation words identify vertex pairs 0x110010 and 0x130012 (pairs 0x10 and 0x12).

- `st16:func_8010009C` -> proposed `Stg_install_object_tables`: installs the six object-table addresses in scratchpad 0x58..0x6C and clears D_800B5320; deferred for other overlay copies.
- `st16:func_80100280` -> proposed `Stg_dispatch_entry`: selects the stage/entry table by D_800C1B62/D_800C1B61 and dispatches D_800989F8; deferred for other overlay copies.
- `st16:func_80100668` -> proposed `Stg_dispatch_active_step`: dispatches word 1 of the table at fA4 when f08 is not 0xFF; deferred for other overlay copies.
- `st16:func_80100C44` -> proposed `Stg_dispatch_active_step`: dispatches word 1 of the table at fA4 when f08 is not 0xFF; deferred for other overlay copies.
- `st16:func_80100970` -> proposed `Stg_request_0A`: resets the request block with code 0x0A and the supplied id; deferred for frozen caller func_80100A7C.
- `st16:func_80100A7C` -> proposed `Stg_switch_linked_records`: sets the f24 record to phase 2 (f09), state 0, clears mask 0x02 on f28/f2C and mask 0x01 on the player at f10 zero; deferred for FUNCTIONAL and frozen body.
- st16/text.c locals: linked_bytes/flags28 describe the reused byte view and flags pointer; script_record walks the three 0x14-byte script records; the empty step parameter is unused. func_801003D8 now describes mask 0x02. Frozen func_80100A7C body and both Stg_entry_setup bodies are unchanged.
- st18 object-table slot 6: named the parallel script, elapsed-tick and scene-trigger cursors. func_801013D4 and func_801014FC supply the cursor/timing evidence; func_80101988 is slot 6. No game users outside text.c and no native-pointer registry entries for these u32/s16 objects.
- Added PS1-layout tags to the existing byte stores at linked record offsets 0x08/0x09/0x0A in func_801004D0. Extentlint exposed the missing tags after its local name changed; executable tokens are unchanged.

- `st16:func_80101210` -> proposed `Stg_step_animation_1`: selects animation 1 on state entry and ticks it through func_80032488 each frame; deferred for other overlay copies.
- `st16:func_80101264` -> proposed `Stg_dispatch_phase`: calls the handler at the record f09 index of the local phase table; deferred for other overlay copies.
- `st16:func_80101CE8` -> proposed `Stg_dispatch_phase`: calls the handler at the record f09 index of the local phase table; deferred for other overlay copies.
- `st16:func_801014A4` -> proposed `Stg_select_vertex_script_10`: selects the first vertex script, resets its byte index/current value and sets the previous value to -1; deferred for other overlay copies.
- `st16:func_80101F34` -> proposed `Stg_select_vertex_script_10`: selects the first vertex script, resets its byte index/current value and sets the previous value to -1; deferred for other overlay copies.
- `st16:func_80101F84` -> proposed `Stg_select_vertex_script_10`: selects the first vertex script, resets its byte index/current value and sets the previous value to -1; deferred for other overlay copies.
- `st16:func_801014CC` -> proposed `Stg_select_vertex_script_12`: selects the second vertex script, resets its byte index/current value and sets the previous value to -1; deferred for other overlay copies.
- `st16:func_80101F5C` -> proposed `Stg_select_vertex_script_12`: selects the second vertex script, resets its byte index/current value and sets the previous value to -1; deferred for other overlay copies.
- `st16:func_80101FAC` -> proposed `Stg_select_vertex_script_12`: selects the second vertex script, resets its byte index/current value and sets the previous value to -1; deferred for other overlay copies.

- `st16:func_801014F4` -> proposed `Stg_step_vertex_scripts`: steps two byte scripts with hold 0x7E and loop 0x7F controls, updating vertex pairs 0x110010/0x130012 on a value change; deferred for other overlay copies.
- `st16:func_80101FD4` -> proposed `Stg_step_vertex_scripts`: steps two byte scripts with hold 0x7E and loop 0x7F controls, updating vertex pairs 0x110010/0x130012 on a value change; deferred for other overlay copies.
- `st16:func_801022C0` -> proposed `StgFx_step_radial_fall`: integrates radial speed with acceleration -0x147A, frees a negative-radius effect, or rotates its radial position about the parent; deferred for other overlay copies.
- `st16:func_8010244C` -> proposed `StgFx_init_particle_emitter`: initializes a type-6 emitter with stage-specific sprite words, radial state and frame zero; deferred for other overlay copies.
- `st16:func_801024B8` -> proposed `StgFx_step_particle_emitter`: follows the rotated parent offset, advances the sprite cycle and spawns a radial particle every four ticks; deferred for other overlay copies.
- `st16:func_80102730` -> proposed `StgFx_init_attached_sprite`: sets the stage-specific sprite words, tint and frame zero, then advances f08; deferred for other overlay copies.
- `st16:func_80102788` -> proposed `StgFx_step_attached_sprite`: rotates the local offset about the parent heading and advances the four-frame sprite cycle; deferred for other overlay copies.
- `st16:func_8010291C` -> proposed `StgFx_step_growing_fade`: steps the eight-tick tint table, grows f24 to at most 0x120 and frees the effect at tick eight; deferred for other overlay copies.
- `st16:func_801029E4` -> proposed `Stg_advance_record_state`: increments the record state byte at offset 0x08; deferred for other overlay copies.
- `st16:func_801029F8` -> proposed `StgFx_spawn_sprite_pair`: rotates the parent-relative offset and allocates two type-6 sprites with sizes 0x90 and 0x24; deferred for other overlay copies.
- Named all eight private StgScriptCur fields by script/value/previous/index for vertex pairs 10 and 12. No type, layout or access shape changes. Shared include/ovl/stgrec.h StgInitA fields f04/fC/fD/fE -> script_10/value_10/previous_10/index_10, and StgInitB f08/fF/f10/f11 -> script_12/value_12/previous_12/index_12 are proposals only; headers remain unchanged.

- `st16:func_80102CF4` -> proposed `StgFx_spawn_attached`: allocates a type-6 effect and stores its parent address, local offset and variant, returning NULL when full; deferred for other overlay copies.
- `st16:func_80102E58` -> proposed `Stg_anim_step`: counts the displayed ticks, advances or ends the animation entry and runs palette interpolation; deferred for other overlay copies.
- `st16:func_801030B4` -> proposed `Stg_anim_advance_entry`: decodes entry control/duration and the image index, returning -1 at a completed terminal entry; deferred for other overlay copies.
- st16 spawn/animation locals: parent_addr, offset_x/y/z and variant replace offset-derived parameter names in func_80102CF4; anim/entry/control describe the animation decoder. Types and declaration order are preserved.
- st16/text_80100C84.c: shortened the long state narration to reads/writes/calls and retained the address name because the scene identity is unknown. Player local pl already names its role; no body token changed. Its empty companion func_80100F60 already had a suitable comment and parameter.

Expanded evidence for the nine applied function names (the names-table rows remain in naming.md in compact form):

| `st16 func_801002D4` | `Stg_begin_transition_31` | func | It calls func_8001DDE4(0x31) once when f04 is zero. |
| `st16 func_80100328` | `Stg_begin_transition_32` | func | It calls func_8001DDE4(0x32) once when f04 is zero. |
| `st16 func_80100374` | `Stg_request_10` | func | It initializes request code 0x10 and the supplied id. |
| `st18 func_8010023C` | `Stg_begin_transition_30` | func | It calls func_8001DDE4(0x30) once when f04 is zero. |
| `st18 func_801005D0` | `StgFx_begin_emission_5` | func | It sets f0D to five and advances f08 for the periodic emitter. |
| `st18 func_801005E8` | `StgFx_emit_every_5` | func | It allocates a type-0x0E child every five ticks. |
| `st18 func_8010072C` | `StgFx_spawn_type_0E` | func | It allocates a type-0x0E effect with position, radius and variant. |
| `st18 func_80100CF0` | `Stg_chain_animation_1B_15` | func | It starts animation 0x1B, then selects 0x15 when frame 0x35 arrives. |
| `st18 func_80100D70` | `Stg_start_animation_16` | func | It rounds the position and starts animation 0x16 on phase entry. |
- st18 locals: replaced the remaining generated arg0/temp_v* names in func_801010FC, func_80101918 and func_80101B60. The phase/frame values, linked_actor and brightened/dimmed values retain their types and declaration order. Also named phase in the sine step, position/state_byte/state in the effect trigger, and slot in the type-0x0B spawner.

- `st18:func_80100004` -> proposed `Stg_install_object_tables`: installs six object-table addresses in scratchpad 0x58..0x6C and clears D_800B5320; deferred for main overlay initialization caller.
- `st18:func_801001E8` -> proposed `Stg_dispatch_entry`: selects the stage/entry table by D_800C1B62/D_800C1B61 and dispatches D_800989F8; deferred for other overlay copies.
- `st18:func_801007C0` -> proposed `Stg_apply_vertex_pair_10`: clears the first script tick counter and applies its current byte to model vertex pair 0x110010; deferred for other overlay copies.
- `st18:func_8010131C` -> proposed `Stg_apply_vertex_pair_10`: clears the first script tick counter and applies its current byte to model vertex pair 0x110010; deferred for other overlay copies.
- `st18:func_8010081C` -> proposed `Stg_apply_vertex_pair_12`: clears the second script tick counter and applies its current byte to model vertex pair 0x130012; deferred for other overlay copies.
- `st18:func_80101378` -> proposed `Stg_apply_vertex_pair_12`: clears the second script tick counter and applies its current byte to model vertex pair 0x130012; deferred for other overlay copies.
- `st18:func_80100878` -> proposed `Stg_step_timed_vertex_scripts`: steps each four-byte vertex-script cursor by its signed duration, with zero hold and negative relative jumps; deferred for other overlay copies.
- `st18:func_801013D4` -> proposed `Stg_step_timed_vertex_scripts`: steps each four-byte vertex-script cursor by its signed duration, with zero hold and negative relative jumps; deferred for other overlay copies.
- `st18:func_801009A0` -> proposed `Stg_trigger_vertex_scripts`: matches two six-byte schedule entries against scene state/counters, selects scripts and runs their timed step; deferred for other overlay copies.
- `st18:func_801014FC` -> proposed `Stg_trigger_vertex_scripts`: matches two six-byte schedule entries against scene state/counters, selects scripts and runs their timed step; deferred for other overlay copies.

- `st18:func_80100AE8` -> proposed `Stg_init_vertex_schedule_and_brightness`: initializes the slot-5 schedule cursors and fills 24 brightness halfwords with 0x4210; deferred for FUNCTIONAL; fixture st18_func_80100AE8.c.
- `st18:func_80100B74` -> proposed `Stg_start_animation_10`: selects animation 0x10 through func_800322A8 once at state zero, then advances state; deferred for other overlay copies.
- `st18:func_80100BC0` -> proposed `Stg_start_animation_11`: selects animation 0x11 through func_800322A8 once at state zero, then advances state; deferred for other overlay copies.
- `st18:func_80100C0C` -> proposed `Stg_start_animation_12`: selects animation 0x12 through func_800322A8 once at state zero, then advances state; deferred for other overlay copies.
- `st18:func_80100C58` -> proposed `Stg_start_animation_13`: selects animation 0x13 through func_800322A8 once at state zero, then advances state; deferred for other overlay copies.
- `st18:func_80100CA4` -> proposed `Stg_start_animation_14`: selects animation 0x14 through func_800322A8 once at state zero, then advances state; deferred for other overlay copies.
- `st18:func_80100DCC` -> proposed `Stg_start_animation_17`: selects animation 0x17 through func_800322A8 once at state zero, then advances state; deferred for other overlay copies.
- `st18:func_80100E18` -> proposed `Stg_start_animation_18`: selects animation 0x18 through func_800322A8 once at state zero, then advances state; deferred for other overlay copies.
- `st18:func_80100E64` -> proposed `Stg_start_animation_19`: selects animation 0x19 through func_800322A8 once at state zero, then advances state; deferred for other overlay copies.
- `st18:func_80100EB0` -> proposed `Stg_start_animation_1A`: selects animation 0x1A through func_800322A8 once at state zero, then advances state; deferred for other overlay copies.

- `st18:func_801016B8` -> proposed `Stg_start_animation_1`: selects animation 0x1 through func_800322A8 once at state zero, then advances state; deferred for other overlay copies.
- `st18:func_80101704` -> proposed `Stg_start_animation_2`: selects animation 0x2 through func_800322A8 once at state zero, then advances state; deferred for other overlay copies.
- `st18:func_80101750` -> proposed `Stg_start_animation_3`: selects animation 0x3 through func_800322A8 once at state zero, then advances state; deferred for other overlay copies.
- `st18:func_8010179C` -> proposed `Stg_start_animation_4`: selects animation 0x4 through func_800322A8 once at state zero, then advances state; deferred for other overlay copies.
- `st18:func_801017E8` -> proposed `Stg_start_animation_5`: selects animation 0x5 through func_800322A8 once at state zero, then advances state; deferred for other overlay copies.
- `st18:func_80101834` -> proposed `Stg_start_animation_6`: selects animation 0x6 through func_800322A8 once at state zero, then advances state; deferred for other overlay copies.
- `st18:func_80101880` -> proposed `Stg_start_animation_7`: selects animation 0x7 through func_800322A8 once at state zero, then advances state; deferred for other overlay copies.
- `st18:func_801018CC` -> proposed `Stg_start_animation_8`: selects animation 0x8 through func_800322A8 once at state zero, then advances state; deferred for other overlay copies.
- `st18:func_80101918` -> proposed `Stg_step_scheduled_animation`: dispatches f09, rounds and ticks animation when f0D is zero, then runs the scene-triggered vertex scripts; deferred for other overlay copies.
- `st18:func_80101AE4` -> proposed `Stg_step_sine_height`: initializes the phase counter, then writes fixed-point height from a signed-byte sine phase; deferred for other overlay copies.

- `st18:func_80101C08` -> proposed `Stg_build_object_matrix`: initializes object flags, writes monochrome intensity, and builds the object matrix from halfword rotation; deferred for main ObjCall caller.
- `st18:func_80101D94` -> proposed `Stg_spawn_type_0B`: allocates a 0x24-byte pool slot of type 0x0B and initializes its key through func_8003AC24(0xC0000); deferred for main func_8006888C and shared include/memmap.h / pc_hooks.h.

Final proposal qualifiers (st18): same-unit table instances need distinct names. The earlier unqualified proposals are family basenames, superseded by these member names.
- `st18:func_801007C0`: `Stg_apply_slot5_vertex_pair_10`.
- `st18:func_8010131C`: `Stg_apply_slot6_vertex_pair_10`.
- `st18:func_8010081C`: `Stg_apply_slot5_vertex_pair_12`.
- `st18:func_80101378`: `Stg_apply_slot6_vertex_pair_12`.
- `st18:func_80100878`: `Stg_step_slot5_vertex_scripts`.
- `st18:func_801013D4`: `Stg_step_slot6_vertex_scripts`.
- `st18:func_801009A0`: `Stg_trigger_slot5_vertex_scripts`.
- `st18:func_801014FC`: `Stg_trigger_slot6_vertex_scripts`.
- Slot qualifiers 5/6 are the ObjCall slots of D_80101E1C, reached through scratchpad 0x5C (main game_8001DDE4.c / game_800155A4.c); their handlers are func_801012D8 / func_80101988. The proposed helpers follow the corresponding slot-specific cursor banks.

Final proposal qualifiers (st16-text): same-unit table instances need distinct names. The earlier unqualified proposals are family basenames, superseded by these member names.
- `st16:func_80100668`: `Stg_dispatch_entry_A_step`.
- `st16:func_80100C44`: `Stg_dispatch_entry_B_step`.
- Entry A is the D_801038C8 script installed by func_801005E4 and dispatched by func_80100668 from func_801006A8; entry B is D_80103AD4 installed by func_80100BDC and dispatched by func_80100C44 from func_80100C84. Letters distinguish table instances, without claiming a scene identity.

Final proposal qualifiers (st16-vertex): same-unit table instances need distinct names. The earlier unqualified proposals are family basenames, superseded by these member names.
- `st16:func_80101264`: `Stg_dispatch_vertex_A_phase`.
- `st16:func_80101CE8`: `Stg_dispatch_vertex_B_phase`.
- `st16:func_801014A4`: `Stg_select_vertex_A_first_script`.
- `st16:func_80101F34`: `Stg_select_vertex_B_first_script`.
- `st16:func_80101F84`: `Stg_select_vertex_C_first_script`.
- `st16:func_801014CC`: `Stg_select_vertex_A_second_script`.
- `st16:func_80101F5C`: `Stg_select_vertex_B_second_script`.
- `st16:func_80101FAC`: `Stg_select_vertex_C_second_script`.
- `st16:func_801014F4`: `Stg_step_vertex_A_scripts`.
- `st16:func_80101FD4`: `Stg_step_vertex_B_scripts`.
- Vertex actor A is the func_801012A0 / D_80103BAC path; actor B is func_80101D24 / D_80103C5C. Script banks A/B/C are D_80103B8C/3B9C, D_80103C3C/3C4C, and D_80103C44/3C54. These are table-instance labels; the game identities remain unknown. B uses bank C in its alternate scene branch.
- Shared field proposals are refined to first_script/first_value/first_previous/first_index for StgInitA f04/fC/fD/fE, and second_script/second_value/second_previous/second_index for StgInitB f08/fF/f10/f11. This avoids assuming that other overlays use vertex pair numbers 10/12. The private st16 fields retain their proven pair-specific names.
- Formlint measured each cursor copy: widening idx changes 16 lines; widening idx2 changes 18 lines (328 -> 320 B); caching first/second script changes 8/7 lines (328 -> 324 B). Added these figures at all eight required sites. The animation decoder control already documents 9 lines (180 -> 172 B).
- Extentlint decoder finding is conservative: StgAnimCmd.hi is u8 (include/ovl/stganim.h), so hi << 8 <= 0xFF00 fits the supported 32-bit int targets. The same c->hi << 8 expression is present at base. Added the bound beside the expression.
- Caller evidence: main Stage_main_step calls D_80089714[stage]. Its 0x16/0x18 entries at 0x8008976C/0x80089774 are st16 func_8010009C / st18 func_80100004. Both installer names stay proposed because main is outside the pool.
- Formlint st18 figures: each timed-script cnt requires s16 (s32: 13 lines, 296 -> 288 B); countdown widening changes one line; sine phase widening changes two lines (124 -> 128 B). Added numeric comments; the f98 cache already records 29 lines (476 -> 468 B), and the narrow state_byte already records 14 (164 -> 156 B).
- Eight PLAIN MATCHES are intentionally not applied under the task no-code-change rule: transition 31/32 casts, emission-start cast, two timed-script dur types, emitter variant type, and two sine-step casts. They are existing executable forms, preserved exactly; report the lint as findings, not PASS.
- Extentlint countdown << 24 is also present at base as f0D << 24. Normal emission starts/reloads five, but arbitrary high counter bytes can overflow promoted signed int. This naming pass retains the expression and records the defined-C follow-up rather than changing executable semantics.
- Rename-tool leftovers audited: claims are historical and unchanged; pc-card-t9 / hard-m7-sweep63 refer to st12 at the same address; st1b_decls.h belongs to st1b; tablesweep2 refers to a st02 table. hard-m7-sweep92 retains the historical st18 schedule addresses. No live old symbol remains in this pool or its affected fixture. PC native-data and lint-acknowledgment files have no entry for the renamed scalar globals/functions; no key change is required.

Orchestrator correction, 2026-11-04: the new guidance supersedes the earlier comment-shortening and private-member naming decisions. Existing comments are restored with only explicit identifier updates; new summaries remain beside them. All member names will remain unchanged, with private and shared field names proposed only. Naming-table Source cells will be complete sentences with escaped literal pipes.

- Restored the ten changed original comments in st16/text.c; added naming/proposal text remains separate.
- Orchestrator correction: restored original comments in src/ovl/st16/text_80100C84.c for func_80100C84. Existing prose was not subjected to local-name replacement.
- Orchestrator correction: restored original comments in src/ovl/st16/text_80100F68.c for func_801014F4, func_80101FD4, func_80101210, func_80101264, func_801014A4, func_801014CC, func_80101CE8, func_80101F34, func_80101F5C, func_80101F84. Existing prose was not subjected to local-name replacement.
- Orchestrator correction: restored original comments in src/ovl/st16/text_80100F68.c for func_80101FAC, func_801022C0, func_8010244C, func_801024B8, func_80102730, func_80102788, func_8010291C, func_801029E4, func_801029F8, func_80102CF4. Existing prose was not subjected to local-name replacement.
- Orchestrator correction: restored original comments in src/ovl/st16/text_80100F68.c for func_80102E58, func_801030B4. Existing prose was not subjected to local-name replacement.
- Orchestrator correction: restored original comments in src/ovl/st18/text.c for func_80100004, func_801001E8, func_8010023C, func_801005D0, func_801005E8, func_8010072C, func_801007C0, func_8010081C, func_80100878, func_801009A0. Existing prose was not subjected to local-name replacement.
- Orchestrator correction: restored original comments in src/ovl/st18/text.c for func_80100AE8, func_80100B74, func_80100BC0, func_80100C0C, func_80100C58, func_80100CA4, func_80100CF0, func_80100D70, func_80100DCC, func_80100E18. Existing prose was not subjected to local-name replacement.
- Orchestrator correction: restored original comments in src/ovl/st18/text.c for func_80100E64, func_80100EB0, func_801010FC, func_8010131C, func_80101378, func_801013D4, func_801014FC, func_801016B8, func_80101704, func_80101750. Existing prose was not subjected to local-name replacement.
- Orchestrator correction: restored original comments in src/ovl/st18/text.c for func_8010179C, func_801017E8, func_80101834, func_80101880, func_801018CC, func_80101918, func_80101A40, func_80101AE4, func_80101B60, func_80101C08. Existing prose was not subjected to local-name replacement.
- Orchestrator correction: restored original comments in src/ovl/st18/text.c for func_80101D94. Existing prose was not subjected to local-name replacement.
- Orchestrator correction: updated only explicit local identifier references in preserved comments for src/ovl/st16/text.c; English prose and all member names remain unchanged.
- Orchestrator correction: updated only explicit local identifier references in preserved comments for src/ovl/st16/text_80100F68.c; English prose and all member names remain unchanged.
- Orchestrator correction: updated only explicit local identifier references in preserved comments for src/ovl/st18/text.c; English prose and all member names remain unchanged.
- Orchestrator correction: every Source cell added by m7-solsw90 is now a complete sentence written from the behavior evidence, without truncation. Literal pipes are escaped. StgScriptCur member names were restored and its eight descriptive names are proposals, alongside the eight shared-view proposals; no field name is applied.

### Fix round 1

- Reverted the st16 transition 0x31/0x32 names and their symbol records because their unchanged casts trip formlint. Their complete definitions match base, and the names remain proposals. No cast, type or expression was edited.
- Reverted both st18 emission function names and the emitter local aliases; their definitions match base. The emission-start cast and emitter width/shift findings prevent applying these names in this lane.
- Reverted the eight vertex-script address/tick global names that exposed the timed-script dur findings. Both timed-script definitions match base. Four independent scene-schedule cursor names remain applied because their range checks are clean.
- Reverted decoder locals anim/entry/control to a/c/ctl and restored its exact base definition, including the original comment. The safe u8 hi << 8 bound is acknowledged, but the name/locals remain skipped so extentlint is clean on the range.
- Reverted the sine-step local phase to temp and restored its base definition; the two cast simplifications require a separate body-edit lane.
- Corrected the f24 wording everywhere in this task log and source note: phase 2 (f09), state 0. The frozen func_80100A7C body is unchanged.

#### Skipped (lint needs a body edit)

- `st16:func_801002D4`: proposed `Stg_begin_transition_31`. Removing the existing u8 cast is required by formlint. Its complete definition is restored to base.
- `st16:func_80100328`: proposed `Stg_begin_transition_32`. Removing the existing u8 cast is required by formlint. Its complete definition is restored to base.
- `st18:func_801005D0`: proposed `StgFx_begin_emission_5`. Removing the existing u8 cast is required by formlint. Its complete definition is restored to base.
- `st18:func_801005E8`: proposed `StgFx_emit_every_5`. The variant width and promoted countdown shift require body edits. Its complete definition is restored to base.
- `st18:func_80100878`: proposed `Stg_step_slot5_vertex_scripts`. Widening dur is required by formlint; the exposing script/tick names were reverted. Its complete definition is restored to base.
- `st18:func_801013D4`: proposed `Stg_step_slot6_vertex_scripts`. Widening dur is required by formlint; the exposing script/tick names were reverted. Its complete definition is restored to base.
- `st16:func_801030B4`: proposed `Stg_anim_advance_entry`. The decoder local renames expose the conservative u8 hi << 8 extent finding. Its complete definition is restored to base.
- `st18:func_80101AE4`: proposed `Stg_step_sine_height`. Removing the two existing u8 casts is required by formlint. Its complete definition is restored to base.
- Eight script-address/tick global names are also proposals only: `Stg_vertex5_script_10`, `Stg_vertex5_ticks_10`, `Stg_vertex5_script_12`, `Stg_vertex5_ticks_12`, `Stg_vertex6_script_10`, `Stg_vertex6_ticks_10`, `Stg_vertex6_script_12`, `Stg_vertex6_ticks_12`. The four schedule cursor names stay applied.
- Findings 2 and 3 remain resolved by the preceding preservation commits: all member tokens match base, all 324 original comments remain intact apart from explicit identifier updates, and long descriptions are retained beside added notes. Fix round 1 verifies those invariants again.
- Corrected final counts: 122 completed passes (5 function renames, 56 active function proposals, 61 retained names); 8 definitions skipped for lint and 10 FUNCTIONAL members skipped for missing member fixtures. There are 64 function-name proposals including the eight lint-skipped members, 4 applied global names, 8 lint-skipped global proposals and 16 field proposals.

## m7-solsw96 r1

Conversion resumed at 21:10 PST on 2026-11-04 under the orchestrator's cutoff
clarification. Main `func_800394AC` became MATCHING in `1e780f0c1`: a coherent
CameraWork view, direct input-field reads and an independent target-height/state
store order give a normal linked 316-byte MATCH. The unchanged CameraWork type
was moved above its new user. Its short comment states the two paths and the
remaining mode uncertainty; `camera` and `heading` are readable locals. The
assembly-derived fixture remains registered.

`Camera_reverse_transition`, `Camera_work` and `Player_pos_y` are proposal rows
in `docs/naming.md`. Actual renames would reach `game_8003BE40.c`, shared data
consumers and/or fixture infrastructure outside the pool, so the symbols stay.
The other 22 assigned functions remain unchanged FUNCTIONAL: 17 fresh misses
and five fixed exclusions after the complete pool survey. Final forms and
bounds are recorded in `docs/hard-m7-solsw96.md`.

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

## m7-solsw99 r1

`func_800331A0` is MATCHING with one original pose-decoding sibling covering its
whole unused slot. Its four-line human comment describes the per-bone matrix
and weighted point, and its parameters/locals now name the actor, bone index,
rotation, position, transformed offset and matrix offset. D_80097CFC remains an
address name; the comment states only its observed uniform-scale use.

`Actor_bone_pose_build` is proposed in docs/naming.md. Completing that rename
would update the non-pool Actor_pose_build caller and shared fixture/memmap
references outside this task's owned source files. The address symbol remains;
source ownership is not broadened. The shared Actor_pose_build fixture stays.
Other pool names remain unchanged; the complete retry log is in
`docs/hard-m7-solsw99.md`.

`func_80063334` also receives its own following `[sym]` pass: `menu`,
`row`, `selection`, `player` and `cursor` describe the actual locals. A short
comment states its checked-row synchronization with Player_work f16A and its
input/printing path. The option controlled by f16A remains unidentified, so
the function, globals and fields keep their address/offset names; no guessed
name or shared-field rename is introduced. The shared Dbg_menu_step fixture
stays under its existing name and signature.

Final pool disposition: two MATCHING promotions, eight fresh misses and five
entries without a new source form. Every unchanged function keeps its existing
name, comment and fixture; the hard log records all exclusions and rejected
probes. No additional proposed names, globals, fields or shared types changed.

## m7-astrasw1 r1

Typed-field retry audit: st02 `func_80101FD8`, `func_801028C8`,
`func_80102D54`, `func_80103704`, and `func_80103F08` all remain unchanged
FUNCTIONAL. No function was promoted or newly finished, so their existing
comments, parameters, locals, globals, and fields remain unchanged. The code
shows registration and initialization of stage records, but does not establish
their identities well enough for new names. No rename is proposed.
Measurements: `docs/hard-m7-astrasw1.md`.

## m7-astrasw2 r1

The six st07 typed scale-store retries (`func_8010212C`, `func_80102D84`,
`func_80102EA8`, `func_80103460`, `func_8010384C`, `func_80103EDC`) produced no
MATCHING promotions. Their source, comments, locals, symbols and existing
FUNCTIONAL fixtures remain unchanged. No new finished function or sufficiently
certain name resulted, so no rename or `[sym]` source commit is due. Measurements
and the retained FUNCTIONAL dispositions are in `docs/hard-m7-astrasw2.md`.

## m7-astrasw3 r1

No promotions or new FUNCTIONAL conversions. st15 `func_80101524`,
`func_80101B94`, `func_80101DF8` and st18 `func_801019CC` retain their existing
names, comments, locals and fixtures. All typed +0x15C probes missed and were
restored; no naming changes are justified by this retry. See
`docs/hard-m7-astrasw3.md` for the measurements and shared-layout question.

## m7-astrasw4 r1

2026-11-04: no promotions or renames. The six +0x15C rematch candidates
(st16 `func_801010D4`, `func_801012A0`, `func_80101B88`, `func_80101D24`;
st1e `func_80101AF0`, `func_80101CB8`) remain unchanged FUNCTIONAL. Their
existing comments, locals, fixtures and names are retained. No new name is
asserted: the stage objects are not identified beyond their existing behaviour.
See `docs/hard-m7-astrasw4.md` for the typed-field and StgScale measurements.

## m7-retry8b r1

- `st17:Stg_anim_palette_step` (MATCHING again: st1d's one-store form, parameter typed `StgAnim *`): short header comment; locals
  were already readable (`first_word`, `blend`, `word_count`, `ticks`, `prev_color`, `next_color`, `red`, `green`, `blue`, `total`).
  Name kept; the `docs/naming.md` row notes the copy is MATCHING again.
- `st17:Stg_shot_init` (was `func_801128C4`; MATCHING with st10 `func_8010AF9C`'s form): renamed after st05's `Stg_shot_init`
  (identical asm), header comment shortened to four lines; locals already readable (`rot`, `vec`, `mtx`). `docs/naming.md` row
  added under st05's. Old-name mentions in the dated hard logs (`hard-m7-devsweep2.md`, `hard-m7-farmhits25.md`,
  `hard-m7-sweep98.md`) kept as history.
- `st17:func_801105F8`, `st19:func_80109A38` (MATCHING, the 224 B textured-quad family): four-line header comments; locals
  `packet`, `count`, `u`, `v`, the record view `obj`; types `St17/St19TexUV` (fields `u`, `v`) and `St17/St19QuadRec` (`quad[4]`,
  fields `xy0`, `xy1`). Function names kept: word 6 = 0x14 does not fit a plain textured-quad vertex. st17 row added under st19's.
- `st17:func_80118578` (MATCHING: `f448` as the PL_WORK field, 11-03 `lock_clear` mask local): header comment rewritten
  (four lines); the flag pointer and `flags` locals are gone, locals now `obj` and `lock_clear`, param `stg`. Name kept: what the
  two steps start is not read. New `docs/naming.md` row under the old one.
- `st10:func_80107940`, `st0c:func_80107C1C` (MATCHING: PS1-layout word clears per `stgrec.h`, 11-01 store order): header
  comment cut to three lines; locals already readable (`r`, `height`, st10's `record` param). Names kept: the actor is not
  identified. The `docs/naming.md` row now says which copies are MATCHING (st0a/st11 stay FUNCTIONAL, busy).

## m7-retry8c r1

- `st05:func_80116A2C` (MATCHING again: the +0x348 tail typed as the local `StgSupport348` view, four distinct field uses, the
  10-26 typed sub-record ruling): header comment rewritten (four lines: what it sets up, why no name). Locals were already
  readable (`rec`, `support`). Name kept: the object it drives was not seen on screen. New `docs/naming.md` row under the old
  one; `StgSupport348` matches master's `StgEffectStepTail` and should be folded into it at the merge.

## m7-retry8d r1

- `st14:func_8010B840`, `st09:func_8010D6EC`, `st1a:func_8010D914` (MATCHING: the typed `StgChase348 *tail`, two distinct
  field uses `chase` and `hit`, the 10-26 typed sub-record ruling): header comments say "chase record" instead of "tail group";
  the st09 local `m` is now `mv` like its siblings. Names kept: the object kind was not seen. The `StgChase348` comment in
  `include/ovl/stgrec.h` lists the family. New `docs/naming.md` section `m7-retry8d r1`.

## m7-retry13b r1

- `st11:func_80106558` (FUNCTIONAL: the MATCHING promotion with st10 `func_80107940`'s word clears was demoted in
  m7-retry13b-r1fix, cast word stores refused 2026-11-04): header comment replaced by st10's three-line one; locals already
  readable (`r`, `height`, param `record`). Name kept: the actor is not identified. The `docs/naming.md` row lists st0a and
  st11 as FUNCTIONAL.

## m7-recon-lane3 r1

- Merge of master into lane3. `docs/naming.md` is master's, with two rows updated in place (st19 `0x80109A38` with st17
  `0x801105F8`, and st17 `func_80118578`: MATCHING since m7-retry8b). Lane3's own new `docs/naming.md` rows were not kept,
  because the file must stay under 512 KiB. Their content is in the m7-retry8b, 8c and 8d sections above. Per-frame step family
  (m7-retry8d): st14 `0x8010B840`, st09 `0x8010D6EC` and st1a `0x8010D914` keep `func_` and reach the +0x348 tail as the typed
  `StgChase348 *tail`.
- `st05:func_80116A2C`, `st10:func_80107940`, `st0c:func_80107C1C` and `st00:func_80112F70` are FUNCTIONAL again (master's C
  and comments). The cause is the 2026-11-04 rulings on the f15C union and on cast word stores. The local `StgSupport348` view
  (m7-retry8c) is gone. Names are unchanged.

## m7-retry15a r1

All 16 assigned functions remain unchanged FUNCTIONAL: family 92 (nine assigned
copies), family 205 (six copies), and st0a `func_80103098`. No function, global
or field is renamed and no naming claim is added. The typed-halfword probes
do not reproduce the refused +0x15C word store; the existing comments, locals
and fixtures remain. Measurements: `docs/hard-m7-retry15a.md`.

## m7-retry15c r1

2026-11-05: family 185 (st13 `func_8010C420`, st1d `func_80113ACC`) became
MATCHING. Each got a short comment: a readiness test on scene flag
0x400 + `f0C` and the signed byte `f0E`. The parameter keeps its name `obj`. No
function or field name is asserted, because the flag's meaning and the role of
`f0E` are not known, so there are no `docs/naming.md` rows.

## m7-retry15b r1/r2

2026-11-05: st05 `func_8011CF8C` is MATCHING after removing its D12
allocation branch and, in r2, the refused carry temp across the y store.
Its separate naming pass shortens the human comment; r2 reads each source
halfword directly into its effect field in f1C / f1E / f20 order (184 B MATCH).
The signed loop counter is documented with the measured
formlint figures. The comment describes the source offsets from the enclosing
record, including the final step at +0x1E0, rather than claiming an out-of-range
`f180[12]` element. No ABI, layout, field or symbol name changed: the visual
meaning of kind 3 remains unidentified. Other pool functions remain FUNCTIONAL.

## m7-family185b r1

2026-11-05: the other family 185 copies took the st13 early-return form. st00
`func_801073A4` and st0e `func_80101D20` went from FUNCTIONAL to MATCHING, and
st09 `func_8010A9D0` and st14 `func_80108B24` dropped their D12 identical arms.
Each copy now has the st13 comment (a readiness test on scene flag 0x400 + `f0C`
and the signed byte `f0E`); st00's also names its callers, states 1 and 7 of
`func_80106B10`. The parameter stays `obj`. No function or field name is
asserted, so there are no `docs/naming.md` rows. st1a `func_8010D468` is left
for later (ftcov1d holds its file).

## m7-family185c r1

2026-11-05: st1a `func_8010D468`, the last family 185 copy, took the st13 early-return form
(MATCHING, D12 arms gone) and the st00 comment, naming its caller `func_8010CBD4` (states 1 and 7).
The parameter stays `obj`. Family 491 (st09 `func_8010F780`, st1a `func_8010F9A8`, st13
`func_801102D4`) has no honest form (`docs/hard-m7-family185c.md`). The st09 and st1a copies are
FUNCTIONAL, with a comment that matches st13's; no names were changed. No function or field name is
asserted, so there are no `docs/naming.md` rows.

## m7-lastasm3 r1

2026-11-05: the last ASM pool went FUNCTIONAL, each with an equivalence test. The pool was
st06 `func_8011C890`, `func_8011A59C` and `func_8011CBE4`, st08 `func_80109DF4`, `func_80109FBC`,
`func_8010A148` and `func_8010F6C4`, and main `func_8002DE5C`, `func_8001CC7C`, `func_80012A5C` and
`func_80018534`. Every body has a short comment and readable locals; the stage copies use their
st05 twins' names. Three main names are proposed, with no rename: `Load_screen_spin_step`,
`Cd_read_buffer_start` and `Debug_mem_view_draw`. `func_8002DE5C` keeps its address name, because
its records are not identified. The st06 and st08 copies keep address names, as their st05 twins do.
logo `func_80011DA8` stays ASM (the PC build does not reach it), and so does `func_8001246C`.

## m7-names19 r1

Naming-only pass from `6e9b42182` without merging master. Existing body forms, types, member spellings and comments are retained. Four-branch per-file checks found no competing edits before each file; six-branch checks of both named families found no competing edits at the initial census. Lint-exposing candidates below remain proposals, without repairs to their bodies.

### src/ovl/st1d/text.c

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1d 0x80100E38` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80100FE0` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010101C` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80101904` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80102B08` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80102EC0` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |

Deferred candidates; baseline code and comments retained:

| Address | Proposed locals | Reason |
|---|---|---|
| `st1d func_8010068C` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |
| `st1d func_801027AC` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |
| `st1d func_80102D5C` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |

### src/ovl/st1d/text_801033E4.c

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1d 0x801036B0` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80103870` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x801038B0` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80103920` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80103FB4` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010478C` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80104974` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80104B20` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80104C7C` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80105060` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x801052A0` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80105724` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80105914` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80105B78` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |

Deferred candidates; baseline code and comments retained:

| Address | Proposed locals | Reason |
|---|---|---|
| `st1d func_801033E4` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |
| `st1d func_80103D6C` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |
| `st1d func_801040F8` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |
| `st1d func_80105318` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |
| `st1d func_80105CC8` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |

### src/ovl/st1d/text_80105FB0.c

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1d 0x8010738C` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80107AF0` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80107F58` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010802C` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x801092E4` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x801094D4` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80109538` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80109590` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x801095C0` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80109878` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x801098C8` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80109990` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80109B00` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80109BF4` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80109DB8` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80109E60` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80109E7C` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80109EA4` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80109EDC` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010A41C` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010A500` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |

Deferred candidates; baseline code and comments retained:

| Address | Proposed locals | Reason |
|---|---|---|
| `st1d func_80105FB0` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |
| `st1d func_801062D4` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |
| `st1d func_80106868` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |
| `st1d func_80106BA0` | `arg0` to `rec` | Existing D15 carry temp b across an unrelated store; naming-only task cannot repair the body. |
| `st1d func_80106E6C` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |
| `st1d func_80107110` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |
| `st1d func_801074C4` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |
| `st1d func_801081D0` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |
| `st1d func_801083E4` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |
| `st1d func_80108808` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |
| `st1d func_8010944C` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |

### src/ovl/st1d/text_8010A570.c

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1d 0x8010A570` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010A844` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010AA80` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010AAC0` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010AB28` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010ABE0` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010AC80` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010AD08` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010ADCC` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010AF10` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010B5D4` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010B6F8` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010B75C` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010C684` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010CD64` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010DF00` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010E154` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010E1AC` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010E494` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010E4E4` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010E5AC` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010E804` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010E9C8` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010EA70` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010EA8C` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010EAB4` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010EAEC` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010F02C` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010F110` | `arg0` to `record_bytes` | local / comment | The local is the u8 * view of the existing rec parameter. |

Deferred candidates; baseline code and comments retained:

| Address | Proposed locals | Reason |
|---|---|---|
| `st1d func_8010A8CC` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |
| `st1d func_8010B8D0` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |
| `st1d func_8010BAEC` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |
| `st1d func_8010BE94` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |
| `st1d func_8010C070` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |
| `st1d func_8010C9AC` | `arg0` to `rec`, `arg1` to `mode_or_cosine` | Existing extentlint findings require a body or layout-annotation change. |
| `st1d func_8010D424` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |
| `st1d func_8010E068` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |
| `st1d func_8010E1DC` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |
| `st1d func_8010E710` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |

### src/ovl/st1d/text_8010F180.c

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1d 0x8010F180` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010F690` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010F6D0` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010F890` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010F918` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010F9B4` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010FB78` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010FDE0` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8010FE4C` | `arg1` to `fx`, `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. The StgFx * parameter receives the position and effect settings. |
| `st1d 0x8010FE8C` | `arg1` to `fx`, `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. The StgFx * parameter receives the position and effect settings. |
| `st1d 0x801101C4` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80110420` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80110638` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |

Deferred candidates; baseline code and comments retained:

| Address | Proposed locals | Reason |
|---|---|---|
| `st1d func_8010FEF8` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |

### src/ovl/st1d/text_801108AC.c

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1d 0x80111BA8` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80111BEC` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80111D6C` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80112524` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80112588` | `arg0` to `fx` | local / comment | The pointer is declared as StgFx * and supplies the effect-field accesses. |
| `st1d 0x801126C0` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80112808` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80112B54` | `arg0` to `fx` | local / comment | The pointer is declared as StgFx * and supplies the effect-field accesses. |

Deferred candidates; baseline code and comments retained:

| Address | Proposed locals | Reason |
|---|---|---|
| `st1d func_80112294` | `arg0` to `fx` | Existing extentlint findings require a body or layout-annotation change. |

### src/ovl/st1d/text_80112BB0.c

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1d 0x80112F64` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x8011309C` | `sp18` to `offset_pos`, `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. func_80113C18 writes this position before it is copied to the +0x310 point. |

### src/ovl/st1d/text_80113238.c

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1d 0x80113238` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80113A34` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80113AAC` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st1d 0x80113B18` | `sp10` to `result_words`, `sp20` to `test_params`, `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. func_80030418 receives the result-word array and the halfword test parameters {2, 9, 4}. |

Deferred candidates; baseline code and comments retained:

| Address | Proposed locals | Reason |
|---|---|---|
| `st1d func_801138E8` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |

### src/ovl/st03/text.c

| Address | Name | Kind | Source |
|---|---|---|---|
| `st03 0x8010093C` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x80100ECC` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x80100F10` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x80101114` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x80101158` | short handler comment | local / comment | The handler body is empty and leaves its argument unchanged. |
| `st03 0x801011AC` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x801011F0` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x80101234` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x80101278` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x801012BC` | short handler comment | local / comment | The handler body is empty and leaves its argument unchanged. |
| `st03 0x801012C4` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x80101308` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x8010134C` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x80101390` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x801013D4` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x80101418` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x8010145C` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x801014A0` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x801014E4` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x80101528` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x8010156C` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x801015B0` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x801015F4` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x80101638` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x8010167C` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x801016C0` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x80101704` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x80101778` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x801017D8` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x80101918` | `arg0` to `variant` | local / comment | The parameter selects the spawn-table variant in the switch. |
| `st03 0x80101D54` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x80103578` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x80103AB0` | `arg0` to `entry_index` | local / comment | The parameter indexes D_80116578 after the existing s8 cast. |
| `st03 0x801048D8` | short handler comment | local / comment | The handler body is empty and leaves its argument unchanged. |

Deferred candidates; baseline code and comments retained:

| Address | Proposed locals | Reason |
|---|---|---|
| `st03 func_80101064` | `temp_v0` to `spawned` | Existing extentlint findings require a body or layout-annotation change. |

### src/ovl/st03/text_801048E0.c

| Address | Name | Kind | Source |
|---|---|---|---|
| `st03 0x80104A74` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x80104CFC` | short handler comment | local / comment | The handler body is empty and leaves its argument unchanged. |
| `st03 0x80104EBC` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x8010A3AC` | `arg0` to `kind` | local / comment | Callers pass the record kind f02, which this helper tests. |
| `st03 0x8010A44C` | `arg0` to `kind` | local / comment | Callers pass the record kind f02, which this helper tests. |
| `st03 0x8010A45C` | `arg0` to `kind` | local / comment | Callers pass the record kind f02, which this helper tests. |

Deferred candidates; baseline code and comments retained:

| Address | Proposed locals | Reason |
|---|---|---|
| `st03 func_80105178` | `arg0` to `rec`, `temp_a1` to `animation` | Existing extentlint findings require a body or layout-annotation change. |
| `st03 func_80108194` | `arg0` to `rec` | func_80108194: `(StgSubTail *)&rec->sub` reads past the field `sub` (8 bytes): base the view on the enclosing record, `(T *)((u8 *)rec + 0xOFF) /* PS1-layout */`. |
| `st03 func_80108560` | `arg0` to `rec` | func_80108560: `(StgSubTail *)&rec->sub` reads past the field `sub` (8 bytes): base the view on the enclosing record, `(T *)((u8 *)rec + 0xOFF) /* PS1-layout */`. |
| `st03 func_80109AF0` | `arg0` to `rec` | func_80109AF0: `pl[0x14]  [pl = D_800B51B0]` reaches Player_work + 0x14, the field `pos` of PL_WORK: use `PL_WORK *pl = (PL_WORK *)D_800B51B0;` and `pl->pos` (plwork.h: never spell a named field as `D_800B51B0 + n`). |
| `st03 func_80109E94` | `arg0` to `rec` | func_80109E94: `pl[0x14]  [pl = D_800B51B0]` reaches Player_work + 0x14, the field `pos` of PL_WORK: use `PL_WORK *pl = (PL_WORK *)D_800B51B0;` and `pl->pos` (plwork.h: never spell a named field as `D_800B51B0 + n`). |
| `st03 func_8010A49C` | `arg1` to `mode` | Existing extentlint findings require a body or layout-annotation change. |

### src/ovl/st03/text_8010B444.c

| Address | Name | Kind | Source |
|---|---|---|---|
| `st03 0x8010B444` | `arg0` to `obj` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x8010BA38` | `arg0` to `obj` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |

Deferred candidates; baseline code and comments retained:

| Address | Proposed locals | Reason |
|---|---|---|
| `st03 func_8010B63C` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |
| `st03 func_8010B96C` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |

### src/ovl/st03/text_8010BB0C.c

| Address | Name | Kind | Source |
|---|---|---|---|
| `st03 0x8010C0B4` | `arg1` to `turn_flags` | local / comment | The StgFx * parameter receives the position and effect settings. |
| `st03 0x8010C24C` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x8010C37C` | `arg1` to `advance` | local / comment | The StgFx * parameter receives the position and effect settings. |
| `st03 0x8010CB4C` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |

Deferred candidates; baseline code and comments retained:

| Address | Proposed locals | Reason |
|---|---|---|
| `st03 func_8010BB0C` | `arg1` to `unused` | Existing extentlint findings require a body or layout-annotation change. |
| `st03 func_8010BF4C` | `arg0` to `rec`, `arg1` to `unused`, `temp_v0` to `turn` | Existing extentlint findings require a body or layout-annotation change. |
| `st03 func_8010C204` | `arg0` to `rec`, `arg1` to `enabled` | Existing extentlint findings require a body or layout-annotation change. |
| `st03 func_8010C224` | `arg0` to `rec`, `arg1` to `enabled` | Existing extentlint findings require a body or layout-annotation change. |
| `st03 func_8010C3F0` | `arg0` to `rec`, `arg1` to `out_hit_flags` | func_8010C3F0: `func_8002FEA4(... &rec->f00 ...)` passes the address of the record's first BYTE member to a callee that takes the record: pass `(u8 *)rec`. |
| `st03 func_8010C560` | `arg0` to `rec`, `temp_v0` to `height`, `temp_v1` to `next_state` | func_8010C560: `func_800322A8(... &rec->f00 ...)` passes the address of the record's first BYTE member to a callee that takes the record: pass `(u8 *)rec`. |
| `st03 func_8010C7E8` | `arg0` to `rec`, `temp_a1` to `animation` | func_8010C7E8: `(u16 *)&rec->state` reads past the field `state` (1 bytes): base the view on the enclosing record, `(T *)((u8 *)rec + 0xOFF) /* PS1-layout */`. |

### src/ovl/st03/text_8010CD68.c

| Address | Name | Kind | Source |
|---|---|---|---|
| `st03 0x8010CD68` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |

Deferred candidates; baseline code and comments retained:

| Address | Proposed locals | Reason |
|---|---|---|
| `st03 func_8010D020` | `arg0` to `rec`, `temp_v0` to `height` | Existing extentlint findings require a body or layout-annotation change. |
| `st03 func_8010D4C0` | `arg0` to `rec`, `temp_a0` to `state_byte`, `temp_t0` to `group`, `temp_v0` to `turn` | Existing extentlint findings require a body or layout-annotation change. |
| `st03 func_8010DAE8` | `arg0` to `rec`, `temp_a1` to `animation` | func_8010DAE8: `(u16 *)&rec->state` reads past the field `state` (1 bytes): base the view on the enclosing record, `(T *)((u8 *)rec + 0xOFF) /* PS1-layout */`. |
| `st03 func_8010DC74` | `arg0` to `rec`, `temp_v0` to `dx`, `temp_v0_2` to `dz`, `temp_v1` to `state_index`, `temp_a0` to `state_byte`, `temp_s1` to `group` | Existing extentlint findings require a body or layout-annotation change. |

### src/ovl/st03/text_8010EC54.c

| Address | Name | Kind | Source |
|---|---|---|---|
| `st03 0x80110148` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x8011027C` | short handler comment | local / comment | The handler body is empty and leaves its argument unchanged. |
| `st03 0x801103F0` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x80110768` | short handler comment | local / comment | The sole statement passes the supplied record to func_800318D8. |
| `st03 0x80110BEC` | `arg0` to `fx` | local / comment | The pointer is declared as StgFx * and supplies the effect-field accesses. |
| `st03 0x80111070` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |

Deferred candidates; baseline code and comments retained:

| Address | Proposed locals | Reason |
|---|---|---|
| `st03 func_8010F7EC` | `arg1` to `hit_flags` | Existing extentlint findings require a body or layout-annotation change. |
| `st03 func_8010F878` | `arg1` to `advance` | Existing extentlint findings require a body or layout-annotation change. |
| `st03 func_8010FA58` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |
| `st03 func_8010FB74` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |
| `st03 func_801105B8` | `arg0` to `rec` | Existing extentlint findings require a body or layout-annotation change. |
| `st03 func_80110D70` | `arg0` to `rec`, `sp10` to `scale` | Existing extentlint findings require a body or layout-annotation change. |
| `st03 func_801111A4` | `arg0` to `rec`, `temp_a1` to `path_offset`, `temp_v0` to `distance` | Existing extentlint findings require a body or layout-annotation change. |

### src/ovl/st03/text_80111524.c

| Address | Name | Kind | Source |
|---|---|---|---|
| `st03 0x80112300` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x80112324` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x801125F8` | short handler comment | local / comment | The body updates height and movement and branches on the result of func_8004B414. |
| `st03 0x80112B18` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x801132AC` | short handler comment | local / comment | The handler body is empty and leaves its argument unchanged. |
| `st03 0x801132B4` | short handler comment | local / comment | The handler body is empty and leaves its argument unchanged. |
| `st03 0x801133AC` | short handler comment | local / comment | The handler body is empty and leaves its argument unchanged. |
| `st03 0x8011348C` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |
| `st03 0x8011379C` | `arg0` to `rec` | local / comment | The pointer is the typed record parameter or its local alias, used by the existing record-field accesses. |

Deferred candidates; baseline code and comments retained:

| Address | Proposed locals | Reason |
|---|---|---|
| `st03 func_80112190` | `arg0` to `rec` | func_80112190: `(u16 *)&rec->state` reads past the field `state` (1 bytes): base the view on the enclosing record, `(T *)((u8 *)rec + 0xOFF) /* PS1-layout */`. |

### Families and remaining work

The st1d tint copy at `0x80109768` takes `Stg_state_tint_step_alt`: its family is already named `Stg_state_tint_step`, and st1d already defines that name at `0x8010E384`. `tools/rename.py` updated its symbols and consumers; the same-overlay historical reference was reviewed and updated. No other overlay was renamed.

Proposed `st03:func_8010A4EC` to `Stg_player_in_front_box` was restored: its rename exposes four duplicate declarations and the existing player-position access in `func_80109AF0`. Its entire 18-overlay family was free in all six branch checks, but those repairs exceed this naming-only pass. The existing named family copies remain named, and the remaining address-named copies await later work.

`src/ovl/st03/text_8010A5D0.c`: `func_8010A788` (rec, animation), `func_8010B2CC` (rec) remain proposals because of existing extent findings.

No globals, fields, types or source filenames were renamed. Unknown object identities and offset fields retain their existing names. FUNCTIONAL symbols stay address-named; only their local identifiers or missing human comments were considered. The prohibited functions and frame family were untouched.

## m7-names18 r1

Naming-only pass in st0b, then st0a, from `18d762d6663047d152d03ee370991a9d0abccb78`; no master merge. Existing long comments, member tokens, types, expressions and statement order are preserved. Per-function identifier substitutions are reversed and the whole-file comment-stripped token streams compared with the base; every old comment is also checked verbatim and in order. Full-tree byte identity is checked before each file commit.

Two new human comments describe the existing `Stg_step_angle_away` / `Stg_step_angle_toward` helpers. The proposed comment for st0a `func_80109664` was reverted with its local rename when the form check found inherited body issues. The other functions already had behavior comments. No FUNCTIONAL state changes, ABI changes, layout changes or body repairs.

| File | Functions with locals/parameters renamed | Identifiers |
| --- | ---: | ---: |
| `st0b/text.c` | 13 | 16 |
| `st0b/text_80101270.c` | 69 | 96 |
| `st0b/text_8010A110.c` | 70 | 104 |
| `st0b/text_80116A88.c` | 12 | 16 |
| `st0a/text_80108794.c` | 16 | 22 |
| `st0a/text.c` | 4 | 6 |
| `st0a/text_80103168.c` | 15 | 22 |
| `st0a/text_801077D4.c` | 4 | 5 |
| `st0a/text_8010F1F0.c` | 10 | 14 |
| `st0a/text_80113D90.c` | 2 | 3 |
| `st0a/text_80114268.c` | 2 | 2 |

Family audit: the 168 B front-box family is already named `Stg_player_in_front_box` on master (st05, st0c, st12). All family files were clear in farmhits/lane4/lane3/decomp/swfix/lane6 at the census. A dry run of the two scoped copies reaches st0b callers `func_80107A14`, `func_80108804`, `func_801089CC`, `func_8010920C`, whose form findings require body changes; both names remain proposals. The 256 B shot-effect family has master name `Stg_shot_fx_spawn` (st05), but lane3 changes its st17 file, so the st0a copy stays a proposal. No foreign-overlay file was edited.

Protected `func_8010E2D4` remains byte-for-byte unchanged. The other protected symbols are outside these overlays. Frame-only functions st0b `func_80110964`, `func_80110EDC`, `func_80113120` were left alone; `func_801185D4` was also left alone because its frame padding cites a foreign-overlay sibling. No branch-conflict function was found by the required per-file checks.

Reverted local/parameter proposals (the entire function was restored; no body repair):

| File / function | Proposed identifiers | Reason |
| --- | --- | --- |
| `st0b/text_80101270.c:func_80102DD8` | `arg0` → `rec`, `arg1` → `table_state` | inherited form finding (plain form or uncommented required form) |
| `st0b/text_80101270.c:func_80103410` | `arg0` → `rec`, `arg1` → `table_state` | inherited form finding (plain form or uncommented required form) |
| `st0b/text_80101270.c:func_80103C10` | `arg0` → `rec`, `arg1` → `table_state` | inherited form finding (plain form or uncommented required form) |
| `st0b/text_80101270.c:func_8010444C` | `arg0` → `rec`, `arg1` → `table_state` | inherited form finding (plain form or uncommented required form) |
| `st0b/text_80101270.c:func_80105404` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/text_80101270.c:func_80105790` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/text_80101270.c:func_801060F8` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/text_80101270.c:func_80106550` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/text_80101270.c:func_801078B0` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/text_80101270.c:func_80107A14` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/text_80101270.c:func_80107C7C` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/text_80101270.c:func_80107D64` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/text_80101270.c:func_80107F44` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/text_80101270.c:func_80108804` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/text_80101270.c:func_801089CC` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/text_80101270.c:func_80108D24` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/text_80101270.c:func_80108DC8` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/text_80101270.c:func_8010920C` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/text_80101270.c:func_801095B0` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/text_80101270.c:func_80109858` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/text_80101270.c:func_80109A60` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/text_80101270.c:func_80109BB8` | `arg0` → `rec`, `arg1` → `mode` | inherited form finding (plain form or uncommented required form) |
| `st0b/text_80101270.c:func_80102AA8` | `arg0` → `rec`, `temp_s1` → `table_state` | inherited extent/prototype/layout finding |
| `st0b/text_80101270.c:func_80102B30` | `arg0` → `rec`, `temp_s1` → `table_state` | inherited extent/prototype/layout finding |
| `st0b/text_80101270.c:func_80102BDC` | `arg0` → `rec` | inherited extent/prototype/layout finding |
| `st0b/text_80101270.c:func_80102CB4` | `arg0` → `rec` | inherited extent/prototype/layout finding |
| `st0b/text_80101270.c:func_80102F98` | `arg0` → `rec` | inherited extent/prototype/layout finding |
| `st0b/text_80101270.c:func_801030BC` | `arg0` → `rec` | inherited extent/prototype/layout finding |
| `st0b/text_80101270.c:func_80103724` | `arg0` → `rec`, `temp_s1` → `table_state` | inherited extent/prototype/layout finding |
| `st0b/text_80101270.c:func_80103BC8` | `arg0` → `unused`, `arg1` → `table_state`, `arg2` → `index` | inherited extent/prototype/layout finding |
| `st0b/text_80101270.c:func_80103D5C` | `temp_s1` → `table_state` | inherited extent/prototype/layout finding |
| `st0b/text_80101270.c:func_80103DE0` | `arg0` → `rec` | inherited extent/prototype/layout finding |
| `st0b/text_80101270.c:func_80103E68` | `arg0` → `rec` | inherited extent/prototype/layout finding |
| `st0b/text_80101270.c:func_80103F3C` | `arg0` → `rec`, `temp_s1` → `table_state` | inherited extent/prototype/layout finding |
| `st0b/text_80101270.c:func_8010403C` | `arg0` → `rec`, `temp_s1` → `table_state` | inherited extent/prototype/layout finding |
| `st0b/text_80101270.c:func_801040E8` | `arg0` → `rec` | inherited extent/prototype/layout finding |
| `st0b/text_80101270.c:func_801041A8` | `arg0` → `rec`, `temp_s1` → `table_state` | inherited extent/prototype/layout finding |
| `st0b/text_80101270.c:func_80104254` | `arg0` → `rec`, `temp_s1` → `table_state` | inherited extent/prototype/layout finding |
| `st0b/text_80101270.c:func_80104404` | `arg0` → `unused`, `arg1` → `table_state`, `arg2` → `index` | inherited extent/prototype/layout finding |
| `st0b/text_80101270.c:func_801053B0` | `arg0` → `rec` | inherited extent/prototype/layout finding |
| `st0b/text_80101270.c:func_8010552C` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/text_8010A110.c:func_8010A558` | `arg0` → `rec`, `arg1` → `group_index`, `arg2` → `entry_index`, `temp_s0` → `group`, `temp_v1` → `group_entries`, `temp_a2` → `entry_offset`, `temp_s2` → `entry` | inherited extent/prototype/layout finding |
| `st0b/text_8010A110.c:func_8010B320` | `arg0` → `rec` | inherited extent/prototype/layout finding |
| `st0b/text_8010A110.c:func_8010B8D4` | `arg0` → `rec`, `arg1` → `brightness` | inherited extent/prototype/layout finding |
| `st0b/text_8010A110.c:func_8010CC94` | `arg0` → `rec` | inherited extent/prototype/layout finding |
| `st0b/text_8010A110.c:func_8010CD90` | `arg0` → `rec`, `temp_a1` → `animation` | inherited extent/prototype/layout finding |
| `st0b/text_8010A110.c:func_8010CEE0` | `arg0` → `rec`, `temp_s1` → `subrecord`, `temp_s2` → `floor_y`, `temp_v0` → `collision_flags`, `var_v1` → `roll`, `temp_a1` → `animation`, `temp_a1_2` → `current_animation`, `temp_a3` → `effect_flags` | inherited extent/prototype/layout finding |
| `st0b/text_8010A110.c:func_8010DC28` | `arg0` → `rec`, `arg1` → `state_data`, `temp_v0` → `height_step`, `temp_s2` → `motion_result` | inherited extent/prototype/layout finding |
| `st0b/text_8010A110.c:func_8010E574` | `arg0` → `rec` | inherited extent/prototype/layout finding |
| `st0b/text_8010A110.c:func_8010F1F4` | `arg0` → `rec` | inherited extent/prototype/layout finding |
| `st0b/text_8010A110.c:func_80111970` | `arg0` → `rec`, `arg1` → `state_data`, `sp10` → `scale` | inherited extent/prototype/layout finding |
| `st0b/text_8010A110.c:func_80111D44` | `arg0` → `rec`, `arg1` → `unused`, `sp10` → `scale` | inherited extent/prototype/layout finding |
| `st0b/text_8010A110.c:func_8011250C` | `arg0` → `rec`, `arg1` → `state_data` | inherited extent/prototype/layout finding |
| `st0b/text_8010A110.c:func_8011285C` | `arg0` → `rec`, `arg1` → `unused` | inherited D15 carry across store |
| `st0b/text_8010A110.c:func_80113410` | `arg0` → `rec` | inherited extent/prototype/layout finding |
| `st0b/text_8010A110.c:func_8011352C` | `arg0` → `rec` | inherited extent/prototype/layout finding |
| `st0b/text_8010A110.c:func_80114360` | `arg0` → `rec` | inherited extent/prototype/layout finding |
| `st0b/text_8010A110.c:func_80114F54` | `temp_v0` → `angle_step` | inherited extent/prototype/layout finding |
| `st0b/text_8010A110.c:func_8011602C` | `arg0` → `rec`, `arg1` → `angle`, `arg2` → `slot` | inherited D15 carry across store |
| `st0b/text_8010A110.c:func_8010C3B0` | `arg0` → `record_bytes`, `arg1` → `state_data` | inherited form finding (plain form or uncommented required form) |
| `st0b/text_8010A110.c:func_8010C69C` | `arg0` → `rec`, `arg1` → `state_data` | inherited form finding (plain form or uncommented required form) |
| `st0b/text_8010A110.c:func_8010D288` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/text_8010A110.c:func_8010D494` | `arg0` → `rec`, `arg1` → `other` | inherited form finding (plain form or uncommented required form) |
| `st0b/text_8010A110.c:func_8010D8D0` | `arg1` → `state_data` | inherited form finding (plain form or uncommented required form) |
| `st0b/text_8010A110.c:func_8010DA20` | `arg1` → `state_data` | inherited form finding (plain form or uncommented required form) |
| `st0b/text_8010A110.c:func_8010E5F0` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/text_8010A110.c:func_8010F160` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/text_8010A110.c:func_8010F29C` | `arg0` → `rec`, `sp10` → `angles`, `sp18` → `scale`, `temp_s1` → `matrix`, `temp_s0` → `velocity_z`, `temp_s2` → `velocity_x` | inherited form finding (plain form or uncommented required form) |
| `st0b/text_8010A110.c:func_8010F534` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/text_8010A110.c:func_8010FB6C` | `arg0` → `rec`, `temp_a1` → `position_z` | inherited form finding (plain form or uncommented required form) |
| `st0b/text_8010A110.c:func_8011010C` | `arg1` → `rec`, `arg0` → `direction` | inherited form finding (plain form or uncommented required form) |
| `st0b/text_8010A110.c:func_8011083C` | `arg0` → `rec`, `sp28` → `effect_position` | inherited form finding (plain form or uncommented required form) |
| `st0b/text_8010A110.c:func_80111884` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/text_8010A110.c:func_80113848` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/text_8010A110.c:func_8011396C` | `arg0` → `rec`, `temp_v0` → `remaining` | inherited form finding (plain form or uncommented required form) |
| `st0b/text_8010A110.c:func_80113A60` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/text_8010A110.c:func_80114838` | `arg0` → `rec`, `sp10` → `animation_kind` | inherited form finding (plain form or uncommented required form) |
| `st0b/text_8010A110.c:func_80114C94` | `arg0` → `rec`, `temp_a0` → `kind_index`, `temp_a2` → `saved_state`, `temp_v1` → `next_phase` | inherited form finding (plain form or uncommented required form) |
| `st0b/text_8010A110.c:func_80115570` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/text_8010A110.c:func_8010BED8` | `arg0` → `rec`, `arg1` → `state_data` | formlint array-valued variant unavailable |
| `st0b/text_8010A110.c:func_8010E36C` | `arg0` → `rec`, `sp10` → `base_heights` | formlint array-valued variant unavailable |
| `st0b/text_80116A88.c:func_80117938` | `arg0` → `rec`, `temp_v0` → `child` | inherited extent/prototype/layout finding |
| `st0b/text_80116A88.c:func_801170A8` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/text_80116A88.c:func_80117220` | `arg0` → `rec`, `temp_v1` → `state`, `temp_v1_2` → `count` | inherited form finding (plain form or uncommented required form) |
| `st0b/text_80116A88.c:func_80117F0C` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/text_80116A88.c:func_80118404` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/text_80116A88.c:func_80118450` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/text_80116A88.c:func_801184C0` | `temp_v0` → `next_x`, `temp_v1` → `next_y` | inherited form finding (plain form or uncommented required form) |
| `st0b/text_80116A88.c:func_8011850C` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/text_80116A88.c:func_80118730` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/text_80116A88.c:func_80118758` | `arg0` → `rec`, `temp_v1` → `phase` | inherited form finding (plain form or uncommented required form) |
| `st0b/text_80116A88.c:func_801187D4` | `arg0` → `rec`, `temp_v1` → `phase` | inherited form finding (plain form or uncommented required form) |
| `st0b/text_80116A88.c:func_80118824` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/text_80116A88.c:func_801186E8` | `arg0` → `entry` | inherited D15 carry across store |
| `st0b/text_80118D40.c:func_80118D40` | `arg0` → `handler` | inherited D15 carry across store |
| `st0a/text.c:func_80101DA8` | `arg0` → `header` | inherited extent/prototype/layout finding |
| `st0a/text.c:func_80102F58` | `arg2` → `unused`, `arg1` → `owner_bytes` | inherited extent/prototype/layout finding |
| `st0a/text.c:func_80103098` | `arg2` → `counters`, `arg1` → `owner_bytes` | inherited extent/prototype/layout finding |
| `st0a/text_80103168.c:func_80103384` | `arg2` → `counters`, `arg1` → `owner_bytes` | inherited extent/prototype/layout finding |
| `st0a/text_80103168.c:func_80103530` | `arg2` → `counters`, `arg1` → `owner_bytes` | inherited extent/prototype/layout finding |
| `st0a/text_80103168.c:func_80103C58` | `arg1` → `unused` | inherited form finding (plain form or uncommented required form) |
| `st0a/text_80103168.c:func_80107330` | `arg1` → `mode` | inherited form finding (plain form or uncommented required form) |
| `st0a/text_801077D4.c:func_80107ECC` | `arg0` → `record_bytes`, `arg1` → `enabled` | inherited extent/prototype/layout finding |
| `st0a/text_801077D4.c:func_80107EEC` | `arg0` → `record_bytes`, `arg1` → `enabled` | inherited extent/prototype/layout finding |
| `st0a/text_801077D4.c:func_801080B8` | `arg1` → `result` | inherited extent/prototype/layout finding |
| `st0a/text_80108794.c:func_80109664` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0a/text_80108794.c:func_8010A424` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0a/text_80108794.c:func_8010E95C` | `arg1` → `unused` | inherited form finding (plain form or uncommented required form) |
| `st0a/text_80108794.c:func_8010ED90` | `arg1` → `index` | formlint array-valued variant unavailable |
| `st0a/text_8010F1F0.c:func_8011092C` | `arg1` → `rec`, `arg0` → `direction` | inherited form finding (plain form or uncommented required form) |
| `st0b/text.c:func_80100A64` | `var_a0` → `request` | inherited form finding (plain form or uncommented required form) |
| `st0b/text.c:func_80100AF8` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/text.c:func_80100FDC` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |


## m7-solsw123 r1

No promotions or renames. All 15 assigned st1a functions remain FUNCTIONAL after baseline/history screening and eight new, non-matching halfword-store probes. No new name is sufficiently established for a names-table row. See `docs/hard-m7-solsw123.md` for the per-function rulings and untouched family copies.


## m7-solsw124 r1

No function was promoted in this bounded retry. All 12 pool functions retain their existing
comments, names, locals, FUNCTIONAL guards and fixtures; no naming-table row or rename is
introduced. Measurements and refusal reasons are in `docs/hard-m7-solsw124.md`.

## m7-solsw128 r1

No function was promoted during the bounded retry pass. No naming pass or rename was applied; existing names and comments remain. The function dispositions and measured fresh probes are in `docs/hard-m7-solsw128.md`. No new names-table row is needed.

## m7-solsw130 r1

No promotions or naming changes. All nine assigned functions remain FUNCTIONAL;
four received new typed-store probes and five were screened against prior attempts.
The existing names, comments, locals and naming-table rows are unchanged.
Measurements and refusal reasons are in `docs/hard-m7-solsw130.md`.

## m7-solsw131 r1

Bounded retry pass: 0 promoted, 9 unchanged FUNCTIONAL, 0 untried.
All nine assigned C baselines match only with refused D12 or D14 forms.
No function finished as MATCHING, so no new naming pass, symbol rename,
or names-table proposal is warranted. Existing names, comments, locals,
and member tokens are unchanged. Measurements and refusal reasons:
`docs/hard-m7-solsw131.md`; final checks: `.team/m7-solsw131-report.md`.


## m7-solsw132 r1

All nine assigned functions remain unchanged FUNCTIONAL after bounded retries;
see `docs/hard-m7-solsw132.md`. No function was promoted, renamed or given a
new proposal. Existing comments, local names, members and naming-table rows
are unchanged. There is no completed conversion requiring a new naming pass.

## m7-solsw134 r1

No functions promoted: eight fresh typed-store misses and one prior-form screen
remain unchanged FUNCTIONAL (`docs/hard-m7-solsw134.md`). No new function,
global, or field name is established, so no names-table row or naming-only
source change is added. Existing comments and fixtures are unchanged.

## m7-solsw137 r1

No FUNCTIONAL-to-MATCHING promotion in this bounded retry pool. All nine
functions, existing human comments, variable names, symbol names and fixtures
remain unchanged. No naming-table row or new proposal is warranted; the
per-function dispositions and fresh measurements are in
`docs/hard-m7-solsw137.md`.

## m7-solsw138 r1

Nine FUNCTIONAL-to-MATCHING candidates screened; none promoted. Eight fresh
typed-halfword replacements miss, and one identical prior attempt was excluded.
The existing +0x15C word stores remain refused under D14. No symbols, locals,
comments, fields or naming-table rows changed. See `docs/hard-m7-solsw138.md`.

## m7-solsw133 r1

st13 `func_80111E90` now uses the existing typed `StgLiftSub` view for five distinct fields.
Its parameter `obj` stays; locals `g` and `count` become `sub` and `countdown`.
A short current summary accompanies the existing long comment. The actor kind is unknown,
so the function and its offset-named fields retain their names. The st00 family member
`func_8010AD08` is outside the pool and is listed only. The existing
`src/pc/functest/st13_func_80111E90.c` equivalence fixture is kept unchanged.


## m7-solsw136 r1

The promoted st1a `func_80118440` keeps its address name because the object kind
and state-table meanings are unidentified. Its existing four-line behaviour
comment is retained; locals/parameter are now `header`, `obj`, `anim_id`, and
`cursor_block`. The typed `StgAnimCursorBlock` names the two real fields at +2
and +0x12 used by this step. Shared globals and fields keep their names; changing
them would reach outside the pool. The existing `st1a_func_80118440` fixture is
retained unchanged as regression coverage. No other function received a naming
pass because no other pool function was promoted.

## m7-solsw127 r1

`st0d:func_80102068` is MATCHING with the typed init cursor supplying both the handler argument and `f02`. The existing behaviour comment stays; parameters and locals are now `obj`, `animation`, and `init`. The actor kind is not identified, so the function retains its address name; `D_8010D440`, the scene-work declaration, and shared member names retain their spellings. The identical st17 `func_80108A28` is outside the pool and was not edited. The existing `st0d_func_80102068` equivalence fixture is retained.

`st0d:func_80103828` is also MATCHING. It passes the actual `f4E0` aggregate directly to both typed callees; no init address local remains. Its parameter and local are `obj` and `animation`. The existing behaviour comment stays, and the actor kind remains unidentified, so the function and shared symbols retain their names. The existing `st0d_func_80103828` fixture is retained.

## m7-solsw129 r1

`support func_801D8704` is MATCHING using the existing `SupCmd` layout. The naming pass adds a short comment identifying the second SUPPORT model initializer and its timer, and names the pointer argument `record` and the typed local `cmd`; `fix_x`, `fix_y` and `fix_z` already describe their roles. The existing long behavior comment is retained. The model identity and the shared timer's wider meaning are not established, so no global or field is renamed.

`Support_model_b_init` remains a proposed row in `docs/naming.md`: a rename would change `src/pc/functest/support_func_801D8704.c`, outside the assigned source pool. The existing equivalence fixture remains registered and unchanged for the orchestrator's final tests. No other pool function was promoted or renamed.

## m7-solsw125 r1

`st1a func_801146D8` keeps its existing behaviour comment and readable `rec`, `anim`,
`sub_rec` and `scene` locals; the input header is now `header`. The actor's identity
is not established by its scene-counter script, so its `func_` name stays. The
shared scene record keeps its existing symbol; no shared field or symbol is renamed.
The existing equivalence fixture is retained for regression coverage.

`st1a func_80114CB8` keeps its existing behaviour comment; its parameter and locals
are `header`, `rec`, `anim` and `cursor`. Its actor is known only by its dispatch
table and message cursors, so the function and shared globals keep their names.
The existing equivalence fixture is retained.

`st1a func_80115970` keeps its existing behaviour comment and now uses `header`,
`rec`, `anim` and `cursor`, matching the roles in func_80114CB8. Its actor and
dispatch-table identity remain unknown, so no shared symbol or field is renamed.
The existing equivalence fixture is retained.

`st1a func_801169B0` keeps its existing behaviour comment and uses `rec`,
`hit_meter`, `turn`, `damage`, `start_recoil` and `tail` for its locals. The new local
`Stg1aActorTail` view covers the actual words, bearing position and pursuit counters
at actor +0x4E0; only the position has a semantic field name (`bearing_pos`). The
actor's identity is unknown, so its function, table globals and shared fields keep
their names. There was no dedicated fixture for this function to retire.

`st1a func_80116EBC` keeps its existing behaviour comment and uses `rec`, `player`,
`tail`, `new_heading`, `in_window`, `action_wait`, `flagged_frames`, `step_wait`,
`heading_bits`, `reference_bits`, `heading_delta` and `delta_magnitude`. Its actor
identity and the meanings of the tail's flags remain unknown, so its function and
shared fields keep their names. `Player_heading` is a proposal row in naming.md: its
shared users are outside this pool. The existing equivalence fixture is retained.

## m7-solsw126 r1

`st1d:func_8010253C` stays FUNCTIONAL (D7): the trial promotion was refused in review (the match needed the D7 one-use pointer behind the overlapping `StgSpawnCfg` view), and the conversion and its local renames were reverted. The behaviour-based name `Stg_link_wait_step` remains proposed in `docs/naming.md`; the symbol is unchanged. No pool function is newly finished.

## m7-names21 r1

Naming-only pass in st14, then st05, from master merge `2a82a36ad8446eb6d5aeaa8b0be27aae32b75007`. The per-function identifier substitutions below, reversed only in code tokens outside member access, and removal of the one added comment restore every edited source file byte for byte to that base. Existing comments, strings, member tokens, declarations, types, expressions and statement order are preserved. No function, global, field or filename was renamed.

Each file was checked against solsw123 through solsw138 and farmhits/lane4/lane3/decomp/swfix/lane6 before editing and again before its commit. Their scoped differences were declarations outside the edited function bodies; no edited function overlapped another lane. Shared-family symbol names remain proposals when any family file is busy. No name reaches lane1's st1a work. All protected functions and the 248 B frame family remain untouched.

### st14/text_8010CB98.c

56 functions; 70 local/parameter identifiers. Roles follow the existing types, accesses and calls; unknown object identities retain address/offset names.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_8010D1E4` | `arg0` → `rec` |
| `func_8010D6C0` | `arg0` → `rec` |
| `func_8010D7D8` | `arg0` → `rec` |
| `func_8010D834` | `arg0` → `rec` |
| `func_8010DB28` | `arg0` → `rec` |
| `func_8010DCCC` | `arg0` → `rec` |
| `func_8010E1AC` | `arg0` → `rec` |
| `func_8010E28C` | `arg0` → `rec`, `temp_s1` → `subrecord` |
| `func_8010E3EC` | `arg0` → `rec` |
| `func_8010E594` | `arg0` → `unused`, `arg2` → `table_index` |
| `func_8010EA18` | `arg0` → `rec` |
| `func_8010EB70` | `arg0` → `rec` |
| `func_8010EFF8` | `arg0` → `rec` |
| `func_8010F0F0` | `arg0` → `rec` |
| `func_8010F110` | `arg0` → `rec` |
| `func_8010F268` | `arg0` → `rec` |
| `func_8010F424` | `arg0` → `rec` |
| `func_8010F4C4` | `arg0` → `rec` |
| `func_8010F4F4` | `arg0` → `rec` |
| `func_8010F5E8` | `arg0` → `rec` |
| `func_8010F660` | `arg0` → `rec` |
| `func_8010F6C8` | `arg0` → `rec` |
| `func_8010F888` | `arg0` → `rec` |
| `func_8010F8B8` | `arg0` → `rec` |
| `func_8010F8E4` | `arg0` → `rec` |
| `func_8010F900` | `arg0` → `rec` |
| `func_8010F934` | `arg0` → `rec` |
| `func_8010F9F8` | `arg0` → `rec` |
| `func_8010FBB8` | `arg0` → `rec`, `sp10` → `unused_frame` |
| `func_80110024` | `arg0` → `rec`, `sp10` → `unused_frame` |
| `func_80110130` | `arg0` → `rec`, `sp10` → `unused_frame` |
| `func_801103C4` | `arg0` → `rec`, `sp10` → `unused_frame` |
| `func_80110510` | `arg0` → `rec` |
| `func_801108A0` | `arg0` → `rec`, `arg1` → `effect` |
| `func_801108F8` | `arg0` → `rec`, `arg1` → `effect` |
| `func_80110E98` | `arg0` → `rec` |
| `func_801110B0` | `arg0` → `rec` |
| `func_801112E8` | `arg0` → `record_bytes` |
| `func_8011130C` | `arg0` → `record_bytes` |
| `func_801119D0` | `arg0` → `rec` |
| `Stg_anim_start` | `arg0` → `rec` |
| `func_80112500` | `arg0` → `rec` |
| `Stg_anim_palette_step` | `arg0` → `rec`, `sp10` → `unused_frame` |
| `func_8011284C` | `arg0` → `rec` |
| `func_80112DCC` | `arg0` → `rec` |
| `func_80113084` | `arg0` → `record` |
| `func_80113148` | `arg0` → `rec` |
| `func_8011323C` | `arg0` → `rec` |
| `func_80113290` | `arg0` → `rec` |
| `func_80113338` | `arg0` → `hdr` |
| `func_80111C7C` | `arg0` → `rec` |
| `func_80112C00` | `arg0` → `rec` |
| `func_8010DA30` | `arg0` → `rec`, `arg1` → `probe_range`, `arg2` → `turn_step`, `sp10` → `probe_result`, `sp20` → `probe_args` |
| `func_8010FDB0` | `arg0` → `rec`, `sp10` → `unused_frame` |
| `func_80111E7C` | `arg0` → `rec` |
| `func_8010EE98` | `arg0` → `record` |

### st14/text_801011D4.c

27 functions; 31 local/parameter identifiers. Roles follow the existing types, accesses and calls; unknown object identities retain address/offset names.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_801011D4` | `arg0` → `rec` |
| `func_80101C64` | `arg0` → `rec` |
| `func_80101DCC` | `temp_s0` → `matrix` |
| `func_80101E40` | `arg0` → `rec` |
| `func_80102368` | `arg0` → `rec` |
| `func_801028D8` | `arg0` → `rec` |
| `func_80102B7C` | `arg0` → `rec` |
| `func_80102D04` | `arg0` → `rec` |
| `func_80102D5C` | `arg0` → `rec` |
| `func_80102EE4` | `arg0` → `rec` |
| `func_80102F6C` | `arg0` → `rec` |
| `func_80103694` | `arg0` → `record_bytes` |
| `func_80104314` | `arg0` → `unused`, `arg1` → `rows_address` |
| `func_801047EC` | `arg0` → `rec` |
| `func_80104A6C` | `arg0` → `rec` |
| `func_801051A8` | `arg0` → `rec` |
| `func_80105344` | `arg0` → `rec` |
| `func_80106418` | `arg0` → `record_bytes` |
| `func_80106438` | `arg0` → `rec`, `temp_a0` → `group_words`, `temp_v0` → `remaining`, `var_v0` → `condition` |
| `func_80101EB4` | `arg0` → `fx` |
| `func_8010360C` | `arg0` → `rec` |
| `func_80103DA4` | `arg0` → `rec` |
| `func_8010520C` | `arg0` → `fx` |
| `func_80105E20` | `arg0` → `rec` |
| `func_80104808` | `arg0` → `rec` |
| `func_80105898` | `arg0` → `rec` |
| `func_801035E4` | `arg0` → `effect_bytes` |

### st14/text_80108290.c

46 functions; 53 local/parameter identifiers. Roles follow the existing types, accesses and calls; unknown object identities retain address/offset names.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_801086C8` | `arg1` → `unused` |
| `func_80108A8C` | `arg0` → `rec` |
| `func_80108C08` | `arg0` → `rec`, `temp_v1` → `hit_word`, `temp_a2` → `damage` |
| `func_80109CB4` | `arg0` → `rec` |
| `func_80109EA4` | `arg0` → `rec` |
| `func_80109F08` | `arg0` → `rec` |
| `func_80109F60` | `arg0` → `rec` |
| `func_8010A02C` | `arg0` → `rec` |
| `func_8010A248` | `arg0` → `rec` |
| `func_8010A360` | `arg0` → `rec` |
| `func_8010A4D0` | `arg0` → `rec` |
| `func_8010A5C4` | `arg0` → `rec` |
| `func_8010A830` | `arg0` → `rec` |
| `func_8010A84C` | `arg0` → `rec` |
| `func_8010A874` | `arg0` → `rec` |
| `func_8010A8AC` | `arg0` → `rec` |
| `func_8010ADEC` | `arg0` → `rec` |
| `func_8010AED0` | `arg0` → `rec` |
| `func_8010AF40` | `arg0` → `rec` |
| `func_8010B214` | `arg0` → `rec`, `temp_v0` → `effect` |
| `func_8010B490` | `arg0` → `rec` |
| `func_8010B4F8` | `arg0` → `rec` |
| `func_8010B5B0` | `arg0` → `rec` |
| `func_8010B650` | `arg0` → `rec` |
| `func_8010BDD0` | `arg0` → `rec` |
| `func_8010BE08` | `arg0` → `rec`, `temp_v0` → `remaining` |
| `func_8010BE54` | `arg0` → `rec`, `temp_v0` → `remaining` |
| `func_8010BEE4` | `arg0` → `rec` |
| `func_8010BF48` | `arg0` → `rec` |
| `func_8010C280` | `arg0` → `rec` |
| `func_8010C35C` | `arg0` → `rec` |
| `func_8010C39C` | `arg0` → `rec` |
| `func_8010C41C` | `arg0` → `rec` |
| `func_8010C490` | `arg0` → `rec` |
| `func_8010C4B4` | `arg0` → `rec` |
| `func_8010C50C` | `arg0` → `rec` |
| `func_8010C524` | `arg0` → `rec` |
| `func_8010C584` | `arg0` → `rec` |
| `func_8010C70C` | `arg0` → `rec` |
| `func_80108B70` | `arg0` → `rec`, `sp10` → `probe_result`, `sp20` → `probe_args` |
| `func_801091D8` | `arg0` → `record_bytes` |
| `func_8010A298` | `arg0` → `rec` |
| `func_8010A788` | `arg0` → `rec` |
| `func_80108B04` | `arg0` → `record_bytes` |
| `func_80109F90` | `arg0` → `record_bytes` |
| `func_8010B450` | `arg0` → `record_bytes` |

### st14/text_80106850.c

4 functions; 4 local/parameter identifiers. Roles follow the existing types, accesses and calls; unknown object identities retain address/offset names.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_80106B74` | `arg0` → `rec` |
| `func_80108028` | `temp_a1` → `saved_word28` |
| `func_80106850` | `arg0` → `rec` |
| `func_80107208` | `arg0` → `rec` |

### st14/text.c

6 functions; 6 local/parameter identifiers. Roles follow the existing types, accesses and calls; unknown object identities retain address/offset names.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_80100448` | `arg0` → `rec` |
| `func_801004B4` | `arg0` → `rec` |
| `func_801004E4` | `arg0` → `rec` |
| `func_80100514` | `arg0` → `rec` |
| `func_80100784` | `arg0` → `rec` |
| `func_80100C9C` | `arg0` → `rec` |

### st14/text_80100D00.c

3 functions; 4 local/parameter identifiers. Roles follow the existing types, accesses and calls; unknown object identities retain address/offset names.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_80100D00` | `arg0` → `rec` |
| `func_80100F7C` | `arg0` → `rec` |
| `func_80101024` | `arg0` → `rec`, `temp_a0` → `linked_rec` |

### st05/text_8011A194.c

9 functions; 15 local/parameter identifiers. Roles follow the existing types, accesses and calls; unknown object identities retain address/offset names.

One new short human comment on `func_8012478C` describes its vertical offset, turns, collision query and floor-height path. Its identity remains unknown. Other edited functions retain their existing behavior comments.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_8011C9B0` | `arg0` → `rec` |
| `func_80120724` | `arg0` → `rec` |
| `func_80121314` | `arg0` → `rec` |
| `func_80121B70` | `arg0` → `rec`, `sp10` → `unused_frame` |
| `func_801220E8` | `arg0` → `rec`, `sp10` → `unused_frame` |
| `func_8012237C` | `arg0` → `rec` |
| `func_8012478C` | `r` → `rec`, `h` → `floor_height_bits`, `d` → `height_delta`, `hit` → `collision_flags`, `step` → `velocity_step` |
| `func_801251FC` | `arg0` → `rec` |
| `func_80121D68` | `arg0` → `rec` |

### st05/text.c

3 functions; 4 local/parameter identifiers. Roles follow the existing types, accesses and calls; unknown object identities retain address/offset names.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_801016F0` | `temp_v0` → `first_rec`, `temp_v0_2` → `second_rec` |
| `func_801019DC` | `arg0` → `rec` |
| `func_80103E68` | `arg0` → `sequence` |

### st05/text_80116F7C.c

5 functions; 10 local/parameter identifiers. Roles follow the existing types, accesses and calls; unknown object identities retain address/offset names.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_80117130` | `arg0` → `rec` |
| `func_80118748` | `arg0` → `rec` |
| `func_801187DC` | `arg0` → `rec`, `temp_v0` → `yaw_sum`, `temp_v1` → `phase` |
| `func_80118BD0` | `arg0` → `rec`, `temp_v0` → `frame`, `temp_v0_2` → `effect` |
| `func_8011986C` | `arg0` → `rec`, `arg1` → `unused` |

### st05/text_8012BD2C.c

1 functions; 1 local/parameter identifiers. Roles follow the existing types, accesses and calls; unknown object identities retain address/offset names.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_8012D5B4` | `arg0` → `rec` |

### Deferred work

Family 217: st14 `func_8010A138` has the master st13 name `Stg_state_tint_step` (st1d also has `Stg_state_tint_step_alt`). It dispatches state handlers and updates tint bytes. swfix changes the st09 and st13 family files, so the name stays proposed. Family 572: st05 `func_80118D74` computes the square root of the sum of three squared coordinate differences; master calls it `Math_distance_3s16`. swfix changes the st05 and shl_05 family files, so that name also stays proposed. Other scoped copies with named master family members already carry their family names. Neither proposed rename was applied.

Entire functions were restored when a naming edit selected an inherited lint issue. These are proposals only; the naming pass makes no body repairs. The original function, including all comments and identifiers, remains unchanged for every row below.

| File / function | Proposed identifiers | Reason |
| --- | --- | --- |
| `st14/text_8010CB98.c:func_801123AC` | `arg0` → `rec` | inherited extent/prototype/layout finding |
| `st14/text_8010CB98.c:func_8010D8FC` | `arg0` → `rec`, `temp_v0` → `effect_bytes` | inherited extent/prototype/layout finding |
| `st14/text_8010CB98.c:func_801131F0` | `arg0` → `rec`, `var_v0` → `inside` | inherited form finding (plain form or required form without figures/comment) |
| `st14/text_8010CB98.c:func_801131A4` | `arg0` → `rec`, `var_v0` → `inside` | inherited form finding (plain form or required form without figures/comment) |
| `st14/text_8010CB98.c:func_80113110` | `arg0` → `rec` | inherited form finding (plain form or required form without figures/comment) |
| `st14/text_8010CB98.c:func_80110970` | `arg0` → `rec` | inherited form finding (plain form or required form without figures/comment) |
| `st14/text_8010CB98.c:func_8010E95C` | `arg0` → `rec` | inherited form finding (plain form or required form without figures/comment) |
| `st14/text_8010CB98.c:func_8010E8C8` | `arg0` → `rec` | inherited form finding (plain form or required form without figures/comment) |
| `st14/text_8010CB98.c:func_8010E5DC` | `arg0` → `record`, `arg1` → `selection_pair` | inherited form finding (plain form or required form without figures/comment) |
| `st14/text_8010CB98.c:func_8010E454` | `temp_s1` → `subrecord` | inherited form finding (plain form or required form without figures/comment) |
| `st14/text_8010CB98.c:func_8010E304` | `temp_s1` → `subrecord` | inherited form finding (plain form or required form without figures/comment) |
| `st14/text_8010CB98.c:func_8010DEF8` | `arg0` → `rec` | inherited form finding (plain form or required form without figures/comment) |
| `st14/text_8010CB98.c:func_8010D890` | `arg0` → `pos` | inherited form finding (plain form or required form without figures/comment) |
| `st14/text_8010CB98.c:func_8010D374` | `arg0` → `rec` | inherited form finding (plain form or required form without figures/comment) |
| `st14/text_8010CB98.c:func_80111E10` | `arg0` → `record_bytes` | inherited extent/prototype/layout finding |
| `st14/text_8010CB98.c:func_80112ECC` | `arg0` → `rec` | inherited form finding (plain form or required form without figures/comment) |
| `st14/text_801011D4.c:func_8010178C` | `arg0` → `rec` | inherited extent/prototype/layout finding |
| `st14/text_801011D4.c:func_80106568` | `arg0` → `rec` | inherited extent/prototype/layout finding |
| `st14/text_801011D4.c:func_801035A8` | `arg0` → `rec`, `temp_v0` → `angle` | inherited form finding (plain form or required form without figures/comment) |
| `st14/text_801011D4.c:func_80105FC4` | `arg0` → `rec` | inherited extent/prototype/layout finding |
| `st14/text_801011D4.c:func_801061B4` | `arg0` → `rec` | inherited form finding (plain form or required form without figures/comment) |
| `st14/text_80108290.c:func_80108D50` | `arg0` → `rec`, `temp_v0` → `effect_bytes` | inherited extent/prototype/layout finding |
| `st14/text_80108290.c:func_80109B0C` | `arg0` → `rec`, `temp_s1` → `colour_bytes` | inherited extent/prototype/layout finding |
| `st14/text_80108290.c:func_8010C148` | `arg0` → `rec`, `var_a0` → `play_sound`, `var_s1` → `advance_state`, `temp_v0` → `remaining`, `temp_v1` → `animation_frame`, `temp_v2` → `state`, `temp_v3` → `descriptor_value`, `temp_s2` → `group_bytes` | inherited extent/prototype/layout finding |
| `st14/text_80108290.c:func_8010CAAC` | `arg0` → `rec`, `temp_a0` → `probe_flags`, `temp_v0` → `remaining`, `temp_v1_2` → `flags`, `temp_s1` → `group_words` | inherited form finding (plain form or required form without figures/comment) |
| `st14/text_80108290.c:func_8010C830` | `arg0` → `rec`, `temp_v1` → `previous_x`, `var_a1` → `crossing` | inherited form finding (plain form or required form without figures/comment) |
| `st14/text_80108290.c:func_8010C550` | `arg0` → `rec` | inherited form finding (plain form or required form without figures/comment) |
| `st14/text_80108290.c:func_8010C2BC` | `arg0` → `rec`, `temp_v0` → `remaining` | inherited form finding (plain form or required form without figures/comment) |
| `st14/text_80108290.c:func_8010C068` | `arg0` → `rec`, `var_a1` → `play_sound`, `temp_v0` → `remaining`, `temp_v1` → `animation_frame`, `temp_v2` → `state`, `temp_v3` → `descriptor_value` | inherited form finding (plain form or required form without figures/comment) |
| `st14/text_80108290.c:func_8010BBBC` | `arg0` → `rec`, `temp_s0` → `position`, `temp_v0` → `heading_result` | inherited form finding (plain form or required form without figures/comment) |
| `st14/text_80108290.c:func_8010AE34` | `arg0` → `rec`, `temp_v0` → `vertical_speed` | inherited form finding (plain form or required form without figures/comment) |
| `st14/text_80108290.c:func_8010AC08` | `arg0` → `rec`, `temp_s1` → `floor_y`, `temp_v0` → `blue`, `temp_v0_2` → `faded_blue` | inherited form finding (plain form or required form without figures/comment) |
| `st14/text_80108290.c:func_80108E68` | `arg0` → `rec` | inherited form finding (plain form or required form without figures/comment) |
| `st14/text_80108290.c:func_80108C70` | `arg0` → `out_pos`, `arg1` → `angle_y`, `arg2` → `offset_z`, `arg3` → `offset_y`, `arg4` → `offset_x`, `var_a0` → `rotation_y`, `var_s1` → `distance_x`, `var_s2` → `distance_z` | inherited form finding (plain form or required form without figures/comment) |
| `st14/text_80108290.c:func_801089B0` | `temp_v0` → `remaining` | inherited form finding (plain form or required form without figures/comment) |
| `st14/text_80108290.c:func_80108940` | `arg0` → `rec` | inherited form finding (plain form or required form without figures/comment) |
| `st14/text_80108290.c:func_80109E1C` | `arg0` → `record_bytes` | inherited form finding (plain form or required form without figures/comment) |
| `st14/text_80106850.c:func_8010770C` | `arg0` → `rec` | inherited extent/prototype/layout finding |
| `st14/text_80106850.c:func_80107D64` | `arg0` → `rec` | inherited extent/prototype/layout finding |
| `st14/text_80106850.c:func_80107440` | `arg0` → `rec` | inherited extent/prototype/layout finding |
| `st14/text_80106850.c:func_801079B0` | `arg0` → `rec` | inherited extent/prototype/layout finding |
| `st14/text_80106850.c:func_80107C2C` | `arg0` → `rec` | inherited extent/prototype/layout finding |
| `st14/text_80106850.c:func_801080F4` | `arg0` → `rec`, `sp18` → `offset_position` | inherited extent/prototype/layout finding |
| `st14/text_80106850.c:func_80107108` | `arg0` → `rec` | inherited form finding (plain form or required form without figures/comment) |
| `st14/text.c:func_80100B88` | `arg0` → `rec` | inherited form finding (plain form or required form without figures/comment) |
| `st14/text.c:func_80100A54` | `arg0` → `rec`, `temp_v1` → `phase` | inherited form finding (plain form or required form without figures/comment) |
| `st14/text_80100D00.c:func_801010A8` | `arg0` → `rec`, `temp_a0` → `linked_rec` | inherited form finding (plain form or required form without figures/comment) |
| `st05/text_8011A194.c:func_80124E88` | `arg0` → `rec`, `temp_v0` → `fixed_x`, `temp_v1` → `fixed_z`, `temp_v0_2` → `floor_y`, `temp_v0_3` → `fixed_y` | inherited extent/prototype/layout finding |
| `st05/text_8011A194.c:func_801260D0` | `arg0` → `rec` | inherited extent/prototype/layout finding |
| `st05/text_8011A194.c:func_8012A920` | `arg0` → `rec` | inherited extent/prototype/layout finding |
| `st05/text_8011A194.c:func_8012649C` | `arg0` → `rec`, `temp_s1` → `player_bytes` | inherited extent/prototype/layout finding |
| `st05/text_8011A194.c:func_801200DC` | `arg0` → `block_bytes`, `arg1` → `table_index` | inherited extent/prototype/layout finding |
| `st05/text.c:func_801017C4` | `arg0` → `rec`, `temp_v1` → `phase` | inherited extent/prototype/layout finding |
| `st05/text_801060D4.c:func_8010A814` | `arg0` → `rec` | inherited extent/prototype/layout finding |
| `st05/text_8010C8A0.c:func_8010DA10` | `arg0` → `rec` | inherited extent/prototype/layout finding |
| `st05/text_8010C8A0.c:func_8010DDDC` | `arg0` → `rec` | inherited extent/prototype/layout finding |
| `st05/text_8010C8A0.c:func_8010F710` | `arg0` → `rec` | inherited extent/prototype/layout finding |
| `st05/text_80116F7C.c:func_80117490` | `arg0` → `rec`, `temp_a1` → `animation` | inherited extent/prototype/layout finding |
| `st05/text_80113E6C.c:func_801143D8` | `arg0` → `rec`, `temp_v0` → `timer`, `temp_v0_2` → `secondary_timer`, `var_v0` → `flags`, `temp_s1` → `subrecord` | inherited extent/prototype/layout finding |
| `st05/text_80113E6C.c:func_801144D4` | `arg0` → `rec`, `temp_v0` → `timer`, `temp_v0_2` → `secondary_timer`, `var_v0` → `flags`, `temp_s1` → `subrecord` | inherited extent/prototype/layout finding |
| `st05/text_80113E6C.c:func_80116B70` | `arg0` → `rec`, `temp_a1` → `animation` | inherited extent/prototype/layout finding |
| `st05/text_8012BD2C.c:func_8012C9EC` | `arg0` → `rec` | inherited extent/prototype/layout finding |
| `st05/text_8010AECC.c:func_8010BD0C` | `arg0` → `rec`, `temp_a1` → `animation` | inherited extent/prototype/layout finding |
| `st05/text_8010AECC.c:func_8010C1A8` | `arg0` → `rec` | inherited extent/prototype/layout finding |
| `st05/text_80110D38.c:func_8011161C` | `arg0` → `rec`, `arg1` → `collision_flags_out` | inherited extent/prototype/layout finding |
| `st05/text_80110D38.c:func_8011178C` | `arg0` → `rec`, `temp_v0` → `height_bits`, `temp_v1` → `next_handler` | inherited extent/prototype/layout finding |
| `st05/text_80110214.c:func_80110970` | `arg0` → `rec` | inherited extent/prototype/layout finding |

Remaining work per overlay: st14 retains the deferred functions above and the busy tint family; st05 retains its deferred functions and the busy distance family. Any remaining short identifiers not tied to a certain role are preserved. Pre-existing behavioral prose was not rewritten. The st14 `func_8010E454` comment/name proposal also awaits its inherited form findings. Protected st14 `func_8010D984` and `func_8010D9F8` remain assembly; the other explicitly protected symbols are outside the edited definitions. Final check results and the exact tested revision are recorded in the task report.

Final review follow-up: the new `func_8012478C` human comment is above its FUNCTIONAL `#ifdef NON_MATCHING` guard, as the naming rule requires. The two naming-table proposals use full behavior sentences. No additional names or behavior changes.
## m7-names20 r1: st1a (2026-11-06)

Naming-only cleanup, largest remaining default-name units first. Existing comments, member spellings, types and executable forms are preserved. Local roles follow their declarations, stores and named calls; no function, global or field symbol is renamed. Families reaching other lanes remain deferred. Required checks and exact Tested SHA are in `.team/m7-names20-r1-report.md`.

### text_8010C530.c

| Function | Applied local/parameter names or proposal | Evidence / disposition |
|---|---|---|
| `func_8010C530` | `arg0` → `obj`, `arg1` → `other`, `arg2` → `state_out` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010C688` | `arg0` → `obj`, `arg1` → `other`, `arg2` → `state_out` | Proposal only; existing required device lacks its own codegen comment: reread `other->f09` x3 cached in a new local of the field's own type; existing required device lacks its own codegen comment: reread `other->f10` x3 cached in a new local of the field's own type |
| `func_8010C784` | `arg0` → `obj`, `arg1` → `other`, `arg2` → `state_out` | Proposal only; existing required device lacks its own codegen comment: reread `other->f09` x4 cached in a new local of the field's own type; existing required device lacks its own codegen comment: reread `other->f10` x4 cached in a new local of the field's own type |
| `func_8010C8A0` | `arg0` → `obj`, `temp_v0` → `delay`, `temp_v0_2` → `delay_left`, `var_a0` → `next_value` | Proposal only; existing required device lacks its own codegen comment: local `delay_left`: s8 -> s32; existing required device lacks its own codegen comment: local `next_value`: u8 -> u32; existing required device lacks its own codegen comment: local `next_value`: u8 -> s32; existing gated device has a plain matching alternative: cast `(u8)` removed; existing gated device has a plain matching alternative: cast `(s8)` removed |
| `func_8010C96C` | `arg0` → `obj` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010CA38` | `arg0` → `obj`, `sp18` → `offset` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010D00C` | `arg0` → `obj`, `temp_s1` → `group` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010D284` | `arg0` → `obj` | Proposal only; existing required device lacks its own codegen comment: local `left`: u8 -> u32; existing required device lacks its own codegen comment: local `left`: u8 -> s32 |
| `func_8010D2F4` | `arg0` → `obj` | Proposal only; existing required device lacks its own codegen comment: mask `& 0xFF` removed; existing required device lacks its own codegen comment: reread `obj->state` x2 cached in a new local of the field's own type |
| `func_8010D3D0` | `arg0` → `obj` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010D448` | `arg0` → `obj` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010D4B4` | `arg0` → `obj`, `sp10` → `result_words`, `sp20` → `test_params` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010D5B4` | `arg0` → `out_pos`, `arg1` → `heading`, `arg2` → `forward`, `arg3` → `height`, `arg4` → `lateral`, `var_a0` → `adjusted_heading`, `var_s2` → `forward_offset`, `var_s1` → `lateral_offset` | Proposal only; existing required device lacks its own codegen comment: local `forward_offset`: s16 -> s32; existing required device lacks its own codegen comment: local `lateral_offset`: s16 -> s32 |
| `func_8010D694` | `arg0` → `obj`, `temp_v0` → `spawned` | Proposal only; existing gated device has a plain matching alternative: local `f56`: u16 -> u32 |
| `func_8010DC90` | `arg0` → `obj`, `temp_s0` → `pos`, `temp_v0` → `heading_result` | Proposal only; existing gated device has a plain matching alternative: cast `(s16)` removed |
| `func_8010DEA4` | `arg0` → `obj` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010DEDC` | `arg0` → `obj`, `temp_v0` → `countdown` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010DF28` | `arg0` → `obj`, `temp_v0` → `countdown` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010DFB8` | `arg0` → `obj` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010E01C` | `arg0` → `obj` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010E13C` | `arg0` → `obj`, `var_a1` → `play_sound`, `temp_v0` → `countdown`, `temp_v1` → `anim_frame`, `temp_v2` → `state`, `temp_v3` → `type_flags` | Proposal only; existing required device lacks its own codegen comment: local `countdown`: u16 -> u32; existing required device lacks its own codegen comment: local `countdown`: u16 -> s32; existing gated device has a plain matching alternative: local `anim_frame`: u8 -> u32; existing gated device has a plain matching alternative: local `state`: u8 -> u32; existing gated device has a plain matching alternative: local `type_flags`: u8 -> u32; existing gated device has a plain matching alternative: cast `(s16)` removed; existing gated device has a plain matching alternative: cast `(u8)` removed |
| `func_8010E21C` | `arg0` → `obj`, `var_a0` → `play_sound`, `var_s1` → `finished`, `temp_v0` → `countdown`, `temp_v1` → `anim_frame`, `temp_v2` → `state`, `temp_v3` → `type_flags`, `temp_s2` → `tail` | Proposal only; existing required device lacks its own codegen comment: local `countdown`: u16 -> u32; existing required device lacks its own codegen comment: local `countdown`: u16 -> s32; existing gated device has a plain matching alternative: local `anim_frame`: u8 -> u32; existing gated device has a plain matching alternative: local `state`: u8 -> u32; existing gated device has a plain matching alternative: local `type_flags`: u8 -> u32; existing gated device has a plain matching alternative: cast `(u8)` removed |
| `func_8010E354` | `arg0` → `obj`, `temp` → `countdown` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010E390` | `arg0` → `obj`, `temp_v0` → `countdown` | Proposal only; existing required device lacks its own codegen comment: local `countdown`: u16 -> u32; existing required device lacks its own codegen comment: local `countdown`: u16 -> s32 |
| `func_8010E430` | `arg0` → `obj` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010E470` | `arg0` → `obj` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010E4F0` | `arg0` → `obj` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010E564` | `arg0` → `obj` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010E588` | `arg0` → `obj` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010E5E0` | `arg0` → `obj` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010E5F8` | `arg0` → `obj` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010E624` | `arg0` → `obj` | Proposal only; existing gated device has a plain matching alternative: cast `(s16)` removed |
| `func_8010E658` | `arg0` → `obj` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010E6A8` | `arg0` → `obj` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010EC5C` | `arg0` → `obj` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010ECF0` | `arg0` → `obj` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010ED2C` | `arg0` → `obj`, `temp_v0` → `turn_delta` | Proposal only; existing gated device has a plain matching alternative: local `turn_delta`: s16 -> s32; existing gated device has a plain matching alternative: cast `(u8)` removed |
| `func_8010EDBC` | `arg0` → `obj`, `temp_v0` → `turn_result`, `temp_v0_2` → `turn_delta`, `temp_v1` → `anim_frame` | Proposal only; existing gated device has a plain matching alternative: local `anim_frame`: u8 -> u32; existing gated device has a plain matching alternative: cast `(s16)` removed; existing required device lacks its own codegen comment: cast `(s16)` removed; existing gated device has a plain matching alternative: cast `(u8)` removed |
| `func_8010EE8C` | `arg0` → `obj`, `temp_v0` → `spawned` | Proposal only; existing required device lacks its own codegen comment: reread `obj->f56` x2 cached in a new local of the field's own type; existing gated device has a plain matching alternative: cast `(u16)` removed; existing gated device has a plain matching alternative: cast `(u8)` removed |
| `func_8010EF90` | `arg0` → `obj` | Proposal only; existing gated device has a plain matching alternative: cast `(u8)` removed |
| `func_8010EFB8` | `arg0` → `obj` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010EFFC` | `arg0` → `obj`, `temp_v0` → `hit_result` | Proposal only; existing gated device has a plain matching alternative: local `hit_result`: s8 -> s32; existing required device lacks its own codegen comment: cast `(s8)` removed |
| `func_8010F0A4` | `arg0` → `obj` | Proposal only; existing gated device has a plain matching alternative: local `flags`: u16 -> u32; existing gated device has a plain matching alternative: local `h`: u16 -> u32; existing gated device has a plain matching alternative: cast `(u8)` removed; existing gated device has a plain matching alternative: cast `(u16)` removed; existing gated device has a plain matching alternative: cast `(s16)` removed |
| `func_8010F0D8` | `arg0` → `obj`, `temp_v0` → `countdown` | Proposal only; existing gated device has a plain matching alternative: cast `(u8)` removed |
| `func_8010F284` | `arg0` → `obj` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010F5C8` | `arg0` → `obj`, `temp_v0` → `hit_result` | Proposal only; existing gated device has a plain matching alternative: local `hit_result`: s8 -> s32; existing required device lacks its own codegen comment: cast `(s8)` removed |
| `func_8010F6CC` | `arg0` → `obj` | Proposal only; existing gated device has a plain matching alternative: cast `(s16)` removed |
| `func_8010F744` | `arg0` → `obj` | Proposal only; existing required device lacks its own codegen comment: local `vx`: s16 -> s32; existing required device lacks its own codegen comment: local `vz`: s16 -> s32; existing required device lacks its own codegen comment: local `d`: s16 -> s32; existing required device lacks its own codegen comment: local `a`: s16 -> s32; existing required device lacks its own codegen comment: local `b`: s16 -> s32; existing gated device has a plain matching alternative: cast `(s16)` removed |
| `func_8010FADC` | `arg0` → `obj` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010FC90` | `arg0` → `obj` | Proposal only; existing required device lacks its own codegen comment: cast `(u16)` removed |
| `func_8010FDE0` | `arg0` → `obj` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010FFD8` | `arg0` → `hdr` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801101F4` | `arg0` → `obj` | Proposal only; existing required device lacks its own codegen comment: local `tm`: u16 -> u32; existing required device lacks its own codegen comment: local `tm`: u16 -> s32; existing gated device has a plain matching alternative: local `fl`: u8 -> u32; existing gated device has a plain matching alternative: local `st`: u8 -> u32; existing gated device has a plain matching alternative: local `ht`: s16 -> s32; existing gated device has a plain matching alternative: cast `(u16)` removed; existing required device lacks its own codegen comment: reread `obj->f56` x2 cached in a new local of the field's own type; formlint could not validate existing device: reread `obj->f180` x3 cached in a new local of the field's own type |
| `func_8011059C` | `arg0` → `obj` | Proposal only; existing required device lacks its own codegen comment: local `t`: s16 -> s32; existing gated device has a plain matching alternative: local `st`: u8 -> u32; existing gated device has a plain matching alternative: local `flags`: u8 -> u32 |
| `func_8011072C` | `arg0` → `obj`, `temp_v1` → `heading` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80110778` | `arg0` → `obj` | Proposal only; existing gated device has a plain matching alternative: cast `(s16)` removed |
| `func_80110C64` | `arg0` → `obj`, `temp_v0` → `choice` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80110CF4` | `arg0` → `obj`, `temp_v1` → `random_value` | Proposal only; existing gated device has a plain matching alternative: local `random_value`: u16 -> u32 |
| `func_80110D8C` | `arg0` → `obj` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80110F54` | `arg0` → `obj` | Proposal only; existing gated device has a plain matching alternative: local `idx`: u8 -> u32 |
| `func_801110B4` | `arg0` → `obj`, `arg1` → `value` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8011146C` | `arg0` → `obj` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801115A0` | `arg0` → `obj`, `arg1` → `unused_scene`, `arg2` → `cursors` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80111658` | `arg0` → `obj`, `arg1` → `scene`, `arg2` → `cursors` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80111BF0` | `arg0` → `unused`, `arg1` → `cursor`, `arg2` → `index` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80111C18` | `arg0` → `unused`, `arg1` → `cursor`, `arg2` → `index` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80111C40` | `arg0` → `obj`, `arg1` → `text` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80111D88` | `arg0` → `obj` | Proposal only; existing required device lacks its own codegen comment: reread `obj->f0C` x3 cached in a new local of the field's own type |
| `func_80111E44` | `arg0` → `obj` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80111F40` | `arg0` → `track_pair`, `arg1` → `index` | Proposal only; inherited D15 carry across an unrelated store; naming-only scope forbids a body repair |
| `func_80111F60` | `arg0` → `track_pair`, `arg1` → `index` | Proposal only; inherited D15 carry across an unrelated store; naming-only scope forbids a body repair |
| `func_80111F80` | `arg0` → `obj`, `arg1` → `tracks` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801120E4` | `arg0` → `obj`, `temp_v1` → `height_fixed` | Proposal only; existing gated device has a plain matching alternative: cast `(s16)` removed |
| `func_80112134` | `arg0` → `obj`, `arg1` → `tracks` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801121AC` | `arg0` → `obj`, `arg1` → `tracks` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80112284` | `arg0` → `obj`, `arg1` → `tracks` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801123AC` | `arg0` → `obj`, `arg1` → `tracks` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80112420` | `arg0` → `obj`, `arg1` → `tracks` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80112494` | `arg0` → `obj`, `arg1` → `unused` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801124D0` | `arg0` → `obj`, `arg1` → `tracks` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8011259C` | `arg0` → `obj`, `temp_s1` → `tracks` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8011277C` | `arg0` → `obj`, `arg1` → `unused_scene`, `arg2` → `cursor` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80112818` | `arg0` → `obj`, `arg1` → `scene`, `arg2` → `cursor` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80112854` | `arg0` → `obj`, `arg1` → `scene`, `arg2` → `cursor` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80112954` | `arg0` → `obj`, `arg1` → `scene`, `arg2` → `cursor` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80112AA0` | `arg0` → `obj`, `arg1` → `scene`, `arg2` → `cursor` | Proposal only; existing gated device has a plain matching alternative: cast `(u8)` removed |
| `func_80112C98` | `arg0` → `obj`, `arg1` → `scene`, `arg2` → `cursor` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80112D7C` | `arg0` → `obj`, `arg1` → `scene`, `arg2` → `cursor` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80112DF0` | `arg0` → `obj`, `arg1` → `scene`, `arg2` → `cursor` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80112F48` | `arg0` → `obj`, `arg1` → `scene`, `arg2` → `cursor` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801130A8` | `arg0` → `unused`, `arg1` → `cursor`, `arg2` → `index` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801130D0` | `arg0` → `obj`, `arg1` → `cursor` | Proposal only; existing gated device has a plain matching alternative: local `c`: s8 -> s32 |
| `func_8011318C` | `arg0` → `obj` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801131DC` | `arg0` → `obj`, `arg1` → `scene`, `arg2` → `cursors` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80110E20` | `temp_v0` → `turn_delta` | Proposal only; existing gated device has a plain matching alternative: cast `(s16)` removed; existing gated device has a plain matching alternative: cast `(u8)` removed |

### text_8011C870.c

| Function | Applied local/parameter names or proposal | Evidence / disposition |
|---|---|---|
| `func_8011C870` | `arg0` → `record` | Proposal only; existing required device lacks its own codegen comment: cast `(u16)` removed; existing required device lacks its own codegen comment: mask `& 0xFF` removed; existing required device lacks its own codegen comment: reread `record->f0B` x3 cached in a new local of the field's own type |
| `func_8011CAB4` | `arg0` → `record`, `temp_v0` → `spawned`, `temp_v1` → `state` | Proposal only; existing gated device has a plain matching alternative: local `state`: u8 -> u32; existing required device lacks its own codegen comment: reread `record->f0B` x2 cached in a new local of the field's own type |
| `func_8011CE4C` | `arg0` → `record`, `sp10` → `target_pos` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8011D240` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8011DA38` | `arg0` → `record` | Proposal only; existing required device lacks its own codegen comment: local `y`: s16 -> s32; existing gated device has a plain matching alternative: local `st`: u8 -> u32; existing required device lacks its own codegen comment: local `a4`: u8 -> u32; existing required device lacks its own codegen comment: local `a4`: u8 -> s32 |
| `func_8011DCD8` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8011DE9C` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8011E9D0` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8011EAC0` | `arg0` → `pos` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8011EAFC` | `arg0` → `record`, `arg1` → `color_index` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8011ED6C` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8011F150` | `arg0` → `record`, `arg1` → `height_step`, `temp_v0` → `next_height`, `var_a2` → `clamped` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8011F1AC` | `arg0` → `record`, `arg1` → `height_step`, `temp_v0` → `next_height`, `var_a2` → `clamped` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8011F3E0` | `arg0` → `record`, `temp_a1` → `forward_speed` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8011F4DC` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8011F578` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8011F73C` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8011F9A4` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8011FA10` | `arg0` → `record`, `arg1` → `effect` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8011FA50` | `arg0` → `record`, `arg1` → `effect` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8011FABC` | `arg0` → `record`, `temp_v1` → `position_x`, `temp_a0` → `position_y`, `temp_a1` → `position_z` | Proposal only; existing gated device has a plain matching alternative: local `position_y`: u16 -> u32; existing gated device has a plain matching alternative: local `position_z`: u16 -> u32; existing gated device has a plain matching alternative: local `position_x`: u16 -> u32 |
| `func_8011FB90` | `arg0` → `record` | Proposal only; existing required device lacks its own codegen comment: local `left`: s8 -> s32 |
| `func_8011FC74` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8011FCE0` | `arg0` → `record` | Proposal only; existing gated device has a plain matching alternative: local `x`: u16 -> u32; existing gated device has a plain matching alternative: cast `(u16)` removed |
| `func_8011FFAC` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80120658` | `arg0` → `record_bytes` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8012067C` | `arg0` → `record_bytes` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80120D40` | `arg0` → `record`, `temp_v1` → `hit_flags`, `temp_s1` → `sub` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80120E70` | `arg0` → `record`, `sp10` → `rotation_words`, `temp_s1` → `matrix`, `temp_v0` → `fixed_x`, `temp_v1` → `fixed_y`, `temp_a0` → `fixed_z`, `temp_a1` → `fixed_w`, `temp_e6` → `scale` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80121028` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801210B8` | `arg0` → `record`, `temp_v0` → `speed` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80121164` | `arg0` → `record` | Proposal only; formlint could not validate existing device: reread `mat->t` x3 cached in a new local of the field's own type |
| `func_80121710` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801218D0` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80122000` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80122064` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801220D0` | `arg0` → `record`, `temp_v0` → `position_x`, `temp_v1` → `position_y`, `temp_a0` → `position_z` | Proposal only; existing gated device has a plain matching alternative: local `position_z`: u16 -> u32; existing gated device has a plain matching alternative: local `position_x`: u16 -> u32; existing gated device has a plain matching alternative: local `position_y`: u16 -> u32; existing gated device has a plain matching alternative: cast `(u16)` removed |
| `func_8012222C` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80122448` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801226A8` | `arg0` → `record_bytes` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801226BC` | `arg0` → `record_bytes` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801226D0` | `arg0` → `record_bytes` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80122BC8` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80122C5C` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80122CC8` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80122D44` | `arg0` → `record` | Proposal only; existing gated device has a plain matching alternative: local `v`: u8 -> u32 |
| `func_80122DA4` | `arg0` → `record` | Proposal only; existing gated device has a plain matching alternative: cast `(u8)` removed |
| `func_80122DEC` | `arg0` → `fade` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80122FA0` | `arg0` → `fade` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80123154` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801236A4` | `arg0` → `part` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80123A64` | `arg0` → `part` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8011F208` | `temp_v0` → `effect` | Proposal only; existing gated device has a plain matching alternative: cast `(u16)` removed |

### text_80117BCC.c

| Function | Applied local/parameter names or proposal | Evidence / disposition |
|---|---|---|
| `func_80117BCC` | `arg0` → `record_bytes`, `arg1` → `owner` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80117C8C` | `arg0` → `record`, `arg1` → `owner` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80117D98` | `arg0` → `record`, `arg1` → `owner` | Proposal only; existing gated device has a plain matching alternative: cast `(u8)` removed |
| `func_80117E8C` | `arg0` → `record`, `arg1` → `owner` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80117F2C` | `arg0` → `record`, `arg1` → `owner` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8011801C` | `arg0` → `record`, `arg1` → `unused` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8011803C` | `arg0` → `record_bytes`, `arg1` → `owner` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80118138` | `arg0` → `record`, `arg1` → `owner` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80118234` | `arg0` → `record`, `arg1` → `unused` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801182DC` | `arg0` → `record`, `arg1` → `owner` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801183A4` | `arg0` → `record`, `arg1` → `owner` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80118404` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80118638` | `arg0` → `record`, `arg1` → `scene`, `arg2` → `sub`, `p1` → `scene_data`, `p2` → `sub_data` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80119B18` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80119CA0` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8011A080` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8011A488` | `arg0` → `record` | Proposal only; existing required device lacks its own codegen comment: reread `record->f0F` x2 cached in a new local of the field's own type |
| `func_8011A8A8` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8011B4B4` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8011BD08` | `arg0` → `record`, `arg1` → `slot_index` | Proposal only; formlint could not validate existing device: reread `slot->eff` x8 cached in a new local of the field's own type |
| `func_8011C5C4` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8011C620` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801190C4` | `arg0` → `unused`, `arg1` → `cursor`, `arg2` → `script_index` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801190EC` | `arg0` → `unused`, `arg1` → `cursor`, `arg2` → `script_index` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80118440` | Unchanged | Other-branch function: solsw136. |

### text_80107D68.c

| Function | Applied local/parameter names or proposal | Evidence / disposition |
|---|---|---|
| `func_80107D68` | `arg0` → `record` | Proposal only; existing required device lacks its own codegen comment: reread `record->pos.y` x2 cached in a new local of the field's own type |
| `func_8010808C` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80108620` | `arg0` → `record` | Proposal only; existing gated device has a plain matching alternative: local `temp`: u16 -> u32 |
| `func_80108958` | `arg0` → `record` | Proposal only; existing gated device has a plain matching alternative: local `b`: u8 -> u32; existing required device lacks its own codegen comment: reread `s->f04` x2 cached in a new local of the field's own type |
| `func_80108C24` | `arg0` → `record` | Proposal only; existing gated device has a plain matching alternative: local `step`: s16 -> s32; existing gated device has a plain matching alternative: local `f`: u16 -> u32; existing gated device has a plain matching alternative: reread `record->pos.y` x3 cached in a new local of the field's own type; existing gated device has a plain matching alternative: local `t`: s16 -> s32 |
| `func_80108EC8` | `arg0` → `record` | Proposal only; existing gated device has a plain matching alternative: local `step`: s16 -> s32; existing gated device has a plain matching alternative: reread `record->pos.y` x3 cached in a new local of the field's own type |
| `func_80109144` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010927C` | `arg0` → `record` | Proposal only; existing gated device has a plain matching alternative: local `sum`: u16 -> u32; existing gated device has a plain matching alternative: local `id`: s16 -> s32; existing gated device has a plain matching alternative: cast `(u16)` removed; existing required device lacks its own codegen comment: reread `s->f00` x2 cached in a new local of the field's own type |
| `func_80109954` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801099C4` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80109A38` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80109AA0` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80109AF8` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80109B50` | `arg0` → `record` | Proposal only; existing required device lacks its own codegen comment: local `s`: u8 -> u32; existing required device lacks its own codegen comment: local `s`: u8 -> s32; existing required device lacks its own codegen comment: reread `t->fA` x2 cached in a new local of the field's own type |
| `func_80109CB4` | `arg0` → `record` | Proposal only; existing required device lacks its own codegen comment: reread `record->f0F` x2 cached in a new local of the field's own type |
| `func_80109DC0` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80109E3C` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80109EB8` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80109F1C` | `arg0` → `record` | Proposal only; existing required device lacks its own codegen comment: reread `t->fA` x2 cached in a new local of the field's own type |
| `func_8010A004` | `arg0` → `record` | Proposal only; existing required device lacks its own codegen comment: local `delta`: s16 -> s32 |
| `func_8010A0C0` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010A164` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010A1E4` | `arg0` → `record` | Proposal only; existing gated device has a plain matching alternative: local `state`: u8 -> u32; existing gated device has a plain matching alternative: local `e`: u8 -> u32; existing gated device has a plain matching alternative: local `v`: s16 -> s32 |
| `func_8010A384` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010A6B0` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010A758` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010A820` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010A87C` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010AAA4` | `arg0` → `record` | Proposal only; existing gated device has a plain matching alternative: local `cur`: s16 -> s32; existing required device lacks its own codegen comment: local `lo2`: s16 -> s32; existing required device lacks its own codegen comment: local `half2`: s16 -> s32; existing gated device has a plain matching alternative: local `cur2`: s16 -> s32; existing gated device has a plain matching alternative: mask `& 0xFF` removed; existing gated device has a plain matching alternative: local `old`: u8 -> u32; existing required device lacks its own codegen comment: cast `(u8)` removed; existing required device lacks its own codegen comment: reread `record->f56` x4 cached in a new local of the field's own type |
| `func_8010AC6C` | `arg0` → `record` | Proposal only; existing required device lacks its own codegen comment: cast `(u8)` removed |
| `func_8010AD14` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010AD78` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010AFC4` | `arg0` → `record` | Proposal only; existing gated device has a plain matching alternative: cast `(s16)` removed |
| `func_8010B068` | `arg0` → `record` | Proposal only; existing required device lacks its own codegen comment: reread `record->state` x2 cached in a new local of the field's own type |
| `func_8010B4AC` | `arg0` → `record` | Proposal only; existing gated device has a plain matching alternative: local `r`: u8 -> u32; existing required device lacks its own codegen comment: cast `(s16)` removed; existing required device lacks its own codegen comment: cast `(u8)` removed |
| `func_8010B600` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010B650` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010B6F0` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010B850` | `arg0` → `record` | Proposal only; existing gated device has a plain matching alternative: cast `(s16)` removed |
| `func_8010B8D8` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010B990` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010B9E8` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010BAF8` | `arg0` → `record` | Proposal only; existing required device lacks its own codegen comment: local `old`: u8 -> u32; existing required device lacks its own codegen comment: local `old`: u8 -> s32; existing required device lacks its own codegen comment: cast `(s16)` removed |
| `func_8010BBE0` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010BC60` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010BD00` | `arg0` → `record` | Proposal only; existing gated device has a plain matching alternative: reread `obj->f02` x3 cached in a new local of the field's own type |
| `func_8010BD68` | `arg0` → `kind` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010BE08` | `arg0` → `kind` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010BE18` | `arg0` → `kind` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010BE58` | `arg0` → `record`, `arg1` → `mode` | Proposal only; existing required device lacks its own codegen comment: reread `record->f02` x3 cached in a new local of the field's own type |
| `func_8010C254` | `arg0` → `record`, `arg1` → `sub`, `var_a1` → `next_value` | Proposal only; existing gated device has a plain matching alternative: cast `(u8)` removed |
| `func_8010C2B0` | `arg0` → `record`, `temp_a1` → `animation` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8010C3CC` | `arg0` → `record`, `arg1` → `sub` | Applied; typed record, value flow and calls in this body establish these local roles. |

### text_80113460.c

| Function | Applied local/parameter names or proposal | Evidence / disposition |
|---|---|---|
| `func_80113460` | `arg2` → `cursor`, `arg2_` → `cursor_data`, `arg0` → `record`, `arg1` → `scene` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80113E04` | `arg2` → `cursor`, `arg2_` → `cursor_data`, `arg0` → `record`, `arg1` → `unused` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80113EE8` | `arg2` → `cursor`, `arg2_` → `cursor_data`, `arg0` → `record`, `arg1` → `scene` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80114478` | `arg0` → `unused`, `arg1` → `cursor`, `arg2` → `script_index` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801144A0` | `arg0` → `unused`, `arg1` → `cursor`, `arg2` → `script_index` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801144C8` | `arg0` → `record`, `arg1` → `cursor` | Proposal only; existing required device lacks its own codegen comment: local `idx`: s8 -> s32; existing required device lacks its own codegen comment: local `idx2`: s8 -> s32; existing required device lacks its own codegen comment: reread `cursor->f04` x3 cached in a new local of the field's own type; existing required device lacks its own codegen comment: reread `cursor->f08` x3 cached in a new local of the field's own type |
| `func_80114610` | `arg0` → `unused`, `arg1` → `cursor_data` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80114B20` | `arg0` → `unused`, `arg1` → `cursor`, `arg2` → `script_index` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80114B48` | `arg0` → `unused`, `arg1` → `cursor`, `arg2` → `script_index` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80114B70` | `arg0` → `record`, `arg1` → `cursor` | Proposal only; existing gated device has a plain matching alternative: local `next`: s8 -> s32; existing gated device has a plain matching alternative: local `b`: u8 -> u32; existing gated device has a plain matching alternative: local `next2`: s8 -> s32; existing gated device has a plain matching alternative: local `b2`: u8 -> u32; existing gated device has a plain matching alternative: cast `(s8)` removed |
| `func_80114DD8` | `arg2` → `cursor`, `arg0` → `record`, `arg1` → `unused` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80114E90` | `arg2` → `cursor`, `arg2_` → `cursor_data`, `arg0` → `record`, `arg1_` → `scene_data`, `arg1` → `scene` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801157D8` | `arg0` → `unused`, `arg1` → `cursor`, `arg2` → `script_index` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80115800` | `arg0` → `unused`, `arg1` → `cursor`, `arg2` → `script_index` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80115828` | `arg0` → `record`, `arg1` → `cursor` | Proposal only; existing required device lacks its own codegen comment: local `idx`: s8 -> s32; existing required device lacks its own codegen comment: local `idx2`: s8 -> s32; existing required device lacks its own codegen comment: reread `cursor->f04` x3 cached in a new local of the field's own type; existing required device lacks its own codegen comment: reread `cursor->f08` x3 cached in a new local of the field's own type |
| `func_80115A90` | `arg2` → `cursor`, `arg0` → `record`, `arg1` → `unused` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80115B48` | `arg2` → `cursor`, `arg2_` → `cursor_data`, `arg0` → `record`, `arg1_` → `scene_data`, `arg1` → `scene` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801165AC` | `arg0` → `unused`, `arg1` → `cursor`, `arg2` → `script_index` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801165D4` | `arg0` → `unused`, `arg1` → `cursor`, `arg2` → `script_index` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801165FC` | `arg0` → `record`, `arg1` → `cursor` | Proposal only; existing required device lacks its own codegen comment: local `idx`: s8 -> s32; existing required device lacks its own codegen comment: local `idx2`: s8 -> s32; existing required device lacks its own codegen comment: reread `cursor->f04` x3 cached in a new local of the field's own type; existing required device lacks its own codegen comment: reread `cursor->f08` x3 cached in a new local of the field's own type |
| `func_80116780` | `arg0` → `record`, `temp_v0` → `initial_health` | Proposal only; existing gated device has a plain matching alternative: local `initial_health`: s16 -> s32; formlint could not validate existing device: reread `record->f4E0` x2 cached in a new local of the field's own type |
| `func_80116B78` | `arg0` → `record` | Proposal only; existing gated device has a plain matching alternative: cast `(s16)` removed |
| `func_80116D08` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80116DD0` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80116E10` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80116E50` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801170E0` | `arg0` → `record`, `temp_v0` → `animation_frame`, `var_a0` → `play_sound` | Proposal only; existing gated device has a plain matching alternative: local `animation_frame`: u8 -> u32; existing gated device has a plain matching alternative: cast `(s16)` removed |
| `func_801171E8` | `arg0` → `record`, `temp_v0` → `spawned` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801172D8` | `arg0` → `record` | Proposal only; existing gated device has a plain matching alternative: cast `(s16)` removed; existing gated device has a plain matching alternative: cast `(u8)` removed; existing required device lacks its own codegen comment: reread `record->fA4` x3 cached in a new local of the field's own type |
| `func_801173B0` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801173F0` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80117430` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801176B0` | `arg0` → `record` | Proposal only; existing gated device has a plain matching alternative: cast `(s16)` removed |
| `func_801176FC` | `arg0` → `record`, `arg1` → `animation` | Proposal only; existing gated device has a plain matching alternative: cast `(u8)` removed |
| `func_80117758` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801177AC` | `arg0` → `record_bytes` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801177CC` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80117820` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80117910` | `arg0` → `record`, `arg1` → `script_index` | Proposal only; existing D15 table value carried across an unrelated store |
| `func_80117930` | `arg0` → `record`, `arg1` → `script_index` | Proposal only; existing D15 table value carried across an unrelated store |
| `func_80117950` | `arg0` → `record`, `arg1` → `tracks` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80117AB4` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80117B58` | `arg0` → `record`, `arg1` → `owner` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801146D8` | Unchanged | Other-branch function: solsw125. |
| `func_80114CB8` | Unchanged | Other-branch function: solsw125. |
| `func_80115970` | Unchanged | Other-branch function: solsw125. |
| `func_801169B0` | Unchanged | Other-branch function: solsw125. |
| `func_80116EBC` | Unchanged | Other-branch function: solsw125. |

### text_80127AE4.c

| Function | Applied local/parameter names or proposal | Evidence / disposition |
|---|---|---|
| `func_80127AE4` | `arg0` → `fx` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80127EA4` | `arg0` → `record`, `temp_v0` → `visibility`, `var_v0` → `flags` | Proposal only; existing gated device has a plain matching alternative: local `visibility`: u8 -> u32; existing gated device has a plain matching alternative: local `flags`: u8 -> u32; existing required device lacks its own codegen comment: reread `record->f00` x2 cached in a new local of the field's own type |
| `func_80127EE8` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80127F00` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80127F3C` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8012800C` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8012806C` | `arg0` → `record`, `temp_v0` → `spawned`, `temp_v1` → `rotation_z` | Proposal only; existing gated device has a plain matching alternative: local `rotation_z`: u16 -> u32; existing gated device has a plain matching alternative: cast `(s16)` removed; existing gated device has a plain matching alternative: cast `(u16)` removed |
| `func_801280DC` | `arg0` → `record`, `temp_v0` → `spawned`, `temp_v1` → `rotation_z` | Proposal only; existing gated device has a plain matching alternative: local `rotation_z`: u16 -> u32; existing gated device has a plain matching alternative: cast `(u16)` removed |
| `func_8012814C` | `arg0` → `record`, `sp10` → `rotation`, `sp18` → `scale`, `temp_s0` → `matrix` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801281F8` | `arg0` → `record`, `sp10` → `scale` | Proposal only; existing gated device has a plain matching alternative: reread `record->f0C` x2 cached in a new local of the field's own type; existing gated device has a plain matching alternative: cast `(u8)` removed; existing required device lacks its own codegen comment: reread `record->f0D` x2 cached in a new local of the field's own type; existing gated device has a plain matching alternative: cast `(s16)` removed |
| `func_8012838C` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801283CC` | `arg0` → `record`, `arg1` → `unused`, `temp_v1` → `frame` | Proposal only; existing gated device has a plain matching alternative: cast `(u8)` removed; existing gated device has a plain matching alternative: cast `(s8)` removed |
| `func_80128420` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801284E0` | `arg0` → `record` | Proposal only; existing required device lacks its own codegen comment: reread `h->f3` x2 cached in a new local of the field's own type |
| `func_80128770` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801287D4` | `temp` → `ramp_progress`, `arg0` → `fx` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8012890C` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80128D9C` | `arg0` → `record` | Proposal only; existing gated device has a plain matching alternative: cast `(u8)` removed |
| `func_80128E1C` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8012941C` | `arg0` → `fx` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80129544` | `arg0` → `fx` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801295FC` | `arg0` → `record` | Proposal only; existing required device lacks its own codegen comment: reread `record->f1C` x2 cached in a new local of the field's own type; existing gated device has a plain matching alternative: cast `(s16)` removed |
| `func_80129648` | `arg0` → `record`, `temp_v0` → `countdown` | Proposal only; existing gated device has a plain matching alternative: local `countdown`: u16 -> u32 |
| `func_80129670` | `arg0` → `fx`, `temp_v0` → `step` | Proposal only; existing required device lacks its own codegen comment: local `step`: s16 -> s32; existing gated device has a plain matching alternative: cast `(s16)` removed |
| `func_8012984C` | `arg0` → `fx` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80129A60` | `arg0` → `fx` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80129B7C` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80129D64` | `arg0` → `fx` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80129E68` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8012A730` | `arg0` → `fx` | Proposal only; existing required device lacks its own codegen comment: reread `fx->f0D` x4 cached in a new local of the field's own type |
| `func_8012A824` | `arg0` → `fx` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8012A964` | `arg0` → `record_bytes` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8012A984` | `arg0` → `fx` | Proposal only; formlint could not validate existing device: reread `sp->p` x4 cached in a new local of the field's own type; formlint could not validate existing device: reread `sp->d` x4 cached in a new local of the field's own type |
| `func_8012AE60` | `arg0` → `fx` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8012B284` | `arg0` → `record`, `temp_v1` → `kind` | Proposal only; existing required device lacks its own codegen comment: local `kind`: u8 -> u32; existing gated device has a plain matching alternative: local `kind`: u8 -> s32 |
| `func_8012B320` | `arg0` → `pos`, `arg1` → `f24_start`, `arg2` → `f24_step`, `arg3` → `warmup_steps`, `arg4` → `vertical_step`, `arg5` → `flag_20`, `arg6` → `f18_init` | Applied; typed record, value flow and calls in this body establish these local roles. (m7-names20 r2: neutral names; the code shows only that f0E seeds f24, f0F is added to f24 each step and the u8 is stored in f18) |
| `func_8012B440` | `arg0` → `x`, `arg1` → `y`, `arg2` → `texture_index`, `arg3` → `x_step`, `arg4` → `y_speed`, `arg5` → `y_acceleration` | Proposal only; existing required device lacks its own codegen comment: cast `(s16)` removed |
| `Stg_anim_start` | `arg0` → `record`, `temp_v0` → `entry_address`, `temp_v1` → `duration`, `temp_a0` → `image_high`, `temp_v0_b` → `image_low` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8012B5D4` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `Stg_anim_palette_step` | `arg0` → `record`, `sp10` → `unused_frame` | Proposal only; existing unused frame justified by sibling overlays, not a same-overlay sibling; no frame assumptions introduced |

### text_80124060.c

| Function | Applied local/parameter names or proposal | Evidence / disposition |
|---|---|---|
| `func_80124060` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80124618` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80124AB4` | `arg0` → `record`, `temp_s1` → `sub` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80124B18` | `arg0` → `record`, `arg1` → `unused`, `arg2` → `sub_data` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80124BA8` | `arg0` → `fx`, `arg1` → `partner_data`, `arg2` → `sub_data` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80125240` | `arg0` → `fx`, `arg1` → `partner`, `arg2` → `sub` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8012533C` | `arg0` → `fx`, `arg1` → `partner`, `arg2` → `sub` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80125438` | `arg0` → `record`, `arg1` → `sub`, `sp10` → `scale`, `temp_s0` → `matrix` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801255CC` | `arg0` → `record`, `temp_v0` → `spawned` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80125B34` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80125B50` | `arg0` → `record` | Proposal only; existing unused frame local justified by other overlays; same-overlay sibling frame not attested |
| `func_80125DB4` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80126224` | `arg0` → `record`, `temp_s1` → `sub` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80126288` | `arg0` → `record`, `arg1` → `unused_scene`, `arg2` → `unused_sub` | Proposal only; existing gated device has a plain matching alternative: cast `(u8)` removed |
| `func_801262EC` | `arg0` → `fx`, `arg1` → `scene_data`, `arg2` → `sub_data` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801264AC` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80126514` | `arg0` → `fx` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80126780` | `arg0` → `fx` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80126830` | `arg0` → `fx` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80126890` | `arg0` → `fx` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801268D8` | `arg0` → `fx` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80126914` | `arg0` → `fx`, `temp_a0` → `phase_byte`, `temp_v1` → `phase`, `temp_v0` → `countdown` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80126AF0` | `arg0` → `fx`, `temp_a0` → `phase_byte`, `temp_v1` → `phase`, `temp_v0` → `countdown` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80126CCC` | `arg0` → `fx`, `temp_a0` → `phase_byte`, `temp_v1` → `phase`, `temp_v0` → `countdown` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80126EA8` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801270D4` | `arg0` → `fx`, `temp_v1` → `phase`, `temp_v0` → `countdown` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801272A4` | `arg0` → `record`, `temp_v1` → `owner`, `var_v0` → `flags` | Proposal only; existing gated device has a plain matching alternative: local `flags`: u8 -> u32; existing required device lacks its own codegen comment: reread `record->f00` x2 cached in a new local of the field's own type |
| `func_801273A0` | `arg0` → `record`, `sp10` → `scale` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8012742C` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8012748C` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8012751C` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801277C4` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80127814` | `arg0` → `fx` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80127850` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8012788C` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801278C0` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801279E8` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80127A68` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80127AA8` | `arg0` → `fx` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80126328` | `arg1` → `scene_data`, `arg2` → `unused` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801263A8` | `arg1` → `scene_data`, `arg2` → `unused` | Applied; typed record, value flow and calls in this body establish these local roles. |

### text_80103CB8.c

| Function | Applied local/parameter names or proposal | Evidence / disposition |
|---|---|---|
| `func_80104238` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801042B0` | `arg0` → `record`, `temp_v1_2` → `effect` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80104378` | `arg0` → `record`, `temp_s0` → `child_motion` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80104630` | `arg0` → `record`, `temp_s0` → `child_motion` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80104740` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801047D0` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_801048F8` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80104A80` | `arg0` → `record`, `temp_s0` → `child_motion`, `sp18` → `tile_pos`, `temp_v1` → `left_tile`, `temp_v1_2` → `right_tile` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80104BAC` | `arg0` → `controller` | Applied; typed record, value flow and calls in this body establish these local roles. |

### text_8012B97C.c

| Function | Applied local/parameter names or proposal | Evidence / disposition |
|---|---|---|
| `func_8012B97C` | `arg0` → `fx` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8012BB54` | `arg0` → `fx`, `sp10` → `rect` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8012BBEC` | `arg0` → `fx`, `sp10` → `rect` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8012BD4C` | `arg0` → `fx`, `sp10` → `rect` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8012BEC4` | `arg0` → `fx`, `sp10` → `rect` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8012C03C` | `arg0` → `fx`, `sp10` → `rect` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8012C1B4` | `arg0` → `fx` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8012C228` | `arg0` → `record`, `temp_v1` → `phase`, `var_s1` → `finished` | Proposal only; existing gated device has a plain matching alternative: local `phase`: u8 -> u32; existing gated device has a plain matching alternative: cast `(u8)` removed |
| `func_8012C2EC` | `arg0` → `object` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_8012B97C` | New short human comment | Body conditions, stores and calls only; all existing comments preserved. |
| `func_8012BBEC` | New short human comment | Body conditions, stores and calls only; all existing comments preserved. |
| `func_8012BD4C` | New short human comment | Body conditions, stores and calls only; all existing comments preserved. |
| `func_8012BEC4` | New short human comment | Body conditions, stores and calls only; all existing comments preserved. |
| `func_8012C03C` | New short human comment | Body conditions, stores and calls only; all existing comments preserved. |

### text_80123C00.c

| Function | Applied local/parameter names or proposal | Evidence / disposition |
|---|---|---|
| `func_80123C00` | `arg0` → `record` | Applied; typed record, value flow and calls in this body establish these local roles. |

### text.c

| Function | Applied local/parameter names or proposal | Evidence / disposition |
|---|---|---|
| `func_801014A4` | `arg0` → `owner` | Applied; typed record, value flow and calls in this body establish these local roles. |
| `func_80103448` | `arg0` → `controller` | Applied; typed record, value flow and calls in this body establish these local roles. |

### text_80105278.c

| Function | Applied local/parameter names or proposal | Evidence / disposition |
|---|---|---|
| `func_80106278` | New short human comment | Body conditions, stores and calls only; all existing comments preserved. |
| `func_80106F38` | New short human comment | Body conditions, stores and calls only; all existing comments preserved. |

## m7-names22 r1 (2026-11-06)

Naming-only st0b then st00, starting at `afc59c1aa8a21c87af021c7d47aea6ecd4286481`; no master merge. Existing comments, member tokens and executable forms are preserved. The exact source comparison reconstructs BASE using only the recorded identifier-token substitutions and eight new headers; it leaves comments and literals intact and never substitutes a token after `.` or `->`.

No function, global or field names are applied. The 168 B `Stg_player_in_front_box` family (st0b `func_80109C08`) overlaps lane4, swfix and lane6 files. The 156 B animation-start family (st00 `func_801193D4`) also overlaps those lanes and st00 already has a separate `Stg_anim_start`; its numeric name stays. Protected functions and branch-changed functions are excluded.

### src/ovl/st0b/text_80101270.c (proposals only)

- `func_801078B0`: `arg0` → `rec`; deferred for inherited plain-form/extent lint.
- `func_80107C7C`: `arg0` → `rec`; deferred for inherited plain-form/extent lint.
- `func_8010920C`: `arg0` → `rec`; deferred for inherited plain-form/extent lint.
- `func_801095B0`: `arg0` → `rec`; deferred for inherited plain-form/extent lint.
- `func_80104404`: `arg0` → `unused`, `arg1` → `table_state`, `arg2` → `index`; deferred for inherited plain-form/extent lint.
- `func_801053B0`: `arg0` → `rec`; deferred for inherited plain-form/extent lint.
- `func_80102AA8`: `arg0` → `rec`, `temp_s1` → `table_state`; deferred for inherited plain-form/extent lint.
- `func_80102B30`: `arg0` → `rec`, `temp_s1` → `table_state`; deferred for inherited plain-form/extent lint.
- `func_80102BDC`: `arg0` → `rec`; deferred for inherited plain-form/extent lint.
- `func_80102CB4`: `arg0` → `rec`; deferred for inherited plain-form/extent lint.
- `func_80102F98`: `arg0` → `rec`; deferred for inherited plain-form/extent lint.
- `func_801030BC`: `arg0` → `rec`; deferred for inherited plain-form/extent lint.
- `func_80103724`: `arg0` → `rec`, `temp_s1` → `table_state`; deferred for inherited plain-form/extent lint.
- `func_80103BC8`: `arg0` → `unused`, `arg1` → `table_state`, `arg2` → `index`; deferred for inherited plain-form/extent lint.
- `func_80103D5C`: `temp_s1` → `table_state`; deferred for inherited plain-form/extent lint.
- `func_80103DE0`: `arg0` → `rec`; deferred for inherited plain-form/extent lint.
- `func_80103E68`: `arg0` → `rec`; deferred for inherited plain-form/extent lint.
- `func_80103F3C`: `arg0` → `rec`, `temp_s1` → `table_state`; deferred for inherited plain-form/extent lint.
- `func_8010403C`: `arg0` → `rec`, `temp_s1` → `table_state`; deferred for inherited plain-form/extent lint.
- `func_801040E8`: `arg0` → `rec`; deferred for inherited plain-form/extent lint.
- `func_801041A8`: `arg0` → `rec`, `temp_s1` → `table_state`; deferred for inherited plain-form/extent lint.
- `func_80104254`: `arg0` → `rec`, `temp_s1` → `table_state`; deferred for inherited plain-form/extent lint.
- `func_80103C10`: `arg0` → `rec`, `arg1` → `table_state`; deferred for inherited plain-form/extent lint.
- `func_80107F44`: `arg0` → `rec`; deferred for inherited plain-form/extent lint.
- `func_80105404`: `arg0` → `rec`; deferred for inherited plain-form/extent lint.
- `func_80109A60`: `arg0` → `rec`; deferred for inherited plain-form/extent lint.
- `func_801089CC`: `arg0` → `rec`; deferred for inherited plain-form/extent lint.
- `func_80102DD8`: `arg0` → `rec`, `arg1` → `table_state`; deferred for inherited plain-form/extent lint.
- `func_80106550`: `arg0` → `rec`; deferred for inherited plain-form/extent lint.
- `func_8010552C`: `arg0` → `rec`; deferred for inherited plain-form/extent lint.
- `func_80108DC8`: `arg0` → `rec`; deferred for inherited plain-form/extent lint.
- `func_801060F8`: `arg0` → `rec`; deferred for inherited plain-form/extent lint.
- `func_80107A14`: `arg0` → `rec`; deferred for inherited plain-form/extent lint.
- `func_80105790`: `arg0` → `rec`; deferred for inherited plain-form/extent lint.
- `func_80108804`: `arg0` → `rec`; deferred for inherited plain-form/extent lint.
- `func_80108D24`: `arg0` → `rec`; deferred for inherited plain-form/extent lint.
- `func_80109BB8`: `arg0` → `rec`, `arg1` → `mode`; deferred for inherited plain-form/extent lint.
- `func_80107D64`: `arg0` → `rec`; deferred for inherited plain-form/extent lint.
- `func_80109858`: `arg0` → `rec`; deferred for inherited plain-form/extent lint.
- `func_8010444C`: `arg0` → `rec`, `arg1` → `table_state`; deferred for inherited plain-form/extent lint.
- `func_80103410`: `arg0` → `rec`, `arg1` → `table_state`; deferred for inherited plain-form/extent lint.

### src/ovl/st0b/text_80116A88.c (proposals only)

- `func_80117938`: `arg0` → `rec`, `temp_v0` → `child`; deferred for inherited plain-form/extent lint.
- `func_80118404`: `arg0` → `rec`; deferred for inherited plain-form/extent lint.
- `func_80118824`: `arg0` → `rec`; deferred for inherited plain-form/extent lint.
- `func_80118730`: `arg0` → `rec`; deferred for inherited plain-form/extent lint.
- `func_801184C0`: `temp_v0` → `next_x`, `temp_v1` → `next_y`; deferred for inherited plain-form/extent lint.
- `func_801170A8`: `arg0` → `rec`; deferred for inherited plain-form/extent lint.
- `func_80117220`: `arg0` → `rec`, `temp_v1` → `state`, `temp_v1_2` → `count`; deferred for inherited plain-form/extent lint.
- `func_80118758`: `arg0` → `rec`, `temp_v1` → `phase`; deferred for inherited plain-form/extent lint.
- `func_801185D4`: `arg0` → `hdr`; deferred for inherited plain-form/extent lint.
- `func_80118450`: `arg0` → `rec`; deferred for inherited plain-form/extent lint.
- `func_80117F0C`: `arg0` → `rec`; deferred for inherited plain-form/extent lint.
- `func_801187D4`: `arg0` → `rec`, `temp_v1` → `phase`; deferred for inherited plain-form/extent lint.
- `func_8011850C`: `arg0` → `rec`; deferred for inherited plain-form/extent lint.

### src/ovl/st0b/text.c (proposals only)

- `func_80100AF8`: `arg0` → `rec`; deferred for inherited plain-form/extent lint.
- `func_80100FDC`: `arg0` → `rec`; deferred for inherited plain-form/extent lint.
- `func_80100A64`: `var_a0` → `request`; deferred for inherited plain-form/extent lint.

### src/ovl/st0b/text_80118D40.c (proposals only)

- `func_80118D40`: `arg0` → `handler`; deferred for inherited device lint.

### src/ovl/st00/text_801053B8.c (proposals only)

- `func_80105740`: `arg0` → `rec`; deferred for inherited plain-form/extent lint.
- `func_801062EC`: `arg0` → `rec`; deferred for inherited plain-form/extent lint.
- `func_80106584`: `arg0` → `rec`; deferred for inherited plain-form/extent lint.

### src/ovl/st0b/text_8010A110.c

Applied local/parameter names (the symbols keep their names):

| Function | Names |
|---|---|
| `func_80110964` | `arg0` → `rec`, `sp10` → `frame_pad` |
| `func_80110EDC` | `arg0` → `rec`, `sp10` → `frame_pad` |
| `func_80113120` | `arg0` → `rec`, `sp10` → `frame_pad` |

Proposals retained without changing their functions:

| Function | Proposed names | Reason |
|---|---|---|
| `func_8010CD90` | `arg0` → `rec`, `temp_a1` → `animation` | extent/layout lint |
| `func_80111D44` | `arg0` → `rec`, `arg1` → `unused`, `sp10` → `scale` | extent/layout lint |
| `func_80114360` | `arg0` → `rec` | extent/layout lint |
| `func_8010A558` | `arg0` → `rec`, `arg1` → `group_index`, `arg2` → `entry_index`, `temp_s0` → `group`, `temp_v1` → `group_entries`, `temp_a2` → `entry_offset`, `temp_s2` → `entry` | extent/layout lint |
| `func_8010DC28` | `arg0` → `rec`, `arg1` → `state_data`, `temp_v0` → `height_step`, `temp_s2` → `motion_result` | extent/layout lint |
| `func_8010B320` | `arg0` → `rec` | extent/layout lint |
| `func_8010B8D4` | `arg0` → `rec`, `arg1` → `brightness` | extent/layout lint |
| `func_80113410` | `arg0` → `rec` | extent/layout lint |
| `func_8011352C` | `arg0` → `rec` | extent/layout lint |
| `func_8010CC94` | `arg0` → `rec` | extent/layout lint |
| `func_8010CEE0` | `arg0` → `rec`, `temp_s1` → `subrecord`, `temp_s2` → `floor_y`, `temp_v0` → `collision_flags`, `var_v1` → `roll`, `temp_a1` → `animation`, `temp_a1_2` → `current_animation`, `temp_a3` → `effect_flags` | extent/layout lint |
| `func_8010E574` | `arg0` → `rec` | extent/layout lint |
| `func_8010F1F4` | `arg0` → `rec` | extent/layout lint |
| `func_80111970` | `arg0` → `rec`, `arg1` → `state_data`, `sp10` → `scale` | extent/layout lint |
| `func_8011250C` | `arg0` → `rec`, `arg1` → `state_data` | extent/layout lint |
| `func_80114F54` | `temp_v0` → `angle_step` | extent/layout lint |
| `func_8010FB6C` | `arg0` → `rec`, `temp_a1` → `position_z` | plain-form lint: PLAIN MATCHES, NEEDED without comment |
| `func_8010BED8` | `arg0` → `rec`, `arg1` → `state_data` | plain-form lint: variant compile error |
| `func_8010E36C` | `arg0` → `rec`, `sp10` → `base_heights` | plain-form lint: variant compile error |
| `func_8010F29C` | `arg0` → `rec`, `sp10` → `angles`, `sp18` → `scale`, `temp_s1` → `matrix`, `temp_s0` → `velocity_z`, `temp_s2` → `velocity_x` | plain-form lint: PLAIN MATCHES |
| `func_8010DA20` | `arg1` → `state_data` | plain-form lint: PLAIN MATCHES, NEEDED without comment |
| `func_80114C94` | `arg0` → `rec`, `temp_a0` → `kind_index`, `temp_a2` → `saved_state`, `temp_v1` → `next_phase` | plain-form lint: PLAIN MATCHES, NEEDED without comment |
| `func_80114838` | `arg0` → `rec`, `sp10` → `animation_kind` | plain-form lint: NEEDED without comment |
| `func_8010F534` | `arg0` → `rec` | plain-form lint: NEEDED without comment |
| `func_8010D8D0` | `arg1` → `state_data` | plain-form lint: PLAIN MATCHES |
| `func_8010D494` | `arg0` → `rec`, `arg1` → `other` | plain-form lint: PLAIN MATCHES |
| `func_8010D288` | `arg0` → `rec` | plain-form lint: PLAIN MATCHES, NEEDED without comment |
| `func_8010C69C` | `arg0` → `rec`, `arg1` → `state_data` | plain-form lint: NEEDED without comment, variant compile error |
| `func_8010F160` | `arg0` → `rec` | plain-form lint: PLAIN MATCHES |
| `func_8010C3B0` | `arg0` → `record_bytes`, `arg1` → `state_data` | plain-form lint: NEEDED without comment |
| `func_80113848` | `arg0` → `rec` | plain-form lint: NEEDED without comment |
| `func_8010E5F0` | `arg0` → `rec` | plain-form lint: PLAIN MATCHES |
| `func_8011083C` | `arg0` → `rec`, `sp28` → `effect_position` | plain-form lint: NEEDED without comment |
| `func_8011396C` | `arg0` → `rec`, `temp_v0` → `remaining` | plain-form lint: PLAIN MATCHES, NEEDED without comment |
| `func_80115570` | `arg0` → `rec` | plain-form lint: PLAIN MATCHES, NEEDED without comment |
| `func_80111884` | `arg0` → `rec` | plain-form lint: PLAIN MATCHES, NEEDED without comment |
| `func_80113A60` | `arg0` → `rec` | plain-form lint: NEEDED without comment |
| `func_8011010C` | `arg1` → `rec`, `arg0` → `direction` | plain-form lint: NEEDED without comment |

### src/ovl/st00/text_80111718.c

Applied local/parameter names (the symbols keep their names):

| Function | Names |
|---|---|
| `func_801145D4` | `arg0` → `record_bytes` |
| `func_80115E34` | `arg0` → `record_bytes` |
| `func_80117538` | `arg0` → `record_bytes` |
| `func_80117720` | `arg0` → `record_bytes` |
| `func_80117A94` | `arg0` → `record_bytes` |
| `func_801182AC` | `arg0` → `record_bytes` |
| `func_801185BC` | `arg0` → `word28`, `arg1` → `value2C`, `arg2` → `value2E`, `arg3` → `value30`, `arg4` → `subtype` |
| `func_80118648` | `arg0` → `position`, `arg1` → `angle_x`, `arg2` → `angle_y`, `arg3` → `word3C`, `arg4` → `subtype` |

New short headers: `func_801174C4`, `func_80118520`. Empty handlers are described as empty; dispatch headers name only the calls and condition visible in the body.

Proposals retained without changing their functions:

| Function | Proposed names | Reason |
|---|---|---|
| `func_80112C70` | `arg0` → `rec` | extent/layout lint |
| `func_80112C84` | `arg0` → `rec` | extent/layout lint |
| `func_8011308C` | `arg0` → `rec` | extent/layout lint |
| `func_801130A8` | `arg0` → `rec` | extent/layout lint |
| `func_801132BC` | `arg0` → `rec` | extent/layout lint |
| `func_801132EC` | `arg0` → `rec` | extent/layout lint |
| `func_80113390` | `arg0` → `rec` | extent/layout lint |
| `func_801133B4` | `arg0` → `rec` | extent/layout lint |
| `func_80113528` | `arg0` → `rec` | extent/layout lint |
| `func_80113544` | `arg0` → `rec` | extent/layout lint |
| `func_801135E4` | `arg0` → `rec` | extent/layout lint |
| `func_80113600` | `arg0` → `rec` | extent/layout lint |
| `func_80114504` | `arg0` → `rec` | extent/layout lint |
| `func_80111CD0` | `arg0` → `rec` | extent/layout lint |
| `func_80112D14` | `arg0` → `rec` | extent/layout lint |
| `func_8011381C` | `arg0` → `rec` | extent/layout lint |
| `func_801145F4` | `arg1` → `entry` | extent/layout lint |
| `func_8011466C` | `arg1` → `entry` | extent/layout lint |
| `func_80114774` | `arg1` → `entry` | extent/layout lint |
| `func_80114838` | `arg1` → `entry` | extent/layout lint |
| `func_801148F4` | `arg1` → `entry` | extent/layout lint |
| `func_80114A34` | `arg1` → `entry` | extent/layout lint |
| `func_80114AAC` | `arg1` → `entry` | extent/layout lint |
| `func_80114C88` | `arg1` → `entry` | extent/layout lint |
| `func_80114D90` | `arg1` → `entry` | extent/layout lint |
| `func_80114E98` | `arg1` → `entry` | extent/layout lint |
| `func_80114FE0` | `arg1` → `entry` | extent/layout lint |
| `func_801150CC` | `arg1` → `entry` | extent/layout lint |
| `func_80115210` | `arg1` → `entry` | extent/layout lint |
| `func_80115330` | `arg1` → `entry` | extent/layout lint |

### src/ovl/st00/text_8010A9C8.c

Applied local/parameter names (the symbols keep their names):

| Function | Names |
|---|---|
| `func_8010C35C` | `arg0` → `rec` |
| `func_8010C5D0` | `arg0` → `rec`, `arg1` → `table_index` |
| `func_8010C644` | `arg1` → `table_index` |
| `func_8010D7A4` | `arg0` → `rec` |
| `func_8010DC84` | `arg0` → `rec` |
| `func_8010E1E4` | `arg0` → `rec` |
| `func_8010FC88` | `arg0` → `rec` |
| `func_80110164` | `arg1` → `fx` |
| `func_801101BC` | `arg1` → `fx` |

New short headers: `func_8010DE60`, `func_8010EF74`, `func_80110834`, `func_80110854`. Empty handlers are described as empty; dispatch headers name only the calls and condition visible in the body.

Proposals retained without changing their functions:

| Function | Proposed names | Reason |
|---|---|---|
| `func_8010C930` | `arg0` → `rec` | extent/layout lint |
| `func_8010F354` | `arg0` → `rec`, `sp28` → `position` | extent/layout lint |
| `func_8010F47C` | `arg0` → `rec`, `sp10` → `frame_pad` | extent/layout lint |
| `func_8010F674` | `arg0` → `rec`, `sp10` → `frame_pad` | extent/layout lint |
| `func_8010F9F4` | `arg0` → `rec`, `sp10` → `frame_pad` | extent/layout lint |

### src/ovl/st00/text_80106B10.c

Applied local/parameter names (the symbols keep their names):

| Function | Names |
|---|---|
| `func_801071C0` | `arg0` → `rec` |
| `func_80107230` | `arg0` → `rec` |
| `func_8010730C` | `arg0` → `rec` |
| `func_80107384` | `arg0` → `record_bytes` |

### src/ovl/st00/text_80102C9C.c

Applied local/parameter names (the symbols keep their names):

| Function | Names |
|---|---|
| `func_80104764` | `arg0` → `rec` |
| `func_80104808` | `arg0` → `rec` |

New short headers: `func_80104524`. Empty handlers are described as empty; dispatch headers name only the calls and condition visible in the body.

Proposals retained without changing their functions:

| Function | Proposed names | Reason |
|---|---|---|
| `func_80103B58` | `arg0` → `rec` | extent/layout lint |
| `func_80103DFC` | `arg0` → `rec` | extent/layout lint |
| `func_80104078` | `arg0` → `rec` | extent/layout lint |
| `func_801041B0` | `arg0` → `rec` | extent/layout lint |
| `func_80102C9C` | `arg0` → `rec` | extent/layout lint |
| `func_80104864` | `arg0` → `rec` | extent/layout lint |
| `func_80104BE4` | `arg0` → `rec` | extent/layout lint |

### src/ovl/st00/text_801010C4.c


New short headers: `func_80101618`. Empty handlers are described as empty; dispatch headers name only the calls and condition visible in the body.

Proposals retained without changing their functions:

| Function | Proposed names | Reason |
|---|---|---|
| `func_80102600` | `arg0` → `rec` | extent/layout lint |
| `func_80102410` | `arg0` → `rec` | extent/layout lint |
| `func_8010226C` | `arg0` → `rec` | extent/layout lint |
| `func_801029B4` | `arg0` → `rec` | extent/layout lint |

## m7-names23 r1

Naming-only pass in st03, then st09, from `8e9049324699175201e87208b3a19c95c1da4c68` (no master merge). The per-function identifier substitutions below, reversed in code tokens, and removal of the added comments and `PS1-layout` tags restore every file's comment-stripped token stream at the base (checked per file with a token-level bijection compare; `make check` byte-identical at each commit). Two short human comments were added (st09 `func_8010BED8`, `func_8011661C`); no function, global or field names. The `sp10[N]` frame-slot pads keep their names by convention. Functions changed by other lanes, and functions whose rename would expose untagged byte views that need a code-form fix, were skipped; the list is in the lane report.

### st03/text.c

1 functions; 1 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_80101064` | `temp_v0` → `obj` |

### st03/text_801048E0.c

4 functions; 8 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_80105178` | `arg0` → `rec`, `temp_a1` → `cur` |
| `func_8010593C` | `t1` → `left`, `t2` → `phase`, `t3` → `left3` |
| `func_80106880` | `t` → `left1`, `t2` → `left2` |
| `func_8010A49C` | `arg1` → `sel` |

### st03/text_8010A5D0.c

1 functions; 2 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_8010B2CC` | `arg0` → `rec`, `temp` → `new_y` |

### st03/text_8010B444.c

2 functions; 2 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_8010B63C` | `arg0` → `rec` |
| `func_8010B96C` | `arg0` → `rec` |

### st03/text_8010BB0C.c

4 functions; 8 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_8010BB0C` | `arg1` → `unused` |
| `func_8010BF4C` | `arg0` → `rec`, `arg1` → `unused`, `temp_v0` → `turn` |
| `func_8010C204` | `arg0` → `rec`, `arg1` → `on` |
| `func_8010C224` | `arg0` → `rec`, `arg1` → `on` |

### st03/text_8010CD68.c

3 functions; 12 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_8010D020` | `arg0` → `rec`, `temp_v0` → `new_y` |
| `func_8010D4C0` | `arg0` → `rec`, `temp_a0` → `st`, `temp_t0` → `sub`, `temp_v0` → `turn` |
| `func_8010DC74` | `arg0` → `rec`, `temp_v0` → `dx`, `temp_v0_2` → `dz`, `temp_v1` → `idx`, `temp_a0` → `st`, `temp_s1` → `sub` |

### st03/text_8010EC54.c

7 functions; 10 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_8010F7EC` | `arg1` → `bits` |
| `func_8010F878` | `arg1` → `go` |
| `func_8010FA58` | `arg0` → `rec` |
| `func_8010FB74` | `arg0` → `rec` |
| `func_801105B8` | `arg0` → `rec` |
| `func_80110D70` | `arg0` → `rec`, `sp10` → `scale` |
| `func_801111A4` | `arg0` → `rec`, `temp_a1` → `off`, `temp_v0` → `d` |

### st09/text.c

9 functions; 13 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_80100788` | `arg0` → `cut` |
| `func_80100B20` | `arg0` → `mode` |
| `func_80100D14` | `arg0` → `slot`, `temp_v0` → `kind`, `temp_s0` → `rec` |
| `func_80101740` | `arg0` → `base` |
| `func_80101FC8` | `a1` → `p328` |
| `func_80103450` | `arg0` → `rec` |
| `func_801037E4` | `arg0` → `rec` |
| `func_80103A48` | `arg0` → `rec` |
| `func_80103A68` | `var_v0` → `ok`, `temp_v0` → `left`, `temp_a0` → `grp` |

### st09/text_801059D4.c

13 functions; 24 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_801063A4` | `temp_a1` → `subp`, `temp_v0` → `count` |
| `func_80106424` | `temp_s1` → `sub`, `temp_a2` → `step`, `temp_v0` → `count`, `temp_v0_2` → `fx` |
| `func_80106D1C` | `arg0` → `rec`, `sp10` → `ref` |
| `func_80106FCC` | `arg0` → `rec`, `s6` → `grp` |
| `func_801076FC` | `temp_a1` → `flags`, `temp_v0_ptr` → `timer`, `temp_v0` → `left` |
| `func_80107828` | `temp_v0` → `ylevel` |
| `func_80107D28` | `sp10` → `copy` |
| `func_80108384` | `temp_a1` → `st`, `temp_a0` → `byteA4` |
| `func_8010870C` | `arg0` → `rec` |
| `func_80108A8C` | `arg0` → `rec` |
| `func_8010981C` | `arg0` → `rec` |
| `func_80109ED4` | `arg0` → `rec`, `temp_a1` → `fixw` |
| `func_80109FA0` | `arg0` → `rec`, `sp18` → `turned` |

### st09/text_8010A13C.c

34 functions; 67 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_8010A574` | `arg0` → `rec`, `arg1` → `unused`, `temp_s1` → `sub`, `var_v0` → `flags` |
| `func_8010A7EC` | `arg0` → `rec` |
| `func_8010A85C` | `arg0` → `rec` |
| `func_8010A938` | `arg0` → `rec` |
| `func_8010A9B0` | `arg0` → `rec` |
| `func_8010AA1C` | `sp10` → `out`, `sp20` → `spec` |
| `func_8010AAB4` | `temp_a2` → `dmg`, `temp_v1` → `packed` |
| `func_8010AB1C` | `arg0` → `dst`, `arg1` → `yaw`, `arg2` → `fwd`, `arg3` → `up`, `arg4` → `side`, `var_s2` → `fwd2`, `var_s1` → `side2`, `var_a0` → `angle` |
| `func_8010AD14` | `arg0` → `rec`, `s2` → `p348`, `s1` → `p64` |
| `func_8010B9B8` | `arg0` → `rec`, `temp_s1` → `p64` |
| `func_8010BCC8` | `arg0` → `raw` |
| `func_8010BE3C` | `arg0` → `raw` |
| `func_8010CAB4` | `temp_s1` → `ylevel`, `temp_v0` → `b66`, `temp_v0_2` → `dec` |
| `func_8010CCE0` | `temp_v0` → `next` |
| `func_8010D0C0` | `temp_v0` → `fx` |
| `func_8010D2FC` | `arg0` → `rec` |
| `func_8010D33C` | `arg0` → `rec` |
| `func_8010D3A4` | `arg0` → `rec` |
| `func_8010D45C` | `arg0` → `rec` |
| `func_8010DA68` | `arg0` → `rec`, `temp_s0` → `posp`, `temp_v0` → `angle` |
| `func_8010DCB4` | `temp_v0` → `timer` |
| `func_8010DD00` | `temp_v0` → `timer` |
| `func_8010DF14` | `var_a1` → `hit`, `temp_v0` → `timer`, `temp_v1` → `byteA4`, `temp_v2` → `countA`, `temp_v3` → `tblA` |
| `func_8010DFF4` | `var_a0` → `hit`, `var_s1` → `go`, `temp_v0` → `timer`, `temp_v1` → `byteA4`, `temp_v2` → `countA`, `temp_v3` → `tblB`, `temp_s2` → `tail` |
| `func_8010E168` | `temp_v0` → `timer` |
| `func_8010E480` | `arg0` → `rec` |
| `func_8010EA34` | `temp_v0` → `t1`, `temp_v0_2` → `t2` |
| `func_8010EB04` | `temp_v0` → `turn` |
| `func_8010EB94` | `temp_v0` → `turn`, `temp_v0_2` → `turn16`, `temp_v1` → `byteA4` |
| `func_8010EC64` | `temp_v0` → `fx` |
| `func_8010EDD4` | `temp_v0` → `res` |
| `func_8010EEB0` | `temp_v0` → `left` |
| `func_8010F8B4` | `arg0` → `raw` |
| `func_8010FBB8` | `arg0` → `rec`, `temp_a1` → `anim` |

### st09/text_80111650.c

3 functions; 4 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_80112B5C` | `arg0` → `rec`, `sp28` → `src` |
| `func_8011396C` | `arg1` → `fx` |
| `func_801139C4` | `arg1` → `fx` |

### st09/text_80115014.c

5 functions; 7 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_801158E4` | `sp20` → `flag` |
| `func_8011600C` | `temp_v0` → `pick_a`, `temp_v1` → `pick_b` |
| `func_801163B4` | `temp_v1` → `cur` |
| `func_8011678C` | `temp_v0` → `turn` |
| `func_80116800` | `temp_v0` → `new_f54`, `temp_v0_2` → `counter` |

### st09/text_80116C14.c

2 functions; 4 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_80116C14` | `sp0` → `f24_vals`, `sp8` → `f0C_vals` |
| `func_80116F08` | `arg0` → `obj`, `temp` → `t` |

### st09/text_801178B4.c

2 functions; 2 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_80118B30` | `arg0` → `r` |
| `func_8011A440` | `arg0` → `obj` |

## m7-names25 r1

Naming-only pass in st08 and st13 from `485ff1c9fdca5f51c608a46cf2d3890e0a7a3409`, largest leftover files first. Seven empty-body functions in st13 got a one-line comment (`text_80104F90.c`: four; `text.c`: `func_80100800`, `func_8010160C`; `text_80111B50.c`: `func_801138B8`). The other changes are local and parameter renames: reversing the substitutions in the per-file tables below (not the r2 deferred list at the end) in code tokens (outside member access) and removing the seven comments gives code identical to the base, token for token. No function, global or field was renamed, so no consumer outside st08/st13 was touched. Left as they were: parameters that a file-local macro body names (`FADE`/`ORB` in st08 `text_8010B248.c`: `func_8010CED8`, `func_8010D06C`, `func_8010D260`, `func_8010E064`); parameters stored into unnamed globals whose role would be a guess (st08 `func_80100724`, `func_80101478`, `func_8010159C`, `func_801100C0`); st08 `func_801039D8` (`arg0` only in a codegen comment); and st13 `func_80103A4C` and `func_80104C9C`.

### st13/text_80104F90.c

34 functions; 41 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_801059E4` | `arg0` → `fx` |
| `func_80106E10` | `arg0` → `fx` |
| `func_80106E18` | `arg0` → `rec` |
| `func_801070D8` | `temp_v0` → `ang` |
| `func_8010710C` | `arg0` → `rec` |
| `func_80107134` | `arg0` → `fx` |
| `func_80107248` | `sp28` → `pos` |
| `func_80107338` | `arg0` → `rec` |
| `func_80107DDC` | `arg0` → `rec` |
| `func_8010834C` | `arg1` → `rows` |
| `func_8010B73C` | `arg0` → `kind` |
| `func_8010B7DC` | `arg0` → `kind` |
| `func_8010B7EC` | `arg0` → `kind` |
| `func_8010B82C` | `arg1` → `mode` |
| `func_8010B924` | `arg0` → `rec` |
| `func_8010B9F0` | `arg0` → `rec`, `sp18` → `pos` |
| `func_8010C2AC` | `temp_v0` → `left` |
| `func_8010C46C` | `sp10` → `out`, `sp20` → `ids` |
| `func_8010C504` | `temp_v1` → `w`, `temp_a2` → `damage` |
| `func_8010C64C` | `temp_v0` → `obj` |
| `func_8010CAD4` | `sp28` → `ofs`, `sp30` → `rot` |
| `func_8010D408` | `temp_s1` → `b64` |
| `func_8010D88C` | `arg0` → `p` |
| `func_8010E730` | `temp_v0` → `next` |
| `func_8010EB10` | `temp_v0` → `fx` |
| `func_8010ED4C` | `arg0` → `p` |
| `func_8010EFD4` | `arg0` → `rec` |
| `func_8010F588` | `temp_v0` → `left34C`, `temp_v0_2` → `left350` |
| `func_8010F658` | `temp_v0` → `d` |
| `func_8010F6E8` | `temp_v0` → `turn`, `temp_v0_2` → `turn16`, `temp_v1` → `fa4` |
| `func_8010F7B8` | `temp_v0` → `obj` |
| `func_8010F928` | `temp_v0` → `res` |
| `func_8010FA04` | `temp_v0` → `left` |
| `func_8010FEF4` | `temp_v0` → `res` |

### st08/text_801077AC.c

18 functions; 24 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_80107AE4` | `temp_v0` → `h16` |
| `func_80107C70` | `arg1` → `unused`, `temp_v0` → `h16` |
| `func_80107D70` | `arg1` → `unused` |
| `func_80107EA8` | `arg0` → `p`, `arg1` → `unused` |
| `func_80108180` | `temp_v0` → `count` |
| `func_8010859C` | `arg0` → `rec` |
| `func_80108C68` | `temp_v0` → `dist`, `temp_v1` → `state` |
| `func_8010974C` | `temp_s1` → `m` |
| `func_801099DC` | `temp_a1` → `v`, `temp_s1` → `m` |
| `func_80109B44` | `arg1` → `unused` |
| `func_80109B7C` | `arg1` → `unused` |
| `func_80109BF8` | `arg1` → `unused` |
| `func_80109FBC` | `arg0` → `rec` |
| `func_8010A8E8` | `arg1` → `unused` |
| `func_8010A8F0` | `arg0` → `p`, `arg1` → `unused` |
| `func_8010A910` | `arg0` → `fx` |
| `func_8010AA94` | `sp10` → `scale` |
| `func_8010AEC8` | `temp_a1` → `ofs`, `temp_v0` → `dist` |

### st08/text_8010B248.c

17 functions; 30 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_8010B774` | `arg0` → `mv`, `temp_v0` → `hit` |
| `func_8010B888` | `arg0` → `obj`, `temp_s0` → `m`, `temp_a1` → `v` |
| `func_8010B9D0` | `arg1` → `unused` |
| `func_8010BBE0` | `temp_a0` → `st`, `temp_v1` → `st32` |
| `func_8010BCBC` | `arg0` → `fx`, `arg1` → `factor`, `temp_s0` → `m` |
| `func_8010BD3C` | `sp28` → `buf` |
| `func_8010C4AC` | `sp28` → `buf` |
| `func_8010C544` | `arg1` → `ang` |
| `func_8010D000` | `temp_s0` → `tile` |
| `func_8010D1A0` | `arg0` → `rec`, `sp28` → `buf` |
| `func_8010DFE8` | `arg0` → `group`, `arg1` → `idx` |
| `func_8010EA20` | `temp_v0` → `flag` |
| `func_8010EB70` | `arg0` → `rec`, `sp28` → `buf` |
| `func_8010FB38` | `arg0` → `box`, `arg1` → `side`, `arg2` → `gap`, `arg3` → `span` |
| `func_8010FE78` | `arg0` → `rec` |
| `func_80110084` | `arg0` → `fx` |
| `func_80110314` | `arg0` → `slots`, `arg1` → `newkey` |

### st13/text.c

23 functions; 35 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_801006DC` | `arg0` → `rec` |
| `func_80100988` | `var_s0` → `id` |
| `func_80100BAC` | `temp_v0` → `v` |
| `func_801011FC` | `arg0` → `rec` |
| `func_801017DC` | `arg0` → `rec` |
| `func_801012E8` | `temp_a1` → `ang`, `temp_a0` → `hit`, `temp_v1` → `w38`, `temp_v0` → `w36`, `temp_v0_2` → `w34`, `temp_v1_2` → `a56`, `temp_a2` → `a5E`, `temp_a0_2` → `diff`, `var_a1` → `adiff` |
| `func_8010150C` | `var_a0` → `hit`, `temp_v0` → `kind` |
| `func_80101614` | `temp_v0` → `p` |
| `func_80101B28` | `arg1` → `mode` |
| `func_80101B84` | `arg0` → `p` |
| `func_80101BD8` | `arg0` → `p` |
| `func_80101D78` | `temp_v1` → `x`, `temp_a0` → `y`, `temp_a1` → `z` |
| `func_80102088` | `sp10` → `pad` |
| `func_801024F4` | `sp10` → `pad` |
| `func_80102894` | `sp10` → `pad` |
| `func_80102D70` | `arg1` → `fx` |
| `func_80102DC8` | `arg1` → `fx` |
| `func_80103DF4` | `temp_v1` → `ang54` |
| `func_801041CC` | `temp_v0` → `turn` |
| `func_80104240` | `temp_v0` → `ang`, `temp_v0_2` → `cnt` |
| `func_80104948` | `arg0` → `fx` |
| `func_80104B68` | `arg0` → `init` |
| `func_8010160C` | `arg0` → `unused` |

### st08/text_80102498.c

12 functions; 19 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_80102498` | `sp10` → `vec`, `sp20` → `rpos` |
| `func_801053BC` | `arg0` → `v` |
| `func_8010545C` | `arg0` → `v` |
| `func_8010546C` | `arg0` → `v` |
| `func_80105C2C` | `temp_v1` → `fx`, `temp_v0` → `fz`, `temp_v1_2` → `fy` |
| `func_80106770` | `arg0` → `rec`, `temp_a1` → `w28` |
| `func_80106D50` | `arg1` → `unused`, `temp_v0` → `turn` |
| `func_80107008` | `arg0` → `p`, `arg1` → `on` |
| `func_80107028` | `arg0` → `p`, `arg1` → `on` |
| `func_80107180` | `arg1` → `on` |
| `func_801071F4` | `arg1` → `out` |
| `func_80107620` | `temp_v0` → `y` |

### st08/text.c

11 functions; 14 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_80100690` | `temp_v1` → `v` |
| `func_801008D8` | `arg0` → `p` |
| `func_80100984` | `arg0` → `p` |
| `func_80100E94` | `temp_v1` → `v` |
| `func_80100F48` | `temp_v1` → `v` |
| `func_80100FFC` | `temp_v1` → `v` |
| `func_801010B0` | `temp_v1` → `v` |
| `func_8010116C` | `temp_v1` → `v` |
| `func_80101508` | `arg0` → `tab`, `arg1` → `v` |
| `func_80101798` | `temp_v0` → `obj`, `temp_v0_2` → `obj2`, `temp_v0_3` → `obj3` |
| `func_80101F84` | `arg0` → `record` |

### st08/text_801105AC.c

6 functions; 8 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_80110BDC` | `arg0` → `rec` |
| `func_80111248` | `arg0` → `self` |
| `func_80111370` | `arg0` → `debris` |
| `func_801116E0` | `arg0` → `rec` |
| `func_80111B08` | `sp10` → `buf`, `sp18` → `vec` |
| `Stg_tile_anim_step` | `sp10` → `buf`, `sp18` → `vec` |

### st13/text_80110A10.c

4 functions; 7 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_80110D6C` | `temp_v0` → `d`, `temp_v1` → `v` |
| `func_80111474` | `arg1` → `flags`, `temp_v0` → `old`, `var_v1` → `v` |
| `func_801115A8` | `arg1` → `flags` |
| `func_80111634` | `arg1` → `on` |

### st13/text_8011417C.c

5 functions; 12 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_801142D4` | `sp10` → `buf`, `sp18` → `vec`, `var_s1` → `pair` |
| `func_80114748` | `sp10` → `buf`, `sp18` → `vec` |
| `func_80114B8C` | `arg0` → `rec` |
| `func_80114F98` | `temp_v1` → `merged`, `var_a2` → `acc`, `var_a1` → `i`, `var_a0` → `cur`, `temp_v0` → `w` |
| `func_801150F4` | `arg0` → `rec` |

### st13/text_80111B50.c

3 functions; 4 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_80113758` | `arg0` → `idx` |
| `func_80113794` | `arg0` → `idx` |
| `func_801138C0` | `temp_v0` → `saved170`, `temp_a0` → `saved171` |

### Deferred proposals (r2: lint findings in BASE code)

Review r1 (CHANGES REQUESTED) asked for no renames in functions whose BASE code has an unresolved mandatory lint finding. These 29 functions are back to their `485ff1c9f` spellings and comments (devicelint D15 carry-temp: st08 `func_8010E6C4`; formlint PLAIN MATCHES or NEEDED without a comment: the others). Their 65 names stay here as proposals, to apply after a form pass has cleared the finding. They are not in the code and not in the counts above.

| File | Function | Proposed substitutions |
| --- | --- | --- |
| `st08/text.c` | `func_80102328` | `temp_v1` → `v` |
| `st08/text_80102498.c` | `func_801054AC` | `arg1` → `mode` |
| `st08/text_80102498.c` | `func_80106910` | `arg1` → `unused` |
| `st08/text_80102498.c` | `func_80106EB8` | `arg1` → `flags`, `temp_a1` → `bits`, `temp_v0` → `sv`, `var_v1` → `v`, `temp_s0` → `sub` |
| `st08/text_80102498.c` | `func_80107364` | `temp_v0` → `y`, `temp_v1` → `next` |
| `st08/text_80102498.c` | `func_801073F8` | `sp10` → `out`, `temp_v0` → `lim` |
| `st08/text_80102498.c` | `func_801076BC` | `arg0` → `obj`, `temp_a1` → `w28`, `temp_v0` → `st` |
| `st08/text_801077AC.c` | `func_80107DC8` | `arg1` → `unused`, `temp_v0` → `dist`, `temp_v1_2` → `lim`, `temp_a0` → `state` |
| `st08/text_801077AC.c` | `func_801084C0` | `temp_a1` → `speed`, `temp_v0` → `h16` |
| `st08/text_801077AC.c` | `func_80109370` | `arg1` → `flags`, `temp_v0` → `v16`, `var_v1` → `v` |
| `st08/text_801077AC.c` | `func_801094A4` | `arg1` → `flags` |
| `st08/text_801077AC.c` | `func_80109530` | `arg1` → `value` |
| `st08/text_801077AC.c` | `func_801095A0` | `sp10` → `out`, `sp20` → `ids` |
| `st08/text_801077AC.c` | `func_8010A7E4` | `arg1` → `unused`, `temp_s1` → `m`, `temp_v0` → `old00`, `temp_v1` → `b0C` |
| `st08/text_801077AC.c` | `func_8010AF40` | `temp_v0_3` → `ang`, `temp_v1` → `speed`, `temp_v1_2` → `diff`, `temp_v0` → `dist`, `var_v1` → `d`, `temp_s1` → `pos`, `temp_v0_2` → `idx` |
| `st08/text_8010B248.c` | `func_8010E114` | `sp28` → `buf` |
| `st08/text_8010B248.c` | `func_8010E6C4` | `temp_v0` → `obj` |
| `st08/text_8010B248.c` | `func_8010EAA8` | `var_s0` → `i`, `temp_v0` → `obj` |
| `st08/text_8010B248.c` | `func_8010FFB0` | `arg0` → `rec`, `temp_s0` → `m` |
| `st08/text_801105AC.c` | `func_80110D44` | `arg0` → `rec` |
| `st08/text_801105AC.c` | `func_80111A2C` | `temp_v0` → `node`, `temp_v1` → `v` |
| `st08/text_801105AC.c` | `func_80111D60` | `temp_v0` → `node`, `temp_v1` → `v` |
| `st13/text_80104F90.c` | `func_80109524` | `arg0` → `rec` |
| `st13/text_80104F90.c` | `func_801098F0` | `arg0` → `rec` |
| `st13/text_80104F90.c` | `func_8010AE80` | `arg0` → `rec` |
| `st13/text_80104F90.c` | `func_8010B224` | `arg0` → `rec` |
| `st13/text_80104F90.c` | `func_8010C56C` | `arg0` → `dst`, `arg1` → `yaw`, `arg2` → `z`, `arg3` → `y`, `arg4` → `x`, `var_a0` → `ang`, `var_s2` → `nz`, `var_s1` → `nx` |
| `st13/text_80104F90.c` | `func_8010D718` | `arg0` → `p` |
| `st13/text_80110A10.c` | `func_801116A4` | `sp10` → `out`, `sp20` → `args` |

r2 also tagged the `buf[0..7] = D_801189E8[(s8)pair[1]][N]` run in st13 `func_801142D4` (`text_8011417C.c`) with one descriptive `/* PS1-layout: ... */` comment line (extentlint), and corrected five `sp28` rows in `st08/text_8010B248.c` from `pos` to `buf`. Totals after r2: st08 95 names in 64 functions, st13 99 names in 69 functions, plus the seven empty-body comments.

## m7-names24 r1

Naming-only pass in st06, then st19, from `72c9a3a3d92111a2eef9a85a05eb8480b47cd7d8` (BASE: the commit that merged master into farmhits). The per-function identifier substitutions below, reversed in code tokens, restore every file's comment-stripped token stream at its parent commit (checked per file with a token-level reverse-mapping compare: each changed code token must be a listed substitution inside its own function, and every listed substitution must be used; a scope-aware check found no new name that is a file-scope or header-level identifier or already used in the same function; `make check` byte-identical at each commit). r1 added no comments; r2 added measured comments at the 12 NEEDED formlint sites of 7 st06 functions (`7fce44c03`). The r1 family name `Stg_player_in_front_box` (st06 `func_8010BCB0`, st19 `func_801037DC`) was reverted in r2 (`8902be28d`, `b53b26f66`) and is a deferred proposal in `docs/naming.md`, so this pass now applies no symbol names. The tables below list the completed names (132 functions, 174 identifiers); the deferred proposals follow under "Deferred proposals (r2)". The `sp10[N]` frame-slot pads keep their names by convention. Two st19 functions that read their parameter only through a file-local `ORB` macro (`func_8010C950`, `func_8010D754`) were skipped; the skipped list is in the lane report.

### st06/text_801142A8.c

29 functions; 36 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_801142A8` | `arg1` → `spare` |
| `func_80114430` | `arg1` → `spare` |
| `func_80114450` | `arg0` → `fx_rec` |
| `func_8011448C` | `arg0` → `stg_rec` |
| `func_801144DC` | `temp_v0` → `row`, `temp_v1` → `new_y` |
| `func_80114EE4` | `arg0` → `rec_bytes` |
| `func_8011505C` | `arg1` → `bit_idx` |
| `func_801154E4` | `arg0` → `stg_rec` |
| `func_801155C8` | `arg0` → `rec_ptr` |
| `func_80115670` | `arg0` → `rec_bytes` |
| `func_80115764` | `arg0` → `fx_rec` |
| `func_80115BAC` | `arg1` → `spare`, `temp_v0` → `new_y` |
| `func_80115CAC` | `arg1` → `spare` |
| `func_80115DE4` | `arg1` → `spare` |
| `func_80116048` | `temp_s1` → `tab_rec` |
| `func_801160B4` | `temp_s1` → `tab_rec` |
| `func_8011611C` | `temp_s1` → `tab_rec` |
| `func_8011620C` | `temp_s1` → `tab_rec` |
| `func_80116294` | `temp_s1` → `tab_rec` |
| `func_80116304` | `temp_s1` → `tab_rec` |
| `func_80116394` | `temp_s1` → `tab_rec` |
| `func_80116488` | `temp_s1` → `tab_rec` |
| `func_80116760` | `temp_s1` → `tab_rec` |
| `func_8011680C` | `temp_s1` → `tab_rec`, `temp_v1` → `cnt_val` |
| `func_8011692C` | `temp_s1` → `tab_rec` |
| `func_80116994` | `temp_s1` → `tab_rec` |
| `func_80116A8C` | `arg0` → `spare`, `arg1` → `tab_rec`, `arg2` → `tab_idx` |
| `func_80116C20` | `arg0` → `stg_rec`, `temp_a1` → `anim_id` |
| `func_80116D28` | `arg1` → `spare`, `arg2` → `tab_bytes` |

### st06/text_80117290.c

19 functions; 30 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_80117290` | `arg0` → `stg` |
| `func_801187D4` | `temp_v0` → `fx_rec` |
| `func_801188E4` | `temp_a0` → `fa4`, `temp_v0` → `new_obj` |
| `func_80119338` | `temp_s0` → `tile` |
| `func_8011AA10` | `arg0` → `box`, `arg1` → `side`, `arg2` → `delta`, `arg3` → `width` |
| `func_8011AFD0` | `arg0` → `stg` |
| `func_8011B164` | `temp_v0` → `value` |
| `func_8011B3E0` | `temp_a0` → `entry`, `var_s0` → `cur`, `var_s1` → `step_i` |
| `func_8011B4E0` | `arg0` → `value` |
| `func_8011C060` | `arg0` → `src` |
| `func_8011C478` | `temp_a1` → `saved_f28`, `temp_s1` → `mtx` |
| `func_8011D18C` | `arg0` → `stg`, `sp28` → `halves` |
| `func_8011DFF4` | `arg1` → `fx_rec` |
| `func_8011E030` | `arg0` → `stg`, `temp_s1` → `mtx` |
| `func_8011E7E8` | `arg1` → `buf` |
| `func_8011F1B4` | `temp_s0` → `mtx` |
| `func_8011F504` | `arg0` → `fx_rec` |
| `func_8011F540` | `temp_a1` → `saved_f28`, `temp_s1` → `mtx` |
| `func_8011FABC` | `temp_a1` → `byte_off`, `temp_v0` → `retval` |

### st06/text_8011FE3C.c

4 functions; 8 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_80120368` | `arg0` → `mv`, `temp_v0` → `hit_val` |
| `func_8012047C` | `temp_a1` → `saved_f28`, `temp_s0` → `mtx` |
| `func_80120A2C` | `arg0` → `fx_rec`, `arg1` → `scale_val`, `temp_s0` → `mtx` |
| `func_801211A0` | `arg0` → `src_fx` |

### st06/text_8011335C.c

1 functions; 1 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_801134B8` | `temp_v0` → `py` |

### st06/text_80113EA0.c

1 functions; 1 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_801141EC` | `arg1` → `param` |

### st06/text_80103438.c

16 functions; 18 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_80103A8C` | `temp_v1` → `rec28` |
| `func_80103B0C` | `temp_v1` → `rec28` |
| `func_80103B98` | `temp_v1` → `rec28` |
| `func_80103BE4` | `temp_v1` → `rec28` |
| `func_80103C34` | `arg0` → `stg` |
| `func_80103DC8` | `arg0` → `stg` |
| `func_80103DF4` | `arg0` → `stg` |
| `func_80103EA4` | `arg0` → `stg` |
| `func_80103ED0` | `arg0` → `value` |
| `func_80103F3C` | `arg0` → `stg` |
| `func_801045B4` | `temp_a0` → `rec28`, `temp_v1` → `byte_ptr` |
| `func_80104654` | `temp_v1` → `rec28` |
| `func_80104D28` | `arg0` → `stg` |
| `func_80105070` | `arg0` → `stg` |
| `func_801054A8` | `temp_a0` → `rec28`, `temp_v1` → `byte_ptr` |
| `func_80105548` | `temp_v1` → `rec28` |

### st06/text.c

16 functions; 16 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_80100804` | `arg0` → `stg` |
| `func_80100928` | `arg0` → `stg` |
| `func_801009AC` | `arg0` → `stg` |
| `func_80100B38` | `arg0` → `stg` |
| `func_80100BA0` | `arg0` → `stg` |
| `func_80100C44` | `arg0` → `stg` |
| `func_80100CE8` | `arg0` → `stg` |
| `func_80100D78` | `arg0` → `stg` |
| `func_80100D94` | `arg0` → `stg` |
| `func_80100E24` | `arg0` → `stg` |
| `func_80100EB4` | `arg0` → `stg` |
| `func_80100F44` | `arg0` → `stg` |
| `func_80100FD4` | `arg0` → `stg` |
| `func_80101084` | `arg0` → `ctl` |
| `func_801010C4` | `arg0` → `ctl` |
| `func_801010E4` | `arg0` → `base` |

### st06/text_80101DAC.c

3 functions; 5 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_8010205C` | `temp_v0` → `remaining`, `temp_v1` → `phase` |
| `func_80102388` | `arg0` → `entry_idx`, `arg1` → `src_idx` |
| `func_801023D0` | `arg0` → `entry_idx` |

### st06/text_8010246C.c

2 functions; 2 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_80102908` | `arg0` → `stg` |
| `func_80102F5C` | `temp_s0` → `obj` |

### st06/text_8011146C.c

7 functions; 10 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_8011193C` | `arg0` → `stg`, `temp_v0` → `new_fx`, `temp_v0_2` → `f46_new` |
| `func_80111C4C` | `temp_v0` → `new_rec` |
| `func_80112488` | `arg0` → `value` |
| `func_801124BC` | `temp_a1` → `fix_w`, `temp_v0` → `f09_val` |
| `func_801125AC` | `arg1` → `param` |
| `func_8011283C` | `arg1` → `param2` |
| `func_8011320C` | `arg0` → `stg` |

### st06/text_8010C698.c

7 functions; 9 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_8010CAD8` | `arg1` → `param2` |
| `func_8010CD90` | `arg1` → `clear_flag` |
| `func_8010CDB0` | `arg1` → `clear_flags` |
| `func_8010CF08` | `arg1` → `flag` |
| `func_8010CF7C` | `arg1` → `out_ptr` |
| `func_8010D0EC` | `temp_v0` → `new_y`, `temp_v1` → `next_mode` |
| `func_8010D1F8` | `temp_a1` → `fix_w`, `temp_v0` → `f09_val` |

### st06/text_80107B94.c

6 functions; 6 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_80108348` | `arg0` → `stg` |
| `func_8010BB70` | `arg0` → `code` |
| `func_8010BC10` | `arg0` → `code` |
| `func_8010BC20` | `arg0` → `code` |
| `func_8010BC60` | `arg1` → `value` |
| `func_8010C3CC` | `arg0` → `fx_rec` |

### st06/text_8010FF90.c

2 functions; 2 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_801107A0` | `arg0` → `stg` |
| `func_80111264` | `sp20` → `vals` |

### st06/text_80106618.c

4 functions; 7 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_80106780` | `arg0` → `stg` |
| `func_80106A44` | `arg0` → `v0`, `arg1` → `v1`, `arg2` → `v2`, `arg3` → `v3` |
| `func_80107418` | `temp_s0` → `ptr` |
| `func_801077EC` | `arg0` → `stg` |

### st06/text_8010D2E8.c

1 functions; 1 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_8010D680` | `arg1` → `spare` |

### st06/text_8010EE38.c

2 functions; 2 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_8010EF94` | `temp_v0` → `ypos` |
| `func_8010F850` | `temp_v0` → `ypos` |

### st06/text_8010E4C4.c

1 functions; 1 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_8010ECE8` | `arg0` → `rec` |

### st19/text_8010B7F4.c

3 functions; 6 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_8010BE34` | `arg0` → `fx_rec`, `temp_a1` → `saved_f28`, `temp_s0` → `mtx` |
| `func_8010D6D8` | `arg0` → `idx`, `arg1` → `off` |
| `func_8010F22C` | `arg0` → `src` |

### st19/text_801106C4.c

4 functions; 4 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_80111C6C` | `arg0` → `pl` |
| `func_80111DE4` | `arg0` → `value` |
| `func_80111EC0` | `arg0` → `tbl_idx` |
| `func_80111FE4` | `arg0` → `value` |

### st19/text_80107898.c

2 functions; 7 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_80109D78` | `arg0` → `rec`, `temp_a1` → `bits`, `temp_v0` → `res`, `temp_v1` → `count` |
| `func_8010A298` | `arg0` → `rec`, `sp28` → `vec`, `sp30` → `pt` |

### st19/text_80112D00.c

1 functions; 1 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_80112D00` | `arg0` → `hdl` |

### st19/text_8010F628.c

1 functions; 1 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_8010FB3C` | `arg0` → `dial` |

### Deferred proposals (r2)

46 functions; 83 local/parameter identifiers, not applied: in each function the r1 names exposed PLAIN MATCHES formlint findings that only body changes would resolve, so r2 (`f64386a91`) restored the function's `72c9a3a3d` text token for token and the names below stay proposals (`docs/lane-rules.md`: a rename resolves the formlint findings it exposes or stays a proposal). The family name `Stg_player_in_front_box` is also deferred: in st06 (`func_8010BCB0`) its callers `func_8010A8AC` and `func_8010B2B4` had PLAIN findings, and in st19 (`func_801037DC`) the rename exposed extentlint findings; both proposals and their reasons are in `docs/naming.md`.

| Unit | Function | Proposed local/parameter substitutions |
| --- | --- | --- |
| `st06/text_801142A8` | `func_80114648` | `temp_s0` → `row`, `temp_v0` → `f0c_old` |
| `st06/text_801142A8` | `func_80114798` | `temp_v0` → `row` |
| `st06/text_801142A8` | `func_80114B30` | `temp_a1` → `new_count`, `temp_v0` → `mul` |
| `st06/text_801142A8` | `func_80114FA8` | `arg1` → `bit_idx` |
| `st06/text_801142A8` | `func_801151D8` | `temp_v0` → `old_count` |
| `st06/text_801142A8` | `func_80115ABC` | `temp_a1` → `fix_w_val`, `temp_v0` → `f0b_val` |
| `st06/text_801142A8` | `func_80115D04` | `arg1` → `spare`, `temp_a0` → `phase`, `temp_v0` → `result`, `temp_v1_2` → `limit` |
| `st06/text_801142A8` | `func_80116AD4` | `arg0` → `owner_rec`, `arg1` → `tab_ptr` |
| `st06/text_80117290` | `func_80119AF8` | `temp_v0` → `count` |
| `st06/text_80117290` | `func_8011BFB0` | `sp18` → `scl`, `temp_s0` → `d_z`, `temp_s1` → `mtx`, `temp_s2` → `d_x` |
| `st06/text_80117290` | `func_8011C618` | `arg1` → `extra` |
| `st06/text_80117290` | `func_8011E128` | `arg0` → `raw`, `temp_s1` → `mtx` |
| `st06/text_80117290` | `func_8011FB34` | `temp_s1` → `pos_ptr`, `temp_v0` → `retval`, `temp_v0_2` → `new_idx`, `temp_v0_3` → `ang12`, `temp_v1` → `cur_f44`, `temp_v1_2` → `adiff`, `var_v1` → `delta` |
| `st06/text_8011FE3C` | `func_801207D4` | `temp_a0` → `state_val`, `temp_v1` → `state_idx` |
| `st06/text_8011335C` | `func_80113B34` | `temp_v0` → `turn_step` |
| `st06/text_8011335C` | `func_80113C40` | `temp_v0` → `turn_step` |
| `st06/text_80113EA0` | `func_801140FC` | `temp_a1` → `fix_w`, `temp_v0` → `state_val` |
| `st06/text_80103438` | `func_80103904` | `var_a0` → `value` |
| `st06/text_80103438` | `func_80103998` | `temp_v1` → `step` |
| `st06/text_80103438` | `func_80103E20` | `arg0` → `stg`, `temp_a0` → `rec28`, `var_v0` → `value` |
| `st06/text_80103438` | `func_801046DC` | `temp_v1` → `rec24` |
| `st06/text_80103438` | `func_801055D0` | `temp_v1` → `rec24` |
| `st06/text` | `func_801011D8` | `arg0` → `src_ptr` |
| `st06/text_80101DAC` | `func_80102238` | `var_s0` → `n` |
| `st06/text_8011146C` | `func_80111BE0` | `arg0` → `vec` |
| `st06/text_8011146C` | `func_80111DF0` | `temp_a0` → `hit_word`, `temp_a1` → `dmg_val`, `temp_s1` → `sub328` |
| `st06/text_8011146C` | `func_8011227C` | `temp_a0` → `state_val`, `temp_v0` → `turn`, `temp_v1` → `state_idx` |
| `st06/text_8011146C` | `func_8011304C` | `temp_v0` → `yaw_step` |
| `st06/text_8011146C` | `func_80113158` | `temp_v0` → `yaw_delta` |
| `st06/text_8010C698` | `func_8010C698` | `arg1` → `param` |
| `st06/text_8010C698` | `func_8010CC40` | `arg1` → `bits`, `temp_a1` → `shifted`, `temp_s0` → `subtail`, `temp_v0` → `neg_val`, `var_v1` → `turn_val` |
| `st06/text_8010C698` | `func_8010D180` | `temp_v0` → `limit` |
| `st06/text_80107B94` | `func_80108A00` | `temp_v0` → `cnt1`, `temp_v0_2` → `diff`, `temp_v0_3` → `res`, `temp_v0_4` → `cnt3`, `temp_v0_5` → `cnt4`, `temp_v1_2` → `cnt2` |
| `st06/text_80107B94` | `func_8010C20C` | `temp_v0` → `yaw_step` |
| `st06/text_80107B94` | `func_8010C318` | `temp_v0` → `yaw_delta` |
| `st06/text_8010FF90` | `func_80110398` | `var_a1` → `flag` |
| `st06/text_8010FF90` | `func_80110400` | `temp_v0` → `yaw_step` |
| `st06/text_8010FF90` | `func_80110734` | `arg0` → `vec` |
| `st06/text_8010FF90` | `func_80110BA4` | `temp_s1` → `grp_ptr`, `temp_v1` → `prev`, `var_a1` → `cur` |
| `st06/text_8010FF90` | `func_80110E20` | `temp_a0` → `f32c_val`, `temp_s1` → `grp_rec` |
| `st06/text_8010FF90` | `func_801110D8` | `temp_s1` → `grp_sub` |
| `st06/text_80106618` | `func_80107908` | `temp_v0` → `idx` |
| `st06/text_8010D2E8` | `func_8010D2E8` | `arg1` → `spare` |
| `st06/text_8010D2E8` | `func_8010DE88` | `temp_v0` → `delta` |
| `st06/text_8010D2E8` | `func_8010DF94` | `temp_v0` → `delta` |
| `st06/text_8010E4C4` | `func_8010EA84` | `temp_v0` → `dturn` |

## m7-names33 r1

Naming pass on st18 then st1c, lane6 from `a4e6ecd03`, with no master merge. farmhits, lane3, lane4, decomp and swfix
touch neither overlay, so no function was skipped for another lane.

- **Comments:** every function in both files already had a human comment, so step 1 added none.
- **Names:** st1c `func_80102D50` -> `Stg_player_in_front_box`. This is master's family name: identical asm to st05
  `0x8010FD68`, st0c `0x80105620` and st12 `0x80104470`. All its uses are in st1c `text.c`.
- **Locals and parameters:**
  - st1c: `arg0` -> `r` in `func_80101600` and in the prototypes of `func_80101F10` and `func_80102BA8`.
  - st18: `temp` -> `phase` in `func_80101AE4`, and `arg0` -> `r` in the prototypes of `func_80100878` and
    `func_801013D4`.
- **Left for a family lane:** the st18 names proposed in `docs/naming.md`, which have no symbol yet. Their copies reach
  1 to 15 other overlays: `Stg_dispatch_entry`, `Stg_start_animation_{1..8,10..14,17..1A}`,
  `Stg_{trigger,step}_slot{5,6}_vertex_scripts`, `Stg_apply_slot{5,6}_vertex_pair_{10,12}`,
  `Stg_step_scheduled_animation` and `Stg_step_sine_height`. Six st18-only proposals stay proposals because their role
  is described, not certain: `Stg_install_object_tables`, `StgFx_begin_emission_5`, `StgFx_emit_every_5`,
  `Stg_init_vertex_schedule_and_brightness`, `Stg_build_object_matrix` and `Stg_spawn_type_0B`.
- **Lints:** extentlint and formlint results are unchanged from BASE; no rename was reverted.
- **Code identity:** with comments stripped, the tokens of both files match BASE once the rename above is mapped back.
  The only differences are the listed local and parameter swaps. `make check` is byte-identical.

## m7-names38 r1

Naming pass on st1a, lane6 from `47bd4b967`, with no master merge. farmhits, lane3, lane4, decomp and swfix do not
touch st1a, so no function was skipped for another lane.

- **Comments:** every MATCHING and FUNCTIONAL function already had a human comment, so step 1 added none.
- **Names:** none given. No function, global or field role in st1a was certain enough beyond what master already names.
- **Parameters (358 renames in 10 files, largest first):** `text_8010C530.c`, `text_8011C870.c`, `text_80117BCC.c`,
  `text_80107D68.c`, `text_80113460.c`, `text_80127AE4.c`, `text_80124060.c`, `text_80103CB8.c`, `text_8012B97C.c`,
  `text_80123C00.c`.
  - A `StgRec *` first parameter `arg0` -> `rec` (260), a `StgFx *` one -> `fx` (18).
  - Scene handlers: the dispatchers pass the scene record (`+0x4E0`, the `+0x48` group, or `Scene_work`) and a block
    pointer, so `arg1` -> `scene`, `arg2` -> `block`. When the parameter is `void *` and cast into a local, the
    parameter is `scene_h` / `block_h` and the local `scene` / `block`.
  - A few role-certain others: `sub`, `idx`, `init`, `pair`.
- **Left:** `temp_`/`var_`/`sp` locals in many functions (time box). `text.c` and `text_80105278.c` had no
  role-certain parameter names. In the `D_8013323C` handlers `func_80124BE4` .. `func_80125144` the parameter named
  `partner_h` / `partner` holds the `Scene_work` pointer; it was already readable and was left as it is.
- **Lints:** extentlint, formlint (all 264 functions in the range, local names masked), xdeclcheck, tablecheck and
  devicelint results are unchanged from BASE; no rename was reverted.
- **Code identity:** with comments stripped, the tokens of every file match BASE once each function's listed
  parameter swaps are mapped back, with no name capture. `make check` is byte-identical.

## m7-names27 r1

Naming-only pass in st0d, then st04, from `d99b150742b2f8fe18462725b7b17d185cca7d36` (BASE: the farmhits tip after m7-names24 r2; no master merge). The per-function identifier substitutions below, reversed in code tokens, restore every file's comment-stripped token stream at BASE (checked per file with a token-level reverse-mapping compare; a scope check found no new name that is a file-scope or header-level identifier or already used in the same function; `make check` byte-identical at each commit). No symbol names were applied. New comments: `St0d_scene_set_latch` and `St0d_scene_turn` (st0d/text_80104C9C.c), `func_801058CC` (st04/text.c) and `func_8010A284` (st04/text_8010A044.c); other header comments changed only where they named a renamed identifier. The tables list the completed names (59 functions, 96 identifiers); the deferred proposals follow under "Deferred proposals (r1)".

### st0d/text_80104C9C.c

25 functions; 36 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_80104C9C` | `arg1` → `unused` |
| `func_80104F40` | `arg1` → `sub`, `sp10` → `scale`, `temp_s1` → `mtx` |
| `func_80105058` | `arg1` → `sub` |
| `func_80107BF4` | `arg0` → `kind` |
| `func_80107C94` | `arg0` → `kind` |
| `func_80107CA4` | `arg0` → `kind` |
| `func_80107CE4` | `arg1` → `mode` |
| `func_80107EF8` | `arg1` → `sub` |
| `func_80108758` | `arg1` → `value` |
| `func_80108764` | `arg0` → `rec` |
| `func_801087A0` | `arg1` → `sub` |
| `func_801088C8` | `arg1` → `sub` |
| `func_80108A8C` | `arg1` → `sub` |
| `func_80108D10` | `arg1` → `row`, `arg2` → `col` |
| `func_80108DBC` | `arg1` → `spark` |
| `func_80109114` | `arg1` → `spark` |
| `func_80109204` | `arg1` → `spark` |
| `func_80109498` | `arg0` → `spark`, `arg1` → `color`, `temp_v0` → `packet`, `temp_s0` → `uv`, `temp_a0` → `uv_right`, `temp_a1` → `spark_fe` |
| `func_8010964C` | `arg1` → `out` |
| `func_80109834` | `temp_a1` → `fac` |
| `func_8010A9CC` | `temp_v0` → `flag` |
| `func_8010AA54` | `var_s0` → `i`, `temp_v0` → `child` |
| `func_8010AF94` | `temp_a0` → `other` |
| `func_8010B6E8` | `arg1` → `angle`, `arg2` → `steps` |
| `func_8010BB48` | `arg1` → `angle`, `arg2` → `steps` |

### st0d/text.c

30 functions; 56 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_80100BA4` | `arg0` → `mode` |
| `func_80100D54` | `arg0` → `value_356e`, `arg1` → `value_356f` |
| `func_80101034` | `temp_s1` → `phase_ptr`, `temp_v1` → `state` |
| `func_8010146C` | `temp_v1` → `flags` |
| `func_801014A8` | `temp_v1_2` → `flags2C`, `temp_v1` → `flags28` |
| `func_801014F0` | `temp_v1` → `flags` |
| `func_80101548` | `arg0` → `mode`, `arg1` → `req_b17` |
| `func_80101E04` | `arg0` → `value_356f` |
| `func_80102168` | `arg0` → `rec`, `arg1` → `scene`, `arg2` → `init` |
| `func_80102210` | `arg1` → `scene`, `arg2` → `init` |
| `func_80102628` | `arg1` → `scene`, `arg2` → `init` |
| `func_8010283C` | `arg0` → `unused`, `arg1` → `init`, `arg2` → `index` |
| `func_80102864` | `arg0` → `unused`, `arg1` → `init`, `arg2` → `index` |
| `func_801029D4` | `temp_a1` → `animation`, `temp_s0` → `init` |
| `func_80102AD4` | `arg1` → `unused`, `arg2` → `init` |
| `func_80102C00` | `arg1` → `scene`, `arg2` → `init` |
| `func_80102F88` | `arg1` → `scene`, `arg2` → `init` |
| `func_80103474` | `arg1` → `scene`, `arg2` → `init` |
| `func_80103690` | `arg0` → `unused`, `arg1` → `init`, `arg2` → `index` |
| `func_801036B8` | `arg0` → `unused`, `arg1` → `init`, `arg2` → `index` |
| `func_8010390C` | `arg1` → `scene`, `arg2` → `init` |
| `func_80103C90` | `arg0` → `unused`, `arg1` → `init`, `arg2` → `index` |
| `func_80103CB8` | `arg1` → `sub` |
| `func_80103DB0` | `arg1` → `sub`, `sp10` → `scale`, `temp_s1` → `mtx` |
| `func_80103EDC` | `arg1` → `sub` |
| `func_801042D0` | `arg1` → `sub` |
| `func_80104444` | `arg1` → `sub` |
| `func_80104800` | `arg1` → `aim` |
| `func_8010494C` | `arg1` → `sub_words` |
| `func_80104BE0` | `arg1` → `halves` |

### st04/text.c

2 functions; 2 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_80101C1C` | `arg0` → `rec` |
| `func_801058CC` | `d` → `angle` |

### st04/text_801061D8.c

2 functions; 2 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_801085EC` | `arg0` → `obj` |
| `func_801088BC` | `arg0` → `obj` |

### Deferred proposals (r1)

Each of these renames changed an extentlint result against BASE, so the function keeps its BASE names.

| File | Function | Proposal | Reason |
| --- | --- | --- | --- |
| `st0d/text_80104C9C` | `func_8010A670` | `temp_v0` → `child` | extentlint (reverted in `b293bec7f`) |
| `st0d/text_80104C9C` | `func_8010AB1C` | `arg0` → `rec` | extentlint (reverted in `b293bec7f`) |
| `st0d/text` | `func_80101BE8` | `arg0` → `rec` | extentlint: the access reaches PL_WORK `f00` |
| `st0d/text` | `func_80101C64` | `arg0` → `rec` | extentlint: the access reaches PL_WORK `f00` |
| `st0d/text` | `func_80101D3C` | `arg0` → `rec` | extentlint: the access reaches PL_WORK `f00` |
| `st0d/text` | `func_80104184` | locals | extentlint: untagged byte offsets |

Skipped, with PLAIN or NEEDED formlint findings at BASE: st0d `func_80100DF0`, `func_8010288C`, `func_801036E0`; st04/text.c `func_8010276C`, `func_80102B38`, `func_801040C8`, `func_8010446C`, `func_80104CB8`; st04/text_801061D8.c `func_80106E84`. Also skipped: st0d `func_8010A010` (reads its parameter through a file-local `ORB` macro).

## m7-names35 r1

Naming-only pass over st05 and st09 from `e85d5d3a4`, with no master merge. No other lane changes st05 or st09. Every
MATCHING and FUNCTIONAL function already has a comment, so no comment was added. No symbol was renamed, and no
local or parameter rename landed: each candidate below changes the function's extentlint result against BASE. The tool
reports the function's existing byte-offset and past-field forms as soon as the function changes, even for a single
renamed name.

### Deferred proposals (r1)

Each of these renames changed an extentlint result against BASE, so the function keeps its BASE names.

| File | Function | Proposal | Reason |
| --- | --- | --- | --- |
| `st05` | `func_801200DC` | `arg0` → `block`, `arg1` → `slot` | extentlint: existing forms reported |
| `st05` | `func_80124E88` | `arg0` → `rec`, `temp_v0` → `fix_x`, `temp_v1` → `fix_z`, `temp_v0_2` → `height`, `temp_v0_3` → `fix_y` | extentlint: existing forms reported |
| `st05` | `func_801260D0` | `arg0` → `rec`, `c` → `target` | extentlint: existing forms reported |
| `st05` | `func_8012649C` | `arg0` → `rec`, `temp_s1` → `pl` | extentlint: existing forms reported |
| `st05` | `func_8012A920` | `arg0` → `rec` | extentlint: existing forms reported |
| `st05` | `func_8010A814` | `arg0` → `rec` | extentlint: existing forms reported |
| `st05` | `func_8010C1A8` | `arg0` → `rec` | extentlint: existing forms reported |
| `st05` | `func_80110970` | `arg0` → `rec` | extentlint: existing forms reported |
| `st05` | `func_8011161C` | `arg0` → `rec`, `arg1` → `out` | extentlint: existing forms reported |
| `st05` | `func_8012C9EC` | `arg0` → `rec` | extentlint: the `f48` read reaches past its field |
| `st09` | `func_80107CDC` | `arg0` → `rec` | extentlint: the `f35C` read reaches past its field |
| `st09` | `func_8010ABFC` | `temp_v0` → `child` | extentlint: untagged `child[0]`, `[2]`, `[3]` |
| `st09` | `func_801035F4` | `arg0` → `rec` | extentlint: 21 untagged byte offsets such as `(u8 *)rec + 0x6E` |

Skipped, with PLAIN or NEEDED formlint findings at BASE: st05 `func_8010BD0C`, `func_8011178C`, `func_801143D8`,
`func_801144D4`, `func_80116B70`, `func_80117490`, `func_801017C4`, `func_8010DA10`, `func_8010DDDC`, `func_8010F710`,
`func_80124E88`, `func_801260D0`. Left as they are: the `sp10` arrays of st09 `func_80112C84`, `func_80112E7C`,
`func_801130F0`, `func_801131FC` and `func_80113490` are commented frame-slot arrays, not placeholders.

Families: st05 `func_80118D74` keeps the proposed `Math_distance_3s16`, because `tools/rename.py` refuses a name that
already names main's 0x80047BF8 in the unit's symbols. The tint family (st09 `func_8010BFE4`, proposed
`Stg_state_tint_step`) is left because the decomp lane changes the st0e and st14 copies.

## m7-names37 r1

Naming pass on st00 and st03, lane4 from `bd114e032`, with one master merge (`29a938a9f`, which changed neither
overlay). No other lane touches st00 or st03, so no function was skipped for another lane.

- **Comments:** one function lacked a human comment: st00 `func_80112D14` (text_80111718.c) now has one. Every other
  function in both overlays already had one. Comments that named a renamed parameter (`arg0`, `arg1`) now use the
  new name.
- **Names:** none applied; no symbol name was certain beyond those already given.
- **Locals and parameters:**
  - Bodies: `arg0` -> `rec` (the stage record) throughout st00 text_801010C4/80102C9C/801053B8/8010A9C8/80111718 and
    st03 text_801048E0/8010A5D0/8010BB0C/8010CD68/80111524; st00 `arg1` -> `ent` (the trigger entry) in
    text_80111718.c; st00 text_8010A9C8 `sp28` -> `pos`, `sp10` -> `pad`; st03 `temp_a1` -> `anim` (text_8010A5D0,
    text_8010BB0C, text_8010CD68), and in text_8010BB0C `arg1` -> `hit` / `turn_flags` / `advance`,
    `temp_v0` -> `new_y`, `temp_v1` -> `next_step`.
  - Prototypes: parameter names of 1067 prototypes (st00 360, st03 707) now follow their definitions' names.
- **Left for a family lane:** nothing new; no proposal was recorded.
- **Lints:** extentlint and formlint results are unchanged from BASE; no rename was reverted. `/* PS1-layout */` tags
  were added only on the lines extentlint asked for after `arg0` became `rec`.
- **Code identity:** with comments and `#` lines stripped, the tokens of all 16 touched files match BASE once the
  identifier swaps above are mapped back (no other difference). `make check` is byte-identical at every commit.

## m7-names47 r1

Naming pass on st17, then st0b, lane4 from `bcb0c1569`, no master merge. Skipped per the brief: st0b
text_80116A88.c; st17 text_80101E74.c, text_80105A0C.c, text_8010702C.c, text_80109334.c, `func_80102A44` and
`func_801069BC`; functions that already had a human comment kept it.

- **Comments:** two functions lacked a human comment: st17 `func_80100828` (text.c) and `func_80110938`
  (text_8010C36C.c) now have one. st0b `func_80118D40`'s comment now names its renamed parameter.
- **Names:** none applied; no symbol name was certain beyond those already given.
- **Locals and parameters:**
  - st17: `arg0` -> `hdr` / `rec`, `arg1` -> `blk`, `temp_a1` -> `cur` (text.c); `arg0` -> `rec` (text_80101130.c,
    text_80102D3C.c, `func_80117264` in text_8011552C.c); `arg0` -> `parent`, `arg1` -> `unused` (text_801039E0.c);
    `arg0` -> `rec`, `arg1` -> `work`, `h` -> `work_raw` (text_8010C36C.c).
  - st0b: `arg0` -> `rec` throughout text_8010A110.c and text_80101270.c; in text_8010A110.c `arg1` -> `row` /
    `value` / `blk` / `work` / `grp`, `arg2` -> `slot`, `temp_a2` -> `slot_off`, `temp_s0` -> `row_idx`,
    `temp_s2` -> `entry`, `temp_v1` -> `row_base`; in text_80101270.c `temp_s1` -> `sub`, `arg1` -> `blk` / `sub` /
    `sel`, `arg2` -> `idx`; text.c `var_a0` -> `code` (`func_80100A64`), `arg0` -> `rec` (`func_80100AF8`,
    `func_80100FDC`); text_80118D40.c `arg0` -> `hdl`.
- **Left for a family lane:** nothing new; no proposal was recorded.
- **Left:** st0b `func_80113848` and `func_80114360` keep `arg0` (read once, cast to an `StgFx *` local).
- **Lints:** extentlint and formlint results are unchanged from BASE; no rename was reverted. `/* PS1-layout */` tags
  were added only on the six text_8010A110.c lines extentlint asked for after `arg0` became `rec`.
- **Code identity:** with comments and `#` lines stripped, the tokens of all 10 touched files match BASE once the
  identifier swaps above are mapped back (no other difference). `make check` is byte-identical at every commit.
- **Commit note:** `442b4f478` carries the subject "tmp-wip" by mistake; it holds the text_8010A110.c renames, and
  `33dd921fb` (its tags) says so. It was left as is (no amend or rebase).

## m7-names50 r1

Naming pass on st08, then st06, lane4 from `2252f10b3`, no master merge. Skipped per the brief: all of st06
text_80117290.c (farmhits) and the never-touch list; functions that already had a human comment kept it.

- **Comments:** 19 functions lacked a human comment and now have one. st08: `func_80107050` (text_80102498.c),
  `func_8010974C`, `func_8010AD94` (text_801077AC.c), `func_8010B9D0`, `func_8010D4B0`, `func_8010D908`,
  `func_8010E340`, `func_8010F3DC`, `func_8010F900` (text_8010B248.c), `func_80111420` (text_801105AC.c). st06:
  `func_8010C5C4` (text_80107B94.c), `func_8010CDD8` (text_8010C698.c), `func_8010D8A4` (text_8010D2E8.c),
  `func_80112A60` (text_8011146C.c), `func_8011594C` (text_801142A8.c), `func_801205C4`, `func_801211A0`,
  `func_80121378`, `func_801214A4` (text_8011FE3C.c).
- **Names:** none applied; no symbol name was certain beyond those already given.
- **Locals and parameters:**
  - st08: text_801077AC.c `arg1` -> `active` / `flags` / `unused`, `sp10` -> `outbuf`, `sp20` -> `spec`, `temp_a0` ->
    `sub`, `temp_a1` / `temp_v1` -> `move`, `temp_s1` -> `cur_pos` / `mat`, `temp_v0` -> `cur00` / `dist` / `h` /
    `sval`, `temp_v0_2` -> `wp`, `temp_v0_3` -> `new_bearing`, `temp_v1` -> `cur0c`, `temp_v1_2` -> `limit` / `turn`,
    `var_v1` -> `delta` / `val`; text_8010B248.c `arg0` -> `obj`, `arg0`..`arg2` -> `x` / `y` / `z`, `temp_s0` ->
    `mat`, `temp_v0` -> `child`, `var_s0` -> `k`; text_80102498.c `arg1` -> `flags` / `mode` / `unused`, `sp10` ->
    `probe`, `temp_a1` -> `bits` / `param`, `temp_s0` -> `sub`, `temp_v0` -> `cur` / `floor_y` / `prev`, `var_v1` ->
    `yaw_rate`; text.c `temp_v1` -> `state` (`func_80102328`); text_801105AC.c `arg0` -> `rec`, `temp_v0` -> `node`.
  - st06: a `func_80031D5C` turn result `temp_v0` -> `delta` (text_8010D2E8.c, text_8010E4C4.c, text_8010FF90.c,
    text_8011146C.c, text_8011335C.c, text_80107B94.c); a `+0x328` sub-record pointer `temp_s1` -> `grp`
    (text_8010FF90.c, text_8011146C.c); text_801142A8.c `arg1` -> `slot` / `spare`, `temp_a0` -> `phase`, `temp_a1` ->
    `fw` / `step`, `temp_s0` / `temp_v0` -> `row`, `temp_v0` -> `count` / `dist` / `prev` / `started`, `temp_v1_2` ->
    `lim`; text_8010FF90.c `arg0` -> `vec`, `sp10` -> `aim`, `temp_a0` -> `flags`, `temp_v1` -> `prev`, `var_a1` ->
    `cur` / `done`; text_8011146C.c `arg0` -> `vec`, `temp_a0` -> `cur` / `hit`, `temp_a1` -> `dmg`, `temp_v1` ->
    `st`, `temp_v0` -> `t`; text_80103438.c `arg0` -> `stg`, `temp_a0` / `temp_v1` -> `obj`, `temp_v1` -> `step`,
    `var_a0` -> `code`, `var_v0` -> `mode`; text_8010C698.c `sp10` -> `lim_io`, `temp_a1` -> `bits`, `temp_s0` ->
    `tail`, `temp_v0` -> `lim` / `sv`, `var_v1` -> `ang`; text_80107B94.c `temp_v0`, `temp_v1_2`, `temp_v0_4`,
    `temp_v0_5` -> `cnt1`..`cnt4`, `temp_v0_2` -> `rise`, `temp_v0_3` -> `hit`; text_8011FE3C.c `sp10` -> `rot`,
    `temp_a0` -> `st`, `temp_v1` -> `sw`; text_80113EA0.c `temp_a1` -> `fix_w`, `temp_v0` -> `st`; text_80106618.c
    `temp_v0` -> `sel`; text_80101DAC.c `var_s0` -> `i`.
- **Left for a family lane:** nothing new; no proposal was recorded.
- **Left:** st08 `func_8010CED8`, `func_8010D06C`, `func_8010D260`, `func_8010E064` keep `arg0` (the FADE/ORB macros
  name it); `func_8010E114` keeps `sp28` (renaming it raised an extentlint f48 finding, reverted in `2db76bcdd`);
  `func_80107364` and `func_801076BC` keep their placeholders (extentlint findings); `func_80101478` keeps its
  arguments (no-prototype declaration finding); `func_80100724`, `func_8010159C` and `func_801100C0` (`arg3`) and the
  `temp_v1` of `func_80111A2C` / `func_80111D60` keep theirs (role not certain). st06 `func_80111264` keeps the
  `sp10` frame pad; `arg1` of `func_8010C698`, `func_8010CC40`, `func_8010D2E8` is unread or unknown;
  `func_80116AD4` (`arg0`/`arg1`) and `func_801011D8` (`arg0`) were left (their byte-offset casts make a rename an
  extentlint risk). Forward prototypes keep their argument names.
- **Lints:** extentlint and formlint results are unchanged from BASE; the renames that raised a finding were reverted
  as listed above. `/* PS1-layout */` tags were added only on lines extentlint asked for after a rename.
- **Code identity:** with comments and `#` lines stripped (cpp-12), the tokens of all 18 touched files match BASE once
  the identifier swaps above are mapped back (no other difference). `make check` is byte-identical at every commit.

## m7-names40 r1

lane6 from `9230124f0` (names38 r1 tip). By the orchestrator's amendment, master was merged first, then the pass on
st08 and st06 was judged again on the merged tree.

- **Merge (`9cdf453e4`):** master's names20 and names38 r1 had both renamed the same 10 st1a files. In every
  conflicted hunk master's side was taken. names38's renames were re-applied only where the merged tree still had a
  machine name (`argN`/`var_`/`temp_`/`spXX`): 95 renames. Where both sides named the same thing differently,
  master's name was kept (226 places, plus 32 where both chose the same name). Five names38 renames were dropped
  because master's name is not a machine name: `s1`/`r1` in `text_8010C530.c`, `p1`/`p2` in `text_80117BCC.c`,
  and `h` in `text_80127AE4.c`. In `docs/claims.md` and `docs/naming-log.md` the rows of both sides were kept.
- **st08:** master's names25 r1 already covers the overlay. Every MATCHING and FUNCTIONAL function has a comment.
  Each remaining machine name is in one of these places:
  - a function in the names25 "Deferred proposals (r2)" table (a BASE formlint or devicelint finding);
  - a FADE/ORB macro parameter (`func_8010CED8`, `func_8010D06C`, `func_8010D260`, `func_8010E064`);
  - a parameter that holds a global with no name yet (`func_80100724`, `func_80101478`, `func_8010159C`,
    `func_801100C0`).

  So nothing was renamed or commented.
- **st06:** master's names24 r1 already covers the overlay. Every function has a comment. (`func_80107F24` looked
  uncommented in a survey, but its comment sits above its `#define PL`.) The remaining machine names are the
  names24 "Deferred proposals (r2)" functions and the `sp10[N]` frame-slot pads, which keep their names by
  convention. Nothing was renamed or commented.
- **Names:** none given.
- **Lints:** compared with master, the merge leaves formlint unchanged once parameter names are masked (81
  functions). extentlint, devicelint, xdeclcheck and tablecheck are clean, and `make check` is byte-identical.

## m7-names44 r1

lane6 from `e9f5777698abc502cbcabe120f9e97d687577496` (names40 r1 tip; no master merge). Naming pass on st05, then
st04. No other lane's branch changes `src/ovl/st05` or `src/ovl/st04`. Every change is a comment or a renamed local or
parameter. The comment-stripped code, with the renames reversed, is identical to BASE (checked per function with
`gcc -fpreprocessed -dD -E -P` and a diff), and `make check` is byte-identical after each commit.

### st05

3 functions commented; 7 locals or parameters renamed.

| Function | Comment | Local/parameter substitutions |
| --- | --- | --- |
| `func_801032A0` (`text.c`) | added | `a` → `frame`; prototype `arg0` → `record` (the definition's name) |
| `func_80115E98` (`text_80113E6C.c`) | added | `s2` → `sub`, `e` → `exit_id`, `m` → `mod` (as sibling `func_801160F8`) |
| `func_8010CA98` (`text_8010C8A0.c`) | added | `t` → `tail`, `r` → `result` |

`func_8010CA98` has two formlint findings at BASE (a PLAIN MATCH for the `(u16)` casts on the `fx->f1C`/`f1E`/`f20`
stores, and a NOT TESTED `f180` reread). They are unchanged by the renames and left alone, since the task allows no
code change.

### st04

Every MATCHING and FUNCTIONAL function already has a comment. The remaining machine names are in the functions that
names27 r1 skipped for BASE formlint findings (`func_8010276C`, `func_80102B38`, `func_801040C8`, `func_8010446C`,
`func_80104CB8`, `func_80106E84`), so nothing was renamed or commented.

### Names

None given. st04 `func_80104AC4`, a copy of the master family `Stg_player_in_front_box`, stays a proposal
(`docs/naming.md`). Its callers `func_801036C0` and `func_801040C8` have PLAIN formlint findings at BASE. st05
`func_80118D74` keeps the proposed `Math_distance_3s16`: `tools/rename.py` refuses it, because main's 0x80047BF8 already has the name.

### Skipped

The functions names35 r1 lists for st05 (BASE formlint findings and the deferred extentlint proposals), the names27
r1 skips in st04 above, and the tint family (decomp lane).

## m7-retry16e r2

lane6 from `dc920b1910c04792061a62baa8c94a43e2675085` (retry16e r1 tip; no master merge). These are the deferred naming
passes of m7-retry16e. Every change is a comment or a renamed local or parameter. The comment-stripped code, with the
renames reversed, is identical to BASE (checked per file with `gcc -fpreprocessed -dD -E -P` and a diff), and `make check`
is byte-identical.

### st05

| Function | Comment | Local/parameter substitutions |
| --- | --- | --- |
| `func_8011F660` (`text_8011A194.c`) | kept | parameter `h` → `hdr` (the object header, cast to `obj`) |

### main

| Function | Comment | Local/parameter substitutions |
| --- | --- | --- |
| `func_8001F070` (`game_8001DDE4.c`) | kept | `n` → `frame` (the bumped frame counter `D_800C4C58`, compared with the record's +2) |
| `func_8001F158` (`game_8001DDE4.c`) | added | none (`cur` is already the current record) |
| `func_8002CA10` (`game_8002C794.c`) | rewritten (short, behaviour) | `n` → `slot` (the queue index `D_800987D8`), `h` → `height` (the probe result) |

### Names

None given. `func_8001F070` and `func_8001F158` are a scene-script record player (a step and its record advance), but the
script format, its starter `func_8001F20C` and the counters `D_800C4C58`..`D_800C4C64` are not identified well enough for an
honest name, and the two have 531 references. `func_8002CA10` and `func_8011F660` keep their names for the reasons in
`docs/naming.md`.

## m7-names51 r1

lane6 from `41a03dcfa` (no master merge). A naming pass on st1a, then st0e: readable locals and parameters for functions
that already had a human comment (no function in scope lacked one), with comment wording updated to the new names where it
named the old ones. Every change is a comment or a renamed local or parameter; the comment-stripped token streams of BASE and
the tip differ only by these identifier swaps (checked per file), and `make check` is byte-identical. Skipped:
`st1a/text_80107D68.c`, `st1a/text_8010C530.c`, `st0e/text_8010148C.c` (decomp lane) and `func_8010E2D4` (248 B frame family).

### st1a

| Function | Comment | Local/parameter substitutions |
| --- | --- | --- |
| `func_801144C8` (`text_80113460.c`) | kept | `arg0` → `obj`; `arg1` → `sc` |
| `func_80114B70` (`text_80113460.c`) | kept | `arg1` → `cur` |
| `func_80115828` (`text_80113460.c`) | kept | `arg0` → `obj`; `arg1` → `sc` |
| `func_801165FC` (`text_80113460.c`) | kept | `arg1` → `sc` |
| `func_80116780` (`text_80113460.c`) | kept | `temp_v0` → `f6E_init` |
| `func_801170E0` (`text_80113460.c`) | kept | `var_a0` → `is_match`; `temp_v0` → `kind` |
| `func_801176FC` (`text_80113460.c`) | kept | `arg1` → `anim_id` |
| `func_80117910` (`text_80113460.c`) | kept | `arg1` → `index` |
| `func_80117930` (`text_80113460.c`) | kept | `arg0` → `record`; `arg1` → `index` |
| `func_80117D98` (`text_80117BCC.c`) | kept | `arg1` → `other` |
| `func_8011BD08` (`text_80117BCC.c`) | kept | `arg1` → `index` |
| `func_8011CAB4` (`text_8011C870.c`) | kept | `temp_v0` → `obj`; `temp_v1` → `st` |
| `func_8011F208` (`text_8011C870.c`) | kept | `temp_v0` → `obj` |
| `func_8011FABC` (`text_8011C870.c`) | kept | `temp_a0` → `y`; `temp_a1` → `z`; `temp_v1` → `x` |
| `func_801220D0` (`text_8011C870.c`) | kept | `temp_a0` → `z`; `temp_v0` → `x`; `temp_v1` → `y` |
| `func_801272A4` (`text_80124060.c`) | kept | `arg0` → `rec`; `var_v0` → `f00_val`; `temp_v1` → `src` |
| `func_80127EA4` (`text_80127AE4.c`) | kept | `arg0` → `rec`; `temp_v0` → `f0E_val`; `var_v0` → `f00_val` |
| `func_8012806C` (`text_80127AE4.c`) | kept | `temp_v0` → `new_rec`; `temp_v1` → `z` |
| `func_801280DC` (`text_80127AE4.c`) | kept | `temp_v0` → `new_rec`; `temp_v1` → `z` |
| `func_801281F8` (`text_80127AE4.c`) | kept | `arg0` → `rec`; `sp10` → `scale` |
| `func_801283CC` (`text_80127AE4.c`) | kept | `temp_v1` → `timer` |
| `func_80129648` (`text_80127AE4.c`) | kept | `temp_v0` → `left` |
| `func_80129670` (`text_80127AE4.c`) | kept | `arg0` → `fx`; `temp_v0` → `step` |
| `func_8012A730` (`text_80127AE4.c`) | kept | `arg0` → `fx` |
| `func_8012A984` (`text_80127AE4.c`) | kept | `arg0` → `fx` |
| `func_8012B284` (`text_80127AE4.c`) | kept | `arg0` → `rec`; `temp_v1` → `kind` |
| `func_8012B440` (`text_80127AE4.c`) | kept | `arg0` → `pos_x`; `arg1` → `pos_y`; `arg2` → `f0C_init`; `arg3` → `vertical_step`; `arg4` → `f2C_init`; `arg5` → `f30_init` |
| `Stg_anim_palette_step` (`text_80127AE4.c`) | kept | `sp10` → `unused_frame` |
| `func_8012C228` (`text_8012B97C.c`) | kept | `var_s1` → `result`; `temp_v1` → `cur_state` |

### st0e

| Function | Comment | Local/parameter substitutions |
| --- | --- | --- |
| `func_80100870` (`text.c`) | kept | `temp_v1` → `step` |
| `func_80100AB8` (`text.c`) | kept | `arg0` → `unused` (master's name kept on the master merge; this pass had `rec`) |
| `func_80100B38` (`text.c`) | kept (stale `arg0` → `h`) | none (the parameter was already `h`) |
| `func_80100D88` (`text.c`) | kept | `temp_s1` → `sub` (master's name kept on the master merge; this pass had `tab`) |
| `func_80100E00` (`text.c`) | kept (names updated) | `temp_s1` → `tab` |
| `func_80101090` (`text.c`) | kept (names updated) | `arg0` → `owner` (master's name kept on the master merge; this pass had `rec_addr`); `arg1` → `tab`; `arg2` → `idx` (master's name kept on the master merge; this pass had `index`) |
| `func_801010D8` (`text.c`) | kept (names updated) | `arg0` → `obj` (master's name kept on the master merge; this pass had `rec`); `arg1` → `blk` (master's name kept on the master merge; this pass had `pair`) |
| `func_80101224` (`text.c`) | kept (names updated) | `arg0` → `rec`; `temp_v0` → `w1C` (master's name kept on the master merge; this pass had `f1C_val`); `temp_v1` → `w20` (master's name kept on the master merge; this pass had `f20_val`); `temp_a0` → `w24` (master's name kept on the master merge; this pass had `f24_val`); `temp_a1` → `w28` (master's name kept on the master merge; this pass had `f28_val`) |
| `func_801012F0` (`text.c`) | kept | `sp18` → `tmp` |
| `func_80109C8C` (`text_80109094.c`) | kept | `temp_s0` → `mtx` (master's name kept on the master merge; this pass had `m`) |
| `func_80109D74` (`text_80109094.c`) | kept | `arg0` → `fx` |
| `func_8010B1A0` (`text_80109094.c`) | kept | `arg0` → `unused` (master's name kept on the master merge; this pass had `fx`) |
| `func_8010B1A8` (`text_80109094.c`) | kept | `arg0` → `rec` |
| `func_8010B468` (`text_80109094.c`) | kept | `temp_v0` → `val` (master's name kept on the master merge; this pass had `f34_val`) |
| `func_8010B49C` (`text_80109094.c`) | kept | `arg0` → `unused` (master's name kept on the master merge; this pass had `rec`) |
| `func_8010B4C4` (`text_80109094.c`) | kept | `arg0` → `unused` (master's name kept on the master merge; this pass had `fx`) |
| `func_8010B554` (`text_80109094.c`) | kept | `arg0` → `obj` |
| `func_8010B6C8` (`text_80109094.c`) | kept | `arg0` → `unused` (master's name kept on the master merge; this pass had `rec`) |
| `func_8010BC64` (`text_80109094.c`) | kept | `arg0` → `fx` |
| `func_8010BE04` (`text_80109094.c`) | kept | `arg0` → `p` (master's name kept on the master merge; this pass had `obj`) |
| `func_8010BF78` (`text_80109094.c`) | kept | `arg0` → `rec` |
| `func_8010C1C0` (`text_80109094.c`) | kept | `sp10` → `rot` |
| `func_8010C6B4` (`text_80109094.c`) | kept (names updated) | `var_s1` → `n` (master's name kept on the master merge; this pass had `set_count`); `var_s6` → `table` (master's name kept on the master merge; this pass had `table_val`); `var_a0` → `first` (master's name kept on the master merge; this pass had `gate_flag`); `var_s2` → `set1` (master's name kept on the master merge; this pass had `set_flag1`); `var_s3` → `set2` (master's name kept on the master merge; this pass had `set_flag2`); `temp_s4` → `flagno` (master's name kept on the master merge; this pass had `flag_nums`); `var_s5` → `set3` (master's name kept on the master merge; this pass had `set_flag3`); `var_a0_2` → `last` (master's name kept on the master merge; this pass had `last_flag`) |
| `func_8010CC24` (`text_80109094.c`) | kept | `arg1` → `table` |
| `func_8010D7EC` (`text_80109094.c`) | kept (names updated) | `arg0` → `rec`; `temp_v1` → `zw` (master's name kept on the master merge; this pass had `z_word`); `temp_v0` → `out` |
| `func_8010D8E4` (`text_80109094.c`) | kept | `temp_v0` → `sum_2a` |
| `func_8010E880` (`text_80109094.c`) | kept | `arg0` → `p` (master's name kept on the master merge; this pass had `bytes`) |
| `func_8010EA14` (`text_80109094.c`) | kept | `temp_s1` → `st` (master's name kept on the master merge; this pass had `cur_state`) |
| `func_8010EB78` (`text_80109094.c`) | kept | `temp_s1` → `st` (master's name kept on the master merge; this pass had `cur_state`) |
| `func_8010ECB0` (`text_80109094.c`) | kept (names updated) | `arg0` → `obj`; `arg1` → `ent` (master's name kept on the master merge; this pass had `entry`) |

Master merge (m7-lane6merge1 r1): master named most of these st0e locals in its own naming pass at the same time. Where both
sides named the same local, master's name was kept and the row above says so; this pass's names survive only for `tab`
(`func_80100E00`) and `sum_2a` (`func_8010D8E4`), and its updated comments for `func_80100B38`, `func_80100E00` and `func_8010D7EC`.

### Names

None given: no function, global or field in these files had a role certain enough for an honest name in this pass.

## m7-names28 r1

Naming-only pass in st17 and st0e from `52bbb7f988e9572298dbf6e34b5b4dd52d7e60c7`. Eighteen functions that had no comment got a short one: in st0e, `text.c` `func_80100AB8`; `text_8010148C.c` `func_80107C40`, `func_80107C48`, `func_80107C50`, `func_801080A4`, `func_80108574`, `func_8010859C`, `func_801085A4`, `func_801085AC`; `text_80109094.c` `func_8010B1A0`, `func_8010B49C`, `func_8010B4C4`, `func_8010B6C8`; in st17, `text.c` `func_80100828`; `text_80109334.c` `func_8010A6D0`, `func_8010BA40`, `func_8010BC84`; `text_8010C36C.c` `func_80110938`. The other changes are local and parameter renames: reversing the substitutions in the per-file tables below in code tokens (outside member access) and removing the comments gives code identical to the base, token for token. No function, global or field was renamed, so no consumer outside st17/st0e was touched and no family reaches another lane's overlay. Left with their m2c names because they have formlint findings at BASE: st0e `func_80100E00`, `func_80102064`, `func_8010254C`, `func_8010D8E4` and st17 `func_8010FEC4`. Not touched: `func_8010E2D4` (never-touch list) and the two devicelint D15 functions `func_80101F4C` and `func_80105228` (st0e). `func_8010DC00` was skipped (its only hit, `speed`, is already a readable name).

### st0e/text.c

7 functions; 14 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_80100870` | `temp_v1` → `step` |
| `func_80100AB8` | `arg0` → `unused` |
| `func_80100D88` | `temp_s1` → `sub` |
| `func_80101090` | `arg0` → `owner`, `arg1` → `tab`, `arg2` → `idx` |
| `func_801010D8` | `arg0` → `obj`, `arg1` → `blk` |
| `func_80101224` | `arg0` → `rec`, `temp_v0` → `w1C`, `temp_v1` → `w20`, `temp_a0` → `w24`, `temp_a1` → `w28` |
| `func_801012F0` | `sp18` → `tmp` |

### st0e/text_8010148C.c

18 functions; 58 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_801018C4` | `arg1` → `unused`, `temp_s1` → `blk`, `var_v0` → `bits` |
| `func_80101D6C` | `sp10` → `out`, `sp20` → `req` |
| `func_80101E04` | `temp_a2` → `amount`, `temp_v1` → `word` |
| `func_80101E6C` | `arg0` → `dst`, `arg1` → `angle`, `arg2` → `pz`, `arg3` → `py`, `arg4` → `px`, `var_s2` → `vz`, `var_s1` → `vx`, `var_a0` → `rot` |
| `func_80102104` | `arg1` → `unused1`, `arg2` → `unused2` |
| `func_801021D4` | `arg0` → `rec`, `arg1` → `unused1`, `arg2` → `unused2`, `temp_v0_3` → `ground`, `temp_v0` → `fx`, `temp_v0_2` → `obj`, `temp_s0` → `at` |
| `func_80102518` | `arg1` → `unused1`, `arg2` → `unused2` |
| `func_801042EC` | `temp_s1` → `h`, `temp_v0` → `b66`, `temp_v0_2` → `dec` |
| `func_801050A0` | `temp_v0` → `hp`, `temp_v0_2` → `d`, `temp_v1` → `word` |
| `func_80105580` | `temp_a1` → `word`, `var_v1` → `done`, `temp_v0` → `left` |
| `func_801057F8` | `temp_s0` → `mtx`, `temp_v0` → `v`, `temp_a1` → `val` |
| `func_80106288` | `temp_v0` → `ce_val`, `temp_v1` → `d0_val` |
| `func_80106A7C` | `temp_v0` → `turn`, `temp_v0_2` → `left` |
| `func_8010766C` | `arg0` → `rec`, `sp10` → `rmtx`, `temp_s1` → `mtx`, `temp_v0` → `v1C`, `temp_v1` → `v20`, `temp_a0` → `v24`, `temp_a1` → `v28`, `temp_e6` → `scale` |
| `func_801079BC` | `sp28` → `scale`, `temp_s0` → `mtx`, `temp_s4` → `at_cc`, `temp_s2` → `at_d4` |
| `func_801080A4` | `arg0` → `unused` |
| `func_80108574` | `arg0` → `unused` |
| `func_80108AE4` | `temp_s0` → `id`, `var_s1` → `pass` |

### st0e/text_80109094.c

20 functions; 30 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_80109C8C` | `temp_s0` → `mtx` |
| `func_80109D74` | `arg0` → `fx` |
| `func_8010B1A0` | `arg0` → `unused` |
| `func_8010B1A8` | `arg0` → `rec` |
| `func_8010B468` | `temp_v0` → `val` |
| `func_8010B49C` | `arg0` → `unused` |
| `func_8010B4C4` | `arg0` → `unused` |
| `func_8010B554` | `arg0` → `obj` |
| `func_8010B6C8` | `arg0` → `unused` |
| `func_8010BC64` | `arg0` → `fx` |
| `func_8010BE04` | `arg0` → `p` |
| `func_8010BF78` | `arg0` → `rec` |
| `func_8010C1C0` | `sp10` → `rot` |
| `func_8010C6B4` | `var_s1` → `n`, `var_s6` → `table`, `var_a0` → `first`, `var_s2` → `set1`, `var_s3` → `set2`, `temp_s4` → `flagno`, `var_s5` → `set3`, `var_a0_2` → `last` |
| `func_8010CC24` | `arg1` → `table` |
| `func_8010D7EC` | `arg0` → `rec`, `temp_v1` → `zw`, `temp_v0` → `out` |
| `func_8010E880` | `arg0` → `p` |
| `func_8010EA14` | `temp_s1` → `st` |
| `func_8010EB78` | `temp_s1` → `st` |
| `func_8010ECB0` | `arg0` → `obj`, `arg1` → `ent` |

### st17/text.c

2 functions; 4 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_80100828` | `arg0` → `obj`, `temp_a1` → `cur` |
| `func_80100BD0` | `arg0` → `obj`, `arg1` → `blk` |

### st17/text_80101130.c

1 function; 1 local/parameter identifier.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_80101534` | `arg0` → `rec` |

### st17/text_80102D3C.c

1 function; 1 local/parameter identifier.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_80103014` | `arg0` → `rec` |

### st17/text_801039E0.c

1 function; 2 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_80104900` | `arg0` → `src`, `arg1` → `sub` |

### st17/text_8010702C.c

2 functions; 3 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_801084E4` | `arg1` → `idx` |
| `func_80108B28` | `arg0` → `rec`, `arg2` → `blk` |

### st17/text_80109334.c

3 functions; 8 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_8010A6D0` | `arg0` → `obj` |
| `func_8010BA40` | `arg0` → `obj`, `arg1` → `slot`, `arg2` → `angle_idx`, `sp18` → `offs`, `sp28` → `pt` |
| `func_8010BC84` | `sp18` → `offs`, `sp28` → `pt` |

### st17/text_8010C36C.c

2 functions; 3 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_8010C994` | `arg0` → `rec`, `arg1` → `buf` |
| `func_8011444C` | `arg0` → `obj` |

### st17/text_8011552C.c

1 function; 1 local/parameter identifier.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_80117264` | `arg0` → `rec` |

## m7-names36 r1

Naming-only pass in st0b and st14 from `11482e956a48278ba93d5200ec82252239e26fb3`, without merging master. Three functions that had no comment got a short one: st0b `text_80101270.c` `func_80101FB4`; st14 `text_80108290.c` `func_80108E68` and `text_8010CB98.c` `func_8010E454`. No function, global or field name was given; the code with comments stripped and renames normalized is identical to BASE in every changed file.

### st0b/text.c

2 functions; 2 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_80100A64` | `var_a0` → `code` |
| `func_80100FDC` | `arg0` → `rec` |

### st0b/text_80101270.c

19 functions; 24 local/parameter identifiers. New comments: `func_80101FB4`.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_80102DD8` | `arg0` → `rec`, `arg1` → `blk` |
| `func_80103410` | `arg0` → `rec`, `arg1` → `blk` |
| `func_80103C10` | `arg0` → `rec`, `arg1` → `blk` |
| `func_8010444C` | `arg0` → `rec`, `arg1` → `blk` |
| `func_80105404` | `arg0` → `rec` |
| `func_8010552C` | `arg0` → `rec` |
| `func_80105790` | `arg0` → `rec` |
| `func_801060F8` | `arg0` → `rec` |
| `func_80106550` | `arg0` → `rec` |
| `func_80107A14` | `arg0` → `rec` |
| `func_80107D64` | `arg0` → `rec` |
| `func_80107F44` | `arg0` → `rec` |
| `func_80108804` | `arg0` → `rec` |
| `func_801089CC` | `arg0` → `rec` |
| `func_80108D24` | `arg0` → `rec` |
| `func_80108DC8` | `arg0` → `rec` |
| `func_80109858` | `arg0` → `rec` |
| `func_80109A60` | `arg0` → `rec` |
| `func_80109BB8` | `arg0` → `rec`, `arg1` → `mode` |

### st0b/text_8010A110.c

22 functions; 38 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_8010BED8` | `arg0` → `rec`, `arg1` → `blk` |
| `func_8010C3B0` | `arg0` → `obj`, `arg1` → `chase` |
| `func_8010C69C` | `arg0` → `rec` |
| `func_8010D288` | `arg0` → `rec` |
| `func_8010D494` | `arg0` → `rec` |
| `func_8010D8D0` | `arg1` → `blk` |
| `func_8010DA20` | `arg1` → `blk` |
| `func_8010E36C` | `arg0` → `rec`, `sp10` → `base_tab` |
| `func_8010E5F0` | `arg0` → `rec` |
| `func_8010F160` | `arg0` → `rec` |
| `func_8010F29C` | `arg0` → `rec`, `sp10` → `rot`, `sp18` → `scale`, `temp_s1` → `mat`, `temp_s0` → `dz`, `temp_s2` → `dx` |
| `func_8010F534` | `arg0` → `rec` |
| `func_8010FB6C` | `arg0` → `rec`, `temp_a1` → `pz` |
| `func_8011010C` | `arg0` → `out`, `arg1` → `rec` |
| `func_8011083C` | `arg0` → `rec`, `sp28` → `pos` |
| `func_80111884` | `arg0` → `rec` |
| `func_80113848` | `arg0` → `rec` |
| `func_8011396C` | `arg0` → `rec`, `temp_v0` → `left` |
| `func_80113A60` | `arg0` → `rec` |
| `func_80114838` | `arg0` → `rec`, `sp10` → `frame` |
| `func_80114C94` | `arg0` → `rec`, `temp_a0` → `k`, `temp_a2` → `st`, `temp_v1` → `next` |
| `func_80115570` | `arg0` → `rec` |

### st0b/text_80116A88.c

11 functions; 16 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_801170A8` | `arg0` → `rec` |
| `func_80117220` | `arg0` → `rec`, `temp_v1_2` → `count`, `temp_v1` → `step` |
| `func_80117F0C` | `arg0` → `rec` |
| `func_80118404` | `arg0` → `rec` |
| `func_80118450` | `arg0` → `rec` |
| `func_801184C0` | `temp_v0` → `new_x`, `temp_v1` → `new_y` |
| `func_8011850C` | `arg0` → `rec` |
| `func_80118730` | `arg0` → `rec` |
| `func_80118758` | `arg0` → `rec`, `temp_v1` → `step` |
| `func_801187D4` | `arg0` → `rec`, `temp_v1` → `step` |
| `func_80118824` | `arg0` → `rec` |

### st0b/text_80118D40.c

1 functions; 1 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_80118D40` | `arg0` → `rec` |

### st14/text.c

2 functions; 3 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_80100A54` | `arg0` → `rec`, `temp_v1` → `step` |
| `func_80100B88` | `arg0` → `rec` |

### st14/text_80100D00.c

1 functions; 2 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_801010A8` | `arg0` → `rec`, `temp_a0` → `obj` |

### st14/text_801011D4.c

2 functions; 3 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_801035A8` | `arg0` → `rec`, `temp_v0` → `angle` |
| `func_801061B4` | `arg0` → `rec` |

### st14/text_80106850.c

2 functions; 2 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_80107108` | `arg0` → `rec` |
| `func_801080F4` | `sp18` → `ofs` |

### st14/text_80108290.c

16 functions; 45 local/parameter identifiers. New comments: `func_80108E68`.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_80108940` | `arg0` → `rec` |
| `func_801089B0` | `temp_v0` → `left` |
| `func_80108C70` | `arg0` → `dst`, `arg1` → `angle`, `arg2` → `pz`, `arg3` → `py`, `arg4` → `px`, `var_s2` → `pz_abs`, `var_s1` → `px_adj`, `var_a0` → `ang` |
| `func_80108D50` | `arg0` → `rec` |
| `func_80108E68` | `arg0` → `rec` |
| `func_80109B0C` | `arg0` → `rec` |
| `func_80109E1C` | `arg0` → `raw` |
| `func_8010AC08` | `arg0` → `rec`, `temp_s1` → `val_y`, `temp_v0` → `b66`, `temp_v0_2` → `b66_next` |
| `func_8010AE34` | `arg0` → `rec`, `temp_v0` → `next` |
| `func_8010BBBC` | `arg0` → `rec`, `temp_s0` → `at`, `temp_v0` → `v` |
| `func_8010C068` | `arg0` → `rec`, `var_a1` → `play`, `temp_v0` → `left`, `temp_v1` → `b_a4`, `temp_v2` → `st`, `temp_v3` → `val` |
| `func_8010C148` | `arg0` → `rec`, `var_a0` → `play`, `var_s1` → `advance`, `temp_v1` → `b_a4`, `temp_v2` → `st` |
| `func_8010C2BC` | `arg0` → `rec`, `temp_v0` → `left` |
| `func_8010C550` | `arg0` → `rec` |
| `func_8010C830` | `arg0` → `rec`, `temp_v1` → `old_x`, `var_a1` → `cross` |
| `func_8010CAAC` | `arg0` → `rec`, `temp_a0` → `hit`, `temp_v0` → `left`, `temp_v1_2` → `f32c`, `temp_s1` → `sub` |

### st14/text_8010CB98.c

14 functions; 17 local/parameter identifiers. New comments: `func_8010E454`.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_8010D374` | `arg0` → `rec` |
| `func_8010D890` | `arg0` → `at` |
| `func_8010D8FC` | `arg0` → `rec` |
| `func_8010DEF8` | `arg0` → `rec` |
| `func_8010E304` | `temp_s1` → `sub` |
| `func_8010E454` | `temp_s1` → `sub` |
| `func_8010E5DC` | `arg0` → `obj`, `arg1` → `sel` |
| `func_8010E8C8` | `arg0` → `rec` |
| `func_8010E95C` | `arg0` → `rec` |
| `func_80110970` | `arg0` → `rec` |
| `func_80112ECC` | `arg0` → `rec` |
| `func_80113110` | `arg0` → `rec` |
| `func_801131A4` | `arg0` → `rec`, `var_v0` → `ret` |
| `func_801131F0` | `arg0` → `rec`, `var_v0` → `ret` |


### Deferred work

Renames that would add an extentlint finding on a changed line (untagged byte view, `D_800B51B0[0]` PL_WORK spelling or unprototyped declaration) were reverted; these functions keep their BASE names:

- st14 `text_8010CB98.c`: `func_80111E10`, `func_801123AC`.
- st14 `text_801011D4.c`: `func_8010178C`, `func_80105FC4`, `func_80106568`.
- st14 `text_80106850.c`: `func_80107440`, `func_8010770C`, `func_801079B0`, `func_80107C2C`, `func_80107D64`.
- st0b `text_8010A110.c`: `func_8010A558`, `func_8010B320`, `func_8010B8D4`, `func_8010CD90`, `func_8010CEE0`, `func_8010DC28`, `func_8010F1F4`, `func_80111970`, `func_80111D44`, `func_8011250C`, `func_80113410`, `func_8011352C`, `func_80114F54`, `func_80114360`, `func_8010CC94`, `func_8010E574`.
- st0b `text_80101270.c`: `func_80102AA8`, `func_80102B30`, `func_80102BDC`, `func_80102CB4`, `func_80102F98`, `func_801030BC`, `func_80103724`, `func_80103BC8`, `func_80103D5C`, `func_80103DE0`, `func_80103E68`, `func_80103F3C`, `func_8010403C`, `func_801040E8`, `func_801041A8`, `func_80104254`, `func_80104404`, `func_801053B0`, `func_801078B0`, `func_80107C7C`, `func_8010920C`, `func_801095B0`.
- st0b `text_80116A88.c`: `func_80117938`.
- st0b `text.c`: `func_80100AF8`.

Partly renamed: the renames below were kept; the listed identifiers keep their BASE names because renaming them would add an extentlint finding on a changed line:

| Function | File | Renamed | Keeps BASE name |
|---|---|---|---|
| `func_80108D50` | st14 `text_80108290.c` | `arg0` → `rec` | `temp_v0` |
| `func_80109B0C` | st14 `text_80108290.c` | `arg0` → `rec` | `temp_s1` |
| `func_8010C148` | st14 `text_80108290.c` | `arg0` → `rec`, `var_a0` → `play`, `var_s1` → `advance`, `temp_v1` → `b_a4`, `temp_v2` → `st` | `temp_s2`, `temp_v0`, `temp_v3` |
| `func_8010D8FC` | st14 `text_8010CB98.c` | `arg0` → `rec` | `temp_v0` |
| `func_801080F4` | st14 `text_80106850.c` | `sp18` → `ofs` | `arg0` |
| `func_8010C69C` | st0b `text_8010A110.c` | `arg0` → `rec` | `arg1` |
| `func_8010D494` | st0b `text_8010A110.c` | `arg0` → `rec` | `arg1` |

### Skipped (changed on master after BASE)

- st0b `text_8010A110.c`: `func_80110964`, `func_80110EDC`, `func_80113120`, `func_8011285C`, `func_80115E9C`, `func_8011602C`, `func_801112BC`.
- st0b `text_80101270.c`: `StgChoiceTail`, `func_80107F78`, `func_80109C08`, `Stg_rowtab_create`.
- st0b `text_80116A88.c`: `func_801185D4`, `func_801186E8`.

No other lane (farmhits, lane3, lane4, swfix, lane6) changes st0b or st14.

## m7-names43 r1

Naming-only pass in st1d and st13 from `0d3bc8303474aa92292c3ef8f9555ff917420c80`, master merged once (`50d5e8d35`). Every function in both overlays already had a comment, so none was added; the comment of st13 `func_8010C56C` now uses its new parameter names. No function, global or field name was given. In every changed file, the code with comments stripped and the renames normalized is identical to the merge commit.

### st1d/text.c

2 functions; 2 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_8010068C` | `arg0` → `rec` |
| `func_80102D5C` | `arg0` → `rec` |

### st1d/text_801033E4.c

4 functions; 4 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_801033E4` | `arg0` → `rec` |
| `func_801040F8` | `arg0` → `rec` |
| `func_80105318` | `arg0` → `rec` |
| `func_80105CC8` | `arg0` → `rec` |

### st1d/text_80105FB0.c

9 functions; 9 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_80105FB0` | `arg0` → `rec` |
| `func_801062D4` | `arg0` → `rec` |
| `func_80106868` | `arg0` → `rec` |
| `func_80106E6C` | `arg0` → `rec` |
| `func_80107110` | `arg0` → `rec` |
| `func_801074C4` | `arg0` → `rec` |
| `func_801081D0` | `arg0` → `rec` |
| `func_801083E4` | `arg0` → `rec` |
| `func_8010944C` | `arg0` → `raw` |

### st1d/text_8010A570.c

6 functions; 7 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_8010B8D0` | `arg0` → `raw` |
| `func_8010BAEC` | `arg0` → `rec` |
| `func_8010BE94` | `arg0` → `rec` |
| `func_8010C9AC` | `arg0` → `rec`, `arg1` → `mode` |
| `func_8010E068` | `arg0` → `raw` |
| `func_8010E1DC` | `arg0` → `raw` |

### st1d/text_8010F180.c

1 function; 1 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_8010FEF8` | `arg0` → `rec` |

### st1d/text_801108AC.c

1 function; 1 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_80112294` | `arg0` → `fx` |

### st13/text.c

2 functions; 3 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_80103A4C` | `temp_v0` → `pick_ce`, `temp_v1` → `pick_d0` |
| `func_80104C9C` | `arg0` → `fx` |

### st13/text_80104F90.c

2 functions; 9 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_8010C56C` | `arg0` → `dst`, `arg1` → `yaw`, `arg2` → `dz`, `arg3` → `dy`, `arg4` → `dx`, `var_a0` → `ang`, `var_s2` → `z_pos`, `var_s1` → `x_adj` |
| `func_8010D718` | `arg0` → `raw` |

### st13/text_80110A10.c

1 function; 2 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_801116A4` | `sp10` → `out`, `sp20` → `params` |

### Deferred work

Renaming the parameter put pre-existing extentlint findings on changed lines (an untagged `&rec->sub` view in two functions, the `pl[0x14]` PL_WORK spelling in the other two). The renames were reverted (`e1a5e1719`), and these functions keep their BASE names:

- st13 `text_80104F90.c`: `func_80109524`, `func_801098F0`, `func_8010AE80`, `func_8010B224`.

### Left at BASE names

- st13 `text_80104F90.c` `func_8010D408`: its `arg1`/`arg2` appear only in a local prototype, with nothing in the body to rename.
- st13 `text_80110A10.c` `func_80111004`: the candidate name (`speed`) was not certain on a second read.

No file in st1d or st13 changed on master after the merge, and no other lane (farmhits, lane3, lane4, swfix, lane6) changes st1d or st13.

## m7-names53 r1

Naming pass on the free main files from `5afb3cd09`, with no master merge. Five functions of `game_80037534.c` got comments. Everything else is readable parameter and local names, in definitions and in the files' own prototypes. No function, global or field name was given. In every changed file, the code with comments stripped and the renames normalized is identical to `5afb3cd09`. `game_80064060.c`, `game_80047318.c` and `game_8005ECE0.c` only rename the parameters of a local prototype. `game_8003545C.c` needed nothing: every function there already has a comment and no register-style locals.

### game_80037534.c

Comments: `func_80037F60`, `func_8003949C`, `func_800394A4`, `func_800398F8`, `func_80039DE8`. 3 prototypes; 4 parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `Stage_idx_debris` (prototype) | `arg0` → `bits1`, `arg1` → `bits2` |
| `func_80037CD8` (prototype) | `arg0` → `cell` |
| `Camera_yaw_distance` (prototype) | `arg0` → `yaw` |

### game_800203A8.c

7 functions or prototypes; 17 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_80021B14` (prototype) | `arg0` → `src`, `arg1` → `pos`, `arg2` → `flags` |
| `func_8002235C` (prototype) | `arg0` → `src`, `arg1` → `pos`, `arg2` → `flags` |
| `func_8002366C` (prototype) | `arg0` → `bg` |
| `func_80029608` (prototype) | `arg0` → `head` |
| `func_8002A6E8` (prototype) | `arg0` → `mesh`, `arg1` → `colour`, `arg2` → `flags` |
| `Tile_faces` (FUNCTIONAL) | `s4` → `uv_cell`, `t2` → `face_flags`, `a4` → `cell_u`, `hh` → `cell_v` |
| `func_80023144` (FUNCTIONAL) | `a2` → `step_total`, `a1` → `cam_h20` |

### actor_anim.c

| Function | Local/parameter substitutions |
| --- | --- |
| `func_800323FC` | `arg1` → `val`, `arg2` → `ctl` (its comment now uses the new names) |

### game_80064060.c, game_80047318.c, game_8005ECE0.c

| Function | Local/parameter substitutions |
| --- | --- |
| `func_8001A008` (prototype, both files) | `arg0` → `id`, `arg1` → `word_a`, `arg2` → `word_b` |
| `Cd_enqueue_2` (prototype) | `arg0` → `file`, `arg1` → `routine`, `arg2` → `extra` |

### Left for others or not renamed

- `func_800398F8` is called by many overlays (shl_03, st00, st05, st06, st09, st0a, st0b, st0d, st14, st17, st19, st1a, some of them other lanes' units), so it keeps its `func_` name.
- `game_800426F8.c` was skipped (changed by m7-sibdemote1). Outside the free files, the old prototype parameter names stay in `src/pc/functest/func_800323FC.c` and in `game_8003BE40.c`.

## m7-retry17b r1

Naming pass on the functions this task made MATCHING (st05), from `eb23d28cf`, with no master merge.

### st05 text_8012B314.c

| Function | Names |
| --- | --- |
| `func_8012B680` (MATCHING) | comment rewritten in field terms; parameter `obj`, local `pl`; `St05Row` halfwords +0x18/+0x1A/+0x1C → `posX`, `posZ`, `rotY`; function name retained |

## m7-names42 r1

Naming pass over st0a, st12 and st11 after merging master into swfix (`95d1b541b`). No other lane's branch changes these
three overlays. One comment was added (st0a `func_80109664`); every other MATCHING and FUNCTIONAL function already had
one. Locals and parameters were renamed in 17 functions; no function, global or field was renamed. Each file's
comment-stripped, preprocessed tokens match BASE except for the renamed identifiers, and no renamed function changes
its formlint or extentlint result. The only extentlint change is one fewer hit in st0a `text_80103168.c`: the
`/* PS1-layout */` tag that extentlint asked for on the `owner_bytes[7]` store.

| Overlay | Function | Renames |
| --- | --- | --- |
| `st0a` | `func_80109664` | comment added; local `arg0` → `rec` |
| `st0a` | `func_8010A424` | `arg0` → `rec` |
| `st0a` | `func_8010E95C` | `arg1` → `unused` |
| `st0a` | `func_8010E9C8` | `s1` → `blk` |
| `st0a` | `func_8010EBE8` | `s2` → `blk`, `s1` → `dmg` |
| `st0a` | `func_8010EF3C` | `s2` → `blk` |
| `st0a` | `func_80103384` | `arg1` → `owner_bytes`, `arg2` → `counters` |
| `st0a` | `func_80101DA8` | `arg0` → `obj` |
| `st0a` | `func_80102460` | `t` → `left`, `t2` → `left2` |
| `st0a` | `func_801029CC` | `s2` → `sub` |
| `st0a` | `func_801080B8` | `arg1` → `out` |
| `st0a` | `func_80114084` | `temp` → `count` |
| `st12` | `func_80101618`, `func_801017AC` | `a1` → `tbl_off`, `a2` → `prim_off` |
| `st11` | `func_80101218` (FUNCTIONAL) | `s2` → `sub` |
| `st11` | `func_8010139C` | `s2` → `amount` |
| `st11` | `func_801081EC` | `temp` → `cur` |

Families: these are left as proposed rows in `docs/naming.md`, because other lanes' branches change the files of other
copies. `Stg_player_in_front_box` is proposed for st0a `func_80107380` and st11 `func_80103F5C`; the branches that change
other copies' files are decomp (st0b, st13), lane4 (st03) and lane6 (st1a). `Stg_shot_fx_spawn` is proposed for st0a
`func_80113888` and st11 `func_80107DBC`; decomp changes the st17 copy and farmhits the st10 copy. `Stg_entry_setup`
is proposed for st11 `func_8010011C`, which is FUNCTIONAL; decomp changes the st17 and st1d copies.

## m7-names45 r1

Naming pass on st0c, then st1b, from BASE `028e46128` (branch swfix; no master merge). Every MATCHING and FUNCTIONAL
function in both overlays already had a comment, so none was added. st0c `func_8010A5E0` became `Stg_shot_init`, the
name its identical copies already carry (`tools/families.py`); the rename reaches st0c files only. Locals were renamed
in four functions. Each file's comment-stripped, preprocessed tokens match BASE except for the renamed identifiers, and
no renamed function changes its formlint or extentlint result.

| Overlay | Function | Renames |
| --- | --- | --- |
| `st0c` | `func_8010A5E0` | function → `Stg_shot_init` |
| `st0c` | `func_80102A60` | `s2` → `amount` |
| `st0c` | `func_801028DC` (FUNCTIONAL) | `s2` → `sub` |
| `st0c` | `func_801065E4` | `at` → `total` |
| `st1b` | `func_80106810` | `t0` → `pl_add`, `t1` → `obj_add` |

Families: st1b `func_80104E4C` is the same function as `Stg_player_in_front_box`, and st0c `func_8010ACA4` the same as
`Stg_shot_fx_spawn`; both stay `func_` with proposed rows in `docs/naming.md`, because their other `func_` copies lie in
overlays other lanes are renaming (st03, st04, st06, st08, st0a, st0b, st0d, st0f, st10, st11, st13, st19, st1a for the
first; shl_02, st0a, st10, st11, st17 for the second).

## m7-crashfn1 r1

Naming pass on main `func_8001246C` (FUNCTIONAL, the crash screen), from BASE `95342e0d1` (branch swfix). Its comment now
says what the screen shows and how the pad drives it. The function keeps its `func_` name: its role is certain, but no Capcom
name is attested and a rename would reach `tests/test_decompile.py` and five docs for no reader gain; `CRASH_PRIM_BUF` names
its primitive banks in `include/memmap.h`. Its locals were given readable names when the C was written, so none was renamed.

## m7-names52 r1

Naming pass on st0d, then st14, then st0b, from BASE `6446a43bf` (branch swfix; no master merge). Every MATCHING and FUNCTIONAL
function in the files this task could touch already had a comment, so none was added, and no function, global or field was
renamed. Locals and parameters still named `argN` / `temp_*` / `spNN` were renamed in 19 functions. Each file's comment-stripped
tokens match BASE except for the renamed identifiers, `make check` is byte-identical, and no file's extentlint result changed
except for the `/* PS1-layout */` tags extentlint asked for on the touched lines.

| Overlay | Function | Renames |
| --- | --- | --- |
| `st0d` | `func_80100DF0` | `arg0` → `rec`, `temp_v1` → `phase` |
| `st0d` | `func_80101110`, `func_801011BC`, `func_801011C4`, `func_80101BE0`, `func_80101BE8`, `func_80101C64`, `func_80101D3C` | `arg0` → `rec` |
| `st0d` | `func_8010288C` | `arg0` → `obj`, `arg1` → `scripts` |
| `st0d` | `func_801036E0` | `arg0` → `rec`, `arg1` → `cur` |
| `st0d` | `func_80104184` | `arg0` → `rec`, `arg1` → `unused`, `sp10` → `scale`, `temp_s1` → `mtx`, `temp_s2` → `sub` |
| `st14` | `func_8010178C`, `func_80105FC4`, `func_801061B4`, `func_80106568` | `arg0` → `rec` |
| `st14` | `func_801035A8` | `arg0` → `rec`, `temp_v0` → `angle` |
| `st14` | `func_80100A54` | `arg0` → `rec`, `temp_v1` → `phase` |
| `st14` | `func_80100B88` | `arg0` → `rec` |
| `st14` | `func_801010A8` | `arg0` → `rec`, `temp_a0` → `obj` |

Skipped: st0d `text_80104C9C.c`; the lane4 functions in st0d `text.c` (`func_80102168`, `func_80102B14`, `func_80103474`,
`func_8010390C`; the comments of the first and last still mention `arg` names); st14 `text_80106850.c`, `text_80108290.c`,
`text_8010CB98.c` (decomp); all of st0b (`text_80116A88.c` decomp; `text.c`, `text_80101270.c`, `text_8010A110.c`,
`text_80118D40.c` lane4). Six extentlint hits on the touched st0d lines predate this task and need a code change (a typed view
or a `PL_WORK *` local), so they are left for a code task: `func_80100DF0` and `func_80104184` (word views past `f0C` / `fBC`),
and `D_800B51B0[0]` in `func_80100DF0`, `func_80101BE8`, `func_80101C64`, `func_80101D3C`.

## m7-retry17c r1

Naming pass on the `func_8010A670` family, made MATCHING in this task (branch swfix, base `82c8fd1f5`). Each copy got a
four-line comment: it spawns a child record from `func_80031734()`, links the child back through +0x44, and resets and turns
the parent's matrix. The functions keep their `func_` names because no Capcom name is attested and the role is too narrow for
a certain one. `StgRec` fields stay as they are.

| Overlay | Function | Renames |
|---|---|---|
| `st04` | `func_8010967C` | `temp_v0` → `child` |
| `st0d` | `func_8010A670` | `temp_v0` → `child` |
| `st10` | `func_8010D2AC` | `temp_v0` → `child` |
| `st19` | `func_8010DDB4` | `temp_v0` → `child` |

## m7-retry20b

Naming pass on the st1e, st02 and st13 functions made MATCHING in this task (branch swfix, base `37029f7f9`). Comments shortened and
reworded (st13 locals renamed after the MATCHING st1a copies). None is renamed: each is a stage object's init or
step handler whose object is not identified, and `func_80101930` has callers not all known. st10 `Stg_near_actor_init` was
already named and commented.

| Overlay | Function | Renames |
|---|---|---|
| `st1e` | `func_80101930` | none (the "proposed" name is dropped from the comment; not certain) |
| `st1e` | `func_80101CB8`, `func_80101600`, `func_80101844` | none |
| `st02` | `func_801028C8` | none |
| `st13` | `func_80100DDC` | `t` → `hit_meter`, `r2` → `bearing`, `a2` → `damage`, `s1` → `start_recoil` |
| `st13` | `func_801012E8` | `pl` → `player`, `ang` → `new_heading`, `hit` → `in_window`, `w36` → `action_wait`, `w38` → `flagged_frames`, `w34` → `step_wait`, `a56` → `heading_bits`, `a5E` → `reference_bits`, `diff` → `heading_delta`, `adiff` → `delta_magnitude` |
## m7-names39 r1

Naming-only pass over three main files from `ed0a838ec`, with no master merge: `game_800485E4.c`, then
`game_8002D004.c`, then `game_8003BE40.c`. No function, global or field was renamed. Comments say what a function reads,
writes and calls; existing comments that named a renamed parameter now use the new name.

| File | Commented | Functions with renamed locals/parameters | Names given |
| --- | --- | --- | --- |
| `game_800485E4.c` | 0 | 22 (plus the same-file prototypes of `func_8004B3C0` and `Map_cells_around_point`; `include/mojislot.h` follows `func_8005BCE4`) | 0 |
| `game_8002D004.c` | 0 | 13 | 0 |
| `game_8003BE40.c` | 23 (10 `Does nothing.`) | 9 | 0 |

Renames, `game_800485E4.c`: `func_80048EA4` `dy`, `cls`; `func_8004920C` `pos`; `func_80049470`, `func_800497CC`,
`func_80049C54` `cls`; `func_8004A060` `part_type`; `func_8004E490`, `func_8004E750`, `func_8004EA10`, `func_8004ECD0`
`type`; `func_8004F44C`, `func_80050400` `pos`, `pos2`, `flags`; `func_8004FF14`, `func_800501E8` `pos`, `mode`;
`func_800545C8`, `func_8005AB78` `slot`; `func_80059B44` `menu`; `func_8005BCE4` `slot`, `colour`; `func_8005C978`,
`func_8005CEFC`, `func_8005D0FC` `rec`; `func_8005E144` local `sp0` → `spad0`.
`game_8002D004.c`: `func_8002D320` `model_addr`, `keys`, `delta`; `func_8002DC84` `out`, `node`, `sub`, `pair`;
`func_8002DE04`, `func_8002DE20`, `func_8002DE34` `table`, `row`, `src`; `func_8002E7A8` `with_players`; `func_8002EE90`
(and its `POOL_STEP` macro) `pool_mask`, `flags`; `func_8002F3A8` `flags`; `func_8002F9C4`, `func_8002FA10` `rec`, `key`;
`func_8002FE74` `value`, local `var_a0` → `result`; `func_80030150` `fix`, `pos`; `func_80030628` `arg4` → `yaw`.
`game_8003BE40.c`: `func_8003BE40` `restore_save`; `func_80040140` `rec`; `func_80041B8C` `act`; `func_8003F224` `arg1`
→ `unused`; `func_8004030C`, `func_800403D4`, `func_80040468`, `func_800404FC`, `func_80040630` `use_edge`; the
`func_80040B68` prototypes `request`. `func_80040380` got a `NEEDED` note for its `u16` casts.

### Deferred proposals (r1)

Each of these renames changed an extentlint result against BASE (the function's existing forms are reported once it
changes), so the function keeps its BASE names.

| File | Function | Proposal | Reason |
| --- | --- | --- | --- |
| `game_800485E4.c` | `func_8005CCF4` | `arg0` → `rec` | extentlint: existing forms reported |
| `game_8002D004.c` | `func_8002D404` | `arg0`..`arg3` → `value`, `rscale`, `qscale`, `divisor` | extentlint: existing signed shifts reported |
| `game_8002D004.c` | `func_8002FEA4` | `arg0`..`arg3` → `rec`, `forward`, `up`, `side` | extentlint: existing forms reported |
| `game_8003BE40.c` | `func_800406A8` | `arg0` → `rec` | extentlint: existing forms reported |
| `game_8003BE40.c` | `func_80042314` | `arg0` → `rec` | extentlint: existing forms reported |
| `game_8003BE40.c` | `func_800423A0` | `arg0` → `rec` | extentlint: existing forms reported |
| `game_8003BE40.c` | `func_800423C8` | `arg0` → `rec` | extentlint: existing forms reported |
| `game_8003BE40.c` | `func_800423DC` | `arg0` → `rec` | extentlint: existing forms reported |
| `game_8003BE40.c` | `func_80042458` | `arg0` → `rec` | extentlint: existing forms reported |

Skipped: `func_8005D39C` (lane4 changes it). Left with their BASE names: `func_80052528` `arg0`, `func_8005D844` `arg2`,
`func_8005DC10` `arg0` (no honest name from their uses).

## m7-names41 r1

Naming-only pass over st19, then st10, from `d142570be`, with no master merge. No function, global or field was renamed.
Comments say what a function reads, writes and calls; family members keep their family line last in the comment.
Existing comments that named a renamed parameter now use the new name.

| File | Commented | Functions with renamed locals/parameters | Names given |
| --- | --- | --- | --- |
| `st19/text_80107898.c` | 3 (`func_80109D78`, `func_8010A298`, `func_8010B340`) | 2 | 0 |
| `st19/text_8010B7F4.c` | 6 (`func_8010F404`; family members `func_8010BE34`, `func_8010BF7C`, `func_8010C5C8`, `func_8010CBA0`, `func_8010DA30`) | 2 | 0 |
| `st10/text_8010558C.c` | 3 (family members `func_80105CCC`, `func_8010619C`, `func_80106BB0`) | 0 | 0 |
| `st10/text_80108C68.c` | 2 (`func_80109AA8`, `func_8010C098`) | 1 | 0 |
| `st10/text_8010C1E8.c` | 1 (`func_8010CF28`) | 1 | 0 |
| `st10/text_8010DFB8.c` | 1 (`func_8010E940`) | 0 | 0 |

Renames, st19 `text_80107898.c`: `func_8010AEF8`, `func_8010B040` local `sp10` → `scale` (the `ScaleMatrix` vector).
st19 `text_8010B7F4.c`: `func_8010C950`, `func_8010D754` `arg0` → `rec` (with their `ORB` macros).
st10 `text_80108C68.c`: `func_8010BE48` `arg0` → `rec`. st10 `text_8010C1E8.c`: `func_8010CC4C` `arg0` → `rec`.

### Deferred proposals (r1)

Each of these renames changed a lint result against BASE (the callers come into the range with their existing
findings), so the function keeps its BASE name.

| Unit | Function | Proposal | Reason |
| --- | --- | --- | --- |
| st19 | `func_801037DC` | `Stg_player_in_front_box` (family name) | extentlint: the existing finding in its caller `func_80102DE0` is reported |
| st10 | `func_80104CA0` | `Stg_player_in_front_box` (family name) | formlint: callers in `text.c` (`func_801042A4`, `Stg_turn_step`, `func_8010389C`, ...) report existing PLAIN MATCHES |
| st10 | `func_8010B660` | `Stg_shot_fx_spawn` (family name, st05) | formlint: its caller `func_8010B3A4` reports existing PLAIN MATCHES (`x`/`y`/`z` u16 -> u32) |

## m7-retry16a r1

| File | Commented | Functions with renamed locals/parameters | Names given |
| --- | --- | --- | --- |
| `src/ovl/st06/text_80117290.c` | `func_8011C0CC` | `func_8011C0CC` | none (the st19 twin `func_80109A38` is unnamed; purpose not certain) |
| `src/ovl/st10/text_80108C68.c` | `func_8010A584` | `func_8010A584` | none (as above) |

## m7-names46 r1

Naming-only pass over st09 (not `text_80103E80.c`, `text_8010A13C.c`), then st0d, from `27c306c51`, with no master merge.
Every function in both overlays already had a human comment, so step 1 found nothing. No function, global or field was renamed:
none of the leftover `func_` bodies made a role certain without guessing.

| File | Commented | Functions with renamed locals/parameters | Names given |
| --- | --- | --- | --- |
| st09 (all files in scope) | 0 | 0 | 0 |
| `st0d/text_80104C9C.c` | 0 | 2 | 0 |

Renames, st0d `text_80104C9C.c`: `func_801050E8` `sp10` → `scale` (the `ScaleMatrix` vector), `temp_s0` → `mat` (the
matrix at +0x8C); `func_80107DDC` local `arg0` → `rec` (its comment already said `rec`; the two `(u8 *)rec + 0x348`
arguments got the `/* PS1-layout */` tag extentlint asked for).

### Deferred proposals (r1)

Each of these renames changed an extentlint result against BASE (touching the function re-reports its existing untagged
byte offsets or past-field reads), so the function keeps its BASE names.

| Unit | Function | Proposal | Reason |
| --- | --- | --- | --- |
| st09 `text.c` | `func_801035F4` | `arg0` → `rec` | extentlint: 21 untagged byte offsets |
| st0d `text_80104C9C.c` | `func_801059DC`, `func_80105DA8` | `arg0` → `rec` | extentlint: `(StgSubTail *)&rec->sub` reads past `sub` |
| st0d `text_80104C9C.c` | `func_80107338`, `func_801076DC` | `arg0` → `rec` | extentlint: `pl[0x14]` should be the `PL_WORK` pos field |
| st0d `text_80104C9C.c` | `func_8010A7D4` | `temp_s0`/`temp_s0_2` → `mat`/`mat2`, `temp_a0` → `y`, `temp_v1` → `limit` | extentlint: past-field reads at f44/f4C/f48/f0C, untagged `(u8 *)obj + 3` |

Left on purpose: st0d `func_8010A010` `arg0` (the `ORB` macro uses the name); `func_80107DDC` `temp_a1` (named by its
BASE formlint finding); the `sp10` frame-slot arrays in st09 `text_80111650.c` (`func_80112C84`, `func_80112E7C`,
`func_801130F0`, `func_801131FC`, `func_80113490`), which are real stack arrays, not placeholders.

## m7-names48 r1

Naming pass on st05 (not `text.c`, `text_8010C8A0.c`, `text_80113E6C.c`, `text_8011A194.c`: lane6) and st04 (not the swfix
functions), from `684b31924`. Every function in the free files already had a human comment, so this pass only renamed
placeholder locals and parameters; no function, global or field got a name.

| File | Commented | Functions with renamed locals/parameters | Names given |
| --- | --- | --- | --- |
| `st05/text_801060D4.c` | 0 | 1 | 0 |
| `st05/text_8010AECC.c` | 0 | 2 | 0 |
| `st05/text_80110214.c` | 0 | 1 | 0 |
| `st05/text_80110D38.c` | 0 | 2 | 0 |
| `st05/text_80116F7C.c` | 0 | 1 | 0 |
| `st05/text_8012BD2C.c` | 0 | 1 | 0 |
| `st04/text.c` | 0 | 5 | 0 |
| `st04/text_801061D8.c` | 0 | 1 | 0 |

Renames: the `StgRec *` parameter (or the `StgRec *` local cast from a handle) `arg0` → `obj` in all 14 functions
(st05 `func_8010A814`, `func_8010BD0C`, `func_8010C1A8`, `func_80110970`, `func_8011161C`, `func_8011178C`,
`func_80117490`, `func_8012C9EC`; st04 `func_8010276C`, `func_80102B38`, `func_801040C8`, `func_8010446C`,
`func_80104CB8`, `func_80106E84`); the u8 `fAC` local passed to `func_800322A8` `temp_a1` → `anim` (st05 `func_8010BD0C`,
`func_80117490`; st04 `func_80104CB8`; st04 `text.c` already uses this name for the same local); st05 `func_8011161C` `arg1` → `out` (the
result pointer); st05 `func_8011178C` `temp_v0` → `y`, `temp_v1` → `next_step`; st04 `func_80106E84` `temp_a1` → `subrec`
(`&obj->sub`).

extentlint and formlint findings of the 14 functions are the same at BASE and at the tip once the names are mapped back
(extentlint `--tree` over both trees; formlint per function on both trees with the same ELF state), so nothing was deferred.

## m7-retry20a r1

| file | named | locals/params | comment |
|---|---|---|---|
| `st19/text.c` | 0 | 2 | 2 |

Renames: `func_8010522C` and `func_801074A4` (one family, the state 0 setup of two handlers): parameter `r` → `rec`. Function names stay
`func_`: the role of the record and of `D_800C4C50 == 5` is not certain.

## m7-pairmacro1 r1

| file | named | locals/params | comment |
|---|---|---|---|
| `st00/text_801053B8.c` | 0 | 2 | 1 |
| `st09/text_801059D4.c` | 0 | 2 | 1 |
| `st0e/text.c` | 0 | 3 | 1 |
| `st13/text_80104F90.c` | 0 | 3 | 1 |
| `st14/text_80106850.c` | 0 | 4 | 1 |
| `st1a/text_8010C530.c` | 0 | 3 | 1 |
| `st03/text_801048E0.c` | 0 | 0 | 1 |
| `st05/text_801060D4.c` | 0 | 0 | 2 |
| `st05/text_8010AECC.c` | 0 | 0 | 0 |
| `st19/text_80112D00.c` | 0 | 3 | 0 |

The 412 B family `func_80106974` (st00, st09, st0e, st13, st14, st1a) takes one short comment and the same locals: the temporary → `turned`, `h` → `height`,
`t`/`v` → `descriptor_value`; st14's `arg0` → `rec`. st03 `func_80105360` and its copy st05 `func_80107FF0` share a short comment, st05 `func_8010A860` gets one.
st19 `func_80113350`, `func_80113874`, `func_80113708`: parameter `r` → `rec`. Function names stay `func_`: the object kinds are not certain.
## m7-retry16f r1

| File | Commented | Functions with renamed locals/parameters | Names given |
| --- | --- | --- | --- |
| `src/ovl/st0b/text_8010A110.c` | `func_8010F3B8` | `func_8010F3B8` (parameter `rec`, quad view `obj`) | none (the st19 twin `func_80109A38` is unnamed; purpose not certain) |

## m7-retry20c r1

| File | Commented | Functions with renamed locals/parameters | Names given |
| --- | --- | --- | --- |
| `src/ovl/shl_03/text.c` | none (comment already there) | none | `func_800D8C6C` → `Shl03_spawn_impact` |
| `src/ovl/shl_08/text.c` | none (comment already there) | none | `func_800D8F0C` → `Shl08_spawn_impact` |
| `src/ovl/shl_09/text.c` | none (comments already there) | none | `func_800D942C` → `Shl09_spawn_flying_child`, `func_800D947C` → `Shl09_spawn_forward_effect` |
| `src/ovl/st08/text_8010B248.c` | none (comment already there) | `func_8010E6C4` (`temp_v0` → `child`) | none (the five copies are unnamed; purpose not certain) |
| `src/ovl/st00/text_80106B10.c` | `func_801075D0` | none | none (six copies, purpose not certain) |

`shl_0b Shl_spawn_ending_effect`, st07 `Stg_emit_expanding_effect`, `Stg_emit_fading_effect` and st1d `func_80111C1C` already had comments and readable names.

## m7-retry19c r1

Naming pass on the two functions this task made MATCHING in `main/game_8002D004.c`. **Neither is renamed**: the tables
they read are not identified. `func_8002DDA0` keeps `dst`, `tbl`, `i` and the word locals `t0`, `t1`, `t` (its comment
now says why words 1 and 2 are read first); `func_8002FA38` keeps `rec`, `table`, `key`, `n`, `e`, `cls`, `i` and got a
comment on its two `NEEDED` rereads (`e->p4`, `e->p8`, with the formlint figures). One row each in `docs/naming.md`.

Later in the same task `func_8002D320` (same file) became MATCHING too and had its pass: **not renamed** (the records it
rewrites are not identified). Locals `di`/`si` became `dst`/`src`, the list counts `n_a`/`n_b`, the list pointers
`dst_a`/`src_a`/`dst_b`/`src_b`; `tab` and `i` kept (a comment says `i` holds the count word, then counts the loops). Its
`NEEDED` mask (`keys & 0xFFFF`) has its comment. One row in `docs/naming.md`.
## m7-retry18c r1

Naming pass on the functions this match retry promoted to MATCHING.

| Function | Unit | Comment | Locals/parameters renamed | Names given |
| --- | --- | --- | --- | --- |
| `Moji_cmd_BA_copy_game_word` | `main/game_800485E4.c` | rewritten (opcode, Zenny word, draw twin) | none (no locals; `slot` already readable) | none (already named) |
| `func_801174CC` | `st00/text_80111718.c` | rewritten (effect step; corrects "lowers" to "raises" f1E) | parameter `a` -> `fx` (the name the file's other `StgFx` handlers use) | none (role of the effect unknown) |

## m7-retry19b r1

Naming pass on the functions this match retry promoted to MATCHING.

| Function | Unit | Comment | Locals/parameters renamed | Names given |
| --- | --- | --- | --- | --- |
| `func_8005EBE4` | `main/game_800485E4.c` | kept (the state-4 snapshot copy; already four lines) | none (the four byte locals are gone) | none (what the copy is for is unknown) |
| `func_8005DC10` | `main/game_800485E4.c` | rewritten (why the offset comes from the row index) | `i` -> `row` | none (what the table and D_80098004's state 3 are for is unknown) |

## m7-retry19b r2

Review fix for `func_8005DC10`: the stage table gets a row type, so names change.

| Function | Unit | Comment | Locals/parameters renamed | Names given |
| --- | --- | --- | --- | --- |
| `func_8005DC10` | `main/game_800485E4.c` | shortened (the note on the row offset and the functest went with them) | `off` gone | type `StageRow` for the rows of `D_8008D19C`: `stage`, `sub`, `width`, `height` (from the table's uses in this file), `word` (use unknown), `f08`, `f0A` (halfwords, use unknown) |

## m7-ptrpass1 r1

| File | Commented | Functions with renamed locals/parameters | Names given |
| --- | --- | --- | --- |
| `src/ovl/st0b/text_80101270.c` | `func_80103BC8`, `func_80104404` (fields, not an s16 array) | `func_80102B30`, `func_80102CB4`, `func_80103020`, `func_80103144`, `func_80103240`, `func_80103724`, `func_801037AC` (also `r` to `rec`), `func_801038C0`, `func_8010395C`, `func_80103A1C`, `func_80103E68`, `func_80103F3C`, `func_8010403C`, `func_801040E8`, `func_80104254`, `func_801042DC`: the local at +0x4E0 is now `tab` (was `sub`, `p` or `table_state`) | none (what the +0x4E0 scripts animate is not known) |

## m7-retry22b r1

The five functions this task made MATCHING. No function, global or field name: each is a set-up step whose object is not known.

| Function | Unit | Comment | Locals/parameters renamed | Names given |
| --- | --- | --- | --- | --- |
| `func_80117130` | `ovl/st05/text_80116F7C.c` | shortened (step 0 of `func_80116F7C`) | `t` to `ground_y`; prototype `arg0` to `rec` | none |
| `func_801179D4` | `ovl/st05/text_80116F7C.c` | shortened | none (no locals) | none |
| `func_8011049C` | `ovl/st05/text_80110214.c` | shortened (step 0 of the `D_80131344` table; `owner` unread) | `dy` to `ground` | none |
| `func_80111EE4` | `ovl/st06/text_8011146C.c` | shortened | `r` to `rec` | none |
| `func_8010F35C` | `ovl/st06/text_8010EE38.c` | shortened | `r` to `rec` | none |

## m7-retry25b r1

The functions this task made MATCHING. No function, global or field name: each is a set-up step whose object is not known.

| Function | Unit | Comment | Locals/parameters renamed | Names given |
| --- | --- | --- | --- | --- |
| `func_80108394` | `ovl/st06/text_80107B94.c` | shortened (mode 0 of `D_80124958`, same asm as st05 `func_8010A860`) | none (`sub`, `entry18` already readable) | none |
| `Stg_near_actor_init` | `ovl/st08/text_80102498.c` | shortened (already named, as its 14 MATCHING copies) | none (`sub`, `size_b`, `kind` already readable) | none (has its name) |
| `func_80105C2C` | `ovl/st08/text_80102498.c` | kept (master's st19tail1 comment, already short) | none (`words`, `fx`/`fy`/`fz` already readable) | none |

## m7-ptrpass2 r1

| File | Commented | Functions with renamed locals/parameters | Names given |
| --- | --- | --- | --- |
| `src/ovl/st0b/text_80101270.c` | `Stg_near_actor_init` (shortened); `func_8010295C`, `func_80102AA8`, `func_80102BDC`, `func_801035D0`, `func_801041A8` (FUNCTIONAL notes gone) | `func_8010295C`, `func_80102AA8`, `func_80102BDC`, `func_801035D0`, `func_801041A8` (local to `tab`, as in the m7-ptrpass1 handlers) | none: what the +0x4E0 scripts animate is not known |
| `src/ovl/st06/text_801142A8.c` | `func_8011611C`, `func_8011620C`, `func_80116304`, `func_80116394`, `func_80116488`, `func_80116570`, `func_8011680C`, `func_80116994` (FUNCTIONAL notes gone) | `func_8011680C` (parameter `h` to `r`) | none |
## m7-st19tail1 r1

| Function | Unit | Comment | Locals/parameters renamed | Names given |
| --- | --- | --- | --- | --- |
| `func_80107724` | `st19/text.c` | kept | parameter `r` to `rec` | types `GameStageMark` (Game_work +0x78: flag byte `active`, the `word` whose bytes 1..2 name a stage) and `St19Tail348` (`spawnPos` = the record's pos at init) |
| `func_80105724` | `st1d/text_801033E4.c` | shortened | `s` to `group`, `v` to `life`, `y` to `height` | none |
| `Stg_init_animated_object` | `st08/text_801077AC.c` | kept | `words`, `tail` added with the types | types `St08Words70`, `St08AnimTail` (`anim`, `count`, `index`: `func_80108180` steps them) |
| `func_801055A4` | `st08/text_80102498.c` | kept | `obj` to `helper` | type `St08Helper` (`parent` = the spawning actor's address, kind 0x1F) |
| `func_80105C2C` | `st08/text_80102498.c` | shortened | `words` added with the type | none |
| `Stg_init_inward_slide` | `st08/text_80102498.c` | kept | `words` added with the type | none |
| `func_801078B8` | `st00/text_80106B10.c` | shortened | `c` to `child` | none |

## m7-selfstore2 r1

| function | unit | comment | locals | new names |
| --- | --- | --- | --- | --- |
| `func_80122764` | `st05/text_8011A194.c` | family's short form | none | none |
| `func_80112638` | `st0a/text_8010F1F0.c` | family's short form | none | none |
| `func_80102C7C` | `st13/text.c` | family's short form | none | none |
| `func_80105FC4` | `st14/text_801011D4.c` | shortened, as st1d `func_80105724` | `s` to `group`, `v` to `life`, `y` to `height` | none |
## m7-retry21a r1

| Function | Unit | Comment | Locals/parameters renamed | Names given |
| --- | --- | --- | --- | --- |
| `func_8010EB70` | `ovl/st14/text_8010CB98.c` | rewritten, short | `sub` is `body` | type `St14Countdown` is now `St14Area4E0` (it also holds the distance and the threshold count); fields `target_pos`, `distance`, `threshold_hits` |
| `func_80110018` | `ovl/st09/text_8010A13C.c` | rewritten, short | `fl` is `flags_tab`, `fv` is `flags`, `m` is `state` | none |
| `func_8010648C` | `ovl/st00/text_801053B8.c` | rewritten, short | `r` gone, `v` is `hit_points` | `StgRec.fFF` (r2: type `StgTail348W` removed, the function is FUNCTIONAL again and its PC body clears the four bytes at +0x384) |
| `func_80107D28` | `ovl/st09/text_801059D4.c` | rewritten, short | `sub` is `tail`, `copy` is `unused_fix` | `Stg09Tail` fields `f34`, `f38`; `Q16` gone |
| `func_80102410` | `ovl/st00/text_801010C4.c` | rewritten, short | `s` is `group`, `v` is `hit_points`, `y` is `height` | none |
| `func_801035F4` | `ovl/st09/text.c` | rewritten, short | `arg0` is `rec`, `s` is `group`, `v` is `hit_points`, `y` is `height` | none |

## m7-ptrpass3 r1

| File | Commented | Functions with renamed locals/parameters | Names given |
| --- | --- | --- | --- |
| `src/ovl/st17/text_80109334.c` | `func_80109E5C`, `func_80109F28`, `func_80109FD4`, `func_8010A04C`, `func_8010A1B4` (FUNCTIONAL notes gone) | none | none |
| `src/ovl/st17/text_8010702C.c` | `func_80107970`, `func_8010761C`, `func_80108A28` (shortened) | `func_80107970` (`t` to `cursor`), `func_8010761C` (`t` to `cursor`, `sc` to `scene`, `v` to `scene_counter`) | none |
| `src/ovl/st06/text_801142A8.c` | `func_8011661C` (shortened) | none | none |

## m7-retry22d r1

| File | Commented | Functions with renamed locals/parameters | Names given |
| --- | --- | --- | --- |
| `src/ovl/st18/text.c` | `func_80101644` (shortened; now MATCHING) | none (`rec`, `scale`) | none: a handler-table state handler whose owner is not read yet (as m7-sweep88) |
| `src/ovl/st1e/text.c` | `func_8010227C`, `func_80102A88` (shortened; now MATCHING) | none (`rec`, `scale`) | none, as above |
| `src/ovl/st1a/text_80105278.c` | `func_80105DD8` (player f448, links; now MATCHING) | none (`pl`, `links`, `lock_clear`) | none: the event is not known |
| `src/ovl/st17/text_8010C36C.c` | `func_8010F41C` (rewritten short; now MATCHING); `func_8010F23C`, `func_8010F7DC` (unchanged, now MATCHING) | `func_8010F41C` (`h` to `block`) | none: the object kind is not known |
| `src/ovl/st18/text.c` | `func_80100AE8` (shortened, proposal kept), `func_80101A40` (fix.x / fix.z) (both now MATCHING) | none | none: handler-table owners not read |
| `src/ovl/st1a/text_80117BCC.c` | `func_80118560` (parameter name in the comment; now MATCHING) | none | none: the init block's meaning is not known |

## m7-retry23d r1

| File | Commented | Functions with renamed locals/parameters | Names given |
| --- | --- | --- | --- |
| `src/ovl/st1a/text_80113460.c` | `func_80117910`, `func_80117930` (new), `func_80117AB4`, `func_80114DD8`, `func_80115A90` (shortened); `func_80113E04`, `func_80114A7C` (unchanged) (all now MATCHING) | `func_80117910` (`rec` to `owner`, `index` to `script`), `func_80117930` (`record` to `owner`, `index` to `script`) | none: the owner's object kind is not known, and the callers sit in another lane's file (`text_80117BCC.c`) |
| `src/ovl/st1a/text_80107D68.c` | `func_8010C3CC` (shortened); `func_8010C1C8`, `Stg_near_actor_init` (unchanged) (all now MATCHING) | none (`rec`, `record`, `sub`, `actor`) | none: the object kinds are not known |
| `src/ovl/st17/text_80101E74.c` | `func_80102B28` (shortened; now MATCHING) | `func_80102B28` (`sc` to `scene`, `a` to `anim`) | none: the object kind is not known |

## m7-retry22a r1

No new names: each function's one-line behaviour is an init step or a store sequence whose role is not known, so `func_` stays.

| function | unit | comment | locals | new names |
| --- | --- | --- | --- | --- |
| `func_80101350` | `st0c/text.c` | kept | none | none |
| `func_80113C30` | `st00/text_80111718.c` | kept | `e` to `fx` | none |
| `func_80107130` | `st0b/text_80101270.c` | kept | none | none |
| `func_80103FC4` | `st0b/text_80101270.c` | kept | none | none |
| `func_80102F98` | `st0b/text_80101270.c` | kept | none | none |
| `func_801030BC` | `st0b/text_80101270.c` | kept | none | none |
| `func_80103DE0` | `st0b/text_80101270.c` | kept | none | none |
| `func_80117AB4` | `st1a/text_80113460.c` | kept | none | none |
| `func_80114A7C` | `st1a/text_80113460.c` | scale and colour corrected | none | none |
| `func_80112134` | `st1a/text_8010C530.c` | scale and colour, `obj` for `rec` | none | none |
| `func_8011277C` | `st1a/text_8010C530.c` | kept | none | none |
| `func_8010C1C8` | `st1a/text_80107D68.c` | scale and colour corrected, f78 added | none | none |

## m7-retry22e r1

No new names: the function was already named; its two locals now say which scene byte they keep.

| function | unit | comment | locals | new names |
| --- | --- | --- | --- | --- |
| `Camera_move_start_scene_hold` | `main/game_80037534.c` | shortened, the two bytes named (transition mode +1, state +0) | `old49` to `saved_mode`, `old48` to `saved_state` | none |

## m7-retry22c r1

| function | unit | comment | locals | new names |
| --- | --- | --- | --- | --- |
| `func_8010964C` | `st0d/text_80104C9C.c` | kept (the +0x15C store as fields) | none | none |
| `func_80109834` | `st0d/text_80104C9C.c` | kept | `fac` to `animation` | none |
| `func_80107EF8` | `st0d/text_80104C9C.c` | shortened | `t` to `words` | none |
| `Stg_near_actor_init` | `st0d/text_80104C9C.c` | family's form (st10 copy) | none | none |
| `func_801029D4` | `st0d/text.c` | kept (+0x4E2 as StgInitA f02) | none | none |
| `func_8010E800` | `st14/text_8010CB98.c` | kept | `r` to `rec` | none |
| `func_80102104` | `st0e/text_8010148C.c` | kept | none | none |
| `Stg_near_actor_init` | `st13/text_80104F90.c` | family's form (st10 copy) | none | none |

## m7-famren1 r1

The `func_800D935C` family (244 B, identical asm in nine overlays) gets its proposed name `Stg_integrate_clamped_velocity`, one line in each
overlay's symbols file (the family convention of `Stg_near_actor_init`; shl_02 `Stg_near_obj_register` is a `Stg_` name in a shell overlay).

| function | unit | comment | locals | new names |
| --- | --- | --- | --- | --- |
| `func_800D935C` | `shl_05/text.c` | kept | none | `Stg_integrate_clamped_velocity` |
| `func_80110070` | `st00/text_8010A9C8.c` | kept | none | `Stg_integrate_clamped_velocity` |
| `func_80122764` | `st05/text_8011A194.c` | kept | none | `Stg_integrate_clamped_velocity` |
| `func_8011DEA8` | `st06/text_80117290.c` | kept | none | `Stg_integrate_clamped_velocity` |
| `func_80113878` | `st09/text_80111650.c` | kept | none | `Stg_integrate_clamped_velocity` |
| `func_80112638` | `st0a/text_8010F1F0.c` | kept | none | `Stg_integrate_clamped_velocity` |
| `func_80111558` | `st0b/text_8010A110.c` | kept | none | `Stg_integrate_clamped_velocity` |
| `func_80102C7C` | `st13/text.c` | kept | none | `Stg_integrate_clamped_velocity` |
| `func_801107AC` | `st14/text_8010CB98.c` | kept | none | `Stg_integrate_clamped_velocity` |
## m7-retry23c r1

| function | unit | comment | locals | new names |
| --- | --- | --- | --- | --- |
| `func_80102F98` | `st0b/text_80101270.c` | the +0x15C word as scale z and colour | none | none |
| `func_801030BC` | `st0b/text_80101270.c` | the +0x15C word as scale z and colour | none | none |
| `func_80103DE0` | `st0b/text_80101270.c` | the +0x15C word as scale z and colour | none | none |
| `func_80103FC4` | `st0b/text_80101270.c` | the +0x15C word as scale z and colour | none | none |
| `func_80107130` | `st0b/text_80101270.c` | the +0x15C word as scale z and colour | none | none |
| `func_801119CC` | `st13/text_80110A10.c` | shortened (fields, not offsets) | none (`grp`, `life`, `height` kept) | file-local view `StgSlot4E0` |
| `func_80112348` | `st13/text_80111B50.c` | shortened | `o` to `spawned` | `StgSub4E0` gains `f02`, `f08` |
| `func_80112638` | `st13/text_80111B50.c` | shortened | none | `StgSub4E0` gains `f04`, `f3E` |
## m7-retry25a r1

No new function names: the object kind is not identified.

| function | unit | comment | locals | new names |
| --- | --- | --- | --- | --- |
| `func_80115A0C` | `st09/text_80115014.c` | shortened to 3 lines | `r` to `rec`, `m` to `move`, `tail` to `kind` | the view `St09Tail8C` (fields `mat`, `pos_draw`, `near`, `noise`) |

## m7-retry25c r1

| function | unit | comment | locals | new names |
| --- | --- | --- | --- | --- |
| `func_8010A844` | `st00/text_80106B10.c` | the st13 twin's (fields); the reread note now has its figures | none (`grp`, `life`, `height` kept) | file-local view `StgSlot4E0` (as st13's) |
| `func_8011309C` | `st1d/text_80112BB0.c` | the st00 sibling's (fields, not offsets) | none (`box`, `sum`, `turned`, `descriptor_value` from the sibling) | none |
## m7-retry26a r1

No new function names: the object kind is not identified.

| function | unit | comment | locals | new names |
| --- | --- | --- | --- | --- |
| `func_80117160` | `st06/text_80116DD4.c` | shortened to 4 lines | `r` to `obj`, `h` to `desc_value` | none |
## m7-retry25d r1

| function | unit | comment | locals | new names |
| --- | --- | --- | --- | --- |
| `func_8010B3F4` | `st0b/text_8010A110.c` | shortened (scale, colour, steps) | none | none (object kind unknown) |
| `func_8010E574` | `st0b/text_8010A110.c` | shortened | none | none (object kind unknown) |
| `func_8010CC94` | `st0b/text_8010A110.c` | shortened | none | none (object kind unknown) |
| `func_80102D54` | `st02/text.c` | shortened | none | none (object kind unknown) |
| `func_8010FE4C` | `st05/text_8010C8A0.c` | shortened | `pos` to `unused_fix` | none (object kind unknown); view `St05Sub368` (file-local) |
| `func_80101DF4` | `st0a/text.c` | shortened | none (`h`/`obj`/`sub` kept) | none (family F205 unnamed) |

## m7-retry26d r1

| function | unit | comment | locals | new names |
| --- | --- | --- | --- | --- |
| `func_8010C36C` | `st17/text_8010C36C.c` | shortened | `m` to `rot_matrix`, `v` to `rotated`, `obj` to `linked` | none (object kind unknown); view `St17SceneLink` (file-local) |
| `func_8010C6DC` | `st17/text_8010C36C.c` | kept | `k` to `level` | none (object kind unknown) |
| `func_8010C994` | `st17/text_8010C36C.c` | shortened | `h` to `block` | none (object kind unknown) |
| `func_801115A0` | `st1a/text_8010C530.c` | shortened | none | none (object kind unknown) |
| `func_80112DF0` | `st1a/text_8010C530.c` | shortened | none | none (object kind unknown) |
| `func_80111F40` | `st1a/text_8010C530.c` | rewritten (sibling `func_80117910`'s) | `rec` to `owner`, `arg1` to `script` | none (siblings unnamed) |
| `func_80111F60` | `st1a/text_8010C530.c` | rewritten (sibling `func_80117930`'s) | `rec` to `owner`, `arg1` to `script` | none (siblings unnamed) |

## m7-retry26c r1

| function | unit | comment | locals | new names |
| --- | --- | --- | --- | --- |
| `func_80100640` | `st11/text.c` | shortened to four lines (the long version narrated every store) | none (`h`, `obj`, `sub`, `entry18` kept, as in the st05 twin) | none (`func_` kept like st05 `func_8010A860`: the object kind is not known) |

## m7-retry27a r1

No new function names: the object kinds are not identified.

| function | unit | comment | locals | new names |
| --- | --- | --- | --- | --- |
| `func_8011C620` | `st1a/text_80117BCC.c` | shortened to 4 lines | `s` to `sub` | the file-local view `St1aRecTail` (fields `sub`, `flags`, `row`) |
| `func_8011F3E0` | `st1a/text_8011C870.c` | shortened to 3 lines | `h` to `header` | none |
## m7-rul28b r1

| function | unit | comment | locals | new names |
| --- | --- | --- | --- | --- |
| `Shl05_initialize_shot` (was `func_800D8928`) | `shl_05/text.c` | the two stacked comments become one short one (what it sets, the sound, the contact exit, the Q25 self-store) | none (`shot`, `direction`, `rotation`, `velocity`, `matrix` kept) | the function: the m7-solsw92 proposal, applied now that it is MATCHING |
## m7-padfields1 r1

| Function | Unit | Comment | Locals/parameters renamed | Names given |
| --- | --- | --- | --- | --- |
| `func_80107C38` | `ovl/st17/text_8010702C.c` | rewritten, short | `h` is `hdr`, `t` is `cursor`, `a` is `anim` | none |
| `func_80108B28` | `ovl/st17/text_8010702C.c` | rewritten, short | `blk` is `cursor_arg`, `init` is `cursor` | none |

## m7-macretry1 r1

| Function | Unit | Comment | Locals/parameters renamed | Names given |
| --- | --- | --- | --- | --- |
| `func_80115128` | `ovl/st06/text_801142A8.c` | rewritten, short | `v` is `mode` (u32: formlint PLAIN MATCH) | none |
| `func_80110CFC` | `ovl/st06/text_8010FF90.c` | rewritten, short | `hp` is `hit_points` | none |
| `func_8010A788` | `ovl/st03/text_8010A5D0.c` | rewritten, short | none (`anim`); the `(u8)` cast on fAC dropped (formlint PLAIN MATCH) | none |
| `func_8010C7E8` | `ovl/st03/text_8010BB0C.c` | rewritten, short | none (`anim`) | none |
| `func_8010D268` | `ovl/st03/text_8010CD68.c` | rewritten, short | none | none |
| `func_8010DAE8` | `ovl/st03/text_8010CD68.c` | rewritten, short | none (`anim`) | none |
| `func_8010A670` | `ovl/st0d/text_80104C9C.c` | kept (already short; FUNCTIONAL note dropped) | none (`child`) | none |

## m7-retry25f r1

| Function | Unit | Comment | Locals/parameters renamed | Names given |
| --- | --- | --- | --- | --- |
| `func_80107970` | `ovl/st17/text_8010702C.c` | rewritten, short | `r` is `obj` | none |
| `func_80116A2C` | `ovl/st05/text_80113E6C.c` | rewritten, short (proposed name `Stg_init_support_choice_actor` kept in it) | none (`rec`, `support`) | none; new file-local view `St05SupportArea` |
| `Stg_obj_init_links` | `ovl/st1d/text.c` | rewritten, short | none (`scale`, `link_a`, `links`) | already named; new file-local view `St1dLinks` |
| `func_80105794` | `ovl/st0c/text.c` | rewritten, short | `h` is `height` | none |
| `func_80101D04` | `ovl/st0c/text.c` | rewritten, short | `h` is `hdr` | none |
| `func_8010BA38` | `ovl/st03/text_8010B444.c` | rewritten, short | `h` is `height` | none |
| `func_80107700` | `ovl/st0a/text_80103168.c` | rewritten, short | `h` is `height` | none |
| `func_80104030` | `ovl/st0a/text_80103168.c` | rewritten, short | `h` is `hdr`, `tabval` is `entry28` | none; new file-local view `St0aTail35C` |
| `func_801054B8` | `ovl/st10/text.c` | rewritten, short | `h` is `height` | none |
| `func_80104D84` | `ovl/st10/text.c` | rewritten, short | none (`obj`, `sub`, `fix`) | none |
| `func_80101384` | `ovl/st10/text.c` | rewritten, short | `h` is `hdr` | none |
| `func_801054B0` | `ovl/st04/text.c` | rewritten, short | none (`obj`, `sub`, `fix`) | none |

None is renamed: each is an init or step of a stage object whose kind the code does not show, so a `Subsys_verb_noun` name would be a guess.

## m7-rul29a r2

| Function | File | Comment | Locals | Names |
|---|---|---|---|---|
| `Stg_kind_actor_init` (was `func_80104A08`) | `ovl/st00/text_80102C9C.c` | kept (4 lines); `D_80098844[0][f02]` now `D_80098844[f02]` (the scalar) | none (`actor`, `hit_points`, `effect`) | function renamed (symbols file, 5 st00 prototypes); globals unchanged |
| `Stg_kind_actor_init` (was `func_801088B0`) | `ovl/st09/text_801059D4.c` | kept (4 lines); same `[0]` fix | none (`obj`, `actor`, `hit_points`, `effect`) | function renamed (symbols file); globals unchanged |

The F360 family (st0a `func_8010AC9C`, st0c `func_80107C1C`, st10 `func_80107940`, st11 `func_80106558`) is FUNCTIONAL again (the
SVECTOR `pad` question in `docs/hard-m7-rul29a.md`), so it keeps `func_` and gets no row.

## m7-f15ca1 r1

| Function | Unit | Comment | Locals/parameters renamed | Names given |
| --- | --- | --- | --- | --- |
| `func_8010B8B0` | `ovl/st05/text_8010AECC.c` | rewritten, short | `dy` is `ground_offset` | none |
| `func_8010C70C` | `ovl/st14/text_80108290.c` | rewritten, short; NEEDED comment for the `rec->f02` rereads (22 lines) | `g` is `group`, `v` is `life` (as st14 `func_80105FC4`) | none; file-local view `StgGrp350` comment says what +4 covers |
| `func_80100FF0` | `ovl/st15/text.c` | rewritten, short (the st18 `func_80101644` wording) | none (`rec`, `scale`) | none |
| `func_801078F0` | `ovl/st17/text_8010702C.c` | rewritten, short | none (`obj`) | none |
| `func_80108864` | `ovl/st17/text_8010702C.c` | rewritten, short | `h` is `hdr` | none |
| `func_80108998` | `ovl/st17/text_8010702C.c` | rewritten, short | `h` is `hdr` | none |
| `func_8010C014` | `ovl/st17/text_80109334.c` | rewritten, short | none (`obj`, `unused_1`, `sub`) | none |
| `func_80104BA8` | `ovl/st04/text.c` | rewritten, short | none (`obj`, `sub`, `unused_fix`) | none; new file-local view `St04Sub368` |
| `func_80105408` | `ovl/st1b/text_801022D4.c` | rewritten, short | `h` is `height` | none |
| `func_801045E4` | `ovl/st12/text_801018E8.c` | rewritten, short | `h` is `height` | none |

None is renamed: each is an init or a mode of a stage object whose kind the code does not show, so a `Subsys_verb_noun` name
would be a guess. `StgRec` +0x52 is now the field `f52` (struct commit of this task, not a naming row).

## m7-rul31a r1

| Function | Unit | Comment | Locals/parameters renamed | Names given |
| --- | --- | --- | --- | --- |
| `func_80106478` | `ovl/st0c/text_80105868.c` | rewritten, short (the stage test as one halfword) | `heightRaw` is `height` | none |
| `func_801094F8` | `ovl/st0a/text_80108794.c` | kept (points at st0c `func_80106478`) | `heightRaw` is `height` | none |
| `func_80104DB4` | `ovl/st11/text_801041A4.c` | kept (points at st0c `func_80106478`) | `heightRaw` is `height` | none |
| `func_8010619C` | `ovl/st10/text_8010558C.c` | rewritten, short (already MATCHING; its u16 `Game_stage` view went) | `heightRaw` is `height` | none |
| `func_801010D4` | `ovl/st16/text_80100F68.c` | one line: `f0E`/`f0F` read as one halfword | none (`obj`) | none |
| `func_8010AC9C` | `ovl/st0a/text_80108794.c` | rewritten, short (one wording for the four) | none (`r`, `height`) | none |
| `func_80107C1C` | `ovl/st0c/text_80105868.c` | rewritten, short | none | none |
| `func_80107940` | `ovl/st10/text_8010558C.c` | rewritten, short | none (`record`, `r`, `height`) | none |
| `func_80106558` | `ovl/st11/text_801041A4.c` | rewritten, short | none (`record`, `r`, `height`) | none |

None is renamed: each is an init of a stage object whose kind the code does not show. `StgRec` +0x36A is now the two byte
fields `f36A` (a flag byte; st04/st05 keep a `rand()` seed halfword over both) and `f36B` (a counter byte): struct commit of
this task, not a naming row.

## m7-f15ca2 r1

| Function | Unit | Comment | Locals/parameters renamed | Names given |
| --- | --- | --- | --- | --- |
| `func_80110C64` | `ovl/st05/text_80110214.c` | rewritten, short (the st1b `func_80105408` wording) | `h` is `height` | none |
| `func_8010C5C4` | `ovl/st06/text_80107B94.c` | rewritten, short (the st1b `func_80105408` wording) | `h` is `height` | none |
| `func_801040D0` | `ovl/st11/text.c` | rewritten, short (the st1b `func_80105408` wording) | `h` is `height` | none |

None is renamed: like the m7-f15ca1 rows, each is the init of a stage object whose kind the code does not show.

## m7-cgen1a r2

`func_8005BFC0` went MATCHING, so its proposed name is now its name. Its callers' data keep their names (what they count is not read).

| function | unit | comment | locals | new names |
| --- | --- | --- | --- | --- |
| `Timer_write_glyphs` (was `func_8005BFC0`) | `main/game_800485E4.c` | 3 lines: the five glyph positions and what each digit is | `frames`, `out`, `idx` (already readable) | the function |

## m7-cgen1c r1

st14 `func_80105578` went MATCHING (codegen census retry). Its naming pass: a short comment, the six halfwords at +0x2C named as the
file-local view `St14Motion` (seeded by `func_801053F0`), locals already readable. **Not renamed**: what the effect is (which stage object
spawns it) is not known, so `func_` stays.

| function | unit | comment | locals | new names |
| --- | --- | --- | --- | --- |
| `func_80105578` | `st14/text_801011D4.c` | new (3 lines) + NEEDED figures | kept | none |

## m7-h1hdr1 r2

st00 `func_801078B8` went MATCHING (the +0x107 store is now the H1 field `f107`). Its naming pass: one comment line names the slot flag;
the locals (`grp`, `child`, `life`, `height`) were already readable. **Not renamed**: like the m7-f15ca2 rows, it is the set-up of a stage
object whose kind the code does not show.

| Function | Unit | Comment | Locals/parameters renamed | Names given |
| --- | --- | --- | --- | --- |
| `func_801078B8` | `ovl/st00/text_80106B10.c` | kept, one line added (`f107 = -1` in the f03 branch) | none (`obj`, `grp`, `child`, `life`, `height`) | none |

## m7-padb2 r1

st09 `func_8010FD88` went MATCHING (the +0x107 store is now the H1 field `f107`, st00 `func_801078B8`'s form). Its naming pass: the
twin's comment, and the child local `c` is `child` as in the twin. **Not renamed**: the set-up of a stage object whose kind the code does
not show (the `docs/naming.md` row for both twins stays "kept"). The st05 `text_801060D4.c` and st0e `text.c` cast sites became the H1
fields (names only, no naming row needed).

| Function | Unit | Comment | Locals/parameters renamed | Names given |
| --- | --- | --- | --- | --- |
| `func_8010FD88` | `ovl/st09/text_8010A13C.c` | new (the st00 twin's 4 lines) | `c` -> `child` | none |

## m7-rul111c r1

Eleven functions went MATCHING under the 2026-11-11 rulings (D7 R1, D7 R2, small Q5). Their naming pass: short comments (each
family copy names its twin), readable locals. **Not renamed**: all are steps or set-ups of stage objects whose kind the code
does not show.

| Function | Unit | Comment | Locals/parameters renamed | Names given |
| --- | --- | --- | --- | --- |
| `func_80100CA0` | `ovl/st13/text.c` | kept, twin line added | `res` -> `val` (also the handler index); `chase` (the +0x4E0 sub-record) new | none |
| `func_80116874` | `ovl/st1a/text_80113460.c` | rewritten as the st13 twin's (4 lines) | `sub` -> `chase`; `val` new | none |
| `func_8010A68C` | `ovl/st09/text_8010A13C.c` | new (the st1d twin's 3 lines + twin note) | `s2` -> `grp` (StgHalves308); parameter `h` kept (u8 *, its table) | none |
| `func_80113788` | `ovl/st1d/text_80113238.c` | kept, twin note added | `grp` (StgHalves308) new | none |
| `func_8011661C` | `ovl/st09/text_80115014.c` | kept, twin note added | `sub` -> `cc` (StgSubCC); `angle` new | none |
| `func_8010405C` | `ovl/st13/text.c` | FUNCTIONAL line dropped, twin note added | parameter `actor` -> `r` (the twin's); `cc` new | none |
| `func_8010BED8` | `ovl/st09/text_8010A13C.c` | kept | `sub` -> `tail` (StgTail348) | none |
| `func_8010E94C` | `ovl/st09/text_8010A13C.c` | kept | none (`sub`, `res`, `next`, `pl`) | none |
| `func_801090AC` | `ovl/st05/text_801060D4.c` | kept | none (`record`, `sub`, `turn_step`) | none |
| `func_80101218` | `ovl/st11/text.c` | rewritten (4 lines), names the st06 twin | `d` -> `ground`, `st` -> `state`, `v` -> `target`; `y` new | none |
| `func_80111330` | `ovl/st14/text_8010CB98.c` | the st03 twin's (lane3 387c45973) | `h` -> `ground_height`; `y`, `t`, `d`, `lim`, `pad` dropped | none |
## m7-cgen1b r1

| function | unit | comment | locals | new names |
| --- | --- | --- | --- | --- |
| `func_80039A60` | `main/game_80037534.c` | 3 lines | none | field `CameraWork.follow_state` (+5) |

## m7-regperm1 r1

| function | unit | comment | locals | new names |
| --- | --- | --- | --- | --- |
| `Pool_free_or_shift` (was `func_8002F420`) | `main/game_8002D004.c` | shortened to 4 lines | parameters `id` to `pools`, `v` to `offset`; pointers `rec02` .. `rec100` | the function |

## m7-q34type1 r1

| function | unit | comment | locals | new names |
| --- | --- | --- | --- | --- |
| `func_8003B5B4` (`Stage_choice_setup` proposed) | `main/game_8003B5B4.c` | shortened to 4 lines | `sel` to `state`, `ans` to `answer`; the two `stage_byte` pointers (the inner one shadowed the outer) to `units5_byte` / `units6_byte` | none (proposed only: `config/symbols.us.main.txt` is changed on farmhits) |

## m7-q34type1 r2
- `GameWork` (new type, `include/scene.h`): Game_work's typed view with `f28`..`f3C`, `stage` (+0x50, the `Game_stage` name) and `f66` / `f67`.
- `func_8003B5B4`: the locals `units5_byte`, `units6_byte` and `record_offset` are gone (fields and the IDX record index `i` replace them).

## m7-sma1 r1

The six F552 copies (st03 `func_80108EC0`, st04 `func_80103498`, st05 `func_8010E73C`, st06 `func_8010A684`, st08 `func_80103ED0`,
st12 `func_80102E44`) and st0a `func_8010BECC` went MATCHING. Naming pass: the F552 copies' 3-line comment names their 12 MATCHING
siblings; three locals renamed (the box test is `|pos - home| < size / 2`, so f14 / f16 are the box's full width and depth, and the
`StgSubBox` comment in the six files now says so instead of "half-sizes"). `func_8010BECC`'s comment and locals were already readable.
**Not renamed**: like their 12 siblings, the F552 copies are the idle choice of an enemy whose kind the code does not show, and
`func_8010BECC` is the set-up of a stage object of unknown kind.

| Function | Unit | Comment | Locals/parameters renamed | Names given |
| --- | --- | --- | --- | --- |
| F552 ×6 (above) | st03 `text_801048E0`, st04 `text`, st05 `text_8010C8A0`, st06 `text_80107B94`, st08 `text_80102498`, st12 `text_801018E8` | kept (3 lines: names st0a `func_80105D54`); `StgSubBox` comment: width / depth | `wait` → `pause_row`, `hx` → `box_w`, `hz` → `box_d` | none |
| `func_8010BECC` | st0a `text_80108794` | kept (4 lines) | none (`blk`, `slot`, `i`, `shade`, `base_shade`, `bright`) | none |
## m7-rul111a r1

The st0a (0x80108334) and st17 (0x80101A14) `Stg_rowtab_create` copies now match under Carry Q1 (user 2026-11-11).
The existing function name describes their row-table allocation and initialization. Keep their existing long comments, parameter names,
and readable counters; rename local `row_ptr` to `row_entries` in both family copies to identify the group of eight 16-byte entries.
The owner byte remains `f01`: this function only copies it and does not establish its wider meaning. No global or member rename is justified.

## m7-rul111g r1 st0a

`func_80109364` keeps its name: the packet primitive and effect identity are unknown.
Parameters `s`/`base` become `spark`/`color`; locals `t`/`t1f` become `table_value`/`last_value`.
The existing behavior comment stays; the added sentence explains the retained names.
The carry Q1 store form stays unchanged, and the f8 cast records its measured 1-line need.

## m7-rul111g r1 st18

`func_80101A40` keeps its name because the effect identity is unknown, as its existing comment says.
Parameter `r` becomes `rec`; `position` already names the stack coordinates honestly.
The existing behavior comment and carry Q1 form stay. No globals or fields are renamed.

## m7-rul111g r1 st1a

`func_80101AC0` keeps its address name because the owning stage object is unidentified.
The existing behavior comment stays, with one sentence explaining the retained name.
`rec`, `effect`, and `linked_record` already name their roles; no body, global, or field rename is needed.

## m7-rul111h r1

Carry Q1 promotions keep their address names because the owning actor/effect identities are unproven.
The original behavior comments and field/global names remain.

- `st17 func_80102A44`: `h` to `entry`, `p` to `spark`, `id` to `table_value`.
- `st1b func_8010C3EC`: `h` to `header`, `obj` to `rec`.
- `st00 func_8010388C`: `s` to `group`, `v` to `movement`, `r` to `probe`, `t` to `countdown`, `tab` to `steps`.
- `st0b func_8010B6D8`: `h` to `group_words`, `grp` to `group`.
- `st0b func_8010D118`: `h` to `group_words`, `grp` to `group`.
- `st0b func_8011285C`: `pl` to `player`, `a1` to `event_id`, `s1` to `sequence_id`, `a0` to `flag_id`, `col` to `camera_address`, `c` to `camera_entry`, `sub` to `unused`.

`kind_x4`, `kind_x16`, `color`, `packet`, and `rec` already describe their roles. No shared symbol rename is proposed.

Final linked formlint evidence for st0b `func_8010B6D8`: caching the three `f0E` reads differs by 9 listing lines, 508 to 496 B. The NEEDED comment records these figures.
## m7-rul111a r1

## m7-rul111d r1

Ten functions went MATCHING under the 2026-11-11 rulings (frame R2, D7 R1, small Q5). Naming pass: each family got one short comment,
the same text in every copy (own callee names), naming its copies; st0b `func_801071D0`'s one-line comment became three. Locals: st00
`func_80107060`'s `arg` is `obj` (the table passes the record as `u8 *`), F303's `h` is `height` (func_80048E6C returns a height, as the
per-frame step `func_80106F9C` uses it). A new view type `StgArea308` (`include/ovl/stgrec.h`) names StgRec f308..f30E for F164.
**Not renamed**: each is an init, step or turn handler of a stage object whose kind the code does not show, so `func_` stays.

| Function | Unit | Comment | Locals/parameters renamed | Names given |
| --- | --- | --- | --- | --- |
| `func_801071D0` | st0b `text_80101270` | new (3 lines) | none (`rec`, `table_out`, `rowtab_args`, `table`, `i`) | none |
| F164 `func_80107060`, `func_801019DC`, `func_801087E0`, `func_8010D124` | st00 `text_80106B10`, st0e `text_8010148C`, st14 `text_80108290`, st1a `text_8010C530` | new (4 lines, one text) | st00 `arg` -> `obj` | none (view `StgArea308`) |
| F301 `func_80103710`, `func_8010A02C`, `func_8010965C` | st0e `text_8010148C`, st14 `text_80108290`, st1d `text_80105FB0` | new (4 lines, one text; st14 had none) | none (`rec`, `tail`) | none |
| F537 `func_80106898` | st0e `text_8010148C` | new (3 lines) | none (`actor`, `sub`, `turn`) | none |
| F303 `func_80106E9C` | st0e `text_8010148C` | new (4 lines) | `h` -> `height` | none |
## m7-rul111b r1

| function | unit | comment | locals | new names |
| --- | --- | --- | --- | --- |
| `func_800123FC` (`Frame_vsync_cb` proposed) | `main/game.c` | the FUNCTIONAL notes replaced by one line | none | none (proposed only: `config/symbols.us.main.txt` changed on master) |
| `func_8002D464` (`Effect_take_prim28` proposed) | `main/game_8002D004.c` | FUNCTIONAL note removed, 2 lines | `n` to `count` | none (proposed only) |
| `func_8002D4B8` (`Effect_take_prim20` proposed) | `main/game_8002D004.c` | FUNCTIONAL reference removed, 2 lines | `n` to `count` | none (proposed only) |
| `func_8002DDA0` | `main/game_8002D004.c` | 4 lines, with the carry Q2 reason | `t0` to `word1`; `t1` removed | none (kept) |

## m7-padb2 r1

st09 `func_8010FD88` went MATCHING (the +0x107 store is now the H1 field `f107`, st00 `func_801078B8`'s form). Its naming pass: the
twin's comment, and the child local `c` is `child` as in the twin. **Not renamed**: the set-up of a stage object whose kind the code does
not show (the `docs/naming.md` row for both twins stays "kept"). The st05 `text_801060D4.c` and st0e `text.c` cast sites became the H1
fields (names only, no naming row needed).

| Function | Unit | Comment | Locals/parameters renamed | Names given |
| --- | --- | --- | --- | --- |
| `func_8010FD88` | `ovl/st09/text_8010A13C.c` | new (the st00 twin's 4 lines) | `c` -> `child` | none |
## m7-mainr1 r1

| function | unit | comment | locals | new names |
| --- | --- | --- | --- | --- |
| `func_8003D6DC` | `main/game_8003BE40.c` | 3 lines, the FUNCTIONAL notes gone; the arms comment cites small Q3 | `a` / `b` to `turn_step` / `turn_limit`, `w` to `left`, `both` to `turn_buttons` | none (kept) |

## m7-rul111e r1

Seven functions went MATCHING under the 2026-11-11 ruling D7 R2 (a real member's own-type pointer, `StgSub *` = `&rec->sub`, used once
after a call). The st0a/st0c/st10 steering family got one short comment, the same text in each copy; st05 `func_8010CE38` (the same
step without the absolute height test, plus a sound on frames 0/8) keeps its proposed name in a shortened comment. **Not renamed**: each
is a scripted or steering step of a stage object whose kind the code does not show, so `func_` stays.

| Function | Unit | Comment | Locals/parameters renamed | Names given |
| --- | --- | --- | --- | --- |
| `func_8010AA28` | st03 `text_8010A5D0` | kept (3 lines) | `r` -> `rec` | none |
| `func_8010AB8C` | st03 `text_8010A5D0` | kept (4 lines; names `Sce_flag_test`) | none (`sub`, `turn`, `dx`, `dz`) | none |
| `func_8010CE38` | st05 `text_8010C8A0` | shortened (4 lines) | none (`tail`, `frame`, `collision_flags`, `result`, `pl`) | proposed `Stg_steer_with_ground_limit` kept |
| `func_801029CC`, `func_801028DC`, `func_80101F5C` | st0a `text`, st0c `text`, st10 `text` | new (3 lines, one text) | none (`tail`, `hit`, `height`, `pl`) | none |
| `func_8010EB74` | st1a `text_8010C530` | kept (4 lines) | `res` -> `verdict` | none |
## m7-rul111c r2

The F789 pair went back to FUNCTIONAL (review P1; `docs/hard-m7-rul111c.md`), so r1's count is now nine MATCHING. Their r1
locals are undone with the pre-r1 bodies; the r1 summary comments stay (each names its twin), plus a 3-line FUNCTIONAL note.

| Function | Unit | Comment | Locals/parameters renamed | Names given |
| --- | --- | --- | --- | --- |
| `func_80100CA0` | `ovl/st13/text.c` | r1 comment kept; FUNCTIONAL note (3 lines) | `val` -> `res` again; `chase` gone (pre-r1 body) | none |
| `func_80116874` | `ovl/st1a/text_80113460.c` | r1 comment kept; FUNCTIONAL note (3 lines) | `chase` -> `sub` again; `val` gone (pre-r1 body) | none |

## m7-rul111i r2

Thirteen promotions received a separate naming pass, grouped by overlay. Existing long comments were kept.
Unknown object kinds, family-wide symbols and field meanings keep their existing names; no shared header or symbol map changed.
The byte selector in st13 `func_80107340` was widened in a separate plain-form commit before naming.

| Function | Unit | Comment | Locals/parameters renamed | Names given |
| --- | --- | --- | --- | --- |
| `func_80109498` | `st0d/text_80104C9C` | short summary added; prior long comment kept | `uv` to `uv_left` | offset names kept where the object/table meaning is unknown |
| `func_80113C30` | `st00/text_80111718` | short summary added; prior long comment kept | existing role names kept | offset names kept where the object/table meaning is unknown |
| `func_801188E4` | `st06/text_80117290` | short summary added; prior long comment kept | `r` to `rec` | offset names kept where the object/table meaning is unknown |
| `Stg_rowtab_create` | `st0b/text_80101270` | short summary added; prior long comment kept | existing role names kept | offset names kept where the object/table meaning is unknown |
| `func_8010D908` | `st17/text_8010C36C` | short summary added; prior long comment kept | `base` to `base_y`, `sel` to `selection` | offset names kept where the object/table meaning is unknown |
| `func_8010C64C` | `st13/text_80104F90` | short summary added; prior long comment kept | `r` to `source_move`, `m` to `new_move` | offset names kept where the object/table meaning is unknown |
| `func_80107340` | `st13/text_80104F90` | short summary added; prior long comment kept | `k` to `flag_choice` | offset names kept where the object/table meaning is unknown |
| `Stg_obj_init_child` | `st13/text_80104F90` | short summary added; prior long comment kept | `word_2c` to `timer` | offset names kept where the object/table meaning is unknown |
| `func_80107640` | `st13/text_80104F90` | short summary added; prior long comment kept | `h` to `header`, `flag` to `scene_flag` | offset names kept where the object/table meaning is unknown |
| `func_8010F4A0` | `st13/text_80104F90` | short summary added; prior long comment kept | `res` to `result` | offset names kept where the object/table meaning is unknown |
| `func_8010C0DC` | `st13/text_80104F90` | short summary added; prior long comment kept | `r` to `rec` | offset names kept where the object/table meaning is unknown |
| `func_801206A0` | `st1a/text_8011C870` | short summary added; prior long comment kept | existing role names kept | offset names kept where the object/table meaning is unknown |
| `func_801244DC` | `st05/text_8011A194` | short summary added; prior long comment kept | existing role names kept | offset names kept where the object/table meaning is unknown |
## m7-smb1 r1

st15 `func_80101DF8` and st1a `func_80119320` went MATCHING (smstudy1 batch B, P1: the pair macros replace the cast stores). Their naming
pass: short comments, readable locals. **Not renamed**: neither object kind is known (st15's is the Y-spinning object `func_80101FA4`,
st1a's a foe with a HUD row and hit-point thresholds), so `func_` stays; `D_8009884C` and `D_80139738` keep their names too.

| function | unit | comment | locals | new names |
| --- | --- | --- | --- | --- |
| `func_80101DF8` | `st15/text.c` | rewritten (3 lines) | kept (`rec`, `i`, `bright`) | none |
| `func_80119320` | `st1a/text_80117BCC.c` | rewritten (4 lines) + NEEDED figures kept | `s` → `blk`, `e` → `effect`, `hp` → `hit_points` | none |

## m7-rul111f r1

D7 R2 B4 and small Q5 F303: seven promotions. Function, global and member names stay: the object kinds and the unresolved callee meanings do not support further names. The st0e/st14 pairs share comments and local names, retaining their existing table argument types.

| function | unit | comment | locals | new names |
| --- | --- | --- | --- | --- |
| `func_8010B6D0` | `st0e/text_80109094.c` | 2 lines + D7 R2 address | `p` → `scale_word`, `k` → `variant` | none |
| `func_80103810` | `st14/text_801011D4.c` | same as family | same as family | none |
| `Stg_obj_init_child` | `st0e/text_80109094.c` | 3 lines + D7 R2 address | `word_2c` → `scale_word` | none |
| `Stg_obj_init_child` | `st14/text_801011D4.c` | same as family | same as family | none |
| `func_8010B9D0` | `st0e/text_80109094.c` | 3 lines + D7 R2 address + NEEDED figures | `anchor` → `marker_pos`, `flag` → `scene_flag`, `pl` → `player`, `timer` → `scale_word` | none |
| `func_80103B10` | `st14/text_801011D4.c` | same as family | `flag` → `scene_flag`, `pl` → `player`, `timer` → `scale_word`, `h` → `rec_raw` | none |
| `func_80112348` | `st03/text_80111524.c` | 2 lines + Q5 + NEEDED figures | `r` → `rec`, `h` → `ground_height` | none |

## m7-remb1f r1 st0d naming (2026-11-11)

`func_80104C9C`: register locals become `player`, `sound_id`, `set_flag_id`, `test_flag_id` and `camera_entry`. The long behaviour comment is preserved with those token names. `func_8010A670` already uses `rec` and `child`; both function names and their unknown globals/fields remain until actor identity is established. No member spelling or body form changes.

## m7-remb1f r1 st05 naming (2026-11-11)

`func_8012916C`: `parent` and `child` describe the two records. The existing long behaviour comment and every member spelling are preserved. The public symbol and unknown field names stay pending actor identification; body forms are unchanged.

## m7-remb3 r1

Separate naming passes retain offset function names where object roles remain unknown.

| Function | Unit | Comment | Locals/parameters renamed | Names given |
| --- | --- | --- | --- | --- |
| `func_801131DC` | `st1a/text_8010C530` | short summary added; prior long comment kept | `r1` to `scene_record`, `v` to `scene_event` | offset name kept; unknown object and scene events |
| `Stg_reset_linked_records` (was `func_80100D84`) | `st1e/text` | prior FUNCTIONAL proposal replaced by three-line summary | existing `rec`, `child`, `child_address`, `translation` and x/y/z kept | adopts existing proposed function name; actor roles remain unknown |
## m7-remb5f r1 st03 naming (2026-11-11)

`func_8010641C` becomes `Stg_turn_relative_to_player` through tools/rename.py. Locals `rec`, `sub`, `turn` already describe their roles. The helper uses the real coordinate fields; the early sub address cites every R2 condition. The player pointer and unknown actor fields retain their existing shared names. Unqualified historical mentions listed by rename.py remain history; qualified consumers moved. The fixture registry removal is completed in this commit.

## m7-remb5f r1 st04 naming (2026-11-11)

`func_8010967C`: Allocates and links a companion, copies the parent pose and initializes its matrix. The actor kind and dispatch role are unidentified; function and shared field names stay. Locals `rec` to `parent`. Existing long behaviour comments and member spellings are preserved. No body form or declaration type changes.

## m7-remb5f r1 st05 naming (2026-11-11)

`func_80111CEC`: Initializes the +0x328 object state from its near-object entry, places it on the ground and creates its companion. The object kind and motion table remain unidentified; function and shared field names stay. Locals `comp` to `companion`, `ent` to `entry`. Existing long behaviour comments and member spellings are preserved. No body form or declaration type changes.
The renamed entry exposes the existing byte-view chase call to extentlint; its comment records the actual 0x10-byte extent at sub+0x24..0x33. The call and types are unchanged.

## m7-remb5f r1 st08 naming (2026-11-11)

`func_8010683C`: Initializes motion and sub-state fields, grounds the record and installs D_80113AE8. The actor kind and table identity remain unidentified; function, global and shared field names stay. Locals `r` to `rec`, `h` to `ground_height`. Existing long behaviour comments and member spellings are preserved. No body form or declaration type changes.

## m7-remb5f r1 st03 comment preservation (2026-11-11)

The remb5f pass restored the original long turn-step summary above `Stg_turn_relative_to_player` alongside the short naming summary. The m7-remh0 r1 review fix supersedes that arrangement with one short behaviour comment, and also removes duplicate summaries on st05 `func_80111CEC` and st08 `func_8010683C`.

## m7-remh0 r1 st09 naming (2026-11-11)

`func_80111218` becomes `Stg_turn_to_box_midpoint` through the symbol and consumer rename; `r`, `fl`, `pl` become `rec`, `turn_state`, `player`. Existing behaviour/codegen comments and body forms are preserved. The box table identities remain unknown.

## m7-remh0 r1 st0d naming (2026-11-11)

`func_8010390C` becomes `Stg_step_scene_animation` through symbols, declarations, callers and the existing fixture wrapper/double configuration. `v`, `p`, `sel` become `fixed_step`, `position_step`, `scene_tick`. The single summary describes behaviour; body forms and declaration types stay. Script and actor identities remain unknown.

## m7-remh0 r1 st0f naming (2026-11-11)

`func_80103A74` becomes `Stg_step_player_turn_sequence` through the symbols and definition. `pl` becomes `player`. The existing behaviour summary, R1 evidence and signed-load comment remain; body forms, declaration types and shared field spellings stay.

## m7-remh0b r1 row 113 naming (2026-11-11)

`func_801055A4` becomes `Stg_init_paired_mover`; `rec` and `sub` become `object` and `motion_state`. The three-line behaviour comment stays. Field meanings and actor identity remain unknown. Historical task rows retain the old identifier as provenance.

## m7-remh0b r1 row 115 naming (2026-11-11)

`Stg_init_inward_slide`: `rec` to `object`, `sub` to `slide_state`, `child` to `helper`, `x0` to `initial_fixed_x`, `y0` to `initial_fixed_y`, `z0` to `initial_fixed_z`, `x1` to `placed_fixed_x`, `y1` to `placed_fixed_y`, `z1` to `placed_fixed_z`. The short behaviour comment and codegen evidence remain; declaration types, field tokens and body forms stay. Actor identity and undecoded global names remain unknown.

## m7-remh0b r1 row 32 naming (2026-11-11)

`Stg_init_fixed_position_object`: `rec` to `object`, `m` to `motion`. The short behaviour comment and codegen evidence remain; declaration types, field tokens and body forms stay. Actor identity and undecoded global names remain unknown.

## m7-remh0b r1 row 118 naming (2026-11-11)

`Stg_init_animated_object`: `rec` to `object`, `tail` to `animation_state`. The short behaviour comment and codegen evidence remain; declaration types, field tokens and body forms stay. Actor identity and undecoded global names remain unknown.

## m7-stageenum1 r1 naming (2026-11-14)

`include/stage_id.h`: `enum StageId`, 31 stage names from `docs/stages.md`'s verified save labels, and `STAGE_AREA(stage, area)`
for the stage+area halfword. The stage byte's literal tests in main, the overlays and `src/pc/selftest` use them (about 300 sites with
the comments that quote them); `config/overlays.us.yaml` carries each stage unit's `name:`; each stage overlay's `text.c` starts with a
header line. The names chosen for the shared save labels are listed in `docs/naming.md`, "Where names live". Ids, folders, files and
symbols are unchanged.

## m7-retry28b r1

| function | file | name | locals / parameters | globals / fields |
|---|---|---|---|---|
| `func_80104FE4` | `ovl/st1b/text_801022D4.c` | none (step 0 of D_8010E6EC; what the record is, is not known) | `sub_words` -> `group` (the table's `St1bGroupFn` passes `&obj->f328`); the step-1 / step-2 siblings `func_80105078`, `func_801050E8` take `group` / `unused_group` the same way | none |

## m7-retry29a r1

| function | file | name | locals / parameters | globals / fields |
|---|---|---|---|---|
| `func_8005C9BC` | `main/game_800485E4.c` | none (the HUD life gauge draw; the HUD record kinds are not all read, so the `func_` name stays) | `blk` -> `block`, `lo` -> `low_y`, `rest` -> `remainder` | none |

## m7-fakematch3 r1

| function | file | name | locals / parameters | globals / fields |
|---|---|---|---|---|
| `func_80121770` | `ovl/st05/text_8011A194.c` | none (the ground-slope pitch tilt; the object kind is not known, so the `func_` name stays) | kept (`rec`, `step`, `probe`, `dir_bits`, `h_back`, `h_fwd`, `speed`); the s16 widths of `dir_bits` / `h_back` / `h_fwd` get their formlint figures; `probe[3]` gets the unwritten-pad comment | none |
| `func_8010A418` | `ovl/st08/text_801077AC.c` | none (st08 copy of the above) | as st05 | none |
## m7-retry31a r1

| function | file | name | locals / parameters | globals / fields |
|---|---|---|---|---|
| `func_8001A968` | `main/game_80017618.c` | `Sound_command_start_voices` (entry 2 of the handler table `D_80082C64`, kind-2 sound commands) | `n` -> `extra` (the count of further voices); `sreq`, `cmd`, `slot`, `tone`, `voice`, `vab` kept | none renamed: `D_8008241C` (the command table), `D_800C1CC8` (bank slots) and `D_80082C64` have other users whose meaning is not settled |

## m7-retry34a r1

| function | file | name | locals / parameters | globals / fields |
|---|---|---|---|---|
| `func_8011DE74` | `ovl/st05/text_8011A194.c` | none (the set-up step of an st05 stage object whose kind is not known, so the `func_` name stays) | `t` -> `ground` (the func_80048E6C height), `i` -> `slot` (the D_8009F108 pool index, s16 as the asm narrows it); `obj` kept | none renamed (`D_8013807C`, `D_80138088`, `D_80131A70`, `D_80131B04` have no known role); comment shortened to 4 lines |
| `func_8003B4BC` | `main/game_80037534.c` | `Stage_choice_increment` (proposed in m7-solsw2) | kept (`stage`, `record`, `group`, `row`, `choice`); `word` / `shift` dropped in the match | none |
| `func_8003B540` | `main/game_80037534.c` | `Stage_choice_set` (proposed in m7-solsw2) | kept (`stage` holds the group after its first use: the comment says so; `record`, `state`, `row`); `word` / `shift` dropped in the match | none |
| `func_80046A0C` | `main/game_80043F34.c` | `Stage_effect_pickup_test` | kept (`rec`, `table`, `pos`, `kind_row`, `entry`, `dx`, `reach`, `rise`); `twice` / `base` / `row16` dropped in the match, `amounts` (the row of the amount table) new | none (`D_80097EEC`, `D_8008A678`, `D_8008A680`, `D_800C1B6B` keep their names) |

## m7-retry36b r1

| Address | Name | Kind | Evidence |
|---|---|---|---|
| `main 0x8005DE28` | `Map_stage_marker_draw` (was `func_8005DE28`) | func | Draws the map marker and its frame after the near-cell update. It reads the current stage's map origin and the player's position to calculate the cell offsets. |
| `StageRow +0x08 / +0x0A` | `origin_x` / `origin_y` | fields | The marker and near-cell update subtract the signed halfwords from the corresponding player coordinates to get stage-relative map coordinates. |

## m7-retrolint5fix r1

Retry36d matched two camera starts in `game_80037534.c`. Name the home-position entry `Camera_start_player` and
the current-setup entry `Camera_reset_behind_player`. Both already have comments and readable locals. The existing PC
equivalence tests follow the names.

## m7-names54 r1

Naming pass on st0e and st1a. The st0e movement handler `func_80105414` gained a short comment.
The 272 B st0e `func_8010381C` takes the master family name `Stg_state_tint_step` from st13.
It runs the handler indexed by `state` and updates the packed tint and its countdown for kind 2.
The symbol address stays `0x8010381C`. Splat regenerates the pointer at `0x8011030C`.

### Applied locals and parameters

| Overlay | Function | Identifiers |
|---|---|---|
| st0e | `func_80105414` | `h` → `record_bytes` |
| st0e | `func_801031F0` | `temp_s1` → `colour_bytes` |
| st0e | `func_80104518` | `temp_v0` → `vertical_speed` |
| st0e | `func_801048F8` | `temp_v0` → `effect` |
| st0e | `func_80105344` | `temp_v0` → `remaining` |
| st0e | `func_801055F8` | `temp_v0` → `effect` |
| st0e | `func_801057C4` | `arg0` → `record_bytes` |
| st0e | `func_801059A8` | `sp10` → `matrix_scale` |
| st0e | `func_80106630` | `temp_v1` → `current_f54` |
| st0e | `func_80106A08` | `temp_v0` → `turn_step` |
| st0e | `func_80106E54` | `arg0` → `record_bytes` |
| st0e | `func_80106E78` | `arg0` → `record_bytes` |
| st0e | `func_80106E9C` | `arg1` → `unused` |
| st0e | `func_8010753C` | `arg1` → `unused` |
| st0e | `func_8010764C` | `arg1` → `unused` |
| st0e | `func_801078A8` | `sp10` → `matrix_scale` |
| st0e | `func_80107B94` | `arg0` → `record_bytes` |
| st0e | `func_80108448` | `sp18` → `probe_pos` |
| st0e | `func_80108540` | `temp_v0` → `next_angle` |
| st0e | `func_80108694` | `sp28` → `matrix_scale` |
| st0e | `func_80108980` | `temp_v0` → `remaining` |
| st0e | `func_80108CB4` | `arg0` → `rec` |
| st1a | `func_80110E20` | `temp_v0` → `turn_step` |

### Deferred names

- st0e `func_8010D944` shares the 148 B fade-step body with st0b `Stg_effect_fade_step`. Lane3 changes the st0b member’s file.
- st1a `func_8010BEA8` shares the 168 B front-box test with st05 `Stg_player_in_front_box`. Lane3 changes the st0b member’s file.
- st1a `func_80102438` / `func_80102470` and `func_801039DC` / `func_80103A14` share the selector shape with the named pair in `text_80105278.c`.
  Each pair writes different cursor globals and reads different tables. The existing pair names do not identify the other pairs.
- st1a `func_801130D0` remains a proposal for `Stg_text_advance_cursor`. It advances the scrolling-text cursor and updates the displayed byte.
  Formlint found that widening the existing `c` local matches, which would require a body edit.

The report lists the inherited form findings behind the remaining local-name proposals.

## m7-formfix1 r1

Applied the local and parameter names deferred by m7-names54 r1 after clearing its form findings.

### st0e

| Overlay | Function | Identifiers |
|---|---|---|
| st0e | `func_80101BAC` | `temp_v0` → `remaining` |
| st0e | `func_80102064` | `arg0` → `rec`, `temp_v0` → `saved_x`, `temp_v1` → `saved_y_or_colour`, `temp_a1` → `saved_z`, `temp_a2` → `saved_word` |
| st0e | `func_8010254C` | `arg0` → `rec`, `temp_s1` → `colour_bytes`, `temp_s2` → `actor_tail` |

### st1a

| Overlay | Function | Identifiers |
|---|---|---|
| st1a | `func_8010BE58` | `arg1` → `mode` |
| st1a | `func_8010C254` | `arg1` → `words`, `var_a1` → `next_value` |
| st1a | `func_8010C8A0` | `temp_v0` → `countdown`, `temp_v0_2` → `remaining`, `var_a0` → `next_mode` |
| st1a | `func_8010D5B4` | `arg0` → `dst`, `arg1` → `angle`, `arg2` → `pz`, `arg3` → `py`, `arg4` → `px`, `var_a0` → `rot`, `var_s1` → `vx`, `var_s2` → `vz` |
| st1a | `func_8010DC90` | `arg0` → `rec`, `temp_s0` → `actor_pos`, `temp_v0` → `heading_result` |
| st1a | `func_8010E13C` | `var_a1` → `play_sound`, `temp_v0` → `remaining`, `temp_v1` → `anim_frame`, `temp_v2` → `previous_state`, `temp_v3` → `kind_byte` |
| st1a | `func_8010E21C` | `var_a0` → `play_sound`, `var_s1` → `advance_state`, `temp_v0` → `remaining`, `temp_v1` → `anim_frame`, `temp_v2` → `previous_state`, `temp_v3` → `kind_byte`, `temp_s2` → `tail` |
| st1a | `func_8010E390` | `temp_v0` → `remaining` |
| st1a | `func_8010ED2C` | `temp_v0` → `turn_step` |
| st1a | `func_8010EDBC` | `temp_v0` → `turn_step`, `temp_v0_2` → `signed_step`, `temp_v1` → `anim_frame` |
| st1a | `func_8010EE8C` | `temp_v0` → `spawned` |
| st1a | `func_8010EFFC` | `temp_v0` → `step_result` |
| st1a | `func_8010F0D8` | `temp_v0` → `remaining` |
| st1a | `func_8010F5C8` | `temp_v0` → `step_result` |
| st1a | `func_80110CF4` | `temp_v1` → `choice_bits` |
| st1a | `func_801120E4` | `temp_v1` → `fixed_y` |
| st1a | `func_801130D0` → `Stg_text_advance_cursor` | `arg1` → `cursor` |

## m7-names55 r1

Naming pass over finished st06 and st05 functions. The st03 copy at `0x8010641C`
attests `Stg_turn_relative_to_player` for the identical 236-byte st05 copy at
`0x801090AC`. Both use the player and object positions to update the heading.
The 168-byte st06 front-box copy waits for the st0b and st1a family files to clear.

| Overlay | Function | Local and parameter names |
| --- | --- | --- |
| st06 | `func_80119C8C` | `sp10` → `slot_values` |
| st06 | `func_8011D82C` | `sp10` → `unused_frame_words` |
| st06 | `func_8011F688` | `sp10` → `scale_words` |
| st06 | `func_80111264` | `sp10` → `rotated_offset` |
| st05 | `func_801143D8`, `func_801144D4` | `arg0` → `rec`, `temp_s1` → `state_block`, `temp_v0` → `block_timer`, `temp_v0_2` → `record_timer`, `var_v0` → `updated_flags` |
| st05 | `func_80116B70` | `arg0` → `rec`, `temp_a1` → `animation` |
| st05 | `func_80124E88` | `arg0` → `rec`, `temp_v0` → `fixed_x`, `temp_v1` → `fixed_z`, `temp_v0_2` → `floor_y`, `temp_v0_3` → `fixed_y` |
| st05 | `func_801017C4` | `arg0` → `rec`, `temp_v1` → `phase` |

The st05 flags read in `func_80116B70` and record byte view passed by
`func_80124E88` carry the layout tags requested by extentlint. The st06 slot
comment uses the renamed array.

## m7-formfix2 r1

Local and parameter names from the deferred st06 and st05 naming pass.

| Overlay | Function | Local and parameter names |
| --- | --- | --- |
| st06 | `func_80119AF8` | `temp_v0` → `count` |
| st06 | `func_8011BFB0` | `sp10` → `rotation`, `sp18` → `scl`, `temp_s0` → `d_z`, `temp_s1` → `mtx`, `temp_s2` → `d_x` |
| st06 | `func_8011C618` | `arg1` → `extra` |
| st06 | `func_8011E128` | `h` → `rec`, `arg0` → `raw`, `sp10` → `scale`, `temp_s1` → `mtx` |
| st06 | `func_8011FB34` | `temp_s1` → `pos_ptr`, `temp_v0` → `waypoint_dist`, `temp_v0_2` → `new_idx`, `temp_v0_3` → `ang12`, `temp_v1` → `cur_f44`, `temp_v1_2` → `adiff`, `var_v1` → `delta` |
| st06 | `func_801011D8` | `arg0` → `src_ptr` |
| st06 | `func_8010C698` | `arg1` → `param` |
| st06 | `func_8010CC40` | `arg1` → `turn_flags` |
| st06 | `func_8010D2E8` | `arg1` → `spare` |
| st06 | `func_80116AD4` | `arg0` → `owner_rec`, `arg1` → `tab_ptr` |
| st05 | `func_801260D0` | `arg0` → `rec`, `c` → `target` |
| st05 | `func_8010DA10` | `arg0` → `rec` |
| st05 | `func_8010DDDC` | `arg0` → `rec` |
| st05 | `func_8010F710` | `arg0` → `rec` |
| st05 | `func_801200DC` | `arg0` → `block`, `arg1` → `table_index` |
| st05 | `func_8012A920` | `arg0` → `rec` |
| st05 | `func_8012649C` | `arg0` → `rec`, `temp_s1` → `pl` |

## m7-names56 r1

| Overlay | Function | Local and parameter names |
| --- | --- | --- |
| st14 | `func_80109B0C` | `h` → `record_bytes`, `temp_s1` → `colour_bytes` |
| st14 | `func_8010C148` | `temp_v0` → `remaining`, `st` → `state` |
| st14 | `func_8010D8FC` | `temp_v0` → `slot` |
| st14 | `func_80111E10` | `h` → `rec`, `arg0` → `record_bytes` |
| st08 | `func_80100724` | `arg0` → `stage`, `arg1` → `entry`, `arg2..arg4` → `x, y, z` |
| st08 | `func_80101478`, `func_8010159C` | `arg0..arg3` → `x, y, z, heading` |
| st08 | `func_80107364` | `r` → `rec`, `temp_v0` → `lowered_y`, `temp_v1` → `next_step` |
| st08 | `func_801076BC` | `arg0` → `obj`, `cur` → `state` |
| st08 | `func_8010CED8`, `func_8010D06C`, `func_8010D260`, `func_8010E064` | `arg0` → `rec` |
| st08 | `func_8010E114` | `r` → `rec`, `sp28` → `query_pos` |
| st08 | `func_801100C0` | `arg3` → `heading` |
| st08 | `Stg_five_tile_anim_init`, `Stg_two_tile_anim_init` | `temp_v1` → `frame_ticks` |

The two tile initializers are entry zero of st08 state tables `D_8011847C` and
`D_80118508`. They set up the frame and tick slots used by `func_80111B08`
and `Stg_tile_anim_step`, respectively. The st08 symbol map carries both names
at their original addresses for C and the generated data table references.

The st14 `Stg_state_tint_step` candidate (`func_8010A138`) waits on the st0e
and st1d family-file overlaps. The st08 `Stg_player_in_front_box` candidate
(`func_801054FC`) waits on the st05 and st1a family-file overlaps.

## m7-names57 r1

Added summaries for the st0d row-step handler and five empty callbacks in
three dispatch tables. The five st09 frame arrays already had comments
recording their unused slots.

| Overlay | Function | Local and parameter names |
| --- | --- | --- |
| st0d | `func_801053C4` | `arg0` → `hdr` |
| st0d | `func_80107DDC` | `temp_a1` → `anim` |
| st0d | `func_80108C48` | `arg0` → `rec`, `arg1` → `row_words`, `i` → `row`, `j` → `col`, `n` → `entry_count` |
| st0d | `func_8010A7D4` | `arg0` → `rec`, `temp_s2` → `linked_rec`, `temp_s0` → `linked_matrix_bytes`, `temp_s0_2` → `matrix_bytes`, `temp_a0` → `height`, `temp_v1` → `reset_height` |
| st09 | `func_80112C84`, `func_80112E7C`, `func_801130F0`, `func_801131FC`, `func_80113490` | `sp10` → `unused_frame_words` |

The two inherited form repairs use existing record-wide loads and
`STG_SET_HALF_PAIR_WORD` stores. The st0d front-box and row-step names and
the st09 tint-step name wait for their family files to clear.


## m7-names58 r1

Added behavior summaries for 50 st00 routines and four st13 routines. The
st00 transition passes the event-selected mode to the transition handler.
The st00 box turn uses the master family's `Stg_turn_to_box_midpoint` name. The st13
area callback requests text when both event tests allow it and sets the
one-shot flag. The symbol evidence is in `docs/naming.md`.

| Overlay | Function | Local and parameter names |
| --- | --- | --- |
| st00 | `func_80117B88` | `spd` → `angular_step` |
| st13 | `func_80109524`, `func_801098F0`, `func_8010AE80`, `func_8010B224` | `arg0` → `rec` |
| st13 | `func_8010D408` | The `func_800322A8` declaration uses `anim_id` and `entry_idx` |

The four st13 parameter renames cleared inherited extent or form findings
using the existing record-wide tail view, `PL_WORK.pos`, a word-sized box
test result, and the signed result of `func_80031BEC`. The other measured
forms have NEEDED notes in `text_80104F90.c`.

The st13 `Stg_player_in_front_box`, `Stg_anim_start` and
`Stg_anim_palette_step` candidates wait for their family files to clear.
The st00 `func_801193D4` family also has overlapping files, and its master
name `Stg_anim_start` is already in use in st00.

## m7-names59 r1

The names58 follow-up identifies the position at 0x310 in st00
`func_8010730C` and the record stored in fF0 in `func_80110244`.
Four st1a tile-pair initializers now carry the scene flag numbers they test.
The st05 names cover two message steps, four flag-driven steps and kind 0x1F
allocation. See the address and evidence rows in
`docs/naming.md`.

| Overlay | Function | Local and parameter names |
| --- | --- | --- |
| st1a | `Stg_init_tile_pair_flag_56` | Declaration label `arg0` → `fx` |
| st05 | `func_801095E0` | `t` → `countdown`, `n` → `velocity_step` |
| st05 | `func_80109F84` | `t` → `countdown` |
| st05 | `func_801171D0` | `pos` → `actor_pos`, `ppos` → `player_pos` |
| st05 | `func_8012D11C` | `r` → `rec`, `effect` → `source`, `fx` → `child` |

The four st05 routines in the table and `func_8012D420` also gained
behavior descriptions. The st1a `Stg_player_in_front_box` name waits for
overlapping family files to clear. The st05 `Math_distance_3s16` proposal
shares its name with an existing main symbol. The st05 scene-completion
name stays proposed pending the caller's D16 store.

## m7-names60 r1

Named the st19 table-model initializer and timed spark handler. In st17,
named the scratchpad table installer, title-record
copy, stage-entry request helpers `St17_request_entry` and
`St17_request_entry_2arg`, and screen tint. The address and
evidence rows are in `docs/naming.md`. The comment survey found an
existing description for each eligible C definition.

| Overlay | Function | Local and parameter names |
| --- | --- | --- |
| st19 | `func_8010FCD4` | Spark index, counter pointer and value, shade, radius and vertex words |
| st19 | `St19_init_table_model` | Record, scale axes, rotation, entry and matrix |
| st19 | `func_80104B80` | Record in the declaration and definition, part index, damage and pool object |
| st19 | `St19_step_timed_sparks` | Record |
| st17 | `St17_copy_title_record_entry` | Selection and entry parameters in the declaration, `record_offset`, `selection_offset` and first halfword |
| st17 | `St17_draw_screen_tint` | Draw mode, display buffer, primitive base and timing flags |

Two inherited plain forms matched in the linked build. The spark counter's
`u8` destination supplies its own narrowing, and the tint flags local can
be word-sized while the scratchpad load stays a halfword. Both measurements
preceded the symbol renames.

The st19 `Stg_player_in_front_box` copy and the st17 sequence-pair and
shot-effect copies wait for the other lanes' family files. The st19
`St19_sparks_step_draw` proposal is for the FUNCTIONAL body at 0x8010FCD4.

The st19 part-damage symbol proposal waits for the two D16 stores in
its caller `func_80104D38`. The part-damage locals are named.
## m7-matchsweep1 r1

One function promoted to MATCHING by m7-matchsweep1 got its naming pass ("The naming pass" in `docs/naming.md`). It is not renamed: the
stage object's kind is not known.

| Function | Unit | Name | Locals and parameters | Globals / fields |
|---|---|---|---|---|
| `func_8010ADCC` | `ovl/st1d/text_8010A570.c` | none (the set-up step of an st1d stage object of unknown kind) | `obj` -> `joint_src` (the record func_80036294 returns, whose matrix rows the object copies), `src` -> `row`, `v` -> `hp` (the hit points stored to f6E / fB0 / fB2) | none |

## m7-names61 r1

| Overlay | Address | Name |
| --- | --- | --- |
| st05 | 0x8012AFA0 | `St05_finish_scene_from_flags` |
| st17 | 0x80100BD0 | `St17_init_row_table` |
| st19 | 0x80104B80 | `St19_step_part_damage` |
| st19 | 0x80111B1C | `St19_load_stage_request` |
| st19 | 0x80114E60 | `St19_setup_stage_entry` |

The st05 scene-hold comment now identifies the first `f180` vector and its
vertical offset. The st05 scene-completion caller and the st19 part-damage
caller use the existing half-pair macro at three stores. Both callers
matched in the linked PS1 build before the names were applied. The st17
row-table and st19 stage-entry fixtures follow their symbols. The st19
stage-request name also follows the linker double used by the caller's
fixture.

Formfix1 and formfix2 had already resolved identifier deferrals in 37
functions. The remaining st14 `func_8010C148` locals still encounter the D16 store
across `f378` and `f37A`. Its recorded half-pair macro trial differed by
9 lines. Family names with overlapping lane files, the st05 distance name
that collides with a main symbol, and the FUNCTIONAL st19 spark proposal
remain deferred. The disposition table is in the lane report.

## m7-names62 r1

| Overlay | Address | Kind | Name |
|---|---|---|---|
| st1e | 0x801000AC | Function | `Stg_install_object_tables` |
| st1e | 0x80101158 | Function | `Stg_step_scene_controller` |
| st1e | 0x80101930 | Function | `Stg_spawn_radial_effect_38` |
| st1e | 0x801019C0 | Function | `Stg_step_radial_effect` |
| st1c | 0x8010001C | Function | `Stg_install_object_tables` |
| st1c | 0x80100360 | Function | `St1c_scene_flag_score_band` |
| st1c | 0x80102DF8 | Function | `St1c_first_set_flag_index_54B` |
| st1c | 0x80103C8C | Global | `St1c_scene_flag_weights` |
| st16 | 0x8010009C | Function | `Stg_install_object_tables` |
| st16 | 0x801022C0 | Function | `StgFx_step_radial_fall` |
| st16 | 0x8010244C | Function | `StgFx_init_particle_emitter` |
| st16 | 0x80102730 | Function | `StgFx_init_attached_sprite` |
| st16 | 0x80102788 | Function | `StgFx_step_attached_sprite` |
| st16 | 0x8010291C | Function | `StgFx_step_growing_fade` |
| st16 | 0x801029F8 | Function | `StgFx_spawn_sprite_pair` |
| st15 | 0x80100CC8 | Function | `St15_apply_vertex_pair_0F_10` |
| st15 | 0x80100D24 | Function | `St15_apply_vertex_pair_11_12` |
| st15 | 0x80100EA8 | Function | `St15_trigger_vertex_scripts_0F_12` |
| st15 | 0x801011FC | Function | `St15_apply_vertex_pair_10_11` |
| st15 | 0x80101258 | Function | `St15_apply_vertex_pair_12_13` |
| st15 | 0x801013DC | Function | `St15_trigger_vertex_scripts_10_13` |
| st15 | 0x80108504 | Global | `St15_vertex_schedule_0F_10` |
| st15 | 0x80108508 | Global | `St15_vertex_schedule_11_12` |
| st15 | 0x8010851C | Global | `St15_vertex_schedule_10_11` |
| st15 | 0x80108520 | Global | `St15_vertex_schedule_12_13` |
| st18 | 0x80100004 | Function | `Stg_install_object_tables` |
| st18 | 0x801007C0 | Function | `Stg_apply_slot5_vertex_pair_10` |
| st18 | 0x8010081C | Function | `Stg_apply_slot5_vertex_pair_12` |
| st18 | 0x801009A0 | Function | `Stg_trigger_slot5_vertex_scripts` |
| st18 | 0x80100AE8 | Function | `Stg_init_vertex_schedule_and_brightness` |
| st18 | 0x80100B74 | Function | `Stg_start_animation_10` |
| st18 | 0x80100BC0 | Function | `Stg_start_animation_11` |
| st18 | 0x80100C0C | Function | `Stg_start_animation_12` |
| st18 | 0x80100C58 | Function | `Stg_start_animation_13` |
| st18 | 0x80100CA4 | Function | `Stg_start_animation_14` |
| st18 | 0x80100DCC | Function | `Stg_start_animation_17` |
| st18 | 0x80100E18 | Function | `Stg_start_animation_18` |
| st18 | 0x80100E64 | Function | `Stg_start_animation_19` |
| st18 | 0x80100EB0 | Function | `Stg_start_animation_1A` |
| st18 | 0x8010131C | Function | `Stg_apply_slot6_vertex_pair_10` |
| st18 | 0x80101378 | Function | `Stg_apply_slot6_vertex_pair_12` |
| st18 | 0x801014FC | Function | `Stg_trigger_slot6_vertex_scripts` |
| st18 | 0x80101750 | Function | `Stg_start_animation_3` |
| st18 | 0x8010179C | Function | `Stg_start_animation_4` |
| st18 | 0x801017E8 | Function | `Stg_start_animation_5` |
| st18 | 0x80101834 | Function | `Stg_start_animation_6` |
| st18 | 0x80101880 | Function | `Stg_start_animation_7` |
| st18 | 0x801018CC | Function | `Stg_start_animation_8` |
| st18 | 0x80101918 | Function | `Stg_step_scheduled_animation` |

All 394 C definitions already had behavior comments. The pass updated existing
identifier references and clarified locals or parameters in st1c, st16, st15
and st18. st15's file-local `SceneEnt` fields are now `scene_key`, `counter_key`
and `script_index`. The six-byte layout and all four schedule reads are
unchanged. The st1e radial-spawn fixture moved with its symbol.

The st1c and st16 copies of the same table installer use
`Stg_install_object_tables`. st1e's `Stg_anim_start` and `Stg_anim_palette_step`
proposals wait for overlapping family files on other lanes. The report records
the other deferred names and the existing lint findings that blocked them.
## m7-typefields2 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st14 0x8010ED0C` | `St14_boss_apply_hits` | func | Behaviour from the st14 boss's per-frame step `func_8010EB70`: reads the six near-slot status words, applies damage from slot zero when unlocked, and updates the hit result and sound cues. MATCHING. |
| `st14 0x8010EE98` | `St14_boss_update_near_slots` | func | Behaviour from the same frame step: copies six joint vectors and registers the corresponding near-object slots with `func_800341BC`. MATCHING. |

## m7-rulings2 r1

| function | name | locals / parameters | globals / fields |
|---|---|---|---|
| Leash state 0 (nine overlay addresses in [the naming index](naming.md)) | `Stg_leash_obj_init` | `rec` and `ground_y` kept | Kind-specific `home`; the shared state table names stay at their offsets. |
| st0b `func_8010AE94` | `St0b_init_oscillating_actor` | `rec` and `state_data` kept | `yaw_step` names the kind's signed byte at +0x0F. |
## m7-retry34c r1

| function | file | name | locals / parameters | globals / fields |
|---|---|---|---|---|
| `func_800545C8` | `main/game_800485E4.c` | `Moji_cmd_87_wait_color` (opcode 0x87 of the command table, the `Moji_cmd_XX_what` scheme) | kept (`slot`) | none (`D_80098A58` has many users and no certain name) |
| `func_8001456C` | `main/game_80014394.c` | `Title_menu_tabs_draw` | `t` -> `row`, `lit` -> `lit_row` (the palette rows); `tab`, `p`, `db` kept | none (`D_800C1B6B` and `D_80098934` keep their names) |

## m7-namesmain1 r1

Naming pass over `main/game_8003BE40.c`, `game_80043F34.c` and `game_8005ECE0.c` (the comments were already there; the names and the `arg0` locals were not).

| function | file | name | locals / parameters | globals / fields |
|---|---|---|---|---|
| `func_8003BE6C` / `func_8003BE40` | `main/game_8003BE40.c` | `Actor_stage_reset` / `Player_stage_reset` | kept (`actor`, `restore_save`) | none |
| `func_8003C2D8`, `func_8003C88C`, `func_8003CD4C`, `func_8003D124`, `func_8003E068`, `func_8003EE68`, `func_8003F7F0` | `main/game_8003BE40.c` | `Player_records_update`, `Actor_action_step`, `Actor_action_turn_in_place`, `Actor_turn_by_buttons`, `Actor_stick_step`, `Actor_fall_start`, `Actor_action_choose_standing` | kept | none (`D_80089FA4` / `D_80089FF8` keep their names: the action tables' entries are not all known) |
| `func_80041A44`, `func_80041AB0`, `func_80041DDC`, `func_80041F54`, `func_800423A0`, `func_800425FC` | `main/game_8003BE40.c` | `Actor_hit_reaction_start`, `Actor_state_save`, `Actor_anim_request`, `Actor_aim_pitch_step`, `Actor_action_flags_reset`, `Actor_pad_masks_load` | `arg0` -> `rec` in `Actor_action_flags_reset` | none |
| `func_80041E90` | `main/game_8003BE40.c` | `Actor_move_local` | `a1`/`a2`/`a3` -> `forward`/`up`/`side` (m7-namesmain1fix r1: the names of Offset_rotate_y, which func_8002FEA4 passes them to in order and which puts `side` on local X and `-forward` on local Z) | none |
| `func_80042154` | `main/game_8003BE40.c` | `Actor_turn_accel` | `a1`/`a2`/`a3` -> `turn_step`/`turn_limit`/`grow_mask`, `b4` -> `turn`, `ret` -> `result` | none |
| `func_80042044` | `main/game_8003BE40.c` | none (the turn step by the word pair +0x128/+0x12A; which buttons they hold is not known) | `a1`/`a2` -> `turn_step`/`turn_limit`, `v1` -> `turn_mask`, `v0` -> `held_turn`, `ret` -> `result` | none |
| `func_800406A8`, `func_800423C8`, `func_800423DC`, `func_80042458` | `main/game_8003BE40.c` | none (mode starters / animation picks whose actions are not identified) | `arg0` -> `rec` | none |
| `func_80042094` | `main/game_8003BE40.c` | `Actor_aim_turn_step` proposed (FUNCTIONAL) | kept | none |
| `func_8003C4EC`, `func_80042314` | `main/game_8003BE40.c` | `Actor_frame_update`, `Actor_work_clear` proposed: not renamed, consumers in lane3's `game_8002D004.c` / `game_800485E4.c` | `arg0` -> `rec` in `func_80042314` | none |
| `func_80060E64`, `func_80060EC0`, `func_80062490` | `main/game_8005ECE0.c` | `Start_cancel_check`, `Start_choice_cycle`, `Map_view_close_sounds` (this round's name; later outcome: back to `func_80062490` in m7-namesmain1fix, `Player_resume_sounds` since m7-namesmain1fix2) | kept (`state_word`, `pad`, `player`, `pl`, `bits`) | none (`D_800C0C2A` is the pad halfword inside Game_work, already described) |
| `func_8004441C` | `main/game_80043F34.c` | `Stage_fade_step` proposed (FUNCTIONAL) | kept | none |
| `func_8003CB20` | `main/game_8003BE40.c` | `Actor_action_stand` | kept (`v`: the masked +0x174) | none |
| `func_80045038`, `func_80045918`, `func_8004594C` | `main/game_80043F34.c` | `StgFx_countdown_free`, `StgFx_countdown_skip`, `StgFx_countdown_next` | kept (`fx`, `rec`, `count`) | none |
| `func_80061304` | `main/game_8005ECE0.c` | `Player_order_swap` | kept (`base`, `i`, `j`) | none |

## m7-callmap1 r1

Names from the call map: `pc_game` built with function-entry hooks (`configure_pc.py --callmap`) replayed the whole release manifest
(374/374 PASS) and `tools/pc/callmap.py evidence` gave, per function, its calls, legs, first leg and pass with the game context, and its
callers. Of the 172 `func_` functions left in the three files 121 run on the chain and 51 never do (listed in the task report).

| function | file | name | locals / parameters | globals / fields |
|---|---|---|---|---|
| `func_8003D960` | `main/game_8003BE40.c` | `Actor_action_side_step` | kept | none |
| `func_8004602C`, `func_800461A4`, `func_8004622C`, `func_80046438`, `func_800465C8`, `func_8004674C`, `func_8004676C`, `func_8004678C`, `func_80046848`, `func_80046890`, `func_800469A4` | `main/game_80043F34.c` | `Stage_pickup_update`, `_start`, `_move`, `_wait`, `_blink`, `_free`, `_take_hop`, `_take_rise`, `_take_end`, `_tumble`, `_spin` (the pick-up drop records: Stage_effect_pickup_test pays them with Game_zenny_add) | kept | none |
| `func_80046B34`, `func_80047148`, `func_80047228` | `main/game_80043F34.c` | `Stage_pickup_spray` (FUNCTIONAL; replaces the `Stage_effect_spray` proposal), `Stage_pickup_drop_first`, `Stage_pickup_drop_row` proposed: the two drop helpers are called from about 40 overlay files of other lanes (st00/st09/st1a/st1d enemy code in the call map) | kept | none |
| `func_800600CC`, `func_800605DC`, `func_800602A4` | `main/game_8005ECE0.c` | `Start_buster_screen_step`, `Start_buster_bars_draw`, `Start_buster_bars_blend` | kept | none |
| `func_80061320`, `func_8006147C`, `func_80062368` | `main/game_8005ECE0.c` | `Buster_levels_rebuild`, `Start_buster_bars_sum`, `Menu_backdrop_draw` proposed: named in lane3's `game_800485E4.c` / `game.c` (callers or comments); `Menu_backdrop_draw` runs from the START screen and from func_80013CA0 (first at Game_work state 9, the death route); m7-callmap1fix: also from func_80013E0C (644 calls), the caller of its own first call (`menu-options-cancel`, state 3) | kept | none |
| `func_80061A2C`, `func_80061E0C`, `func_80062028` | `main/game_8005ECE0.c` | `Start_bar_draw`, `Start_status_strip_draw`, `Start_strip_digits_draw` proposed (FUNCTIONAL): each only runs under the START screen (Game_work state 4) | kept | none |

## m7-namesmain1fix r1

| Address | Unit | Name | Locals / parameters | Note |
|---|---|---|---|---|
| `main 0x80062490` | `main/game_8005ECE0.c` | back to `func_80062490` (was `Map_view_close_sounds`); proposed `Player_resume_sounds` | kept | all three callers return to play (state 3, step 1): func_80015FE8 (state 4), func_80016528 (state 7), func_8001663C (state 8); the old name covered only the map view. Body back to BASE's form (`*(u32 *)&pl->kind`); with a new name extentlint flags that inherited cast word read, so the rename is deferred (review finding 1) |
| `main 0x80041E90` | `main/game_8003BE40.c` | `Actor_move_local` | `offset_x`/`offset_y`/`offset_z` -> `forward`/`up`/`side` | Offset_rotate_y's names (func_8002FEA4 passes the three on in order) |

## m7-namesmain1fix2 r1

| Address | Unit | Name | Locals / parameters | Note |
|---|---|---|---|---|
| `main 0x80062490` | `main/game_8005ECE0.c` | `Player_resume_sounds` (back from `func_80062490`) | kept | the blocker is gone: the +8 test is `pl->f09 == 3 && pl->f0A == 4` (two typed byte fields; cc1 folds them into the asm's one `lw 8` / mask 0xFFFF00, MATCH), so no cast word read is left for extentlint to flag on the rename; the final name of the three callers' return-to-play sound requests (states 4, 7, 8). m7-namesmain1fix3: the cue 0x8C condition has its own functest, `src/pc/functest/Player_resume_sounds.c` |

## m7-callmap1fix2 r1
- `Stage_pickup_spin` (`main 0x800469A4`): its callers over all calls in the retained merged call map (`farm-bmzek1mi`, tested
  `4863bb8296602fefc1b3968f98af3374c3dbf603`) are Stage_pickup_wait 533,561, Stage_pickup_move 144,648, Stage_pickup_blink 117,646 and
  Stage_pickup_start 3,826. Stage_pickup_start is the caller of the measured first invocation (tutorial-question pass 1417, first-call
  ancestry); Stage_pickup_wait was only the first member of the old chain joined from aggregate counts. `docs/naming.md`'s row lists all four.

## m7-names64 r1

st03, st10 and st1b share `Stg_intro_step` for the stage-intro handler.
The st12 copy is a proposal because the FAKEMATCH history check sees the
unrelated st1a routine at `func_80105DA0` under the same default name.
The existing function comments describe the state transitions and camera and
player restore. The `rec`, `pl` and `turn` names already describe their roles.

st0a, st06 and st10 share `Stg_actor_shadow_step`. The st0c and st11 copies
are proposals because the history check sees their default names on unrelated
functions in st0b and st19. The existing comments describe transform saves,
state dispatch, animation, timers, collision and the shadow draw.

st0b's `Stg_actor_setup_model_animation` is a proposal because st03 uses
`func_80104364` for another function. The proposed local name `table_rec`
describes the sub-record passed to `func_80104404`. The history checker
does not recognize `p` as a default name eligible for renaming.

The five shadow handlers dispatch through an overlay data table indexed by
the actor state at f09. Each table holds five handler addresses. The
data names carry the overlay ID because the PC linker maps those symbols
by unprefixed name and the table addresses differ.

## m7-cgen2a r1

`Game_step_frame` runs the stage update during gameplay and when the SUPPORT
screen waits for the loading transition. The two ordering-table globals are
shared with other units and overlays. Their symbol names stay as proposals
`Frame_ordering_tables` for `D_800A4D40` and `Frame_display_buffer_address`
for `D_80098934`.
## m7-retry43o r1

The st06 ground-slope helper keeps `func_8011CEB4`, as do its st05 and st08 siblings. The setup callers pass a sample span of 0x100, and the helper adjusts the actor's pitch using two ground samples and the speed correction from f4C. The actor kind is unresolved. Renamed parameter `step` to `sample_span`.
## m7-retry40b r1

| Address | Name | Evidence |
|---|---|---|
| `st1a 0x80118270` | `St1a_init_actor_owner_states` (proposed) | Initializes the actor, sets the owner states to 4 and 7, starts animation 0x16 and advances the actor's phase. |
| `st19 0x80113460` | `func_80113460` retained | Starts animation 6 on entry, then applies selector 0xF to the actor's 0x4E0 block in stages 0xA and 0x1E. The actor kind is unknown. |
| `st02 0x80100694` | `Stg_scene_link_flags_init` (proposed) | Preserves the existing source proposal for the zero-phase initializer and effect start. |
| `st1d 0x8010253C` | `Stg_link_wait_step` (proposed) | Counts the signed timer to 60, handles the selected link or starts animation 7, then resets the timer and advances state. |
| `st19 0x80111458` | `func_80111458` retained | Handles f10 phases 0, 0xA and 0x32, including a scratchpad-indexed table update and a saved-position change. The actor kind is unknown. |
| `st08 0x8010F6C4` | `Stg_route_limit_speed` (proposed) | An actor ahead on the same axis cell can reduce the target speed or stop it. The st05 and st06 copies share the equivalence fixture. |
## m7-matchsweep4fix2 r1
- `StgShooter308.f80_init` -> `prev_f80` (StgRec 0x348): `func_8010AC9C` stores f80 there at init, and `func_8010B548` compares f80 with
  it and stores the current f80 back before it returns (`src/ovl/st0a/text_80108794.c`, the `sub + 0x40` store), so the word holds the
  previous update's f80. No layout or offset change.
- `StgProbeRec.probe` (+0xC4): its reader is `func_80030418` (record and player +0xC4/+0xC6/+0xC8), not the probe `func_80030628`,
  which reads +0x14/+0x16/+0x18 and writes its turned offset through its fourth argument.

## m7-framesib3 r1

- st05 `func_8010A9EC` → `St05_actor_shadow_step`. Entry 1 of `D_80130AAC` saves the actor’s previous transform, dispatches its mode, and queues a shadow when enabled.
## m7-matchsweep5 r1
- st17 `func_8010B7A4` (MATCHING): parameter `record_bytes`, locals `cursor` (the 0x4E0 block), `point` (the random effect point),
  `pos` (the picked point, lowered). The function keeps its `func_` name: ten st17 files declare it and its role (a per-frame step of
  the cursor effect group) has no attested name. New types `St17CursorRec` and `St17PointPick` (rows in `docs/naming.md`).

## m7-censusready1 r1

- st09 `func_801131FC` documents `f0D` as projectile age. The handler uses it to gate the flicker and removal at 30 updates. The public symbol stays address-based.
- st19 keeps `St19_fire_muzzle`. The dispatch table identifies kind `0x41`.
- st1a `func_80111E44` calls its `ObjHdr` parameter `header`. The kind `0x5A` dispatch and the initialization sequence establish the header and motion fields. The public symbol stays address-based pending object identification.
### m7-retry45o

| Symbol | Name | Evidence |
|---|---|---|
| st16 `func_80100A7C` | `Stg_switch_linked_records` (proposed) | At step zero, sets the f24 record to phase 2, clears mask 0x02 on the f28 and f2C records, then clears mask 0x01 on the player. Proposed locals are `step`, `linked`, `linked28`, `flags` and `player`. The FAKEMATCH body keeps the promoted spellings. |
| st15 `func_801003A0` | `Stg_epilogue_switch_child_modes` (proposed) | Reconfigures the six epilogue child records when a callback step begins and sets the f24 child's mode at frame 0x96. Kept the callback symbol and named `handler_record`, `scene`, `linked_obj`, `child` and `clear_lock`. |
## m7-retry41m r1
- `Pickup_reach` (`main 0x80097EEC`) and `Pickup_amounts` (`main 0x8008A678`): named when Stage_effect_pickup_test went MATCHING with them typed
  (flat `u16 []`: four halfwords a kind, and eight a mode row whose second half is splat's label `D_8008A680`, kept as its
  own `u16 []` extern). Their only reader is that function. Locals of the function (`pos`, `entry`, `dx`, `reach`, `rise`) already say what they hold.
- The two `docs/naming.md` rows could not be added: the file is 49 bytes under the 512 KiB hygiene cap (`tools/check_hygiene.py`), so
  they stand here until the orchestrator splits it: `main 0x80097EEC` `Pickup_reach` (was `D_80097EEC`, data, `u16 []` reach, four per kind
  f03 and entry f0A) and `main 0x8008A678` `Pickup_amounts` (was `D_8008A678`, data, `u16 []`, eight per mode byte D_800C1B6B).
- m7-retry41mfix r1: Stage_effect_pickup_test is FUNCTIONAL again (its indexes reach past the linked `Pickup_amounts` / `Pickup_reach`
  objects: the m7-retry41m r1 review, finding 1). The names `Pickup_reach` and `Pickup_amounts` stay: they name the tables the function
  reads, whatever its tier.
## m7-framesib2 r1
- st1d `func_8010CF78` (MATCHING, frame R2): parameter `rec_bytes` (the table's `u8 *` argument), locals `owner` (the object id f0C
  names) and `links[2]` (the objects ids f0D and f0E name). The function keeps its `func_` name: it is state 1 of the step table
  `D_80114E2C` (state 0 `func_8010CDE4`, state 2 the release `func_8010D084`) and the objects' identities are unknown.

## m7-censusnear4 r1

- st1c `func_80102E3C` names its parameter `actor` and local `motion`. It is state 0 of `D_80104478`. State 2 releases the actor to the 0x3C0-byte pool. The kind's identity is unresolved, so the function keeps its machine name.
## m7-incview1 r1
- main `Cd_enqueue_4_id` (MATCHING): the name, its comment and its locals (`node`, `sel`, `idx`, `flag`, `words`) stand. The new
  type `CdChunkRange` names the 12-byte record at 0x800989B8: `id` (the chunk id queued last), `start` and `end` (the range of
  the request that was current then; bit 30 of `end` is the re-queue flag `Cd_supervise` tests). The global keeps `D_800989B8`:
  a new name would change splat's labels for the asm still `INCLUDE_ASM`, so it stays a proposal: `Cd_chunk_range`.
- st05 `func_80117380` (MATCHING): parameter `obj`, local `fix` (the copy of the fixed-point position handed to func_8002FFC4).
  The kind type is `St05HomeRec`, and its field `home` (0x374) is the position taken at init. The function keeps its `func_` name:
  it is state 0 of `D_80131830`, and what the kind is in the game has not been read.
## m7-retry44m r1
- main `Moji_draw_DD_list_cursor` (was `func_80058F18`, MATCHING in this task): the proposed name taken now that the function is plain C
  (symbols file, the C, `include/mojislot.h`, the test file `src/pc/functest/Moji_draw_DD_list_cursor.c` and its registry row). Short
  comment (4 lines). Locals were already role names (`old` the cursor before the move, `cur` its zero-extended byte, `bit` the slot's
  bit of `D_80098B30`, `held` / `edge` the pad words); unchanged.
- main `func_8005A634` and `func_80030D30` are FAKEMATCH (no naming pass needed); `func_8005A634`'s new local `script` is the command
  script word +0x6C read once (formlint).
## m7-partstore1 r1

- st0d `func_80109944` → `St0d_animation_preview_init`. Kind 0x55 dispatches this stage setup handler. It initializes and starts preview animation 0, which the update handler cycles on input. The existing PC fixture follows the renamed overlay symbol.

## m7-names65 r1

The 28 FAKEMATCH functions listed in the naming table keep their address names and existing locals.
Each source edit replaces a long code walkthrough with a short description of the function's role.
The C tokens and FAKEMATCH markers compare equal to the scanned master tip.

- Main `func_8001E4C4`: proposed `Scene_apply_flag_pairs` from the byte pairs it passes to
  `func_8001E460`. Local `a` is the slot and `b` holds the flag bits.
- Main `func_8001E968`: proposed `Scene_alloc_spawn_actor` from the class-based pool allocation
  and the kind, script and slot state it initializes. Proposed argument names are `slot`, `kind`,
  `actor_class` and `spawn_data`. `p` refers to the pool record and `act` to the allocated actor.
- The flag-pair rename reaches 38 tracked source and header files. The spawn-actor rename also
  reaches the PC fixture and its registry. Both names stay proposals in the comment-only follow-up.
- The st0e/st13/st14 gate family uses `StgTurnGateRec` to check the player's heading and
  start the use animation. Proposed family name `Stg_turn_gate_step` for `func_8010A2A4`, `func_80105F14` and
  `func_801023E4`. The st13 file is active on lane6.
- The st0a/st0c/st10/st11 shooter family initializes the next burst shot with the current yaw
  and muzzle offset. Proposed family name `Stg_shooter_fire_burst_shot` for `func_8010B0A8`,
  `func_80108028`, `func_80107D4C` and `func_80106964`. The st0c and st10 files are active on lane3.
## m7-exclretry1 r1
- support `func_801D8490` (MATCHING): locals `buffer_index` (scratchpad byte 0) and `display` (the `GameDB` that `D_80098934`
  points at), as in main's `Game_step_frame`; comment shortened. The name `Support_draw_frame` stays a proposal: a rename reaches
  the functest doubles and wrap tables (`src/pc/functest/wraps.c`, `support_func_801D8490.c`) and `tools/pc/configure_pc.py`'s
  double list, beyond this task's game C.

## m7-exclretry2 r1

- st05 `func_8010BBFC` → `St05_init_offset_actor`. Entry 0 of `D_80130AFC` for kind 0, sub-kind 5. Builds the point at +0x374 from the record's position and heading, installs `D_80130B18`, and calls the update at `func_8010BD0C`.
## m7-ubmisc1 r1
- st1a `func_80103CB8` (MATCHING): locals were already role names (`frame` the scratchpad frame counter, `slot` the owner point
  picked, `effect` the allocated effect, `source_address` the owner f24 read before the allocator call); unchanged, `slot` gets its
  NEEDED comment. The function keeps its `func_` name: the staged transition's owner and stage role are not established.
- st05 `func_8012BD2C`, `func_8012BF74`, `func_8012C6A0` (MATCHING): locals `pick` (the message window's low byte, the cursor into
  the row; was `k`), `entry` (the row entry that becomes f0F, and in func_8012BF74 the signed entry index; were `e` / `idx`) and
  `count` (the entry's count of the D_800C1B94 group; was `n`). New type `St05TrialRec` (the timed-trial kind: `u32 timer` at +0x48).
  The functions keep their `func_` names: the trial (which minigame, what the count measures) is not established.
## m7-nearperm1 r1
- st1d `func_8010CF78` (MATCHING): locals were already role names (`owner`, `links[2]` the two linked records, `rec_bytes` the
  record); the comment says what it reads, writes and calls. It keeps its `func_` name: which st1d object kind owns state 1 of
  `D_80114E2C` is not established.
- main `func_800137D4` (MATCHING): locals `buffer_index` (the scratchpad byte 0 buffer select) and `db` (the display buffer). It
  keeps its `func_` name: it runs on the title and on the card screens (game.c callers), so a title-only name would be wrong and the
  shared role is not settled.
## m7-structural1 r1

- Main `Debug_mem_view_draw` (was `func_80012A5C`): applied the proposed name and named the row index and its three typed views. See the row in [naming.md](naming.md).
- Main `func_8001FE38`: named the packed header, format cursor, string and number locals. `Debug_text_append` stays a proposal because the rename reaches active decomp and lane6 callers.

### m7-structural1 stage 06 initializers

In `st06/text_80113DE4.c`, renamed `r` to `rec` and `h` to `height` in `func_80113DE4` and `func_801141EC`.
Renamed `param` to `unused` in `func_801141EC`. Both machine symbols stay until the records using the tables at
`D_80125458` and `D_80125470` can be identified.

## m7-names66fix r1

- st0c and st10 `Stg_leash_obj_init`: both comments already describe the ground-relative starting height and the saved home position.
- st0c `func_80108028` and st10 `func_80107D4C`: `r` → `actor`, `sh` → `shooter`, `pl` → `player` and `fx` → `shot_fx`.
  The firing steps turn toward the player, initialize the shot and effect as slots permit, and advance the burst.
  `Stg_shooter_fire_burst_shot` remains a family proposal for st0a, st0c, st10 and st11. This pass covers two of the four copies.
- support `func_801D9388` (FAKEMATCH): shortened the weapon-record setup comment. The promoted spellings and marker are intact.
  `Support_build_weapon_records` remains the proposed name.

## m7-ubmisc1 r1
- st1a `func_80103CB8` (MATCHING): locals were already role names (`frame` the scratchpad frame counter, `slot` the owner point
  picked, `effect` the allocated effect, `source_address` the owner f24 read before the allocator call); unchanged, `slot` gets its
  NEEDED comment. The function keeps its `func_` name: the staged transition's owner and stage role are not established.
- st05 `func_8012BD2C`, `func_8012BF74`, `func_8012C6A0` (MATCHING): locals `pick` (the message window's low byte, the cursor into
  the row; was `k`), `entry` (the row entry that becomes f0F, and in func_8012BF74 the signed entry index; were `e` / `idx`) and
  `count` (the entry's count of the D_800C1B94 group; was `n`). New type `St05TrialRec` (the timed-trial kind: `u32 timer` at +0x48).
  The functions keep their `func_` names: the trial (which minigame, what the count measures) is not established.
## m7-nearperm1 r1
- st1d `func_8010CF78` (MATCHING): locals were already role names (`owner`, `links[2]` the two linked records, `rec_bytes` the
  record); the comment says what it reads, writes and calls. It keeps its `func_` name: which st1d object kind owns state 1 of
  `D_80114E2C` is not established.
- main `func_800137D4` (MATCHING): locals `buffer_index` (the scratchpad byte 0 buffer select) and `db` (the display buffer). It
  keeps its `func_` name: it runs on the title and on the card screens (game.c callers), so a title-only name would be wrong and the
  shared role is not settled.

## m7-bigcodegen3 r1

- Main `func_80065384` → `Save_image_seal`. The card writer calls it after the image is packed and before it writes the file. Named the current word index, payload word, and the sixth seed’s two random halves.

## m7-gtevz1fix r1

| Scope | Name | Kind | Evidence |
| --- | --- | --- | --- |
| main `0x8002CBDC` | `Shadow_draw_queued_quad` (was `Effect_draw_queued_billboard`) | func, MATCHING | The drain `func_8002CB18` passes records from the shadow queue documented in `docs/compiler.md`. All four projected vertices share the record's height, with offsets only in X and Z. The semi-transparent textured packet links at OTZ / 2 after AVSZ4. |

## m7-maincg2 r1

| Scope | Name | Kind | Evidence |
| --- | --- | --- | --- |
| main `0x800203A8` | `Debug_draw_text` (was `func_800203A8`) | func, MATCHING | Walks the queued positioned strings, emits 8x8 glyphs plus their draw mode, then rewinds the queue. Processes pad repeat and text control bytes. |
| main `0x80097C40` | `Debug_text_repeat_delay` | data | Counts held frames before stepping the debug cursor. A fresh directional press clears it. |
| main `0x80098340` | `Debug_text_colour_cycle` | data | Control byte 7 toggles this flag. The record terminator clears it. |
| main `0x80098344` | `Debug_text_glyph_colour_index` | data | Starts at the frame palette phase and advances through five entries per cycling glyph. |
| main `0x80098348` | `Debug_text_palette_ticks` | data | Counts ten nonempty draw calls per palette phase. |
| main `0x8009834C` | `Debug_text_palette_phase` | data | The starting colour index advances every ten nonempty draw calls and wraps at five. |
| main `0x80089888` | `Debug_text_cycle_colours` | data | Five colour indices read when per-glyph cycling is active. |
| main `0x80097C44` | `Debug_text_cluts` | data | Halfword CLUT values indexed by the glyph palette number. |

## m7-cgenfam2 r1
- st13 `func_80108090`, st0e `func_8010C968`, st14 `func_80104058` → `Stg_row_spawn_walk` (MATCHING family, 700 B each): the spawn-row
  walker. The name was the inline helper of `include/ovl/stgrowspawn.h` that the three FUNCTIONAL copies called; the helper is gone, the
  copies are now the plain C. Local `r` (the kind-0xE0 record) → `slot`. The comment above each copy names its callees, the flags and
  the stage it runs on; the record types (`StgSpawnRow14`, `StgRowObj`, `StgRowRec`, `StgSpawnFlags2C`) keep their offset field names
  (the fields are copied, their meaning is not established). Functest renamed with the function: `src/pc/functest/st13_Stg_row_spawn_walk.c`.

## m7-mainfresh2 r1

Named `Load_screen_bands_close` at 0x80019210 from entry 5 of D_800821BC and the screen band coordinates. The existing ModeFn signature and the equivalence fixture follow the new name. The shared ring, draw-mode, display-buffer and loading-state globals keep their address names across the other steps.
## m7-ps1split2 r1
- The naming pass of the nine FAKEMATCH(ps1-split / D7) promotions. Locals renamed while each body was FUNCTIONAL for one commit
  (`fakematch.py --check` freezes a promoted body except for default-name renames): st17 `func_8010F600` (`m` → `matrix`, `v` → `vec`,
  `off` → `offset`), st00 `func_80112F70` (`m` → `matrix`, `sc` → `scale`, `ang` → `angle`, `res` → `result`), st05 `func_8010B438`
  (`s2` → `sub`, `d` → `ground`, `st` → `state`, `pl` → `player`, `v` → `player_pos`), st09 `func_80112E7C` (`r` → `rec`, `f` → `flags`),
  st1b `func_80108EDC` (`m` → `move`, `t` → `tab`), st17 `func_80108668` and `func_80106B70` (`t` → `tab`, `sc` → `scene`, `v` →
  `counter`, `a` → `anim`). st0b `func_801045F8`, st05 `Stg_init_actor_companion` and shl_09 `func_800D8F50` already had role names. New fields: `PL_WORK`
  `f248` (the player's MATRIX) and `PlTail` `f53C` (shl_09's signed attachment level).
- No function, global or field is renamed: each is a state step or set-up of a stage object whose kind the code does not establish
  (the comments above each definition say what it does).
## m7-stgname1 r1
- The award objects of st04, st05, st08, st0d, st10 and st19 (17 families, 102 MATCHING copies): `Stg_award_a_*` (object A, with a part
  record of kinds 1 and 2 that turns and rises; the kind row `Stg_award_a_init` / `_update` / `_end`, the state table `_wait`, `_give`,
  `_turn`) and `Stg_award_b_*` (object B, the same award without the part; the state table `_init`, `_wait`, `_give`, `_end`). Both give
  the item f0E, or `((f0D & 0x7F) << 8) | f0E` Zenny when f0D has mask 0x80, through the stage item message `func_8005C150` (mode 0
  item, 1 Zenny amount, 2 the empty message) and set scene flag 0x400 + f0C; `_ready` is the "still to give" test. The game's own word for
  the object (a chest is the likely one) is not established, so the names say what the code does. Locals already had role names;
  st04 and st0d `Stg_award_a_give` got a short comment (they had only the "same function as" line). Renamed with `tools/rename.py batch`.
  The generic state dispatcher between them (st05 `func_80128D08`) is a copy of the 60-byte dispatcher family with main members and
  keeps its name.
- `Stg_bounce_update` (5 copies), `Stg_area_handler_run` (10), `Stg_actor_chase_player` (2), `Stg_turn_pick_weighted` (5): behaviour names
  from their existing comments, checked against the bodies; locals already had role names. The earlier passes kept `func_` because the
  object kinds are not identified; the names say only what the code does. st09 `Stg_turn_pick_weighted`'s "so the name stays" line reworded.
- `Stg_flags_220_advance` (4 copies), `Stg_react_pick_weighted` (2), `Stg_drift_pick_weighted` (2): behaviour names from the existing
  comments, checked against the bodies (the two pickers are siblings of `Stg_turn_pick_weighted`); locals already had role names.
- `Stg_actor_damage_take` (2 copies; locals renamed), `Stg_player_in_reach` (4), `Stg_flag_681_set` (4), `Stg_fx_matrix_build` (2),
  `Stg_flag_1FF_set` (8; comment now says what the flag switches; st10's two same-unit copies keep `func_`).
- `Stg_step_sine_height` (2 copies; the name st18's comment proposed, that note now replaced by a short comment), `Stg_branch_pick_weighted` (2).
- `Stg_move_arc_timed`, `Stg_move_straight_timed`, `Stg_approach_player`, `Stg_script_cursors_advance` (2 copies each): behaviour names from the
  existing comments; locals already had role names.

## m7-stgname2 r1
- The near-actor module (`Stg_near_actor_init` / `Stg_near_actor_step`; the mode f09 = f0D & 7 picks one of nine mode handlers, each with
  its own state table) is the same code in 18 stage overlays (st03..st1c). Its helpers: `Stg_player_in_front_box` (the 14 copies still
  `func_`; the earlier proposals were held for callers' formlint findings, applied in this range where it printed any),
  `Stg_near_walk_anim`, `Stg_near_move_speed`, `Stg_near_selected_mode_set` (18 copies each). Existing mechanical comments kept, one
  purpose line added. Renamed with `tools/rename.py batch`; the unit decl headers (`include/ovl/stXX_decls.h`) fixed by hand.
- Mode 3 of the near actor (the wander mode, all 18 overlays): `Stg_wander_run` (its dispatcher, found per overlay through the table it
  reads), `Stg_wander_init`, `Stg_wander_pick` (comment replaced: the old one had the home-box test the wrong way round and called the
  actor "the st05 enemy"), `Stg_wander_walk`, `Stg_wander_circle`.
- Mode 3, the rest: `Stg_wander_turn`, `Stg_wander_turn_away` (18 copies each). Mode 0 (stand and idle action): `Stg_idle_run` (dispatcher,
  17 overlays), `Stg_idle_wait_start` (17), `Stg_idle_wait` (18). The stand-animation helper (`func_801072E0` in st0a) is under the
  families tool's 4-word floor, so it keeps `func_` in every overlay.
- Mode 0, the rest: `Stg_idle_action_end`, and the helper `Stg_near_action_anim` (18 copies each). The state 3 animation-end wait
  (`func_80104F78` in st0a) belongs to a family with two copies in some units, so it keeps `func_`.
- The dispatchers of modes 1, 2, 6, 7 and 8 (18 copies each): `Stg_near_mode1_run` .. `Stg_near_mode8_run`, names that spell the mode
  number while the modes' meanings are open (modes 6, 7, 8 are the ones `Stg_near_selected_mode_set` picks for kinds 0x34, 0x11, 0x49).
  Modes 4 and 5 (`Stg_near_mode4_run`, `Stg_near_mode5_run`) were found as entries 4 and 5 of each overlay's mode table (their state tables start with one family, two copies per unit).
## m7-nearperm1 r1
- st1d `func_8010CF78` (MATCHING): locals were already role names (`owner`, `links[2]` the two linked records, `rec_bytes` the
  record); the comment says what it reads, writes and calls. It keeps its `func_` name: which st1d object kind owns state 1 of
  `D_80114E2C` is not established.
- main `func_800137D4` (MATCHING): locals `buffer_index` (the scratchpad byte 0 buffer select) and `db` (the display buffer). It
  keeps its `func_` name: it runs on the title and on the card screens (game.c callers), so a title-only name would be wrong and the
  shared role is not settled.
## m7-shlname1 r1
- Shell overlays: the dispatcher families take one name each (`Stg_dispatch_and_queue_contact`: shl_02/03/06/08/0a/0b;
  `Stg_dispatch_state`: shl_04/07/0c/0d; `Shl_test_player_effect_end`: shl_0c/0d), and the singles of shl_02, 05, 07, 08, 09,
  0a, 0c and 0d are named from their bodies (rows in `docs/naming.md`). The stage overlays' copies of the families keep their
  address names: they are lane6's files (proposals in the task report).
- The earlier proposals that the lints had blocked are applied: formlint plain forms (shl_07, shl_09, shl_0c), NEEDED comments
  on the two shl_0c masks, the extentlint field form in shl_0d, `PS1_SET_HALF_PAIR` in shl_09.
- SUPPORT: the screen handlers, the two model records' handlers, the view move and the player start are named from the
  tables `D_801DC174`, `D_801DC19C` and `D_801DC1A8` read in the split's data. `func_801D816C` stays a proposal
  (`Support_step_screen`): main calls it by name.
- Kept: shl_07 `func_800D8840` (its frame-gap device question), the FAKEMATCH shl_04 `func_800D8AE4` and shl_0d `func_800D8988`,
  the 8 B empty handlers, and the SUPPORT steps whose earlier "name kept" notes still hold (`func_801D952C`, `func_801D9794`,
  `func_801DB2AC`, `func_801DB43C`, `func_801DB800`, `func_801DBD78`, `func_801DBBE0`, `func_801D9388`). logo had no candidate.

## m7-shlname2 r1
- SUPPORT: the weapon screens' cursors and list frame calls (`Support_roll_change_weapon_cursor`,
  `Support_roll_enhance_weapon_cursor`, `Support_weapon_list_frame` / `_2`), Item Development's "OK" and its scan
  (`Support_roll_item_ok`, `Support_develop_items`, table `Support_develop_recipes`, from `docs/pc-playthrough.md`'s
  "Roll's development") and the Support Car hand-over (`Support_roll_car_leave`) are named from their now-named callers;
  the m7-shlname1 "name kept" notes on them no longer held. The state block's bytes and the list globals are named
  (`Support_step`, `Support_sub_step`, `Support_sub_step_2`, `Support_screen_result`, `Support_weapon_list_dir`,
  `Support_weapon_list_pos`, `Support_list_answer`).
- Proposals only (FUNCTIONAL / FAKEMATCH): support `func_801D9C74` (`Support_draw_weapon_list`), `func_801DA7DC`
  (`Support_draw_weapon_gauge`), `func_801D9388` (`Support_build_weapon_list`), shl_09 `func_800D8F50`
  (`Shl09_update_attachment_matrix`), logo `func_80011DA8` (`Logo_fade_setup`).
- Kept: support `func_801DBBE0` and `func_801DBD78` (callers in their comments; what `func_800665FC` returns and which
  event handler 5 plays are not read), `func_801D816C` (proposal `Support_step_screen` stands: main calls it), the empty
  hooks, and the earlier proposals in shl_04/06/07/0a/0d.

## m7-shlname2fix r1
- Proposed, not applied: support `D_801DC268` `Support_weapon_list_pos` -> `Support_menu_selection` (review P2 #2: the weapon
  list's cursor and `Support_roll_car_menu`'s destination answer share the word). Applied in 53f5859d9 and undone in a later
  commit: `func_801D9388` is FAKEMATCH and `tools/fakematch.py --check --range` accepts only default-name renames in its body.
  The extern comment and the `docs/naming.md` row already describe both uses.
- LOGO `func_80011DA8`'s comment and proposal (`Logo_fade_setup`) stay: the orchestrator released m7-names2's LOGO and main
  claim (`docs/claims.md`, row "released 2026-11-21").

## m7-shlname2fix2 r1
- Applied: support `D_801DC268` `Support_weapon_list_pos` -> `Support_menu_selection` under ruling 18 (user 2026-11-21 02:20,
  #18: an identifier-only re-rename of an already-named global inside a FAKEMATCH body, PS1 bytes unchanged, the function stays
  FAKEMATCH). `tools/fakematch.py` accepts it because `config/symbols.us.ovl.support.txt` holds 0x801DC268 under the old name
  before the `[sym]` commit and under the new one after it.

## m7-shlname3 r1
- Renamed (the m7-shlname2 / solsw92 proposals whose blocker is gone: `tools/fakematch.py --check --range` now follows a `[sym]`
  default-name rename of a FAKEMATCH function's own definition): support `func_801D9388` -> `Support_build_weapon_list`, shl_04
  `func_800D8AE4` -> `Shl04_update_follow_matrix`, shl_0d `func_800D8988` -> `Shl_update_segmented_beam` (its three overlapping
  comments made one). Their functest files and registry names follow.
- Named: support `func_801DBBE0` -> `Support_data_save_step` (m7-shlname2 kept it because `func_800665FC` was unread; it is one step
  of the card screens, `src/main/game_80064060.c`, called here in save mode); support `D_801DC208` -> `Support_state_block`; shl_0c
  `D_800D908C` -> `Shl0c_variant_scales`.
- Still proposals: support `func_801D816C` (`Support_step_screen`: main's `src/main/game_800155A4.c` calls it, and five open lane
  branches change that file), the FUNCTIONAL `func_801D9C74`, `func_801DA7DC`, shl_09 `func_800D8F50`, shl_0a `func_800D8A88`, shl_06
  `func_800D8854`, logo `func_80011DA8` (FUNCTIONAL functions keep `func_`, `docs/naming.md`). Kept: support `func_801DBD78` (the
  event it plays is not known) and the empty hooks.
- Not named: the shells' `f78` tables (`D_800D9008`, `D_800D8E18`, `D_800D95B0`, `D_800D9090`, `D_800D90CC`, `D_800D96F8`,
  `D_800D8F7C`, `D_800D9080`, `D_800D92A8`): what `StgRec` +0x78 points at (handler, piece or model table) is not settled.
## m7-mainname2 r1

### `game_envelope.c`

- `func_80068DAC` → `Scene_step_flutter_takeoff`. Scene start object runs this handler from its table at 0x800890E4. It queues the opening read, starts and drives the scene script, then sets flags 0x2EB and 0x55 for the transfer. The stage-18 chapter-6 route identifies scene 30 as Flutter takeoff (docs/pc-playthrough.md).
- `func_8006854C` → `Scene_step_color_ramp`. The scene script table D_8009039C selects this frame handler. It sets up the sub-records, steps ten entries and raises the three overlay colour channels to 0xFF.
- `func_80068120` → `Scene_draw_color_overlay`. The takeoff step passes the script RGB channels and draw mode. This helper queues a full-screen semitransparent tile and its draw mode in the active ordering table.
- `func_80068388` keeps its address name. The scene table selects this sub-record state sequence, including its final palette writes. The specific actor or event remains unverified.
- `func_80068BE4` keeps its address name. The scene table selects this two-step sub-record handler. The actor and purpose of its states 9 and 0xA remain unverified.

### `game_80043F34.c`

- `func_8004441C` → `Stage_fade_step` (proposed). behaviour: the effect-step table drives the record's fade counter, grey colour and rotated scale, advancing the state on completion. Existing FUNCTIONAL proposal retained.
- `func_80043F70` → `StgFx_init_effect`. behaviour: handler 0 in the stage-effect dispatcher `func_80043F34` initializes the fade rates and matrix, selects the starting mode and advances the 0x48-byte record to step 1.
- `func_800441CC` → `StgFx_step_effect` (proposed). behaviour: handler 1 in `func_80043F34` runs the record's effect callback and either appends a near-object effect or updates the proximity counter. FUNCTIONAL, with a registered equivalence fixture.

### `game_80063BA8.c`

- `func_80063C30` → `Player_step_request` (proposed). behaviour: starts each half of the posted request on the first player, waits on the message flags and applies the completion flags. FUNCTIONAL, with a registered equivalence fixture and caller in decomp's `game_800155A4.c`. Lane6's `34da81314` owns the current change to the request handler, so the local names stay as they are.
- `func_80063F28` → `Screen_fx_stop` (proposed). behaviour: stops one screen effect or clears all four slots and notifies the sound/effect handler when a slot had started; callers include decomp's `game_8005ECE0.c`.
- `func_80063EF0` → `Screen_fx_clear_slots` (proposed). behaviour: clears all three words in each screen effect slot; callers include decomp's `game_800155A4.c`.

### `nearobj_table.c`

- `func_8003430C` → `Nearobj_append_pair` (proposed). behaviour: appends two linked near-object entries and copies the midpoint to selected objects. `game_800426F8.c` and overlay callers cross lane boundaries.
- `func_800341BC` → `Nearobj_append_single` (proposed). behaviour: appends one linked near-object entry and copies its source to selected objects. `game_8003BE40.c`, `game_80047318.c` and overlay callers cross lane boundaries.

### `game_80014394.c`

- `func_80014394` → `Title_draw_lower_quads`. behaviour: after `Title_draw_backdrop`, step 3 of the title hold object in `game.c` queues this pair of opaque quads at y 176 and 208. The name describes their screen placement.

### `game_80043F34.c`

- `func_80045750` → `StgFx_spray_move`. behaviour: step 1 of the kind 0x86 effect spawned by `StgFx_spray` (`D_80089858[0x86]` dispatches through `StgFx_spray_handlers` at 0x8008A358). Integrates the effect's movement, resolves stage collisions and advances the state once the bounce slows.
- `func_80045BC8` → `StgFx_spray_test_reach`. behaviour: called by steps 0 and 1 of kind 0x86. Tests the two target positions against the effect's box and selects the hop state 5 on contact.
- `func_80045AB4` → `StgFx_spray_tumble`. behaviour: kind 0x86's start and move steps call this to add two randomized turns, rebuild the rotation matrix and scale it uniformly. The rotation and scale operations match `Stage_pickup_tumble`.
- `D_8008A358` → `StgFx_spray_handlers`. behaviour: the dispatcher for effect kind 0x86 indexes this table with the state byte at +8. Slots 0 and 1 start and move the spray record.
- `D_80097E64` → `StgFx_spray_scales`. behaviour: `StgFx_spray` uses this halfword table to initialize the scale for each effect type. The hop update uses one eighth of the same scale for its per-frame decrease.
- `D_80097E70` → `StgFx_spray_reaches`. behaviour: the contact check reads one halfword per effect type to set the extent of the test box for both target positions.

### `game_8003B8B0.c`

- `func_8003BA58` → `Stage_apply_city_hall_level` (proposed). behaviour: in the City Hall stage, applies the seven choices for the counter-derived level, with scene flags 0x243 and 0x23D. Its callers reach main files in the decomp pass. The seven record IDs depend on all slots being supplied by the stage records.
- `func_8003B8B0` → `Stage_apply_record_level` (proposed). behaviour: applies the counter-derived level to records with the requested tag, updates the counter and sets or clears the supplied scene flags. Its callers reach main files in the decomp pass.
- `func_8003BC44` → `Stage_prepare_downtown_city_hall` (proposed). behaviour: initializes counts and tagged records only in Downtown and City Hall, from `game_80037534.c` in the decomp pass.
- `func_8003BD0C` → `Stage_reset_tagged_counter` (proposed). behaviour: the Downtown and City Hall setup resets the supplied counter when an active stage record passes the tag and choice checks. The inherited cursor walks between struct members and needs a layout ruling before rename.
- `func_8003BDC0` → `Stage_count_tagged_records` (proposed). behaviour: the Downtown and City Hall setup counts records with a zero status halfword and either of the two supplied object tags. The inherited cursor walks between struct members and needs a layout ruling before rename.

### `game.c`

- `func_80012C80` → `Thread_slots_run` (proposed). behaviour: the main frame loop calls this scheduler pass for the four thread slots, including callback restoration and pending reopen requests. Earlier `Thread_slots_run` proposal retained because the caller is FAKEMATCH and the PC harness and instrumentation use the address name.
- `func_8001326C` → `Boot_init_task`. behaviour: entry 0 in the boot task table `Boot_task_handlers` initializes two black cover tiles and draw modes, resets screen-effect, message and stage work, queues CD file 0x1D and advances to the title entry.
- `func_80013CA0` → `Title_continue_step`. behaviour: kind 5 in the title table `Title_state_handlers` opens and steps the memory-card load screen, then starts the main task on success or returns to the title menu. `Title_menu_step` selects kind 5 on Continue.
- `func_80013420` → `Title_task` (proposed). behaviour: establishes the title mode and dispatches the object handlers in `Title_state_handlers` until another task replaces it. Earlier proposal retained because the task is also published to overlays st01, st07 and st15.
- `func_80013E0C` → `Title_message_step`. behaviour: kind 6 in `Title_state_handlers` opens the text from `D_8008CB64` and returns to the menu on pad bit 0x08 or the option flag 0x40000000.
- `D_80080894` → `Boot_task_handlers`. behaviour: `func_800131FC` selects the boot handler with the state byte of `TaskStateRec`.
- `D_80080950` → `Title_state_handlers`. behaviour: `func_80013420` selects the current title handler with the state byte of `TaskRec`, including kind 4 `Title_menu_step`.

### `game_8001F23C.c`

- `func_8001F3C8` → `Stage_step_without_counters` (proposed). behaviour: alternate of `Stage_main_step` without its frame counters; runs the stage step and sound, pool and player housekeeping. Dispatcher references reach decomp's `game_800155A4.c`. `PS1_SET_BYTE_QUAD` clears the four bytes at `PL_WORK+8` in a linked word store.
- `func_8001F9AC` → kept. behaviour: selector in `D_80089820`, reached on Continue (`docs/pc-card-t9.md`); writes a halfword selected by scene flags and the saved selector at `Game_work+0x52`. The destination is the first Downtown entry in the stage sound-file table, read by `Stage_main_step` before `Cd_enqueue_7_file`.
- `func_8001F5E4` → `Stage_sync_player_sounds` (proposed). behaviour: queues one of three sound IDs when the corresponding player setting selects a different ID. Its callers include `Stage_main_step` and decomp's `game_800155A4.c`.
- `func_8001F6C4` → `Stage_queue_sound_file` (proposed). behaviour: chooses the requested stage's bank or the entry-specific ID and queues its file if the chosen sound is new; also called from decomp's `game_800485E4.c`.
- `func_8001F740` → `Stage_refresh_entry_tables`. behaviour: both main step variants refresh stage halfword lists via `Stage_copy_halfwords` and then call the active stage's setup entry in `D_8008980C`.

### `game_8001F23C.c`

- `func_8001F9AC` → `Stage_set_downtown_entry_sound_id`. behaviour: writes the first entry-specific file ID in `D_800893BC[STAGE_DOWNTOWN]` (base `0x800981E0`, field `+2`) using scene flags and the saved selector at `Game_work+0x52`. `Stage_main_step` and the stage request path consume that table. `docs/pc-card-t9.md` records the Continue path to this setter.
- `func_8001F8DC` → `Stage_set_apple_market_sound_ids`. behaviour: writes the bank and first entry file IDs at `D_800893BC[STAGE_APPLE_MARKET]` (base `0x800981D0`).
- `func_8001F828` → `Stage_set_cardon_forest_sound_ids`. behaviour: writes the bank and first three entry file IDs at `D_800893BC[STAGE_CARDON_FOREST]` (base `0x800981BC`). Existing RAM equivalence fixture retained under the new name.
- `func_8001FA94` → `Stage_set_city_hall_sound_ids`. behaviour: writes the first and third entry file IDs at `D_800893BC[STAGE_CITY_HALL]` (base `0x800981EC`, fields `+2` and `+6`).
- `func_8001FBC4` → `Stage_set_lake_jyun_sound_ids`. behaviour: writes three entry file IDs at `D_800893BC[STAGE_LAKE_JYUN]` (base `0x80098238`, fields `+2`, `+6` and `+8`).

### `game_8001F23C.c`

- `func_8001FCE4` → `Stage_set_city_hall_return_entry_sound_id` (proposed). behaviour: writes one entry file ID in `D_800893BC[STAGE_CITY_HALL_RETURN]` (base `0x80098270`, field `+6`) from saved selector +0x52. The stage dispatcher calls the linked entry as void(void), while the body takes ObjHdr *; the name is proposed pending a typed dispatch review.
- `func_8001FC50` → `Stage_set_south_cardon_sound_bank` (proposed). behaviour: writes the bank ID in `D_800893BC[STAGE_SOUTH_CARDON]` (base `0x8009824C`) from saved selector +0x52 and scene flag 0x30. The stage dispatcher calls the linked entry as void(void), while the body takes ObjHdr *; the name is proposed pending a typed dispatch review.
- `func_8001FD3C` → `Stage_set_yass_plateau_sound_ids` (proposed). behaviour: writes the bank and first entry file IDs at `D_800893BC[STAGE_YASS_PLATEAU]` (base `0x8009827C`). The stage dispatcher calls the linked entry as void(void), while the body takes ObjHdr *; the name is proposed pending a typed dispatch review.
- `func_8001FD90` → `Stage_set_clozer_woods_sound_ids` (proposed). behaviour: writes the bank and first entry file IDs at `D_800893BC[STAGE_CLOZER_WOODS]` (base `0x8009828C`). The stage dispatcher calls the linked entry as void(void), while the body takes ObjHdr *; the name is proposed pending a typed dispatch review.
- `func_8001FDE4` → `Stage_set_cardon_flutter_sound_ids` (proposed). behaviour: writes the first three entry file IDs at `D_800893BC[STAGE_CARDON_FOREST_FLUTTER]` (base `0x800982F8`), leaving them alone for saved selectors outside 0..4 and 11. The stage dispatcher calls the linked entry as void(void), while the body takes ObjHdr *; the name is proposed pending a typed dispatch review.

### `game_8001F23C.c`

- `func_8001F580` → `Stage_queue_sound_entry` (proposed). behaviour: queues a stage entry with `Cd_enqueue_6`, optionally frees the pools below the entry area and stores the ID in `Game_work.sound_entry`. Shared stage-overlay callers and PC wrap registrations keep the symbol proposed.
- `func_8001FCA4` → `Stage_set_boat_shop_entry_sound_id` (proposed). behaviour: chooses the first entry file ID in `D_800893BC[STAGE_BOAT_SHOP]` at `0x80098258 + 2`, using the saved selector. The stage dispatcher calls the linked entry as void(void), while the body takes ObjHdr *; the name is proposed pending a typed dispatch review.
- `func_8001FB54` → `Stage_set_uptown_entry_sound_id` (proposed). behaviour: chooses the first entry file ID in `D_800893BC[STAGE_UPTOWN]` at `0x80098210 + 2`, using the saved selector. The stage dispatcher calls the linked entry as void(void), while the body takes ObjHdr *; the name is proposed pending a typed dispatch review.
- `func_8001FB8C` → `Stage_set_clozer_sub_gate_entry_sound_id` (proposed). behaviour: chooses the first entry file ID in `D_800893BC[STAGE_CLOZER_WOODS_SUB_GATE]` at `0x80098234 + 2`, using the saved selector. The stage dispatcher calls the linked entry as void(void), while the body takes ObjHdr *; the name is proposed pending a typed dispatch review.
- `func_8001FB24` → `Stage_set_attract_demo_sound_ids` (proposed). behaviour: sets entry file IDs for entry indices 5 through 8 in `D_800893BC[STAGE_ATTRACT_DEMO]`. The table base is `0x800981FC`; the handler writes +0xC through +0x12. The stage dispatcher calls the linked entry as void(void), while the body takes ObjHdr *; the name is proposed pending a typed dispatch review.

### `game_80043F34.c`

- `func_80044D5C` → `StgFx_step_sprite_phase_1` (proposed). behaviour: handler 1 for kind `0x83`; `func_80029B10` passes slot +0x14 to `func_80029C18`, which reads the position, color, texture origin and radius. Updates vertical position, radius and color per variant until phase 2. The timer lookup indexes beyond the one-byte linked symbol D_80097DE5 for variants 1 and 2, so the name is proposed pending a bounded table view.
- `func_80044E50` → `StgFx_step_sprite_phase_2` (proposed). behaviour: handler 2 for kind `0x83` in `D_8008A258`; applies a packed-color decrement to all variants and variant 2 shrinks until phase 3. The timer lookup indexes beyond the one-byte linked symbol D_80097DE6 for variants 1 and 2, so the name is proposed pending a bounded table view.
- `func_80044F44` → `StgFx_step_sprite_phase_3` (proposed). behaviour: handler 3 for kind `0x83` in `D_8008A258`; lowers variant 0's Y by two per frame, then advances to `StgFx_countdown_free`. The timer lookup indexes beyond the one-byte linked symbol D_80097DE7 for variants 1 and 2, so the name is proposed pending a bounded table view.
- `func_80044C94` → `StgFx_init_sprite`. behaviour: handler 0 of `StgFx_sprite_handlers`; sets the sprite primitive defaults, radius and initial timer. The renderer at `D_800898D0[0]` consumes the record starting at +0x14. Registered equivalence test retained.
- `func_80044C58` → `StgFx_dispatch_sprite` (proposed). behaviour: linked `D_80089858[0x83]` dispatches via `StgFx_sprite_handlers`; spawners for kind `0x83` include `src/ovl/st03/text_8010EC54.c` and `src/ovl/st04/text_801061D8.c`. The outer main dispatch at `func_800173B4` calls this entry as `ObjCall(ObjHdr *)`; the C body is `void(u8 *)`. The name stays proposed pending typed dispatch review.
- `D_8008A258` → `StgFx_sprite_handlers`. linked table of the kind `0x83` sprite initializer, three timed phases and `StgFx_countdown_free`.

### `game_80043F34.c`

- `func_8004548C` → `StgFx_move_shot_effect`. behaviour: kind 0x85 state 3 probes the path, integrates acceleration and velocity, updates packed RGB from the countdown, and advances to the free handler on expiry or collision.
- `func_80045338` → `StgFx_prepare_shot_effect`. behaviour: kind 0x85 state 1 releases a record with the 0xFFFF angle sentinel. Otherwise prepares the next movement state and backs the position up by the inherited shot velocity when the billboard radius at +0x24 is at least 0x40. It then halves the radius.
- `func_80045274` → `StgFx_init_shot_effect` (proposed). behaviour: kind 0x85 state 0 loads the variant defaults and next state, with a billboard radius override for variants 0x10 and up. Its typed 12-byte rows span the separately linked words and bytes at 0x80097DF0 through 0x80097E07. Keep the initializer name proposed pending a bounded two-row declaration.
- `func_80045400` → `StgFx_launch_shot_effect`. behaviour: kind 0x85 state 2 sets 16 steps of motion, sets velocity from the stored angle and a random Y component, and supplies vertical acceleration.
- `func_80045238` → `StgFx_dispatch_shot_effect` (proposed). behaviour: object dispatch kind 0x85 routes here; `Stg_shot_fx_spawn` in `st05/text_8011A194.c` and its peer in `shl_02/text.c` set that kind. The outer main dispatch at `func_800173B4` calls this entry as `ObjCall(ObjHdr *)`; the C body is `void(u8 *)`. The name stays proposed pending typed dispatch review.
- `D_8008A290` → `StgFx_shot_effect_handlers`. behaviour: `func_80045238` indexes the kind 0x85 handlers with the byte at +8.

### `game_80043F34.c`

- `func_800459C0` → `StgFx_spray_hop`. behaviour: state 6 in `StgFx_spray_handlers` advances only the vertical component, shrinks the effect and advances to state 7 at nonnegative vertical speed.
- `func_800456D8` → `StgFx_spray_start`. behaviour: state 0 registers the kind 0x86 record with the stage bank, plays sound 0x9B, advances the state and prepares the tumble and contact test.
- `func_8004569C` → `StgFx_spray_dispatch` (proposed). behaviour: main object table `D_80089858[0x86]` selects this function, which dispatches `StgFx_spray_handlers` by the object's byte at +8. The outer main dispatch at `func_800173B4` calls this entry as `ObjCall(ObjHdr *)`; the C body is `void(u8 *)`. The name stays proposed pending typed dispatch review.
- `func_80045A7C` → `StgFx_spray_finish`. behaviour: state 7 of the kind 0x86 spray plays positional sound 0xCF and then releases the effect record.
- `func_800459A0` → `StgFx_spray_start_hop`. behaviour: contact sends the spray record to state 5, which sets initial vertical velocity and acceleration for `StgFx_spray_hop` and advances to it.

### `game_envelope.c`

- `func_80068290` → kept. behaviour: takeoff script row 1 selects request entry 1, phases 0x0B and 0 for actor slots 1 and 2, and mask 0x02 for all four spawn records. The class 0x20 and 0x40 actor slots reach `func_80028DE0`, where mask 0x02 gates model drawing. The on-screen identities of the actors remain unverified.
- `func_80068CE0` → `Scene_start_takeoff_script`. behaviour: `Scene_step_flutter_takeoff` calls this at scene step 3 to initialize the camera, install its command stream and the scene handler rows, spawn four records, and clear the word controlling the color overlay.
- `func_80068508` → `Scene_step_joint_color`. behaviour: `Scene_step_color_ramp` calls this on the first ten joints. The halfword at 0x186 plus eight bytes per joint is the color read by the joint projector in `game_800203A8.c`; the RGB555 increment raises each channel by one.
- `func_80068D64` → `Scene_run_takeoff_handler`. behaviour: `Scene_step_flutter_takeoff` calls the code address in the current script row via the word at +0xA4, while the state byte has a value other than 0xFF.
- `func_800680BC` → `Scene_set_takeoff_request`. behaviour: the takeoff script's rows call this with entries 0, 1 and 2. It writes STAGE_FLUTTER_TAKEOFF and the entry byte to the request block read by `func_80019C20` and the stage entry code in `game_8001F23C.c`.
- `D_8009039C` → `Scene_takeoff_handler_rows`. behaviour: script address installed by the Flutter takeoff initializer. Its rows supply the per-state handlers and end conditions tested by the scene step.
- `D_8008FF88` → `Scene_takeoff_spawn_records`. behaviour: the Flutter takeoff initializer passes four consecutive 0x14-byte entries from here to `func_8001EAE8` to spawn its scene objects. The linked slot words are 0, 1, 2 and 3. `func_8001E968` publishes the resulting addresses at D_800C4C6C, which is `StateRec.sub24` through `sub30`.
- `D_8008FFD8` → `Scene_takeoff_camera_commands`. behaviour: the Flutter takeoff initializer assigns this to the camera object's command cursor at D_800BC730 + 0xC0. `func_8001EC0C` advances the cursor by opcode and stops at -1. The linked stream begins at 0x8008FFD8 and ends at 0x80090398.

### `game_8003545C.c`

- `func_80035724` → `Player_start_hit_effect` (proposed). behaviour: The player hit pass in `game_8003450C.c` passes the `PL_WORK` record and side to allocate an effect, copy the side's position and decrement its eligible hit counter. FUNCTIONAL, with a registered equivalence fixture.
- `func_800355F0` → `Player_build_view_matrix` (proposed). behaviour: Produces the inverse view transform. The argument supplies the negated X rotation, two player-record angle halfwords supply Y rotation, and the slot's position supplies translation. The inherited copy uses `Words32` over a `MATRIX`; a ruling on the copy form is needed before a rename.
- `func_8003545C` → `Nearobj_slot_take`. behaviour: `func_80035724` passes an effect record and a row of `D_800A2F50` to take the first free near-object slot, set the slot bit in the global and row masks, and store the record's PS1 address. It is the allocation counterpart of `Nearobj_mask_clear`. `src/pc/functest/Nearobj_slot_take.c` exercises the real function.

### `game_80043F34.c`

- `func_80046B34` → `Stage_pickup_spray` (proposed). The drop selectors func_80047148 and func_80047228 pass the first word of a row, which packs two (count, type row) pairs. The function allocates pickup records of object kind 0x87. Their handler path reaches Stage_effect_pickup_test and its zenny or refill award. FUNCTIONAL with a registered equivalence fixture.
- `func_80047148` → `Stage_pickup_drop_first` (proposed). Selects a drop list by the caller's animation class and entry byte, then passes the first row's packed burst descriptor to func_80046B34. Shared overlay callers from the m7-callmap1 call map extend beyond this lane.
- `func_80047228` → `Stage_pickup_drop_row` (proposed). Like func_80047148, but selects the caller's supplied row index from the 16-byte drop descriptors. Shared overlay callers from the m7-callmap1 call map extend beyond this lane.

### `game_80031618.c`

- `func_80031AA4` → `Pool_flush_pending_frees` (proposed). behaviour: the stage frame steps flush each pending-free word into its paired in-use word. `src/pc/functest/func_80031AA4.c` covers all eight pairs and checks neighboring state.
- `func_80031F84` → `Bearing_turn_quadrant` (proposed). behaviour: picks a rotated bearing and window code; callers include overlay actor turn handlers. FUNCTIONAL; the callers' interpretation of the upper bits is unverified.
- `func_80031BEC` → `Bearing_step_yaw` (proposed). behaviour: uses `func_80031198` for the yaw toward the second position and returns a signed turn step. Overlay callers cross lanes.
- `func_80031CA4` → `Bearing_step_pitch` (proposed). behaviour: uses `func_8003129C` for elevation and returns a signed turn step, the pitch twin of `func_80031BEC`. Overlay callers cross lanes. The inherited signed shift of the step limit also needs a ruling or approved form.
- `func_80031618` → `Pool_take_small_effect` (proposed). behaviour: takes the first free 0x48-byte record of the two effect banks and clears its header. `StgFx_spray` and the effect-spawn paths in `game_8002D004.c` and `game_800426F8.c` initialize these slots. Active callers cross lanes.

### `game.c`

- `func_800136B8` → `Title_step_scene_hold`. behaviour: `Title_state_handlers[2]`; runs the backdrop and fade-in, draws `Title_draw_lower_quads` during the 0x384-frame hold, then starts and runs fade-out.
- `func_80012FEC` → `Thread_load_slot_program`. behaviour: opens a program over the development link, loads the named thread slot and its image, flushes the cache, and starts that thread via `func_80012E10`. Its linked word at 0x8008088C is copied to the RAM thread jump table by func_80012BC4.
- `func_800135DC` → `Title_start_scene`. behaviour: `Title_state_handlers[1]`; clears the pools and ordering scratch, installs the title tables, then starts kind 2 (`Title_step_scene_hold`).
- `func_80012988` → `Debug_move_memory_cursor` (proposed). behaviour: called by the 0xF0000010 crash viewer to move the current memory page by a pad-selected stride within its original RAM or scratchpad region. `actor_anim.c` and `game_80017618.c` cite the shared frame and are active in decomp.
- `func_800130D0` → `Thread_reload_current_program`. behaviour: reads the program into the running slot over the development link, flushes the cache, and requests a reopen via `func_80012F78`. Its linked word at 0x80080890 is copied to the RAM thread jump table by func_80012BC4.

### `game_80043F34.c`

- `func_80045170` → `StgFx_step_scaled_sprite` (proposed). behaviour: kind 0x84 state 1 refreshes its texture frame and scaled radius at countdown expiry and releases the record after six texture frames. The U/V reads step through alias labels D_8008A26C and D_8008A26D and need a row declaration before the rename. The linked D_8008A278 holds are six ones, so elapsed radius reads run through indices 1–5 of the eight-byte radius table.
- `func_800450B0` → `StgFx_init_scaled_sprite`. behaviour: kind 0x84 state 0 scales the initial billboard radius by signed f0C / 16, chooses the initial texture coordinates and hold, and advances to state 1. The kind 0x84 producer at st05 `func_8011D044` supplies f0C = 0x20 in `text_8011A194.c`.
- `func_80044BA0` → `StgFx_step_animated_sprite` (proposed). behaviour: kind 0x82 state 1 advances a six-entry texture sequence and reads the radius at the elapsed count. The U/V reads index beyond the linked byte at D_8008A234 and need a bounded row view before changing the symbol. The first six entries in D_8008A240 each hold for one tick, so the eight-byte radius table covers the elapsed reads.
- `func_80044AEC` → `StgFx_init_animated_sprite`. behaviour: kind 0x82 state 0 installs the initial billboard texture and radius, randomizes the angle and sets the first hold. With a nonzero byte at +0xC it plays positional sound 0x9B.
- `func_80044AB0` → `StgFx_dispatch_animated_sprite` (proposed). behaviour: main's kind 0x82 reaches this dispatcher at 0x80089A60. It selects the animated sprite's setup and frame handlers by byte +8. The outer `ObjCall(ObjHdr *)` expects a different parameter type from this function's `u8 *`.
- `D_8008A250` → `StgFx_animated_sprite_handlers`. behaviour: two addresses for kind 0x82, indexed by `func_80044AB0` using byte +8, with setup at state 0 and the animation loop at state 1.
- `D_8008A288` → `StgFx_scaled_sprite_handlers`. behaviour: two addresses for kind 0x84, indexed by `func_80045074` using byte +8, with setup at state 0 and the scaled animation loop at state 1.

### `game.c`

- `func_800137D4` → `Title_update_scene_frame` (proposed). behaviour: per-frame helper called by the title menu and continue handlers and `Title_draw_backdrop`. Runs the title scene update and links its large ordering table behind slot 4 in the current display buffer. Lane3's 27fd50557 updates this function's source comment with Support_draw_frame, so the name stays a proposal.
- `func_80013578` → `Title_toggle_stage`. behaviour: `Title_state_handlers[0]`; toggles between the title and attract-demo stage, clears the entry index, sets the transition byte and restarts the main task. `main_task_controls.c` exercises both selectors.
- `func_80013F8C` → `Title_advance_kind_after_fade`. behaviour: called after drawing the title backdrop during the title hold. Once the fade countdown is zero, advances the task kind and clears its step.
- `func_80013F60` → `Title_advance_step_after_fade`. behaviour: title fade waits call this to advance the task step once `D_80098A72` reaches zero.
- `func_80013890` → `Title_reset_task_state`. behaviour: `Title_state_handlers[3]` resets the title task kind and step, which sends it back to kind 0 on the next scheduler iteration.

### `game_80043F34.c`

- `func_80043F34` → `StgFx_dispatch_effect` (proposed). behaviour: kind 0x80 reaches the first word of the stage effect dispatch row at 0x80089A58. This handler selects its setup, update and release callbacks by byte +8. The outer ObjCall accepts ObjHdr *, while this handler has a u8 * parameter.
- `func_8004493C` → `StgFx_finish_effect`. behaviour: state 2 in the kind 0x80 table. Returns the effect record to its 0x48-byte pool as the release counterpart to StgFx_init_effect.
- `D_8008A208` → `StgFx_effect_handlers`. behaviour: three PS1 addresses at 0x8008A208, selected by the kind 0x80 dispatcher. StgFx_init_effect, func_800441CC and StgFx_finish_effect take u8 * as the ObjFn call expects.

### `game_80043F34.c`

- `func_80044A00` → `StgFx_step_growing_model`. behaviour: the state 1 row of `StgFx_growing_model_handlers` grows the record matrix by 0x1115 per axis, reduces its packed color, and advances to the release state when its timer expires.
- `func_80044998` → `StgFx_init_growing_model`. behaviour: the state 0 row of `StgFx_growing_model_handlers` initializes the effect's model binding from its owner, sets the packed color to 0x02808080 and arms a 16-frame countdown.
- `func_8004495C` → `StgFx_dispatch_growing_model` (proposed). behaviour: the kind 0x81 entry at 0x80089A5C indexes `StgFx_growing_model_handlers` by byte 8. The outer dispatcher uses `ObjCall(ObjHdr *)` and this function takes `u8 *`.
- `func_80044A80` → `StgFx_finish_growing_model`. behaviour: state 2 in `StgFx_growing_model_handlers`; clears the effect's flag byte and calls `func_80031988` to release its pool slot.
- `D_8008A220` → `StgFx_growing_model_handlers`. behaviour: table followed by `func_8004495C` for kind 0x81, with initialization, growth and fade, release, and two empty handlers.

### `game.c`

- `func_80012BC4` → `Thread_init_slots` (proposed). Initializes the thread slots and each slot's BIOS TCB status, copies nine routine addresses to THREAD_ROUTINES and selects slot 0. FUNCTIONAL with src/pc/functest/func_80012BC4.c.
- `func_8001319C` → `Thread_clear_slot_tail` (proposed). Uses the running slot address for two zeroing loops. The last byte store reaches +0x80, one byte beyond a ThreadSlot, through the inherited ThreadSlotClear view. Call path unconfirmed and the name remains proposed pending a layout review.
- `func_80012F24` → `Thread_close_slot`. The linked word at 0x8008087C is copied into THREAD_ROUTINES by func_80012BC4. The handler clears the selected slot's state and calls CloseTh on its handle inside a critical section.
- `func_80012FA4` → `Thread_set_slot_flag_40` (proposed). The word at 0x80080884 is copied into the thread jump table. Sets mask 0x40 on the selected slot. With this mask set, scheduler inputs 1, 2 and 4 no longer match an eligible state. The callers and treatment of state 0x7F are unconfirmed.
- `func_80012FC8` → `Thread_clear_slot_flag_40` (proposed). The word at 0x80080888 is copied into the thread jump table. Clears mask 0x40 on the selected slot, paired with func_80012FA4. The callers and treatment of state 0x7F are unconfirmed.

### `game_envelope.c`

- `func_80068290` → `Scene_prepare_takeoff_entry_1`. behaviour: row 1 of Scene_takeoff_handler_rows selects Flutter takeoff entry 1 in its first frame. Sets initial actor phase and flags for that entry.
- `func_80068344` → kept. Script row 2 puts actor slot 2 into phase 1 at frame zero and seeds its position word and halfword at +0x56. The effect of the phase is still unverified.
- `func_80068728` → kept. Script row 6 also sets slot 2 to phase 1, clears the scene word at +0x64 and sets slot 3's byte at +0x0E. The purpose of that byte is unverified.
- `func_8006849C` → `Scene_prepare_takeoff_entry_2` (proposed). behaviour: row 4 selects Flutter takeoff entry 2 when word0C is zero and clears flag mask 0x02 on actors 1 and 2. The inherited signed temporary used to share a clear mask needs a named ruling or reformulation before rename.
- `func_80068244` → `Scene_prepare_takeoff_entry_0`. behaviour: row 0 of Scene_takeoff_handler_rows resets the first actor's phase and selects Flutter takeoff entry 0 in its first frame.

### `game_80031618.c`

- `func_80031DCC` → `Bearing_in_opposed_windows_vec` (proposed). behaviour: shot and contact overlay callers test a VECTOR bearing against two windows, rotating the second by half a turn. Shared callers cross lanes.
- `func_80031E60` → `Bearing_in_windows_vec` (proposed). behaviour: the stage 9 contact tests use two VECTOR bearing windows without an opposed center. Shared callers cross lanes.
- `func_80031EF0` → `Bearing_in_opposed_windows_svec` (proposed). behaviour: short-vector counterpart of func_80031DCC, with the same half-turn adjustment of the second window. Shared callers cross lanes.
- `func_80031D5C` → `Bearing_step_toward_angle` (proposed). behaviour: returns the signed halfword step toward the target angle along the selected arc, using the supplied limit when the residual reaches it. FUNCTIONAL with fixture coverage. Shared callers cross lanes.

### `pool_alloc.c`

- `func_80031418` → `Pool_take_class20_actor` (proposed). behaviour: `func_8001E968` and the spawn decoder in `game_8002D004.c` use this allocator for class 0x20. It takes the first free 0x3C0-byte slot; both callers are in decomp files.
- `func_80031498` → `Pool_take_class40_actor` (proposed). behaviour: `func_8001E968` and the spawn decoder in `game_8002D004.c` use this allocator for class 0x40. It takes the first free 0x5A4-byte slot; both callers are in decomp files.
- `func_80031518` → `Pool_take_class60_actor` (proposed). behaviour: `func_8001E968` and the spawn decoder in `game_8002D004.c` use this allocator for class 0x60. It takes the first free 0x10C-byte slot of the 32-slot bank; both callers are in decomp files.
- `func_80031598` → `Pool_take_child_effect` (proposed). behaviour: `func_80035724` and the SHL06/SHL09 effect spawners use the 16-slot 0x10C-byte bank. The rename would reach those overlays.

### `game_80031618.c`

- `func_800316BC` → `Pool_take_classC0_object` (proposed). behaviour: func_8002EA50 takes class 0xC0 objects from this 16-slot pool with a 0x24-byte stride. FUNCTIONAL with a registered first-free fixture.
- `func_80031734` → `Pool_take_classE0_object` (proposed). behaviour: func_8002EA50 and the scene-spawn path in func_8001E968 use this first-free allocator for class 0xE0. FUNCTIONAL with a registered fixture.
- `func_800317AC` → `Pool_take_classE0_slot` (proposed). behaviour: reserves the requested index of the 0x50-byte class 0xE0 pool, unlike the first-free allocator. Overlay callers cross lanes and pass indices 0 through 31. The code guards only the upper bound.
- `func_80031988` → `Pool_release_small_effect` (proposed). behaviour: StgFx and overlay effect handlers release a 0x48-byte record by setting the pending-free bit in its bank and clearing its first byte. func_80031AA4 removes the bit from the in-use word. Shared callers cross lanes.

### `game_80043F34.c`

- `func_8004559C` → `StgFx_begin_shot_sprite` (proposed). behaviour: state 5 of `StgFx_shot_effect_handlers` sets the first sprite origin, advances the state and plays positional sound 0x121. The origin tables are separate halfword labels within the same six-halfword span. A bounded declaration and index are needed before changing this function.
- `func_80045608` → `StgFx_advance_shot_sprite` (proposed). behaviour: state 6 sets the second sprite origin and advances to state 7. Shares the split halfword table and signed shift in `func_8004559C`.
- `func_80045650` → `StgFx_finish_shot_sprite` (proposed). behaviour: state 7 sets the final sprite origin and selects state 4, which releases the record. Shares the split halfword table and signed shift in `func_8004559C`.
- `func_8004557C` → `StgFx_free_shot_effect`. behaviour: state 4 of `StgFx_shot_effect_handlers` is selected by the moving and sprite sequences. It releases the effect record through `func_80031988`.
- `func_80045980` → `StgFx_spray_release`. behaviour: state 4 of `StgFx_spray_handlers` releases its record through `func_80031988` after the non-contact countdown.

### `game_envelope.c`

- `func_800687D8` → kept. Takeoff row 8 starts actor slot 1, then changes its byte at +0xD at tick 0x3C and advances actor slot 2 at tick 0x66.
- `func_80068760` → kept. Takeoff row 7 drives two actor slots and restores slot 2 at tick 0x11.
- `func_80068998` → kept. Takeoff row 0xE sets request entry 1 and visibility for the first three actor records, and starts slot 2 phase 6.
- `func_80068AB0` → kept. Takeoff row 0x10 selects entry 1 and starts actor slot 1 phase 8 with visibility set for slots 1 and 2.
- `func_80068B3C` → kept. Takeoff row 0x11 selects entry 0 and leaves only the first of three actor slots eligible for model drawing.

### `game.c`

- `func_800123FC` → `Frame_vsync_cb`. Behavioural name, the main counterpart of Logo_vsync_cb. Game_system_init installs it through VSyncCallback, and func_80012C80 reinstalls it after restoring callbacks. It increments Frame_vsync_count and returns the volatile value.
- `func_80012938` → `Debug_install_crash_handler` (proposed). The main frame entry calls this when the debug flag is zero. Registers the exception event 0xF0000010 with func_8001246C, stores the event handle and enables it. Its caller is FAKEMATCH, and the frame fixture wraps the function.
- `func_80012424` → kept. Toggles D_80097864 when pad 1 has mask 0x0F00 and pad 2 has mask 0x2000. Its registration or caller is unverified.

### `game_8001F23C.c`

- `func_8001F740` → `Stage_refresh_entry_tables` (proposed). Refreshes the stage halfword lists, then dispatches the active stage's setup callback. Entries 5 through 17 in the StageFn table overlap the ObjCall table at D_80089820. The dispatcher's proposed name awaits a review of the shared callback types.
- `func_8001F9AC` → `Stage_set_downtown_entry_sound_id` (proposed). Updates the Downtown entry sound ID from scene flags and saved selector +0x52. D_80089820 also reaches this void(void) callback as ObjCall(ObjHdr *). Keep the numeric symbol pending callback type review.
- `func_8001FA94` → `Stage_set_city_hall_sound_ids` (proposed). Updates the first and third City Hall entry sound IDs. D_80089820 also reaches this void(void) callback as ObjCall(ObjHdr *). Keep the numeric symbol pending callback type review.
- `func_8001FBC4` → `Stage_set_lake_jyun_sound_ids` (proposed). Updates three Lake Jyun entry sound IDs. D_80089820 also reaches this void(void) callback as ObjCall(ObjHdr *). Keep the numeric symbol pending callback type review.

### `game_80031618.c`

- `func_80031824` → `Pool_defer_class20_free` (proposed). Adds the slot from D_8009F108 (stride 0x3C0) to the pending-free bits, masked by the occupied slots, and clears the first byte. The main object release step and stage actor callers hand it class 0x20 records. The existing fixture covers the address-zero sentinel and the PS1 shift count. The callers span main and stage lanes.
- `func_8003187C` → `Pool_defer_class40_free` (proposed). Adds the slot from D_800C3580 (stride 0x5A4) to the pending-free bits, masked by the occupied slots, and clears the first byte. The main object release step hands it class 0x40 records, and stage overlay callers use the same pool. The callers span main and stage lanes.
- `func_800318D8` → `Pool_defer_class60_free` (proposed). Adds the slot from D_8009CF88 (stride 0x10C) to the pending-free bits, masked by the occupied slots, and clears the first byte. The main object release step and overlay callers use the 32-slot class 0x60 pool. Its existing fixture enumerates all 32 slots. The callers span main and stage lanes.
- `func_80031930` → `Pool_defer_child_effect_free` (proposed). Adds the slot from D_800BFB20 (stride 0x10C) to the pending-free bits, masked by the occupied slots, and clears the first byte. The main object release step and effect callers release slots from the 16-slot child-effect pool. Its existing fixture checks the pending word and record byte. The callers span main and stage lanes.
- `func_800319F4` → `Pool_defer_classC0_free` (proposed). Adds the slot from D_800A2D08 (stride 0x24) to the pending-free bits, masked by the occupied slots, and clears the first byte. The main object release step releases class 0xC0 records. Its existing fixture checks the pending word and the active byte. The callers span main and stage lanes.

### `game_80031618.c`

- `func_80031A4C` → `Pool_defer_classE0_free` (proposed). Records the slot's bit in the pending word for the class 0xE0 pool at D_800BF118, masks it by in-use bits and clears the active byte. func_8002EE90 and stage overlays share the entry. The existing native fixture covers every slot.

## m7-mainname3 r1

106 main functions named, 23,708 B. 4 data symbols named. Evidence for each applied name is in [naming.md](naming.md#names).

- Documented the two game-over steps, the jump-landing action and the special-weapon debug step.
  The existing sound calls, contact record accesses and debug table signatures keep those functions on their address names.
- A camera naming trial was reverted after branchclash found overlaps in `src/main/game_80037534.c`.
- Kept the clip type 3 and type 5 names as proposals pending the D7 pointer and signed-division rulings.
  The save-restore byte layout and weapon request widths remain separate layout work.

## m7-fnname1 r1

- Named 58 FUNCTIONAL functions (92,672 B), largest first, in files no open lane branch changes. Every twin, functest, wrap and
  configure_pc.py entry follows the new name. Each name's source is its row in docs/naming.md.
  The functest label `st05_near_obj_register` became `st05_Stg_near_obj_register`, and its CARRIED row went away.
- Families got one name per copy: `Stg_watch_update` (7 overlays) and `Stg_spawn_pass` (6 overlays, plus st09 `Stg_spawn_pass_class21`).
- Proposals left (their rename would reach a file another lane claims or changes):
  main `func_80053B40` `Moji_update_windows`, `func_8003450C` `Nearobj_collide_pairs`,
  `func_80049C54` `Map_move_probe`, `func_80048EA4` `Map_height_probe`, `func_8002EE90` `Actor_pools_apply_flags`,
  `func_80029C18` `Billboard_draw`, `func_80037FB4` `Camera_view_build`, `func_80047354` `Effect_scale_start`,
  `func_8002EA50` `Spawn_list_create`, `func_8002D50C` `Effect_draw_queued` (include/stgmodel.h clashes with master),
  `func_8003AD14` (reaches game_8001F23C.c; no name proposed), and the st0e / st13 / st14 family `func_80109DEC` / `func_80105A5C` / `func_80101F2C` `Stg_entry_object_setup`.
- Kept on their address names, the behaviour not pinned down enough for an honest name: main `func_8002626C` (no caller),
  `func_80023144`, `func_80060618`, `func_80027F78`; st00 `func_80106B10` and its door family;
  st06 `func_80105D20`; st1d `func_80100920`; st14 `func_8010CDB0`.

## m7-fnname1fix r1

Placeholder parameters and locals left in fnname1's bodies, renamed (identifiers only, PS1 bytes unchanged):
- main `Map_view_draw_cells` `a`/`b`/`c`/`d` -> `pos`/`size`/`first_cell`/`frame` (the callers' `pos`, `size`, `delta`, `frame`;
  `c` is the window's first cell in the map, so `first_cell`).
- main `Mesh_draw_indexed_colours`, `Mesh_draw_sequential_colours` `w30`/`w2C` -> `colour_table`/`shade` (the colour words and the
  shade word the comments verify; the record fields `StgModelRec.w2C`/`w30` keep their offset names); `Mesh_draw_colour_attributes`
  `w30` -> `attr_table`.
- main `Map_draw_tiles` `s`/`c`/`a` -> `yaw_sin`/`yaw_cos`/`term` (`term` is reused: pitch scale, half-width, skip window base);
  `Model_split_quad` `a` -> `prim`; `Model_draw_jointed_block` `a`..`d` -> `va`..`vd` (vertex indices); `Hud_step` `a` -> `offset`.
- Left as they are (register-named transcriptions of handwritten asm, no role yet pinned down): `Map_part_slope_height`
  (`t0`..`t7`, `a2`, `a3`), `Nearobj_pair_collide` (`a0`, `a1`, `t1`..`t5`), `Contact_test_object` / `Contact_push_out`
  (`v1`, `v2`), `Map_edge_move` (`s0`, `s2`, the probe results its comment names; `e`, the per-axis distances to the edges, is kept), the `Stg_watch_update` family (`s0`, `s1`, `v0`..`v3`).

## m7-fnname1fix2 r1

The placeholders m7-fnname1fix left (its review's findings 1-5), renamed (identifiers and comments only, PS1 bytes unchanged):
- main `Contact_test_object` `v1`/`v2`/`arg` -> `object_pos`/`object_prev`/`part_index` and `Contact_push_out` `v1` -> `object_pos`
  (the names its sibling `Contact_move_target` gives the same `func_800536B0` outputs); the shared declarations and the functest wraps follow.
- main `Map_edge_move` `s2`/`s0`/`w` -> `probe_x`/`probe_z`/`probe_y` (the three axis probes its comment names) and `e` -> `edge_delta`
  there and in `Map_edge_move_nearer`; `Map_part_slope_height` `t0`/`t3`/`t4`/`t5` -> `x_lo`/`x_hi`/`z_lo`/`z_hi` (box[0..3]) and
  `t7` -> `marker` (the byte stored to scratchpad 0xFE; also in the RAMP macro). The register names in the FUNCTIONAL residue notes stay.
- main `Nearobj_pair_collide` `a0`/`a1`/`b0`/`b1` -> `first_start`/`first_end`/`second_start`/`second_end`, the walk weights
  `t5`/`t1` -> `first_start_weight`/`first_end_weight` and `t4`/`t3` -> `second_start_weight`/`second_end_weight` (the comment keeps
  the note that the second half uses the second walk's weights for the first record's points).
- `Stg_watch_update` (st00, st09, st0e, st13, st14, st1a, st1d alike) `e` -> `entry_addr`, `s0`/`s1` -> `code`/`slot` (the cursors over the
  byte pairs), `v0`..`v3` -> `pad_word_20`/`pad_word_40`/`pad_word_60`/`pad_word_e0` (the pad word of each object class, copied at the end).
- main `Map_draw_tiles` `w0`/`w1`/`r0`/`r1` -> `x_lo`/`x_hi`/`z_lo`/`z_hi` (the clamped scan bounds).
## m7-mainname4 r1

### `game_80014AC0.c`

- `func_800150E0` → `Motion_step_object` (748 B, proposal). The second entry of D_80082104 saves the transform, runs `Motion_script_run` when its countdown expires, and updates motion, scripted sound and animation. The staged rename conflicted with the motion update already on master (`fbe878c97`).
- `func_80015428` → `Title_step_scene_objects` (380 B). `Title_start_scene` starts this substate and the shared title backdrop frame helper `func_800137D4` steps it. It attempts to allocate 16 actor records, supplies their motion-script kind and advances that kind when the counter expires.
- `func_80014AC0` → `Motion_init_object` (268 B). The first entry of D_80082104 looks up the object’s stage entry and selects its script, then begins motion or selects the release state.
- `func_800153EC` → `Motion_dispatch_object` (60 B). Title_scene_motion_handlers dispatches through it to D_80082104 using the object's state byte and motion record.
- `func_800153CC` → `Motion_release_object` (32 B). State 2 of D_80082104 invokes the slot release helper `func_80031824`.
- `D_800820E0` → `Motion_script_rows` (36 B, data). The nine words in main .data at 0x800820E0 are PS1 row addresses. `Motion_init_object` chooses the row by kind (+0xC), then finds the script by actor index (+3).
- `D_80082104` → `Motion_object_handlers` (16 B, proposal). Motion_dispatch_object indexes the first three linked words to initialize, step or release the motion object. The fourth word is D_80097A08 and needs its own extent before the callback table is named.
- `D_800979FC` → `Motion_object_collision_bounds` (12 B, data). Motion_init_object stores this linked six-halfword box (-32, 32, -32, 32, -32, 0) in the record pointer at +0x78. The collision code reads the X and Z pairs and the last halfword at +0xA from that pointer.

### `game_80063058.c`

- `func_800638D8` → `Dbg_menu_step_size_choice` (720 B, proposal). The fifth debug menu dispatcher row controls SMALL and BIG. The apply step writes Player_work+0x16B, refreshes the setting and waits for CD idle. The dispatcher and definition disagree on the callback type, and b0c9084ba edits the same definition.

### `game_8001DDE4.c`

- `func_8001E068` → `Scene_release_spawned_actors` (420 B, proposal with comments and locals). Walks `Scene_spawned_actor_mask` and releases each tracked actor through its class-specific handler. The st19 and st1b callers are in overlay units.
- `func_8001E20C` → `Scene_release_spawned_actor` (388 B, proposal with comments and locals). Releases one actor tracked by `Scene_spawned_actor_mask` and clears its bit. Callers include the st08, st11, st12, st19 and st1b overlays.
- `func_8001E83C` → `Math_heading_between_xz` (300 B, proposal). Computes the heading from two XZ pairs using the quadrant table and catan. Its signed shifts need a ruled form and a byte comparison before renaming.
- `func_8001E6C0` → `Camera_init_scene_motion` (292 B, comments/locals only). Captures the current camera eye and angles and initializes the fixed-point offsets and rates for mode 3. The camera worker func_8001E550 adds the supplied offsets to the eye before building the view when the follow-target byte is clear. Decomp's game_800485E4.c passes coordinates from request records, and the stage overlays and PC wraps also reference the name.
- `func_8001F070` → `Scene_step_script_record` (232 B, comments/locals only). The scene step in game_envelope.c and the st19 script handler call it once per frame. It advances at the duration halfword and tracks the two selector bytes. The rename reaches decomp's game_800485E4.c and overlay callers.
- `func_8001DF10` → `Scene_spawn_list` (220 B, proposal). Spawns the entire list, tracks each new slot and clears its actor's mask 0x20. The assignment in its loop test is a documented register-allocation device.
- `func_8001EAE8` → `Scene_spawn_record` (176 B, comments/locals only). Spawns one record, with slot at byte 0 and kind at byte 1. Shared overlay callers keep the name proposed.
- `func_8001DDE4` → `Scene_start_transition` (160 B, comments/locals only). The st00 flag dispatcher and st18 transition routine pass a mode to publish in the active transition record. The rename reaches decomp's game_800485E4.c and many overlays.
- `func_8001F158` → `Scene_advance_script_record` (132 B, comments/locals only). The st17 and st19 scene handlers call it to advance the active eight-byte record immediately. A rename reaches overlay declarations, calls and the PC wrapper.
- `func_8001DFEC` → `Scene_spawn_list_entry` (124 B). Calls `func_8001EAE8` for the selected spawn entry and records the actor in the table and mask consumed by `func_8001E068`.
- `func_8001EB98` → `Scene_spawn_preserving_slot` (116 B, comments/locals only). The st0f caller uses the returned actor while st13 uses the spawn side effect. The helper restores the overwritten PS1 address for the specified slot. The rename reaches those and other overlays.
- `func_8001E3F0` → `Scene_add_fade_step` (112 B, comments/locals only). Adds a table step to the fade level, clamps it and refreshes the darkened palette. The function has overlay callers and PC wraps.
- `func_8001E460` → `Scene_update_paired_slot_flags` (100 B, comments/locals only). Sets the flag at slot + 0x7E0 if the primary enable is set and the flag at slot + 0x7C0 if both enables are set, clearing the corresponding flags otherwise. A textual rename would reach FAKEMATCH func_8001E4C4.
- `func_8001E390` → `Scene_select_flag` (96 B, comments/locals only). The st0d caller selects flag 0x2EA and the takeoff path selects 0x2EB. The branch within the loop sets the chosen flag and clears every other flag in the group. The rename reaches multiple overlay callers.
- `func_8001DE84` → `Scene_check_skip_request` (88 B, comments/locals only). Scene handlers test the pad press and the override or scene-specific flag before taking their skip path. Several stage overlays call this entry.
- `func_8001F1DC` → `Scene_reset_script_counters` (48 B, comments only). Clears the per-record frame count and both selector bytes and counters. The st03 and st0a callers reset them when starting scenes. Stage-overlay callers and the PC wrap keep the name proposed.
- `func_8001F20C` → `Scene_start_script` (48 B, proposal). Installs the first 8-byte script record and the stop-word address, then copies the first record's two selector bytes. Callers include st15, st1b and st1e.
- `func_8001DEE4` → `Scene_clear_spawn_tracking` (44 B, comments/locals only). Clears the tracked slot mask and the 32 saved actor words. Shared overlay callers keep the name proposed.
- `func_8001E7E4` → `Camera_set_motion_position` (44 B, proposal). Stores the position triple that the camera worker `func_8001E550` reads and that `func_8001E6C0` initializes. The signed left shifts flagged by extentlint need a separate body edit.
- `func_8001E810` → `Camera_set_motion_angles` (44 B, proposal). Stores the three words that `func_8001E6C0` initializes from the camera’s 12-bit angles. The signed left shifts flagged by extentlint need a separate body edit.
- `func_8001DEDC` → `Scene_idle_handler` (8 B). The empty body is the filler at address 0x8001DEDC in overlay handler tables. The title dispatcher uses the TitleCtl signature and the Stage and s32 dispatchers use the PC typed twins described in docs/pc-port.md.
- `D_800ACD40` → `Scene_spawned_actor_addresses` (124 B, proposal). The spawn, release and clear routines use 32 PS1 address words. The last word has its own linked symbol D_800ACDBC. A bounded declaration must cover the pair.
- `D_800891B4` → `Scene_fade_level_steps` (60 B, data). func_8001E3F0 adds the selected halfword as a signed step, clamps to 0..255 and refreshes the palette. The linked label spans 30 halfwords.
- `D_800988E8` → `Scene_spawned_actor_mask` (4 B, data). One word at 0x800988E8. Scene_spawn_list_entry records the actor in bit 31 minus its slot; func_8001E068 and func_8001E20C clear the bit after dispatching the corresponding actor.

### `game_envelope.c`

- `func_80068388` → `Scene_step_takeoff_row_03` (276 B). Row 0x03 of `Scene_takeoff_handler_rows` sequences actor slot 1 by the row timer and writes its final palette and part bytes.
- `func_80068BE4` → `Scene_step_takeoff_row_13` (212 B). Row 0x13 of `Scene_takeoff_handler_rows` selects request 1 and changes actor slot 1 from phase 9 to phase 0xA.
- `func_8006890C` → `Scene_step_takeoff_row_0D` (140 B, proposal). Row 0x0D of `Scene_takeoff_handler_rows` selects request 0 and resets actor slot 0 to phase 1 on entry. The table has a separate handler with the same body in row 0x0F. The inherited signed temporary copies the actor's current flag byte before clearing mask 0x02. That form needs a ruling or a separate body edit.
- `func_80068998` → `Scene_step_takeoff_row_0E` (140 B). Takeoff handler row 0x0E at 0x8009040C selects request 1 and starts actor slot 2 in phase 6.
- `func_80068A24` → `Scene_step_takeoff_row_0F` (140 B, proposal). Row 0x0F of `Scene_takeoff_handler_rows` repeats row 0x0D’s request 0 and actor visibility changes via a distinct handler address. The inherited signed temporary copies the actor's current flag byte before clearing mask 0x02. That form needs a ruling or a separate body edit.
- `func_80068AB0` → `Scene_step_takeoff_row_10` (140 B). Row 0x10 of `Scene_takeoff_handler_rows` selects request 1, clears slot 0’s low flags, starts slot 1 in phase 8 and enables slots 1 and 2.
- `func_800687D8` → `Scene_step_takeoff_row_08` (132 B). Takeoff handler row 0x08 at 0x800903DC starts slot 1 in phase 6 and switches slot 2 to phase 3 at tick 0x66.
- `func_80068B3C` → `Scene_step_takeoff_row_11` (132 B, proposal). Takeoff handler row 0x11 at 0x80090424 selects request 0 and moves the visibility mask to actor slot 0. The inherited signed temporary copies the actor's current flag byte before clearing mask 0x02. That form needs a ruling or a separate body edit.
- `func_80068760` → `Scene_step_takeoff_row_07` (120 B). Takeoff handler row 0x07 at 0x800903D4 initializes actor slots 2 and 1, then returns slot 2 to phase 0 at tick 0x11.
- `func_8006849C` → `Scene_prepare_takeoff_entry_2` (108 B, proposal). Takeoff handler row 0x04 at 0x800903BC selects request 2 when the scene word at +0xC is zero and clears the visibility mask on actor slots 1 and 2. The inherited signed temporary copies the actor's current flag byte before clearing mask 0x02. That form needs a ruling or a separate body edit.
- `func_80068344` → `Scene_step_takeoff_row_02` (68 B). Takeoff handler row 0x02 at 0x800903AC puts actor slot 2 in phase 1 on its first tick.
- `func_80068728` → `Scene_step_takeoff_row_06` (56 B). Takeoff handler row 0x06 at 0x800903CC starts actor slot 2 in phase 1, clears +0x64 and sets slot 3's byte +0xE.
- `func_8006885C` → `Scene_step_takeoff_row_09` (48 B). Takeoff handler row 0x09 at 0x800903E4 starts actor slot 2 in phase 4 on its first tick.
- `func_8006888C` → `Scene_make_takeoff_pool_slot` (48 B). Takeoff handler row 0x0A at 0x800903EC calls st18's func_80101D94 at tick 0x0A to allocate and initialize a kind-1 pool slot. The PC build calls the st18_pool_slot_make hook.
- `func_800688BC` → `Scene_step_takeoff_row_0B` (40 B). Takeoff handler row 0x0B at 0x800903F4 starts actor slot 2 in phase 5 on its first tick.
- `func_800688E4` → `Scene_step_takeoff_row_0C` (40 B). Takeoff row 0x0C at 0x800903FC starts actor slot 1 at phase 7 with its step byte cleared.
- `func_80068CB8` → `Scene_step_takeoff_row_14` (40 B). Takeoff row 0x14 at 0x8009043C starts actor slot 2 at phase 7 with its step byte cleared.
- `func_80068BC0` → `Scene_step_takeoff_row_12` (36 B). Takeoff row 0x12 at 0x8009042C sets the step byte of actor slot 0 to 2 on entry.
- `func_80068DA4` → `Scene_idle_takeoff_hook` (8 B). `Scene_step_flutter_takeoff` calls this empty hook when the scene word at +0x14 is 0x4680.

### `game_8003545C.c`

- `func_80035508` → `Nearobj_project_and_clear_vertices` (232 B, proposal). Projects object +0xBC for each occupied near slot selected by D_80098798 and clears both words at +0xBC and +0xC0. The FAKEMATCH definition has an inherited frame pad and FUNCTIONAL func_80034EB8 calls it.

### `game.c`

- `func_800137D4` → `Title_update_scene_frame` (188 B, proposal). The title menu, continue states and Title_draw_backdrop call this per-frame helper. It steps the active title objects and camera, then links the large ordering table behind slot 4 of the active display buffer. The live master comment update from 27fd50557 conflicts with renaming the adjacent definition in game.c.
- `func_80012E10` → `Thread_open_slot` (136 B, proposal). Opens a BIOS thread with the supplied entry and the selected slot's stack and global pointers, then marks the slot ready. FAKEMATCH func_80011C90 calls it.
- `func_800131FC` → `Boot_run_task` (112 B, proposal). Initializes the two-byte task record and dispatches Boot_task_handlers, yielding after each step. FAKEMATCH func_80011C90 installs it in the boot thread slot.
- `func_80012ECC` → `Thread_exit` (88 B, proposal). Frees the running slot, closes its BIOS thread and switches to thread 0. The loading and fade tasks in active game_80017618.c call it.
- `func_80012424` → `Debug_toggle_trap_flag` (72 B). When pad 1 holds mask 0x0F00 and pad 2 holds mask 0x2000, it toggles the low bit of D_80097864. The frame loop checks that flag before entering the debug break 1,0 path. The caller is unverified.
- `func_80012E98` → `Thread_yield_to_scheduler` (52 B, proposal). Publishes the yield value and state 1 in the running slot and switches to thread 0. Active game_800155A4.c and game_80017618.c call it.
- `func_80012F78` → `Thread_request_reopen` (44 B, proposal). Sets Thread_reopen_pending and switches to the main thread. The scheduler consumes the pending flag and the saved entry. The source and fixture references include active main and overlay callers.
- `func_80012FA4` → `Thread_set_slot_flag_40` (36 B). Thread routine table word 5 at 0x80080884 sets the selected slot's state mask 0x40. The scheduler's ready, running and blocked checks compare the entire state, so the mask changes eligibility.
- `func_80012FC8` → `Thread_clear_slot_flag_40` (36 B). Thread routine table word 6 at 0x80080888 clears the same state mask as Thread_set_slot_flag_40, preserving the other bits.
- `func_80013418` → `Boot_idle_task_state` (8 B). Boot_task_handlers row 2 at 0x8008089C returns without reading the task record or advancing its state. The boot task yields after the call.
- `D_800808D0` → `Title_scene_tile_uvs` (128 B, proposal). Title_start_scene passes this to func_800371A0. The linked prefix holds 16 UV/CLUT pairs, and Tile_faces reads such pairs from D_800BADB0. The callee copies 256 bytes through the adjoining title state table. Resolve the bounded source of the whole copy before renaming.
- `D_800808A8` → `Title_scene_environment` (40 B, data). Title_start_scene passes the full 0x28-byte record to func_800371A0. The callee copies the record and uses +0x20..+0x22 for the far colour, +0x23 for scratchpad +0x78 and +0x24 for fog start.
- `D_80080870` → `Thread_routine_defaults` (36 B, proposal). The nine linked words are routine addresses copied to THREAD_ROUTINES by FUNCTIONAL func_80012BC4. Renaming the source would alter that body.
- `D_800979BC` → `Debug_memory_halfword_row_format` (28 B, data). Debug_mem_view_draw passes the linked %08x %04x %04x %04x %04x format with one memory row address and four halfwords. The linked string and its padding occupy 28 bytes, and the PC fixture injects distinct formats at the symbols and checks the resulting text.
- `D_80097864` → `Debug_trap_enabled` (24 B, proposal). Debug_toggle_trap_flag toggles bit 0 of the first word. The FAKEMATCH frame loop reads that word before break 1,0. The linked symbol spans more than the word used here.
- `D_800979AC` → `Debug_memory_word_row_format` (16 B, data). Debug_mem_view_draw passes the linked %08x %08x %08x format to the text formatter with one memory row address and two words. The linked string and its padding occupy 16 bytes, and the PC fixture injects distinct formats at the symbols and checks the resulting text.
- `D_800979DC` → `Title_scene_camera_eye` (16 B, data). func_800137D4 passes this linked four-word vector (0, -224, 512, 0) as the eye. func_80038370 copies all 16 bytes to the camera state and uses the first three words in the view calculation.
- `D_800979EC` → `Title_scene_camera_target` (16 B, data). func_800137D4 passes this linked four-word vector (0, -448, -512, 0) as the target. func_80038370 uses the first three words to compute the view direction from Title_scene_camera_eye.
- `D_80098158` → `Thread_reopen_entry` (8 B, proposal). The scheduler uses the first word as the saved PS1 entry address for a reopen. The label is also at BSS_START and spans a second word.
- `D_800808A0` → `Title_scene_motion_handlers` (4 B, data). The sole word at 0x800808A0 is the address of Motion_dispatch_object. The kind table at 0x800808A4 points here.
- `D_800808A4` → `Title_scene_kind_handlers` (4 B, data). Title_start_scene installs this one-word list of handler-table addresses at scratchpad +0x58. Its sole word points to Title_scene_motion_handlers; the stage object dispatcher indexes it by kind before selecting the handler by substate.
- `D_800979D8` → `Thread_reopen_pending` (4 B, data). func_80012F78 sets this request before switching to the main thread. The scheduler in func_80012C80 clears it and reopens the running slot with the saved entry address.
- `D_800988D8` → `Debug_exception_event_handle` (4 B, data). The word at 0x800988D8 receives the OpenEvent handle for exception event 0xF0000010 in func_80012938. The next call enables the same handle.
- `D_80098B1C` → `Boot_task_state` (1 B, proposal). func_800131FC clears both bytes of TaskStateRec and passes it to the dispatch handler. The linked label covers the first byte and the D1 absolute-extern configuration names that label.

### `game_8002C794.c`

- `func_8002CFA4` → `Stage_reset_low_work` (96 B). `Title_start_scene` and the alternate stage frame step call it to clear low stage work and the quad queue count, then restore scratchpad state.

### `game_80043F34.c`

- `func_80045074` → `StgFx_dispatch_scaled_sprite` (60 B, proposal). D_80089858[0x84] at 0x80089A68 dispatches here. The outer ObjCall takes ObjHdr *, while the C definition takes u8 *. The inner StgFxFn uses the typed StgFx record.
- `func_8004492C` → `StgFx_idle_effect_substate_1` (8 B, proposal). `D_8008A214` row 1 at 0x8008A218 is empty. The dispatcher passes the effect record as an ObjFn argument while the definition takes no arguments.
- `func_80044934` → `StgFx_idle_effect_substate_2` (8 B, proposal). `D_8008A214` row 2 at 0x8008A21C is empty. The dispatcher passes the effect record as an ObjFn argument while the definition takes no arguments.
- `func_80044AA0` → `StgFx_idle_growing_model_3` (8 B). `StgFx_growing_model_handlers` state 3 at 0x8008A22C takes the effect record and returns without changing it.
- `func_80044AA8` → `StgFx_idle_growing_model_4` (8 B). `StgFx_growing_model_handlers` state 4 at 0x8008A230 takes the effect record and returns without changing it.
- `D_8008A378` → `StgFx_spray_phase_words` (512 B, data). The 128 words in main .data at 0x8008A378 form four 32-word tables. StgFx_refill_spray_entries selects five words per table with the scratchpad phase and a stride of ten, as checked by its PC fixture.
- `D_8008A578` → `StgFx_spray_repeat_words` (48 B, proposal). StgFx_refill_spray_entries duplicates each of the first six source words four times. The purpose of the latter six linked words is unverified.
- `D_8008A6A8` → `Stage_pickup_handlers` (32 B, data). Stage_pickup_update indexes eight linked words by the pickup state at +8. The rows point to start, move, wait, blink, free, take hop, take rise and take end.
- `D_8008A240` → `StgFx_animated_sprite_frame_holds` (8 B, data). StgFx_init_animated_sprite takes the first hold, and func_80044BA0 selects later holds by frame index for byte +0xB. The six active frames each hold for one tick.
- `D_8008A248` → `StgFx_animated_sprite_radii` (8 B, data). StgFx_init_animated_sprite sets the radius halfword at +0x24 from entry zero. func_80044BA0 selects subsequent radii by the elapsed tick byte +9.
- `D_8008A278` → `StgFx_scaled_sprite_frame_holds` (8 B, data). StgFx_init_scaled_sprite starts with entry zero, and func_80045170 loads the next hold into f0B by step. The six active frames each hold for one tick.
- `D_8008A280` → `StgFx_scaled_sprite_radii` (8 B, data). StgFx_init_scaled_sprite and func_80045170 select a base radius by elapsed tick, multiply by the signed scale byte f0C, then shift right four for f24.
- `D_80097EE0` → `Stage_pickup_base_scales` (8 B, proposal). The four halfwords supply pickup field +0x3E by type. The shrink step subtracts one eighth of the same value. FUNCTIONAL pickup bodies reference it.
- `D_800986D0` → `StgFx_cached_spray_phase` (8 B, proposal). StgFx_refill_spray_entries stores the scratchpad phase in the first word. The spray update compares that word with scratchpad +2. The second word's use is unverified.
- `D_80097DE0` → `StgFx_entry_lookup_kinds` (4 B, data). The four linked bytes are 0x80, 0x8B, 0x8C and 0x80. StgFx_init_effect selects one by f0E as the entry lookup kind at +2. The stage entry lookup func_8002FA38 compares this record byte with the entry kind, then the initializer restores 0x80.
- `D_80097DF0` → `StgFx_shot_effect_defaults` (4 B, proposal). The initializer reads two 12-byte variant rows through the typed defaults declaration. The linked label covers the first word of the split rows.
- `D_80097EE8` → `Stage_pickup_sprite_radii` (4 B, data). Stage_pickup_update selects one of the four linked bytes (12, 16, 24, 32) by the pickup type at +0xA and stores it in the queued quad at +0x18. The queue renderer func_8002D50C uses the word at +0x18 to offset both projected axes.
- `D_8008A138` → `StgFx_effect_fade_defaults` (2 B, proposal). StgFx_init_effect selects a pair of halfwords for f44 and f46 by effect kind and f0D. The first halfword is a separate linked label and the other label covers the remaining 110 bytes.
- `D_80097EC0` → `Stage_pickup_frame_uvs` (2 B, proposal). The pickup renderer loads four texture halfwords per frame from D_80097EC0, D_80097EC2, D_80097EC4 and D_80097EC6. The 32 bytes span four linked labels, with three two-byte extents.
- `D_8008A234` → `StgFx_animated_sprite_uvs` (1 B, proposal). The kind 0x82 sprite reads six pairs via two labels at D_8008A234 and D_8008A235. The split needs a bounded six-pair declaration.
- `D_8008A26C` → `StgFx_scaled_sprite_uvs` (1 B, proposal). The kind 0x84 sprite reads six pairs via two labels at D_8008A26C and D_8008A26D. The split needs a bounded six-pair declaration.
- `D_80097DE4` → `StgFx_sprite_phase_holds` (1 B, proposal). The setup and later countdown reads use three four-byte rows by variant. The first byte is a separate label and needs a bounded table view with the adjoining labels.

### `game_8002037C.c`

- `func_8002037C` → `Debug_clear_text_queue` (44 B, proposal). `Game_system_init` calls this after the display and trigonometry setup. It resets the queue end to the start of the text buffer, clears its first byte and clears the two debug state bytes. Renaming the adjacent definition conflicts with the two comment updates in master 0905f5a89.

### `game_8001DD88.c`

- `func_8001DD88` → `Load_read_stream_halfword` (56 B, proposal). Reads the next two bytes from the saved stream address, advances that address, stores the shared byte pair and returns the signed halfword. The inherited FAKEMATCH form preserves store order for overlaps.
- `func_8001DDC0` → `Load_copy_halfword` (36 B). Copies two source bytes into the shared pair used by the loader's stream reader `func_8001DD88` and returns the signed halfword.

### `game_80063BA8.c`

- `func_80063BA8` → `Scene_clear_player_request` (32 B, proposal). Clears the three words of the request record stepped by func_80063C30. Active callers include game_800155A4.c and game_8005ECE0.c, and master changes the same definition to use ReqRec.

### `game_8001F23C.c`

- `func_8001F820` → `Stage_idle_entry_setup` (8 B, proposal). Raw table words at 0x8008980C, 0x80089810 and 0x80089814 target the empty handler through StageFn. The word at 0x80089830 targets it through ObjCall. Its C definition takes ObjHdr *.
- `D_800893BC` → `Stage_sound_id_lists` (792 B, proposal). Stage_main_step and the entry routines index the first 31 words to find the halfword sound-bank ID and entry IDs. The linked extent includes other data.
- `D_80089714` → `Stage_overlay_init_handlers` (124 B, data). The 31 words at 0x80089714 are overlay code addresses indexed by Game_stage in Stage_main_step, including st00 func_80100324 and st18 Stg_install_object_tables. Those two handlers install pointers for the current stage in scratchpad.
- `D_80089790` → `Stage_overlay_entry_handlers` (124 B, data). The 31 words at 0x80089790 are overlay code addresses indexed by Game_stage in func_8001F3C8. Slots 0, 1 and 0x18 point to their overlays’ Stg_entry_setup routines, which set up the selected entry.
- `D_800896D4` → `Stage_reverb_presets` (64 B, data). Stage_main_step passes the halfword indexed by Game_stage to func_80019F94, which selects the four-byte reverb settings record used by the sound worker. Main .data contains 32 halfwords including the final zero.
- `D_80089208` → `Stage_player_slot_sound_ids` (28 B, data). The linked table holds 14 halfword sound IDs. func_8001F5E4 selects by the player slot at +0x172 when it is at least 2; func_80062CF0 stores the selected slot from the corresponding 14-row menu.
- `D_8008980C` → `Stage_entry_setup_handlers` (20 B, proposal). func_8001F740 selects by Game_stage. The 31 logical words span linked slots 0–4 here, slots 5–18 at D_80089820 and slots 19–30 at D_80089858. The symbols also serve object callbacks with different dispatch types.
- `D_80089200` → `Stage_player_headwear_sound_ids` (4 B, data). The linked halfwords are 0x1C and 0x1B. func_8001F5E4 indexes them by Player_work +0x16A and queues a changed ID. The second debug menu selector func_80063334 writes that byte from the HELMET and HAIR rows at 0x8008DCF4.
- `D_80089204` → `Stage_player_mode_sound_ids` (4 B, data). The linked halfwords are 0x1F and 0x20. func_8001F5E4 indexes the pair by the signed Player_work +0x16B byte shifted right by one. The setting handler func_8005F9E8 toggles that byte’s bit 1.
- `D_80089248` → `Stage_halfword_copy_rows` (4 B, proposal). Stage_copy_halfwords reads a 12-byte count/source/destination row per stage. The first linked symbol covers only the initial count word. A bounded view requires reconciling the split labels.
- `D_800981BC` → `Stage_cardon_forest_bank_id` (2 B, data). The stage sound pointer at 0x800893C8 selects the Cardon Forest halfword list at 0x800981BC. Stage_set_cardon_forest_sound_ids writes its first halfword, and Stage_main_step reads it as the bank ID.
- `D_800981BE` → `Stage_cardon_forest_entry_0_sound_id` (2 B, data). The first entry sound ID, one halfword after the Cardon Forest bank ID. Stage_set_cardon_forest_sound_ids writes it, and Stage_main_step reads list[entry + 1] for entry 0.
- `D_800981C0` → `Stage_cardon_forest_entry_1_sound_id` (2 B, data). The entry 1 sound ID, two halfwords after the Cardon Forest bank ID. Stage_set_cardon_forest_sound_ids writes it, and Stage_main_step reads list[entry + 1] for entry 1.
- `D_800981D0` → `Stage_apple_market_bank_id` (2 B, data). The stage sound pointer at 0x800893CC selects the Apple Market halfword list at 0x800981D0. Stage_set_apple_market_sound_ids writes its first halfword, and Stage_main_step reads it as the bank ID.
- `D_80098208` → `Stage_attract_demo_entry_5_sound_id` (2 B, data). In the linked sound table’s stage 0x07 row, func_8001FB24 writes the halfword at index 6. Stage_main_step uses that index for the entry 5 sound ID.
- `D_8009820A` → `Stage_attract_demo_entry_6_sound_id` (2 B, data). In the linked sound table’s stage 0x07 row, func_8001FB24 writes the halfword at index 7. Stage_main_step uses that index for the entry 6 sound ID.
- `D_8009820C` → `Stage_attract_demo_entry_7_sound_id` (2 B, data). In the linked sound table’s stage 0x07 row, func_8001FB24 writes the halfword at index 8. Stage_main_step uses that index for the entry 7 sound ID.
- `D_8009820E` → `Stage_attract_demo_entry_8_sound_id` (2 B, data). In the linked sound table’s stage 0x07 row, func_8001FB24 writes the halfword at index 9. Stage_main_step uses that index for the entry 8 sound ID.
- `D_80098236` → `Stage_clozer_woods_sub_gate_entry_0_sound_id` (2 B, data). In the linked sound table’s stage 0x0A row, func_8001FB8C writes the halfword at index 1. Stage_main_step uses that index for the entry 0 sound ID.
- `D_8009823E` → `Stage_lake_jyun_entry_2_sound_id` (2 B, data). In the linked sound table’s stage 0x0B row, func_8001FBC4 writes the halfword at index 3. Stage_main_step uses that index for the entry 2 sound ID.
- `D_8009827C` → `Stage_yass_plateau_bank_id` (2 B, data). The linked sound table’s stage 0x10 row points to this halfword list. func_8001FD3C writes the first halfword, used by Stage_main_step as the bank ID.
- `D_8009828C` → `Stage_clozer_woods_bank_id` (2 B, data). The linked sound table’s stage 0x11 row points to this halfword list. func_8001FD90 writes the first halfword, used by Stage_main_step as the bank ID.
- `D_8009828E` → `Stage_clozer_woods_entry_0_sound_id` (2 B, data). The linked stage 0x11 sound row at 0x80089400 points to the halfword list at 0x8009828C. func_8001FD90 selects 0x9F, 0xA0 or 0xA1 for index 1, which Stage_main_step reads as entry 0’s sound ID.
- `D_800982FA` → `Stage_cardon_forest_flutter_entry_0_sound_id` (2 B, data). In the linked sound table’s stage 0x1B row, func_8001FDE4 writes the halfword at index 1. Stage_main_step uses that index for the entry 0 sound ID.
- `D_800982FC` → `Stage_cardon_forest_flutter_entry_1_sound_id` (2 B, data). In the linked sound table’s stage 0x1B row, func_8001FDE4 writes the halfword at index 2. Stage_main_step uses that index for the entry 1 sound ID.

### `game_80031618.c`

- `D_80097CF4` → `Bearing_default_target` (8 B, proposal). The linked eight bytes are an all-zero SVECTOR. FUNCTIONAL func_80031F84 uses it for the fallback bearing.

### `game_8003B8B0.c`

- `D_80089F04` → `Stage_choice_groups` (32 B, proposal). Stage_choice_set in active game_80037534.c uses the signed byte for the stage as the packed choice group and checks the negative sentinel. Renaming reaches that unit.
- `D_80097D74` → `Stage_city_hall_level_choices` (28 B, proposal). func_8003BA58 selects seven choices from one of four rows by City Hall's computed level. Active game_80037534.c also declares this linked label.
- `D_80089F7C` → `Stage_downtown_reset_tag` (4 B, data). The linked word is 0x00040000. In Downtown, func_8003BC44 passes it as the object tag to func_8003BD0C for the counter at Game_stage -0x1C.
- `D_80089F80` → `Stage_downtown_count_tag` (4 B, data). The linked word is 0x81000000. In Downtown, func_8003BC44 passes it as the first object tag to func_8003BDC0 for the count byte at Game_stage +0x16.
- `D_80089F84` → `Stage_city_hall_reset_tag_0` (4 B, data). The linked word is 0x00040000. In City Hall, func_8003BC44 passes it as the object tag to func_8003BD0C for the counter at Game_stage -0x28.
- `D_80089F88` → `Stage_city_hall_reset_tag_1` (4 B, data). The linked word is 0x00020000. In City Hall, func_8003BC44 passes it as the object tag to func_8003BD0C for the counter at Game_stage -0x24.
- `D_80089F8C` → `Stage_city_hall_reset_tag_2` (4 B, data). The linked word is 0x00030000. In City Hall, func_8003BC44 passes it as the object tag to func_8003BD0C for the counter at Game_stage -0x20.
- `D_80089F90` → `Stage_city_hall_count_tag` (4 B, data). The linked word is 0x81000000. In City Hall, func_8003BC44 passes it as the first object tag to func_8003BDC0 for the count byte at Game_stage +0x17.

## m7-mainname6 r1

The three deferred merge-preflight retries and three boot and scheduler names
cover six MATCHING functions (1,572 B). The names follow the linked dispatch
tables and the code that calls or is called by each function.

- `game_80014AC0.c`: `func_800150E0` → `Motion_step_object` (748 B).
  State 1 in `D_80082104` advances the motion script on countdown expiry
  and updates position, sound and animation. The parameter spellings
  `rec` and `sub` preserve the inherited layout annotations.
- `game.c`: `func_80012C80` → `Thread_slots_run` (400 B).
  The frame loop invokes a pass over four slots. The pass checks
  each slot's state and countdown and handles pending reopens.
- `game.c`: `func_800137D4` → `Title_update_scene_frame` (188 B).
  The title screen states call the helper to step objects, update
  the camera and link the large ordering table to display slot 4.
  The PC equivalence fixture and its registrations use the new name.
- `game.c`: `func_800131FC` → `Boot_run_task` (112 B).
  The frame entry starts it in slot 0. It clears the two-byte task
  state, dispatches `Boot_task_handlers` and yields between steps.
- `game.c`: `func_80012938` → `Debug_install_crash_handler` (80 B).
  The boot system initialization registers and enables the BIOS
  exception event with `func_8001246C` as handler.
- `game_8002037C.c`: `func_8002037C` → `Debug_clear_text_queue` (44 B).
  System initialization invokes it to reset the queue end to the
  text buffer and to clear the first byte and two debug state bytes.

The data names and their recorded extents come from the same linked layout.

- `game.c`: `Debug_crash_header_rows` contains three eight-byte crash
  header records. `Debug_crash_hex_format` is the eight-byte linked
  extent containing the `%08x` format. `Debug_exception_name_table`
  contains sixteen PS1 string addresses. `Thread_routine_defaults`
  contains nine routine addresses that scheduler setup copies to RAM.
- `game_8001DDE4.c`: `Scene_script_record_address`, `Scene_script_total_frames`
  and `Scene_script_first_selector_frames` are three separate four-byte
  state words. `func_8001F20C` stores the record address. The step and advance
  helpers maintain the total and first-selector durations.
- `game_80043F34.c`: `StgFx_spray_angle_steps` contains seventeen halfwords
  indexed by the capped count. `StgFx_spray_type_rows` contains six rows of
  sixteen type bytes, ranging from zero through five. Those types index the
  six halfwords of `StgFx_spray_horizontal_speeds`. Both bursts in
  `func_80046B34` choose from seven linked rows in `Stage_pickup_spray_type_rows`.
- `game_8001F23C.c`: seven two-byte stage bank IDs name the first halfword
  at their respective linked stage sound pointers. The corresponding
  `Stage_main_step` bank lookup reads that halfword. The following entry
  IDs and adjoining extents keep their current declarations.

Comment and local-name work covers the FAKEMATCH frame loop and actor
allocator, and the FUNCTIONAL crash screen, scene camera and boot title
starter. Their proposed names stay in the registry. The heading table
name is a proposal because its use in `func_8001E83C` exposes an inherited
signed shift. The pickup scale proposal stays open because type 4 in
`func_80046B34` reads past the four-halfword linked extent into the
sprite radii. The pickup horizontal speed lookup likewise reads type 4
from its neighboring vertical speed table.

## m7-restorename1 r1

Named 14 main functions (4,452 B) and one data symbol, including the save restore routine with its
documented adjacent-byte store. Matched plain local forms in actor dispatch,
door fade and message commands, typed matrix and homing vector copies, and typed HUD and sound position reads.
Used unsigned word arithmetic for the homing position updates and squared sound distance.
`Status_pair_draw` remains a proposal under the same-file frame sibling rule.
## m7-mainform2 r1

Lane1's m7-mainname4 r1 identified the camera position and angle setters from the triples consumed by the camera motion worker. The setters at 0x8001E7E4 and 0x8001E810 match with unsigned fixed-point shifts.

Lane1's m7-mainname6 r1 identified the 16-byte quadrant base angle table at 0x800891F0. The linked heading calculation selects a 32-bit base angle from the signs of the X and Z deltas, then adjusts it by the calculated angle. The table's consumer matches after defining its signed fixed-point arithmetic. The heading function name remains a proposal because its st1a caller is under a lane1 claim.

Lane1's m7-mainname4 r1 identified takeoff rows 0x04, 0x0D, 0x0F and 0x11 by the linked handler table and actor flag stores. Row 0x04 requests entry 2, and the other three request entry 0. The distinct handler addresses, including the equal bodies in rows 0x0D and 0x0F, match with a word mask shared by the two visibility-flag stores.
## m7-shlname4 r1
- Tier: shl_07 `func_800D8840` MATCHING -> FAKEMATCH(frame-pad): its unused `shared_frame_slot[6]` (48 B frame, sp+16..39) has
  only an other-overlay witness (shl_04 `Shl04_initialize_follow`). `Stg_dispatch_state` also has a frame, 24 bytes with `ra` at
  sp+16, too small for the gap; `Shl07_attract_effects` (112 B) is the other function with a local area large enough to examine,
  and it uses the candidate gap (its locals start at sp+16). New functest `shl_07_func_800D8840`. Its proposed name `Shl07_initialize_attraction` stays a proposal.
- Named (FUNCTIONAL, proposals applied): support `func_801D9C74` -> `Support_draw_weapon_list`, `func_801DA7DC` ->
  `Support_draw_weapon_gauge` (m7-shlname2); shl_0d `func_800D8D08` -> `Shl_append_beam_segments` (new; it appends each beam
  segment as a near-object pair through `func_8003430C`); shl_09 `func_800D8F50` -> `Shl09_update_attachment_matrix` (m7-shlname2;
  the solsw92 `Shl09_register_attached_effect` row marked superseded); logo `func_80011DA8` -> `Logo_fade_setup` (m7-shlname2).
  Functest files, labels and symbols follow; ruling records (`docs/lane-rules-functions.md`, `docs/ruling-candidates.md`) and the
  `docs/hard*.md` logs keep the address names.
- Left: shl_06 `func_800D8854` and shl_0a `func_800D8A88`, which swfix's m7-fnname2 claims and names.

## m7-fnname2 r1

fnname1fix2's backlog of placeholders in fnname1's bodies, renamed (identifiers and comments only, PS1 bytes unchanged):
- main `Nearobj_pair_collide`: `fa`/`fb` -> `first_flags`/`second_flags` (the flag halfwords), `sa`/`sb` -> `first_radius`/`second_radius`
  (their low 9 bits), `ma`/`mb` -> `first_merge`/`second_merge` (bits 10..9), `stepA`/`stepB` -> `first_step`/`second_step`, `gi`/`gj` ->
  `first_gword`/`second_gword` (the `D_800A32E0[]` words the comment calls G words), `h` -> `hit_pos` (the halfwords stored at +8).
- main `Map_part_slope_height`: `a2`/`a3` -> `from_h`/`to_h` (box[4], box[5], the slope's two end heights), `t2` -> `height` (the result),
  `h` -> `rise`, `q` -> `span` (also in the RAMP macro). The register names in the FUNCTIONAL residue note stay.
- main `Map_edge_move_nearer`: its comment now uses the parameter names `pos`, `pos2`, `flags`.
- main `Contact_test_object`: `o`/`t` -> `object_rec`/`target_rec`, `m` -> `rot_matrix`, `r` -> `result`, `y` -> `new_height`, `h` -> `height`;
  `include/actorhit.h` gives `func_800536B0` and `Contact_carry_position` the parameter names their callers use (`object_pos`, `object_prev`,
  `part_index`, `cur`, `sav`); the functests `Contact_test_object.c` / `Contact_push_out.c` say `object_pos` / `object_prev` for `v1` / `v2`.
- main `Map_draw_tiles`: `q0`/`q1` -> `yaw_minus`/`yaw_plus` (yaw -/+ 0x100), `sa`/`sb`/`ca`/`cb` -> `sin_minus`/`sin_plus`/`cos_minus`/`cos_plus`.
- Not done: the `Stg_watch_update` family's `w`/`o` (five of its seven files are changed on the lane4 / lane6 branches).

FUNCTIONAL functions named (rows in docs/naming.md marked `m7-fnname2 r1`; the earlier proposal rows now say "applied by m7-fnname2 r1"):
- main `func_8004441C` -> `Stage_fade_step`, `func_8001246C` -> `Debug_draw_crash_screen`, `func_80046B34` -> `Stage_pickup_spray`,
  `func_80047354` -> `Effect_scale_start`, `func_80035724` -> `Player_start_hit_effect`, `func_8003450C` -> `Nearobj_collide_pairs`,
  `func_80063C30` -> `Player_step_request`, `func_8003606C` -> `Actor_pools_update_distances`, `func_80012BC4` -> `Thread_init_slots`,
  `func_800133D8` -> `Boot_start_title_task`; st06 `func_80103438` -> `St06_step_intro`; shl_06 `func_800D8854` ->
  `Shl06_initialize_spread_shots`; shl_0a `func_800D8A88` -> `Shl_update_ballistic_shell` (locals `header`, `shell`).
- Left as proposals (the rename reaches files other lane branches change or claim): main `func_80033F04` `Math_steer_direction` (new row),
  and the existing proposals `func_80031AA4` `Pool_flush_pending_frees`, `func_80031F84` `Bearing_turn_quadrant`, `func_800316BC`
  `Pool_take_classC0_object`, `func_80031734` `Pool_take_classE0_object`, `func_80031D5C` `Bearing_step_toward_angle` (overlay callers),
  main `func_80037440` (its references overlap the decomp branch's hunks in `game_8003BE40.c`).
- Kept on address names (what they do is in their comments; which scene or actor is not known): st06 `func_80105D20`, st17 `func_8010702C`,
  the st09 / st1d actor set-up pair `func_80107334` / `func_80107AF0`, st09 `func_80105870` (proposal `Stg09_actor_init_a` kept as it is),
  main `func_8002C794` (queues a record for `func_8002CB18`, like `func_8002CA10`).

## m7-stgname3 r1
Scope (moved here from `docs/naming.md` by m7-stgname3fix r1, whose rows stay in the names table): the near-actor module's remaining
state handlers (modes 4..8, the waits) and the stage copies of families whose shell or main copies already have names (2026-11-21).
Same-unit copies get one name each, by the state table that holds them.
- The near-actor module's mode 4 and mode 5 (`Stg_near_mode4_run`, `Stg_near_mode5_run`): their state tables hold the three
  "turn to face the player" families that m7-names4 kept as `func_` (two identical copies per overlay); each copy takes the name of the
  table that holds it (`Stg_near_mode4_face_*`, `Stg_near_mode5_face_*`), found per overlay from the table each dispatcher reads.
  Existing comments kept, one purpose line added, the "which object it drives is not read" wording replaced.
- Modes 6, 7 and 8 and the shared waits: each state of `Stg_near_mode6_run` / `_mode7_run` / `_mode8_run` named by its slot in the
  table (`Stg_near_mode6_begin`, `_behind_wait`, `_behind_end`; `Stg_near_mode7_request_post`, `_face_track`, `_play_wait`,
  `_face_end`; `Stg_near_mode8_face_*`), and the 40-byte countdowns by the table slot each copy fills (`Stg_near_mode1_wait`,
  `Stg_near_mode2_wait`, `Stg_wander_wait`, `Stg_idle_anim_wait`). Mode 7's state 0 (`func_8010757C` in st0d and its copies) stays
  `func_`: its functest file clashes with farmhits (reverted, see the r1 report).
- Mixed-scope families: the stage copies take the name their shell copy already carries (`Stg_dispatch_and_queue_contact`,
  `Stg_fill_position_effect_19`, `Stg_update_aimed_shot`, `Stg_shot_fx_spawn`, ...); the main copies are left to their owner.
- Dispatchers (the 60-byte "run the handler at f08" family): only the copies whose table head is named get a name, `<table>_run`
  (`Stg_anim_run`, `Stg_near_actor_run`, `Stg_award_a_run`, ...); the others stay `func_` until their table is read.
- The animation-record module: `Stg_anim_run` (dispatcher), `Stg_anim_update` (slot 1) and `Stg_anim_advance` (its list step), the
  names m7-solsw88/solsw91 proposed for st02 and st1e. st1a's dispatcher and st1a's `Stg_effect_rows_init` / `_step` stay `func_`:
  lane4 rewrites that file's section (branchclash; the effect-rows commit reverted).
## m7-stgsingle2 r1

Named 177 single-copy stage functions covering 42,188 PS1 bytes: st1e 34 (4,876 B),
st1d 8 (1,628 B), st1c 7 (2,152 B), st1b 34 (5,952 B), and st1a 94 (27,580 B).
The sources for each name and the 65 proposals are in the names table.
The stage table and caller evidence distinguish Main Gate actor cues, terminal handlers,
Flutter room effects, and the City Hall and ending events. Left 860 cross-overlay
family entries to lane6. Three Flutter declarations conflicted with lane6 and their
renames were reverted. The next pass starts with 56 remaining census singles in
st1a and rechecks current claims before moving down to st19.

Restored the main quadrant and takeoff comments first. Updated the renamed PC fixture
registrations and the symbol references in route comments and milestone evidence. The
two Main Gate press headers now record inherited card provenance.
## m7-mainname3 r1

106 main functions named, 23,708 B. 4 data symbols named. Evidence for each applied name is in [naming.md](naming.md#names).

- Documented the two game-over steps, the jump-landing action and the special-weapon debug step.
  The existing sound calls, contact record accesses and debug table signatures keep those functions on their address names.
- A camera naming trial was reverted after branchclash found overlaps in `src/main/game_80037534.c`.
- Kept the clip type 3 and type 5 names as proposals pending the D7 pointer and signed-division rulings.
  The save-restore byte layout and weapon request widths remain separate layout work.

## m7-stgsingle1 r1

Named 81 single-copy stage functions covering 90,768 bytes at their original extents.
Each applied name and proposal has evidence in [naming.md](naming.md#names).

- Ranked the address-named MATCHING and FAKEMATCH functions by original extent and left cross-overlay families to lane6.
- Preserved body forms. The proposal rows record the extent, form, scheduling-device and branch-overlap findings that kept those address names in use.
- Added short summaries where actor or scene identity remains open.

## m7-stgsingle4 r1

Named 98 single-copy overlay functions (39,760 original bytes) from st00 through st12. The naming ledger records the linked tables, callers and body evidence for each symbol and preserves the proposed names for deferred forms. Cross-overlay counterparts remain with the family pass.
## m7-shlname2 r1
- SUPPORT: the weapon screens' cursors and list frame calls (`Support_roll_change_weapon_cursor`,
  `Support_roll_enhance_weapon_cursor`, `Support_weapon_list_frame` / `_2`), Item Development's "OK" and its scan
  (`Support_roll_item_ok`, `Support_develop_items`, table `Support_develop_recipes`, from `docs/pc-playthrough.md`'s
  "Roll's development") and the Support Car hand-over (`Support_roll_car_leave`) are named from their now-named callers;
  the m7-shlname1 "name kept" notes on them no longer held. The state block's bytes and the list globals are named
  (`Support_step`, `Support_sub_step`, `Support_sub_step_2`, `Support_screen_result`, `Support_weapon_list_dir`,
  `Support_weapon_list_pos`, `Support_list_answer`).
- Proposals only (FUNCTIONAL / FAKEMATCH): support `func_801D9C74` (`Support_draw_weapon_list`), `func_801DA7DC`
  (`Support_draw_weapon_gauge`), `func_801D9388` (`Support_build_weapon_list`), shl_09 `func_800D8F50`
  (`Shl09_update_attachment_matrix`), logo `func_80011DA8` (`Logo_fade_setup`).
- Kept: support `func_801DBBE0` and `func_801DBD78` (callers in their comments; what `func_800665FC` returns and which
  event handler 5 plays are not read), `func_801D816C` (proposal `Support_step_screen` stands: main calls it), the empty
  hooks, and the earlier proposals in shl_04/06/07/0a/0d.

## m7-shlname2fix r1
- Proposed, not applied: support `D_801DC268` `Support_weapon_list_pos` -> `Support_menu_selection` (review P2 #2: the weapon
  list's cursor and `Support_roll_car_menu`'s destination answer share the word). Applied in 53f5859d9 and undone in a later
  commit: `func_801D9388` is FAKEMATCH and `tools/fakematch.py --check --range` accepts only default-name renames in its body.
  The extern comment and the `docs/naming.md` row already describe both uses.
- LOGO `func_80011DA8`'s comment and proposal (`Logo_fade_setup`) stay: the orchestrator released m7-names2's LOGO and main
  claim (`docs/claims.md`, row "released 2026-11-21").

## m7-shlname2fix2 r1
- Applied: support `D_801DC268` `Support_weapon_list_pos` -> `Support_menu_selection` under ruling 18 (user 2026-11-21 02:20,
  #18: an identifier-only re-rename of an already-named global inside a FAKEMATCH body, PS1 bytes unchanged, the function stays
  FAKEMATCH). `tools/fakematch.py` accepts it because `config/symbols.us.ovl.support.txt` holds 0x801DC268 under the old name
  before the `[sym]` commit and under the new one after it.

## m7-fnname2fix r1

The fix round for m7-fnname2's review: its file-level skips rechecked under the section rule (`tools/branchclash.py`; identifiers and
comments only, PS1 bytes unchanged):
- `Stg_watch_update` (st00, st09, st0e, st13, st14, st1a, st1d, one `[sym]` commit per unit) `w` -> `watch_fields` (the record's words
  +0x14 / +0x18 and its key byte +0x1C) and `o` -> `object` (the object `func_80036294` returns for a byte-pair code). No open branch
  changes these definitions.
- Applied: main `func_800316BC` -> `Pool_take_classC0_object` and `func_80033F04` -> `Math_steer_direction` (their sections overlap no
  open branch's hunks).
- Still proposals: `func_80031AA4` `Pool_flush_pending_frees` (lane6 changes the `Stg_near_actor_step` copies in 18 overlays),
  `func_80031734` `Pool_take_classE0_object` (farmhits changes st08 `Stg_step_score_round` / `func_80101798` in `text.c`),
  `func_80031D5C` `Bearing_step_toward_angle` (lane6 changes the `Stg_near_face_skip_turn_back` / `Stg_near_mode*` copies in 18 overlays and the
  declaration blocks of 53 more overlay files; farmhits st03 `func_8010CD68`), `func_80031F84` `Bearing_turn_quadrant` (no overlap,
  but the rename reaches the MATCHING st10 `func_801020E0` and st13 `func_8010CAD4`, whose existing devices devicelint then reports (D16, D7),
  and two st1d declarations that differ from main's (XDECL); fixing those is outside a rename).
- Stage families fnname2 left for file-level reasons: only st09 `func_8010F8E8` / st13 `func_8011043C` / st1a `func_8010FB10` overlaps
  (lane6, `include/ovl/st1a_decls.h`). The others overlap nothing, but none has an honest name yet (the comments say the object or actor
  is not identified), so they keep their address names: st14 `func_80101F2C` (x3), st09 `func_8010A13C` (x5), st0c `func_80109974` (x8),
  `func_801084C8` (x4), `func_801083C4` (x4), st09 `func_8010BED8` / st0e `func_80103710` (x5), st09 `func_8010DB84` (x3), st09
  `func_80109C94` (x2), st0e `func_80100BAC` (x2).
## m7-fnname1 r1

- Named 58 FUNCTIONAL functions (92,672 B), largest first, in files no open lane branch changes. Every twin, functest, wrap and
  configure_pc.py entry follows the new name. Each name's source is its row in docs/naming.md.
  The functest label `st05_near_obj_register` became `st05_Stg_near_obj_register`, and its CARRIED row went away.
- Families got one name per copy: `Stg_watch_update` (7 overlays) and `Stg_spawn_pass` (6 overlays, plus st09 `Stg_spawn_pass_class21`).
- Proposals left (their rename would reach a file another lane claims or changes):
  main `func_80053B40` `Moji_update_windows`, `func_8003450C` `Nearobj_collide_pairs`,
  `func_80049C54` `Map_move_probe`, `func_80048EA4` `Map_height_probe`, `func_8002EE90` `Actor_pools_apply_flags`,
  `func_80029C18` `Billboard_draw`, `func_80037FB4` `Camera_view_build`, `func_80047354` `Effect_scale_start`,
  `func_8002EA50` `Spawn_list_create`, `func_8002D50C` `Effect_draw_queued` (include/stgmodel.h clashes with master),
  `func_8003AD14` (reaches game_8001F23C.c; no name proposed), and the st0e / st13 / st14 family `func_80109DEC` / `func_80105A5C` / `func_80101F2C` `Stg_entry_object_setup`.
- Kept on their address names, the behaviour not pinned down enough for an honest name: main `func_8002626C` (no caller),
  `func_80023144`, `func_80060618`, `func_80027F78`; st00 `func_80106B10` and its door family;
  st06 `func_80105D20`; st1d `func_80100920`; st14 `func_8010CDB0`.

## m7-fnname1fix r1

Placeholder parameters and locals left in fnname1's bodies, renamed (identifiers only, PS1 bytes unchanged):
- main `Map_view_draw_cells` `a`/`b`/`c`/`d` -> `pos`/`size`/`first_cell`/`frame` (the callers' `pos`, `size`, `delta`, `frame`;
  `c` is the window's first cell in the map, so `first_cell`).
- main `Mesh_draw_indexed_colours`, `Mesh_draw_sequential_colours` `w30`/`w2C` -> `colour_table`/`shade` (the colour words and the
  shade word the comments verify; the record fields `StgModelRec.w2C`/`w30` keep their offset names); `Mesh_draw_colour_attributes`
  `w30` -> `attr_table`.
- main `Map_draw_tiles` `s`/`c`/`a` -> `yaw_sin`/`yaw_cos`/`term` (`term` is reused: pitch scale, half-width, skip window base);
  `Model_split_quad` `a` -> `prim`; `Model_draw_jointed_block` `a`..`d` -> `va`..`vd` (vertex indices); `Hud_step` `a` -> `offset`.
- Left as they are (register-named transcriptions of handwritten asm, no role yet pinned down): `Map_part_slope_height`
  (`t0`..`t7`, `a2`, `a3`), `Nearobj_pair_collide` (`a0`, `a1`, `t1`..`t5`), `Contact_test_object` / `Contact_push_out`
  (`v1`, `v2`), `Map_edge_move` (`s0`, `s2`, the probe results its comment names; `e`, the per-axis distances to the edges, is kept), the `Stg_watch_update` family (`s0`, `s1`, `v0`..`v3`).

## m7-fnname1fix2 r1

The placeholders m7-fnname1fix left (its review's findings 1-5), renamed (identifiers and comments only, PS1 bytes unchanged):
- main `Contact_test_object` `v1`/`v2`/`arg` -> `object_pos`/`object_prev`/`part_index` and `Contact_push_out` `v1` -> `object_pos`
  (the names its sibling `Contact_move_target` gives the same `func_800536B0` outputs); the shared declarations and the functest wraps follow.
- main `Map_edge_move` `s2`/`s0`/`w` -> `probe_x`/`probe_z`/`probe_y` (the three axis probes its comment names) and `e` -> `edge_delta`
  there and in `Map_edge_move_nearer`; `Map_part_slope_height` `t0`/`t3`/`t4`/`t5` -> `x_lo`/`x_hi`/`z_lo`/`z_hi` (box[0..3]) and
  `t7` -> `marker` (the byte stored to scratchpad 0xFE; also in the RAMP macro). The register names in the FUNCTIONAL residue notes stay.
- main `Nearobj_pair_collide` `a0`/`a1`/`b0`/`b1` -> `first_start`/`first_end`/`second_start`/`second_end`, the walk weights
  `t5`/`t1` -> `first_start_weight`/`first_end_weight` and `t4`/`t3` -> `second_start_weight`/`second_end_weight` (the comment keeps
  the note that the second half uses the second walk's weights for the first record's points).
- `Stg_watch_update` (st00, st09, st0e, st13, st14, st1a, st1d alike) `e` -> `entry_addr`, `s0`/`s1` -> `code`/`slot` (the cursors over the
  byte pairs), `v0`..`v3` -> `pad_word_20`/`pad_word_40`/`pad_word_60`/`pad_word_e0` (the pad word of each object class, copied at the end).
- main `Map_draw_tiles` `w0`/`w1`/`r0`/`r1` -> `x_lo`/`x_hi`/`z_lo`/`z_hi` (the clamped scan bounds).

## m7-stgname4 r1
Scope: the next shared stage families after m7-stgname3 (code repeated across overlays), MATCHING first, then FAKEMATCH
(2026-11-21). Each copy keeps its comment, with one purpose line added (the table slot that holds it, or whose copy it is); locals
and parameters were already readable. Rows in the names table (`m7-stgname4 r1:`).
- The near-actor module's modes 1 and 2: every state of `Stg_near_mode1_run` (slots 0..10: `_begin`, `_pick`, `_walk`, the m7-stgname3
  `_wait`, `_turn_around`, `_leg_end_turn`, `_action_start`, `_action_wait`, `_turn_home`, `_blocked_wait`, `_anim_wait`) and of
  `Stg_near_mode2_run` (`_begin`, the FAKEMATCH `_pick`, `_walk`, `Stg_turn_step`, `_wait`, `_turn_around`, `_blocked_wait`), checked
  per overlay against the table each dispatcher reads (all 18 overlays put each family at the same slot). st04's mode-2 walk
  (`func_80102FA0`) is a one-copy variant (no family): left to the singles lanes as a proposal.
- The 32-byte release family: copies named by the table that holds them (slot 2 after an init and a step), only where the table's
  init or step is named: `Stg_leash_obj_release`, `Stg_kind_actor_release`, `Stg_actor_variant_release`, `Stg_actor_release`,
  `Stg_obj_child_release`, `Stg_actor_shadow_release`, `Stg_player_contact_release`. The callee (the pool) was checked per copy:
  func_80031824 (the 0x3C0-byte actor pool) or func_80031A4C (the 0x50-byte D_800BF118 pool).
- Copies of named functions: the animation-record module in st07, st13 and st1e (`Stg_anim_run`, `_start`, `_update`, `_advance`,
  `_palette_step`, plus st02's palette step), the st00/st02 copies of st16's `StgFx_*` effect functions, the st1b/st1e copies of st18's
  vertex-pair steps, the st09/st14 copies of `Stg_state_tint_step`, and st18's `Stg_start_animation_N` in the overlays that hold one
  copy of that N (an overlay with two or more copies of one N keeps `func_`: they need names by their tables).
- FAKEMATCH, rename only (one unit per commit): the mode-2 pick (`Stg_near_mode2_pick`, 18 copies, FAKEMATCH(countdown-row)).
  The redo of m7-stgname3's reverted `Stg_near_mode7_camera_begin` (18 copies): farmhits no longer changes its functest.
- Left out: st09's copies (a farmhits clash in st09's shared declarations), st14's `Stg_actor_variant_release` copy (u8 * where
  st0e's header has StgRec *), the claimed files of st00 and st1a.
## m7-fnname3 r1

Naming pass on main FUNCTIONAL functions still `func_` (identifiers and comments only, PS1 bytes unchanged, except one PC-body
shift cast in `Shadow_queue_actor_unclamped`, see the correction below; each name has its own `docs/naming.md` row with its
source). 27 named, 14,748 B:
- `game_800203A8.c`: `Mesh_draw_gouraud_tris`, `Mesh_draw_gouraud_quads`, `Player_draw_prepare`, `Actor_draw_all`, `Model_draw_jointed_pools`,
  `Map_walk_models_mode01`, `Map_walk_models_mode23`, `Map_draw_queued_tiles`, `Tile_draw_by_depth`, `Model_draw_billboard`,
  `Backdrop_draw_layers`, `Model_split_quad_copy` (unreferenced: the name says only what it does; `Model_emit_grid` not applied).
- `game_8002C794.c` `Shadow_queue_actor_unclamped`; `game_80043F34.c` `StgFx_step_effect`; `game_800358F0.c` `Actor_test_pool_room`.
  Correction (m7-fnname3fix r1): the rename commit `17864bcf0d` also cast `top2` to `u32` before the shift in
  `Shadow_queue_actor_unclamped`'s PC body, which is a behaviour change, not an identifier change. The fix round took the cast out
  of the rename and landed it as its own `[main]` correctness commit.
- `game_8005ECE0.c`: `Start_bar_draw`, `Start_status_strip_draw`, `Start_strip_digits_draw`, `Start_pair_digits_draw` (the m7-callmap1
  START-screen names; they supersede `Status_strip_draw`, `Number_draw` and `Number_draw_narrow`).
- `game_800485E4.c`: `Moji_sub_0A_frame_flash`, `Moji_frame_step`, `Moji_cmd_call_selected`; `game_80017618.c`: `Load_screen_spin_step`,
  `Cd_read_buffer_start`, `Sound_command_start_sequence`; `game_800155A4.c` `Screen_curtain_draw`; `game_8002D004.c` `Effect_draw_queued_squares`.

Left as proposals, because the rename would add a branch conflict (section skip rule): `Pool_take_classE0_object` (func_80031734; farmhits,
renamed then reverted), `Pool_flush_pending_frees` (func_80031AA4; lane6), `Bearing_step_toward_angle` (func_80031D5C; lane6, farmhits),
`Shadow_queue_actor` (func_8002C8CC; farmhits, lane3, lane4), `Camera_build_eye` (func_8001E550; decomp), `Actor_aim_turn_step`
(func_80042094; decomp). `Bearing_turn_quadrant` (func_80031F84) stays because of the devicelint and XDECL findings its rename would expose
in overlay callers (m7-fnname2fix). The two `Memory_range_is_clear` proposals (func_8001782C, func_800177F8) name two functions with one
name and stay open.
## m7-fnname3fix r1

Placeholders left in fnname3's renamed bodies (its review's finding 3), renamed (identifiers and comments only, PS1 bytes unchanged):
- `Moji_sub_0A_frame_flash` `r`/`q`/`p` -> `slot`/`quad_addr`/`second_mode_addr` (the slot, the flat quad's packet address, the second DR_MODE's).
- `Actor_test_pool_room` `a`/`p` -> `limit_row`/`slot` (the row of the limit table D_800899E0; the actor slot walked at 0x10C bytes).
- `Sound_command_start_sequence` `arg` -> `request` (the queued sound request).
- Checked in the other renamed definitions: `Start_bar_draw` `p`/`q`/`s` -> `prim`/`next`/`sprite`, `Start_strip_digits_draw` `p` ->
  `prim_ptr`, `Load_screen_spin_step` `p` -> `quad`. The GTE vectors and temporaries (`v`, `z`, `t[]`, `vt`) and the level-of-detail
  address `p` in `Tile_draw_by_depth`/`Map_draw_queued_tiles` stay: no role name for them is clearer than the asm-model letter.

## m7-stgsingle5 r1

- Named 77 stage-overlay singles (st10 2, st11 1, st12 1, st13 5, st14 7, st15 4, st16 5, st17 7, st18 2, st19 13, st1a 13, st1b 3, st1d 3, st1e 11). The Names table records the linked callback word or the C call site for each name.
- The pass carried forward 108 earlier proposal rows. 18 now have committed names, and 90 retain their proposals.
- Kept shared callbacks in the lane6 pool. Restored the Old City introduction and first-tick actor setup, the Uptown entry request and the epilogue vertex initializer after reviewing cross-overlay evidence.
- Kept the selected PS1 bytes and the PC fixture registrations. The task report records the measured trials and the checks on the review tip.
## m7-mainname5 r1

39 main functions, 4,964 B. 3 data names. 11 functions with comments or local names only. 77 function names left as proposals. The linked evidence for each applied name is in [naming.md](naming.md#names).

### Comments and locals retained under the existing function name

| Main function | Unit under src/main | Retained clarification |
| --- | --- | --- |
| `Game_spawn_state` | `game_800155A4.c` | Step 0 waits at `func_80016D64`. The camera block reset is `func_80038648`, and the stage call is `func_8001F3C8`. First commit `dba1852c6`. |
| `func_800384F0` | `game_80037534.c` | Builds camera rotation and translates by the eye position. |
| `func_8003081C` | `game_8002D004.c` | Tests the view angle about the origin for the chase path. |
| `func_80043E00` | `game_800426F8.c` | Creates the kind-0x82 effect at the homing projectile's position. |
| `func_80043E78` | `game_800426F8.c` | Queues contact along the homing projectile's current-to-previous segment. |
| `func_8001A6DC` | `game_80017618.c` | Uses the internal pitch ratio as the initial and next semitone values for interpolation. Identifier-only FAKEMATCH change. |
| `func_80031324` | `game_8002D004.c` | Initializes a joint-derived record with the model owner's transform and references. |
| `func_80064A7C` | `game_80064060.c` | Describes BIOS events and the readiness result used by file operations. |
| `func_80064FF0` | `game_80064060.c` | Sets the two marker bytes before writing sector 0. |
| `func_800398F8` | `game_80037534.c` | Describes the linked distance-falloff quotient, low-byte store and below-near branch. |
| `func_80040E00` | `game_8003BE40.c` | Explains selector advancement, the low-halfword weapon-kind check and the refused request that clears the actor action and phase. |

### Measured naming trials reverted or restored

| Original | Proposed name | Evidence and disposition |
| --- | --- | --- |
| `func_800664BC` | `Game_reset_start_work` | Linked byte-identically. The state reset extends into active `game_800155A4.c` and card code. Reverted in `ba5880f84` after source conflicts with master, lane4 and lane6. |
| `func_80064A7C` | `Card_ready_check` | Linked byte-identically. `src/pc/game/pc_main.c` conflicted with master, farmhits, lane3, lane4, lane6 and swfix. Kept the three independently clean screen-state names in `2621eb0d4`. |
| `func_80040E9C`, `func_80042528`, `func_80040178` | `Actor_select_weapon_state`, `Actor_init_effect_83`, `Actor_check_floor_drop` | The grouped rename linked byte-identically. Overlaps in actor, header and PC fixture paths returned the names to proposals in `4856804a4`. |
| `func_80040764` | `Actor_try_sideways_leap` | The naming trial exposed a byte-identical widening of the held-button temporary in formlint. Retain the original name and body in this naming pass. |
| `func_80023E1C`, `func_80025874` | `Model_draw_pairs_mode0`, `Model_draw_pairs_mode2` | The linked mode rows 0/2 use these helpers. The byte-identical renames touched swfix lines in `src/main/game_800203A8.c`. Reverted in `b18d58674`. The separate mode-2 counter-form probe differed by 12 lines at score 215. |
| `func_8005DA1C`, `func_80056234` | `Hud_test_close_inhibit`, `Moji_cmd_B4_release_gauge` | Both identify the HUD close-inhibit byte, with opcode B4 clearing it before advancing. The linked rename overlapped `src/main/game_800485E4.c` on master, lane4 and lane6. Reverted the two in `43c4e5c51` and retained the allocator name in `6ccefd673`. |
| `func_8003081C` | `Math_test_horizontal_view` | Renaming locals exposed a formlint cache variant that already matches. The existing matrix view and signed shifts also need a layout/range review. Kept the address name and committed documentation alone. |
| `func_80048D08`, `func_8004B5CC`, `func_8005DC10` | `Stage_rect_cell_at_position`, `Contact_move_effect`, `Map_select_stage_row` | The linked map notes overlapped swfix in `game_800485E4.c` and were reverted in `24dd4e51e`. The proposed names reach st0e, lane1's `game_80043F34.c` and multiple overlays, respectively. |
| `D_80089EAC`, `func_80037604` | `Weapon_slot_tables`, `Weapon_get_slot_max_charge` | The defaults and max-charge lookup linked byte-identically. The rename conflicted with swfix in `src/pc/functest/func_80049C54.c` and was reverted in `46246ff9c`. Extentlint on the revert compared against the trial shows three restored baseline sites. Against the task base it reports zero. |
| `func_800399EC`, `func_80039A60` | `Camera_queue_command`, `Camera_run_queued_command` | The combined rename linked byte-identically. The scene camera step in `game_80037534.c` conflicted with master, farmhits, lane3, lane4, lane6 and swfix. Reverted in `29ef83d46`. The isolated enqueue rename also overlapped swfix in the same file and was reverted in `a341ea5d7`. |
| `func_8003234C` | `Actor_anim_step_primary` | The linked pair passed the byte comparison. The primary step hit a D10 scheduler-comment finding and a source overlap in `src/main/actor_anim.c` with swfix. Reverted the pair in `cbf52f4a8` before trying the secondary on its own. |
| `func_80043E00` | `Projectile_spawn_homing_end_effect` | The helper creates the kind-0x82 effect. The grouped rename was byte-identical, but the steering caller needs three measured cache-form notes and the group crossed active changes in `game_800426F8.c`. |
| `func_80043E78` | `Projectile_queue_homing_contact` | The helper queues contact along the projectile segment. The grouped rename was byte-identical and exposed a D15 carry temp in `func_800437F8`. Source overlaps in `game_800426F8.c` with master, lane3, lane4, lane6 and swfix. Reverted in `b98f798ab`. |
| `func_80040380`, `func_800403D4`, `func_80040468`, `func_800404FC` | `Actor_try_turn_forward`, `Actor_try_turn_left`, `Actor_try_turn_right`, `Actor_try_turn_back` | The action helpers choose the corresponding heading offsets. The grouped trial preserved the linked bytes but exposed PLAIN variants in the turn helpers and in `func_8003FE1C` and `func_8003FFB0`. The group was restored before commit. |
| `func_800423DC`, `func_80042458` | `Actor_get_normal_weapon_animation`, `Actor_get_special_weapon_animation` | The actor and weapon callers use these results for the animation byte. Both selectors linked byte-identically. The rename overlapped active lines in `src/pc/functest/Actor_action_choose_by_facing.c` and `src/pc/functest/Actor_action_step.c` with master, farmhits, lane3, lane4, lane6 and swfix. Restored both in `bb0c5c932`. Extentlint on that commit reports the restored baseline locations. |
| `func_80051970`, `func_800519E4` | `Stage_trigger_test_actor_input`, `Stage_trigger_handle_text_request` | The trigger dispatcher tests pressed buttons and handles flag-gated text. The paired rename linked byte-identically, and the pressed-button local needs its halfword width (one differing instruction for either widened type). The dispatcher overlapped active work in `src/main/game_800485E4.c` with master, farmhits, lane3, lane4, lane6 and swfix. Restored the two names in `208af90c8`. |
| `D_80082320`, `D_800823A0` | `Music_stage_sequence_tables`, `Music_stage_hooks` | Indexed by stage in the area sequence calls. Restored the data-name trial after checking the shared dispatch path against the linked hooks with mismatched arity. |
| `func_80040E00` | `Actor_apply_weapon_state_request` | The request selects the next weapon state and gates two paths on the weapon kind. Extentlint on the parameter naming trial flagged the original signed shift used for the low-halfword check. The comment records the linked behavior while the form remains unchanged. |
| `func_80050AFC` | `Map_wall_probe_direction_y` | The linked 108 B probe tests scratchpad +0xD2 and mask 0x20 or 0x10 according to the Y push sign. Callers are `Map_wall_resolve_xy` and `Map_wall_resolve_yz`. Trial `cf047a7f7` passed the PS1 byte check and form, extent, extern and device checks. Restored the name after branchclash found shared comments in the two resolver fixtures and `wmtest.h` on swfix. |
| `func_8005BC90` | `Moji_draw_card_mode_background` | Slot 7 of the linked `MojiDrawFn` table at `D_8008AAE4`. It selects index 0 for save mode or 4 otherwise, calls `func_8005ACA8` and restores index 7. Trial `6bb4dab4a` passed the byte, form, table, extent and device checks. Reverted in `453747c3c` after overlap with the swfix rename of the window-background callee. The proposed name describes the callee’s frame and fill drawing. |

### Remaining naming proposals

| Original | Proposed name | Evidence and disposition |
| --- | --- | --- |
| `func_800384F0` | `Camera_set_view_from_eye` | Updates the view matrix and translation from the eye position. Existing matrix alias and signed negation need a separate layout/range check. |
| `func_800433C0`, `func_800433FC` | `Weapon_kick_dispatch`, `Weapon_kick_init` | The linked kick state table identifies the dispatch and setup. The common function-pointer type and an existing FAKEMATCH frame pad remain open. |
| `func_8001B7B4` | `Cd_toggle_saved_audio_level` | CD state table entry 3 swaps between the live level and its saved latch. The existing interchangeable halfword lvalue is a separate form question. |
| `func_80024E94`, `func_80026A78` | `Model_draw_pairs_mode1`, `Model_draw_pairs_mode3` | The linked mode rows identify these helpers. Mode 1 needs a scratchpad byte-view ruling and touches a PC fixture. Mode 3 needs agreement with the linked `ModelFn` arity. |
| `func_8005D7C0` | `Hud_rows_clear` | Clears the HUD row records. The rename reaches 13 overlays. |
| `func_8005D9EC` | `Hud_refill_and_close_life_gauge` | Traces the refill state and requests a gauge close. The rename reaches stage 00. |
| `func_80038370` | `Camera_aim_at_target` | Builds the view from the eye and target vectors. Naming reaches lane1's `game.c`. |
| `func_800398F8` | `Camera_scale_power_by_distance` | Sends the low byte of the unsigned distance-falloff quotient to the camera block. The below-near stack store leaves the quotient based on measured distance. Active overlay callers and the purpose of the output byte keep this a proposal. |
| `func_80031324` | `Model_init_joint_record` | Copies the joint matrix and position, and transfers the owner byte and model references. The draw path corroborates the joint offsets. The loaded executable and overlay sections contain no direct call or aligned pointer to the routine, so the destination's role remains open. |
| `func_8001B644` | `Cd_fade_pause_for_reseek` | CD table state 1 records status 1. The ranged-read handler uses the saved filter and location on a subsequent request. The rename reaches a claimed stage 02 comment and its fixture. |
| `func_8002DC84` | `Stage_node_get_packed_pair` | Reads the two packed words referenced by the node ID. References reach claimed files in stages 02 and 17. |
| `func_8003AC24` | `Stage_find_hed_node` | Looks up a HED node through the stage data. Naming reaches claimed stage 02 and 05 units. |
| `func_8003B2D4` | `Stage_choice_get_for_stage` | Reads a two-bit selection using the supplied stage's bitmap group. Naming reaches claimed stage 03 and 06 units. |
| `func_8003B360`, `func_8003B420` | `Stage_get_current_object_choice`, `Stage_set_current_object_choice` | Read or set the current stage's packed object choice. Both reach lane1's `game_8003B8B0.c`. |
| `func_80033500` | `Actor_reset_large_joint_scales` | The pose builder scales using the three lanes in each +0x540 joint record. Renaming would reach the claimed stage 1A setup. |
| `func_80036A88`, `func_80036B00` | `Fog_set_active_parameters`, `Fog_copy_active_parameters` | Copy from and to the fog parameters consumed by the setup calls. Renaming would reach the stage 1A fade and CopyRec work. |
| `func_80064BB4` | `Card_probe_event` | The BIOS probe and software event decoder distinguish no answer, new card and I/O status. The linked executable and overlay scan found no direct caller or aligned pointer to confirm which path uses this result. |
| `func_80064FF0` | `Card_write_sector0_marker` | Initializes the first two sector bytes and queues a 0x80-byte write. The linked executable and overlay scan found no direct caller or aligned pointer to establish the marker's purpose. |
| `func_800629F0` | `Dbg_menu_dispatch` | Copies the first pad's edge and held masks and dispatches `D_8008DBD4`. The linked executable and overlay scan found no direct caller or aligned pointer to confirm its entry path. |
| `func_8001D648` | `Cd_enqueue_7_id` | The encoded file/chunk ID selects a 24-bit sector offset, then `Cd_enqueue_7` queues that sector. References reach the claimed stage 03 and 05 callers. |
| `func_8002FEA4`, `func_8002FF34`, `func_8002FFC4` | `Actor_move_rotated_offset`, `Player_move_saved_position`, `Math_add_rotated_offset` | Each rotates a local offset, adds it to the 16.16 position and updates the rounded halfwords. The first reaches claimed `game_80014AC0.c`, and the player variant reaches the claimed Forest script. The bare-position variant reaches 53 overlay files, including active stage 05 and 1A units. |
| `func_8003129C` | `Math_elevation_between_positions` | Computes 12-bit elevation from the vertical difference and horizontal distance. The bounded pitch-turn call is in lane1's `game_80031618.c`. |
| `func_8002366C` | `Title_wrap_background_scroll` | The tile renderer passes the 16.16 scroll coordinates and two signed tile counts, then uses the integer halves to select tiles. The loaded dimensions' bounds for the existing signed shift and repeated wrapping remain unproved. |
| `func_80064060` | `Screen_fx_step` | The main loop calls this to step and draw the current screen effect. Naming would reach claimed `game.c`. |
| `func_80019918`, `func_800199F8`, `func_80019A34` | `Music_set_stage05_sequence`, `Music_set_stage10_sequences`, `Music_set_stage11_sequences` | These are the linked `D_800823A0` slots 5, 10 and 11. The dispatcher uses `void(s32)` for functions declared `void(void)`. A signature correction falls outside this naming pass. |
| `func_80019FB4` | `Music_request_area_sequence` | Updates the playback request for the selected area. The rename reaches lane1's claimed `game.c`. |
| `func_8003FFB0` | `Actor_action_choose_after_side_step` | The linked action slot 6 tries follow-up jump, run and turn transitions. Swfix edits the same body in `src/main/game_8003BE40.c`, and the turn trial found a PLAIN width variant in its two-button mask. |
| `func_80039820` | `Camera_reset_for_scene_return` | Scene and door handlers clear and rebuild camera state around the player. The rename touches the active stage 04 north gate caller and stage 17 air-battle lead-in, among other stages. |
| `func_80042314` | `Actor_work_clear` | The door phase and envelope call the same player-record reset. Naming would reach lane1's claimed `game_envelope.c` and other stage callers. |
| `func_80019AA4` | `Music_set_stage1A_sequences` | Linked stage 1A hook updates sequence entries 1 and 2. Scope includes a comparative codegen comment in lane1's claimed `game_8001F23C.c`. The trial was restored before commit. |
| `func_80032488`, `func_80032538` | `Actor_anim_step_overlay`, `Actor_anim_step_pose_only` | These use the primary animation fields. The former refreshes the pose and follows it with `func_8003346C`. The latter refreshes the pose alone. Renames reach claimed `game_80014AC0.c` and `game_80043F34.c`, respectively, and active overlay callers. |
| `func_8001DCD0` | `Sce_flag_clear` | Clears the scenario bit and removes its slot for flags 0x500–0x51F. Live references still reach claimed main units and the active stage 05 and 1A overlays. |
| `func_80062118` | `Status_pair_draw` | The start-menu bar renderer calls it with byte +5. It draws the two narrow numbers through the same packet cursor. The first number's meaning and the existing frame-pad ruling remain open. |
| `func_80062B04` | `Dbg_menu_step_select` | Processes the five debug selections and runs the linked child handlers. `D_8008DBD4[1]` has a `MenuBlock *` implementation while the enclosing dispatcher calls it through `ChannelBlock *`. Resolve the linked table type before naming this entry. |
| `func_80050A24`, `func_80050A90` | `Map_wall_probe_direction_x`, `Map_wall_probe_direction_z` | Check the scratchpad contact distance and the direction bit for the X and Z push. Their calls and fixture comments overlap swfix changes to the contact move in `game_800485E4.c` and `src/pc/functest/func_8004F44C.c`. |
| `func_800301A8` | `Math_rotate_point_about_pivot` | Applies the rotation to the 32-bit point minus its pivot and adds the pivot back. `Actor_probe_reach_box` uses an object origin as the pivot. The same symbol reaches the shared contact callers and their PC wrappers while the position-range review remains open. |
## m7-stgname3fix r1
Fix round of m7-stgname3 r1 (review finding 1, 2026-11-21): the families its brief named, by the table slot or state table each copy fills.
- st10's two `Stg_flag_1FF_set` copies (m7-stgname1 r1 kept them as `func_`: one name cannot cover two functions of one unit) take
  the area-table slots each fills: `Stg_flag_1FF_set_areas_2_3` (`func_80100B94`), `Stg_flag_1FF_set_areas_4_5` (`func_80100BB4`).
- The 60-byte "run the handler at f09" family (`tools/families.py`: 49 copies, every one in a stage overlay; st05 `func_80128D08` the
  example): copies whose table (or holding table) has named entries take a name from it. Award object A's state step, 6 copies:
  `Stg_award_a_state_run`.
- The same family's ground-object copies (slot 5 of the table `Stg_ground_obj_init` heads; sub-state 3 is `Stg_push_step`), 3 copies:
  `Stg_ground_obj_mode5_run` (the slot number spelled, its meaning open).
- The copies over the `Stg_player_contact` table (state 0 the contact test, which moves on to state 1), 3 copies:
  `Stg_player_contact_state_run`.
- st08's four copies, by their holding tables: `D_80113ACC` slots 0..2 by the state tables they read (`Stg_paired_mover_run`,
  `Stg_react_or_slide_run`, `Stg_inward_slide_run`), and `D_80113B3C` slot 1 (`Stg_animated_object_mode1_run`).
- st0b's copy over the lake sequence's step table (`Stg_lake_step_*`): `Stg_lake_step_run`.
- st1a's copy over the scripted text actor's cue table: `MainGate_step_actor_cue_run` (the unit's `MainGate_` prefix).
- st1c's copy over the receptionist's step table: `Museum_step_receptionist_run`.
- Kept `func_` (blocker in the naming table): the family's other 30 copies, whose f09 tables and holding tables have no named entry.
  No main, shell or SUPPORT copy exists (`tools/families.py`), so no proposal for those owners; the "main/shl/sup members" that
  m7-stgname1 r1 noted belong to the f08 family, whose main proposals are in m7-stgname3 r1's report.
## m7-stgsingle4 r1

Named 81 single-copy stage functions covering 90,768 bytes at their original extents.
Each applied name and proposal has evidence in [naming.md](naming.md#names).

- Ranked the address-named MATCHING and FAKEMATCH functions by original extent and left cross-overlay families to lane6.
- Preserved body forms. The proposal rows record the extent, form, scheduling-device and branch-overlap findings that kept those address names in use.
- Added short summaries where actor or scene identity remains open.

## m7-shlname2 r1
- SUPPORT: the weapon screens' cursors and list frame calls (`Support_roll_change_weapon_cursor`,
  `Support_roll_enhance_weapon_cursor`, `Support_weapon_list_frame` / `_2`), Item Development's "OK" and its scan
  (`Support_roll_item_ok`, `Support_develop_items`, table `Support_develop_recipes`, from `docs/pc-playthrough.md`'s
  "Roll's development") and the Support Car hand-over (`Support_roll_car_leave`) are named from their now-named callers;
  the m7-shlname1 "name kept" notes on them no longer held. The state block's bytes and the list globals are named
  (`Support_step`, `Support_sub_step`, `Support_sub_step_2`, `Support_screen_result`, `Support_weapon_list_dir`,
  `Support_weapon_list_pos`, `Support_list_answer`).
- Proposals only (FUNCTIONAL / FAKEMATCH): support `func_801D9C74` (`Support_draw_weapon_list`), `func_801DA7DC`
  (`Support_draw_weapon_gauge`), `func_801D9388` (`Support_build_weapon_list`), shl_09 `func_800D8F50`
  (`Shl09_update_attachment_matrix`), logo `func_80011DA8` (`Logo_fade_setup`).
- Kept: support `func_801DBBE0` and `func_801DBD78` (callers in their comments; what `func_800665FC` returns and which
  event handler 5 plays are not read), `func_801D816C` (proposal `Support_step_screen` stands: main calls it), the empty
  hooks, and the earlier proposals in shl_04/06/07/0a/0d.

## m7-shlname2fix r1
- Proposed, not applied: support `D_801DC268` `Support_weapon_list_pos` -> `Support_menu_selection` (review P2 #2: the weapon
  list's cursor and `Support_roll_car_menu`'s destination answer share the word). Applied in 53f5859d9 and undone in a later
  commit: `func_801D9388` is FAKEMATCH and `tools/fakematch.py --check --range` accepts only default-name renames in its body.
  The extern comment and the `docs/naming.md` row already describe both uses.
- LOGO `func_80011DA8`'s comment and proposal (`Logo_fade_setup`) stay: the orchestrator released m7-names2's LOGO and main
  claim (`docs/claims.md`, row "released 2026-11-21").

## m7-shlname2fix2 r1
- Applied: support `D_801DC268` `Support_weapon_list_pos` -> `Support_menu_selection` under ruling 18 (user 2026-11-21 02:20,
  #18: an identifier-only re-rename of an already-named global inside a FAKEMATCH body, PS1 bytes unchanged, the function stays
  FAKEMATCH). `tools/fakematch.py` accepts it because `config/symbols.us.ovl.support.txt` holds 0x801DC268 under the old name
  before the `[sym]` commit and under the new one after it.
## m7-fnname1 r1

- Named 58 FUNCTIONAL functions (92,672 B), largest first, in files no open lane branch changes. Every twin, functest, wrap and
  configure_pc.py entry follows the new name. Each name's source is its row in docs/naming.md.
  The functest label `st05_near_obj_register` became `st05_Stg_near_obj_register`, and its CARRIED row went away.
- Families got one name per copy: `Stg_watch_update` (7 overlays) and `Stg_spawn_pass` (6 overlays, plus st09 `Stg_spawn_pass_class21`).
- Proposals left (their rename would reach a file another lane claims or changes):
  main `func_80053B40` `Moji_update_windows`, `func_8003450C` `Nearobj_collide_pairs`,
  `func_80049C54` `Map_move_probe`, `func_80048EA4` `Map_height_probe`, `func_8002EE90` `Actor_pools_apply_flags`,
  `func_80029C18` `Billboard_draw`, `func_80037FB4` `Camera_view_build`, `func_80047354` `Effect_scale_start`,
  `func_8002EA50` `Spawn_list_create`, `func_8002D50C` `Effect_draw_queued` (include/stgmodel.h clashes with master),
  `func_8003AD14` (reaches game_8001F23C.c; no name proposed), and the st0e / st13 / st14 family `func_80109DEC` / `func_80105A5C` / `func_80101F2C` `Stg_entry_object_setup`.
- Kept on their address names, the behaviour not pinned down enough for an honest name: main `func_8002626C` (no caller),
  `func_80023144`, `func_80060618`, `func_80027F78`; st00 `func_80106B10` and its door family;
  st06 `func_80105D20`; st1d `func_80100920`; st14 `func_8010CDB0`.

## m7-fnname1fix r1

Placeholder parameters and locals left in fnname1's bodies, renamed (identifiers only, PS1 bytes unchanged):
- main `Map_view_draw_cells` `a`/`b`/`c`/`d` -> `pos`/`size`/`first_cell`/`frame` (the callers' `pos`, `size`, `delta`, `frame`;
  `c` is the window's first cell in the map, so `first_cell`).
- main `Mesh_draw_indexed_colours`, `Mesh_draw_sequential_colours` `w30`/`w2C` -> `colour_table`/`shade` (the colour words and the
  shade word the comments verify; the record fields `StgModelRec.w2C`/`w30` keep their offset names); `Mesh_draw_colour_attributes`
  `w30` -> `attr_table`.
- main `Map_draw_tiles` `s`/`c`/`a` -> `yaw_sin`/`yaw_cos`/`term` (`term` is reused: pitch scale, half-width, skip window base);
  `Model_split_quad` `a` -> `prim`; `Model_draw_jointed_block` `a`..`d` -> `va`..`vd` (vertex indices); `Hud_step` `a` -> `offset`.
- Left as they are (register-named transcriptions of handwritten asm, no role yet pinned down): `Map_part_slope_height`
  (`t0`..`t7`, `a2`, `a3`), `Nearobj_pair_collide` (`a0`, `a1`, `t1`..`t5`), `Contact_test_object` / `Contact_push_out`
  (`v1`, `v2`), `Map_edge_move` (`s0`, `s2`, the probe results its comment names; `e`, the per-axis distances to the edges, is kept), the `Stg_watch_update` family (`s0`, `s1`, `v0`..`v3`).

## m7-fnname1fix2 r1

The placeholders m7-fnname1fix left (its review's findings 1-5), renamed (identifiers and comments only, PS1 bytes unchanged):
- main `Contact_test_object` `v1`/`v2`/`arg` -> `object_pos`/`object_prev`/`part_index` and `Contact_push_out` `v1` -> `object_pos`
  (the names its sibling `Contact_move_target` gives the same `func_800536B0` outputs); the shared declarations and the functest wraps follow.
- main `Map_edge_move` `s2`/`s0`/`w` -> `probe_x`/`probe_z`/`probe_y` (the three axis probes its comment names) and `e` -> `edge_delta`
  there and in `Map_edge_move_nearer`; `Map_part_slope_height` `t0`/`t3`/`t4`/`t5` -> `x_lo`/`x_hi`/`z_lo`/`z_hi` (box[0..3]) and
  `t7` -> `marker` (the byte stored to scratchpad 0xFE; also in the RAMP macro). The register names in the FUNCTIONAL residue notes stay.
- main `Nearobj_pair_collide` `a0`/`a1`/`b0`/`b1` -> `first_start`/`first_end`/`second_start`/`second_end`, the walk weights
  `t5`/`t1` -> `first_start_weight`/`first_end_weight` and `t4`/`t3` -> `second_start_weight`/`second_end_weight` (the comment keeps
  the note that the second half uses the second walk's weights for the first record's points).
- `Stg_watch_update` (st00, st09, st0e, st13, st14, st1a, st1d alike) `e` -> `entry_addr`, `s0`/`s1` -> `code`/`slot` (the cursors over the
  byte pairs), `v0`..`v3` -> `pad_word_20`/`pad_word_40`/`pad_word_60`/`pad_word_e0` (the pad word of each object class, copied at the end).
- main `Map_draw_tiles` `w0`/`w1`/`r0`/`r1` -> `x_lo`/`x_hi`/`z_lo`/`z_hi` (the clamped scan bounds).

## m7-mainname7 r1

Named 57 finished main functions (11,964 B) and 16 data symbols. Clarified comments or locals in 32 more functions.
The evidence for each applied name is in [Names](naming.md#names). The task report records proposals held for active lanes,
unconfirmed roles or existing forms that changed the linked bytes. See `.team/m7-mainname7-r1-report.md` for the tested revision.
Named 98 single-copy overlay functions (39,760 original bytes) from st00 through st12. The naming ledger records the linked tables, callers and body evidence for each symbol and preserves the proposed names for deferred forms. Cross-overlay counterparts remain with the family pass.
## m7-stgfn2 r1
Scope: the naming pass on the stage overlays' FUNCTIONAL functions still called `func_` after m7-stgfn1 (63 at BASE by
`tools/functriage.py` with `tools/families.py`, 32,132 B; st06 `func_80103438` had become `St06_step_intro` on master).
- Named: 60 functions (31,988 B). The four stgfn1 section skips whose sections are free since the master merge took stgfn1's proposals
  (st05 `Stg_route_choose_move_state`, `Stg_landing_sequence_step`, st00 `Stg_breakable_tip_over`, st1a `Stg_enemy_hit_step`).
  Families first, one name per family (`_alt` only for st00's two `Stg_step_sprite_sequences` copies), then the singles largest first.
- Singles: two read-only helper passes read each body, its table or callers and its functest and proposed names; each proposal was
  checked against the comment and neighbours. Speculative words were dropped: `St1a_step_table_object` (not "prop"), `St1a_draw_packet_row`
  (not "panel"), `St0b_step_cued_jitter` (what D_800BC7D4 moves is not proven). st13 `func_8010D928` takes `Stg_chase_player_timed` by
  behaviour: its asm is cut by the split (tail `func_8010D9F8`), so families.py does not pair it with st0e's.
- Two earlier "name kept" rulings are replaced by behaviour names: st09/st1d `Stg_init_actor_with_children` (m7-sweep79) and st17
  `St17_group_06_step_clips_and_cued_scripts` (m7-stgname); st09 `func_80105870`'s comment proposal `Stg09_actor_init_a` became
  `St09_init_ground_offset_actor`.
- Comments corrected where they were wrong or held session notes: st00 `Stg_step_launched_object_blink_out` (state 3 of D_8011C84C),
  st05 `St05_init_landing_actor`, `St05_step_ground_wave`, `St05_test_gate_crossed`, `St05_set_message_value_by_count`, st13
  `Stg_ground_obj_run`, `Stg_chase_player_timed`, st1d `St1d_step_burst_then_fade`, `Stg_actor_variant_init_alt`; st1a
  `Stg_enemy_hit_step` and st17 `Stg_select_script_pair` got their first human comment; st0e `Stg_fx_spark_line`'s parameters are named.
- Left: st13 / st14 `func_8010D9F8` (the tails the split cut off st13 `Stg_chase_player_timed` and its st14 copy, entered only through
  stale jals) and st03 `func_8010D3E4` (28 B: state 0 -> 1 and fAC cleared; what fAC means there is not shown).
- History docs (`docs/hard*.md`, old `docs/claims.md` rows) keep the address names; `tests/test_walk_farm.py` keeps its synthetic stop
  names. One `wraps.c` comment line keeps `func_80100BF8` (farmhits edits the line above it).
## m7-stgfn1 r1
- The naming pass on the stage overlays' FUNCTIONAL functions still called `func_` (census: `tools/functriage.py` with
  `tools/families.py`, 168 such functions at BASE), largest first and families first. 104 functions named under 62 names
  (61,228 B of asm); one name per family of identical asm, one commit per unit. Rows: `docs/naming.md`, "m7-stgfn1 r1".
- 47 take an earlier proposal (its `docs/naming.md` row or its comment); the comment's "Proposed" wording is dropped. Changed
  on the way: st1a `Stage_intro_effect_step` became `Stg_intro_effect_step` (the overlay prefix); st0b `func_80117B14` got
  the new `Stg_lake_trigger_row_reached` (the row found by address was its caller's); st02 `func_80103704` got the new
  `Stg_init_sequence_actor_cd` (the comment proposal `Stg_scene_dispatch_sequence_actor_cd` sits above the dispatcher
  `func_80103CDC`, which keeps it as its proposal).
- 57 take new names from their bodies, comments, callers and functests (`docs/naming.md` rows say what each one rests on).
  `Stg_interactive_object_state` replaces the conditional `Door_object_state` idea: the code does not show a door.
- Locals and parameters were already readable in all 104 (no m2c defaults left); comments were present and stay as written.
- Undone after `tools/branchclash.py` (comments or declarations next to lines another lane changes): st06 `func_80103438`
  (swfix names it `St06_step_intro` on its branch), st05 `func_8011D1E0` and `func_8011B0B4` (farmhits), st00
  `func_801164A8` and st1a `func_8010FB10` (lane6). Their proposals: `Stg_route_choose_move_state`, `Stg_landing_sequence_step`,
  `Stg_breakable_tip_over`, `Stg_enemy_hit_step` (the st09 and st13 copies carry it).
- MATCHING copies of these families are left to the MATCHING naming lanes: st0e `0x8010148C`, st13 `0x8010BB8C`, st14 `0x80108290`
  (`Stg_interactive_object_state`), st08 `func_8010F6C4` (`Stg_route_check_separation`), st14 `func_8010BCD8`
  (`Stg_ground_check_flags`), st14 `func_8010A02C` and st1d `func_8010965C` (`Stg_chase_player_timed`).
- Ruling records and `docs/hard*.md`, `docs/fakematch-census.md` and old `docs/claims.md` rows keep the address names.
## m7-fnname4 r1

Naming pass on main FUNCTIONAL functions still `func_` (identifiers and comments only, PS1 bytes unchanged; each name has its own
`docs/naming.md` row with its source). 31 named, 14,700 B:
- fnname3's leftover proposal `Pool_take_classE0_object` (func_80031734), free now.
- `game_800485E4.c`: `Moji_run_windows`, `Contact_run_queue`, `Map_probe_ceiling`, `Map_ground_height`, `Map_wall_resolve_diagonal`,
  `Map_wall_resolve_corner`, `Moji_cmd_E4_answer_swap`, `Moji_build_window_prims`, `Hud_draw_weapon_gauge`, `Moji_sub_03_frame_place`,
  `Hud_draw_sprite_coloured`.
- `game_8005ECE0.c` `Start_down_menu_step`; `game_80037534.c` `Stage_idx_apply_choices`, `Light_bake_item_faces`.
- `game_8002D004.c`: `Table_lookup_entry`, `Model_draw_jointed_pools_unflagged`, `Table_copy_row8`, `Effect_draw_queued_sprites`.
- `game_80017618.c`: `Sound_init`, `Cd_state_read_range`, `Cd_flush_marked_image_pages`, `Fade_draw_overlay`, `Memory_copy_blocks16`,
  `Memory_clear_mask_bits`, `Memory_range_is_clear` (the earlier proposal), `Memory_range_clear`, `Stack_switch_high`, `Stack_restore_high`;
  `game_800155A4.c` `Stack_switch_scratchpad`, `Stack_restore_scratchpad`.

Left as proposals, because the rename would add a branch conflict (section skip rule): `Hud_row_remove_object` (func_8005D6E8; its
`wraps.c` wrapper line is the line lane3 changes), `Pool_flush_pending_frees` (func_80031AA4; lane6), `Bearing_step_toward_angle`
(func_80031D5C; lane6), `Bearing_turn_quadrant` (func_80031F84; lane3, lane6), `Shadow_queue_actor` (func_8002C8CC; farmhits, lane4),
`Camera_build_eye` (func_8001E550; decomp), `Actor_aim_turn_step` (func_80042094; decomp). `func_80067E6C` (the fifteen records at
`D_800C1B94`, set up or restored in `Game_init_state`) keeps its name: what the records are is not established.
Two comments keep an old name because the line next to them is another lane's: the `Buster_levels_rebuild` wrapper comment in
`src/pc/functest/wraps.c` (`func_800598C8.c`) and the `ENTRY_TABLE_ALT` wrapper comment in `game_8002D004.c` (`func_8002FA38`); the
merge that brings both sides together can update them.

## m7-mainname8 r1

Named 44 finished main functions (6,016 B) and 15 data symbols. Clarified comments or local identifiers in 21 more functions.
The [Names table](naming.md#names) records linked callers, dispatch entries, and the body or field evidence. The task report
records deferred names and the relevant lane sections or existing source forms. See `.team/m7-mainname8-r1-report.md`
for the applied names, proposals and tested revision.
## m7-stgsingle8 r1

Named 52 single-copy stage functions (30,656 linked bytes) in st00–st0f. The ledger records their dispatch slots, callers and route evidence. The code changes are symbol and local names, comments and corresponding references. The three stgsingle6 reference corrections are separate. Proposals cover the functions held for existing form, extent, device or branch findings. Cross-overlay families remain with lane6.
## m7-stgsingle5 r1

- Named 77 stage-overlay singles (st10 2, st11 1, st12 1, st13 5, st14 7, st15 4, st16 5, st17 7, st18 2, st19 13, st1a 13, st1b 3, st1d 3, st1e 11). The Names table records the linked callback word or the C call site for each name.
- The pass carried forward 108 earlier proposal rows. 18 now have committed names, and 90 retain their proposals.
- Kept shared callbacks in the lane6 pool. Restored the Old City introduction and first-tick actor setup the Uptown entry request, and the epilogue vertex initializer after reviewing cross-overlay evidence.
- Kept the selected PS1 bytes and the PC fixture registrations. The task report records the measured trials and the checks on the review tip.
## m7-stgname5 r1
Scope: the next shared stage families after m7-stgname4 (code repeated across overlays), MATCHING first, then FAKEMATCH copies of
named functions (2026-11-21). Each copy keeps its comment, with one purpose line added (the table slot that holds it, or whose copy
it is); locals and parameters were already readable. 41 rows in the names table (`m7-stgname5 r1:`): 237 copies, 119,456 B.
- Modules named slot by slot from the table that dispatches them (checked per overlay): the route actor's f09 modes 0, 1, 3, 4
  (`Stg_route_aim_point`, `_walk_to_point`, `_point_event`, `_curve_to_point`), the sprite effect (`Stg_sprite_fx_init`,
  `_fade_grow`, `_brighten`, `_fade_shrink`, `_fade_spread`), the homing projectile (`Stg_homing_shot_init`, `_step`), the sprite
  drop (`Stg_sprite_drop_init`, `_step`, `_end`), the enemy shot (`Stg_enemy_shot_init`, `_fly_aimed`, `_fly_kind1`, `_fly_kind2`,
  `_release`), the walking object (`Stg_walker_init`, `_step`), the watch record (`Stg_watch_init`, `Stg_watch_spawn_list`),
  `Stg_actor_variant_step`, `Stg_talk_npc_step` with its select wait `Stg_talk_npc_wait_select`, the throwable object
  (`Stg_throwable_launch`, `Stg_throwable_hit_bounce`), `Stg_chance_event_step` and `Stg_turning_actor_step`.
- Copies of named functions: MATCHING `Stg_idle_anim_wait` (st08), `Stg_state_tint_step` (st09), `Stg_effect_fade_step` (st0e);
  FAKEMATCH, rename only, one unit per commit: `Stg_intro_step` (st08, st12, st13), `Stg_actor_shadow_step` (st0c),
  `Stg_chase_player_timed` (st14), `Stg_entry_setup` (st11), `Stg_route_check_separation` (st08), `Stg_ground_check_flags` (st14).
- Left out (proposals for the owners): st09's and st14's watch copies (swfix edits the lines beside them), st11's
  `Stg_actor_shadow_step` copy (farmhits edits st11/text.c), st00's throwable copies func_8010F47C and func_8010FDD4 (lane3 edits
  st00/text_8010A9C8.c), st1d func_8010965C (`Stg_chase_player_timed` is taken in that unit), st1b func_80109104 (a different
  table from `Stg_idle_anim_wait`'s), and the 1,088-byte family whose comment records that the actor stays unnamed.
- Two `git revert` commits (314a1342eb, 3fc9873cd7) undo the first watch commits (the swfix clash); their subjects are git's default
  text. 0ba7e09961 renamed `Stg_sprite_fx_fade_shrink` without its comments; 570bedb411 adds them and the row.
## m7-stgsingle6 r1

- Second pass over st00–st0f. Named 32 single-overlay MATCHING or FAKEMATCH functions (9,868 linked bytes). Each source is in the symbol's `docs/naming.md` row. Kept the st02 scene link initializer's D7 FAKEMATCH and existing fixture. No comments-only functions.
- Deferred `Title_finish_player_handoff` (st05 `80101420`, FAKEMATCH audit cannot track the rename past the st02 homonym); `Stg_step_tracking_fire` (st05 `80112B58`, lane6 declaration overlap); and `Stg_request_lake_entry` (st0b `80101070`, other lanes' overlapping scene hunk). The Uptown initializer at `8010BDC0` was also reverted after confirming its st1c family peer in `docs/hard-m7-sweep65.md`. All four were byte-identical before their reverts. Master took the Cardon departure controller under `Stg_step_cardon_entry_3_gate` while this pass was open.
- Raid proposals for st05 `80104250`, `80104E08` and `80104FFC`: `Stg_step_raid_deploy_actor_2`, `Stg_step_raid_dialogue_actor_2` and `Stg_step_raid_dialogue_actor_3`. Their record accesses need layout work before the names land. Retained the st07 title-confirmation proposal (`80100598`), where a local replacing the reread matched. Other deferred proposals are `Title_step_glyph_cues` (st05 `80100E08`, interleaved scalar externs) and `Stg_scene_step_actor_ascent` (st02 `80102538`, incompatible argument to an unprototyped callee).
- Family leads for lane6 include the st07 `801046A0` effect variant dispatcher and the st00 `801172FC` sprite dispatcher. The st04 `801053BC` and st0f `80103E08` dialogue selectors have equivalent roles under closely related player-turn dispatchers. The report lists their peers and the larger masked-body families.
## m7-stgpair1 r1

- Named 66 stage families of 2 or 3 identical copies: 59 of 2 copies and 7 of 3, which is 139 functions and 75,464 linked bytes (35,412 B counting one copy per family). (m7-stgpair1fix r1: the st13 and st14 copies of `Stg_spawn_burst_square_and_finish` went back to `func_80106A9C` and `func_80102F6C`, since they call the overlay-local stale tail `func_8010D9F8`; now 65 families plus st0e alone, 137 functions, 73,816 B.) All are MATCHING. Each family has a short comment above every copy and a `docs/naming.md` row (section "m7-stgpair1 r1") that cites the table entry or the behaviour behind the name.
- Kinds named through their tables:
  - The st00/st09 child actor and the st00/st09 two-child actor with its states.
  - The st1a/st1d gunner.
  - The st09/st1d linked-object actor (`Stg_obj_init_links`'s mode table `D_8011DDD4` and f09 table `D_8011DDE8`).
  - The st13/st00 +0x4E0 actor (`Stg_actor4e0_*`, mode table `D_801185D0`, f09 table `D_801185DC`).
  - The st0e/st13/st14 lift helpers.
- Kept st09 `func_80112E7C`'s FAKEMATCH marker on the old name `func_801012B4`: lane6 edits the line above it (`tools/branchclash.py`).
- Kept st02 `text.c`'s cross-reference to `st09:func_8010D838` (`Stg_take_hit_stun_threshold`) for the same reason.
- History docs (`docs/hard*.md`, `docs/fakematch-census.md`, old `docs/claims.md` rows) keep the address names.
- The stgfn2 FUNCTIONAL leftovers are unchanged: st13 and st14 `func_8010D9F8` are stale st0e tails, and st03 `func_8010D3E4` hits the ptrorder file-growth stop.
## m7-stgname6 r1
Scope: shared stage families with four or more copies after m7-stgname5, MATCHING first, then FAKEMATCH copies (identifier renames
only, one unit per commit; 2026-11-21). Each copy keeps its comment, with one purpose line added (the table slot that holds it); a
clause saying the function keeps its address name was dropped where it was named. 57 rows in the names table (`m7-stgname6 r1:`):
42 names, 302 copies, 98,816 B (MATCHING 39 names, 284 copies; FAKEMATCH 3 names, 18 copies).
- Modules named slot by slot from the table that dispatches them (checked per overlay): the tile cube (`Stg_tile_cube_init`,
  `_wait_event_set`, `_flatten`, `_wait_event_clear`, `_restore`), the route actor (`Stg_route_actor_init`, `_step`, `_run`) and
  `Stg_facing_actor_run`, the homing orb (`Stg_homing_orb_init`, `_grow`, `_fly`, `_fade`), the throwable object
  (`Stg_throwable_run`, `_break`, `_draw_still`), the leashed object (`Stg_leash_obj_run`, `_wander`, `_return_home`, `_hover`,
  `_pick_wander`), the turning actor (`Stg_turning_actor_wait`, `_approach`, `_fire_burst`, `_recoil`, `_check_attack`,
  `_throw_fragments`), the hopping actor (`Stg_hopper_init`, `_hop_short`, `_bounce_drop`, `_wait_hit`), the interactive object
  (`Stg_interactive_object_run`, `_talk`, `_countdown`, `_setup`), the talking NPC's helpers (`Stg_talk_npc_setup`,
  `Stg_npc_pick_mode_by_distance`), the 17-overlay kind-table wrapper `Stg_actor_slot_run` and `Stg_vram_strip_scroll`.
- FAKEMATCH copies, rename only, one unit per commit: `Stg_throwable_fly` (st00, st05, st06, st0a, st0b, st14; first named
  `Stg_throwable_idle` in this task and renamed when the body turned out to be the flight state),
  `Stg_step_launched_object_blink_out` (st05, st06, st0a, st0b, st13, st14) and `Stg_hopper_chase_player` (st05, st06, st0a, st0c,
  st10, st11).
- Left out: st09's FAKEMATCH copies of `Stg_throwable_fly` and `Stg_step_launched_object_blink_out` (lane3 edits
  st09/text_80111650.c; the commits were reverted), st05 func_8010C664 (same asm as `Stg_hopper_wait_hit` but slot 0 of a different
  table, D_80130B48), the 1,088-byte family and its sibling whose comments record that the actor stays unnamed, and families whose
  object is not known yet (the kind-47 object, the tint-mode enemy, the walker's slots 6 and 7).
- 299e3433fb is a `git revert` with git's default subject; d86537df9f puts back the historical rows of docs/claims.md and
  docs/hard*.md that tools/rename.py rewrote.
## m7-mainname8 r1

## m7-mainname9 r1

Named 29 finished main functions (5,732 linked bytes) and nine data symbols. Clarified comments or local identifiers in 57 more functions.
The [Names table](naming.md#names) records the linked callers, dispatch entries and field evidence. The report at
`.team/m7-mainname9-r1-report.md` records the deferred proposals, lane sections, review range and checks.
Named 44 finished main functions (6,016 B) and 15 data symbols. Clarified comments or local identifiers in 21 more functions.
The [Names table](naming.md#names) records linked callers, dispatch entries, and the body or field evidence. The task report
records deferred names and the relevant lane sections or existing source forms. See `.team/m7-mainname8-r1-report.md`
for the applied names, proposals and tested revision.
## m7-stgsingle7 r1

Named 59 single-copy stage functions, covering 17,616 original bytes. The new entries in `docs/naming.md` cite the dispatch tables, callers and body evidence. Corrected two matching-form comments in the epilogue and punctuation in the earlier naming entry.

The lane report records all 90 prior proposals, linked trials, and candidates held for record layout, branch overlap, or shared-family review.

## m7-stgpair1fix r1
- st13 `func_80106A9C` and st14 `func_80102F6C` (824 B each) keep their address names: their 16 calls go to overlay-local
  `func_8010D9F8`, a stale instruction tail with a PC stop hook, not to `Stg_fx_spawn_radial_burst`. The st0e copy keeps
  `Stg_spawn_burst_square_and_finish`: its own body calls `Stg_fx_spawn_radial_burst` 16 times on a square of 0x3E steps.
- Comments of all three copies and the stale-tail comments in st13 and st14 now name the actual callee.

## m7-stgsingle10 r1

Named 70 single-overlay functions covering 14,920 original bytes (st10 1, st12 3, st14 1, st15 2, st16 2, st17 30, st19 8, st1a 15, st1b 7, st1e 1).
The Names table records the linked callbacks, callers and field uses for each symbol.

The lane report records the earlier proposals, verified cross-overlay families, and callbacks held for active claims, unproved layouts or differing linked code.

## m7-stgpair3 r1

- Named 21 more stage families of 2 or 3 identical copies, all MATCHING: 16 of 2 copies and 5 of 3 (in the ground object family only the two
  MATCHING copies were left to name), which is 46 functions and
  24,788 linked bytes (11,368 B counting one copy per family; `nm -S` on the built objects). The rows are in `docs/naming.md`,
  section "m7-stgpair3 r1". No FAKEMATCH function was renamed.
- Kinds named through their tables:
  - The st03/st05 roaming actor's remaining f09 behaviours (`Stg_roamer_approach_player`, `_leap_attack`, `_defeat`, `_flinch`,
    `_hop_forward`, `_hop_back`, `_jump_off_ledge`, `_rest`, `_rise_and_drop`, `_throw_child`, `_throw_companion`) and its hit check
    `Stg_roamer_check_hit`.
  - The st05/st06/st08 route actors' spacing (`Stg_route_group_keep_distance`, `Stg_route_way_clear`, `Stg_route_cell_clear`).
  - Mode slot 1 of the st00/st09 kind actor (`Stg_kind_actor_update`) and of the st09/st14/st1a actor (`Stg_actor_update`).
  - st00/st13 `Stg_actor4e0_look_around`, st09/st1d `Stg_obj_links_charge_forward`, st09/st1d `Stg_actor_with_children_launch_pair`.
  - st09/st1a `Stg_ground_obj_run`, the name of the st13 FUNCTIONAL twin (m7-stgfn2 r1).
- Skipped by section or ruling, names kept as proposals (see the lane report):
  - st09 `func_80117E6C` / st14 `func_8010178C` -> `Stg_watch_spawn_list` (swfix still edits the body) and st03 `func_80105178` /
    st05 `func_80107E08` -> `Stg_roamer_frame` (lane6 still edits `src/pc/functest/st05_func_8010A9EC.c`).
  - st0d `func_8010B29C` -> `Stg_draw_slot_pair_spiral` waits for its caller's repair (the m7-stgfn2fix row in `docs/naming.md`).
## m7-stgsingle9 r1

Named 112 single-copy stage functions (39,700 linked bytes) in st00–st0f. By overlay, st00 14, st02 2, st03 4, st04 2, st05 41, st06 16, st07 1, st08 2, st09 4, st0a 5, st0b 9, st0c 1, st0d 3, st0e 5, st0f 3. The ledger records the linked table slots, direct callers and scene evidence.

Added 56 proposals. The report records held bodies, scoped form and history checks, and the lane3 and lane6 family leads. The changes passed the byte-identical PS1 build.
## m7-stgname6fix r1
Fix round of m7-stgname6's review (2026-11-21). The st0c copies of seven family names go back to their address names, because lane1
(farmhits) holds an open claim on `src/ovl/st0c/text.c` (m7-stgsingle9 r1, 801010AC): `func_80101D04` (`Stg_hopper_init`),
`func_80102134` (`Stg_hopper_wait_hit`), `func_801021A0` (`Stg_hopper_hop_short`), `func_80102568` (`Stg_hopper_bounce_drop`),
`func_801028DC` (`Stg_hopper_chase_player`, FAKEMATCH; its functest is `st0c_func_801028DC` again), `func_801056C8`
(`Stg_actor_slot_run`) and `func_80105794` (`Stg_talk_npc_setup`). Proposal, for after lane1's claim closes: give these seven st0c
copies the family names above (owner of the file: lane1). The names-table rows of m7-stgname6 no longer list the st0c addresses.
The `Stg_throwable_run` purpose lines now name the `PS1_FN` table each copy calls.

## m7-stgsingle14 r1

Named 61 single-copy stage functions (9,696 B): st00 16 (1760 B), st02 3 (484 B), st03 1 (128 B), st04 2 (500 B), st05 14 (2264 B), st06 13 (2616 B), st08 1 (196 B), st0a 3 (380 B), st0b 5 (888 B), st0d 3 (480 B).
The [Names table](naming.md#names) records the linked callbacks, callers and field evidence.
The [lane report](../.team/m7-stgsingle14-r1-report.md) records 26 proposals, the shared-family handoff, the review range and the exact-tip checks.
## m7-mainname10 r1

Named 38 finished main functions (3,648 linked bytes) and 12 data symbols. Clarified comments or local identifiers in 11 more functions.
The [Names table](naming.md#names) records the evidence for these names. The applied names, deferred proposals and checks are in
`.team/m7-mainname10-r1-report.md`.
## m7-stgpair2 r1

- Named 27 more stage families of 2 or 3 identical copies, all MATCHING: 25 of 2 copies and 2 of 3, which is 56 functions
  and 26,944 linked bytes (12,744 B counting one copy per family). The rows are in `docs/naming.md`, section "m7-stgpair2 r1".
- Kinds named through their tables:
  - The st00/st09 kind actor's f09 states (`Stg_kind_actor_wait`, `_wander`, `_chase`, `_fall`, `_leap`).
  - The st0b/st0d aim object's path states (`Stg_aim_state_follow_path`, `Stg_aim_load_path_step`).
  - The st1a/st1d gunner (`Stg_gunner_update` and two attack pickers).
  - The st09/st1d actor with children (`Stg_actor_with_children_*`) and `Stg_obj_links_update`.
  - The st09/st14/st1d charge and back-off states.
  - The st00/st09 floor trigger, the door of `docs/emulator.md` (`Stg_tile_trigger_update`, `_init`, `_close`).
  - The st03/st05 roaming actor (`Stg_roamer_init`, `_step`, `_release`, and the f09 behaviours `_idle`, `_spin`, `_launch_child`).
- Skipped by section (`tools/branchclash.py`), names kept as proposals:
  - st09 `func_80117E6C` / st14 `func_8010178C` -> `Stg_watch_spawn_list` (swfix renames a callee in its body).
  - st03 `func_80105178` / st05 `func_80107E08` -> `Stg_roamer_frame` (lane6 edits `src/pc/functest/st05_func_8010A9EC.c`).
- History docs (`docs/hard*.md`, `docs/pc-card-t9.md`, old `docs/claims.md` rows) keep the address names.
- The stgfn2 FUNCTIONAL leftovers are unchanged: st13 and st14 `func_8010D9F8` are stale st0e tails, and st03 `func_8010D3E4`
  hits the ptrorder file-growth stop.
## m7-stgsingle11 r1

Named 29 single-overlay functions covering 8,344 original linked bytes (st14 4, st15 1, st17 18, st18 1, st19 2, st1a 3).
The source evidence below identifies the dispatch entries, callers and record accesses.
The lane report records the remaining proposals and cross-overlay families.

| Address | Name | Bytes | Source |
|---|---|---:|---|
| `st14 0x8010DB28` | `St14_select_group_motion_state` | 420 | Behaviour (m7-stgsingle11 r1). func_8010C830 calls this when the motion completion flag is set. Selects the next f09 state using the +0x32C group flags, +0x366 retry count and movement bounds. |
| `st14 0x8010EA18` | `St14_boss_init_combat` | 344 | Behaviour (m7-stgsingle11 r1). Linked D_80115DB0[0]. Sets the grounded pose, initializes the six near and draw slots at +0x4E0, reads health from the object table and enters combat. |
| `st14 0x8010F4F4` | `St14_boss_finish_defeat_clip` | 184 | Behaviour (m7-stgsingle11 r1). Linked D_80115DC8[5] after the negative hit result selects clip 4. On completion, spawns effect 5/0x80, removes the HUD row and enters f08 = 2. |
| `st14 0x8010F9F8` | `St14_boss_finish_and_set_flag_50` | 152 | Behaviour (m7-stgsingle11 r1). Linked D_80115DB0[2]. Starts request 0x10 and waits for D_80098788 to clear, then sets flag 0x50, plays cue 0x27 and releases the record. |
| `st15 0x80101FA4` | `St15_step_spinning_actor` | 220 | Behaviour (m7-stgsingle11 r1). Linked D_80102474[0] via D_80102480[0x60]. Calls St15_init_spinning_actor and runs the phase handler, then applies the incremented yaw to the +0x248 and +0x288 joint matrices built by Actor_joint_pose_build. |
| `st17 0x80100778` | `St17_step_air_battle_transitions` | 176 | Behaviour (m7-stgsingle11 r1). Linked D_8011AE84[3]. Requests scene modes 0x34 through 0x37, advancing after the air battle sets flags 0x605 through 0x607. |
| `st17 0x801074B8` | `St17_group_06_step_text_cursors` | 356 | Behaviour (m7-stgsingle11 r1). St17_group_06_step_motion_and_timed_text supplies the +0x4E0 cursor; the D_8011B63C scripts draw at slots 0x110010 and 0x130012. |
| `st17 0x80107970` | `St17_step_timed_paired_script_cues` | 308 | Linked D_8011B648[1] from the callback at D_8011A7CC[5]. D_800C4C58 schedules paired halfword scripts 0–5 via func_80107AA4 and clips 2/3 via func_800322A8. |
| `st17 0x80108504` | `St17_group_09_step_text_cursors` | 356 | Behaviour (m7-stgsingle11 r1). St17_group_09_step_timed_text supplies the +0x4E0 cursor; the D_8011B83C scripts draw at slots 0x10000F and 0x120011. |
| `st17 0x801098F4` | `St17_group_0B_step_text_cursors` | 356 | Behaviour (m7-stgsingle11 r1). St17_group_0B_step_timed_text supplies the +0x4E0 cursor; its glyphs use font arguments 0x2A, 0x40 and 6. |
| `st17 0x8010A530` | `St17_init_group_orbit_actor` | 416 | Behaviour (m7-stgsingle11 r1). Linked D_8011BCD4[0] via func_8010A4F4 and D_8011A9CC[0xF]. Seeds the +0x4E0 orbit cursor and clears D_80122AC8/D_80122ACC pairs used by St17_apply_first_hit before entering phase 1. |
| `st17 0x80111D54` | `St17_step_kind_07_drift_motion` | 300 | Behaviour (m7-stgsingle11 r1). Linked D_8011C1F8[1]. Snapshots the pose, seeds the drift record, dispatches D_8011C204 and updates the draw position. A finished bit selects the exit phase. |
| `st17 0x80111E80` | `St17_finish_kind_07_drift_motion` | 172 | Behaviour (m7-stgsingle11 r1). Linked D_8011C1F8[2]. Attempts to spawn kind 5 variant 0x41 at the actor position, advances f09 even if allocation fails and then releases the actor. |
| `st17 0x80111F2C` | `St17_step_actor_linear_drift` | 160 | Behaviour (m7-stgsingle11 r1). Linked D_8011C204[0]. Adds the three +0x44 velocities to position and advances the six pairs at D_8011C210/D_8011C211. |
| `st17 0x80111FCC` | `St17_step_actor_random_drift` | 512 | Behaviour (m7-stgsingle11 r1). Linked D_8011C204[1]. Sets the signed random X gate in the +0xD0 drift work record, accelerates after crossing it and updates position and shape pairs every tick. |
| `st17 0x80113894` | `St17_init_type_1A_screen_flash` | 476 | Linked D_8011C290[0]. The kind 0x1A group setup supplies joint slots 1–3 on the kind 0x4F parent. Uses Actor_joint_pose_build's +0x180 positions and +0x1E8 matrices and the three X/Z offsets at D_8011C2A4 before starting the slot-dependent delay. |
| `st17 0x80113AF4` | `St17_step_screen_flash_frames` | 176 | Linked D_8011C290[3], reached from St17_step_screen_flash. Reads two interleaved frame bytes every two ticks, increments the quad extent and enters the release state at frame 11. |
| `st17 0x80114250` | `St17_draw_screen_flash` | 292 | Behaviour (m7-stgsingle11 r1). The sole linked call is from `St17_step_screen_flash`, state 2 of D_8011C290. Queues the full-screen semitransparent grey tile at that state’s countdown shade. |
| `st17 0x80117EFC` | `St17_step_scene_data_03_timeline` | 440 | Behaviour (m7-stgsingle11 r1). Linked D_80121A38[1] follows St17_queue_scene_data_03. It installs D_80121B18 and D_80121F08, waits for D_80098A72 and calls handler slot 1. |
| `st17 0x80118EC0` | `St17_step_scene_data_06_timeline` | 424 | Behaviour (m7-stgsingle11 r1). Linked D_80121FDC[1] follows St17_queue_scene_data_06. It installs D_801220E4 and D_80122628; the seventh cue record runs the spawn wait. |
| `st17 0x8011961C` | `St17_step_timeline_06_spawn_wait` | 140 | Behaviour (m7-stgsingle11 r1). Linked D_80122628 entry 6 in the timeline after St17_queue_scene_data_06. Starts D_80122038 and waits for D_80098A72 before changing phase. |
| `st17 0x8011A2FC` | `St17_prepare_scene_2A_stream` | 336 | Behaviour (m7-stgsingle11 r1). Linked D_80122A7C[0] installs D_80122768 and D_801227C4, starts D_801226DC and queues stream 0x20010005 before handing off to St17_step_scene_2A_script. |
| `st17 0x8011A44C` | `St17_step_scene_2A_script` | 296 | Behaviour (m7-stgsingle11 r1). Linked `D_80122A7C[1]` waits for CD readiness, installs the scene tables and steps handler 1. The completion and skip paths advance to `St17_finish_scene_and_set_flag_2A`. |
| `st18 0x801004C8` | `St18_step_type_0E_frame_pairs` | 232 | Behaviour (m7-stgsingle11 r1). Linked D_80102184[1], also called by St18_init_type_0E_child_effect. Dispatches the step in D_80102128, extracts the integer position and updates the frame pair using D_80102164 and D_80102174. |
| `st19 0x80104F34` | `St19_step_actor_fall_and_impact` | 180 | Behaviour (m7-stgsingle11 r1). D_80117A00[2] applies vertical motion and acceleration, then sound 0x1B5, clip 2 and a distance effect on contact mask 0x3000. |
| `st19 0x80111DE4` | `St19_spawn_kind_1F_pair` | 160 | Behaviour (m7-stgsingle11 r1). St19_step_phase_05_cd_scene and callbacks 801119DC and 80111A78 pass modes 0, 1 and 2. The helper allocates up to two type 0x1F actors and publishes each in D_8011F4A8. |
| `st1a 0x8011259C` | `MainGate_step_actor_tracks` | 92 | Behaviour (m7-stgsingle3 r1, named in m7-stgsingle11 r1). The callback word at 0x8012D640 dispatches `D_801321F8[f08]`, then steps both tracks. The record at `+0x348` is passed as a `StgRec *` view. |
| `st1a 0x801125F8` | `MainGate_step_scripted_text_actor` | 388 | Behaviour (m7-stgsingle11 r1). Linked D_8012D644[0], reached from D_8012D648[0x5D]. D_80132200 dispatches MainGate_init_scripted_text_actor and MainGate_step_actor_cue_run. The callback advances StgTextCur and uses its clip entry and draw mode. |
| `st1a 0x801281F8` | `MainGate_step_kind_3B_vertical_actor` | 280 | Behaviour (m7-stgsingle11 r1). The linked callback in D_8012DA0C[0x3B] dispatches D_801336B8. MainGate_init_kind_3B_vertical_actor sets the initial step; the vertical motion cues update it before the actor transform is rebuilt. |

## m7-fnname5 r1

Naming pass on main FUNCTIONAL functions still `func_` (identifiers and comments only, PS1 bytes unchanged; each name has its own
`docs/naming.md` row). 23 named, 12,800 B:
- Proposals now free: `Camera_build_eye` (func_8001E550), `Pool_flush_pending_frees` (func_80031AA4), `Actor_aim_turn_step`
  (func_80042094; free after decomp's work reached master).
- `game_80037534.c`: `Camera_build_orbit_matrix`, `Stage_idx_break_cell_step`, `Camera_scene_reset`; `game_8003BE40.c`:
  `Actor_try_ledge_step`, `Actor_action_aim_target`; `game_8002D004.c`: `Pool_reset_actor_pools`, `Stage_spawn_entry_list`.
- `game_800485E4.c`: `Map_clip_diamond`, `Map_clip_wall_right_top`, `Map_clip_wall_right_bottom`, `Map_clip_octagon`, `Map_probe_floor`,
  `Map_probe_trigger_part`, `Map_probe_move_blocked`, `Moji_start_slot_message`.
- `game_8005ECE0.c`: `Start_buster_bar_draw`, `Start_reset_player_if_changed`; `game_80017618.c`: `Memory_range_zero`,
  `Memory_copy_blocks32`, `Sound_stop_used_slots` (its old comment said it starts the sounds; both callees stop sequence players).

Left, because the rename would add a branch conflict (section skip rule): `Hud_row_remove_object` (func_8005D6E8; farmhits),
`Bearing_step_toward_angle` (func_80031D5C; farmhits, lane4, lane6), `Bearing_turn_quadrant` (func_80031F84; lane6), `Shadow_queue_actor`
(func_8002C8CC; farmhits, lane3, lane6), and the unnamed func_8002EE90 (farmhits, lane4), func_8004AC8C (lane6), func_8004B414 (lane3,
lane6). `func_80067E6C` got a comment only (its caller `Game_init_state`); what its records are is not established. The st09 and st14
comments next to lane6's lines keep `func_80031AA4`.
## m7-stgpair1fix r1
- st13 `func_80106A9C` and st14 `func_80102F6C` (824 B each) keep their address names: their 16 calls go to overlay-local
  `func_8010D9F8`, a stale instruction tail with a PC stop hook, not to `Stg_fx_spawn_radial_burst`. The st0e copy keeps
  `Stg_spawn_burst_square_and_finish`: its own body calls `Stg_fx_spawn_radial_burst` 16 times on a square of 0x3E steps.
- Comments of all three copies and the stale-tail comments in st13 and st14 now name the actual callee.

## m7-stgsingle10 r1

Named 70 single-overlay functions covering 14,920 original bytes (st10 1, st12 3, st14 1, st15 2, st16 2, st17 30, st19 8, st1a 15, st1b 7, st1e 1).
The Names table records the linked callbacks, callers and field uses for each symbol.

The lane report records the earlier proposals, verified cross-overlay families, and callbacks held for active claims, unproved layouts or differing linked code.

## m7-stgsingle13 r1

Named 24 single-overlay functions covering 5,256 original bytes (st14 1, st17 18, st1a 3, st1b 2).
Clarified the Lake Ruins snapshot animation comment and corrected three stgsingle11 naming sources.
The naming table records each retained name and its linked callers or dispatch entries.
The lane report records shared families and candidates held for active claims, unproved layouts or differing linked code.
- m7-stgsingle12 r1 named the two st05 intro actor spawn cues at 80103660 and 801036C8 from D_8012F3B8 and the linked spawn records.
- m7-stgsingle12 r1 named `st0b:func_8010255C` as `St0b_finish_scene_and_request_boat_shop`. D_8011A2E8[3] via func_80102234 waits for the CD cue, restores the player and requests st0d entry 2 at (0x708,-0x81,-0x28).
- m7-stgsingle12 r1 named `st05:func_801016F0` as `St05_spawn_tron_talk_point_and_paprika`. St05_step_tron_paprika_area reaches it on flag 2 before flag 1. docs/pc-playthrough.md route 27 identifies kind 9 as Tron’s talk point and kind 0x2A as Paprika.
- m7-stgsingle12 r1 named `st06:func_80103A8C` as `St06_start_scene_actor_mode_1`. D_80123E80+0xC releases f24 and spawns a replacement record from D_80123A08, then advances the f28 actor to mode 1 on tick 1.

## m7-mainname11 r1

Named two finished main functions (848 linked bytes) and four homing projectile tables (60 bytes).
Clarified comments or local identifiers in 16 more functions (4,476 linked bytes). The [Names table](naming.md#names)
records the dispatch entries, linked callers and field evidence. The task report at `.team/m7-mainname11-r1-report.md`
records deferred proposals, claimed files and checks on the review tip.

## m7-fnname5fix r1

Fix round for m7-fnname5 r1 (review `m7-fnname5-r1-review.md`). `tools/namepreflight.py` over the m7-fnname5 range found every
one of its 23 renames reaching claim rows still open at the rename's parent: each rename moved its functest in `src/pc/functest/`
(a directory decomp's m7-mainr1 r1 and lane3's m7-segroute3 r1 rows cover), and most also touched files lane1 (m7-stgsingle*,
m7-mainname*), lane4 (m7-stgsingle2..13) or lane6 (m7-padb3) hold. So all 23 are reverted to proposals in new commits, one per
original rename group, each byte-identical with its functests passing; their rows in `docs/naming.md` say `(proposed)` and list
the claims. `Pool_flush_pending_frees` also crossed lane6's sections in st09 `text_801178B4.c` and st14 `text_801011D4.c`.
The reverts of the two mixed-unit commits (bca96d17f5, 7c9125f10d) leave no reapplied rename, so no historical claim or hard-log
hunk is left in the range. Fixed in the rows: `func_8005382C` takes its offset table unless the low byte of `entry` is 0xFF; each spawn
kind of `func_8002EA50` takes a slot from its own pool. The comments-only commit for `func_80067E6C` stays.
## m7-stgpair4 r1

- Named 27 more stage families of 2 or 3 identical copies: 79 functions and 19,696 linked bytes (7,164 B counting one copy
  per family). The rows are in `docs/naming.md`, section "m7-stgpair4 r1".
  - 25 MATCHING families (73 functions), each in one commit across its units.
  - 2 FAKEMATCH families (6 functions), renamed one unit per commit: the function name and comments only, the marker kept.
- Kinds named through their tables:
  - The st09/st13/st1a ground object's f08 modes and their sub-steps (`Stg_ground_obj_mode1_watch` to `_mode7_release`),
    with the push-hit test `Stg_ground_obj_take_push_hit`.
  - The st05/st06/st08 cell-track actor (`Stg_track_actor_init`, `_step`, its f09 steps `_select_cell`, `_move` and
    `_turn_corner`, and `_tilt_to_ground`).
  - The two proposals carried from stgpair2: `Stg_watch_spawn_list` (st09/st14) and `Stg_obj_links_check_hit` (st09/st1d).
- Still a proposal: st03 `func_80105178` / st05 `func_80107E08` -> `Stg_roamer_frame` (lane6 still edits
  `src/pc/functest/st05_func_8010A9EC.c`, which names it).
- History docs (`docs/hard*.md`, `docs/ruling-candidates.md`, `docs/fakematch-census.md`, `docs/d7-study.md`, the rule
  citations in `docs/lane-rules.md`, old `docs/claims.md` rows) keep the address names.
- The stgfn2 FUNCTIONAL leftovers are unchanged: st13 and st14 `func_8010D9F8` are stale st0e tails, and st03 `func_8010D3E4`
  hits the ptrorder file-growth stop.
## m7-mainname12 r1

Named four labels in the 0x38-byte main debug menu work block. The [Names table](naming.md#names)
records the linked evidence for `Debug_menu_work`, `Debug_menu_pad_edges`, `Debug_menu_pad_held` and
`Debug_menu_phase`. The two pad labels track the values copied from pad 1 before the phase dispatch.

Named three labels used by the special-weapon panel. Its fourteen rows have a flag word and text
starting four bytes later. The repeat counter gates movement on held pad directions. The
`func_80062CF0` body changes only those three identifiers, with both spellings tied to the
original linked addresses in the symbol table.

Named the 8-byte `Projectile_homing_setup_nop` from its caller and empty linked body. Clarified
comments and local identifiers in eight other address-named main functions (1,488 linked bytes).
Other names remain proposals where callers or fixtures are claimed or call contracts need repair.
The unsigned stage choice masks matched all 312 linked bytes in
scratch. The snapshot rename still reaches claimed callers and fixtures.
See `.team/m7-mainname12-r1-report.md` for the evidence and review range.
## m7-fnname5fix r1

Fix round for m7-fnname5 r1 (review `m7-fnname5-r1-review.md`). `tools/namepreflight.py` over the m7-fnname5 range found every
one of its 23 renames reaching claim rows still open at the rename's parent: each rename moved its functest in `src/pc/functest/`
(a directory decomp's m7-mainr1 r1 and lane3's m7-segroute3 r1 rows cover), and most also touched files lane1 (m7-stgsingle*,
m7-mainname*), lane4 (m7-stgsingle2..13) or lane6 (m7-padb3) hold. So all 23 are reverted to proposals in new commits, one per
original rename group, each byte-identical with its functests passing; their rows in `docs/naming.md` say `(proposed)` and list
the claims. `Pool_flush_pending_frees` also crossed lane6's sections in st09 `text_801178B4.c` and st14 `text_801011D4.c`.
The reverts of the two mixed-unit commits (bca96d17f5, 7c9125f10d) leave no reapplied rename, so no historical claim or hard-log
hunk is left in the range. Fixed in the rows: `func_8005382C` takes its offset table unless the low byte of `entry` is 0xFF; each spawn
kind of `func_8002EA50` takes a slot from its own pool. The comments-only commit for `func_80067E6C` stays.

## m7-stgsingle17 r1

Named 24 single-overlay functions covering 10,028 linked bytes: st14 has 4 (1,564 B),
st17 has 6 (3,572 B), st19 has 3 (1,208 B) and st1a has 11 (3,684 B). Most are rows of
dispatch tables whose other rows already had names: the Main Gate boss state table
`D_80132EF0`, the carried shot table `D_80133134`, the foe part table `D_8013317C`, the
Lake Ruins group table `D_80115C2C`, the st17 air battle part table `D_8011B044`, the
st19 proximity actor table `D_80117EBC` and the two CD scene sequences (st17
`D_80121230`, st19 `D_80118510`). The [Names table](naming.md#names) gives each table
entry and the sign a vertical name rests on. The lane report lists the claims rechecked,
the families left to lane6 and lane3 and the files skipped.

## m7-stgsingle17fix r1

The review of m7-stgsingle17 r1 found that its 24 renames reached unreleased claims. All of them are now proposals in the
[Names table](naming.md#names): the five form commits and the eight rename commits are reverted, newest first, so the range
leaves the code as it was at its base. Each of the 24 renames reaches farmhits (lane1) m7-stgsingle1 r1 rows that
`docs/claims.md` on master still marks `in progress`: 23 in their defining units (st14 `text_8010CB98.c`, st17
`text_801039E0.c` and `text_8011552C.c`, st19 `text_80107898.c`, st1a `text_8011C870.c`), and `St19_start_cd_scene`
(defined in the released st19 `text_8010F628.c`) through its consumer in st19 `text_80112D00.c`. That task is done in Servbot, merged in 11a0765d14 ("lane1 stgsingle1 +
fix") and its fix round m7-stgsingle1fix r1 is done, but a task merge is no release: only a closed claims row releases one, and
master's m7-stgname8fix commits (78364d8b5c, c4aa6c5ad5) treated the same claims as open. The other rows the preflight listed
(m7-retry25a r1, m7-retry27a r1, m7-padb3 r1, m7-mainr1 r1, m7-segroute3 r1) are also not closed in the table. Three of the
bodies are cross-overlay copies rather than singles: st17 `0x80116D94` (with st06 `0x80103904` and st0b `0x80100A64`, a family
for lane3), the st19 `0x80108018` pool-release wrapper and the st1a `0x8012369C` empty handler (both common bodies outside the
single pass). The rows' vertical wording now uses coordinates: the volley adds the nonnegative `D_80132F3C` offsets to pos.y,
the burst tests pos.y >= -30, and the foe part's step is (owner pos.y - (probe + 0x20)) / 8, subtracted for 8 ticks and then
added back. Once the orchestrator closes those claim rows, only the 21 singleton proposals can be reapplied, by hand from
their rows, with the preflight rerun. Reverting the revert commits would also bring back the three family names (st17
`0x80116D94` for lane3; st19 `0x80108018` and st1a `0x8012369C` for lane6), so the reapplication must not do that
(m7-stgsingle17fix2 r1).
## m7-stgsingle15 r1

Named 22 single-overlay functions covering 3,428 linked bytes. st10 has 1 (512 B),
st14 has 5 (584 B), st17 has 8 (1,084 B), st1a has 5 (904 B), and st1b has 3 (344 B).
Clarified comments and locals in the Lake Ruins pickup callback and Flutter facing
dialogue. Separate overlay commits verified the typed forms against the original
linked bytes. The [Names table](naming.md#names) records the callers and dispatch
entries. The lane report records the proposal and claim holds and the shared families.
## m7-stgsingle19 r1

Named 23 single-overlay functions (4,060 linked bytes): st14 3 (1,028 B), st15 3 (156 B), st17 12 (2,288 B) and st19 5 (588 B).
Each body was compared with every sized function in the built overlay ELFs, with call targets and `lui`-based address
immediates masked: none has a copy in another overlay (st17 `0x80105EC8` and `0x80105F90` are identical to each other, both in
st17). The [Names table](naming.md#names) rows give each table entry. The anchors are main's scene table `D_80089024[0x25]`,
which holds the st14 dispatcher of `D_80115088` (scene 0x25, whose finish sets the red-refractor flag 0x529 per
`docs/pc-playthrough.md`), and `D_80089024[0x4A]` (st15). The others are the st17 effect-object kind table `D_8011B4FC`, the
spark table `D_8011B50C`, the group 0B cue table `D_8011BAF4`, the scene actor states `D_8011BDBC`, `D_8011A7F4`,
`D_8011B648`, the st19 group tables `D_801166A4` / `D_8011A3A8` and the st15 cue table `D_80102A78`. Vertical words cite
the sign: the st17 mode 1 and 2 sparks subtract from y each tick (negative Y is up). Families seen and left: the st14 phase
dispatcher `0x80100748` (35 copies) and the st19 dispatchers `0x80114BA0` (49) and clip-1 row `0x801151B8` (3).
The st14 cell-box test `0x801006DC` behaves like st1a `Stg_player_in_box` with different code, so it is left to the family lanes.

## m7-stgsingle18 r1

Named 52 single-overlay functions covering 5,272 linked bytes. st03 has 5 (356 B),
st04 has 24 (1,740 B), st05 has 4 (296 B), st06 has 8 (1,296 B), st0b has 3 (344 B),
st0c has 3 (548 B), and st0d has 5 (692 B). Most are area-table handlers that spawn
an object list on their first step; their names spell the list numbers while the
lists' contents are open. The rest are the City Hall license scene step and its
spawned-actor state-2 pass, two Boat Shop flag transitions, a Lake Jyun flag
transition, the Sub-Gate entry handoff, flag-table variants of Stg_flag_1FF_set and
four stage-request helpers written in the Stg_req layout. Caller cleanup in st0b and
st0d dropped duplicate declarations, dropped one cast formlint matched without and
spelled Player_work f00 through PL_WORK. The [Names table](naming.md#names) records
the table slots and callers.
## m7-fnname6 r1
Main still has 31 FUNCTIONAL functions named `func_` (16,408 B). Every one already has its comment and readable
locals and parameters from earlier passes, so only the function names were left to do. A rename of a FUNCTIONAL
function also edits its functest, its `src/pc/functest/main.c` and `functest.h` rows and its `tools/pc/configure_pc.py`
entries. Every such rename therefore reaches the open rows of three task groups (four row occurrences on master,
`docs/claims.md:694`, `:812`, `:821`, `:1704`): decomp m7-mainr1 r1 (still open on master; m7-claimsweep1 released it
on swfix only), lane3 m7-segroute3 r1 (two rows over `src/pc/functest/`, "done, in review") and lane4 m7-stgsingle15 r1
(`src/pc/functest/main.c`, `wraps.c`, "in progress"; the checker still counts this historical fixture row although the
next row withdraws those fixture touchpoints).

A dry run checked each name in a scratch worktree: the rename was committed there and then `tools/namepreflight.py`
was run over it. All 28 proposals (the 23 that m7-fnname5 left as proposals, plus 5 new ones) came out UNRELEASED,
with between 7 claim rows (`func_80067E6C`) and 536 (`func_8002C8CC`). So no rename landed. The 23 earlier proposal
rows are unchanged. Five new rows in the Names table are proposals: `Pool_apply_flags` (`func_8002EE90`, replacing
m7-fnname1's `Actor_pools_apply_flags`), `Shadow_queue_actor` (`func_8002C8CC`, m7-fnname3's proposal),
`Score_records_init` (`func_80067E6C`: the records are score records, because `Moji_cmd_CE_name_entry` writes names
into them and the st05 trials count in them), `Contact_reflect_speed` (`func_8004AC8C`) and `Contact_move_actor`
(`func_8004B414`, the actor twin of `Contact_move_effect`). The task report lists the rows that block each name.

`func_8004AC8C` already has its behaviour comment (`src/main/game_800485E4.c:1143`: the three masks, the x/z exchange
at corners, the return value), so that comment was left as it is; this is not because of the open lane1 m7-stgsingle8 r1
row on the file, which only blocks edits. The 31-function census also holds three functions outside the 28 dry-run rows,
each with an earlier proposal that this task did not revisit: `func_80031D5C` `Bearing_step_toward_angle` and
`func_80031F84` `Bearing_turn_quadrant` (m7-mainname2 r1), and `func_8005D6E8` `Hud_row_remove_object` (m7-names25 r1).

Fix round m7-fnname6fix r1: the dry run was redone with the functest fixture file moved to the new name, and
`tools/branchclash.py` ran on each candidate against every open lane branch (table in the task report). Five candidates
would also add game-code conflicts: `func_80048EA4`, `func_8005382C`, `func_8002EE90`, `func_8002C8CC`, `func_8004B414`.

## m7-stgname9fix r1

Fix round of m7-stgname9 (lane6). Claims: the farmhits m7-stgsingle4 rows over the st02 callbacks (0x801012E8, 0x801019DC) and the
st03 landing effect spawn (0x80101918) are stale under the 2026-11-22 rule (Servbot `mml-m7-stgsingle4-r1` done, master merge
21f22e9de8 names it, no fix round), so those renames stay. The caller audit of the whole range found one open claim: decomp's
m7-stageasm9 row names st17 `func_8010B68C` (St17_cursor_effect_start), a caller of the st17 emitter spawn; no master commit subject
names that task, so st17 `func_80105530` is back to its address name and a proposal. `Stg_actor_face_player_fadeout`'s local `v`
takes formlint's PLAIN MATCHES form (u32) in all five copies, and the functest `st09_Stg_actor_face_player_fadeout` covers their
pack and countdown. Rows fixed: the knockback row lists only its three renamed copies; the emitter step row and comment give the
equals-8 take and the reset on success; the fade-out row gives the third channel's step of 1 under mask 0x8000.

## m7-stgsingle16 r1

Named 15 single-overlay functions covering 3,500 linked bytes. The overlay counts are st03 1,
st05 2, st06 2, st07 2, st0a 1 and st0b 7. No address-named function changed by comments alone.
The [Names table](naming.md#names) records the dispatch entries, callers and field evidence,
plus ten proposals gated by matching forms, record types or pool availability.

The task report at `.team/m7-stgsingle16-r1-report.md` records the review range, active fixture
claims, shared functions and outstanding gates for earlier proposals.
## m7-stgpair4fix r1

Fix round for m7-stgpair4 r1 (review `m7-stgpair4-r1-review.md`). Six of its 27 families are back to address names, each in new
commits; their rows in `docs/naming.md` say `(proposed; stays func_...)` and give the reason:
- `Stg_watch_spawn_list` (st09, st14): a family of 7 with the five copies named earlier, so lane6's.
- `Stg_obj_links_check_hit` (st09, st1d): its renamed st09 callers keep D16 wide stores at +0xA and a formlint cast removal.
- `Stg_ground_obj_mode6_set_walk_frames` (formlint findings) and `Stg_ground_obj_mode5_slide` (D12 identical arms).
- The two FAKEMATCH families `Stg_ground_obj_mode6_walk` and `Stg_ground_obj_mode1_watch`, unnamed at stgpair4's BASE.

21 MATCHING families stay named (63 functions, 11,928 B). `Stg_ground_obj_mode6_start`, `_mode2_after_shot` and `_mode3_start`
take formlint's plain forms in st09 and st1a (byte-identical), st1a `Stg_ground_obj_take_push_hit` gets the figure for its NEEDED
cast, and the st05/st08 track-actor copies get role names (`matrix`, `step_arg`, `motion`).

## m7-stgsingle20fix r1

Review fix of m7-stgsingle20 r1. Six st05 renames go back to their address names and stay proposals (review #1): lane1's
m7-stgsingle18 claims declarations in `text_80110214.c` and `text_80110D38.c`, and its work is not on master yet. Both files are
back to their content before m7-stgsingle20 r1 (lane1's own `St05_spawn_uptown_kind_32_pair` declaration stays). Reapply once
m7-stgsingle18 is merged and its claim row is closed.

| Address | Kept | Proposed |
|---|---|---|
| `st05 0x8010BFA4` | `func_8010BFA4` | `St05_step_offset_actor_animation_21` |
| `st05 0x8010FF58` | `func_8010FF58` | `St05_update_mode_object` |
| `st05 0x801100FC` | `func_801100FC` | `St05_step_raid_actor_animation_13` |
| `st05 0x801103D8` | `func_801103D8` | `St05_update_objcall_counter_object` |
| `st05 0x80110850` | `func_80110850` | `St05_update_objcall_mode_object` |
| `st05 0x801107D8` | `func_801107D8` | `St05_step_vertical_accelerate` |

The comments and local names of `func_8010BFA4` (`text_8010AECC.c`) and `func_8010FF58` / `func_801100FC` (`text_8010C8A0.c`)
stay; those of `func_801103D8`, `func_80110850` and `func_801107D8` (`text_80110214.c`, claimed) are back to the earlier ones.
The effect-spawner comments now name both caller paths (review #5).
## m7-stgsingle19fix r1

Review m7-stgsingle19 r1 (P2 #1, P2 #2, P3 #3). Sixteen of the 23 names reached functions an earlier pass deferred or
restored as a family; they go back to address names and become `(proposed)` rows in `docs/naming.md` for the family lanes:

- st14 `80100784`, `8010098C`, `80100A54` (m7-stgsingle10 r1: st0e `801005A0`; m7-stgsingle15 r1: lane3, st0e counterparts).
- st17 `80105EC8`, `80105F90`, `80106058`, `80106120`, `801062CC`, `801063D8` (m7-stgsingle13 r1 and m7-stgsingle15 r1:
  lane6, the st0d/st0b/st0a row-step and drift-mode copies).
- st17 `80109F28`, `80109FD4` (m7-stgsingle15 r1: lane3, st0b/st06 paired-script rows) and `8010BF20` (m7-stgsingle13 r1:
  lane6, the Flutter handler and st06/st1a copies).
- st19 `80114BDC` (m7-stgsingle5 r1 `145caf8a40`; st17 `80100828`, st0d `80109834`).
- st15 `80100264`, `80100534`, `801007B8` (m7-stgsingle10 r1 and m7-stgsingle15 r1: the shared scene entry and the cue
  callbacks of st16/st18/st1e/st04 and st19/st0b/st07).

The form commits on them (formlint plain matches, the PS1-layout tag, the st14 `STG_SET_BYTE_QUAD` clear) stay. Seven names
stay, none named in an earlier family list: st17 `St17_init_scene_actor` (`8010C014`, state 0 beside the named states 1 and 2),
`St17_step_clip_00_actor` (`80108998`), `St17_init_timed_paired_script_actor` (`801078F0`), and the st19 group 0B clip rows
`St19_group_0B_hold_clip_01_pose`, `St19_group_0B_step_clip_02`, `_03`, `_04` (`80115154`, `8011520C`, `80115260`,
`801152BC`). Their claims and the release evidence of the stale rows they reach are in the task report. The st14 clear now
has a focused functest, `st14_func_80100784`.
## m7-stgsingle15 r1

Named 22 single-overlay functions covering 3,428 linked bytes. st10 has 1 (512 B),
st14 has 5 (584 B), st17 has 8 (1,084 B), st1a has 5 (904 B), and st1b has 3 (344 B).
Clarified comments and locals in the Lake Ruins pickup callback and Flutter facing
dialogue. Separate overlay commits verified the typed forms against the original
linked bytes. The [Names table](naming.md#names) records the callers and dispatch
entries. The lane report records the proposal and claim holds and the shared families.

## m7-stgpair5 r1

- Named 13 more stage families of 2 or 3 identical copies, all MATCHING: 33 functions and 13,860 linked bytes (5,616 B
  counting one copy per family), each family in one commit across its units. The rows are in `docs/naming.md`, section
  "m7-stgpair5 r1".
- The st03/st13/st1b tile-script object: `Stg_tile_script_step`, `_event_run`, `Stg_five_tile_anim_init` / `_step` and the
  life refill pair `Stg_life_refill_wait_flag` / `_run`.
- Stage helpers: `Stg_spawn_effect_pair_below`, `Stg_actor_chase_player`, `Stg_floater_rise_and_bob` (its old comment
  had the vertical sign swapped: the object rises), `Stg_row_spawn_walk_all`, `Stg_two_child_actor_update`,
  `Stg_take_hit_knock_back` and `Stg_watch_player_fidget`.
- Left for a later round: the 512 B st00/st09 FAKEMATCH pair (dying state of a big actor), the 496 B st0b/st0d pair (its
  st0d copy waits for a repair), the families other lanes hold
  (504/488/440 B, lane6; 532/520 B, open claim rows) and the st03/st13/st1b player-request helpers (no honest name yet).

## m7-stgpair5fix r1

- Review fixes for m7-stgpair5 r1 (from the master merge d69331e5de). 12 families (30 functions) keep their names.
- `Stg_tile_script_event_run` (st03 func_801138D8, st13 func_8011417C, st1b func_8010B9DC) is back to its address
  names and is a proposal in `docs/naming.md`. All three copies keep the inherited D16 word store at PL_WORK +0xC, and
  that store waits for a form repair.
- st09 `Stg_two_child_actor_update` has its original cast halfword store at +0x15E again. A typed access is form work
  for a task of its own.
- Comment fixes: the chase pair's `tail->f36 == 0` attack cooldown gate, and the spawn walkers' selective spawning
  (kinds 0x20 / 0xE0 only when the pool hands out a record). The st0e floater's s16 evidence was measured on the st0e
  copy itself.
- Claims: every row the preflight lists as UNRELEASED belongs to a task that is done in Servbot, whose bare name is in a
  master commit subject, and that has no open fix round. The stale-claim rule (2026-11-22) releases them, so no other
  rename was reverted.
## m7-stgsingle24 r1

No renames: 87 proposal rows only (12,664 linked bytes of MATCHING single-overlay functions: st17 30 (4,836 B), st19 35
(3,696 B), st1a 8 (1,412 B), st14 4 (720 B), st1d 4 (652 B), st10 1 (552 B), st13 2 (508 B), st1b 2 (188 B), st15 1 (100 B)),
covering every unexamined single above 16 B except three (addendum, m7-stgsingle26 r1: st1a `func_80119114`, a within-unit pair; st1d `func_8010E838`, no honest name; st1d `func_8010E0F0`, held as a likely `_alt` twin; the two st1d functions gain proposals below, `Stg_actor_update_fade_alt` and `Stg_actor_countdown_reset_speed_alt`, and the st1a pair stays deferred to lane3 (corrected in m7-stgsingle26fix r1)); the stubs of 16 B or less are left. In `docs/naming.md`
`### m7-stgsingle24 r1`. Ruling 21 (user 2026-11-22) lets a pass rename only in files no other lane has ever claimed. At BASE
d19aff71c2 every one of the 83 C files in `src/ovl/st10`..`st1f` has such a row by namepreflight's matcher. Rows whose
scope names the whole `src/ovl/` directory alone cover them all (lane "3" m7-card-t9l..t9x, t9zd, t9ze, t9zg and t9zz3/4;
match m7-headers1/2; swfix m7-swfix/m7-swfix2). Without those broad rows, 18 files would be free, and their 31 address-named
singles had nearly all been proposed or kept by earlier passes already.
Candidates: the 113 C-defined `func_` functions of st10-st1f that `tools/dupes.py --list` puts in no group (cross-unit,
within-unit, loose or uncertain) and that no `docs/naming*.md` row names, largest first. Left out: st1a `func_80119114`
(328 B; the same asm as st1a `func_80111C40`: a within-unit pair, for lane3) and st1d `func_8010E838` (340 B; no honest name
yet: "attack" or "close" would be a guess, and fA7 == -1 as the animation end is unproved). Y words: only st17 `func_8010F520`
says "descend", which rests on `pos.y += 8` (positive Y is down); st14 `func_8010E934` says "down", resting on `pos.y += 3` (positive Y is down), and st19 `func_8010464C` says "not below", resting on the tested comparison player pos.y <= record pos.y (negative Y is up, so the player is level or above; addendum, m7-stgsingle26 r1). st19 `func_80113930` says `slide_z` (Z only), and the
st1a quad rows name a yaw and a Y scale, which carry no direction. Devicelint: only st10 `func_80100C10` has findings (2
inherited D16 cast-wide-store), which would also hold a later rename.
Families found on reading (dupes.py had not grouped them; not proposed here, left for lane6 / lane3): st1a `func_801006F8` and
st1b `func_801007A8` are the `Stg_install_object_tables` body of st16, st18, st1c and st1e (st1d `func_80100288` too); st10
`func_801002EC`, st11 `func_801000B4`, st12 `func_801001D4` and st13 `func_801002E8` are one 104 B body (that table install
without the `D_800B5320` clear), identical apart from the six addresses. Held: st1d `func_8010E0F0` (100 B; probably the
`_alt` twin of `func_801094D4`, unchecked). Near-copies that differ only in constants stay singles (st19 group 09 clips
07/08/09, st17 cues 03/07/09, st1d areas 0/1).

## m7-ovlretry2 r1

- st19 `St19_choose_direction` (0x80106238) went FUNCTIONAL -> MATCHING; its name was applied by m7-stgfn1 r1, its locals were
  already named. The naming pass gives it a short comment. `D_80117B04` gets the proposal `St19_direction_table` in
  `docs/naming.md` only: st19/text.c has claim rows of other lanes, so ruling 21 (2026-11-22) leaves every rename there a proposal.
- The new kind view `St19DirKindRec` names its two members `probe` (+0xC4, the copy of pos, as `StgProbeRec`) and `dir` (+0x2E8).
- m7-ovlretry2fix r1 (review P2 #2): the promotion is undone, `St19_choose_direction` is FUNCTIONAL again with `u8 choice`
  (`docs/hard-m7-ovlretry2.md`); its name, comment, locals and the `St19DirKindRec` view stay.
## m7-stgsingle19fix r1

Review m7-stgsingle19 r1 (P2 #1, P2 #2, P3 #3). Sixteen of the 23 names reached functions an earlier pass deferred or
restored as a family; they go back to address names and become `(proposed)` rows in `docs/naming.md` for the family lanes:

- st14 `80100784`, `8010098C`, `80100A54` (m7-stgsingle10 r1: st0e `801005A0`; m7-stgsingle15 r1: lane3, st0e counterparts).
- st17 `80105EC8`, `80105F90`, `80106058`, `80106120`, `801062CC`, `801063D8` (m7-stgsingle13 r1 and m7-stgsingle15 r1:
  lane6, the st0d/st0b/st0a row-step and drift-mode copies).
- st17 `80109F28`, `80109FD4` (m7-stgsingle15 r1: lane3, st0b/st06 paired-script rows) and `8010BF20` (m7-stgsingle13 r1:
  lane6, the Flutter handler and st06/st1a copies).
- st19 `80114BDC` (m7-stgsingle5 r1 `145caf8a40`; st17 `80100828`, st0d `80109834`).
- st15 `80100264`, `80100534`, `801007B8` (m7-stgsingle10 r1 and m7-stgsingle15 r1: the shared scene entry and the cue
  callbacks of st16/st18/st1e/st04 and st19/st0b/st07).

The form commits on them (formlint plain matches, the PS1-layout tag, the st14 `STG_SET_BYTE_QUAD` clear) stay. Seven names
stay, none named in an earlier family list: st17 `St17_init_scene_actor` (`8010C014`, state 0 beside the named states 1 and 2),
`St17_step_clip_00_actor` (`80108998`), `St17_init_timed_paired_script_actor` (`801078F0`), and the st19 group 0B clip rows
`St19_group_0B_hold_clip_01_pose`, `St19_group_0B_step_clip_02`, `_03`, `_04` (`80115154`, `8011520C`, `80115260`,
`801152BC`). Their claims and the release evidence of the stale rows they reach are in the task report. The st14 clear now
has a focused functest, `st14_func_80100784`.

## m7-stgpair6 r1

Ruling 21 (user 2026-11-22, narrow scope) holds for this pass: a rename only in a file no other lane ever claimed. Two
historical rows are read by `tools/namepreflight.py` as covering all of `src/ovl/` (`match` m7-headers1; `swfix` m7-swfix).
Their own scope is narrower: m7-headers1 claimed only the `src/ovl/*/text.c` renames that its new header names forced
(`docs/claims.md:166`), and m7-swfix claimed `src/ovl/**` except `st00/` and `st05/` (`docs/claims.md:225`). The pass keeps
the parser's broad reading as the conservative one, so no 2- or 3-copy family qualified and it changes no code (wording
fixed in m7-stgpair6fix r1, review #2).
Thirteen families (30 functions, 4,780 B one copy each, 11,380 B in all) became `(proposed)` rows in `docs/naming.md`,
section "m7-stgpair6 r1". Five clusters:

- The player-hold marker of st0c/st10/st11: its steps 0 and 1 (`Stg_hold_marker_init`, `Stg_hold_marker_wait_interact`),
  beside the kept step 2 rows.
- The st04/st10 watcher kind: init and frame update around `Stg_watch_player_fidget` (stgpair5).
- The st0a/st0b/st0d spark-group class: slots 1 and 2.
- The two-script model-row steps (st0d/st1a, two variants; st0e/st14, the s16 form).
- The st00/st09 shootable object (init, frame update, take hit, die). The die state is the 512 B FAKEMATCH pair stgpair5 left.

Same-unit pairs (st06 `801043FC`/`801052F0`, `80104084`/`80104E70`, `8010494C`/`80105840`: script steps of two scenes) were
left: one name cannot serve two symbols in one overlay, and the bodies do not say which scene each serves.

m7-stgpair6fix r1 (review of m7-stgpair6 r1): the three stgfn2 leftovers got a disposition. st03 `func_8010D3E4`, slot 0
of `D_80117110` (first call: state 1, animation 0; then nothing), is proposed as `St03_step_idle`. st13 and st14
`func_8010D9F8` keep their address names: each is the tail of a different parent (`Stg_chase_player_timed`,
`St14_spawn_crossing_fx`), not a function. The review's notes on the call sites (one call each, two cursors per call), the
spark reset (bytes 4-7), the spark switch (groups 0-5 only), the live-bit guard and the hit branch were corrected in
`docs/naming.md`.

## m7-stgsingle21fix r1

Review m7-stgsingle21 r1 (P2 #1 to #3, P3 #6, #7). Under ruling 21 (user 2026-11-22: until swfix m7-claimevid1 merges, a
naming pass renames only in files no other lane has ever claimed), every one of the 21 names m7-stgsingle21 r1 kept goes back
to its address name: each defining unit (st03 `text.c`, st04 `text.c`, st06 `text.c` and `text_80106618.c`, st08 `text.c`,
`text_8010B248.c` and `text_801105AC.c`, st0f `text.c`) carries claim rows of lanes 3, 4, 6, match or swfix. The reverts are
rename-only, one commit per original rename commit, newest first; the comments, local names and form of the pass stay. The 21
names are `(proposed)` rows in the [Names table](naming.md#names) and can be reapplied by hand from those rows once the ruling
is lifted, with `tools/namepreflight.py` rerun. st0a `func_801004E4` keeps its address name (proposal `St0a_setup_area_locks`,
lane3 claims `st0a_Stg_entry_setup.c`). The st08 scratchpad-table installer `func_8010031C` is one of 22 linked copies (st00
to st15, including st02 `0x80100048`, st12 `0x801001D4` and st14 `0x801001E8`), a family for lane6. Two comments now state
what the code does: st03 `func_80101704` at f04 = 0xFF returns 1 and leaves flag 0x1FF as it was; st08 `func_801103A8`'s
round-3 value is D_80114244 + q * q, q = (D_80114248 - (time & ~3)) / 15 divided unsigned.

## m7-stgpair9 r1

Ruling 21 (user 2026-11-22, narrow scope) still holds at BASE `7cd94d88e4`: every one of the 178 stage source files has another
lane's claim row, so the pass changes no code. Twenty-four families (54 functions, 7,824 B one copy each, 17,688 B in all) became
`(proposed)` rows in `docs/naming.md`, section "m7-stgpair9 r1". Clusters:

- st0b/st0d `D_8011BB84` class: variant 0 (the bob that accelerates away) with its init and step, variant 4 (the bob without a
  hit test), variants 1/2 (the aim object's frame and its two near records). With stgpair8's dispatcher and variant 3, the class is
  fully proposed.
- st03/st04/st06: the waypoint actor's run and init around stgpair8's route phase.
- st0b/st0c: the Z-turn class-21 update and two cue entries that request a stage entry; st0e/st14: the title controller's phase 5
  and the cue entry that drives the linked actor's phases 1 to 3.
- st09/st13/st14/st1a: the dash until blocked, the ground object's shot, the walk toward the player; st0e/st13/st14 the flag
  tally that spawns rows; st0e/st14/st1a the spark init; st13/st1a the spark wander step; st0e/st14 the spinning object's init.
- st00/st09 the kind actor's per-frame step; st03/st1b the talk object's step; st04/st10 the watcher's turn to its home facing;
  st05/st06 the init beside the shadow-and-hit actor step.

Left: the next families by size in `tools/families.py --min-copies 2` (112 of the 136 still unproposed after this pass);
the same-overlay pairs; the `UNKNOWN` pieces; the stgpair6/7/8 rows.
## m7-stgpair10 r1

Ruling 21 (user 2026-11-22, narrow scope) still holds at BASE `b0fc7ad933`: every one of the 178 stage source files has another
lane's claim row, so the pass changes no code. A hundred families (242 functions, 12,888 B one copy each, 30,684 B in all) became
`(proposed)` rows in `docs/naming.md`, section "m7-stgpair10 r1". Clusters:

- st13/st1a: the chaser actor's init, its spark attack (back step, run, emitter init and spawn step), its charge start and charge
  end, and the hit test it queues each frame.
- st09/st14/st1a: the actor's walk, chase until dash range, dash wind-up and back-off around stgpair9's dash; the hit hop; the ground
  object's mode-2 turn pick and aim; st1a/st1d the gunner's run.
- st0e/st13/st14: the hit switch (init, step, frame update), the switch gate's frame update, the burst object's init and wait; st0e/st14
  the title controller's phase 1 walk; st03/st05/st0e the floater's mode step.
- st0b/st0c/st0d/st06: two more cue entries of the entry-request script, the hover bob's init, the bob's hover-or-hold step, the
  slot-0 follower's jitter step; st05/st0b the faces-player test.
- st05/st06/st08 the route group's slot unpack and stop checks; st03/st13/st1b the tile script's init and its event request and test;
  st17/st19 the two-channel script cursor step; st00/st13 the +0x4E0 actor's wander pick; st05/st1b the area scene hook; st04/st10
  the watcher's clear of the player selection.
- Second wave: the chaser's chase lead-in, turn-animation helper, get-up, spark-attack start and the spark's release; the st09
  actor's idle, turn, airborne move, hit-hop landing and dash recovery, the ground object's mode-2 start, the child actor's run;
  the title controller's phases 2 and 4, the player-contact and spin objects, the hit switch's hold release, the entry object's step
  and two waits, the floater's collect and the effect's rise; the scene step until fade, the player cue walks, the Z-turn offset
  slides, the tile script's flag wait; the rush and talk modes and the timed step (three jump-table families, compared whole),
  the scene callback slots, the scene area locks, the halfword script pair, the route group's step.
- Third wave (the last 20, 24-56 B): the st09 actor's state entries (idle, walk, turn-around, back-off, chase start) and hop wall
  stop, the Z-turn offset returns, the player cue idle and script-byte clear, the cue's phase 4, the contact object's tip-over,
  the scene slot stop, the skip arm after fade, the health-bar lock, the spark emitter's release, the chaser's return to chase,
  the hold marker's sprite cycle, the forward moves.

Carried: the stgpair9 review's five P3s (family wording under the relocation mask, the collision helper's guard, the spinning
object's allocation conditions, the chase pick's same-tick move, and the retrospective byte check in stgpair9's report).

Left (corrected by m7-stgpair10fix r1, review P2 #1: the pass did not exhaust the pool). The census at BASE `4c9f1c91ab` of the
distinct-overlay, all-MATCHING, address-named 2- and 3-copy stage families, each member looked up by its overlay-qualified address in
the address cell of every `docs/naming.md` table row and of this file's function rows (full list: `docs/naming.md`, end of the
"m7-stgpair10 r1" section):

| Groups | Count | Bytes (one copy) |
|---|---|---|
| eligible | 241 | |
| a row for every member (named, kept or proposed; this pass's 100 among them) | 198 | |
| a row for some members only | 25 | 7,588 B |
| no row for any member (among them st0e `func_80100E00` + st14 `func_8010E304`, 232 B; st13 `func_80101B84` + st1a `func_80117758`, 84 B) | 18 | 3,376 B |

The 43 are the next pass's pool. Also left: the same-overlay pairs; families with a non-MATCHING member; the `UNKNOWN` pieces.
## m7-stgsingle26 r1

No renames: 146 proposal rows only (25,280 linked bytes of single-overlay functions: st1a 52 (9,492 B), st1d 23 (5,788 B),
st17 19 (4,248 B), st14 20 (2,368 B), st19 22 (2,056 B), st10 2 (476 B), st16 2 (224 B), st18 2 (216 B),
st12 2 (212 B), st15 1 (124 B), st1b 1 (76 B)), in `docs/naming.md` `### m7-stgsingle26 r1`. Ruling 21 (user 2026-11-22):
at BASE cd24918339 all 83 C files of `src/ovl/st10`..`st1f` still have another lane's claim row by namepreflight's matcher.
Candidates: earlier passes (stgsingle24 and before) skipped every function any `docs/naming*.md` line mentioned, so functions
named there only in local-rename or comment rows never got a name row. This pass keys on `docs/naming.md` rows by address
instead: 178 such functions above 16 B; 14 whose source comment already says the identity is unknown were left; the rest
were read (body, table slot or callers, callees). Cross-overlay check: opcodes compared over every overlay ELF with
`jal`/`lui` targets and `%lo` offsets masked (a copy differing only in constants stays a single).
Families found (left to lane6 / lane3): st14 `func_801001E8` (the 104 B table install of st00-st15 without the
`D_800B5320` clear), st19 `func_8010055C` (the `Stg_install_object_tables` body), st17 `func_80107AEC` (also st0b
`func_80102DD8`/`func_80103410`, st19 `func_80113A2C`), st1b `func_8010157C` (st03 `func_80101B70`), st15 `func_80100A84`
(st1b `func_80101C00`), st1a `func_801177CC` (st13 `func_80101BF8`), st1d `func_801094D4` (st09/st0e/st13/st14: the 5-copy
base of the proposed `_alt` row st1d `func_8010E0F0`). Already proposed earlier, not repeated: st16 `func_80100970`,
`func_80100328`, `func_801002D4`, st18 `func_80101C08`, `func_80101D94`. Kept: st17 `func_801069BC` (glow-packet filler;
the effect is not proved). The 16 B-and-under stubs left by stgsingle24 are all cross-overlay copies (`D_800989FC = 0` in
8 overlays, `f08 = 1; f09 = 0` in 3, `(v & 0xFF) == 0x11` in 3, `f08 = 1` in 2) or `return 1`: none is a single.
Y words cite their sign in each row (negative Y is up): st14 `func_8010E8A0` (up, pos.y -= 6), `func_8010E95C` (pos.y += 5
down, -= 1 up), st1a `func_8011F208` (above the player, pos.y -= 0x3E8), `func_8011F150`/`func_8011F1AC` (height clamps),
st1d `func_8010F02C` (f46 = -0x300, upward launch), st17 `func_8010FAA0` (y = -0xBB8, above the origin), st19
`func_80107560`/`func_801052E8` (above zero) and `func_8010533C` (below zero); st18 `func_801019CC` claims no direction.
## m7-stgsingle26fix r1

Review m7-stgsingle26 r1 (P2 #1, P3 #2, P3 #3); docs only. The st13 proposal `St13_sprite_fx_init` (`func_80104654`) is
removed from `### m7-stgsingle26 r1`: its whole 656 B linked extent equals the 11 named `Stg_sprite_fx_init` copies (st00,
st09, st0a, st0b, st0c, st10, st11, st14, st19, st1a, st1d) once `tools/dupes.py`'s relocation mask is applied (they differ only in jump
targets and the jump-table and lookup-table addresses), so it is a family member, deferred to lane6. The stgname5 family row's "st13's slot 0
differs" does not hold under that mask; lane6 owns the row. Totals: 147 rows, 25,936 linked bytes before; 146 rows, 25,280
bytes after (st13 1, 656 B, gone). Guard: `tools/dupes.py --list` (every group, cross-unit, within-unit and uncertain) and
`tools/families.py` hold none of the 146 remaining proposals; a full-extent comparison of each over every linked overlay
ELF and `main.elf` (symbol extents, the same mask) matched only st13 `func_80104654`, so nothing else is deferred. The
m7-stgsingle24 r1 exceptions line now says that the two st1d functions gained proposals and st1a `func_80119114` stays a
within-unit pair for lane3.

## m7-stgsingle22 r1

Named 8 single-overlay functions (772 linked bytes): st19 6 (564 B) and st18 2 (208 B, after a `[st18]` form commit that
applies formlint's plain matches and comments the NEEDED byte countdown). The st19 anchor is the phase/cue table
`D_80118DA8` (each row word: phase in byte 0, cue in byte 1, duration in the high halfword), which holds the cue 05, 08, 0B, 0D
and 0E callbacks and the phase 1 row; the st18 anchor is the emitter state table `D_80102178` that `func_801006C0` indexes by
`f08`. The st18 names take m7-names62 r1's proposals (lane1; Servbot `mml-m7-names62-r1` done, review APPROVE, master merge
b05e05b1f1 names it), held there only for formlint body edits, with the unit prefix `St18_`. Each body was compared, call
targets and `lui` immediates masked, with every function of the built overlay ELFs and main: none has a copy above 0.70 (st19)
or 0.34 (st18) in another overlay. Y words cite no direction: cue 05 sets saved Y to -5 and the name says only `saved_y`.

Proposals: nine more st19 cue callbacks of `D_80118DA8` (phase 0 cues 06, 07, 09, 0C, 0F, 10, 11 and phase 5 cues 1 and 2)
are declared in `src/ovl/st19/text_80112D00.c`, which lane1's m7-stgsingle1 row still claims in the table, so namepreflight
reports it UNRELEASED; the names wait in the [Names table](naming.md#names). Cue 12 (`0x8011122C`, 48 B) has copies in st00
(0x80101DAC, 0x80101598, 0x801014BC: same opcodes, 0.92 with operands) and is left to the family lanes.

## m7-stgsingle22fix r1

Fix round of [m7-stgsingle22 r1](#m7-stgsingle22-r1) (review `m7-stgsingle22-r1-review.md`), under ruling 21 (user 2026-11-22: a
naming pass renames only functions in files no other lane has ever claimed; a faulted rename in a claimed file reverts to a proposal).

- **Reverted to proposals (8).** `src/ovl/st18/text.c` carries other lanes' claim rows (lane6 m7-lane6m1, swfix m7-swfix..swfix22 and
  m7-names11, lane3 m7-families1..5, decomp m7-retry10b and m7-stagefix2, ...), and so does `src/ovl/st19/text_801106C4.c`. The
  names go back to the address names with their symbol rows removed; the Names table keeps each as `(proposed)`:
  st18 `0x801005D0` `St18_begin_type_0E_emission`, `0x801005E8` `St18_emit_type_0E_child_every_5_ticks`; st19 `0x80110C88`,
  `0x80110DAC`, `0x80110F00`, `0x80110FE0`, `0x80111024` (phase 0 cues 05, 08, 0B, 0D, 0E) and `0x801113C4` (the phase 1 row). The
  comments and locals of the naming pass stay; the st18 plain forms (b8d0877006, e206c03cda) stay.
- **Historical claim row restored.** `docs/claims.md:160` (the October 9 lane6m1 row) reads `st18:func_801005D0` again, as before
  66301c98cd; its release for the address name is that row's own `done 2026-10-09 (m7-lane6m1 r1)` state and the master subject
  `cd51562aec`. No other historical row in the range was edited.
- **The nine held st19 proposals** (phase 0 cues 06, 07, 09, 0C, 0F, 10, 11 and phase 5 cues 1, 2: `0x80110CCC`, `0x80110D14`,
  `0x80110DF0`, `0x80110F44`, `0x801110B4`, `0x80111144`, `0x8011119C`, `0x801119DC`, `0x80111A78`) are defined in
  `src/ovl/st19/text_801106C4.c` and declared in **both** `src/ovl/st19/text_80112D00.c` (lines 347-362) and
  `src/ovl/st19/text_801141F4.c` (lines 346-361): a later rename covers all three files. Owners: `text_80112D00.c` farmhits (lane1)
  m7-stgsingle1 (in progress) and swfix m7-retry9c; `text_801106C4.c` as above.
- **Skipped-file owners** (addendum, m7-stgsingle24 r1; claims lines at its BASE d19aff71c2): `text_801106C4.c` lane3 m7-retry8b
  (`docs/claims.md:536`) and lane6 m7-padb3 (:690); `text_80112D00.c` farmhits (lane1) m7-stgsingle1 (:1068, :1172, released) and swfix
  m7-retry9c (:518); `text_801141F4.c` lane4 only (:1081, :1086, :1177, :1810-1811); `src/pc/functest/wraps.c` not touched, not deferred.
- **Tests.** `src/pc/functest/st18_func_801005E8.c` covers both emitter states (review P3 #3).
- **Comment.** The phase 1 comment of `func_801113C4` names the `& 3` selector mask again (review P3 #4).

## m7-stgsingle20fix2 r1

Review m7-stgsingle20fix r1 (P2 #1, P3 #2), under ruling 21 (user 2026-11-22): every st05 file of the m7-stgsingle20 r1
pass has other lanes' claim rows, so no rename there stays. The 28 names fix r1 kept (late-release clause (iii) fails: the
stgsingle16 merge was already in decomp before fix r1's Step 0) go back to their address names, with declarations, callers,
symbols, the functest double, wraps asserts and `configure_pc.py` entries, and become `proposed` rows in `docs/naming.md`
("kept by m7-stgsingle20fix2 r1"): the families of 78ef0de347, 0dcba1af57 (+ the func_80116B70 half of abb33c3080),
77836502a1, c1cb023622, 517a9dc955, 5d2419f1a2, cdf203aa3d and 9b4f8d0a20 (the last also reverted: same files, same rule).
The pass's comments and local names in the st05 files go too, including the fix r1 effect-spawner comment edits and the
comments fix r1 had kept on `func_8010BFA4`, `func_8010FF58` and `func_801100FC`; the corrected wording stays in their
naming rows. The st05 C files, `st05obj.h`, the symbols file, the functests and `configure_pc.py` now equal master's text,
except two non-rename edits that stay: `func_8011F988`'s formlint plain form (ac3b600ee5) and the dropped duplicate
`func_80120348` declarations (1b82ca39fa).
## m7-stgsingle23 r1

- Naming pass on one-copy (single) stage-overlay functions still called `func_`, st00-st0f except st05 (decomp's), from BASE
  da786fcd2b. **Proposals only, no code change:** ruling 21 (user 2026-11-22, narrow scope) renames only in files no other lane
  has ever claimed, and every `src/ovl/st00`..`st0f` C file is covered by other lanes' claim rows (the broad `src/ovl/` rows of
  lane3 m7-card-t9*, m7-families1-5, lane4 m7-lane4a-d, lane6 m7-lane6big1, swfix m7-swfix*, match m7-headers1/2, plus per-file rows).
  Only the `config/symbols.us.stNN.txt` files are unclaimed, and a rename cannot touch only them.
- Candidates: plain-C (MATCHING or FAKEMATCH) functions named `func_` with no `docs/naming.md` row, in no `tools/families.py`
  family (835 functions, 112,760 B). Taken largest first per overlay; 93 proposals (30,356 B; the st08 `0x801082F0` duplicate was dropped in m7-stgsingle25 r1), the rows in `docs/naming.md` beside
  the m7-stgsingle21fix proposals. Every name comes from the body, its callers or table slot and its callees (behaviour rows).

| Overlay | Proposals | Bytes |
| --- | ---: | ---: |
| st00 | 12 | 4,064 |
| st01 | 1 | 516 |
| st02 | 4 | 980 |
| st03 | 6 | 1,984 |
| st04 | 5 | 2,616 |
| st06 | 22 | 5,496 |
| st09 | 8 | 3,744 |
| st0a | 16 | 4,296 |
| st0b | 19 | 6,660 |
| **Total** | **93** | **30,356** |

- Looked at and not proposed (meaning unread, already proposed, a name clash, or a family):
  - st00 0x801053B8 (904 B): already proposed (naming-log, m7-userpath60: `Stg_slot_approach_state`)
  - st00 0x801062EC (416 B): meaning unread: generic actor-slot frame wrapper, actor not identified
  - st03 0x8010D9A4 (324 B): meaning unread: actor init, sets fields only, actor not identified
  - st03 0x8010C6A8 (320 B): meaning unread: actor init, sets fields only, actor not identified
  - st03 0x8010D130 (312 B): meaning unread: actor init, sets fields only, actor not identified
  - st00 0x80106584 (308 B): meaning unread: group-flag step of an unidentified actor slot
  - st03 0x8010FE24 (296 B): meaning unread: run of an unidentified actor family (twin of 0x80111F98)
  - st03 0x8010FF4C (288 B): meaning unread: init twin of Stg_route_actor_init, actor not identified
  - st03 0x80111F98 (256 B): meaning unread: run of an unidentified actor family, table D_80117414
  - st03 0x80112098 (248 B): meaning unread: init twin of Stg_route_actor_init, actor not identified
  - st00 0x8010E500 (248 B): meaning unread: owner and camera words unknown (its comment says so)
  - st00 0x8010648C (248 B): meaning unread: actor-slot init, actor not identified
  - st00 0x8010673C (196 B): meaning unread: two-phase action, fields +0x34C/+0x384 opaque
  - st03 0x8011006C (188 B): meaning unread: state step of unidentified actor (D_801171F0 table)
  - st00 0x80101364 (184 B): meaning unread: timed title cue, record roles opaque
  - st06 0x801180F8 (644 B): meaning unread: five-state firing machine of the +0x440-tail record, purpose open
  - st06 0x80107B94 (540 B): meaning unread: scene sequence with no located table slot or caller
  - st06 0x80111264 (520 B): meaning unread: turn/chase state with timed spawns, actor identity open
  - st06 0x8010F154 (520 B): meaning unread: generic per-frame update through D_80125204, actor unknown
  - st06 0x8011ADD0 (512 B): already proposed (St06_step_texture_u_scroll)
  - st06 0x80119514 (468 B): already proposed (St06_init_city_hall_linked_slots)
  - st06 0x8010246C (464 B): meaning unread: scene setup sequence with many unnamed calls
  - st06 0x80110F18 (448 B): already proposed (St06_step_actor_effect_burst)
  - st06 0x8010374C (440 B): meaning unread: CD-load scene sequence, scene content unknown
  - st06 0x801081B0 (408 B): meaning unread: scene sequence of unnamed helpers and CD requests
  - st06 0x8011201C (396 B): meaning unread: generic per-frame step, object kind not shown
  - st06 0x801110D8 (376 B): already proposed (St06_step_actor_timed_visibility)
  - st06 0x80101DAC (368 B): already proposed (St06_step_stage_flag_607_turn)
  - st06 0x801144DC (364 B): meaning unread: two-phase animation-row handler, purpose open
  - st06 0x8011B00C (344 B): already proposed (St06_init_city_hall_map_slots)
  - st06 0x80110BA4 (344 B): already proposed (St06_step_actor_with_variant_dispatch)
  - st06 0x80114648 (336 B): already proposed (St06_step_timed_animation_row)
  - st06 0x80102B3C (288 B): already proposed (St06_step_load_variant_scene_script)
  - st06 0x80113784 (284 B): meaning unread: generic actor init, only constants differ from siblings
  - st06 0x80112C9C (284 B): meaning unread: generic actor init, only constants differ from siblings
  - st06 0x80113A1C (280 B): meaning unread: generic actor init twin, no distinguishing behaviour
  - st06 0x8010DAE0 (276 B): meaning unread: generic actor init, no distinguishing behaviour
  - st06 0x80116C20 (264 B): meaning unread: generic per-frame dispatch through D_8012587C
  - st06 0x80110E20 (248 B): meaning unread: mode dispatcher with unnamed movement helpers
  - st06 0x8011193C (244 B): meaning unread: vertical move until ground test, direction of f46 unproven
  - st06 0x8011611C (240 B): meaning unread: D_800C4C58-timed cue table calls, scene unknown
  - st06 0x80106AAC (236 B): meaning unread: slot scan plus flags 0x318-0x31A, purpose open
  - st06 0x80103998 (236 B): meaning unread: CD request and setup step, scene unknown
  - st06 0x801196E8 (232 B): meaning unread: re-placement over a second table, twin of a proposed init; needs owner
  - st06 0x80114798 (232 B): meaning unread: generic two-phase animation handler
  - st06 0x8011680C (212 B): meaning unread: D_800C4C58-timed cue script, scene unknown
  - st06 0x8011569C (200 B): meaning unread: carries the D_800C4C70 record, relation unknown
  - st06 0x80114CFC (200 B): meaning unread: animation countdown step, purpose open
  - st06 0x801129A4 (188 B): meaning unread: talker set-up, only heading constant distinguishes it
  - st06 0x8010D7E8 (188 B): meaning unread: talker set-up shared by two state machines
  - st06 0x801067CC (176 B): already proposed (kept row in naming-log)
  - st06 0x80116D28 (172 B): meaning unread: generic init step of D_8012587C
  - st06 0x80116994 (172 B): meaning unread: D_800C4C58-timed cue script, scene unknown
  - st06 0x80116760 (172 B): meaning unread: D_800C4C58-timed cue script, scene unknown
  - st06 0x80116570 (172 B): meaning unread: D_800C4C58-timed cue script, scene unknown
  - st06 0x8010F490 (172 B): meaning unread: generic mode dispatcher through D_80125218
  - st06 0x80113B34 (168 B): meaning unread: turn then func_80063BC8 request, request meaning open
  - st06 0x80115524 (164 B): meaning unread: generic init with motion constants
  - st06 0x80103C34 (164 B): meaning unread: table copy into D_800BBA90 entries, purpose open
  - st06 0x80102EB8 (164 B): meaning unread: generic script step through fA4 word 1
  - st06 0x80115FA8 (160 B): meaning unread: init of a +0x4E0 cue actor, purpose open
  - st06 0x8011B444 (156 B): meaning unread: minimum of func_80037C14 cell values, callee meaning open
  - st0b 0x8010552C (612 B): meaning unread: alternating anim, effect nibble and facing-window state machine
  - st04 0x80101C1C (548 B): meaning unread: player placement plus camera script, idle loop purpose open
  - st0b 0x80101270 (528 B): meaning unread: one phase of a scene script, CD and camera, purpose open
  - st0b 0x8010D288 (524 B): meaning unread: generic flag-driven mode/sub-state stepper of D_8011B43C
  - st04 0x80102FA0 (468 B): meaning unread: pace-and-turn step with front-box check, actor role open
  - st0b 0x80102270 (448 B): meaning unread: one phase of a scene script, CD and camera, purpose open
  - st0b 0x8010DC28 (432 B): meaning unread: chase-record step with flag masks, role open
  - st07 0x80104B34 (416 B): already proposed
  - st0b 0x8010D558 (340 B): meaning unread: flag ramps of f54 and a sound threshold, role open
  - st0b 0x80114B44 (336 B): meaning unread: matrix scale/rotation effect step, effect role open
  - st04 0x8010849C (336 B): meaning unread: init of a scaled rotated object, kind unknown
  - st04 0x80104CB8 (336 B): meaning unread: generic per-frame dispatcher of D_8010C980, kind unknown
  - st07 0x80100598 (320 B): already proposed
  - st0b 0x80105404 (296 B): meaning unread: flag/sound state step with facing window, role open
  - st07 0x80102EA8 (292 B): already proposed
  - st07 0x80102D84 (292 B): already proposed
  - st0b 0x80114C94 (280 B): meaning unread: matrix scale/rotation effect step, effect role open
  - st0b 0x8010CD90 (272 B): meaning unread: generic per-frame dispatcher of D_8011B438, kind unknown
  - st04 0x80104BA8 (272 B): meaning unread: init of an object of unknown kind (twin of st05 func_8010FE4C)
  - st0b 0x80117830 (264 B): meaning unread: sets Game_work mode 10, whose meaning is not documented
  - st0b 0x8010CC94 (252 B): meaning unread: init of an object of unknown kind (its comment says so)
  - st0b 0x80100E8C (248 B): meaning unread: mixed scene step: hides records, stage request, spawns entries
  - st0b 0x80116228 (220 B): meaning unread: effect ageing handler, no behaviour comment to build on
  - st07 0x801012A0 (204 B): already proposed
  - st07 0x80103460 (188 B): already proposed
  - st0b 0x80116170 (184 B): meaning unread: effect start handler, no behaviour comment to build on
  - st04 0x801083E4 (184 B): meaning unread: generic dispatcher of D_8010CBB0 plus near-table entry
  - st04 0x801053BC (184 B): meaning unread: returns an item-or-message code by scene flags, use open
  - st07 0x80103EDC (180 B): already proposed
  - st0b 0x8010403C (172 B): name clash: animation 3 script cues already names 0x80103240
  - st0b 0x801037AC (172 B): name clash: animation 9 also started by 0x80102B30 with another row helper
  - st0b 0x80102B30 (172 B): name clash: animation 9 also started by 0x801037AC with another row helper
  - st0b 0x80102430 (172 B): meaning unread: scene script phase dispatcher through fA4, purpose open
  - st0b 0x8010E5F0 (168 B): meaning unread: anim 0 with f0D toggled by scene bytes, role open
  - st09 0x80109260 (904 B): meaning unread: table state machine at 0x8011DFA0, moves, purpose opaque
  - st09 0x80105658 (536 B): meaning unread: generic stage-object step, kind not shown
  - st0a 0x8010DAA8 (352 B): meaning unread: woods boss row 5 sound/flash chain, purpose opaque
  - st0a 0x8010E9C8 (376 B): meaning unread: model-entry side tweaks, what the side is unknown
  - st0a 0x8010E95C (108 B): meaning unread: returns 4 or 3 from counters, meaning open
  - st0a 0x8010F0F4 (252 B): meaning unread: its comment says the handlers' common job is unknown
  - st03 0x8010D268: dropped at review: the drafted name only spelled its table address (D_80117110)
  - st00 0x80117640: dropped at review: the drafted name only spelled its row-table address (D_8011CDCC)
  - st06 0x8010214C: left to lane6: the 0.975 spawn-list template with copies in st03, st04 and st05 (m7-stgsingle18 r1)
  - st08 0x801082F0 (464 B): already proposed as `Stg_run_camera_hold_scene` (m7-stageasm49, this file's row); the duplicate `St08_step_scene_camera_on_target` row was dropped in m7-stgsingle25 r1 (stgsingle23 review P3 #1)

## m7-stgsingle25 r1

- Naming pass on the remaining one-copy (single) stage-overlay functions still called `func_`, st00-st0f except st05 (decomp's),
  from BASE 8e18ee0f8f. **Proposals only, no code change:** ruling 21 (user 2026-11-22, narrow scope) is still in force (swfix
  m7-claimevid1 is not on master), and every C file in `src/ovl/st00`..`st0f` carries other lanes' claim rows (the broad `src/ovl/`
  rows and per-file rows, as m7-stgsingle23 r1 found), so each name waits as a row in `docs/naming.md`.
- Candidates: plain C (MATCHING or FAKEMATCH, outside `#ifdef NON_MATCHING`), still `func_`, whose address appears nowhere in
  `docs/naming.md` or `docs/naming-log.md` (so no earlier proposal, keep decision or deferral is re-picked), and in no multi-member
  `tools/families.py` family: 194 functions, 18,528 B. All 194 were examined: 173 proposals (17,248 B), 21 deferred.
  - **Census correction (m7-stgsingle27 r1, stgsingle25 review P3 #3):** the bare-address filter above also dropped functions
    whose address is named only for another overlay (st00 `func_80100D34` and `func_801016B0` share their addresses with
    st19 and st16 rows) or only inside another row's text, so "every remaining single has been looked at" was wrong. Keyed by
    overlay and address instead (a decision is a table row whose first cell names that overlay's address, directly or under a
    table or line scoped to that overlay, or a `- stXX 0xADDR (N B): ...` not-proposed or deferral line), and with a family
    being a multi-member `tools/families.py` family or a body (jal targets, `lui` and `lui`/`$gp`-based offsets masked) that
    also occurs in another built unit, the BASE `dfabb1ae1f` census of st00-st04 and st06-st0f is: 2,298 plain-C `func_`
    functions (347,332 B); 1,537 family members (200,476 B); 761 singles (146,856 B), of which 559 (123,552 B) carry a
    decision (418 proposal rows, 35 kept rows, 89 not-proposed or deferral lines, 17 other keep or local dispositions) and
    **202 (23,304 B) none** (135 never mentioned in a decision, 67 with only a locals-rename row). Those 202 are the
    candidates of [m7-stgsingle27 r1](#m7-stgsingle27-r1). The stgsingle23 and stgsingle25 passes together hold 266 proposals
    (93 + 173), not about 360.
  - **Size-less lines (m7-stgsingle27fix r1, stgsingle27 review P2):** the count above read only `- stXX 0xADDR (N B): ...` lines
    and missed the three size-less disposition lines under [m7-stgsingle23 r1](#m7-stgsingle23-r1) (`- stXX 0xADDR: ...`). st03
    0x8010D268 also has a kept row, so it was counted already; st00 0x80117640 (224 B, dropped at review) and st06 0x8010214C
    (236 B, left to lane6 as the spawn-list template of st03, st04 and st05) were not. With them the BASE `dfabb1ae1f` census
    is: 761 singles (146,856 B), 561 (124,012 B) with a decision (418 proposal rows, 35 kept rows, 91 not-proposed, deferral or
    disposition lines, 17 other keep or local dispositions) and **200 (22,844 B) none**. A wider scan of prose (lines that
    name the overlay and the address outside a table) found five more notes, all from conversion passes that left a name
    "until the actor is identified": st00 0x80115DF4 (m7-userpath57), 0x80115BD8 (m7-userpath59), 0x80115C4C (m7-userpath60),
    0x80115CA4 (m7-userpath61) and 0x8010148C (m7-sweep92). They are not decisions under the key above, and m7-stgsingle27's
    behaviour names do not name the actor, so their proposals stay; the orchestrator may defer them instead.
- Hex numbers in names (animation, pose, frame, kind) are upper-case digits without `0x`, as in earlier `_pose_1A` names; stage ids
  are lower-case (`stage0b`). Negative Y is up throughout.

| Overlay | Proposals | Bytes |
| --- | ---: | ---: |
| st00 | 76 | 6,316 |
| st01 | 1 | 92 |
| st03 | 4 | 288 |
| st04 | 6 | 580 |
| st06 | 25 | 2,716 |
| st08 | 4 | 616 |
| st09 | 4 | 472 |
| st0a | 8 | 1,220 |
| st0b | 20 | 2,000 |
| st0d | 4 | 376 |
| st0e | 19 | 2,072 |
| st0f | 2 | 500 |
| **Total** | **173** | **17,248** |

- Deferred (meaning unread):
  - st06 0x8010F7E8 (104 B): meaning unread: table step that runs func_80110AF0 on f32C mask 0x02 and D_80125234[f09], then clears f340; the callee and the fields are unnamed
  - st0e 0x8010E7F8 (76 B): meaning unread: D_80110C60[0] picks f08 = 2 or mode 1 from D_800C1B62[0] != 3 and D_800C1C84 == 0x3F; neither global is identified
  - st0b 0x80100F84 (36 B): meaning unread: cue in D_80119CAC clears f0D of the record at f28 at frame 0xA; the child's f0D use is not read
  - st00 0x8010F0B4 (140 B): meaning unread: plain set-up (register, scale 0x200, colour 0x4210, f128 = 0xD, animation 0) of an object run by func_8010F314 whose kind is not identified
  - st00 0x801044B4 (112 B): meaning unread: plain set-up (register, scale 0x200, colour 0x4210, heading 0xC00, animation 0) of an object run by func_80104474 whose kind is not identified
  - st00 0x8010CF0C (84 B): meaning unread: starts animation 0x17 and sets f108 = 0x14, f114 = 0x15 (state 0 of its caller); what f108/f114 hold is not known
  - st06 0x801028B8 (80 B): meaning unread: cue of D_80123468 that sets D_800C0F96 to 0, or to D_800B52D4 from tick 0x131 on, then runs the camera script; neither global is identified
  - st00 0x80101D88 (36 B): meaning unread: cue of D_8011BE44 that on tick 0x23 writes 0xC to byte +0x128 of the record at f28; what that byte holds is not known
  - st03 0x8010F238 (16 B): meaning unread: entry 5 of D_80117198 only sets f08 = 1 and f09 = 0; the object it belongs to is not identified
  - st00 0x80113BF0 (64 B): meaning unread: copies f38 x/y/z from the scene child D_800C4C88[f0C]; what f38 holds in this record is unknown
  - st0c 0x8010012C (60 B): meaning unread: a bare dispatch D_8010BE80[f04]; the table's handlers were not read, a name would only spell the table
  - st00 0x80113054 (56 B): meaning unread: f38.y +2 on odd frames (scratchpad frame counter bit 0), -2 on even; what f38 is here is unknown
  - st06 0x801177A4 (44 B): meaning unread: in state 0 steps state, clears fAC and sets f440 mask 0x20; the mask's meaning is unknown
  - st0e 0x8010571C (28 B): meaning unread: sets f376 0x80, clears fAC and selects mode f09 1; fields f376 and fA7 (the caller's gate) unknown
  - st06 0x80111250 (20 B): meaning unread: only sets f32C mask 0x01; the flag's meaning is unknown
  - st0f 0x8010383C (16 B): meaning unread: returns (code & 0xFF) == 0x11 for kind f02 (stored in fAC); what kind 0x11 is is unknown
  - st0a 0x80108624 (12 B): meaning unread: stores value & 0x3F in byte +0x89; the field is unknown
  - st00 0x80113A6C (148 B): meaning unread: steps a frame counter f0D (state++ at 7), adds 0x100000 to D_800BC744[0] and lowers f38.z; what D_800BC744 and func_80113D64 (1 in 4 frames) are is not read
  - st0b 0x80106228 (80 B): meaning unread: sets f15E 0x4210, steps the byte +0x43C and f0D, clears f440/+0x442/+0x45E, clears f380 mask 0x4000 and sets mask 0x02 on the byte at the +0x450 pointer; the unnamed +0x43C..+0x45E block is not read
  - st0b 0x80105DC8 (44 B): meaning unread: clears two halfwords and steps the first byte of the 8-byte entry f38E of an unnamed array at +0x424; what the array holds is not read
  - st0b 0x801060E0 (24 B): meaning unread: clears the halfwords +0x438/+0x43A and steps the byte +0x434 of an unnamed block; no caller in C
- Review fixes for m7-stgpair5 r1 (from the master merge d69331e5de). 12 families (30 functions) keep their names.
- `Stg_tile_script_event_run` (st03 func_801138D8, st13 func_8011417C, st1b func_8010B9DC) is back to its address
  names and is a proposal in `docs/naming.md`. All three copies keep the inherited D16 word store at PL_WORK +0xC, and
  that store waits for a form repair.
- st09 `Stg_two_child_actor_update` has its original cast halfword store at +0x15E again. A typed access is form work
  for a task of its own.
- Comment fixes: the chase pair's `tail->f36 == 0` attack cooldown gate, and the spawn walkers' selective spawning
  (kinds 0x20 / 0xE0 only when the pool hands out a record). The st0e floater's s16 evidence was measured on the st0e
  copy itself.
- Claims: every row the preflight lists as UNRELEASED belongs to a task that is done in Servbot, whose bare name is in a
  master commit subject, and that has no open fix round. The stale-claim rule (2026-11-22) releases them, so no other
  rename was reverted.
## m7-stgsingle24 r1

Review m7-stgsingle19 r1 (P2 #1, P2 #2, P3 #3). Sixteen of the 23 names reached functions an earlier pass deferred or
restored as a family; they go back to address names and become `(proposed)` rows in `docs/naming.md` for the family lanes:

- st14 `80100784`, `8010098C`, `80100A54` (m7-stgsingle10 r1: st0e `801005A0`; m7-stgsingle15 r1: lane3, st0e counterparts).
- st17 `80105EC8`, `80105F90`, `80106058`, `80106120`, `801062CC`, `801063D8` (m7-stgsingle13 r1 and m7-stgsingle15 r1:
  lane6, the st0d/st0b/st0a row-step and drift-mode copies).
- st17 `80109F28`, `80109FD4` (m7-stgsingle15 r1: lane3, st0b/st06 paired-script rows) and `8010BF20` (m7-stgsingle13 r1:
  lane6, the Flutter handler and st06/st1a copies).
- st19 `80114BDC` (m7-stgsingle5 r1 `145caf8a40`; st17 `80100828`, st0d `80109834`).
- st15 `80100264`, `80100534`, `801007B8` (m7-stgsingle10 r1 and m7-stgsingle15 r1: the shared scene entry and the cue
  callbacks of st16/st18/st1e/st04 and st19/st0b/st07).

The form commits on them (formlint plain matches, the PS1-layout tag, the st14 `STG_SET_BYTE_QUAD` clear) stay. Seven names
stay, none named in an earlier family list: st17 `St17_init_scene_actor` (`8010C014`, state 0 beside the named states 1 and 2),
`St17_step_clip_00_actor` (`80108998`), `St17_init_timed_paired_script_actor` (`801078F0`), and the st19 group 0B clip rows
`St19_group_0B_hold_clip_01_pose`, `St19_group_0B_step_clip_02`, `_03`, `_04` (`80115154`, `8011520C`, `80115260`,
`801152BC`). Their claims and the release evidence of the stale rows they reach are in the task report. The st14 clear now
has a focused functest, `st14_func_80100784`.

## m7-stgpair6 r1

Ruling 21 (user 2026-11-22, narrow scope) holds for this pass: a rename only in a file no other lane ever claimed. Two
historical rows are read by `tools/namepreflight.py` as covering all of `src/ovl/` (`match` m7-headers1; `swfix` m7-swfix).
Their own scope is narrower: m7-headers1 claimed only the `src/ovl/*/text.c` renames that its new header names forced
(`docs/claims.md:166`), and m7-swfix claimed `src/ovl/**` except `st00/` and `st05/` (`docs/claims.md:225`). The pass keeps
the parser's broad reading as the conservative one, so no 2- or 3-copy family qualified and it changes no code (wording
fixed in m7-stgpair6fix r1, review #2).
Thirteen families (30 functions, 4,780 B one copy each, 11,380 B in all) became `(proposed)` rows in `docs/naming.md`,
section "m7-stgpair6 r1". Five clusters:

- The player-hold marker of st0c/st10/st11: its steps 0 and 1 (`Stg_hold_marker_init`, `Stg_hold_marker_wait_interact`),
  beside the kept step 2 rows.
- The st04/st10 watcher kind: init and frame update around `Stg_watch_player_fidget` (stgpair5).
- The st0a/st0b/st0d spark-group class: slots 1 and 2.
- The two-script model-row steps (st0d/st1a, two variants; st0e/st14, the s16 form).
- The st00/st09 shootable object (init, frame update, take hit, die). The die state is the 512 B FAKEMATCH pair stgpair5 left.

Same-unit pairs (st06 `801043FC`/`801052F0`, `80104084`/`80104E70`, `8010494C`/`80105840`: script steps of two scenes) were
left: one name cannot serve two symbols in one overlay, and the bodies do not say which scene each serves.

m7-stgpair6fix r1 (review of m7-stgpair6 r1): the three stgfn2 leftovers got a disposition. st03 `func_8010D3E4`, slot 0
of `D_80117110` (first call: state 1, animation 0; then nothing), is proposed as `St03_step_idle`. st13 and st14
`func_8010D9F8` keep their address names: each is the tail of a different parent (`Stg_chase_player_timed`,
`St14_spawn_crossing_fx`), not a function. The review's notes on the call sites (one call each, two cursors per call), the
spark reset (bytes 4-7), the spark switch (groups 0-5 only), the live-bit guard and the hit branch were corrected in
`docs/naming.md`.

## m7-stgsingle21fix r1

Review m7-stgsingle21 r1 (P2 #1 to #3, P3 #6, #7). Under ruling 21 (user 2026-11-22: until swfix m7-claimevid1 merges, a
naming pass renames only in files no other lane has ever claimed), every one of the 21 names m7-stgsingle21 r1 kept goes back
to its address name: each defining unit (st03 `text.c`, st04 `text.c`, st06 `text.c` and `text_80106618.c`, st08 `text.c`,
`text_8010B248.c` and `text_801105AC.c`, st0f `text.c`) carries claim rows of lanes 3, 4, 6, match or swfix. The reverts are
rename-only, one commit per original rename commit, newest first; the comments, local names and form of the pass stay. The 21
names are `(proposed)` rows in the [Names table](naming.md#names) and can be reapplied by hand from those rows once the ruling
is lifted, with `tools/namepreflight.py` rerun. st0a `func_801004E4` keeps its address name (proposal `St0a_setup_area_locks`,
lane3 claims `st0a_Stg_entry_setup.c`). The st08 scratchpad-table installer `func_8010031C` is one of 22 linked copies (st00
to st15, including st02 `0x80100048`, st12 `0x801001D4` and st14 `0x801001E8`), a family for lane6. Two comments now state
what the code does: st03 `func_80101704` at f04 = 0xFF returns 1 and leaves flag 0x1FF as it was; st08 `func_801103A8`'s
round-3 value is D_80114244 + q * q, q = (D_80114248 - (time & ~3)) / 15 divided unsigned.

## m7-stgsingle27 r1

- Naming pass on the one-copy (single) stage-overlay functions still called `func_` in st00-st04 and st06-st0f (st05 is decomp's)
  that no earlier pass decided under an overlay-scoped key, from BASE `dfabb1ae1f` (the census is in the correction under
  [m7-stgsingle25 r1](#m7-stgsingle25-r1): 202 functions, 23,304 B; 200 functions, 22,844 B once the size-less lines are read,
  see its "Size-less lines" bullet). **Proposals only, no code change:** at BASE ruling 21 (user 2026-11-22, narrow scope) was in
  force and every C file in `src/ovl/st00`..`st0f` carries other lanes' claim rows, so each name waits as a row in
  `docs/naming.md`. (Corrected in m7-stgsingle27fix r1: merging swfix m7-claimevid1 does not lift ruling 21 or allow a rename.
  Its `namepreflight --evidence` output is advisory only (ruling 22). Whether a proposal may later be applied is decided per file
  by ruling 23: no live claim of another lane, the function's range lint-clean at BASE, `tools/branchclash.py` clean and an own
  claim row first.)

- Candidates are keyed by overlay and address (see the census correction); the family test is a multi-member
  `tools/families.py` family or a masked body that also occurs in another built unit. All 202 were examined: 199 proposals
  (22,976 B), 3 deferred. After m7-stgsingle27fix r1: 198 proposals (22,740 B), 3 deferred (328 B), 1 removed (see below). Four read-only helper agents drafted the rows from the body,
  the callers and the callees; each name is unique and unused in `src/ include/ config/ docs/naming*.md` (grep -w).
  Name style follows m7-stgsingle25 r1 (upper-case hex digits without `0x`, negative Y is up).

| Overlay | Proposals | Bytes |
| --- | ---: | ---: |
| st00 | 57 | 4,752 |
| st02 | 2 | 132 |
| st03 | 3 | 384 |
| st04 | 4 | 412 |
| st06 | 43 | 4,168 |
| st08 | 15 | 2,564 |
| st09 | 1 | 84 |
| st0a | 12 | 2,372 |
| st0b | 30 | 3,192 |
| st0d | 13 | 2,112 |
| st0e | 16 | 2,196 |
| st0f | 2 | 372 |
| **Total** | **198** | **22,740** |

- Fix round m7-stgsingle27fix r1 (stgsingle27 review; the table above is after it):
  - Removed: st06 0x8010214C (236 B). Its proposal row `St06_spawn_area_list_and_flag_slots` is gone; the function stays left
    to lane6 as the 0.975 spawn-list template with copies in st03, st04 and st05 ([m7-stgsingle23 r1](#m7-stgsingle23-r1)).
  - Re-proposed: st00 0x80117640 (224 B), dropped at review in m7-stgsingle23 r1 because the drafted name only spelled its
    row-table address. Its row now proposes `St00_step_effect_motion_rows` (was `St00_step_effect_by_row_table`), a name for what
    the rows do. Of the 198 proposals, 197 (22,516 B) are the census's undecided functions and this one is a re-proposal; with the
    3 deferrals (328 B) that covers the 200 undecided functions (22,844 B).
  - Corrected: st0e 0x801052EC (the ceiling rise) calls func_8010571C, which only sets the timer and selects substate 1; the
    countdown is St0e_step_child_turn_countdown (func_80105344), which runs that substate afterwards.
  - Guard: `tools/dupes.py --list` (BASE `289a45cfae`) puts none of the 198 in any group (cross-unit, within-unit, loose or
    uncertain), keyed by overlay and address; nothing else was removed.

- Deferred (meaning unread):
  - st00 0x801066D8 (100 B): meaning unread: D_8011C00C[0] of func_80106584; state 0 sets state 1 and clears fAC and f350, then sets bit 0 of the +0x348 group flags while the word +0x80 is at most 0x4E200; what +0x80 holds (a distance or a timer) and what the flag triggers are not identified.
  - st0b 0x80103D5C (132 B): meaning unread: per-frame ObjCall (D_801190B4 entry 6) that runs the mode table D_8011A938[f09], steps the animation while f0D is 0 and calls func_8010444C on the +0x4E0 block while Scene_work byte 7 is 0; the actor and func_8010444C are unidentified.
  - st0b 0x801070D0 (96 B): meaning unread: ObjCall (D_801190D0 entry 2) that runs the mode table D_8011ABEC[f09] (init, a drift of x + 2 and y - 1, a row-table init, func_80107298) with the +0x380 block and steps the animation while f0D is 0; the actor is unidentified.
No renames: 87 proposal rows only (12,664 linked bytes of MATCHING single-overlay functions: st17 30 (4,836 B), st19 35
(3,696 B), st1a 8 (1,412 B), st14 4 (720 B), st1d 4 (652 B), st10 1 (552 B), st13 2 (508 B), st1b 2 (188 B), st15 1 (100 B)),
covering every unexamined single above 16 B; the stubs of 16 B or less are left. In `docs/naming.md`
`### m7-stgsingle24 r1`. Ruling 21 (user 2026-11-22) lets a pass rename only in files no other lane has ever claimed. At BASE
d19aff71c2 every one of the 83 C files in `src/ovl/st10`..`st1f` has such a row by namepreflight's matcher. Rows whose
scope names the whole `src/ovl/` directory alone cover them all (lane "3" m7-card-t9l..t9x, t9zd, t9ze, t9zg and t9zz3/4;
match m7-headers1/2; swfix m7-swfix/m7-swfix2). Without those broad rows, 18 files would be free, and their 31 address-named
singles had nearly all been proposed or kept by earlier passes already.
Candidates: the 113 C-defined `func_` functions of st10-st1f that `tools/dupes.py --list` puts in no group (cross-unit,
within-unit, loose or uncertain) and that no `docs/naming*.md` row names, largest first. Left out: st1a `func_80119114`
(328 B; the same asm as st1a `func_80111C40`: a within-unit pair, for lane3) and st1d `func_8010E838` (340 B; no honest name
yet: "attack" or "close" would be a guess, and fA7 == -1 as the animation end is unproved). Y words: only st17 `func_8010F520`
says "descend", which rests on `pos.y += 8` (positive Y is down). st19 `func_80113930` says `slide_z` (Z only), and the
st1a quad rows name a yaw and a Y scale, which carry no direction. Devicelint: only st10 `func_80100C10` has findings (2
inherited D16 cast-wide-store), which would also hold a later rename.
Families found on reading (dupes.py had not grouped them; not proposed here, left for lane6 / lane3): st1a `func_801006F8` and
st1b `func_801007A8` are the `Stg_install_object_tables` body of st16, st18, st1c and st1e (st1d `func_80100288` too); st10
`func_801002EC`, st11 `func_801000B4`, st12 `func_801001D4` and st13 `func_801002E8` are one 104 B body (that table install
without the `D_800B5320` clear), identical apart from the six addresses. Held: st1d `func_8010E0F0` (100 B; probably the
`_alt` twin of `func_801094D4`, unchecked). Near-copies that differ only in constants stay singles (st19 group 09 clips
07/08/09, st17 cues 03/07/09, st1d areas 0/1).
## m7-stgpair7 r1

Ruling 21 (user 2026-11-22, narrow scope) holds: at BASE `65c1cb42cb` `tools/namepreflight.py`'s own matcher finds another
lane's claim row on all 178 stage source files (`src/ovl/st*/*.c`), so the pass changes no code. Twenty-seven families
(74 functions, 5,640 B one copy each, 14,880 B in all) became `(proposed)` rows in `docs/naming.md`, section
"m7-stgpair7 r1". Five clusters:

- The st09/st0e/st13 leaper (18 families): init, frame update, action pick, wall and ground check, hit-test queue, walk,
  turn back, wait, turn to the player, approach, leap, rebound, and the one-hit death. Names from the mode table
  `D_8011E32C` and the bodies.
- The st0b/st0d owner-tied slot emitter (6 families): the variant dispatcher, the shared init, the spiral, spread and
  single steps, and the one-packet draw beside `Stg_draw_slot_pair_spread`.
- st13/st1a: sub-state 0 of the slot-6 sub-table (an arc until f74 clears, then the life check).
- st02/st17/st1e: the texture record set-up (`Stg_texture_spawn_set`, the name its comment proposed).
- st05/st06/st08: the release of a record group.

Left: the stgpair6 rows and the families it left (st06 same-unit pairs; the st0b/st0d `D_8011BB84` class); cut-scene
timeline handlers whose event is not shown (st0b/st0c `func_80118978`, `func_80118B38`, `func_801188B4`); the st05/st06/st08
`func_8012A83C` speed rule and its loop `func_8012A778` (the record kind is not shown); st03/st1b `func_8010E198` (lane6's
open naming diff mentions `func_80106F04`).

## m7-stgpair8 r1

Ruling 21 (user 2026-11-22, narrow scope) still holds at BASE `3c6e5d3787`: every one of the 178 stage source files has another
lane's claim row, so the pass changes no code. Twenty-one families (44 functions, 2,932 B one copy each, 6,076 B in all) became
`(proposed)` rows in `docs/naming.md`, section "m7-stgpair8 r1". Clusters:

- st0b/st0d `D_8011BB84` class: the variant dispatcher and variant 3, the hovering object that bobs on the sine table.
- st0b/st0d: the step of the kind-0x1D oscillating actor (beside `St0b_init_oscillating_actor`).
- st06/st0b: the init and step of a record that follows actor slot 0.
- st03/st04/st06: the route mode (phase runner and the 0x1E-tick pause beside `Stg_follow_waypoint_route`).
- st05/st09: the two-block cycle (init and step); st05/st06 the actor step with shadow and hit queue; st09/st14/st1a the
  near-record queue of `Stg_actor_update`; st05/st08 the window node bound to a fixed tile; st05/st0e the floater's mask 0x02 mode.
- st13/st1a: mode 0 idle-until-hit and mode 5 turn; st03/st13 the flag 0x1FF table entry with the flag 0x238 spawn; st0b/st0c the
  Z-turn pair; st0b/st0e the effect lifetime init; st03/st1b the actor set-up on the floor; st14 the actor phase update.

Left: the st19 copies of the st14 phase update (two copies in one overlay need two names); the same-overlay pairs (st06, st05,
st00, st04, st15, st19, st1b); the `UNKNOWN` pieces `tools/families.py` lists (no source function names them); the stgpair6/7 rows.

## m7-fnname8 r2

Applies main renames that m7-fnname5 r1 proposed (m7-fnname5fix r1 reverted them over claims then open; m7-fnname6/7 kept them as
proposals under ruling 21), now that ruling 23 (live claims only) allows a rename where no live claim of another lane covers its
files. Each is a FUNCTIONAL function (PS1 side `INCLUDE_ASM`), renamed through `tools/rename.py` with its declarations, callers,
functest, `tools/pc/configure_pc.py` and symbol row; historical claim rows and hard logs are left as written. No codegen change.

- `src/main/game_80037534.c`: `func_80037FB4` -> `Camera_build_orbit_matrix`, `func_80037CD8` -> `Stage_idx_break_cell_step`,
  `func_80038648` -> `Camera_scene_reset` (proposal pass m7-fnname5 r1).
- `src/main/game_800485E4.c`: `func_8004EF90` -> `Map_clip_diamond`, `func_8004E490` -> `Map_clip_wall_right_top`,
  `func_8004EA10` -> `Map_clip_wall_right_bottom` (proposal pass m7-fnname5 r1).
- `src/main/game_8005ECE0.c`: `func_80061C50` -> `Start_buster_bar_draw`, `func_80060DB8` -> `Start_reset_player_if_changed`
  (proposal pass m7-fnname5 r1).
- `src/main/game_8001DDE4.c`: `func_8001E550` -> `Camera_build_eye` (proposal pass m7-fnname5 r1).
- `src/main/game_8002D004.c`: `func_8002E7A8` -> `Pool_reset_actor_pools` (proposal pass m7-fnname5 r1).
- `src/main/game_8003BE40.c`: `func_80042094` -> `Actor_aim_turn_step` (proposal pass m7-fnname5 r1, first proposed by m7-namesmain1 r1;
  the comment drops its "Proposed name" sentence).
## m7-stgsingle21fix r1

## m7-stgapply3 r1

Ruling 23 (live claims only): the reviewed m7-stgpair* proposals for stage families of 2 or 3 copies. **No rename stands: every `docs/naming.md` row stays `(proposed)`.**
The pool after the family guard (relocation-masked hash of each full ELF extent against every function above 16 B; 3 families with more members than the proposal names were left out) was 182 families. 123 of them sit in files of lane1's running m7-stgapply1 r1 claim (21:30). Of the other 59: 1 reaches that claim through a caller edit, 3 conflict in branchclash (st03 `text_8010E198.c` with farmhits, st17 `text_80109334.c` with lane4), 4 bring an inherited devicelint or extentlint finding, 15 an inherited formlint finding, and 4 a formlint finding in a caller. The remaining 32 families (82 functions, 12,428 B) were renamed with make check byte-identical per commit, then reverted in this task: the claim rows of lane6's m7-stgapply4 r1 (22:27) and lane4's m7-stgapply2 r1 (22:34), both running, name their files, and both were committed before the first rename (22:53); under the file-level reading of claims then in use, that blocked them. Orchestrator answer 2026-11-23 01:58: a claim row that lists functions by file claims only those functions (section level), with `tools/branchclash.py` as the guard. So a follow-up task may rename any of these 32 families again, every copy in one commit, when no live claim row lists its functions, branchclash is clean against every open lane branch and the range is lint-clean (no need to wait for stgapply2 or stgapply4 to land):
- `Stg_hold_marker_init` (688 B x 3; m7-stgpair6 r1): st0c `func_8010B838`, st10 `func_8010DC1C`, st11 `func_80108A08`
- `Stg_actor_dash_until_blocked` (312 B x 3; m7-stgpair9 r1): st09 `func_8010DFF4`, st14 `func_8010C148`, st1a `func_8010E21C`
- `Stg_ground_obj_mode2_fire_shot` (260 B x 3; m7-stgpair9 r1): st09 `func_8010EC64`, st13 `func_8010F7B8`, st1a `func_8010EE8C`
- `Stg_actor_chase_until_dash_range` (228 B x 3; m7-stgpair10 r1): st09 `func_8010DDF4`, st14 `func_8010BF48`, st1a `func_8010E01C`
- `Stg_actor_dash_windup` (224 B x 3; m7-stgpair10 r1): st09 `func_8010DF14`, st14 `func_8010C068`, st1a `func_8010E13C`
- `Stg_ground_obj_mode2_aim_at_player` (208 B x 3; m7-stgpair10 r1): st09 `func_8010EB94`, st13 `func_8010F6E8`, st1a `func_8010EDBC`
- `Stg_fall_arc_then_check_life` (272 B x 2; m7-stgpair7 r1): st13 `func_80101974`, st1a `func_80117548`
- `Stg_actor_spark_attack_run` (240 B x 2; m7-stgpair10 r1): st13 `func_80101614`, st1a `func_801171E8`
- `Stg_actor_walk_step` (144 B x 3; m7-stgpair10 r1): st09 `func_8010DD00`, st14 `func_8010BE54`, st1a `func_8010DF28`
- `Stg_ground_obj_mode2_pick_turn_anim` (144 B x 3; m7-stgpair10 r1): st09 `func_8010EB04`, st13 `func_8010F658`, st1a `func_8010ED2C`
- `Stg_run_area_scene_handler` (196 B x 2; m7-stgpair10 r1): st05 `func_80106C08`, st1b `func_80100A6C`
- `Stg_actor_hit_hop_land` (116 B x 3; m7-stgpair10 r1): st09 `func_8010E2C8`, st14 `func_8010C41C`, st1a `func_8010E4F0`
- `Stg_actor_queue_hit_test` (152 B x 2; m7-stgpair10 r1): st13 `func_80100FA4`, st1a `func_80116B78`
- `Stg_actor_turn_to_heading` (100 B x 3; m7-stgpair10 r1): st09 `func_8010DD90`, st14 `func_8010BEE4`, st1a `func_8010DFB8`
- `Stg_block_pair_cycle_init` (148 B x 2; m7-stgpair8 r1): st05 `func_80127190`, st09 `func_801170EC`
- `Stg_actor_idle_until_hit` (136 B x 2; m7-stgpair8 r1): st13 `func_80101174`, st1a `func_80116D48`
- `Stg_actor_charge_until_anim_end` (136 B x 2; m7-stgpair10 r1): st13 `func_8010185C`, st1a `func_80117430`
- `Stg_actor_start_charge` (136 B x 2; m7-stgpair10 r1): st13 `func_80101C94`, st1a `func_80117868`
- `Stg_block_pair_cycle_step` (124 B x 2; m7-stgpair8 r1): st05 `func_80127224`, st09 `func_80117180`
- `Stg_flag_1FF_set_with_flag_238_spawn` (120 B x 2; m7-stgpair8 r1): st03 `func_80101838`, st13 `func_801008A8`
- `Stg_child_actor_run` (76 B x 3; m7-stgpair10 r1): st00 `func_801101F8`, st09 `func_801143B4`, st1a `func_80123154`
- `Stg_actor_idle_wait` (76 B x 3; m7-stgpair10 r1): st09 `func_8010DCB4`, st14 `func_8010BE08`, st1a `func_8010DEDC`
- `Stg_actor_chase_lead_in` (108 B x 2; m7-stgpair10 r1): st13 `func_8010127C`, st1a `func_80116E50`
- `Stg_actor_dash_recover_wait` (60 B x 3; m7-stgpair10 r1): st09 `func_8010E12C`, st14 `func_8010C280`, st1a `func_8010E354`
- `Stg_ground_obj_mode2_start` (60 B x 3; m7-stgpair10 r1): st09 `func_8010EAC8`, st13 `func_8010F61C`, st1a `func_8010ECF0`
- `Stg_actor_try_start_chase` (56 B x 3; m7-stgpair10 r1): st09 `func_8010DC7C`, st14 `func_8010BDD0`, st1a `func_8010DEA4`
- `Stg_actor_start_back_off` (48 B x 3; m7-stgpair10 r1): st09 `func_8010E430`, st14 `func_8010C584`, st1a `func_8010E658`
- `Stg_apply_scene_area_locks` (68 B x 2; m7-stgpair10 r1): st13 `func_801004D8`, st14 `func_801003B0`
- `Stg_actor_hop_wall_stop` (36 B x 3; m7-stgpair10 r1): st09 `func_8010E33C`, st14 `func_8010C490`, st1a `func_8010E564`
- `Stg_spark_emitter_release_when_idle` (48 B x 2; m7-stgpair10 r1): st13 `func_80101F30`, st1a `func_8011FC74`
- `Stg_actor_move_forward_fast` (40 B x 2; m7-stgpair10 r1): st15 `func_80101B64`, st1e `func_80101B84`
- `Stg_actor_enter_idle` (24 B x 3; m7-stgpair10 r1): st09 `func_8010E3B8`, st14 `func_8010C50C`, st1a `func_8010E5E0`
## m7-stgapply2 r1

Ruling 23 (user 2026-11-22 21:15, live claims only): reviewed single-copy proposal rows of st10-st1f applied as renames by
lane4. `docs/naming.md` is over its hygiene cap at BASE (2,105,290 B > 2 MiB since master merge 824a018a67), so its proposal
rows could not be edited: this table records each applied name, with the proposal's pass and its `docs/naming.md` line at BASE.

| Symbol | Name | Kind | Proposal (pass, row) |
|---|---|---|---|
| `st10 0x801011B8` | `St10_step_yass_scene_controller` | func | m7-stgsingle26 r1 (docs/naming.md:7264) |
| `st10 0x801010C8` | `Stg_init_yass_scene_controller` | func | m7-stgsingle3 r1 (docs/naming.md:4835) |
| `st10 0x80100ADC` | `St10_flag_1FF_set_with_flag_21B_spawn` | func | m7-stgsingle26 r1 (docs/naming.md:7263) |
| `st13 0x801009C8` | `St13_step_flag_23A_23B_phase_and_spawn_records` | func | m7-stgsingle24 r1 (docs/naming.md:7170) |
| `st13 0x80114F98` | `St13_finish_boss_when_trio_is_defeated` | func | m7-stgsingle3 r1 (docs/naming.md:4819) |
| `st14 0x80105578` | `St14_step_growing_fading_effect` | func | m7-stgsingle3 r1 (docs/naming.md:4795) |
| `st14 0x801053F0` | `St14_init_growing_fading_effect` | func | m7-stgsingle3 r1 (docs/naming.md:4796) |
| `st14 0x8010C9CC` | `Stg_step_lake_group_actor_fall` | func | m7-stgsingle3 r1 (docs/naming.md:4802) |
| `st14 0x80100EF0` | `St14_step_scene_callback_until_input` | func | m7-stgsingle26 r1 (docs/naming.md:7268) |
| `st14 0x801006DC` | `St14_test_player_in_cell_box` | func | m7-stgsingle26 r1 (docs/naming.md:7267) |
| `st15 0x80101524` | `St15_init_object_vertex_schedules_10_13` | func | m7-stgsingle26 r1 (docs/naming.md:7287) |
| `st15 0x801002B8` | `St15_set_stage15_entry_request` | func | m7-stgsingle24 r1 (docs/naming.md:7240) |
| `st16 0x801006A8` | `Stg_step_first_flight_scene_transition` | func | m7-stgsingle3 r1 (docs/naming.md:4772) |
| `st16 0x801005E4` | `St16_start_camera_script_and_spawn_3_records` | func | m7-stgsingle26 r1 (docs/naming.md:7288) |
| `st17 0x80108BD4` | `St17_step_multi_phase_scene_actor` | func | m7-stgsingle3 r1 (docs/naming.md:4734) |
| `st17 0x8010C36C` | `St17_init_stage_actor_and_link` | func | m7-stgsingle3 r1 (docs/naming.md:4735) |
| `st17 0x80104900` | `St17_spawn_air_battle_part_effect_pair` | func | m7-stgsingle26 r1 (docs/naming.md:7294) |
| `st17 0x8010B7A4` | `St17_step_cursor_effect_group` | func | m7-stgsingle3 r1 (docs/naming.md:4749) |
| `st17 0x80109D18` | `St17_group_0B_init_scene_variant_actor` | func | m7-stgsingle24 r1 (docs/naming.md:7181) |
| `st17 0x80100D2C` | `St17_apply_row_hit_to_stage_health` | func | m7-stgsingle15 r1 (docs/naming.md:6673) |
| `st17 0x8010F600` | `St17_transform_18_model_points` | func | m7-stgsingle26 r1 (docs/naming.md:7301) |
| `st17 0x8010F23C` | `St17_init_and_step_model_negative_z` | func | m7-stgsingle26 r1 (docs/naming.md:7299) |
| `st17 0x80114F00` | `St17_show_message_10_then_play_sound_182` | func | m7-stgsingle24 r1 (docs/naming.md:7185) |
| `st17 0x8010C880` | `St17_step_point_actor_state_and_clip` | func | m7-stgsingle26 r1 (docs/naming.md:7296) |
| `st17 0x8010EBC0` | `St17_set_point_brightness` | func | m7-stgsingle26 r1 (docs/naming.md:7297) |
| `st17 0x8010483C` | `St17_apply_hit_damage_and_flash` | func | m7-stgsingle26 r1 (docs/naming.md:7293) |
| `st17 0x8010F35C` | `St17_step_state_and_transform_points` | func | m7-stgsingle26 r1 (docs/naming.md:7300) |
| `st17 0x80100E5C` | `St17_register_row_hit_points` | func | m7-stgsingle15 r1 (docs/naming.md:6674) |
| `st17 0x80104B34` | `St17_queue_textured_quad_at_point` | func | m7-stgsingle26 r1 (docs/naming.md:7295) |
| `st17 0x80101990` | `St17_spawn_flyby_fx_set_18` | func | m7-stgsingle24 r1 (docs/naming.md:7202) |
| `st17 0x80103014` | `St17_init_timed_model_animation` | func | m7-stgsingle26 r1 (docs/naming.md:7291) |
| `st17 0x80111A7C` | `St17_run_kind_07_drift_state` | func | m7-stgsingle24 r1 (docs/naming.md:7251) |
| `st17 0x8010C6A0` | `St17_group_12_dispatch_f03_variant` | func | m7-stgsingle24 r1 (docs/naming.md:7252) |
| `st18 0x801010FC` | `Stg_step_slot5_actor_and_brightness` | func | m7-stgsingle3 r1 (docs/naming.md:4697) |
| `st18 0x80100318` | `Stg_step_rising_type_0E_effect` | func | m7-stgsingle3 r1 (docs/naming.md:4698) |
| `st18 0x801005E8` | `St18_emit_type_0E_child_every_5_ticks` | func | m7-stgsingle22 r1 (docs/naming.md:7060) |
| `st18 0x801019CC` | `St18_init_object_and_set_y_neg_190` | func | m7-stgsingle26 r1 (docs/naming.md:7310) |
| `st18 0x801005D0` | `St18_begin_type_0E_emission` | func | m7-stgsingle22 r1 (docs/naming.md:7059) |
| `st19 0x801103DC` | `St19_start_cd_scene` | func | m7-stgsingle17 r1 (docs/naming.md:6860) |
| `st19 0x80111634` | `St19_step_phase_04_stage_request` | func | m7-stgsingle3 r1 (docs/naming.md:4684) |
| `st19 0x80112BD8` | `St19_setup_actor_cue_table` | func | m7-stgsingle3 r1 (docs/naming.md:4693) |
| `st19 0x80114DAC` | `St19_init_group_actor_script_cursors` | func | m7-stgsingle15 r1 (docs/naming.md:6675) |
| `st19 0x80111A78` | `St19_phase_05_cue_02_spawn_pair_and_end_selector` | func | m7-stgsingle22 r1 (docs/naming.md:7069) |
| `st19 0x80110F44` | `St19_phase_00_cue_0C_set_saved_x_and_restart_actor` | func | m7-stgsingle22 r1 (docs/naming.md:7064) |
| `st19 0x801119DC` | `St19_phase_05_cue_01_spawn_pair_and_restart_actors` | func | m7-stgsingle22 r1 (docs/naming.md:7068) |
| `st19 0x80110D14` | `St19_phase_00_cue_07_restart_actor_and_select_scripts_0A_to_0C` | func | m7-stgsingle22 r1 (docs/naming.md:7062) |
| `st19 0x801113C4` | `St19_step_phase_01_clear_actor_bits_and_request_stage` | func | m7-stgsingle22 r1 (docs/naming.md:7058) |
| `st19 0x80111D50` | `St19_spawn_kind_41_actor` | func | m7-stgsingle26 r1 (docs/naming.md:7325) |
| `st19 0x80113E90` | `St19_group_09_place_and_step_clip_06_negative_x` | func | m7-stgsingle26 r1 (docs/naming.md:7332) |
| `st19 0x80111024` | `St19_phase_00_cue_0E_set_saved_z_and_spawn_actor` | func | m7-stgsingle22 r1 (docs/naming.md:7057) |
| `st19 0x801110B4` | `St19_phase_00_cue_0F_set_saved_xz_and_restart_actor` | func | m7-stgsingle22 r1 (docs/naming.md:7065) |
| `st19 0x8011119C` | `St19_phase_00_cue_11_select_player_scripts` | func | m7-stgsingle22 r1 (docs/naming.md:7067) |
| `st19 0x80113350` | `St19_step_actor_clip_05_script_cues` | func | m7-stgsingle26 r1 (docs/naming.md:7329) |
| `st19 0x801133E0` | `St19_select_actor_script_by_stage_id` | func | m7-stgsingle24 r1 (docs/naming.md:7207) |
| `st19 0x80113F24` | `St19_group_09_step_left_from_x_4B0` | func | m7-stgsingle24 r1 (docs/naming.md:7208) |
| `st19 0x801123F8` | `St19_actor_cue_02_select_scripts` | func | m7-stgsingle24 r1 (docs/naming.md:7212) |
| `st19 0x80110040` | `St19_step_kind_03_emitter_or_particle` | func | m7-stgsingle24 r1 (docs/naming.md:7213) |
| `st19 0x80112544` | `St19_actor_cue_05_select_scripts` | func | m7-stgsingle24 r1 (docs/naming.md:7214) |
| `st19 0x801134E4` | `St19_step_actor_script_11_cues` | func | m7-stgsingle26 r1 (docs/naming.md:7330) |
| `st19 0x80111144` | `St19_phase_00_cue_10_restart_actor_modes_0B_and_0C` | func | m7-stgsingle22 r1 (docs/naming.md:7066) |
| `st19 0x80110DF0` | `St19_phase_00_cue_09_set_saved_x_and_select_script_0E` | func | m7-stgsingle22 r1 (docs/naming.md:7063) |
| `st19 0x80112A88` | `St19_actor_cue_0F_set_linked_actor_states` | func | m7-stgsingle24 r1 (docs/naming.md:7225) |
| `st19 0x80110CCC` | `St19_phase_00_cue_06_select_player_script_0A` | func | m7-stgsingle22 r1 (docs/naming.md:7061) |
| `st19 0x801129C8` | `St19_actor_cue_0B_set_linked_actor_states` | func | m7-stgsingle24 r1 (docs/naming.md:7231) |
| `st19 0x8010FFB0` | `St19_table_model_wait_scene_key_then_step_2` | func | m7-stgsingle26 r1 (docs/naming.md:7322) |
| `st19 0x8010FFF8` | `St19_table_model_release_at_scene_key` | func | m7-stgsingle26 r1 (docs/naming.md:7323) |
| `st19 0x80110C88` | `St19_phase_00_cue_05_set_saved_y_and_restart_actor` | func | m7-stgsingle22 r1 (docs/naming.md:7053) |
| `st19 0x80110DAC` | `St19_phase_00_cue_08_set_saved_x_and_restart_actor` | func | m7-stgsingle22 r1 (docs/naming.md:7054) |
| `st19 0x80110F00` | `St19_phase_00_cue_0B_set_saved_x_and_restart_actor` | func | m7-stgsingle22 r1 (docs/naming.md:7055) |
| `st19 0x80110FE0` | `St19_phase_00_cue_0D_set_saved_x_and_restart_actor` | func | m7-stgsingle22 r1 (docs/naming.md:7056) |
| `st19 0x80112738` | `St19_actor_cue_08_set_linked_actor_state` | func | m7-stgsingle24 r1 (docs/naming.md:7232) |
| `st19 0x8011122C` | `St19_phase_00_cue_12_set_linked_actor_state_0D` | func | m7-stgsingle26 r1 (docs/naming.md:7324) |
| `st19 0x80112ADC` | `St19_actor_cue_10_set_linked_actor_state` | func | m7-stgsingle24 r1 (docs/naming.md:7235) |
| `st19 0x80112A38` | `St19_actor_cue_0D_set_linked_actor_state` | func | m7-stgsingle24 r1 (docs/naming.md:7236) |
| `st19 0x80112A10` | `St19_actor_cue_0C_set_linked_actor_state` | func | m7-stgsingle24 r1 (docs/naming.md:7237) |
| `st19 0x80112A60` | `St19_actor_cue_0E_set_linked_actor_state_09` | func | m7-stgsingle26 r1 (docs/naming.md:7327) |
| `st1a 0x8012751C` | `MainGate_shade_tile_companion` | func | m7-stgsingle2 r1 (docs/naming.md:1370) |
| `st1a 0x80106018` | `MainGate_cue_14_replace_scene_actor` | func | m7-stgsingle2 r1 (docs/naming.md:1379) |
| `st1a 0x801031C8` | `MainGate_arena_cue_0E_release_actors_and_reset_view` | func | m7-stgsingle2 r1 (docs/naming.md:1358) |
| `st1a 0x8012AD08` | `MainGate_step_particle_emitter` | func | m7-stgsingle2 r1 (docs/naming.md:1387) |
| `st1a 0x8012ABE0` | `MainGate_step_fading_particle` | func | m7-stgsingle2 r1 (docs/naming.md:1326) |
| `st1a 0x80114CB8` | `MainGate_step_kind_09_actor` | func | m7-stgsingle26 r1 (docs/naming.md:7336) |
| `st1a 0x80115970` | `MainGate_step_kind_0B_actor` | func | m7-stgsingle26 r1 (docs/naming.md:7337) |
| `st1a 0x80117C8C` | `MainGate_step_kind_13_scene_02_anims_12_13` | func | m7-stgsingle26 r1 (docs/naming.md:7340) |
| `st1a 0x80124E50` | `MainGate_shrink_quad_scale_y_on_cue_06_0E` | func | m7-stgsingle24 r1 (docs/naming.md:7189) |
| `st1a 0x80124F4C` | `MainGate_shrink_quad_scale_y_on_cue_06_0A` | func | m7-stgsingle24 r1 (docs/naming.md:7190) |
| `st1a 0x80125048` | `MainGate_shrink_quad_scale_y_on_cue_05_08` | func | m7-stgsingle24 r1 (docs/naming.md:7191) |
| `st1a 0x8011803C` | `MainGate_step_kind_13_scene_10_anim_15` | func | m7-stgsingle26 r1 (docs/naming.md:7344) |
| `st1a 0x80118138` | `MainGate_step_kind_13_scene_indexed_mode` | func | m7-stgsingle26 r1 (docs/naming.md:7345) |
| `st1a 0x80125144` | `MainGate_step_quad_actor_6_scale_y_cues` | func | m7-stgsingle26 r1 (docs/naming.md:7368) |
| `st1a 0x80125240` | `MainGate_step_quad_actor_7_scale_y_cues` | func | m7-stgsingle26 r1 (docs/naming.md:7369) |
| `st1a 0x8012533C` | `MainGate_step_quad_actor_8_scale_y_cues` | func | m7-stgsingle26 r1 (docs/naming.md:7370) |
| `st1a 0x80117F2C` | `MainGate_step_kind_13_scene_0E_track_cues` | func | m7-stgsingle26 r1 (docs/naming.md:7343) |
| `st1a 0x80113E04` | `MainGate_begin_actor_anim_1A_tracks` | func | m7-stgsingle2 r1 (docs/naming.md:1333) |
| `st1a 0x80124CBC` | `MainGate_turn_quad_angle_y_on_cues_06_0D` | func | m7-stgsingle24 r1 (docs/naming.md:7188) |
| `st1a 0x80124BE4` | `MainGate_step_quad_actor_angle_y_cues` | func | m7-stgsingle26 r1 (docs/naming.md:7367) |
| `st1a 0x80127F3C` | `MainGate_set_effect_variant_matrix` | func | m7-stgsingle2 r1 (docs/naming.md:1325) |
| `st1a 0x8011BD08` | `Stg_foe_take_kind_30_effect` | func | m7-stgsingle26 r1 (docs/naming.md:7350) |
| `st1a 0x80102F20` | `MainGate_arena_cue_09_step_linked_effect` | func | m7-stgsingle2 r1 (docs/naming.md:1312) |
| `st1a 0x801182DC` | `MainGate_step_kind_13_variant_1_scene_cues` | func | m7-stgsingle26 r1 (docs/naming.md:7347) |
| `st1a 0x80117BCC` | `MainGate_step_kind_13_scene_01_anim_11` | func | m7-stgsingle26 r1 (docs/naming.md:7339) |
| `st1a 0x80124D94` | `MainGate_step_timed_red_quad_and_ramp` | func | m7-stgsingle2 r1 (docs/naming.md:1274) |
| `st1a 0x80102FEC` | `MainGate_arena_cue_0A_step_linked_effect` | func | m7-stgsingle2 r1 (docs/naming.md:1313) |
| `st1a 0x80125438` | `MainGate_apply_actor_scale_and_rotation` | func | m7-stgsingle2 r1 (docs/naming.md:1275) |
| `st1a 0x8012814C` | `MainGate_init_effect_matrix` | func | m7-stgsingle2 r1 (docs/naming.md:1273) |
| `st1a 0x801272F8` | `MainGate_wait_finale_cue_21_countdown` | func | m7-stgsingle2 r1 (docs/naming.md:1277) |
| `st1a 0x8012642C` | `MainGate_apply_effect_yaw` | func | m7-stgsingle2 r1 (docs/naming.md:1276) |
| `st1a 0x80129A60` | `MainGate_init_camera_offset_sprite` | func | m7-stgsingle26 r1 (docs/naming.md:7382) |
| `st1a 0x8012806C` | `MainGate_spawn_kind_37_variant_1_partner` | func | m7-stgsingle26 r1 (docs/naming.md:7379) |
| `st1a 0x801280DC` | `MainGate_spawn_kind_37_variant_3_partner` | func | m7-stgsingle26 r1 (docs/naming.md:7380) |
| `st1a 0x80118270` | `St1a_init_actor_owner_states` | func | m7-swfixst1a r1 (docs/naming.md:4485) |
| `st1a 0x80103B34` | `MainGate_set_stage1A_entry_request_at` | func | m7-stgsingle26 r1 (docs/naming.md:7333) |
| `st1a 0x80129D64` | `MainGate_init_owner_orbit_sprite` | func | m7-stgsingle26 r1 (docs/naming.md:7383) |
| `st1a 0x801183A4` | `MainGate_step_kind_13_variant_1` | func | m7-stgsingle26 r1 (docs/naming.md:7348) |
| `st1a 0x80126830` | `MainGate_init_kind_36_variant_5` | func | m7-stgsingle26 r1 (docs/naming.md:7372) |
| `st1a 0x8011C5C4` | `MainGate_step_kind_16_actor` | func | m7-stgsingle26 r1 (docs/naming.md:7351) |
| `st1a 0x801255CC` | `MainGate_spawn_kind_1C_effect` | func | m7-stgsingle26 r1 (docs/naming.md:7371) |
| `st1a 0x8012673C` | `MainGate_init_kind_36_variant_3_and_companion` | func | m7-stgsingle24 r1 (docs/naming.md:7247) |
| `st1a 0x8012838C` | `MainGate_run_kind_3B_vertical_phase` | func | m7-stgsingle26 r1 (docs/naming.md:7381) |
| `st1a 0x80118234` | `MainGate_step_kind_13_variant_0` | func | m7-stgsingle26 r1 (docs/naming.md:7346) |
| `st1a 0x80118404` | `MainGate_step_kind_13_actor` | func | m7-stgsingle26 r1 (docs/naming.md:7349) |
| `st1a 0x80127850` | `MainGate_init_kind_37_variant_0` | func | m7-stgsingle26 r1 (docs/naming.md:7374) |
| `st1a 0x8012788C` | `MainGate_init_kind_37_variant_1` | func | m7-stgsingle26 r1 (docs/naming.md:7375) |
| `st1a 0x80127EE8` | `MainGate_step_kind_37_variant_2_advance_angle` | func | m7-stgsingle26 r1 (docs/naming.md:7377) |
| `st1a 0x80127F00` | `MainGate_step_kind_37_variant_3_copy_link_angle` | func | m7-stgsingle26 r1 (docs/naming.md:7378) |
| `st1b 0x80106810` | `Flutter_step_facing_dialogue` | func | m7-stgsingle2 r1 (docs/naming.md:1453) |
| `st1b 0x801022D4` | `Flutter_step_ending_departure` | func | m7-stgsingle2 r1 (docs/naming.md:1452) |
| `st1b 0x80106498` | `St1b_start_animation_1B` | func | m7-stgsingle24 r1 (docs/naming.md:7243) |
| `st1b 0x80106400` | `Stg_start_animation_1D` | func | m7-stgsingle26 r1 (docs/naming.md:7385) |
| `st1d 0x80112D3C` | `Subcity_step_key_count` | func | m7-stgsingle2 r1 (docs/naming.md:1469) |
| `st1d 0x8010E5AC` | `Stg_actor_approach_chase_alt` | func | m7-stgsingle26 r1 (docs/naming.md:7403) |
| `st1d 0x8010E838` | `Stg_actor_update_fade_alt` | func | m7-stgsingle26 r1 (docs/naming.md:7406) |
| `st1d 0x8010CF78` | `Stg_object_with_children_step` | func | m7-stgsingle26 r1 (docs/naming.md:7398) |
| `st1d 0x8010E710` | `St1d_actor_move_on_or_turn_at_wall` | func | m7-stgsingle26 r1 (docs/naming.md:7404) |
| `st1d 0x8010253C` | `Stg_link_wait_step` | func | m7-solsw126 r1 (docs/naming.md:5464) |
| `st1d 0x8010E4E4` | `St1d_actor_turn_to_player_then_run` | func | m7-stgsingle26 r1 (docs/naming.md:7402) |
| `st1d 0x8010AD08` | `Stg_linked_part_run` | func | m7-stgsingle26 r1 (docs/naming.md:7394) |
| `st1d 0x8010DD58` | `St1d_wait_actor_f80_or_area_2` | func | m7-stgsingle24 r1 (docs/naming.md:7195) |
| `st1d 0x801027AC` | `St1d_path_start_anim_by_link_byte` | func | m7-stgsingle26 r1 (docs/naming.md:7388) |
| `st1d 0x80102E10` | `St1d_path_step_arc` | func | m7-stgsingle24 r1 (docs/naming.md:7196) |
| `st1d 0x801004C4` | `Subcity_area_0_enable_slot_0_until_flag_616` | func | m7-stgsingle24 r1 (docs/naming.md:7217) |
| `st1d 0x80100554` | `Subcity_area_1_enable_slot_0_until_flag_617` | func | m7-stgsingle24 r1 (docs/naming.md:7218) |
| `st1d 0x801005E4` | `Subcity_area_2_enable_slot_0_until_flag_618` | func | m7-stgsingle26 r1 (docs/naming.md:7386) |
| `st1d 0x801029F4` | `St1d_path_step_90_frames_then_anim_4` | func | m7-stgsingle26 r1 (docs/naming.md:7389) |
| `st1d 0x80102A84` | `St1d_path_wait_fa7_then_reset` | func | m7-stgsingle26 r1 (docs/naming.md:7390) |
| `st1d 0x8010CD64` | `Stg_object_with_children_run` | func | m7-stgsingle26 r1 (docs/naming.md:7397) |
| `st1d 0x8010F110` | `St1d_actor_hop_end_then_patrol` | func | m7-stgsingle26 r1 (docs/naming.md:7408) |
| `st1d 0x80102EC0` | `Stg_path_load_row_position` | func | m7-stgsingle26 r1 (docs/naming.md:7393) |
| `st1d 0x8010B6F8` | `Subcity_start_actor_clip_5_unless_f0E_bit_2` | func | m7-stgsingle26 r1 (docs/naming.md:7395) |
| `st1d 0x80102B08` | `St1d_path_wait_fa7_then_anim_2` | func | m7-stgsingle26 r1 (docs/naming.md:7391) |
| `st1d 0x8010F02C` | `St1d_actor_hop_launch_on_fa6` | func | m7-stgsingle26 r1 (docs/naming.md:7407) |
| `st1d 0x8010E804` | `St1d_actor_count_f385_then_patrol` | func | m7-stgsingle26 r1 (docs/naming.md:7405) |
| `st1d 0x8010B75C` | `Subcity_wait_actor_fa7_then_mode_0` | func | m7-stgsingle26 r1 (docs/naming.md:7396) |
| `st1a 0x80117E8C` | `MainGate_step_kind_13_scene_05_track_cues` | func | m7-stgsingle26 r1 (docs/naming.md:7342) |
| `st1a 0x80129AE0` | `MainGate_follow_owner_camera_offset_sprite` | func | m7-stgsingle24 r1 (docs/naming.md:7192) |
| `st1a 0x80129DCC` | `MainGate_step_owner_orbit_sprite` | func | m7-stgsingle26 r1 (docs/naming.md:7384) |
| `st1a 0x801273A0` | `MainGate_set_companion_scale_and_yaw` | func | m7-stgsingle2 r1 (docs/naming.md:1278) |

Skipped (each stays a `docs/naming.md` proposal): 123 rows in 8 files under decomp m7-ovlretry2 r1 (CHANGES review, not in
master at BASE); 52 multi-copy rows (lane3/lane6), 16 rows of 8 addresses with two proposals, 8 family members by full-extent hash,
st19 `func_80114BDC` (stgsingle19 review: family deferral); range lint findings at BASE: 37 with devicelint D16 or formlint in
the function itself, plus st17 `func_80104D78` `St17_run_part_velocity_script_1`, st17 `func_80104BBC` `St17_run_part_velocity_script_0` (formlint in their caller `func_80104498`) and st19 `func_80113548` `St19_step_actor_clip_07_script_cues` (FAKEMATCH, formlint);
st19 `func_80113930` `St19_step_actor_clip_01_slide_z` (an existing fakematch finding); branchclash: st1a `func_80100DFC` `MainGate_setup_area_1_intro` (wraps.c with farmhits),
st1d `func_8010D424` `Stg_actor_variant_step_alt` (wraps.c with lane3), st1a `func_8012748C` `MainGate_spawn_companion_kind_36` (st1a text_80124060.c with lane6).

## m7-stgapply2fix r1

Fix round of m7-stgapply2 r1 (review P2 #1, #2, #4), from BASE `4284f609b5` (its Step 0 master merge). Sixteen stgapply2
renames went back to `docs/naming.md` proposals because their rows (or a deferral row naming them) leave them to the family
lanes: st14 `func_80100784`, `func_8010098C`, `func_80100A54`; st15 `func_80100264`, `func_80100534`, `func_801007B8`; st17
`func_80106058`, `func_80106120`, `func_801062CC`, `func_801063D8`, `func_80109F28`, `func_80109FD4`, `func_8010BF20`
(the m7-stgsingle19fix r1 deferral rows); st17 `func_80100828` (listed in the st19 `0x80114BDC` deferral), st19
`func_8011251C` (listed in the st15 `0x80100534` deferral), st1d `func_8010E0F0` (its row waits for lane6's
`func_801094D4` family name). Their stgapply2 rows above are removed. Two st1a renames were reverted, claimed in their
defining files and reapplied (rows below). The 159 renames that stay are marked applied in `docs/naming.md`.

| Symbol | Name | Kind | Proposal (pass, row) |
|---|---|---|---|
| `st1a 0x80117950` | `MainGate_step_kind_13_script_pair` | func | m7-stgsingle26 r1 (docs/naming.md:8094 at BASE `4284f609b5`); defined in `src/ovl/st1a/text_80113460.c` |
| `st1a 0x8011E9E8` | `St1a_pos_in_octagon_inner` | func | m7-stgsingle24 r1 (docs/naming.md:7419 at BASE `4284f609b5`); defined in `src/ovl/st1a/text_8011C870.c` |
## m7-stgapply1 r1: five per-task sections moved here from docs/naming.md (2026-11-22)

docs/naming.md had reached 2,104,178 bytes at this task's BASE, past the 2 MiB limit of `tools/check_hygiene.py`, so no commit could change a row there. These five per-task prose sections (no table rows) belong here by the split rule (docs/naming.md holds the rules and the `## Names` table); they are moved verbatim, with their headings one level down.

#### Leave and Enhance Weapon (m7-card-t9zd r1, 2026-10-15; naming pass in r2)

See [historical naming note 1](naming-log.md#historical-naming-note-1) in the naming log.

See [historical naming note 2](naming-log.md#historical-naming-note-2) in the naming log.

`main:Moji_cmd_A7_screen_fx` (was `func_80055B14`; MATCHING, m7-card-t9zd; 156 B, `game_800485E4.c`) **renamed** with `tools/rename.py` (m7-card-t9zd r2): opcode 0xA7 of the message command table `D_8008A91C` ((0x8008ABB8 − 0x8008A91C) / 4 = 0xA7, between `Moji_cmd_A6_stage_jump` and `func_80055BB0`), the scheme `Moji_cmd_XX_what`: the screen effect command; a nonzero halfword at +1 stops the screen effect slot named at +3 (`func_80063F28`, a negative slot stops all four), else it starts the effect with the slot (unsigned) and the word at +5 (`Screen_fx_start`); the parse position steps by 9.

`main:Moji_sub_01_frame_anim` (was `func_8005B454`; MATCHING, m7-card-t9zd; 388 B, `game_800485E4.c`) **renamed** with `tools/rename.py` (m7-card-t9zd r2): the draw handler `D_8008AAC0[1]` (0x8008AAC4), the handlers of this table are indexed from 1 by the sub-opcode byte that `Moji_cmd_93_sub` and `Moji_cmd_84_wait_stop` pass (`slot->endIdx`), hence `Moji_sub_NN_what`, NN the sub-opcode in hex; behaviour: the open/close animation of a window frame: phase `b7D` 0 sets the whole-screen frame and flags, phase 1 grows the three bytes at +0xB0 by 8 up to 0x80, phase 2 shrinks them. Parameter `m`.

See [historical naming note 3](naming-log.md#historical-naming-note-3) in the naming log.

`main:func_8005B5D8` (FUNCTIONAL with test, m7-card-t9zd; 644 B, `game_800485E4.c`) keeps its name (**proposed** `Moji_sub_0A_frame_flash`: sub-opcode 10 of the same table, as `Moji_sub_01_frame_anim` is 1; the C keeps `func_` until it matches): the draw handler `D_8008AAC0[10]` (0x8008AAE8), the flash of a window frame: one semi-transparent flat quad from the colour bytes +0xB0..+0xB2 and the corners `quad[0..7]` between two DR_MODEs. Parameter `r`, locals `prim_ptr`, `q`, `p`, `mode`, `db`. The `MojiDB` type is the display buffer's ordering-table window as the message windows use it.

#### The T9zw conversions (m7-card-t9zw r1, 2026-10-22)

Four functions have a header comment and role names; one is renamed (r2), the others stay `func_` (no honest name yet). `st03:func_80102224(ctl)` (the title controller's intro scene handler: a `TitleScn` view, new in `include/ovl/titlectl.h`, with the player `pl`, the record `r`, `turn`); `st03:func_8010D7C4(obj)` (a three-state actor handler: `pl`, `turn`); `st03:func_80108EC0(obj)` (an idle-choice step: tables `pick` / `calm` / `wait`, the table byte `action`, the box test `dx` / `dz` / `w` / `h`); `main:func_80039D38` -> **`Camera_translate(disp)`** (r2, `tools/rename.py func`, six consumers; evidence: the body adds the same three-halfword displacement to the camera position `D_800A39C0` and to the target `D_800A39E0`, i.e. moves the whole camera rigidly; its one caller `game_800155A4.c:274` passes a scene vector; no Capcom name is attested, so Capcom style `Subsys_verb_noun`) (adds the three-halfword displacement `disp` to the camera's two triples). **One new type**: `CamPos` in `src/main/game_80037534.c` (the camera block at `D_800A39C0`: position `x`/`y`/`z`, the target triple `tx`/`ty`/`tz` 0x20 further; `D_800A39E0`, `D_800A39C4` .. `D_800A39E8` are its fields now). **Proposal, not applied**: `func_80108EC0` -> an `Actor_idle_choose` name when the owner of the tables (the kind 0x2A actor of stage 3) is known. (r2 review: the earlier `Camera_shift` proposal needed no second camera function; applied as `Camera_translate`.)

#### The T9zx conversions (m7-card-t9zx r1, 2026-10-22)

`st03:func_80100BF8` (FUNCTIONAL, with a functest) has a header comment and role names: the parameter `ctl` (the `TitleCtl`, whose state byte `ctl->state` the switch reads), `spawned` (the object `func_8001EAE8` returns for the table at `D_80116754`) and `val` (the saved first actor slot in state 4, otherwise the argument of `func_8001DA8C`; one local because the FUNCTIONAL form shares it). The function keeps its `func_` name: its states are chosen by flag queries whose meaning is not read (0 picks the next screen from the flags 6, 0x17, 1+2, 0x1A, 0xC, 0xE, 0xD, 4; 2 and 3 wait for 6, 0x604 or 0x1A; 4 and 5 save and free slot 0 of `D_800C4C6C`), so no honest name yet. Source of the structure: the asm and the functest rows (`docs/pc-card-t9.md`, "T9zx").

The five MATCHING functions of the task have a header comment each and keep their `func_` names: `func_80111F98` and `func_8010FE24` (a stage object's spawn setup: the copies of position, vector and angles, the matrix from the angles at a scale of 0x200, the first handler through a table; parameter `ObjHdr *arg0` because the table `D_801144E8` is called with it), `func_80112098` and `func_8010FF4C` (the same setup; `func_8010FF4C` picks the step and phase bytes from the kind byte f03), `func_80112240` (the three-state handler of an object that binds the player, the twin of `func_80111EBC`). No name is honest yet: what the objects are is not read from the routes. Parameter and local names (r2 review, `[sym]`): the stage object in all five is `obj` (`func_80111F98`, `func_80112098`, `func_8010FE24`, `func_8010FF4C`, `func_80112240`; `func_80111F98`'s byte view of it stays `r`), and `func_80112240`'s `temp_a0` is `state` (the object's state byte); types and order unchanged.

#### m7-lane4d r1 (2026-10-23): names kept
Thirty-seven main functions converted to MATCHING by m7-lane4d r1 got their comments and readable locals and parameters in the conversion commits (or in a `[sym]` commit after them); **none is renamed**. The stage-effect record steps (`StgFx_spray_move`, `Effect_scale_draw_step`, `func_80030CB8`, `func_80030CF0`) and the model-block draws (`Model_draw_sections_mode0`, `Model_draw_sections_mode1`, `Model_draw_sections_mode2`, `Model_draw_sections_mode3`, `func_80026A78`) work on records and blocks whose kind is not identified, and the HUD bar and menu helpers (`Hud_draw_stage_health_bar`, `Moji_cmd_E6_build_stock_choices`) and the Moji helpers have no certain Capcom names in the sources read; any `Subsys_verb_noun` would be a guess. Globals and fields keep their names.
Thirty-seven main functions converted to MATCHING by m7-lane4d r1 got their comments and readable locals and parameters in the conversion commits (or in a `[sym]` commit after them); **none is renamed**. The stage-effect record steps (`func_80045750`, `Effect_scale_draw_step`, `func_80030CB8`, `func_80030CF0`) and the model-block draws (`Model_draw_sections_mode0`, `Model_draw_sections_mode1`, `Model_draw_sections_mode2`, `Model_draw_sections_mode3`, `func_80026A78`) work on records and blocks whose kind is not identified, and the HUD bar and menu helpers (`Hud_draw_stage_health_bar`, `Moji_cmd_E6_build_stock_choices`) and the Moji helpers have no certain Capcom names in the sources read; any `Subsys_verb_noun` would be a guess. Globals and fields keep their names.
Thirty-seven main functions converted to MATCHING by m7-lane4d r1 got their comments and readable locals and parameters in the conversion commits (or in a `[sym]` commit after them); **none is renamed**. The stage-effect record steps (`StgFx_spray_move`, `Effect_scale_draw_step`, `func_80030CB8`, `func_80030CF0`) and the model-block draws (`Model_draw_sections_mode0`, `Model_draw_sections_mode1`, `Model_draw_sections_mode2`, `Model_draw_sections_mode3`, `func_80026A78`) work on records and blocks whose kind is not identified, and the HUD bar and menu helpers (`Hud_draw_stage_health_bar`, `Moji_cmd_E6_build_stock_choices`) and the Moji helpers have no certain Capcom names in the sources read; any `Subsys_verb_noun` would be a guess. Globals and fields keep their names.
#### m7-lane4g r1 (2026-10-24): names kept
Two main functions converted to MATCHING (`Moji_draw_CD_write_number_glyphs`, `Thread_load_slot_program`; `func_8003B4BC` and `func_80012988` went back to `INCLUDE_ASM` after the review) got their comments and readable locals in the conversion commits; **none is renamed**. `func_8003B4BC` is the saturating raise of a 2-bit choice (the sibling of `func_8003B540`, whose group table is not identified); `Moji_draw_CD_write_number_glyphs` is a message-window draw command for the number templates (its callee `func_8005BFC0` and the record `D_800C1B94` are not named); `func_80012988` moves a memory-viewer cursor (the viewer itself is not read); `Thread_load_slot_program` is the development loader for a slot, the twin of `Thread_reload_current_program`. No Capcom name is attested for any, and `Subsys_verb_noun` would be a guess. Globals and fields keep their names.
Two main functions converted to MATCHING (`Moji_draw_CD_write_number_glyphs`, `func_80012FEC`; `func_8003B4BC` and `func_80012988` went back to `INCLUDE_ASM` after the review) got their comments and readable locals in the conversion commits; **none is renamed**. `func_8003B4BC` is the saturating raise of a 2-bit choice (the sibling of `func_8003B540`, whose group table is not identified); `Moji_draw_CD_write_number_glyphs` is a message-window draw command for the number templates (its callee `func_8005BFC0` and the record `D_800C1B94` are not named); `func_80012988` moves a memory-viewer cursor (the viewer itself is not read); `func_80012FEC` is the development loader for a slot, the twin of `func_800130D0`. No Capcom name is attested for any, and `Subsys_verb_noun` would be a guess. Globals and fields keep their names.

## m7-stgapply1 r1

Reviewed single-copy `(proposed)` rows of st00-st0f (not st05) applied as renames under ruling 23 (live claims only), largest first: **103 renames, 34,740 B** (st00 12 / 5,052 B, st01 1 / 516 B, st02 1 / 252 B, st03 6 / 1,924 B, st04 1 / 104 B, st06 10 / 2,996 B, st07 4 / 1,528 B, st08 8 / 2,772 B, st09 10 / 3,172 B, st0a 20 / 6,220 B, st0b 16 / 6,404 B, st0d 5 / 1,444 B, st0e 8 / 1,968 B, st0f 1 / 388 B). Each row now reads "Applied by m7-stgapply1 r1 (ruling 23; the <pass> proposal)". Skipped (rows stay proposals): cross-overlay family members (`tools/dupes.py --list` plus the full-extent `dupes.mask_function` hash), two rows deferred over m7-stgapply3 r1 / m7-stgapply4 r1 claims (st0e 0x801077E8, st09 0x80117300: a misreading, corrected in m7-stgapply1fix r1 below), conflicting proposals, the orchestrator's five st00 holds, faulted rows, and every row whose function, or whose rename's reach, holds a devicelint, extentlint or formlint finding at BASE. Rows behind m7-segroute49 r1, m7-headers3 r1 and m7-ovlretry2 r1 claims were taken in a second claim row once the 21:35 clarification made those claims historical; st09 0x80105D40 (`Stg_step_actor_rise`, pos.y grows: down) and 0x80105F58 (`Stg_step_actor_lower`, pos.y shrinks: up) stay proposals, their names reversed under the negative-Y-up rule. Two renames went back to proposals in the task: st06 0x80118708 (an unprototyped declaration in `include/ovl/st06_decls.h`) and st0b 0x80106C90 (its caller func_8010552C has a formlint PLAIN MATCHES). The overlay `include/ovl/*_decls.h` headers are on `tools/rename.py`'s review list, not its rewrite: check them by hand after a batch. Five per-task sections moved here first, to bring `docs/naming.md` back under the 2 MiB hygiene limit.

## m7-stgapply1fix r1

Review fixes of m7-stgapply1 r1. **Four renames went back to proposals** (the review's P2 and the same pattern found by a sweep of the
other 102: an earlier log entry kept the address name for a reason that still holds); the rows read `(proposed)` again with that source:
- st0e `0x80104F10` (`St0e_update_animation`, 400 B): m7-stageasm27 r2 kept `func_80104F10`, the object it steps is not known; the
  body also ends the object past its lifetime word and runs the +0x348 chase step, which the name leaves out. Twin: st05 `func_8010C37C`.
- st0e `0x80105228` (`St0e_start_child_move_substate_3`, 196 B): m7-stageasm39 kept it, object identity unknown.
- st00 `0x801010C4` (`St00_step_cd_scene_3_then_request_stage00_entry1`, 672 B) and st01 `0x8010049C`
  (`St01_step_cd_scene_1E_then_reopen_title`, 516 B): m7-stagesingle1-r3 kept the title controllers by address, the screen is not identified.
- Kept: st0a `0x8010E8A0` (`St0a_woods_boss_update_turn_from_player`). m7-stagesingle2 r1 kept `func_` because the object could not be
  told; m7-stgsingle23 r1 later found its only caller, `Stg_woods_boss_step` (four calls), which identifies it.
- m7-stgapply1 r1 now stands at **99 renames, 32,956 B** (st00 11 / 4,380 B, st01 0, st0e 6 / 1,372 B; the other stages unchanged).
- **Claim-based deferrals corrected.** st0e 0x801077E8 (`St0e_step_object_save_prev_state`, `text_8010148C.c`) and st09 0x80117300
  (`St09_wait_player_on_trigger_tile`, `text_80116C14.c`) were deferred as if lane6's m7-stgapply4 r1 and lane3's m7-stgapply3 r1 claimed
  those files. Their rows list addresses: m7-stgapply4 r1 claims st0e `text_8010148C.c` 80103CA8, 80106E54, 80106E78, 80106E9C, 80107450;
  m7-stgapply3 r1 claims st09 `text_80116C14.c` 801170EC, 80117180. A row that lists addresses claims those functions (orchestrator
  2026-11-23 00:55), so neither row was claimed; both go to m7-stgapply7 for its other eligibility checks.
Left: the next families by size in `tools/families.py --min-copies 2` (112 of the 136 still unproposed after this pass);
the same-overlay pairs; the `UNKNOWN` pieces; the stgpair6/7/8 rows.

## m7-fnname8fix r1

Fix round of m7-fnname8 r2 (review `m7-fnname8-r2`, ruling 23 as clarified 2026-11-22 21:35: a claim row that lists function
addresses claims those functions, not the whole file).

- The two `func_8004F150` comment hunks that the `Map_clip_diamond` rename had changed (`src/main/game_800485E4.c`, the octagon's
  behaviour comment, and `src/pc/functest/func_8004F150.c`) are back to their earlier text: decomp's m7-mainretry7 r1 claim covers
  `8004F150` and its fix round m7-mainretry7fix r1 is running. `Map_clip_diamond` stays (`make check` green without them).
- `func_80031AA4` -> `Pool_flush_pending_frees` (`src/main/game_80031618.c`): every rename hunk was mapped to its enclosing
  function; none lies in a function that a live claim row lists (farmhits m7-stgapply1 r1, lane4 m7-stgapply2 r1, lane3
  m7-stgapply3 r1, lane6 m7-stgapply4 r1, decomp m7-mainretry7 r1 / m7-mainretry7fix r1). The overlay hunks are the behaviour
  comments of the release helpers that follow a claimed function, and extern declarations. Branchclash OK on every open branch,
  devicelint 0, formlint clean, extentlint 0.
- Still proposals: `Stage_spawn_entry_list` (`func_8002EA50`: branchclash conflicts with lane6 m7-stgapply4 r1, which renames
  the `Stg_entry_setup` neighbour family on the same and adjacent lines in st0c/st0d/st0f/st19/st1b `text.c` and
  `src/pc/functest/st11_Stg_entry_setup.c`), `Memory_copy_blocks32` (`func_800176DC`: its caller lines in `Scene_draw_step`,
  `0x800238B4`, are in decomp's live m7-mainretry7 r1 row; and with the rename applied formlint finds a PLAIN MATCHES form in
  its MATCHING caller `func_80102944`, `src/ovl/st05/text.c:1336`, mask `& 0xFFFF` removable: an inherited form finding; the call is at
  line 1333), `Sound_stop_used_slots` (`func_8001B33C`: caller bodies in claimed st00 `func_801010C4`,
  `func_8010194C`, `func_80102058`, st01 `func_8010049C` (stgapply1) and st16 `func_801006A8` (stgapply2)).
