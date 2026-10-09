/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, expected byte values, matrix words and queue addresses derived by hand from the asm; the sine
 * table is a formula of ours written to the symbol's address in `ps1ram`. */
/* Equivalence test of the FUNCTIONAL `func_8003CD4C` (src/main/game_8003BE40.c): the after-collision handler of action 2 of an actor record (entry 2 of D_80089FA4), by the
 * phase byte +0xA. The asm is read from func_8003CD4C.s of the matching build's split (a jump table of seven entries behind an unsigned compare of the byte against 7; the
 * saved registers s0 = the record and s1 = the animation pick; `423A0` is func_800423A0, `423C8` func_800423C8, `41DDC` func_80041DDC, `42044` func_80042044, `D124` func_8003D124):
 *
 *   - phase 0: d = the signed byte +0x112. d = 1 / 2 / 3: the halfword +0x116 = 0x400 / 0x800 / -0x400; d = 0: +0x116 = 0 (stored after the first load of +0x113); any other d: no
 *     store, pick 0, no 423A0. For d in 0..3 the signed byte e = +0x113 gives the pick and whether 423A0 runs (a ladder of compares, the table by (d, e): d0 4*(no call) 5 9 7; d1 7 0 5 9;
 *     d2 9 7 0 5; d3 5 9 7 0 for e = 0..3; every e outside 0..3: pick 0, 423A0 for d = 1..3, none for d = 0). Then the common tail: +0x44 = 0x200, +0x113 = 0, +0xA += 2 (read after
 *     423A0), +0x174 |= 4 (read after it), 41DDC(rec, pick, 0, 1), D124(rec, +0x112);
 *   - phase 1: +0xA4 == 1 (byte): +0xA += 1; nothing else;
 *   - phase 2: the signed byte +0xA7 == -1: +0x44D = 1, +0xA += 2 (stored before 423C8), 423C8, 41DDC(rec, 1, 9 when the signed +0x112 is 1 else 0, 0); then (also when +0xA7 is not -1) D124;
 *   - phase 3: +0xA4 == 5: +0x44D = 1, +0xA += 1; falls into phase 4: 42044(rec, 0x28, 0x28), D124(rec, +0x112), and with bit 7 of the signed byte +0xA6 set the sound request
 *     func_8001A008(0x91, 0, 0);
 *   - phase 5: by d (the signed +0x112): 0: +9 = 0 and the HALFWORD +0xA = 0; 1 / 2 / 3: 423A0 then 41DDC(rec, 8 / 0xA / 6, 0, 0); other: nothing; then +0x4C = 0x30 (halfword), +0xA += 1
 *     (read after 41DDC), D124(rec, +0x112 read before that store);
 *   - phase 6: the signed byte +0xA6 == 1: +9 = 0, the halfword +0xA = 0, +0x116 = 0, +0x112 = 0, +0x44 = 0, +0xB4 = 0 (the last three before 423C8), 423C8, 41DDC(rec, 0, 0, 0);
 *     phase 7 and above: nothing.
 * The callees run for real (the production C; func_8003D124 is the next stop's callee of the same unit): D124 sets +0x48 (0, or -0x140 / +0x140 by the row +0x148 + 8 * idx of the
 * button words) and +0xB4 and calls func_80041E90 (the position move: +0x56 - +0x116 as the angle, the vector (+0x48, 0, +0x44) through func_8002FEA4 -> RotMatrixY / ApplyMatrixLV of the
 * libgte HLE, which reads the quarter-wave table D_80092348, zero in the test's RAM: the test writes the formula 4096 * sin(2 pi i / 4096) there; the table is part of the initialised
 * baseline and of the checked image, and the original contents come back at the end).
 *
 * Expectations: (1) the literal rows `fixtures`: the complete image (the record's 0x600 bytes, the first three queue slots and the slot at the sentinel, the queue's write pointer
 * D_80098938 and all 64 GTE registers) = the initial snapshot plus only the changes listed by hand (`out`, little-endian stores; unchanged bytes included). The movement: with the
 * effective angle 0 the position words +0x1C, +0x20, +0x24 (0x10000, 0x20000, 0x18000 in the base) change by (vx << 12, vy << 12, -(vz << 12)) (vx = +0x48, vz = +0x44, vy = 0 here); at
 * 0x400 by (-vz, vy, -vx); the halfwords +0x14..+0x18 are (v >> 16) + ((v >> 15) & 1) of the words; a negative +0x44 adds the half turn of func_80030058 (the matrix of 0x800, the same
 * position change as at angle 0); every component is a multiple of 8, so IR1..IR3, MAC1..3, IRGB, ORGB and FLAG end as zeros and the control registers 0..4 as the rotation matrix. The
 * turn step func_80042154 (rows with a partial button match in phases 3/4) changes +0xB4, +0xB6 and the angle +0x56 (mod 0x1000) before the move. (2) `model()`, the asm's code
 * instruction by instruction (labels and gotos, the registers of the asm), calling the same real callees; for every row the model must equal the literal image, and the C too. The
 * collateral-store control (`fi_control`, and a stray byte in `ps1ram` outside the windows and one in the scratchpad that the whole-memory comparison must see) and the model-only
 * controls (`model_wrong` 1..N, each rejected by the actual row runner). Seeded random cases with the paths counted. Two states are kept: the original machine state (`orig_*`, before
 * the test touched anything) and the initialised baseline (`base_*`: the original plus the sine table, what every recovery returns to). The whole of `ps1ram` (the table too) and the
 * scratchpad is compared with the baseline after every model and every C run (outside the record, queue and GTE windows), the table also as part of the image snapshot; a run that left a
 * byte changed gets the whole baseline restored, and the test ends by comparing with the original machine state. */
#define CH_LEN 0x600u
#include "chain.h"

#include "gte_state.h"
#include "memmap.h"

#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

void func_8003CD4C(u8 *rec);
void func_800423A0(u8 *rec);
void func_800423C8(u8 *rec);
void func_80041DDC(void *rec, u8 anim, s16 phase, u8 force);
s32 func_80042044(u8 *rec, s32 a1, s32 a2);
void func_8003D124(u8 *rec, s16 idx);
void func_8001A008(s16 arg0, s32 arg1, s32 arg2);

extern s16 D_80092348[1025]; /* libgte's quarter-wave table: zero in the test's RAM until filled */

#define TAB_OFF 0x00092348u /* D_80092348 */
#define TAB_LEN (1025u * 2u)
#define TAB_WIN ((TAB_LEN + 3u) & ~3u) /* the table's snapshot window: 2 bytes of the next object padding it to a word */
#define QBASE 0x000BE4F8u /* D_800BE4F8: the 0x14-byte request records */
#define QSENT 0x000BE6D8u /* D_800BE6D8: the sentinel (the write pointer may not reach it) */
#define QPTR 0x00098938u  /* D_80098938: the write pointer, a PS1 address */
#define QLEN 0x3Cu        /* three slots */
#define QELEN 0x14u       /* the slot at the sentinel */
#define QA(off) (PS1_KSEG0_BASE + (off))

typedef struct {
    u8 rec[CH_LEN];
    u8 q[QLEN];
    u8 qe[QELEN];
    u8 tab[TAB_WIN]; /* the sine table: an input of the move, never an output */
    u32 qptr;
    u32 gte[64];
} Img;
_Static_assert(sizeof(Img) == CH_LEN + QLEN + QELEN + TAB_WIN + 4 + 256, "Img has no padding");

static void img_get(Img *m) {
    memcpy(m->rec, rec_at(0), CH_LEN);
    memcpy(m->q, ps1ram + QBASE, QLEN);
    memcpy(m->qe, ps1ram + QSENT, QELEN);
    memcpy(m->tab, ps1ram + TAB_OFF, TAB_WIN);
    memcpy(&m->qptr, ps1ram + QPTR, 4);
    pc_gte_get_regs(m->gte);
}
static void img_put(const Img *m) {
    memcpy(rec_at(0), m->rec, CH_LEN);
    memcpy(ps1ram + QBASE, m->q, QLEN);
    memcpy(ps1ram + QSENT, m->qe, QELEN);
    /* m->tab is not written back: the table only ever changes by a defect, and restore_base() puts the baseline's back */
    memcpy(ps1ram + QPTR, &m->qptr, 4);
    pc_gte_set_regs(m->gte);
}

