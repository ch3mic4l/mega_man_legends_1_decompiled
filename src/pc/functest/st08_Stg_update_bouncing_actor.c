/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, flag masks and halfword values derived by hand from the asm. */
/* Equivalence test of `Stg_update_bouncing_actor` of the st08 overlay (src/ovl/st08/text_80102498.c, FUNCTIONAL; the C symbol of the PC build is st08__Stg_update_bouncing_actor): the move step of a stage record.
 * It copies the motion block (pos2 = pos, fix2 = fix, rot2 = rot), adds the speeds +0x44/+0x46/+0x48 to the halfword position +0x14/+0x16/+0x18, rebuilds the 16.16 position +0x1C/+0x20/+0x24,
 * and then either (the height +0x18 is at least 0x400 as a signed halfword, or the flag 0x04000000 of the word +0x350 is set) plays the sound 0x161 (0x162 when the flag is set) at the position
 * and bounces (+0x44 = +-0x50 by the sign of +0x44, +0x46 = -0x3C, +0x48 = 0, byte +9 += 1), or calls the overlay's St08_add_actor_near_entry_raised on the record and its block +0x348. The join adds 0x400
 * to +0x58 (stored before the call of Actor_anim_step_pose), calls Actor_anim_unpack_pose, stores the halfword +0x58 (read again after that call) to the scratchpad halfword 0x12C, and calls Actor_pose_build_yaw and
 * func_8002C8CC(record, 0x28, 0x200, 0).
 *
 * Every callee is a **recording double** (wraps.h: the generic hook `ft_gen_hook` for Actor_anim_step_pose, Actor_anim_unpack_pose, Actor_pose_build_yaw, func_8002C8CC and the overlay's St08_add_actor_near_entry_raised, and
 * `ft_hook_func_8001A050` for the sound; test doubles of pc_functest only). A double logs one entry at its call: the callee, its arguments (a pointer as the RAM offset it points to), a
 * snapshot of the record (0x358 bytes) and of the scratchpad halfword 0x12C; Actor_anim_unpack_pose and the sound then apply the case's scripted effect (a changed +0x58 / +0x44), which the asm
 * reads again after the call. The expectation is `model()`, the asm in its order on a copy of the start image (one record region and the scratchpad). Independent of the model:
 * literal rows (the expected call list and results as numbers). Flawed models (a swapped sound id, a wrong mask, the height compare moved by one, the sign test of +0x44 wrong, a missed
 * store, a stale value, a swapped or reordered call, a wrong constant, a stray store) run on the same cases and **must each be rejected** at least 3 times. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

void st08__Stg_update_bouncing_actor(StgRec *arg0);

#define PRE 0x40u
#define SZ_R 0x358u
#define SZ_REG (PRE + SZ_R + 0x40u)
#define SCRH 0x12Cu
#define K_SND 1000
#define MAXCALL 8

typedef struct {
    int kind;
    long long v[3];
    u8 rec[SZ_R];
    u16 scr;
} Call;

typedef struct {
    u32 n;
    Call c[MAXCALL];
} Log;

typedef struct {
    u32 rec; /* the record's RAM offset */
    u16 x, y, z, f44, f46, f48;
    u32 fix[4];
    u8 rot[8];
    u8 f09;
    u16 f58;
    u32 w350;
    u16 scr;
    int set58, setsnd;
    u16 v58, vsnd; /* the scripted effects: Actor_anim_unpack_pose stores v58 to +0x58, the sound stores vsnd to +0x44 */
} Case;

enum {
    F_NONE, F_SWAP_ID, F_MASK, F_SLTI_401, F_SLTI_3FF, F_SIGN_GT, F_SIGN_REV, F_F46, F_NO_F48, F_NO_F09, F_FIX_15, F_NO_FIX2, F_NO_ROT2, F_F58_LATE, F_SCR_EARLY, F_NO_SCR,
    F_SWAP_CALLS, F_ARG_28, F_ARG_200, F_STRAY, F_NO_POS2, F_FIX_OLD, F_SND_REC, F_AND, F_F09_2, F_B9C_ARG, F_SCR_STALE, F_BOUNCE_FIRST, F_NFLAW
};
static const char *const FLAW_NAME[F_NFLAW] = {"none", "sound ids swapped", "flag mask 0x02000000", "height compare 0x401", "height compare 0x3FF", "+0x44 test > 0", "bounce sign reversed",
                                               "+0x46 = -0x3B", "+0x48 kept", "+9 kept", "fix shifted by 15", "fix2 not copied", "rot2 not copied", "+0x58 added after Actor_anim_step_pose",
                                               "scratch store before Actor_anim_unpack_pose", "scratch store missing", "Actor_pose_build_yaw before Actor_anim_unpack_pose", "func_8002C8CC b = 0x20", "func_8002C8CC c = 0x100",
                                               "stray store", "pos2 not copied", "fix before the position add", "sound position = record", "hit needs height and flag", "+9 += 2",
                                               "St08_add_actor_near_entry_raised second argument +0x34C", "scratch store from the stale +0x58", "bounce before the sound"};

