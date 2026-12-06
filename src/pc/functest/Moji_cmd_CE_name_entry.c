/* DATA-OK: test fixtures, not game data. The hex literals are RAM addresses, flag bits and expected values derived by hand from the asm. */
/* Equivalence test of `Moji_cmd_CE_name_entry` (MATCHING since m7-fableswarm1; written for its FUNCTIONAL body) (src/main/game_800485E4.c, 1316 bytes, the message command 0xCE: the name entry, m7-mainbig2). The asm is Moji_cmd_CE_name_entry.s of the matching
 * build's split. With s = the slot (Moji_work, 0xC4 bytes per slot), W = the word s+0x6C (the command pointer; W[1] is the name length), n = (s8) the byte s+0x72, the cell k = W - (n - k) * 3
 * (a three-byte record; [1] is the shade, [2] the character), T = Moji_name_entry_glyphs (the 37 characters), E0 = Moji_name_entry_blink_colour (the cursor shade), E4 = Moji_name_entry_blink_step (its step), h = the halfword s+0x86 (signed):
 *
 *   1. if !(flags & 0x1000000): flags |= 0x1000000, hBC = 0, h = 0, the bytes +0x73 and +0x71 = 0, n = W[1], E0 = 0x60, E4 = 2, then cell k [2] = T[0] for k < n.
 *   2. c = the byte s+0x71; b = hB8 | hBA << 16; flags |= 0x10000000. The first applicable of:
 *      right (b & 0x40200000): c + 1 stored; if (s8)(c + 1) >= n: flags &= ~0x1000000, the halfword D_800C1B94[D_800989D4] + 4 + 2k = cell k [2] for k < n, ret 1; else h = search(cell c+1 [2]).
 *         Then sound(0x82, 1, 0).
 *      left (b & 0x10800000): c - 1 stored when c != 0; sound(0x83, 1, 0); then h = search(cell [2] at the stored cursor).
 *      up edge (hBA & 0x10): hBC = 0, h + 1, sound(0x81). Up held ((b & 0x100010) == 0x10): if hBC >= 13 (unsigned): hBC = 12, h + 1, sound(0x81); else hBC + 1.
 *      down edge (hBA & 0x40) / down held ((b & 0x400040) == 0x40): the same with h - 1.
 *      search(x) = the first i < 0x25 with T[i] == x, else 0x25.
 *   3. h >= 0x25: h = 0; h < 0: h = 0x24.
 *   4. ret 0: cell k [1] = 0x50 for k < n, cell c [2] = T[h], cell c [1] = E0, E0 += E4 (bytes), and E4 = -E4 when E0 is then 0x90 or 0x60. ret 1: cell k [1] = 0x80 for k < n, W += 2.
 *   5. flags |= 0x800000; return ret.
 *
 * Sound_queue_command (the sound call) is a recording double (wraps.c: ft_gen_hook, FTG_A008); it saves the whole RAM and scratchpad (model run) or compares with it (C run, flawed models) so that a store
 * on the wrong side of the call is seen.
 *
 * Expectations: (1) the literal rows `rows` (complete expected images: the entry image plus exactly the row's stores, the sound log, the return value, the far-store controls); (2) `model()` against
 * the C on seeded cases (slots 0..31, every direction as an edge and as a hold, hBC around 13, h at both ends, signed cursor and length bytes, characters missing from T, the shade at both turns);
 * (3) the flawed models, each differing from the C on at least three runs. */
#include "chain.h"
#include "fullmem.h"

#include "memmap.h"
#include "mojislot.h"
#include "wraps.h"

_Static_assert(FT_SAME_TYPE(Moji_cmd_CE_name_entry, MojiCmdFn), "Moji_cmd_CE_name_entry vs MojiCmdFn");

#define SLOT0 0x000BB6B8u
#define SLOTSZ 0xC4u
#define TBL 0x0008D0ACu
#define E0 0x000986E0u
#define E4 0x000986E4u
#define L89D4 0x000989D4u
#define RECS 0x000C1B94u
#define CMD 0x00140000u
#define NT 37
#define PS1(off) ((u32)PS1_KSEG0_BASE | (off))

