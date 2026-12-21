/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, table placements and expected values derived by hand from the asm. */
/* Equivalence test of the matching C (formerly FUNCTIONAL) `Moji_cmd_B8_answer_list_build` (src/main/collide_moji_hud.c, 928 bytes, a message window's list command: it collects into Moji_list_items the entries of list
 * Moji_list_index whose scene flags say so, then picks the window's next text by the count, a MojiCmdFn; m7-mainbig2). The asm is Moji_cmd_B8_answer_list_build.s of the matching build's split, in the
 * order of its accesses (b = the slot, MojiSlot of include/mojislot.h; L = the byte Moji_list_index, re-read at each use):
 *
 *   - the word Moji_list_count (the count) = 0; the byte Moji_list_scroll = the byte Moji_list_saved_scroll; first = the halfword Moji_list_first_flags[L]; seen = Sce_flag + (first >> 3), known = Sce_flag +
 *     ((s32)(first - 0x80) >> 3) (an arithmetic shift: a first below 0x80 points below Sce_flag), both once;
 *   - h = the signed halfword Player_life_max: >= 0xA0: D_8008FD82 = FE40[2], else FE40[3 - (0xA0 - h) / 16] (FE40 = the halfwords D_8008FE40); c = the byte Game_start_count_limit: >= 0x12:
 *     D_8008FD86 = FE40[0x11], else FE40[c];
 *   - for i = 0 while i < the byte Moji_list_lengths[L] (re-read each turn), mask = 0x80 >> (i & 7), Sce_flag_test(0x2EE) each turn:
 *       clear: (known[i>>3] | ~seen[i>>3]) & mask: L != 1 skips; L == 1: i == 3 appends unless h (read again) == 0xA0; i == 5 appends when 0 < c (read again) < 0x63; others skip;
 *              else appends;
 *       set:   known[i>>3] & seen[i>>3] & mask == 0 skips; L != 1 appends; L == 1: the byte i is stored at Moji_list_items[count], count + 1 stored, then the old count stored back when
 *              i < 0x20, 0x24 <= i < 0x38 or 0x4C <= i < 0x51;
 *       append = the byte i at Moji_list_items[count], count + 1 (the count read again). Moji_list_items + 0x80 is Sce_flag: a long list overwrites the flags it reads afterwards;
 *   - the count: 0: e = the byte +2 of the record at b+0x6C; 1..4 (unsigned): e = the byte (+0x6C - count)[7]; else +0x6C += 7, returns 1. e == 0xFF: +0x6C += 7; else the halfword
 *     +0xC2 = e, text = +0x44 != 0 ? +0x44 + the halfword at (+0x44 + 2e) : Moji_script_table[e], +0x48 = +0x6C = text, the bytes +0x3E, +0x3C, +0x72 = 0. Returns 1.
 *
 * Expectations: (1) the literal rows `ROWS`: the whole RAM and scratchpad after the call = the entry image plus the row's stores, and the return 1; (2) `model()`, the asm above over
 * an image of the whole RAM and scratchpad, against the C on seeded random cases (both flag states, lists 0..3 and others, counts 0, 1..4, 5 and up, 0xFF, w44 zero and not, the
 * edges of h and c, the revert ranges, long lists reaching Sce_flag); (3) the flawed models F_*, each differing from the literal image of at least one row. The flag test is the
 * real `Sce_flag_test`. Far stray-store controls of the whole-image comparison. */
#include "functest.h"
#include "fullmem.h"

#include "memmap.h"
#include "mojislot.h"
#include "ps1ptr.h"

/* the function is a handler of the message command table: the one handler type MojiCmdFn */
_Static_assert(FT_SAME_TYPE(Moji_cmd_B8_answer_list_build, MojiCmdFn), "Moji_cmd_B8_answer_list_build vs MojiCmdFn");

