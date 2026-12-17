#ifndef PC_HOOKS_H
#define PC_HOOKS_H

/* The PC_HOOK(name) calls of the shared game code (include/version.h): VERSION_PC only. Each hook is a function of the PC runtime
 * (src/pc/runtime/hooks.c) that does nothing until the program installs a handler. */

/* the entry of Cd_request_finish (src/main/game_80017618.c): the boot-rung RAM comparison's checkpoint */
void pc_hook_checkpoint(void);

/* the frame loop's wait for the VSync callback (Game_run_frame_loop, src/main/game.c): the loop spins on a counter only the callback changes, so
 * each pass of the spin spends one vertical blank of model time through the clock (src/pc/runtime/hooks.c), but only while the wait is
 * open: `waiting` is the loop's own condition (nonzero: the counter is still below the limit), and a wait that is already satisfied (or a
 * limit of 0) spends no time and runs no callback, as the PS1's empty loop exits at once */
void pc_hook_idle(int waiting);

/* the top of the frame loop (Game_run_frame_loop): counts the passes that completed, for `pc_game --frames N` */
void pc_hook_frame(void);

/* the entry of Pads_update (src/main/game.c): lets opt-in replay options (e.g. --pad-phase-trace) refresh the pad buffer right before the game reads it; does nothing by default */
void pc_hook_pads_update(void);

/* The CPU-time model (`pc_game --cd-timing cpu`, pc_game's default since 2026-11-11, src/pc/runtime/cpu_time.h; while it is off all five do nothing): one byte of Cd_state_read_chunks's
 * byte-copy loops (src/main/game_80017618.c, its three `*dst++ = *src++` loops), one whole sector its ring loop copies with func_800176DC, one
 * sector of a sound bank's body it sends to the SPU (m7-inphase4), one word of Memory_range_zero's clear (the same file), and the game
 * threads' base work of one pass, right after the frame loop's Thread_slots_run (src/main/game.c). Each charges its measured cost to the virtual clock. */
void pc_hook_cpu_copy_byte(void);
void pc_hook_cpu_sector_copy(void);
void pc_hook_cpu_vab_body(void);
void pc_hook_cpu_clear_word(void);
void pc_hook_cpu_threads(void);
/* The stage set-up's CPU time (m7-cdphase1; src/main/game_80037534.c): one IDX record and one HED record compared in Stage_idx_hed_init's
 * search, and one call, one skipped primitive and one lit primitive of Light_bake_item_faces (the face normal and NormalColorCol). */
void pc_hook_cpu_idx_record(void);
void pc_hook_cpu_idx_hed_step(void);
void pc_hook_cpu_light_item(void);
void pc_hook_cpu_light_skip(void);
void pc_hook_cpu_light_prim(void);
void pc_hook_cpu_mask_halfword(int set);

/* A MATRIX (include/psyq/libgte.h) whose translation part the game's code never sets but copies on (src/ovl/st00/text.c, St00_step_slot0_offset_attachment: the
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

/* The marker object of the stage-19 overlay (Stg_particle_emitter_spawn_warmed, func_8010E99C, src/ovl/st19/text.c, St19_apply_body_and_part_damage and its second caller): the original passes five of the function's six
 * arguments, and the sixth (`flag`: bit 0x20 of the object's byte +6 is set or cleared by it) is whatever the caller's stack held at sp+0x14, a value that cannot be recovered.
 * The PC side makes the typed six-argument call with flag 0: the project's native residue policy (src/pc/runtime/hooks.c), not a proven PS1 value. `pos` is a `u16 *` (three
 * halfwords); the result is the host pointer of the object (0 when the pool is full), which the caller stores with PS1_A. */
void *pc_hook_marker_make(void *pos, unsigned a, unsigned b, int n, unsigned w);

/* Stg_spawn_type_0B of the stage-18 overlay, called from main's Scene_make_takeoff_pool_slot (src/main/game_envelope.c): the overlay is loaded whenever that record's state word is 0xA. The PC build reaches it by address (PS1_FN). */
void pc_hook_st18_pool_slot_make(void);

/* The collision test queue (func_80051B68, src/ovl/st03/text_80111524.c, func_80111F98): the original passes three of the function's four arguments, and the fourth, `val` (the hit
 * record's value: Contact_run_queue hands it to Contact_test_object, which adds its low byte to the target's word +0x188 and ORs in the rest), is a3 as the spawn handler and rand left it, a stale
 * register with no constant value. The PC side makes the typed four-argument call with val 0: the project's native residue policy (src/pc/runtime/hooks.c), not a proven PS1 value. `rec` is a
 * `u8 *` (the object's record). */
void pc_hook_hit_queue(void *rec, int kind, int arg);

/* Registers a stage record in the stage bank (func_8002F9C4(rec, NULL)): the PS1 original of St02_init_flight_motion_object (st02) also passes a third argument that the callee ignores, so the PC build makes the two-argument call here. */
void pc_hook_stage_entry_register(void *rec);

