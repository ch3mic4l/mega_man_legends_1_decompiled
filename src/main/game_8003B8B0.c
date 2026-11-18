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
#include "scene.h"
#include "stage_id.h"

extern u32 D_80089F64[], D_80089F68[], D_80089F6C[], D_80089F70[], D_80089F74[], D_80089F78[]; /* outside the gp window: [] */
void func_8003B8B0(u32 *rec, u32 limit, u32 tag, s32 stage, s32 flag);
void func_8003BA58(u32 *rec, u32 limit, u32 tag, s32 stage);
s32 func_8003B360(s32 rec);
s32 Stage_choice_set(s32 stage, s32 rec, s32 state);
s32 func_8003B420(s32 arg0);
extern s8 Game_stage[], D_80089F04[];
extern u8 D_80097D74[][7]; /* seven states for each of the four levels, used by func_8003BA58; the rows are seven bytes wide (`[level][i]`) because that is the form the permuter found at score 0 for the last loop */
extern s32 D_800BD3B8[]; /* per group, 0x80 words of 2-bit choices for the 16 records of a block (0x200 bytes a group) */

/* Arms the stage-window record `rec` (a word counter) for the scene flags `flag`..`flag + 6`: the counter's size against the limit gives a level (0 empty, 1 up to half the limit, 2 below the limit,
 * 3 the limit or more), and the walk over the records of D_8015C008 from 1 (it stops at the first record without an object address) hands Stage_choice_set the level for each record whose object's word
 * has the tag. The first such record asks func_8003B360 and the answer moves the level: 1 caps it at 2, 2 caps it at 3 (when it was 3 takes the limit off the counter and sets the scene flag
 * flag + 6), 3 ends everything, any other lowers a non-zero level to 1. After the walk sets the scene flag `flag` for the levels below 3, else clears it. */
void func_8003B8B0(u32 *rec, u32 limit, u32 tag, s32 stage, s32 flag) {
    s32 record_offset, ans, first;
    u32 i, level, count, obj;

    count = rec[0];
    if (count == 0) {
        level = 0;
    } else if (count <= (limit >> 1)) {
        level = 1;
    } else {
        level = 3;
        if (count < limit) {
            level = 2;
        }
    }
    i = 1;
    first = 1;
    record_offset = 0xC;
    for (; i < 0x800; i++, record_offset += 0xC) {
        obj = *(u32 *)((u8 *)MEMMAP_PTR(STAGE_IDX) + 8 + record_offset); /* PS1-layout: the node word of record i, record_offset = 12 * i */
        if (obj == 0) {
            return;
        }
        if ((*PS1_P(u32, obj) & 0xFFFF0000) == tag) {
            if (first) {
                first = 0;
                /* The answer dispatch is written as gotos: the asm tests 1, then < 2, then 2, then 3, and lays the arms out as default, 1, 2; this is the form that reproduces both orders. */
                ans = func_8003B360(i);
                if (ans == 1) {
                    goto one;
                }
                if (ans < 2) {
                    goto dflt;
                }
                if (ans == 2) {
                    goto two;
                }
                if (ans == 3) {
                    return;
                }
            dflt:
                if (level != 0) {
                    level = 1;
                }
                goto done;
            one:
                if (level >= 2) {
                    level = 2;
                }
                goto done;
            two:
                if (level >= 3) {
                    level = 3;
                    rec[0] = rec[0] - limit;
                    func_8001DA8C(flag + 6);
                }
            done:;
            }
            Stage_choice_set(stage, i, level);
        }
    }
    if (level < 3) {
        func_8001DA8C(flag);
    } else {
        func_8001DCD0(flag);
    }
}

/* The stage 6 twin of func_8003B8B0 for the record `rec` and the scene flags 0x243 (counter taken off) / 0x23D (set below level 3, else cleared): the same level from the counter against `limit`, the
 * same walk with the first tagged record asking func_8003B360, but the walk ends at the first record without an object address and then goes on, and a tagged record's object also names a slot (bits
 * 15..8 of its word) in a seven-entry list of records; the first record whose object's first word is 0x40400 asks. After the walk Stage_choice_set gets each listed record with the level's seven states of
 * D_80097D74. */
