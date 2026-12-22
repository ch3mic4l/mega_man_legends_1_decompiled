/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the fixture, record and object field offsets, pool addresses and strides derived by hand from the asm and from Nearobj_lookup_id. */
/* Retained equivalence test of `St1d_path_wait_link_fa7_then_anim_3` (MATCHING since 8f0b88b2e7; the test was written when it was FUNCTIONAL) of the st1d overlay (src/ovl/st1d/stage_entry_and_path_actor.c; the C symbol of the PC build is st1d__St1d_path_wait_link_fa7_then_anim_3): the "partner stops" step of an
 * st1d record. The asm (St1d_path_wait_link_fa7_then_anim_3.s of the matching build's split, 400 bytes), in order; R = a0, the record; "obj(i)" = Nearobj_lookup_id(i), the near-object entry an id names; "sound(p)" =
 * Sound_queue_command_at(0x1C5, p); "gen(R)" = Actor_anim_select_yaw_pose(R, 3, 0) (the generic hook FTG_22A8):
 *   - if (lb R+0xA6 & 8) sound(R+0x14);
 *   - m = (s8)R+0xA7; if (m != -1) return;
 *   - R+0x0C &= 0xFE; id = lbu R+0x43A; if ((s8)R+0x0E == id || (s8)R+0x0D == id):
 *       o = obj(id); if (o+0xA6 & 8) sound(o+0x14); if ((s8)o+0xA7 != m) return;
 *       R+0xAC = 3; gen(R); h(R+0x430) = 0; h(R+0x44) <<= 1; h(R+0x426) <<= 1; o+0x0E &= 0xBF; R+0x0B += 1; R+0x0C |= 0x80;
 *       if ((s8)R+0x0E == lbu R+0x43A (reloaded)) { o2 = obj((s8)R+0x0D); o2+0x0E &= 0xFB }
 *   - else: R+0xAC = 3; gen(R); h(R+0x430) = 0; h(R+0x44) <<= 1; R+0x0B += 1; R+0x0C |= 0x80; h(R+0x426) <<= 1 (no obj() call).
 *
 * Fixtures: the record at O_REC, the 2 MiB image filled with a pattern, the fields of every object a case names written with values of its own. Nearobj_lookup_id is the real one (the object
 * address of each id is a literal table written by hand from the pools' bases and strides, not computed by the code under test); Sound_queue_command_at and Actor_anim_select_yaw_pose are recorded by their hooks
 * with the registers at the call and, for the generic one, a snapshot of the bytes the asm writes (so the order against the call is pinned). The expectation is `model()`, the asm above on an
 * image of ps1ram; the whole 2 MiB must equal it, and the events must be the model's, in order. Cases: literal rows read straight from the list above; a random sweep over the ids (a
 * pool id below 0x80, the ids 0x80..0xFF as negative bytes against the unsigned byte 0x43A), the mark (mostly 0xFF), and the object bytes. Model-only controls (each must differ from the asm
 * model on at least three cases) are listed at `model()`. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "ovl/stgrec.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st1d__St1d_path_wait_link_fa7_then_anim_3(u8 *rec);

#define O_REC 0x00124000u /* the record: a synthetic offset in ps1ram, clear of every pool */
#define NFLAW 18
#define MAXEV 8

static u8 pat_ram[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE], img[PS1_RAM_SIZE], alt[PS1_RAM_SIZE];

/* an event of the callees, in the order of the calls: kind 0 = sound(a), 1 = gen(a, b, c) with the snapshot of the bytes the asm writes */
typedef struct {
    u32 kind, a, b, c;
    u8 snap[12];
} Ev;

static Ev real_ev[MAXEV + 1];
static int real_n, extra;

/* the ids and the physical offsets of their objects, by hand: pool base + slot * record size (class 0x00 0xB51B0 stride 0x5F4; 0x10 0xBFB20 0x10C; 0x20 0x9F108 0x3C0; 0x40 0xC3580 0x5A4;
 * 0x60 0x9CF88 0x10C; 0x80 and 0xA0 0xA3B40 0x48; 0xC0 0xA2D08 0x24; 0xE0 0xBF118 0x50) */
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
#define NLOW 12u /* the first 12 entries have ids below 0x80: the only ones the asm can pass to Nearobj_lookup_id */

static u32 objof(u8 id) {
    unsigned i;

    for (i = 0; i < NOBJ; i++)
        if (objs[i].id == id)
            return objs[i].obj;
    return 0;
}

