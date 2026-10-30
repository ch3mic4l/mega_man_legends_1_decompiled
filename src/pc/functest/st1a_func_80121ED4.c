/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets and values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `func_80121ED4(rec)` of the st1a overlay (src/ovl/st1a/text_8011C870.c; the C symbol of the PC build is st1a__func_80121ED4): a record
 * handler that, with every field a byte offset of the record:
 *   state (0x0A) -= 1 as a byte, and when it reaches 0 func_800318D8(rec) is called (the pool release, doubled here by ft_hook_pool, which logs the record as a RAM offset);
 *   f09 (0x09) += 1 as a byte;  f6E (0x6E, signed halfword) -= 0x200, then clamped to 0x1000 above and to 0 below;
 *   the words 0x8C..0x9C are 0x200, 0, 0x200, 0, 0x200 (a matrix of halfwords: 0x200 on the diagonal), rotated about Y by f09 << 8 (the libgte HLE RotMatrixY, which runs for real);
 *   if f03 (0x03) is 0 the halfword at 0xAE drops by 0x80 (as a halfword);  the matrix is scaled by the vector (0x1000, f6E, 0x1000) (the HLE ScaleMatrix, for real);
 *   with c = f6E >> 5 (arithmetic) the word 0xB4 is c | (c << 8 | 0x02000000) | (c << 16).
 *
 * Expectations. `model()` replays that on the synthetic record: it copies the 0x100 bytes of the record, applies the byte and halfword updates, builds the matrix in a local MATRIX from the
 * record's own 32 bytes at 0x8C after the five word stores, runs RotMatrixY and ScaleMatrix on it (libgte is tested against Redux by `make pc-gtemat`), copies it back, and gives the
 * record and whether func_800318D8 was called; the whole of ps1ram must equal the C's afterwards and the call log (kind, record offset) must match. The cases walk the state edges (0, 1, 2, 0xFF),
 * the f09 wrap, the f6E edges around 0x200, 0x1200 and the halfword wrap, f03 zero and not, and noise in every other byte of the record (the old matrix at 0x8C is overwritten at its start and 0xAC.. is untouched).
 * Model-only controls (each must differ from the asm model on at least three cases): the upper clamp at 0xF00, no lower clamp, f6E - 0x201, the angle shift 7, the old f09 as the angle, the vector (f6E, 0x1000, 0x1000),
 * z = 0x1001, the 0xAE drop 0x81, 0xAE dropped regardless of f03, no 0x02000000, c = f6E >> 4, the call when state != 0, the call at state 2 (before the decrement), f09 + 2, the diagonal 0x201, no RotMatrixY, no ScaleMatrix. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "wraps.h"
#include "ovl/stgrec.h"
#include "psyq/libgte.h"

#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

void st1a__func_80121ED4(StgRec *rec);

#define REC 0x001F0000u /* the record */
#define RECSZ 0x100
#define NFLAW 17
#define TAB_OFF 0x00092348u /* libgte's quarter-wave table (1025 halfwords): zero in the test's RAM, 4096 * sin(2 pi i / 4096) is written there */
#define MAXCALL 4

typedef struct {
    int n;
    u32 off[MAXCALL];
} Calls;

static Calls *cur_calls;

static void wr32(u8 *p, u32 v) {
    memcpy(p, &v, 4);
}

static void wr16(u8 *p, u32 v) {
    u16 h = (u16)v;
    memcpy(p, &h, 2);
}

static u32 rd16(const u8 *p) {
    u16 v;
    memcpy(&v, p, 2);
    return v;
}

static void h_pool(int kind, long long a) {
    FT_CHECK(kind == FTP_18D8);
    if (cur_calls->n < MAXCALL) {
        cur_calls->off[cur_calls->n] = (u32)((u8 *)(intptr_t)a - ps1ram);
    }
    cur_calls->n++;
}

