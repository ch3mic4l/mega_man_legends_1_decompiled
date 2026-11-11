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
#include "scene.h" /* D_800C1B48[], D_800C1B4C[] (s32; divided as unsigned below) */
extern u8 D_800C1B74, D_800C1B75; /* Game_work +0x64 / +0x65, the request bytes: plain u8 scalars in this -G0 unit (each access its own lui, as the asm; scene.h) */
extern u32 D_80089F64[], D_80089F68[], D_80089F6C[], D_80089F70[], D_80089F74[], D_80089F78[]; /* outside the gp window: [] */
void func_8003B8B0(u32 *rec, u32 limit, u32 tag, s32 stage, s32 flag);
void func_8003BA58(u32 *rec, u32 limit, u32 tag, s32 stage);
s32 func_8003B360(s32 rec);
s32 func_8003B540(s32 stage, s32 rec, s32 state);
extern s8 Game_stage[], D_80089F04[];

/* Stage_choice_setup (proposed): in stage 5 or 6, when that stage's request byte (D_800C1B74 / D_800C1B75) is set, clears it, sets the stage's flag records
 * (func_8003B8B0, func_8003BA58), then gives each IDX record whose object has the stage's tag a state through func_8003B540: answer 1 of func_8003B360 gives 2,
 * 2 or 3 give 3, any other 1 while the units last (D_800C1B48 / 150 or D_800C1B4C / 180, each one taking one off D_800C1B76 / D_800C1B77) and 0 after.
 * func_8003AD14 calls it when either request byte is set. */
void func_8003B5B4(void) {
    u32 i;
    s32 record_offset, state, remaining_units, answer;
    u32 tag;
    s8 *units5_byte;

    if ((u32)((u8)Game_stage[0] - 5) < 2) {
        if (Game_stage[0] == 5 && D_800C1B74 != 0) {
            D_800C1B74 = 0;
            func_8003B8B0((u32 *)(Game_stage - 0x1C), 0xC8, D_80089F64[0], 5, 0x240); /* PS1-layout: the records ahead of Game_stage */
            i = 1;
            units5_byte = Game_stage + 0x16;
            record_offset = 0xC;
            tag = D_80089F68[0];
            remaining_units = (u32)D_800C1B48[0] / 150;
            for (; i < 0x800; i++, record_offset += 0xC) {
                u32 obj = *(u32 *)((u8 *)MEMMAP_PTR(STAGE_IDX) + 8 + record_offset); /* PS1-layout: IdxRecord.node of record i, by its fixed address (the original's literal) */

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
                        units5_byte[0]--; /* PS1-layout: D_800C1B76, then the word D_800C1B48 */
                        *(s32 *)(units5_byte - 0x2E) -= 0x96;
                    }
                    goto done1;
                two1:
                    state = 2;
                    goto done1;
                three1:
                    state = 3;
                done1:;
                    func_8003B540(5, i, state);
                }
            }
        }
        if (Game_stage[0] == 6 && D_800C1B75 != 0) {
            s8 *units6_byte;

            D_800C1B75 = 0;
            func_8003BA58((u32 *)(Game_stage - 0x28), 0x1F4, D_80089F6C[0], 6);
            func_8003B8B0((u32 *)(Game_stage - 0x24), 0xC8, D_80089F70[0], 6, 0x23E);
            func_8003B8B0((u32 *)(Game_stage - 0x20), 0xFA, D_80089F74[0], 6, 0x23F);
            i = 1;
            units6_byte = Game_stage + 0x17;
            record_offset = 0xC;
            tag = D_80089F78[0];
            remaining_units = (u32)D_800C1B4C[0] / 180;
            for (; i < 0x800; i++, record_offset += 0xC) {
                u32 obj = *(u32 *)((u8 *)MEMMAP_PTR(STAGE_IDX) + 8 + record_offset); /* PS1-layout: IdxRecord.node of record i, by its fixed address (the original's literal) */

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
                        units6_byte[0]--; /* PS1-layout: D_800C1B77, then the word D_800C1B4C */
                        *(s32 *)(units6_byte - 0x2B) -= 0xB4;
                    }
                    goto done2;
                two2:
                    state = 2;
                    goto done2;
                three2:
                    state = 3;
                done2:;
                    func_8003B540(6, i, state);
                }
            }
        }
    }
}
