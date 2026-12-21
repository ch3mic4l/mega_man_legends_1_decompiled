/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and RAM offsets of the fixture, derived by hand from the asm. */
/* The shared equivalence test of `Stg_actor_take_hit`, the take-hit step of the hopping +0x328 actor, of st1a (0x8010927C) and st1d
 * (0x801074C4): the two copies are the same 708 B of asm but for the point D_8013162C / St1d_take_hit_bearing_origin (m7-mainname29fix r1: the widened
 * locals and the dropped (u16) casts of 67b07e2ca0 and eca6b786bc). s0 = the record, s2 = s0 + 0x328. ASM:
 *   - hit = lw +0x33C, amount = hit & 0xFFFFFF; 0: return 1. Without mask 0x38000000: Sound_queue_command_at(0xA3, rec + 0x14), return 1.
 *   - old = lhu +0x6E; sh old - amount to +0x6E, sh old to +0xB2; when (s16)(old - amount) <= 0: +0x328 = (lhu +0x328 & 0xFFFD) | 0x48
 *     and amount = the limit, lbu 9 of (lw D_80098844[lbu +2]) + lh +0x32E * 16.
 *   - lhu +0x328 & 8: t = lhu +0x332 + amount, sh to +0x332. When lw +0x33C (reread) & 0x20000000 is clear and (s16)t < the limit:
 *     lh +0x32E != 0: sound 0xA0; == 0: sh 0 to +0xA unless lbu +9 == 6, sb 6 to +9, sound 0xA0. Else lbu +9 == 5: sound 0xA0. Else
 *     sound 0xA2, then (lhu +0x34A, read after the call) & 1: b = Bearing_between_svec(rec + 0x14, rec + 0x344), else
 *     b = Bearing_between_svec(the point, rec + 0x344); sh b to +0x36C; d = ((s16)lh +0x56 - (s16)b + 0x400) & 0xFFF (the point form:
 *     (s16)b - lh +0x56); d < 0x800: +9 = 7 (8 for the point), +0x56 = lhu +0x36C; else +9 = 8 (7), +0x56 = (lhu +0x36C + 0x800) & 0xFFF;
 *     sh 0 to +0xA and to +0x332, no sound.
 *   - without flag 8: when mask 0x20000000 is clear and lh +0x332 < the limit: sound 0xA0; else sound 0xA2, or 0xA0 when lbu +9 == 5.
 *   - then (every hurting hit) sh 0x7FFF to +0x15E, byte +3 &= 0xBF; return 1.
 * Each call is planned with the whole record window at that call; the doubles change memory the asm reads after them (the sound
 * double: +0x34A and +0x56; the bearing double: +0x56), so a value cached across a call fails. The whole of ps1ram, the scratchpad,
 * the call log and the return are compared with the model; every branch of the asm is counted and must be taken both ways. */
#ifndef TAKEHIT328_H
#define TAKEHIT328_H
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern u32 D_80098844;

#define TH_REC 0x140000u
#define TH_WIN 0x380u
#define TH_TAB 0x141000u  /* the per-kind table: 16 words */
#define TH_ROWS 0x141400u /* kind k's rows at TH_ROWS + k * 0x100 + 0x80 (row index -8..7, 16 bytes each) */
#define TH_SOUND 1
#define TH_BEAR 2
#define TH_NBR 16

typedef struct {
    int kind;
    s32 a, b;
    u8 img[TH_WIN];
} ThEv;

static u8 th_want[TH_WIN];
static ThEv th_ev[8];
static unsigned th_planned, th_seen, th_br[TH_NBR][2];
static u32 th_pt;
static s32 th_bear;
static u16 th_k34A, th_k56, th_kb56;

static u16 th_g16(const u8 *p, unsigned o) { u16 v; memcpy(&v, p + o, 2); return v; }
static u32 th_g32(const u8 *p, unsigned o) { u32 v; memcpy(&v, p + o, 4); return v; }
static void th_p16(u8 *p, unsigned o, u16 v) { memcpy(p + o, &v, 2); }
static void th_p32(u8 *p, unsigned o, u32 v) { memcpy(p + o, &v, 4); }
static void th_cnt(unsigned b, int t) { th_br[b][t ? 1 : 0]++; }

