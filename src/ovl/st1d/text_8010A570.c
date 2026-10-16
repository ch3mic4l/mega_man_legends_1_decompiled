#include "nearobj.h"
#include "bearing.h"
#include "common.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "scene.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "psyq/libgpu.h"
#include "plwork.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "playerpos.h"
void func_800322A8(u8 *, s32, s32);
void func_8010E068(u8 *arg0);
void func_8010944C(u8 *);
void func_80031988(u8 *arg0);
void func_800319F4(u8 *arg0);
void func_80031A4C(u8 *arg0);
void func_800318D8(u8 *arg0);
void func_80031824(u8 *arg0);
void func_8003187C(u8 *arg0);
extern s8 D_800B5320;
extern s32 D_801140A4;
extern s32 D_80114244;
extern s32 D_801142A4;
extern s32 D_801142CC;
extern s32 D_8011430C;
extern s32 D_80114394;
void func_80100288(void);
extern s32 D_800989FC;
void func_80100460(void);
extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 D_80114A28[];
extern u8 D_800989F8[];
void func_80100470(void);
void func_8001E460(s32 arg0, s32 arg1, s32 arg2);
void func_801004C4(StgRec *h);
void func_80100554(StgRec *h);
void func_801005E4(StgRec *h);
void func_80100674(StgRec *arg0);
void func_8010067C(StgRec *arg0);
void func_80100684(StgRec *arg0);
extern u32 D_80114A68[];
void func_8010068C(ObjHdr *h);
void func_80100E38(StgRec *h);
extern u32 D_80114A80[];
void func_80100FE0(StgRec *arg0);
void func_8010253C(u8 *arg0);
void func_801027AC(StgRec *h);
extern u32 D_80114AA8[];
/* PS1-layout: the halfword at +0x430 counts frames up to 0x5A, then the byte at +0xAC is set to 4; before that the handler at
 * D_80114AA8[byte +9] runs on the record. */
void func_801029F4(StgRec *h);
void func_80102A84(StgRec *h);
void func_80102B08(StgRec *arg0);
extern u8 D_80114AB0[];
extern u8 D_80114AB2[];
extern u8 D_80114AB4[];
extern u8 D_80114AB6[];
/* PS1-layout: a table of 10-byte rows indexed by the byte at +0x438; the halfwords at +0x14, +0x18, +0x420 and +0x424 are set from
 * the rows, and the words at +0x1C and +0x20 from the halfwords at +0x14 and +0x16 (shifted up by 16). */
void func_80102D5C(u8 *arg0);
s32 rsin(s32);
s32 rcos(s32);
/* PS1-layout: the halfword at +0x56 advances by +0x426 (masked to 12 bits); the halfwords at +0x14 and +0x18 are +0x420 and +0x424
 * moved by the sine and cosine of the angle at +0x428 scaled by +0x42A, and the words at +0x1C, +0x20 and +0x24 are the halfwords
 * at +0x14, +0x16 and +0x18 shifted up by 16. */
void func_80102E10(u8 *arg0);
void func_80102EC0(u8 *arg0);
void func_80105B78(u8 *arg0);
extern u32 D_80114C88[];
void func_80051B68(u8 *rec, s32 kind, s32 arg, u32 val);
void func_80107EB8(StgRec *arg0);
void func_8010911C(u8 *arg0);
void func_80109590(StgRec *arg0);
void func_80109BF4(StgRec *arg0);
extern u32 D_80114D14[];
void func_80109D7C(StgRec *arg0);
void func_80109E60(StgRec *arg0);
void func_80109E7C(StgRec *arg0);
void func_80109EA4(StgRec *arg0);
void func_8010A41C(StgRec *arg0);
INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_8010A570", func_8010A570);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_8010A570", func_8010A844);

extern u32 D_80114D3C[];

void func_8010A8CC(StgRec *arg0) {
    u8 *c = (u8 *)arg0 + 0x64; /* PS1-layout: three colour channel bytes */
    s8 v;
    s32 r, g, b;

    PS1_FN(StgFn, D_80114D3C[arg0->state])(arg0);
    v = *(s8 *)&arg0->f387;
    if (v == 0) {
        r = c[0] & 0x1F; /* PS1-layout */
        g = c[1] & 0x1F; /* PS1-layout */
        b = c[2] & 0x1F; /* PS1-layout */
        arg0->f15E = r | ((u32)g << 5) | ((u32)b << 10);
        c[0] -= 4; /* PS1-layout */
        c[1] -= 4; /* PS1-layout */
        if ((s8)c[0] < 0) { /* PS1-layout */
            c[0] = 0; /* PS1-layout */
            c[1] = 0; /* PS1-layout */
            arg0->f15E |= 0x8000;
        }
        if ((s16)arg0->f15E & 0x8000) {
            c[2]--; /* PS1-layout */
            if ((s8)c[2] < 0) { /* PS1-layout */
                c[2] = 0; /* PS1-layout */
            }
        }
    } else {
        arg0->f387 = v - 1;
        arg0->f15E = 0x4210;
    }
}

void func_8010A9CC(StgRec *arg0) {
    u8 *temp_s1;
    u8 *temp_s2;

    temp_s2 = (u8 *)arg0 + 0x348; /* PS1-layout */
    temp_s1 = (u8 *)arg0 + 0x64; /* PS1-layout */
    if (*(u16 *)&arg0->f1DA & 1) {
        arg0->fAC = 0xD;
        func_800322A8((u8 *)arg0, 0xD, 0);
        arg0->f0E = 0;
        *(u16 *)&arg0->f380 = *(u16 *)&arg0->f56;
    } else {
        arg0->fAC = 0xE;
        func_800322A8((u8 *)arg0, 0xE, 0);
        arg0->f0E = 1;
        *(u16 *)&arg0->f380 = *(u16 *)&arg0->f56;
    }
    arg0->state = 1;
    temp_s2[0x3F] = 1;
    temp_s1[0] = 0x10;
    temp_s1[1] = 0x10;
    temp_s1[2] = 0x10;
}

void func_8010AA80(StgRec *arg0) {
    u8 *c = (u8 *)arg0 + 0x64; /* PS1-layout: three colour channel bytes */

    func_8010944C((u8 *)arg0);
    arg0->f387 = 1;
    c[0] = 0x10; /* PS1-layout */
    c[1] = 0x10; /* PS1-layout */
    c[2] = 0x10; /* PS1-layout */
}

