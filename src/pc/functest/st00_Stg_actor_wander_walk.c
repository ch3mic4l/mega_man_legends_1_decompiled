/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, flag masks, the sound id and the walk step derived by hand from the asm. */
/* Equivalence test of the MATCHING `Stg_actor_wander_walk(rec)` of the st00 overlay (src/ovl/st00/scene_cues.c) and of its masked-hash copy `Stg_actor_wander_walk(rec)` of st09 (src/ovl/st09/stage_entry_and_linked_chaser.c)
 * (the C symbols of the PC build are st00__Stg_actor_wander_walk and st09__Stg_actor_wander_walk): entry 2 of the +0x328 actor's f09 table, the wander walk. It drives the two halfword clears of
 * +0xA (the state byte and f0B), on the height-jump arm and on the wall arm, and checks both bytes. Both tested bodies still write each clear as one cast halfword
 * store to +0xA (a u16 cast over the two byte fields: a D16 site tagged PS1-layout); the same checks cover the proposed STG_SET_BYTE_PAIR conversion (m7-stgapply16 r1's trial patch).
 * The asm, on the record r (r+N = the byte offset N) and the group flags G := the halfword r+0x328:
 *   - the state byte r+0xA: 0 and 1 run, any other value leaves;
 *   - 0: r+0xA := 1, r+0xAC := 1, the halfword r+0x330 := 0; then block 1;
 *   - 1: the signed byte r+0xA6 == 1 calls Sound_queue_command_at(0xB0, r+0x14); the halfword r+0x56 := (r+0x56 + r+0x66) & 0xFFF; Actor_move_by_heading(r, 0x34, 0, 0);
 *     the word r+0x370 := Contact_move_actor(r); h := Record_height_probe(r); the halfword r+0x16 := h, the word r+0x20 := h << 16; d := (s16)r+0x16 - (s16)r+0x2E;
 *     |d| >= 0x21: the 8 bytes r+0x2C to r+0x14, the 16 bytes r+0x34 to r+0x1C, r+9 := 1, the halfword r+0xA := 0, r+0xE := 4 when G & 0x10, else 2;
 *     else the word r+0x370 & 0xF00: r+9 := 1, the halfword r+0xA := 0, r+0xE := 4 or 2 as above; else G & 0x10 sets G |= 1.
 *
 * Expectations. `model()` replays that on a copy of the fixture image and logs the four callees; the C runs with recording doubles (wraps.h; NULL outside the tests that set
 * them) for Sound_queue_command_at, Actor_move_by_heading, Contact_move_actor (the case's wall word) and Record_height_probe (the case's height, near the saved height r+0x2E so both sides of the 0x21
 * limit occur). The call logs (kind and arguments, a pointer as its RAM offset) and the whole image must be equal. The fixture fills the record with non-zero bytes (f0B too),
 * so a missed or narrowed clear of +0xA shows on either arm. Model-only controls (negative): each flawed copy of the model must differ from the asm model on at least three
 * cases (FLAW below; flaws 1-4 are the two cleared bytes on the two arms). */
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

void st00__Stg_actor_wander_walk(StgRec *rec);
void st09__Stg_actor_wander_walk(StgRec *rec);

#define REC 0x001F0000u
#define REC_LEN 0x400u
#define NFLAW 16
#define MAXCALL 6

enum { K_SOUND = 1, K_MOVE, K_WALL, K_HEIGHT };

typedef struct {
    int kind;
    long long v[4];
} Call;

typedef struct {
    u32 n;
    Call c[MAXCALL];
} Log;

