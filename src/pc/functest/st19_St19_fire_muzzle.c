/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the fixture, record offsets and values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `St19_fire_muzzle(rec)` of the st19 overlay (src/ovl/st19/near_actors_and_gun_foes.c; the C symbol of the PC build is st19__St19_fire_muzzle): the shot step of a stage record.
 * The asm, in its order, on the record r (r+N = the byte offset N), sel = signed byte r+0x366, h(N) = signed halfword r+N:
 *   - sel 0 reads v = h(0x358), sel 1 reads v = h(0x35A), any other sel returns at once;
 *   - v <= 0: r+0x364 := 0x14, r+0x365 := 0, r+0x366 ^= 1, return;
 *   - k := (r+0x366 == 0) ? 4 : 7; p := Pool_take_class60_actor() (a piece record, NULL for none); for a non-NULL p: Sound_queue_command_at(0x1B1, r+0x14); p+0 := 3, p+2 := 1, p+4 := 0, p+0xF := 1; the
 *     halfwords p+0x14/0x16/0x18 := the vector r+0x180+8k (x, y - 0x20, z); the words p+0x1C/0x20/0x24 := those halfwords << 16; Position_add_rotated_offset(p+0x14, p+0x1C, (h(0x56) + h(0x350 + 2 sel)) & 0xFFF,
 *     0x770, 0, 0); Math_distance_3s16_rec(player+0x14, r+0x180+8k) (its result is unused); the halfwords player+0xC4/0xC6/0xC8 := player+0x14/0x16/0x18; Effect_set_velocity_toward_point(p, player+0xC4, 0x62);
 *   - e := Pool_take_small_effect(); for a non-NULL e: e+0 := 3, e+2 := 0xF, e+3 := 3, e+0xC := 1, the halfwords e+0x1C/0x1E/0x20 := q+0x14/0x16/0x18, where q = p, or address 0 (low RAM) when p is NULL;
 *   - r+0x364 := 0x14, r+0x365 := 0, r+0x366 ^= 1; when h(0x358) <= 0 and h(0x35A) <= 0 (both): r+0x366 := 0xFF.
 *
 * Expectations. `model()` replays that on a copy of the fixture image (the record, the piece, the effect record and the player record; the rest of ps1ram must stay as it was) and logs the callee
 * calls; the C runs with **recording doubles** (wraps.h; test doubles of pc_functest only) for Pool_take_class60_actor (ft_hook_Pool_take_class60_actor), Sound_queue_command_at, Position_add_rotated_offset (this one logs and then runs
 * the real callee, so the later reads see the moved position) and Pool_take_small_effect (ft_hook_debris, FTG_31618); the call logs (kind and arguments, a pointer as its RAM offset) and the
 * whole image must be equal. Effect_set_velocity_toward_point and Position_add_rotated_offset (with its Math_round_fixed_to_s16, which indexes both array arguments [0..2])
 * run for real in both (pure main-lib functions with their own places); Math_distance_3s16_rec runs for real in the C only: its result is unused
 * and it writes nothing, so the test cannot see its arguments. The two pools are independent: a case may hand out the effect with no piece, and then the effect's position is
 * read from low RAM (the fixture puts distinct literals at 0x14/0x16/0x18). Model-only controls: each flawed copy of the model must
 * differ from the asm model on at least three cases (see FLAW below). */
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

void st19__St19_fire_muzzle(StgRec *actor);
void Effect_set_velocity_toward_point(u8 *obj, StgPos *to, s32 spd);
void __real_Position_add_rotated_offset(s16 *pos, s32 *fix, s32 ang, s32 a, s32 b, s32 c); /* the real callee behind the wraps.c wrap */

#define REC 0x001F0000u
#define PIECE 0x001F2000u
#define FXREC 0x001F3000u
#define PLW 0x000B51B0u /* Player_work */
#define SZ_REC 0x400u
#define SZ_PIECE 0x80u
#define SZ_FX 0x48u
#define SZ_PL 0x100u
#define NFLAW 23
#define MAXCALL 5

enum { K_PIECE = 1, K_SOUND, K_MOVE, K_FX };

typedef struct {
    int kind;
    long long v[6];
} Call;

typedef struct {
    u32 n;
    Call c[MAXCALL];
} Log;

