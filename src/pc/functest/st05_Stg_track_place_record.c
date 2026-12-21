/* DATA-OK: test fixtures, not game data. The hex literals are record offsets read off the asm and ps1ram offsets of scratch buffers; every value is generated. */
/* Equivalence test of the FUNCTIONAL `Stg_track_place_record` of the st05 overlay (src/ovl/st05/stage_objects.c; the C symbol of the PC build is st05__Stg_track_place_record), and of its st08 copy (also `Stg_track_place_record`) (src/ovl/st08/walkers_and_painter.c, the same asm; functest_st08_Stg_track_place_record runs the same cases). The expectation is a model written
 * from the original asm, instruction by instruction. r = the stage record:
 *
 *   - sign = 1, or -1 when the byte (the word at r+0xCC, an address) + (byte r+0xDA) * 8 + 2 has bit 4;
 *   - c = rcos(s16 r+0xDE) * 8192 and s = rsin(s16 r+0xDE) * 8192 (32 bits, the product stays within 32);
 *   - r+0x1C = (s16 r+0xE2) * 65536 and r+0x24 = (s16 r+0xE4) * 65536 are stored, then the direction byte r+0xD8 picks the arm (compare with 0, with 1, with 2, else), each arm reloads the
 *     two words: 0: +0x24 -= s, +0x1C += sign * c;  1: +0x1C -= s, +0x24 -= sign * c;  2: +0x24 += s, +0x1C -= sign * c;  else: +0x1C += s, +0x24 += sign * c;
 *   - Math_round_fixed_to_s16(r + 0x1C, r + 0x14) (a recording double: the hook logs the arguments and the whole record, writes the halfwords +0x14 / +0x18 from the high halves of +0x1C / +0x24 and
 *     clobbers both words, so a store of them after the call shows);
 *   - last r+0x56 = (s16)((byte r+0xD8 << 10) + sign * (u16 r+0xDE)).
 *
 * rsin and rcos run for real (the model calls them too, with the same argument). The paths counted: each of the four arms with each sign. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "runtime.h"
#include "wraps.h"

#include <math.h>
#include <stdint.h>
#include <string.h>

void st05__Stg_track_place_record(StgRec *);
void st08__Stg_track_place_record(StgRec *);
extern s16 D_80092348[1025]; /* libgte's quarter-wave table: rsin / rcos read it, and it is zero in the test's RAM until filled (round(4096 * sin), the library's rule) */

#define REC 0x001F0000u
#define REC_LEN 0x400u
#define GUARD 0x100u /* bytes around the record, checked unchanged */
#define DB 0x00181000u /* the descriptors: 8 bytes each, 256 of them, and the byte at +2 of one */
#define DB_LEN 0x810u

static u32 seed;
static u8 g_rec_at_call[REC_LEN];
static s32 g_a_off, g_b_off;
static unsigned g_calls, g_bad;

static u32 rnd(void) {
    seed = seed * 1664525u + 1013904223u;
    return seed >> 8;
}

static u32 rd32(const u8 *m, u32 off) {
    u32 v;

    memcpy(&v, m + off, 4);
    return v;
}
static s16 rd16(const u8 *m, u32 off) {
    s16 v;

    memcpy(&v, m + off, 2);
    return v;
}
static void wr32(u8 *m, u32 off, u32 v) { memcpy(m + off, &v, 4); }
static void wr16(u8 *m, u32 off, s32 v) {
    s16 h = (s16)v;

    memcpy(m + off, &h, 2);
}

/* the recording double of Math_round_fixed_to_s16: logs, then writes the effect the model also applies */
static void effect(u8 *m) {
    wr16(m, 0x14, (s32)(rd32(m, 0x1C) >> 16));
    wr16(m, 0x18, (s32)(rd32(m, 0x24) >> 16));
    wr32(m, 0x1C, 0x1234u);
    wr32(m, 0x24, 0x5678u);
}
static long long h_gen(int kind, long long a, long long b, long long c) {
    (void)c;
    if (kind != FTG_30150) {
        g_bad++;
        return 0;
    }
    g_calls++;
    g_a_off = (s32)((u8 *)(intptr_t)a - ps1ram) - (s32)REC;
    g_b_off = (s32)((u8 *)(intptr_t)b - ps1ram) - (s32)REC;
    memcpy(g_rec_at_call, ps1ram + REC, REC_LEN);
    effect(ps1ram + REC);
    return 0;
}

