#include "common.h"
#include "ps1ptr.h"
#include "vararg.h"
#include "debugtext.h"
#include "objhdr.h"
#include "memmap.h"
#include "psyq/libgpu.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "psyq/libetc.h"
#include "gte.h"
#include "playerpos.h"
#include "bearing.h"
#include "meshdraw.h"
#include "scene.h"
#include "actorhelpers.h"
#include "plwork.h"
#include "actorhit.h"
#include "gamehelpers.h"
#include "cdqueue.h"
#include "stgreq_ids.h"
#include "stgmodel.h"

/* DATA-OK: code, not data. The hex literals here are field offsets, scratchpad addresses, masks and GTE register numbers; the unit passed the
 * hygiene check's 1024-literal limit as more of its functions became C. */

/* A 12-byte queue record at D_800ACE00 (PS1-layout). */
typedef struct {
    u16 f0;   /* 0x00 */
    s16 f2;   /* 0x02 */
    u16 f4;   /* 0x04 */
    s16 f6;   /* 0x06: bits 0-11 and 12-15 hold two packed values */
    u16 f8;   /* 0x08: low 14 bits a value, top 2 bits the next f6 */
    s16 fA;   /* 0x0A */
} QueueRec;
extern QueueRec D_800ACE00[]; /* the queued records; the count is the word at D_800987D8 */
extern s32 D_800987D8;         /* the queue's length (a scalar: this file is compiled at -G0) */
void func_8002CBDC(QueueRec *rec, s32 radius, s32 half_spread, s32 angle, s32 height_delta);
extern s16 D_800ACE02[], D_800ACE04[], D_800ACE06[], D_800ACE0A[];
extern u16 D_800ACE08[]; /* the fields of D_800ACE00[n], as the asm names them */
s32 func_80048E6C(u8 *arg0);
s32 func_80048EA4(u8 *pos, s32 *vec, s32 arg2, u32 arg3);
#ifdef NON_MATCHING
/* The FUNCTIONAL queue-one-record steps below read the count through an unsized view of D_800987D8: through the scalar, gcc may assume that the halfword at
 * +0x16 of the actor record (read after the count is read and before it is stored) is not the count word, and move the store above that read; the asm does not,
 * and the test lays the record over the count to pin that order. The label makes both names one symbol. */
extern s32 D_800987D8_view[] __asm__("D_800987D8");

/* Queues one record (up to 0x40; D_800987D8 is the count) for func_8002CB18, like func_8002C8CC but the height is the probe's result as it is (no floor
 * at the halfword +0x16) unless the byte +0x76 is set, then that halfword: actor's halfword +0x14, the height, +0x18, radius with top2 in bits 14.., the
 * low 12 bits of (+0x56 - +0x116) with spread / 64 above them, and the height's difference from +0x16. Not matched (docs/hard.md): 63 differing lines, 316
 * bytes against 312; the target keeps slot and slot * 12 live across the probe call. Proposed name: Stage_queue_actor_quad_offset. */
