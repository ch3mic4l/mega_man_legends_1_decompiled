/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, pool geometry, flag bits and expected values derived by hand from the asm. */
/* Equivalence test of `Actor_seek_target` (src/main/actor_actions.c; FUNCTIONAL): the choice of the nearest object in front of an actor record `rec` among four object
 * pools. The asm is Actor_seek_target.s of the matching build's split. In words (best starts at 0x7FFF, found at 0):
 *
 *   - Camera_is_blending() != 0 (the byte Camera_blend_ticks is >= 0), or the signed byte rec[0x174] & 0xC0 != 0, or the signed byte rec[0x177] != 0: return 0, nothing stored.
 *   - the scratchpad halfwords 0x100 / 0x102 get rsin / rcos of the signed halfword rec[0x56] (the sine and the cosine of the facing, read by Actor_probe_reach_box).
 *   - when (rec[0x11C] & rec[0x136]) is nonzero (halfwords) and the signed byte rec[0x74] is 0, the pools are walked in this order, each entry in turn:
 *       pool 0: 16 entries of 0x3C0 bytes from D_8009F108;  pool 1: 4 of 0x5A4 from Pool_class40_records;
 *       pool 2: 32 of 0x10C from Pool_class60_records (only entries whose byte +2 is below 0x80);  pool 3: 32 of 0x50 from Pool_classE0_records.
 *     An entry takes part when byte +0 & 3 == 3 and the word +0x10 (the owner, the address of a 12-byte reach box) is nonzero. d = Actor_probe_reach_box(rec, pos, ang, owner)
 *     with pos = the three halfwords at +0x14 and ang = the three at +0x54 (pools 0..2), or, for pool 3, ang = three zero halfwords and pos = the halfwords at +0x38 when
 *     byte +0 has bit 2 set, else at +0x1C. When d != 0 and d < best (unsigned, strict: the first of equal distances stays), best = d and found = the entry.
 *   - after the pools, best < 0xD0 (unsigned): the halfword rec[0x182] = best, the word rec[0x184] = found, return 1; otherwise (and for a failed (rec[0x11C] & rec[0x136]) or a
 *     nonzero rec[0x74]) rec[0x184] = 0, return 0.
 *
 * What the memory is: the test works on one image of seven windows of `ps1ram` (the byte of Camera_is_blending, the record, a block of reach boxes, the four pools) plus the
 * scratchpad halfwords; `take`/`put` copy it, the model and the C run on the same start snapshot. Expectations: (1) the literal rows (complete expected images derived by
 * hand: the record at (0,0,0), facing 0 (sine 0, cosine 0x1000: the probe points of Actor_probe_reach_box lie at z = -0x50, -0x80, -0xB0 and the standard reach box (x, z in -0x20..0x20, y in
 * -0x40..0x40) is hit by an object at (0, 0, -D) for D from 0x24 up to 0x7C on the first probe, to 0xB8 on the second and to 0xF4 on the third), with the distances D chosen so that the
 * library's square root of D*D is exact (D a multiple of 16); every byte of the windows not listed stays as it was); (2) `model()`, the asm transcribed over `ps1ram` as a walk
 * of a table of the four pools (a different shape than the C's four loops), calling the same real callees; on seeded random scenes (random pool contents, owners, positions,
 * angles, flags, kinds) model and C must agree on the image. Path counters assert the scenes reach every path. The collateral-store control applies a stray store to both
 * results of every row; five flawed models (strict compare relaxed to <=, the 0xD0 limit raised, the kind limit of pool 2 dropped, the bit 2 pick inverted, the pool order
 * reversed) must each make the literal rows fail. What no scene can show: a record or an owner box that is not word aligned (the asm's lw would fault). */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "seekrec.h"
#include "runtime.h"
#include "psyq/libgte.h"
#include "gtefix.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

s32 Actor_seek_target(u8 *rec);
u32 Camera_is_blending(void);
extern s16 D_80092348[1025]; /* libgte's quarter-wave table: rsin / rcos read it, and it is zero in the test's RAM until filled */

#define SGN (1u << 31) /* KSEG0 base: the address is set by the sign bit, no literal 0x80... in this file */
#define K(x) (SGN + (x))

#define GATE 0x000A3962u
#define REC 0x00150100u
#define BOXES 0x00151000u
#define NBOX 16
#define BOXSZ 0x10u

typedef struct {
    u32 base, count, stride;
} Pool;
static const Pool pools[4] = {
    {0x0009F108u, 16, 0x3C0}, {0x000C3580u, 4, 0x5A4}, {0x0009CF88u, 32, 0x10C}, {0x000BF118u, 32, 0x50},
};

enum { S_GATE, S_REC, S_BOX, S_P0, S_P1, S_P2, S_P3, NSEG };
static const struct {
    u32 base, len;
} seg[NSEG] = {
    {0x000A3960u, 0x10u}, {0x00150000u, 0x400u}, {0x00151000u, 0x1000u}, {0x0009F108u, 0x3C00u}, {0x000C3580u, 0x1690u}, {0x0009CF88u, 0x2180u}, {0x000BF118u, 0xA00u},
};
#define SEG_TOTAL (0x10u + 0x400u + 0x1000u + 0x3C00u + 0x1690u + 0x2180u + 0xA00u)
#define IMG_LEN (SEG_TOTAL + 4u) /* + the two scratchpad halfwords 0x100 / 0x102 */

typedef struct {
    u8 b[IMG_LEN];
} Img;

