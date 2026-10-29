/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the fixture, record offsets and values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `func_8010BECC(rec)` of the st0a overlay (src/ovl/st0a/text_80108794.c; the C symbol of the PC build is st0a__func_8010BECC): the set-up of a stage record.
 * The asm, in its order, on the record r (r+N = the byte offset N), b = r+0x440:
 *   - r[0] |= 0x42 (in the delay slot of the call); func_8002F9C4(r, 0);
 *   - word r+0x158 := 0x02800280, word r+0x15C := 0x280, halfword r+0x15E := 0; the halfwords r+0x186+8*i := 0x4210 for i = 14 down to 0;
 *   - word r+0x64 := 0, then the halfwords r+0x64 := 0xC, r+0x66 := 0x400, r+0x56 := 0xC00, r+0x54 := 0, r+0x58 := 0, and the words r+0x44, r+0x48 := 0
 *     (the word store at r+0x64 is overwritten by the halfwords after it: the final image cannot show it);
 *   - the halfword b+0 := 0x180C, b+0xF2 := 0, the words b+4, 8, 0x14, 0x18, 0x50, 0x54, 0x60, 0x64, 0x80, 0x84 := 0, the halfwords b+0x40, b+0xF6 := 0,
 *     the words b+0xEC, b+0xE8 := 0, the words b+0x90+0x10*i and b+0x94+0x10*i := 0 for i = 0..5;
 *   - func_80036478(b+0x24, 0, -0x320); the halfword b+0x42 := 0xC00, b+0x44 := (h(r+0x56) + 0xC00) & 0xFFF;
 *   - T := the word D_8009884C (a PS1 address of a table of words); e := the word T[r[2]]; v := e[0xE] << 5; b+0xF0 := 0, b+0xF4 := v, b+0x46 := v;
 *   - e := T[r[2]] again (D_8009884C and r[2] are read a second time); w := e[8] << 5; the halfword r+0x6E := w, the word r+0x78 := 0, the word r+0x10 := 0,
 *     the halfwords r+0xB0, r+0xB2 := w, b+0xF8 := the halfword r+0x6E read back; r[8] := 1, r[9] := 0, the halfword r+0xA := 0 (in the delay slot of the call);
 *   - func_800322A8(r, 0, 0); func_8010C0A0(r).
 *
 * Expectations. `model()` replays that on a copy of the record (the first SZ_WIN bytes) and logs the four callee calls with a snapshot of the record at each, so the order of the stores
 * against the calls shows. The C runs with **recording doubles** (wraps.h, ft_gen_hook; test doubles of pc_functest only) for the three main-code callees and for the overlay's C
 * function func_8010C0A0 (tools/pc/configure_pc.py, FUNCTEST_OVL_DOUBLES). The fixture is the word D_8009884C (ps1ram) pointing to one of two tables of 8 words, each a PS1 address of
 * one of 16 type records of random bytes. The call logs and the whole RAM image (the record, and everything outside it untouched) must be equal.
 * Model-only controls: each flawed copy of the model must differ from the asm model on at least three cases (see FLAW below). */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st0a__func_8010BECC(StgRec *rec);

#define REC 0x001F0000u
#define SZ_WIN 0x600u
#define DREF 0x0009884Cu /* D_8009884C */
#define TBL 0x001F1000u  /* two tables of 8 words at +0 and +0x100 */
#define TYP 0x001F2000u  /* 16 type records of 0x20 bytes */
#define NFLAW 51
#define MAXCALL 5

typedef struct {
    int kind;
    long long v[3];
    u8 snap[SZ_WIN];
} Call;

typedef struct {
    u32 n;
    Call c[MAXCALL];
} Log;

typedef struct {
    u8 r0, r2, junk;
    int tab;       /* which table D_8009884C points to */
    u8 ent[2][8];  /* the type record of each table entry */
    u8 typ[16][0x20];
} Case;

static Log *g_log;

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

static void log_call(Log *l, int kind, long long a, long long b, long long c, const u8 *win) {
    if (l->n < MAXCALL) {
        Call *k = &l->c[l->n];

        k->kind = kind;
        k->v[0] = a;
        k->v[1] = b;
        k->v[2] = c;
        memcpy(k->snap, win, SZ_WIN);
    }
    l->n++;
}

static u32 hoff(const void *p) {
    const u8 *b = (const u8 *)p;

    if (b == NULL) {
        return 0;
    }
    return (b >= ps1ram && b < ps1ram + PS1_RAM_SIZE) ? (u32)(b - ps1ram) : 0xFFFFFFFFu;
}

static long long gen(int kind, long long a, long long b, long long c) {
    long long ao = hoff((const void *)(intptr_t)a);

    if (kind == FTG_F9C4) {
        log_call(g_log, kind, ao, hoff((const void *)(intptr_t)b), c, ps1ram + REC);
    } else if (kind == FTG_6478 || kind == FTG_22A8 || kind == FTG_ST0A_C0A0) {
        log_call(g_log, kind, ao, b, c, ps1ram + REC);
    }
    return 0;
}

