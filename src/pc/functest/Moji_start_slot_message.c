/* Equivalence test of the FUNCTIONAL `Moji_start_slot_message` (src/main/collide_moji_hud.c): starts a message in one of the five text slots (the 0xC4-byte records at
 * Moji_work). Group C of the card design (the card screens start their texts with it), first entered on the title's Continue. Its callee Cd_enqueue_2 is C
 * and MATCHING, so it runs for real (it appends a kind-2 record {2, file, arg8, argC} at the tail word D_800989A4 and moves the tail on by 0x10; with arg8 = 1
 * it first removes the queued kind-2/arg8-1 records past the first: the queue of a case holds none, so the scan finds only the record of an earlier call of
 * the same function, and two calls in a row leave one record).
 * The expectation comes from the original asm, read instruction by instruction (Moji_start_slot_message.s of the matching build's split), slot s, text t, entry n:
 *
 *   - D_80098A58 (lw, gp) is ANDed with 0x400000 and Frame_skip_scene_draw is loaded: either nonzero returns 0 with nothing else touched;
 *   - the record is R = Moji_work + s*0xC4 (s*3 << 4, + s, << 2); if the word at R has 0x40000 Cd_enqueue_2(0, 1, 0) runs; then for s != 4 the word at
 *     D_800BB9C8 (slot 4's record) is loaded after that and, with 0x40000, Cd_enqueue_2(0, 1, 0) runs again; D_800BB9C8 := 0 and the halfword D_800BBA8A := 0xFF
 *     (slot 4's +0xC2); the word to store at R is 0x80000000 either way;
 *   - then, in this order: R+0 := 0x80000000; byte R+0x3F := 1; byte R+0x3E := 0, then the byte R+0x3E is loaded (the colour, 0) and kept in a register;
 *     halfword R+0xC2 := n & 0xFF; halfwords R+4, +8, +0xA, +0xC, +0xE := 0; byte R+0x3C := the loaded colour; n & 0xFF == 0xFF: words R+0x48 := t, R+0x6C := t,
 *     R+0x44 := 0; else the halfword at t + 2*(n & 0xFF) (lhu) is loaded, R+0x44 := t, R+0x48 := R+0x6C := t + that;
 *   - then byte R+0x3A := 2, R+0x3D := 3, R+0x71, +0x72, +0x73, +0x7D, +0x7E, +0x7F, +0x3B := 0, R+0x78 := 0x80, R+0x70 := the colour, halfwords R+0xC0, +0xBE,
 *     +0x38, +0xBC := 0, the word R+0x14 := the word loaded back from R+0x6C; D_80098A58 := (D_80098A58 | 0x80000000) | (0x8000000 >> s) (srav); returns 1.
 *
 * Two independent expectations per case: (1) by construction: the field list of a started message as a table of (offset, size, value) with the two
 * derived values (the text address and the table lookup), the queue records by a count; (2) `asm_model()`, the asm's loads and stores in the asm's order on
 * a shadow image, the colour and the word at +0x6C read back from the image where the asm reads them back. Neither calls the C. Two literal rows give a
 * complete expected record (every byte, from a base pattern) for hand-checked cases. Synthetic data in `ps1ram`: the five records with a margin, random,
 * with the flag words chosen per case, the text table window (random halfwords), the queue window and tail word, the words D_80098A58 and Frame_skip_scene_draw with
 * their neighbours; every byte of every window is compared. Cases: every slot x every blocking combination x the flag words x entries 0, 1, 0x7F, 0xFE, 0xFF,
 * 0x100, 0x1FF, -1 and every one of the 256 low bytes, plus a seeded sweep; path counters; flawed-model controls (each defect must be seen).
 * Not covered: a slot above 4 (no caller passes one; the record would lie past the five), Cd_enqueue_2's removal scan on a queue that holds such records from before (kept out of the queue by construction,
 * and the function is MATCHING), a queue tail outside the window, an odd text address (the halfword load would fault on a PS1). */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "mojislot.h"
#include "ps1ptr.h"
#include "ramimg.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

