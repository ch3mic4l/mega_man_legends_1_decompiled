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
#include "scene.h" /* D_800C1B48[], D_800C1B4C[], D_800C1B74[]: the canonical (unsized, s32) declarations; the unsigned and byte views are taken below */
extern u32 D_80089F64[], D_80089F68[], D_80089F6C[], D_80089F70[], D_80089F74[], D_80089F78[]; /* outside the gp window: [] */
void func_8003B8B0(u32 *rec, u32 limit, u32 tag, s32 stage, s32 flag);
void func_8003BA58(u32 *rec, u32 limit, u32 tag, s32 stage);
s32 func_8003B360(s32 rec);
s32 func_8003B540(s32 stage, s32 rec, s32 state);
extern s8 Game_stage[], D_80089F04[];
extern u8 D_800C1B75; /* the second timer set-up request byte, read and cleared as a byte of its own (as st06 reads D_800C1B76 / D_800C1B77) */

#ifdef NON_MATCHING
/* FUNCTIONAL: this file is -G0 (D1 amendment 2026-10-18, eighth); 6 lines still differ from the original (docs/hard-m7-retry10a.md): the original reads and clears
 * the first request byte as a byte object of its own (`lbu v0,%lo(D_800C1B74)(v0)`, then a fresh `lui at` for `sb zero`), where the canonical `s32 D_800C1B74[]`
 * of scene.h makes the compiler keep the byte's address in v1 for both. A scalar `extern u8 D_800C1B74` matches in full but contradicts the scene.h declaration
 * (the 2026-10-28 ruling refuses a scalar extern for an array object). The functest stays as the check. */
/* The stage 5 and 6 timers' set-up (func_8003AD14 calls it when either of the bytes D_800C1B74 / D_800C1B75 is set): in stage 5 (and then, with its own copy of everything, in stage 6)
 * and when its byte is set, clears the byte, sets three of the stage window's flag records with func_8003B8B0 (and func_8003BA58 for the first in stage 6), then walks the records of
 * the stage IDX chunk (STAGE_IDX, IdxRecord.node) from 1 (it stops at the first record without an object address) and, for each whose object's word has the tag the stage names (D_80089F68 / D_80089F78), asks func_8003B360 for its
 * answer: 1 gives the state 2, 2 and 3 the state 3, any other the state 1 for as many records as the counter allows (D_800C1B48 / 150 in stage 5, D_800C1B4C / 180 in stage 6; each one
 * takes one off the byte D_800C1B76 / D_800C1B77 and 0x96 / 0xB4 off the word D_800C1B48 / D_800C1B4C) and 0 for the rest; func_8003B540 gets the stage, the record and the state. */
void func_8003B5B4(void) {
    u32 i;
    s32 record_offset, sel, remaining_units, ans;
    u32 tag;
    s8 *stage_byte;

    if ((u32)((u8)Game_stage[0] - 5) < 2) {
        if (Game_stage[0] == 5 && *(u8 *)D_800C1B74 != 0) {
            *(u8 *)D_800C1B74 = 0;
            func_8003B8B0((u32 *)(Game_stage - 0x1C), 0xC8, D_80089F64[0], 5, 0x240); /* PS1-layout: the records ahead of Game_stage */
            i = 1;
            stage_byte = Game_stage + 0x16;
            record_offset = 0xC;
            tag = D_80089F68[0];
            remaining_units = (u32)D_800C1B48[0] / 150;
            for (; i < 0x800; i++, record_offset += 0xC) {
                u32 obj = *(u32 *)((u8 *)MEMMAP_PTR(STAGE_IDX) + 8 + record_offset); /* PS1-layout: IdxRecord.node of record i, by its fixed address (the original's literal) */

                if (obj == 0) {
                    break;
                }
                if ((*PS1_P(u32, obj) & 0xFFFF0000) == tag) {
                    sel = 0;
                    ans = func_8003B360(i);
                    if (ans == 1) goto two1;
                    if (ans < 2) goto dflt1;
                    if (ans < 4) goto three1;
                dflt1:
                    if (remaining_units != 0) {
                        remaining_units--;
                        sel = 1;
                        stage_byte[0]--; /* PS1-layout: D_800C1B76, then the word D_800C1B48 */
                        *(s32 *)(stage_byte - 0x2E) -= 0x96;
                    }
                    goto done1;
                two1:
                    sel = 2;
                    goto done1;
                three1:
                    sel = 3;
                done1:;
                    func_8003B540(5, i, sel);
                }
            }
        }
        if (Game_stage[0] == 6 && D_800C1B75 != 0) {
            s8 *stage_byte;

            D_800C1B75 = 0;
            func_8003BA58((u32 *)(Game_stage - 0x28), 0x1F4, D_80089F6C[0], 6);
            func_8003B8B0((u32 *)(Game_stage - 0x24), 0xC8, D_80089F70[0], 6, 0x23E);
            func_8003B8B0((u32 *)(Game_stage - 0x20), 0xFA, D_80089F74[0], 6, 0x23F);
            i = 1;
            stage_byte = Game_stage + 0x17;
            record_offset = 0xC;
            tag = D_80089F78[0];
            remaining_units = (u32)D_800C1B4C[0] / 180;
            for (; i < 0x800; i++, record_offset += 0xC) {
                u32 obj = *(u32 *)((u8 *)MEMMAP_PTR(STAGE_IDX) + 8 + record_offset); /* PS1-layout: IdxRecord.node of record i, by its fixed address (the original's literal) */

                if (obj == 0) {
                    break;
                }
                if ((*PS1_P(u32, obj) & 0xFFFF0000) == tag) {
                    sel = 0;
                    ans = func_8003B360(i);
                    if (ans == 1) goto two2;
                    if (ans < 2) goto dflt2;
                    if (ans < 4) goto three2;
                dflt2:
                    if (remaining_units != 0) {
                        remaining_units--;
                        sel = 1;
                        stage_byte[0]--; /* PS1-layout: D_800C1B77, then the word D_800C1B4C */
                        *(s32 *)(stage_byte - 0x2B) -= 0xB4;
                    }
                    goto done2;
                two2:
                    sel = 2;
                    goto done2;
                three2:
                    sel = 3;
                done2:;
                    func_8003B540(6, i, sel);
                }
            }
        }
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8003B5B4", func_8003B5B4);
#endif
