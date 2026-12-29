# Names: st0c

Part of `docs/naming.md` (split by tools/namingsplit.py, m7-namesplit1): the name rows of st0c, each under the heading and table header it had there; the prose of a section is in `docs/naming/notes.md`. A new row goes under its task's heading (add the heading and the table header when the section is new). A link `naming-log.md#x` in a row names a section now in `docs/naming-log/<unit>.md`.

## Names

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0c 0x8010B028` | `St0c_dispatch_sprite_fx` (was `func_8010B028`) | func | Applied by m7-stgfam5plus6 r1; [source proposal and behaviour](../naming-log/st1a.md#m7-stgfam5plus6-r1-dispatch). Table `D_8010D808` (8010D808): `Stg_sprite_fx_init`, `Stg_sprite_fx_fade_grow`, `Stg_sprite_fx_brighten`, `Stg_sprite_fx_fade_shrink`, `Stg_sprite_fx_fade_spread`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st0c 0x80100168` | `Stg_step_subgate_entry_scene` | func | Behaviour. `D_8010BE80` row 0; spawns the entrance scene actors, advances dialogue, and switches the camera once the player crosses the Z trigger. st0c is South Cardon / Cardon Forest Sub-Gate in `docs/stages.md`. |
| `st0c 0x80100A40` | `Stg_finish_subgate_entry_scene` | func | Behaviour. `D_8010BE80` row 2, selected by the CD-skip path in row 0; sets the final view and lead actor state, releases player control and ends the scene. |
| `st0c 0x80101E90` | same | func | kept for now, proposed `Stg_actor_shadow_step` |
| `st0c 0x8010CE80` | `St0c_shadow_handlers` | data | m7-names64 r1 |
| `st0c 0x8010A5E0` | `Stg_shot_init` (was `func_8010A5E0`) | func | behaviour: shot initialization, random aim spread, matrix and velocity, effect and nearby registration; MATCHING family of st05 Stg_shot_init (identical asm, `tools/families.py`; the last `func_` copy; m7-names45 r1) |

### The headers-pass-15 st0c conversions (m7-headers15 r1, 2026-10-16): names kept

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `st0c 0x80105CA8` | same | func | kept: the step handler of a stage object that talks to the player, the same function as `st03 0x8010BF4C` (init, ready wait, turn toward the player with `func_80031BEC`, sound 0x2A and animation 8, a wait for `D_80098A58` bit 27, a final wait for `func_8003A13C`); which object it drives was not seen. Parameter `obj`, local `turn` (the signed turn `func_80031BEC` returns; r2: was `temp_v0`) (the second argument the first draft carried was dropped: the handler table calls it with the record alone, tablecheck); the comment above the function describes it. `func_80105794` is typed `void (StgRec *)` in the three st0c files that declare it |
| `st0c 0x80102370` | same | func | kept: the one-shot hop of a stage object (the same function as `st05 0x8010C8A0`: animations 0x25..0x28, a short arc with a wall check on hit bits 0xF00 and a ground check on 0x1000, then flags `0x109` and `f110` = 6); which object it drives was not seen. Parameter `obj`; locals `sub`, `left1`..`left4` (the countdown after its decrement), `step`, `hit`; the comment above the function describes it |
| `st0c 0x8010B064` | same | func | kept: the set-up step of a short stage effect (the same function as `st10 0x8010EB64`), an `StgFx` slot filled by its sub-type byte (shape word, colour word, size bytes, lifetime, next state; sub-type 3 takes its lifetime and a new `f0C` from the byte triples `D_801000E4`/`D_801000E8`); the effect was not identified. Parameter `rec` with the `fx` view, local `tables` (the two byte triples copied to the stack; r2: was `sp`); the comment above the function describes it. The `Tri3` typedef and the two externs are local to the file as in st10 |
| `st0c 0x8010BBD4` | same | func | kept: the step of a scene object that takes the player over for a short sequence (the same function as `st10 0x8010DFB8`: player animations 0x34/0x35, a matrix turn while `D_80098A58` bit 27 is set, an effect and a sound from the tables `D_8010D8F0`/`D_8010D8B0`); which scene it belongs to was not seen. Parameter `obj`, locals `pl`, `sc`, `m`, `n`, `fl`; the comment above the function describes it |
| `st0c 0x801019A8` | `Stg_stage_start_step` since m7-stgunblock6 r1 (with st0b 0x80118D40; see its section at the end), kept until then | func | kept: the step handler of the stage-start scene (the same function as `st0b 0x80118D40`: queues the stage's CD file, waits, runs the record's handler table, copies the player's saved position into the camera words and sets camera mode 2 with the stage's fixed camera); no honest short name for the scene yet. Parameter `hdl`; the comment above the function describes it |
| `st0c 0x80102568` | same | func | kept: the state handler of a stage object that launches itself, hops and spawns four effects from a vector table (the same function as `st11 0x80100EA4`, which has the same comment); which object it is was not seen. Parameter `obj`, locals `sub` (the group at +0x348, `StgSubHit`), `i`, `hit`, `r`, `fx`; the comment above the function describes it. The `StgSubHit` typedef moved above the function (it was not in st0c yet) |
| `st0c 0x80109B1C` | same | func | kept: the mode-driven behaviour step of a stage object (a mode byte at +0xEC: 2, 5, 7, 10, 12, 13; waits on `D_80098A58` bit 27 and on flag bits of the byte at +0xEE, plays effects 0x17B..0x17E and sounds, calls `func_8010979C`); no twin in another overlay (the `st08` function of the same address is an unrelated wrapper), which object it is was not seen. Parameter `obj`, locals `sub` (the bytes at +0xCC), `st`, `dist`; the comment above the function describes it. Matching form: the state chain of mode 2 is an `if`/`else` on a `u8` copy |

### The T9zl conversions (m7-card-t9zl r1, 2026-10-18): names kept

| Old | New | Kind | Why |
|---|---|---|---|
| `st0c 0x80107E84`, `st0a 0x8010AF04`, `st10 0x80107BA8`, `st11 0x801067C0` | same | func | kept: the per-frame step of an actor with a timer at `f36C` and a probe by `func_80030628` |
| `st0c 0x80107640`, `st0a 0x8010A6C0`, `st10 0x80107364`, `st11 0x80105F7C` | same | func | kept: the per-frame step of an actor with two probes (`func_80030628`, `func_80030418`), a cooldown at +0x2E8+0x53 and an attack state 3 |

### T9zz (m7-card-t9zz)

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x80105620` (st0c) | `Stg_player_in_front_box` | func | as st05's (T9zv): behaviour, the player stands inside a box centred `ahead` position units in front of the object along its heading, half-width `margin`. MATCHING; renamed in the t9zz review P3 (its ten callers' formlint findings resolved in the same commit) |

### m7-farmhits25 (2026-10-27)

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `st0c 0x8010B064` | same | func | kept: set-up of a short effect by sub-type `f3` (the same function as st10 `func_8010EB64`); the effect is unknown. Parameter `rec`, local `fx`; table copies `lifetimes` (`D_801000E4`, read by `f0C`) and `next_f0C` (`D_801000E8`, read by `f0C`) |
| `st0c 0x80101000` | `Stg_step_subgate_flag_transition` | func | st0c D_8010C848[3][0] via the row at 0x8010C7C8; starts transition 0x1E and waits on scene flag 0x30; South Cardon / Cardon Forest Sub-Gate in docs/stages.md |

### m7-stageasm27-r2 naming pass

| `st0c 0x80103990` | `Stg_near_mode2_pick` (was `func_`) | func | m7-stgname4 r1: behaviour: state 1 of the near-actor mode-2 table (Stg_near_mode2_run): draws a step from D_8010D54C (rand): 0 walk (state 2 or 3 by f35E; run speed and animation 2 with f0D mask 0x08, else walk), 1 pause (state 4, idle animation), 2 turn around (f364 = f56 + 0x800, state 5); sets the countdown f350 from a random entry of the chosen D_8010D55C row. FAKEMATCH(countdown-row): rename only, body unchanged |
| `st0c 0x80101E90` | `Stg_actor_shadow_step` (was `func_`) | func | m7-stgname5 r1: behaviour: st0c's copy (identical asm, FAKEMATCH, rename only) of `Stg_actor_shadow_step`: slot 1 of st0c's shadow actor table (slot 2 the 32-byte release), the slot st10's copy holds in D_80113E84 |

### m7-stgfn2 r1: stage FUNCTIONAL functions named

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0c 0x8010A0B4`, `st12 0x80107668`, `st1b 0x8010AAC0` | `Stg_route_actor_check_links` (was `func_`) | func | m7-stgname7 r1: behaviour: for the four record words +0xCC, +0xD0, +0xD4, +0xD8 of the route actor, clears bit 0x1, 0x2, 0x4 or 0x8 of the byte +0xEE when byte 2 of the record it points to is no longer 0x33; `Stg_route_actor_step` calls it on each frame where f0C == 0, before the f09 mode handler. The st03, st05, st06, st08 and st19 copies keep their address names (their callers' files have another lane's open claim). |

### m7-stgpair1 r1: stage families of 2 or 3 copies named

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0c 0x80108C40`, `st11 0x80107104` | `Stg_sprite_drop_run` (was `func_`) | func | m7-stgname8 r1: behaviour: entry 1 of the overlay's object-kind table (st0c D_8010C200, st11 D_80109584): copies pos, fix and rot to the previous-frame copies and runs state f08 of the sprite object's table (st0c D_8010D6F0, st11 D_8010A478: `Stg_sprite_drop_init`, `_step`, `_end`). Same 156 B asm family as `Stg_npc_rise_away_run`. The st05, st0b, st10, st17 and st19 copies were named later in this range (the `st05 0x801204C4` row); the st0a (`func_8010FCB8`, `shots_and_particles.c`), st1a (`func_8011F4DC`, `boss_and_shots.c`) and st1d (`func_8010F918`, `enemy_shots.c`) copies keep their address names under open lane1/lane4 claims (m7-stgname8fix r1); proposal: the same name. |
| `st0c 0x80101D04` | `Stg_hopper_init` (proposed) | func | m7-stgname8 r1: behaviour: the st0c copy of the hopper family (st05/st06/st0a/st10/st11 named); a same-function line in its comment. m7-stgname8fix r1: taken back, farmhits m7-stgsingle1 claims st0c `text.c` (open on master), so the copy keeps its address name (proposal). |
| `st0c 0x801021A0` | `Stg_hopper_hop_short` (proposed) | func | m7-stgname8 r1: behaviour: the st0c copy of the hopper family (st05/st06/st0a/st10/st11 named); a same-function line in its comment. m7-stgname8fix r1: taken back, farmhits m7-stgsingle1 claims st0c `text.c` (open on master), so the copy keeps its address name (proposal). |
| `st0c 0x80102568` | `Stg_hopper_bounce_drop` (was `func_80102568`) | func | m7-stgname8 r1 proposal, applied by m7-stgapply77 r1 after the merged hopper repair and historical-claim clearance: the st0c copy of the hopper family (st05/st06/st0a/st10/st11 named); mode 3 bounces, drops pickups on landing and places vertex sparkles. Negative Y is upward. See the same-function comment and m7-stgapply77 report. |
| `st0c 0x80102134` | `Stg_hopper_wait_hit` | func | Applied by m7-stgapply55 r1 (ruling 23; family 185, the last copy of the family; renamed by m7-stgapply48 r1 and reverted there for a formlint NEEDED without a comment, which 0b6cc16743 commented; m7-stgsingle1 is done). m7-stgname8 r1: behaviour: the st0c copy of the hopper family (st05/st06/st0a/st10/st11 named); a same-function line in its comment. m7-stgname8fix r1: taken back, farmhits m7-stgsingle1 claims st0c `text.c` (open on master), so the copy keeps its address name (proposal). |
| `st0c 0x80105794` | `Stg_talk_npc_setup` (proposed) | func | m7-stgname8 r1: behaviour: the copies left of the named family (st10 and the others named earlier); a same-function line in each comment. m7-stgname8fix r1: taken back, farmhits m7-stgsingle1 claims st0c `text.c` (open on master), so the copy keeps its address name (proposal). |
| `st0c 0x801056C8` | `Stg_actor_slot_run` (proposed) | func | m7-stgname8 r1: behaviour: the copies left of the named family (st10 and the others named earlier); a same-function line in each comment. m7-stgname8fix r1: taken back, farmhits m7-stgsingle1 claims st0c `text.c` (open on master), so the copy keeps its address name (proposal). |
| `st0c 0x801028DC` | `Stg_hopper_chase_player` (proposed) | func | m7-stgname8 r1: behaviour: the st0c copy (FAKEMATCH; rename only) of the hopper family (st05/st06/st0a/st10/st11 named; st0c's other hopper handlers named earlier in this range); a same-function line in its comment. m7-stgname8fix r1: taken back, farmhits m7-stgsingle1 claims st0c `text.c` (open on master), so the copy keeps its address name (proposal). |

### m7-stgpair3 r1: stage families of 2 or 3 copies named

| `st0c:func_801010AC` | `St0c_step_flag_28_transition` | func | Behaviour (m7-stgsingle9 r1). D_8010C7C8[1] calls the transition initializer func_8001DDE4 with mode 0x18 when story flag 0x28 is set. |

### m7-stgpair2 r1: stage families of 2 or 3 copies named

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0c 0x801008FC` | `Stg_step_subgate_entry_scene_handoff` (was `func_801008FC`) | func | Behaviour (m7-stgsingle18 r1). Row 1 of the Sub-Gate entry scene table D_8010BE80, between Stg_step_subgate_entry_scene (row 0) and the skip path's Stg_finish_subgate_entry_scene (row 2). Requests fade 0xA, fills the entry request (D_800C356C = 1, stage 3, entry 1, as MainGate_set_stage1A_entry_request lays it out), then on request state 2 ends the scene and returns player control. Near copies with other targets: st0c 80109668, st08 8010AD94, st12 80106C1C, st19 8010B340, st1b 8010A074 (0.949, opcode shape). |
| `st0c 0x801012D4` | `St0c_flag_1FF_set_with_flag_21B_spawn` (was `func_801012D4`) | func | Behaviour (m7-stgsingle18 r1). Area 0 of the flag table D_8010C888, whose other areas are Stg_flag_1FF_set (lane6 m7-stgname1). With D_800989FC byte 0 clear, flag 0x21B set and 0x22A clear it spawns D_8010D874 through func_8001EB98 (Scene_spawn_preserving_slot, proposal); it always sets 0x1FF and returns 0. |
| `st0c 0x80100ED4` | `St0c_spawn_area_record_and_swap_tile_node` (was `func_80100ED4`) | func | Behaviour (m7-stgsingle18 r1). Area 0 of the South Cardon area table D_8010C798 (D_8010C848[0]; its other areas are Scene_idle_handler). On step 0 it spawns D_8010CB70 through func_8001EAE8 (Scene_spawn_record, proposal), clears bit 0x20 of its byte +6, and calls func_8003AC9C (Stage_idx_swap_node, proposal) for the tile under (0xB00, 0, 0x900) with key 0xE0100. |

