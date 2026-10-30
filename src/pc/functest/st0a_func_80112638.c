/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the fixture, record offsets and values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `func_80112638(rec)` of the st0a overlay (src/ovl/st0a/text_8010F1F0.c; the C symbol of the PC build is st0a__func_80112638): a velocity step of a stage record.
 * The asm, in its order, on the record r (r+N = the byte offset N), with the signed halfwords v0 = r+0x44, v1 = r+0x46, v2 = r+0x48 and the increments a0 = r+0x4C, a1 = r+0x4E, a2 = r+0x50:
 *   - v0 += a0, v1 += a1, v2 += a2 (each sum truncated to 16 bits by the store);
 *   - each v is clamped to -0x6000 (if below) or 0x6000 (if above);
 *   - the words r+0x1C, r+0x20, r+0x24 get v0 << 8, v1 << 8, v2 << 8 added (v sign-extended, wrapping mod 2^32);
 *   - the position halfwords r+0x14..r+0x18 are stored back to themselves (no change).
 * `model()` replays that on a copy of the fixture image; the whole image must be equal to what the C leaves.
 * Model-only controls: each flawed copy of the model must differ from the asm model on at least three cases (see FLAW below). */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st0a__func_80112638(StgRec *rec);

#define REC 0x001F0000u
#define SZ_REC 0x100u
#define NFLAW 15

static u32 rdu16(const u8 *p) {
    u16 v;
    memcpy(&v, p, 2);
    return v;
}

static void wr16(u8 *p, u32 v) {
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

typedef struct {
    s16 v[3];  /* r+0x44, 0x46, 0x48 */
    s16 a[3];  /* r+0x4C, 0x4E, 0x50 */
    u32 w[3];  /* r+0x1C, 0x20, 0x24 */
} Case;

static void load(u8 *img, const Case *c) {
    u8 *r = img + REC;
    int i;

    memset(r, 0x77, SZ_REC);
    for (i = 0; i < 3; i++) {
        wr16(r + 0x44 + 2 * (u32)i, (u32)c->v[i]); /* PS1-layout */
        wr16(r + 0x4C + 2 * (u32)i, (u32)c->a[i]); /* PS1-layout */
        wr32(r + 0x1C + 4 * (u32)i, c->w[i]); /* PS1-layout */
    }
}

/* the asm on the image `img` (ps1ram offsets), flaw 0 = the asm */
static void model(u8 *img, int flaw) {
    u8 *r = img + REC;
    s32 v[3];
    u32 a[3];
    int i;

    for (i = 0; i < 3; i++) {
        a[i] = rdu16(r + 0x4C + 2 * (u32)i); /* PS1-layout */
    }
    if (flaw == 1) {
        a[1] = a[0];
    }
    if (flaw == 10) {
        u32 t = a[1];

        a[1] = a[2];
        a[2] = t;
    }
    for (i = 0; i < 3; i++) {
        v[i] = (s16)rdu16(r + 0x44 + 2 * (u32)i); /* PS1-layout */
        if (!(flaw == 13 && i == 2)) {
            v[i] = (s16)(v[i] + (s32)a[i]);
        }
        if (flaw == 7 && i == 2) {
            wr16(r + 0x44 + 2 * (u32)i, (u32)v[i]); /* PS1-layout */
            continue;
        }
        if (v[i] < -0x6000) {
            v[i] = flaw == 2 ? -0x5FFF : -0x6000;
        } else if (v[i] > 0x6000) {
            v[i] = flaw == 3 ? 0x5FFF : 0x6000;
        }
        wr16(r + 0x44 + 2 * (u32)i, (u32)v[i]); /* PS1-layout */
    }
    for (i = 0; i < 3; i++) {
        u32 w = rd32(r + 0x1C + 4 * (u32)i); /* PS1-layout */
        u32 s = (u32)v[flaw == 5 && i == 0 ? 1 : (flaw == 6 && i == 2 ? 1 : i)];
        unsigned sh = flaw == 4 ? 7u : (flaw == 12 && i == 2 ? 9u : 8u);

        if (flaw == 9) {
            s = (u16)s;
        }
        if (flaw == 8 && i == 1) {
            continue;
        }
        if (flaw == 14 && i == 0) {
            w = 0;
        }
        wr32(r + 0x1C + 4 * (u32)i, w + (s << sh)); /* PS1-layout */
    }
    if (flaw == 11) {
        u32 x = rdu16(r + 0x14); /* PS1-layout */

        wr16(r + 0x14, x + 1); /* PS1-layout */
    }
    if (flaw == 15) {
        r[0x52] = 0; /* PS1-layout */
    }
}

static s32 rnd_s16(u32 *s) {
    static const s16 pick[] = {0, 1, -1, 0x6000, -0x6000, 0x5FFF, -0x5FFF, 0x6001, -0x6001, 0x7FFF, -0x8000, 0x3000, -0x3000};

    *s = *s * 1664525u + 1013904223u;
    return ((*s >> 16) & 1u) ? pick[(*s >> 20) % 13u] : (s16)(*s >> 8);
}

void functest_st0a_func_80112638(void) {
    u8 *saved = malloc(PS1_RAM_SIZE), *exp = malloc(PS1_RAM_SIZE), *tmp = malloc(PS1_RAM_SIZE);
    u32 s = 0x112638u;
    int diff[NFLAW + 1] = {0};
    int c, f;

    FT_CHECK(saved != NULL && exp != NULL && tmp != NULL);
    if (saved == NULL || exp == NULL || tmp == NULL) {
        free(saved);
        free(exp);
        free(tmp);
        return;
    }
    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    for (c = 0; c < 600; c++) {
        Case cs;
        int i;

        for (i = 0; i < 3; i++) {
            cs.v[i] = (s16)rnd_s16(&s);
            cs.a[i] = (s16)rnd_s16(&s);
            s = s * 1664525u + 1013904223u;
            cs.w[i] = ((s >> 16) & 1u) ? s : (u32)(s16)(s >> 8);
        }

        memcpy(exp, saved, PS1_RAM_SIZE);
        load(exp, &cs);
        model(exp, 0);
        for (f = 1; f <= NFLAW; f++) {
            memcpy(tmp, saved, PS1_RAM_SIZE);
            load(tmp, &cs);
            model(tmp, f);
            if (memcmp(tmp + REC, exp + REC, SZ_REC) != 0) {
                diff[f]++;
            }
        }

        load(ps1ram, &cs);
        st0a__func_80112638((StgRec *)(ps1ram + REC));
        FT_CHECK(memcmp(ps1ram, exp, PS1_RAM_SIZE) == 0);
        memcpy(ps1ram, saved, PS1_RAM_SIZE);
    }
    for (f = 1; f <= NFLAW; f++) {
        FT_CHECK(diff[f] >= 3);
    }
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
    free(saved);
    free(exp);
    free(tmp);
}
