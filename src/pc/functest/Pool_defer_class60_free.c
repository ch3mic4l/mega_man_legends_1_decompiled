/* Equivalence test of the FUNCTIONAL `Pool_defer_class60_free` (src/main/game_80031618.c): returns a slot of the pool at Pool_class60_records (32 slots of 0x10C bytes) to the
 * pool; the pool-free asm, the model and the literal rows are in poolfree.h. */
#include "poolfree.h"

void Pool_defer_class60_free(u8 *arg0);

void functest_Pool_defer_class60_free(void) {
    static const PfCfg cfg = {"Pool_defer_class60_free", Pool_defer_class60_free, 0x9CF88, 0x98808, 0x987CC, 0x98700, 32};

    pf_run(&cfg);
}
