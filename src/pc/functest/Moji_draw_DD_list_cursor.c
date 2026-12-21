/* DATA-OK: test fixtures, not game data. The hex literals are RAM addresses, flag bits and expected values derived by hand from the asm. */
/* Equivalence test of `Moji_draw_DD_list_cursor` (MATCHING since m7-retry44m) (src/main/collide_moji_hud.c, 996 bytes, the draw handler of opcode 0xDD: the answer-list cursor with list scrolling, START-CROSS, m7-userpath41). The
 * asm is Moji_draw_DD_list_cursor.s of the matching build's split. With s = the slot (an address in the Moji_work array Moji_work, 0xC4 bytes per slot), d = the word s+0x14 (the draw position, an address of
 * the five-byte record [code, up, down, left, right]; the byte d+5 is the colour), sh = the byte s+0x78, c = the byte s+0x71 (SIGNED when compared), n = the byte s+0x73 (signed in the first compare), G =
 * Moji_list_scroll (unsigned byte, the scroll offset), M = Moji_answer_marked_index, i = (s - Moji_work) / 0xC4 (the asm: the multiplication by 0x1A1F58D1 and an arithmetic shift of 2), bit = 0x20000 << (i & 31):
 *
 *   1. if M == (s8)n + G (M and G unsigned bytes, the sum an int) and Moji_frame_counter & 1: d[5] = 0x60, sh = 0x10; else d[5] = 0xED, sh = 0.
 *   2. if (s8)c != (s8)n or s.flags & 0xC00000: go to 6. Else Moji_choice_word &= ~bit; old = (s8)c; edge = the halfword s+0xBA, held = the word s+0xB8 (the halfwords +0xB8 and +0xBA).
 *   3. if edge & 0x4000: go to 5. If edge & 0x10: hBC = 0, c = d[1], go to U. If (held & 0x100010) == 0x10: if hBC < 13 (unsigned) then hBC = hBC + 1, go to 5; else hBC = 12, c = d[1], U: if old == (s8)c and G != 0:
 *      Moji_choice_word |= bit, sound(0x81, 1, 0), G = G - 2 (a byte); go to 5.
 *   4. The same for edge & 0x40 / (held & 0x400040) == 0x40 with d[2] and the label D: old == (s8)c and G < D_800989D4 (unsigned bytes): Moji_choice_word |= bit, sound, G = G + 2. Then edge & 0x80 /
 *      (held & 0x800080) == 0x80 with d[3] and edge & 0x20 / (held & 0x200020) == 0x20 with d[4]: only hBC and c (no scroll, no sound). The first applicable of the six tests is taken.
 *   5. d = the word s+0x14 again: d[5] = 0x60, sh = 0x30, the word s+0x74 = d + 5, s.flags |= 0x800000; if old != (s8)c: sound(0x81, 1, 0), then Moji_choice_word |= 0x20000 << (i & 31).
 *   6. sh = sh + 0x50, n = n + 1, the word s+0x14 = d + 5 (read again).
 *
 * Sound_queue_command (the sound call) is a recording double (wraps.c: ft_gen_hook, FTG_A008); it saves the whole RAM and scratchpad (model run) or compares with it (C run) so that a store on the wrong side of
 * the call is seen.
 *
 * Expectations: (1) the literal rows `rows` (complete expected images: the entry image plus exactly the row's stores, the sound log, the far-store controls); (2) `model()` against the C on seeded
 * cases (slots 0..31, all four directions, edges and holds, hBC around 13, scroll offsets at the ends, the signed bytes c and n); (3) the flawed models, each differing from the C on at least three runs. */
#include "chain.h"
#include "fullmem.h"

#include "memmap.h"
#include "mojislot.h"
#include "wraps.h"

_Static_assert(FT_SAME_TYPE(Moji_draw_DD_list_cursor, MojiDrawFn), "Moji_draw_DD_list_cursor vs MojiDrawFn");

#define SLOT0 0x000BB6B8u
#define SLOTSZ 0xC4u
#define B30 0x00098B30u
#define B51 0x00098851u
#define G9C 0x0009899Cu
#define L89D4 0x000989D4u
#define W960 0x00098960u
#define CMD 0x00140000u
#define PS1(off) ((u32)PS1_KSEG0_BASE | (off))

