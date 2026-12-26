#include "common.h"
#include "actorhelpers.h"
#include "cdqueue.h"
#include "gamedb.h"
#include "gamehelpers.h"
#include "support.h"
#include "taskrec.h"
#include "memmap.h"
#include "objhdr.h"
#include "plwork.h"
#include "ps1ops.h"
#include "ps1ptr.h"
#include "psyq/libgpu.h"
#include "scene.h"
#include "sndseq.h"
#include "stgreq.h"
#include "stgreq_ids.h"
#include "islandmap.h"
#include "stage_id.h"

/* Handler types (ObjCall: objhdr.h). Every dispatch table below holds PS1 code addresses: it is a u32[] (the PS1 layout, 4-byte entries) and
 * the selected entry is called through PS1_FN. Native dispatch (a function-address table behind pc_ps1_fn) is risk R4. */

/* Partial overlays of the actor record (PS1-layout: offsets in the comments, total size unknown) and of the spawn
 * record it is initialised from. */
typedef struct { s16 x, y, z, w; } Pos16;
typedef struct { s32 x, y, z, w; } Pos32;

/* The state record at Game_work (0x210 bytes; PS1-layout) as far as Game_init_state and Game_entry_state use it. */
typedef struct GameRec {
    s8 state;       /* 0x00, indexes the handler table */
    s8 sub;         /* 0x01 */
    u8 cleared2;    /* 0x02, cleared by Game_run_main_task's initial word store */
    u8 cleared3;    /* 0x03, cleared by the same store */
    u32 w4;         /* 0x04 */
    u32 w8;         /* 0x08 */
    u8 padC[0x44];
    u8 b50;         /* 0x50 */
    u8 b51;         /* 0x51 */
    u8 b52;         /* 0x52 */
    u8 b53;         /* 0x53 */
    u8 pad54[7];
    s8 b5B;         /* 0x5B */
    u8 pad5C[0xC];
    s16 s68;        /* 0x68 */
    s16 s6A;        /* 0x6A */
    s16 s6C;        /* 0x6C */
    u8 pad6E[0x13];
    u8 b81;         /* 0x81 */
    u8 b82;         /* 0x82, bit 0 = second mode */
    u8 b83;         /* 0x83 */
    u8 pad84[0x174 - 0x84];
    u32 tbl[16];    /* 0x174 */
    u8 pad1B4[0x210 - 0x1B4];
} GameRec;
PS1_LAYOUT(GameRec, 0x210);
typedef void StateCall(GameRec *);

void Player_place_at_spawn(PL_WORK *, Stg_req *, s32);
void Sound_wait_for_fade_and_key_off(void);
void Camera_scene_reset(void);
extern GameRec Game_work;
extern u16 Game_soft_reset_hold_frames, Pad_state_port1_now, Card_screen_work;
extern s16 Fade_overlay_enable[];
void Player_clear_request(void);
void Card_clear_screen_work(void);
void Title_run_task(void);
void Thread_request_reopen(void (*)(void));
void Cd_enqueue_2(s32, s32, s32);
extern u32 Game_main_state_handlers[];
void Pool_flush_pending_frees(void);
void Game_update_play_time(void);
void Game_check_soft_reset(void);
extern s16 Fade_timer[];
extern u8 D_80098788;
extern u32 Actor_pool_20_cursor, Actor_pool_40_cursor, Actor_pool_slot_cursor, Actor_pool_C0_cursor, Actor_pool_E0_cursor, Effect_pool_cursor;
extern u8 D_8009F108[], Pool_class40_records[], Pool_child_effect_records[], Pool_classC0_records[], Pool_classE0_records[], Pool_class60_records[], Pool_class80_records[];
extern u32 Actor_kind_handlers[], Effect_kind_handlers[];
extern u32 Game_play_frames[];
extern s16 D_800C3560, D_800C3562, D_800C3564, D_800C356A;
extern s8 D_800C356C[];
extern s8 D_800C356D[];
extern u8 D_800C3570;
void Thread_yield_with_value(s16 value);
s32 Card_screen_step(s32);
void Game_step_frame(void);
void Sound_key_off_voices_15_to_23(void);
void Game_advance_step_after_fade(u8 *task);
extern u16 Pad_state_port1_edge;

/* The title's new game, continue and stage-toggle paths schedule this task.
 * Clears the initial state and step, then dispatches the active game state,
 * updates play time, checks soft reset and yields each iteration. */
void Game_run_main_task(void) {
    GameRec *state = &Game_work;

    *(u8 *)MEMMAP_PTR(SCRATCHPAD(1)) = 2;
    PS1_SET_BYTE_QUAD(state->state, state->sub, state->cleared2, state->cleared3, 0, 0, 0, 0);
    while (1) {
        PC_HOOK(save_modal);
        PS1_FN(StateCall, Game_main_state_handlers[state->state])(state);
        Pool_flush_pending_frees();
        Game_update_play_time();
        Game_check_soft_reset();
        Thread_yield_with_value(1);
    }
}

void Pool_reset_actor_pools(s32);
void Game_reset_start_work(void);
void Game_restore_saved_work(void);
void Player_stage_reset(s32);
void Sce_flag_init(s32);
void Stage_choice_init(s32);
void Map_visit_init(s32);
void Score_records_init(s32);
void Music_request_area_sequence(void);
void Stage_select_kind_tables(void);

/* Main-loop state 0. Resets the actor pools, initializes fresh game
 * work or restores saved work, and prepares the player and stage systems.
 * Clears the per-stage table and advances to Game_entry_state. */
void Game_init_state(GameRec *game) {
    s32 restore_mode;
    s32 entry_index;

    restore_mode = game->b82 & 1;
    PC_HOOK(timer_start, Game_work.b82);
    game->w4 = 0;
    game->w8 = 0;
    game->s68 = -1;
    game->s6A = -1;
    game->s6C = -1;
    game->b81 = 0;
    game->b83 = 0;
    D_800C356C[0] = 0;
    Pool_reset_actor_pools(1);
    if (restore_mode == 0) {
        Game_reset_start_work();
    } else {
        Game_restore_saved_work();
    }
    Player_stage_reset(restore_mode);
    Sce_flag_init(restore_mode);
    Stage_choice_init(restore_mode);
    Map_visit_init(restore_mode);
    Score_records_init(restore_mode);
    Player_clear_request();
    Music_request_area_sequence();
    game->state = 1;
    game->sub = 0;
    for (entry_index = 0xF; entry_index >= 0; entry_index--) {
        game->tbl[entry_index] = 0;
    }
    Stage_select_kind_tables();
    Sce_flag_set(0x1FE);
    Sce_flag_set(0x38A);
    Sce_flag_set(0x3C7);
}

/* Applies the initial story flags or waits for text, according to the substate.
 * Places the player from the spawn record when its flag allows, then steps
 * the stage and advances the main loop to state 2. */
