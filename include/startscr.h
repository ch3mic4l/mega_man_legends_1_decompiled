#ifndef STARTSCR_H
#define STARTSCR_H

#include "common.h"
#include "psyq/libgpu.h"

/* Globals that src/main/game_800485E4.c and src/main/game_8005ECE0.c both read (the second is the part of the original unit the compiler took at -G0: docs/compiler.md, D1 amendment of
 * 2026-10-14). */
#ifndef STARTSCR_DISP_SCALAR /* game_800485E4.c declares it a scalar (D1 amendment of 2026-11-19) */
extern u32 D_80098934[]; /* address of the display buffer; extent unknown, incomplete array preserves absolute addressing */
#endif
extern u8 D_800B5600[];  /* the three scenario-flag list bytes D_800B5600..D_800B5602 */
extern u8 D_800B5320[];  /* the mode byte */
extern s32 D_80098A58;   /* the message-window flags (bit 30: a window has an answer); a scalar, [] elsewhere in main: with the [] form func_8005ECE0's unit (-G0) hoists the address into a register and a function of game_800485E4.c schedules differently */
extern u16 D_800C0C2A[]; /* inside Game_work (the pad halfword); [] keeps lui addressing (outside the gp window) */
extern s32 D_800C1B2C[]; /* inside Game_work (+0x1C) */
extern s8 D_800C1B10[];  /* Game_work: the state byte; viewed as bytes (u8 *) or a record where needed */

/* the display buffer struct D_80098934 points to: its ordering table head is at +0x78 */
typedef struct {
    u8 pad0[0x78];
    P_TAG ot;
} DispBuf;

/* The START screen's step routines of src/main/game_8005ECE0.c and the helpers they call (all take the state word, the word D_800A38F0 points to; all four are C).
 * Shared by their definitions, their callers and the functest wrappers (src/pc/functest/wraps.c). */
void func_80060248(u32 *state_word);
void Start_buster_bars_blend(u32 *state_word, s32 arg1);
void Start_choice_cycle(u32 *state_word);
void func_80061840(u32 *state_word, s32 slot);
void func_80061640(u32 *state_word, s32 entry);
void func_80061740(u32 *state_word, s32 entry);
/* The two cell draws of Start_buster_bars_blend (src/main/game_8005ECE0.c, FUNCTIONAL, tests func_80061A2C.c / func_80061C50.c): a packet chain from the scratchpad's packet pointer, linked into the display
 * buffer's ordering table. Shared by their definitions, the caller and the tests. */
void func_80061A2C(s32 x, s32 y, s32 width, s32 which);
void func_80061C50(s32 x, s32 y, s32 width, s32 flag);

#endif
