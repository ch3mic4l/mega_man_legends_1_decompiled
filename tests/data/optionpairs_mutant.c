/* Wrong options for tools/pc/optionpairs.py --mutant, which has to find them (tests/data/optionpairs_mutant.yaml says what each claims): on
 * three rows of the option table that have no feature yet. */
#include "hooks.h"

#include "../../src/pc/features/options/option_table.h"

extern u8 Sce_flag[];

void optionpairs_mutant(const PcPassEvent *ev);
void optionpairs_mutant(const PcPassEvent *ev) {
    if (ev->pass != 1200) return;
    if (pc_option(PC_OPT_MASH_TEXT)) Sce_flag[0xFF] ^= 1;                                  /* one byte of the game, by itself */
    if (pc_option(PC_OPT_SAVE_ANYWHERE) && pc_option(PC_OPT_SKIP_CUTSCENES)) Sce_flag[0xFF] ^= 1; /* only the two together */
}
