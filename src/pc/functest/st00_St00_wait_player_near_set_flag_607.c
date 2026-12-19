/* Equivalence test of `St00_wait_player_near_set_flag_607` of the st00 overlay (src/ovl/st00/text_80111718.c, MATCHING since m7-swfix13; the C symbol of the PC build is
 * st00__St00_wait_player_near_set_flag_607): a stage-object state handler that fires when the player stands in a box around the record's point. The expectation comes from the original asm, read
 * instruction by instruction (St00_wait_player_near_set_flag_607.s of the matching build's split):
 *
 *   - the player's x, z and y halfwords (Player_work_pos, D_800B51C8, D_800B51C6, signed) minus the record's halfwords at +0x38, +0x3C and +0x3A, plus 0x3C
 *     (x, z) or 0xA (y), as an unsigned 32-bit number, must be at most 0x78, 0x78 and 0xAA (the tests are made in that order; none has a side effect);
 *   - if all three hold: scene flag 0x607 is set (bit 0 of the byte at Sce_flag + 0xC0), `Sound_queue_command_at(0x11E, record + 0x38)` writes the queue record
 *     (unless the write pointer Sound_queue_tail is the sentinel Effect_sprite_queue: byte 1, halfword 0x11E at +2, the words at record+0x38 and +0x3C at +4 and +8,
 *     pointer + 0x14), byte +0x0B = 0x10 and byte +0x08 += 1 (wraps at 0x100). Otherwise nothing at all.
 *
 * (1) Hand-derived fixtures: each is the initial image with only the listed stores applied (values written out from the case's literals and the initial
 * snapshot, never from the image after a call); the real C and the faithful `model()` each run on a copy of the initial image and both whole images must equal
 * the literal one. The edges of the three boxes are fixtures (the last value in, the first out, on both sides), and so are the wrap, the sentinel and a miss.
 * (2) `model()`, the asm's steps over a copy of ps1ram, for 6,000 seeded cases (the player inside, on an edge, just outside, far away, negative halfwords, the
 * sentinel, a wrapping counter), the paths counted; 11 model-only controls (a wrong limit, offset, id, value, test sense, a store left out) are each run through the
 * fixture runner and rejected by it, and by the first 300 sweep cases; a stray store in the expectation is rejected by the comparison. Synthetic data only. */
#include "functest.h"

#include "common.h"
#include "ovl/stgrec.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st00__St00_wait_player_near_set_flag_607(StgRec *a);

#define FLAG_OFF 0x000BE438u /* Sce_flag + 0xC0: the byte of the scene flag 0x607 */
#define QPTR_OFF 0x00098938u /* Sound_queue_tail: the queue write pointer, a PS1 address */
#define QBASE 0x000BE4F8u    /* Sound_command_queue: the request records */
#define QSENT 0x000BE6D8u    /* Effect_sprite_queue: the sentinel */
#define PX_OFF 0x000B51C4u   /* Player_work_pos */
#define PY_OFF 0x000B51C6u   /* D_800B51C6 */
#define PZ_OFF 0x000B51C8u   /* D_800B51C8 */
#define REC_A 0x001F0000u
#define KSEG0(off) (PS1_KSEG0_BASE + (off))

static u8 base[PS1_RAM_SIZE], expect[PS1_RAM_SIZE], saved[PS1_RAM_SIZE];

static u32 rd32(const u8 *p) {
    u32 v;
    memcpy(&v, p, 4);
    return v;
}
static void wr32(u8 *p, u32 v) {
    memcpy(p, &v, 4);
}
static void wr16(u8 *p, u16 v) {
    memcpy(p, &v, 2);
}
static s32 rds16(const u8 *p) {
    s16 v;
    memcpy(&v, p, 2);
    return v;
}

static unsigned g_wrong; /* the model-only control: 0 = the faithful model */

typedef struct {
    u32 rec;
    s16 px, py, pz; /* the player */
    s16 rx, ry, rz; /* the record's +0x38, +0x3A, +0x3C */
    u8 f08, f0b;
    u32 wptr;
} Case;

static void setup(u8 *ram, const Case *c) {
    wr16(ram + PX_OFF, (u16)c->px);
    wr16(ram + PY_OFF, (u16)c->py);
    wr16(ram + PZ_OFF, (u16)c->pz);
    wr16(ram + c->rec + 0x38, (u16)c->rx);
    wr16(ram + c->rec + 0x3A, (u16)c->ry);
    wr16(ram + c->rec + 0x3C, (u16)c->rz);
    ram[c->rec + 8] = c->f08;
    ram[c->rec + 0xB] = c->f0b;
    wr32(ram + QPTR_OFF, c->wptr);
}

