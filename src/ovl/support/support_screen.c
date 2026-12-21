#include "common.h"
#include "cdqueue.h"
#include "gamehelpers.h"
#include "support.h"
#include "mojislot.h"
#include "scene.h"
#include "memmap.h"
#include "actoranim.h"
#include "actorhelpers.h"
#include "ps1ptr.h"
#include "gamedb.h"
#include "ovl/stgrec.h"
#include "playerpos.h"
#include "stgreq_ids.h"
#include "sndseq.h"
#include "psyq/libgpu.h"
#include "stage_id.h"

void Actor_anim_select_yaw_pose(u8 *rec, s32 anim_id, s32 entry_idx);
void Support_draw_frame(void);

typedef void SupFn(void);
extern u32 Support_screen_handlers[];
extern u8 Support_state_block[0xA4]; /* the state block (SUPPORT_STATE_FIRST..): [0] the handler index, [1] the step byte (also Support_step); the other fields are the externs below */
extern s16 Support_screen_result; /* the halfword Support_step_screen returns to main each frame (state block + 8): the handlers set 1, -1 (leave the screen) or a signed byte */
extern s16 Support_model_b_anim_request;


/* The SUPPORT screen's start-up (hypothesis, untraced: the support car's terminal; entry point of the SUPPORT overlay, loaded at 0x801D8000): clears the overlay's 4 KB work area at the top of its
 * window and then the state block that starts at Support_state_block (0xA4 bytes: its first byte is the index the per-frame step Support_step_screen uses to pick the screen's handler from the
 * table Support_screen_handlers). No arguments, no result. Main's state 5 (Support_screen_state, sub-state 3) calls it once, when the overlay has been read from the disc.
 * Name source: behaviour (it only clears the overlay's own memory before the first frame). */
void Support_init(void) {
    Memory_range_zero(MEMMAP_PTR(SUPPORT_WORK_FIRST), MEMMAP_PTR(SUPPORT_WORK_LAST));
    Memory_range_zero(Support_state_block, Support_state_block + (SUPPORT_STATE_LAST - SUPPORT_STATE_FIRST));
}

/* Calls the handler the table Support_screen_handlers gives for the index byte Support_state_block (no arguments), then returns the halfword Support_screen_result. */
s32 Support_step_screen(void) {
    PS1_FN(SupFn, Support_screen_handlers[Support_state_block[0]])();
    return Support_screen_result;
}

extern u8 Support_step; /* the step byte of the current screen handler (state block + 1, Support_state_block[1]) */
extern u16 Game_stage;
extern u8 D_80098788;
extern u32 D_80098934; /* the address of the buffer being filled (a scalar: at -G0 each read is its own lui/lw) */
extern s8 Support_player_start_by_stage[];
extern s32 Support_view_focus_x, Support_view_focus_y, Support_view_focus_z, Support_view_distance, Support_view_yaw, Support_view_pitch;
extern s32 Support_model_a_header_w0, Support_model_a_header_w1, Support_model_a_step, Support_model_b_header_w0, Support_model_b_header_w1, Support_model_b_step;
void Support_set_player_start(s32 entry);
void Sound_key_off_voices_15_to_23(void);

/* Matching: the step byte is reached through a pointer into the state block (`step`, &Support_state_block[1], held in a1), counted up with (*step)++, and the switch lists
 * case 0 with the default ahead of case 1. Each alone is not enough (measured in place: `*step += 1`, 11 differing lines; step = &Support_step, 8 lines; the
 * FUNCTIONAL form, a switch on Support_step with case 1 first: 51 lines, 292 vs 300 B). Equivalence test (kept): src/pc/functest/support_Support_open_step.c. One step of the SUPPORT screen's state block, run by the per-frame step while the
 * index byte Support_state_block selects it (assumed: entry 0 of the table Support_screen_handlers). The step byte Support_step is 1 only while the step waits. In every other value (0 on
 * entry, and 2 and more too) it counts the step up, writes the command words 0x112003 and 0x52003 with 0x30000 after each into two buffers (0x801EE000, 0x801EE800),
 * sets six words Support_view_focus_x..Support_view_pitch (0x40, -0x96, 0 and 0x180, 0, 0x80: the screen's view vector, assumed), sets up the player's start values for the stage
 * (Support_set_player_start, given the signed byte of the table Support_player_start_by_stage at the stage byte) and calls Sound_key_off_voices_15_to_23. In step 1 it waits for the music request word
 * D_80098788 to clear, then resets the step byte, moves the index byte on by one and requests the sound 0x2B. */
/* Screen handler 0 (Support_screen_handlers[0]): sets the view words, the two model records' command words and the player's
 * start values (Support_set_player_start), then waits for the music request D_80098788 to clear, moves to handler 1 and plays sound 0x2B. */
void Support_open_step(void) {
    u8 *step = &Support_state_block[1];

    switch (*step) {
    case 0:
    default:
        (*step)++;
        Support_model_a_header_w0 = 0x112003;
        Support_view_distance = 0x180;
        Support_view_pitch = 0x80;
        Support_view_focus_x = 0x40;
        Support_view_focus_y = -0x96;
        Support_view_yaw = 0;
        Support_view_focus_z = 0;
        Support_model_a_step = 0;
        Support_model_a_header_w1 = 0x30000;
        Support_model_b_step = 0;
        Support_model_b_header_w0 = 0x52003;
        Support_model_b_header_w1 = 0x30000;
        Support_set_player_start(Support_player_start_by_stage[*(s8 *)&Game_stage]); /* PS1-layout: the stage byte of Game_stage */
        Sound_key_off_voices_15_to_23();
        break;
    case 1:
        if (D_80098788 == 0) {
            *step = 0;
            Support_state_block[0] += 1;
            Sound_queue_command(0x2B, 1, 0);
        }
        break;
    }
}

extern s32 D_80098A58;
extern s32 Support_menu_choice_states[];

/* The SUPPORT screen's second step (assumed: the handler of another index of the table Support_screen_handlers). The state block's first word
 * (Support_state_block: the index byte and the step byte after it) is written as a word here. Step 0: when scene flag 0x24 is set, the word becomes 5 (index 5, step 0) and
 * the flag is cleared; else the step byte counts up and the text at SUPPORT_TEXT is started in slot 0 (entry 1). Then, for step 0 with the flag clear and for every
 * other step, while the text state D_80098A58 is not negative, the word becomes the entry of the table Support_menu_choice_states at the low byte of D_80098A58. In all cases it ends
 * with Support_draw_frame. */
/* Screen handler 1: the car menu (text entry 1). Its choice picks the next handler and step from Support_menu_choice_states
 * (Roll's talk, Data's talk, Leave); scene flag 0x24 jumps to handler 5 and is cleared. Ends with the draw. */
void Support_main_menu_step(void) {
    u8 *step = &PS1_RAM_REF(u8, Support_step);

    if (*step == 0) {
        if (Sce_flag_test(0x24) != 0) {
            *(s32 *)Support_state_block = 5; /* PS1-layout: the index and the step bytes as one word */
            Sce_flag_clear(0x24);
            goto end;
        }
        *step += 1;
        Moji_start_slot_message(0, SUPPORT_TEXT, 1);
    }
    if (D_80098A58 >= 0) {
        *(s32 *)Support_state_block = Support_menu_choice_states[D_80098A58 & 0xFF]; /* PS1-layout: the index and the step bytes as one word */
    }
end:
    Support_draw_frame();
}

/* The "Leave" choice of the support car's menu (the third entry of "Talk to Roll / Talk to Data / Leave"; reached through the table Support_screen_handlers when the menu's result selects it): a step of the SUPPORT screen on the step byte Support_step.
 * Step 0 starts the text at SUPPORT_TEXT (slot 0, entry 0x1C: on the PC build no message window is shown, the screen just fades to black, so the entry is assumed to be a script of commands and no words);
 * step 1 waits until the text state D_80098A58 is not negative (the script is over) and counts the step up; step 2 sets the halfword Support_screen_result to 1, which Support_step_screen returns to main's
 * state-5 handler (the screen's result: leave, back to the stage; assumed from the PC run, where the stage is drawn again right after). Every step ends with Support_draw_frame (the draw).
 * No arguments, no result. Name source: behaviour (docs/naming.md, m7-card-t9u). */
void Support_leave(void) {
    u8 *step = &Support_step;
    u8 current = *step; /* u8 on purpose: u32 or s32 here differ by 9-17 lines (184 -> 164 / 180 B, formlint) */

    switch (current) {
    case 0:
        Moji_start_slot_message(0, SUPPORT_TEXT, 0x1C);
        *step += 1;
        break;
    case 1:
        if (D_80098A58 >= 0) {
            *step = current + 1;
        }
        break;
    case 2:
        Support_screen_result = 1;
        break;
    }
    Support_draw_frame();
}

extern u8 Support_pending_screen_result;

/* When D_80098A58 is not negative (as an s32), sets the halfword Support_screen_result to the byte Support_pending_screen_result
 * sign-extended. Always calls Support_draw_frame() afterwards. */
/* Screen handler 6: once the text state D_80098A58 is not negative, the screen result Support_screen_result takes the signed byte
 * Support_pending_screen_result; then the draw. Which step selects handler 6 and writes Support_pending_screen_result is not traced. */
void Support_wait_text_set_result(void) {
    if (D_80098A58 >= 0) {
        Support_screen_result = (s8) Support_pending_screen_result; /* the (s8) is needed: without it 6 lines differ (72 -> 60 B, formlint) */
    }
    Support_draw_frame();
}

/* The SUPPORT screen's draw, the tail of its steps (Support_main_menu_step, Support_wait_text_set_result): runs the four primitive builders, then links
 * the current buffer of the big ordering table Main_ordering_tables (scratchpad byte 0 selects it: only ever 0 or 1, so the head and tail stay
 * inside the two 0x1000-word tables, include/support.h) into entry 4 of the display buffer's
 * table, as main's Game_step_frame does. */
/* Native fixture: src/pc/functest/support_Support_draw_frame.c. */
void Support_draw_frame(void) {
    u32 buffer_index;
    GameDB *display;

    Support_call_handler_a();
    Support_call_handler_b();
    Support_draw_view();
    Support_draw_models();
    buffer_index = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0));
    display = PS1_P(GameDB, D_80098934);
    addPrims(&display->ot[4], (Main_ordering_tables + buffer_index * 0x1000 + 0x1000) - 1,
             Main_ordering_tables + buffer_index * 0x1000);
}

/* Calls Scene_view_draw with the address of the state block + 0xC (the four words at Support_view_focus_x) and
 * the words Support_view_distance, Support_view_yaw and Support_view_pitch. */
void Support_draw_view(void) {
    Scene_view_draw((s32 *)(Support_state_block + 0xC), /* PS1-layout: the camera focus, the four words at Support_view_focus_x, viewed from the state block that holds them */
                  Support_view_distance, Support_view_yaw, Support_view_pitch);
}

/* The last of the four routines of the SUPPORT draw (Support_draw_frame): hands each of the two command buffers (SUPPORT_CMD_A, SUPPORT_CMD_B) to main's Model_draw_jointed, which draws a
 * jointed model record; so the two buffers are model records, not only the command words their first words look like (assumed, not traced further). No arguments, no result. */
void Support_draw_models(void) {
    Model_draw_jointed(MEMMAP_PTR(SUPPORT_CMD_A));
    Model_draw_jointed(MEMMAP_PTR(SUPPORT_CMD_B));
}

extern u32 Support_model_a_handlers[];

/* Calls the handler the table Support_model_a_handlers gives for the byte at +8 of the first command buffer (SUPPORT_CMD_A; the byte is the low byte of the word Support_model_a_step), with the buffer's
 * address as its one argument. It is the first of the four routines the screen's draw (Support_draw_frame) runs every frame. Name source: behaviour. */
void Support_call_handler_a(void) {
    PS1_FN(SupCmdFn, Support_model_a_handlers[*(u8 *)&Support_model_a_step])(MEMMAP_PTR(SUPPORT_CMD_A)); /* PS1-layout: the low byte of the word Support_model_a_step */
}

void Table_lookup_entry_stage(u8 *, u8 *);

/* Handler 0 of Support_model_a_handlers (the table read in the split's data; Support_call_handler_a runs it with SUPPORT_CMD_A): sets up the record: both positions (halfword XYZ at +0x14 and +0x2C) and their 16.16 copies (-0x30, -0x48, 0x22), the three halfwords at 0x54..0x58 (0, -0x150, 0),
 * the words 0x158 and 0x15C, calls Table_lookup_entry_stage (with a null second argument) and Actor_anim_select_yaw_pose (arguments 1 and 0), then counts the step byte up. */
void Support_model_a_init(void *ptr) {
    SupCmd *rec = ptr;

    rec->secondary_pos_x = -0x30;
    rec->pos_x = -0x30;
    rec->secondary_pos_y = -0x48;
    rec->pos_y = -0x48;
    rec->secondary_pos_z = 0x22;
    rec->pos_z = 0x22;
    rec->rotation_z = 0;
    rec->rotation_x = 0;
    rec->rotation_y = -0x150;
    rec->fixed_pos_x = rec->secondary_fixed_pos_x = (u32)(s32)rec->pos_x << 16;
    rec->fixed_pos_y = rec->secondary_fixed_pos_y = (u32)(s32)rec->pos_y << 16;
    rec->fixed_pos_z = rec->secondary_fixed_pos_z = (u32)(s32)rec->pos_z << 16;
    Table_lookup_entry_stage((u8 *)rec, 0);
    rec->scale_xy = 0x02000200;
    rec->scale_z_colour = 0x42100200;
    Actor_anim_select_yaw_pose((u8 *)rec, 1, 0);
    rec->step += 1;
}

/* Handler 1 of Support_model_a_handlers: the first model's per-frame animation tick (main's Actor_anim_tick_b). */
void Support_model_a_animate(void *rec) {
    Actor_anim_tick_b(rec);
}

/* Support_model_a_handlers selects this empty callback in slot 2, after the init and animate entries. */
void Support_model_a_idle(void *rec) {}

extern u32 Support_model_b_handlers[];