typedef struct {
    u8 sel;        /* r+0x366 */
    s16 h358, h35A;
    s16 h350, h352;
    s16 h56;
    u8 b364, b365;
    s16 vec[11][3];
    s16 plpos[3];
    s16 plc4[3];
    s16 low[3];    /* the halfwords at RAM 0x14/0x16/0x18, read when there is no piece */
    int piece;     /* the piece record is handed out */
    int fx;        /* the effect record is handed out */
} Case;

static const Case *g_c;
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

static void wr32(u8 *p, u32 v) {
    memcpy(p, &v, 4);
}

static s32 rds16(const u8 *p) {
    return (s16)rdu16(p);
}

static void log_call(Log *l, int kind, long long a, long long b, long long c, long long d, long long e, long long f) {
    if (l->n < MAXCALL) {
        Call *k = &l->c[l->n];

        k->kind = kind;
        k->v[0] = a;
        k->v[1] = b;
        k->v[2] = c;
        k->v[3] = d;
        k->v[4] = e;
        k->v[5] = f;
    }
    l->n++;
}

static void load(u8 *img, const Case *c) {
    int i;

    memset(img + REC, 0, SZ_REC);
    img[REC + 0x366] = c->sel;
    wr16(img + REC + 0x358, (u32)c->h358);
    wr16(img + REC + 0x35A, (u32)c->h35A);
    wr16(img + REC + 0x350, (u32)c->h350);
    wr16(img + REC + 0x352, (u32)c->h352);
    wr16(img + REC + 0x56, (u32)c->h56);
    img[REC + 0x364] = c->b364;
    img[REC + 0x365] = c->b365;
    for (i = 0; i < 11; i++) {
        wr16(img + REC + 0x180 + 8 * (u32)i, (u32)c->vec[i][0]);
        wr16(img + REC + 0x182 + 8 * (u32)i, (u32)c->vec[i][1]);
        wr16(img + REC + 0x184 + 8 * (u32)i, (u32)c->vec[i][2]);
    }
    for (i = 0; i < 3; i++) {
        wr16(img + PLW + 0x14 + 2 * (u32)i, (u32)c->plpos[i]);
        wr16(img + PLW + 0xC4 + 2 * (u32)i, (u32)c->plc4[i]);
    }
    for (i = 0; i < 3; i++) {
        wr16(img + 0x14 + 2 * (u32)i, (u32)c->low[i]); /* PS1-layout */
    }
    memset(img + PIECE, 0x5A, SZ_PIECE);
    memset(img + FXREC, 0xA5, SZ_FX);
}

