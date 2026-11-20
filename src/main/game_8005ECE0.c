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
#include "cdqueue.h"
#include "taskrec.h"
#include "sndseq.h"

/* The START screen's gauge and count, each read in place at every use through a view of the object that holds it (the player's record D_800B51B0, Game_work D_800C1B10): the
 * original (this unit is -G0) loads the address of each with its own `lui` at every access, which a struct member of a global gives and an element of an array of its own
 * (D_800B5260 and the like) does not (cc1 keeps the array's address in a register). The asm names the three D_800B521E, D_800B5260 and D_800C1B8C. */
typedef struct {
    u8 pad00[0x7C];
    u8 start_count; /* 0x7C, the count shown on the START screen (D_800C1B8C) */
} GAME_WORK_START;
PS1_LAYOUT(GAME_WORK_START, 0x7D);
#define PLAYER_LIFE (((PL_WORK *)D_800B51B0)->life)
#define PLAYER_LIFE_MAX (((PL_WORK *)D_800B51B0)->fB0)
#define START_COUNT (((GAME_WORK_START *)D_800C1B10)->start_count)

extern u32 D_80098B30; /* the pad word of the START screen's choices (bits 0x10000, 0x40000, 0x80000 are tested; the low byte is the choice the third step stores) */

/* The second step of the START screen's main state 4 step 2 (entry 1 of D_8008DBB0; the state word 1 the first step sets): draws the status strip (func_80061E0C), then chooses the next
 * step by what the player does and stores it in the state word, or leaves the word as it is (the answer is 0 in every case: no step is added). When a message window has an answer
 * (D_80098A58 bit 30) the answer in the low byte picks the step: 0 to 4 give 2 to 6 and 5 gives 8, any other leaves the state; with no answer waiting, button bit 0 of the pad halfword
 * D_800C0C2A gives 7 and else button bit 3 gives 8. The screen is not identified, so the name stays. */
s32 func_8005ECE0(u32 *state_word) {
    s32 next;
    s32 flags;

    func_80061E0C();
    flags = D_80098A58;
    if (flags & 0x40000000) {
        switch (flags & 0xFF) {
        case 0: next = 2; break;
        case 1: next = 3; break;
        case 2: next = 4; break;
        case 3: next = 5; break;
        case 4: next = 6; break;
        case 5: next = 8; break;
        default: return 0;
        }
    } else {
        u32 pad = D_800C0C2A[0];

        if (pad & 1) {
            next = 7;
        } else if (pad & 8) {
            next = 8;
        } else {
            return 0;
        }
    }
    *state_word = next;
    return 0;
}

extern u16 D_8008DB08[];
extern u8 D_8008D7EC[];
s32 Start_cancel_check(void);

#define ST(i) (((u8 *)state_word)[i]) /* PS1-layout: the bytes of the state word's record (+1 the step, +4 the choice) */

/* The START screen's third step (entry 2 of the step table D_8008DBB0; state word `state_word`, whose byte 1 is the sub-step and byte 4 the choice picked): a choice list shown with
 * the message window. Sub-step 0 prepares the screen (Moji_work_stop_all, func_80063F28(-1), Cd_enqueue_6) and 1 opens the list message once the CD queue is idle; 2 waits for an answer
 * (D_80098A58 bit 30): the low byte of the pad word D_80098B30 is the choice, 0xFF (cancel) only sounds the error cue, anything else sounds the accept cue and goes on; with no answer
 * waiting it asks Start_cancel_check (non-zero jumps to sub-step 7) or Start_choice_cycle. Sub-step 3 opens the message for the choice (0x40 to 0x43, anything else by its value; the 0x41 choice
 * looks the player's slot up in the table row D_8008D7EC first), 4 waits for that message's answer and starts the action of the choice (func_8005D9C4, func_80037594, func_8005EBB4,
 * func_8005EBA4) when the answer is 0, 5 and 6 wait until the window closes (6 also plays the sound the choice stored at byte 0xC) and return to sub-step 2, 7 waits for the CD queue and
 * ends the screen by clearing the state word. Always returns 0. The specific menu choices remain unidentified. */