void Game_entry_state(GameRec *game) {
    Stg_req *spawn = Stage_request;

    switch (game->sub) {
    case 0:
        Sce_flag_set(0x527);
        if (!(game->b82 & 1) && game->b5B == 0) {
            Sce_flag_set(0x510);
            Sce_flag_set(0x522);
            Sce_flag_set(0x446);
            Sce_flag_set(0x448);
        }
        break;
    case 1:
        Sound_wait_for_fade_and_key_off();
        break;
    }
    if (spawn->b15 == 0) {
        game->b50 = spawn->b16;
        game->b51 = spawn->b17;
        game->b52 = game->b53;
        Player_place_at_spawn((PL_WORK *)Player_work, spawn, 1);
    }
    Stage_main_step();
    game->state = 2;
    game->sub = 1;
    game->b82 &= 0xFE;
}

/* Main state 2 completes the transition to normal stage play.
 * Step 0 places the player at the spawn when requested and waits in Sound_wait_for_fade_and_key_off.
 * Both steps reset the camera block with Camera_scene_reset and run the stage step
 * Stage_enter_selected_area before selecting the normal per-frame state 3. */
void Game_spawn_state(GameRec *rec) {
    Stg_req *spawn = &PS1_RAM_REF(Stg_req, Stage_request[0]);

    switch (rec->sub) {
    case 0:
        if (D_800C356D[0] == 0) {
            rec->b51 = Stage_request_entry;
            rec->b52 = rec->b53;
            Player_place_at_spawn((PL_WORK *)Player_work, spawn, 1);
        }
        Sound_wait_for_fade_and_key_off();
        /* fallthrough */
    case 1:
        Camera_scene_reset();
        Stage_enter_selected_area();
        spawn->mode = 0;
        rec->state = 3;
        rec->sub = 0;
        break;
    }
}

typedef struct { s32 w[4]; } Blk16;
extern Blk16 Camera_position_block, Camera_position_snapshot; /* the camera block and its snapshot */
extern s32 Camera_position_block_y, Camera_position_block_z; /* words 1 and 2 of Camera_position_block, written by their own names here */
extern s32 Map_overlay_flags;
extern s32 D_80098A58[];
extern u8 D_800C0C24, D_800C4C48;
void Scene_step_transition(void);
void Player_step_request(void);
void Music_request_area_sequence_change(void);
void Music_start_area_sequence(void);
void Camera_translate(s16 *v);
void Pool_free_or_shift(s32 pools, s16 *offset);
void Stage_idx_save_choices(void);
void Screen_fx_stop(s32 slot);
void Pool_apply_flags(s32 a, s32 b);
void Game_advance_stage_change_after_fade(u8 *task);

/* Main state 3 (Game_main_state_handlers[3]), the play state, on the state record (the Game_work record: state byte +0, step byte +1, the map and spawn bytes at
 * +0x50..+0x53, the request byte +0x81, the pause lock +0x83): runs the shared per-frame calls, then by step: 0 waits for the fade, starts the spawn's first sound and
 * snapshots the camera block Camera_position_block into Camera_position_snapshot; 1 and 4 wait for the fade; 2 is play itself: while a spawn is pending (Stage_request
 * byte +0x14) it moves the camera by the spawn's offset from the player (-1) or steps on, otherwise it reads the pad (Pad_state_port1_edge) for the menu
 * (state 4, or 7 / 8 with the pause lock clear), then maps the request byte +0x81 to state 5 or 6; 3 starts the spawn's second sound; 5 steps the
 * pending counter; 6 waits for it to reach 3 and returns to state 1 or 2; 7 goes to state 9. The state change writes the whole word at +0. */
void Game_play_state(GameRec *rec) {
    Stg_req *spawn = Stage_request;
    PL_WORK *pl = (PL_WORK *)Player_work;
    s16 vec[3];

    Scene_step_transition();
    Player_step_request();
    switch (rec->sub) {
    case 0:
        if (Fade_timer[0] != 0) {
            break;
        }
        if (spawn->b18 == 0xFF) {
            rec->sub += 2;
        } else {
            Fade_start_task(spawn->b18);
            rec->sub += 1;
        }
        Game_step_frame();
        Camera_position_snapshot = Camera_position_block;
        Music_start_area_sequence();
        break;
    case 1:
        Game_step_frame();
        Game_advance_step_after_fade((u8 *)rec);
        break;
    case 2:
        if (spawn->mode != 0) {
            if (spawn->mode == -1) {
                PC_HOOK(interp_event, 18);
                if (D_800C4C48 == 0) {
                    vec[1] = 0;
                    vec[0] = spawn->dst[0] - pl->pos.x;
                    vec[2] = spawn->dst[2] - pl->pos.z;
                    Camera_position_block.w[0] += vec[0];
                    Camera_position_block_y += vec[1];
                    Camera_position_block_z += vec[2];
                    Camera_translate(vec);
                    Pool_apply_flags(0x200, 0x80);
                    Pool_free_or_shift(0x1FE, vec);
                } else {
                    Pool_free_or_shift(0x1FE, NULL);
                }
                rec->b51 = spawn->b17;
                rec->b52 = rec->b53;
                Player_place_at_spawn(pl, spawn, 0);
                Stage_enter_selected_area();
                spawn->mode = 0;
            } else {
                rec->sub += 1;
                pl->fBD |= 0x40; /* PS1-layout: the byte at +0xBD */
            }
        } else if (D_800C4C48 == 0 && Fade_timer[0] == 0 && (D_80098A58[0] & 0x0F000000) == 0 && pl->life >= 0 &&
                   (s8)pl->fBD == 0 && pl->kind == 1) {
            if ((Pad_state_port1_edge & 8) || D_800C0C24 == 0xFF) {
                *(u32 *)rec = 4; /* PS1-layout: state 4, step 0 */
                break;
            }
            if ((Pad_state_port1_edge & 1) && rec->b83 == 0) {
                if (Map_overlay_flags != 0) {
                    *(u32 *)rec = 7;
                    break;
                }
                if ((s8)rec->b50 >= 3 && (s8)rec->b50 != 0x1A) {
                    *(u32 *)rec = 8;
                    break;
                }
            }
        }
        Game_step_frame();
        /* the request byte is read for each test, as the asm loads it (one local for the three reads: 35 differing lines, 1,224 B against 1,220) */
        if ((s8)rec->b81 != 0) {
            if ((s8)rec->b81 == 1) {
                *(u32 *)rec = 5;
            }
            if ((s8)rec->b81 == 2) {
                *(u32 *)rec = 6;
            }
            rec->b81 = 0;
        }
        break;
    case 3:
        Game_step_frame();
        Music_request_area_sequence_change();
        if (spawn->b19 == 0xFF) {
            rec->sub += 2;
            break;
        }
        if (spawn->b19 < 0x10) {
            rec->sub += 1;
        } else {
            pl->f110 = 0; /* PS1-layout: the bytes at +0x110 and +0x111 */
            pl->f111 = 0;
            pl->f06 |= 3;
            rec->sub += 2;
        }
        Fade_start_task(spawn->b19);
        break;
    case 4:
        Game_step_frame();
        Game_advance_stage_change_after_fade((u8 *)rec);
        break;
    case 5:
        Game_step_frame();
        spawn->mode++;
        rec->sub += 1;
        break;
    case 6:
        if (spawn->mode == 3) {
            if ((s8)rec->b50 != spawn->b16) {
                rec->state = 1;
                rec->sub = 1;
            } else {
                rec->state = 2;
                rec->sub = 0;
            }
            Stage_idx_save_choices();
            Moji_work_stop_all();
            Screen_fx_stop(-1);
            Player_clear_request();
        } else {
            Game_step_frame();
        }
        break;
    case 7:
        Game_step_frame();
        rec->state = 9;
        rec->sub = 0;
        break;
    }
}

