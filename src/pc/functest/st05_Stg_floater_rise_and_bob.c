/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, RAM offsets of the symbols and the constants of the asm. */
/* Equivalence test of `Stg_floater_rise_and_bob` of the st05 overlay (src/ovl/st05/stage_objects.c, MATCHING since m7-swfix16; the C symbol of the PC build is st05__Stg_floater_rise_and_bob; m7-card-t9zk): the per-frame step of
 * a stage object that rises (pos.y - 2; negative Y is up), bobs and spins, and is taken by the player's touch (a mode handler of St05_floater_mode_handlers, reached through Stg_floater_mode_step). The expectation comes from the original asm
 * (Stg_floater_rise_and_bob.s of the matching build), read instruction by instruction:
 *
 *   - the state byte +0xA: 0 = set the halfword +0xC0 to 0x3C, set bit 1 of the byte +0, state + 1, and go on as state 1; 1 = the halfword counter +0xC0 minus 1: not below zero: +0x16 minus 2,
 *     the word +0x20 = the halfword +0x46 << 12, and on to the touch test; below zero: the halfword +0x46 = 0x10, state + 1, the halfword +0x4E = the halfword +0x16 and +0xC0 = 0, and go on as
 *     state 2; 2 = the counter == 0x40 sets it to 0; the halfword +0x54 (when not 0) minus 0x10 and 0xFFF; +0x56 plus 0x20 and 0xFFF; +0x58 plus 0x10 and 0xFFF unless it is 0x400; +0x16 = +0x4E plus
 *     ((+0x46 * the halfword D_800BBCF8[counter]) >> 12), +0x20 = +0x46 << 12, the counter plus 1 and 0x3F; any other state: nothing;
 *   - then, for every state: dx = x - the player's x, dy = |y - the player's y|, dz = z - the player's z (the halfwords at +0x14, +0x16, +0x18 of both records, the player's record at
 *     Player_work); with dy < 0x80 and dx * dx + dz * dz < 0x400 (signed, 32 bits): Sound_queue_command(5, 0, 0), the byte +9 = 4, the halfword +0xA = 0.
 *
 * Sound_queue_command is a **recording double** (wraps.h: the generic hook `ft_gen_hook`, FTG_A008; the production sound request does not run). The expectation is `model()`, the asm in its order on the
 * same start image (the order of the loads is the asm's: they do not overlap the stores, since the record and the player's record are apart). Independent of the model: (1) **literal rows**: the
 * call list and the stores as numbers, the expected complete image = the initial image plus those stores, compared byte for byte with the C's result and the unflawed model's (a shared stray store
 * must be rejected); (2) every byte outside the record, the sound list and the table window is unchanged. Flawed models (a wrong limit, an unsigned or unreduced distance, a missed |dy|, the wrong
 * mask or step, a skipped fall-through, a wrong argument, a stray store, ...) run on the same cases and **must each be rejected** at least once. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include "ovl/st05obj.h"

#include <stdio.h>
#include <string.h>

void st05__Stg_floater_rise_and_bob(StgRec *obj);
_Static_assert(FT_SAME_TYPE(st05__Stg_floater_rise_and_bob, StgFn), "st05__Stg_floater_rise_and_bob vs StgFn");

#define O_PL 0x000B51B0u   /* Player_work, the player's record: the halfwords +0x14, +0x16, +0x18 */
#define O_TAB 0x000BBCF8u  /* D_800BBCF8, the s16 table the bob reads */
#define MAXCALL 4
#define K_STRAY 0x1F0010u

typedef struct {
    int n;
    long long a[MAXCALL][3];
} Log;
typedef struct {
    const char *name;
    u32 rec;     /* RAM offset of the record */
    u8 state;
    u16 cnt;     /* the halfword +0xC0 */
    s16 f54, f58, f46, f56, f4E;
    s16 dx, dy, dz; /* the object's position minus the player's, as the test sets them */
} Case;