s32 Start_choice_list_step(u32 *state_word) {
    u8 *player = D_800B51B0;

    switch ((s8)ST(1)) {
    case 0:
        Moji_work_stop_all();
        func_80063F28(-1);
        Cd_enqueue_6(0xCC);
        ST(1)++;
        break;
    case 1:
        if (Cd_is_busy() == 0) {
            Cd_enqueue_7_file(0x16);
            func_8005382C(1, START_TEXT, 0x14);
            ST(1)++;
        }
        break;
    case 2:
        if (D_80098A58 & 0x40000000) {
            /* u8 kept: widening `answer` to u32/s32 gives 1 differing line (formlint) */
            u8 answer = D_80098B30;

            ST(4) = answer;
            if ((answer & 0xFF) != 0xFF) {
                func_8001A008(0x82, 1, 0);
                D_80098A58 |= 0x4000;
                ST(1)++;
            } else {
                func_8001A008(0x83, 1, 0);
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
            if (func_8005D95C() == 0) {
                func_8005382C(0, START_TEXT, 0x58);
                ST(1) += 2;
            } else {
                func_8005382C(0, START_TEXT, 0x50);
                ST(1)++;
            }
            break;
        case 0x41: {
            /* (s8) kept: without it 44 differing lines (1140 -> 1144 B) (formlint) */
            s32 slot_index = (s8)((PL_WORK *)player)->f172;
            s32 table_offset = D_8008DB08[slot_index] * 20; /* PS1-layout: the byte offset of the slot's row of D_8008D7EC (20 bytes a row) */
            u8 *player_row;
            u8 *list_table;

            player_row = player + Player_row_offset(slot_index); /* PS1-layout: per-player words 8 bytes apart */
            list_table = D_8008D7EC;
            if ((list_table + table_offset)[(s8)player_row[0x4F5]] == 0xFF) {
                func_8005382C(0, START_TEXT, 0x3B);
                ST(1) += 2;
            } else if (func_80037604(player, slot_index) == *(s16 *)(player_row + 0x4FA)) {
                func_8005382C(0, START_TEXT, 0x3A);
                ST(1) += 2;
            } else {
                func_8005382C(0, START_TEXT, 0x52);
                ST(1)++;
            }
            break;
        }
        case 0x42:
            func_8005382C(0, START_TEXT, 0x54);
            ST(1)++;
            break;
        case 0x43:
            func_8005382C(0, START_TEXT, 0x56);
            ST(1)++;
            break;
        default:
            if (ST(4) < 0x58) {
                func_8005382C(0, START_TEXT, 0x5A);
            } else {
                func_8005382C(0, START_TEXT, 0x5B);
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
                    func_8005382C(0, START_TEXT, 0x51);
                    func_8005D9C4();
                    *(u16 *)&ST(0xC) = 0x540; /* PS1-layout */
                    break;
                case 0x41:
                    func_8005382C(0, START_TEXT, 0x53);
                    func_80037594();
                    *(u16 *)&ST(0xC) = 0x541; /* PS1-layout */
                    break;
                case 0x42:
                    func_8005382C(0, START_TEXT, 0x55);
                    func_8005EBB4(0x708);
                    *(u16 *)&ST(0xC) = 0x542; /* PS1-layout */
                    break;
                case 0x43:
                    func_8005382C(0, START_TEXT, 0x57);
                    func_8005EBA4(0x384);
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
                func_8001DCD0(*(u16 *)&ST(0xC)); /* PS1-layout */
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

extern u8 D_80098B2E; /* the byte at +2 of the START screen's answer halfword pair next to D_80098B30: the choice of this screen */
void func_8005F3D0(u32 *state_word);
void Start_choice_toggle_setting(u32 *state_word);
void func_8005FAE4(u32 *state_word);
void func_8005FBB4(u32 *state_word);
void func_8005FFBC(u32 *state_word);

/* A step of the START screen (L2 then CROSS; a step routine through D_8008DBB0, state word `state_word`, sub-step in byte 1): sub-step 0 prepares the screen (Moji_work_stop_all, func_80063F28(-1),
 * Cd_enqueue_6(0xCC)), 1 starts the file 0x16 once the CD queue is idle with message 0x19 and the screen effect 0x20002, 2 waits for an answer (D_80098A58 bit 30: the byte D_80098B2E is stored at
 * byte 4 and the step goes to 3; with no answer Start_cancel_check non-zero clears the state word, else Start_choice_cycle runs), 3 handles the choice in byte 4 (0 func_8005F3D0, 1 to 4 Start_choice_toggle_setting,
 * 5 to 13 func_8005FAE4 with the code 0x45 (5), 0x46 (6 to 8) or 0x47 (9 to 11 and 13) in byte 5, 12 func_8005FBB4, 14 to 17 func_8005FFBC, any other choice nothing). Always returns 0. The
 * screen is not identified, so the name stays. */
s32 func_8005F210(u32 *state_word) {
    s32 code;

    switch ((s8)ST(1)) {
    case 0:
        Moji_work_stop_all();
        func_80063F28(-1);
        Cd_enqueue_6(0xCC);
        ST(1)++;
        break;
    case 1:
        if (Cd_is_busy() == 0) {
            Cd_enqueue_7_file(0x16);
            func_8005382C(1, START_TEXT, 0x19);
            Screen_fx_start(0, 0x20002);
            ST(1)++;
        }
        break;
    case 2:
        if (D_80098A58 & 0x40000000) {
            ST(1) = (s8)ST(1) + 1;
            ST(4) = D_80098B2E;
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
            func_8005F3D0(state_word);
            return 0;
        case 1:
        case 2:
        case 3:
        case 4:
            Start_choice_toggle_setting(state_word);
            return 0;
        /* codegen: the three arms that call func_8005FAE4 share one tail (`code` into ST(5), then the call and the return); direct stores and calls in each arm differ by 20 lines (score 410) */
        case 5:
            code = 0x45;
            goto code_set;
        case 6:
        case 7:
        case 8:
            code = 0x46;
            goto code_set;
        case 9:
        case 10:
        case 11:
        case 13:
            code = 0x47;
code_set:
            ST(5) = code;
            func_8005FAE4(state_word);
            return 0;
        case 12:
            func_8005FBB4(state_word);
            return 0;
        case 14:
        case 15:
        case 16:
        case 17:
            func_8005FFBC(state_word);
            break;
        }
        break;
    }
    return 0;
}


/* The choice handler of func_8005F210 for the choice 0 (its own step in byte 2): 0 asks the scene flag 0x524 (Sce_flag_test): clear sounds the error cue 0x83 and goes on by 2; set with the
 * Player_work halfword D_800B521E equal to D_800B5260 sounds the accept cue 0x82 with the START_TEXT message 0x40 and goes on by 2; otherwise with the count D_800C1B8C zero the same with message 0x41
 * and 2, else message 0x42 without a cue and goes on by 1. Step 1, when a window has an answer (D_80098A58 bit 30) with a zero low byte, moves the units: the shortfall of D_800B521E (low
 * nibble cleared) to D_800B5260, in 16ths, is taken from the count D_800C1B8C (message 0x43, D_800B521E set to D_800B5260), or, when the count is smaller, all of the count is added (message 0x44, count 0);
 * any answer in the window goes on by 1. Step 2 waits until the window's answer bit 27 is gone and sends the screen back to its sub-step 2. Returns nothing. */
void func_8005F3D0(u32 *state_word) {
    switch ((s8)ST(2)) {
    case 0:
        if (Sce_flag_test(0x524) == 0) {
            func_8001A008(0x83, 1, 0);
            ST(2) += 2;
            return;
        }
        if (PLAYER_LIFE == PLAYER_LIFE_MAX) {
            func_8001A008(0x82, 1, 0);
            func_8005382C(0, START_TEXT, 0x40);
            ST(2) += 2;
            return;
        }
        if (START_COUNT == 0) {
            func_8001A008(0x82, 1, 0);
            func_8005382C(0, START_TEXT, 0x41);
            ST(2) += 2;
            return;
        }
        func_8005382C(0, START_TEXT, 0x42);
        ST(2)++;
        return;
    case 1:
        if (D_80098A58 & 0x40000000) {
            if ((D_80098A58 & 0xFF) == 0) {
                if (START_COUNT < ((PLAYER_LIFE_MAX - ((u16)PLAYER_LIFE & 0xF0)) >> 4)) {
                    func_8005382C(0, START_TEXT, 0x44);
                    PLAYER_LIFE = ((u16)PLAYER_LIFE & 0xF0) + START_COUNT * 0x10;
                    START_COUNT = 0;
                } else {
                    func_8005382C(0, START_TEXT, 0x43);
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

extern s8 D_800B531A[]; /* mode 9's byte */
extern u8 D_800B531B[]; /* modes 10 (mask 0x02) and 11 (mask 0x01) */
extern s8 D_800B531C[]; /* mode 12's byte */
extern u8 Start_choice_flag_offsets[]; /* a byte table: the scene flag base (the flag is +0x520) of each choice */

/* The choice handler of func_8005F210 for the choices 1 to 4 (the four player settings; its own step in byte 2): 0 asks the scene flag 0x520 + Start_choice_flag_offsets[choice] (Sce_flag_test): clear sounds the
 * error cue 0x83 and goes on by 2; set opens the START_TEXT message that tells the setting (choice 1 D_800B531A: 0x32 off, 0x33 on; 2 bit 1 of D_800B531B: 0x38, 0x39; 3 bit 0 of D_800B531B: 0x34, 0x35;
 * 4 D_800B531C: 0x48, 0x49) and goes on by 1. Step 1, when a window has an answer (D_80098A58 bit 30; with the low byte zero) turns the setting round with a message (choice 1 toggles D_800B531A with
 * 0x3C / 0x3D, 2 bit 1 of D_800B531B with 0x3E / 0x3F, 3 bit 0 of D_800B531B with 0x36 / 0x37, 4 clears D_800B531C with 0x4B or sets it from the sum of the scene flags 0x53A..0x53C with 0x4A) and
 * goes on by 1. Step 2 waits until the window's answer bit 27 is gone and sends the screen back to its sub-step 2. Returns nothing. */
void Start_choice_toggle_setting(u32 *state_word) {
    u8 *setting_byte; /* codegen: a pointer set after the message call (lui; addiu), as the original does */
    s8 *setting_level;

    switch ((s8)ST(2)) {
    case 0:
        if (Sce_flag_test(Start_choice_flag_offsets[ST(4)] + 0x520) != 0) {
            switch (ST(4)) {
            case 1:
                if (D_800B531A[0] != 0) {
                    func_8005382C(0, START_TEXT, 0x33);
                } else {
                    func_8005382C(0, START_TEXT, 0x32);
                }
                break;
            case 2:
                if ((D_800B531B[0] & 2)) {
                    func_8005382C(0, START_TEXT, 0x39);
                } else {
                    func_8005382C(0, START_TEXT, 0x38);
                }
                break;
            case 3:
                if ((D_800B531B[0] & 1)) {
                    func_8005382C(0, START_TEXT, 0x35);
                } else {
                    func_8005382C(0, START_TEXT, 0x34);
                }
                break;
            case 4:
                if (D_800B531C[0] != 0) {
                    func_8005382C(0, START_TEXT, 0x49);
                } else {
                    func_8005382C(0, START_TEXT, 0x48);
                }
                break;
            }
            ST(2)++;
            return;
        }
        func_8001A008(0x83, 1, 0);
        ST(2) += 2;
        return;
    case 1:
        if (D_80098A58 & 0x40000000) {
            if ((D_80098A58 & 0xFF) == 0) {
                switch (ST(4)) {
                case 1:
                    if (D_800B531A[0] != 0) {
                        func_8005382C(0, START_TEXT, 0x3D);
                    } else {
                        func_8005382C(0, START_TEXT, 0x3C);
                    }
                    setting_byte = (u8 *)D_800B531A;
                    *setting_byte ^= 1;
                    break;
                case 2:
                    if ((D_800B531B[0] & 2)) {
                        func_8005382C(0, START_TEXT, 0x3F);
                    } else {
                        func_8005382C(0, START_TEXT, 0x3E);
                    }
                    setting_byte = D_800B531B;
                    *setting_byte ^= 2;
                    break;
                case 3:
                    if ((D_800B531B[0] & 1)) {
                        func_8005382C(0, START_TEXT, 0x37);
                    } else {
                        func_8005382C(0, START_TEXT, 0x36);
                    }
                    setting_byte = D_800B531B;
                    *setting_byte ^= 1;
                    break;
                case 4:
                    setting_level = D_800B531C;
                    if (*setting_level != 0) {
                        func_8005382C(0, START_TEXT, 0x4B);
                        *setting_level = 0;
                    } else {
                        func_8005382C(0, START_TEXT, 0x4A);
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

/* A choice handler (the twin of Start_choice_toggle_setting) for a setting toggle: step 0 asks Sce_flag_test about the entry's flag; when it is set, shows the message 0x3F or 0x3E according to bit 1 of D_800B531B and
 * flips that bit, else plays the sound 0x83; step 1 waits for the bit 0x08000000 of D_80098A58 to clear and then ends the handler (state 2, step 0). */
void func_8005F9E8(u32 *state_word) {
    switch ((s8)ST(2)) {
    case 0:
        if (Sce_flag_test(Start_choice_flag_offsets[ST(4)] + 0x520) != 0) {
            if ((D_800B531B[0] & 2)) {
                func_8005382C(0, START_TEXT, 0x3F);
            } else {
                func_8005382C(0, START_TEXT, 0x3E);
            }
            D_800B531B[0] ^= 2;
        } else {
            func_8001A008(0x83, 1, 0);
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


/* The choice handler of func_8005F210 for the choices 5 to 13 (byte 5 of the state word is the text entry the caller stored, byte 4 the choice): its own step (byte 2): 0 asks the scene flag
 * 0x520 + Start_choice_flag_offsets[choice] (Sce_flag_test): set sounds the accept cue 0x82 and opens the START_TEXT message of entry byte 5, clear sounds the error cue 0x83; then goes to 1, which waits
 * until the window's answer bit 27 of D_80098A58 is gone and sends the screen back to its sub-step 2. Returns nothing. */
void func_8005FAE4(u32 *state_word) {
    switch ((s8)ST(2)) {
    case 0:
        if (Sce_flag_test(Start_choice_flag_offsets[ST(4)] + 0x520) != 0) {
            func_8001A008(0x82, 1, 0);
            func_8005382C(0, START_TEXT, ST(5));
        } else {
            func_8001A008(0x83, 1, 0);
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
void func_80016D64(void);
void func_80019C20(void);
void func_8003B140(void);
void func_8001B314(void);
s32 func_8005FDE4(u8 *game);

/* The choice handler of func_8005F210 for the choice 12 (its own step in byte 2): 0 asks the scene flag 0x520 + Start_choice_flag_offsets[choice] (Sce_flag_test): set sounds the accept cue 0x82 and opens the
 * START_TEXT message 0x4C and goes on by 1, clear sounds the error cue 0x83 and sends the screen back to its sub-step 2. Step 1 runs func_8005FDE4 on Game_work and opens the message 0x4D (result 0,
 * goes on by 2), 0x4E (1) or 0x4F (2) and goes on by 1. Step 2 waits until the window's answer bit 27 of D_80098A58 is gone and sends the screen back to its sub-step 2. Step 3 waits the same,
 * then runs func_8003B140, copies Game_work's bytes +0x79 and +0x7A to +0x50 and +0x51, calls func_80017C30(0x17) and func_8001D854(0x10) and goes on by 1. Step 4 leaves the screen: func_80016D64,
 * func_8001B33C, func_8001B314, bit 11 of D_80098958 set, func_80019C20, Stage_main_step, func_8001F3C8, and Game_work's state becomes 5, sub-state 2. Returns nothing. */
void func_8005FBB4(u32 *state_word) {
    u8 *game = (u8 *)D_800C1B10; /* PS1-layout: Game_work as bytes */

    switch ((s8)ST(2)) {
    case 0:
        if (Sce_flag_test(Start_choice_flag_offsets[ST(4)] + 0x520) != 0) {
            func_8001A008(0x82, 1, 0);
            func_8005382C(0, START_TEXT, 0x4C);
            ST(2)++;
        } else {
            func_8001A008(0x83, 1, 0);
            ST(1) = 2;
            ST(2) = 0;
        }
        break;
    case 1:
        switch (func_8005FDE4(game)) {
        case 0:
            func_8005382C(0, START_TEXT, 0x4D);
            ST(2) += 2;
            break;
        case 1:
            func_8005382C(0, START_TEXT, 0x4E);
            ST(2)++;
            break;
        case 2:
            func_8005382C(0, START_TEXT, 0x4F);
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
            func_8003B140();
            game[0x50] = game[0x79]; /* PS1-layout: Game_work bytes */
            game[0x51] = game[0x7A];
            func_80017C30(0x17);
            func_8001D854(0x10);
            ST(2)++;
        }
        break;
    case 4:
        func_80016D64();
        func_8001B33C();
        func_8001B314();
        D_80098958 |= 0x800;
        func_80019C20();
        Stage_main_step();
        func_8001F3C8();
        D_800C1B10[0] = 5;
        D_800C1B11 = 2;
        break;
    }
}

/* Which message the choice 12 opens (func_8005FBB4, step 1), from Game_work: 2 (nothing to say) while the byte +0x78 is 0; otherwise the byte +0x50, less 3, picks a case: it asks a scene flag
 * (0x318, 0x319, 0x31A, 0x31B, 0x31C, 0x31F, 0x31D), some also want a range of the byte +0x51, and when they hold the bytes +0x79 / +0x7A get a pair (3 or 0x1B / 1, 5 / 0, 6 / 0, 8 / 0, 0xC / 0,
 * 0x12 / 0, 0x19 / 3) and the result is 0; a failed ask returns 2, a value of +0x50 outside the listed ones returns 1. */
s32 func_8005FDE4(u8 *game) {
    s32 ret; /* codegen: the 0 is set before the stores, so each case keeps its own `move v0,zero` and only the two byte stores are cross-jumped into one tail */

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
            ret = 0;
            game[0x79] = 5; /* PS1-layout */
            game[0x7A] = 0; /* PS1-layout */
            return ret;
        }
        return 2;
    case 3:
        if (Sce_flag_test(0x31A) != 0) {
            ret = 0;
            game[0x79] = 6; /* PS1-layout */
            game[0x7A] = 0; /* PS1-layout */
            return ret;
        }
        return 2;
    case 5:
        if (Sce_flag_test(0x31B) != 0 && (((s8 *)game)[0x51] < 3 || ((s8 *)game)[0x51] == 5)) { /* PS1-layout */
            ret = 0;
            game[0x79] = 8; /* PS1-layout */
            game[0x7A] = 0; /* PS1-layout */
            return ret;
        }
        return 2;
    case 9:
        if (Sce_flag_test(0x31C) != 0 && ((s8 *)game)[0x51] == 0) { /* PS1-layout */
            ret = 0;
            game[0x79] = 0xC; /* PS1-layout */
            game[0x7A] = 0; /* PS1-layout */
            return ret;
        }
        return 2;
    case 12:
        if (Sce_flag_test(0x31A) != 0) {
            ret = 0;
            game[0x79] = 6; /* PS1-layout */
            game[0x7A] = 0; /* PS1-layout */
            return ret;
        }
        return 2;
    case 15:
        if (Sce_flag_test(0x31F) != 0) {
            ret = 0;
            game[0x79] = 0x12; /* PS1-layout */
            game[0x7A] = 0; /* PS1-layout */
            return ret;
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

/* The choice handler of func_8005F210 for the choices 14 to 17 (its own step in byte 2): 0 asks the three scene flags 0x520 + Start_choice_flag_offsets[choice] and the two after it (Sce_flag_test): any set sounds the
 * accept cue 0x82 and opens the START_TEXT message 0x47, none sounds the error cue 0x83; goes on by 1. Step 1 waits until the window's answer bit 27 of D_80098A58 is gone and sends the screen
 * back to its sub-step 2. Returns nothing. */
void func_8005FFBC(u32 *state_word) {
    switch ((s8)ST(2)) {
    case 0:
        if (Sce_flag_test(Start_choice_flag_offsets[ST(4)] + 0x520) != 0 || Sce_flag_test(Start_choice_flag_offsets[ST(4)] + 0x521) != 0 || Sce_flag_test(Start_choice_flag_offsets[ST(4)] + 0x522) != 0) {
            func_8001A008(0x82, 1, 0);
            func_8005382C(0, START_TEXT, 0x47);
        } else {
            func_8001A008(0x83, 1, 0);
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
extern u32 D_800A38F0[];
void func_8006147C(u32 *state_word);

/* A message step of the START screen (a step routine through D_8008DBB0, state word `state_word`, sub-step in byte 1): sub-step 0 prepares the screen (Moji_work_stop_all, func_80063F28(-1),
 * Cd_enqueue_6) and 1 opens message 0x1D, starts the screen effect 0x20007 and draws (Start_buster_bars_draw) once the CD queue is idle. Sub-step 2 each frame: answer 2 in a window with
 * bits 30 and 27 (flags & 0x480000FF == 0x48000002) queues Cd_enqueue_6(0x16) and goes on; otherwise, while no window is open (bit 27 clear), the pad word D_80098B30 picks which
 * button bit counts (bit 16 set: 0x40000, else 0x80000) and when it is down func_80060248 runs; then it draws and runs Start_choice_cycle. Sub-step 3 waits for the CD queue and
 * ends the screen by clearing the state word. Always returns 0. The screen is not identified, so the name stays. */
s32 Start_buster_screen_step(u32 *state_word) {
    u8 *state = (u8 *)state_word;

    switch ((s8)state[1]) {
    case 0:
        Moji_work_stop_all();
        func_80063F28(-1);
        Cd_enqueue_6(0xCD);
        state[1]++;
        break;
    case 1:
        if (Cd_is_busy() == 0) {
            Cd_enqueue_7_file(0x16);
            func_8005382C(0, START_TEXT, 0x1D);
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
                u32 pad = D_80098B30;
                u32 mask = pad & 0x10000; /* the bit test and the mask share one variable: that gives the original's register */

                if (mask == 0) {
                    mask = 0x80000;
                } else {
                    mask = 0x40000;
                }

                if (pad & mask) {
                    func_80060248(state_word);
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

/* A START-screen helper: sets the byte at +6 of the state word's record to 3 and copies ten of its bytes (the byte at +0x12 to +0x10, +0x15 to +0x13, +0x1A to +0x18, +0x1D to +0x1B,
 * +0x22 to +0x20, +0x25 to +0x23, +0x2A to +0x28, +0x2D to +0x2B, +0x32 to +0x30, +0x35 to +0x33). What the record holds was not read, so the name stays. */
void func_80060248(u32 *state_word) {
    u8 *rec = (u8 *)state_word;

    /* PS1-layout: the state word's record, bytes +6 and +0x10 .. +0x35 (ten copies, each source 2 bytes above its destination) */
    rec[6] = 3;
    rec[0x10] = rec[0x12];
    rec[0x13] = rec[0x15];
    rec[0x18] = rec[0x1A];
    rec[0x1B] = rec[0x1D];
    rec[0x20] = rec[0x22];
    rec[0x23] = rec[0x25];
    rec[0x28] = rec[0x2A];
    rec[0x2B] = rec[0x2D];
    rec[0x30] = rec[0x32];
    rec[0x33] = rec[0x35];
}

void func_80062118(s32 n);

/* A START-screen helper (state word `state_word`, whose record holds five pairs of "from" (+0x10, +0x13, ...) and "to" cells (+0x11, +0x14, ...) and the blended results in front of them): with the
 * step counter in byte 6 (signed) non-zero, every result cell (+0x12, +0x15, +0x1A, +0x1D, +0x22, +0x25, +0x2A, +0x2D, +0x32, +0x35) is the "to" cell minus ((to - from) * counter >> 2) and the
 * counter is stepped down once (after the last cell); with it zero the results are the "to" cells. Then mode == 0 draws the eight cells +0x12 ... +0x2D with func_80061A2C (x 0xCB, rows 0x28,
 * 0x32, 0x3C, 0x46 and the which flag 0 / 1), else the five cells +0x12, +0x1A, +0x22, +0x2A, +0x32 with their flags (+0x16, ...) through func_80061C50 (x 0xA4, rows 0x9E, 0xA8, 0xB2, 0xBC, 0xC6) and, when
 * byte 5 is non-zero, func_80062118(byte 5). */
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
        func_80061A2C(0xCB, 0x28, ST(0x12), 0);
        func_80061A2C(0xCB, 0x28, ST(0x15), 1);
        func_80061A2C(0xCB, 0x32, ST(0x1A), 0);
        func_80061A2C(0xCB, 0x32, ST(0x1D), 1);
        func_80061A2C(0xCB, 0x3C, ST(0x22), 0);
        func_80061A2C(0xCB, 0x3C, ST(0x25), 1);
        func_80061A2C(0xCB, 0x46, ST(0x2A), 0);
        func_80061A2C(0xCB, 0x46, ST(0x2D), 1);
        return;
    }
    func_80061C50(0xA4, 0x9E, ST(0x12), ST(0x16));
    func_80061C50(0xA4, 0xA8, ST(0x1A), ST(0x1E));
    func_80061C50(0xA4, 0xB2, ST(0x22), ST(0x26));
    func_80061C50(0xA4, 0xBC, ST(0x2A), ST(0x2E));
    func_80061C50(0xA4, 0xC6, ST(0x32), ST(0x36));
    if (ST(5) != 0) {
        func_80062118(ST(5));
    }
}

/* A START-screen helper: calls func_8006147C and then Start_buster_bars_blend(.., 0) with the state word D_800A38F0 (the word the step routines of D_8008DBB0 get). func_8006147C clears eight bytes of the state word and feeds each player's entry byte to func_80061640 / func_80061740; Start_buster_bars_blend blends the five cell pairs of the record toward their targets and draws them (the screen is not identified). */
void Start_buster_bars_draw(void) {
    func_8006147C(D_800A38F0);
    Start_buster_bars_blend(D_800A38F0, 0);
}

#ifdef NON_MATCHING
/* The START screen's step for the D-pad down press (the START-DOWN variant; a step routine through D_8008DBB0, state word `state_word`, sub-step in byte 1, jump table jtbl_8001134C): 0 prepares
 * (closes the windows, stops the screen effects, queues the CD read 0xCD); 1 waits for the CD, queues file 0x16, opens the first message (0x5C or 0x5D by player byte +0x170), and unless a window
 * is up (D_80098A58 bit 26) the second (0x2F), starts the four screen effects (0x2001C only when player byte +0x172 is 0, 0x20009, 0x20017, 0x20008) and draws (func_80061840); 2 reads the
 * window's answer (D_80098A58 bit 30, low byte): 0 and 2 sound and go on (2 also re-queues the CD read 0x16), 1 starts the message of the player's slot (0x61, 0x60, 0x5E or 0x5F, toggling
 * player bytes +0x44F and +0x170), no answer runs Start_choice_cycle; 3 is the choice list (D_80098B2D picks the entry, Sce_flag_test asks whether it exists, the effects 0x2000x / 0x2001C / 0x20016
 * are its cursor, D_80098B30 bit 18 runs func_80060248, an answer starts the entry's message 0xE4 + choice, the pad buttons 0x1008 leave); 4 and 5 wait for window bit 27 to clear and go back to
 * 3 and 1; 6 waits for the CD and clears the state word. Always returns 0. FUNCTIONAL: 24 differing lines of the asm (score 220, 1,252 B against 1,256: case 3's one func_80061840(state_word, list_pos) call after the f172 test, the asm's shared tail, puts pl in s1; the asm copies the choice byte into a second register, this C does not; m7-regperm2); typed player fields, no second player pointer; the form with 16 lines (score 135) wrapped case 1 in a one-iteration do-while, a scheduling device, and was dropped by m7-dwaudit; docs/hard-ptrorder.md,
 * "The START-DOWN step"); test src/pc/functest/func_80060618.c. The screen is not identified, so the name stays. */
extern u8 D_80098B2D;

s32 func_80060618(u32 *state_word) {
    u32 list_pos;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    u16 pad = D_800C0C2A[0];
    s32 flags;

    switch ((s8)ST(1)) {
    case 0:
        Moji_work_stop_all();
        func_80063F28(-1);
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
            func_8005382C(0, START_TEXT, 0x5C);
        } else {
            func_8005382C(0, START_TEXT, 0x5D);
        }
        if ((D_80098A58 & 0x04000000) == 0) {
            func_8005382C(1, START_TEXT, 0x2F);
            if ((s8)pl->f172 == 0) {
                Screen_fx_start(0, 0x2001C);
            }
            Screen_fx_start(1, 0x20009);
            Screen_fx_start(2, 0x20017);
            Screen_fx_start(3, 0x20008);
            func_80061840(state_word, 0);
        }
        Start_buster_bars_blend(state_word, 1);
        ST(1)++;
        break;
    case 2:
        flags = D_80098A58;
        if (flags & 0x40000000) {
            u32 ans = flags & 0xFF;
            switch (ans) {
            case 0:
                func_8001A008(0x82, 1, 0);
                ST(1)++;
                break;
            case 1: {
                s32 slot = (s8)pl->f172;

                if (slot == 0) {
                    func_8005382C(0, START_TEXT, 0x61);
                } else if ((s8)pl->f44E <= 0) {
                    func_8005382C(0, START_TEXT, 0x60);
                } else if (pl->f44F == 0) {
                    func_8005C218(slot + 0x80);
                    func_8005382C(0, START_TEXT, 0x5E);
                    pl->f44F = 1;
                    pl->f170 = pl->f172;
                } else {
                    func_8005382C(0, START_TEXT, 0x5F);
                    pl->f44F = 0;
                    pl->f170 = 0;
                }
                ST(1) += 3;
                break;
            }
            case 2:
                func_8001A008(0x83, 1, 0);
                Moji_work_stop_all();
                func_80063F28(-1);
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
            u8 choice = D_80098B2D;

            ST(4) = choice;
            ST(5) = choice;
            if (choice != 0) {
                ST(5) = choice + 1;
            }
        }
        list_pos = ST(5);
        if (ST(4) < 0xD && Sce_flag_test(list_pos + 0x4C0) != 0) {
            Screen_fx_start(1, ST(4) + 9 | 0x20000);
            if ((s8)pl->f172 == list_pos) {
                Screen_fx_start(0, 0x2001C);
            } else {
                func_80063F28(0);
            }
            func_80061840(state_word, list_pos);
        } else {
            ST(5) = 0;
            Screen_fx_start(1, 0x20016);
            func_80063F28(0);
            func_80061840(state_word, -1);
        }
        if (D_80098B30 & 0x40000) {
            func_80060248(state_word);
        }
        if (D_80098A58 & 0x40000000) {
            if (ST(4) == 0xD) {
                func_8001A008(0x82, 1, 0);
                ST(1) += 2;
            } else if (Sce_flag_test(list_pos + 0x4C0) != 0) {
                func_8001A008(0x82, 1, 0);
                func_8005382C(0, START_TEXT, ST(4) + 0xE4);
                ST(1)++;
            } else {
                func_8001A008(0x83, 1, 0);
            }
        } else if (pad & 0x1008) {
            func_8001A008(0x83, 1, 0);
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
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8005ECE0", func_80060618);
#endif

extern u32 D_8008CB64[]; /* a data word read as the message text address; unsized, so not gp-relative */

/* A START screen step routine (state word `state_word`, whose byte 1 is the sub-step; reached from the START screen by the L1 route of the userpath44 sweep, the screen is not identified). Sub-step 0
 * prepares the screen (Moji_work_stop_all, func_80063F28(-1), Cd_enqueue_6(0xCC)); 1 queues the read of file 0x16 and opens a text from the data word D_8008CB64 once the CD queue is idle; 2 waits for
 * an answer (D_80098A58 bit 30) or button bit 3 of the pad halfword D_800C0C2A (which also sounds the cue 0x83), then closes the window, copies the row D_800C1B64 of the table D_8008A04C into the
 * player record's 16 halfwords at +0x124 (Actor_pad_masks_load) and queues Cd_enqueue_6(0x16), else lets Start_choice_cycle poll; 3 waits for the CD queue and clears the state word, which ends the screen. Always returns 0. */
s32 func_80060B00(u32 *state_word) {
    switch ((s8)ST(1)) {
    case 0:
        Moji_work_stop_all();
        func_80063F28(-1);
        Cd_enqueue_6(0xCC);
        ST(1)++;
        break;
    case 1:
        if (Cd_is_busy() == 0) {
            Cd_enqueue_7_file(0x16);
            func_8005382C(0, D_8008CB64[0], -1);
            ST(1)++;
        }
        break;
    case 2:
        if ((D_80098A58 & 0x40000000) || (D_800C0C2A[0] & 8)) {
            if (D_800C0C2A[0] & 8) {
                func_8001A008(0x83, 1, 0);
            }
            Moji_work_stop_all();
            Actor_pad_masks_load((CornerRec *)D_800B51B0, D_800C1B64[0]);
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

extern u32 D_8008CE78;
extern u32 D_8008CE84;
void func_80013420(void);
void func_80012F78(void (*fn)(void));
void func_800665E8(void);
void Cd_enqueue_2(s32 file, s32 routine, s32 extra);

/* A two-question step of the START screen (a step routine through D_8008DBB0, state word `state_word`, sub-step in byte 1; the status strip is drawn each frame): sub-step 0 opens
 * the first message (D_8008CE78); 1 waits for its answer (D_80098A58 bit 30): answer 0 opens the second message (D_8008CE84), any other answer ends the screen (state word = 0);
 * 2 waits for the second answer: any answer but 0 ends the screen, 0 runs Moji_work_stop_all, func_80063BA8, func_80063EF0, func_800665E8, func_8001B314 and
 * func_8001B33C, queues Cd_enqueue_2(0, 1, 0), plays sound 0x1FE, sets D_80098AA8 = 1 and hands func_80013420 to func_80012F78 (the leave of the screen). Always returns 0. The screen is not identified, so the name stays. */
s32 func_80060C70(u32 *state_word) {
    u8 *state = (u8 *)state_word;
    s32 flags;

    func_80061E0C();
    switch ((s8)state[1]) {
    case 0:
        func_8005382C(0, D_8008CE78, -1);
        state[1]++;
        break;
    case 1:
        flags = D_80098A58;
        if (flags & 0x40000000) {
            if ((flags & 0xFF) == 0) {
                func_8005382C(0, D_8008CE84, -1);
                state[1]++;
            } else {
                *state_word = 0;
            }
        }
        break;
    case 2:
        flags = D_80098A58;
        if (flags & 0x40000000) {
            if ((flags & 0xFF) != 0) {
                *state_word = 0;
            } else {
                Moji_work_stop_all();
                func_80063BA8();
                func_80063EF0();
                func_800665E8();
                func_8001B314();
                func_8001B33C();
                Cd_enqueue_2(0, 1, 0);
                func_8001DCD0(0x1FE);
                D_80098AA8.state_sub = 1;
                func_80012F78(func_80013420);
            }
        }
        break;
    }
    return 0;
}

#ifdef NON_MATCHING /* FUNCTIONAL: m7-bytepair3 (2026-11-17): the halfword read of D_800B5600 bytes 0 and 1 builds byte-identical only as one lhu over two elements of one byte array, a cast read (D16) the pair-read macro's limits refuse (devicelint: `X` or `X[0]` of two adjacent byte objects); docs/hard-m7-bytepair3.md; equiv: src/pc/functest/func_80060DB8.c */
/* A step of the START screen (D_800A38F8 holds the snapshot record `snap`): compares the snapshot's values (the halfword at +8 with D_800B5600, the byte +0xA with
 * D_800B5602, the signed byte +0xB with D_800B5320) with the world; if any differ it runs Actor_action_flags_reset and func_800423C8 on the player, asks for func_8002EE90(8, 0x80)
 * when the saved mode (+0xB) is not the player's current one (+0x170) and clears the player's +0x110. Always returns 1 (the step is done). */
s32 func_80060DB8(u8 *snap) {
    u8 *player = D_800B51B0;

    /* PS1-layout: the snapshot bytes +8..+0xB; the halfword at +8 assembled little-endian from its two bytes */
    if (snap[0xB] != (s8)D_800B5320[0] || (u16)(snap[8] | (u32)snap[9] << 8) != PS1_GET_BYTE_PAIR_HALF(D_800B5600[0], D_800B5600[1]) /* one lhu over the first two list bytes */ || snap[0xA] != D_800B5600[2]) {
        Actor_action_flags_reset(player);
        func_800423C8(player);
        if (snap[0xB] != ((PL_WORK *)player)->f170) {
            func_8002EE90(8, 0x80);
        }
        ((PL_WORK *)player)->f110 = 0;
    }
    return 1;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8005ECE0", func_80060DB8);
#endif

/* A START-screen helper (the sub-step that waits for the answer calls it): when the pad halfword D_800C0C2A has bit 0x8 or 0x1000 it plays sound 0x83, closes the message windows, stops all screen
 * effects, queues CD command 0x16 and returns 1; else 0. */
s32 Start_cancel_check(void) {
    if (D_800C0C2A[0] & 0x1008) {
        func_8001A008(0x83, 1, 0);
        Moji_work_stop_all();
        func_80063F28(-1);
        Cd_enqueue_6(0x16);
        return 1;
    }
    return 0;
}

/* A START-screen helper (the waiting sub-steps call it): when the pad halfword D_800C0C2A has bit 0x400 or 0x800 it plays sound 0x82, closes the message windows, stops all screen effects,
 * steps the choice (byte 0 of the state word, a signed byte) down for 0x400 (below 2 it becomes 6) or up for 0x800 (from 7 it becomes 2), and clears the sub-step (byte 1) and the halfword at +2. */
void Start_choice_cycle(u32 *state_word) {
    u32 pad = D_800C0C2A[0];

    if (pad & 0xC00) {
        func_8001A008(0x82, 1, 0);
        Moji_work_stop_all();
        func_80063F28(-1);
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
extern PlOrderRow D_8008FE67[]; /* rows of 8 bytes starting at 0x8008FE60; the symbol sits at the byte +7 of the first row, the key of func_80061224 */

void Player_order_swap(u8 *base, s32 i, s32 j);
extern PlOrderRow D_8008FE64[], D_8008FE65[], D_8008FE66[]; /* with D_8008FE67: the bytes +4 to +7 of the 8-byte rows, the keys of func_80060F84, func_80061064, func_80061144 and func_80061224 */

/* The sort of func_80061224 by the signed byte +4 of the rows (D_8008FE64, with the 8-byte stride; the argument is not used, its callers pass the record). */
void func_80060F84(u8 *unused) {
    u8 *base = D_800B51B0;
    s32 pass;
    s32 j;

    for (pass = 0; pass < 0x1F; pass++) {
        for (j = 0; j < 0x1F - pass; j++) {
            u8 *pair = base + j; /* PS1-layout: the list at +0x454 */
            s32 next = pair[0x455];
            s32 cur;

            if (next != 0) {
                cur = pair[0x454];
                if (cur == 0 || D_8008FE64[cur - 1].key < D_8008FE64[next - 1].key) {
                    Player_order_swap(base, j, j + 1);
                }
            }
        }
    }
}

/* The sort of func_80061224 by the signed byte +5 of the rows (D_8008FE65, with the 8-byte stride; the argument is not used, its callers pass the record). */
void func_80061064(u8 *unused) {
    u8 *base = D_800B51B0;
    s32 pass;
    s32 j;

    for (pass = 0; pass < 0x1F; pass++) {
        for (j = 0; j < 0x1F - pass; j++) {
            u8 *pair = base + j; /* PS1-layout: the list at +0x454 */
            s32 next = pair[0x455];
            s32 cur;

            if (next != 0) {
                cur = pair[0x454];
                if (cur == 0 || D_8008FE65[cur - 1].key < D_8008FE65[next - 1].key) {
                    Player_order_swap(base, j, j + 1);
                }
            }
        }
    }
}

/* The sort of func_80061224 by the signed byte +6 of the rows (D_8008FE66, with the 8-byte stride; the argument is not used, its callers pass the record). */
void func_80061144(u8 *unused) {
    u8 *base = D_800B51B0;
    s32 pass;
    s32 j;

    for (pass = 0; pass < 0x1F; pass++) {
        for (j = 0; j < 0x1F - pass; j++) {
            u8 *pair = base + j; /* PS1-layout: the list at +0x454 */
            s32 next = pair[0x455];
            s32 cur;

            if (next != 0) {
                cur = pair[0x454];
                if (cur == 0 || D_8008FE66[cur - 1].key < D_8008FE66[next - 1].key) {
                    Player_order_swap(base, j, j + 1);
                }
            }
        }
    }
}

/* Sorts the 32 list bytes at player record + 0x454 (D_800B51B0; the argument is not used, its callers pass the record) by a bubble sort of 31 passes: a byte moves up
 * (Player_order_swap swaps it with its neighbour) when it is not 0 and the byte before it is 0 or has the smaller key, the key of an entry n being the signed byte +7 of row n - 1 of
 * the 8-byte rows at 0x8008FE60 (the symbol D_8008FE67 is that byte of row 0). So the list ends in descending key order, empty (0) slots last. func_80060F84, func_80061064 and func_80061144
 * sort the same list by the bytes +4, +5 and +6 of the rows. */
void func_80061224(u8 *unused) {
    u8 *base = D_800B51B0;
    s32 pass;
    s32 j;

    for (pass = 0; pass < 0x1F; pass++) {
        for (j = 0; j < 0x1F - pass; j++) {
            u8 *pair = base + j; /* PS1-layout: the list at +0x454 */
            s32 next = pair[0x455];
            s32 cur;

            if (next != 0) {
                cur = pair[0x454];
                if (cur == 0 || D_8008FE67[cur - 1].key < D_8008FE67[next - 1].key) {
                    Player_order_swap(base, j, j + 1);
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

/* Rebuilds the four stat bytes at player record + 0x4FC..0x4FF (signed, each capped at 7 at the end): clears the four bytes (f4FC..f4FF), then for each player (two, or three when
 * scene flag 0x526 is set) whose byte at player record + 0x450 + n is not 0 adds the row (that byte minus 1) of the 8-byte table at 0x8008FE60, its bytes +4 to +7, into them. The
 * list byte is the entry that is picked (see func_8006147C); what the four stats are is not identified, so the name stays. Proposed name Buster_levels_rebuild (m7-callmap1 call map, docs/naming-log.md). */
void func_80061320(void) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 count = Sce_flag_test(0x526) != 0 ? 3 : 2;
    s32 n;

    ((PL_WORK *)D_800B51B0)->f4F4.f4FC = 0;
    ((PL_WORK *)D_800B51B0)->f4F4.f4FD = 0;
    ((PL_WORK *)D_800B51B0)->f4F4.f4FE = 0;
    ((PL_WORK *)D_800B51B0)->f4F4.f4FF = 0;
    for (n = 0; n < count; n++) {
        s32 entry = ((u8 *)pl + n)[0x450]; /* PS1-layout: the picked entry of player n */

        if (entry != 0) {
            s32 ofs = (entry - 1) * 8;

            pl->f4F4.f4FC += ((u8 *)D_8008FE64)[ofs];
            pl->f4F4.f4FD += ((u8 *)D_8008FE65)[ofs];
            pl->f4F4.f4FE += ((u8 *)D_8008FE66)[ofs];
            pl->f4F4.f4FF += ((u8 *)D_8008FE67)[ofs];
        }
    }
    if (pl->f4F4.f4FC >= 8) {
        pl->f4F4.f4FC = 7;
    }
    if (pl->f4F4.f4FD >= 8) {
        pl->f4F4.f4FD = 7;
    }
    if (pl->f4F4.f4FE >= 8) {
        pl->f4F4.f4FE = 7;
    }
    if (pl->f4F4.f4FF >= 8) {
        pl->f4F4.f4FF = 7;
    }
}

extern u8 D_80098B2D, D_80098B31;

/* A START-screen helper (the L2+START variant; state word `state_word`; Start_buster_bars_draw runs it with Start_buster_bars_blend): clears the eight bytes +0x11, +0x14, +0x19, +0x1C, +0x21, +0x24, +0x29, +0x2C
 * of the state word, then walks the players (two, or three when scene flag 0x526 is set) and hands each one's byte at player record + 0x450 + n (the entry that is picked, 0 = none; the
 * calls get it minus 1) to func_80061640 and func_80061740. With the message flag 0x08000000 both calls run for every player that has an entry; with the pad bit 0x10000 of D_80098B30 the
 * second runs unless the player is the one D_80098B2D names; otherwise the player D_80098B2D names gets D_80098B31 for the second call. Proposed name Start_buster_bars_sum (m7-callmap1 call map, docs/naming-log.md). */
void func_8006147C(u32 *state_word) {
    u8 *players = D_800B51B0;
    s32 player_no;
    s32 entry;
    s32 count = Sce_flag_test(0x526) != 0 ? 3 : 2;

    ST(0x14) = 0;
    ST(0x11) = 0;
    ST(0x1C) = 0;
    ST(0x19) = 0;
    ST(0x24) = 0;
    ST(0x21) = 0;
    ST(0x2C) = 0;
    ST(0x29) = 0;
    if (D_80098A58 & 0x08000000) {
        for (player_no = 0; player_no < count; player_no++) {
            entry = (players + player_no)[0x450]; /* PS1-layout */
            if (entry != 0) {
                func_80061640(state_word, entry - 1);
                func_80061740(state_word, entry - 1);
            }
        }
    } else if (D_80098B30 & 0x10000) {
        for (player_no = 0; player_no < count; player_no++) {
            entry = (players + player_no)[0x450]; /* PS1-layout */
            if (entry != 0) {
                func_80061640(state_word, entry - 1);
            }
            if (player_no != D_80098B2D && entry != 0) {
                func_80061740(state_word, entry - 1);
            }
        }
    } else {
        for (player_no = 0; player_no < count; player_no++) {
            entry = (players + player_no)[0x450]; /* PS1-layout */
            if (entry != 0) {
                func_80061640(state_word, entry - 1);
            }
            if (player_no == D_80098B2D) {
                entry = D_80098B31;
            }
            if (entry != 0) {
                func_80061740(state_word, entry - 1);
            }
        }
    }
}

/* Adds the keys of the order row `entry` (D_8008FE64.., the signed bytes +4 to +7 of the 8-byte rows) times 10 to the four bytes +0x11, +0x19, +0x21, +0x29 of the state word and clamps them (the
 * first three at 0x46, the last at 0x28). func_8006147C calls it for each player's pick; func_80061740 does the same for the bytes +0x14, +0x1C, +0x24, +0x2C. */
void func_80061640(u32 *state_word, s32 entry) {
    ST(0x11) += D_8008FE64[entry].key * 10;
    ST(0x19) += D_8008FE65[entry].key * 10;
    ST(0x21) += D_8008FE66[entry].key * 10;
    ST(0x29) += D_8008FE67[entry].key * 10;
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

/* The twin of func_80061640 for the bytes +0x14, +0x1C, +0x24, +0x2C of the state word (clamps 0x46, 0x46, 0x46, 0x28). */
void func_80061740(u32 *state_word, s32 entry) {
    ST(0x14) += D_8008FE64[entry].key * 10;
    ST(0x1C) += D_8008FE65[entry].key * 10;
    ST(0x24) += D_8008FE66[entry].key * 10;
    ST(0x2C) += D_8008FE67[entry].key * 10;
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

extern u8 D_8008D7E8[]; /* the table D_8008D7EC starts at +4 of: rows of 20 bytes (five 4-byte columns), indexed by D_8008DB08[slot] and a signed byte of the player record */

/* A START-screen helper (the START-DOWN step draws with it; state word `state_word`): for slot < 0 clears the five cell bytes of the state word's record (+0x11, +0x19, +0x21, +0x29, +0x31) and their five
 * flags (+0x16, +0x1E, +0x26, +0x2E, +0x36). Otherwise each cell byte is the entry of the table row D_8008DB08[slot] (column k = 0..4, 4 bytes apart) that the signed byte at player record +
 * 8 * slot + 0x4F4 + k picks, and its flag is 1 when that byte is 0xFF (the cell then holds 0x58, "empty"), else 0. */
void func_80061840(u32 *state_word, s32 slot) {
    u8 *player = D_800B51B0;
    u16 *row_sel;
    u8 *picks;
    u8 *tbl;
    s32 row_off;

    if (slot < 0) {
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
    row_sel = &D_8008DB08[slot];
    row_off = *row_sel * 20; /* artificial local: with the product inline in the first column the registers differ */
    picks = player + slot * 8; /* PS1-layout: per-player words 8 bytes apart */
    tbl = D_8008D7E8;
    /* PS1-layout: D_8008D7E8 is rows of 20 bytes (row_off = slot's row * 20) of five columns 4 bytes apart (tbl + 0 .. 16); each column is read by the signed pick byte of the player */
    ST(0x11) = Table_add(row_off, tbl)[(s8)picks[0x4F4]];
    ST(0x19) = Table_add(*row_sel * 20, tbl + 4)[(s8)picks[0x4F5]];
    ST(0x21) = Table_add(*row_sel * 20, tbl + 8)[(s8)picks[0x4F6]];
    ST(0x29) = Table_add(*row_sel * 20, tbl + 12)[(s8)picks[0x4F7]];
    ST(0x31) = Table_add(*row_sel * 20, tbl + 16)[(s8)picks[0x4F8]];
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

/* A POLY_FT4 (0x28 bytes) with the texture coordinates as halfwords, which the original stores in one go (func_80061A2C, func_80061C50). */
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

#ifdef NON_MATCHING /* FUNCTIONAL: 111 differing lines, 528 B built against the original's 548 (score 7778): the original keeps the packet pointer in a register that it advances by 0x28 after each packet (a copy for the final link); gcc folds the chain of packet addresses into offsets of one base (size and registers differ, docs/hard-ptrorder.md); equiv: src/pc/functest/func_80061A2C.c */
/* Draws two quads side by side as one packet chain from the scratchpad's packet pointer (0x1F800070) and links it into the ordering table of the display buffer D_80098934 points at:
 * both are 5 high at the row y + 2 * which, the first from x to x + width + 6, the second from x + width + 6 to x + width + 10, textured from the rows (which * 8 + 0x90, + 0x95) of the page (the START screen's digits/cells:
 * the screen is not identified). With which == 0 and (y == 0x46, width == 0x28) or (y != 0x46, width == 0x46) a sprite (code 0x64) follows at x + 0x18 (width 0x46) or x + 0xA. Proposed name Start_bar_draw (m7-callmap1 call map, docs/naming-log.md). */
void func_80061A2C(s32 x, s32 y, s32 width, s32 which) {
    u32 *start = PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
    Ft4H *p = (Ft4H *)start;
    Ft4H *q = p + 1;
    s32 row = y + which * 2;
    u32 col = ((u32)which * 8u + 0x90u) << 8;
    u32 col2 = ((u32)which * 8u + 0x95u) << 8;
    DispBuf *ot;

    p->tag = (9 << PSX_TAG_LEN_SHIFT) | PSX_LINK(q);
    p->x2 = x;
    p->x0 = x;
    p->uv0 = col | 0x60;
    p->uv1 = col | 0x61;
    p->uv2 = col2 | 0x60;
    p->rgb = 0x2C808080;
    p->x3 = x + width + 6;
    p->x1 = x + width + 6;
    p->y1 = row;
    p->y0 = row;
    p->y3 = row + 5;
    p->y2 = row + 5;
    p->tpage = 0xC;
    p->clut = 0x3E83;
    p->uv3 = col2 | 0x61;
    p = q;
    q = p + 1;
    p->tag = (9 << PSX_TAG_LEN_SHIFT) | PSX_LINK(q);
    p->uv0 = col | 0x6F;
    p->uv1 = col | 0x73;
    p->uv2 = col2 | 0x6F;
    p->rgb = 0x2C808080;
    p->x2 = x + width + 6;
    p->x0 = x + width + 6;
    p->x3 = x + width + 10;
    p->x1 = x + width + 10;
    p->y1 = row;
    p->y0 = row;
    p->y3 = row + 5;
    p->y2 = row + 5;
    p->tpage = 0xC;
    p->clut = 0x3E83;
    p->uv3 = col2 | 0x73;
    p = q;
    if (which == 0) {
        if ((y == 0x46 && width == 0x28) || (y != 0x46 && width == 0x46)) {
            SprtW *s = (SprtW *)p;

            q = p + 1;
            s->tag = (4 << PSX_TAG_LEN_SHIFT) | PSX_LINK(q);
            s->rgb = 0x64808080;
            s->x0 = width == 0x46 ? x + 0x18 : x + 0xA;
            s->y0 = y;
            s->uvclut = 0x3E82F028;
            s->wh = 0x60018;
            p = q;
        }
    }
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) = PS1_A(p);
    ot = PS1_P(DispBuf, D_80098934[0]);
    addPrims(&ot->ot, start, (u32 *)p - 10);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8005ECE0", func_80061A2C);
#endif

#ifdef NON_MATCHING /* FUNCTIONAL: 96 differing lines, 412 B built against the original's 444 (score 5235): the original keeps the packet pointer in a register that it advances by 0x28 after each packet (a copy for the final link); gcc folds the chain of packet addresses into offsets of one base (size and registers differ, docs/hard-ptrorder.md); equiv: src/pc/functest/func_80061C50.c */
/* Draws two textured quads (width wide, the second 4 wider) 8 high at (x, y), and, when flag is not 0 and width is 0x58, a sprite (code 0x64) at x + 0x18, as one packet chain from the scratchpad's
 * packet pointer (0x1F800070), linked into the ordering table of the display buffer D_80098934 points at. The START-DOWN step's cells (Start_buster_bars_blend: x 0xA4, rows 0x9E ... 0xC6, the width
 * and the flag from the cell bytes); which screen part they are is not identified. */
void func_80061C50(s32 x, s32 y, s32 width, s32 flag) {
    u32 *start = PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
    Ft4H *p = (Ft4H *)start;
    Ft4H *q = p + 1;
    DispBuf *ot;

    p->tag = (9 << PSX_TAG_LEN_SHIFT) | PSX_LINK(q);
    p->x2 = x;
    p->x0 = x;
    p->uv0 = 0x9048;
    p->uv1 = 0x9049;
    p->uv2 = 0x9848;
    p->rgb = 0x2C808080;
    p->x3 = x + width;
    p->x1 = x + width;
    p->y1 = y;
    p->y0 = y;
    p->y3 = y + 8;
    p->y2 = y + 8;
    p->tpage = 0xC;
    p->clut = 0x3E83;
    p->uv3 = 0x9849;
    p = q;
    q = p + 1;
    p->tag = (9 << PSX_TAG_LEN_SHIFT) | PSX_LINK(q);
    p->uv0 = 0x904C;
    p->uv1 = 0x9050;
    p->uv2 = 0x984C;
    p->rgb = 0x2C808080;
    p->x2 = x + width;
    p->x0 = x + width;
    p->x3 = x + width + 4;
    p->x1 = x + width + 4;
    p->y1 = y;
    p->y0 = y;
    p->y3 = y + 8;
    p->y2 = y + 8;
    p->tpage = 0xC;
    p->clut = 0x3E83;
    p->uv3 = 0x9850;
    p = q;
    if (flag != 0) {
        if (width == 0x58) {
            SprtW *s = (SprtW *)p;

            q = p + 1;
            s->tag = (4 << PSX_TAG_LEN_SHIFT) | PSX_LINK(q);
            s->rgb = 0x64808080;
            s->x0 = x + 0x18;
            s->y0 = y;
            s->uvclut = 0x3E82F828;
            s->wh = 0x80028;
            p = q;
        }
    }
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) = PS1_A(p);
    ot = PS1_P(DispBuf, D_80098934[0]);
    addPrims(&ot->ot, start, (u32 *)p - 10);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8005ECE0", func_80061C50);
#endif


#ifdef NON_MATCHING /* FUNCTIONAL: 90 differing lines of the asm (552 / 540 B) after the time box: the original keeps the primitive pointer in a3 with a copy s0 for the final link, gcc takes the base from the copy; equiv: src/pc/functest/func_80061E0C.c */
extern u32 D_800C1B1C[]; /* the frame counter (30 per second) */
/* Draws the START screen's status strip as one primitive chain, from the scratchpad's primitive pointer (0x1F800070), and links it into the ordering table of the display buffer D_80098934
 * points at: a draw-mode packet (0xE100000D), then one 8 x 8 sprite (code 0x64) a 16 units of the gauge maximum D_800B5260 (x = 0x31 + 5 a sprite, y = 0x24; the texture word picks the full,
 * the part-filled or the empty cell by the current value D_800B521E), then three numbers from the asm func_80062028 (the Zenny D_800C1B2C, 6 digits at (0xA4, 0x24), the hours and the
 * minutes of the play time D_800C1B1C: 108,000 and 1,800 counts to the hour and the minute). The pointer is written back past the last number. Proposed name: Status_strip_draw.
 * The tags are made with the libgpu accessors (C6), the accesses in the asm's order: the last tag word is read before D_80098934, the table's word is read twice (the link copied into the
 * last tag, then the table's own link set to the head). Proposed name Start_status_strip_draw (m7-callmap1 call map, docs/naming-log.md). */
void func_80061E0C(void) {
    typedef struct {u32 tag, rgb, xy, uv, wh;} Packet;
    PS1_LAYOUT(Packet, 20);
    u32 *start = PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
    Packet *prim = (Packet *)start;
    s32 last_cell = (PLAYER_LIFE_MAX - 1) >> 4;
    s32 life = PLAYER_LIFE;
    s32 i = 0;
    u32 buf, last_tag, ot_tag;
    P_TAG *ot;

    prim->rgb = 0xE100000D;

    prim->xy = 0;
    catPrimLen(prim, prim + 1, 2);
    prim++;
    if (last_cell >= 0) {
        s32 x = 0x31;

        do {
            s32 fill_from = i * 16;
            u32 uv;

            catPrimLen(prim, prim + 1, 4);
            prim->xy = x | 0x240000;
            prim->rgb = 0x64808080;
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
            i++;
            x += 5;
        } while (i <= last_cell);
    }
    prim = PS1_P(Packet, func_80062028(PS1_A(prim), 0x2400A4, D_800C1B2C[0], 0x306));
    prim = PS1_P(Packet, func_80062028(PS1_A(prim), 0x240106, D_800C1B1C[0] / 108000, 2));
    prim = PS1_P(Packet, func_80062028(PS1_A(prim), 0x24011A, (D_800C1B1C[0] / 1800) % 60, 2));
    last_tag = prim[-1].tag;
    buf = D_80098934[0];
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) = PS1_A(prim);
    ot = &PS1_P(DispBuf, buf)->ot;
    setaddr(&last_tag, getaddr(ot));
    prim[-1].tag = last_tag;
    ot_tag = *(u32 *)ot;
    catPrim(&ot_tag, start);
    *(u32 *)ot = ot_tag;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8005ECE0", func_80061E0C);
#endif

/* Draws the decimal digits of value as number sprites (5-word primitives, texture word 0x3E75B000 | digit * 8 + 0x60), (flags & 0xFF) places wide, the digit i from the left at xy + 7 * i; the
 * digits are made from the right. Bit 0x100 of flags leaves out the leading zeros (the units digit stays), bit 0x200 the last one too when the value is zero. Returns the PS1 address after the
 * last primitive. Proposed name: Number_draw.
 * FUNCTIONAL: 63 lines off, gcc keeps the constants of the loop in registers where the original loads them each time and spends a stack frame on it (src/pc/functest/func_80062028.c). Proposed name Start_strip_digits_draw (m7-callmap1 call map, docs/naming-log.md). */
#ifdef NON_MATCHING
u32 func_80062028(u32 prim, u32 xy, s32 value, s32 flags) {
    u32 *p = PS1_P(u32, prim);
    s32 n = (flags & 0xFF) - 1;
    s32 i;

    for (i = n; i >= 0; i--) {
        s32 digit = value % 10;

        if (!((i != n || (flags & 0x200)) && value == 0 && (flags & 0x100))) {
            catPrim(p, p + 5);
            setlen(p, 4);
            p[1] = 0x64808080;
            p[2] = xy + i * 7;
            p[4] = 0x80008;
            p[3] = (digit * 8 + 0x60) | 0x3E75B000;
            p += 5;
        }
        value /= 10;
    }
    return PS1_A(p);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8005ECE0", func_80062028);
#endif

extern s16 D_800B56AA[];

/* START screen: draws a small framed pair of numbers (the halfword D_800B56AA[n * 4] and func_80037604(Player_work, n)) as one
 * primitive chain: tags and a sprite built from the scratchpad pointer (+0x70), two Number_draw-style calls, then linked into the display
 * buffer's table. Draws nothing when the second value is 0x7FFF or more.
 * Matches with the cursor form of its sibling func_80062368 (head copy, digits = the sprite's next packet; m7-retry10d). */
void func_80062118(s32 n) {
    u32 *prim_slot = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
    u32 *p = PS1_P(u32, *prim_slot);
    u32 *head = p;
    s32 first = D_800B56AA[n * 4];
    s32 second = func_80037604(D_800B51B0, n);
    u32 *digits;
    u32 *disp_slot;
    /* unused frame slot shared with the sibling functions func_8005CCF4 and func_8001BB4C (their asm): the same 56 B frame, unused local area sp+16..23 */
    u8 pad[8];

    if (second < 0x7FFF) {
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
        p = PS1_P(u32, func_8006227C(func_8006227C(PS1_A(digits), 0x8C00B4, first, 4), 0x8C00D8, second, 4));
        disp_slot = D_80098934;
        addPrims(&PS1_P(DispBuf, disp_slot[0])->ot, head, p - 5);
        *prim_slot = PS1_A(p);
    }
}

/* Number_draw_narrow (proposed). Appends narrow decimal digit sprites to the supplied packet cursor.
 * The low flag byte limits width; upper flags select zero handling.
 * Returns the advanced cursor, retaining its PS1 address segment. */
#ifdef NON_MATCHING
/* FUNCTIONAL: emits the narrow decimal digit sprites, rightmost first.
 * Equivalence test: src/pc/functest/func_8006227C.c. */
u32 func_8006227C(u32 prim, u32 xy, s32 value, s32 flags) {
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
INCLUDE_ASM("asm/us/main/nonmatchings/game_8005ECE0", func_8006227C);
#endif

/* the display buffer D_80098934 points to, as func_80062368 links into it: its ordering table slot at +0x8C */
typedef struct {
    u8 pad0[0x8C];
    P_TAG ot;
} DispBuf8C;

/* Draws a 7 x 5 grid of 64 x 64 textured sprites (clut 0x3E77, uv (0xC0, 0x88), grey 0x80) behind a draw-mode packet, one primitive chain
 * from the scratchpad primitive pointer (+0x70): the sprites sit at -0x40 + 0x40 * column and -0x40 + 0x40 * row plus the low 6 bits of the
 * scratchpad halfword at +2 (read again for each sprite), and the chain is linked into the display buffer's table slot at +0x8C. Proposed name Menu_backdrop_draw (m7-callmap1 call map, docs/naming-log.md). */
void func_80062368(void) {
    u32 *p = PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
    u32 *head;
    u32 *q;
    s32 row, col;
    s32 r;
    u32 *disp;
    DispBuf8C *buf;

    p[0] = 0x02000000;
    p[1] = 0xE100000D;
    p[2] = 0;
    p[0] = ((u32)2 << PSX_TAG_LEN_SHIFT) | PSX_LINK(p + 5);
    head = p;
    p += 5;
    for (row = 0; row < 5; row++) {
        for (col = 0; col < 7; col++) {
            q = p + 5;
            p[0] = ((u32)4 << PSX_TAG_LEN_SHIFT) | PSX_LINK(q);
            p[1] = 0x64808080;
            r = *(u16 *)MEMMAP_PTR(SCRATCHPAD(2)) & 0x3F;
            p[3] = 0x3E7788C0;
            p[4] = 0x400040;
            p[2] = (((col - 1) * 0x40 + r) & 0xFFFF) | (((row - 1) * 0x40 + r) << 16);
            p = q;
        }
    }
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) = PS1_A(p);
    disp = D_80098934;
    buf = PS1_P(DispBuf8C, disp[0]);
    addPrims(&buf->ot, head, p - 5);
}

/* The player's sound requests on the return to play (main state 3, step 1), made by each screen that hands back to it: func_80015FE8 (state 4, from START),
 * func_80016528 (state 7, the map view) and func_8001663C (state 8, the SELECT menu). Sound 0x8C when +9 is 3 and
 * +0xA is 4; and, when the bits 0xC0 of +0x174 are exactly 0x40 and +0x178 is 2, one sound at the player's position +0x3C8 by the player mode
 * +0x170: 4 -> 0x123, 7 -> 0x12B, 0xC -> 0x134, 0xD -> 0x136. */
void Player_resume_sounds(u8 *player) {
    PL_WORK *pl = (PL_WORK *)player;
    s32 bits;

    /* cc1 folds the two adjacent byte tests into the asm's one word read at +8 (lw, mask 0xFFFF00 == 0x40300) */
    if (pl->f09 == 3 && pl->f0A == 4) {
        func_8001A008(0x8C, 0, 0);
    }
    bits = pl->f174 & 0xC0;
    if (bits != 0 && bits == 0x40) {
        if (pl->f170 == 4 && pl->f178 == 2) {
            func_8001A050(0x123, &pl->f3C8);
        }
        if (pl->f170 == 7 && pl->f178 == 2) {
            func_8001A050(0x12B, &pl->f3C8);
        }
        if (pl->f170 == 0xC && pl->f178 == 2) {
            func_8001A050(0x134, &pl->f3C8);
        }
        if (pl->f170 == 0xD && pl->f178 == 2) {
            func_8001A050(0x136, &pl->f3C8);
        }
    }
}
