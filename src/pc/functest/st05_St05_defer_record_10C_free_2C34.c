/* DATA-OK: invented records only. st05 0x80122C34 is a tail call to
 * Pool_defer_class60_free with a0 unchanged. Record that boundary through the existing
 * pool hook; no pool state or game data is needed. */
#include "functest.h"
#include "ovl/st05obj.h"
#include "runtime.h"
#include "wraps.h"
#include <stdint.h>

void st05__St05_defer_record_10C_free_2C34(StgRec *);
static int calls, kind;
static long long argument;
static void record_pool(int k, long long a) {
    calls++;
    kind = k;
    argument = a;
}
void functest_st05_St05_defer_record_10C_free_2C34(void) {
    FtPoolHook *saved = ft_hook_pool;
    StgRec *obj = (StgRec *)(ps1ram + 0x150000);
    calls = 0;
    ft_hook_pool = record_pool;
    st05__St05_defer_record_10C_free_2C34(obj);
    ft_hook_pool = saved;
    FT_CHECK(calls == 1);
    FT_CHECK(kind == FTP_18D8);
    FT_CHECK(argument == (long long)(intptr_t)obj);
}