enum {
    F_NONE, F_LIM_DY, F_LIM_D2, F_NO_ABS, F_DZ_FIELD, F_STEP_Y, F_MASK_54, F_MASK_56, F_58_NOSKIP, F_54_ALWAYS, F_NO_FALL0, F_NO_FALL1, F_CNT_RESET, F_SOUND_ARG, F_F09_3, F_KEEP_0A,
    F_BOB_SHIFT, F_Y_ADD, F_DX_ONLY, F_NO_OR2, F_STRAY, F_NFLAW
};
static const char *const FLAW_NAME[F_NFLAW] = {"none", "dy < 0x7F", "distance < 0x401", "dy not absolute", "dz against the player's y", "rise 3", "+0x54 masked 0x7FF", "+0x56 masked 0x7FF", "+0x58 stepped at 0x400",
                                               "+0x54 stepped at 0", "state 0 does not fall into 1", "state 1 does not fall into 2", "counter not reset at 0x40", "sound argument 6", "mode 3",
                                               "+0xA kept", "bob >> 11", "bob subtracted", "distance from dx only", "bit 1 not set", "stray RAM store"};

static u8 base_ram[PS1_RAM_SIZE], init_ram[PS1_RAM_SIZE], c_ram[PS1_RAM_SIZE], m_ram[PS1_RAM_SIZE], exp_ram[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE];
static Log c_log, m_log;
static Log *curlog;
static int flaw;
static int ncases, nlit;
static int rejected[F_NFLAW];

static u32 rng_state = 0x122C54u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static void p16(u8 *img, u32 off, u32 v) {
    u16 h = (u16)v;
    memcpy(img + off, &h, 2);
}
static void p32(u8 *img, u32 off, u32 v) {
    memcpy(img + off, &v, 4);
}
static u32 g16(const u8 *img, u32 off) {
    u16 v;
    memcpy(&v, img + off, 2);
    return v;
}
static s32 s16at(const u8 *img, u32 off) {
    return (s16)g16(img, off);
}

static long long gen(int kind, long long a, long long b, long long c) {
    if (kind == FTG_A008 && curlog->n < MAXCALL) {
        curlog->a[curlog->n][0] = a;
        curlog->a[curlog->n][1] = b;
        curlog->a[curlog->n][2] = c;
    }
    if (kind == FTG_A008) {
        curlog->n++;
    }
    return 0;
}

