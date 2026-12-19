/* DATA-OK: test file, not game data (record offsets, masks and synthetic values only; the rows' numbers are hand-derived). */
/* Equivalence test of `Chase_step_toward_player_with_yaw` (MATCHING since m7-lane6gap1) (src/main/game_800358F0.c; asm: asm/us/main/nonmatchings/game_800358F0/Chase_step_toward_player_with_yaw.s of the matching build's
 * split, 0x4CC bytes): the per-frame step of a chase record (m7-userpath17). B = the record (bytes +0..+0xF), O = the actor record it follows, P = the player work Player_work
 * (the player's position is the halfwords Player_work_pos/C6/C8 = P+0x14..), ROW = the table Chase_initial_ticks_by_kind (4 bytes per kind = B+6: +0 first timer, +1 reload, +2 limit):
 *   - the limit: the word O+0x80 must be (unsigned) below ROW[kind][2] << 20, else B+7 := 0 and 0 is returned;
 *   - B+7 == 1 (state 1): the player's 8 bytes are copied (sp28, two words); sp30 = player - B per axis (halfwords, signed); an axis with sp30 + 0x687E above 0xD0FC (unsigned)
 *     clears B+7 and returns 0 (x, then y, then z, no call made yet); VectorNormalS(sp30, sp20); Math_steer_direction(sp18, sp20, B+8, 0x165, 0xFF069DA); B+8/A/C := sp18; sp20 := B+0/2/4;
 *     sp18 := sp18 * 25 >> 10; B+0/2/4 += sp18 (halfwords wrap); Map_probe_move_blocked(B, B, Chase_player_probe_vector, 0xFFFF) nonzero clears B+7 and returns 0; sp20 += sp18 >> 1 (signed halfwords);
 *     Map_probe_move_blocked(sp20, sp20, Chase_player_probe_vector, 0xFFFF) nonzero clears B+7 and returns 0; B+0xE -= 1, zero clears B+7 and returns 0; B + 0/2/4 within 100 of the player (u16 (new - player + 0x64)
 *     below 0xC8 per axis, x then y then z; a miss returns 0 with B+7 and the moved position kept); then, with the scratchpad byte 0x75 == 2, Sound_queue_command(0x9C, 0, 0);
 *     B+7 := 2, B+0xE := ROW[kind][1], return Player_get_camouflage_timer() < 1;
 *   - B+7 == 2: Player_get_camouflage_timer() > 0 (signed halfword Player_camouflage_timer): B+0xE := 0, B+7 := 0, return 0; else Hud_life_gauge_blink_once() (Hud_life_gauge_blink := 1), Actor_probe_player_direction(O, P, nines, sp30,
 *     (s16) arg2); bit 4 of its result set: B+0xE -= 1, zero clears B+7 and returns 0, else returns 1; bit 4 clear: B+0xE := ROW[kind][1], return 1;
 *   - any other B+7 (0, 3..255): Actor_probe_player_direction(O, P, zeros, sp30, (s16) arg2) with bit 4 set returns 0; else B+7 := 1, B+0 := O+0x14, B+2 := O+0x16 + ((signed byte B+0xF) << 4),
 *     B+4 := O+0x18, B+8/A/C := the player's position - B+0/2/4, B+0xE := ROW[kind][0], return 0.
 * The callees Sound_queue_command (the queue record at Sound_queue_tail), Player_get_camouflage_timer and Hud_life_gauge_blink_once run for real (production C); VectorNormalS is the real HLE. Actor_probe_player_direction and
 * Math_steer_direction (asm) and Map_probe_move_blocked (tested in its own file) are replaced through the hooks of wraps.h by recording doubles: **test doubles, not the production callees**.
 * The answers are the case's script (the probe's two answers, Actor_probe_player_direction's result); Math_steer_direction's output is the case's fixed vector or a formula of its inputs
 * (c0 + d0, c1 - d1, c2 ^ d2), so the steering argument and the direction are observed. What each double records at its entry: the pointers (as offsets into ps1ram, 0xFFFFFFFF for a
 * stack object), BOTH vectors of Map_probe_move_blocked (the contents of the first and of the second, and whether they are the same object: the function passes one vector twice), and
 * the memory the record shows (the flag byte Hud_life_gauge_blink that Hud_life_gauge_blink_once stores 1 into before Actor_probe_player_direction is called, the state, timer and height bytes, the position and the
 * velocity); all compared with the model's and the literal rows'. A double may also store into the record when it returns (the case's script: the position halfwords, the state,
 * the timer or the height byte), at the same point of the model; the expected images and the literal rows include those stores.
 * The places of the record and of the actor record are parameters of the case (BLK, BLK_B, and the two that overlap the helpers' storage: BLK_FLAG, where the timer byte is the
 * flag byte Hud_life_gauge_blink, and BLK_V96, where the timer and height bytes are the halfword Player_camouflage_timer).
 * Two independent expectations: (1) the literal rows (hand-derived: the changes to the pre-image, the answer and the calls; no model; 65 rows); (2) `model()`, the asm's sequence
 * on a shadow image of the windows, in the asm's access order (each load and store of the record at the point the asm makes it, around the helper calls too). The model is checked
 * against every row; the C against both. ALL of ps1ram and ALL of the scratchpad are compared after every call (sf_diff, with its stray-byte controls). FLAW_MAX flawed models (one
 * change each; 46 and 47: a wrong first vector of a probe; 48: Hud_life_gauge_blink_once's store after the call; 49 and 50: the timer read before the callees) must each be rejected by the
 * literal rows and by the seeded sweep.
 * Fixture bounds: B, O and the player work are disjoint (B may lie over the flag byte and the answer halfword); the vector to the player is never zero when state 1 passes its gates (the library's VectorNormalS never returns for it;
 * the PC stops), and a component beyond +-0x687E never reaches it (the gates), so its sum of squares stays below 2^31. */
#include "functest.h"
#include "gamehelpers.h"
#include "screenfix.h"
#include "wraps.h"
#include "psyq/libgte.h"

#include <stdlib.h>
#include "movecheck.h"


#define BLK 0x000C8000u
#define BLK_LEN 0x60u
#define OBJ 0x000CA000u
#define OBJ_LEN 0x100u
#define PLW 0x000B51B0u
#define PLW_WIN 0x000B51C0u
#define PLW_LEN 0x20u
#define ROW 0x000899ACu
#define ROW_LEN 0x40u
#define FL84 0x000BBD84u
#define V96 0x000BBD96u
#define QPTR 0x00098938u
#define QBASE 0x000BE4F8u
#define QSENT 0x000BE6D8u
#define QSLOTS 24u
#define BLK_B 0x000CC000u               /* a second plain place for the record */
#define OBJ_B 0x000CE000u               /* and for the actor record */
#define BLK_FLAG (FL84 - 0xEu)          /* the record's timer byte (+0xE) is the flag byte Hud_life_gauge_blink_once stores 1 into */
#define BLK_V96 (V96 - 0xEu)            /* the record's timer and height bytes (+0xE, +0xF) are the halfword Player_get_camouflage_timer reads */
#define FLAW_MAX 50

/* ---- the case ---- */
typedef struct {
    u8 st, kind, f0f, tim, s75, f84;
    s16 pos[3], vel[3], opos[3], ppos[3], v96;
    u32 w80, qslot;
    s32 arg2, r30, r49a, r49b;
    int fixed;
    s16 sout[3];
    u32 blk, obj; /* where the record and the actor record lie (offsets into ps1ram) */
    /* the writes a callee double makes into the record when it returns (index 0: Actor_probe_player_direction, 1 and 2: the first and the second Map_probe_move_blocked, 3: Math_steer_direction): target
     * 0 none, 1..3 the halfword at +0, +2, +4, 4 the byte +7, 5 the byte +0xE, 6 the byte +0xF */
    u8 swt[4];
    u16 swv[4];
} Case;

/* the memory the record shows when a callee double is entered (the flag byte Hud_life_gauge_blink_once stores into included) */
typedef struct {
    u8 fl84, st, tim, f0f;
    s16 pos[3], vel[3];
} Snap;

/* the calls the doubles recorded (and the model predicts) */
typedef struct {
    u32 n30, obj30, pl30;
    s16 a30[3];
    s32 c30;
    u32 n49, dst49[2], src49[2], tab49[2], mask49[2];
    s16 sv49[2][3];
    s16 dv49[2][3]; /* the contents of the first vector at the call */
    u32 same49[2];  /* the first vector is the second (dst == src) */
    u32 n33, out33, cur33;
    s16 dir33[3], cv33[3];
    s32 a33, b33;
    Snap s30, s49[2], s33;
} Logs;

static Case g_case;
static Logs g_act;

static u32 poff(const void *p) {
    const u8 *q = p;

    return (q >= ps1ram && q < ps1ram + PS1_RAM_SIZE) ? (u32)(q - ps1ram) : 0xFFFFFFFFu;
}

static void steer_calc(s16 o[3], const s16 d[3], const s16 c[3]) {
    o[0] = (s16)(c[0] + d[0]);
    o[1] = (s16)(c[1] - d[1]);
    o[2] = (s16)(c[2] ^ d[2]);
}

static void snap_ram(Snap *s, u32 blk) {
    const u8 *b = ps1ram + blk;

    s->fl84 = ps1ram[FL84];
    s->st = b[7]; /* PS1-layout */
    s->tim = b[0xE]; /* PS1-layout */
    s->f0f = b[0xF]; /* PS1-layout */
    memcpy(s->pos, b, sizeof(s->pos));
    memcpy(s->vel, b + 8, sizeof(s->vel)); /* PS1-layout */
}

