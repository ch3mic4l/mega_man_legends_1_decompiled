/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and the primitive words read off the asm; the positions and seeds are made up. */
/* Equivalence test of the FAKEMATCH(ps1-split, narrow-latch) `St17_init_random_drift_motion` of the st17 overlay (src/ovl/st17/point_actors_shots.c; the C symbol of the PC build is st17__St17_init_random_drift_motion).
 * The model follows the asm: f00 |= 2; the 0x18 bytes at +0x14 copied to +0x2C (the first 8 unaligned, then 4 words); slot bytes 0 and 1 and halfwords 4 and 6
 * cleared; one draw r of the BIOS generator; switch on the byte f03: 0 and 1 (f0C signed byte == 0: slot+0xA = x - (0x1900 + (r & 15)), +0x44 = -0x50 - (r >> 2 & 3);
 * else x + 0x1900 + (r & 15), +0x50 + (r >> 2 & 3); +0x46 = +0x48 = 0; +0x88 = 0x3D08000E, +0x8C = 0x2C808080, bytes +0x96 +0x97 from St17_drift_frame_u and St17_drift_frame_v), 2
 * (f0C signed, unsigned < 8 picks +0x4C, otherwise +0x4C is left alone: 0 and 7 -0x20 - (r & 15), 1 and 6 -0x10 - (r & 7), 2 and 5 0x10 + (r & 7), 3 and 4 0x20 + (r & 15); then on the low bit of
 * f0C: +0x4E = -0x20 - (r >> 3 & 15) or 0x20 + (r >> 3 & 15), +0x50 = -0x10; slot+0xE = r >> 6 & 15; +0x88 = 0x3C48000E, +0x8C = 0x2C808080, +0x96 +0x97 from
 * St17_drift_alternate_frame_u and St17_drift_alternate_frame_v), any other f03 touches none of that. Then slot+0xC = (s8)f0F + (s8)f0D * 2, +0x98 = 0x40, words +0xC8 +0xC4 +0xC0 +0xBC = 0, bytes
 * +8 = 1, +9 +0xA +0xB = 0, and the halfwords at +0x14, +0x16, +0x18 copied to +0x90, +0x92, +0x94. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "psyq/libgte.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "kernel.h"
#include "wraps.h"

#include <stdio.h>
#include <string.h>

void st17__St17_init_random_drift_motion(void *rec, void *slot);

#define REC 0x00140000u  /* the effect record */
#define SLOT 0x00141000u /* the effect slot */
#define TBL 0x0011C210u  /* St17_drift_frame_u .. St17_drift_alternate_frame_v */
#define RWIN 0x100u
#define SWIN 0x20u

static u32 g16(const u8 *p, u32 off) {
    u16 v;

    memcpy(&v, p + off, 2);
    return v;
}
static void p8(u8 *p, u32 off, u32 v) {
    p[off] = (u8)v;
}
static void p16(u8 *p, u32 off, u32 v) {
    u16 h = (u16)v;

    memcpy(p + off, &h, 2);
}
static void p32(u8 *p, u32 off, u32 v) {
    memcpy(p + off, &v, 4);
}

static void model(u8 *img, u8 *slot, u32 r, const u8 *tbl) {
    u32 f03 = img[3]; /* PS1-layout */
    s32 f0c = (s8)img[0xC]; /* PS1-layout */
    u32 k;

    img[0] |= 2; /* PS1-layout */
    for (k = 0; k < 0x18; k++)
        img[0x2C + k] = img[0x14 + k];
    slot[0] = 0; /* PS1-layout */
    slot[1] = 0; /* PS1-layout */
    p16(slot, 4, 0);
    p16(slot, 6, 0);
    if (f03 == 0 || f03 == 1) {
        u32 x = g16(img, 0x14);

        if (f0c == 0) {
            p16(slot, 0xA, x - (0x1900 + (r & 0xF)));
            p16(img, 0x44, 0u - 0x50u - ((r >> 2) & 3));
        } else {
            p16(slot, 0xA, x + 0x1900 + (r & 0xF));
            p16(img, 0x44, 0x50 + ((r >> 2) & 3));
        }
        p16(img, 0x46, 0);
        p16(img, 0x48, 0);
        p32(img, 0x88, 0x3D08000E);
        p32(img, 0x8C, 0x2C808080);
        img[0x96] = tbl[0]; /* PS1-layout */
        img[0x97] = tbl[1]; /* PS1-layout */
    } else if (f03 == 2) {
        u32 u = (u8)img[0xC]; /* PS1-layout */

        if (u < 8) {
            switch (u) {
            case 0: case 7: p16(img, 0x4C, 0u - 0x20u - (r & 0xF)); break;
            case 1: case 6: p16(img, 0x4C, 0u - 0x10u - (r & 7)); break;
            case 2: case 5: p16(img, 0x4C, 0x10 + (r & 7)); break;
            default: p16(img, 0x4C, 0x20 + (r & 0xF)); break;
            }
        }
        if ((u & 1) != 0) {
            p16(img, 0x4E, 0x20 + ((r >> 3) & 0xF));
        } else {
            p16(img, 0x4E, 0u - 0x20u - ((r >> 3) & 0xF));
        }
        p16(img, 0x50, 0u - 0x10u);
        slot[0xE] = (u8)((r >> 6) & 0xF); /* PS1-layout */
        p32(img, 0x88, 0x3C48000E);
        p32(img, 0x8C, 0x2C808080);
        img[0x96] = tbl[0xC]; /* PS1-layout */
        img[0x97] = tbl[0xD]; /* PS1-layout */
    }
    p16(slot, 0xC, (u32)((s32)(s8)img[0xF] + (s32)(s8)img[0xD] * 2)); /* PS1-layout */
    p16(img, 0x98, 0x40);
    p32(img, 0xC8, 0);
    p32(img, 0xC4, 0);
    p32(img, 0xC0, 0);
    p32(img, 0xBC, 0);
    p8(img, 8, 1);
    p8(img, 9, 0);
    p8(img, 0xA, 0);
    p8(img, 0xB, 0);
    p16(img, 0x90, g16(img, 0x14));
    p16(img, 0x92, g16(img, 0x16));
    p16(img, 0x94, g16(img, 0x18));
}