static u8 keep_ram[PS1_RAM_SIZE], keep_scr[PS1_SCRATCH_SIZE];
static u8 mreg[SZ_REG], mscr[PS1_SCRATCH_SIZE], c_reg[SZ_REG], c_scr[PS1_SCRATCH_SIZE], init_reg[SZ_REG], init_scr[PS1_SCRATCH_SIZE];
static Log c_log, m_log;
static const Case *cur;
static Log *curlog;
static u32 cur_rec;
static int killed[F_NFLAW];

static u32 rng_state = 0x105F1C01u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static u32 rdh(const u8 *p, u32 o) {
    u16 v;
    memcpy(&v, p + o, 2);
    return v;
}
static u32 rdw(const u8 *p, u32 o) {
    u32 v;
    memcpy(&v, p + o, 4);
    return v;
}
static void wrh(u8 *p, u32 o, u32 v) {
    u16 h = (u16)v;
    memcpy(p + o, &h, 2);
}
static void wrw(u8 *p, u32 o, u32 v) {
    memcpy(p + o, &v, 4);
}
static u32 hoff(const void *p) {
    const u8 *b = (const u8 *)p;

    return (b >= ps1ram && b < ps1ram + PS1_RAM_SIZE) ? (u32)(b - ps1ram) : 0xFFFFFFFFu;
}

/* the double of the C side */
static long long call(int kind, long long a, long long b, long long c) {
    Call *r;

    if (curlog->n < MAXCALL) {
        r = &curlog->c[curlog->n];
        memset(r, 0, sizeof(*r));
        r->kind = kind;
        r->v[0] = a;
        r->v[1] = b;
        r->v[2] = c;
        memcpy(r->rec, ps1ram + cur_rec, SZ_R);
        r->scr = (u16)rdh(g_scratch, SCRH);
    }
    curlog->n++;
    if (kind == FTG_33A28 && cur->set58) {
        wrh(ps1ram + cur_rec, 0x58, cur->v58);
    }
    if (kind == K_SND && cur->setsnd) {
        wrh(ps1ram + cur_rec, 0x44, cur->vsnd);
    }
    return 0;
}
static long long gen(int kind, long long a, long long b, long long c) {
    switch (kind) {
    case FTG_2538:
    case FTG_346C:
    case FTG_33A28:
        return call(kind, hoff((const void *)(intptr_t)a), b, c);
    case FTG_ST08_5B9C:
        return call(kind, hoff((const void *)(intptr_t)a), hoff((const void *)(intptr_t)b), c);
    case FTG_C8CC:
        return call(kind, hoff((const void *)(intptr_t)a), b, c);
    }
    return call(kind, a, b, c);
}
static void snd(s16 id, void *pos) {
    call(K_SND, id, hoff(pos), 0);
}

static void install(void) {
    ft_gen_hook = gen;
    ft_hook_func_8001A050 = snd;
}
static void uninstall(void) {
    ft_gen_hook = NULL;
    ft_hook_func_8001A050 = NULL;
}

/* the model's callee log: the same entry, from the model's copy of the image */
static void mcall(int kind, long long a, long long b, long long c) {
    Call *r;

    if (m_log.n < MAXCALL) {
        r = &m_log.c[m_log.n];
        memset(r, 0, sizeof(*r));
        r->kind = kind;
        r->v[0] = a;
        r->v[1] = b;
        r->v[2] = c;
        memcpy(r->rec, mreg + PRE, SZ_R);
        r->scr = (u16)rdh(mscr, SCRH);
    }
    m_log.n++;
    if (kind == FTG_33A28 && cur->set58) {
        wrh(mreg + PRE, 0x58, cur->v58);
    }
    if (kind == K_SND && cur->setsnd) {
        wrh(mreg + PRE, 0x44, cur->vsnd);
    }
}

