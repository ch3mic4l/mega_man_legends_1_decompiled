#ifndef MOJISLOT_H
#define MOJISLOT_H

#include "common.h"
#include "ps1ptr.h"

/* Five 0xC4-byte slot records at Moji_work, the message windows: flags word at +0, delay counter at +4,
 * index at +6, window origin x/y at +8/+0xA, glyph cursor at +0x10/+0x12 and the draw position at +0x14 (an address in the
 * text), line height at +0x38, layer at +0x3D, colour at +0x3E, speed at +0x3F, the text start at +0x48 and the parse
 * position at +0x6C (both addresses), window size in 12-pixel cells at +0x7E/+0x7F, a halfword at +0xC2. */
typedef struct {
    u32 flags;
    s16 cnt;
    s16 idx;
    u16 x, y;
    u16 wC, wE;   /* 0x0C, 0x0E, cleared at start */
    u16 cx, cy;
    s32 draw;
    s32 stack[8]; /* 0x18, saved draw positions (Moji_draw_C1_call pushes, indexed by hBE) */
    u16 lineh;
    u8 b3A, b3B;
    u8 colorSet;
    s8 layer;
    u8 color;
    u8 speed;
    s32 w40;
    s32 w44;
    s32 w48;
    s32 stack2[8]; /* 0x4C, saved parse positions (Moji_cmd_D0_call pushes, indexed by hC0) */
    s32 w6C;
    u8 color70;
    s8 b71;
    u8 b72;
    u8 b73;
    s32 w74;
    u8 shade;
    u8 b79, b7A, b7B; /* the cursor memory of Moji_cmd_97_choice_select (one per direction flag) */
    u8 endIdx;
    u8 b7D;
    u8 wcells, hcells;
    u32 saved80; /* 0x80: flag bit 27 as it was when an open/close animation began (Moji_sub_00_frame_unfold, Moji_sub_01_frame_anim) */
    u8 b84;
    u8 step85; /* 0x85: the open/close step of Moji_sub_00_frame_unfold */
    s16 h86; /* 0x86: the character index of the name entry Moji_cmd_CE_name_entry (0..0x24) */
    s16 quad[8]; /* 0x88: the four corners (x, y) of the frame Moji_sub_03_frame_place sets up. Signed: Moji_sub_00_frame_unfold's asm compares +0x8A and +0x92 with lh (slt);
                  * the other loads are lhu but only feed halfword stores (Moji_draw_window_background, Moji_sub_00_frame_unfold's updates), where the signedness does not show */
    u32 prim[7]; /* 0x98: the primitives of Moji_build_window_prims (two flat, then four gradient), the last word is unused here */
    u16 hB4, hB6;
    union {
        struct {
            u16 hB8; /* 0xB8: the held pad buttons */
            u16 hBA; /* 0xBA: the pad buttons pressed this frame (edge) */
        } h;
        u32 w; /* 0xB8..0xBB as one word (hB8 low, hBA high), read so by the list cursors' button tests */
    } pad;
    u16 hBC;
    u16 hBE;
    u16 hC0;
    u16 sC2;
} MojiSlot;
PS1_LAYOUT(MojiSlot, 0xC4);

/* The script cursor (m7-mojicmd1). The slot word w6C is the PS1 address of the command being parsed: its opcode byte, then its argument
 * bytes (MojiScriptCmd). The entry commands, 0xCE (name, Moji_cmd_CE_name_entry) and 0xE9 (number, Moji_cmd_E9_number_entry), take
 * their cell count from arg[0] into b72 and edit the text just before the command: b72 three-byte cells (MojiTextCell), cell k at
 * w6C - (b72 - k) * 3, its glyph at +2 and its colour at +1 (0x50 idle, 0x80 committed, the blink colour under the cursor b71).
 * Readers in src/main/collide_moji_hud.c: Moji_run_windows (op: a byte below 0x84 is a glyph, the rest index Moji_command_handlers; w6C += 1 per
 * glyph), Moji_cmd_B8_answer_list_build (arg[1], the entry of an empty list; the answer bytes before +7 of a list of 1..4; w6C += 7),
 * Moji_cmd_CE_name_entry and Moji_cmd_E9_number_entry (arg[0] and the cells; w6C += 2 once the entry is closed).
 * Moji_build_window_prims does not read the script. */
typedef struct {
    u8 op;     /* the opcode: below 0x84 a glyph, else the handler index */
    u8 arg[7]; /* the argument bytes (as many as the opcode takes) */
} MojiScriptCmd;
PS1_LAYOUT(MojiScriptCmd, 8);

typedef struct {
    u8 b0;     /* not read by the entry commands */
    u8 colour; /* the cell's colour byte */
    u8 glyph;  /* the cell's character */
} MojiTextCell;
PS1_LAYOUT(MojiTextCell, 3);

/* The command at the parse position, and cell k of an entry command's cells (b72 is read signed, as the asm's lb does). */
#define MOJI_SCRIPT_CMD(slot) PS1_P(MojiScriptCmd, (slot)->w6C)
#define MOJI_ENTRY_CELL(slot, k) PS1_P(MojiTextCell, (slot)->w6C - ((s8)(slot)->b72 - (k)) * 3)

/* The two handler types of the message windows' command tables (src/main/collide_moji_hud.c: Moji_command_handlers, Moji_frame_draw_handlers, Moji_sub_93_draw_handlers), shared with the native tests, which assert their handlers against
 * them (FT_SAME_TYPE): a command handler returns nonzero to end the stretch of text; a draw handler returns nothing. */