/* the call's side effects on a record image */
static void th_side(u8 *img, int kind) {
    if (kind == TH_SOUND) {
        th_p16(img, 0x34A, (u16)(th_g16(img, 0x34A) ^ th_k34A));
        th_p16(img, 0x56, (u16)(th_g16(img, 0x56) ^ th_k56));
    } else {
        th_p16(img, 0x56, (u16)(th_g16(img, 0x56) ^ th_kb56));
    }
}

static void th_plan(int kind, s32 a, s32 b) {
    unsigned n = th_planned++;

    FT_CHECK(n < 8);
    if (n >= 8)
        return;
    th_ev[n].kind = kind;
    th_ev[n].a = a;
    th_ev[n].b = b;
    memcpy(th_ev[n].img, th_want, TH_WIN);
    th_side(th_want, kind);
}

static void th_see(int kind, s32 a, s32 b) {
    unsigned n = th_seen++;

    FT_CHECK(n < th_planned);
    if (n >= th_planned)
        return;
    FT_CHECK(kind == th_ev[n].kind && a == th_ev[n].a && b == th_ev[n].b);
    FT_CHECK(memcmp(ps1ram + TH_REC, th_ev[n].img, TH_WIN) == 0);
    th_side(ps1ram + TH_REC, kind);
}

static s32 th_off(const void *p) { return (s32)((const u8 *)p - ps1ram); }
static void th_sound_hook(s16 id, void *pos) { th_see(TH_SOUND, id, th_off(pos)); }
static s32 th_bear_hook(SVECTOR *a, SVECTOR *b) {
    th_see(TH_BEAR, th_off(a), th_off(b));
    return th_bear;
}

/* lbu 9 of the kind's row */
static s32 th_limit(const u8 *img) {
    u32 row = th_g32(ps1ram, TH_TAB + (u32)img[2] * 4) - PS1_KSEG0_BASE;

    return ps1ram[row + (u32)((s32)(s16)th_g16(img, 0x32E) * 16) + 9];
}

static void th_model(void) {
    u8 *w = th_want;
    u32 hit = th_g32(w, 0x33C);
    s32 amount = (s32)(hit & 0xFFFFFF), b, d;
    u16 old, t;
    int a0;

    th_cnt(0, amount != 0);
    if (amount == 0)
        return;
    th_cnt(1, hit & 0x38000000);
    if (!(hit & 0x38000000)) {
        th_plan(TH_SOUND, 0xA3, TH_REC + 0x14);
        return;
    }
    old = th_g16(w, 0x6E);
    th_p16(w, 0x6E, (u16)(old - amount));
    th_p16(w, 0xB2, old);
    th_cnt(2, (s16)(u16)(old - amount) <= 0);
    if ((s16)(u16)(old - amount) <= 0) {
        th_p16(w, 0x328, (u16)((th_g16(w, 0x328) & 0xFFFD) | 0x48));
        amount = th_limit(w);
    }
    th_cnt(3, th_g16(w, 0x328) & 8);
    if (th_g16(w, 0x328) & 8) {
        t = (u16)(th_g16(w, 0x332) + amount);
        th_p16(w, 0x332, t);
        th_cnt(4, th_g32(w, 0x33C) & 0x20000000);
        if (!(th_g32(w, 0x33C) & 0x20000000)) {
            th_cnt(5, (s16)t < th_limit(w));
        }
        if (!(th_g32(w, 0x33C) & 0x20000000) && (s16)t < th_limit(w)) {
            th_cnt(6, (s16)th_g16(w, 0x32E) == 0);
            if ((s16)th_g16(w, 0x32E) == 0) {
                th_cnt(7, w[9] != 6);
                if (w[9] != 6)
                    th_p16(w, 0xA, 0);
                w[9] = 6;
            }
            a0 = 1;
        } else {
            th_cnt(8, w[9] == 5);
            a0 = w[9] == 5;
        }
        if (!a0) {
            th_plan(TH_SOUND, 0xA2, TH_REC + 0x14);
            th_cnt(9, th_g16(w, 0x34A) & 1);
            if (th_g16(w, 0x34A) & 1) {
                th_plan(TH_BEAR, TH_REC + 0x14, TH_REC + 0x344);
                b = th_bear;
                th_p16(w, 0x36C, (u16)b);
                d = (((s32)(s16)th_g16(w, 0x56) - (s32)(s16)b) + 0x400) & 0xFFF;
                th_cnt(10, d < 0x800);
                if (d < 0x800) {
                    w[9] = 7;
                    th_p16(w, 0x56, th_g16(w, 0x36C));
                } else {
                    w[9] = 8;
                    th_p16(w, 0x56, (u16)((th_g16(w, 0x36C) + 0x800) & 0xFFF));
                }
            } else {
                th_plan(TH_BEAR, (s32)th_pt, TH_REC + 0x344);
                b = th_bear;
                th_p16(w, 0x36C, (u16)b);
                d = (((s32)(s16)b - (s32)(s16)th_g16(w, 0x56)) + 0x400) & 0xFFF;
                th_cnt(11, d < 0x800);
                if (d < 0x800) {
                    w[9] = 8;
                    th_p16(w, 0x56, th_g16(w, 0x36C));
                } else {
                    w[9] = 7;
                    th_p16(w, 0x56, (u16)((th_g16(w, 0x36C) + 0x800) & 0xFFF));
                }
            }
            th_p16(w, 0xA, 0);
            th_p16(w, 0x332, 0);
            goto tail;
        }
    } else {
        th_cnt(12, th_g32(w, 0x33C) & 0x20000000);
        a0 = 0;
        if (!(th_g32(w, 0x33C) & 0x20000000)) {
            th_cnt(13, (s16)th_g16(w, 0x332) < th_limit(w));
            a0 = (s16)th_g16(w, 0x332) < th_limit(w);
        }
        if (!a0) {
            th_cnt(14, w[9] == 5);
            a0 = w[9] == 5;
        }
        if (!a0) {
            th_plan(TH_SOUND, 0xA2, TH_REC + 0x14);
            goto tail;
        }
    }
    th_plan(TH_SOUND, 0xA0, TH_REC + 0x14);
tail:
    th_p16(w, 0x15E, 0x7FFF);
    w[3] &= 0xBF;
}

