/* DATA-OK: test fixtures, not game data. The hex literals are RAM addresses, flag bits and expected values derived by hand from the asm. */
/* Equivalence test of `Moji_cmd_E9_number_entry` (src/main/collide_moji_hud.c, 1828 bytes, the message command: the number entry, m7-mainbig2). The asm is Moji_cmd_E9_number_entry.s of the matching
 * build's split. With s = the slot (Moji_work, 0xC4 bytes per slot), W = the word s+0x6C (the command pointer; W[1] is the cell count), n = (s8) the byte s+0x72, the cell k = W - (n - k) * 3
 * (a three-byte record; [1] is the shade, [2] the character), D = Moji_digit_glyphs (the digits), E8 = Moji_number_entry_blink_colour (the cursor shade), EC = Moji_number_entry_blink_step (its step), E0 = Moji_entered_number (the value),
 * h = the halfword s+0x86 (signed), cnt = the halfword s+4 (signed):
 *
 *   1. if !(flags & 0x1000000): flags |= 0x1000000, hBC = 0, h = 0, the byte +0x71 = 4, cnt = 5, the byte +0x73 = 0, n = W[1], E8 = 0x60, EC = 2, then cell k [2] = D[0] for k < n.
 *   2. c = the byte s+0x71; flags |= 0x10000000. If cnt > 0: cnt - 1. Else the first applicable of:
 *      confirm (hBA & 0x4000): E0 != 0: sound(0x82), ret 1, flags &= ~0x1000000; else sound(0x1C6).
 *      cancel (hBA & 0x1000): sound(0x83), ret 1, E0 = 0, flags &= ~0x1000000.
 *      right (hBA & 0x20): c + 1 stored; if (s8)(c + 1) < n - 1: h = search(cell c+1 [2]), then sound(0x83); else the byte +0x71 = n - 2 (no sound).
 *      left (hBA & 0x80): c - 1 stored when c != 0; sound(0x83); then h = search(cell [2] at the stored cursor). search(x) = the first i < 10 with D[i] == x, else 10.
 *      up edge (hBA & 0x10): hBC = 0, h + 1, sound(0x81). Up held ((hB8 | hBA << 16) & 0x100010) == 0x10: if hBC >= 13 (unsigned): hBC = 12, h + 1, sound(0x81); else hBC + 1.
 *      down edge (hBA & 0x40) / down held (& 0x400040) == 0x40: the same with h - 1.
 *   3. h >= 10: h = 0; h < 0: h = 9.
 *   4. ret 0: cell k [1] = 0x50 for k < n, cell c [2] = D[h], cell c [1] = E8, E8 += EC (bytes), and EC = -EC when E8 is then 0x90 or 0x60; E0 = the decimal value of cell k [2] - D[0]
 *      for k < n - 1 (E0 * 10 + digit, wrapping); lim = Game_zenny_cannot_pay(-Moji_current_price) != 0 ? Game_zenny : Moji_current_price; if (u32)lim < (u32)E0: Moji_write_number(2, lim, Moji_list_items),
 *      cell k [2] = Moji_list_items[1 + k] for k < n - 1, E0 = lim, h = (u16)(cell c [2] - D[0]).
 *      ret 1: Moji_write_number(2, E0, Moji_list_items), the same copy, cell k [1] = 0x80 for k < n, W += 2.
 *   5. flags |= 0x800000; return ret.
 *
 * Sound_queue_command (the sound call) and Game_zenny_cannot_pay (the price check) are recording doubles (wraps.c: ft_gen_hook, FTG_A008 and FTG_4327C; the price check answers the case's zret); each call
 * saves the whole RAM and scratchpad (model run) or compares with it (C run, flawed models) so that a store on the wrong side of a call is seen. Moji_write_number (FUNCTIONAL) runs for real; the
 * model has its own copy (Moji_decimal_places the places, Moji_blank_digit_glyphs the blanks, Moji_number_started the leading-zero state).
 *
 * Expectations: (1) the literal rows `rows` (complete expected images: the entry image plus exactly the row's stores, the call log, the return value, the far-store controls); (2) `model()` against
 * the C on seeded cases (slots 0..31, every input as an edge and as a hold, hBC around 13, h at both ends, the delay, signed cursor and count bytes, characters that are not digits, values on
 * both sides of the price and the Zenny, the shade at both turns, the leading-zero state); (3) the flawed models, each differing from the C on at least three runs. */
#include "chain.h"
#include "fullmem.h"

#include "memmap.h"
#include "mojislot.h"
#include "wraps.h"

_Static_assert(FT_SAME_TYPE(Moji_cmd_E9_number_entry, MojiCmdFn), "Moji_cmd_E9_number_entry vs MojiCmdFn");

#define SLOT0 0x000BB6B8u
#define SLOTSZ 0xC4u
#define DIG 0x0008D028u
#define SH 0x000986E8u
#define STP 0x000986ECu
#define F0 0x000986F0u
#define VAL 0x000987E0u
#define PRICE 0x00098AF4u
#define ZEN 0x000C1B2Cu
#define BUF 0x000BE2F8u
#define PLACES 0x0008AF24u
#define BLANK 0x0008AF3Cu
#define CMD 0x00140000u
#define PS1(off) ((u32)PS1_KSEG0_BASE | (off))