/* the fixture's byte and halfword accessors: ram offsets are PS1 layout */
static u8 *at(u8 *im, u32 off) {
    return im + off; /* PS1-layout */
}

static u8 rd8(u8 *im, u32 off) {
    return at(im, off)[0];
}

static void wr8(u8 *im, u32 off, u8 v) {
    at(im, off)[0] = v;
}

static u16 rd16(u8 *im, u32 off) {
    u8 *p = at(im, off);

    return (u16)(p[0] | ((u32)p[1] << 8)); /* PS1-layout */
}

static void put16(u8 *im, u32 off, u16 v) {
    wr8(im, off, (u8)v);
    wr8(im, off + 1u, (u8)(v >> 8));
}

/* the bytes the asm writes, as they stand now: R+0x0B, +0x0C, +0xAC, +0x430..31, +0x44..45, +0x426..27, and the byte +0x0E of the object the equal branch names (0 on the other branch) */
static void snapshot(u8 *im, u8 *s) {
    u32 id = rd8(im, O_REC + 0x43Au);
    int eq = (s8)rd8(im, O_REC + 0xEu) == (int)id || (s8)rd8(im, O_REC + 0xDu) == (int)id;

    /* PS1-layout: s[0..11] is a plain snapshot buffer, not a record */
    s[0] = rd8(im, O_REC + 0xBu);
    s[1] = rd8(im, O_REC + 0xCu);
    s[2] = rd8(im, O_REC + 0xACu);
    s[3] = rd8(im, O_REC + 0x430u);
    s[4] = rd8(im, O_REC + 0x431u);
    s[5] = rd8(im, O_REC + 0x44u);
    s[6] = rd8(im, O_REC + 0x45u);
    s[7] = rd8(im, O_REC + 0x426u);
    s[8] = rd8(im, O_REC + 0x427u);
    s[9] = eq && objof((u8)id) ? rd8(im, objof((u8)id) + 0xEu) : 0;
    s[10] = 0;
    s[11] = 0;
}

static void push_ev(Ev *ev, int *n, u32 kind, u32 a, u32 b, u32 c, u8 *im) {
    if (*n < MAXEV) {
        memset(&ev[*n], 0, sizeof ev[*n]);
        ev[*n].kind = kind;
        ev[*n].a = a;
        ev[*n].b = b;
        ev[*n].c = c;
        if (kind == 1)
            snapshot(im, ev[*n].snap);
    }
    (*n)++;
}

static void h_sound(s16 id, void *pos) {
    push_ev(real_ev, &real_n, 0, (u32)((const u8 *)pos - ps1ram), (u32)(u16)id, 0, ps1ram);
}

static long long gen(int kind, long long a, long long b, long long c) {
    if (kind == FTG_22A8) {
        push_ev(real_ev, &real_n, 1, (u32)((const u8 *)(intptr_t)a - ps1ram), (u32)b, (u32)c, ps1ram);
        return 0;
    }
    extra++;
    return 0;
}

typedef struct {
    u8 a6, a7, c, d, e, id, b, ac; /* R+0xA6, +0xA7, +0x0C, +0x0D, +0x0E, +0x43A, +0x0B, +0xAC */
    u16 h44, h426, h430;           /* R+0x44, +0x426, +0x430 */
    u8 oa6, oa7, oe, o2e;          /* the object of id: +0xA6, +0xA7, +0x0E; the object of R+0x0D: +0x0E (written first) */
} In;

static void sound_ev(Ev *ev, int *n, u32 pos, int id) {
    push_ev(ev, n, 0, pos, (u32)id, 0, NULL);
}

static void gen_ev(Ev *ev, int *n, u32 b, u8 *im) {
    push_ev(ev, n, 1, O_REC, b, 0, im);
}

/* the asm on the image `im`; flaw 0 is the asm, 1.. the model-only controls: 1 own sound test is & 4, 2 the mark test is "negative" instead of "not -1", 3 the equal test reads only R+0x0D,
 * 4 R+0xAC stored after the call, 5 R+0x44 shifted by 2, 6 R+0x430 not cleared, 7 the object's mask is 0xFB, 8 the second object is obj(R+0x0E), 9 the second object is not written, 10 R+0x0C
 * not masked, 11 the object's mark is not tested, 12 the object's sound test is & 4, 13 the object's sound position is +0x10, 14 the own sound position is +0x10, 15 the else branch's call
 * has b = 2, 16 the else branch does not shift R+0x426, 17 R+0x0B += 2, 18 the equality is between the sign-extended id and the sign-extended byte. */