/* Stg_floater_rise_and_bob.s: the asm in its order on an image (the record at `r`, the player's record, the table) */
static void model(u8 *img, u32 r, Log *log) {
    u32 state = img[r + 0xA];
    s32 x, z, yy, px, pz, py, dx, dy, dz, cnt, t;
    s32 f58;

    curlog = log;
    log->n = 0;
    if (state == 0) {
        p16(img, r + 0xC0, 0x3C);
        img[r + 0] |= (flaw == F_NO_OR2) ? 0 : 2;
        img[r + 0xA] = (u8)(img[r + 0xA] + 1);
        if (flaw == F_NO_FALL0) {
            goto done;
        }
        state = 1;
    }
    if (state == 1) {
        t = (s32)(((u32)g16(img, r + 0xC0) - 1) & 0xFFFF);
        p16(img, r + 0xC0, (u32)t);
        if ((s16)t >= 0) { /* sll 16; bgez */
            p16(img, r + 0x16, g16(img, r + 0x16) - (flaw == F_STEP_Y ? 3 : 2));
            p32(img, r + 0x20, (u32)s16at(img, r + 0x46) << 12);
            goto done;
        }
        p16(img, r + 0x46, 0x10);
        img[r + 0xA] = (u8)(img[r + 0xA] + 1);
        p16(img, r + 0x4E, g16(img, r + 0x16));
        p16(img, r + 0xC0, 0);
        if (flaw == F_NO_FALL1) {
            goto done;
        }
        state = 2;
    }
    if (state == 2) {
        cnt = s16at(img, r + 0xC0);
        if (cnt == 0x40 && flaw != F_CNT_RESET) {
            p16(img, r + 0xC0, 0);
        }
        t = s16at(img, r + 0x54);
        if (t != 0 || flaw == F_54_ALWAYS) {
            p16(img, r + 0x54, ((u32)t - 0x10) & (flaw == F_MASK_54 ? 0x7FFu : 0xFFFu));
        }
        t = s16at(img, r + 0x58);
        p16(img, r + 0x56, (g16(img, r + 0x56) + 0x20) & (flaw == F_MASK_56 ? 0x7FFu : 0xFFFu));
        f58 = t;
        if (f58 != 0x400 || flaw == F_58_NOSKIP) {
            p16(img, r + 0x58, ((u32)f58 + 0x10) & 0xFFFu);
        }
        cnt = s16at(img, r + 0xC0);
        t = s16at(img, r + 0x46);
        t = t * s16at(img, O_TAB + 2 * (u32)cnt);
        p32(img, r + 0x20, (u32)s16at(img, r + 0x46) << 12);
        t = (flaw == F_BOB_SHIFT) ? (t >> 11) : (t >> 12);
        if (flaw == F_Y_ADD) {
            t = -t;
        }
        p16(img, r + 0x16, g16(img, r + 0x4E) + (u32)t);
        p16(img, r + 0xC0, (g16(img, r + 0xC0) + 1) & 0x3F);
    }
done:
    x = s16at(img, r + 0x14);
    yy = s16at(img, r + 0x16);
    z = s16at(img, r + 0x18);
    px = s16at(img, O_PL + 0x14);
    py = s16at(img, O_PL + 0x16);
    pz = s16at(img, O_PL + 0x18);
    dx = x - px;
    dy = yy - py;
    dz = z - pz;
    if (dy < 0 && flaw != F_NO_ABS) {
        dy = -dy;
    }
    if (flaw == F_DZ_FIELD) {
        dz = z - py;
    }
    {
        s32 lim_dy = (flaw == F_LIM_DY) ? 0x7F : 0x80;
        s32 lim_d2 = (flaw == F_LIM_D2) ? 0x401 : 0x400;
        s32 d2 = dx * dx + dz * dz;
        int in_dist;

        if (flaw == F_DX_ONLY) {
            d2 = dx * dx;
        }
        in_dist = d2 < lim_d2;

        if (dy < lim_dy && in_dist) {
            curlog->a[0][0] = (flaw == F_SOUND_ARG) ? 6 : 5;
            curlog->a[0][1] = 0;
            curlog->a[0][2] = 0;
            curlog->n = 1;
            img[r + 9] = (flaw == F_F09_3) ? 3 : 4;
            if (flaw != F_KEEP_0A) {
                p16(img, r + 0xA, 0);
            }
        }
    }
    if (flaw == F_STRAY) {
        img[K_STRAY] ^= 1;
    }
}

static void fill_case(const Case *c, u8 *img) {
    memcpy(img, base_ram, PS1_RAM_SIZE);
    img[c->rec + 0] = 0x80;
    img[c->rec + 0xA] = c->state;
    p16(img, c->rec + 0x56, (u16)c->f56);
    p16(img, c->rec + 0x4E, (u16)c->f4E);
    p16(img, c->rec + 0xC0, c->cnt);
    p16(img, c->rec + 0x54, (u16)c->f54);
    p16(img, c->rec + 0x58, (u16)c->f58);
    p16(img, c->rec + 0x46, (u16)c->f46);
    p16(img, O_PL + 0x14, 100);
    p16(img, O_PL + 0x16, 200);
    p16(img, O_PL + 0x18, (u16)-300);
    p16(img, c->rec + 0x14, (u16)(100 + c->dx));
    p16(img, c->rec + 0x16, (u16)(200 + c->dy));
    p16(img, c->rec + 0x18, (u16)(-300 + c->dz));
}

