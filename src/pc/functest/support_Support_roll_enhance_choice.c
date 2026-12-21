/* Equivalence test of `Support_roll_enhance_choice` of the SUPPORT overlay (src/ovl/support/support_screen.c, MATCHING since m7-swfix15; the C symbol of the PC build is support__Support_roll_enhance_choice, its test entry `__real_support__Support_roll_enhance_choice`
 * because Support_roll_enhance_weapon's test replaces it by a double): the choice step of "Enhance Weapon". The expectation comes from the original asm, read instruction by instruction (Support_roll_enhance_choice.s of the
 * matching build's split and the jump table jtbl_801D8070):
 *
 *   - A = the halfword Support_enhance_choice_first_frame (lh). A != 0: M = 1 and nothing else of the pad block runs. A == 0: M = 0; P = the pad halfword Pad_state_port1_edge (lhu, read once); P & 0x10: M = 1 and the halfword Support_enhance_column (lhu)
 *     minus 1 is stored; P & 0x40: M = 1 and the halfword (lhu, read again) plus 1 is stored. Then C = the signed halfword Support_enhance_column: C < 0: the halfword is set to 4; else C >= 5 (signed compare): set to 0.
 *   - The price, always (even when M = 0): S = Support_menu_selection (word), W = the halfword Support_weapon_list_weapon_ids[S] (lhu), C = Support_enhance_column (lh, fresh), B = the byte D_800B56A4[W * 8 + C]; the halfword at
 *     0x8008D8EC + B * 2 + (C + 5 * S) * 8; the price R = that * 10 (kept in a callee-saved register).
 *   - M != 0: Moji_stop_slot(0); then C = Support_enhance_column (lh, read AFTER the call) selects the text entry E (unsigned < 5, else the default): 0 and the default 0x99; 1: the byte Support_enhance_column1_text[Support_menu_selection] (the
 *     word read AFTER the call); 2: 0x9C; 3: 0x9D; 4: the byte Support_enhance_column4_text[Support_menu_selection]; Moji_set_price(R); Moji_start_slot_message(0, 0x801E4000, E).
 *   - The pad halfword Pad_state_port1_edge (lhu, read AFTER those calls): bit 0x1000: the halfword Support_list_answer = 2, the byte Support_sub_step_2 (lbu) + 1 stored (both BEFORE the call), Moji_stop_slot(0).
 *   - D_80098A58 (word, read after) & 0x20000 and the pad halfword (read again) & 0x4008: Moji_stop_slot(0); r = Game_zenny_cannot_pay(-R); r != 0: Moji_start_slot_message(0, 0x801E4000, 0x85), then Support_list_answer = 1;
 *     r == 0: Support_enhance_purchase_price = R (stored BEFORE the call), Moji_start_slot_message(0, 0x801E4000, 0x86), then Support_list_answer = 3; in both Support_model_b_anim_request = 8 (a halfword).
 *
 * Two kinds of expectation. (1) `construct()`: the step written out from the description (final image and call kinds, arguments). (2) `asm_model()`: the asm's loads and stores in order on a shadow copy
 * of the RAM (3,000+ cases). The five callees are doubles that record their call (kind, arguments, the windows at the call) and then WRITE the pad halfword, the text state word, the column, the position,
 * the step byte (new values per case, kind and call number), so that an early read or a store on the wrong side of a call is seen; Game_zenny_cannot_pay returns the case's value. After the call the whole RAM is
 * compared with the shadow (a stray store anywhere fails), and so is the whole scratchpad (a case fills it with a pattern of its own and puts it back as found). Controls that must fail: 50 model-only mutants (wrong bit, constant, width, sign, table index, order of a read or a store around a call, a
 * missing or a doubled call, the wrong entry, the wrong callee argument), a stray store and a production write to the scratchpad (near and far offsets, during a call). */
#include "functest.h"

#include "common.h"
#include "gamehelpers.h"
#include "memmap.h"
#include "mojislot.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "support.h"
#include "wraps.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef uint64_t u64;

void __real_support__Support_roll_enhance_choice(void);
_Static_assert(FT_SAME_TYPE(__real_support__Support_roll_enhance_choice, Support_step_fn), "the step: Support_step_fn");

