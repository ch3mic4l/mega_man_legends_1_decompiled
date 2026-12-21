/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, expected byte values, matrix words and queue addresses derived by hand from the asm; the sine
 * table is a formula of ours written to the symbol's address in `ps1ram`. */
/* Equivalence test of `Actor_turn_by_buttons` (MATCHING since m7-farmperm3) (src/main/actor_actions.c): the turn-by-buttons step of an actor record. The asm is read from Actor_turn_by_buttons.s of the
 * matching build's split (0xBC bytes; a1 = (s16)idx << 3 added to the record, the registers a2 = the record, a3 = the halfword +0x11C, a0 = the row's mask +0x148 + idx * 8,
 * a1 = the row's select +0x14A + idx * 8):
 *
 *   - held = the halfword +0x11C; v1 = held & mask (the row's first halfword, loaded AFTER held and before any store); v1 == 0 or v1 == mask: the halfword +0x48 = 0 and nothing else;
 *   - otherwise, with (held & select) nonzero: +0x48 = -0x140 and, only when (held & (+0x128 | +0x12A)) is zero, +0xB4 = 0x40; with it zero: +0x48 = 0x140 and, only when
 *     (held & (+0x128 | +0x12A)) is zero, +0xB4 = -0x40 (the +0x48 store is in the delay slot, so it is made in every case);
 *   - then Actor_move_local(rec, the halfword +0x44, 0, the halfword +0x48 as it now is) in every case.
 * Actor_move_local runs for real (angle +0x56 - +0x116, the vector (+0x48, 0, +0x44) through Actor_move_by_heading -> RotMatrixY / ApplyMatrixLV of the libgte HLE reading the quarter-wave
 * table D_80092348, zero in the test's RAM: the test writes the formula 4096 * sin(2 pi i / 4096) there; the table is part of the initialised baseline and of the checked image,
 * and the original contents come back at the end).
 *
 * Expectations: (1) the literal rows `fixtures`: the complete image (the record's 0x600 bytes, the two 8-byte windows of the extreme rows, the first three queue slots and the slot at
 * the sentinel, the write pointer Sound_queue_tail and all 64 GTE registers) = the initial snapshot plus only the changes listed by hand (`out`). The position move at angle 0: the words
 * +0x1C, +0x20, +0x24 (0x10000, 0x20000, 0x18000 in the base) change by (vx << 12, 0, -(vz << 12)) with vx = +0x48, vz = +0x44; at 0x400 by (-vz << 12, 0, -vx << 12); at 0x800 by
 * (-vx << 12, 0, vz << 12); a negative +0x44 adds the half turn of Offset_rotate_y; +0x14..+0x18 = (v >> 16) + ((v >> 15) & 1); every component is a multiple of 8 so IR1..3, MAC1..3,
 * IRGB, ORGB and FLAG end as zeros and the control registers 0..4 as the rotation matrix. (2) `model()`, the asm instruction by instruction, calling the same real Actor_move_local;
 * for every row model == literal == C. The collateral-store control (`fi_control`), the stray-store controls over the whole of `ps1ram` and the scratchpad (the table's first, middle
 * and last byte included), and the model-only controls (`model_wrong` 1..N, each rejected by the actual row runner). Seeded random cases with the paths counted. Two states are kept:
 * the original machine state (`orig_*`, before the test touched anything: the final check) and the initialised baseline (`base_*`: the original plus the sine table, what every recovery
 * returns to). The whole of `ps1ram` (the table too) and the scratchpad is compared with the baseline after every model and every C run (outside the record, queue and GTE windows), the
 * table also as part of the image snapshot; a run that left a byte changed gets the whole baseline restored. */
#define CH_LEN 0x600u
#include "chain.h"
#include "actorhelpers.h"

#include "gte_state.h"
#include "memmap.h"

#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

void Actor_turn_by_buttons(u8 *rec, s16 idx);

extern s16 D_80092348[1025]; /* libgte's quarter-wave table: zero in the test's RAM until filled */

#define TAB_OFF 0x00092348u /* D_80092348 */
#define TAB_LEN (1025u * 2u)
#define TAB_WIN ((TAB_LEN + 3u) & ~3u) /* the table's snapshot window: 2 bytes of the next object padding it to a word */
#define QBASE 0x000BE4F8u
#define QSENT 0x000BE6D8u
#define QPTR 0x00098938u
#define QLEN 0x3Cu
#define QELEN 0x14u
#define LO_OFF (CH_REC + 0x148u - 0x40000u) /* the row of idx = -0x8000 */
#define HI_OFF (CH_REC + 0x148u + 0x3FFF8u) /* the row of idx = 0x7FFF */
#define XLEN 8u

