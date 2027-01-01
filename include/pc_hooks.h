#ifndef PC_HOOKS_H
#define PC_HOOKS_H
void pc_hook_interp_camera(void);
extern int pc_between_recording;
void pc_between_event(unsigned event);
void pc_between_sample(int x, int y, int z);
void pc_between_target(int active, int x, int y, int z, int dx, int dy, int dz);
/* N10 (src/pc/features/interp/backdrop.c): backdrop layer n's record after its scroll step and before the wrap, and its finished chain
 * (from its DR_MODE to behind its last sprite). Read only. */
void pc_backdrop_move(unsigned n, const void *record);
void pc_backdrop_chain(unsigned n, const void *record, const void *chain, const void *end);
#define pc_hook_backdrop_move(...) ((void)(pc_between_recording && (pc_backdrop_move(__VA_ARGS__), 1)))
#define pc_hook_backdrop_chain(...) ((void)(pc_between_recording && (pc_backdrop_chain(__VA_ARGS__), 1)))
#define pc_hook_interp_event(n) ((void)(pc_between_recording && (pc_between_event(n), 1)))
#define pc_hook_interp_sample(...) ((void)(pc_between_recording && (pc_between_sample(__VA_ARGS__), 1)))
#define pc_hook_interp_target(...) ((void)(pc_between_recording && (pc_between_target(__VA_ARGS__), 1)))
void pc_hook_interp_tile(const void *model, const void *face, const void *pos, unsigned flags, unsigned shift, unsigned first, unsigned line);
void pc_hook_interp_split(void);    /* before the two projections of a cut-up face's inner points */
void pc_hook_interp_veil(int asked, int near_only); /* after the four projections of a map model face: may it be see-through in front of the player, and only when near */

/* N8. Do not evaluate the model or scratchpad arguments when disabled. */
extern int pc_interp_keys_enabled;
/* Who owns each record of the game's pools, kept from the start on so that 60 FPS can be switched on at any time. */
extern int pc_interp_owners_enabled;
#define PC_OWNERS_CALL(fn, ...) ((void)(pc_interp_owners_enabled && (fn(__VA_ARGS__), 1)))
void pc_keys_frame(int loading);
void pc_keys_cut(void);
void pc_keys_reset(int players, const void *player);
void pc_keys_slot(const void *record, unsigned offset, int live);
void pc_keys_draw(unsigned site, const void *record, unsigned part, unsigned mesh, unsigned geometry, const void *matrix);
void pc_keys_end(void);
void pc_keys_step(const void *actor);
void pc_keys_prim(unsigned index, const void *prim);
void pc_keys_overlay(const char *file, unsigned line, const void *owner, unsigned index, const void *prim, int part);
void pc_keys_shadow(unsigned index, const void *rec, const void *actor);
void pc_keys_part(const char *file, unsigned line, int part);
void pc_keys_element(unsigned site, unsigned index, const void *rec);
void pc_keys_model(unsigned site, const void *rec, unsigned part, unsigned mesh, unsigned model, const void *data, const void *origin);
#define PC_KEYS_CALL(fn, ...) ((void)(pc_interp_keys_enabled && (fn(__VA_ARGS__), 1)))
#define pc_hook_key_frame(...) PC_KEYS_CALL(pc_keys_frame, __VA_ARGS__)
#define pc_hook_key_cut() PC_KEYS_CALL(pc_keys_cut)
#define pc_hook_key_reset(...) PC_OWNERS_CALL(pc_keys_reset, __VA_ARGS__)
#define pc_hook_key_take(p, off) PC_OWNERS_CALL(pc_keys_slot, p, off, 1)
#define pc_hook_key_free(p) PC_OWNERS_CALL(pc_keys_slot, p, 0, 0)
#define pc_hook_key_draw(...) PC_KEYS_CALL(pc_keys_draw, __VA_ARGS__)
#define pc_hook_key_end() PC_KEYS_CALL(pc_keys_end)
/* N9 (src/pc/features/interp/keys.c): the actor a pool walk is stepping (0 after its call), a queued effect packet, a queued shadow
 * (actor 0: the stepping actor), a queue element at its drawer (site 8 sprite or line, 10 square, 11 shadow) and a pool drawer's
 * model (site 6 billboard, 7 stage model). */