/* the asm over an image m of the record; the descriptor byte comes from ps1ram, the event from the image at the call */
static void model(u8 *m, u8 *ev_rec, s32 *ev_a, s32 *ev_b) {
    u32 cc = rd32(m, 0xCC);
    u8 d = ps1ram[(cc & 0x1FFFFFu) + (u32)m[0xDA] * 8u + 2u]; /* PS1-layout */
    s32 sign = (d & 0x10) ? -1 : 1;
    s16 de = rd16(m, 0xDE);
    u32 c = (u32)rcos(de) << 13;
    u32 s = (u32)rsin(de) << 13;
    u32 f1c = (u32)(s32)rd16(m, 0xE2) << 16;
    u32 f24 = (u32)(s32)rd16(m, 0xE4) << 16;
    u32 sc = (u32)sign * c;

    wr32(m, 0x1C, f1c);
    wr32(m, 0x24, f24);
    if (m[0xD8] == 0) { /* PS1-layout: byte image of the record */
        f24 -= s;
        f1c += sc;
    } else if (m[0xD8] == 1) { /* PS1-layout: byte image of the record */
        f1c -= s;
        f24 -= sc;
    } else if (m[0xD8] == 2) { /* PS1-layout: byte image of the record */
        f24 += s;
        f1c -= sc;
    } else {
        f1c += s;
        f24 += sc;
    }
    wr32(m, 0x1C, f1c);
    wr32(m, 0x24, f24);
    memcpy(ev_rec, m, REC_LEN);
    *ev_a = 0x1C;
    *ev_b = 0x14;
    effect(m);
    wr16(m, 0x56, (s32)(((u32)m[0xD8] << 10) + (u32)sign * (u16)de)); /* PS1-layout */
}

static void run(void (*fn)(StgRec *)) {
    static u8 ram_save[PS1_RAM_SIZE];
    static u8 guard_save[REC_LEN + 2 * GUARD];
    u32 hits[8] = {0, 0, 0, 0, 0, 0, 0, 0}; /* arm * 2 + (sign < 0) */
    u32 c, i;

    memcpy(ram_save, ps1ram, PS1_RAM_SIZE);
    for (i = 0; i < 1025; i++) {
        D_80092348[i] = (s16)lround(4096.0 * sin((double)i * 2.0 * M_PI / 4096.0));
    }
    ft_gen_hook = h_gen;
    seed = 4242;
    for (c = 0; c < 40000; c++) {
        u8 want[REC_LEN], got[REC_LEN], want_ev[REC_LEN];
        s32 want_a, want_b;
        u32 kseg = (c & 1) ? PS1_KSEG1_BASE : PS1_KSEG0_BASE;
        u32 arm = rnd() % 5;
        u8 d;
        int sign_neg;

        for (i = 0; i < DB_LEN; i++) {
            ps1ram[DB + i] = (u8)rnd();
        }
        for (i = 0; i < REC_LEN + 2 * GUARD; i++) {
            ps1ram[REC - GUARD + i] = (u8)rnd();
        }
        d = (u8)(arm < 3 ? arm : arm == 3 ? 3 + rnd() % 253 : rnd());
        ps1ram[REC + 0xD8] = d;
        wr32(ps1ram + REC, 0xCC, kseg + DB);
        wr16(ps1ram + REC, 0xDE, rnd() % 4 == 0 ? (s32)(rnd() % 9) * 512 : (s32)rnd());
        memcpy(guard_save, ps1ram + REC - GUARD, sizeof(guard_save));
        memcpy(want, ps1ram + REC, REC_LEN);
        sign_neg = (ps1ram[DB + (u32)ps1ram[REC + 0xDA] * 8u + 2u] & 0x10) != 0;
        g_calls = 0;
        model(want, want_ev, &want_a, &want_b);
        fn((StgRec *)(ps1ram + REC));
        memcpy(got, ps1ram + REC, REC_LEN);
        FT_CHECK(g_calls == 1);
        FT_CHECK(g_a_off == want_a && g_b_off == want_b);
        FT_CHECK(memcmp(g_rec_at_call, want_ev, REC_LEN) == 0);
        FT_CHECK(memcmp(got, want, REC_LEN) == 0);
        memcpy(want, guard_save + GUARD, REC_LEN);
        FT_CHECK(memcmp(ps1ram + REC - GUARD, guard_save, GUARD) == 0);
        FT_CHECK(memcmp(ps1ram + REC + REC_LEN, guard_save + GUARD + REC_LEN, GUARD) == 0);
        hits[(d > 2 ? 3 : d) * 2 + (u32)sign_neg]++;
    }
    FT_CHECK(g_bad == 0);
    for (i = 0; i < 8; i++) {
        FT_CHECK(hits[i] > 1000);
    }
    ft_gen_hook = NULL;
    memcpy(ps1ram, ram_save, PS1_RAM_SIZE);
}

void functest_st05_Stg_track_place_record(void) { run(st05__Stg_track_place_record); }

/* the st08 copy (Stg_track_place_record, the same asm): the same model and cases */
void functest_st08_Stg_track_place_record(void) { run(st08__Stg_track_place_record); }
