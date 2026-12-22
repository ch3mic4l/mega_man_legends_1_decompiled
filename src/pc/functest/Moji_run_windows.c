/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets, record offsets, flag bits and the values derived by hand from the asm. */
/* Equivalence test of `Moji_run_windows` (MATCHING since m7-fableswarm1; written for its FUNCTIONAL body) (src/main/collide_moji_hud.c): the message windows' once-a-frame step over the five 0xC4-byte text slots of Moji_work
 * (include/mojislot.h). The expectation comes from the original asm (Moji_run_windows.s of the matching build's split), read instruction by instruction; R is a slot, P the word
 * at scratchpad 0x70 (the next free primitive), B the scratchpad byte 0 (the display buffer), DB the display buffer whose address is the word D_80098934, ot[n] its word +0x70 + 4n:
 *
 *   - D_80098A58 & 0x400000, then the word Frame_skip_scene_draw: either nonzero returns with nothing touched. D_80098A58 &= 0x3043FFFF; Moji_window_answers := 0.
 *   - For each slot i = 0..4 (R = Moji_work + i * 0xC4):
 *       flags (lw) >= 0: D_80098A58 &= ~(0x10000 >> (lh R+6)).
 *       else: v = D_80098A58 | 0x80000000 | (0x8000000 >> i), stored; v & 0x40000 clear and v & (0x10000 >> (lh R+6)) clear: hB8 := Pad_state_port1_now, hBA := Pad_state_port1_edge, else both 0.
 *         flags (reloaded) & 0x8000000 clear, hB8 & 0x1000, flags & 0x40000: Cd_is_reading() (bit 0x20 of Cd_last_status) nonzero: flags := flags & ~0x40000, Cd_enqueue_2(0, 1, 0).
 *         The parse loop: c = the byte at R+0x6C. c >= 0x84: the handler Moji_command_handlers[c] (a word per opcode, from 0x84 entries below the table's first handler) with R; nonzero
 *         loops, zero leaves. c < 0x84: the halfword +4 lowered by 1; when it is <= 0 (signed): +4 := speed (+0x3F) >> 1 when flags & 0x8000000 is clear, hB8 & 0x1000 and flags
 *         & 0x40000 clear (the flags reloaded), else speed; +0x6C += 1; flags (reloaded) & 0x60000000 clear: Sound_queue_command(0x84, 0, 0x64) when flags & 0x40000 is clear, then
 *         flags |= 0x40000000. Then +4 (lh) zero: flags |= 0x40000000 and loop; nonzero leaves. Leaving: speed nonzero or flags & 0x10000000 ends the loop, else it loops.
 *         The draw: a DR_AREA at P (P += 0xC first) set to Moji_clip_rects[B] and linked into ot[(lb R+0x3D)] (the tag's top byte kept, the low 24 bits from ot, then ot's low 24
 *         bits := the primitive's; DB read once per link, the layer twice); +0x78 := 0x80, +0x14 := +0x48, +0x10 := +8, +0x73 := 0, +0xBE := 0, +0x3E := +0x3C, +0x12 := +0xA +
 *         +0x38. While +0x14 != +0x6C: c = the byte at +0x14; c >= 0x84: the draw handler Moji_draw_handlers[c] with R; else, with flags & 0x100000 clear, a SPRT at P (P += 0x14): len 4,
 *         code 0x64, r g b := +0x78 (each read again), x0 y0 := +0x10, +0x12, w h := 12, clut := Moji_colour_cluts[+0x3E], u0 := (c % 21) * 12, v0 := (c / 21) * 12 (the byte read
 *         again for each), linked into ot[layer], then +0x10 += Moji_glyph_advances[c]; and +0x14 += 1 either way. Then a DR_AREA at P set to (x, y + (B << 8), +0x7E * 12, +0x7F * 12),
 *         linked; flags & 0x4000000: the handler Moji_frame_draw_handlers_9[+0x7C] with R.
 *       Then, for i != 4: Moji_window_answers |= (lb R+0x71) << (i * 8). flags &= 0xAF7FFFFF.
 *   - A DR_MODE at P (P += 0xC) := SetDrawMode(0, 0, GetTPage(0, 0, 0x3C0, 0x100), NULL), linked into ot[3]; Moji_frame_counter += 1.
 *
 * The handlers are recording doubles behind a private R4 table (fake addresses, pc_r4_install): eight command handlers, eight draw handlers and four end handlers, a fixed
 * behaviour each (`cmd_k`, `draw_k`, `end_k`); opcode c reaches the doubles numbered (c - 0x84) & 7 in both tables, so a wrong index calls a different double. Each call is logged
 * with the five slots, D_80098A58, Moji_window_answers and P as they are at the call (Cd_enqueue_2 and Sound_queue_command through the generic hook, with their arguments). Cd_is_reading runs
 * for real (MATCHING; the test sets the status byte). SetDrawArea, SetDrawMode and GetTPage are the PC library's (src/pc/psyq/libgpu.c), called by the model as by the C.
 *
 * Expectations: (1) the literal rows, written down by hand from the list above (the bytes that change and the calls); (2) `model()`, the asm above over ps1ram with the same
 * doubles: model == the literal rows, C == model on the whole image (ps1ram and the scratchpad) and on the call log; the model-only controls (`g_wrong` 1..NWRONG, each rejected
 * by a literal row or a seeded case against the C); (3) seeded random cases with the paths counted.
 * Not covered: a slot's +6 index outside 0..31 or a layer outside 0..3 (the C shifts / indexes by them: undefined on the PC; the cases use 0..23 and 0..3), a colour above 15,
 * B above 1 or an end index above 15 (they would index the test's other tables), a text whose draw position is past its parse position, primitives or handler tables that
 * overlap the slots or the text (the asm reads the text byte again after the SPRT's stores). */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "memmap.h"
#include "psyq/libgpu.h"
#include "mojislot.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "r4.h"

#include <setjmp.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void Moji_run_windows(void);

_Static_assert(FT_SAME_TYPE(Moji_run_windows, void (void)), "Moji_run_windows takes nothing and returns nothing");

#define K PS1_KSEG0_BASE
#define SGN (1u << 31)    /* the active bit, a value (no literal 0x8... in this file) */
#define REC 0x000BB6B8u   /* Moji_work: five slots of 0xC4 bytes */
#define RSZ 0xC4u
#define R(i) (REC + (u32)(i) * RSZ)
#define A58 0x00098A58u   /* D_80098A58 */
#define A824 0x00098824u  /* Frame_skip_scene_draw */
#define B2C 0x00098B2Cu   /* Moji_window_answers */
#define W960 0x00098960u  /* Moji_frame_counter */
#define DBP 0x00098934u   /* D_80098934: the display buffer's address */
#define CDST 0x00098AB8u  /* Cd_last_status: the drive status byte Cd_is_reading tests */
#define PAD26 0x000C0C26u /* Pad_state_port1_now */
#define PAD2A 0x000C0C2Au /* Pad_state_port1_edge */
#define TCMD 0x0008A91Cu  /* Moji_command_handlers: command handlers, by opcode */
#define TDRW 0x0008AAC4u  /* Moji_draw_handlers: draw handlers, by opcode */
#define TEND 0x0008AAE4u  /* Moji_frame_draw_handlers_9: end handlers, by +0x7C */
#define ADV 0x0008AE7Cu   /* Moji_glyph_advances: glyph advance, by glyph */
#define CLUT 0x00097F30u  /* Moji_colour_cluts: clut by colour */
#define CLIP 0x00097F50u  /* Moji_clip_rects: two RECTs, by B */
#define TEXT 0x00150000u  /* the test's texts, 0x100 bytes per slot */
#define PRIM 0x00160000u  /* the test's primitive buffer */
#define DB 0x00170000u    /* the test's display buffer */
#define OT(n) (DB + 0x70u + 4u * (u32)(n))
#define SP70 0x70u
#define OP_LO 0x84u
#define OP_HI 0xEBu /* the opcodes the texts use: 0x84 + k + 8m, m 0..12 (the two tables' entries stay apart) */
#define TXTMAX 48

#define F_CNT 4u
#define F_IDX 6u
#define F_X 8u
#define F_Y 0xAu
#define F_CX 0x10u
#define F_CY 0x12u
#define F_DRAW 0x14u
#define F_LINEH 0x38u
#define F_COLSET 0x3Cu
#define F_LAYER 0x3Du
#define F_COLOR 0x3Eu
#define F_SPEED 0x3Fu
#define F_W48 0x48u
#define F_W6C 0x6Cu
#define F_B71 0x71u
#define F_B73 0x73u
#define F_SHADE 0x78u
#define F_END 0x7Cu
#define F_WC 0x7Eu
#define F_HC 0x7Fu
#define F_B8 0xB8u
#define F_BA 0xBAu
#define F_BE 0xBEu
_Static_assert(offsetof(MojiSlot, cnt) == F_CNT && offsetof(MojiSlot, idx) == F_IDX && offsetof(MojiSlot, cx) == F_CX && offsetof(MojiSlot, cy) == F_CY, "MojiSlot");
_Static_assert(offsetof(MojiSlot, draw) == F_DRAW && offsetof(MojiSlot, lineh) == F_LINEH && offsetof(MojiSlot, colorSet) == F_COLSET, "MojiSlot");
_Static_assert(offsetof(MojiSlot, layer) == F_LAYER && offsetof(MojiSlot, color) == F_COLOR && offsetof(MojiSlot, speed) == F_SPEED, "MojiSlot");
_Static_assert(offsetof(MojiSlot, w48) == F_W48 && offsetof(MojiSlot, w6C) == F_W6C && offsetof(MojiSlot, b71) == F_B71 && offsetof(MojiSlot, b73) == F_B73, "MojiSlot");
_Static_assert(offsetof(MojiSlot, shade) == F_SHADE && offsetof(MojiSlot, endIdx) == F_END && offsetof(MojiSlot, wcells) == F_WC && offsetof(MojiSlot, hcells) == F_HC, "MojiSlot");
_Static_assert(offsetof(MojiSlot, pad.h.hB8) == F_B8 && offsetof(MojiSlot, pad.h.hBA) == F_BA && offsetof(MojiSlot, hBE) == F_BE && sizeof(MojiSlot) == RSZ, "MojiSlot");

