/* Equivalence test of `Stg_door_open_on_flag_7B1_at_tile`, the door's wait state, in its four copies with identical asm (tools/families.py; the symbols of the PC
 * build are st0e__, st13__, st14__ and st1a__Stg_door_open_on_flag_7B1_at_tile; src/ovl/st0e/text_80109094.c, st13/objects_and_actors.c, st14/stage_objects.c,
 * st1a/quad_actors_shutters.c; m7-demfunc1). The expectation comes from the original asm (Stg_door_open_on_flag_7B1_at_tile.s of the matching build's split, 0x74 bytes,
 * the same 29 instructions in every copy), read instruction by instruction:
 *
 *   - `Sce_flag_test(0x7B1)` (byte 0xF6 of Sce_flag, mask 0x40); zero returns at once;
 *   - `Map_cell_tile(Player_work_pos)` (the player's x/z point; the tile model below follows its asm); then the word at record+0x44 is loaded (lw, after the call, all
 *     32 bits) and compared with the returned tile (bne on the whole register); unequal returns;
 *   - equal: byte +8 = 2, byte +0xB = 0x10 (in the delay slot of the jal), `Sce_flag_set(0x7B2)` (sets bit 0x20 of byte 0xF6: 0x7B2 is outside every range that
 *     function follows), then `Sound_queue_command_at(0x105, record + 0x38)` (the queue write: unless the write pointer Sound_queue_tail is the sentinel Effect_sprite_queue, byte 1 at the
 *     pointer, the halfword 0x105 at +2, the words at record+0x38 and +0x3C at +4 and +8 (read after the earlier stores), the pointer + 0x14).
 *
 * The callees are the production C (Sce_flag_test, Map_cell_tile, Sce_flag_set, Sound_queue_command_at; each has its own test). Two independent expectations:
 * (1) literal rows: the initial image with only the listed stores applied (values written out by hand), compared with the whole of ps1ram and the scratchpad;
 * (2) `model()`, the asm's steps over copies of ps1ram and the scratchpad, for a seeded sweep (the flag on and off, the tile equal, unequal, equal only in its low
 * half, zero outside the map, the sentinel queue pointer, records whose +0x38 words lie on the scene flag byte the 0x7B2 store changes: the copy must see the
 * new bit, so Sce_flag_set must run before Sound_queue_command_at). Model-only controls (`g_wrong` 1..10) must each be rejected by a row or a sweep case. Every copy
 * runs every case. The test restores ps1ram and the scratchpad at its end and checks the restore byte for byte. Synthetic data only. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

void st0e__Stg_door_open_on_flag_7B1_at_tile(StgRec *rec);
void st13__Stg_door_open_on_flag_7B1_at_tile(StgRec *rec);
void st14__Stg_door_open_on_flag_7B1_at_tile(StgRec *rec);
void st1a__Stg_door_open_on_flag_7B1_at_tile(StgRec *rec);

typedef void (*DoorFn)(StgRec *);

#define FLAGS 0x000BE378u    /* Sce_flag: the scene flags */
#define QPTR_OFF 0x00098938u /* Sound_queue_tail: the queue write pointer, a PS1 address */
#define QBASE 0x000BE4F8u    /* Sound_command_queue: the request records */
#define QSENT 0x000BE6D8u    /* Effect_sprite_queue: the queue's sentinel */
#define PX_OFF 0x000B51C4u   /* Player_work_pos: the player's x; z at +4 */
#define TBASE 0x001C0000u    /* the tile table */
#define REC_A 0x001F0000u    /* a record clear of every other area */
#define REC_F (FLAGS + 0xF4u - 0x38u) /* a record whose +0x38 word holds the flag byte 0xF6 (the flags 0x7B0..0x7B7) as its byte 2 */
#define KSEG0(off) (PS1_KSEG0_BASE + (off))