#define O_CNT 0x000989A8u   /* Moji_list_count, the count (word) */
#define O_X 0x0009899Cu     /* Moji_list_scroll */
#define O_XSRC 0x000988F4u  /* Moji_list_saved_scroll */
#define O_L 0x00098850u     /* Moji_list_index, the list */
#define O_FIRST 0x00097F64u /* Moji_list_first_flags[], halfwords */
#define O_LIM 0x00097F68u   /* Moji_list_lengths[], bytes (overlaps the halfwords from list 2 on) */
#define O_H 0x000B5260u     /* Player_life_max */
#define O_C 0x000C1B8Du     /* Game_start_count_limit */
#define O_FD82 0x0008FD82u
#define O_FD86 0x0008FD86u
#define O_FE40 0x0008FE40u
#define O_TEXT 0x0008CACCu  /* Moji_script_table[], words */
#define O_OUT 0x000BE2F8u   /* Moji_list_items[] */
#define O_SCE 0x000BE378u   /* Sce_flag */
#define FLAG_BYTE 0x5Du     /* flag 0x2EE: byte 0x5D, bit 0x02 */
#define ROW_SLOT 0x00130000u
#define ROW_REC 0x00140010u
#define ROW_TBL 0x00160000u
#define TBL_BASE 0x00150000u /* Moji_script_table[e] = PS1(TBL_BASE + e * 0x10) */
#define FE40_LO (-2060)

#define PS1(off) ((u32)PS1_KSEG0_BASE | (off))

static FmImg entry, want, got, model_img, tmp, orig;

static void wr16(u8 *img, u32 off, u16 v) {
    img[off] = (u8)v;
    img[off + 1] = (u8)(v >> 8);
}
static u16 rd16(const u8 *img, u32 off) {
    return (u16)(img[off] | ((u32)img[off + 1] << 8));
}
static void wr32(u8 *img, u32 off, u32 v) {
    wr16(img, off, (u16)v);
    wr16(img, off + 2, (u16)(v >> 16));
}
static u32 rd32(const u8 *img, u32 off) {
    return rd16(img, off) | ((u32)rd16(img, off + 2) << 16);
}
#define RAM(a) ((u32)(a) & 0x1FFFFFu)

enum {
    F_NONE,
    F_NO_ZERO,       /* the count is not zeroed first */
    F_NO_COPY_X,     /* Moji_list_scroll not copied */
    F_H_UNSIGNED,    /* h read as unsigned */
    F_H_GT,          /* h > 0xA0 instead of >= */
    F_H_IDX,         /* FE40[2 - n] */
    F_C_GT,          /* c > 0x12 instead of >= */
    F_KNOWN_SAME,    /* known = seen */
    F_KNOWN_U16,     /* (first - 0x80) as a halfword: no negative offset */
    F_FLAG_ONCE,     /* the flag 0x2EE read once before the loop */
    F_CLEAR_AND,     /* clear: known & ~seen */
    F_SET_OR,        /* set: known | seen */
    F_NO_I3,         /* no i == 3 exception */
    F_I3_NE,         /* i == 3 appends when h == 0xA0 */
    F_I5_64,         /* i == 5: c < 0x64 */
    F_I5_ZERO,       /* i == 5: c == 0 appends */
    F_REV_1F,        /* revert below 0x1F */
    F_REV_38,        /* revert 0x24..0x38 */
    F_REV_51,        /* revert 0x4C..0x51 */
    F_REV_NO_BYTE,   /* a reverted entry is not stored */
    F_REV_ANY_LIST,  /* the revert for every list */
    F_ENTRY_PLUS,    /* (+0x6C + count)[7] */
    F_ENTRY0_7,      /* count 0: byte +7 */
    F_CNT_LE5,       /* count 5 picks an entry */
    F_FF_STAY,       /* 0xFF does not advance */
    F_W44_ABS,       /* the table entry not added to +0x44 */
    F_NO_B72,        /* the byte +0x72 kept */
    F_NO_W48,        /* +0x48 kept */
    F_COUNT
};