enum {
    F_NONE,
    F_CMP_UNSIGNED,  /* the commit compare unsigned */
    F_WRAP_24,       /* the upper wrap at 0x24 */
    F_LEFT_NOZERO,   /* left moves below 0 */
    F_NO_FLIP,       /* the shade step never turns */
    F_COMMIT_STRIDE, /* the record stride 12 */
    F_SOUND_82,      /* left plays 0x82 */
    F_H86_EARLY,     /* left stores h before the sound */
    F_LIMIT_12,      /* the hold limit 12 */
    F_NO_W6C,        /* the commit keeps W */
    F_INIT_IDX,      /* the init keeps the cursor */
    F_NO_10M,        /* no flag 0x10000000 */
    F_COMMIT_KEEP,   /* the commit keeps the flag 0x1000000 */
    F_BLINK_40,      /* the shade 0x40 instead of 0x50 */
    F_COMMIT_90,     /* the commit shade 0x90 */
    F_SEARCH_24,     /* the search stops at 0x24 */
    F_UPDOWN_SWAP,   /* up and down swapped */
    F_RIGHT_MASK,    /* right only on 0x200000 */
    F_LEFT_MASK,     /* left only on 0x800000 */
    F_E0_62,         /* the init shade 0x62 */
    F_REC_PLUS2,     /* the record field at +2 */
    F_NO_800000,     /* no flag 0x800000 */
    F_RET0,          /* always returns 0 */
    F_LEN_BYTE0,     /* the length from W[0] */
    F_B73_KEPT,      /* the init keeps the byte +0x73 */
    F_HBC_KEPT,      /* the init keeps hBC */
    F_NFLAW
};
static int flaw;
#define FL(n) (flaw == (n))

typedef struct {
    u32 idx, flags;
    s32 wadj;
    u8 b71, b72, b73, len;
    s16 h86;
    u16 hb8, hba, hbc;
    u8 e0, e4, rec, nch;
    u8 ch[13];
    u32 fill; /* 0: no fill around W */
} Case;

typedef struct {
    unsigned n;
    s32 a[4], b[4], c[4];
} Log;

enum { P_INIT = 1, P_COMMIT = 2, P_RIGHT = 4, P_LEFT = 8, P_UPE = 0x10, P_REP = 0x20, P_DOWN = 0x40, P_WRAPHI = 0x80, P_WRAPLO = 0x100, P_FLIP = 0x200, P_MISS = 0x400, P_HOLD = 0x800 };

