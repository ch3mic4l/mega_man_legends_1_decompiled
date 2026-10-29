/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `func_8010DEF4` of the st13 overlay (src/ovl/st13/text_80104F90.c; the C symbol of the PC build is st13__func_8010DEF4): an actor record's colour fade plus the exit.
 * The asm (func_8010DEF4.s of the matching build's split, 340 bytes), in order, s0 = the record:
 *   - when the signed byte at +0xA6 is 0: halfword +0x382 = 0x20, then func_8010D928(rec) (an INCLUDE_ASM callee of the overlay; this test replaces its weak closure stub by a recording double);
 *   - when byte +3 is 2: b0, b1, b2 = bytes +0x64, +0x65, +0x66; halfword 0x15E = (b0 & 0x1F) | ((b1 & 0x1F) << 5) | ((b2 & 0x1F) << 10); the halfword is read back and or-ed with 0xFFFF8000 (bit 15 set);
 *     byte 0x66 = b2 + 1; when the signed byte at 0x66 is >= 0x10: halfword 0x15E = (or-ed halfword) & 0x7FFF, byte 0x66 = 0x10, and when the signed byte at 0x64 is not 0x10: byte 0x64 = it + 4, byte 0x65 = it + 4;
 *   - when the signed byte at +0xA7 is -1: byte +3 == 2: byte +9 = 8, byte +0xA = 0; else byte +0xCA &= 0xFD, halfword +0x44 = 0x50, byte +9 = 0, halfword +0x382 = 0x10, byte +0x386 = 0x3C, byte +0xCB = 0, byte +0xCA |= 0x80.
 *
 * Expectations. (1) `model()`: the asm above in its order on an image of ps1ram; the callee is a recording double: one log record (its argument as a RAM offset, a snapshot of the record at the call).
 * The C's call log and the whole of ps1ram must equal the model's. (2) By construction (independent of the model): literal rows of the call, the fade (f15E, the three bytes) and the exit.
 * Model-only controls (each must differ from the asm model on at least three cases): the +0xA6 test inverted, no +0x382 store, the fade on state != 2, bit 15 not set, bit 15 not cleared, byte 0x66 not held
 * at 0x10, +0x65 not stepped, the test ">= 0x11", the test unsigned, the shift 4 for b1, +0x64 stepped by 5, the +0xA7 test inverted, +9 = 9 in state 2, no +0xA clear, no +0xCA mask, +0x44 = 0x51, no +9 clear,
 * +0x382 = 0x11, +0x386 = 0x3D, no +0xCA bit 7, no +0xCB clear. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "ovl/stgrec.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st13__func_8010DEF4(StgRec *rec);

#define REC 0x001F0000u /* the record */
#define SZ_R 0x400u
#define NFLAW 21
#define MAXCALL 4

typedef struct {
    long long v;
    u8 rec[SZ_R];
} Call;
typedef struct {
    int n;
    Call c[MAXCALL];
} Log;

static Log mlog, clog;
static u8 pat_ram[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE], img[PS1_RAM_SIZE], alt[PS1_RAM_SIZE];
static u8 keep_scr[PS1_SCRATCH_SIZE];
static int active;

static u32 rd16(const u8 *p) { u16 h; memcpy(&h, p, 2); return h; }
static void wr16(u8 *p, u32 v) { u16 h = (u16)v; memcpy(p, &h, 2); }

static u32 hoff(const void *p) {
    const u8 *b = (const u8 *)p;

    return (b >= ps1ram && b < ps1ram + PS1_RAM_SIZE) ? (u32)(b - ps1ram) : 0xFFFFFFFFu;
}

static void log_call(Log *l, const u8 *ram, long long a) {
    if (l->n < MAXCALL) {
        Call *r = &l->c[l->n];

        memset(r, 0, sizeof *r);
        r->v = a;
        memcpy(r->rec, ram + REC, SZ_R);
    }
    l->n++;
}

/* the C's callee: a strong definition replaces the weak closure stub of the INCLUDE_ASM function (as st03_func_80100BF8.c does) */
void st13__func_8010D928(StgRec *rec);
void st13__func_8010D928(StgRec *rec) {
    if (!active) {
        fprintf(stderr, "st13 func_8010D928: called outside the func_8010DEF4 test\n");
        abort();
    }
    log_call(&clog, ps1ram, hoff(rec));
}

/* the asm on the image `im`; flaw 0 is the asm, 1.. the model-only controls */
static void model(u8 *im, Log *l, unsigned flaw) {
    u8 *r = im + REC;
    u32 b0, b1, b2, v1, packed, nb2;

    if (flaw == 1 ? ((s8)r[0xA6] != 0) : ((s8)r[0xA6] == 0)) { /* PS1-layout */
        if (flaw != 2)
            wr16(r + 0x382, 0x20); /* PS1-layout */
        log_call(l, im, REC);
    }
    if (flaw == 3 ? (r[3] != 2) : (r[3] == 2)) { /* PS1-layout */
        b0 = r[0x64]; /* PS1-layout */
        b1 = r[0x65]; /* PS1-layout */
        b2 = r[0x66]; /* PS1-layout */
        nb2 = (b2 + 1) & 0xFF;
        packed = (b0 & 0x1F) | ((b1 & 0x1F) << (flaw == 10 ? 4 : 5)) | ((b2 & 0x1F) << 10);
        v1 = (packed | (flaw == 4 ? 0u : 0x8000u)) & 0xFFFF;
        r[0x66] = (u8)nb2; /* PS1-layout */
        wr16(r + 0x15E, v1); /* PS1-layout */
        if (flaw == 9 ? ((nb2 & 0xFF) >= 0x10) : flaw == 8 ? ((s8)nb2 >= 0x11) : ((s8)nb2 >= 0x10)) {
            wr16(r + 0x15E, flaw == 5 ? v1 : (v1 & 0x7FFF)); /* PS1-layout */
            if (flaw != 6)
                r[0x66] = 0x10; /* PS1-layout */
            if ((s8)r[0x64] != 0x10) { /* PS1-layout */
                r[0x64] = (u8)((s8)r[0x64] + (flaw == 11 ? 5 : 4)); /* PS1-layout */
                if (flaw != 7)
                    r[0x65] = (u8)(b1 + 4); /* PS1-layout */
            }
        }
    }
    if (flaw == 12 ? ((s8)r[0xA7] != -1) : ((s8)r[0xA7] == -1)) { /* PS1-layout */
        if (r[3] == 2) { /* PS1-layout */
            r[9] = flaw == 13 ? 9 : 8; /* PS1-layout */
            if (flaw != 14)
                r[0xA] = 0; /* PS1-layout */
        } else {
            if (flaw != 15)
                r[0xCA] &= 0xFD; /* PS1-layout */
            wr16(r + 0x44, flaw == 16 ? 0x51 : 0x50); /* PS1-layout */
            if (flaw != 17)
                r[9] = 0; /* PS1-layout */
            wr16(r + 0x382, flaw == 18 ? 0x11 : 0x10); /* PS1-layout */
            r[0x386] = flaw == 19 ? 0x3D : 0x3C; /* PS1-layout */
            if (flaw != 20)
                r[0xCA] |= 0x80; /* PS1-layout */
            if (flaw != 21)
                r[0xCB] = 0; /* PS1-layout */
        }
    }
}

typedef struct {
    u8 fa6, fa7, f03, b9, bA, fca, fcb, b386;
    u16 f44, f382, f15e;
    u8 b0, b1, b2;
} In;

static int run_case(const char *what, u32 seed, const In *in, unsigned seen[NFLAW + 2]) {
    int ok = 1;
    unsigned f;
    u32 k;

    memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
    for (k = 0; k < SZ_R; k++)
        ps1ram[REC + k] = (u8)((k * 29u + seed) >> 2);
    ps1ram[REC + 0xA6] = in->fa6;         /* PS1-layout */
    ps1ram[REC + 0xA7] = in->fa7;         /* PS1-layout */
    ps1ram[REC + 3] = in->f03;            /* PS1-layout */
    ps1ram[REC + 9] = in->b9;             /* PS1-layout */
    ps1ram[REC + 0xA] = in->bA;           /* PS1-layout */
    ps1ram[REC + 0xCA] = in->fca;         /* PS1-layout */
    ps1ram[REC + 0xCB] = in->fcb;         /* PS1-layout */
    ps1ram[REC + 0x386] = in->b386;       /* PS1-layout */
    wr16(ps1ram + REC + 0x44, in->f44);   /* PS1-layout */
    wr16(ps1ram + REC + 0x382, in->f382); /* PS1-layout */
    wr16(ps1ram + REC + 0x15E, in->f15e); /* PS1-layout */
    ps1ram[REC + 0x64] = in->b0;          /* PS1-layout */
    ps1ram[REC + 0x65] = in->b1;          /* PS1-layout */
    ps1ram[REC + 0x66] = in->b2;          /* PS1-layout */
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);

    memcpy(img, keep_ram, PS1_RAM_SIZE);
    mlog.n = 0;
    model(img, &mlog, 0);
    FT_CHECK(memcmp(ps1ram, keep_ram, PS1_RAM_SIZE) == 0);

    clog.n = 0;
    active = 1;
    st13__func_8010DEF4((StgRec *)(ps1ram + REC));
    active = 0;

    if (clog.n != mlog.n || memcmp(clog.c, mlog.c, sizeof(Call) * (size_t)(mlog.n < MAXCALL ? mlog.n : MAXCALL)) != 0) {
        fprintf(stderr, "st13 func_8010DEF4 (%s): the call log differs (%d calls, model %d)\n", what, clog.n, mlog.n);
        ok = 0;
    }
    if (memcmp(ps1ram, img, PS1_RAM_SIZE) != 0) {
        for (k = 0; k < PS1_RAM_SIZE; k++)
            if (ps1ram[k] != img[k]) {
                fprintf(stderr, "st13 func_8010DEF4 (%s): first difference at ram 0x%X: got 0x%02X, want 0x%02X\n", what, k, ps1ram[k], img[k]);
                break;
            }
        ok = 0;
    }
    if (memcmp(keep_scr, g_scratch, PS1_SCRATCH_SIZE) != 0) {
        fprintf(stderr, "st13 func_8010DEF4 (%s): a scratchpad store\n", what);
        ok = 0;
    }

    if (seen)
        for (f = 1; f <= NFLAW; f++) {
            Log al;

            al.n = 0;
            memcpy(alt, keep_ram, PS1_RAM_SIZE);
            model(alt, &al, f);
            if (memcmp(alt, img, PS1_RAM_SIZE) != 0 || al.n != mlog.n || memcmp(al.c, mlog.c, sizeof(Call) * (size_t)(mlog.n < MAXCALL ? mlog.n : MAXCALL)) != 0)
                seen[f]++;
        }
    return ok;
}

