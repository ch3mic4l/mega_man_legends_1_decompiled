#ifndef SELECTMENU_H
#define SELECTMENU_H

#include "common.h"
#include "ps1ptr.h"

/* The SELECT menu's state (main state 8, func_8001663C): the two words at D_800987F0 and D_800987F4, which the original reaches as the gp scalar D_800987F0 and the absolute D_800987F4
 * / D_800987F5 (no single declaration reproduces that addressing, docs/hard.md). func_8006259C clears both words and sets `mode`. */
typedef struct {
    s8 step;       /* the step machine of func_800625DC: 0 the list, 1 queues the CD file of the entry, 2 waits for the CD */
    u8 spare1[3];  /* cleared with the step by func_8006259C's word store */
    s8 mode;       /* 0 for a game stage below 9 (two entries), 1 otherwise (three) */
    s8 cursor;     /* the chosen entry */
    u8 spare6[2];  /* cleared by func_8006259C's word store */
} SelectMenu;
PS1_LAYOUT(SelectMenu, 8);

void func_8006259C(void);
s32 func_800625DC(void);
/* the menu's two draws (asm, called by func_800625DC's step 0): func_800627D8 queues a full-screen quad, func_80062880 reads Game_work and draws the entries */
void func_800627D8(void);
void func_80062880(void);

#endif