/* Like Support_call_handler_a (the second of the draw's four routines), for the second command buffer: calls the handler the table Support_model_b_handlers gives for the byte Support_model_b_step (the buffer's +8), with SUPPORT_CMD_B as its argument. */
void Support_call_handler_b(void) {
    PS1_FN(SupCmdFn, Support_model_b_handlers[*(u8 *)&Support_model_b_step])(MEMMAP_PTR(SUPPORT_CMD_B)); /* PS1-layout: the low byte of the word Support_model_b_step */
}


/* Sets the move record m: pos.x and pos2.x to 0x40, pos.z and pos2.z to 0x60, pos.y and pos2.y to
 * 0, rot.x, rot.y and rot.z to 0, and the fix and fix2 words of each axis to the matching
 * pos.x/y/z << 16. Then calls Table_lookup_entry_stage(ptr, 0), stores 0x02000200 into f158 and 0x42100200
 * into the word at f15C, calls Actor_anim_select_yaw_pose(ptr, 0, 0), adds 1 to the byte step and sets
 * Support_model_b_anim_request to 0. */
/* Handler 0 of Support_model_b_handlers: initializes the second SUPPORT model record, dispatched by Support_call_handler_b.
 * SupCmd is the existing command-record layout also used by Support_model_a_init;
 * its f158/f15C are whole words, with no overlapping halfword view here.
 * Support_model_b_anim_request is the following handler's timer; the model's identity is unknown. */
void Support_model_b_init(void *record) {
    SupCmd *cmd = record;
    s32 fix_y;
    s32 fix_x;
    s32 fix_z;

    cmd->pos_x = 0x40;
    cmd->secondary_pos_x = 0x40;
    cmd->pos_y = 0;
    cmd->secondary_pos_z = 0x60;
    cmd->pos_z = 0x60;
    cmd->secondary_pos_y = 0;
    cmd->rotation_y = 0;
    cmd->rotation_z = 0;
    cmd->rotation_x = 0;
    fix_x = (u32)(s32)cmd->pos_x << 0x10;
    cmd->secondary_fixed_pos_x = fix_x;
    cmd->fixed_pos_x = fix_x;
    fix_y = (u32)(s32)cmd->pos_y << 0x10;
    cmd->secondary_fixed_pos_y = fix_y;
    cmd->fixed_pos_y = fix_y;
    fix_z = (u32)(s32)cmd->pos_z << 0x10;
    cmd->secondary_fixed_pos_z = fix_z;
    cmd->fixed_pos_z = fix_z;
    Table_lookup_entry_stage(record, 0);
    cmd->scale_xy = 0x02000200;
    cmd->scale_z_colour = 0x42100200;
    Actor_anim_select_yaw_pose(record, 0, 0);
    cmd->step = cmd->step + 1;
    Support_model_b_anim_request = 0;
}

/* Handler 1 of Support_model_b_handlers: a pending animation request Support_model_b_anim_request (8, set by the
 * steps of Roll's talk, menus and weapon screens) selects that animation (Actor_anim_select_yaw_pose) and is cleared; otherwise the animation tick (Actor_anim_tick_b). */
void Support_model_b_animate(void *rec) {
    s16 *anim_request;

    anim_request = &Support_model_b_anim_request;
    if (*anim_request != 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, *anim_request, 0);
        *anim_request = 0;
        return;
    }
    Actor_anim_tick_b(rec);
}

/* Support_model_b_handlers selects this empty callback in slot 2, after the init and animate entries. */
void Support_model_b_idle(void *rec) {}

extern s16 Support_view_or_scroll_frames[]; /* an array on purpose: Support_roll_change_weapon_cursor reaches Support_weapon_list_dir (+0x88) from its address, and the compiler then keeps that address in a register */
extern s32 Support_view_focus_y;
extern s32 Support_view_focus_z;
extern s32 Support_view_start_focus_x;
extern s32 Support_view_start_focus_y;
extern s32 Support_view_start_focus_z;
extern s32 Support_view_start_distance;
extern s32 Support_view_start_yaw;
extern s32 Support_view_start_pitch;
extern s32 Support_view_target_focus_x;
extern s32 Support_view_target_focus_y;
extern s32 Support_view_target_focus_z;
extern s32 Support_view_target_distance;
extern s32 Support_view_target_yaw;
extern s32 Support_view_target_pitch;
extern s16 Support_model_b_pos_x;
extern s16 Support_model_b_pos_y;
extern s16 Support_model_b_pos_z;

/* The old live camera words (the four words at Support_view_focus_x: the position and one more) are kept at Support_view_start_focus_x as the start of a move: word by word, ascending. (A macro: it is not a function of the
 * original, and the words are reached through the state block's array, since D_801DC220 and D_801DC23C have no symbol of their own.) */
typedef struct {
    s32 w[4];
} Support_quad;
PS1_LAYOUT(Support_quad, 0x10);
#define Support_move_copy() (*(Support_quad *)(Support_state_block + 0x28) = *(Support_quad *)(Support_state_block + 0xC)) /* PS1-layout: Support_view_start_focus_x := Support_view_focus_x */

/* The SUPPORT screen's third step (named Support_roll_talk_step since m7-swfix16: it is the "Talk to Roll" branch of the support car menu, seen on screen in the PC build with pc_game --support-at, docs/pc-card-t9.md T9r; step 2 starts Roll's talk): a state machine
 * on the step byte Support_step (twelve steps, 8 and every step from 12 up count the byte up). The screen interpolates a camera between two sets of six words (from Support_view_start_focus_x.. / Support_view_start_distance..
 * to the live Support_view_focus_x.. / Support_view_distance.., Support_interpolate_view, Support_view_or_scroll_frames counting 16 frames down). Step 0 and step 9 start a 16-frame move (the old live words copied to Support_view_start_focus_x..,
 * the targets set: step 0 from the command buffer's halfwords Support_model_b_pos_x.. and the live words, step 9 to constants) and step 1, 10 run it (when the counter reaches 0 the step byte
 * counts up); step 2 starts the text at SUPPORT_TEXT (slot 0, entry 5) and the halfword Support_model_b_anim_request = 8; step 3 waits for the text state D_80098A58 (not negative) and takes 4 + it as the
 * next step; steps 4, 5, 6 call Support_roll_menu_talk, Support_roll_weapons_menu, Support_roll_item_menu; step 7 skips two steps when the stage word is 0xB13, else calls Support_roll_car_menu; step 11 puts the word 1 into the
 * state block's first word (the next screen handler). Then, whatever the step, Support_draw_frame (the draw) runs when the halfword Support_screen_result is not negative. No arguments, no result.
 * MATCHING (m7-swfix15): in steps 0 and 9 the step byte is counted up last with a post-increment (step 0 also writes the three copies before the Support_view_target_focus_x store, as
 * Support_roll_change_weapon does); step 7 and the default count the byte up through a pointer to it (the target builds its address in a register there). */
void Support_roll_talk_step(void) {
    switch (PS1_RAM_REF(u8, Support_step)) {
    case 0:
        Support_move_copy();
        Support_view_target_distance = 0x100;
        Support_view_or_scroll_frames[0] = 0x10;
        Support_view_start_distance = Support_view_distance;
        Support_view_start_yaw = Support_view_yaw;
        Support_view_start_pitch = Support_view_pitch;
        Support_view_target_focus_x = Support_model_b_pos_x;
        Support_view_target_yaw = Support_view_yaw;
        Support_view_target_pitch = Support_view_pitch;
        Support_view_target_focus_y = Support_model_b_pos_y - 0x76;
        Support_view_target_focus_z = Support_model_b_pos_z;
        PS1_RAM_REF(u8, Support_step)++;
        break;
    case 2:
        Moji_start_slot_message(0, SUPPORT_TEXT, 5);
        Support_model_b_anim_request = 8;
        PS1_RAM_REF(u8, Support_step) += 1;
        break;
    case 3:
        if (D_80098A58 >= 0) {
            PS1_RAM_REF(u8, Support_step) = D_80098A58 + 4;
        }
        break;
    case 4:
        Support_roll_menu_talk();
        break;
    case 5:
        Support_roll_weapons_menu();
        break;
    case 6:
        Support_roll_item_menu();
        break;
    case 7:
        if (Game_stage == STAGE_AREA(STAGE_CLOZER_RUINS, 11)) {
            u8 *step = &PS1_RAM_REF(u8, Support_step);
            *step += 2;
        } else {
            Support_roll_car_menu();
        }
        break;
    default:
        {
            u8 *step = &PS1_RAM_REF(u8, Support_step);
            *step += 1;
        }
        break;
    case 9:
        Support_move_copy();
        Support_view_target_focus_x = 0x40;
        Support_view_target_focus_y = -0x96;
        Support_view_target_distance = 0x180;
        Support_view_target_pitch = 0x80;
        Support_view_or_scroll_frames[0] = 0x10;
        Support_view_target_focus_z = 0;
        Support_view_target_yaw = 0;
        Support_view_start_distance = Support_view_distance;
        Support_view_start_yaw = Support_view_yaw;
        Support_view_start_pitch = Support_view_pitch;
        PS1_RAM_REF(u8, Support_step)++;
        break;
    case 1:
    case 10:
        Support_view_or_scroll_frames[0] -= 1;
        if (Support_view_or_scroll_frames[0] == 0) {
            PS1_RAM_REF(u8, Support_step) += 1;
        }
        Support_interpolate_view();
        break;
    case 11:
        *(s32 *)Support_state_block = 1; /* PS1-layout: the index and the step bytes as one word */
        break;
    }
    if (Support_screen_result >= 0) {
        Support_draw_frame();
    }
}

/* With t = the halfword Support_view_or_scroll_frames[0] and u = 0x10 - t, sets each of the six words Support_view_focus_x,
 * Support_view_focus_y, Support_view_focus_z, Support_view_distance, Support_view_yaw and Support_view_pitch to (A * t + B * u) >> 4, where A
 * is the matching word of Support_view_start_focus_x, Support_view_start_focus_y, Support_view_start_focus_z, Support_view_start_distance, Support_view_start_yaw, Support_view_start_pitch
 * and B the matching word of Support_view_target_focus_x, Support_view_target_focus_y, Support_view_target_focus_z, Support_view_target_distance, Support_view_target_yaw,
 * Support_view_target_pitch. */
/* The camera move's frame: blends the six live view words from the move's start (weight t, the counter) to its target. */
void Support_interpolate_view(void) {
    s32 u;

    u = 0x10 - Support_view_or_scroll_frames[0];
    Support_view_focus_x = (s32) ((Support_view_start_focus_x * Support_view_or_scroll_frames[0]) + (Support_view_target_focus_x * u)) >> 4;
    Support_view_focus_y = (s32) ((Support_view_start_focus_y * Support_view_or_scroll_frames[0]) + (Support_view_target_focus_y * u)) >> 4;
    Support_view_focus_z = (s32) ((Support_view_start_focus_z * Support_view_or_scroll_frames[0]) + (Support_view_target_focus_z * u)) >> 4;
    Support_view_distance = (s32) ((Support_view_start_distance * Support_view_or_scroll_frames[0]) + (Support_view_target_distance * u)) >> 4;
    Support_view_yaw = (s32) ((Support_view_start_yaw * Support_view_or_scroll_frames[0]) + (Support_view_target_yaw * u)) >> 4;
    Support_view_pitch = (s32) ((Support_view_start_pitch * Support_view_or_scroll_frames[0]) + (Support_view_target_pitch * u)) >> 4;
}

extern u8 Support_view_row_focus_x[], Support_view_row_focus_y[], Support_view_row_focus_z[], Support_view_row_distance[], Support_view_row_yaw[], Support_view_row_pitch[];

/* Starts a 16-frame camera move to the row `row` of the table of six halfwords at Support_view_row_focus_x: the live words Support_view_focus_x.. are copied to Support_view_start_focus_x.. and Support_view_distance.. to Support_view_start_distance.., the row sets
 * Support_view_target_focus_x, Support_view_target_focus_y, Support_view_target_focus_z, Support_view_target_distance, Support_view_target_yaw and Support_view_target_pitch, and the halfword Support_view_or_scroll_frames is set to 16. Matching form: the copy and the three Support_view_distance.. reads all go through the state block Support_state_block
 * (the same object): with Support_view_distance.. read as separate globals the compiler hoists those reads above the copy and the output differs by 20 lines. The table's six columns are six u8 symbols indexed with the row size 0xC. */
/* Starts a 16-frame camera move to row `row` of the view table (see below). */
void Support_start_view_move(s32 row) {
    Support_quad *src = (Support_quad *)(Support_state_block + 0xC); /* PS1-layout: the four words from Support_view_focus_x */
    Support_quad *dst = (Support_quad *)(Support_state_block + 0x28); /* PS1-layout: Support_view_start_focus_x */

    *dst = *src;
    Support_view_start_distance = *(s32 *)(Support_state_block + 0x1C); /* PS1-layout: Support_view_distance */
    Support_view_start_yaw = *(s32 *)(Support_state_block + 0x20); /* PS1-layout: Support_view_yaw */
    Support_view_start_pitch = *(s32 *)(Support_state_block + 0x24); /* PS1-layout: Support_view_pitch */
    Support_view_target_focus_x = *(s16 *)(Support_view_row_focus_x + row * 0xC);
    Support_view_target_focus_y = *(s16 *)(Support_view_row_focus_y + row * 0xC);
    Support_view_target_focus_z = *(s16 *)(Support_view_row_focus_z + row * 0xC);
    Support_view_target_distance = *(s16 *)(Support_view_row_distance + row * 0xC);
    Support_view_target_yaw = *(s16 *)(Support_view_row_yaw + row * 0xC);
    Support_view_target_pitch = *(s16 *)(Support_view_row_pitch + row * 0xC);
    Support_view_or_scroll_frames[0] = 0x10;
}

extern u8 Support_sub_step; /* the sub-step byte (state block + 2): Roll's menu choices and Data's talk (Support_data_save_step) switch on it */
extern u8 Support_sub_step_2; /* the second sub-step byte of the Roll menu's choices (state block + 3): Change Weapon's and Item Development's */

/* The "Talk" choice of Roll's menu in the support car screen (seen on screen in the PC build with pc_game --support-at: the first press on Roll's menu lands here and her talk text appears; docs/pc-card-t9.md T9r, T9t).
 * Support_roll_talk_step calls it as its step 4 (the menu result 0 selects step 4, 5, 6 ...), once per frame, with no arguments and no result. A small state machine on the sub-step byte Support_sub_step: sub-step 0 starts
 * Roll's talk (the text at SUPPORT_TEXT, entry 10, in message slot 0) and sets the halfword Support_model_b_anim_request to 8, then counts up; sub-step 1 waits until the text state D_80098A58 is not negative (the text is over)
 * and counts up; sub-step 2 counts up; sub-step 3 puts the word 0x203 into the state block's first word (index 2, step 3: back to Roll's menu). */
