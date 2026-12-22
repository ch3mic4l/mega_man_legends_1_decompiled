#include "common.h"
#include "gamehelpers.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "ps1ops.h"
#include "psyq/libc.h"
#include "psyq/libgpu.h"
#include "psyq/libgte.h"
#include "mojislot.h"
#include "debugtext.h"
#include "cornerrec.h"
#include "playerpos.h"
#include "scene.h"
#include "movecheck.h"
#include "actorhelpers.h"
#include "plwork.h"
#include "stgqueue.h"
#include "actorhit.h"
#include "stgmove.h"
#include "startscr.h"
extern u32 D_80098934[]; /* address of the display buffer; extent unknown, incomplete array preserves absolute addressing */
#include "cdqueue.h"
#include "taskrec.h"
#include "sndseq.h"

/* The START screen's gauge and count, each read in place at every use through a view of the object that holds it (the player's record Player_work, Game_work Game_work): the
 * original (this unit is -G0) loads the address of each with its own `lui` at every access, which a struct member of a global gives and an element of an array of its own
 * (Player_life_max and the like) does not (cc1 keeps the array's address in a register). The asm names the three Player_life, Player_life_max and Game_start_count. */
typedef struct {
    u8 pad00[0x7C];
    u8 start_count; /* 0x7C, the count shown on the START screen (Game_start_count) */
} GAME_WORK_START;
PS1_LAYOUT(GAME_WORK_START, 0x7D);
#define PLAYER_LIFE (((PL_WORK *)Player_work)->life)
#define PLAYER_LIFE_MAX (((PL_WORK *)Player_work)->life_max)
#define START_COUNT (((GAME_WORK_START *)Game_work)->start_count)

extern u32 Moji_choice_word; /* the pad word of the START screen's choices (bits 0x10000, 0x40000, 0x80000 are tested; the low byte is the choice the third step stores) */

/* START step 1 draws the status strip and selects the next screen
 * from the message answer. With no answer pending, Select opens the
 * title-return confirmation and Start closes the menu. Returns zero
 * because it writes the next step directly. */
s32 Start_select_main_step(u32 *state_word) {
    s32 next_step;
    s32 message_flags;

    Start_status_strip_draw();
    PC_HOOK(save_choice, &D_80098A58);
    message_flags = D_80098A58;
    if (message_flags & 0x40000000) {
        switch (message_flags & 0xFF) {
        case 0: next_step = 2; break;
        case 1: next_step = 3; break;
        case 2: next_step = 4; break;
        case 3: next_step = 5; break;
        case 4: next_step = 6; break;
        case 5: next_step = 8; break;
        default: return 0;
        }
    } else {
        u32 pressed = Pad_state_port1_edge[0];

        if (pressed & 1) {
            next_step = 7;
        } else if (pressed & 8) {
            next_step = 8;
        } else {
            return 0;
        }
    }
    *state_word = next_step;
    return 0;
}

extern u16 Start_bar_row_by_slot[];
extern u8 Start_bar_table_column_1[];
s32 Start_cancel_check(void);

#define ST(i) (((u8 *)state_word)[i]) /* PS1-layout: the bytes of the state word's record (+1 the step, +4 the choice) */

/* Runs the START item list (entry 2 of Start_menu_step_handlers). Steps 0–2 load the text
 * and collect the choice in byte 4. Steps 3–4 gate and confirm shield repair,
 * weapon recharge, camouflage or temporary invulnerability (0x40–0x43).
 * Steps 5–6 wait for the window and return to the list, clearing the spent item
 * flag in step 6. Step 7 waits for the CD and clears the menu state. */
s32 Start_choice_list_step(u32 *state_word) {
    u8 *player = Player_work;

    switch ((s8)ST(1)) {
    case 0:
        Moji_work_stop_all();
        Screen_fx_stop(-1);
        Cd_enqueue_6(0xCC);
        ST(1)++;
        break;
    case 1:
        if (Cd_is_busy() == 0) {
            Cd_enqueue_7_file(0x16);
            Moji_start_slot_message(1, START_TEXT, 0x14);
            ST(1)++;
        }
        break;
    case 2:
        if (D_80098A58 & 0x40000000) {
            /* u8 kept: widening `answer` to u32/s32 gives 1 differing line (formlint) */
            u8 answer = Moji_choice_word;

            ST(4) = answer;
            if (answer != 0xFF) {
                Sound_queue_command(0x82, 1, 0);
                D_80098A58 |= 0x4000;
                ST(1)++;
            } else {
                Sound_queue_command(0x83, 1, 0);
            }
        } else if (Start_cancel_check() != 0) {
            ST(1) += 5;
        } else {
            Start_choice_cycle(state_word);
        }
        break;
    case 3:
        switch (ST(4)) {
        case 0x40:
            if (Hud_get_life_gauge_close_inhibit() == 0) {
                Moji_start_slot_message(0, START_TEXT, 0x58);
                ST(1) += 2;
            } else {
                Moji_start_slot_message(0, START_TEXT, 0x50);
                ST(1)++;
            }
            break;
        case 0x41: {
            /* (s8) kept: without it 44 differing lines (1140 -> 1144 B) (formlint) */
            s32 slot_index = (s8)((PL_WORK *)player)->f172;
            s32 table_offset = Start_bar_row_by_slot[slot_index] * 20; /* PS1-layout: the byte offset of the slot's row of Start_bar_table_column_1 (20 bytes a row) */
            u8 *player_row;
            u8 *list_table;

            player_row = player + Player_row_offset(slot_index); /* PS1-layout: per-player words 8 bytes apart */
            list_table = Start_bar_table_column_1;
            if ((list_table + table_offset)[(s8)player_row[0x4F5]] == 0xFF) {
                Moji_start_slot_message(0, START_TEXT, 0x3B);
                ST(1) += 2;
            } else if (Weapon_get_slot_max_charge(player, slot_index) == *(s16 *)(player_row + 0x4FA)) {
                Moji_start_slot_message(0, START_TEXT, 0x3A);
                ST(1) += 2;
            } else {
                Moji_start_slot_message(0, START_TEXT, 0x52);
                ST(1)++;
            }
            break;
        }
        case 0x42:
            Moji_start_slot_message(0, START_TEXT, 0x54);
            ST(1)++;
            break;
        case 0x43:
            Moji_start_slot_message(0, START_TEXT, 0x56);
            ST(1)++;
            break;
        default:
            if (ST(4) < 0x58) {
                Moji_start_slot_message(0, START_TEXT, 0x5A);
            } else {
                Moji_start_slot_message(0, START_TEXT, 0x5B);
            }
            ST(1) += 2;
            break;
        }
        break;
    case 4:
        if (D_80098A58 & 0x40000000) {
            if ((D_80098A58 & 0xFF) == 0) {
                switch (ST(4)) {
                case 0x40:
                    Moji_start_slot_message(0, START_TEXT, 0x51);
                    Hud_life_gauge_release_hold();
                    *(u16 *)&ST(0xC) = 0x540; /* PS1-layout */
                    break;
                case 0x41:
                    Moji_start_slot_message(0, START_TEXT, 0x53);
                    Player_refill_selected_weapon();
                    *(u16 *)&ST(0xC) = 0x541; /* PS1-layout */
                    break;
                case 0x42:
                    Moji_start_slot_message(0, START_TEXT, 0x55);
                    Player_set_camouflage_timer(0x708);
                    *(u16 *)&ST(0xC) = 0x542; /* PS1-layout */
                    break;
                case 0x43:
                    Moji_start_slot_message(0, START_TEXT, 0x57);
                    Player_set_invulnerability_timer(0x384);
                    *(u16 *)&ST(0xC) = 0x543; /* PS1-layout */
                    break;
                }
                ST(1) += 2;
            } else {
                ST(1)++;
            }
        }
        break;
    case 5:
    case 6:
        if (!(D_80098A58 & 0x08000000)) {
            if ((s8)ST(1) == 6) {
                Sce_flag_clear(*(u16 *)&ST(0xC)); /* PS1-layout */
            }
            D_80098A58 &= ~0x4000;
            ST(1) = 2;
        }
        break;
    case 7:
        if (Cd_is_busy() == 0) {
            *state_word = 0;
        }
        break;
    }
    return 0;
}

extern u8 Start_screen_choice; /* the byte at +2 of the START screen's answer halfword pair next to Moji_choice_word: the choice of this screen */
void Start_choice_refill_life(u32 *state_word);
void Start_choice_toggle_setting(u32 *state_word);
void Start_choice_show_message(u32 *state_word);
void Start_choice_open_support(u32 *state_word);
void Start_choice_show_if_unlocked(u32 *state_word);

/* Runs the START choice menu entered with L2 and CROSS. Queues the menu, waits for a text answer
 * while allowing cancel, then sends the selected entry to its handler. Byte 1 is the menu step
 * and byte 4 holds the selected entry. */
s32 Start_step_choice_menu(u32 *state_word) {
    s32 message;

    switch ((s8)ST(1)) {
    case 0:
        Moji_work_stop_all();
        Screen_fx_stop(-1);
        Cd_enqueue_6(0xCC);
        ST(1)++;
        break;
    case 1:
        if (Cd_is_busy() == 0) {
            Cd_enqueue_7_file(0x16);
            Moji_start_slot_message(1, START_TEXT, 0x19);
            Screen_fx_start(0, 0x20002);
            ST(1)++;
        }
        break;
    case 2:
        if (D_80098A58 & 0x40000000) {
            ST(1) = (s8)ST(1) + 1;
            ST(4) = Start_screen_choice;
            goto choice;
        }
        if (Start_cancel_check() != 0) {
            *state_word = 0;
        } else {
            Start_choice_cycle(state_word);
        }
        break;
    case 3:
choice:
        switch (ST(4)) {
        case 0:
            Start_choice_refill_life(state_word);
            return 0;
        case 1:
        case 2:
        case 3:
        case 4:
            Start_choice_toggle_setting(state_word);
            return 0;
        /* codegen: the three arms that call Start_choice_show_message share one tail (`message` into ST(5), then the call and the return); direct stores and calls in each arm differ by 20 lines (score 410) */
        case 5:
            message = 0x45;
            goto code_set;
        case 6:
        case 7:
        case 8:
            message = 0x46;
            goto code_set;
        case 9:
        case 10:
        case 11:
        case 13:
            message = 0x47;
code_set:
            ST(5) = message;
            Start_choice_show_message(state_word);
            return 0;
        case 12:
            Start_choice_open_support(state_word);
            return 0;
        case 14:
        case 15:
        case 16:
        case 17:
            Start_choice_show_if_unlocked(state_word);
            break;
        }
        break;
    }
    return 0;
}


