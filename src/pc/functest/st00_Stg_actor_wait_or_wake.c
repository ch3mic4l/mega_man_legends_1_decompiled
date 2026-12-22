/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, flag masks and thresholds derived by hand from the asm. */
/* Equivalence test of the MATCHING `Stg_actor_wait_or_wake(rec)` of the st00 overlay (src/ovl/st00/scene_cues.c) and of its masked-hash copy `Stg_actor_wait_or_wake(rec)` of st09 (src/ovl/st09/stage_entry_and_linked_chaser.c)
 * (the C symbols of the PC build are st00__Stg_actor_wait_or_wake and st09__Stg_actor_wait_or_wake): entry 0 of the +0x328 actor's f09 table, the wait that wakes on a trigger. It drives the
 * halfword clear of +0xA (the state byte and f0B), which both tested bodies still write as one cast halfword store to +0xA (a u16 cast over the two byte fields: a D16 site
 * tagged PS1-layout), and checks both bytes; the same checks cover the proposed STG_SET_BYTE_PAIR conversion (m7-stgapply16 r1's saved trial patch).
 * The asm, on the record r (r+N = the byte offset N), the group flags G := the halfword r+0x328 and the counter C := the halfword r+0x32C:
 *   - the state byte r+0xA: 0, 1 or 2 run a block, any other value leaves;
 *   - 0: r+0xA := 1, or 2 when r+3 & 0x80; r+0xAC := 0, C := 0x1E, the halfword r+0x330 := 0, r+3 &= 0x7F; then block 1 (also when the state became 2);
 *   - 1: C := C - 1; (s16)C < 0 sets G |= 1;
 *   - 2: G |= 0x20; t := Sce_flag_test(the halfword r+0x362) when r+3 & 0x20, else (the word r+0x80 as unsigned <= 0x31FFFF: t := 1, no read) the word r+0x33C & 0xFFFFFF;
 *     t != 0: r+9 := 3 and the halfword r+0xA := 0 (state and f0B).
 *
 * Expectations. `model()` replays that on a copy of the fixture image and logs the Sce_flag_test calls; the C runs with a recording double (ft_hook_Sce_flag_test, wraps.h; NULL
 * outside the test) that answers the case's value. The call logs and the whole image must be equal. The fixture fills the record with non-zero bytes (f0B too), so a missed or
 * narrowed clear of +0xA shows. Model-only controls (negative): each flawed copy of the model must differ from the asm model on at least three cases (FLAW below; flaws 1-3 are
 * the two cleared bytes). */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

void st00__Stg_actor_wait_or_wake(StgRec *rec);
void st09__Stg_actor_wait_or_wake(StgRec *rec);

#define REC 0x001F0000u
#define REC_LEN 0x400u
#define NFLAW 14
#define MAXCALL 2
#define LOW24 ((1u << 24) - 1u) /* the 24-bit mask of the word +0x33C */
#define TOP_BIT (1u << 31)

typedef struct {
    u32 n;
    u32 arg[MAXCALL];
} Log;

typedef struct {
    u8 img[REC_LEN]; /* the record before the call */
    s32 answer;      /* Sce_flag_test's answer */
} Case;

static Log *g_log;
static const Case *g_c;

static u32 rd16(const u8 *p) {
    return (u32)p[0] /* PS1-layout */ | ((u32)p[1] /* PS1-layout */ << 8);
}

static void wr16(u8 *p, u32 v) {
    p[0] /* PS1-layout */ = (u8)v;
    p[1] /* PS1-layout */ = (u8)(v >> 8);
}

static u32 rd32(const u8 *p) {
    return rd16(p) | (rd16(p + 2 /* PS1-layout */) << 16);
}

static void log_call(Log *l, u32 arg) {
    if (l->n < MAXCALL) {
        l->arg[l->n] = arg;
    }
    l->n++;
}

/* the asm on the record bytes `r`, flaw 0 = the asm */
static void model(u8 *r, const Case *c, int flaw, Log *l) {
    u32 cnt;
    s32 t;

    memset(l, 0, sizeof(*l));
    switch (r[0xA]) { /* PS1-layout */
    case 0:
        r[0xA] = (r[3] & 0x80) ? 2 : (flaw == 4 ? 2 : 1); /* PS1-layout */
        r[0xAC] = 0; /* PS1-layout */
        wr16(r + 0x32C, flaw == 5 ? 0x1F : 0x1E); /* PS1-layout */
        wr16(r + 0x330, 0); /* PS1-layout */
        r[3] &= flaw == 6 ? 0xFF : 0x7F; /* PS1-layout */
        if (flaw == 7) {
            break;
        }
        /* fall through */
    case 1:
        cnt = (rd16(r + 0x32C) - 1) & 0xFFFF; /* PS1-layout */
        wr16(r + 0x32C, cnt); /* PS1-layout */
        if (flaw == 8 ? (s16)cnt <= 0 : (s16)cnt < 0) {
            wr16(r + 0x328 /* PS1-layout */, rd16(r + 0x328 /* PS1-layout */) | 1);
        }
        break;
    case 2:
        wr16(r + 0x328 /* PS1-layout */, rd16(r + 0x328 /* PS1-layout */) | (flaw == 9 ? 0 : 0x20));
        if (r[3] & 0x20) { /* PS1-layout */
            log_call(l, rd16(r + 0x362)); /* PS1-layout */
            t = c->answer;
        } else if (rd32(r + 0x80) <= (flaw == 10 ? 0x320000u : 0x31FFFFu)) { /* PS1-layout */
            t = 1;
        } else {
            t = (s32)(rd32(r + 0x33C) & (flaw == 11 ? 0xFFFFu : LOW24)); /* PS1-layout */
        }
        if (flaw == 12 ? t == 0 : t != 0) {
            r[9] = flaw == 13 ? 1 : 3; /* PS1-layout */
            if (flaw == 1) {
                r[0xA] = 0; /* PS1-layout: the state byte only */
            } else if (flaw == 2) {
                r[0xB] = 0; /* PS1-layout: f0B only */
            } else if (flaw == 3) {
                /* no clear */
            } else {
                wr16(r + 0xA, flaw == 14 ? 0x100 : 0); /* PS1-layout */
            }
        }
        break;
    }
}