void Support_roll_menu_talk(void) {
    u8 *sub_step = &PS1_RAM_REF(u8, Support_sub_step);
    u8 current = *sub_step; /* u8 on purpose: u32 or s32 here differ by 10-16 lines (196 -> 176 / 192 B, formlint) */

    switch (current) {
    case 0:
        Moji_start_slot_message(0, SUPPORT_TEXT, 10);
        Support_model_b_anim_request = 8;
        *sub_step += 1;
        break;
    case 1:
        if (D_80098A58 >= 0) {
    case 2:
            *sub_step = current + 1;
        }
        break;
    case 3:
        *(s32 *)Support_state_block = 0x203; /* PS1-layout: the index and the step bytes as one word */
        break;
    }
}

/* The "Special Weapons" choice of Roll's menu (step 5 of Support_roll_talk_step): a state machine on the sub-step byte Support_sub_step. Sub-step 0 starts two texts at SUPPORT_TEXT (slot 0, entry 0xF, her line, and slot 1,
 * entry 0x10, the menu "Change Weapon / Enhance Weapon / Never Mind" seen on screen in the PC build) and sets the halfword Support_model_b_anim_request to 8; sub-step 1 waits until the text state D_80098A58 is not
 * negative (the menu's result 0, 1 or 2) and takes 2 + it as the next sub-step: 2 runs Support_roll_change_weapon ("Change Weapon"), 3 runs Support_roll_enhance_weapon ("Enhance Weapon"), 4 puts the word 0x203 into the state block's
 * first word (back to Roll's menu: "Never Mind"). No arguments, no result. Name source: behaviour (docs/naming.md, m7-card-t9u). */
void Support_roll_weapons_menu(void) {
    switch (PS1_RAM_REF(u8, Support_sub_step)) {
    case 0:
        Moji_start_slot_message(0, SUPPORT_TEXT, 0xF);
        Moji_start_slot_message(1, SUPPORT_TEXT, 0x10);
        Support_model_b_anim_request = 8;
        PS1_RAM_REF(u8, Support_sub_step) += 1;
        break;
    case 1:
        if (D_80098A58 >= 0) {
            PS1_RAM_REF(u8, Support_sub_step) = D_80098A58 + 2;
        }
        break;
    case 2:
        Support_roll_change_weapon();
        break;
    case 3:
        Support_roll_enhance_weapon();
        break;
    case 4:
        *(s32 *)Support_state_block = 0x203; /* PS1-layout: the index and the step bytes as one word */
        break;
    }
}

extern s16 Support_weapon_panel_x, Support_weapon_panel_y, Support_selected_weapon_rot_x, Support_selected_weapon_rot_y, Support_selected_weapon_rot_z, Support_list_answer; /* Support_list_answer: the weapon screens' answer halfword (0 browsing; the cursors set 1 on a taken weapon, 2 on pad mask 0x1000 (back); Support_roll_enhance_choice 1 short of Zenny, 3 paid) */
extern s32 Support_weapon_list_scale_x, Support_weapon_list_scale_y, Support_weapon_list_scale_z, Support_selected_weapon_scale_x, Support_selected_weapon_scale_y, Support_selected_weapon_scale_z;

/* The "Change Weapon" choice of Roll's "Special Weapons" menu (Support_roll_weapons_menu's sub-step 2, run every frame): a state
 * machine on the second sub-step byte Support_sub_step_2 (ten steps; any other value does nothing). The screen's camera is interpolated between two sets of six words as in Support_roll_talk_step (Support_interpolate_view,
 * Support_view_or_scroll_frames counting 16 frames down, the command buffer SUPPORT_CMD_B's halfword +0x56 moving 0x24 a frame): step 0 and step 7 start a move (the live words Support_view_focus_x.. copied to Support_view_start_focus_x.., the targets set:
 * step 0 to Support_model_b_pos_x - 0x40 and the camera's own words with 0xE0, step 7 to Support_model_b_pos_x with 0x100), steps 1 and 8 run it (the byte counts up when the counter is 0; the +0x56 halfword moves by +0x24 in
 * step 1 and -0x24 in step 8); step 2 sets up a scroll (the halfwords Support_weapon_panel_x = -0xD0, Support_weapon_panel_y = 8, the words Support_weapon_list_scale_x.. Support_selected_weapon_scale_z, three more halfwords cleared), calls Support_build_weapon_list
 * and starts the 16-frame count; step 3 advances the scroll (+0x100 on two words, +0xD on the halfword Support_weapon_panel_x) and, once that halfword is not negative, counts the byte up and starts the text
 * at SUPPORT_TEXT (slot 0, entry 0x64) with Support_model_b_anim_request = 8 and Support_list_answer = 0, and calls Support_weapon_list_frame every frame; step 4 calls Support_weapon_list_frame too and, while the CD is idle (Cd_is_busy), takes
 * Support_list_answer: 1 makes the byte 6, 2 makes it 7, anything else runs Support_roll_change_weapon_cursor; step 6 calls Support_weapon_list_frame and falls into step 5 (the byte counts up) when the text state D_80098A58 is not negative; step 9 puts
 * the word 0x503 into the state block's first word (index 3, step 5: back to the weapons menu). No arguments, no result. Named Support_roll_change_weapon since m7-swfix16 (the "Change Weapon" choice, from the menu text and the sub-step table of Support_roll_weapons_menu;
 * a run goes through steps 0..2 and stops at Support_build_weapon_list). MATCHING (m7-swfix15): in steps 0 and 7 the three copies come before the
 * Support_view_target_focus_x store and the step byte is counted up last, as a post-increment (the original's two tails then schedule alike and share their code); step 3 adds to Support_weapon_list_scale_x through a
 * pointer (the target keeps its address in a register); step 4's choice is a switch whose case 0 joins the default (the target's compare tree tests "< 2"). */
void Support_roll_change_weapon(void) {
    SupCmd *cmd_b = MEMMAP_PTR(SUPPORT_CMD_B);

    switch (PS1_RAM_REF(u8, Support_sub_step_2)) {
    case 0:
        Support_move_copy();
        Support_view_target_distance = 0xE0;
        Support_view_or_scroll_frames[0] = 0x10;
        Support_view_start_distance = Support_view_distance;
        Support_view_start_yaw = Support_view_yaw;
        Support_view_start_pitch = Support_view_pitch;
        Support_view_target_focus_x = Support_model_b_pos_x - 0x40;
        Support_view_target_yaw = Support_view_yaw;
        Support_view_target_pitch = Support_view_pitch;
        Support_view_target_focus_y = Support_model_b_pos_y - 0x76;
        Support_view_target_focus_z = Support_model_b_pos_z;
        PS1_RAM_REF(u8, Support_sub_step_2)++;
        break;
    case 1:
        Support_view_or_scroll_frames[0] -= 1;
        if (Support_view_or_scroll_frames[0] == 0) {
            PS1_RAM_REF(u8, Support_sub_step_2) += 1;
        }
        Support_interpolate_view();
        cmd_b->rotation_y += 0x24;
        break;
    case 2:
        Support_weapon_panel_x = -0xD0;
        Support_weapon_panel_y = 8;
        Support_weapon_list_scale_y = 0x1000;
        Support_weapon_list_scale_x = 0;
        Support_weapon_list_scale_z = 0;
        Support_selected_weapon_scale_x = 0x100;
        Support_selected_weapon_scale_y = 0x100;
        Support_selected_weapon_scale_z = 0x100;
        Support_selected_weapon_rot_z = 0;
        Support_selected_weapon_rot_y = 0;
        Support_selected_weapon_rot_x = 0;
        Support_build_weapon_list();
        Support_view_or_scroll_frames[0] = 0x10;
        PS1_RAM_REF(u8, Support_sub_step_2) += 1;
        break;
    case 3:
        {
            s32 *scroll = &Support_weapon_list_scale_x;
            *scroll += 0x100;
        }
        Support_weapon_list_scale_z += 0x100;
        Support_weapon_panel_x += 0xD;
        if (Support_weapon_panel_x >= 0) {
            PS1_RAM_REF(u8, Support_sub_step_2) += 1;
            Moji_start_slot_message(0, SUPPORT_TEXT, 0x64);
            Support_model_b_anim_request = 8;
            Support_list_answer = 0;
        }
        Support_weapon_list_frame();
        break;
    case 4:
        if (Cd_is_busy() == 0) {
            switch (Support_list_answer) {
            case 0:
            default:
                Support_roll_change_weapon_cursor();
                break;
            case 1:
                PS1_RAM_REF(u8, Support_sub_step_2) = 6;
                break;
            case 2:
                PS1_RAM_REF(u8, Support_sub_step_2) = 7;
                break;
            }
        }
        Support_weapon_list_frame();
        break;
    case 6:
        Support_weapon_list_frame();
        if (D_80098A58 < 0) {
            break;
        }
        /* fall through */
    case 5: {
        u8 *step = &PS1_RAM_REF(u8, Support_sub_step_2);
        *step += 1;
    } break;
    case 7:
        Support_move_copy();
        Support_view_target_distance = 0x100;
        Support_view_or_scroll_frames[0] = 0x10;
        Support_view_start_distance = Support_view_distance;
        Support_view_start_yaw = Support_view_yaw;
        Support_view_start_pitch = Support_view_pitch;
        Support_view_target_focus_x = Support_model_b_pos_x;
        Support_view_target_yaw = Support_view_yaw;
        Support_view_target_pitch = Support_view_pitch;
        Support_view_target_focus_y = Support_model_b_pos_y - 0x76;
        Support_view_target_focus_z = Support_model_b_pos_z;
        PS1_RAM_REF(u8, Support_sub_step_2)++;
        break;
    case 8:
        Support_view_or_scroll_frames[0] -= 1;
        if (Support_view_or_scroll_frames[0] == 0) {
            PS1_RAM_REF(u8, Support_sub_step_2) += 1;
        }
        Support_interpolate_view();
        cmd_b->rotation_y -= 0x24;
        break;
    case 9:
        *(s32 *)Support_state_block = 0x503; /* PS1-layout: the index and the step bytes as one word */
        break;
    }
}

typedef struct {
    u8 b[8];
} SupBytes8;
PS1_LAYOUT(SupBytes8, 8);
/* One of the forty records at SUPPORT_WORK_FIRST (PS1-layout, partial, 0x50 bytes; Support_build_weapon_list fills them) */
typedef struct {
    u8 b0, b1, b2, b3;
    u8 pad4[4];
    union {
        u32 word;
        u8 step;
    } w8; /* cleared as a word, then the low byte counts up */
    u8 padC[0x18 - 0xC];
    s32 w18, w1C, w20, w24, w28;
    u8 pad2C[0x38 - 0x2C];
    SupBytes8 copy; /* 0x38: eight bytes of the table Support_weapon_list_templates */
    u32 w40;
    u8 pad44[0x50 - 0x44];
} SupWorkRec;
PS1_LAYOUT(SupWorkRec, 0x50);
extern SupBytes8 Support_weapon_list_templates[];
extern u16 Support_weapon_list_lookup_keys[][4];
extern u16 Support_weapon_list_weapon_ids_minus_13[], Support_weapon_list_position_by_slot[];
extern s8 D_800B5322[];
extern s16 Support_weapon_list_dir; /* the list cursor's move this frame: -1 up, +1 down, 0 none (the two weapon cursors) */
extern u32 Support_menu_selection; /* the selection word of two of Roll's menus: the weapon list's cursor position (wraps 0..12; Support_build_weapon_list sets it from Support_weapon_list_position_by_slot at the player slot, the weapon cursors move it, the weapon steps read it) and Support_roll_car_menu's destination answer (0..8, its low byte of D_80098A58; sub-step 2 switches on it) */

/* Builds forty weapon records for Change Weapon and Enhance Weapon, using scene
 * flags to choose icons. Clears the scroll state and selects the current weapon. Run by the set-up steps of
 * Support_roll_change_weapon and Support_roll_enhance_weapon. */
/* FAKEMATCH(parked-const, carry-temp, F1, edited body): park scale (2026-11-01), carry selection across the resets (2026-11-02), and wrap the scroll-count reset to retain store order (2026-11-18). */
void Support_build_weapon_list(void) {
    SupWorkRec *records = MEMMAP_PTR(SUPPORT_WORK_FIRST);
    s32 index;
    s32 scale;
    u32 selection;

    for (index = 0; index < 40; index++) {
        SupWorkRec *rec = &records[index];
        scale = 0x200;

        rec->b0 = 7;
        rec->b1 = 0xE0;
        rec->b2 = 0x11;
        rec->b3 = Support_weapon_list_lookup_keys[index][0];
        if ((u32)(index - 13) < 13u && Sce_flag_test(Support_weapon_list_weapon_ids_minus_13[index] + 0x4C0) == 0) {
            rec->b3 = 5;
        } else {
            rec->b3 = Support_weapon_list_lookup_keys[index][0];
        }
        rec->w8.word = 0;
        rec->copy = Support_weapon_list_templates[index];
        rec->w40 = 0x808080;
        rec->w18 = 0x200;
        rec->w1C = 0;
        rec->w20 = 0x200;
        rec->w24 = 0;
        rec->w28 = scale;
        Table_lookup_entry_support(rec, &rec->b3);
        rec->w8.step += 1;
    }
    selection = Support_weapon_list_position_by_slot[D_800B5322[0]];
    do { Support_view_or_scroll_frames[0] = 0; } while (0);
    Support_weapon_list_dir = 0;
    Support_menu_selection = selection;
}

/* The weapon list's per-frame call: runs Support_draw_weapon_list (the list's record update and draw), no arguments, no result.
 * Support_roll_change_weapon calls it in its list steps and Support_roll_enhance_weapon in its step 3;
 * Support_weapon_list_frame_2 has the same body. */
void Support_weapon_list_frame(void) {
    Support_draw_weapon_list();
}

/* Empty: the body does nothing. */
void func_801D9524(void) {}