/* START choice 0. Check the unlock flag, current life and refill units,
 * then ask for confirmation. Spend the available units to refill life,
 * at most to the maximum, and return to the choices once the message closes. */
void Start_choice_refill_life(u32 *state_word) {
    switch ((s8)ST(2)) {
    case 0:
        if (Sce_flag_test(0x524) == 0) {
            Sound_queue_command(0x83, 1, 0);
            ST(2) += 2;
            return;
        }
        if (PLAYER_LIFE == PLAYER_LIFE_MAX) {
            Sound_queue_command(0x82, 1, 0);
            Moji_start_slot_message(0, START_TEXT, 0x40);
            ST(2) += 2;
            return;
        }
        if (START_COUNT == 0) {
            Sound_queue_command(0x82, 1, 0);
            Moji_start_slot_message(0, START_TEXT, 0x41);
            ST(2) += 2;
            return;
        }
        Moji_start_slot_message(0, START_TEXT, 0x42);
        ST(2)++;
        return;
    case 1:
        if (D_80098A58 & 0x40000000) {
            if ((D_80098A58 & 0xFF) == 0) {
                if (START_COUNT < ((PLAYER_LIFE_MAX - ((u16)PLAYER_LIFE & 0xF0)) >> 4)) {
                    Moji_start_slot_message(0, START_TEXT, 0x44);
                    PLAYER_LIFE = ((u16)PLAYER_LIFE & 0xF0) + START_COUNT * 0x10;
                    START_COUNT = 0;
                } else {
                    Moji_start_slot_message(0, START_TEXT, 0x43);
                    START_COUNT -= (PLAYER_LIFE_MAX - ((u16)PLAYER_LIFE & 0xF0)) >> 4;
                    PLAYER_LIFE = PLAYER_LIFE_MAX;
                }
            }
            ST(2)++;
        }
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            ST(1) = 2;
            ST(2) = 0;
        }
        break;
    }
}

extern s8 Player_headgear_setting[]; /* mode 9's byte */
extern u8 Player_start_setting_flags[]; /* modes 10 (mask 0x02) and 11 (mask 0x01) */
extern s8 D_800B531C[]; /* mode 12's byte */
extern u8 Start_choice_flag_offsets[]; /* a byte table: the scene flag base (the flag is +0x520) of each choice */

/* The choice handler of Start_step_choice_menu for the choices 1 to 4 (the four player settings; its own step in byte 2): 0 asks the scene flag 0x520 + Start_choice_flag_offsets[choice] (Sce_flag_test): clear sounds the
 * error cue 0x83 and goes on by 2; set opens the START_TEXT message that tells the setting (choice 1 Player_headgear_setting: 0x32 off, 0x33 on; 2 bit 1 of Player_start_setting_flags: 0x38, 0x39; 3 bit 0 of Player_start_setting_flags: 0x34, 0x35;
 * 4 D_800B531C: 0x48, 0x49) and goes on by 1. Step 1, when a window has an answer (D_80098A58 bit 30; with the low byte zero) turns the setting round with a message (choice 1 toggles Player_headgear_setting with
 * 0x3C / 0x3D, 2 bit 1 of Player_start_setting_flags with 0x3E / 0x3F, 3 bit 0 of Player_start_setting_flags with 0x36 / 0x37, 4 clears D_800B531C with 0x4B or sets it from the sum of the scene flags 0x53A..0x53C with 0x4A) and
 * goes on by 1. Step 2 waits until the window's answer bit 27 is gone and sends the screen back to its sub-step 2. Returns nothing. */
void Start_choice_toggle_setting(u32 *state_word) {
    u8 *setting_byte; /* codegen: a pointer set after the message call (lui; addiu), as the original does */
    s8 *setting_level;

    switch ((s8)ST(2)) {
    case 0:
        if (Sce_flag_test(Start_choice_flag_offsets[ST(4)] + 0x520) != 0) {
            switch (ST(4)) {
            case 1:
                if (Player_headgear_setting[0] != 0) {
                    Moji_start_slot_message(0, START_TEXT, 0x33);
                } else {
                    Moji_start_slot_message(0, START_TEXT, 0x32);
                }
                break;
            case 2:
                if ((Player_start_setting_flags[0] & 2)) {
                    Moji_start_slot_message(0, START_TEXT, 0x39);
                } else {
                    Moji_start_slot_message(0, START_TEXT, 0x38);
                }
                break;
            case 3:
                if ((Player_start_setting_flags[0] & 1)) {
                    Moji_start_slot_message(0, START_TEXT, 0x35);
                } else {
                    Moji_start_slot_message(0, START_TEXT, 0x34);
                }
                break;
            case 4:
                if (D_800B531C[0] != 0) {
                    Moji_start_slot_message(0, START_TEXT, 0x49);
                } else {
                    Moji_start_slot_message(0, START_TEXT, 0x48);
                }
                break;
            }
            ST(2)++;
            return;
        }
        Sound_queue_command(0x83, 1, 0);
        ST(2) += 2;
        return;
    case 1:
        if (D_80098A58 & 0x40000000) {
            if ((D_80098A58 & 0xFF) == 0) {
                switch (ST(4)) {
                case 1:
                    if (Player_headgear_setting[0] != 0) {
                        Moji_start_slot_message(0, START_TEXT, 0x3D);
                    } else {
                        Moji_start_slot_message(0, START_TEXT, 0x3C);
                    }
                    setting_byte = (u8 *)Player_headgear_setting;
                    *setting_byte ^= 1;
                    break;
                case 2:
                    if ((Player_start_setting_flags[0] & 2)) {
                        Moji_start_slot_message(0, START_TEXT, 0x3F);
                    } else {
                        Moji_start_slot_message(0, START_TEXT, 0x3E);
                    }
                    setting_byte = Player_start_setting_flags;
                    *setting_byte ^= 2;
                    break;
                case 3:
                    if ((Player_start_setting_flags[0] & 1)) {
                        Moji_start_slot_message(0, START_TEXT, 0x37);
                    } else {
                        Moji_start_slot_message(0, START_TEXT, 0x36);
                    }
                    setting_byte = Player_start_setting_flags;
                    *setting_byte ^= 1;
                    break;
                case 4:
                    setting_level = D_800B531C;
                    if (*setting_level != 0) {
                        Moji_start_slot_message(0, START_TEXT, 0x4B);
                        *setting_level = 0;
                    } else {
                        Moji_start_slot_message(0, START_TEXT, 0x4A);
                        *setting_level = Sce_flag_test(0x53A) + Sce_flag_test(0x53B) + Sce_flag_test(0x53C);
                    }
                    break;
                }
            }
            ST(2)++;
        }
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            ST(1) = 2;
            ST(2) = 0;
        }
        break;
    }
}

/* Checks the choice's unlock flag, then toggles mode 10 and announces
 * the new setting. A locked choice plays the error cue. Once the
 * message clears, the menu returns to state 2, step 0. */
void Start_choice_toggle_mode10(u32 *state_word) {
    switch ((s8)ST(2)) {
    case 0:
        if (Sce_flag_test(Start_choice_flag_offsets[ST(4)] + 0x520) != 0) {
            if ((Player_start_setting_flags[0] & 2)) {
                Moji_start_slot_message(0, START_TEXT, 0x3F);
            } else {
                Moji_start_slot_message(0, START_TEXT, 0x3E);
            }
            Player_start_setting_flags[0] ^= 2;
        } else {
            Sound_queue_command(0x83, 1, 0);
        }
        ST(2)++;
        break;
    case 1:
        if ((D_80098A58 & 0x08000000) == 0) {
            ST(1) = 2;
            ST(2) = 0;
        }
        break;
    }
}


/* For choices 5–11 and 13, plays the accept or error cue according to
 * the unlock flag. The caller supplies the message in state byte 5.
 * Once the message window clears, returns the menu to its choice step. */
void Start_choice_show_message(u32 *state_word) {
    switch ((s8)ST(2)) {
    case 0:
        if (Sce_flag_test(Start_choice_flag_offsets[ST(4)] + 0x520) != 0) {
            Sound_queue_command(0x82, 1, 0);
            Moji_start_slot_message(0, START_TEXT, ST(5));
        } else {
            Sound_queue_command(0x83, 1, 0);
        }
        ST(2)++;
        break;
    case 1:
        if (!(D_80098A58 & 0x08000000)) {
            ST(1) = 2;
            ST(2) = 0;
        }
        break;
    }
}

extern s8 D_800C1B11; /* Game_work + 1: the sub-state */
extern u32 D_80098958;
void Sound_wait_for_fade_and_key_off(void);
void Music_request_area_sequence_change(void);
void Stage_idx_save_choices(void);
void Sound_key_off_voices_15_to_23(void);
s32 Start_choice_find_support_destination(u8 *game);

/* START choice 12 opens the support screen when the unlock flag and destination allow it.
 * Replies use START_TEXT entries 0x4C to 0x4F. On acceptance, save the old stage choices,
 * install the destination stage and area, then enter Support_screen_state at sub-step 2. */