#define REC 0x000BB6B8u /* Moji_work */
#define RECLEN 0xC4u
#define R_LO (REC - 0x40u)
#define R_LEN (5u * RECLEN + 0x80u)
#define REC4 0x000BB9C8u /* D_800BB9C8 */
#define H_BBA8A 0x000BBA8Au
#define Q_OFF 0x000A3A40u /* Cd_request_queue */
#define Q_LEN 0x100u
#define TAIL_OFF 0x00098990u
#define TAIL_LEN 0x20u
#define TAIL_W 0x000989A4u
#define F_OFF 0x00098A40u /* the window of D_80098A58 */
#define F_LEN 0x30u
#define F_58 0x00098A58u
#define B_OFF 0x00098810u /* the window of Frame_skip_scene_draw */
#define B_LEN 0x30u
#define B_24 0x00098824u
#define T_OFF 0x000C5000u /* the text table window */
#define T_LEN 0x400u

typedef struct {
    u32 lo, len;
} Win;
static const Win W[6] = {{R_LO, R_LEN}, {Q_OFF, Q_LEN}, {TAIL_OFF, TAIL_LEN}, {F_OFF, F_LEN}, {B_OFF, B_LEN}, {T_OFF, T_LEN}};
#define WMAX 0x500u
static u8 before[6][WMAX], want_c[6][WMAX], want_m[6][WMAX];
static u8 shadow[PS1_RAM_SIZE]; /* the whole of ps1ram as it must be after the call: the pre-image, the six windows replaced by the expectation */
#define STRAY_OFF 0x001EFFFFu /* the control store: outside every window */

static u32 rng_state = 0x5382Cu;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static int flaw; /* the flawed-model controls: 0 = the faithful models */
enum { FLAW_MAX = 8 };

static u8 *at(u8 img[6][WMAX], u32 off) {
    u32 w;

    for (w = 0; w < 6; w++) {
        if (off >= W[w].lo && off < W[w].lo + W[w].len) {
            return img[w] + (off - W[w].lo);
        }
    }
    return NULL;
}
static u8 ld8(u8 img[6][WMAX], u32 off) {
    u8 *p = at(img, off);

    if (flaw == 0) { /* a flawed model may leave the windows: that is a difference, not a test error */
        FT_CHECK(p != NULL);
    }
    return p ? *p : 0;
}
static u16 ld16(u8 img[6][WMAX], u32 off) {
    return (u16)(ld8(img, off) | (ld8(img, off + 1) << 8));
}
static u32 ld32(u8 img[6][WMAX], u32 off) {
    return (u32)ld16(img, off) | ((u32)ld16(img, off + 2) << 16);
}
static void st8(u8 img[6][WMAX], u32 off, u8 v) {
    u8 *p = at(img, off);

    if (flaw == 0) {
        FT_CHECK(p != NULL);
    }
    if (p) {
        *p = v;
    }
}
static void st16(u8 img[6][WMAX], u32 off, u16 v) {
    st8(img, off, (u8)v);
    st8(img, off + 1, (u8)(v >> 8));
}
static void st32(u8 img[6][WMAX], u32 off, u32 v) {
    st16(img, off, (u16)v);
    st16(img, off + 2, (u16)(v >> 16));
}

/* Cd_enqueue_2(0, 1, 0), as its asm does it: every record past the first with kind 2 and arg8 1 is removed (the later records move up, the tail
 * moves back by 0x10), then {2, 0, 1, 0} is written at the tail and the tail moves on. The second of two calls in a row removes the first's record. */
static void enq(u8 img[6][WMAX]) {
    u32 t = ld32(img, TAIL_W);
    u32 o, p, d;

    for (p = Q_OFF + 0x10u; p < ld32(img, TAIL_W) - PS1_KSEG0_BASE; p += 0x10u) {
        if (ld32(img, p) == 2 && ld32(img, p + 8) == 1) {
            u32 end = ld32(img, TAIL_W) - PS1_KSEG0_BASE;

            for (d = p; d + 0x10u < end; d += 0x10u) {
                st32(img, d, ld32(img, d + 0x10));
                st32(img, d + 4, ld32(img, d + 0x14));
                st32(img, d + 8, ld32(img, d + 0x18));
                st32(img, d + 12, ld32(img, d + 0x1C));
            }
            st32(img, TAIL_W, ld32(img, TAIL_W) - 0x10u);
        }
    }
    t = ld32(img, TAIL_W);
    o = t - PS1_KSEG0_BASE;
    st32(img, o, 2);
    st32(img, o + 4, 0);
    st32(img, o + 8, 1);
    st32(img, o + 12, 0);
    st32(img, TAIL_W, t + 0x10u);
}

