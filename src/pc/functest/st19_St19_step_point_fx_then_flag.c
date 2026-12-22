/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and values derived by hand from the asm. */
/* Equivalence test of the FAKEMATCH(narrow-latch) `St19_step_point_fx_then_flag(rec)` of the st19 overlay (src/ovl/st19/near_actors_and_gun_foes.c; the C symbol of the PC build is st19__St19_step_point_fx_then_flag): the idle step of a record
 * with fA7 (the signed byte 0xA7) == -1. The asm (440 bytes), s0 = the record:
 *   - fA7 != -1: nothing. Else if the byte 0x36A is 0: Sound_queue_command_at(0x1B5, rec + 0x14) and the byte = 1.
 *   - the halfword f35E != 0: when (f35E & 3) == 0 (the sign-extended halfword): i = (byte 0x360 & 7) * 10, slot = byte D_80117B84[i], the 8 bytes D_80117B86[i..i+7] are copied (unaligned) to
 *     rec + 0x30C, then fx = Pool_take_small_effect() (the real pool allocator) and, when it is not 0: fx[0] = 5, fx[2] = 0x80, fx[3] = 0x40, fx[0xD] = byte 0x360 & 3 and the halfwords
 *     fx + 0x38/0x3A/0x3C = the halfwords rec + 0x180 + 8 * slot (+0, +2, +4) plus the halfwords rec + 0x30C/0x30E/0x310 (just copied); then f35E - 1 is stored (halfword).
 *   - f35E == 0: Player_disable_hits_if_alive() (the real one: the halfword Player_life >= 0 sets the byte D_800B55F9 = 1 and returns 1) != 0: Sce_flag_set(0x52), Sound_queue_command_at(0xA4, rec + 0x14), byte 9 + 1;
 *     else f35E = 0x78.
 *
 * Expectations. `model()` replays that on the synthetic image as a log of the three callees that are **recording doubles** (wraps.h: the per-function hook for Sound_queue_command_at and the generic hook
 * `ft_gen_hook` for Sce_flag_set; test doubles of pc_functest only) and stores into an image: the pool bookkeeping of Pool_take_small_effect (first free bit of the two words at Pool_class80_in_use, set; the
 * record's halfword 2, words 4, 8, 0xC and 0x10 cleared, byte 6 = 3) is replayed by the model itself. The C's call log and the compared ranges of ps1ram (the record and its table, the gauge and
 * flag, the pool words, the pool) must equal the model's. Model-only controls (each must differ from the asm model on at least three cases): the sound played every time, sound 0x1B4, the byte
 * set to 2, the spark gate & 7, the table index & 3, the stride 9, the copy from +3, the slot from +1, fx kind 4, 0x81, 0x41, fx[0xD] = & 7, y with f30C, f35E not stepped, f35E stepped only on
 * the spark branch, the gauge test > 0, sound 0xA5, Sce_flag_set(0x53), byte 9 + 2, the re-arm 0x79, the gate fA7 == 1, the flag not set, f35E tested as a byte, the sound at rec + 0x18, the copy
 * of only six bytes, z with f30E, the two calls of the idle exit swapped. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "ovl/stgrec.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st19__St19_step_point_fx_then_flag(StgRec *r);

#define REC 0x001F0000u
#define RECLEN 0xA00u
#define TAB 0x00117B84u   /* D_80117B84 */
#define POOLW 0x00098838u /* Pool_class80_in_use: the pool's two in-use words */
#define POOL 0x000A3B40u  /* Pool_class80_records */
#define GAUGE 0x000B521Eu /* Player_life */
#define FLAG 0x000B55F9u  /* D_800B55F9 */
#define NFLAW 27
#define MAXEV 4

enum { K_SND = 1, K_DA8C };

typedef struct {
    int kind;
    long long a, b;
} Ev;
typedef struct {
    int n;
    Ev e[MAXEV];
} Log;

static Log *curlog;

static s32 rds(const u8 *p) {
    s16 v;
    memcpy(&v, p, 2);
    return v;
}

static void wr16(u8 *p, s32 v) {
    u16 h = (u16)v;
    memcpy(p, &h, 2);
}

static u32 rd32(const u8 *p) {
    u32 v;
    memcpy(&v, p, 4);
    return v;
}