/* the asm above over a whole-RAM image; returns the return value */
static s32 model(u8 *ram, int flaw) {
    u32 first, seen, known, cnt, v1, b = ROW_SLOT, w6C, tb, text;
    s32 h, i, n, idx;
    u8 c, k, s, e;
    int flag_once = 0, flag, list1;

    if (flaw != F_NO_ZERO) wr32(ram, O_CNT, 0);
    if (flaw != F_NO_COPY_X) ram[O_X] = ram[O_XSRC];
    first = rd16(ram, O_FIRST + 2 * ram[O_L]);
    seen = O_SCE + (first >> 3);
    known = O_SCE + (u32)((s32)(first - 0x80) >> 3);
    if (flaw == F_KNOWN_SAME) known = seen;
    if (flaw == F_KNOWN_U16) known = O_SCE + (((first - 0x80) & 0xFFFFu) >> 3);
    h = flaw == F_H_UNSIGNED ? (s32)rd16(ram, O_H) : (s16)rd16(ram, O_H);
    if (flaw == F_H_GT ? h > 0xA0 : h >= 0xA0) {
        idx = 2;
    } else {
        n = (0xA0 - h) / 16;
        idx = (flaw == F_H_IDX ? 2 : 3) - n;
    }
    wr16(ram, O_FD82, rd16(ram, RAM(O_FE40 + 2 * idx)));
    c = ram[O_C];
    wr16(ram, O_FD86, rd16(ram, O_FE40 + 2 * ((flaw == F_C_GT ? c > 0x12 : c >= 0x12) ? 0x11 : c)));
    flag_once = (ram[O_SCE + FLAG_BYTE] & 2) != 0;
    for (i = 0; i < ram[O_LIM + ram[O_L]]; i++) {
        u32 mask = 0x80u >> (i & 7);
        int app = 0;

        flag = flaw == F_FLAG_ONCE ? flag_once : (ram[O_SCE + FLAG_BYTE] & 2) != 0;
        k = ram[RAM(known + (i >> 3))];
        s = ram[RAM(seen + (i >> 3))];
        list1 = ram[O_L] == 1;
        if (!flag) {
            u32 t = flaw == F_CLEAR_AND ? (u32)(k & (u8)~s) : (u32)(k | (u8)~s);

            if ((t & mask) == 0) {
                app = 1;
            } else if (list1) {
                if (i == 3) {
                    app = flaw == F_NO_I3 ? 0 : ((s16)rd16(ram, O_H) == 0xA0) == (flaw == F_I3_NE);
                } else if (i == 5) {
                    u8 cc = ram[O_C];

                    app = (cc != 0 || flaw == F_I5_ZERO) && cc < (flaw == F_I5_64 ? 0x64 : 0x63);
                }
            }
        } else {
            u32 t = flaw == F_SET_OR ? (u32)(k | s) : (u32)(k & s);

            if ((t & mask) == 0) continue;
            if (list1 || flaw == F_REV_ANY_LIST) {
                int rev = i < (flaw == F_REV_1F ? 0x1F : 0x20) || (i >= 0x24 && i < (flaw == F_REV_38 ? 0x39 : 0x38)) ||
                          (i >= 0x4C && i < (flaw == F_REV_51 ? 0x52 : 0x51));

                cnt = rd32(ram, O_CNT);
                if (!(rev && flaw == F_REV_NO_BYTE)) ram[RAM(O_OUT + cnt)] = (u8)i;
                v1 = rd32(ram, O_CNT);
                wr32(ram, O_CNT, v1 + 1);
                if (rev) wr32(ram, O_CNT, v1);
                continue;
            }
            app = 1;
        }
        if (app) {
            cnt = rd32(ram, O_CNT);
            ram[RAM(O_OUT + cnt)] = (u8)i;
            wr32(ram, O_CNT, rd32(ram, O_CNT) + 1);
        }
    }
    cnt = rd32(ram, O_CNT);
    w6C = rd32(ram, b + 0x6C);
    if (cnt == 0) {
        e = ram[RAM(w6C + (flaw == F_ENTRY0_7 ? 7 : 2))];
    } else if (cnt < (flaw == F_CNT_LE5 ? 6u : 5u)) {
        e = ram[RAM(flaw == F_ENTRY_PLUS ? w6C + cnt + 7 : w6C - cnt + 7)];
    } else {
        wr32(ram, b + 0x6C, w6C + 7);
        return 1;
    }
    if (e == 0xFF) {
        if (flaw != F_FF_STAY) wr32(ram, b + 0x6C, w6C + 7);
        return 1;
    }
    wr16(ram, b + 0xC2, e);
    tb = rd32(ram, b + 0x44);
    if (tb != 0) text = (flaw == F_W44_ABS ? 0 : tb) + rd16(ram, RAM(tb + e * 2));
    else text = rd32(ram, O_TEXT + e * 4);
    if (flaw != F_NO_W48) wr32(ram, b + 0x48, text);
    wr32(ram, b + 0x6C, text);
    ram[b + 0x3E] = 0;
    ram[b + 0x3C] = 0;
    if (flaw != F_NO_B72) ram[b + 0x72] = 0;
    return 1;
}

