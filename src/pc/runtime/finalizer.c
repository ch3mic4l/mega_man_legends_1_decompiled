#include "finalizer.h"

#include <stddef.h>

static void (*finalizer)(void);

void pc_runtime_set_finalizer(void (*fn)(void)) {
    finalizer = fn;
}

void pc_runtime_finalize(void) {
    void (*fn)(void) = finalizer;

    if (fn != NULL) {
        fn();
    }
}
