/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, shifts and field values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `Stg_route_turn_advance` of the st06 overlay (src/ovl/st06/text_80117290.c; the C symbol of the PC build is st06__Stg_route_turn_advance): it turns the facing f56 of the
 * stage record `r` toward the halfword t at +0xE4 and then moves the record. The expectation comes from the original asm, read instruction by instruction (Stg_route_turn_advance.s of the matching
 * build's split, 424 bytes). With f = (s16)the halfword at +0x56, t = (s16)the halfword at +0xE4, ad = |f - t|:
 *   - ad >= 0x800 (the long way round) and t < f: f56 = (f + 0x14) & 0xFFF; ad >= 0x800 and not t < f: f56 = (f - 0x14) & 0xFFF; ad < 0x800 and t < f: f56 = (f - 0x14) & 0xFFF; ad < 0x800 and
 *     not t < f: f56 = (f + 0x14) & 0xFFF (a halfword store each time);
 *   - the step is finished when, with n = the new f56, ad' = |n - t| (rechecked for the long-way cases): long way, t < f: ad' < 0x800 and not n < t; long way, not t < f: ad' < 0x800 and not t < n; short
 *     way, t < f: not t < n; short way, not t < f: not n < t. Finished: f56 = t, the byte at +0x09 = 3, Stg_route_point_event(r). Not finished: neither;
 *   - always: with s = r + 0xCC, f44 -= f4C when (s16)the halfword at s+0x1C < (s16)the halfword at s+0x1A, else f44 += f4C (a halfword store, f4C the halfword at +0x4C);
 *     Actor_move_by_heading(r, (s16)f44, 0, 0); Stg_route_actor_hit_on_contact(r); the halfword at s+0x18 = Bearing_between_svec(r+0x14, St06_route_points + (u8)s[0x20] * 8) & 0xFFF.
 * Stg_route_point_event, Actor_move_by_heading, Stg_route_actor_hit_on_contact and Bearing_between_svec are the real functions (their own tests cover them); the model calls them on the same arguments, with the whole memory put back
 * between the model and the C, so what they see is equal. Nothing else is read or written: the whole RAM and scratchpad must equal the model's.
 *
 * Fixture. The table St06_route_points (8-byte entries, indexed by the byte at +0xEC) holds random bytes; a 16 x 16 map of flat tiles (see st06_Stg_track_actor_tilt_to_ground) is in the scratchpad, and half of the cases
 * keep the positions inside it, so Stg_route_actor_hit_on_contact's probe walks no boxes. Two modes: A (the byte at +0xEC = 2, +0x0A = 1, bit 0 of +0xEE set) in which Stg_route_point_event is a no-op, so the f09 = 3 store and
 * the f56 = t store stay visible; B (+0xEC in 0, 1, 3) in which Stg_route_point_event resets f09 and rewrites f56 from the table (a skipped call is visible).
 *
 * Expectations. (1) By construction (neither the C nor the model): in mode A the halfword at +0x56 ends as t or as f + 0x14 or f - 0x14 (mod 0x1000), and a step that is not finished leaves +0x09 as
 * it was. (2) `sp_model()`: the asm on the live image; after the call the whole of RAM and the scratchpad must equal the model's. Model-only controls (each must differ from the asm model on at least
 * three cases): the step 0x15, the long-way threshold 0x400, f56 = t not stored, f09 = 4, no abs in ad, the step mask 0x7FF, the turn direction reversed, the f44 sign reversed, the +0x1C/+0x1A compare
 * reversed, Stg_route_point_event not run, Actor_move_by_heading given offset 1, Stg_route_actor_hit_on_contact not run, the table scale 4, the final mask 0x7FF. */
#include "functest.h"

#include "common.h"
#include "fullmem.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "runtime.h"
#include "wraps.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st06__Stg_route_turn_advance(StgRec *arg0);
void st06__Stg_route_point_event(StgRec *arg0);
void st06__Stg_route_actor_hit_on_contact(StgMove *arg0);
void Actor_move_by_heading(u8 *rec, s32 a, s32 b, s32 c);
s32 Bearing_between_svec(SVECTOR *a, SVECTOR *b);

#define NFLAW 14
#define TAB_OFF 0x0012B884u /* St06_route_points */

static FmImg base_img, got_img, want_img, alt_img;
static unsigned n_far_run, n_far_rejected;

static u8 *at(u8 *r, u32 o) { return r + o; }
static s16 rdh(u8 *r, u32 o) { s16 v; memcpy(&v, at(r, o), 2); return v; }
static void wrh(u8 *r, u32 o, u32 v) { u16 h = (u16)v; memcpy(at(r, o), &h, 2); }
static void wrw(u8 *r, u32 o, u32 v) { memcpy(at(r, o), &v, 4); }
static void wr16g(u8 *p, u16 v) { memcpy(p, &v, 2); }
static void wr32g(u8 *p, u32 v) { memcpy(p, &v, 4); }