enum {
    F_NONE,
    F_LIM_SIGNED,   /* the clamp compare signed */
    F_LIMIT_12,     /* the hold limit 12 */
    F_RIGHT_LATE,   /* right stores h after the sound */
    F_LEFT_EARLY,   /* left stores h before the sound */
    F_WRAP_9,       /* the upper wrap at 9 */
    F_NO_COPYBACK,  /* the clamp keeps the cells */
    F_LIM_PRICE,    /* the limit is always the price */
    F_CANCEL_KEEP,  /* the cancel keeps E0 */
    F_NO_800000,    /* no flag 0x800000 */
    F_INIT_B71_0,   /* the init cursor 0 */
    F_INIT_CNT,     /* the init without the delay */
    F_BLINK_40,     /* the shade 0x40 instead of 0x50 */
    F_CONFIRM_ZERO, /* confirm also at 0 */
    F_COMMIT_90,    /* the commit shade 0x90 */
    F_NO_W2,        /* the commit keeps W */
    F_SUM_B72,      /* the value over all n cells */
    F_PRICE_POS,    /* the price check gets +price */
    F_E0_LATE,      /* E0 stored after the price check */
    F_NFLAW
};
static int flaw;
#define FL(n) (flaw == (n))

typedef struct {
    u32 idx, flags;
    s32 wadj;
    u8 b71, b72, b73, len, e8, ec, nch;
    s16 h86, cnt;
    u16 hb8, hba, hbc;
    s32 e0val, price, zen, zret, f0;
    u8 ch[12];
    u32 fill; /* 0: no fill around W */
} Case;

typedef struct {
    unsigned n;
    s32 k[4], a[4], b[4], c[4];
} Log;

enum {
    P_INIT = 1,
    P_CNT = 2,
    P_CONFIRM = 4,
    P_REFUSED = 8,
    P_CANCEL = 0x10,
    P_RIGHT = 0x20,
    P_RIGHTEND = 0x40,
    P_LEFT = 0x80,
    P_UPE = 0x100,
    P_REP = 0x200,
    P_DOWN = 0x400,
    P_WRAPHI = 0x800,
    P_WRAPLO = 0x1000,
    P_CLAMP = 0x2000,
    P_ZEN = 0x4000,
    P_TURN = 0x8000
};
#define NP 16

static Log lg;
static Case cur;
static int snapmode, quiet; /* snapmode: 0 none, 1 save the image at each call, 2 compare with it */
static unsigned paths, entry_bad, n_entry_bad, n_entry_checks;
static FmImg im_base, im_entry, im_c, im_m, im_want, im_call[3], im_now, saved;
static unsigned fx_fail, rej[F_NFLAW], flawruns[F_NFLAW], n_far, n_far_ok, n_cases, n_bad, st[NP];

static u32 rd32(u32 off) {
    u32 v;

    memcpy(&v, ps1ram + off, 4);
    return v;
}
static void w32(u32 off, u32 v) {
    memcpy(ps1ram + off, &v, 4);
}
static u32 rd16(u32 off) {
    u16 v;

    memcpy(&v, ps1ram + off, 2);
    return v;
}
static void w16(u32 off, u32 v) {
    u16 h = (u16)v;

    memcpy(ps1ram + off, &h, 2);
}

static long long hook(int kind, long long a, long long b, long long c) {
    unsigned n = lg.n;

    if (n < 4) {
        lg.k[n] = kind;
        lg.a[n] = (s32)a;
        lg.b[n] = (s32)b;
        lg.c[n] = (s32)c;
    }
    lg.n++;
    if (snapmode == 1 && n < 3) {
        fm_save(&im_call[n]);
    } else if (snapmode == 2) {
        fm_save(&im_now);
        n_entry_checks++;
        if (n >= 3 || !fm_equal(&im_now, &im_call[n])) {
            if (entry_bad == 0 && !quiet && n < 3)
                (void)fm_cmp("Moji_cmd_E9_number_entry", "the image at the call", &im_call[n], &im_now);
            entry_bad++;
        }
    }
    return kind == FTG_4327C ? cur.zret : 0;
}
static int same_log(const Log *a, const Log *b) {
    return memcmp(a, b, sizeof(Log)) == 0;
}

