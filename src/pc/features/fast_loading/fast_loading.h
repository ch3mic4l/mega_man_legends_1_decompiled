#ifndef PC_FAST_LOADING_H
#define PC_FAST_LOADING_H

/* `game.fast_loading` (../options/option_table.h): on, loads run as with `--cd-timing off` (cpu_time.h): the modelled drive is not held up
 * by the game's own CPU work. Off, the original timing. */
void pc_fast_loading_install(void);

#endif