static void snap_img(Snap *s, SfImg *m, u32 blk) {
    u32 i;

    s->fl84 = sf_ld8(m, FL84);
    s->st = sf_ld8(m, blk + 7);
    s->tim = sf_ld8(m, blk + 0xE);
    s->f0f = sf_ld8(m, blk + 0xF);
    for (i = 0; i < 3; i++) {
        s->pos[i] = (s16)sf_ld16(m, blk + 2 * i);
        s->vel[i] = (s16)sf_ld16(m, blk + 8 + 2 * i);
    }
}

/* the scripted write of callee `idx`: on the live RAM (the double) and on the image (the model), at the same point of the call */
static void ram_script(const Case *c, int idx) {
    u8 *b = ps1ram + c->blk;
    u16 v = c->swv[idx];

    /* PS1-layout: the chase record's position halfwords +0..+5, state +7, timer +0xE and height step +0xF */
    switch (c->swt[idx]) {
    case 1: case 2: case 3: memcpy(b + 2 * (c->swt[idx] - 1), &v, 2); break; /* PS1-layout */
    case 4: b[7] = (u8)v; break; /* PS1-layout */
    case 5: b[0xE] = (u8)v; break; /* PS1-layout */
    case 6: b[0xF] = (u8)v; break; /* PS1-layout */
    default: break;
    }
}

static void img_script(SfImg *m, const Case *c, int idx) {
    u16 v = c->swv[idx];

    switch (c->swt[idx]) {
    case 1: case 2: case 3: sf_st16(m, c->blk + 2 * (c->swt[idx] - 1), v); break;
    case 4: sf_st8(m, c->blk + 7, (u8)v); break;
    case 5: sf_st8(m, c->blk + 0xE, (u8)v); break;
    case 6: sf_st8(m, c->blk + 0xF, (u8)v); break;
    default: break;
    }
}

static s32 hook30(u8 *obj, u8 *pl, SVECTOR *a, VECTOR *b, s32 c) {
    Logs *l = &g_act;

    FT_CHECK(b != NULL && poff(b) == 0xFFFFFFFFu);
    snap_ram(&l->s30, g_case.blk);
    ram_script(&g_case, 0);
    l->n30++;
    l->obj30 = poff(obj);
    l->pl30 = poff(pl);
    l->a30[0] = a->vx;
    l->a30[1] = a->vy;
    l->a30[2] = a->vz;
    l->c30 = c;
    return g_case.r30;
}

static void hook33(SVECTOR *out, SVECTOR *dir, SVECTOR *cur, s32 a, s32 b) {
    Logs *l = &g_act;
    s16 cv[3] = {cur->vx, cur->vy, cur->vz}, dv[3] = {dir->vx, dir->vy, dir->vz}, o[3];

    l->n33++;
    snap_ram(&l->s33, g_case.blk);
    l->out33 = poff(out);
    l->cur33 = poff(cur);
    memcpy(l->dir33, dv, sizeof(dv));
    memcpy(l->cv33, cv, sizeof(cv));
    l->a33 = a;
    l->b33 = b;
    if (g_case.fixed) {
        memcpy(o, g_case.sout, sizeof(o));
    } else {
        steer_calc(o, dv, cv);
    }
    out->vx = o[0];
    out->vy = o[1];
    out->vz = o[2];
    ram_script(&g_case, 3);
}

static s32 hook49(SVECTOR *dst, SVECTOR *src, u8 *tab, u32 mask) {
    Logs *l = &g_act;
    u32 i = l->n49++;

    if (i < 2) {
        l->dst49[i] = poff(dst);
        l->src49[i] = poff(src);
        l->same49[i] = dst == src;
        l->tab49[i] = poff(tab);
        l->mask49[i] = mask;
        l->sv49[i][0] = src->vx;
        l->sv49[i][1] = src->vy;
        l->sv49[i][2] = src->vz;
        l->dv49[i][0] = dst->vx;
        l->dv49[i][1] = dst->vy;
        l->dv49[i][2] = dst->vz;
        snap_ram(&l->s49[i], g_case.blk);
        ram_script(&g_case, 1 + (int)i);
        return i == 0 ? g_case.r49a : g_case.r49b;
    }
    return 0x7777; /* a third call: the logs then differ from any model's */
}

static void install(void) {
    ft_hook_Actor_probe_player_direction = hook30;
    ft_hook_Math_steer_direction = hook33;
    ft_hook_Map_probe_move_blocked = hook49;
}

static void uninstall(void) {
    ft_hook_Actor_probe_player_direction = NULL;
    ft_hook_Math_steer_direction = NULL;
    ft_hook_Map_probe_move_blocked = NULL;
}

static int logs_eq(const Logs *a, const Logs *b) {
    u32 i;

    if (a->n30 != b->n30 || a->n49 != b->n49 || a->n33 != b->n33) {
        return 0;
    }
    if (a->n30 && (a->obj30 != b->obj30 || a->pl30 != b->pl30 || memcmp(a->a30, b->a30, sizeof(a->a30)) != 0 || a->c30 != b->c30 || memcmp(&a->s30, &b->s30, sizeof(Snap)) != 0)) {
        return 0;
    }
    for (i = 0; i < a->n49 && i < 2; i++) {
        if (a->dst49[i] != b->dst49[i] || a->src49[i] != b->src49[i] || a->same49[i] != b->same49[i] || a->tab49[i] != b->tab49[i] || a->mask49[i] != b->mask49[i] ||
            memcmp(a->sv49[i], b->sv49[i], sizeof(a->sv49[i])) != 0 || memcmp(a->dv49[i], b->dv49[i], sizeof(a->dv49[i])) != 0 || memcmp(&a->s49[i], &b->s49[i], sizeof(Snap)) != 0) {
            return 0;
        }
    }
    if (a->n33 && (a->out33 != b->out33 || a->cur33 != b->cur33 || memcmp(a->dir33, b->dir33, sizeof(a->dir33)) != 0 || memcmp(a->cv33, b->cv33, sizeof(a->cv33)) != 0 ||
                   a->a33 != b->a33 || a->b33 != b->b33 || memcmp(&a->s33, &b->s33, sizeof(Snap)) != 0)) {
        return 0;
    }
    return 1;
}

/* ---- the image ---- */
/* the windows of one case: the places of the record and the actor record, merged with the fixed ones where they meet (two windows never share a byte) */
static void add_windows(SfImg *m, const Case *c) {
    u32 lo[8] = {c->blk - 0x20u, c->obj, PLW_WIN, ROW, FL84 - 4u, QPTR - 8u, QBASE, 0}, len[8] = {BLK_LEN, OBJ_LEN, PLW_LEN, ROW_LEN, 0x20u, 0x10u, QSENT + 0x14u - QBASE, 0};
    u32 n = 7, i, j;

    for (i = 0; i < n; i++) {
        for (j = i + 1; j < n; j++) {
            if (lo[j] < lo[i]) {
                u32 t = lo[i], u = len[i];

                lo[i] = lo[j];
                len[i] = len[j];
                lo[j] = t;
                len[j] = u;
            }
        }
    }
    for (i = 0; i + 1 < n;) {
        if (lo[i] + len[i] >= lo[i + 1]) {
            u32 end = lo[i] + len[i] > lo[i + 1] + len[i + 1] ? lo[i] + len[i] : lo[i + 1] + len[i + 1];

            len[i] = end - lo[i];
            for (j = i + 1; j + 1 < n; j++) {
                lo[j] = lo[j + 1];
                len[j] = len[j + 1];
            }
            n--;
        } else {
            i++;
        }
    }
    for (i = 0; i < n; i++) {
        sf_add(m, lo[i], len[i]);
    }
}

static void put_s16s(SfImg *m, u32 off, const s16 *v) {
    sf_st16(m, off, (u16)v[0]);
    sf_st16(m, off + 2, (u16)v[1]);
    sf_st16(m, off + 4, (u16)v[2]);
}

static void build_image(SfImg *m, const Case *c) {
    static const u8 ktab[12] = {0x31, 0x17, 0x10, 0x00, 0x22, 0x0B, 0x08, 0x00, 0x05, 0x06, 0x00, 0x00};
    u32 i;

    FT_CHECK(c->blk != 0 && c->obj != 0);
    sf_reset(m);
    add_windows(m, c);
    sf_random(m);
    for (i = 0; i < sizeof(ktab); i++) {
        sf_st8(m, ROW + i, ktab[i]);
    }
    /* where the record overlaps the flag byte or the halfword, the later store wins (f84, then v96): the case's timer or height byte is then that byte */
    sf_st8(m, c->blk + 6, c->kind);
    sf_st8(m, c->blk + 7, c->st);
    sf_st8(m, c->blk + 0xE, c->tim);
    sf_st8(m, c->blk + 0xF, c->f0f);
    put_s16s(m, c->blk, c->pos);
    put_s16s(m, c->blk + 8, c->vel);
    sf_st32(m, c->obj + 0x80, c->w80);
    put_s16s(m, c->obj + 0x14, c->opos);
    put_s16s(m, PLW + 0x14, c->ppos);
    sf_st8(m, FL84, c->f84);
    sf_st16(m, V96, (u16)c->v96);
    sf_st32(m, QPTR, PS1_KSEG0_BASE + QBASE + 20u * c->qslot);
}

