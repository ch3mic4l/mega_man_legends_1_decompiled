/* Equivalence test of the FUNCTIONAL `Light_fixed_models` (src/main/game_80037534.c): the lit-model walk of the one fixed list. The expectation comes from the original asm, read
 * instruction by instruction (Light_fixed_models.s of the matching build's split). The function calls, in this order and nothing else (it writes no memory of its own):
 *
 *   1. SetBackColor(Light_back_colour_r, Light_back_colour_g, Light_back_colour_b): three whole words, passed as they are;
 *   2. SetLightMatrix(&m): m is a 0x20-byte frame record on the stack, nine halfwords at its offsets 0x10 to 0x20 in row order, loaded unsigned (lhu) from the halfwords
 *      Light0_dir_x, Light0_dir_y, Light0_dir_z, Light1_dir_x, Light1_dir_y, Light1_dir_z, Light2_dir_x, Light2_dir_y, Light2_dir_z (the halfwords at 0x98876 and 0x9887E are skipped);
 *   3. SetColorMatrix(&m): the same nine places, each the unsigned BYTE (lbu) shifted left by 4: row 0 = Light0_colour_r, Light1_colour_r, Light2_colour_r; row 1 = Light0_colour_g,
 *      Light1_colour_g, Light2_colour_g; row 2 = Light0_colour_b, Light1_colour_b, Light2_colour_b;
 *   4. six times, for the word w at 0x801F6048 + 4*k (k = 0..5, in this order): the header address a = w & 0xFFFFFF (a KUSEG address: the top byte of the word is dropped);
 *      the header word h = the word at a; the size byte s = h & 0xFF; c = (h & 0x3F00) >> 7 (twice the count field, an even number up to 126); the items are at
 *      a + s*4 + 4 + 8*i for i = 0, 1, ... while 2*i < c, that is count-field times; Light_bake_item_faces(item address) for each, in order.
 *
 * Two independent expectations: (1) `asm_model()`, the asm's loads and calls in its order (the list loop as the asm counts it: j += 2 against c); (2) `construct()`, from the
 * description above (a nested loop over the lists and the count field). The calls are recorded by the generic hook (the three GTE set-ups are `ld --wrap`ped, Light_bake_item_faces is
 * a FUNCTEST_DOUBLES entry); the matrices are copied at the call, and the memory is compared before and after (nothing is written). Neither expectation calls the C. Synthetic
 * data in `ps1ram` at the symbols' offsets; every byte of the windows is a sentinel. */
#include "functest.h"

#include "common.h"
#include "gamehelpers.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "runtime.h"
#include "wraps.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define OFF_LIST 0x001F6048u /* DRAW_LIST_FIRST */
#define HDR_BASE 0x00140000u /* the six headers, one per 0x800 bytes (the largest: 4 + 255*4 + 63*8 + 8 = 0x4F8 bytes) */
#define HDR_STEP 0x800u
#define W1_LO 0x00098840u /* the data symbols' window: 0x98858 .. 0x98908 */
#define W1_LEN 0xD0u

enum { MAXCALLS = 3 + 6 * 64 };
typedef struct {
    int kind;
    long long a, b, c;
    s16 m[9]; /* for the two matrices */
} Call;

static Call got[MAXCALLS + 8], want[MAXCALLS + 8], want2[MAXCALLS + 8];
static int ngot;
static u8 shadow[PS1_RAM_SIZE];

static u32 rd32(const u8 *img, u32 off) {
    u32 v;
    memcpy(&v, img + off, 4);
    return v;
}
static u16 rd16(const u8 *img, u32 off) {
    u16 v;
    memcpy(&v, img + off, 2);
    return v;
}

static u32 rng_state = 0x1BADB002u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static long long hook(int kind, long long a, long long b, long long c) {
    if (ngot < MAXCALLS + 8) {
        Call *k = &got[ngot];
        int i;

        memset(k, 0, sizeof(*k));
        k->kind = kind;
        if (kind == FTG_BACKCOL) {
            k->a = a;
            k->b = b;
            k->c = c;
        } else if (kind == FTG_LIGHTM || kind == FTG_COLORM) {
            const MATRIX *m = (const MATRIX *)(intptr_t)a;

            for (i = 0; i < 9; i++)
                k->m[i] = m->m[i / 3][i % 3];
        } else if (kind == FTG_3A918) {
            k->a = (long long)((const u8 *)(intptr_t)a - ps1ram); /* the item's offset in the RAM image */
        }
    }
    ngot++;
    return 0;
}

static const u32 LIGHT_OFFS[9] = {0x98870, 0x98872, 0x98874, 0x98878, 0x9887A, 0x9887C, 0x98880, 0x98882, 0x98884};
static const u32 COLOR_OFFS[9] = {0x98858, 0x9885C, 0x98860, 0x98859, 0x9885D, 0x98861, 0x9885A, 0x9885E, 0x98862};

static void put_matrices(const u8 *img, Call *lm, Call *cm) {
    int i;

    lm->kind = FTG_LIGHTM;
    cm->kind = FTG_COLORM;
    for (i = 0; i < 9; i++) {
        lm->m[i] = (s16)rd16(img, LIGHT_OFFS[i]);
        cm->m[i] = (s16)((u32)img[COLOR_OFFS[i]] << 4);
    }
}

