#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "gte.h"
#include "psyq/libgte.h"
#include "psyq/libetc.h"

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_800320B8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_800321C8);

void func_80033A28(u8 *arg0);
void func_8003346C(u8 *arg0);

/* Selects animation arg1 of the record and its entry arg2 (8-byte steps), caches their addresses and reloads the pose. */
void func_800322A8(u8 *arg0, s32 arg1, s32 arg2) {
    u32 anim;
    u32 entry;

    anim = PS1_P(u32, *(u32 *)(arg0 + 0x90))[arg1]; /* PS1-layout */
    arg2 = arg2 * 8;
    arg0[0xAC] = arg1;
    *(u32 *)(arg0 + 0x94) = anim;
    entry = anim + arg2;
    *(u32 *)(arg0 + 0x98) = entry;
    *(u32 *)(arg0 + 0xA4) = *PS1_P(u32, entry);
    func_80033A28(arg0);
    func_8003346C(arg0);
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80032304);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_8003234C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_800323FC);

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence by the title-rung RAM compare (M7); until then make nonmatching-check. Matching stopped at 18 differing lines (the original's frame is 8 bytes larger and the control byte lives in two registers; not understood). */
/* Animation tick: counts the record's delay (byte +0xA5) down; at 0 reads the current entry's control byte (+3): negative with the low 7 bits
 * selecting another entry (jump) or -1 (restart this entry's delay from its byte +1), otherwise the next entry (8 bytes on). Then reloads the pose. */
void func_80032488(u8 *arg0) {
    u8 *entry = PS1_P(u8, *(u32 *)(arg0 + 0x98)); /* PS1-layout */
    s32 op;
    u32 next;

    arg0[0xA5] -= 1;
    if (arg0[0xA5] == 0) {
        op = (s8)entry[3];
        if (op < 0) {
            if (op == -1) {
                arg0[0xA5] = entry[1];
            } else {
                next = *(u32 *)(arg0 + 0x94) + (op & 0x7F) * 8;
                *(u32 *)(arg0 + 0x98) = next;
                *(u32 *)(arg0 + 0xA4) = *PS1_P(u32, next);
            }
        } else {
            entry = PS1_P(u8, *(u32 *)(arg0 + 0x98));
            *(u32 *)(arg0 + 0x98) = PS1_A(entry) + 8;
            *(u32 *)(arg0 + 0xA4) = *(u32 *)(entry + 8);
        }
    }
    func_80033A28(arg0);
    func_8003346C(arg0);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80032488);
#endif

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80032538);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_800325D4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_800329D4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_800331A0);

extern u8 D_800BC728[]; /* extent unknown; incomplete array preserves absolute addressing */
extern u8 *D_80098A80;

void func_800333A0(void) {
    D_80098A80 = D_800BC728;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_800333B4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_8003340C);

void func_80033598(u8 *arg0, MATRIX *m);

/* Builds the rotation matrix of the yaw word at +0x56 of the record and hands it on. */
void func_8003346C(u8 *arg0) {
    SVECTOR r;
    MATRIX m;

    r.vx = 0;
    r.vy = *(u16 *)(arg0 + 0x56); /* PS1-layout */
    r.vz = 0;
    RotMatrix(&r, &m);
    func_80033598(arg0, &m);
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_800334C4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80033500);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_8003354C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80033598);

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence by the title-rung RAM compare (M7); until then make nonmatching-check. */
void func_80017684(s32 *src, s32 *dst, s32 count);

/* Unpacks the animation frame the record selects (the table of tables at +0xA0 indexed by its byte +0xAC, then the entry its byte at +0x98's
 * target picks: 0x20 words, copied to scratchpad 0x180) into 25 vectors of three halfwords and a skipped pad halfword at scratchpad 0x120:
 * the frame is a stream of 75 little-endian 12-bit fields; the first vector (the root) is then sign-extended. */
void func_80033A28(u8 *arg0) {
    u32 *tab = PS1_P(u32, *(u32 *)(arg0 + 0xA0)); /* PS1-layout */
    u32 *frames = PS1_P(u32, tab[arg0[0xAC]]);
    u8 *in = MEMMAP_PTR(SCRATCHPAD(0x180));
    u16 *out = MEMMAP_PTR(SCRATCHPAD(0x120));
    s32 k;

    func_80017684(PS1_P(s32, frames[*PS1_P(u8, *(u32 *)(arg0 + 0x98))]), (s32 *)in, 0x20);
    for (k = 0; k < 75; k++) {
        u32 bit = k * 12;
        u32 v = (in[bit >> 3] | (in[(bit >> 3) + 1] << 8)) >> (bit & 7);

        out[(k / 3) * 4 + k % 3] = v & 0xFFF;
    }
    out[0] = (s16)(out[0] << 4) >> 4;
    out[1] = (s16)(out[1] << 4) >> 4;
    out[2] = (s16)(out[2] << 4) >> 4;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80033A28);