static u8 *ip(Img *m, u32 phys, u32 len) {
    u32 s, off = 0;

    for (s = 0; s < NSEG; s++) {
        if (phys >= seg[s].base && phys + len <= seg[s].base + seg[s].len)
            return m->b + off + (phys - seg[s].base);
        off += seg[s].len;
    }
    fprintf(stderr, "Actor_seek_target test: 0x%X..+%u is outside the windows\n", phys, len);
    functest_check(0, "address inside the windows", __FILE__, __LINE__);
    return m->b;
}
static u8 *scr(void) {
    return g_scratch + 0x100;
}
static void take(Img *m) {
    u32 s, off = 0;

    for (s = 0; s < NSEG; s++) {
        memcpy(m->b + off, ps1ram + seg[s].base, seg[s].len);
        off += seg[s].len;
    }
    memcpy(m->b + SEG_TOTAL, scr(), 4);
}
static void put(const Img *m) {
    u32 s, off = 0;

    for (s = 0; s < NSEG; s++) {
        memcpy(ps1ram + seg[s].base, m->b + off, seg[s].len);
        off += seg[s].len;
    }
    memcpy(scr(), m->b + SEG_TOTAL, 4);
}
/* the first differing byte of two images, or NULL */
static const char *same(const Img *a, const Img *b) {
    static char buf[96];
    u32 s, k, off = 0;

    for (s = 0; s < NSEG; s++) {
        for (k = 0; k < seg[s].len; k++)
            if (a->b[off + k] != b->b[off + k]) {
                snprintf(buf, sizeof(buf), "byte 0x%X (0x%02X vs 0x%02X)", seg[s].base + k, a->b[off + k], b->b[off + k]);
                return buf;
            }
        off += seg[s].len;
    }
    for (k = 0; k < 4; k++)
        if (a->b[SEG_TOTAL + k] != b->b[SEG_TOTAL + k]) {
            snprintf(buf, sizeof(buf), "scratchpad byte 0x%X (0x%02X vs 0x%02X)", 0x100 + k, a->b[SEG_TOTAL + k], b->b[SEG_TOTAL + k]);
            return buf;
        }
    return NULL;
}

static u8 *at(u32 a) {
    return ps1ram + (a & 0x1FFFFFu);
}
static u32 ld8(u32 a) {
    return *at(a);
}
static u32 ld16u(u32 a) {
    u16 h;

    memcpy(&h, at(a), 2);
    return h;
}
static u32 ld32(u32 a) {
    u32 v;

    memcpy(&v, at(a), 4);
    return v;
}
static void st16(u32 a, u32 v) {
    u16 h = (u16)v;

    memcpy(at(a), &h, 2);
}
static void st32(u32 a, u32 v) {
    memcpy(at(a), &v, 4);
}
static void wr16(u8 *p, u32 off, s32 v) {
    u16 h = (u16)v;

    memcpy(p + off, &h, 2);
}

enum {
    C_GATE, C_STOP174, C_STOP177, C_MASK0, C_MODE, C_WIN0, C_WIN1, C_WIN2, C_WIN3, C_TIE, C_BETTER, C_KIND_SKIP, C_OWNER0, C_FLAG_SKIP, C_MISS, C_REFUSE, C_ACCEPT, C_BIT2,
    C_NOBIT2, C_ANG_NZ, NCOV
};
static const char *const cov_name[NCOV] = {
    "gate", "stop174", "stop177", "mask0", "mode", "win0", "win1", "win2", "win3", "tie", "better", "kindSkip", "owner0", "flagSkip", "calleeMiss", "refuse", "accept", "bit2",
    "noBit2", "angNonzero",
};
static unsigned cov[NCOV];
/* the model-only controls: 1 the strict compare relaxed to <=, 2 the limit 0xE0 for 0xD0, 3 the kind limit of pool 2 dropped, 4 the bit 2 pick inverted, 5 the pools in the
 * reverse order */
static int flaw;
/* what the last model run did to the GTE: the calls of Actor_probe_reach_box it made, the angles of the last one, and the LZCS the last call that returned a distance left */
static int m_calls, m_lz_seen;
static s32 m_lz;
static s16 m_ang[3];

static const u8 fwd[4] = {0, 1, 2, 3}, rev[4] = {3, 2, 1, 0};

/* the asm over `ps1ram`, as a walk of the pool table; returns the function's result */
static s32 model(void) {
    u8 *r = at(REC);
    u32 best = 0x7FFF, found = 0, held, k, n, pi;
    s16 ang[3];
    u16 pos[3];
    const u8 *order = flaw == 5 ? rev : fwd;

    m_calls = 0;
    m_lz_seen = 0;
    memset(m_ang, 0, sizeof(m_ang));

    if (Camera_is_blending() != 0) {
        cov[C_GATE]++;
        return 0;
    }
    if (((s32)(s8)r[0x174] & 0xC0) != 0) { /* PS1-layout */
        cov[C_STOP174]++;
        return 0;
    }
    if ((s8)r[0x177] != 0) { /* PS1-layout */
        cov[C_STOP177]++;
        return 0;
    }
    held = ld16u(REC + 0x11C);
    memset(ang, 0, sizeof(ang));
    *(s16 *)scr() = (s16)rsin((s16)ld16u(REC + 0x56));
    *(s16 *)(scr() + 2) = (s16)rcos((s16)ld16u(REC + 0x56));
    if ((ld16u(REC + 0x136) & held) == 0) {
        cov[C_MASK0]++;
        goto none;
    }
    if ((s8)r[0x74] != 0) { /* PS1-layout */
        cov[C_MODE]++;
        goto none;
    }
    for (k = 0; k < 4; k++) {
        pi = order[k];
        for (n = 0; n < pools[pi].count; n++) {
            u32 e = pools[pi].base + n * pools[pi].stride, flag = ld8(e), owner, d, lz_before;

            if ((flag & 3) != 3) {
                cov[C_FLAG_SKIP]++;
                continue;
            }
            if (pi == 2 && flaw != 3 && ld8(e + 2) >= 0x80) {
                cov[C_KIND_SKIP]++;
                continue;
            }
            owner = ld32(e + 0x10);
            if (owner == 0) {
                cov[C_OWNER0]++;
                continue;
            }
            if (pi < 3) {
                memcpy(pos, at(e + 0x14), 6);
                memcpy(ang, at(e + 0x54), 6);
                if ((ang[0] | ang[1] | ang[2]) != 0)
                    cov[C_ANG_NZ]++;
            } else {
                int hi = flaw == 4 ? (flag & 4) == 0 : (flag & 4) != 0;

                memcpy(pos, at(e + (hi ? 0x38u : 0x1Cu)), 6);
                memset(ang, 0, sizeof(ang));
                cov[(flag & 4) ? C_BIT2 : C_NOBIT2]++;
            }
            SVECTOR rotation = {ang[0], ang[1], ang[2], 0};

            lz_before = pc_gte_mfc2(G_LZCS);
            d = Actor_probe_reach_box((SeekRec *)r, pos, &rotation, owner);
            m_calls++;
            memcpy(m_ang, ang, sizeof(m_ang));
            if (d != 0 || pc_gte_mfc2(G_LZCS) != lz_before) { /* a hit: SquareRoot0 left its operand in LZCS (a hit at distance 0 returns 0 but changes LZCS) */
                m_lz_seen = 1;
                m_lz = (s32)pc_gte_mfc2(G_LZCS);
            }
            if (d == 0) {
                cov[C_MISS]++;
                continue;
            }
            if (flaw == 1 ? d <= best : d < best) {
                if (d == best)
                    cov[C_TIE]++;
                best = d;
                found = e;
                cov[C_BETTER]++;
            } else if (d == best) {
                cov[C_TIE]++;
            }
        }
    }
    if (best < (flaw == 2 ? 0xE0u : 0xD0u)) {
        cov[C_ACCEPT]++;
        cov[C_WIN0 + (found >= pools[0].base && found < pools[0].base + 16 * 0x3C0 ? 0 : found >= pools[1].base && found < pools[1].base + 4 * 0x5A4 ? 1
                      : found >= pools[2].base && found < pools[2].base + 32 * 0x10C ? 2 : 3)]++;
        st16(REC + 0x182, best);
        st32(REC + 0x184, K(found));
        return 1;
    }
    cov[C_REFUSE]++;
none:
    st32(REC + 0x184, 0);
    return 0;
}

