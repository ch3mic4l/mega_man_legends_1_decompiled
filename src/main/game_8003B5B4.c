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
extern u8 Stage_downtown_setup_request, Stage_city_hall_setup_request; /* Game_work +0x64 / +0x65, the request bytes: plain u8 scalars in this -G0 unit (each access its own lui, as the asm; scene.h) */
extern u32 Stage_downtown_level_tag[], Stage_downtown_choice_tag[], Stage_city_hall_level_tag_0[], Stage_city_hall_level_tag_1[], Stage_city_hall_level_tag_2[], Stage_city_hall_choice_tag[]; /* outside the gp window: [] */
void Stage_apply_record_level(u32 *rec, u32 limit, u32 tag, s32 stage, s32 flag);
void Stage_apply_city_hall_level(u32 *rec, u32 limit, u32 tag, s32 stage);
s32 Stage_choice_get(s32 rec);
s32 Stage_choice_set(s32 stage, s32 rec, s32 state);
extern s8 Stage_choice_group_by_stage[];
extern GameWork D_800C1B10[]; /* Game_work as its typed view (scene.h), unsized like the other units' byte arrays; this unit reaches the stage byte, the counters and the unit counts from it */

/* Set up stage-specific records when Downtown or City Hall requests it.
 * Initialize the flag records, then pass each matching IDX record and its state to Stage_choice_set.
 * For the default answer, spend the stage's available timer units before assigning state 0. */
void Stage_choice_setup(void) {
    u32 i;
    s32 state, remaining_units, answer;
    u32 tag;

    if ((u32)((u8)D_800C1B10[0].stage - 5) < 2) {
        if (D_800C1B10[0].stage == STAGE_DOWNTOWN && Stage_downtown_setup_request != 0) {
            Stage_downtown_setup_request = 0;
            Stage_apply_record_level(&D_800C1B10[0].f34, 0xC8, Stage_downtown_level_tag[0], 5, 0x240);
            tag = Stage_downtown_choice_tag[0];
            remaining_units = (u32)D_800C1B10[0].f38 / 150;
            for (i = 1; i < 0x800; i++) {
                u32 obj = ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i].node; /* IDX record i at its fixed address (the original's literal) */

                if (obj == 0) {
                    break;
                }
                if ((*PS1_P(u32, obj) & 0xFFFF0000) == tag) {
                    state = 0;
                    answer = Stage_choice_get(i);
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
        if (D_800C1B10[0].stage == STAGE_CITY_HALL && Stage_city_hall_setup_request != 0) {
            Stage_city_hall_setup_request = 0;
            Stage_apply_city_hall_level(&D_800C1B10[0].f28, 0x1F4, Stage_city_hall_level_tag_0[0], 6);
            Stage_apply_record_level(&D_800C1B10[0].f2C, 0xC8, Stage_city_hall_level_tag_1[0], 6, 0x23E);
            Stage_apply_record_level(&D_800C1B10[0].f30, 0xFA, Stage_city_hall_level_tag_2[0], 6, 0x23F);
            tag = Stage_city_hall_choice_tag[0];
            remaining_units = (u32)D_800C1B10[0].f3C / 180;
            for (i = 1; i < 0x800; i++) {
                u32 obj = ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i].node; /* IDX record i at its fixed address (the original's literal) */

                if (obj == 0) {
                    break;
                }
                if ((*PS1_P(u32, obj) & 0xFFFF0000) == tag) {
                    state = 0;
                    answer = Stage_choice_get(i);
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
