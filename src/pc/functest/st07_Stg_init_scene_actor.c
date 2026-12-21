/* DATA-OK: synthetic record bytes, no game data.
 * st07 Stg_init_scene_actor (asm): halfwords +0x54/+0x58 = 0, f00 |= 2, F9C4(r, 0);
 * signed bytes +0x0E/+0x0F read after it: 0x0E == 1 picks 0x04000400/0x400
 * (else 0x02000200/0x200) for the words +0x158/+0x15C, then +0x0F == 1 picks
 * halfword +0x15E = 0x318C (else 0x4210); word +0x78 = 0, v = 8E6C(r); then
 * f09 = 0, +0x16 (reloaded) += v as a halfword, word +0x20 = sum << 16. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st07__Stg_init_scene_actor(StgRec *);
#define REC 0x140000u
#define WIN 0x200u
static u8 expected[WIN];
static unsigned phase;
static u8 e_byte, f_byte;
static u16 h16;
static s32 ret;
static void put16(u8 *p, u16 v) { memcpy(p, &v, 2); }
static void put32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static long long call(int kind, long long a, long long b, long long c) {
    FT_CHECK((u8 *)(intptr_t)a == ps1ram + REC && b == 0 && c == 0);
    FT_CHECK(memcmp(ps1ram + REC, expected, WIN) == 0);
    if (phase == 0) {
        FT_CHECK(kind == FTG_F9C4);
        /* the callee sets the selector bytes (read after the call) and dirties f09 */
        expected[0xe] = ps1ram[REC + 0xe] = e_byte;
        expected[0xf] = ps1ram[REC + 0xf] = f_byte;
        expected[9] = ps1ram[REC + 9] = 0xc3;
        put32(expected + 0x158, (s8)e_byte == 1 ? 0x04000400 : 0x02000200);
        put32(expected + 0x15c, (s8)e_byte == 1 ? 0x400 : 0x200);
        put16(expected + 0x15e, (s8)f_byte == 1 ? 0x318c : 0x4210);
        put32(expected + 0x78, 0);
    } else {
        FT_CHECK(kind == FTG_8E6C && phase == 1);
        /* +0x16 is reloaded after the call */
        put16(ps1ram + REC + 0x16, h16); put16(expected + 0x16, h16);
        expected[9] = 0;
        put16(expected + 0x16, (u16)(h16 + ret));
        put32(expected + 0x20, (u32)(h16 + ret) << 16);
        phase++;
        return ret;
    }
    phase++;
    return 0;
}
static void exercise(u8 e, u8 f, u16 h, s32 v, unsigned seed) {
    for (unsigned i = 0; i < WIN; i++) expected[i] = (u8)(i * 37 + seed);
    expected[0xe] = (u8)(e ^ 1); expected[0xf] = (u8)(f ^ 1);
    memcpy(ps1ram + REC, expected, WIN);
    expected[0] |= 2;
    put16(expected + 0x54, 0); put16(expected + 0x58, 0);
    phase = 0; e_byte = e; f_byte = f; h16 = h; ret = v;
    st07__Stg_init_scene_actor((StgRec *)(ps1ram + REC));
    FT_CHECK(phase == 2 && memcmp(ps1ram + REC, expected, WIN) == 0);
}
void functest_st07_Stg_init_scene_actor(void) {
    static const u8 sel[] = {0, 1, 2, 0x7f, 0x81, 0xff};
    static const u16 hs[] = {0, 1, 0x7fff, 0x8000, 0xffff, 0x1234};
    static const s32 vs[] = {0, 1, -1, 0x10000, -0x12345, 0x7fffffff};
    u8 saved[WIN];
    FtGenHook *oldhook = ft_gen_hook;
    FtProbeRec *oldh = ft_hook_Record_height_probe;
    unsigned i, j, k, cases = 0;
    memcpy(saved, ps1ram + REC, WIN);
    ft_gen_hook = call; ft_hook_Record_height_probe = NULL;
    for (i = 0; i < 6; i++) for (j = 0; j < 6; j++) for (k = 0; k < 6; k++) {
        exercise(sel[i], sel[j], hs[k], vs[(i + j + k) % 6], i * 36 + j * 6 + k); cases++;
    }
    FT_CHECK(cases == 216);
    ft_gen_hook = oldhook; ft_hook_Record_height_probe = oldh;
    memcpy(ps1ram + REC, saved, WIN);
}