static u32 th_rng;

static u32 th_nx(void) {
    th_rng = th_rng * 1664525u + 1013904223u;
    return th_rng >> 8;
}

/* runs `fn` against the model; `pt` = the point's RAM offset in this overlay */
static void th_test(const char *name, s32 (*fn)(StgRec *), u32 pt) {
    static const u32 words[] = {0, 0x00000001, 0x08000001, 0x10000040, 0x20000100, 0x28FFFFFF, 0x38000020, 0x00800000,
                                0x30001234, 0x07FFFFFF, 0xC0000005, 0x20000000};
    static const u16 lifes[] = {0, 1, 0x20, 0x100, 0x7FFF, 0x8000, 0xFFFF, 0x8040};
    static const u16 f332s[] = {0, 0x10, 0x7FFF, 0xFFF0, 0x8000, 0x00FE, 0xFFFF};
    static const u8 f09s[] = {5, 6, 0, 7, 8, 0xFF};
    static const s32 bears[] = {0, 0x123, 0x10000, -1, 0x7FF, 0x800, 0xC00, 0x8400, 0x1FFFF};
    u8 *saved = malloc(PS1_RAM_SIZE), *exp = malloc(PS1_RAM_SIZE);
    u8 scr[PS1_SCRATCH_SIZE], scr_saved[PS1_SCRATCH_SIZE];
    u32 save44 = D_80098844;
    FtBearing *o1 = ft_hook_Bearing_between_svec;
    FtSound *o2 = ft_hook_Sound_queue_command_at;
    unsigned c, i, b;

    FT_CHECK(saved != NULL && exp != NULL);
    if (saved == NULL || exp == NULL) {
        free(saved);
        free(exp);
        return;
    }
    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    memcpy(scr_saved, g_scratch, sizeof scr_saved);
    memset(th_br, 0, sizeof th_br);
    th_rng = 0x6A09E667u;
    th_pt = pt;
    ft_hook_Bearing_between_svec = th_bear_hook;
    ft_hook_Sound_queue_command_at = th_sound_hook;
    D_80098844 = PS1_KSEG0_BASE + TH_TAB;
    for (c = 0; c < 3000; c++) {
        u8 *rec = ps1ram + TH_REC;
        s32 ret;

        for (i = 0; i < TH_WIN; i++)
            rec[i] = (u8)th_nx();
        for (i = 0; i < 16; i++)
            th_p32(ps1ram, TH_TAB + i * 4, PS1_KSEG0_BASE + TH_ROWS + i * 0x100 + 0x80); /* PS1-layout: the kind table */
        for (i = 0; i < 16 * 0x100; i++)
            ps1ram[TH_ROWS + i] = (u8)th_nx();
        for (i = 0; i < 0x10; i++)
            ps1ram[pt + i] = (u8)th_nx();
        rec[2] = (u8)(th_nx() % 16u);                                 /* PS1-layout: f02, the kind */
        th_p16(rec, 0x32E, (u16)(th_nx() % 3u ? 0 : (s16)(th_nx() % 16u) - 8)); /* the row */
        th_p32(rec, 0x33C, th_nx() % 4u ? words[th_nx() % (sizeof words / sizeof words[0])] : (th_nx() << 8) ^ th_nx());
        th_p16(rec, 0x6E, th_nx() % 4u ? lifes[th_nx() % (sizeof lifes / sizeof lifes[0])] : (u16)th_nx());
        if (th_nx() % 3u)
            th_p16(rec, 0x328, (u16)(th_g16(rec, 0x328) | 8));
        th_p16(rec, 0x332, th_nx() % 3u ? f332s[th_nx() % (sizeof f332s / sizeof f332s[0])] : (u16)th_nx());
        rec[9] = th_nx() % 3u ? f09s[th_nx() % (sizeof f09s / sizeof f09s[0])] : (u8)th_nx();
        {
            /* a limit near the running total, so both sides of each compare are reached */
            u32 row = TH_ROWS + (u32)rec[2] * 0x100 + 0x80 + (u32)((s32)(s16)th_g16(rec, 0x32E) * 16);

            if (th_nx() % 2u)
                ps1ram[row + 9] = (u8)(th_g16(rec, 0x332) + (th_g32(rec, 0x33C) & 0xFF) + th_nx() % 5u - 2);
        }
        th_bear = bears[th_nx() % (sizeof bears / sizeof bears[0])] + (s32)(th_nx() % 3u);
        th_k34A = th_nx() % 4u ? 0 : (u16)th_nx();
        th_k56 = th_nx() % 4u ? 0 : (u16)th_nx();
        th_kb56 = th_nx() % 4u ? 0 : (u16)th_nx();
        for (i = 0; i < PS1_SCRATCH_SIZE; i++)
            g_scratch[i] = (u8)th_nx();
        memcpy(exp, ps1ram, PS1_RAM_SIZE);
        memcpy(th_want, rec, TH_WIN);
        th_planned = th_seen = 0;
        th_model();
        memcpy(exp + TH_REC, th_want, TH_WIN);
        memcpy(scr, g_scratch, sizeof scr);
        ret = fn((StgRec *)rec);
        FT_CHECK(ret == 1);
        FT_CHECK(th_seen == th_planned);
        if (memcmp(ps1ram, exp, PS1_RAM_SIZE) != 0) {
            for (i = 0; i + 1 < PS1_RAM_SIZE; i++)
                if (ps1ram[i] != exp[i])
                    break;
            fprintf(stderr, "%s Stg_actor_take_hit: case %u: ram[%06X] got %02X, model %02X\n", name, c, i, ps1ram[i], exp[i]);
            FT_CHECK(0);
        }
        FT_CHECK(memcmp(g_scratch, scr, sizeof scr) == 0);
    }
    for (b = 0; b < TH_NBR; b++) {
        unsigned need = b == 15 ? 0 : 3;

        if (th_br[b][0] < need || th_br[b][1] < need)
            fprintf(stderr, "%s Stg_actor_take_hit: branch %u taken %u / %u times\n", name, b, th_br[b][0], th_br[b][1]);
        FT_CHECK(th_br[b][0] >= need && th_br[b][1] >= need);
    }
    ft_hook_Bearing_between_svec = o1;
    ft_hook_Sound_queue_command_at = o2;
    D_80098844 = save44;
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
    memcpy(g_scratch, scr_saved, sizeof scr_saved);
    free(saved);
    free(exp);
}
#endif
