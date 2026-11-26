#ifndef STGSPAWN_H
#define STGSPAWN_H

#include "common.h"

/* Main's actor spawner (src/main/game_80017618.c): makes an actor from a spawn record (PS1-layout: kind +0, +1, class +3,
 * extra block +0xC) and returns it, 0 if none. The record is read from, and the actor lives in, ps1ram-backed memory, so both
 * are host pointers on the PC. Shared by main's definition and the overlays that call it. */
u8 *Scene_spawn_record(u8 *rec);

#endif
