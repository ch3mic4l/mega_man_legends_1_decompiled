/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets, record fields, constants and values derived by hand from the asm. */
/* Equivalence test of `Stage_idx_debris` (src/main/game_80037534.c; m7-card-t9zr; MATCHING since m7-lane6big16): the debris bursts of a killed IDX record, `void Stage_idx_debris(s32 n, s32 m, s32 rec)`.
 * The expectation comes from the original asm (func_80037890.s of the matching build's split, before m7-lane6big16), read instruction by instruction:
 *
 *   - the record's node is the word at IDX + 12 * (rec & 0xFFFF) + 8 (a RAM address); `off` is the node's eight bytes at +0xC (halfwords x, y, z, w), `w` the word at node + 0x14: fp = w & 0xFFFF
 *     (the height scatter), amp = w >> 17 (logical: the ring's radius). `pos` is the record's first eight bytes (x, y, z and w, the halfword at +6, as unsigned halfwords) with x += off.x, y += off.y >> 1
 *     (arithmetic, of the signed halfword), z += off.z, each stored back as a halfword (w unchanged);
 *   - Camera_set_shake_from_distance(0x1E, 0x3E8, 0x1388, &pos) is called once, at the start, with pos as changed;
 *   - step1 = 0x1000 >> ((n - 1) & 31) (arithmetic), cnt = 1 << ((n - 1) & 31), step2 and count the same from m; nothing is done for n = 0 (m = 0): one test per burst, `n != 0`, then `cnt != 0`;
 *   - burst 1 (type 5): for i < cnt, ang = i * step1: fx = Pool_take_class80_object() (none: nothing but the next step); fx[0] = 5, fx[2] = 0x80, fx[3] = 2; r = rand(); a = ang - (r & 0x1F); if cnt == 1, amp = 0
 *     (the register keeps it for burst 2); halfwords: fx+0x38 = pos.x + ((rcos(a) * amp) >> 12), fx+0x3A = pos.y - (((r & 0xFF) + ((r >> 7) & 0xFF) - 0x100) * (fp >> 1) >> 8), fx+0x3C = pos.z +
 *     ((rsin(a) * amp) >> 12) (products 32-bit, shifts logical; rcos is called before rsin);
 *   - burst 2 (type 1): the same from m (count, step2), fx[2] = 0x83, fx[0] = 1, fx[3] = 2, the halfwords at fx+0x1C / 0x1E / 0x20.
 *
 * Two expectations: (1) a literal case (worked out by hand); (2) `model()`, the asm's steps over the case's RAM window, for a grid of (n, m) with three free-record patterns and a seeded random sweep. The callees are
 * recording doubles (wraps.c: the pool allocator hands out the k-th slot of a made-up pool, or none; rand is a scripted queue; rcos / rsin are fixed functions of the angle; Camera_set_shake_from_distance records the
 * position it gets): the test compares the whole call sequence (kind and arguments), every byte of RAM outside the pool window against the start image and the window against the model. Flawed models
 * (y not halved, the radius at `>> 16`, the height scatter not halved, the spread mask 0x3F, the radius not zeroed for a single record, the radius zeroed per burst, the types swapped, 0x83 in burst 1, sine
 * and cosine swapped, the step 0x1000 >> n, the count 1 << n, rand drawn when no record is free, the two constants of Camera_set_shake_from_distance swapped, pos.w dropped, off.z left out, rand before the allocator,
 * the height added, the horizontal shift 13, the record number not masked, a stray store) run on the same cases and **must each be rejected** at least once. n and m run 0..7 here (the callers pass 0 and 4). */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "wraps.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

void __real_Stage_idx_debris(s32 n, s32 m, s32 rec); /* the production function: Stage_idx_debris itself is the double of the other tests (FTG_D) */

#define IDX 0x0015C000u /* D_8015C000: IDX record 0 */
#define NODES 0x00180000u /* the made-up node area (0x40 bytes each) */
#define POOL 0x001A0000u /* the made-up pool: slot k at POOL + 0x48 * k */
#define SLOT 0x48u
#define NSLOT 128u
#define WIN (NSLOT * SLOT)

static u8 base[PS1_RAM_SIZE];