#define pc_hook_key_step(p) PC_KEYS_CALL(pc_keys_step, p)
#define pc_hook_key_prim(...) PC_KEYS_CALL(pc_keys_prim, __VA_ARGS__)
/* Inline writers have both the actual trigger record and the packet. */
#define pc_hook_overlay_sprite(...) PC_KEYS_CALL(pc_keys_overlay, __FILE_NAME__, __LINE__, __VA_ARGS__)
#define pc_hook_key_shadow(...) PC_KEYS_CALL(pc_keys_shadow, __VA_ARGS__)
/* PC_HOOK(key_part, n); directly before a call that queues a sprite, a line or a shadow at a position: the element it queues is
 * part n of this place in the code (n: the game's own number of the part, a loop's index; 0 where the place queues one). The
 * place is the line itself (file name and line number), whatever the compiler does with the call. Without the line the
 * element gets no key (tools/pc/elemcensus.py lists every place, checks the lines and that no two share a name and number). */
#define pc_hook_key_part(n) PC_KEYS_CALL(pc_keys_part, __FILE_NAME__, __LINE__, (int)(n))
#define pc_hook_key_element(...) PC_KEYS_CALL(pc_keys_element, __VA_ARGS__)
#define pc_hook_key_model(...) PC_KEYS_CALL(pc_keys_model, __VA_ARGS__)

void pc_hook_save_menu(unsigned text, const unsigned *scripts);
void pc_hook_save_choice(int *flags);
void pc_hook_save_pad(void *slot);
void pc_hook_save_spawn(const void *request);
void pc_hook_save_modal(void);
void pc_hook_save_pack(unsigned char *image);
/* After the card screens copied a slot's place name to its 13-glyph buffer. used: the record comes from a save file. */
void pc_hook_save_label(int used, const unsigned char *record, unsigned char *label);

extern int pc_precise_enabled;
void pc_precise_copy(const void *dst, const void *src);
void pc_precise_splice(const void *packet);
void pc_precise_reflect(const void *packet, const void *centre);
#define pc_hook_precise_copy(dst, src) ((void)(pc_precise_enabled && (pc_precise_copy(dst, src), 1)))
#define pc_hook_precise_splice(p) ((void)(pc_precise_enabled && (pc_precise_splice(p), 1)))
#define pc_hook_precise_reflect(p, c) ((void)(pc_precise_enabled && (pc_precise_reflect(p, c), 1)))

void pc_mash_text_enable(int on);
void pc_hook_mash_input(unsigned held, unsigned edge);
typedef struct { unsigned remaining; int printing; } PcMashPass;
PcMashPass pc_mash_begin(void *window);
int pc_mash_step(PcMashPass *pass, void *window);

/* Locals and loop exits belong to the current window only. */
#define pc_hook_mash_begin(r) PcMashPass mash = pc_mash_begin(r)
#define pc_hook_mash_step(r) if (pc_mash_step(&mash, r)) break
#define pc_hook_mash_glyph(r) if (mash.printing) (r)->cnt = 0
#define pc_hook_mash_hold() if (mash.printing || !mash.remaining) break

/* The PC_HOOK(name) calls of the shared game code (include/version.h): VERSION_PC only. Each hook is a function of the PC runtime
 * (src/pc/runtime/hooks.c) that does nothing until the program installs a handler. */

/* the entry of Cd_request_finish (src/main/cd_loader.c): the boot-rung RAM comparison's checkpoint */
void pc_hook_checkpoint(void);
void pc_hook_key_name(void *slot, void *sprite);

