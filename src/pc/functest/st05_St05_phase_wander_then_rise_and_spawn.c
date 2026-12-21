/* DATA-OK: synthetic records only. m7-d16sweep6 r1: st05 St05_phase_wander_then_rise_and_spawn, its state 4 at count 4 (the companion spawn).
 * ASM (state 4, the counter s[2] == 4): pos.y (+0x16) += s[11], the word +0x20 = pos.y << 16; clear bit 2 of +0;
 * take a record n from Pool_take_class20_actor and, if one comes, store +0 = 1, +2 = 0, +4 = 1, +3 = 1, one zero word at +8
 * (f08, f09, state, f0B) and one at +0xC (f0C..f0F) (the two D16 sites: STG_SET_BYTE_QUAD each), copy pos (+0x14,
 * 8 bytes), the words +0x1C/+0x20/+0x24 = pos.x/y/z << 16, the rotation +0x54 (8 bytes) from the caller's record, and
 * call Actor_move_by_heading(n, -0x300, -0x400, 0); then Stage_pickup_drop_first(rec, &rec->pos); as s[2] & 3 == 0, take an effect
 * record from Pool_take_small_effect and, if one comes, store kind 5, +2 = 0x80, +3 = 0x42 and +0x38/+0x3A/+0x3C = pos.x/y/z
 * plus rand() & 0x3F each; Sound_queue_command_at(0xA1, &fx->f38) (low RAM +0x38 when no record came); s[2]++ (it is not 9);
 * the state stays 4, so the trailing spawn is skipped; s[5]++.
 * The test hooks the five callees and rand, checks each call's arguments and their order, checks the companion's image
 * at the Actor_move_by_heading call (both cleared words already zero) and the three records (whole windows) and s[] after the
 * call against a model. Negative controls: models that clear only f08/f09 of the first word, only f0C/f0D of the second,
 * or that write +0x10 (past the pair) must each differ from the C's image (each counted).
 * Saved and put back: the three record windows. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>

void st05__St05_phase_wander_then_rise_and_spawn(u8 *rec, u16 *s);

#define C_REC 0x140000u
#define C_N 0x140100u
#define C_FX 0x140200u
#define C_WIN 0x60u

enum { C_31418 = 1, C_FEA4, C_47148, C_31618, C_RAND, C_1A050 };

static u8 c_want_n[C_WIN];
static unsigned c_seq[8], c_nseq, c_rands, c_move_ok;
static int c_give_n, c_give_fx;
static s32 c_rand[3];

static u16 rd16(const u8 *p, unsigned o) { u16 v; memcpy(&v, p + o, 2); return v; }
static void wr32(u8 *p, unsigned o, u32 v) { memcpy(p + o, &v, 4); }
static void wr16(u8 *p, unsigned o, u16 v) { memcpy(p + o, &v, 2); }
static void c_note(unsigned k) { if (c_nseq < 8) c_seq[c_nseq] = k; c_nseq++; }

static long long c_alloc_n(int kind, long long a, long long b, long long c) {
    (void)a; (void)b; (void)c;
    FT_CHECK(kind == FTG_ST08_31418);
    c_note(C_31418);
    return c_give_n ? (long long)(intptr_t)(ps1ram + C_N) : 0;
}
static void c_move(u8 *rec, s32 a, s32 b, s32 c) {
    c_note(C_FEA4);
    FT_CHECK(rec == ps1ram + C_N && a == -0x300 && b == -0x400 && c == 0);
    /* the companion is complete at the call: both cleared words and every other store already made */
    if (memcmp(rec, c_want_n, C_WIN) == 0) c_move_ok++;
}
static long long c_gen(int kind, long long a, long long b, long long c) {
    (void)c;
    if (kind == FTG_RAND) {
        c_note(C_RAND);
        FT_CHECK(c_rands < 3);
        return c_rands < 3 ? c_rand[c_rands++] : 0;
    }
    FT_CHECK(kind == FTG_47148);
    c_note(C_47148);
    FT_CHECK((u8 *)(intptr_t)a == ps1ram + C_REC && (u8 *)(intptr_t)b == ps1ram + C_REC + 0x14);
    return 0;
}
static long long c_alloc_fx(int kind, long long a, long long b, long long c) {
    (void)a; (void)b; (void)c;
    FT_CHECK(kind == FTG_31618);
    c_note(C_31618);
    return c_give_fx ? (long long)(intptr_t)(ps1ram + C_FX) : 0;
}
static void c_sound(s16 id, void *pos) {
    c_note(C_1A050);
    FT_CHECK(id == 0xA1);
    FT_CHECK((u8 *)pos == (c_give_fx ? ps1ram + C_FX + 0x38 : (u8 *)PS1_P_LOW(u8, 0) + 0x38));
}

