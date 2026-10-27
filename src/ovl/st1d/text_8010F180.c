#include "nearobj.h"
#include "common.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "scene.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "plwork.h"
#include "actorhelpers.h"
#include "stgmove.h"
#include "ovl/st1d_decls.h"
INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_8010F180", func_8010F180);

typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */
/* The same function as st0e's func_801048F8 (identical asm: tools/families.py).
 * The same function as st09's func_8010D0C0 (identical asm: tools/families.py). */
void func_8010F454(StgRec *arg0) {
    StgFx *temp_v0;

    temp_v0 = (StgFx *)func_80031618();
    if (temp_v0 != NULL) {
        ((ObjHdr *)temp_v0)->flag = 5;
        ((ObjHdr *)temp_v0)->kind = 0x80;
        temp_v0->f3 = 0x40;
        *(Bytes8 *)&temp_v0->f38 = *(Bytes8 *)&arg0->f180[0];
        func_80047148(arg0, &arg0->f180[0]);
    }
    arg0->f08 = 2;
    arg0->f00 &= 0xFD;
}

extern u32 D_80114ED0[];

/* Colour-fade step of a stage object (as func_801091F8): runs D_80114ED0[state]; while the byte f387 is non-zero it only
 * counts f387 down and sets the colour halfword f15E to 0x4210, otherwise it runs the same fade of the three 5-bit colour
 * channels at +0x64..+0x66 into f15E. The object's kind is not shown by the code. */
void func_8010F4DC(StgRec *obj) {
    u8 *rec;
    s8 hold; /* an s8 local: as an s32, 10 differing lines, size 256 -> 252 B (formlint) */
    s32 red;
    s32 green;
    s32 blue;

    PS1_FN(StgFn, D_80114ED0[obj->state])(obj);
    rec = (u8 *)obj; /* PS1-layout: bytes at +0x64..0x66 */
    hold = *(s8 *)&obj->f387;
    if (hold == 0) {
        red = rec[0x64] & 0x1F; /* PS1-layout */
        green = rec[0x65] & 0x1F; /* PS1-layout */
        blue = rec[0x66] & 0x1F; /* PS1-layout */
        obj->f15E = red | ((u32)green << 5) | ((u32)blue << 10);
        rec[0x64] = rec[0x64] - 4; /* PS1-layout */
        rec[0x65] = rec[0x65] - 4; /* PS1-layout */
        if ((s8)rec[0x64] < 0) { /* PS1-layout */
            rec[0x64] = 0; /* PS1-layout */
            rec[0x65] = 0; /* PS1-layout */
            obj->f15E |= 0x8000;
        }
        if ((s16)obj->f15E & 0x8000) {
            rec[0x66] = rec[0x66] - 1; /* PS1-layout */
            if ((s8)rec[0x66] < 0) { /* PS1-layout */
                rec[0x66] = 0; /* PS1-layout */
            }
        }
    } else {
        obj->f387 = hold - 1;
        obj->f15E = 0x4210;
    }
}

/* Chooses by bit 0 of the halfword at f1DA: set gives fAC = 0xD, calls func_800322A8(rec, 0xD, 0), f0E = 0; clear gives fAC = 0xE, calls
 * func_800322A8(rec, 0xE, 0), f0E = 1. Copies f56 into f380, sets the state to 1, the byte at +0x387 to 1 and the bytes at +0x64..0x66 to
 * 0x10. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_8010F5DC(StgRec *rec) {
    u8 *blk64;
    u8 *blk348;

    blk348 = (u8 *)rec + 0x348; /* PS1-layout */
    blk64 = (u8 *)rec + 0x64; /* PS1-layout */
    if (*(u16 *)&rec->f1DA & 1) {
        rec->fAC = 0xD;
        func_800322A8((u8 *)rec, 0xD, 0);
        rec->f0E = 0;
        *(u16 *)&rec->f380 = *(u16 *)&rec->f56;
    } else {
        rec->fAC = 0xE;
        func_800322A8((u8 *)rec, 0xE, 0);
        rec->f0E = 1;
        *(u16 *)&rec->f380 = *(u16 *)&rec->f56;
    }
    rec->state = 1;
    blk348[0x3F] = 1; /* PS1-layout: record +0x387: the byte at the start of f387; the typed field access changes the code */
    blk64[0] = 0x10; /* PS1-layout: record +0x64: the byte at the start of f64 */
    blk64[1] = 0x10; /* PS1-layout: record +0x65: a byte inside f64 */
    blk64[2] = 0x10; /* PS1-layout: record +0x66: the byte at the start of f66 */
}
#else
INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_8010F180", func_8010F5DC);
#endif