void Start_choice_open_support(u32 *state_word) {
    u8 *game = (u8 *)Game_work; /* PS1-layout: Game_work as bytes */

    switch ((s8)ST(2)) {
    case 0:
        if (Sce_flag_test(Start_choice_flag_offsets[ST(4)] + 0x520) != 0) {
            Sound_queue_command(0x82, 1, 0);
            Moji_start_slot_message(0, START_TEXT, 0x4C);
            ST(2)++;
        } else {
            Sound_queue_command(0x83, 1, 0);
            ST(1) = 2;
            ST(2) = 0;
        }
        break;
    case 1:
        switch (Start_choice_find_support_destination(game)) {
        case 0:
            Moji_start_slot_message(0, START_TEXT, 0x4D);
            ST(2) += 2;
            break;
        case 1:
            Moji_start_slot_message(0, START_TEXT, 0x4E);
            ST(2)++;
            break;
        case 2:
            Moji_start_slot_message(0, START_TEXT, 0x4F);
            ST(2)++;
            break;
        }
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            ST(1) = 2;
            ST(2) = 0;
        }
        break;
    case 3:
        if (!(D_80098A58 & 0x08000000)) {
            Stage_idx_save_choices();
            game[0x50] = game[0x79]; /* PS1-layout: Game_work bytes */
            game[0x51] = game[0x7A];
            Fade_start_task(0x17);
            Sound_request_mix_fade(0x10);
            ST(2)++;
        }
        break;
    case 4:
        Sound_wait_for_fade_and_key_off();
        Sound_stop_used_slots();
        Sound_key_off_voices_15_to_23();
        D_80098958 |= 0x800;
        Music_request_area_sequence_change();
        Stage_main_step();
        Stage_enter_selected_area();
        Game_work[0] = 5;
        D_800C1B11 = 2;
        break;
    }
}

/* Checks for an active support car and a destination allowed by the current stage, area and flags.
 * On success, writes the destination stage and area at Game_work +0x79 and +0x7A and returns 0.
 * Returns 1 for an unlisted stage and 2 when the car or a destination is unavailable. */
s32 Start_choice_find_support_destination(u8 *game) {
    s32 result; /* codegen: the 0 is set before the stores, so each case keeps its own `move v0,zero` and only the two byte stores are cross-jumped into one tail */

    if (((s8 *)game)[0x78] == 0) { /* PS1-layout: Game_work bytes */
        return 2;
    }
    switch ((s8)(game[0x50] - 3)) { /* PS1-layout */
    case 0:
    case 24:
        if (Sce_flag_test(0x318) != 0 && ((s8 *)game)[0x51] < 3) { /* PS1-layout */
            if (Sce_flag_test(0x55) != 0) {
                game[0x79] = 0x1B; /* PS1-layout */
            } else {
                game[0x79] = 3; /* PS1-layout */
            }
            game[0x7A] = 1; /* PS1-layout */
            return 0;
        }
        return 2;
    case 2:
        if (Sce_flag_test(0x319) != 0) {
            result = 0;
            game[0x79] = 5; /* PS1-layout */
            game[0x7A] = 0; /* PS1-layout */
            return result;
        }
        return 2;
    case 3:
        if (Sce_flag_test(0x31A) != 0) {
            result = 0;
            game[0x79] = 6; /* PS1-layout */
            game[0x7A] = 0; /* PS1-layout */
            return result;
        }
        return 2;
    case 5:
        if (Sce_flag_test(0x31B) != 0 && (((s8 *)game)[0x51] < 3 || ((s8 *)game)[0x51] == 5)) { /* PS1-layout */
            result = 0;
            game[0x79] = 8; /* PS1-layout */
            game[0x7A] = 0; /* PS1-layout */
            return result;
        }
        return 2;
    case 9:
        if (Sce_flag_test(0x31C) != 0 && ((s8 *)game)[0x51] == 0) { /* PS1-layout */
            result = 0;
            game[0x79] = 0xC; /* PS1-layout */
            game[0x7A] = 0; /* PS1-layout */
            return result;
        }
        return 2;
    case 12:
        if (Sce_flag_test(0x31A) != 0) {
            result = 0;
            game[0x79] = 6; /* PS1-layout */
            game[0x7A] = 0; /* PS1-layout */
            return result;
        }
        return 2;
    case 15:
        if (Sce_flag_test(0x31F) != 0) {
            result = 0;
            game[0x79] = 0x12; /* PS1-layout */
            game[0x7A] = 0; /* PS1-layout */
            return result;
        }
        return 2;
    case 22:
        if (Sce_flag_test(0x31D) != 0 && ((s8 *)game)[0x51] >= 2) { /* PS1-layout */
            game[0x79] = 0x19; /* PS1-layout: Game_work bytes */
            game[0x7A] = 3; /* PS1-layout */
            return 0;
        }
        return 2;
    default:
        return 1;
    }
}

/* Choices 14 through 17 can open START message 0x47 if any of their
 * three scene flags is set. Plays a cue for either result and returns
 * to the list once the window closes. */
void Start_choice_show_if_unlocked(u32 *state_word) {
    switch ((s8)ST(2)) {
    case 0:
        if (Sce_flag_test(Start_choice_flag_offsets[ST(4)] + 0x520) != 0 || Sce_flag_test(Start_choice_flag_offsets[ST(4)] + 0x521) != 0 || Sce_flag_test(Start_choice_flag_offsets[ST(4)] + 0x522) != 0) {
            Sound_queue_command(0x82, 1, 0);
            Moji_start_slot_message(0, START_TEXT, 0x47);
        } else {
            Sound_queue_command(0x83, 1, 0);
        }
        ST(2)++;
        break;
    case 1:
        if (!(D_80098A58 & 0x08000000)) {
            ST(1) = 2;
            ST(2) = 0;
        }
        break;
    }
}

void Start_buster_bars_draw(void);
extern u32 Start_menu_step[];
void Start_buster_bars_sum(u32 *state_word);

/* A message step of the START screen (a step routine through Start_menu_step_handlers, state word `state_word`, sub-step in byte 1): sub-step 0 prepares the screen (Moji_work_stop_all, Screen_fx_stop(-1),
 * Cd_enqueue_6) and 1 opens message 0x1D, starts the screen effect 0x20007 and draws (Start_buster_bars_draw) once the CD queue is idle. Sub-step 2 each frame: answer 2 in a window with
 * bits 30 and 27 (flags & 0x480000FF == 0x48000002) queues Cd_enqueue_6(0x16) and goes on; otherwise, while no window is open (bit 27 clear), the pad word Moji_choice_word picks which
 * button bit counts (bit 16 set: 0x40000, else 0x80000) and when it is down Start_buster_bars_begin_blend runs; then it draws and runs Start_choice_cycle. Sub-step 3 waits for the CD queue and
 * ends the screen by clearing the state word. Always returns 0. The screen is not identified, so the name stays. */
s32 Start_buster_screen_step(u32 *state_word) {
    u8 *state = (u8 *)state_word;

    switch ((s8)state[1]) {
    case 0:
        Moji_work_stop_all();
        Screen_fx_stop(-1);
        Cd_enqueue_6(0xCD);
        state[1]++;
        break;
    case 1:
        if (Cd_is_busy() == 0) {
            Cd_enqueue_7_file(0x16);
            Moji_start_slot_message(0, START_TEXT, 0x1D);
            Screen_fx_start(2, 0x20007);
            Start_buster_bars_draw();
            state[1]++;
        }
        break;
    case 2:
        if ((D_80098A58 & 0x480000FF) == 0x48000002) {
            Cd_enqueue_6(0x16);
            state[1]++;
        } else {
            if (!(D_80098A58 & 0x08000000)) {
                u32 pad = Moji_choice_word;
                u32 mask = pad & 0x10000; /* the bit test and the mask share one variable: that gives the original's register */

                if (mask == 0) {
                    mask = 0x80000;
                } else {
                    mask = 0x40000;
                }

                if (pad & mask) {
                    Start_buster_bars_begin_blend(state_word);
                }
            }
            Start_buster_bars_draw();
            Start_choice_cycle(state_word);
        }
        break;
    case 3:
        if (Cd_is_busy() == 0) {
            *state_word = 0;
        }
        break;
    }
    return 0;
}

/* Start a bar transition from the values currently drawn by Start_buster_bars_blend.
 * Save the displayed cell values as the start of the blend and set its counter to 3. */
void Start_buster_bars_begin_blend(u32 *state_word) {
    u8 *bars = (u8 *)state_word;

    /* PS1-layout: the state word's record, bytes +6 and +0x10 .. +0x35 (ten copies, each source 2 bytes above its destination) */
    bars[6] = 3;
    bars[0x10] = bars[0x12];
    bars[0x13] = bars[0x15];
    bars[0x18] = bars[0x1A];
    bars[0x1B] = bars[0x1D];
    bars[0x20] = bars[0x22];
    bars[0x23] = bars[0x25];
    bars[0x28] = bars[0x2A];
    bars[0x2B] = bars[0x2D];
    bars[0x30] = bars[0x32];
    bars[0x33] = bars[0x35];
}

void Start_weapon_charge_draw(s32 n);

/* A START-screen helper (state word `state_word`, whose record holds five pairs of "from" (+0x10, +0x13, ...) and "to" cells (+0x11, +0x14, ...) and the blended results in front of them): with the
 * step counter in byte 6 (signed) non-zero, every result cell (+0x12, +0x15, +0x1A, +0x1D, +0x22, +0x25, +0x2A, +0x2D, +0x32, +0x35) is the "to" cell minus ((to - from) * counter >> 2) and the
 * counter is stepped down once (after the last cell); with it zero the results are the "to" cells. Then mode == 0 draws the eight cells +0x12 ... +0x2D with Start_bar_draw (x 0xCB, rows 0x28,
 * 0x32, 0x3C, 0x46 and the which flag 0 / 1), else the five cells +0x12, +0x1A, +0x22, +0x2A, +0x32 with their flags (+0x16, ...) through Start_buster_bar_draw (x 0xA4, rows 0x9E, 0xA8, 0xB2, 0xBC, 0xC6) and, when
 * byte 5 is non-zero, Start_weapon_charge_draw(byte 5). */
