# Names: st1d

Part of `docs/naming.md` (split by tools/namingsplit.py, m7-namesplit1): the name rows of st1d, each under the heading and table header it had there; the prose of a section is in `docs/naming/notes.md`. A new row goes under its task's heading (add the heading and the table header when the section is new). A link `naming-log.md#x` in a row names a section now in `docs/naming-log/<unit>.md`.

## Names

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1d 0x8010FEBC` | `St1d_dispatch_enemy_shot` (was `func_8010FEBC`) | func | Applied by m7-stgfam5plus6 r1; [source proposal and behaviour](../naming-log/st1a.md#m7-stgfam5plus6-r1-dispatch). Table `D_80114F08` (80114F08): `Stg_enemy_shot_init`, `Stg_enemy_shot_fly_aimed`, `Stg_enemy_shot_fly_kind1`, `Stg_enemy_shot_fly_kind2`, `Stg_enemy_shot_release`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st1d 0x80110870` | `St1d_dispatch_watch` (was `func_80110870`) | func | Applied by m7-stgfam5plus6 r1; [source proposal and behaviour](../naming-log/st1a.md#m7-stgfam5plus6-r1-dispatch). Table `D_80114F24` (80114F24): `Stg_watch_init`, `Stg_watch_update`, `Stg_watch_spawn_list`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st1d 0x80112258` | `St1d_dispatch_sprite_fx` (was `func_80112258`) | func | Applied by m7-stgfam5plus6 r1; [source proposal and behaviour](../naming-log/st1a.md#m7-stgfam5plus6-r1-dispatch). Table `D_801152A0` (801152A0): `Stg_sprite_fx_init`, `Stg_sprite_fx_fade_grow`, `Stg_sprite_fx_brighten`, `Stg_sprite_fx_fade_shrink`, `Stg_sprite_fx_fade_spread`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st1d 0x80112B18` | `St1d_dispatch_subtype` (was `func_80112B18`) | func | Applied by m7-stgfam5plus6 r1; [source proposal and behaviour](../naming-log/st1a.md#m7-stgfam5plus6-r1-dispatch). Table `D_80115584` (80115584): `Stg_dispatch_subtype`, `St1d_defer_record_24_free_2B90`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st1d 0x80111D78` | `Stg_spawn_pass_nodes` (was `func_80111D78`) | func (FUNCTIONAL) | m7-fnname1 r1: behaviour: the spawn pass of the stage-object step `func_8011174C` (script number 1), a variant of `Stg_spawn_pass`'s tile walk: when `D_80115220` has an entry for the stage and entry point it walks the scratchpad window's tiles and publishes each tile's node key in `D_8011A758` while spawning its groups. |
| `st1d 0x8010B5D4` | `Subcity_select_actor_clip_from_flags` | func | Behaviour (m7-stgsingle5 r1). Linked at `D_80114D5C[0]`; compares the clip against fAD before calling `func_80032304`. |
| `st1d 0x8011174C` | `Subcity_step_spawn_nodes_or_facing_tint` | func | Behaviour (m7-stgsingle5 r1). Linked `D_80114394[53]`, `Stg_spawn_pass_nodes` and `D_80115000[f08]`. The u16 cast in the zero-turn yaw test differs by one line if dropped. |
| `st1d 0x80111300` | `Subcity_step_spawn_rows_or_facing_tint` | func | Behaviour (m7-stgsingle5 r1). Linked `D_80114394[52]`; `Stg_spawn_pass` handles the separate row table, and the alternate path writes the object's tint. |
| `st1d 0x8010F7F0` | `Subcity_step_actor_turn` | func | Behaviour (m7-stgsingle2 r1). `st1d:D_80114ED0[4]`; `func_8010F738` chooses the target, and this step advances the 12-bit angle. |
| `st1d 0x8010F6D0` | `Subcity_start_actor_anim_02` | func | Behaviour (m7-stgsingle2 r1). `st1d:D_80114ED0[2]`; animation call and state write in `enemy_shots.c`; state 3 moves using the halfword at 0x44. |
| `st1d:func_8011174C` (proposed) | `Subcity_update_key_door` | func | Behaviour (m7-stgsingle2 r1). `D_80114394[53]` (entry 0x80114468). Swfix d8dd48306 and c366ce6c7 change this section; leave the address name until integration. |
| `st1d:func_80111300` (proposed) | `Subcity_update_tile_pair` | func | Behaviour (m7-stgsingle2 r1). `D_80114394[52]` (entry 0x80114464). swfix d8dd48306 and c366ce6c7 change this section. |
| `st1d:func_80112D3C` (applied in m7-stgapply2 r1) | `Subcity_step_key_count` | func | Behaviour (m7-stgsingle2 r1). D_8011558C[1] increments pending chapter when all keys are present. Live entries 3–5 index beyond the three-word D_801155A0 into D_801155AC. |
| `st1d 0x80112BB0` | `Subcity_step_street_messages` | func | Behaviour (m7-stgsingle2 r1). `st1d:D_8011558C[0]`; `D_80115598` and `D_801155A0` give the three street thresholds and flags. The street-clear flags are traced in `docs/playthrough/4-maingate-ending.md`. |
| `st1d 0x80112ED0` | `Subcity_step_street_sequence_fade` | func | Behaviour (m7-stgsingle2 r1). `st1d:D_8011558C[2]`; flags 0x616–0x618 in `D_801155B8`; main's `Sound_mixer_step` applies fade mask 0x10 to SEQ/SEP slot volume. |
| `st1d 0x801118E0` | `Subcity_step_key_door` | func | Behaviour (m7-stgsingle2 r1). `st1d:D_80115000[1]`; outer and inner door roles traced in `docs/playthrough/4-maingate-ending.md`, “The east door”. |
| `st1d 0x80111830` | `Subcity_init_key_door` | func | Behaviour (m7-stgsingle2 r1). `st1d:D_80115000[0]`; same door table and street flags as `Subcity_step_key_door`; `docs/playthrough/4-maingate-ending.md`, “The east door”. |
| `st1d 0x80111BA8` | `Subcity_wait_key_door_transfer` | func | Behaviour (m7-stgsingle2 r1). `st1d:D_80115000[4]`; flag 0x5F read here and set by `Subcity_step_key_door`; `docs/playthrough/4-maingate-ending.md`, “The east door”. |
| `st1d 0x80111BEC` | `Subcity_restore_key_door_node` | func | Behaviour (m7-stgsingle2 r1). `st1d:D_80115000[5]`; indexed tile node store, as in `Stg_tile_restore_tick` at slot 3. |
| `st1d 0x8010AF10` | `Stg_step_linked_part_damage` | func | Behaviour. `D_80114D50` row 1; copies hit damage to the linked owner, updates the joint-attached pose and impact effects, and selects the detached mode below zero HP. |
| `st1d 0x8010101C` | `Stg_path_step_by_position` | func | Behaviour. `D_80114AA8` row 0, dispatched by `func_80100E58`; compares X or Z against route rows, advances the row and restarts the linked actor's animation. |
| `st1d 0x80101904` | `Stg_path_step_by_angle` | func | Behaviour. `D_80114AA8` row 1; turns by a signed yaw increment until the current route row's heading permits the next row and animation. |
| `st1d 0x80102070` | `Stg_path_spawn_linked_actor` | func | Behaviour. `D_80114A94` row 2; counts kinds 0x37 and 3 and allocates one actor of the less common kind below the cap, positioning it relative to the selected anchor. |
| `st1d 0x80100E58` | `Stg_path_step_population_gate` | func | Behaviour. Dispatches `D_80114AA8` until the count of active types 0x37 and 3 is below the limit for 60 ticks, then routes to `D_80114A94`. |
| `st1d 0x80102614` | `Stg_path_step_clear_link` | func | Behaviour. `D_80114A94` row 4; waits for the selected record's status byte or detects a stale link, then clears the link state and updates actor flags. |
| `st1d 0x8010D27C` | `func_8010D27C` (retained) | func, FUNCTIONAL | Initializes actor type, descriptor life, hit flags, motion and animation; actor kind uncertain. Readable `actor_bytes`, `tail`, `type_life` locals retained in the restored FUNCTIONAL body; private tail view removed after D7 review (m7-solsw16 r1). |

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1d 0x80109768` | `Stg_state_tint_step_alt` | func | behaviour: runs `D_80114D00[state]`, then, when f03 is 2, packs and ramps the three tint channels at +0x64..+0x66 and f15E if f387 is zero, or decrements f387 and clears the channels otherwise. The assembly family already uses `Stg_state_tint_step`; `_alt` distinguishes the existing st1d copy at 0x8010E384. |

### The headers-pass-5 conversions (m7-headers5 r2, 2026-10-14): names kept

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `st1d 0x8010EE48`, `st1a 0x801125F8`, `st05 0x8011AFA0`, `st19 0x801064A0` | same | func | kept: per-frame steps / state handlers of unknown objects |

### The header pass 12 (m7-headers12 r1, 2026-10-16)

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `st1d 0x80102F24` | same | func | kept: the per-frame step of a stage object with the group at +0x328 that drives two child records (mode handler `D_80114BA0[f08]`, two turned/moved passes with `func_8002FEA4`, a queued shadow); the object is unknown |
| `st1d 0x80103870` | same | func | kept: mode 2 of that object's handler table: frees the two children at +0x36C/+0x370 (`func_80031988`) after `func_80031824` |

### The m7-lane4b conversions (r1, 2026-10-23): names kept

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `st1d 0x801109A4` | `func_801109A4` (kept) | func | the third copy of the per-frame watch of a stage record (row above: `st00:func_80111810`, `st13:func_80105088`; FUNCTIONAL, its test is the st00 test's third unit): proposed name with the family when it matches |
| `st1d 0x80106560` | `func_80106560` (kept) | func | the same handler (MATCHING since m7-stagebig1, a unit of the same test) |
| `st1d 0x8011174C`, `st1d 0x80111830`, `st1d 0x801108AC`, `st1d 0x801118E0`, `st1d 0x80111AF0`, `st1d 0x80111D78` | same (kept) | func | the stage object of the st1d overlay (the object `func_801108AC` sets up and its ticks and spawn pass; stage 29): set-up (class 1, the start word from `D_80114F30` by stage and entry point, the spawn list ended, the scenario flag cleared for stages 0/9/14/19/20/26/29), first tick (state 7, flag 0x66-0x68 by entry point), step (free, or the `D_80115000` handler and a colour word from the heading), idle tick (flags 0x616-0x618, the release of the player), the tick of a tile-spawned object and its spawn pass (class 0x35, two row groups; `func_80111D78` and `func_80111AF0` FUNCTIONAL with their tests); kept `func_`: what the object is in the game is not read. Locals and parameters are named (`obj`, `flag`, `start`, `cnt`, `off`) |

### st1d `func_8010B988` (m7-sweep79, 2026-10-24): name kept

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `st1d 0x8010B988` | same | func | kept: set-up of a stage 29 actor (hit points from the per-kind record `D_80098844[byte +2]`); the actor is unknown |

### m7-farmhits13 r1 (2026-10-25): st1d, names kept

| Unit addr | Name | Kind | Source |
|---|---|---|---|
| st1d `0x80102614` | same | func | kept (MATCHING): step handler of a stage object linked to one other object by the byte at record +0x43A (0xFF: none); plays sound 0x1C5 for the link's position and unlinks (+0x0A, +0x42E, fAC, f0C, `func_800322A8`). Locals `rec`, `bytes`, `other`. No name: what the link and the +0xA7 byte mean is not read |
| st1d `0x80112D3C` | same | func | kept (MATCHING): five-state step handler on f09 waiting on scene flags (`D_801155A0[D_800C1B61[0]]`, the three of `D_801155AC`) and bits of `D_80098A58`; sets scene flag 0x2B when all three are set. Locals `fx`, `i`, `found`. No name: what the flags stand for is not read |
| st1d `0x8010CDE4` | same | func | kept (MATCHING; step table `D_80114E2C`, state 0, signature checked by `tools/tablecheck.py`): sets a stage object up and makes two kind 0x48 children from the position pairs at 0x188 / 0x190, links them in f0D / f0E of the record and of the object f0C names. Locals `rec`, `child`, `target`, `i`. No name: what kind 0x48 is is not read |
| st1d `0x801045F0` | same | func | kept (MATCHING): step handler with a countdown in the group at 0x328 (f04: 7, 6, 10, 7 frames over states 1-4); state 3 follows the ground height from `func_80048E6C` and snaps back to the position saved at +0x2E when it is more than 0x20 away; state 4 sets bits 0x21 in the group flags. Locals `rec`, `grp`, `dy`. No name: what the object is is not read |

### The families13 conversions (m7-families13 r1, 2026-10-25): names kept

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `st1d 0x801036B0` | same | func | kept: the per-frame step of an object with a state-handler table (`D_80114BB4`): handler call, state change when the done flag is set, countdown that spawns an effect record (kind 5) and frees the linked objects; the owner object is unknown |
| `st1d 0x80104974` | same | func | kept: four-state step (fallthrough switch on the state byte) that ramps f46 over 10 frames, then turns the heading f56 toward the record at grp->f58 in `func_80031BEC` steps of one third of the angle, setting flag 1 when the second countdown ends; the owner object is unknown |

### The sweep95 conversions (m7-sweep95 r1, 2026-10-26): names kept

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `st1d 0x80104180` | same | func | kept: a six-state handler of a pushed record (push f44/f46, hit mask from func_8004B414 stored at group +0x5C; 0xF00 bits stop f44, 0x1000 bit advances the state); params `actor`, locals `group` (StgGrp328 view at +0x328), `hit`, `elapsed` (ticks since the countdown f04 started, 3 - f04), `count`, `left`; the object's role was not seen on screen, so no function name |
| `st1d 0x801043B8` | same | func | kept: the mirror of func_80104180 (same six states, push f44/f46 with the opposite sign); params and locals named as its twin (`actor`, `group`, `hit`, `elapsed`, `count`, `left`); the object's role was not seen on screen, so no function name |

### m7-stageasm7-r1 (2026-10-29)

| Address | New name | Kind | Source |
|---|---|---|---|
| `st1d 0x8010F180` | `Stg_actor_knockback_step_alt` (applied in m7-stgapply14 r1; was `func_8010F180`); locals `ext`, `ctl`, `chan`, `color`, `red`, `green`, `blue`, `ground_y` | func | Proposed and applied in m7-stgapply14 r1 (single copy under the masked hash; slot name): slot 6 of the alt table `D_80114E54`, whose base `D_80114CC0` holds `Stg_actor_knockback_step` in slot 6 (the other alt slots are `Stg_actor_patrol_step_alt`, `Stg_actor_update_fade_alt`, `Stg_actor_hop_step_alt`, ...); the family name this row waited for now exists. Earlier: behaviour: the +0x64..+0x66 bytes are 5-bit colour channels folded into f15E; `func_80048E6C` is compared with `pos.y`. Same function as st1d `func_8010A570` (f44 0x80 instead of 0x50). Function rename waits for a name the whole six-overlay family shares. |
| `st1d 0x80101DFC` | locals `grp`, `other`; the function keeps its name | locals | behaviour: `grp` is the group at +0x3E0 whose byte 0x5A holds the id; `other` is the object `func_80036294` finds; pairs with `func_80101F08`, which reads the id byte at +0x43A |
| `st1d 0x80101DFC` (was `func_80101DFC`) | `St1d_path_start_link_wait` | func | Applied by m7-stgsingle29 r1. 268 B. m7-stgapply52 / m7-stgprop1: entry to St1d_path_wait_link_fa7_then_advance sets animation 5 / id FF if both links are negative, otherwise animation 0 and a linked id plus flags, then advances the state. Demoted in a separate commit with exact C preserved because the D7 early pointer and promotion history were unresolved. Existing equivalence fixture retained. Earlier proposal provenance: Proposed by m7-stgapply52 r1 (single copy under the full-extent mask), renamed and reverted in the same pass: `tools/fakematch.py --check --range` refuses the function at BASE (its FAKEMATCH(D7) body, promoted in b537cec18e, differs from the FUNCTIONAL body it replaced, and the marker does not say `edited body`), an inherited finding a rename may not bring into its range. Behaviour: the state before `St1d_path_wait_link_fa7_then_advance`, which waits on the object whose id this function stores in the byte at +0x43A (`st1dFx.f5A`): f0E when positive, else f0D; the named objects get mask 0x08 (and 0x04 on the f0D object) in their flag byte at +0xE; with neither, animation 5 and id 0xFF. Then the state advances. |
| `st1d 0x80113788` | parameter `rec`; the function keeps its name | parameter | behaviour: the parameter is the object record; `grp` is the group at +0x308 whose second word is reset; byte +0xA is its countdown |

### m7-solsw136 r1

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `st1d 0x8010253C` | `Stg_link_wait_step` | func (applied in m7-stgapply2 r1) | Proposed in m7-solsw126 r1. Advances the signed timer at +0x430 to 60, then starts animation 7 for target 0xFF or updates the linked object's flags, resets the timer and advances state. See [m7-retry40b r1](../naming-log/st19.md#m7-retry40b-r1) for the typed timer form. |

### m7-retry16e r2

| `st1d 0x8010CDE4` | `func_8010CDE4` | func | kept (m7-remb2 r1, FUNCTIONAL after m7-remb3 review fix): Initializes two kind-0x48 children from the parent stored points and shares their slots with the linked record. Header, parent, linked record and child index locals are named; the object kind is unidentified. |

### m7-stgfn1 r1: stage FUNCTIONAL functions named

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1d 0x8010CDE4` | `Stg_init_object_with_children` (was `func_8010CDE4`) | func (FUNCTIONAL) | m7-stgfn1 r1: behaviour: new: state 0 of the stage-object step table D_80114E2C: sets a stage object up with two child objects. |

### m7-stgfn2 r1: stage FUNCTIONAL functions named

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1d 0x80100920` | `St1d_step_damage_dispatch` (was `func_80100920`) | func (FUNCTIONAL) | m7-stgfn2 r1: behaviour: new: entry 1 of D_80114A68: takes the damage off f6E (sounds 0xA0 / 0xA2 / 0xA3, f5B = 2 below 0), dispatches D_80114A74[f5B], then updates the linked object func_80036294(f59) and appends four near-object records (func_800341BC). |
| `st1d 0x80100720` | `St1d_init_actor_and_child` (was `func_80100720`) | func (FUNCTIONAL) | m7-stgfn2 r1: behaviour: new: entry 0 of D_80114A68: hit points from the descriptor, the +0x42x work fields, animation 0, one child record (func_80031418, f02 0x59) whose id goes to +0x439, Hud_row_take. |
| `st1d 0x80102B54` | `St1d_step_burst_then_fade` (was `func_80102B54`) | func (FUNCTIONAL) | m7-stgfn2 r1: behaviour: new: entry 2 of D_80114A74: spawns kind 5 effects at table-picked points while the +0x42C timer runs, then two screen-fade requests (func_80017C30), each waited for, and f08 = 2. New comment (the old one said sound). |
| `st1d 0x8010D27C` | `Stg_actor_variant_init_alt` (was `func_8010D27C`) | func (FUNCTIONAL) | m7-stgfn2 r1: behaviour: new: entry 0 of D_80114E44: the same set-up as st1d's Stg_actor_variant_init with other constants (the unit's _alt rule). New comment. |
| `st1d 0x8010B77C` | `St1d_step_countdown_point_fx` (was `func_8010B77C`) | func (FUNCTIONAL) | m7-stgfn2 r1: behaviour: new: a D_80114D64 handler: while the s8 countdown +0x350 runs, a kind 5 effect at f180[entry.idx] plus the D_80114D70 offset every 4th tick; at 0 f08 = 2. |
| `st1d 0x80111C1C` | `Subcity_request_area_reentry` (was `func_80111C1C`) | func (FUNCTIONAL) | m7-stgfn2 r1: behaviour: new: entry 6 of the key-door table D_80115000 (after Subcity_restore_key_door_node): requests stage 0x1D with the position, angle and entry from D_80115258[D_800C1B61] and, once the request state is 2, sets 3, calls func_80042314(player) and f08 = 2. |

### m7-stgpair1 r1: stage families of 2 or 3 copies named

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1d 0x8010C070` | `Stg_gunner_attack_step` (was `func_8010C070`) | func | m7-stgpair1 r1: behaviour: entry 2 of the kind's f09 table (st1a data 80131F28): turns toward the player (func_80031BEC), moves, calls the pattern pick by f03 and fires the f0B 1/2/3 patterns through Stg_gunner_fire_shot with sounds 0x1BF..0x1C2. |
| `st1d 0x8010C9AC` | `Stg_gunner_fire_shot` (was `func_8010C9AC`) | func | m7-stgpair1 r1: behaviour: called by Stg_gunner_attack_step with the pattern 0/1/2: a kind 3 shot record (func_80031518) placed at f180[0] or f180[1], its angle from f56 and the pattern, sound 0x1BE, aimed at the player (func_80030EE8 / func_80030968). |
| `st1d 0x8010BE94` | `Stg_gunner_wander` (was `func_8010BE94`) | func | m7-stgpair1 r1: behaviour: entry 0 of the kind's f09 table (st1a data 80131F20): a timed random stand / turn / walk choice from f3B2; mask 0x10 of f3B4 switches to f09 2 (Stg_gunner_attack_step). |
| `st1d 0x8010C84C` | `Stg_gunner_defeat_bursts` (was `func_8010C84C`) | func | m7-stgpair1 r1: behaviour: entry 5 of the kind's f09 table (st1a data 80131F34): eight kind 5 effects at its f180 points, 4 frames apart, then func_80047148 and f08 = 2. |
| `st1d 0x8010C7B0` | `Stg_gunner_recover_to_attack` (was `func_8010C7B0`) | func | m7-stgpair1 r1: behaviour: entry 4 of the kind's f09 table (st1a data 80131F30): after the animation ends, animation 1, f3B4 mask 0x20 and f09 = 2 (Stg_gunner_attack_step). |
| `st1d 0x8010C718` | `Stg_gunner_face_player` (was `func_8010C718`) | func | m7-stgpair1 r1: behaviour: entry 3 of the kind's f09 table (st1a data 80131F2C): turns toward the player's position; f09 = 2 on f3B4 mask 0x10, f09 = 0 once the turn is 0. |
| `st1d 0x8010C55C` | `Stg_gunner_pick_attack` (was `func_8010C55C`) | func | m7-stgpair1 r1: behaviour: entry 0 of the pattern table that Stg_gunner_attack_step calls by f03 (st1a data 80131F38): f3B2 & 7 picks f0B 1, 2 or 3 and animation 2, 3 or 6. |
| `st1d 0x8010C024` | `Stg_gunner_turn_home` (was `func_8010C024`) | func | m7-stgpair1 r1: behaviour: entry 1 of the kind's f09 table (st1a data 80131F24): turns 0x20 a frame toward the heading at +0x3AC, then f09 = 0. |
| `st1d 0x80103920` | `Stg_walk_chase_player` (was `func_80103920`) | func | m7-stgpair1 r1: behaviour: a state-table entry (st09 data 8011DDEC): turns toward the player (func_80031BEC) and walks (func_8002FEA4 0x100) on the ground; exits by height step, wall hit (func_8004B414 mask 0xF00), distance, view test (func_80031DCC) with Stg_branch_pick_weighted, or fires a shot record in variant 1. |
| `st1d 0x801033E4` | `Stg_obj_links_step_head_track` (was `func_801033E4`) | func | m7-stgpair1 r1: behaviour: entry 1 of the kind's mode table (st09 data 8011DDD8): contact (func_800364B0), func_801031E8 on group flag 2, the head yaw f3C turned toward the player (func_80031BEC), the f09 table D_8011DDE8 and the f09 remap on group flag 1. |
| `st1d 0x801036B0` | `Stg_obj_links_step_spin` (was `func_801036B0`) | func | m7-stgpair1 r1: behaviour: entry 4 of the kind's mode table (st09 data 8011DDE4): func_801031E8 on group flag 2, +0x364 -= 0x80 + byte +0x32A, the f09 table, done flag: f09 6 -> 8, 7 -> 9, else 2; a kind 5 effect and sound 0xA1 on the +0x36 countdown. |
| `st1d 0x80103870` | `Stg_obj_links_release` (was `func_80103870`) | func | m7-stgpair1 r1: behaviour: entry 2 of the kind's mode table (st09 data 8011DDDC): func_80031824 on itself, func_80031988 on the records at +0x36C and +0x370. |
| `st1d 0x801038B0` | `Stg_obj_links_idle_wait` (was `func_801038B0`) | func | m7-stgpair1 r1: behaviour: entry 0 of the kind's f09 table D_8011DDE8 (st09 data 8011DDE8): fAC = 0, a 0x1E count at +0x32C, then mask 1 at +0x328. |
| `st1d 0x80103FB4` | `Stg_obj_links_idle_hold` (was `func_80103FB4`) | func | m7-stgpair1 r1: behaviour: entry 2 of the kind's f09 table (st09 data 8011DDF0): state 0 sets state 1, fAC = 0, f330 = 0; nothing else. |
| `st1d 0x80103FD8` | `Stg_timed_turn_to_target` (was `func_80103FD8`) | func | m7-stgpair1 r1: behaviour: entry 4 of the kind's f09 table (st09 data 8011DDF8), entered from Stg_walk_chase_player: f66 = the absolute value of bearing / 4 (func_80031BEC), a 4-frame turn toward the group's target record, group flag 1 at the end. |
| `st1d 0x801040F8` | `Stg_obj_links_spin_16_frames` (was `func_801040F8`) | func | m7-stgpair1 r1: behaviour: entry 5 of the kind's f09 table (st09 data 8011DDFC): f56 += 0x80 while the +0x32C count of 0x10 runs, then mask 1 at +0x328. |
| `st1d 0x80104B20` | `Stg_step_back_on_ground` (was `func_80104B20`) | func | m7-stgpair1 r1: behaviour: entry 11 of the kind's f09 table (st09 data 8011DE14): func_8002FEA4(-0xF0) with func_80048E6C ground height for 0xD frames, f09 = 0xA on a height step, then a 6-frame wait and mask 1 at +0x328. |
| `st1d 0x80105060` | `Stg_lunge_then_turn_to_player` (was `func_80105060`) | func | m7-stgpair1 r1: behaviour: entry 13 of the kind's f09 table (st09 data 8011DE1C): func_8002FEA4(0x180) on the ground for 6 frames (f09 0xA on a height step, 0xB on func_8004B414 mask 0xF00), then a turn of bearing / 3 for 3 steps and group flag 1. |
| `st1d 0x80104C7C` | `Stg_dash_and_slide_attack` (was `func_80104C7C`) | func | m7-stgpair1 r1: behaviour: entry 12 of the kind's f09 table (st09 data 8011DE18): a counted func_8002FEA4(0x200) dash (f09 0xA on a height step), a slide with sound 0xB8 on the bounce mask 0x1000 and a func_80031518 record while group flag 0x200 is set, a wait for group flag 0x40, a 0x400 turn and group flag 1. |
| `st1d 0x8010478C` | `Stg_timed_step_back` (was `func_8010478C`) | func | m7-stgpair1 r1: behaviour: entry 9 of the kind's f09 table (st09 data 8011DE0C), the mode-4 step's follow-up of f09 7: phases with timers 0xD, 3, 8, 4, func_8002FEA4(-0x50 / -0x80) with func_80048E6C ground height, group flags 0x21 at the end. |

### m7-stgpair3 r1: stage families of 2 or 3 copies named

| `st1d 0x80103D6C` | `Stg_obj_links_charge_forward` (was `func_80103D6C`) | func | m7-stgpair3 r1: as the st09 row (identical 584 B asm) |
| `st1d 0x8010802C` | `Stg_actor_with_children_launch_pair` (was `func_8010802C`) | func | m7-stgpair3 r1: as the st09 row (identical 420 B asm) |
| `st1d 0x80100920` | `St1d_step_damage_dispatch` (was `func_80100920`) | func (FUNCTIONAL) | m7-stgfn2 r1: behaviour: new: entry 1 of D_80114A68: takes the damage off f6E (sounds 0xA0 / 0xA2 / 0xA3, f5B = 2 below 0), dispatches D_80114A74[f5B], then updates the linked object func_80036294(f59) and appends four near-object records (func_800341BC). |
| `st1d 0x80100720` | `St1d_init_actor_and_child` (was `func_80100720`) | func (FUNCTIONAL) | m7-stgfn2 r1: behaviour: new: entry 0 of D_80114A68: hit points from the descriptor, the +0x42x work fields, animation 0, one child record (func_80031418, f02 0x59) whose id goes to +0x439, Hud_row_take. |
| `st1d 0x80102B54` | `St1d_step_burst_then_fade` (was `func_80102B54`) | func (FUNCTIONAL) | m7-stgfn2 r1: behaviour: new: entry 2 of D_80114A74: spawns kind 5 effects at table-picked points while the +0x42C timer runs, then two screen-fade requests (func_80017C30), each waited for, and f08 = 2. New comment (the old one said sound). |
| `st1d 0x8010D27C` | `Stg_actor_variant_init_alt` (was `func_8010D27C`) | func (FUNCTIONAL) | m7-stgfn2 r1: behaviour: new: entry 0 of D_80114E44: the same set-up as st1d's Stg_actor_variant_init with other constants (the unit's _alt rule). New comment. |
| `st1d 0x8010B77C` | `St1d_step_countdown_point_fx` (was `func_8010B77C`) | func (FUNCTIONAL) | m7-stgfn2 r1: behaviour: new: a D_80114D64 handler: while the s8 countdown +0x350 runs, a kind 5 effect at f180[entry.idx] plus the D_80114D70 offset every 4th tick; at 0 f08 = 2. |
| `st1d 0x80111C1C` | `Subcity_request_area_reentry` (was `func_80111C1C`) | func (FUNCTIONAL) | m7-stgfn2 r1: behaviour: new: entry 6 of the key-door table D_80115000 (after Subcity_restore_key_door_node): requests stage 0x1D with the position, angle and entry from D_80115258[D_800C1B61] and, once the request state is 2, sets 3, calls func_80042314(player) and f08 = 2. |

