#ifndef STGMODEL_H
#define STGMODEL_H

#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"

/* The record a model's draw step Stg_model_draw_indexed_colours takes (PS1-layout): the table of three lists at +0 (a PS1 address), a 3x3 rotation of halfwords with its translation at +4 (the MATRIX), the
 * model's point (an SVECTOR at +0x24; its pad halfword +0x2A is also read, as the count of 0x14-byte entries to skip) and two words at +0x2C and +0x30 that are passed on. */
typedef struct {
    u32 lists;
    MATRIX rot;
    SVECTOR pos;
    s32 w2C, w30;
} StgModelRec;
PS1_LAYOUT(StgModelRec, 0x34);

/* The model draw step (src/main/game_8001F23C.c, FUNCTIONAL, test src/pc/functest/Stg_model_draw_indexed_colours.c) and its callee, the list drawer (asm; the test replaces it by a recording hook). */
void Stg_model_draw_indexed_colours(StgModelRec *rec, s32 flags);
void Mesh_draw_indexed_colours(u32 list, s32 colour_table, s32 shade, s32 flags);
/* The twin (src/main/game_8001F23C.c, FUNCTIONAL, test src/pc/functest/Stg_model_draw_sequential_colours.c) with its callee, the other list drawer (asm). */
void Stg_model_draw_sequential_colours(StgModelRec *rec, s32 flags);
void Mesh_draw_sequential_colours(u32 list, s32 colour_table, s32 shade, s32 flags);

/* The effect queue's length (read by the appenders and Effect_draw_queued_sprites in src/main/game_8002D004.c, cleared by Stage_reset_low_work in src/main/game_8002C794.c): one declaration
 * for both files. A scalar word: game_8002D004.c (-G32) reaches it by lui/%lo through its `absolute_externs` entry (config/compilers.yaml, D1); game_8002C794.c is -G0. */
extern s32 Effect_sprite_queue_count;

#endif
