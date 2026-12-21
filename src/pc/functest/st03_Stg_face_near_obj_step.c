/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the fixture, record offsets, pool addresses and strides derived by hand from the asm and from Nearobj_lookup_id. */
/* Equivalence test of st03's `Stg_face_near_obj_step` (src/ovl/st03/forest_dialog_lead.c; m7-card-t9zz). Since m7-dualland1 the code is the C function St03_step_face_near_object (PC symbol
 * st03__St03_step_face_near_object), which this test drives, and Stg_face_near_obj_step is its [M42] dual entry (PS1_ENTRY_ALIAS ... FORWARD(St03_step_face_near_object): on PC the same function, checked
 * below). St03_step_face_near_object is entry 2 of the state-handler table St03_fast_walk_substate_handlers (the table holds 0x8010D404, the word after the `nop` that starts the asm) and
 * Stg_face_near_obj_step is called by Stg_roamer_frame when the stage is 5. The asm from 0x8010D404 (Stg_face_near_obj_step.s of the matching build's split), with R the record in a0:
 *   - s0 = R, s1 = R + 0x348; v0 = lbu R+0x0A [the state byte]: 0 goes to the start block, 1 straight to the common block, anything else (also 0x80..0xFF) returns with nothing read or written;
 *   - the start block: the byte +0x0A = state + 1 (= 1), the byte +0xAC = 0, the halfword +0x64 = 0x20; then the common block;
 *   - the common block: o = Nearobj_lookup_id(lb R+0x0C) (the object a near-object id names: the id's class picks the pool, its low bits the slot); the 8 bytes at o+0x14 are copied (lwl/lwr, then
 *     swl/swr) to R+0x354 (= s1+0xC); r = Bearing_step_yaw(R+0x14, R+0x354, lh R+0x56, lh R+0x64) (the copy is made BEFORE the call, the halfwords are read before it); then the halfword +0x56 =
 *     (lhu R+0x56 [read AFTER the call] + r) & 0xFFF.
 * Nothing else is read or written: no global, no scratchpad.
 *
 * Fixtures: a 0x400-byte record at O_REC (and at O_REC + 4: both word-aligned) full of sentinel bytes, the 2 MiB image and the scratchpad filled with a pattern, the position bytes of every pool
 * object the cases name written with values of their own. Nearobj_lookup_id and Pool_class_of_id are the real ones (the object address of each id is a literal table written by hand from the pools'
 * bases and strides, not computed by the code under test); Bearing_step_yaw is a recording double (wraps.h: the arguments as ps1ram offsets, the 8 bytes each vector argument points at, read at the
 * call), whose result comes from the case and which, when the case asks, overwrites the halfword +0x56 during the call (a read of +0x56 moved in front of the call shows). The expectation is
 * built by hand from the list above (`expect()`), and the whole 2 MiB and the scratchpad are compared. Cases: every id of `objs` (18 ids across all eight pools, slot 0, the last slots, the ids
 * 0x80..0xFF as negative bytes) x the states 0 and 1 x six (+0x56, +0x64, result, scribble) combinations; every state byte 2..255 (nothing happens, no call); a literal row table (written out
 * as numbers); the stray-store controls of the earlier tests. Hand mutants of the C that this test fails are listed in the commit that added it. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "ovl/stgrec.h"

#include <stdio.h>
#include <string.h>

void st03__St03_step_face_near_object(StgRec *rec);
void st03__Stg_face_near_obj_step(StgRec *rec);

#define O_REC 0x00124000u /* the record */
#define REC_LEN 0x400u
#define O_STATE 0x0Au
#define O_F0C 0x0Cu
#define O_POS 0x14u
#define O_F56 0x56u
#define O_F64 0x64u
#define O_FAC 0xACu
#define O_DST 0x354u

static u8 keep_ram[PS1_RAM_SIZE];
static u8 keep_scr[PS1_SCRATCH_SIZE];
static u8 want_ram[PS1_RAM_SIZE];

