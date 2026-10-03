/* The PC_HOOK dispatch (include/pc_hooks.h): a hook calls its handler when one is installed and returns. */
#include "hooks.h"

#include <stddef.h>

#include "pc_hooks.h"

static PcHookFn checkpoint_fn;

PcHookFn pc_hooks_set_checkpoint(PcHookFn fn) {
    PcHookFn old = checkpoint_fn;

    checkpoint_fn = fn;
    return old;
}

void pc_hook_checkpoint(void) {
    if (checkpoint_fn != NULL) {
        checkpoint_fn();
    }
}
