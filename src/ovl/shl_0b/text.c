#include "common.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "actorhelpers.h"
#include "psyq/libc.h"
#include "memmap.h"


extern u32 D_800D8F88[];
extern u8 D_800D8F98[];

typedef void ShlFn(u8 *);

typedef struct { u8 b[8]; } B8;   /* an 8-byte block copied as bytes (lwl/lwr pairs in the asm), byte-aligned */

void func_80051BAC(u8 *rec);

/* PS1-layout: the parts of the record of the SHL effect handlers that these functions read and write (offsets in the
 * comments; the rest is not understood yet). */
typedef struct {
    u8 pad0;
    u8 f01;         /* 0x01 */
    u8 pad2[0x6];
    u8 f08;         /* 0x08 */
    u8 pad9[0xB];
    u16 f14;        /* 0x14 */
    u16 f16;        /* 0x16 */
    u16 f18;        /* 0x18 */
    u8 pad1A[0x2];
    s32 f1C;        /* 0x1C */
    s32 f20;        /* 0x20 */
    s32 f24;        /* 0x24 */
    s32 f28;        /* 0x28 */
    u8 f2C[0x8];    /* 0x2C, copied from 0x14 */
    s32 f34;        /* 0x34 */
    s32 f38;        /* 0x38 */
    s32 f3C;        /* 0x3C */
    s32 f40;        /* 0x40 */
    s16 f44;        /* 0x44 */
    u16 f46;        /* 0x46 */
    s16 f48;        /* 0x48 */
    u8 pad4A[0x4];
    u16 f4E;        /* 0x4E */
    u8 pad50[0x24];
    u8 f74;         /* 0x74 */
    u8 pad75[0x7];
    s16 f7C;        /* 0x7C */
    u8 pad7E[0x2E];
    u16 fAC;        /* 0xAC */
    u16 fAE;        /* 0xAE */
    u16 fB0;        /* 0xB0 */
    u8 padB2[0xA];
    u32 fBC;        /* 0xBC */
    u32 fC0;        /* 0xC0 */
    u32 fC4;        /* 0xC4 */
    u32 fC8;        /* 0xC8 */
    s32 fCC;        /* 0xCC */
    s32 fD0;        /* 0xD0 */
    s32 fD4;        /* 0xD4 */
} ShlFxRec;
STATIC_ASSERT(sizeof(ShlFxRec) == 0xD8, shlfxrec_size);

void func_800D8804(u8 *rec) {
    PS1_FN(ShlFn, D_800D8F88[((ShlFxRec *)rec)->f08])(rec);
    func_80051BAC(rec);
}

INCLUDE_ASM("asm/us/ovl/shl_0b/nonmatchings/text", func_800D8854);

s32 func_80048C60(s16 *arg0);
s32 func_8004B414(u8 *rec);
void func_800D8E64(ShlFxRec *arg0, s32 arg1);

void func_800D8EF4(u8 *rec);

void func_800D8AAC(u8 *arg0) {
    ShlFxRec *r = (ShlFxRec *)arg0;
    s32 temp_v0_2;
    u16 temp_a1;
    u16 temp_v0;
    u16 temp_v1;

    if ((func_80037694((u8 *)r, 0) == 0x7FFF) || (r->f7C != 0) || (func_80048C60((s16 *)((u8 *)r + 0x14)) == 0 /* PS1-layout */)) {
        func_800D8EF4((u8 *)r);
        func_80031930((u8 *)r);
        return;
    }
    r->f34 = r->f1C;
    r->f38 = r->f20;
    r->f3C = r->f24;
    r->f40 = r->f28;
    *(B8 *)r->f2C = *(B8 *)((u8 *)r + 0x14); /* PS1-layout */
    r->f46 = (u16)(r->f46 + r->f4E);
    r->f1C = r->f1C + (s32)((u32)(s32)r->f44 << 8);
    r->f24 = r->f24 + (s32)((u32)(s32)r->f48 << 8);
    r->f20 = r->f20 + (s32)((u32)(s32)(s16)r->f46 << 8);
    temp_v0 = *(u16 *)((u8 *)r + 0x1E); /* PS1-layout: the upper half of f1C */
    temp_a1 = *(u16 *)((u8 *)r + 0x22); /* PS1-layout: the upper half of f20 */
    temp_v1 = *(u16 *)((u8 *)r + 0x26); /* PS1-layout: the upper half of f24 */
    r->f14 = temp_v0;
    r->fAC = temp_v0;
    r->f18 = temp_v1;
    r->fB0 = temp_v1;
    r->f16 = temp_a1;
    r->fAE = temp_a1;
    temp_v0_2 = func_8004B414((u8 *)r);
    if (temp_v0_2 >= 0) {
        if (temp_v0_2 & 0x1000) {
            r->f74 = 0;
            r->f08 = 2;
        }
        func_8004AC8C((SVECTOR *)((u8 *)r + 0x44), temp_v0_2); /* PS1-layout */
    } else {
        r->f74 = 0;
        r->f08 = 2;
    }
    func_800D8E64(r, 0x4000);
}

u16 func_80050C2C(u8 *rec);
s32 func_80048E6C(u8 *arg0);