static int p_noenq, p_block_f, p_block_b, p_enq_own, p_enq_s4, p_enq_both, p_ff, p_tab, p_slot4, p_other;

/* the asm's loads and stores, in its order */
static s32 asm_model(u8 img[6][WMAX], s32 slot, u32 text, s32 entry) {
    u32 r, v, colour, e, a, w6c;

    if ((ld32(img, F_58) & 0x400000u) != 0) {
        return flaw == 8 ? 1 : 0;
    }
    if (ld32(img, B_24) != 0) {
        return 0;
    }
    r = REC + (u32)(((slot * 2 + slot) << 4) + slot) * 4u;
    if ((ld32(img, r) & 0x40000u) != 0) {
        enq(img);
    }
    if (flaw == 6 ? slot != 3 : slot != 4) {
        if ((ld32(img, REC4) & (flaw == 1 ? 0x80000u : 0x40000u)) != 0) {
            enq(img);
        }
        st32(img, REC4, 0);
        if (flaw != 5) {
            st16(img, H_BBA8A, 0xFF);
        }
    }
    v = (1u << 31);
    st32(img, r, v);
    st8(img, r + 0x3F, 1);
    st8(img, r + 0x3E, 0);
    colour = ld8(img, r + 0x3E);
    e = (u32)entry & (flaw == 4 ? 0x7Fu : 0xFFu);
    st16(img, r + 0xC2, (u16)e);
    st16(img, r + 4, 0);
    st16(img, r + 8, 0);
    st16(img, r + 0xA, 0);
    st16(img, r + 0xC, 0);
    st16(img, r + 0xE, 0);
    st8(img, r + 0x3C, (u8)colour);
    if (e != 0xFFu) {
        a = (u32)ld16(img, (text - PS1_KSEG0_BASE) + (flaw == 7 ? e : 2u * e));
        st32(img, r + 0x44, text);
        st32(img, r + 0x48, text + a);
        st32(img, r + 0x6C, text + a);
    } else {
        st32(img, r + 0x48, text);
        st32(img, r + 0x6C, text);
        st32(img, r + 0x44, 0);
    }
    colour = ld8(img, r + 0x3E);
    w6c = ld32(img, r + 0x6C);
    st8(img, r + 0x3A, 2);
    st8(img, r + 0x3D, 3);
    st8(img, r + 0x71, 0);
    st8(img, r + 0x72, 0);
    st8(img, r + 0x73, 0);
    st8(img, r + 0x7D, 0);
    st8(img, r + 0x7E, 0);
    st8(img, r + 0x7F, 0);
    st8(img, r + 0x3B, 0);
    st8(img, r + 0x78, flaw == 2 ? 0x7F : 0x80);
    st8(img, r + 0x70, (u8)colour);
    v = ld32(img, F_58);
    st16(img, r + 0xC0, 0);
    st16(img, r + 0xBE, 0);
    st16(img, r + 0x38, 0);
    st16(img, r + 0xBC, 0);
    st32(img, r + 0x14, w6c);
    v |= (1u << 31);
    v |= (u32)((s32)0x08000000 >> (flaw == 3 ? 0 : slot));
    st32(img, F_58, v);
    return 1;
}

/* by construction: the fields of a started message as (offset, size, value) and the queue by a count */
typedef struct {
    u16 off;
    u8 size;
    u32 val;
} Field;