extern u16 Pad_state_port1_now, Pad_state_port1_edge;
extern u16 Support_weapon_list_text_entries[];
extern u16 Support_weapon_list_weapon_ids[];
extern s8 D_800B55FE;
extern u8 D_800B55FF;
extern u8 D_800B5320;

/* The weapon list's cursor for "Change Weapon": Support_roll_change_weapon's step 4 runs it while the CD is idle and Support_list_answer is
 * 0 (or any value but 1 and 2). Pad Pad_state_port1_now up/down moves Support_menu_selection (wrapping 0..12) through Support_weapon_list_dir and the
 * scroll counter Support_view_or_scroll_frames; on an owned weapon a move restarts its text line, pad Pad_state_port1_edge mask 0x1000 answers 2 (back), mask 0x4008
 * takes the weapon (answer 1, the player's weapon byte D_800B5322, Player_refill_selected_weapon and the equip calls). Name: behaviour. */
void Support_roll_change_weapon_cursor(void) {
    u16 *weapon_ptr; /* the locals' types and order are the ones that match (permuter) */
    int pad;
    u32 position;

    if (Support_view_or_scroll_frames[0] == 0) {
        pad = Pad_state_port1_now;
        if (pad & 0x10) {
            Support_weapon_list_dir = -1;
        }
        if (pad & 0x40) {
            Support_weapon_list_dir = 1;
        }
        Support_menu_selection += PS1_RAM_REF(s16, Support_view_or_scroll_frames[0x44]); /* PS1-layout: Support_weapon_list_dir */
        if ((s32)Support_menu_selection >= 13) {
            Support_menu_selection = 0;
        }
        if ((s32)Support_menu_selection < 0) {
            Support_menu_selection = 12;
        }
        if (Sce_flag_test(Support_weapon_list_weapon_ids[Support_menu_selection] + 0x4C0) == 0) {
            Support_view_or_scroll_frames[0] = PS1_RAM_REF(s16, Support_view_or_scroll_frames[0x44]) * 16;
        } else {
            if (PS1_RAM_REF(s16, Support_view_or_scroll_frames[0x44]) != 0) {
                Support_view_or_scroll_frames[0] = PS1_RAM_REF(s16, Support_view_or_scroll_frames[0x44]) * 16;
                PS1_RAM_REF(s16, Support_view_or_scroll_frames[0x44]) = 0;
                Moji_stop_slot(0);
                Moji_start_slot_message(0, SUPPORT_TEXT, (u8)Support_weapon_list_text_entries[Support_menu_selection]);
                Support_selected_weapon_rot_z = 0;
                Support_selected_weapon_rot_y = 0;
                Support_selected_weapon_rot_x = 0;
            }
            if (Pad_state_port1_edge & 0x1000) {
                Support_list_answer = 2;
                Moji_stop_slot(0);
            }
            if (Pad_state_port1_edge & 0x4008) {
                Moji_stop_slot(0);
                Moji_start_slot_message(0, SUPPORT_TEXT, 0x65);
                Sound_queue_command(0x88, 0, 0);
                Support_model_b_anim_request = 8;
                position = Support_menu_selection;
                weapon_ptr = &Support_weapon_list_weapon_ids[position];
                Support_list_answer = 1;
                D_800B5322[0] = *weapon_ptr;
                Player_refill_selected_weapon();
                if (D_800B55FE > 0) {
                    Pool_apply_flags(8, 0x80);
                    D_800B5320 = D_800B5322[0];
                    if ((s8)D_800B5320 > 0) {
                        D_800B55FF = 1;
                    } else {
                        D_800B55FF = 0;
                    }
                    Stage_sync_player_sounds();
                }
            }
        }
    }
}

extern u16 D_8008D8EC[];
extern u8 D_800B56A4[];

/* The weapon list's cursor for "Enhance Weapon": Support_roll_enhance_weapon's step 4 runs it every frame (the twin of
 * Support_roll_change_weapon_cursor). The same up/down move of Support_menu_selection; on an owned weapon a move calls
 * Moji_set_text_param with the position (the whole word, as the original) and text 0x83; mask 0x1000 answers 2 and steps Support_sub_step_2,
 * mask 0x4008 passes one halfword of D_8008D8EC (row by position, column by the weapon's byte in D_800B56A4) times ten to Moji_set_price, starts
 * text 0x99 and answers 1. The first half reaches the position through the state block's address (+0x56 of Support_view_or_scroll_frames), as the original. */
void Support_roll_enhance_weapon_cursor(void) {
    int pad;
    u32 position;

    if (Support_view_or_scroll_frames[0] == 0) {
        pad = Pad_state_port1_now;
        if (pad & 0x10) {
            PS1_RAM_REF(s16, Support_weapon_list_dir) = -1;
        }
        if (pad & 0x40) {
            PS1_RAM_REF(s16, Support_weapon_list_dir) = 1;
        }
        *(u32 *)((u8 *)Support_view_or_scroll_frames + 0x56) += Support_view_or_scroll_frames[0x44]; /* PS1-layout: Support_menu_selection and Support_weapon_list_dir from the state block's address */
        if ((s32)*(u32 *)((u8 *)Support_view_or_scroll_frames + 0x56) >= 13) {
            *(u32 *)((u8 *)Support_view_or_scroll_frames + 0x56) = 0;
        }
        if ((s32)*(u32 *)((u8 *)Support_view_or_scroll_frames + 0x56) < 0) {
            *(u32 *)((u8 *)Support_view_or_scroll_frames + 0x56) = 12;
        }
        if (Sce_flag_test(Support_weapon_list_weapon_ids[PS1_RAM_REF(u32, Support_menu_selection)] + 0x4C0) == 0) {
            Support_view_or_scroll_frames[0] = Support_view_or_scroll_frames[0x44] * 16;
        } else {
            if (Support_view_or_scroll_frames[0x44] != 0) {
                Support_view_or_scroll_frames[0] = Support_view_or_scroll_frames[0x44] * 16;
                Support_view_or_scroll_frames[0x44] = 0;
                Moji_stop_slot(0);
                Moji_set_text_param(*(s32 *)((u8 *)Support_view_or_scroll_frames + 0x56)); /* PS1-layout: the word at Support_menu_selection (0x56 on from Support_view_or_scroll_frames), passed whole */
                Moji_start_slot_message(0, SUPPORT_TEXT, 0x83);
                Support_selected_weapon_rot_z = 0;
                Support_selected_weapon_rot_y = 0;
                Support_selected_weapon_rot_x = 0;
            }
            if (Pad_state_port1_edge & 0x1000) {
                Support_list_answer = 2;
                Support_sub_step_2 += 1;
                Moji_stop_slot(0);
                Moji_stop_slot(1);
            }
            if (Pad_state_port1_edge & 0x4008) {
                Moji_stop_slot(0);
                position = PS1_RAM_REF(u32, Support_menu_selection);
                Moji_set_price(*PS1_P(u16, PS1_A(D_8008D8EC) + position * 40 + D_800B56A4[Support_weapon_list_weapon_ids[position] * 8] * 2) * 10); /* PS1-layout: the row of the table by position, the byte picked by the weapon, in halfwords */
                Moji_start_slot_message(0, SUPPORT_TEXT, 0x99);
                Support_model_b_anim_request = 8;
                Support_list_answer = 1;
            }
        }
    }
}

extern s16 Support_enhance_column, Support_enhance_choice_first_frame;
extern s32 Support_enhance_purchase_price;
extern u8 Support_enhance_column1_text[], Support_enhance_column4_text[];

/* The choice step of the "Enhance Weapon" screen (step 5 of Support_roll_enhance_weapon, run every frame): the column Support_enhance_column (0..4, wrapping) of the chosen weapon Support_menu_selection picks which part to enhance. While
 * Support_enhance_choice_first_frame is set (the first frame after the list) the cursor stays and the text of the column is started; otherwise the pad halfword Pad_state_port1_edge moves the column (bit 0x10 down by one, 0x40 up by one)
 * and the text is started when it moved. The price is ten times a halfword of the table D_8008D8EC (the row 5 * weapon + column, eight bytes a row, the byte of the table D_800B56A4 at weapon * 8 + column picks
 * the halfword in it). On a move the sound 0 plays, the price goes to Moji_set_price and the text entry for the column starts in slot 0 (0x99 for the column 0, the byte Support_enhance_column1_text[weapon] for 1, 0x9C for 2, 0x9D for 3,
 * the byte Support_enhance_column4_text[weapon] for 4). Pad bit 0x1000: Support_list_answer = 2, the step byte Support_sub_step_2 counts up and sound 0 plays. When the text state D_80098A58 has bit 0x20000 and a pad bit of 0x4008 is set: sound 0;
 * Game_zenny_cannot_pay(-price) says whether the Zenny fall short of the price: short (nonzero) starts the text entry 0x85 and Support_list_answer = 1; enough (zero) starts the entry 0x86, keeps the price in Support_enhance_purchase_price and
 * sets Support_list_answer = 3; in both cases Support_model_b_anim_request = 8. No arguments, no result. Named Support_roll_enhance_choice since m7-swfix16 (the choice step of Support_roll_enhance_weapon).
 * Matching: the price's offset is the table byte times 2 in a local (`off`), added after the row (column + 5 * weapon) << 3, and the column is read through `col`.
 * Measured in place: `* 8` for `<< 3`, 11 differing lines; `off` first in the sum, 6; no local, 19; the FUNCTIONAL form (Support_enhance_column read by name, `* 8`), 22.
 * Equivalence test (kept): src/pc/functest/support_Support_roll_enhance_choice.c. */
void Support_roll_enhance_choice(void) {
    s32 moved;
    u32 pad;
    s32 price;
    s32 off;
    s32 entry;
    s16 *col;
    u32 position;
    u16 *pad_ptr;
    u8 *step;

    moved = 0;
    if (Support_enhance_choice_first_frame != 0) {
        moved = 1;
    } else {
        pad = Pad_state_port1_edge;
        if (pad & 0x10) {
            moved = 1;
            Support_enhance_column = Support_enhance_column - 1;
        }
        if (pad & 0x40) {
            moved = 1;
            Support_enhance_column = Support_enhance_column + 1;
        }
        if (Support_enhance_column < 0) {
            Support_enhance_column = 4;
        }
        if (Support_enhance_column >= 5) {
            Support_enhance_column = 0;
        }
    }
    position = Support_menu_selection;
    col = &Support_enhance_column;
    off = D_800B56A4[Support_weapon_list_weapon_ids[position] * 8 + *col] * 2;
    price = *PS1_P(u16, PS1_A(D_8008D8EC) + ((*col + position * 5) << 3) + off) * 10;
    if (moved != 0) {
        Moji_stop_slot(0);
        switch (*col) {
        case 0:
        default:
            entry = 0x99;
            break;
        case 1:
            entry = Support_enhance_column1_text[Support_menu_selection];
            break;
        case 2:
            entry = 0x9C;
            break;
        case 3:
            entry = 0x9D;
            break;
        case 4:
            entry = Support_enhance_column4_text[Support_menu_selection];
            break;
        }
        Moji_set_price(price);
        Moji_start_slot_message(0, SUPPORT_TEXT, entry);
    }
    pad_ptr = &Pad_state_port1_edge;
    if (*pad_ptr & 0x1000) {
        step = &Support_sub_step_2;
        Support_list_answer = 2;
        *step += 1;
        Moji_stop_slot(0);
    }
    if ((D_80098A58 & 0x20000) && (*pad_ptr & 0x4008)) {
        Moji_stop_slot(0);
        if (Game_zenny_cannot_pay(-price) != 0) {
            Moji_start_slot_message(0, SUPPORT_TEXT, 0x85);
            Support_list_answer = 1;
        } else {
            Support_enhance_purchase_price = price;
            Moji_start_slot_message(0, SUPPORT_TEXT, 0x86);
            Support_list_answer = 3;
        }
        Support_model_b_anim_request = 8;
    }
}

extern s16 Support_enhance_column;
extern u8 D_800B56A4[];
extern u8 D_8008D7E8[], D_8008D7E9[];
extern u8 Support_weapon_list_tex_u[], Support_weapon_list_tex_v[];

/* The part of the SUPPORT state block (Support_state_block, PS1-layout, 0xA4 bytes) that the weapon list's draw reads. The original reaches these words as members of one block: the compiler then reloads them
 * after each store into a primitive (read as separate scalars it keeps the first load). The other routines of this file declare the words one by one (Support_sub_step, Support_view_or_scroll_frames, ...; same addresses). */
typedef struct {
    u8 pad00[2];
    u8 sub_step;             /* 0x02: Support_sub_step */
    u8 sub_step_2;             /* 0x03: Support_sub_step_2 */
    u8 pad04[6];
    s16 view_or_scroll_frames;            /* 0x0A: Support_view_or_scroll_frames[0] */
    u8 pad0C[0x60 - 0xC];
    u32 sel;            /* 0x60: Support_menu_selection */
    s16 x, y;           /* 0x64: Support_weapon_panel_x, Support_weapon_panel_y */
    s32 scale0[3];      /* 0x68: Support_weapon_list_scale_x */
    s32 pad74;
    s32 scale[3];       /* 0x78: Support_selected_weapon_scale_x */
    s32 pad84;
    s16 ax, ay, az;     /* 0x88: Support_selected_weapon_rot_x */
    u8 pad8E[8];
    s16 col;            /* 0x96: Support_enhance_column */
    u8 pad98[0xA4 - 0x98];
} SupScreen;
PS1_LAYOUT(SupScreen, 0xA4);
#define SUPSCR ((SupScreen *)Support_state_block)

/* The primitive's fields as plain halfword and byte accesses at their offsets in POLY_FT4: the original writes them without the member syntax (the compiler then assumes the stores may reach the
 * globals and reloads them). */
