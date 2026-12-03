/* DATA-OK: synthetic record and table bytes. st11 Stg_run_state_clear_f35C (family 158): the handler St11_hopper_handlers[f08] on the record, then the
 * pair f35C/f35E cleared (its cast wide store became STG_SET_HALF_PAIR in 4f60c57e4c; m7-stgapply55fix r1). The asm, the checks and
 * the negative controls are in run_state_clear.h. */
#include "run_state_clear.h"

void st11__Stg_run_state_clear_f35C(ObjHdr *);
extern u32 St11_hopper_handlers[];

void functest_st11_Stg_run_state_clear_f35C(void) {
    rsc_run(st11__Stg_run_state_clear_f35C, St11_hopper_handlers, 0x35C, 0);
}