### m7-stgpair2 r1: stage families of 2 or 3 copies named

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1d 0x8010BAEC` | `Stg_gunner_update` (was `func_8010BAEC`) | func | m7-stgpair2 r1: as the st1a row (identical 904 B asm) |
| `st1d 0x8010C5EC` | `Stg_gunner_pick_attack_no_volley` (was `func_8010C5EC`) | func | m7-stgpair2 r1: as the st1a row (identical 152 B asm) |
| `st1d 0x8010C684` | `Stg_gunner_pick_attack_mostly_single` (was `func_8010C684`) | func | m7-stgpair2 r1: as the st1a row (identical 148 B asm) |
| `st1d 0x80102F24` | `Stg_obj_links_update` (was `func_80102F24`) | func | m7-stgpair2 r1: as the st09 row (identical 888 B asm) |
| `st1d 0x80107788` | `Stg_actor_with_children_frame` (was `func_80107788`) | func | m7-stgpair2 r1: as the st09 row (identical 872 B asm) |
| `st1d 0x80107EB8` | `Stg_actor_with_children_step` (was `func_80107EB8`) | func | m7-stgpair2 r1: as the st09 row (identical 160 B asm) |
| `st1d 0x80107F58` | `Stg_actor_with_children_release` (was `func_80107F58`) | func | m7-stgpair2 r1: as the st09 row (identical 140 B asm) |
| `st1d 0x80107FE4` | `Stg_actor_with_children_turn_in_place` (was `func_80107FE4`) | func | m7-stgpair2 r1: as the st09 row (identical 72 B asm) |
| `st1d 0x801081D0` | `Stg_actor_with_children_defeat` (was `func_801081D0`) | func | m7-stgpair2 r1: as the st09 row (identical 532 B asm) |
| `st1d 0x80105FB0` | `Stg_actor_charge_at_player` (was `func_80105FB0`) | func | m7-stgpair2 r1: as the st09 row (identical 804 B asm) |
| `st1d 0x801062D4` | `Stg_actor_back_off_and_fire` (was `func_801062D4`) | func | m7-stgpair2 r1: as the st09 row (identical 652 B asm) |

### m7-stgpair4 r1: stage families of 2 or 3 copies named

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1d 0x80105318` | `Stg_obj_links_check_hit` (applied by m7-stgapply50 r1, both copies; see its section) | func | m7-stgpair4fix r1: back to the address name, a proposal (review #4/#6): the rename changes the st09 `text.c` callers `Stg_obj_links_step_head_track` and `Stg_obj_links_step_spin`, which keep D16 cast wide stores at +0xA and a formlint cast removal outside this naming round. m7-stgpair4 r1: as the st09 row (identical 616 B asm); its two callers are st1d's copies of the same mode steps |

### m7-stgname11 r1: stage families of 4 or more copies named

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1d 0x80109E60` | `Stg_actor_close_wait_event` (was `func_`; renamed with every copy by m7-stgapply48 r1 from this m7-stgname11 r1 proposal: st09 0x8010C6DC, st0e 0x80103F14, st13 0x8010E12C, st14 0x8010A830, st1d 0x80109E60, and st1d 0x8010EA70 as `Stg_actor_close_wait_event_b` by the suffix rule) | func | m7-stgname11 r1 named it, m7-stgname11fix r1 reverted it to this proposal (ruling 21: the file `src/ovl/st1d/patrol_actors.c` carries other lanes' claim rows (review m7-stgname11 r1 #1); its comment, locals, declarations, callers, functest wraps and symbols went back with it, so the local names and the comment this row describes are not in the code): behaviour: states 1-3 of the same mode: wait for the animation event fA6 == 2; raise f395 by 8 a frame until fA6 == 1; lower it by 8 until below 0x21 (state 4, fCA bit 1 cleared). Its declaration in `include/ovl/st1d_decls.h` is `void func_80109E60(StgRec *arg0);` again (restored by m7-stgname11fix r1). 28 / 40 / 56 B, six copies each. The st09 copies (0x8010C6DC, 0x8010C6F8, 0x8010C720) stay proposals: st09 `leapers.c` declares them and is held (farmhits m7-stgsingle8). |
| `st1d 0x80109E7C` | `Stg_actor_close_ramp_up` (was `func_`; renamed with every copy by m7-stgapply48 r1 from this m7-stgname11 r1 proposal: st09 0x8010C6F8, st0e 0x80103F30, st13 0x8010E148, st14 0x8010A84C, st1d 0x80109E7C, and st1d 0x8010EA8C as `Stg_actor_close_ramp_up_b` by the suffix rule) | func | m7-stgname11 r1 named it, m7-stgname11fix r1 reverted it to this proposal (ruling 21: the file `src/ovl/st1d/patrol_actors.c` carries other lanes' claim rows (review m7-stgname11 r1 #1); its comment, locals, declarations, callers, functest wraps and symbols went back with it, so the local names and the comment this row describes are not in the code): behaviour: states 1-3 of the same mode: wait for the animation event fA6 == 2; raise f395 by 8 a frame until fA6 == 1; lower it by 8 until below 0x21 (state 4, fCA bit 1 cleared). Its declaration in `include/ovl/st1d_decls.h` is `void func_80109E7C(StgRec *arg0);` again (restored by m7-stgname11fix r1). 28 / 40 / 56 B, six copies each. The st09 copies (0x8010C6DC, 0x8010C6F8, 0x8010C720) stay proposals: st09 `leapers.c` declares them and is held (farmhits m7-stgsingle8). |
| `st1d 0x80109EA4` | `Stg_actor_close_ramp_down` (was `func_`; renamed with every copy by m7-stgapply48 r1 from this m7-stgname11 r1 proposal: st09 0x8010C720, st0e 0x80103F58, st13 0x8010E170, st14 0x8010A874, st1d 0x80109EA4, and st1d 0x8010EAB4 as `Stg_actor_close_ramp_down_b` by the suffix rule) | func | m7-stgname11 r1 named it, m7-stgname11fix r1 reverted it to this proposal (ruling 21: the file `src/ovl/st1d/patrol_actors.c` carries other lanes' claim rows (review m7-stgname11 r1 #1); its comment, locals, declarations, callers, functest wraps and symbols went back with it, so the local names and the comment this row describes are not in the code): behaviour: states 1-3 of the same mode: wait for the animation event fA6 == 2; raise f395 by 8 a frame until fA6 == 1; lower it by 8 until below 0x21 (state 4, fCA bit 1 cleared). Its declaration in `include/ovl/st1d_decls.h` is `void func_80109EA4(StgRec *arg0);` again (restored by m7-stgname11fix r1). 28 / 40 / 56 B, six copies each. The st09 copies (0x8010C6DC, 0x8010C6F8, 0x8010C720) stay proposals: st09 `leapers.c` declares them and is held (farmhits m7-stgsingle8). |

### m7-stgsingle24 r1: st10-st1f single-function proposals (ruling 21)

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1d 0x8010DD58` | `St1d_wait_actor_f80_or_area_2` (applied in m7-stgapply2 r1) | func | Behaviour (m7-stgsingle24 r1): `D_80114E44[3]`. When f80 <= 0x120000 (unsigned) or the stage area is Sub City area 2 (`STAGE_AREA(STAGE_SUB_CITY, 2)`): f08 1, f09 5, animation 6, fCA mask 0x40; otherwise `func_80032488`. For f03 == 2 sets f15E = 0x8000 and zeroes +0x64..+0x66. f80 is not named, so the name keeps it. Ruling 21 (user 2026-11-22): a proposal only; the file has other lanes' claim rows (namepreflight), so no code change. **Status (2026-11-23, m7-stgapply5 r1):** applied as a rename in m7-stgapply2 r1 under ruling 23 (user 2026-11-22 21:15, live claims only). The ruling-21 "proposal only", "no code change" or revert wording above is dated history, not the current state. |
| `st1d 0x80102E10` | `St1d_path_step_arc` (applied in m7-stgapply2 r1) | func | Behaviour (m7-stgsingle24 r1): called by `Stg_path_step_by_angle` (about 16 sites) until the row's angle limit: turns heading +0x56 by the rate +0x426 (& 0xFFF) and sets pos.x/pos.z to the centre (+0x420/+0x424) plus radius +0x42A times rsin/rcos of +0x428 (horizontal; y unchanged); copies x/y/z << 16 to +0x1C/+0x20/+0x24. Ruling 21 (user 2026-11-22): a proposal only; the file has other lanes' claim rows (namepreflight), so no code change. **Status (2026-11-23, m7-stgapply5 r1):** applied as a rename in m7-stgapply2 r1 under ruling 23 (user 2026-11-22 21:15, live claims only). The ruling-21 "proposal only", "no code change" or revert wording above is dated history, not the current state. |
| `st1d 0x801004C4` | `Subcity_area_0_enable_slot_0_until_flag_616` (applied in m7-stgapply2 r1) | func | Behaviour (m7-stgsingle24 r1): row `D_801149F8[0]` (the area 0 handler, run by `Stg_area_row_handler_run`). State f04 0: flag 0x66 clear calls `func_8001E460(0, 1, 0)` (proposed `Scene_update_paired_slot_flags`) and steps to 1, else ends at 0xFF; state 1 waits for flag 0x616, calls `func_8001E460(0, 0, 0)`, ends at 0xFF. Vocabulary of `St13_enable_area_1_entry_3`. Ruling 21 (user 2026-11-22): a proposal only; the file has other lanes' claim rows (namepreflight), so no code change. **Status (2026-11-23, m7-stgapply5 r1):** applied as a rename in m7-stgapply2 r1 under ruling 23 (user 2026-11-22 21:15, live claims only). The ruling-21 "proposal only", "no code change" or revert wording above is dated history, not the current state. |
| `st1d 0x80100554` | `Subcity_area_1_enable_slot_0_until_flag_617` (applied in m7-stgapply2 r1) | func | Behaviour (m7-stgsingle24 r1): row `D_801149F8[1]`. As `func_801004C4` with flags 0x67 and 0x617 (only the constants differ, so not a family). Ruling 21 (user 2026-11-22): a proposal only; the file has other lanes' claim rows (namepreflight), so no code change. **Status (2026-11-23, m7-stgapply5 r1):** applied as a rename in m7-stgapply2 r1 under ruling 23 (user 2026-11-22 21:15, live claims only). The ruling-21 "proposal only", "no code change" or revert wording above is dated history, not the current state. |

### m7-stgpair10 r1: proposals for stage families of 2 or 3 copies (ruling 21: no code change)

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1d:func_8010B8D0` | `Stg_gunner_run` (was `func_8010B8D0`) | func | named by m7-stgunblock5 r1 with the `st1a:func_8010FFD8` copy (family 930, every copy in one commit; ruling 23); the proposal: m7-stgpair10 r1: same family as the st1a row (184 B; see the section note on the relocation mask). Its tables: one-slot `D_80114098`, mode table `D_80114DC0`. |
| `st1d:func_801045F0` | `Stg_obj_links_timed_step_forward` | func | named by m7-stgapply38 r1 (all 2 copies, one commit; the proposal of m7-stgpair10 r1; ruling 23). m7-stgpair10 r1: same family as the st09 row (412 B; see the section note on the relocation mask and the st09 row on the jump-table piece). Its tables: `D_80114BB4[8]`. |

### m7-stgsingle26 r1: more st10-st1f single-function proposals (ruling 21)

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1d 0x801005E4` | `Subcity_area_2_enable_slot_0_until_flag_618` (applied in m7-stgapply2 r1) | func | Behaviour (m7-stgsingle26 r1): row `D_801149F8[2]` (rows 0/1 are the proposed `Subcity_area_0_enable_slot_0_until_flag_616` / `_area_1_..._617`). State f04 0: with flag 0x68 clear it calls `func_8001E460(0, 1, 0)` (proposed `Scene_update_paired_slot_flags`) and steps to 1; otherwise it ends at 0xFF. State 1: waits for flag 0x618, then calls `func_8001E460(0, 0, 0)` and ends. It is a single: only the constants differ from its siblings. Ruling 21 (user 2026-11-22): a proposal only; the file has other lanes' claim rows (namepreflight), so no code change. **Status (2026-11-23, m7-stgapply5 r1):** applied as a rename in m7-stgapply2 r1 under ruling 23 (user 2026-11-22 21:15, live claims only). The ruling-21 "proposal only", "no code change" or revert wording above is dated history, not the current state. |
| `st1d 0x80101F08` | `St1d_path_wait_link_fa7_then_advance` (applied in m7-stgapply9 r1) | func | Proposed and applied in m7-stgapply9 r1 (item 3, single copy). `D_80114A94[1]`, the state after `func_80101DFC` (`[0]`, which stores the link id at +0x43A) and before `Stg_path_spawn_linked_actor`. With no link (0xFF) it handles its own touch flags fA6 (bit 2: sound 0x1C4; bit 0: clears f0C bit 1) and, once fA7 is -1, starts animation 6 and advances state; with a link named by f0E/f0D it does the same on the linked record, then advances and sets bit 4 / clears bit 3 in that record's +0xE; any other id advances at once. The train's step in `docs/playthrough/4-maingate-ending.md`. |
| `st1d 0x8010068C` | `St1d_actor_and_child_run` (applied in m7-stgapply9 r1) | func | Behaviour (m7-stgsingle26 r1): object-table entry `D_8011407C`. It saves pos/fix to pos2/fix2, sets f15E = 0x4210 and the halfword +0x432 = rand(), then runs `D_80114A68[f08]` (slot 0 `St1d_init_actor_and_child`, slot 1 `St1d_step_damage_dispatch`). Ruling 21 (user 2026-11-22): a proposal only; the file has other lanes' claim rows (namepreflight), so no code change. |
| `st1d 0x801027AC` | `St1d_path_start_anim_by_link_byte` (applied in m7-stgapply2 r1) | func | Behaviour (m7-stgsingle26 r1): `D_80114A80[0]`, the f0B sub-step table run by func_80100FE0 (`D_80114A74[1]`). When byte +0x43A is 0xFF, it starts animation 7, sets f0C mask 0x02 and moves f0B to 4. Otherwise it starts animation 2 and, when +0x43A matches the link id f0D or f0E, writes 0x42 to byte 0x0E of that record; then f0B++. Ruling 21 (user 2026-11-22): a proposal only; the file has other lanes' claim rows (namepreflight), so no code change. **Status (2026-11-23, m7-stgapply5 r1):** applied as a rename in m7-stgapply2 r1 under ruling 23 (user 2026-11-22 21:15, live claims only). The ruling-21 "proposal only", "no code change" or revert wording above is dated history, not the current state. |
| `st1d 0x801029F4` | `St1d_path_step_90_frames_then_anim_4` (applied in m7-stgapply2 r1) | func | Behaviour (m7-stgsingle26 r1): `D_80114A80[2]`. While f430 < 0x5A, it runs the path step `D_80114AA8[f09]` (`Stg_path_step_by_position` / `_by_angle`) and adds 1 to f430. At 0x5A it starts animation 4 and sets f0B++. Ruling 21 (user 2026-11-22): a proposal only; the file has other lanes' claim rows (namepreflight), so no code change. **Status (2026-11-23, m7-stgapply5 r1):** applied as a rename in m7-stgapply2 r1 under ruling 23 (user 2026-11-22 21:15, live claims only). The ruling-21 "proposal only", "no code change" or revert wording above is dated history, not the current state. |
| `st1d 0x80102A84` | `St1d_path_wait_fa7_then_reset` (applied in m7-stgapply2 r1) | func | Behaviour (m7-stgsingle26 r1): `D_80114A80[3]`. Only when fA7 == -1: starts animation 1 and sets f44 = 0xC, state 0, f0B = 0, +0x43B = 0, +0x42E = 0 and f0C &= 0x3F. It halves f426 (rounded toward zero), undoing the doubling in func_80102864 (`D_80114A80[1]`). Ruling 21 (user 2026-11-22): a proposal only; the file has other lanes' claim rows (namepreflight), so no code change. **Status (2026-11-23, m7-stgapply5 r1):** applied as a rename in m7-stgapply2 r1 under ruling 23 (user 2026-11-22 21:15, live claims only). The ruling-21 "proposal only", "no code change" or revert wording above is dated history, not the current state. |
| `st1d 0x80102B08` | `St1d_path_wait_fa7_then_anim_2` (applied in m7-stgapply2 r1) | func | Behaviour (m7-stgsingle26 r1): `D_80114A80[4]`. When fA7 == -1, it starts animation 2 and sets f0B = 1 (back to func_80102864's sub-step). Ruling 21 (user 2026-11-22): a proposal only; the file has other lanes' claim rows (namepreflight), so no code change. **Status (2026-11-23, m7-stgapply5 r1):** applied as a rename in m7-stgapply2 r1 under ruling 23 (user 2026-11-22 21:15, live claims only). The ruling-21 "proposal only", "no code change" or revert wording above is dated history, not the current state. |
| `st1d 0x80102864` | `St1d_path_wait_link_fa7_then_anim_3` (applied in m7-stgapply9 r1) | func | Proposed and applied in m7-stgapply9 r1 (item 3, single copy; MATCHING since `8f0b88b2e7`, before m7-stgapply9 r1; its equivalence test, written when it was FUNCTIONAL, is kept as a retained test and renamed to `st1d_St1d_path_wait_link_fa7_then_anim_3`; tier corrected in m7-stgapply9fix r1). `D_80114A80[1]`, between `St1d_path_start_anim_by_link_byte` (`[0]`) and `St1d_path_step_90_frames_then_anim_4`. Plays sound 0x1C5 on fA6 bit 3; once fA7 is -1 (and, with a link byte f5A that f0E/f0D name, the linked record's fA7 too) it starts animation 3, clears f430, doubles f44 and f426, advances f0B and sets f0C bit 7. |
| `st1d 0x80102D5C` | `Stg_path_load_row_and_target` (applied in m7-stgapply9 r1) | func | Behaviour (m7-stgsingle26 r1): called 20 times by `Stg_path_step_by_position` (and named in func_80100FE0's comment as loading the next row). It reads the 10-byte row `D_80114AB0[+0x438]`. It sets halfwords +0x14/+0x18 and words +0x1C/+0x20 (from +0x14/+0x16 << 16), and the targets +0x420/+0x424 = position + the row's +4/+6 halfwords. Ruling 21 (user 2026-11-22): a proposal only; the file has other lanes' claim rows (namepreflight), so no code change. |
| `st1d 0x80102EC0` | `Stg_path_load_row_position` (applied in m7-stgapply2 r1) | func | Behaviour (m7-stgsingle26 r1): called by `Stg_path_step_by_angle` (and per the comment of `Stg_path_step_by_position`). From the 10-byte row `D_80114AB0[+0x438]` it sets the halfwords +0x14/+0x18 and the words +0x1C/+0x24 = those halfwords << 16. Unlike func_80102D5C it sets no target. Ruling 21 (user 2026-11-22): a proposal only; the file has other lanes' claim rows (namepreflight), so no code change. **Status (2026-11-23, m7-stgapply5 r1):** applied as a rename in m7-stgapply2 r1 under ruling 23 (user 2026-11-22 21:15, live claims only). The ruling-21 "proposal only", "no code change" or revert wording above is dated history, not the current state. |
| `st1d 0x8010AD08` | `Stg_linked_part_run` (applied in m7-stgapply2 r1) | func | Behaviour (m7-stgsingle26 r1): object-table entry `D_80114094` (three words before the kind-0x67 entry `D_801140A0`). It saves pos/fix to pos2/fix2, sets f15E = 0x4210 and sub.f6 = rand(), and faces f56 away from its owner: the angle from func_80036294(f0C)'s position plus 0x800. It runs `D_80114D50[f08]`, whose slot 1 is `Stg_step_linked_part_damage`, then zeroes f320, +0x328, +0x330 and f338. Ruling 21 (user 2026-11-22): a proposal only; the file has other lanes' claim rows (namepreflight), so no code change. **Status (2026-11-23, m7-stgapply5 r1):** applied as a rename in m7-stgapply2 r1 under ruling 23 (user 2026-11-22 21:15, live claims only). The ruling-21 "proposal only", "no code change" or revert wording above is dated history, not the current state. |
| `st1d 0x8010B6F8` | `Subcity_start_actor_clip_5_unless_f0E_bit_2` (applied in m7-stgapply2 r1) | func | Behaviour (m7-stgsingle26 r1): `D_80114D68[0]`, run by func_8010B6BC (`D_80114D5C[1]`; mode 0 is `Subcity_select_actor_clip_from_flags`). With mask 0x04 of f0E clear, it sets fAC = fAD = 5, starts clip 5 with func_80032304 and sets state++. Otherwise it sets f09 = 0. Ruling 21 (user 2026-11-22): a proposal only; the file has other lanes' claim rows (namepreflight), so no code change. **Status (2026-11-23, m7-stgapply5 r1):** applied as a rename in m7-stgapply2 r1 under ruling 23 (user 2026-11-22 21:15, live claims only). The ruling-21 "proposal only", "no code change" or revert wording above is dated history, not the current state. |
| `st1d 0x8010B75C` | `Subcity_wait_actor_fa7_then_mode_0` (applied in m7-stgapply2 r1) | func | Behaviour (m7-stgsingle26 r1): `D_80114D68[1]`, the state after func_8010B6F8 starts clip 5. When fA7 == -1, it sets state 0 and f09 = 0 (mode 0 of `D_80114D5C`, `Subcity_select_actor_clip_from_flags`). Ruling 21 (user 2026-11-22): a proposal only; the file has other lanes' claim rows (namepreflight), so no code change. **Status (2026-11-23, m7-stgapply5 r1):** applied as a rename in m7-stgapply2 r1 under ruling 23 (user 2026-11-22 21:15, live claims only). The ruling-21 "proposal only", "no code change" or revert wording above is dated history, not the current state. |
| `st1d 0x8010CD64` | `Stg_object_with_children_run` (applied in m7-stgapply2 r1) | func | Behaviour (m7-stgsingle26 r1): object-table entry `D_8011409C` (the word before the kind-0x67 entry `D_801140A0`). It saves pos/fix to pos2/fix2, sets f15E = 0x4210 and runs `D_80114E2C[f08]` (slot 0 `Stg_init_object_with_children`, slot 1 func_8010CF78). Ruling 21 (user 2026-11-22): a proposal only; the file has other lanes' claim rows (namepreflight), so no code change. **Status (2026-11-23, m7-stgapply5 r1):** applied as a rename in m7-stgapply2 r1 under ruling 23 (user 2026-11-22 21:15, live claims only). The ruling-21 "proposal only", "no code change" or revert wording above is dated history, not the current state. |
| `st1d 0x8010CF78` | `Stg_object_with_children_step` (applied in m7-stgapply2 r1) | func | Behaviour (m7-stgsingle26 r1): `D_80114E2C[1]`. Slot 0 is `Stg_init_object_with_children` and the comment calls slot 2 the release state. While the owner func_80036294(f0C) is live (f6E >= 0), it steps the animation (func_80032488) unless the owner's f0C has mask 0x01. It then copies its points f180[1] and f180[2] into the pos of the live linked records f0D and f0E. A dead owner sets f08 = 2. Ruling 21 (user 2026-11-22): a proposal only; the file has other lanes' claim rows (namepreflight), so no code change. **Status (2026-11-23, m7-stgapply5 r1):** applied as a rename in m7-stgapply2 r1 under ruling 23 (user 2026-11-22 21:15, live claims only). The ruling-21 "proposal only", "no code change" or revert wording above is dated history, not the current state. |
| `st1d 0x8010D424` | `Stg_actor_variant_step_alt` (applied in m7-stgapply5 r1) | func | Behaviour (m7-stgsingle26 r1): `D_80114E44[1]`, the step slot of the kind-0x67 state table. Slot 0 is `Stg_actor_variant_init_alt`, which calls it once, and `Stg_actor_variant_run_alt` runs the table. It is the kind-0x67 counterpart of `Stg_actor_variant_step` (`D_80114CB0[1]`) but a different body: it takes the damage word +0x350 off f6E (f6E <= 0 gives mode 7; otherwise sound 0xA2 with mode 6, or sound 0xA0 with mode 5/6), picks f09 from f80 and func_80031DCC, runs the mode table `D_80114E54[f09]` and plays sounds 0x159/0x15A from fA6. Ruling 21 (user 2026-11-22): a proposal only; the file has other lanes' claim rows (namepreflight), so no code change. |
| `st1d 0x8010E0F0` | `Stg_actor_patrol_resume_walk_alt` (was `func_8010E0F0`) | func | Applied by m7-stgapply45 r1 (ruling 23) from m7-stgsingle26 r1's proposal `Stg_actor_countdown_reset_speed_alt`, with the name that proposal asked for: the base twin `func_801094D4` is now the family `Stg_actor_patrol_resume_walk` (5 copies), and the alt table's other slots carry the `_alt` suffix (`Stg_actor_patrol_look_start_alt`, `Stg_actor_patrol_step_alt`). Source: Behaviour (m7-stgsingle26 r1): slot 2 of the alt table `D_80114E78`, whose base table `D_80114CE4` holds `func_801094D4` in slot 2. Decrements the u8 f385; at 0 it sets f44 = 0x80 (the speed `Stg_chase_player_timed` passes to `func_8002FEA4`), reloads f385 = 0x78, state = 0, fAC = 1, clears mask 0x01 of fCA and calls `func_800322A8(rec, 1, 0)` (animation 1). `func_801094D4` is the same body with f44 = 0x50 and a 5-copy family (st09 `0x8010BD50`, st0e `0x80103588`, st13 `0x8010D7A0`, st14 `0x80109EA4`, st1d), left to lane6: this `_alt` name should follow the family's name when lane6 names it. Ruling 21 (user 2026-11-22): a proposal only; the file has other lanes' claim rows (namepreflight), so no code change. |
| `st1d 0x8010E1DC` | `St1d_actor_turn_to_f380_then_patrol_walk` (applied in m7-stgapply9 r1) | func | Behaviour (m7-stgsingle26 r1): `D_80114E78[5]`, the kind-0x67 patrol table (slot 0 `Stg_actor_patrol_walk_alt`); callers are `Stg_actor_patrol_walk_alt`, `Stg_actor_patrol_step_alt` and func_8010E710. It steps f56 by 0x80 toward f380 and masks it with 0xFFF. When they meet, it sets f44 = 0x80, state 0, f0F = 0, +0x384 = 0, clears fCA mask 0x01 and starts animation 1. Ruling 21 (user 2026-11-22): a proposal only; the file has other lanes' claim rows (namepreflight), so no code change. |
| `st1d 0x8010E4E4` | `St1d_actor_turn_to_player_then_run` (applied in m7-stgapply2 r1) | func | Behaviour (m7-stgsingle26 r1): `D_80114E94[1]`, the kind-0x67 approach table. Sets f387 = 1. While f385 counts down, it turns f56 toward the player pos by up to 0x80 with func_80031BEC. Then it starts animation 2 (for f03 == 2 also f387 = 7 and clears +0x64..+0x66) and sets f44 = 0x2D0, state 2 (the `Stg_actor_approach_chase_alt` slot) and f382 = 0x10. It is a single: the kind-0x37 slot func_801098C8 differs only in the constant (f44 0x1E0). Ruling 21 (user 2026-11-22): a proposal only; the file has other lanes' claim rows (namepreflight), so no code change. **Status (2026-11-23, m7-stgapply5 r1):** applied as a rename in m7-stgapply2 r1 under ruling 23 (user 2026-11-22 21:15, live claims only). The ruling-21 "proposal only", "no code change" or revert wording above is dated history, not the current state. |
| `st1d 0x8010E5AC` | `Stg_actor_approach_chase_alt` (applied in m7-stgapply2 r1) | func | Behaviour (m7-stgsingle26 r1): `D_80114E94[2]`, the kind-0x67 approach table run by `Stg_state_tint_step` (mode 1). It fills the slot that `Stg_actor_approach_chase` fills in `D_80114D00[2]`. When the facing test func_80031DCC fails or f1DE runs out, it takes mode 5 (when f03 == 2) or state 3 via func_8010E710. Within f80 <= 0x2BF1F it takes mode 2 with animation 4 and calls func_8010E838 (`D_80114E54[2]`); otherwise it calls `Stg_chase_player_timed`. It differs from the kind-0x37 copy by more than constants: there is no sound 0x15B, the range is 0x2BF1F instead of 0x1387F, and the mode-2 callee is different. Ruling 21 (user 2026-11-22): a proposal only; the file has other lanes' claim rows (namepreflight), so no code change. **Status (2026-11-23, m7-stgapply5 r1):** applied as a rename in m7-stgapply2 r1 under ruling 23 (user 2026-11-22 21:15, live claims only). The ruling-21 "proposal only", "no code change" or revert wording above is dated history, not the current state. |
| `st1d 0x8010E710` | `St1d_actor_move_on_or_turn_at_wall` (applied in m7-stgapply2 r1) | func | Behaviour (m7-stgsingle26 r1): `D_80114E94[3]`, the state 3 that `Stg_actor_approach_chase_alt` (func_8010E5AC) enters with f385 = 0x14. With hit bits 0xF00 of fC4 set (the wall check, per the st0c 0x80102370 row), it reverses the heading: f380 = (f56 + 0x800) & 0xFFF, animation 0xD/0xE, state 5, f44 0x80, then calls func_8010E1DC. Otherwise it moves with func_8002FEA4 for f385 frames, then until fA6 == 1, then sets f09 = 0. It is a single: the kind-0x37 slot func_80109B00 uses 0x50 for 0x80 and calls func_801095C0. Ruling 21 (user 2026-11-22): a proposal only; the file has other lanes' claim rows (namepreflight), so no code change. **Status (2026-11-23, m7-stgapply5 r1):** applied as a rename in m7-stgapply2 r1 under ruling 23 (user 2026-11-22 21:15, live claims only). The ruling-21 "proposal only", "no code change" or revert wording above is dated history, not the current state. |
| `st1d 0x8010E804` | `St1d_actor_count_f385_then_patrol` (applied in m7-stgapply2 r1) | func | Behaviour (m7-stgsingle26 r1): `D_80114E94[4]`, the kind-0x67 approach table. While f385 != 0 it decrements it. Then it sets f09 = 0 (mode 0, `Stg_actor_patrol_step_alt` in `D_80114E54[0]`) and f44 = 0x80. Ruling 21 (user 2026-11-22): a proposal only; the file has other lanes' claim rows (namepreflight), so no code change. **Status (2026-11-23, m7-stgapply5 r1):** applied as a rename in m7-stgapply2 r1 under ruling 23 (user 2026-11-22 21:15, live claims only). The ruling-21 "proposal only", "no code change" or revert wording above is dated history, not the current state. |
| `st1d 0x8010E838` | `Stg_actor_update_fade_alt` (applied in m7-stgapply2 r1) | func | Behaviour (m7-stgsingle26 r1): slot 2 of the alt table `D_80114E54`, whose base table `D_80114CC0` holds `Stg_actor_update_fade` in slot 2. The body is that function's: while fA6 == 0 it sets f382 = 0x20 and chases (here `Stg_chase_player_timed`, there `func_8010965C`); in f03 state 2 it packs +0x64..+0x66 into the 5:5:5 colour f15E and ramps the fade; on fA7 == -1 it resets f09/f44 (here 0x80, there 0x50) and the +0x382/+0x386 bytes, or sets f09 = 8 and state = 0 (byte +0xA). Single (differs in the callee, a constant and the store order). The `_alt` suffix follows `Stg_actor_patrol_walk_alt` / `Stg_state_tint_step_alt` in the same tables. Ruling 21 (user 2026-11-22): a proposal only; the file has other lanes' claim rows (namepreflight), so no code change. **Status (2026-11-23, m7-stgapply5 r1):** applied as a rename in m7-stgapply2 r1 under ruling 23 (user 2026-11-22 21:15, live claims only). The ruling-21 "proposal only", "no code change" or revert wording above is dated history, not the current state. |
| `st1d 0x8010F02C` | `St1d_actor_hop_launch_on_fa6` (applied in m7-stgapply2 r1) | func | Behaviour (m7-stgsingle26 r1): `D_80114EC4[0]`, the state table of `Stg_actor_hop_step_alt`. When fA6 == 1, it sets f46 = -0x300 (a vertical speed; negative Y is up, so the launch is upward) and state 1, where func_8010F074 adds f4E to f46. It also sets f74 = 1 and plays sound 0x15F at pos. Ruling 21 (user 2026-11-22): a proposal only; the file has other lanes' claim rows (namepreflight), so no code change. **Status (2026-11-23, m7-stgapply5 r1):** applied as a rename in m7-stgapply2 r1 under ruling 23 (user 2026-11-22 21:15, live claims only). The ruling-21 "proposal only", "no code change" or revert wording above is dated history, not the current state. |
| `st1d 0x8010F110` | `St1d_actor_hop_end_then_patrol` (applied in m7-stgapply2 r1) | func | Behaviour (m7-stgsingle26 r1): `D_80114EC4[2]`, the state table of `Stg_actor_hop_step_alt`, which enters state 2 on landing. When fA7 == -1, it starts animation 1 and sets f44 = 0x80, f09 = 0 (mode 0, `Stg_actor_patrol_step_alt`), state 0, f0F = 0, f385 = 0x78 and +0x384 = 0, and clears fCA masks 0x03. Ruling 21 (user 2026-11-22): a proposal only; the file has other lanes' claim rows (namepreflight), so no code change. **Status (2026-11-23, m7-stgapply5 r1):** applied as a rename in m7-stgapply2 r1 under ruling 23 (user 2026-11-22 21:15, live claims only). The ruling-21 "proposal only", "no code change" or revert wording above is dated history, not the current state. |

### m7-stgapply14 r1: st10-st1f single-copy names with no earlier row

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1d 0x8010ADCC` | `Stg_linked_part_init` (was `func_8010ADCC`) | func | Proposed and applied in m7-stgapply14 r1 (single copy; slot name): `D_80114D50[0]`, the set-up step of the part `Stg_linked_part_run` steps; step 1 is `Stg_step_linked_part_damage`. Its comment had kept `func_` because the kind was unknown; the slot names it. |

### m7-stgnamesw1 r1: st00-st0f single-copy proposals from the Opus naming swarm (opusswarm1, proposals only)

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1d:func_80100460` | `Stg_clear_entry_word` | func | Applied in m7-stgapply74fix r1; NEW-BETTER family wording where an older actor-specific proposal differed. Behaviour: Clears the shared entry word D_800989FC after entry setup. Earlier proposal evidence retained: m7-stgnamesw1 r1 (family of the st07 / st0e rows above, found by the check; 16 B): the same one-store body `D_800989FC` = 0, the shared entry word; one name for all ten copies. |

### m7-extfam3 r1: same-unit family copies by the suffix rule

| Symbol | Name | Kind | Source |
|---|---|---|---|
| `st1d 0x8010965C` | `Stg_chase_player_timed_b` (was `func_8010965C`) | func (family) | m7-extfam3 r1 (suffix rule): same masked body (268 B) as the named copies st09, st0e, st14, st1d |

## m7-stgapply74fix r1: group 4

| Symbol | Name | Kind | Source |
|---|---|---|---|
| `st1d:func_80109D7C` | `Stg_dispatch_state` | func | behaviour: Calls this record's state-indexed table entry with the record. Per-copy source comment identifies its own tables/callees; suffixes follow address order within the overlay. |
| `st1d:func_8010B6BC` | `Stg_dispatch_state_b` | func | behaviour: Calls this record's state-indexed table entry with the record. Per-copy source comment identifies its own tables/callees; suffixes follow address order within the overlay. |
| `st1d:func_8010E98C` | `Stg_dispatch_state_c` | func | behaviour: Calls this record's state-indexed table entry with the record. Per-copy source comment identifies its own tables/callees; suffixes follow address order within the overlay. |

## m7-stgapply74fix r1: group 198

| Symbol | Name | Kind | Source |
|---|---|---|---|
| `st1d:func_80111D6C` | `Stg_set_mode_1` | func | behaviour: Sets the mode byte f08 to 1. Per-copy source comment identifies its own tables/callees; suffixes follow address order within the overlay. |

## m7-stgapply74fix r1: group 446

| `st1d 0x8010F738` (was `func_8010F738`) | `Subcity_step_actor_choose_turn` | func | Applied by m7-stgsingle29 r1. m7-stgsingle2 role evidence, newly settled by m7-stgsingle29 r1; 184 B, src/ovl/st1d/enemy_shots.c. D_80114ED0 phase 3 selects the target before Subcity_step_actor_turn. Full st0e/st13/st14 variants differ in their bound constants. Remains FUNCTIONAL with D7 early +348 address unchanged. |

### m7-stgapply77 r1: subtype dispatch family

| Address | Name | Kind | Source |
| --- | --- | --- | --- |
| `st1d 0x80112B54` | `Stg_dispatch_subtype` (was `func_80112B54`) | func | m7-solsw88 r1 subtype-dispatch proposal; this copy selects `D_8011558C[f03]`. |

## m7-stgfam5plus5 r1: actor reaction run

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1d 0x8010AB28` | `Stg_actor_reaction_run` (was `func_8010AB28`) | func | Applied by m7-stgfam5plus5 r1. m7-stgname11 r1, state 3 of the actor reaction; inherited FUNCTIONAL body retained. |

## m7-stgfam5plus5 r1: st1d individually evidenced wrappers

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1d 0x80100E38` | `St1d_defer_class40_free_0E38` (was `func_80100E38`) | func | Applied by m7-stgfam5plus5 r1. New individual census name: sole direct callee `Pool_defer_class40_free`; releases its record to that pool, no constant arguments. Address suffix distinguishes this unit's wrappers. Callee semantics in `src/main/pool_bearing.c`. |
| `st1d 0x80105B78` | `St1d_defer_record_3C0_free_5B78` (was `func_80105B78`) | func | Applied by m7-stgfam5plus5 r1. New individual census name: sole direct callee `func_80031824`; releases its record to that pool, no constant arguments. Address suffix distinguishes this unit's wrappers. Callee semantics in `src/main/pool_bearing.c`. |
| `st1d 0x8010B5B4` | `St1d_defer_record_3C0_free_B5B4` (was `func_8010B5B4`) | func | Applied by m7-stgfam5plus5 r1. New individual census name: sole direct callee `func_80031824`; releases its record to that pool, no constant arguments. Address suffix distinguishes this unit's wrappers. Callee semantics in `src/main/pool_bearing.c`. |
| `st1d 0x8010BE74` | `St1d_defer_record_3C0_free_BE74` (was `func_8010BE74`) | func | Applied by m7-stgfam5plus5 r1. New individual census name: sole direct callee `func_80031824`; releases its record to that pool, no constant arguments. Address suffix distinguishes this unit's wrappers. Callee semantics in `src/main/pool_bearing.c`. |
| `st1d 0x8010D084` | `St1d_defer_record_3C0_free_D084` (was `func_8010D084`) | func | Applied by m7-stgfam5plus5 r1. New individual census name: sole direct callee `func_80031824`; releases its record to that pool, no constant arguments. Address suffix distinguishes this unit's wrappers. Callee semantics in `src/main/pool_bearing.c`. |
| `st1d 0x8010DD38` | `St1d_defer_record_3C0_free_DD38` (was `func_8010DD38`) | func | Applied by m7-stgfam5plus5 r1. New individual census name: sole direct callee `func_80031824`; releases its record to that pool, no constant arguments. Address suffix distinguishes this unit's wrappers. Callee semantics in `src/main/pool_bearing.c`. |
| `st1d 0x80111D4C` | `St1d_defer_classE0_free_1D4C` (was `func_80111D4C`) | func | Applied by m7-stgfam5plus5 r1. New individual census name: sole direct callee `Pool_defer_classE0_free`; releases its record to that pool, no constant arguments. Address suffix distinguishes this unit's wrappers. Callee semantics in `src/main/pool_bearing.c`. |
| `st1d 0x80113AAC` | `St1d_defer_record_3C0_free_3AAC` (was `func_80113AAC`) | func | Applied by m7-stgfam5plus5 r1. New individual census name: sole direct callee `func_80031824`; releases its record to that pool, no constant arguments. Address suffix distinguishes this unit's wrappers. Callee semantics in `src/main/pool_bearing.c`. |
| `st1d 0x80112B90` | `St1d_defer_record_24_free_2B90` (was `func_80112B90`) | func | Applied by m7-stgfam5plus5 r1. New individual name, sole direct callee `func_800319F4`; no constant arguments. Verified behaviour in src/main/pool_bearing.c. |

### m7-namecarry1 r1: proven pool-header byte

| Address | Name | Kind | Source |
|---|---|---|---|
| `StgBurst +0x01 (include/ovl/st1d_decls.h)` | `pool_id` (was `pad1`) | field | The same effect view and func_80031518 allocation as st1a use the reset-initialized class-0x60 pool ID. Ruling 1: initialized by the full-bank clear and subsequent byte store, not padding. |

## m7-legalform1 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1d 0x8010CDE4` | `Stg_init_object_with_children`, local `owner` | func, local | MATCHING. State 0 of `D_80114E2C`. The `owner` is the record resolved from `f0C` and receives both child slots. The next handler resolves the same owner and checks its liveness. |

### m7-namepass2 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1d 0x80100674` | `Subcity_step_area_03_idle` (was `func_80100674`) | func | Behaviour: The linked area table selects this empty callback at D_801149F8 word 3 (zero-based word offsets). |
| `st1d 0x8010067C` | `Subcity_step_area_04_idle` (was `func_8010067C`) | func | Behaviour: The linked area table selects this empty callback at D_801149F8 word 4 (zero-based word offsets). |
| `st1d 0x80100684` | `Subcity_step_area_05_idle` (was `func_80100684`) | func | Behaviour: The linked area table selects this empty callback at D_801149F8 word 5 (zero-based word offsets). |

### m7-namepass10 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1d 0x801142A4` | `Subcity_pool_60_handlers` (was `D_801142A4`) | data | `Stg_install_object_tables`, `src/ovl/st1d/stage_entry_and_path_actor.c:24`, installs the pool dispatch table in scratchpad slot 0x60; main indexes it in src/main/game_states.c:1140. |
| `st1d 0x801142CC` | `Subcity_stage_effect_kind_handlers` (was `D_801142CC`) | data | `Stg_install_object_tables`, `src/ovl/st1d/stage_entry_and_path_actor.c:25`, installs the pool dispatch table in scratchpad slot 0x64; main indexes it in src/main/game_states.c:1162. |
| `st1d 0x8011430C` | `Subcity_pool_C0_handlers` (was `D_8011430C`) | data | `Stg_install_object_tables`, `src/ovl/st1d/stage_entry_and_path_actor.c:26`, installs the pool dispatch table in scratchpad slot 0x68; main indexes it in src/main/game_states.c:1193. |
| `st1d 0x80114474` | `Subcity_entry_backdrop_layers` (was `D_80114474`) | data | `Stg_entry_setup`, `src/ovl/st1d/stage_entry_and_path_actor.c:54`, passes the current entry’s layer list to Backdrop_load_layers. |
| `st1d 0x80114798` | `Subcity_entry_spawn_lists` (was `D_80114798`) | data | `Stg_entry_setup`, `src/ovl/st1d/stage_entry_and_path_actor.c:72`, passes the selected spawn list to func_8002EA50 (src/main/model_tables.c:947). |
| `st1d 0x80114960` | `Subcity_environment_blocks` (was `D_80114960`) | data | `Stg_entry_setup`, `src/ovl/st1d/stage_entry_and_path_actor.c:74`, selects an eight-byte environment block and a forty-byte entry record for Scene_apply_environment. |
| `st1d 0x801149E0` | `Subcity_entry_environment_block_indices` (was `D_801149E0`) | data | `Stg_entry_setup`, `src/ovl/st1d/stage_entry_and_path_actor.c:74`, selects an eight-byte environment block and a forty-byte entry record for Scene_apply_environment. |
| `st1d 0x80114870` | `Subcity_entry_environment_records` (was `D_80114870`) | data | `Stg_entry_setup`, `src/ovl/st1d/stage_entry_and_path_actor.c:74`, selects an eight-byte environment block and a forty-byte entry record for Scene_apply_environment. |
| `st1d 0x80114A28` | `Subcity_area_handler_rows` (was `D_80114A28`) | data | `Stg_area_row_handler_run`, `src/ovl/st1d/stage_entry_and_path_actor.c:92`, selects a handler row by scene, then an entry by area. |
| `st1d 0x80114A68` | `St1d_actor_and_child_handlers` (was `D_80114A68`) | data | `St1d_actor_and_child_run`, `src/ovl/st1d/stage_entry_and_path_actor.c:174`, calls the indexed handler; linked slots [0] St1d_init_actor_and_child, [1] St1d_step_damage_dispatch. |
| `st1d 0x80114A74` | `Subcity_damage_phase_handlers` (was `D_80114A74`) | data | `St1d_step_damage_dispatch`, `src/ovl/st1d/stage_entry_and_path_actor.c:317`, calls the indexed handler; linked slots [0] Stg_path_step_population_gate, [1] Stg_dispatch_f0B_handler. |
| `st1d 0x80114AA8` | `Subcity_path_motion_handlers` (was `D_80114AA8`) | data | `Stg_path_step_population_gate`, `src/ovl/st1d/stage_entry_and_path_actor.c:419`, calls the indexed handler; linked slots [0] Stg_path_step_by_position, [1] Stg_path_step_by_angle. |
| `st1d 0x80114BB4` | `Subcity_linked_actor_modes` (was `D_80114BB4`) | data | `Stg_obj_links_step_head_track`, `src/ovl/st1d/linked_obj.c:47`, calls the indexed handler; linked slots [0] Stg_obj_links_idle_wait, [1] Stg_walk_chase_player. |
| `st1d 0x80114C08` | `Subcity_wandering_actor_states` (was `D_80114C08`) | data | `Stg_actor_frame_update`, `src/ovl/st1d/linked_obj.c:1159`, calls the indexed handler; linked slots [0] Stg_actor_setup, [1] Stg_actor_mode_update. |
| `st1d 0x80114C14` | `Subcity_wandering_actor_modes` (was `D_80114C14`) | data | `Stg_actor_mode_update`, `src/ovl/st1d/linked_obj.c:1257`, calls the indexed handler; linked slots [0] Stg_actor_wait_or_wake, [1] Stg_actor_turn_to_player. |
| `st1d 0x80114C7C` | `Subcity_actor_with_children_handlers` (was `D_80114C7C`) | data | `Stg_actor_with_children_frame`, `src/ovl/st1d/patrol_actors.c:784`, calls the indexed handler; linked slots [0] Stg_init_actor_with_children, [1] Stg_actor_with_children_step. |
| `st1d 0x80114C88` | `Subcity_actor_with_children_modes` (was `D_80114C88`) | data | `Stg_actor_with_children_step`, `src/ovl/st1d/patrol_actors.c:961`, calls the indexed handler; linked slots [0] Stg_actor_with_children_turn_in_place, [1] Stg_actor_with_children_defeat. |
| `st1d 0x80114CB0` | `Subcity_variant_actor_states` (was `D_80114CB0`) | data | `Stg_actor_variant_run`, `src/ovl/st1d/patrol_actors.c:1169`, calls the indexed handler; linked slots [0] Stg_actor_variant_init, [1] Stg_actor_variant_step. |
| `st1d 0x80114CC0` | `Subcity_variant_actor_modes` (was `D_80114CC0`) | data | `Stg_actor_variant_step`, `src/ovl/st1d/patrol_actors.c:1418`, calls the indexed handler; linked slots [0] Stg_actor_patrol_step, [1] Stg_state_tint_step_alt. |
| `st1d 0x80114CE4` | `Subcity_actor_patrol_handlers` (was `D_80114CE4`) | data | `Stg_actor_patrol_step`, `src/ovl/st1d/patrol_actors.c:1505`, calls the indexed handler; linked slots [0] Stg_actor_patrol_walk, [1] Stg_actor_reaction_turn_quarter. |
| `st1d 0x80114D00` | `Subcity_approach_states` (was `D_80114D00`) | data | `Stg_state_tint_step_alt`, `src/ovl/st1d/patrol_actors.c:1711`, calls the indexed handler; linked slots [0] Stg_actor_approach_start, [1] Stg_actor_approach_aim. |
| `st1d 0x80114D14` | `Subcity_close_range_states` (was `D_80114D14`) | data | `Stg_dispatch_state`, `src/ovl/st1d/patrol_actors.c:1903`, calls the indexed handler; linked slots [0] Stg_actor_close_face_player, [1] Stg_actor_close_wait_event. |
| `st1d 0x80114D30` | `Subcity_actor_hop_handlers` (was `D_80114D30`) | data | `Stg_actor_hop_step`, `src/ovl/st1d/patrol_actors.c:2078`, calls the indexed handler; linked slots [0] Stg_actor_hop_start, [1] Stg_actor_hop_airborne. |
| `st1d 0x80114D3C` | `Subcity_actor_reaction_handlers` (was `D_80114D3C`) | data | `Stg_actor_reaction_step`, `src/ovl/st1d/gunner_and_patrol.c:138`, calls the indexed handler; linked slots [0] Stg_actor_reaction_begin, [1] Stg_actor_reaction_turn_hold_tint. |
| `st1d 0x80114D50` | `Subcity_linked_part_handlers` (was `D_80114D50`) | data | `Stg_linked_part_run`, `src/ovl/st1d/gunner_and_patrol.c:293`, calls the indexed handler; linked slots [0] Stg_linked_part_init, [1] Stg_step_linked_part_damage. |
| `st1d 0x80114D5C` | `Subcity_linked_part_mode_handlers` (was `D_80114D5C`) | data | `Stg_step_linked_part_damage`, `src/ovl/st1d/gunner_and_patrol.c:460`, calls the indexed handler; linked slots [0] Subcity_select_actor_clip_from_flags, [1] Stg_dispatch_state_b. |
| `st1d 0x80114D68` | `Subcity_linked_part_clip_handlers` (was `D_80114D68`) | data | `Stg_dispatch_state_b`, `src/ovl/st1d/gunner_and_patrol.c:554`, calls the indexed handler; linked slots [0] Subcity_start_actor_clip_5_unless_f0E_bit_2, [1] Subcity_wait_actor_fa7_then_mode_0. |
| `st1d 0x80114DC0` | `Subcity_gunner_handlers` (was `D_80114DC0`) | data | `Stg_gunner_run`, `src/ovl/st1d/gunner_and_patrol.c:633`, calls the indexed handler; linked slots [0] Stg_init_actor_record, [1] Stg_gunner_update. |
| `st1d 0x80114DCC` | `Subcity_gunner_mode_handlers` (was `D_80114DCC`) | data | `Stg_gunner_update`, `src/ovl/st1d/gunner_and_patrol.c:790`, calls the indexed handler; linked slots [0] Stg_gunner_wander, [1] Stg_gunner_turn_home. |
| `st1d 0x80114DE4` | `Subcity_gunner_attack_handlers` (was `D_80114DE4`) | data | `Stg_gunner_attack_step`, `src/ovl/st1d/gunner_and_patrol.c:925`, calls the indexed handler; linked slots [0] Stg_gunner_pick_attack, [1] Stg_gunner_pick_attack_no_volley. |
| `st1d 0x80114E2C` | `Subcity_object_with_children_handlers` (was `D_80114E2C`) | data | `Stg_object_with_children_run`, `src/ovl/st1d/gunner_and_patrol.c:1330`, calls the indexed handler; linked slots [0] Stg_init_object_with_children, [1] Stg_object_with_children_step. |
| `st1d 0x80114E44` | `Subcity_alt_variant_handlers` (was `D_80114E44`) | data | `Stg_actor_variant_run_alt`, `src/ovl/st1d/gunner_and_patrol.c:1456`, calls the indexed handler; linked slots [0] Stg_actor_variant_init_alt, [1] Stg_actor_variant_step_alt. |
| `st1d 0x80114E54` | `Subcity_alt_variant_mode_handlers` (was `D_80114E54`) | data | `Stg_actor_variant_step_alt`, `src/ovl/st1d/gunner_and_patrol.c:1714`, calls the indexed handler; linked slots [0] Stg_actor_patrol_step_alt, [1] Stg_state_tint_step. |
| `st1d 0x80114E78` | `Subcity_alt_patrol_states` (was `D_80114E78`) | data | `Stg_actor_patrol_step_alt`, `src/ovl/st1d/gunner_and_patrol.c:1803`, calls the indexed handler; linked slots [0] Stg_actor_patrol_walk_alt, [1] Stg_actor_reaction_turn_quarter_alt. |
| `st1d 0x80114E94` | `Subcity_alt_approach_states` (was `D_80114E94`) | data | `Stg_state_tint_step`, `src/ovl/st1d/gunner_and_patrol.c:2015`, calls the indexed handler; linked slots [0] Stg_actor_approach_start_alt, [1] St1d_actor_turn_to_player_then_run. |
| `st1d 0x80114EA8` | `Subcity_alt_close_range_states` (was `D_80114EA8`) | data | `Stg_dispatch_state_c`, `src/ovl/st1d/gunner_and_patrol.c:2238`, calls the indexed handler; linked slots [0] Stg_actor_close_face_player_alt, [1] Stg_actor_close_wait_event_b. |
| `st1d 0x80114EC4` | `Subcity_alt_hop_states` (was `D_80114EC4`) | data | `Stg_actor_hop_step_alt`, `src/ovl/st1d/gunner_and_patrol.c:2427`, calls the indexed handler; linked slots [0] St1d_actor_hop_launch_on_fa6, [1] Stg_actor_hop_airborne_b. |
| `st1d 0x80114EFC` | `Subcity_sprite_drop_handlers` (was `D_80114EFC`) | data | `Stg_sprite_drop_run`, `src/ovl/st1d/enemy_shots.c:299`, calls the indexed handler; linked slots [0] Stg_sprite_drop_init, [1] Stg_sprite_drop_step. |
| `st1d 0x80114F24` | `St1d_watch_handlers` (was `D_80114F24`) | data | `St1d_dispatch_watch`, `src/ovl/st1d/enemy_shots.c:718`, calls the indexed handler; linked slots [0] Stg_watch_init, [1] Stg_watch_update. |
| `st1d 0x80115000` | `Subcity_key_door_handlers` (was `D_80115000`) | data | `Subcity_step_spawn_nodes_or_facing_tint`, `src/ovl/st1d/key_door.c:459`, calls the indexed handler; linked slots [0] Subcity_init_key_door, [1] Subcity_step_key_door. |
| `st1d 0x801152A0` | `St1d_sprite_fx_handlers` (was `D_801152A0`) | data | `St1d_dispatch_sprite_fx`, `src/ovl/st1d/key_door.c:794`, calls the indexed handler; linked slots [0] Stg_sprite_fx_init, [1] Stg_sprite_fx_fade_grow. |
| `st1d 0x8011557C` | `Subcity_anim_handlers` (was `D_8011557C`) | data | `Stg_anim_run`, `src/ovl/st1d/key_door.c:976`, calls the indexed handler; linked slots [0] Stg_anim_start, [1] Stg_anim_update. |
| `st1d 0x8011546C` | `Subcity_anim_scripts` (was `D_8011546C`) | data | `Stg_anim_start`, `src/ovl/st1d/key_door.c:987`, selects anim scripts by script ID (same record indexing as st02). |
| `st1d 0x801154D8` | `Subcity_anim_palette_bases` (was `D_801154D8`) | data | `Stg_anim_palette_step`, `src/ovl/st1d/key_door.c:1024`, selects anim palette bases by script ID (same record indexing as st02). |
| `st1d 0x801154DC` | `Subcity_anim_palette_fades` (was `D_801154DC`) | data | `Stg_anim_palette_step`, `src/ovl/st1d/key_door.c:1025`, selects anim palette fades by script ID (same record indexing as st02). |
| `st1d 0x801154DA` | `Subcity_anim_palette_counts` (was `D_801154DA`) | data | `Stg_anim_palette_step`, `src/ovl/st1d/key_door.c:1026`, selects anim palette counts by script ID (same record indexing as st02). |
| `st1d 0x80115584` | `Subcity_street_controller_states` (was `D_80115584`) | data | `St1d_dispatch_subtype`, `src/ovl/st1d/key_door.c:1083`, calls the indexed handler; linked slots [0] Stg_dispatch_subtype, [1] St1d_defer_record_24_free_2B90. |
| `st1d 0x8011558C` | `Subcity_street_controller_kinds` (was `D_8011558C`) | data | `Stg_dispatch_subtype`, `src/ovl/st1d/key_door.c:1089`, calls the indexed handler; linked slots [0] Subcity_step_street_messages, [1] Subcity_step_key_count. |
| `st1d 0x801155C4` | `Subcity_actor_slot_handlers` (was `D_801155C4`) | data | `Stg_actor_slot_run`, `src/ovl/st1d/street_messages.c:163`, calls the indexed handler; linked slots [0] Stg_interactive_object_state, [1] Stg_interactive_object_run. |
| `st1d 0x801155CC` | `Subcity_interactive_actor_states` (was `D_801155CC`) | data | `Stg_interactive_object_run`, `src/ovl/st1d/interactive_object.c:170`, calls the indexed handler; linked slots [0] Stg_interactive_object_talk, [1] Stg_interactive_object_countdown. |
| `st1d 0x80114080` | `Subcity_pool_20_kind_02_subhandlers` (was `D_80114080`) | data | `Stg_install_object_tables`, `src/ovl/st1d/stage_entry_and_path_actor.c:22`, installs the pool 20 table; row at kind 02, subkind 0, points to Stg_obj_links_update; Actor_step_pool_20 performs both lookups. |
| `st1d 0x80114084` | `Subcity_pool_20_kind_03_subhandlers` (was `D_80114084`) | data | `Stg_install_object_tables`, `src/ovl/st1d/stage_entry_and_path_actor.c:22`, installs the pool 20 table; row at kind 03, subkind 0, points to Stg_actor_frame_update; Actor_step_pool_20 performs both lookups. |
| `st1d 0x80114088` | `Subcity_pool_20_kind_0E_subhandlers` (was `D_80114088`) | data | `Stg_install_object_tables`, `src/ovl/st1d/stage_entry_and_path_actor.c:22`, installs the pool 20 table; row at kind 0E, subkind 0, points to Stg_actor_with_children_frame; Actor_step_pool_20 performs both lookups. |
| `st1d 0x8011408C` | `Subcity_pool_20_kind_35_subhandlers` (was `D_8011408C`) | data | `Stg_install_object_tables`, `src/ovl/st1d/stage_entry_and_path_actor.c:22`, installs the pool 20 table; row at kind 35, subkind 0, points to Stg_actor_slot_run; Actor_step_pool_20 performs both lookups. |
| `st1d 0x80114090` | `Subcity_pool_20_kind_37_subhandlers` (was `D_80114090`) | data | `Stg_install_object_tables`, `src/ovl/st1d/stage_entry_and_path_actor.c:22`, installs the pool 20 table; row at kind 37, subkind 0, points to Stg_actor_variant_run; Actor_step_pool_20 performs both lookups. |
| `st1d 0x80114094` | `Subcity_pool_20_kind_48_subhandlers` (was `D_80114094`) | data | `Stg_install_object_tables`, `src/ovl/st1d/stage_entry_and_path_actor.c:22`, installs the pool 20 table; row at kind 48, subkind 0, points to Stg_linked_part_run; Actor_step_pool_20 performs both lookups. |
| `st1d 0x80114098` | `Subcity_pool_20_kind_57_subhandlers` (was `D_80114098`) | data | `Stg_install_object_tables`, `src/ovl/st1d/stage_entry_and_path_actor.c:22`, installs the pool 20 table; row at kind 57, subkind 0, points to Stg_gunner_run; Actor_step_pool_20 performs both lookups. |
| `st1d 0x8011409C` | `Subcity_pool_20_kind_59_subhandlers` (was `D_8011409C`) | data | `Stg_install_object_tables`, `src/ovl/st1d/stage_entry_and_path_actor.c:22`, installs the pool 20 table; row at kind 59, subkind 0, points to Stg_object_with_children_run; Actor_step_pool_20 performs both lookups. |
| `st1d 0x801140A0` | `Subcity_pool_20_kind_67_subhandlers` (was `D_801140A0`) | data | `Stg_install_object_tables`, `src/ovl/st1d/stage_entry_and_path_actor.c:22`, installs the pool 20 table; row at kind 67, subkind 0, points to Stg_actor_variant_run_alt; Actor_step_pool_20 performs both lookups. |
| `st1d 0x8011407C` | `Subcity_pool_40_kind_14_subhandlers` (was `D_8011407C`) | data | `Stg_install_object_tables`, `src/ovl/st1d/stage_entry_and_path_actor.c:23`, installs the pool 40 table; row at kind 14, subkind 0, points to St1d_actor_and_child_run; Actor_step_pool_40 performs both lookups. |
| `st1d 0x80114AB8` | `Subcity_path_row_kinds` (was `D_80114AB8`) | data | `Stg_path_step_by_position`, `src/ovl/st1d/stage_entry_and_path_actor.c:466`, branches on the kind byte of the ten-byte path row. |
| `st1d 0x80114AB2` | `Subcity_path_row_z` (was `D_80114AB2`) | data | `Stg_path_step_by_position`, `src/ovl/st1d/stage_entry_and_path_actor.c:468`, compares the current position component to the corresponding halfword in the ten-byte path row. |
| `st1d 0x80114AB0` | `Subcity_path_row_x` (was `D_80114AB0`) | data | `Stg_path_step_by_position`, `src/ovl/st1d/stage_entry_and_path_actor.c:489`, compares the current position component to the corresponding halfword in the ten-byte path row. |
| `st1d 0x8011A698` | `Subcity_child_step_saved_position` (was `D_8011A698`) | data | `Stg_obj_links_update`, `src/ovl/st1d/stage_entry_and_path_actor.c:1495`, saves and restores the integer position while placing the two children. |
| `st1d 0x8011A6A0` | `Subcity_child_step_saved_fixed_position` (was `D_8011A6A0`) | data | `Stg_obj_links_update`, `src/ovl/st1d/stage_entry_and_path_actor.c:1496`, saves and restores the fixed-point position while placing the two children. |
| `st1d 0x80114BFC` | `Subcity_branch_heading_offsets` (was `D_80114BFC`) | data | `Stg_branch_pick_weighted`, `src/ovl/st1d/linked_obj.c:1072`, adds the chosen offset to the actor heading. |
| `st1d 0x80114C70` | `Subcity_turn_choice_weights` (was `D_80114C70`) | data | `Stg_turn_pick_weighted`, `src/ovl/st1d/patrol_actors.c:623`, accumulates weights to select a turn. |
| `st1d 0x8011A6B0` | `Subcity_link_step_saved_position` (was `D_8011A6B0`) | data | `Stg_actor_with_children_frame`, `src/ovl/st1d/patrol_actors.c:810`, saves and restores the integer position while updating the two linked objects. |
| `st1d 0x8011A6B8` | `Subcity_link_step_saved_fixed_position` (was `D_8011A6B8`) | data | `Stg_actor_with_children_frame`, `src/ovl/st1d/patrol_actors.c:811`, saves and restores the fixed-point position while updating the two linked objects. |
| `st1d 0x80114DF0` | `Subcity_gunner_burst_point_indices` (was `D_80114DF0`) | data | `Stg_gunner_defeat_bursts`, `src/ovl/st1d/gunner_and_patrol.c:1215`, selects the burst point using the animation marker. |
| `st1d 0x80114DF1` | `Subcity_gunner_burst_effect_parameters` (was `D_80114DF1`) | data | `Stg_gunner_defeat_bursts`, `src/ovl/st1d/gunner_and_patrol.c:1221`, writes the paired byte to the spawned burst effect. |
| `st1d 0x80114E00` | `Subcity_burst_heading_offsets` (was `D_80114E00`) | data | `Stg_gunner_fire_shot`, `src/ovl/st1d/gunner_and_patrol.c:1288`, adds the indexed offset to the heading before its sine and cosine lookups. |
| `st1d 0x8011A6D9` | `Subcity_watch_first_spawn_id` (was `D_8011A6D9`) | data | `Stg_watch_init`, `src/ovl/st1d/key_door.c:40`, sets the first object code to 0xFF to terminate an empty list. |
| `st1d 0x8011A6D8` | `Subcity_watch_spawn_pairs` (was `D_8011A6D8`) | data | `Stg_watch_update`, `src/ovl/st1d/key_door.c:98`, stores and walks pairs of target index and spawned object ID. |
| `st1d 0x80114FD0` | `Subcity_spawn_maps` (was `D_80114FD0`) | data | `Stg_spawn_pass`, `src/ovl/st1d/key_door.c:388`, matches stage and entry before selecting the spawn rows. |
| `st1d 0x80114FF0` | `Subcity_spawn_turn_offsets` (was `D_80114FF0`) | data | `Stg_spawn_pass`, `src/ovl/st1d/key_door.c:421`, adds the quarter-turn-specific X and Z offsets to the spawned position. |
| `st1d 0x80115258` | `Subcity_reentry_x` (was `D_80115258`) | data | `Subcity_request_area_reentry`, `src/ovl/st1d/key_door.c:633`, copies the row field into the stage request x component (src/main/collide_moji_hud.c:58-64 and game_envelope.c:93). |
| `st1d 0x8011525A` | `Subcity_reentry_y` (was `D_8011525A`) | data | `Subcity_request_area_reentry`, `src/ovl/st1d/key_door.c:634`, copies the row field into the stage request y component (src/main/collide_moji_hud.c:58-64 and game_envelope.c:93). |
| `st1d 0x8011525C` | `Subcity_reentry_z` (was `D_8011525C`) | data | `Subcity_request_area_reentry`, `src/ovl/st1d/key_door.c:635`, copies the row field into the stage request z component (src/main/collide_moji_hud.c:58-64 and game_envelope.c:93). |
| `st1d 0x8011525E` | `Subcity_reentry_angle` (was `D_8011525E`) | data | `Subcity_request_area_reentry`, `src/ovl/st1d/key_door.c:636`, copies the row field into the stage request angle component (src/main/collide_moji_hud.c:58-64 and game_envelope.c:93). |
| `st1d 0x80115260` | `Subcity_reentry_entry` (was `D_80115260`) | data | `Subcity_request_area_reentry`, `src/ovl/st1d/key_door.c:637`, copies the row field into the stage request entry component (src/main/collide_moji_hud.c:58-64 and game_envelope.c:93). |
| `st1d 0x80115220` | `Subcity_node_spawn_maps` (was `D_80115220`) | data | `Stg_spawn_pass_nodes`, `src/ovl/st1d/key_door.c:690`, matches stage and entry to select the two node-spawn row groups. |
| `st1d 0x8011A758` | `Subcity_spawn_node_key` (was `D_8011A758`) | data | `Stg_spawn_pass_nodes`, `src/ovl/st1d/key_door.c:707`, publishes the tile node key and compares the spawn group keys against it. |
| `st1d 0x801155A0` | `Subcity_street_message_flags` (was `D_801155A0`) | data | `Subcity_step_street_messages`, `src/ovl/st1d/street_messages.c:25`, tests the entry flag in both street-message and key-count states. |
| `st1d 0x801155AC` | `Subcity_key_count_flags` (was `D_801155AC`) | data | `Subcity_step_key_count`, `src/ovl/st1d/street_messages.c:102`, counts how many of the three flags are set. |
| `st1d 0x801155B8` | `Subcity_fade_trigger_flags` (was `D_801155B8`) | data | `Subcity_step_street_sequence_fade`, `src/ovl/st1d/street_messages.c:126`, tests the entry flag before starting the fade. |
| `st1d 0x80114B50` | `Subcity_linked_actor_effect_point_offsets` (was `D_80114B50`) | data | `St1d_step_burst_then_fade`, `src/ovl/st1d/stage_entry_and_path_actor.c:1383`, takes the actor point index and adds the row offset when spawning the effect. |
| `st1d 0x80114BF8` | `Subcity_child_side_offsets` (was `D_80114BF8`) | data | `Stg_obj_links_update`, `src/ovl/st1d/stage_entry_and_path_actor.c:1503`, passes the indexed side distance to func_8002FEA4 in the rotated frame (src/main/model_tables.c:1560). |
| `st1d 0x80114C4D` | `Subcity_back_hop_vertical_steps` (was `D_80114C4D`) | data | `Stg_actor_hops_back`, `src/ovl/st1d/patrol_actors.c:371`, uses the per-hop step and countdown to compute the vertical displacement. |
| `st1d 0x80114C58` | `Subcity_forward_hop_steps` (was `D_80114C58`) | data | `Stg_actor_hops_forward`, `src/ovl/st1d/patrol_actors.c:439`, installs the step table for the forward hop at speed 0x10. |
| `st1d 0x80114CA0` | `Subcity_linked_child_forward_offsets` (was `D_80114CA0`) | data | `Stg_actor_with_children_frame`, `src/ovl/st1d/patrol_actors.c:814`, passes the indexed forward distance to func_8002FEA4 in the rotated frame (src/main/model_tables.c:1560). |
| `st1d 0x80114D70` | `Subcity_timed_effect_point_offsets` (was `D_80114D70`) | data | `St1d_step_countdown_point_fx`, `src/ovl/st1d/gunner_and_patrol.c:599`, selects the actor point and copies its stored position offset. |

#### Proposals held in m7-namepass10 r1

| Address | Proposed data name | Reader and reason held |
|---|---|---|
| D_80114ED0 | Subcity_alt_reaction_states | Stg_actor_reaction_step_alt at src/ovl/st1d/enemy_shots.c:140. same address spelling in st0a (cross-overlay proposal). |
| D_80114F08 | St1d_enemy_shot_handlers | St1d_dispatch_enemy_shot at src/ovl/st1d/enemy_shots.c:466. same address spelling in st03 (cross-overlay proposal). |
| D_801140A4 | Subcity_pool_20_handler_rows | Stg_install_object_tables at src/ovl/st1d/stage_entry_and_path_actor.c:22. same address spelling in st08 (cross-overlay proposal). |
| D_80114244 | Subcity_pool_40_handler_rows | Stg_install_object_tables at src/ovl/st1d/stage_entry_and_path_actor.c:23. same address spelling in st08 (cross-overlay proposal). |
| D_80114394 | Subcity_pool_E0_handlers | Stg_install_object_tables at src/ovl/st1d/stage_entry_and_path_actor.c:27. same address spelling in st08 (cross-overlay proposal). |
| D_80114A94 | Subcity_path_link_wait_states | Stg_path_step_population_gate at src/ovl/st1d/stage_entry_and_path_actor.c:416. same address spelling in st10 (cross-overlay proposal). |
| D_80114A80 | Subcity_path_animation_handlers | Stg_dispatch_f0B_handler at src/ovl/st1d/stage_entry_and_path_actor.c:432. same address spelling in st10 (cross-overlay proposal). |
| D_80114BA0 | Subcity_linked_actor_states | Stg_obj_links_update at src/ovl/st1d/stage_entry_and_path_actor.c:1482. same address spelling in st03 (cross-overlay proposal). |
| D_80114F30 | Subcity_watch_script_rows | Stg_watch_init at src/ovl/st1d/key_door.c:36. same address spelling in st03 (cross-overlay proposal). |
| D_80113FC0 | Subcity_child_spawn_rows | Stg_init_actor_with_children at src/ovl/st1d/patrol_actors.c:889. fake preflight: src/ovl/st1d/patrol_actors.c:918: Stg_init_actor_with_children: [D17 fakematch-marker] FAKEMATCH(ps1-split) uses unregistered alias STG_SET_HALF_PAIR for PS1_SET_HALF_PAIR: `STG_SET_HALF_PAIR` -- to clear: name an allowed class in the marker (`tools/devicelint.py --rules` D17; docs/lane-rules-promotion.md, "FAKEMATCH"); a UB class keeps the function FUNCTIONAL; a ps1-split body calls only its split macros. |
| D_8011A6CC | Subcity_watch_previous_pool_20_mask | Stg_watch_update at src/ovl/st1d/key_door.c:106. same address spelling in st00 (cross-overlay proposal). |
| D_8011A6C8 | Subcity_watch_previous_pool_40_mask | Stg_watch_update at src/ovl/st1d/key_door.c:115. extent preflight: LINT src/ovl/st1d/key_door.c: line 115: `if (STG_EDGE(D_80098B20[0], Subcity_watch_previous_pool_40_mask, code[0]) != 0) {` offsets a byte view of a record (`code[CONST]`) without the `/* PS1-layout */` tag: add it to the line (or a `/* PS1-layout: ... */` comment above that names the offsets of the whole run of statements), unless the pointer is a table, a string or a buffer. |
| D_8011A6D0 | Subcity_watch_previous_pool_60_mask | Stg_watch_update at src/ovl/st1d/key_door.c:124. extent preflight: LINT src/ovl/st1d/key_door.c: line 124: `if (STG_EDGE(D_800987CC, Subcity_watch_previous_pool_60_mask, code[0]) != 0) {` offsets a byte view of a record (`code[CONST]`) without the `/* PS1-layout */` tag: add it to the line (or a `/* PS1-layout: ... */` comment above that names the offsets of the whole run of statements), unless the pointer is a table, a string or a buffer. |
| D_8011A6D4 | Subcity_watch_previous_pool_E0_mask | Stg_watch_update at src/ovl/st1d/key_door.c:133. extent preflight: LINT src/ovl/st1d/key_door.c: line 133: `if (STG_EDGE(D_800989CC, Subcity_watch_previous_pool_E0_mask, code[0]) != 0) {` offsets a byte view of a record (`code[CONST]`) without the `/* PS1-layout */` tag: add it to the line (or a `/* PS1-layout: ... */` comment above that names the offsets of the whole run of statements), unless the pointer is a table, a string or a buffer. |
| D_80114C64 | Subcity_short_forward_hop_steps | Stg_actor_hops_forward at src/ovl/st1d/patrol_actors.c:432. same address spelling in st14 (cross-overlay proposal). |

### m7-namepass15 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1d 0x80114C08` | `St1d_actor_frame_handlers` (was `Subcity_wandering_actor_states`) | data | Family copy (m7-namepass15 r1): one stem per stage-shared role; kept stem `actor_frame_handlers` from `St00_actor_frame_handlers` (docs/naming/st00.md:927); stem choice: namepass11 st00..st05; evidence: slots. Old row: docs/naming/st1d.md:337. |
| `st1d 0x80114DE4` | `St1d_gunner_attack_pickers` (was `Subcity_gunner_attack_handlers`) | data | Family copy (m7-namepass15 r1): one stem per stage-shared role; kept stem `gunner_attack_pickers` from `St1a_gunner_attack_pickers` (docs/naming/st1a.md:969); stem choice: tie: gunner_attack_pickers/gunner_attack_handlers; evidence: slots. Old row: docs/naming/st1d.md:353. |
| `st1d 0x801154DC` | `St1d_anim_palette_fades` (was `Subcity_anim_palette_fades`) | data | Family copy (m7-namepass15 r1): one stem per stage-shared role; kept stem `anim_palette_fades` from `St15_anim_palette_fades` (docs/naming/st15.md:166); stem choice: ; evidence: same reader `Stg_anim_palette_step`, identical bytes. Old row: docs/naming/st1d.md:368. |
| `st1d 0x801155C4` | `St1d_actor_slot_handlers` (was `Subcity_actor_slot_handlers`) | data | Family copy (m7-namepass15 r1): one stem per stage-shared role; kept stem `actor_slot_handlers` from `St00_actor_slot_handlers` (docs/naming/st00.md:935); stem choice: namepass11 st00..st05; evidence: slots. Old row: docs/naming/st1d.md:372. |
| `st1d 0x8011546C` | `St1d_anim_scripts` (was `Subcity_anim_scripts`) | data | Family copy (m7-namepass15 r1): one stem per stage-shared role; kept stem `anim_scripts` from `St14_anim_scripts` (docs/naming/st14.md:470); stem choice: namepass11 st00..st05; evidence: same role-specific reader `Stg_anim_start`; contents differ per unit. Old row: docs/naming/st1d.md:366. |
| `st1d 0x8011557C` | `St1d_anim_handlers` (was `Subcity_anim_handlers`) | data | Family copy (m7-namepass15 r1): one stem per stage-shared role; kept stem `anim_handlers` from `St00_anim_handlers` (docs/naming/st00.md:982); stem choice: namepass11 st00..st05; evidence: slots. Old row: docs/naming/st1d.md:365. |
| `st1d 0x80114A28` | `St1d_area_handler_rows` (was `Subcity_area_handler_rows`) | data | Family copy (m7-namepass15 r1): one stem per stage-shared role; kept stem `area_handler_rows` from `St14_area_handler_rows` (docs/naming/st14.md:469); stem choice: one stem; evidence: same role-specific reader `Stg_area_row_handler_run`; contents differ per unit. Old row: docs/naming/st1d.md:332. |
| `st1d 0x80114EFC` | `St1d_sprite_drop_states` (was `Subcity_sprite_drop_handlers`) | data | Family copy (m7-namepass15 r1): one stem per stage-shared role; kept stem `sprite_drop_states` from `St17_sprite_drop_states` (docs/naming/st17.md:574); stem choice: most units; evidence: slots. Old row: docs/naming/st1d.md:361. |
| `st1d 0x8011A6D8` | `St1d_watch_spawn_pairs` (was `Subcity_watch_spawn_pairs`) | data | Family copy (m7-namepass15 r1) of `watch_spawn_pairs`: one stem per stage-shared role; stem source `Subcity_watch_spawn_pairs` (docs/naming/st1d.md:397 at BASE); stem choice: one stem; evidence: same role-specific reader `Stg_watch_spawn_list`, identical bytes; overlay data names carry `St<NN>_` (docs/naming.md, line 37). Old row: docs/naming/st1d.md:397. |
| `st1d 0x801155CC` | `St1d_interactive_object_handlers` (was `Subcity_interactive_actor_states`) | data | Family copy (m7-namepass15 r1): one stem per stage-shared role; kept stem `interactive_object_handlers` from `St00_interactive_object_handlers` (docs/naming/st00.md:936); stem choice: namepass11 st00..st05; evidence: slots. Old row: docs/naming/st1d.md:373. |
| `st1d 0x80114D00` | `St1d_approach_states` (was `Subcity_approach_states`) | data | Family copy (m7-namepass15 r1): one stem per stage-shared role; kept stem `approach_states` from `St14_approach_states` (docs/naming/st14.md:441); stem choice: one stem; evidence: slots. Old row: docs/naming/st1d.md:344. |
| `st1d 0x80114F08` | `St1d_enemy_shot_handlers` (was `D_80114F08`) | data | Family copy (m7-namepass15 r1): one stem per stage-shared role; kept stem `enemy_shot_handlers` from `St09_enemy_shot_handlers` (docs/naming/st09.md:601); stem choice: most units; evidence: slots. Old row: none (was an address name). |
| `st1d 0x80114C70` | `St1d_turn_choice_weights` (was `Subcity_turn_choice_weights`) | data | Family copy (m7-namepass15 r1) of `turn_choice_weights`: one stem per stage-shared role; stem source `Subcity_turn_choice_weights` (docs/naming/st1d.md:390 at BASE); stem choice: one stem; evidence: same role-specific reader `Stg_turn_pick_weighted`, identical bytes; overlay data names carry `St<NN>_` (docs/naming.md, line 37). Old row: docs/naming/st1d.md:390. |
| `st1d 0x80114C14` | `St1d_actor_mode_handlers` (was `Subcity_wandering_actor_modes`) | data | Family copy (m7-namepass15 r1): one stem per stage-shared role; kept stem `actor_mode_handlers` from `St00_actor_mode_handlers` (docs/naming/st00.md:928); stem choice: namepass11 st00..st05; evidence: slots. Old row: docs/naming/st1d.md:338. |
| `st1d 0x80114CB0` | `Subcity_variant_actor_states` (kept) | data | Not a family copy of `St14_variant_actor_states` (m7-namepass15fix1 r1 census, same rule as review m7-namepass15 r1 P2 #1/#2): slot 2 of this four-entry table is `Stg_actor_variant_release`, while st09 and st14 have their own `St<NN>_defer_record_3C0_free_*` there (slots 0, 1, 3 match by name: `Stg_actor_variant_init`, `Stg_actor_variant_step`, `Stg_actor_variant_wait_player_near`). The m7-namepass15 rename to `St1d_variant_actor_states` is reverted to the previous spelling; joining the two slot-2 spellings needs its own role evidence. |
| `st1d 0x80114CE4` | `Subcity_actor_patrol_handlers` (kept; was briefly `St1d_actor_patrol_handlers`) | data | Not a family copy (m7-namepass15fix1 r1, review m7-namepass15 r1 P2 #2): slot 6 of this seven-entry table is `Stg_chase_player_timed_b`, while st09, st0e, st13 and st14 have `Stg_chase_player_timed` there (slots 0-5 match by name). The m7-namepass15 rename is reverted to the previous spelling (row docs/naming/st1d.md:343); unifying the two chase handlers would need its own role evidence. |
| `st1d 0x80114D14` | `St1d_close_range_states` (was `Subcity_close_range_states`) | data | Family copy (m7-namepass15 r1): one stem per stage-shared role; kept stem `close_range_states` from `St14_close_range_states` (docs/naming/st14.md:442); stem choice: one stem; evidence: slots. Old row: docs/naming/st1d.md:345. |
| `st1d 0x80114D30` | `St1d_actor_hop_handlers` (was `Subcity_actor_hop_handlers`) | data | Family copy (m7-namepass15 r1) of `actor_hop_handlers`: one stem per stage-shared role; stem source `Subcity_actor_hop_handlers` (docs/naming/st1d.md:346 at BASE); stem choice: tie: hop_states/actor_hop_handlers; evidence: same slot handlers; overlay data names carry `St<NN>_` (docs/naming.md, line 37). Old row: docs/naming/st1d.md:346. |
| `st1d 0x80114D3C` | `St1d_actor_reaction_handlers` (was `Subcity_actor_reaction_handlers`) | data | Family copy (m7-namepass15 r1) of `actor_reaction_handlers`: one stem per stage-shared role; stem source `Subcity_actor_reaction_handlers` (docs/naming/st1d.md:347 at BASE); stem choice: tie: reaction_states/actor_reaction_handlers; evidence: same slot handlers; overlay data names carry `St<NN>_` (docs/naming.md, line 37). Old row: docs/naming/st1d.md:347. |
| `st1d 0x80114BB4` | `St1d_linked_actor_modes` (was `Subcity_linked_actor_modes`) | data | Family copy (m7-namepass15 r1) of `linked_actor_modes`: one stem per stage-shared role; stem source `Subcity_linked_actor_modes` (docs/naming/st1d.md:336 at BASE); stem choice: one stem; evidence: same slot handlers; overlay data names carry `St<NN>_` (docs/naming.md, line 37). Old row: docs/naming/st1d.md:336. |
| `st1d 0x80114BFC` | `St1d_branch_heading_offsets` (was `Subcity_branch_heading_offsets`) | data | Family copy (m7-namepass15 r1) of `branch_heading_offsets`: one stem per stage-shared role; stem source `Subcity_branch_heading_offsets` (docs/naming/st1d.md:389 at BASE); stem choice: one stem; evidence: same role-specific reader `Stg_branch_pick_weighted`, identical bytes; overlay data names carry `St<NN>_` (docs/naming.md, line 37). Old row: docs/naming/st1d.md:389. |
| `st1d 0x80114C7C` | `St1d_actor_with_children_handlers` (was `Subcity_actor_with_children_handlers`) | data | Family copy (m7-namepass15 r1) of `actor_with_children_handlers`: one stem per stage-shared role; stem source `Subcity_actor_with_children_handlers` (docs/naming/st1d.md:339 at BASE); stem choice: one stem; evidence: same slot handlers; overlay data names carry `St<NN>_` (docs/naming.md, line 37). Old row: docs/naming/st1d.md:339. |
| `st1d 0x80114C88` | `St1d_actor_with_children_modes` (was `Subcity_actor_with_children_modes`) | data | Family copy (m7-namepass15 r1) of `actor_with_children_modes`: one stem per stage-shared role; stem source `Subcity_actor_with_children_modes` (docs/naming/st1d.md:340 at BASE); stem choice: one stem; evidence: same slot handlers; overlay data names carry `St<NN>_` (docs/naming.md, line 37). Old row: docs/naming/st1d.md:340. |
| `st1d 0x80114DF0` | `St1d_gunner_burst_point_indices` (was `Subcity_gunner_burst_point_indices`) | data | Family copy (m7-namepass15 r1) of `gunner_burst_point_indices`: one stem per stage-shared role; stem source `Subcity_gunner_burst_point_indices` (docs/naming/st1d.md:393 at BASE); stem choice: one stem; evidence: same role-specific reader `Stg_gunner_defeat_bursts`, identical bytes; overlay data names carry `St<NN>_` (docs/naming.md, line 37). Old row: docs/naming/st1d.md:393. |
| `st1d 0x80114E00` | `St1d_burst_heading_offsets` (was `Subcity_burst_heading_offsets`) | data | Family copy (m7-namepass15 r1) of `burst_heading_offsets`: one stem per stage-shared role; stem source `Subcity_burst_heading_offsets` (docs/naming/st1d.md:395 at BASE); stem choice: one stem; evidence: same role-specific reader `Stg_gunner_fire_shot`, identical bytes; overlay data names carry `St<NN>_` (docs/naming.md, line 37). Old row: docs/naming/st1d.md:395. |
| `st1d 0x80114DCC` | `St1d_gunner_mode_handlers` (was `Subcity_gunner_mode_handlers`) | data | Family copy (m7-namepass15 r1) of `gunner_mode_handlers`: one stem per stage-shared role; stem source `Subcity_gunner_mode_handlers` (docs/naming/st1d.md:352 at BASE); stem choice: tie: gunner_phases/gunner_mode_handlers; evidence: same slot handlers; overlay data names carry `St<NN>_` (docs/naming.md, line 37). Old row: docs/naming/st1d.md:352. |
| `st1d 0x80114DC0` | `St1d_gunner_handlers` (was `Subcity_gunner_handlers`) | data | Family copy (m7-namepass15 r1) of `gunner_handlers`: one stem per stage-shared role; stem source `Subcity_gunner_handlers` (docs/naming/st1d.md:351 at BASE); stem choice: tie: gunner_states/gunner_handlers; evidence: same slot handlers; overlay data names carry `St<NN>_` (docs/naming.md, line 37). Old row: docs/naming/st1d.md:351. |
| `st1d 0x801154D8` | `St1d_anim_palette_bases` (was `Subcity_anim_palette_bases`) | data | Family copy (m7-namepass15 r1) of `anim_palette_bases`: one stem per stage-shared role; stem source `Stg_anim_palette_bases` (docs/naming/st02.md:33 at BASE); stem choice: ; evidence: same reader `Stg_anim_palette_step`, identical bytes; overlay data names carry `St<NN>_` (docs/naming.md, line 37). Old row: docs/naming/st1d.md:367. |

### m7-namepass17 r1: Stg1dGrp328C (include/ovl/st1d_decls.h)

| Address | Name | Kind | Source |
|---|---|---|---|
| `Stg1dGrp328C +0x58` (record +0x380) | `player` (was `f58`) | field | `Stg_approach_player` turns toward its position (+0x14) and `Stg_dash_and_slide_attack` reads it as `PL_WORK` (`linked_obj.c`); the header already said "address of the player record". Kept: `f54` (the object `func_80031518` makes, kind 9: its role is not shown). |

### m7-namepass21 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1d 0x80114858` | `St1d_entry_scratchpad50_words` (was `D_80114858`) | data | behaviour: `Stg_entry_setup` (`src/ovl/st1d/stage_entry_and_path_actor.c:48`). Entry-indexed word copied to scratchpad 0x50; no stronger interpretation claimed. Existing pointer forms are retained. |
| `st1d 0x801140A4` | `St1d_pool_20_handler_rows` (was `D_801140A4`) | data | behaviour: `Stg_install_object_tables` (`src/ovl/st1d/stage_entry_and_path_actor.c:21`). Installed at scratchpad 0x58; read by `Actor_step_pool_20` (`src/main/game_states.c:1078`) through scratchpad 0x58. |
| `st1d 0x80114244` | `St1d_pool_40_handler_rows` (was `D_80114244`) | data | behaviour: `Stg_install_object_tables` (`src/ovl/st1d/stage_entry_and_path_actor.c:21`). Installed at scratchpad 0x5C; read by `Actor_step_pool_40` (`src/main/game_states.c:1092`) through scratchpad 0x5C. |
| `st1d 0x80114394` | `St1d_pool_E0_handlers` (was `D_80114394`) | data | behaviour: `Stg_install_object_tables` (`src/ovl/st1d/stage_entry_and_path_actor.c:21`). Installed at scratchpad 0x6C; read by `Actor_step_pool_E0` (`src/main/game_states.c:1194`) through scratchpad 0x6C. |

### m7-namepass24 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1d 0x801149F8` | `St1d_shared_area_scene_handlers` (was `D_801149F8`) | data | Reached through `St1d_area_handler_rows`[0x0], `St1d_area_handler_rows`[0x9], `St1d_area_handler_rows`[0xa] (words of that row table equal to this address in the linked image). Slots: [0] Subcity_area_0_enable_slot_0_until_flag_616, [1] Subcity_area_1_enable_slot_0_until_flag_617, [2] Subcity_area_2_enable_slot_0_until_flag_618, [3] Subcity_step_area_03_idle, [4] Subcity_step_area_04_idle, [5] Subcity_step_area_05_idle. Areas 0, 9 and 10 of `St1d_area_handler_rows` share this entry list (area-indexed row, then entry-indexed handler). |
| `st1d 0x80114A80` | `St1d_path_anim_handlers` (was `D_80114A80`) | data | Dispatch: `Stg_dispatch_f0B_handler` (`src/ovl/st1d/stage_entry_and_path_actor.c:432`) calls a slot of it through `PS1_FN`. Slots: [0] St1d_path_start_anim_by_link_byte, [1] St1d_path_wait_link_fa7_then_anim_3, [2] St1d_path_step_90_frames_then_anim_4, [3] St1d_path_wait_fa7_then_reset, [4] St1d_path_wait_fa7_then_anim_2. |
| `st1d 0x80114A94` | `St1d_path_population_state_handlers` (was `D_80114A94`) | data | Dispatch: `Stg_path_step_population_gate` (`src/ovl/st1d/stage_entry_and_path_actor.c:416`) calls a slot of it through `PS1_FN`. Slots: [0] St1d_path_start_link_wait, [1] St1d_path_wait_link_fa7_then_advance, [2] Stg_path_spawn_linked_actor, [3] Stg_link_wait_step, [4] Stg_path_step_clear_link. |
| `st1d 0x80114BA0` | `St1d_obj_links_handlers` (was `D_80114BA0`) | data | Dispatch: `Stg_obj_links_update` (`src/ovl/st1d/stage_entry_and_path_actor.c:1482`) calls a slot of it through `PS1_FN`. Slots: [0] Stg_obj_init_links, [1] Stg_obj_links_step_head_track, [2] Stg_obj_links_release, [3] 0, [4] Stg_obj_links_step_spin. |
| `st1d 0x80114ED0` | `St1d_actor_reaction_alt_handlers` (was `D_80114ED0`) | data | Dispatch: `Stg_actor_reaction_step_alt` (`src/ovl/st1d/enemy_shots.c:140`) calls a slot of it through `PS1_FN`. Slots: [0] Stg_actor_reaction_begin_alt, [1] Stg_actor_reaction_turn_hold_tint_alt, [2] Subcity_start_actor_anim_02, [3] Subcity_step_actor_choose_turn, [4] Subcity_step_actor_turn. |

### m7-namepass37 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1d 0x801001D8` | `St1d_sprite_fx_kind_3_sizes` (was `D_801001D8`) | data | Kind 3 copies these three bytes into the first stack row and reads the indexed size into +0x24. (`src/ovl/st1d/key_door.c:864`, `src/ovl/st1d/key_door.c:877`) |
| `st1d 0x801001DC` | `St1d_sprite_fx_kind_3_modes` (was `D_801001DC`) | data | Kind 3 copies these three bytes into the second stack row, then indexes that row to replace the +0x0C selector. (`src/ovl/st1d/key_door.c:865`, `src/ovl/st1d/key_door.c:878`) |
| `st1d 0x80113E10` | `St1d_entry_0_watch_targets` (was `D_80113E10`) | data | The watch records for entry 0 point here. Stg_watch_update uses a signed slot index and 24-byte stride to read the flag at +0x14. Stg_watch_spawn_list reads the same table as spawn entries. (`src/ovl/st1d/key_door.c:180`, `src/ovl/st1d/key_door.c:264`) |
| `st1d 0x80113ED0` | `St1d_entry_1_watch_targets` (was `D_80113ED0`) | data | The watch records for entry 1 point here. Stg_watch_update uses a signed slot index and 24-byte stride to read the flag at +0x14. Stg_watch_spawn_list reads the same table as spawn entries. (`src/ovl/st1d/key_door.c:180`, `src/ovl/st1d/key_door.c:264`) |
| `st1d 0x80113F90` | `St1d_entry_2_watch_targets` (was `D_80113F90`) | data | The watch records for entry 2 point here. Stg_watch_update uses a signed slot index and 24-byte stride to read the flag at +0x14. Stg_watch_spawn_list reads the same table as spawn entries. (`src/ovl/st1d/key_door.c:180`, `src/ovl/st1d/key_door.c:264`) |
| `st1d 0x80113FC0` | `St1d_child_spawn_rows` (was `D_80113FC0`) | data | The parent indexes the child-spawn records by its +0x0C byte when creating children. (`src/ovl/st1d/patrol_actors.c:889`) |
| `st1d 0x80113FFC` | `St1d_entry_0_watch_records` (was `D_80113FFC`) | data | Entry 0 in the stage 0x1D watch array selects this list. Stg_watch_update advances by 12 bytes and stops when the next record has a signed end value of −1. (`src/ovl/st1d/key_door.c:36`, `src/ovl/st1d/key_door.c:189`) |
| `st1d 0x80114020` | `St1d_entry_1_watch_records` (was `D_80114020`) | data | Entry 1 in the stage 0x1D watch array selects this list. Stg_watch_update advances by 12 bytes and stops when the next record has a signed end value of −1. (`src/ovl/st1d/key_door.c:36`, `src/ovl/st1d/key_door.c:189`) |
| `st1d 0x80114044` | `St1d_entry_2_watch_records` (was `D_80114044`) | data | Entry 2 in the stage 0x1D watch array selects this list. Stg_watch_update advances by 12 bytes and stops when the next record has a signed end value of −1. (`src/ovl/st1d/key_door.c:36`, `src/ovl/st1d/key_door.c:189`) |
| `st1d 0x8011405C` | `St1d_entry_watch_lists` (was `D_8011405C`) | data | Stage slot 0x1D in the linked watch root points here. Stg_watch_init then indexes this array with the entry byte and saves the selected watch-list address in the record. (`src/ovl/st1d/key_door.c:36`) |
| `st1d 0x8011448C` | `St1d_entry_0_initial_spawn_records` (was `D_8011448C`) | data | Entry 0 selects this linked pointer in `Subcity_entry_spawn_lists`. The spawn walker reads the flag byte of each 20-byte record and stops at the signed terminator. (`src/ovl/st1d/stage_entry_and_path_actor.c:72`, `src/main/actor_math.c:298`) |
| `st1d 0x8011452C` | `St1d_entry_1_initial_spawn_records` (was `D_8011452C`) | data | Entry 1 selects this linked pointer in `Subcity_entry_spawn_lists`. The spawn walker reads the flag byte of each 20-byte record and stops at the signed terminator. (`src/ovl/st1d/stage_entry_and_path_actor.c:72`, `src/main/actor_math.c:298`) |
| `st1d 0x801145CC` | `St1d_entry_2_initial_spawn_records` (was `D_801145CC`) | data | Entry 2 selects this linked pointer in `Subcity_entry_spawn_lists`. The spawn walker reads the flag byte of each 20-byte record and stops at the signed terminator. (`src/ovl/st1d/stage_entry_and_path_actor.c:72`, `src/main/actor_math.c:298`) |
| `st1d 0x8011466C` | `St1d_entry_3_initial_spawn_records` (was `D_8011466C`) | data | Entry 3 selects this linked pointer in `Subcity_entry_spawn_lists`. The spawn walker reads the flag byte of each 20-byte record and stops at the signed terminator. (`src/ovl/st1d/stage_entry_and_path_actor.c:72`, `src/main/actor_math.c:298`) |
| `st1d 0x801146D0` | `St1d_entry_4_initial_spawn_records` (was `D_801146D0`) | data | Entry 4 selects this linked pointer in `Subcity_entry_spawn_lists`. The spawn walker reads the flag byte of each 20-byte record and stops at the signed terminator. (`src/ovl/st1d/stage_entry_and_path_actor.c:72`, `src/main/actor_math.c:298`) |
| `st1d 0x80114734` | `St1d_entry_5_initial_spawn_records` (was `D_80114734`) | data | Entry 5 selects this linked pointer in `Subcity_entry_spawn_lists`. The spawn walker reads the flag byte of each 20-byte record and stops at the signed terminator. (`src/ovl/st1d/stage_entry_and_path_actor.c:72`, `src/main/actor_math.c:298`) |
| `st1d 0x801147B0` | `St1d_entry_0_trigger_records` (was `D_801147B0`) | data | Entry 0 selects this pointer in `St1d_entry_scratchpad50_words`. The entry setup stores it at scratchpad +0x50. `Stage_trigger_test` walks 24-byte records until the signed flags halfword is −1. (`src/ovl/st1d/stage_entry_and_path_actor.c:71`, `src/main/collide_moji_hud.c:3301`) |
| `st1d 0x801147E0` | `St1d_entry_1_trigger_records` (was `D_801147E0`) | data | Entry 1 selects this pointer in `St1d_entry_scratchpad50_words`. The entry setup stores it at scratchpad +0x50. `Stage_trigger_test` walks 24-byte records until the signed flags halfword is −1. (`src/ovl/st1d/stage_entry_and_path_actor.c:71`, `src/main/collide_moji_hud.c:3301`) |
| `st1d 0x80114810` | `St1d_entry_2_trigger_records` (was `D_80114810`) | data | Entry 2 selects this pointer in `St1d_entry_scratchpad50_words`. The entry setup stores it at scratchpad +0x50. `Stage_trigger_test` walks 24-byte records until the signed flags halfword is −1. (`src/ovl/st1d/stage_entry_and_path_actor.c:71`, `src/main/collide_moji_hud.c:3301`) |
| `st1d 0x80114840` | `St1d_entries_3_to_5_trigger_records` (was `D_80114840`) | data | Entries 3 through 5 share this pointer in `St1d_entry_scratchpad50_words`. The entry setup stores it at scratchpad +0x50. `Stage_trigger_test` walks 24-byte records until the signed flags halfword is −1. (`src/ovl/st1d/stage_entry_and_path_actor.c:71`, `src/main/collide_moji_hud.c:3301`) |
| `st1d 0x80114A10` | `St1d_idle_area_entry_handlers` (was `D_80114A10`) | data | Area slots 1 through 8 and 11 through 15 select this linked row. The dispatch uses the entry index to call one of its six pointers to `Scene_idle_handler`. (`src/ovl/st1d/stage_entry_and_path_actor.c:92`, `src/main/scene_script.c:77`) |
| `st1d 0x80114AB4` | `St1d_path_target_x_offsets` (was `D_80114AB4`) | data | The path loader adds the row’s halfword to the actor x coordinate and stores the target x. (`src/ovl/st1d/stage_entry_and_path_actor.c:1418`) |
| `st1d 0x80114AB6` | `St1d_path_target_z_offsets` (was `D_80114AB6`) | data | The path loader adds the row’s halfword to the actor z coordinate and stores the target z. (`src/ovl/st1d/stage_entry_and_path_actor.c:1419`) |
| `st1d 0x80114BEC` | `St1d_linked_object_ground_probe_vector` (was `D_80114BEC`) | data | The initializer installs this address at actor offset +0x78. Collision movement reads that field and passes the vector to Map_set_probe_vector. (`src/ovl/st1d/stage_entry_and_path_actor.c:1545`, `src/main/collide_moji_hud.c:1421`, `src/main/collide_moji_hud.c:1425`) |
| `st1d 0x80114C00` | `St1d_linked_object_hit_bearing_origin` (was `D_80114C00`) | data | The linked-object hit check passes this vector as the origin for the bearing it writes at +0x64. (`src/ovl/st1d/linked_obj.c:1112`) |
| `st1d 0x80114C40` | `St1d_hopping_actor_ground_probe_vector` (was `D_80114C40`) | data | The initializer installs this address at actor offset +0x78. Collision movement reads that field and passes the vector to Map_set_probe_vector. (`src/ovl/st1d/linked_obj.c:1216`, `src/main/collide_moji_hud.c:1421`, `src/main/collide_moji_hud.c:1425`) |
| `st1d 0x80114C4C` | `St1d_backward_hop_steps` (was `D_80114C4C`) | data | The backward-hop controller reads the first and subsequent entries as the countdown for each hop. (`src/ovl/st1d/patrol_actors.c:357`, `src/ovl/st1d/patrol_actors.c:389`) |
| `st1d 0x80114C64` | `St1d_slow_forward_hop_steps` (was `D_80114C64`) | data | The forward-hop controller selects this step table for speed 8 and indexes it as the hop count advances. (`src/ovl/st1d/patrol_actors.c:432`, `src/ovl/st1d/patrol_actors.c:450`) |
| `st1d 0x80114C74` | `St1d_take_hit_bearing_origin` (was `D_80114C74`) | data | The take-hit controller uses this vector as the first argument to Bearing_between_svec when setting the hit-reaction heading. (`src/ovl/st1d/patrol_actors.c:729`) |
| `st1d 0x80114C94` | `St1d_parent_actor_ground_probe_vector` (was `D_80114C94`) | data | The initializer installs this address at actor offset +0x78. Collision movement reads that field and passes the vector to Map_set_probe_vector. (`src/ovl/st1d/patrol_actors.c:938`, `src/main/collide_moji_hud.c:1421`, `src/main/collide_moji_hud.c:1425`) |
| `st1d 0x80114CA4` | `St1d_variant_actor_ground_probe_vector` (was `D_80114CA4`) | data | The initializer installs this address at actor offset +0x78. Collision movement reads that field and passes the vector to Map_set_probe_vector. (`src/ovl/st1d/patrol_actors.c:1209`, `src/main/collide_moji_hud.c:1421`, `src/main/collide_moji_hud.c:1425`) |
| `st1d 0x80114E20` | `St1d_actor_record_ground_probe_vector` (was `D_80114E20`) | data | The initializer installs this address at actor offset +0x78. Collision movement reads that field and passes the vector to Map_set_probe_vector. (`src/ovl/st1d/gunner_and_patrol.c:714`, `src/main/collide_moji_hud.c:1421`, `src/main/collide_moji_hud.c:1425`) |
| `st1d 0x80114E38` | `St1d_alt_variant_actor_ground_probe_vector` (was `D_80114E38`) | data | The initializer installs this address at actor offset +0x78. Collision movement reads that field and passes the vector to Map_set_probe_vector. (`src/ovl/st1d/gunner_and_patrol.c:1507`, `src/main/collide_moji_hud.c:1421`, `src/main/collide_moji_hud.c:1425`) |
| `st1d 0x80114EE4` | `St1d_sprite_drop_flag8_clear_frame_bytes_96` (was `D_80114EE4`) | data | With bit 3 clear, the sprite-drop update indexes this byte by twice the frame number and copies it to +0x96. (`src/ovl/st1d/enemy_shots.c:381`) |
| `st1d 0x80114EE5` | `St1d_sprite_drop_flag8_clear_frame_bytes_97` (was `D_80114EE5`) | data | With bit 3 clear, the sprite-drop update indexes this byte by twice the frame number and copies it to +0x97. (`src/ovl/st1d/enemy_shots.c:382`) |
| `st1d 0x80114EF0` | `St1d_sprite_drop_flag8_set_frame_bytes_96` (was `D_80114EF0`) | data | With bit 3 set, the sprite-drop update indexes this byte by twice the frame number and copies it to +0x96. (`src/ovl/st1d/enemy_shots.c:384`) |
| `st1d 0x80114EF1` | `St1d_sprite_drop_flag8_set_frame_bytes_97` (was `D_80114EF1`) | data | With bit 3 set, the sprite-drop update indexes this byte by twice the frame number and copies it to +0x97. (`src/ovl/st1d/enemy_shots.c:385`) |
| `st1d 0x80114F1C` | `St1d_enemy_shot_frame_bytes_96` (was `D_80114F1C`) | data | Shot movement cycles through four frames in two-byte steps. This byte goes to the frame field at +0x96. (`src/ovl/st1d/enemy_shots.c:577`, `src/ovl/st1d/enemy_shots.c:629`) |
| `st1d 0x80114F1D` | `St1d_enemy_shot_frame_bytes_97` (was `D_80114F1D`) | data | Shot movement cycles through four frames in two-byte steps. This byte goes to the frame field at +0x97. (`src/ovl/st1d/enemy_shots.c:578`, `src/ovl/st1d/enemy_shots.c:630`) |
| `st1d 0x80114F30` | `St1d_watch_lists_by_stage` (was `D_80114F30`) | data | The watch initializer indexes this pointer table by stage, then uses the area index to select its list of watch programs. (`src/ovl/st1d/key_door.c:36`) |
| `st1d 0x80114FB0` | `St1d_entries_0_to_2_tile_spawn_rows` (was `D_80114FB0`) | data | Stage 0x1D, entries 0 through 2 in `Subcity_spawn_maps`, point here. `Stg_spawn_pass` compares each tile node with the row key and uses the matching row's kinds and offsets to spawn actors. (`src/ovl/st1d/key_door.c:392`, `src/ovl/st1d/key_door.c:410`) |
| `st1d 0x80115040` | `St1d_entry_0_node_spawn_rows` (was `D_80115040`) | data | Entry 0 in `Subcity_node_spawn_maps` selects this linked row list. `Stg_spawn_pass_nodes` compares its head and key to the tile node and uses the selected rows to populate pool objects. (`src/ovl/st1d/key_door.c:692`, `src/ovl/st1d/key_door.c:708`) |
| `st1d 0x80115090` | `St1d_entry_1_node_spawn_rows` (was `D_80115090`) | data | Entry 1 in `Subcity_node_spawn_maps` selects this linked row list. `Stg_spawn_pass_nodes` compares its head and key to the tile node and uses the selected rows to populate pool objects. (`src/ovl/st1d/key_door.c:692`, `src/ovl/st1d/key_door.c:708`) |
| `st1d 0x801150E0` | `St1d_entry_2_node_spawn_rows` (was `D_801150E0`) | data | Entry 2 in `Subcity_node_spawn_maps` selects this linked row list. `Stg_spawn_pass_nodes` compares its head and key to the tile node and uses the selected rows to populate pool objects. (`src/ovl/st1d/key_door.c:692`, `src/ovl/st1d/key_door.c:708`) |
| `st1d 0x80115130` | `St1d_entry_3_node_spawn_rows` (was `D_80115130`) | data | Entry 3 in `Subcity_node_spawn_maps` selects this linked row list. `Stg_spawn_pass_nodes` compares its head and key to the tile node and uses the selected rows to populate pool objects. (`src/ovl/st1d/key_door.c:692`, `src/ovl/st1d/key_door.c:708`) |
| `st1d 0x80115180` | `St1d_entry_4_node_spawn_rows` (was `D_80115180`) | data | Entry 4 in `Subcity_node_spawn_maps` selects this linked row list. `Stg_spawn_pass_nodes` compares its head and key to the tile node and uses the selected rows to populate pool objects. (`src/ovl/st1d/key_door.c:692`, `src/ovl/st1d/key_door.c:708`) |
| `st1d 0x801151D0` | `St1d_entry_5_node_spawn_rows` (was `D_801151D0`) | data | Entry 5 in `Subcity_node_spawn_maps` selects this linked row list. `Stg_spawn_pass_nodes` compares its head and key to the tile node and uses the selected rows to populate pool objects. (`src/ovl/st1d/key_door.c:692`, `src/ovl/st1d/key_door.c:708`) |
| `st1d 0x80115294` | `St1d_key_door_reach_box` (was `D_80115294`) | data | Subcity_init_key_door stores this address at +0x10 and sets flag bit 1. The class-0xE0 target scan passes that word to the reader of the six signed reach bounds. (`src/ovl/st1d/key_door.c:488`, `src/main/actor_actions.c:3229`, `src/main/actor_actions.c:3303`) |
| `st1d 0x801152B4` | `St1d_palette_anim_script_00` (was `D_801152B4`) | data | Slot 0x00 of `St1d_anim_scripts` points here. `Stg_anim_start` reads the first duration and palette image index. `Stg_anim_advance` uses four-byte commands and interprets the signed control byte. (`src/ovl/st1d/key_door.c:987`, `src/ovl/st1d/key_door.c:992`, `src/ovl/st1d/key_door.c:1068`) |
| `st1d 0x801152BC` | `St1d_palette_anim_script_01` (was `D_801152BC`) | data | Slot 0x01 of `St1d_anim_scripts` points here. `Stg_anim_start` reads the first duration and palette image index. `Stg_anim_advance` uses four-byte commands and interprets the signed control byte. (`src/ovl/st1d/key_door.c:987`, `src/ovl/st1d/key_door.c:992`, `src/ovl/st1d/key_door.c:1068`) |
| `st1d 0x801152C4` | `St1d_palette_anim_script_02` (was `D_801152C4`) | data | Slot 0x02 of `St1d_anim_scripts` points here. `Stg_anim_start` reads the first duration and palette image index. `Stg_anim_advance` uses four-byte commands and interprets the signed control byte. (`src/ovl/st1d/key_door.c:987`, `src/ovl/st1d/key_door.c:992`, `src/ovl/st1d/key_door.c:1068`) |
| `st1d 0x801152CC` | `St1d_palette_anim_script_03` (was `D_801152CC`) | data | Slot 0x03 of `St1d_anim_scripts` points here. `Stg_anim_start` reads the first duration and palette image index. `Stg_anim_advance` uses four-byte commands and interprets the signed control byte. (`src/ovl/st1d/key_door.c:987`, `src/ovl/st1d/key_door.c:992`, `src/ovl/st1d/key_door.c:1068`) |
| `st1d 0x801152D4` | `St1d_palette_anim_script_04` (was `D_801152D4`) | data | Slot 0x04 of `St1d_anim_scripts` points here. `Stg_anim_start` reads the first duration and palette image index. `Stg_anim_advance` uses four-byte commands and interprets the signed control byte. (`src/ovl/st1d/key_door.c:987`, `src/ovl/st1d/key_door.c:992`, `src/ovl/st1d/key_door.c:1068`) |
| `st1d 0x801152F4` | `St1d_palette_anim_script_05` (was `D_801152F4`) | data | Slot 0x05 of `St1d_anim_scripts` points here. `Stg_anim_start` reads the first duration and palette image index. `Stg_anim_advance` uses four-byte commands and interprets the signed control byte. (`src/ovl/st1d/key_door.c:987`, `src/ovl/st1d/key_door.c:992`, `src/ovl/st1d/key_door.c:1068`) |
| `st1d 0x801152FC` | `St1d_palette_anim_script_06` (was `D_801152FC`) | data | Slot 0x06 of `St1d_anim_scripts` points here. `Stg_anim_start` reads the first duration and palette image index. `Stg_anim_advance` uses four-byte commands and interprets the signed control byte. (`src/ovl/st1d/key_door.c:987`, `src/ovl/st1d/key_door.c:992`, `src/ovl/st1d/key_door.c:1068`) |
| `st1d 0x80115304` | `St1d_palette_anim_script_07` (was `D_80115304`) | data | Slot 0x07 of `St1d_anim_scripts` points here. `Stg_anim_start` reads the first duration and palette image index. `Stg_anim_advance` uses four-byte commands and interprets the signed control byte. (`src/ovl/st1d/key_door.c:987`, `src/ovl/st1d/key_door.c:992`, `src/ovl/st1d/key_door.c:1068`) |
| `st1d 0x80115334` | `St1d_palette_anim_script_08` (was `D_80115334`) | data | Slot 0x08 of `St1d_anim_scripts` points here. `Stg_anim_start` reads the first duration and palette image index. `Stg_anim_advance` uses four-byte commands and interprets the signed control byte. (`src/ovl/st1d/key_door.c:987`, `src/ovl/st1d/key_door.c:992`, `src/ovl/st1d/key_door.c:1068`) |
| `st1d 0x8011533C` | `St1d_palette_anim_script_09` (was `D_8011533C`) | data | Slot 0x09 of `St1d_anim_scripts` points here. `Stg_anim_start` reads the first duration and palette image index. `Stg_anim_advance` uses four-byte commands and interprets the signed control byte. (`src/ovl/st1d/key_door.c:987`, `src/ovl/st1d/key_door.c:992`, `src/ovl/st1d/key_door.c:1068`) |
| `st1d 0x8011535C` | `St1d_palette_anim_script_0A` (was `D_8011535C`) | data | Slot 0x0A of `St1d_anim_scripts` points here. `Stg_anim_start` reads the first duration and palette image index. `Stg_anim_advance` uses four-byte commands and interprets the signed control byte. (`src/ovl/st1d/key_door.c:987`, `src/ovl/st1d/key_door.c:992`, `src/ovl/st1d/key_door.c:1068`) |
| `st1d 0x80115374` | `St1d_palette_anim_script_0C` (was `D_80115374`) | data | Slot 0x0C of `St1d_anim_scripts` points here. `Stg_anim_start` reads the first duration and palette image index. `Stg_anim_advance` uses four-byte commands and interprets the signed control byte. (`src/ovl/st1d/key_door.c:987`, `src/ovl/st1d/key_door.c:992`, `src/ovl/st1d/key_door.c:1068`) |
| `st1d 0x8011538C` | `St1d_palette_anim_script_0D` (was `D_8011538C`) | data | Slot 0x0D of `St1d_anim_scripts` points here. `Stg_anim_start` reads the first duration and palette image index. `Stg_anim_advance` uses four-byte commands and interprets the signed control byte. (`src/ovl/st1d/key_door.c:987`, `src/ovl/st1d/key_door.c:992`, `src/ovl/st1d/key_door.c:1068`) |
| `st1d 0x8011539C` | `St1d_palette_anim_script_0E` (was `D_8011539C`) | data | Slot 0x0E of `St1d_anim_scripts` points here. `Stg_anim_start` reads the first duration and palette image index. `Stg_anim_advance` uses four-byte commands and interprets the signed control byte. (`src/ovl/st1d/key_door.c:987`, `src/ovl/st1d/key_door.c:992`, `src/ovl/st1d/key_door.c:1068`) |
| `st1d 0x801153B8` | `St1d_palette_anim_script_0F` (was `D_801153B8`) | data | Slot 0x0F of `St1d_anim_scripts` points here. `Stg_anim_start` reads the first duration and palette image index. `Stg_anim_advance` uses four-byte commands and interprets the signed control byte. (`src/ovl/st1d/key_door.c:987`, `src/ovl/st1d/key_door.c:992`, `src/ovl/st1d/key_door.c:1068`) |
| `st1d 0x801153C4` | `St1d_palette_anim_script_10` (was `D_801153C4`) | data | Slot 0x10 of `St1d_anim_scripts` points here. `Stg_anim_start` reads the first duration and palette image index. `Stg_anim_advance` uses four-byte commands and interprets the signed control byte. (`src/ovl/st1d/key_door.c:987`, `src/ovl/st1d/key_door.c:992`, `src/ovl/st1d/key_door.c:1068`) |
| `st1d 0x801153DC` | `St1d_palette_anim_script_11` (was `D_801153DC`) | data | Slot 0x11 of `St1d_anim_scripts` points here. `Stg_anim_start` reads the first duration and palette image index. `Stg_anim_advance` uses four-byte commands and interprets the signed control byte. (`src/ovl/st1d/key_door.c:987`, `src/ovl/st1d/key_door.c:992`, `src/ovl/st1d/key_door.c:1068`) |
| `st1d 0x801153F4` | `St1d_palette_anim_script_12` (was `D_801153F4`) | data | Slot 0x12 of `St1d_anim_scripts` points here. `Stg_anim_start` reads the first duration and palette image index. `Stg_anim_advance` uses four-byte commands and interprets the signed control byte. (`src/ovl/st1d/key_door.c:987`, `src/ovl/st1d/key_door.c:992`, `src/ovl/st1d/key_door.c:1068`) |
| `st1d 0x801153FC` | `St1d_palette_anim_script_13` (was `D_801153FC`) | data | Slot 0x13 of `St1d_anim_scripts` points here. `Stg_anim_start` reads the first duration and palette image index. `Stg_anim_advance` uses four-byte commands and interprets the signed control byte. (`src/ovl/st1d/key_door.c:987`, `src/ovl/st1d/key_door.c:992`, `src/ovl/st1d/key_door.c:1068`) |
| `st1d 0x8011541C` | `St1d_palette_anim_script_14` (was `D_8011541C`) | data | Slot 0x14 of `St1d_anim_scripts` points here. `Stg_anim_start` reads the first duration and palette image index. `Stg_anim_advance` uses four-byte commands and interprets the signed control byte. (`src/ovl/st1d/key_door.c:987`, `src/ovl/st1d/key_door.c:992`, `src/ovl/st1d/key_door.c:1068`) |
| `st1d 0x80115424` | `St1d_palette_anim_script_15` (was `D_80115424`) | data | Slot 0x15 of `St1d_anim_scripts` points here. `Stg_anim_start` reads the first duration and palette image index. `Stg_anim_advance` uses four-byte commands and interprets the signed control byte. (`src/ovl/st1d/key_door.c:987`, `src/ovl/st1d/key_door.c:992`, `src/ovl/st1d/key_door.c:1068`) |
| `st1d 0x8011542C` | `St1d_palette_anim_script_16` (was `D_8011542C`) | data | Slot 0x16 of `St1d_anim_scripts` points here. `Stg_anim_start` reads the first duration and palette image index. `Stg_anim_advance` uses four-byte commands and interprets the signed control byte. (`src/ovl/st1d/key_door.c:987`, `src/ovl/st1d/key_door.c:992`, `src/ovl/st1d/key_door.c:1068`) |
| `st1d 0x8011543C` | `St1d_palette_anim_script_17` (was `D_8011543C`) | data | Slot 0x17 of `St1d_anim_scripts` points here. `Stg_anim_start` reads the first duration and palette image index. `Stg_anim_advance` uses four-byte commands and interprets the signed control byte. (`src/ovl/st1d/key_door.c:987`, `src/ovl/st1d/key_door.c:992`, `src/ovl/st1d/key_door.c:1068`) |
| `st1d 0x8011544C` | `St1d_palette_anim_script_18` (was `D_8011544C`) | data | Slot 0x18 of `St1d_anim_scripts` points here. `Stg_anim_start` reads the first duration and palette image index. `Stg_anim_advance` uses four-byte commands and interprets the signed control byte. (`src/ovl/st1d/key_door.c:987`, `src/ovl/st1d/key_door.c:992`, `src/ovl/st1d/key_door.c:1068`) |
| `st1d 0x80115454` | `St1d_palette_anim_script_19` (was `D_80115454`) | data | Slot 0x19 of `St1d_anim_scripts` points here. `Stg_anim_start` reads the first duration and palette image index. `Stg_anim_advance` uses four-byte commands and interprets the signed control byte. (`src/ovl/st1d/key_door.c:987`, `src/ovl/st1d/key_door.c:992`, `src/ovl/st1d/key_door.c:1068`) |
| `st1d 0x80115464` | `St1d_palette_anim_script_1A` (was `D_80115464`) | data | Slot 0x1A of `St1d_anim_scripts` points here. `Stg_anim_start` reads the first duration and palette image index. `Stg_anim_advance` uses four-byte commands and interprets the signed control byte. (`src/ovl/st1d/key_door.c:987`, `src/ovl/st1d/key_door.c:992`, `src/ovl/st1d/key_door.c:1068`) |
| `st1d 0x80115598` | `St1d_street_message_entry_z_thresholds` (was `D_80115598`) | data | The street-message update compares the player’s z coordinate with the threshold indexed by the current area. (`src/ovl/st1d/street_messages.c:32`, `src/main/camera.c:525`) |
| `st1d 0x801155E0` | `St1d_interactive_object_reach_box` (was `D_801155E0`) | data | Interactive-object setup stores this address at +0x10. The class-0x20 target scan uses that word for the six signed reach bounds. (`src/ovl/st1d/street_messages.c:190`, `src/main/actor_actions.c:3189`, `src/main/actor_actions.c:3303`) |
| `st1d 0x801155EC` | `St1d_interactive_object_ground_probe_vector` (was `D_801155EC`) | data | The initializer installs this address at actor offset +0x78. Collision movement reads that field and passes the vector to Map_set_probe_vector. (`src/ovl/st1d/street_messages.c:189`, `src/main/collide_moji_hud.c:1421`, `src/main/collide_moji_hud.c:1425`) |
| `st1d 0x8011A618` | `St1d_entries_0_to_2_backdrop_layers` (was `D_8011A618`) | data | Entries 0 through 2 select this linked pointer in `Subcity_entry_backdrop_layers`. The backdrop loader reads the layer pointers and initializes occupied layers. (`src/ovl/st1d/stage_entry_and_path_actor.c:54`, `src/main/world_draw.c:1371`) |
| `st1d 0x8011A658` | `St1d_entries_3_to_5_backdrop_layers` (was `D_8011A658`) | data | Entries 3 through 5 select this linked pointer in `Subcity_entry_backdrop_layers`. The backdrop loader reads the layer pointers and initializes occupied layers. (`src/ovl/st1d/stage_entry_and_path_actor.c:54`, `src/main/world_draw.c:1371`) |

#### Deferred watch-mask names

The st0e rename exposed four extentlint findings in the same indexed spawn-code argument to `STG_EDGE`. These sibling words retain their address spellings.

| Address | Proposed name | Reader |
|---|---|---|
| `st1d 0x8011A6C8` | `St1d_watch_previous_pool_40_mask` | The stage watch tests the class-0x40 mask against this saved word for an edge, then saves the current mask here for the next update. (`src/ovl/st1d/key_door.c:115`, `src/ovl/st1d/key_door.c:195`) |
| `st1d 0x8011A6CC` | `St1d_watch_previous_pool_20_mask` | The stage watch tests the class-0x20 mask against this saved word for an edge, then saves the current mask here for the next update. (`src/ovl/st1d/key_door.c:106`, `src/ovl/st1d/key_door.c:194`) |
| `st1d 0x8011A6D0` | `St1d_watch_previous_pool_60_mask` | The stage watch tests the class-0x60 mask against this saved word for an edge, then saves the current mask here for the next update. (`src/ovl/st1d/key_door.c:124`, `src/ovl/st1d/key_door.c:196`) |
| `st1d 0x8011A6D4` | `St1d_watch_previous_pool_E0_mask` | The stage watch tests the class-0xE0 mask against this saved word for an edge, then saves the current mask here for the next update. (`src/ovl/st1d/key_door.c:133`, `src/ovl/st1d/key_door.c:197`) |

### m7-namepass46 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1d 0x8011A6CC` | `St1d_watch_previous_pool_20_mask` (was `D_8011A6CC`) | data | behaviour (m7-namepass46 r1): `Stg_watch_update` (`src/ovl/st1d/key_door.c`) keeps here the copy of the pool-class 0x20 bit word `D_800987E8` (the class `Pool_class_of_id` returns for a pair's code): it is the `prev` operand of `STG_EDGE` (`:106`, `:161`), and the function's last block stores the current word into it (`:194`). Only reader and writer. Scalar u32, its own 4-byte linked fragment (0x8011A6C8-0x8011A6D8 holds the four). Applies the m7-namepass15-era proposal (`Subcity_watch_previous_pool_20_mask`) with the `St1d_` prefix the applied `St1d_pool_*_handler_rows` use; st00's same-address `D_8011A6CC` is st00's own data and keeps its name. |
| `st1d 0x8011A6C8` | `St1d_watch_previous_pool_40_mask` (was `D_8011A6C8`) | data | behaviour (m7-namepass46 r1): `Stg_watch_update` (`src/ovl/st1d/key_door.c`) keeps here the copy of the pool-class 0x40 bit word `D_80098B20[0]` (the class `Pool_class_of_id` returns for a pair's code): it is the `prev` operand of `STG_EDGE` (`:115`, `:165`), and the function's last block stores the current word into it (`:195`). Only reader and writer. Scalar u32, its own 4-byte linked fragment (0x8011A6C8-0x8011A6D8 holds the four). Applies the m7-namepass15-era proposal (`Subcity_watch_previous_pool_40_mask`) with the `St1d_` prefix the applied `St1d_pool_*_handler_rows` use; st00's same-address `D_8011A6C8` is st00's own data and keeps its name. |
| `st1d 0x8011A6D0` | `St1d_watch_previous_pool_60_mask` (was `D_8011A6D0`) | data | behaviour (m7-namepass46 r1): `Stg_watch_update` (`src/ovl/st1d/key_door.c`) keeps here the copy of the pool-class 0x60 bit word `D_800987CC` (the class `Pool_class_of_id` returns for a pair's code): it is the `prev` operand of `STG_EDGE` (`:124`, `:169`), and the function's last block stores the current word into it (`:196`). Only reader and writer. Scalar u32, its own 4-byte linked fragment (0x8011A6C8-0x8011A6D8 holds the four). Applies the m7-namepass15-era proposal (`Subcity_watch_previous_pool_60_mask`) with the `St1d_` prefix the applied `St1d_pool_*_handler_rows` use; st00's same-address `D_8011A6D0` is st00's own data and keeps its name. |
| `st1d 0x8011A6D4` | `St1d_watch_previous_pool_E0_mask` (was `D_8011A6D4`) | data | behaviour (m7-namepass46 r1): `Stg_watch_update` (`src/ovl/st1d/key_door.c`) keeps here the copy of the pool-class 0xE0 bit word `D_800989CC` (the class `Pool_class_of_id` returns for a pair's code): it is the `prev` operand of `STG_EDGE` (`:133`, `:173`), and the function's last block stores the current word into it (`:197`). Only reader and writer. Scalar u32, its own 4-byte linked fragment (0x8011A6C8-0x8011A6D8 holds the four). Applies the m7-namepass15-era proposal (`Subcity_watch_previous_pool_E0_mask`) with the `St1d_` prefix the applied `St1d_pool_*_handler_rows` use; st00's same-address `D_8011A6D4` is st00's own data and keeps its name. |

### m7-subrec3 r1

New sub-record views (PS1-layout; [M33]: each field cites at least two readers). No renames. The shared ones are in
`include/ovl/st1d_decls.h` (two st1d files read them); `St1dChan64` is file-local.

| Type / field | File | Readers | Source |
|---|---|---|---|
| `St1dGrpC4` (8 B view at +0xC4) | `include/ovl/st1d_decls.h` | `Stg_actor_variant_step`, `Stg_actor_variant_step_alt`, `Stg_actor_close_end`, `Stg_actor_close_end_alt`, `Stg_actor_update_fade`, `Stg_actor_update_fade_alt` | Same layout as st09's `St09GrpC4` and st13's `St13GrpC4` (twin handlers); `StgHitC4` has no fCB byte |
| `.f4` (u16, StgRec fC8: the descriptor flags) | | `Stg_actor_variant_step`, `Stg_actor_variant_step_alt` (twice each) | OR-ed into func_800341BC's packet mode |
| `.f6` (u8, StgRec fCA: flag bits) | | all six readers | masks 0x01, 0x02, 0x10, 0x20, 0x80 |
| `.f7` (u8, StgRec fCB) | | all six readers | cleared when flag 0x80 is set |
| `St1dTail348` (0x40 B view from +0x348) | `include/ovl/st1d_decls.h` | `Stg_actor_update_fade`, `Stg_actor_update_fade_alt` | `StgTail348` stops at 0x3C, before f386 |
| `.f3A` (s16, StgRec f382) | | both readers | set to 0x10 when the fade ends |
| `.f3E` (s8, StgRec f386) | | both readers | set to 0x3C when the fade ends |
| `St1dSnd64` (4 B view at +0x64, signed) | `include/ovl/st1d_decls.h` | `Stg_actor_variant_run`, `Stg_actor_variant_run_alt` | the bytes StgBytes64 covers plus +0x67 |
| `.f0`, `.f2` (s8, colour bytes 0x64 and 0x66) | | both readers | tested for zero / positive |
| `.f3` (s8, +0x67) | | both readers | latch of the sound played last (0x190 / 0x191) |
| `St1dChan64` (3 B view at +0x64, unsigned) | `src/ovl/st1d/gunner_and_patrol.c` | `Stg_actor_knockback_step`, `Stg_actor_update_fade_alt` | the unsigned (lbu) twin of `StgBytes64` |
| `.f0`, `.f1`, `.f2` (u8, colour bytes 0x64..0x66) | | both readers | masked to 5 bits and packed into f15E; f2 counts up to 0x10, f0 and f1 rise by 4 |

### m7-subrec31 r1

First sub-record typing pass over `src/ovl/st1d/linked_obj.c` (PS1-layout tags 93 -> 63 after the fix round m7-subrec31fix1 r1; 93 -> 61 before it). No new type, no new field, no rename: every
typed site uses a type that already existed, at the same offset, width and signedness as the cast it replaces.

| Type / field | File | Readers | Source |
|---|---|---|---|
| `Stg1dGrp328E.f58` (existing, file-local view at +0x328; u32, the player record's address) | `src/ovl/st1d/linked_obj.c` | `Stg_walk_chase_player` | its `+0x380` word store of the player record's address is this field (`sw`) |
| `Stg1dGrp328C` (existing, `include/ovl/st1d_decls.h`) | | new reader `Stg_timed_turn_to_target` (`.flags`, `.f40`, `.f44`, `.player`; not `.f04`, see below); `Stg_approach_player` and `Stg_dash_and_slide_attack` now also store `.player` | the `+0x380` word store of the player record's address is the group's `+0x58` |
| `Stg09Grp328D.f58` (existing, file-local; u32) | | `Stg_lunge_then_turn_to_player` | the same store |
| `StgGrp328` (existing, `include/ovl/stgrec.h`) | | new readers `Stg_obj_links_check_hit` (`.f00`, `.f0A`, `.f22`) and `Stg_actor_wander_walk` (`.f00`, `.f48`) | replaces their `u8 *group` casts |
| `StgRec` through `PS1_P` (the made record at group `+0x54`) | | `Stg_walk_chase_player`, `Stg_dash_and_slide_attack` | `.f00`, `.f02`, `.f03` (`sb`), `.pos`; its position arguments through `StgMotionArr` (`.pos.values`, `.fix.values`) |
| `PL_WORK.pos` (the player record at group `+0x58`) | | `Stg_timed_turn_to_target`, `Stg_approach_player`, `Stg_lunge_then_turn_to_player` | replaces `PS1_P(u8, addr) + 0x14` in the `func_80031BEC` calls |
| `StgMove.pos2.y` (s16, record `+0x2E`) | | `Stg_obj_links_timed_step_forward`, `Stg_dash_and_slide_attack`, `Stg_lunge_then_turn_to_player` | the `lh` reads only; each function's `lhu` copy of the same halfword stays a tagged `u16` cast |

Not typed: `Stg_obj_links_charge_forward` (typed through `Stg1dGrp328E` in `a80bc8a3fb`, reverted: the word at `+0x14` of its group needs a hand
cast for codegen, which devicelint D22 refuses on a typed pointer).

Kept raw (m7-subrec31fix1 r1, review P2): the countdown at group `+4` in `Stg_timed_turn_to_target`. Its decrement load is `lhu` (then `sll 16` for the
sign test), and `Stg1dGrp328C.f04` is `s16`, so the two accesses stay the tagged casts they were (NEEDED: an `lhu` read is not typed through a
signed field, even when the bytes are identical). The function keeps one `u8 *group` and reaches its typed fields through `(Stg1dGrp328C *)group` (a second, typed pointer local changed the code: red at `c7d195beb3`).

### m7-subrec74 r1

First sub-record typing pass over `src/ovl/st1d/enemy_shots.c`. No renames or shared-header changes.

| Type / field | File | Readers | Source |
|---|---|---|---|
| `St1dColor64` (new file-local 3-byte unsigned view at record +0x64) | `src/ovl/st1d/enemy_shots.c` | `Stg_actor_knockback_step_alt`, `Stg_actor_reaction_step_alt` | Both functions load each channel with `lbu`, mask it to five bits and pack `f15E`. |
| `.f0` (u8, record +0x64) | | both readers above | `lbu` in each colour-packing expression; signed branch tests and their reused loads remain raw. |
| `.f1` (u8, record +0x65) | | both readers above | `lbu` in each colour-packing expression. |
| `.f2` (u8, record +0x66) | | both readers above | `lbu` in each colour-packing expression; signed tests remain raw. |
| `StgHitC4.f4.w`, `.f4.b.flags` (existing u32/u8) | `include/ovl/stgrec.h` | existing shared fields; reused by `Stg_actor_knockback_step_alt` | `lw` mask at +0xC8, `lbu` flags at +0xCA, matching `sb` flag stores; preserve the owner-derived +0xC4 pointer and its signed whole-word result store. |
| `StgTail348B.f3C`, `.f3D` (existing u8) | `include/ovl/stgrec.h` | existing shared fields; reused by `Stg_actor_knockback_step_alt` | `sb` at record +0x384/+0x385. |
| `StgRec.state`, `.vel_x`, `.f382`, `.f384`, `.f387` (existing u8/s16 fields) | `include/ovl/stgrec.h` | existing shared fields | Matching `sb`/`sh` stores in the small reaction hold, animation-start and turn-completion handlers. |
| `StgTail90.f96`, `.f97` (existing u8) | `include/ovl/st1d_decls.h` | existing shared fields | Sprite/shot texture-byte stores use the integrated unsigned view; no new fields. |

Kept raw: signed colour tests and mixed signed-load updates; unsigned +0xAC animation-byte stores (the shared `anim_id` is signed);
the two FAKEMATCH bodies; codegen-warning sites; owner extents passed to callees; the frozen `D_800B51C4` line; and shared carry-list
sites for unsigned packet halfwords and shot fixed-point high halves. The new colour view is always based on the owner record.

## m7-subrec76 r1: existing actor group flag halfword

`Stg_actor_charge_at_player` and `Stg_actor_back_off_and_fire` reuse the existing
`StgGrp328.f00` (`u16`, actor +0x328) for their flag tests and masked updates.
Both functions read it with `lhu` and update it with `sh`; charge reads at
0x801060A8/0x801060C0/0x801062AC, back-off at 0x80106490 (BASE linked st1d ELF,
MJS 261209-005007-dae8ba). Four raw accesses become member accesses; no new type,
field, or symbol name. The owner-derived group pointer and all other accesses
stay as before. The signed countdown accesses, codegen-warning sites, frozen
player-position lines, owner extents, FAKEMATCH bodies and shared-header carries
remain outside this change.

### m7-subrec74 r1: resumed lint correction

The proposed `St1dColor64` view and its six unsigned reads were removed after
MJS 261209-004051-9ec742 reported `subreclint: 9 finding(s)` (width/unproven
accesses and zero proven readers). The earlier rows describe that measured
attempt, not an accepted type. Both colour-packing expressions now retain their
original raw, tagged byte accesses. The existing shared-field substitutions
listed above remain; this pass introduces no new record fields.

### m7-subrec86 r1: complete colour byte view

`Stg_actor_face_player_fadeout_alt` and `Stg_actor_hop_step_alt` reuse the
existing file-local `St1dChan64` at actor +0x64. Its three `u8` fields span
the complete colour byte group; the green pointer now names `f1` rather than
stepping beyond the scalar `f64` member. The fadeout blue pointer names `f2`.
Unsigned channel reads use `lbu` and writes use `sb`; the existing reader
functions are `Stg_actor_knockback_step` and `Stg_actor_update_fade_alt`.
Signed red reloads remain raw owner-derived `s8` accesses (`lb`). The hop
blue pointer retains its original raw form because it also feeds an `lb`.
No new type, field, or symbol name is introduced.
The channel views are initialized inside the state-2 blocks, where they are
first used; the fadeout blue decrement uses the matching full-width `u32` local.
## m7-subrechdr1 r1: shared-header members read in this unit

| Address | Name | Kind | Source |
|---|---|---|---|
| `include/ovl/stgrec.h` (StgGrp328 member) | `StgGrp328.target` | field | The word at +0x58 of the 0x328 group (StgRec f380/f382 as one word), padding in `StgGrp328` until now. `Stg_obj_links_charge_forward` and `Stg_timed_turn_to_target` (st09, st1d) read it with `lw` (MJS objdump 261208-104037-a78a83) as the address of the object they aim at (PS1_P); each first stores the player work address there (`sw` at record 0x380) (m7-subrechdr1). |

## m7-subrechdr2 r1: shared-header members read in this unit

| Address | Name | Kind | Source |
|---|---|---|---|
| `include/ovl/stgrec.h` (StgGrp328 members) | `StgGrp328.child0`, `StgGrp328.child1` | field | The words at +0x50 and +0x54 of the 0x328 group (StgRec 0x378 / 0x37C), padding in `StgGrp328` until now: the first two of the four child record slots the actor with children takes at init (the file's comments: "four child records into the slots group + 0x50"). `Stg_actor_with_children_defeat` (st09 `kind_actors.c`, st1d `patrol_actors.c`) reads both (`lw 80`, `lw 84`, MJS `261209-093211-a02b19`) and hands each address to `func_80031988`. Its group local `g` is now a `StgGrp328 *`; its `f04` (`lhu 4`, written `(u16)g->f04`) and `f4C` (`lw 76`) accesses are typed at the same width. |

## m7-subrec120 r1: second sub-record typing pass in `key_door.c`

No new types or fields. Existing types reused, each at the offset, width and signedness of the original access (opcodes from the
MJS objdump of the built object at the task's tip, cited in its report):

| Function | Site | Type and field | Access |
|---|---|---|---|
| `Stg_watch_init` | record +0x1D, +0x1C | `StgWatchArea.f09`, `StgWatchArea.key` (`s8`, `include/ovl/stgwatch.h`) through the view `(StgWatchArea *)((u8 *)obj + 0x14)` that `Stg_watch_update` already uses | `sb` (the -1 stores) |
| `Stg_tile_restore_tick` | record +0x18 | `StgRec.pos.z` (`s16`; the matrix entry m[0][0], as the `STG_SET_HALF_PAIR(obj->pos.z, ...)` line above it) | `sh` |
| `Stg_sprite_fx_fade_grow`, `Stg_sprite_fx_fade_spread` | record +0x18 | `StgFx.f18` (`s32`) | `lw`/`sw` |

Kept raw: the `u8 *w` byte stores `w[8]`/`w[9]` of `Stg_watch_spawn_list` (`StgWatchArea.key`/`f09` are `s8`: signedness lesson) and its word
+0x18 (read before the view exists, as a spawn header address); the `s32` word stores at +0x20/+0x28 of `Stg_tile_restore_tick` (`StgRec.f20`/`f28`
are `u32`); the `s32` word +0x44 of `Stg_tile_restore_tick` and `Subcity_restore_key_door_node` (`StgRec` has `s16 vel_x`/`vel_y` there; a
file-local view would have one provable reader: `Stg_tile_restore_tick` holds the record in `$s0`); the `u16` adds at +0x24 of the two fade
handlers (`StgFx.f24` is `s16`).

NEEDED (repair 36f349bbb7): the three `lb` reads of the signed byte +0x0C in `Stg_sprite_fx_init` stay raw and tagged. Typed
as `rec->f0C` (`StgRec`, `s8`) in 743461cf21 they grew the st1d payload by 0x10 (red commit gate MJS 261210-012435-cdfe07).

### m7-subrec107 r1

Second pass over `src/ovl/st1d/stage_entry_and_path_actor.c`: one raw unsigned link-ID read in
`St1d_path_wait_link_fa7_then_advance` now uses the existing
`StgRec.st1dFx.f5A` (`St1dFx3E0`, u8 at record +0x43A). Baseline MJS
261209-112727-34a2d3 shows `lbu a0,1082(s1)` at 0x80101F1C.
Existing readers include `Stg_path_spawn_linked_actor` and
`St1d_path_wait_link_fa7_then_anim_3`; no new type, field or name is introduced.

Kept groups in file order: descriptor bytes (`D_8009884C`, shared cross-overlay
record); frozen effect-word accesses in `St1d_step_damage_dispatch`; the signed
halfwords of shared byte-table rows in `Stg_path_step_by_position`; +0x1E0/2/4
loads in `Stg_path_spawn_linked_actor` (one reader function); the frozen
`Stg_path_step_clear_link` body; existing layout comments and the FUNCTIONAL
burst/fade body; the unsigned table-row reads and +0x420/+0x424 accesses in
`Stg_path_load_row_and_target`, `St1d_path_step_arc` and
`Stg_path_load_row_position` (shared declaration/member carries, with reread
warnings unchanged); existing link views in `Stg_obj_links_update` and
`Stg_obj_init_links`; child halfword stores (no pair of readers); owner extents
passed to `func_800341BC` and `Chase_init`. No shared header or other st1d file
changes. The survey reaches the end of the file; all remaining groups are kept
under the brief's exclusions or reader rule.

### m7-subrec206 r1

Second pass over `src/ovl/st1d/enemy_shots.c` (54 -> 41 `PS1-layout` lines; 14 raw accesses typed across 3 MATCHING functions, reusing existing shared types on `mml1-1.0`; no new type, field, or header edit):

- `Stg_actor_knockback_step_alt`: typed `ext` (`StgTail348B *`, +0x348) and `ctl` (`StgHitC4 *`, +0xC4) locals and replaced `*(s32 *)ctl = func_8004B414((u8 *)rec)` with `ctl->f0 = func_8004B414((u8 *)rec)` (`StgHitC4.f0`, existing `s32` at +0xC4; baseline MJS `261211-150647-e957c6` shows `sw` at +0xC4 via `$s1`).
- `Stg_sprite_drop_init`: replaced seven raw `u16` accesses at `+0x90`, `+0x92`, `+0x94`, `+0x98` (two stores + one `lhu` read passed to `func_800341BC`), and `+0x9A` with existing `((StgTail90 *)rec)->f90/f92/f94/f98/f9A` (`include/ovl/st1d_decls.h`; baseline MJS `261211-150647-e957c6` shows `sh` at 144/146/148/152/154(s0) and `lhu a1,152(s0)`).
- `Stg_enemy_shot_init`: replaced six raw `u16` stores at `+0x90`, `+0x92`, `+0x94`, `+0x98` (two stores), and `+0x9A` with existing `((StgTail90 *)rec)->f90/f92/f94/f98/f9A` (baseline MJS `261211-150647-e957c6` shows `sh` at 144/146/148/152/154(s0)).

Kept raw (41 `PS1-layout` lines): base casts `ext`/`ctl` in `Stg_actor_knockback_step_alt` (2); mixed-signed colour channels `+0x64..+0x66` in `Stg_actor_knockback_step_alt` (10, `lbu` + `lb`) and `Stg_actor_reaction_step_alt` (12, `lbu` + `lb`; both functions are non-leaf with `$s0` base, so a new file-local view fails `subreclint` [M33] as unproven, as `m7-subrec74` measured); `Stg_actor_reaction_begin_alt` FAKEMATCH body (6, untouched, alongside FAKEMATCH `Subcity_step_actor_choose_turn` and frozen `D_800B51C4` line); comment-only tags in `Stg_actor_reaction_turn_hold_tint_alt` (1, stores only) and `Subcity_start_actor_anim_02` (1, stores only + unsigned `+0xAC` vs signed `anim_id`); owner extents `(u8 *)rec + 0xBC` in `Stg_sprite_drop_init` (1) and `Stg_sprite_drop_step` (1) and `(u8 *)rec + 0x9C` in `Stg_enemy_shot_fly_aimed`, `Stg_enemy_shot_fly_kind1`, `Stg_enemy_shot_fly_kind2` (3); `*(u32 *)((u8 *)rec + 0xBC)` in `Stg_sprite_drop_step` (1, single reader + overlaps `s16 fBC`/`fBE`); `*(u16 *)((u8 *)rec + 0x1E/0x22/0x26)` in `Stg_enemy_shot_init` (3, single reader + upper halves of `StgMove.fix`).

## m7-subrec176 r1: `interactive_object.c` first pass (existing shared members only)

First sub-record pass over `src/ovl/st1d/interactive_object.c` (`PS1-layout` lines
12 -> 9). No new type, field or name: two groups moved to members
`include/ovl/stgrec.h` already holds, at the access's own width and sign.

- `Stg_interactive_object_countdown`: the countdown byte at +0xA (`lbu`, then
  `sb`) is the shared `u8 state` (0x0A) of `StgRec`. Other readers of that byte
  at the same width and sign: `Stg_interactive_object_talk` and
  `Stg_interactive_object_spawn_three` of this file (both `rec->state`), and
  the `rec->state` readers of `enemy_shots.c`.
- `Stg_interactive_object_facing_test`: the eight-byte copy +0x180 -> +0xC4
  before `Actor_probe_target_direction` is `((StgProbeRec *)rec)->probe =
  rec->f180[0]`, the form st0e `ruins_actors.c` and the st0a/st0c/st10/st11
  shooters use (the header's `StgProbeRec` comment names that reader).

Kept raw and tagged: in `Stg_interactive_object_run` the +0x308 byte-pointer
group (the +0x8 and +0x18 owner extents handed to `func_800341BC`; the `s16`
read at +0x16 over the shared `u16 f31E`; the `s32` read at +0x4 over the
`s16` pair f30C/f30E; the word clear at +0x18, NEEDED: `STG_SET_HALF_PAIR`
over `f320.vx/.vy` changes the bytes) and the address of f328 handed to
`func_8003648C`; the `StgHalves308` base cast with its D7 R1 codegen note
(protected); the `StgEffect308` base cast; the `StgPos` copy from +0x310 in
`Stg_interactive_object_destroy` (one reader function; the shared record has
other types there); the two layout comments. The survey reaches the end of the
file.
### m7-subrec206 r1

Second pass over `src/ovl/st1d/enemy_shots.c` (54 -> 41 `PS1-layout` lines; 14 raw accesses typed across 3 MATCHING functions, reusing existing shared types on `mml1-1.0`; no new type, field, or header edit):

- `Stg_actor_knockback_step_alt`: typed `ext` (`StgTail348B *`, +0x348) and `ctl` (`StgHitC4 *`, +0xC4) locals and replaced `*(s32 *)ctl = func_8004B414((u8 *)rec)` with `ctl->f0 = func_8004B414((u8 *)rec)` (`StgHitC4.f0`, existing `s32` at +0xC4; baseline MJS `261211-150647-e957c6` shows `sw` at +0xC4 via `$s1`).
- `Stg_sprite_drop_init`: replaced seven raw `u16` accesses at `+0x90`, `+0x92`, `+0x94`, `+0x98` (two stores + one `lhu` read passed to `func_800341BC`), and `+0x9A` with existing `((StgTail90 *)rec)->f90/f92/f94/f98/f9A` (`include/ovl/st1d_decls.h`; baseline MJS `261211-150647-e957c6` shows `sh` at 144/146/148/152/154(s0) and `lhu a1,152(s0)`).
- `Stg_enemy_shot_init`: replaced six raw `u16` stores at `+0x90`, `+0x92`, `+0x94`, `+0x98` (two stores), and `+0x9A` with existing `((StgTail90 *)rec)->f90/f92/f94/f98/f9A` (baseline MJS `261211-150647-e957c6` shows `sh` at 144/146/148/152/154(s0)).

Kept raw (41 `PS1-layout` lines): base casts `ext`/`ctl` in `Stg_actor_knockback_step_alt` (2); mixed-signed colour channels `+0x64..+0x66` in `Stg_actor_knockback_step_alt` (10, `lbu` + `lb`) and `Stg_actor_reaction_step_alt` (12, `lbu` + `lb`; both functions are non-leaf with `$s0` base, so a new file-local view fails `subreclint` [M33] as unproven, as `m7-subrec74` measured); `Stg_actor_reaction_begin_alt` FAKEMATCH body (6, untouched, alongside FAKEMATCH `Subcity_step_actor_choose_turn` and frozen `D_800B51C4` line); comment-only tags in `Stg_actor_reaction_turn_hold_tint_alt` (1, stores only) and `Subcity_start_actor_anim_02` (1, stores only + unsigned `+0xAC` vs signed `anim_id`); owner extents `(u8 *)rec + 0xBC` in `Stg_sprite_drop_init` (1) and `Stg_sprite_drop_step` (1) and `(u8 *)rec + 0x9C` in `Stg_enemy_shot_fly_aimed`, `Stg_enemy_shot_fly_kind1`, `Stg_enemy_shot_fly_kind2` (3); `*(u32 *)((u8 *)rec + 0xBC)` in `Stg_sprite_drop_step` (1, single reader + overlaps `s16 fBC`/`fBE`); `*(u16 *)((u8 *)rec + 0x1E/0x22/0x26)` in `Stg_enemy_shot_init` (3, single reader + upper halves of `StgMove.fix`).
## m7-subrec197 r1: existing variant damage word

`Stg_actor_variant_step` reuses the existing `StgVariantRec.hit.damage`
(`u32`, owner +0x350) for its two damage-word reads. No new type, field or
symbol name is introduced. The other reader is `Stg_actor_variant_run`,
whose owner-derived tail +0x348 reads the word at tail +8. BASE built-object
survey MJS 261211-123042-b237c0 shows `lw` at object +0x2688 for run and
+0x28F4/+0x29AC for step. Both original expressions are `u32` accesses.
Owner extents, FAKEMATCH bodies, signed colour reloads, protected codegen
lines and shared-header carries remain unchanged.

### m7-subrec202 r1: existing linked-part counter view

`Stg_step_linked_part_damage` reuses its existing `St1dFx308.f42` (`u16`,
view +0x42, owner +0x34A) for the nonzero countdown test and decrement.
Baseline built-object survey MJS `261211-123526-641eec` shows `lhu` at object
+0x9EC and `sh` at +0x9FC, both at owner displacement 842 (0x34A).
The same handler already reads and updates this field as the hit accumulator.
No new field, type or name is introduced. Signed interpretations remain raw;
the existing effect view continues to supply multiple distinct field accesses.
Owner extents, shared descriptors, protected NEEDED lines, signed channel
reloads and every FAKEMATCH/FUNCTIONAL body remain unchanged. The resumed
survey begins with the final three hop handlers (already typed, or protected),
then revisits the earlier carried groups; no further new two-reader field is
asserted by this bounded pass.

### m7-subrec232 r1: variant step f382 stores through the existing tail view

`Stg_actor_variant_step` stores its turn halfword (owner +0x382) three times
through the `sub` cursor (owner +0x348). Those stores now use the existing
st1d view `St1dTail348.f3A` (`s16`, view +0x3A; `include/ovl/st1d_decls.h`,
readers `Stg_actor_update_fade` and `Stg_actor_update_fade_alt`), written as
`((St1dTail348 *)sub)->f3A`, the same cursor-cast form the function already
uses for `((StgPos *)sub)->x`. The raw form was an `s16` halfword store, so
width and sign are unchanged. No new type, field or name.
Kept raw: the `cnt` stores at owner +0x1D8/+0x1DC/+0x1DD (no type on the
branch covers that group; a new file-local one would have only this one
reader function, [M33]); the three `*(SVECTOR *)sub` copies (no SVECTOR
member at tail +0; `StgVariantHit.position` is a `StgPos`); the owner
extents `sub + 8`, `sub + 0x10`, `sub + 0x18`; the word over f08..f0B (WORD
VIEW class, carried); `Stg_actor_approach_aim`'s three `u8` stores at
+0x64..+0x66 (`StgBytes64` is `s8`: cast-sign; `StgVariantRec`'s `u8`
colour bytes belong to the variant actor, not this kind); the
`Stg_actor_hop_step` colour bytes (mixed `lb`/`lbu`, plus the `s16` view
over the `u16` f15E); the signed or descriptor lines the subrec197 pass
listed. FAKEMATCH bodies and protected lines unchanged.

## m7-wordview2 (StgRecPosHalves, 2026-12-13)

- `enemy_shots.c`: the 3 `u16` reads of StgRec's position high halves (+0x1E / +0x22 / +0x26, the integer parts of the 16.16 words `f1C` / `f20` / `f24`) now read `((StgRecPosHalves *)rec)->f1C_hi` / `f20_hi` / `f24_hi`, a view cast over the owner record, still tagged `/* PS1-layout */`; byte-identical (MATCHING kept). Functions: `Stg_enemy_shot_init`.
- Kept raw: none in this file.
- No names changed.

## m7-wordview4 (StgRec words +0x44, +0xBC, +0x374 through StgRecWords, 2026-12-15)

- `linked_obj.c` `Stg_obj_links_check_hit` (the tick word +0x374) and `patrol_actors.c` `Stg_actor_spawn_shot`, `Stg_actor_with_children_frame` (the shot / linked record address +0x374) now go through `((StgRecWords *)rec)->w374` (`lw`/`sw`); `enemy_shots.c` `Stg_sprite_drop_step` tests the mask word +0xBC as `((StgRecWords *)rec)->wBC` (`lw`); still tagged `/* PS1-layout */`; byte-identical (MATCHING kept). No names changed.

## m7-wordview5 (StgRec low halves +0x1C/+0x20/+0x24 and the +0xE6 halfword through StgRecPosHalves, 2026-12-15)

- `key_door.c` `Stg_sprite_fx_fade_grow` and `Stg_sprite_fx_fade_spread`: the `u16` size add at +0x24 (`lhu`/`sh`) now reads `((StgRecPosHalves *)r)->f24_lo`; still tagged `/* PS1-layout */`; byte-identical (MATCHING kept).
- Kept raw (tagged as before): `text.c` `Stg_obj_links_update`: a store into a child record (`u8 *`).
- Members: the view members `f1C_lo`/`f20_lo`/`f24_lo` (`u16`) and `fE4_hi` (`s16`, byte 230) of `StgRecPosHalves` in `include/ovl/stgrec.h`. No names changed.

## m7-pointrow1 (St1d_step_burst_then_fade FAKEMATCH(narrow-latch), 2026-12-17)

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1d 0x80102B54` | `St1d_step_burst_then_fade` | func (FAKEMATCH(narrow-latch)) | m7-pointrow1 r1: was FUNCTIONAL; the body links byte-identical as plain C (`docs/hard/hard-m7-pointrow1.md`, trial b). Name and locals (`row_index`, the u8 row copy under P-Q1) kept. |

### m7-frenb1 r1 (row D)

| Address | Name | Kind | Source |
|---|---|---|---|
| `St1dChan64.f0` | `red` (was `f0`) | field | `.team/m7-renameplan1fix1-r1-report.md` row D (grp2:94); sites: `src/ovl/st1d/gunner_and_patrol.c` |
| `St1dChan64.f1` | `green` (was `f1`) | field | `.team/m7-renameplan1fix1-r1-report.md` row D (grp2:94); sites: `src/ovl/st1d/gunner_and_patrol.c` |
| `St1dChan64.f2` | `blue` (was `f2`) | field | `.team/m7-renameplan1fix1-r1-report.md` row D (grp2:94); sites: `src/ovl/st1d/gunner_and_patrol.c` |
| `St1dChildSpawnRow.f02` | `child_byte_02` (was `f02`) | field | `.team/m7-renameplan1fix1-r1-report.md` row D (grp2:96); sites: `src/ovl/st1d/patrol_actors.c` |
| `St1dChildSpawnRow.f03` | `child_byte_03` (was `f03`) | field | `.team/m7-renameplan1fix1-r1-report.md` row D (grp2:96); sites: `src/ovl/st1d/patrol_actors.c` |
| `St1dChildSpawnRow.f04` | `child_byte_04` (was `f04`) | field | `.team/m7-renameplan1fix1-r1-report.md` row D (grp2:96); sites: `src/ovl/st1d/patrol_actors.c` |
| `St1dChildSpawnRow.f05` | `child_byte_05` (was `f05`) | field | `.team/m7-renameplan1fix1-r1-report.md` row D (grp2:96); sites: `src/ovl/st1d/patrol_actors.c` |
| `St1dChildSpawnRow.f08` | `child_params` (was `f08`) | field | `.team/m7-renameplan1fix1-r1-report.md` row D (grp2:96); sites: `src/ovl/st1d/patrol_actors.c` |
| `St1dFx308.f42` | `flinch_damage` (was `f42`) | field | `.team/m7-renameplan1fix1-r1-report.md` row D (grp2:93); sites: `src/ovl/st1d/gunner_and_patrol.c` |
| `St1dFxGrp.f38` | `effect_offset` (was `f38`) | field | `.team/m7-renameplan1fix1-r1-report.md` row D (grp2:92); sites: `src/ovl/st1d/stage_entry_and_path_actor.c` |
| `St1dFxGrp.f4C` | `countdown` (was `f4C`) | field | `.team/m7-renameplan1fix1-r1-report.md` row D (grp2:92); sites: `src/ovl/st1d/stage_entry_and_path_actor.c` |
| `St1dFxGrp.f52` | `effect_selector` (was `f52`) | field | `.team/m7-renameplan1fix1-r1-report.md` row D (grp2:92); sites: `src/ovl/st1d/stage_entry_and_path_actor.c` |
| `St1dRec328.f08` | `attack` (was `f08`) | field | `.team/m7-renameplan1fix1-r1-report.md` row D (grp2fix1:49); sites: `include/ovl/st1d_decls.h`, `src/ovl/st1d/stage_entry_and_path_actor.c`, `src/ovl/st1d/linked_obj.c` |
| `St1dRec328.f14` | `hit_word` (was `f14`) | field | `.team/m7-renameplan1fix1-r1-report.md` row D (grp2fix1:50); sites: `include/ovl/st1d_decls.h`, `src/ovl/st1d/stage_entry_and_path_actor.c`, `src/ovl/st1d/linked_obj.c` |
| `St1dRec328.f3C` | `turn` (was `f3C`) | field | `.team/m7-renameplan1fix1-r1-report.md` row D (grp2fix1:51); sites: `include/ovl/st1d_decls.h`, `src/ovl/st1d/stage_entry_and_path_actor.c` |
| `St1dRec328.f44` | `children` (was `f44`) | field | `.team/m7-renameplan1fix1-r1-report.md` row D (grp2fix1:52); sites: `include/ovl/st1d_decls.h`, `src/ovl/st1d/stage_entry_and_path_actor.c` |
| `St1dRec328.f4C` | `child_index` (was `f4C`) | field | `.team/m7-renameplan1fix1-r1-report.md` row D (grp2fix1:53); sites: `include/ovl/st1d_decls.h`, `src/ovl/st1d/stage_entry_and_path_actor.c` |
| `Stg1dGrp328C.f04` | `timer` (was `f04`) | field | `.team/m7-renameplan1fix1-r1-report.md` row D (grp2fix1:74); sites: `include/ovl/st1d_decls.h`, `src/ovl/st1d/linked_obj.c` |
| `Stg1dGrp328C.f08` | `attack` (was `f08`) | field | `.team/m7-renameplan1fix1-r1-report.md` row D (grp2fix1:75); sites: `include/ovl/st1d_decls.h`, `src/ovl/st1d/linked_obj.c` |
| `Stg1dGrp328C.f3C` | `turn` (was `f3C`) | field | `.team/m7-renameplan1fix1-r1-report.md` row D (grp2fix1:76); sites: `include/ovl/st1d_decls.h`, `src/ovl/st1d/linked_obj.c` |
| `Stg1dGrp328C.f40` | `link_a` (was `f40`) | field | `.team/m7-renameplan1fix1-r1-report.md` row D (grp2fix1:77); sites: `include/ovl/st1d_decls.h`, `src/ovl/st1d/linked_obj.c` |
| `Stg1dGrp328C.f44` | `link_b` (was `f44`) | field | `.team/m7-renameplan1fix1-r1-report.md` row D (grp2fix1:78); sites: `include/ovl/st1d_decls.h`, `src/ovl/st1d/linked_obj.c` |
| `Stg1dGrp328C.f48` | `link_c` (was `f48`) | field | `.team/m7-renameplan1fix1-r1-report.md` row D (grp2fix1:79); sites: `include/ovl/st1d_decls.h`, `src/ovl/st1d/linked_obj.c` |
| `Stg1dGrp328C.f54` | `shot` (was `f54`) | field | `.team/m7-renameplan1fix1-r1-report.md` row D (grp2fix1:80); sites: `include/ovl/st1d_decls.h`, `src/ovl/st1d/linked_obj.c` |
| `Stg1dGrp328D.f06` | `drop_row` (was `f06`) | field | `.team/m7-renameplan1fix1-r1-report.md` row D (grp2fix1:59); sites: `include/ovl/st1d_decls.h`, `src/ovl/st1d/linked_obj.c` |
| `Stg1dGrp328D.f38` | `defeat_timer` (was `f38`) | field | `.team/m7-renameplan1fix1-r1-report.md` row D (grp2fix1:63); sites: `include/ovl/st1d_decls.h`, `src/ovl/st1d/linked_obj.c` |
| `Stg1dGrp328D.f3C` | `turn` (was `f3C`) | field | `.team/m7-renameplan1fix1-r1-report.md` row D (grp2fix1:64); sites: `include/ovl/st1d_decls.h`, `src/ovl/st1d/linked_obj.c` |
| `Stg1dGrp328D.f44` | `link_b` (was `f44`) | field | `.team/m7-renameplan1fix1-r1-report.md` row D (grp2fix1:66); sites: `include/ovl/st1d_decls.h`, `src/ovl/st1d/linked_obj.c` |
| `Stg1dGrp328D.f48` | `link_c` (was `f48`) | field | `.team/m7-renameplan1fix1-r1-report.md` row D (grp2fix1:67); sites: `include/ovl/st1d_decls.h`, `src/ovl/st1d/linked_obj.c` |
| `Stg1dGrp328D.f50` | `burst` (was `f50`) | field | `.team/m7-renameplan1fix1-r1-report.md` row D (grp2fix1:68); sites: `include/ovl/st1d_decls.h`, `src/ovl/st1d/linked_obj.c` |
| `Stg1dGrp328D.f0A` | `timer` (was `f0A`) | field | `.team/m7-renameplan2-r1-report.md` row D+ (hdr3:192–206); sites: `include/ovl/st1d_decls.h`, `src/ovl/st1d/linked_obj.c` |

### m7-frenb1 r1 (row 1a)

| Address | Name | Kind | Source |
|---|---|---|---|
| `StgTmr.f0` | `state_timer` (was `f0`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 1a (st1a:130); sites: `src/ovl/st1d/gunner_and_patrol.c` |
| `StgTmr.f2` | `step_count` (was `f2`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 1a (st1a:131); sites: `src/ovl/st1d/gunner_and_patrol.c` |
| `StgTmr.f4` | `fx_wait` (was `f4`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 1a (st1a:132); sites: `src/ovl/st1d/gunner_and_patrol.c` |
| `StgTmr.f5` | `burst_count` (was `f5`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 1a (st1a:133); sites: `src/ovl/st1d/gunner_and_patrol.c` |
| `StgTmr.f6` | `volley_index` (was `f6`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 1a (st1a:134); sites: `src/ovl/st1d/gunner_and_patrol.c` |

### m7-frenb3 r1 (row 09)

| Address | Name | Kind | Source |
|---|---|---|---|
| `Stg02Timer.f08` | `attack` (was `f08`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 09 (st09:97); sites: `src/ovl/st09/stage_entry_and_linked_chaser.c`, `src/ovl/st1d/linked_obj.c` |
| `Stg02Timer.f14` | `hit` (was `f14`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 09 (st09:99); sites: `src/ovl/st09/stage_entry_and_linked_chaser.c`, `src/ovl/st1d/linked_obj.c` |
| `Stg02Timer.f18` | `near_slots` (was `f18`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 09 (st09:100); sites: `src/ovl/st09/stage_entry_and_linked_chaser.c`, `src/ovl/st1d/linked_obj.c` |
| `Stg02Timer.fC` | `near_pos` (was `fC`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 09 (st09:98); sites: `src/ovl/st09/stage_entry_and_linked_chaser.c`, `src/ovl/st1d/linked_obj.c` |
| `Stg09Grp328D.f04` | `timer` (was `f04`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 09 (st09:141); sites: `src/ovl/st09/stage_entry_and_linked_chaser.c`, `src/ovl/st1d/linked_obj.c` |
| `Stg09Grp328D.f08` | `attack` (was `f08`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 09 (st09:142); sites: `src/ovl/st09/stage_entry_and_linked_chaser.c`, `src/ovl/st1d/linked_obj.c` |
| `Stg09Grp328D.f58` | `target` (was `f58`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 09 (st09:143); sites: `src/ovl/st09/stage_entry_and_linked_chaser.c`, `src/ovl/st1d/linked_obj.c` |
| `Stg09Grp328D.f5C` | `move_hits` (was `f5C`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 09 (st09:144); sites: `src/ovl/st09/stage_entry_and_linked_chaser.c`, `src/ovl/st1d/linked_obj.c` |
| `Stg1dGrp328E.f36` | `pick_delay` (was `f36`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 09 (st09:106); sites: `src/ovl/st09/stage_entry_and_linked_chaser.c`, `src/ovl/st1d/linked_obj.c` |
| `Stg1dGrp328E.f3C` | `turn` (was `f3C`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 09 (st09:107); sites: `src/ovl/st09/stage_entry_and_linked_chaser.c`, `src/ovl/st1d/linked_obj.c` |
| `Stg1dGrp328E.f40` | `link_a` (was `f40`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 09 (st09:108); sites: `src/ovl/st09/stage_entry_and_linked_chaser.c`, `src/ovl/st1d/linked_obj.c` |
| `Stg1dGrp328E.f44` | `link_b` (was `f44`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 09 (st09:109); sites: `src/ovl/st09/stage_entry_and_linked_chaser.c`, `src/ovl/st1d/linked_obj.c` |
| `Stg1dGrp328E.f48` | `link_c` (was `f48`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 09 (st09:110); sites: `src/ovl/st09/stage_entry_and_linked_chaser.c`, `src/ovl/st1d/linked_obj.c` |
| `Stg1dGrp328E.f54` | `shot` (was `f54`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 09 (st09:111); sites: `src/ovl/st09/stage_entry_and_linked_chaser.c`, `src/ovl/st1d/linked_obj.c` |
| `Stg1dGrp328E.f58` | `target` (was `f58`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 09 (st09:112); sites: `src/ovl/st09/stage_entry_and_linked_chaser.c`, `src/ovl/st1d/linked_obj.c` |
| `Stg1dGrp328E.f5C` | `move_hits` (was `f5C`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 09 (st09:113); sites: `src/ovl/st09/stage_entry_and_linked_chaser.c`, `src/ovl/st1d/linked_obj.c` |

### m7-frenb4 r1 (row h1D)

| Address | Name | Kind | Source |
|---|---|---|---|
| `St1dFx3E0.f426` | `turn_rate` (was `f426`) | field | `.team/m7-renameplan2-r1-report.md` row h1D (hdr3:49–68); sites: `include/ovl/stgrec.h`, `src/ovl/st1d/stage_entry_and_path_actor.c` |
| `St1dFx3E0.f428` | `angle` (was `f428`) | field | `.team/m7-renameplan2-r1-report.md` row h1D (hdr3:49–68); sites: `include/ovl/stgrec.h`, `src/ovl/st1d/stage_entry_and_path_actor.c` |
| `St1dFx3E0.f42A` | `radius` (was `f42A`) | field | `.team/m7-renameplan2-r1-report.md` row h1D (hdr3:49–68); sites: `include/ovl/stgrec.h`, `src/ovl/st1d/stage_entry_and_path_actor.c` |
| `St1dFx3E0.f42C` | `timer` (was `f42C`) | field | `.team/m7-renameplan2-r1-report.md` row h1D (hdr3:49–68); sites: `include/ovl/stgrec.h`, `src/ovl/st1d/stage_entry_and_path_actor.c` |
| `St1dFx3E0.f42E` | `spawn_timer` (was `f42E`) | field | `.team/m7-renameplan2-r1-report.md` row h1D (hdr3:49–68); sites: `include/ovl/stgrec.h`, `src/ovl/st1d/stage_entry_and_path_actor.c` |
| `St1dFx3E0.f430` | `wait_timer` (was `f430`) | field | `.team/m7-renameplan2-r1-report.md` row h1D (hdr3:49–68); sites: `include/ovl/stgrec.h`, `src/ovl/st1d/stage_entry_and_path_actor.c` |
| `St1dFx3E0.f432` | `random` (was `f432`) | field | `.team/m7-renameplan2-r1-report.md` row h1D (hdr3:49–68); sites: `include/ovl/stgrec.h`, `src/ovl/st1d/stage_entry_and_path_actor.c` |
| `St1dFx3E0.f434` | `stagger_damage` (was `f434`) | field | `.team/m7-renameplan2-r1-report.md` row h1D (hdr3:49–68); sites: `include/ovl/stgrec.h`, `src/ovl/st1d/stage_entry_and_path_actor.c` |
| `St1dFx3E0.f58` | `path_row` (was `f58`) | field | `.team/m7-renameplan2-r1-report.md` row h1D (hdr3:49–68); sites: `include/ovl/stgrec.h`, `src/ovl/st1d/stage_entry_and_path_actor.c` |
| `St1dFx3E0.f59` | `child_id` (was `f59`) | field | `.team/m7-renameplan2-r1-report.md` row h1D (hdr3:49–68); sites: `include/ovl/stgrec.h`, `src/ovl/st1d/stage_entry_and_path_actor.c` |
| `St1dFx3E0.f5A` | `link_id` (was `f5A`) | field | `.team/m7-renameplan2-r1-report.md` row h1D (hdr3:49–68); sites: `include/ovl/stgrec.h`, `src/ovl/st1d/stage_entry_and_path_actor.c` |
| `St1dFx3E0.f5B` | `damage_phase` (was `f5B`) | field | `.team/m7-renameplan2-r1-report.md` row h1D (hdr3:49–68); sites: `include/ovl/stgrec.h`, `src/ovl/st1d/stage_entry_and_path_actor.c` |
| `St1dFx3E0.f5C` | `max_children` (was `f5C`) | field | `.team/m7-renameplan2-r1-report.md` row h1D (hdr3:49–68); sites: `include/ovl/stgrec.h`, `src/ovl/st1d/stage_entry_and_path_actor.c` |
| `St1dGrpC4.f4` | `near_attr` (was `f4`) | field | `.team/m7-renameplan2-r1-report.md` row h1D (hdr5:23); sites: `include/ovl/st1d_decls.h`, `src/ovl/st1d/patrol_actors.c`, `src/ovl/st1d/gunner_and_patrol.c` |
| `St1dGrpC4.f6` | `hit_flags` (was `f6`) | field | `.team/m7-renameplan2-r1-report.md` row h1D (hdr5:23); sites: `include/ovl/st1d_decls.h`, `src/ovl/st1d/patrol_actors.c`, `src/ovl/st1d/gunner_and_patrol.c` |
| `St1dSnd64.f0` | `red` (was `f0`) | field | `.team/m7-renameplan2-r1-report.md` row h1D (hdr5:22); sites: `include/ovl/st1d_decls.h`, `src/ovl/st1d/patrol_actors.c`, `src/ovl/st1d/gunner_and_patrol.c` |
| `St1dSnd64.f2` | `blue` (was `f2`) | field | `.team/m7-renameplan2-r1-report.md` row h1D (hdr5:22); sites: `include/ovl/st1d_decls.h`, `src/ovl/st1d/patrol_actors.c`, `src/ovl/st1d/gunner_and_patrol.c` |
| `St1dSnd64.f3` | `sound_latch` (was `f3`) | field | `.team/m7-renameplan2-r1-report.md` row h1D (hdr5:22); sites: `include/ovl/st1d_decls.h`, `src/ovl/st1d/patrol_actors.c`, `src/ovl/st1d/gunner_and_patrol.c` |
| `St1dTail348.f3A` | `turn_step` (was `f3A`) | field | `.team/m7-renameplan2-r1-report.md` row h1D (hdr5:33); sites: `include/ovl/st1d_decls.h`, `src/ovl/st1d/patrol_actors.c`, `src/ovl/st1d/gunner_and_patrol.c` |
| `St1dTail348.f3E` | `cooldown` (was `f3E`) | field | `.team/m7-renameplan2-r1-report.md` row h1D (hdr5:33); sites: `include/ovl/st1d_decls.h`, `src/ovl/st1d/patrol_actors.c`, `src/ovl/st1d/gunner_and_patrol.c` |
| `StgActTail.f64` | `heading` (was `f64`) | field | `.team/m7-renameplan2-r1-report.md` row h1D (hdr5:32); sites: `include/ovl/stgacttail.h`, `src/ovl/st1d/gunner_and_patrol.c` |
| `StgActTail.f6C` | `flags` (was `f6C`) | field | `.team/m7-renameplan2-r1-report.md` row h1D (hdr5:32); sites: `include/ovl/stgacttail.h`, `src/ovl/st1d/gunner_and_patrol.c` |

### m7-frenb4 r1 (row hSTG)

| Address | Name | Kind | Source |
|---|---|---|---|
| `StgBox318.f0` | `x` (was `f0`) | field | `.team/m7-renameplan2-r1-report.md` row hSTG (hdr4:236–246); sites: `include/ovl/stgrec.h`, `src/ovl/st1d/street_messages.c` |
| `StgBox318.f2` | `y` (was `f2`) | field | `.team/m7-renameplan2-r1-report.md` row hSTG (hdr4:236–246); sites: `include/ovl/stgrec.h`, `src/ovl/st1d/street_messages.c` |
| `StgBytes64.f0` | `red` (was `f0`) | field | `.team/m7-renameplan2-r1-report.md` row hSTG (hdr5:20); sites: `include/ovl/stgrec.h`, `src/ovl/st1d/patrol_actors.c`, `src/ovl/st1d/gunner_and_patrol.c` |
| `StgBytes64.f1` | `green` (was `f1`) | field | `.team/m7-renameplan2-r1-report.md` row hSTG (hdr5:20); sites: `include/ovl/stgrec.h`, `src/ovl/st1d/patrol_actors.c`, `src/ovl/st1d/gunner_and_patrol.c` |
| `StgBytes64.f2` | `blue` (was `f2`) | field | `.team/m7-renameplan2-r1-report.md` row hSTG (hdr5:20); sites: `include/ovl/stgrec.h`, `src/ovl/st1d/patrol_actors.c`, `src/ovl/st1d/gunner_and_patrol.c` |
| `StgHitC4.f0` | `contact_result` (was `f0`) | field | `.team/m7-renameplan2-r1-report.md` row hSTG (hdr5:29); sites: `include/ovl/stgrec.h`, `src/ovl/st1d/patrol_actors.c`, `src/ovl/st1d/gunner_and_patrol.c`, `src/ovl/st1d/enemy_shots.c` |
| `StgHitC4.f4` | `hit_mask` (was `f4`) | field | `.team/m7-renameplan2-r1-report.md` row hSTG (hdr5:29); sites: `include/ovl/stgrec.h`, `src/ovl/st1d/patrol_actors.c`, `src/ovl/st1d/gunner_and_patrol.c`, `src/ovl/st1d/enemy_shots.c` |

### m7-frenb4 r1 (row hFX)

| Address | Name | Kind | Source |
|---|---|---|---|
| `StgFx.kind` | `flag` (was `kind`) | field | `.team/m7-renameplan2-r1-report.md` row hFX (hdr2:52–63); sites: `include/ovl/stgrec.h`, `src/ovl/st1d/stage_entry_and_path_actor.c`, `src/ovl/st1d/linked_obj.c`, `src/ovl/st1d/patrol_actors.c`, `src/ovl/st1d/gunner_and_patrol.c`, `src/ovl/st1d/enemy_shots.c`, `src/ovl/st1d/key_door.c`, `src/ovl/st1d/interactive_object.c` |
| `StgFx.f2` | `kind` (was `f2`) | field | `.team/m7-renameplan2-r1-report.md` row hFX (hdr2:52–63); sites: `include/ovl/stgrec.h`, `src/ovl/st1d/stage_entry_and_path_actor.c`, `src/ovl/st1d/linked_obj.c`, `src/ovl/st1d/patrol_actors.c`, `src/ovl/st1d/gunner_and_patrol.c`, `src/ovl/st1d/enemy_shots.c`, `src/ovl/st1d/interactive_object.c` |
| `StgFx.f38` | `pos` (was `f38`) | field | `.team/m7-renameplan2-r1-report.md` row hFX (hdr2:52–63); sites: `include/ovl/stgrec.h`, `src/ovl/st1d/stage_entry_and_path_actor.c`, `src/ovl/st1d/linked_obj.c`, `src/ovl/st1d/patrol_actors.c`, `src/ovl/st1d/gunner_and_patrol.c`, `src/ovl/st1d/enemy_shots.c`, `src/ovl/st1d/interactive_object.c` |

### m7-frenb4 r1 (row hTAIL)

| Address | Name | Kind | Source |
|---|---|---|---|
| `StgTail348B.f3C` | `patrol_count` (was `f3C`) | field | `.team/m7-renameplan2-r1-report.md` row hTAIL (hdr5:26); sites: `include/ovl/stgrec.h`, `src/ovl/st1d/gunner_and_patrol.c`, `src/ovl/st1d/enemy_shots.c` |
| `StgTail348B.f3D` | `countdown` (was `f3D`) | field | `.team/m7-renameplan2-r1-report.md` row hTAIL (hdr5:26); sites: `include/ovl/stgrec.h`, `src/ovl/st1d/gunner_and_patrol.c`, `src/ovl/st1d/enemy_shots.c` |

### m7-frenb4 r1 (row R5)

| Address | Name | Kind | Source |
|---|---|---|---|
| `StgBurst.fF` | `shot_kind` (was `fF`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R5 (F192); sites: `include/ovl/st1d_decls.h`, `src/ovl/st1d/gunner_and_patrol.c` |
| `StgBurstSub.f6A` | `spread_seed` (was `f6A`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R5 (F193); sites: `include/ovl/st1d_decls.h`, `src/ovl/st1d/gunner_and_patrol.c` |

### m7-frenb4 r1 (row T+)

| Address | Name | Kind | Source |
|---|---|---|---|
| `StgTail90.f90` | `sample_x` (was `f90`) | field | `.team/m7-renameplan2-r1-report.md` row T+ (hdr3:165–176); sites: `include/ovl/st1d_decls.h`, `src/ovl/st1d/enemy_shots.c` |
| `StgTail90.f92` | `sample_y` (was `f92`) | field | `.team/m7-renameplan2-r1-report.md` row T+ (hdr3:165–176); sites: `include/ovl/st1d_decls.h`, `src/ovl/st1d/enemy_shots.c` |
| `StgTail90.f94` | `sample_z` (was `f94`) | field | `.team/m7-renameplan2-r1-report.md` row T+ (hdr3:165–176); sites: `include/ovl/st1d_decls.h`, `src/ovl/st1d/enemy_shots.c` |
| `StgTail90.f96` | `shape_u` (was `f96`) | field | `.team/m7-renameplan2-r1-report.md` row T+ (hdr3:165–176); sites: `include/ovl/st1d_decls.h`, `src/ovl/st1d/enemy_shots.c` |
| `StgTail90.f97` | `shape_v` (was `f97`) | field | `.team/m7-renameplan2-r1-report.md` row T+ (hdr3:165–176); sites: `include/ovl/st1d_decls.h`, `src/ovl/st1d/enemy_shots.c` |
| `StgTail90.f98` | `base_radius` (was `f98`) | field | `.team/m7-renameplan2-r1-report.md` row T+ (hdr3:165–176); sites: `include/ovl/st1d_decls.h`, `src/ovl/st1d/enemy_shots.c` |
| `StgTail90.f9A` | `frame_phase` (was `f9A`) | field | `.team/m7-renameplan2-r1-report.md` row T+ (hdr3:165–176); sites: `include/ovl/st1d_decls.h`, `src/ovl/st1d/enemy_shots.c` |
