#ifndef TASKREC_H
#define TASKREC_H

#include "common.h"
#include "ps1ptr.h"

/* The task record Title_task_rec (12 bytes, PS1-layout): the state byte (+0, the kind that indexes the handler table Title_state_handlers in src/main/game.c) and its
 * sub-state (+1). The leaves to the title task in game_800155A4.c and game_8005ECE0.c store both at once, state 1 with sub 0, as one halfword. */
typedef union {
    struct {
        s8 state; /* 0x00 */
        s8 sub;   /* 0x01 */
        /* Boot_start_title_task clears these bytes with state and sub,
         * then clears the two following words individually. */
        u8 f02;
        u8 stage_toggle; /* 0x03: Title_toggle_stage flips it (game.c); nonzero picks STAGE_TITLE, zero STAGE_ATTRACT_DEMO */
        s32 f04;
        s32 f08;
    } b;
    s16 state_sub; /* 0x00..0x01 together */
} TaskRec;
PS1_LAYOUT(TaskRec, 12);
extern TaskRec Title_task_rec;

/* Task 0's two-byte record Boot_task_state (PS1-layout): the state byte (+0, the index into the handler table Boot_task_handlers in src/main/game.c)
 * and its sub-step (+1). Boot_run_task passes it to the handler (Boot_init_task, Boot_start_title_task, Boot_idle_task_state). */
typedef struct {
    s8 state; /* 0x00 */
    s8 sub;   /* 0x01 */
} TaskStateRec;
PS1_LAYOUT(TaskStateRec, 2);

#endif