static void model(u8 *im, unsigned flaw, Ev *ev, int *nev) {
    u32 id = rd8(im, O_REC + 0x43Au);
    int mark, eq;
    u32 o, o2;

    *nev = 0;
    if (rd8(im, O_REC + 0xA6u) & (flaw == 1 ? 4 : 8))
        sound_ev(ev, nev, O_REC + (flaw == 14 ? 0x10u : 0x14u), 0x1C5);
    mark = (s8)rd8(im, O_REC + 0xA7u);
    if (flaw == 2 ? mark >= 0 : mark != -1)
        return;
    if (flaw != 10)
        wr8(im, O_REC + 0xCu, rd8(im, O_REC + 0xCu) & 0xFE);
    if (flaw == 18)
        eq = (s8)rd8(im, O_REC + 0xEu) == (s8)id || (s8)rd8(im, O_REC + 0xDu) == (s8)id;
    else if (flaw == 3)
        eq = (s8)rd8(im, O_REC + 0xDu) == (int)id;
    else
        eq = (s8)rd8(im, O_REC + 0xEu) == (int)id || (s8)rd8(im, O_REC + 0xDu) == (int)id;
    if (eq) {
        o = objof((u8)id);
        if (rd8(im, o + 0xA6u) & (flaw == 12 ? 4 : 8))
            sound_ev(ev, nev, o + (flaw == 13 ? 0x10u : 0x14u), 0x1C5);
        if (flaw != 11 && (s8)rd8(im, o + 0xA7u) != mark)
            return;
        if (flaw != 4)
            wr8(im, O_REC + 0xACu, 3);
        gen_ev(ev, nev, 3, im);
        if (flaw == 4)
            wr8(im, O_REC + 0xACu, 3);
        if (flaw != 6)
            put16(im, O_REC + 0x430u, 0);
        put16(im, O_REC + 0x44u, (u16)(rd16(im, O_REC + 0x44u) << (flaw == 5 ? 2 : 1)));
        put16(im, O_REC + 0x426u, (u16)(rd16(im, O_REC + 0x426u) << 1));
        wr8(im, o + 0xEu, rd8(im, o + 0xEu) & (flaw == 7 ? 0xFB : 0xBF));
        wr8(im, O_REC + 0xBu, (u8)(rd8(im, O_REC + 0xBu) + (flaw == 17 ? 2 : 1)));
        wr8(im, O_REC + 0xCu, rd8(im, O_REC + 0xCu) | 0x80);
        if (flaw == 18 ? (s8)rd8(im, O_REC + 0xEu) == (s8)rd8(im, O_REC + 0x43Au) : (s8)rd8(im, O_REC + 0xEu) == (int)rd8(im, O_REC + 0x43Au)) {
            if (flaw != 9) {
                o2 = objof(rd8(im, O_REC + (flaw == 8 ? 0xEu : 0xDu)));
                wr8(im, o2 + 0xEu, rd8(im, o2 + 0xEu) & 0xFB);
            }
        }
    } else {
        wr8(im, O_REC + 0xACu, 3);
        gen_ev(ev, nev, flaw == 15 ? 2 : 3, im);
        if (flaw != 6)
            put16(im, O_REC + 0x430u, 0);
        put16(im, O_REC + 0x44u, (u16)(rd16(im, O_REC + 0x44u) << (flaw == 5 ? 2 : 1)));
        wr8(im, O_REC + 0xBu, (u8)(rd8(im, O_REC + 0xBu) + (flaw == 17 ? 2 : 1)));
        wr8(im, O_REC + 0xCu, rd8(im, O_REC + 0xCu) | 0x80);
        if (flaw != 16)
            put16(im, O_REC + 0x426u, (u16)(rd16(im, O_REC + 0x426u) << 1));
    }
}

static int same_ev(const Ev *x, int nx, const Ev *y, int ny) {
    int i;

    if (nx != ny)
        return 0;
    for (i = 0; i < nx && i < MAXEV; i++)
        if (memcmp(&x[i], &y[i], sizeof x[i]) != 0)
            return 0;
    return 1;
}