void func_8010F690(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    func_8010E068(h);
    /* PS1-layout: bytes at +0x387 and +0x64..0x66 of an unidentified record */
    arg0[0x387] = 1;
    arg0[0x64] = 0x10;
    arg0[0x65] = 0x10;
    arg0[0x66] = 0x10;
}

void func_8010F6D0(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    /* PS1-layout: bytes at +0x0A, +0xAC, +0x382, +0x387 and +0x64..0x66, a halfword at +0x44, of an unidentified record */
    arg0[0xAC] = 2;
    func_800322A8(arg0, 2, 0);
    arg0[0x0A] = 3;
    *(s16 *)&arg0[0x44] = 0x2D0;
    *(s16 *)&arg0[0x382] = 0x10;
    arg0[0x387] = 0xF;
    arg0[0x64] = 0x10;
    arg0[0x65] = 0x10;
    arg0[0x66] = 0x10;
}

/* The same function as st0e's func_80104BDC (identical asm: tools/families.py), with this overlay's limit constant 0x480000. */
void func_8010F738(StgRec *arg0) {
    StgTail348 *tail = (StgTail348 *)((u8 *)arg0 + 0x348); /* PS1-layout */

    if ((arg0->fC4 & 0xF00) || (u32)arg0->f80 > 0x480000U) {
        arg0->f380 = (arg0->f56 + 0x800) & 0xFFF;
        if (arg0->f380 < arg0->f56) {
            arg0->fAC = 0xE;
        } else {
            arg0->fAC = 0xD;
        }
        func_800322A8((u8 *)arg0, (u8)arg0->fAC, 0);
        arg0->state = 4;
        tail->u38.h.f380 = (arg0->f56 + 0x800) & 0xFFF;
        return;
    }
    func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
}

/* Turns the object toward a target heading (table caller not visible in C): compares
 * f56 (current angle) with f380 (goal); when equal resets f44, f09, state, f0F and the
 * byte at +0x384, sets animation 1 (fAC) and clears bit 0 of fCA, otherwise steps f56 by
 * 0x80 toward the goal. f56 is masked to 0xFFF (12-bit angle) on exit. */
void func_8010F7F0(StgRec *rec) {
    s16 heading;
    s32 target;

    heading = rec->f56;
    target = rec->f380;

    if (heading == target) {
        rec->f44 = 0x80;
        rec->f09 = 0;
        rec->state = 0;
        rec->f0F = 0;
        *((u8 *)rec + 0x384) = 0; /* PS1-layout */
        rec->fAC = 1;
        rec->fCA &= 0xFE;
        func_800322A8((u8 *)rec, 1, 0);
    } else {
        if (target < heading) {
            rec->f56 = heading - 0x80;
        } else {
            rec->f56 = heading + 0x80;
        }
    }
    rec->f56 &= 0xFFF;
}

void func_8010F890(StgRec *arg0) {
    s32 y;

    func_80032488(arg0);
    arg0->fC4 = func_8004B414((u8 *)arg0);
    y = func_80048E6C((u8 *)arg0);
    if (y - ((StgMove *)arg0)->pos2.y >= 0x10) {
        arg0->f09 = 5;
        arg0->state = 0;
        arg0->fAC = 6;
        func_800322A8((u8 *)arg0, 6, 0);
        return;
    }
    arg0->pos.y = y;
    arg0->f20 = (u32)y << 16;
}

void func_8010F918(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    PS1_FN(StgFn, D_80114EFC[arg0->f08])(arg0);
}

/* Sets up the effect record that st05's func_801204C4 steps from its table st05's D_80131CDC (state 0): bits 0x22 of f00, a sprite packet (+0x88 header, +0x8C colour, +0x90..+0x94 the position, +0x96 / +0x97 the
 * texture bytes: 0x40 / 0x80, or the first pair of D_80114EE4 (flag 8 clear) / D_80114EF0 with flag 1 of f0F set; +0x98 the size, +0x9A cleared), the kind byte f0E and the lifetime f0B from the flag bits
 * of f0F (1, 2, 0x10, 0x20), starts the effect func_800341BC on +0xBC and sets the state f08 to 2 when func_80049C24 returns nonzero, else to the next one.
 * The same function as st05's func_80120560 (identical asm: tools/families.py). */
