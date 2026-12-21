/* DATA-OK: synthetic bytes only. PS1-layout parent and allocated child in one window.
 * Assembly model of st08 Stg_award_a_part_spawn (MATCHING, src/ovl/st08/awards_and_trials.c). Calls in order: Pool_take_classE0_object (allocator), on NULL return; else child: f00 read, f03 = 2, f00, f02,
 * the 8 bytes at +0x38 (both words read before either store), then +0x3A reread from the parent minus 0x50, f09 = f0B = 0,
 * +0x44 = parent's PS1 address; Table_lookup_entry_stage(child, child+3); parent f03 = 1; Table_lookup_entry_stage(parent, parent+3); parent
 * matrix at +0x18 = identity, RotMatrixY((s8)f0F << 6, parent+0x18) with f0F read after the second call; parent f09 = 0.
 * Each hook checks the whole window, then perturbs it (every read after a call is a reload). Child below, above, at parent-4 (its
 * +0x38 copy lands on parent +0x34..0x3B: both words read first, +0x3A reread after) and aliasing the parent; f0F over all 256 values. Hand mutant killed and reverted: st08 drop
 * of the final `f09 = 0`. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include <stdint.h>
#include <string.h>
void st08__Stg_award_a_part_spawn(StgRec *);
#define BASE 0x140000u
#define WIN 0x800u
#define PAR 0x200u
static u8 expected[WIN];
static unsigned calls, seed, child_off;
static int have_child;
static u8 f0f;
static void put16(unsigned off, u16 v) { memcpy(expected + off, &v, 2); }
static void put32(unsigned off, u32 v) { memcpy(expected + off, &v, 4); }
static u16 get16(unsigned off) { u16 v; memcpy(&v, expected + off, 2); return v; }
static void perturb(void) {
    unsigned i;
    for (i = 0; i < WIN; i++) expected[i] ^= (u8)(i * 23 + seed * 11 + calls * 5 + 1);
    memcpy(ps1ram + BASE, expected, WIN);
}
static void check(void) { FT_CHECK(memcmp(ps1ram + BASE, expected, WIN) == 0); }
static u8 *allocate(void) {
    unsigned c = child_off;
    u8 f00, w[8];
    FT_CHECK(calls == 0); check();
    calls++; perturb();
    if (!have_child) return NULL;
    /* the stores before Table_lookup_entry_stage(child): the asm's order, so an aliased child sees its own stores */
    f00 = expected[PAR + 0];
    expected[c + 3] = 2; expected[c + 0] = f00; expected[c + 2] = expected[PAR + 2];
    memcpy(w, expected + PAR + 0x38, 8); memcpy(expected + c + 0x38, w, 8);
    { u16 y = get16(PAR + 0x3A);
      expected[c + 9] = 0; expected[c + 0xB] = 0; put32(c + 0x44, PS1_A(ps1ram + BASE + PAR)); put16(c + 0x3A, (u16)(y - 0x50)); }
    return ps1ram + BASE + c;
}
static long long hook(int kind, long long a, long long b, long long c) {
    unsigned o = calls == 1 ? child_off : PAR;
    FT_CHECK(kind == FTG_F9C4 && c == 0 && (calls == 1 || calls == 2));
    FT_CHECK((u8 *)(intptr_t)a == ps1ram + BASE + o && (u8 *)(intptr_t)b == ps1ram + BASE + o + 3);
    check(); calls++; perturb();
    if (calls == 2) { expected[PAR + 3] = 1; return 0; }
    /* after the second call: f0F reread, the identity matrix stored */
    expected[PAR + 0xF] = ps1ram[BASE + PAR + 0xF] = f0f;
    put32(PAR + 0x18, 0x1000); put32(PAR + 0x1C, 0); put32(PAR + 0x20, 0x1000); put32(PAR + 0x24, 0);
    put32(PAR + 0x28, 0x1000); put32(PAR + 0x2C, 0); put32(PAR + 0x30, 0); put32(PAR + 0x34, 0);
    return 0;
}
static MATRIX *rot_y(s32 r, MATRIX *m) {
    FT_CHECK(calls == 3 && r == (s32)(s8)f0f * 64 && (u8 *)m == ps1ram + BASE + PAR + 0x18);
    check(); calls++; perturb();
    expected[PAR + 9] = 0;
    return m;
}
void functest_st08_Stg_award_a_part_spawn(void) {
    static const unsigned offs[5] = {0, 0x500, 0x40, PAR - 4, PAR};
    static u8 saved[WIN];
    FtGenHook *old = ft_gen_hook; FtAlloc *oldalloc = ft_hook_Pool_take_classE0_object; FtRotY *oldrot = ft_hook_RotMatrixY;
    unsigned mode, f, i;
    memcpy(saved, ps1ram + BASE, WIN);
    ft_gen_hook = hook; ft_hook_Pool_take_classE0_object = allocate; ft_hook_RotMatrixY = rot_y;
    for (mode = 0; mode < 5; mode++) for (f = 0; f < 256; f += mode == 0 ? 51 : 1) {
        seed = mode * 300 + f; f0f = (u8)f; have_child = mode != 0; child_off = offs[mode];
        for (i = 0; i < WIN; i++) expected[i] = (u8)(i * 37 + seed * 13 + (i >> 3));
        memcpy(ps1ram + BASE, expected, WIN); calls = 0;
        st08__Stg_award_a_part_spawn((StgRec *)(ps1ram + BASE + PAR));
        FT_CHECK(calls == (have_child ? 4u : 1u)); check();
    }
    ft_gen_hook = old; ft_hook_Pool_take_classE0_object = oldalloc; ft_hook_RotMatrixY = oldrot; memcpy(ps1ram + BASE, saved, WIN);
}