/* a case's inputs */
typedef struct {
    u8 list, lim, f2ee, c;
    u16 first; /* written at Moji_list_first_flags[list] before the limit (list 2 and 3 overlap the limits) */
    s16 h;
    u8 fill_s, fill_k; /* the 32 flag bytes from seen and from known (known first) */
    u8 ov[6][3];       /* overrides {byte index + 1 (0 = none), seen byte, known byte} */
    u32 w44;
    u8 rec[8];
} In;

#define REC0 {0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37}
#define REC_FF {0x30, 0x31, 0xFF, 0x33, 0x34, 0x35, 0x36, 0x37}

static void make_entry(const In *in) {
    u32 seen = O_SCE + (in->first >> 3), known = O_SCE + (u32)((s32)(in->first - 0x80) >> 3);
    s32 k;
    int j;

    fm_pattern();
    wr32(ps1ram, O_CNT, 2);
    ps1ram[O_X] = 0xC3;
    ps1ram[O_XSRC] = 0x5A;
    ps1ram[O_L] = in->list;
    for (k = FE40_LO; k <= 0x11; k++)
        wr16(ps1ram, RAM(O_FE40 + 2 * k), (u16)(0x4000 + k));
    for (k = 0; k < 256; k++) {
        wr32(ps1ram, O_TEXT + 4 * k, PS1(TBL_BASE + 0x10 * k));
        wr16(ps1ram, ROW_TBL + 2 * k, (u16)(0x200 + 4 * k));
    }
    wr16(ps1ram, O_FIRST + 2 * in->list, in->first);
    ps1ram[O_LIM + in->list] = in->lim;
    wr16(ps1ram, O_H, (u16)in->h);
    ps1ram[O_C] = in->c;
    for (j = 0; j < 32; j++)
        ps1ram[RAM(known + j)] = in->fill_k;
    for (j = 0; j < 32; j++)
        ps1ram[RAM(seen + j)] = in->fill_s;
    for (j = 0; j < 6; j++)
        if (in->ov[j][0] != 0) {
            ps1ram[RAM(known + in->ov[j][0] - 1)] = in->ov[j][2];
            ps1ram[RAM(seen + in->ov[j][0] - 1)] = in->ov[j][1];
        }
    ps1ram[O_SCE + FLAG_BYTE] = in->f2ee ? 0x02 : 0xFD;
    wr32(ps1ram, ROW_SLOT + 0x44, in->w44);
    wr32(ps1ram, ROW_SLOT + 0x6C, PS1(ROW_REC));
    wr32(ps1ram, ROW_SLOT + 0x48, 0x12345678u);
    wr16(ps1ram, ROW_SLOT + 0xC2, 0xBEEF);
    ps1ram[ROW_SLOT + 0x3C] = 0x11;
    ps1ram[ROW_SLOT + 0x3E] = 0x22;
    ps1ram[ROW_SLOT + 0x72] = 0x33;
    memcpy(ps1ram + ROW_REC, in->rec, 8);
    fm_save(&entry);
}

enum { OUT_ADV, OUT_TEXT };

typedef struct {
    In in;
    s16 i82;  /* the FE40 index stored to D_8008FD82 */
    u8 i86;   /* ... to D_8008FD86 */
    u8 cnt;   /* the final count */
    u8 nb;    /* the bytes stored from Moji_list_items */
    u8 bytes[16];
    u8 run_to; /* nonzero: the bytes 0..run_to stored instead */
    u8 out, ent;
} Row;