void Start_buster_bars_blend(u32 *state_word, s32 mode) {
    s32 last; /* artificial local: the last cell's byte (ST(0x34)) is read once into a register, as the original does (the same ST() expression twice gives a second load) */
    s8 count = ST(6);

    if (count != 0) {
        ST(0x12) = ST(0x11) - (((ST(0x11) - ST(0x10)) * count) >> 2);
        ST(0x15) = ST(0x14) - (((ST(0x14) - ST(0x13)) * (s8)ST(6)) >> 2);
        ST(0x1A) = ST(0x19) - (((ST(0x19) - ST(0x18)) * (s8)ST(6)) >> 2);
        ST(0x1D) = ST(0x1C) - (((ST(0x1C) - ST(0x1B)) * (s8)ST(6)) >> 2);
        ST(0x22) = ST(0x21) - (((ST(0x21) - ST(0x20)) * (s8)ST(6)) >> 2);
        ST(0x25) = ST(0x24) - (((ST(0x24) - ST(0x23)) * (s8)ST(6)) >> 2);
        ST(0x2A) = ST(0x29) - (((ST(0x29) - ST(0x28)) * (s8)ST(6)) >> 2);
        ST(0x2D) = ST(0x2C) - (((ST(0x2C) - ST(0x2B)) * (s8)ST(6)) >> 2);
        ST(0x32) = ST(0x31) - (((ST(0x31) - ST(0x30)) * (s8)ST(6)) >> 2);
        last = ST(0x34);
        ST(0x35) = last - (((last - ST(0x33)) * (s8)ST(6)) >> 2);
        ST(6)--;
    } else {
        ST(0x12) = ST(0x11);
        ST(0x15) = ST(0x14);
        ST(0x1A) = ST(0x19);
        ST(0x1D) = ST(0x1C);
        ST(0x22) = ST(0x21);
        ST(0x25) = ST(0x24);
        ST(0x2A) = ST(0x29);
        ST(0x2D) = ST(0x2C);
        ST(0x32) = ST(0x31);
        ST(0x35) = ST(0x34);
    }
    if (mode == 0) {
        Start_bar_draw(0xCB, 0x28, ST(0x12), 0);
        Start_bar_draw(0xCB, 0x28, ST(0x15), 1);
        Start_bar_draw(0xCB, 0x32, ST(0x1A), 0);
        Start_bar_draw(0xCB, 0x32, ST(0x1D), 1);
        Start_bar_draw(0xCB, 0x3C, ST(0x22), 0);
        Start_bar_draw(0xCB, 0x3C, ST(0x25), 1);
        Start_bar_draw(0xCB, 0x46, ST(0x2A), 0);
        Start_bar_draw(0xCB, 0x46, ST(0x2D), 1);
        return;
    }
    Start_buster_bar_draw(0xA4, 0x9E, ST(0x12), ST(0x16));
    Start_buster_bar_draw(0xA4, 0xA8, ST(0x1A), ST(0x1E));
    Start_buster_bar_draw(0xA4, 0xB2, ST(0x22), ST(0x26));
    Start_buster_bar_draw(0xA4, 0xBC, ST(0x2A), ST(0x2E));
    Start_buster_bar_draw(0xA4, 0xC6, ST(0x32), ST(0x36));
    if (ST(5) != 0) {
        Start_weapon_charge_draw(ST(5));
    }
}

/* A START-screen helper: calls Start_buster_bars_sum and then Start_buster_bars_blend(.., 0) with the state word Start_menu_step (the word the step routines of Start_menu_step_handlers get). Start_buster_bars_sum clears eight bytes of the state word and feeds each player's entry byte to Start_buster_bars_add_equipped / Start_buster_bars_add_preview; Start_buster_bars_blend blends the five cell pairs of the record toward their targets and draws them (the screen is not identified). */
void Start_buster_bars_draw(void) {
    Start_buster_bars_sum(Start_menu_step);
    Start_buster_bars_blend(Start_menu_step, 0);
}

/* The START screen's step for the D-pad down press (the START-DOWN variant; a step routine through Start_menu_step_handlers, state word `state_word`, sub-step in byte 1, jump table jtbl_8001134C): 0 prepares
 * (closes the windows, stops the screen effects, queues the CD read 0xCD); 1 waits for the CD, queues file 0x16, opens the first message (0x5C or 0x5D by player byte +0x170), and unless a window
 * is up (D_80098A58 bit 26) the second (0x2F), starts the four screen effects (0x2001C only when player byte +0x172 is 0, 0x20009, 0x20017, 0x20008) and draws (Start_load_bar_targets); 2 reads the
 * window's answer (D_80098A58 bit 30, low byte): 0 and 2 sound and go on (2 also re-queues the CD read 0x16), 1 starts the message of the player's slot (0x61, 0x60, 0x5E or 0x5F, toggling
 * player bytes +0x44F and +0x170), no answer runs Start_choice_cycle; 3 is the choice list (Start_choice_index picks the entry, Sce_flag_test asks whether it exists, the effects 0x2000x / 0x2001C / 0x20016
 * are its cursor, Moji_choice_word bit 18 runs Start_buster_bars_begin_blend, an answer starts the entry's message 0xE4 + choice, the pad buttons 0x1008 leave); 4 and 5 wait for window bit 27 to clear and go back to
 * 3 and 1; 6 waits for the CD and clears the state word. Always returns 0. Tested by src/pc/functest/Start_down_menu_step.c. */
extern u8 Start_choice_index;

/* FAKEMATCH(D12, narrow-latch, edited body): identical effect calls keep pl in s1 (F2, 2026-11-18); the register-only u16 position copies a u8, range 0..255 (P-Q1, 2026-11-29). */
s32 Start_down_menu_step(u32 *state_word) {
    u32 list_pos;
    PL_WORK *pl = (PL_WORK *)Player_work;
    u32 pad = Pad_state_port1_edge[0];
    s32 flags;

    switch ((s8)ST(1)) {
    case 0:
        Moji_work_stop_all();
        Screen_fx_stop(-1);
        Cd_enqueue_6(0xCD);
        ST(5) = 0;
        ST(1)++;
        break;
    case 1:
        if (Cd_is_busy() != 0) {
            return 0;
        }
        Cd_enqueue_7_file(0x16);
        if (pl->f170 != 0) {
            Moji_start_slot_message(0, START_TEXT, 0x5C);
        } else {
            Moji_start_slot_message(0, START_TEXT, 0x5D);
        }
        if ((D_80098A58 & 0x04000000) == 0) {
            Moji_start_slot_message(1, START_TEXT, 0x2F);
            if ((s8)pl->f172 == 0) {
                Screen_fx_start(0, 0x2001C);
            }
            Screen_fx_start(1, 0x20009);
            Screen_fx_start(2, 0x20017);
            Screen_fx_start(3, 0x20008);
            Start_load_bar_targets(state_word, 0);
        }
        Start_buster_bars_blend(state_word, 1);
        ST(1)++;
        break;
    case 2:
        flags = D_80098A58;
        if (flags & 0x40000000) {
            u32 ans = flags & 0xFF; /* Answer byte. Without the mask: 29 differing lines, 1256 -> 1252 B. */
            switch (ans) {
            case 0:
                Sound_queue_command(0x82, 1, 0);
                ST(1)++;
                break;
            case 1: {
                s32 slot = (s8)pl->f172; /* Signed slot. Without the cast: 1 differing line. */

                if (slot == 0) {
                    Moji_start_slot_message(0, START_TEXT, 0x61);
                } else if ((s8)pl->f44E <= 0) {
                    Moji_start_slot_message(0, START_TEXT, 0x60);
                } else if (pl->f44F == 0) {
                    Moji_set_call_index(slot + 0x80);
                    Moji_start_slot_message(0, START_TEXT, 0x5E);
                    pl->f44F = 1;
                    pl->f170 = pl->f172;
                } else {
                    Moji_start_slot_message(0, START_TEXT, 0x5F);
                    pl->f44F = 0;
                    pl->f170 = 0;
                }
                ST(1) += 3;
                break;
            }
            case 2:
                Sound_queue_command(0x83, 1, 0);
                Moji_work_stop_all();
                Screen_fx_stop(-1);
                Cd_enqueue_6(0x16);
                ST(1) += 4;
                break;
            }
        } else {
            Start_choice_cycle(state_word);
        }
        Start_buster_bars_blend(state_word, 1);
        break;
    case 3:
        {
            s32 choice = Start_choice_index;
            u16 pos = choice; /* Register copy of the unsigned choice byte. As u32 or s32: 27 differing lines, 1256 -> 1252 B. */

            ST(4) = choice;
            ST(5) = pos;
            if (pos != 0) {
                ST(5) = choice + 1;
            }
        }
        list_pos = ST(5);
        if (ST(4) < 0xD && Sce_flag_test(list_pos + 0x4C0) != 0) {
            Screen_fx_start(1, ST(4) + 9 | 0x20000);
            if ((s8)pl->f172 == list_pos) {
                if (pl) {
                    Screen_fx_start(0, 0x2001C);
                } else {
                    Screen_fx_start(0, 0x2001C);
                }
            } else {
                Screen_fx_stop(0);
            }
            Start_load_bar_targets(state_word, list_pos);
        } else {
            ST(5) = 0;
            Screen_fx_start(1, 0x20016);
            Screen_fx_stop(0);
            Start_load_bar_targets(state_word, -1);
        }
        if (Moji_choice_word & 0x40000) {
            Start_buster_bars_begin_blend(state_word);
        }
        if (D_80098A58 & 0x40000000) {
            if (ST(4) == 0xD) {
                Sound_queue_command(0x82, 1, 0);
                ST(1) += 2;
            } else if (Sce_flag_test(list_pos + 0x4C0) != 0) {
                Sound_queue_command(0x82, 1, 0);
                Moji_start_slot_message(0, START_TEXT, ST(4) + 0xE4);
                ST(1)++;
            } else {
                Sound_queue_command(0x83, 1, 0);
            }
        } else if (pad & 0x1008) {
            Sound_queue_command(0x83, 1, 0);
            ST(1) += 2;
        } else {
            Start_choice_cycle(state_word);
        }
        Start_buster_bars_blend(state_word, 1);
        break;
    case 4:
        if (!(D_80098A58 & 0x08000000)) {
            ST(1) = 3;
            ST(2) = 0;
        }
        Start_buster_bars_blend(state_word, 1);
        break;
    case 5:
        if (!(D_80098A58 & 0x08000000)) {
            ST(1) = 1;
            ST(2) = 0;
        }
        Start_buster_bars_blend(state_word, 1);
        break;
    case 6:
        if (Cd_is_busy() == 0) {
            *state_word = 0;
        }
        break;
    default:
        break;
    }
    return 0;
}