void func_8010F9B4(StgRec *arg0) {
    u32 flags;

    arg0->f00 |= 0x22;
    *(u16 *)((u8 *)arg0 + 0x9A) = 0; /* PS1-layout */
    /* `arg0->f0F` is read 5 times: cached in a local it gives 33 differing lines (452 -> 436 B) (formlint) */
    flags = arg0->f0F;
    if (!(flags & 1)) {
        *((u8 *)arg0 + 0x96) = 0x40; /* PS1-layout */
        *((u8 *)arg0 + 0x97) = 0x80; /* PS1-layout */
        if (!(arg0->f0F & 0x10)) {
            arg0->f8C = 0x2C808080;
        } else {
            arg0->f8C = 0x2C6060C0;
        }
        arg0->f88 = 0x3D08000E;
    } else {
        if (!(flags & 8)) {
            *((u8 *)arg0 + 0x96) = D_80114EE4[0]; /* PS1-layout */
            *((u8 *)arg0 + 0x97) = D_80114EE5[0]; /* PS1-layout */
        } else {
            *((u8 *)arg0 + 0x96) = D_80114EF0[0]; /* PS1-layout */
            *((u8 *)arg0 + 0x97) = D_80114EF1[0]; /* PS1-layout */
        }
        arg0->f8C = 0x2C808080;
        arg0->f88 = 0x3D48000E;
    }
    *(u16 *)((u8 *)arg0 + 0x90) = arg0->pos.x; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x92) = arg0->pos.y; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x94) = arg0->pos.z; /* PS1-layout */
    if (!(arg0->f0F & 2)) {
        *(u16 *)((u8 *)arg0 + 0x98) = 0x20; /* PS1-layout */
        if (!(arg0->f0F & 0x10)) {
            arg0->f0E = 4;
        } else {
            arg0->f0E = 0x20;
        }
    } else {
        *(u16 *)((u8 *)arg0 + 0x98) = 0x10; /* PS1-layout */
        arg0->f0E = 8;
    }
    if (!(arg0->f0F & 0x20)) {
        arg0->f0B = 0xF0;
    } else {
        arg0->f0B = 0x4B;
    }
    arg0->f10 = 0;
    arg0->f78 = 0;
    *(u32 *)((u8 *)arg0 + 0xBC) /* PS1-layout */ = 0;
    func_800341BC((u8 *)&arg0->pos, *(u16 *)((u8 *)arg0 + 0x98) /* PS1-layout */, 0, 0xA000, arg0->f01, (u8 *)arg0 + 0xBC /* PS1-layout */,
                  *(s8 *)&arg0->f0E | 0x08000000, 0, 0x80);
    if (func_80049C24((u8 *)arg0) != 0) {
        arg0->f08 = 2;
    } else {
        arg0->f08 = arg0->f08 + 1;
    }
}

void func_8010FB78(StgRec *arg0) {
    u8 flags;
    s32 idx;
    s32 cnt;
    s32 hit;

    flags = arg0->f0F;
    cnt = arg0->f0B - 1; /* the decremented count is kept in a register for the table index below (matching form) */
    arg0->f0B = cnt;
    if (!(flags & 1)) {
        ((StgTail90 *)arg0)->f9A = (((StgTail90 *)arg0)->f9A + 8) & 0x3F;
    } else {
        idx = (0xF0 - (cnt & 0xFF)) % 6;
        if (!(flags & 8)) {
            ((StgTail90 *)arg0)->f96 = D_80114EE4[idx * 2];
            ((StgTail90 *)arg0)->f97 = D_80114EE5[idx * 2];
        } else {
            ((StgTail90 *)arg0)->f96 = D_80114EF0[idx * 2];
            ((StgTail90 *)arg0)->f97 = D_80114EF1[idx * 2];
        }
        arg0->f8C = 0x2C808080;
        func_8002CA10(&arg0->pos, 0x30, 0x200, 0);
    }
    if (arg0->f0B != 0 && arg0->pos.y < 0) {
        arg0->f44 = arg0->f44 + arg0->f4C;
        arg0->f46 = arg0->f46 + arg0->f4E;
        arg0->f48 = arg0->f48 + arg0->f50;
        arg0->f1C += (u32)(s32)arg0->f44 << 8;
        arg0->f20 += (u32)(s32)arg0->f46 << 8;
        arg0->f24 += (u32)(s32)arg0->f48 << 8;
        func_80030150((s32 *)&((StgMove *)arg0)->fix, (s16 *)&arg0->pos);
        ((StgTail90 *)arg0)->f90 = arg0->pos.x;
        ((StgTail90 *)arg0)->f92 = arg0->pos.y;
        ((StgTail90 *)arg0)->f94 = arg0->pos.z;
    } else {
        arg0->f00 = 0;
        func_800318D8((u8 *)arg0);
    }
    if (*(u32 *)((u8 *)arg0 + 0xBC) /* PS1-layout */ & 0x02000000) {
        *(u32 *)((u8 *)arg0 + 0xBC) /* PS1-layout */ = 0;
        arg0->f08++;
        return;
    }
    func_800341BC((u8 *)&arg0->pos, *(u16 *)&arg0->f98, 0, 0xA000, arg0->f01, (u8 *)arg0 + 0xBC /* PS1-layout */, (s8)arg0->f0E | 0x08000000, 0, 0x80);
    *(u32 *)((u8 *)arg0 + 0xBC) /* PS1-layout */ = 0;
    hit = func_80049C24((u8 *)arg0);
    if (hit != 0) {
        arg0->f08++;
    }
    if (!(arg0->f0F & 4)) {
        func_80037738(hit, 0x28);
    }
}

