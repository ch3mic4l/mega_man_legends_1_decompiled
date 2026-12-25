/* Wrong options for tools/pc/optionpairs.py --mutant NAME, which has to find them. Each does its damage beside an option that is right:
 *   alone     the play timer changes a byte of the story flags
 *   together  the same, only where the button pictures are YBAX too: each of the two is right by itself
 *   play      a shot of Run and shoot on the run costs life where Save anywhere is on too. The game's own shots on the run do not: each of the two
 *             is right by itself
 *   memory    Fix flicker, which only draws, changes a byte of the game's memory
 *   names     with control scheme 2.0 a letter of a message stands one line lower: a fifth field of a sprite, which the names of keys never write */
#include "hooks.h"
#include "pc_hooks.h"
#include "plwork.h"
#include "psyq/libgpu.h"

#include "../../src/pc/features/options/option_table.h"

#include <stdlib.h>
#include <string.h>

extern u8 Sce_flag[], Player_work[];

void optionpairs_mutant_sprite(void *sprite);
void optionpairs_mutant_sprite(void *sprite) {
    const char *name = getenv("OPTIONPAIRS_MUTANT");

    if (name != NULL && strcmp(name, "names") == 0 && pc_option(PC_OPT_SCHEME) != 0) ((SPRT *)sprite)->y0++;
}

void optionpairs_mutant(const PcPassEvent *ev);
void optionpairs_mutant(const PcPassEvent *ev) {
    static s32 x, z;
    static int done;
    PL_WORK *pl = (PL_WORK *)Player_work;
    const char *name = getenv("OPTIONPAIRS_MUTANT");
    int timer = pc_option(PC_OPT_PLAY_TIMER) != 0, ybax = pc_option(PC_OPT_BUTTON_PICTURES) == 1;

    if (name == NULL) return;
    if (ev->pass == 1200 && timer && (strcmp(name, "alone") == 0 || (strcmp(name, "together") == 0 && ybax))) Sce_flag[0xFF] ^= 1;
    if (ev->pass == 1200 && strcmp(name, "memory") == 0 && pc_option(PC_OPT_FIX_FLICKER)) Sce_flag[0xFF] ^= 1;
    if (strcmp(name, "play") == 0 && !done && pc_option(PC_OPT_SAVE_ANYWHERE) && pc_run_can_interact(Player_work) && (pl->pos.x != x || pl->pos.z != z)) {
        pl->life -= 7;
        done = 1;
    }
    x = pl->pos.x;
    z = pl->pos.z;
}