typedef struct {
    u8 rec[CH_LEN];
    u8 lo[XLEN];
    u8 hi[XLEN];
    u8 q[QLEN];
    u8 qe[QELEN];
    u8 tab[TAB_WIN]; /* the sine table: an input of the move, never an output */
    u32 qptr;
    u32 gte[64];
} Img;
_Static_assert(sizeof(Img) == CH_LEN + 2 * XLEN + QLEN + QELEN + TAB_WIN + 4 + 256, "Img has no padding");

static void img_get(Img *m) {
    memcpy(m->rec, rec_at(0), CH_LEN);
    memcpy(m->lo, ps1ram + LO_OFF, XLEN);
    memcpy(m->hi, ps1ram + HI_OFF, XLEN);
    memcpy(m->q, ps1ram + QBASE, QLEN);
    memcpy(m->qe, ps1ram + QSENT, QELEN);
    memcpy(m->tab, ps1ram + TAB_OFF, TAB_WIN);
    memcpy(&m->qptr, ps1ram + QPTR, 4);
    pc_gte_get_regs(m->gte);
}
static void img_put(const Img *m) {
    memcpy(rec_at(0), m->rec, CH_LEN);
    memcpy(ps1ram + LO_OFF, m->lo, XLEN);
    memcpy(ps1ram + HI_OFF, m->hi, XLEN);
    memcpy(ps1ram + QBASE, m->q, QLEN);
    memcpy(ps1ram + QSENT, m->qe, QELEN);
    /* m->tab is not written back: the table only ever changes by a defect, and restore_base() puts the baseline's back */
    memcpy(ps1ram + QPTR, &m->qptr, 4);
    pc_gte_set_regs(m->gte);
}

typedef struct {
    u32 lo, len;
} Win;
static const Win RWIN[] = {{QPTR, 4}, {QBASE, QLEN}, {QSENT, QELEN}, {LO_OFF, XLEN}, {CH_REC, CH_LEN}, {HI_OFF, XLEN}}; /* ascending, disjoint: the table is not one, it is compared like the rest */
#define NRWIN (sizeof(RWIN) / sizeof(RWIN[0]))
static u8 orig_ram[PS1_RAM_SIZE], orig_sp[PS1_SCRATCH_SIZE]; /* the machine state before the test touched anything (the final check) */
static u8 base_ram[PS1_RAM_SIZE], base_sp[PS1_SCRATCH_SIZE]; /* the initialised baseline: the original plus the sine table (what every recovery returns to) */
static u32 tab_hash;                                         /* FNV-1a of the table's window in the baseline */
static int g_dirty;

static u32 table_hash(void) {
    u32 h = 0x811C9DC5u, k;

    for (k = 0; k < TAB_WIN; k++)
        h = (h ^ ps1ram[TAB_OFF + k]) * 0x01000193u;
    return h;
}

static int outside_diff(u32 *off) {
    u32 pos = 0, i, k;

    for (i = 0; i <= NRWIN; i++) {
        u32 end = i < NRWIN ? RWIN[i].lo : PS1_RAM_SIZE;

        if (end > pos && memcmp(ps1ram + pos, base_ram + pos, end - pos) != 0) {
            for (k = pos; k < end; k++)
                if (ps1ram[k] != base_ram[k]) {
                    *off = k;
                    return 1;
                }
        }
        if (i < NRWIN)
            pos = RWIN[i].lo + RWIN[i].len;
    }
    if (memcmp(g_scratch, base_sp, PS1_SCRATCH_SIZE) != 0) {
        for (k = 0; k < PS1_SCRATCH_SIZE; k++)
            if (g_scratch[k] != base_sp[k]) {
                *off = k;
                return 2;
            }
    }
    return 0;
}
static void restore_base(void) {
    memcpy(ps1ram, base_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, base_sp, PS1_SCRATCH_SIZE);
    FT_CHECK(table_hash() == tab_hash); /* the recovery brought the initialised table back, not the original machine's */
}

static int model_wrong;
typedef struct {
    int zero, full, hit, selmiss, b4set, b4skip, idx_neg, idx_big, call;
} Stat;