### m7-stgname10 r1: stage families of 4 or more copies named (the hopping +0x328 actor)

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0c 0x801028DC` | `Stg_hopper_chase_player` (proposal, not renamed) | func (FAKEMATCH) | m7-stgname10fix r1: the st0c copy of the hopper family that stgname6 named (st05, st06, st0a, st10, st11; identical asm, `tools/families.py`). The r1 rename is reverted: at its parent `docs/claims.md` held two open farmhits (lane1) m7-stgsingle1 r1 rows on st0c `text.c`, and its FAKEMATCH rename history had no scoped proof (review m7-stgname10 r1 #1, #2). File: `src/ovl/st0c/subgate_scene_and_near_actors.c`. Owner: farmhits (lane1) holds the file; the rename comes back in a later stgname round after m7-stgsingle1 is released (its `docs/claims.md` rows closed at or before the rename's parent). |

### m7-stgpair6 r1: proposals for stage families of 2 or 3 copies (ruling 21: no code change)

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0c:func_8010B838` | `Stg_hold_marker_init` | func | named by m7-stgapply8 r1 (all 3 copies; the proposal of m7-stgpair6 r1, source below; ruling 23; m7-stgapply3 r1 applied and reverted it before). m7-stgpair6 r1 (688 B, 3 copies): behaviour: step 0 of the f08 table (st0c `D_8010D848[0]`, st10 `D_801149A8[0]`, st11 `D_8010E178[0]`), whose step 2 is the player-hold step (st0c 0x8010BBD4, st10 0x8010DFB8, st11 0x80108DA4, rows above: the event that takes the player over, poses 0x34/0x35). f03 0: a model marker (identity matrix, ScaleMatrix 0x300, RotMatrixX 0x400); else a sprite found by stage in the overlay's stage table (u, v, w, h from the per-f03 row; a word built from the entry's fields in the GPU tpage and clut bit layout). Then f10 = the size table, f08++. |
| `st0c 0x8010BAE8` (was `func_8010BAE8`) | `Stg_hold_marker_wait_interact` | func | Applied by m7-stgapply28 r1 (ruling 23; every copy of the family; the m7-stgpair6 r1 proposal, not faulted by its review; new comment). Proposal text: m7-stgpair6 r1 (236 B, 3 copies): behaviour: step 1 of the same f08 tables (`D_8010D848[1]` in st0c): f08++ when `D_800B5334` (the player's interaction target) is this record; every call puts the marker's point in the near-object table (`func_800341BC`, kind 0x04000000), and the sprite variants other than f03 3 also run an effect helper (m7-stgapply31 r1, stgapply28 review P3 #2: only for f3 nonzero and not 3, before the marker is queued). |

### m7-stgpair8 r1: proposals for stage families of 2 or 3 copies (ruling 21: no code change)

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0c:func_8010B698` | `Stg_turn_z_unless_mode_0` | func | named by m7-stgapply36 r1 (all 2 copies, one commit; the proposal of m7-stgpair8 r1, source below; ruling 23). m7-stgpair8 r1: as the st0b row (identical 64 B asm). |
| `st0c:func_8010B684` | `Stg_turn_z_step` (applied by m7-stgapply57 r1, both copies; see its section) | func | m7-stgpair8 r1: as the st0b row (identical 20 B asm). |

### m7-stgpair9 r1: proposals for stage families of 2 or 3 copies (ruling 21: no code change)

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0c:func_8010B6D8` | `Stg_turn_z_variant_update` | func (FUNCTIONAL) | m7-stgpair9 r1: same family as the st0b row (276 B; see the section note on the relocation mask). Applied by m7-stgunblock8 r1 from m7-stgpair9 r1; original C retained FUNCTIONAL after the measured inherited-device retry. |
| `st0c:func_801015E0` | `Stg_cue_request_entry_and_spawn_fx` | func | named by m7-stgapply38 r1 (all 2 copies, one commit; the proposal of m7-stgpair9 r1; ruling 23). m7-stgpair9 r1: same family as the st0b row (252 B; see the section note on the relocation mask). |
| `st0c:func_801017A0` | `Stg_cue_request_entry_two_links` | func | named by m7-stgapply38 r1 (all 2 copies, one commit; the proposal of m7-stgpair9 r1; ruling 23). m7-stgpair9 r1: same family as the st0b row (252 B; see the section note on the relocation mask). |

### m7-stgpair10 r1: proposals for stage families of 2 or 3 copies (ruling 21: no code change)

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0c:func_8010151C` | `Stg_cue_request_entry_place_player` | func | named by m7-stgapply38 r1 (all 2 copies, one commit; the proposal of m7-stgpair10 r1; ruling 23). m7-stgpair10 r1: same family as the st0b row (196 B; see the section note on the relocation mask). |
| `st0c:func_801016DC` | `Stg_cue_request_entry_clear_link` | func | named by m7-stgapply38 r1 (all 2 copies, one commit; the proposal of m7-stgpair10 r1; ruling 23). m7-stgpair10 r1: same family as the st0b row (196 B; see the section note on the relocation mask). |
| `st0c:func_801013C0` | `Stg_cue_player_walk_neg_z_30_ticks` (was `func_801013C0`) | func | named by m7-stgunblock5 r1 with the `st0b:func_80118758` copy (family 1010, every copy in one commit; ruling 23); the proposal: m7-stgpair10 r1: same family as the st0b row (124 B; see the section note on the relocation mask). Its table: `D_8010CE3C[1]` (dispatcher `func_801014BC`). |
| `st0c:func_8010143C` | `Stg_cue_player_walk_pos_z` (was `func_8010143C`) | func | named by m7-stgunblock5 r1 with the `st0b:func_801187D4` copy (family 1091, every copy in one commit; ruling 23); the proposal: m7-stgpair10 r1: same family as the st0b row (80 B; see the section note on the relocation mask). Its table: `D_8010CE3C[2]`. |
| `st0c:func_8010B508` | `Stg_turn_z_offset_slide_xplus_up` (was `func_8010B508`) | func | named by m7-stgunblock3 r1 with the `st0b:func_80118404` copy (family 1122, row above); the proposal: m7-stgpair10 r1: same family as the st0b row (68 B; see the section note on the relocation mask). Its table: `D_8010D81C[1]` (variant 0 of `D_8010D83C`). |
| `st0c:func_8010B5C4` | `Stg_turn_z_offset_slide_xminus_down` (was `func_8010B5C4`) | func | named by m7-stgunblock6 r1 with the `st0b:func_801184C0` copy (family 1121, every copy in one commit; ruling 23); the proposal: m7-stgpair10 r1: same family as the st0b row (68 B; see the section note on the relocation mask). Its table: `D_8010D82C[1]` (variant 1 of `D_8010D83C`). |
| `st0c:func_8010B610` | `Stg_turn_z_offset_return_xplus_up` (was `func_8010B610`) | func | named by m7-stgunblock3 r1 with the `st0b:func_8011850C` copy (family 1176, row above); the proposal: m7-stgpair10 r1: same family as the st0b row (48 B; see the section note on the relocation mask). Its table: st0c `D_8010D82C[3]`. |
| `st0c:func_8010148C` | `Stg_cue_player_clear_script_bytes` (was `func_8010148C`) | func | named by m7-stgunblock3 r1 with the `st0b:func_80118824` copy (family 1177, row above); the proposal: m7-stgpair10 r1: same family as the st0b row (48 B; see the section note on the relocation mask). |
| `st0c:func_8010B554` | `Stg_turn_z_offset_return_xminus_down` (was `func_8010B554`) | func | named by m7-stgunblock3 r1 with the `st0b:func_80118450` copy (family 1189, row above); the proposal: m7-stgpair10 r1: same family as the st0b row (44 B; see the section note on the relocation mask). Its table: `D_8010D81C[3]` (variant 0 of `D_8010D83C`). |
| `st0c:func_80101398` | `Stg_cue_player_idle` (was `func_80101398`) | func | named by m7-stgunblock3 r1 with the `st0b:func_80118730` copy (family 1196, row above); the proposal: m7-stgpair10 r1: same family as the st0b row (40 B; see the section note on the relocation mask). Its table: `D_8010CE3C[0]` (dispatcher `func_801014BC`). |
| `st0c 0x8010BE64` (was `func_8010BE64`) | `Stg_hold_marker_cycle_sprite_u` | func | Applied by m7-stgapply26 r1 (ruling 23; every copy of the family; the m7-stgpair10 r1 proposal, not faulted by its review). Proposal text: m7-stgpair10 r1 (28 B, 3 copies): behaviour: the effect helper of `Stg_hold_marker_wait_interact` (proposed in m7-stgpair6), which calls it every tick only for sprite markers (f03 not 0) other than f03 3, before the near-table append: sets the sprite's u byte f22 (u, v, w, h at +0x22..+0x26, set by `Stg_hold_marker_init`) to (the scratchpad halfword +2, the pass counter, << 3) & 0x60, which cycles 0, 0x20, 0x40, 0x60, changing every 4 passes: the marker steps through four 32-texel cells, and the table's u is discarded. |

| Members (overlay:function; "(row)" = has a row) | Size (one copy) | Rows |
|---|---|---|
| `st0c:func_8010BBD4` (row), `st10:func_8010DFB8`, `st11:func_80108DA4` (row) | 656 B | rows for the members marked (row) only |

### m7-stgname15 r1: proposals for stage families of 4 or more copies (ruling 21 still in force)

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0c 0x80100DE8`, `st0d 0x80100358`, `st0f 0x80100210`, `st11 0x80100284`, `st19 0x80100780`, `st1b 0x80100A20` | `Stg_entry_finish_tracking_and_flags` (was st0c `func_80100DE8`, st0d `func_80100358`, st0f `func_80100210`, st11 `func_80100284`, st19 `func_80100780`, st1b `func_80100A20`; renamed by m7-stgapply4 r1) | func | m7-stgname15 r1 (family 258, 76 B, six copies, none named or proposed before): behaviour: the last call of each unit's `Stg_entry_setup`: calls `Scene_clear_spawned_actor_tracking`, then main `func_8001E4C4` (proposed `Scene_apply_flag_pairs`, m7-names65 notes) with the unit's flag-pair header (st0c D_8010CB98, st0d D_8010C7D8, st0f D_801058F8, st11 D_80109BB4, st19 D_801171D0, st1b D_8010DAA0) and the row of the table after it picked by the entry index `D_800C1B62[0]` (st0c `&D_8010CBA0[D_800C1B62[0]]`, ...), then clears `D_800989FC` (the shared entry word). Files: the units' `text.c`. |

### m7-extfam1 r1: the family name on the unnamed copies `tools/families.py --extent` finds

| Address | Name | Kind | Evidence |
|---|---|---|---|
| `st0c 0x80102A60` | `Stg_actor_shadow_take_hit` (was `func_80102A60`) | func (family) | m7-extfam1 r1: same masked body as the named copies st05, st06, st0a, st10, st11 (`tools/families.py --extent`). The damage handler of the shadow actor: takes the damage off f6E, spawns the defeat effects and sets the reaction (always returns 1). st05's second copy func_8010D1A8 stays unnamed (st05 already holds the name). |
| `st0c 0x801021A0` | `Stg_hopper_hop_short` (was `func_801021A0`) | func (family) | m7-extfam1 r1: same masked body as the named copies st05, st06, st0a, st10, st11 (`tools/families.py --extent`). A hopper state: a short hop in four phases (wind-up, rise, fall with the hit check, landing pause). |
| `st0c 0x80101D04` | `Stg_hopper_init` (was `func_80101D04`) | func (family) | m7-extfam1 r1: same masked body as the named copies st05, st06, st0a, st10, st11 (`tools/families.py --extent`). Entry 0 of the hopper's mode table: sets up the object the throw makes (scale, colour, sub flags, limits from its kind row), picks mode 1 by f03, then runs Stg_actor_shadow_step. |
| `st0c 0x801028DC` | `Stg_hopper_chase_player` (was `func_801028DC`) | func (family) | m7-extfam1 r1: same masked body as the named copies st05, st06, st0a, st10, st11 (`tools/families.py --extent`). The hopper's steering step: turns toward the player, moves on the ground height and half-turns on a wall or ledge. Stays FAKEMATCH(D7), body unchanged. |
| `st0c 0x80105794` | `Stg_talk_npc_setup` (was `func_80105794`) | func (family) | m7-extfam1 r1: same masked body as the named copies st03, st05, st06, st08, st0a, st10, st11, st12, st1b (`tools/families.py --extent`). The talking NPC's shared set-up (called by Stg_talk_npc_step at f08 0 and the overlay's other NPC states): puts the object on the ground, sets scale, colour and its f78 row, and clears the sub-record and work fields. |
| `st0c 0x801056C8` | `Stg_actor_slot_run` (was `func_801056C8`) | func (family) | m7-extfam1 r1: same masked body as the named copies st00, st03, st05, st06, st08, st09, st0a, st0e, st10, st11, st12, st13, st14, st1a, st1b, st1d (`tools/families.py --extent`). An actor slot's per-frame step: keeps last frame's pos, fix and rot, runs the handler row entry at byte +3 and, with mask 0x02 of f00, draws the shadow (func_8002C8CC). |

### m7-stgapply31 r1: new names for 2- and 3-copy stage families (ruling 23, live claims only)

| `st0c 0x8010BBD4`, `st10 0x8010DFB8`, `st11 0x80108DA4` (were `func_8010BBD4`, `func_8010DFB8`, `func_80108DA4`) | `Stg_hold_marker_hold_player` | func | named by m7-stgapply33 r1 (ruling 23; all 3 copies in one commit, 656 B, full-extent masked hash; the functests renamed with them): step 2 of the hold marker's f08 tables (st0c `D_8010D848`, st10 `D_801149A8`, st11 `D_8010E178`), after `Stg_hold_marker_init` and `Stg_hold_marker_wait_interact`. It takes the player over (player kind 3, animation 0x34 in f448), turns the marker while bit 27 of `D_80098A58` is held, plays animation 0x35, then plays the variant's sound entry, releases the player (`func_80042314`) and removes the record. The earlier "kept" rows (st0c above, st11 `0x80108DA4`) predate the named hold-marker family; what scene it belongs to is still not seen. |

### m7-stgapply34 r1: single-copy st00-st0f names with no earlier row (item 3, 2026-11-23)

| `st0c 0x8010BBD4`, `st10 0x8010DFB8`, `st11 0x80108DA4` (were `func_8010BBD4`, `func_8010DFB8`, `func_80108DA4`) | `Stg_hold_marker_hold_player` | func | named by m7-stgapply33 r1 (ruling 23; all 3 copies in one commit, 656 B, full-extent masked hash; the functests renamed with them): step 2 of the hold marker's f08 tables (st0c `D_8010D848`, st10 `D_801149A8`, st11 `D_8010E178`), after `Stg_hold_marker_init` and `Stg_hold_marker_wait_interact`. It takes the player over (player kind 3, animation 0x34 in f448), turns the marker while bit 27 of `D_80098A58` is held, plays animation 0x35, then plays the variant's sound entry, releases the player (`func_80042314`) and removes the record. The earlier "kept" rows (st0c above, st11 `0x80108DA4`) predate the named hold-marker family; what scene it belongs to is still not seen. |

### m7-stgapply42 r1: 4+-copy stage families, proposed and applied (ruling 23, live claims only)

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0c 0x801010DC`, `0x80101130`, `0x80101184`, `0x801011D8`, `0x8010122C`, `0x80101280` | `St0c_scene_spawn_list_once_a` .. `_f` by address (was `func_`) | func | m7-stgapply42 r1 (family 260, 84 B, six copies in st0c, no earlier proposal; proposed and applied here, every body read): the first handler of six scene records (word 0 of the four-handler tables `D_8010C7D8`, `D_8010C7E8`, ... at stride 0x10; the other three words `Scene_idle_handler`): while f04 is 0, spawns a spawn list with `Scene_spawn_list` (`D_8010CB48` for `_a` and `_b`, then `D_8010CB50`, `D_8010CB58`, `D_8010CB60`, `D_8010CB68`), calls `Stage_idx_clear_hp(0x19D)` and sets f04 to 0xFF, so it runs once. |

### m7-stgapply55 r1: 4+-copy stage families applied (ruling 23, live claims only)

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0c 0x80102134` | `Stg_hopper_wait_hit` (was `func_`) | func | m7-stgapply55 r1 (family 185, 108 B, the seventh and last copy): the m7-stgname8 r1 proposal, now formlint-clean (0b6cc16743). st1e's `func_80102134` is another function at the same address (not renamed). |

## m7-stgapply74fix r1: group 9

| Symbol | Name | Kind | Source |
|---|---|---|---|
| `st0c:func_8010012C` | `Stg_dispatch_f04` | func | behaviour: Calls this record's f04-indexed table entry with the record. Per-copy source comment identifies its own tables/callees; suffixes follow address order within the overlay. |

## m7-stgapply74fix r1: group 446

| `st0c 0x80101968` | `Stg_run_row_handler` (was `func_80101968`) | func (family) | m7-stgfam5plus3 r1 applies family 12's remaining copy, following m7-maincopy1 r1's behaviour name and address-order suffix plan (`docs/naming-log.md`, m7-maincopy1 r1), carried by m7-maincopy3/4 and m7-stgfam5plus2 r1. Full extent 64 B, same masked assembly as main `Scene_run_takeoff_handler`: dispatch word 1 of the fA4 row with the record unless f08 is 0xFF. Earlier lane3 conflict is gone; current live claims and branchclash are clear. |

### m7-stgapply77 r1: final row-handler copy

| Address | Name | Kind | Source |
| --- | --- | --- | --- |
| `st0c 0x80101968` | `Stg_run_row_handler` (was `func_80101968`) | func | m7-stgapply77 r1 applies m7-maincopy1 r1's suffix plan and m7-maincopy3 r1 proposal after the historical claims cleared: unless byte +0x08 is 0xFF, call word 1 of the handler row at +0xA4. Earlier st0c deferrals above are historical. |

### m7-stgapply77 r1: subtype dispatch family

| Address | Name | Kind | Source |
| --- | --- | --- | --- |
| `st0c 0x801091E4` | `Stg_dispatch_subtype` (was `func_801091E4`) | func | m7-solsw88 r1 subtype-dispatch proposal; this copy selects `D_8010D6FC[f03]`. |

### m7-stgapply77 r1: remaining f09 phase dispatchers

| Address | Name | Kind | Source |
| --- | --- | --- | --- |
| `st0c 0x8010B580` | `Stg_dispatch_turn_z_offset_xplus_phase` (was `func_8010B580`) | func | m7-stgname3fix r1 table-based naming rule; f09 indexes `D_8010D81C`; linked table and named handlers re-read by m7-stgapply77 r1. |
| `st0c 0x8010B640` | `Stg_dispatch_turn_z_offset_xminus_phase` (was `func_8010B640`) | func | m7-stgname3fix r1 table-based naming rule; f09 indexes `D_8010D82C`; linked table and named handlers re-read by m7-stgapply77 r1. |

## m7-stgsingle30 r1 new singleton names

| `st0c 0x80101968` | `Stg_run_row_handler` (was `func_80101968`) | func (family) | m7-stgfam5plus3 r1 applies family 12's remaining copy, following m7-maincopy1 r1's behaviour name and address-order suffix plan (`docs/naming-log.md`, m7-maincopy1 r1), carried by m7-maincopy3/4 and m7-stgfam5plus2 r1. Full extent 64 B, same masked assembly as main `Scene_run_takeoff_handler`: dispatch word 1 of the fA4 row with the record unless f08 is 0xFF. Earlier lane3 conflict is gone; current live claims and branchclash are clear. |

| `st0c 0x80101968` | `Stg_run_row_handler` (was `func_80101968`) | func (family) | m7-stgfam5plus3 r1 applies family 12's remaining copy, following m7-maincopy1 r1's behaviour name and address-order suffix plan (`docs/naming-log.md`, m7-maincopy1 r1), carried by m7-maincopy3/4 and m7-stgfam5plus2 r1. Full extent 64 B, same masked assembly as main `Scene_run_takeoff_handler`: dispatch word 1 of the fA4 row with the record unless f08 is 0xFF. Earlier lane3 conflict is gone; current live claims and branchclash are clear. |

## m7-stgfam5plus5 r1: st0c individually evidenced wrappers

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0c 0x80102114` | `St0c_defer_record_3C0_free_2114` (was `func_80102114`) | func | Applied by m7-stgfam5plus5 r1. New individual census name: sole direct callee `func_80031824`; releases its record to that pool, no constant arguments. Address suffix distinguishes this unit's wrappers. Callee semantics in `src/main/pool_bearing.c`. |
| `st0c 0x801068D8` | `St0c_defer_record_3C0_free_68D8` (was `func_801068D8`) | func | Applied by m7-stgfam5plus5 r1. New individual census name: sole direct callee `func_80031824`; releases its record to that pool, no constant arguments. Address suffix distinguishes this unit's wrappers. Callee semantics in `src/main/pool_bearing.c`. |
| `st0c 0x80107E64` | `St0c_defer_record_3C0_free_7E64` (was `func_80107E64`) | func | Applied by m7-stgfam5plus5 r1. New individual census name: sole direct callee `func_80031824`; releases its record to that pool, no constant arguments. Address suffix distinguishes this unit's wrappers. Callee semantics in `src/main/pool_bearing.c`. |
| `st0c 0x80109648` | `St0c_defer_record_10C_free_9648` (was `func_80109648`) | func | Applied by m7-stgfam5plus5 r1. New individual census name: sole direct callee `func_800318D8`; releases its record to that pool, no constant arguments. Address suffix distinguishes this unit's wrappers. Callee semantics in `src/main/pool_bearing.c`. |
| `st0c 0x8010A570` | `St0c_defer_record_10C_free_A570` (was `func_8010A570`) | func | Applied by m7-stgfam5plus5 r1. New individual census name: sole direct callee `func_800318D8`; releases its record to that pool, no constant arguments. Address suffix distinguishes this unit's wrappers. Callee semantics in `src/main/pool_bearing.c`. |
| `st0c 0x8010B008` | `St0c_defer_record_48_free_B008` (was `func_8010B008`) | func | Applied by m7-stgfam5plus5 r1. New individual census name: sole direct callee `func_80031988`; releases its record to that pool, no constant arguments. Address suffix distinguishes this unit's wrappers. Callee semantics in `src/main/pool_bearing.c`. |

### m7-namepass1 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0c 0x80105580` | `Stg_near_stand_anim` (was `func_80105580`) | func | Behaviour (m7-namepass1 r1). Near-actor stand and idle handlers store the result in fAC. Returns animation index 1 for low-byte kind 0x11 and 0 otherwise. All 13 in-scope copies have the same 16 linked bytes. |

### m7-namepass4 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0c 0x8010B500` | `Stg_idle_turn_z_offset_xplus_0` (was `func_8010B500`) | func | Behaviour: Slot 0 of the turn z offset xplus table D_8010D81C returns without updating the record. |
| `st0c 0x8010B54C` | `Stg_idle_turn_z_offset_xplus_2` (was `func_8010B54C`) | func | Behaviour: Slot 2 of the turn z offset xplus table D_8010D81C returns without updating the record. |
| `st0c 0x8010B5BC` | `Stg_idle_turn_z_offset_xminus_0` (was `func_8010B5BC`) | func | Behaviour: Slot 0 of the turn z offset xminus table D_8010D82C returns without updating the record. |
| `st0c 0x8010B608` | `Stg_idle_turn_z_offset_xminus_2` (was `func_8010B608`) | func | Behaviour: Slot 2 of the turn z offset xminus table D_8010D82C returns without updating the record. |
| `st0c 0x8010B67C` | `Stg_idle_turn_z_mode_0` (was `func_8010B67C`) | func | Behaviour: Stg_turn_z_unless_mode_0 calls this empty hook when the mode byte is zero. |
| `st0c 0x80100FA4` | `St0c_idle_area_entry_C7A8_1` (was `func_80100FA4`) | func | Behaviour: Area step table D_8010C7A8 selects this empty list handler in slot 1. |
| `st0c 0x80100FF8` | `St0c_idle_area_entry_C7B8_1` (was `func_80100FF8`) | func | Behaviour: Area step table D_8010C7B8 selects this empty list handler in slot 1. |

### m7-namepass12 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0c 0x8010D728` | `St0c_facing_actor_handlers` (was `D_8010D728`) | data | `Stg_facing_actor_run` at `src/ovl/st0c/route_and_facing_actors.c:252`. The f08 selector dispatches the actor. Named slots include [0] Stg_facing_actor_init, [1] Stg_facing_check. Mirrors `Stg_facing_actor_handlers` (family). |
| `st0c 0x8010D654` | `St0c_npc_rise_away_handlers` (was `D_8010D654`) | data | `Stg_npc_rise_away_run` at `src/ovl/st0c/turning_and_leashed_actors.c:378`. The f08 selector dispatches the actor. Named slots include [0] Stg_npc_rise_away_init, [1] Stg_npc_rise_away_step. Mirrors `Stg_npc_rise_away_handlers` (family). |
| `st0c 0x8010D6B8` | `St0c_leash_obj_handlers` (was `D_8010D6B8`) | data | `Stg_leash_obj_run` at `src/ovl/st0c/turning_and_leashed_actors.c:1600`. The f08 selector dispatches the actor. Named slots include [0] Stg_leash_obj_init, [1] Stg_leash_obj_wander, [2] Stg_leash_obj_release, [3] Stg_leash_obj_return_home. Mirrors `Stg_leash_obj_handlers` (family). |
| `st0c 0x8010D704` | `St0c_route_actor_handlers` (was `D_8010D704`) | data | `Stg_route_actor_run` at `src/ovl/st0c/turning_and_leashed_actors.c:1932`. The f08 selector dispatches the actor. Named slots include [0] Stg_route_actor_init, [1] Stg_route_actor_step, [2] St0c_defer_record_10C_free_9648, [3] Stg_route_actor_request_stage_change. Mirrors `Stg_route_actor_handlers` (family). |
| `st0c 0x8010D414` | `St0c_near_actor_handlers` (was `D_8010D414`) | data | `Stg_near_actor_run` at `src/ovl/st0c/subgate_scene_and_near_actors.c:1454`. The f08 selector dispatches the actor. Named slots include [0] Stg_near_actor_init, [1] Stg_near_actor_step, [2] Stg_near_actor_release. Mirrors `Stg_near_actor_handlers` (family). |
| `st0c 0x8010D420` | `St0c_near_actor_mode_handlers` (was `D_8010D420`) | data | `Stg_near_actor_step` at `src/ovl/st0c/subgate_scene_and_near_actors.c:1541`. The f09 selector dispatches the actor. Named slots include [0] Stg_idle_run, [1] Stg_near_mode1_run, [2] Stg_near_mode2_run, [3] Stg_wander_run. Mirrors `Stg_near_actor_mode_handlers` (family). |
| `st0c 0x8010D444` | `St0c_idle_state_handlers` (was `D_8010D444`) | data | `Stg_idle_run` at `src/ovl/st0c/subgate_scene_and_near_actors.c:1573`. The state selector dispatches the actor. Named slots include [0] Stg_idle_wait_start, [1] Stg_idle_wait, [2] Stg_idle_action_end, [3] Stg_idle_anim_wait. Mirrors `Stg_idle_state_handlers` (family). |
| `st0c 0x8010D494` | `St0c_near_mode1_state_handlers` (was `D_8010D494`) | data | `Stg_near_mode1_run` at `src/ovl/st0c/subgate_scene_and_near_actors.c:1629`. The state selector dispatches the actor. Named slots include [0] Stg_near_mode1_begin, [1] Stg_near_mode1_pick, [2] Stg_near_mode1_walk, [3] Stg_near_mode1_wait. Mirrors `Stg_near_mode1_state_handlers` (family). |
| `st0c 0x8010D530` | `St0c_near_mode2_state_handlers` (was `D_8010D530`) | data | `Stg_near_mode2_run` at `src/ovl/st0c/subgate_scene_and_near_actors.c:1834`. The state selector dispatches the actor. Named slots include [0] Stg_near_mode2_begin, [1] Stg_near_mode2_pick, [2] Stg_near_mode2_walk, [3] Stg_turn_step. Mirrors `Stg_near_mode2_state_handlers` (family). |
| `st0c 0x8010D58C` | `St0c_wander_state_handlers` (was `D_8010D58C`) | data | `Stg_wander_run` at `src/ovl/st0c/subgate_scene_and_near_actors.c:2032`. The state selector dispatches the actor. Named slots include [0] Stg_wander_init, [1] Stg_wander_pick, [2] Stg_wander_walk, [3] Stg_wander_wait. Mirrors `Stg_wander_state_handlers` (family). |
| `st0c 0x8010D5F8` | `St0c_near_mode4_step_handlers` (was `D_8010D5F8`) | data | `Stg_near_mode4_run` at `src/ovl/st0c/subgate_scene_and_near_actors.c:2249`. The sub.cnt selector dispatches the actor. Named slots include [0] Stg_near_mode4_face_begin, [1] Stg_near_mode4_face_track, [2] Stg_near_mode4_face_anim_wait, [3] Stg_near_mode4_face_end. Mirrors `Stg_near_mode4_step_handlers` (family). |
| `st0c 0x8010D608` | `St0c_near_mode5_step_handlers` (was `D_8010D608`) | data | `Stg_near_mode5_run` at `src/ovl/st0c/subgate_scene_and_near_actors.c:2381`. The sub.cnt selector dispatches the actor. Named slots include [0] Stg_near_mode5_face_begin, [1] Stg_near_mode5_face_track, [2] Stg_near_mode5_face_end. Mirrors `Stg_near_mode5_step_handlers` (family). |
| `st0c 0x8010D614` | `St0c_near_mode6_step_handlers` (was `D_8010D614`) | data | `Stg_near_mode6_run` at `src/ovl/st0c/subgate_scene_and_near_actors.c:2460`. The sub.cnt selector dispatches the actor. Named slots include [0] Stg_near_mode6_begin, [1] Stg_near_mode4_face_track, [2] Stg_near_mode4_face_anim_wait, [3] Stg_near_mode4_face_end. Mirrors `Stg_near_mode6_step_handlers` (family). |
| `st0c 0x8010D62C` | `St0c_near_mode7_step_handlers` (was `D_8010D62C`) | data | `Stg_near_mode7_run` at `src/ovl/st0c/subgate_scene_and_near_actors.c:2528`. The sub.cnt selector dispatches the actor. Named slots include [0] Stg_near_mode7_camera_begin, [1] Stg_near_mode7_request_post, [2] Stg_near_mode7_face_track, [3] Stg_near_mode7_play_wait. Mirrors `Stg_near_mode7_step_handlers` (family). |
| `st0c 0x8010D640` | `St0c_near_mode8_step_handlers` (was `D_8010D640`) | data | `Stg_near_mode8_run` at `src/ovl/st0c/subgate_scene_and_near_actors.c:2627`. The sub.cnt selector dispatches the actor. Named slots include [0] Stg_near_mode8_face_begin, [1] Stg_near_mode8_face_track, [2] Stg_near_mode8_face_end. Mirrors `Stg_near_mode8_step_handlers` (family). |
| `st0c 0x8010D64C` | `St0c_actor_slot_handlers` (was `D_8010D64C`) | data | `Stg_actor_slot_run` at `src/ovl/st0c/subgate_scene_and_near_actors.c:2793`. The f03 selector dispatches the actor. Named slots include [0] Stg_roaming_npc_step, [1] Stg_talk_npc_step. Mirrors `Stg_actor_slot_handlers` (family). |
| `st0c 0x8010D808` | `St0c_sprite_fx_handlers` (was `D_8010D808`) | data | `St0c_dispatch_sprite_fx` at `src/ovl/st0c/route_and_facing_actors.c:675`. The f08 selector dispatches to [0] Stg_sprite_fx_init, [1] Stg_sprite_fx_fade_grow, [2] Stg_sprite_fx_brighten, [3] Stg_sprite_fx_fade_shrink. Mirrors `Stg_sprite_fx_handlers` (family). |
| `st0c 0x8010D714` | Proposal only: `St0c_route_actor_mode_handlers` for `D_8010D714` | data | `Stg_route_actor_step` at `src/ovl/st0c/turning_and_leashed_actors.c:1998`; selector `f09`. The same identifier occurs in `src/ovl/st0d/boat_shop_scenes.c`, `src/ovl/st0d/near_actors_and_awards.c`. |
| `st0c 0x8010D7D0` | Proposal only: `St0c_aimed_shot_handlers` for `D_8010D7D0` | data | `Stg_dispatch_and_queue_contact` at `src/ovl/st0c/route_and_facing_actors.c:370`; selector `f08`. The same identifier occurs in `src/ovl/st0d/boat_shop_scenes.c`. |

### m7-namepass15 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0c 0x8010D6C8` | `St0c_ground_height_jitter` (was `D_8010D6C8`) | data | Family copy (m7-namepass15 r1) of `ground_height_jitter`: one stem per stage-shared role; stem source `Flutter_ground_height_jitter` (docs/naming/st1b.md:430 at BASE); stem choice: one stem; evidence: same role-specific reader `Stg_leash_obj_hover`, identical bytes; overlay data names carry `St<NN>_` (docs/naming.md, line 37). Old row: none. |
| `st0c 0x8010D398` | `St0c_near_walk_speeds` (was `D_8010D398`) | data | Family copy (m7-namepass15 r1) of `near_walk_speeds`: one stem per stage-shared role; stem source `Flutter_near_walk_speeds` (docs/naming/st1b.md:320 at BASE); stem choice: one stem; evidence: same role-specific reader `Stg_near_move_speed`, identical bytes; overlay data names carry `St<NN>_` (docs/naming.md, line 37). Old row: none. |
| `st0c 0x8010D454` | `St0c_idle_wait_delays` (was `D_8010D454`) | data | Family copy (m7-namepass15 r1) of `idle_wait_delays`: one stem per stage-shared role; stem source `Flutter_idle_wait_delays` (docs/naming/st1b.md:301 at BASE); stem choice: one stem; evidence: same role-specific reader `Stg_idle_wait_start`, identical bytes; overlay data names carry `St<NN>_` (docs/naming.md, line 37). Old row: none. |
| `st0c 0x801129B0` | `St0c_talk_camera_target` (was `D_801129B0`) | data | Family copy (m7-namepass15 r1) of `talk_camera_target`: one stem per stage-shared role; stem source `Flutter_talk_camera_target` (docs/naming/st1b.md:386 at BASE); stem choice: one stem; evidence: same role-specific reader `Stg_talk_npc_wait_select`, identical bytes; overlay data names carry `St<NN>_` (docs/naming.md, line 37). Old row: none. |
| `st0c 0x8010D730` | `St0c_route_segment_origins` (was `D_8010D730`) | data | Family copy (m7-namepass15 r1) of `route_segment_origins`: one stem per stage-shared role; stem source `Flutter_route_segment_origins` (docs/naming/st1b.md:431 at BASE); stem choice: one stem; evidence: same slot handlers; overlay data names carry `St<NN>_` (docs/naming.md, line 37). Old row: none. |
| `st0c 0x8010D738` | `St0c_route_points` (was `D_8010D738`) | data | Family copy (m7-namepass15 r1) of `route_points`: one stem per stage-shared role; stem source `Flutter_route_points` (docs/naming/st1b.md:411 at BASE); stem choice: one stem; evidence: same role-specific reader `Stg_route_aim_point`, `Stg_route_turn_advance`, identical bytes; overlay data names carry `St<NN>_` (docs/naming.md, line 37). Old row: none. |
| `st0c 0x8010D740` | `St0c_route_segment_targets` (was `D_8010D740`) | data | Family copy (m7-namepass15 r1) of `route_segment_targets`: one stem per stage-shared role; stem source `Flutter_route_segment_targets` (docs/naming/st1b.md:432 at BASE); stem choice: one stem; evidence: same role-specific reader `Stg_route_curve_to_point`, identical bytes; overlay data names carry `St<NN>_` (docs/naming.md, line 37). Old row: none. |
| `st0c 0x8010D714` | `St0c_route_actor_mode_handlers` (was `D_8010D714`) | data | Family copy (m7-namepass15 r1): one stem per stage-shared role; kept stem `route_actor_mode_handlers` from `St03_route_actor_mode_handlers` (docs/naming/st03.md:655); stem choice: namepass11 st00..st05; evidence: slots. Old row: none (was an address name). |
| `st0c 0x8010D7D0` | `St0c_aimed_shot_handlers` (was `D_8010D7D0`) | data | Family copy (m7-namepass15 r1): one stem per stage-shared role; kept stem `aimed_shot_handlers` from `St05_aimed_shot_handlers` (docs/naming/st05.md:1125); stem choice: namepass11 st00..st05; evidence: slots. Old row: none (was an address name). |
| `st0c 0x8010CE80` | `St0c_shadow_actor_mode_handlers` (was `St0c_shadow_handlers`) | data | Family copy (m7-namepass15 r1): one stem per stage-shared role; kept stem `shadow_actor_mode_handlers` from `St05_shadow_actor_mode_handlers` (docs/naming/st05.md:1072); stem choice: namepass11 st00..st05; evidence: slots. Old row: docs/naming/st0c.md:13. |
| `st0c 0x8010D7E0` | `St0c_colour_pulse_source_handlers` (was `D_8010D7E0`) | data | Family copy (m7-namepass15 r1): one stem per stage-shared role; kept stem `colour_pulse_source_handlers` from `St00_colour_pulse_source_handlers` (docs/naming/st00.md:977); stem choice: namepass11 st00..st05; evidence: slots. Old row: none (was an address name). |

#### Proposals held in m7-namepass15 r1

| Address | Proposed data name | Reader and reason held |
|---|---|---|
| `st0c 0x8010D6F0` | `St0c_sprite_drop_states` (now `D_8010D6F0`) | `Stg_sprite_drop_run` (src/ovl/st0c/turning_and_leashed_actors.c) dispatches it; slots Stg_sprite_drop_init/step/end, the family of `St17_sprite_drop_states`. Held: the name is declared in `include/ovl/st0c_decls.h`, and that header rename changes the baselined fakematch finding of the FAKEMATCH `Stg_actor_shadow_step` (the shared-header proof takes struct or union members only). Apply after a baseline refresh. |

### m7-namepass20 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0c 0x8010C0BC` | `St0c_pool_20_handler_rows` (was `D_8010C0BC`) | data | Family copy (m7-namepass20 r1) of stem `pool_20_handler_rows`: the same statement in `Stg_install_kind_handlers` at `src/ovl/st0c/subgate_scene_and_near_actors.c:357` reads `St14_pool_20_handler_rows` (st14), `St15_pool_20_handler_rows` (st15) in the other copies; identifier-only. |
| `st0c 0x8010C1FC` | `St0c_pool_40_handler_rows` (was `D_8010C1FC`) | data | Family copy (m7-namepass20 r1) of stem `pool_40_handler_rows`: the same statement in `Stg_install_kind_handlers` at `src/ovl/st0c/subgate_scene_and_near_actors.c:358` reads `St14_pool_40_handler_rows` (st14), `St15_pool_40_handler_rows` (st15) in the other copies; identifier-only. |
| `st0c 0x8010C200` | `St0c_pool_60_handlers` (was `D_8010C200`) | data | Family copy (m7-namepass20 r1) of stem `pool_60_handlers`: the same statement in `Stg_install_kind_handlers` at `src/ovl/st0c/subgate_scene_and_near_actors.c:359` reads `St14_pool_60_handlers` (st14), `St15_pool_60_handlers` (st15) in the other copies; identifier-only. |
| `st0c 0x8010C2BC` | `St0c_effect_kind_handlers` (was `D_8010C2BC`) | data | Family copy (m7-namepass20 r1) of stem `effect_kind_handlers`: the same statement in `Stg_install_kind_handlers` at `src/ovl/st0c/subgate_scene_and_near_actors.c:360` reads `St15_effect_kind_handlers` (st15) in the other copies; identifier-only. |
| `st0c 0x8010C2FC` | `St0c_pool_C0_handlers` (was `D_8010C2FC`) | data | Family copy (m7-namepass20 r1) of stem `pool_C0_handlers`: the same statement in `Stg_install_kind_handlers` at `src/ovl/st0c/subgate_scene_and_near_actors.c:361` reads `St14_pool_C0_handlers` (st14), `St15_pool_C0_handlers` (st15) in the other copies; identifier-only. |
| `st0c 0x8010C300` | `St0c_pool_E0_handlers` (was `D_8010C300`) | data | Family copy (m7-namepass20 r1) of stem `pool_E0_handlers`: the same statement in `Stg_install_kind_handlers` at `src/ovl/st0c/subgate_scene_and_near_actors.c:362` reads `St14_pool_E0_handlers` (st14), `St15_pool_E0_handlers` (st15) in the other copies; identifier-only. |
| `st0c 0x8010C468` | `St0c_entry_spawn_lists` (was `D_8010C468`) | data | Family copy (m7-namepass20 r1) of stem `entry_spawn_lists`: the same statement in `Stg_entry_setup` at `src/ovl/st0c/subgate_scene_and_near_actors.c:415` reads `St15_entry_spawn_lists` (st15), `St18_entry_spawn_lists` (st18), `St19_entry_spawn_lists` (st19) in the other copies; identifier-only. |
| `st0c 0x8010C4E8` | `St0c_entry_environment_records` (was `D_8010C4E8`) | data | Family copy (m7-namepass20 r1) of stem `entry_environment_records`: the same statement in `Stg_entry_setup` at `src/ovl/st0c/subgate_scene_and_near_actors.c:417` reads `Flutter_entry_environment_records` (st1b), `St1a_entry_environment_records` (st1a) in the other copies; identifier-only. |
| `st0c 0x8010C588` | `St0c_environment_blocks` (was `D_8010C588`) | data | Family copy (m7-namepass20 r1) of stem `environment_blocks`: the same statement in `Stg_entry_setup` at `src/ovl/st0c/subgate_scene_and_near_actors.c:417` reads `Flutter_environment_blocks` (st1b), `St1a_environment_blocks` (st1a) in the other copies; identifier-only. |
| `st0c 0x8010D500` | `St0c_near_mode1_delays` (was `D_8010D500`) | data | Family copy (m7-namepass20 r1) of stem `near_mode1_delays`: the same statement in `Stg_near_mode1_pick` at `src/ovl/st0c/subgate_scene_and_near_actors.c:1651` reads `Flutter_near_mode1_delays` (st1b) in the other copies; identifier-only. |
| `st0c 0x8010D520` | `St0c_near_mode1_turn_delays` (was `D_8010D520`) | data | Family copy (m7-namepass20 r1) of stem `near_mode1_turn_delays`: the same statement in `Stg_near_mode1_pick` at `src/ovl/st0c/subgate_scene_and_near_actors.c:1675` reads `Flutter_near_mode1_turn_delays` (st1b) in the other copies; identifier-only. |
| `st0c 0x8010D54C` | `St0c_near_mode2_action_choices` (was `D_8010D54C`) | data | Family copy (m7-namepass20 r1) of stem `near_mode2_action_choices`: the same statement in `Stg_near_mode2_pick` at `src/ovl/st0c/subgate_scene_and_near_actors.c:1867` reads `Flutter_near_mode2_action_choices` (st1b) in the other copies; identifier-only. |
| `st0c 0x8010D55C` | `St0c_near_mode2_delays` (was `D_8010D55C`) | data | Family copy (m7-namepass20 r1) of stem `near_mode2_delays`: the same statement in `Stg_near_mode2_pick` at `src/ovl/st0c/subgate_scene_and_near_actors.c:1866` reads `Flutter_near_mode2_delays` (st1b) in the other copies; identifier-only. |
| `st0c 0x8010D5E8` | `St0c_wander_delays` (was `D_8010D5E8`) | data | Family copy (m7-namepass20 r1) of stem `wander_delays`: the same statement in `Stg_wander_pick` at `src/ovl/st0c/subgate_scene_and_near_actors.c:2077` reads `Flutter_wander_delays` (st1b) in the other copies; identifier-only. |
| `st0c 0x8010D5B8` | `St0c_wander_kind_2A_action_choices` (was `D_8010D5B8`) | data | Family copy (m7-namepass20 r1) of stem `wander_kind_2A_action_choices`: the same statement in `Stg_wander_pick` at `src/ovl/st0c/subgate_scene_and_near_actors.c:2075` reads `Flutter_wander_kind_2A_action_choices` (st1b) in the other copies; identifier-only. |
| `st0c 0x8010D5D8` | `St0c_wander_kind_2A_fast_walk_choices` (was `D_8010D5D8`) | data | Family copy (m7-namepass20 r1) of stem `wander_kind_2A_fast_walk_choices`: the same statement in `Stg_wander_pick` at `src/ovl/st0c/subgate_scene_and_near_actors.c:2076` reads `Flutter_wander_kind_2A_fast_walk_choices` (st1b) in the other copies; identifier-only. |
| `st0c 0x8010D5A8` | `St0c_wander_action_choices` (was `D_8010D5A8`) | data | Family copy (m7-namepass20 r1) of stem `wander_action_choices`: the same statement in `Stg_wander_pick` at `src/ovl/st0c/subgate_scene_and_near_actors.c:2079` reads `Flutter_wander_action_choices` (st1b) in the other copies; identifier-only. |
| `st0c 0x8010D5C8` | `St0c_wander_fast_walk_choices` (was `D_8010D5C8`) | data | Family copy (m7-namepass20 r1) of stem `wander_fast_walk_choices`: the same statement in `Stg_wander_pick` at `src/ovl/st0c/subgate_scene_and_near_actors.c:2080` reads `Flutter_wander_fast_walk_choices` (st1b) in the other copies; identifier-only. |

### m7-namepass25 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0c 0x8010C4D8` | `St0c_entry_scratchpad50_words` (was `D_8010C4D8`) | data | Family copy (m7-namepass25 r1) of stem `entry_scratchpad50_words`: `Stg_entry_setup` at `src/ovl/st0c/subgate_scene_and_near_actors.c:414` copies the entry-indexed word (`D_800C1B61[0]`) to scratchpad 0x50, as `St15_entry_scratchpad50_words` (st15) and `St16_entry_scratchpad50_words` (st16) do in their copies; no stronger meaning claimed; identifier-only. |
| `st0c 0x8010C848` | `St0c_area_handler_rows` (was `D_8010C848`) | data | Family copy (m7-namepass25 r1) of stem `area_handler_rows`: `Stg_area_handler_run` at `src/ovl/st0c/subgate_scene_and_near_actors.c:438` calls the handler at `[area][entry]` (`D_800C1B62[0]`, `D_800C1B61[0]`) of this area-indexed row table, the role `St14_area_handler_rows` (st14) and `St0d_area_handler_rows` (st0d) hold; contents differ per unit; identifier-only. |
| `st0c 0x8010D6F0` | `St0c_sprite_drop_states` (was `D_8010D6F0`) | data | Family copy (m7-namepass25 r1) of stem `sprite_drop_states`: `Stg_sprite_drop_run` at `src/ovl/st0c/turning_and_leashed_actors.c:1748` calls the state handler this table holds at `f08` (comment: slots `Stg_sprite_drop_init`, `Stg_sprite_drop_step`, `Stg_sprite_drop_end`), as `St10_sprite_drop_states` (st10) and `St17_sprite_drop_states` (st17) in the other copies; identifier-only. |
| `st0c 0x8010CEB8` | `St0c_near_actor_draw_parameters` (was `D_8010CEB8`) | data | Family copy (m7-namepass25 r1) of stem `near_actor_draw_parameters` (`tools/families.py --extent`: the same masked asm, this symbol in the same position): `Stg_near_actor_step` at `src/ovl/st0c/subgate_scene_and_near_actors.c:1528` takes the actor's three-word row (`f02 * 3`); the other copies name it `Flutter_near_actor_draw_parameters` (st1b) and `Museum_near_actor_draw_parameters` (st1c); identifier-only. |
| `st0c 0x8010D4C0` | `St0c_near_mode1_action_choices` (was `D_8010D4C0`) | data | Family copy (m7-namepass25 r1) of stem `near_mode1_action_choices` (`tools/families.py --extent`: the same masked asm, this symbol in the same position): `Stg_near_mode1_pick` at `src/ovl/st0c/subgate_scene_and_near_actors.c:1652` indexes it by `f0D & 0x30` for the next action; the other copies name it `Flutter_near_mode1_action_choices` (st1b) and `Museum_near_mode1_action_choices` (st1c); identifier-only. |
| `st0c 0x8010CE74` | `St0c_hopper_handlers` (was `D_8010CE74`) | data | Family copy (m7-namepass25 r1) of stem `hopper_handlers` (`tools/families.py --extent`: the same masked asm, this symbol in the same position): `Stg_run_state_clear_f35C` at `src/ovl/st0c/subgate_scene_and_near_actors.c:937` calls the handler this table holds at `f08`; the other copies name it `St05_hopper_handlers` (st05), `St06_hopper_handlers` (st06) and `St0a_hopper_handlers` (st0a); identifier-only. |
| `st0c 0x8010CB98` | `St0c_scene_lock_slot_ids` (was `D_8010CB98`) | data | Family copy (m7-namepass25 r1) of stem `scene_lock_slot_ids`: `Stg_entry_finish_tracking_and_flags` at `src/ovl/st0c/subgate_scene_and_near_actors.c:426` passes it as the first `Scene_apply_area_lock_rows` argument (slot ids), as `St13_scene_lock_slot_ids` (st13), `St19_scene_lock_slot_ids` (st19) and this task's st0d/st0f/st11 copies are passed (st1b's copy is `Flutter_area_lock_ids`; the majority stem kept); identifier-only. |
| `st0c 0x8010CBA0` | `St0c_area_lock_flag_rows` (was `D_8010CBA0`) | data | Family copy (m7-namepass25 r1) of stem `area_lock_flag_rows`: `Stg_entry_finish_tracking_and_flags` at `src/ovl/st0c/subgate_scene_and_near_actors.c:426` passes its area-indexed row (`D_800C1B62[0]`) as the second `Scene_apply_area_lock_rows` argument, as `St13_area_lock_flag_rows` (st13), `St19_area_lock_flag_rows` (st19) and `Flutter_area_lock_flag_rows` (st1b) are passed; identifier-only. |