static s32 h_flag(u32 n) {
    log_call(g_log, n);
    return g_c->answer;
}

static int same_log(const Log *a, const Log *b) {
    return a->n == b->n && memcmp(a->arg, b->arg, sizeof(a->arg)) == 0;
}

static u32 rnd(u32 *s) {
    *s = *s * 1664525u + 1013904223u;
    return *s >> 8;
}

static void make_case(Case *c, u32 *s) {
    static const u32 f80s[] = {0, 1, 0x31FFFE, 0x31FFFF, 0x320000, 0x320001, 0x7FFFFFFF, TOP_BIT, 0xFFFFFFFFu};
    static const u16 cnts[] = {0, 1, 2, 0x8000, 0x7FFF, 0xFFFF};
    u32 i, v;

    for (i = 0; i < REC_LEN; i++) {
        c->img[i] = (u8)(rnd(s) | 1u); /* never 0, so every cleared byte shows */
    }
    v = rnd(s) % 8u;
    c->img[0xA] = v < 7 ? (u8)(v % 3u) : (u8)(3 + rnd(s) % 0xFDu); /* PS1-layout: mostly the three blocks */
    v = rnd(s);
    {
        u32 w = f80s[v % 9u];

        if (((v >> 8) & 3u) == 0) { /* mostly the edge values */
            w = rnd(s) ^ (rnd(s) << 12);
        }
        c->img[0x80] = (u8)w; /* PS1-layout */
        c->img[0x81] = (u8)(w >> 8);
        c->img[0x82] = (u8)(w >> 16);
        c->img[0x83] = (u8)(w >> 24);
    }
    if ((rnd(s) & 3u) == 0) {
        wr16(c->img + 0x32C, cnts[rnd(s) % 6u]); /* PS1-layout */
    }
    if ((rnd(s) & 1u) == 0) {
        c->img[0x33C] = 0; /* PS1-layout: the low 24 bits 0, the top byte not */
        c->img[0x33D] = 0;
        c->img[0x33E] = 0;
    } else if ((rnd(s) & 3u) == 0) {
        c->img[0x33C] = 0; /* PS1-layout: only bits 16-23 set (the 0xFFFF flaw) */
        c->img[0x33D] = 0;
    }
    if ((rnd(s) & 3u) != 0) {
        c->img[0x328] &= 0xDE; /* PS1-layout: group flags 1 and 0x20 clear, so a set shows */
    }
    c->answer = (rnd(s) & 1u) ? 0 : (s32)(rnd(s) | 1u);
}

typedef void Fn(StgRec *rec);

static void run(Fn *fn, u32 seed) {
    u8 *saved = malloc(PS1_RAM_SIZE), *exp = malloc(PS1_RAM_SIZE);
    u8 tmp[REC_LEN];
    int diff[NFLAW + 1] = {0};
    u32 s = seed;
    int k, f;

    FT_CHECK(saved != NULL && exp != NULL);
    if (saved == NULL || exp == NULL) {
        free(saved);
        free(exp);
        return;
    }
    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    for (k = 0; k < 2000; k++) {
        Case cs;
        Log lg, ml, cl;

        make_case(&cs, &s);
        memcpy(exp, saved, PS1_RAM_SIZE);
        memcpy(exp + REC, cs.img, REC_LEN);
        model(exp + REC, &cs, 0, &lg);
        for (f = 1; f <= NFLAW; f++) {
            memcpy(tmp, cs.img, REC_LEN);
            model(tmp, &cs, f, &ml);
            if (!same_log(&lg, &ml) || memcmp(tmp, exp + REC, REC_LEN) != 0) {
                diff[f]++;
            }
        }

        memcpy(ps1ram + REC, cs.img, REC_LEN);
        memset(&cl, 0, sizeof(cl));
        g_c = &cs;
        g_log = &cl;
        ft_hook_Sce_flag_test = h_flag;
        fn((StgRec *)(ps1ram + REC));
        ft_hook_Sce_flag_test = NULL;
        FT_CHECK(same_log(&lg, &cl));
        FT_CHECK(memcmp(ps1ram, exp, PS1_RAM_SIZE) == 0);
        memcpy(ps1ram, saved, PS1_RAM_SIZE);
    }
    for (f = 1; f <= NFLAW; f++) {
        FT_CHECK(diff[f] >= 3);
    }
    free(saved);
    free(exp);
}

void functest_st00_Stg_actor_wait_or_wake(void) {
    run(st00__Stg_actor_wait_or_wake, 0x102884u);
    run(st09__Stg_actor_wait_or_wake, 0x103A68u);
}
