/* DATA-OK: test file, not game data (record offsets, masks and synthetic values only; the rows' numbers are hand-derived). */
/* Equivalence test of the FUNCTIONAL `func_800364B0` (src/main/game_800320B8.c; asm: asm/us/main/nonmatchings/game_800320B8/func_800364B0.s of the matching build's
 * split, 0x4CC bytes): the per-frame step of a chase record (m7-userpath17). B = the record (bytes +0..+0xF), O = the actor record it follows, P = the player work D_800B51B0
 * (the player's position is the halfwords D_800B51C4/C6/C8 = P+0x14..), ROW = the table D_800899AC (4 bytes per kind = B+6: +0 first timer, +1 reload, +2 limit):
 *   - the limit: the word O+0x80 must be (unsigned) below ROW[kind][2] << 20, else B+7 := 0 and 0 is returned;
 *   - B+7 == 1 (state 1): the player's 8 bytes are copied (sp28, two words); sp30 = player - B per axis (halfwords, signed); an axis with sp30 + 0x687E above 0xD0FC (unsigned)
 *     clears B+7 and returns 0 (x, then y, then z, no call made yet); VectorNormalS(sp30, sp20); func_80033F04(sp18, sp20, B+8, 0x165, 0xFF069DA); B+8/A/C := sp18; sp20 := B+0/2/4;
 *     sp18 := sp18 * 25 >> 10; B+0/2/4 += sp18 (halfwords wrap); func_80049C54(B, B, D_80097D0C, 0xFFFF) nonzero clears B+7 and returns 0; sp20 += sp18 >> 1 (signed halfwords);
 *     func_80049C54(sp20, sp20, D_80097D0C, 0xFFFF) nonzero clears B+7 and returns 0; B+0xE -= 1, zero clears B+7 and returns 0; B + 0/2/4 within 100 of the player (u16 (new - player + 0x64)
 *     below 0xC8 per axis, x then y then z; a miss returns 0 with B+7 and the moved position kept); then, with the scratchpad byte 0x75 == 2, func_8001A008(0x9C, 0, 0);
 *     B+7 := 2, B+0xE := ROW[kind][1], return func_8005EBD4() < 1;
 *   - B+7 == 2: func_8005EBD4() > 0 (signed halfword D_800BBD96): B+0xE := 0, B+7 := 0, return 0; else func_8005D4C0() (D_800BBD84 := 1), func_80030628(O, P, nines, sp30,
 *     (s16) arg2); bit 4 of its result set: B+0xE -= 1, zero clears B+7 and returns 0, else returns 1; bit 4 clear: B+0xE := ROW[kind][1], return 1;
 *   - any other B+7 (0, 3..255): func_80030628(O, P, zeros, sp30, (s16) arg2) with bit 4 set returns 0; else B+7 := 1, B+0 := O+0x14, B+2 := O+0x16 + ((signed byte B+0xF) << 4),
 *     B+4 := O+0x18, B+8/A/C := the player's position - B+0/2/4, B+0xE := ROW[kind][0], return 0.
 * The callees func_8001A008 (the queue record at D_80098938), func_8005EBD4 and func_8005D4C0 run for real (production C); VectorNormalS is the real HLE. func_80030628 and
 * func_80033F04 (asm) and func_80049C54 (tested in its own file) are replaced through the hooks of wraps.h by recording doubles: **test doubles, not the production callees**.
 * The answers are the case's script (the probe's two answers, func_80030628's result); func_80033F04's output is the case's fixed vector or a formula of its inputs
 * (c0 + d0, c1 - d1, c2 ^ d2), so the steering argument and the direction are observed. The doubles' recorded calls (pointers as offsets into ps1ram, 0xFFFFFFFF for a stack
 * object, the contents at the call) are compared with the model's and the literal rows'.
 * Two independent expectations: (1) the literal rows (hand-derived: the changes to the pre-image, the answer and the calls; no model); (2) `model()`, the asm's sequence on a shadow
 * image of the windows. The model is checked against every row; the C against both. ALL of ps1ram and ALL of the scratchpad are compared after every call (sf_diff, with its
 * stray-byte controls). FLAW_MAX flawed models (one change each) must each be rejected by the literal rows and by the seeded sweep.
 * Fixture bounds: B, O and the player work are disjoint; the vector to the player is never zero when state 1 passes its gates (the library's VectorNormalS never returns for it;
 * the PC stops), and a component beyond +-0x687E never reaches it (the gates), so its sum of squares stays below 2^31. */
