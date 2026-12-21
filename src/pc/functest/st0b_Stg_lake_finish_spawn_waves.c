/* DATA-OK: synthetic records, flag words and event ids read by hand from the asm. */
/* Test of st0b `Stg_lake_finish_spawn_waves` (src/ovl/st0b/lake_encounter.c, MATCHING; PC symbol st0b__Stg_lake_finish_spawn_waves), written for
 * m7-mainname15fix r1: it drives every state of the switch, whose `(u8)` casts on the state and fBD stores were dropped in
 * 5337884d39. Per state (pl the player):
 *   0: D_800C1B6C > 0 (st0b Stg_health_bar_lock_if_alive, real: it also stores 0xFFFF at D_800C1C84): fBD |= 0x40, Moji_start_stage_message(0, 2), f1C = 0,
 *      state 1; else f09 = 5, state 0;
 *   1: mask 0x08000000 of D_80098A58 clear: Sound_queue_command(0x101, 0, 0), state 2;   2: Sound_request_mix_fade(0x10), Fade_start_task(0xA), state 3;
 *   3: Fade_timer and D_80098788 both 0: Hud_row5_clear() (real: Hud_row5_mode[0] = 0), state 4;
 *   4: Actor_end_check(pl) not 0: pl kind = 3, pl f09 = 0, state 5;
 *   5: pl f76, f449, the halfwords +0x44/+0x46/+0x48 = 0, pl f00 &= 0xFC, Sce_flag_set(0x1B), f08 = 2, f09 = 0, state 0;
 *   any other state: nothing. The state 0xFF checks the wrap of the u8 state: no case reaches it.
 * The main callees go through the generic recording hook (wraps.h, ft_gen_hook; ft_st08_wrap opts into FTG_D854). */
#include "functest.h"
#include "runtime.h"
#include "wraps.h"
#include "ovl/stgrec.h"
#include "plwork.h"
#include <stdint.h>
#include <string.h>

void st0b__Stg_lake_finish_spawn_waves(StgRec *rec);
extern u8 Player_work[];
extern s16 D_800C1B6C;
extern u8 D_800C1C84[];
extern u32 D_80098A58;
extern s16 Fade_timer;
extern u8 D_80098788;
extern s32 Hud_row5_mode[];

#define REC 0x001F0000u
#define REC_LEN 0x100u

typedef struct { int kind; long long a, b, c; } Ev;
static Ev g_ev[8];
static unsigned g_nev;
static long long g_ret42238;

static u32 rd32(const u8 *p) { u32 v; memcpy(&v, p, 4); return v; }
static void wr32(u8 *p, u32 v) { memcpy(p, &v, 4); }

static long long fake_gen(int kind, long long a, long long b, long long c) {
    if (g_nev < 8) { g_ev[g_nev].kind = kind; g_ev[g_nev].a = a; g_ev[g_nev].b = b; g_ev[g_nev].c = c; }
    g_nev++;
    return kind == FTG_42238 ? g_ret42238 : 0;
}

static int ev_is(unsigned i, int kind, long long a, long long b, long long c) {
    return i < g_nev && g_ev[i].kind == kind && g_ev[i].a == a && g_ev[i].b == b && g_ev[i].c == c;
}

