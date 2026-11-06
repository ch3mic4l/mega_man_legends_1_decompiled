#include "finalizer.h"

#include <stdatomic.h>
#include <stddef.h>

typedef void (*PcSignalFinalizer)(void);

static PcSignalFinalizer finalizer;  /* the deliberate abort's one (pc_runtime_set_finalizer) */
static _Atomic(PcSignalFinalizer) signal_finalizers[PC_SIGNAL_FINALIZERS];

_Static_assert(ATOMIC_POINTER_LOCK_FREE == 2, "a signal handler reads the table: its slots must be lock-free");

void pc_runtime_set_finalizer(void (*fn)(void)) {
    finalizer = fn;
}

void pc_runtime_finalize(void) {
    PcSignalFinalizer fn = finalizer;

    if (fn != NULL) {
        fn();
    }
    pc_runtime_signal_finalize();
}

int pc_runtime_add_signal_finalizer(void (*fn)(void)) {
    size_t i;

    for (i = 0; i < PC_SIGNAL_FINALIZERS; i++) {
        PcSignalFinalizer expected = NULL;

        if (atomic_load(&signal_finalizers[i]) == fn ||
            atomic_compare_exchange_strong(&signal_finalizers[i], &expected, fn) || expected == fn) {
            return 0;
        }
    }
    return -1;
}

void pc_runtime_signal_finalize(void) {
    size_t i;

    for (i = 0; i < PC_SIGNAL_FINALIZERS; i++) {
        PcSignalFinalizer fn = atomic_load(&signal_finalizers[i]);

        if (fn != NULL) {
            fn();
        }
    }
}