static void call_c(const Case *c) {
    curlog = &c_log;
    c_log.n = 0;
    ft_gen_hook = gen;
    st05__Stg_floater_rise_and_bob((StgRec *)(ps1ram + c->rec));
    ft_gen_hook = NULL;
    memcpy(c_ram, ps1ram, PS1_RAM_SIZE);
}

static int same_log(const Log *a, const Log *b) {
    int i, j;

    if (a->n != b->n) {
        return 0;
    }
    for (i = 0; i < a->n && i < MAXCALL; i++) {
        for (j = 0; j < 3; j++) {
            if (a->a[i][j] != b->a[i][j]) {
                return 0;
            }
        }
    }
    return 1;
}

/* one case: the C run, the unflawed model, and each flawed model on the same start image */
static void run_case(const Case *c) {
    int f;

    fill_case(c, init_ram);
    memcpy(ps1ram, init_ram, PS1_RAM_SIZE);
    call_c(c);
    flaw = F_NONE;
    memcpy(m_ram, init_ram, PS1_RAM_SIZE);
    model(m_ram, c->rec, &m_log);
    ncases++;
    if (memcmp(c_ram, m_ram, PS1_RAM_SIZE) != 0 || !same_log(&c_log, &m_log)) {
        fprintf(stderr, "Stg_floater_rise_and_bob: case %s: the C and the asm model differ\n", c->name);
        FT_CHECK(0);
    }
    FT_CHECK(memcmp(c_ram, m_ram, PS1_RAM_SIZE) == 0 && same_log(&c_log, &m_log));
    for (f = F_NONE + 1; f < F_NFLAW; f++) {
        Log fl;

        flaw = f;
        memcpy(m_ram, init_ram, PS1_RAM_SIZE);
        model(m_ram, c->rec, &fl);
        flaw = F_NONE;
        if (memcmp(c_ram, m_ram, PS1_RAM_SIZE) != 0 || !same_log(&c_log, &fl)) {
            rejected[f]++;
        }
    }
}

static const s16 TAB_PATTERN[8] = {0, 5, 11, 7, -3, -9, 2, 13};

static void randomize(Case *c) {
    static const u8 states[] = {0, 1, 2, 3, 0xFF, 1, 2, 2};
    static const u16 cnts[] = {0, 1, 2, 3, 0x3E, 0x3F, 0x40, 0x7FFF, 0x8000, 0xFFFF, 0x30, 0x10};
    static const s16 f54s[] = {0, 1, 0x10, 0x11, 0x800, 0x1000, -0x10, (s16)0x8000, 0x7FFF};
    static const s16 f58s[] = {0, 0x400, 0x3F0, 0x401, 0xFFF, -0x10, 0x1000, 0x7FFF};
    static const s16 f46s[] = {0, 0x10, 0x40, -0x32, 0x7FFF, (s16)0x8000, 3};
    static const s16 ds[] = {0, 1, -1, 5, -5, 15, 16, 17, -17, 22, 23, 24, 32, -32, 0x7F, 0x80, 0x81, -0x7F, -0x80, -0x81, 200, -200, 0x7000, -0x7000};

    c->state = states[rng() % sizeof states];
    c->cnt = cnts[rng() % (sizeof cnts / sizeof cnts[0])];
    if (c->state == 2 && c->cnt > 0x40 && c->cnt < 0xFFC0 && (rng() & 3)) {
        c->cnt &= 0x3F; /* the table window: the game keeps the counter in 0..0x40 */
    }
    c->f54 = f54s[rng() % (sizeof f54s / sizeof f54s[0])];
    c->f58 = f58s[rng() % (sizeof f58s / sizeof f58s[0])];
    c->f46 = f46s[rng() % (sizeof f46s / sizeof f46s[0])];
    c->f56 = (s16)rng();
    c->f4E = (s16)rng();
    c->dx = ds[rng() % (sizeof ds / sizeof ds[0])];
    c->dy = ds[rng() % (sizeof ds / sizeof ds[0])];
    c->dz = ds[rng() % (sizeof ds / sizeof ds[0])];
    c->name = "random";
}