static int run_case(const char *what, const In *in, unsigned seen[NFLAW + 2], int want_ns, int want_nc, int want_b) {
    int ok = 1;
    unsigned f;
    u32 k, o;
    Ev mev[MAXEV + 1], aev[MAXEV + 1];
    int mn, an, ns = 0, nc = 0, i;

    memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
    wr8(ps1ram, O_REC + 0xA6u, in->a6);
    wr8(ps1ram, O_REC + 0xA7u, in->a7);
    wr8(ps1ram, O_REC + 0xCu, in->c);
    wr8(ps1ram, O_REC + 0xDu, in->d);
    wr8(ps1ram, O_REC + 0xEu, in->e);
    wr8(ps1ram, O_REC + 0x43Au, in->id);
    wr8(ps1ram, O_REC + 0xBu, in->b);
    wr8(ps1ram, O_REC + 0xACu, in->ac);
    put16(ps1ram, O_REC + 0x44u, in->h44);
    put16(ps1ram, O_REC + 0x426u, in->h426);
    put16(ps1ram, O_REC + 0x430u, in->h430);
    if (objof(in->d))
        wr8(ps1ram, objof(in->d) + 0xEu, in->o2e);
    o = objof(in->id);
    if (o) {
        wr8(ps1ram, o + 0xA6u, in->oa6);
        wr8(ps1ram, o + 0xA7u, in->oa7);
        wr8(ps1ram, o + 0xEu, in->oe);
    }
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);

    memcpy(img, keep_ram, PS1_RAM_SIZE);
    model(img, 0, mev, &mn);

    real_n = 0;
    extra = 0;
    memset(real_ev, 0, sizeof real_ev);
    ft_gen_hook = gen;
    ft_hook_Sound_queue_command_at = h_sound;
    st1d__St1d_path_wait_link_fa7_then_anim_3((u8 *)at(ps1ram, O_REC));
    ft_gen_hook = NULL;
    ft_hook_Sound_queue_command_at = NULL;

    if (extra != 0 || !same_ev(real_ev, real_n, mev, mn)) {
        fprintf(stderr, "st1d St1d_path_wait_link_fa7_then_anim_3 (%s): %d callee events (want %d), %d unexpected hook calls, or an event differs\n", what, real_n, mn, extra);
        ok = 0;
    }
    if (memcmp(ps1ram, img, PS1_RAM_SIZE) != 0) {
        for (k = 0; k < PS1_RAM_SIZE; k++)
            if (ps1ram[k] != img[k]) {
                fprintf(stderr, "st1d St1d_path_wait_link_fa7_then_anim_3 (%s): first difference at ram 0x%X: got 0x%02X, want 0x%02X\n", what, k, ps1ram[k], img[k]);
                break;
            }
        ok = 0;
    }
    if (want_ns >= 0) {
        for (i = 0; i < mn && i < MAXEV; i++) {
            if (mev[i].kind == 0)
                ns++;
            else
                nc++;
        }
        if (ns != want_ns || nc != want_nc || rd8(img, O_REC + 0xBu) != (u8)want_b) {
            fprintf(stderr, "st1d St1d_path_wait_link_fa7_then_anim_3 (%s): by construction: %d sounds (want %d), %d calls (want %d), R+0x0B = %u (want %u)\n", what, ns, want_ns, nc, want_nc, rd8(img, O_REC + 0xBu), (u8)want_b);
            ok = 0;
        }
    }

    if (seen)
        for (f = 1; f <= NFLAW; f++) {
            memcpy(alt, keep_ram, PS1_RAM_SIZE);
            model(alt, f, aev, &an);
            if (memcmp(alt, img, PS1_RAM_SIZE) != 0 || !same_ev(aev, an, mev, mn))
                seen[f]++;
        }
    return ok;
}

/* written by hand from the description above; ids are distinct in every row that names an object */
typedef struct {
    In in;
    int ns;   /* sound events */
    int nc;   /* gen calls */
    int b;    /* R+0x0B afterwards */
} Lit;

