/* DATA-OK: synthetic actor images, kind table and callee results. m7-d16sweep5 r1: st0c Stg_actor_shadow_take_hit (the same handler as st10 Stg_actor_shadow_take_hit; this test is a copy of st10_Stg_actor_shadow_take_hit.c),
 * the damage handler, with its two D16 sites (the halfword +0xA = 0 over state and f0B, now STG_SET_BYTE_PAIR).
 * ASM: amount = the low 24 bits of the word +0x35C; zero: return 1. Without mask 0x38000000: sound 0xA3. With it:
 * fB2 = f6E, f6E -= amount; when (s16)f6E <= 0: fB2 = f6E = -1, sub flags &= 0xFFF3, amount = byte 0x19 of the kind's
 * record (D_80098844's table at f02), up to four kind-1 effects from Pool_take_small_effect (fields from f180[St0c_hopper_burst_points[i]],
 * the y less i * 0xC), f09 = 3 and the first site. Then with sub flag 8: +0x352 += amount and, on word mask
 * 0x20000000 or (s16)+0x352 >= the limit, sound 0xA2, f56 = Bearing_turn_quadrant(&pos, +0x364, f56, 0) + 0x800, f09 = 1
 * (high half set) or 2, +0x352 = 0; then the second site. Without flag 8: sound 0xA0. Then f15E = 0x7FFF. Returns 1.
 * The test plans every call with the whole record image (+0..+0x37F) at that call, and compares the record, the four
 * effect records and the return with a model. Negative controls: models that clear only the state byte, only f0B,
 * or also +0x8/+0x9 (a word store) must each differ from the C's image where a site ran (each counted).
 * Saved and put back: the record and effect windows, the kind table area, St0c_hopper_burst_points and D_80098844. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>

s32 st0c__Stg_actor_shadow_take_hit(StgRec *);
extern u8 St0c_hopper_burst_points[4];
extern u32 D_80098844;

#define SH_REC 0x140000u
#define SH_WIN 0x380u
#define SH_TAB 0x141000u  /* the per-kind table: 8 words */
#define SH_KIND 0x141100u /* the kind's record: byte 0x19 is the limit */
#define SH_FX 0x142000u
#define SH_FXSZ 0x48u
#define SH_TURN 1
#define SH_SOUND 2
#define SH_ALLOC 3

static u8 sh_want[SH_WIN], sh_fxwant[4 * SH_FXSZ];
static struct { int kind; s32 a, b, c; u8 img[SH_WIN]; } sh_ev[12];
static unsigned sh_planned, sh_seen, sh_allocs, sh_give;
static s32 sh_turn;

static u16 g16(const u8 *p, unsigned o) { u16 v; memcpy(&v, p + o, 2); return v; }
static void p16(u8 *p, unsigned o, u16 v) { memcpy(p + o, &v, 2); }
static void p32(u8 *p, unsigned o, u32 v) { memcpy(p + o, &v, 4); }

static void sh_plan(int kind, s32 a, s32 b, s32 c) {
    unsigned n = sh_planned++;
    FT_CHECK(n < 12);
    if (n >= 12) return;
    sh_ev[n].kind = kind; sh_ev[n].a = a; sh_ev[n].b = b; sh_ev[n].c = c;
    memcpy(sh_ev[n].img, sh_want, SH_WIN);
}
static void sh_see(int kind, s32 a, s32 b, s32 c) {
    unsigned n = sh_seen++;
    FT_CHECK(n < sh_planned);
    if (n >= sh_planned) return;
    FT_CHECK(kind == sh_ev[n].kind && a == sh_ev[n].a && b == sh_ev[n].b && c == sh_ev[n].c);
    FT_CHECK(memcmp(ps1ram + SH_REC, sh_ev[n].img, SH_WIN) == 0);
}
static s32 sh_rel(const void *p) { return (s32)((const u8 *)p - (ps1ram + SH_REC)); }
static s32 sh_turn_hook(void *pos, u8 *sub, s16 angle, s32 flag) {
    sh_see(SH_TURN, sh_rel(pos), sh_rel(sub), (s32)angle * 4 + flag);
    return sh_turn;
}
static void sh_sound_hook(s16 id, void *pos) { sh_see(SH_SOUND, id, sh_rel(pos), 0); }
static long long sh_pool(int kind, long long a, long long b, long long c) {
    unsigned n = sh_allocs++;
    (void)a; (void)b; (void)c;
    FT_CHECK(kind == FTG_31618);
    sh_see(SH_ALLOC, (s32)n, 0, 0);
    return n < sh_give ? (long long)(intptr_t)(ps1ram + SH_FX + n * SH_FXSZ) : 0;
}