### m7-namepass28 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0c 0x8010C3A4` | `St0c_entry_backdrop_lists` (was `D_8010C3A4`) | data | Family copy (m7-namepass28 r1) of stem `entry_backdrop_lists`: `Stg_entry_setup` at `src/ovl/st0c/subgate_scene_and_near_actors.c:370` passes the entry's word to `Backdrop_load_layers`, as `St12_`/`St16_`/`St18_`/`St19_`/`St1a_entry_backdrop_lists` do; identifier only |
| `st0c 0x8010C788` | `St0c_entry_environment_indices` (was `D_8010C788`) | data | Family copy (m7-namepass28 r1) of stem `entry_environment_indices`: `Stg_entry_setup` at `src/ovl/st0c/subgate_scene_and_near_actors.c:417` indexes `St0c_environment_blocks` with the entry's word before `Scene_apply_environment`, as `St1a_entry_environment_indices` and `St0b_`/`St0d_`/`St0e_`/`St0f_entry_environment_indices` do; identifier only |
| `st0c 0x8010D674` | `St0c_turning_actor_handlers` (was `D_8010D674`) | data | Family table (m7-namepass28 r1; copies only in st0a, st0c, st10, st11, all named in this commit): `Stg_turning_actor_run` at `src/ovl/st0c/turning_and_leashed_actors.c:419` calls the entry at f08: `Stg_turning_actor_init`, `Stg_turning_actor_update`, then the record's deferred free (local asm data listing); stem as `St10_leash_obj_handlers`; identifier only |
| `st0c 0x8010D680` | `St0c_turning_actor_mode_handlers` (was `D_8010D680`) | data | Family table (m7-namepass28 r1; st0a, st0c, st10, st11): `Stg_turning_actor_update` at `src/ovl/st0c/turning_and_leashed_actors.c:555` calls the entry at f09: `Stg_turning_actor_wait`, `_step`, `_approach`, `_fire_burst` and the later modes (local asm data listing); identifier only |
| `st0c 0x8010D69C` | `St0c_shooter_handlers` (was `D_8010D69C`) | data | Family table (m7-namepass28 r1; st0a, st0c, st10, st11): `Stg_shooter_run` at `src/ovl/st0c/turning_and_leashed_actors.c:1182` calls the entry at f08: `Stg_shooter_init`, `Stg_shooter_step`, then the record's deferred free (local asm data listing); identifier only |
| `st0c 0x8010D6A8` | `St0c_shooter_mode_handlers` (was `D_8010D6A8`) | data | Family table (m7-namepass28 r1; st0a, st0c, st10, st11): `Stg_shooter_step` at `src/ovl/st0c/turning_and_leashed_actors.c:1265` calls the entry at f09: `Stg_shooter_watch`, `Stg_shooter_fire`, `Stg_shooter_wait_next_shot`, `Stg_launch_from_third_point` (local asm data listing); identifier only |
| `st0c 0x8010D8B0` | `St0c_hold_marker_set_flags` (was `D_8010D8B0`) | data | Family table (m7-namepass28 r1; copies only in st0c, st10, st11, all named here): `Stg_hold_marker_hold_player` at `src/ovl/st0c/hold_marker.c:27` sets the scene flag at the record's f03 through `func_8001DA8C` (the proposed `Sce_flag_set`; values 0x229, 0x22A, 0x22B, 0x23C); identifier only |
| `st0c 0x8010D8C0` | `St0c_hold_marker_stage_rows` (was `D_8010D8C0`) | data | Family table (m7-namepass28 r1; st0c, st10, st11): `Stg_hold_marker_init` at `src/ovl/st0c/route_and_facing_actors.c:994` walks these rows until one's `stage` byte equals `Game_stage[0]` (a negative stage ends the list) and builds the marker from its fields; identifier only |
| `st0c 0x8010D8F0` | `St0c_hold_marker_message_ids` (was `D_8010D8F0`) | data | Family table (m7-namepass28 r1; st0c, st10, st11): `Stg_hold_marker_hold_player` at `src/ovl/st0c/hold_marker.c:24` passes the entry at f03 to `Moji_start_row_message(2, 0, id, 0)` (values 0x555, 0x554, 0x553, 0x544); identifier only |