/* the frame loop's wait for the VSync callback (Game_run_frame_loop, src/main/game.c): the loop spins on a counter only the callback changes, so
 * each pass of the spin spends one vertical blank of model time through the clock (src/pc/runtime/hooks.c), but only while the wait is
 * open: `waiting` is the loop's own condition (nonzero: the counter is still below the limit), and a wait that is already satisfied (or a
 * limit of 0) spends no time and runs no callback, as the PS1's empty loop exits at once */
void pc_hook_idle(int waiting);

/* the top of the frame loop (Game_run_frame_loop): counts the passes that completed, for `pc_game --frames N` */
void pc_hook_frame(void);

/* Play time is owned entirely by the PC layer. */
void pc_hook_timer_start(int restore);
void pc_hook_timer_loading(int busy);
void pc_hook_timer_file(int busy);
void pc_hook_timer_quit(void);
void pc_hook_clear_time_screen(void);

/* the entry of Pads_update (src/main/game.c): lets opt-in replay options (e.g. --pad-phase-trace) refresh the pad buffer right before the game reads it; does nothing by default */
void pc_hook_pads_update(void);

/* 2.0 mouse and right-stick aim (docs/design-2.0/controls.md, option B; src/pc/features/aim/aim.h). All five do nothing, and the two that
 * answer return 0, until pc_game installs the feature's handlers and the option is on. `rec` is the player's record.
 *   player_input: Player_step_input (src/main/actor_actions.c), right after the pad's input row is copied into player 0's record; not on
 *     the scripted or the cleared branch. The pass's look turns him and moves the 2.0 aim pitch; the game's turn buttons are cleared.
 *   aim_pitch: Actor_action_aim_target, right before each of its two Camera_set_aim_pitch calls. lock_on 0 (the manual path): the record's
 *     pitch +0x108 becomes the 2.0 pitch and its speed +0x10C 0; lock_on 1: the 2.0 pitch becomes the record's.
 *   shot_pitch: the entry of Camera_get_shot_pitch (src/main/camera.c). Nonzero: *pitch is the pitch the shot takes.
 *   manual_aim: Actor_manual_aim_requested, after its test of the saved option Game_work +0x56. Nonzero: *manual is the answer.
 *   player_placed: the entry of Player_place_at_spawn (src/main/game_states.c): the 2.0 pitch starts at 0. */
void pc_hook_player_input(void *rec);
void pc_hook_aim_pitch(void *rec, int lock_on);
int pc_hook_shot_pitch(int *pitch);
int pc_hook_manual_aim(void *rec, int *manual);
void pc_hook_player_placed(void *rec);
/* The crosshair's look at what a shot can hit (src/pc/features/aim/targets.h), in Game_step_frame (src/main/game_states.c):
 * solids_queued right before Contact_run_queue, spheres_queued right before Nearobj_collide_pairs. Each list is complete there and empty
 * after the call. They read it only, and do nothing until pc_game installs the handlers. */
void pc_hook_solids_queued(void);
void pc_hook_spheres_queued(void);

/* The CPU-time model (`pc_game --cd-timing cpu`, pc_game's default since 2026-11-11, src/pc/runtime/cpu_time.h; while it is off all five do nothing): one byte of Cd_state_read_chunks's
 * byte-copy loops (src/main/cd_loader.c, its three `*dst++ = *src++` loops), one whole sector its ring loop copies with Memory_copy_blocks32, one
 * sector of a sound bank's body it sends to the SPU (m7-inphase4), one word of Memory_range_zero's clear (the same file), and the game
 * threads' base work of one pass, right after the frame loop's Thread_slots_run (src/main/game.c). Each charges its measured cost to the virtual clock. */
void pc_hook_cpu_copy_byte(void);
void pc_hook_cpu_sector_copy(void);
void pc_hook_cpu_vab_body(void);
void pc_hook_cpu_clear_word(void);
void pc_hook_cpu_threads(void);
/* The stage set-up's CPU time (m7-cdphase1; src/main/camera.c): one IDX record and one HED record compared in Stage_idx_hed_init's
 * search, and one call, one skipped primitive and one lit primitive of Light_bake_item_faces (the face normal and NormalColorCol). */
