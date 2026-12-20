/* Equivalence test of `Actor_anim_step_secondary` (FAKEMATCH(frame-pad) since m7-mainpromo5; matched in m7-farmperm3) (src/main/actor_anim.c): the animation tick of an actor record's second set of fields
 * (+0xF8 the animation's entry table, +0xFC the current entry, +0x100 the word copied from it whose byte 1 is the hold count, +0x106 a halfword
 * set from the second argument; the third argument is not used). The expectation comes from the original asm, read instruction by instruction
 * (Actor_anim_step_secondary.s of the matching build's split):
 *
 *   - lw entry,0xFC; lbu hold,0x101; sh arg1,0x106; hold-1 stored back to 0x101 (a byte: 0 wraps to 0xFF); the rest only when the byte is 0
 *     (sll 24, bnez);
 *   - lb c,3(entry) (signed): c >= 0 -> entry+8 stored at 0xFC and the word at entry+8 stored at 0x100; c == -1 -> the byte at entry+1 stored at
 *     0x101; any other negative c -> anim(0xF8) + (c & 0x7F) * 8 stored at 0xFC and the word there stored at 0x100;
 *   - nothing else is written (the table, the other bytes of the record).
 *
 * Two independent expectations per call: (1) by construction: the three control classes (0..0x7F step, 0xFF repeat, 0x80..0xFE jump) as a switch on
 * the byte applied to a field snapshot; (2) `asm_model()`, the asm's branches in its own order on a shadow image. Neither calls the C. The data is
 * synthetic, in `ps1ram`: the record and a table of 8-byte entries at arbitrary offsets with guard bytes around them, random words, every control
 * byte value, hold counts around 0 and 1, junk in the unused argument. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

void Actor_anim_step_secondary(void *rec, s32 mode_or_control, s32 control);

#define REC_OFF 0x000C0000u /* an arbitrary record, 0x108 bytes used */
#define REC_SZ 0x110u
#define TAB_OFF 0x00100000u /* an arbitrary table of 0x600 bytes: 0xC0 entries, 0x40 of them below the entry used */
#define TAB_SZ 0x600u
#define GUARD 0x20u

static u32 rng_state = 0x323FCu;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static u32 get32(const u8 *p) {
    u32 v;
    memcpy(&v, p, 4);
    return v;
}
static void put32(u8 *p, u32 v) {
    memcpy(p, &v, 4);
}
static void put16(u8 *p, u32 v) {
    u16 h = (u16)v;
    memcpy(p, &h, 2);
}

/* the asm, on a record image `r` and a table image `tab` (the table's PS1 address is TABBASE) */
#define TABBASE (PS1_KSEG0_BASE + TAB_OFF)
static void asm_model(u8 *r, const u8 *tab, u32 a1) {
    u32 v0, v1, a2;
    v1 = get32(r + 0xFC); /* PS1-layout */
    v0 = r[0x101]; /* PS1-layout */
    put16(r + 0x106, a1); /* PS1-layout */
    v0 = v0 - 1;
    r[0x101] = (u8)v0; /* PS1-layout */
    if ((u32)(v0 << 24) != 0)
        return;
    a2 = (u32)(s32)(s8)tab[v1 - TABBASE + 3];
    if ((s32)a2 >= 0) {
        v0 = get32(r + 0xFC); /* PS1-layout */
        v1 = v0 + 8;
        put32(r + 0xFC, v1); /* PS1-layout */
        v0 = get32(tab + (v0 + 8 - TABBASE));
        put32(r + 0x100, v0); /* PS1-layout */
    } else if (a2 == 0xFFFFFFFFu) {
        v0 = tab[v1 - TABBASE + 1];
        r[0x101] = (u8)v0; /* PS1-layout */
    } else {
        v0 = a2 & 0x7F;
        v1 = get32(r + 0xF8); /* PS1-layout */
        v0 = v0 << 3;
        v1 = v1 + v0;
        put32(r + 0xFC, v1); /* PS1-layout */
        v0 = get32(tab + (v1 - TABBASE));
        put32(r + 0x100, v0); /* PS1-layout */
    }
}