void func_8010FDE0(StgRec *arg0) {
    StgFx *fx;

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        /* f00 = 0 is stored in each arm (a shared store after the if compiles differently) */
        if (arg0->f0F & 1) {
            func_8010FE4C(arg0, fx);
            arg0->f00 = 0;
        } else {
            func_8010FE8C(arg0, fx);
            arg0->f00 = 0;
        }
    } else {
        arg0->f00 = 0;
    }
    func_800318D8((u8 *)arg0);
}

void func_8010FE4C(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 7;
    arg1->f2 = 0x80;
    arg1->f3 = 0x42;
    arg1->f38 = arg0->pos;
}

void func_8010FE8C(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 3;
    arg1->f2 = 0x83;
    arg1->f3 = 0;
    arg1->f1C = arg0->pos.x;
    arg1->f1E = -1;
    arg1->f20 = arg0->pos.z;
}

/* Runs the state handler of a stage record: calls the function that the table D_80114F08 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_8010FEBC(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_80114F08[obj->f08])(obj);
}

void func_8010FEF8(StgRec *arg0) {
    u16 x, y, z;
    s32 mode;
    PL_WORK *pl = (PL_WORK *)D_800B51B0; /* held in a register across the calls (matching form) */

    arg0->f88 = 0x3D08000E;
    arg0->f8C = 0x2C808080;
    arg0->f10 = 0;
    arg0->f78 = 0;
    arg0->f00 |= 0x22;
    /* the upper halves of the fix words 0x1C/0x20/0x24, read after the flag store (matching order) */
    x = *(u16 *)((u8 *)arg0 + 0x1E); /* PS1-layout */
    y = *(u16 *)((u8 *)arg0 + 0x22); /* PS1-layout */
    z = *(u16 *)((u8 *)arg0 + 0x26); /* PS1-layout */
    arg0->pos.x = x;
    *(u16 *)((u8 *)arg0 + 0x90) = x; /* PS1-layout */
    arg0->pos.y = y;
    *(u16 *)((u8 *)arg0 + 0x92) = y; /* PS1-layout */
    arg0->pos.z = z;
    *(u16 *)((u8 *)arg0 + 0x94) = z; /* PS1-layout */
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    mode = arg0->f03;
    *((u8 *)arg0 + 0x96) = 0xE0; /* PS1-layout */
    *((u8 *)arg0 + 0x97) = 0x20; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x98) = 0x20; /* PS1-layout */
    arg0->f0D = 0x14;
    *(u16 *)((u8 *)arg0 + 0x9A) = 0; /* PS1-layout */
    switch (mode) {
    case 3:
        *(u16 *)((u8 *)arg0 + 0x98) = 0x30; /* PS1-layout */
        arg0->f8C = 0x2C8080FF;
        arg0->f0D = 0x28;
        /* fallthrough */
    case 0:
        arg0->f08 = 1;
        arg0->f09 = 0;
        arg0->state = 0;
        arg0->f0B = 0x78;
        arg0->f0E = 0;
        arg0->f44 = (u32)(-rsin(arg0->f64) * 9) >> 10;
        arg0->f46 = (pl->f3EA - arg0->pos.y) / ((func_80030254((u8 *)arg0, (StgRec *)pl) + 0x24) / 36);
        arg0->f48 = (u32)(-rcos(arg0->f64) * 9) >> 10;
        arg0->f4C = 0;
        arg0->f4E = 0;
        arg0->f50 = 0;
        break;
    case 1:
        arg0->f08 = 2;
        arg0->f0B = 0x3C;
        arg0->f09 = 0;
        arg0->state = 0;
        arg0->f0E = 0;
        arg0->f44 = 0x200;
        arg0->f46 = 0;
        arg0->f48 = 0;
        arg0->f4C = 0;
        arg0->f4E = 0;
        arg0->f50 = 0;
        arg0->f54 = 0;
        arg0->f58 = 0;
        arg0->f56 = (u16)arg0->f64;
        break;
    case 2:
        arg0->f08 = 3;
        arg0->f0B = 0x3C;
        arg0->f09 = 0;
        arg0->state = 0;
        arg0->f0E = 0;
        arg0->f46 = 0;
        arg0->f48 = 0;
        arg0->f4C = 0;
        arg0->f4E = 0;
        arg0->f50 = 0;
        arg0->f54 = 0;
        arg0->f58 = 0;
        arg0->f44 = (s32)((u32)(u8)arg0->f0C << 24) >> 20;
        arg0->f56 = (u16)arg0->f64;
        break;
    }
    if (func_80049C24((u8 *)arg0) != 0) {
        func_800318D8((u8 *)arg0);
    }
    arg0->f9C = 0;
    func_8001A050(0x1AF, &arg0->pos);
}