#define O_STEP 0x001DC20Bu /* Support_sub_step_2: u8 */
#define O_SEL 0x001DC268u  /* Support_menu_selection: u32 */
#define O_S298 0x001DC298u
#define O_S29C 0x001DC29Cu
#define O_COL 0x001DC29Eu
#define O_S2A0 0x001DC2A0u
#define O_S2A4 0x001DC2A4u
#define O_TBL 0x001DC0C8u
#define O_E1E4 0x001DC1E4u
#define O_E1F4 0x001DC1F4u
#define O_ROWS 0x000B56A4u
#define O_PRICE 0x0008D8ECu
#define O_PAD 0x000C0C2Au
#define O_A58 0x00098A58u
#define PS1K(o) (PS1_KSEG0_BASE + (u32)(o))

static const struct {
    u32 lo, len;
} WIN[] = {
    {0x001DC200u, 0xB0u}, /* the state block */
    {0x001DC0C0u, 0x40u}, /* Support_weapon_list_weapon_ids (16 entries) */
    {0x001DC1E0u, 0x30u}, /* Support_enhance_column1_text, Support_enhance_column4_text */
    {0x000B5690u, 0x300u}, /* the weapon byte rows */
    {0x0008D8E0u, 0x900u}, /* the price halfwords */
    {0x000C0C20u, 0x10u},  /* the pad */
    {0x00098A50u, 0x10u},  /* the text state */
};
#define NWIN (sizeof(WIN) / sizeof(WIN[0]))
#define SNAPSZ (0xB0 + 0x10 + 0x10)

static u8 shadow[PS1_RAM_SIZE];

static u32 rd16(const u8 *img, u32 off) {
    u16 v;
    memcpy(&v, img + off, 2);
    return v;
}
static u32 rd32(const u8 *img, u32 off) {
    u32 v;
    memcpy(&v, img + off, 4);
    return v;
}
static void wr16(u8 *img, u32 off, u32 v) {
    u16 h = (u16)v;
    memcpy(img + off, &h, 2);
}
static void wr32(u8 *img, u32 off, u32 v) {
    memcpy(img + off, &v, 4);
}

static void copy_win(u8 *dst, const u8 *src) {
    unsigned i;

    for (i = 0; i < NWIN; i++)
        memcpy(dst + WIN[i].lo, src + WIN[i].lo, WIN[i].len);
}
static void snap_win(u8 *dst, const u8 *src) {
    memcpy(dst, src + 0x1DC200, 0xB0);
    memcpy(dst + 0xB0, src + 0xC0C20, 0x10);
    memcpy(dst + 0xC0, src + 0x98A50, 0x10);
}

typedef struct {
    u16 pad, a2a4;
    s16 col;
    u32 a58, pos, pay, tag;
} Case;

static unsigned g_wrong; /* the model-only controls: 0 = the asm */
static const Case *cur;

typedef struct {
    int kind;
    u32 a, b, c;
    u8 snap[SNAPSZ];
} Event;
#define MAXEV 8
static Event got[MAXEV], mod[MAXEV];
static int ngot, nmod;
static int snapshot_on;
static int sp_inject = -1; /* the scratchpad control: the offset a production-side write flips during the first call, -1 off */

static u32 hash(u32 tag, int kind, int idx) {
    u32 h = (tag * 2654435761u) ^ ((u32)kind * 0x9E3779B9u) ^ ((u32)(idx + 1) * 0x85EBCA6Bu);

    h ^= h >> 15;
    h *= 2246822519u;
    h ^= h >> 13;
    return h;
}

/* what a callee does to the memory after it has recorded its call: a new pad halfword, text state, column, position and step byte, from the case, the kind and the call's number */
static void effect(u8 *img, int kind, int idx) {
    static const u16 PADS[] = {0, 0x1000, 0x4000, 0x8, 0x4008, 0x5008, 0x1000, 0x10, 0x40, 0x50};
    static const u32 A58S[] = {0, 0x20000, 0x20000, 0x10000, 0x40000, 0xFFFFFFFFu, 0x20001u};
    u32 h = hash(cur->tag, kind, idx);

    wr16(img, O_PAD, PADS[h % 10]);
    wr32(img, O_A58, A58S[(h >> 8) % 7]);
    wr16(img, O_COL, (u32)((s32)((h >> 12) % 9) - 2));
    wr32(img, O_SEL, (h >> 20) % 13);
    img[O_STEP] = (u8)(h >> 3);
}