/* the asm on the live image (the callees are the real ones); flaw 0 is the asm, 1.. the model-only controls */
static void sp_model(u8 *r, unsigned flaw) {
    s32 f = rdh(r, 0x56), t = rdh(r, 0xE4), ad, n, step = flaw == 1 ? 0x15 : 0x14, thr = flaw == 2 ? 0x400 : 0x800;
    u32 mask = flaw == 6 ? 0x7FFu : 0xFFFu;
    int lower = t < f, fin, sgn;
    s32 f44;

    ad = f - t;
    if (ad < 0 && flaw != 5)
        ad = -ad;
    if (flaw == 7)
        lower = !lower;
    sgn = lower ? -1 : 1; /* the direction of the step */
    if (ad >= thr)
        sgn = -sgn; /* the long way round */
    if (flaw == 7)
        sgn = -sgn; /* undone by the reversed lower above: reverse once more so that the control really turns the other way */
    n = (s32)(((u32)(f + sgn * step)) & mask);
    wrh(r, 0x56, (u32)n);
    if (ad >= thr) {
        s32 ad2 = n - t;

        if (ad2 < 0 && flaw != 5)
            ad2 = -ad2;
        fin = ad2 < thr && !(lower ? n < t : t < n);
    } else {
        fin = !(lower ? t < n : n < t);
    }
    if (fin) {
        if (flaw != 3)
            wrh(r, 0x56, (u32)t);
        r[9] = flaw == 4 ? 4 : 3; /* PS1-layout */
        if (flaw != 10)
            st06__Stg_route_point_event((StgRec *)r);
    }
    f44 = rdh(r, 0x44);
    {
        int less = rdh(r, 0xCC + 0x1C) < rdh(r, 0xCC + 0x1A);

        if (flaw == 9)
            less = !less;
        if ((less ? 1 : 0) != (flaw == 8 ? 1 : 0))
            f44 = (s16)(f44 - rdh(r, 0x4C));
        else
            f44 = (s16)(f44 + rdh(r, 0x4C));
    }
    wrh(r, 0x44, (u32)f44);
    Actor_move_by_heading(r, flaw == 11 ? 1 : f44, 0, 0);
    if (flaw != 12)
        st06__Stg_route_actor_hit_on_contact((StgMove *)r);
    {
        u32 idx = r[0xEC] /* PS1-layout */;
        s32 v = Bearing_between_svec((SVECTOR *)at(r, 0x14), (SVECTOR *)(ps1ram + TAB_OFF + idx * (flaw == 13 ? 4u : 8u)));

        wrh(r, 0xCC + 0x18, (u32)v & (flaw == 14 ? 0x7FFu : 0xFFFu));
    }
}