void func_8003BA58(u32 *rec, u32 limit, u32 tag, s32 stage) {
    u32 tbl[7];
    u32 *node_word;
    u32 i, level, count, object_word;
    s32 first, ans;

    count = rec[0];
    if (count == 0) {
        level = 0;
    } else if (count <= (limit >> 1)) {
        level = 1;
    } else {
        level = 3;
        if (count < limit) {
            level = 2;
        }
    }
    i = 1;
    first = 1;
    node_word = &((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[1].node;
    for (; i < 0x800; i++, node_word += 3) {
        if (*node_word == 0) {
            break;
        }
        object_word = *PS1_P(u32, *node_word);
        if ((object_word & 0xFFFF0000) == tag) {
            tbl[(object_word >> 8) & 0xFF] = i;
            if (*PS1_P(u32, *node_word) == 0x40400 && first) {
                first = 0;
                /* The same goto dispatch as func_8003B8B0 (the asm's order of tests and arms). */
                ans = func_8003B360(i);
                if (ans == 1) {
                    goto one;
                }
                if (ans < 2) {
                    goto dflt;
                }
                if (ans == 2) {
                    goto two;
                }
                if (ans == 3) {
                    return;
                }
            dflt:
                if (level != 0) {
                    level = 1;
                }
                goto done;
            one:
                if (level >= 2) {
                    level = 2;
                }
                goto done;
            two:
                if (level >= 3) {
                    level = 3;
                    rec[0] = rec[0] - limit;
                    func_8001DA8C(0x243);
                }
            done:;
            }
        }
    }
    for (i = 0; i < 7; i++) {
        Stage_choice_set(6, tbl[i], D_80097D74[level][i]);
    }
    if (level < 3) {
        func_8001DA8C(0x23D);
    } else {
        func_8001DCD0(0x23D);
    }
}

extern s8 Game_stage[];
extern s32 D_80089F7C[], D_80089F80[], D_80089F84[], D_80089F88[], D_80089F8C[], D_80089F90[]; /* six words in the stage-5 and stage-6 set-up; extents unknown */
void func_8003BD0C(u8 *out, s32 tag);
void func_8003BDC0(u8 *count, s32 tagA, u32 tagB);

/* Stage 5 and 6 set-up: in stage 5 passes D_80089F7C to func_8003BD0C at Game_stage - 0x1C and D_80089F80 to func_8003BDC0 at Game_stage + 0x16 (mask 0x8FFF0000);
 * in stage 6 three words to func_8003BD0C at Game_stage - 0x28, - 0x24, - 0x20 and one to func_8003BDC0 at Game_stage + 0x17. Other stages: nothing. */
void func_8003BC44(void) {
    if ((u32)((u8)Game_stage[0] - 5) < 2) {
        if (Game_stage[0] == STAGE_DOWNTOWN) {
            func_8003BD0C((u8 *)Game_stage - 0x1C, D_80089F7C[0]);
            func_8003BDC0((u8 *)Game_stage + 0x16, D_80089F80[0], 0x8FFF0000);
        }
        if (Game_stage[0] == STAGE_CITY_HALL) {
            func_8003BD0C((u8 *)Game_stage - 0x28, D_80089F84[0]);
            func_8003BD0C((u8 *)Game_stage - 0x24, D_80089F88[0]);
            func_8003BD0C((u8 *)Game_stage - 0x20, D_80089F8C[0]);
            func_8003BDC0((u8 *)Game_stage + 0x17, D_80089F90[0], 0x8FFF0000);
        }
    }
}

/* Walks the records from 1 (the walk of func_8003B140; it stops at the first record whose address word is 0): the first record whose object's flag word
 * (the word at the stored address) has the high half `tag` and whose halfword (+6) is 0 and for which func_8003B420 answers positive stores 0 at `out` and ends. */
void func_8003BD0C(u8 *out, s32 tag) {
    u32 n;
    s16 *p; /* PS1-layout: the cursor sits on the record's halfword d (+6); its node word (+8) follows it */
    u32 mask;

    n = 1;
    mask = 0xFFFF0000;
    for (p = (s16 *)&((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[1].d; n < 0x800; n++, p += 6) {
        u32 node = ((IdxRecord *)(p - 3))->node;

        if (node == 0) {
            break;
        }
        if ((*PS1_P(u32, node) & mask) == tag && *p == 0) {
            if (func_8003B420(n) > 0) {
                *(s32 *)out = 0;
                break;
            }
        }
    }
}

/* Counts, at `count` (a byte, cleared first), the records from 1 on (up to the first whose address word is 0) whose object's flag word (the word at the stored
 * address) has the high half `tagA` or `tagB` and whose halfword (+6) is 0. */
void func_8003BDC0(u8 *count, s32 tagA, u32 tagB) {
    u32 n;
    s16 *p; /* PS1-layout: as in func_8003BD0C */
    u32 mask;

    *count = 0;
    n = 1;
    mask = 0xFFFF0000;
    for (p = (s16 *)&((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[1].d; n < 0x800; n++, p += 6) {
        u32 node = ((IdxRecord *)(p - 3))->node;
        u32 hi;

        if (node == 0) {
            break;
        }
        hi = *PS1_P(u32, node) & mask;
        if ((hi == tagA || hi == tagB) && *p == 0) {
            (*count)++;
        }
    }
}

/* Empty function. */
void func_8003BE38(void) {
}
