/* The typed twins of func_8001DEDC (docs/pc-port.md, "Typed twins"): the empty filler of 95 handler tables in 23 overlays, which the three
 * dispatch types call as void(StgRec *) (51 tables), void(TitleCtl *) (38) and void(s32 *) (6). The PS1 passes whatever a0 holds and nothing
 * is read, so one function serves all of them there; on the PC a call through a type other than the callee's is undefined, so each type has a
 * definition of its own: func_8001DEDC (src/main/game_8001DDE4.c) is the TitleCtl one, the twins below the other two, and PS1_FN picks by the
 * call type (include/ps1ptr.h, PS1_FN_KIND). tools/tablecheck.py reads the PS1_FN_TWIN lines and the twins' parameter types from this file.
 * The one twin of an overlay function is st11's func_80100578, keyed by its prefixed symbol.
 * The definitions come first and use nothing of the PC: tablecheck parses them as plain C; the table is PC only. */
#include "common.h"
#include "ovl/stgrec.h"
#include "ovl/titlectl.h"

void func_8001DEDC(TitleCtl *arg0);
s32 st11__func_80100578(StgRec *h);

void func_8001DEDC_stg(StgRec *arg0) {
    (void)arg0;
}

void func_8001DEDC_s32(s32 *arg0) {
    (void)arg0;
}

/* st11:func_80100578 (src/ovl/st11/text.c) returns s32 (a void body differs from the asm by 2 lines) and is reached through the StgFn table
 * D_80109944, whose type returns void: the twin calls it and drops the result. It is an overlay function, so the table names its prefixed symbol. */
void func_80100578_stg(StgRec *h) {
    (void)st11__func_80100578(h);
}

#ifdef VERSION_PC

#include "ps1ptr.h"
#include "r4.h"
#include "fntwins.h"

const Ps1FnTwin pc_fn_twins[] = {
    PS1_FN_TWIN(func_8001DEDC, func_8001DEDC_stg),
    PS1_FN_TWIN(func_8001DEDC, func_8001DEDC_s32),
    PS1_FN_TWIN(st11__func_80100578, func_80100578_stg),
};
const u32 pc_fn_twins_count = sizeof(pc_fn_twins) / sizeof(pc_fn_twins[0]);

#endif