static Log lg;
static Case cur;
static int snapmode, quiet; /* snapmode: 0 none, 1 save the image at the call, 2 compare with it */
static unsigned paths, entry_bad, n_entry_bad, n_entry_checks;
static FmImg im_base, im_entry, im_c, im_m, im_want, im_call, im_now, saved;
static unsigned fx_fail, rej[F_NFLAW], flawruns[F_NFLAW], n_far, n_far_ok, n_cases, n_bad, st[12];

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
    if (lg.n < 4) {
        lg.a[lg.n] = (s32)a;
        lg.b[lg.n] = (s32)b;
        lg.c[lg.n] = (s32)c;
    }
    (void)kind;
    lg.n++;
    if (snapmode == 1) {
        fm_save(&im_call);
    } else if (snapmode == 2) {
        fm_save(&im_now);
        n_entry_checks++;
        if (!fm_equal(&im_now, &im_call)) {
            if (entry_bad == 0 && !quiet)
                (void)fm_cmp("Moji_cmd_CE_name_entry", "the image at the call", &im_call, &im_now);
            entry_bad++;
        }
    }
    return 0;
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

    for (i = 0; i < (FL(F_SEARCH_24) ? 0x24u : 0x25u) && ps1ram[TBL + i] != x; i++)
        ;
    return i;
}
static void sound(s32 code) {
    (void)hook(FTG_A008, code, 1, 0);
}
/* up/down: h +- 1 is stored in the delay slot of the sound call (wrapped only afterwards) */
static void step_h(u32 s, s32 up) {
    w16(s + 0x86, (u32)((s16)rd16(s + 0x86) + (FL(F_UPDOWN_SWAP) ? -up : up)));
    sound(0x81);
}
static s32 model(void) {
    u32 s = slot_of(), b, i;
    s32 ret = 0, k;
    u8 c;

    paths = 0;
    if (!(rd32(s) & 0x1000000u)) {
        u8 len = ps1ram[(rd32(s + 0x6C) & 0x1FFFFFu) + (FL(F_LEN_BYTE0) ? 0 : 1)];

        paths |= P_INIT;
        w32(s, rd32(s) | 0x1000000u);
        if (!FL(F_HBC_KEPT))
            w16(s + 0xBC, 0);
        w16(s + 0x86, 0);
        if (!FL(F_B73_KEPT))
            ps1ram[s + 0x73] = 0;
        if (!FL(F_INIT_IDX))
            ps1ram[s + 0x71] = 0;
        ps1ram[s + 0x72] = len;
        ps1ram[E0] = FL(F_E0_62) ? 0x62 : 0x60;
        ps1ram[E4] = 2;
        for (k = 0; k < (s8)ps1ram[s + 0x72]; k++)
            ps1ram[cell(s, k) + 2] = ps1ram[TBL];
    }
    c = ps1ram[s + 0x71];
    b = rd16(s + 0xB8) | rd16(s + 0xBA) << 16;
    if (!FL(F_NO_10M))
        w32(s, rd32(s) | 0x10000000u);
    if (b & (FL(F_RIGHT_MASK) ? 0x200000u : 0x40200000u)) {
        paths |= P_RIGHT;
        ps1ram[s + 0x71] = (u8)(c + 1);
        if (FL(F_CMP_UNSIGNED) ? ps1ram[s + 0x71] >= ps1ram[s + 0x72] : (s8)ps1ram[s + 0x71] >= (s8)ps1ram[s + 0x72]) {
            u32 r = RECS + ps1ram[L89D4] * (FL(F_COMMIT_STRIDE) ? 12u : 16u) + (FL(F_REC_PLUS2) ? 2u : 4u);

            paths |= P_COMMIT;
            if (!FL(F_COMMIT_KEEP))
                w32(s, rd32(s) & ~0x1000000u);
            for (k = 0; k < (s8)ps1ram[s + 0x72]; k++)
                w16(r + 2 * (u32)k, ps1ram[cell(s, k) + 2]);
            ret = 1;
        } else {
            i = search(ps1ram[cell(s, (s8)ps1ram[s + 0x71]) + 2]);
            paths |= i >= 0x25 ? P_MISS : 0;
            w16(s + 0x86, i);
        }
        sound(0x82);
    } else if (b & (FL(F_LEFT_MASK) ? 0x800000u : 0x10800000u)) {
        paths |= P_LEFT;
        if (c != 0 || FL(F_LEFT_NOZERO))
            ps1ram[s + 0x71] = (u8)(c - 1);
        if (FL(F_H86_EARLY))
            w16(s + 0x86, search(ps1ram[cell(s, (s8)ps1ram[s + 0x71]) + 2]));
        sound(FL(F_SOUND_82) ? 0x82 : 0x83);
        i = search(ps1ram[cell(s, (s8)ps1ram[s + 0x71]) + 2]);
        paths |= i >= 0x25 ? P_MISS : 0;
        w16(s + 0x86, i);
    } else if (rd16(s + 0xBA) & 0x10) {
        paths |= P_UPE;
        w16(s + 0xBC, 0);
        step_h(s, 1);
    } else if ((b & 0x100010u) == 0x10) {
        paths |= P_HOLD;
        if (rd16(s + 0xBC) >= (FL(F_LIMIT_12) ? 12u : 13u)) {
            paths |= P_REP;
            w16(s + 0xBC, 12);
            step_h(s, 1);
        } else {
            w16(s + 0xBC, rd16(s + 0xBC) + 1);
        }
    } else if (rd16(s + 0xBA) & 0x40) {
        paths |= P_DOWN;
        w16(s + 0xBC, 0);
        step_h(s, -1);
    } else if ((b & 0x400040u) == 0x40) {
        paths |= P_HOLD;
        if (rd16(s + 0xBC) >= (FL(F_LIMIT_12) ? 12u : 13u)) {
            paths |= P_REP | P_DOWN;
            w16(s + 0xBC, 12);
            step_h(s, -1);
        } else {
            w16(s + 0xBC, rd16(s + 0xBC) + 1);
        }
    }
    if ((s16)rd16(s + 0x86) >= (FL(F_WRAP_24) ? 0x24 : 0x25)) {
        paths |= P_WRAPHI;
        w16(s + 0x86, 0);
    }
    if ((s16)rd16(s + 0x86) < 0) {
        paths |= P_WRAPLO;
        w16(s + 0x86, 0x24);
    }
    if (ret == 0) {
        u8 step;

        for (k = 0; k < (s8)ps1ram[s + 0x72]; k++)
            ps1ram[cell(s, k) + 1] = FL(F_BLINK_40) ? 0x40 : 0x50;
        ps1ram[cell(s, (s8)ps1ram[s + 0x71]) + 2] = ps1ram[TBL + (s16)rd16(s + 0x86)];
        ps1ram[cell(s, (s8)ps1ram[s + 0x71]) + 1] = ps1ram[E0];
        step = ps1ram[E4];
        ps1ram[E0] = (u8)(ps1ram[E0] + step);
        if ((ps1ram[E0] == 0x90 || ps1ram[E0] == 0x60) && !FL(F_NO_FLIP)) {
            paths |= P_FLIP;
            ps1ram[E4] = (u8)-step;
        }
    } else {
        for (k = 0; k < (s8)ps1ram[s + 0x72]; k++)
            ps1ram[cell(s, k) + 1] = FL(F_COMMIT_90) ? 0x90 : 0x80;
        if (!FL(F_NO_W6C))
            w32(s + 0x6C, rd32(s + 0x6C) + 2);
    }
    if (!FL(F_NO_800000))
        w32(s, rd32(s) | 0x800000u);
    return FL(F_RET0) ? 0 : ret;
}

