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
extern s32 D_800987D8[];      /* the queue's length; outside the gp window: [] */
void func_8002CBDC(QueueRec *rec, s32 a, s32 b, s32 c, s32 d);
#ifdef NON_MATCHING
s32 func_80048E6C(u8 *arg0);
extern s16 D_800ACE02[], D_800ACE04[], D_800ACE06[], D_800ACE08[], D_800ACE0A[]; /* the fields of D_800ACE00[n], as the asm names them */

/* Queues one record (up to 0x40; D_800987D8 is the count) for func_8002CB18, like func_8002C8CC but the height is the probe's result as it is (no floor
 * at the halfword +0x16) unless the byte +0x76 is set, then that halfword: arg0's halfword +0x14, the height, +0x18, arg1 with arg3 in bits 14.., the
 * low 12 bits of (+0x56 - +0x116) with arg2 / 64 above them, and the height's difference from +0x16. Not matched (docs/hard.md): 63 differing lines, 316
 * bytes against 312; the target keeps n and n * 12 live across the probe call. */
void func_8002C794(u8 *arg0, s32 arg1, s32 arg2, s32 arg3) {
    u32 n = D_800987D8[0];
    s32 h, cnt;
    u32 w56, w116, w16;

    if (n < 0x40) {
        ((u16 *)D_800ACE00)[n * 6] = *(u16 *)(arg0 + 0x14);
        if (*(s8 *)(arg0 + 0x76) != 0) {
            h = *(s16 *)(arg0 + 0x16);
        } else {
            h = func_80048E6C(arg0);
        }
        D_800ACE02[n * 6] = h;
        D_800ACE04[n * 6] = *(u16 *)(arg0 + 0x18);
        /* the original's order of loads and stores (they can overlap when arg0 lies in the queue or on the count): +0x56 and +0x116 before the store
         * of +8, the count read before the store of +6, +0x16 read after it and before the count's store */
        w56 = *(u16 *)(arg0 + 0x56);
        w116 = *(u16 *)(arg0 + 0x116);
        D_800ACE08[n * 6] = arg1 | (arg3 << 14);
        cnt = D_800987D8[0];
        D_800ACE06[n * 6] = ((w56 - w116) & 0xFFF) | ((arg2 >> 6) << 12);
        w16 = *(u16 *)(arg0 + 0x16);
        D_800987D8[0] = cnt + 1;
        D_800ACE0A[n * 6] = h - w16;
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8002C794", func_8002C794);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. */
s32 func_80048E6C(u8 *arg0);

/* Queues one record (up to 0x40 of them; D_800987D8 is the count) for func_8002CB18 to draw: from the actor arg0 its halfword +0x14, its height
 * (the halfword +0x16 when the byte +0x76 is set, else the higher of that and the height probe func_80048E6C finds), +0x18, the low 12 bits of +0x56 with
 * arg2 / 64 above them, arg1 with arg3 in bits 14.., and the height's difference from +0x16. */
void func_8002C8CC(u8 *arg0, s32 arg1, s32 arg2, s32 arg3) {
    u32 n = D_800987D8[0];

    if (n < 0x40) {
        QueueRec *q = &D_800ACE00[n];
        s32 h;
        u32 w56, w16, cnt;

        q->f0 = *(u16 *)(arg0 + 0x14);
        if (*(s8 *)(arg0 + 0x76) != 0) {
            h = *(s16 *)(arg0 + 0x16);
        } else {
            s32 floor = *(s16 *)(arg0 + 0x16);

            h = func_80048E6C(arg0);
            if (h < floor) {
                h = floor;
            }
        }
        q->f2 = h;
        q->f4 = *(u16 *)(arg0 + 0x18);
        /* the original's order of loads and stores (they can overlap when arg0 lies in the queue or on the count): +0x56 before the store of +8, the
         * count read again before the store of +6, +0x16 read after it and before the count's store (as func_8002C794) */
        w56 = *(u16 *)(arg0 + 0x56);
        q->f8 = arg1 | (arg3 << 14);
        cnt = D_800987D8[0];
        q->f6 = (w56 & 0xFFF) | ((arg2 >> 6) << 12);
        w16 = *(u16 *)(arg0 + 0x16);
        D_800987D8[0] = cnt + 1;
        q->fA = h - w16;
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8002C794", func_8002C8CC);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by a test (src/pc/functest/func_8002CA10.c). Not matched at -G32 (docs/hard.md): the asm reads
 * the count word D_800987D8 by its full address three times, the [] extern the PC link needs makes cc1 share one address register. */
s32 func_80048EA4(u8 *pos, s32 *vec, s32 arg2, u32 arg3);

/* Queues one record (up to 0x40 of them; D_800987D8 is the count) for func_8002CB18 to draw, like func_8002C8CC but from a position instead of an actor:
 * pos is 8 bytes of halfwords (x +0, y +2, z +4, +6 the next f6 value). The height is what the height probe func_80048EA4 finds at that position (no vector, no offset,
 * the mask 0xFFFF); the record gets x, the height, z, flags8 with the halfword +6 in bits 14.., the low 12 bits of low12 with div64 / 64 above them, and the
 * height's difference from y. */
void func_8002CA10(u8 *pos, s32 flags8, s32 div64, s32 low12) {
    u32 n = D_800987D8[0];

    if (n < 0x40) {
        QueueRec *q = &D_800ACE00[n];
        s32 h;
        u32 w4, w6, cnt, w2;

        q->f0 = *(u16 *)pos;
        h = func_80048EA4(pos, 0, 0, 0xFFFF);
        q->f2 = h;
        /* the original's order of loads and stores (they can overlap when pos lies in the queue or on the count): +4 before the store of +6, the
         * count read again after the store of +8, +2 after that and before the count's store (as func_8002C8CC) */
        w4 = *(u16 *)(pos + 4); /* PS1-layout */
        q->f6 = (low12 & 0xFFF) | ((div64 >> 6) << 12);
        q->f4 = w4;
        w6 = *(u16 *)(pos + 6); /* PS1-layout */
        q->f8 = flags8 | (w6 << 14);
        cnt = D_800987D8[0];
        w2 = *(u16 *)(pos + 2); /* PS1-layout */
        D_800987D8[0] = cnt + 1;
        q->fA = h - w2;
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8002C794", func_8002CA10);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. Not
 * matched (the original walks the records by three separate pointers; one attempt, 38 differing lines); the [] scalar would keep it
 * FUNCTIONAL anyway. */
/* Drains the queue: unpacks each record and hands it to func_8002CBDC, then empties the queue. */
void func_8002CB18(void) {
    s32 i;
    s32 n = D_800987D8[0];
    QueueRec *rec = D_800ACE00;

    for (i = 0; i < n; i++, rec++) {
        s32 v = rec->f6;
        s32 w = rec->f8;

        rec->f6 = w >> 14;
        func_8002CBDC(rec, w & 0x3FFF, (v & 0xF000) >> 6, v & 0xFFF, rec->fA);
    }
    D_800987D8[0] = 0;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8002C794", func_8002CB18);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. */
#define SPAD(o) MEMMAP_PTR(SCRATCHPAD(o))

/* Draws one queued record as a semi-transparent textured quad (POLY_FT4, code 0x2E, 0x28 bytes from the write pointer at scratchpad 0x70): the point
 * rec->f0/f2/f4 (shifted up by the scale byte at scratchpad 0x74) is projected with the camera matrix (0x08..0x10, translation 0x30) and dropped when
 * its depth / 4 is over the limit (the halfword at 6) or under 0x30; the pointer moves on in any case, and the record is not drawn at all when d is
 * 0x241 or more. d < 0x40 gives the full colour 0x808080, above it a fade (0x240 - d) / 4 in each channel. Three corners are the point offset by
 * radius a at the angles c - b and c + b (a quarter-circle fan: sine / cosine of the angle times a, shifted back by the scale) and the mirror image
 * of them through the point, the fourth the mirror of the first; they go through RTPT / RTPS with the translation of scratchpad 0x1C. The texture
 * is a fixed 0x3EF4 clut and 0x45 tpage with a window of 32 x 32 pixels whose position depends on whether f6 is set. Linked at the average depth / 2
 * (AVSZ4). */
void func_8002CBDC(QueueRec *rec, s32 a, s32 b, s32 c, s32 d) {
    s16 vh[16];
    s32 depth, shift, sa, sb, x, y, z;
    u32 *p;
    u32 *tr = SPAD(0x1C);
    u32 *slot;
    u8 *pb;

    vh[3] = vh[7] = vh[11] = vh[15] = 0; /* the original leaves the pad halves as they were on the stack */
    gte_ctc2(0, ((u32 *)SPAD(8))[0]);
    gte_ctc2(1, ((u32 *)SPAD(8))[1]);
    gte_ctc2(2, ((u32 *)SPAD(8))[2]);
    gte_ctc2(3, ((u32 *)SPAD(8))[3]);
    gte_ctc2(4, ((u32 *)SPAD(8))[4]);
    gte_ctc2(5, ((u32 *)SPAD(0x30))[0]);
    gte_ctc2(6, ((u32 *)SPAD(0x30))[1]);
    gte_ctc2(7, ((u32 *)SPAD(0x30))[2]);
    gte_lwc2(0, rec, 0);
    gte_lwc2(1, rec, 4);
    gte_ld_wait();
    gte_rtps();
    depth = (s32)gte_mfc2(19) >> 2;
    if ((s32) * (u16 *)SPAD(6) < depth || depth < 0x30) {
        return;
    }
    p = PS1_P(u32, *(u32 *)SPAD(0x70));
    *(u32 *)SPAD(0x70) += 0x28;
    if (d >= 0x241) {
        return;
    }
    if (d < 0x40) {
        p[1] = 0x2E808080;
    } else {
        s32 f = (0x240 - d) >> 2;

        p[1] = 0x2E000000 | (f << 16) | (f << 8) | f;
    }
    shift = *(u8 *)SPAD(0x74);
    sa = c - b;
    sb = c + b;
    x = (s16)rec->f0 << shift;
    y = (s16)rec->f2 << shift;
    z = (s16)rec->f4 << shift;
    vh[0] = ((rsin(sa) * a) >> (12 - shift)) + x;
    vh[1] = y;
    vh[2] = ((rcos(sa) * a) >> (12 - shift)) + z;
    vh[4] = ((rsin(sb) * a) >> (12 - shift)) + x;
    vh[5] = y;
    vh[6] = ((rcos(sb) * a) >> (12 - shift)) + z;
    vh[8] = x * 2 - vh[4];
    vh[9] = y * 2 - vh[5];
    vh[12] = x * 2 - vh[0];
    vh[13] = y * 2 - vh[1];
    vh[14] = z * 2 - vh[2];
    vh[10] = z * 2 - vh[6];
    gte_ctc2(5, tr[0]);
    gte_ctc2(6, tr[1]);
    gte_ctc2(7, tr[2]);
    gte_lwc2(0, vh, 0);
    gte_lwc2(1, vh, 4);
    gte_lwc2(2, vh, 8);
    gte_lwc2(3, vh, 12);
    gte_lwc2(4, vh, 16);
    gte_lwc2(5, vh, 20);
    gte_ld_wait();
    gte_rtpt();
    pb = (u8 *)p;
    *(u16 *)(pb + 0xE) = 0x3EF4;
    *(u16 *)(pb + 0x16) = 0x45;
    if (rec->f6 != 0) {
        pb[0xD] = 0xE0;
        pb[0x15] = 0xE0;
        pb[0xC] = 0xC0;
        pb[0x14] = 0xDF;
        pb[0x1C] = 0xC0;
        pb[0x1D] = 0xFF;
        pb[0x24] = 0xDF;
        pb[0x25] = 0xFF;
    } else {
        pb[0xC] = 0xE0;
        pb[0xD] = 0xE0;
        pb[0x14] = 0xFF;
        pb[0x15] = 0xE0;
        pb[0x1C] = 0xE0;
        pb[0x1D] = 0xFF;
        pb[0x24] = 0xFF;
        pb[0x25] = 0xFF;
    }
    gte_swc2(12, p, 8);
    gte_swc2(13, p, 0x10);
    gte_swc2(14, p, 0x18);
    gte_lwc2(0, vh, 24);
    gte_lwc2(1, vh, 28);
    gte_ld_wait();
    gte_rtps();
    gte_swc2(14, p, 0x20);
    gte_ld_wait();
    gte_avsz4();
    depth = gte_mfc2(7);
    slot = PS1_P(u32, *(u32 *)SPAD(0x3C)) + (depth >> 1);
    addPrimLen(slot, p, 9);
}
#undef SPAD
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8002C794", func_8002CBDC);
#endif

extern s32 D_800987D8[], D_800988FC[]; /* [] for the NON_MATCHING link (outside the gp window) */

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending.
 * Matches byte for byte with the []-declared externs; kept FUNCTIONAL (unsized externs for scalars). */
void func_8002CFA4(void) {
    func_800177CC(MEMMAP_PTR(STAGE_CLEAR_LOW_FIRST), MEMMAP_PTR(STAGE_CLEAR_LOW_LAST));
    D_800987D8[0] = 0;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x75)) = 0;
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x04)) = 0;
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x06)) = 0xE00;
    D_800988FC[0] = 0;
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x76)) = 0xE00;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8002C794", func_8002CFA4);
#endif