/* the model: an independent reading of the asm; every field read again from RAM where the asm loads it */
static u32 slot_of(void) {
    return SLOT0 + cur.idx * SLOTSZ;
}
static u32 cell(u32 s, s32 k) {
    return (rd32(s + 0x6C) & 0x1FFFFFu) - ((s8)ps1ram[s + 0x72] - k) * 3;
}
static u32 search(u8 x) {
    u32 i;

    for (i = 0; i < 10 && ps1ram[DIG + i] != x; i++)
        ;
    return i;
}
static void sound(s32 code) {
    (void)hook(FTG_A008, code, 1, 0);
}
/* Moji_write_number(2, value, BUF): six places, a blank (mode 2) for each leading zero, then D[0] at +6 */
static void write_number(u32 value) {
    u32 k, place, digit;

    for (k = 0; k < 6; k++) {
        place = rd32(PLACES + 4 * k);
        digit = value / place;
        if ((s32)rd32(F0) == 1 || digit != 0) {
            ps1ram[BUF + k] = ps1ram[DIG + digit];
            w32(F0, 1);
        } else {
            ps1ram[BUF + k] = ps1ram[BLANK + 2];
        }
        value %= place;
    }
    w32(F0, 0);
    ps1ram[BUF + 6] = ps1ram[DIG];
}
static void copy_back(u32 s) {
    s32 k;

    for (k = 0; k < (s8)ps1ram[s + 0x72] - 1; k++)
        ps1ram[cell(s, k) + 2] = ps1ram[BUF + 1 + k];
}
/* a held direction: the repeat fires at hBC >= 13 (unsigned), h +- 1 stored before the sound */
static void hold(u32 s, s32 d) {
    if (rd16(s + 0xBC) >= (FL(F_LIMIT_12) ? 12u : 13u)) {
        paths |= P_REP | (d < 0 ? P_DOWN : 0);
        w16(s + 0xBC, 12);
        w16(s + 0x86, (u32)((s16)rd16(s + 0x86) + d));
        sound(0x81);
    } else {
        w16(s + 0xBC, rd16(s + 0xBC) + 1);
    }
}
static s32 model(void) {
    u32 s = slot_of(), sum;
    s32 ret = 0, k, lim, zr;
    u8 c, step;

    paths = 0;
    if (!(rd32(s) & 0x1000000u)) {
        paths |= P_INIT;
        w32(s, rd32(s) | 0x1000000u);
        w16(s + 0xBC, 0);
        w16(s + 0x86, 0);
        ps1ram[s + 0x71] = FL(F_INIT_B71_0) ? 0 : 4;
        w16(s + 4, FL(F_INIT_CNT) ? 0 : 5);
        ps1ram[s + 0x73] = 0;
        ps1ram[s + 0x72] = ps1ram[(rd32(s + 0x6C) & 0x1FFFFFu) + 1];
        ps1ram[SH] = 0x60;
        ps1ram[STP] = 2;
        for (k = 0; k < (s8)ps1ram[s + 0x72]; k++)
            ps1ram[cell(s, k) + 2] = ps1ram[DIG];
    }
    c = ps1ram[s + 0x71];
    w32(s, rd32(s) | 0x10000000u);
    if ((s16)rd16(s + 4) > 0) {
        paths |= P_CNT;
        w16(s + 4, rd16(s + 4) - 1);
    } else if (rd16(s + 0xBA) & 0x4000) {
        if ((s32)rd32(VAL) != 0 || FL(F_CONFIRM_ZERO)) {
            paths |= P_CONFIRM;
            sound(0x82);
            ret = 1;
            w32(s, rd32(s) & ~0x1000000u);
        } else {
            paths |= P_REFUSED;
            sound(0x1C6);
        }
    } else if (rd16(s + 0xBA) & 0x1000) {
        paths |= P_CANCEL;
        sound(0x83);
        ret = 1;
        if (!FL(F_CANCEL_KEEP))
            w32(VAL, 0);
        w32(s, rd32(s) & ~0x1000000u);
    } else if (rd16(s + 0xBA) & 0x20) {
        ps1ram[s + 0x71] = (u8)(c + 1);
        if ((s8)ps1ram[s + 0x71] < (s8)ps1ram[s + 0x72] - 1) {
            paths |= P_RIGHT;
            if (FL(F_RIGHT_LATE))
                sound(0x83);
            w16(s + 0x86, search(ps1ram[cell(s, (s8)ps1ram[s + 0x71]) + 2]));
            if (!FL(F_RIGHT_LATE))
                sound(0x83);
        } else {
            paths |= P_RIGHTEND;
            ps1ram[s + 0x71] = (u8)(ps1ram[s + 0x72] - 2);
        }
    } else if (rd16(s + 0xBA) & 0x80) {
        paths |= P_LEFT;
        if (c != 0)
            ps1ram[s + 0x71] = (u8)(c - 1);
        if (FL(F_LEFT_EARLY))
            w16(s + 0x86, search(ps1ram[cell(s, (s8)ps1ram[s + 0x71]) + 2]));
        sound(0x83);
        if (!FL(F_LEFT_EARLY))
            w16(s + 0x86, search(ps1ram[cell(s, (s8)ps1ram[s + 0x71]) + 2]));
    } else if (rd16(s + 0xBA) & 0x10) {
        paths |= P_UPE;
        w16(s + 0xBC, 0);
        w16(s + 0x86, (u32)((s16)rd16(s + 0x86) + 1));
        sound(0x81);
    } else if (((rd16(s + 0xB8) | rd16(s + 0xBA) << 16) & 0x100010u) == 0x10) {
        hold(s, 1);
    } else if (rd16(s + 0xBA) & 0x40) {
        paths |= P_DOWN;
        w16(s + 0xBC, 0);
        w16(s + 0x86, (u32)((s16)rd16(s + 0x86) - 1));
        sound(0x81);
    } else if (((rd16(s + 0xB8) | rd16(s + 0xBA) << 16) & 0x400040u) == 0x40) {
        hold(s, -1);
    }
    if ((s16)rd16(s + 0x86) >= (FL(F_WRAP_9) ? 9 : 10)) {
        paths |= P_WRAPHI;
        w16(s + 0x86, 0);
    }
    if ((s16)rd16(s + 0x86) < 0) {
        paths |= P_WRAPLO;
        w16(s + 0x86, 9);
    }
    if (ret == 0) {
        for (k = 0; k < (s8)ps1ram[s + 0x72]; k++)
            ps1ram[cell(s, k) + 1] = FL(F_BLINK_40) ? 0x40 : 0x50;
        ps1ram[cell(s, (s8)ps1ram[s + 0x71]) + 2] = ps1ram[DIG + (s16)rd16(s + 0x86)];
        ps1ram[cell(s, (s8)ps1ram[s + 0x71]) + 1] = ps1ram[SH];
        step = ps1ram[STP];
        ps1ram[SH] = (u8)(ps1ram[SH] + step);
        if (ps1ram[SH] == 0x90 || ps1ram[SH] == 0x60) {
            paths |= P_TURN;
            ps1ram[STP] = (u8)-step;
        }
        sum = 0;
        for (k = 0; k < (s8)ps1ram[s + 0x72] - (FL(F_SUM_B72) ? 0 : 1); k++)
            sum = sum * 10 + (u32)(ps1ram[cell(s, k) + 2] - ps1ram[DIG]);
        if (!FL(F_E0_LATE))
            w32(VAL, sum);
        zr = (s32)hook(FTG_4327C, FL(F_PRICE_POS) ? (s32)rd32(PRICE) : -(s32)rd32(PRICE), 0, 0);
        if (FL(F_E0_LATE))
            w32(VAL, sum);
        if (zr != 0)
            paths |= P_ZEN;
        lim = zr != 0 && !FL(F_LIM_PRICE) ? (s32)rd32(ZEN) : (s32)rd32(PRICE);
        if (FL(F_LIM_SIGNED) ? lim < (s32)rd32(VAL) : (u32)lim < rd32(VAL)) {
            paths |= P_CLAMP;
            write_number((u32)lim);
            if (!FL(F_NO_COPYBACK))
                copy_back(s);
            w32(VAL, (u32)lim);
            w16(s + 0x86, (u32)(ps1ram[cell(s, (s8)ps1ram[s + 0x71]) + 2] - ps1ram[DIG]));
        }
    } else {
        write_number(rd32(VAL));
        copy_back(s);
        for (k = 0; k < (s8)ps1ram[s + 0x72]; k++)
            ps1ram[cell(s, k) + 1] = FL(F_COMMIT_90) ? 0x90 : 0x80;
        if (!FL(F_NO_W2))
            w32(s + 0x6C, rd32(s + 0x6C) + 2);
    }
    if (!FL(F_NO_800000))
        w32(s, rd32(s) | 0x800000u);
    return ret;
}