enum {
    F_NONE,
    F_NO_SCROLL_SUM, /* the mark compare without G */
    F_BIT0_IGNORED,  /* Moji_frame_counter not tested */
    F_COLOR_61,      /* the colour 0x61 */
    F_SHADE_20,      /* the marked shade 0x20 */
    F_C_UNSIGNED,    /* c compared as an unsigned byte */
    F_FLAGS_C0,      /* the flags mask 0x400000 */
    F_NO_CLEAR,      /* the window bit not cleared */
    F_BIT_NEXT,      /* the bit of the next slot */
    F_EDGE4000_OFF,  /* the 0x4000 test dropped */
    F_LIMIT_12,      /* hBC >= 12 repeats */
    F_HBC_KEPT,      /* hBC not cleared on an edge */
    F_UP_ALWAYS,     /* the up scroll without the old == c test */
    F_UP_ZERO,       /* the up scroll without G != 0 */
    F_DOWN_LE,       /* the down scroll while G <= D_800989D4 */
    F_DOWN_SIGNED,   /* the down compare signed */
    F_STEP1,         /* the scroll step 1 */
    F_B3_B4,         /* left reads d[4] */
    F_TAIL_SOUND,    /* the tail sound without old != c */
    F_TAIL_NOBIT,    /* the tail without the bit */
    F_W74_4,         /* the word +0x74 = d + 4 */
    F_NO_FLAG,       /* flags not set */
    F_END_40,        /* the end shade + 0x40 */
    F_NO_B73,        /* n not incremented */
    F_ADV4,          /* d + 4 at the end */
    F_OLD_UNSIGNED,  /* old taken as an unsigned byte */
    F_RIGHT_NOHOLD,  /* right: the held test dropped */
    F_NFLAW
};
static int flaw;
#define FL(n) (flaw == (n))

typedef struct {
    u32 idx;            /* the slot number */
    u32 flags;
    u8 c, n;            /* s+0x71, s+0x73 */
    u8 sh;
    u16 hbc, h8, hba;   /* s+0xBC, s+0xB8, s+0xBA */
    u8 cmd[6];          /* the record at CMD: [code, up, down, left, right, colour] */
    u8 g, m, lim;       /* Moji_list_scroll, Moji_answer_marked_index, D_800989D4 */
    u32 w960, b30;
} Case;

typedef struct {
    unsigned n;
    s32 a[4], b[4], c[4];
} Log;

static Log lg;
static Case cur;
static int snapmode; /* 0 none, 1 save the image at the call, 2 compare with it */
static unsigned entry_bad, n_entry_bad, n_entry_checks;
static FmImg im_base, im_entry, im_c, im_m, im_want, im_call, im_now, saved;
static unsigned fx_fail, rej[F_NFLAW], flawruns[F_NFLAW], n_far, n_far_ok, n_cases, n_bad;
static unsigned st_main, st_up, st_dn, st_up_scroll, st_dn_scroll, st_hold, st_hold_rep, st_tail_snd, st_mark;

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
            if (entry_bad == 0)
                (void)fm_cmp("Moji_draw_DD_list_cursor", "the image at the call", &im_call, &im_now);
            entry_bad++;
        }
    }
    return 0;
}

/* the slot's bit as the asm computes it: (s - base) * 0x1A1F58D1, the low word, an arithmetic shift of 2, then sllv (the count mod 32) */
static u32 slot_bit(u32 s) {
    s32 prod = (s32)((u32)(s - SLOT0) * 0x1A1F58D1u);
    u32 sh = (u32)(prod >> 2) & 31u;

    if (FL(F_BIT_NEXT))
        sh = (sh + 1) & 31u;
    return 0x20000u << sh;
}