static void model_event(u8 *img, int kind, u32 a, u32 b, u32 c) {
    Event *e = &mod[nmod];

    e->kind = kind;
    e->a = a;
    e->b = b;
    e->c = c;
    if (snapshot_on)
        snap_win(e->snap, img);
    effect(img, kind, nmod);
    nmod++;
}

static long long hook(int kind, long long a, long long b, long long c) {
    Event *e;

    if (ngot >= MAXEV)
        return 0;
    e = &got[ngot];
    e->kind = kind;
    e->a = (u32)a;
    e->b = (u32)b;
    e->c = (u32)c;
    if (snapshot_on)
        snap_win(e->snap, ps1ram);
    if (sp_inject >= 0 && ngot == 0)
        g_scratch[sp_inject] ^= 0x5A; /* a production write to the scratchpad during the call */
    effect(ps1ram, kind, ngot);
    ngot++;
    return kind == FTG_4327C ? (long long)(s32)cur->pay : 0;
}

/* the model's memory: a PS1 address on the shadow RAM; outside it the scene is bad (skipped) */
static u8 *mram;
static int mbad;
static u8 mjunk[8];
static u8 *mp(u32 a, u32 n) {
    if (a >= PS1_KSEG0_BASE && a - PS1_KSEG0_BASE <= PS1_RAM_SIZE - n)
        return mram + (a - PS1_KSEG0_BASE);
    mbad = 1;
    memset(mjunk, 0, sizeof mjunk);
    return mjunk;
}
static u32 lbu(u32 a) {
    return *mp(a, 1);
}
static u32 lhu(u32 a) {
    u16 v;
    memcpy(&v, mp(a, 2), 2);
    return v;
}
static s32 lh(u32 a) {
    return (s16)lhu(a);
}
static u32 lw(u32 a) {
    u32 v;
    memcpy(&v, mp(a, 4), 4);
    return v;
}
static void sh(u32 a, u32 v) {
    u16 h = (u16)v;
    memcpy(mp(a, 2), &h, 2);
}
static void sw(u32 a, u32 v) {
    memcpy(mp(a, 4), &v, 4);
}
static void sb(u32 a, u32 v) {
    *mp(a, 1) = (u8)v;
}

#define A_COL PS1K(O_COL)
#define A_PAD PS1K(O_PAD)