#define FT4_x0 0x08
#define FT4_y0 0x0A
#define FT4_u0 0x0C
#define FT4_v0 0x0D
#define FT4_clut 0x0E
#define FT4_x1 0x10
#define FT4_y1 0x12
#define FT4_u1 0x14
#define FT4_v1 0x15
#define FT4_tpage 0x16
#define FT4_x2 0x18
#define FT4_y2 0x1A
#define FT4_u2 0x1C
#define FT4_v2 0x1D
#define FT4_x3 0x20
#define FT4_y3 0x22
#define FT4_u3 0x24
#define FT4_v3 0x25
#ifndef VERSION_PC
STATIC_ASSERT(STG_OFF(POLY_FT4, x0) == FT4_x0 && STG_OFF(POLY_FT4, y0) == FT4_y0 && STG_OFF(POLY_FT4, u0) == FT4_u0 && STG_OFF(POLY_FT4, v0) == FT4_v0 && STG_OFF(POLY_FT4, clut) == FT4_clut, ft4_off_0);
STATIC_ASSERT(STG_OFF(POLY_FT4, x1) == FT4_x1 && STG_OFF(POLY_FT4, y1) == FT4_y1 && STG_OFF(POLY_FT4, u1) == FT4_u1 && STG_OFF(POLY_FT4, v1) == FT4_v1 && STG_OFF(POLY_FT4, tpage) == FT4_tpage, ft4_off_1);
STATIC_ASSERT(STG_OFF(POLY_FT4, x2) == FT4_x2 && STG_OFF(POLY_FT4, y2) == FT4_y2 && STG_OFF(POLY_FT4, u2) == FT4_u2 && STG_OFF(POLY_FT4, v2) == FT4_v2, ft4_off_2);
STATIC_ASSERT(STG_OFF(POLY_FT4, x3) == FT4_x3 && STG_OFF(POLY_FT4, y3) == FT4_y3 && STG_OFF(POLY_FT4, u3) == FT4_u3 && STG_OFF(POLY_FT4, v3) == FT4_v3, ft4_off_3);
#endif
#define PH(p, f) (((s16 *)(p))[FT4_##f / 2])
#define PB(p, f) (((u8 *)(p))[FT4_##f])

/* the scratchpad word at +0x70: the next free primitive; at +0x3C: the head of the last quad's list */
#define SUP_POOL ((u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)))
#define SUP_HEAD ((u32 *)MEMMAP_PTR(SCRATCHPAD(0x3C)))

/* The draw below follows the original's loads and stores one by one, in its order: the pool pointer is a free word, so a primitive can lie over the state block, a table or the ordering table,
 * and a load that moves across a store into the primitive reads something else (the test's overlap rows aim the pool there). PS1_ORDER keeps the host compiler from moving any access across another. */
static inline void sup_order(void) {
    PS1_ORDER();
}
#define sup_ld8(p) (sup_order(), *(u8 *)(p))
#define sup_ld16s(p) (sup_order(), *(s16 *)(p))
#define sup_ld16u(p) (sup_order(), *(u16 *)(p))
#define sup_ld32(p) (sup_order(), *(u32 *)(p))
#define sup_st8(p, v) (sup_order(), *(u8 *)(p) = (v))
#define sup_st16(p, v) (sup_order(), *(s16 *)(p) = (v))
#define sup_st32(p, v) (sup_order(), *(u32 *)(p) = (v))
#define SH(p, f, v) sup_st16(&PH(p, f), v)
#define SB(p, f, v) sup_st8(&PB(p, f), v)
/* a table entry at a PS1 address: the table's address plus a displacement that may be negative (a wrapping u32 sum, as the original's register) */
#define SUP_AT(table, disp) PS1_P(u8, PS1_A(table) + (u32)(disp))

/* takes the next primitive from the pool (the pointer moves on by 0x28) and stores the tag word: 9 words, no link yet */
static inline POLY_FT4 *sup_prim_new(void) {
    u32 pv = sup_ld32(SUP_POOL);
    POLY_FT4 *p = PS1_P(POLY_FT4, pv);

    sup_st32(SUP_POOL, pv + 0x28);
    sup_st32((u32 *)p, 0x09000000);
    return p;
}

/* links p into the list whose head word is *ot: the tag word (read earlier, tagw) takes the head's address, the head takes p. The original reads the head, stores the tag, reads the head again and stores it. */
static inline void sup_link(POLY_FT4 *p, u32 tagw, u32 *ot) {
    PS1_ORDER();
    setaddr(&tagw, getaddr(ot));
    PS1_ORDER();
    *(u32 *)p = tagw;
    PS1_ORDER();
    setaddr(ot, PSX_LINK(p));
    PS1_ORDER();
}
/* the address of ot[2] of the display buffer: the byte address plus the offset, no member access through the (unchecked, possibly odd) buffer pointer */
#define SUP_OT(db) ((u32 *)(PS1_P(u8, db) + STG_OFF(SupDB, ot[2]))) /* PS1-layout */

/* The weapon list's per-frame update and draw (FUNCTIONAL) that
 * Support_weapon_list_frame and Support_weapon_list_frame_2 run for Change Weapon and Enhance Weapon. */
#ifdef NON_MATCHING
/* Updates the weapon menu records and draws its cursor, gauges and panels each frame.
 * Reads selection, scroll and panel position; updates record matrices and draws enabled models.
 * Primitive loads, stores and links retain their order because pool and state memory may overlap. */
/* FUNCTIONAL: independent assembly fixture; 574 lines differ (2864/2920 B), including frame and register allocation. */
void Support_draw_weapon_list(void) {
    s32 selected = SUPSCR->sel;
    SupWorkRec *records = MEMMAP_PTR(SUPPORT_WORK_FIRST);
    SupWorkRec *record;
    POLY_FT4 *primitive;
    u32 tag_word, display_buffer;
    s32 record_index, value;

    if (SUPSCR->view_or_scroll_frames != 0) {
        if (SUPSCR->view_or_scroll_frames > 0) {
            SUPSCR->view_or_scroll_frames = SUPSCR->view_or_scroll_frames - 1;
        } else {
            SUPSCR->view_or_scroll_frames = SUPSCR->view_or_scroll_frames + 1;
        }
        if (SUPSCR->view_or_scroll_frames == 0) {
            Sound_queue_command(0x87, 0, 0);
        }
    }
    if (SUPSCR->sub_step == 3 && (u8)(SUPSCR->sub_step_2 - 5) < 5) {
        u32 intensity, gauge_row, frame;
        s16 x, y;

        primitive = sup_prim_new();
        frame = sup_ld16u(MEMMAP_PTR(SCRATCHPAD(2)));
        intensity = (u32)(sup_ld16s(&D_800BBCF8[(frame & 0xF) * 2]) >> 5);
        sup_st32((u32 *)((u8 *)primitive + 4) /* PS1-layout: r0, g0, b0, code from the primitive */, 0x2E000000 | (intensity << 16) | (intensity << 8) | intensity);
        x = sup_ld16s(&SUPSCR->x);
        SH(primitive, x2, x + 0x11);
        SH(primitive, x0, x + 0x11);
        x = sup_ld16s(&SUPSCR->x);
        SH(primitive, x3, x + 0x31);
        SH(primitive, x1, x + 0x31);
        gauge_row = sup_ld16s(&SUPSCR->col);
        tag_word = sup_ld32((u32 *)primitive);
        y = sup_ld16s(&SUPSCR->y);
        SH(primitive, y1, gauge_row * 12 + 0x60 + y);
        SH(primitive, y0, gauge_row * 12 + 0x60 + y);
        gauge_row = sup_ld16s(&SUPSCR->col);
        y = sup_ld16s(&SUPSCR->y);
        SB(primitive, u3, 8);
        SB(primitive, u1, 8);
        SB(primitive, v1, 0xF8);
        SB(primitive, v0, 0xF8);
        SB(primitive, v3, 0xFF);
        SB(primitive, v2, 0xFF);
        SH(primitive, clut, 0x3D09);
        SB(primitive, u2, 0);
        SB(primitive, u0, 0);
        SH(primitive, tpage, 0xC);
        SH(primitive, y3, gauge_row * 12 + 0x68 + y);
        SH(primitive, y2, gauge_row * 12 + 0x68 + y);
        display_buffer = (sup_order(), D_80098934);
        sup_link(primitive, tag_word, SUP_OT(display_buffer));
    }
    if (Sce_flag_test(Support_weapon_list_weapon_ids[SUPSCR->sel] + 0x4C0) != 0) {
        u16 *entry = &Support_weapon_list_weapon_ids[selected];
        u32 gauge_index, selected_index;
        s16 x, y;
        u8 tex_coord;

        for (gauge_index = 0; gauge_index < 5; gauge_index++) {
            Support_draw_weapon_gauge(*SUP_AT(D_8008D7E8, (u32)selected * 20 + 4 * gauge_index + (u32)(s32)(s8)*SUP_AT(D_800B56A4, (u32)*entry * 8 + gauge_index)), 12 * gauge_index, 0);
        }
        primitive = sup_prim_new();
        value = sup_ld16s(&SUPSCR->view_or_scroll_frames);
        if (value < 0) {
            value = value + 0x10;
        } else {
            value = 0x10 - value;
        }
        value = value * 8;
        sup_st32((u32 *)((u8 *)primitive + 4) /* PS1-layout: r0, g0, b0, code from the primitive */, 0x2C000000 | ((u32)value << 16) | ((u32)value << 8) | (u32)value);
        x = sup_ld16s(&SUPSCR->x);
        SH(primitive, x2, x + 0x1A);
        SH(primitive, x0, x + 0x1A);
        x = sup_ld16s(&SUPSCR->x);
        SH(primitive, x3, x + 0x62);
        SH(primitive, x1, x + 0x62);
        y = sup_ld16s(&SUPSCR->y);
        SH(primitive, y1, y + 0x51);
        SH(primitive, y0, y + 0x51);
        y = sup_ld16s(&SUPSCR->y);
        SH(primitive, y3, y + 0x58);
        SH(primitive, y2, y + 0x58);
        selected_index = sup_ld32(&SUPSCR->sel);
        tex_coord = sup_ld8(&Support_weapon_list_tex_u[selected_index * 2]);
        SB(primitive, u2, tex_coord);
        SB(primitive, u0, tex_coord);
        selected_index = sup_ld32(&SUPSCR->sel);
        tex_coord = sup_ld8(&Support_weapon_list_tex_u[selected_index * 2]);
        SB(primitive, u3, tex_coord + 0x48);
        SB(primitive, u1, tex_coord + 0x48);
        selected_index = sup_ld32(&SUPSCR->sel);
        tex_coord = sup_ld8(&Support_weapon_list_tex_v[selected_index * 2]);
        SB(primitive, v1, tex_coord);
        SB(primitive, v0, tex_coord);
        selected_index = sup_ld32(&SUPSCR->sel);
        tag_word = sup_ld32((u32 *)primitive);
        tex_coord = sup_ld8(&Support_weapon_list_tex_v[selected_index * 2]);
        SH(primitive, clut, 0x3D08);
        SB(primitive, v3, tex_coord + 7);
        SB(primitive, v2, tex_coord + 7);
        display_buffer = (sup_order(), D_80098934);
        SH(primitive, tpage, 0xC);
        sup_link(primitive, tag_word, SUP_OT(display_buffer));
    }
    if (SUPSCR->sub_step == 3 && (u8)(SUPSCR->sub_step_2 - 5) < 3) {
        s32 gauge_row = SUPSCR->col;

        value = *SUP_AT(D_8008D7E9, (((u32)gauge_row + (u32)selected * 5) << 2) + *SUP_AT(D_800B56A4, (u32)Support_weapon_list_weapon_ids[selected] * 8 + (u32)gauge_row));
        if (value != 0) {
            Support_draw_weapon_gauge(value, gauge_row * 12, 1);
        }
    }
    {
        s16 x, y, y2;

        primitive = sup_prim_new();
        sup_st32((u32 *)((u8 *)primitive + 4) /* PS1-layout: r0, g0, b0, code from the primitive */, 0x2C808080);
        x = sup_ld16s(&SUPSCR->x);
        SH(primitive, x2, x);
        SH(primitive, x0, x);
        x = sup_ld16s(&SUPSCR->x);
        tag_word = sup_ld32((u32 *)primitive);
        SH(primitive, x3, x + 0x80);
        SH(primitive, x1, x + 0x80);
        y = sup_ld16s(&SUPSCR->y);
        SH(primitive, y1, y);
        SH(primitive, y0, y);
        y2 = sup_ld16s(&SUPSCR->y);
        SB(primitive, u2, 0);
        SB(primitive, u0, 0);
        SB(primitive, u3, 0x80);
        SB(primitive, u1, 0x80);
        SB(primitive, v1, 0);
        SB(primitive, v0, 0);
        SB(primitive, v3, 0x5D);
        SB(primitive, v2, 0x5D);
        display_buffer = (sup_order(), D_80098934);
        SH(primitive, clut, 0x3D09);
        SH(primitive, tpage, 0xC);
        SH(primitive, y3, y2 + 0x5D);
        SH(primitive, y2, y2 + 0x5D);
        sup_link(primitive, tag_word, SUP_OT(display_buffer));

        primitive = sup_prim_new();
        sup_st32((u32 *)((u8 *)primitive + 4) /* PS1-layout: r0, g0, b0, code from the primitive */, 0x2C808080);
        x = sup_ld16s(&SUPSCR->x);
        SH(primitive, x2, x + 0x80);
        SH(primitive, x0, x + 0x80);
        x = sup_ld16s(&SUPSCR->x);
        SH(primitive, x3, x + 0xC8);
        SH(primitive, x1, x + 0xC8);
        y = sup_ld16s(&SUPSCR->y);
        tag_word = sup_ld32((u32 *)primitive);
        SH(primitive, y1, y + 0x18);
        SH(primitive, y0, y + 0x18);
        y2 = sup_ld16s(&SUPSCR->y);
        SB(primitive, u3, 0xC8);
        SB(primitive, u1, 0xC8);
        SB(primitive, v1, 0x18);
        SB(primitive, v0, 0x18);
        SB(primitive, u2, 0x80);
        SB(primitive, u0, 0x80);
        SB(primitive, v3, 0x50);
        SB(primitive, v2, 0x50);
        display_buffer = (sup_order(), D_80098934);
        SH(primitive, clut, 0x3D09);
        SH(primitive, tpage, 0xC);
        SH(primitive, y3, y2 + 0x50);
        SH(primitive, y2, y2 + 0x50);
        sup_link(primitive, tag_word, SUP_OT(display_buffer));

        primitive = sup_prim_new();
        sup_st32((u32 *)((u8 *)primitive + 4) /* PS1-layout: r0, g0, b0, code from the primitive */, 0x2C808080);
        x = sup_ld16s(&SUPSCR->x);
        SH(primitive, x2, x + 8);
        SH(primitive, x0, x + 8);
        x = sup_ld16s(&SUPSCR->x);
        SH(primitive, x3, x + 0x3A);
        SH(primitive, x1, x + 0x3A);
        y = sup_ld16s(&SUPSCR->y);
        tag_word = sup_ld32((u32 *)primitive);
        SH(primitive, y1, y + 0x5D);
        SH(primitive, y0, y + 0x5D);
        y2 = sup_ld16s(&SUPSCR->y);
        SB(primitive, u2, 8);
        SB(primitive, u0, 8);
        SB(primitive, u3, 0x3A);
        SB(primitive, u1, 0x3A);
        SB(primitive, v1, 0x5D);
        SB(primitive, v0, 0x5D);
        SB(primitive, v3, 0x9C);
        SB(primitive, v2, 0x9C);
        display_buffer = (sup_order(), D_80098934);
        SH(primitive, clut, 0x3D09);
        SH(primitive, tpage, 0xC);
        SH(primitive, y3, y2 + 0x9C);
        SH(primitive, y2, y2 + 0x9C);
        sup_link(primitive, tag_word, SUP_OT(display_buffer));
    }
    record = records;
    for (record_index = 0; record_index < 13; record_index++, record++) {
        if (record_index == selected && SUPSCR->x >= 0) {
            if (Sce_flag_test(Support_weapon_list_weapon_ids[SUPSCR->sel] + 0x4C0) != 0) {
                if (SUPSCR->view_or_scroll_frames != 0) {
                    value = SUPSCR->view_or_scroll_frames;
                    if (value < 0) {
                        value = -value;
                    }
                    value = 0x10 - value;
                    record[26].w40 = ((u32)value << 19) | ((u32)value << 11) | ((u32)value << 3);
                } else {
                    record[26].w40 = 0x808080;
                }
                record[26].b0 = 7;
                RotMatrix((SVECTOR *)((u8 *)SUPSCR + 0x88), (MATRIX *)((u8 *)&record[26] + 0x18)); /* PS1-layout: the angles of the state block, the matrix of the record */
                ScaleMatrix((MATRIX *)((u8 *)&record[26] + 0x18), (VECTOR *)((u8 *)SUPSCR + 0x78)); /* PS1-layout */
                SUPSCR->ay = SUPSCR->ay + 0x30;
            }
        } else {
            record[26].b0 = 0;
        }
    }
    record = records;
    for (record_index = 0; record_index < 13; record_index++, record++) {
        value = record_index;
        if (record_index - selected >= 7) {
            value = record_index - 13;
        }
        if (value - selected < -6) {
            value = record_index + 13;
        }
        record->w18 = 0x200;
        record->w1C = 0;
        record->w20 = 0x200;
        record->w24 = 0;
        record->w28 = 0x200;
        *(s16 *)((u8 *)&record[13] + 0x3A) = *(s16 *)((u8 *)record + 0x3A) = SUPSCR->view_or_scroll_frames * 2 - 0x97 - (s32)((u32)(selected - value) << 5); /* PS1-layout */
        RotMatrixY(SUPSCR->view_or_scroll_frames * 256, (MATRIX *)((u8 *)record + 0x18)); /* PS1-layout: the matrix of the record */
        record[13].w18 = 0x200;
        record[13].w1C = 0;
        record[13].w20 = 0x200;
        record[13].w24 = 0;
        record[13].w28 = 0x200;
        RotMatrixY(SUPSCR->view_or_scroll_frames * 256, (MATRIX *)((u8 *)&record[13] + 0x18)); /* PS1-layout */
        if (record_index == selected) {
            if (SUPSCR->view_or_scroll_frames == 0) {
                record[13].w40 = 0x808080;
            } else {
                record[13].w40 = 0x4040;
            }
        } else {
            record[13].w40 = 0x4040;
        }
    }
    record = records;
    record[39].w18 = 0x200;
    record[39].w1C = 0;
    record[39].w20 = 0x200;
    record[39].w24 = 0;
    record[39].w28 = 0x200;
    for (record_index = 0; record_index < 0x28; record_index++, record++) {
        ScaleMatrix((MATRIX *)((u8 *)record + 0x18) /* PS1-layout */, (VECTOR *)((u8 *)SUPSCR + 0x68)); /* PS1-layout */
        if (record->b0 & 2) {
            Model_draw_placed((u8 *)record + 0x14, (s8)record->b0); /* PS1-layout: the model block at +0x14 */
        }
    }
    {
        s16 x, y, y2;
        u32 *list_head;

        primitive = sup_prim_new();
        sup_st32((u32 *)((u8 *)primitive + 4) /* PS1-layout: r0, g0, b0, code from the primitive */, 0x2C010101);
        x = sup_ld16s(&SUPSCR->x);
        SH(primitive, x2, x + 0x10);
        SH(primitive, x0, x + 0x10);
        x = sup_ld16s(&SUPSCR->x);
        SH(primitive, x3, x + 0x70);
        SH(primitive, x1, x + 0x70);
        y = sup_ld16s(&SUPSCR->y);
        tag_word = sup_ld32((u32 *)primitive);
        SH(primitive, y1, y + 0x10);
        SH(primitive, y0, y + 0x10);
        y2 = sup_ld16s(&SUPSCR->y);
        SB(primitive, u2, 0x88);
        SB(primitive, u0, 0x88);
        SB(primitive, u3, 0x90);
        SB(primitive, u1, 0x90);
        SB(primitive, v3, 7);
        SB(primitive, v2, 7);
        SB(primitive, v1, 0);
        SB(primitive, v0, 0);
        SH(primitive, clut, 0x3D09);
        SH(primitive, y3, y2 + 0x50);
        SH(primitive, y2, y2 + 0x50);
        list_head = &PS1_P(u32, sup_ld32(SUP_HEAD))[0xA0 / 4];
        SH(primitive, tpage, 0xC);
        sup_link(primitive, tag_word, list_head);
    }
}

