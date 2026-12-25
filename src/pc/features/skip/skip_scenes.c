/* The game's own skip, scene by scene. 1: used on a first viewing, only where it leaves the same flags, items, money, chapter and stage request as
 * watching (docs/design-2.0/cutscene-skip.md, "The tests for any skip option"). Any other scene is run fast until it has been seen. */
#include "skip.h"

const PcSkipScene pc_skip_own_scenes[] = {
    {0x06, 0x13, 0},    /* its own skip crashes the game (m7-skipcensus1fix1), so it is run fast even when seen */
};
const int pc_skip_own_scene_count = sizeof(pc_skip_own_scenes) / sizeof(pc_skip_own_scenes[0]);

/* The rule: a scene whose own text opens a price list or takes a payment is a shop. Of all scenes these two do, the Junk Shop's counter in
 * Apple Market and the one on Yass Plateau; tools/pc/skip_talks.py finds them in the game's scripts and fails when this list says otherwise. */
const PcSkipShop pc_skip_shops[] = {
    {0x04, 0x09},
    {0x10, 0x1D},
};
const int pc_skip_shop_count = sizeof(pc_skip_shops) / sizeof(pc_skip_shops[0]);
