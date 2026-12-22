/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the fixture, record and object field offsets, pool addresses and strides derived by hand from the asm and from Nearobj_lookup_id's pools. */
/* Equivalence test of the FUNCTIONAL `St1d_path_start_link_wait` of the st1d overlay (src/ovl/st1d/stage_entry_and_path_actor.c; the C symbol of the PC build is st1d__St1d_path_start_link_wait): the entry step of an st1d record that
 * waits for an object. The asm (St1d_path_start_link_wait.s of the matching build's split, 268 bytes), in order; R = a0, the record; "obj(i)" = Nearobj_lookup_id(i), the object an id names; "gen(R, b)" =
 * Actor_anim_select_yaw_pose(R, b, 0) (the generic hook FTG_22A8):
 *   - if ((s8)R+0x0D < 0 && (s8)R+0x0E < 0): R+0xAC = 5; R+0x43A = 0xFF (in the delay slot of the call); gen(R, lbu R+0xAC = 5).
 *   - else: R+0xAC = 0 (in the delay slot of the call); gen(R, 0); then
 *       if ((s8)R+0x0E > 0): R+0x43A = R+0x0E; obj((s8)R+0x0E)+0x0E |= 0x08; obj((s8)R+0x0D)+0x0E |= 0x04;
 *       else:                R+0x43A = R+0x0D; obj((s8)R+0x0D)+0x0E |= 0x08.
 *   - R+0x0A += 1 (a byte, wraps).
 *
 * Fixtures: the record at O_REC, the 2 MiB image filled with a pattern, the byte +0x0E of every object a case names written with a value of its own. Nearobj_lookup_id is the real one (the object
 * address of each id is a literal table written by hand from the pools' bases and strides, not computed by the code under test); Actor_anim_select_yaw_pose is recorded by its hook with the registers at the
 * call and a snapshot of the bytes the asm writes before it (R+0xAC, R+0x43A, R+0x0A, and the +0x0E bytes of the objects the two ids name), so the order against the call is pinned. The
 * expectation is `model()`, the asm above on an image of ps1ram; the whole 2 MiB must equal it, and the call must be the model's. Cases: literal rows with their final bytes written by hand;
 * a random sweep over R+0x0D and R+0x0E (negative, zero, positive, the ids of the table), the start values of +0xAC, +0x43A and +0x0A, and the object bytes. Model-only controls (each must
 * differ from the asm model on at least three cases) are listed at `model()`. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st1d__St1d_path_start_link_wait(u8 *rec);

#define O_REC 0x00124000u /* the record: a synthetic offset in ps1ram, clear of every pool */
#define NFLAW 15

static u8 pat_ram[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE], img[PS1_RAM_SIZE], alt[PS1_RAM_SIZE];

/* the call of Actor_anim_select_yaw_pose: a = the record (ram offset), b, c, and the snapshot of the bytes the asm writes before it */
typedef struct {
    int seen;
    u32 a, b, c;
    u8 snap[8];
} Ev;

static Ev real_ev;
static int extra;

/* the ids and the physical offsets of their objects, by hand: pool base + slot * record size (class 0x00 0xB51B0 stride 0x5F4; 0x10 0xBFB20 0x10C; 0x20 0x9F108 0x3C0; 0x40 0xC3580 0x5A4;
 * 0x60 0x9CF88 0x10C; 0x80 and 0xA0 0xA3B40 0x48; 0xC0 0xA2D08 0x24; 0xE0 0xBF118 0x50). Nearobj_lookup_id takes the low byte of its argument, so the negative ids work too. */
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
    {0x85, 0xA3B40u + 5u * 0x48u},
};
#define NOBJ (sizeof objs / sizeof objs[0])
#define NPOS 11u /* objs[1..11] have ids 1..0x7F: the ones R+0x0E can name when positive */

static u32 objof(u8 id) {
    unsigned i;

    for (i = 0; i < NOBJ; i++)
        if (objs[i].id == id)
            return objs[i].obj;
    return 0;
}

/* the fixture's byte accessors: ram offsets are PS1 layout */
static u8 rd8(u8 *im, u32 off) {
    return im[off]; /* PS1-layout */
}