void functest_st0b_Stg_lake_finish_spawn_waves(void) {
    static const u8 states[] = {0, 1, 2, 3, 4, 5, 6, 0x7F, 0xFF};
    u8 rec_saved[REC_LEN], pl_saved[sizeof(PL_WORK)];
    s16 b6c_saved = D_800C1B6C, a72_saved = Fade_timer;
    u32 c84_saved = rd32(D_800C1C84), a58_saved = D_80098A58;
    u8 r788_saved = D_80098788;
    s32 be2c_saved = Hud_row5_mode[0];
    int st08_saved = ft_st08_wrap;
    unsigned si, v;
    memcpy(rec_saved, ps1ram + REC, REC_LEN);
    memcpy(pl_saved, Player_work, sizeof(pl_saved));
    ft_gen_hook = fake_gen;
    ft_st08_wrap = 1;
    for (si = 0; si < sizeof(states); si++) for (v = 0; v < 4; v++) {
        StgRec *rec = (StgRec *)(ps1ram + REC);
        PL_WORK *pl = (PL_WORK *)Player_work;
        u8 exp[REC_LEN], pexp[sizeof(PL_WORK)];
        u8 st = states[si];
        unsigned n, nev = 0;
        int pass;
        for (n = 0; n < REC_LEN; n++) ps1ram[REC + n] = (u8)(n * 11 + si + v);
        for (n = 0; n < sizeof(PL_WORK); n++) Player_work[n] = (u8)(n * 5 + v + 0x81); /* PS1-layout: a fill pattern over the whole player record */
        rec->state = st;
        pl->fBD = (u8)(v < 2 ? 0x81 : 0x00); /* masks 0x40 and 0x20 clear, so a wrong OR shows */
        /* v picks the condition: 0 and 2 take the case's "go" arm, 1 and 3 its "stay" arm */
        pass = (v & 1) == 0;
        D_800C1B6C = (s16)(pass ? (v ? 0x7FFF : 1) : (v == 1 ? 0 : -1));
        wr32(D_800C1C84, 0x12345678u);
        D_80098A58 = pass ? (v ? 0xF7FFFFFFu : 0) : (v == 1 ? 0x08000000u : 0xFFFFFFFFu);
        Fade_timer = (s16)(pass ? 0 : (v == 1 ? 1 : 0));
        D_80098788 = (u8)(pass ? 0 : (v == 1 ? 0 : 0x80));
        Hud_row5_mode[0] = 0x55AA;
        g_ret42238 = pass ? (v ? -1 : 1) : 0;
        memcpy(exp, ps1ram + REC, REC_LEN);
        memcpy(pexp, Player_work, sizeof(PL_WORK));
        g_nev = 0;
        st0b__Stg_lake_finish_spawn_waves(rec);
        switch (st) {
        case 0:
            if (pass) {
                pexp[0xBD] |= 0x40; /* PS1-layout: fBD */
                memset(exp + 0x1C, 0, 4); exp[0x0A] = 1; /* PS1-layout: f1C, state */
                FT_CHECK(ev_is(0, FTG_53A08, 0, 2, 0) && g_nev == 1);
                FT_CHECK(rd32(D_800C1C84) == 0x1234FFFFu); /* the low halfword (little-endian) */
            } else {
                exp[0x09] = 5; exp[0x0A] = 0;
                FT_CHECK(g_nev == 0 && rd32(D_800C1C84) == 0x12345678u);
            }
            break;
        case 1:
            if (pass) { exp[0x0A] = 2; FT_CHECK(ev_is(0, FTG_A008, 0x101, 0, 0)); nev = 1; }
            FT_CHECK(g_nev == nev);
            break;
        case 2:
            exp[0x0A] = 3;
            FT_CHECK(ev_is(0, FTG_D854, 0x10, 0, 0) && ev_is(1, FTG_17C30, 0xA, 0, 0) && g_nev == 2);
            break;
        case 3:
            if (pass) { exp[0x0A] = 4; FT_CHECK(Hud_row5_mode[0] == 0); }
            else FT_CHECK(Hud_row5_mode[0] == 0x55AA);
            FT_CHECK(g_nev == 0);
            break;
        case 4:
            FT_CHECK(ev_is(0, FTG_42238, (long long)(intptr_t)pl, 0, 0) && g_nev == 1);
            if (pass) { exp[0x0A] = 5; pexp[0x08] = 3; pexp[0x09] = 0; } /* PS1-layout: pl kind, f09 */
            break;
        case 5:
            pexp[0x76] = 0; pexp[0x449] = 0;               /* PS1-layout: f76, f449 */
            memset(pexp + 0x44, 0, 6);                     /* PS1-layout: the halfwords +0x44, +0x46, +0x48 */
            pexp[0x00] &= 0xFC;
            exp[0x08] = 2; exp[0x09] = 0; exp[0x0A] = 0;   /* PS1-layout: f08, f09, state */
            FT_CHECK(ev_is(0, FTG_DA8C, 0x1B, 0, 0) && g_nev == 1);
            break;
        default:
            FT_CHECK(g_nev == 0);
            break;
        }
        FT_CHECK(memcmp(ps1ram + REC, exp, REC_LEN) == 0);
        FT_CHECK(memcmp(Player_work, pexp, sizeof(PL_WORK)) == 0);
    }
    ft_gen_hook = NULL;
    ft_st08_wrap = st08_saved;
    memcpy(ps1ram + REC, rec_saved, REC_LEN);
    memcpy(Player_work, pl_saved, sizeof(pl_saved));
    D_800C1B6C = b6c_saved; wr32(D_800C1C84, c84_saved); D_80098A58 = a58_saved;
    Fade_timer = a72_saved; D_80098788 = r788_saved; Hud_row5_mode[0] = be2c_saved;
}