static u8 base[PS1_RAM_SIZE], expect[PS1_RAM_SIZE], saved[PS1_RAM_SIZE];
static u8 sbase[PS1_SCRATCH_SIZE], sexpect[PS1_SCRATCH_SIZE], ssaved[PS1_SCRATCH_SIZE];

static u32 rd32(const u8 *p) {
    u32 v;
    memcpy(&v, p, 4);
    return v;
}
static void wr32(u8 *p, u32 v) {
    memcpy(p, &v, 4);
}
static u16 rd16(const u8 *p) {
    u16 v;
    memcpy(&v, p, 2);
    return v;
}
static void wr16(u8 *p, u16 v) {
    memcpy(p, &v, 2);
}

static unsigned g_wrong; /* the model-only control: 0 = the faithful model */

static void setflag(u8 *ram, u32 n, int on) {
    u8 m = (u8)(0x80u >> (n & 7));

    if (on)
        ram[FLAGS + (n >> 3)] |= m;
    else
        ram[FLAGS + (n >> 3)] &= (u8)~m;
}
static int flagset(const u8 *img, u32 n) {
    return (img[FLAGS + (n >> 3)] & (0x80u >> (n & 7))) != 0;
}

/* Map_cell_tile from its asm: the point's x and z halfwords in 512-unit cells after +0x8000, less the origin bytes of the scratchpad (0x40, 0x41), must be below
 * the map size (halfwords 0x44, 0x46); the result is the signed halfword at the table (the word at scratchpad 0x48) + 2 * (x + z * width), or 0 outside the map */
static s32 tile_model(const u8 *img, const u8 *sp) {
    u32 x = (u32)(((s32)(s16)rd16(img + PX_OFF) + 0x8000) >> 9) - sp[0x40]; /* PS1-layout: scratchpad map header */
    u32 z;
    u32 addr;

    if (!(x < rd16(sp + 0x44))) /* PS1-layout: scratchpad map header */
        return 0;
    z = (u32)(((s32)(s16)rd16(img + PX_OFF + 4) + 0x8000) >> 9) - sp[0x41]; /* PS1-layout: scratchpad map header */
    if (!(z < rd16(sp + 0x46))) /* PS1-layout: scratchpad map header */
        return 0;
    addr = rd32(sp + 0x48) + 2 * x + 2 * (z * rd16(sp + 0x44)); /* PS1-layout: scratchpad map header */
    return (s32)(s16)rd16(img + (addr & PS1_RAM_MASK));
}

/* the asm over copies of ps1ram (img) and the scratchpad (sp) for the record at `rec` */
static void model(u8 *img, const u8 *sp, u32 rec) {
    s32 tile;
    u32 w44;

    if (!flagset(img, g_wrong == 1 ? 0x7B2u : 0x7B1u))
        return;
    tile = tile_model(img, sp);
    w44 = rd32(img + rec + (g_wrong == 2 ? 0x40u : 0x44u));
    if (g_wrong == 3 ? (w44 & 0xFFFF) != ((u32)tile & 0xFFFF) : w44 != (u32)tile)
        return;
    if (g_wrong != 4)
        img[rec + 8] = 2;
    img[rec + 0xB] = g_wrong == 5 ? 0x11 : 0x10;
    if (g_wrong != 6 && g_wrong != 10)
        setflag(img, 0x7B2u, 1);
    {
        u32 p = rd32(img + QPTR_OFF);
        u32 pos = rec + (g_wrong == 7 ? 0x3Cu : 0x38u);

        if (p != KSEG0(QSENT)) {
            u32 q = p & PS1_RAM_MASK;

            img[q] = 1;
            wr16(img + q + 2, g_wrong == 8 ? 0x106 : 0x105);
            wr32(img + q + 4, rd32(img + pos));
            wr32(img + q + 8, rd32(img + pos + 4));
            wr32(img + QPTR_OFF, p + (g_wrong == 9 ? 0x10u : 0x14u));
        }
    }
    if (g_wrong == 10)
        setflag(img, 0x7B2u, 1); /* the flag set after the queue copy */
}

