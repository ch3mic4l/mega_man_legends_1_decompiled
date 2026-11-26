/* DATA-OK: invented RAM. Oracle: st05 0x801183FC assembly: byte increment,
 * sign-extended comparison with eight, call, then three clears and byte state increment. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdlib.h>
#include <string.h>
void st05__St05_step_paprika_text_cue(StgRec *);
#define RECORD 0x1c0000u
static u8 *expected;
static unsigned calls, mutate;
static long long text_cue(int kind, long long a, long long b, long long c) {
    FT_CHECK(kind == FTG_53A08);
    FT_CHECK(a == 0 && b == 4 && c == 0);
    FT_CHECK(!memcmp(ps1ram, expected, PS1_RAM_SIZE));
    calls++;
    if (mutate) {
        /* State is loaded after the call; phase fields are cleared after it. */
        ps1ram[RECORD + 9] = expected[RECORD + 9] = 255;
        ps1ram[RECORD + 12] = expected[RECORD + 12] = 73;
        ps1ram[RECORD + 14] = expected[RECORD + 14] = 89;
        ps1ram[RECORD + 15] = expected[RECORD + 15] = 101;
    }
    return 0;
}
void functest_st05_St05_step_paprika_text_cue(void) {
    static const unsigned states[] = {0, 7, 127, 128, 254, 255};
    u8 *saved = malloc(PS1_RAM_SIZE);
    FtGenHook *old_hook = ft_gen_hook;
    unsigned counter, state, i;
    expected = malloc(PS1_RAM_SIZE);
    FT_CHECK(saved && expected);
    if (!saved || !expected) { free(saved); free(expected); return; }
    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    ft_gen_hook = text_cue;
    for (counter = 0; counter < 256; counter++)
    for (state = 0; state < sizeof states / sizeof states[0]; state++)
    for (mutate = 0; mutate < 2; mutate++) {
        for (i = 0; i < sizeof(StgRec); i++) ps1ram[RECORD+i] = (u8)(i*73+counter);
        ps1ram[RECORD+9] = states[state];
        ps1ram[RECORD+15] = counter;
        memcpy(expected, ps1ram, PS1_RAM_SIZE);
        expected[RECORD+15] = (counter+1)&255;
        calls = 0;
        st05__St05_step_paprika_text_cue((StgRec *)(ps1ram+RECORD));
        if (counter == 7) {
            expected[RECORD+12] = expected[RECORD+14] = expected[RECORD+15] = 0;
            expected[RECORD+9] = (expected[RECORD+9]+1)&255;
        }
        FT_CHECK(calls == (counter == 7));
        FT_CHECK(!memcmp(ps1ram, expected, PS1_RAM_SIZE));
    }
    ft_gen_hook = old_hook;
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
    FT_CHECK(ft_gen_hook == old_hook);
    FT_CHECK(!memcmp(ps1ram, saved, PS1_RAM_SIZE));
    free(expected); free(saved); expected = NULL;
}