static int run_case(const char *what, u32 seed, u32 k, int mode_a, int aligned, u32 fmode, unsigned seen[NFLAW + 1]) {
    u32 j, s = seed * 2654435761u + 12345u, off = 0x001F4000u + k * 0x400u;
    u8 *r = ps1ram + off;
    int ok = 1;
    unsigned f;

    fm_load(&base_img);
    for (j = 0; j < 0x100; j++) { /* the record's fields: random bytes */
        s = s * 1664525u + 1013904223u;
        r[j] = (u8)(s >> 16);
    }
    wrw(r, 0x78, PS1_KSEG0_BASE + off + 0x200u);
    if (mode_a) {
        r[0xEC] = 2; /* PS1-layout */
        r[0x0A] = 1; /* PS1-layout */
        r[0xEE] |= 1; /* PS1-layout */
    } else {
        r[0xEC] = (u8)((s >> 20) % 3u == 0 ? 0 : ((s >> 20) % 3u == 1 ? 1 : 3)); /* PS1-layout */
    }
    {
        s32 d = (s16)rdh(r, 0x56);

        s = s * 1664525u + 1013904223u;
        switch (fmode) {
        case 0: /* a short distance: finished or one step */
            wrh(r, 0x56, (u32)(rdh(r, 0xE4) & 0xFFF));
            d = (s32)((s >> 16) % 0x61u) - 0x30;
            wrh(r, 0x56, (u32)((rdh(r, 0xE4) & 0xFFF) + d));
            break;
        case 1: /* across the wrap */
            wrh(r, 0x56, (s >> 16) % 0x30u);
            wrh(r, 0xE4, 0x1000u - (s >> 8) % 0x30u);
            if ((s >> 4) & 1) {
                wrh(r, 0xE4, (s >> 16) % 0x30u);
                wrh(r, 0x56, 0x1000u - (s >> 8) % 0x30u);
            }
            break;
        case 2: /* the whole range */
            wrh(r, 0x56, (s >> 8) & 0xFFFu);
            wrh(r, 0xE4, (s >> 20) & 0xFFFu);
            break;
        default: /* any halfword */
            break;
        }
    }
    if (aligned) { /* positions inside the map (x, z in 0..0x1FFF), the fixed-point words agreeing */
        u32 x, z, x2, z2;

        s = s * 1664525u + 1013904223u;
        x = (s >> 8) & 0x1FFFu;
        z = (s >> 18) & 0x1FFFu;
        s = s * 1664525u + 1013904223u;
        x2 = (s >> 8) & 0x1FFFu;
        z2 = (s >> 18) & 0x1FFFu;
        wrh(r, 0x14, x);
        wrh(r, 0x18, z);
        wrw(r, 0x1C, x << 16);
        wrw(r, 0x24, z << 16);
        wrh(r, 0x2C, x2);
        wrh(r, 0x30, z2);
    }
    fm_save(&base_img);
    sp_model(r, 0);
    fm_save(&want_img);
    fm_load(&base_img);
    st06__Stg_route_turn_advance((StgRec *)r);
    fm_save(&got_img);

    if (fm_cmp(what, "st06 Stg_route_turn_advance", &want_img, &got_img))
        ok = 0;
    else {
        fm_copy(&alt_img, &got_img);
        n_far_rejected += (unsigned)fm_far_controls(&want_img, &got_img, &alt_img, &n_far_run);
    }

    /* (1) by construction, on the C's result */
    if (mode_a) {
        s32 f0 = rdh(base_img.ram + off, 0x56), t0 = rdh(base_img.ram + off, 0xE4), fn = rdh(got_img.ram + off, 0x56);

        if (fn != t0 && fn != (s32)((u32)(f0 + 0x14) & 0xFFFu) && fn != (s32)((u32)(f0 - 0x14) & 0xFFFu)) {
            fprintf(stderr, "st06 Stg_route_turn_advance (%s): by construction: f56 is neither t nor a step from f\n", what);
            ok = 0;
        }
        if (fn != t0 && got_img.ram[off + 9] != base_img.ram[off + 9]) {
            fprintf(stderr, "st06 Stg_route_turn_advance (%s): by construction: an unfinished step changed +0x09\n", what);
            ok = 0;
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

/* the sound queue is not under test (Stg_route_actor_hit_on_contact posts to it): a no-op double */
static void h_snd(s16 id, void *pos) { (void)id; (void)pos; }

void functest_st06_Stg_route_turn_advance(void) {
    FmImg *keep = malloc(sizeof(FmImg));
    unsigned i, f, seen[NFLAW + 1] = {0};
    u32 s = 0x3C91E5A3u;

    FT_CHECK(keep != NULL);
    fm_save(keep);
    ft_hook_Sound_queue_command_at = h_snd;
    fm_pattern();
    /* the map of flat tiles (as st06_Stg_track_actor_tilt_to_ground), and a random table of 8-byte entries from one entry before St06_route_points on */
    g_scratch[0x40] = 0x40;
    g_scratch[0x41] = 0x40;
    wr16g(g_scratch + 0x44, 16);
    wr16g(g_scratch + 0x46, 16);
    wr32g(g_scratch + 0x48, PS1_KSEG0_BASE + 0x001E0000u);
    for (i = 0; i < 256; i++) {
        s = s * 1664525u + 1013904223u;
        wr16g(ps1ram + 0x001E0000u + 2 * i, (u16)(0x8000u | ((s >> 12) & 0x7FFFu)));
    }
    for (i = 0; i < 0x808; i++) {
        s = s * 1664525u + 1013904223u;
        ps1ram[TAB_OFF - 8 + i] = (u8)(s >> 16);
    }
    fm_save(&base_img);
    for (i = 0; i < 600; i++) {
        u32 seed, k, fmode;
        int mode_a, aligned;
        char name[32];

#define NEXT() (s = s * 1664525u + 1013904223u, s >> 8)
        seed = NEXT();
        k = NEXT() % 8u;
        mode_a = (NEXT() % 3u) != 0;
        aligned = (NEXT() % 2u) == 0;
        fmode = NEXT() % 4u;
#undef NEXT
        snprintf(name, sizeof name, "random %u", i);
        FT_CHECK(run_case(name, seed, k, mode_a, aligned, fmode, seen));
    }
    FT_CHECK(n_far_run > 0 && n_far_rejected == n_far_run);
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st06 Stg_route_turn_advance: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    ft_hook_Sound_queue_command_at = NULL;
    fm_load(keep);
    free(keep);
}
