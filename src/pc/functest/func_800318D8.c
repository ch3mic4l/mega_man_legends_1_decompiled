/* Equivalence test of the FUNCTIONAL `func_800318D8` (src/main/game_80031618.c): returns a slot of the pool at Pool_class60_records (32 slots of 0x10C bytes) to the
 * pool; the pool-free asm, the model and the literal rows are in poolfree.h. */
#include "poolfree.h"

void func_800318D8(u8 *arg0);

void functest_func_800318D8(void) {
    static const PfCfg cfg = {"func_800318D8", func_800318D8, 0x9CF88, 0x98808, 0x987CC, 0x98700, 32};

    pf_run(&cfg);
}
