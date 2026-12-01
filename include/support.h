#ifndef SUPPORT_H
#define SUPPORT_H

#include "common.h"
#include "ps1ptr.h"

/* The two entries of the SUPPORT overlay (src/ovl/support/text.c) that main's state 5 (Support_screen_state, src/main/game_800155A4.c) calls: one declaration of each type, included by
 * the overlay's definitions, by main's callers and by the PC hooks (src/pc/runtime/hooks.c, which call the overlay through the addresses SUPPORT_INIT_FN / SUPPORT_FRAME_FN in memmap.h).
 * The per-frame step returns the destination the screen chose (positive: a destination, negative: back, 0: stay); the type is s32 so that main's call needs no sign extension
 * (the overlay's value is the sign-extended halfword Support_screen_result). */
typedef void Support_init_fn(void);
typedef s32 Support_frame_fn(void);

Support_init_fn Support_init;
Support_frame_fn Support_step_screen;

/* The call type of the command tables Support_model_a_handlers / Support_model_b_handlers (src/ovl/support/text.c, called through PS1_FN; tools/tablecheck.py): every handler takes the record's address and returns nothing. The
 * registered handlers of the tests (src/pc/functest/support_Support_draw_frame.c) are checked against this type. */
typedef void SupCmdFn(void *cmd);

/* The screen's draw and the four routines it runs every frame, in this order: all take nothing and return nothing (the second and third dispatch through SupCmdFn) */
typedef void Support_draw_fn(void);
Support_draw_fn Support_draw_frame;
Support_draw_fn Support_call_handler_a;
Support_draw_fn Support_call_handler_b;
Support_draw_fn Support_draw_view;
Support_draw_fn Support_draw_models;

/* Step functions of the screen (handlers of the table Support_screen_handlers and the interpolation they call): nothing in, nothing out */
typedef void Support_step_fn(void);
Support_step_fn Support_roll_talk_step;
Support_step_fn Support_leave;
Support_step_fn Support_data_talk_step;
Support_step_fn Support_interpolate_view;
Support_step_fn Support_data_save_step; /* the card screens' step (called by the "Talk to Data" step Support_data_talk_step) */
/* The four step routines of the "Talk to Roll" step Support_roll_talk_step (steps 4, 5, 6 and 7: her menu's choices), also nothing in, nothing out; Support_roll_change_weapon, Support_roll_enhance_weapon, Support_roll_item_ok and Support_roll_car_leave are the C steps under them */
Support_step_fn Support_roll_menu_talk;
Support_step_fn Support_roll_weapons_menu;
Support_step_fn Support_roll_change_weapon; /* steps 2 and 3 of Support_roll_weapons_menu ("Special Weapons") */
Support_step_fn Support_roll_enhance_weapon;
Support_step_fn Support_draw_weapon_list; /* the weapon list's draw and update, called by Support_weapon_list_frame and Support_weapon_list_frame_2 (FUNCTIONAL) */
/* The three C helpers under Support_roll_change_weapon ("Change Weapon"): the weapon list's set-up (step 2), the per-frame draw wrapper (one call of Support_draw_weapon_list) and the cursor step 4 runs while the CD is idle and the answer is 0 or any value but 1 and 2 */
Support_step_fn Support_build_weapon_list;
Support_step_fn Support_weapon_list_frame;
Support_step_fn Support_roll_change_weapon_cursor;
/* The three more under Support_roll_enhance_weapon ("Enhance Weapon"): the cursor step 4 runs every frame, the choice step (step 5: which part to enhance, and the price) and the draw wrapper Support_weapon_list_frame_2 (one call of Support_draw_weapon_list) its later steps run */
Support_step_fn Support_roll_enhance_weapon_cursor;
Support_step_fn Support_roll_enhance_choice;
Support_step_fn Support_weapon_list_frame_2;
/* The draw of one line of the weapon list (C on the PC build only): `len` is the gauge's length (0xFF: the full gauge with a box; the original compares the whole register), `y_off` the line's y step, `lit` 1 for the highlighted line (Support_draw_weapon_list calls it five times with 0 for an owned weapon, and once with 1 on the Enhance choice steps when the value is not 0). */
void Support_draw_weapon_gauge(s32 len, s32 y_off, s32 lit);
Support_step_fn Support_roll_item_menu;
Support_step_fn Support_roll_item_ok; /* step 2 of Support_roll_item_menu ("Item Development") */
Support_step_fn Support_roll_car_menu;
Support_step_fn Support_roll_car_leave; /* step 2 of Support_roll_car_menu ("Support Car"): after the stage word is set */