/* the near-object ids and the physical offsets of their objects, by hand: pool base + slot * record size (Nearobj_lookup_id's C and asm: class 0x00 Player_work stride 0x5F4 slots id&0xF; 0x10
 * Pool_child_effect_records 0x10C &0xF; 0x20 D_8009F108 0x3C0 &0x1F; 0x40 Pool_class40_records 0x5A4 &0x1F; 0x60 Pool_class60_records 0x10C &0x1F; 0x80 (and 0xA0) Pool_class80_records 0x48 &0x3F; 0xC0 Pool_classC0_records 0x24 &0x1F; 0xE0 Pool_classE0_records 0x50
 * &0x1F; the class of an id below 0x20 is id & 0x10, else id & 0xE0 with 0xA0 read as 0x80) */
typedef struct {
    u8 id;
    u32 obj;
} Obj;

static const Obj objs[] = {
    {0x00, 0xB51B0u},
    {0x03, 0xB51B0u + 3u * 0x5F4u},
    {0x0F, 0xB51B0u + 15u * 0x5F4u},
    {0x10, 0xBFB20u},
    {0x13, 0xBFB20u + 3u * 0x10Cu},
    {0x1F, 0xBFB20u + 15u * 0x10Cu},
    {0x20, 0x9F108u},
    {0x3F, 0x9F108u + 0x1Fu * 0x3C0u},
    {0x40, 0xC3580u},
    {0x5F, 0xC3580u + 0x1Fu * 0x5A4u},
    {0x60, 0x9CF88u},
    {0x7E, 0x9CF88u + 0x1Eu * 0x10Cu},
    {0x80, 0xA3B40u},
    {0x9F, 0xA3B40u + 0x1Fu * 0x48u},
    {0xA0, 0xA3B40u + 0x20u * 0x48u},
    {0xBF, 0xA3B40u + 0x3Fu * 0x48u},
    {0xC0, 0xA2D08u},
    {0xDF, 0xA2D08u + 0x1Fu * 0x24u},
    {0xE0, 0xBF118u},
    {0xFF, 0xBF118u + 0x1Fu * 0x50u},
};
#define NOBJ (sizeof objs / sizeof objs[0])

/* one case: the record's inputs and the double's behaviour */
typedef struct {
    const char *name;
    u32 base;      /* the record's offset */
    u8 state;
    u8 id;         /* the byte at +0x0C (read as a signed byte) */
    u16 f56;
    u16 f64;
    s32 ret;       /* what Bearing_step_yaw returns */
    int scribble;  /* 1: the double overwrites +0x56 with `scr` during the call */
    u16 scr;
    u32 obj;       /* the offset of the object the id names (0 if none is expected to be read) */
} Case;

/* what the double saw */
static struct {
    int calls;
    u32 a_off, b_off;
    s16 base;
    s32 lim;
    u8 a8[8], b8[8];
    s32 ret;
    int scribble;
    u16 scr;
    u32 rec;
} hk;

static s32 h_turn(SVECTOR *a, SVECTOR *b, s16 base, s32 lim) {
    hk.calls++;
    hk.a_off = (u32)((u8 *)a - ps1ram);
    hk.b_off = (u32)((u8 *)b - ps1ram);
    hk.base = base;
    hk.lim = lim;
    memcpy(hk.a8, a, 8);
    memcpy(hk.b8, b, 8);
    if (hk.scribble) {
        ps1ram[hk.rec + O_F56] = (u8)hk.scr;
        ps1ram[hk.rec + O_F56 + 1] = (u8)(hk.scr >> 8);
    }
    return hk.ret;
}

/* PS1-layout: a halfword at a record offset, little-endian byte by byte */
static u16 r16(const u8 *p) {
    return (u16)((u32)p[0] | ((u32)p[1] << 8)); /* PS1-layout */
}

static void w16(u8 *p, u16 v) {
    p[0] = (u8)v;        /* PS1-layout */
    p[1] = (u8)(v >> 8); /* PS1-layout */
}