static void set_scratch(const Case *c, int rnd) {
    u32 i;

    for (i = 0; i < PS1_SCRATCH_SIZE; i += 4) {
        u32 v = rnd ? sf_rng() : 0x5A5A5A5Au;

        memcpy(g_scratch + i, &v, 4);
    }
    g_scratch[0x75] = c->s75;
    sf_snapshot_scratch();
}

/* ---- the model: the asm in its order on the image; `fl` selects a flawed variant ---- */
static void m_queue(SfImg *m, u32 id, int fl) {
    u32 p = sf_ld32(m, QPTR);

    if (p == PS1_KSEG0_BASE + QSENT) {
        return;
    }
    p -= PS1_KSEG0_BASE;
    sf_st8(m, p, 0);
    sf_st16(m, p + 2, (u16)id);
    sf_st32(m, p + 4, 0);
    sf_st32(m, p + 8, 0);
    sf_st32(m, QPTR, sf_ld32(m, QPTR) + (fl == 27 ? 0x10u : 0x14u));
}

static s32 m_v96(SfImg *m) {
    return (s32)(s16)sf_ld16(m, V96);
}

static s32 m_30628(SfImg *m, Logs *l, s32 c30, s32 init) {
    snap_img(&l->s30, m, g_case.blk);
    l->n30++;
    l->obj30 = g_case.obj;
    l->pl30 = PLW;
    l->a30[0] = l->a30[1] = l->a30[2] = (s16)init;
    l->c30 = c30;
    img_script(m, &g_case, 0);
    return g_case.r30;
}

/* VectorNormalS as the model uses it; a flawed model may build a vector the library never returns from: such a one gives a zero direction */
static void m_norm(VECTOR *v, SVECTOR *out, int zero_ok) {
    long long x = (s16)v->vx, y = (s16)v->vy, z = (s16)v->vz, s = x * x + y * y + z * z;

    if (s == 0 || s >= (1LL << 31)) {
        FT_CHECK(zero_ok);
        out->vx = out->vy = out->vz = 0;
        return;
    }
    VectorNormalS(v, out);
}

static s32 model(SfImg *m, int fl, s32 arg2, Logs *l) {
    u32 b = g_case.blk, o = g_case.obj, kind, lim, w80, st, tcache;
    s32 c30 = fl == 5 ? (s32)(u16)arg2 : (s32)(s16)arg2, r = 0;
    SVECTOR s18 = {0, 0, 0, 0}, s20 = {0, 0, 0, 0}, s28 = {0, 0, 0, 0};
    VECTOR s30 = {0, 0, 0, 0};

    memset(l, 0, sizeof(*l));
    kind = sf_ld8(m, b + 6);
    lim = (u32)sf_ld8(m, ROW + kind * 4u + 2u) << (fl == 1 ? 16 : 20);
    w80 = sf_ld32(m, o + 0x80);
    if (fl == 2 ? (w80 > lim) : !(w80 < lim)) {
        sf_st8(m, b + 7, 0);
        return 0;
    }
    st = sf_ld8(m, b + 7);
    tcache = sf_ld8(m, b + 0xE);
    if (st == 1) {
        s16 co[3];
        s32 dx, dy, dz, f = fl == 16 ? 24 : 25, sh = fl == 17 ? 9 : 10;
        u32 i;

        s28.vx = (s16)sf_ld16(m, PLW + 0x14u);
        s28.vy = (s16)sf_ld16(m, PLW + 0x16u);
        s28.vz = (s16)sf_ld16(m, PLW + 0x18u);
        s28.pad = (s16)sf_ld16(m, PLW + 0x1Au);
        dx = s28.vx - (s16)sf_ld16(m, b + 0);
        s30.vx = dx;
        if ((u32)dx + (fl == 13 ? 0x687Fu : 0x687Eu) > 0xD0FCu) {
            goto clear;
        }
        dy = s28.vy - (s16)sf_ld16(m, b + 2);
        s30.vy = dy;
        if (fl != 14 && (u32)dy + 0x687Eu > 0xD0FCu) {
            goto clear;
        }
        dz = s28.vz - (s16)sf_ld16(m, b + 4);
        s30.vz = dz;
        if (fl != 15 && (u32)dz + 0x687Eu > 0xD0FCu) {
            goto clear;
        }
        if (fl == 44) {
            s20.vx = (s16)s30.vx;
            s20.vy = (s16)s30.vy;
            s20.vz = (s16)s30.vz;
        } else {
            m_norm(&s30, &s20, fl >= 13 && fl <= 15);
        }
        co[0] = (s16)sf_ld16(m, b + 8);
        co[1] = (s16)sf_ld16(m, b + 0xA);
        co[2] = (s16)sf_ld16(m, b + 0xC);
        l->n33++;
        snap_img(&l->s33, m, b);
        l->out33 = 0xFFFFFFFFu;
        l->cur33 = b + 8;
        l->dir33[0] = s20.vx;
        l->dir33[1] = s20.vy;
        l->dir33[2] = s20.vz;
        memcpy(l->cv33, co, sizeof(co));
        l->a33 = fl == 40 ? 0x424 : 0x165;
        l->b33 = 0xFF069DA;
        {
            s16 dv[3] = {s20.vx, s20.vy, s20.vz}, ov[3];

            if (g_case.fixed) {
                memcpy(ov, g_case.sout, sizeof(ov));
            } else {
                steer_calc(ov, dv, co);
            }
            s18.vx = ov[0];
            s18.vy = ov[1];
            s18.vz = ov[2];
        }
        img_script(m, &g_case, 3);
        if (fl != 41) {
            sf_st16(m, b + 8, (u16)s18.vx);
            sf_st16(m, b + 0xA, (u16)s18.vy);
            sf_st16(m, b + 0xC, (u16)s18.vz);
        }
        s20.vx = (s16)sf_ld16(m, b + 0);
        s20.vy = (s16)sf_ld16(m, b + 2);
        s20.vz = (s16)sf_ld16(m, b + 4);
        {
            s16 old[3] = {s20.vx, s20.vy, s20.vz};

            s18.vx = (s16)((s32)s18.vx * f >> sh);
            s18.vy = (s16)((s32)s18.vy * f >> sh);
            s18.vz = (s16)((s32)s18.vz * f >> sh);
            sf_st16(m, b + 0, (u16)((u16)s20.vx + s18.vx));
            sf_st16(m, b + 2, (u16)((u16)s20.vy + s18.vy));
            sf_st16(m, b + 4, (u16)((u16)s20.vz + s18.vz));
            i = l->n49++;
            l->dst49[i] = fl == 47 ? 0xFFFFFFFFu : b;
            l->src49[i] = b;
            l->same49[i] = fl != 47;
            l->tab49[i] = fl == 42 ? 0x00097D18u : 0x00097D0Cu;
            l->mask49[i] = 0xFFFF;
            if (fl == 45) {
                memcpy(l->sv49[i], old, sizeof(old));
            } else {
                l->sv49[i][0] = (s16)sf_ld16(m, b + 0);
                l->sv49[i][1] = (s16)sf_ld16(m, b + 2);
                l->sv49[i][2] = (s16)sf_ld16(m, b + 4);
            }
            memcpy(l->dv49[i], l->sv49[i], sizeof(l->dv49[i]));
            snap_img(&l->s49[i], m, b);
            img_script(m, &g_case, 1);
            r = g_case.r49a;
        }
        if (fl != 18 && r != 0) {
            goto clear;
        }
        if (fl == 20) {
            s20.vx = (s16)((u16)s20.vx + (s18.vx >> 2));
            s20.vy = (s16)((u16)s20.vy + (s18.vy >> 2));
            s20.vz = (s16)((u16)s20.vz + (s18.vz >> 2));
        } else if (fl == 43) {
            s20.vx = (s16)((u16)s20.vx + ((u16)s18.vx >> 1));
            s20.vy = (s16)((u16)s20.vy + ((u16)s18.vy >> 1));
            s20.vz = (s16)((u16)s20.vz + ((u16)s18.vz >> 1));
        } else {
            s20.vx = (s16)((u16)s20.vx + (s18.vx >> 1));
            s20.vy = (s16)((u16)s20.vy + (s18.vy >> 1));
            s20.vz = (s16)((u16)s20.vz + (s18.vz >> 1));
        }
        i = l->n49++;
        l->dst49[i] = 0xFFFFFFFFu;
        l->src49[i] = 0xFFFFFFFFu;
        l->same49[i] = fl != 46;
        l->tab49[i] = fl == 42 ? 0x00097D18u : 0x00097D0Cu;
        l->mask49[i] = 0xFFFF;
        l->sv49[i][0] = s20.vx;
        l->sv49[i][1] = s20.vy;
        l->sv49[i][2] = s20.vz;
        if (fl == 46) { /* the step vector as the first vector */
            l->dv49[i][0] = s18.vx;
            l->dv49[i][1] = s18.vy;
            l->dv49[i][2] = s18.vz;
        } else {
            memcpy(l->dv49[i], l->sv49[i], sizeof(l->dv49[i]));
        }
        snap_img(&l->s49[i], m, b);
        img_script(m, &g_case, 2);
        r = g_case.r49b;
        if (fl != 19 && r != 0) {
            goto clear;
        }
        if (fl == 21) {
            u32 v = sf_ld8(m, b + 0xE);

            if (v == 0) {
                goto clear;
            }
            sf_st8(m, b + 0xE, (u8)(v - 1u));
        } else {
            u32 v = (u8)((fl == 50 ? tcache : sf_ld8(m, b + 0xE)) - 1u); /* 50: the timer as it was before the callees */

            sf_st8(m, b + 0xE, (u8)v);
            if (v == 0) {
                goto clear;
            }
        }
        {
            u32 lw = fl == 22 ? 0xC7u : 0xC8u, ox = fl == 24 ? 0x63u : 0x64u;

            if ((u16)(sf_ld16(m, b + 0) - (u16)s28.vx + ox) >= lw) {
                return 0;
            }
            if ((u16)(sf_ld16(m, b + 2) - (u16)s28.vy + 0x64u) >= lw) {
                return 0;
            }
            if (fl != 23 && (u16)(sf_ld16(m, b + 4) - (u16)s28.vz + 0x64u) >= lw) {
                return 0;
            }
        }
        if (fl == 25 ? g_scratch[0x75] != 2 : g_scratch[0x75] == 2) {
            m_queue(m, fl == 26 ? 0x9Du : 0x9Cu, fl);
        }
        sf_st8(m, b + 7, fl == 28 ? 1 : 2);
        sf_st8(m, b + 0xE, sf_ld8(m, ROW + sf_ld8(m, b + 6) * 4u + (fl == 29 ? 0u : 1u)));
        r = m_v96(m);
        return fl == 31 ? 0 : (fl == 30 ? r < 0 : r < 1);
    }
    if (fl == 3 ? st >= 2 : st == 2) {
        r = m_v96(m);
        if (fl == 32 ? r >= 0 : r > 0) {
            if (fl != 33) {
                sf_st8(m, b + 0xE, 0);
            }
            sf_st8(m, b + 7, 0);
            return 0;
        }
        if (fl != 34 && fl != 48) {
            sf_st8(m, FL84, 1);
        }
        r = m_30628(m, l, c30, fl == 36 ? 0 : 9);
        if (fl == 48) { /* the store after the call instead of before it */
            sf_st8(m, FL84, 1);
        }
        if (fl == 35 ? (r & 0x10) == 0 : (r & 0x10) != 0) {
            u32 v = (u8)((fl == 49 ? tcache : sf_ld8(m, b + 0xE)) - 1u); /* 49: the timer as it was before the callee */

            sf_st8(m, b + 0xE, (u8)v);
            if (v == 0 && fl != 38) {
                goto clear;
            }
            return 1;
        }
        sf_st8(m, b + 0xE, sf_ld8(m, ROW + sf_ld8(m, b + 6) * 4u + (fl == 39 ? 0u : 1u)));
        return fl == 37 ? 0 : 1;
    }
    r = m_30628(m, l, c30, fl == 6 ? 9 : 0);
    if (fl != 4 && (r & 0x10) != 0) {
        return 0;
    }
    {
        u32 f0f = sf_ld8(m, b + 0xF);
        s32 yadd = fl == 7 ? (s32)(f0f << 4) : (fl == 8 ? (s32)(s8)f0f * 32 : (s32)(s8)f0f * 16);
        u16 bx, by, bz;

        sf_st8(m, b + 7, fl == 9 ? 2 : 1);
        sf_st16(m, b + 0, sf_ld16(m, o + 0x14));
        sf_st16(m, b + 2, (u16)(sf_ld16(m, o + 0x16) + yadd));
        sf_st16(m, b + 4, sf_ld16(m, o + 0x18));
        bx = sf_ld16(m, b + 0);
        by = sf_ld16(m, b + 2);
        bz = sf_ld16(m, b + 4);
        if (fl == 11) {
            by = sf_ld16(m, o + 0x16);
        }
        sf_st16(m, b + 8, (u16)(sf_ld16(m, PLW + 0x14u) - bx));
        sf_st16(m, b + 0xA, (u16)(sf_ld16(m, PLW + 0x16u) - by));
        sf_st16(m, b + 0xC, (u16)(sf_ld16(m, PLW + 0x18u) - bz));
        sf_st8(m, b + 0xE, sf_ld8(m, ROW + sf_ld8(m, b + 6) * 4u + (fl == 10 ? 1u : 0u)));
        return fl == 12 ? 1 : 0;
    }
clear:
    sf_st8(m, b + 7, 0);
    return 0;
}