/* the model: the asm in its order of access, on the RAM image */
static void model(void) {
    u32 s = cur.idx * SLOTSZ + SLOT0, d, bit, held, edge, step = FL(F_STEP1) ? 1 : 2;
    s32 old, c, n = (s8)ps1ram[s + 0x73];

    d = rd32(s + 0x14) & 0x1FFFFFu;
    if (((FL(F_NO_SCROLL_SUM) ? (s32)ps1ram[B51] == n : (s32)ps1ram[B51] == n + (s32)ps1ram[G9C])) && (FL(F_BIT0_IGNORED) || (rd32(W960) & 1))) {
        ps1ram[d + 5] = FL(F_COLOR_61) ? 0x61 : 0x60;
        ps1ram[s + 0x78] = FL(F_SHADE_20) ? 0x20 : 0x10;
    } else {
        ps1ram[d + 5] = 0xED;
        ps1ram[s + 0x78] = 0;
    }
    c = FL(F_C_UNSIGNED) ? (s32)ps1ram[s + 0x71] : (s32)(s8)ps1ram[s + 0x71];
    if (c != n || (rd32(s) & (FL(F_FLAGS_C0) ? 0x400000u : 0xC00000u)) != 0)
        goto end;
    bit = slot_bit(s);
    if (!FL(F_NO_CLEAR))
        w32(B30, rd32(B30) & ~bit);
    old = FL(F_OLD_UNSIGNED) ? (s32)ps1ram[s + 0x71] : (s32)(s8)ps1ram[s + 0x71];
    edge = rd16(s + 0xBA);
    held = rd32(s + 0xB8);
    if (!FL(F_EDGE4000_OFF) && (edge & 0x4000))
        goto tail;
    if (edge & 0x10) {
        if (!FL(F_HBC_KEPT))
            w16(s + 0xBC, 0);
        ps1ram[s + 0x71] = ps1ram[d + 1];
        goto up;
    }
    if ((held & 0x100010u) == 0x10) {
        if (rd16(s + 0xBC) < (FL(F_LIMIT_12) ? 12u : 13u)) {
            w16(s + 0xBC, rd16(s + 0xBC) + 1);
            goto tail;
        }
        w16(s + 0xBC, 12);
        ps1ram[s + 0x71] = ps1ram[d + 1];
    up:
        if ((FL(F_UP_ALWAYS) || old == (s32)(s8)ps1ram[s + 0x71]) && (FL(F_UP_ZERO) || ps1ram[G9C] != 0)) {
            w32(B30, rd32(B30) | bit);
            (void)hook(FTG_A008, 0x81, 1, 0);
            ps1ram[G9C] = (u8)(ps1ram[G9C] - step);
        }
        goto tail;
    }
    if (edge & 0x40) {
        if (!FL(F_HBC_KEPT))
            w16(s + 0xBC, 0);
        ps1ram[s + 0x71] = ps1ram[d + 2];
        goto down;
    }
    if ((held & 0x400040u) == 0x40) {
        if (rd16(s + 0xBC) < 13u) {
            w16(s + 0xBC, rd16(s + 0xBC) + 1);
            goto tail;
        }
        w16(s + 0xBC, 12);
        ps1ram[s + 0x71] = ps1ram[d + 2];
    down:
        if (old == (s32)(s8)ps1ram[s + 0x71] && (FL(F_DOWN_SIGNED) ? (s8)ps1ram[G9C] < (s8)ps1ram[L89D4] : FL(F_DOWN_LE) ? ps1ram[G9C] <= ps1ram[L89D4] : ps1ram[G9C] < ps1ram[L89D4])) {
            w32(B30, rd32(B30) | bit);
            (void)hook(FTG_A008, 0x81, 1, 0);
            ps1ram[G9C] = (u8)(ps1ram[G9C] + step);
        }
        goto tail;
    }
    if (edge & 0x80) {
        w16(s + 0xBC, 0);
        ps1ram[s + 0x71] = ps1ram[d + 3];
        goto tail;
    }
    if ((held & 0x800080u) == 0x80) {
        if (rd16(s + 0xBC) < 13u) {
            w16(s + 0xBC, rd16(s + 0xBC) + 1);
            goto tail;
        }
        w16(s + 0xBC, 12);
        ps1ram[s + 0x71] = ps1ram[d + 3];
        goto tail;
    }
    if (edge & 0x20) {
        w16(s + 0xBC, 0);
        ps1ram[s + 0x71] = ps1ram[d + (FL(F_B3_B4) ? 3 : 4)];
        goto tail;
    }
    if (FL(F_RIGHT_NOHOLD) || (held & 0x200020u) == 0x20) {
        if (rd16(s + 0xBC) < 13u) {
            w16(s + 0xBC, rd16(s + 0xBC) + 1);
            goto tail;
        }
        w16(s + 0xBC, 12);
        ps1ram[s + 0x71] = ps1ram[d + 4];
    }
tail:
    d = rd32(s + 0x14) & 0x1FFFFFu;
    ps1ram[d + 5] = 0x60;
    ps1ram[s + 0x78] = 0x30;
    w32(s + 0x74, PS1(d) + (FL(F_W74_4) ? 4 : 5));
    if (!FL(F_NO_FLAG))
        w32(s, rd32(s) | 0x800000u);
    if (FL(F_TAIL_SOUND) || old != (s32)(s8)ps1ram[s + 0x71]) {
        (void)hook(FTG_A008, 0x81, 1, 0);
        if (!FL(F_TAIL_NOBIT))
            w32(B30, rd32(B30) | slot_bit(s));
    }
end:
    d = rd32(s + 0x14) & 0x1FFFFFu;
    ps1ram[s + 0x78] = (u8)(ps1ram[s + 0x78] + (FL(F_END_40) ? 0x40 : 0x50));
    if (!FL(F_NO_B73))
        ps1ram[s + 0x73] = (u8)(ps1ram[s + 0x73] + 1);
    w32(s + 0x14, PS1(d) + (FL(F_ADV4) ? 4 : 5));
}

static void setup(const Case *c) {
    u32 s = c->idx * SLOTSZ + SLOT0;

    fm_load(&im_base);
    cur = *c;
    w32(s, c->flags);
    ps1ram[s + 0x71] = c->c;
    ps1ram[s + 0x73] = c->n;
    ps1ram[s + 0x78] = c->sh;
    w16(s + 0xBC, c->hbc);
    w16(s + 0xB8, c->h8);
    w16(s + 0xBA, c->hba);
    w32(s + 0x14, PS1(CMD));
    memcpy(ps1ram + CMD, c->cmd, 6);
    ps1ram[G9C] = c->g;
    ps1ram[B51] = c->m;
    ps1ram[L89D4] = c->lim;
    w32(W960, c->w960);
    w32(B30, c->b30);
}