static void setup(const Case *c) {
    u32 s = SLOT0 + c->idx * SLOTSZ, w = (u32)((s32)(CMD + 0x400) + c->wadj), k;

    fm_load(&im_base);
    cur = *c;
    if (c->fill != 0) {
        u32 x = c->fill;

        for (k = w - 0x300; k < w + 0x300; k++) {
            x = x * 1103515245u + 12345u;
            ps1ram[k] = (x >> 24) & 1 ? ps1ram[DIG + (x >> 8) % 10] : (u8)(x >> 16);
        }
    }
    w32(s, c->flags);
    w16(s + 4, (u16)c->cnt);
    w32(s + 0x6C, PS1(w));
    ps1ram[s + 0x71] = c->b71;
    ps1ram[s + 0x72] = c->b72;
    ps1ram[s + 0x73] = c->b73;
    w16(s + 0x86, (u16)c->h86);
    w16(s + 0xB8, c->hb8);
    w16(s + 0xBA, c->hba);
    w16(s + 0xBC, c->hbc);
    ps1ram[SH] = c->e8;
    ps1ram[STP] = c->ec;
    w32(F0, (u32)c->f0);
    w32(VAL, (u32)c->e0val);
    w32(PRICE, (u32)c->price);
    w32(ZEN, (u32)c->zen);
    ps1ram[w + 1] = c->len;
    for (k = 0; k < c->nch; k++)
        ps1ram[w - ((s8)c->b72 - (s32)k) * 3 + 2] = c->ch[k];
}

typedef struct {
    u32 off, size, val;
} Store;
typedef struct {
    s32 k, a, b;
} Call;
typedef struct {
    const char *name;
    Case c;
    Store st[24];
    Call call[2];
    s32 ret;
} Row;

#define S SLOT0
#define W (CMD + 0x400)
#define FLAGS {S, 4, 0x11800000u}
#define DONE {S, 4, 0x10800000u}
#define SND(x) {FTG_A008, x, 1}
#define CHK {FTG_4327C, -999999, 0}
/* the BUF image of Moji_write_number: the bytes 0..3, 4..5, 6 */
#define BUFW(a, b, c) {BUF, 4, a}, {BUF + 4, 2, b}, {BUF + 6, 1, c}