typedef struct {
    int pool, idx;
    u8 flag, kind;
    int box; /* -1: owner 0 */
    s16 px, py, pz;
    s16 ang[3];
} Ent;
typedef struct {
    const char *name;
    u8 gate, r174, r177, r74;
    u16 held, mask;
    s16 yaw;
    s16 rx, ry, rz;
    int ne;
    Ent e[6];
    int ret;    /* the function's result */
    int clear;  /* the target word is cleared (the path after the gates) */
    u16 dist;   /* the expected rec[0x182] when ret is 1 */
    int tpool, tidx;
    s16 sinv, cosv; /* the scratchpad words when the gates pass */
} Row;

/* the standard reach box (id 0) is x, z in -0x20..0x20 and y in -0x40..0x40; box 1 is shifted: x 0..0x40, z -0x60..-0x20 (its centre is (0x20, -0x40)) */
static const s16 boxdef[2][6] = {{-0x20, 0x20, -0x20, 0x20, -0x40, 0x40}, {0, 0x40, -0x60, -0x20, -0x40, 0x40}};

#define E(p, i, f, kd, b, x, y, z) {.pool = (p), .idx = (i), .flag = (f), .kind = (kd), .box = (b), .px = (x), .py = (y), .pz = (z)}
/* the common head of a row: gates pass (the gate byte negative, +0x174 / +0x177 / +0x74 clear), +0x11C & +0x136 nonzero, facing 0, the record at the origin */
#define HD(a, b, c, h, m, y, sv, cv) .gate = 0x80, .r174 = (a), .r177 = (b), .r74 = (c), .held = (h), .mask = (m), .yaw = (y), .sinv = (sv), .cosv = (cv)
#define WIN(p, i, d) .ret = 1, .dist = (d), .tpool = (p), .tidx = (i), .clear = 0
#define NONE .ret = 0, .clear = 1