static int same_log(const Log *a, const Log *b) {
    return memcmp(a, b, sizeof(Log)) == 0;
}

typedef struct {
    u32 off, size, val;
} Store;

typedef struct {
    const char *name;
    Case c;
    Store st[12];       /* the stores over the entry image, size 0 ends the list */
    unsigned sounds;    /* the sound calls */
} Row;

/* the entry image of a row: sh 0x11, the record [0, u1, u2, u3, u4, 0x33]; the parameters are what the row varies */
#define ROW(idx, flags, c, n, hbc, h8, hba, g, m, lim, w960, b30, u1, u2, u3, u4) \
    {idx, flags, c, n, 0x11, hbc, h8, hba, {0, u1, u2, u3, u4, 0x33}, g, m, lim, w960, b30}
/* the stores every pass through the tail makes: the colour 0x60, the shade 0x30 + 0x50, the count n + 1, the draw position and the word +0x74 at the record + 5, the flag 0x800000 */
#define TAIL(S, n1, fl) {CMD + 5, 1, 0x60}, {(S) + 0x78, 1, 0x80}, {(S) + 0x73, 1, n1}, {(S) + 0x14, 4, PS1(CMD + 5)}, {(S) + 0x74, 4, PS1(CMD + 5)}, {(S), 4, (fl) | 0x800000u}
#define S0 SLOT0
#define S1 (SLOT0 + SLOTSZ)
#define SND 0