/* the asm on a shadow image */
static void asm_model(u8 *img) {
    u32 p, pos, w, entry, price, prc;
    s32 a, col, moved = 0, r;
    u32 pad;

    mram = img;
    mbad = 0;
    nmod = 0;
    a = g_wrong == 1 ? lh(PS1K(O_S2A4 + 2)) : g_wrong == 2 ? (s32)lw(PS1K(O_S2A4)) : g_wrong == 3 ? (s32)(u8)lbu(PS1K(O_S2A4)) : lh(PS1K(O_S2A4));
    if (a != 0) {
        moved = 1;
        if (g_wrong == 4)
            moved = 0;
    } else {
        pad = lhu(A_PAD);
        if (pad & (g_wrong == 5 ? 0x20u : 0x10u)) {
            moved = 1;
            sh(A_COL, lhu(A_COL) - (g_wrong == 6 ? 2 : 1));
        }
        if (pad & (g_wrong == 7 ? 0x80u : 0x40u)) {
            if (g_wrong != 8)
                moved = 1;
            sh(A_COL, lhu(A_COL) + (g_wrong == 9 ? 2 : 1));
        }
        col = lh(A_COL);
        if (g_wrong == 10 ? 0 : col < 0) {
            sh(A_COL, g_wrong == 11 ? 3 : g_wrong == 16 ? 0 : 4);
        } else if (g_wrong == 12 ? col > 5 : g_wrong == 13 ? col >= 4 : col >= 5) {
            sh(A_COL, g_wrong == 14 ? 1 : g_wrong == 15 ? 4 : 0);
        }
    }
    pos = lw(PS1K(O_SEL));
    w = lhu(PS1K(O_TBL) + pos * 2);
    col = g_wrong == 17 ? (s32)lhu(A_COL) : lh(A_COL);
    p = PS1K(O_ROWS) + w * (g_wrong == 18 ? 4 : 8) + (u32)col;
    {
        u32 b = lbu(p);
        u32 at = PS1K(O_PRICE) + b * (g_wrong == 19 ? 1 : 2) + ((u32)col + pos * (g_wrong == 20 ? 4 : 5)) * (g_wrong == 21 ? 4 : 8);

        price = lhu(at);
    }
    prc = price * (g_wrong == 22 ? 9 : 10);
    if (moved != 0) {
        model_event(img, FTG_53AA4, g_wrong == 23 ? 1 : 0, 0, 0);
        col = g_wrong == 24 ? col : lh(A_COL);
        pos = g_wrong == 25 ? pos : lw(PS1K(O_SEL));
        switch (g_wrong == 26 ? (u32)col + 1 : (u32)col < 5 ? (u32)col : 5) {
        case 0:
        default:
            entry = 0x99;
            break;
        case 1:
            entry = lbu(PS1K(g_wrong == 27 ? O_E1F4 : O_E1E4) + pos);
            break;
        case 2:
            entry = 0x9C;
            break;
        case 3:
            entry = g_wrong == 28 ? 0x9E : 0x9D;
            break;
        case 4:
            entry = lbu(PS1K(g_wrong == 29 ? O_E1E4 : O_E1F4) + pos);
            break;
        }
        if (g_wrong == 30)
            entry = 0x99 + (entry & 1);
        if (g_wrong != 31)
            model_event(img, FTG_5C224, prc, 0, 0);
        model_event(img, FTG_5382C, 0, SUPPORT_TEXT, g_wrong == 32 ? entry + 1 : entry);
    }
    pad = lhu(A_PAD);
    if (pad & (g_wrong == 33 ? 0x2000u : 0x1000u)) {
        if (g_wrong == 34) {
            model_event(img, FTG_53AA4, 0, 0, 0);
            sh(PS1K(O_S298), 2);
            sb(PS1K(O_STEP), lbu(PS1K(O_STEP)) + 1);
        } else {
            u32 step = lbu(PS1K(O_STEP));

            sh(PS1K(O_S298), g_wrong == 35 ? 1 : 2);
            sb(PS1K(O_STEP), step + (g_wrong == 36 ? 2 : 1));
            model_event(img, FTG_53AA4, 0, 0, 0);
        }
    }
    if ((lw(PS1K(O_A58)) & (g_wrong == 37 ? 0x10000u : 0x20000u)) && (lhu(A_PAD) & (g_wrong == 38 ? 0x4000u : g_wrong == 39 ? 0x4009u : 0x4008u))) {
        model_event(img, FTG_53AA4, 0, 0, 0);
        r = 0;
        if (g_wrong == 40)
            sw(PS1K(O_S2A0), prc);
        {
            Event *e = &mod[nmod];

            e->kind = FTG_4327C;
            e->a = g_wrong == 41 ? prc : (u32)-(s32)prc;
            e->b = e->c = 0;
            if (snapshot_on)
                snap_win(e->snap, img);
            effect(img, FTG_4327C, nmod);
            nmod++;
            r = (s32)cur->pay;
            if (g_wrong == 42)
                r = (s16)r;
            if (g_wrong == 43)
                r = (u8)r;
        }
        if (g_wrong == 44 ? r == 0 : r != 0) {
            model_event(img, FTG_5382C, 0, SUPPORT_TEXT, 0x85);
            sh(PS1K(O_S298), 1);
        } else {
            if (g_wrong != 40 && g_wrong != 50)
                sw(PS1K(O_S2A0), prc);
            model_event(img, FTG_5382C, 0, SUPPORT_TEXT, g_wrong == 45 ? 0x87 : 0x86);
            if (g_wrong == 50)
                sw(PS1K(O_S2A0), prc);
            sh(PS1K(O_S298), g_wrong == 46 ? 2 : 3);
        }
        sh(PS1K(O_S29C), g_wrong == 47 ? 9 : 8);
    }
    if (g_wrong == 48 && moved == 0)
        model_event(img, FTG_5C224, prc, 0, 0);
    if (g_wrong == 49)
        sh(PS1K(O_S298 + 0x10), 1); /* a stray store, inside the window */
}

