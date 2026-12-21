/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, table offsets and the constants of the truth table (written from the asm's description, no bytes read from the disc or the EXE). */
/* Equivalence test of `St05_step_dash_to_point_face_player` of the st05 overlay (src/ovl/st05/stage_objects.c; the C symbol of the PC build is st05__St05_step_dash_to_point_face_player; m7-card-t9zs): a state handler of a
 * stage object (the record R; `st` is the byte +0xA, f0B the byte +0xB, `cnt` the halfword +0x444, `dir` the byte +0x52F). The expectation comes from the original asm (St05_step_dash_to_point_face_player.s of the
 * matching build's split), read instruction by instruction:
 *
 *   f0B == 0 (first call of a state): f0B = 1; st 0: fAC (+0xAC) = 2; st 1: fAC = 3 and Sound_queue_command_at(0xCB, R + 0x14); st 3: fAC = 4; other states: nothing more.
 *   f0B != 0, by `st`:
 *     0: cnt is a signed halfword here: mix = cnt * (s16 +0x506) + (14 - cnt) * (s16 +0x4FE) (32-bit), f56 (+0x56) = mix / 14 (the PS1's division towards zero: the asm multiplies by 0x92492493);
 *        cnt = cnt + 1 (halfword); fA7 (+0xA7, signed byte) == -1: st = st + 1, f0B = 0, f56 = the halfword +0x506, cnt = the halfwords +6 of the position table entries (8 bytes each,
 *        St05_dash_route_points) at the indices +0x52E and +0x52D added;
 *     1: cnt odd: St05_spawn_kind3_fx_at_four_points(R); then the halfword +0x44 = 0x400 and Actor_move_by_heading(R, 0x400, 0, 0); cnt = cnt - 1 (halfword); not 0: done. At 0: +0x44 = 0, the 8 bytes of the table entry at
 *        the index +0x52E go to R + 0x14, the 8 bytes of the player's position (PL_WORK + 0x14 = 0x800B51C4) to D_800B5274 (PL_WORK + 0xC4), the 8 bytes at R + 0x14 to R + 0xC4, the halfwords
 *        +0x508 = 2, +0x50A = 9, +0x50C = 4; hit = Actor_probe_target_direction(R, 0x800B51B0, R + 0x508, R + 0x510); bearing = Bearing_between_svec(R + 0x14, 0x800B51C4); ang = (bearing + 0x1000) & 0xFFF;
 *        bit 0 of hit set: dir = -1 and t = f56 - (ang - 0x1000); else dir = 1 and t = ang - (f56 - 0x1000); cnt = (t & 0xFFF) / 64; st = st + 1;
 *     2: cnt odd: St05_spawn_kind3_fx_at_four_points(R); f56 = (f56 + 64 * (signed byte dir)) & 0xFFF; cnt = cnt - 1 (halfword); a halfword above 0: done; else f0B = 0, st = st + 1;
 *     3: fA7 == -1: the halfword +0x440 |= 1; any other state: nothing.
 *
 * The callees are **recording doubles** (wraps.h: ft_hook_Sound_queue_command_at, ft_hook_Actor_move_by_heading, ft_hook_st05_8011CF8C, ft_hook_Actor_probe_target_direction, ft_hook_Bearing_between_svec; test doubles of pc_functest only):
 * one log entry per call (the callee, the arguments as RAM offsets, Bearing_between_svec's by value, and the state of R at the call: f44, cnt, the halfwords +0x508..+0x50C and the 8 bytes at R + 0x14, so the order of the stores
 * against the calls is pinned), and the two probes return the test's values. Two layers: a set of literal rows (the stores and calls written by hand from the table above) and a seeded sweep,
 * both against `model()` (the asm's control flow on a shadow copy of the RAM): model == literal == C is required of each row, the C against the model and a whole-RAM compare (no stray store)
 * of each sweep case. Controls: each of the flawed models must fail at least one case (no flaw
 * is made of the `+ 0x1000` on the bearing or of the sign of `dir`: every term is later taken mod 4096, and 64 * 256 is a multiple of 4096, so neither shows in the result). */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ovl/st05obj.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

void st05__St05_step_dash_to_point_face_player(StgRec *obj);

#define R 0x00180000u    /* the record's place in RAM */
#define PLR 0x000B51B0u   /* the player record (Player_work); its position at +0x14, D_800B5274 = +0xC4 */
#define TAB 0x00131A14u  /* St05_dash_route_points: the position table, 8 bytes per entry (the halfword at +6 is the weight w) */
#define WR_LEN 0x600u    /* the windows a case writes (and the model reads): the record, the player record, the table */
#define WP_OFF 0x000B5100u
#define WP_LEN 0x300u
#define WT_OFF 0x00131A00u
#define WT_LEN 0x900u

static u8 keep_ram[PS1_RAM_SIZE], base_ram[PS1_RAM_SIZE], m_ram[PS1_RAM_SIZE], c_ram[PS1_RAM_SIZE], exp_ram[PS1_RAM_SIZE];

static u32 get(const u8 *img, u32 off, u32 len) {
    u32 v = 0, k;

    for (k = 0; k < len; k++) {
        v |= (u32)img[off + k] << (8 * k);
    }
    return v;
}
static void put(u8 *img, u32 off, u32 len, u32 v) {
    u32 k;

    for (k = 0; k < len; k++) {
        img[off + k] = (u8)(v >> (8 * k));
    }
}
static uint64_t get8(const u8 *img, u32 off) {
    uint64_t v;

    memcpy(&v, img + off, 8);
    return v;
}
static void windows(u8 *dst, const u8 *src) {
    memcpy(dst + R, src + R, WR_LEN);
    memcpy(dst + WP_OFF, src + WP_OFF, WP_LEN);
    memcpy(dst + WT_OFF, src + WT_OFF, WT_LEN);
}

/* ---- the call log ---- */
enum { K_SOUND = 1, K_MOVE, K_CF, K_HIT, K_BEAR };
typedef struct {
    int kind;
    s32 a, b, c, d;
    u32 f44, cnt, h508, h50a, h50c;
    uint64_t pos;
} Ev;
#define MAXEV 8
typedef struct {
    int n;
    Ev e[MAXEV];
} Evs;

static Evs c_ev, m_ev;
static s32 hit_ret, bear_ret;
static int args_ok;

static void ev_add(Evs *l, const u8 *img, int kind, s32 a, s32 b, s32 c, s32 d) {
    if (l->n < MAXEV) {
        Ev *e = &l->e[l->n];

        e->kind = kind;
        e->a = a;
        e->b = b;
        e->c = c;
        e->d = d;
        e->f44 = get(img, R + 0x44, 2);
        e->cnt = get(img, R + 0x444, 2);
        e->h508 = get(img, R + 0x508, 2);
        e->h50a = get(img, R + 0x50A, 2);
        e->h50c = get(img, R + 0x50C, 2);
        e->pos = get8(img, R + 0x14);
        l->n++;
    } else {
        l->n = MAXEV + 1;
    }
}
static int ev_equal(const Evs *x, const Evs *y) {
    int k;

    if (x->n != y->n || x->n > MAXEV) {
        return 0;
    }
    for (k = 0; k < x->n; k++) {
        if (memcmp(&x->e[k], &y->e[k], sizeof(Ev)) != 0) {
            return 0;
        }
    }
    return 1;
}
static void ev_report(const char *what, const Evs *g, const Evs *w) {
    int k;

    fprintf(stderr, "St05_step_dash_to_point_face_player(%s): %d calls, want %d\n", what, g->n, w->n);
    for (k = 0; k < g->n && k < w->n && k < MAXEV; k++) {
        if (memcmp(&g->e[k], &w->e[k], sizeof(Ev)) != 0) {
            fprintf(stderr, "  call %d: kind %d args %d %d %d %d f44 0x%X cnt 0x%X h508 %u h50A %u h50C %u pos 0x%llX, want kind %d args %d %d %d %d f44 0x%X cnt 0x%X h508 %u h50A %u h50C %u pos 0x%llX\n",
                    k, g->e[k].kind, g->e[k].a, g->e[k].b, g->e[k].c, g->e[k].d, g->e[k].f44, g->e[k].cnt, g->e[k].h508, g->e[k].h50a, g->e[k].h50c, (unsigned long long)g->e[k].pos, w->e[k].kind,
                    w->e[k].a, w->e[k].b, w->e[k].c, w->e[k].d, w->e[k].f44, w->e[k].cnt, w->e[k].h508, w->e[k].h50a, w->e[k].h50c, (unsigned long long)w->e[k].pos);
            break;
        }
    }
}

#define OFF(p) ((s32)((u8 *)(p) - ps1ram))
static void h_sound(s16 id, void *pos) {
    ev_add(&c_ev, ps1ram, K_SOUND, id, OFF(pos), 0, 0);
}
static void h_move(u8 *rec, s32 a, s32 b, s32 c) {
    ev_add(&c_ev, ps1ram, K_MOVE, a, b, c, OFF(rec));
}
static void h_cf(u8 *obj) {
    ev_add(&c_ev, ps1ram, K_CF, 0, 0, 0, OFF(obj));
}
static s32 h_hit(u8 *obj, u8 *pl, s16 *a, s32 *b) {
    ev_add(&c_ev, ps1ram, K_HIT, OFF(obj), OFF(pl), OFF(a), OFF(b));
    return hit_ret;
}
/* The PS1 passes the addresses R + 0x14 and PLR + 0x14; the C passes both through PS1_STGPOS_VECTOR_ARG, which on the PC hands over a
 * copy of the 8 bytes. So the double compares the values and logs the address the PS1 passes when they agree, -1 when they do not. */
static s32 h_bear(SVECTOR *a, SVECTOR *b) {
    ev_add(&c_ev, ps1ram, K_BEAR, memcmp(a, ps1ram + R + 0x14, 8) == 0 ? (s32)(R + 0x14) : -1, memcmp(b, ps1ram + PLR + 0x14, 8) == 0 ? (s32)(PLR + 0x14) : -1, 0, 0);
    return bear_ret;
}

/* ---- the model: the asm's control flow ---- */
typedef enum {
    F_NONE,
    F_FIRST_INV,     /* f0B tested the other way round */
    F_FAC_1,         /* state 1's first call sets fAC = 2 */
    F_NO_SOUND,      /* state 1's first call plays no sound */
    F_SOUND_ID,      /* sound 0xCA */
    F_FAC_3,         /* state 3's first call sets fAC = 3 */
    F_MIX_SWAP,      /* the weights of the blend swapped */
    F_DIV_FLOOR,     /* the division by 14 rounds down */
    F_CNT_AFTER,     /* the blend uses cnt + 1 */
    F_FA7_NO,        /* the state change at fA7 == 1 */
    F_F56_KEEP,      /* f56 is not reset at the state change */
    F_CNT_SUM1,      /* the counter from the entry at +0x52E only */
    F_NO_F0B_RESET,  /* f0B stays 1 at the state change of state 0 */
    F_ODD_BIT1,      /* the odd test on bit 1 */
    F_NO_44,         /* +0x44 not set before the move */
    F_MOVE_ARG,      /* Actor_move_by_heading's second argument 0x200 */
    F_ZERO_NO,       /* the reset at 1 instead of 0 */
    F_ENTRY_ED,      /* the table entry taken from the index +0x52D */
    F_NO_TARGET,     /* D_800B5274 not written */
    F_HIT_ANY,       /* the direction from hit != 0 */
    F_DIR_SWAP,      /* the directions swapped */
    F_ANG_800,       /* the bearing taken + 0x800 instead of + 0x1000 */
    F_TURN_NOMASK,   /* the turn not masked to 12 bits */
    F_TURN_SWAP,     /* both branches use the else formula */
    F_NO_STATE_INC,  /* state 1's reset leaves the state */
    F_DIR_32,        /* state 2 turns by 32 per step */
    F_S2_LT,         /* state 2 ends below 0 instead of at 0 */
    F_S2_BEFORE,     /* state 2 tests cnt before the decrement */
    F_S3_ANY,        /* state 3 sets the flag without fA7 */
    F_STATE2_NOCF,   /* state 2 calls St05_spawn_kind3_fx_at_four_points never */
    F_NFLAW
} Flaw;
static const char *const FLAW_NAME[F_NFLAW] = {"none", "f0B inverted", "state 1 first fAC 2", "no sound", "sound id", "state 3 first fAC 3", "weights swapped", "division floors", "cnt + 1 in the blend",
                                               "fA7 == 1", "f56 kept", "counter from one entry", "f0B kept", "odd on bit 1", "no +0x44", "move argument", "reset at 1", "entry from +0x52D",
                                               "no D_800B5274", "direction from hit != 0", "directions swapped", "bearing + 0x800", "turn not masked", "turn formula of the else branch",
                                               "state not advanced", "state 2 turns by 32", "state 2 ends below 0", "state 2 tests before the decrement", "state 3 without fA7", "state 2 without the odd call"};

/* the asm's division of the blend: a multiply by 0x92492493, the high word, + the dividend, >> 3, minus the sign */
static s32 div14(s32 x) {
    s32 hi = (s32)(((int64_t)x * (int64_t)(s32)0x92492493) >> 32);

    return ((hi + x) >> 3) - (x >> 31);
}

static void model(u8 *img, Flaw f, Evs *ev) {
    u32 st = img[R + 0xA];
    int first = f == F_FIRST_INV ? img[R + 0xB] != 0 : img[R + 0xB] == 0;
    s32 fa7 = (s8)img[R + 0xA7];
    s32 c, v;

    ev->n = 0;
    if (first) {
        img[R + 0xB] = 1;
        if (st == 1) {
            img[R + 0xAC] = f == F_FAC_1 ? 2 : 3;
            if (f != F_NO_SOUND) {
                ev_add(ev, img, K_SOUND, f == F_SOUND_ID ? 0xCA : 0xCB, R + 0x14, 0, 0);
            }
        } else if (st == 0) {
            img[R + 0xAC] = 2;
        } else if (st == 3) {
            img[R + 0xAC] = f == F_FAC_3 ? 3 : 4;
        }
        return;
    }
    switch (st) {
    case 0: {
        s32 cnt = (s16)get(img, R + 0x444, 2), w6 = (s16)get(img, R + 0x506, 2), w4 = (s16)get(img, R + 0x4FE, 2), mix;

        if (f == F_CNT_AFTER) {
            cnt++;
        }
        mix = f == F_MIX_SWAP ? cnt * w4 + (14 - cnt) * w6 : cnt * w6 + (14 - cnt) * w4;
        if (f == F_DIV_FLOOR) {
            v = mix / 14;
            if (mix % 14 != 0 && mix < 0) {
                v--;
            }
        } else {
            v = div14(mix);
        }
        put(img, R + 0x444, 2, get(img, R + 0x444, 2) + 1);
        put(img, R + 0x56, 2, v);
        if (f == F_FA7_NO ? fa7 == 1 : fa7 == -1) {
            u32 e1 = img[R + 0x52E], e2 = img[R + 0x52D];

            img[R + 0xA] = st + 1;
            if (f != F_NO_F0B_RESET) {
                img[R + 0xB] = 0;
            }
            if (f != F_F56_KEEP) {
                put(img, R + 0x56, 2, get(img, R + 0x506, 2));
            }
            put(img, R + 0x444, 2, get(img, TAB + 8 * e1 + 6, 2) + (f == F_CNT_SUM1 ? 0 : get(img, TAB + 8 * e2 + 6, 2)));
        }
        break;
    }
    case 1:
        if ((get(img, R + 0x444, 2) & (f == F_ODD_BIT1 ? 2 : 1)) != 0) {
            ev_add(ev, img, K_CF, 0, 0, 0, R);
        }
        if (f != F_NO_44) {
            put(img, R + 0x44, 2, 0x400);
        }
        ev_add(ev, img, K_MOVE, f == F_MOVE_ARG ? 0x200 : 0x400, 0, 0, R);
        c = (s32)get(img, R + 0x444, 2) - 1;
        put(img, R + 0x444, 2, c);
        if (f == F_ZERO_NO ? (c & 0xFFFF) <= 1 : (c & 0xFFFF) == 0) {
            u32 ent = img[R + (f == F_ENTRY_ED ? 0x52D : 0x52E)];
            s32 hit, bear, ang, t, dir;

            put(img, R + 0x44, 2, 0);
            memmove(img + R + 0x14, img + TAB + 8 * ent, 8);
            if (f != F_NO_TARGET) {
                memmove(img + PLR + 0xC4, img + PLR + 0x14, 8);
            }
            memmove(img + R + 0xC4, img + R + 0x14, 8);
            put(img, R + 0x508, 2, 2);
            put(img, R + 0x50A, 2, 9);
            put(img, R + 0x50C, 2, 4);
            hit = hit_ret;
            ev_add(ev, img, K_HIT, R, PLR, R + 0x508, R + 0x510);
            bear = bear_ret;
            ev_add(ev, img, K_BEAR, R + 0x14, PLR + 0x14, 0, 0);
            ang = (bear + (f == F_ANG_800 ? 0x800 : 0x1000)) & 0xFFF;
            if (f == F_HIT_ANY ? hit != 0 : (hit & 1) != 0) {
                dir = f == F_DIR_SWAP ? 1 : -1;
                t = (s32)get(img, R + 0x56, 2) - (ang - 0x1000);
                if (f == F_TURN_SWAP) {
                    t = ang - ((s32)get(img, R + 0x56, 2) - 0x1000);
                }
            } else {
                dir = f == F_DIR_SWAP ? -1 : 1;
                t = ang - ((s32)get(img, R + 0x56, 2) - 0x1000);
            }
            img[R + 0x52F] = (u8)dir;
            if (f != F_TURN_NOMASK) {
                t &= 0xFFF;
            }
            put(img, R + 0x444, 2, t / 64);
            if (f != F_NO_STATE_INC) {
                img[R + 0xA] = st + 1;
            }
        }
        break;
    case 2: {
        s32 dir;

        if (f != F_STATE2_NOCF && (get(img, R + 0x444, 2) & 1) != 0) {
            ev_add(ev, img, K_CF, 0, 0, 0, R);
        }
        dir = (s8)img[R + 0x52F];
        put(img, R + 0x56, 2, (get(img, R + 0x56, 2) + dir * (f == F_DIR_32 ? 32 : 64)) & 0xFFF);
        c = (s32)get(img, R + 0x444, 2) - 1;
        if (f == F_S2_BEFORE) {
            c = (s16)get(img, R + 0x444, 2);
        }
        put(img, R + 0x444, 2, (s32)get(img, R + 0x444, 2) - 1);
        if (!(f == F_S2_LT ? (s16)c >= 0 : (s16)c > 0)) {
            img[R + 0xB] = 0;
            img[R + 0xA] = st + 1;
        }
        break;
    }
    case 3:
        if (f == F_S3_ANY || fa7 == -1) {
            put(img, R + 0x440, 2, get(img, R + 0x440, 2) | 1);
        }
        break;
    default:
        break;
    }
}

static int rej[F_NFLAW];

static int cmp_win(const u8 *a, const u8 *b) {
    return memcmp(a + R, b + R, WR_LEN) == 0 && memcmp(a + WP_OFF, b + WP_OFF, WP_LEN) == 0 && memcmp(a + WT_OFF, b + WT_OFF, WT_LEN) == 0;
}
static int cmp_all(const char *what, const char *which, const u8 *want, const u8 *got) {
    u32 k;

    for (k = 0; k < PS1_RAM_SIZE; k++) {
        if (want[k] != got[k]) {
            fprintf(stderr, "St05_step_dash_to_point_face_player(%s): %s differs at RAM 0x%X: 0x%02X, want 0x%02X\n", what, which, k, got[k], want[k]);
            return 1;
        }
    }
    return 0;
}

/* a literal expectation: the stores over the case's start state, and the calls */
typedef struct {
    u32 off, len, val;
} St;

/* one case: the start state is `base_ram` (the windows; the rest is keep_ram); `lit_ev` (may be NULL) and `post` are the literal expectation */
static void run_case(const char *what, const Evs *lit_ev, const St *post, int npost) {
    int ok = 1, f, k;

    windows(ps1ram, base_ram);
    c_ev.n = 0;
    st05__St05_step_dash_to_point_face_player((StgRec *)(ps1ram + R));
    memcpy(c_ram, ps1ram, PS1_RAM_SIZE);
    windows(ps1ram, keep_ram);

    memcpy(m_ram, keep_ram, PS1_RAM_SIZE);
    windows(m_ram, base_ram);
    model(m_ram, F_NONE, &m_ev);
    if (!ev_equal(&c_ev, &m_ev)) {
        ev_report(what, &c_ev, &m_ev);
        ok = 0;
    }
    if (cmp_all(what, "the C against the model", m_ram, c_ram)) {
        ok = 0;
    }
    if (lit_ev != NULL) {
        memcpy(exp_ram, keep_ram, PS1_RAM_SIZE);
        windows(exp_ram, base_ram);
        for (k = 0; k < npost; k++) {
            put(exp_ram, post[k].off, post[k].len, post[k].val);
        }
        if (!ev_equal(lit_ev, &m_ev)) {
            ev_report("the model against the literal row", &m_ev, lit_ev);
            ok = 0;
        }
        if (!ev_equal(lit_ev, &c_ev)) {
            ev_report("the literal row", &c_ev, lit_ev);
            ok = 0;
        }
        if (cmp_all(what, "the literal image against the C", exp_ram, c_ram) || cmp_all(what, "the literal image against the model", exp_ram, m_ram)) {
            ok = 0;
        }
    }
    FT_CHECK(ok);
    for (f = F_NONE + 1; f < F_NFLAW; f++) {
        Evs fe;

        memcpy(m_ram, keep_ram, PS1_RAM_SIZE);
        windows(m_ram, base_ram);
        model(m_ram, (Flaw)f, &fe);
        if (!ev_equal(&fe, &c_ev) || !cmp_win(m_ram, c_ram)) {
            rej[f]++;
        }
    }
}

static u32 rng_state = 0xB534B01u;
static u32 rng(void) { /* xorshift32, a fixed seed */
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

/* a fresh start state: the windows random, the record's fields as given */
static void fresh(u8 st, u8 f0b, u32 cnt, s32 fa7) {
    u32 k;

    for (k = 0; k < WR_LEN; k++) {
        base_ram[R + k] = (u8)rng();
    }
    for (k = 0; k < WP_LEN; k++) {
        base_ram[WP_OFF + k] = (u8)rng();
    }
    for (k = 0; k < WT_LEN; k++) {
        base_ram[WT_OFF + k] = (u8)rng();
    }
    base_ram[R + 0xA] = st;
    base_ram[R + 0xB] = f0b;
    put(base_ram, R + 0x444, 2, cnt);
    base_ram[R + 0xA7] = (u8)fa7;
    hit_ret = 0;
    bear_ret = 0;
}
#define W(o, n, v) put(base_ram, R + (o), (n), (u32)(v))
#define P(o, n, v)                                          \
    do {                                                    \
        post[np].off = R + (o);                             \
        post[np].len = (n);                                 \
        post[np].val = (u32)(v);                            \
        np++;                                               \
    } while (0)
#define PA(a, n, v)                                         \
    do {                                                    \
        post[np].off = (a);                                 \
        post[np].len = (n);                                 \
        post[np].val = (u32)(v);                            \
        np++;                                               \
    } while (0)

static void evs(Evs *l, int n, const Ev *e) {
    l->n = n;
    memcpy(l->e, e, sizeof(Ev) * (size_t)n);
}

void functest_st05_St05_step_dash_to_point_face_player(void) {
    St post[40];
    Ev evl[8];
    Evs w_ev;
    int np, i, k;

    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(base_ram, keep_ram, PS1_RAM_SIZE);
    ft_hook_Sound_queue_command_at = h_sound;
    ft_hook_Actor_move_by_heading = h_move;
    ft_hook_st05_8011CF8C = h_cf;
    ft_hook_Actor_probe_target_direction = h_hit;
    ft_hook_Bearing_between_svec = h_bear;
    memset(rej, 0, sizeof rej);
    (void)args_ok;

    /* 1. the first call of a state: f0B = 1 and the animation byte; state 1 plays sound 0xCB at R + 0x14 (the snapshot of the call shows f0B set, the other fields as they are) */
    for (k = 0; k < 6; k++) {
        static const u8 sts[6] = {0, 1, 2, 3, 4, 0xFF};
        static const u8 fac[6] = {2, 3, 0, 4, 0, 0};

        fresh(sts[k], 0, 7, 0xFF);
        np = 0;
        P(0xB, 1, 1);
        if (fac[k] != 0) {
            P(0xAC, 1, fac[k]);
        }
        if (k == 1) {
            evl[0] = (Ev){K_SOUND, 0xCB, (s32)(R + 0x14), 0, 0, (u32)get(base_ram, R + 0x44, 2), 7, (u32)get(base_ram, R + 0x508, 2), (u32)get(base_ram, R + 0x50A, 2),
                          (u32)get(base_ram, R + 0x50C, 2), get8(base_ram, R + 0x14)};
            evs(&w_ev, 1, evl);
        } else {
            evs(&w_ev, 0, evl);
        }
        run_case("first call", &w_ev, post, np);
    }

    /* 2. state 0: cnt 7, +0x506 = 140, +0x4FE = 280: mix = 7 * 140 + 7 * 280 = 2940, / 14 = 210; cnt = 8; fA7 not -1: nothing else */
    fresh(0, 1, 7, 0);
    W(0x506, 2, 140);
    W(0x4FE, 2, 280);
    np = 0;
    P(0x56, 2, 210);
    P(0x444, 2, 8);
    evs(&w_ev, 0, evl);
    run_case("state 0 blend", &w_ev, post, np);

    /* a negative mix rounds towards zero: cnt 3, +0x506 = -5, +0x4FE = 0: mix = -15, -15 / 14 = -1 (0xFFFF); cnt 4 */
    fresh(0, 1, 3, 0x7F);
    W(0x506, 2, (u16)-5);
    W(0x4FE, 2, 0);
    np = 0;
    P(0x56, 2, 0xFFFF);
    P(0x444, 2, 4);
    evs(&w_ev, 0, evl);
    run_case("state 0 negative blend", &w_ev, post, np);

    /* the counter as a signed halfword: 0xFFFE = -2, weights 14 and 1: mix = -28 + 16 = -12, -12 / 14 = 0; cnt 0xFFFF */
    fresh(0, 1, 0xFFFE, 0);
    W(0x506, 2, 14);
    W(0x4FE, 2, 1);
    np = 0;
    P(0x56, 2, 0);
    P(0x444, 2, 0xFFFF);
    evs(&w_ev, 0, evl);
    run_case("state 0 signed counter", &w_ev, post, np);

    /* fA7 = -1: state 1, f0B = 0, f56 = +0x506 (as an unsigned halfword), cnt = w[+0x52E] + w[+0x52D] from the table (entry 3 w = 5, entry 2 w = 7) */
    fresh(0, 1, 7, 0xFF);
    W(0x506, 2, 0x8123);
    W(0x4FE, 2, 0);
    W(0x52E, 1, 3);
    W(0x52D, 1, 2);
    put(base_ram, TAB + 8 * 3 + 6, 2, 5);
    put(base_ram, TAB + 8 * 2 + 6, 2, 7);
    np = 0;
    P(0xA, 1, 1);
    P(0xB, 1, 0);
    P(0x56, 2, 0x8123);
    P(0x444, 2, 12);
    evs(&w_ev, 0, evl);
    run_case("state 0 to 1", &w_ev, post, np);

    /* 3. state 1: cnt 5 (odd): St05_spawn_kind3_fx_at_four_points(R), +0x44 = 0x400, Actor_move_by_heading(R, 0x400, 0, 0) (the snapshot: cnt 5 still, f44 0x400), cnt 4; cnt 2: no odd call, cnt 1 */
    for (k = 0; k < 2; k++) {
        u32 cnt = k == 0 ? 5 : 2;

        fresh(1, 1, cnt, 0);
        np = 0;
        P(0x44, 2, 0x400);
        P(0x444, 2, cnt - 1);
        i = 0;
        if (k == 0) {
            evl[i++] = (Ev){K_CF, 0, 0, 0, (s32)R, (u32)get(base_ram, R + 0x44, 2), 5, (u32)get(base_ram, R + 0x508, 2), (u32)get(base_ram, R + 0x50A, 2), (u32)get(base_ram, R + 0x50C, 2),
                            get8(base_ram, R + 0x14)};
        }
        evl[i++] = (Ev){K_MOVE, 0x400, 0, 0, (s32)R, 0x400, cnt, (u32)get(base_ram, R + 0x508, 2), (u32)get(base_ram, R + 0x50A, 2), (u32)get(base_ram, R + 0x50C, 2), get8(base_ram, R + 0x14)};
        evs(&w_ev, i, evl);
        run_case("state 1 count down", &w_ev, post, np);
    }

    /* the counter 0 wraps to 0xFFFF (not zero): the odd call and the move run, nothing else */
    fresh(1, 1, 0, 0);
    np = 0;
    P(0x44, 2, 0x400);
    P(0x444, 2, 0xFFFF);
    evl[0] = (Ev){K_MOVE, 0x400, 0, 0, (s32)R, 0x400, 0, (u32)get(base_ram, R + 0x508, 2), (u32)get(base_ram, R + 0x50A, 2), (u32)get(base_ram, R + 0x50C, 2), get8(base_ram, R + 0x14)};
    evs(&w_ev, 1, evl);
    run_case("state 1 wrap", &w_ev, post, np);

    /* cnt 1 reaches 0: odd call, move (+0x44 = 0x400, cnt 1), then +0x44 = 0, the entry 4 of the table {1, 2, 3, 4} to R + 0x14, the player position {10, 20, 30, 40} to D_800B5274 and the entry to R + 0xC4,
     * +0x508 = 2, +0x50A = 9, +0x50C = 4, the probe (hit 1: dir -1; f56 0x100, bearing 0x200: ang 0x200, t = 0x100 - (0x200 - 0x1000) = 0xF00, cnt 0xF00 / 64 = 60, state 2);
     * the probe with hit 2: dir 1, t = 0x200 - (0x100 - 0x1000) = 0x1100, & 0xFFF = 0x100, cnt 4 */
    for (k = 0; k < 2; k++) {
        static const s16 ent[4] = {1, 2, 3, 4};
        static const s16 plp[4] = {10, 20, 30, 40};
        uint64_t entv, plv;

        fresh(1, 1, 1, 0);
        W(0x52E, 1, 4);
        for (i = 0; i < 4; i++) {
            put(base_ram, TAB + 8 * 4 + 2 * i, 2, (u16)ent[i]);
            put(base_ram, PLR + 0x14 + 2 * i, 2, (u16)plp[i]);
        }
        W(0x56, 2, 0x100);
        hit_ret = k == 0 ? 1 : 2;
        bear_ret = 0x200;
        entv = get8(base_ram, TAB + 8 * 4);
        plv = get8(base_ram, PLR + 0x14);
        np = 0;
        P(0x44, 2, 0);
        PA(R + 0x14, 4, (u32)entv);
        PA(R + 0x18, 4, (u32)(entv >> 32));
        PA(R + 0xC4, 4, (u32)entv);
        PA(R + 0xC8, 4, (u32)(entv >> 32));
        PA(PLR + 0xC4, 4, (u32)plv);
        PA(PLR + 0xC8, 4, (u32)(plv >> 32));
        P(0x508, 2, 2);
        P(0x50A, 2, 9);
        P(0x50C, 2, 4);
        P(0x52F, 1, k == 0 ? 0xFF : 1);
        P(0x444, 2, k == 0 ? 60 : 4);
        P(0xA, 1, 2);
        evl[0] = (Ev){K_CF, 0, 0, 0, (s32)R, (u32)get(base_ram, R + 0x44, 2), 1, (u32)get(base_ram, R + 0x508, 2), (u32)get(base_ram, R + 0x50A, 2), (u32)get(base_ram, R + 0x50C, 2),
                      get8(base_ram, R + 0x14)};
        evl[1] = (Ev){K_MOVE, 0x400, 0, 0, (s32)R, 0x400, 1, (u32)get(base_ram, R + 0x508, 2), (u32)get(base_ram, R + 0x50A, 2), (u32)get(base_ram, R + 0x50C, 2), get8(base_ram, R + 0x14)};
        evl[2] = (Ev){K_HIT, (s32)R, (s32)PLR, (s32)(R + 0x508), (s32)(R + 0x510), 0, 0, 2, 9, 4, entv};
        evl[3] = (Ev){K_BEAR, (s32)(R + 0x14), (s32)(PLR + 0x14), 0, 0, 0, 0, 2, 9, 4, entv};
        evs(&w_ev, 4, evl);
        run_case("state 1 reset", &w_ev, post, np);
    }

    /* 4. state 2: cnt 3, dir -1 (0xFF), f56 0x20: odd call; f56 = (0x20 - 64) & 0xFFF = 0xFE0; cnt 2: stays. cnt 1: odd call, cnt 0: f0B 0, state 3. cnt 0: wraps to 0xFFFF = -1: advances. dir +1 */
    for (k = 0; k < 5; k++) {
        static const u32 cn[5] = {3, 1, 0, 4, 2};
        static const u32 dr[5] = {0xFF, 0xFF, 1, 1, 0x80};
        u32 c = cn[k], f56 = 0x20 + 0x30 * (u32)k;
        s32 d = (s8)dr[k];
        u32 nf = (f56 + (u32)(d * 64)) & 0xFFF, nc = (c - 1) & 0xFFFF;

        fresh(2, 1, c, 0);
        W(0x56, 2, f56);
        W(0x52F, 1, dr[k]);
        np = 0;
        P(0x56, 2, nf);
        P(0x444, 2, nc);
        if ((s16)nc <= 0) {
            P(0xB, 1, 0);
            P(0xA, 1, 3);
        }
        i = 0;
        if (c & 1) {
            evl[i++] = (Ev){K_CF, 0, 0, 0, (s32)R, (u32)get(base_ram, R + 0x44, 2), c, (u32)get(base_ram, R + 0x508, 2), (u32)get(base_ram, R + 0x50A, 2), (u32)get(base_ram, R + 0x50C, 2),
                            get8(base_ram, R + 0x14)};
        }
        evs(&w_ev, i, evl);
        run_case("state 2", &w_ev, post, np);
    }

    /* 5. state 3: fA7 = -1 sets bit 0 of the flag halfword +0x440; any other fA7 does nothing; the states 4, 5 and 0xFF with f0B set do nothing */
    fresh(3, 1, 9, 0xFF);
    W(0x440, 2, 0x1230);
    np = 0;
    P(0x440, 2, 0x1231);
    evs(&w_ev, 0, evl);
    run_case("state 3 flag", &w_ev, post, np);
    fresh(3, 1, 9, 0xFE);
    W(0x440, 2, 0x1230);
    np = 0;
    evs(&w_ev, 0, evl);
    run_case("state 3 no flag", &w_ev, post, np);
    for (k = 0; k < 3; k++) {
        static const u8 sts[3] = {4, 5, 0xFF};

        fresh(sts[k], 1, 9, 0xFF);
        np = 0;
        evs(&w_ev, 0, evl);
        run_case("other state", &w_ev, post, np);
    }

    /* 6. the seeded sweep: the model (unflawed) equals the C; every flawed model is run on the same cases */
    for (k = 0; k < 6000; k++) {
        u32 x = rng(), st, f0b, cnt;
        s32 fa7;

        st = x % 12;
        st = st < 3 ? 0 : st < 6 ? 1 : st < 8 ? 2 : st < 10 ? 3 : (x >> 8) & 1 ? 0xFF : 4 + (x >> 9) % 3;
        f0b = (x >> 12) % 5 == 0 ? 0 : 1 + (x >> 16) % 2 * 0x7F;
        x = rng();
        fa7 = (x & 3) != 0 ? 0xFF : (s32)((x >> 8) & 0xFF);
        if (st == 0) {
            cnt = (x >> 4) & 1 ? (u32)((x >> 16) % 41000) - 20000 : (x >> 16) % 20;
        } else if (st == 1) {
            cnt = (x >> 4) % 4 == 0 ? 1 : (x >> 4) % 9 == 0 ? (x >> 16) & 0xFFFF : (x >> 16) % 12;
        } else {
            cnt = (x >> 4) % 5 == 0 ? (x >> 16) & 0xFFFF : (x >> 16) % 8;
        }
        fresh((u8)st, (u8)f0b, cnt & 0xFFFF, fa7);
        x = rng();
        hit_ret = (x & 1) ? (s32)(x >> 8) : (s32)(x >> 8) & 3;
        bear_ret = (s32)((rng() >> 4) % 0x60000) - 0x30000;
        if ((x & 6) == 0) {
            W(0x52F, 1, 0xFF);
        } else if ((x & 6) == 2) {
            W(0x52F, 1, 1);
        }
        run_case("sweep", NULL, NULL, 0);
    }

    for (i = F_NONE + 1; i < F_NFLAW; i++) {
        if (rej[i] == 0) {
            fprintf(stderr, "St05_step_dash_to_point_face_player: flawed model %d (%s) was never rejected\n", i, FLAW_NAME[i]);
        }
        FT_CHECK(rej[i] > 0);
    }

    ft_hook_Sound_queue_command_at = NULL;
    ft_hook_Actor_move_by_heading = NULL;
    ft_hook_st05_8011CF8C = NULL;
    ft_hook_Actor_probe_target_direction = NULL;
    ft_hook_Bearing_between_svec = NULL;
    memcpy(ps1ram, keep_ram, PS1_RAM_SIZE);
}