extern u32 Pad_layout_message[]; /* a data word read as the message text address; unsized, so not gp-relative */

/* Runs the START pad layout screen while the CD loads its text.
 * On exit, applies the selected layout to the player's button masks before
 * clearing the menu state. */
s32 Start_pad_layout_step(u32 *state_word) {
    switch ((s8)ST(1)) {
    case 0:
        Moji_work_stop_all();
        Screen_fx_stop(-1);
        Cd_enqueue_6(0xCC);
        ST(1)++;
        break;
    case 1:
        if (Cd_is_busy() == 0) {
            Cd_enqueue_7_file(0x16);
            Moji_start_slot_message(0, Pad_layout_message[0], -1);
            ST(1)++;
        }
        break;
    case 2:
        if ((D_80098A58 & 0x40000000) || (Pad_state_port1_edge[0] & 8)) {
            if (Pad_state_port1_edge[0] & 8) {
                Sound_queue_command(0x83, 1, 0);
            }
            Moji_work_stop_all();
            Actor_pad_masks_load((CornerRec *)Player_work, Game_pad_mask_selection[0]);
            Cd_enqueue_6(0x16);
            ST(1)++;
        } else {
            Start_choice_cycle(state_word);
        }
        break;
    case 3:
        if (Cd_is_busy() == 0) {
            *state_word = 0;
        }
        break;
    }
    return 0;
}

extern u32 Start_title_confirm_prompt_1;
extern u32 Start_title_confirm_prompt_2;
void Title_run_task(void);
void Thread_request_reopen(void (*fn)(void));
void Card_clear_screen_work(void);
void Cd_enqueue_2(s32 file, s32 routine, s32 extra);

/* Offers two confirmations before returning from START to the title.
 * A declined answer closes the prompt. On confirmation, resets scene,
 * window and sound state, then schedules the title task. */
s32 Start_confirm_return_to_title(u32 *state_word) {
    u8 *state = (u8 *)state_word;
    s32 window_flags;

    Start_status_strip_draw();
    switch ((s8)state[1]) {
    case 0:
        Moji_start_slot_message(0, Start_title_confirm_prompt_1, -1);
        state[1]++;
        break;
    case 1:
        window_flags = D_80098A58;
        if (window_flags & 0x40000000) {
            if ((window_flags & 0xFF) == 0) {
                Moji_start_slot_message(0, Start_title_confirm_prompt_2, -1);
                state[1]++;
            } else {
                *state_word = 0;
            }
        }
        break;
    case 2:
        window_flags = D_80098A58;
        if (window_flags & 0x40000000) {
            if ((window_flags & 0xFF) != 0) {
                *state_word = 0;
            } else {
                Moji_work_stop_all();
                Player_clear_request();
                Screen_fx_clear_slots();
                Card_clear_screen_work();
                Sound_key_off_voices_15_to_23();
                Sound_stop_used_slots();
                Cd_enqueue_2(0, 1, 0);
                Sce_flag_clear(0x1FE);
                Title_task_rec.state_sub = 1;
                Thread_request_reopen(Title_run_task);
            }
        }
        break;
    }
    return 0;
}

/* A step of the START screen (Start_menu_snapshot holds the snapshot record `snap`): compares the snapshot's values (the halfword at +8 with Moji_scenario_short_list, the byte +0xA with
 * D_800B5602, the signed byte +0xB with D_800B5320) with the world; if any differ it runs Actor_action_flags_reset and Actor_action_set_flag0 on the player, asks for Pool_apply_flags(8, 0x80)
 * when the saved mode (+0xB) is not the player's current one (+0x170) and clears the player's +0x110. Always returns 1 (the step is done). */
/* FAKEMATCH(ps1-split, edited body): the snapshot's halfword at +8 and Moji_scenario_short_list's first two bytes are each read with one lhu through PS1_GET_BYTES_HALF (user 2026-11-19, R1); m7-bytepair3's FUNCTIONAL row (docs/hard/hard-m7-bytepair3.md); equiv: src/pc/functest/Start_reset_player_if_changed.c */
s32 Start_reset_player_if_changed(u8 *snap) {
    u8 *player = Player_work;

    /* PS1-layout: the snapshot bytes +8..+0xB */
    if (snap[0xB] != (s8)D_800B5320[0] || PS1_GET_BYTES_HALF(snap + 8) != PS1_GET_BYTES_HALF(Moji_scenario_short_list) /* one lhu each: the snapshot's +8 and the first two list bytes */ || snap[0xA] != Moji_scenario_short_list[2]) {
        Actor_action_flags_reset(player);
        Actor_action_set_flag0(player);
        if (snap[0xB] != ((PL_WORK *)player)->f170) {
            Pool_apply_flags(8, 0x80);
        }
        ((PL_WORK *)player)->f110 = 0;
    }
    return 1;
}

/* A START-screen helper (the sub-step that waits for the answer calls it): when the pad halfword Pad_state_port1_edge has bit 0x8 or 0x1000 it plays sound 0x83, closes the message windows, stops all screen
 * effects, queues CD command 0x16 and returns 1; else 0. */
s32 Start_cancel_check(void) {
    if (Pad_state_port1_edge[0] & 0x1008) {
        Sound_queue_command(0x83, 1, 0);
        Moji_work_stop_all();
        Screen_fx_stop(-1);
        Cd_enqueue_6(0x16);
        return 1;
    }
    return 0;
}

/* A START-screen helper (the waiting sub-steps call it): when the pad halfword Pad_state_port1_edge has bit 0x400 or 0x800 it plays sound 0x82, closes the message windows, stops all screen effects,
 * steps the choice (byte 0 of the state word, a signed byte) down for 0x400 (below 2 it becomes 6) or up for 0x800 (from 7 it becomes 2), and clears the sub-step (byte 1) and the halfword at +2. */
void Start_choice_cycle(u32 *state_word) {
    u32 pad = Pad_state_port1_edge[0];

    if (pad & 0xC00) {
        Sound_queue_command(0x82, 1, 0);
        Moji_work_stop_all();
        Screen_fx_stop(-1);
        if (pad & 0x400) {
            ST(0)--;
            if ((s8)ST(0) < 2) {
                ST(0) = 6;
            }
        } else {
            ST(0)++;
            if ((s8)ST(0) >= 7) {
                ST(0) = 2;
            }
        }
        ST(1) = 0;
        *(u16 *)&ST(2) = 0; /* PS1-layout */
    }
}

typedef struct {
    s8 key;
    u8 pad[7];
} PlOrderRow;
extern PlOrderRow Buster_part_stat4[]; /* rows of 8 bytes starting at 0x8008FE60; the symbol sits at the byte +7 of the first row, the key of Buster_sort_parts_by_stat4 */

void Player_order_swap(u8 *base, s32 i, s32 j);
extern PlOrderRow Buster_part_stat1[], Buster_part_stat2[], Buster_part_stat3[]; /* with Buster_part_stat4: the bytes +4 to +7 of the 8-byte rows, the keys of Buster_sort_parts_by_stat1, Buster_sort_parts_by_stat2, Buster_sort_parts_by_stat3 and Buster_sort_parts_by_stat4 */

/* Sorts the 32 buster part slots by stat 1 (signed row byte +4).
 * Moji_cmd_97_choice_select selects this sort from the buster list.
 * Higher values come first and empty slots move to the end. */
void Buster_sort_parts_by_stat1(u8 *unused_script) {
    u8 *player = Player_work;
    s32 pass;
    s32 slot;

    for (pass = 0; pass < 0x1F; pass++) {
        for (slot = 0; slot < 0x1F - pass; slot++) {
            u8 *pair = player + slot; /* PS1-layout: the list at +0x454 */
            s32 next_part = pair[0x455];
            s32 current_part;

            if (next_part != 0) {
                current_part = pair[0x454];
                if (current_part == 0 || Buster_part_stat1[current_part - 1].key < Buster_part_stat1[next_part - 1].key) {
                    Player_order_swap(player, slot, slot + 1);
                }
            }
        }
    }
}

/* Sorts the 32 buster part slots by stat 2 (signed row byte +5).
 * Moji_cmd_97_choice_select selects this sort from the buster list.
 * Higher values come first and empty slots move to the end. */
void Buster_sort_parts_by_stat2(u8 *unused_script) {
    u8 *player = Player_work;
    s32 pass;
    s32 slot;

    for (pass = 0; pass < 0x1F; pass++) {
        for (slot = 0; slot < 0x1F - pass; slot++) {
            u8 *pair = player + slot; /* PS1-layout: the list at +0x454 */
            s32 next_part = pair[0x455];
            s32 current_part;

            if (next_part != 0) {
                current_part = pair[0x454];
                if (current_part == 0 || Buster_part_stat2[current_part - 1].key < Buster_part_stat2[next_part - 1].key) {
                    Player_order_swap(player, slot, slot + 1);
                }
            }
        }
    }
}