static const Row rows[] = {
    {"idle: the shades, the cursor shade, the value 861 under the price (the digit chars step by 7)",
     {.flags = 0x01000000u, .b72 = 4, .b71 = 1, .h86 = 2, .e8 = 0x70, .ec = 2, .e0val = 0x12345, .price = 999999, .nch = 4, .ch = {0x18, 0x1F, 0x26, 0x99}},
     {FLAGS, {W - 11, 1, 0x50}, {W - 8, 1, 0x70}, {W - 5, 1, 0x50}, {W - 2, 1, 0x50}, {SH, 1, 0x72}, {VAL, 4, 861}},
     {CHK},
     0},
    {"the value 861 over the price 450: written back as blanks and digits, h from the cursor cell",
     {.flags = 0x01000000u, .b72 = 4, .b71 = 1, .h86 = 2, .e8 = 0x70, .ec = 2, .e0val = 0x12345, .price = 450, .nch = 4, .ch = {0x18, 0x1F, 0x26, 0x99}},
     {FLAGS, {W - 11, 1, 0x50}, {W - 8, 1, 0x70}, {W - 5, 1, 0x50}, {W - 2, 1, 0x50}, {SH, 1, 0x72}, {W - 10, 1, 0x22}, {W - 7, 1, 0x22}, {W - 4, 1, 0x2D},
      BUFW(0x2D222222u, 0x1134, 0x11), {VAL, 4, 450}, {S + 0x86, 2, 0x11}},
     {{FTG_4327C, -450, 0}},
     0},
    {"the price check refuses: the limit is the Zenny 7",
     {.flags = 0x01000000u, .b72 = 4, .b71 = 1, .h86 = 2, .e8 = 0x70, .ec = 2, .e0val = 0x12345, .price = 999999, .zen = 7, .zret = 1, .nch = 4, .ch = {0x18, 0x1F, 0x26, 0x99}},
     {FLAGS, {W - 11, 1, 0x50}, {W - 8, 1, 0x70}, {W - 5, 1, 0x50}, {W - 2, 1, 0x50}, {SH, 1, 0x72}, {W - 10, 1, 0x22}, {W - 7, 1, 0x22}, {W - 4, 1, 0x22},
      BUFW(0x22222222u, 0x4222, 0x11), {VAL, 4, 7}, {S + 0x86, 2, 0x11}},
     {CHK},
     0},
    {"confirm (0x4000) with 12345: sound 0x82, the digits rewritten, the shade 0x80, W + 2, ret 1",
     {.flags = 0x01000000u, .b72 = 4, .b71 = 1, .hba = 0x4000, .h86 = 3, .e8 = 0x70, .ec = 2, .e0val = 12345, .price = 999999, .nch = 4, .ch = {0x50, 0x50, 0x50, 0x99}},
     {DONE, BUFW(0x261F1822u, 0x342D, 0x11), {W - 10, 1, 0x18}, {W - 7, 1, 0x1F}, {W - 4, 1, 0x26}, {W - 11, 1, 0x80}, {W - 8, 1, 0x80}, {W - 5, 1, 0x80}, {W - 2, 1, 0x80},
      {S + 0x6C, 4, PS1(W + 2)}},
     {SND(0x82)},
     1},
    {"confirm at 0 refused: sound 0x1C6, then the idle display",
     {.flags = 0x01000000u, .b72 = 4, .b71 = 1, .hba = 0x4000, .h86 = 2, .e8 = 0x70, .ec = 2, .e0val = 0, .price = 999999, .nch = 4, .ch = {0x18, 0x1F, 0x26, 0x99}},
     {FLAGS, {W - 11, 1, 0x50}, {W - 8, 1, 0x70}, {W - 5, 1, 0x50}, {W - 2, 1, 0x50}, {SH, 1, 0x72}, {VAL, 4, 861}},
     {SND(0x1C6), CHK},
     0},
    {"cancel (0x1000) with the leading-zero state set: sound 0x83, E0 0, the digits '0', ret 1",
     {.flags = 0x01000000u, .b72 = 3, .b71 = 0, .hba = 0x1000, .h86 = 2, .e8 = 0x70, .ec = 2, .e0val = 500, .f0 = 1, .price = 999999, .nch = 3, .ch = {0x18, 0x1F, 0x99}},
     {DONE, {VAL, 4, 0}, {F0, 4, 0}, BUFW(0x11111111u, 0x1111, 0x11), {W - 7, 1, 0x11}, {W - 4, 1, 0x11}, {W - 8, 1, 0x80}, {W - 5, 1, 0x80}, {W - 2, 1, 0x80},
      {S + 0x6C, 4, PS1(W + 2)}},
     {SND(0x83)},
     1},
    {"right to the digit 5: h 5 stored, then sound 0x83",
     {.flags = 0x01000000u, .b72 = 4, .b71 = 0, .hba = 0x20, .h86 = 7, .e8 = 0x70, .ec = 2, .e0val = 0x12345, .price = 999999, .nch = 4, .ch = {0x18, 0x34, 0x26, 0x99}},
     {FLAGS, {S + 0x71, 1, 1}, {S + 0x86, 2, 5}, {W - 11, 1, 0x50}, {W - 8, 1, 0x70}, {W - 5, 1, 0x50}, {W - 2, 1, 0x50}, {SH, 1, 0x72}, {VAL, 4, 1071}},
     {SND(0x83), CHK},
     0},
    {"right at the end: the cursor held at n - 2, no sound",
     {.flags = 0x01000000u, .b72 = 4, .b71 = 2, .hba = 0x20, .h86 = 6, .e8 = 0x70, .ec = 2, .e0val = 0x12345, .price = 999999, .nch = 4, .ch = {0x18, 0x1F, 0x26, 0x99}},
     {FLAGS, {W - 11, 1, 0x50}, {W - 8, 1, 0x50}, {W - 5, 1, 0x70}, {W - 2, 1, 0x50}, {W - 4, 1, 0x3B}, {SH, 1, 0x72}, {VAL, 4, 882}},
     {CHK},
     0},
    {"left at 0 on a non-digit: h 10 wraps to 0, the shade reaches 0x90 and turns",
     {.flags = 0x01000000u, .b72 = 3, .b71 = 0, .hba = 0x80, .h86 = 4, .e8 = 0x8E, .ec = 2, .e0val = 0x12345, .price = 999999, .nch = 3, .ch = {0x99, 0x1F, 0x99}},
     {FLAGS, {S + 0x86, 2, 0}, {W - 8, 1, 0x8E}, {W - 5, 1, 0x50}, {W - 2, 1, 0x50}, {W - 7, 1, 0x11}, {SH, 1, 0x90}, {STP, 1, 0xFE}, {VAL, 4, 14}},
     {SND(0x83), CHK},
     0},
    {"up edge from 9: wraps to 0, hBC 0, sound 0x81",
     {.flags = 0x01000000u, .b72 = 2, .b71 = 0, .hba = 0x10, .hbc = 9, .h86 = 9, .e8 = 0x70, .ec = 2, .e0val = 0x12345, .price = 999999, .nch = 2, .ch = {0x50, 0x99}},
     {FLAGS, {S + 0xBC, 2, 0}, {S + 0x86, 2, 0}, {W - 5, 1, 0x70}, {W - 2, 1, 0x50}, {W - 4, 1, 0x11}, {SH, 1, 0x72}, {VAL, 4, 0}},
     {SND(0x81), CHK},
     0},
    {"down held at hBC 13: hBC 12, h -1 wraps to 9, sound 0x81, the shade reaches 0x60 and turns",
     {.flags = 0x01000000u, .b72 = 2, .b71 = 0, .hb8 = 0x40, .hbc = 13, .h86 = 0, .e8 = 0x62, .ec = 0xFE, .e0val = 0x12345, .price = 999999, .nch = 2, .ch = {0x11, 0x99}},
     {FLAGS, {S + 0xBC, 2, 12}, {S + 0x86, 2, 9}, {W - 5, 1, 0x62}, {W - 2, 1, 0x50}, {W - 4, 1, 0x50}, {SH, 1, 0x60}, {STP, 1, 2}, {VAL, 4, 63}},
     {SND(0x81), CHK},
     0},
    {"up held below the limit: hBC + 1, no sound",
     {.flags = 0x01000000u, .b72 = 2, .b71 = 0, .hb8 = 0x10, .hbc = 5, .h86 = 3, .e8 = 0x70, .ec = 2, .e0val = 0x12345, .price = 999999, .nch = 2, .ch = {0x26, 0x99}},
     {FLAGS, {S + 0xBC, 2, 6}, {W - 5, 1, 0x70}, {W - 2, 1, 0x50}, {SH, 1, 0x72}, {VAL, 4, 21}},
     {CHK},
     0},
    {"init: n 6 from W[1], the cursor 4, the delay 5 (then 4, the confirm ignored), digits '0', the shade 0x60",
     {.flags = 0, .b72 = 0x33, .len = 6, .b71 = 9, .b73 = 7, .hba = 0x4000, .hbc = 3, .h86 = 5, .e8 = 0x80, .ec = 0xFE, .e0val = 0x12345, .price = 999999},
     {FLAGS, {S + 4, 2, 4}, {S + 0x71, 1, 4}, {S + 0x72, 1, 6}, {S + 0x73, 1, 0}, {S + 0x86, 2, 0}, {S + 0xBC, 2, 0}, {W - 16, 1, 0x11}, {W - 13, 1, 0x11},
      {W - 10, 1, 0x11}, {W - 7, 1, 0x11}, {W - 4, 1, 0x11}, {W - 1, 1, 0x11}, {W - 17, 1, 0x50}, {W - 14, 1, 0x50}, {W - 11, 1, 0x50}, {W - 8, 1, 0x50},
      {W - 5, 1, 0x60}, {W - 2, 1, 0x50}, {SH, 1, 0x62}, {STP, 1, 2}, {VAL, 4, 0}},
     {CHK},
     0},
};

