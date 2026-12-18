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

extern u32 Stage_downtown_level_tag[], Stage_downtown_choice_tag[], Stage_city_hall_level_tag_0[], Stage_city_hall_level_tag_1[], Stage_city_hall_level_tag_2[], Stage_city_hall_choice_tag[]; /* outside the gp window: [] */
void Stage_apply_record_level(u32 *counter, u32 limit, u32 tag, s32 stage, s32 level_flag);
void Stage_apply_city_hall_level(u32 *rec, u32 limit, u32 tag, s32 stage);
s32 Stage_choice_get(s32 rec);
s32 Stage_choice_set(s32 stage, s32 rec, s32 state);
s32 Stage_choice_get_packed(s32 record_index);
extern s8 Game_stage[], Stage_choice_group_by_stage[];
extern u8 Stage_city_hall_level_choices[][7]; /* Choice states indexed by level and IDX slot. */
extern s32 Stage_choice_words[]; /* per group, 0x80 words of 2-bit choices for the 16 records of a block (0x200 bytes a group) */

/* Derive a level from the counter and limit, then apply it to matching IDX records.
 * The first tagged record can cap the level, debit the counter, or end the scan.
 * Stop at an empty record; if the scan reaches its limit, update the level flag. */
void Stage_apply_record_level(u32 *counter, u32 limit, u32 tag, s32 stage, s32 level_flag) {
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
        object_addr = ((IdxRecord *)((u8 *)MEMMAP_PTR(STAGE_IDX) + record_offset))->node; /* PS1-layout: the selected record by its byte offset, record_offset = 12 * record_index */
        if (object_addr == 0) {
            return;
        }
        if ((*PS1_P(u32, object_addr) & 0xFFFF0000) == tag) {
            if (answer_pending) {
                answer_pending = 0;
                /* The answer dispatch is written as gotos: the asm tests 1, then < 2, then 2, then 3, and lays the arms out as default, 1, 2; this is the form that reproduces both orders. */
                answer = Stage_choice_get(record_index);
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
        Sce_flag_clear(level_flag);
    }
}

/* Derive the City Hall level from the counter and the tagged control record's choice.
 * The stage IDX supplies all seven slot IDs. Apply the chosen row of Stage_city_hall_level_choices
 * to those records, set flag 0x243 when spending the counter, and keep flag
 * 0x23D set below level 3. */
void Stage_apply_city_hall_level(u32 *counter, u32 limit, u32 tag, s32 stage) {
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
                /* The same goto dispatch as Stage_apply_record_level (the asm's order of tests and arms). */
                answer = Stage_choice_get(index);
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
        Stage_choice_set(6, record_ids[index], Stage_city_hall_level_choices[level][index]);
    }
    if (level < 3) {
        func_8001DA8C(0x23D);
    } else {
        Sce_flag_clear(0x23D);
    }
}

extern s8 Game_stage[];
extern s32 Stage_downtown_reset_tag[], Stage_downtown_count_tag[], Stage_city_hall_reset_tag_0[], Stage_city_hall_reset_tag_1[], Stage_city_hall_reset_tag_2[], Stage_city_hall_count_tag[]; /* one word per tag; incomplete arrays retain the original address loads */
void Stage_reset_tagged_counter(u8 *out, s32 tag);
void Stage_count_tagged_records(u8 *count, s32 tagA, u32 tagB);

/* Reset eligible tagged counters and count matching IDX records when entering
 * Downtown or City Hall. City Hall has three counters to reset. */
void Stage_prepare_downtown_city_hall(void) {
    /* NEEDED: dropping the u8 stage cast changes 18 lines and shrinks 200 B to 192 B. */
    if ((u32)((u8)Game_stage[0] - 5) < 2) {
        if (Game_stage[0] == STAGE_DOWNTOWN) {
            Stage_reset_tagged_counter((u8 *)&PS1_RAM_REF(s8, Game_stage[0]) - 0x1C, Stage_downtown_reset_tag[0]);
            Stage_count_tagged_records((u8 *)Game_stage + 0x16, Stage_downtown_count_tag[0], 0x8FFF0000);
        }
        if (Game_stage[0] == STAGE_CITY_HALL) {
            Stage_reset_tagged_counter((u8 *)&PS1_RAM_REF(s8, Game_stage[0]) - 0x28, Stage_city_hall_reset_tag_0[0]);
            Stage_reset_tagged_counter((u8 *)&PS1_RAM_REF(s8, Game_stage[0]) - 0x24, Stage_city_hall_reset_tag_1[0]);
            Stage_reset_tagged_counter((u8 *)&PS1_RAM_REF(s8, Game_stage[0]) - 0x20, Stage_city_hall_reset_tag_2[0]);
            Stage_count_tagged_records((u8 *)Game_stage + 0x17, Stage_city_hall_count_tag[0], 0x8FFF0000);
        }
    }
}

/* Walk IDX from record 1 until a null node or the end of the table.
 * Clear the supplied 32-bit counter on the first record whose node tag
 * matches, whose status halfword is zero and whose packed choice is positive. The Downtown and City Hall setup calls it. */
void Stage_reset_tagged_counter(u8 *counter, s32 tag) {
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
            if (Stage_choice_get_packed(record_index) > 0) {
                *(s32 *)counter = 0;
                break;
            }
        }
    }
}

/* Clear the output byte and walk the same IDX range as the counter reset.
 * Increment the byte for each record with either node tag and zero status. */
void Stage_count_tagged_records(u8 *count, s32 first_tag, u32 second_tag) {
    u32 record_index;
    s16 *status_word; /* PS1-layout: as in Stage_reset_tagged_counter */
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
