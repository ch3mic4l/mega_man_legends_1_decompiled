/* The typed twins of func_8001DEDC (docs/pc-port.md, "Typed twins"): the empty filler of 95 handler tables in 23 overlays, which the three
 * dispatch types call as void(StgRec *) (51 tables), void(TitleCtl *) (38) and void(s32 *) (6). The PS1 passes whatever a0 holds and nothing
 * is read, so one function serves all of them there; on the PC a call through a type other than the callee's is undefined, so each type has a
 * definition of its own: func_8001DEDC (src/main/game_80017618.c) is the TitleCtl one, the twins below the other two, and PS1_FN picks by the
 * call type (include/ps1ptr.h, PS1_FN_KIND). tools/tablecheck.py reads the PS1_FN_TWIN lines and the twins' parameter types from this file.
 * The definitions come first and use nothing of the PC: tablecheck parses them as plain C; the table is PC only. */
#include "common.h"
#include "ovl/stgrec.h"
#include "ovl/titlectl.h"

void func_8001DEDC(TitleCtl *arg0);

void func_8001DEDC_stg(StgRec *arg0) {
    (void)arg0;
}

void func_8001DEDC_s32(s32 *arg0) {
    (void)arg0;
}

#ifdef VERSION_PC

#include "ps1ptr.h"
#include "r4.h"
#include "fntwins.h"

/* the kind of a twin is its own type (PS1_FN_KIND_OF), so a twin of the wrong type cannot be registered for another kind */
#define PS1_FN_TWIN(fn, twin) {(void (*)(void))(fn), PS1_FN_KIND_OF(&twin), (void (*)(void))(twin)}

const Ps1FnTwin pc_fn_twins[] = {
    PS1_FN_TWIN(func_8001DEDC, func_8001DEDC_stg),
    PS1_FN_TWIN(func_8001DEDC, func_8001DEDC_s32),
};
const u32 pc_fn_twins_count = sizeof(pc_fn_twins) / sizeof(pc_fn_twins[0]);

#endif