/* ---- running a case ---- */
static u32 ncalls;
static u32 c_st0, c_st0go, c_st2, c_st2d, c_gate, c_p1, c_p2, c_far, c_ok, c_tm, c_snd, c_full, c_lim, c_alias, c_aliasclr, c_alias96, c_sw, c_swtim;
static u32 lit_detect[FLAW_MAX + 1];

static void report(const char *what, u32 d) {
    fprintf(stderr, "Chase_step_toward_player_with_yaw: %s: %s differs at 0x%X\n", what, d > PS1_RAM_SIZE ? "the scratchpad" : "ps1ram",
            d > PS1_RAM_SIZE ? d - 1 - PS1_RAM_SIZE : d - 1);
}

/* the C on the pre-image, the complete comparison against `want`: the answer, the image and the recorded calls (`wl`); 1 on a difference */
static int exec_cmp(SfImg *pre, const Case *c, s32 wret, SfImg *want, const Logs *wl, const char *what, int quiet) {
    s32 ret;
    u32 d;
    int bad;

    g_case = *c;
    memset(&g_act, 0, sizeof(g_act));
    sf_to_ram(pre);
    ret = Chase_step_toward_player_with_yaw(ps1ram + c->blk, ps1ram + c->obj, c->arg2);
    d = sf_diff(want);
    bad = d != 0 || ret != wret || !logs_eq(&g_act, wl);
    if (bad && !quiet) {
        report(what, d);
        fprintf(stderr, "  ret %d want %d; calls n30 %u/%u n49 %u/%u n33 %u/%u; logs %s\n", (int)ret, (int)wret, g_act.n30, wl->n30, g_act.n49, wl->n49, g_act.n33, wl->n33,
                logs_eq(&g_act, wl) ? "equal" : "differ");
    }
    return bad;
}

/* one case against the model: `fl` 0 is the real model (a difference fails), `fl` > 0 a flawed one (returns 1 when the C differs from it) */
static int run_case(const Case *c, int fl) {
    SfImg pre, want;
    Logs wl;
    s32 wret;
    int bad;
    u32 oob0 = sf_oob;

    set_scratch(c, 1);
    build_image(&pre, c);
    want = pre;
    g_case = *c;
    sf_quiet = fl != 0;
    wret = model(&want, fl, c->arg2, &wl);
    sf_quiet = 0;
    if (fl == 0) {
        u32 stb = sf_ld8(&pre, c->blk + 7), sta = sf_ld8(&want, c->blk + 7);

        FT_CHECK(sf_oob == oob0);
        ncalls++;
        if (stb != 1 && stb != 2 && wl.n30 != 0) {
            c_st0++;
            if (sta == 1) {
                c_st0go++;
            }
        }
        if (stb == 2 && wl.n30 != 0) {
            c_st2++;
            if (sta == 0) {
                c_st2d++;
            }
        }
        if (stb == 1 && wl.n33 == 0 && wl.n49 == 0 && sta == 0 && sf_ld32(&pre, c->obj + 0x80) < ((u32)sf_ld8(&pre, ROW + sf_ld8(&pre, c->blk + 6) * 4u + 2u) << 20)) {
            c_gate++;
        }
        if (stb != 0 && sta == 0 && wl.n30 == 0 && wl.n33 == 0 && wl.n49 == 0) {
            c_lim++;
        }
        if (stb == 1 && wl.n49 == 1) {
            c_p1++;
        }
        if (stb == 1 && wl.n49 == 2) {
            c_p2++;
            if (sta == 1) {
                c_far++;
            }
            if (sta == 0) {
                c_tm++;
            }
        }
        if (stb == 1 && sta == 2) {
            c_ok++;
        }
        if (sf_ld32(&want, QPTR) != sf_ld32(&pre, QPTR)) {
            c_snd++;
        }
        if (stb == 1 && sta == 2 && sf_ld32(&pre, QPTR) == PS1_KSEG0_BASE + QSENT) {
            c_full++;
        }
        if (c->blk == BLK_FLAG && stb == 2 && wl.n30 != 0) {
            c_alias++;
            if (sta == 0) {
                c_aliasclr++; /* the timer is the flag the helper set to 1: counted down to 0 */
            }
        }
        if (c->blk == BLK_V96 && wl.n30 + wl.n49 + wl.n33 != 0) {
            c_alias96++;
        }
        if ((c->swt[0] && wl.n30) || (c->swt[1] && wl.n49) || (c->swt[2] && wl.n49 > 1) || (c->swt[3] && wl.n33)) {
            c_sw++;
            if ((c->swt[0] == 5 && wl.n30) || (c->swt[1] == 5 && wl.n49) || (c->swt[2] == 5 && wl.n49 > 1) || (c->swt[3] == 5 && wl.n33)) {
                c_swtim++;
            }
        }
    }
    bad = exec_cmp(&pre, c, wret, &want, &wl, "sweep case", fl != 0);
    if (fl == 0) {
        FT_CHECK(!bad);
    }
    return bad;
}