/* ---------- the case ---------- */
typedef struct {
    u32 flags;
    s16 cnt, idx;
    u16 x, y, lineh;
    u8 colset, layer, speed, endidx, wc, hc;
    s8 b71;
    u8 start, pos; /* +0x48 := TEXT + start, +0x6C := TEXT + pos (token boundaries, start <= pos) */
    u8 n;
    u8 text[TXTMAX];
} Slot;
typedef struct {
    u32 a58, a824, b2c, n960;
    u16 pad26, pad2a;
    u8 cdst, buf;
    u32 seed; /* the slots' background bytes */
    Slot s[5];
} Case;

/* ---------- the log ---------- */
#define SNAP (5u * RSZ + 12u)
#define MAXEV 512
typedef struct {
    int kind; /* EV_* or an FTG_ number */
    int k;    /* the double's number; for a hook, its first argument */
    int rec;  /* the slot (-1 for a hook) */
    long long b, c;
    u8 snap[SNAP];
} Ev;
typedef struct {
    Ev e[MAXEV];
    unsigned n;
} Log;
enum { EV_CMD = 1000, EV_DRAW, EV_END };

/* an OT tag word's link, through libgpu.h's accessors on a local copy (the link math is the header's, C6) */
static u32 tag_link(u32 w) {
    return getaddr(&w);
}
static u32 tag_with_link(u32 w, u32 link) {
    setaddr(&w, link);
    return w;
}

static int g_wrong;
static unsigned fx_fail;
static Log *cur;
static unsigned g_seen[24];
static int g_count;  /* the model counts its paths */
static jmp_buf g_jb; /* a run that calls its doubles too often (a loop that does not end) leaves through here */
static int g_runaway;

#define W(n) (g_wrong == (n))
#define RK(c) do { int ok_ = (c) != 0; functest_check(ok_, #c, __FILE__, __LINE__); if (!ok_) { fx_fail++; fprintf(stderr, "Moji_run_windows (%s): the check above failed\n", what); } } while (0)
#define SEEN(n) do { if (g_count) { g_seen[n]++; } } while (0)

static u8 rd8(u32 off) {
    return ps1ram[off];
}
static void wr8(u32 off, u32 v) {
    ps1ram[off] = (u8)v;
}
static u16 rd16(u32 off) {
    u16 v;
    memcpy(&v, ps1ram + off, 2);
    return v;
}
static void wr16(u32 off, u32 v) {
    u16 x = (u16)v;
    memcpy(ps1ram + off, &x, 2);
}
static u32 rd32(u32 off) {
    u32 v;
    memcpy(&v, ps1ram + off, 4);
    return v;
}
static void wr32(u32 off, u32 v) {
    memcpy(ps1ram + off, &v, 4);
}
static u32 sp32(u32 off) {
    u32 v;
    memcpy(&v, g_scratch + off, 4);
    return v;
}
static void wsp32(u32 off, u32 v) {
    memcpy(g_scratch + off, &v, 4);
}

static void ev_add(int kind, int k, int rec, long long b, long long c) {
    if (cur->n < MAXEV) {
        Ev *e = &cur->e[cur->n];
        u32 v;

        e->kind = kind;
        e->k = k;
        e->rec = rec;
        e->b = b;
        e->c = c;
        memcpy(e->snap, ps1ram + REC, 5u * RSZ);
        v = rd32(A58);
        memcpy(e->snap + 5u * RSZ, &v, 4);
        v = rd32(B2C);
        memcpy(e->snap + 5u * RSZ + 4u, &v, 4);
        v = sp32(SP70);
        memcpy(e->snap + 5u * RSZ + 8u, &v, 4);
    }
    cur->n++;
    if (cur->n > 4000u) {
        g_runaway = 1;
        longjmp(g_jb, 1);
    }
}

/* ---------- the doubles ---------- */
static int rec_of(MojiSlot *r) {
    u32 off = (u32)((u8 *)r - ps1ram);

    if (off < REC || off >= REC + 5u * RSZ || (off - REC) % RSZ != 0) {
        return -1;
    }
    return (int)((off - REC) / RSZ);
}

/* a primitive of `n` bytes of a double's own (a pattern), from P: the C must read P again after the call */
static void own_prim(u32 n, u32 tag) {
    u32 p = sp32(SP70) - K, i;

    for (i = 0; i < n; i += 4) {
        wr32(p + i, tag ^ (i * 0x01010101u));
    }
    wsp32(SP70, sp32(SP70) + n);
}

static s32 cmd_k(int k, MojiSlot *r) {
    int i = rec_of(r);
    u32 o = R(i), p = rd32(o + F_W6C) - K;
    u8 arg = rd8(p + 1);

    ev_add(EV_CMD, k, i, rd8(p), 0);
    switch (k) {
    case 0:
        wr32(o + F_W6C, rd32(o + F_W6C) + 1);
        return 0x100; /* nonzero with a zero low byte */
    case 1:
        wr32(o + F_W6C, rd32(o + F_W6C) + 1);
        wr32(o, rd32(o) | 0x10000000u);
        return 0;
    case 2:
        wr32(o, rd32(o) | 0x10000000u);
        return 0;
    case 3:
        wr8(o + F_SPEED, arg);
        wr32(o + F_W6C, rd32(o + F_W6C) + 2);
        return 1;
    case 4:
        wr32(o, rd32(o) | 0x4000000u);
        wr8(o + F_END, arg & 15u);
        wr32(o + F_W6C, rd32(o + F_W6C) + 2);
        return -1;
    case 5:
        wr32(o + F_W6C, rd32(o + F_W6C) + 1);
        return 0;
    case 6:
        wr16(o + F_CNT, (u32)(s32)(s8)arg);
        wr32(o + F_W6C, rd32(o + F_W6C) + 2);
        return 1;
    default:
        wr32(o, rd32(o) ^ ((arg & 1u) ? 0x100000u : 0x40000u));
        wr32(o + F_W6C, rd32(o + F_W6C) + 2);
        return 1;
    }
}
static void draw_k(int k, MojiSlot *r) {
    int i = rec_of(r);
    u32 o = R(i), p = rd32(o + F_DRAW) - K;
    u8 arg = rd8(p + 1);

    ev_add(EV_DRAW, k, i, rd8(p), 0);
    switch (k) {
    case 0:
        wr16(o + F_CX, rd16(o + F_CX) + 3u);
        wr32(o + F_DRAW, rd32(o + F_DRAW) + 1);
        break;
    case 1:
        wr8(o + F_COLOR, (rd8(o + F_COLOR) + 1u) & 15u);
        wr32(o + F_DRAW, rd32(o + F_DRAW) + 1);
        break;
    case 2:
        wr32(o + F_DRAW, rd32(o + F_DRAW) + 1);
        break;
    case 3:
        wr8(o + F_SHADE, arg);
        wr32(o + F_DRAW, rd32(o + F_DRAW) + 2);
        break;
    case 4:
        wr16(o + F_CY, rd16(o + F_CY) + 12u);
        wr32(o + F_DRAW, rd32(o + F_DRAW) + 2);
        break;
    case 5:
        own_prim(0x10, 0xD5D50000u + (u32)i);
        wr16(o + F_CX, rd16(o + F_X));
        wr32(o + F_DRAW, rd32(o + F_DRAW) + 1);
        break;
    case 6:
        wr8(o + F_COLOR, arg & 15u);
        wr32(o + F_DRAW, rd32(o + F_DRAW) + 2);
        break;
    default:
        wr8(o + F_B73, rd8(o + F_B73) + 1u);
        wr32(o + F_DRAW, rd32(o + F_DRAW) + 2);
        break;
    }
}
static void end_k(int k, MojiSlot *r) {
    int i = rec_of(r);
    u32 o = R(i);

    ev_add(EV_END, k, i, 0, 0);
    switch (k) {
    case 0:
        wr8(o + F_SHADE, 0x11);
        break;
    case 2:
        own_prim(8, 0xE2E20000u + (u32)i);
        break;
    case 3:
        wr32(o, rd32(o) | 0x100u);
        break;
    default:
        break;
    }
}
#define CMD(k) static s32 cmd##k(MojiSlot *r) { return cmd_k(k, r); }
#define DRW(k) static void drw##k(MojiSlot *r) { draw_k(k, r); }
#define END(k) static void end##k(MojiSlot *r) { end_k(k, r); }
CMD(0) CMD(1) CMD(2) CMD(3) CMD(4) CMD(5) CMD(6) CMD(7)
DRW(0) DRW(1) DRW(2) DRW(3) DRW(4) DRW(5) DRW(6) DRW(7)
END(0) END(1) END(2) END(3)
_Static_assert(FT_SAME_TYPE(cmd0, MojiCmdFn), "a command double is a MojiCmdFn");
_Static_assert(FT_SAME_TYPE(drw0, MojiDrawFn) && FT_SAME_TYPE(end0, MojiDrawFn), "the draw and end doubles are MojiDrawFns");