static void wr8(u8 *im, u32 off, u8 v) {
    im[off] = v; /* PS1-layout */
}

/* the bytes the asm writes before the call, as they stand now */
static void snapshot(u8 *im, u8 *s) {
    u32 oe = objof(rd8(im, O_REC + 0xEu)), od = objof(rd8(im, O_REC + 0xDu));

    /* PS1-layout: s[0..7] is a plain snapshot buffer, not a record */
    s[0] = rd8(im, O_REC + 0xACu);
    s[1] = rd8(im, O_REC + 0x43Au);
    s[2] = rd8(im, O_REC + 0xAu);
    s[3] = oe ? rd8(im, oe + 0xEu) : 0;
    s[4] = od ? rd8(im, od + 0xEu) : 0;
    s[5] = 0;
    s[6] = 0;
    s[7] = 0;
}

static void h_call(Ev *ev, u32 a, u32 b, u32 c, u8 *im) {
    memset(ev, 0, sizeof *ev);
    ev->seen++;
    ev->a = a;
    ev->b = b;
    ev->c = c;
    snapshot(im, ev->snap);
}

static long long gen(int kind, long long a, long long b, long long c) {
    if (kind == FTG_22A8) {
        int n = real_ev.seen;

        h_call(&real_ev, (u32)((const u8 *)(intptr_t)a - ps1ram), (u32)b, (u32)c, ps1ram);
        real_ev.seen = n + 1;
        return 0;
    }
    extra++;
    return 0;
}

typedef struct {
    u8 d, e, ac, a, id; /* R+0x0D, +0x0E, +0xAC, +0x0A, +0x43A */
    u8 oe, od;          /* the +0x0E byte of obj(R+0x0E) and of obj(R+0x0D) (the same object: oe wins) */
} In;

static void or_obj(u8 *im, u8 id, u8 mask) {
    u32 o = objof(id);

    if (o)
        wr8(im, o + 0xEu, (u8)(rd8(im, o + 0xEu) | mask));
}

/* the asm on the image `im`; flaw 0 is the asm, 1.. the model-only controls: 1 the first test reads only R+0x0D, 2 it reads only R+0x0E, 3 the first branch stores 6 in R+0xAC, 4 it stores
 * 0 in R+0x43A, 5 the branch on R+0x0E is "not negative" (zero goes the first way), 6 the first way stores R+0x0D in R+0x43A, 7 the masks of the two objects are swapped, 8 the second object is
 * not written, 9 the other way's mask is 0x04, 10 R+0x0A += 2, 11 R+0xAC is not cleared in the else, 12 the else stores R+0x43A before the call, 13 the first branch stores R+0x43A after the
 * call, 14 the second object is obj(R+0x0E), 15 the other way does not store R+0x43A. */
static void model(u8 *im, unsigned flaw, Ev *ev) {
    int d = (s8)rd8(im, O_REC + 0xDu), e = (s8)rd8(im, O_REC + 0xEu);
    int first = flaw == 1 ? d < 0 : (flaw == 2 ? e < 0 : (d < 0 && e < 0));

    memset(ev, 0, sizeof *ev);
    if (first) {
        wr8(im, O_REC + 0xACu, flaw == 3 ? 6 : 5);
        if (flaw != 13)
            wr8(im, O_REC + 0x43Au, flaw == 4 ? 0 : 0xFF);
        h_call(ev, O_REC, rd8(im, O_REC + 0xACu), 0, im);
        if (flaw == 13)
            wr8(im, O_REC + 0x43Au, 0xFF);
    } else {
        if (flaw != 11)
            wr8(im, O_REC + 0xACu, 0);
        if (flaw == 12)
            wr8(im, O_REC + 0x43Au, (u8)(e > 0 ? e : d));
        h_call(ev, O_REC, 0, 0, im);
        if (flaw == 5 ? e >= 0 : e > 0) {
            if (flaw != 12)
                wr8(im, O_REC + 0x43Au, (u8)(flaw == 6 ? d : e));
            or_obj(im, (u8)e, flaw == 7 ? 4 : 8);
            if (flaw != 8)
                or_obj(im, flaw == 14 ? (u8)e : (u8)d, flaw == 7 ? 8 : 4);
        } else {
            if (flaw != 12 && flaw != 15)
                wr8(im, O_REC + 0x43Au, (u8)d);
            or_obj(im, (u8)d, flaw == 9 ? 4 : 8);
        }
    }
    wr8(im, O_REC + 0xAu, (u8)(rd8(im, O_REC + 0xAu) + (flaw == 10 ? 2 : 1)));
}