static const Row rows[] = {
    {.name = "gate byte 0: Camera_is_blending answers 1, nothing happens", .gate = 0, .r174 = 0, .held = 0x10, .mask = 0x10, .ne = 1, .e = {E(0, 5, 3, 0, 0, 0, 0, -0x40)}, .ret = 0, .clear = 0},
    {.name = "gate byte 0x7F", .gate = 0x7F, .r174 = 0, .held = 0x10, .mask = 0x10, .ne = 1, .e = {E(0, 5, 3, 0, 0, 0, 0, -0x40)}, .ret = 0, .clear = 0},
    {.name = "+0x174 = 0x40", HD(0x40, 0, 0, 0x0010, 0x0010, 0, 0, 0x1000), .ne = 1, .e = {E(0, 5, 3, 0, 0, 0, 0, -0x40)}, .ret = 0, .clear = 0},
    {.name = "+0x174 = 0x80", HD(0x80, 0, 0, 0x0010, 0x0010, 0, 0, 0x1000), .ne = 1, .e = {E(0, 5, 3, 0, 0, 0, 0, -0x40)}, .ret = 0, .clear = 0},
    {.name = "+0x174 = 0xFF", HD(0xFF, 0, 0, 0x0010, 0x0010, 0, 0, 0x1000), .ne = 0, .ret = 0, .clear = 0},
    {.name = "+0x177 = 1", HD(0x3F, 1, 0, 0x0010, 0x0010, 0, 0, 0x1000), .ne = 1, .e = {E(0, 5, 3, 0, 0, 0, 0, -0x40)}, .ret = 0, .clear = 0},
    {.name = "+0x177 = 0x80", HD(0x3F, 0x80, 0, 0x0010, 0x0010, 0, 0, 0x1000), .ne = 1, .e = {E(0, 5, 3, 0, 0, 0, 0, -0x40)}, .ret = 0, .clear = 0},
    {.name = "+0x174 = 0x3F (low bits do not stop), no objects: target cleared", HD(0x3F, 0, 0, 0x0010, 0x0010, 0, 0, 0x1000), .ne = 0, NONE},
    {.name = "buttons and mask disjoint: the target is cleared, the object not taken", HD(0x3F, 0, 0, 0x0001, 0x0010, 0, 0, 0x1000), .ne = 1, .e = {E(0, 5, 3, 0, 0, 0, 0, -0x40)}, NONE},
    {.name = "buttons 0, mask 0: cleared", HD(0x3F, 0, 0, 0, 0, 0, 0, 0x1000), .ne = 1, .e = {E(0, 5, 3, 0, 0, 0, 0, -0x40)}, NONE},
    {.name = "mode +0x74 = 1: cleared", HD(0x3F, 0, 1, 0x0010, 0x0010, 0, 0, 0x1000), .ne = 1, .e = {E(0, 5, 3, 0, 0, 0, 0, -0x40)}, NONE},
    {.name = "mode +0x74 = 0x80: cleared", HD(0x3F, 0, 0x80, 0x0010, 0x0010, 0, 0, 0x1000), .ne = 1, .e = {E(0, 5, 3, 0, 0, 0, 0, -0x40)}, NONE},
    {.name = "buttons and mask meet in bit 15 only", HD(0x3F, 0, 0, 0x8000, 0x8001, 0, 0, 0x1000), .ne = 1, .e = {E(0, 5, 3, 0, 0, 0, 0, -0x40)}, WIN(0, 5, 0x40)},
    {.name = "pool 0 entry 5 at 0x40", HD(0x3F, 0, 0, 0x0010, 0x0010, 0, 0, 0x1000), .ne = 1, .e = {E(0, 5, 3, 0, 0, 0, 0, -0x40)}, WIN(0, 5, 0x40)},
    {.name = "pool 0 last entry 15, flag 0xFF, at 0x60", HD(0x3F, 0, 0, 0x0010, 0x0010, 0, 0, 0x1000), .ne = 1, .e = {E(0, 15, 0xFF, 0xFF, 0, 0, 0, -0x60)}, WIN(0, 15, 0x60)},
    {.name = "pool 1 entry 3 at 0x50", HD(0x3F, 0, 0, 0x0010, 0x0010, 0, 0, 0x1000), .ne = 1, .e = {E(1, 3, 3, 0, 0, 0, 0, -0x50)}, WIN(1, 3, 0x50)},
    {.name = "pool 1 entry 0 at 0x30", HD(0x3F, 0, 0, 0x0010, 0x0010, 0, 0, 0x1000), .ne = 1, .e = {E(1, 0, 3, 0, 0, 0, 0, -0x30)}, WIN(1, 0, 0x30)},
    {.name = "pool 2 entry 31 at 0x60, kind 0x7F", HD(0x3F, 0, 0, 0x0010, 0x0010, 0, 0, 0x1000), .ne = 1, .e = {E(2, 31, 3, 0x7F, 0, 0, 0, -0x60)}, WIN(2, 31, 0x60)},
    {.name = "pool 2 kind 0x80 is skipped", HD(0x3F, 0, 0, 0x0010, 0x0010, 0, 0, 0x1000), .ne = 1, .e = {E(2, 4, 3, 0x80, 0, 0, 0, -0x60)}, NONE},
    {.name = "pool 2 kind 0xFF is skipped", HD(0x3F, 0, 0, 0x0010, 0x0010, 0, 0, 0x1000), .ne = 1, .e = {E(2, 4, 3, 0xFF, 0, 0, 0, -0x60)}, NONE},
    {.name = "pool 3 entry 0, flag 3 (position at +0x1C), at 0x30", HD(0x3F, 0, 0, 0x0010, 0x0010, 0, 0, 0x1000), .ne = 1, .e = {E(3, 0, 3, 0, 0, 0, 0, -0x30)}, WIN(3, 0, 0x30)},
    {.name = "pool 3 entry 31, flag 7 (position at +0x38), at 0x70", HD(0x3F, 0, 0, 0x0010, 0x0010, 0, 0, 0x1000), .ne = 1, .e = {E(3, 31, 7, 0, 0, 0, 0, -0x70)}, WIN(3, 31, 0x70)},
    {.name = "pool 3 flag 7 whose +0x38 position misses (the decoy at +0x1C would hit)", HD(0x3F, 0, 0, 0x0010, 0x0010, 0, 0, 0x1000), .ne = 1, .e = {E(3, 2, 7, 0, 0, 0, 0x7F, -0x70)}, NONE},
    {.name = "pool 3 flag 3 whose +0x1C position misses (the decoy at +0x38 would hit)", HD(0x3F, 0, 0, 0x0010, 0x0010, 0, 0, 0x1000), .ne = 1, .e = {E(3, 2, 3, 0, 0, 0, 0x7F, -0x70)}, NONE},
    {.name = "flag 1, 2, 0 and 0x30 are skipped in every pool", HD(0x3F, 0, 0, 0x0010, 0x0010, 0, 0, 0x1000), .ne = 6, .e = {E(0, 1, 1, 0, 0, 0, 0, -0x40), E(1, 1, 2, 0, 0, 0, 0, -0x40), E(2, 1, 0, 0, 0, 0, 0, -0x40),
        E(3, 1, 0x31, 0, 0, 0, 0, -0x40), E(3, 2, 6, 0, 0, 0, 0, -0x40), E(0, 2, 0xFC, 0, 0, 0, 0, -0x40)}, NONE},
    {.name = "owner 0 is skipped", HD(0x3F, 0, 0, 0x0010, 0x0010, 0, 0, 0x1000), .ne = 2, .e = {E(0, 5, 3, 0, -1, 0, 0, -0x40), E(3, 5, 3, 0, -1, 0, 0, -0x40)}, NONE},
    {.name = "the height test fails (y 0x41 above the box's 0x40): skipped", HD(0x3F, 0, 0, 0x0010, 0x0010, 0, 0, 0x1000), .ne = 1, .e = {E(0, 5, 3, 0, 0, 0, 0x41, -0x40)}, NONE},
    {.name = "the height test passes at 0x40 and -0x40", HD(0x3F, 0, 0, 0x0010, 0x0010, 0, 0, 0x1000), .ne = 2, .e = {E(0, 5, 3, 0, 0, 0, 0x40, -0x60), E(0, 6, 3, 0, 0, 0, -0x40, -0x70)}, WIN(0, 5, 0x60)},
    {.name = "pool 0 at 0x60 against pool 3 at 0x40: pool 3 is nearer", HD(0x3F, 0, 0, 0x0010, 0x0010, 0, 0, 0x1000), .ne = 2, .e = {E(0, 2, 3, 0, 0, 0, 0, -0x60), E(3, 4, 3, 0, 0, 0, 0, -0x40)}, WIN(3, 4, 0x40)},
    {.name = "pool 1 at 0x50 against pool 2 at 0x50: the first (pool 1) stays", HD(0x3F, 0, 0, 0x0010, 0x0010, 0, 0, 0x1000), .ne = 2, .e = {E(1, 2, 3, 0, 0, 0, 0, -0x50), E(2, 7, 3, 0, 0, 0, 0, -0x50)}, WIN(1, 2, 0x50)},
    {.name = "in pool 0 entries 3 and 9 both at 0x50: entry 3 stays", HD(0x3F, 0, 0, 0x0010, 0x0010, 0, 0, 0x1000), .ne = 2, .e = {E(0, 3, 3, 0, 0, 0, 0, -0x50), E(0, 9, 3, 0, 0, 0, 0, -0x50)}, WIN(0, 3, 0x50)},
    {.name = "in pool 3 entry 3 at 0x70, entry 9 at 0x30: entry 9 wins", HD(0x3F, 0, 0, 0x0010, 0x0010, 0, 0, 0x1000), .ne = 2, .e = {E(3, 3, 3, 0, 0, 0, 0, -0x70), E(3, 9, 3, 0, 0, 0, 0, -0x30)}, WIN(3, 9, 0x30)},
    {.name = "pool 0 entry 14 at 0x30 against pool 0 entry 2 at 0x50: nearer later entry wins", HD(0x3F, 0, 0, 0x0010, 0x0010, 0, 0, 0x1000), .ne = 2, .e = {E(0, 2, 3, 0, 0, 0, 0, -0x50), E(0, 14, 3, 0, 0, 0, 0, -0x30)}, WIN(0, 14, 0x30)},
    {.name = "an object at 0xB0 is found (second probe)", HD(0x3F, 0, 0, 0x0010, 0x0010, 0, 0, 0x1000), .ne = 1, .e = {E(2, 8, 3, 0, 0, 0, 0, -0xB0)}, WIN(2, 8, 0xB0)},
    {.name = "an object at 0x90 is found on the second probe", HD(0x3F, 0, 0, 0x0010, 0x0010, 0, 0, 0x1000), .ne = 1, .e = {E(0, 8, 3, 0, 0, 0, 0, -0x90)}, WIN(0, 8, 0x90)},
    {.name = "an object at 0xC0 (third probe) is below the limit 0xD0", HD(0x3F, 0, 0, 0x0010, 0x0010, 0, 0, 0x1000), .ne = 1, .e = {E(0, 8, 3, 0, 0, 0, 0, -0xC0)}, WIN(0, 8, 0xC0)},
    {.name = "an object at (13, -207), distance 0xCF (SquareRoot0 of 13*13 + 207*207), is below the limit", HD(0x3F, 0, 0, 0x0010, 0x0010, 0, 0, 0x1000), .ne = 1, .e = {E(0, 8, 3, 0, 0, 13, 0, -207)}, WIN(0, 8, 0xCF)},
    {.name = "an object at exactly 0xD0 is refused", HD(0x3F, 0, 0, 0x0010, 0x0010, 0, 0, 0x1000), .ne = 1, .e = {E(0, 8, 3, 0, 0, 0, 0, -0xD0)}, NONE},
    {.name = "an object at 0xE0 is refused", HD(0x3F, 0, 0, 0x0010, 0x0010, 0, 0, 0x1000), .ne = 1, .e = {E(0, 8, 3, 0, 0, 0, 0, -0xE0)}, NONE},
    {.name = "pool 0 at 0xE0 (too far) against pool 3 at 0xC0: pool 3", HD(0x3F, 0, 0, 0x0010, 0x0010, 0, 0, 0x1000), .ne = 2, .e = {E(0, 8, 3, 0, 0, 0, 0, -0xE0), E(3, 8, 3, 0, 0, 0, 0, -0xC0)}, WIN(3, 8, 0xC0)},
    {.name = "box 1 (centre 0x20, -0x40): the object at (-0x20, 0, 0x10) lies at (0, -0x30)", HD(0x3F, 0, 0, 0x0010, 0x0010, 0, 0, 0x1000), .ne = 1, .e = {E(0, 1, 3, 0, 1, -0x20, 0, 0x10)}, WIN(0, 1, 0x30)},
    {.name = "facing 0x400 (sine 0x1000, cosine 0): the probe moves along x", HD(0x3F, 0, 0, 0x0010, 0x0010, 0x400, 0x1000, 0), .ne = 1, .e = {E(0, 4, 3, 0, 0, -0x90, 0, 0)}, WIN(0, 4, 0x90)},
    {.name = "the record away from the origin", HD(0x3F, 0, 0, 0x0010, 0x0010, 0, 0, 0x1000), .rx = 0x100, .ry = -0x20, .rz = 0x300, .ne = 1, .e = {E(1, 1, 3, 0, 0, 0, 0, -0x60)}, WIN(1, 1, 0x60)},
};
#define NROWS ((int)(sizeof(rows) / sizeof(rows[0])))

