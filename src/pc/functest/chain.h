/* Shared pieces of the actor-record chain tests (Weapon_apply_attack_selection, Weapon_dispatch_attack_request, Actor_try_weapon_request; no game data): a seeded xorshift generator, little-endian field access on
 * a record in `ps1ram`, the record's pattern fill, and the row runner's failure counter that the model-only controls use (a row run `quiet` counts its failures in
 * `chain_fails` instead of reporting them). */
#ifndef CHAIN_H
#define CHAIN_H

#include "functest.h"
#include "fullimg.h"

#include "common.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CH_UNUSED __attribute__((unused))

#define CH_REC 0x00124000u /* the record under test in ps1ram */
#ifndef CH_LEN
#define CH_LEN 0x180u /* the compared window of the E9C / E00 tests: every byte they can touch (the B68 test defines its own, larger) */
#endif

CH_UNUSED static u32 ch_state = 0x40E9Cu;
CH_UNUSED static void ch_seed(u32 s) {
    ch_state = s;
}
CH_UNUSED static u32 rng(void) {
    ch_state ^= ch_state << 13;
    ch_state ^= ch_state >> 17;
    ch_state ^= ch_state << 5;
    return ch_state;
}
CH_UNUSED static s32 rnd(s32 lo, s32 hi) {
    return lo + (s32)(rng() % (u32)(hi - lo + 1));
}

CH_UNUSED static u8 *rec_at(u32 off) {
    return ps1ram + CH_REC + off;
}
CH_UNUSED static u32 rd16u(const u8 *p) {
    u16 v;

    memcpy(&v, p, 2);
    return v;
}
CH_UNUSED static s32 rd16s(const u8 *p) {
    s16 v;

    memcpy(&v, p, 2);
    return v;
}
CH_UNUSED static void wr16(u8 *p, s32 off, u32 v) {
    u16 h = (u16)v;

    memcpy(p + off, &h, 2);
}

/* the record's pattern: every byte distinct from the values the tests set, so an unexpected store or a read of the wrong byte shows */
CH_UNUSED static void ch_fill(void) {
    u32 k;

    for (k = 0; k < CH_LEN; k++)
        ps1ram[CH_REC + k] = (u8)(0x31 + k * 7);
}

CH_UNUSED static unsigned chain_fails;
CH_UNUSED static int chain_quiet;

#define RK(c)                                                                                                                                                 \
    do {                                                                                                                                                      \
        int rk_ok_ = (c) != 0;                                                                                                                                \
        if (!rk_ok_)                                                                                                                                          \
            chain_fails++;                                                                                                                                    \
        if (!chain_quiet)                                                                                                                                     \
            functest_check(rk_ok_, #c, __FILE__, __LINE__);                                                                                                   \
    } while (0)

/* The effect of Weapon_apply_attack_selection(rec, sel) on a record's image, as the literal table pinned by src/pc/functest/Weapon_apply_attack_selection.c (derived by hand from the asm, not from a
 * model): the selector 0..3 store the state byte +0x174 (0x86 0x82 0x45 0x41) and stop; 4..7 store the same four values (0x86 0x82 0x45 0x41), +0x104 = the animation number
 * of Weapon_select_normal_attack_animation (4, 5: 0x61 0x63 0x62 for the modes 2 and 8 with the byte +0x112 = 0 1 3, else 0x60) / Weapon_select_special_attack_animation (6, 7: 0x41 0x43 0x42, else 0x40) and run the tail; any
 * other selector (8.., negative: the halfword as a signed value is compared as unsigned) runs the tail. The tail: the halfword +0x178, the bytes +0x105 and +0x100 = 0; when bit 2
 * of the byte +0x174 (as it now is) is clear and the bytes +0xAC and +0xAD are equal, Actor_anim_request(rec, +0x104, 0, 1): +0xAD = 0xFF, +0xAC = +0x104, +0xA4 = 0. */
CH_UNUSED static void ch_want_e9c(u8 *w, s32 sel) {
    static const u8 st174[8] = {0x86, 0x82, 0x45, 0x41, 0x86, 0x82, 0x45, 0x41};
    u8 mode = w[9], v = w[0x112];
    int m28 = mode == 2 || mode == 8;

    if ((u32)sel < 8) {
        w[0x174] = st174[sel];
        if (sel < 4)
            return;
        if (sel < 6)
            w[0x104] = m28 ? (v == 0 ? 0x61 : v == 1 ? 0x63 : v == 3 ? 0x62 : 0x60) : 0x60;
        else
            w[0x104] = m28 ? (v == 0 ? 0x41 : v == 1 ? 0x43 : v == 3 ? 0x42 : 0x40) : 0x40;
    }
    w[0x178] = w[0x179] = 0;
    w[0x105] = 0;
    w[0x100] = 0;
    if (!(w[0x174] & 4) && w[0xAC] == w[0xAD]) {
        w[0xAD] = 0xFF;
        w[0xAC] = w[0x104];
        w[0xA4] = 0;
    }
}

/* The effect of Weapon_dispatch_attack_request(rec, a1, req, a3) on a record's image, the literal table pinned by src/pc/functest/Weapon_dispatch_attack_request.c: request 0 runs Weapon_apply_attack_selection with the
 * selector (s16)(a1 + 1); request 1 and 2 with (s16)a1 when the low halfword of a3 is nonzero; request 1 with it zero clears the byte +9 and the halfword +0xA; every other
 * request does nothing. Returns what the function answers: 0 for the two refusals, else 1. */
CH_UNUSED static s32 ch_want_e00(u8 *w, s32 a1, s16 req, s32 a3) {
    if (req == 0) {
        ch_want_e9c(w, (s16)(a1 + 1));
        return 1;
    }
    if (req == 1 || req == 2) {
        if ((a3 & 0xFFFF) != 0) {
            ch_want_e9c(w, (s16)a1);
            return 1;
        }
        if (req == 1) {
            w[9] = 0;
            w[0xA] = w[0xB] = 0;
        }
        return 0;
    }
    return 1;
}

#endif