/* ---- the whole of ps1ram and the scratchpad ---- */
typedef struct {
    u32 lo, len;
} Win;
static const Win RWIN[] = {{QPTR, 4}, {QBASE, QLEN}, {QSENT, QELEN}, {CH_REC, CH_LEN}}; /* ascending, disjoint: the table is not one, it is compared like the rest */
#define NRWIN (sizeof(RWIN) / sizeof(RWIN[0]))
static u8 orig_ram[PS1_RAM_SIZE], orig_sp[PS1_SCRATCH_SIZE]; /* the machine state before the test touched anything (the final check) */
static u8 base_ram[PS1_RAM_SIZE], base_sp[PS1_SCRATCH_SIZE]; /* the initialised baseline: the original plus the sine table (what every recovery returns to) */
static u32 tab_hash;                                         /* FNV-1a of the table's window in the baseline */
static int g_dirty;                                          /* an earlier run left a byte outside the windows changed */

static u32 table_hash(void) {
    u32 h = 0x811C9DC5u, k;

    for (k = 0; k < TAB_WIN; k++)
        h = (h ^ ps1ram[TAB_OFF + k]) * 0x01000193u;
    return h;
}

/* The first byte of ps1ram outside the windows or of the scratchpad that differs from the reference: 0 none, 1 ps1ram, 2 scratchpad */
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
    int ph[8];
    int cell[4][4], d_bad, e_bad[4], call, nocall;
    int p1_hit, p1_miss, p2_hit, p2_miss, p2_d1, p2_d_other, p3_five, p3_other, snd, nosnd, p5[5], p6_hit, p6_miss, sentinel;
} Stat;

/* the asm, instruction by instruction: s0 = r, s1 = the pick. `a0` is the record at every call, so it is not kept. */
static void model(u8 *r, Stat *st) {
    s32 v0, v1, a1, a2, a3, s1 = 0;

    v1 = r[0xA];
    if (!(v1 < 7)) {
        st->ph[7]++;
        return;
    }
    st->ph[v1]++;
    switch (v1) {
    case 0:
        goto L_CD90;
    case 1:
        goto L_CF1C;
    case 2:
        goto L_CF40;
    case 3:
        goto L_CFAC;
    case 4:
        goto L_CFCC;
    case 5:
        goto L_D010;
    default:
        goto L_D0CC;
    }
L_CD90:
    v1 = (s32)(s8)r[0x112];
    if (v1 == 1)
        goto L_CE20;
    if (!(v1 < 2))
        goto L_CDB8;
    if (v1 == 0)
        goto L_CDD0;
    st->d_bad++;
    goto L_CEE8;
L_CDB8:
    if (v1 == 2)
        goto L_CE64;
    if (v1 == 3)
        goto L_CEA4;
    st->d_bad++;
    goto L_CEE8;
L_CDD0:
    v1 = (s32)(s8)r[0x113];
    wr16(r, 0x116, model_wrong == 1 ? 0x100 : 0);
    if (v1 == 1) {
        st->cell[0][1]++;
        goto L_CE9C;
    }
    if (!(v1 < 2))
        goto L_CDFC;
    if (v1 == 0) {
        st->cell[0][0]++;
        goto L_CE18;
    }
    st->e_bad[0]++;
    goto L_CEE8;
L_CDFC:
    if (v1 == 2) {
        st->cell[0][2]++;
        goto L_CE5C;
    }
    if (v1 == 3) {
        st->cell[0][3]++;
        goto L_CED8;
    }
    st->e_bad[0]++;
    goto L_CEE8;
L_CE18:
    s1 = 4;
    goto L_CEE4;
L_CE20:
    v1 = (s32)(s8)r[0x113];
    wr16(r, 0x116, model_wrong == 2 ? 0x200 : 0x400);
    if (v1 == 2) {
        st->cell[1][2]++;
        goto L_CE9C;
    }
    if (!(v1 < 3))
        goto L_CE50;
    if (v1 == 0) {
        st->cell[1][0]++;
        goto L_CED8;
    }
    if (v1 == 1)
        st->cell[1][1]++;
    else
        st->e_bad[1]++;
    goto L_CEDC;
L_CE50:
    if (v1 != 3) {
        st->e_bad[1]++;
        goto L_CEDC;
    }
    st->cell[1][3]++;
L_CE5C:
    s1 = model_wrong == 3 ? 7 : 9;
    goto L_CEDC;
L_CE64:
    v1 = (s32)(s8)r[0x113];
    wr16(r, 0x116, 0x800);
    if (v1 == 1) {
        st->cell[2][1]++;
        goto L_CED8;
    }
    if (!(v1 < 2))
        goto L_CE90;
    if (v1 == 0) {
        st->cell[2][0]++;
        goto L_CE5C;
    }
    st->e_bad[2]++;
    goto L_CEDC;
L_CE90:
    if (v1 != 3) {
        if (v1 == 2)
            st->cell[2][2]++;
        else
            st->e_bad[2]++;
        goto L_CEDC;
    }
    st->cell[2][3]++;
L_CE9C:
    s1 = 5;
    goto L_CEDC;
L_CEA4:
    v1 = (s32)(s8)r[0x113];
    wr16(r, 0x116, model_wrong == 4 ? 0x400 : (u32)-0x400);
    if (v1 == 1) {
        st->cell[3][1]++;
        goto L_CE5C;
    }
    if (!(v1 < 2))
        goto L_CED0;
    if (v1 == 0) {
        st->cell[3][0]++;
        goto L_CE9C;
    }
    st->e_bad[3]++;
    goto L_CEDC;
L_CED0:
    if (v1 != 2) {
        if (v1 == 3)
            st->cell[3][3]++;
        else
            st->e_bad[3]++;
        goto L_CEDC;
    }
    st->cell[3][2]++;
L_CED8:
    s1 = 7;
L_CEDC:
    st->call++;
    if (!(model_wrong == 5))
        func_800423A0(r);
L_CEE4:
    goto L_CEE8_after;
L_CEE8:
    st->nocall++;
L_CEE8_after:
    a1 = s1;
    a2 = 0;
    wr16(r, 0x44, 0x200);
    v0 = r[0xA];
    v1 = r[0x174];
    a3 = 1;
    r[0x113] = 0;
    v0 += model_wrong == 6 ? 1 : 2;
    v1 |= model_wrong == 7 ? 2 : 4;
    r[0xA] = (u8)v0;
    r[0x174] = (u8)v1;
    goto L_CF90;
L_CF1C:
    v1 = r[0xA4];
    if (v1 != (model_wrong == 8 ? 2 : 1)) {
        st->p1_miss++;
        return;
    }
    st->p1_hit++;
    v0 = r[0xA];
    v0 += 1;
    r[0xA] = (u8)v0;
    return;
L_CF40:
    v1 = (s32)(s8)r[0xA7];
    if (v1 != (model_wrong == 9 ? 1 : -1)) {
        st->p2_miss++;
        goto L_CF98;
    }
    st->p2_hit++;
    v0 = r[0xA];
    v1 = 1;
    if (model_wrong != 10)
        r[0x44D] = (u8)v1;
    v0 += 2;
    r[0xA] = (u8)v0;
    func_800423C8(r);
    v1 = (s32)(s8)r[0x112];
    if (v1 == (model_wrong == 11 ? 2 : 1)) {
        a1 = 1;
        a2 = 9;
        st->p2_d1++;
    } else {
        a1 = 1;
        a2 = 0;
        st->p2_d_other++;
    }
    a3 = 0;
L_CF90:
    func_80041DDC(r, (u8)a1, (s16)a2, (u8)a3);
L_CF98:
    a1 = (s32)(s8)r[0x112];
    func_8003D124(r, (s16)a1);
    return;
L_CFAC:
    v1 = r[0xA4];
    if (v1 != (model_wrong == 12 ? 4 : 5)) {
        st->p3_other++;
        goto L_CFCC;
    }
    st->p3_five++;
    v0 = r[0xA];
    r[0x44D] = 1;
    v0 += 1;
    r[0xA] = (u8)v0;
L_CFCC:
    func_80042044(r, 0x28, 0x28);
    a1 = (s32)(s8)r[0x112];
    func_8003D124(r, (s16)a1);
    v0 = (s32)(s8)r[0xA6];
    v0 &= model_wrong == 13 ? 0x40 : 0x80;
    if (v0 == 0) {
        st->nosnd++;
        return;
    }
    st->snd++;
    func_8001A008(model_wrong == 14 ? 0x92 : 0x91, 0, 0);
    return;
L_D010:
    v1 = (s32)(s8)r[0x112];
    if (v1 == 1)
        goto L_D060;
    if (!(v1 < 2))
        goto L_D038;
    if (v1 == 0)
        goto L_D054;
    st->p5[4]++;
    goto L_D0A8;
L_D038:
    if (v1 == 2)
        goto L_D074;
    if (v1 == 3)
        goto L_D088;
    st->p5[4]++;
    goto L_D0A8;
L_D054:
    st->p5[0]++;
    r[9] = 0;
    if (model_wrong == 15)
        r[0xA] = 0;
    else
        wr16(r, 0xA, 0);
    goto L_D0A8;
L_D060:
    st->p5[1]++;
    func_800423A0(r);
    a1 = 8;
    goto L_D098;
L_D074:
    st->p5[2]++;
    func_800423A0(r);
    a1 = model_wrong == 16 ? 8 : 0xA;
    goto L_D098;
L_D088:
    st->p5[3]++;
    func_800423A0(r);
    a1 = 6;
L_D098:
    a2 = 0;
    a3 = 0;
    func_80041DDC(r, (u8)a1, (s16)a2, (u8)a3);
L_D0A8:
    a1 = (s32)(s8)r[0x112];
    v0 = r[0xA];
    wr16(r, 0x4C, model_wrong == 17 ? 0x20 : 0x30);
    v0 += 1;
    r[0xA] = (u8)v0;
    func_8003D124(r, (s16)a1);
    return;
L_D0CC:
    v1 = (s32)(s8)r[0xA6];
    if (v1 != (model_wrong == 18 ? 0 : 1)) {
        st->p6_miss++;
        return;
    }
    st->p6_hit++;
    r[9] = 0;
    wr16(r, 0xA, 0);
    wr16(r, 0x116, 0);
    r[0x112] = 0;
    wr16(r, 0x44, 0);
    wr16(r, 0xB4, 0);
    func_800423C8(r);
    func_80041DDC(r, 0, 0, 0);
}