/* the asm on the image `img` (ps1ram offsets), flaw 0 = the asm */
static void model(u8 *img, const Case *c, int flaw, Log *l) {
    u8 *r = img + REC, *p = img + PIECE, *e = img + FXREC, *pl = img + PLW;
    u8 *q = c->piece ? p : img; /* where the effect's position is read: the piece, or RAM 0 */
    int sel = (s8)r[0x366], v, k, i; /* PS1-layout */
    u32 ang;

    l->n = 0;
    memset(l->c, 0, sizeof(l->c));
    if (flaw == 1 && sel < 2) {
        sel = 1 - sel; /* the two rows swapped */
    }
    if (sel == 0) {
        v = (int)rds16(r + 0x358); /* PS1-layout */
    } else if (sel == 1) {
        v = (int)rds16(r + 0x35A); /* PS1-layout */
    } else {
        return;
    }
    if (flaw == 1) {
        sel = (s8)r[0x366]; /* PS1-layout */
    }
    if (flaw == 2 ? v < 0 : v <= 0) {
        r[0x364] = flaw == 3 ? 0x15 : 0x14; /* PS1-layout */
        if (flaw != 5) {
            r[0x365] = 0; /* PS1-layout */
        }
        if (flaw != 4) {
            r[0x366] ^= 1; /* PS1-layout */
        }
        return;
    }
    k = r[0x366] == 0 ? (flaw == 6 ? 5 : 4) : (flaw == 7 ? 6 : 7); /* PS1-layout */
    log_call(l, K_PIECE, 0, 0, 0, 0, 0, 0);
    if (c->piece) {
        log_call(l, K_SOUND, flaw == 8 ? 0x1B0 : 0x1B1, REC + 0x14, 0, 0, 0, 0);
        p[0] = flaw == 9 ? 2 : 3; /* PS1-layout */
        p[2] = 1; /* PS1-layout */
        p[4] = 0; /* PS1-layout */
        p[0xF] = flaw == 10 ? 0 : 1; /* PS1-layout */
        /* PS1-layout: test-side byte views of the record */
        wr16(p + 0x14, rdu16(r + 0x180 + 8 * (u32)k));
        /* PS1-layout: test-side byte views of the record */
        wr16(p + 0x16, rdu16(r + 0x182 + 8 * (u32)k) - (flaw == 11 ? 0x1F : 0x20));
        wr16(p + 0x18, rdu16(r + (flaw == 12 ? 0x182u : 0x184u) + 8 * (u32)k)); /* PS1-layout */
        for (i = 0; i < 3; i++) {
            /* PS1-layout: test-side byte views of the record */
            wr32(p + 0x1C + 4 * (u32)i, (u32)rds16(p + 0x14 + 2 * (u32)i) << (flaw == 13 ? 15 : 16));
        }
        ang = (u32)(rds16(r + 0x56) + rds16(r + 0x350 + 2 * (u32)(flaw == 15 ? 1 - sel : sel))); /* PS1-layout */
        if (flaw != 14) {
            ang &= 0xFFF;
        }
        log_call(l, K_MOVE, PIECE + 0x14, PIECE + 0x1C, (s32)ang, flaw == 16 ? 0x771 : 0x770, 0, 0);
        /* PS1-layout: test-side views of the piece's position (three halfwords at 0x14) and 16.16 position (three words at 0x1C) */
        __real_Position_add_rotated_offset((s16 *)(p + 0x14), (s32 *)(p + 0x1C), (s32)ang, flaw == 16 ? 0x771 : 0x770, 0, 0);
        /* PS1-layout: test-side byte views of the record */
        memcpy(pl + 0xC4, pl + 0x14, flaw == 17 ? 4 : 6);
        Effect_set_velocity_toward_point(p, (StgPos *)(pl + 0xC4), flaw == 18 ? 0x61 : 0x62); /* PS1-layout */
    }
    log_call(l, K_FX, 0, 0, 0, 0, 0, 0);
    if (c->fx) {
        e[0] = 3; /* PS1-layout */
        e[2] = 0xF; /* PS1-layout */
        e[3] = flaw == 20 ? 2 : 3; /* PS1-layout */
        e[0xC] = flaw == 21 ? 0 : 1; /* PS1-layout */
        /* PS1-layout: test-side byte views of the record */
        wr16(e + 0x1C, rdu16(q + 0x14));
        wr16(e + 0x1E, rdu16(q + (flaw == 19 ? 0x14u : 0x16u))); /* PS1-layout */
        /* PS1-layout: test-side byte views of the record */
        wr16(e + 0x20, rdu16(q + 0x18));
    }
    r[0x364] = 0x14; /* PS1-layout */
    r[0x365] = 0; /* PS1-layout */
    if (flaw != 22) {
        r[0x366] ^= 1; /* PS1-layout */
    }
    if (flaw == 23 ? (rds16(r + 0x358) <= 0 || rds16(r + 0x35A) <= 0) : (rds16(r + 0x358) <= 0 && rds16(r + 0x35A) <= 0)) { /* PS1-layout */
        r[0x366] = 0xFF; /* PS1-layout */
    }
}

static u8 *h_piece(void) {
    log_call(g_log, K_PIECE, 0, 0, 0, 0, 0, 0);
    return g_c->piece ? ps1ram + PIECE : NULL;
}

static void h_sound(s16 id, void *pos) {
    log_call(g_log, K_SOUND, id, (u8 *)pos - ps1ram, 0, 0, 0, 0);
}

/* logs the call, then runs the real movement step (Position_add_rotated_offset -> Offset_rotate_y, Math_round_fixed_to_s16), which reads and writes the
 * piece's three 16.16 words and three halfwords through the array arguments */
static void h_move(s16 *pos, s32 *fix, s32 ang, s32 a, s32 b, s32 cc) {
    log_call(g_log, K_MOVE, (u8 *)pos - ps1ram, (u8 *)fix - ps1ram, ang, a, b, cc);
    __real_Position_add_rotated_offset(pos, fix, ang, a, b, cc);
}