### m7-namepass34 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0c 0x8010BE80` | `St0c_subgate_entry_scene_phases` (was `D_8010BE80`) | data | scene phases (index f04) of the sub-gate entry scene: step, hand-off, finish. Reader: `Stg_dispatch_f04` at `src/ovl/st0c/subgate_scene_and_near_actors.c:29` picks the entry it calls; entries (asm data listing): Stg_step_subgate_entry_scene Stg_step_subgate_entry_scene_handoff Stg_finish_subgate_entry_scene; identifier-only |
| `st0c 0x8010C888` | `St0c_entry_scene_handlers` (was `D_8010C888`) | data | entry-indexed value-returning handlers run while flag 0x1FF is clear (stem of `St12_/St13_entry_scene_handlers`). Reader: `Stg_area_handler_run` at `src/ovl/st0c/subgate_scene_and_near_actors.c:435` picks the entry it calls; entries (asm data listing): St0c_flag_1FF_set_with_flag_21B_spawn Stg_flag_1FF_set Stg_flag_1FF_set Stg_flag_1FF_set; identifier-only |
| `st0c 0x8010CE3C` | `St0c_scene_player_handlers` (was `D_8010CE3C`) | data | player cue handlers (index f0C): idle, walk -z 30 ticks, walk +z, clear the script bytes (stem of `St03_/St06_scene_player_handlers`). Reader: `Stg_cue_player_run` at `src/ovl/st0c/subgate_scene_and_near_actors.c:670` picks the entry it calls; entries (asm data listing): Stg_cue_player_idle Stg_cue_player_walk_neg_z_30_ticks Stg_cue_player_walk_pos_z Stg_cue_player_clear_script_bytes; identifier-only |
| `st0c 0x8010D7D8` | `St0c_colour_pulse_fx_handlers` (was `D_8010D7D8`) | data | child handlers: colour pulse step, deferred free; the same reader as `St12_colour_pulse_fx_handlers` (family stem). Reader: `StgFx_dispatch_source_or_child` at `src/ovl/st0c/route_and_facing_actors.c:594` picks the entry it calls; entries (asm data listing): Stg_colour_pulse_step St0c_defer_record_48_free_B008; identifier-only |
| `st0c 0x8010D81C` | `St0c_turn_z_offset_xplus_phases` (was `D_8010D81C`) | data | phases (index f09) of the +x z-offset turn (twin of `St0b_turn_z_offset_xplus_phases`). Reader: `Stg_dispatch_turn_z_offset_xplus_phase` at `src/ovl/st0c/route_and_facing_actors.c:881` picks the entry it calls; entries (asm data listing): Stg_idle_turn_z_offset_xplus_0 Stg_turn_z_offset_slide_xplus_up Stg_idle_turn_z_offset_xplus_2 Stg_turn_z_offset_return_xminus_down; identifier-only |
| `st0c 0x8010D82C` | `St0c_turn_z_offset_xminus_phases` (was `D_8010D82C`) | data | phases (index f09) of the -x z-offset turn (twin of `St0b_turn_z_offset_xminus_phases`). Reader: `Stg_dispatch_turn_z_offset_xminus_phase` at `src/ovl/st0c/route_and_facing_actors.c:917` picks the entry it calls; entries (asm data listing): Stg_idle_turn_z_offset_xminus_0 Stg_turn_z_offset_slide_xminus_down Stg_idle_turn_z_offset_xminus_2 Stg_turn_z_offset_return_xplus_up; identifier-only |
| `st0c 0x8010D83C` | `St0c_turn_z_variant_handlers` (was `D_8010D83C`) | data | variant handlers (index f03; twin of `St0b_turn_z_variant_handlers`). Reader: `Stg_turn_z_variant_update` at `src/ovl/st0c/route_and_facing_actors.c:958` picks the entry it calls; entries (asm data listing): Stg_dispatch_turn_z_offset_xplus_phase Stg_dispatch_turn_z_offset_xminus_phase Stg_turn_z_unless_mode_0; identifier-only |
| `st0c 0x8010D848` | `St0c_hold_marker_handlers` (was `D_8010D848`) | data | handlers (index f08) of the hold marker: init, wait for interact, hold the player. Reader: `Stg_run_state_clear_f48` at `src/ovl/st0c/route_and_facing_actors.c:990` picks the entry it calls; entries (asm data listing): Stg_hold_marker_init Stg_hold_marker_wait_interact Stg_hold_marker_hold_player; identifier-only |
| `st0c 0x8010C798` | `St0c_area0_entry_handlers` (was `D_8010C798`) | data | Row of `St0c_area_handler_rows` for area 0 (its word 0 points here): `Stg_area_handler_run` at `src/ovl/st0c/subgate_scene_and_near_actors.c:433` calls the handler at `[area][entry]` while flag 0x1FF is set, so this row holds the per-entry handlers of that area; entries (asm data listing): [0] St0c_spawn_area_record_and_swap_tile_node, [1] Scene_idle_handler, [2] Scene_idle_handler, [3] Scene_idle_handler; users in C: src/ovl/st0c/subgate_scene_and_near_actors.c; identifier-only |
| `st0c 0x8010C7A8` | `St0c_area1_entry_handlers` (was `D_8010C7A8`) | data | Row of `St0c_area_handler_rows` for area 1 (its word 1 points here): `Stg_area_handler_run` at `src/ovl/st0c/subgate_scene_and_near_actors.c:433` calls the handler at `[area][entry]` while flag 0x1FF is set, so this row holds the per-entry handlers of that area; entries (asm data listing): [0] St0c_spawn_list_set_FF_C7A8_0, [1] St0c_idle_area_entry_C7A8_1, [2] Scene_idle_handler, [3] Scene_idle_handler; users in C: src/ovl/st0c/subgate_scene_and_near_actors.c; identifier-only |
| `st0c 0x8010C7B8` | `St0c_area2_entry_handlers` (was `D_8010C7B8`) | data | Row of `St0c_area_handler_rows` for area 2 (its word 2 points here): `Stg_area_handler_run` at `src/ovl/st0c/subgate_scene_and_near_actors.c:433` calls the handler at `[area][entry]` while flag 0x1FF is set, so this row holds the per-entry handlers of that area; entries (asm data listing): [0] St0c_spawn_list_set_FF_C7B8_0, [1] St0c_idle_area_entry_C7B8_1, [2] Scene_idle_handler, [3] Scene_idle_handler; users in C: src/ovl/st0c/subgate_scene_and_near_actors.c; identifier-only |
| `st0c 0x8010C7C8` | `St0c_area3_entry_handlers` (was `D_8010C7C8`) | data | Row of `St0c_area_handler_rows` for area 3 (its word 3 points here): `Stg_area_handler_run` at `src/ovl/st0c/subgate_scene_and_near_actors.c:433` calls the handler at `[area][entry]` while flag 0x1FF is set, so this row holds the per-entry handlers of that area; entries (asm data listing): [0] Stg_step_subgate_flag_transition, [1] St0c_step_flag_28_transition, [2] Scene_idle_handler, [3] Scene_idle_handler; no C user (reached through the row table only); identifier-only |
| `st0c 0x8010C7D8` | `St0c_area4_entry_handlers` (was `D_8010C7D8`) | data | Row of `St0c_area_handler_rows` for area 4 (its word 4 points here): `Stg_area_handler_run` at `src/ovl/st0c/subgate_scene_and_near_actors.c:433` calls the handler at `[area][entry]` while flag 0x1FF is set, so this row holds the per-entry handlers of that area; entries (asm data listing): [0] St0c_scene_spawn_list_once_a, [1] Scene_idle_handler, [2] Scene_idle_handler, [3] Scene_idle_handler; no C user (reached through the row table only); identifier-only |
| `st0c 0x8010C7E8` | `St0c_area5_entry_handlers` (was `D_8010C7E8`) | data | Row of `St0c_area_handler_rows` for area 5 (its word 5 points here): `Stg_area_handler_run` at `src/ovl/st0c/subgate_scene_and_near_actors.c:433` calls the handler at `[area][entry]` while flag 0x1FF is set, so this row holds the per-entry handlers of that area; entries (asm data listing): [0] St0c_scene_spawn_list_once_b, [1] Scene_idle_handler, [2] Scene_idle_handler, [3] Scene_idle_handler; no C user (reached through the row table only); identifier-only |
| `st0c 0x8010C7F8` | `St0c_area6_to_7_entry_handlers` (was `D_8010C7F8`) | data | Row of `St0c_area_handler_rows` for areas 6, 7 (its words 6, 7 point here): `Stg_area_handler_run` at `src/ovl/st0c/subgate_scene_and_near_actors.c:433` calls the handler at `[area][entry]` while flag 0x1FF is set, so this row holds the per-entry handlers of those areas; entries (asm data listing): [0] St0c_scene_spawn_list_once_c, [1] Scene_idle_handler, [2] Scene_idle_handler, [3] Scene_idle_handler; no C user (reached through the row table only); identifier-only |
| `st0c 0x8010C808` | `St0c_area8_entry_handlers` (was `D_8010C808`) | data | Row of `St0c_area_handler_rows` for area 8 (its word 8 points here): `Stg_area_handler_run` at `src/ovl/st0c/subgate_scene_and_near_actors.c:433` calls the handler at `[area][entry]` while flag 0x1FF is set, so this row holds the per-entry handlers of that area; entries (asm data listing): [0] St0c_scene_spawn_list_once_d, [1] Scene_idle_handler, [2] Scene_idle_handler, [3] Scene_idle_handler; no C user (reached through the row table only); identifier-only |
| `st0c 0x8010C818` | `St0c_area9_entry_handlers` (was `D_8010C818`) | data | Row of `St0c_area_handler_rows` for area 9 (its word 9 points here): `Stg_area_handler_run` at `src/ovl/st0c/subgate_scene_and_near_actors.c:433` calls the handler at `[area][entry]` while flag 0x1FF is set, so this row holds the per-entry handlers of that area; entries (asm data listing): [0] St0c_scene_spawn_list_once_e, [1] Scene_idle_handler, [2] Scene_idle_handler, [3] Scene_idle_handler; no C user (reached through the row table only); identifier-only |
| `st0c 0x8010C828` | `St0c_area10_entry_handlers` (was `D_8010C828`) | data | Row of `St0c_area_handler_rows` for area 10 (its word 10 points here): `Stg_area_handler_run` at `src/ovl/st0c/subgate_scene_and_near_actors.c:433` calls the handler at `[area][entry]` while flag 0x1FF is set, so this row holds the per-entry handlers of that area; entries (asm data listing): [0] St0c_scene_spawn_list_once_f, [1] Scene_idle_handler, [2] Scene_idle_handler, [3] Scene_idle_handler; no C user (reached through the row table only); identifier-only |
| `st0c 0x8010C838` | `St0c_area11_to_15_entry_handlers` (was `D_8010C838`) | data | Row of `St0c_area_handler_rows` for areas 11, 12, 13, 14, 15 (its words 11, 12, 13, 14, 15 point here): `Stg_area_handler_run` at `src/ovl/st0c/subgate_scene_and_near_actors.c:433` calls the handler at `[area][entry]` while flag 0x1FF is set, so this row holds the per-entry handlers of those areas; entries (asm data listing): [0] Scene_idle_handler, [1] Scene_idle_handler, [2] Scene_idle_handler, [3] Scene_idle_handler; no C user (reached through the row table only); identifier-only |