/* func_80118708 of the stage-6 overlay (src/ovl/st06/text_80117290.c): St06_run_ray_hit_fx_sequence calls it with the player record as a second argument that the callee ignores (it reads the stage record
 * alone), through an unprototyped declaration so the PS1 build keeps the original call; the PC build makes the typed one-argument call here. `rec` is the stage record (`StgRec *`). */
int pc_hook_st06_ray_hit(void *rec);

/* Model_draw_entry_mode0 / mode1 / mode2 / mode3 (src/main/game_800203A8.c), at a chained face (flag bit 28), which links right after the last head primitive: `head` is the word the
 * loop keeps for that primitive. It starts as 1 and stays 1 until a head face is drawn; the PS1 code has no test for it and would link through address 1 (an address error
 * the game's data never causes). Nonzero: there is no head yet, and the PC build skips the face's link or its hand-off to Model_split_quad. */
int pc_hook_model_chain_no_head(unsigned head);

/* The R3000 `break` trap (PS1_BREAK in include/ps1ops.h; Cpu_break_1_6's `break 1, 6`, PS1_DIV's `break 7` / `break 6`): on the PS1 the exception stops the game in the
 * BIOS handler. The PC side stops the program through ps1_fatal with the code's two parts in the message, never silently. */
void pc_hook_break_trap(int hi, int lo) __attribute__((noreturn));

/* func_8010D9F8 of st13 and St14_stop_at_crossing_fx_tail of st14 (src/ovl/st13/text_80104F90.c, src/ovl/st14/text_8010CB98.c): the PS1 symbol is the tail of the function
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

/* R2 precise vertex table copy/derive hooks (src/pc/gte/gte.c; docs/design-2.0/renderer-macos.md, P4/R2): the game's
 * manual screen-word copies from scratchpad arrays into primitive packets and its billboard extrapolation propagate
 * the precise projection recorded by the GTE hook. They never write game memory or change any GTE result. */
void pc_hook_vertex_copy(void *dst, const void *src);
int pc_hook_vertex_derive2(void *dst, const void *a, double ca, const void *b, double cb, const void *depth_src);

/* P5 F1 tile winding/subdivision capture (src/pc/gpu/flicker.c): called at Tile_draw/Tile_draw_subdivided's
 * one-sided culled face with the scratchpad TileWork, the face's flags/UV list/cell and the GTE's current projected
 * corners. It only reads game memory and appends a PC-side capture when the fix-flicker option is active; never
 * modifies ordering tables or game state. */
void pc_hook_flicker_tile_culled(const void *work, unsigned face_flags, const void *uv, int flags, unsigned tile_cell, unsigned n);

/* P5 F1 shadow near test (Shadow_draw_queued_quad, depth < 0x30): reconstructs the queued quad's four corners and
 * projects them with the GTE's current camera matrix on the CPU (pc_gte_vertex_project), then appends a PC-side
 * capture; reads only (rec, scratchpad, GTE registers) and never writes game memory or ordering tables. */
void pc_hook_flicker_shadow_reject(const void *rec, int radius, int spread, int angle, int fade_level);

/* P5 F1 effect near tests (Effect_draw_queued_sprites / Effect_draw_queued_squares, depth < 0xC0): projects the
 * camera-space quad corners with the current projection registers and appends a PC-side capture. Read-only. */
void pc_hook_flicker_effect_sprite_reject(const void *rec, int mx, int my, int mz);
void pc_hook_flicker_effect_square_reject(const void *rec, int mx, int my, int mz);

/* P5 F1 model-face near reject (Model_draw_entry_mode0..3, far < 0xC1): looks up the R2 raw projections already
 * keyed by the four screen words the game stored in the primitive buffer and appends a PC-side capture. Read-only. */
void pc_hook_flicker_model_quad(const void *prim, unsigned flags, unsigned col0, unsigned col1, unsigned code,
                                unsigned clut, unsigned tpage, unsigned fog);

/* P5 F1 model billboard near reject (Model_draw_billboard, depth < 0xC0 or 0xC0 >> scale): reconstructs the
 * camera-space rotated/axis-aligned quad and appends a PC-side capture. Read-only. */
void pc_hook_flicker_billboard_reject(const void *rec, unsigned flags, int mx, int my, int mz, int size,
                                      unsigned near_limit);

/* P6 moving-object motion keys (src/pc/gpu/temporal.c): the model draw hooks tag the current object record and
 * each projected vertex's screen-word address with (object record, model vertex source address). Read-only to
 * game memory; attaches metadata to the R2 vertex table outside ps1ram. */
void pc_hook_temporal_object(const void *object_record);
void pc_hook_temporal_vertex_key(void *addr, const void *vertex_source);

#endif /* PC_HOOKS_H */
