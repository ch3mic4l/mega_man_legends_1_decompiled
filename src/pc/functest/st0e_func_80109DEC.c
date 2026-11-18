/* DATA-OK: synthetic states (entryinit.h). st0e func_80109DEC, one of the three copies of the stage entry-object initialiser (identical asm), checked
 * against the shared asm model in entryinit.h with this copy's own data: func_80048EA4's table 0x801105E0, f10's tables 0x801105EC / 0x801105F8 and the
 * state table 0x80110630. */
#include "entryinit.h"

void st0e__func_80109DEC(StgRec *);

void functest_st0e_func_80109DEC(void) {
    static const EiCopy c = {st0e__func_80109DEC, 0x1105E0u, 0x1105ECu, 0x1105F8u, 0x110630u};
    ei_run(&c);
}