### m7-namepass41 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0c 0x8010CE94` | `St0c_hopper_collision_bounds` (was `D_8010CE94`) | data | Family copy of stem `hopper_collision_bounds`: `Stg_hopper_init` reads it in the place where the st05 copy reads `St05_hopper_collision_bounds`. (`src/ovl/st0c/subgate_scene_and_near_actors.c:945`) |
| `st0c 0x8010CEA0` | `St0c_hopper_puff_frames` (was `D_8010CEA0`) | data | Family copy of stem `hopper_puff_frames`: `Stg_hopper_bounce_drop` reads it in the place where the st05 copy reads `St05_hopper_puff_frames`. (`src/ovl/st0c/subgate_scene_and_near_actors.c:1234`) |
| `st0c 0x8010CEA4` | `St0c_hopper_puff_points` (was `D_8010CEA4`) | data | Family copy of stem `hopper_puff_points`: `Stg_hopper_bounce_drop` reads it in the place where the st05 copy reads `St05_hopper_puff_points`. (`src/ovl/st0c/subgate_scene_and_near_actors.c:1234`) |
| `st0c 0x8010CEB4` | `St0c_hopper_burst_points` (was `D_8010CEB4`) | data | Family copy of stem `hopper_burst_points`: `Stg_actor_shadow_take_hit` reads it in the place where the st05 copy reads `St05_hopper_burst_points`. (`src/ovl/st0c/subgate_scene_and_near_actors.c:1387`) |
| `st0c 0x8010D65C` | `St0c_talk_npc_collision_bounds` (was `D_8010D65C`) | data | Family copy of stem `talk_npc_collision_bounds`: `Stg_talk_npc_setup` reads it in the place where the st05 copy reads `St05_talk_npc_collision_bounds`. (`src/ovl/st0c/subgate_scene_and_near_actors.c:2804`) |
| `st0c 0x8010D7A8` | `St0c_route_actor_message_ids` (was `D_8010D7A8`) | data | Family copy of stem `route_actor_message_ids`: `Stg_route_actor_step` reads it in the place where the st06 copy reads `St06_route_actor_message_ids`. (`src/ovl/st0c/turning_and_leashed_actors.c:1992`) |
| `st0c 0x8010D7AC` | `St0c_route_and_facing_collision_bounds` (was `D_8010D7AC`) | data | Family copy of stem `route_and_facing_collision_bounds`: `Stg_facing_actor_init` reads it in the place where the st06 copy reads `St06_route_and_facing_collision_bounds`. (`src/ovl/st0c/route_and_facing_actors.c:269`) |
| `st0c 0x8010D7E8` | `St0c_colour_pulse_fade_steps` (was `D_8010D7E8`) | data | Family copy of stem `colour_pulse_fade_steps`: `Stg_colour_pulse_step` reads it in the place where the st12 copy reads `St12_colour_pulse_fade_steps`; st00 names its copy `St00_colour_pulse_steps`, st12's more specific stem (the step takes the entry from the colour word f18) is kept. (`src/ovl/st0c/route_and_facing_actors.c:641`) |
| `st0c 0x8010D6FC` | `St0c_route_and_facing_actor_subtypes` (was `D_8010D6FC`) | data | Family copy of stem `route_and_facing_actor_subtypes`: `Stg_dispatch_subtype` calls entry f3; slots `Stg_route_actor_run`, `Stg_facing_actor_run`, as `St19_route_and_facing_actor_subtypes`. (`src/ovl/st0c/turning_and_leashed_actors.c:1920`) |
| `st0c 0x8010BEDC` | `St0c_subgate_scene_lead_child_rows` (was `D_8010BEDC`) | data | behaviour: `Stg_step_subgate_entry_scene` case 0 fills four class 0x20 actors from these rows (f00..f0F, heading, position) and stores them in the lead actor's slots at +0xCC. (`src/ovl/st0c/subgate_scene_and_near_actors.c:80`) |
| `st0c 0x8010BE8C` | `St0c_subgate_scene_actor_rows` (was `D_8010BE8C`) | data | behaviour: `Stg_step_subgate_entry_scene` case 0 then fills four more class 0x20 actors from these rows (same layout), not linked to the lead actor. (`src/ovl/st0c/subgate_scene_and_near_actors.c:80`) |
| `st0c 0x801129A0` | `St0c_subgate_scene_lead_actor` (was `D_801129A0`) | data | behaviour: `Stg_step_subgate_entry_scene` stores the lead actor it takes here and plays sounds at its position; `Stg_finish_subgate_entry_scene` places it. (`src/ovl/st0c/subgate_scene_and_near_actors.c:80`) |
| `st0c 0x8010BF2C` | `St0c_subgate_scene_camera_commands` (was `D_8010BF2C`) | data | behaviour: `Stg_step_subgate_entry_scene` case 0 stores it in D_800BC7F0, the camera command list. (`src/ovl/st0c/subgate_scene_and_near_actors.c:80`) |
| `st0c 0x8010C078` | `St0c_subgate_scene_cues` (was `D_8010C078`) | data | behaviour: `Stg_step_subgate_entry_scene` case 0 stores it in the controller's fA4, the cue table. (`src/ovl/st0c/subgate_scene_and_near_actors.c:80`) |
| `st0c 0x8010BF78` | `St0c_subgate_scene_case7_camera_commands` (was `D_8010BF78`) | data | behaviour: `Stg_step_subgate_entry_scene` case 7 (player pos.z < 0x1C20) stores it in D_800BC7F0. (`src/ovl/st0c/subgate_scene_and_near_actors.c:80`) |
| `st0c 0x8010C088` | `St0c_subgate_scene_case7_cues` (was `D_8010C088`) | data | behaviour: `Stg_step_subgate_entry_scene` case 7 stores it in the controller's fA4. (`src/ovl/st0c/subgate_scene_and_near_actors.c:80`) |
| `st0c 0x8010CB70` | `St0c_area0_spawn_record` (was `D_8010CB70`) | data | behaviour: `St0c_spawn_area_record_and_swap_tile_node` (area 0 handler) passes it to `Scene_spawn_record` on its first step. (`src/ovl/st0c/subgate_scene_and_near_actors.c:445`) |
| `st0c 0x8010CB40` | `St0c_spawn_list_C7A8_C7B8` (was `D_8010CB40`) | data | behaviour: `St0c_spawn_list_set_FF_C7A8_0` and `St0c_spawn_list_set_FF_C7B8_0` pass it to `Scene_spawn_list` once, then set f04 to 0xFF. (`src/ovl/st0c/subgate_scene_and_near_actors.c:461`) |
| `st0c 0x8010CB48` | `St0c_scene_spawn_list_ab` (was `D_8010CB48`) | data | behaviour: `St0c_scene_spawn_list_once_a` and `St0c_scene_spawn_list_once_b` pass it to `Scene_spawn_list` once. (`src/ovl/st0c/subgate_scene_and_near_actors.c:519`) |
| `st0c 0x8010CB50` | `St0c_scene_spawn_list_c` (was `D_8010CB50`) | data | behaviour: `St0c_scene_spawn_list_once_c` passes it to `Scene_spawn_list` once. (`src/ovl/st0c/subgate_scene_and_near_actors.c:537`) |
| `st0c 0x8010CB58` | `St0c_scene_spawn_list_d` (was `D_8010CB58`) | data | behaviour: `St0c_scene_spawn_list_once_d` passes it to `Scene_spawn_list` once. (`src/ovl/st0c/subgate_scene_and_near_actors.c:546`) |
| `st0c 0x8010CB60` | `St0c_scene_spawn_list_e` (was `D_8010CB60`) | data | behaviour: `St0c_scene_spawn_list_once_e` passes it to `Scene_spawn_list` once. (`src/ovl/st0c/subgate_scene_and_near_actors.c:555`) |
| `st0c 0x8010CB68` | `St0c_scene_spawn_list_f` (was `D_8010CB68`) | data | behaviour: `St0c_scene_spawn_list_once_f` passes it to `Scene_spawn_list` once. (`src/ovl/st0c/subgate_scene_and_near_actors.c:564`) |
| `st0c 0x8010CBC0` | `St0c_flag30_lock_flags` (was `D_8010CBC0`) | data | behaviour: `Stg_step_subgate_flag_transition` passes it with `St0c_scene_lock_slot_ids` to `Scene_apply_area_lock_rows` once flag 0x30 is set (as `St14_flag50_lock_flags`). (`src/ovl/st0c/subgate_scene_and_near_actors.c:484`) |
| `st0c 0x8010D874` | `St0c_flag_21B_spawn_record` (was `D_8010D874`) | data | behaviour: `St0c_flag_1FF_set_with_flag_21B_spawn` passes it to `Scene_spawn_preserving_slot` when flag 0x21B is set and 0x22A clear (as `St10_flag_21B_spawn_record`). (`src/ovl/st0c/subgate_scene_and_near_actors.c:578`) |
| `st0c 0x8010CC00` | `St0c_stage_start_spawn_records` (was `D_8010CC00`) | data | behaviour: `Stg_stage_start_setup_cue_script` passes these 0x14-byte records to `Scene_spawn_record`. (`src/ovl/st0c/subgate_scene_and_near_actors.c:808`) |
| `st0c 0x8010CC3C` | `St0c_stage_start_camera_commands` (was `D_8010CC3C`) | data | behaviour: `Stg_stage_start_setup_cue_script` stores it in D_800BC7F0 on stages other than 0xB. (`src/ovl/st0c/subgate_scene_and_near_actors.c:808`) |
| `st0c 0x8010CD3C` | `St0c_stage_B_start_camera_commands` (was `D_8010CD3C`) | data | behaviour: `Stg_stage_start_setup_cue_script` stores it in D_800BC7F0 on stage 0xB. (`src/ovl/st0c/subgate_scene_and_near_actors.c:808`) |
| `st0c 0x8010CE4C` | `St0c_stage_start_scene_cues` (was `D_8010CE4C`) | data | behaviour: `Stg_stage_start_setup_cue_script` stores it in fA4, the cue script the step handler runs. (`src/ovl/st0c/subgate_scene_and_near_actors.c:808`) |
| `st0c 0x8010D668` | `St0c_turning_actor_collision_bounds` (was `D_8010D668`) | data | behaviour: `Stg_turning_actor_init` stores it in f78 (the box pointer `Contact_probe_actor` reads; as `St10_turning_actor_collision_bounds`). (`src/ovl/st0c/turning_and_leashed_actors.c:469`) |
| `st0c 0x8010D6D8` | `St0c_sprite_drop_frame_u` (was `D_8010D6D8`) | data | behaviour: `Stg_sprite_drop_init` and `Stg_sprite_drop_step` copy byte 2k to +0x96 (texture u) when f0F has no mask 8 (as `St10_sprite_drop_frame_u`). (`src/ovl/st0c/turning_and_leashed_actors.c:1823`) |
| `st0c 0x8010D6D9` | `St0c_sprite_drop_frame_v` (was `D_8010D6D9`) | data | behaviour: the same two copy byte 2k + 1 to +0x97 when f0F has no mask 8. (`src/ovl/st0c/turning_and_leashed_actors.c:1823`) |
| `st0c 0x8010D6E4` | `St0c_sprite_drop_mask8_frame_u` (was `D_8010D6E4`) | data | behaviour: `Stg_sprite_drop_init` and `Stg_sprite_drop_step` copy byte 2k to +0x96 when f0F has mask 8. (`src/ovl/st0c/turning_and_leashed_actors.c:1823`) |
| `st0c 0x8010D6E5` | `St0c_sprite_drop_mask8_frame_v` (was `D_8010D6E5`) | data | behaviour: the same two copy byte 2k + 1 to +0x97 when f0F has mask 8. (`src/ovl/st0c/turning_and_leashed_actors.c:1823`) |
| `st0c 0x8010D7C4` | `St0c_shot_collision_bounds` (was `D_8010D7C4`) | data | behaviour: `Stg_shot_init` stores it in f78 (the box pointer `Contact_probe_actor` reads; as `St10_shot_collision_bounds`). (`src/ovl/st0c/route_and_facing_actors.c:381`) |
| `st0c 0x8010D8E0` | `St0c_hold_marker_size_rows` (was `D_8010D8E0`) | data | behaviour: `Stg_hold_marker_init` copies row f03 to the size bytes +0x22, +0x23 and the halfwords +0x24, +0x26 (as `St10_hold_marker_size_rows`). (`src/ovl/st0c/route_and_facing_actors.c:1013`) |
| `st0c 0x801000E4` | `St0c_sprite_fx_case3_f24_bytes` (was `D_801000E4`) | data | behaviour: `Stg_sprite_fx_init` sub-type 3 sets f24 from the byte (s8)f0C of this rodata word (as `St10_sprite_fx_case3_f24_bytes`). (`src/ovl/st0c/route_and_facing_actors.c:688`) |
| `st0c 0x801000E8` | `St0c_sprite_fx_case3_f0C_bytes` (was `D_801000E8`) | data | behaviour: `Stg_sprite_fx_init` sub-type 3 replaces f0C with the byte (s8)f0C of this rodata word. (`src/ovl/st0c/route_and_facing_actors.c:688`) |