void func_8010AAC0(StgRec *arg0) {
    arg0->fAC = 2;
    func_800322A8((u8 *)arg0, 2, 0);
    arg0->state = 3;
    arg0->f44 = 0x1E0;
    arg0->f382 = 0x10;
    arg0->f387 = 0xF;
    *(u8 *)((u8 *)arg0 + 0x64) = 0x10; /* PS1-layout */
    *(u8 *)((u8 *)arg0 + 0x65) = 0x10; /* PS1-layout */
    *(u8 *)((u8 *)arg0 + 0x66) = 0x10; /* PS1-layout */
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_8010A570", func_8010AB28);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_8010A570", func_8010ABE0);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_8010A570", func_8010AC80);

typedef void StgFnU8(u8 *);
extern u32 D_80114D50[];

void func_8010AD08(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;

    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    arg0->f15E = 0x4210;
    arg0->sub.f6 = rand();
    arg0->f56 = (func_80031198((SVECTOR *)(func_80036294(arg0->f0C) + 0x14), (SVECTOR *)&arg0->pos) + 0x800) & 0xFFF;  /* PS1-layout: the target object's position at +0x14 */
    PS1_FN(StgFnU8, D_80114D50[arg0->f08])((u8 *)arg0);
    *(u32 *)&arg0->f320 = 0;
    *(u32 *)((u8 *)arg0 + 0x328) = 0; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x330) = 0; /* PS1-layout */
    arg0->f338 = 0;
}

void func_80032304(u8 *, s32, s32);
void func_8002F9C4(u8 *, u8 *);
void func_80033598(u8 *rec, MATRIX *m);
extern u32 D_80098844;

void func_8010ADCC(u8 *h) {
    StgRec *arg0 = (StgRec *)h;
    u8 *obj;
    u8 *src;
    s16 v;

    arg0->f54 = 0;
    arg0->f58 = 0;
    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, 0);
    arg0->f158 = 0x10001000;
    *(u32 *)((u8 *)arg0 + 0x15C) = 0x1000; /* PS1-layout: a word over f15C and f15E, f15E is set below */
    arg0->f08 = 1;
    arg0->fAD = 0;
    arg0->fAC = 0;
    func_80032304((u8 *)arg0, 0, 0);
    obj = func_80036294(arg0->f0D);
    src = obj + ((u32)arg0->f03 << 5); /* PS1-layout: obj is the record at the pointer func_80036294 returns; its 0x20-byte rows start at +0x208 */
    arg0->f160 = *(MATRIX *)(src + 0x208); /* PS1-layout */
    func_80033598((u8 *)arg0, (MATRIX *)(obj + (((u32)arg0->f03 << 5) + 0x208))); /* PS1-layout */
    arg0->f15E = 0x4210;
    arg0->f78 = 0;
    v = (u32)PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[8] << 6; /* PS1-layout: byte +8 of the translated per-kind record */
    arg0->f6E = v;
    arg0->fB0 = v;
    arg0->fB2 = v;
    *((u8 *)arg0 + 0x73) = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[0xA]; /* PS1-layout: a byte inside f70 */
    arg0->f0E |= 2; /* after the f73 store in the source: earlier, cc1 reloads D_80098844 */
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_8010A570", func_8010AF10);

void func_8010B5B4(u8 *arg0) {
    func_80031824(arg0);
}

/* The store-and-compare tail is written out in each arm (the constant differs per arm); cc1 cross-jumps it back, and a shared temporary does not match. */
void func_8010B5D4(StgRec *arg0) {
    if (!(func_80036294(arg0->f0C)[0xC] /* PS1-layout */ & 1)) {
        arg0->fAC = 1;
        if (arg0->fAD != 1) {
            arg0->fAD = 1;
            func_80032304((u8 *)arg0, (u8)arg0->fAC, 0);
        }
    } else if (arg0->f0E & 4) {
        arg0->fAC = 0;
        if (arg0->fAD != 0) {
            arg0->fAD = 0;
            func_80032304((u8 *)arg0, (u8)arg0->fAC, 0);
        }
    } else if (arg0->f0E & 8) {
        arg0->fAC = 3;
        if (arg0->fAD != 3) {
            arg0->fAD = 3;
            func_80032304((u8 *)arg0, (u8)arg0->fAC, 0);
        }
    } else if (arg0->f0E & 0x10) {
        arg0->fAC = 4;
        if (arg0->fAD != 4) {
            arg0->fAD = 4;
            func_80032304((u8 *)arg0, (u8)arg0->fAC, 0);
        }
    } else if (arg0->f0E & 0x20) {
        arg0->fAC = 5;
        if (arg0->fAD != 5) {
            arg0->fAD = 5;
            func_80032304((u8 *)arg0, (u8)arg0->fAC, 0);
        }
    }
}

extern u32 D_80114D68[];

void func_8010B6BC(StgRec *arg0) {
    PS1_FN(StgFn, D_80114D68[arg0->state])(arg0);
}

void func_8010B6F8(StgRec *arg0) {
    if (!(arg0->f0E & 4)) {
        arg0->fAC = 5;
        arg0->fAD = 5;
        func_80032304((u8 *)arg0, (u8)arg0->fAC, 0);
        arg0->state = arg0->state + 1;
        return;
    }
    arg0->f09 = 0;
}