void Stack_switch_scratchpad(void);
void Game_format_play_time(void);
void Actor_step_pool_C0(void);
void Player_step_input(void);
void Actor_pools_update_distances(void);
void Hud_step(void);
void Actor_step_pool_40(void);
void Actor_step_pool_20(void);
void Actor_step_pool_60(void);
void Effect_step_stage_pool(void);
void Actor_step_pool_E0(void);
void Contact_run_queue(void);
void Player_records_update(void);
void Actor_step_pool_10(void);
void Effect_step_main_pool(void);
void Camera_scene_step(void);
void Nearobj_collide_pairs(void);
void Stage_idx_drain_break_cells(void);
void Map_step_stage_marker(void);
void Scene_draw_step(void);
void Backdrop_draw_layers(void);
void Actor_draw_all(void);
void Stack_restore_scratchpad(void);
void Model_draw_jointed_pools(void);
extern u32 Main_ordering_tables[]; /* the big ordering tables, 0x4000 bytes each, one per buffer */
extern u32 D_80098934[]; /* address of the current display buffer (its ordering table slots start at +0x70) */

/* Runs the stage's actor, camera, sound and effect updates for one frame.
 * Scratchpad byte 0 selects the big ordering table to link behind slot 4
 * of the current display buffer's small table. */
void Game_step_frame(void) {
    u32 buffer_index;
    GameDB *display;

    Stack_switch_scratchpad();
    Game_format_play_time();
    Actor_step_pool_C0();
    Player_step_input();
    Actor_pools_update_distances();
    Hud_step();
    Actor_step_pool_40();
    Actor_step_pool_20();
    Actor_step_pool_60();
    Effect_step_stage_pool();
    Actor_step_pool_E0();
    PC_HOOK(solids_queued);
    Contact_run_queue();
    Player_records_update();
    Actor_step_pool_10();
    Effect_step_main_pool();
    Camera_scene_step();
    PC_HOOK(spheres_queued);
    Nearobj_collide_pairs();
    Stage_idx_drain_break_cells();
    Map_step_stage_marker();
    Scene_draw_step();
    Backdrop_draw_layers();
    Actor_draw_all();
    Stack_restore_scratchpad();
    Model_draw_jointed_pools();
    buffer_index = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0));
    display = PS1_P(GameDB, D_80098934[0]);
    addPrims(&display->ot[4], (Main_ordering_tables + buffer_index * 0x1000 + 0x1000) - 1,
             Main_ordering_tables + buffer_index * 0x1000);
}

/* Copies a spawn point's position and facing into both player poses.
 * Also updates their 16.16 positions and, for kind 3, saves the pose.
 * The entry callers clear the two actor flags when requested. */
void Player_place_at_spawn(PL_WORK *player, Stg_req *spawn, s32 clear_flags) {
    /* The hooks of this entry come before the first store, in any order among themselves: none may write the record or the spawn point,
     * so none sees another's work (player_placed only sets the PC layer's 2.0 aim pitch to 0). The hooks at the top of a pass do have an
     * order: pc_hook_frame (src/pc/runtime/hooks.c) states it. */
    PC_HOOK(player_placed, player);
    PC_HOOK(save_spawn, spawn);
    player->pos.x = player->pos2.x = spawn->dst[0];
    player->pos.y = player->pos2.y = spawn->dst[1]; /* y and z are read again for fix: a cached local is 11 differing lines (formlint) */
    player->pos.z = player->pos2.z = spawn->dst[2];
    player->fix.x = player->fix2.x = (s32)(s16)spawn->dst[0] * 65536;
    player->fix.y = player->fix2.y = (s32)(s16)spawn->dst[1] * 65536;
    player->fix.z = player->fix2.z = (s32)(s16)spawn->dst[2] * 65536;
    player->rot.y = player->rot2.y = spawn->ang;
    if (clear_flags != 0) {
        player->f75 = 0;
        player->f74 = 0;
    }
    if (player->kind == 3) {
        player->savedPos = player->pos;
        player->savedFix = player->fix;
        player->savedRot = player->rot;
    }
}

void Game_request_flutter_takeoff(s32 support_result);
extern u16 Game_stage;
extern s32 Frame_skip_draw_otag;
extern s32 Frame_prim_bank; /* the primitive-area row (game.c); a scalar in this -G0 file */

/* Runs the START menu (main state 4, Game_main_state_handlers[4]). Opens the menu, delegates each frame to Start_step_menu_screen, then returns to play.
 * A five-step handler on the state record, step in the signed byte +1. 0 waits for the
 * scratchpad byte 0 (the display buffer in use) to be non-zero, sets Frame_skip_draw_otag and the primitive-area row Frame_prim_bank to 1, runs Moji_work_stop_all and Screen_fx_clear_slots, keys off the voices 0x10, 0x16 and 0x17 (Sound_key_off_voice),
 * starts the fade 0 and steps on; 1 clears Frame_skip_draw_otag, runs Start_init_menu_state, queues Cd_enqueue_2(0, 1, 0) and steps on; 2 adds Start_step_menu_screen's answer to the step; 3 sets Frame_skip_draw_otag to 1,
 * clears Frame_prim_bank, runs Stage_sync_player_sounds and steps on; 4 waits for the CD, clears Frame_skip_draw_otag, runs Player_resume_sounds on the player, clears bit 0x40 of the player's flag byte +0xBD, restarts the
 * fade (Moji_work_stop_all, Screen_fx_stop(-1)) and returns to state 3, step 1. MATCHING at -G0 (the globals are reached by lui/sw). */
void Start_menu_state(GameRec *rec) {
    PL_WORK *pl = (PL_WORK *)Player_work;

    switch (rec->sub) {
    case 0:
        if (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0)) != 0) {
            Frame_skip_draw_otag = 1;
            Frame_prim_bank = 1;
            Moji_work_stop_all();
            Screen_fx_clear_slots();
            Sound_key_off_voice(0x10);
            Sound_key_off_voice(0x16);
            Sound_key_off_voice(0x17);
            Fade_start_task(0);
            rec->sub = rec->sub + 1;
        }
        break;
    case 1:
        Frame_skip_draw_otag = 0;
        Start_init_menu_state();
        Cd_enqueue_2(0, 1, 0);
        rec->sub = rec->sub + 1;
        break;
    case 2:
        rec->sub += Start_step_menu_screen();
        break;
    case 3:
        Frame_skip_draw_otag = 1;
        Frame_prim_bank = 0;
        Stage_sync_player_sounds();
        rec->sub = rec->sub + 1;
        break;
    case 4:
        if (Cd_is_busy() == 0) {
            Frame_skip_draw_otag = 0;
            Player_resume_sounds((u8 *)pl);
            pl->fBD &= 0xBF;
            Moji_work_stop_all();
            Screen_fx_stop(-1);
            rec->state = 3;
            rec->sub = 1;
        }
        break;
    }
}