static void fill_images(void) {
    u32 k;

    for (k = 0; k < PS1_RAM_SIZE; k++)
        ps1ram[k] = (u8)((k * 131u + 7u) >> 3);
    for (k = 0; k < PS1_SCRATCH_SIZE; k++)
        g_scratch[k] = (u8)(k * 29u + 3u);
}

/* the record: sentinels everywhere, then the case's fields; the pool objects' position bytes get values of their own */
static void setup(const Case *c) {
    u32 k, i;

    fill_images();
    for (k = 0; k < REC_LEN; k++)
        ps1ram[c->base + k] = (u8)(0xA5u ^ (k * 7u) ^ 0x10u);
    for (k = 0; k < NOBJ; k++)
        for (i = 0; i < 8; i++)
            ps1ram[objs[k].obj + O_POS + i] = (u8)(0x33u + objs[k].id * 5u + i * 29u);
    ps1ram[c->base + O_STATE] = c->state;
    ps1ram[c->base + O_F0C] = c->id;
    w16(ps1ram + c->base + O_F56, c->f56);
    w16(ps1ram + c->base + O_F64, c->f64);
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);
    memcpy(want_ram, ps1ram, PS1_RAM_SIZE);
}

/* the expectation, by hand, from the list in the header. Returns the limit the double must see (-1 when no call is expected) */
static int expect(const Case *c, u32 *lim_out, s16 *base_out) {
    u8 *w = want_ram + c->base;
    u16 f56_after;
    u32 i;

    if (c->state > 1)
        return 0;
    if (c->state == 0) {
        w[O_STATE] = 1;
        w[O_FAC] = 0;
        w16(w + O_F64, 0x20);
        *lim_out = 0x20;
    } else {
        *lim_out = (u32)(s32)(s16)c->f64;
    }
    *base_out = (s16)c->f56;
    for (i = 0; i < 8; i++)
        w[O_DST + i] = keep_ram[c->obj + O_POS + i];
    f56_after = c->scribble ? c->scr : c->f56;
    w16(w + O_F56, (u16)(((u32)f56_after + (u32)c->ret) & 0xFFFu));
    return 1;
}

static int image_ok(void) {
    return memcmp(ps1ram, want_ram, PS1_RAM_SIZE) == 0 && memcmp(g_scratch, keep_scr, PS1_SCRATCH_SIZE) == 0;
}

static void report(const Case *c, const char *why) {
    u32 k;

    fprintf(stderr, "st03 Stg_face_near_obj_step(%s) base 0x%X state 0x%02X id 0x%02X f56 0x%04X f64 0x%04X ret %d scr %d/0x%04X: %s\n", c->name, (unsigned)c->base, c->state, c->id, c->f56, c->f64,
            (int)c->ret, c->scribble, c->scr, why);
    for (k = 0; k < PS1_RAM_SIZE; k++)
        if (ps1ram[k] != want_ram[k]) {
            fprintf(stderr, "  ram byte 0x%X: got 0x%02X want 0x%02X\n", (unsigned)k, ps1ram[k], want_ram[k]);
            break;
        }
}

static int run_case(const Case *c) {
    int ok, calls;
    u32 lim = 0;
    s16 base = 0;
    u32 k;

    setup(c);
    calls = expect(c, &lim, &base);
    memset(&hk, 0, sizeof hk);
    hk.ret = c->ret;
    hk.scribble = c->scribble;
    hk.scr = c->scr;
    hk.rec = c->base;
    st03__St03_step_face_near_object((StgRec *)(ps1ram + c->base));
    ok = image_ok() && hk.calls == calls;
    if (!ok) {
        report(c, "image or call count differs");
        FT_CHECK(ok);
        return 0;
    }
    if (calls) {
        /* the double's arguments: the position at +0x14, the copy at +0x354, the halfwords read before the call, the 8 bytes it pointed at read at the call */
        ok = hk.a_off == c->base + O_POS && hk.b_off == c->base + O_DST && hk.base == base && (u32)hk.lim == lim;
        for (k = 0; k < 8; k++) {
            ok = ok && hk.a8[k] == keep_ram[c->base + O_POS + k];
            ok = ok && hk.b8[k] == keep_ram[c->obj + O_POS + k];
        }
        if (!ok)
            report(c, "the call's arguments differ");
    }
    FT_CHECK(ok);
    return ok;
}

