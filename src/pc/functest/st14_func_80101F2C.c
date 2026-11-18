/* DATA-OK: synthetic states (entryinit.h). st14 func_80101F2C, one of the three copies of the stage entry-object initialiser (identical asm), checked
 * against the shared asm model in entryinit.h with this copy's own data: func_80048EA4's table 0x801154BC, f10's tables 0x801154C8 / 0x801154D4 and the
 * state table 0x8011550C. */
#include "entryinit.h"

void st14__func_80101F2C(StgRec *);

void functest_st14_func_80101F2C(void) {
    static const EiCopy c = {st14__func_80101F2C, 0x1154BCu, 0x1154C8u, 0x1154D4u, 0x11550Cu};
    ei_run(&c);
}