static s32 by_construction(u8 img[6][WMAX], s32 slot, u32 text, s32 entry) {
    u32 r = REC + (u32)slot * RECLEN;
    u32 e = (u32)entry & 0xFFu;
    u32 tx, w6c, w44, i, flags, n = 0;
    Field f[40];
    u32 nf = 0;
    s32 slot4 = slot == 4;

    if ((ld32(img, F_58) & 0x400000u) != 0 || ld32(img, B_24) != 0) {
        return 0;
    }
    n += (ld32(img, r) & 0x40000u) != 0;
    if (!slot4) {
        n += (ld32(img, REC4) & 0x40000u) != 0;
    }
    if (n != 0) { /* one or two calls: the second removes the first's record, so the net effect is one record {2, 0, 1, 0} and the tail on by 0x10 */
        u32 t = ld32(img, TAIL_W) - PS1_KSEG0_BASE;

        st32(img, t, 2);
        st32(img, t + 4, 0);
        st32(img, t + 8, 1);
        st32(img, t + 12, 0);
        st32(img, TAIL_W, ld32(img, TAIL_W) + 0x10u);
    }
    if (!slot4) {
        st32(img, REC4, 0);
        st16(img, H_BBA8A, 0xFF);
    }
    if (e != 0xFFu) {
        tx = text + ld16(img, (text - PS1_KSEG0_BASE) + 2u * e);
        w6c = tx;
        w44 = text;
    } else {
        tx = text;
        w6c = text;
        w44 = 0;
    }
    {
        static const struct {
            u16 off;
            u8 size;
        } Z[] = {{0x04, 2}, {0x08, 2}, {0x0A, 2}, {0x0C, 2}, {0x0E, 2}, {0x38, 2}, {0xBC, 2}, {0xBE, 2}, {0xC0, 2}, {0x3B, 1}, {0x3C, 1}, {0x3E, 1}, {0x70, 1},
                 {0x71, 1}, {0x72, 1}, {0x73, 1}, {0x7D, 1}, {0x7E, 1}, {0x7F, 1}};
        u32 k;

        for (k = 0; k < sizeof(Z) / sizeof(Z[0]); k++) {
            f[nf].off = Z[k].off;
            f[nf].size = Z[k].size;
            f[nf].val = 0;
            nf++;
        }
    }
    f[nf++] = (Field){0x00, 4, (1u << 31)};
    f[nf++] = (Field){0x3F, 1, 1};
    f[nf++] = (Field){0xC2, 2, e};
    f[nf++] = (Field){0x44, 4, w44};
    f[nf++] = (Field){0x48, 4, tx};
    f[nf++] = (Field){0x6C, 4, w6c};
    f[nf++] = (Field){0x3A, 1, 2};
    f[nf++] = (Field){0x3D, 1, 3};
    f[nf++] = (Field){0x78, 1, 0x80};
    f[nf++] = (Field){0x14, 4, w6c};
    for (i = 0; i < nf; i++) {
        if (f[i].size == 1) {
            st8(img, r + f[i].off, (u8)f[i].val);
        } else if (f[i].size == 2) {
            st16(img, r + f[i].off, (u16)f[i].val);
        } else {
            st32(img, r + f[i].off, f[i].val);
        }
    }
    flags = ld32(img, F_58) | (1u << 31) | (0x08000000u >> slot);
    st32(img, F_58, flags);
    return 1;
}

static void fill_before(u32 flags98, u32 w824, u32 recflags, u32 rec4flags, u32 tabmode) {
    u32 w, i, o, nq;

    for (w = 0; w < 6; w++) {
        for (i = 0; i < W[w].len; i++) {
            before[w][i] = (u8)rng();
        }
    }
    /* the queue: no kind-2 record with arg8 1, a tail 1..5 records in */
    for (i = 0; i < Q_LEN; i += 16) {
        u32 k = rng() % 8u;

        if (k == 2) {
            k = (rng() & 1u) ? 6 : 3;
        }
        st32(before, Q_OFF + i, k);
        if ((rng() & 7u) == 0) {
            st32(before, Q_OFF + i, 2);
            st32(before, Q_OFF + i + 8, 2u + (rng() % 5u));
        }
    }
    nq = 1u + rng() % 5u;
    st32(before, TAIL_W, PS1_KSEG0_BASE + Q_OFF + nq * 0x10u);
    st32(before, F_58, flags98);
    st32(before, B_24, w824);
    for (o = 0; o < 5; o++) {
        st32(before, REC + o * RECLEN, (rng() & ~0x40000u) | (((recflags >> o) & 1u) ? 0x40000u : 0));
    }
    st32(before, REC4, (rng() & ~0x40000u) | (rec4flags ? 0x40000u : 0));
    if (tabmode == 1) { /* small offsets */
        for (i = 0; i < 0x100; i++) {
            st16(before, T_OFF + 2 * i, (u16)(rng() & 0x3F));
        }
    }
}

static int ncalls, nbad;

