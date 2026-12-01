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
void Shadow_draw_queued_quad(QueueRec *rec, s32 radius, s32 spread, s32 angle, s32 fade_level);
extern s16 D_800ACE02[], D_800ACE04[], D_800ACE06[], D_800ACE0A[];
extern u16 D_800ACE08[]; /* the fields of D_800ACE00[n], as the asm names them */
s32 func_80048E6C(u8 *arg0);
s32 func_80048EA4(u8 *pos, s32 *vec, s32 arg2, u32 arg3);
#ifdef NON_MATCHING
/* The FUNCTIONAL queue-one-record steps below read the count through an unsized view of D_800987D8: through the scalar, gcc may assume that the halfword at
 * +0x16 of the actor record (read after the count is read and before it is stored) is not the count word, and move the store above that read; the asm does not,
 * and the test lays the record over the count to pin that order. The label makes both names one symbol. */
extern s32 D_800987D8_view[] __asm__("D_800987D8");

/* Queues one record (up to 0x40; D_800987D8 is the count) for Shadow_draw_queue, like func_8002C8CC but the height is the probe's result as it is (no floor
 * at the halfword +0x16) unless the byte +0x76 is set, then that halfword: actor's halfword +0x14, the height, +0x18, flags8 with top2 in bits 14.., the
 * low 12 bits of (+0x56 - +0x116) with div64 / 64 above them, and the height's difference from +0x16. Not matched (docs/hard.md): 63 differing lines, 316
 * bytes against 312; the target keeps n and n * 12 live across the probe call. */