/* Main state 5, the SUPPORT screen (the request byte +0x81 = 1 sends Game_play_state here; nine stage-overlay functions write the 1; that they are the support car's terminal is a hypothesis, untraced). Step 0 sets
 * bit 0x40 of the player's flag byte +0xBD, and once the CD is quiet loads file 0xCF (the stage words 0x603, 0xB13 and 0x61B) or 0xCE, plays 0x17 / 0x10 and runs the
 * frame; 1 runs the frame until Frame_skip_draw_otag is set; 2 waits for D_80098788, closes the windows and queues the same file again (Cd_enqueue_6); 3 waits for the CD and starts the
 * overlay (Support_init, Light_fixed_models); 4 waits for Fade_timer and plays 1; 4 and 5 run the overlay's frame (Support_step_screen): a positive answer is the destination
 * (file 0x17, Game_request_flutter_takeoff, sounds 0x10 and 0x15) and steps on, a negative one goes back to step 2; 6 waits for D_80098788 and queues file 0x17; 7 waits for the CD
 * and returns to state 3 (step 1, or step 6 when D_800C356C is set). */
void Support_screen_state(GameRec *rec) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    s32 dest;
    s32 file;

    switch (rec->sub) {
    case 0:
        pl->fBD |= 0x40;
        if (D_80098788 == 0) {
            if (Game_stage == STAGE_AREA(STAGE_CARDON_FOREST, 6) || Game_stage == STAGE_AREA(STAGE_CLOZER_RUINS, 11) || Game_stage == STAGE_AREA(STAGE_CARDON_FOREST_FLUTTER, 6)) {
                file = 0xCF;
            } else {
                file = 0xCE;
            }
            Cd_enqueue_7_file(file);
            Fade_start_task(0x17);
            Sound_request_mix_fade(0x10);
            rec->sub = (u8)rec->sub + 1;
        }
        Game_step_frame();
        break;
    case 1:
        if (Frame_skip_draw_otag == 0) {
            Game_step_frame();
            break;
        }
        rec->sub = (u8)rec->sub + 1;
        break;
    case 2:
        if (D_80098788 == 0) {
            Sound_stop_used_slots();
            Sound_key_off_voices_15_to_23();
            Moji_work_stop_all();
            Screen_fx_clear_slots();
            file = 0xCF;
            if (Game_stage != STAGE_AREA(STAGE_CARDON_FOREST, 6) && Game_stage != STAGE_AREA(STAGE_CLOZER_RUINS, 11)) {
                file = 0xCE;
                if (Game_stage == STAGE_AREA(STAGE_CARDON_FOREST_FLUTTER, 6)) {
                    file = 0xCF;
                }
            }
            Cd_enqueue_6(file);
            rec->sub = (u8)rec->sub + 1;
        }
        break;
    case 3:
        if (Cd_is_busy() == 0) {
#ifdef VERSION_PC
            PC_HOOK(support_init);
#else
            Support_init();
#endif
            Light_fixed_models();
            rec->sub = (u8)rec->sub + 1;
        }
        break;
    case 4:
        if (Fade_timer[0] == 0) {
            Fade_start_task(1);
            rec->sub = (u8)rec->sub + 1;
            /* fall through */
    case 5:
#ifdef VERSION_PC
            dest = PC_HOOK(support_frame);
#else
            dest = Support_step_screen();
#endif
            if (dest != 0) {
                if (dest > 0) {
                    Cd_enqueue_7_file(0x17);
                    Game_request_flutter_takeoff(dest);
                    Sound_request_mix_fade(0x10);
                    Fade_start_task(0x15);
                    rec->sub = (u8)rec->sub + 1;
                } else {
                    rec->sub = 2;
                }
            }
        }
        break;
    case 6:
        if (D_80098788 == 0) {
            Moji_work_stop_all();
            Screen_fx_stop(-1);
            Cd_enqueue_6(0x17);
            rec->sub = (u8)rec->sub + 1;
        }
        break;
    case 7:
        if (Fade_timer[0] == 0 && Cd_is_busy() == 0) {
            pl->fBD &= 0xBF;
            Camera_scene_reset();
            if (D_800C356C[0] == 0) {
                Fade_start_task(1);
                rec->state = 3;
                rec->sub = 1;
                Music_start_area_sequence();
            } else {
                rec->state = 3;
                rec->sub = 6;
            }
        }
        break;
    }
}

/* SUPPORT result 2 queues Flutter takeoff at stage 0x18, area 0.
 * Fills the pending-entry fields consumed after the screen closes. */
void Game_request_flutter_takeoff(s32 support_result) {
    if (support_result == 2) {
        D_800C356C[0] = 3;
        Stage_request_stage = 0x18;
        D_800C3562 = -1;
        D_800C3570 = 0xFF;
        D_800C1B89[0] = 0x1B;
        Stage_request_entry = 0;
        D_800C3560 = 0;
        D_800C3564 = 0;
        D_800C356A = 0;
        D_800C356D[0] = 0;
        D_800C1B8A[0] = 1;
    }
}

/* Runs the save screen in main state 6. Waits in step 0 for the card
 * screen (mode 1), then resumes play at state 3, step 2. Advances the
 * frame in either step. */
void Game_save_state(GameRec *rec) {
    switch (rec->sub) {
    case 0:
        rec->sub += Card_screen_step(1);
        break;
    case 1:
        rec->state = 3;
        rec->sub = 2;
        break;
    }
    Game_step_frame();
}

/* Runs the local stage map (main state 7, Game_main_state_handlers[7]), entered with SELECT when the stage map is enabled.
 * A two-step handler on the state record, step in the signed byte +1, the sibling of Start_menu_state.
 * 0 runs Map_view_reset, sets bit 0x40 of the player's flag byte +0xBD, runs Moji_work_stop_all and Screen_fx_clear_slots, starts the fade 0, keys off the voices 0x10, 0x16 and 0x17 (Sound_key_off_voice) and steps on; 1 runs Map_view_update and, when
 * the pad word Pad_state_port1_edge has bit 0 or bit 12, runs Player_resume_sounds on the player, clears bit 0x40 of the flag byte, restarts the fade (Moji_work_stop_all, Screen_fx_stop(-1)) and returns to state 3,
 * step 1. */