void func_8010B75C(StgRec *arg0) {
    if (arg0->fA7 == -1) {
        arg0->state = 0;
        arg0->f09 = 0;
    }
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_8010A570", func_8010B77C);

extern u32 D_80114DC0[];

typedef struct {
    u8 b[8];
} Bytes8U; /* unaligned-capable 8-byte copy unit */

/* PS1-layout: the 8 bytes at +0x14 go to +0x2C and the 8 at +0x54 to +0x5C (unaligned), the words at +0x1C..+0x28 to +0x34..+0x40,
 * the halfword at +0x15E is 0x4210, the one at +0x3B2 a random value, the handler at D_80114DC0[byte +8] runs on the record, and
 * the word at +0x350 is cleared. */
void func_8010B8D0(ObjHdr *h) {
    u8 *arg0 = (u8 *)h;
    *(Bytes8U *)&arg0[0x2C] = *(Bytes8U *)&arg0[0x14];
    *(u32 *)&arg0[0x34] = *(u32 *)&arg0[0x1C];
    *(u32 *)&arg0[0x38] = *(u32 *)&arg0[0x20];
    *(u32 *)&arg0[0x3C] = *(u32 *)&arg0[0x24];
    *(u32 *)&arg0[0x40] = *(u32 *)&arg0[0x28];
    *(Bytes8U *)&arg0[0x5C] = *(Bytes8U *)&arg0[0x54];
    *(u16 *)&arg0[0x15E] = 0x4210;
    *(s16 *)&arg0[0x3B2] = (s16)rand();
    PS1_FN(StgFn, D_80114DC0[arg0[0x08]])((StgRec *)arg0);
    *(u32 *)&arg0[0x350] = 0;
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_8010A570", func_8010B988);

void func_8002C8CC(u8 *, s32, s32, s32);
s32 func_8003648C(void *, u8 *);
void func_80032488(void *);
s32 func_8004B414(u8 *);
s32 func_80048E6C(u8 *);
extern u32 D_80114DCC[];

/* The group at 0x348 of the record through its flags at +0x6C (PS1-layout, 0x70 bytes from the record offset 0x348). */
typedef struct {
    u16 f00;
    s16 f02;
    s16 f04;
    u8 pad06[0x2];
    u32 f08;
    u8 pad0C[0x54];
    s32 f60;
    s16 f64;
    u16 f66;
    u8 pad68[0x4];
    u8 f6C;
    u8 pad6D[0x3];
} StgActTail;
PS1_LAYOUT(StgActTail, 0x70);

void func_8010BAEC(StgRec *arg0) {
    StgActTail *s;
    u32 step;
    u16 t;
    u16 t2;
    u16 cnt;
    u8 *e;
    s16 y;
    u8 st;

    s = (StgActTail *)((u8 *)arg0 + 0x348); /* PS1-layout */
    e = (u8 *)arg0 + 0x1D8; /* PS1-layout; set before the call: the original keeps this address in s2 from the start */
    if (func_8003648C((u8 *)arg0 + 0x360 /* PS1-layout */, (u8 *)arg0) == 0) {
        s->f6C &= 0xEF;
    } else {
        s->f6C |= 0x10;
    }
    t = s->f66;
    if (t != 0) {
        s->f66 = t - 1;
    }
    step = s->f08 & 0x00FFFFFF; /* a 24-bit damage step, not an OT address: written 0x00FFFFFF for the pc-check otmask lint */
    if (step != 0) {
        arg0->fB2 = arg0->f6E;
        arg0->f6E -= step;
        t2 = arg0->f6E; /* narrow copy: testing arg0->f6E again reloads it with lh */
        if ((s16)t2 <= 0) {
            s->f6C &= 0xF7;
            arg0->fAC = 9;
            arg0->f09 = 5;
            arg0->fAD = 9;
            func_800322A8((u8 *)arg0, (u8)arg0->fAC, 0);
            *(s16 *)e = 0;
            e[5] = 0; /* PS1-layout */
        } else {
            st = s->f6C;
            cnt = s->f66 + step;
            s->f66 = cnt;
            if (!(st & 4)
                && cnt >= PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[9] * 0x10 /* PS1-layout: byte +9 of the per-kind record */) {
                s->f6C = st | 4;
                s->f66 = 0;
                arg0->fAC = 9;
                arg0->f09 = 4;
                arg0->state = 0;
                arg0->fAD = 9;
                func_800322A8((u8 *)arg0, (u8)arg0->fAC, 0);
                func_8001A050(0xA2, &arg0->pos);
            } else {
                func_8001A050(0xA0, &arg0->pos);
                st = arg0->f09;
                if (st != 2 && st != 4) {
                    arg0->f09 = 3;
                    if ((u8)arg0->fAC == 0) {
                        arg0->fAC = 1;
                        arg0->fAD = 1;
                        func_800322A8((u8 *)arg0, (u8)arg0->fAC, 0);
                    }
                }
            }
            arg0->f15E = 0x7FFF;
        }
    }
    if (s->f6C & 8) {
        st = arg0->f09;
        if (st != 2 && ((s->f60 & 0xF00) || st == 1)) {
            arg0->f09 = 1;
        }
    }
    PS1_FN(StgFn, D_80114DCC[arg0->f09])(arg0);
    func_80032488(arg0);
    if (arg0->fA6 & 0x40) {
        func_8001A050(0x1BD, &arg0->pos);
    }
    s->f60 = func_8004B414((u8 *)arg0);
    y = func_80048E6C((u8 *)arg0);
    arg0->pos.y = y;
    arg0->f20 = (u32)y << 16;
    if ((s->f6C & 8) && arg0->f09 != 1 && (s->f60 & 0xF00)) {
        s->f64 = (arg0->f56 + 0x800) & 0xFFF;
        if (arg0->f56 - arg0->f5E > 0) {
            arg0->f0C = 0;
        } else {
            arg0->f0C = 1;
        }
    }
    if (arg0->f00 & 2) {
        func_8002C8CC((u8 *)arg0, 0xA0, 0x200, 0);
    }
    if (s->f6C & 8) {
        s->f00 = arg0->f180[0].vx;
        s->f02 = arg0->f180[0].vy - 0x2E;
        s->f04 = arg0->f180[0].vz;
        func_800341BC((u8 *)s, 0xE0, 0, 0x8000, arg0->f01, (u8 *)s + 8 /* PS1-layout */, *((s8 *)arg0 + 0x73) /* PS1-layout: a byte inside f70 */ | 0x04080000, 0, 0);
    }
}

void func_8010BE74(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    func_80031824(arg0);
}

void func_8010BE94(StgRec *arg0) {
    u8 *s2 = (u8 *)arg0 + 0x348; /* PS1-layout */
    s16 t;
    u32 k;
    u8 st;
    u8 flags;
    s16 *tmr = &arg0->f1D8; /* the stores of 0x78 and 0 go through this pointer, the other accesses name the field: matching form */

    if (*((u8 *)arg0 + 0x3B4) /* PS1-layout */ & 0x20) {
        t = arg0->f1D8;
        if (t == 0) {
            k = arg0->f3B2 & 0xF;
            if (k < 4U) {
                arg0->state = 1;
            } else if (k < 7U) {
                arg0->state = 2;
            } else if (k < 0xAU) {
                arg0->state = 3;
            } else {
                arg0->state = 0;
                arg0->fAC = 0;
                func_800322A8((u8 *)arg0, 0, 0);
            }
            *tmr = 0x78;
        } else {
            arg0->f1D8 = t - 1;
        }
        if (arg0->state != 0) {
            if ((u8)arg0->fAC != 1) {
                arg0->fAC = 1;
                func_800322A8((u8 *)arg0, 1, 0);
                arg0->fAD = arg0->fAC;
            }
            st = arg0->state;
            if (st == 1) {
                arg0->f56 = (arg0->f56 + 0x20) & 0xFFF;
            } else if (st == 2) {
                arg0->f56 = (arg0->f56 - 0x20) & 0xFFF;
            }
            func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
        }
    }
    flags = s2[0x6C];
    if (flags & 0x10) {
        s2[0x6C] = flags | 0x20;
        arg0->f09 = 2;
        arg0->f0B = 0;
        *tmr = 0;
    }
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_8010A570", func_8010C024);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_8010A570", func_8010C070);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_8010A570", func_8010C55C);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_8010A570", func_8010C5EC);

void func_8010C684(StgRec *arg0) {
    u32 k;

    if (arg0->f0B == 0) {
        arg0->f1DC = 0;
        k = arg0->f3B2 & 7;
        arg0->f0E = 0;
        if (k < 4) {
            arg0->fAC = 2;
            arg0->f0B = 1;
            arg0->fAD = 2;
            func_800322A8((u8 *)arg0, (u8) arg0->fAC, 0);
        } else if (k < 6) {
            arg0->fAC = 3;
            arg0->f0B = 2;
            arg0->fAD = 3;
            func_800322A8((u8 *)arg0, (u8) arg0->fAC, 0);
        } else {
            arg0->fAC = 6;
            arg0->f0B = 3;
            arg0->fAD = 6;
            func_800322A8((u8 *)arg0, (u8) arg0->fAC, 0);
        }
    }
}

void func_8010C718(StgRec *r) {
    s32 temp_v0;
    u8 *flags;

    flags = (u8 *)r + 0x3B4; /* PS1-layout */
    temp_v0 = func_80031BEC((SVECTOR *)&((StgMove *)r)->pos, (SVECTOR *)D_800B51C4, r->f56 & 0xFFF, 0x20);
    r->f56 = (s16) ((r->f56 + temp_v0) & 0xFFF);
    if (*flags & 0x10) {
        r->f09 = 2;
        r->f0B = 0;
        r->f1D8 = 0;
        *flags = (u8) (*flags | 0x20);
        return;
    }
    if (((u32)temp_v0 << 0x10) == 0) {
        r->f09 = 0;
        r->state = 0;
        r->f1D8 = 0;
    }
}

void func_8010C7B0(StgRec *r) {
    u8 *flags;

    flags = (u8 *)r + 0x3B4; /* PS1-layout */
    if ((r->fA7 == -1) || (r->state == 1)) {
        r->state = 1;
        *flags = (u8) (*flags & 0xFB);
        if (r->fAD != 1) {
            r->fAC = 1;
            r->fAD = 1;
            func_800322A8((u8 *)r, (s32) (u8) r->fAC, 0);
        }
        r->f09 = 2;
        r->f0B = 0;
        r->f1D8 = 0;
        *flags = (u8) (*flags | 0x20);
    }
}

void func_80047148(void *, void *);
extern u8 D_80114DF0[];
extern u8 D_80114DF1[];

void func_8010C84C(StgRec *r) {
    StgFx *fx;
    u8 temp_s2;
    u8 temp_v1;
    u8 *temp_s1;

    temp_s1 = (u8 *)r + 0x1D8; /* PS1-layout */
    if (r->f1D8 == 0) {
        temp_v1 = r->f1DD;
        if (temp_v1 == 8) {
            fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                fx->kind = 5;
                fx->f2 = 0x80;
                fx->f3 = 0x40;
                fx->f0D = 3;
                fx->f38.x = r->f180[0].vx;
                fx->f38.y = r->f180[0].vy;
                fx->f38.z = r->f180[0].vz;
            }
            func_80047148(r, r->f180);
            r->f08 = 2;
        } else {
            temp_s2 = D_80114DF0[temp_v1 * 2];
            fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                fx->kind = 5;
                fx->f2 = 0x80;
                fx->f3 = 0x40;
                fx->f0D = D_80114DF1[r->f1DD * 2];
                fx->f38.x = r->f180[temp_s2].vx;
                fx->f38.y = r->f180[temp_s2].vy;
                fx->f38.z = r->f180[temp_s2].vz;
            }
        }
        *(s16 *)temp_s1 = 4;
        temp_s1[5] = temp_s1[5] + 1;
        return;
    }
    r->f1D8 = (s16)(r->f1D8 - 1);
}