/* the asm: a2 = the record, a3 = held, a0 = the mask, a1 = the select */
static void model(u8 *r, s16 idx, Stat *st) {
    s32 off, v0, v1, a0, a1, a3, v3;
    u8 *row;

    off = (s32)(s16)idx;
    if (model_wrong == 4)
        off = (s32)(u16)idx;
    off = model_wrong == 3 ? off * 4 : off * 8;
    row = r + off;
    a3 = (s32)rd16u(r + 0x11C); /* PS1-layout */
    if (model_wrong == 8)
        a3 &= 0xFF;
    a0 = (s32)rd16u(row + 0x148); /* PS1-layout */
    a1 = (s32)rd16u(row + 0x14A); /* PS1-layout */
    if (model_wrong == 2)
        a1 = a0;
    v0 = a3 & 0xFFFF;
    v1 = v0 & a0;
    if (idx < 0)
        st->idx_neg++;
    if (idx > 0x100 || idx < -0x100)
        st->idx_big++;
    if (v1 == 0) {
        st->zero++;
        goto L_1B8;
    }
    if (v1 == a0 && model_wrong != 6) {
        st->full++;
        goto L_1B8;
    }
    st->hit++;
    v0 = v0 & a1;
    if (v0 == 0)
        goto L_190;
    v3 = model_wrong == 7 ? -0x120 : -0x140;
    v0 = (s32)rd16u(r + 0x128); /* PS1-layout */
    a0 = (s32)rd16u(r + 0x12A); /* PS1-layout */
    v0 |= a0;
    v0 = a3 & v0;
    wr16(r, 0x48, (u32)v3);
    if (v0 != 0 && model_wrong != 5) {
        st->b4skip++;
        goto L_1BC;
    }
    st->b4set++;
    wr16(r, 0xB4, model_wrong == 1 ? (u32)-0x40 : 0x40);
    goto L_1BC;
L_190:
    st->selmiss++;
    v0 = (s32)rd16u(r + 0x128); /* PS1-layout */
    a0 = (s32)rd16u(r + 0x12A); /* PS1-layout */
    v3 = 0x140;
    v0 |= a0;
    v0 = a3 & v0;
    wr16(r, 0x48, (u32)v3);
    if (v0 != 0 && model_wrong != 5) {
        st->b4skip++;
        goto L_1BC;
    }
    st->b4set++;
    wr16(r, 0xB4, model_wrong == 1 ? 0x40 : (u32)-0x40);
    goto L_1BC;
L_1B8:
    wr16(r, 0x48, 0);
L_1BC:
    st->call++;
    {
        s32 a2 = model_wrong == 10 ? 1 : 0;
        s32 s44, s48;

        s44 = rd16s(r + 0x44); /* PS1-layout */ /* the asm: lh a1,0x44 then lh a3,0x48, in this order */
        s48 = rd16s(r + 0x48); /* PS1-layout */
        Actor_move_local(r, (s16)s44, (s16)a2, (s16)s48);
    }
}

typedef struct {
    u16 off;
    u8 n;
    u32 v;
} St;
#define B(o, v) {(o), 1, (v)}
#define H(o, v) {(o), 2, (v)}
#define W(o, v) {(o), 4, (v)}

typedef struct {
    const char *name;
    s16 idx;
    u16 held;
    St in[12];
    St out[14];
    u32 lo, hi; /* the words planted at the two extreme rows: mask | select << 16 (0: not planted) */
    int lv;     /* the position move ran: 1 angle 0, 2 angle 0x400, 3 angle 0x800 */
} Fx;

static const u32 rt_words[3][5] = {
    {0x1000, 0, 0x1000, 0, 0x1000},
    {0, 0x1000, 0x1000, 0xF000, 0},
    {0xF000, 0, 0x1000, 0, 0xFFFFF000u},
};

/* the base position (0x10000, 0x20000, 0x18000) refreshed into +0x14..: 1, 2, 2 */
#define POS0 H(0x14, 1), H(0x16, 2), H(0x18, 2)
/* the move by vx = -0x140 at angle 0: x = 0x10000 - 0x140000 = 0xFFED0000, H = -0x13 */
#define XM H(0x14, 0xFFED), H(0x16, 2), H(0x18, 2), W(0x1C, 0xFFED0000)
/* the move by vx = +0x140 at angle 0: x = 0x150000 */
#define XP H(0x14, 0x0015), H(0x16, 2), H(0x18, 2), W(0x1C, 0x00150000)