static void wr32(u8 *p, u32 v) {
    memcpy(p, &v, 4);
}

static void ev(int kind, long long a, long long b) {
    if (curlog->n < MAXEV) {
        curlog->e[curlog->n].kind = kind;
        curlog->e[curlog->n].a = a;
        curlog->e[curlog->n].b = b;
    }
    curlog->n++;
}

static u32 hoff(const void *p) {
    const u8 *b = (const u8 *)p;

    return (b >= ps1ram && b < ps1ram + PS1_RAM_SIZE) ? (u32)(b - ps1ram) : 0xFFFFFFFFu;
}

static void h_snd(s16 id, void *pos) {
    ev(K_SND, id, hoff(pos));
}

static long long gen(int kind, long long a, long long b, long long c) {
    (void)b;
    (void)c;
    if (kind == FTG_DA8C) {
        ev(K_DA8C, a, 0);
    }
    return 0;
}

/* the first free slot of the two in-use words (bit 31 - n: slot n), marked used and cleared as Pool_take_small_effect does; 0 when all 64 are used */
static u32 alloc(u8 *im) {
    int bank, i;

    for (bank = 0; bank < 2; bank++) {
        u32 w = rd32(im + POOLW + 4 * (u32)bank);

        for (i = 0; i < 32; i++) {
            if (((w >> (31 - i)) & 1u) == 0) {
                u32 fx = POOL + (u32)(bank * 32 + i) * 0x48u;

                wr32(im + POOLW + 4 * (u32)bank, w | (1u << (31 - i)));
                wr16(im + fx + 2, 0);
                wr32(im + fx + 4, 0);
                wr32(im + fx + 8, 0);
                wr32(im + fx + 0xC, 0);
                im[fx + 6] = 3;
                wr32(im + fx + 0x10, 0);
                return fx;
            }
        }
    }
    return 0;
}

/* the asm on the image `im`; flaw 0 = the asm */
static void model(u8 *im, unsigned flaw, Log *l) {
    u8 *r = im + REC;
    s32 f35e;
    unsigned fa7 = r[0xA7]; /* PS1-layout */

    l->n = 0;
    curlog = l;
    if (flaw == 21 ? fa7 != 1 : fa7 != 0xFF) {
        return;
    }
    if (r[0x36A] == 0 || flaw == 1) { /* PS1-layout */
        ev(K_SND, flaw == 2 ? 0x1B4 : 0x1B5, REC + (flaw == 24 ? 0x18u : 0x14u));
        r[0x36A] = flaw == 3 ? 2 : 1; /* PS1-layout */
    }
    f35e = rds(r + 0x35E); /* PS1-layout */
    if (flaw == 23 ? (f35e & 0xFF) != 0 : f35e != 0) {
        if ((f35e & (flaw == 4 ? 7 : 3)) == 0) {
            u32 i = ((u32)r[0x360] & (flaw == 5 ? 3u : 7u)) * (flaw == 6 ? 9u : 10u); /* PS1-layout */
            u32 slot = im[TAB + i + (flaw == 8 ? 1u : 0u)], fx;
            u32 n = flaw == 25 ? 6u : 8u;

            memcpy(r + 0x30C, im + TAB + i + (flaw == 7 ? 3u : 2u), n); /* PS1-layout */
            fx = alloc(im);
            if (fx != 0) {
                u8 *p = im + fx;
                const u8 *v = r + 0x180 + 8 * slot; /* PS1-layout */

                p[0] = flaw == 9 ? 4 : 5; /* PS1-layout */
                p[2] = flaw == 10 ? 0x81 : 0x80; /* PS1-layout */
                p[3] = flaw == 11 ? 0x41 : 0x40; /* PS1-layout */
                p[0xD] = (u8)(r[0x360] & (flaw == 12 ? 7 : 3)); /* PS1-layout */
                /* PS1-layout: test-side byte views of the record */
                wr16(p + 0x38, rds(v) + rds(r + 0x30C));
                /* PS1-layout: test-side byte views of the record */
                wr16(p + 0x3A, rds(v + 2) + rds(r + (flaw == 13 ? 0x30Cu : 0x30Eu)));
                /* PS1-layout: test-side byte views of the record */
                wr16(p + 0x3C, rds(v + 4) + rds(r + (flaw == 26 ? 0x30Eu : 0x310u)));
            }
        }
        if (flaw != 14 && (flaw != 15 || (f35e & 3) == 0)) {
            wr16(r + 0x35E, f35e - 1); /* PS1-layout */
        }
    } else {
        s32 g = rds(im + GAUGE);

        if (flaw == 16 ? g > 0 : g >= 0) {
            if (flaw != 22) {
                im[FLAG] = 1;
            }
            if (flaw == 27) {
                ev(K_SND, flaw == 17 ? 0xA5 : 0xA4, REC + 0x14);
                ev(K_DA8C, 0x52, 0);
            } else {
                ev(K_DA8C, flaw == 18 ? 0x53 : 0x52, 0);
                ev(K_SND, flaw == 17 ? 0xA5 : 0xA4, REC + 0x14);
            }
            r[9] = (u8)(r[9] + (flaw == 19 ? 2 : 1)); /* PS1-layout */
        } else {
            wr16(r + 0x35E, flaw == 20 ? 0x79 : 0x78); /* PS1-layout */
        }
    }
}