static u32 get16(const u8 *p) {
    u16 v;
    memcpy(&v, p, 2);
    return v;
}
static u32 get32(const u8 *p) {
    u32 v;
    memcpy(&v, p, 4);
    return v;
}
static void put16(u8 *p, u32 v) {
    u16 h = (u16)v;
    memcpy(p, &h, 2);
}
static void put32(u8 *p, u32 v) {
    memcpy(p, &v, 4);
}

typedef struct {
    int kind;
    long long a, b, c;
} Ev;
#define MAXEV 4096
static Ev evs[MAXEV], mevs[MAXEV];
static int nev, nmev;

/* the case's script */
static int avail[NSLOT * 2];  /* the k-th allocator call: a slot (1) or none (0) */
static u32 rands[NSLOT * 2];
static int ai, ri;
static int bad;

static s32 dcos(s32 a) {
    return (s32)(((u32)a * 2654435761u) >> 20) - 0x800;
}
static s32 dsin(s32 a) {
    return (s32)(((u32)a * 40503u + 12345u) >> 19) - 0x400;
}

static long long pack_pos(const u8 *p) {
    return (long long)get16(p) | ((long long)get16(p + 2) << 16) | ((long long)get16(p + 4) << 32) | ((long long)get16(p + 6) << 48); /* PS1-layout */
}

static long long hook(int kind, long long a, long long b, long long c) {
    Ev *e;

    if (nev >= MAXEV) {
        bad++;
        return 0;
    }
    e = &evs[nev++];
    e->kind = kind;
    e->b = b;
    e->c = c;
    e->a = a;
    switch (kind) {
    case FTG_31618: {
        int k = ai++;

        if (k >= (int)(sizeof avail / sizeof avail[0])) {
            bad++;
            return 0;
        }
        return (avail[k] && (u32)k < NSLOT) ? (long long)(intptr_t)(ps1ram + POOL + SLOT * (u32)k) : 0;
    }
    case FTG_RAND:
        return (long long)(s32)((ri < (int)(sizeof rands / sizeof rands[0])) ? rands[ri++] : (bad++, 0u));
    case FTG_RCOS:
        return dcos((s32)a);
    case FTG_RSIN:
        return dsin((s32)a);
    case FTG_398F8:
        e->a = pack_pos((const u8 *)(intptr_t)a);
        return 0;
    default:
        bad++;
        return 0;
    }
}

typedef enum {
    F_NONE,
    F_NOHALF,    /* y offset not halved */
    F_AMP16,     /* the radius at >> 16 */
    F_FPFULL,    /* the height scatter not halved */
    F_MASK3F,    /* the spread mask 0x3F */
    F_NOAMP0,    /* the radius not zeroed for a single record */
    F_AMP0LOC,   /* the radius zeroed per burst (restored for burst 2) */
    F_KINDS,     /* the types 5 and 1 swapped */
    F_FLAG83,    /* 0x83 in burst 1 */
    F_SINCOS,    /* sine and cosine swapped */
    F_STEPN,     /* step 0x1000 >> n */
    F_CNTN,      /* count 1 << n */
    F_RANDNULL,  /* rand drawn when no record is free */
    F_CONST,     /* the two constants of Camera_set_shake_from_distance swapped */
    F_POSW,      /* pos.w dropped */
    F_NOOFFZ,    /* off.z left out */
    F_RANDFIRST, /* rand before the allocator */
    F_YPLUS,     /* the height added */
    F_SHIFT13,   /* the horizontal shift 13 */
    F_NOMASK,    /* the record number not masked */
    F_STRAY,     /* a stray store */
    F_NFLAW
} Flaw;
static const char *const FLAW_NAME[F_NFLAW] = {"none", "y not halved", "radius >> 16", "height not halved", "spread 0x3F", "radius not zeroed", "radius zeroed per burst", "types swapped", "0x83 in burst 1",
                                               "sine and cosine swapped", "step 0x1000 >> n", "count 1 << n", "rand when none free", "constants swapped", "pos.w dropped", "off.z left out",
                                               "rand before allocator", "height added", "shift 13", "record number not masked", "stray store"};

static u32 cur_hi; /* the bits above the record number's 16 */