void func_80030968(u8 *, PL_WORK *, s32, s32, s32);
void func_80030EE8(u8 *, StgPos *, s32);
u8 *func_80031518(void);
extern u16 D_80114E00[];

/* The effect record func_80031518 returns, as this spawner fills it (PS1-layout: the kind bytes, the byte at +0xF, the position at +0x14 and the
 * 16.16 position at +0x1C). */
/* The tail of the record at 0x348 as this spawner reads it: the halfword at +0x6A (PS1-layout, 0x6C bytes from the record offset 0x348). */
typedef struct {
    u8 pad0[0x6A];
    u16 f6A;
} StgBurstSub;
PS1_LAYOUT(StgBurstSub, 0x6C);

typedef struct {
    u8 kind;        /* 0x00 */
    u8 pad1;
    u8 f2;          /* 0x02 */
    u8 pad3;
    u8 f4;          /* 0x04 */
    u8 pad5[0xA];
    s8 fF;          /* 0x0F */
    u8 pad10[0x4];
    StgPos pos;     /* 0x14 */
    StgPos32 fix;   /* 0x1C */
    u8 pad2C[0x28]; /* 0x2C: the helpers func_80030EE8 and func_80030968 write halfwords at 0x44..0x50 of the spawned record */
} StgBurst;
PS1_LAYOUT(StgBurst, 0x54);