static int same_ev(const Ev *x, const Ev *y) {
    return memcmp(x, y, sizeof *x) == 0;
}

/* final bytes by hand: R+0xAC, R+0x43A, R+0x0A, the +0x0E byte of obj(R+0x0E) and of obj(R+0x0D) (-1: not checked), and the +0x0E bytes at the call */
typedef struct {
    u8 ac, id, a;
    int oe, od;
} Want;

static int run_case(const char *what, const In *in, unsigned seen[NFLAW + 2], const Want *want) {
    int ok = 1;
    unsigned f;
    u32 k, o;
    Ev mev, aev;
    FtGenHook *saved_hook = ft_gen_hook;

    memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
    wr8(ps1ram, O_REC + 0xDu, in->d);
    wr8(ps1ram, O_REC + 0xEu, in->e);
    wr8(ps1ram, O_REC + 0xACu, in->ac);
    wr8(ps1ram, O_REC + 0xAu, in->a);
    wr8(ps1ram, O_REC + 0x43Au, in->id);
    o = objof(in->d);
    if (o)
        wr8(ps1ram, o + 0xEu, in->od);
    o = objof(in->e);
    if (o)
        wr8(ps1ram, o + 0xEu, in->oe);
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);

    memcpy(img, keep_ram, PS1_RAM_SIZE);
    model(img, 0, &mev);

    memset(&real_ev, 0, sizeof real_ev);
    extra = 0;
    ft_gen_hook = gen;
    st1d__St1d_path_start_link_wait((u8 *)(ps1ram + O_REC));
    ft_gen_hook = saved_hook;
    FT_CHECK(ft_gen_hook == saved_hook);

    if (extra != 0 || real_ev.seen != 1 || !same_ev(&real_ev, &mev)) {
        fprintf(stderr, "st1d St1d_path_start_link_wait (%s): %d call(s) of Actor_anim_select_yaw_pose (want 1), %d unexpected hook calls, or the call differs\n", what, real_ev.seen, extra);
        ok = 0;
    }
    if (memcmp(ps1ram, img, PS1_RAM_SIZE) != 0) {
        for (k = 0; k < PS1_RAM_SIZE; k++)
            if (ps1ram[k] != img[k]) {
                fprintf(stderr, "st1d St1d_path_start_link_wait (%s): first difference at ram 0x%X: got 0x%02X, want 0x%02X\n", what, k, ps1ram[k], img[k]);
                break;
            }
        ok = 0;
    }
    if (want) {
        u32 oe = objof(in->e), od = objof(in->d);

        if (rd8(img, O_REC + 0xACu) != want->ac || rd8(img, O_REC + 0x43Au) != want->id || rd8(img, O_REC + 0xAu) != want->a ||
            (want->oe >= 0 && (!oe || rd8(img, oe + 0xEu) != want->oe)) || (want->od >= 0 && (!od || rd8(img, od + 0xEu) != want->od))) {
            fprintf(stderr, "st1d St1d_path_start_link_wait (%s): by construction: R+0xAC %u R+0x43A %u R+0x0A %u (want %u %u %u)\n", what, rd8(img, O_REC + 0xACu), rd8(img, O_REC + 0x43Au),
                    rd8(img, O_REC + 0xAu), want->ac, want->id, want->a);
            ok = 0;
        }
    }

    if (seen)
        for (f = 1; f <= NFLAW; f++) {
            memcpy(alt, keep_ram, PS1_RAM_SIZE);
            model(alt, f, &aev);
            if (memcmp(alt, img, PS1_RAM_SIZE) != 0 || !same_ev(&aev, &mev))
                seen[f]++;
        }
    return ok;
}