typedef struct {
    u32 rec;
    int f7b1, f7b2; /* the flags 0x7B1 and 0x7B2 before */
    int tile_eq;    /* 1: +0x44 = the tile; 2: only its low half equal; 0: something else */
    int sent;       /* the queue pointer is the sentinel */
    s16 px, pz;     /* the player's x and z */
    u8 ox, oz;      /* the map origin cell */
    u16 mw, mh;     /* the map size in cells */
    u32 qslot;      /* the queue record the pointer names (an offset into QBASE) */
} Case;

static void setup(u8 *ram, u8 *sp, const Case *c) {
    s32 t;

    wr16(ram + PX_OFF, (u16)c->px);
    wr16(ram + PX_OFF + 4, (u16)c->pz);
    sp[0x40] = c->ox; /* PS1-layout: scratchpad map header */
    sp[0x41] = c->oz; /* PS1-layout: scratchpad map header */
    wr16(sp + 0x44, c->mw); /* PS1-layout: scratchpad map header */
    wr16(sp + 0x46, c->mh); /* PS1-layout: scratchpad map header */
    wr32(sp + 0x48, KSEG0(TBASE)); /* PS1-layout: scratchpad map header */
    wr32(ram + QPTR_OFF, c->sent ? KSEG0(QSENT) : KSEG0(QBASE + c->qslot));
    setflag(ram, 0x7B1, c->f7b1);
    setflag(ram, 0x7B2, c->f7b2);
    t = tile_model(ram, sp);
    wr32(ram + c->rec + 0x44, c->tile_eq == 1 ? (u32)t : c->tile_eq == 2 ? (u32)t ^ 0x10000u : (u32)t + 1u);
}