typedef struct {
    u16 off;
    u8 n; /* 0 ends the list */
    u32 v;
} St;
#define B(o, v) {(o), 1, (v)}
#define H(o, v) {(o), 2, (v)}
#define W(o, v) {(o), 4, (v)}

typedef struct {
    const char *name;
    u8 state;
    u16 mask;
    St in[16];   /* the initial values over the neutral base */
    St out[28];  /* the changes, by hand */
    int lv;      /* the position move ran: 1 + the rotation: 1 angle 0, 2 angle 0x400, 3 angle 0x800 */
    int nq;      /* a sound request appended */
    u16 qid;
    int qslot;   /* the write pointer's slot at the start: 0..2, 3 = the sentinel */
} Fx;

/* the rotation of RotMatrixY(angle) on the identity: control registers 0..4 (m00|m01<<16, m02|m10<<16, m11|m12<<16, m20|m21<<16, m22 sign-extended) */
static const u32 rt_words[3][5] = {
    {0x1000, 0, 0x1000, 0, 0x1000},        /* angle 0 */
    {0, 0x1000, 0x1000, 0xF000, 0},        /* 0x400: m02 = 0x1000, m20 = -0x1000 */
    {0xF000, 0, 0x1000, 0, 0xFFFFF000u},   /* 0x800: m00 = m22 = -0x1000 */
};

/* the neutral base: the pattern, then the bytes the chain reads set so that nothing but the row's fields matters */
static void base_setup(void) {
    u8 *r;
    u32 k;

    ch_fill();
    r = rec_at(0);
    for (k = 0x460; k < CH_LEN; k++)
        r[k] = 0;
    for (k = 0x128; k < 0x12C; k++)
        r[k] = 0;
    for (k = 0x130; k < 0x170; k++)
        r[k] = 0;
    r[9] = 5;
    r[0x74] = 1;
    r[0x112] = 0;
    r[0x113] = 0;
    wr16(r, 0x116, 0);
    wr16(r, 0xB4, 0);
    wr16(r, 0xB6, 0x7777);
    r[0xA4] = 0x33;
    r[0xA6] = 0;
    r[0xA7] = 0;
    r[0xAC] = 0x2A;
    r[0xAD] = 0x77;
    r[0x174] = 0x10;
    r[0x175] = 0xFF;
    r[0x177] = 0x55;
    r[0x44D] = 0x6C;
    wr16(r, 0x4C, 0x1234);
    wr16(r, 0x44, 0);
    wr16(r, 0x46, 0);
    wr16(r, 0x48, 0x5A5A);
    wr16(r, 0x56, 0);
    wr16(r, 0x1C, 0);
    wr16(r, 0x1E, 1);
    wr16(r, 0x20, 0);
    wr16(r, 0x22, 2);
    wr16(r, 0x24, 0x8000);
    wr16(r, 0x26, 1);
}

static void put_st(u8 *p, const St *s) {
    u32 k;

    for (k = 0; k < s->n; k++)
        p[s->off + k] = (u8)(s->v >> (8 * k));
}

/* the base position (0x10000, 0x20000, 0x18000) refreshed into +0x14.. (v >> 16) + ((v >> 15) & 1): 1, 2, 2 */
#define POS0 H(0x14, 1), H(0x16, 2), H(0x18, 2)
/* the move by vz = 0x200 at angle 0: z = 0x18000 - 0x200000 = 0xFFE18000, H(0x18) = -31 + 1 */
#define Z200 H(0x14, 1), H(0x16, 2), H(0x18, 0xFFE2), W(0x24, 0xFFE18000)
/* the move by vz = 0x40 at angle 0: z = 0x18000 - 0x40000 = 0xFFFD8000, H(0x18) = -3 + 1 */
#define Z40 H(0x14, 1), H(0x16, 2), H(0x18, 0xFFFE), W(0x24, 0xFFFD8000)
/* 41DDC with the force byte set: +0xAD = 0xFF, +0xAC = n, +0xA4 = 0 */
#define ANI(n) B(0xAD, 0xFF), B(0xAC, n), B(0xA4, 0)
/* func_800423A0 on the base: +0x174 = +0x177 = 0, +0x175 &= 0xFE (0xFF -> 0xFE), +0x104 = +0xAC (0x2A), +0x100 = +0xA4 (0x33) */
#define C423A0 B(0x175, 0xFE), B(0x177, 0), B(0x104, 0x2A), B(0x100, 0x33)
/* +0xB6 left at the base value 0x7777 unless a row says otherwise */

/* phase 0 rows: the pick and whether 423A0 ran by (d, e); the angle the move sees is +0x56 - the new +0x116, and +0x56 is set equal to +0x116 so that it is 0; +0x44 = 0x200, +0x48 = 0 */
#define P0_CALL(nm, d, e, ang, t, pk) \
    {.name = nm, .state = 0, .mask = 0, .in = {B(0x112, d), B(0x113, e), H(0x56, ang)}, .out = {B(0xA, 2), H(0x116, t), H(0x44, 0x200), B(0x113, 0), B(0x174, 4), C423A0, ANI(pk), H(0x48, 0), Z200}, .lv = 1}