/* returns whether a site ran */
static int sh_model(u32 w35C, u8 limit) {
    s32 amount = (s32)(w35C & ((1u << 24) - 1));
    int site = 0;
    unsigned i;
    if (amount == 0) return 0;
    if (!(w35C & 0x38000000)) {
        sh_plan(SH_SOUND, 0xA3, 0x14, 0);
        return 0;
    }
    p16(sh_want, 0xB2, g16(sh_want, 0x6E));
    p16(sh_want, 0x6E, (u16)(g16(sh_want, 0x6E) - amount));
    if ((s16)g16(sh_want, 0x6E) <= 0) {
        p16(sh_want, 0xB2, 0xFFFF); p16(sh_want, 0x6E, 0xFFFF);
        p16(sh_want, 0x348, (u16)(g16(sh_want, 0x348) & 0xFFF3));
        amount = limit;
        for (i = 0; i < 4; i++) {
            u8 *fx;
            unsigned idx = St0c_hopper_burst_points[i];
            sh_plan(SH_ALLOC, (s32)i, 0, 0);
            if (i >= sh_give) break;
            fx = sh_fxwant + i * SH_FXSZ;
            fx[0] = 1; fx[2] = 0x83; fx[3] = 3; /* PS1-layout: the effect record's kind, f2, f3 */
            p16(fx, 0x1C, g16(sh_want, 0x180 + idx * 8));
            p16(fx, 0x1E, (u16)(g16(sh_want, 0x182 + idx * 8) - i * 0xC));
            p16(fx, 0x20, g16(sh_want, 0x184 + idx * 8));
        }
        sh_want[0x9] = 3;
        sh_want[0xA] = 0; sh_want[0xB] = 0; /* the first site */
        site = 1;
    }
    if (g16(sh_want, 0x348) & 8) {
        p16(sh_want, 0x352, (u16)(g16(sh_want, 0x352) + amount));
        if ((w35C & 0x20000000) || (s16)g16(sh_want, 0x352) >= limit) {
            s32 turn;
            sh_plan(SH_SOUND, 0xA2, 0x14, 0);
            sh_plan(SH_TURN, 0x14, 0x364, (s32)(s16)g16(sh_want, 0x56) * 4);
            turn = sh_turn;
            p16(sh_want, 0x56, (u16)(turn + 0x800));
            sh_want[0x9] = (turn & 0xFFFF0000) ? 1 : 2;
            p16(sh_want, 0x352, 0);
        }
        sh_want[0xA] = 0; sh_want[0xB] = 0; /* the second site */
        site = 1;
    } else {
        sh_plan(SH_SOUND, 0xA0, 0x14, 0);
    }
    p16(sh_want, 0x15E, 0x7FFF);
    return site;
}