void Map_view_state(GameRec *rec) {
    PL_WORK *pl = (PL_WORK *)Player_work;

    switch (rec->sub) {
    case 0:
        Map_view_reset();
        pl->fBD |= 0x40;
        Moji_work_stop_all();
        Screen_fx_clear_slots();
        Fade_start_task(0);
        Sound_key_off_voice(0x10);
        Sound_key_off_voice(0x16);
        Sound_key_off_voice(0x17);
        rec->sub = (u8)rec->sub + 1;
        break;
    case 1:
        Map_view_update();
        if ((Pad_state_port1_edge & 1) || (Pad_state_port1_edge & 0x1000)) {
            Player_resume_sounds((u8 *)pl);
            pl->fBD &= 0xBF;
            Moji_work_stop_all();
            Screen_fx_stop(-1);
            rec->state = 3;
            rec->sub = 1;
        }
        break;
    }
}

/* Main-loop state 8 (Game_main_state_handlers[8]): the island map entered with SELECT in play when the map flag Map_overlay_flags is 0 (Game_play_state; state 7 shows the local map
 * otherwise). Steps by rec->sub: 0 freezes the player (PL_WORK fBD bit 0x40), clears the effects and queues the screen's CD file (0x21, or 0x23 when the
 * byte b52 is 9 or more); 1 waits for the CD and resets the menu state (Island_map_reset); 2 runs the menu until it is left (Island_map_step returns nonzero),
 * then unfreezes the player; 3 queues CD file 0x15; 4 waits for it and goes back to state 3, step 1 (play). Reached by the --state-at poke of docs/hard.md (state 8). */
void Island_map_screen_state(GameRec *rec) {
    PL_WORK *pl = (PL_WORK *)Player_work;

    switch (rec->sub) {
    case 0:
        pl->fBD |= 0x40;
        Moji_work_stop_all();
        Screen_fx_clear_slots();
        Fade_start_task(0);
        Sound_key_off_voice(0x10);
        Sound_key_off_voice(0x16);
        Sound_key_off_voice(0x17);
        Cd_enqueue_6(((s8)rec->b52 < 9) ? 0x21 : 0x23);
        rec->sub = (u8)rec->sub + 1;
        break;
    case 1:
        if (Cd_is_busy() == 0) {
            Island_map_reset();
            rec->sub = (u8)rec->sub + 1;
        }
        break;
    case 2:
        if (Island_map_step() != 0) {
            pl->fBD &= 0xBF;
            Moji_work_stop_all();
            Screen_fx_stop(-1);
            rec->sub = (u8)rec->sub + 1;
        }
        break;
    case 3:
        Cd_enqueue_6(0x15);
        rec->sub = (u8)rec->sub + 1;
        break;
    case 4:
        if (Cd_is_busy() == 0) {
            Player_resume_sounds((u8 *)pl);
            rec->state = 3;
            rec->sub = 1;
        }
        break;
    }
}

/* Main state 9 closes the play curtain with fade 0xB while loading
 * file 0x19, then prepares and draws the game-over screen with cue 0x41.
 * START or the end of the sequence in slot 0 advances to the exit fade. After the
 * screen and audio fades clear, schedule the title task. */
void Game_over_state(GameRec *game) {
    u8 *rec = (u8 *)game; /* PS1-layout: the step byte +1 and the halfwords +6 and +8 (the timers) of the game record */

    switch (*(s8 *)(rec + 1)) {
    case 0:
        PC_HOOK(timer_quit);
        *(u8 *)MEMMAP_PTR(SCRATCHPAD(1)) = 4;
        Game_step_frame();
        Cd_enqueue_7_file(0x19);
        Fade_start_task(0xB);
        *(u16 *)(rec + 8) = 0x78;
        rec[1]++;
        break;
    case 1:
        Game_step_frame();
        Screen_curtain_draw();
        *(u16 *)(rec + 8) -= 2;
        if (*(s16 *)(rec + 8) < 0) {
            *(u16 *)(rec + 8) = 0;
        }
        goto wait;
    case 2:
        *(u8 *)MEMMAP_PTR(SCRATCHPAD(1)) = 2;
        Fade_overlay_enable[0] = 0;
        Moji_work_stop_all();
        Player_clear_request();
        Screen_fx_clear_slots();
        Cd_enqueue_2(0, 1, 0);
        Sound_stop_used_slots();
        Sound_key_off_voices_15_to_23();
        Cd_enqueue_6(0x19);
        Cd_wait_idle();
        *(u16 *)(rec + 6) = 0x96;
        rec[1]++;
#ifdef VERSION_PC
        PC_HOOK(sound_request, 0x41);
#else
        ((void (*)())Sound_queue_command)(0x41); /* the original passes a0 alone: an unprototyped call keeps its instruction stream */
#endif
        Fade_start_task(2);
        break;
    case 3:
        Game_over_draw();
        Game_advance_step_after_fade(rec);
        break;
    case 4:
        Game_over_draw();
        if ((Pad_state_port1_edge & 8) || Sound_seq_slot_is_playing(0) == 0) {
            rec[1]++;
            Sound_request_mix_fade(0x10);
            Fade_start_task(0xA);
        }
        break;
    case 5:
        Game_over_draw();
wait:
        if (Fade_timer[0] == 0 && D_80098788 == 0) {
            rec[1]++;
        }
        break;
    case 6:
        Sce_flag_clear(0x1FE);
        Title_task_rec.state_sub = 1;
        Thread_request_reopen(Title_run_task);
        break;
    }
}

/* Main state 10 uses entry fade 0x0F and loads the state 9 game-over screen.
 * Pad edge mask 0x08 or the end of sequence-slot 0 playback starts the exit
 * fade. Once the curtain finishes, reschedule the title task. */
void Game_over_alt_state(GameRec *game) {
    u8 *game_bytes = (u8 *)game; /* PS1-layout: the step byte +1 and the halfwords +6 and +8 (the timers) of the game record */

    switch (game->sub) {
    case 0:
        *(u8 *)MEMMAP_PTR(SCRATCHPAD(1)) = 4;
        Game_step_frame();
        Cd_enqueue_7_file(0x19);
        Fade_start_task(0xF);
        *(u16 *)(game_bytes + 8) = 0x78; /* PS1-layout */
        game_bytes[1]++; /* PS1-layout */
        break;
    case 1:
        Game_step_frame();
        Screen_curtain_draw();
        *(u16 *)(game_bytes + 8) -= 2; /* PS1-layout */
        if (*(s16 *)(game_bytes + 8) < 0) { /* PS1-layout */
            *(u16 *)(game_bytes + 8) = 0; /* PS1-layout */
        }
        goto wait;
    case 2:
        *(u8 *)MEMMAP_PTR(SCRATCHPAD(1)) = 2;
        Fade_overlay_enable[0] = 0;
        Moji_work_stop_all();
        Player_clear_request();
        Screen_fx_clear_slots();
        Cd_enqueue_2(0, 1, 0);
        Sound_stop_used_slots();
        Sound_key_off_voices_15_to_23();
        Cd_enqueue_6(0x19);
        Cd_wait_idle();
        *(u16 *)(game_bytes + 6) = 0x96; /* PS1-layout */
        game_bytes[1]++; /* PS1-layout */
#ifdef VERSION_PC
        PC_HOOK(sound_request, 0x41);
#else
        ((void (*)())Sound_queue_command)(0x41); /* the original passes a0 alone: an unprototyped call keeps its instruction stream */
#endif
        Fade_start_task(2);
        break;
    case 3:
        Game_over_draw();
        Game_advance_step_after_fade(game_bytes);
        break;
    case 4:
        Game_over_draw();
        if ((Pad_state_port1_edge & 8) || Sound_seq_slot_is_playing(0) == 0) {
            game_bytes[1]++; /* PS1-layout */
            Sound_request_mix_fade(0x10);
            Fade_start_task(0xA);
        }
        break;
    case 5:
        Game_over_draw();
wait:
        if (Fade_timer[0] == 0 && D_80098788 == 0) {
            game_bytes[1]++; /* PS1-layout */
        }
        break;
    case 6:
        Sce_flag_clear(0x1FE);
        Title_task_rec.state_sub = 1;
        Thread_request_reopen(Title_run_task);
        break;
    }
}