typedef struct {
    u8 img[REC_LEN]; /* the record before the call */
    s32 wall;        /* Contact_move_actor's answer */
    s32 height;      /* Record_height_probe's answer */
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

static void wr32(u8 *p, u32 v) {
    wr16(p, v);
    wr16(p + 2 /* PS1-layout */, v >> 16);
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

/* the tail of both arms: f09, the +0xA clear and f0E; `arm` 0 = the height arm, 1 = the wall arm */
static void to_turn(u8 *r, int flaw, int arm) {
    r[9] = flaw == 5 ? 3 : 1; /* PS1-layout */
    if (flaw == 1 + 2 * arm) {
        r[0xA] = 0; /* PS1-layout: the state byte only */
    } else if (flaw == 2 + 2 * arm) {
        r[0xB] = 0; /* PS1-layout: f0B only */
    } else {
        wr16(r + 0xA, 0); /* PS1-layout */
    }
    r[0xE] = (rd16(r + 0x328) & (flaw == 6 ? 0x20 : 0x10)) ? 4 : (flaw == 7 ? 3 : 2); /* PS1-layout */
}

/* the asm on the record bytes `r` (at RAM offset REC), flaw 0 = the asm */
static void model(u8 *r, const Case *c, int flaw, Log *l) {
    s32 d;
    s16 y;

    memset(l, 0, sizeof(*l));
    switch (r[0xA]) { /* PS1-layout */
    case 0:
        r[0xA] = 1; /* PS1-layout */
        r[0xAC] = flaw == 8 ? 0 : 1; /* PS1-layout */
        wr16(r + 0x330, 0); /* PS1-layout */
        /* fall through */
    case 1:
        if ((s8)r[0xA6] == (flaw == 9 ? 0 : 1)) { /* PS1-layout */
            log_call(l, K_SOUND, 0xB0, REC + 0x14, 0, 0);
        }
        wr16(r + 0x56 /* PS1-layout */, (rd16(r + 0x56 /* PS1-layout */) + rd16(r + 0x66 /* PS1-layout */)) & (flaw == 10 ? 0xFFFF : 0xFFF));
        log_call(l, K_MOVE, REC, flaw == 11 ? 0x30 : 0x34, 0, 0);
        log_call(l, K_WALL, REC, 0, 0, 0);
        wr32(r + 0x370, (u32)c->wall); /* PS1-layout */
        log_call(l, K_HEIGHT, REC, 0, 0, 0);
        wr16(r + 0x16, (u32)c->height); /* PS1-layout */
        wr32(r + 0x20, (u32)c->height << 16); /* PS1-layout */
        y = (s16)rd16(r + 0x16); /* PS1-layout */
        d = y - (s16)rd16(r + 0x2E); /* PS1-layout */
        if (flaw == 12 ? (d >= 0x20 || d <= -0x20) : (d >= 0x21 || d <= -0x21)) {
            memcpy(r + 0x14 /* PS1-layout */, r + 0x2C /* PS1-layout */, flaw == 13 ? 6 : 8);
            memcpy(r + 0x1C /* PS1-layout */, r + 0x34 /* PS1-layout */, flaw == 14 ? 12 : 16);
            if (flaw != 15) {
                to_turn(r, flaw, 0);
            }
        } else if ((u32)c->wall & 0xF00u) {
            to_turn(r, flaw, 1);
        } else if (rd16(r + 0x328) & 0x10) { /* PS1-layout */
            wr16(r + 0x328 /* PS1-layout */, rd16(r + 0x328 /* PS1-layout */) | (flaw == 16 ? 2 : 1));
        }
        break;
    }
}

static void h_sound(s16 id, void *pos) {
    log_call(g_log, K_SOUND, id, (u8 *)pos - ps1ram, 0, 0);
}

static void h_move(u8 *rec, s32 a, s32 b, s32 c) {
    log_call(g_log, K_MOVE, rec - ps1ram, a, b, c);
}

static s32 h_wall(u8 *rec) {
    log_call(g_log, K_WALL, rec - ps1ram, 0, 0, 0);
    return g_c->wall;
}

static s32 h_height(u8 *rec) {
    log_call(g_log, K_HEIGHT, rec - ps1ram, 0, 0, 0);
    return g_c->height;
}

static int same_log(const Log *a, const Log *b) {
    return a->n == b->n && memcmp(a->c, b->c, sizeof(a->c)) == 0;
}

static u32 rnd(u32 *s) {
    *s = *s * 1664525u + 1013904223u;
    return *s >> 8;
}

static void make_case(Case *c, u32 *s) {
    static const s32 deltas[] = {0, 1, -1, 0x20, -0x20, 0x21, -0x21, 0x22, -0x22, 0x100, -0x100};
    u32 i, v;
    s16 y2;

    for (i = 0; i < REC_LEN; i++) {
        c->img[i] = (u8)(rnd(s) | 1u); /* never 0, so every cleared byte shows */
    }
    v = rnd(s) % 8u;
    c->img[0xA] = v < 6 ? (u8)(v & 1u) : (u8)(2 + rnd(s) % 0xFEu); /* PS1-layout: mostly the two blocks */
    v = rnd(s) % 4u;
    c->img[0xA6] = v == 0 ? 1 : (v == 1 ? 0 : (u8)rnd(s)); /* PS1-layout */
    if (rnd(s) & 1u) {
        c->img[0x328] &= 0xEF; /* PS1-layout: group flag 0x10 clear */
    } else {
        c->img[0x328] |= 0x10; /* PS1-layout */
    }
    c->img[0x328] &= 0xFC; /* PS1-layout: flags 1 and 2 clear, so a set shows */
    y2 = (s16)rd16(c->img + 0x2E); /* PS1-layout */
    v = rnd(s);
    c->height = (v & 7u) == 0 ? (s32)(rnd(s) ^ (rnd(s) << 16)) : (s32)y2 + deltas[(v >> 3) % 11u];
    v = rnd(s) % 3u;
    c->wall = v == 0 ? (s32)(rnd(s) & ~0xF00u) : (s32)((rnd(s) & ~0xF00u) | (0x100u << (rnd(s) % 3u)));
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
        ft_hook_Sound_queue_command_at = h_sound;
        ft_hook_Actor_move_by_heading = h_move;
        ft_hook_Contact_move_actor = h_wall;
        ft_hook_Record_height_probe = h_height;
        fn((StgRec *)(ps1ram + REC));
        ft_hook_Sound_queue_command_at = NULL;
        ft_hook_Actor_move_by_heading = NULL;
        ft_hook_Contact_move_actor = NULL;
        ft_hook_Record_height_probe = NULL;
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

void functest_st00_Stg_actor_wander_walk(void) {
    run(st00__Stg_actor_wander_walk, 0x102AE0u);
    run(st09__Stg_actor_wander_walk, 0x103CC4u);
}
