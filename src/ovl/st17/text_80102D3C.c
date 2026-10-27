#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "stgqueue.h"
#include "stgspawn.h"
#include "actoranim.h"
#include "plwork.h"
#include "psyq/libc.h"
#include "nearobj.h"
extern u8 D_80122060[];
extern u8 D_80122074[];
extern u8 D_80121AA8[];
void func_800334C4(u8 *arg0);
void func_8010B7A4(u8 *arg0);
void func_8010534C(StgRec *);
void func_80105388(StgRec *);
void func_8010526C(StgRec *);
void func_8011058C(void *arg0);
void func_800319F4(u8 *arg0);
void func_80031988(u8 *arg0);
void func_80100704(void);
extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 D_8011AEA4[];
extern u8 D_800989F8[];
void func_8010070C(void);
void func_80100760(StgRec *arg0);
void func_80100768(StgRec *arg0);
void func_80100770(StgRec *arg0);
extern u32 D_8011AEE4[];
void func_8010093C(ObjHdr *arg0);
void func_80101D04(StgRec89 *arg0, s32 arg1);
extern u32 D_8011AF14[];
void func_80101D10(ObjHdr *arg0);
void func_8002F9C4(u8 *arg0, u8 *arg1);
void func_800322A8(u8 *arg0, s32 arg1, s32 arg2);
void func_80032304(u8 *, s32, s32);
extern u16 D_8011AF58[104];

void func_80102D3C(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    u8 mode;
    s8 step; /* a signed byte: the compares with 0x44 and 0x67 sign-extend it */

    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    arg0->fAD = arg0->fAC;
    switch (arg0->f08) {
    case 4:
        break;
    case 0:
        arg0->f03 = 1;
        arg0->f00 |= 2;
        func_8002F9C4((u8 *)arg0, (u8 *)arg0 + 3 /* PS1-layout */);
        arg0->f158 = 0x02000200;
        /* a word over f15C and f15E, then the halfword f15E over its upper half; kept as two stores for matching */
        *(u32 *)((u8 *)arg0 + 0x15C) = 0x200; /* PS1-layout */
        arg0->f15E = 0x4210;
        arg0->fAD = 0xFF;
        arg0->f78 = 0;
        arg0->fAC = 0;
        arg0->f0C = 0;
        arg0->f0D = 1;
        arg0->f0E = 0x38;
        arg0->f0F = 0;
        arg0->f08++;
        /* fallthrough */
    case 1:
        /* f0E runs 0..0x67 (an index into the 104-entry table); the table lookup is written before the increment, which the asm reloads separately */
        arg0->f58 = D_8011AF58[(s8)arg0->f0E] - 0x222;
        step = arg0->f0E + 1;
        arg0->f0E = step;
        if ((s8)arg0->f0F < 2) {
            if (step == 0x44) {
                arg0->f0E = 0;
                arg0->f0F++;
            }
        } else if (step == 0x67) {
            arg0->f08++;
        }
        break;
    case 2:
        arg0->fAC = 8;
        arg0->f0C = 0;
        arg0->f0D = 0;
        arg0->f08++;
        break;
    case 3:
        if (arg0->fA4 == 8) {
            arg0->f03 = 0;
            func_8002F9C4((u8 *)arg0, (u8 *)arg0 + 3 /* PS1-layout */);
            arg0->f158 = 0x02000200;
            /* same word-then-halfword pair as in case 0 */
            *(u32 *)((u8 *)arg0 + 0x15C) = 0x200; /* PS1-layout */
            arg0->f15E = 0x4210;
            arg0->f78 = 0;
            arg0->fAC = 8;
            arg0->fAD = 0xFF;
            arg0->f0C = 8;
            arg0->f08++;
        }
        break;
    }
    mode = arg0->fAC;
    if (mode != arg0->fAD) {
        if (arg0->f0D == 0) {
            func_800322A8((u8 *)arg0, mode, arg0->f0C);
            return;
        }
        func_80032304((u8 *)arg0, mode, arg0->f0C);
        func_800334C4((u8 *)arg0);
        return;
    }
    if (arg0->f0D == 0) {
        func_80032488(arg0);
        return;
    }
    func_80032538(arg0);
    func_800334C4((u8 *)arg0);
}

extern u32 D_8011B028[];

void func_80102FD8(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    PS1_FN(StgFn, D_8011B028[arg0->f09])(arg0);
}

