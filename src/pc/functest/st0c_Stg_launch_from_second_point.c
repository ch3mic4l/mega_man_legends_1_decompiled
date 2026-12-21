/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the fixture, record offsets and values derived by hand from the asm. */
/* Equivalence test of the MATCHING `Stg_launch_from_second_point(rec)` of the st0c overlay (src/ovl/st0c/turning_and_leashed_actors.c; the C symbol of the PC build is st0c__Stg_launch_from_second_point): a record's
 * launch from its second point. It drives the two word clears at +0x8 and +0xC that the C writes through STG_SET_BYTE_QUAD (m7-stgapply13 r1, D16) and checks all eight bytes.
 * The asm, in its order, on the record r (r+N = the byte offset N), p := r+0x188 (the second SVECTOR of r+0x180), q := r+0x190 (the third):
 *   - fx := Pool_take_small_effect() (an effect slot, or NULL); fx != NULL: fx+0 := 5, fx+2 := 0x80, fx+3 := 0x40, the 8 bytes fx+0x38 := the 8 bytes at p, Stage_pickup_drop_first(r, r+0x180);
 *   - Contact_clear_carry_links(r as a PS1 address);
 *   - r+0 := 1, r+2 := 0, r+3 := 1, r+4 := 1, the words r+8 and r+0xC := 0, the 8 bytes r+0x14 := the 8 bytes at q,
 *     the words r+0x1C, r+0x20 and r+0x24 := the halfwords p+0, p+2 and p+4 (signed) shifted left by 16, Actor_move_by_heading(r, -0x300, -0x400, 0);
 *   - the rotation is copied onto itself (no change).
 *
 * Expectations. `model()` replays that on a copy of the fixture image and logs the callee calls; the C runs with recording doubles (wraps.h; test doubles of pc_functest only) for
 * Pool_take_small_effect (ft_hook_debris: the case's slot or NULL), Stage_pickup_drop_first (the generic hook), Contact_clear_carry_links (ft_hook_pool, FTP_REF) and Actor_move_by_heading. The call logs (kind and
 * arguments, a pointer as its RAM offset) and the whole image must be equal. The fixture fills r+8..r+0xF with non-zero bytes, so a missed or narrowed clear shows.
 * Model-only controls (negative): each flawed copy of the model must differ from the asm model on at least three cases (FLAW below; flaws 9-13 are the eight cleared bytes). */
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

void st0c__Stg_launch_from_second_point(StgRec *rec);

#define REC 0x001F0000u
#define FX 0x001F0800u
#define SZ_WIN 0xC00u /* from REC: the record, a gap and the slot */
#define NFLAW 22
#define MAXCALL 5

enum { K_ALLOC = 1, K_HAND, K_REF, K_MOVE };

typedef struct {
    int kind;
    long long v[4];
} Call;

typedef struct {
    u32 n;
    Call c[MAXCALL];
} Log;

typedef struct {
    int slot;      /* Pool_take_small_effect answers the slot (1) or NULL (0) */
    u8 state[8];   /* r+8..r+0xF before the call */
    s16 pts[12];   /* the points r+0x180, r+0x188 and r+0x190 */
} Case;

static Log *g_log;
static const Case *g_c;

static void wr16(u8 *p, u32 v) {
    u16 h = (u16)v;
    memcpy(p, &h, 2);
}

static void wr32(u8 *p, u32 v) {
    memcpy(p, &v, 4);
}

static void log_call(Log *l, int kind, long long a, long long b, long long c, long long d) {
    if (l->n < MAXCALL) {
        Call *k = &l->c[l->n];

        k->kind = kind;
        k->v[0] = a;
        k->v[1] = b;
        k->v[2] = c;
        k->v[3] = d;
    }
    l->n++;
}

static void load(u8 *img, const Case *c) {
    int i;

    memset(img + REC, 0x77, SZ_WIN);
    memcpy(img + REC + 8, c->state, 8);
    for (i = 0; i < 12; i++) {
        wr16(img + REC + 0x180 + 2 * (u32)i, (u32)c->pts[i]); /* PS1-layout */
    }
}