static const Fx fixtures[] = {
    {.name = "idx 0: partial match, select hit: +0x48 = -0x140, +0xB4 = 0x40, x - 0x140000",
     .idx = 0, .held = 0x40, .in = {H(0x148, 0xC0), H(0x14A, 0x40)}, .out = {H(0x48, 0xFEC0), H(0xB4, 0x40), XM}, .lv = 1},
    {.name = "idx 0: select miss: +0x48 = 0x140, +0xB4 = -0x40, x + 0x140000",
     .idx = 0, .held = 0x40, .in = {H(0x148, 0xC0), H(0x14A, 0x80)}, .out = {H(0x48, 0x0140), H(0xB4, 0xFFC0), XP}, .lv = 1},
    {.name = "idx 0: held & mask == mask (0xC0): +0x48 = 0",
     .idx = 0, .held = 0xC0, .in = {H(0x148, 0xC0), H(0x14A, 0x40), H(0xB4, 0x1234)}, .out = {H(0x48, 0), POS0}, .lv = 1},
    {.name = "idx 0: held & mask == 0: +0x48 = 0, +0xB4 kept",
     .idx = 0, .held = 0x40, .in = {H(0x148, 0x80), H(0x14A, 0x40), H(0xB4, 0x1234)}, .out = {H(0x48, 0), POS0}, .lv = 1},
    {.name = "idx 0: mask 0 (nothing can match): +0x48 = 0",
     .idx = 0, .held = 0xFFFF, .in = {H(0x148, 0), H(0x14A, 0xFFFF)}, .out = {H(0x48, 0), POS0}, .lv = 1},
    {.name = "idx 0: held = 0 (mask 0xC0): +0x48 = 0",
     .idx = 0, .held = 0, .in = {H(0x148, 0xC0), H(0x14A, 0x40)}, .out = {H(0x48, 0), POS0}, .lv = 1},
    {.name = "idx 0: select hit, held meets +0x128 (0x40): +0x48 = -0x140, +0xB4 kept",
     .idx = 0, .held = 0x40, .in = {H(0x148, 0xC0), H(0x14A, 0x40), H(0x128, 0x40), H(0xB4, 0x1234)}, .out = {H(0x48, 0xFEC0), XM}, .lv = 1},
    {.name = "idx 0: select hit, held meets +0x12A (0x40): +0x48 = -0x140, +0xB4 kept",
     .idx = 0, .held = 0x40, .in = {H(0x148, 0xC0), H(0x14A, 0x40), H(0x12A, 0x40), H(0xB4, 0x1234)}, .out = {H(0x48, 0xFEC0), XM}, .lv = 1},
    {.name = "idx 0: select miss, held meets +0x128: +0x48 = 0x140, +0xB4 kept",
     .idx = 0, .held = 0x40, .in = {H(0x148, 0xC0), H(0x14A, 0x80), H(0x128, 0x40), H(0xB4, 0x1234)}, .out = {H(0x48, 0x0140), XP}, .lv = 1},
    {.name = "idx 0: select miss, held meets +0x12A: +0x48 = 0x140, +0xB4 kept",
     .idx = 0, .held = 0x40, .in = {H(0x148, 0xC0), H(0x14A, 0x80), H(0x12A, 0x40), H(0xB4, 0x1234)}, .out = {H(0x48, 0x0140), XP}, .lv = 1},
    {.name = "idx 0: +0x128 and +0x12A elsewhere (0x20, 0x10), held 0x40: +0xB4 set",
     .idx = 0, .held = 0x40, .in = {H(0x148, 0xC0), H(0x14A, 0x40), H(0x128, 0x20), H(0x12A, 0x10), H(0xB4, 0x1234)}, .out = {H(0x48, 0xFEC0), H(0xB4, 0x40), XM}, .lv = 1},
    {.name = "idx 1: the row +0x150/+0x152 hits, the decoy row 0 misses",
     .idx = 1, .held = 0x40, .in = {H(0x148, 0), H(0x150, 0xC0), H(0x152, 0x40)}, .out = {H(0x48, 0xFEC0), H(0xB4, 0x40), XM}, .lv = 1},
    {.name = "idx 1: the row +0x150 misses, the decoy row 0 would hit",
     .idx = 1, .held = 0x40, .in = {H(0x148, 0xC0), H(0x14A, 0x40), H(0x150, 0), H(0x152, 0)}, .out = {H(0x48, 0), POS0}, .lv = 1},
    {.name = "idx 2: select miss on the row +0x158/+0x15A",
     .idx = 2, .held = 0x40, .in = {H(0x158, 0xC0), H(0x15A, 0x80)}, .out = {H(0x48, 0x0140), H(0xB4, 0xFFC0), XP}, .lv = 1},
    {.name = "idx 7: row +0x180/+0x182 hits",
     .idx = 7, .held = 0x0100, .in = {H(0x180, 0x0300), H(0x182, 0x0100)}, .out = {H(0x48, 0xFEC0), H(0xB4, 0x40), XM}, .lv = 1},
    {.name = "idx -1: row +0x140/+0x142 hits",
     .idx = -1, .held = 0x40, .in = {H(0x140, 0xC0), H(0x142, 0x40)}, .out = {H(0x48, 0xFEC0), H(0xB4, 0x40), XM}, .lv = 1},
    {.name = "idx -2: row +0x138/+0x13A select miss",
     .idx = -2, .held = 0x40, .in = {H(0x138, 0xC0), H(0x13A, 0x80)}, .out = {H(0x48, 0x0140), H(0xB4, 0xFFC0), XP}, .lv = 1},
    {.name = "idx 0x8A: row +0x598/+0x59A (the last in the window) hits",
     .idx = 0x8A, .held = 0x40, .in = {H(0x598, 0xC0), H(0x59A, 0x40)}, .out = {H(0x48, 0xFEC0), H(0xB4, 0x40), XM}, .lv = 1},
    {.name = "idx -0x20: the row is +0x48/+0x4A itself (mask 0xC0, select 0x40 read before the store): +0x48 = -0x140",
     .idx = -0x20, .held = 0x40, .in = {H(0x48, 0xC0), H(0x4A, 0x40)}, .out = {H(0x48, 0xFEC0), H(0xB4, 0x40), XM}, .lv = 1},
    {.name = "idx 0x7FFF: the row at the end of the signed range (planted outside the record) hits",
     .idx = 0x7FFF, .held = 0x40, .hi = 0x004000C0u, .in = {H(0x148, 0)}, .out = {H(0x48, 0xFEC0), H(0xB4, 0x40), XM}, .lv = 1},
    {.name = "idx -0x8000: the row at the start of the signed range select miss",
     .idx = -0x8000, .held = 0x40, .lo = 0x008000C0u, .in = {H(0x148, 0xC0), H(0x14A, 0x40)}, .out = {H(0x48, 0x0140), H(0xB4, 0xFFC0), XP}, .lv = 1},
    {.name = "idx 0x7FFF with the decoy row 0 hitting and the far row zero: +0x48 = 0",
     .idx = 0x7FFF, .held = 0x40, .hi = 0, .in = {H(0x148, 0xC0), H(0x14A, 0x40)}, .out = {H(0x48, 0), POS0}, .lv = 1},
    {.name = "angle 0x400, vx = -0x140, vz = 0x40: x - 0x40000, z + 0x140000",
     .idx = 0, .held = 0x40, .in = {H(0x148, 0xC0), H(0x14A, 0x40), H(0x56, 0x400), H(0x44, 0x40)},
     .out = {H(0x48, 0xFEC0), H(0xB4, 0x40), W(0x1C, 0xFFFD0000), W(0x24, 0x00158000), H(0x14, 0xFFFD), H(0x16, 2), H(0x18, 0x16)}, .lv = 2},
    {.name = "angle 0x800, vx = -0x140, vz = 0x40: x + 0x140000, z + 0x40000",
     .idx = 0, .held = 0x40, .in = {H(0x148, 0xC0), H(0x14A, 0x40), H(0x56, 0x800), H(0x44, 0x40)},
     .out = {H(0x48, 0xFEC0), H(0xB4, 0x40), W(0x1C, 0x00150000), W(0x24, 0x00058000), H(0x14, 0x15), H(0x16, 2), H(0x18, 6)}, .lv = 3},
    {.name = "angle = +0x56 - +0x116 (0x400 - 0x400 = 0): vx = +0x140, vz = 0",
     .idx = 0, .held = 0x40, .in = {H(0x148, 0xC0), H(0x14A, 0x80), H(0x56, 0x400), H(0x116, 0x400)},
     .out = {H(0x48, 0x0140), H(0xB4, 0xFFC0), XP}, .lv = 1},
    {.name = "no turn, vz = -0x40 at angle 0: the half turn of Offset_rotate_y: z + 0x40000",
     .idx = 0, .held = 0, .in = {H(0x148, 0), H(0x44, 0xFFC0)},
     .out = {H(0x48, 0), W(0x24, 0x00058000), H(0x14, 1), H(0x16, 2), H(0x18, 6)}, .lv = 3},
};