/* the asm on the record bytes r (a copy of the RAM image's record); flaw 0 = the asm; the pool call goes into `calls` */
static void model(u8 *r, int flaw, Calls *calls) {
    MATRIX m;
    VECTOR v;
    u32 st, f6e, c, diag = flaw == 15 ? 0x201u : 0x200u, angle;
    s32 f6;

    calls->n = 0;
    angle = r[0x09]; /* PS1-layout */
    st = (r[0x0A] - 1u) & 0xFFu; /* PS1-layout */
    r[0x0A] = (u8)st; /* PS1-layout */
    if (flaw == 10 ? st != 0 : (flaw == 11 ? st == 1 : st == 0)) {
        calls->off[calls->n++] = REC;
    }
    r[0x09] = (u8)(r[0x09] + (flaw == 12 ? 2 : 1)); /* PS1-layout */
    if (flaw != 4) {
        angle = r[0x09]; /* PS1-layout */
    }
    f6e = (rd16(r + 0x6E) - (flaw == 2 ? 0x201u : 0x200u)) & 0xFFFFu; /* PS1-layout */
    f6 = (s16)f6e;
    if (f6 > (flaw == 1 ? 0xF00 : 0x1000)) {
        f6 = 0x1000;
    }
    if (f6 < 0 && flaw != 3) {
        f6 = 0;
    }
    wr16(r + 0x6E, (u32)f6); /* PS1-layout */
    wr32(r + 0x8C, diag); /* PS1-layout */
    wr32(r + 0x90, 0); /* PS1-layout */
    wr32(r + 0x94, diag); /* PS1-layout */
    wr32(r + 0x98, 0); /* PS1-layout */
    wr32(r + 0x9C, diag); /* PS1-layout */
    memcpy(&m, r + 0x8C, sizeof(m)); /* PS1-layout */
    if (flaw != 16) {
        RotMatrixY((s32)(angle << (flaw == 5 ? 7 : 8)), &m);
    }
    v.vx = flaw == 6 ? f6 : 0x1000;
    v.vy = flaw == 6 ? 0x1000 : f6;
    v.vz = flaw == 7 ? 0x1001 : 0x1000;
    v.pad = 0;
    if (flaw == 9 || r[0x03] == 0) { /* PS1-layout */
        /* PS1-layout: fAE at 0xAE */
        wr16(r + 0xAE, rd16(r + 0xAE) - (flaw == 8 ? 0x81u : 0x80u));
    }
    if (flaw != 17) {
        ScaleMatrix(&m, &v);
    }
    memcpy(r + 0x8C, &m, sizeof(m)); /* PS1-layout */
    c = (u32)(f6 >> (flaw == 13 ? 4 : 5));
    wr32(r + 0xB4, c | ((c << 8) | (flaw == 14 ? 0u : 0x02000000u)) | (c << 16)); /* PS1-layout */
}

static int same_calls(const Calls *a, const Calls *b) {
    return a->n == b->n && memcmp(a->off, b->off, sizeof(u32) * (size_t)(a->n < MAXCALL ? a->n : MAXCALL)) == 0;
}

void functest_st1a_func_80121ED4(void) {
    u8 *saved = malloc(PS1_RAM_SIZE), *exp = malloc(PS1_RAM_SIZE);
    u32 s = 0x121ED4u;
    int diff[NFLAW + 1] = {0};
    u8 old_table[2050];
    int c, f;

    FT_CHECK(saved != NULL && exp != NULL);
    if (saved == NULL || exp == NULL) {
        free(saved);
        free(exp);
        return;
    }
    memcpy(old_table, ps1ram + TAB_OFF, sizeof(old_table));
    for (c = 0; c < 1025; c++) {
        wr16(ps1ram + TAB_OFF + 2 * c, (u32)(s32)lround(4096.0 * sin((double)c * 2.0 * M_PI / 4096.0)));
    }
    memcpy(saved, ps1ram, PS1_RAM_SIZE);

    for (c = 0; c < 700; c++) {
        static const u32 states[] = {0, 1, 2, 3, 0xFF, 0x80};
        static const u32 f6es[] = {0x0200, 0x0201, 0x01FF, 0, 1, 0x1200, 0x1201, 0x11FF, 0x8000, 0x8200, 0x7FFF, 0x7E00, 0x7E01, 0xFFFF, 0x0400, 0x0F00, 0x0F01, 0x1000};
        static const u32 f09s[] = {0, 1, 0xFE, 0xFF, 0x7F, 0x80};
        Calls got, want, wcalls;
        u8 rec[RECSZ];
        int k;

        for (k = 0; k < RECSZ; k += 4) { /* noise over the record */
            s = s * 1664525u + 1013904223u;
            wr32(ps1ram + REC + k, s);
        }
        s = s * 1664525u + 1013904223u;
        ps1ram[REC + 0x0A] = (u8)(c % 3 == 2 ? s >> 24 : states[(u32)c % 6u]);
        ps1ram[REC + 0x09] = (u8)(c % 4 == 3 ? s >> 16 : f09s[(u32)c % 6u]);
        ps1ram[REC + 0x03] = (u8)(c % 2 == 0 ? 0 : (s >> 8) | 1u);
        wr16(ps1ram + REC + 0x6E, c % 5 == 4 ? s >> 3 : f6es[(u32)(c / 2) % 18u]);
        memcpy(exp, ps1ram, PS1_RAM_SIZE);

        memcpy(rec, ps1ram + REC, RECSZ);
        model(rec, 0, &want);
        memcpy(exp + REC, rec, RECSZ);
        for (f = 1; f <= NFLAW; f++) {
            memcpy(rec, ps1ram + REC, RECSZ);
            model(rec, f, &wcalls);
            if (!same_calls(&want, &wcalls) || memcmp(rec, exp + REC, RECSZ) != 0) {
                diff[f]++;
            }
        }

        got.n = 0;
        cur_calls = &got;
        ft_hook_pool = h_pool;
        st1a__func_80121ED4((StgRec *)(ps1ram + REC));
        ft_hook_pool = NULL;
        FT_CHECK(same_calls(&want, &got));
        FT_CHECK(memcmp(ps1ram, exp, PS1_RAM_SIZE) == 0);
        memcpy(ps1ram, saved, PS1_RAM_SIZE);
    }
    for (f = 1; f <= NFLAW; f++) {
        FT_CHECK(diff[f] >= 3);
    }
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
    memcpy(ps1ram + TAB_OFF, old_table, sizeof(old_table));
    free(saved);
    free(exp);
}