### m7-namepass47 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0c 0x8010C0A0` | `St0c_pool_20_kind_00_subhandlers` (was `D_8010C0A0`) | data | Reached through `St0c_pool_20_handler_rows`[0x00] (the only words of that row table equal to this address in the linked image). `Actor_step_pool_20` (`src/main/game_states.c:1078`) calls `rows[actor->kind][actor->sub]` through scratchpad 0x58, where `Stg_install_kind_handlers` installs `St0c_pool_20_handler_rows` (`src/ovl/st0c/subgate_scene_and_near_actors.c:357`). Extent: 0x8010C0A0..0x8010C0A7 (two words, stride 4, up to the next label 0x8010C0A8); slot [0] `Stg_near_actor_run`, [1] `Stg_run_state_clear_f35C`. Same stem as `St04_pool_20_kind_00_subhandlers`. |
| `st0c 0x8010C0A8` | `St0c_pool_20_shared_near_actor_subhandlers` (was `D_8010C0A8`) | data | Reached through `St0c_pool_20_handler_rows`[0x05], [0x13], [0x15] and [0x24] (the only words of that row table equal to this address in the linked image). `Actor_step_pool_20` (`src/main/game_states.c:1078`) calls `rows[actor->kind][actor->sub]` through scratchpad 0x58, where `Stg_install_kind_handlers` installs `St0c_pool_20_handler_rows` (`src/ovl/st0c/subgate_scene_and_near_actors.c:357`). Extent: 0x8010C0A8..0x8010C0AB (one word, sub 0); slot [0] `Stg_near_actor_run`. Shared by four kinds; same stem as `St0f_pool_20_shared_near_actor_subhandlers` and `St10_pool_20_shared_near_actor_subhandlers`. |
| `st0c 0x8010C0AC` | `St0c_pool_20_kind_10_subhandlers` (was `D_8010C0AC`) | data | Reached through `St0c_pool_20_handler_rows`[0x10] (the only words of that row table equal to this address in the linked image). `Actor_step_pool_20` (`src/main/game_states.c:1078`) calls `rows[actor->kind][actor->sub]` through scratchpad 0x58, where `Stg_install_kind_handlers` installs `St0c_pool_20_handler_rows` (`src/ovl/st0c/subgate_scene_and_near_actors.c:357`). Extent: 0x8010C0AC..0x8010C0AF (one word, sub 0); slot [0] `Stg_actor_slot_run`. |
| `st0c 0x8010C0B0` | `St0c_pool_20_kind_33_subhandlers` (was `D_8010C0B0`) | data | Reached through `St0c_pool_20_handler_rows`[0x33] (the only words of that row table equal to this address in the linked image). `Actor_step_pool_20` (`src/main/game_states.c:1078`) calls `rows[actor->kind][actor->sub]` through scratchpad 0x58, where `Stg_install_kind_handlers` installs `St0c_pool_20_handler_rows` (`src/ovl/st0c/subgate_scene_and_near_actors.c:357`). Extent: 0x8010C0B0..0x8010C0B3 (one word, sub 0); slot [0] `Stg_turning_actor_run` (also renamed in `docs/playthrough/1-forest-cardon.md`). |
| `st0c 0x8010C0B4` | `St0c_pool_20_kind_3B_subhandlers` (was `D_8010C0B4`) | data | Reached through `St0c_pool_20_handler_rows`[0x3B] (the only words of that row table equal to this address in the linked image). `Actor_step_pool_20` (`src/main/game_states.c:1078`) calls `rows[actor->kind][actor->sub]` through scratchpad 0x58, where `Stg_install_kind_handlers` installs `St0c_pool_20_handler_rows` (`src/ovl/st0c/subgate_scene_and_near_actors.c:357`). Extent: 0x8010C0B4..0x8010C0B7 (one word, sub 0); slot [0] `Stg_shooter_run` (as `St10_pool_20_kind_3B_subhandlers`). |
| `st0c 0x8010C0B8` | `St0c_pool_20_kind_4E_subhandlers` (was `D_8010C0B8`) | data | Reached through `St0c_pool_20_handler_rows`[0x4E] (the only words of that row table equal to this address in the linked image). `Actor_step_pool_20` (`src/main/game_states.c:1078`) calls `rows[actor->kind][actor->sub]` through scratchpad 0x58, where `Stg_install_kind_handlers` installs `St0c_pool_20_handler_rows` (`src/ovl/st0c/subgate_scene_and_near_actors.c:357`). Extent: 0x8010C0B8..0x8010C0BB (one word, sub 0; `St0c_pool_20_handler_rows` starts at 0x8010C0BC); slot [0] `Stg_leash_obj_run` (as `St10_pool_20_kind_4E_subhandlers`). |

### m7-subrec9 r1

Sub-record typing of `src/ovl/st0c/turning_and_leashed_actors.c` (PS1-layout views; [M33]: each new field cites at least two readers). No renames
of existing names. All types are file-local to `turning_and_leashed_actors.c`; the existing `StgShooter308`/`StgShooterRec` (`include/ovl/stgrec.h`)
now also type the shooter's +0x308 block in `Stg_shooter_run`, `Stg_shooter_watch` and `Stg_shooter_wait_next_shot` (`Stg_shooter_step` stays a byte view: its word read over f330/f332 is devicelint D22 through a typed base).