static u32 rng_state = 0x7B1D00Fu;
static u32 rnd(void) { /* xorshift32, a fixed seed */
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static void fill(u32 seed) {
    u32 k, x = seed * 2654435761u + 7;

    for (k = 0; k < PS1_RAM_SIZE; k += 4) {
        x = x * 1664525u + 1013904223u;
        wr32(base + k, x);
    }
    for (k = 0; k < PS1_SCRATCH_SIZE; k += 4) {
        x = x * 1664525u + 1013904223u;
        wr32(sbase + k, x);
    }
}

/* the C on the prepared image; then expect/sexpect hold the start image for the caller's expectation */
static void run_c(DoorFn fn, u32 rec) {
    memcpy(ps1ram, base, PS1_RAM_SIZE);
    memcpy(g_scratch, sbase, PS1_SCRATCH_SIZE);
    fn((StgRec *)(ps1ram + rec));
    memcpy(expect, base, PS1_RAM_SIZE);
    memcpy(sexpect, sbase, PS1_SCRATCH_SIZE);
}
static int same(void) {
    return memcmp(ps1ram, expect, PS1_RAM_SIZE) == 0 && memcmp(g_scratch, sexpect, PS1_SCRATCH_SIZE) == 0;
}
static void report(const char *unit, const char *what) {
    u32 k;

    for (k = 0; k < PS1_RAM_SIZE; k++)
        if (ps1ram[k] != expect[k]) {
            fprintf(stderr, "%s Stg_door_open_on_flag_7B1_at_tile(%s): RAM byte 0x%X: got 0x%02X want 0x%02X\n", unit, what, (unsigned)k, ps1ram[k], expect[k]);
            return;
        }
    for (k = 0; k < PS1_SCRATCH_SIZE; k++)
        if (g_scratch[k] != sexpect[k]) {
            fprintf(stderr, "%s Stg_door_open_on_flag_7B1_at_tile(%s): scratchpad byte 0x%X: got 0x%02X want 0x%02X\n", unit, what, (unsigned)k, g_scratch[k], sexpect[k]);
            return;
        }
}

/* the rows: a map of 8 x 8 cells from origin (0, 0); the player at cell (1, 1) (x, z = -0x8000 + 0x200 + 0x10); the tile there: the halfword at TBASE + 2 * (1 + 8) */
static const struct {
    const char *name;
    Case c;
    int fires;  /* the stores happen */
} ROWS[] = {
    {"flag clear", {REC_A, 0, 0, 1, 0, -0x7DF0, -0x7DF0, 0, 0, 8, 8, 0x14}, 0},
    {"tile unequal", {REC_A, 1, 0, 0, 0, -0x7DF0, -0x7DF0, 0, 0, 8, 8, 0x14}, 0},
    {"tile equal in the low half only", {REC_A, 1, 0, 2, 0, -0x7DF0, -0x7DF0, 0, 0, 8, 8, 0x14}, 0},
    {"fires", {REC_A, 1, 0, 1, 0, -0x7DF0, -0x7DF0, 0, 0, 8, 8, 0x14}, 1},
    {"fires, 0x7B2 already set", {REC_A, 1, 1, 1, 0, -0x7DF0, -0x7DF0, 0, 0, 8, 8, 0x28}, 1},
    {"fires, the queue full (sentinel)", {REC_A, 1, 0, 1, 1, -0x7DF0, -0x7DF0, 0, 0, 8, 8, 0}, 1},
    {"fires outside the map (tile 0)", {REC_A, 1, 0, 1, 0, 0x7000, 0x7000, 0, 0, 8, 8, 0x3C}, 1},
    {"fires, the copied words on the flag byte", {REC_F, 1, 0, 1, 0, -0x7DF0, -0x7DF0, 0, 0, 8, 8, 0x50}, 1},
};
#define NROWS (sizeof ROWS / sizeof ROWS[0])

/* a literal row: the stores written out (+8 = 2, +0xB = 0x10, bit 0x20 of flag byte 0xF6, the queue record and the pointer) */
static int row_ok(DoorFn fn, unsigned k, unsigned wrong) {
    const Case *c = &ROWS[k].c;
    u32 rec = c->rec;

    fill(k + 1);
    wr16(base + TBASE + 2 * (1 + 8), 0x0123);
    setup(base, sbase, c);
    run_c(fn, rec);
    if (wrong) {
        g_wrong = wrong;
        model(expect, sexpect, rec);
        g_wrong = 0;
        return same();
    }
    if (ROWS[k].fires) {
        expect[rec + 8] = 2;
        expect[rec + 0xB] = 0x10;
        expect[FLAGS + 0xF6] |= 0x20;
        if (!c->sent) {
            u32 q = QBASE + c->qslot;

            expect[q] = 1;
            wr16(expect + q + 2, 0x105);
            wr32(expect + q + 4, rd32(expect + rec + 0x38)); /* after the flag store: on REC_F the word's byte 2 is the flag byte with bit 0x20 */
            wr32(expect + q + 8, rd32(expect + rec + 0x3C));
            wr32(expect + QPTR_OFF, KSEG0(q + 0x14));
        }
    }
    return same();
}

static void gen(Case *c) {
    u32 x = rnd();

    c->rec = (x & 7) == 0 ? REC_F : REC_A + 4 * ((x >> 3) & 0x3FF);
    c->f7b1 = ((x >> 13) & 3) != 0;
    c->f7b2 = (x >> 15) & 1;
    c->tile_eq = (int)((x >> 16) % 3) == 0 ? 0 : (int)((x >> 16) % 5) == 1 ? 2 : 1;
    c->sent = ((x >> 19) & 7) == 0;
    x = rnd();
    c->px = (s16)x;
    c->pz = (s16)(x >> 16);
    x = rnd();
    c->ox = (u8)(x & 0x7F);
    c->oz = (u8)((x >> 7) & 0x7F);
    c->mw = (u16)(1 + ((x >> 14) & 0x7F));
    c->mh = (u16)(1 + ((x >> 21) & 0x7F));
    c->qslot = 0x14 * ((rnd() >> 8) % 24);
}

#define NCASE 3000
#define NCTRL 300

static void run_family(const char *unit, DoorFn fn) {
    static Case cases[NCASE];
    unsigned k, w, bad = 0, fired = 0, eq = 0;

    /* 1. the literal rows, and the model on each row */
    for (k = 0; k < NROWS; k++) {
        int ok = row_ok(fn, k, 0);

        if (!ok)
            report(unit, ROWS[k].name);
        FT_CHECK(ok);
        memcpy(expect, base, PS1_RAM_SIZE);
        memcpy(sexpect, sbase, PS1_SCRATCH_SIZE);
        model(expect, sexpect, ROWS[k].c.rec);
        FT_CHECK(memcmp(ps1ram, expect, PS1_RAM_SIZE) == 0);
    }

    /* 2. the seeded sweep against the model (the tile table random, so the tile is any halfword inside the map) */
    rng_state = 0x7B1D00Fu;
    for (k = 0; k < NCASE; k++)
        gen(&cases[k]);
    for (k = 0; k < NCASE; k++) {
        fill(1000 + k);
        setup(base, sbase, &cases[k]);
        run_c(fn, cases[k].rec);
        model(expect, sexpect, cases[k].rec);
        if (!same()) {
            report(unit, "sweep");
            bad++;
        }
        if (memcmp(expect, base, PS1_RAM_SIZE) != 0)
            fired++;
        if (cases[k].tile_eq == 1)
            eq++;
    }
    FT_CHECK(bad == 0);
    FT_CHECK(fired > NCASE / 4 && eq > NCASE / 3);

    /* 3. the model-only controls: each wrong model is rejected by a row or one of the first sweep cases */
    for (w = 1; w <= 10; w++) {
        unsigned rejected = 0;

        for (k = 0; k < NROWS; k++)
            if (!row_ok(fn, k, w))
                rejected++;
        for (k = 0; k < NCTRL; k++) {
            fill(1000 + k);
            setup(base, sbase, &cases[k]);
            run_c(fn, cases[k].rec);
            g_wrong = w;
            model(expect, sexpect, cases[k].rec);
            g_wrong = 0;
            if (!same())
                rejected++;
        }
        if (rejected == 0)
            fprintf(stderr, "%s Stg_door_open_on_flag_7B1_at_tile: the wrong model %u is not rejected\n", unit, w);
        FT_CHECK(rejected > 0);
    }
    /* the order control: the flag store after the queue copy is rejected by the row whose copied words lie on the flag byte */
    FT_CHECK(!row_ok(fn, 7, 10));
}

static void run_unit(const char *unit, DoorFn fn) {
    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    memcpy(ssaved, g_scratch, PS1_SCRATCH_SIZE);
    run_family(unit, fn);
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
    memcpy(g_scratch, ssaved, PS1_SCRATCH_SIZE);
    FT_CHECK(memcmp(ps1ram, saved, PS1_RAM_SIZE) == 0 && memcmp(g_scratch, ssaved, PS1_SCRATCH_SIZE) == 0);
}

void functest_st0e_Stg_door_open_on_flag_7B1_at_tile(void) {
    run_unit("st0e", st0e__Stg_door_open_on_flag_7B1_at_tile);
}
void functest_st13_Stg_door_open_on_flag_7B1_at_tile(void) {
    run_unit("st13", st13__Stg_door_open_on_flag_7B1_at_tile);
}
void functest_st14_Stg_door_open_on_flag_7B1_at_tile(void) {
    run_unit("st14", st14__Stg_door_open_on_flag_7B1_at_tile);
}
void functest_st1a_Stg_door_open_on_flag_7B1_at_tile(void) {
    run_unit("st1a", st1a__Stg_door_open_on_flag_7B1_at_tile);
}
