/* DATA-OK: synthetic fixture; offsets, constants and call order transcribed from the PS1 asm (st03 Stg_forest_script_turn_on_cue.s, 356 B).
 * The six-step script on scene flag 0x609: the state byte +0xA selects (jump table, 6 entries; 6 and up do nothing); state 0
 * steps to 1 and falls through. Steps 1, 3, 4 call Sce_flag_test(0x609) and, when it is nonzero, Sce_flag_clear(0x609); the state
 * byte is read again AFTER that call (lbu 0xA) and stored +1. Step 1 also sets fAC = 0x14 and the halfword +0x34C (sub +4) = 0x46,
 * step 3 fAC = 0x11 and f56 = 0x800, step 4 fAC = 1. Step 2 tests the signed byte fA7 < 0 (fAC = 0x15). Step 5 calls
 * Bearing_step_yaw(rec + 0x14, St03_forest_script_turn_target, (s16)f56, 0x40), re-reads f56 after it, stores (f56 + r) & 0xFFF, and only when the low
 * halfword of r is zero (sll 16; bnez) calls Sce_flag_set(0x607) and, re-reading the state, sets fAC = 0x11 and state + 1.
 * The doubles log their arguments and change the state byte / f56, so the re-reads and the call order are observable. */
#include "functest.h"
#include "wraps.h"
#include "ovl/stgrec.h"
#include "memmap.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>

void st03__Stg_forest_script_turn_on_cue(StgRec *rec);

#define REC 0x1E0000u
#define WIN 0x400u
#define TGT 0x11709Cu /* St03_forest_script_turn_target */
typedef struct { u32 kind, a, b, c, d; } Ev;
typedef struct { unsigned n; Ev e[4]; } Log;
static u8 win_init[WIN], win_model[WIN], saved[PS1_RAM_SIZE];
static Log actual, expected;
static s32 flag_ret, turn_ret;

static void put(Log *l, u32 kind, u32 a, u32 b, u32 c, u32 d) {
    if (l->n < 4) { Ev *e = &l->e[l->n]; e->kind = kind; e->a = a; e->b = b; e->c = c; e->d = d; }
    ++l->n;
}
static s32 flag_double(u32 n) { put(&actual, 1, n, 0, 0, 0); return flag_ret; }
static s32 turn_double(SVECTOR *a, SVECTOR *b, s16 base, s32 lim) {
    put(&actual, 5, (u32)((u8 *)a - ps1ram), (u32)((u8 *)b - ps1ram), (u32)(s32)base, (u32)lim);
    ps1ram[REC + 0x56] += 0x11; /* PS1-layout: f56 changes under the call */
    return turn_ret;
}
static long long gen(int kind, long long a, long long b, long long c) {
    (void)b; (void)c;
    if (kind == FTG_DCD0) { put(&actual, 2, (u32)a, 0, 0, 0); ps1ram[REC + 0xA] += 0x20; }
    else if (kind == FTG_DA8C) { put(&actual, 3, (u32)a, 0, 0, 0); ps1ram[REC + 0xA] += 0x40; }
    else put(&actual, 99, (u32)kind, 0, 0, 0);
    return 0;
}

