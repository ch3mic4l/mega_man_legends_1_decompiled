/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the fixture, record offsets and masks derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `St0b_step_fading_matrix_effect` of the st0b overlay (src/ovl/st0b/effects_and_shots.c; the C symbol of the PC build is st0b__St0b_step_fading_matrix_effect): the per-frame step of an effect record
 * of the 0x48-byte pool (Pool_class80_records). The expectation comes from the original asm, read instruction by instruction (St0b_step_fading_matrix_effect.s of the matching build's split, 272 bytes), with h[i] the
 * halfword at 0x2C + 2 i:
 *   - h0 += h1; h2 += h0 (the new h0); then byte 3 == 0: h3 += h4, h5 += h3 (the new h3); byte 3 != 0: b = byte 0xB, byte 0xB = b - 1 when b != 0, word 0x40 = (b << 18) | (b << 10) | 0x02000000 | (b << 2);
 *   - if signed h5 < 0 or signed h0 < 0: Pool_release_small_effect(rec) (the pool's free: the record's bit goes into the pending word of its bank, masked by the bank's in-use word, byte 0 = 0) and nothing else;
 *   - else the words 0x18, 0x20, 0x28 = 0x1000, words 0x1C, 0x24 = 0; halfwords 0x28 and 0x18 = h2, halfword 0x20 = h5; byte 9 = byte 9 + 1 (wraps), and RotMatrixY(((byte 9 as stored) & 0xFF) << 7, rec + 0x18).
 *
 * Expectations. (1) By construction (neither the C nor the model): a record whose signed output h0 or h5 is negative has byte 0 = 0 and its bank's pending word (old | bit) & in-use word (bit =
 * 0x80000000 >> (index & 31)), and RotMatrixY is not called; any other record has the pool's pending words and byte 0 as before, RotMatrixY was called once with the angle ((old byte 9 + 1) & 0xFF) << 7
 * on rec + 0x18, and the words 0x18 and 0x28 are h2, the word 0x20 is h5, the words 0x1C and 0x24 are 0. (2) `sp_model()`: the asm on a shadow of the image; after the call the whole of ps1ram,
 * the scratchpad and the RotMatrixY call (its angle, its matrix address, the 0x20 matrix bytes it saw) must equal the model's. RotMatrixY is a recording double (ft_hook_RotMatrixY); the matrix it
 * saw is the diagonal (h2, h5, h2) the stores built, which the library would rotate. Model-only controls (each must differ from the asm model on at least three cases): byte 3 test inverted, byte 0xB
 * not counted down, counted down also at 0, the word shifted by 17 instead of 18, the OR of 0x02000000 dropped, the sign test of h5 only, of h0 only, byte 9 not incremented, the angle from the old
 * byte 9, the angle shifted by 6, no free, the free without the in-use mask, the middle entry from h2 instead of h5, the word 0x1C not cleared, the word 0x40 also written for byte 3 == 0, h5 not
 * advanced, the 0x28 halfword not stored. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "wraps.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st0b__St0b_step_fading_matrix_effect(void *fx);

#define POOL_OFF 0x000A3B40u /* Pool_class80_records: 64 records of 0x48 bytes */
#define BITS_OFF 0x00098838u /* Pool_class80_in_use: two in-use words */
#define PEND_OFF 0x000988C8u /* Pool_class80_pending: two pending words */
#define REC 0x48u
#define NREC 64u
#define NFLAW 17

typedef struct {
    int n;
    s32 angle;
    u32 mat_off;
    u8 mat[0x20];
} Log;

static u8 keep_ram[PS1_RAM_SIZE], exp_ram[PS1_RAM_SIZE];
static u8 keep_scr[PS1_SCRATCH_SIZE];
static Log g_log;

static u32 rd32(const u8 *p) { u32 v; memcpy(&v, p, 4); return v; }
static u16 rd16(const u8 *p) { u16 v; memcpy(&v, p, 2); return v; }
static void wr32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static void wr16(u8 *p, u16 v) { memcpy(p, &v, 2); }

static MATRIX *hook_roty(s32 r, MATRIX *m) {
    g_log.n++;
    g_log.angle = r;
    g_log.mat_off = (u32)((u8 *)m - ps1ram);
    memcpy(g_log.mat, m, 0x20);
    return m;
}

/* the asm on the image; flaw 0 is the asm, 1.. the model-only controls; the RotMatrixY call goes to lg */
static void sp_model(u8 *img, u32 off, Log *lg, unsigned flaw) {
    u8 *e = img + off;
    u16 h0, h2, h3, h5;
    u32 b, cnt;
    int neg;

    memset(lg, 0, sizeof *lg);
    /* PS1-layout: the effect record's halfwords 0x2C..0x36, bytes 3, 9, 0xB, words 0x18..0x28 and 0x40 */
    h0 = (u16)(rd16(e + 0x2C) + rd16(e + 0x2E)); /* PS1-layout */
    h2 = (u16)(rd16(e + 0x30) + h0); /* PS1-layout */
    wr16(e + 0x2C, h0); /* PS1-layout */
    wr16(e + 0x30, h2); /* PS1-layout */
    h5 = rd16(e + 0x36); /* PS1-layout */
    if (flaw == 1 ? e[3] != 0 : e[3] == 0) {
        h3 = (u16)(rd16(e + 0x32) + rd16(e + 0x34)); /* PS1-layout */
        wr16(e + 0x32, h3); /* PS1-layout */
        if (flaw != 16) {
            h5 = (u16)(h5 + h3);
            wr16(e + 0x36, h5); /* PS1-layout */
        }
        if (flaw == 15) {
            b = e[0xB]; /* PS1-layout */
            wr32(e + 0x40, (b << 18) | (b << 10) | 0x02000000u | (b << 2)); /* PS1-layout */
        }
    } else {
        b = e[0xB]; /* PS1-layout */
        if (flaw == 3 || b != 0) {
            if (flaw != 2)
                e[0xB] = (u8)(b - 1); /* PS1-layout */
        }
        wr32(e + 0x40, (b << (flaw == 4 ? 17 : 18)) | (b << 10) | (flaw == 5 ? 0u : 0x02000000u) | (b << 2)); /* PS1-layout */
    }
    neg = flaw == 6 ? (s16)h5 < 0 : flaw == 7 ? (s16)h0 < 0 : ((s16)h5 < 0 || (s16)h0 < 0);
    if (neg) {
        if (flaw != 11) {
            u32 index = (off - POOL_OFF) / REC, bank_off = (off - POOL_OFF) / 2304u * 4u;
            u32 bits = rd32(img + PEND_OFF + bank_off) | ((1u << 31) >> (index & 0x1F));

            wr32(img + PEND_OFF + bank_off, flaw == 12 ? bits : (bits & rd32(img + BITS_OFF + bank_off)));
            e[0] = 0; /* PS1-layout */
        }
        return;
    }
    wr32(e + 0x18, 0x1000); /* PS1-layout */
    wr32(e + 0x20, 0x1000); /* PS1-layout */
    wr32(e + 0x28, 0x1000); /* PS1-layout */
    if (flaw != 14)
        wr32(e + 0x1C, 0); /* PS1-layout */
    wr32(e + 0x24, 0); /* PS1-layout */
    cnt = e[9] + 1u; /* PS1-layout */
    if (flaw != 17)
        wr16(e + 0x28, h2); /* PS1-layout */
    wr16(e + 0x18, h2); /* PS1-layout */
    wr16(e + 0x20, flaw == 13 ? h2 : h5); /* PS1-layout */
    if (flaw != 8)
        e[9] = (u8)cnt; /* PS1-layout */
    lg->n = 1;
    lg->angle = (s32)(((flaw == 9 ? cnt - 1 : cnt) & 0xFFu) << (flaw == 10 ? 6 : 7));
    lg->mat_off = off + 0x18;
    memcpy(lg->mat, e + 0x18, 0x20); /* PS1-layout */
}

/* mode: 0 random halfwords, 1 both outputs positive, 2 h5 negative, 3 h0 negative */
static int run_case(const char *what, u32 seed, u32 k, u8 f3, u8 fb, u8 f9, u32 mode, unsigned seen[NFLAW + 1]) {
    static u8 alt_ram[PS1_RAM_SIZE];
    static Log exp_log, alt_log;
    u32 j, s = seed * 2654435761u + 12345u, off = POOL_OFF + k * REC, pend, bit, inuse;
    int ok = 1, freed;
    unsigned f;

#define RND() (s = s * 1664525u + 1013904223u, s >> 16)
    for (j = 0; j < PS1_RAM_SIZE; j++) /* whole image: a pattern */
        ps1ram[j] = (u8)((j * 131u + 7u + seed) >> 3);
    for (j = 0; j < 0x10; j++) { /* the pool's words: random bits */
        ps1ram[BITS_OFF + j] = (u8)RND();
        ps1ram[PEND_OFF + j] = (u8)RND();
    }
    for (j = 0; j < REC; j++)
        ps1ram[off + j] = (u8)RND();
    ps1ram[off] = 1 + (u8)(RND() % 200u); /* a live record */
    ps1ram[off + 3] = f3;
    ps1ram[off + 9] = f9;
    ps1ram[off + 0xB] = fb;
    if (mode != 0) {
        u32 h0 = mode == 3 ? 0x8000u + RND() % 0x4000u : RND() % 0x2000u, h1 = RND() % (mode == 3 ? 0x1000u : 0x2000u);
        u32 h3 = RND() % 0x400u, h4 = RND() % 0x400u, h5 = mode == 2 ? 0x8000u + RND() % 0x4000u : RND() % 0x2000u;

        wr16(ps1ram + off + 0x2C, (u16)h0); /* PS1-layout */
        wr16(ps1ram + off + 0x2E, (u16)h1); /* PS1-layout */
        wr16(ps1ram + off + 0x32, (u16)h3); /* PS1-layout */
        wr16(ps1ram + off + 0x34, (u16)h4); /* PS1-layout */
        wr16(ps1ram + off + 0x36, (u16)h5); /* PS1-layout */
    }
#undef RND
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);

    memcpy(exp_ram, keep_ram, PS1_RAM_SIZE);
    sp_model(exp_ram, off, &exp_log, 0);

    memset(&g_log, 0, sizeof g_log);
    st0b__St0b_step_fading_matrix_effect(ps1ram + off);

    if (memcmp(ps1ram, exp_ram, PS1_RAM_SIZE) != 0) {
        for (j = 0; j < PS1_RAM_SIZE; j++)
            if (ps1ram[j] != exp_ram[j]) {
                fprintf(stderr, "st0b St0b_step_fading_matrix_effect (%s, seed %u, rec %u f3 %02X fb %02X f9 %02X mode %u): first difference at ram 0x%X: got 0x%02X, want 0x%02X\n", what, seed, k, f3, fb, f9, mode, j, ps1ram[j],
                        exp_ram[j]);
                break;
            }
        ok = 0;
    }
    if (memcmp(keep_scr, g_scratch, PS1_SCRATCH_SIZE) != 0) {
        fprintf(stderr, "st0b St0b_step_fading_matrix_effect (%s): a scratchpad store\n", what);
        ok = 0;
    }
    if (memcmp(&g_log, &exp_log, sizeof g_log) != 0) {
        fprintf(stderr, "st0b St0b_step_fading_matrix_effect (%s, seed %u): RotMatrixY: %d calls, angle %d, matrix at 0x%X; want %d, %d, 0x%X (or its matrix bytes differ)\n", what, seed, g_log.n, g_log.angle, g_log.mat_off,
                exp_log.n, exp_log.angle, exp_log.mat_off);
        ok = 0;
    }

    /* (1) by construction, on the C's result */
    bit = (1u << 31) >> (k & 0x1F);
    pend = rd32(keep_ram + PEND_OFF + (k / 32) * 4);
    inuse = rd32(keep_ram + BITS_OFF + (k / 32) * 4);
    freed = (s16)rd16(ps1ram + off + 0x2C) < 0 || (s16)rd16(ps1ram + off + 0x36) < 0; /* PS1-layout */
    if (freed) {
        if (ps1ram[off] != 0 || rd32(ps1ram + PEND_OFF + (k / 32) * 4) != ((pend | bit) & inuse) || g_log.n != 0) {
            fprintf(stderr, "st0b St0b_step_fading_matrix_effect (%s, seed %u): by construction: the free of rec %u: byte 0 %02X, pending %08X want %08X, %d calls\n", what, seed, k, ps1ram[off],
                    rd32(ps1ram + PEND_OFF + (k / 32) * 4), (pend | bit) & inuse, g_log.n);
            ok = 0;
        }
    } else {
        const u8 *r = ps1ram + off;

        if (r[0] != keep_ram[off] /* PS1-layout */ || rd32(ps1ram + PEND_OFF) != rd32(keep_ram + PEND_OFF) || rd32(ps1ram + PEND_OFF + 4) != rd32(keep_ram + PEND_OFF + 4) || g_log.n != 1 ||
            g_log.angle != (s32)(((f9 + 1u) & 0xFFu) << 7) || g_log.mat_off != off + 0x18 || rd32(r + 0x18) != rd16(r + 0x30) || rd32(r + 0x28) != rd16(r + 0x30) || /* PS1-layout */
            rd32(r + 0x20) != rd16(r + 0x36) || rd32(r + 0x1C) != 0 || rd32(r + 0x24) != 0) { /* PS1-layout */
            fprintf(stderr, "st0b St0b_step_fading_matrix_effect (%s, seed %u): by construction: the matrix of rec %u or the call (%d calls, angle %d)\n", what, seed, k, g_log.n, g_log.angle);
            ok = 0;
        }
    }

    if (seen)
        for (f = 1; f <= NFLAW; f++) {
            memcpy(alt_ram, keep_ram, PS1_RAM_SIZE);
            sp_model(alt_ram, off, &alt_log, f);
            if (memcmp(alt_ram, exp_ram, PS1_RAM_SIZE) != 0 || memcmp(&alt_log, &exp_log, sizeof alt_log) != 0)
                seen[f]++;
        }
    return ok;
}