static void model(u8 *img, const Case *c) {
    u32 rec = c->rec;
    u32 lim_x = g_wrong == 1 ? 0x77u : 0x78u;
    u32 lim_y = g_wrong == 2 ? 0xA9u : 0xAAu;
    u32 add_x = g_wrong == 3 ? 0x3Bu : 0x3Cu;
    u32 add_y = g_wrong == 4 ? 0xBu : 0xAu;
    u32 dx = (u32)(rds16(img + PX_OFF) - rds16(img + rec + (g_wrong == 5 ? 0x3A : 0x38)) + (s32)add_x);
    u32 dz = (u32)(rds16(img + PZ_OFF) - rds16(img + rec + 0x3C) + (s32)add_x);
    u32 dy = (u32)(rds16(img + PY_OFF) - rds16(img + rec + 0x3A) + (s32)add_y);
    u32 p, q;

    if (dx > lim_x || dz > lim_x || dy > lim_y)
        return;
    if (g_wrong != 6)
        img[FLAG_OFF] |= 1;
    p = rd32(img + QPTR_OFF);
    if (p != KSEG0(QSENT)) {
        q = p & PS1_RAM_MASK;
        img[q] = 1;
        wr16(img + q + 2, g_wrong == 7 ? 0x11Du : 0x11Eu);
        wr32(img + q + 4, rd32(img + rec + 0x38));
        wr32(img + q + 8, rd32(img + rec + 0x3C));
        wr32(img + QPTR_OFF, p + 0x14);
    }
    img[rec + 0xB] = g_wrong == 8 ? 0x11 : 0x10;
    img[rec + 8] = (u8)(img[rec + 8] + (g_wrong == 9 ? 2 : 1));
    if (g_wrong == 10)
        img[rec + 0xB] = img[rec + 8];
    if (g_wrong == 11)
        wr32(img + QPTR_OFF, p);
}

static void prepare(const Case *c) {
    memcpy(ps1ram, base, sizeof(base));
    setup(ps1ram, c);
}

static struct {
    unsigned in, out, edge_in, edge_out, sentinel, wrap, neg, far;
} cnt;

static int run_model_case(const Case *c) {
    prepare(c);
    memcpy(expect, ps1ram, sizeof(expect));
    st00__St00_wait_player_near_set_flag_607((StgRec *)(ps1ram + c->rec));
    model(expect, c);
    return memcmp(ps1ram, expect, sizeof(expect)) == 0;
}

/* ---- hand-derived fixtures ------------------------------------------------------------------------------------------------------------------------- */

/* Each fixture is an initial image (the pseudo-random background plus the case) and what the call must leave: the initial image with the listed stores applied.
 * The stores of a hit are written out from the case's own literal numbers (the halfwords x/y of the record's +0x38 word, z and the background's halfword at
 * +0x3E for the +0x3C word, the counter after the call, the queue slot at the case's pointer) and from the *initial* snapshot taken before any code ran; no value
 * is read from the image after the C or the model ran. Three results are compared for every fixture, each on the whole of ps1ram: the real C, the faithful
 * `model()` run on its own copy of the initial image, and this literal image. */
typedef struct {
    const char *name;
    Case c;
    int hit;     /* the player is inside the box */
    u8 f08_after; /* the record's +8 after a hit, by hand */
} Fx;

#define EDGE(name, px, py, pz, rx, ry, rz, hit) {name, {REC_A, px, py, pz, rx, ry, rz, 0x10, 0x55, KSEG0(QBASE)}, hit, 0x11}