#define P0_NOCALL(nm, d, e, ang, t, pk) \
    {.name = nm, .state = 0, .mask = 0, .in = {B(0x112, d), B(0x113, e), H(0x56, ang)}, .out = {B(0xA, 2), H(0x116, t), H(0x44, 0x200), B(0x113, 0), B(0x174, 0x14), ANI(pk), H(0x48, 0), Z200}, .lv = 1}
/* d outside 0..3: no +0x116 store, pick 0, no 423A0 (D124 reads the button row of idx = d: zero in the base) */
#define P0_DBAD(nm, d, e) \
    {.name = nm, .state = 0, .mask = 0, .in = {B(0x112, d), B(0x113, e)}, .out = {B(0xA, 2), H(0x44, 0x200), B(0x113, 0), B(0x174, 0x14), ANI(0), H(0x48, 0), Z200}, .lv = 1}

static const Fx fixtures[] = {
    /* ---- phase 0: the (d, e) table ---- */
    P0_NOCALL("phase 0, d = 0, e = 0: pick 4, no 423A0, +0x116 = 0", 0, 0, 0, 0, 4),
    P0_CALL("phase 0, d = 0, e = 1: pick 5", 0, 1, 0, 0, 5),
    P0_CALL("phase 0, d = 0, e = 2: pick 9", 0, 2, 0, 0, 9),
    P0_CALL("phase 0, d = 0, e = 3: pick 7", 0, 3, 0, 0, 7),
    P0_CALL("phase 0, d = 1, e = 0: pick 7, +0x116 = 0x400", 1, 0, 0x400, 0x400, 7),
    P0_CALL("phase 0, d = 1, e = 1: pick 0, 423A0", 1, 1, 0x400, 0x400, 0),
    P0_CALL("phase 0, d = 1, e = 2: pick 5", 1, 2, 0x400, 0x400, 5),
    P0_CALL("phase 0, d = 1, e = 3: pick 9", 1, 3, 0x400, 0x400, 9),
    P0_CALL("phase 0, d = 2, e = 0: pick 9, +0x116 = 0x800", 2, 0, 0x800, 0x800, 9),
    P0_CALL("phase 0, d = 2, e = 1: pick 7", 2, 1, 0x800, 0x800, 7),
    P0_CALL("phase 0, d = 2, e = 2: pick 0", 2, 2, 0x800, 0x800, 0),
    P0_CALL("phase 0, d = 2, e = 3: pick 5", 2, 3, 0x800, 0x800, 5),
    P0_CALL("phase 0, d = 3, e = 0: pick 5, +0x116 = -0x400", 3, 0, 0xFC00, 0xFC00, 5),
    P0_CALL("phase 0, d = 3, e = 1: pick 9", 3, 1, 0xFC00, 0xFC00, 9),
    P0_CALL("phase 0, d = 3, e = 2: pick 7", 3, 2, 0xFC00, 0xFC00, 7),
    P0_CALL("phase 0, d = 3, e = 3: pick 0", 3, 3, 0xFC00, 0xFC00, 0),
    /* e outside 0..3: pick 0; 423A0 for d = 1..3, none for d = 0 */
    P0_NOCALL("phase 0, d = 0, e = 4: pick 0, no 423A0", 0, 4, 0, 0, 0),
    P0_NOCALL("phase 0, d = 0, e = -1: pick 0, no 423A0", 0, 0xFF, 0, 0, 0),
    P0_NOCALL("phase 0, d = 0, e = 0x7F: pick 0, no 423A0", 0, 0x7F, 0, 0, 0),
    P0_NOCALL("phase 0, d = 0, e = -128: pick 0, no 423A0", 0, 0x80, 0, 0, 0),
    P0_CALL("phase 0, d = 1, e = 4: pick 0, 423A0", 1, 4, 0x400, 0x400, 0),
    P0_CALL("phase 0, d = 1, e = -1: pick 0, 423A0", 1, 0xFF, 0x400, 0x400, 0),
    P0_CALL("phase 0, d = 2, e = 5: pick 0, 423A0", 2, 5, 0x800, 0x800, 0),
    P0_CALL("phase 0, d = 2, e = -2: pick 0, 423A0", 2, 0xFE, 0x800, 0x800, 0),
    P0_CALL("phase 0, d = 3, e = 0x7F: pick 0, 423A0", 3, 0x7F, 0xFC00, 0xFC00, 0),
    P0_CALL("phase 0, d = 3, e = -128: pick 0, 423A0", 3, 0x80, 0xFC00, 0xFC00, 0),
    /* d outside 0..3 */
    P0_DBAD("phase 0, d = 4: no +0x116 store, pick 0, no 423A0 (D124 reads the row +0x168)", 4, 1),
    P0_DBAD("phase 0, d = -1: nothing stored but the tail (D124 reads the row +0x140)", 0xFF, 2),
    P0_DBAD("phase 0, d = 0x7F (D124 reads the row +0x540)", 0x7F, 0),
    /* D124 behind phase 0: d = 1, the row +0x150/+0x152 of the button words hits (held 0x40, mask 0xC0, sel 0x40): +0x48 = -0x140, +0xB4 = 0x40; the move sees x = -0x140 << 12 */
    {.name = "phase 0, d = 1, e = 1 with D124's row hit: +0x48 = -0x140, +0xB4 = 0x40, x = 0x10000 - 0x140000",
     .state = 0, .mask = 0x0040,
     .in = {B(0x112, 1), B(0x113, 1), H(0x56, 0x400), H(0x150, 0x00C0), H(0x152, 0x0040), H(0x148, 0x0040), H(0x14A, 0x0040)},
     .out = {B(0xA, 2), H(0x116, 0x400), H(0x44, 0x200), B(0x113, 0), B(0x174, 4), C423A0, ANI(0), H(0x48, 0xFEC0), H(0xB4, 0x0040), W(0x1C, 0xFFED0000), H(0x14, 0xFFED), H(0x16, 2),
             H(0x18, 0xFFE2), W(0x24, 0xFFE18000)},
     .lv = 1},
    /* ---- phase 1 ---- */
    {.name = "phase 1, +0xA4 = 1: phase 2", .state = 1, .mask = 0, .in = {B(0xA4, 1)}, .out = {B(0xA, 2)}},
    {.name = "phase 1, +0xA4 = 0: nothing", .state = 1, .mask = 0, .in = {B(0xA4, 0)}},
    {.name = "phase 1, +0xA4 = 2: nothing", .state = 1, .mask = 0, .in = {B(0xA4, 2)}},
    {.name = "phase 1, +0xA4 = 0xFF: nothing", .state = 1, .mask = 0, .in = {B(0xA4, 0xFF)}},
    {.name = "phase 1, +0xA4 = 0x81: nothing", .state = 1, .mask = 0, .in = {B(0xA4, 0x81)}},
    /* ---- phase 2 ---- */
    {.name = "phase 2, +0xA7 = -1, d = 1: +0x44D = 1, phase 4, 423C8 (+0x175 0xFE -> 0xFF), 41DDC(1, 9, 0) with +0xAD = 0x77: +0xAC = 1, +0xA4 = 9; D124",
     .state = 2, .mask = 0,
     .in = {B(0xA7, 0xFF), B(0x112, 1), B(0x175, 0xFE)},
     .out = {B(0x44D, 1), B(0xA, 4), B(0x175, 0xFF), B(0xAC, 1), B(0xA4, 9), H(0x48, 0), POS0},
     .lv = 1},
    {.name = "phase 2, +0xA7 = -1, d = 0: 41DDC(1, 0, 0): +0xA4 = 0",
     .state = 2, .mask = 0,
     .in = {B(0xA7, 0xFF), B(0x112, 0), B(0x175, 0x10)},
     .out = {B(0x44D, 1), B(0xA, 4), B(0x175, 0x11), B(0xAC, 1), B(0xA4, 0), H(0x48, 0), POS0},
     .lv = 1},
    {.name = "phase 2, +0xA7 = -1, d = 2 (not 1): phase 0 for the animation",
     .state = 2, .mask = 0,
     .in = {B(0xA7, 0xFF), B(0x112, 2)},
     .out = {B(0x44D, 1), B(0xA, 4), B(0xAC, 1), B(0xA4, 0), H(0x48, 0), POS0},
     .lv = 1},
    {.name = "phase 2, +0xA7 = -1, d = -1 (0xFF): phase 0",
     .state = 2, .mask = 0,
     .in = {B(0xA7, 0xFF), B(0x112, 0xFF)},
     .out = {B(0x44D, 1), B(0xA, 4), B(0xAC, 1), B(0xA4, 0), H(0x48, 0), POS0},
     .lv = 1},
    {.name = "phase 2, +0xA7 = -1, d = 1, +0xAD = 1 already: 41DDC does nothing (+0xAC, +0xA4 stay)",
     .state = 2, .mask = 0,
     .in = {B(0xA7, 0xFF), B(0x112, 1), B(0xAD, 1)},
     .out = {B(0x44D, 1), B(0xA, 4), H(0x48, 0), POS0},
     .lv = 1},
    {.name = "phase 2, +0xA7 = -1, d = 1, +0xAD = 0xC, +0xA4 = 0x14: phase 0x10 / 2 = 8",
     .state = 2, .mask = 0,
     .in = {B(0xA7, 0xFF), B(0x112, 1), B(0xAD, 0xC), B(0xA4, 0x14)},
     .out = {B(0x44D, 1), B(0xA, 4), B(0xAC, 1), B(0xA4, 8), H(0x48, 0), POS0},
     .lv = 1},
    {.name = "phase 2, +0xA7 = -1, d = 1, +0xAD = 0xC, +0xA4 = 2: -2 wraps to 0x1E, / 2 = 0xF",
     .state = 2, .mask = 0,
     .in = {B(0xA7, 0xFF), B(0x112, 1), B(0xAD, 0xC), B(0xA4, 2)},
     .out = {B(0x44D, 1), B(0xA, 4), B(0xAC, 1), B(0xA4, 0xF), H(0x48, 0), POS0},
     .lv = 1},
    {.name = "phase 2, +0xA7 = 0: only D124 (the move by vz = 0x40)",
     .state = 2, .mask = 0,
     .in = {B(0xA7, 0), B(0x112, 1), H(0x44, 0x0040)},
     .out = {H(0x48, 0), Z40},
     .lv = 1},
    {.name = "phase 2, +0xA7 = 0x7F: only D124", .state = 2, .mask = 0, .in = {B(0xA7, 0x7F)}, .out = {H(0x48, 0), POS0}, .lv = 1},
    {.name = "phase 2, +0xA7 = 0xFE: only D124", .state = 2, .mask = 0, .in = {B(0xA7, 0xFE)}, .out = {H(0x48, 0), POS0}, .lv = 1},
    {.name = "phase 2, +0xA7 = 1: only D124", .state = 2, .mask = 0, .in = {B(0xA7, 1)}, .out = {H(0x48, 0), POS0}, .lv = 1},
    /* ---- phase 3 and 4: 42044 (0x28, 0x28), D124, the sound ---- */
    {.name = "phase 4, nothing pressed: 42044 clears +0xB4, D124 +0x48 = 0, no sound",
     .state = 4, .mask = 0,
     .in = {H(0xB4, 0x1234), B(0xA6, 0x7F)},
     .out = {H(0xB4, 0), H(0x48, 0), POS0},
     .lv = 1},
    {.name = "phase 4, +0xA6 = 0x80: sound 0x91",
     .state = 4, .mask = 0,
     .in = {B(0xA6, 0x80)},
     .out = {H(0xB4, 0), H(0x48, 0), POS0},
     .lv = 1, .nq = 1, .qid = 0x91},
    {.name = "phase 4, +0xA6 = 0xFF (bit 7 of a negative byte): sound 0x91, slot 2",
     .state = 4, .mask = 0,
     .in = {B(0xA6, 0xFF)},
     .out = {H(0xB4, 0), H(0x48, 0), POS0},
     .lv = 1, .nq = 1, .qid = 0x91, .qslot = 2},
    {.name = "phase 4, +0xA6 = 0x40: no sound", .state = 4, .mask = 0, .in = {B(0xA6, 0x40)}, .out = {H(0xB4, 0), H(0x48, 0), POS0}, .lv = 1},
    {.name = "phase 4, +0xA6 = 0x80 with the queue at the sentinel: sound dropped, pointer stays",
     .state = 4, .mask = 0,
     .in = {B(0xA6, 0x80)},
     .out = {H(0xB4, 0), H(0x48, 0), POS0},
     .lv = 1, .nq = 0, .qslot = 3},
    {.name = "phase 4, held 0x10 meets +0x12A 0x10 (+0x128 0x20): 42154 grows +0xB4 0 -> 0x28 (clamp 0x28), +0xB6 = 0x28, +0x56 0x3D8 -> 0x400; D124 leaves +0xB4",
     .state = 4, .mask = 0x0010,
     .in = {H(0x128, 0x0020), H(0x12A, 0x0010), H(0xB4, 0), H(0x56, 0x03D8)},
     .out = {H(0xB4, 0x0028), H(0xB6, 0x0028), H(0x56, 0x0400), H(0x48, 0), POS0},
     .lv = 2},
    {.name = "phase 4, held 0x20 meets +0x128 only: 42154 shrinks +0xB4 0 -> -0x28, +0xB6 = -0x28, +0x56 0x428 -> 0x400",
     .state = 4, .mask = 0x0020,
     .in = {H(0x128, 0x0020), H(0x12A, 0x0010), H(0xB4, 0), H(0x56, 0x0428)},
     .out = {H(0xB4, 0xFFD8), H(0xB6, 0xFFD8), H(0x56, 0x0400), H(0x48, 0), POS0},
     .lv = 2},
    {.name = "phase 4, held 0x30 meets both words (the whole pair): 42044 clears +0xB4",
     .state = 4, .mask = 0x0030,
     .in = {H(0x128, 0x0020), H(0x12A, 0x0010), H(0xB4, 0x1234)},
     .out = {H(0xB4, 0), H(0x48, 0), POS0},
     .lv = 1},
    {.name = "phase 4, D124 row idx 0 hit (held 0x40, +0x148 0xC0, +0x14A 0x40): +0x48 = -0x140, +0xB4 = 0x40, x = 0x10000 - 0x140000",
     .state = 4, .mask = 0x0040,
     .in = {H(0x148, 0x00C0), H(0x14A, 0x0040)},
     .out = {H(0xB4, 0x0040), H(0x48, 0xFEC0), W(0x1C, 0xFFED0000), H(0x14, 0xFFED), H(0x16, 2), H(0x18, 2)},
     .lv = 1},
    {.name = "phase 4, D124 row idx 0 hit, sel miss (+0x14A 0x80): +0x48 = +0x140, +0xB4 = -0x40, x = 0x150000",
     .state = 4, .mask = 0x0040,
     .in = {H(0x148, 0x00C0), H(0x14A, 0x0080)},
     .out = {H(0xB4, 0xFFC0), H(0x48, 0x0140), W(0x1C, 0x00150000), H(0x14, 0x0015), H(0x16, 2), H(0x18, 2)},
     .lv = 1},
    {.name = "phase 4, D124 row idx 0 with held & mask == mask (0xC0): +0x48 = 0",
     .state = 4, .mask = 0x00C0,
     .in = {H(0x148, 0x00C0), H(0x14A, 0x0040)},
     .out = {H(0xB4, 0), H(0x48, 0), POS0},
     .lv = 1},
    {.name = "phase 4, D124 row idx 0 with held & mask == 0 (mask 0x80): +0x48 = 0",
     .state = 4, .mask = 0x0040,
     .in = {H(0x148, 0x0080), H(0x14A, 0x0040)},
     .out = {H(0xB4, 0), H(0x48, 0), POS0},
     .lv = 1},
    {.name = "phase 4, D124 hit but held meets +0x128 | +0x12A (equal to held, 42044 clears +0xB4): D124 leaves +0xB4 = 0",
     .state = 4, .mask = 0x0040,
     .in = {H(0x128, 0x0040), H(0x12A, 0x0040), H(0x148, 0x00C0), H(0x14A, 0x0040), H(0xB4, 0x1234)},
     .out = {H(0xB4, 0), H(0x48, 0xFEC0), W(0x1C, 0xFFED0000), H(0x14, 0xFFED), H(0x16, 2), H(0x18, 2)},
     .lv = 1},
    {.name = "phase 4, +0x112 = 1: D124 reads the row +0x150 (miss: +0x48 = 0) and not the decoy row +0x148 (a hit)",
     .state = 4, .mask = 0x0040,
     .in = {B(0x112, 1), H(0x148, 0x00C0), H(0x14A, 0x0040), H(0x150, 0), H(0x152, 0)},
     .out = {H(0xB4, 0), H(0x48, 0), POS0},
     .lv = 1},
    {.name = "phase 4, +0x112 = 1: the row +0x150 hits (the decoy +0x148 zero): +0x48 = -0x140, +0xB4 = 0x40",
     .state = 4, .mask = 0x0040,
     .in = {B(0x112, 1), H(0x148, 0), H(0x150, 0x00C0), H(0x152, 0x0040)},
     .out = {H(0xB4, 0x0040), H(0x48, 0xFEC0), W(0x1C, 0xFFED0000), H(0x14, 0xFFED), H(0x16, 2), H(0x18, 2)},
     .lv = 1},
    {.name = "phase 4, +0x44 = -0x40: the move adds the half turn (matrix 0x800), z = 0x18000 + 0x40000",
     .state = 4, .mask = 0,
     .in = {H(0x44, 0xFFC0)},
     .out = {H(0xB4, 0), H(0x48, 0), W(0x24, 0x00058000), H(0x14, 1), H(0x16, 2), H(0x18, 6)},
     .lv = 3},
    {.name = "phase 3, +0xA4 = 5: +0x44D = 1, phase 4 (+0xA = 4), then the phase 4 code",
     .state = 3, .mask = 0,
     .in = {B(0xA4, 5), B(0xA6, 0x7F)},
     .out = {B(0x44D, 1), B(0xA, 4), H(0xB4, 0), H(0x48, 0), POS0},
     .lv = 1},
    {.name = "phase 3, +0xA4 = 5, +0xA6 = 0x80: phase 4 and the sound 0x91",
     .state = 3, .mask = 0,
     .in = {B(0xA4, 5), B(0xA6, 0x80)},
     .out = {B(0x44D, 1), B(0xA, 4), H(0xB4, 0), H(0x48, 0), POS0},
     .lv = 1, .nq = 1, .qid = 0x91, .qslot = 1},
    {.name = "phase 3, +0xA4 = 4: stays phase 3, the phase 4 code runs",
     .state = 3, .mask = 0,
     .in = {B(0xA4, 4), B(0xA6, 0x7F)},
     .out = {H(0xB4, 0), H(0x48, 0), POS0},
     .lv = 1},
    {.name = "phase 3, +0xA4 = 6: stays phase 3", .state = 3, .mask = 0, .in = {B(0xA4, 6), B(0xA6, 0x7F)}, .out = {H(0xB4, 0), H(0x48, 0), POS0}, .lv = 1},
    {.name = "phase 3, +0xA4 = 0xFF: stays phase 3, sound 0x91 (+0xA6 = 0xC0)",
     .state = 3, .mask = 0,
     .in = {B(0xA4, 0xFF), B(0xA6, 0xC0)},
     .out = {H(0xB4, 0), H(0x48, 0), POS0},
     .lv = 1, .nq = 1, .qid = 0x91},
    /* ---- phase 5 ---- */
    {.name = "phase 5, d = 0: +9 = 0, the halfword +0xA = 0 (clears +0xB), then +0x4C = 0x30, +0xA = 1; D124",
     .state = 5, .mask = 0,
     .in = {B(0x112, 0), B(0xB, 0x66), B(9, 7)},
     .out = {B(9, 0), B(0xA, 1), B(0xB, 0), H(0x4C, 0x30), H(0x48, 0), POS0},
     .lv = 1},
    {.name = "phase 5, d = 1: 423A0, 41DDC(8, 0, 0) (+0xAD = 0x77 stays: +0xAC = 8, +0xA4 = 0), +0x4C = 0x30, phase 6",
     .state = 5, .mask = 0,
     .in = {B(0x112, 1)},
     .out = {C423A0, B(0x174, 0), B(0xAC, 8), B(0xA4, 0), H(0x4C, 0x30), B(0xA, 6), H(0x48, 0), POS0},
     .lv = 1},
    {.name = "phase 5, d = 2: 423A0, 41DDC(0xA, 0, 0)",
     .state = 5, .mask = 0,
     .in = {B(0x112, 2)},
     .out = {C423A0, B(0x174, 0), B(0xAC, 0xA), B(0xA4, 0), H(0x4C, 0x30), B(0xA, 6), H(0x48, 0), POS0},
     .lv = 1},
    {.name = "phase 5, d = 3: 423A0, 41DDC(6, 0, 0)",
     .state = 5, .mask = 0,
     .in = {B(0x112, 3)},
     .out = {C423A0, B(0x174, 0), B(0xAC, 6), B(0xA4, 0), H(0x4C, 0x30), B(0xA, 6), H(0x48, 0), POS0},
     .lv = 1},
    {.name = "phase 5, d = 1 with +0xAC = 8 and +0xAD = 8: 41DDC(8, 0, 0) finds the animation already last started (nothing); 423A0 still ran (+0x104 = 8, +0x100 = 0x33)",
     .state = 5, .mask = 0,
     .in = {B(0x112, 1), B(0xAC, 8), B(0xAD, 8), B(0xA4, 0x20)},
     .out = {B(0x175, 0xFE), B(0x177, 0), B(0x174, 0), B(0x104, 8), B(0x100, 0x20), H(0x4C, 0x30), B(0xA, 6), H(0x48, 0), POS0},
     .lv = 1},
    {.name = "phase 5, d = 4: nothing but +0x4C, the phase, D124 (row +0x168)",
     .state = 5, .mask = 0,
     .in = {B(0x112, 4)},
     .out = {H(0x4C, 0x30), B(0xA, 6), H(0x48, 0), POS0},
     .lv = 1},
    {.name = "phase 5, d = -1: nothing but +0x4C, the phase, D124 (row +0x140)",
     .state = 5, .mask = 0,
     .in = {B(0x112, 0xFF)},
     .out = {H(0x4C, 0x30), B(0xA, 6), H(0x48, 0), POS0},
     .lv = 1},
    {.name = "phase 5, d = 2 with D124's row +0x158 hit (held 0x40): +0x48 = -0x140, +0xB4 = 0x40",
     .state = 5, .mask = 0x0040,
     .in = {B(0x112, 2), H(0x158, 0x00C0), H(0x15A, 0x0040)},
     .out = {C423A0, B(0x174, 0), B(0xAC, 0xA), B(0xA4, 0), H(0x4C, 0x30), B(0xA, 6), H(0xB4, 0x0040), H(0x48, 0xFEC0), W(0x1C, 0xFFED0000), H(0x14, 0xFFED), H(0x16, 2), H(0x18, 2)},
     .lv = 1},
    /* ---- phase 6 ---- */
    {.name = "phase 6, +0xA6 = 1: the action ends: +9 = 0, +0xA = 0, +0x116 = 0, +0x112 = 0, +0x44 = 0, +0xB4 = 0, 423C8, 41DDC(0, 0, 0): +0xAC = 0, +0xA4 = 0",
     .state = 6, .mask = 0,
     .in = {B(0xA6, 1), B(0x112, 3), H(0x116, 0x555), H(0x44, 0x77), H(0xB4, 0x33), B(9, 7), B(0xB, 0x44), B(0x175, 0xFE)},
     .out = {B(9, 0), B(0xA, 0), B(0xB, 0), H(0x116, 0), B(0x112, 0), H(0x44, 0), H(0xB4, 0), B(0x175, 0xFF), B(0xAC, 0), B(0xA4, 0)}},
    {.name = "phase 6, +0xA6 = 1 with +0xAD = 0: 41DDC(0, 0, 0) finds the animation already last started",
     .state = 6, .mask = 0,
     .in = {B(0xA6, 1), B(0xAD, 0)},
     .out = {B(9, 0), B(0xA, 0), B(0xB, 0), H(0x116, 0), B(0x112, 0), H(0x44, 0), H(0xB4, 0), B(0x175, 0xFF)}},
    {.name = "phase 6, +0xA6 = 0: nothing", .state = 6, .mask = 0, .in = {B(0xA6, 0)}},
    {.name = "phase 6, +0xA6 = 2: nothing", .state = 6, .mask = 0, .in = {B(0xA6, 2)}},
    {.name = "phase 6, +0xA6 = 0x81 (-127): nothing", .state = 6, .mask = 0, .in = {B(0xA6, 0x81)}},
    {.name = "phase 6, +0xA6 = 0xFF (-1): nothing", .state = 6, .mask = 0, .in = {B(0xA6, 0xFF)}},
    /* ---- phase 7 and above: nothing ---- */
    {.name = "phase 7: nothing", .state = 7, .mask = 0x0010, .in = {B(0xA4, 1), B(0xA6, 1), B(0xA7, 0xFF)}},
    {.name = "phase 8: nothing", .state = 8, .mask = 0x0010, .in = {B(0xA4, 5), B(0xA6, 0x80)}},
    {.name = "phase 0x80: nothing", .state = 0x80, .mask = 0x0010, .in = {B(0xA4, 1), B(0xA7, 0xFF)}},
    {.name = "phase 0xFF: nothing", .state = 0xFF, .mask = 0xFFFF, .in = {B(0xA4, 1), B(0xA6, 1), B(0xA7, 0xFF)}},
};

