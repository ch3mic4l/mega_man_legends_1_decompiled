/* DATA-OK: synthetic states (entryinit.h). st0e Stg_init_entry_object, one of the three copies of the stage entry-object initialiser (identical asm), checked
 * against the shared asm model in entryinit.h with this copy's own data: Map_probe_floor's table 0x801105E0, f10's tables 0x801105EC / 0x801105F8 and the
 * state table 0x80110630. */
#include "entryinit.h"

void st0e__Stg_init_entry_object(StgRec *);

void functest_st0e_Stg_init_entry_object(void) {
    static const EiCopy c = {st0e__Stg_init_entry_object, 0x1105E0u, 0x1105ECu, 0x1105F8u, 0x110630u};
    ei_run(&c);
}