/* by construction: the control byte's class applied to a field snapshot */
static void by_construction(u8 *r, const u8 *tab, u32 a1) {
    u32 entry = get32(r + 0xFC /* PS1-layout */), anim = get32(r + 0xF8); /* PS1-layout */
    u8 hold = (u8)(r[0x101] - 1); /* PS1-layout */
    u8 ctl;
    r[0x106] = (u8)a1; /* PS1-layout */
    r[0x107] = (u8)(a1 >> 8); /* PS1-layout */
    r[0x101] = hold; /* PS1-layout */
    if (hold != 0)
        return;
    ctl = tab[entry - TABBASE + 3]; /* read only now, as the asm does */
    if (ctl <= 0x7F) { /* step to the next entry */
        entry += 8;
        put32(r + 0xFC, entry); /* PS1-layout */
        memcpy(r + 0x100, tab + (entry - TABBASE), 4); /* PS1-layout */
    } else if (ctl == 0xFF) { /* repeat: the hold count again */
        r[0x101] = tab[entry - TABBASE + 1]; /* PS1-layout */
    } else { /* jump to entry ctl - 0x80 of the animation */
        entry = anim + (u32)(ctl - 0x80) * 8;
        put32(r + 0xFC, entry); /* PS1-layout */
        memcpy(r + 0x100, tab + (entry - TABBASE), 4); /* PS1-layout */
    }
}

/* hold count not reaching 0: the entry address (+0xFC) is never followed, so it may be anywhere (here outside RAM, where a translation aborts) */
static void run_nontransition(u8 hold, u32 entry_addr, int fill) {
    u8 img[GUARD + REC_SZ + GUARD], model[GUARD + REC_SZ + GUARD], built[GUARD + REC_SZ + GUARD];
    u8 timg[GUARD + TAB_SZ + GUARD];
    u32 k, a1 = rng(), a2 = rng();
    int ok;
    u8 *a = ps1ram + REC_OFF - GUARD;

    for (k = 0; k < sizeof(img); k++)
        img[k] = fill == 0 ? 0x00 : fill == 1 ? 0xFF : (u8)rng();
    for (k = 0; k < sizeof(timg); k++)
        timg[k] = (u8)rng();
    put32(img + GUARD + 0xF8, rng());
    put32(img + GUARD + 0xFC, entry_addr);
    img[GUARD + 0x101] = hold;
    memcpy(model, img, sizeof(img));
    memcpy(built, img, sizeof(img));
    asm_model(model + GUARD, timg + GUARD, a1);
    by_construction(built + GUARD, timg + GUARD, a1);
    memcpy(a, img, sizeof(img));

    Actor_anim_step_secondary(ps1ram + REC_OFF, (s32)a1, (s32)a2); /* must not abort */

    ok = memcmp(a, model, sizeof(img)) == 0;
    if (!ok)
        fprintf(stderr, "Actor_anim_step_secondary(non-transition, hold %u, entry 0x%08X, fill %d): differs from the asm model\n", hold, entry_addr, fill);
    FT_CHECK(ok);
    FT_CHECK(memcmp(a, built, sizeof(img)) == 0);
    FT_CHECK(a[GUARD + 0x101] == (u8)(hold - 1)); /* hold decremented */
    FT_CHECK(a[GUARD + 0x106] == (u8)a1 && a[GUARD + 0x107] == (u8)(a1 >> 8)); /* the halfword stored */
}