void func_801101C4(StgRec *arg0) {
    StgFx *fx;
    s32 nx;

    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    arg0->f0B--;
    if (arg0->f0B == 0) {
        func_800318D8((u8 *)arg0);
    } else {
        /* the if/else form keeps the new state in one register (matching form) */
        if (arg0->state == 6) {
            nx = 0;
        } else {
            nx = arg0->state + 2;
        }
        arg0->state = nx;
        ((StgTail90 *)arg0)->f96 = D_80114F1C[nx & 0xFF];
        ((StgTail90 *)arg0)->f97 = D_80114F1D[arg0->state];
        ((StgTail90 *)arg0)->f9A = (((StgTail90 *)arg0)->f9A + 8) & 0x3F; /* store order kept for the match */
        arg0->f1C += (u32)(s32)(arg0->f44 + arg0->f4C) << 16;
        arg0->f20 += (u32)(s32)arg0->f46 << 16;
        arg0->f24 += (u32)(s32)(arg0->f48 + arg0->f50) << 16;
        func_80030150((s32 *)&((StgMove *)arg0)->fix, (s16 *)&arg0->pos);
        if ((s8)arg0->f0E == 0 || (arg0->f0E = (s8)arg0->f0E - 1, ((u32)(s32)(s8)arg0->f0E << 24) == 0)) {
            fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                fx->kind = 1;
                fx->f2 = 0xF;
                fx->f3 = 4;
                fx->f0C = 0;
                fx->f1C = ((StgTail90 *)arg0)->f90;
                fx->f1E = ((StgTail90 *)arg0)->f92;
                fx->f20 = ((StgTail90 *)arg0)->f94;
                arg0->f0E = 2;
            }
        }
        ((StgTail90 *)arg0)->f90 = arg0->pos.x;
        ((StgTail90 *)arg0)->f92 = arg0->pos.y;
        ((StgTail90 *)arg0)->f94 = arg0->pos.z;
    }
    if (func_80049C24((u8 *)arg0) != 0 || (arg0->f9C & 0x02000000)) {
        arg0->f08 = 4;
        ((StgTail90 *)arg0)->f96 = 0;
        ((StgTail90 *)arg0)->f97 = 0x40;
    } else if (arg0->f00 & 1) {
        func_800341BC((u8 *)&arg0->pos, *(u16 *)&arg0->f98 + 0x10, 0, 0xA000, arg0->f01, (u8 *)arg0 + 0x9C /* PS1-layout */, arg0->f0D | 0x08000000, 0, 0x80);
    }
    arg0->f9C = 0;
}

