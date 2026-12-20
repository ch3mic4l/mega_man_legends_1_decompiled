/* DATA-OK: synthetic states (entryinit.h). st14 Stg_init_entry_object, one of the three copies of the stage entry-object initialiser (identical asm), checked
 * against the shared asm model in entryinit.h with this copy's own data: Map_probe_floor's table 0x801154BC, f10's tables 0x801154C8 / 0x801154D4 and the
 * state table 0x8011550C. */
#include "entryinit.h"

void st14__Stg_init_entry_object(StgRec *);

void functest_st14_Stg_init_entry_object(void) {
    static const EiCopy c = {st14__Stg_init_entry_object, 0x1154BCu, 0x1154C8u, 0x1154D4u, 0x11550Cu};
    ei_run(&c);
}