#else
INCLUDE_ASM("asm/us/ovl/support/nonmatchings/support_screen", Support_draw_weapon_list);
#endif

/* The panel's position, the two halfwords at +0x64 of the state block (SupScreen's x and y). */
typedef struct {
    s16 x, y;
} SupPanel;
PS1_LAYOUT(SupPanel, 4);

/* Draws one weapon-menu gauge at the requested row offset, with a highlighted texture when selected.
 * Reads panel position and scroll, scales the gauge width, and emits a box for the full-length entry.
 * Allocates and links the gauge quads in assembly order, including when primitive and state memory overlap.
 * Called by Support_draw_weapon_list: five ordinary gauges (highlighted 0, rows 0..4) when the selected weapon is owned, and one highlighted gauge
 * (highlighted 1, row Support_enhance_column) when Support_sub_step is 3, Support_sub_step_2 is 5..7 and its value is not 0. */
/* FAKEMATCH(carry-temp): each `bottom` holds the panel's y across the texture stores, which may lie over it, as the asm does (carry temp refused 2026-11-02, [M15]; docs/hard/hard-m7-supgauge1.md; SUP-Q1 (a), user 2026-12-04). */
void Support_draw_weapon_gauge(s32 length, s32 row_offset, s32 highlighted) {
    POLY_FT4 *poly;
    u32 next;

    if (length == 0xFF) {
        if (SUPSCR->view_or_scroll_frames == 0 && highlighted == 0) {
            u32 top = (u32)row_offset + 0x60;

            {
                u32 *ot;
                s32 bottom;

                next = *SUP_POOL;
                *SUP_POOL = next + sizeof(POLY_FT4);
                poly = PS1_P(POLY_FT4, next);
                PS1_ORDER();
                *(u32 *)poly = 0x09000000;
                PS1_SET_BYTE_QUAD(poly->r0, poly->g0, poly->b0, poly->code, 0x80, 0x80, 0x80, 0x2C);
                PS1_ORDER();
                poly->x0 = poly->x2 = SUPSCR->x + 0x4E;
                PS1_ORDER();
                poly->x1 = poly->x3 = SUPSCR->x + 0x76;
                PS1_ORDER();
                /* reread kept: y in one local for both reads gives 46 differing lines and 884 B (892 B in the original) */
                poly->y0 = poly->y1 = SUPSCR->y + top;
                PS1_ORDER();
                bottom = (u16)SUPSCR->y; /* (u16) kept: the asm reads it by lhu (1 differing line without) */
                PS1_ORDER();
                poly->u0 = poly->u2 = 0;
                poly->u1 = poly->u3 = 0x28;
                poly->v0 = poly->v1 = 0xE8;
                poly->v2 = poly->v3 = 0xF0;
                poly->clut = 0x3D09;
                poly->tpage = 0xC;
                poly->y2 = poly->y3 = bottom + top + 8;
                PS1_ORDER();
                ot = SUP_OT(D_80098934);
                addPrim(ot, poly);
                PS1_ORDER();
            }
        }
        length = 0x58;
    }
    length = (s32)((u32)length * (u32)(SUPSCR->view_or_scroll_frames < 0 ? SUPSCR->view_or_scroll_frames + 0x10 : 0x10 - SUPSCR->view_or_scroll_frames)) / 16;
    if (length >= 4) {
        SupPanel *panel = (SupPanel *)&SUPSCR->x;
        u32 right = (u32)length + 0x36;
        u32 top = (u32)row_offset + 0x60;

        /* the bar */
        {
            u32 *ot;
            s32 bottom;

            next = *SUP_POOL;
            *SUP_POOL = next + sizeof(POLY_FT4);
            poly = PS1_P(POLY_FT4, next);
            PS1_ORDER();
            *(u32 *)poly = 0x09000000;
            PS1_SET_BYTE_QUAD(poly->r0, poly->g0, poly->b0, poly->code, 0x80, 0x80, 0x80, 0x2C);
            PS1_ORDER();
            poly->x0 = poly->x2 = panel->x + 0x36;
            PS1_ORDER();
            poly->x1 = poly->x3 = panel->x + right - 2;
            PS1_ORDER();
            poly->y0 = poly->y1 = panel->y + top;
            PS1_ORDER();
            bottom = (u16)panel->y; /* (u16) kept: the asm reads it by lhu (1 differing line without) */
            PS1_ORDER();
            poly->u0 = poly->u2 = 0x88;
            poly->u1 = poly->u3 = 0xB8;
            poly->v0 = poly->v1 = (u32)highlighted * 8;
            poly->v2 = poly->v3 = (u32)highlighted * 8 + 8;
            PS1_ORDER();
            ot = SUP_OT(D_80098934);
            PS1_ORDER();
            poly->clut = 0x3D09;
            poly->tpage = 0xC;
            poly->y2 = poly->y3 = bottom + top + 8;
            addPrim(ot, poly);
            PS1_ORDER();
        }
        /* its end cap */
        {
            u32 *ot;
            s32 bottom;

            next = *SUP_POOL;
            *SUP_POOL = next + sizeof(POLY_FT4);
            poly = PS1_P(POLY_FT4, next);
            PS1_ORDER();
            *(u32 *)poly = 0x09000000;
            PS1_SET_BYTE_QUAD(poly->r0, poly->g0, poly->b0, poly->code, 0x80, 0x80, 0x80, 0x2C);
            PS1_ORDER();
            poly->x0 = poly->x2 = panel->x + right - 2;
            PS1_ORDER();
            poly->x1 = poly->x3 = panel->x + right;
            PS1_ORDER();
            poly->y0 = poly->y1 = panel->y + top;
            PS1_ORDER();
            bottom = (u16)panel->y; /* (u16) kept: the asm reads it by lhu (1 differing line without) */
            PS1_ORDER();
            poly->u0 = poly->u2 = 0xB8;
            poly->u1 = poly->u3 = 0xBA;
            poly->v0 = poly->v1 = (u32)highlighted * 8;
            poly->v2 = poly->v3 = (u32)highlighted * 8 + 8;
            PS1_ORDER();
            ot = SUP_OT(D_80098934);
            PS1_ORDER();
            poly->clut = 0x3D09;
            poly->tpage = 0xC;
            poly->y2 = poly->y3 = bottom + top + 8;
            addPrim(ot, poly);
            PS1_ORDER();
        }
    }
}

/* The "Enhance Weapon" choice of Roll's "Special Weapons" menu (Support_roll_weapons_menu's sub-step 3, run every frame): a state machine on the second sub-step byte Support_sub_step_2 (thirteen steps; any
 * other value does nothing). Steps 0, 1, 2, 3 are Support_roll_change_weapon's (camera move out, the scroll set-up and advance) with other texts (entries 0x83 and 0x82 in slots 0 and 1, after Moji_set_text_param(Support_menu_selection));
 * step 4 starts the text in slot 3 (entry 2), runs Support_roll_enhance_weapon_cursor and Support_weapon_list_frame_2 and takes the halfword Support_list_answer: 1 starts slot 1's entry 0x84, goes to step 5 and clears Support_list_answer and Support_enhance_column and
 * sets Support_enhance_choice_first_frame to 1, 2 goes to step 10 and clears Support_list_answer; step 5 runs Support_roll_enhance_choice, clears Support_enhance_choice_first_frame, runs Support_weapon_list_frame_2 and takes Support_list_answer: 1 goes to step 6 (Moji_stop_slot(1)), 2 starts both
 * texts again (as step 3) and goes to step 4, 3 goes to step 7 (Moji_stop_slot(1)); steps 6 and 9 run Support_weapon_list_frame_2 and, unless the text state D_80098A58 has bit 0x08000000, start slot 1's entry 0x84, go
 * to step 5 and set Support_enhance_choice_first_frame = 1; step 7 does the same but, when the low byte of D_80098A58 is 0, goes to step 8 instead; step 8 adds one to a byte of the table D_800B56A4 (the row Support_weapon_list_weapon_ids[Support_menu_selection],
 * eight bytes a row, the column Support_enhance_column), calls Game_zenny_add with the cost Support_enhance_purchase_price taken off, runs Support_weapon_list_frame_2 and Player_refill_selected_weapon, starts slot 0's entry 0x87, requests the sound 0x89 and goes on;
 * step 10 calls Moji_stop_slot(3) and starts the move back (as step 7 of Support_roll_change_weapon); step 11 runs it (-0x24 on the second command buffer's +0x56 halfword); step 12 puts the word 0x503 into the state
 * block's first word (back to the weapons menu). No arguments, no result. Named Support_roll_enhance_weapon since m7-swfix16 (the "Enhance Weapon" choice, from the menu text and the sub-step table of Support_roll_weapons_menu;
 * a run goes through steps 0..2 and stops at Support_build_weapon_list). MATCHING (m7-swfix15): steps 0 and 10 have Support_roll_change_weapon's order (the copies before the
 * Support_view_target_focus_x store, the post-increment last); step 3 adds to Support_weapon_list_scale_x through a pointer; step 4 reaches Support_list_answer through a pointer (the target holds its address in s0 across
 * the text call) and both choices are switches with an empty case 0 (the target's compare trees test "< 2"); steps 7 and 8 come before 6 and 9 (the target's layout). */