/* ---- the literal rows ---- */
#define C_POS 1u
#define C_VEL 2u
#define C_TIM 4u
#define C_ST 8u
#define C_F84 16u
#define C_Q 32u
#define C_F0F 64u

typedef struct {
    const char *name;
    Case c;
    s32 ret;
    u32 chg;
    u8 est, etim, ef0f;
    s16 epos[3], evel[3];
    u32 n30, n49, n33;
    s32 c30;
    s16 a30;
    s16 sv0[3], sv1[3];
    int has_dir;
    s16 dir[3];
    int has_t49_1; /* the timer byte the second probe is entered with, where a scripted write of the first probe changed it */
    u8 t49_1;
} Row;

static Row rows[96];
static unsigned nrows;

static const Case BASE0 = {.st = 5, .kind = 0, .f0f = 3, .tim = 9, .s75 = 0, .f84 = 0xA5, .pos = {7, 7, 7}, .vel = {1, 2, 3}, .opos = {100, 200, 300}, .ppos = {150, 240, 380},
                           .v96 = 0, .w80 = 0x00FFFFFFu, .qslot = 4, .arg2 = 0x18000, .r30 = 0x20, .blk = BLK, .obj = OBJ};
static const Case BASEA = {.st = 1, .tim = 5, .s75 = 2, .f84 = 0xA5, .pos = {1000, 2000, 3000}, .vel = {5, 6, 7}, .opos = {100, 200, 300}, .ppos = {1020, 1970, 3040},
                           .v96 = 0, .w80 = 0x00FFFFFFu, .qslot = 3, .arg2 = 7, .fixed = 1, .sout = {800, -1200, 1600}, .blk = BLK, .obj = OBJ};

static Row *newrow(const char *name, const Case *base) {
    Row *r = &rows[nrows++];

    FT_CHECK(nrows <= sizeof(rows) / sizeof(rows[0]));
    memset(r, 0, sizeof(*r));
    r->name = name;
    r->c = *base;
    return r;
}

static void set3(s16 *d, s16 a, s16 b, s16 c) {
    d[0] = a;
    d[1] = b;
    d[2] = c;
}

/* state 1 of BASEA runs to the end: step (19, -30, 39) of the steered (800, -1200, 1600): 800 * 25 >> 10 = 19, -1200 * 25 >> 10 = -30 (floor of -29.3), 1600 * 25 >> 10 = 39;
 * the full step puts the record at (1019, 1970, 3039), the half step (19 >> 1 = 9, -30 >> 1 = -15, 39 >> 1 = 19) probes (1009, 1985, 3019); the player (1020, 1970, 3040) is
 * within 1, 0, 1; the sound 0x9C is queued, the record is in state 2 with the kind's reload, and the answer is (v96 < 1) */
static Row *a_ok(const char *name) {
    Row *r = newrow(name, &BASEA);

    r->ret = 1;
    r->chg = C_POS | C_VEL | C_TIM | C_ST | C_Q;
    r->est = 2;
    r->etim = 0x17;
    set3(r->epos, 1019, 1970, 3039);
    set3(r->evel, 800, -1200, 1600);
    r->n49 = 2;
    r->n33 = 1;
    set3(r->sv0, 1019, 1970, 3039);
    set3(r->sv1, 1009, 1985, 3019);
    return r;
}

/* the player elsewhere; the record steps as in a_ok but the state stays 1 (the position is not within 100): answer 0, the timer counted down */
static Row *a_far(const char *name, s16 px, s16 py, s16 pz) {
    Row *r = a_ok(name);

    set3(r->c.ppos, px, py, pz);
    r->ret = 0;
    r->chg = C_POS | C_VEL | C_TIM;
    r->etim = 4;
    return r;
}

/* the gate rows: the record at `pos` on one axis, the player `delta` further (the other axes 1 apart), a zero steering: passes -> the record stays, answer 0, vel 0, timer 4;
 * fails -> only the state is cleared */
static void gate_row(const char *name, int axis, s16 pos, s32 delta, int passes) {
    Row *r = newrow(name, &BASEA);
    s16 *p = r->c.pos, *q = r->c.ppos;

    set3(p, 1000, 2000, 3000);
    set3(q, 1001, 2001, 3001);
    p[axis] = pos;
    q[axis] = (s16)(pos + delta);
    set3(r->c.sout, 0, 0, 0);
    r->ret = 0;
    if (passes) {
        r->chg = C_POS | C_VEL | C_TIM;
        r->etim = 4;
        memcpy(r->epos, p, sizeof(r->epos));
        set3(r->evel, 0, 0, 0);
        r->n49 = 2;
        r->n33 = 1;
        memcpy(r->sv0, p, sizeof(r->sv0));
        memcpy(r->sv1, p, sizeof(r->sv1));
    } else {
        r->chg = C_ST;
        r->est = 0;
    }
}