#include "functest.h"
#include "screenfix.h"
#include "wraps.h"
#include "psyq/libgte.h"

#include <stdlib.h>

s32 func_800364B0(u8 *blk, u8 *obj, s32 arg2);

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
#define FLAW_MAX 45

/* ---- the case ---- */
typedef struct {
    u8 st, kind, f0f, tim, s75, f84;
    s16 pos[3], vel[3], opos[3], ppos[3], v96;
    u32 w80, qslot;
    s32 arg2, r30, r49a, r49b;
    int fixed;
    s16 sout[3];
} Case;

/* the calls the doubles recorded (and the model predicts) */
typedef struct {
    u32 n30, obj30, pl30;
    s16 a30[3];
    s32 c30;
    u32 n49, dst49[2], src49[2], tab49[2], mask49[2];
    s16 sv49[2][3];
    u32 n33, out33, cur33;
    s16 dir33[3], cv33[3];
    s32 a33, b33;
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

static s32 hook30(u8 *obj, u8 *pl, SVECTOR *a, VECTOR *b, s32 c) {
    Logs *l = &g_act;

    FT_CHECK(b != NULL && poff(b) == 0xFFFFFFFFu);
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
}

static s32 hook49(SVECTOR *dst, SVECTOR *src, u8 *tab, u32 mask) {
    Logs *l = &g_act;
    u32 i = l->n49++;

    if (i < 2) {
        l->dst49[i] = poff(dst);
        l->src49[i] = poff(src);
        l->tab49[i] = poff(tab);
        l->mask49[i] = mask;
        l->sv49[i][0] = src->vx;
        l->sv49[i][1] = src->vy;
        l->sv49[i][2] = src->vz;
        return i == 0 ? g_case.r49a : g_case.r49b;
    }
    return 0x7777; /* a third call: the logs then differ from any model's */
}

static void install(void) {
    ft_hook_func_80030628 = hook30;
    ft_hook_func_80033F04 = hook33;
    ft_hook_func_80049C54 = hook49;
}

static void uninstall(void) {
    ft_hook_func_80030628 = NULL;
    ft_hook_func_80033F04 = NULL;
    ft_hook_func_80049C54 = NULL;
}

static int logs_eq(const Logs *a, const Logs *b) {
    u32 i;

    if (a->n30 != b->n30 || a->n49 != b->n49 || a->n33 != b->n33) {
        return 0;
    }
    if (a->n30 && (a->obj30 != b->obj30 || a->pl30 != b->pl30 || memcmp(a->a30, b->a30, sizeof(a->a30)) != 0 || a->c30 != b->c30)) {
        return 0;
    }
    for (i = 0; i < a->n49 && i < 2; i++) {
        if (a->dst49[i] != b->dst49[i] || a->src49[i] != b->src49[i] || a->tab49[i] != b->tab49[i] || a->mask49[i] != b->mask49[i] ||
            memcmp(a->sv49[i], b->sv49[i], sizeof(a->sv49[i])) != 0) {
            return 0;
        }
    }
    if (a->n33 && (a->out33 != b->out33 || a->cur33 != b->cur33 || memcmp(a->dir33, b->dir33, sizeof(a->dir33)) != 0 || memcmp(a->cv33, b->cv33, sizeof(a->cv33)) != 0 ||
                   a->a33 != b->a33 || a->b33 != b->b33)) {
        return 0;
    }
    return 1;
}

/* ---- the image ---- */
static void add_windows(SfImg *m) {
    sf_add(m, BLK - 0x20u, BLK_LEN);
    sf_add(m, OBJ, OBJ_LEN);
    sf_add(m, PLW_WIN, PLW_LEN);
    sf_add(m, ROW, ROW_LEN);
    sf_add(m, FL84 - 4u, 0x20u);
    sf_add(m, QPTR - 8u, 0x10u);
    sf_add(m, QBASE, QSENT + 0x14u - QBASE);
}

static void put_s16s(SfImg *m, u32 off, const s16 *v) {
    sf_st16(m, off, (u16)v[0]);
    sf_st16(m, off + 2, (u16)v[1]);
    sf_st16(m, off + 4, (u16)v[2]);
}

static void build_image(SfImg *m, const Case *c) {
    static const u8 ktab[12] = {0x31, 0x17, 0x10, 0x00, 0x22, 0x0B, 0x08, 0x00, 0x05, 0x06, 0x00, 0x00};
    u32 i;

    sf_reset(m);
    add_windows(m);
    sf_random(m);
    for (i = 0; i < sizeof(ktab); i++) {
        sf_st8(m, ROW + i, ktab[i]);
    }
    sf_st8(m, BLK + 6, c->kind);
    sf_st8(m, BLK + 7, c->st);
    sf_st8(m, BLK + 0xE, c->tim);
    sf_st8(m, BLK + 0xF, c->f0f);
    put_s16s(m, BLK, c->pos);
    put_s16s(m, BLK + 8, c->vel);
    sf_st32(m, OBJ + 0x80, c->w80);
    put_s16s(m, OBJ + 0x14, c->opos);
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

static s32 m_30628(Logs *l, s32 c30, s32 init) {
    l->n30++;
    l->obj30 = OBJ;
    l->pl30 = PLW;
    l->a30[0] = l->a30[1] = l->a30[2] = (s16)init;
    l->c30 = c30;
    return g_case.r30;
}

/* VectorNormalS as the model uses it; a flawed model may build a vector the library never returns from: such a one gives a zero direction */
static void m_norm(VECTOR *v, SVECTOR *out, int zero_ok) {
    long long x = (s16)v->vx, y = (s16)v->vy, z = (s16)v->vz, s = x * x + y * y + z * z;

    if (s == 0 || s >= 0x80000000LL) {
        FT_CHECK(zero_ok);
        out->vx = out->vy = out->vz = 0;
        return;
    }
    VectorNormalS(v, out);
}

static s32 model(SfImg *m, int fl, s32 arg2, Logs *l) {
    u32 b = BLK, o = OBJ, kind, lim, w80, st;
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
            l->dst49[i] = b;
            l->src49[i] = b;
            l->tab49[i] = fl == 42 ? 0x00097D18u : 0x00097D0Cu;
            l->mask49[i] = 0xFFFF;
            if (fl == 45) {
                memcpy(l->sv49[i], old, sizeof(old));
            } else {
                l->sv49[i][0] = (s16)sf_ld16(m, b + 0);
                l->sv49[i][1] = (s16)sf_ld16(m, b + 2);
                l->sv49[i][2] = (s16)sf_ld16(m, b + 4);
            }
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
        l->tab49[i] = fl == 42 ? 0x00097D18u : 0x00097D0Cu;
        l->mask49[i] = 0xFFFF;
        l->sv49[i][0] = s20.vx;
        l->sv49[i][1] = s20.vy;
        l->sv49[i][2] = s20.vz;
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
            u32 v = (u8)(sf_ld8(m, b + 0xE) - 1u);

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
        if (fl != 34) {
            sf_st8(m, FL84, 1);
        }
        r = m_30628(l, c30, fl == 36 ? 0 : 9);
        if (fl == 35 ? (r & 0x10) == 0 : (r & 0x10) != 0) {
            u32 v = (u8)(sf_ld8(m, b + 0xE) - 1u);

            sf_st8(m, b + 0xE, (u8)v);
            if (v == 0 && fl != 38) {
                goto clear;
            }
            return 1;
        }
        sf_st8(m, b + 0xE, sf_ld8(m, ROW + sf_ld8(m, b + 6) * 4u + (fl == 39 ? 0u : 1u)));
        return fl == 37 ? 0 : 1;
    }
    r = m_30628(l, c30, fl == 6 ? 9 : 0);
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
static u32 c_st0, c_st0go, c_st2, c_st2d, c_gate, c_p1, c_p2, c_far, c_ok, c_tm, c_snd, c_full, c_lim;
static u32 lit_detect[FLAW_MAX + 1];

static void report(const char *what, u32 d) {
    fprintf(stderr, "func_800364B0: %s: %s differs at 0x%X\n", what, d > PS1_RAM_SIZE ? "the scratchpad" : "ps1ram",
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
    ret = func_800364B0(ps1ram + BLK, ps1ram + OBJ, c->arg2);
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
        u32 stb = sf_ld8(&pre, BLK + 7), sta = sf_ld8(&want, BLK + 7);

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
        if (stb == 1 && wl.n33 == 0 && wl.n49 == 0 && sta == 0 && sf_ld32(&pre, OBJ + 0x80) < ((u32)sf_ld8(&pre, ROW + sf_ld8(&pre, BLK + 6) * 4u + 2u) << 20)) {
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

typedef struct {
    const char *name;
    Case c;
    s32 ret;
    u32 chg;
    u8 est, etim;
    s16 epos[3], evel[3];
    u32 n30, n49, n33;
    s32 c30;
    s16 a30;
    s16 sv0[3], sv1[3];
    int has_dir;
    s16 dir[3];
} Row;

static Row rows[80];
static unsigned nrows;

static const Case BASE0 = {.st = 5, .kind = 0, .f0f = 3, .tim = 9, .s75 = 0, .f84 = 0xA5, .pos = {7, 7, 7}, .vel = {1, 2, 3}, .opos = {100, 200, 300}, .ppos = {150, 240, 380},
                           .v96 = 0, .w80 = 0x00FFFFFFu, .qslot = 4, .arg2 = 0x18000, .r30 = 0x20};
static const Case BASEA = {.st = 1, .tim = 5, .s75 = 2, .f84 = 0xA5, .pos = {1000, 2000, 3000}, .vel = {5, 6, 7}, .opos = {100, 200, 300}, .ppos = {1020, 1970, 3040},
                           .v96 = 0, .w80 = 0x00FFFFFFu, .qslot = 3, .arg2 = 7, .fixed = 1, .sout = {800, -1200, 1600}};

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
}

static void literal_rows(void) {
    unsigned i;
    int fl;

    build_rows();
    for (i = 0; i < nrows; i++) {
        const Row *w = &rows[i];
        SfImg pre, want, mi;
        Logs wl, ml;
        s32 mret;
        u32 d, oob0;

        set_scratch(&w->c, 0);
        build_image(&pre, &w->c);
        if (i == 0) {
            sf_snapshot();
        }
        want = pre;
        if (w->chg & C_POS) {
            put_s16s(&want, BLK, w->epos);
        }
        if (w->chg & C_VEL) {
            put_s16s(&want, BLK + 8, w->evel);
        }
        if (w->chg & C_TIM) {
            sf_st8(&want, BLK + 0xE, w->etim);
        }
        if (w->chg & C_ST) {
            sf_st8(&want, BLK + 7, w->est);
        }
        if (w->chg & C_F84) {
            sf_st8(&want, FL84, 1);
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
        if (w->n30) {
            wl.obj30 = OBJ;
            wl.pl30 = PLW;
            wl.a30[0] = wl.a30[1] = wl.a30[2] = w->a30;
            wl.c30 = w->c30;
        }
        if (w->n49 >= 1) {
            wl.dst49[0] = wl.src49[0] = BLK;
            wl.tab49[0] = wl.tab49[1] = 0x00097D0Cu;
            wl.mask49[0] = wl.mask49[1] = 0xFFFF;
            memcpy(wl.sv49[0], w->sv0, sizeof(w->sv0));
        }
        if (w->n49 >= 2) {
            wl.dst49[1] = wl.src49[1] = 0xFFFFFFFFu;
            memcpy(wl.sv49[1], w->sv1, sizeof(w->sv1));
        }
        if (w->n33) {
            wl.out33 = 0xFFFFFFFFu;
            wl.cur33 = BLK + 8;
            memcpy(wl.cv33, w->c.vel, sizeof(wl.cv33));
            wl.a33 = 0x165;
            wl.b33 = 0xFF069DA;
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
            fprintf(stderr, "func_800364B0: model differs from literal row \"%s\" (image 0x%X, ret %d/%d, logs %s)\n", w->name, d ? d - 1u : 0u, (int)mret, (int)w->ret,
                    logs_eq(&ml, &wl) ? "equal" : "differ");
        }
        FT_CHECK(d == 0 && mret == w->ret && logs_eq(&ml, &wl));
        /* the C against the row */
        FT_CHECK(exec_cmp(&pre, &w->c, w->ret, &want, &wl, w->name, 0) == 0);
        /* the controls: a flipped byte next to the record and one in the scratchpad must be seen after the call */
        g_case = w->c;
        memset(&g_act, 0, sizeof(g_act));
        sf_to_ram(&pre);
        func_800364B0(ps1ram + BLK, ps1ram + OBJ, w->c.arg2);
        ps1ram[BLK + 0x20u] ^= 0x01u;
        FT_CHECK(sf_diff(&want) == BLK + 0x20u + 1u);
        memset(&g_act, 0, sizeof(g_act));
        sf_to_ram(&pre);
        func_800364B0(ps1ram + BLK, ps1ram + OBJ, w->c.arg2);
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
    u32 t = sf_rng() % 10u, k, lim, i;
    s32 dd[3];

    memset(c, 0, sizeof(*c));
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
    for (i = 0; i < 3; i++) {
        if (c->fixed && sf_rng() % 2u) {
            /* near the position after the step */
            static const s32 AIM[4] = {-100, -99, 100, 101}; /* the edges of the 100-window: the player e further than the stepped record */

            dd[i] = ((s32)c->sout[i] * 25 >> 10) + (sf_rng() % 3u == 0 ? AIM[sf_rng() % 4u] : (s32)(sf_rng() % 205u) - 102);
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

void functest_func_800364B0(void) {
    static u8 ram_save[PS1_RAM_SIZE], sp_save[PS1_SCRATCH_SIZE];
    int fl;
    u32 bad;

    memcpy(ram_save, ps1ram, PS1_RAM_SIZE);
    memcpy(sp_save, g_scratch, PS1_SCRATCH_SIZE);
    memset(lit_detect, 0, sizeof(lit_detect));
    ncalls = c_st0 = c_st0go = c_st2 = c_st2d = c_gate = c_p1 = c_p2 = c_far = c_ok = c_tm = c_snd = c_full = c_lim = 0;
    install();
    literal_rows();
    FT_CHECK(nrows >= 50);
    for (fl = 1; fl <= FLAW_MAX; fl++) {
        if (lit_detect[fl] == 0) {
            fprintf(stderr, "func_800364B0: flawed model %d is not rejected by any literal row\n", fl);
            FT_CHECK(0);
        }
    }
    FT_CHECK(sweep(6000, 0) == 0);
    FT_CHECK(ncalls >= 6000);
    if (getenv("FT_COUNTS") != NULL) {
        fprintf(stderr, "func_800364B0: st0 %u st0go %u st2 %u st2d %u gate %u lim %u p1 %u p2 %u far %u tm %u ok %u snd %u full %u\n", c_st0, c_st0go, c_st2, c_st2d, c_gate,
                c_lim, c_p1, c_p2, c_far, c_tm, c_ok, c_snd, c_full);
    }
    FT_CHECK(c_st0go > 300 && c_st2 > 300 && c_st2d > 20 && c_gate > 100 && c_lim > 500 && c_p1 > 100 && c_p2 > 500 && c_far > 200 && c_tm > 100 && c_ok > 50 && c_snd > 40 &&
             c_full > 3);
    for (fl = 1; fl <= FLAW_MAX; fl++) {
        bad = sweep(800, fl);
        if (bad == 0) {
            fprintf(stderr, "func_800364B0: flaw %d not detected by the sweep\n", fl);
        }
        FT_CHECK(bad > 0);
    }
    uninstall();
    memcpy(ps1ram, ram_save, PS1_RAM_SIZE);
    memcpy(g_scratch, sp_save, PS1_SCRATCH_SIZE);
}
