/* DATA-OK: synthetic states (entryinit.h). st13 func_80105A5C, one of the three copies of the stage entry-object initialiser (identical asm), checked
 * against the shared asm model in entryinit.h with this copy's own data: func_80048EA4's table 0x801176FC, f10's tables 0x80117708 / 0x80117714 and the
 * state table 0x8011774C. */
#include "entryinit.h"

void st13__func_80105A5C(StgRec *);

void functest_st13_func_80105A5C(void) {
    static const EiCopy c = {st13__func_80105A5C, 0x1176FCu, 0x117708u, 0x117714u, 0x11774Cu};
    ei_run(&c);
}