| Type / field | Readers | Source |
|---|---|---|
| `StgTalkSub.resume_mode` (u8, +0x2E8 + 0x4C) | `Stg_turning_actor_check_attack` (stores f09), `Stg_turning_actor_fire_burst` (as `StgBurstTail.resume_mode`, restores f09); `StgSub2E8.f4C` in `Stg_turning_actor_update` | the same byte saved before state 3 / 5 |
| `StgTalkSub.resume_state` (u8, 0x4D) | `Stg_turning_actor_check_attack` (stores the state byte), `Stg_turning_actor_fire_burst` (`StgBurstTail.resume_state`, restores it) | |
| `StgTalkSub.throws_left` (u8, 0x4F) | `Stg_turning_actor_check_attack` (= 3), `Stg_turning_actor_throw_fragments` (tests, counts down) | |
| `StgTalkSub.throw_delay` (u8, 0x51) | `Stg_turning_actor_check_attack` (= 0), `Stg_turning_actor_throw_fragments` (tests, = 5, counts down) | |
| `StgTalkSub.burst_timer` (u8, 0x52) | `Stg_turning_actor_check_attack` (= 3), `Stg_turning_actor_fire_burst` (`StgBurstTail.timer`, counts down) | |
| `St0cRoute` (block at +0xCC; moved above its new readers, size 0x22 -> 0x28) | `Stg_route_aim_point`, `Stg_route_walk_to_point`, `Stg_route_turn_advance`, `Stg_route_actor_init` | as st03's St03Route |
| `.dist` (s32, 0x10 = StgRec 0xDC) | `Stg_route_aim_point` (stores), `Stg_route_walk_to_point` (reads, stores) | the distance to the current route point (func_800302E4) |
| `.prev_dist` (s32, 0x14 = 0xE0) | `Stg_route_aim_point`, `Stg_route_walk_to_point` (compared with the new dist) | |
| `.top_speed` (s16, 0x1E = 0xEA) | `Stg_route_actor_init` (= 0x140), `Stg_route_walk_to_point` (f44 accelerates until equal) | |
| `.f25`, `.f26` (u8, 0x25/0x26 = 0xF1/0xF2) | `Stg_route_actor_init` (cleared), `Stg_route_actor_step` (as `StgSubCC.f25/f26`) | the message flag and index |
| `St0cRouteRec` (whole-record view of the route actor) | `Stg_route_actor_run`, `Stg_route_actor_init`, `Stg_route_aim_point`, `Stg_route_walk_to_point`, `Stg_route_turn_advance` | |
| `.matrix` (MATRIX, 0x8C) | `Stg_route_actor_run`, `Stg_route_actor_init` (RotMatrixYXZ output, ScaleMatrix) | |
| `.pos_copy` (StgPos, 0xAC) | `Stg_route_actor_run`, `Stg_route_actor_init` (= pos) | |
| `.route` (St0cRoute, 0xCC) | as St0cRoute above | |
| `St0cDropRec` (whole-record view of the dropping sprite) | `Stg_sprite_drop_init`, `Stg_sprite_drop_step` | the sprite packet after f88 (header) and f8C (colour) |
| `.sprite_x`, `.sprite_y`, `.sprite_z` (s16, 0x90..0x94) | both (copied from pos) | |
| `.tex_u`, `.tex_v` (u8, 0x96/0x97) | both (from `St0c_sprite_drop_frame_u/v` and the mask-8 tables) | |
| `.size` (u16, 0x98) | `Stg_sprite_drop_init` (stores 0x20 / 0x10, passes it to func_800341BC), `Stg_sprite_drop_step` (passes `(u16)f98`, the same halfword) | |
| `.scroll` (u16, 0x9A) | `Stg_sprite_drop_init` (= 0), `Stg_sprite_drop_step` ((+ 8) & 0x3F) | |

### m7-subrec30 r1

Sub-record typing of `src/ovl/st0c/route_and_facing_actors.c` (PS1-layout views; [M33]: each new field cites at least two different reading
functions with the same offset, width and load opcode). No renames of existing names. The new types are file-local to
`route_and_facing_actors.c`; existing shared types used: `StgRec` (`fCC`, `fD0`, `fD4` in `Stg_route_actor_check_links`), `StgMove` (`fix2.y`,
`fix2.z`, `pos2` in `Stg_update_aimed_shot`), `StgFx` (`f14`, `f1C`, `f1E`, `f20`, `f22`, `f23`, `f24`, `f26` stores in
`Stg_hold_marker_init`; `f18` in `Stg_sprite_fx_fade_grow` and `Stg_sprite_fx_fade_spread`).

| Name | Readers (load opcode) | Notes |
| --- | --- | --- |
| `St0cRouteBlk` (the route block at 0xCC, 0x28 bytes) | `Stg_route_point_event`, `Stg_route_curve_to_point`, `Stg_route_actor_check_links` | the same bytes as turning_and_leashed_actors.c's file-local `St0cRoute`; the distance words, the halfword at 0x1E and the bytes at 0x21/0x23 have one reader each here and stay padding |
| `.point` (u8, 0x20 = 0xEC) | `Stg_route_point_event` (lbu, the mode switch and the table index), `Stg_route_curve_to_point` (lbu, table index); turning_and_leashed_actors.c `Stg_route_aim_point`, `Stg_route_walk_to_point` | the route point index |
| `.link_flags` (u8, 0x22 = 0xEE) | `Stg_route_point_event` (lbu, tests 1/2/4/8), `Stg_route_actor_check_links` (lbu, clears them) | one bit per link word at 0xCC..0xD8 |
| `St0cRouteView` (whole-record view: 0xCC head bytes, then `route`) | the three route handlers above | |
| `St0cShotFixHi` (whole-record view, 0x28 bytes) | `Stg_shot_init`, `Stg_update_aimed_shot` | the high halfwords of the 16.16 position words f1C/f20/f24 (StgMove fix) |
| `.fix_x_hi`, `.fix_y_hi`, `.fix_z_hi` (u16, 0x1E/0x22/0x26) | `Stg_shot_init` (lhu), `Stg_update_aimed_shot` (lhu) | copied into pos and pos.x to 0xAC |

## m7-subrechdr1 r1: shared-header members read in this unit

| Address | Name | Kind | Source |
|---|---|---|---|
| `include/ovl/stgrec.h` (StgTail348 member) | `StgTail348.hit_flags` | field | The word at +0x14 of the 0x348 tail (StgRec f35C and f35E as one word), padding in `StgTail348` until now. 18 functions in 11 overlay files read it with `lw` (MJS objdump 261208-102559-932319); they test bits 25 and 29 or the low 24 bits, which an st05 comment names the damage taken; the handlers pass its address to func_800341BC as the hit result. Name from that use (m7-subrechdr1, shared-header pass). |
| `include/ovl/stgrec.h` (StgSubTail member) | `StgSubTail.centre_z` | field | The halfword at +0x10 of the 0x348 tail (StgRec f354.z), padding in `StgSubTail` until now. Every overlay's `Stg_wander_walk` (18) reads it with `lh` and clamps pos.z to it plus or minus `f16`, as it clamps pos.x to f354.x plus or minus f35C: the z of the wander centre (m7-subrechdr1). |

### m7-subrec104 r1

Second pass in `src/ovl/st0c/turning_and_leashed_actors.c`; no existing names changed. The file-local `StgSub2E8` extends from 0x50 to 0x54 bytes, keeping +0x4D..+0x52 as padding and adding one unsigned byte. Owner-relative callee extents and protected bodies remain unchanged.

| Type / field | Distinct reading functions and opcodes | Uses changed |
| --- | --- | --- |
| Existing `StgSub2E8.f4B` (u8, +0x4B = actor +0x333) | `Stg_turning_actor_approach`: `lbu` at object +0x164C; `Stg_turning_actor_recoil`: `lbu` at +0x1B8C/+0x1BC0, `sb` at +0x1BAC/+0x1BE0 | Approach's raw byte test now uses the existing field inline; no one-use pointer local added. |
| New `StgSub2E8.cooldown` (u8, +0x53 = actor +0x33B) | `Stg_turning_actor_fire_burst`: `lbu` at +0x1784 through `StgBurstTail.cooldown`; `Stg_turning_actor_check_attack`: `lbu` at +0x1EA0/+0x1ED4 through `StgTalkSub.f53` | `Stg_timed_retreat_step` and `Stg_turning_actor_recoil` clear the same byte with `sb` (BASE +0x1B20, +0x1C18/+0x1C68). |

Offsets/opcodes above are from the BASE built object in MJS `261209-105308-31ea2c` at `cf3f4653e1321d3d7b577c92d5d4e3ac5c17837b`. Store-only sites do not count as readers. The +0x318 word triple, route bytes and shared-header carries remain raw with their existing tags.

Resumed-check correction: MJS `261209-113116-a35580` reports `StgSub2E8.cooldown +0x53 lbu M33: 0 reading function(s) (none)`. The readers above use other file-local view types and do not qualify as readers of this new field in subreclint. Commit `145779f6aa` therefore removes the new field and restores the four tagged raw +0x33B stores and the original 0x50-byte view. The earlier extension and cooldown row document the attempted form only; the sole retained source change is approach's existing `StgSub2E8.f4B` access. No new type or field remains.
## m7-subrechdr2 r1: shared-header members read in this unit

| Address | Name | Kind | Source |
|---|---|---|---|
| `include/ovl/stgrec.h` (StgHdlRec member) | `StgHdlRec.countdown` | field | The word at +0x0C of the handler record (`StgRec` has only the byte `f0C` there), padding in `StgHdlRec` until now: the stage-start countdown `Stg_stage_start_step` sets to 0x17 and counts down to 0 (`sw 12`, `lw 12`, `sw 12`; st0b and st0c copies, and st02 `Stg_scene_step_start`; MJS `261209-093211-a02b19`). Typed in this unit's copy; st0b's is extentlint-baselined. |

## m7-subrec127 r1: first sub-record typing pass in `text.c`