void functest_st05_St05_phase_wander_then_rise_and_spawn(void) {
    static const u16 dys[] = {0, 1, 0xFFFF, 0x7FFF, 0x8000, 0x0123};
    u8 save_rec[C_WIN], save_n[C_WIN], save_fx[C_WIN], want_rec[C_WIN], want_fx[C_WIN], before_n[C_WIN], alt[C_WIN];
    FtGenHook *old_gen = ft_gen_hook, *old_debris = ft_hook_debris, *old_hit = ft_hook_st08_hit;
    FtMove *old_move = ft_hook_Actor_move_by_heading;
    FtSound *old_sound = ft_hook_Sound_queue_command_at;
    unsigned a, gn, gf, i, seed = 0, lo8 = 0, loC = 0, spill = 0, spawned = 0;

    memcpy(save_rec, ps1ram + C_REC, C_WIN); memcpy(save_n, ps1ram + C_N, C_WIN); memcpy(save_fx, ps1ram + C_FX, C_WIN);
    ft_gen_hook = c_gen; ft_hook_debris = c_alloc_fx; ft_hook_st08_hit = c_alloc_n;
    ft_hook_Actor_move_by_heading = c_move; ft_hook_Sound_queue_command_at = c_sound;
    for (a = 0; a < sizeof dys / sizeof dys[0]; a++)
    for (seed = 0; seed < 24; seed++)
    for (gn = 0; gn < 2; gn++)
    for (gf = 0; gf < 2; gf++) {
        u8 *rec = ps1ram + C_REC, *n = ps1ram + C_N, *fx = ps1ram + C_FX;
        u16 s[12], want_s[12];
        s16 px, py, pz;
        unsigned k = 0, want_seq[8];
        for (i = 0; i < C_WIN; i++) {
            rec[i] = (u8)(i * 37 + seed * 11 + a * 5 + 3);
            n[i] = (u8)(i * 53 + seed * 7 + 5) | 0x81; /* every byte non-zero: a cleared byte shows */
            fx[i] = (u8)(i * 29 + seed * 13 + 1) | 0x40;
        }
        rec[0xA] = 4; /* PS1-layout: the state byte */
        for (i = 0; i < 12; i++) {
            s[i] = (u16)(i * 0x1111 + seed * 3);
        }
        s[2] = 4; s[11] = dys[a];
        for (i = 0; i < 3; i++) {
            c_rand[i] = (s32)(seed * 0x9E3779B1u + i * 0x85EBCA6Bu + a);
        }
        c_give_n = gn; c_give_fx = gf;
        /* the model */
        memcpy(want_rec, rec, C_WIN); memcpy(before_n, n, C_WIN); memcpy(c_want_n, n, C_WIN); memcpy(want_fx, fx, C_WIN);
        memcpy(want_s, s, sizeof s);
        py = (s16)(rd16(rec, 0x16) + dys[a]);
        wr16(want_rec, 0x16, (u16)py);
        wr32(want_rec, 0x20, (u32)(s32)py << 16);
        want_rec[0] &= 0xFD;
        px = (s16)rd16(want_rec, 0x14); pz = (s16)rd16(want_rec, 0x18);
        want_seq[k++] = C_31418;
        if (gn) {
            c_want_n[0] = 1; c_want_n[2] = 0; c_want_n[4] = 1; c_want_n[3] = 1;
            wr32(c_want_n, 8, 0); wr32(c_want_n, 0xC, 0);
            memcpy(c_want_n + 0x14, want_rec + 0x14, 8);
            wr32(c_want_n, 0x1C, (u32)(s32)px << 16);
            wr32(c_want_n, 0x20, (u32)(s32)py << 16);
            wr32(c_want_n, 0x24, (u32)(s32)pz << 16);
            memcpy(c_want_n + 0x54, want_rec + 0x54, 8);
            want_seq[k++] = C_FEA4;
        }
        want_seq[k++] = C_47148;
        want_seq[k++] = C_31618;
        if (gf) {
            want_fx[0] = 5; want_fx[2] = 0x80; want_fx[3] = 0x42;
            wr16(want_fx, 0x38, (u16)(px + (c_rand[0] & 0x3F)));
            wr16(want_fx, 0x3A, (u16)(py + (c_rand[1] & 0x3F)));
            wr16(want_fx, 0x3C, (u16)(pz + (c_rand[2] & 0x3F)));
            want_seq[k++] = C_RAND; want_seq[k++] = C_RAND; want_seq[k++] = C_RAND;
        }
        want_seq[k++] = C_1A050;
        want_s[2] = 5; want_s[5]++;
        c_nseq = c_rands = c_move_ok = 0;
        st05__St05_phase_wander_then_rise_and_spawn(rec, s);
        FT_CHECK(c_nseq == k && memcmp(c_seq, want_seq, k * sizeof want_seq[0]) == 0);
        FT_CHECK(c_move_ok == (gn ? 1u : 0u));
        FT_CHECK(memcmp(rec, want_rec, C_WIN) == 0);
        FT_CHECK(memcmp(n, c_want_n, C_WIN) == 0);
        FT_CHECK(memcmp(fx, want_fx, C_WIN) == 0);
        FT_CHECK(memcmp(s, want_s, sizeof s) == 0);
        /* negative controls */
        if (gn) {
            spawned++;
            memcpy(alt, c_want_n, C_WIN);
            memcpy(alt + 0xA, before_n + 0xA, 2); /* only f08/f09 of the first word cleared: state and f0B kept */
            FT_CHECK(memcmp(n, alt, C_WIN) != 0); lo8++;
            memcpy(alt, c_want_n, C_WIN);
            memcpy(alt + 0xE, before_n + 0xE, 2); /* only f0C/f0D of the second word cleared */
            FT_CHECK(memcmp(n, alt, C_WIN) != 0); loC++;
            memcpy(alt, c_want_n, C_WIN);
            alt[0x10] = 0; /* a clear past the pair (+0x10 starts non-zero) */
            FT_CHECK(memcmp(n, alt, C_WIN) != 0); spill++;
        }
    }
    FT_CHECK(lo8 > 0 && loC > 0 && spill > 0 && spawned > 0);
    ft_gen_hook = old_gen; ft_hook_debris = old_debris; ft_hook_st08_hit = old_hit;
    ft_hook_Actor_move_by_heading = old_move; ft_hook_Sound_queue_command_at = old_sound;
    memcpy(ps1ram + C_REC, save_rec, C_WIN); memcpy(ps1ram + C_N, save_n, C_WIN); memcpy(ps1ram + C_FX, save_fx, C_WIN);
}