static void put_st(u8 *p, const St *s) {
    u32 k;

    for (k = 0; k < s->n; k++)
        p[s->off + k] = (u8)(s->v >> (8 * k));
}

static void build_want(const Fx *x, const Img *init, Img *want) {
    u32 k;

    *want = *init;
    for (k = 0; k < sizeof(x->out) / sizeof(x->out[0]) && x->out[k].n; k++)
        put_st(want->rec, &x->out[k]);
    if (x->lv) {
        const u32 *rt = rt_words[x->lv - 1];

        for (k = 0; k < 5; k++)
            want->gte[32 + k] = rt[k];
        want->gte[9] = want->gte[10] = want->gte[11] = 0;
        want->gte[25] = want->gte[26] = want->gte[27] = 0;
        want->gte[28] = want->gte[29] = 0;
        want->gte[32 + 31] = 0;
    }
}

static void base_setup(void) {
    u8 *r;
    u32 k;

    ch_fill();
    r = rec_at(0);
    for (k = 0x120; k < CH_LEN; k++)
        r[k] = 0;
    wr16(r, 0xB4, 0x7E7E);
    wr16(r, 0xB6, 0x7777);
    wr16(r, 0x44, 0);
    wr16(r, 0x46, 0);
    wr16(r, 0x48, 0x5A5A);
    wr16(r, 0x56, 0);
    wr16(r, 0x116, 0);
    wr16(r, 0x1C, 0);
    wr16(r, 0x1E, 1);
    wr16(r, 0x20, 0);
    wr16(r, 0x22, 2);
    wr16(r, 0x24, 0x8000);
    wr16(r, 0x26, 1);
    memset(ps1ram + LO_OFF, 0xA5, XLEN);
    memset(ps1ram + HI_OFF, 0x3C, XLEN);
}