static void sweep(int n) {
    int i;
    Case c;

    for (i = 0; i < n; i++) {
        static const u32 recs[] = {0x00150000u, 0x00150004u, 0x001FF000u, 0x00100008u};
        memset(&c, 0, sizeof c);
        c.rec = recs[rng() % 4];
        randomize(&c);
        /* a counter above 0x40 in state 2 reads RAM past the 64-entry table, which the base image holds randomly: both the C and the model read the same bytes */
        run_case(&c);
    }
}

/* literal rows: the expected stores as numbers, independent of the model */
typedef struct {
    u32 off, len;
    u32 val;
} St;
typedef struct {
    Case cs;
    int ncall;
    long long call[3];
    int nst;
    St st[8];
} Lit;

static void literal_rows(void) {
    /* the table: base_ram holds TAB_PATTERN[k & 7] * (k + 1) at entry k (functest_...() below); the player is at (100, 200, -300), the object at that plus (dx, dy, dz) */
    static const Lit rows[] = {
        /* state 3: nothing moves, the player in reach: the sound, +9 = 4, +0xA = 0 */
        {{.name = "touch, state 3", .rec = 0x150000u, .state = 3}, 1, {5, 0, 0}, 2, {{0x150009u, 1, 4}, {0x15000Au, 2, 0}}},
        {{.name = "dy 0x80 no touch", .rec = 0x150000u, .state = 3, .dy = 0x80}, 0, {0, 0, 0}, 0, {{0, 0, 0}}},
        {{.name = "dx 31 touch", .rec = 0x150000u, .state = 3, .dx = 31}, 1, {5, 0, 0}, 2, {{0x150009u, 1, 4}, {0x15000Au, 2, 0}}},
        {{.name = "dx 32 no touch", .rec = 0x150000u, .state = 3, .dx = 32}, 0, {0, 0, 0}, 0, {{0, 0, 0}}},
        {{.name = "dz -31 touch", .rec = 0x150000u, .state = 3, .dz = -31}, 1, {5, 0, 0}, 2, {{0x150009u, 1, 4}, {0x15000Au, 2, 0}}},
        {{.name = "dy -0x7F touch", .rec = 0x150000u, .state = 3, .dy = -0x7F}, 1, {5, 0, 0}, 2, {{0x150009u, 1, 4}, {0x15000Au, 2, 0}}},
        {{.name = "dy -0x80 no touch", .rec = 0x150000u, .state = 3, .dy = -0x80}, 0, {0, 0, 0}, 0, {{0, 0, 0}}},
        /* state 0 (y = 456, far away): +0xC0 = 0x3C then 0x3B, byte 0 |= 2 (0x80 -> 0x82), state 1, y - 2 = 454, +0x20 = 0x10 << 12 */
        {{.name = "state 0", .rec = 0x150000u, .state = 0, .cnt = 7, .f46 = 0x10, .dy = 0x100}, 0, {0, 0, 0}, 5,
         {{0x150000u, 1, 0x82}, {0x15000Au, 1, 1}, {0x1500C0u, 2, 0x3B}, {0x150016u, 2, 454}, {0x150020u, 4, 0x10000}}},
        /* state 1, counter 0: it wraps below zero: +0x46 = 0x10, state 2, +0x4E = y (456), counter 0; state 2 runs: +0x56 0x0FF0 + 0x20 -> 0x010; +0x58 0x400 stays; table[0] = 0: y = 456; +0x20 = 0x10000; counter 1 */
        {{.name = "state 1 wraps", .rec = 0x150000u, .state = 1, .f58 = 0x400, .f56 = 0x0FF0, .dy = 0x100}, 0, {0, 0, 0}, 7,
         {{0x15000Au, 1, 2}, {0x150046u, 2, 0x10}, {0x15004Eu, 2, 456}, {0x150056u, 2, 0x010}, {0x150016u, 2, 456}, {0x1500C0u, 2, 1}, {0x150020u, 4, 0x10000}}},
        /* state 2, counter 0x3F, +0x46 = 0x1000, +0x4E = 1000, +0x54 = 0x20 -> 0x10, +0x56 0x0FF0 -> 0x010, +0x58 0x3F0 -> 0x400: y = 1000 + ((0x1000 * 832) >> 12) = 1832, counter (0x3F + 1) & 0x3F = 0 */
        {{.name = "state 2 bob", .rec = 0x150000u, .state = 2, .cnt = 0x3F, .f54 = 0x20, .f58 = 0x3F0, .f46 = 0x1000, .f56 = 0x0FF0, .f4E = 1000, .dy = 0x800}, 0, {0, 0, 0}, 6,
         {{0x150054u, 2, 0x10}, {0x150056u, 2, 0x010}, {0x150058u, 2, 0x400}, {0x150016u, 2, 1832}, {0x150020u, 4, 0x1000000}, {0x1500C0u, 2, 0}}},
    };
    unsigned i, j;

    for (i = 0; i < sizeof rows / sizeof rows[0]; i++) {
        const Lit *l = &rows[i];
        Log lg;

        fill_case(&l->cs, init_ram);
        memcpy(exp_ram, init_ram, PS1_RAM_SIZE);
        for (j = 0; j < (unsigned)l->nst; j++) {
            if (l->st[j].len == 1) {
                exp_ram[l->st[j].off] = (u8)l->st[j].val;
            } else if (l->st[j].len == 2) {
                p16(exp_ram, l->st[j].off, l->st[j].val);
            } else {
                p32(exp_ram, l->st[j].off, l->st[j].val);
            }
        }
        memcpy(ps1ram, init_ram, PS1_RAM_SIZE);
        call_c(&l->cs);
        FT_CHECK(memcmp(c_ram, exp_ram, PS1_RAM_SIZE) == 0);
        FT_CHECK(c_log.n == l->ncall);
        if (l->ncall == 1) {
            FT_CHECK(c_log.a[0][0] == l->call[0] && c_log.a[0][1] == l->call[1] && c_log.a[0][2] == l->call[2]);
        }
        flaw = F_NONE;
        memcpy(m_ram, init_ram, PS1_RAM_SIZE);
        model(m_ram, l->cs.rec, &lg);
        FT_CHECK(memcmp(m_ram, exp_ram, PS1_RAM_SIZE) == 0);
        run_case(&l->cs); /* the flawed models on the literal rows too */
        nlit++;
    }
}

void functest_st05_Stg_floater_rise_and_bob(void) {
    unsigned i;

    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    for (i = 0; i < PS1_RAM_SIZE; i += 4) {
        u32 w = rng();

        memcpy(base_ram + i, &w, 4);
    }
    for (i = 0; i < 64; i++) {
        p16(base_ram, O_TAB + 2 * i, (u32)TAB_PATTERN[i & 7] * (i + 1));
    }
    literal_rows();
    sweep(6000);
    FT_CHECK(ft_gen_hook == NULL);
    printf("Stg_floater_rise_and_bob: %d cases (%d literal rows); flawed models rejected:", ncases, nlit);
    for (i = F_NONE + 1; i < F_NFLAW; i++) {
        printf(" %d", rejected[i]);
    }
    printf("\n");
    for (i = F_NONE + 1; i < F_NFLAW; i++) {
        if (rejected[i] == 0) {
            fprintf(stderr, "Stg_floater_rise_and_bob: the flawed model \"%s\" was never rejected\n", FLAW_NAME[i]);
        }
        FT_CHECK(rejected[i] > 0);
    }
    memcpy(ps1ram, keep_ram, PS1_RAM_SIZE);
}