static void build_rows(void) {
    Row *r;

    nrows = 0;
    /* ---- the limit ---- */
    r = newrow("the limit itself clears the state", &BASEA);
    r->c.w80 = 0x01000000u;
    r->chg = C_ST;
    r->est = 0;
    r = newrow("kind 1: its own limit 0x00800000", &BASEA);
    r->c.kind = 1;
    r->c.w80 = 0x00800000u;
    r->chg = C_ST;
    r->est = 0;
    r = newrow("an unsigned compare: 0xFFFFFFFF is above", &BASEA);
    r->c.w80 = 0xFFFFFFFFu;
    r->chg = C_ST;
    r->est = 0;
    r = newrow("kind 2 has the limit 0", &BASEA);
    r->c.kind = 2;
    r->c.w80 = 0;
    r->chg = C_ST;
    r->est = 0;
    /* ---- state 0 and the others ---- */
    r = newrow("state 5: set up from the actor", &BASE0);
    r->ret = 0;
    r->chg = C_POS | C_VEL | C_TIM | C_ST;
    r->est = 1;
    r->etim = 0x31;
    set3(r->epos, 100, 248, 300); /* y = 200 + 3 * 16 */
    set3(r->evel, 50, -8, 80);    /* the player (150, 240, 380) minus the record */
    r->n30 = 1;
    r->a30 = 0;
    r->c30 = -0x8000; /* (s16) 0x18000 */
    r = newrow("state 0xFF is the same", &BASE0);
    r->c.st = 0xFF;
    r->c.f0f = 0;
    r->ret = 0;
    r->chg = C_POS | C_VEL | C_TIM | C_ST;
    r->est = 1;
    r->etim = 0x31;
    set3(r->epos, 100, 200, 300);
    set3(r->evel, 50, 40, 80);
    r->n30 = 1;
    r->a30 = 0;
    r->c30 = -0x8000;
    r = newrow("state 0, bit 4 of the answer set: nothing changes", &BASE0);
    r->c.st = 0;
    r->c.r30 = 0x10;
    r->c.arg2 = 0x2345;
    r->ret = 0;
    r->n30 = 1;
    r->c30 = 0x2345;
    r = newrow("state 0, every bit but 4: runs; height step -16 * 16", &BASE0);
    r->c.st = 0;
    r->c.r30 = (s32)0xFFFFFFEFu;
    r->c.f0f = 0xF0;
    r->c.arg2 = -5;
    r->ret = 0;
    r->chg = C_POS | C_VEL | C_TIM | C_ST;
    r->est = 1;
    r->etim = 0x31;
    set3(r->epos, 100, -56, 300); /* 200 - 256 */
    set3(r->evel, 50, 296, 80);   /* 240 + 56 */
    r->n30 = 1;
    r->a30 = 0;
    r->c30 = -5;
    r = newrow("kind 1: first timer 0x22, step -1 * 16", &BASE0);
    r->c.st = 0;
    r->c.kind = 1;
    r->c.w80 = 0x007FFFFFu;
    r->c.r30 = 0;
    r->c.f0f = 0xFF;
    r->ret = 0;
    r->chg = C_POS | C_VEL | C_TIM | C_ST;
    r->est = 1;
    r->etim = 0x22;
    set3(r->epos, 100, 184, 300);
    set3(r->evel, 50, 56, 80);
    r->n30 = 1;
    r->a30 = 0;
    r->c30 = -0x8000;
    /* ---- state 2 ---- */
    r = newrow("state 2, the answer above 0: timer and state cleared", &BASE0);
    r->c.st = 2;
    r->c.tim = 7;
    r->c.v96 = 1;
    r->ret = 0;
    r->chg = C_TIM | C_ST;
    r->etim = 0;
    r->est = 0;
    r = newrow("state 2, 0x7FFF is above 0", &BASE0);
    r->c.st = 2;
    r->c.tim = 7;
    r->c.v96 = 0x7FFF;
    r->ret = 0;
    r->chg = C_TIM | C_ST;
    r->etim = 0;
    r->est = 0;
    r = newrow("state 2, the answer 0, bit 4 clear: reload", &BASE0);
    r->c.st = 2;
    r->c.tim = 7;
    r->c.r30 = 0;
    r->ret = 1;
    r->chg = C_TIM | C_F84;
    r->etim = 0x17;
    r->n30 = 1;
    r->a30 = 9;
    r->c30 = -0x8000;
    r = newrow("state 2, negative answer, bit 4 set: timer counts down", &BASE0);
    r->c.st = 2;
    r->c.tim = 5;
    r->c.v96 = -1;
    r->c.r30 = 0x10;
    r->ret = 1;
    r->chg = C_TIM | C_F84;
    r->etim = 4;
    r->n30 = 1;
    r->a30 = 9;
    r->c30 = -0x8000;
    r = newrow("state 2, the most negative answer is not above 0", &BASE0);
    r->c.st = 2;
    r->c.tim = 5;
    r->c.v96 = -0x8000;
    r->c.r30 = 0x10;
    r->ret = 1;
    r->chg = C_TIM | C_F84;
    r->etim = 4;
    r->n30 = 1;
    r->a30 = 9;
    r->c30 = -0x8000;
    r = newrow("state 2, timer 1 reaches 0: cleared", &BASE0);
    r->c.st = 2;
    r->c.tim = 1;
    r->c.r30 = 0x10;
    r->ret = 0;
    r->chg = C_TIM | C_ST | C_F84;
    r->etim = 0;
    r->est = 0;
    r->n30 = 1;
    r->a30 = 9;
    r->c30 = -0x8000;
    r = newrow("state 2, timer 0 wraps to 0xFF and goes on", &BASE0);
    r->c.st = 2;
    r->c.tim = 0;
    r->c.r30 = 0x10;
    r->ret = 1;
    r->chg = C_TIM | C_F84;
    r->etim = 0xFF;
    r->n30 = 1;
    r->a30 = 9;
    r->c30 = -0x8000;
    r = newrow("state 2, kind 1: reload 0x0B", &BASE0);
    r->c.st = 2;
    r->c.kind = 1;
    r->c.w80 = 0x007FFFFFu;
    r->c.tim = 7;
    r->c.r30 = 0;
    r->ret = 1;
    r->chg = C_TIM | C_F84;
    r->etim = 0x0B;
    r->n30 = 1;
    r->a30 = 9;
    r->c30 = -0x8000;
    /* ---- state 1 ---- */
    a_ok("state 1 to state 2");
    r = a_ok("kind 1: reload 0x0B");
    r->c.kind = 1;
    r->c.w80 = 0x007FFFFFu;
    r->etim = 0x0B;
    r = a_ok("state 1 to 2, a positive answer: result 0");
    r->c.v96 = 1;
    r->ret = 0;
    r = a_ok("state 1 to 2, a negative answer: result 1");
    r->c.v96 = -1;
    r = a_ok("no sound when scratchpad 0x75 is not 2");
    r->c.s75 = 3;
    r->chg &= ~C_Q;
    r = a_ok("no sound when scratchpad 0x75 is 0");
    r->c.s75 = 0;
    r->chg &= ~C_Q;
    r = a_ok("sound queue at its sentinel: no record");
    r->c.qslot = QSLOTS;
    r->chg &= ~C_Q;
    a_ok("the sound goes to the last slot")->c.qslot = QSLOTS - 1;
    r = a_ok("real steering: direction (4098, 0, 0), velocity (4105, 9, 11)");
    /* the player 100 to the right: sp30 = (100, 0, 0), S = 10000, LZCR 18, idx = (10000 << 18) >> 24 = 156, table[92] = isqrt(2^30 / 156) = 2623, 100 * 2623 >> 6 = 4098;
     * the double's formula (c0 + d0, c1 - d1, c2 ^ d2) on the velocity (7, 9, 11) gives (4105, 9, 11); the step (4105 * 25 >> 10 = 100, 0, 0) */
    r->c.fixed = 0;
    set3(r->c.vel, 7, 9, 11);
    set3(r->c.ppos, 1100, 2000, 3000);
    set3(r->evel, 4105, 9, 11);
    set3(r->epos, 1100, 2000, 3000);
    set3(r->sv0, 1100, 2000, 3000);
    set3(r->sv1, 1050, 2000, 3000);
    r->has_dir = 1;
    set3(r->dir, 4098, 0, 0);
    r = a_ok("probe 1 refuses: state cleared, the moved position kept");
    r->c.r49a = 1;
    r->ret = 0;
    r->chg = C_POS | C_VEL | C_ST;
    r->est = 0;
    r->n49 = 1;
    r = a_ok("probe 1 answers -1: also a refusal");
    r->c.r49a = -1;
    r->ret = 0;
    r->chg = C_POS | C_VEL | C_ST;
    r->est = 0;
    r->n49 = 1;
    r = a_ok("probe 2 refuses");
    r->c.r49b = 1;
    r->ret = 0;
    r->chg = C_POS | C_VEL | C_ST;
    r->est = 0;
    r = a_ok("timer 1 reaches 0");
    r->c.tim = 1;
    r->ret = 0;
    r->chg = C_POS | C_VEL | C_TIM | C_ST;
    r->etim = 0;
    r->est = 0;
    r = a_far("not close: x 101 left of the player, timer 0 wraps", 1120, 1970, 3040);
    r->c.tim = 0;
    r->etim = 0xFF;
    a_ok("close at x - 100")->c.ppos[0] = 1119;
    a_far("not close: x 100 right of the player", 919, 1970, 3040);
    a_ok("close at x + 99")->c.ppos[0] = 920;
    a_far("not close: y 101 below", 1020, 2071, 3040);
    a_far("not close: y 100 above", 1020, 1870, 3040);
    a_far("not close: z 101 below", 1020, 1970, 3140);
    a_far("not close: z 100 above", 1020, 1970, 2939);
    r = a_ok("close at -100 on all three axes");
    set3(r->c.ppos, 1119, 2070, 3139);
    r = a_ok("close at +99 on all three axes");
    set3(r->c.ppos, 920, 1871, 2940);
    r = a_ok("the position wraps in 16 bits");
    set3(r->c.pos, 32760, 2000, 3000);
    set3(r->c.ppos, 32700, 1970, 3040);
    set3(r->epos, -32757, 1970, 3039); /* 32760 + 19 */
    set3(r->sv0, -32757, 1970, 3039);
    set3(r->sv1, -32767, 1985, 3019); /* 32760 + 9 */
    /* the gates, 0x687E passes and 0x687F clears, per axis and sign */
    gate_row("gate x +0x687E passes", 0, -1000, 0x687E, 1);
    gate_row("gate x +0x687F clears", 0, -1000, 0x687F, 0);
    gate_row("gate x -0x687E passes", 0, 20000, -0x687E, 1);
    gate_row("gate x -0x687F clears", 0, 20000, -0x687F, 0);
    gate_row("gate y +0x687E passes", 1, -1000, 0x687E, 1);
    gate_row("gate y +0x687F clears", 1, -1000, 0x687F, 0);
    gate_row("gate y -0x687E passes", 1, 20000, -0x687E, 1);
    gate_row("gate y -0x687F clears", 1, 20000, -0x687F, 0);
    gate_row("gate z +0x687E passes", 2, -1000, 0x687E, 1);
    gate_row("gate z +0x687F clears", 2, -1000, 0x687F, 0);
    gate_row("gate z -0x687E passes", 2, 20000, -0x687E, 1);
    gate_row("gate z -0x687F clears", 2, 20000, -0x687F, 0);
    /* ---- the record in other places (the places are parameters of the case) ---- */
    r = a_ok("state 1 to 2 with the record and the actor record elsewhere");
    r->c.blk = BLK_B;
    r->c.obj = OBJ_B;
    r = newrow("state 5: set up from the actor, elsewhere", &BASE0);
    r->c.blk = BLK_B;
    r->c.obj = OBJ_B;
    r->ret = 0;
    r->chg = C_POS | C_VEL | C_TIM | C_ST;
    r->est = 1;
    r->etim = 0x31;
    set3(r->epos, 100, 248, 300);
    set3(r->evel, 50, -8, 80);
    r->n30 = 1;
    r->a30 = 0;
    r->c30 = -0x8000;
    /* the aligned overlap of the review: the record's timer byte (+0xE) is the flag byte Hud_life_gauge_blink. State 2, the answer Player_camouflage_timer not above 0, the probe result with bit 4 set.
     * Hud_life_gauge_blink_once stores 1 into the flag, that is, into the timer, BEFORE Actor_probe_player_direction is called (the double sees timer 1 and flag 1); the timer is read after the call and
     * counted down: 1 - 1 = 0 clears the state and the answer is 0, whatever the timer was before (5 here). A function that read the timer before the helper would count 5 down
     * to 4 and return 1. */
    r = newrow("overlap: the timer is the flag, set to 1 by the helper before the call", &BASE0);
    r->c.blk = BLK_FLAG;
    r->c.st = 2;
    r->c.f84 = 5; /* the timer's value before the call: the flag byte is stored last in the image */
    r->c.v96 = 0;
    r->c.r30 = 0x10;
    r->ret = 0;
    r->chg = C_F84 | C_TIM | C_ST;
    r->etim = 0; /* 1 - 1 */
    r->est = 0;
    r->n30 = 1;
    r->a30 = 9;
    r->c30 = -0x8000;
    r = newrow("overlap: the same with a negative answer", &BASE0);
    r->c.blk = BLK_FLAG;
    r->c.st = 2;
    r->c.f84 = 0xFF;
    r->c.v96 = -3;
    r->c.r30 = 0x10;
    r->ret = 0;
    r->chg = C_F84 | C_TIM | C_ST;
    r->etim = 0;
    r->est = 0;
    r->n30 = 1;
    r->a30 = 9;
    r->c30 = -0x8000;
    r = newrow("overlap: bit 4 clear reloads the timer (the flag byte too)", &BASE0);
    r->c.blk = BLK_FLAG;
    r->c.st = 2;
    r->c.f84 = 5;
    r->c.r30 = 0;
    r->ret = 1;
    r->chg = C_F84 | C_TIM;
    r->etim = 0x17; /* the kind 0 reload overwrites the flag byte */
    r->n30 = 1;
    r->a30 = 9;
    r->c30 = -0x8000;
    r = newrow("overlap: the timer and height bytes are the answer halfword; 0x0100 is above 0", &BASE0);
    r->c.blk = BLK_V96;
    r->c.st = 2;
    r->c.v96 = 0x0100; /* timer 0, height step 1 */
    r->ret = 0;
    r->chg = C_TIM | C_ST;
    r->etim = 0;
    r->est = 0;
    /* ---- writes of the callee doubles (the double's store is made when it returns, the function reads the record after) ---- */
    r = newrow("script: Actor_probe_player_direction stores the timer 3; the function counts it down", &BASE0);
    r->c.st = 2;
    r->c.tim = 7;
    r->c.r30 = 0x10;
    r->c.swt[0] = 5;
    r->c.swv[0] = 3;
    r->ret = 1;
    r->chg = C_TIM | C_F84;
    r->etim = 2;
    r->n30 = 1;
    r->a30 = 9;
    r->c30 = -0x8000;
    r = newrow("script: Actor_probe_player_direction stores the state 0 in state 0 (kept when bit 4 is set)", &BASE0);
    r->c.st = 0;
    r->c.r30 = 0x10;
    r->c.swt[0] = 4;
    r->c.swv[0] = 3;
    r->ret = 0;
    r->chg = C_ST;
    r->est = 3;
    r->n30 = 1;
    r->a30 = 0;
    r->c30 = -0x8000;
    r = newrow("script: Actor_probe_player_direction stores the height byte 0x02; read after the call", &BASE0);
    r->c.st = 0;
    r->c.f0f = 0x10;
    r->c.r30 = 0;
    r->c.swt[0] = 6;
    r->c.swv[0] = 0x02;
    r->ret = 0;
    r->chg = C_POS | C_VEL | C_TIM | C_ST | C_F0F;
    r->ef0f = 0x02;
    r->est = 1;
    r->etim = 0x31;
    set3(r->epos, 100, 232, 300); /* 200 + 2 * 16 (the stored 2, not the 0x10 the call was entered with) */
    set3(r->evel, 50, 8, 80);
    r->n30 = 1;
    r->a30 = 0;
    r->c30 = -0x8000;
    r = a_ok("script: the steering double stores the position x 1010; the step starts from it");
    r->c.swt[3] = 1;
    r->c.swv[3] = 1010;
    set3(r->epos, 1029, 1970, 3039); /* 1010 + 19 */
    set3(r->sv0, 1029, 1970, 3039);
    set3(r->sv1, 1019, 1985, 3019); /* 1010 + 9 */
    r = a_ok("script: the first probe stores the timer 1; counted down to 0 clears the state");
    r->c.swt[1] = 5;
    r->c.swv[1] = 1;
    r->has_t49_1 = 1;
    r->t49_1 = 1;
    r->ret = 0;
    r->chg = C_POS | C_VEL | C_TIM | C_ST;
    r->etim = 0;
    r->est = 0;
    r = a_ok("script: the second probe stores the position x 5000; the closeness test sees it");
    r->c.swt[2] = 1;
    r->c.swv[2] = 5000;
    r->ret = 0;
    r->chg = C_POS | C_VEL | C_TIM;
    r->etim = 4;
    set3(r->epos, 5000, 1970, 3039);
}