void Support_roll_enhance_weapon(void) {
    SupCmd *cmd_b = MEMMAP_PTR(SUPPORT_CMD_B);

    switch (Support_sub_step_2) {
    case 0:
        Support_move_copy();
        Support_view_target_distance = 0xE0;
        Support_view_or_scroll_frames[0] = 0x10;
        Support_view_start_distance = Support_view_distance;
        Support_view_start_yaw = Support_view_yaw;
        Support_view_start_pitch = Support_view_pitch;
        Support_view_target_focus_x = Support_model_b_pos_x - 0x40;
        Support_view_target_yaw = Support_view_yaw;
        Support_view_target_pitch = Support_view_pitch;
        Support_view_target_focus_y = Support_model_b_pos_y - 0x76;
        Support_view_target_focus_z = Support_model_b_pos_z;
        Support_sub_step_2++;
        break;
    case 1:
        Support_view_or_scroll_frames[0] -= 1;
        if (Support_view_or_scroll_frames[0] == 0) {
            Support_sub_step_2 += 1;
        }
        Support_interpolate_view();
        cmd_b->rotation_y += 0x24;
        break;
    case 2:
        Support_weapon_panel_x = -0xD0;
        Support_weapon_panel_y = 8;
        Support_weapon_list_scale_y = 0x1000;
        Support_weapon_list_scale_x = 0;
        Support_weapon_list_scale_z = 0;
        Support_selected_weapon_scale_x = 0x100;
        Support_selected_weapon_scale_y = 0x100;
        Support_selected_weapon_scale_z = 0x100;
        Support_selected_weapon_rot_z = 0;
        Support_selected_weapon_rot_y = 0;
        Support_selected_weapon_rot_x = 0;
        Support_build_weapon_list();
        Support_view_or_scroll_frames[0] = 0x10;
        Support_sub_step_2 += 1;
        break;
    case 3:
        {
            s32 *scroll = &Support_weapon_list_scale_x;
            *scroll += 0x100;
        }
        Support_weapon_list_scale_z += 0x100;
        Support_weapon_panel_x += 0xD;
        if (Support_weapon_panel_x >= 0) {
            Support_sub_step_2 += 1;
            Moji_set_text_param(Support_menu_selection);
            Moji_start_slot_message(0, SUPPORT_TEXT, 0x83);
            Moji_start_slot_message(1, SUPPORT_TEXT, 0x82);
            Support_model_b_anim_request = 8;
            Support_list_answer = 0;
        }
        Support_weapon_list_frame();
        break;
    case 4: {
        s16 *sel = &Support_list_answer;

        Moji_start_slot_message(3, SUPPORT_TEXT, 2);
        Support_roll_enhance_weapon_cursor();
        Support_weapon_list_frame_2();
        switch (*sel) {
        case 0:
            break;
        case 1:
            Moji_start_slot_message(1, SUPPORT_TEXT, 0x84);
            Support_sub_step_2 = 5;
            *sel = 0;
            Support_enhance_column = 0;
            Support_enhance_choice_first_frame = 1;
            break;
        case 2:
            Support_sub_step_2 = 0xA;
            *sel = 0;
            break;
        }
        break;
    }
    case 5:
        Support_roll_enhance_choice();
        Support_enhance_choice_first_frame = 0;
        Support_weapon_list_frame_2();
        switch (Support_list_answer) {
        case 0:
            break;
        case 1:
            Support_list_answer = 0;
            Support_sub_step_2 = 6;
            Moji_stop_slot(1);
            break;
        case 2:
            Moji_set_text_param(Support_menu_selection);
            Moji_start_slot_message(0, SUPPORT_TEXT, 0x83);
            Moji_start_slot_message(1, SUPPORT_TEXT, 0x82);
            Support_model_b_anim_request = 8;
            Support_list_answer = 0;
            Support_sub_step_2 = 4;
            break;
        case 3:
            Support_list_answer = 0;
            Support_sub_step_2 = 7;
            Moji_stop_slot(1);
            break;
        }
        break;
    case 7:
        Support_weapon_list_frame_2();
        if (D_80098A58 & 0x08000000) {
            break;
        }
        if ((D_80098A58 & 0xFF) == 0) {
            Support_sub_step_2 = 8;
            break;
        }
        goto start_text;
    case 8:
        D_800B56A4[(Support_weapon_list_weapon_ids[Support_menu_selection] << 3) + Support_enhance_column] += 1; /* PS1-layout: eight-byte rows */
        Game_zenny_add(-Support_enhance_purchase_price, 0, 0);
        Support_weapon_list_frame_2();
        Player_refill_selected_weapon();
        Moji_start_slot_message(0, SUPPORT_TEXT, 0x87);
        Sound_queue_command(0x89, 0, 0);
        Support_sub_step_2 += 1;
        break;
    case 6:
    case 9:
        Support_weapon_list_frame_2();
        if (D_80098A58 & 0x08000000) {
            break;
        }
    start_text:
        Moji_start_slot_message(1, SUPPORT_TEXT, 0x84);
        Support_sub_step_2 = 5;
        Support_enhance_choice_first_frame = 1;
        break;
    case 10:
        Moji_stop_slot(3);
        Support_move_copy();
        Support_view_target_distance = 0x100;
        Support_view_or_scroll_frames[0] = 0x10;
        Support_view_start_distance = Support_view_distance;
        Support_view_start_yaw = Support_view_yaw;
        Support_view_start_pitch = Support_view_pitch;
        Support_view_target_focus_x = Support_model_b_pos_x;
        Support_view_target_yaw = Support_view_yaw;
        Support_view_target_pitch = Support_view_pitch;
        Support_view_target_focus_y = Support_model_b_pos_y - 0x76;
        Support_view_target_focus_z = Support_model_b_pos_z;
        Support_sub_step_2++;
        break;
    case 11:
        Support_view_or_scroll_frames[0] -= 1;
        if (Support_view_or_scroll_frames[0] == 0) {
            Support_sub_step_2 += 1;
        }
        Support_interpolate_view();
        cmd_b->rotation_y -= 0x24;
        break;
    case 12:
        *(s32 *)&PS1_RAM_REF(u8, Support_state_block[0]) = 0x503; /* PS1-layout: the index and the step bytes as one word */
        break;
    }
}

/* The second copy of Support_weapon_list_frame (the same body: runs Support_draw_weapon_list once), called by
 * Support_roll_enhance_weapon's list steps. No arguments, no result. */
void Support_weapon_list_frame_2(void) {
    Support_draw_weapon_list();
}

/* The "Item Development" choice of Roll's menu (step 6 of Support_roll_talk_step): a state machine on the sub-step byte Support_sub_step. Sub-step 0 starts the text at SUPPORT_TEXT (slot 0, entry 0x14: "OK, I'll take a
 * look, all right?" with the menu "OK / Never Mind", seen on screen in the PC build) and sets the halfword Support_model_b_anim_request to 8; sub-step 1 waits until the text state D_80098A58 is not negative and takes 2 + it as
 * the next sub-step (2: "OK", which runs Support_roll_item_ok every frame; 3: "Never Mind", the word 0x203 goes into the state block's first word, back to Roll's menu). No arguments, no result.
 * Name source: behaviour (docs/naming.md, m7-card-t9u). */
void Support_roll_item_menu(void) {
    u8 *sub_step = &PS1_RAM_REF(u8, Support_sub_step);

    switch (*sub_step) {
    case 0:
        Moji_start_slot_message(0, SUPPORT_TEXT, 0x14);
        Support_model_b_anim_request = 8;
        *sub_step += 1;
        break;
    case 1:
        if (D_80098A58 >= 0) {
            *sub_step = D_80098A58 + 2;
        }
        break;
    case 2:
        Support_roll_item_ok();
        break;
    case 3:
        *(s32 *)Support_state_block = 0x203; /* PS1-layout: the index and the step bytes as one word */
        break;
    }
}

extern s8 Support_develop_wait_frames; /* the 0x3C-frame counter of its "OK" (state block + 0xA1) */
extern s8 Support_develop_result;
extern s16 Fade_timer;
s32 Support_develop_items(void);

/* The "OK" of Roll's Item Development (Support_roll_item_menu's sub-step 2, every frame): steps on Support_sub_step_2 call
 * Fade_start_task (9, later 1), wait for the halfword Fade_timer and a 0x3C-frame counter Support_develop_wait_frames, run Support_develop_items once (its
 * answer in Support_develop_result picks text entry 0x15 or 0x17), then write the word 0x203 into the state block (back to Roll's menu).
 * What Fade_start_task does is not read. No arguments, no result. Name: behaviour (the menu's "OK" choice). */
void Support_roll_item_ok(void) {
    switch (PS1_RAM_REF(u8, Support_sub_step_2)) {
    case 0:
        Fade_start_task(9);
        goto next;
    case 1:
        if (Fade_timer == 0) {
            PS1_RAM_REF(s8, Support_develop_wait_frames) = 0x3C;
            Support_state_block[3] += 1;
        }
        break;
    case 2:
        Support_state_block[0xA1] -= 1;
        if ((s8) Support_state_block[0xA1] == 0) {
            PS1_RAM_REF(u8, Support_sub_step_2) += 1;
        }
        break;
    case 3:
        Support_develop_result = Support_develop_items();
        Fade_start_task(1);
        PS1_RAM_REF(u8, Support_sub_step_2) += 1;
        break;
    case 4:
        if (Fade_timer == 0) {
            goto next;
        }
        break;
    case 5:
        if (Support_develop_result != 0) {
            Moji_start_slot_message(0, SUPPORT_TEXT, 0x15);
        } else {
            Moji_start_slot_message(0, SUPPORT_TEXT, 0x17);
        }
        Support_model_b_anim_request = 8;
        goto next;
    case 6:
        if (D_80098A58 >= 0) {
next:
            Support_state_block[3] += 1;
        }
        break;
    case 7:
        *(s32 *)Support_state_block = 0x203; /* PS1-layout: the index and the step bytes as one word */
        break;
    }
}

/* Roll's development recipes, 8-byte records: the first word holds up to three part flags (bytes 0..2, 0xFF = unused; byte 0 == 0xFF ends the table), the second the number Sce_flag_set gets (0x2F4 added). */
typedef struct {
    u32 word, other;
} SupFlagRec;
PS1_LAYOUT(SupFlagRec, 8);
extern SupFlagRec Support_develop_recipes[];

/* Roll's item development: for each record of Support_develop_recipes whose part flags (0x500 + byte) are all set
 * (Sce_flag_test), clears them (Sce_flag_clear) and sets the record's flag word + 0x2F4 (Sce_flag_set; Roll's message
 * file turns it into the item, docs/pc-playthrough.md). Plays sound 0x8A if any record fired, else 0x8B; returns 1 or 0.
 * Run by Support_roll_item_ok. */
s32 Support_develop_items(void) {
    u8 flag[4];
    s32 got = 0;
    s32 i;

    for (i = 0, *(u32 *)flag = Support_develop_recipes[0].word; flag[0] != 0xFF; i += 1, *(u32 *)flag = Support_develop_recipes[i].word) {
        if (flag[2] == 0xFF) {
            if (flag[1] == 0xFF) {
                if (Sce_flag_test(flag[0] | 0x500)) {
                    goto clear0;
                }
                continue;
            }
            if (Sce_flag_test(flag[0] | 0x500) == 0) {
                continue;
            }
            if (Sce_flag_test(flag[1] | 0x500)) {
                goto clear1;
            }
            continue;
        }
        if (Sce_flag_test(flag[0] | 0x500) == 0 || Sce_flag_test(flag[1] | 0x500) == 0 || Sce_flag_test(flag[2] | 0x500) == 0) {
            continue;
        }
        Sce_flag_clear(flag[2] | 0x500);
    clear1:
        Sce_flag_clear(flag[1] | 0x500);
    clear0:
        Sce_flag_clear(flag[0] | 0x500);
        got = 1;
        Sce_flag_set(Support_develop_recipes[i].other + 0x2F4);
    }
    Sound_queue_command(got ? 0x8A : 0x8B, 0, 0);
    return got;
}

void Stage_idx_save_choices(void);

/* The "Support Car" choice of Roll's menu (step 7 of Support_roll_talk_step): she asks where to go and the answer sets the next stage. A state machine on the sub-step byte Support_sub_step. Sub-step 0 sets the scene flags
 * 0x318..0x31A (Sce_flag_set), clears the one of the current stage (the signed byte of the table Support_player_start_by_stage at the stage byte, plus 0x318: assumed, so that the stage you are in is not offered) and starts the
 * text at SUPPORT_TEXT (slot 0, entry 0x19: the list of destinations; its text command Moji_cmd_CA_flag_count_jump builds the list from the set flags 0x318..0x31F); sub-step 1 waits for the text state D_80098A58 (not negative),
 * sets the current stage's flag again, keeps the answer (its low byte) in Support_menu_selection and goes to sub-step 3 when it is 8 ("Never Mind"), else runs Stage_idx_save_choices and goes on; sub-step 2 maps the answer 0..7 to a
 * stage and an entry point (Game_stage's low byte and D_800C1B61: answer 0 gives stage 3, or 0x1B when scene flag 0x55 is set, entry 1; 1: stage 5; 2: stage 6; 3: stage 8; 4: stage 0xC; 5: stage 0x19 entry 3;
 * 6: stage 0x19 entry 2; 7: stage 0x12; entry 0 where not given), copies both into the bytes D_800C1B89 / D_800C1B8A and runs Support_roll_car_leave; sub-step 3 puts the word 0x203 into the state block's first word
 * (back to Roll's menu). The stage numbers are read from the code, not seen on screen (the PC run stops at Moji_cmd_C9_call_by_answer after the destination list is built). No arguments, no result.
 * Name source: behaviour (docs/naming.md, m7-card-t9u). */