/* the asm on the image `img` (ps1ram offsets), flaw 0 = the asm */
static void model(u8 *img, const Case *c, int flaw, Log *l) {
    u8 *r = img + REC;
    u8 *fx = img + FX;
    u8 *p = r + (flaw == 1 ? 0x190u : 0x188u); /* PS1-layout */
    u8 *q = r + (flaw == 2 ? 0x188u : 0x190u); /* PS1-layout */
    s32 vx = (s16)(p[0] | ((u32)p[1] << 8)); /* PS1-layout */
    s32 vy = (s16)(p[2] | ((u32)p[3] << 8)); /* PS1-layout */
    s32 vz = (s16)(p[4] | ((u32)p[5] << 8)); /* PS1-layout */

    l->n = 0;
    memset(l->c, 0, sizeof(l->c));
    log_call(l, K_ALLOC, 0, 0, 0, 0);
    if (c->slot) {
        fx[0] = flaw == 3 ? 4 : 5; /* PS1-layout */
        fx[2] = 0x80; /* PS1-layout */
        fx[3] = flaw == 4 ? 0x80 : 0x40; /* PS1-layout */
        memcpy(fx + 0x38, p, flaw == 5 ? 6 : 8); /* PS1-layout */
        log_call(l, K_HAND, REC, REC + (flaw == 6 ? 0x188u : 0x180u), 0, 0);
    }
    if (flaw != 7) {
        log_call(l, K_REF, (s32)PS1_A(ps1ram + REC), 0, 0, 0);
    }
    r[0] = 1; /* PS1-layout */
    r[2] = flaw == 8 ? 1 : 0; /* PS1-layout */
    r[3] = 1; /* PS1-layout */
    r[4] = 1; /* PS1-layout */
    if (flaw == 9) {
        r[8] = 0; /* PS1-layout: one byte instead of the word */
    } else if (flaw == 10) {
        wr16(r + 8, 0); /* PS1-layout: one halfword instead of the word */
    } else if (flaw != 11) {
        wr32(r + 8, 0); /* PS1-layout */
    }
    if (flaw == 12) {
        r[0xC] = 0; /* PS1-layout */
    } else if (flaw != 13) {
        wr32(r + 0xC, 0); /* PS1-layout */
    }
    memcpy(r + 0x14, q, flaw == 14 ? 6 : 8); /* PS1-layout */
    wr32(r + 0x1C, flaw == 15 ? (u32)vy << 16 : (flaw == 16 ? (u32)vx : (u32)vx << 16)); /* PS1-layout */
    wr32(r + 0x20, flaw == 17 ? (u32)vz << 16 : (u32)vy << 16); /* PS1-layout */
    wr32(r + 0x24, flaw == 18 ? (u32)(u16)vz : (u32)vz << 16); /* PS1-layout */
    log_call(l, K_MOVE, REC, flaw == 19 ? -0x400 : -0x300, flaw == 20 ? -0x300 : -0x400, flaw == 21 ? 1 : 0);
    if (flaw == 22) {
        r[0xA] = 1; /* PS1-layout: the state byte set instead of cleared */
    }
}

static long long h_debris(int kind, long long a, long long b, long long c) {
    (void)a;
    (void)b;
    (void)c;
    FT_CHECK(kind == FTG_31618);
    log_call(g_log, K_ALLOC, 0, 0, 0, 0);
    return g_c->slot ? (long long)(intptr_t)(ps1ram + FX) : 0;
}

static long long h_gen(int kind, long long a, long long b, long long c) {
    (void)c;
    FT_CHECK(kind == FTG_47148);
    log_call(g_log, K_HAND, (u8 *)(intptr_t)a - ps1ram, (u8 *)(intptr_t)b - ps1ram, 0, 0);
    return 0;
}

static void h_pool(int kind, long long a) {
    FT_CHECK(kind == FTP_REF);
    log_call(g_log, K_REF, (s32)a, 0, 0, 0);
}

static void h_move(u8 *rec, s32 a, s32 b, s32 c) {
    log_call(g_log, K_MOVE, rec - ps1ram, a, b, c);
}

static int same_log(const Log *a, const Log *b) {
    return a->n == b->n && memcmp(a->c, b->c, sizeof(a->c)) == 0;
}

static s32 rnd_s16(u32 *s) {
    static const s16 pick[] = {0, 1, -1, 5, -5, 0x7FFF, -0x8000, 0x123, -0x321};

    *s = *s * 1664525u + 1013904223u;
    return ((*s >> 16) & 1u) ? pick[(*s >> 20) % 9u] : (s16)(*s >> 8);
}

void functest_st0c_Stg_launch_from_second_point(void) {
    u8 *saved = malloc(PS1_RAM_SIZE), *exp = malloc(PS1_RAM_SIZE), *tmp = malloc(PS1_RAM_SIZE);
    u32 s = 0x10A5B0u;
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
    for (c = 0; c < 400; c++) {
        Case cs;
        Log lg, ml, cl;
        int i;

        memset(&cs, 0, sizeof(cs));
        s = s * 1664525u + 1013904223u;
        cs.slot = (int)((s >> 16) % 3u) != 0;
        for (i = 0; i < 8; i++) {
            s = s * 1664525u + 1013904223u;
            cs.state[i] = (u8)((s >> 24) | 1u); /* never 0, so every cleared byte shows */
        }
        for (i = 0; i < 12; i++) {
            cs.pts[i] = (s16)rnd_s16(&s);
        }

        memcpy(exp, saved, PS1_RAM_SIZE);
        load(exp, &cs);
        model(exp, &cs, 0, &lg);
        for (f = 1; f <= NFLAW; f++) {
            memcpy(tmp, saved, PS1_RAM_SIZE);
            load(tmp, &cs);
            model(tmp, &cs, f, &ml);
            if (!same_log(&lg, &ml) || memcmp(tmp + REC, exp + REC, SZ_WIN) != 0) {
                diff[f]++;
            }
        }

        load(ps1ram, &cs);
        memset(&cl, 0, sizeof(cl));
        g_c = &cs;
        g_log = &cl;
        ft_hook_debris = h_debris;
        ft_gen_hook = h_gen;
        ft_hook_pool = h_pool;
        ft_hook_Actor_move_by_heading = h_move;
        st0c__Stg_launch_from_second_point((StgRec *)(ps1ram + REC));
        ft_hook_debris = NULL;
        ft_gen_hook = NULL;
        ft_hook_pool = NULL;
        ft_hook_Actor_move_by_heading = NULL;
        FT_CHECK(same_log(&lg, &cl));
        FT_CHECK(memcmp(ps1ram, exp, PS1_RAM_SIZE) == 0);
        FT_CHECK(memcmp(ps1ram + REC + 8, "\0\0\0\0\0\0\0\0", 8) == 0);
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