static void write_fixture(u8 *img, const Case *c) {
    int t, i;

    memcpy(img + TYP, c->typ, sizeof(c->typ));
    for (t = 0; t < 2; t++) {
        for (i = 0; i < 8; i++) {
            wr32(img + TBL + t * 0x100 + i * 4, PS1_A(img + TYP + 0x20u * c->ent[t][i]));
        }
    }
    wr32(img + DREF, PS1_A(img + TBL + c->tab * 0x100));
}

static void load(u8 *w, const Case *c) {
    memset(w, c->junk, SZ_WIN);
    w[0] = c->r0; /* PS1-layout */
    w[2] = c->r2; /* PS1-layout */
}

/* the byte at `off` of the type record that entry r[2] of the table D_8009884C names, read from the image `world` */
static u32 type_byte(const u8 *world, const u8 *r, u32 off, int flaw) {
    u32 tbl = rd32(world + DREF) & 0x1FFFFFu;
    u32 idx = flaw == 49 ? r[2] * 2u : r[2]; /* PS1-layout */
    u32 e = rd32(world + tbl + idx * 4) & 0x1FFFFFu;

    return world[e + off];
}

/* the asm on the record copy `w` (offset 0 = REC), the tables read from `world`; flaw 0 = the asm */
static void model(u8 *w, const u8 *world, int flaw, Log *l) {
    u8 *r = w;
    u8 *b = w + 0x440; /* PS1-layout */
    s32 i;
    s32 v, x;

    l->n = 0;
    memset(l->c, 0, sizeof(l->c));
    if (flaw != 44) {
        r[0] |= flaw == 1 ? 0x40 : flaw == 2 ? 0x62 : 0x42; /* PS1-layout */
    }
    log_call(l, FTG_F9C4, REC, flaw == 3 ? 4 : 0, 0, w);
    if (flaw == 44) {
        r[0] |= 0x42; /* PS1-layout */
    }
    wr32(r + 0x158, flaw == 4 ? 0x02800208u : 0x02800280u); /* PS1-layout */
    wr32(r + 0x15C, flaw == 5 ? 0x28u : 0x280u); /* PS1-layout */
    wr16(r + 0x15E, flaw == 6 ? 1 : 0); /* the word store above already leaves this halfword 0 */ /* PS1-layout */
    for (i = flaw == 7 ? 13 : 14; i >= 0; i--) {
        wr16(r + 0x186 + i * (flaw == 9 ? 6 : 8), flaw == 8 ? 0x4211u : 0x4210u); /* PS1-layout */
    }
    wr32(r + 0x64, 0); /* PS1-layout */
    wr16(r + 0x64, flaw == 10 ? 0xD : 0xC); /* PS1-layout */
    wr16(r + 0x66, flaw == 11 ? 0x401u : 0x400u); /* PS1-layout */
    wr16(r + 0x56, flaw == 12 ? 0xC01u : 0xC00u); /* PS1-layout */
    if (flaw != 13) {
        wr16(r + 0x54, 0); /* PS1-layout */
    }
    if (flaw != 14) {
        wr16(r + 0x58, 0); /* PS1-layout */
    }
    if (flaw != 15) {
        wr32(r + 0x44, 0); /* PS1-layout */
    }
    if (flaw != 16) {
        wr32(r + 0x48, 0); /* PS1-layout */
    }
    wr16(b, flaw == 17 ? 0x180Du : 0x180Cu);
    if (flaw != 18) {
        wr16(b + 0xF2, 0); /* PS1-layout */
    }
    {
        static const u32 words[] = {0x4, 0x8, 0x14, 0x18, 0x50, 0x54, 0x60, 0x64, 0x80, 0x84};
        int n;

        for (n = 0; n < 10; n++) {
            if (!(flaw == 19 && n == 9) && !(flaw == 50 && n == 4) && !(flaw == 51 && n == 0)) {
                wr32(b + words[n], 0);
            }
        }
    }
    if (flaw != 20) {
        wr16(b + 0x40, 0); /* PS1-layout */
    }
    if (flaw != 21) {
        wr16(b + 0xF6, 0); /* PS1-layout */
    }
    wr32(b + 0xEC, 0); /* PS1-layout */
    if (flaw != 22) {
        wr32(b + 0xE8, 0); /* PS1-layout */
    }
    for (i = 0; i < (flaw == 23 ? 5 : 6); i++) {
        wr32(b + 0x90 + 0x10 * i, 0); /* PS1-layout */
        if (flaw != 24) {
            wr32(b + 0x94 + 0x10 * i, 0); /* PS1-layout */
        }
    }
    log_call(l, FTG_6478, REC + 0x440 + (flaw == 25 ? 0x20u : 0x24u), 0, flaw == 26 ? (u32)-0x321 : (u32)-0x320, w);
    wr16(b + 0x42, flaw == 27 ? 0xC01u : 0xC00u); /* PS1-layout */
    x = (s32)(rdu16(r + 0x56) + (flaw == 29 ? 0x800u : 0xC00u)); /* PS1-layout */
    wr16(b + 0x44, (u32)x & (flaw == 28 ? 0xFFFFu : 0xFFFu)); /* PS1-layout */
    v = (s32)(type_byte(world, r, flaw == 30 ? 8 : 0xE, flaw) * (flaw == 31 ? 16u : 32u));
    wr16(b + 0xF0, 0); /* PS1-layout */
    if (flaw != 32) {
        wr16(b + 0xF4, (u32)v); /* PS1-layout */
    }
    if (flaw != 33) {
        wr16(b + 0x46, (u32)v); /* PS1-layout */
    }
    x = (s32)(type_byte(world, r, flaw == 34 ? 0xE : 8, flaw) * (flaw == 35 ? 64u : 32u));
    if (flaw != 36) {
        wr16(r + 0x6E, (u32)x); /* PS1-layout */
    }
    if (flaw != 37) {
        wr32(r + 0x78, 0); /* PS1-layout */
    }
    if (flaw != 38) {
        wr32(r + 0x10, 0); /* PS1-layout */
    }
    if (flaw != 39) {
        wr16(r + 0xB0, (u32)x); /* PS1-layout */
    }
    if (flaw != 40) {
        wr16(r + 0xB2, (u32)x); /* PS1-layout */
    }
    wr16(b + 0xF8 /* PS1-layout */, flaw == 41 ? (u32)v : rdu16(r + 0x6E) /* PS1-layout */);
    r[8] = flaw == 42 ? 2 : 1; /* PS1-layout */
    r[9] = flaw == 43 ? 1 : 0; /* PS1-layout */
    wr16(r + 0xA, flaw == 45 ? 1 : 0); /* PS1-layout */
    if (flaw == 46) {
        log_call(l, FTG_ST0A_C0A0, REC, 0, 0, w);
    }
    log_call(l, FTG_22A8, REC, 0, flaw == 47 ? 1 : 0, w);
    if (flaw != 46 && flaw != 48) {
        log_call(l, FTG_ST0A_C0A0, REC, 0, 0, w);
    }
}