/* written by hand from the list above; the ids named by a row are distinct unless the row says so */
typedef struct {
    In in;
    Want want;
} Lit;

static const Lit lits[] = {
    /* d e ac a id, oe od;  ac id a oe od */
    {{0x85, 0x90, 9, 4, 0x33, 0x11, 0x22}, {5, 0xFF, 5, -1, -1}}, /* both negative: the first way */
    {{0x85, 0x00, 9, 4, 0x33, 0x11, 0x22}, {0, 0x85, 5, -1, 0x2A}}, /* d negative, e zero: the other way takes d (the object of 0x85 = 0xA3B40 + 5*0x48): 0x22 | 8 */
    {{0x03, 0x90, 9, 0xFF, 0x33, 0x11, 0x22}, {0, 0x03, 0, -1, 0x2A}}, /* d positive, e negative: d, and R+0x0A wraps */
    {{0x03, 0x00, 9, 7, 0x33, 0x11, 0x22}, {0, 0x03, 8, -1, 0x2A}}, /* both small, e zero */
    {{0x13, 0x03, 9, 7, 0x33, 0x11, 0x22}, {0, 0x03, 8, 0x19, 0x26}}, /* e positive: id = e, obj(e) |= 8, obj(d) |= 4 */
    {{0x85, 0x03, 9, 0, 0x33, 0x11, 0x22}, {0, 0x03, 1, 0x19, 0x26}}, /* e positive, d negative: obj(0x85) |= 4 */
    {{0x03, 0x03, 9, 1, 0x33, 0x11, 0x00}, {0, 0x03, 2, 0x1D, 0x1D}}, /* d = e: one object, 0x11 | 8 | 4 (oe wins over od) */
    {{0x7E, 0x7E, 0, 0x7F, 0x00, 0xF0, 0x00}, {0, 0x7E, 0x80, 0xFC, 0xFC}}, /* the highest positive id */
};

static u32 rnd_next(u32 *s) {
    *s = *s * 1664525u + 1013904223u;
    return *s >> 8;
}

void functest_st1d_St1d_path_start_link_wait(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    unsigned i, f, seen[NFLAW + 2] = {0};
    u32 k, s = 0x51C0E3A7u;

    FT_CHECK(old_ram != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    for (k = 0; k < PS1_RAM_SIZE; k++)
        pat_ram[k] = (u8)((k * 131u + 7u) >> 3);
    for (i = 0; i < sizeof lits / sizeof lits[0]; i++) {
        char name[32];
        const Lit *l = &lits[i];

        snprintf(name, sizeof name, "row %u", i);
        FT_CHECK(run_case(name, &l->in, NULL, &l->want));
    }
    for (i = 0; i < 6000; i++) {
        char name[32];
        In in;
        u32 r;

#define NEXT() rnd_next(&s)
        /* R+0x0E: negative, zero or a positive id of the table; R+0x0D: any id of the table, or a byte of no pool for the first way */
        r = NEXT() % 8u;
        in.e = r < 3 ? objs[1 + NEXT() % NPOS].id : (r < 5 ? 0 : (u8)(0x80u | NEXT()));
        r = NEXT() % 8u;
        in.d = r < 5 ? objs[NEXT() % NOBJ].id : (u8)NEXT();
        if (NEXT() % 6u == 0)
            in.d = in.e;
        /* the other way passes R+0x0D to the pool: keep it an id of the table unless the first way is taken */
        if (!((s8)in.d < 0 && (s8)in.e < 0) && !objof(in.d))
            in.d = objs[NEXT() % NOBJ].id;
        in.ac = (u8)NEXT();
        in.a = NEXT() % 6u == 0 ? 0xFF : (u8)NEXT();
        in.id = (u8)NEXT();
        in.oe = (u8)NEXT();
        in.od = (u8)NEXT();
        snprintf(name, sizeof name, "random %u", i);
        FT_CHECK(run_case(name, &in, seen, NULL));
#undef NEXT
    }
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st1d St1d_path_start_link_wait: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    FT_CHECK(memcmp(ps1ram, old_ram, PS1_RAM_SIZE) == 0);
    free(old_ram);
}