/* the asm in its order; q = the flaw */
static void model(const Case *cs, int q) {
    u8 *r = mreg + PRE;
    u32 rec = cs->rec, w, f58pre;
    int hit, flag;

    m_log.n = 0;
    if (q != F_NO_POS2) {
        memcpy(r + 0x2C /* PS1-layout */, r + 0x14 /* PS1-layout */, 8);
    }
    if (q != F_NO_FIX2) {
        memcpy(r + 0x34 /* PS1-layout */, r + 0x1C /* PS1-layout */, 16);
    }
    if (q != F_NO_ROT2) {
        memcpy(r + 0x5C /* PS1-layout */, r + 0x54 /* PS1-layout */, 8);
    }
    if (q == F_FIX_OLD) {
        wrw(r, 0x1C, (u32)((s32)(s16)rdh(r, 0x14) * 65536));
        wrw(r, 0x20, (u32)((s32)(s16)rdh(r, 0x16) * 65536));
        wrw(r, 0x24, (u32)((s32)(s16)rdh(r, 0x18) * 65536));
    }
    wrh(r, 0x14, rdh(r, 0x14) + rdh(r, 0x44));
    wrh(r, 0x16, rdh(r, 0x16) + rdh(r, 0x46));
    wrh(r, 0x18, rdh(r, 0x18) + rdh(r, 0x48));
    if (q != F_FIX_OLD) {
        if (q == F_FIX_15) {
            wrw(r, 0x1C, rdh(r, 0x14) << 15);
            wrw(r, 0x20, rdh(r, 0x16) << 15);
            wrw(r, 0x24, rdh(r, 0x18) << 15);
        } else {
            wrw(r, 0x1C, (u32)((s32)(s16)rdh(r, 0x14) * 65536));
            wrw(r, 0x20, (u32)((s32)(s16)rdh(r, 0x16) * 65536));
            wrw(r, 0x24, (u32)((s32)(s16)rdh(r, 0x18) * 65536));
        }
    }
    {
        s32 z = (s16)rdh(r, 0x18);
        u32 mask = q == F_MASK ? 0x02000000u : 0x04000000u;
        int zhi = q == F_SLTI_401 ? z >= 0x401 : q == F_SLTI_3FF ? z >= 0x3FF : z >= 0x400;

        flag = (rdw(r, 0x350) & mask) != 0;
        hit = q == F_AND ? (zhi && flag) : (zhi || flag);
    }
    if (hit) {
        s32 f44 = (s16)rdh(r, 0x44);
        int plus = q == F_SIGN_GT ? f44 > 0 : f44 >= 0;
        int id = flag ? 0x162 : 0x161;

        if (q == F_SWAP_ID) {
            id = flag ? 0x161 : 0x162;
        }
        if (q == F_SIGN_REV) {
            plus = !plus;
        }
        if (q == F_BOUNCE_FIRST) {
            wrh(r, 0x44, plus ? 0x50 : 0xFFB0);
            wrh(r, 0x46, 0xFFC4);
            wrh(r, 0x48, 0);
            wrh(r, 0x09, r[9] + 1); /* PS1-layout */
            mcall(K_SND, id, rec + 0x14, 0);
        } else {
            mcall(K_SND, id, q == F_SND_REC ? rec : rec + 0x14, 0);
            f44 = (s16)rdh(r, 0x44);
            plus = q == F_SIGN_GT ? f44 > 0 : f44 >= 0;
            if (q == F_SIGN_REV) {
                plus = !plus;
            }
            wrh(r, 0x44, plus ? 0x50 : 0xFFB0);
            wrh(r, 0x46, q == F_F46 ? 0xFFC5 : 0xFFC4);
            if (q != F_NO_F48) {
                wrh(r, 0x48, 0);
            }
            if (q != F_NO_F09) {
                r[9] = (u8)(r[9] + (q == F_F09_2 ? 2 : 1)); /* PS1-layout */
            }
        }
        if (q == F_BOUNCE_FIRST) {
            /* the bounce stores happened before the sound: nothing more to do here */
        }
    } else {
        mcall(FTG_ST08_5B9C, rec, rec + (q == F_B9C_ARG ? 0x34C : 0x348), 0);
    }
    f58pre = rdh(r, 0x58);
    if (q != F_F58_LATE) {
        wrh(r, 0x58, rdh(r, 0x58) + 0x400);
    }
    mcall(FTG_2538, rec, 0, 0);
    if (q == F_F58_LATE) {
        wrh(r, 0x58, rdh(r, 0x58) + 0x400);
    }
    if (q == F_SCR_EARLY) {
        wrh(mscr, SCRH, rdh(r, 0x58));
    }
    if (q == F_SWAP_CALLS) {
        mcall(FTG_346C, rec, 0, 0);
        mcall(FTG_33A28, rec, 0, 0);
    } else {
        mcall(FTG_33A28, rec, 0, 0);
    }
    w = q == F_SCR_STALE ? (f58pre + 0x400) & 0xFFFFu : rdh(r, 0x58);
    if (q != F_SCR_EARLY && q != F_NO_SCR) {
        wrh(mscr, SCRH, w);
    }
    if (q != F_SWAP_CALLS) {
        mcall(FTG_346C, rec, 0, 0);
    }
    mcall(FTG_C8CC, rec, q == F_ARG_28 ? 0x20 : 0x28, q == F_ARG_200 ? 0x100 : 0x200);
    if (q == F_STRAY) {
        r[0x100] ^= 1; /* PS1-layout */
    }
}

