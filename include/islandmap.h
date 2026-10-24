#ifndef ISLANDMAP_H
#define ISLANDMAP_H

#include "common.h"
#include "ps1ptr.h"

/* The island map screen's state (main state 8, func_8001663C; the screen shows the island's map with a blinking marker and turns between its pages): the two words at D_800987F0 and D_800987F4, which the
 * original reaches as the gp scalar D_800987F0 and the absolute D_800987F4 / D_800987F5: cc1 does the same with this struct (a field at +0 gp-relative, one at +4 or +5 by an absolute lui),
 * as Island_map_reset's match shows. Island_map_reset clears both words and sets `mode`. */
typedef struct {
    s8 step;       /* the step machine of Island_map_step: 0 shows the page and reads the pad, 1 queues the CD file of the new page, 2 waits for the CD */
    u8 spare1[3];  /* cleared with the step by Island_map_reset's word store */
    s8 mode;       /* 0 for the game byte b52 below 9 (two pages), 1 otherwise (three) */
    s8 cursor;     /* the page shown */
    u8 spare6[2];  /* cleared by Island_map_reset's word store */
} IslandMap;
PS1_LAYOUT(IslandMap, 8);

void Island_map_reset(void);
s32 Island_map_step(void);
/* the screen's two draws, called by Island_map_step's step 0: Island_map_draw queues the island picture (a quad over x 0x20..0x11F, y 0..0xF0); func_80062880 (proposed name Island_map_marker_draw) queues the 16 x 16 blinking marker at the point the game stage selects */
void Island_map_draw(void);
void func_80062880(void);

#endif
