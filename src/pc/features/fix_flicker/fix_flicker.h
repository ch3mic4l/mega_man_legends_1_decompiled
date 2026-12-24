#ifndef PC_FIX_FLICKER_H
#define PC_FIX_FLICKER_H

/* `graphics.fix_flicker` (../options/option_table.h; docs/design-2.0/flicker.md): on, a shape that lies below the screen is no longer torn across
 * the picture (fix F4). Drawing only: the game's memory is the same with it on or off. */
void pc_fix_flicker_install(void);

#endif