/* the fake addresses: command k at FN + 0x10k, draw k at FN + 0x100 + 0x10k, end k at FN + 0x200 + 0x10k */
#define FN (K + 0x001F0000u)
#define FA(i) (FN + (u32)(i) * 0x10u)
#define E_(i, f) {FA(i), (void (*)(void))(f)}
static const Ps1FnEntry r4_e[] = { /* sorted by address */
    E_(0, cmd0), E_(1, cmd1), E_(2, cmd2), E_(3, cmd3), E_(4, cmd4), E_(5, cmd5), E_(6, cmd6), E_(7, cmd7),
    E_(16, drw0), E_(17, drw1), E_(18, drw2), E_(19, drw3), E_(20, drw4), E_(21, drw5), E_(22, drw6), E_(23, drw7),
    E_(32, end0), E_(33, end1), E_(34, end2), E_(35, end3),
};
static const char *const r4_n[] = {"cmd0", "cmd1", "cmd2", "cmd3", "cmd4", "cmd5", "cmd6", "cmd7", "drw0", "drw1", "drw2", "drw3", "drw4", "drw5", "drw6", "drw7",
                                   "end0", "end1", "end2", "end3"};
static const Ps1FnTable r4_t = {r4_e, r4_n, 20, NULL, 0};

/* the generic hook: Cd_enqueue_2 and Sound_queue_command */
static long long gen(int kind, long long a, long long b, long long c) {
    ev_add(kind, (int)a, -1, b, c);
    return 0;
}

/* ---------- the model: the asm, label by label ---------- */
static int g_badfn; /* the model met a table word that is none of the doubles */

static s32 m_cmd(u32 addr, u32 o) {
    u32 i = (addr - FN) / 0x10u;

    if (addr < FN || (addr - FN) % 0x10u != 0 || i > 7) {
        g_badfn = 1;
        return 0;
    }
    return cmd_k((int)i, (MojiSlot *)(ps1ram + o));
}
static void m_draw(u32 addr, u32 o) {
    u32 i = (addr - FN) / 0x10u;

    if (addr < FN || (addr - FN) % 0x10u != 0 || i < 16 || i > 23) {
        g_badfn = 1;
        return;
    }
    draw_k((int)(i - 16), (MojiSlot *)(ps1ram + o));
}
static void m_end(u32 addr, u32 o) {
    u32 i = (addr - FN) / 0x10u;

    if (addr < FN || (addr - FN) % 0x10u != 0 || i < 32 || i > 35) {
        g_badfn = 1;
        return;
    }
    end_k((int)(i - 32), (MojiSlot *)(ps1ram + o));
}

/* the link: the tag's low 24 bits from ot[layer], then ot[layer]'s from the primitive (DB read once, the layer byte twice) */
static void m_link(u32 o, u32 prim) {
    u32 db = rd32(DBP) - K;
    u32 ot = db + 0x70u + (u32)((s32)(s8)rd8(o + F_LAYER) * 4) + (W(12) ? 4u : 0u);
    u32 p = prim - K;

    wr32(p, tag_with_link(rd32(p), tag_link(rd32(ot))));
    ot = db + 0x70u + (u32)((s32)(s8)rd8(o + F_LAYER) * 4) + (W(12) ? 4u : 0u);
    wr32(ot, tag_with_link(rd32(ot), prim));
}

static void model(void) {
    u32 v, f, i, o, p;
    u8 c;
    RECT rect;

    if (rd32(A58) & 0x400000u) {
        SEEN(0);
        return;
    }
    if (rd32(A824) != 0) {
        SEEN(1);
        return;
    }
    wr32(A58, rd32(A58) & (W(2) ? 0x3047FFFFu : 0x3043FFFFu));
    wr32(B2C, 0);
    for (i = 0; i < 5; i++) {
        o = R(i);
        if ((s32)rd32(o) >= 0) {
            SEEN(2);
            wr32(A58, rd32(A58) & ~((W(16) ? 0x8000u : 0x10000u) >> ((s32)(s16)rd16(o + F_IDX) & 31)));
        } else {
            SEEN(3);
            if (i == 4) {
                SEEN(20);
            }
            v = rd32(A58) | SGN | (0x8000000u >> i);
            wr32(A58, v);
            if ((v & 0x40000u) == 0 && (v & (0x10000u >> ((s32)(s16)rd16(o + F_IDX) & 31))) == 0) {
                SEEN(4);
                wr16(o + F_B8, rd16(PAD26));
                wr16(o + F_BA, rd16(PAD2A));
            } else if (!W(3)) {
                SEEN(5);
                wr16(o + F_B8, 0);
                wr16(o + F_BA, 0);
            }
            f = rd32(o);
            if ((f & 0x8000000u) == 0 && (rd16(o + F_B8) & (W(19) ? 0x100u : 0x1000u)) != 0 && (f & 0x40000u) != 0) {
                if (rd8(CDST) & 0x20u) { /* Cd_is_reading */
                    SEEN(6);
                    wr32(o, rd32(o) & ~0x40000u);
                    gen(FTG_ENQ2, 0, 1, 0);
                } else {
                    SEEN(7);
                }
            }
            for (;;) { /* .L80053CC4 */
                c = rd8(rd32(o + F_W6C) - K);
                if (c >= 0x84) {
                    SEEN(8);
                    if (m_cmd(rd32(TCMD + (u32)c * 4u), o) != 0) {
                        continue;
                    }
                } else {
                    u16 n = (u16)(rd16(o + F_CNT) - 1u);

                    wr16(o + F_CNT, n);
                    if (W(4) ? n > 0 : (s16)n > 0) {
                        SEEN(9);
                    } else {
                        f = W(6) ? f : rd32(o);
                        if ((f & 0x8000000u) == 0 && (rd16(o + F_B8) & 0x1000u) != 0 && (W(1) ? (f & 0x40000u) != 0 : (f & 0x40000u) == 0)) {
                            SEEN(10);
                            wr16(o + F_CNT, rd8(o + F_SPEED) >> 1);
                        } else {
                            SEEN(11);
                            wr16(o + F_CNT, rd8(o + F_SPEED));
                        }
                        wr32(o + F_W6C, rd32(o + F_W6C) + 1);
                        f = rd32(o);
                        if ((f & 0x60000000u) == 0) {
                            if (W(20) ? (f & 0x40000u) != 0 : (f & 0x40000u) == 0) {
                                SEEN(12);
                                gen(FTG_A008, 0x84, 0, 0x64);
                            }
                            wr32(o, rd32(o) | 0x40000000u);
                        }
                    }
                    if ((s16)rd16(o + F_CNT) == 0) { /* .L80053D8C */
                        SEEN(13);
                        wr32(o, rd32(o) | 0x40000000u);
                        continue;
                    }
                }
                /* .L80053DD0 */
                if (rd8(o + F_SPEED) != 0 || (rd32(o) & 0x10000000u) != 0) {
                    break;
                }
                SEEN(14);
            }
            /* .L80053DF4: the clip rectangle of the buffer */
            p = sp32(SP70);
            wsp32(SP70, p + 0xCu);
            SetDrawArea((DR_AREA *)(ps1ram + (p - K)), (RECT *)(ps1ram + CLIP + (u32)g_scratch[0] * 8u));
            m_link(o, p);
            wr8(o + F_SHADE, W(17) ? 0x7F : 0x80);
            wr32(o + F_DRAW, rd32(o + F_W48));
            wr16(o + F_CX, rd16(o + F_X));
            wr8(o + F_B73, 0);
            wr16(o + F_BE, 0);
            wr8(o + F_COLOR, rd8(o + F_COLSET));
            wr16(o + F_CY, rd16(o + F_Y) + rd16(o + F_LINEH));
            while (rd32(o + F_DRAW) != rd32(o + F_W6C)) { /* .L80053EC0 */
                c = rd8(rd32(o + F_DRAW) - K);
                if (c >= 0x84) {
                    SEEN(17);
                    m_draw(rd32(TDRW + (u32)(W(5) ? c + 1u : c) * 4u), o);
                    continue;
                }
                if ((rd32(o) & 0x100000u) == 0) {
                    u32 s = sp32(SP70), so = s - K;
                    u8 t;

                    SEEN(15);
                    wsp32(SP70, s + 0x14u);
                    wr8(so + 3, 4);
                    wr8(so + 7, 0x64);
                    wr8(so + 4, rd8(o + F_SHADE));
                    wr8(so + 5, rd8(o + F_SHADE));
                    wr8(so + 6, rd8(o + F_SHADE));
                    wr16(so + 8, rd16(o + (W(13) ? F_CY : F_CX)));
                    wr16(so + 0x10, 12);
                    wr16(so + 0x12, 12);
                    wr16(so + 0xA, rd16(o + (W(13) ? F_CX : F_CY)));
                    wr16(so + 0xE, rd16(CLUT + (u32)rd8(o + F_COLOR) * 2u));
                    t = rd8(rd32(o + F_DRAW) - K);
                    wr8(so + 0xC, (u8)((W(10) ? t / 21u : t % 21u) * 12u));
                    t = rd8(rd32(o + F_DRAW) - K);
                    wr8(so + 0xD, (u8)((W(10) ? t % 21u : t / 21u) * 12u));
                    m_link(o, s);
                    t = rd8(rd32(o + F_DRAW) - K);
                    wr16(o + F_CX, rd16(o + F_CX) + rd8(ADV + t + (W(15) ? 1u : 0u)));
                } else {
                    SEEN(16);
                }
                wr32(o + F_DRAW, rd32(o + F_DRAW) + 1);
            }
            /* .L800540BC: the window's clip rectangle */
            p = sp32(SP70);
            rect.x = (s16)rd16(o + F_X);
            rect.y = (s16)(rd16(o + F_Y) + (W(11) ? 0u : (u32)g_scratch[0] << 8));
            rect.w = (s16)(rd8(o + F_WC) * 12u);
            rect.h = (s16)(rd8(o + F_HC) * 12u);
            wsp32(SP70, p + 0xCu);
            SetDrawArea((DR_AREA *)(ps1ram + (p - K)), &rect);
            m_link(o, p);
            if (W(14) ? (rd32(o) & 0x4000000u) == 0 : (rd32(o) & 0x4000000u) != 0) {
                SEEN(18);
                m_end(rd32(TEND + (u32)rd8(o + F_END) * 4u), o);
            }
        }
        /* .L800541D4 */
        if (i != 4 || W(8)) {
            s8 b = (s8)rd8(o + F_B71);

            if (b < 0) {
                SEEN(19);
            }
            wr32(B2C, rd32(B2C) | ((u32)(s32)b << ((W(7) ? i * 4u : i * 8u) & 31u)));
        }
        wr32(o, rd32(o) & (W(9) ? 0xBF7FFFFFu : 0xAF7FFFFFu));
    }
    /* .L80054240 */
    p = sp32(SP70);
    wsp32(SP70, p + 0xCu);
    SetDrawMode(ps1ram + (p - K), 0, 0, GetTPage(0, 0, 0x3C0, 0x100), NULL);
    {
        u32 db = rd32(DBP) - K, po = p - K;

        wr32(po, tag_with_link(rd32(po), tag_link(rd32(db + 0x7Cu))));
        wr32(db + 0x7Cu, tag_with_link(rd32(db + 0x7Cu), p));
    }
    if (!W(18)) {
        wr32(W960, rd32(W960) + 1);
    }
}