/* written by hand: the numbers, not derived from expect() */
typedef struct {
    const char *name;
    u8 state, id;
    u16 f56, f64;
    s32 ret;
    int scribble;
    u16 scr;
    u32 obj;
    u8 new_state, new_ac;
    u16 new_f64, new_f56;
    s32 lim;
} Row;

static const Row rows[] = {
    /* state 0 (the start block): state 1, +0xAC 0, +0x64 = 0x20, the call gets 0x20 whatever +0x64 held; +0x56 = (0x0FFF + 1) & 0xFFF = 0 */
    {"state 0 wraps", 0, 0x00, 0x0FFF, 0x7777, 1, 0, 0, 0xB51B0u, 1, 0, 0x0020, 0x0000, 0x20},
    /* state 0, ret negative: (0x0005 - 7) & 0xFFF = 0xFFE */
    {"state 0 negative", 0, 0x13, 0x0005, 0x0001, -7, 0, 0, 0xBFB20u + 3u * 0x10Cu, 1, 0, 0x0020, 0x0FFE, 0x20},
    /* state 1: nothing before the call changes; +0x64 = 0x0100 is the limit; +0x56 = (0x0123 + 0x0100) & 0xFFF = 0x223 */
    {"state 1", 1, 0x40, 0x0123, 0x0100, 0x100, 0, 0, 0xC3580u, 1, 0xAC, 0x0100, 0x0223, 0x100},
    /* state 1, +0x64 negative as a signed halfword: the call gets -1 */
    {"state 1 limit -1", 1, 0xFF, 0x0800, 0xFFFF, 0x800, 0, 0, 0xBF118u + 0x1Fu * 0x50u, 1, 0xAC, 0xFFFF, 0x0000, -1},
    /* state 1, the double rewrites +0x56 during the call to 0x0F00: the sum uses it, (0x0F00 + 0x1100) & 0xFFF = 0 */
    {"state 1 scribble", 1, 0xA0, 0x0010, 0x0044, 0x1100, 1, 0x0F00, 0xA3B40u + 0x20u * 0x48u, 1, 0xAC, 0x0044, 0x0000, 0x44},
};

/* the state bytes other than 0 and 1: nothing is read or written */
static void run_other_states(u32 base) {
    u32 s;
    Case c;

    for (s = 2; s < 256; s++) {
        memset(&c, 0, sizeof c);
        c.name = "other state";
        c.base = base;
        c.state = (u8)s;
        c.id = objs[s % NOBJ].id;
        c.f56 = (u16)(s * 0x101u);
        c.f64 = (u16)(0xFFFFu - s);
        c.ret = (s32)s - 100;
        c.scribble = s & 1;
        c.scr = 0x0AAA;
        run_case(&c);
    }
}