void func_8002C794(u8 *actor, s32 radius, s32 spread, s32 top2) {
    u32 slot = D_800987D8_view[0];
    s32 height, count_before_append;
    u32 heading, heading_offset, actor_y;

    if (slot < 0x40) {
        ((u16 *)D_800ACE00)[slot * 6] = *(u16 *)(actor + 0x14); /* PS1-layout */
        if (*(s8 *)(actor + 0x76) != 0) { /* PS1-layout */
            height = *(s16 *)(actor + 0x16); /* PS1-layout */
        } else {
            height = func_80048E6C(actor);
        }
        D_800ACE02[slot * 6] = height;
        D_800ACE04[slot * 6] = *(u16 *)(actor + 0x18); /* PS1-layout */
        /* the original's order of loads and stores (they can overlap when actor lies in the queue or on the count): +0x56 and +0x116 before the store
         * of +8, the count read before the store of +6, +0x16 read after it and before the count's store */
        heading = *(u16 *)(actor + 0x56); /* PS1-layout */
        heading_offset = *(u16 *)(actor + 0x116); /* PS1-layout */
        D_800ACE08[slot * 6] = radius | (top2 << 14);
        count_before_append = D_800987D8_view[0];
        D_800ACE06[slot * 6] = ((heading - heading_offset) & 0xFFF) | ((spread >> 6) << 12);
        actor_y = *(u16 *)(actor + 0x16); /* PS1-layout */
        D_800987D8_view[0] = count_before_append + 1;
        D_800ACE0A[slot * 6] = height - actor_y;
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8002C794", func_8002C794);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. */
s32 func_80048E6C(u8 *arg0);

/* Queues one record (up to 0x40 of them; D_800987D8 is the count) for func_8002CB18 to draw: from the actor `actor`: its halfword +0x14, its height
 * (the halfword +0x16 when the byte +0x76 is set, else the higher of that and the height probe func_80048E6C finds), +0x18, the low 12 bits of +0x56 with
 * spread / 64 above them, radius with top2 in bits 14.., and the height's difference from +0x16. Proposed name: Stage_queue_actor_quad_clamped. */
void func_8002C8CC(u8 *actor, s32 radius, s32 spread, s32 top2) {
    u32 slot = D_800987D8_view[0];
    s32 height, count_before_append, record_offset;
    u32 heading, actor_y;

    if (slot < 0x40) {
        record_offset = slot * 12;
        *(u16 *)((u8 *)D_800ACE00 + record_offset) = *(u16 *)(actor + 0x14); /* PS1-layout */
        if (*(s8 *)(actor + 0x76) != 0) { /* PS1-layout */
            height = *(s16 *)(actor + 0x16); /* PS1-layout */
        } else {
            height = func_80048E6C(actor);
            actor_y = *(s16 *)(actor + 0x16); /* PS1-layout */
            if (height < (s32)actor_y) {
                height = actor_y;
            }
        }
        *(s16 *)((u8 *)D_800ACE02 + record_offset) = height;
        D_800ACE04[slot * 6] = *(u16 *)(actor + 0x18); /* PS1-layout */
        heading = *(u16 *)(actor + 0x56); /* PS1-layout */
        D_800ACE08[slot * 6] = radius | (top2 << 14);
        count_before_append = D_800987D8_view[0];
        D_800ACE06[slot * 6] = (heading & 0xFFF) | ((spread >> 6) << 12);
        actor_y = *(u16 *)(actor + 0x16); /* PS1-layout */
        D_800987D8_view[0] = count_before_append + 1;
        D_800ACE0A[slot * 6] = height - actor_y;
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8002C794", func_8002C8CC);
#endif

/* Queues one record (up to 0x40; D_800987D8 counts them) for func_8002CB18, like func_8002C8CC but from a position: halfwords x +0, y +2, z +4 and
 * +6 (the next f6). The record gets x, the height the probe func_80048EA4 finds there, z, radius with +6 in bits 14.., the angle's low 12 bits with spread / 64
 * above them, and the height minus y. Matches only with the field arrays D_800ACE02.. and a scalar count, at this file's -G0 (docs/compiler.md, ninth
 * amendment); the QueueRec spelling is 49 differing lines at -G0 and -G32. */
void func_8002CA10(void *position, s32 radius, s32 spread, s32 angle) {
    u8 *pos = position;
    u32 slot = D_800987D8;

    if (slot < 0x40) {
        s32 height;

        ((u16 *)D_800ACE00)[slot * 6] = *(u16 *)pos;
        height = func_80048EA4(pos, 0, 0, 0xFFFF);
        D_800ACE02[slot * 6] = height;
        D_800ACE04[slot * 6] = *(u16 *)(pos + 4); /* PS1-layout */
        D_800ACE06[slot * 6] = (angle & 0xFFF) | ((spread >> 6) << 12);
        D_800ACE08[slot * 6] = radius | (*(u16 *)(pos + 6) << 14); /* PS1-layout */
        D_800ACE0A[slot * 6] = height - *(u16 *)(pos + 2); /* PS1-layout */
        D_800987D8 = D_800987D8 + 1;
    }
}

/* Drains the quad queue D_800ACE00 (count D_800987D8): each record's +6 holds the fan angle (bits 0-11) and its half-spread (bits 12-15),
 * +8 the radius (bits 0-13) and the next +6 (bits 14-15); each goes to func_8002CBDC with +0xA, then the count is cleared. One local holds
 * +6, then +8 (a local reused for a second value: user 2026-11-02, mainrule1 r1 Q1). */
void func_8002CB18(void) {
    s32 slot;
    s32 count = D_800987D8;

    for (slot = 0; slot < count; slot++) {
        u32 packed;
        s32 spread;
        s32 angle;

        packed = D_800ACE00[slot].f6;
        spread = (packed & 0xF000) >> 6;
        angle = packed & 0xFFF;
        packed = D_800ACE00[slot].f8;
        D_800ACE00[slot].f6 = packed >> 14;
        func_8002CBDC(&D_800ACE00[slot], packed & 0x3FFF, spread, angle, D_800ACE00[slot].fA);
    }
    D_800987D8 = 0;
}

#define SPAD(o) MEMMAP_PTR(SCRATCHPAD(o))

/* Draws one queued record as a semi-transparent textured quad (POLY_FT4, code 0x2E, 0x28 bytes from the write pointer at scratchpad 0x70): the point
 * rec->f0/f2/f4 (shifted up by the scale byte at scratchpad 0x74) is projected with the camera matrix (0x08..0x10, translation 0x30) and dropped when
 * its depth / 4 is over the limit (the halfword at 6) or under 0x30; the pointer moves on in any case, and the record is not drawn at all when height_delta is
 * 0x241 or more. A height_delta < 0x40 gives the full colour 0x808080, above it a fade (0x240 - height_delta) / 4 in each channel. Three corners are the point offset by
 * radius at angle - half_spread and angle + half_spread (a quarter-circle fan: sine / cosine times radius, shifted back by the scale) and the mirror image
 * of them through the point, the fourth the mirror of the first; they go through RTPT / RTPS with the translation of scratchpad 0x1C. The texture
 * is a fixed 0x3EF4 clut and 0x45 tpage with a window of 32 x 32 pixels whose position depends on whether f6 is set. Linked at the average depth / 2
 * (AVSZ4, through the depth word again).
 * FUNCTIONAL: the original never writes the pads of corners (LWC2 hands the GTE the whole word, which keeps only the low half, VZ), a read of
 * unset bytes; with the four pads set to 0 the code is 984 B against 968 B (the four stores; 7 differing lines, score 433, tools/diff.py --nonmatching).
 * Its equivalence test is src/pc/functest/func_8002CBDC.c. Proposed name: Stage_draw_queued_quad. */
#ifdef NON_MATCHING
void func_8002CBDC(QueueRec *rec, s32 radius, s32 half_spread, s32 angle, s32 height_delta) {
    SVECTOR corners[4];
    s32 depth;
    POLY_FT4 *quad;
    u32 *ot;
    u32 prim_addr;
    s32 center_x, center_y, center_z;

    gte_ctc2_rt(SPAD(8));
    gte_ctc2_tv(SPAD(0x30));
    gte_ldv0(rec);
    gte_ld_wait();
    gte_rtps();
    gte_mfc2_sz3q(&depth);
    if (*(u16 *)SPAD(6) < depth) {
        return;
    }
    if (depth < 0x30) {
        return;
    }
    *(u32 *)SPAD(0x70) = (prim_addr = *(u32 *)SPAD(0x70)) + 0x28;
    quad = PS1_P(POLY_FT4, prim_addr);
    if (height_delta >= 0x241) {
        return;
    }
    if (height_delta < 0x40) {
        *(u32 *)&quad->r0 = 0x2E808080; /* r0, g0, b0 and the code as one word */
    } else {
        s32 intensity = (0x240 - height_delta) >> 2;

        *(u32 *)&quad->r0 = 0x2E000000 | ((u32)intensity << 16) | ((u32)intensity << 8) | intensity;
    }
    center_x = (u32)(s32)(s16)rec->f0 << *(u8 *)SPAD(0x74);
    center_y = (u32)(s32)rec->f2 << *(u8 *)SPAD(0x74);
    center_z = (u32)(s32)(s16)rec->f4 << *(u8 *)SPAD(0x74);
    corners[0].vx = ((rsin(angle - half_spread) * radius) >> (12 - *(u8 *)SPAD(0x74))) + center_x;
    corners[0].vy = center_y;
    corners[0].vz = ((rcos(angle - half_spread) * radius) >> (12 - *(u8 *)SPAD(0x74))) + center_z;
    corners[1].vx = ((rsin(angle + half_spread) * radius) >> (12 - *(u8 *)SPAD(0x74))) + center_x;
    corners[1].vy = center_y;
    corners[1].vz = ((rcos(angle + half_spread) * radius) >> (12 - *(u8 *)SPAD(0x74))) + center_z;
    corners[2].vx = center_x * 2 - corners[1].vx;
    corners[2].vy = center_y * 2 - corners[1].vy;
    corners[2].vz = center_z * 2 - corners[1].vz;
    corners[3].vx = center_x * 2 - corners[0].vx;
    corners[3].vy = center_y * 2 - corners[0].vy;
    corners[3].vz = center_z * 2 - corners[0].vz;
    corners[0].pad = 0;
    corners[1].pad = 0;
    corners[2].pad = 0;
    corners[3].pad = 0;
    gte_ctc2_tr(SPAD(8));
    gte_lwc2(0, corners, 0);
    gte_lwc2(1, corners, 4);
    gte_lwc2(2, corners, 8);
    gte_lwc2(3, corners, 12);
    gte_lwc2(4, corners, 16);
    gte_lwc2(5, corners, 20);
    gte_ld_wait();
    gte_rtpt();
    quad->clut = 0x3EF4;
    quad->tpage = 0x45;
    if (rec->f6 != 0) {
        quad->u0 = 0xC0;
        quad->v0 = 0xE0;
        quad->u1 = 0xDF;
        quad->v1 = 0xE0;
        quad->u2 = 0xC0;
        quad->v2 = 0xFF;
        quad->u3 = 0xDF;
        quad->v3 = 0xFF;
    } else {
        quad->u0 = 0xE0;
        quad->v0 = 0xE0;
        quad->u1 = 0xFF;
        quad->v1 = 0xE0;
        quad->u2 = 0xE0;
        quad->v2 = 0xFF;
        quad->u3 = 0xFF;
        quad->v3 = 0xFF;
    }
    gte_swc2(12, quad, 8); /* x0, y0 */
    gte_swc2(13, quad, 0x10); /* x1, y1 */
    gte_swc2(14, quad, 0x18); /* x2, y2 */
    gte_lwc2(0, &corners[3], 0);
    gte_lwc2(1, &corners[3], 4);
    gte_ld_wait();
    gte_rtps();
    gte_swc2(14, &quad->x3, 0);
    gte_ld_wait();
    gte_avsz4();
    gte_swc2(7, &depth, 0);
    ot = PS1_P(u32, *(u32 *)SPAD(0x3C)) + (depth >> 1);
    addPrimLen(ot, quad, 9);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8002C794", func_8002CBDC);
#endif
#undef SPAD

/* Calls func_800177CC over the words from STAGE_CLEAR_LOW_FIRST to STAGE_CLEAR_LOW_LAST, then sets
 * D_800987D8 to 0, the scratchpad byte 0x75 to 0, the scratchpad halfword 0x04 to 0, the halfword
 * 0x06 to 0xE00, D_800988FC to 0 and the scratchpad halfword 0x76 to 0xE00. */
void func_8002CFA4(void) {
    func_800177CC(MEMMAP_PTR(STAGE_CLEAR_LOW_FIRST), MEMMAP_PTR(STAGE_CLEAR_LOW_LAST));
    D_800987D8 = 0;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x75)) = 0;
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x04)) = 0;
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x06)) = 0xE00;
    D_800988FC = 0;
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x76)) = 0xE00;
}
