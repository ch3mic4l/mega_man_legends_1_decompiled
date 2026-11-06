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
void func_8002CBDC(QueueRec *rec, s32 a, s32 b, s32 c, s32 d);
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
 * at the halfword +0x16) unless the byte +0x76 is set, then that halfword: actor's halfword +0x14, the height, +0x18, flags8 with top2 in bits 14.., the
 * low 12 bits of (+0x56 - +0x116) with div64 / 64 above them, and the height's difference from +0x16. Not matched (docs/hard.md): 63 differing lines, 316
 * bytes against 312; the target keeps n and n * 12 live across the probe call. */
void func_8002C794(u8 *actor, s32 flags8, s32 div64, s32 top2) {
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
        D_800ACE08[n * 6] = flags8 | (top2 << 14);
        cnt = D_800987D8_view[0];
        D_800ACE06[n * 6] = ((w56 - w116) & 0xFFF) | ((div64 >> 6) << 12);
        w16 = *(u16 *)(actor + 0x16); /* PS1-layout */
        D_800987D8_view[0] = cnt + 1;
        D_800ACE0A[n * 6] = h - w16;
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
 * div64 / 64 above them, flags8 with top2 in bits 14.., and the height's difference from +0x16. */
void func_8002C8CC(u8 *actor, s32 flags8, s32 div64, s32 top2) {
    u32 n = D_800987D8_view[0];
    s32 h, cnt, off;
    u32 w56, w16;

    if (n < 0x40) {
        off = n * 12;
        *(u16 *)((u8 *)D_800ACE00 + off) = *(u16 *)(actor + 0x14); /* PS1-layout */
        if (*(s8 *)(actor + 0x76) != 0) { /* PS1-layout */
            h = *(s16 *)(actor + 0x16); /* PS1-layout */
        } else {
            h = func_80048E6C(actor);
            w16 = *(s16 *)(actor + 0x16); /* PS1-layout */
            if (h < (s32)w16) {
                h = w16;
            }
        }
        *(s16 *)((u8 *)D_800ACE02 + off) = h;
        D_800ACE04[n * 6] = *(u16 *)(actor + 0x18); /* PS1-layout */
        w56 = *(u16 *)(actor + 0x56); /* PS1-layout */
        D_800ACE08[n * 6] = flags8 | (top2 << 14);
        cnt = D_800987D8_view[0];
        D_800ACE06[n * 6] = (w56 & 0xFFF) | ((div64 >> 6) << 12);
        w16 = *(u16 *)(actor + 0x16); /* PS1-layout */
        D_800987D8_view[0] = cnt + 1;
        D_800ACE0A[n * 6] = h - w16;
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8002C794", func_8002C8CC);
#endif

/* Queues one record (up to 0x40 of them; D_800987D8 is the count) for func_8002CB18 to draw, like func_8002C8CC but from a position instead of an actor:
 * pos is 8 bytes of halfwords (x +0, y +2, z +4, +6 the next f6 value). The height is what the height probe func_80048EA4 finds at that position (no vector, no offset,
 * the mask 0xFFFF); the record gets x, the height, z, flags8 with the halfword +6 in bits 14.., the low 12 bits of low12 with div64 / 64 above them, and the
 * height's difference from y. Matches only in this spelling (the record's halfwords through the field arrays D_800ACE02.. and the scalar count) and only at this file's -G0
 * (docs/compiler.md, ninth amendment); with QueueRec fields it is 49 differing lines at -G0 and at -G32. */
#ifdef NON_MATCHING
void func_8002CA10(void *position, s32 flags8, s32 div64, s32 low12) {
    u8 *pos = position;
    u32 n = D_800987D8;

    if (n < 0x40) {
        s32 h;
        u32 w4, w6, cnt, w2;

        ((u16 *)D_800ACE00)[n * 6] = *(u16 *)pos;
        h = func_80048EA4(pos, 0, 0, 0xFFFF);
        D_800ACE02[n * 6] = h;
        /* device: carry temp across a store, refused 2026-11-02 */
        w4 = *(u16 *)(pos + 4); /* PS1-layout */
        D_800ACE06[n * 6] = (low12 & 0xFFF) | ((div64 >> 6) << 12);
        D_800ACE04[n * 6] = w4;
        w6 = *(u16 *)(pos + 6); /* PS1-layout */
        D_800ACE08[n * 6] = flags8 | (w6 << 14);
        cnt = D_800987D8;
        w2 = *(u16 *)(pos + 2); /* PS1-layout */
        D_800987D8 = cnt + 1;
        D_800ACE0A[n * 6] = h - w2;
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8002C794", func_8002CA10);
#endif

/* Drains the quad queue D_800ACE00 (count D_800987D8): each record's +6 holds the fan angle (bits 0-11) and its half-spread (bits 12-15),
 * +8 the radius (bits 0-13) and the next +6 (bits 14-15); each goes to func_8002CBDC with +0xA, then the count is cleared. One local holds
 * +6, then +8 (a local reused for a second value: user 2026-11-02, mainrule1 r1 Q1). */
void func_8002CB18(void) {
    s32 i;
    s32 count = D_800987D8;

    for (i = 0; i < count; i++) {
        u32 packed;
        s32 spread;
        s32 angle;

        packed = D_800ACE00[i].f6;
        spread = (packed & 0xF000) >> 6;
        angle = packed & 0xFFF;
        packed = D_800ACE00[i].f8;
        D_800ACE00[i].f6 = packed >> 14;
        func_8002CBDC(&D_800ACE00[i], packed & 0x3FFF, spread, angle, D_800ACE00[i].fA);
    }
    D_800987D8 = 0;
}

#define SPAD(o) MEMMAP_PTR(SCRATCHPAD(o))

/* Draws one queued record as a semi-transparent textured quad (POLY_FT4, code 0x2E, 0x28 bytes from the write pointer at scratchpad 0x70): the point
 * rec->f0/f2/f4 (shifted up by the scale byte at scratchpad 0x74) is projected with the camera matrix (0x08..0x10, translation 0x30) and dropped when
 * its depth / 4 is over the limit (the halfword at 6) or under 0x30; the pointer moves on in any case, and the record is not drawn at all when d is
 * 0x241 or more. d < 0x40 gives the full colour 0x808080, above it a fade (0x240 - d) / 4 in each channel. Three corners are the point offset by
 * radius a at the angles c - b and c + b (a quarter-circle fan: sine / cosine of the angle times a, shifted back by the scale) and the mirror image
 * of them through the point, the fourth the mirror of the first; they go through RTPT / RTPS with the translation of scratchpad 0x1C. The texture
 * is a fixed 0x3EF4 clut and 0x45 tpage with a window of 32 x 32 pixels whose position depends on whether f6 is set. Linked at the average depth / 2
 * (AVSZ4, through the depth word again).
 * FUNCTIONAL: the original never writes the pads of v (LWC2 hands the GTE the whole word, which keeps only the low half, VZ), a read of
 * unset bytes; with the four pads set to 0 the code is 984 B against 968 B (the four stores; 7 differing lines, score 433, tools/diff.py --nonmatching).
 * Its equivalence test is src/pc/functest/func_8002CBDC.c. */
#ifdef NON_MATCHING
void func_8002CBDC(QueueRec *rec, s32 a, s32 b, s32 c, s32 d) {
    SVECTOR v[4];
    s32 z;
    POLY_FT4 *p;
    u32 *ot;
    u32 w;
    s32 x, y, zz;

    gte_ctc2_rt(SPAD(8));
    gte_ctc2_tv(SPAD(0x30));
    gte_ldv0(rec);
    gte_ld_wait();
    gte_rtps();
    gte_mfc2_sz3q(&z);
    if (*(u16 *)SPAD(6) < z) {
        return;
    }
    if (z < 0x30) {
        return;
    }
    *(u32 *)SPAD(0x70) = (w = *(u32 *)SPAD(0x70)) + 0x28;
    p = PS1_P(POLY_FT4, w);
    if (d >= 0x241) {
        return;
    }
    if (d < 0x40) {
        *(u32 *)&p->r0 = 0x2E808080; /* r0, g0, b0 and the code as one word */
    } else {
        s32 f = (0x240 - d) >> 2;

        *(u32 *)&p->r0 = 0x2E000000 | ((u32)f << 16) | ((u32)f << 8) | f;
    }
    x = (u32)(s32)(s16)rec->f0 << *(u8 *)SPAD(0x74);
    y = (u32)(s32)rec->f2 << *(u8 *)SPAD(0x74);
    zz = (u32)(s32)(s16)rec->f4 << *(u8 *)SPAD(0x74);
    v[0].vx = ((rsin(c - b) * a) >> (12 - *(u8 *)SPAD(0x74))) + x;
    v[0].vy = y;
    v[0].vz = ((rcos(c - b) * a) >> (12 - *(u8 *)SPAD(0x74))) + zz;
    v[1].vx = ((rsin(c + b) * a) >> (12 - *(u8 *)SPAD(0x74))) + x;
    v[1].vy = y;
    v[1].vz = ((rcos(c + b) * a) >> (12 - *(u8 *)SPAD(0x74))) + zz;
    v[2].vx = x * 2 - v[1].vx;
    v[2].vy = y * 2 - v[1].vy;
    v[2].vz = zz * 2 - v[1].vz;
    v[3].vx = x * 2 - v[0].vx;
    v[3].vy = y * 2 - v[0].vy;
    v[3].vz = zz * 2 - v[0].vz;
    v[0].pad = 0;
    v[1].pad = 0;
    v[2].pad = 0;
    v[3].pad = 0;
    gte_ctc2_tr(SPAD(8));
    gte_lwc2(0, v, 0);
    gte_lwc2(1, v, 4);
    gte_lwc2(2, v, 8);
    gte_lwc2(3, v, 12);
    gte_lwc2(4, v, 16);
    gte_lwc2(5, v, 20);
    gte_ld_wait();
    gte_rtpt();
    p->clut = 0x3EF4;
    p->tpage = 0x45;
    if (rec->f6 != 0) {
        p->u0 = 0xC0;
        p->v0 = 0xE0;
        p->u1 = 0xDF;
        p->v1 = 0xE0;
        p->u2 = 0xC0;
        p->v2 = 0xFF;
        p->u3 = 0xDF;
        p->v3 = 0xFF;
    } else {
        p->u0 = 0xE0;
        p->v0 = 0xE0;
        p->u1 = 0xFF;
        p->v1 = 0xE0;
        p->u2 = 0xE0;
        p->v2 = 0xFF;
        p->u3 = 0xFF;
        p->v3 = 0xFF;
    }
    gte_swc2(12, p, 8); /* x0, y0 */
    gte_swc2(13, p, 0x10); /* x1, y1 */
    gte_swc2(14, p, 0x18); /* x2, y2 */
    gte_lwc2(0, &v[3], 0);
    gte_lwc2(1, &v[3], 4);
    gte_ld_wait();
    gte_rtps();
    gte_swc2(14, &p->x3, 0);
    gte_ld_wait();
    gte_avsz4();
    gte_swc2(7, &z, 0);
    ot = PS1_P(u32, *(u32 *)SPAD(0x3C)) + (z >> 1);
    addPrimLen(ot, p, 9);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8002C794", func_8002CBDC);
#endif
#undef SPAD

/* Calls func_800177CC over the words from STAGE_CLEAR_LOW_FIRST to STAGE_CLEAR_LOW_LAST, then sets
 * D_800987D8 to 0, the scratchpad byte 0x75 to 0, the scratchpad halfword 0x04 to 0, the halfword
 * 0x06 to 0xE00, D_800988FC[0] to 0 and the scratchpad halfword 0x76 to 0xE00. */
void func_8002CFA4(void) {
    func_800177CC(MEMMAP_PTR(STAGE_CLEAR_LOW_FIRST), MEMMAP_PTR(STAGE_CLEAR_LOW_LAST));
    D_800987D8 = 0;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x75)) = 0;
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x04)) = 0;
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x06)) = 0xE00;
    D_800988FC[0] = 0;
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x76)) = 0xE00;
}