static int log_eq(const Log *a, const Log *b) {
    u32 i, n = a->n < MAXCALL ? a->n : MAXCALL;

    if (a->n != b->n) {
        return 0;
    }
    for (i = 0; i < n; i++) {
        if (a->c[i].kind != b->c[i].kind || memcmp(a->c[i].v, b->c[i].v, sizeof(a->c[i].v)) != 0 || memcmp(a->c[i].rec, b->c[i].rec, SZ_R) != 0 || a->c[i].scr != b->c[i].scr) {
            return 0;
        }
    }
    return 1;
}

static void load(const Case *cs) {
    u8 *p = ps1ram + cs->rec - PRE;
    u32 i;

    for (i = 0; i < SZ_REG; i++) {
        p[i] = (u8)rng();
    }
    for (i = 0; i < PS1_SCRATCH_SIZE; i++) {
        g_scratch[i] = (u8)rng();
    }
    p += PRE;
    memcpy(p + 0x54, cs->rot, 8); /* PS1-layout */
    wrh(p, 0x14, cs->x);
    wrh(p, 0x16, cs->y);
    wrh(p, 0x18, cs->z);
    wrh(p, 0x44, cs->f44);
    wrh(p, 0x46, cs->f46);
    wrh(p, 0x48, cs->f48);
    for (i = 0; i < 4; i++) {
        wrw(p, 0x1C + 4 * i, cs->fix[i]);
    }
    p[9] = cs->f09; /* PS1-layout */
    wrh(p, 0x58, cs->f58);
    wrw(p, 0x350, cs->w350);
    wrh(g_scratch, SCRH, cs->scr);
    memcpy(init_reg, ps1ram + cs->rec - PRE, SZ_REG);
    memcpy(init_scr, g_scratch, PS1_SCRATCH_SIZE);
}

/* runs the C on the loaded image; the results land in c_reg/c_scr/c_log */
static void run_c(const Case *cs) {
    cur = cs;
    cur_rec = cs->rec;
    curlog = &c_log;
    c_log.n = 0;
    install();
    st08__Stg_update_bouncing_actor((StgRec *)(ps1ram + cs->rec));
    uninstall();
    memcpy(c_reg, ps1ram + cs->rec - PRE, SZ_REG);
    memcpy(c_scr, g_scratch, PS1_SCRATCH_SIZE);
}

static void run_model(const Case *cs, int q) {
    cur = cs;
    memcpy(mreg, init_reg, SZ_REG);
    memcpy(mscr, init_scr, PS1_SCRATCH_SIZE);
    model(cs, q);
}

static int same(void) {
    return log_eq(&c_log, &m_log) && memcmp(c_reg, mreg, SZ_REG) == 0 && memcmp(c_scr, mscr, PS1_SCRATCH_SIZE) == 0;
}