void functest_st0b_St0b_step_fading_matrix_effect(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    unsigned i, f, seen[NFLAW + 1] = {0};
    u32 s = 0x7A1C5E93u;

    FT_CHECK(old_ram != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(old_scr, g_scratch, PS1_SCRATCH_SIZE);
    ft_hook_RotMatrixY = hook_roty;
    for (i = 0; i < 1600; i++) {
        u32 seed, k, mode;
        u8 f3, fb, f9;
        char name[32];

#define NEXT() (s = s * 1664525u + 1013904223u, s >> 8)
        seed = NEXT();
        k = NEXT() % NREC;
        f3 = (NEXT() % 3u == 0) ? 0 : (u8)(1u + NEXT() % 255u);
        fb = (NEXT() % 4u == 0) ? 0 : (u8)NEXT();
        f9 = (NEXT() % 6u == 0) ? (u8)(0xF4u + NEXT() % 12u) : (u8)NEXT(); /* some wrap past 0xFF */
        mode = NEXT() % 4u;
#undef NEXT
        snprintf(name, sizeof name, "random %u", i);
        if (!run_case(name, seed, k, f3, fb, f9, mode, seen)) {
            FT_CHECK(0);
            break;
        }
    }
    ft_hook_RotMatrixY = NULL;
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st0b St0b_step_fading_matrix_effect: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    FT_CHECK(ft_hook_RotMatrixY == NULL);
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
}
