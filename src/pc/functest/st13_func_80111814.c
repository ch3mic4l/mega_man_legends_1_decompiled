/* DATA-OK: synthetic record, dispatch addresses, scratchpad. PS1-layout.
 * ASM copies eight position/rotation and sixteen fixed-point bytes, saves
 * animation, calls rand, then a table handler; animation restart/step,
 * scratch+13C, 346C, optional C8CC and effect, and damage clear follow.
 * Scripted callbacks expose every reload and all branch combinations. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "ps1ptr.h"
#include "r4.h"
#include <stdint.h>
#include <string.h>
void st13__func_80111814(ObjHdr *);
extern u32 D_801185D0[];
#define BASE 0x140000u
#define WIN 0x580u
#define HBASE ((1u << 31) | 0x41000u)
enum { P_RAND, P_HANDLER, P_ANIM, P_MOVE, P_C8, P_EFFECT, P_DONE };
static u8 expected[WIN], scratch[PS1_SCRATCH_SIZE];
static unsigned pending, target, seed, alter_tail;
static u8 next_ad, next_ac, next_flags;
static u16 next_group;
static u32 random_value;
static void put16(unsigned off, u16 v) { memcpy(expected + off, &v, 2); }
static void put32(unsigned off, u32 v) { memcpy(expected + off, &v, 4); }
static u16 get16(unsigned off) { u16 v; memcpy(&v, expected + off, 2); return v; }
static void perturb(void) {
    unsigned i;
    for (i = 0; i < WIN; i++) expected[i] ^= (u8)(i * 19 + seed * 7 + pending);
    memcpy(ps1ram + BASE, expected, WIN);
}
static void finish(void) { pending = P_DONE; put32(0x4F4, 0); }
static void tail(void) {
    if ((expected[0] & 1) && (get16(0x4E0) & 8)) {
        memcpy(expected + 0x4EC, expected + 0x180, 8); pending = P_EFFECT;
    } else finish();
}
static void snapshot(void) {
    FT_CHECK(memcmp(ps1ram + BASE, expected, WIN) == 0);
    FT_CHECK(memcmp(g_scratch, scratch, sizeof scratch) == 0);
}
static long long hook(int kind, long long a, long long b, long long c) {
    snapshot();
    if (pending == P_RAND) {
        FT_CHECK(kind == FTG_RAND && a == 0 && b == 0 && c == 0);
        perturb(); expected[8] = ps1ram[BASE + 8] = (u8)target;
        put16(0x4E2, (u16)random_value); pending = P_HANDLER; return (s32)random_value;
    }
    FT_CHECK((u8 *)(intptr_t)a == ps1ram + BASE);
    if (pending == P_ANIM) {
        FT_CHECK(kind == (next_ad == next_ac ? FTG_2538 : FTG_2304));
        FT_CHECK(b == (next_ad == next_ac ? 0 : next_ac) && c == 0);
        perturb(); memcpy(scratch + 0x13C, expected + 0x518, 2); pending = P_MOVE; return 0;
    }
    if (pending == P_MOVE) {
        FT_CHECK(kind == FTG_346C && b == 0 && c == 0);
        perturb(); expected[0] = ps1ram[BASE] = next_flags;
        put16(0x4E0, next_group); memcpy(ps1ram + BASE + 0x4E0, expected + 0x4E0, 2);
        if (next_flags & 2) pending = P_C8; else tail();
        return 0;
    }
    FT_CHECK(pending == P_C8 && kind == FTG_C8CC && b == 0x80 && c == 0x200);
    perturb();
    if (alter_tail) {
        expected[0] ^= 1; put16(0x4E0, (u16)(get16(0x4E0) ^ 8));
        ps1ram[BASE] = expected[0]; memcpy(ps1ram + BASE + 0x4E0, expected + 0x4E0, 2);
    }
    tail(); return 0;
}
static void handler(StgRec *p, unsigned slot) {
    snapshot(); FT_CHECK(pending == P_HANDLER && p == (StgRec *)(ps1ram + BASE) && slot == target);
    perturb(); expected[0xAD] = ps1ram[BASE + 0xAD] = next_ad; expected[0xAC] = ps1ram[BASE + 0xAC] = next_ac;
    pending = P_ANIM;
}
static void h0(StgRec *p) { handler(p, 0); }
static void h1(StgRec *p) { handler(p, 1); }
static void h2(StgRec *p) { handler(p, 2); }
static s32 effect(u8 *a, s32 b, s32 c, s32 d, s32 e, u8 *f, s32 g, s32 h, s32 i) {
    snapshot();
    FT_CHECK(pending == P_EFFECT && a == ps1ram + BASE + 0x4EC && b == 0x50 && c == 0 && d == 0x8000);
    FT_CHECK(e == expected[1] && f == ps1ram + BASE + 0x4F4 && (u32)g == (get16(0x4E8) | 0x05880000u) && h == 0x800000 && i == 0);
    perturb(); finish(); return -1;
}
void functest_st13_func_80111814(void) {
    static const Ps1FnEntry entries[] = {{HBASE, (void (*)(void))h0}, {HBASE + 4, (void (*)(void))h1}, {HBASE + 8, (void (*)(void))h2}};
    static const char *const names[] = {"solsw119_h0", "solsw119_h1", "solsw119_h2"};
    static const Ps1FnTable table = {entries, names, 3, NULL, 0};
    static const u8 bytes[] = {0, 1, 0x7F, 0x80, 0xFF};
    static const u8 flags[] = {0, 1, 2, 3, 0x80, 0xFF};
    static const u16 groups[] = {0, 8, 0xFFF7, 0xFFFF};
    static const u32 randoms[] = {0, 0xFFFF, 0x12345678, 0xFFFF8000u};
    u8 saved[WIN], saved_scratch[PS1_SCRATCH_SIZE]; u32 saved_table[3];
    FtGenHook *old = ft_gen_hook; FtEffect41BC *oldfx = ft_hook_func_800341BC;
    unsigned s, a, b, f, g, r, m, i;
    memcpy(saved, ps1ram + BASE, WIN); memcpy(saved_scratch, g_scratch, sizeof saved_scratch); memcpy(saved_table, D_801185D0, sizeof saved_table);
    for (i = 0; i < 3; i++) D_801185D0[i] = HBASE + i * 4;
    pc_r4_install(&table); ft_gen_hook = hook; ft_hook_func_800341BC = effect;
    for (s = 0; s < 3; s++) for (a = 0; a < 5; a++) for (b = 0; b < 5; b++) for (f = 0; f < 6; f++)
    for (g = 0; g < 4; g++) for (r = 0; r < 4; r++) for (m = 0; m < 2; m++) {
        seed = s + a + b + f + g + r + m; target = s; next_ad = bytes[a]; next_ac = bytes[b];
        next_flags = flags[f]; next_group = groups[g]; random_value = randoms[r]; alter_tail = m;
        for (i = 0; i < WIN; i++) expected[i] = (u8)(i * 37 + seed * 13 + (i >> 4));
        for (i = 0; i < sizeof scratch; i++) scratch[i] = (u8)(i * 29 + seed);
        expected[8] = (u8)((s + 1) % 3); memcpy(ps1ram + BASE, expected, WIN); memcpy(g_scratch, scratch, sizeof scratch);
        expected[0xAD] = expected[0xAC]; memcpy(expected + 0x2C, expected + 0x14, 8);
        memcpy(expected + 0x34, expected + 0x1C, 16); memcpy(expected + 0x5C, expected + 0x54, 8); put16(0x15E, 0x4210);
        pending = P_RAND; st13__func_80111814((ObjHdr *)(ps1ram + BASE));
        FT_CHECK(pending == P_DONE); snapshot();
        for (i = 0; i < 3; i++) FT_CHECK(D_801185D0[i] == HBASE + i * 4);
    }
    pc_r4_install(NULL); ft_gen_hook = old; ft_hook_func_800341BC = oldfx;
    memcpy(ps1ram + BASE, saved, WIN); memcpy(g_scratch, saved_scratch, sizeof saved_scratch); memcpy(D_801185D0, saved_table, sizeof saved_table);
}