void pc_hook_cpu_idx_record(void);
void pc_hook_cpu_idx_hed_step(void);
void pc_hook_cpu_light_item(void);
void pc_hook_cpu_light_skip(void);
void pc_hook_cpu_light_prim(void);
void pc_hook_cpu_mask_halfword(int set);

/* A MATRIX (include/psyq/libgte.h) whose translation part the game's code never sets but copies on (src/ovl/st00/stage_entry_and_intro_cues.c, St00_step_slot0_offset_attachment: the
 * output of MulMatrix0, which leaves the translation of its result alone). On the PS1 the copy carries whatever the stack held; here the
 * three translation words are set to 0 so the copy is defined. The rotation part is not touched. `m` is a `MATRIX *`. */
void pc_hook_matrix_trans_zero(void *m);

/* Actor_joint_pose_build copies the entire local MATRIX after RotMatrix writes only its rotation. */
void pc_hook_pose_matrix_init(void *m);

/* The sound request with the command alone (Game_over_state, step 2, command 0x41): the original calls Sound_queue_command with a0 only, so the queued words +4 and +8 are whatever a1 and
 * a2 held after Cd_wait_idle (a frame's worth of code ran since their last write: no value to reproduce) and a prototyped C call cannot be written. The PC side makes the typed
 * call (cmd, 0, 0): see src/pc/runtime/hooks.c for why 0 and 0. */
void pc_hook_sound_request(int cmd);

/* Main calls the SUPPORT overlay's entries by name on the PS1 (Support_screen_state, main state 5: the overlay's start-up Support_init and its per-frame Support_step_screen, which
 * returns the destination the screen chose). The window is loaded when the state runs; the PC build reaches an overlay function only through its address and the R4
 * lookup (PS1_FN), so each call is a hook that does that (src/pc/runtime/hooks.c). */
void pc_hook_support_init(void);
int pc_hook_support_frame(void);

/* The marker object of the stage-19 overlay (Stg_particle_emitter_spawn_warmed, func_8010E99C, src/ovl/st19/near_actors_and_gun_foes.c, St19_apply_body_and_part_damage and its second caller): the original passes five of the function's six
 * arguments, and the sixth (`flag`: bit 0x20 of the object's byte +6 is set or cleared by it) is whatever the caller's stack held at sp+0x14, a value that cannot be recovered.
 * The PC side makes the typed six-argument call with flag 0: the project's native residue policy (src/pc/runtime/hooks.c), not a proven PS1 value. `pos` is a `u16 *` (three
 * halfwords); the result is the host pointer of the object (0 when the pool is full), which the caller stores with PS1_A. */
void *pc_hook_marker_make(void *pos, unsigned a, unsigned b, int n, unsigned w);

/* Stg_spawn_type_0B of the stage-18 overlay, called from main's Scene_make_takeoff_pool_slot (src/main/game_envelope.c): the overlay is loaded whenever that record's state word is 0xA. The PC build reaches it by address (PS1_FN). */
void pc_hook_st18_pool_slot_make(void);

/* The collision test queue (Hit_queue_test, src/ovl/st03/hoverers_tile_cubes.c, func_80111F98): the original passes three of the function's four arguments, and the fourth, `val` (the hit
 * record's value: Contact_run_queue hands it to Contact_test_object, which adds its low byte to the target's word +0x188 and ORs in the rest), is a3 as the spawn handler and rand left it, a stale
 * register with no constant value. The PC side makes the typed four-argument call with val 0: the project's native residue policy (src/pc/runtime/hooks.c), not a proven PS1 value. `rec` is a
 * `u8 *` (the object's record). */
void pc_hook_hit_queue(void *rec, int kind, int arg);

/* Registers a stage record in the stage bank (Table_lookup_entry_stage(rec, NULL)): the PS1 original of St02_init_flight_motion_object (st02) also passes a third argument that the callee ignores, so the PC build makes the two-argument call here. */
void pc_hook_stage_entry_register(void *rec);