static int bad;
static void check_case(const Case *cs, const char *what) {
    int q;

    load(cs);
    run_c(cs);
    run_model(cs, F_NONE);
    if (!same()) {
        if (bad++ < 5) {
            printf("  mismatch: %s (rec %05X)\n", what, cs->rec);
        }
    }
    FT_CHECK(c_log.n <= MAXCALL);
    for (q = 1; q < F_NFLAW; q++) {
        /* the flawed model runs on the unflawed model's result as its reference: it must differ from the C */
        run_model(cs, q);
        if (!same()) {
            killed[q]++;
        }
    }
}

static Case base_case(u32 rec) {
    Case cs;
    u32 i;

    memset(&cs, 0, sizeof(cs));
    cs.rec = rec;
    for (i = 0; i < 4; i++) {
        cs.fix[i] = rng();
    }
    for (i = 0; i < 8; i++) {
        cs.rot[i] = (u8)rng();
    }
    cs.scr = (u16)rng();
    cs.w350 = rng() & ~0x04000000u;
    return cs;
}

/* literal rows: the expected results as numbers, independent of the model */
static void literal_rows(void) {
    Case cs = base_case(0x00140000u);
    const u8 *p;

    /* A: no hit (height 0x3F1 + 0x0E = 0x3FF), flag clear: St08_add_actor_near_entry_raised, then the join. */
    cs.x = 0x0100;
    cs.y = 0xFFF0;
    cs.z = 0x03F1;
    cs.f44 = 0x0010;
    cs.f46 = 0x0020;
    cs.f48 = 0x000E;
    cs.f09 = 0xFF;
    cs.f58 = 0xFC00;
    load(&cs);
    run_c(&cs);
    p = c_reg + PRE;
    FT_CHECK(rdh(p, 0x14) == 0x0110 && rdh(p, 0x16) == 0x0010 && rdh(p, 0x18) == 0x03FF);
    FT_CHECK(rdw(p, 0x1C) == 0x01100000u && rdw(p, 0x20) == 0x00100000u && rdw(p, 0x24) == 0x03FF0000u);
    FT_CHECK(rdh(p, 0x2C) == 0x0100 && rdh(p, 0x2E) == 0xFFF0 && rdh(p, 0x30) == 0x03F1);
    FT_CHECK(rdw(p, 0x34) == cs.fix[0] && rdw(p, 0x38) == cs.fix[1] && rdw(p, 0x3C) == cs.fix[2] && rdw(p, 0x40) == cs.fix[3]);
    FT_CHECK(rdh(p, 0x44) == 0x0010 && rdh(p, 0x46) == 0x0020 && rdh(p, 0x48) == 0x000E && p[9] == 0xFF); /* PS1-layout */
    FT_CHECK(rdh(p, 0x58) == 0x0000 && rdh(c_scr, SCRH) == 0x0000);
    FT_CHECK(c_log.n == 5 && c_log.c[0].kind == FTG_ST08_5B9C && c_log.c[0].v[0] == 0x140000 && c_log.c[0].v[1] == 0x140348);
    FT_CHECK(c_log.c[1].kind == FTG_2538 && c_log.c[2].kind == FTG_33A28 && c_log.c[3].kind == FTG_346C && c_log.c[4].kind == FTG_C8CC);
    FT_CHECK(c_log.c[4].v[1] == 0x28 && c_log.c[4].v[2] == 0x200);
    FT_CHECK(rdh(c_log.c[1].rec, 0x58) == 0x0000 && rdh(c_log.c[2].scr == 0 ? c_log.c[2].rec : c_log.c[2].rec, 0x58) == 0x0000);

    /* B: height 0x400, flag clear, +0x44 >= 0: sound 0x161 at the position, +0x44 = 0x50, +0x46 = -0x3C, +0x48 = 0, +9 wraps to 0. */
    cs.z = 0x03F2;
    load(&cs);
    run_c(&cs);
    p = c_reg + PRE;
    FT_CHECK(c_log.n == 5 && c_log.c[0].kind == K_SND && c_log.c[0].v[0] == 0x161 && c_log.c[0].v[1] == 0x140014);
    FT_CHECK(rdh(c_log.c[0].rec, 0x44) == 0x0010 && c_log.c[0].rec[9] == 0xFF); /* the sound runs before the bounce stores */
    FT_CHECK(rdh(p, 0x18) == 0x0400 && rdw(p, 0x24) == 0x04000000u);
    FT_CHECK(rdh(p, 0x44) == 0x0050 && rdh(p, 0x46) == 0xFFC4 && rdh(p, 0x48) == 0x0000 && p[9] == 0x00); /* PS1-layout */

    /* C: height 0x3F2 + 0x0E - 0x1000 (below), flag set, +0x44 negative: sound 0x162, +0x44 = -0x50. */
    cs.z = 0xF3F2;
    cs.f48 = 0x000E;
    cs.f44 = 0xFFF0;
    cs.w350 |= 0x04000000u;
    cs.f09 = 0x7F;
    load(&cs);
    run_c(&cs);
    p = c_reg + PRE;
    FT_CHECK(c_log.n == 5 && c_log.c[0].kind == K_SND && c_log.c[0].v[0] == 0x162 && c_log.c[0].v[1] == 0x140014);
    FT_CHECK(rdh(p, 0x44) == 0xFFB0 && rdh(p, 0x46) == 0xFFC4 && rdh(p, 0x48) == 0x0000 && p[9] == 0x80); /* PS1-layout */
    FT_CHECK(rdw(p, 0x24) == 0xF4000000u && rdh(p, 0x18) == 0xF400);
}