#define TBL PS1(ROW_TBL)
/* flags: S = 0x2EE set, C = clear. The default first 0x200: seen = Sce_flag + 0x40, known = Sce_flag + 0x30 */
static const Row ROWS[] = {
    /* S, list 0: known & seen = C0, 03 -> 0, 1, 14, 15; count 4: e = rec[3]; h 0xA0 -> FE40[2]; c 0x12 -> FE40[0x11] */
    {{0, 16, 1, 0x12, 0x200, 0xA0, 0, 0, {{1, 0xF0, 0xCC}, {2, 0x0F, 0x33}}, 0, REC0}, 2, 0x11, 4, 4, {0, 1, 14, 15}, 0, OUT_TEXT, 0x33},
    /* C, list 0: (known | ~seen) = 0F, 00 -> 0..3, 8..15: 12 -> +7; h 0x9F -> FE40[3]; c 0x11 -> FE40[0x11] */
    {{0, 16, 0, 0x11, 0x200, 0x9F, 0, 0, {{1, 0xF0, 0x0C}, {2, 0xFF, 0x00}}, 0, REC0}, 3, 0x11, 12, 12, {0, 1, 2, 3, 8, 9, 10, 11, 12, 13, 14, 15}, 0, OUT_ADV, 0},
    /* C, list 1, nothing clear: i 3 (h 0x90 != 0xA0) and 5 (c 0x62) -> 3, 5; count 2: e = rec[5], table +0x44; h 0x90 -> FE40[2] */
    {{1, 8, 0, 0x62, 0x200, 0x90, 0, 0, {{0}}, TBL, REC0}, 2, 0x11, 2, 2, {3, 5}, 0, OUT_TEXT, 0x35},
    /* C, list 1: h 0xA0 skips 3, c 0x63 skips 5: count 0: e = rec[2] = 0xFF -> +7 */
    {{1, 8, 0, 0x63, 0x200, 0xA0, 0, 0, {{0}}, 0, REC_FF}, 2, 0x11, 0, 0, {0}, 0, OUT_ADV, 0},
    /* C, list 1: h 0x80 -> FE40[1], appends 3; c 0 skips 5 -> FE40[0]; count 1: e = rec[6] */
    {{1, 8, 0, 0x00, 0x200, 0x80, 0, 0, {{0}}, 0, REC0}, 1, 0x00, 1, 1, {3}, 0, OUT_TEXT, 0x36},
    /* no turn; h -0x60 -> FE40[3 - 16]; c 5 -> FE40[5]; count 0: e = rec[2] */
    {{0, 0, 0, 0x05, 0x200, -0x60, 0, 0, {{0}}, TBL, REC0}, -13, 0x05, 0, 0, {0}, 0, OUT_TEXT, 0x32},
    /* S, list 1: the revert edges 1F r, 20, 23, 24 r, 37 r, 38, 4B, 4C r, 50 r, 51: count 5 -> +7 */
    {{1, 0x52, 1, 0x12, 0x200, 0xA0, 0, 0, {{4, 0x01, 0x01}, {5, 0x98, 0x98}, {7, 0x01, 0x01}, {8, 0x80, 0x80}, {10, 0x18, 0x18}, {11, 0xC0, 0xC0}}, 0, REC0},
     2, 0x11, 5, 5, {0x20, 0x23, 0x38, 0x4B, 0x51}, 0, OUT_ADV, 0},
    /* S, list 1: 21, then 25 reverted (its byte stays): count 1: e = rec[6] */
    {{1, 0x26, 1, 0x12, 0x200, 0xA0, 0, 0, {{5, 0x44, 0x44}}, 0, REC0}, 2, 0x11, 1, 2, {0x21, 0x25}, 0, OUT_TEXT, 0x36},
    /* S, list 0, first 0x1000, every flag: appends i until 0xDD lands on the flag byte (Sce_flag + 0x5D, bit 0x02 clear): then clear, list 0 skips; count 0xDE */
    {{0, 0xF0, 1, 0x12, 0x1000, 0xA0, 0xFF, 0xFF, {{0}}, 0, REC0}, 2, 0x11, 0xDE, 0, {0}, 0xDD, OUT_ADV, 0},
    /* S, list 0, first 0x40: known = Sce_flag - 8 (in Moji_list_items): A5, 5A -> 0, 2, 5, 7, 9, 11, 12, 14: 8 -> +7 */
    {{0, 16, 1, 0x12, 0x40, 0xA0, 0, 0, {{1, 0xFF, 0xA5}, {2, 0xFF, 0x5A}}, 0, REC0}, 2, 0x11, 8, 8, {0, 2, 5, 7, 9, 11, 12, 14}, 0, OUT_ADV, 0},
    /* C, list 3: first = the halfword at D_80097F6A = 0x0300 (its high byte is the limit 3): seen E0 -> 0..2; count 3: e = rec[4] */
    {{3, 3, 0, 0x12, 0x300, 0xA0, 0, 0, {{1, 0xE0, 0x00}}, 0, REC0}, 2, 0x11, 3, 3, {0, 1, 2}, 0, OUT_TEXT, 0x34},
};
#define NROWS ((int)(sizeof(ROWS) / sizeof(ROWS[0])))