/* ---------- set-up and runs ---------- */
static u8 base_ram[PS1_RAM_SIZE];
static u8 base_scr[PS1_SCRATCH_SIZE];
static u8 ram_save[PS1_RAM_SIZE];
static u8 sp_save[PS1_SCRATCH_SIZE];
static u8 ram_model[PS1_RAM_SIZE];
static u8 sp_model[PS1_SCRATCH_SIZE];

static u32 mix(u32 x) {
    x ^= x >> 16;
    x *= 0x7FEB352Du;
    x ^= x >> 15;
    x *= 0x846CA68Bu;
    x ^= x >> 16;
    return x;
}

static void setup(const Case *c) {
    u32 i, j, op;

    memcpy(ps1ram, base_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, base_scr, PS1_SCRATCH_SIZE);
    for (op = OP_LO; op <= 0xEDu; op++) {
        wr32(TCMD + op * 4u, FA((op - OP_LO) & 7u));
        wr32(TDRW + op * 4u, FA(16u + ((op - OP_LO) & 7u)));
    }
    for (i = 0; i < 16; i++) {
        wr32(TEND + i * 4u, FA(32u + (i & 3u)));
        wr16(CLUT + i * 2u, 0x7000u + i * 0x41u);
    }
    for (i = 0; i < 0x84u; i++) {
        wr8(ADV + i, 4u + i % 9u);
    }
    /* the two clip rectangles: (0, 0, 320, 240) and (0, 256, 320, 240) */
    wr16(CLIP + 0, 0);
    wr16(CLIP + 2, 0);
    wr16(CLIP + 4, 320);
    wr16(CLIP + 6, 240);
    wr16(CLIP + 8, 0);
    wr16(CLIP + 10, 256);
    wr16(CLIP + 12, 320);
    wr16(CLIP + 14, 240);
    wr32(DBP, K + DB);
    wr32(A58, c->a58);
    wr32(A824, c->a824);
    wr32(B2C, c->b2c);
    wr32(W960, c->n960);
    wr8(CDST, c->cdst);
    wr16(PAD26, c->pad26);
    wr16(PAD2A, c->pad2a);
    wsp32(SP70, K + PRIM);
    g_scratch[0] = c->buf;
    for (i = 0; i < 5; i++) {
        const Slot *s = &c->s[i];
        u32 o = R(i);

        if (c->seed != 0) {
            for (j = 0; j < RSZ; j++) {
                wr8(o + j, mix(c->seed + i * RSZ + j));
            }
        }
        wr32(o, s->flags);
        wr16(o + F_CNT, (u16)s->cnt);
        wr16(o + F_IDX, (u16)s->idx);
        wr16(o + F_X, s->x);
        wr16(o + F_Y, s->y);
        wr16(o + F_LINEH, s->lineh);
        wr8(o + F_COLSET, s->colset);
        wr8(o + F_LAYER, s->layer);
        wr8(o + F_SPEED, s->speed);
        wr8(o + F_END, s->endidx);
        wr8(o + F_WC, s->wc);
        wr8(o + F_HC, s->hc);
        wr8(o + F_B71, (u8)s->b71);
        wr32(o + F_W48, K + TEXT + i * 0x100u + s->start);
        wr32(o + F_W6C, K + TEXT + i * 0x100u + s->pos);
        for (j = 0; j < 0x100u; j++) { /* the text, then STOPs (command 1): every parse ends */
            wr8(TEXT + i * 0x100u + j, j < s->n ? s->text[j] : OP_LO + 1u);
        }
    }
}

static Log lg;

/* one run of the C (is_model 0) or the model on a fresh setup: the log */
static void run_one(const Case *c, int is_model, Log *out) {
    setup(c);
    cur = &lg;
    cur->n = 0;
    g_runaway = 0;
    if (setjmp(g_jb) == 0) {
        ft_gen_hook = gen;
        if (is_model) {
            model();
        } else {
            Moji_run_windows();
        }
    }
    ft_gen_hook = NULL;
    *out = *cur;
    if (g_runaway) {
        out->n = 0xFFFFFFFFu; /* never equal to another log */
    }
}

static int same_log(const Log *x, const Log *y) {
    unsigned i;

    if (x->n != y->n || x->n > MAXEV) {
        return 0;
    }
    for (i = 0; i < x->n; i++) {
        const Ev *a = &x->e[i], *b = &y->e[i];

        if (a->kind != b->kind || a->k != b->k || a->rec != b->rec || a->b != b->b || a->c != b->c || memcmp(a->snap, b->snap, SNAP) != 0) {
            return 0;
        }
    }
    return 1;
}

/* the first differing byte of ps1ram and the scratchpad against the model's image: 0 none, else offset + 1 (the scratchpad after the RAM) */
static u32 image_diff(const u8 *ram, const u8 *sp, const u8 *ram2, const u8 *sp2) {
    u32 i;

    if (memcmp(ram, ram2, PS1_RAM_SIZE) != 0) {
        for (i = 0; i < PS1_RAM_SIZE; i++) {
            if (ram[i] != ram2[i]) {
                return i + 1;
            }
        }
    }
    for (i = 0; i < PS1_SCRATCH_SIZE; i++) {
        if (sp[i] != sp2[i]) {
            return PS1_RAM_SIZE + i + 1;
        }
    }
    return 0;
}

/* the C against the model on one case, whole images and logs: nonzero when they differ */
static int differ(const Case *c, const char *what) {
    static Log m, k;
    u32 d;
    int bad;

    g_badfn = 0;
    run_one(c, 1, &m);
    memcpy(ram_model, ps1ram, PS1_RAM_SIZE);
    memcpy(sp_model, g_scratch, PS1_SCRATCH_SIZE);
    bad = g_badfn;
    g_count = 0;
    run_one(c, 0, &k);
    d = image_diff(ps1ram, g_scratch, ram_model, sp_model);
    if (!g_wrong && (d != 0 || !same_log(&m, &k) || bad)) {
        fprintf(stderr, "Moji_run_windows (%s): ", what);
        if (d != 0) {
            fprintf(stderr, "the image differs at %s 0x%X", d > PS1_RAM_SIZE ? "scratchpad" : "ps1ram", d > PS1_RAM_SIZE ? d - 1 - PS1_RAM_SIZE : d - 1);
        } else if (bad) {
            fprintf(stderr, "the model met a table word that is no double");
        } else {
            fprintf(stderr, "the logs differ (%u vs %u calls)", m.n, k.n);
        }
        fprintf(stderr, "\n");
    }
    return d != 0 || !same_log(&m, &k) || bad;
}

/* ---------- the literal rows ---------- */
#define OPK(k) (OP_LO + (u32)(k)) /* the first opcode of double k */
typedef struct {
    int kind, k, rec;
} Want;
typedef struct {
    const char *name;
    void (*in)(Case *c);
    void (*want)(u8 *img, u8 *scr); /* the changes, from the set-up image */
    unsigned nev;
    Want ev[8];
} Row;

static void put8(u8 *img, u32 off, u32 v) {
    img[off] = (u8)v;
}
static void put16(u8 *img, u32 off, u32 v) {
    u16 x = (u16)v;
    memcpy(img + off, &x, 2);
}
static void put32(u8 *img, u32 off, u32 v) {
    memcpy(img + off, &v, 4);
}
static u32 get32(const u8 *img, u32 off) {
    u32 v;
    memcpy(&v, img + off, 4);
    return v;
}
static s32 clampi(s32 v, s32 lo, s32 hi) {
    return v < lo ? lo : v > hi ? hi : v;
}
/* a DR_AREA's two words (psx-spx GP0 E3h/E4h, bottom right inclusive, clamped to VRAM), written down here rather than taken from the library */
static void put_area(u8 *img, u32 off, s32 x, s32 y, s32 w, s32 h) {
    put8(img, off + 3, 2);
    put32(img, off + 4, 0xE3000000u | ((u32)clampi(y, 0, 511) << 10) | (u32)clampi(x, 0, 1023));
    put32(img, off + 8, 0xE4000000u | ((u32)clampi((s16)(y + h - 1), 0, 511) << 10) | (u32)clampi((s16)(x + w - 1), 0, 1023));
}
/* link the primitive at RAM offset `p` into ot word `ot` (both in the image) */
static void put_link(u8 *img, u32 p, u32 ot) {
    put32(img, p, tag_with_link(get32(img, p), tag_link(get32(img, ot))));
    put32(img, ot, tag_with_link(get32(img, ot), p));
}
/* the closing DR_MODE at `p`: E1h with the page GetTPage(0, 0, 0x3C0, 0x100) = 0x1F (x 0x3C0 / 64, y bit 8 -> bit 4), no window */
static void put_mode(u8 *img, u32 p) {
    put8(img, p + 3, 2);
    put32(img, p + 4, 0xE100001Fu);
    put32(img, p + 8, 0);
    put_link(img, p, OT(3));
}
static void put_sprt(u8 *img, u32 p, u32 x, u32 y, u32 col, u32 g, u32 layer) {
    put8(img, p + 3, 4);
    put8(img, p + 4, 0x80);
    put8(img, p + 5, 0x80);
    put8(img, p + 6, 0x80);
    put8(img, p + 7, 0x64);
    put16(img, p + 8, x);
    put16(img, p + 0xA, y);
    put8(img, p + 0xC, (g % 21u) * 12u);
    put8(img, p + 0xD, (g / 21u) * 12u);
    put16(img, p + 0xE, 0x7000u + col * 0x41u);
    put16(img, p + 0x10, 12);
    put16(img, p + 0x12, 12);
    put_link(img, p, OT(layer));
}