/* Sorts the 32 buster part slots by stat 3 (signed row byte +6).
 * Moji_cmd_97_choice_select selects this sort from the buster list.
 * Higher values come first and empty slots move to the end. */
void Buster_sort_parts_by_stat3(u8 *unused_script) {
    u8 *player = Player_work;
    s32 pass;
    s32 slot;

    for (pass = 0; pass < 0x1F; pass++) {
        for (slot = 0; slot < 0x1F - pass; slot++) {
            u8 *pair = player + slot; /* PS1-layout: the list at +0x454 */
            s32 next_part = pair[0x455];
            s32 current_part;

            if (next_part != 0) {
                current_part = pair[0x454];
                if (current_part == 0 || Buster_part_stat3[current_part - 1].key < Buster_part_stat3[next_part - 1].key) {
                    Player_order_swap(player, slot, slot + 1);
                }
            }
        }
    }
}

/* Sorts the 32 buster part slots by stat 4 (signed row byte +7).
 * Moji_cmd_97_choice_select selects this sort from the buster list.
 * Higher values come first and empty slots move to the end. */
void Buster_sort_parts_by_stat4(u8 *unused_script) {
    u8 *player = Player_work;
    s32 pass;
    s32 slot;

    for (pass = 0; pass < 0x1F; pass++) {
        for (slot = 0; slot < 0x1F - pass; slot++) {
            u8 *pair = player + slot; /* PS1-layout: the list at +0x454 */
            s32 next_part = pair[0x455];
            s32 current_part;

            if (next_part != 0) {
                current_part = pair[0x454];
                if (current_part == 0 || Buster_part_stat4[current_part - 1].key < Buster_part_stat4[next_part - 1].key) {
                    Player_order_swap(player, slot, slot + 1);
                }
            }
        }
    }
}

/* Swaps the bytes base[0x454 + i] and base[0x454 + j]. */
void Player_order_swap(u8 *base, s32 i, s32 j) {
    u8 *elem_i = base + i;
    u8 *elem_j = base + j;
    u32 saved = elem_i[0x454]; /* PS1-layout */

    elem_i[0x454] = elem_j[0x454];
    elem_j[0x454] = saved;
}

/* Recomputes the four Buster levels after a shop purchase or parts swap.
 * Sums the equipped parts' levels, with a third slot under scene flag 0x526,
 * and caps each result at 7 in Player_work. */
void Buster_levels_rebuild(void) {
    PL_WORK *player = (PL_WORK *)Player_work;
    s32 part_count = Sce_flag_test(0x526) != 0 ? 3 : 2;
    s32 part_slot;

    ((PL_WORK *)Player_work)->f4F4.f4FC = 0;
    ((PL_WORK *)Player_work)->f4F4.f4FD = 0;
    ((PL_WORK *)Player_work)->f4F4.f4FE = 0;
    ((PL_WORK *)Player_work)->f4F4.f4FF = 0;
    for (part_slot = 0; part_slot < part_count; part_slot++) {
        s32 part = ((u8 *)player + part_slot)[0x450]; /* PS1-layout: the picked part of player part_slot */

        if (part != 0) {
            s32 part_offset = (part - 1) * 8;

            player->f4F4.f4FC += ((u8 *)Buster_part_stat1)[part_offset];
            player->f4F4.f4FD += ((u8 *)Buster_part_stat2)[part_offset];
            player->f4F4.f4FE += ((u8 *)Buster_part_stat3)[part_offset];
            player->f4F4.f4FF += ((u8 *)Buster_part_stat4)[part_offset];
        }
    }
    if (player->f4F4.f4FC >= 8) {
        player->f4F4.f4FC = 7;
    }
    if (player->f4F4.f4FD >= 8) {
        player->f4F4.f4FD = 7;
    }
    if (player->f4F4.f4FE >= 8) {
        player->f4F4.f4FE = 7;
    }
    if (player->f4F4.f4FF >= 8) {
        player->f4F4.f4FF = 7;
    }
}

extern u8 Start_choice_index, Start_preview_part;

/* Build the two sets of buster bar targets from the equipped and selected parts.
 * Flag 0x526 adds the third slot. The window and pad state determine whether the preview
 * uses the equipped part, the highlighted part, or an empty slot. */
void Start_buster_bars_sum(u32 *state_word) {
    u8 *players = Player_work;
    s32 part_slot;
    s32 part;
    s32 slot_count = Sce_flag_test(0x526) != 0 ? 3 : 2;

    ST(0x14) = 0;
    ST(0x11) = 0;
    ST(0x1C) = 0;
    ST(0x19) = 0;
    ST(0x24) = 0;
    ST(0x21) = 0;
    ST(0x2C) = 0;
    ST(0x29) = 0;
    if (D_80098A58 & 0x08000000) {
        for (part_slot = 0; part_slot < slot_count; part_slot++) {
            part = (players + part_slot)[0x450]; /* PS1-layout */
            if (part != 0) {
                Start_buster_bars_add_equipped(state_word, part - 1);
                Start_buster_bars_add_preview(state_word, part - 1);
            }
        }
    } else if (Moji_choice_word & 0x10000) {
        for (part_slot = 0; part_slot < slot_count; part_slot++) {
            part = (players + part_slot)[0x450]; /* PS1-layout */
            if (part != 0) {
                Start_buster_bars_add_equipped(state_word, part - 1);
            }
            if (part_slot != Start_choice_index && part != 0) {
                Start_buster_bars_add_preview(state_word, part - 1);
            }
        }
    } else {
        for (part_slot = 0; part_slot < slot_count; part_slot++) {
            part = (players + part_slot)[0x450]; /* PS1-layout */
            if (part != 0) {
                Start_buster_bars_add_equipped(state_word, part - 1);
            }
            if (part_slot == Start_choice_index) {
                part = Start_preview_part;
            }
            if (part != 0) {
                Start_buster_bars_add_preview(state_word, part - 1);
            }
        }
    }
}

/* Adds an equipped buster part to the four current-stat bar targets.
 * Start_buster_bars_sum supplies the equipped part's table row. Each signed
 * stat contributes ten pixels, capped at 0x46 for the first three bars and
 * 0x28 for the fourth. */
void Start_buster_bars_add_equipped(u32 *state_word, s32 part_row) {
    ST(0x11) += Buster_part_stat1[part_row].key * 10;
    ST(0x19) += Buster_part_stat2[part_row].key * 10;
    ST(0x21) += Buster_part_stat3[part_row].key * 10;
    ST(0x29) += Buster_part_stat4[part_row].key * 10;
    if (ST(0x11) >= 0x47) {
        ST(0x11) = 0x46;
    }
    if (ST(0x19) >= 0x47) {
        ST(0x19) = 0x46;
    }
    if (ST(0x21) >= 0x47) {
        ST(0x21) = 0x46;
    }
    if (ST(0x29) >= 0x29) {
        ST(0x29) = 0x28;
    }
}

/* Adds a part to the four preview bar targets. Start_buster_bars_sum
 * selects the equipped or highlighted part for each included slot. Uses the
 * same stat columns and caps as the current-stat bars. */
void Start_buster_bars_add_preview(u32 *state_word, s32 part_row) {
    ST(0x14) += Buster_part_stat1[part_row].key * 10;
    ST(0x1C) += Buster_part_stat2[part_row].key * 10;
    ST(0x24) += Buster_part_stat3[part_row].key * 10;
    ST(0x2C) += Buster_part_stat4[part_row].key * 10;
    if (ST(0x14) >= 0x47) {
        ST(0x14) = 0x46;
    }
    if (ST(0x1C) >= 0x47) {
        ST(0x1C) = 0x46;
    }
    if (ST(0x24) >= 0x47) {
        ST(0x24) = 0x46;
    }
    if (ST(0x2C) >= 0x29) {
        ST(0x2C) = 0x28;
    }
}

/* The sum row offset + column base as a call (matching form: written inline, cc1 folds the column's +4 into the load; through this it stays a separate add as in the original). */
static inline u8 *Table_add(s32 offset, u8 *base) {
    return offset + base;
}

extern u8 D_8008D7E8[]; /* the table Start_bar_table_column_1 starts at +4 of: rows of 20 bytes (five 4-byte columns), indexed by Start_bar_row_by_slot[slot] and a signed byte of the player record */

/* Loads the selected slot's five target widths for the START-DOWN bars.
 * A table value of 0xFF marks that bar empty and uses width 0x58.
 * A negative slot clears the targets and empty flags before blending. */
void Start_load_bar_targets(u32 *state_word, s32 selected_slot) {
    u8 *player = Player_work;
    u16 *row_index;
    u8 *picks;
    u8 *bar_table;
    s32 row_offset;

    if (selected_slot < 0) {
        ST(0x16) = 0;
        ST(0x11) = 0;
        ST(0x1E) = 0;
        ST(0x19) = 0;
        ST(0x26) = 0;
        ST(0x21) = 0;
        ST(0x2E) = 0;
        ST(0x29) = 0;
        ST(0x36) = 0;
        ST(0x31) = 0;
        return;
    }
    row_index = &Start_bar_row_by_slot[selected_slot];
    row_offset = *row_index * 20; /* artificial local: with the product inline in the first column the registers differ */
    picks = player + selected_slot * 8; /* PS1-layout: per-player words 8 bytes apart */
    bar_table = D_8008D7E8;
    /* PS1-layout: D_8008D7E8 is rows of 20 bytes (row_offset = selected_slot's row * 20) of five columns 4 bytes apart (bar_table + 0 .. 16); each column is read by the signed pick byte of the player */
    ST(0x11) = Table_add(row_offset, bar_table)[(s8)picks[0x4F4]];
    ST(0x19) = Table_add(*row_index * 20, bar_table + 4)[(s8)picks[0x4F5]];
    ST(0x21) = Table_add(*row_index * 20, bar_table + 8)[(s8)picks[0x4F6]];
    ST(0x29) = Table_add(*row_index * 20, bar_table + 12)[(s8)picks[0x4F7]];
    ST(0x31) = Table_add(*row_index * 20, bar_table + 16)[(s8)picks[0x4F8]];
    if (ST(0x11) == 0xFF) {
        ST(0x11) = 0x58;
        ST(0x16) = 1;
    } else {
        ST(0x16) = 0;
    }
    if (ST(0x19) == 0xFF) {
        ST(0x19) = 0x58;
        ST(0x1E) = 1;
    } else {
        ST(0x1E) = 0;
    }
    if (ST(0x21) == 0xFF) {
        ST(0x21) = 0x58;
        ST(0x26) = 1;
    } else {
        ST(0x26) = 0;
    }
    if (ST(0x29) == 0xFF) {
        ST(0x29) = 0x58;
        ST(0x2E) = 1;
    } else {
        ST(0x2E) = 0;
    }
    if (ST(0x31) == 0xFF) {
        ST(0x31) = 0x58;
        ST(0x36) = 1;
    } else {
        ST(0x36) = 0;
    }
}