static long long h_debris(int kind, long long a, long long b, long long c) {
    (void)a;
    (void)b;
    (void)c;
    FT_CHECK(kind == FTG_31618);
    if (kind != FTG_31618) {
        return 0;
    }
    log_call(g_log, K_FX, 0, 0, 0, 0, 0, 0);
    return g_c->fx ? (long long)(intptr_t)(ps1ram + FXREC) : 0;
}

static int same_log(const Log *a, const Log *b) {
    return a->n == b->n && memcmp(a->c, b->c, sizeof(a->c)) == 0;
}

static s32 rnd_s16(u32 *s) {
    static const s16 pick[] = {0, 1, -1, 5, -5, 0x7FFF, -0x8000, 0x123, -0x321};

    *s = *s * 1664525u + 1013904223u;
    return ((*s >> 16) & 1u) ? pick[(*s >> 20) % 9u] : (s16)(*s >> 8);
}

void functest_st19_St19_fire_muzzle(void) {
    u8 *saved = malloc(PS1_RAM_SIZE), *exp = malloc(PS1_RAM_SIZE), *tmp = malloc(PS1_RAM_SIZE);
    u32 s = 0x10601Cu;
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
        static const u8 sels[] = {0, 1, 0, 1, 0, 1, 2, 0xFF, 0x80};
        Case cs;
        Log lg, ml, cl;
        int i;

        memset(&cs, 0, sizeof(cs));
        s = s * 1664525u + 1013904223u;
        cs.sel = sels[(s >> 16) % 9u];
        cs.h358 = (s16)rnd_s16(&s);
        cs.h35A = (s16)rnd_s16(&s);
        cs.h350 = (s16)rnd_s16(&s);
        cs.h352 = (s16)rnd_s16(&s);
        cs.h56 = (s16)rnd_s16(&s);
        s = s * 1664525u + 1013904223u;
        cs.b364 = (u8)(s >> 16);
        cs.b365 = (u8)(s >> 24);
        for (i = 0; i < 11; i++) {
            cs.vec[i][0] = (s16)rnd_s16(&s);
            cs.vec[i][1] = (s16)rnd_s16(&s);
            cs.vec[i][2] = (s16)rnd_s16(&s);
        }
        for (i = 0; i < 3; i++) {
            cs.plpos[i] = (s16)rnd_s16(&s);
            cs.plc4[i] = (s16)rnd_s16(&s);
            cs.low[i] = (s16)(0x1100 + 0x111 * i + (int)((s >> 24) & 0xF)); /* distinct from the other fixture values' picks */
        }
        s = s * 1664525u + 1013904223u;
        cs.piece = ((s >> 16) & 7u) != 0;
        cs.fx = ((s >> 20) & 3u) != 0;

        memcpy(exp, saved, PS1_RAM_SIZE);
        load(exp, &cs);
        model(exp, &cs, 0, &lg);
        for (f = 1; f <= NFLAW; f++) {
            memcpy(tmp, saved, PS1_RAM_SIZE);
            load(tmp, &cs);
            model(tmp, &cs, f, &ml);
            if (!same_log(&lg, &ml) || memcmp(tmp + REC, exp + REC, SZ_REC) != 0 || memcmp(tmp + PIECE, exp + PIECE, SZ_PIECE) != 0 ||
                memcmp(tmp + FXREC, exp + FXREC, SZ_FX) != 0 || memcmp(tmp + PLW, exp + PLW, SZ_PL) != 0) {
                diff[f]++;
            }
        }

        load(ps1ram, &cs);
        memset(&cl, 0, sizeof(cl));
        g_c = &cs;
        g_log = &cl;
        ft_hook_Pool_take_class60_actor = h_piece;
        ft_hook_Sound_queue_command_at = h_sound;
        ft_hook_Position_add_rotated_offset = h_move;
        ft_hook_debris = h_debris;
        st19__St19_fire_muzzle((StgRec *)(ps1ram + REC));
        ft_hook_Pool_take_class60_actor = NULL;
        ft_hook_Sound_queue_command_at = NULL;
        ft_hook_Position_add_rotated_offset = NULL;
        ft_hook_debris = NULL;
        FT_CHECK(same_log(&lg, &cl));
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