/* the quiet base: every slot inactive (flags 0), index = slot, no texts */
static void in_base(Case *c) {
    u32 i;

    memset(c, 0, sizeof(*c));
    c->n960 = 7;
    for (i = 0; i < 5; i++) {
        c->s[i].idx = (s16)i;
        c->s[i].layer = 1;
        c->s[i].n = 0;
    }
}
static void in_block1(Case *c) {
    in_base(c);
    c->a58 = 0xFFFFFFFFu;
    c->s[2].flags = SGN;
}
static void w_none(u8 *img, u8 *scr) {
    (void)img;
    (void)scr;
}
static void in_block2(Case *c) {
    in_base(c);
    c->a58 = 0x3F00FFFFu; /* bit 22 clear */
    c->a824 = 1;
    c->s[2].flags = SGN;
}
static void in_quiet(Case *c) {
    u32 i;

    in_base(c);
    c->a58 = 0xFFBFFFFFu; /* bit 22 clear: & 0x3043FFFF = 0x3003FFFF */
    c->b2c = 0x55555555u;
    for (i = 0; i < 5; i++) {
        c->s[i].flags = 0x7FFFFFFFu;
        c->s[i].b71 = (s8)(i + 1);
    }
}
static void w_quiet(u8 *img, u8 *scr) {
    u32 i;

    put32(img, A58, 0x30020FFFu); /* 0x3003FFFF without 0x10000 >> 0..4 (bits 16..12) */
    put32(img, B2C, 0x04030201u); /* 1, 2, 3, 4 by slot 0..3; slot 4's 5 not used */
    for (i = 0; i < 5; i++) {
        put32(img, R(i), 0x2F7FFFFFu);
    }
    put_mode(img, PRIM);
    put32(scr, SP70, K + PRIM + 0xCu);
    put32(img, W960, 8);
}
/* slot 2: two glyphs and a STOP at speed 0, buffer 1 */
static void in_two(Case *c) {
    Slot *s = &c->s[2];

    in_base(c);
    c->pad2a = 0x1234;
    c->buf = 1;
    s->flags = SGN;
    s->cnt = 1;
    s->x = 0x20;
    s->y = 0x30;
    s->lineh = 0xE;
    s->colset = 3;
    s->layer = 1;
    s->wc = 10;
    s->hc = 3;
    s->n = 3;
    s->text[0] = 0x05;
    s->text[1] = 0x2A;
    s->text[2] = OPK(1);
}
static void w_two(u8 *img, u8 *scr) {
    u32 o = R(2), t = K + TEXT + 0x200u;

    put32(img, A58, SGN | 0x2000000u);
    put32(img, B2C, 0);
    put16(img, o + F_B8, 0);       /* the pad word Pad_state_port1_now (0) */
    put16(img, o + F_BA, 0x1234);  /* Pad_state_port1_edge */
    put16(img, o + F_CNT, 0);      /* 1 - 1 = 0: speed 0; then -1: speed 0 again */
    put32(img, o + F_W6C, t + 3);  /* past both glyphs and the STOP */
    put32(img, o, SGN);            /* | 0x40000000 (the first glyph's sound), | 0x10000000 (STOP), & 0xAF7FFFFF */
    put_area(img, PRIM, 0, 256, 320, 240); /* clip rectangle 1 */
    put_link(img, PRIM, OT(1));
    put8(img, o + F_SHADE, 0x80);
    put16(img, o + F_CX, 0x20 + (4 + 5 % 9) + (4 + 42 % 9)); /* advance of 0x05 then 0x2A */
    put16(img, o + F_CY, 0x30 + 0xE);
    put32(img, o + F_DRAW, t + 3);
    put8(img, o + F_B73, 0);
    put16(img, o + F_BE, 0);
    put8(img, o + F_COLOR, 4); /* colorSet 3, then the draw double 1: + 1 */
    put_sprt(img, PRIM + 0xC, 0x20, 0x3E, 3, 0x05, 1);
    put_sprt(img, PRIM + 0x20, 0x20 + 9, 0x3E, 3, 0x2A, 1);
    put_area(img, PRIM + 0x34, 0x20, 0x30 + 0x100, 120, 36); /* y + (1 << 8) */
    put_link(img, PRIM + 0x34, OT(1));
    put_mode(img, PRIM + 0x40);
    put32(scr, SP70, K + PRIM + 0x4Cu);
    put32(img, W960, 8);
}
/* slot 4: the read stop (pad 0x1000, the status byte's 0x20, flags 0x40000), speed 2 halved, the end handler 2 */
static void in_four(Case *c) {
    Slot *s = &c->s[4];

    in_base(c);
    c->b2c = 0x5555;
    c->pad26 = 0x1000;
    c->pad2a = 0xBEEF;
    c->cdst = 0x20;
    s->flags = SGN | 0x4000000u | 0x40000u;
    s->cnt = 1;
    s->idx = 4;
    s->x = 0x40;
    s->y = 0x50;
    s->lineh = 0x10;
    s->colset = 5;
    s->layer = 2;
    s->speed = 2;
    s->endidx = 2;
    s->wc = 4;
    s->hc = 2;
    s->b71 = -1;
    s->n = 3;
    s->text[0] = 0x30;
    s->text[1] = 0x31;
    s->text[2] = OPK(1);
}
static void w_four(u8 *img, u8 *scr) {
    u32 o = R(4), t = K + TEXT + 0x400u;

    put32(img, A58, SGN | 0x800000u); /* 0x8000000 >> 4 */
    put32(img, B2C, 0);
    put16(img, o + F_B8, 0x1000);
    put16(img, o + F_BA, 0xBEEF);
    put16(img, o + F_CNT, 1);      /* 0: speed 2 >> 1 (flags & 0x8000000 clear, hB8 & 0x1000, 0x40000 cleared by the read stop) */
    put32(img, o + F_W6C, t + 1);  /* one glyph: the count is 1, the parse leaves (speed nonzero) */
    put32(img, o, SGN | 0x4000000u); /* 0x40000 cleared, 0x40000000 set, & 0xAF7FFFFF */
    put_area(img, PRIM, 0, 0, 320, 240);
    put_link(img, PRIM, OT(2));
    put8(img, o + F_SHADE, 0x80);
    put16(img, o + F_CX, 0x40 + (4 + 48 % 9));
    put16(img, o + F_CY, 0x60);
    put32(img, o + F_DRAW, t + 1);
    put8(img, o + F_B73, 0);
    put16(img, o + F_BE, 0);
    put8(img, o + F_COLOR, 5);
    put_sprt(img, PRIM + 0xC, 0x40, 0x60, 5, 0x30, 2); /* u0 = 6 * 12, v0 = 2 * 12 */
    put_area(img, PRIM + 0x20, 0x40, 0x50, 48, 24);
    put_link(img, PRIM + 0x20, OT(2));
    put32(img, PRIM + 0x2C, 0xE2E20004u); /* end double 2's own 8 bytes */
    put32(img, PRIM + 0x30, 0xE2E20004u ^ 0x04040404u);
    put_mode(img, PRIM + 0x34);
    put32(scr, SP70, K + PRIM + 0x40u);
    put32(img, W960, 8);
}
/* slot 0 at speed 0: a BREAK (the outer loop), a SPEED 3, the glyphs not drawn (flags 0x100000), the byte +0x71 negative */
static void in_zero(Case *c) {
    Slot *s = &c->s[0];

    in_base(c);
    s->flags = SGN | 0x100000u;
    s->cnt = 0;
    s->x = 0x11;
    s->y = 0x22;
    s->lineh = 1;
    s->colset = 7;
    s->layer = 0;
    s->wc = 1;
    s->hc = 1;
    s->b71 = -2;
    s->n = 8;
    s->text[0] = 0x10;
    s->text[1] = OPK(5);
    s->text[2] = 0x11;
    s->text[3] = OPK(3);
    s->text[4] = 3;
    s->text[5] = 0x12;
    s->text[6] = 0x13;
    s->text[7] = OPK(1);
}
static void w_zero(u8 *img, u8 *scr) {
    u32 o = R(0), t = K + TEXT;

    put32(img, A58, SGN | 0x8000000u);
    put32(img, B2C, 0xFFFFFFFEu); /* (s8)-2 << 0 */
    put16(img, o + F_B8, 0);
    put16(img, o + F_BA, 0);
    put8(img, o + F_SPEED, 3);
    put16(img, o + F_CNT, 3);      /* 0x10: -1, speed 0, sound; BREAK; 0x11: -1, 0; SPEED 3; 0x12: -1, speed 3: leaves */
    put32(img, o + F_W6C, t + 6);
    put32(img, o, SGN | 0x100000u); /* 0x40000000 set, & 0xAF7FFFFF */
    put_area(img, PRIM, 0, 0, 320, 240);
    put_link(img, PRIM, OT(0));
    put32(img, PRIM + 0xC, 0xD5D50000u); /* draw double 5's own 0x10 bytes (the BREAK) */
    put32(img, PRIM + 0x10, 0xD5D50000u ^ 0x04040404u);
    put32(img, PRIM + 0x14, 0xD5D50000u ^ 0x08080808u);
    put32(img, PRIM + 0x18, 0xD5D50000u ^ 0x0C0C0C0Cu);
    put8(img, o + F_SHADE, 3); /* 0x80, then the SPEED's draw double 3: its argument */
    put16(img, o + F_CX, 0x11);
    put16(img, o + F_CY, 0x23);
    put32(img, o + F_DRAW, t + 6);
    put8(img, o + F_B73, 0);
    put16(img, o + F_BE, 0);
    put8(img, o + F_COLOR, 7);
    put_area(img, PRIM + 0x1C, 0x11, 0x22, 12, 12);
    put_link(img, PRIM + 0x1C, OT(0));
    put_mode(img, PRIM + 0x28);
    put32(scr, SP70, K + PRIM + 0x34u);
    put32(img, W960, 8);
}

