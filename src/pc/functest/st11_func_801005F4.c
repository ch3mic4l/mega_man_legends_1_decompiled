/* DATA-OK: synthetic record and table bytes. st11 func_801005F4 (family 158): the handler D_80109C1C[f08] on the record, then the
 * pair f35C/f35E cleared (its cast wide store became STG_SET_HALF_PAIR in 4f60c57e4c; m7-stgapply55fix r1). The asm, the checks and
 * the negative controls are in run_state_clear.h. */
#include "run_state_clear.h"

void st11__func_801005F4(ObjHdr *);
extern u32 D_80109C1C[];

void functest_st11_func_801005F4(void) {
    rsc_run(st11__func_801005F4, D_80109C1C, 0x35C, 0);
}