static int same_log(const Log *a, const Log *b) {
    return a->n == b->n && memcmp(a->c, b->c, sizeof(a->c)) == 0;
}

static u32 rnd(u32 *s) {
    *s = *s * 1664525u + 1013904223u;
    return *s >> 8;
}

void functest_st0a_func_8010BECC(void) {
    u8 *saved = malloc(PS1_RAM_SIZE);
    u8 *exp = malloc(SZ_WIN), *tmp = malloc(SZ_WIN);
    Log *lg = malloc(sizeof(Log)), *ml = malloc(sizeof(Log)), *cl = malloc(sizeof(Log));
    Case *cs = malloc(sizeof(Case));
    u32 s = 0x10BECCu;
    int diff[NFLAW + 1] = {0};
    int c, f, ok = saved && exp && tmp && lg && ml && cl && cs;

    FT_CHECK(ok);
    if (!ok) {
        goto out;
    }
    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    for (c = 0; c < 500; c++) {
        int t, i;

        memset(cs, 0, sizeof(*cs));
        cs->r0 = (u8)rnd(&s);
        cs->r2 = (u8)(rnd(&s) % 8u);
        cs->junk = (u8)rnd(&s);
        cs->tab = (int)(rnd(&s) & 1u);
        for (t = 0; t < 2; t++) {
            for (i = 0; i < 8; i++) {
                cs->ent[t][i] = (u8)(rnd(&s) % 16u);
            }
        }
        for (t = 0; t < 16; t++) {
            for (i = 0; i < 0x20; i++) {
                cs->typ[t][i] = (u8)rnd(&s);
            }
        }

        write_fixture(ps1ram, cs);
        load(exp, cs);
        model(exp, ps1ram, 0, lg);
        for (f = 1; f <= NFLAW; f++) {
            load(tmp, cs);
            model(tmp, ps1ram, f, ml);
            if (!same_log(lg, ml) || memcmp(tmp, exp, SZ_WIN) != 0) {
                diff[f]++;
            }
        }

        load(ps1ram + REC, cs);
        memset(cl, 0, sizeof(*cl));
        g_log = cl;
        ft_gen_hook = gen;
        st0a__func_8010BECC((StgRec *)(ps1ram + REC));
        ft_gen_hook = NULL;
        FT_CHECK(same_log(lg, cl));
        FT_CHECK(memcmp(ps1ram + REC, exp, SZ_WIN) == 0);
        memcpy(ps1ram + REC, saved + REC, SZ_WIN);
        memcpy(ps1ram + TBL, saved + TBL, 0x200);
        memcpy(ps1ram + TYP, saved + TYP, 16 * 0x20);
        memcpy(ps1ram + DREF, saved + DREF, 4);
        FT_CHECK(memcmp(ps1ram, saved, PS1_RAM_SIZE) == 0);
    }
    for (f = 1; f <= NFLAW; f++) {
        FT_CHECK(diff[f] >= 3);
    }
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
out:
    free(saved);
    free(exp);
    free(tmp);
    free(lg);
    free(ml);
    free(cl);
    free(cs);
}
