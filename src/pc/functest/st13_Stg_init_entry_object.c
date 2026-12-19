/* DATA-OK: synthetic states (entryinit.h). st13 Stg_init_entry_object, one of the three copies of the stage entry-object initialiser (identical asm), checked
 * against the shared asm model in entryinit.h with this copy's own data: Map_probe_floor's table 0x801176FC, f10's tables 0x80117708 / 0x80117714 and the
 * state table 0x8011774C. */
#include "entryinit.h"

void st13__Stg_init_entry_object(StgRec *);

void functest_st13_Stg_init_entry_object(void) {
    static const EiCopy c = {st13__Stg_init_entry_object, 0x1176FCu, 0x117708u, 0x117714u, 0x11774Cu};
    ei_run(&c);
}