static void sweep(int n) {
    static const u32 recs[] = {0x00100000u, 0x001A2C40u, 0x0013F9A0u, 0x0005C340u, 0x001FE000u};
    static const u16 zsum[] = {0x03FD, 0x03FE, 0x03FF, 0x0400, 0x0401, 0x0402, 0x0000, 0x7FFF, 0x8000, 0x8001, 0xFFFF, 0xF400, 0xFC00};
    static const u16 sp[] = {0, 1, 0xFFFF, 0x7FFF, 0x8000, 0x8001, 0x0050, 0xFFB0};
    int i;

    for (i = 0; i < n; i++) {
        Case cs = base_case(recs[rng() % 5]);
        u32 pick = rng() % 4;

        cs.f44 = pick == 0 ? sp[rng() % 8] : (u16)rng();
        cs.f46 = rng() % 4 == 0 ? sp[rng() % 8] : (u16)rng();
        cs.f48 = rng() % 4 == 0 ? sp[rng() % 8] : (u16)rng();
        cs.x = (u16)rng();
        cs.y = (u16)rng();
        cs.z = (u16)(zsum[rng() % 13] - cs.f48);
        if (rng() % 5 == 0) {
            cs.z = (u16)rng();
        }
        if (rng() % 3 == 0) {
            cs.w350 |= 0x04000000u;
        }
        if (rng() % 5 == 0) {
            cs.w350 |= 0x02000000u | 0x08000000u;
        }
        cs.f09 = rng() % 3 == 0 ? 0xFF : (u8)rng();
        cs.f58 = rng() % 3 == 0 ? (u16)(0xFBFF + rng() % 3) : (u16)rng();
        if (rng() % 3 == 0) {
            cs.set58 = 1;
            cs.v58 = (u16)rng();
        }
        if (rng() % 3 == 0) {
            cs.setsnd = 1;
            cs.vsnd = (u16)(rng() % 2 ? 0x8000 + rng() % 4 : rng() % 4);
        }
        check_case(&cs, "sweep");
    }
}

void functest_st08_Stg_update_bouncing_actor(void) {
    int q, n_before = ft_gen_hook != NULL;

    FT_CHECK(!n_before && ft_hook_func_8001A050 == NULL);
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);
    memset(killed, 0, sizeof(killed));
    bad = 0;
    literal_rows();
    sweep(4000);
    FT_CHECK(bad == 0);
    FT_CHECK(ft_gen_hook == NULL && ft_hook_func_8001A050 == NULL);
    for (q = 1; q < F_NFLAW; q++) {
        if (killed[q] < 3) {
            printf("  flaw %d (%s) rejected %d times\n", q, FLAW_NAME[q], killed[q]);
        }
        FT_CHECK(killed[q] >= 3);
    }
    memcpy(ps1ram, keep_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, keep_scr, PS1_SCRATCH_SIZE);
    FT_CHECK(memcmp(ps1ram, keep_ram, PS1_RAM_SIZE) == 0);
    FT_CHECK(memcmp(g_scratch, keep_scr, PS1_SCRATCH_SIZE) == 0);
}