static int same_log(const Log *a, const Log *b) {
    int i;

    if (a->n != b->n) {
        return 0;
    }
    for (i = 0; i < a->n && i < MAXEV; i++) {
        if (a->e[i].kind != b->e[i].kind || a->e[i].a != b->e[i].a || a->e[i].b != b->e[i].b) {
            return 0;
        }
    }
    return 1;
}

/* the compared ranges of ps1ram */
static const struct {
    u32 off, len;
} RANGE[] = {{REC, RECLEN}, {TAB, 0x50}, {POOLW, 8}, {POOL, 64 * 0x48}, {GAUGE, 2}, {FLAG, 1}};
#define NRANGE ((int)(sizeof(RANGE) / sizeof(RANGE[0])))

static void snap(u8 *dst, const u8 *src) {
    int k;

    for (k = 0; k < NRANGE; k++) {
        memcpy(dst + RANGE[k].off, src + RANGE[k].off, RANGE[k].len);
    }
}

static int same_ranges(const u8 *a, const u8 *b) {
    int k;

    for (k = 0; k < NRANGE; k++) {
        if (memcmp(a + RANGE[k].off, b + RANGE[k].off, RANGE[k].len) != 0) {
            return 0;
        }
    }
    return 1;
}

void functest_st19_St19_step_point_fx_then_flag(void) {
    static const s32 f35es[] = {0, 4, 8, 1, 2, 3, 0x100, 0x104, 0x78, -4, -1, 0x7FFC, -32768, 12, 0, 0x200, 0x10, 5};
    static const s32 gauges[] = {0, -1, 1, 0x7FFF, -32768, 0x1234, -0x1234};
    static const u32 fa7s[] = {0xFF, 0xFF, 0xFF, 0x01, 0x7F, 0x00, 0xFE, 0x80};
    u8 *saved = malloc(PS1_RAM_SIZE), *exp = malloc(PS1_RAM_SIZE), *alt = malloc(PS1_RAM_SIZE);
    u32 s = 0x10720Cu;
    unsigned selected_rows = 0;
    int diff[NFLAW + 1] = {0};
    int c, f;

    FT_CHECK(saved != NULL && exp != NULL && alt != NULL);
    if (saved == NULL || exp == NULL || alt == NULL) {
        free(saved);
        free(exp);
        free(alt);
        return;
    }
    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    ft_gen_hook = gen;
    ft_hook_Sound_queue_command_at = h_snd;

    for (c = 0; c < 618; c++) {
        Log lg, ml, cl;
        int k;

        for (k = 0; k < (int)RECLEN; k += 4) { /* the record and its vectors: noise */
            s = s * 1664525u + 1013904223u;
            wr32(ps1ram + REC + k, s);
        }
        for (k = 0; k < 0x50; k += 4) { /* the table */
            s = s * 1664525u + 1013904223u;
            wr32(ps1ram + TAB + k, s);
        }
        for (k = 0; k < 8; k++) { /* the slot bytes (entry byte 0, and byte 1 for flaw 8) index the 11 SVECTORs at rec + 0x180 */
            ps1ram[TAB + 10 * k] %= 11;
            ps1ram[TAB + 10 * k + 1] %= 11;
        }
        s = s * 1664525u + 1013904223u;
        ps1ram[REC + 0xA7] = (u8)fa7s[(s >> 20) % 8u];
        if (c % 4 != 3) {
            ps1ram[REC + 0xA7] = 0xFF;
        }
        s = s * 1664525u + 1013904223u;
        ps1ram[REC + 0x36A] = (c % 3 == 0) ? (u8)(s >> 24) : 0;
        s = s * 1664525u + 1013904223u;
        wr16(ps1ram + REC + 0x35E, f35es[(s >> 20) % 18u]);
        s = s * 1664525u + 1013904223u;
        wr16(ps1ram + GAUGE, gauges[(s >> 20) % 7u]);
        ps1ram[FLAG] = 0;
        s = s * 1664525u + 1013904223u;
        {
            u32 w0 = s, w1;

            s = s * 1664525u + 1013904223u;
            w1 = s;
            switch (c % 7) {
            case 0: /* a full pool */
                w0 = w1 = 0xFFFFFFFFu;
                break;
            case 1: /* the first bank full */
                w0 = 0xFFFFFFFFu;
                break;
            case 2: /* an empty pool */
                w0 = w1 = 0;
                break;
            case 3: /* one free slot, last of the first bank */
                w0 = 0xFFFFFFFEu;
                break;
            case 4: /* one free slot, the very last */
                w0 = 0xFFFFFFFFu;
                w1 = 0xFFFFFFFEu;
                break;
            default:
                break;
            }
            wr32(ps1ram + POOLW, w0);
            wr32(ps1ram + POOLW + 4, w1);
        }
        if (c >= 600) {
            ps1ram[REC + 0xA7] = 0xFF;
            wr16(ps1ram + REC + 0x35E, 4);
            ps1ram[REC + 0x360] = (u8)(0xF8 + c - 600);
        }
        if (c >= 608) { /* the u8 row copy's extremes (P-Q1, m7-pointrow1): row 0 from 0x08 and row 7 from 0xFF (the high
                         * byte at 0x361 stays noise), point slots 0, 10, 11 (past the named vectors) and 255 (rec + 0x978);
                         * 608..615 with a free pool, 616..617 with a full one (the failed allocation) */
            static const u8 slots[] = {0, 10, 11, 255};
            int k = c - 608;
            int row = (k & 1) ? 7 : 0;

            ps1ram[REC + 0xA7] = 0xFF;
            wr16(ps1ram + REC + 0x35E, 8);
            ps1ram[REC + 0x360] = (u8)((k & 1) ? 0xFF : 0x08);
            ps1ram[TAB + 10 * row] = slots[(k >> 1) & 3];
            wr32(ps1ram + POOLW, k >= 8 ? 0xFFFFFFFFu : 0);
            wr32(ps1ram + POOLW + 4, k >= 8 ? 0xFFFFFFFFu : 0);
        }
        if (ps1ram[REC + 0xA7] == 0xFF && rds(ps1ram + REC + 0x35E) != 0 &&
            (rds(ps1ram + REC + 0x35E) & 3) == 0) {
            selected_rows |= 1u << (ps1ram[REC + 0x360] & 7);
        }
        memcpy(exp, ps1ram, PS1_RAM_SIZE);

        model(exp, 0, &lg);
        memcpy(alt, ps1ram, PS1_RAM_SIZE);
        for (f = 1; f <= NFLAW; f++) {
            snap(alt, ps1ram);
            model(alt, (unsigned)f, &ml);
            if (!same_log(&lg, &ml) || !same_ranges(alt, exp)) {
                diff[f]++;
            }
        }

        cl.n = 0;
        curlog = &cl;
        st19__St19_step_point_fx_then_flag((StgRec *)(ps1ram + REC));
        FT_CHECK(same_log(&lg, &cl));
        FT_CHECK(same_ranges(ps1ram, exp));
        memcpy(ps1ram, saved, PS1_RAM_SIZE);
    }
    for (f = 1; f <= NFLAW; f++) {
        FT_CHECK(diff[f] >= 3);
    }
    FT_CHECK(selected_rows == 0xFFu);
    ft_gen_hook = NULL;
    ft_hook_Sound_queue_command_at = NULL;
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
    free(saved);
    free(exp);
    free(alt);
}