typedef struct {
    unsigned n_cases, zero, full, hit, selmiss, b4set, b4skip, idx_neg, idx_big, rot_run, rot_tab;
} Counts;
static Counts ct;
static unsigned fx_fail;

static void gte_pattern(void) {
    u32 g[64], k;

    for (k = 0; k < 64; k++)
        g[k] = rng();
    pc_gte_set_regs(g);
}
static void queue_pattern(void) {
    u32 k, p;

    for (k = 0; k < QLEN; k++)
        ps1ram[QBASE + k] = (u8)(0xC3 + 5 * k);
    for (k = 0; k < QELEN; k++)
        ps1ram[QSENT + k] = (u8)(0x6B + 3 * k);
    p = PS1_KSEG0_BASE + QBASE;
    memcpy(ps1ram + QPTR, &p, 4);
}

static struct {
    int on, sp;
    u32 off;
} g_stray;
static void stray_store(void) {
    if (g_stray.on) {
        if (g_stray.sp)
            g_scratch[g_stray.off] ^= 0x5A;
        else
            ps1ram[g_stray.off] ^= 0x5A;
    }
}

static void check_outside(const char *what, const char *who) {
    u32 off = 0;
    int w = outside_diff(&off);

    if (w) {
        chain_fails++;
        if (!chain_quiet) {
            fprintf(stderr, "%s: %s left %s byte 0x%X changed outside the windows\n", what, who, w == 1 ? "ps1ram" : "scratchpad", off);
            functest_check(0, "no byte outside the windows changed", __FILE__, __LINE__);
        }
        g_dirty = 1;
    }
}

static void run_one(const Fx *x, s16 idx, const char *what) {
    static Img init, img_m, img_c, want;
    static Stat st;

    if (g_dirty) {
        Img keep;

        img_get(&keep);
        restore_base();
        img_put(&keep);
        g_dirty = 0;
    }
    img_get(&init);
    memset(&st, 0, sizeof(st));
    model(rec_at(0), idx, &st);
    stray_store();
    check_outside(what, "the model");
    img_get(&img_m);
    if (g_dirty) {
        restore_base();
        g_dirty = 0;
    }
    img_put(&init);
    Actor_turn_by_buttons(rec_at(0), idx);
    stray_store();
    check_outside(what, "the C");
    img_get(&img_c);
    if (g_dirty) {
        restore_base();
        g_dirty = 0;
    }
    RK(memcmp(&img_m, &img_c, sizeof(Img)) == 0);
    RK(memcmp(img_m.tab, init.tab, TAB_WIN) == 0 && memcmp(img_c.tab, init.tab, TAB_WIN) == 0);
    if (x != NULL) {
        int ok;

        build_want(x, &init, &want);
        ok = chain_quiet ? (!fi_differs((u8 *)&want, (u8 *)&img_m, sizeof(Img)) && !fi_differs((u8 *)&want, (u8 *)&img_c, sizeof(Img)))
                         : (!fi_cmp(what, "the model", (u8 *)&want, (u8 *)&img_m, 0, sizeof(Img)) && !fi_cmp(what, "the C", (u8 *)&want, (u8 *)&img_c, 0, sizeof(Img)));
        if (!ok)
            fx_fail++;
        RK(ok);
        RK(fi_control((u8 *)&want, (u8 *)&img_c, (u8 *)&img_m, sizeof(Img)));
    } else {
        ct.n_cases++;
        ct.zero += st.zero > 0;
        ct.full += st.full > 0;
        ct.hit += st.hit > 0;
        ct.selmiss += st.selmiss > 0;
        ct.b4set += st.b4set > 0;
        ct.b4skip += st.b4skip > 0;
        ct.idx_neg += st.idx_neg > 0;
        ct.idx_big += st.idx_big > 0;
        if (img_c.gte[34] == 0x1000u) { /* the move ran (RotMatrixY: m11 = 0x1000, m12 = 0) */
            ct.rot_run++;
            ct.rot_tab += ((img_c.gte[32] | img_c.gte[33]) & 0xFFFFu) != 0; /* m00 | m02 = cos | sin of the angle: nonzero only with the sine table present */
        }
    }
}

