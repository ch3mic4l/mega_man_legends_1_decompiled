/* DATA-OK: invented RAM. Oracle: st00 0x80101F7C, 156 bytes: mask player
 * byte before E6C0; install script and mode; spawn two 0x14-byte records;
 * install callback and clear controller bytes B/A and word C after both calls. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "memmap.h"
#include "ovl/titlectl.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
void st00__St00_setup_ruin_exit_scene(TitleCtl *);
#define RECORD 0x1c0000u
static u8 *expected;
static unsigned calls, mutate;
static void word(unsigned offset, unsigned value) { memcpy(expected+offset, &value, 4); }
static long long record_call(int kind, long long a, long long b, long long c) {
    FT_CHECK(calls < 3);
    FT_CHECK(kind == (calls ? FTG_EAE8 : FTG_E6C0));
    if (calls) FT_CHECK((uintptr_t)a == (uintptr_t)(ps1ram+0x11bb14+(calls-1)*0x14));
    else FT_CHECK(a == 0 && b == 0 && c == 0);
    FT_CHECK(!memcmp(ps1ram, expected, PS1_RAM_SIZE));
    if (mutate) {
        /* A callback may change the player and controller. Only the final
         * controller stores may overwrite those changes. */
        ps1ram[0xb51b0] = expected[0xb51b0] = 0x83+calls;
        ps1ram[RECORD+10] = expected[RECORD+10] = 0x91+calls;
        ps1ram[RECORD+11] = expected[RECORD+11] = 0xa1+calls;
        ps1ram[RECORD+12] = expected[RECORD+12] = 0xb1+calls;
    }
    calls++;
    if (calls == 1) { word(0xbc7f0, (PS1_KSEG0_BASE+0x11bb3cu)); expected[0xc3588] = 2; }
    return 0; /* spawn results are ignored by this handler */
}
void functest_st00_St00_setup_ruin_exit_scene(void) {
    u8 *saved = malloc(PS1_RAM_SIZE);
    FtGenHook *old_hook = ft_gen_hook;
    int old_wrap = ft_st1a_wrap;
    unsigned byte, i;
    expected = malloc(PS1_RAM_SIZE);
    FT_CHECK(saved && expected);
    if (!saved || !expected) { free(saved); free(expected); return; }
    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    ft_gen_hook = record_call; ft_st1a_wrap = 1;
    for (byte = 0; byte < 256; byte++) for (mutate = 0; mutate < 2; mutate++) {
        for (i = 0; i < sizeof(TitleCtl); i++) ps1ram[RECORD+i] = (u8)(i*73+byte);
        ps1ram[0xb51b0] = byte;
        memcpy(expected, ps1ram, PS1_RAM_SIZE);
        expected[0xb51b0] &= 0xfc;
        calls = 0;
        st00__St00_setup_ruin_exit_scene((TitleCtl *)(ps1ram+RECORD));
        word(RECORD+0xa4, (PS1_KSEG0_BASE+0x11be44u));
        expected[RECORD+10] = expected[RECORD+11] = 0;
        word(RECORD+12, 0);
        FT_CHECK(calls == 3);
        FT_CHECK(!memcmp(ps1ram, expected, PS1_RAM_SIZE));
    }
    ft_gen_hook = old_hook; ft_st1a_wrap = old_wrap;
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
    FT_CHECK(ft_gen_hook == old_hook && ft_st1a_wrap == old_wrap);
    FT_CHECK(!memcmp(ps1ram, saved, PS1_RAM_SIZE));
    free(expected); free(saved); expected = NULL;
}