void func_8010C9AC(StgRec *arg0, s32 arg1) {
    PL_WORK *pl;
    StgBurst *o;
    StgBurst *tmp;
    s32 len;
    s32 ang;
    s32 sinv;
    s8 v;
    u8 *e;
    StgBurstSub *sub;
    s32 flags;

    sinv = 0; /* one variable for the angle offset and then the sine (separate ones take other registers) */
    len = SquareRoot0(arg0->f80);
    tmp = (StgBurst *)func_80031518(); /* o = tmp comes after the locals below: assigning o here schedules its register copy before them */
    flags = arg1;
    sub = (StgBurstSub *)((u8 *)arg0 + 0x348); /* PS1-layout */
    pl = (PL_WORK *)D_800B51B0;
    o = tmp;
    e = (u8 *)arg0 + 0x1D8; /* PS1-layout */
    if (o != 0) {
        o->kind = 3;
        o->f2 = 1;
        o->f4 = 0;
        if (!(arg1 & 2)) {
            func_8001A050(0x1BE, &arg0->pos);
            v = 0x10;
        } else {
            v = 9;
        }
        o->fF = v;
        /* the cosine is stored back into arg1 (its register is free after flags = arg1): a separate local takes another register */
        if ((flags & 0xFF) == 0) {
            switch (arg0->f03 & 0xF) {
            case 0:
                sinv = (sub->f6A & 0x3F) - 0x20;
                break;
            case 1:
                sinv = (sub->f6A & 0x7F) - 0x40;
                break;
            case 2:
                sinv = (sub->f6A & 0x3FF) - 0x200;
                break;
            }
            ang = (s16)sinv + 0x800;
            arg1 = rcos(arg0->f56 + ang);
            sinv = rsin(arg0->f56 + ang);
        } else if ((flags & 0xFF) == 1) {
            arg1 = rcos(arg0->f56 + 0x800);
            sinv = rsin(arg0->f56 + 0x800);
        } else {
            arg1 = rcos(arg0->f56 + D_80114E00[e[6]] /* PS1-layout */);
            sinv = rsin(arg0->f56 + D_80114E00[e[6]] /* PS1-layout */);
        }
        if (o->fF == 0x10) {
            o->pos.x = arg0->f180[0].vx;
            o->pos.y = arg0->f180[0].vy;
            o->pos.z = arg0->f180[0].vz;
            o->fix.x = (u32)o->pos.x << 16;
            o->fix.y = (u32)o->pos.y << 16;
            o->fix.z = (u32)o->pos.z << 16;
            func_8002FFC4((s16 *)&o->pos, (s32 *)&o->fix, (u16)arg0->f56 & 0xFFF, 0x550, 0, 0);
            pl->fC4.x = (u16)o->pos.x + ((sinv * len) >> 12);
            if ((flags & 0xFF) == 0) {
                pl->fC4.y = pl->f3AA + ((sub->f6A & 0x3F) + 0xFFE0);
            } else {
                pl->fC4.y = (u16)pl->f3EA + 0x30;
            }
            pl->fC4.z = (u16)o->pos.z + ((arg1 * len) >> 12);
            func_80030EE8((u8 *)o, &pl->fC4, 0x30);
            return;
        }
        o->pos.x = arg0->f180[1].vx;
        o->pos.y = arg0->f180[1].vy;
        o->pos.z = arg0->f180[1].vz;
        o->fix.x = (u32)o->pos.x << 16;
        o->fix.y = (u32)o->pos.y << 16;
        o->fix.z = (u32)o->pos.z << 16;
        func_8002FFC4((s16 *)&o->pos, (s32 *)&o->fix, (u16)arg0->f56 & 0xFFF, 0x550, 0, 0);
        pl->fC4.x = (u16)o->pos.x + ((sinv * ((sub->f6A & 0x3FF) + 0x80)) >> 12);
        pl->fC4.y = o->pos.y;
        pl->fC4.z = (u16)o->pos.z + ((arg1 * ((sub->f6A & 0x3FF) + 0x80)) >> 12);
        func_80030968((u8 *)o, pl, 0x14, 0, 0xFF);
    }
}

extern u32 D_80114E2C[];

void func_8010CD64(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;

    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    arg0->f15E = 0x4210;
    PS1_FN(StgFnU8, D_80114E2C[arg0->f08])((u8 *)arg0);
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_8010A570", func_8010CDE4);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_8010A570", func_8010CF78);

void func_8010D084(u8 *arg0) {
    func_80031824(arg0);
}

extern u32 D_80114E44[];

void func_8010D0A4(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    s8 *temp_s1;
    u8 *temp_s2;

    *(Bytes8U *)((u8 *)arg0 + 0x2C) = *(Bytes8U *)((u8 *)arg0 + 0x14); /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x34) = *(u32 *)((u8 *)arg0 + 0x1C); /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x38) = *(u32 *)((u8 *)arg0 + 0x20); /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x3C) = *(u32 *)((u8 *)arg0 + 0x24); /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x40) = *(u32 *)((u8 *)arg0 + 0x28); /* PS1-layout */
    *(Bytes8U *)((u8 *)arg0 + 0x5C) = *(Bytes8U *)((u8 *)arg0 + 0x54); /* PS1-layout */
    arg0->f15E = 0x4210;
    temp_s2 = (u8 *)arg0 + 0x348; /* PS1-layout: tail view at +0x348, word at tail +8 */
    arg0->f1DA = (u16)rand();
    temp_s1 = (s8 *)arg0 + 0x64; /* PS1-layout: byte view at +0x64 */
    if (arg0->f03 == 2 && arg0->f08 != 0) {
        arg0->f00 |= 2;
    }
    PS1_FN(StgFnU8, D_80114E44[arg0->f08])((u8 *)arg0);
    if (arg0->f03 == 2) {
        if (arg0->f08 != 0) {
            if (temp_s1[3] != 0 && temp_s1[0] == 0) { /* PS1-layout */
                func_8001A050(0x190, &((StgMove *)arg0)->pos);
                temp_s1[3] = 0; /* PS1-layout */
            }
            if (temp_s1[3] == 0 && temp_s1[0] > 0) { /* PS1-layout */
                func_8001A050(0x191, &((StgMove *)arg0)->pos);
                temp_s1[3] = 1; /* PS1-layout */
            }
            if ((*(s16 *)&arg0->f15E & 0x8000) && (temp_s1[2] == 0)) { /* PS1-layout; the signed halfword read (lh) */
                arg0->f00 &= 0xFD;
            }
        }
        if (arg0->f03 == 2 && (*(u32 *)(temp_s2 + 8) & PSX_TAG_ADDR_MASK)) { /* PS1-layout */
            arg0->f15E = 0x7FFF;
        }
    }
    *(u32 *)(temp_s2 + 8) = 0; /* PS1-layout */
}

void func_8003354C(void);
void func_80036478(u8 *, u8, u32);
void func_8010D424(u8 *);
extern u8 D_80114E38[];

