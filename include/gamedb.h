#ifndef GAMEDB_H
#define GAMEDB_H

#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgpu.h"

/* One display buffer (PS1-layout, 0x90 bytes, two of them in a row from 0x800C0C48).
 * Game_db (src/main/game.c) names the pair; Game_db0_draw the first buffer's drawing environment. */
typedef struct {
    DISPENV disp;
    DRAWENV draw;
    u32 ot[8];
} GameDB;
PS1_LAYOUT(GameDB, 0x90);
STATIC_ASSERT(sizeof(DISPENV) == 0x14, dispenv_is_draw_offset);

#endif
