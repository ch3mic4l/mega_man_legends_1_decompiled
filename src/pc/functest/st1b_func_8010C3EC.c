/* DATA-OK: synthetic record bytes and flag-table words; no game data.
 * PS1-layout: assembly model of st1b func_8010C3EC (FUNCTIONAL, src/ovl/st1b/text_8010A528.c), a three-step stage-change
 * script on f08. 0: Sce_flag_test(D_80113E5C[f03]); nonzero sets bit 0x40 of D_800B526D[0] and stores the reloaded f08 + 1.
 * 1: bit 0x08000000 of D_80098A58 clear: func_80017C30(0xA), func_8001D854(0x10), then f08 reloaded + 1. 2: the signed
 * halfword D_80098A72 and the byte D_80098788 both zero: the stage request (D_800C356C = 2, D_800C356E = 0x16, the four
 * halfwords and D_800C356D cleared, D_800C3570/71 = 0xFF, D_800C356F = 2 when f03 is 0, else 0), then func_800319F4(rec)
 * with every store already made. Other f08 values return untouched. The callees rewrite f08 to test the reloads. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "objhdr.h"
#include <stdint.h>
#include <string.h>
void st1b__func_8010C3EC(ObjHdr *h);
extern u32 D_80113E5C[];
extern u32 D_80098A58;
extern s16 D_80098A72;
extern u8 D_80098788;
extern u8 D_800B526D[];
extern s16 D_800C3560, D_800C3562, D_800C3564, D_800C356A;
extern s8 D_800C356C, D_800C356D;
extern u8 D_800C356E, D_800C356F, D_800C3570, D_800C3571;
#define REC 0x1e0000u
#define WIN 0x40u
#define FLAG 1000
#define FREE 1001
typedef struct { int kind; long long a; } Ev;
typedef struct { s16 h60, h62, h64, h6A; s8 b6C, b6D; u8 b6E, b6F, b70, b71, k26D; } Globals;
static Ev evs[4], got[4];
static int nev, ngot, ret;
static u8 expected[WIN], newf08;
static Globals want_at_free;
static void read_globals(Globals *g) {
    g->h60 = D_800C3560; g->h62 = D_800C3562; g->h64 = D_800C3564; g->h6A = D_800C356A;
    g->b6C = D_800C356C; g->b6D = D_800C356D; g->b6E = D_800C356E; g->b6F = D_800C356F;
    g->b70 = D_800C3570; g->b71 = D_800C3571; g->k26D = D_800B526D[0];
}
static void write_globals(const Globals *g) {
    D_800C3560 = g->h60; D_800C3562 = g->h62; D_800C3564 = g->h64; D_800C356A = g->h6A;
    D_800C356C = g->b6C; D_800C356D = g->b6D; D_800C356E = g->b6E; D_800C356F = g->b6F;
    D_800C3570 = g->b70; D_800C3571 = g->b71; D_800B526D[0] = g->k26D;
}
static int globals_eq(const Globals *x, const Globals *y) { /* member-wise: padding never compared */
    return x->h60 == y->h60 && x->h62 == y->h62 && x->h64 == y->h64 && x->h6A == y->h6A &&
           x->b6C == y->b6C && x->b6D == y->b6D && x->b6E == y->b6E && x->b6F == y->b6F &&
           x->b70 == y->b70 && x->b71 == y->b71 && x->k26D == y->k26D;
}
static void log_ev(int kind, long long a) {
    FT_CHECK(ngot < 4);
    if (ngot < 4) { got[ngot].kind = kind; got[ngot].a = a; ngot++; }
}
static s32 flag_hook(u32 n) {
    log_ev(FLAG, n);
    ps1ram[REC + 8] = newf08; /* the asm reloads f08 after the call */
    return ret;
}
static long long gen(int kind, long long a, long long b, long long c) {
    FT_CHECK(b == 0 && c == 0);
    log_ev(kind, a);
    if (kind == FTG_D854) ps1ram[REC + 8] = newf08;
    return 0;
}
static void free_hook(u8 *rec) {
    Globals g;
    log_ev(FREE, (long long)(intptr_t)rec);
    read_globals(&g);
    FT_CHECK(globals_eq(&g, &want_at_free));
    FT_CHECK(memcmp(ps1ram + REC, expected, WIN) == 0);
}
static void add(int kind, long long a) { evs[nev].kind = kind; evs[nev].a = a; nev++; }
void functest_st1b_func_8010C3EC(void) {
    static const u8 states[] = {0, 1, 2, 3, 0xFF};
    static const u8 f03s[] = {0, 1, 2, 5};
    static const u32 masks[] = {0, 0x08000000u, 0xF7FFFFFFu, 0xFFFFFFFFu};
    static const s16 a72s[] = {0, 1, (s16)0x8000, -1};
    static const u8 b788s[] = {0, 1, 0x80};
    static const s32 rets[] = {0, 1, -1, 0x100};
    FtFlagQuery *old_flag = ft_hook_Sce_flag_test;
    FtGenHook *old_gen = ft_gen_hook;
    FtFree *old_free = ft_hook_func_800319F4;
    int old_wrap = ft_st08_wrap;
    u32 tab[6];
    u32 s58 = D_80098A58;
    s16 s72 = D_80098A72;
    u8 s788 = D_80098788, saved[WIN];
    Globals sg;
    unsigned s, f, m, a, b, r, n, cases = 0;
    read_globals(&sg);
    memcpy(tab, D_80113E5C, sizeof tab);
    memcpy(saved, ps1ram + REC, WIN);
    for (n = 0; n < 6; n++) D_80113E5C[n] = 0x600 + n * 0x13;
    ft_hook_Sce_flag_test = flag_hook;
    ft_gen_hook = gen;
    ft_hook_func_800319F4 = free_hook;
    ft_st08_wrap = 1; /* routes func_8001D854 to ft_gen_hook as FTG_D854 */
    for (s = 0; s < sizeof states; s++)
        for (f = 0; f < sizeof f03s; f++)
            for (m = 0; m < 4; m++)
                for (a = 0; a < 4; a++)
                    for (b = 0; b < 3; b++)
                        for (r = 0; r < 4; r++) {
                            unsigned seed = ((s * 4 + f) * 4 + m) * 48 + a * 12 + b * 4 + r;
                            Globals g0, want;
                            for (n = 0; n < WIN; n++) expected[n] = (u8)(n * 29 + seed * 7 + 3);
                            expected[3] = f03s[f]; expected[8] = states[s];
                            newf08 = (u8)(seed * 13 + 0x41);
                            memcpy(ps1ram + REC, expected, WIN);
                            g0.h60 = (s16)(seed * 3 + 1); g0.h62 = (s16)(seed ^ 0x5A5A); g0.h64 = (s16)~seed; g0.h6A = (s16)(seed << 4);
                            g0.b6C = (s8)(seed + 9); g0.b6D = (s8)(seed | 1); g0.b6E = (u8)(seed >> 1); g0.b6F = (u8)(seed + 0x33);
                            g0.b70 = (u8)(seed & 0x7E); g0.b71 = (u8)(seed >> 2); g0.k26D = (u8)(seed * 5) & 0xBF;
                            if (seed & 1) g0.k26D |= 0x40;
                            write_globals(&g0);
                            D_80098A58 = masks[m]; D_80098A72 = a72s[a]; D_80098788 = b788s[b]; ret = rets[r];
                            want = g0; nev = ngot = 0;
                            switch (states[s]) { /* the model */
                            case 0:
                                add(FLAG, D_80113E5C[f03s[f]]);
                                expected[8] = newf08; /* the hook rewrote it */
                                if (ret != 0) { want.k26D |= 0x40; expected[8] = newf08 + 1; }
                                break;
                            case 1:
                                if (!(masks[m] & 0x08000000)) {
                                    add(FTG_17C30, 0xA); add(FTG_D854, 0x10);
                                    expected[8] = newf08 + 1;
                                }
                                break;
                            case 2:
                                if (a72s[a] == 0 && b788s[b] == 0) {
                                    want.b6C = 2; want.b6E = 0x16;
                                    want.h60 = want.h62 = want.h64 = want.h6A = 0; want.b6D = 0;
                                    want.b70 = want.b71 = 0xFF; want.b6F = f03s[f] == 0 ? 2 : 0;
                                    add(FREE, (long long)(intptr_t)(ps1ram + REC));
                                }
                                break;
                            }
                            want_at_free = want;
                            st1b__func_8010C3EC((ObjHdr *)(ps1ram + REC));
                            FT_CHECK(ngot == nev);
                            for (n = 0; n < (unsigned)nev && n < (unsigned)ngot; n++)
                                FT_CHECK(got[n].kind == evs[n].kind && got[n].a == evs[n].a);
                            FT_CHECK(memcmp(ps1ram + REC, expected, WIN) == 0);
                            read_globals(&g0);
                            FT_CHECK(globals_eq(&g0, &want));
                            cases++;
                        }
    FT_CHECK(cases == 5 * 4 * 4 * 4 * 3 * 4);
    ft_hook_Sce_flag_test = old_flag; ft_gen_hook = old_gen; ft_hook_func_800319F4 = old_free; ft_st08_wrap = old_wrap;
    D_80098A58 = s58; D_80098A72 = s72; D_80098788 = s788;
    write_globals(&sg);
    memcpy(D_80113E5C, tab, sizeof tab);
    memcpy(ps1ram + REC, saved, WIN);
}