static void ev(int kind, long long a, long long b, long long c) {
    mevs[nmev].kind = kind;
    mevs[nmev].a = a;
    mevs[nmev].b = b;
    mevs[nmev].c = c;
    if (nmev < MAXEV - 1) {
        nmev++;
    }
}

/* one burst of the asm; `w` the window the writes go to (offsets from POOL); returns false when a write falls outside it */
typedef struct {
    int ai, ri;
    u32 amp, fp;
    u32 px, py, pz;
    Flaw f;
    int stray;
} St;

static void burst(u8 *w, St *s, int type, u32 count, s32 step, u32 hdr) {
    u32 i, r, ang = 0;
    int kind = (s->f == F_KINDS) ? (type == 5 ? 1 : 5) : type;
    u32 flag = (s->f == F_FLAG83 && type == 5) ? 0x83 : (type == 5 ? 0x80 : 0x83);
    u32 xo = type == 5 ? 0x38 : 0x1C;
    u32 amp_save = s->amp;

    for (i = 0; i < count; i++, ang += (u32)step) {
        u8 *fx = NULL;
        int got = 0;
        u32 k;
        s32 a, c, sn;
        u32 hx, hy, hz;

        if (s->f == F_RANDFIRST) {
            r = (s->ri < (int)(sizeof rands / sizeof rands[0])) ? rands[s->ri] : 0;
            ev(FTG_RAND, 0, 0, 0);
            s->ri++;
        } else {
            r = 0;
        }
        ev(FTG_31618, 0, 0, 0);
        k = (u32)s->ai++;
        if (k < sizeof avail / sizeof avail[0] && avail[k] && k < NSLOT) {
            fx = w + SLOT * k;
            got = 1;
        }
        if (!got && s->f != F_RANDNULL) {
            if (s->f == F_RANDFIRST) {
                /* the early draw is not undone: the log already holds it */
            }
            continue;
        }
        if (s->f != F_RANDFIRST) {
            r = (s->ri < (int)(sizeof rands / sizeof rands[0])) ? rands[s->ri] : 0;
            ev(FTG_RAND, 0, 0, 0);
            s->ri++;
        }
        if (!got) {
            continue;
        }
        fx[0] = (u8)kind; /* PS1-layout */
        fx[2] = (u8)flag; /* PS1-layout */
        fx[3] = 2; /* PS1-layout */
        a = (s32)(ang - (r & (s->f == F_MASK3F ? 0x3Fu : 0x1Fu)));
        if (hdr == 1 && s->f != F_NOAMP0) {
            s->amp = 0;
        }
        c = dcos(a);
        sn = dsin(a);
        ev(s->f == F_SINCOS ? FTG_RSIN : FTG_RCOS, a, 0, 0);
        {
            u32 hh = ((u32)((r & 0xFFu) + ((r >> 7) & 0xFFu)) - 0x100u) * (s->f == F_FPFULL ? s->fp : (s->fp >> 1));
            u32 sh = (s->f == F_SHIFT13) ? 13u : 12u;

            hx = s->px + (((u32)((s->f == F_SINCOS ? sn : c)) * s->amp) >> sh);
            hy = (s->f == F_YPLUS) ? s->py + (hh >> 8) : s->py - (hh >> 8);
            ev(s->f == F_SINCOS ? FTG_RCOS : FTG_RSIN, a, 0, 0);
            hz = s->pz + (((u32)((s->f == F_SINCOS ? c : sn)) * s->amp) >> 12);
        }
        put16(fx + xo, hx);
        put16(fx + xo + 2, hy);
        put16(fx + xo + 4, hz);
    }
    if (s->f == F_AMP0LOC && hdr == 1) {
        s->amp = amp_save;
    }
}