static void build_want(const Fx *x, const Img *init, Img *want) {
    u32 k;

    *want = *init;
    for (k = 0; k < sizeof(x->out) / sizeof(x->out[0]) && x->out[k].n; k++)
        put_st(want->rec, &x->out[k]);
    if (x->nq) {
        u8 *slot = want->q + 0x14 * (u32)x->qslot;

        slot[0] = 0;
        slot[2] = (u8)x->qid;
        slot[3] = (u8)(x->qid >> 8);
        memset(slot + 4, 0, 8);
        want->qptr = init->qptr + 0x14;
    }
    if (x->lv) {
        const u32 *rt = rt_words[x->lv - 1];

        for (k = 0; k < 5; k++)
            want->gte[32 + k] = rt[k];
        want->gte[9] = 0;
        want->gte[10] = 0;
        want->gte[11] = 0;
        want->gte[25] = 0;
        want->gte[26] = 0;
        want->gte[27] = 0;
        want->gte[28] = want->gte[29] = 0;
        want->gte[32 + 31] = 0;
    }
}

typedef struct {
    unsigned n_cases, ph[8], cell[4][4], d_bad, e_bad[4], call, nocall, p1_hit, p1_miss, p2_hit, p2_miss, p2_d1, p2_d_other, p3_five, p3_other, snd, nosnd, p5[5], p6_hit, p6_miss, sentinel, rot_run, rot_tab;
} Counts;
static Counts ct;
static unsigned fx_fail;