void func_80103014(StgRec *arg0) {
    arg0->f158 = 0x02000200;
    *(u32 *)&arg0->f15C = 0x42100200;
    arg0->f00 = arg0->f00 | 2;
    func_8002F9C4((u8 *)arg0, 0);
    func_800322A8((u8 *)arg0, 1, 0);
    arg0->f09 = arg0->f09 + 1;
}

extern s32 D_800C4C58;

void func_80103084(StgRec *arg0) {
    switch (D_800C4C58) {
    case 0x14:
    case 0x50:
        func_800322A8((u8 *)arg0, 2, 0);
        break;
    case 0x64:
        func_800322A8((u8 *)arg0, 3, 0);
        break;
    }
    func_80032488(arg0);
}

extern u32 D_8011B030[];
extern u16 D_8011B060[36];

void func_80103108(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    s32 *sub;
    s32 flags;
    s16 idx;
    s32 v;
    s16 mode;

    arg0->fAD = arg0->fAC;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    arg0->f15E = 0x4210;
    arg0->f30E = rand();
    sub = (s32 *)((u8 *)arg0 + 0x308); /* PS1-layout */
    PS1_FN(StgFn2, D_8011B030[arg0->f08])(arg0, sub);
    if ((u8)arg0->fAC == 0) {
        if (arg0->f44 == 0) {
            idx = *(u16 *)&arg0->f314;
            if (idx == -1) {
                v = arg0->f58;
                if (v != 0) {
                    /* the arithmetic re-reads f58 (v only picks the arm): with v in the arithmetic cc1 loads f58 twice and drops the reload after the store */
                    arg0->f58 = v > 0 ? arg0->f58 - 8 : arg0->f58 + 8;
                    if (arg0->f58 != 0) {
                        goto anim_done;
                    }
                }
                if (!(arg0->f0D & 1)) {
                    mode = (*(u16 *)((u8 *)sub + 0x6) >> 4) & 3; /* PS1-layout */
                } else {
                    mode = ((*(u16 *)((u8 *)sub + 0x6) >> 6) & 3) + 0x12; /* PS1-layout */
                }
                *(s16 *)((u8 *)sub + 0xC) = mode; /* PS1-layout */
            } else {
                arg0->f58 = D_8011B060[idx % 36];
                *(u16 *)&arg0->f314 = (*(u16 *)&arg0->f314 + 1) & 0x7FFF;
            }
        } else {
            /* f58 is read from memory each time, no local: a local copy costs an extra move in each arm */
            if (arg0->f44 < 0) {
                if (arg0->f58 >= -0x5F) {
                    arg0->f58 = arg0->f58 - 8;
                }
            } else {
                if (arg0->f58 < 0x60) {
                    arg0->f58 = arg0->f58 + 8;
                }
            }
            *(s16 *)((u8 *)sub + 0xC) = -1; /* PS1-layout */
        }
anim_done:
        if (arg0->fAD != (u8)arg0->fAC) {
            func_80032304((u8 *)arg0, (u8)arg0->fAC, 0);
        } else {
            func_80032538(arg0);
        }
        func_800334C4((u8 *)arg0);
    } else if (arg0->fAD != (u8)arg0->fAC) {
        func_800322A8((u8 *)arg0, (u8)arg0->fAC, 0);
    } else {
        func_80032488(arg0);
    }
    /* flags loaded into a local first: inline, the load of the flags halfword comes after the other arguments */
    flags = *(u16 *)((u8 *)sub + 0x4); /* PS1-layout */
    func_800341BC((u8 *)arg0 + 0x180 /* PS1-layout */, 0xDC, 0, 0x8000, arg0->f01, (u8 *)sub + 0x28 /* PS1-layout */,
                  *(u16 *)((u8 *)sub + 0x8) | 0x05880000, 0x800000, (flags * 8) & 0x80); /* PS1-layout */
    sub[0xA] = 0;
}

void func_80036478(u8 *, u8, u32);
extern u32 D_80098844[];
extern u8 D_8011B054[];

/* The sub-record at 0x308 of the stage record (PS1-layout), as func_801033E4 clears it. */
typedef struct {
    u8 pad00[0x4];
    s16 f04;
    u8 pad06[0x2];
    s16 f08;
    s16 f0A;
    s16 f0C;
    s16 f0E;
    s16 f10;
    s16 f12;
    s16 f14;
    s16 f16;
    s16 f18;
    s16 f1A;
    s16 f1C;
    s16 f1E;
    s16 f20;
    s16 f22;
    s16 f24;
    u8 pad26[0x2];
    s32 f28;
    s32 f2C;
    u8 f30[0x4];
} Stg17Sub308;
PS1_LAYOUT(Stg17Sub308, 0x34);