static void fx_run(const Fx *x) {
    u32 k;
    u8 *r;

    base_setup();
    r = rec_at(0);
    wr16(r, 0x11C, x->held);
    for (k = 0; k < sizeof(x->in) / sizeof(x->in[0]) && x->in[k].n; k++)
        put_st(r, &x->in[k]);
    if (x->lo)
        memcpy(ps1ram + LO_OFF, &x->lo, 4);
    if (x->hi)
        memcpy(ps1ram + HI_OFF, &x->hi, 4);
    if (x->hi == 0 && x->idx == 0x7FFF)
        memset(ps1ram + HI_OFF, 0, XLEN);
    gte_pattern();
    queue_pattern();
    run_one(x, x->idx, x->name);
}

static u32 pick16(void) {
    static const u16 set[] = {0, 0x10, 0x20, 0x30, 0x40, 0x0F, 0xC0, 0x1000, 0x8000, 0x40, 0x80, 0xC0};
    u32 r = rng();

    return r % 4 == 0 ? (r >> 8) & 0xFFFFu : set[(r >> 4) % (sizeof(set) / sizeof(set[0]))];
}
static s32 pickv(void) {
    static const s32 edge[] = {0, 8, -8, 0x30, -0x30, 0x40, -0x40, 0x200, -0x200, 0x7FFF, -0x8000, 0x28, 0x280, -0x280, 1, -1, 0x140, -0x140};
    u32 r = rng();

    if (r % 3 == 0)
        return edge[(r >> 4) % (sizeof(edge) / sizeof(edge[0]))];
    return (s16)((rng() >> 8) % 0x700u) - 0x380;
}

static void run_case(void) {
    u8 *r;
    u32 k, t;
    s16 idx;
    char what[32];

    base_setup();
    r = rec_at(0);
    for (k = 0x120; k < CH_LEN; k += 2)
        wr16(r, (s32)k, pick16());
    wr16(r, 0x11C, pick16());
    t = rng() % 16;
    idx = t < 10 ? (s16)rnd(-3, 5) : t < 13 ? (s16)rnd(-0x29, 0x8A) : t == 13 ? 0x7FFF : t == 14 ? -0x8000 : (s16)rng() % 2 ? 0x7FFF : -0x8000;
    if (idx == 0x7FFF || idx == -0x8000) {
        u32 w = pick16() | (pick16() << 16);

        memcpy(ps1ram + (idx == 0x7FFF ? HI_OFF : LO_OFF), &w, 4);
    }
    wr16(r, 0x44, (u32)pickv());
    wr16(r, 0x46, (u32)pickv());
    wr16(r, 0x48, (u32)pickv());
    wr16(r, 0x56, rng() % 2 ? (u32)(rng() % 4) * 0x400u : rng());
    wr16(r, 0x116, rng() % 3 ? 0 : rng());
    wr16(r, 0xB4, rng() % 4 ? (u32)rnd(-0x30, 0x30) : rng());
    for (k = 0; k < 3; k++) {
        s32 p = (s32)rng() >> 3;

        memcpy(r + 0x1C + 4 * k, &p, 4); /* PS1-layout */
    }
    gte_pattern();
    queue_pattern();
    snprintf(what, sizeof(what), "random case %u", ct.n_cases);
    run_one(NULL, idx, what);
}

/* the model-only control: each wrong model must be rejected by the actual row runner on at least one row: 1 the +0xB4 signs swapped, 2 the select is the mask, 3 the index is scaled by
 * 4, 4 the index is unsigned, 5 +0xB4 is stored even when the held buttons meet +0x128 | +0x12A, 6 a full match is not a no-op, 7 the magnitude is 0x120, 8 held is cut to a byte,
 * 10 the second argument of the move is 1 */