#endif

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80033D80);

extern s32 D_80098560, D_80098564, D_80098568;
extern s32 D_800988E0[], D_80098798[]; /* [] for the NON_MATCHING link (outside the gp window) */
extern s8 D_8009A306[], D_8009A31A[], D_8009A32E[], D_8009A342[]; /* the first bytes of four 0x14-byte entries */

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence by the title-rung RAM compare (M7); until then make nonmatching-check. Matches byte for byte with the []-declared externs; kept FUNCTIONAL (unsized externs for scalars). */
void func_80033EBC(void) {
    D_800988E0[0] = 0;
    D_80098798[0] = 0xFF;
    D_8009A306[0] = 0;
    D_8009A31A[0] = 0;
    D_8009A32E[0] = 0;
    D_8009A342[0] = 0;
    D_80098560 = 0;
    D_80098564 = 0;
    D_80098568 = 0;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80033EBC);
#endif

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80033F04);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_800341BC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_8003430C);

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence by the title-rung RAM compare (M7); until then make nonmatching-check. */
extern s32 D_80097D08;
extern u8 D_800A2F4E[], D_80097D00[], D_800B51B0[]; /* D_800A2F4E: the 12-byte records of the pairing below (PS1-layout) */
extern s32 D_800D9BE4[], D_800D9BF4[], D_800D9BF8[];
void func_80034EB8(void);
s32 func_800358F0(u8 *arg0);
void func_800346AC(u32 *pi, u32 *pj);

/* Runs func_80034EB8 and func_800358F0 (its result goes to D_80097D08), then, when D_800988E0 (the record count, cleared here) is 2 or more,
 * pairs every record i with every later j: when the table D_80097D00 lets the class (halfword +0 >> 13) of i, shifted by the class of j,
 * set bit 7 and the high bytes of the words at +2 differ, calls func_800346AC with the two indices (it may move them). The frame counts
 * of the two passes (VSync(1) differences) go to D_800D9BF4 and D_800D9BF8. */
void func_8003450C(void) {
    u32 i, j;
    u32 n;

    D_800D9BE4[0] = VSync(1);
    func_80034EB8();
    D_80097D08 = func_800358F0(D_800B51B0);
    n = D_800988E0[0];
    D_800988E0[0] = 0;
    if (n < 2) {
        return;
    }
    D_800D9BF4[0] = (VSync(1) - D_800D9BE4[0]) & 0xFFFF;
    for (i = 0; i < n - 1; i++) {
        for (j = i + 1; j < n; j++) {
            u32 ci = *(u16 *)(D_800A2F4E + i * 12) >> 13; /* PS1-layout */
            u32 cj = *(u16 *)(D_800A2F4E + j * 12) >> 13;

            if (((D_80097D00[ci] << cj) & 0x80) != 0
                && (*(u32 *)(D_800A2F4E + 2 + i * 12) >> 24) != (*(u32 *)(D_800A2F4E + 2 + j * 12) >> 24)) {
                func_800346AC(&i, &j);
            }
        }
    }
    D_800D9BF8[0] = (VSync(1) - D_800D9BE4[0]) & 0xFFFF;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_8003450C);
#endif

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_800346AC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80034EB8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_8003545C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_800354E0);

extern u32 D_800BE478[]; /* 24 stored addresses of objects (C1) */

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence by the title-rung RAM compare (M7); until then make nonmatching-check. A handwritten asm function (GTE), no C form was tried to match. */
/* Loads the GTE rotation matrix and control registers 0-7 from the eight scratchpad words at 0x08..0x24, then for each of the
 * 24 objects whose bit (31 - n of D_80098798, low byte ignored) is set transforms the vertex at object+0xBC with RTPS and clears the
 * two words at +0xBC and +0xC0. The original also leaves SZ3 / 4 and SXY2 in two dead stack slots; not kept. */
void func_80035508(void) {
    u32 *sp = MEMMAP_PTR(SCRATCHPAD(8));
    u32 bits;
    s32 i;

    gte_ctc2(0, sp[0]);
    gte_ctc2(1, sp[1]);
    gte_ctc2(2, sp[2]);
    gte_ctc2(3, sp[3]);
    gte_ctc2(4, sp[4]);
    gte_ctc2(5, sp[5]);
    gte_ctc2(6, sp[6]);
    gte_ctc2(7, sp[7]);
    bits = D_80098798[0] & ~0xFFu;
    if (bits == 0) {
        return;
    }
    for (i = 0; i < 0x18; i++, bits <<= 1) {
        if (bits > 0x7FFFFFFF) {
            u8 *obj = PS1_P(u8, D_800BE478[i]);

            gte_lwc2(0, obj, 0xBC);
            gte_lwc2(1, obj, 0xC0);
            gte_rtps();
            *(s32 *)(obj + 0xBC) = 0; /* PS1-layout */
            *(s32 *)(obj + 0xC0) = 0;
        }
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80035508);
#endif

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_800355F0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80035724);