/* Advances the elapsed-frame count once per main-loop iteration.
 * The status screen converts this count at 30 frames per second.
 * Clamp it just below 100 hours. */
void Game_update_play_time(void) {
    u32 frames = Game_play_frames[0] + 1;

    Game_play_frames[0] = frames;
    if (frames > 0xA4CB7F) {
        Game_play_frames[0] = 0xA4CB7F;
    }
}

/* Watches for START and SELECT held together on the first controller.
 * Once the hold timer reaches its threshold, shuts down the current scene
 * and schedules the title task. Releasing either button clears the timer. */
void Game_check_soft_reset(void) {
    s32 state = Game_work.state;

    if (state >= 3 && state != 6 && Card_screen_work == 0) {
        if ((Pad_state_port1_now & 9) == 9) {
            /* the count compared as a halfword: as an s32 local, 10 differing lines, size 280 -> 272 B (formlint) */
            s16 held_frames = Game_soft_reset_hold_frames;

            Game_soft_reset_hold_frames++;
            if (held_frames >= 0x3D) {
                *(u8 *)MEMMAP_PTR(SCRATCHPAD(1)) = 2;
                Moji_work_stop_all();
                Player_clear_request();
                Screen_fx_clear_slots();
                Card_clear_screen_work();
                Sound_key_off_voices_15_to_23();
                Sound_stop_used_slots();
                Cd_enqueue_2(0, 1, 0);
                Fade_overlay_enable[0] = 0;
                Fade_start_task(8);
                Sce_flag_clear(0x1FE);
                Title_task_rec.state_sub = 1;
                Thread_request_reopen(Title_run_task);
            }
        } else {
            Game_soft_reset_hold_frames = 0;
        }
    }
}

/* Advance the task's substep once the screen fade ends.
 * Both game-over paths use this after drawing the fade-in frame.
 * Game_play_step uses it before entering normal play. */
void Game_advance_step_after_fade(u8 *task) {
    if (Fade_timer[0] == 0) {
        task[1]++; /* PS1-layout */
    }
}

/* Wait for the current area's exit fade before advancing its substep.
 * Game_play_step starts that fade from spawn byte +0x19 in substep 3
 * and calls this in substep 4 after drawing the frame. */
void Game_advance_stage_change_after_fade(u8 *task) {
    if (Fade_timer[0] == 0) {
        task[1]++; /* PS1-layout */
    }
}

/* Yield to the frame loop until the mixer clears the pending fade bits.
 * Then key off voices 15 through 23 with the linked SPU mask 0xFF8000.
 * Stage and Support Car transitions use this before replacing area audio. */
void Sound_wait_for_fade_and_key_off(void) {
    while (D_80098788 != 0) {
        Thread_yield_with_value(1);
    }
    Sound_key_off_voices_15_to_23();
}

typedef struct {
    u8 pad0[0x78];
    u32 ot2; /* 0x78: the third ordering-table entry of the buffer's eight-entry table */
} QuadDB;
PS1_LAYOUT(QuadDB, 0x7C); /* the view's extent (up to the entry used), not the size of the display buffer */

/* Draws the GAME OVER lettering: one gray-modulated (0x80) textured quad over x 0x20..0x11F, y 0x38..0xB8 (256 x 128 texels, texture
 * page (0x140, 0x100), CLUT (0, 0x1F0)), linked into the third entry of the current display buffer's small ordering table. Takes the next 0x28
 * bytes of the primitive buffer through the scratchpad cursor (+0x70). Called every frame by steps 3, 4 and 5 of the actor record handler
 * (Game_over_state), the game-over scene. Evidence for the name: on the PC build with this function made a no-op the frame stays black where
 * the red GAME OVER lettering was (2026-10-12). Matched with the permuter: the `quad_fill` and `quad_link` copies of the quad pointer and
 * the `disp_buf_slot` temporary are codegen scaffolding that reproduce the original's register copies. */
void Game_over_draw(void) {
    u32 *disp_buf_slot;
    u32 prim_addr = *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
    POLY_FT4 *quad = PS1_P(POLY_FT4, prim_addr);
    POLY_FT4 *quad_fill;
    POLY_FT4 *quad_link;
    QuadDB *disp_buf;

    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) = prim_addr + 0x28;
    setlen(quad, 9);
    setcode(quad, 0x2C);
    quad->tpage = GetTPage(0, 0, 0x140, (short)0x100);
    quad->clut = GetClut(0, 0x1F0);
    quad_fill = quad;
    quad_fill->x0 = 0x20;
    quad_fill->y0 = 0x38;
    quad_fill->y1 = 0x38;
    quad_fill->x1 = 0x11F;
    quad_fill->x2 = 0x20;
    quad_fill->u0 = 0, quad_fill->v0 = 0, quad_fill->u1 = 0xFF, quad_fill->v1 = 0, quad_fill->u2 = 0, quad_fill->v2 = 0x80, quad_fill->u3 = 0xFF, quad_fill->v3 = 0x80;
    disp_buf_slot = &D_80098934[0];
    quad_fill->r0 = 0x80;
    quad_fill->g0 = 0x80;
    quad_fill->b0 = 0x80;
    quad_link = quad_fill;
    quad_link->y2 = 0xB8;
    quad_fill->x3 = 0x11F;
    quad_fill->y3 = 0xB8;
    disp_buf = PS1_P(QuadDB, *disp_buf_slot);
    AddPrim(&disp_buf->ot2, quad_fill);
}

typedef struct {
    u8 pad0[0x74];
    u32 ot1; /* 0x74: the second ordering-table entry of the buffer's eight-entry table */
} BarDB;
PS1_LAYOUT(BarDB, 0x78); /* the view's extent (up to the entry used), not the size of the display buffer */

extern u16 Screen_curtain_gap; /* Game_work + 8: half the gap between the bars (0 = shut); the top bar ends at 0x78 - this, the bottom one starts at this + 0x77 */