static void setup(const Case *c) {
    u32 s = SLOT0 + c->idx * SLOTSZ, w = (u32)((s32)(CMD + 0x400) + c->wadj), k;

    fm_load(&im_base);
    cur = *c;
    if (c->fill != 0) {
        u32 x = c->fill;

        for (k = w - 0x300; k < w + 0x300; k++) {
            x = x * 1103515245u + 12345u;
            ps1ram[k] = (x >> 24) & 1 ? ps1ram[TBL + (x >> 8) % NT] : (u8)(x >> 16);
        }
    }
    w32(s, c->flags);
    w32(s + 0x6C, PS1(w));
    ps1ram[s + 0x71] = c->b71;
    ps1ram[s + 0x72] = c->b72;
    ps1ram[s + 0x73] = c->b73;
    w16(s + 0x86, (u16)c->h86);
    w16(s + 0xB8, c->hb8);
    w16(s + 0xBA, c->hba);
    w16(s + 0xBC, c->hbc);
    ps1ram[E0] = c->e0;
    ps1ram[E4] = c->e4;
    ps1ram[L89D4] = c->rec;
    ps1ram[w + 1] = c->len;
    for (k = 0; k < c->nch; k++)
        ps1ram[w - ((s8)c->b72 - (s32)k) * 3 + 2] = c->ch[k];
}

typedef struct {
    u32 off, size, val;
} Store;
typedef struct {
    const char *name;
    Case c;
    Store st[20];
    s32 snd;
    unsigned sounds;
    s32 ret;
} Row;

#define S SLOT0
#define W (CMD + 0x400)
#define FLAGS {S, 4, 0x11800000u}
#define IDLE1(...) {.flags = 0x01000000u, .b72 = 1, .e0 = 0x70, .e4 = 2, __VA_ARGS__}