static void run_case(s32 slot, u32 text, s32 entry, u32 flags98, u32 w824, u32 recflags, u32 rec4flags, u32 tabmode, int check_models) {
    u32 w;
    s32 rc, rm, rr;
    int ok = 1;

    fill_before(flags98, w824, recflags, rec4flags, tabmode);
    memcpy(want_c, before, sizeof(before));
    memcpy(want_m, before, sizeof(before));
    rc = by_construction(want_c, slot, text, entry);
    rm = asm_model(want_m, slot, text, entry);
    if (check_models) {
        FT_CHECK(rc == rm);
        for (w = 0; w < 6; w++) {
            FT_CHECK(memcmp(want_c[w], want_m[w], W[w].len) == 0);
        }
    } else {
        /* a flawed model must differ from the construction somewhere (counted by the caller) */
        if (rc != rm) {
            nbad++;
        }
        for (w = 0; w < 6; w++) {
            if (memcmp(want_c[w], want_m[w], W[w].len) != 0) {
                nbad++;
                break;
            }
        }
        return;
    }
    for (w = 0; w < 6; w++) {
        memcpy(ps1ram + W[w].lo, before[w], W[w].len);
        memcpy(shadow + W[w].lo, want_c[w], W[w].len);
    }
    rr = Moji_start_slot_message(slot, text, entry);
    ncalls++;
    /* all of ps1ram: the pre-image outside the windows, the construction inside; the first differing byte names a collateral store */
    if (memcmp(ps1ram, shadow, PS1_RAM_SIZE) != 0) {
        u32 d = 0;

        while (ps1ram[d] == shadow[d]) {
            d++;
        }
        fprintf(stderr, "Moji_start_slot_message: slot %d entry 0x%X: ps1ram differs from the expected image at offset 0x%X\n", slot, (u32)entry, d);
        ok = 0;
    }
    /* the control: one stray store outside every window must show in that comparison (checked on every case) */
    ps1ram[STRAY_OFF] ^= 1u;
    FT_CHECK(memcmp(ps1ram, shadow, PS1_RAM_SIZE) != 0);
    ps1ram[STRAY_OFF] ^= 1u;
    if (rc == 0) {
        if (flags98 & 0x400000u) {
            p_block_f++;
        } else {
            p_block_b++;
        }
    } else {
        u32 own = slot == 4 ? (rec4flags != 0) : ((recflags >> slot) & 1u);
        u32 n = own + (slot != 4 ? (rec4flags != 0) : 0);

        if (slot == 4) {
            p_slot4++;
        } else {
            p_other++;
        }
        if (n == 0) {
            p_noenq++;
        } else if (n == 2) {
            p_enq_both++;
        } else if (own) {
            p_enq_own++;
        } else {
            p_enq_s4++;
        }
        if (((u32)entry & 0xFFu) == 0xFFu) {
            p_ff++;
        } else {
            p_tab++;
        }
    }
    if (rr != rc) {
        ok = 0;
    }
    for (w = 0; w < 6; w++) {
        if (memcmp(ps1ram + W[w].lo, want_c[w], W[w].len) != 0) {
            ok = 0;
        }
    }
    if (!ok) {
        fprintf(stderr, "Moji_start_slot_message: slot %d entry 0x%X flags 0x%08X: result or memory differs\n", slot, (u32)entry, flags98);
    }
    FT_CHECK(ok);
}

/* two hand-checked cases as complete literal images of ALL of ps1ram: the prepattern 0xA5 everywhere, the windows set below, and the explicit deltas the start makes (the
 * record bytes from the tables, the flag word, slot 4's flags and halfword); every other byte must stay 0xA5 (or the window's value) */