#define M8(o) win_model[(o)]
static void m16(u32 o, u16 v) { memcpy(win_model + o, &v, 2); }
static u16 g16(u32 o) { u16 v; memcpy(&v, win_model + o, 2); return v; }
/* The asm, step by step. flaw 1: no re-read of the state after Sce_flag_clear; flaw 2: the step-5 test on the whole r. */
static void model(unsigned flaw) {
    u8 st = M8(0xA), v;
    if (st >= 6) return;
    switch (st) {
    case 0:
        M8(0xA) = st = (u8)(st + 1);
        /* fall through */
    case 1:
    case 3:
    case 4:
        put(&expected, 1, 0x609, 0, 0, 0);
        if (flag_ret == 0) return;
        v = M8(0xA);
        put(&expected, 2, 0x609, 0, 0, 0);
        M8(0xA) += 0x20;
        if (flaw != 1) v = M8(0xA);
        if (st == 1) { M8(0xAC) = 0x14; M8(0xA) = (u8)(v + 1); m16(0x34C, 0x46); }
        else if (st == 3) { M8(0xAC) = 0x11; m16(0x56, 0x800); M8(0xA) = (u8)(v + 1); }
        else { M8(0xAC) = 1; M8(0xA) = (u8)(v + 1); }
        return;
    case 2:
        if ((s8)M8(0xA7) >= 0) return;
        M8(0xAC) = 0x15; M8(0xA) = (u8)(M8(0xA) + 1);
        return;
    case 5:
        put(&expected, 5, REC + 0x14, TGT, (u32)(s32)(s16)g16(0x56), 0x40);
        M8(0x56) += 0x11;
        m16(0x56, (u16)((g16(0x56) + (u32)turn_ret) & 0xFFF));
        if (flaw == 2 ? turn_ret != 0 : (turn_ret & 0xFFFF) != 0) return;
        put(&expected, 3, 0x607, 0, 0, 0);
        M8(0xA) += 0x40;
        M8(0xAC) = 0x11; M8(0xA) = (u8)(M8(0xA) + 1);
        return;
    }
}
void functest_st03_Stg_forest_script_turn_on_cue(void) {
    static const s32 turns[] = {0, 1, 0x10000, -1, 0x7FF};
    static const u8 a7s[] = {0, 0xFF, 0x7F, 0x80};
    unsigned st, fl, a7, t, f, flaw, kills[3] = {0}, cases = 0;
    FtGenHook *old_gen = ft_gen_hook;
    memcpy(saved, ps1ram, sizeof saved);
    ft_hook_Sce_flag_test = flag_double; ft_hook_Bearing_step_yaw = turn_double; ft_gen_hook = gen;
    for (st = 0; st < 8; ++st) for (fl = 0; fl < 2; ++fl) for (a7 = 0; a7 < 4; ++a7)
    for (t = 0; t < 5; ++t) for (f = 0; f < 2; ++f) {
        unsigned i;
        for (i = 0; i < WIN; ++i) win_init[i] = (u8)(0x5B + i * 7);
        win_init[0xA] = (u8)st;
        win_init[0xA7] = a7s[a7];
        win_init[0x56] = f ? 0xF8 : 0x02; win_init[0x57] = f ? 0x0F : 0x80;
        flag_ret = fl ? 0x100 : 0; turn_ret = turns[t];
        memcpy(ps1ram + REC, win_init, WIN);
        memset(&actual, 0, sizeof actual); memset(&expected, 0, sizeof expected);
        memcpy(win_model, win_init, WIN); model(0);
        st03__Stg_forest_script_turn_on_cue((StgRec *)(ps1ram + REC));
        FT_CHECK(memcmp(&actual, &expected, sizeof actual) == 0);
        FT_CHECK(memcmp(ps1ram + REC, win_model, WIN) == 0);
        for (flaw = 1; flaw <= 2; ++flaw) {
            Log keep = expected;
            memset(&expected, 0, sizeof expected); memcpy(win_model, win_init, WIN); model(flaw);
            if (memcmp(&actual, &expected, sizeof actual) || memcmp(ps1ram + REC, win_model, WIN)) ++kills[flaw];
            expected = keep;
        }
        ++cases;
    }
    FT_CHECK(cases == 640 && kills[1] > 0 && kills[2] > 0);
    ft_hook_Sce_flag_test = NULL; ft_hook_Bearing_step_yaw = NULL; ft_gen_hook = old_gen;
    FT_CHECK(memcmp(ps1ram, saved, REC) == 0 && memcmp(ps1ram + REC + WIN, saved + REC + WIN, PS1_RAM_SIZE - REC - WIN) == 0);
    memcpy(ps1ram, saved, sizeof saved);
}