/* func_80118708 of the stage-6 overlay (src/ovl/st06/flyers_and_routes.c): St06_run_ray_hit_fx_sequence calls it with the player record as a second argument that the callee ignores (it reads the stage record
 * alone), through an unprototyped declaration so the PS1 build keeps the original call; the PC build makes the typed one-argument call here. `rec` is the stage record (`StgRec *`). */
int pc_hook_st06_ray_hit(void *rec);

/* Model_draw_entry_mode0 / mode1 / mode2 / mode3 (src/main/world_draw.c), at a chained face (flag bit 28), which links right after the last head primitive: `head` is the word the
 * loop keeps for that primitive. It starts as 1 and stays 1 until a head face is drawn; the PS1 code has no test for it and would link through address 1 (an address error
 * the game's data never causes). Nonzero: there is no head yet, and the PC build skips the face's link or its hand-off to Model_split_quad. */
int pc_hook_model_chain_no_head(unsigned head);

/* The R3000 `break` trap (PS1_BREAK in include/ps1ops.h; Cpu_break_1_6's `break 1, 6`, PS1_DIV's `break 7` / `break 6`): on the PS1 the exception stops the game in the
 * BIOS handler. The PC side stops the program through ps1_fatal with the code's two parts in the message, never silently. */
void pc_hook_break_trap(int hi, int lo) __attribute__((noreturn));

/* func_8010D9F8 of st13 and St14_stop_at_crossing_fx_tail of st14 (src/ovl/st13/objects_and_actors.c, src/ovl/st14/boss_and_lake_group.c): the PS1 symbol is the tail of the function
 * before it (st13 Stg_chase_player_timed, st14 St14_spawn_crossing_fx), code that runs on that function's s0/s1 and frame, and the 16 calls in each of func_80106A9C (st13) and
 * func_80102F6C (st14) are stale copies of st0e's calls to its spark ring. The PC build has no such tail, so entering the symbol stops with the missing-function report (`sym` is "<unit>:func_8010D9F8";
 * src/pc/runtime/missing.c, pc_missing_stop). */
void pc_hook_stale_tail(const char *sym) __attribute__((noreturn));
/* The same stop for a PS1_ENTRY_ALIAS(..., STOP) line (include/entryalias.h, [M42]): `file` is the C file's __FILE__ and `name` the entry's symbol. The unit is the
 * file's folder (src/ovl/st13/x.c: "st13"), so the report's symbol is "<unit>:<name>", the form pc_hook_stale_tail takes. */
void pc_hook_stale_tail_entry(const char *file, const char *name) __attribute__((noreturn));

/* The entry of Math_steer_direction (src/main/actor_anim.c): where its seven scratch objects live on PC. They are file statics of that file (main's .sbss
 * on the PS1: SBSS-Q1 (a)); the PC uses them in ps1ram at the same addresses instead, so that vectors lying across two of them alias them as on the PS1.
 * Returns the host address of the window's first byte (the matrix, PS1 0x8009857C); the function places the objects at their PS1 offsets from it. */
void *pc_hook_steer_scratch(void);

/* Buster (normal row 1) only. Leave the kick and special weapon steps alone. */
typedef struct {
    unsigned short held, pressed;
    unsigned char action, flags, allowed, request, queued, animation, frame;
} PcBuster;
PcBuster pc_run_begin(unsigned char *actor);
void pc_run_end(unsigned char *actor, PcBuster shot);
#define pc_hook_run_begin(a) PcBuster shot = pc_run_begin(a)
#define pc_hook_run_end(a) pc_run_end(a, shot)
/* Running while locked on (src/pc/features/lock_run.h), around both action handlers in Actor_action_step: lock_run_begin before run_begin, which
 * must see the pad without the aim button, lock_run_end after run_end, which puts its own copy of the pad back, and after the walls
 * have moved him: the lock turns him from the place where he is. lock_run_camera: Camera_scene_step,
 * before it reads the view. All three return at once with the option off and no view of theirs up. */