static void literal_rows(void) {
    static const struct {
        u8 off;
        u8 val;
    } ROW_FF_SLOT2[] = {
        /* entry 0xFF, text 0x80100000 (little-endian bytes), colour 0: flags, speed, colour, sC2, zeros, the text words, the constants */
        {0x00, 0x00}, {0x01, 0x00}, {0x02, 0x00}, {0x03, 0x80}, {0x04, 0}, {0x05, 0}, {0x08, 0}, {0x09, 0}, {0x0A, 0}, {0x0B, 0}, {0x0C, 0}, {0x0D, 0}, {0x0E, 0}, {0x0F, 0},
        {0x14, 0x00}, {0x15, 0x00}, {0x16, 0x10}, {0x17, 0x80}, {0x38, 0}, {0x39, 0}, {0x3A, 2}, {0x3B, 0}, {0x3C, 0}, {0x3D, 3}, {0x3E, 0}, {0x3F, 1},
        {0x44, 0}, {0x45, 0}, {0x46, 0}, {0x47, 0}, {0x48, 0x00}, {0x49, 0x00}, {0x4A, 0x10}, {0x4B, 0x80}, {0x6C, 0x00}, {0x6D, 0x00}, {0x6E, 0x10}, {0x6F, 0x80},
        {0x70, 0}, {0x71, 0}, {0x72, 0}, {0x73, 0}, {0x78, 0x80}, {0x7D, 0}, {0x7E, 0}, {0x7F, 0}, {0xBC, 0}, {0xBD, 0}, {0xBE, 0}, {0xBF, 0}, {0xC0, 0}, {0xC1, 0},
        {0xC2, 0xFF}, {0xC3, 0x00}};
    static const struct {
        u8 off;
        u8 val;
    } ROW_TAB_SLOT0[] = {
        /* entry 3 in the table at 0x800C5000 whose halfword 3 is 0x0123: the string is at 0x800C5123 */
        {0x00, 0x00}, {0x01, 0x00}, {0x02, 0x00}, {0x03, 0x80}, {0x04, 0}, {0x05, 0}, {0x08, 0}, {0x09, 0}, {0x0A, 0}, {0x0B, 0}, {0x0C, 0}, {0x0D, 0}, {0x0E, 0}, {0x0F, 0},
        {0x14, 0x23}, {0x15, 0x51}, {0x16, 0x0C}, {0x17, 0x80}, {0x38, 0}, {0x39, 0}, {0x3A, 2}, {0x3B, 0}, {0x3C, 0}, {0x3D, 3}, {0x3E, 0}, {0x3F, 1},
        {0x44, 0x00}, {0x45, 0x50}, {0x46, 0x0C}, {0x47, 0x80}, {0x48, 0x23}, {0x49, 0x51}, {0x4A, 0x0C}, {0x4B, 0x80}, {0x6C, 0x23}, {0x6D, 0x51}, {0x6E, 0x0C}, {0x6F, 0x80},
        {0x70, 0}, {0x71, 0}, {0x72, 0}, {0x73, 0}, {0x78, 0x80}, {0x7D, 0}, {0x7E, 0}, {0x7F, 0}, {0xBC, 0}, {0xBD, 0}, {0xBE, 0}, {0xBF, 0}, {0xC0, 0}, {0xC1, 0},
        {0xC2, 0x03}, {0xC3, 0x00}};
    u8 want[RECLEN];
    u32 i, s;

    for (s = 0; s < 2; s++) {
        u32 slot = s == 0 ? 2u : 0u;
        u32 r = REC + slot * RECLEN;
        u32 flags98 = 0x00001234u; /* bit 22 clear */
        s32 rr;
        u32 text = s == 0 ? PS1_KSEG0_BASE + 0x00100000u : PS1_KSEG0_BASE + T_OFF;
        s32 entry = s == 0 ? 0xFF : 3;
        u32 n = s == 0 ? (u32)sizeof(ROW_FF_SLOT2) / 2 : (u32)sizeof(ROW_TAB_SLOT0) / 2;

        memset(ps1ram, 0xA5, PS1_RAM_SIZE); /* the known prepattern of all of RAM; the named windows below, then the explicit deltas */
        memset(ps1ram + R_LO, 0xA5, R_LEN);
        memset(ps1ram + Q_OFF, 0, Q_LEN);
        memset(ps1ram + T_OFF, 0, T_LEN);
        memset(ps1ram + F_OFF, 0xA5, F_LEN);
        memset(ps1ram + B_OFF, 0xA5, B_LEN);
        memset(ps1ram + TAIL_OFF, 0, TAIL_LEN);
        *(u16 *)(ps1ram + T_OFF + 6) = 0x0123;
        *(u32 *)(ps1ram + F_58) = flags98;
        *(u32 *)(ps1ram + B_24) = 0;
        *(u32 *)(ps1ram + TAIL_W) = PS1_KSEG0_BASE + Q_OFF;
        /* no running text: the two flag words are 0 */
        *(u32 *)(ps1ram + r) = 0;
        *(u32 *)(ps1ram + REC4) = 0;
        memset(want, 0xA5, sizeof(want));
        for (i = 0; i < n; i++) {
            if (s == 0) {
                want[ROW_FF_SLOT2[i].off] = ROW_FF_SLOT2[i].val;
            } else {
                want[ROW_TAB_SLOT0[i].off] = ROW_TAB_SLOT0[i].val;
            }
        }
        /* the expected image of ALL of ps1ram: the pre-image just set up, the record := the literal bytes, the flag word, slot 4's flags and halfword; nothing else */
        ri_begin();
        ri_copy(r, want, RECLEN);
        ri_set32(F_58, flags98 | (1u << 31) | (0x08000000u >> slot));
        ri_set32(REC4, 0);
        ri_set16(H_BBA8A, 0xFF);
        FT_CHECK(ri_control(ri_exp) == 0);
        rr = Moji_start_slot_message((s32)slot, text, entry);
        FT_CHECK(rr == 1);
        FT_CHECK(ri_report("Moji_start_slot_message literal row", ps1ram) == 0);
        /* the control: a store outside the window must be rejected by this comparison */
        ps1ram[STRAY_OFF] ^= 1u;
        FT_CHECK(ri_diff(ps1ram) == STRAY_OFF + 1u);
        ps1ram[STRAY_OFF] ^= 1u;
    }
}