void functest_st03_Stg_face_near_obj_step(void) {
    /* the dual entry is the body under a second name (FORWARD): one function */
    FT_CHECK(st03__Stg_face_near_obj_step == st03__St03_step_face_near_object);
    /* six combinations of (+0x56, +0x64, result, scribble): wrap, negative result, a full-range result, a scribbled +0x56, the signed-limit case and the limit's low bits */
    static const struct {
        u16 f56, f64;
        s32 ret;
        int scribble;
        u16 scr;
    } combos[6] = {
        {0x0FFF, 0x0020, 1, 0, 0},
        {0x0001, 0x7FFF, -2, 0, 0},
        {0xF005, 0x8000, 0x12345, 0, 0},
        {0x0800, 0x0000, 0x7FFFFFFF, 1, 0x0123},
        {0x0000, 0xFFFE, -0x1000, 1, 0xFFFF},
        {0x0ABC, 0x0101, 0x0544, 0, 0},
    };
    static const u32 bases[2] = {O_REC, O_REC + 4u};
    u32 r, b, o, s, k;
    Case c;

    ft_hook_Bearing_step_yaw = h_turn;

    for (r = 0; r < sizeof rows / sizeof rows[0]; r++) {
        const Row *w = &rows[r];

        memset(&c, 0, sizeof c);
        c.name = w->name;
        c.base = O_REC;
        c.state = w->state;
        c.id = w->id;
        c.f56 = w->f56;
        c.f64 = w->f64;
        c.ret = w->ret;
        c.scribble = w->scribble;
        c.scr = w->scr;
        c.obj = w->obj;
        /* the by-hand numbers must agree with expect() before the call is made */
        setup(&c);
        {
            u32 lim = 0;
            s16 base = 0;
            u8 *wb = want_ram + O_REC;

            expect(&c, &lim, &base);
            FT_CHECK(wb[O_STATE] == w->new_state);
            FT_CHECK(wb[O_FAC] == (w->state == 0 ? 0 : keep_ram[O_REC + O_FAC]));
            FT_CHECK(r16(wb + O_F64) == w->new_f64);
            FT_CHECK(r16(wb + O_F56) == w->new_f56);
            FT_CHECK((s32)lim == w->lim);
        }
        run_case(&c);
    }

    for (b = 0; b < 2; b++) {
        for (o = 0; o < NOBJ; o++)
            for (s = 0; s < 2; s++)
                for (k = 0; k < 6; k++) {
                    memset(&c, 0, sizeof c);
                    c.name = "ids x states x combos";
                    c.base = bases[b];
                    c.state = (u8)s;
                    c.id = objs[o].id;
                    c.obj = objs[o].obj;
                    c.f56 = combos[k].f56;
                    c.f64 = combos[k].f64;
                    c.ret = combos[k].ret;
                    c.scribble = combos[k].scribble;
                    c.scr = combos[k].scr;
                    run_case(&c);
                }
        run_other_states(bases[b]);
    }

    /* the stray-store controls: a store the C might make by mistake is rejected by the image check, the undone image accepted */
    memset(&c, 0, sizeof c);
    c.name = "control";
    c.base = O_REC;
    c.state = 0;
    c.id = 0x13;
    c.obj = objs[4].obj;
    c.f56 = 0x0123;
    c.f64 = 0x0456;
    c.ret = 5;
    FT_CHECK(run_case(&c));
    ps1ram[O_REC + 0xAB] ^= 1;
    FT_CHECK(!image_ok());
    ps1ram[O_REC + 0xAB] ^= 1;
    ps1ram[O_REC + 0x35C] ^= 1; /* the byte after the copy */
    FT_CHECK(!image_ok());
    ps1ram[O_REC + 0x35C] ^= 1;
    ps1ram[O_REC + 0x353] ^= 1; /* the byte before it */
    FT_CHECK(!image_ok());
    ps1ram[O_REC + 0x353] ^= 1;
    ps1ram[objs[4].obj + O_POS] ^= 1; /* the object is only read */
    FT_CHECK(!image_ok());
    ps1ram[objs[4].obj + O_POS] ^= 1;
    ps1ram[PS1_RAM_SIZE - 1] ^= 1;
    FT_CHECK(!image_ok());
    ps1ram[PS1_RAM_SIZE - 1] ^= 1;
    g_scratch[0x10] ^= 1;
    FT_CHECK(!image_ok());
    g_scratch[0x10] ^= 1;
    FT_CHECK(image_ok());

    ft_hook_Bearing_step_yaw = NULL;
    memset(ps1ram, 0, PS1_RAM_SIZE);
    memset(g_scratch, 0, PS1_SCRATCH_SIZE);
}