void func_801033E4(StgRec *arg0, s32 *arg1) {
    Stg17Sub308 *s = (Stg17Sub308 *)arg1; /* PS1-layout */
    u32 tbl;
    s32 k;
    s32 v;

    s->f04 = 0;
    s->f0E = 0;
    s->f10 = 0;
    s->f0A = 0;
    s->f0C = -1;
    s->f08 = PS1_P(u8, PS1_P(u32, D_80098844[0])[arg0->f02])[0xA];
    s->f18 = 0;
    s->f16 = 0;
    s->f14 = 0;
    s->f12 = 0;
    s->f1A = 0;
    s->f1C = 0;
    s->f1E = 0;
    s->f24 = 0;
    s->f22 = 0;
    s->f20 = 0;
    s->f28 = 0;
    s->f2C = 0;
    func_80036478(s->f30, 0, 0);
    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, 0);
    arg0->f158 = 0x02000200;
    *(u32 *)((u8 *)arg0 + 0x15C) = 0x42100200; /* PS1-layout: word over f15C and f15E */
    arg0->fAD = 0xFF;
    k = arg0->f02; /* read early into a local: with the index read inline, the lbu of f02 lands after the table load */
    *(u32 *)((u8 *)arg0 + 0x64) = 0; /* PS1-layout: word store over f64 and f66 */
    arg0->fAC = 0;
    /* the table word is read here, before the halfword stores below (a later read compiles after them) */
    tbl = D_80098844[0];
    arg0->f48 = 0;
    arg0->f46 = 0;
    arg0->f44 = 0;
    v = PS1_P(u8, PS1_P(u32, tbl)[k])[0xC] << 4;
    arg0->f78 = PS1_A(D_8011B054);
    arg0->f08 = 1;
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0B = 0;
    arg0->f6E = v;
    arg0->fB0 = v;
    arg0->fB2 = v;
}

void func_8010483C(StgRec *, u8 *);
extern u32 D_8011B03C[];

void func_80103520(StgRec *arg0, s32 *arg1) {
    u32 flags;
    u32 flags0; /* a separate local for case 0: one shared local takes v1 instead of a0 in case 1 */

    if (*(u16 *)((u8 *)arg1 + 0x4) & 2) { /* PS1-layout */
        func_8010483C(arg0, (u8 *)arg1);
    }
    switch ((u8)arg0->fAC) {
    case 0:
        flags0 = *(u16 *)((u8 *)arg1 + 0x4); /* PS1-layout */
        if (flags0 & 0x20) {
            arg0->fAC = 2;
        } else if (flags0 & 4) {
            arg0->fAC = 1;
        }
        break;
    case 1:
        flags = *(u16 *)((u8 *)arg1 + 0x4); /* PS1-layout */
        if (flags & 0x10) {
            *(u16 *)((u8 *)arg1 + 0x4) = flags & 0xFFFB; /* PS1-layout */
            arg0->fAC = 0;
        } else if (flags & 0x20) {
            arg0->fAC = 2;
        } else if (arg0->fA7 == -1) {
            if (flags & 4) {
                arg0->fAC = 1;
                arg0->fAD = 0xFF;
            } else {
                arg0->fAC = 0;
            }
        }
        break;
    case 2:
        if (arg0->fA7 == -1) {
            arg0->fAC = 3;
        }
        break;
    }
    PS1_FN(StgFn2, D_8011B03C[arg0->f09])(arg0, arg1);
    if (*(u16 *)((u8 *)arg1 + 0x4) & 1) { /* PS1-layout */
        /* f09 is read again by the switch: a cached local changes 31 lines (formlint) */
        switch (arg0->f09) {
        case 0:
            arg0->f09 = 1;
            *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout: state and f0B as one halfword */
            break;
        case 1:
            arg0->f08 = 2;
            arg0->f09 = 0;
            *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout: state and f0B as one halfword */
            break;
        default:
            *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout: state and f0B as one halfword */
            break;
        }
        *(u16 *)((u8 *)arg1 + 0x4) = *(u16 *)((u8 *)arg1 + 0x4) & 0xFFFE; /* PS1-layout */
    }
}

void func_80031824(u8 *arg0);