static const Fx FIXTURES[] = {
    EDGE("centre", 100, 200, 300, 100, 200, 300, 1),
    EDGE("x dx=0 (px = rx - 0x3C)", 100 - 0x3C, 200, 300, 100, 200, 300, 1),
    EDGE("x dx=-1", 100 - 0x3D, 200, 300, 100, 200, 300, 0),
    EDGE("x dx=0x78 (px = rx + 0x3C)", 100 + 0x3C, 200, 300, 100, 200, 300, 1),
    EDGE("x dx=0x79", 100 + 0x3D, 200, 300, 100, 200, 300, 0),
    EDGE("z low edge", 100, 200, 300 - 0x3C, 100, 200, 300, 1),
    EDGE("z below", 100, 200, 300 - 0x3D, 100, 200, 300, 0),
    EDGE("z high edge", 100, 200, 300 + 0x3C, 100, 200, 300, 1),
    EDGE("z above", 100, 200, 300 + 0x3D, 100, 200, 300, 0),
    EDGE("y low edge (py = ry - 10)", 100, 200 - 10, 300, 100, 200, 300, 1),
    EDGE("y below", 100, 200 - 11, 300, 100, 200, 300, 0),
    EDGE("y high edge (py = ry + 0xA0)", 100, 200 + 0xA0, 300, 100, 200, 300, 1),
    EDGE("y above", 100, 200 + 0xA1, 300, 100, 200, 300, 0),
    EDGE("negative halfwords, inside", -0x4000, -0x2000, -0x6000, -0x4000 + 5, -0x2000 - 5, -0x6000 + 0x30, 1),
    EDGE("extreme halfwords: 0x7FFF - (-0x8000) wraps wide", 0x7FFF, 0, 0, -0x8000, 0, 0, 0),
    EDGE("extreme halfwords, -0x8000 - 0x7FFF", -0x8000, 0, 0, 0x7FFF, 0, 0, 0),
    /* a hit, the counter wraps to 0, the slot at QBASE + 0x28 */
    {"wrap", {REC_A, 0, 0, 0, 0, 0, 0, 0xFF, 0x00, KSEG0(QBASE + 0x28)}, 1, 0x00},
    /* a hit with the pointer at the sentinel: flag, +0x0B and +8 only */
    {"sentinel", {REC_A, 0, 0, 0, 0, 0, 0, 0x20, 0x00, KSEG0(QSENT)}, 1, 0x21},
    /* a miss: nothing changes */
    {"miss", {REC_A, 0x1000, 0, 0, 0, 0, 0, 0x20, 0x00, KSEG0(QSENT)}, 0, 0x20},
};
#define NFX ((unsigned)(sizeof(FIXTURES) / sizeof(FIXTURES[0])))

static u8 fx_init[PS1_RAM_SIZE], fx_lit[PS1_RAM_SIZE], fx_mod[PS1_RAM_SIZE];

/* the literal image of a fixture from `init`, the initial snapshot */
static void fixture_literal(u8 *lit, const u8 *init, const Fx *f) {
    const Case *c = &f->c;
    u32 rec = c->rec;

    memcpy(lit, init, PS1_RAM_SIZE);
    if (!f->hit)
        return;
    lit[FLAG_OFF] = (u8)(init[FLAG_OFF] | 1);
    lit[rec + 0xB] = 0x10;
    lit[rec + 8] = f->f08_after;
    if (c->wptr != KSEG0(QSENT)) {
        u32 q = c->wptr & PS1_RAM_MASK;
        u16 hi3e;

        memcpy(&hi3e, init + rec + 0x3E, 2);
        lit[q] = 1;
        wr16(lit + q + 2, 0x11E);
        wr32(lit + q + 4, (u32)(u16)c->rx | ((u32)(u16)c->ry << 16));
        wr32(lit + q + 8, (u32)(u16)c->rz | ((u32)hi3e << 16));
        wr32(lit + QPTR_OFF, c->wptr + 0x14);
    }
}

#define FX_C_OK 1u
#define FX_MODEL_OK 2u

/* One fixture. Returns FX_C_OK when the real C's whole image equals the literal one (only judged for the faithful model, wrong == 0: the controls do not
 * need the C) and FX_MODEL_OK when the model (with the control `wrong`) run on its own copy of the initial image equals the literal one. */
static unsigned fixture_run(const Fx *f, unsigned wrong) {
    unsigned r = 0;

    prepare(&f->c);
    memcpy(fx_init, ps1ram, sizeof(fx_init));
    fixture_literal(fx_lit, fx_init, f);
    memcpy(fx_mod, fx_init, sizeof(fx_mod));
    g_wrong = wrong;
    model(fx_mod, &f->c);
    g_wrong = 0;
    if (memcmp(fx_mod, fx_lit, sizeof(fx_lit)) == 0)
        r |= FX_MODEL_OK;
    if (wrong == 0) {
        st00__St00_wait_player_near_set_flag_607((StgRec *)(ps1ram + f->c.rec));
        if (memcmp(ps1ram, fx_lit, sizeof(fx_lit)) == 0)
            r |= FX_C_OK;
    }
    return r;
}