static int row_run(const Row *r) {
    Case c = r->c;
    Log want, log_m;
    s32 ret_m, ret_c;
    unsigned k;
    int ok;

    setup(&c);
    fm_save(&im_entry);
    memset(&lg, 0, sizeof(lg));
    entry_bad = 0;
    snapmode = 1;
    ret_m = model();
    snapmode = 0;
    fm_save(&im_m);
    log_m = lg;
    fm_load(&im_entry);
    memset(&lg, 0, sizeof(lg));
    ft_gen_hook = hook;
    snapmode = 2;
    ret_c = Moji_cmd_E9_number_entry(PS1_P(MojiSlot, PS1(c.idx * SLOTSZ + SLOT0)));
    snapmode = 0;
    ft_gen_hook = NULL;
    fm_save(&im_c);
    fm_copy(&im_want, &im_entry);
    for (k = 0; k < 24 && r->st[k].size != 0; k++)
        memcpy(im_want.ram + r->st[k].off, &r->st[k].val, r->st[k].size);
    memset(&want, 0, sizeof(want));
    for (k = 0; k < 2 && r->call[k].k != 0; k++) {
        want.k[k] = r->call[k].k;
        want.a[k] = r->call[k].a;
        want.b[k] = r->call[k].b;
        want.n++;
    }
    ok = !fm_cmp(r->name, "the C", &im_want, &im_c) && !fm_cmp(r->name, "the model", &im_want, &im_m);
    ok = ok && same_log(&lg, &want) && same_log(&log_m, &want) && entry_bad == 0 && ret_c == r->ret && ret_m == r->ret;
    if (!ok) {
        fx_fail++;
        fprintf(stderr, "Moji_cmd_E9_number_entry: row (%s) failed: ret C %d model %d want %d; calls C %u model %u want %u; entry_bad %u\n", r->name, ret_c, ret_m, r->ret, lg.n, log_m.n, want.n,
                entry_bad);
    }
    FT_CHECK(ok);
    n_far_ok += (unsigned)fm_far_controls(&im_want, &im_c, &im_m, &n_far);
    return ok;
}