/* the asm over the case's RAM image `img` (start image) writing into `w` (the pool window) and logging the calls into mevs */
static void model(const u8 *img, u32 n, u32 m, u32 rec, u32 nodeoff_unused, u8 *w, Flaw f) {
    u32 slot = (f == F_NOMASK) ? (rec | cur_hi) : (rec & 0xFFFFu);
    u32 rb = (IDX + slot * 12u) % PS1_RAM_SIZE;
    u32 node = get32(img + rb + 8) & 0x1FFFFFu;
    const u8 *np = img + node;
    u32 wd = get32(np + 0x14); /* PS1-layout */
    St s;
    u8 pos[8];
    s32 step1, step2;
    u32 cnt, count;

    (void)nodeoff_unused;
    memset(&s, 0, sizeof s);
    s.f = f;
    s.amp = wd >> (f == F_AMP16 ? 16 : 17);
    s.fp = wd & 0xFFFFu;
    memcpy(pos, img + rb, 8);
    s.px = get16(pos) + get16(np + 0xC); /* PS1-layout */
    s.py = get16(pos + 2) + (u32)((s32)(s16)get16(np + 0xE) >> (f == F_NOHALF ? 0 : 1)); /* PS1-layout */
    s.pz = get16(pos + 4) + (f == F_NOOFFZ ? 0u : get16(np + 0x10)); /* PS1-layout */
    put16(pos, s.px);
    put16(pos + 2, s.py);
    put16(pos + 4, s.pz);
    if (f == F_POSW) {
        put16(pos + 6, 0);
    }
    ev(FTG_398F8, pack_pos(pos), 0x1E, (f == F_CONST) ? ((0x1388ll << 32) | 0x3E8u) : ((0x3E8ll << 32) | 0x1388u));
    step1 = 0x1000 >> (((n - ((f == F_STEPN) ? 0 : 1))) & 31);
    cnt = 1u << ((n - ((f == F_CNTN) ? 0 : 1)) & 31);
    step2 = 0x1000 >> (((m - ((f == F_STEPN) ? 0 : 1))) & 31);
    count = 1u << ((m - ((f == F_CNTN) ? 0 : 1)) & 31);
    if (f == F_CNTN) {
        cnt = 1u << (n & 31);
        count = 1u << (m & 31);
    }
    if (n != 0 && cnt != 0) {
        burst(w, &s, 5, cnt, step1, cnt == 1 ? 1u : 0u);
    }
    if (m != 0 && count != 0) {
        burst(w, &s, 1, count, step2, count == 1 ? 1u : 0u);
    }
    if (f == F_STRAY) {
        w[WIN - 1] ^= 1; /* a byte of the last slot nobody writes */
    }
}