static void literal_rows(void) {
    unsigned i;
    int fl;

    build_rows();
    for (i = 0; i < nrows; i++) {
        const Row *w = &rows[i];
        SfImg pre, want, mi;
        Logs wl, ml;
        Snap base;
        s32 mret;
        u32 d, oob0, k;

        set_scratch(&w->c, 0);
        build_image(&pre, &w->c);
        if (i == 0) {
            sf_snapshot();
        }
        want = pre;
        if (w->chg & C_POS) {
            put_s16s(&want, w->c.blk, w->epos);
        }
        if (w->chg & C_VEL) {
            put_s16s(&want, w->c.blk + 8, w->evel);
        }
        if (w->chg & C_F84) {
            sf_st8(&want, FL84, 1);
        }
        if (w->chg & C_TIM) {
            sf_st8(&want, w->c.blk + 0xE, w->etim);
        }
        if (w->chg & C_ST) {
            sf_st8(&want, w->c.blk + 7, w->est);
        }
        if (w->chg & C_F0F) {
            sf_st8(&want, w->c.blk + 0xF, w->ef0f); /* a scripted store of a callee double */
        }
        if (w->chg & C_Q) {
            u32 p = QBASE + 20u * w->c.qslot;

            sf_st8(&want, p, 0);
            sf_st16(&want, p + 2, 0x9C);
            sf_st32(&want, p + 4, 0);
            sf_st32(&want, p + 8, 0);
            sf_st32(&want, QPTR, PS1_KSEG0_BASE + p + 0x14u);
        }
        /* the literal calls */
        memset(&wl, 0, sizeof(wl));
        wl.n30 = w->n30;
        wl.n49 = w->n49;
        wl.n33 = w->n33;
        /* what the record shows when a double is entered: the pre-image (nothing is stored before the first callee, but Hud_life_gauge_blink_once's 1 into the flag byte in state 2, and the
         * step the probes get), by rule from the row's own numbers */
        snap_img(&base, &pre, w->c.blk);
        if (w->n30) {
            wl.obj30 = w->c.obj;
            wl.pl30 = PLW;
            wl.a30[0] = wl.a30[1] = wl.a30[2] = w->a30;
            wl.c30 = w->c30;
            wl.s30 = base;
            if (w->c.st == 2) {
                wl.s30.fl84 = 1;
                if (w->c.blk + 0xEu == FL84) {
                    wl.s30.tim = 1; /* the flag byte is the timer */
                }
            }
        }
        for (k = 0; k < w->n49 && k < 2; k++) {
            wl.dst49[k] = wl.src49[k] = k == 0 ? w->c.blk : 0xFFFFFFFFu;
            wl.same49[k] = 1;
            wl.tab49[k] = 0x00097D0Cu;
            wl.mask49[k] = 0xFFFF;
            memcpy(wl.sv49[k], k == 0 ? w->sv0 : w->sv1, sizeof(wl.sv49[k]));
            memcpy(wl.dv49[k], wl.sv49[k], sizeof(wl.dv49[k]));
            wl.s49[k] = base;
            memcpy(wl.s49[k].pos, w->sv0, sizeof(wl.s49[k].pos)); /* the record holds the stepped position at both probes */
            memcpy(wl.s49[k].vel, w->evel, sizeof(wl.s49[k].vel));
        }
        if (w->has_t49_1 && w->n49 >= 2) {
            wl.s49[1].tim = w->t49_1;
        }
        if (w->n33) {
            wl.out33 = 0xFFFFFFFFu;
            wl.cur33 = w->c.blk + 8;
            memcpy(wl.cv33, w->c.vel, sizeof(wl.cv33));
            wl.a33 = 0x165;
            wl.b33 = 0xFF069DA;
            wl.s33 = base;
        }
        /* the model against the row (the direction from the model unless the row has it) */
        mi = pre;
        g_case = w->c;
        oob0 = sf_oob;
        mret = model(&mi, 0, w->c.arg2, &ml);
        FT_CHECK(sf_oob == oob0);
        if (w->n33) {
            memcpy(wl.dir33, w->has_dir ? w->dir : ml.dir33, sizeof(wl.dir33));
        }
        d = sf_diff_img(&mi, &want);
        if (d != 0 || mret != w->ret || !logs_eq(&ml, &wl)) {
            fprintf(stderr, "Chase_step_toward_player_with_yaw: model differs from literal row \"%s\" (image 0x%X, ret %d/%d, logs %s)\n", w->name, d ? d - 1u : 0u, (int)mret, (int)w->ret,
                    logs_eq(&ml, &wl) ? "equal" : "differ");
        }
        FT_CHECK(d == 0 && mret == w->ret && logs_eq(&ml, &wl));
        /* the C against the row */
        FT_CHECK(exec_cmp(&pre, &w->c, w->ret, &want, &wl, w->name, 0) == 0);
        /* the controls: a flipped byte next to the record and one in the scratchpad must be seen after the call */
        g_case = w->c;
        memset(&g_act, 0, sizeof(g_act));
        sf_to_ram(&pre);
        Chase_step_toward_player_with_yaw(ps1ram + w->c.blk, ps1ram + w->c.obj, w->c.arg2);
        ps1ram[w->c.blk + 0x20u] ^= 0x01u;
        FT_CHECK(sf_diff(&want) == w->c.blk + 0x20u + 1u);
        memset(&g_act, 0, sizeof(g_act));
        sf_to_ram(&pre);
        Chase_step_toward_player_with_yaw(ps1ram + w->c.blk, ps1ram + w->c.obj, w->c.arg2);
        g_scratch[0x40] ^= 0x01u;
        FT_CHECK(sf_diff(&want) == PS1_RAM_SIZE + 0x40u + 1u);
        /* each flawed model against the literal expectation */
        for (fl = 1; fl <= FLAW_MAX; fl++) {
            SfImg fw = pre;
            Logs fl_l;
            s32 fret;

            g_case = w->c;
            sf_quiet = 1;
            fret = model(&fw, fl, w->c.arg2, &fl_l);
            sf_quiet = 0;
            if (sf_diff_img(&fw, &want) != 0 || fret != w->ret || !logs_eq(&fl_l, &wl)) {
                lit_detect[fl]++;
            }
        }
    }
}