static const Row rows[] = {
    {"nothing pressed: the tail, the window bit cleared", ROW(0, 0, 5, 5, 3, 0, 0, 4, 0, 20, 0, 0xFFFFFFFFu, 7, 8, 9, 10), {TAIL(S0, 6, 0), {B30, 4, 0xFFFDFFFFu}}, 0},
    {"edge up to a new cursor byte (7): the tail sound, the bit set again", ROW(0, 0, 5, 5, 3, 0, 0x10, 4, 0, 20, 0, 0xFFFFFFFFu, 7, 8, 9, 10), {TAIL(S0, 6, 0), {S0 + 0xBC, 2, 0}, {S0 + 0xBA, 2, 0x10}, {S0 + 0x71, 1, 7}}, 1},
    {"edge up, the cursor byte stays (5), G 4: scroll up, G 2, sound, bit", ROW(0, 0, 5, 5, 3, 0, 0x10, 4, 0, 20, 0, 0xFFFFFFFFu, 5, 8, 9, 10), {TAIL(S0, 6, 0), {S0 + 0xBC, 2, 0}, {S0 + 0xBA, 2, 0x10}, {G9C, 1, 2}}, 1},
    {"edge up, the cursor byte stays, G 0: no scroll, no sound, the bit stays cleared", ROW(0, 0, 5, 5, 3, 0, 0x10, 0, 0, 20, 0, 0xFFFFFFFFu, 5, 8, 9, 10), {TAIL(S0, 6, 0), {S0 + 0xBC, 2, 0}, {S0 + 0xBA, 2, 0x10}, {B30, 4, 0xFFFDFFFFu}}, 0},
    {"edge up, G 1: the byte wraps to 0xFF", ROW(0, 0, 5, 5, 3, 0, 0x10, 1, 0, 20, 0, 0xFFFFFFFFu, 5, 8, 9, 10), {TAIL(S0, 6, 0), {S0 + 0xBC, 2, 0}, {S0 + 0xBA, 2, 0x10}, {G9C, 1, 0xFF}}, 1},
    {"edge down, the byte stays (5), G 4 < 20: scroll down, G 6, sound, bit", ROW(0, 0, 5, 5, 3, 0, 0x40, 4, 0, 20, 0, 0xFFFFFFFFu, 7, 5, 9, 10), {TAIL(S0, 6, 0), {S0 + 0xBC, 2, 0}, {S0 + 0xBA, 2, 0x40}, {G9C, 1, 6}}, 1},
    {"edge down, G 20 = the limit: no scroll", ROW(0, 0, 5, 5, 3, 0, 0x40, 20, 0, 20, 0, 0xFFFFFFFFu, 7, 5, 9, 10), {TAIL(S0, 6, 0), {S0 + 0xBC, 2, 0}, {S0 + 0xBA, 2, 0x40}, {G9C, 1, 20}, {B30, 4, 0xFFFDFFFFu}}, 0},
    {"edge down, G 200 over the limit 20 (unsigned bytes): no scroll", ROW(0, 0, 5, 5, 3, 0, 0x40, 200, 0, 20, 0, 0xFFFFFFFFu, 7, 5, 9, 10), {TAIL(S0, 6, 0), {S0 + 0xBC, 2, 0}, {S0 + 0xBA, 2, 0x40}, {G9C, 1, 200}, {B30, 4, 0xFFFDFFFFu}}, 0},
    {"edge down, G 200 under the limit 250 (0x80 and up are not negative): scroll, G 202", ROW(0, 0, 5, 5, 3, 0, 0x40, 200, 0, 250, 0, 0xFFFFFFFFu, 7, 5, 9, 10), {TAIL(S0, 6, 0), {S0 + 0xBC, 2, 0}, {S0 + 0xBA, 2, 0x40}, {G9C, 1, 202}, {L89D4, 1, 250}}, 1},
    {"edge left to byte 9: the cursor, the tail sound", ROW(0, 0, 5, 5, 3, 0, 0x80, 4, 0, 20, 0, 0xFFFFFFFFu, 7, 8, 9, 10), {TAIL(S0, 6, 0), {S0 + 0xBC, 2, 0}, {S0 + 0xBA, 2, 0x80}, {S0 + 0x71, 1, 9}}, 1},
    {"edge right to byte 10", ROW(0, 0, 5, 5, 3, 0, 0x20, 4, 0, 20, 0, 0xFFFFFFFFu, 7, 8, 9, 10), {TAIL(S0, 6, 0), {S0 + 0xBC, 2, 0}, {S0 + 0xBA, 2, 0x20}, {S0 + 0x71, 1, 10}}, 1},
    {"held up, hBC 3 < 13: hBC 4, nothing else", ROW(0, 0, 5, 5, 3, 0x10, 0, 4, 0, 20, 0, 0xFFFFFFFFu, 7, 8, 9, 10), {TAIL(S0, 6, 0), {S0 + 0xBC, 2, 4}, {S0 + 0xB8, 2, 0x10}, {B30, 4, 0xFFFDFFFFu}}, 0},
    {"held up, hBC 13: hBC 12, the cursor to byte 7, the tail sound", ROW(0, 0, 5, 5, 13, 0x10, 0, 4, 0, 20, 0, 0xFFFFFFFFu, 7, 8, 9, 10), {TAIL(S0, 6, 0), {S0 + 0xBC, 2, 12}, {S0 + 0xB8, 2, 0x10}, {S0 + 0x71, 1, 7}}, 1},
    {"held up, hBC 0xFFFF (unsigned), the byte stays, G 6: scroll, G 4", ROW(0, 0, 5, 5, 0xFFFF, 0x10, 0, 6, 0, 20, 0, 0xFFFFFFFFu, 5, 8, 9, 10), {TAIL(S0, 6, 0), {S0 + 0xBC, 2, 12}, {S0 + 0xB8, 2, 0x10}, {G9C, 1, 4}}, 1},
    {"held down, hBC 12: hBC 13", ROW(0, 0, 5, 5, 12, 0x40, 0, 4, 0, 20, 0, 0xFFFFFFFFu, 7, 8, 9, 10), {TAIL(S0, 6, 0), {S0 + 0xBC, 2, 13}, {S0 + 0xB8, 2, 0x40}, {B30, 4, 0xFFFDFFFFu}}, 0},
    {"held down, hBC 13, the byte stays, G 4: scroll down, G 6", ROW(0, 0, 5, 5, 13, 0x40, 0, 4, 0, 20, 0, 0xFFFFFFFFu, 7, 5, 9, 10), {TAIL(S0, 6, 0), {S0 + 0xBC, 2, 12}, {S0 + 0xB8, 2, 0x40}, {G9C, 1, 6}}, 1},
    {"held left, hBC 14: hBC 12, the cursor to byte 9 (no scroll)", ROW(0, 0, 5, 5, 14, 0x80, 0, 4, 0, 20, 0, 0xFFFFFFFFu, 7, 8, 9, 10), {TAIL(S0, 6, 0), {S0 + 0xBC, 2, 12}, {S0 + 0xB8, 2, 0x80}, {S0 + 0x71, 1, 9}}, 1},
    {"held right, hBC 13: hBC 12, the cursor to byte 10", ROW(0, 0, 5, 5, 13, 0x20, 0, 4, 0, 20, 0, 0xFFFFFFFFu, 7, 8, 9, 10), {TAIL(S0, 6, 0), {S0 + 0xBC, 2, 12}, {S0 + 0xB8, 2, 0x20}, {S0 + 0x71, 1, 10}}, 1},
    {"held right, hBC 2: hBC 3", ROW(0, 0, 5, 5, 2, 0x20, 0, 4, 0, 20, 0, 0xFFFFFFFFu, 7, 8, 9, 10), {TAIL(S0, 6, 0), {S0 + 0xBC, 2, 3}, {S0 + 0xB8, 2, 0x20}, {B30, 4, 0xFFFDFFFFu}}, 0},
    {"edge up and bit 0x4000 set: no input at all", ROW(0, 0, 5, 5, 3, 0, 0x4010, 4, 0, 20, 0, 0xFFFFFFFFu, 7, 8, 9, 10), {TAIL(S0, 6, 0), {S0 + 0xBA, 2, 0x4010}, {B30, 4, 0xFFFDFFFFu}}, 0},
    {"slot 1, edge right to byte 10: the bit 0x40000", ROW(1, 0, 5, 5, 3, 0, 0x20, 4, 0, 20, 0, 0xFFFFFFFFu, 7, 8, 9, 10), {TAIL(S1, 6, 0), {S1 + 0xBC, 2, 0}, {S1 + 0xBA, 2, 0x20}, {S1 + 0x71, 1, 10}}, 1},
    {"slot 3, nothing: the bit 0x100000 cleared", ROW(3, 0, 5, 5, 3, 0, 0, 4, 0, 20, 0, 0xFFFFFFFFu, 7, 8, 9, 10), {TAIL(SLOT0 + 3 * SLOTSZ, 6, 0), {B30, 4, 0xFFEFFFFFu}}, 0},
    {"flags 0x400000: the window is busy, only the first part and the end", ROW(0, 0x400000, 5, 5, 3, 0, 0x10, 4, 0, 20, 0, 0xFFFFFFFFu, 7, 8, 9, 10), {{CMD + 5, 1, 0xED}, {S0 + 0x78, 1, 0x50}, {S0 + 0x73, 1, 6}, {S0 + 0x14, 4, PS1(CMD + 5)}}, 0},
    {"flags 0x800000: busy; marked (M = n + G = 9, bit 0 of Moji_frame_counter)", ROW(0, 0x800000, 5, 5, 3, 0, 0, 4, 9, 20, 1, 0xFFFFFFFFu, 7, 8, 9, 10), {{CMD + 5, 1, 0x60}, {S0 + 0x78, 1, 0x60}, {S0 + 0x73, 1, 6}, {S0 + 0x14, 4, PS1(CMD + 5)}}, 0},
    {"marked, but Moji_frame_counter bit 0 clear: unmarked", ROW(0, 0x800000, 5, 5, 3, 0, 0, 4, 9, 20, 2, 0xFFFFFFFFu, 7, 8, 9, 10), {{CMD + 5, 1, 0xED}, {S0 + 0x78, 1, 0x50}, {S0 + 0x73, 1, 6}, {S0 + 0x14, 4, PS1(CMD + 5)}}, 0},
    {"c != n: the cursor is another record's: only the first part and the end", ROW(0, 0, 6, 5, 3, 0, 0x10, 4, 0, 20, 0, 0xFFFFFFFFu, 7, 8, 9, 10), {{CMD + 5, 1, 0xED}, {S0 + 0x78, 1, 0x50}, {S0 + 0x73, 1, 6}, {S0 + 0x14, 4, PS1(CMD + 5)}}, 0},
    {"c = n = 0x80 (-128, signed): the main part; the count 0x81", ROW(0, 0, 0x80, 0x80, 3, 0, 0, 4, 0, 20, 0, 0xFFFFFFFFu, 7, 8, 9, 10), {TAIL(S0, 0x81, 0), {B30, 4, 0xFFFDFFFFu}}, 0},
    {"c = 0x80 moves to 0x7F-like byte 0x7F: the tail sound (signed compare of old and new)", ROW(0, 0, 0x80, 0x80, 3, 0, 0x10, 4, 0, 20, 0, 0xFFFFFFFFu, 0x7F, 8, 9, 10), {TAIL(S0, 0x81, 0), {S0 + 0xBC, 2, 0}, {S0 + 0xBA, 2, 0x10}, {S0 + 0x71, 1, 0x7F}}, 1},
    {"the count 0xFF wraps to 0 (c = n = -1)", ROW(0, 0, 0xFF, 0xFF, 3, 0, 0, 4, 0, 20, 0, 0xFFFFFFFFu, 7, 8, 9, 10), {TAIL(S0, 0, 0), {B30, 4, 0xFFFDFFFFu}}, 0},
    {"marked by a negative n: M = (s8)n + G = -1 + 4 = 3", ROW(0, 0, 0xFF, 0xFF, 3, 0, 0x4000, 4, 3, 20, 1, 0xFFFFFFFFu, 7, 8, 9, 10), {{CMD + 5, 1, 0x60}, {S0 + 0x78, 1, 0x30 + 0x50}, {S0 + 0x73, 1, 0}, {S0 + 0x14, 4, PS1(CMD + 5)}, {S0 + 0x74, 4, PS1(CMD + 5)}, {S0, 4, 0x800000}, {S0 + 0xBA, 2, 0x4000}, {B30, 4, 0xFFFDFFFFu}}, 0},
};