/* by construction: the step written out; the final image of the state words and the call kinds in order (the memory at the calls is the model's business) */
static int construct(u8 *img, int *kinds, u32 *price_out) {
    int n = 0, moved = 0;
    s32 col;
    u32 pos, price, pad;

    if ((s16)rd16(img, O_S2A4) != 0) {
        moved = 1;
    } else {
        pad = rd16(img, O_PAD);
        if (pad & 0x10) {
            moved = 1;
            wr16(img, O_COL, rd16(img, O_COL) - 1);
        }
        if (pad & 0x40) {
            moved = 1;
            wr16(img, O_COL, rd16(img, O_COL) + 1);
        }
        col = (s16)rd16(img, O_COL);
        if (col < 0)
            wr16(img, O_COL, 4);
        else if (col >= 5)
            wr16(img, O_COL, 0);
    }
    pos = rd32(img, O_SEL);
    col = (s16)rd16(img, O_COL);
    price = rd16(img, O_PRICE + img[O_ROWS + rd16(img, O_TBL + pos * 2) * 8 + (u32)col] * 2 + ((u32)col + pos * 5) * 8) * 10;
    *price_out = price;
    if (moved) {
        kinds[n++] = FTG_53AA4;
        kinds[n++] = FTG_5C224;
        kinds[n++] = FTG_5382C;
    }
    return n;
}