static void gte_pattern(void) {
    u32 g[64], k;

    for (k = 0; k < 64; k++)
        g[k] = rng();
    pc_gte_set_regs(g);
}

static void queue_pattern(int slot) {
    u32 k, p;

    for (k = 0; k < QLEN; k++)
        ps1ram[QBASE + k] = (u8)(0xC3 + 5 * k);
    for (k = 0; k < QELEN; k++)
        ps1ram[QSENT + k] = (u8)(0x6B + 3 * k);
    p = slot == 3 ? QA(QSENT) : QA(QBASE + 0x14u * (u32)slot);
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

/* a run left a byte outside the windows or in the scratchpad changed: fail, and restore the whole state for the next */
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

static void run_one(const Fx *x, const char *what) {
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
    model(rec_at(0), &st);
    stray_store();
    check_outside(what, "the model");
    img_get(&img_m);
    if (g_dirty) {
        restore_base();
        g_dirty = 0;
    }
    img_put(&init);
    func_8003CD4C(rec_at(0));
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
        int k, j;
        u32 sent;

        ct.n_cases++;
        for (k = 0; k < 8; k++)
            ct.ph[k] += st.ph[k] > 0;
        for (k = 0; k < 4; k++) {
            for (j = 0; j < 4; j++)
                ct.cell[k][j] += st.cell[k][j] > 0;
            ct.e_bad[k] += st.e_bad[k] > 0;
        }
        ct.d_bad += st.d_bad > 0;
        ct.call += st.call > 0;
        ct.nocall += st.nocall > 0;
        ct.p1_hit += st.p1_hit > 0;
        ct.p1_miss += st.p1_miss > 0;
        ct.p2_hit += st.p2_hit > 0;
        ct.p2_miss += st.p2_miss > 0;
        ct.p2_d1 += st.p2_d1 > 0;
        ct.p2_d_other += st.p2_d_other > 0;
        ct.p3_five += st.p3_five > 0;
        ct.p3_other += st.p3_other > 0;
        ct.snd += st.snd > 0;
        ct.nosnd += st.nosnd > 0;
        for (k = 0; k < 5; k++)
            ct.p5[k] += st.p5[k] > 0;
        ct.p6_hit += st.p6_hit > 0;
        ct.p6_miss += st.p6_miss > 0;
        memcpy(&sent, ps1ram + QPTR, 4);
        ct.sentinel += sent == QA(QSENT);
        if (img_c.gte[34] == 0x1000u) { /* the move ran (RotMatrixY: m11 = 0x1000, m12 = 0) */
            ct.rot_run++;
            ct.rot_tab += ((img_c.gte[32] | img_c.gte[33]) & 0xFFFFu) != 0; /* m00 | m02 = cos | sin of the angle: nonzero only with the sine table present */
        }
    }
}