static const s32 ENTRIES[] = {0, 1, 2, 3, 0x7F, 0x80, 0xFE, 0xFF, 0x100, 0x1FF, -1, -2, 0x17F, 0x1234FE};

static int sweep(u32 n) {
    u32 i;

    nbad = 0;
    /* every slot x block combination x the record flag combinations x entries */
    for (i = 0; i < n; i++) {
        u32 r = rng();
        s32 slot = (s32)(r % 5u);
        u32 flags98 = (r & 0x10u) ? ((rng() | 0x400000u)) : (rng() & ~0x400000u);
        u32 w824 = (r & 0x20u) ? (rng() | 1u) : 0u;
        s32 entry = (r & 0x40u) ? ENTRIES[(r >> 8) % (sizeof(ENTRIES) / sizeof(ENTRIES[0]))] : (s32)(rng() & 0x1FFu);
        u32 text = PS1_KSEG0_BASE + T_OFF + 0x40u + 2u * (rng() % 0x40u);

        if (((r >> 3) & 7u) == 0) {
            w824 = 0;
            flags98 &= ~0x400000u;
        }
        if (((entry & 0xFF) == 0xFF) && (r & 0x80u)) {
            text = rng(); /* the text is not read for entry 0xFF */
        }
        run_case(slot, text, entry, flags98, w824, rng() & 0x1Fu, rng() & 1u, (r >> 12) & 1u, flaw == 0);
    }
    return nbad;
}

void functest_Moji_start_slot_message(void) {
    u32 i, a, b;
    s32 slot;
    int bad;

    ncalls = 0;
    p_noenq = p_block_f = p_block_b = p_enq_own = p_enq_s4 = p_enq_both = p_ff = p_tab = p_slot4 = p_other = 0;
    flaw = 0;
    literal_rows();
    memcpy(shadow, ps1ram, PS1_RAM_SIZE); /* the pre-image of the sweeps */
    /* every slot x every low byte of the entry, blocks clear, no running text, then each running-text combination */
    for (slot = 0; slot < 5; slot++) {
        for (a = 0; a < 256; a++) {
            run_case(slot, PS1_KSEG0_BASE + T_OFF + 0x40u, (s32)a, 0, 0, 0, 0, 1, 1);
        }
        for (a = 0; a < 4; a++) {
            for (b = 0; b < 2; b++) {
                run_case(slot, PS1_KSEG0_BASE + T_OFF + 0x40u, 0x1FF, 0, 0, (a & 1u) ? 0x1Fu : 0, (u32)b, 1, 1);
                run_case(slot, PS1_KSEG0_BASE + T_OFF + 0x40u, 5, (a & 2u) ? 0x400000u : 0, (a & 1u) ? 3u : 0, 0x1Fu, (u32)b, 0, 1);
            }
        }
    }
    FT_CHECK(sweep(6000) == 0);
    FT_CHECK(ncalls > 7000);
    FT_CHECK(p_block_f > 100 && p_block_b > 100);
    FT_CHECK(p_enq_own > 100 && p_enq_s4 > 100 && p_enq_both > 100);
    FT_CHECK(p_noenq > 500);
    FT_CHECK(p_ff > 150 && p_tab > 1500 && p_slot4 > 500 && p_other > 2000);

    /* flawed-model controls: each defect must differ from the construction */
    for (i = 1; i <= FLAW_MAX; i++) {
        flaw = (int)i;
        bad = sweep(600);
        if (bad == 0) {
            fprintf(stderr, "Moji_start_slot_message: flaw %u not detected\n", i);
        }
        FT_CHECK(bad > 0);
    }
    flaw = 0;
}