void func_8010D27C(u8 *h) {
    StgRec *arg0 = (StgRec *)h;
    u8 *sub;
    s16 v;

    func_8003354C();
    arg0->f54 = 0;
    arg0->f58 = 0;
    arg0->f02 = 0x37;
    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, 0);
    arg0->f02 = 0x67;
    *(u32 *)((u8 *)arg0 + 0x15C) = 0x180; /* PS1-layout: a word over f15C and f15E, f15E is set below */
    arg0->f78 = PS1_A(D_80114E38);
    arg0->f158 = 0x01800180;
    *(u32 *)((u8 *)arg0 + 0x64) = 0; /* PS1-layout: a word over f64 and f66 */
    *(u32 *)((u8 *)arg0 + 0x70) = 0; /* PS1-layout: the f70 word through a cast; the plain s32 field store is scheduled after the table load */
    *(u32 *)((u8 *)arg0 + 0x74) = 0; /* PS1-layout: a word over f74 and its padding */
    *((u8 *)arg0 + 0x386) = 0; /* PS1-layout */
    *((u8 *)arg0 + 0x73) = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[0xA]; /* PS1-layout: a byte inside f70 */
    *(s16 *)((u8 *)arg0 + 0xC8) = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[0xB]; /* PS1-layout */
    arg0->f1DC = 0;
    arg0->f1D8 = 0;
    arg0->f1DD = 0x1E;
    *((u8 *)arg0 + 0x67) = 0; /* PS1-layout */
    arg0->fCA = 0;
    func_80036478((u8 *)arg0 + 0x368, 5, -0x60U); /* PS1-layout */
    v = (u32)PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[8] << 4; /* PS1-layout: byte +8 of the translated per-kind record */
    sub = (u8 *)arg0 + 0x348; /* PS1-layout */
    arg0->f6E = v;
    arg0->fB0 = v;
    arg0->fB2 = v;
    arg0->f08 = 1;
    /* The f385/f384 stores are written in each arm: a store after the join loads 0x78 after the call setup and moves the f384 store, and the original has the byte loaded in each arm. */
    if (arg0->f03 == 0) {
        arg0->f44 = 0x80;
        arg0->f09 = 0;
        arg0->state = 0;
        arg0->f0F = 0;
        arg0->fAC = 1;
        arg0->f385 = 0x78;
        *((u8 *)arg0 + 0x384) = 0; /* PS1-layout */
    } else {
        arg0->f08 = 3;
        arg0->f44 = 0x2D0;
        arg0->fAC = 0;
        arg0->f385 = 0x78;
        *((u8 *)arg0 + 0x384) = 0; /* PS1-layout */
    }
    arg0->f15E = 0x4210;
    arg0->f4E = 0x60;
    func_800322A8((u8 *)arg0, (u8)arg0->fAC, 0);
    *(u32 *)(sub + 8) = 0; /* PS1-layout: the word at +0x350 */
    func_8010D424((u8 *)arg0);
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_8010A570", func_8010D424);

void func_8010DD38(u8 *arg0) {
    func_80031824(arg0);
}

extern s8 Game_stage[];
void func_8010DD58(u8 *h) {
    StgRec *arg0 = (StgRec *)h;
    u8 *temp_s1;

    void func_800322A8(u8 *arg0, s32 arg1, s32 arg2);

    temp_s1 = (u8 *)arg0 + 0x64; /* PS1-layout */
    if (((u32)arg0->f80 <= 0x120000U) || (*(u16 *)Game_stage == 0x21D)) {
        arg0->f08 = 1;
        arg0->f09 = 5;
        arg0->state = 0;
        arg0->fAC = 6;
        func_800322A8((u8 *)arg0, 6, 0);
        arg0->fCA |= 0x40;
    } else {
        func_80032488(arg0);
    }
    if (arg0->f03 == 2) {
        *(s16 *)&arg0->f15E = -0x8000;
        temp_s1[2] = 0;
        temp_s1[1] = 0;
        temp_s1[0] = 0;
    }
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_8010A570", func_8010DE14);

void func_8010E1DC(u8 *arg0);
void func_8010DF00(StgRec *arg0) {
    s8 timer;
    s32 grp;

    if (arg0->fC4 & 0xF00) {
        arg0->f380 = (arg0->f56 + 0x800) & 0xFFF;
        arg0->state = 5;
        if (arg0->f56 > arg0->f380) {
            arg0->fAC = 0xE;
        } else {
            arg0->fAC = 0xD;
        }
        func_800322A8((u8 *)arg0, (u8)arg0->fAC, 0);
        func_8010E1DC((u8 *)arg0);
        return;
    }
    func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
    timer = arg0->f385;
    if (timer == 0) {
        grp = arg0->fA6;
        if (grp == 1) {
            if (!(arg0->f1DA & 1)) {
                if (*(s8 *)&arg0->f0F == 0) {
                    *(u8 *)((u8 *)arg0 + 0x384) += 1; /* PS1-layout */
                }
                if (*(u8 *)((u8 *)arg0 + 0x384) != grp) { /* PS1-layout */
                    arg0->f385 = 0x78;
                    arg0->f0F = 0;
                    return;
                }
            }
            arg0->state = 3;
            arg0->f0D = -0x80;
            arg0->f0E = 0;
            arg0->f0F = 3;
            *(StgPos *)((u8 *)arg0 + 0x378) = arg0->pos; /* PS1-layout */
            arg0->f385 = 0xA;
            *(u8 *)((u8 *)arg0 + 0x384) = 0; /* PS1-layout */
            arg0->f380 = arg0->f56;
        }
    } else {
        arg0->f385 = timer - 1;
    }
}

void func_8010E068(u8 *arg0) {
    StgRec *r;
    s16 next;

    r = (StgRec *)arg0;
    if ((s8) r->f0E == 0) {
        if (r->f56 == ((r->f380 - 0x400) & 0xFFF)) {
            goto arrived;
        }
        next = r->f56 - 0x40;
        goto store;
    }
    if (r->f56 != ((r->f380 + 0x400) & 0xFFF)) {
        goto store_up;
    }
arrived:
    r->state = 2;
    r->f385 = 5;
    goto masked;
store_up:
    next = r->f56 + 0x40;
store:
    r->f56 = next;
masked:
    r->f56 = (s16) ((u16) r->f56 & 0xFFF);
}

void func_8010E0F0(StgRec *arg0) {
    u8 temp_v0;

    temp_v0 = (u8) (arg0->f385 - 1);
    arg0->f385 = (s8) temp_v0;
    if (((u32)temp_v0 << 0x18) == 0) {
        arg0->f44 = 0x80;
        arg0->f385 = 0x78;
        arg0->state = 0;
        arg0->fAC = 1;
        arg0->fCA = (u8) (arg0->fCA & 0xFE);
        func_800322A8((u8 *) arg0, 1, 0);
    }
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_8010A570", func_8010E154);

void func_8010E1AC(StgRec *arg0) {
    if (arg0->f385 == 0) {
        arg0->state = 1;
        return;
    }
    arg0->f385--;
}

/* PS1-layout: the halfword at +0x56 steps 0x80 toward the one at +0x380 (then it is masked to 12 bits); when they meet, the
 * halfword at +0x44 is set to 0x80 and the byte at +0xAC to 1. */
void func_8010E1DC(u8 *arg0) {
    s16 pos;
    s16 target;
    s16 next;

    pos = *(s16 *)&arg0[0x56];
    target = *(s16 *)&arg0[0x380];
    if (pos == target) {
        *(s16 *)&arg0[0x44] = 0x80;
        arg0[0x0A] = 0;
        arg0[0x0F] = 0;
        arg0[0x384] = 0;
        arg0[0xAC] = 1;
        arg0[0xCA] = (u8)(arg0[0xCA] & 0xFE);
        func_800322A8(arg0, 1, 0);
    } else {
        next = (target < pos) ? (pos - 0x80) : (pos + 0x80);
        *(s16 *)&arg0[0x56] = next;
    }
    *(s16 *)&arg0[0x56] = (s16)(*(u16 *)&arg0[0x56] & 0xFFF);
}

void func_8002FEA4(u8 *rec, s32 a, s32 b, s32 c);
void func_8010E278(StgRec *arg0) {
    u8 *sub = (u8 *)arg0 + 0x348; /* PS1-layout */

    if (arg0->f03 == 2 && (*(u32 *)((u8 *)arg0 + 0x08) /* PS1-layout */ & 0xFFFF00) == 0x60000) {
        if (arg0->padCB[0] < 0xB4U) {
            arg0->f56 = (s16)(((u16)arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, arg0->f382)) & 0xFFF);
            func_8002FEA4((u8 *)arg0, (s32)arg0->f44, 0, 0);
            arg0->padCB[0]++;
            return;
        }
        arg0->padCB[0] = 0;
        arg0->f09 = 1;
        arg0->state = 0;
        arg0->fCA &= 0x7F;
        return;
    }
    arg0->f56 = (s16)(((u16)arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, *(s16 *)(sub + 0x3A) /* PS1-layout */)) & 0xFFF);
    func_8002FEA4((u8 *)arg0, (s32)arg0->f44, 0, 0);
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_8010A570", func_8010E384);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_8010A570", func_8010E494);