static const Lit lits[] = {
    /* a6 a7 c d e id b ac, h44 h426 h430, oa6 oa7 oe o2e;  sounds calls R+0x0B */
    {{0x08, 0x00, 0x11, 0x10, 0x00, 0x00, 5, 9, 0x1111, 0x2222, 0x3333, 0, 0xFF, 0xFF, 0xFF}, 1, 0, 5}, /* own sound, mark 0 != -1: return */
    {{0x00, 0xFF, 0x11, 0x10, 0x00, 0x00, 5, 9, 0x1111, 0x2222, 0x3333, 0, 0xFF, 0xFF, 0xFF}, 0, 1, 6}, /* equal through R+0x0E, nothing sounds */
    {{0x00, 0xFF, 0x11, 0x10, 0x00, 0x00, 5, 9, 0x1111, 0x2222, 0x3333, 0, 0x00, 0xFF, 0xFF}, 0, 0, 5}, /* the object's mark is 0: return, no call */
    {{0x08, 0xFF, 0x11, 0x40, 0x00, 0x40, 7, 9, 0x8001, 0x4001, 0x3333, 8, 0xFF, 0xFF, 0xFF}, 2, 1, 8}, /* equal through R+0x0D only; both sound */
    {{0x00, 0xFF, 0x11, 0x42, 0x41, 0x40, 0xFF, 9, 0x1111, 0x2222, 0x3333, 8, 0xFF, 0xFF, 0xFF}, 0, 1, 0}, /* neither: else branch, R+0x0B wraps */
    {{0x00, 0xFF, 0x11, 0x85, 0x85, 0x85, 1, 9, 0x1111, 0x2222, 0x3333, 8, 0xFF, 0xFF, 0xFF}, 0, 1, 2}, /* 0x85 against its sign extension: not equal */
    {{0x00, 0xFF, 0x11, 0x60, 0x7E, 0x7E, 3, 9, 0x0101, 0x0202, 0x3333, 0, 0xFF, 0xFF, 0xFF}, 0, 1, 4}, /* equal through R+0x0E; a second object */
    {{0x08, 0xFF, 0x11, 0x7E, 0x7E, 0x7E, 3, 9, 0x0101, 0x0202, 0x3333, 8, 0xFF, 0xFF, 0xFF}, 2, 1, 4}, /* the same object twice */
};

static u32 rnd_next(u32 *s) {
    *s = *s * 1664525u + 1013904223u;
    return *s >> 8;
}

void functest_st1d_St1d_path_wait_link_fa7_then_anim_3(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    unsigned i, f, seen[NFLAW + 2] = {0};
    u32 k, s = 0x2D7A9163u;

    FT_CHECK(old_ram != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    for (k = 0; k < PS1_RAM_SIZE; k++)
        pat_ram[k] = (u8)((k * 131u + 7u) >> 3);
    for (i = 0; i < sizeof lits / sizeof lits[0]; i++) {
        char name[32];
        const Lit *l = &lits[i];

        snprintf(name, sizeof name, "row %u", i);
        FT_CHECK(run_case(name, &l->in, NULL, l->ns, l->nc, l->b));
    }
    for (i = 0; i < 8000; i++) {
        char name[32];
        In in;
        u32 r;

#define NEXT() rnd_next(&s)
        r = NEXT() % 20u;
        in.id = r < 11 ? objs[NEXT() % NLOW].id : (u8)(0x80u | (NEXT() % 0x80u));
        r = NEXT() % 8u;
        in.e = r < 3 ? in.id : (r < 5 ? objs[NEXT() % NOBJ].id : (u8)NEXT());
        r = NEXT() % 8u;
        in.d = r < 3 ? in.id : (r < 6 ? objs[NEXT() % NOBJ].id : (u8)NEXT());
        if (NEXT() % 6u == 0)
            in.e = (u8)(in.id ^ 0x80u);
        if ((s8)in.e == (int)in.id) {
            /* the asm passes (s8)R+0x0D to Nearobj_lookup_id here: keep it a pool id below 0x80 */
            in.d = NEXT() % 3u == 0 ? in.id : objs[NEXT() % NLOW].id;
        }
        in.a6 = NEXT() % 3u == 0 ? 8 : (u8)NEXT();
        in.a7 = NEXT() % 5u == 0 ? (u8)NEXT() : 0xFF;
        in.c = (u8)NEXT();
        in.b = (u8)NEXT();
        in.ac = (u8)NEXT();
        in.h44 = (u16)NEXT();
        in.h426 = (u16)NEXT();
        in.h430 = (u16)NEXT();
        in.oa6 = NEXT() % 3u == 0 ? 8 : (u8)NEXT();
        in.oa7 = NEXT() % 4u == 0 ? (u8)NEXT() : 0xFF;
        in.oe = (u8)NEXT();
        in.o2e = (u8)NEXT();
        snprintf(name, sizeof name, "random %u", i);
        FT_CHECK(run_case(name, &in, seen, -1, 0, 0));
#undef NEXT
    }
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st1d St1d_path_wait_link_fa7_then_anim_3: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    free(old_ram);
}