void Support_roll_car_menu(void) {
    u8 *sub_step = &PS1_RAM_REF(u8, Support_sub_step);

    switch (*sub_step) {
    case 0:
        Sce_flag_set(0x318);
        Sce_flag_set(0x319);
        Sce_flag_set(0x31A);
        Sce_flag_clear(Support_player_start_by_stage[*(s8 *)&Game_stage] + 0x318); /* PS1-layout: the stage byte of Game_stage */
        Moji_start_slot_message(0, SUPPORT_TEXT, 0x19);
        Support_model_b_anim_request = 8;
        *sub_step += 1;
        break;
    case 1:
        if (D_80098A58 >= 0) {
            Sce_flag_set(Support_player_start_by_stage[*(s8 *)&Game_stage] + 0x318); /* PS1-layout: the stage byte of Game_stage */
            /* (u8) kept: without it 1 differing line (formlint) */
            Support_menu_selection = (u8) D_80098A58;
            if (Support_menu_selection == 8) {
                *sub_step = 3;
            } else {
                Stage_idx_save_choices();
                *sub_step += 1;
            }
        }
        break;
    case 2:
        switch (Support_menu_selection) {
        case 0:
            if (Sce_flag_test(0x55) != 0) {
                *(u8 *)&Game_stage = STAGE_CARDON_FOREST_FLUTTER; /* PS1-layout: the stage byte of Game_stage */
            } else {
                *(u8 *)&Game_stage = STAGE_CARDON_FOREST; /* PS1-layout */
            }
            D_800C1B61[0] = 1;
            break;
        case 1:
            *(u8 *)&Game_stage = STAGE_DOWNTOWN; /* PS1-layout */
            D_800C1B61[0] = 0;
            break;
        case 2:
            *(u8 *)&Game_stage = STAGE_CITY_HALL; /* PS1-layout */
            D_800C1B61[0] = 0;
            break;
        case 3:
            *(u8 *)&Game_stage = STAGE_UPTOWN; /* PS1-layout */
            D_800C1B61[0] = 0;
            break;
        case 4:
            *(u8 *)&Game_stage = STAGE_SOUTH_CARDON; /* PS1-layout */
            D_800C1B61[0] = 0;
            break;
        case 5:
            *(u8 *)&Game_stage = STAGE_OLD_CITY; /* PS1-layout */
            D_800C1B61[0] = 3;
            break;
        case 6:
            *(u8 *)&Game_stage = STAGE_OLD_CITY; /* PS1-layout */
            D_800C1B61[0] = 2;
            break;
        case 7:
            *(u8 *)&Game_stage = STAGE_OLD_CITY_SOUTH_GATE; /* PS1-layout */
            D_800C1B61[0] = 0;
            break;
        }
        D_800C1B89[0] = *(u8 *)&Game_stage; /* PS1-layout */
        D_800C1B8A[0] = D_800C1B61[0];
        Support_roll_car_leave();
        break;
    case 3:
        *(s32 *)Support_state_block = 0x203; /* PS1-layout: the index and the step bytes as one word */
        break;
    }
}

void Sound_wait_for_fade_and_key_off(void);
void Music_request_area_sequence_change(void);
extern u32 D_80098958;

/* The hand-over from the SUPPORT screen to the stage the Support Car menu picked (Support_roll_car_menu sub-step 2, after it
 * wrote D_800C1B89 / D_800C1B8A). Step 0 calls Fade_start_task(0x17) and Sound_request_mix_fade(0x10); step 1 runs the stage start
 * (Sound_wait_for_fade_and_key_off, Music_request_area_sequence_change, Stage_main_step, ...), writes the stage and entry request bytes, sets the player start
 * (Support_set_player_start, table Support_player_start_by_stage) and the screen result Support_screen_result = -1. Name: behaviour (leaves for the stage). */
void Support_roll_car_leave(void) {
    u8 *step = &Support_sub_step_2;

    switch (*step) {
    case 0:
        Fade_start_task(0x17);
        Sound_request_mix_fade(0x10);
        (*step)++;
        break;
    case 1:
        Sound_wait_for_fade_and_key_off();
        Sound_stop_used_slots();
        Sound_key_off_voices_15_to_23();
        D_80098958 |= 0x800;
        Stage_request_stage = *(u8 *)&Game_stage; /* PS1-layout */
        Stage_request_entry = *(u8 *)D_800C1B61;
        Music_request_area_sequence_change();
        Stage_main_step();
        Stage_enter_selected_area();
        Support_set_player_start(Support_player_start_by_stage[*(s8 *)&Game_stage]); /* PS1-layout */
        Support_screen_result = -1;
        break;
    }
}

extern s16 Support_model_a_pos_x;
extern s16 Support_model_a_pos_z;

/* The SUPPORT screen's "Talk to Data" step (named Support_data_talk_step since m7-swfix16: it is the "Talk to Data" branch of the support car menu, seen on screen in the PC build with pc_game --support-at, docs/pc-card-t9.md T9s; the sibling of Support_roll_talk_step, which is Roll's): a state machine on the step byte Support_step (twelve steps).
 * Step 0 starts a 16-frame camera move (the old live words copied to Support_view_start_focus_x.., the targets from the command buffer's halfwords Support_model_a_pos_x/Support_model_a_pos_z and constants), step 9 the move back to
 * constants, steps 1 and 10 run it (Support_view_or_scroll_frames counts down, at 0 the step byte counts up; Support_interpolate_view); step 2 starts the text at SUPPORT_TEXT (slot 0, entry 0x8F); step 3 waits for the text
 * state D_80098A58 (not negative) and goes to step 4 when its low byte is 1, to step 9 when it is 3, else back to step 2; step 4 is Support_data_save_step (the card screens: reached from Data's menu entry "Save"); step 11 puts the word 1
 * into the state block's first word (the next screen handler). Then, whatever the step, Support_draw_frame (the draw). No arguments, no result.
 * MATCHING (m7-swfix15): steps 0 and 9 count the step byte up last with a post-increment, as Support_roll_talk_step does (step 2's pointer to the step byte was already in the C). */
void Support_data_talk_step(void) {
    switch (PS1_RAM_REF(u8, Support_step)) {
    case 0:
        Support_move_copy();
        Support_view_target_focus_y = -0x96;
        Support_view_target_distance = 0x100;
        Support_view_target_yaw = -0x150;
        Support_view_target_pitch = -0x20;
        Support_view_or_scroll_frames[0] = 0x10;
        Support_view_start_distance = Support_view_distance;
        Support_view_start_yaw = Support_view_yaw;
        Support_view_start_pitch = Support_view_pitch;
        Support_view_target_focus_x = Support_model_a_pos_x;
        Support_view_target_focus_z = Support_model_a_pos_z;
        PS1_RAM_REF(u8, Support_step)++;
        break;
    case 2:
        Moji_start_slot_message(0, SUPPORT_TEXT, 0x8F);
        {
            u8 *step = &PS1_RAM_REF(u8, Support_step);
            *step += 1;
        }
        break;
    case 3:
        if (D_80098A58 >= 0) {
            switch (D_80098A58 & 0xFF) {
            case 1:
                PS1_RAM_REF(u8, Support_step) = 4;
                break;
            case 3:
                PS1_RAM_REF(u8, Support_step) = 9;
                break;
            default:
                PS1_RAM_REF(u8, Support_step) = 2;
                break;
            }
        }
        break;
    case 4:
        Support_data_save_step();
        break;
    case 9:
        Support_move_copy();
        Support_view_target_focus_x = 0x40;
        Support_view_target_focus_y = -0x96;
        Support_view_target_distance = 0x180;
        Support_view_target_pitch = 0x80;
        Support_view_or_scroll_frames[0] = 0x10;
        Support_view_target_focus_z = 0;
        Support_view_target_yaw = 0;
        Support_view_start_distance = Support_view_distance;
        Support_view_start_yaw = Support_view_yaw;
        Support_view_start_pitch = Support_view_pitch;
        PS1_RAM_REF(u8, Support_step)++;
        break;
    case 1:
    case 10:
        Support_view_or_scroll_frames[0] -= 1;
        if (Support_view_or_scroll_frames[0] == 0) {
            PS1_RAM_REF(u8, Support_step) += 1;
        }
        Support_interpolate_view();
        break;
    case 11:
        *(s32 *)Support_state_block = 1; /* PS1-layout: the index and the step bytes as one word */
        break;
    }
    Support_draw_frame();
}

void Moji_work_stop_all(void);
s32 Card_screen_step(s32 mode);

/* Data's "Save": step 4 of Support_data_talk_step. Sub-step 0 runs one step of the card screens in save mode (Card_screen_step(1), the same
 * screens as main's state 6) and adds its result to the sub-step; sub-step 1 stops the message windows (Moji_work_stop_all) and returns the
 * talk to step 2 with sub-step 0. Reads and writes the state bytes Support_step and Support_sub_step only. */
void Support_data_save_step(void) {
    u8 *state;

    state = &Support_sub_step;
    switch (*state) {
    case 0:
        *state += Card_screen_step(1);
        return;
    case 1:
        Moji_work_stop_all();
        Support_step = 2;
        *state = 0;
        return;
    }
}
extern u8 Support_player_start_x[];
extern u8 Support_player_start_y[];
extern u8 Support_player_start_z[];
extern u8 Support_player_start_yaw[];
extern s32 Player_work_fix2;
extern s32 Player_work_fix;
extern s32 D_800B51E8;
extern s32 D_800B51D0;
extern u16 Player_work_rot2;
extern u16 Player_work_rot;
extern s32 D_800B51EC;
extern s32 D_800B51D4;
extern u16 D_800B5210;
extern u16 D_800B5208;
extern u8 D_800B5225;
extern u8 D_800B5224;
extern u8 D_800B5227;
extern u8 Player_work_carry;
extern u16 D_800B520E;
extern s16 D_800B5206[];

/* Takes the entry `entry` of the 8-byte entries at Support_player_start_x (four halfwords), but entry 9 when
 * Game_stage is 0xB13 or 0x61B. The first halfword goes to Player_work_pos2[0] and Player_work_pos[0] and, <<
 * 16, to Player_work_fix2 and Player_work_fix; the second to D_800B51DE[0] and D_800B51C6[0] and, << 16, to
 * D_800B51E8 and D_800B51D0; the third to D_800B51E0[0] and D_800B51C8[0] and, << 16, to
 * D_800B51EC and D_800B51D4; the fourth to D_800B520E and D_800B5206[0]. Also zeros Player_work_rot2,
 * Player_work_rot, D_800B5210, D_800B5208 and the bytes D_800B5224 to D_800B5227. */
/* Places the player (PL_WORK position at +0x14, both copies, and the halfword at +0x56) at entry `entry` of the start table Support_player_start_x
 * (entry 9 in two areas) and clears the motion words and bytes. Run at the screen's opening and on leaving for a stage. */
void Support_set_player_start(s32 entry) {
    s32 index;
    s32 offset;
    s32 v;

    index = entry;
    if (Game_stage == STAGE_AREA(STAGE_CLOZER_RUINS, 11)) {
        index = 9;
    }
    offset = index * 8;
    if (Game_stage == STAGE_AREA(STAGE_CARDON_FOREST_FLUTTER, 6)) {
        index = 9;
    }
    offset = index * 8;
    v = *(u16 *)&Support_player_start_x[offset];
    Player_work_pos2[0] = v;
    Player_work_pos[0] = v;
    Player_work_fix2 = (s32)((u32)v << 16);
    Player_work_fix = (s32)((u32)v << 16);
    v = *(u16 *)&Support_player_start_y[offset];
    D_800B51DE[0] = v;
    D_800B51C6[0] = v;
    D_800B51E8 = (s32)((u32)v << 16);
    D_800B51D0 = (s32)((u32)v << 16);
    v = *(u16 *)&Support_player_start_z[offset];
    Player_work_rot2 = 0;
    Player_work_rot = 0;
    D_800B51E0[0] = v;
    D_800B51C8[0] = v;
    D_800B51EC = (s32)((u32)v << 16);
    D_800B51D4 = (s32)((u32)v << 16);
    v = *(u16 *)&Support_player_start_yaw[offset];
    D_800B5210 = 0;
    D_800B5208 = 0;
    D_800B5225 = 0;
    D_800B5224 = 0;
    D_800B5227 = 0;
    Player_work_carry = 0;
    D_800B520E = v;
    D_800B5206[0] = v;
}


extern s8 D_800B5321, D_800B5323;

/* Screen handler 5 (Support_main_menu_step jumps here when scene flag 0x24 is set): Roll hands over the Splash Mine. Step 0 starts
 * SUPPORT_TEXT entry 0x1E (STFF_FD.MSG, Roll's Splash Mine talk: it sets flags 0x46 and 0x4CB, docs/pc-playthrough.md), step 1 waits
 * until D_80098A58 is not negative, step 2 counts; step 3 puts the player at start 8, stores 0xB (the Splash Mine's weapon slot 11) in
 * D_800B5320 / D_800B5322 and 1 in D_800B5321 / D_800B5323 / D_800B55FE / D_800B55FF, syncs the player sounds, refills the selected
 * weapon and moves on to handler 2 (Leave). Every call ends with Support_draw_frame. Name source: behaviour + message (m7-stgapply73 r1). */
void Support_roll_splash_mine_step(void) {
    u8 *step = &Support_state_block[1];
    s32 cur = *step;

    switch ((u8)cur) {
    case 0:
        Moji_start_slot_message(0, SUPPORT_TEXT, 0x1E);
        (*step)++;
        break;
    case 1:
        if (D_80098A58 < 0) {
            break;
        }
    case 2:
        *step = cur + 1;
        break;
    case 3:
        Support_set_player_start(8);
        D_800B5322[0] = 0xB;
        D_800B5320 = 0xB;
        D_800B5323 = 1;
        D_800B5321 = 1;
        D_800B55FE = 1;
        D_800B55FF = 1;
        Stage_sync_player_sounds();
        Player_refill_selected_weapon();
        *(s32 *)Support_state_block = 2; /* PS1-layout: the index and the step bytes as one word */
        break;
    }
    Support_draw_frame();
}