/* the literal image of a row: the entry plus the row's stores */
static void row_image(const Row *r, FmImg *out) {
    u32 b = ROW_SLOT, text;
    int k;

    fm_copy(out, &entry);
    wr32(out->ram, O_CNT, r->cnt);
    out->ram[O_X] = 0x5A;
    wr16(out->ram, O_FD82, (u16)(0x4000 + r->i82));
    wr16(out->ram, O_FD86, (u16)(0x4000 + r->i86));
    for (k = 0; k < r->nb; k++)
        out->ram[O_OUT + k] = r->bytes[k];
    for (k = 0; r->run_to != 0 && k <= r->run_to; k++)
        out->ram[O_OUT + k] = (u8)k;
    if (r->out == OUT_ADV) {
        wr32(out->ram, b + 0x6C, PS1(ROW_REC) + 7);
        return;
    }
    text = r->in.w44 != 0 ? r->in.w44 + 0x200 + 4 * r->ent : PS1(TBL_BASE + 0x10 * r->ent);
    wr16(out->ram, b + 0xC2, r->ent);
    wr32(out->ram, b + 0x48, text);
    wr32(out->ram, b + 0x6C, text);
    out->ram[b + 0x3E] = 0;
    out->ram[b + 0x3C] = 0;
    out->ram[b + 0x72] = 0;
}

static unsigned n_far_run, n_far_rejected, n_cases;

static s32 run_c(void) {
    s32 ret;

    fm_load(&entry);
    ret = Moji_cmd_B8_answer_list_build(PS1_P(MojiSlot, PS1(ROW_SLOT)));
    fm_save(&got);
    return ret;
}

/* one case: the C against the model's image */
static void run_case(const char *what) {
    s32 mret, cret;

    fm_copy(&want, &entry);
    mret = model(want.ram, F_NONE);
    cret = run_c();
    FT_CHECK(mret == 1 && cret == 1);
    FT_CHECK(fm_cmp(what, "the C", &want, &got) == 0);
    fm_copy(&model_img, &want);
    n_far_rejected += (unsigned)fm_far_controls(&want, &got, &model_img, &n_far_run);
    n_cases++;
    fm_load(&entry);
}

static u32 rng;
static u32 rnd(void) {
    rng ^= rng << 13;
    rng ^= rng >> 17;
    rng ^= rng << 5;
    return rng;
}
static u32 pick(const u32 *v, int n) {
    return v[rnd() % (u32)n];
}