void func_801036B4(StgRec *arg0, s32 *arg1) {
    StgRec *temp_a2;
    s32 temp_a1;

    temp_a2 = PS1_P(StgRec, (u32)*arg1);
    temp_a1 = arg0->f0C;
    temp_a2->f0C = (s8) (temp_a2->f0C | ((u32)1 << temp_a1));
    func_80031824((u8 *) arg0);
}

s32 func_8003648C(void *arg0, u8 *arg1);
void func_80104900(void *, void *);
extern u32 D_8011B044[];

void func_801036EC(StgRec *arg0, s32 *arg1) {
    func_8003648C((u8 *)arg1 + 0x30 /* PS1-layout */, (u8 *)arg0);
    PS1_FN(StgFn2, D_8011B044[arg0->state])(arg0, arg1);
    if ((u8)arg0->fAC == 1) {
        *(u16 *)((u8 *)arg1 + 0x4) = (u16)(*(u16 *)((u8 *)arg1 + 0x4) & 0xFFF7); /* PS1-layout */
    }
    if (*(u16 *)((u8 *)arg1 + 0x4) & 8) { /* PS1-layout */
        if (!(*(u16 *)((u8 *)arg1 + 0xA) & 3)) { /* PS1-layout */
            func_80104900(arg0, arg1);
        }
        *(u16 *)((u8 *)arg1 + 0xA) = (u16)(*(u16 *)((u8 *)arg1 + 0xA) + 1); /* PS1-layout */
        return;
    }
    *(u16 *)((u8 *)arg1 + 0xA) = 0; /* PS1-layout */
}

void func_8002FEA4(u8 *, s32, s32, s32);
u8 *func_80031618(void);

void func_801037B4(StgRec *arg0, s32 *arg1) {
    StgFx *fx;
    s32 dx; /* s32: an s16 local adds a sign extension and a larger frame */

    switch (arg0->state) {
    case 0:
        fx = (StgFx *)func_80031618();
        if (fx != NULL) {
            fx->kind = 5;
            fx->f2 = 0x80;
            fx->f3 = 0x41;
            fx->f38 = arg0->pos;
        }
        *(s16 *)((u8 *)arg1 + 0xE) = 0; /* PS1-layout */
        if (arg0->pos.z < 0x400) {
            arg0->f46 = 0;
            /* the store is written in each arm: a shared local keeps the value in another register and delays the store */
            if (arg0->pos.x < 0) {
                arg0->f44 = -0x100;
            } else {
                arg0->f44 = 0x100;
            }
            arg0->f48 = -0x80;
            arg0->f46 = 0;
            arg0->state = 1;
            return;
        }
        *(u16 *)((u8 *)arg1 + 0x4) = (u16)(*(u16 *)((u8 *)arg1 + 0x4) | 0x20); /* PS1-layout */
        arg0->f46 = 0x80;
        arg0->f48 = -0x200;
        arg0->f44 = 0;
        arg0->state = 2;
        return;
    case 1:
        func_8002FEA4((u8 *)arg0, arg0->f48, 0, arg0->f44);
        dx = arg0->pos.x;
        if (dx < 0) {
            dx = -dx;
        }
        if (dx >= 0x601 || arg0->pos.z >= 0x400) {
            fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                fx->kind = 5;
                fx->f2 = 0x80;
                fx->f3 = 0x41;
                fx->f38 = arg0->pos;
            }
            /* the same tail as the end of case 0, written again (the asm shares it by a jump; cc1 merges them) */
            *(u16 *)((u8 *)arg1 + 0x4) = (u16)(*(u16 *)((u8 *)arg1 + 0x4) | 0x20); /* PS1-layout */
            arg0->f46 = 0x80;
            arg0->f48 = -0x200;
            arg0->f44 = 0;
            arg0->state = 2;
        }
        return;
    case 2:
        arg0->f46 = (s16)(arg0->f46 + 4);
        if (*(s16 *)((u8 *)arg1 + 0xE) == 0x3C) { /* PS1-layout */
            arg0->f48 = -0x400;
        }
        *(s16 *)((u8 *)arg1 + 0xE) = (s16)(*(u16 *)((u8 *)arg1 + 0xE) + 1); /* PS1-layout */
        func_8002FEA4((u8 *)arg0, arg0->f48, arg0->f46, 0);
        if (arg0->pos.y >= -0x7F) {
            *(u16 *)((u8 *)arg1 + 0x4) = (u16)(*(u16 *)((u8 *)arg1 + 0x4) | 1); /* PS1-layout */
        }
        break;
    }
}