static void fx_run(const Fx *x) {
    u32 k;

    base_setup();
    rec_at(0)[0xA] = x->state;
    wr16(rec_at(0), 0x11C, x->mask);
    for (k = 0; k < sizeof(x->in) / sizeof(x->in[0]) && x->in[k].n; k++)
        put_st(rec_at(0), &x->in[k]);
    gte_pattern();
    queue_pattern(x->qslot);
    run_one(x, x->name);
}

static u32 pick16(void) {
    static const u16 set[] = {0, 0x10, 0x20, 0x30, 0x40, 0x0F, 0xC0, 0x1000, 0x8000};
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

static u8 pickd(void) {
    u32 r = rng() % 16;

    if (r < 11)
        return (u8)rnd(-1, 4);
    if (r < 13)
        return (u8)rnd(-5, 9);
    return (u8)rnd(-16, 0x7F);
}

static void run_case(void) {
    u8 *r;
    u32 k, t;
    char what[32];

    base_setup();
    r = rec_at(0);
    t = rng() % 16;
    r[0xA] = t < 14 ? (u8)(rng() % 7) : (u8)(rng() % 2 ? 7 + rng() % 4 : 0x80 + rng() % 128);
    wr16(r, 0x11C, pick16());
    for (k = 0x128; k < 0x130; k += 2)
        wr16(r, (s32)k, pick16());
    for (k = 0x130; k < 0x170; k += 2)
        wr16(r, (s32)k, pick16());
    r[0x112] = pickd();
    r[0x113] = rng() % 3 ? (u8)rnd(-1, 4) : (u8)rng();
    r[0xA4] = rng() % 3 == 0 ? (u8)rnd(0, 6) : rng() % 2 ? 1 : rng() % 2 ? 5 : (u8)rng();
    r[0xA6] = rng() % 3 == 0 ? 0x80 : rng() % 3 == 0 ? 1 : (u8)rng();
    r[0xA7] = rng() % 3 ? 0xFF : (u8)rng();
    r[0xAC] = (u8)rng();
    r[0xAD] = rng() % 3 == 0 ? 1 : rng() % 3 == 0 ? 0xC : rng() % 4 == 0 ? r[0xAC] : (u8)rng();
    r[0x174] = (u8)rng();
    r[0x175] = (u8)rng();
    r[0x177] = (u8)rng();
    r[9] = (u8)rng();
    r[0x44D] = (u8)rng();
    wr16(r, 0x44, (u32)pickv());
    wr16(r, 0x46, (u32)pickv());
    wr16(r, 0x48, (u32)pickv());
    wr16(r, 0x4C, rng());
    wr16(r, 0x56, rng() % 2 ? (u32)(rng() % 4) * 0x400u : rng());
    wr16(r, 0x116, rng() % 3 ? 0 : rng());
    wr16(r, 0xB4, rng() % 4 ? (u32)rnd(-0x30, 0x30) : rng());
    for (k = 0; k < 3; k++) {
        s32 p = (s32)rng() >> 3;

        memcpy(r + 0x1C + 4 * k, &p, 4);
    }
    gte_pattern();
    queue_pattern(rng() % 5 == 0 ? 3 : (int)(rng() % 3));
    snprintf(what, sizeof(what), "random case %u", ct.n_cases);
    run_one(NULL, what);
}

/* the model-only control: each wrong model must be rejected by the actual row runner on at least one row: 1 d = 0 stores +0x116 = 0x100, 2 d = 1 stores 0x200, 3 the pick 9 is 7
 * (d = 1, e = 3 and the like), 4 d = 3 stores +0x400, 5 423A0 never runs in phase 0, 6 phase 0 adds 1 to the phase, 7 phase 0 ORs 2 into +0x174, 8 phase 1 tests +0xA4 == 2, 9 phase 2
 * tests +0xA7 == 1, 10 phase 2 omits +0x44D, 11 phase 2's 9 is for d == 2, 12 phase 3 tests +0xA4 == 4, 13 the sound bit is 0x40, 14 the sound is 0x92, 15 phase 5 d = 0 clears only the
 * byte +0xA, 16 phase 5 d = 2 plays 8, 17 phase 5 stores +0x4C = 0x20, 18 phase 6 fires on +0xA6 == 0 */
#define N_WRONG 18
static void model_controls(void) {
    int w, i;

    for (w = 1; w <= N_WRONG; w++) {
        unsigned rejected = 0;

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

/* the stray-store controls: one byte of ps1ram outside the windows (low RAM, the middle, the last byte) and one of the scratchpad, changed after the model and after the C of a row, must
 * each be seen by the whole-memory comparison (a failure counted quietly), and the state is restored afterwards */
static void stray_controls(void) {
    static const struct {
        int sp;
        u32 off;
    } sites[] = {{0, 0x1000}, {0, 0x100000}, {0, PS1_RAM_SIZE - 1}, {0, TAB_OFF - 1}, {0, TAB_OFF}, {0, TAB_OFF + TAB_LEN / 2}, {0, TAB_OFF + TAB_LEN - 1}, {0, TAB_OFF + TAB_WIN}, {0, CH_REC - 1}, {0, CH_REC + CH_LEN}, {1, 0}, {1, 0x100}, {1, PS1_SCRATCH_SIZE - 1}};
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

void functest_func_8003CD4C(void) {
    int i;
    static u8 saved_rec[CH_LEN];
    static Img saved;
    int tab_ok = 1;

    FT_CHECK((u32)((u8 *)D_80092348 - ps1ram) == TAB_OFF);
    memcpy(orig_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(orig_sp, g_scratch, PS1_SCRATCH_SIZE);
    img_get(&saved);
    memcpy(saved_rec, rec_at(0), CH_LEN);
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
        fprintf(stderr,
                "8003CD4C counts: cases %u phases %u %u %u %u %u %u %u %u cells %u %u %u %u / %u %u %u %u / %u %u %u %u / %u %u %u %u d-bad %u e-bad %u %u %u %u call %u nocall %u p1 %u %u p2 %u %u d1 %u other %u "
                "p3 five %u other %u snd %u %u p5 %u %u %u %u %u p6 %u %u sentinel %u rot-run %u rot-tab %u\n",
                ct.n_cases, ct.ph[0], ct.ph[1], ct.ph[2], ct.ph[3], ct.ph[4], ct.ph[5], ct.ph[6], ct.ph[7], ct.cell[0][0], ct.cell[0][1], ct.cell[0][2], ct.cell[0][3], ct.cell[1][0], ct.cell[1][1],
                ct.cell[1][2], ct.cell[1][3], ct.cell[2][0], ct.cell[2][1], ct.cell[2][2], ct.cell[2][3], ct.cell[3][0], ct.cell[3][1], ct.cell[3][2], ct.cell[3][3], ct.d_bad, ct.e_bad[0], ct.e_bad[1],
                ct.e_bad[2], ct.e_bad[3], ct.call, ct.nocall, ct.p1_hit, ct.p1_miss, ct.p2_hit, ct.p2_miss, ct.p2_d1, ct.p2_d_other, ct.p3_five, ct.p3_other, ct.snd, ct.nosnd, ct.p5[0], ct.p5[1],
                ct.p5[2], ct.p5[3], ct.p5[4], ct.p6_hit, ct.p6_miss, ct.sentinel, ct.rot_run, ct.rot_tab);
    for (i = 0; i < 7; i++)
        FT_CHECK(ct.ph[i] > 500);
    FT_CHECK(ct.ph[7] > 500);
    {
        int k, j;

        for (k = 0; k < 4; k++) {
            for (j = 0; j < 4; j++)
                FT_CHECK(ct.cell[k][j] > 20);
            FT_CHECK(ct.e_bad[k] > 50);
        }
    }
    FT_CHECK(ct.d_bad > 50 && ct.call > 500 && ct.nocall > 100);
    FT_CHECK(ct.p1_hit > 100 && ct.p1_miss > 100 && ct.p2_hit > 100 && ct.p2_miss > 100 && ct.p2_d1 > 100 && ct.p2_d_other > 100);
    FT_CHECK(ct.p3_five > 100 && ct.p3_other > 100 && ct.snd > 100 && ct.nosnd > 100);
    for (i = 0; i < 5; i++)
        FT_CHECK(ct.p5[i] > 50);
    FT_CHECK(ct.p6_hit > 100 && ct.p6_miss > 100 && ct.sentinel > 500);
    FT_CHECK(ct.rot_run > 5000 && ct.rot_tab > 3000); /* the move ran in many cases and, with the table present, rotated by cos / sin */
    FT_CHECK(table_hash() == tab_hash); /* the table is still the intended one after the sweep */
    memcpy(ps1ram + TAB_OFF, saved.tab, TAB_WIN);
    img_put(&saved);
    memcpy(rec_at(0), saved_rec, CH_LEN);
    FT_CHECK(memcmp(ps1ram, orig_ram, PS1_RAM_SIZE) == 0 && memcmp(g_scratch, orig_sp, PS1_SCRATCH_SIZE) == 0);
}