static s32 pick32(const s32 *v, unsigned n) {
    return v[rng() % n];
}
static void gen_case(Case *c) {
    static const u16 hbas[] = {0x4000, 0x1000, 0x20, 0x80, 0x10, 0x40, 0, 0};
    static const u16 hb8s[] = {0x10, 0x40, 0, 0};
    static const u16 hbcs[] = {0, 12, 13, 0xFFFF};
    static const s32 ecs[] = {2, -2, 0};
    unsigned k, r;
    s32 mod;

    memset(c, 0, sizeof(*c));
    c->idx = rng() % 32;
    c->flags = rng() & ~0x01800000u;
    if (rng() % 4 != 0)
        c->flags |= 0x01000000u;
    if (rng() % 2)
        c->flags |= 0x00800000u;
    c->wadj = (s32)(rng() % 0x200) - 0x100;
    c->b72 = rng() % 6 != 0 ? (u8)(1 + rng() % 8) : (u8)rng();
    c->len = rng() % 6 != 0 ? (u8)(1 + rng() % 8) : (u8)rng();
    r = rng() % 5;
    c->b71 = r < 2 ? (u8)(c->b72 - 2 + rng() % 2) : r < 4 ? (u8)(rng() % ((c->b72 & 0x7F) + 1)) : (u8)rng();
    c->b73 = (u8)rng();
    r = rng() % 8;
    c->h86 = r < 5 ? (s16)(rng() % 10) : r == 5 ? (s16)-1 : r == 6 ? (s16)(9 + rng() % 2) : (s16)rng();
    r = rng() % 8;
    c->cnt = r < 6 ? 0 : r == 6 ? (s16)(1 + rng() % 5) : (s16)rng();
    c->hba = hbas[rng() % 8];
    if (c->hba == 0 && rng() % 2)
        c->hba = (u16)rng();
    c->hb8 = hb8s[rng() % 4];
    if (c->hb8 == 0 && rng() % 2)
        c->hb8 = (u16)rng();
    c->hbc = rng() % 5 != 0 ? hbcs[rng() % 4] : (u16)(rng() % 16);
    if (rng() % 8 == 0)
        c->hbc = (u16)rng();
    c->e8 = (u8)(0x60 + 2 * (rng() % 25));
    c->ec = (u8)pick32(ecs, 3);
    if (c->ec == 0)
        c->ec = (u8)rng();
    c->nch = (u8)(rng() % 11);
    for (k = 0; k < c->nch; k++)
        c->ch[k] = rng() % 6 != 0 ? (u8)(0x11 + 7 * (rng() % 10)) : (u8)rng();
    /* values near the entered number's range, so that the clamp goes both ways */
    mod = 1;
    for (k = 1; k < 7 && k < (c->b72 & 0x7F); k++)
        mod *= 10;
    r = rng() % 5;
    c->e0val = r == 0 ? 0 : r < 3 ? (s32)(rng() % (u32)mod) : (s32)rng();
    r = rng() % 6;
    c->price = r < 3 ? (s32)(rng() % (u32)(mod + 1)) : r == 3 ? 999999 : r == 4 ? 0 : (s32)rng();
    r = rng() % 5;
    c->zen = r < 3 ? (s32)(rng() % (u32)(mod + 1)) : r == 3 ? -(s32)(rng() % 1000) : (s32)rng();
    r = rng() % 4;
    c->zret = r < 2 ? 0 : r == 2 ? 1 : (s32)rng();
    r = rng() % 4;
    c->f0 = r < 2 ? 0 : r == 2 ? 1 : (s32)rng();
    c->fill = rng() | 1;
}