static const Row rows[] = {
    {"D_80098A58 & 0x400000: nothing", in_block1, w_none, 0, {{0}}},
    {"Frame_skip_scene_draw nonzero: nothing", in_block2, w_none, 0, {{0}}},
    {"five inactive slots", in_quiet, w_quiet, 0, {{0}}},
    {"slot 2: two glyphs and STOP at speed 0, buffer 1", in_two, w_two, 3, {{FTG_A008, 0x84, -1}, {EV_CMD, 1, 2}, {EV_DRAW, 1, 2}}},
    {"slot 4: the read stop, speed halved, end handler 2", in_four, w_four, 3, {{FTG_ENQ2, 0, -1}, {FTG_A008, 0x84, -1}, {EV_END, 2, 4}}},
    {"slot 0: BREAK, SPEED, hidden glyphs, negative +0x71", in_zero, w_zero, 5, {{FTG_A008, 0x84, -1}, {EV_CMD, 5, 0}, {EV_CMD, 3, 0}, {EV_DRAW, 5, 0}, {EV_DRAW, 3, 0}}},
};
#define NROWS ((unsigned)(sizeof(rows) / sizeof(rows[0])))

/* a row against the C (is_model 0) or the model: the whole image the row describes, and the calls (kind, double, slot) */
static int row_ok(const Row *r, int is_model) {
    static u8 img[PS1_RAM_SIZE], scr[PS1_SCRATCH_SIZE];
    static Log o;
    Case c;
    unsigned i;

    r->in(&c);
    setup(&c);
    memcpy(img, ps1ram, PS1_RAM_SIZE);
    memcpy(scr, g_scratch, PS1_SCRATCH_SIZE);
    r->want(img, scr);
    g_badfn = 0;
    run_one(&c, is_model, &o);
    if (memcmp(ps1ram, img, PS1_RAM_SIZE) != 0 || memcmp(g_scratch, scr, PS1_SCRATCH_SIZE) != 0 || g_badfn) {
        if (!g_wrong) {
            u32 d = image_diff(ps1ram, g_scratch, img, scr);

            fprintf(stderr, "Moji_run_windows: row '%s' (%s): differs at %s 0x%X\n", r->name, is_model ? "model" : "C", d > PS1_RAM_SIZE ? "scratchpad" : "ps1ram",
                    d > PS1_RAM_SIZE ? d - 1 - PS1_RAM_SIZE : d - 1);
        }
        return 0;
    }
    if (o.n != r->nev) {
        return 0;
    }
    for (i = 0; i < r->nev; i++) {
        if (o.e[i].kind != r->ev[i].kind || o.e[i].k != r->ev[i].k || o.e[i].rec != r->ev[i].rec) {
            return 0;
        }
    }
    return 1;
}

/* ---------- the seeded cases ---------- */
static u32 sr;
static u32 srand32(void) {
    sr = sr * 1103515245u + 12345u;
    return sr >> 8;
}
static u32 pick_flags(void) {
    static const u32 bits[] = {0x8000000u, 0x40000u, 0x40000000u, 0x20000000u, 0x10000000u, 0x100000u, 0x4000000u, 0x800000u, 0x400000u, 0x1u, 0x100u};
    u32 f = srand32() % 4u == 0 ? srand32() * 0x9E3779B9u : 0, k;

    for (k = 0; k < sizeof(bits) / sizeof(bits[0]); k++) {
        if (srand32() % 4u == 0) {
            f |= bits[k];
        }
    }
    if (srand32() % 5u != 0) {
        f |= SGN;
    } else {
        f &= ~SGN;
    }
    return f;
}
/* a text of whole tokens: glyphs and the eight commands (3, 4, 6, 7 take an argument byte); the last a STOP or a WAIT; the start and parse positions on token boundaries */
static void text(Slot *s) {
    u32 bound[TXTMAX];
    u32 nb = 0, n = 0, want = srand32() % 20u;

    while (n + 3 < TXTMAX && want-- > 0) {
        bound[nb++] = n;
        if (srand32() % 3u) {
            s->text[n++] = (u8)(srand32() % 0x84u);
        } else {
            u32 k = srand32() % 8u, m = srand32() % 13u;

            s->text[n++] = (u8)(OPK(k) + 8u * m);
            if (k == 3 || k == 4 || k == 6 || k == 7) {
                u32 a = srand32();

                s->text[n++] = (u8)(k == 3 ? (a % 3u ? a % 4u : a) : k == 6 ? (a % 2u ? a % 5u : a) : a);
            }
        }
    }
    bound[nb++] = n;
    s->text[n++] = (u8)(OPK(srand32() % 2u ? 1 : 2) + 8u * (srand32() % 13u));
    s->n = (u8)n;
    s->start = (u8)bound[srand32() % 2u ? 0 : srand32() % nb];
    {
        u32 j, k = 0;

        for (j = 0; j < nb; j++) {
            if (bound[j] >= s->start) {
                k++;
            }
        }
        k = srand32() % k;
        for (j = 0; j < nb; j++) {
            if (bound[j] >= s->start && k-- == 0) {
                s->pos = (u8)bound[j];
                break;
            }
        }
    }
}
static void seeded(Case *c) {
    u32 i;
    static const u16 pads[] = {0, 0x1000, 0xFFFF, 0xEFFF, 0x1001};

    memset(c, 0, sizeof(*c));
    c->a58 = srand32() % 8u == 0 ? 0x400000u | srand32() : srand32() % 2u ? srand32() * 0x9E3779B9u & ~0x400000u : srand32() % 0x80000u;
    c->a824 = srand32() % 10u == 0 ? srand32() | 1u : 0;
    c->b2c = srand32();
    c->n960 = srand32();
    c->pad26 = srand32() % 2u ? pads[srand32() % 5u] : (u16)srand32();
    c->pad2a = (u16)srand32();
    c->cdst = (u8)(srand32() % 2u ? (srand32() % 2u) * 0x20u : srand32());
    c->buf = (u8)(srand32() % 2u);
    c->seed = srand32() % 4u ? srand32() | 1u : 0;
    for (i = 0; i < 5; i++) {
        Slot *s = &c->s[i];
        u32 r = srand32();

        s->flags = pick_flags();
        s->cnt = (s16)(r % 3u == 0 ? (s32)(srand32() % 5u) - 1 : r % 3u == 1 ? (s16)srand32() : 1);
        s->idx = (s16)(srand32() % 3u ? i : srand32() % 24u);
        s->x = (u16)(srand32() % 2u ? srand32() % 0x200u : srand32());
        s->y = (u16)(srand32() % 2u ? srand32() % 0x100u : srand32());
        s->lineh = (u16)(srand32() % 2u ? srand32() % 20u : srand32());
        s->colset = (u8)(srand32() % 16u);
        s->layer = (u8)(srand32() % 4u);
        s->speed = (u8)(srand32() % 2u ? srand32() % 4u : srand32());
        s->endidx = (u8)(srand32() % 16u);
        s->wc = (u8)srand32();
        s->hc = (u8)srand32();
        s->b71 = (s8)srand32();
        text(s);
    }
}

#define NWRONG 20

/* Synthetic scripts, real command handlers. Intercept sound, drive, list
 * effects and branch requests. Use the model's RAM and scratch save. */
s32 Moji_cmd_84_wait_stop(MojiSlot *);
s32 Moji_cmd_87_wait_color(MojiSlot *);
s32 Moji_cmd_9F_wait_button(MojiSlot *);
s32 Moji_cmd_A4_wait_frames(MojiSlot *);
s32 Moji_cmd_C8_add_price_zenny(MojiSlot *);
s32 Moji_cmd_9A_sce_flag_set(MojiSlot *);
s32 Moji_cmd_86_newline(MojiSlot *);
s32 Moji_cmd_8A_speed(MojiSlot *);
s32 Moji_cmd_A1_set_bit29(MojiSlot *);
s32 Moji_cmd_DC_list_choice_answer(MojiSlot *);
s32 Moji_cmd_E2_answer_branch(MojiSlot *);
s32 __real_Moji_start_slot_message(s32, u32, s32);
void Moji_draw_skip1(MojiSlot *);
void Moji_draw_skip2(MojiSlot *);
void Moji_draw_skip3(MojiSlot *);
void __real_Sce_flag_set(u32);
s32 __real_Game_zenny_add(s32, s32, s32);