static u32 rng_state;
static u32 rnd(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static void fill(const Case *c) {
    unsigned i;
    u32 j;

    rng_state = 0x9E3779B9u ^ (c->tag * 0x85EBCA6Bu) ^ 1u;
    for (i = 0; i < NWIN; i++)
        for (j = 0; j < WIN[i].len; j++)
            ps1ram[WIN[i].lo + j] = (u8)(rnd() >> 11);
    for (j = 0; j < 16; j++)
        wr16(ps1ram, O_TBL + 2 * j, rnd() % 0x20);
    /* a quarter of the scenes have a zero in the halfword after the move flag (the width mutants) */
    if ((c->tag & 3) == 0)
        wr16(ps1ram, O_S2A4 + 2, 0);
    wr16(ps1ram, O_S2A4, c->a2a4);
    wr16(ps1ram, O_PAD, c->pad);
    wr16(ps1ram, O_COL, (u16)c->col);
    wr32(ps1ram, O_A58, c->a58);
    wr32(ps1ram, O_SEL, c->pos);
}

/* the scratchpad: the function and its callees (the doubles) never touch it, so a case fills the whole 8 KiB with a pattern of its own, compares all of it after the production call and puts the
 * scratchpad back as the test found it (on every path: a difference, a skipped case, a control) */
static u8 sp_true[PS1_SCRATCH_SIZE];
static u8 sp_pat[PS1_SCRATCH_SIZE];
static void sp_fill(u32 tag) {
    u32 x = tag * 0x9E3779B1u ^ 0x5CA7C4Du, i;

    for (i = 0; i < PS1_SCRATCH_SIZE; i++) {
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
        sp_pat[i] = (u8)(x >> 9);
    }
    memcpy(g_scratch, sp_pat, PS1_SCRATCH_SIZE);
}
static u32 sp_find(void) { /* 0 equal, else the first differing offset + 1 */
    u32 i;

    for (i = 0; i < PS1_SCRATCH_SIZE; i++)
        if (g_scratch[i] != sp_pat[i])
            return i + 1;
    return 0;
}
static void sp_restore(void) {
    memcpy(g_scratch, sp_true, PS1_SCRATCH_SIZE);
}

static int run_case(const Case *c, int controls) {
    u32 bad = 0, spd;
    int ok = 1, k;

    cur = c;
    fill(c);
    copy_win(shadow, ps1ram);
    snapshot_on = 1;
    asm_model(shadow);
    if (mbad)
        return -1;
    if (!controls) {
        static u8 want[PS1_RAM_SIZE];
        int kinds[MAXEV], nk;
        u32 price;

        memcpy(want, ps1ram, 0x1DC000 + 0x400);
        nk = construct(want, kinds, &price);
        FT_CHECK(nk <= nmod);
        for (k = 0; k < nk; k++)
            FT_CHECK(mod[k].kind == kinds[k]);
        if (nk != 0) {
            FT_CHECK(mod[1].a == price);
            FT_CHECK(mod[0].a == 0 && mod[2].a == 0 && mod[2].b == SUPPORT_TEXT);
        }
        /* the column the model left equals the construction's, when no callee wrote it before the end (a move: the callees write it; the construction knows only the pre-call part) */
        if (nmod == 0)
            FT_CHECK(rd16(shadow, O_COL) == rd16(want, O_COL));
    }

    ngot = 0;
    sp_fill(c->tag);
    ft_gen_hook = hook;
    __real_support__Support_roll_enhance_choice();
    ft_gen_hook = NULL;
    spd = sp_find();
    sp_restore();

    if (spd != 0) {
        ok = 0;
        if (!controls)
            fprintf(stderr, "support Support_roll_enhance_choice: case %u: the scratchpad differs at 0x%X\n", c->tag, spd - 1);
    }
    if (memcmp(ps1ram, shadow, PS1_RAM_SIZE) != 0) {
        for (bad = 0; ps1ram[bad] == shadow[bad]; bad++)
            ;
        ok = 0;
    }
    if (ngot != nmod)
        ok = 0;
    for (k = 0; ok && k < nmod; k++)
        if (got[k].kind != mod[k].kind || got[k].a != mod[k].a || got[k].b != mod[k].b || got[k].c != mod[k].c || memcmp(got[k].snap, mod[k].snap, SNAPSZ) != 0)
            ok = 0;
    if (!ok && !controls)
        fprintf(stderr, "support Support_roll_enhance_choice: case %u (pad 0x%X a2a4 0x%X col %d a58 0x%X pos %u pay 0x%X): 0x%X: got 0x%02X want 0x%02X, calls %d want %d\n", c->tag, c->pad, c->a2a4, c->col,
                c->a58, c->pos, c->pay, bad, ps1ram[bad], shadow[bad], ngot, nmod);
    /* the real call changed the RAM: the windows return to the case's input for the next run */
    return ok;
}

#define MAXCASE 20000
static Case cases[MAXCASE];
static unsigned ncase;

static const u16 PADS[] = {0, 0x1, 0x2, 0x4, 0x20, 0x80, 0x400, 0x10, 0x40, 0x50, 0x1000, 0x1010, 0x1040, 0x1050, 0x4000, 0x8, 0x4008, 0x5000, 0x8000, 0x2000, 0x4010};
static const u16 A2A4S[] = {0, 1, 0x8000};
static const s16 COLS[] = {-33, -2, -1, 0, 1, 2, 3, 4, 5, 6, 8, 0x7FFF, -0x8000, -0x7FFF};
static const u32 A58S[] = {0, 0x20000, 0x10000, 0x40000, 0xFFFFFFFFu, 0x20001u, (1u << 31), 0x1FFFFu, 0xFFFDFFFFu};
static const u32 POSS[] = {0, 1, 2, 3, 7, 12, 15, 0x100, 0xFFF};
static const u32 PAYS[] = {0, 1, 0x100, 0x10000, (1u << 31), 0xFFFFFFFFu};
#define N(a) ((unsigned)(sizeof(a) / sizeof(a[0])))

static void add(u16 pad, u16 a2a4, s16 col, u32 a58, u32 pos, u32 pay) {
    Case *c = &cases[ncase];

    c->pad = pad;
    c->a2a4 = a2a4;
    c->col = col;
    c->a58 = a58;
    c->pos = pos;
    c->pay = pay;
    c->tag = ++ncase;
}

void functest_support_Support_roll_enhance_choice(void) {
    unsigned i, j, k, w, bad = 0, skipped = 0, per[4] = {0};
    static u8 keep[PS1_RAM_SIZE];

    memcpy(sp_true, g_scratch, PS1_SCRATCH_SIZE);
    /* the pad, the move flag and the column in full; the rest rotates through its edge values */
    for (i = 0; i < N(A2A4S); i++)
        for (j = 0; j < N(PADS); j++)
            for (k = 0; k < N(COLS); k++)
                for (w = 0; w < 3; w++)
                    add(PADS[j], A2A4S[i], COLS[k], A58S[(w + i + j + k) % N(A58S)], POSS[(w * 3 + j + k) % N(POSS)], PAYS[(w + j) % N(PAYS)]);
    /* the text state and the Zenny answer in full, with a pad that takes (0x4000, 0x8) or not */
    for (i = 0; i < N(A58S); i++)
        for (j = 0; j < N(PAYS); j++)
            for (k = 0; k < 3; k++)
                add(k == 0 ? 0x4000 : k == 1 ? 0x1008 : 0x4008, (u16)(i & 1), COLS[(i + j) % N(COLS)], A58S[i], POSS[(i + j) % N(POSS)], PAYS[j]);
    /* the positions in full, with the column 1 and 4 (the entry bytes) after a move */
    for (i = 0; i < N(POSS); i++)
        for (k = 0; k < 5; k++)
            add(0x10, 0, (s16)(k + 1), 0x20000, POSS[i], 0), add(0x40, 0, (s16)k, 0, POSS[i], 1);
    FT_CHECK(ncase <= MAXCASE);

    memcpy(shadow, ps1ram, PS1_RAM_SIZE); /* outside the windows the shadow is the RAM as it is */
    copy_win(keep, ps1ram);
    for (w = 1; w <= 50; w++) {
        unsigned rejected = 0;

        for (i = 0; i < ncase && !rejected; i++) {
            g_wrong = w;
            if (run_case(&cases[i], 1) == 0)
                rejected++;
            g_wrong = 0;
            copy_win(ps1ram, keep);
        }
        if (rejected == 0)
            fprintf(stderr, "support Support_roll_enhance_choice: the wrong model %u is not rejected\n", w);
        FT_CHECK(rejected > 0);
    }
    /* the scratchpad controls: a production-side write during the first call, near the first words the game code uses (0x0, 0x58, 0x60, 0x70) and far (0x1F00, 0x1FFF), must be seen; the cases
     * with the move flag set (a2a4 != 0) make calls to carry it */
    for (k = 0; k < 6; k++) {
        static const int OFFS[] = {0x0, 0x58, 0x60, 0x70, 0x1F00, 0x1FFF};
        unsigned tried = 0, caught = 0;

        sp_inject = OFFS[k];
        for (i = 0; i < ncase; i++) {
            int r;

            if (cases[i].a2a4 == 0)
                continue;
            r = run_case(&cases[i], 1);
            copy_win(ps1ram, keep);
            if (r < 0)
                continue;
            tried++;
            if (r == 0)
                caught++;
        }
        if (tried == 0 || caught != tried)
            fprintf(stderr, "support Support_roll_enhance_choice: the scratchpad control 0x%X caught %u of %u\n", OFFS[k], caught, tried);
        FT_CHECK(tried >= 100 && caught == tried);
    }
    sp_inject = -1;
    /* the collateral-store control: a stray store after the call must be seen by the whole-RAM comparison */
    cur = &cases[7];
    fill(&cases[7]);
    copy_win(shadow, ps1ram);
    snapshot_on = 0;
    asm_model(shadow);
    FT_CHECK(!mbad);
    ngot = 0;
    sp_fill(0x7777u);
    ft_gen_hook = hook;
    __real_support__Support_roll_enhance_choice();
    ft_gen_hook = NULL;
    FT_CHECK(memcmp(ps1ram, shadow, PS1_RAM_SIZE) == 0);
    FT_CHECK(sp_find() == 0);
    g_scratch[0x1FFF] ^= 0x10; /* the controls of the whole-scratchpad comparison itself */
    FT_CHECK(sp_find() == 0x1FFFu + 1u);
    g_scratch[0x1FFF] ^= 0x10;
    g_scratch[0] ^= 0x10;
    FT_CHECK(sp_find() == 1u);
    g_scratch[0] ^= 0x10;
    sp_restore();
    ps1ram[0x1DC2B0] ^= 0x10;
    FT_CHECK(memcmp(ps1ram, shadow, PS1_RAM_SIZE) != 0);
    ps1ram[0x1DC2B0] ^= 0x10;
    copy_win(ps1ram, keep);

    for (i = 0; i < ncase; i++) {
        int r = run_case(&cases[i], 0);

        copy_win(ps1ram, keep);
        if (r < 0) {
            skipped++;
            continue;
        }
        per[(cases[i].a2a4 != 0) + 2 * ((cases[i].pad & 0x1000) != 0)]++;
        if (r == 0)
            bad++;
    }
    FT_CHECK(bad == 0);
    FT_CHECK(memcmp(g_scratch, sp_true, PS1_SCRATCH_SIZE) == 0); /* the scratchpad is back as the test found it */
    FT_CHECK(skipped * 20 < ncase);
    for (i = 0; i < 4; i++)
        FT_CHECK(per[i] >= 35);
    if (getenv("FT_COUNTS") != NULL)
        fprintf(stderr, "support Support_roll_enhance_choice: %u cases, %u skipped\n", ncase, skipped);
}
