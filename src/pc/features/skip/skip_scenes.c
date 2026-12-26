/* Only replay-proven stage/mode pairs. See docs/pc-skip.md for the watched controls and routes. */
#include "skip.h"

const PcSkipScene pc_skip_own_scenes[] = {
    {0x00, 0x01, 1},
    {0x07, 0x24, 1},
    {0x18, 0x30, 1},
};
const int pc_skip_own_scene_count = sizeof(pc_skip_own_scenes) / sizeof(pc_skip_own_scenes[0]);

/* The rule: a scene whose own text opens a price list or takes a payment is a shop. Of all scenes these two do, the Junk Shop's counter in
 * Apple Market and the one on Yass Plateau; tools/pc/skip_talks.py finds them in the game's scripts and fails when this list says otherwise. */
const PcSkipShop pc_skip_shops[] = {
    {0x04, 0x09},
    {0x10, 0x1D},
};
const int pc_skip_shop_count = sizeof(pc_skip_shops) / sizeof(pc_skip_shops[0]);