/* The GTE expectation of each literal row, by hand: `called` = the walk reaches Actor_probe_reach_box (after the three gates, the mask test and the mode byte, for a
 * taking-part entry whose kind and owner pass); `lz` = the operand SquareRoot0 saw on the last call that hit (dx * dx + dz * dz, dx = X - rec.x, Z likewise; the
 * objects lie on the z axis, or the row's offset: 0x40 -> 0x1000, 0x30 -> 0x900, 0x50 -> 0x1900, 0x60 -> 0x2400, 0x70 -> 0x3100, 0x90 -> 0x5100, 0xB0 -> 0x7900, 0xC0 ->
 * 0x9000, 0xD0 -> 0xA900, 0xE0 -> 0xC400, 13 and 207 -> 169 + 42849), -1 when no call hit. The facing is 0 and every entry's angles are 0: a call leaves RT = the identity.
 * Row order is rows[]'s; `key` is a prefix of the row's name, checked. */
typedef struct {
    const char *key;
    int called;
    s32 lz;
} GRow;
static const GRow grows[] = {
    {"gate byte 0:", 0, -1}, {"gate byte 0x7F", 0, -1}, {"+0x174 = 0x40", 0, -1}, {"+0x174 = 0x80", 0, -1}, {"+0x174 = 0xFF", 0, -1}, {"+0x177 = 1", 0, -1},
    {"+0x177 = 0x80", 0, -1}, {"+0x174 = 0x3F", 0, -1}, {"buttons and mask disjoint", 0, -1}, {"buttons 0, mask 0", 0, -1}, {"mode +0x74 = 1", 0, -1}, {"mode +0x74 = 0x80", 0, -1},
    {"buttons and mask meet", 1, 0x1000}, {"pool 0 entry 5 at 0x40", 1, 0x1000}, {"pool 0 last entry 15", 1, 0x2400}, {"pool 1 entry 3 at 0x50", 1, 0x1900},
    {"pool 1 entry 0 at 0x30", 1, 0x900}, {"pool 2 entry 31", 1, 0x2400}, {"pool 2 kind 0x80", 0, -1}, {"pool 2 kind 0xFF", 0, -1}, {"pool 3 entry 0, flag 3", 1, 0x900},
    {"pool 3 entry 31, flag 7", 1, 0x3100}, {"pool 3 flag 7 whose", 1, -1}, {"pool 3 flag 3 whose", 1, -1}, {"flag 1, 2, 0", 0, -1}, {"owner 0 is skipped", 0, -1},
    {"the height test fails", 1, -1}, {"the height test passes", 1, 0x3100}, {"pool 0 at 0x60 against pool 3", 1, 0x1000}, {"pool 1 at 0x50 against pool 2", 1, 0x1900},
    {"in pool 0 entries 3 and 9", 1, 0x1900}, {"in pool 3 entry 3 at 0x70", 1, 0x900}, {"pool 0 entry 14 at 0x30", 1, 0x900}, {"an object at 0xB0", 1, 0x7900},
    {"an object at 0x90", 1, 0x5100}, {"an object at 0xC0", 1, 0x9000}, {"an object at (13, -207)", 1, 169 + 42849}, {"an object at exactly 0xD0", 1, 0xA900},
    {"an object at 0xE0", 1, 0xC400}, {"pool 0 at 0xE0", 1, 0x9000}, {"box 1", 1, 0x900}, {"facing 0x400", 1, 0x5100}, {"the record away", 1, 0x2400},
};
#define NGROWS ((int)(sizeof(grows) / sizeof(grows[0])))