static int row_run(const Row *r, unsigned idx) {
    Case c = r->c;
    int ok;
    unsigned k;
    Log log_m;
    Log want;

    setup(&c);
    fm_save(&im_entry);
    memset(&lg, 0, sizeof(lg));
    entry_bad = 0;
    snapmode = 1;
    model();
    snapmode = 0;
    fm_save(&im_m);
    log_m = lg;
    fm_load(&im_entry);
    memset(&lg, 0, sizeof(lg));
    ft_gen_hook = hook;
    snapmode = 2;
    Moji_draw_DD_list_cursor(PS1_P(MojiSlot, PS1(c.idx * SLOTSZ + SLOT0)));
    snapmode = 0;
    ft_gen_hook = NULL;
    fm_save(&im_c);
    fm_copy(&im_want, &im_entry);
    for (k = 0; k < 12 && r->st[k].size != 0; k++)
        memcpy(im_want.ram + r->st[k].off, &r->st[k].val, r->st[k].size);
    memset(&want, 0, sizeof(want));
    want.n = r->sounds;
    for (k = 0; k < r->sounds; k++) {
        want.a[k] = 0x81;
        want.b[k] = 1;
    }
    ok = !fm_cmp(r->name, "the C", &im_want, &im_c) && !fm_cmp(r->name, "the model", &im_want, &im_m);
    ok = ok && same_log(&lg, &want) && same_log(&log_m, &want) && entry_bad == 0;
    if (!ok) {
        fx_fail++;
        fprintf(stderr, "Moji_draw_DD_list_cursor: row %u (%s) failed (sounds %u, expected %u)\n", idx + 1, r->name, lg.n, r->sounds);
    }
    FT_CHECK(ok);
    n_far_ok += (unsigned)fm_far_controls(&im_want, &im_c, &im_m, &n_far);
    return ok;
}