typedef s32 MojiCmdFn(MojiSlot *);
typedef void MojiDrawFn(MojiSlot *);

/* The message-window frame draw handler (a MojiDrawFn) of src/main/collide_moji_hud.c; shared with its native test (src/pc/functest) so that the declaration is
 * the one type. */
void Moji_sub_03_frame_place(MojiSlot *slot);

/* The message-window background (a MojiDrawFn: the frame and the fill of a window), shared with its native test. */
void Moji_draw_window_background(MojiSlot *r);
s32 Moji_cmd_97_choice_select(MojiSlot *slot);

/* The message command that patches the 8 bytes after itself with one of three templates (a MojiCmdFn of src/main/collide_moji_hud.c, MATCHING; test src/pc/functest/Moji_cmd_D1_patch_weapon_text.c, which asserts it against MojiCmdFn). */
s32 Moji_cmd_D1_patch_weapon_text(MojiSlot *slot);
/* A message command of the START-CROSS path (a MojiCmdFn of src/main/collide_moji_hud.c, MATCHING; test src/pc/functest/Moji_cmd_DD_list_choice.c). */
s32 Moji_cmd_DD_list_choice(MojiSlot *slot);
/* The sibling without the byte store (START-DOWN path; MATCHING, test src/pc/functest/Moji_cmd_D7_choice.c). */
s32 Moji_cmd_D7_choice(MojiSlot *slot);
/* The draw handler of opcode 0xDD, the list-scrolling answer cursor (START-CROSS path; MATCHING, test src/pc/functest/Moji_draw_DD_list_cursor.c). */
void Moji_draw_DD_list_cursor(MojiSlot *slot);

/* The frame command's step of src/main/collide_moji_hud.c (MATCHING, test src/pc/functest/Moji_frame_step.c). */
void Moji_frame_step(MojiSlot *slot);

/* The window frame's flash, the draw handler Moji_frame_draw_handlers[10] of src/main/collide_moji_hud.c (FUNCTIONAL, test src/pc/functest/Moji_sub_0A_frame_flash.c). */
void Moji_sub_0A_frame_flash(MojiSlot *slot);

/* The text-request draw command (opcode 0xD6) of src/main/collide_moji_hud.c (MATCHING, test src/pc/functest/Moji_draw_D6_text_request.c). */
void Moji_draw_D6_text_request(MojiSlot *slot);

/* The index-list twin of that command (opcode 0xE5; MATCHING, test src/pc/functest/Moji_draw_E5_short_list_text_request.c). */
void Moji_draw_E5_short_list_text_request(MojiSlot *slot);

/* The two-way answer command with a list swap, a MojiCmdFn (opcode 0xE4, the table slot 0x8008ACAC; FUNCTIONAL, test src/pc/functest/Moji_cmd_E4_answer_swap.c). */
s32 Moji_cmd_E4_answer_swap(MojiSlot *slot);
/* Opcode 0xEC marks the chosen answer in Moji_scenario_list or swaps it with the marked entry, a MojiCmdFn (the sibling of Moji_cmd_E4_answer_swap; FAKEMATCH, test src/pc/functest/Moji_cmd_EC_swap_answers.c). */
s32 Moji_cmd_EC_swap_answers(MojiSlot *slot);
/* The command that builds the answer list of the list Moji_list_index from scene flags, a MojiCmdFn (FUNCTIONAL, test src/pc/functest/Moji_cmd_B8_answer_list_build.c). */
s32 Moji_cmd_B8_answer_list_build(MojiSlot *slot);
/* The name entry command, a MojiCmdFn (the table entry 0xCE; FUNCTIONAL, test src/pc/functest/Moji_cmd_CE_name_entry.c). */
s32 Moji_cmd_CE_name_entry(MojiSlot *slot);
/* The number entry command, a MojiCmdFn (FUNCTIONAL, test src/pc/functest/Moji_cmd_E9_number_entry.c). */
s32 Moji_cmd_E9_number_entry(MojiSlot *slot);

/* The text request of the stage overlays (src/main/collide_moji_hud.c): starts the entry (only its low byte is used, so the callers pass it unnarrowed, as the original does)
 * for the slot with the message data at STAGE_MSG_DATA. Shared by the definition, its callers and the functest wrapper (src/pc/functest/wraps.c). */
s32 Moji_start_stage_message(s32 slot, s32 entry);

/* The text starter: starts the text at the address `text` (or, when `entry` is not -1 / 0xFF, that entry of the message data) in message slot `slot`; returns nonzero when it started one.
 * Shared by the definition (src/main/collide_moji_hud.c, FUNCTIONAL, test src/pc/functest/Moji_start_slot_message.c), its callers (main's card screens, the stage and SUPPORT overlays) and the functest wrapper
 * (src/pc/functest/wraps.c). */
s32 Moji_start_slot_message(s32 slot, u32 text, s32 entry);

/* Starts a message of the stage text starter Moji_start_slot_message in a message slot (src/main/collide_moji_hud.c, MATCHING): the table row `kind`, the mode (0, 1 or 2; unsigned, the
 * definition's type), a value and the slot. Shared by the definition, the stage overlays' door/object handlers and the functest wrapper (src/pc/functest/wraps.c). */
void Moji_start_row_message(s32 kind, u32 mode, u32 arg, s32 slot);

/* The builder of a message window's background primitives (six, from the primitive buffer), shared with its native test. */
void Moji_build_window_prims(MojiSlot *slot, s32 colour);

#endif