/* Per-frame step of a grounded SHL effect: when the probe func_80037694 finds no floor (0x7FFF) it spawns the
 * end effect and frees the record; otherwise it saves the previous motion (fix2 = fix, pos2 = pos), runs the
 * motion/collision helpers, snaps the height to the floor func_80048E6C finds (the halfword +0x16 and its 16.16
 * copy +0x20), copies the position into +0xAC..+0xB0, and after 60 such frames (the counter +0xCC) goes to
 * action 3. Ends with the 0x6000 contact box of func_800D8E64. */
void func_800D8C1C(u8 *arg0) {
    ShlFxRec *r;

    if (func_80037694(arg0, 0) == 0x7FFF) {
        func_800D8EF4(arg0);
        func_80031930(arg0);
        return;
    }
    r = (ShlFxRec *)arg0;
    ((StgMove *)r)->fix2 = ((StgMove *)r)->fix;
    ((StgMove *)r)->pos2 = ((StgMove *)r)->pos;
    func_80050C2C((u8 *)r);
    func_8004B414((u8 *)r);
    /* The height is stored straight from the call and f16 is read back twice: caching the call's result in a local
     * folds the rereads (the lhu of +0x16 goes away), changing 14 lines and shrinking the function from 248 to 244 bytes. */
    r->f16 = func_80048E6C((u8 *)r);
    r->f20 = (u32)r->f16 << 0x10;
    r->fAC = r->f14;
    r->fAE = r->f16;
    r->fB0 = r->f18;
    if (--r->fCC == 0) {
        r->fCC = 0x3C;
        r->f08 = 3;
    }
    func_800D8E64(r, 0x6000);
}

s32 func_8001A050(s16 id, StgPos *pos);

/* Per-frame step of a lit SHL effect: like func_800D8C1C (floor probe, saved motion, height snap, position
 * copy to +0xAC) but the colour +0xB4 follows the pad halfword at scratchpad +2: bit 1 set gives 0xE0E0E0 (and
 * with bit 0 also set plays sound 0x133 at the position), else +0xD0 chooses 0x8080C0 or 0x808080. When the
 * frame counter +0xCC runs out it spawns the end effect and frees the record instead of the contact box. */
void func_800D8D14(u8 *arg0) {
    ShlFxRec *r;
    /* The counter's address is taken before the floor probe: the original keeps it in a saved register across
     * the calls (a plain `--r->fCC` folds the offset into the load and store). */
    s32 *timer = &((ShlFxRec *)arg0)->fCC;
    StgPos *pos;
    u32 pad;

    if (func_80037694(arg0, 0) == 0x7FFF) {
        func_800D8EF4(arg0);
        func_80031930(arg0);
    } else {
        r = (ShlFxRec *)arg0;
        pos = &((StgMove *)r)->pos;
        ((StgMove *)r)->fix2 = ((StgMove *)r)->fix;
        ((StgMove *)r)->pos2 = *pos;
        func_80050C2C((u8 *)r);
        func_8004B414((u8 *)r);
        /* The height is stored straight from the call and f16 read back (as in func_800D8C1C): caching it in
         * a local folds the reread. */
        r->f16 = func_80048E6C((u8 *)r);
        r->f20 = (u32)r->f16 << 0x10;
        r->fAC = r->f14;
        r->fAE = r->f16;
        r->fB0 = r->f18;
        pad = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2));
        /* The colour store is written in each arm (a shared local hoists the common lui above the +0xD0 test). */
        if (pad & 2) {
            if (pad & 1) {
                func_8001A050(0x133, pos);
            }
            *(u32 *)((u8 *)r + 0xB4) = 0xE0E0E0; /* PS1-layout */
        } else if (r->fD0 != 0) {
            *(u32 *)((u8 *)r + 0xB4) = 0x8080C0; /* PS1-layout */
        } else {
            *(u32 *)((u8 *)r + 0xB4) = 0x808080; /* PS1-layout */
        }
        if (--*timer == 0) {
            func_800D8EF4((u8 *)r);
            func_80031930((u8 *)r);
        } else {
            func_800D8E64(r, 0x6000);
        }
    }
}

void func_800D8E64(ShlFxRec *arg0, s32 arg1) {
    StgPos pos;

    pos.x = arg0->f14;
    pos.y = arg0->f16 - 0x28;
    pos.z = arg0->f18;
    func_800341BC((u8 *)&pos, 0x30, 0, arg1 & 0xFFFF, arg0->f01, (u8 *)arg0 + 0xC4 /* PS1-layout */, arg0->fD4 | 0x08000000, 0, 0x80);
    arg0->fBC = 0;
    arg0->fC0 = 0;
    arg0->fC4 = 0;
    arg0->fC8 = 0;
}

void func_800D8EF4(u8 *rec) {
    StgFx *fx;
    u8 b;

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 5;
        fx->f2 = 0x80;
        fx->f3 = 2;
        fx->f0C = 1;
        b = D_800D8F98[((ShlFxRec *)rec)->fD0];
        fx->f0E = 1;
        fx->f0D = b;
        memcpy(&fx->f38, rec + 0x14, 8);
    }
}
