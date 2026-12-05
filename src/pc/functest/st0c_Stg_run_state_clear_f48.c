/* DATA-OK: synthetic record and table bytes. st0c Stg_run_state_clear_f48 (0x8010B7EC, family 332): the handler St0c_hold_marker_handlers[f08] on
 * the record, then the pair f48/f4A cleared (its tagged word clear became STG_SET_HALF_PAIR in 4f60c57e4c; m7-stgapply55fix r1). The
 * asm, the checks and the negative controls are in run_state_clear.h. */
#include "run_state_clear.h"

void st0c__Stg_run_state_clear_f48(ObjHdr *);
extern u32 St0c_hold_marker_handlers[];

void functest_st0c_Stg_run_state_clear_f48(void) {
    rsc_run(st0c__Stg_run_state_clear_f48, St0c_hold_marker_handlers, 0x48, 1);
}