No new types or fields; no renames. Existing shared types reused, each at the offset, width and signedness of the original access
(the original casts already had the field's type, so each load/store opcode is unchanged; `make check` byte-identical per commit):

| Function | Site | Type and field | Access |
|---|---|---|---|
| `Stg_cue_player_idle`, `Stg_cue_player_walk_neg_z_30_ticks`, `Stg_cue_player_walk_pos_z`, `Stg_cue_player_clear_script_bytes` | player work +0x448, +0x430, +0x168, +0x169 | `PL_WORK.f448` (`u8`), `PL_WORK.savedFix.z` (`s32`), `PL_WORK.f168`/`f169` (`u8`) through `((PL_WORK *)rec)`, as the st0b copies (`lake_encounter.c`) | `sb`; `lw`/`sw` |
| `Stg_hopper_hop_back` | tail +0x08 | `StgTail348.f8` (`s16`; was `((StgSubTail *)sub)->f8`, the same `s16`) | `sh` |
| `St0c_spawn_area_record_and_swap_tile_node` | spawned record +0x06 | `StgRec.f06` (`u8`; the spawned record cast once, as st1a and st04 cast `Scene_spawn_record`'s result) | `lbu`/`sb` |

Kept raw and tagged (35 lines at the tip): the countdowns of `Stg_near_mode1_wait`, `Stg_near_mode2_wait` and `Stg_wander_wait` (the object
decrements the halfword +0x350 with `lhu`, while `StgRec.f350` is `s16`: signedness lesson; subreclint found it, the bodies went back to
BASE); the base casts of the 0x348 tail to its shared views (`StgTail348`, `StgSubTail`,
`StgDamageTail`, `StgSubHit`, `StgSub348`, `StgEffectStepTail`, file-local `StgSubBox`: views wider than `StgRec.sub`, extent
lesson); owner extents passed to callees (`Chase_init` +0x36C, `func_80031F84` tail +0x1C twice); the `D_80098844` descriptor byte
+0x19 (cross-overlay record); the word +0x35C/tail +0x14 of `Stg_actor_shadow_take_hit` (`StgRec` and `StgDamageTail` declare `s16`
halves there; a word view would be a cast between tail views); the byte store at +0xEC of `Stg_finish_subgate_entry_scene` (`StgRec.fEC`
is a `u32`: partial-field store); `Stg_step_subgate_entry_scene`'s `actor_slots` word array from +0xCC (runs over `fCC`..`fD8`, no array member); the 0x14-byte
spawn-record stride of the stage-start loop (records passed to `Scene_spawn_record` as `u8 *`); `Stg_near_mode2_walk`'s tail +0x1A
reread (codegen comment, protected) and its `StgPos` copy from tail +0xC (`StgSubTail.fC` is a `u32`; `rec->f354` is another base
register); the `VECTOR` halfword reads of `Stg_player_in_front_box` (with its `D_800B51C4` line); the FAKEMATCH bodies (4, untouched)
and the `StgSubBox` comment.

### m7-subrec233 r1 (sub-record typing, second pass on `text.c`, from `Stg_hopper_bounce_drop`)

No new type, field or name: the pass reuses shared views only.

| Address | Name | Kind | Source |
| --- | --- | --- | --- |
| `st0c StgRec +0x0A` | shared `StgRec.state` | field (u8, sb) | `Stg_near_mode1_wait`, `Stg_near_mode2_wait` and `Stg_wander_wait` set the state byte through the record (as st11 m7-subrec130); the +0x350 countdowns stay raw (lhu vs `s16 f350`). |
| `st0c StgRec +0x35C` | shared `StgTail348.hit_flags` (u32, `include/ovl/stgrec.h`, unchanged) | field (u32, lw) | `Stg_actor_shadow_take_hit` reads the hit word twice from the record (`((StgTail348 *)((u8 *)rec + 0x348))->hit_flags`) through the word member the shared tail view now has; the same member `Stg_hopper_*` in st10/st11 use. Bytes identical. |

Kept raw and tagged: the third hit-word read through `t + 0x14` in `Stg_actor_shadow_take_hit` (`t` is `StgDamageTail *`, size `0x24` < `sizeof(StgTail348)` `0x3C`, so casting `t` to `StgTail348 *` fails `extentlint [3d]`); the base casts of the 0x348 tail to its shared views; the `D_80098844` descriptor byte +0x19; the
`func_80031F84` tail +0x1C extents; `Stg_near_mode2_walk`'s protected +0x1A reread and its tail +0xC `StgPos` copy; the
`D_800B51C4` lines (19, untouched); the FAKEMATCH bodies.

## Route event survey (m7-routesub1)

In `route_and_facing_actors.c`, `Stg_route_point_event` uses `St0cRouteView.route`.
The event and `Stg_route_curve_to_point` both write the distance words
at route +0x10 and +0x14. Neither reads them. Only the event reads the
+0x21 countdown (`lb`) and +0x23 cue flag (`lbu`). Keep these sites tagged.

## m7-wordview4 (StgRec words +0x44, +0xBC, +0x374 through StgRecWords, 2026-12-15)

- `Stg_sprite_drop_step` tests the mask word +0xBC as `((StgRecWords *)rec)->wBC` (`lw`); still tagged `/* PS1-layout */`; byte-identical (MATCHING kept). No names changed.

### m7-gname5 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0c 0x8010C47E` | `St0c_entry_0_trigger_0_dest_stage` (was `D_8010C47E`) | data | `St0c_entry_scratchpad50_words[0]` at 0x8010C4D8 points to 0x8010C478. As for `St04_entry_0_trigger_0_dest_stage`, trigger 0 byte +6 is the destination. `Stg_entry_setup` writes 3 or 0x1B (`text.c:409,411`). The scan copies b6 to `Stage_request[0].b16` (`Stage_request_stage`, `src/main/collide_moji_hud.c:3340`). |
| `st0c 0x8010D854` | `St0c_hold_marker_reach_box` (was `D_8010D854`) | data | Pool E0 kind 0x28 calls `Stg_run_state_clear_f48`. Its first state `Stg_hold_marker_init` stores this address in f10 (`route_and_facing_actors.c:1098`). `Actor_seek_target` passes `SeekPoolSlot50.owner` at +0x10 to `Actor_probe_reach_box` (`src/main/actor_actions.c:3233`). |

## m7-wordview5 (StgRec low halves +0x1C/+0x20/+0x24 and the +0xE6 halfword through StgRecPosHalves, 2026-12-15)

- `route_and_facing_actors.c` `Stg_sprite_fx_fade_grow` and `Stg_sprite_fx_fade_spread`: the `u16` size add at +0x24 (`lhu`/`sh`) now reads `((StgRecPosHalves *)r)->f24_lo`; still tagged `/* PS1-layout */`; byte-identical (MATCHING kept).
- Kept raw (tagged as before): `route_and_facing_actors.c` `Stg_hold_marker_init`'s whole line (the +0x24 `u16` read and the +0x1E halfword it shares a line with) stays as at BASE: the +0x24 read through `f24_lo` drew a devicelint D22 finding on the raw +0x1E cast in the same changed line (tip gate 261215-084440-7e7621), so the tip fix put the BASE spelling back.
- Members: the view members `f1C_lo`/`f20_lo`/`f24_lo` (`u16`) and `fE4_hi` (`s16`, byte 230) of `StgRecPosHalves` in `include/ovl/stgrec.h`. No names changed.

### m7-gname13 r1

| Address | Name | Kind | Source |
| --- | --- | --- | --- |
| `st0c 0x8010D408` | `St0c_near_actor_reach_box` (was `D_8010D408`) | data | behaviour: reach-box table address stored in `actor->f10` in `Stg_near_actor_init` (`src/ovl/st0c/subgate_scene_and_near_actors.c:1503`; family stem `_near_actor_reach_box`). |
| `st0c 0x8010D7B8` | `St0c_route_and_facing_reach_box` (was `D_8010D7B8`) | data | behaviour: reach-box table address stored in `rec->f10` in `Stg_route_actor_init` and `Stg_facing_actor_init` (`src/ovl/st0c/turning_and_leashed_actors.c:2040`, `src/ovl/st0c/route_and_facing_actors.c:303`; family stem `_route_and_facing_reach_box`). |

### m7-frenb1 r1 (row P1)

| Address | Name | Kind | Source |
|---|---|---|---|
| `StgHdlRec.countdown` | `f0C` (was `countdown`) | field | `.team/m7-renameplan2-r1-report.md` row P1; sites: `include/ovl/stgrec.h`, `src/ovl/st0c/subgate_scene_and_near_actors.c` |

### m7-frenb1 r1 (row R3)

| Address | Name | Kind | Source |
|---|---|---|---|
| `StgBurstTail.f32E` | `countdown` (was `f32E`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R3 (F§2.3); sites: `src/ovl/st0c/turning_and_leashed_actors.c` |
| `StgBurstTail.f332` | `flags_and_recoil` (was `f332`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R3 (grp2:136); sites: `src/ovl/st0c/turning_and_leashed_actors.c` |
| `StgBurstTail.f338` | `throw_delays` (was `f338`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R3 (grp2:136); sites: `src/ovl/st0c/turning_and_leashed_actors.c` |
| `StgSub2E8.f0` | `hit_x` (was `f0`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R3 (F§2.3); sites: `src/ovl/st0c/turning_and_leashed_actors.c` |
| `StgSub2E8.f2` | `hit_y` (was `f2`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R3 (F§2.3); sites: `src/ovl/st0c/turning_and_leashed_actors.c` |
| `StgSub2E8.f4` | `hit_z` (was `f4`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R3 (F§2.3); sites: `src/ovl/st0c/turning_and_leashed_actors.c` |
| `StgSub2E8.f8` | `hit_word` (was `f8`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R3 (F§2.3); sites: `src/ovl/st0c/turning_and_leashed_actors.c` |
| `StgSub2E8.f40` | `flinch_damage` (was `f40`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R3 (F§2.3); sites: `src/ovl/st0c/turning_and_leashed_actors.c` |
| `StgSub2E8.f42` | `attr` (was `f42`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R3 (F§2.3); sites: `src/ovl/st0c/turning_and_leashed_actors.c` |
| `StgSub2E8.f44` | `part_angle` (was `f44`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R3 (F§2.3); sites: `src/ovl/st0c/turning_and_leashed_actors.c` |
| `StgSub2E8.f4A` | `flags` (was `f4A`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R3 (F§2.3); sites: `src/ovl/st0c/turning_and_leashed_actors.c` |
| `StgSub2E8.f4B` | `recoil_frames` (was `f4B`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R3 (F§2.3); sites: `src/ovl/st0c/turning_and_leashed_actors.c` |
| `StgSub2E8.f4C` | `resume_mode` (was `f4C`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R3 (F§2.3); sites: `src/ovl/st0c/turning_and_leashed_actors.c` |
| `StgTalkSub.f08` | `hit_word` (was `f08`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R3 (F§2.3); sites: `src/ovl/st0c/turning_and_leashed_actors.c` |
| `StgTalkSub.f40` | `flinch_damage` (was `f40`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R3 (F§2.3); sites: `src/ovl/st0c/turning_and_leashed_actors.c` |
| `StgTalkSub.f42` | `attr` (was `f42`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R3 (F§2.3); sites: `src/ovl/st0c/turning_and_leashed_actors.c` |
| `StgTalkSub.f44` | `part_angle` (was `f44`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R3 (F§2.3); sites: `src/ovl/st0c/turning_and_leashed_actors.c` |
| `StgTalkSub.f48` | `sound_timer` (was `f48`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R3 (F§2.3); sites: `src/ovl/st0c/turning_and_leashed_actors.c` |
| `StgTalkSub.f49` | `side_sound_timer` (was `f49`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R3 (F§2.3); sites: `src/ovl/st0c/turning_and_leashed_actors.c` |
| `StgTalkSub.f4A` | `flags` (was `f4A`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R3 (F§2.3); sites: `src/ovl/st0c/turning_and_leashed_actors.c` |
| `StgTalkSub.f4E` | `attack_flags` (was `f4E`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R3 (F§2.3); sites: `src/ovl/st0c/turning_and_leashed_actors.c` |
| `StgTalkSub.f50` | `throw_delay` (was `f50`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R3 (F§2.3); sites: `src/ovl/st0c/turning_and_leashed_actors.c` |
| `StgTalkSub.f53` | `cooldown` (was `f53`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R3 (F§2.3); sites: `src/ovl/st0c/turning_and_leashed_actors.c` |
| `StgTalkSub.f54` | `throw_high` (was `f54`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R3 (F§2.3); sites: `src/ovl/st0c/turning_and_leashed_actors.c` |
| `StgTalkSub.f0C` | `near_slots` (was `f0C`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R3 (grp2:129); sites: `src/ovl/st0c/turning_and_leashed_actors.c` |
| `StgTalkSub.f28` | `probe_x_scale` (was `f28`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R3 (grp2:130); sites: `src/ovl/st0c/turning_and_leashed_actors.c` |
| `StgTalkSub.f2A` | `probe_y_scale` (was `f2A`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R3 (grp2:130); sites: `src/ovl/st0c/turning_and_leashed_actors.c` |
| `StgTalkSub.f2C` | `probe_z_scale` (was `f2C`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R3 (grp2:130); sites: `src/ovl/st0c/turning_and_leashed_actors.c` |
| `StgTalkSub.throw_delay` | `throw_interval` (was `throw_delay`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R3; sites: `src/ovl/st0c/turning_and_leashed_actors.c` |

### m7-frenb2 r1 (row 0c)

| Address | Name | Kind | Source |
|---|---|---|---|
| `StgSpawnInit.f00` | `actor_byte_00` (was `f00`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 0c (grp2:71); sites: `src/ovl/st0c/subgate_scene_and_near_actors.c` |
| `StgSpawnInit.f02` | `actor_byte_02` (was `f02`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 0c (grp2:71); sites: `src/ovl/st0c/subgate_scene_and_near_actors.c` |
| `StgSpawnInit.f03` | `actor_byte_03` (was `f03`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 0c (grp2:71); sites: `src/ovl/st0c/subgate_scene_and_near_actors.c` |
| `StgSpawnInit.f04` | `actor_byte_04` (was `f04`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 0c (grp2:71); sites: `src/ovl/st0c/subgate_scene_and_near_actors.c` |
| `StgSpawnInit.f05` | `actor_byte_05` (was `f05`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 0c (grp2:71); sites: `src/ovl/st0c/subgate_scene_and_near_actors.c` |
| `StgSpawnInit.f07` | `yaw_div16` (was `f07`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 0c (grp2:72); sites: `src/ovl/st0c/subgate_scene_and_near_actors.c` |
| `StgSpawnInit.f08` | `actor_param_0` (was `f08`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 0c (grp2:72); sites: `src/ovl/st0c/subgate_scene_and_near_actors.c` |
| `StgSpawnInit.f09` | `actor_param_1` (was `f09`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 0c (grp2:72); sites: `src/ovl/st0c/subgate_scene_and_near_actors.c` |
| `StgSpawnInit.f0A` | `actor_param_2` (was `f0A`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 0c (grp2:72); sites: `src/ovl/st0c/subgate_scene_and_near_actors.c` |
| `StgSpawnInit.f0B` | `actor_param_3` (was `f0B`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 0c (grp2:72); sites: `src/ovl/st0c/subgate_scene_and_near_actors.c` |
| `StgSpawnInit.f0C` | `x` (was `f0C`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 0c (grp2:72); sites: `src/ovl/st0c/subgate_scene_and_near_actors.c` |
| `StgSpawnInit.f0E` | `y` (was `f0E`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 0c (grp2:72); sites: `src/ovl/st0c/subgate_scene_and_near_actors.c` |
| `St0cDropRec.f0F` | `drop_flags` (was `f0F`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 0c (grp2:208); sites: `src/ovl/st0c/turning_and_leashed_actors.c` |
| `StgSpawnInit.f10` | `z` (was `f10`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 0c (grp2:72); sites: `src/ovl/st0c/subgate_scene_and_near_actors.c` |
| `St0cRoute.f1A` | `turn_angle` (was `f1A`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 0c (grp2:210); sites: `src/ovl/st0c/turning_and_leashed_actors.c` |
| `St0cRoute.f1C` | `half_turn_angle` (was `f1C`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 0c (grp2:210); sites: `src/ovl/st0c/turning_and_leashed_actors.c` |
| `St0cRoute.f25` | `message_latched` (was `f25`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 0c (grp2:211); sites: `src/ovl/st0c/turning_and_leashed_actors.c` |
| `St0cRoute.f26` | `message_index` (was `f26`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 0c (grp2:211); sites: `src/ovl/st0c/turning_and_leashed_actors.c` |

### m7-frenb4 r1 (row hSTG)

| Address | Name | Kind | Source |
|---|---|---|---|
| `PlWorkPosArr.fC4` | `target_pos` (was `fC4`) | field | `.team/m7-renameplan2-r1-report.md` row hSTG (hdr5:56); sites: `include/ovl/stgrec.h`, `src/ovl/st0c/turning_and_leashed_actors.c` |
| `StgRecVec3Arr.f198` | `launch_pos` (was `f198`) | field | `.team/m7-renameplan2-r1-report.md` row hSTG (hdr5:47); sites: `include/ovl/stgrec.h`, `src/ovl/st0c/turning_and_leashed_actors.c` |

### m7-frenb4 r1 (row hCC)

| Address | Name | Kind | Source |
|---|---|---|---|
| `StgSubCC.f25` | `message_latched` (was `f25`) | field | `.team/m7-renameplan2-r1-report.md` row hCC (hdr3:69–90); sites: `include/ovl/stgrec.h`, `src/ovl/st0c/turning_and_leashed_actors.c` |
| `StgSubCC.f26` | `message_index` (was `f26`) | field | `.team/m7-renameplan2-r1-report.md` row hCC (hdr3:69–90); sites: `include/ovl/stgrec.h`, `src/ovl/st0c/turning_and_leashed_actors.c` |

### m7-frenb4 r1 (row hFX)

| Address | Name | Kind | Source |
|---|---|---|---|
| `StgFx.kind` | `flag` (was `kind`) | field | `.team/m7-renameplan2-r1-report.md` row hFX (hdr2:52–63); sites: `include/ovl/stgrec.h`, `src/ovl/st0c/subgate_scene_and_near_actors.c`, `src/ovl/st0c/turning_and_leashed_actors.c`, `src/ovl/st0c/route_and_facing_actors.c` |
| `StgFx.f2` | `kind` (was `f2`) | field | `.team/m7-renameplan2-r1-report.md` row hFX (hdr2:52–63); sites: `include/ovl/stgrec.h`, `src/ovl/st0c/subgate_scene_and_near_actors.c`, `src/ovl/st0c/turning_and_leashed_actors.c`, `src/ovl/st0c/route_and_facing_actors.c` |
| `StgFx.f38` | `pos` (was `f38`) | field | `.team/m7-renameplan2-r1-report.md` row hFX (hdr2:52–63); sites: `include/ovl/stgrec.h`, `src/ovl/st0c/turning_and_leashed_actors.c`, `src/ovl/st0c/route_and_facing_actors.c` |

### m7-frenb4 r1 (row hTAIL)

| Address | Name | Kind | Source |
|---|---|---|---|
| `StgDamageTail.fA` | `flinch_damage` (was `fA`) | field | `.team/m7-renameplan2-r1-report.md` row hTAIL (researched here); sites: `include/ovl/stgrec.h`, `src/ovl/st0c/subgate_scene_and_near_actors.c` |
| `StgSubTail.f8` | `countdown` (was `f8`) | field | `.team/m7-renameplan2-r1-report.md` row hTAIL (hdr3:150–164; st17 uses checked); sites: `include/ovl/stgrec.h`, `src/ovl/st0c/subgate_scene_and_near_actors.c` |
| `StgSubTail.fA` | `home_heading` (was `fA`) | field | `.team/m7-renameplan2-r1-report.md` row hTAIL (hdr3:150–164; st17 uses checked); sites: `include/ovl/stgrec.h`, `src/ovl/st0c/subgate_scene_and_near_actors.c` |
| `StgTail348.f4` | `timer` (was `f4`) | field | `.team/m7-renameplan2-r1-report.md` row hTAIL (hdr3:136–149); sites: `include/ovl/stgrec.h`, `src/ovl/st0c/subgate_scene_and_near_actors.c` |

### m7-frenb4 r1 (row R5)

| Address | Name | Kind | Source |
|---|---|---|---|
| `StgFxRow.f1` | `tpage_mode` (was `f1`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R5 (F181); sites: `src/ovl/st0c/route_and_facing_actors.c` |
| `StgFxRow.f2` | `tpage_abr` (was `f2`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R5 (F182); sites: `src/ovl/st0c/route_and_facing_actors.c` |
| `StgFxRow.f3` | `tpage_base` (was `f3`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R5 (F183); sites: `src/ovl/st0c/route_and_facing_actors.c` |
| `StgFxRow.f4` | `clut_x` (was `f4`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R5 (F184); sites: `src/ovl/st0c/route_and_facing_actors.c` |
| `StgFxRow.f6` | `clut_y` (was `f6`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R5 (F185); sites: `src/ovl/st0c/route_and_facing_actors.c` |
| `StgSubHit.f4` | `puff_frame` (was `f4`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R5 (F186); sites: `include/ovl/st0c_decls.h`, `src/ovl/st0c/subgate_scene_and_near_actors.c` |
| `StgSubHit.f14` | `hit_word` (was `f14`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R5 (F188); sites: `include/ovl/st0c_decls.h`, `src/ovl/st0c/subgate_scene_and_near_actors.c` |
| `StgSubHit.f34` | `drops` (was `f34`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R5 (F189); sites: `include/ovl/st0c_decls.h`, `src/ovl/st0c/subgate_scene_and_near_actors.c` |

### m7-frenb4 r1 (row R2)

| Address | Name | Kind | Source |
|---|---|---|---|
| `StgSub348.fA` | `home_heading` (was `fA`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R2 (F128–129); sites: `include/ovl/st0c_decls.h`, `src/ovl/st0c/subgate_scene_and_near_actors.c` |
| `StgSub348.f20` | `near_range` (was `f20`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R2 (F128–129); sites: `include/ovl/st0c_decls.h`, `src/ovl/st0c/subgate_scene_and_near_actors.c` |
| `StgSubBox.f8` | `countdown` (was `f8`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R2 (st03+§1); sites: `src/ovl/st0c/subgate_scene_and_near_actors.c` |
| `StgSubBox.f14` | `box_extent_x` (was `f14`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R2 (st03+§1); sites: `src/ovl/st0c/subgate_scene_and_near_actors.c` |
| `StgSubBox.f16` | `box_extent_z` (was `f16`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R2 (st03+§1); sites: `src/ovl/st0c/subgate_scene_and_near_actors.c` |
| `StgSubBox.f1E` | `state_after_turn` (was `f1E`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R2 (st03+§1); sites: `src/ovl/st0c/subgate_scene_and_near_actors.c` |

### m7-frenb4 r1 (row hSR)

| Address | Name | Kind | Source |
|---|---|---|---|
| `SceneRec.f08` | `first_selector` (was `f08`) | field | `.team/m7-renameplan2-r1-report.md` row hSR (hdr4:282); sites: `include/scenerec.h`, `src/ovl/st0c/subgate_scene_and_near_actors.c` |
| `SceneRec.f0C` | `countdown` (was `f0C`) | field | `.team/m7-renameplan2-r1-report.md` row hSR (hdr4:282); sites: `include/scenerec.h`, `src/ovl/st0c/subgate_scene_and_near_actors.c` |
| `SceneRec.fA4` | `script_record` (was `fA4`) | field | `.team/m7-renameplan2-r1-report.md` row hSR (hdr2:97–115); sites: `include/scenerec.h`, `src/ovl/st0c/subgate_scene_and_near_actors.c` |