/* written by hand from the description above */
typedef struct {
    In in;
    int calls;
    u16 o382, o44, o15e;
    u8 o9, oA, oCA, oCB, o386, o0, o1, o2;
} Lit;

static const Lit lits[] = {
    /* A: +0xA6 == 0, state 1, +0xA7 = 0: +0x382 = 0x20 and the callee runs; nothing else changes */
    {{0, 0, 1, 9, 0x03, 0x55, 0x11, 0x3, 0x1234, 0x7777, 0x4321, 1, 2, 3},
     1, 0x0020, 0x1234, 0x4321, 9, 0x03, 0x55, 0x11, 3, 1, 2, 3},
    /* B: +0xA6 != 0 (negative as a signed byte), +0xA7 = 1: nothing is done */
    {{0x80, 1, 1, 9, 0x03, 0x55, 0x11, 3, 0x1234, 0x7777, 0x4321, 1, 2, 3},
     0, 0x7777, 0x1234, 0x4321, 9, 0x03, 0x55, 0x11, 3, 1, 2, 3},
    /* C: the exit, state != 2: +0xCA 0x55 -> 0x55 & 0xFD | 0x80 = 0xD5, +0x44 = 0x50, +9 = 0, +0x382 = 0x10, +0x386 = 0x3C, +0xCB = 0 */
    {{1, 0xFF, 1, 9, 0x03, 0x55, 0x11, 3, 0x1234, 0x7777, 0x4321, 1, 2, 3},
     0, 0x0010, 0x0050, 0x4321, 0, 0x03, 0xD5, 0, 0x3C, 1, 2, 3},
    /* D: the exit, state 2: +9 = 8, +0xA = 0; the fade ran first (1 | 2 << 5 | 3 << 10 = 0x0C41, | 0x8000; +0x66 = 4) */
    {{1, 0xFF, 2, 9, 0x03, 0x55, 0x11, 3, 0x1234, 0x7777, 0x4321, 1, 2, 3},
     0, 0x7777, 0x1234, 0x8C41, 8, 0, 0x55, 0x11, 3, 1, 2, 4},
    /* E: +0xA7 = -2, no exit; +0x66 + 1 = 0x10: bit 15 cleared, +0x66 held, +0x64 and +0x65 stepped by 4 */
    {{1, 0xFE, 2, 9, 0x03, 0x55, 0x11, 3, 0x1234, 0x7777, 0x4321, 5, 6, 0x0F},
     0, 0x7777, 0x1234, 0x3CC5, 9, 0x03, 0x55, 0x11, 3, 9, 10, 0x10},
    /* F: +0x64 already 0x10: no step */
    {{1, 0xFE, 2, 9, 0x03, 0x55, 0x11, 3, 0x1234, 0x7777, 0x4321, 0x10, 6, 0x0F},
     0, 0x7777, 0x1234, 0x3CD0, 9, 0x03, 0x55, 0x11, 3, 0x10, 6, 0x10},
    /* G: +0x66 + 1 = 0x80, negative as a signed byte: no limit, bit 15 stays */
    {{1, 0xFE, 2, 9, 0x03, 0x55, 0x11, 3, 0x1234, 0x7777, 0x4321, 5, 6, 0x7F},
     0, 0x7777, 0x1234, 0xFCC5, 9, 0x03, 0x55, 0x11, 3, 5, 6, 0x80},
    /* H: +0xA6 == 0, +0xA7 = -1, state 1: the callee runs, then the exit arm sets +0x382 = 0x10 over the 0x20 */
    {{0, 0xFF, 1, 9, 0x03, 0x55, 0x11, 3, 0x1234, 0x7777, 0x4321, 1, 2, 3},
     1, 0x0010, 0x0050, 0x4321, 0, 0x03, 0xD5, 0, 0x3C, 1, 2, 3},
};