/* A POLY_FT4 (0x28 bytes) with the texture coordinates as halfwords, which the original stores in one go (Start_bar_draw, Start_buster_bar_draw). */
typedef struct {
    u32 tag, rgb;
    s16 x0, y0;
    u16 uv0, clut;
    s16 x1, y1;
    u16 uv1, tpage;
    s16 x2, y2;
    u16 uv2, pad2;
    s16 x3, y3;
    u16 uv3, pad3;
} Ft4H;
PS1_LAYOUT(Ft4H, 0x28);

/* A SPRT with its texture word and size as words. */
typedef struct {
    u32 tag, rgb;
    s16 x0, y0;
    u32 uvclut, wh;
} SprtW;
PS1_LAYOUT(SprtW, 0x14);

/* Draws two quads side by side as one packet chain from the scratchpad's packet pointer (0x1F800070) and links it into the ordering table of the display buffer D_80098934 points at:
 * both are 5 high at the row y + 2 * which, the first from x to x + width + 6, the second from x + width + 6 to x + width + 10, textured from the rows (which * 8 + 0x90, + 0x95) of the page (the START screen's digits/cells:
 * the screen is not identified). With which == 0 and (y == 0x46, width == 0x28) or (y != 0x46, width == 0x46) a sprite (code 0x64) follows at x + 0x18 (width 0x46) or x + 0xA. Name from the m7-callmap1 call map (docs/naming-log.md). */
void Start_bar_draw(s32 x, s32 y, s32 width, s32 which) {
    Ft4H *prim = PS1_P(Ft4H, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
    u32 *start;
    s32 row = y + which * 2;
    u32 tex_top = ((u32)which * 8u + 0x90u) << 8;
    u32 tex_bottom = ((u32)which * 8u + 0x95u) << 8;
    DispBuf *ot;

    catPrimLen(prim, prim + 1, 9);
    prim->x0 = prim->x2 = x;
    prim->rgb = 0x2C808080;
    prim->x1 = prim->x3 = x + width + 6;
    prim->y0 = prim->y1 = row;
    prim->y2 = prim->y3 = row + 5;
    prim->tpage = 0xC;
    prim->clut = 0x3E83;
    prim->uv0 = tex_top | 0x60;
    prim->uv1 = tex_top | 0x61;
    prim->uv2 = tex_bottom | 0x60;
    prim->uv3 = tex_bottom | 0x61;
    start = (u32 *)prim;
    prim++;
    catPrimLen(prim, prim + 1, 9);
    prim->uv0 = tex_top | 0x6F;
    prim->rgb = 0x2C808080;
    prim->x0 = prim->x2 = x + width + 6;
    prim->x1 = prim->x3 = x + width + 10;
    prim->y0 = prim->y1 = row;
    prim->y2 = prim->y3 = row + 5;
    prim->tpage = 0xC;
    prim->clut = 0x3E83;
    prim->uv1 = tex_top | 0x73;
    prim->uv2 = tex_bottom | 0x6F;
    prim->uv3 = tex_bottom | 0x73;
    prim++;
    if (which == 0) {
        if ((y != 0x46 && width == 0x46) || (y == 0x46 && width == 0x28)) {
            s32 narrow = x + 0xA;

            catPrimLen(prim, prim + 1, 4);
            ((SprtW *)prim)->rgb = 0x64808080;
            if (width == 0x46) {
                ((SprtW *)prim)->x0 = x + 0x18;
            } else {
                ((SprtW *)prim)->x0 = narrow;
            }
            ((SprtW *)prim)->y0 = y;
            ((SprtW *)prim)->uvclut = 0x3E82F028;
            ((SprtW *)prim)->wh = 0x60018;
            prim++;
        }
    }
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) = PS1_A(prim);
    ot = PS1_P(DispBuf, D_80098934[0]);
    addPrims(&ot->ot, start, prim - 1);
}

/* Draws two textured quads (width wide, the second 4 wider) 8 high at (x, y), and, when flag is not 0 and width is 0x58, a sprite (code 0x64) at x + 0x18, as one packet chain from the scratchpad's
 * packet pointer (0x1F800070), linked into the ordering table of the display buffer D_80098934 points at. The START-DOWN step's cells (Start_buster_bars_blend: x 0xA4, rows 0x9E ... 0xC6, the width
 * and the flag from the cell bytes); which screen part they are is not identified. The sprite takes a quad's room in the chain (linked 0x28 on). */
void Start_buster_bar_draw(s32 x, s32 y, s32 width, s32 flag) {
    Ft4H *prim = PS1_P(Ft4H, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
    u32 *start;
    DispBuf *ot;

    catPrimLen(prim, prim + 1, 9);
    prim->x0 = prim->x2 = x;
    prim->uv0 = 0x9048;
    prim->uv1 = 0x9049;
    prim->uv2 = 0x9848;
    prim->rgb = 0x2C808080;
    prim->x1 = prim->x3 = x + width;
    prim->y0 = prim->y1 = y;
    prim->y2 = prim->y3 = y + 8;
    prim->tpage = 0xC;
    prim->clut = 0x3E83;
    prim->uv3 = 0x9849;
    start = (u32 *)prim;
    prim++;
    catPrimLen(prim, prim + 1, 9);
    prim->uv0 = 0x904C;
    prim->uv1 = 0x9050;
    prim->uv2 = 0x984C;
    prim->rgb = 0x2C808080;
    prim->x0 = prim->x2 = x + width;
    prim->x1 = prim->x3 = x + width + 4;
    prim->y0 = prim->y1 = y;
    prim->y2 = prim->y3 = y + 8;
    prim->tpage = 0xC;
    prim->clut = 0x3E83;
    prim->uv3 = 0x9850;
    prim++;
    if (flag != 0) {
        if (width == 0x58) {
            SprtW *sprite = (SprtW *)prim;

            catPrimLen(sprite, prim + 1, 4);
            sprite->rgb = 0x64808080;
            sprite->x0 = x + 0x18;
            sprite->y0 = y;
            sprite->uvclut = 0x3E82F828;
            sprite->wh = 0x80028;
            prim++;
        }
    }
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) = PS1_A(prim);
    ot = PS1_P(DispBuf, D_80098934[0]);
    addPrims(&ot->ot, start, prim - 1);
}


extern u32 Game_play_frames; /* the frame counter (30 per second) */
/* Draws the START screen's status strip as one packet chain from the scratchpad's packet pointer, linked into the current display buffer's
 * ordering table: a draw-mode packet, one 8 x 8 life cell per 16 points of the maximum life (full, part-filled or empty), then the Zenny and
 * the play time's hours and minutes through Start_strip_digits_draw. The first tag is written twice (its length, then link and length), as in
 * the asm. Name from the m7-callmap1 call map (docs/naming-log.md). */
void Start_status_strip_draw(void) {
    typedef struct {u32 tag, rgb, xy, uv, wh;} Packet;
    PS1_LAYOUT(Packet, 20);
    Packet *prim = PS1_P(Packet, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
    u32 *start;
    s32 last_cell = (PLAYER_LIFE_MAX - 1) >> 4;
    s32 life = PLAYER_LIFE;
    s32 i;
    P_TAG *ot;

    setTagLen(prim, 2);
    prim->rgb = 0xE100000D;
    prim->xy = 0;
    catPrimLen(prim, prim + 1, 2);
    start = (u32 *)prim;
    prim++;
    for (i = 0; i <= last_cell; i++) {
        s32 fill_from = i * 16;
        u32 uv;

        catPrimLen(prim, prim + 1, 4);
        prim->rgb = 0x64808080;
        prim->xy = (0x31 + i * 5) | 0x240000;
        prim->wh = 0x80008;
        if (fill_from < life) {
            if (fill_from < life - 0x10 || (life & 0xF) == 0) {
                uv = 0x3E75B870;
            } else {
                uv = 0x3E75B878;
            }
        } else {
            uv = 0x3E75B880;
        }
        prim->uv = uv;
        prim++;
    }
    prim = PS1_P(Packet, Start_strip_digits_draw(PS1_A(prim), 0x2400A4, Game_zenny[0], 0x306));
    prim = PS1_P(Packet, Start_strip_digits_draw(PS1_A(prim), 0x240106, Game_play_frames / 108000, 2));
    prim = PS1_P(Packet, Start_strip_digits_draw(PS1_A(prim), 0x24011A, (Game_play_frames / 1800) % 60, 2));
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) = PS1_A(prim);
    ot = &PS1_P(DispBuf, D_80098934[0])->ot;
    addPrims(ot, start, prim - 1);
}