void pc_hook_lock_run_begin(unsigned char *rec);
void pc_hook_lock_run_end(unsigned char *rec);
void pc_hook_lock_run_camera(void);
int pc_run_can_interact(unsigned char *actor);
#define pc_hook_run_interact(a) do { if (pc_run_can_interact(a)) return 1; } while (0)

/* What the drawing code of main (src/main/world_draw.c, shadow.c, model_tables.c) is about to draw and what it leaves out, for the flicker capture
 * (src/pc/features/flickcap/). They only report: no game state is read back or changed, and without an observer they return at once.
 * draw_tile: the map cell `cell` (x in bits 8..15, y in bits 0..7) at centre depth `depth`, before its detail level is taken from that depth.
 * draw_source: the object whose packets follow (`obj` its record), at `depth`.
 * draw_reject: something of the source last named is not drawn, for the reason PC_DRAW_* below; `depth` the depth tested (or, for PC_DRAW_LIST_CULL,
 * the faces left), `uv01` / `uv23` the face's four texture halfwords as the packet would carry them (0: not known). */
enum { PC_DRAW_NONE, PC_DRAW_TILE, PC_DRAW_MODEL, PC_DRAW_OBJECT, PC_DRAW_SPRITE, PC_DRAW_SHADOW, PC_DRAW_PLAYER };
enum {
    PC_DRAW_OBJECT_NEAR = 1,    /* the object (or sprite) is nearer than its threshold, or beyond the far limit (`depth` tells) */
    PC_DRAW_FACE_NEAR,          /* a model face whose deepest corner is under 0xC1 */
    PC_DRAW_FACE_CULL,          /* a face turned away by the winding test */
    PC_DRAW_LIST_CULL,          /* the same in a subdivided tile, which ends the tile's whole face list */
    PC_DRAW_FACE_SCREEN,        /* a model face with no corner and no diagonal midpoint on the screen */
    PC_DRAW_REASONS
};
void pc_hook_draw_tile(unsigned cell, int depth);
void pc_hook_draw_source(int kind, const void *obj, int depth);
void pc_hook_draw_reject(int reason, int depth, unsigned uv01, unsigned uv23);

/* 2.0 "Drops last longer" (src/pc/features/long_drops.c; the option row game.long_drops). `rec` is the drop's record (a u8 *). With the
 * option off, and no drop left from the time it was on, the first four change nothing and the fifth answers 0.
 *   drop_rest: Stage_pickup_move (src/main/stage_fx.c), where a drop comes to rest and its countdown +0xB is set to 0x96.
 *   drop_drawn: Stage_pickup_wait, right after the wait's end and its rand(): the number drawn is kept and the wait runs a second time.
 *   drop_wait: the entry of Stage_pickup_wait, before the countdown's step: the second wait ends without a rand().
 *   drop_blink: the entry of Stage_pickup_blink, before the countdown's step: the blink starts at twice its number.
 *   drop_give_way: Pool_take_small_effect (src/main/pool_bearing.c), where all 64 records are in use: a drop whose original time is
 *     over is freed and its slot returned in place of the 0. */
void pc_hook_drop_rest(unsigned char *rec);
void pc_hook_drop_drawn(unsigned char *rec);
void pc_hook_drop_wait(unsigned char *rec);
void pc_hook_drop_blink(unsigned char *rec);
unsigned char *pc_long_drops_give_way(void);
#define pc_hook_drop_give_way() do { unsigned char *given = pc_long_drops_give_way(); if (given != 0) return given; } while (0)

/* Game_run_frame_loop, right after it gave this pass's ordering table to the GPU (`walked`) or left it out: the in-between pictures
 * of 60 FPS are drawn here (src/pc/features/interp/frame_rate.h). */
void pc_hook_walked(int walked);

#endif /* PC_HOOKS_H */