static void put_box(int id, const s16 *b) {
    u8 *p = at(BOXES + (u32)id * BOXSZ);
    int k;

    memset(p, 0xA5, BOXSZ);
    for (k = 0; k < 6; k++)
        wr16(p, (u32)k * 2, b[k]);
}

static void put_entry(const Ent *e, s16 rx, s16 ry, s16 rz) {
    const Pool *pl = &pools[e->pool];
    u8 *p = at(pl->base + (u32)e->idx * pl->stride);
    u32 owner = e->box < 0 ? 0 : K(BOXES + (u32)e->box * BOXSZ);

    p[0] = e->flag; /* PS1-layout */
    p[2] = e->kind; /* PS1-layout */
    memcpy(p + 0x10, &owner, 4); /* PS1-layout */
    if (e->pool < 3) {
        wr16(p, 0x14, rx + e->px);
        wr16(p, 0x16, ry + e->py);
        wr16(p, 0x18, rz + e->pz);
        wr16(p, 0x54, e->ang[0]);
        wr16(p, 0x56, e->ang[1]);
        wr16(p, 0x58, e->ang[2]);
        wr16(p, 0x1C, rx);
        wr16(p, 0x1E, ry);
        wr16(p, 0x20, rz - 0x30);
        wr16(p, 0x38, rx);
        wr16(p, 0x3A, ry);
        wr16(p, 0x3C, rz - 0x30);
    } else {
        u32 used = (e->flag & 4) ? 0x38u : 0x1Cu, other = used == 0x38u ? 0x1Cu : 0x38u;

        wr16(p, used, rx + e->px);
        wr16(p, used + 2, ry + e->py);
        wr16(p, used + 4, rz + e->pz);
        wr16(p, other, rx);
        wr16(p, other + 2, ry);
        wr16(p, other + 4, rz - 0x30);
    }
}

/* every pool entry gets the flag byte 0x30 (flag & 3 == 0: not taking part) and the pattern in the rest, the record the pattern */
static void fill_scene(void) {
    u32 s, k, pi, n;

    for (s = 0; s < NSEG; s++)
        for (k = 0; k < seg[s].len; k++)
            ps1ram[seg[s].base + k] = (u8)(0x31 + k * 7 + s * 13);
    for (pi = 0; pi < 4; pi++)
        for (n = 0; n < pools[pi].count; n++)
            *at(pools[pi].base + n * pools[pi].stride) = 0x30;
    for (n = 0; n < NBOX; n++)
        put_box((int)n, boxdef[0]);
    put_box(1, boxdef[1]);
}

