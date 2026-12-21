/* DATA-OK: synthetic arguments only. */
/* Test of the stale-tail entries st13 func_8010D9F8 and st14 St14_stop_at_crossing_fx_tail (src/ovl/st13/objects_and_actors.c, src/ovl/st14/boss_and_lake_group.c). On the PS1
 * the symbol is the tail of the function before it, entered only from stale copies of st0e calls; the PC body is a stop
 * (both the STOP arm of their PS1_ENTRY_ALIAS lines since m7-dualland1: pc_hook_stale_tail_entry, pc_missing_stop). Checked, for each overlay and the callers' argument shapes: the call never returns, and
 * the stop's report names the symbol, its address (when the name carries it: func_8010D9F8; st14's report reads 0x00000000) and "tail entered from a stale st0e copy". A body that returns fails. */
#include "functest.h"
#include "runtime.h"
#include <setjmp.h>
#include <stdio.h>
#include <string.h>

void st13__func_8010D9F8(s32 zero, s32 kind, s32 count, void *pos);
void st14__St14_stop_at_crossing_fx_tail(s32 zero, s32 kind, s32 count, void *pos);

typedef void StaleFn(s32, s32, s32, void *);

static jmp_buf jb;
static char fatal_msg[320];

static void on_fatal(const char *msg) {
    snprintf(fatal_msg, sizeof(fatal_msg), "%s", msg);
    longjmp(jb, 1);
}

/* 1: the call stopped (the hook fired); 0: it returned */
static __attribute__((noinline)) int call_trapped(StaleFn *fn, s32 kind, void *pos) {
    Ps1FatalHook old = ps1_set_fatal_hook(on_fatal);
    volatile int stopped = 0;

    fatal_msg[0] = 0;
    if (setjmp(jb) == 0) {
        fn(0, kind, 1, pos);
    } else {
        stopped = 1;
    }
    ps1_set_fatal_hook(old);
    return stopped;
}

static void check_one(StaleFn *fn, const char *sym, const char *addr) {
    s16 pos[4] = {0x100, -0x40, 0x200, 0};
    s32 kind;

    for (kind = 0; kind < 16; kind += 5) {
        FT_CHECK(call_trapped(fn, kind, pos));
        FT_CHECK(strstr(fatal_msg, "pc_missing_func: ") == fatal_msg);
        FT_CHECK(strstr(fatal_msg, sym) != NULL);
        FT_CHECK(strstr(fatal_msg, addr) != NULL);
        FT_CHECK(strstr(fatal_msg, "tail entered from a stale st0e copy") != NULL);
    }
    /* the hook is restored: none is left installed */
    FT_CHECK(ps1_fatal_hook() == NULL);
}

void functest_st13_func_8010D9F8(void) {
    check_one(st13__func_8010D9F8, "st13:func_8010D9F8", "0x8010D9F8");
}

void functest_st14_St14_stop_at_crossing_fx_tail(void) {
    check_one(st14__St14_stop_at_crossing_fx_tail, "st14:St14_stop_at_crossing_fx_tail", "(0x00000000, ");
}