static void run_case(void) {
    Case c;
    Log log_m;
    s32 ret_m, ret_c;
    unsigned p;
    int ok, f;

    gen_case(&c);
    setup(&c);
    fm_save(&im_entry);
    memset(&lg, 0, sizeof(lg));
    snapmode = 1;
    ret_m = model();
    snapmode = 0;
    p = paths;
    log_m = lg;
    fm_save(&im_m);
    fm_load(&im_entry);
    memset(&lg, 0, sizeof(lg));
    entry_bad = 0;
    ft_gen_hook = hook;
    snapmode = 2;
    ret_c = Moji_cmd_E9_number_entry(PS1_P(MojiSlot, PS1(c.idx * SLOTSZ + SLOT0)));
    snapmode = 0;
    ft_gen_hook = NULL;
    fm_save(&im_c);
    n_entry_bad += entry_bad != 0;
    ok = fm_equal(&im_c, &im_m) && same_log(&lg, &log_m) && entry_bad == 0 && ret_c == ret_m;
    if (!ok) {
        fprintf(stderr,
                "Moji_cmd_E9_number_entry: random case %u (slot %u, flags 0x%08X, n 0x%02X, c 0x%02X, h %d, cnt %d, hBA 0x%04X, hB8 0x%04X, hBC 0x%04X, E0 %d, price %d, zen %d, zret %d) differs: ret C %d "
                "model %d, calls C %u model %u\n",
                n_cases, c.idx, c.flags, c.b72, c.b71, c.h86, c.cnt, c.hba, c.hb8, c.hbc, c.e0val, c.price, c.zen, c.zret, ret_c, ret_m, lg.n, log_m.n);
        (void)fm_cmp("random case", "the C", &im_m, &im_c);
        n_bad++;
    }
    FT_CHECK(ok);
    for (f = 0; f < NP; f++)
        st[f] += (p >> f) & 1;
    if (n_cases % 8 == 0) {
        fm_copy(&im_want, &im_m);
        n_far_ok += (unsigned)fm_far_controls(&im_want, &im_c, &im_m, &n_far);
    }
    for (f = F_NONE + 1; f < F_NFLAW; f++) {
        Log log_f;
        s32 ret_f;
        int diff;

        fm_load(&im_entry);
        memset(&lg, 0, sizeof(lg));
        entry_bad = 0;
        quiet = 1;
        flaw = f;
        snapmode = 2;
        ret_f = model();
        snapmode = 0;
        flaw = F_NONE;
        quiet = 0;
        log_f = lg;
        diff = !same_log(&log_f, &log_m) || ret_f != ret_m || entry_bad != 0 || memcmp(ps1ram, im_c.ram, PS1_RAM_SIZE) != 0;
        flawruns[f]++;
        rej[f] += (unsigned)diff;
    }
    entry_bad = 0;
    n_cases++;
}

void functest_Moji_cmd_E9_number_entry(void) {
    static const char *const stname[NP] = {"init", "delay", "confirm", "refused", "cancel", "right", "right end", "left", "up edge", "repeat", "down", "wrap high", "wrap low", "clamp",
                                           "zenny", "turn"};
    static const u32 places[6] = {100000, 10000, 1000, 100, 10, 1};
    unsigned i, nrows = sizeof(rows) / sizeof(rows[0]);
    int f;

    fm_save(&saved);
    fm_pattern();
    for (i = 0; i < 10; i++)
        ps1ram[DIG + i] = (u8)(0x11 + 7 * i);
    for (i = 0; i < 6; i++)
        w32(PLACES + 4 * i, places[i]);
    for (i = 0; i < 3; i++)
        ps1ram[BLANK + i] = (u8)(0x20 + i);
    w32(F0, 0);
    fm_save(&im_base);
    for (i = 0; i < nrows; i++)
        (void)row_run(&rows[i]);
    FT_CHECK(fx_fail == 0);
    FT_CHECK(n_far == 2 * nrows && n_far_ok == n_far);
    ch_seed(0x59E74u);
    for (i = 0; i < 6000; i++)
        run_case();
    if (getenv("FT_COUNTS") != NULL) {
        for (i = 0; i < NP; i++)
            fprintf(stderr, "Moji_cmd_E9_number_entry: %s %u\n", stname[i], st[i]);
        fprintf(stderr, "Moji_cmd_E9_number_entry: %u checks at the calls\n", n_entry_checks);
    }
    FT_CHECK(n_bad == 0 && n_entry_bad == 0);
    for (i = 0; i < NP; i++) {
        if (st[i] < 40)
            fprintf(stderr, "Moji_cmd_E9_number_entry: the path '%s' ran only %u times\n", stname[i], st[i]);
        FT_CHECK(st[i] >= 40);
    }
    FT_CHECK(n_far > 100 && n_far_ok == n_far);
    for (f = F_NONE + 1; f < F_NFLAW; f++) {
        if (rej[f] < 3)
            fprintf(stderr, "Moji_cmd_E9_number_entry: flawed model %d was rejected only %u times in %u runs\n", f, rej[f], flawruns[f]);
        FT_CHECK(rej[f] >= 3);
    }
    printf("Moji_cmd_E9_number_entry: %u rows + %u cases; %u far-store controls; flawed models rejected:", nrows, n_cases, n_far);
    for (f = F_NONE + 1; f < F_NFLAW; f++)
        printf(" %u/%u", rej[f], flawruns[f]);
    printf("\n");
    fm_load(&saved);
}