void functest_st0c_Stg_actor_shadow_take_hit(void) {
    static const u32 words[] = {0, 0x00000001, 0x08000001, 0x10000040, 0x20000100, 0x28FFFFFF, 0x38000020, 0x00800000, 0x30001234};
    static const u16 lifes[] = {0, 1, 0x20, 0x100, 0x7FFF, 0x8000, 0xFFFF};
    static const u16 flagset[] = {0, 8, 0xC, 0xFFFF, 0x104};
    static const u16 fAs[] = {0, 0x10, 0x7FFF, 0xFFF0};
    static const s32 turns[] = {0, 0x123, 0x10000, -1};
    static const u8 limits[] = {0, 0x20, 0xFF};
    u8 saved[SH_WIN], savefx[4 * SH_FXSZ], savetab[0x20], savekind[0x20], saveidx[4], alt[SH_WIN];
    u32 save44 = D_80098844;
    FtBearingTurn *o1 = ft_hook_Bearing_turn_quadrant; FtSound *o2 = ft_hook_Sound_queue_command_at; FtGenHook *o3 = ft_hook_debris;
    unsigned w, l, f, a, t, m, i, seed = 0, st_ctl = 0, b_ctl = 0, word_ctl = 0;

    memcpy(saved, ps1ram + SH_REC, SH_WIN); memcpy(savefx, ps1ram + SH_FX, sizeof savefx);
    memcpy(savetab, ps1ram + SH_TAB, sizeof savetab); memcpy(savekind, ps1ram + SH_KIND, sizeof savekind);
    memcpy(saveidx, St0c_hopper_burst_points, 4);
    ft_hook_Bearing_turn_quadrant = sh_turn_hook; ft_hook_Sound_queue_command_at = sh_sound_hook; ft_hook_debris = sh_pool;
    for (w = 0; w < sizeof words / sizeof words[0]; w++)
    for (l = 0; l < sizeof lifes / sizeof lifes[0]; l++)
    for (f = 0; f < sizeof flagset / sizeof flagset[0]; f++)
    for (a = 0; a < sizeof fAs / sizeof fAs[0]; a++)
    for (m = 0; m < 3; m++) {
        u8 *rec = ps1ram + SH_REC;
        u8 limit = limits[m];
        s32 ret;
        int site;
        t = (w + l + f + a + m) % 4;
        seed++;
        for (i = 0; i < SH_WIN; i++) rec[i] = (u8)(i * 37 + seed * 11 + 1) | 1;
        for (i = 0; i < sizeof savefx; i++) ps1ram[SH_FX + i] = (u8)(i * 29 + seed);
        for (i = 0; i < 4; i++) St0c_hopper_burst_points[i] = (u8)((seed + i * 3) % 11);
        rec[0x2] = (u8)(seed % 8); /* PS1-layout: f02, the kind */
        for (i = 0; i < 8; i++) p32(ps1ram + SH_TAB, i * 4, i == rec[0x2] ? PS1_KSEG0_BASE + SH_KIND : 0); /* PS1-layout: the kind table */
        ps1ram[SH_KIND + 0x19] = limit;
        D_80098844 = PS1_KSEG0_BASE + SH_TAB;
        p32(rec, 0x35C, words[w]); p16(rec, 0x6E, lifes[l]); p16(rec, 0x348, flagset[f]); p16(rec, 0x352, fAs[a]);
        sh_turn = turns[t]; sh_give = seed % 5;
        memcpy(sh_want, rec, SH_WIN); memcpy(sh_fxwant, ps1ram + SH_FX, sizeof sh_fxwant);
        sh_planned = sh_seen = sh_allocs = 0;
        site = sh_model(words[w], limit);
        ret = st0c__Stg_actor_shadow_take_hit((StgRec *)rec);
        FT_CHECK(ret == 1);
        FT_CHECK(sh_seen == sh_planned);
        FT_CHECK(memcmp(rec, sh_want, SH_WIN) == 0);
        FT_CHECK(memcmp(ps1ram + SH_FX, sh_fxwant, sizeof sh_fxwant) == 0);
        if (site) {
            memcpy(alt, sh_want, SH_WIN); alt[0xB] = 0xA5;   /* only the state byte cleared */
            FT_CHECK(memcmp(rec, alt, SH_WIN) != 0); b_ctl++;
            memcpy(alt, sh_want, SH_WIN); alt[0xA] = 0x5A;   /* only f0B cleared */
            FT_CHECK(memcmp(rec, alt, SH_WIN) != 0); st_ctl++;
            memcpy(alt, sh_want, SH_WIN); alt[0x8] = 0; alt[0x9] = 0; /* a word store over +0x8..+0xB */
            if (memcmp(alt, sh_want, SH_WIN) != 0) { FT_CHECK(memcmp(rec, alt, SH_WIN) != 0); word_ctl++; }
        }
    }
    FT_CHECK(st_ctl > 0 && b_ctl > 0 && word_ctl > 0);
    ft_hook_Bearing_turn_quadrant = o1; ft_hook_Sound_queue_command_at = o2; ft_hook_debris = o3; D_80098844 = save44;
    memcpy(ps1ram + SH_REC, saved, SH_WIN); memcpy(ps1ram + SH_FX, savefx, sizeof savefx);
    memcpy(ps1ram + SH_TAB, savetab, sizeof savetab); memcpy(ps1ram + SH_KIND, savekind, sizeof savekind);
    memcpy(St0c_hopper_burst_points, saveidx, 4);
}