static const Row rows[] = {
    {"right to a known character: h 2, sound 0x82, the cursor shade",
     {.flags = 0x01000000u, .b72 = 3, .hba = 0x20, .h86 = 5, .hbc = 7, .e0 = 0x70, .e4 = 2, .nch = 3, .ch = {0x18, 0x1F, 0x99}},
     {FLAGS, {S + 0x71, 1, 1}, {S + 0x86, 2, 2}, {W - 8, 1, 0x50}, {W - 5, 1, 0x70}, {W - 2, 1, 0x50}, {W - 4, 1, 0x1F}, {E0, 1, 0x72}}, 0x82, 1, 0},
    {"right past the end (0x4000): the commit into record 2, the shade 0x80, W + 2, ret 1",
     {.flags = 0x01000000u, .b72 = 3, .b71 = 2, .hba = 0x4000, .rec = 2, .h86 = 4, .hbc = 3, .e0 = 0x70, .e4 = 2, .nch = 3, .ch = {0x18, 0x1F, 0x26}},
     {{S, 4, 0x10800000u}, {S + 0x71, 1, 3}, {0xC1BB8, 2, 0x18}, {0xC1BBA, 2, 0x1F}, {0xC1BBC, 2, 0x26}, {W - 8, 1, 0x80}, {W - 5, 1, 0x80}, {W - 2, 1, 0x80}, {S + 0x6C, 4, PS1(W + 2)}}, 0x82, 1, 1},
    {"left: h 4, sound 0x83, the shade reaches 0x90 and the step turns",
     {.flags = 0x01000000u, .b72 = 3, .b71 = 2, .hba = 0x80, .h86 = 7, .e0 = 0x8E, .e4 = 2, .nch = 3, .ch = {0x99, 0x2D, 0x18}},
     {FLAGS, {S + 0x71, 1, 1}, {S + 0x86, 2, 4}, {W - 8, 1, 0x50}, {W - 5, 1, 0x8E}, {W - 2, 1, 0x50}, {W - 4, 1, 0x2D}, {E0, 1, 0x90}, {E4, 1, 0xFE}}, 0x83, 1, 0},
    {"left at 0 (0x1000), a character missing from T: h 0x25 wraps to 0, the shade reaches 0x60 and turns",
     {.flags = 0x01000000u, .b72 = 2, .hba = 0x1000, .h86 = 3, .e0 = 0x62, .e4 = 0xFE, .nch = 2, .ch = {0x01, 0x18}},
     {FLAGS, {S + 0x86, 2, 0}, {W - 5, 1, 0x62}, {W - 2, 1, 0x50}, {W - 4, 1, 0x11}, {E0, 1, 0x60}, {E4, 1, 0x02}}, 0x83, 1, 0},
    {"up edge from 0x24: wraps to 0, hBC 0, sound 0x81",
     {.flags = 0x01000000u, .b72 = 1, .hba = 0x10, .hbc = 9, .h86 = 0x24, .e0 = 0x70, .e4 = 2, .nch = 1, .ch = {0x18}},
     {FLAGS, {S + 0xBC, 2, 0}, {S + 0x86, 2, 0}, {W - 2, 1, 0x70}, {W - 1, 1, 0x11}, {E0, 1, 0x72}}, 0x81, 1, 0},
    {"up held, hBC 12: hBC 13, no sound", IDLE1(.hb8 = 0x10, .hbc = 12, .h86 = 5),
     {FLAGS, {S + 0xBC, 2, 13}, {W - 2, 1, 0x70}, {W - 1, 1, 0x34}, {E0, 1, 0x72}}, 0, 0, 0},
    {"up held, hBC 13: hBC 12, h 6, sound 0x81", IDLE1(.hb8 = 0x10, .hbc = 13, .h86 = 5),
     {FLAGS, {S + 0xBC, 2, 12}, {S + 0x86, 2, 6}, {W - 2, 1, 0x70}, {W - 1, 1, 0x3B}, {E0, 1, 0x72}}, 0x81, 1, 0},
    {"down edge from 0: wraps to 0x24", IDLE1(.hba = 0x40, .h86 = 0, .hbc = 5),
     {FLAGS, {S + 0xBC, 2, 0}, {S + 0x86, 2, 0x24}, {W - 2, 1, 0x70}, {W - 1, 1, 0x0D}, {E0, 1, 0x72}}, 0x81, 1, 0},
    {"down held, hBC 0xFFFF (unsigned): hBC 12, h 9", IDLE1(.hb8 = 0x40, .hbc = 0xFFFF, .h86 = 10),
     {FLAGS, {S + 0xBC, 2, 12}, {S + 0x86, 2, 9}, {W - 2, 1, 0x70}, {W - 1, 1, 0x50}, {E0, 1, 0x72}}, 0x81, 1, 0},
    {"idle, h 0x30: wraps to 0", IDLE1(.h86 = 0x30),
     {FLAGS, {S + 0x86, 2, 0}, {W - 2, 1, 0x70}, {W - 1, 1, 0x11}, {E0, 1, 0x72}}, 0, 0, 0},
    {"the init (length 2 from W[1]), then idle",
     {.flags = 0, .len = 2, .b72 = 9, .b71 = 5, .b73 = 7, .h86 = 20, .hbc = 9, .e0 = 0x84, .e4 = 0xFE},
     {FLAGS, {S + 0xBC, 2, 0}, {S + 0x86, 2, 0}, {S + 0x73, 1, 0}, {S + 0x71, 1, 0}, {S + 0x72, 1, 2}, {W - 5, 1, 0x60}, {W - 4, 1, 0x11}, {W - 2, 1, 0x50}, {W - 1, 1, 0x11},
      {E0, 1, 0x62}, {E4, 1, 0x02}}, 0, 0, 0},
    {"the init (length 1), then right commits into record 0",
     {.flags = 0x20000000u, .len = 1, .hba = 0x20, .rec = 0, .b71 = 4, .b73 = 7, .h86 = 9, .hbc = 3, .e0 = 0x88, .e4 = 0xFE, .b72 = 5},
     {{S, 4, 0x30800000u}, {S + 0xBC, 2, 0}, {S + 0x86, 2, 0}, {S + 0x73, 1, 0}, {S + 0x71, 1, 1}, {S + 0x72, 1, 1}, {E0, 1, 0x60}, {E4, 1, 0x02}, {W - 1, 1, 0x11}, {W - 2, 1, 0x80},
      {0xC1B98, 2, 0x11}, {S + 0x6C, 4, PS1(W + 2)}}, 0x82, 1, 1},
    {"length 8, right past the end: the commit into record 14 runs past the 15 records (halfwords 6 and 7 at 0xC1C84 and 0xC1C86)",
     {.flags = 0x01000000u, .b72 = 8, .b71 = 7, .hba = 0x20, .rec = 14, .h86 = 4, .hbc = 3, .e0 = 0x70, .e4 = 2, .nch = 8, .ch = {0x11, 0x18, 0x1F, 0x26, 0x2D, 0x34, 0x3B, 0x42}},
     {{S, 4, 0x10800000u}, {S + 0x71, 1, 8}, {0xC1C78, 2, 0x11}, {0xC1C7A, 2, 0x18}, {0xC1C7C, 2, 0x1F}, {0xC1C7E, 2, 0x26}, {0xC1C80, 2, 0x2D}, {0xC1C82, 2, 0x34}, {0xC1C84, 2, 0x3B},
      {0xC1C86, 2, 0x42}, {W - 23, 1, 0x80}, {W - 20, 1, 0x80}, {W - 17, 1, 0x80}, {W - 14, 1, 0x80}, {W - 11, 1, 0x80}, {W - 8, 1, 0x80}, {W - 5, 1, 0x80}, {W - 2, 1, 0x80},
      {S + 0x6C, 4, PS1(W + 2)}}, 0x82, 1, 1},
    {"length 0x80 (negative): right commits nothing, ret 1",
     {.flags = 0x01000000u, .b72 = 0x80, .b71 = 0x10, .hba = 0x20, .e0 = 0x70, .e4 = 2},
     {{S, 4, 0x10800000u}, {S + 0x71, 1, 0x11}, {S + 0x6C, 4, PS1(W + 2)}}, 0x82, 1, 1},
    {"length 0, left at 0: the cell is W itself",
     {.flags = 0x01000000u, .b72 = 0, .hba = 0x80, .e0 = 0x70, .e4 = 2, .nch = 1, .ch = {0x26}},
     {FLAGS, {S + 0x86, 2, 3}, {W + 2, 1, 0x26}, {W + 1, 1, 0x70}, {E0, 1, 0x72}}, 0x83, 1, 0},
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
    ret_c = Moji_cmd_CE_name_entry(PS1_P(MojiSlot, PS1(c.idx * SLOTSZ + SLOT0)));
    snapmode = 0;
    ft_gen_hook = NULL;
    fm_save(&im_c);
    fm_copy(&im_want, &im_entry);
    for (k = 0; k < sizeof(r->st) / sizeof(r->st[0]) && r->st[k].size != 0; k++)
        memcpy(im_want.ram + r->st[k].off, &r->st[k].val, r->st[k].size);
    memset(&want, 0, sizeof(want));
    want.n = r->sounds;
    for (k = 0; k < r->sounds; k++) {
        want.a[k] = r->snd;
        want.b[k] = 1;
    }
    ok = !fm_cmp(r->name, "the C", &im_want, &im_c) && !fm_cmp(r->name, "the model", &im_want, &im_m);
    ok = ok && same_log(&lg, &want) && same_log(&log_m, &want) && entry_bad == 0 && ret_c == r->ret && ret_m == r->ret;
    if (!ok) {
        fx_fail++;
        fprintf(stderr, "Moji_cmd_CE_name_entry: row (%s) failed: ret C %d model %d want %d; sounds C %u model %u want %u; entry_bad %u\n", r->name, ret_c, ret_m, r->ret, lg.n, log_m.n, want.n,
                entry_bad);
    }
    FT_CHECK(ok);
    n_far_ok += (unsigned)fm_far_controls(&im_want, &im_c, &im_m, &n_far);
    return ok;
}