void func_8010E4E4(StgRec *arg0) {
    arg0->f387 = 1;
    if (arg0->f385 != 0) {
        arg0->f385--;
        arg0->f56 = (arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&((PL_WORK *)D_800B51B0)->pos, arg0->f56, 0x80)) & 0xFFF;
        return;
    }
    arg0->fAC = 2;
    func_800322A8((u8 *)arg0, 2, 0);
    if (arg0->f03 == 2) {
        arg0->f387 = 7;
        *((u8 *)arg0 + 0x64) = 0; /* PS1-layout */
        *((u8 *)arg0 + 0x65) = 0; /* PS1-layout */
        *((u8 *)arg0 + 0x66) = 0; /* PS1-layout */
    }
    arg0->f44 = 0x2D0;
    arg0->state = 2;
    arg0->f382 = 0x10;
}

s32 func_80031DCC(u8 *arg0, s32 arg1, s32 arg2, u8 *arg3, s32 arg4, s32 arg5);
void func_8010E838(u8 *);
void func_8010E710(StgRec *arg0);

void func_8010E5AC(StgRec *arg0) {
    if ((func_80031DCC((u8 *)arg0 + 0x1C /* PS1-layout */, arg0->f56, 0x400, (u8 *)&((PL_WORK *)D_800B51B0)->fix, ((PL_WORK *)D_800B51B0)->rot.y, 0x400) == 0) || (arg0->f1DE == 0)) {
        if ((arg0->f03 == 2) && (arg0->f1DE == 0)) {
            arg0->f09 = 5;
            arg0->state = 0;
            arg0->fAC = 6;
            func_800322A8((u8 *)arg0, 6, 0);
            arg0->fCA |= 0x40;
            return;
        }
        arg0->state = 3;
        arg0->f385 = 0x14;
        arg0->padCB[0] = 0;
        arg0->fCA |= 0x80;
        func_8010E710(arg0);
        return;
    }
    arg0->f1DE--;
    if ((u32)arg0->f80 <= 0x2BF1F) {
        arg0->fAC = 4;
        arg0->f09 = 2;
        arg0->fCA |= 2;
        func_800322A8((u8 *)arg0, (u8)arg0->fAC, 0);
        *(s16 *)((u8 *)arg0 + 0xC8) = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[0xC]; /* PS1-layout */
        func_8010E838((u8 *)arg0);
        return;
    }
    func_8010E278(arg0);
}

void func_8010E710(StgRec *arg0) {
    s16 turned; /* narrow so the first angle compare loads the unsigned halfword like the original: an s32 turned changes one instruction */

    if (arg0->fC4 & 0xF00) {
        arg0->f44 = 0x80;
        arg0->state = 5;
        arg0->f09 = 0;
        turned = (arg0->f56 + 0x800) & 0xFFF;
        arg0->f380 = turned;
        if (turned >= arg0->f56) {
            arg0->fAC = 0xD;
        } else {
            arg0->fAC = 0xE;
        }
        func_800322A8((u8 *)arg0, (u8)arg0->fAC, 0);
        func_8010E1DC((u8 *)arg0);
        return;
    }
    if (arg0->f385 != 0) {
        func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
        arg0->f385 = arg0->f385 - 1;
        return;
    }
    if (arg0->fA6 != 1) {
        func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
        return;
    }
    arg0->f09 = 0;
    arg0->f44 = 0x80;
}

