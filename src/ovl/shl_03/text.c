#include "common.h"
#include "ps1ptr.h"
#include "psyq/libc.h"
#include "ovl/shlrec.h"
#include "ovl/stgrec.h"
#include "actorhelpers.h"
#include "plwork.h"
#include "nearobj.h"

typedef void ShlFn(u8 *);
void func_80051BAC(u8 *rec);
extern u32 D_800D8E34[];

void func_800D8804(u8 *rec) {
    PS1_FN(ShlFn, D_800D8E34[rec[8]])(rec);
    func_80051BAC(rec);
}

INCLUDE_ASM("asm/us/ovl/shl_03/nonmatchings/text", func_800D8854);

#include "distbyte.h"

void func_800D8C6C(u8 *rec);
void func_800D8CF4(ShlSrc *arg0);
void func_800D8D5C(StgRec *obj);

/* The shell's flight step: when the hit test (func_80037694, 0x20) or the halfword +0x7C ends it, spawns the impact effect (func_800D8C6C),
 * marks the distance byte (func_800398F8) and frees the record (func_80031930). Otherwise it saves the fixed-point words 0x1C..0x28 at
 * 0x34..0x40 and the position at 0x2C, adds the velocity +0x4C to +0x44 for the first 15 frames, and while the frame byte +0x0B (counted
 * up) is below the player's table value (func_80037634, slot 3) it alternates the bytes 0x96/0x97 (0xA0/0x60 on odd frames, 0x80/0x80 on
 * even), advances the fixed-point position by the velocity, copies the high halfwords to the position +0x14 and +0x90, sets the primitive
 * word +0x8C, registers the record in the near-object table (func_800D8D5C) and on odd frames spawns the trail effect (func_800D8CF4);
 * past that value the record is freed (PS1-layout record offsets). */
void func_800D8A7C(u8 *rec) {
    StgRec *r = (StgRec *)rec;
    s32 x;
    s32 y;
    s32 z;
    s32 pad[8]; /* matching form: unused; the original's frame is 0x40 bytes, 0x20 more than the live locals need */

    if ((func_80037694((u8 *)r, 0x20) != 0) || (r->f7C != 0)) {
        func_800D8C6C((u8 *)r);
        func_800398F8(0x14, 0x64, 0xFA0, (s16 *)((u8 *)r + 0x14)); /* PS1-layout: position at +0x14 */
        func_80031930((u8 *)r);
        return;
    }
    r->f34 = r->f1C;
    *(u32 *)((u8 *)r + 0x38) = r->f20; /* PS1-layout: the words at +0x38 and +0x3C */
    *(u32 *)((u8 *)r + 0x3C) = r->f24; /* PS1-layout */
    r->f40 = r->f28;
    *(StgPos *)((u8 *)r + 0x2C) = r->pos; /* PS1-layout: the copy of the position at +0x2C */
    if (r->f0B < 15) {
        r->f44 += r->f4C;
        r->f46 += r->f4E;
        r->f48 += r->f50;
    }
    if (r->f0B++ < func_80037634(D_800B51B0, 3)) {
        if (r->f0B & 1) {
            *(u8 *)((u8 *)r + 0x96) = 0xA0; /* PS1-layout: the bytes 0x96 and 0x97 of f94 */
            *(u8 *)((u8 *)r + 0x97) = 0x60; /* PS1-layout */
        } else {
            *(u8 *)((u8 *)r + 0x96) = 0x80; /* PS1-layout */
            *(u8 *)((u8 *)r + 0x97) = 0x80; /* PS1-layout */
        }
        r->f1C += (u32)(s32)r->f44 << 8;
        r->f20 += (u32)(s32)r->f46 << 8;
        r->f24 += (u32)(s32)r->f48 << 8;
        x = *(u16 *)((u8 *)r + 0x1E); /* PS1-layout: the high halfwords of the fixed-point words */
        y = *(u16 *)((u8 *)r + 0x22); /* PS1-layout */
        z = *(u16 *)((u8 *)r + 0x26); /* PS1-layout */
        r->f8C = 0x2C808080;
        r->pos.x = x;
        *(u16 *)&r->f90 = x; /* PS1-layout: the halfwords 0x90, 0x92 and 0x94 of the words f90 and f94 */
        r->pos.y = y;
        *(u16 *)((u8 *)r + 0x92) = y; /* PS1-layout */
        r->pos.z = z;
        *(u16 *)&r->f94 = z; /* PS1-layout */
    } else {
        func_80031930((u8 *)r);
        return;
    }
    func_800D8D5C(r);
    if (r->f0B & 1) {
        func_800D8CF4((ShlSrc *)r);
    }
}

extern s8 D_800B56BC;
extern u8 D_800D8E2C[];

void func_800D8C6C(u8 *rec) {
    StgFx *fx;
    u8 b;

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 5;
        fx->f2 = 0x80;
        fx->f3 = 2;
        b = D_800D8E2C[D_800B56BC];
        fx->f0E = 1;
        fx->f0D = b;
        memcpy(&fx->f38, rec + 0x14, 8);
    }
}

/* Spawns an effect record (kind 1, f2 0x83, f3 1) when the allocator has a free one, copying the caller's halfwords 0x14, 0x16 and
 * 0x18 into its f1C, f1E and f20. */
void func_800D8CF4(ShlSrc *arg0) {
    StgFx *fx;

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 1;
        fx->f2 = 0x83;
        fx->f3 = 1;
        fx->f1C = arg0->h14;
        fx->f1E = arg0->h16;
        fx->f20 = arg0->h18;
    }
}

/* Registers the shell record in the near-object table (func_8003430C) with its position +0x14 and its copy +0x2C, the halfword +0x98 for
 * both, the flag 0x6000 (0x4000 when the signed byte +0xC is 0), the byte +1, the area +0xC4 and the player's table value (func_800375D4,
 * slot 3) | 0x88000000 (PS1-layout record offsets). */
void func_800D8D5C(StgRec *obj) {
    s32 a = *(u16 *)&obj->f98;
    s32 t = func_800375D4(D_800B51B0, 3);

    if (obj->f0C != 0) { /* matching: the large func_8003430C call is written in both arms (one call with a conditional flag argument changes 20 listing lines and shrinks the function from 188 to 164 bytes) */
        func_8003430C((u8 *)obj + 0x14 /* PS1-layout */, a, (u8 *)obj + 0x2C /* PS1-layout */, a, 0x200, 0x6000, obj->f01, (u8 *)obj + 0xC4 /* PS1-layout */, t | 0x88000000, 0, 0x80);
    } else {
        func_8003430C((u8 *)obj + 0x14 /* PS1-layout */, a, (u8 *)obj + 0x2C /* PS1-layout */, a, 0x200, 0x4000, obj->f01, (u8 *)obj + 0xC4 /* PS1-layout */, t | 0x88000000, 0, 0x80);
    }
}
