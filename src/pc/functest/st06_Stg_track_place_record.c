/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, shifts and field values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `Stg_track_place_record` of the st06 overlay (src/ovl/st06/flyers_and_routes.c; the C symbol of the PC build is st06__Stg_track_place_record): it places the stage record `r` on a
 * point at a distance from the base point (fE2, fE4) turned by the angle fDE, and sets the facing f56. The expectation comes from the original asm, read instruction by instruction
 * (Stg_track_place_record.s of the matching build's split, 396 bytes). With t = the byte at (word at r + 0xCC) + (u8)r[0xDA] * 8 + 2, dir = (u8)r[0xD8], ang = (s16)the halfword at r + 0xDE:
 *   - sign = (t & 0x10) ? -1 : 1 (a signed byte); c = rcos(ang) << 13, s = rsin(ang) << 13;
 *   - f1C (the word at +0x1C) = (s16)the halfword at +0xE2 << 16; f24 (the word at +0x24) = (s16)the halfword at +0xE4 << 16;
 *   - dir 0: f24 -= s, f1C += sign * c; dir 1: f1C -= s, f24 -= sign * c; dir 2: f24 += s, f1C -= sign * c; any other dir: f1C += s, f24 += sign * c;
 *   - Math_round_fixed_to_s16(&f1C, +0x14) (the real function: it rounds the three words +0x1C/+0x20/+0x24 into the halfwords +0x14/+0x16/+0x18);
 *   - the halfword at +0x56 = (dir << 10) + sign * (u16)ang (a halfword store).
 * rsin and rcos are the real ones (the PC build's libgte, a table lookup in the ram image), the model calls them on the same angle. Nothing else is read or written: the whole RAM and scratchpad must
 * equal the model's.
 *
 * Expectations. (1) By construction (neither the C nor the model): only the bytes +0x14..+0x19, +0x1C..+0x1F, +0x24..+0x27 and +0x56..+0x57 of the record may differ from the entry image.
 * (2) `sp_model()`: the asm on the live image (the callee is the real one); after the call the whole of RAM and the scratchpad must equal the model's. Model-only controls (each must differ from the
 * asm model on at least three cases): the sign bit tested as 0x20, the sign always +1, the table byte at +3, the sine and cosine swapped, a shift of 12, dir 0 adding s, dir 1 adding sign * c, dir 2
 * taking the dir 3 arm, f1C and f24 taken from each other's halfword, the facing from dir << 9, the facing from the low byte of the angle only, the sign not applied to the angle in the facing, the callee
 * not run, the dir taken modulo 4, f1C shifted by 15 instead of 16. */
#include "functest.h"

#include "common.h"
#include "fullmem.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "runtime.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st06__Stg_track_place_record(u8 *record_bytes);
void Math_round_fixed_to_s16(s32 *fix, s16 *pos);

#define NFLAW 15
#define TAB_OFF 0x001E8000u /* the table the record's word at +0xCC points to */

static FmImg base_img, got_img, want_img, alt_img;
static unsigned n_far_run, n_far_rejected;

static u32 rd32(const u8 *p) { u32 v; memcpy(&v, p, 4); return v; }
static s16 rd16s(const u8 *p) { s16 v; memcpy(&v, p, 2); return v; }
static u16 rd16(const u8 *p) { u16 v; memcpy(&v, p, 2); return v; }
static void wr32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static void wr16(u8 *p, u16 v) { memcpy(p, &v, 2); }

/* the asm on the live image (the callees are the real ones); flaw 0 is the asm, 1.. the model-only controls */
static void sp_model(u8 *r, unsigned flaw) {
    u32 tab = rd32(r + 0xCC) & 0x1FFFFFu; /* PS1-layout */
    u8 t = ps1ram[tab + (u32)r[0xDA] * (flaw == 3 ? 8 : 8) + (flaw == 3 ? 3 : 2)]; /* PS1-layout */
    u8 dir = flaw == 14 ? (u8)(r[0xD8] & 3) : r[0xD8]; /* PS1-layout */
    s32 ang = rd16s(r + 0xDE); /* PS1-layout */
    s32 sign = (t & (flaw == 1 ? 0x20 : 0x10)) ? -1 : 1;
    u32 c, s, f1c, f24, sh = flaw == 5 ? 12 : 13;
    s32 sn, cs;
    s32 hw1c = (s32)rd16s(r + 0xE2); /* PS1-layout */

    if (flaw == 2)
        sign = 1;
    sn = rsin(ang);
    cs = rcos(ang);
    if (flaw == 4) {
        s32 x = sn;
        sn = cs;
        cs = x;
    }
    c = (u32)cs << sh;
    s = (u32)sn << sh;
    f1c = (u32)hw1c << (flaw == 15 ? 15 : 16);
    f24 = (u32)(s32)rd16s(r + 0xE4) << 16; /* PS1-layout */
    if (flaw == 9) {
        f1c = (u32)(s32)rd16s(r + 0xE4) << 16; /* PS1-layout */
        f24 = (u32)hw1c << 16;
    }
    if (dir == 0) {
        f24 -= flaw == 6 ? -s : s;
        f1c += (u32)(sign * (s32)c);
    } else if (dir == 1) {
        f1c -= s;
        f24 -= flaw == 7 ? (u32)(-sign * (s32)c) : (u32)(sign * (s32)c);
    } else if (dir == 2 && flaw != 8) {
        f24 += s;
        f1c -= (u32)(sign * (s32)c);
    } else {
        f1c += s;
        f24 += (u32)(sign * (s32)c);
    }
    wr32(r + 0x1C, f1c); /* PS1-layout */
    wr32(r + 0x24, f24); /* PS1-layout */
    if (flaw != 13)
        Math_round_fixed_to_s16(((StgMotionArr *)r)->fix.values, ((StgMotionArr *)r)->pos.values);
    {
        u32 fac = (u32)r[0xD8] << (flaw == 10 ? 9 : 10); /* PS1-layout */
        s32 a = flaw == 11 ? (s32)r[0xDE] : (s32)rd16(r + 0xDE); /* PS1-layout */

        fac += (u32)((flaw == 12 ? 1 : sign) * a);
        wr16(r + 0x56, (u16)fac); /* PS1-layout */
    }
}

/* a literal row: the base point (fE2, fE4), the angle and the sign of the table byte; the sums f1C/f24 cross a signed limit */
typedef struct { s16 x, z; u16 ang; int neg; } BRow;

static int run_case(const char *what, u32 seed, u32 k, u32 dir, int fresh_tab, const BRow *br, unsigned seen[NFLAW + 1]) {
    u32 j, s = seed * 2654435761u + 12345u, off = 0x001F4000u + k * 0x400u;
    u8 *r = ps1ram + off;
    int ok = 1;
    unsigned f;

    fm_load(&base_img);
    for (j = 0; j < 0x100; j++) { /* the record's fields: random bytes */
        s = s * 1664525u + 1013904223u;
        r[j] = (u8)(s >> 16);
    }
    if (fresh_tab) /* a table of random bytes (the sign bit is set in about a quarter of the entries... half) */
        for (j = 0; j < 0x840; j++) {
            s = s * 1664525u + 1013904223u;
            ps1ram[TAB_OFF + j] = (u8)(s >> 16);
        }
    wr32(r + 0xCC, PS1_KSEG0_BASE + TAB_OFF); /* PS1-layout */
    r[0xD8] = (u8)dir; /* PS1-layout */
    if (br) {
        r[0xDA] = 0; /* PS1-layout */
        ps1ram[TAB_OFF + 2] = br->neg ? 0x10 : 0x00; /* the sign byte of entry 0 */
        wr16(r + 0xE2, (u16)br->x); /* PS1-layout */
        wr16(r + 0xE4, (u16)br->z); /* PS1-layout */
        wr16(r + 0xDE, br->ang); /* PS1-layout */
    }
    fm_save(&base_img);
    sp_model(r, 0);
    fm_save(&want_img);
    fm_load(&base_img);
    st06__Stg_track_place_record(r);
    fm_save(&got_img);

    if (fm_cmp(what, "st06 Stg_track_place_record", &want_img, &got_img))
        ok = 0;
    else {
        fm_copy(&alt_img, &got_img);
        n_far_rejected += (unsigned)fm_far_controls(&want_img, &got_img, &alt_img, &n_far_run);
    }

    /* (1) by construction, on the C's result */
    for (j = 0; j < PS1_RAM_SIZE; j++)
        if (got_img.ram[j] != base_img.ram[j]) {
            u32 d = j - off;

            if (j < off || d >= 0x58 || !((d >= 0x14 && d < 0x1A) || (d >= 0x1C && d < 0x20) || (d >= 0x24 && d < 0x28) || d >= 0x56)) {
                fprintf(stderr, "st06 Stg_track_place_record (%s): by construction: a byte outside the five written fields changed at 0x%X\n", what, j);
                ok = 0;
                break;
            }
        }

    if (seen)
        for (f = 1; f <= NFLAW; f++) {
            fm_load(&base_img);
            sp_model(r, f);
            fm_save(&alt_img);
            if (!fm_equal(&alt_img, &want_img))
                seen[f]++;
        }
    fm_load(&base_img);
    return ok;
}

void functest_st06_Stg_track_place_record(void) {
    FmImg *keep = malloc(sizeof(FmImg));
    unsigned i, f, seen[NFLAW + 1] = {0};
    u32 s = 0x7A15C3E9u;

    FT_CHECK(keep != NULL);
    fm_save(keep);
    fm_pattern();
    fm_save(&base_img);
    for (i = 0; i < 600; i++) {
        u32 seed, k, dir;
        char name[32];

#define NEXT() (s = s * 1664525u + 1013904223u, s >> 8)
        seed = NEXT();
        k = NEXT() % 8u;
        dir = (NEXT() % 4u == 0) ? (NEXT() & 0xFFu) : (NEXT() % 4u); /* mostly 0..3, a quarter any byte */
#undef NEXT
        snprintf(name, sizeof name, "random %u", i);
        FT_CHECK(run_case(name, seed, k, dir, 1, NULL, seen));
    }
    /* literal boundary rows: both signed limits, every dir, the four axis angles, both signs (the asm wraps, addu/subu) */
    {
        static const s16 lim[2] = {32767, -32768};
        static const u16 angs[4] = {0, 0x400, 0x800, 0xC00};
        unsigned d, l, a, n, row = 0;

        for (d = 0; d < 4; d++)
            for (l = 0; l < 2; l++)
                for (a = 0; a < 4; a++)
                    for (n = 0; n < 2; n++) {
                        BRow br;
                        char name[48];

                        br.x = br.z = lim[l];
                        br.ang = angs[a];
                        br.neg = (int)n;
                        snprintf(name, sizeof name, "limit %u (dir %u x=z=%d ang 0x%X neg %u)", row++, d, lim[l], angs[a], n);
                        FT_CHECK(run_case(name, 0x1234u + row, row % 8u, d, 0, &br, seen));
                    }
    }
    FT_CHECK(n_far_run > 0 && n_far_rejected == n_far_run);
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st06 Stg_track_place_record: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    fm_load(keep);
    free(keep);
}