void func_800358E8(void) {
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_800358F0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80035C90);

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence by the title-rung RAM compare (M7); until then make nonmatching-check. */
extern u8 D_8009F108[], D_800C3580[], D_8009CF88[], D_800B51B0[]; /* pools of 16 records of 0x3C0, 4 of 0x5A4 and 32 of 0x10C; Player_work (PS1-layout) */

/* The squared distance (in half units) from the point (px, pz) to each live record of one pool, stored at +0x80 + 4 * player: -1 past
 * 0x10000000, else shifted left by 2. */
static void Near_pool(u8 *rec, s32 count, s32 stride, s32 px, s32 pz, s32 slot) {
    s32 i;

    for (i = 0; i < count; i++, rec += stride) {
        u32 d;
        s32 dx, dz;

        if ((rec[0] | 1) == 0) { /* always false: the original ors the flag byte with 1 */
            continue;
        }
        dx = (*(s16 *)(rec + 0x14) - px) >> 1; /* PS1-layout */
        dz = (*(s16 *)(rec + 0x18) - pz) >> 1;
        d = dx * dx + dz * dz;
        if (d > 0x10000000) {
            *(s32 *)(rec + 0x80 + slot) = -1;
        } else {
            *(s32 *)(rec + 0x80 + slot) = d << 2;
        }
    }
}

/* For both players, the distance of every record of the three pools to the player's position (the halfwords at +0x14 and +0x18 of its
 * record in Player_work, 0x5F4 apart): see Near_pool. */
void func_8003606C(void) {
    s32 p;

    for (p = 0; p < 2; p++) {
        u8 *pl = D_800B51B0 + p * 0x5F4;
        s32 px = *(s16 *)(pl + 0x14);
        s32 pz = *(s16 *)(pl + 0x18);

        Near_pool(D_8009F108, 16, 0x3C0, px, pz, p * 4);
        Near_pool(D_800C3580, 4, 0x5A4, px, pz, p * 4);
        Near_pool(D_8009CF88, 32, 0x10C, px, pz, p * 4);
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_8003606C);
#endif

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80036294);

void func_80036470(u8 *arg0) {
    arg0[7] = 0;
}

/* PS1-layout: byte fields at 6, 7 and 0xF of an unidentified record */
void func_80036478(u8 *arg0, u8 arg1, u32 arg2) {
    arg0[6] = arg1;
    arg0[0xF] = arg2 >> 4;
    arg0[7] = 0;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_8003648C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_800364B0);

extern u16 D_800BC81C[]; /* the fog start distance; [] for the NON_MATCHING link (outside the gp window) */

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence by the title-rung RAM compare (M7); until then make nonmatching-check. Matches byte for byte with the []-declared externs; kept FUNCTIONAL (unsized externs for scalars). */
void func_8003697C(void) {
    *(s8 *)MEMMAP_PTR(SCRATCHPAD(0x74)) = 0;
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x06)) = 0xE00;
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x76)) = 0xE00;
    SetFogNear(D_800BC81C[0], 0x180);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_8003697C);
#endif

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_800369C0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80036A1C);

void func_80036A78(s16 arg0) {
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x76)) = arg0;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80036A88);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80036B00);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80036B40);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80036C50);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80036D40);

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence by the title-rung RAM compare (M7); until then make nonmatching-check. */
extern u8 D_800BADB0[], D_800BC7F8[], D_8009A350[], D_800C0DC0[]; /* destinations (PS1-layout) */
void func_800176DC(void *src, void *dst, s32 blocks);

typedef struct {
    u32 w[10];
} Blk28; /* 0x28 bytes, copied whole */
PS1_LAYOUT(Blk28, 0x28);

/* Installs a scene's environment: copies 8 blocks of 32 bytes from src to D_800BADB0, the 0x28-byte record p to D_800BC7F8 (and from there
 * to D_8009A350) and to D_800C0DC0, sets the far colour from p's bytes +0x20..+0x22 and the fog start from its halfword +0x24 (projection
 * distance 0x180), and puts byte +0x23 at scratchpad 0x78. */
void func_800371A0(u8 *src, u8 *p) {
    func_800176DC(src, D_800BADB0, 8);
    *(Blk28 *)D_800BC7F8 = *(Blk28 *)p;
    *(Blk28 *)D_8009A350 = *(Blk28 *)D_800BC7F8;
    SetFarColor(p[0x20], p[0x21], p[0x22]);
    SetFogNear(*(u16 *)(p + 0x24), 0x180); /* PS1-layout */
    *(Blk28 *)D_800C0DC0 = *(Blk28 *)p;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x78)) = p[0x23];
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_800371A0);
#endif

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80037440);
