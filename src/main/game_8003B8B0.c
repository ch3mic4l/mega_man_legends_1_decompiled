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

/* Arms the stage-window record `counter` (a word counter) for the scene flags `level_flag`..`level_flag + 6`: the counter's size against the limit gives a level (0 empty, 1 up to half the limit, 2 below the limit,
 * 3 the limit or more), and the walk over the records of D_8015C008 from 1 (it stops at the first record without an object address) hands Stage_choice_set the level for each record whose object's word
 * has the tag. The first such record asks func_8003B360 and the answer moves the level: 1 caps it at 2, 2 caps it at 3 (when it was 3 takes the limit off the counter and sets the scene flag
 * level_flag + 6), 3 ends everything, any other lowers a non-zero level to 1. After the walk sets the scene flag `level_flag` for the levels below 3, else clears it.
 * Proposed name: Stage_apply_record_level. */
void func_8003B8B0(u32 *counter, u32 limit, u32 tag, s32 stage, s32 level_flag) {
    s32 record_offset, answer, answer_pending;
    u32 record_index, level, count, object_addr;

    count = counter[0];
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
    record_index = 1;
    answer_pending = 1;
    record_offset = 0xC;
    for (; record_index < 0x800; record_index++, record_offset += 0xC) {
        object_addr = *(u32 *)((u8 *)MEMMAP_PTR(STAGE_IDX) + 8 + record_offset); /* PS1-layout: the node word of the selected record, record_offset = 12 * record_index */
        if (object_addr == 0) {
            return;
        }
        if ((*PS1_P(u32, object_addr) & 0xFFFF0000) == tag) {
            if (answer_pending) {
                answer_pending = 0;
                /* The answer dispatch is written as gotos: the asm tests 1, then < 2, then 2, then 3, and lays the arms out as default, 1, 2; this is the form that reproduces both orders. */
                answer = func_8003B360(record_index);
                if (answer == 1) {
                    goto one;
                }
                if (answer < 2) {
                    goto dflt;
                }
                if (answer == 2) {
                    goto two;
                }
                if (answer == 3) {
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
                    counter[0] = counter[0] - limit;
                    func_8001DA8C(level_flag + 6);
                }
            done:;
            }
            Stage_choice_set(stage, record_index, level);
        }
    }
    if (level < 3) {
        func_8001DA8C(level_flag);
    } else {
        func_8001DCD0(level_flag);
    }
}

/* The stage 6 twin of func_8003B8B0 for the record `counter` and the scene flags 0x243 (counter taken off) / 0x23D (set below level 3, else cleared): the same level from the counter against `limit`, the
 * same walk with the first tagged record asking func_8003B360, but the walk ends at the first record without an object address and then goes on, and a tagged record's object also names a slot (bits
 * 15..8 of its word) in a seven-entry list of records; the first record whose object's first word is 0x40400 asks. After the walk Stage_choice_set gets each listed record with the level's seven states of
 * D_80097D74. Proposed name: Stage_apply_city_hall_level. */