void Shadow_queue_actor_unclamped(u8 *actor, s32 flags8, s32 div64, s32 top2) {
    u32 n = D_800987D8_view[0];
    s32 h, cnt;
    u32 w56, w116, w16;

    if (n < 0x40) {
        ((u16 *)D_800ACE00)[n * 6] = *(u16 *)(actor + 0x14); /* PS1-layout */
        if (*(s8 *)(actor + 0x76) != 0) { /* PS1-layout */
            h = *(s16 *)(actor + 0x16); /* PS1-layout */
        } else {
            h = func_80048E6C(actor);
        }
        D_800ACE02[n * 6] = h;
        D_800ACE04[n * 6] = *(u16 *)(actor + 0x18); /* PS1-layout */
        /* the original's order of loads and stores (they can overlap when actor lies in the queue or on the count): +0x56 and +0x116 before the store
         * of +8, the count read before the store of +6, +0x16 read after it and before the count's store */
        w56 = *(u16 *)(actor + 0x56); /* PS1-layout */
        w116 = *(u16 *)(actor + 0x116); /* PS1-layout */
        D_800ACE08[n * 6] = flags8 | ((u32)top2 << 14); /* unsigned: a negative top2 (the functest's random cases) shifts like the asm's sll */
        cnt = D_800987D8_view[0];
        D_800ACE06[n * 6] = ((w56 - w116) & 0xFFF) | ((div64 >> 6) << 12);
        w16 = *(u16 *)(actor + 0x16); /* PS1-layout */
        D_800987D8_view[0] = cnt + 1;
        D_800ACE0A[n * 6] = h - w16;
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8002C794", Shadow_queue_actor_unclamped);
#endif

/* Queues one record (up to 0x40 of them; D_800987D8 is the count) for Shadow_draw_queue to draw: from the actor `actor`: its halfword +0x14, its height
 * (the halfword +0x16 when the byte +0x76 is set, else the higher of that and the height probe func_80048E6C finds), +0x18, the low 12 bits of +0x56 with
 * div64 / 64 above them, flags8 with top2 in bits 14.., and the height's difference from +0x16. The count goes through PS1_RAM_REF: as a plain scalar,
 * gcc-12/13 on the host moved the count's store above the +0x16 read when actor + 0x16 is the count word (m7-mainpromo3fix2); the macro hides the
 * object's identity from the host compiler and leaves the PS1 tokens alone. */
/* FAKEMATCH(F1, edited body): one-statement do { ... } while (0) around the D_800ACE02 height store keeps the n*12 offset split across the two halves (refused 2026-11-18). Functest: func_8002C8CC. */
void func_8002C8CC(u8 *actor, s32 flags8, s32 div64, s32 top2) {
    u32 n = PS1_RAM_REF(s32, D_800987D8);
    s32 h, off;

    if (n < 0x40) {
        off = n * 12;
        *(u16 *)((u8 *)D_800ACE00 + off) = *(u16 *)(actor + 0x14); /* PS1-layout */
        if (*(s8 *)(actor + 0x76) != 0) { /* PS1-layout */
            h = *(s16 *)(actor + 0x16); /* PS1-layout */
        } else {
            h = func_80048E6C(actor);
            if (h < *(s16 *)(actor + 0x16)) { /* PS1-layout */
                h = *(s16 *)(actor + 0x16); /* PS1-layout */
            }
        }
        do { *(s16 *)((u8 *)D_800ACE02 + off) = h; } while (0); /* PS1-layout */
        D_800ACE04[n * 6] = *(u16 *)(actor + 0x18); /* PS1-layout */
        D_800ACE06[n * 6] = (*(u16 *)(actor + 0x56) & 0xFFF) | ((div64 >> 6) << 12); /* PS1-layout */
        D_800ACE08[n * 6] = flags8 | ((u32)top2 << 14);
        D_800ACE0A[n * 6] = h - *(u16 *)(actor + 0x16); /* PS1-layout */
        PS1_RAM_REF(s32, D_800987D8) = PS1_RAM_REF(s32, D_800987D8) + 1;
    }
}

/* Queue a shadow at the probed ground height (func_80048EA4) under the supplied position, for Shadow_draw_queue.
 * Pack `angle` and `spread` into +6, and `radius` with the position's fourth halfword (+6) shifted into the top two bits into +8.
 * Save the ground-to-source height difference for the renderer.
 * Drop the request when all 64 slots are occupied. */
/* The QueueRec spelling differs by 49 lines at -G0 and -G32. See the ninth
 * amendment in docs/compiler.md for the field arrays and scalar count. */
void Shadow_queue_at_ground(void *position, s32 radius, s32 spread, s32 angle) {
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

/* Draw each queued shadow, then clear the queue count.
 * Decode fan angle and spread from +6 and radius from +8.
 * Replace +6 with the top two bits of +8 before submitting the quad. */
/* mainrule1 r1 Q1 (2026-11-02) allows reusing the packed local for +6 and +8. */
void Shadow_draw_queue(void) {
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
        Shadow_draw_queued_quad(&D_800ACE00[slot], packed & 0x3FFF, spread, angle, D_800ACE00[slot].fA);
    }
    D_800987D8 = 0;
}

#define SPAD(o) MEMMAP_PTR(SCRATCHPAD(o))

/* The shadow quad stores the GPU colour and command in one packet word. */
typedef struct {
    u32 tag;
    u32 rgbc;
    u32 xy0;
    u8 u0, v0;
    u16 clut;
    u32 xy1;
    u8 u1, v1;
    u16 tpage;
    u32 xy2;
    u8 u2, v2;
    u16 pad0;
    u32 xy3;
    u8 u3, v3;
    u16 pad1;
} ShadowQuad;
PS1_LAYOUT(ShadowQuad, 0x28);

/* Projects a semi-transparent textured shadow quad in the XZ plane at the record's height.
 * The queue drain supplies radius, angular spread, angle and fade. Visible quads use
 * the scratchpad primitive cursor and link at the ordering-table index OTZ / 2 after AVSZ4.
 * VZ0..VZ2 consume only the low halfword of each Z word, leaving the four vertex pads unwritten. */
void Shadow_draw_queued_quad(QueueRec *rec, s32 radius, s32 spread, s32 angle, s32 fade_level) {
    SVECTOR corners[4];
    s32 depth;
    ShadowQuad *quad;
    u32 *slot;
    u32 packet_addr;
    s32 x, y, world_z;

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
    *(u32 *)SPAD(0x70) = (packet_addr = *(u32 *)SPAD(0x70)) + 0x28;
    quad = PS1_P(ShadowQuad, packet_addr);
    if (fade_level >= 0x241) {
        return;
    }
    if (fade_level < 0x40) {
        quad->rgbc = 0x2E808080;
    } else {
        s32 shade = (0x240 - fade_level) >> 2;

        quad->rgbc = 0x2E000000 | ((u32)shade << 16) | ((u32)shade << 8) | shade;
    }
    x = (u32)(s32)(s16)rec->f0 << *(u8 *)SPAD(0x74);
    y = (u32)(s32)rec->f2 << *(u8 *)SPAD(0x74);
    world_z = (u32)(s32)(s16)rec->f4 << *(u8 *)SPAD(0x74);
    corners[0].vx = ((rsin(angle - spread) * radius) >> (12 - *(u8 *)SPAD(0x74))) + x;
    corners[0].vy = y;
    corners[0].vz = ((rcos(angle - spread) * radius) >> (12 - *(u8 *)SPAD(0x74))) + world_z;
    corners[1].vx = ((rsin(angle + spread) * radius) >> (12 - *(u8 *)SPAD(0x74))) + x;
    corners[1].vy = y;
    corners[1].vz = ((rcos(angle + spread) * radius) >> (12 - *(u8 *)SPAD(0x74))) + world_z;
    corners[2].vx = x * 2 - corners[1].vx;
    corners[2].vy = y * 2 - corners[1].vy;
    corners[2].vz = world_z * 2 - corners[1].vz;
    corners[3].vx = x * 2 - corners[0].vx;
    corners[3].vy = y * 2 - corners[0].vy;
    corners[3].vz = world_z * 2 - corners[0].vz;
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
    gte_swc2(12, quad, 8);
    gte_swc2(13, quad, 0x10);
    gte_swc2(14, quad, 0x18);
    gte_lwc2(0, &corners[3], 0);
    gte_lwc2(1, &corners[3], 4);
    gte_ld_wait();
    gte_rtps();
    gte_swc2(14, &quad->xy3, 0);
    gte_ld_wait();
    gte_avsz4();
    gte_swc2(7, &depth, 0);
    slot = PS1_P(u32, *(u32 *)SPAD(0x3C)) + (depth >> 1);
    addPrimLen(slot, quad, 9);
}
#undef SPAD

/* Resets low stage work before the first title backdrop step and after
 * the alternate stage frame step. Clears the low-RAM range and quad queue
 * count, then restores scratchpad flags and bounds to their defaults. */
void Stage_reset_low_work(void) {
    Memory_range_zero(MEMMAP_PTR(STAGE_CLEAR_LOW_FIRST), MEMMAP_PTR(STAGE_CLEAR_LOW_LAST));
    D_800987D8 = 0;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x75)) = 0;
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x04)) = 0;
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x06)) = 0xE00;
    D_800988FC = 0;
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x76)) = 0xE00;
}