static void run_case(u8 ctl, u8 hold, int fill) {
    u8 img[GUARD + REC_SZ + GUARD], snap[GUARD + REC_SZ + GUARD], model[GUARD + REC_SZ + GUARD], built[GUARD + REC_SZ + GUARD];
    u8 timg[GUARD + TAB_SZ + GUARD], tsnap[GUARD + TAB_SZ + GUARD];
    u32 k, idx = 1 + rng() % 0x40; /* an entry with 0x40 entries before it and after */
    u32 anim = TABBASE + (rng() % 8) * 8; /* the animation's table start: below the entry used */
    u32 a1 = rng(), a2 = rng();
    int ok;
    u8 *a = ps1ram + REC_OFF - GUARD, *ta = ps1ram + TAB_OFF - GUARD;

    for (k = 0; k < sizeof(img); k++)
        img[k] = fill == 0 ? 0x00 : fill == 1 ? 0xFF : (u8)rng();
    for (k = 0; k < sizeof(timg); k++)
        timg[k] = (u8)rng();
    put32(img + GUARD + 0xF8, anim);
    put32(img + GUARD + 0xFC, TABBASE + idx * 8);
    img[GUARD + 0x101] = hold;
    timg[GUARD + idx * 8 + 3] = ctl;
    memcpy(snap, img, sizeof(img));
    memcpy(tsnap, timg, sizeof(timg));
    memcpy(model, img, sizeof(img));
    memcpy(built, img, sizeof(img));
    asm_model(model + GUARD, timg + GUARD, a1);
    by_construction(built + GUARD, timg + GUARD, a1);

    memcpy(a, img, sizeof(img));
    memcpy(ta, timg, sizeof(timg));

    Actor_anim_step_secondary(ps1ram + REC_OFF, (s32)a1, (s32)a2);

    ok = memcmp(a, model, sizeof(img)) == 0;
    if (!ok)
        for (k = 0; k < sizeof(img); k++)
            if (a[k] != model[k]) {
                fprintf(stderr, "Actor_anim_step_secondary(ctl 0x%02X, hold %u, fill %d): the asm: byte 0x%X of the image: got 0x%02X, want 0x%02X\n", ctl, hold, fill, k, a[k], model[k]);
                break;
            }
    FT_CHECK(ok);
    ok = memcmp(a, built, sizeof(img)) == 0;
    if (!ok)
        for (k = 0; k < sizeof(img); k++)
            if (a[k] != built[k]) {
                fprintf(stderr, "Actor_anim_step_secondary(ctl 0x%02X, hold %u, fill %d): by construction: byte 0x%X of the image: got 0x%02X, want 0x%02X\n", ctl, hold, fill, k, a[k], built[k]);
                break;
            }
    FT_CHECK(ok);
    FT_CHECK(memcmp(ta, tsnap, sizeof(timg)) == 0); /* the table is only read */
    /* the model and the construction agree with each other too (a check of the test) */
    FT_CHECK(memcmp(model, built, sizeof(img)) == 0);
}

void functest_Actor_anim_step_secondary(void) {
    unsigned ctl, rep;
    static const u8 holds[] = {1, 2, 0, 0x80, 0xFF, 7};

    memset(ps1ram + REC_OFF - GUARD, 0, GUARD + REC_SZ + GUARD);
    memset(ps1ram + TAB_OFF - GUARD, 0, GUARD + TAB_SZ + GUARD);
    for (ctl = 0; ctl < 256; ctl++) {
        for (rep = 0; rep < sizeof(holds); rep++) {
            run_case((u8)ctl, holds[rep], 0);
            run_case((u8)ctl, holds[rep], 1);
            run_case((u8)ctl, holds[rep], 2);
        }
        run_case((u8)ctl, (u8)(1 + rng() % 255), 2);
    }
    /* hold 2..0xFF or 0 (wraps to 0xFF): the hold count never reaches 0, so an entry address outside RAM must not be followed */
    {
        static const u8 nh[] = {2, 3, 0, 0x80, 0xFF};
        static const u32 bad[] = {0x1234u, 0u, 0x00200000u, PS1_KSEG0_BASE + 0x00200000u, PS1_KSEG0_BASE + 0x01000000u, 0xFFFFFFFFu};
        unsigned i, j;
        for (i = 0; i < sizeof(nh); i++)
            for (j = 0; j < sizeof(bad) / sizeof(bad[0]); j++) {
                run_nontransition(nh[i], bad[j], 0);
                run_nontransition(nh[i], bad[j], 2);
            }
    }
    memset(ps1ram + REC_OFF - GUARD, 0, GUARD + REC_SZ + GUARD);
    memset(ps1ram + TAB_OFF - GUARD, 0, GUARD + TAB_SZ + GUARD);
}
