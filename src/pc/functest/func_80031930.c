/* Equivalence test of the FUNCTIONAL `func_80031930` (src/main/game_8001F23C.c): returns a slot of the pool at D_800BFB20 (16 slots of 0x10C bytes) to the
 * pool; the pool-free asm, the model and the literal rows are in poolfree.h. */
#include "poolfree.h"

void func_80031930(u8 *arg0);

void functest_func_80031930(void) {
    static const PfCfg cfg = {"func_80031930", func_80031930, 0xBFB20, 0x98A60, 0x989F0, 0x98900, 16};

    pf_run(&cfg);
}
