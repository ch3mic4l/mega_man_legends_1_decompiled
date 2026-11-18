#include "common.h"
#include "psyq/libc.h"
#include "ps1ptr.h"
#include "psyq/libgpu.h"
#include "psyq/libgte.h"
#include "memmap.h"
#include "gamehelpers.h"
#include "playerpos.h"
#include "stagedata.h"
#include "movecheck.h"
#include "actorhelpers.h"
#include "plwork.h"
#include "scene.h" /* GameWork (the typed view of Game_work) */
#include "stage_id.h"
extern u8 D_800C1B74, D_800C1B75; /* Game_work +0x64 / +0x65, the request bytes: plain u8 scalars in this -G0 unit (each access its own lui, as the asm; scene.h) */
extern u32 D_80089F64[], D_80089F68[], D_80089F6C[], D_80089F70[], D_80089F74[], D_80089F78[]; /* outside the gp window: [] */
void func_8003B8B0(u32 *rec, u32 limit, u32 tag, s32 stage, s32 flag);
void func_8003BA58(u32 *rec, u32 limit, u32 tag, s32 stage);
s32 func_8003B360(s32 rec);
s32 Stage_choice_set(s32 stage, s32 rec, s32 state);
extern s8 D_80089F04[];
extern GameWork D_800C1B10[]; /* Game_work as its typed view (scene.h), unsized like the other units' byte arrays; this unit reaches the stage byte, the counters and the unit counts from it */

/* Stage_choice_setup (proposed): in stage 5 or 6, when that stage's request byte (D_800C1B74 / D_800C1B75) is set, clears it, sets the stage's flag records
 * (func_8003B8B0, func_8003BA58), then gives each IDX record whose object has the stage's tag a state through Stage_choice_set: answer 1 of func_8003B360 gives 2,
 * 2 or 3 give 3, any other 1 while the units last (Game_work f38 / 150 or f3C / 180, each one taking one off f66 / f67 and 150 / 180 off the word) and 0
 * after. func_8003AD14 calls it when either request byte is set. */
void func_8003B5B4(void) {
    u32 i;
    s32 state, remaining_units, answer;
    u32 tag;

    if ((u32)((u8)D_800C1B10[0].stage - 5) < 2) {
        if (D_800C1B10[0].stage == STAGE_DOWNTOWN && D_800C1B74 != 0) {
            D_800C1B74 = 0;
            func_8003B8B0(&D_800C1B10[0].f34, 0xC8, D_80089F64[0], 5, 0x240);
            tag = D_80089F68[0];
            remaining_units = (u32)D_800C1B10[0].f38 / 150;
            for (i = 1; i < 0x800; i++) {
                u32 obj = ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i].node; /* IDX record i at its fixed address (the original's literal) */

                if (obj == 0) {
                    break;
                }
                if ((*PS1_P(u32, obj) & 0xFFFF0000) == tag) {
                    state = 0;
                    answer = func_8003B360(i);
                    if (answer == 1) goto two1;
                    if (answer < 2) goto dflt1;
                    if (answer < 4) goto three1;
                dflt1:
                    if (remaining_units != 0) {
                        remaining_units--;
                        state = 1;
                        D_800C1B10[0].f66--;
                        D_800C1B10[0].f38 -= 0x96;
                    }
                    goto done1;
                two1:
                    state = 2;
                    goto done1;
                three1:
                    state = 3;
                done1:;
                    Stage_choice_set(5, i, state);
                }
            }
        }
        if (D_800C1B10[0].stage == STAGE_CITY_HALL && D_800C1B75 != 0) {
            D_800C1B75 = 0;
            func_8003BA58(&D_800C1B10[0].f28, 0x1F4, D_80089F6C[0], 6);
            func_8003B8B0(&D_800C1B10[0].f2C, 0xC8, D_80089F70[0], 6, 0x23E);
            func_8003B8B0(&D_800C1B10[0].f30, 0xFA, D_80089F74[0], 6, 0x23F);
            tag = D_80089F78[0];
            remaining_units = (u32)D_800C1B10[0].f3C / 180;
            for (i = 1; i < 0x800; i++) {
                u32 obj = ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i].node; /* IDX record i at its fixed address (the original's literal) */

                if (obj == 0) {
                    break;
                }
                if ((*PS1_P(u32, obj) & 0xFFFF0000) == tag) {
                    state = 0;
                    answer = func_8003B360(i);
                    if (answer == 1) goto two2;
                    if (answer < 2) goto dflt2;
                    if (answer < 4) goto three2;
                dflt2:
                    if (remaining_units != 0) {
                        remaining_units--;
                        state = 1;
                        D_800C1B10[0].f67--;
                        D_800C1B10[0].f3C -= 0xB4;
                    }
                    goto done2;
                two2:
                    state = 2;
                    goto done2;
                three2:
                    state = 3;
                done2:;
                    Stage_choice_set(6, i, state);
                }
            }
        }
    }
}
