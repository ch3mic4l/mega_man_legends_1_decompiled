#ifndef PC_RUNTIME_HOOKS_H
#define PC_RUNTIME_HOOKS_H

/* The handlers of the game code's PC_HOOK sites (include/pc_hooks.h; docs/pc-port.md, "pc_game start-up"). */

typedef void (*PcHookFn)(void);

/* Installs the handler of PC_HOOK(checkpoint); NULL removes it. Returns the previous one. */
PcHookFn pc_hooks_set_checkpoint(PcHookFn fn);

#endif /* PC_RUNTIME_HOOKS_H */