void functest_Moji_cmd_B8_answer_list_build(void) {
    FmImg *saved = &orig;
    int r, flaw, t, j;
    int rejected[F_COUNT] = {0};

    fm_save(saved);

    for (r = 0; r < NROWS; r++) {
        static FmImg lit;

        make_entry(&ROWS[r].in);
        row_image(&ROWS[r], &lit);
        fm_copy(&want, &entry);
        FT_CHECK(model(want.ram, F_NONE) == 1);
        if (fm_cmp("row vs model", "the model", &lit, &want) != 0) fprintf(stderr, "Moji_cmd_B8_answer_list_build: row %d (model)\n", r);
        FT_CHECK(fm_equal(&lit, &want));
        FT_CHECK(run_c() == 1);
        if (fm_cmp("row", "the C", &lit, &got) != 0) fprintf(stderr, "Moji_cmd_B8_answer_list_build: row %d (C)\n", r);
        FT_CHECK(fm_equal(&lit, &got));
        for (flaw = 1; flaw < F_COUNT; flaw++) {
            fm_copy(&tmp, &entry);
            model(tmp.ram, flaw);
            if (!fm_equal(&tmp, &lit)) rejected[flaw] = 1;
        }
    }
    for (flaw = 1; flaw < F_COUNT; flaw++) {
        if (!rejected[flaw]) fprintf(stderr, "Moji_cmd_B8_answer_list_build: flawed model %d is not rejected by the rows\n", flaw);
        FT_CHECK(rejected[flaw]);
    }

    /* random cases */
    rng = 0x56D10u;
    for (t = 0; t < 1500; t++) {
        static const u32 LISTS[] = {0, 1, 1, 1, 2, 3, 0x40, 0xFF};
        static const u32 HS[] = {0xA0, 0x9F, 0x90, 0x8F, 0x80, 0x7FFF, 0, 0xFFFF, 0x8000, 0xA1, 0x20};
        static const u32 CS[] = {0, 1, 0x11, 0x12, 0x62, 0x63, 0xFF, 0x30};
        static const u32 FILLS[] = {0x00, 0xFF, 0xAA, 0x55};
        In in;

        memset(&in, 0, sizeof(in));
        in.list = (u8)pick(LISTS, 8);
        in.f2ee = rnd() & 1;
        in.h = (s16)(rnd() & 3 ? pick(HS, 11) : rnd());
        in.c = (u8)(rnd() & 3 ? pick(CS, 8) : rnd());
        switch (rnd() % 4) {
        case 0: /* short */
            in.lim = (u8)(rnd() % 12);
            break;
        case 1: /* the revert ranges */
            in.lim = (u8)(0x18 + rnd() % 0x40);
            break;
        default: /* anything, long lists included */
            in.lim = (u8)rnd();
            break;
        }
        switch (rnd() % 4) {
        case 0:
            in.first = (u16)(rnd() & 0x7F); /* known below Sce_flag */
            break;
        case 1:
            in.first = (u16)(0x80 + (rnd() & 0x3FF)); /* seen and known in the overwritten flags */
            break;
        default:
            in.first = (u16)rnd();
            break;
        }
        in.fill_s = (u8)(rnd() & 1 ? pick(FILLS, 4) : rnd());
        in.fill_k = (u8)(rnd() & 1 ? pick(FILLS, 4) : rnd());
        for (j = 0; j < 6; j++)
            if (rnd() & 1) {
                in.ov[j][0] = (u8)(1 + rnd() % 32);
                in.ov[j][1] = (u8)rnd();
                in.ov[j][2] = (u8)rnd();
            }
        in.w44 = rnd() & 1 ? 0 : TBL;
        for (j = 0; j < 8; j++)
            in.rec[j] = (u8)(rnd() % 5 == 0 ? 0xFF : rnd());
        make_entry(&in);
        run_case("random");
    }

    /* change-then-restore controls: with list 0, flag set and one entry (i 0), flipping the flag byte's bit 0x02 or the seen byte's bit 0x80 changes the image, flipping
     * another bit of the flag byte does not */
    for (j = 0; j < 8; j++) {
        static const In BASE = {0, 1, 1, 0x12, 0x200, 0xA0, 0, 0, {{1, 0x80, 0x80}}, 0, REC0};
        FmImg a;

        make_entry(&BASE);
        run_c();
        fm_copy(&a, &got);
        fm_load(&entry);
        ps1ram[O_SCE + FLAG_BYTE] ^= (u8)(1u << j);
        fm_save(&entry);
        run_c();
        ps1ram[O_SCE + FLAG_BYTE] ^= (u8)(1u << j); /* restore and compare the rest */
        fm_save(&got);
        FT_CHECK(fm_equal(&a, &got) == (j != 1));
    }
    fm_load(&entry);

    FT_CHECK(n_far_run == 2u * n_cases);
    FT_CHECK(n_far_rejected == n_far_run);
    fm_load(saved);
}