static int fixture_rows(void) {
    unsigned i;
    int bad = 0;

    for (i = 0; i < NFX; i++) {
        unsigned r = fixture_run(&FIXTURES[i], 0);

        if (!(r & FX_C_OK)) {
            fprintf(stderr, "st00 St00_wait_player_near_set_flag_607: the fixture \"%s\": the C differs from the literal image\n", FIXTURES[i].name);
            bad++;
        }
        if (!(r & FX_MODEL_OK)) {
            fprintf(stderr, "st00 St00_wait_player_near_set_flag_607: the fixture \"%s\": the model differs from the literal image\n", FIXTURES[i].name);
            bad++;
        }
    }
    return bad;
}

/* ---- the seeded cases -------------------------------------------------------------------------------------------------------------------------------- */

static u32 rng_state = 0x115D38u;
static u32 rnd(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

/* a value near a box edge: the centre plus or minus the half-width with a small jitter around the edge */
static s16 near_edge(s16 r, s32 half, s32 pre) {
    s32 side = (rnd() & 1) ? half : -half;
    s32 jit = (s32)(rnd() % 5u) - 2;

    return (s16)(r + side + jit + pre);
}

static void gen_case(Case *c) {
    u32 k = rnd() % 8;

    memset(c, 0, sizeof(*c));
    c->rec = (rnd() & 8) ? REC_A : 0x00180000u + (rnd() % 0x1000u) * 8;
    c->rx = (s16)rnd();
    c->ry = (s16)rnd();
    c->rz = (s16)rnd();
    c->f08 = (rnd() % 5 == 0) ? 0xFF : (u8)rnd();
    c->f0b = (u8)rnd();
    if (rnd() % 8 == 0)
        c->wptr = KSEG0(QSENT);
    else
        c->wptr = KSEG0(QBASE + 0x14 * (rnd() % 24u));
    switch (k) {
    case 0: /* centre, inside */
        c->px = (s16)(c->rx + (s32)(rnd() % 0x79u) - 0x3C);
        c->pz = (s16)(c->rz + (s32)(rnd() % 0x79u) - 0x3C);
        c->py = (s16)(c->ry + (s32)(rnd() % 0xABu) - 0xA);
        break;
    case 1: /* x on an edge, rest inside */
        c->px = near_edge(c->rx, 0x3C, 0);
        c->pz = (s16)(c->rz + (s32)(rnd() % 0x79u) - 0x3C);
        c->py = (s16)(c->ry + (s32)(rnd() % 0xABu) - 0xA);
        break;
    case 2: /* z on an edge, rest inside */
        c->px = (s16)(c->rx + (s32)(rnd() % 0x79u) - 0x3C);
        c->pz = near_edge(c->rz, 0x3C, 0);
        c->py = (s16)(c->ry + (s32)(rnd() % 0xABu) - 0xA);
        break;
    case 3: { /* y on an edge, rest inside: the y box is -10..+0xA0 around the record */
        s32 side = (rnd() & 1) ? -0xA : 0xA0;

        c->px = (s16)(c->rx + (s32)(rnd() % 0x79u) - 0x3C);
        c->pz = (s16)(c->rz + (s32)(rnd() % 0x79u) - 0x3C);
        c->py = (s16)(c->ry + side + (s32)(rnd() % 5u) - 2);
        break;
    }
    case 4: /* far away */
        c->px = (s16)rnd();
        c->py = (s16)rnd();
        c->pz = (s16)rnd();
        break;
    case 5: /* near on x/z, y far */
        c->px = (s16)(c->rx + (s32)(rnd() % 0x79u) - 0x3C);
        c->pz = (s16)(c->rz + (s32)(rnd() % 0x79u) - 0x3C);
        c->py = (s16)rnd();
        break;
    default: /* a little outside on one axis */
        c->px = (s16)(c->rx + (s32)(rnd() % 400u) - 200);
        c->pz = (s16)(c->rz + (s32)(rnd() % 400u) - 200);
        c->py = (s16)(c->ry + (s32)(rnd() % 400u) - 200);
        break;
    }
}

static void count_case(const Case *c) {
    s32 dx = c->px - c->rx + 0x3C, dz = c->pz - c->rz + 0x3C, dy = c->py - c->ry + 0xA;
    int hit = (u32)dx <= 0x78 && (u32)dz <= 0x78 && (u32)dy <= 0xAA;

    if (hit) {
        cnt.in++;
        if (dx == 0 || dx == 0x78 || dz == 0 || dz == 0x78 || dy == 0 || dy == 0xAA)
            cnt.edge_in++;
        if (c->wptr == KSEG0(QSENT))
            cnt.sentinel++;
        if (c->f08 == 0xFF)
            cnt.wrap++;
    } else {
        cnt.out++;
        if (dx == -1 || dx == 0x79 || dz == -1 || dz == 0x79 || dy == -1 || dy == 0xAB)
            cnt.edge_out++;
        if ((u32)dx > 0x7FFFFFFFu || (u32)dz > 0x7FFFFFFFu || (u32)dy > 0x7FFFFFFFu)
            cnt.neg++;
        if (dx > 0x400 || dx < -0x400)
            cnt.far++;
    }
}

#define NCASE 6000
#define NCTRL 300

static Case cases[NCASE];

void functest_st00_St00_wait_player_near_set_flag_607(void) {
    unsigned i, w;
    unsigned bad = 0;

    memcpy(saved, ps1ram, sizeof(saved));
    for (i = 0; i < sizeof(base); i++)
        base[i] = (u8)(rnd() >> 7);

    FT_CHECK(fixture_rows() == 0);

    /* the collateral-store control: a stray store in the expectation must be rejected by the whole-image comparison */
    {
        Case c = {REC_A, 100, 200, 300, 100, 200, 300, 0x10, 0x55, KSEG0(QBASE)};

        prepare(&c);
        memcpy(expect, ps1ram, sizeof(expect));
        st00__St00_wait_player_near_set_flag_607((StgRec *)(ps1ram + REC_A));
        model(expect, &c);
        FT_CHECK(memcmp(ps1ram, expect, sizeof(expect)) == 0);
        expect[0x123456] ^= 0x10;
        FT_CHECK(memcmp(ps1ram, expect, sizeof(expect)) != 0);
    }

    for (i = 0; i < NCASE; i++)
        gen_case(&cases[i]);

    /* the model-only controls: each fault is first run through the fixture runner (the model on the initial image against the literal image) and must be
     * rejected there; the first sweep cases (model against the C) must reject it too */
    for (w = 1; w <= 11; w++) {
        unsigned rejected = 0, fx_rejected = 0;

        for (i = 0; i < NFX; i++)
            if (!(fixture_run(&FIXTURES[i], w) & FX_MODEL_OK))
                fx_rejected++;
        if (fx_rejected == 0)
            fprintf(stderr, "st00 St00_wait_player_near_set_flag_607: the wrong model %u is not rejected by any fixture\n", w);
        FT_CHECK(fx_rejected > 0);

        for (i = 0; i < NCTRL; i++) {
            g_wrong = w;
            prepare(&cases[i]);
            memcpy(expect, ps1ram, sizeof(expect));
            st00__St00_wait_player_near_set_flag_607((StgRec *)(ps1ram + cases[i].rec));
            model(expect, &cases[i]);
            g_wrong = 0;
            if (memcmp(ps1ram, expect, sizeof(expect)) != 0)
                rejected++;
        }
        if (rejected == 0)
            fprintf(stderr, "st00 St00_wait_player_near_set_flag_607: the wrong model %u is not rejected by any of the first %d sweep cases\n", w, NCTRL);
        FT_CHECK(rejected > 0);
    }

    memset(&cnt, 0, sizeof(cnt));
    for (i = 0; i < NCASE; i++) {
        count_case(&cases[i]);
        if (!run_model_case(&cases[i])) {
            fprintf(stderr, "st00 St00_wait_player_near_set_flag_607: the sweep case %u differs (rec 0x%X p %d %d %d r %d %d %d)\n", i, cases[i].rec, cases[i].px, cases[i].py, cases[i].pz,
                    cases[i].rx, cases[i].ry, cases[i].rz);
            bad++;
        }
    }
    FT_CHECK(bad == 0);
    if (getenv("FT_COUNTS") != NULL)
        fprintf(stderr, "st00 St00_wait_player_near_set_flag_607: in %u out %u edge_in %u edge_out %u sentinel %u wrap %u neg %u far %u\n", cnt.in, cnt.out, cnt.edge_in, cnt.edge_out,
                cnt.sentinel, cnt.wrap, cnt.neg, cnt.far);
    FT_CHECK(cnt.in > 150 && cnt.out > 150 && cnt.edge_in > 150 && cnt.edge_out > 150 && cnt.sentinel > 150 && cnt.wrap > 150 && cnt.neg > 150 && cnt.far > 150);

    memcpy(ps1ram, saved, sizeof(saved));
}