static const Ps1FnEntry mash_entries[] = {
    E_(0, Moji_cmd_84_wait_stop), E_(1, Moji_cmd_9F_wait_button),
    E_(2, Moji_cmd_A4_wait_frames), E_(3, Moji_cmd_C8_add_price_zenny),
    E_(4, Moji_cmd_9A_sce_flag_set), E_(5, Moji_cmd_97_choice_select),
    E_(6, Moji_draw_skip1), E_(7, Moji_draw_skip3),
    E_(8, Moji_draw_skip2), E_(9, Moji_cmd_CE_name_entry),
    E_(10, Moji_cmd_E9_number_entry), E_(11, Moji_cmd_86_newline),
    E_(12, Moji_cmd_8A_speed), E_(13, Moji_cmd_A1_set_bit29),
    E_(14, Moji_cmd_DC_list_choice_answer), E_(15, Moji_cmd_E2_answer_branch),
    E_(16, Moji_cmd_87_wait_color)
};
static const char *const mash_names[] = {"stop", "button", "delay", "price", "flag", "choice", "one", "three",
                                         "two", "name", "number", "newline", "speed", "silent", "list", "branch", "page"};
static const Ps1FnTable mash_table = {mash_entries, mash_names, 17, NULL, 0};
static unsigned cuts;

static long long mash_call(int kind, long long a, long long b, long long c) {
    if (kind == FTG_DA8C)
        __real_Sce_flag_set((u32)a);
    else if (kind == FTG_43294)
        (void)__real_Game_zenny_add((s32)a, (s32)b, (s32)c);
    else if (kind == FTG_ENQ2) {
        FT_CHECK(a == 0 && b == 1 && c == 0);
        cuts++;
    } else {
        FT_CHECK(kind == FTG_A008 || kind == FTG_4327C || kind == FTG_63F28 || kind == FTG_5382C);
    }
    return 0;
}

static MojiSlot *mash_box(const u8 *script, unsigned size, u32 flags) {
    static const u8 ops[] = {0x84, 0x9f, 0xa4, 0xc8, 0x9a, 0x97, 0xce, 0xe9, 0x86, 0x8a, 0xa1, 0xdc, 0xe2, 0x87};
    static const u8 draws[] = {7, 6, 7, 6, 7, 7, 8, 8, 6, 7, 6, 6, 8, 7};
    Case c;
    in_base(&c);
    c.cdst = 0x20;
    c.s[0].flags = SGN | flags;
    c.s[0].cnt = 3;
    c.s[0].speed = 3;
    c.s[0].n = size;
    memcpy(c.s[0].text, script, size);
    setup(&c);
    for (unsigned i = 0; i < sizeof(ops); i++) {
        wr32(TCMD + 4 * ops[i], FA(i < 6 ? i : i + 3));
        wr32(TDRW + 4 * ops[i], FA(draws[i]));
    }
    wr32(0x98af4, 15); /* current price */
    wr32(0xc1b2c, 40); /* zenny */
    wr8(0xbe378, 0);   /* first eight scenario flags */
    cuts = 0;
    return (MojiSlot *)(ps1ram + REC);
}

static void mash_frame(u16 held, u16 edge) {
    wr16(PAD26, held);
    wr16(PAD2A, edge);
    wsp32(SP70, K + PRIM);
    Moji_run_windows();
}

static void mash_prompt(u8 op, int move) {
    /* Six three-byte cells before the command. The choice falls through
     * via its single FF entry. All three answers lead to a button wait. */
    u8 script[22] = {1};
    script[18] = op;
    script[19] = op == 0xce ? 1 : op == 0xe9 ? 6 : 0;
    script[20] = op == 0x97 ? 0xff : 0x9f;
    script[21] = 0x9f;
    MojiSlot *r = mash_box(script, sizeof(script), 0);
    r->w74 = K + TEXT + 64;
    r->b72 = 1;
    wr8(0x989d4, 0);
    for (int i = 0; i < 10; i++)
        wr8(0x8d028 + i, 1 + i);
    wr8(0x8d0ac, 1);
    wr8(0x8d0ad, 2);
    r->w6C++; /* first glyph already printed */
    mash_frame(0x4000, 0x4000);
    FT_CHECK((u32)r->w6C == K + TEXT + 18 && (r->flags & 0x1000000));
    r->w48 = r->w6C; /* omit the editable cells from the synthetic draw list */
    if (op == 0xe9)
        r->h86 = 1; /* a nonzero digit that CROSS can accept */
    for (int i = 1; i <= 24; i++) {
        u16 key = i % 4 ? 0 : 0x4000;
        mash_frame(key, key);
        FT_CHECK((u32)r->w6C == K + TEXT + 18 && !(r->pad.h.hBA & 0xf000));
    }
    for (int i = 0; i < 16; i++)
        mash_frame(0x4000, 0);
    mash_frame(0, 0);
    mash_frame(0x4000, 0x4000);
    FT_CHECK((u32)r->w6C == K + TEXT + 18);
    if (move) {
        mash_frame(0x10, 0x10);
        FT_CHECK(r->pad.h.hBA == 0x10);
    } else {
        for (int i = 0; i < 14; i++)
            mash_frame(0, 0);
        mash_frame(0x4000, 0x4000);
        FT_CHECK((u32)r->w6C == K + TEXT + 18);
        for (int i = 0; i < 15; i++)
            mash_frame(0, 0);
    }
    mash_frame(0x4000, 0x4000);
    FT_CHECK((u32)r->w6C == K + TEXT + (op == 0x97 ? 21 : 20) && r->cnt == 9);
}

static int mash_list(u8 op) {
    const u8 list[] = {op, 3, 0, 3, 0};
    const u8 description[] = {0xa1, 1, 2, 3, 0x9f};
    MojiSlot *slots = mash_box(list, sizeof(list), 0);
    int delivered = 1;
    pc_mash_text_enable(1);
    slots[0].flags = 0;
    memcpy(ps1ram + TEXT + 0x300, description, sizeof(description));
    __real_Moji_start_slot_message(1, K + TEXT, 0xff);
    wr8(0x9899c, 0); /* no scroll, first item in both lists */
    wr8(0x989d4, 0);
    wr8(0xbe2f8, 1);
    wr8(0xb5600, 1);
    wr8(0xb5604, 1);
    wr8(0xbb8b9, 0);
    slots[1].b79 = 0;
    /* Keep the list ready for either edge. As in the list draw handlers,
     * restart slot 3 before it gets to process this pass's pad. */
    for (int i = 0; i <= 3; ++i) {
        u16 key = i == 0 ? 0x4000 : i == 3 ? 0x1000 : 0;
        wr32(A58, 0); /* consume E2's answer and rearm window 1 */
        slots[1].flags |= 0x01000000;
        slots[1].cnt = 0;
        __real_Moji_start_slot_message(3, K + TEXT + 0x300, 0xff);
        mash_frame(key, key);
        if (!i)
            FT_CHECK(rd32(A58) & (op == 0xdc ? 0x40000000 : 0x20000));
        if (slots[1].pad.h.hBA != key)
            delivered = 0;
        if (!i)
            FT_CHECK((u32)slots[3].w6C == K + TEXT + 0x302);
    }
    /* Leave the message running this time. A mash finishes it and
     * protects the list against the next tap. */
    __real_Moji_start_slot_message(3, K + TEXT + 0x300, 0xff);
    mash_frame(0, 0);
    mash_frame(0x2000, 0x2000);
    FT_CHECK((u32)slots[3].w6C == K + TEXT + 0x304 && slots[3].cnt == 9);
    mash_frame(0, 0);
    mash_frame(0x4000, 0x4000);
    FT_CHECK(!slots[1].pad.h.hBA);
    return delivered;
}