/* ---- the random cases ---- */
static void gen_case(Case *c) {
    u32 r;
    int dir;

    memset(c, 0, sizeof(*c));
    c->idx = rng() % 32;
    c->flags = rng();
    if (rng() % 4 != 0)
        c->flags &= ~0xC00000u;
    c->cmd[0] = (u8)rng();
    c->cmd[1] = (u8)rng();
    c->cmd[2] = (u8)rng();
    c->cmd[3] = (u8)rng();
    c->cmd[4] = (u8)rng();
    c->cmd[5] = (u8)rng();
    c->c = (u8)rng();
    c->n = rng() % 5 == 0 ? (u8)rng() : c->c; /* the main part mostly */
    if (rng() % 3 == 0)
        c->c = c->n = (rng() % 2) ? 0x80 : 0xFF;
    c->sh = (u8)rng();
    c->g = rng() % 5 == 0 ? (rng() % 2 ? 0 : 0xFF) : (u8)(rng() % 40);
    c->lim = rng() % 5 == 0 ? (u8)rng() : (u8)(rng() % 40);
    switch (rng() % 4) {
    case 0:
        c->lim = c->g; /* the limit reached */
        break;
    case 1:
        c->lim = (u8)(c->g + 1 + rng() % 20); /* room to scroll down */
        break;
    default:
        break;
    }
    if (rng() % 4 == 0) {
        /* around the signed boundary of the two bytes */
        c->g = (u8)(0x78 + rng() % 16);
        c->lim = (u8)(0x78 + rng() % 16);
    }
    c->m = rng() % 3 == 0 ? (u8)((s8)c->n + c->g) : (u8)rng();
    c->w960 = rng() % 2 ? rng() : rng() | 1;
    c->b30 = rng();
    r = rng() % 16;
    switch (r) {
    case 0:
        c->hbc = (u16)rng();
        break;
    case 1:
    case 2:
        c->hbc = 13;
        break;
    case 3:
    case 4:
        c->hbc = 12;
        break;
    case 5:
        c->hbc = 14;
        break;
    default:
        c->hbc = (u16)(rng() % 16);
        break;
    }
    dir = (int)(rng() % 6);
    c->hba = (u16)rng();
    c->h8 = (u16)rng();
    /* keep the input bits mostly clean: the chosen direction (edge or held) plus noise */
    c->hba &= (u16)((rng() % 3 == 0) ? 0xFFFF : 0x4000 * (rng() % 4 == 0));
    if (rng() % 2 == 0)
        c->h8 &= 0xFF00;
    {
        static const u16 bit[4] = {0x10, 0x40, 0x80, 0x20};

        if (dir < 4) {
            if (rng() % 2) {
                c->hba |= bit[dir]; /* an edge */
            } else {
                c->h8 |= bit[dir]; /* held */
                c->hba &= (u16)~bit[dir];
            }
        }
    }
    if (rng() % 8 == 0)
        c->hba &= (u16)~0x4000;
    /* the record's bytes: the chosen direction's (or a random one's) equal to the cursor byte most of the time (the cursor stays) */
    if (rng() % 3 != 0)
        c->cmd[1 + (dir < 4 ? dir : (int)(rng() % 4))] = c->c;
}

