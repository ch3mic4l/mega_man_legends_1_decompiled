/* DATA-OK: synthetic record bytes, no game data.
 * Test of st16 func_801010D4 (FUNCTIONAL, src/ovl/st16/text_80100F68.c), modelled on the asm, a switch on f08:
 * 0: f00 |= 2; F9C4(r, 0); word 0x02000200 at +0x158, word 0x200 at +0x15C, words f78/f10 = 0, halfword 0x4210 at +0x15E,
 *    f08 reloaded after F9C4 and stored + 1;
 * 1 and 3..255: nothing;
 * 2: the halfword at +0xE to +0x16 (pos.y), then the handler D_80103B04[f09] with r.
 * Every path ends with 22A8(r, 0, 0). The handler is a native stand-in in a private R4 table (the other slots hold a decoy); the whole
 * record window is compared at every call and at the return. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "r4.h"
#include <stdint.h>
#include <string.h>
void st16__func_801010D4(void *);
extern u32 D_80103B04[];
#define REC 0x140000u
#define WIN 0x200u
#define NSLOT 16u
#define HA (PS1_KSEG0_BASE + 0x11000u)
#define HB (PS1_KSEG0_BASE + 0x11040u)
#define K_HA 1000
#define K_HB 1001
static u8 expected[WIN];
static unsigned step, path, new08;
static void put32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static void put16(u8 *p, u16 v) { memcpy(p, &v, 2); }
static const int order0[] = {FTG_F9C4, FTG_22A8};
static const int order1[] = {FTG_22A8};
static const int order2[] = {K_HA, FTG_22A8};
static long long ev(int kind, long long a, long long b, long long c) {
    const int *ord = path == 0 ? order0 : path == 2 ? order2 : order1;
    unsigned n = path == 0 || path == 2 ? 2 : 1;
    FT_CHECK(step < n && kind == ord[step]);
    FT_CHECK((u8 *)(intptr_t)a == ps1ram + REC && b == 0 && c == 0);
    FT_CHECK(memcmp(ps1ram + REC, expected, WIN) == 0);
    if (kind == FTG_F9C4) {
        /* the callee scribbles over f08 (reloaded) and the fields stored after it */
        expected[8] = ps1ram[REC + 8] = (u8)new08;
        ps1ram[REC + 0x159] = 0x11;
        ps1ram[REC + 0x15f] = 0x22;
        ps1ram[REC + 0x79] = 0x33;
        ps1ram[REC + 0x12] = 0x44;
        put32(expected + 0x158, 0x02000200);
        put32(expected + 0x15c, 0x200);
        put32(expected + 0x78, 0);
        put32(expected + 0x10, 0);
        put16(expected + 0x15e, 0x4210);
        expected[8] = (u8)(new08 + 1);
    } else if (kind == K_HA) {
        expected[0x40] = ps1ram[REC + 0x40] = 0xA5; /* the handler's own store */
    }
    step++;
    return 0;
}
static void adapter_a(void *h) { ev(K_HA, (long long)(intptr_t)h, 0, 0); }
static void adapter_b(void *h) { ev(K_HB, (long long)(intptr_t)h, 0, 0); }
static const Ps1FnEntry r4_e[] = {{HA, (void (*)(void))adapter_a}, {HB, (void (*)(void))adapter_b}};
static const char *const r4_n[] = {"adapter_a", "adapter_b"};
static const Ps1FnTable r4_t = {r4_e, r4_n, 2, NULL, 0};
static void exercise(unsigned f08, unsigned f09, unsigned seed) {
    unsigned i;
    for (i = 0; i < NSLOT; i++) D_80103B04[i] = i == f09 ? HA : HB;
    for (i = 0; i < WIN; i++) expected[i] = (u8)(i * 29 + seed);
    expected[8] = (u8)f08;
    expected[9] = (u8)f09;
    memcpy(ps1ram + REC, expected, WIN);
    path = f08 <= 2 ? f08 : 1;
    if (path == 0) expected[0] |= 2;
    if (path == 2) memcpy(expected + 0x16, expected + 0xe, 2);
    step = 0;
    st16__func_801010D4(ps1ram + REC);
    FT_CHECK(step == (path == 1 ? 1u : 2u) && memcmp(ps1ram + REC, expected, WIN) == 0);
}
void functest_st16_func_801010D4(void) {
    u8 saved[WIN], savedt[4 * NSLOT];
    FtGenHook *oldhook = ft_gen_hook;
    unsigned v, cases = 0;
    memcpy(saved, ps1ram + REC, WIN);
    memcpy(savedt, D_80103B04, sizeof savedt);
    ft_gen_hook = ev;
    pc_r4_install(&r4_t);
    for (v = 0; v < 256; v++) {
        new08 = (v * 13) & 0xff;
        exercise(v, v % NSLOT, v); cases++;
        exercise(0, v % NSLOT, v * 5 + 2); cases++;
        exercise(2, (v * 3) % NSLOT, v * 7 + 3); cases++;
    }
    FT_CHECK(cases == 768);
    pc_r4_install(NULL);
    ft_gen_hook = oldhook;
    memcpy(ps1ram + REC, saved, WIN);
    memcpy(D_80103B04, savedt, sizeof savedt);
}