static u8 pick(const u8 *v, unsigned n) {
    return v[rng() % n];
}
static void gen_case(Case *c) {
    static const u8 hbcs_lo[] = {0, 12, 13, 0xFF};
    static const u16 hbas[] = {0x20, 0x4000, 0x80, 0x1000, 0x10, 0x40, 0, 0};
    static const u16 hb8s[] = {0x10, 0x40, 0, 0};
    static const u8 e4s[] = {2, 0xFE, 0};
    unsigned k, r;

    memset(c, 0, sizeof(*c));
    c->idx = rng() % 32;
    c->flags = rng() & ~0x01800000u;
    if (rng() % 4 != 0)
        c->flags |= 0x01000000u;
    if (rng() % 2)
        c->flags |= 0x00800000u;
    c->wadj = (s32)(rng() % 0x200) - 0x100;
    c->b72 = rng() % 5 != 0 ? (u8)(rng() % 13) : (u8)(0x80 | rng());
    c->len = rng() % 5 != 0 ? (u8)(rng() % 13) : (u8)(0x80 | rng());
    r = rng() % 5;
    c->b71 = r < 2 ? (u8)(c->b72 - 1) : r < 4 ? (u8)(rng() % ((c->b72 & 0x7F) + 1)) : (u8)rng();
    c->b73 = (u8)rng();
    r = rng() % 8;
    c->h86 = r < 5 ? (s16)(rng() % NT) : r == 5 ? (s16)-1 : r == 6 ? (s16)(0x24 + rng() % 2) : (s16)rng();
    c->hba = hbas[rng() % 8];
    if (c->hba == 0 && rng() % 2)
        c->hba = (u16)rng();
    c->hb8 = hb8s[rng() % 4];
    if (c->hb8 == 0 && rng() % 2)
        c->hb8 = (u16)rng();
    r = rng() % 5;
    c->hbc = r < 4 ? (hbcs_lo[r] == 0xFF ? 0xFFFF : hbcs_lo[r]) : (u16)(rng() % 16);
    if (rng() % 8 == 0)
        c->hbc = (u16)rng();
    c->e0 = (u8)(0x60 + 2 * (rng() % 25));
    c->e4 = pick(e4s, 3);
    if (c->e4 == 0)
        c->e4 = (u8)rng();
    c->rec = (u8)(rng() % 13);
    c->fill = rng() | 1;
    c->nch = (u8)(rng() % 14);
    for (k = 0; k < c->nch; k++)
        c->ch[k] = rng() % 6 != 0 ? (u8)(0x11 + 7 * (rng() % NT)) : (u8)rng();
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
    ret_c = Moji_cmd_CE_name_entry(PS1_P(MojiSlot, PS1(c.idx * SLOTSZ + SLOT0)));
    snapmode = 0;
    ft_gen_hook = NULL;
    fm_save(&im_c);
    n_entry_bad += entry_bad != 0;
    ok = fm_equal(&im_c, &im_m) && same_log(&lg, &log_m) && entry_bad == 0 && ret_c == ret_m;
    if (!ok) {
        fprintf(stderr, "Moji_cmd_CE_name_entry: random case %u (slot %u, flags 0x%08X, n 0x%02X, c 0x%02X, h %d, hBA 0x%04X, hB8 0x%04X, hBC 0x%04X) differs: ret C %d model %d, sounds C %u model %u\n",
                n_cases, c.idx, c.flags, c.b72, c.b71, c.h86, c.hba, c.hb8, c.hbc, ret_c, ret_m, lg.n, log_m.n);
        (void)fm_cmp("random case", "the C", &im_m, &im_c);
        n_bad++;
    }
    FT_CHECK(ok);
    for (f = 0; f < 12; f++)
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

void functest_Moji_cmd_CE_name_entry(void) {
    static const char *const stname[12] = {"init", "commit", "right", "left", "up edge", "repeat", "down", "wrap high", "wrap low", "turn", "miss", "hold"};
    unsigned i, nrows = sizeof(rows) / sizeof(rows[0]);
    int f;

    fm_save(&saved);
    fm_pattern();
    for (i = 0; i < NT; i++)
        ps1ram[TBL + i] = (u8)(0x11 + 7 * i);
    fm_save(&im_base);
    for (i = 0; i < nrows; i++)
        (void)row_run(&rows[i]);
    FT_CHECK(fx_fail == 0);
    FT_CHECK(n_far == 2 * nrows && n_far_ok == n_far);
    ch_seed(0x57FF8u);
    for (i = 0; i < 6000; i++)
        run_case();
    if (getenv("FT_COUNTS") != NULL) {
        for (i = 0; i < 12; i++)
            fprintf(stderr, "Moji_cmd_CE_name_entry: %s %u\n", stname[i], st[i]);
        fprintf(stderr, "Moji_cmd_CE_name_entry: %u checks at the call\n", n_entry_checks);
    }
    FT_CHECK(n_bad == 0 && n_entry_bad == 0);
    for (i = 0; i < 12; i++) {
        if (st[i] < 40)
            fprintf(stderr, "Moji_cmd_CE_name_entry: the path '%s' ran only %u times\n", stname[i], st[i]);
        FT_CHECK(st[i] >= 40);
    }
    FT_CHECK(n_far > 100 && n_far_ok == n_far);
    for (f = F_NONE + 1; f < F_NFLAW; f++) {
        if (rej[f] < 3)
            fprintf(stderr, "Moji_cmd_CE_name_entry: flawed model %d was rejected only %u times in %u runs\n", f, rej[f], flawruns[f]);
        FT_CHECK(rej[f] >= 3);
    }
    printf("Moji_cmd_CE_name_entry: %u rows + %u cases; %u far-store controls; flawed models rejected:", nrows, n_cases, n_far);
    for (f = F_NONE + 1; f < F_NFLAW; f++)
        printf(" %u/%u", rej[f], flawruns[f]);
    printf("\n");
    fm_load(&saved);
}