/* The scripted draw of the second pass (m7-trynow2): rand() through the generic hook, one value per call, the calls counted. */
static s32 scripted_draw;
static unsigned scripted_calls, scripted_other;
static long long scripted_rand(int kind, long long a, long long b, long long c) {
    (void)a; (void)b; (void)c;
    if (kind != FTG_RAND) {
        scripted_other++;
        return 0;
    }
    scripted_calls++;
    return scripted_draw;
}

void functest_st17_St17_init_random_drift_motion(void) {
    static const u8 F03[] = {0, 1, 2, 3, 4, 0xFF};
    /* 8, 9, 0x80 and 0xFF are the walk arm's out-of-range path: +0x4C is kept, +0x4E and +0x50 still follow the low bit */
    static const u8 F0C[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 0x80, 0xFF};
    static const u8 F0D[] = {0, 1, 0x7F, 0x80, 0xFF, 0x30};
    static const u8 F0F[] = {0, 1, 0x7F, 0x80, 0xFF};
    static const u32 POS[] = {0, 0x1234, 0xFFFF, 0x8000, 0xE700, 0x0010};
    static u8 keep_rec[RWIN], keep_slot[SWIN], keep_tbl[0x20];
    static u8 exp_rec[RWIN], exp_slot[SWIN], tbl[0x20];
    u32 a, b, c, d, e, seed, k, bad = 0;

    memcpy(keep_rec, ps1ram + REC, RWIN);
    memcpy(keep_slot, ps1ram + SLOT, SWIN);
    memcpy(keep_tbl, ps1ram + TBL, sizeof keep_tbl);
    seed = 0x2545F491u;
    for (a = 0; a < sizeof F03; a++)
        for (b = 0; b < sizeof F0C; b++)
            for (c = 0; c < sizeof F0D; c++)
                for (d = 0; d < sizeof F0F; d++)
                    for (e = 0; e < sizeof POS / sizeof POS[0]; e++) {
                        int tail_model[3], tail_got[3];
                        u32 s = seed;

                        /* a record of noise, then the inputs */
                        for (k = 0; k < RWIN; k++) {
                            s = s * 1664525u + 1013904223u;
                            ps1ram[REC + k] = (u8)(s >> 16);
                        }
                        for (k = 0; k < SWIN; k++) {
                            s = s * 1664525u + 1013904223u;
                            ps1ram[SLOT + k] = (u8)(s >> 16);
                        }
                        for (k = 0; k < sizeof tbl; k++) {
                            s = s * 1664525u + 1013904223u;
                            tbl[k] = ps1ram[TBL + k] = (u8)(s >> 16);
                        }
                        ps1ram[REC + 3] = F03[a];
                        ps1ram[REC + 0xC] = F0C[b];
                        p16(ps1ram + REC, 0x4C, 0x7B21); /* a nonzero sentinel: kept when f0C is out of range */
                        ps1ram[REC + 0xD] = F0D[c];
                        ps1ram[REC + 0xF] = F0F[d];
                        p16(ps1ram + REC, 0x14, POS[e]);
                        p16(ps1ram + REC, 0x16, POS[(e + 1) % 6]);
                        p16(ps1ram + REC, 0x18, POS[(e + 2) % 6]);
                        seed = seed * 1103515245u + 12345u;

                        {
                            u8 img[RWIN], sl[SWIN];

                            memcpy(img, ps1ram + REC, RWIN);
                            memcpy(sl, ps1ram + SLOT, SWIN);
                            psyq_srand(seed);
                            model(img, sl, (u32)psyq_rand(), tbl);
                            memcpy(exp_rec, img, RWIN);
                            memcpy(exp_slot, sl, SWIN);
                            for (k = 0; k < 3; k++)
                                tail_model[k] = psyq_rand();
                        }

                        psyq_srand(seed);
                        st17__St17_init_random_drift_motion(ps1ram + REC, ps1ram + SLOT);
                        for (k = 0; k < 3; k++)
                            tail_got[k] = psyq_rand();
                        FT_CHECK(memcmp(ps1ram + REC, exp_rec, RWIN) == 0);
                        FT_CHECK(memcmp(ps1ram + SLOT, exp_slot, SWIN) == 0);
                        FT_CHECK(memcmp(tail_got, tail_model, sizeof tail_got) == 0);
                        if (memcmp(ps1ram + REC, exp_rec, RWIN) != 0 && bad++ < 3) {
                            for (k = 0; k < RWIN; k++)
                                if (ps1ram[REC + k] != exp_rec[k]) {
                                    fprintf(stderr, "st17 St17_init_random_drift_motion (f03 %u f0C %u): first difference at +0x%X: got 0x%02X, want 0x%02X\n", F03[a], F0C[b], k, ps1ram[REC + k], exp_rec[k]);
                                    break;
                                }
                        }
                    }
    /* Second pass (m7-trynow2, P-Q1 coverage of the register-only s16 copy of the draw that the walk arm reads). The BIOS generator gives 0..32767, so the first pass never has
     * a draw outside the copy's range; here the draw is scripted: both ends of the real range (0, 32767), their neighbours, every bit the arms mask alone and all together,
     * and synthetic draws no BIOS call returns: negative ones (-1, -2, -32768, -32767, INT_MIN and others) and positive ones past s16 (32768, 65535, 0x12348000), where
     * a signed halfword copy changes sign. The asm masks the full register (andi, or srl then andi), so the model does the same on the draw as 32 bits; exactly one rand()
     * call per run whatever f03 is, and no other hooked callee. */
    {
        static const s32 DRAWS[] = {0, 32767, 1, 32766, 0x000F, 0x0007, 0x000C, 0x0078, 0x03C0, 0x03FF, 0x7C00, 0x5555, 0x2AAA,
                                    -1, -2, -32768, -32767, -0x3C1, -0x400, -0x7FFFFFFF - 1 /* INT_MIN */, -0x7FFFFFFF, -0x8001,
                                    32768, 65535, 0x12348000, 0x7FFFFFFF, 0x7FFF8000};
        FtGenHook *old_hook = ft_gen_hook;
        u32 n;

        ft_gen_hook = scripted_rand;
        for (n = 0; n < sizeof DRAWS / sizeof DRAWS[0]; n++)
            for (a = 0; a < sizeof F03; a++)
                for (b = 0; b < sizeof F0C; b++) {
                    u8 img[RWIN], sl[SWIN];
                    u32 s = seed;

                    for (k = 0; k < RWIN; k++) {
                        s = s * 1664525u + 1013904223u;
                        ps1ram[REC + k] = (u8)(s >> 16);
                    }
                    for (k = 0; k < SWIN; k++) {
                        s = s * 1664525u + 1013904223u;
                        ps1ram[SLOT + k] = (u8)(s >> 16);
                    }
                    for (k = 0; k < sizeof tbl; k++) {
                        s = s * 1664525u + 1013904223u;
                        tbl[k] = ps1ram[TBL + k] = (u8)(s >> 16);
                    }
                    seed = seed * 1103515245u + 12345u;
                    ps1ram[REC + 3] = F03[a];
                    ps1ram[REC + 0xC] = F0C[b];
                    p16(ps1ram + REC, 0x4C, 0x7B21);
                    memcpy(img, ps1ram + REC, RWIN);
                    memcpy(sl, ps1ram + SLOT, SWIN);
                    model(img, sl, (u32)DRAWS[n], tbl);
                    scripted_draw = DRAWS[n];
                    scripted_calls = scripted_other = 0;
                    st17__St17_init_random_drift_motion(ps1ram + REC, ps1ram + SLOT);
                    FT_CHECK(scripted_calls == 1 && scripted_other == 0);
                    FT_CHECK(memcmp(ps1ram + REC, img, RWIN) == 0);
                    FT_CHECK(memcmp(ps1ram + SLOT, sl, SWIN) == 0);
                    if ((memcmp(ps1ram + REC, img, RWIN) != 0 || memcmp(ps1ram + SLOT, sl, SWIN) != 0 || scripted_calls != 1) && bad++ < 6)
                        fprintf(stderr, "st17 St17_init_random_drift_motion (scripted draw 0x%08X, f03 %u f0C %u): differs from the model, %u rand calls\n", (u32)DRAWS[n], F03[a], F0C[b],
                                scripted_calls);
                }
        ft_gen_hook = old_hook;
    }
    memcpy(ps1ram + REC, keep_rec, RWIN);
    memcpy(ps1ram + SLOT, keep_slot, SWIN);
    memcpy(ps1ram + TBL, keep_tbl, sizeof keep_tbl);
}