static u32 rnd_next(u32 *s) {
    *s = *s * 1664525u + 1013904223u;
    return *s >> 8;
}

void functest_st13_func_8010DEF4(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    unsigned i, f, b, seen[NFLAW + 2] = {0};
    u32 k, s = 0x2B71E4D9u;

    FT_CHECK(old_ram != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(old_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (k = 0; k < PS1_RAM_SIZE; k++)
        pat_ram[k] = (u8)((k * 131u + 7u) >> 3);
    for (i = 0; i < sizeof lits / sizeof lits[0]; i++) {
        char name[32];
        const u8 *r = ps1ram + REC;
        const Lit *L = &lits[i];

        snprintf(name, sizeof name, "row %u", i);
        FT_CHECK(run_case(name, 0x40u + i, &L->in, NULL));
        if (clog.n != L->calls || rd16(r + 0x382) != L->o382 || rd16(r + 0x44) != L->o44 || rd16(r + 0x15E) != L->o15e || r[9] != L->o9 || r[0xA] != L->oA || r[0xCA] != L->oCA || r[0xCB] != L->oCB || r[0x386] != L->o386 || r[0x64] != L->o0 || r[0x65] != L->o1 || r[0x66] != L->o2) { /* PS1-layout */
            fprintf(stderr, "st13 func_8010DEF4 (%s): by construction: calls %d/%d, f382 %04X/%04X, f44 %04X/%04X, f15E %04X/%04X, +9 %02X/%02X, +A %02X/%02X, +CA %02X/%02X, +CB %02X/%02X, +386 %02X/%02X, bytes %02X %02X %02X / %02X %02X %02X (got/want)\n", name, clog.n, L->calls, /* PS1-layout */
                    /* PS1-layout: r +0x382, 0x44, 0x15E, 9, 0xA, 0xCA, 0xCB, 0x386, 0x64..0x66 */
                    rd16(r + 0x382), L->o382, rd16(r + 0x44), L->o44, rd16(r + 0x15E), L->o15e, r[9], L->o9, r[0xA], L->oA, r[0xCA], L->oCA, r[0xCB], L->oCB, r[0x386], L->o386, r[0x64], r[0x65], r[0x66], L->o0, L->o1, L->o2); /* PS1-layout */
            FT_CHECK(0);
        }
    }
    for (i = 0; i < 4000; i++) {
        char name[32];
        unsigned v[3];
        In in;

#define NEXT() rnd_next(&s)
        for (b = 0; b < 3; b++) {
            u32 pick = NEXT() % 6u;

            v[b] = pick == 0 ? 0x0Eu + NEXT() % 4u : pick == 1 ? 0x7Eu + NEXT() % 4u : pick == 2 ? 0xFCu + NEXT() % 4u : pick == 3 ? 0x0Cu + NEXT() % 8u : (u8)NEXT();
        }
        if (NEXT() % 4u == 0)
            v[2] = 0x0Fu;
        in.b0 = (u8)v[0];
        in.b1 = (u8)v[1];
        in.b2 = (u8)v[2];
        in.fa6 = NEXT() % 2u == 0 ? 0 : (u8)NEXT();
        in.fa7 = NEXT() % 3u == 0 ? 0xFFu : (u8)NEXT();
        in.f03 = NEXT() % 2u == 0 ? 2 : (u8)(NEXT() % 5u);
        in.b9 = (u8)NEXT();
        in.bA = (u8)NEXT();
        in.fca = (u8)NEXT();
        in.fcb = NEXT() % 3u == 0 ? (u8)(0xB0u + NEXT() % 8u) : (u8)(NEXT() % 0xB4u);
        in.b386 = (u8)NEXT();
        in.f44 = (u16)NEXT();
        in.f382 = (u16)NEXT();
        in.f15e = (u16)NEXT();
        snprintf(name, sizeof name, "random %u", i);
        FT_CHECK(run_case(name, (u32)NEXT(), &in, seen));
#undef NEXT
    }
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st13 func_8010DEF4: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
}