void func_8010E804(StgRec *arg0) {
    if (arg0->f385 != 0) {
        arg0->f385--;
        return;
    }
    arg0->f09 = 0;
    arg0->f44 = 0x80;
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_8010A570", func_8010E838);

extern u32 D_80114EA8[];

void func_8010E98C(StgRec *arg0) {
    PS1_FN(StgFn, D_80114EA8[arg0->state])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_8010A570", func_8010E9C8);

void func_8010EA70(StgRec *arg0) {
    if (arg0->fA6 == 2) {
        arg0->state = 2;
    }
}

void func_8010EA8C(StgRec *arg0) {
    arg0->f395 += 8;
    if (arg0->fA6 == 1) {
        arg0->state = 3;
    }
}

void func_8010EAB4(StgRec *arg0) {
    arg0->f395 -= 8;
    if (arg0->f395 < 0x21) {
        arg0->state = 4;
        arg0->fCA &= 0xFD;
    }
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_8010A570", func_8010EAEC);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_8010A570", func_8010EB88);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_8010A570", func_8010EC50);

void func_8010ED3C(StgRec *r) {
    u8 *c0;
    u8 *c1;
    u8 *c2;
    u8 v;
    s32 a, b, c;

    r->f56 = (r->f56 + func_80031BEC((SVECTOR *)&r->pos, (SVECTOR *)D_800B51C4, r->f56, r->f382)) & 0xFFF;
    if (r->fA7 == -1) {
        r->f09 = 1;
        r->state = 0;
    }
    if (r->f03 == 2) {
        c0 = (u8 *)&r->f64;
        c1 = c0 + 1;
        c2 = (u8 *)&r->f66;
        a = *c0 & 0x1F;
        b = *c1 & 0x1F;
        c = *c2 & 0x1F;
        r->f15E = a | (b << 5) | (c << 10);
        *c0 -= 4;
        *c1 -= 4;
        if ((s8)*c0 < 0) {
            *c0 = 0;
            *c1 = 0;
            r->f15E |= 0x8000;
        }
        if ((s16)r->f15E & 0x8000) {
            v = *c2 - 1;
            *c2 = v;
            if ((s8)v < 0) {
                *c2 = 0;
            }
        }
    }
}

extern u32 D_80114EC4[];

/* Per-frame step of a stage object of this overlay (an entry of the object table, handler table D_80114EC4 indexed by the state byte +0xA): runs the state
 * handler, then for a record of type 2 (byte +3) fades its colour halfword f15E: three bytes at +0x64..+0x66 hold the 5-bit red, green and blue levels, the colour is
 * built from them and red and green drop by 4 per frame; when red goes negative both are cleared and bit 15 of the colour is set, which counts blue down by one per frame.
 * With blue at zero the colour is the bare bit 15 and the three bytes are cleared. Then the animation is ticked (func_80032488), the word at +0xC4 receives the
 * result of func_8004B414 and `ground_y` the height probe (func_80048E6C). Unless bit 6 of the byte +0xCA is set: `ground_y` exceeding the previous y (pos2.y) by 0x10 or more
 * switches the record to byte +9 = 5, state 0, animation 6 (once); otherwise the record is put on the ground (pos.y and the fixed-point y f20), and if it was in byte +9 = 5 and not
 * yet in state 2 it moves to state 2 with animation 7 and clears f74. `hit` is the group at +0xC4. The object is not known, so the function keeps its address name. */
void func_8010EE48(StgRec *obj) {
    u8 *hit;
    u8 *red;
    u8 *green;
    u8 *blue;
    s8 blue_level;
    s32 ground_y;

    hit = (u8 *)obj + 0xC4; /* PS1-layout */
    PS1_FN(StgFn, D_80114EC4[obj->state])(obj);
    if (obj->f03 == 2) {
        red = (u8 *)&obj->f64;
        green = red + 1; /* PS1-layout */
        blue = (u8 *)&obj->f66;
        blue_level = *blue;
        if (blue_level == 0) {
            *(s16 *)&obj->f15E = -0x8000;
            *blue = 0;
            *green = 0;
            *red = 0;
        } else {
            obj->f15E = (*red & 0x1F) | ((*green & 0x1F) << 5) | ((blue_level & 0x1F) << 10);
            *red -= 4;
            *green -= 4;
            if ((s8)*red < 0) {
                *red = 0;
                *green = 0;
                obj->f15E |= 0x8000;
            }
            if ((s16)obj->f15E & 0x8000) {
                blue_level = *blue - 1;
                *blue = blue_level;
                if (blue_level < 0) {
                    *blue = 0;
                }
            }
        }
    }
    func_80032488(obj);
    *(s32 *)hit = func_8004B414((u8 *)obj);
    ground_y = func_80048E6C((u8 *)obj);
    if (!(hit[6] & 0x40)) { /* PS1-layout */
        if (ground_y - ((StgMove *)obj)->pos2.y >= 0x10) {
            if (obj->f09 != 5) {
                obj->f09 = 5;
                obj->state = 0;
                obj->fAC = 6;
                func_800322A8((u8 *)obj, 6, 0);
            }
        } else {
            if (obj->f09 == 5) {
                if (obj->state != 2) {
                    obj->state = 2;
                    obj->fAC = 7;
                    func_800322A8((u8 *)obj, 7, 0);
                    obj->f74 = 0;
                }
                }
            ((StgMove *)obj)->pos.y = ground_y;
            obj->f20 = (u32)ground_y << 16;
        }
    }
}

void func_8010F02C(StgRec *arg0) {
    if (arg0->fA6 == 1) {
        arg0->f46 = -0x300;
        arg0->state = 1;
        arg0->f74 = 1;
        func_8001A050(0x15F, &arg0->pos);
    }
}

void func_8010F074(StgRec *arg0) {
    s16 temp_v0;

    func_8002FEA4((u8 *)arg0, arg0->f44, arg0->f46, 0);
    temp_v0 = arg0->f46 + arg0->f4E;
    arg0->f46 = temp_v0;
    if (temp_v0 >= 0) {
        if (arg0->f1DC == 2) {
            arg0->f56 = (s16)(((u16)arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x10)) & 0xFFF);
        }
        arg0->fCA &= 0xBF;
    }
}

void func_8010F110(StgRec *rec) {
    u8 *arg0 = (u8 *)rec; /* PS1-layout byte view */
    /* PS1-layout: bytes at +0x09, +0x0A, +0x0F, +0x384, +0x385, +0xAC, +0xCA and a sign-tested byte at +0xA7, a halfword at +0x44 */
    if ((s8)arg0[0xA7] == -1) {
        arg0[0xAC] = 1;
        func_800322A8(arg0, 1, 0);
        *(s16 *)&arg0[0x44] = 0x80;
        arg0[0x09] = 0;
        arg0[0x0A] = 0;
        arg0[0x0F] = 0;
        arg0[0x385] = 0x78;
        arg0[0x384] = 0;
        arg0[0xCA] &= 0xFC;
    }
}