static void mash_tests(void) {
    static const u8 talk[] = {1, 2, 3, 0x9f, 4};
    static const u8 shop[] = {1, 0xc8, 2, 0x9f, 4};
    static const u8 choice[] = {1, 2, 0x97, 0};
    static const u8 line[] = {1, 0x86, 0x8a, 6, 0, 0x9a, 3, 0, 1, 2, 0x9f};
    static const u8 starts[] = {1, 2, 5};
    static const u8 pages[] = {1, 0x87, 0, 0, 2, 3, 0x9f};
    static const u8 inline_ops[] = {0x90, 0x91, 0x9c, 0xa0, 0xba, 0xc1, 0xd0, 0xda};
    static const u8 holds[] = {0x84, 0x87, 0x8b, 0x9d, 0x9f, 0xa4, 0x8d, 0x8f, 0xa5, 0xa8,
                               0xb2, 0xb3, 0x97, 0xe8, 0xea, 0xd9, 0xdc, 0xce, 0xe9, 0xad, 0xb7};
    static const u8 voice[] = {1, 0x9a, 3, 0, 2, 0x84, 12, 0};
    static const u8 delay[] = {0xa4, 10, 0, 1, 0x9f};
    MojiSlot *r;
    pc_r4_install(&mash_table);
    ft_gen_hook = mash_call;
    FT_CHECK(mash_list(0xdc));
    FT_CHECK(mash_list(0xe2));
    pc_mash_text_enable(1);
    r = mash_box(pages, sizeof(pages), 0);
    r->w6C++;
    mash_frame(0, 0);
    FT_CHECK((u32)r->w48 == K + TEXT + 4 && r->w6C == r->w48 && r->cnt == 5);
    mash_frame(0, 0);
    FT_CHECK(r->w6C == r->w48 && r->cnt == 4);
    mash_frame(0x4000, 0x4000);
    FT_CHECK((u32)r->w6C == K + TEXT + 6 && r->cnt == 9);
    for (unsigned key = 0x1000; key <= 0x8000; key <<= 1) {
        r = mash_box(talk, sizeof(talk), 0);
        r->w6C++;
        mash_frame(key, key);
        FT_CHECK((u32)r->w6C == K + TEXT + 3 && r->cnt == 9 && r->speed == 3);
        mash_frame(0, 0);
        mash_frame(key, key);
        FT_CHECK((u32)r->w6C == K + TEXT + 4 && !(r->flags & 0x1000000));
    }
    r = mash_box(shop, sizeof(shop), 0);
    r->w6C++;
    mash_frame(0x2000, 0x2000);
    FT_CHECK(rd32(0xc1b2c) == 55 && r->cnt == 9);
    mash_frame(0, 0);
    mash_frame(0x4000, 0x4000);
    FT_CHECK(rd32(0xc1b2c) == 55 && (u32)r->w6C == K + TEXT + 4);
    r = mash_box(choice, sizeof(choice), 0);
    r->w6C++;
    mash_frame(0x4000, 0x4000);
    FT_CHECK((u32)r->w6C == K + TEXT + 2 && !r->pad.h.hBA && r->cnt == 4);
    for (int i = 0; i < 8; i++)
        mash_frame(0, 0);
    FT_CHECK((u32)r->w6C == K + TEXT + 2 && (r->flags & 0x1000000));
    for (int move = 0; move <= 1; move++) {
        mash_prompt(0x97, move);
        mash_prompt(0xce, move);
        mash_prompt(0xe9, move);
    }
    for (unsigned i = 0; i < sizeof(starts); i++) {
        unsigned start = starts[i];
        r = mash_box(line, sizeof(line), 0);
        r->w6C += start;
        mash_frame(0x4000, 0x4000);
        FT_CHECK((u32)r->w6C == K + TEXT + 10 && r->cnt == 9);
        FT_CHECK(r->speed == (start == 5 ? 3 : 6) && rd8(0xbe378) == 0x10);
    }
    for (unsigned i = 0; i < sizeof(inline_ops); i++) {
        u8 script[] = {1, inline_ops[i]};
        r = mash_box(script, sizeof(script), 0);
        r->cnt = 0; /* freshly restarted description */
        r->pad.h.hBA = 0x4000;
        FT_CHECK(!pc_mash_begin(r).printing);
        r->w6C++;
        FT_CHECK(pc_mash_begin(r).printing);
    }
    for (unsigned i = 0; i < sizeof(holds); i++) {
        u8 script[] = {1, holds[i]};
        r = mash_box(script, sizeof(script), 0);
        r->w6C++;
        r->pad.h.hBA = 0xf020;
        PcMashPass pass = pc_mash_begin(r);
        FT_CHECK(!pass.printing && pass.remaining == ~0u);
        FT_CHECK(!pc_mash_step(&pass, r) && r->pad.h.hBA == 0x20);
    }

    r = mash_box(talk, sizeof(talk), 0x08000000);
    mash_frame(0x4000, 0x4000);
    FT_CHECK(r->cnt == 2);
    r = mash_box(talk, sizeof(talk), 0);
    mash_frame(0xfff, 0xfff);
    mash_frame(0x4000, 0);
    FT_CHECK(r->cnt == 1 && (u32)r->w6C == K + TEXT);
    r = mash_box(delay, sizeof(delay), 0x40000);
    r->speed = 0;
    mash_frame(0, 0);
    mash_frame(0x8000, 0x8000);
    FT_CHECK(cuts == 1 && (u32)r->w6C == K + TEXT + 3 && r->cnt == 0);

    /* Watch the voiced line to its natural close, then repeat with edges.
     * Compare all RAM except the clock, pad, window and display scratch. */
    for (int fast = 0; fast <= 1; fast++) {
        r = mash_box(voice, sizeof(voice), 0x40000);
        r->w6C++;
        for (int i = 0; i < 40 && (r->flags & SGN); i++) {
            u16 key = fast && (i == 0 || i == 2) ? 0x2000 : 0;
            mash_frame(key, key);
            if (fast && i == 0)
                FT_CHECK(cuts == 1 && !(r->flags & 0x40000) && r->cnt == 11);
        }
        FT_CHECK(!(r->flags & SGN) && (u32)r->w6C == K + TEXT + 8 && cuts == 1);
        FT_CHECK(rd8(0xbe378) == 0x10);
        if (!fast) {
            memcpy(ram_model, ps1ram, PS1_RAM_SIZE);
        } else {
            memcpy(ram_model + W960, ps1ram + W960, 4);
            memcpy(ram_model + PAD26, ps1ram + PAD26, 2);
            memcpy(ram_model + PAD2A, ps1ram + PAD2A, 2);
            memcpy(ram_model + REC + 0xb8, ps1ram + REC + 0xb8, 4);
            memcpy(ram_model + DB + 0x70, ps1ram + DB + 0x70, 16);
            memcpy(ram_model + PRIM, ps1ram + PRIM, 128);
            FT_CHECK(!memcmp(ram_model, ps1ram, PS1_RAM_SIZE));
        }
    }
    pc_mash_text_enable(0);
    ft_gen_hook = NULL;
}

void functest_Moji_run_windows(void) {
    static const char *const what = "Moji_run_windows";
    unsigned i, n, w, ncases = 0;
    Case c;

    memcpy(ram_save, ps1ram, PS1_RAM_SIZE);
    memcpy(sp_save, g_scratch, PS1_SCRATCH_SIZE);
    pc_r4_install(&r4_t);
    sr = 0x53B40u;
    for (i = 0; i < PS1_RAM_SIZE; i += 4) {
        u32 x = srand32() * 0x9E3779B9u ^ srand32();

        memcpy(base_ram + i, &x, 4);
    }
    for (i = 0; i < PS1_SCRATCH_SIZE; i += 4) {
        u32 x = srand32() * 0x85EBCA6Bu ^ srand32();

        memcpy(base_scr + i, &x, 4);
    }

    /* the rows: the model and the C each equal the hand-written expectation */
    for (i = 0; i < NROWS; i++) {
        int okm = row_ok(&rows[i], 1), okc = row_ok(&rows[i], 0);

        if (!okm || !okc) {
            fprintf(stderr, "Moji_run_windows: literal row '%s': model %s, C %s\n", rows[i].name, okm ? "ok" : "differs", okc ? "ok" : "differs");
        }
        RK(okm);
        RK(okc);
    }

    /* the image compare is itself checked: a changed byte is seen wherever it is */
    {
        static Log m;
        static const u32 offs[] = {REC, R(4) + RSZ - 1u, A58, B2C, W960, PRIM, OT(3), TEXT, 0x1000u, PS1_RAM_SIZE - 1u};

        rows[3].in(&c);
        run_one(&c, 1, &m);
        memcpy(ram_model, ps1ram, PS1_RAM_SIZE);
        memcpy(sp_model, g_scratch, PS1_SCRATCH_SIZE);
        for (i = 0; i < sizeof(offs) / sizeof(offs[0]); i++) {
            ram_model[offs[i]] ^= 0x10;
            RK(image_diff(ps1ram, g_scratch, ram_model, sp_model) == offs[i] + 1);
            ram_model[offs[i]] ^= 0x10;
        }
        sp_model[SP70] ^= 1;
        RK(image_diff(ps1ram, g_scratch, ram_model, sp_model) == PS1_RAM_SIZE + SP70 + 1);
        sp_model[SP70] ^= 1;
        RK(image_diff(ps1ram, g_scratch, ram_model, sp_model) == 0);
    }

    /* the model-only controls: each flawed model must be rejected by a literal row or by a seeded case against the C */
    for (w = 1; w <= NWRONG; w++) {
        unsigned rej_row = 0, rej_seed = 0;

        g_wrong = (int)w;
        for (i = 0; i < NROWS; i++) {
            if (!row_ok(&rows[i], 1)) {
                rej_row++;
            }
        }
        sr = 0xB40u + w * 7919u;
        for (i = 0; i < 3000u && rej_seed == 0; i++) {
            seeded(&c);
            if (differ(&c, "flawed")) {
                rej_seed++;
            }
        }
        g_wrong = 0;
        if (rej_row + rej_seed == 0) {
            fprintf(stderr, "Moji_run_windows: flawed model %u not rejected\n", w);
        }
        RK(rej_seed > 0);
    }
    g_wrong = 0;

    /* the seeded sweep: C == model on the whole image and the log, the paths counted */
    sr = 0x5B40u;
    n = 5000;
    for (i = 0; i < n; i++) {
        seeded(&c);
        g_count = 1;
        RK(!differ(&c, "seeded"));
        g_count = 0;
        ncases++;
    }
    if (getenv("FT_COUNTS") != NULL) {
        fprintf(stderr, "Moji_run_windows paths:");
        for (i = 0; i < 21; i++) {
            fprintf(stderr, " %u", g_seen[i]);
        }
        fprintf(stderr, "\n");
    }
    for (i = 0; i < 21; i++) {
        if (g_seen[i] <= 20u) {
            fprintf(stderr, "Moji_run_windows: path %u reached %u times\n", i, g_seen[i]);
        }
        RK(g_seen[i] > 20u);
    }
    printf("Moji_run_windows: %u literal rows, %u seeded cases, %u flawed models rejected\n", NROWS, ncases, NWRONG);

    mash_tests();
    FT_CHECK(fx_fail == 0);
    memcpy(ps1ram, ram_save, PS1_RAM_SIZE);
    memcpy(g_scratch, sp_save, PS1_SCRATCH_SIZE);
    FT_CHECK(!memcmp(ps1ram, ram_save, PS1_RAM_SIZE));
    FT_CHECK(!memcmp(g_scratch, sp_save, PS1_SCRATCH_SIZE));
    pc_r4_install(NULL);
    ft_gen_hook = NULL;
    cur = NULL;
}
