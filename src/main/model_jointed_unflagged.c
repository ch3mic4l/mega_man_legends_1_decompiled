#include "common.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "psyq/libgte.h"
#include "gte.h"
#include "jointdraw.h"

#ifdef NON_MATCHING
/* FUNCTIONAL; equivalence test: src/pc/functest/Model_draw_jointed_unflagged.c. Hands every 0x560-byte record whose flag byte has bit 1 set to the jointed model drawer
 * Model_draw_jointed_unflagged: 4 records below JOINTREC_A_END, then 16 below JOINTREC_B_END, each sweep highest first. No caller in the PS1 image. The original builds
 * both end addresses as lui/ori pairs that cc1 folds into lui/addiu (docs/hard/hard-m7-lane4d.md), the only difference. Stays FUNCTIONAL (user 2026-11-27, mainpromo6 Q2):
 * an end pointer decremented before the flag test leaves 1 line, the counter `li` assembled as `ori` where GAS gives `addiu`; with its sibling Model_draw_jointed_pools'
 * lui/ori/addu load, a form no maspsx emits (likely an object built by an older aspsx), so no assembler setting or file split is tried (docs/hard/hard-m7-mainq1.md). */
void Model_draw_jointed_unflagged(u8 *obj);
void Model_draw_jointed_pools_unflagged(void) {
    u8 *rec;
    s32 n;

    rec = (u8 *)MEMMAP_PTR(JOINTREC_A_END) - 0x560; /* PS1-layout: the record stride */
    n = 4;
    do {
        n--;
        if (rec[0] & 2) /* PS1-layout: the record's flag byte */
            Model_draw_jointed_unflagged(rec);
        rec -= 0x560; /* PS1-layout */
    } while (n != 0);
    rec = (u8 *)MEMMAP_PTR(JOINTREC_B_END) - 0x560; /* PS1-layout */
    n = 16;
    do {
        n--;
        if (rec[0] & 2) /* PS1-layout: the record's flag byte */
            Model_draw_jointed_unflagged(rec);
        rec -= 0x560; /* PS1-layout */
    } while (n != 0);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/model_jointed_unflagged", Model_draw_jointed_pools_unflagged);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL; equivalence test: src/pc/functest/Model_draw_jointed_unflagged.c. 6 differing lines, score 125, 1,248 B against 1,252 B (tools/diff.py --nonmatching;
 * 29 lines, 645 before gte_swc2_mac and the call's add order). Left: one instruction of the fog-table load. The original reads D_800C0DC0[idx]
 * as `lui $at; ori $at, 0xDC0; addu $at, $at, idx; lbu 0($at)`, an assembler expansion through $at with the low half by ori, which cc1 2.7.2 and
 * maspsx (any --aspsx-version) never emit: the symbol form gives `lui $at, %hi; addu; lbu %lo($at)` (one instruction short), an absolute address
 * the GNU as form `addu $at, idx, $at`. It is the only such load in main, and its caller Model_draw_jointed_pools_unflagged keeps `lui/ori` address pairs that
 * cc1 folds (docs/hard/hard-m7-lane4d.md): most likely this object was assembled by an older aspsx. */
#define SPAD(o) MEMMAP_PTR(SCRATCHPAD(o))
extern u8 D_800C0DC0[]; /* a 32-entry byte table (the fog factor by depth) */
void Model_block_draw(ModelHead *arg0);
/* The joint offsets of the records Model_draw_jointed_unflagged draws (PS1-layout; the view's extent up to the end of the offsets): one SVECTOR per joint, its
 * pad halfword the joint's colour. */
typedef struct {
    u8 head[0x438];
    SVECTOR ofs[13];
} JointOfsB;
PS1_LAYOUT(JointOfsB, 0x4A0);

/* The jointed model drawer of the 0x560-byte records Model_draw_jointed_pools_unflagged walks (PS1-layout; +0x0C the position vector, +0x80 the address of the
 * table of model block addresses (words +0x70 near, +0x74 mid, +0x78 far), +0x138 the joint matrices (0x20 apart), +0x438 each joint's offset
 * vector (8 apart), +0x43E its colour, +0x55E the base colour, +0x4F9 the joint count, +0x4F8 / +0x4FB the model block index and the skip flag
 * of each joint (4 apart)). Model_draw_jointed's body without the record's flag byte (no on-screen bit, no always-draw bypass), with no mid-to-far
 * lift and no second matrix base: projects the position, returns when its depth is outside the scratchpad's limits or its screen xy outside the
 * window, picks the block by depth, then turns each joint through the world matrix into the scratchpad matrix 0xC0 and hands its block to
 * Model_block_draw. A joint's own colour (when the base colour is 0) is mixed with IR0 set to the scratchpad address 0x1F8000EC, as in
 * Model_draw_jointed_st17. */
void Model_draw_jointed_unflagged(u8 *obj) {
    s32 tv[6];   /* the joint offset turned by the world rotation (MAC1..3); tv[3..5] unused, as in Model_draw_jointed */
    u16 sxy[2];  /* the screen xy of the position */
    s32 z;       /* its depth, then the joint count */
    s32 i;
    s32 col;       /* the base colour (0: each joint has its own) */
    s32 joint_col;

    gte_ctc2_rt(SPAD(0x08));
    gte_ctc2_tv(SPAD(0x30));
    gte_lwc2(0, obj + 0xC, 0); /* PS1-layout */
    gte_lwc2(1, obj + 0xC, 4); /* PS1-layout */
    gte_ld_wait();
    gte_rtps();
    gte_swc2(8, SPAD(0xEC), 0);
    gte_swc2(14, sxy, 0);
    gte_mfc2_sz3q(&z);
    if (*(u16 *)SPAD(6) < z) {
        return;
    }
    if (z < (0x30 >> *(u8 *)SPAD(0x74))) {
        return;
    }
    if ((u16)(sxy[0] + 0x160) > 0x400) {
        return;
    }
    if ((u16)(sxy[1] + 0x88) > 0x400) {
        return;
    }
    *(u32 *)SPAD(0xE0) = D_800C0DC0[(z / 128) & 0x1F] << 16;
    /* PS1-layout: obj + 0x80 the address of the model's head, its words +0x70 / +0x74 / +0x78 the near / middle / far block lists */
    if (z >= 0x709) {
        *(u32 *)SPAD(0xE8) = *(u32 *)(PS1_P(u8, *(u32 *)(obj + 0x80)) + 0x78) + 0x14; /* PS1-layout */
    } else if (z >= 0x2BD) {
        *(u32 *)SPAD(0xE8) = *(u32 *)(PS1_P(u8, *(u32 *)(obj + 0x80)) + 0x74) + 0x14; /* PS1-layout */
    } else {
        *(u32 *)SPAD(0xE8) = *(u32 *)(PS1_P(u8, *(u32 *)(obj + 0x80)) + 0x70) + 0x14; /* PS1-layout */
    }
    col = *(s16 *)(obj + 0x55E); /* PS1-layout */
    z = *(s8 *)(obj + 0x4F9); /* PS1-layout: the joint count */
    JOINT_COLOR_WORD(col);
    JOINT_COLOR_DPCS();
    for (i = 0; i < z; i++) {
        if (*(s8 *)(obj + 0x4FB + i * 4) >= 0) { /* PS1-layout */
            JOINT_TURN(obj + 0x138 + i * 0x20); /* PS1-layout: the joint matrices, 0x20 bytes apart */
            gte_ctc2_rt(SPAD(0x08));
            gte_lwc2(0, obj + 0x438 + i * 8, 0); /* PS1-layout */
            gte_lwc2(1, obj + 0x438 + i * 8, 4); /* PS1-layout */
            gte_ld_wait();
            gte_rtv0();
            gte_swc2_mac(tv);
            *(s32 *)SPAD(0xD4) = *(s32 *)SPAD(0x1C) + tv[0];
            *(s32 *)SPAD(0xD8) = *(s32 *)SPAD(0x20) + tv[1];
            *(s32 *)SPAD(0xDC) = *(s32 *)SPAD(0x24) + tv[2];
            gte_ctc2_rt(SPAD(0xC0));
            gte_ctc2_tr(SPAD(0xC0));
            if (col == 0) {
                joint_col = ((JointOfsB *)obj)->ofs[i].pad;
                JOINT_COLOR_WORD(joint_col);
                gte_mtc2(8, SCRATCHPAD(0xEC)); /* IR0 = the scratchpad ADDRESS (low half 0xEC), not the word stored there */
                JOINT_COLOR_DPCS();
            }
            /* PS1-layout: the block index times the 0x14-byte head, added to the list's address (in that order: the original's operands) */
            Model_block_draw(PS1_P(ModelHead, obj[0x4F8 + i * 4] * 20 + *(u32 *)SPAD(0xE8)));
        }
    }
}

#undef SPAD
#else
INCLUDE_ASM("asm/us/main/nonmatchings/model_jointed_unflagged", Model_draw_jointed_unflagged);
#endif