/* the asm, in its order; returns the number of calls */
static int asm_model(const u8 *img, Call *out) {
    int n = 0, k;
    u32 j;

    out[n].kind = FTG_BACKCOL;
    out[n].a = (s32)rd32(img, 0x98900);
    out[n].b = (s32)rd32(img, 0x98904);
    out[n].c = (s32)rd32(img, 0x98908);
    n++;
    put_matrices(img, &out[n], &out[n + 1]);
    n += 2;
    for (k = 6; k < 12; k++) {
        u32 w = rd32(img, OFF_LIST + 4u * (u32)(k - 6));
        u32 a = w & 0x00FFFFFFu;
        u32 h = rd32(img, a);
        u32 c = (h & 0x3F00u) >> 7;
        u32 item = a + (h & 0xFFu) * 4u + 4u;

        for (j = 0; j < c; j += 2, item += 8) {
            out[n].kind = FTG_3A918;
            out[n].a = (long long)item;
            n++;
        }
    }
    return n;
}

/* by construction */
static int construct(const u8 *img, Call *out) {
    int n = 0, list;
    u32 i;

    memset(out, 0, sizeof(Call));
    out[n].kind = FTG_BACKCOL;
    out[n].a = (s32)rd32(img, 0x98900);
    out[n].b = (s32)rd32(img, 0x98904);
    out[n].c = (s32)rd32(img, 0x98908);
    n++;
    memset(&out[n], 0, sizeof(Call) * 2);
    put_matrices(img, &out[n], &out[n + 1]);
    n += 2;
    for (list = 0; list < 6; list++) {
        u32 head = rd32(img, OFF_LIST + 4u * (u32)list) & 0x00FFFFFFu;
        u32 h = rd32(img, head);
        u32 count = (h >> 8) & 0x3Fu;
        u32 first = head + 4u + 4u * (h & 0xFFu);

        for (i = 0; i < count; i++) {
            memset(&out[n], 0, sizeof(Call));
            out[n].kind = FTG_3A918;
            out[n].a = (long long)(first + 8u * i);
            n++;
        }
    }
    return n;
}

static int same(const Call *x, const Call *y) {
    return x->kind == y->kind && x->a == y->a && x->b == y->b && x->c == y->c && memcmp(x->m, y->m, sizeof(x->m)) == 0;
}

/* sizes: a size byte, a count field and a top byte for each of the six; `mode` picks how the counts are chosen */
static void run_case(u32 tag, int mode) {
    u32 i, k, nw, ng, n2;
    int ok;

    for (i = 0; i < W1_LEN; i++)
        ps1ram[W1_LO + i] = (u8)rng();
    for (k = 0; k < 6; k++) {
        u32 base = HDR_BASE + k * HDR_STEP;
        u32 size, count, h, top;

        for (i = 0; i < HDR_STEP; i++)
            ps1ram[base + i] = (u8)rng();
        switch (mode) {
        case 0: /* the edges: size 0 / 1 / 255, count 0 / 1 / 63 */
            size = (u32[]){0, 1, 255, 0x80, 7, 0}[(tag + k) % 6];
            count = (u32[]){0, 1, 63, 2, 0, 31}[(tag * 3 + k) % 6];
            break;
        case 1: /* all empty */
            size = rng() & 0xFFu;
            count = 0;
            break;
        default:
            size = rng() & 0xFFu;
            count = rng() % 12u;
            break;
        }
        h = (rng() & 0xFFFFC000u) | (count << 8) | size; /* the bits 14..31 are random: only bits 0..7 and 8..13 count */
        memcpy(ps1ram + base, &h, 4);
        top = (u32[]){0x80, 0xA0, 0x00, 0x13, 0xFF, 0x80}[(rng() >> 3) % 6];
        h = (top << 24) | (((rng() & 3u) == 0 && k > 0) ? base - HDR_STEP : base); /* now and then the previous list's header again */
        memcpy(ps1ram + OFF_LIST + 4 * k, &h, 4);
    }
    memcpy(shadow + W1_LO, ps1ram + W1_LO, W1_LEN);
    memcpy(shadow + HDR_BASE, ps1ram + HDR_BASE, 6 * HDR_STEP);
    memcpy(shadow + OFF_LIST, ps1ram + OFF_LIST, 24);

    nw = (u32)asm_model(ps1ram, want);
    n2 = (u32)construct(ps1ram, want2);
    FT_CHECK(nw == n2);
    ok = 1;
    for (i = 0; i < nw && i < n2; i++)
        ok &= same(&want[i], &want2[i]);
    FT_CHECK(ok);

    ngot = 0;
    ft_gen_hook = hook;
    Light_fixed_models();
    ft_gen_hook = NULL;
    ng = (u32)ngot;

    ok = ng == nw;
    for (i = 0; ok && i < nw; i++)
        ok = same(&got[i], &want[i]);
    ok = ok && memcmp(ps1ram + W1_LO, shadow + W1_LO, W1_LEN) == 0 && memcmp(ps1ram + HDR_BASE, shadow + HDR_BASE, 6 * HDR_STEP) == 0 &&
         memcmp(ps1ram + OFF_LIST, shadow + OFF_LIST, 24) == 0;
    if (!ok) {
        fprintf(stderr, "Light_fixed_models: case %u (mode %d): %u calls, wanted %u\n", tag, mode, ng, nw);
        for (i = 0; i < nw && i < ng; i++)
            if (!same(&got[i], &want[i])) {
                fprintf(stderr, "  call %u: kind %d a 0x%llX, wanted kind %d a 0x%llX\n", i, got[i].kind, got[i].a, want[i].kind, want[i].a);
                break;
            }
    }
    FT_CHECK(ok);
}

void functest_Light_fixed_models(void) {
    u32 tag, i;

    for (tag = 0; tag < 60; tag++)
        run_case(tag, 0);
    for (tag = 100; tag < 108; tag++)
        run_case(tag, 1);
    for (i = 0; i < 600; i++)
        run_case(1000 + i, 2);
}