#define N_WRONG 10
static void model_controls(void) {
    int w, i;

    for (w = 1; w <= N_WRONG; w++) {
        unsigned rejected = 0;

        if (w == 9)
            continue;
        for (i = 0; i < (int)(sizeof(fixtures) / sizeof(fixtures[0])); i++) {
            unsigned before = chain_fails, fx_before = fx_fail;

            model_wrong = w;
            chain_quiet = 1;
            fx_run(&fixtures[i]);
            chain_quiet = 0;
            model_wrong = 0;
            rejected += chain_fails > before;
            chain_fails = before;
            fx_fail = fx_before;
            if (g_dirty) {
                restore_base();
                g_dirty = 0;
            }
        }
        FT_CHECK(rejected >= 1);
    }
}

static void stray_controls(void) {
    static const struct {
        int sp;
        u32 off;
    } sites[] = {{0, 0x1000}, {0, 0x100000}, {0, PS1_RAM_SIZE - 1}, {0, TAB_OFF - 1}, {0, TAB_OFF}, {0, TAB_OFF + TAB_LEN / 2}, {0, TAB_OFF + TAB_LEN - 1}, {0, TAB_OFF + TAB_WIN}, {0, CH_REC - 1}, {0, CH_REC + CH_LEN}, {0, LO_OFF - 1}, {0, HI_OFF + XLEN},
                 {1, 0}, {1, 0x100}, {1, PS1_SCRATCH_SIZE - 1}};
    unsigned k;

    for (k = 0; k < sizeof(sites) / sizeof(sites[0]); k++) {
        unsigned before = chain_fails;

        g_stray.on = 1;
        g_stray.sp = sites[k].sp;
        g_stray.off = sites[k].off;
        chain_quiet = 1;
        fx_run(&fixtures[0]);
        chain_quiet = 0;
        g_stray.on = 0;
        FT_CHECK(chain_fails >= before + 2);
        chain_fails = before;
        if (g_dirty) {
            restore_base();
            g_dirty = 0;
        }
    }
}

void functest_Actor_turn_by_buttons(void) {
    int i;
    static Img saved;
    int tab_ok = 1;

    FT_CHECK((u32)((u8 *)D_80092348 - ps1ram) == TAB_OFF);
    memcpy(orig_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(orig_sp, g_scratch, PS1_SCRATCH_SIZE);
    img_get(&saved);
    for (i = 0; i < 1025; i++) {
        D_80092348[i] = (s16)lround(4096.0 * sin((double)i * 2.0 * M_PI / 4096.0));
        tab_ok &= i == 0 || D_80092348[i] >= D_80092348[i - 1]; /* a quarter wave rises */
    }
    FT_CHECK(tab_ok && D_80092348[0] == 0 && D_80092348[512] == 2896 && D_80092348[1024] == 4096); /* the intended table, with literal anchors: sin 0, sin 45 degrees, sin 90 degrees */
    memcpy(base_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(base_sp, g_scratch, PS1_SCRATCH_SIZE);
    tab_hash = table_hash();
    FT_CHECK(tab_hash != 0 && memcmp(base_ram + TAB_OFF, ps1ram + TAB_OFF, TAB_WIN) == 0);
    for (i = 0; i < (int)(sizeof(fixtures) / sizeof(fixtures[0])); i++)
        fx_run(&fixtures[i]);
    FT_CHECK(fx_fail == 0);
    model_controls();
    stray_controls();
    ct.n_cases = 0;
    for (i = 0; i < 30000; i++)
        run_case();
    if (getenv("FT_COUNTS") != NULL)
        fprintf(stderr, "8003D124 counts: cases %u zero %u full %u hit %u selmiss %u b4set %u b4skip %u idx-neg %u idx-big %u rot-run %u rot-tab %u\n", ct.n_cases, ct.zero, ct.full, ct.hit, ct.selmiss, ct.b4set, ct.b4skip,
                ct.idx_neg, ct.idx_big, ct.rot_run, ct.rot_tab);
    FT_CHECK(ct.zero > 500 && ct.full > 500 && ct.hit > 500 && ct.selmiss > 500 && ct.b4set > 500 && ct.b4skip > 500 && ct.idx_neg > 500 && ct.idx_big > 500);
    FT_CHECK(ct.rot_run == 30000 && ct.rot_tab > 20000); /* the move ran in every case and, with the table present, rotated by cos / sin */
    FT_CHECK(table_hash() == tab_hash); /* the table is still the intended one after the sweep */
    memcpy(ps1ram + TAB_OFF, saved.tab, TAB_WIN);
    img_put(&saved);
    FT_CHECK(memcmp(ps1ram, orig_ram, PS1_RAM_SIZE) == 0 && memcmp(g_scratch, orig_sp, PS1_SCRATCH_SIZE) == 0);
}
