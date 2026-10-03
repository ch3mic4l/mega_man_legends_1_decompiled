/* Psy-Q LIBGTE, natively (docs/pc-port.md, "libgte set-up and libsys"): the three set-up calls the game's start-up makes and the
 * sine and cosine table lookups. The set-up calls write the GTE control registers through the PC GTE's own register path
 * (include/gte.h -> src/pc/gte/); the lookups read the library's table in `ps1ram`, by its data symbol, the way the game's own
 * code does.
 *
 * Sources: the values the original library left in the control registers when ROCK_NEO.EXE called it, read back in PCSX-Redux
 * ([M]: the M7 study, .team/m7-design-r1-report.md C.3; registers and values only, no library code consulted), psx-spx for the
 * register numbers and layouts ("GTE Registers": OFX/OFY are 16.16 in the high half of the word, H is the projection plane
 * distance) and, for the lookup rule, the library's inputs and outputs against the table's bytes ([M]: rsin and rcos were run on
 * 20,000 random 32-bit angles, the extremes and every input in -9000..8999 and each result compared with the rule below; the library's
 * code is not copied, docs/legal.md). */
#include "psyq/libgte.h"

#include "gte.h"

/* control register numbers (psx-spx, "GTE Registers") */
enum { CREG_OFX = 24, CREG_OFY = 25, CREG_H = 26, CREG_DQA = 27, CREG_DQB = 28, CREG_ZSF3 = 29, CREG_ZSF4 = 30 };

/* The library's quarter-wave table, a main data symbol (splat's name; the PC build's syms.ld places it in ps1ram at the PS1 offset).
 * 1,025 halfwords, entry i = round(4096 * sin(i * 2 pi / 4096)) for i = 0 .. 1024, so [1024] is 4096; 2 bytes of padding follow in the
 * original image. Not a C object of this project yet: the symbol (or its rename) moves with the data's conversion to C. */
extern s16 D_80092348[1025];

#define ANGLE_MASK 0xFFFu       /* 4096 steps per turn */
#define QUARTER 1024u

/* [M] 0 at the quarter points that are a zero crossing, +-4096 (the table's last entry) at the peaks; the angle is taken modulo 4096
 * as an unsigned value, so a negative or oversized angle wraps (measured for the whole 32-bit range, not only the +-8192 the game
 * passes). Quadrant symmetry: the table is read forward in the first, backward in the second (from the half turn), and negated in
 * the third and fourth. */
s32 rsin(s32 a) {
    u32 x = (u32)a & ANGLE_MASK;

    if (x <= QUARTER) {
        return D_80092348[x];
    }
    if (x <= 2 * QUARTER) {
        return D_80092348[2 * QUARTER - x];
    }
    if (x <= 3 * QUARTER) {
        return -D_80092348[x - 2 * QUARTER];
    }
    return -D_80092348[4 * QUARTER - x];
}

/* [M] cos(a) = sin(a + a quarter turn): the same lookup shifted by 1024 (the addition wraps as an unsigned value). */
s32 rcos(s32 a) {
    return rsin((s32)((u32)a + QUARTER));
}

/* [M] InitGeom: the original left OFX = OFY = 0, H = 0x3E8 (1000), DQA = 0xFFFFEF9E (-0x1062), DQB = 0x01400000, ZSF3 = 0x155,
 * ZSF4 = 0x100. In the recording only OFX, OFY, H and DQA were seen to change; DQB, ZSF3 and ZSF4 were already at those values
 * (LOGO had called InitGeom before ROCK_NEO.EXE did), so these three are [A]: the values are those of an earlier call, assumed to be
 * the library's constants. The cold-start probe (the M7 study's task 3, C.5 item 2) runs the original InitGeom after garbage was
 * written to these registers and retires the assumption. The original also sets the CU2 bit of the CP0 status register; the PC has
 * no CP0 and a GTE that is always enabled. */
void InitGeom(void) {
    gte_ctc2(CREG_OFX, 0u);
    gte_ctc2(CREG_OFY, 0u);
    gte_ctc2(CREG_H, 0x3E8u);
    gte_ctc2(CREG_DQA, 0xFFFFEF9Eu);      /* [M] seen to change */
    gte_ctc2(CREG_DQB, 0x01400000u);      /* [A] */
    gte_ctc2(CREG_ZSF3, 0x155u);          /* [A] */
    gte_ctc2(CREG_ZSF4, 0x100u);          /* [A] */
}

/* [M] OFX = x << 16, OFY = y << 16 (the screen offset in 16.16): SetGeomOffset(0xA0, 0x78) left 0x00A00000 and 0x00780000. */
void SetGeomOffset(s32 ofx, s32 ofy) {
    gte_ctc2(CREG_OFX, (u32)ofx << 16);
    gte_ctc2(CREG_OFY, (u32)ofy << 16);
}

/* [M] H = h: SetGeomScreen(0x180) left H = 0x180. */
void SetGeomScreen(s32 h) {
    gte_ctc2(CREG_H, (u32)h);
}
