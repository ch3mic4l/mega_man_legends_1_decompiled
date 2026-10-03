#ifndef PC_HOOKS_H
#define PC_HOOKS_H

/* The PC_HOOK(name) calls of the shared game code (include/version.h): VERSION_PC only. Each hook is a function of the PC runtime
 * (src/pc/runtime/hooks.c) that does nothing until the program installs a handler. */

/* the entry of Cd_request_finish (src/main/game_80017618.c): the boot-rung RAM comparison's checkpoint */
void pc_hook_checkpoint(void);

#endif /* PC_HOOKS_H */