static void run_case(void) {
    Case c;
    Log log_m;
    int ok, f;
    u32 s;

    gen_case(&c);
    s = c.idx * SLOTSZ + SLOT0;
    setup(&c);
    fm_save(&im_entry);
    memset(&lg, 0, sizeof(lg));
    snapmode = 1;
    model();
    snapmode = 0;
    log_m = lg;
    fm_save(&im_m);
    fm_load(&im_entry);
    memset(&lg, 0, sizeof(lg));
    entry_bad = 0;
    ft_gen_hook = hook;
    snapmode = 2;
    Moji_draw_DD_list_cursor(PS1_P(MojiSlot, PS1(s)));
    snapmode = 0;
    ft_gen_hook = NULL;
    fm_save(&im_c);
    n_entry_bad += entry_bad != 0;
    ok = fm_equal(&im_c, &im_m) && same_log(&lg, &log_m) && entry_bad == 0;
    if (!ok) {
        fprintf(stderr, "Moji_draw_DD_list_cursor: random case %u (slot %u c 0x%X n 0x%X hBA 0x%X hB8 0x%X hBC %u): the C and the model differ (sounds %u/%u)\n", n_cases, c.idx, c.c, c.n, c.hba, c.h8, c.hbc, lg.n, log_m.n);
        (void)fm_cmp("random case", "the C", &im_m, &im_c);
        n_bad++;
    }
    FT_CHECK(ok);
    st_main += (s8)c.c == (s8)c.n && (c.flags & 0xC00000) == 0;
    st_up += (c.hba & 0x10) || (c.h8 & 0x10);
    st_dn += (c.hba & 0x40) || (c.h8 & 0x40);
    st_hold += (c.hbc >= 12);
    st_hold_rep += c.hbc >= 13;
    st_up_scroll += log_m.n && ps1ram[G9C] != c.g && (u8)(c.g - 2) == ps1ram[G9C];
    st_dn_scroll += log_m.n && ps1ram[G9C] != c.g && (u8)(c.g + 2) == ps1ram[G9C];
    st_tail_snd += log_m.n >= 1 && ps1ram[G9C] == c.g;
    st_mark += ps1ram[B51] == (u8)((s8)c.n + c.g);
    if (n_cases % 8 == 0) {
        fm_copy(&im_want, &im_m);
        n_far_ok += (unsigned)fm_far_controls(&im_want, &im_c, &im_m, &n_far);
    }
    for (f = F_NONE + 1; f < F_NFLAW; f++) {
        Log log_f;
        int diff;

        fm_load(&im_entry);
        memset(&lg, 0, sizeof(lg));
        flaw = f;
        snapmode = 0;
        model();
        flaw = F_NONE;
        log_f = lg;
        diff = !same_log(&log_f, &log_m) || memcmp(ps1ram, im_c.ram, 0x200000) != 0;
        flawruns[f]++;
        rej[f] += diff;
    }
    n_cases++;
}

void functest_Moji_draw_DD_list_cursor(void) {
    unsigned i, nrows = (unsigned)(sizeof(rows) / sizeof(rows[0]));
    int f;

    fm_save(&saved);
    fm_pattern();
    fm_save(&im_base);
    for (i = 0; i < nrows; i++)
        row_run(&rows[i], i);
    FT_CHECK(fx_fail == 0);
    FT_CHECK(n_far == 2 * nrows && n_far_ok == n_far);
    ch_seed(0x58F18u);
    for (i = 0; i < 6000; i++)
        run_case();
    if (getenv("FT_COUNTS") != NULL)
        fprintf(stderr, "80058F18 counts: cases %u main %u up %u down %u hbc>=12 %u hbc>=13 %u up-scroll %u down-scroll %u tail-sound %u marked %u entry checks %u\n", n_cases, st_main, st_up, st_dn, st_hold, st_hold_rep,
                st_up_scroll, st_dn_scroll, st_tail_snd, st_mark, n_entry_checks);
    FT_CHECK(n_bad == 0 && n_entry_bad == 0);
    FT_CHECK(st_main > 1500 && st_up_scroll > 100 && st_dn_scroll > 50 && st_tail_snd > 300 && st_mark > 300);
    FT_CHECK(n_far > 100 && n_far_ok == n_far);
    for (f = F_NONE + 1; f < F_NFLAW; f++) {
        if (rej[f] < 3)
            fprintf(stderr, "Moji_draw_DD_list_cursor: the flawed model %d was rejected only %u times in %u runs\n", f, rej[f], flawruns[f]);
        FT_CHECK(rej[f] >= 3);
    }
    printf("Moji_draw_DD_list_cursor: %u rows + %u cases; %u far-store controls; flawed models rejected:", nrows, n_cases, n_far);
    for (f = F_NONE + 1; f < F_NFLAW; f++)
        printf(" %u/%u", rej[f], flawruns[f]);
    printf("\n");
    fm_load(&saved);
}
