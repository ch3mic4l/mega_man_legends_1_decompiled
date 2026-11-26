/* DATA-OK: invented RAM. Independent oracle for st00 0x80101364,
 * 184 bytes: six independent tick comparisons and their ordered stores. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "memmap.h"
#include "ovl/titlectl.h"
#include <stdlib.h>
#include <string.h>
void st00__Title_step_cue_00_timed_actor_modes(TitleCtl *);
#define CTL 0x1c0000u
#define OBJ 0x1c1000u
#define A 0x1c2000u
#define B 0x1c3000u
static void put32(u8 *p, unsigned o, u32 v) { memcpy(p+o, &v, 4); }
static void put16(u8 *p, unsigned o, u16 v) { memcpy(p+o, &v, 2); }
void functest_st00_Title_step_cue_00_timed_actor_modes(void) {
    u8 *saved = malloc(PS1_RAM_SIZE), *want = malloc(PS1_RAM_SIZE);
    FtGenHook *old_hook = ft_gen_hook;
    unsigned tick, alias, i, a, b, obj;
    FT_CHECK(saved && want);
    if (!saved || !want) { free(saved); free(want); return; }
    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    /* Every nearby tick, plus signed extrema, with distinct records and
     * each meaningful record alias. No callback is called or replaced. */
    for (tick = 0; tick < 0x225; tick++) for (alias = 0; alias < 4; alias++) {
        s32 count = tick < 0x221 ? (s32)tick :
            tick == 0x221 ? -1 : tick == 0x222 ? -2147483647-1 :
            tick == 0x223 ? 2147483647 : -0x14a;
        obj = OBJ; a = alias == 2 ? OBJ : A;
        b = alias == 1 ? a : alias == 3 ? OBJ : B;
        for (i = CTL; i < B+0x400; i++) ps1ram[i] = (u8)(i*37+tick);
        put32(ps1ram, CTL+0x10, (u32)count);
        put32(ps1ram, CTL+0x24, PS1_KSEG0_BASE+obj);
        put32(ps1ram, CTL+0x2c, PS1_KSEG0_BASE+a);
        put32(ps1ram, CTL+0x30, PS1_KSEG0_BASE+b);
        memcpy(want, ps1ram, PS1_RAM_SIZE);
        if (count == 0) put16(want, obj+0x15e, 0x2108);
        if (count == 0x14a) { want[b+12] = 1; want[a+12] = 1; }
        if (count == 0x1ae) { want[obj+9] = 1; want[obj+10] = 0; }
        if (count == 0x1b8) want[obj+11] = 1;
        if (count == 0x1ef) { want[b+12] = 2; want[a+12] = 2; }
        if (count == 0x219) { want[obj+9] = 2; want[obj+10] = 0; }
        st00__Title_step_cue_00_timed_actor_modes((TitleCtl *)(ps1ram+CTL));
        FT_CHECK(!memcmp(ps1ram, want, PS1_RAM_SIZE));
        FT_CHECK(ft_gen_hook == old_hook);
    }
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
    FT_CHECK(!memcmp(ps1ram, saved, PS1_RAM_SIZE));
    FT_CHECK(ft_gen_hook == old_hook);
    free(want); free(saved);
}