static u32 rng_state = 0x37890u;
static u32 rng(void) { /* xorshift32, a fixed seed */
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static void fill_image(u32 seed) {
    u32 k, x = seed * 2654435761u + 1;

    for (k = 0; k < PS1_RAM_SIZE; k += 4) {
        x = x * 1664525u + 1013904223u;
        put32(base + k, x);
    }
}

static int same_evs(void) {
    int k;

    if (nev != nmev) {
        return 0;
    }
    for (k = 0; k < nev; k++) {
        if (evs[k].kind != mevs[k].kind || evs[k].a != mevs[k].a || evs[k].b != mevs[k].b || evs[k].c != mevs[k].c) {
            return 0;
        }
    }
    return 1;
}

static int rejected[F_NFLAW];
static int ncases, nsingle, nnone, nfull;
static long nevents;
static int hi_cases;

/* the result of the production run against the model of flaw f: RAM outside the window unchanged and the window equal to the model's, the same call sequence */
static int matches(u32 n, u32 m, u32 rec, Flaw f) {
    static u8 w[WIN];

    memcpy(w, base + POOL, WIN);
    nmev = 0;
    model(base, n, m, rec, 0, w, f);
    return same_evs() && memcmp(ps1ram + POOL, w, WIN) == 0;
}

static int outside_ok(void) {
    return memcmp(ps1ram, base, POOL) == 0 && memcmp(ps1ram + POOL + WIN, base + POOL + WIN, PS1_RAM_SIZE - POOL - WIN) == 0;
}

/* one case: slot, the node word at +0x14, n, m, the free-record pattern (0 all, 1 alternate, 2 random, 3 none), the high bits of the argument */
static int one_case(const char *what, u32 slot, u32 wd, u32 n, u32 m, int pat, u32 hi) {
    u32 k, node;
    int ok, f, out_ok;

    slot &= 0x7FFu;
    node = NODES + (slot & 0x1Fu) * 0x40u;
    put32(base + IDX + slot * 12u + 8, (1u << 31) | node);
    put32(base + node + 0x14, wd);
    for (k = 0; k < sizeof avail / sizeof avail[0]; k++) {
        avail[k] = pat == 0 ? 1 : pat == 1 ? (int)(k & 1) : pat == 3 ? 0 : (int)(rng() & 1);
    }
    for (k = 0; k < sizeof rands / sizeof rands[0]; k++) {
        rands[k] = rng();
    }
    memcpy(ps1ram, base, PS1_RAM_SIZE);
    ai = ri = nev = bad = 0;
    cur_hi = hi;
    ft_gen_hook = hook;
    ft_hook_debris = hook;
    __real_Stage_idx_debris((s32)n, (s32)m, (s32)(slot | hi)); /* hi: bits above the 16 the asm masks off */
    ft_gen_hook = NULL;
    ft_hook_debris = NULL;
    out_ok = outside_ok();
    ok = bad == 0 && out_ok && matches(n, m, slot, F_NONE);
    if (!ok) {
        fprintf(stderr, "Stage_idx_debris(%s): slot %u word 0x%X n %u m %u pat %d hi 0x%X: bad %d, outside %d, events %d (model %d)\n", what, slot, wd, n, m, pat, hi, bad, out_ok, nev, nmev);
        for (k = 0; k < (u32)nev && k < (u32)nmev; k++) {
            if (evs[k].kind != mevs[k].kind || evs[k].a != mevs[k].a || evs[k].b != mevs[k].b || evs[k].c != mevs[k].c) {
                fprintf(stderr, "  event %u: got kind %d a %llx b %llx c %llx, want kind %d a %llx b %llx c %llx\n", k, evs[k].kind, (unsigned long long)evs[k].a,
                        (unsigned long long)evs[k].b, (unsigned long long)evs[k].c, mevs[k].kind, (unsigned long long)mevs[k].a, (unsigned long long)mevs[k].b,
                        (unsigned long long)mevs[k].c);
                break;
            }
        }
    }
    ncases++;
    nevents += nev;
    if (n == 1 || m == 1) {
        nsingle++;
    }
    if (n == 0 && m == 0) {
        nnone++;
    }
    if (n > 1 && m > 1 && pat == 0) {
        nfull++;
    }
    if (hi != 0) {
        hi_cases++;
    }
    for (f = F_NONE + 1; f < F_NFLAW; f++) {
        if (!(out_ok && bad == 0 && matches(n, m, slot, (Flaw)f))) {
            rejected[f]++;
        }
    }
    return ok;
}

void functest_Stage_idx_debris(void) {
    static u8 saved[PS1_RAM_SIZE];
    static const u32 SLOTS[] = {0, 1, 0x123, 0x7FF};
    static const u32 WORDS[] = {0x00000000u, 0x00100064u, 0x0008002Au, 0x7FFFFFFFu, 0xFFFFFFFFu, 0x00060001u};
    u32 a, b, c, d, k;

    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    memset(rejected, 0, sizeof rejected);
    ncases = nsingle = nnone = nfull = hi_cases = 0;
    nevents = 0;

    /* 1. a literal case, worked out by hand: record 3 at (100, 200, 300, w), its node offsets (0x10, 0x20, 0x30), the word (8 << 17) | 100 (radius 8, height scatter 100); n = 1, m = 0: one record on
     *    the ring of a single piece, so the radius is 0; rand returns 0x25, the first slot is free. pos = (116, 200 + 0x20 / 2 = 216, 300 + 0x30 = 348); the height: (0x25 - 0x100) * 50 = -10950 = 0xFFFFD5BA, >> 8 =
     *    0xFFFFD5, 216 - 0xFFFFD5 = 0x103 (halfword); x = 116 + 0 = 0x74, z = 348 + 0 = 0x15C. Expected: the slot's bytes 5, 0, 0x80, 2 and the three halfwords at +0x38. */
    fill_image(1);
    put16(base + IDX + 3 * 12 + 0, 100);
    put16(base + IDX + 3 * 12 + 2, 200);
    put16(base + IDX + 3 * 12 + 4, 300);
    put32(base + IDX + 3 * 12 + 8, (1u << 31) | NODES);
    put16(base + NODES + 0xC, 0x10);
    put16(base + NODES + 0xE, 0x20);
    put16(base + NODES + 0x10, 0x30);
    put32(base + NODES + 0x14, (8u << 17) | 100u);
    memset(base + POOL, 0, SLOT);
    memcpy(ps1ram, base, PS1_RAM_SIZE);
    for (k = 0; k < sizeof avail / sizeof avail[0]; k++) {
        avail[k] = 1;
        rands[k] = 0x25;
    }
    ai = ri = nev = bad = 0;
    cur_hi = 0;
    ft_gen_hook = hook;
    ft_hook_debris = hook;
    __real_Stage_idx_debris(1, 0, 3);
    ft_gen_hook = NULL;
    ft_hook_debris = NULL;
    FT_CHECK(bad == 0 && nev == 5);
    FT_CHECK(evs[0].kind == FTG_398F8 && evs[0].b == 0x1E && evs[0].c == ((0x3E8ll << 32) | 0x1388));
    FT_CHECK((evs[0].a & 0xFFFF) == 116 && ((evs[0].a >> 16) & 0xFFFF) == 216 && ((evs[0].a >> 32) & 0xFFFF) == 348);
    FT_CHECK(evs[1].kind == FTG_31618 && evs[2].kind == FTG_RAND && evs[3].kind == FTG_RCOS && evs[3].a == -5 && evs[4].kind == FTG_RSIN && evs[4].a == -5);
    FT_CHECK(ps1ram[POOL + 0] == 5 && ps1ram[POOL + 1] == 0 && ps1ram[POOL + 2] == 0x80 && ps1ram[POOL + 3] == 2);
    FT_CHECK(get16(ps1ram + POOL + 0x38) == 0x74 && get16(ps1ram + POOL + 0x3A) == 0x103 && get16(ps1ram + POOL + 0x3C) == 0x15C);
    FT_CHECK(outside_ok());
    FT_CHECK(one_case("literal", 3, (8u << 17) | 100u, 1, 0, 0, 0));

    /* 2. the grid: n and m from 0 to 7, three free-record patterns, the node words, the records */
    fill_image(3);
    for (a = 0; a < 4; a++) {
        for (b = 0; b < 8; b++) {
            for (c = 0; c < 8; c++) {
                for (d = 0; d < 3; d++) {
                    FT_CHECK(one_case("grid", SLOTS[a], WORDS[(b + c + d + a) % (sizeof WORDS / sizeof WORDS[0])], b, c, (int)d, 0));
                }
            }
        }
        fill_image(10 + a);
    }
    /* high bits above the record number's 16 (the asm masks them) */
    for (k = 0; k < 120; k++) {
        FT_CHECK(one_case("grid, high bits", SLOTS[k % 4], WORDS[k % 6], 1 + (k % 4), k % 3, (int)(k % 3), 0x10000u << (k & 7u)));
    }

    /* 3. a seeded random sweep: random record, node word, n, m, pattern */
    for (k = 0; k < 1500; k++) {
        u32 r = rng();

        if (k % 300 == 0) {
            fill_image(100 + k);
        }
        FT_CHECK(one_case("random", r % 0x800u, rng(), (r >> 11) % 8u, (r >> 14) % 8u, (int)((r >> 17) % 4u), (r >> 20) % 5u == 0 ? (rng() & 0xFFFF0000u) : 0u));
    }

    /* 4. every flawed model must be rejected at least once */
    for (a = F_NONE + 1; a < F_NFLAW; a++) {
        if (rejected[a] == 0) {
            fprintf(stderr, "Stage_idx_debris: the flawed model \"%s\" was never rejected\n", FLAW_NAME[a]);
        }
        FT_CHECK(rejected[a] > 0);
    }
    FT_CHECK(nsingle > 50 && nnone > 5 && nfull > 100 && hi_cases > 100);
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
    fprintf(stderr, "Stage_idx_debris: %d cases (a single piece: %d, no bursts: %d, full pool: %d, %ld calls recorded)\n", ncases, nsingle, nnone, nfull, nevents);
}
