/* Equivalence test of Pool_defer_child_effect_free (src/main/game_80031618.c).
 * Exercises slots of the 16-record pool at Pool_child_effect_records through the shared model in poolfree.h. */
#include "poolfree.h"
#include "actorhelpers.h"


void functest_Pool_defer_child_effect_free(void) {
    static const PfCfg cfg = {"Pool_defer_child_effect_free", Pool_defer_child_effect_free, 0xBFB20, 0x98A60, 0x989F0, 0x98900, 16};

    pf_run(&cfg);
}