void func_80110420(StgRec *arg0) {
    StgFx *fx;
    s32 nx;

    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    arg0->f0B--;
    if (arg0->f0B == 0) {
        func_800318D8((u8 *)arg0);
    } else {
        if (arg0->state == 6) {
            nx = 0;
        } else {
            nx = arg0->state + 2;
        }
        arg0->state = nx;
        ((StgTail90 *)arg0)->f96 = D_80114F1C[nx & 0xFF];
        ((StgTail90 *)arg0)->f97 = D_80114F1D[arg0->state];
        ((StgTail90 *)arg0)->f9A = (((StgTail90 *)arg0)->f9A + 8) & 0x3F; /* store order kept for the match */
        func_8002FEA4((u8 *)arg0, arg0->f44, arg0->f46, arg0->f48);
        if ((s8)arg0->f0E == 0 || (arg0->f0E = (s8)arg0->f0E - 1, (s8)arg0->f0E == 0)) {
            fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                fx->kind = 1;
                fx->f2 = 0xF;
                fx->f3 = 4;
                fx->f0C = 0;
                fx->f1C = ((StgTail90 *)arg0)->f90;
                fx->f1E = ((StgTail90 *)arg0)->f92;
                fx->f20 = ((StgTail90 *)arg0)->f94;
                arg0->f0E = 2;
            }
        }
        ((StgTail90 *)arg0)->f90 = arg0->pos.x;
        ((StgTail90 *)arg0)->f92 = arg0->pos.y;
        ((StgTail90 *)arg0)->f94 = arg0->pos.z;
    }
    if (func_80049C24((u8 *)arg0) != 0 || (arg0->f9C & 0x02000000)) {
        arg0->f08 = 4;
        ((StgTail90 *)arg0)->f96 = 0;
        ((StgTail90 *)arg0)->f97 = 0x40;
    } else if (arg0->f00 & 1) {
        func_800341BC((u8 *)&arg0->pos, *(u16 *)&arg0->f98 + 0x10, 0, 0xA000, arg0->f01, (u8 *)arg0 + 0x9C /* PS1-layout */, arg0->f0D | 0x08000000, 0, 0x80);
    }
    arg0->f9C = 0;
}

void func_80110638(StgRec *arg0) {
    StgFx *fx;
    s32 nx;

    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    arg0->f0B--;
    if (arg0->f0B == 0) {
        func_800318D8((u8 *)arg0);
    } else {
        if (arg0->state == 6) { /* matching: nx is computed in the selected arm (computing state + 2 first with a later override changes seven listing lines) */
            nx = 0;
        } else {
            nx = arg0->state + 2;
        }
        arg0->state = nx;
        ((StgTail90 *)arg0)->f96 = D_80114F1C[nx & 0xFF]; /* matching: the low-byte index mask stays (removing it changes eleven listing lines and shrinks the function by 4 bytes) */
        ((StgTail90 *)arg0)->f97 = D_80114F1D[arg0->state];
        ((StgTail90 *)arg0)->f9A = (((StgTail90 *)arg0)->f9A + 8) & 0x3F; /* store order kept for the match */
        func_8002FEA4((u8 *)arg0, arg0->f44, arg0->f46, arg0->f48);
        if ((s8)arg0->f0E == 0 || (arg0->f0E = (s8)arg0->f0E - 1, (s8)arg0->f0E == 0)) {
            fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                fx->kind = 1;
                fx->f2 = 0xF;
                fx->f3 = 4;
                fx->f0C = 0;
                fx->f1C = ((StgTail90 *)arg0)->f90;
                fx->f1E = ((StgTail90 *)arg0)->f92;
                fx->f20 = ((StgTail90 *)arg0)->f94;
                arg0->f0E = 2;
            }
        }
        ((StgTail90 *)arg0)->f90 = arg0->pos.x;
        ((StgTail90 *)arg0)->f92 = arg0->pos.y;
        ((StgTail90 *)arg0)->f94 = arg0->pos.z;
    }
    if (func_80049C24((u8 *)arg0) != 0 || (arg0->f9C & 0x02000000)) {
        arg0->f08 = 4;
        ((StgTail90 *)arg0)->f96 = 0;
        ((StgTail90 *)arg0)->f97 = 0x40;
    } else if (arg0->f00 & 1) {
        func_800341BC((u8 *)&arg0->pos, *(u16 *)&arg0->f98 + 0x10, 0, 0xA000, arg0->f01, (u8 *)arg0 + 0x9C /* PS1-layout */, arg0->f0D | 0x08000000, 0, 0x80);
    }
    arg0->f9C = 0;
}

/* Hands the record `rec` back to the 32-slot actor pool at D_8009CF88 (0x10C bytes a slot): one call of func_800318D8, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_80110850(StgRec *rec) {
    func_800318D8((u8 *)rec);
}

/* Runs the state handler of a stage record: calls the function that the table D_80114F24 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80110870(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_80114F24[obj->f08])(obj);
}
