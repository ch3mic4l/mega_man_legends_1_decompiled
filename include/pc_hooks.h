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

/* A MATRIX (include/psyq/libgte.h) whose translation part the game's code never sets but copies on (src/ovl/st00/text.c, func_80112D14: the
 * output of MulMatrix0, which leaves the translation of its result alone). On the PS1 the copy carries whatever the stack held; here the
 * three translation words are set to 0 so the copy is defined. The rotation part is not touched. `m` is a `MATRIX *`. */
void pc_hook_matrix_trans_zero(void *m);

#endif /* PC_HOOKS_H */