/* Draws two black bars across the screen, one down from the top edge and one up from the bottom edge, into the current frame's
 * ordering table. It takes no argument and returns nothing.
 *
 * Both bars are flat black quads, 0x140 (the screen width) wide. The top bar covers y = 0 .. 0x78 - Screen_curtain_gap and the bottom bar
 * y = Screen_curtain_gap + 0x77 .. 0xF0, so the gap between them is 2 * Screen_curtain_gap - 1 lines high and centred on the screen's middle: a
 * value of 0 shuts the screen, 0x78 leaves it almost fully open. Screen_curtain_gap is the +8 halfword of the record that Game_work (0x800C1B10)
 * is dispatched as, so it is the timer of the state-9 handler Game_over_state: its step 0 sets it to 0x78 (open), and its step 1, this
 * function's caller, subtracts 2 from it each frame, clamped at 0 (so each bar advances 2 lines and the whole gap closes by 4 per
 * frame). Any other use of the halfword is not traced and stays unknown.
 *
 * The two quads are taken from the primitive buffer at the cursor word of the scratchpad (offset 0x70, a PS1 address), 0x28 bytes
 * apart whatever their size; the cursor is moved on past both. Each is linked into entry 1 (offset 0x74) of the display buffer
 * named by D_80098934, ahead of what that entry held. Called each frame from step 1 of Game_over_state's record handler (the step
 * that also counts its timer +8 down by 2), after Game_step_frame.
 * See src/pc/functest/Screen_curtain_draw.c for the end-of-RAM case. The PC advances the numeric cursor. */
#ifdef NON_MATCHING
void Screen_curtain_draw(void) {
    u32 prim_addr = *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)); /* a PS1 address, advanced as it is: the second packet ends at the last byte of RAM at the most */
    POLY_F4 *bar = PS1_P(POLY_F4, prim_addr);
    BarDB *disp_buf;

    setlen(bar, 5);
    setcode(bar, 0x28);
    bar->x0 = 0;
    bar->y0 = 0;
    bar->x1 = 0x140;
    bar->y1 = 0;
    bar->x2 = 0;
    bar->x3 = 0x140;
    bar->y2 = 0x78 - Screen_curtain_gap;
    setRGB0(bar, 0, 0, 0);
    setSemiTrans(bar, 0);
    bar->y3 = 0x78 - Screen_curtain_gap;
    disp_buf = PS1_P(BarDB, D_80098934[0]);
    AddPrim(&disp_buf->ot1, bar);
    bar = PS1_P(POLY_F4, prim_addr + 0x28); /* the packets are 0x28 bytes apart whatever their size */

    setlen(bar, 5);
    setcode(bar, 0x28);
    bar->x0 = 0;
    bar->x1 = 0x140;
    bar->y0 = Screen_curtain_gap + 0x77;
    setSemiTrans(bar, 0);
    bar->x2 = 0;
    bar->y2 = 0xF0;
    bar->x3 = 0x140;
    bar->y3 = 0xF0;
    setRGB0(bar, 0, 0, 0);
    bar->y1 = Screen_curtain_gap + 0x77;
    disp_buf = PS1_P(BarDB, D_80098934[0]);
    AddPrim(&disp_buf->ot1, bar);

    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) = prim_addr + 0x50;
}
#else
extern u32 Curtain_display_buffer __asm__("D_80098934");
#define CURTAIN_GAP (((u16 *)&Game_work)[gap_index]) /* PS1-layout */
typedef union { POLY_F4 f4; u8 size[0x28]; } CurtainBar; /* a flat quad in a 0x28-byte packet slot */
PS1_LAYOUT(CurtainBar, 0x28);

/* PS1EXACT(P5 / F006-Q1): index the gap as halfword 4 of Game_work and load the buffer through a scalar alias. */
void Screen_curtain_draw(void) {
    CurtainBar *bar;
    s32 gap_index = 4;

    bar = PS1_P(CurtainBar, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
    setPolyF4(&bar->f4);
    setXY4(&bar->f4, 0, 0, 0x140, 0, 0, 0x78 - CURTAIN_GAP, 0x140, 0x78 - CURTAIN_GAP);
    setRGB0(&bar->f4, 0, 0, 0);
    setSemiTrans(&bar->f4, 0);
    AddPrim(&PS1_P(BarDB, Curtain_display_buffer)->ot1, bar++);
    setPolyF4(&bar->f4);
    setXY4(&bar->f4, 0, CURTAIN_GAP + 0x77, 0x140, CURTAIN_GAP + 0x77, 0, 0xF0, 0x140, 0xF0);
    setRGB0(&bar->f4, 0, 0, 0);
    setSemiTrans(&bar->f4, 0);
    AddPrim(&PS1_P(BarDB, Curtain_display_buffer)->ot1, bar++);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) = PS1_A(bar);
}
#undef CURTAIN_GAP
#endif

/* Steps live class-0x20 actors from Game_step_frame and Title_update_scene_frame.
 * Each of the sixteen slots must have bit 0 set in both flag and mask.
 * The table at scratchpad +0x58 dispatches by kind, then subkind. */
void Actor_step_pool_20(void) {
    /* PS1-layout: D_8009F108 is 16 slots of 0x3C0 bytes, an ObjHdr at +0; the cursor Actor_pool_20_cursor holds a slot's address */
    for (Actor_pool_20_cursor = PS1_A(D_8009F108); Actor_pool_20_cursor < PS1_A(D_8009F108) + 0x3C00; Actor_pool_20_cursor += 0x3C0) {
        ObjHdr *actor = PS1_P(ObjHdr, Actor_pool_20_cursor);

        if (actor->flag & actor->mask & 1) {
            PC_HOOK(key_step, actor);
            PS1_FN(ObjCall, PS1_P(u32, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)))[actor->kind])[actor->sub])(actor);
            PC_HOOK(key_step, 0);
        }
    }
}

/* Game_step_frame steps the four class-0x40 actor slots through this loop.
 * Each slot must have bit 0 set in both flag and mask.
 * The table at scratchpad +0x5C dispatches by kind, then subkind. */
void Actor_step_pool_40(void) {
    /* PS1-layout: Pool_class40_records is 4 slots of 0x5A4 bytes, an ObjHdr at +0; the cursor Actor_pool_40_cursor holds a slot's address */
    for (Actor_pool_40_cursor = PS1_A(Pool_class40_records); Actor_pool_40_cursor < PS1_A(Pool_class40_records) + 0x1690; Actor_pool_40_cursor += 0x5A4) {
        ObjHdr *actor = PS1_P(ObjHdr, Actor_pool_40_cursor);

        if (actor->flag & actor->mask & 1) {
            PC_HOOK(key_step, actor);
            PS1_FN(ObjCall, PS1_P(u32, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)))[actor->kind])[actor->sub])(actor);
            PC_HOOK(key_step, 0);
        }
    }
}

