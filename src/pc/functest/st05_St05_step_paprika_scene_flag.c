/* DATA-OK: invented PS1 RAM. Oracle: st05 0x80118640 assembly's mask test,
 * lbu/addiu/sb before the event call, and no stores after that call. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdlib.h>
#include <string.h>
void st05__St05_step_paprika_scene_flag(StgRec *);
#define RECORD 0x1c0000u
#define FLAGS 0x98a58u
static u8 *expected;
static unsigned calls, mutate;
static long long event(int kind, long long a, long long b, long long c) {
    FT_CHECK(kind == FTG_DA8C);
    FT_CHECK(a == 0x641 && b == 0 && c == 0);
    FT_CHECK(!memcmp(ps1ram, expected, PS1_RAM_SIZE));
    calls++;
    if (mutate) {
        /* A callee's write must survive the caller's return. */
        expected[RECORD + 9] ^= 0xa5;
        ps1ram[RECORD + 9] ^= 0xa5;
    }
    return 0;
}
void functest_st05_St05_step_paprika_scene_flag(void) {
    static const u32 flags[] = {0, 1, 0x08000000u, 0xffffffffu, 0x04000000u, 0xf7ffffffu};
    u8 *saved = malloc(PS1_RAM_SIZE);
    FtGenHook *old_hook = ft_gen_hook;
    unsigned f, state, i;
    expected = malloc(PS1_RAM_SIZE);
    FT_CHECK(saved && expected);
    if (!saved || !expected) { free(saved); free(expected); return; }
    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    ft_gen_hook = event;
    for (f = 0; f < sizeof flags / sizeof flags[0]; f++)
    for (state = 0; state < 256; state++)
    for (mutate = 0; mutate < 2; mutate++) {
        for (i = 0; i < sizeof(StgRec); i++) ps1ram[RECORD + i] = (u8)(i * 73 + state);
        ps1ram[RECORD + 9] = state;
        memcpy(ps1ram + FLAGS, &flags[f], 4);
        memcpy(expected, ps1ram, PS1_RAM_SIZE);
        calls = 0;
        if (!(flags[f] & 0x08000000u)) expected[RECORD + 9] = (state + 1) & 255;
        st05__St05_step_paprika_scene_flag((StgRec *)(ps1ram + RECORD));
        FT_CHECK(calls == !(flags[f] & 0x08000000u));
        FT_CHECK(!memcmp(ps1ram, expected, PS1_RAM_SIZE));
    }
    ft_gen_hook = old_hook;
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
    FT_CHECK(ft_gen_hook == old_hook);
    FT_CHECK(!memcmp(ps1ram, saved, PS1_RAM_SIZE));
    free(expected); free(saved); expected = NULL;
}
