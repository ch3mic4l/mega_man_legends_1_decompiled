/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, shifts and field values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `func_8011CEB4` of the st06 overlay (src/ovl/st06/text_80117290.c; the C symbol of the PC build is st06__func_8011CEB4): it corrects the pitch halfword f54 of
 * the stage record `r` from the ground height at two points a step `arg1` apart. The expectation comes from the original asm, read instruction by instruction (func_8011CEB4.s of the matching
 * build's split, 308 bytes). With a = (s16)arg1 (the asm narrows the argument once, and uses the narrowed value throughout):
 *   - a == 0: nothing is done at all (the record is not touched);
 *   - bits = (s16)r.f56 >> 10 (arithmetic); a local vector P = (r.x, r.y - 0x80, r.z, 0) of four halfwords (the position halfwords +0x14, +0x16, +0x18; func_8004920C copies all eight bytes on a positive tile);
 *   - bit 0 of bits set: P.x -= a >> 1, h1 = func_8004920C(P), P.x += a; clear: the same with P.z; h2 = func_8004920C(P);
 *   - f54 += ((bits & 2) - 1) * ((s16)h2 - (s16)h1) * 3 (a halfword store), then f54 -= (f4C > 0) ? f4C >> 1 : f4C * 2 (f4C the signed halfword at +0x4C; a second halfword store).
 * func_8004920C is the real C function (its own test covers it): the model calls it on the same arguments, with the whole memory put back between the model and the C, so the heights are the real ones
 * and the heights the two runs see are equal. Nothing else is read or written: the whole RAM and scratchpad must equal the model's. Two phases: a 16 x 16 map of flat tiles (the height comes from the tile alone), then a map
 * with positive tiles too (cell records and box lists of type 0, trigscene.h), where the probe's height and the fourth halfword reach the callee, with literal rows whose boxes make the two probe heights differ.
 *
 * Expectations. (1) By construction (neither the C nor the model): a == 0 leaves the whole image unchanged; otherwise only the halfword at +0x54 may differ from the entry image. (2) `sp_model()`: the asm on a
 * shadow of the record; after the call the whole of RAM and the scratchpad must equal the model's. Model-only controls (each must differ from the asm model on at least three cases): the sign of the
 * (bits & 2) term inverted, the factor 2 for 3, bit 0 tested as bit 1, the y offset 0x40, the first step a instead of a >> 1, h1 and h2 swapped, f4C * 2 replaced by f4C for f4C <= 0, f4C >> 1 replaced by f4C
 * for f4C > 0, the f4C term not subtracted, the zero argument not skipped, bits taken from f56 >> 9, P.z (or P.x) not stepped back up, the argument not narrowed to 16 bits. */
#include "functest.h"

#include "common.h"
#include "fullmem.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "r4.h"
#include "runtime.h"
#include "trigscene.h"

#include "ovl/stgrec.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st06__func_8011CEB4(StgRec *arg0, s32 arg1);
s32 func_8004920C(s16 *p);
s32 func_8004E304(s16 *box, s32 type);

#define NFLAW 13

static FmImg base_img, got_img, want_img, alt_img;
static unsigned n_far_run, n_far_rejected;

static void wr32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static s16 rd16s(const u8 *p) { s16 v; memcpy(&v, p, 2); return v; }
static void wr16(u8 *p, u16 v) { memcpy(p, &v, 2); }

/* the asm on the live image (the callee is the real one); flaw 0 is the asm, 1.. the model-only controls */
static void sp_model(u8 *r, u32 arg1, unsigned flaw) {
    s32 a = flaw == 13 ? (s32)arg1 : (s16)arg1, bits, h1, h2, t, f4c, step;
    u16 sp[4]; /* func_8004920C copies eight bytes of the probe */

    if (a == 0 && flaw != 10)
        return;
    bits = (s16)(rd16s(r + 0x56) >> (flaw == 11 ? 9 : 10)); /* PS1-layout */
    sp[0] = (u16)rd16s(r + 0x14); /* PS1-layout */
    sp[1] = (u16)(rd16s(r + 0x16) - (flaw == 4 ? 0x40 : 0x80)); /* PS1-layout */
    sp[2] = (u16)rd16s(r + 0x18); /* PS1-layout */
    sp[3] = 0;
    step = flaw == 5 ? a : a >> 1;
    if (bits & (flaw == 3 ? 2 : 1)) {
        sp[0] = (u16)(sp[0] - step);
        h1 = func_8004920C((s16 *)sp);
        if (flaw != 12)
            sp[0] = (u16)(sp[0] + a);
    } else {
        sp[2] = (u16)(sp[2] - step);
        h1 = func_8004920C((s16 *)sp);
        if (flaw != 12)
            sp[2] = (u16)(sp[2] + a);
    }
    h2 = func_8004920C((s16 *)sp);
    if (flaw == 6) {
        t = h1;
        h1 = h2;
        h2 = t;
    }
    t = (s16)rd16s(r + 0x54); /* PS1-layout */
    t += ((bits & 2) - (flaw == 1 ? 3 : 1)) * ((s16)h2 - (s16)h1) * (flaw == 2 ? 2 : 3);
    if (flaw == 1)
        t = (s16)rd16s(r + 0x54) - ((bits & 2) - 1) * ((s16)h2 - (s16)h1) * 3; /* PS1-layout */
    wr16(r + 0x54, (u16)t); /* PS1-layout */
    f4c = rd16s(r + 0x4C); /* PS1-layout */
    if (flaw == 9)
        return;
    t -= f4c > 0 ? (flaw == 8 ? f4c : f4c >> 1) : (flaw == 7 ? f4c : f4c * 2);
    wr16(r + 0x54, (u16)t); /* PS1-layout */
}

/* pos: the record's x, y, z halfwords when the row sets them (else the random bytes stand, clamped by `aligned`) */
static int run_case(const char *what, u32 seed, u32 k, u32 arg1, s32 f4c, u32 f56, int aligned, const s16 *pos, unsigned seen[NFLAW + 1]) {
    u32 j, s = seed * 2654435761u + 12345u, off = 0x001F4000u + k * 0x400u;
    u8 *r = ps1ram + off;
    int ok = 1;
    unsigned f;

    fm_load(&base_img);
    for (j = 0; j < 0x60; j++) { /* the record's fields: random bytes */
        s = s * 1664525u + 1013904223u;
        r[j] = (u8)(s >> 16);
    }
    wr16(r + 0x4C, (u16)f4c); /* PS1-layout */
    wr16(r + 0x56, (u16)f56); /* PS1-layout */
    if (aligned) { /* positions inside the map (x, z in 0..0x1FFF) */
        wr16(r + 0x14 /* PS1-layout */, (u16)(rd16s(r + 0x14) & 0x1FFF)); /* PS1-layout */
        wr16(r + 0x18 /* PS1-layout */, (u16)(rd16s(r + 0x18) & 0x1FFF)); /* PS1-layout */
    }
    if (pos) {
        wr16(r + 0x14, (u16)pos[0]); /* PS1-layout */
        wr16(r + 0x16, (u16)pos[1]); /* PS1-layout */
        wr16(r + 0x18, (u16)pos[2]); /* PS1-layout */
    }
    fm_save(&base_img);
    sp_model(r, arg1, 0);
    fm_save(&want_img);
    fm_load(&base_img);
    st06__func_8011CEB4((StgRec *)r, (s32)arg1);
    fm_save(&got_img);

    if (fm_cmp(what, "st06 func_8011CEB4", &want_img, &got_img))
        ok = 0;
    else {
        fm_copy(&alt_img, &got_img);
        n_far_rejected += (unsigned)fm_far_controls(&want_img, &got_img, &alt_img, &n_far_run);
    }

    /* (1) by construction, on the C's result */
    if ((s16)arg1 == 0) {
        if (!fm_equal(&got_img, &base_img)) {
            fprintf(stderr, "st06 func_8011CEB4 (%s): by construction: a zero step changed the image\n", what);
            ok = 0;
        }
    } else {
        for (j = 0; j < PS1_RAM_SIZE; j++)
            if (got_img.ram[j] != base_img.ram[j] && (j < off + 0x54 || j >= off + 0x56)) {
                fprintf(stderr, "st06 func_8011CEB4 (%s): by construction: a byte outside +0x54 changed at 0x%X\n", what, j);
                ok = 0;
                break;
            }
    }

    if (seen)
        for (f = 1; f <= NFLAW; f++) {
            fm_load(&base_img);
            sp_model(r, arg1, f);
            fm_save(&alt_img);
            if (!fm_equal(&alt_img, &want_img))
                seen[f]++;
        }
    fm_load(&base_img);
    return ok;
}

/* D_8008AA24 as the positive tiles reach it: only the box test at the indices 0 and 1 (every part is of type 0 or 0x10) */
static const Ps1FnEntry r4_e[] = {{PS1_KSEG0_BASE + 0x4E304u, (void (*)(void))func_8004E304}};
static const char *const r4_n[] = {"func_8004E304"};
static const Ps1FnTable r4_t = {r4_e, r4_n, 1, NULL, 0};

static u32 lcg(u32 *s) {
    *s = *s * 1664525u + 1013904223u;
    return *s >> 8;
}

/* a box list of n boxes: the first covers the whole map (x, z from -1 to 0x2000 around the record's position), the others lie anywhere; parts of type 0 or 0x10 (the box test at the table's index 0 or 1,
 * func_8004E304), heights above the record's */
static void gen_list(TsList *l, u32 *s, int n) {
    int b, j;

    l->nbox = n;
    for (b = 0; b < n; b++) {
        TsBox *x = &l->box[b];

        x->x0 = b == 0 ? 0xFFFFu : (u16)(lcg(s) % 0x1800u);
        x->x1 = b == 0 ? 0x2000u : (u16)(x->x0 + 2u + lcg(s) % 0x800u);
        x->z0 = b == 0 ? 0xFFFFu : (u16)(lcg(s) % 0x1800u);
        x->z1 = b == 0 ? 0x2000u : (u16)(x->z0 + 2u + lcg(s) % 0x800u);
        x->cnt = 1 + (int)(lcg(s) % 2u);
        for (j = 0; j < TS_MAXPART; j++) {
            x->part[j].y0 = (u16)(lcg(s) % 0x180u);
            x->part[j].y1 = (u16)(x->part[j].y0 + 0x10u + lcg(s) % 0x200u);
            x->part[j].type = (u16)((lcg(s) & 1u) << 4);
            x->part[j].param = 0;
        }
    }
}

/* box 0 of a list: the whole map, parts (y0, y1) of the type 0 */
static void set_parts(TsList *l, int cnt, u16 a0, u16 a1, u16 b0, u16 b1) {
    l->nbox = 1;
    l->box[0].cnt = cnt;
    l->box[0].part[0] = (TsPart){a0, a1, 0, 0};
    l->box[0].part[1] = (TsPart){b0, b1, 0, 0};
}

/* rows of the positive-tile map (set up in functest_st06_func_8011CEB4): x, y, z of the record, the step, f4C, f56 */
static const struct {
    const char *what;
    s16 pos[3];
    u32 arg1;
    s32 f4c;
    u32 f56;
} rows[] = {
    {"record 1 (part 0x10..0x100) then flat, x step forward", {0x1000, 0x140, 0x1000}, 0x40, 0, 3 << 10},
    {"flat then record 1, x step backward", {0x1000, 0x140, 0x1000}, 0xFFC0, 0, 3 << 10},
    {"record 1 then flat, z step (bits 2)", {0x1000, 0x140, 0x1000}, 0x40, 0, 2 << 10},
    {"record 1, x step, negative sign term, f4C > 0", {0x1000, 0x140, 0x1000}, 0x40, 0x20, 1 << 10},
    {"record 1: y just inside both probes", {0x1000, 0x100, 0x1000}, 0x40, 0, 3 << 10},
    {"record 1: y above the part for both probes", {0x1000, 0x400, 0x1000}, 0x40, 0, 3 << 10},
    {"record 2 (height 0x20, two parts): the first part only for y - 0x80", {0x600, 0x100, 0x400}, 0x40, 0, 3 << 10},
    {"record 2: the second part only", {0x600, 0x120, 0x400}, 0x40, -9, 3 << 10},
    {"record 2: the step carried by a bit above the s16", {0x600, 0x100, 0x400}, 0x10040, 0, 3 << 10},
};

void functest_st06_func_8011CEB4(void) {
    FmImg *keep = malloc(sizeof(FmImg));
    unsigned i, f, seen[NFLAW + 1] = {0};
    u32 s = 0x5B3E91A7u;

    FT_CHECK(keep != NULL);
    pc_r4_install(&r4_t);
    fm_save(keep);
    fm_pattern();
    /* a 16 x 16 map of flat tiles (sign bit set: func_8004920C then returns ~((tile & 0x1F00) >> 1), no records walked), origin cell 0x40 = the point 0; so the two probe points
     * fall on different tiles with different heights */
    g_scratch[0x40] = 0x40;
    g_scratch[0x41] = 0x40;
    wr16(g_scratch + 0x44, 16);
    wr16(g_scratch + 0x46, 16);
    wr32(g_scratch + 0x48, PS1_KSEG0_BASE + 0x001E0000u);
    for (i = 0; i < 256; i++) {
        s = s * 1664525u + 1013904223u;
        wr16(ps1ram + 0x001E0000u + 2 * i, (u16)(0x8000u | ((s >> 12) & 0x7FFFu)));
    }
    fm_save(&base_img);
    for (i = 0; i < 600; i++) {
        u32 seed, k, arg1, f56;
        s32 f4c;
        int aligned;
        char name[32];

#define NEXT() (s = s * 1664525u + 1013904223u, s >> 8)
        seed = NEXT();
        k = NEXT() % 8u;
        switch (NEXT() % 4u) {
        case 0: arg1 = 0; break;                      /* a zero step */
        case 1: arg1 = 0x10000u | (NEXT() & 0xFFFFu) ; break; /* bits above the s16 argument; the low half random (a zero low half is possible) */
        case 2: arg1 = NEXT() % 0x300u; break;        /* a small step */
        default: arg1 = NEXT() & 0xFFFFu; break;      /* any, negative as an s16 half the time */
        }
        if ((NEXT() % 3u) == 0)
            arg1 |= (NEXT() & 0x7FFFu) << 16;
        switch (NEXT() % 4u) {
        case 0: f4c = 0; break;
        case 1: f4c = (s16)(NEXT() & 0x7FFFu); break;
        case 2: f4c = -(s32)(NEXT() & 0x7FFFu); break;
        default: f4c = (s16)NEXT(); break;
        }
        f56 = NEXT() & 0xFFFFu;
        aligned = (NEXT() % 2u) == 0;
#undef NEXT
        snprintf(name, sizeof name, "random %u", i);
        FT_CHECK(run_case(name, seed, k, arg1, f4c, f56, aligned, NULL, seen));
    }
    /* the positive-tile map: tiles 1..4 name cell records with box lists, 0 is nothing, the rest flat; the tiles around the literal rows are set by hand */
    {
        static TsScene sc;
        u32 ls = 0x6C0D5EEDu;
        int r;

        memset(&sc, 0, sizeof sc);
        sc.orgx = 0x40;
        sc.orgz = 0x40;
        for (i = 0; i < 256; i++) {
            u32 v = lcg(&ls) % 7u;

            sc.tile[i] = v < 5 ? (s16)v : (s16)(0x8000u | (lcg(&ls) & 0x7FFFu));
        }
        for (r = 1; r <= TS_MAXREC; r++) {
            TsRec *c = &sc.rec[r];

            c->org[0] = r == 3 ? 0x10 : 0;
            c->org[1] = r == 2 ? 0x20 : r == 4 ? 0x40 : 0;
            c->org[2] = r == 3 ? 0x10 : 0;
            c->flags = (u16)((r == 1 || r == 3) ? (r == 3 ? 0x800 : 1) : 0);
            c->hi = r == 4 ? 0 : 0x80;
            gen_list(&c->l4, &ls, 1 + (int)(lcg(&ls) % TS_MAXBOX));
            gen_list(&c->l8, &ls, 1 + (int)(lcg(&ls) % TS_MAXBOX));
        }
        set_parts(&sc.rec[1].l4, 1, 0x10, 0x100, 0, 0); /* the list in use for record 1 (flags 1); l8 is the decoy */
        set_parts(&sc.rec[2].l8, 2, 0x00, 0x80, 0x40, 0x200); /* the list in use for record 2 (flags 0) */
        sc.tile[8 * 16 + 7] = 1; /* x 0xE00..0xFFF, z 0x1000 */
        sc.tile[8 * 16 + 8] = (s16)0x8300;
        sc.tile[7 * 16 + 8] = 1; /* x 0x1000, z 0xE00..0xFFF */
        sc.tile[2 * 16 + 2] = 2;
        sc.tile[2 * 16 + 3] = (s16)0x8300;
        sc.table[0] = PS1_FN_ADDR(func_8004E304);
        sc.table[1] = PS1_FN_ADDR(func_8004E304);
        ts_write(&sc);
        fm_save(&base_img);
        for (i = 0; i < sizeof rows / sizeof rows[0]; i++)
            FT_CHECK(run_case(rows[i].what, 7u + i, i, rows[i].arg1, rows[i].f4c, rows[i].f56, 0, rows[i].pos, seen));
        for (i = 0; i < 400; i++) {
            u32 seed = lcg(&s), arg1 = lcg(&s) % 0x300u, f56 = lcg(&s) & 0xFFFFu;
            s16 pos[3];
            char name[32];

            pos[0] = (s16)(lcg(&s) & 0x1FFFu);
            pos[1] = (s16)(0x80u + lcg(&s) % 0x380u);
            pos[2] = (s16)(lcg(&s) & 0x1FFFu);
            if (lcg(&s) & 1u)
                arg1 = (u32)(-(s32)arg1) & 0xFFFFu;
            snprintf(name, sizeof name, "positive %u", i);
            FT_CHECK(run_case(name, seed, lcg(&s) % 8u, arg1, (s16)lcg(&s), f56, 0, pos, seen));
        }
    }
    FT_CHECK(n_far_run > 0 && n_far_rejected == n_far_run);
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st06 func_8011CEB4: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    fm_load(keep);
    free(keep);
    pc_r4_install(NULL);
}
