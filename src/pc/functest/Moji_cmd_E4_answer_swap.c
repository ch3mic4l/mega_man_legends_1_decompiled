/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, table placements and expected values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `Moji_cmd_E4_answer_swap` (src/main/collide_moji_hud.c, 636 bytes, a message window's two-way answer command with a swap of two list entries, a MojiCmdFn, m7-userpath58). The asm is
 * Moji_cmd_E4_answer_swap.s of the matching build's split, in the order of its accesses (b = the slot, MojiSlot of include/mojislot.h):
 *
 *   - if the flag 0x1000000 of the word +0 is clear: the word +0 = (it | 0x1000000) & 0xFFFF7FFF, the halfword +4 = 5, the byte +0x71 = the byte +0x79;
 *   - the word +0 &= 0xFFBFFFFF; L0 = Moji_scenario_short_list (3 bytes), L4 = Moji_scenario_list (32 bytes); the pad word Moji_choice_word = L0[(s8)Moji_slot1_cursor_index] (the byte of slot 1's +0x71) and then
 *     that | L4[Moji_list_scroll + (s8)Moji_slot2_cursor_index] << 8 (the byte of slot 2's +0x71); the halfword +4 (signed): if > 0 it becomes itself - 1 and the call returns 0;
 *   - else Screen_fx_stop(0), Screen_fx_stop(1), THEN the word +0xB8 is read:
 *       & 0x10080000 (the halfword +0xBA & 0x1008): Sound_queue_command(0x83, 1, 0) and the common tail;
 *       else if the halfword +0xBA & 0x4000: Sound_queue_command(0x82, 1, 0), THEN the signed byte +0x71 and Moji_list_scroll are read: e = &L4[(s8)(+0x71) + Moji_list_scroll]; old = *e;
 *       *e = L0[Start_choice_index]; L0[Start_choice_index] = old; Buster_levels_rebuild() (no argument), then the common tail;
 *       else, x = Moji_list_scroll, y = D_800989D4 (bytes, unsigned compares): x != 0 and x < y: Screen_fx_start(0, 0x20018), Screen_fx_start(1, 0x20019); x != 0 otherwise: Screen_fx_start(0, 0x20018);
 *       x == 0 and 0 < y: Screen_fx_start(0, 0x20019); the call returns 0;
 *   - the common tail: text = the word +0x44 (read after the sound), the byte +0x79 = the byte +0x71 (read now), the word +0 &= 0xFEFFFFFF, D_80098A58 &= 0xFFFD7FFF, p = the word +0x6C,
 *     b4 = p[4], b3 = p[3] (bytes), the halfword +0xC2 = b4, Moji_start_slot_message(p[1], text, p[2]), Moji_start_slot_message(b3, text, b4) (b3, b4 and text kept over the first call); returns 0.
 *
 * The calls are **recording doubles** (wraps.c: the generic hook ft_gen_hook with the kinds FTG_63F28, FTG_A008, FTG_61320, FTG_SCRFX, FTG_5382C): each logs (kind, a, b, c), takes a snapshot of the whole RAM and scratchpad
 * (model run) or compares with it (C run), so a store before a call or a different argument is seen, and **changes what the asm reads afterwards** when the case says so (`scr`): the slot's +0x44, +0x71, +0xB8, +0xBA, the
 * bytes Moji_list_scroll, D_800989D4, Start_choice_index and the command's bytes 3 and 4 get new values after every call (a C that read one of them too early, or again after a call the asm does not, differs).
 *
 * Expectations: (1) the literal rows `rows`: the whole RAM and scratchpad after the call = the entry image plus the row's stores, the call log literal, the return value 0, and the far-store controls rejected;
 * (2) `model()` against the C on seeded random cases (every branch; the counter negative, zero and positive; the signed bytes; the unsigned limits above 0x7F): images, call logs, return values and the images at each call equal;
 * (3) the flawed models F_* (each reads or tests the way a careless reading of the asm would), each differing from the C on at least three runs. */
#include "chain.h"
#include "fullmem.h"

#include "memmap.h"
#include "mojislot.h"
#include "wraps.h"

/* the function is a handler of the message command table: the one handler type MojiCmdFn */
_Static_assert(FT_SAME_TYPE(Moji_cmd_E4_answer_swap, MojiCmdFn), "Moji_cmd_E4_answer_swap vs MojiCmdFn");

#define O_L0 0x000B5600u    /* Moji_scenario_short_list */
#define O_L4 0x000B5604u    /* Moji_scenario_list */
#define O_S1B71 0x000BB7EDu /* Moji_slot1_cursor_index: slot 1's +0x71 */
#define O_S2B71 0x000BB8B1u /* Moji_slot2_cursor_index: slot 2's +0x71 */
#define O_X 0x0009899Cu     /* Moji_list_scroll */
#define O_Y 0x000989D4u     /* D_800989D4 */
#define O_K 0x00098B2Du     /* Start_choice_index */
#define O_PAD 0x00098B30u   /* Moji_choice_word */
#define O_A58 0x00098A58u   /* D_80098A58 */
#define ROW_SLOT 0x00130000u
#define ROW_CMD 0x00140000u

#define PS1(off) ((u32)PS1_KSEG0_BASE | (off))

enum {
    F_NONE,
    F_NO_INIT,        /* the first-call set-up is skipped */
    F_INIT_KEEP8000,  /* the first call keeps flag 0x8000 */
    F_INIT_NO_B71,    /* the first call does not copy +0x79 to +0x71 */
    F_FLAG40_KEEP,    /* flag 0x400000 kept */
    F_L0_UNSIGNED,    /* the index byte of L0 unsigned */
    F_L4_UNSIGNED,    /* the signed byte added to Moji_list_scroll unsigned */
    F_LOW_SIGNED,     /* the L0 byte sign-extended into the pad word */
    F_NO_HI,          /* the pad word without the L4 byte */
    F_HI_SHIFT16,     /* the L4 byte shifted by 16 */
    F_CNT_UNSIGNED,   /* the counter tested as unsigned halfword (== 0) */
    F_CNT_LT,         /* counter < 0 instead of <= 0 */
    F_NO_DEC,         /* the counter is not decremented */
    F_DEC2,           /* the counter is decremented by 2 */
    F_PAD_EARLY,      /* the pad words read before the two calls */
    F_PAD_B8_HALF,    /* the 0x1008 test on +0xB8 instead of +0xBA */
    F_PAD_MASK_1000,  /* only bit 0x1000 */
    F_SND_83_82,      /* the first pad branch sounds 0x82 */
    F_B4000_ON_B8,    /* 0x4000 tested on +0xB8 */
    F_SWAP_NONE,      /* no swap (the sound and the routine stay) */
    F_SWAP_B71_EARLY, /* +0x71 for the swap index read before the sound */
    F_SWAP_B71_UNS,   /* +0x71 for the swap index unsigned */
    F_SWAP_X_EARLY,   /* Moji_list_scroll for the swap index read before the sound */
    F_SWAP_K_EARLY,   /* Start_choice_index read before the sound */
    F_SWAP_REV,       /* the entries swapped the wrong way (both get the same) */
    F_NO_61320,       /* the routine after the swap is not called */
    F_TEXT_EARLY,     /* +0x44 read before the calls */
    F_B79_NONE,       /* +0x79 not stored */
    F_B79_EARLY,      /* +0x79 gets +0x71 as read before the sound */
    F_TAIL_NO_1M,     /* flag 0x1000000 kept */
    F_A58_28000,      /* D_80098A58 also loses 0x20000 only (mask 0xFFFDFFFF) */
    F_C2_NONE,        /* +0xC2 not stored */
    F_C2_SIGNED,      /* +0xC2 stores the sign-extended b4 */
    F_C2_B3,          /* +0xC2 stores b3 */
    F_CALL1_B3B4,     /* the first text call gets b3 and b4 */
    F_NUM_SIGNED,     /* the slot number p[1] as a signed byte */
    F_REREAD_B3B4,    /* b3 and b4 read again after the first text call */
    F_REREAD_TEXT,    /* +0x44 read again after the first text call */
    F_ONE_TEXT,       /* only the first text call */
    F_RET1,           /* returns 1 */
    F_FX_X_LE,        /* x <= y */
    F_FX_SIGNED,      /* x and y compared as signed bytes */
    F_FX_NO_BOTH,     /* x != 0 and x < y: only the second effect */
    F_FX_ARG1,        /* the second effect with slot 0 */
    F_FX_ZERO_ARG1,   /* x == 0: slot 1 */
    F_FX_ZERO_NONE,   /* x == 0: no effect */
    F_FX_X_NZ_NONE,   /* x != 0, x >= y: no effect */
    F_FX_PRESET,      /* the first effect 0x20019 */
    F_CALLS_SWAPPED,  /* Screen_fx_stop(1) first */
    F_NFLAW
};
static int flaw;
#define FL(n) (flaw == (n))

#define MAXC 8
typedef struct {
    unsigned n;
    int kind[MAXC];
    s32 a[MAXC];
    u32 b[MAXC];
    s32 c[MAXC];
    s32 ret;
} Log;

typedef struct {
    u32 slot, cmd;  /* RAM offsets (cmd = the command's address: [code, p1, p2, p3, p4]) */
    u32 flags;      /* +0 */
    u32 cnt;        /* +4 (a halfword) */
    u32 b71, b79;   /* the bytes */
    u32 w44;        /* the data word */
    u32 hb8, hba;   /* the pad halfwords */
    u32 cb[5];      /* the command bytes */
    u32 s1, s2;     /* Moji_slot1_cursor_index, Moji_slot2_cursor_index */
    u32 x, y, k;    /* Moji_list_scroll, D_800989D4, Start_choice_index */
    u32 a58;        /* D_80098A58 */
    u32 sw0, sw4;   /* L0[(s8)s1] and L4[x + (s8)s2], the bytes of the pad word */
    int scr;        /* the hook changes what the asm reads afterwards */
    u32 sd;         /* the scramble's seed */
} Case;

static Log lg;
static Case cur;
static unsigned path;
static int snapmode; /* 0 none, 1 save the image at each call, 2 compare with it */
static unsigned entry_bad, n_entry_checks;
static FmImg im_base, im_entry, im_c, im_m, im_want, im_now, saved;
static FmImg im_at[MAXC];
static unsigned fx_fail, rej[F_NFLAW], flawruns[F_NFLAW], n_far, n_far_ok, n_cases, n_bad;
static unsigned st_path[8], st_neg_cnt, st_scr, st_hi_xy;

enum { P_COUNT = 1, P_SND83 = 2, P_SWAP = 4, P_FX2 = 8, P_FX1 = 16, P_FX0 = 32, P_NONE = 64, P_INIT = 128 };

static u32 rd32(u32 off) {
    u32 v;

    memcpy(&v, ps1ram + off, 4);
    return v;
}
static u32 rd16(u32 off) {
    u16 v;

    memcpy(&v, ps1ram + off, 2);
    return v;
}
static void w32(u32 off, u32 v) {
    memcpy(ps1ram + off, &v, 4);
}
static void w16(u32 off, u32 v) {
    u16 h = (u16)v;

    memcpy(ps1ram + off, &h, 2);
}

static u32 hsh(u32 sd, u32 n, u32 k) {
    u32 x = sd ^ (n * 0x9E3779B1u) ^ (k * 0x85EBCA77u);

    x ^= x >> 15;
    x *= 0x2C1B3C6Du;
    x ^= x >> 12;
    x *= 0x297A2D39u;
    x ^= x >> 15;
    return x;
}
/* a pad halfword of one of the classes: no button, 0x1000, 0x0008, 0x4000 alone, random */
static u32 hba_class(u32 r) {
    u32 v = (r >> 8) & 0xFFFFu;

    switch (r % 8) {
    case 0:
    case 1:
    case 2:
        return v & ~0x5008u;
    case 3:
        return v | 0x1000u;
    case 4:
        return v | 0x0008u;
    case 5:
    case 6:
        return (v | 0x4000u) & ~0x1008u;
    default:
        return v;
    }
}

/* the hook's change of what the asm reads afterwards (the same in the model and the C run) */
static void scramble(unsigned n) {
    u32 s = cur.slot, sd = cur.sd;

    if (!cur.scr)
        return;
    w32(s + 0x44, PS1(hsh(sd, n, 0) & 0x1FFFFCu));
    ps1ram[s + 0x71] = (u8)hsh(sd, n, 1);
    w16(s + 0xB8, hsh(sd, n, 2));
    w16(s + 0xBA, hba_class(hsh(sd, n, 3)));
    ps1ram[O_X] = hsh(sd, n, 4) % 4 == 0 ? 0 : (u8)(hsh(sd, n, 4) >> 8);
    ps1ram[O_Y] = (u8)hsh(sd, n, 5);
    ps1ram[O_K] = (u8)hsh(sd, n, 6);
    ps1ram[cur.cmd + 3] = (u8)hsh(sd, n, 7);
    ps1ram[cur.cmd + 4] = (u8)hsh(sd, n, 8);
}

static long long hook(int kind, long long a, long long b, long long c) {
    unsigned n = lg.n;

    if (n < MAXC) {
        lg.kind[n] = kind;
        lg.a[n] = (s32)a;
        lg.b[n] = (u32)b;
        lg.c[n] = (s32)c;
        if (snapmode == 1) {
            fm_save(&im_at[n]);
        } else if (snapmode == 2) {
            fm_save(&im_now);
            n_entry_checks++;
            if (!fm_equal(&im_now, &im_at[n])) {
                if (entry_bad == 0)
                    (void)fm_cmp("Moji_cmd_E4_answer_swap", "the image at a call", &im_at[n], &im_now);
                entry_bad++;
            }
        }
    }
    lg.n++;
    scramble(n);
    return 0;
}

/* the common tail of the two button branches (the values the flawed models read early are passed in) */
static void tail(u32 s, u32 e_w44, u32 e_b71) {
    u32 text, pos, b3, b4, n1, n2;

    text = FL(F_TEXT_EARLY) ? e_w44 : rd32(s + 0x44);
    if (!FL(F_B79_NONE))
        ps1ram[s + 0x79] = FL(F_B79_EARLY) ? (u8)e_b71 : ps1ram[s + 0x71];
    w32(s, rd32(s) & (FL(F_TAIL_NO_1M) ? ~0u : 0xFEFFFFFFu));
    w32(O_A58, rd32(O_A58) & (FL(F_A58_28000) ? 0xFFFDFFFFu : 0xFFFD7FFFu));
    pos = rd32(s + 0x6C) & 0x1FFFFFu;
    b4 = ps1ram[pos + 4];
    b3 = ps1ram[pos + 3];
    if (!FL(F_C2_NONE))
        w16(s + 0xC2, FL(F_C2_SIGNED) ? (u32)(s32)(s8)b4 : FL(F_C2_B3) ? b3 : b4);
    n1 = ps1ram[pos + 1];
    n2 = ps1ram[pos + 2];
    if (FL(F_NUM_SIGNED))
        n1 = (u32)(s32)(s8)n1;
    if (FL(F_CALL1_B3B4))
        (void)hook(FTG_5382C, (s32)b3, text, (s32)b4);
    else
        (void)hook(FTG_5382C, (s32)n1, text, (s32)n2);
    if (FL(F_REREAD_B3B4)) {
        b3 = ps1ram[pos + 3];
        b4 = ps1ram[pos + 4];
    }
    if (FL(F_REREAD_TEXT))
        text = rd32(s + 0x44);
    if (!FL(F_ONE_TEXT))
        (void)hook(FTG_5382C, (s32)b3, text, (s32)b4);
}

/* the model: the asm in its order of access, on the RAM image; returns the call's return value */
static s32 model(void) {
    u32 s = cur.slot, flags, l0, idx2, low, hi, e_pad, e_hba, e_b71, e_x, e_k, e_w44;
    s32 cnt;
    int out;

    path = 0;
    e_pad = rd32(s + 0xB8);
    e_hba = rd16(s + 0xBA);
    e_b71 = ps1ram[s + 0x71];
    e_x = ps1ram[O_X];
    e_k = ps1ram[O_K];
    e_w44 = rd32(s + 0x44);
    flags = rd32(s);
    if (!FL(F_NO_INIT) && !(flags & 0x1000000)) {
        path |= P_INIT;
        flags = (flags | 0x1000000) & (FL(F_INIT_KEEP8000) ? ~0u : 0xFFFF7FFFu);
        w32(s, flags);
        w16(s + 4, 5);
        if (!FL(F_INIT_NO_B71))
            ps1ram[s + 0x71] = ps1ram[s + 0x79];
    }
    w32(s, rd32(s) & (FL(F_FLAG40_KEEP) ? ~0u : 0xFFBFFFFFu));
    l0 = FL(F_L0_UNSIGNED) ? (u32)ps1ram[O_S1B71] : (u32)(s32)(s8)ps1ram[O_S1B71];
    idx2 = ps1ram[O_X] + (FL(F_L4_UNSIGNED) ? (u32)ps1ram[O_S2B71] : (u32)(s32)(s8)ps1ram[O_S2B71]);
    low = FL(F_LOW_SIGNED) ? (u32)(s32)(s8)ps1ram[O_L0 + l0] : (u32)ps1ram[O_L0 + l0];
    w32(O_PAD, low);
    hi = ps1ram[O_L4 + idx2];
    w32(O_PAD, FL(F_NO_HI) ? low : low | (hi << (FL(F_HI_SHIFT16) ? 16 : 8)));
    cnt = (s16)rd16(s + 4);
    out = FL(F_CNT_UNSIGNED) ? (u16)cnt == 0 : FL(F_CNT_LT) ? cnt < 0 : cnt <= 0;
    if (!out) {
        path |= P_COUNT;
        w16(s + 4, (u32)(cnt - (FL(F_NO_DEC) ? 0 : FL(F_DEC2) ? 2 : 1)));
        return FL(F_RET1) ? 1 : 0;
    }
    if (FL(F_CALLS_SWAPPED)) {
        (void)hook(FTG_63F28, 1, 0, 0);
        (void)hook(FTG_63F28, 0, 0, 0);
    } else {
        (void)hook(FTG_63F28, 0, 0, 0);
        (void)hook(FTG_63F28, 1, 0, 0);
    }
    {
        u32 padw = FL(F_PAD_EARLY) ? e_pad : rd32(s + 0xB8);
        u32 hba = FL(F_PAD_EARLY) ? e_hba : rd16(s + 0xBA);
        int snd = FL(F_PAD_B8_HALF) ? (padw & 0x1008u) != 0 : FL(F_PAD_MASK_1000) ? (padw & 0x10000000u) != 0 : (padw & 0x10080000u) != 0;
        int swp = FL(F_B4000_ON_B8) ? (rd16(s + 0xB8) & 0x4000u) != 0 : (hba & 0x4000u) != 0;

        if (snd) {
            path |= P_SND83;
            (void)hook(FTG_A008, FL(F_SND_83_82) ? 0x82 : 0x83, 1, 0);
            tail(s, e_w44, e_b71);
        } else if (swp) {
            u32 bb, xx, k, ent, old;

            path |= P_SWAP;
            (void)hook(FTG_A008, 0x82, 1, 0);
            bb = FL(F_SWAP_B71_EARLY) ? (u32)(s32)(s8)e_b71 : FL(F_SWAP_B71_UNS) ? (u32)ps1ram[s + 0x71] : (u32)(s32)(s8)ps1ram[s + 0x71];
            xx = FL(F_SWAP_X_EARLY) ? e_x : ps1ram[O_X];
            k = FL(F_SWAP_K_EARLY) ? e_k : ps1ram[O_K];
            ent = O_L4 + bb + xx;
            if (!FL(F_SWAP_NONE)) {
                old = ps1ram[ent];
                ps1ram[ent] = ps1ram[O_L0 + k];
                ps1ram[O_L0 + k] = FL(F_SWAP_REV) ? ps1ram[ent] : (u8)old;
            }
            if (!FL(F_NO_61320))
                (void)hook(FTG_61320, 0, 0, 0);
            tail(s, e_w44, e_b71);
        } else {
            u32 x = ps1ram[O_X], y = ps1ram[O_Y];
            int lt = FL(F_FX_SIGNED) ? (s8)x < (s8)y : FL(F_FX_X_LE) ? x <= y : x < y;

            if (x != 0 && lt) {
                path |= P_FX2;
                if (!FL(F_FX_NO_BOTH))
                    (void)hook(FTG_SCRFX, 0, FL(F_FX_PRESET) ? 0x20019 : 0x20018, 0);
                (void)hook(FTG_SCRFX, FL(F_FX_ARG1) ? 0 : 1, 0x20019, 0);
            } else if (x != 0) {
                path |= P_FX1;
                if (!FL(F_FX_X_NZ_NONE))
                    (void)hook(FTG_SCRFX, 0, FL(F_FX_PRESET) ? 0x20019 : 0x20018, 0);
            } else if (0 < (FL(F_FX_SIGNED) ? (s32)(s8)y : (s32)y)) {
                path |= P_FX0;
                if (!FL(F_FX_ZERO_NONE))
                    (void)hook(FTG_SCRFX, FL(F_FX_ZERO_ARG1) ? 1 : 0, 0x20019, 0);
            } else {
                path |= P_NONE;
            }
        }
    }
    return FL(F_RET1) ? 1 : 0;
}

static int zone_ok(u32 off, u32 len) {
    static const u32 z[][2] = {{0x98800u, 0x98C00u}, {0xB5400u, 0xB5900u}, {0xBB600u, 0xBBB00u}};
    unsigned i;

    for (i = 0; i < 3; i++)
        if (off < z[i][1] && off + len > z[i][0])
            return 0;
    return 1;
}

static void setup(const Case *c) {
    unsigned i;

    fm_load(&im_base);
    cur = *c;
    w32(c->slot, c->flags);
    w16(c->slot + 4, c->cnt);
    ps1ram[c->slot + 0x71] = (u8)c->b71;
    ps1ram[c->slot + 0x79] = (u8)c->b79;
    w32(c->slot + 0x44, c->w44);
    w32(c->slot + 0x6C, PS1(c->cmd));
    w16(c->slot + 0xB8, c->hb8);
    w16(c->slot + 0xBA, c->hba);
    for (i = 0; i < 5; i++)
        ps1ram[c->cmd + i] = (u8)c->cb[i];
    ps1ram[O_S1B71] = (u8)c->s1;
    ps1ram[O_S2B71] = (u8)c->s2;
    ps1ram[O_X] = (u8)c->x;
    ps1ram[O_Y] = (u8)c->y;
    ps1ram[O_K] = (u8)c->k;
    w32(O_A58, c->a58);
    ps1ram[O_L0 + (u32)(s32)(s8)c->s1] = (u8)c->sw0;
    ps1ram[O_L4 + c->x + (u32)(s32)(s8)c->s2] = (u8)c->sw4;
}

static int same_log(const Log *a, const Log *b) {
    return memcmp(a, b, sizeof(Log)) == 0;
}

typedef struct {
    u32 off, size, val;
} St;

typedef struct {
    const char *name;
    Case c;
    Log want;
    St pre[3]; /* stores in the entry image (size 0 ends the list) */
    St st[8];  /* the stores on top of the entry image (size 0 ends the list) */
} Row;

#define TXT PS1(0x00101234u)
#define PAD0705 {O_PAD, 4, 0x0705u}
/* a Case of the rows: slot ROW_SLOT, command ROW_CMD [0xE4, p1, p2, p3, p4], L0[(s8)s1] = 5, L4[x + (s8)s2] = 7, so the pad word is 0x0705 */
#define RC(fl, cnt_, b71_, b79_, hb8_, hba_, p1, p2, p3, p4, s1_, s2_, x_, y_, k_, a58_) \
    {ROW_SLOT, ROW_CMD, fl, cnt_, b71_, b79_, TXT, hb8_, hba_, {0xE4, p1, p2, p3, p4}, s1_, s2_, x_, y_, k_, a58_, 0x05, 0x07, 0, 0}

static const Row rows[] = {
    {"counter 3: counts down; flag 0x400000 cleared; pad word 0x0705",
     RC(0x01400000u, 3, 9, 8, 0xFFFF, 0x4000, 1, 2, 3, 4, 2, 0xFE, 3, 5, 1, 0xFFFFFFFFu),
     {0, {0}, {0}, {0}, {0}, 0},
     {{0, 0, 0}},
     {{ROW_SLOT, 4, 0x01000000u}, {ROW_SLOT + 4, 2, 2}, PAD0705}},
    {"first call (flag 0x1000000 clear): set-up, then the counter 5 counts down to 4",
     RC(0x00408000u, 9, 0x11, 0x2A, 0xFFFF, 0x4000, 1, 2, 3, 4, 2, 0xFE, 3, 5, 1, 0xFFFFFFFFu),
     {0, {0}, {0}, {0}, {0}, 0},
     {{0, 0, 0}},
     {{ROW_SLOT, 4, 0x01000000u}, {ROW_SLOT + 4, 2, 4}, {ROW_SLOT + 0x71, 1, 0x2A}, PAD0705}},
    {"counter -1 is not above 0: the calls run (no button, x = 0, y = 0: no effect)",
     RC(0x01400000u, 0xFFFF, 9, 8, 0xFFFF, 0, 1, 2, 3, 4, 2, 1, 0, 0, 1, 0xFFFFFFFFu),
     {2, {FTG_63F28, FTG_63F28}, {0, 1}, {0, 0}, {0}, 0},
     {{0, 0, 0}},
     {{ROW_SLOT, 4, 0x01000000u}, PAD0705}},
    {"counter 0, button 0x0008: sound 0x83, two texts, the tail's stores",
     RC(0x01400000u, 0, 9, 8, 0xFFFF, 0x0008, 1, 2, 3, 4, 2, 0xFE, 3, 5, 1, 0xFFFFFFFFu),
     {5, {FTG_63F28, FTG_63F28, FTG_A008, FTG_5382C, FTG_5382C}, {0, 1, 0x83, 1, 3}, {0, 0, 1, TXT, TXT}, {0, 0, 0, 2, 4}, 0},
     {{0, 0, 0}},
     {{ROW_SLOT, 4, 0}, {ROW_SLOT + 0x79, 1, 9}, {O_A58, 4, 0xFFFD7FFFu}, {ROW_SLOT + 0xC2, 2, 4}, PAD0705}},
    {"counter 0, button 0x1000: sound 0x83, the bytes above 0x7F are unsigned",
     RC(0x01400000u, 0, 0x33, 8, 0x0000, 0x1000, 0xF0, 2, 0xE0, 0xD1, 2, 0xFE, 3, 5, 1, 0xFFFFFFFFu),
     {5, {FTG_63F28, FTG_63F28, FTG_A008, FTG_5382C, FTG_5382C}, {0, 1, 0x83, 0xF0, 0xE0}, {0, 0, 1, TXT, TXT}, {0, 0, 0, 2, 0xD1}, 0},
     {{0, 0, 0}},
     {{ROW_SLOT, 4, 0}, {ROW_SLOT + 0x79, 1, 0x33}, {O_A58, 4, 0xFFFD7FFFu}, {ROW_SLOT + 0xC2, 2, 0xD1}, PAD0705}},
    {"counter 0, button 0x4000: sound 0x82, the entries L4[0] and L0[1] swapped, the routine, two texts",
     RC(0x01400000u, 0, 0xFD, 8, 0, 0x4000, 1, 2, 3, 4, 2, 0xFE, 3, 5, 1, 0xFFFFFFFFu),
     {6, {FTG_63F28, FTG_63F28, FTG_A008, FTG_61320, FTG_5382C, FTG_5382C}, {0, 1, 0x82, 0, 1, 3}, {0, 0, 1, 0, TXT, TXT}, {0, 0, 0, 0, 2, 4}, 0},
     {{O_L4, 1, 0xAA}, {O_L0 + 1, 1, 0xBB}, {0, 0, 0}},
     {{ROW_SLOT, 4, 0}, {ROW_SLOT + 0x79, 1, 0xFD}, {O_A58, 4, 0xFFFD7FFFu}, {ROW_SLOT + 0xC2, 2, 4}, PAD0705, {O_L4, 1, 0xBB}, {O_L0 + 1, 1, 0xAA}}},
    {"no button, x = 2 below y = 5: both screen effects",
     RC(0x01400000u, 0, 9, 8, 0xFFFF, 0, 1, 2, 3, 4, 2, 0xFF, 2, 5, 1, 0xFFFFFFFFu),
     {4, {FTG_63F28, FTG_63F28, FTG_SCRFX, FTG_SCRFX}, {0, 1, 0, 1}, {0, 0, 0x20018, 0x20019}, {0}, 0},
     {{0, 0, 0}},
     {{ROW_SLOT, 4, 0x01000000u}, PAD0705}},
    {"no button, x = 5 not below y = 5: the first effect only",
     RC(0x01400000u, 0, 9, 8, 0xFFFF, 0, 1, 2, 3, 4, 2, 0xFC, 5, 5, 1, 0xFFFFFFFFu),
     {3, {FTG_63F28, FTG_63F28, FTG_SCRFX}, {0, 1, 0}, {0, 0, 0x20018}, {0}, 0},
     {{0, 0, 0}},
     {{ROW_SLOT, 4, 0x01000000u}, PAD0705}},
    {"no button, x = 0xF0 above y = 0x10 (unsigned): the first effect only",
     RC(0x01400000u, 0, 9, 8, 0xFFFF, 0, 1, 2, 3, 4, 2, 0x7F, 0xF0, 0x10, 1, 0xFFFFFFFFu),
     {3, {FTG_63F28, FTG_63F28, FTG_SCRFX}, {0, 1, 0}, {0, 0, 0x20018}, {0}, 0},
     {{0, 0, 0}},
     {{ROW_SLOT, 4, 0x01000000u}, PAD0705}},
    {"no button, x = 0xF0 below y = 0xF8: both screen effects",
     RC(0x01400000u, 0, 9, 8, 0xFFFF, 0, 1, 2, 3, 4, 2, 0x7F, 0xF0, 0xF8, 1, 0xFFFFFFFFu),
     {4, {FTG_63F28, FTG_63F28, FTG_SCRFX, FTG_SCRFX}, {0, 1, 0, 1}, {0, 0, 0x20018, 0x20019}, {0}, 0},
     {{0, 0, 0}},
     {{ROW_SLOT, 4, 0x01000000u}, PAD0705}},
    {"no button, x = 0, y = 1: slot 0 with 0x20019",
     RC(0x01400000u, 0, 9, 8, 0xFFFF, 0, 1, 2, 3, 4, 2, 1, 0, 1, 1, 0xFFFFFFFFu),
     {3, {FTG_63F28, FTG_63F28, FTG_SCRFX}, {0, 1, 0}, {0, 0, 0x20019}, {0}, 0},
     {{0, 0, 0}},
     {{ROW_SLOT, 4, 0x01000000u}, PAD0705}},
    {"no button, x = 0, y = 0xF0 (unsigned, above 0): slot 0 with 0x20019",
     RC(0x01400000u, 0, 9, 8, 0xFFFF, 0, 1, 2, 3, 4, 2, 1, 0, 0xF0, 1, 0xFFFFFFFFu),
     {3, {FTG_63F28, FTG_63F28, FTG_SCRFX}, {0, 1, 0}, {0, 0, 0x20019}, {0}, 0},
     {{0, 0, 0}},
     {{ROW_SLOT, 4, 0x01000000u}, PAD0705}},
    {"no button, x = 0, y = 0: no effect",
     RC(0x01400000u, 0, 9, 8, 0xFFFF, 0, 1, 2, 3, 4, 2, 1, 0, 0, 1, 0xFFFFFFFFu),
     {2, {FTG_63F28, FTG_63F28}, {0, 1}, {0, 0}, {0}, 0},
     {{0, 0, 0}},
     {{ROW_SLOT, 4, 0x01000000u}, PAD0705}},
};

static void put_st(FmImg *im, const St *t) {
    if (t->size == 1) {
        im->ram[t->off] = (u8)t->val;
    } else if (t->size == 2) {
        u16 h = (u16)t->val;

        memcpy(im->ram + t->off, &h, 2);
    } else {
        memcpy(im->ram + t->off, &t->val, 4);
    }
}

static int row_run(const Row *r, unsigned idx) {
    Case c = r->c;
    Log log_m, want = r->want;
    unsigned i;
    s32 ret_c, ret_m;
    int ok;

    setup(&c);
    for (i = 0; i < 3 && r->pre[i].size != 0; i++) {
        FmImg tmp;

        (void)tmp;
        if (r->pre[i].size == 1)
            ps1ram[r->pre[i].off] = (u8)r->pre[i].val;
        else
            memcpy(ps1ram + r->pre[i].off, &r->pre[i].val, r->pre[i].size);
    }
    fm_save(&im_entry);
    memset(&lg, 0, sizeof(lg));
    entry_bad = 0;
    snapmode = 1;
    ret_m = model();
    snapmode = 0;
    lg.ret = ret_m;
    log_m = lg;
    fm_save(&im_m);
    fm_load(&im_entry);
    memset(&lg, 0, sizeof(lg));
    ft_gen_hook = hook;
    snapmode = 2;
    ret_c = Moji_cmd_E4_answer_swap(PS1_P(MojiSlot, PS1(c.slot)));
    snapmode = 0;
    ft_gen_hook = NULL;
    lg.ret = ret_c;
    fm_save(&im_c);
    fm_copy(&im_want, &im_entry);
    for (i = 0; i < 8 && r->st[i].size != 0; i++)
        put_st(&im_want, &r->st[i]);
    ok = !fm_cmp(r->name, "the C", &im_want, &im_c) && !fm_cmp(r->name, "the model", &im_want, &im_m);
    ok = ok && same_log(&lg, &want) && same_log(&log_m, &want) && entry_bad == 0;
    if (!ok) {
        fx_fail++;
        fprintf(stderr, "Moji_cmd_E4_answer_swap: row %u (%s) failed (calls %u, ret %d)\n", idx + 1, r->name, lg.n, lg.ret);
    }
    FT_CHECK(ok);
    n_far_ok += (unsigned)fm_far_controls(&im_want, &im_c, &im_m, &n_far);
    return ok;
}

/* ---- the random cases ---- */
static u32 pick_off(u32 len) {
    u32 o;

    do {
        o = 0x2000u + (rng() % (0x1E0000u / 4)) * 4;
    } while (!zone_ok(o, len));
    return o;
}

static void gen_case(Case *c) {
    u32 r;
    unsigned i;

    memset(c, 0, sizeof(*c));
    do {
        c->slot = pick_off(0xC4);
        c->cmd = pick_off(8) + (rng() % 4);
    } while (c->cmd + 8 > c->slot && c->cmd < c->slot + 0xC4);
    c->flags = rng();
    if (rng() % 4 != 0)
        c->flags |= 0x1000000u;
    else
        c->flags &= ~0x1000000u;
    r = rng() % 8;
    c->cnt = r < 4 ? 0 : r < 5 ? 1 + rng() % 3 : r < 6 ? (u32)(0x10000 - (s32)(1 + rng() % 4)) : r < 7 ? rng() & 0xFFFF : rng() % 3;
    c->b71 = rng() % 4 == 0 ? (rng() % 2 ? 0xFFu : 0x80u) : rng() & 0xFF;
    c->b79 = rng() & 0xFF;
    c->w44 = rng() % 4 == 0 ? rng() : PS1(rng() & 0x1FFFFCu);
    c->hb8 = rng() & 0xFFFF;
    c->hba = hba_class(rng());
    for (i = 0; i < 5; i++)
        c->cb[i] = rng() % 4 == 0 ? (rng() % 2 ? 0xFFu : 0x80u) : rng() & 0xFF;
    c->s1 = rng() % 3 == 0 ? (rng() % 2 ? 0xFFu : 0x80u) : rng() & 0xFF;
    c->s2 = rng() % 3 == 0 ? (rng() % 2 ? 0xFFu : 0x80u) : rng() & 0xFF;
    switch (rng() % 8) {
    case 0:
        c->x = 0;
        c->y = 0;
        break;
    case 1:
        c->x = 0;
        c->y = rng() % 2 ? 1 + rng() % 8 : 0xF0 + rng() % 16;
        break;
    case 2:
        c->x = 1 + rng() % 254;
        c->y = c->x;
        break;
    case 3:
        c->x = 1 + rng() % 8;
        c->y = c->x + 1 + rng() % 6;
        break;
    case 4:
        c->x = 0x70 + rng() % 16;
        c->y = c->x + 1 + rng() % 0x30;
        break;
    case 5:
        c->y = rng() % 8;
        c->x = c->y + 1 + rng() % 8;
        break;
    case 6:
        c->x = 0x80 + rng() % 0x80;
        c->y = rng() % 0x80;
        break;
    default:
        c->x = rng() & 0xFF;
        c->y = rng() & 0xFF;
        break;
    }
    c->k = rng() & 0xFF;
    c->a58 = rng();
    c->sw0 = rng() & 0xFF;
    c->sw4 = rng() & 0xFF;
    c->scr = rng() % 2;
    c->sd = rng();
}

static int regions_equal(const FmImg *c_res, const Case *c) {
    return memcmp(ps1ram + c->slot, c_res->ram + c->slot, 0xC4) == 0 && memcmp(ps1ram + c->cmd, c_res->ram + c->cmd, 8) == 0 &&
           memcmp(ps1ram + 0x98800, c_res->ram + 0x98800, 0x400) == 0 && memcmp(ps1ram + 0xB5400, c_res->ram + 0xB5400, 0x500) == 0;
}

static void run_case(void) {
    Case c;
    Log log_m;
    s32 ret_c, ret_m;
    unsigned pth, b;
    int ok, f;

    gen_case(&c);
    setup(&c);
    fm_save(&im_entry);
    memset(&lg, 0, sizeof(lg));
    snapmode = 1;
    ret_m = model();
    snapmode = 0;
    pth = path;
    lg.ret = ret_m;
    log_m = lg;
    fm_save(&im_m);
    fm_load(&im_entry);
    memset(&lg, 0, sizeof(lg));
    ft_gen_hook = hook;
    snapmode = 2;
    ret_c = Moji_cmd_E4_answer_swap(PS1_P(MojiSlot, PS1(c.slot)));
    snapmode = 0;
    ft_gen_hook = NULL;
    lg.ret = ret_c;
    fm_save(&im_c);
    ok = fm_equal(&im_c, &im_m) && same_log(&lg, &log_m) && ret_c == 0;
    if (!ok) {
        fprintf(stderr, "Moji_cmd_E4_answer_swap: random case %u (flags 0x%X cnt 0x%X hba 0x%X x %u y %u scr %d): the C and the model differ (calls %u/%u, ret %d/%d)\n", n_cases, c.flags, c.cnt, c.hba, c.x, c.y, c.scr,
                lg.n, log_m.n, ret_c, ret_m);
        (void)fm_cmp("random case", "the C", &im_m, &im_c);
        n_bad++;
    }
    FT_CHECK(ok);
    for (b = 0; b < 8; b++)
        st_path[b] += (pth >> b) & 1;
    st_neg_cnt += (s16)c.cnt < 0;
    st_scr += c.scr;
    st_hi_xy += c.x >= 0x80 || c.y >= 0x80;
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
        flaw = f;
        snapmode = 0;
        ret_f = model();
        flaw = F_NONE;
        lg.ret = ret_f;
        log_f = lg;
        diff = !same_log(&log_f, &log_m) || !regions_equal(&im_c, &c);
        flawruns[f]++;
        rej[f] += diff;
    }
    n_cases++;
}

void functest_Moji_cmd_E4_answer_swap(void) {
    unsigned i, nrows = (unsigned)(sizeof(rows) / sizeof(rows[0]));
    int f;

    fm_save(&saved);
    fm_pattern();
    fm_save(&im_base);
    for (i = 0; i < nrows; i++)
        row_run(&rows[i], i);
    FT_CHECK(fx_fail == 0);
    FT_CHECK(n_far == 2 * nrows && n_far_ok == n_far);
    ch_seed(0x598C8u);
    for (i = 0; i < 3000; i++)
        run_case();
    if (getenv("FT_COUNTS") != NULL)
        fprintf(stderr, "800598C8 counts: cases %u count %u snd %u swap %u fx2 %u fx1 %u fx0 %u none %u init %u neg_cnt %u scr %u hi_xy %u entry checks %u\n", n_cases, st_path[0], st_path[1], st_path[2], st_path[3],
                st_path[4], st_path[5], st_path[6], st_path[7], st_neg_cnt, st_scr, st_hi_xy, n_entry_checks);
    FT_CHECK(n_bad == 0 && entry_bad == 0);
    for (i = 0; i < 8; i++)
        FT_CHECK(st_path[i] > (i == 6 ? 15u : i == 5 ? 60u : 150u));
    FT_CHECK(st_neg_cnt > 150 && st_scr > 1000 && st_hi_xy > 500);
    FT_CHECK(n_far > 100 && n_far_ok == n_far);
    for (f = F_NONE + 1; f < F_NFLAW; f++) {
        if (rej[f] < 3)
            fprintf(stderr, "Moji_cmd_E4_answer_swap: the flawed model %d was rejected only %u times in %u runs\n", f, rej[f], flawruns[f]);
        FT_CHECK(rej[f] >= 3);
    }
    printf("Moji_cmd_E4_answer_swap: %u rows + %u cases; %u far-store controls; flawed models rejected:", nrows, n_cases, n_far);
    for (f = F_NONE + 1; f < F_NFLAW; f++)
        printf(" %u/%u", rej[f], flawruns[f]);
    printf("\n");
    fm_load(&saved);
}