/* ---- the seeded sweep ---- */
static s16 pick16(void) {
    static const s16 ext[16] = {0, 1, -1, 99, 100, -100, -101, 20, 3, -7, 0x687E, -0x687E, 0x687F, -0x687F, 1000, -1000};
    u32 k = sf_rng() % 20u;

    if (k < 9) {
        return ext[sf_rng() % 16u];
    }
    if (k < 17) {
        return (s16)((s32)(sf_rng() % 301u) - 150);
    }
    return (s16)sf_rng();
}

static void gen_case(Case *c) {
    static const u32 LIMS[3] = {0x01000000u, 0x00800000u, 0};
    static const u8 TIMS[8] = {0, 1, 2, 3, 0x80, 0xFF, 5, 1};
    static const s16 V96S[7] = {0, 0, 1, -1, 0x7FFF, -0x8000, 0};
    u32 t = sf_rng() % 10u, k, lim, i, edge;
    s32 dd[3];

    memset(c, 0, sizeof(*c));
    k = sf_rng() % 20u;
    c->blk = k < 12 ? BLK : (k < 14 ? BLK_B : (k < 17 ? BLK_FLAG : BLK_V96));
    c->obj = sf_rng() % 4u ? OBJ : OBJ_B;
    c->st = (u8)(t < 4 ? 1 : (t < 6 ? 2 : (t < 8 ? 0 : (t == 8 ? 3 + sf_rng() % 250u : 0xFFu))));
    k = sf_rng() % 20u;
    c->kind = (u8)(k < 10 ? 0 : (k < 17 ? 1 : 2));
    c->f0f = (u8)sf_rng();
    c->tim = sf_rng() % 3u ? TIMS[sf_rng() % 8u] : (u8)sf_rng();
    lim = LIMS[c->kind];
    k = sf_rng() % 20u;
    if (k < 17) {
        c->w80 = lim ? lim - 1u - (sf_rng() % 4u == 0 ? sf_rng() % lim : 0u) : 0u;
    } else if (k == 17) {
        c->w80 = lim;
    } else if (k == 18) {
        c->w80 = 0xFFFFFFFFu;
    } else {
        c->w80 = sf_rng();
    }
    for (i = 0; i < 3; i++) {
        c->pos[i] = (s16)(sf_rng() % 4u == 0 ? sf_rng() : (u32)((s32)(sf_rng() % 4001u) - 2000));
        c->vel[i] = (s16)(sf_rng() % 3u ? (s32)(sf_rng() % 2001u) - 1000 : (s32)sf_rng());
        c->opos[i] = (s16)sf_rng();
        c->sout[i] = (s16)(sf_rng() % 4u ? (s32)(sf_rng() % 601u) - 300 : (s32)sf_rng());
    }
    c->fixed = (int)(sf_rng() % 2u);
    edge = sf_rng() % 3u == 0 ? sf_rng() % 3u : 3u; /* the axis aimed at an edge of the window, if any (the others then lie well inside) */
    for (i = 0; i < 3; i++) {
        if (c->fixed && sf_rng() % 4u != 0) {
            /* near the position after the step */
            static const s32 AIM[4] = {-100, -99, 100, 101}; /* the edges of the 100-window: the player e further than the stepped record */

            dd[i] = ((s32)c->sout[i] * 25 >> 10) + (i == edge ? AIM[sf_rng() % 4u] : (edge < 3 ? (s32)(sf_rng() % 101u) - 50 : (s32)(sf_rng() % 205u) - 102));
        } else {
            dd[i] = pick16();
        }
        c->ppos[i] = (s16)(c->pos[i] + dd[i]);
    }
    if ((s16)(c->ppos[0] - c->pos[0]) == 0 && (s16)(c->ppos[1] - c->pos[1]) == 0 && (s16)(c->ppos[2] - c->pos[2]) == 0) {
        c->ppos[0]++;
    }
    {
        s32 ex[3] = {(s32)c->ppos[0] - c->pos[0], (s32)c->ppos[1] - c->pos[1], (s32)c->ppos[2] - c->pos[2]};

        if (ex[0] == 0 && ex[1] == 0 && ex[2] == 0) {
            c->ppos[0]++;
        }
    }
    c->s75 = (u8)(sf_rng() % 4u ? 2 : sf_rng());
    k = sf_rng() % 4u;
    c->f84 = (u8)(k == 0 ? 0 : (k == 1 ? 0xA5 : (k == 2 ? 1 : sf_rng())));
    c->v96 = sf_rng() % 3u ? V96S[sf_rng() % 7u] : (s16)sf_rng();
    k = sf_rng() % 10u;
    c->qslot = k == 0 ? QSLOTS : (k == 1 ? QSLOTS - 1u : sf_rng() % QSLOTS);
    c->arg2 = sf_rng() % 3u ? (s32)sf_rng() : (s32)(sf_rng() % 41u) - 20;
    c->r30 = (s32)sf_rng();
    k = sf_rng() % 3u;
    if (k == 0) {
        c->r30 |= 0x10;
    } else if (k == 1) {
        c->r30 &= ~0x10;
    }
    c->r49a = sf_rng() % 6u ? 0 : (s32)(sf_rng() | 1u);
    c->r49b = sf_rng() % 6u ? 0 : (s32)(sf_rng() | 1u);
    /* the aligned overlap of the review, directed: the record's timer is the flag byte, state 2, an answer not above 0, bit 4 of the probe result mostly set */
    if (c->blk == BLK_FLAG && sf_rng() % 4u != 0) {
        c->st = 2;
        c->kind = (u8)(sf_rng() % 2u);
        c->v96 = (s16)(sf_rng() % 3u ? 0 : -(s32)(sf_rng() % 100u));
        c->r30 = sf_rng() % 4u ? (c->r30 | 0x10) : (c->r30 & ~0x10);
        c->w80 = 0;
    }
    /* the writes of the callee doubles into the record */
    for (i = 0; i < 4; i++) {
        if (sf_rng() % 3u == 0) {
            c->swt[i] = (u8)(1 + sf_rng() % 6u);
            c->swv[i] = (u16)(c->swt[i] == 5 ? sf_rng() % 4u : (sf_rng() % 3u ? sf_rng() : sf_rng() % 4u));
        }
    }
}

static u32 sweep(u32 n, int fl) {
    u32 i, bad = 0;

    for (i = 0; i < n; i++) {
        Case c;

        gen_case(&c);
        bad += (u32)run_case(&c, fl);
    }
    return bad;
}

void functest_Chase_step_toward_player_with_yaw(void) {
    static u8 ram_save[PS1_RAM_SIZE], sp_save[PS1_SCRATCH_SIZE];
    int fl;
    u32 bad;

    memcpy(ram_save, ps1ram, PS1_RAM_SIZE);
    memcpy(sp_save, g_scratch, PS1_SCRATCH_SIZE);
    memset(lit_detect, 0, sizeof(lit_detect));
    ncalls = c_st0 = c_st0go = c_st2 = c_st2d = c_gate = c_p1 = c_p2 = c_far = c_ok = c_tm = c_snd = c_full = c_lim = 0;
    c_alias = c_aliasclr = c_alias96 = c_sw = c_swtim = 0;
    install();
    literal_rows();
    FT_CHECK(nrows >= 50);
    for (fl = 1; fl <= FLAW_MAX; fl++) {
        if (lit_detect[fl] == 0) {
            fprintf(stderr, "Chase_step_toward_player_with_yaw: flawed model %d is not rejected by any literal row\n", fl);
            FT_CHECK(0);
        }
    }
    FT_CHECK(sweep(8000, 0) == 0);
    FT_CHECK(ncalls >= 8000);
    if (getenv("FT_COUNTS") != NULL) {
        fprintf(stderr, "Chase_step_toward_player_with_yaw: st0 %u st0go %u st2 %u st2d %u gate %u lim %u p1 %u p2 %u far %u tm %u ok %u snd %u full %u alias %u aliasclr %u alias96 %u sw %u swtim %u rows %u\n", c_st0,
                c_st0go, c_st2, c_st2d, c_gate, c_lim, c_p1, c_p2, c_far, c_tm, c_ok, c_snd, c_full, c_alias, c_aliasclr, c_alias96, c_sw, c_swtim, nrows);
    }
    FT_CHECK(c_st0go > 300 && c_st2 > 300 && c_st2d > 20 && c_gate > 100 && c_lim > 500 && c_p1 > 100 && c_p2 > 500 && c_far > 200 && c_tm > 100 && c_ok > 50 && c_snd > 40 &&
             c_full > 3);
    FT_CHECK(c_alias > 100 && c_aliasclr > 50 && c_alias96 > 100 && c_sw > 500 && c_swtim > 100);
    for (fl = 1; fl <= FLAW_MAX; fl++) {
        bad = sweep(800, fl);
        if (bad == 0) {
            fprintf(stderr, "Chase_step_toward_player_with_yaw: flaw %d not detected by the sweep\n", fl);
        }
        FT_CHECK(bad > 0);
    }
    uninstall();
    memcpy(ps1ram, ram_save, PS1_RAM_SIZE);
    memcpy(g_scratch, sp_save, PS1_SCRATCH_SIZE);
}