/* Walks the 16 slots of the 0x10 actor pool (0x10C bytes per slot).
 * Updates slots with bit 0 in both flags and mask. Actor_kind_handlers selects
 * the handler by kind. */
void Actor_step_pool_10(void) {
    /* PS1-layout: Pool_child_effect_records is 16 slots of 0x10C bytes, an ObjHdr at +0; the cursor Actor_pool_slot_cursor holds a slot's address */
    for (Actor_pool_slot_cursor = PS1_A(Pool_child_effect_records); Actor_pool_slot_cursor < PS1_A(Pool_child_effect_records) + 0x10C0; Actor_pool_slot_cursor += 0x10C) {
        ObjHdr *slot = PS1_P(ObjHdr, Actor_pool_slot_cursor);

        if (slot->flag & slot->mask & 1) {
            PC_HOOK(key_step, slot);
            PS1_FN(ObjCall, Actor_kind_handlers[slot->kind])(slot);
            PC_HOOK(key_step, 0);
        }
    }
}

/* Walks the 32 slots (0x10C bytes each) of Pool_class60_records up to D_8009F108 with the cursor Actor_pool_slot_cursor;
 * for a slot where mask 0x01 is set in both its flag and mask bytes, calls entry [kind] of the table
 * whose address is the scratchpad word at +0x60 when kind is below 0x80, else Actor_kind_handlers[kind], with
 * the slot. */
void Actor_step_pool_60(void) {
    /* PS1-layout: Pool_class60_records is 32 slots of 0x10C bytes (up to D_8009F108), an ObjHdr at +0; the cursor Actor_pool_slot_cursor
     * holds a slot's address */
    Actor_pool_slot_cursor = PS1_A(Pool_class60_records);
    if (Actor_pool_slot_cursor < PS1_A(Pool_class60_records) + 0x2180) {
        do {
            ObjHdr *r = PS1_P(ObjHdr, Actor_pool_slot_cursor);

            if (r->flag & r->mask & 1) {
                u32 k = r->kind;

                if (k < 0x80) {
                    PC_HOOK(key_step, r);
                    PS1_FN(ObjCallR, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)))[k])(r);
                    PC_HOOK(key_step, 0);
                } else {
                    PC_HOOK(key_step, r);
                    PS1_FN(ObjCall, Actor_kind_handlers[k])(r);
                    PC_HOOK(key_step, 0);
                }
            }
            Actor_pool_slot_cursor += 0x10C;
        } while (Actor_pool_slot_cursor < PS1_A(D_8009F108));
    }
}

/* Game_step_frame steps live effects of kinds below 0x80 through this loop.
 * The table at scratchpad +0x64 dispatches by kind. Effect_step_main_pool
 * steps the remaining kinds in the same pool. */
void Effect_step_stage_pool(void) {
    /* PS1-layout: Pool_class80_records is 64 slots of 0x48 bytes, an ObjHdr at +0; the cursor Effect_pool_cursor holds a slot's address */
    for (Effect_pool_cursor = PS1_A(Pool_class80_records); Effect_pool_cursor < PS1_A(Pool_class80_records) + 0x1200; Effect_pool_cursor += 0x48) {
        ObjHdr *effect = PS1_P(ObjHdr, Effect_pool_cursor);

        if (effect->flag & effect->mask & 1) {
            u32 kind = effect->kind; /* An s32 changes one instruction in the range check. */

            if (kind < 0x80) {
                PC_HOOK(key_step, effect);
                PS1_FN(ObjCall, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)))[kind])(effect);
                PC_HOOK(key_step, 0);
            }
        }
    }
}

/* Walks the 64 effect slots of 0x48 bytes and updates main kinds
 * (0x80 and up) with bit 0 in both flags and mask. The kind indexes
 * Effect_kind_handlers, which contains the radial and timed-row effect dispatchers. */
void Effect_step_main_pool(void) {
    /* PS1-layout: Pool_class80_records is 64 slots of 0x48 bytes, an ObjHdr at +0; the cursor Effect_pool_cursor holds a slot's address */
    for (Effect_pool_cursor = PS1_A(Pool_class80_records); Effect_pool_cursor < PS1_A(Pool_class80_records) + 0x1200; Effect_pool_cursor += 0x48) {
        ObjHdr *slot = PS1_P(ObjHdr, Effect_pool_cursor);

        if (slot->flag & slot->mask & 1) {
            if (slot->kind >= 0x80) {
                PC_HOOK(key_step, slot);
                PS1_FN(ObjCall, Effect_kind_handlers[slot->kind])(slot);
                PC_HOOK(key_step, 0);
            }
        }
    }
}

/* Walks the 16 slots of the 0xC0 actor pool (0x24 bytes per slot).
 * Updates slots with bit 0 in both flags and mask. The stage table at
 * scratchpad +0x68 selects the handler by kind. */
void Actor_step_pool_C0(void) {
    /* PS1-layout: Pool_classC0_records is 16 slots of 0x24 bytes, an ObjHdr at +0; the cursor Actor_pool_C0_cursor holds a slot's address */
    for (Actor_pool_C0_cursor = PS1_A(Pool_classC0_records); Actor_pool_C0_cursor < PS1_A(Pool_classC0_records) + 0x240; Actor_pool_C0_cursor += 0x24) {
        ObjHdr *slot = PS1_P(ObjHdr, Actor_pool_C0_cursor);

        if (slot->flag & slot->mask & 1) {
            PC_HOOK(key_step, slot);
            PS1_FN(ObjCall, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)))[slot->kind])(slot);
            PC_HOOK(key_step, 0);
        }
    }
}

/* Walks the 32 slots of the 0xE0 actor pool (0x50 bytes per slot).
 * Updates slots with bit 0 in both flags and mask. The stage table at
 * scratchpad +0x6C selects the handler by kind. */
void Actor_step_pool_E0(void) {
    /* PS1-layout: Pool_classE0_records is 32 slots of 0x50 bytes, an ObjHdr at +0; the cursor Actor_pool_E0_cursor holds a slot's address */
    for (Actor_pool_E0_cursor = PS1_A(Pool_classE0_records); Actor_pool_E0_cursor < PS1_A(Pool_classE0_records) + 0xA00; Actor_pool_E0_cursor += 0x50) {
        ObjHdr *slot = PS1_P(ObjHdr, Actor_pool_E0_cursor);

        if (slot->flag & slot->mask & 1) {
            PC_HOOK(key_step, slot);
            PS1_FN(ObjCall, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)))[slot->kind])(slot);
            PC_HOOK(key_step, 0);
        }
    }
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. The
 * original saves the stack pointer in Stack_scratchpad_saved_sp and switches to the scratchpad stack (0x1F800400); C cannot say that, so the native build
 * stays on its own stack. Its partner Stack_restore_scratchpad restores it; both are empty here. */
void Stack_switch_scratchpad(void) {
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_states", Stack_switch_scratchpad);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. See
 * Stack_switch_scratchpad: the stack switch is not done natively. */
void Stack_restore_scratchpad(void) {
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_states", Stack_restore_scratchpad);
#endif
