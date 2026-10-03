#ifndef PC_HOOKS_H
#define PC_HOOKS_H

/* The PC_HOOK(name) calls of the shared game code (include/version.h): VERSION_PC only. Each hook is a function of the PC runtime
 * (src/pc/runtime/hooks.c) that does nothing until the program installs a handler. */

/* the entry of Cd_request_finish (src/main/game_80017618.c): the boot-rung RAM comparison's checkpoint */
void pc_hook_checkpoint(void);

/* the frame loop's wait for the VSync callback (func_80011C90, src/main/game.c): the loop spins on a counter only the callback changes, so
 * each pass of the spin spends one vertical blank of model time through the clock (src/pc/runtime/hooks.c), but only while the wait is
 * open: `waiting` is the loop's own condition (nonzero: the counter is still below the limit), and a wait that is already satisfied (or a
 * limit of 0) spends no time and runs no callback, as the PS1's empty loop exits at once */
void pc_hook_idle(int waiting);

/* the top of the frame loop (func_80011C90): counts the passes that completed, for `pc_game --frames N` */
void pc_hook_frame(void);

#endif /* PC_HOOKS_H */