static int chain_quiet;
static unsigned chain_fails, fx_fail;
#define RK(c)                                                                                                                                                 \
    do {                                                                                                                                                      \
        int rk_ok_ = (c) != 0;                                                                                                                                \
        if (!rk_ok_)                                                                                                                                          \
            chain_fails++;                                                                                                                                    \
        if (!chain_quiet)                                                                                                                                     \
            functest_check(rk_ok_, #c, __FILE__, __LINE__);                                                                                                   \
    } while (0)

static Img init_img, img_m, img_c, want_img;
static u32 gte_m[64], gte_c[64], gte_want[64];

/* the model, then for the GTE-only flawed models (6..9: the return and the RAM stay right) the stray register effect */
static s32 model_run(void) {
    s32 v = model();

    if (flaw == 6)
        pc_gte_mtc2(0, gte_init[0] ^ 1u); /* a stray write of VXY0 */
    else if (flaw == 7 && m_calls == 0)
        pc_gte_mtc2(G_LZCS, gte_init[G_LZCS] ^ 0x10000u); /* a distance computed where no call was made */
    else if (flaw == 8)
        pc_gte_ctc2(0, gte_init[G_RT]); /* RT's first word put back as it was */
    else if (flaw == 9)
        pc_gte_mtc2(G_IR1, 0x100); /* IR1 left loaded */
    return v;
}

/* both from the same seeded GTE state: the RAM image (init_img) and the registers (gte_init) are restored before each; results in rm / rc, states in gte_m / gte_c */
static void run_both(s32 *rm, s32 *rc) {
    pc_gte_set_regs(gte_init);
    *rm = model_run();
    pc_gte_get_regs(gte_m);
    take(&img_m);
    put(&init_img);
    pc_gte_set_regs(gte_init);
    *rc = Actor_seek_target(at(REC));
    pc_gte_get_regs(gte_c);
    take(&img_c);
}

static int row_run(const Row *x, int idx) {
    const char *d;
    s32 rm, rc;
    int k, ok = 1;
    u8 *r;

    fill_scene();
    r = at(REC);
    *at(GATE) = x->gate;
    r[0x174] = x->r174; /* PS1-layout */
    r[0x177] = x->r177; /* PS1-layout */
    r[0x74] = x->r74; /* PS1-layout */
    wr16(r, 0x11C, x->held);
    wr16(r, 0x136, x->mask);
    wr16(r, 0x56, x->yaw);
    wr16(r, 0x14, x->rx);
    wr16(r, 0x16, x->ry);
    wr16(r, 0x18, x->rz);
    for (k = 0; k < x->ne; k++)
        put_entry(&x->e[k], x->rx, x->ry, x->rz);
    take(&init_img);
    gte_seed((u32)idx);
    run_both(&rm, &rc);
    /* the literal image: the initial one plus the listed changes */
    want_img = init_img;
    {
        int gated = (x->gate & 0x80) == 0 || (x->r174 & 0xC0) != 0 || x->r177 != 0;

        if (!gated) {
            want_img.b[SEG_TOTAL] = (u8)x->sinv;
            want_img.b[SEG_TOTAL + 1] = (u8)((u16)x->sinv >> 8);
            want_img.b[SEG_TOTAL + 2] = (u8)x->cosv;
            want_img.b[SEG_TOTAL + 3] = (u8)((u16)x->cosv >> 8);
        }
        if (x->ret) {
            u32 tgt = K(pools[x->tpool].base + (u32)x->tidx * pools[x->tpool].stride);

            memcpy(ip(&want_img, REC + 0x182, 2), (u16[]){x->dist}, 2);
            memcpy(ip(&want_img, REC + 0x184, 4), &tgt, 4);
        } else if (x->clear) {
            memset(ip(&want_img, REC + 0x184, 4), 0, 4);
        }
    }
    RK(rm == x->ret);
    RK(rc == x->ret);
    d = same(&img_m, &img_c);
    if (d != NULL && !chain_quiet)
        fprintf(stderr, "%s: the model and the C differ: %s\n", x->name, d);
    RK(d == NULL);
    d = same(&want_img, &img_c);
    if (d != NULL && !chain_quiet)
        fprintf(stderr, "%s: the C differs from the literal image: %s\n", x->name, d);
    RK(d == NULL);
    if (d != NULL)
        ok = 0;
    d = same(&want_img, &img_m);
    if (d != NULL && !chain_quiet)
        fprintf(stderr, "%s: the model differs from the literal image: %s\n", x->name, d);
    RK(d == NULL);
    if (d != NULL)
        ok = 0;
    /* the complete GTE state, literal: the seeded registers, and after a call of Actor_probe_reach_box RT = the identity (the entries' angles are 0), IR / MAC / FLAG 0, LZCS /
     * LZCR of the last hit's operand; a row whose walk makes no call leaves every register as it was */
    {
        static const u32 ident[5] = {0x1000, 0, 0x1000, 0, 0x1000};
        const GRow *g = &grows[idx];

        FT_CHECK(idx < NGROWS && strncmp(x->name, g->key, strlen(g->key)) == 0);
        if (g->called)
            gte_spec(gte_init, ident, g->lz >= 0, g->lz, gte_want);
        else
            memcpy(gte_want, gte_init, sizeof(gte_want));
        d = gte_diff(gte_m, gte_c);
        if (d != NULL && !chain_quiet)
            fprintf(stderr, "%s: the model and the C differ in the %s\n", x->name, d);
        RK(d == NULL);
        d = gte_diff(gte_want, gte_c);
        if (d != NULL && !chain_quiet)
            fprintf(stderr, "%s: the C differs from the expected GTE state in the %s\n", x->name, d);
        RK(d == NULL);
        if (d != NULL)
            ok = 0;
        d = gte_diff(gte_want, gte_m);
        if (d != NULL && !chain_quiet)
            fprintf(stderr, "%s: the model differs from the expected GTE state in the %s\n", x->name, d);
        RK(d == NULL);
        if (d != NULL)
            ok = 0;
        /* the register-corruption control: one register changed in a copy of both results: they still agree and each differs from the expected state */
        if (!chain_quiet)
            for (k = 0; k < 64; k++) {
                u32 a[64], b[64];

                memcpy(a, gte_c, sizeof(a));
                memcpy(b, gte_m, sizeof(b));
                a[k] ^= 0x00010001u;
                b[k] ^= 0x00010001u;
                RK(gte_diff(a, b) == NULL);
                RK(gte_diff(gte_want, a) != NULL);
                RK(gte_diff(gte_want, b) != NULL);
            }
    }
    if (!ok)
        fx_fail++;
    return ok;
}

/* the collateral-store control: a stray byte store in each pool window of both results: they still equal each other, the literal comparison rejects every one */
static void collateral_control(const Row *x, int idx) {
    static Img a, b;
    int s;

    row_run(x, idx);
    for (s = 0; s < NSEG; s++) {
        u32 off = 0, t;

        for (t = 0; t < (u32)s; t++)
            off += seg[t].len;
        a = img_c;
        b = img_m;
        a.b[off + seg[s].len / 2] ^= 0x5A;
        b.b[off + seg[s].len / 2] ^= 0x5A;
        RK(same(&a, &b) == NULL);
        RK(same(&want_img, &a) != NULL);
        RK(same(&want_img, &b) != NULL);
    }
}

static u32 st = 0x411DCu;
static u32 rng(void) {
    st ^= st << 13;
    st ^= st >> 17;
    st ^= st << 5;
    return st;
}
static s32 rnd(s32 lo, s32 hi) {
    return lo + (s32)(rng() % (u32)(hi - lo + 1));
}

static void random_scene(void) {
    u32 pi, n, k;
    u8 *r;
    u8 last_owner[4], last_pos[6], last_a[6], last_b[6], last_ang[6];
    int have_last = 0;
    s16 rx = (s16)rnd(-0x200, 0x200), ry = (s16)rnd(-0x80, 0x80), rz = (s16)rnd(-0x200, 0x200);

    fill_scene();
    for (n = 0; n < NBOX; n++) {
        s16 b[6] = {(s16)rnd(-0x50, 0), (s16)rnd(0, 0x50), (s16)rnd(-0x50, 0), (s16)rnd(0, 0x50), (s16)rnd(-0x90, 0x20), (s16)rnd(-0x20, 0x90)};

        put_box((int)n, b);
    }
    r = at(REC);
    *at(GATE) = rng() % 8 ? 0x80 + (rng() & 0x7F) : (u8)(rng() & 0x7F);
    r[0x174] = rng() % 12 ? (u8)(rng() & 0x3F) : (u8)rng(); /* PS1-layout */
    r[0x177] = rng() % 12 ? 0 : (u8)rng(); /* PS1-layout */
    r[0x74] = rng() % 8 ? 0 : (u8)rng(); /* PS1-layout */
    wr16(r, 0x11C, rng() % 5 ? 0x10 | (rng() & 0xFF00) : (s32)(rng() & 0xFFFF));
    wr16(r, 0x136, rng() % 5 ? 0x10 | (rng() & 0xFF) : (s32)(rng() & 0xFFFF));
    wr16(r, 0x56, (s32)(rng() & 0xFFFF));
    wr16(r, 0x14, rx);
    wr16(r, 0x16, ry);
    wr16(r, 0x18, rz);
    for (pi = 0; pi < 4; pi++)
        for (n = 0; n < pools[pi].count; n++) {
            u8 *p = at(pools[pi].base + n * pools[pi].stride);
            u32 owner;

            if (rng() % 5 != 0) { /* not taking part: flag & 3 != 3 */
                p[0] = (u8)((rng() & 0xFC) | rnd(0, 2)); /* PS1-layout */
                continue;
            }
            p[0] = (u8)(rng() | 3); /* PS1-layout */
            p[2] = rng() % 3 ? (u8)rnd(0, 0xFF) : (u8)rnd(0x7E, 0x81); /* PS1-layout */
            owner = rng() % 8 == 0 ? 0 : K(BOXES + (u32)rnd(0, NBOX - 1) * BOXSZ);
            memcpy(p + 0x10, &owner, 4); /* PS1-layout */
            if (have_last && rng() % 4 == 0) { /* the same geometry as the previous taking part: an equal distance */
                memcpy(p + 0x10, last_owner, 4); /* PS1-layout */
                memcpy(p + 0x14, last_pos, 6); /* PS1-layout */
                memcpy(p + 0x1C, last_a, 6); /* PS1-layout */
                memcpy(p + 0x38, last_b, 6); /* PS1-layout */
                if (pi < 3)
                    memcpy(p + 0x54, last_ang, 6); /* PS1-layout */
                continue;
            }
            for (k = 0; k < 3; k++) {
                s32 dx = rnd(-70, 70), dy = rnd(-0x60, 0x60), dz = rnd(-260, 20);
                s32 v = k == 0 ? rx + dx : k == 1 ? ry + dy : rz + dz;
                s32 w = k == 0 ? rx + rnd(-70, 70) : k == 1 ? ry + rnd(-0x60, 0x60) : rz + rnd(-260, 20);

                wr16(p, 0x14 + 2 * k, v);
                wr16(p, 0x1C + 2 * k, w);
                wr16(p, 0x38 + 2 * k, k == 0 ? rx + rnd(-70, 70) : k == 1 ? ry + rnd(-0x60, 0x60) : rz + rnd(-260, 20));
                if (pi < 3)
                    wr16(p, 0x54 + 2 * k, rng() % 3 ? 0 : (s32)(rng() & 0xFFF));
            }
            if (pi == 3)
                memset(last_ang, 0, 6);
            else
                memcpy(last_ang, p + 0x54, 6); /* PS1-layout */
            memcpy(last_owner, p + 0x10, 4); /* PS1-layout */
            memcpy(last_pos, p + 0x14, 6); /* PS1-layout */
            memcpy(last_a, p + 0x1C, 6); /* PS1-layout */
            memcpy(last_b, p + 0x38, 6); /* PS1-layout */
            have_last = 1;
        }
}

void functest_Actor_seek_target(void) {
    static Img saved;
    static s16 saved_tab[1025];
    int i, w;
    unsigned seen;
    static u8 saved_sp[4];

    take(&saved);
    memcpy(saved_tab, D_80092348, sizeof(saved_tab));
    memcpy(saved_sp, scr(), 4);
    for (i = 0; i <= 1024; i++)
        D_80092348[i] = (s16)lround(4096.0 * sin((double)i * 2.0 * M_PI / 4096.0));
    for (i = 0; i < NROWS; i++) {
        row_run(&rows[i], i);
    }
    FT_CHECK(fx_fail == 0);
    FT_CHECK(NGROWS == NROWS);
    for (i = 0; i < NROWS; i += 7)
        collateral_control(&rows[i], i);
    /* model-only controls: each flawed model must be rejected by the literal rows */
    for (w = 1; w <= 9; w++) {
        unsigned rejected = 0;

        for (i = 0; i < NROWS; i++) {
            unsigned before = chain_fails, fx_before = fx_fail;

            flaw = w;
            chain_quiet = 1;
            row_run(&rows[i], i);
            chain_quiet = 0;
            flaw = 0;
            rejected += chain_fails > before;
            chain_fails = before;
            fx_fail = fx_before;
        }
        FT_CHECK(rejected >= 1);
        if (w >= 6) { /* a GTE-only flaw: the return and the RAM are right, so the register comparison alone must reject exactly the rows it touches */
            unsigned expect_rej = 0;

            for (i = 0; i < NROWS; i++)
                expect_rej += w == 7 ? grows[i].called == 0 : w == 8 ? grows[i].called != 0 : 1;
            FT_CHECK(rejected == expect_rej);
        }
    }
    memset(cov, 0, sizeof(cov));
    for (i = 0; i < 20000; i++) {
        const char *d;
        s32 rm, rc;

        random_scene();
        take(&init_img);
        gte_seed(0x2000u + (u32)i);
        run_both(&rm, &rc);
        FT_CHECK(rm == rc);
        d = same(&img_m, &img_c);
        if (d != NULL)
            fprintf(stderr, "random scene %d: the model and the C differ: %s\n", i, d);
        FT_CHECK(d == NULL);
        /* the registers: after the last call of Actor_probe_reach_box RT = the library's rotation of that call's angles (RotMatrixYXZ, a callee), IR / MAC / FLAG 0, LZCS / LZCR
         * of the last call that returned a distance; a scene with no call leaves them as seeded */
        {
            MATRIX mt;
            u32 rt[5];

            if (m_calls == 0) {
                memcpy(gte_want, gte_init, sizeof(gte_want));
            } else {
                RotMatrixYXZ((SVECTOR *)m_ang, &mt);
                rt_of_matrix(&mt, rt);
                gte_spec(gte_init, rt, m_lz_seen, m_lz, gte_want);
            }
            d = gte_diff(gte_want, gte_c);
            if (d != NULL)
                fprintf(stderr, "random scene %d: the C differs from the expected GTE state in the %s\n", i, d);
            FT_CHECK(d == NULL);
            d = gte_diff(gte_m, gte_c);
            if (d != NULL)
                fprintf(stderr, "random scene %d: the model and the C differ in the %s\n", i, d);
            FT_CHECK(d == NULL);
        }
    }
    seen = 0;
    for (i = 0; i < NCOV; i++) {
        if (getenv("FT_COUNTS") != NULL)
            fprintf(stderr, "800411DC cov %s: %u\n", cov_name[i], cov[i]);
        if (cov[i] > 150)
            seen++;
        else
            fprintf(stderr, "Actor_seek_target test: path %s reached only %u times\n", cov_name[i], cov[i]);
    }
    FT_CHECK(seen == NCOV);
    memcpy(D_80092348, saved_tab, sizeof(saved_tab));
    memcpy(scr(), saved_sp, 4);
    put(&saved);
}