#ifndef STG_OFF
#if defined(VERSION_PC) && !defined(PS1_NO_GENERIC)   /* no pointer-to-integer cast: long is 32 bits on Windows (LLP64; docs/pc-windows.md); pc_check's C99 parse pass keeps the cast form */
#define STG_OFF(T, f) ((long)__builtin_offsetof(T, f))
#else
#define STG_OFF(T, f) ((long)&((T *)0)->f)
#endif
#endif

/* Main's globals the SUPPORT draw reads (sized to their real extent, main's game.c):
 * - D_800A4D40: the big ordering tables, two buffers of 0x1000 words (0x8000 bytes up to the next label Scene_spawned_actor_addresses; the label
 *   D_800A4F50 at +0x210 is only an inner reference, slot 0x84, from func_80013FB8). Main clears each with ClearOTagR(.., 0x1000).
 *   The buffer index is the scratchpad byte 0, which only Game_system_init (= 0) and the two frame loops' `^= 1` write (and the
 *   LOGO program's twins): always 0 or 1.
 * - D_80098934: one word, the address of the current display buffer (main's game.c declares it a scalar u32). */
extern u32 D_800A4D40[2 * 0x1000];
extern u32 D_80098934[1];

/* The display buffer D_80098934 points at (PS1-layout, partial; main's GameDB): the eight-entry ordering table starts at 0x70. */
typedef struct {
    u8 pad0[0x70];
    u32 ot[8];
} SupDB;
PS1_LAYOUT(SupDB, 0x90);
#ifndef VERSION_PC /* checked on the PS1 build, as in ovl/stgrec.h (the PC build cannot take this form of offsetof as a constant; the draw's test checks offsetof on the PC side) */
STATIC_ASSERT(STG_OFF(SupDB, ot) == 0x70, supdb_off_ot);
STATIC_ASSERT(STG_OFF(SupDB, ot[4]) == 0x80, supdb_off_ot4);
#endif

/* The part of the SUPPORT screen's command record (PS1-layout, partial: the first one is at SUPPORT_CMD_A, the second 0x800 after) that Support_model_a_init writes. */
typedef struct {
    u8 pad0[8];
    u8 step;                /* 0x08: the step, counted up by the last write of a handler */
    u8 pad9[0x14 - 9];
    s16 pos_x, pos_y, pos_z;    /* 0x14 */
    u8 pad1A[2];
    s32 fixed_pos_x, fixed_pos_y, fixed_pos_z;    /* 0x1C */
    u8 pad28[4];
    s16 secondary_pos_x, secondary_pos_y, secondary_pos_z;    /* 0x2C */
    u8 pad32[2];
    s32 secondary_fixed_pos_x, secondary_fixed_pos_y, secondary_fixed_pos_z;    /* 0x34 */
    u8 pad40[0x54 - 0x40];
    s16 rotation_x, rotation_y, rotation_z;    /* 0x54 */
    u8 pad5A[0x158 - 0x5A];
    u32 f158, f15C;       /* 0x158 */
} SupCmd;
PS1_LAYOUT(SupCmd, 0x160);
#ifndef VERSION_PC /* as above */
STATIC_ASSERT(STG_OFF(SupCmd, step) == 0x08, supcmd_off_f8);
STATIC_ASSERT(STG_OFF(SupCmd, pos_x) == 0x14, supcmd_off_f14);
STATIC_ASSERT(STG_OFF(SupCmd, fixed_pos_x) == 0x1C, supcmd_off_f1C);
STATIC_ASSERT(STG_OFF(SupCmd, secondary_pos_x) == 0x2C, supcmd_off_f2C);
STATIC_ASSERT(STG_OFF(SupCmd, secondary_fixed_pos_x) == 0x34, supcmd_off_f34);
STATIC_ASSERT(STG_OFF(SupCmd, rotation_x) == 0x54, supcmd_off_f54);
STATIC_ASSERT(STG_OFF(SupCmd, f158) == 0x158, supcmd_off_f158);
STATIC_ASSERT(STG_OFF(SupCmd, f15C) == 0x15C, supcmd_off_f15C);
#endif

#endif