void func_8003BA58(u32 *counter, u32 limit, u32 tag, s32 stage) {
    u32 record_ids[7];
    u32 *node_word;
    u32 index, level, count, object_word;
    s32 answer_pending, answer;

    count = counter[0];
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
    index = 1;
    answer_pending = 1;
    node_word = &((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[1].node;
    for (; index < 0x800; index++, node_word += 3) {
        if (*node_word == 0) {
            break;
        }
        object_word = *PS1_P(u32, *node_word);
        if ((object_word & 0xFFFF0000) == tag) {
            record_ids[(object_word >> 8) & 0xFF] = index;
            if (*PS1_P(u32, *node_word) == 0x40400 && answer_pending) {
                answer_pending = 0;
                /* The same goto dispatch as func_8003B8B0 (the asm's order of tests and arms). */
                answer = func_8003B360(index);
                if (answer == 1) {
                    goto one;
                }
                if (answer < 2) {
                    goto dflt;
                }
                if (answer == 2) {
                    goto two;
                }
                if (answer == 3) {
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
                    counter[0] = counter[0] - limit;
                    func_8001DA8C(0x243);
                }
            done:;
            }
        }
    }
    for (index = 0; index < 7; index++) {
        Stage_choice_set(6, record_ids[index], D_80097D74[level][index]);
    }
    if (level < 3) {
        func_8001DA8C(0x23D);
    } else {
        func_8001DCD0(0x23D);
    }
}

extern s8 Game_stage[];
extern s32 Stage_downtown_reset_tag[], Stage_downtown_count_tag[], Stage_city_hall_reset_tag_0[], Stage_city_hall_reset_tag_1[], Stage_city_hall_reset_tag_2[], Stage_city_hall_count_tag[]; /* one word per tag; incomplete arrays retain the original address loads */
void func_8003BD0C(u8 *out, s32 tag);
void func_8003BDC0(u8 *count, s32 tagA, u32 tagB);

/* Stage 5 and 6 set-up: in stage 5 passes Stage_downtown_reset_tag to func_8003BD0C at Game_stage - 0x1C and Stage_downtown_count_tag to func_8003BDC0 at Game_stage + 0x16 (mask 0x8FFF0000);
 * in stage 6 three words to func_8003BD0C at Game_stage - 0x28, - 0x24, - 0x20 and one to func_8003BDC0 at Game_stage + 0x17. Proposed name: Stage_prepare_downtown_city_hall. */
void func_8003BC44(void) {
    if ((u32)((u8)Game_stage[0] - 5) < 2) {
        if (Game_stage[0] == STAGE_DOWNTOWN) {
            func_8003BD0C((u8 *)Game_stage - 0x1C, Stage_downtown_reset_tag[0]);
            func_8003BDC0((u8 *)Game_stage + 0x16, Stage_downtown_count_tag[0], 0x8FFF0000);
        }
        if (Game_stage[0] == STAGE_CITY_HALL) {
            func_8003BD0C((u8 *)Game_stage - 0x28, Stage_city_hall_reset_tag_0[0]);
            func_8003BD0C((u8 *)Game_stage - 0x24, Stage_city_hall_reset_tag_1[0]);
            func_8003BD0C((u8 *)Game_stage - 0x20, Stage_city_hall_reset_tag_2[0]);
            func_8003BDC0((u8 *)Game_stage + 0x17, Stage_city_hall_count_tag[0], 0x8FFF0000);
        }
    }
}

/* Walks the records from 1 (the walk of func_8003B140; it stops at the first record whose address word is 0): the first record whose object's flag word
 * (the word at the stored address) has the high half `tag` and whose halfword (+6) is 0 and for which func_8003B420 answers positive stores 0 at `out` and ends.
 * Proposed name: Stage_reset_tagged_counter. */
void func_8003BD0C(u8 *out, s32 tag) {
    u32 record_index;
    s16 *status_word; /* PS1-layout: the cursor sits on the record's halfword d (+6); its node word (+8) follows it */
    u32 mask;

    record_index = 1;
    mask = 0xFFFF0000;
    for (status_word = (s16 *)&((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[1].d; record_index < 0x800; record_index++, status_word += 6) {
        u32 node = ((IdxRecord *)(status_word - 3))->node;

        if (node == 0) {
            break;
        }
        if ((*PS1_P(u32, node) & mask) == tag && *status_word == 0) {
            if (func_8003B420(record_index) > 0) {
                *(s32 *)out = 0;
                break;
            }
        }
    }
}

/* Counts, at `count` (a byte, cleared first), the records from 1 on (up to the first whose address word is 0) whose object's flag word (the word at the stored
 * address) has the high half `first_tag` or `second_tag` and whose halfword (+6) is 0.
 * Proposed name: Stage_count_tagged_records. */
void func_8003BDC0(u8 *count, s32 first_tag, u32 second_tag) {
    u32 record_index;
    s16 *status_word; /* PS1-layout: as in func_8003BD0C */
    u32 mask;

    *count = 0;
    record_index = 1;
    mask = 0xFFFF0000;
    for (status_word = (s16 *)&((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[1].d; record_index < 0x800; record_index++, status_word += 6) {
        u32 node = ((IdxRecord *)(status_word - 3))->node;
        u32 object_tag;

        if (node == 0) {
            break;
        }
        object_tag = *PS1_P(u32, node) & mask;
        if ((object_tag == first_tag || object_tag == second_tag) && *status_word == 0) {
            (*count)++;
        }
    }
}

/* Empty function. */
void func_8003BE38(void) {
}