/* Draws the decimal digits of value as number sprites (5-word primitives, texture word 0x3E75B000 | digit * 8 + 0x60), (flags & 0xFF) places wide, the digit i from the left at xy + 7 * i; the
 * digits are made from the right. Bit 0x100 of flags leaves out the leading zeros (the units digit stays), bit 0x200 the last one too when the value is zero. Returns the PS1 address after the
 * last primitive.
 * FUNCTIONAL: 63 lines off, gcc keeps the constants of the loop in registers where the original loads them each time and spends a stack frame on it (src/pc/functest/Start_strip_digits_draw.c). Name from the m7-callmap1 call map (docs/naming-log.md). */
#ifdef NON_MATCHING
u32 Start_strip_digits_draw(u32 prim, u32 xy, s32 value, s32 flags) {
    u32 *prim_ptr = PS1_P(u32, prim);
    s32 n = (flags & 0xFF) - 1;
    s32 i;

    for (i = n; i >= 0; i--) {
        s32 digit = value % 10;

        if (!((i != n || (flags & 0x200)) && value == 0 && (flags & 0x100))) {
            catPrim(prim_ptr, prim_ptr + 5);
            setlen(prim_ptr, 4);
            prim_ptr[1] = 0x64808080;
            prim_ptr[2] = xy + i * 7;
            prim_ptr[4] = 0x80008;
            prim_ptr[3] = (digit * 8 + 0x60) | 0x3E75B000;
            prim_ptr += 5;
        }
        value /= 10;
    }
    return PS1_A(prim_ptr);
}
#else
/* PS1EXACT(M16): recompute the rightmost index inside the digit loop (LOOP-Q1). */
u32 Start_strip_digits_draw(u32 prim, u32 xy, s32 value, s32 flags) {
    s32 i;
    for (i = ((flags & 0xFF) - 1); i >= 0; i--) {
        s32 digit = value % 10;
        if (!((i != ((flags & 0xFF) - 1) || (flags & 0x200)) && value == 0 && (flags & 0x100))) {
            u32 *p = PS1_P(u32, prim);
            p[0] = ((u32)4 << PSX_TAG_LEN_SHIFT) | PSX_LINK(p + 5);
            p[1] = 0x64808080;
            p[2] = xy + i * 7;
            p[4] = 0x80008;
            p[3] = (digit * 8 + 0x60) | 0x3E75B000;
            prim += 20;
        }
        value /= 10;
    }
    return prim;
}
#endif

extern s16 Player_weapon_charge[];

/* Draw the selected special weapon's current charge and charge limit on START.
 * A limit of 0x7FFF or higher suppresses the display.
 * Build the frame and both digit runs at the scratchpad packet cursor.
 * Link the chain into the current display buffer and advance the cursor. */
/* FAKEMATCH(frame-pad): the unused pad[8] gives the original's 56 B frame (sp+16..23 unused); its frame siblings Hud_draw_weapon_gauge and Cd_state_read_chunks are in other files (refused 2026-11-04, 2026-11-07: same-file sibling only) */
void Start_weapon_charge_draw(s32 slot_index) {
    u32 *prim_slot = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
    u32 *p = PS1_P(u32, *prim_slot);
    u32 *head = p;
    s32 charge = Player_weapon_charge[slot_index * 4];
    s32 charge_limit = Weapon_get_slot_max_charge(Player_work, slot_index);
    u32 *digits;
    u32 *disp_slot;
    /* unused: sizes the original's 56 B frame (the frame-pad device above; the same slot in Hud_draw_weapon_gauge's and Cd_state_read_chunks' asm) */
    u8 pad[8];

    if (charge_limit < 0x7FFF) {
        p[0] = 0x02000000;
        p[1] = 0xE100000C;
        p[2] = 0;
        p[0] = ((u32)2 << PSX_TAG_LEN_SHIFT) | PSX_LINK(p + 5);
        p += 5;
        digits = p + 5;
        p[0] = ((u32)4 << PSX_TAG_LEN_SHIFT) | PSX_LINK(digits);
        p[1] = 0x64808080;
        p[2] = 0x8C00D1;
        p[4] = 0x80006;
        p[3] = 0x3E82F040;
        p = PS1_P(u32, Start_pair_digits_draw(Start_pair_digits_draw(PS1_A(digits), 0x8C00B4, charge, 4), 0x8C00D8, charge_limit, 4));
        disp_slot = D_80098934;
        addPrims(&PS1_P(DispBuf, disp_slot[0])->ot, head, p - 5);
        *prim_slot = PS1_A(p);
    }
}

/* Appends narrow decimal digit sprites to the supplied packet cursor (the START screen pair Start_weapon_charge_draw calls it twice).
 * The low flag byte limits width; upper flags select zero handling.
 * Returns the advanced cursor, retaining its PS1 address segment. */
#ifdef NON_MATCHING
/* FUNCTIONAL: emits the narrow decimal digit sprites, rightmost first.
 * Equivalence test: src/pc/functest/Start_pair_digits_draw.c. */
u32 Start_pair_digits_draw(u32 prim, u32 xy, s32 value, s32 flags) {
    s32 rightmost = (flags & 0xFF) - 1;
    s32 i;
    u32 position = xy + (u32)rightmost * 7;
    for (i = rightmost; i >= 0; i--) {
        s32 digit = value % 10;
        if (!((i != rightmost || (flags & 0x200)) && value == 0 && (flags & 0x100))) {
            u32 *packet = PS1_P(u32, prim);
            catPrim(packet, packet + 5);
            setlen(packet, 4);
            packet[1] = 0x64808080;
            packet[2] = position;
            packet[4] = 0x80006;
            packet[3] = 0x3E82C000u | ((u32)digit * 8);
            prim += 20;
        }
        position -= 7;
        value /= 10;
    }
    return prim;
}
#else
/* PS1EXACT(M16): recompute the rightmost index inside the digit loop (LOOP-Q1). */
u32 Start_pair_digits_draw(u32 prim, u32 xy, s32 value, s32 flags) {
    s32 i;
    for (i = ((flags & 0xFF) - 1); i >= 0; i--) {
        s32 digit = value % 10;
        if (!((i != ((flags & 0xFF) - 1) || (flags & 0x200)) && value == 0 && (flags & 0x100))) {
            u32 *p = PS1_P(u32, prim);
            p[0] = ((u32)4 << PSX_TAG_LEN_SHIFT) | PSX_LINK(p + 5);
            p[1] = 0x64808080;
            p[2] = xy + i * 7;
            p[4] = 0x80006;
            p[3] = 0x3E82C000u | ((u32)digit * 8);
            prim += 20;
        }
        value /= 10;
    }
    return prim;
}
#endif

/* the display buffer D_80098934 points to, as Menu_draw_backdrop links into it: its ordering table slot at +0x8C */
typedef struct {
    u8 pad0[0x8C];
    P_TAG ot;
} DispBuf8C;

/* Draws the 7 x 5 menu backdrop as a chain of 64-pixel sprites.
 * The low six bits of scratchpad +2 scroll both axes. The renderer
 * links the chain into the display buffer's ordering table at +0x8C. */
void Menu_draw_backdrop(void) {
    u32 *packet = PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
    u32 *head;
    u32 *next_packet;
    s32 row, col;
    s32 scroll;
    u32 *display_slot;
    DispBuf8C *display;

    packet[0] = 0x02000000;
    packet[1] = 0xE100000D;
    packet[2] = 0;
    packet[0] = ((u32)2 << PSX_TAG_LEN_SHIFT) | PSX_LINK(packet + 5);
    head = packet;
    packet += 5;
    for (row = 0; row < 5; row++) {
        for (col = 0; col < 7; col++) {
            next_packet = packet + 5;
            packet[0] = ((u32)4 << PSX_TAG_LEN_SHIFT) | PSX_LINK(next_packet);
            packet[1] = 0x64808080;
            scroll = *(u16 *)MEMMAP_PTR(SCRATCHPAD(2)) & 0x3F;
            packet[3] = 0x3E7788C0;
            packet[4] = 0x400040;
            packet[2] = (((col - 1) * 0x40 + scroll) & 0xFFFF) | ((u32)((row - 1) * 0x40 + scroll) << 16);
            packet = next_packet;
        }
    }
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) = PS1_A(packet);
    display_slot = D_80098934;
    display = PS1_P(DispBuf8C, display_slot[0]);
    addPrims(&display->ot, head, packet - 5);
}

/* The player's sound requests on the return to play (main state 3, step 1), made by each screen that hands back to it: Start_menu_state (state 4, from START),
 * Map_view_state (state 7, the map view) and Island_map_screen_state (state 8, the SELECT menu). Sound 0x8C when +9 is 3 and
 * +0xA is 4; and, when the bits 0xC0 of +0x174 are exactly 0x40 and +0x178 is 2, one sound at the player's position +0x3C8 by the player mode
 * +0x170: 4 -> 0x123, 7 -> 0x12B, 0xC -> 0x134, 0xD -> 0x136. */
void Player_resume_sounds(u8 *player) {
    PL_WORK *pl = (PL_WORK *)player;
    s32 bits;

    /* cc1 folds the two adjacent byte tests into the asm's one word read at +8 (lw, mask 0xFFFF00 == 0x40300) */
    if (pl->f09 == 3 && pl->f0A == 4) {
        Sound_queue_command(0x8C, 0, 0);
    }
    bits = pl->f174 & 0xC0;
    if (bits != 0 && bits == 0x40) {
        if (pl->f170 == 4 && pl->attack_phase == 2) {
            Sound_queue_command_at(0x123, &pl->weapon_pos);
        }
        if (pl->f170 == 7 && pl->attack_phase == 2) {
            Sound_queue_command_at(0x12B, &pl->weapon_pos);
        }
        if (pl->f170 == 0xC && pl->attack_phase == 2) {
            Sound_queue_command_at(0x134, &pl->weapon_pos);
        }
        if (pl->f170 == 0xD && pl->attack_phase == 2) {
            Sound_queue_command_at(0x136, &pl->weapon_pos);
        }
    }
}
