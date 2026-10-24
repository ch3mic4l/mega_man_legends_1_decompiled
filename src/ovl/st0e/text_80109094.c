#include "common.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "psyq/libc.h"
#include "psyq/libgte.h"
#include "stgqueue.h"
#include "scene.h"
#include "memmap.h"
#include "objhdr.h"
#include "stgmove.h"
#include "stgturn.h"
#include "playerpos.h"
#include "psyq/libgpu.h"
#include "plwork.h"
#include "gte.h"
#include "stagedata.h"
#include "actorhelpers.h"
#include "gamehelpers.h"
#include "bearing.h"
#include "ovl/st0e_decls.h"
void func_8010918C(StgRec *);
extern u32 D_80110544[];
extern u8 D_80110CD8[];
extern u8 D_80110CD9;

void func_80109094(StgRec *arg0) {
    /* PS1-layout: the bytes 0x1C and 0x1D and the words 0x14 and 0x18 of the record */
    arg0->f00 = 1;
    /* the three -1 byte stores are s8: a u8 store makes cc1 load 0xFF here and -1 for the D_80110CD9 store (the original has them the other way round) */
    *(s8 *)((u8 *)arg0 + 0x1D) /* PS1-layout: a byte of the record's f1C word */ = -1;
    *(s8 *)((u8 *)arg0 + 0x1C) /* PS1-layout: a byte of the record's f1C word */ = -1;
    *(u32 *)&arg0->pos = PS1_P(u32, D_80110544[Game_stage[0]])[D_800C1B61[0]];
    *(u32 *)((u8 *)arg0 + 0x18) /* PS1-layout: the second word of pos */ = 0;
    *(s8 *)D_80110CD8 = -1;
    D_80110CD9 = 0xFF;
    switch (Game_stage[0]) {
    case 0:
        func_8001DCD0(0x630);
        break;
    case 9:
        func_8001DCD0(0x610);
        break;
    case 14:
        func_8001DCD0(0x610);
        break;
    case 19:
        func_8001DCD0(0x620);
        break;
    case 20:
        func_8001DCD0(0x609);
        break;
    case 26:
        func_8001DCD0(0x605);
        break;
    case 29:
        func_8001DCD0(0x604);
        break;
    }
    arg0->f08 = 1;
    func_8010918C(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text_80109094", func_8010918C);

#define SPAWN_B0(o)         \
    (o)[0] = e->id;         \
    PS1_ORDER();            \
    (o)[2] = e->b2;         \
    PS1_ORDER();            \
    (o)[3] = e->b3;         \
    PS1_ORDER()
#define SPAWN_B45(o)        \
    (o)[4] = e->b4;         \
    PS1_ORDER();            \
    (o)[5] = e->b5;         \
    PS1_ORDER()
#define SPAWN_COMMON(o)                                  \
    OW(o, 0xC) = e->w8;                                  \
    PS1_ORDER();                                         \
    t = (s32)((u32)(s32)e->x << 16);                     \
    OW(o, 0x34) = t;                                     \
    OW(o, 0x1C) = t;                                     \
    PS1_ORDER();                                         \
    t = (s32)((u32)(s32)e->y << 16);                     \
    OW(o, 0x38) = t;                                     \
    OW(o, 0x20) = t;                                     \
    PS1_ORDER();                                         \
    t = (s32)((u32)(s32)e->z << 16);                     \
    OW(o, 0x3C) = t;                                     \
    OW(o, 0x24) = t;                                     \
    PS1_ORDER();                                         \
    *(P8 *)((o) + 0x2C) = *(P8 *)((u8 *)e + 0xC); /* PS1-layout: an 8-byte copy over x, y, z and pad12 */ \
    PS1_ORDER();                                         \
    *(P8 *)((o) + 0x14) = *(P8 *)((o) + 0x2C);           \
    OH(o, 0x5C) = 0;                                     \
    OH(o, 0x54) = 0;                                     \
    PS1_ORDER();                                         \
    t = e->b7;                                           \
    code = (o)[1];                                       \
    PS1_ORDER();                                         \
    OH(o, 0x60) = 0;                                     \
    OH(o, 0x58) = 0;                                     \
    OH(o, 0x5E) = t << 4;                                \
    OH(o, 0x56) = t << 4;                                \
    PS1_ORDER()
#define SPAWN_RECORD()      \
    pair[1] = code;         \
    pair[0] = i;            \
    pair += 2
#define OW(o, off) (*(u32 *)((o) + (off)))
#define OH(o, off) (*(u16 *)((o) + (off)))
void func_8010964C(StgRec *arg0) {
    /* PS1-layout: the word +0x18 and the bytes 0x1C and 0x1D of the record */
    s32 i = 0;
    StgSpawnHdr *hdr = PS1_P(StgSpawnHdr, *(u32 *)((u8 *)arg0 + 0x18)); /* PS1-layout: a word inside pos */
    StgSpawnEnt *e = PS1_P(StgSpawnEnt, hdr->list);
    u8 *pair = D_80110CD8;
    u8 *w = (u8 *)arg0 + 0x14;

    if (e->id != -1) {
        do {
            if (func_8001DA58(e->flag) == 0) {
                switch (e->cls) {
                case 0x20: {
                    u8 *o = func_80031418();
                    if (o != 0) {
                        u8 code;
                        s32 t;

                        SPAWN_B0(o);
                        SPAWN_B45(o);
                        SPAWN_COMMON(o);
                        SPAWN_RECORD();
                    }
                    break;
                }
                case 0x40: {
                    u8 *o = func_80031498();
                    if (o != 0) {
                        u8 code;
                        s32 t;

                        SPAWN_B0(o);
                        SPAWN_B45(o);
                        SPAWN_COMMON(o);
                        SPAWN_RECORD();
                    }
                    break;
                }
                case 0x60: {
                    u8 *o = func_80031518();
                    if (o != 0) {
                        u8 code;
                        s32 t;

                        SPAWN_B0(o);
                        SPAWN_COMMON(o);
                        SPAWN_RECORD();
                    }
                    break;
                }
                case 0xE0: {
                    u8 *o = func_80031734();
                    if (o != 0) {
                        u8 code;
                        u16 h;

                        SPAWN_B0(o);
                        OW(o, 0xC) = e->w8;
                        PS1_ORDER();
                        *(P8 *)(o + 0x38) = *(P8 *)((u8 *)e + 0xC); /* PS1-layout: an 8-byte copy over x, y, z and pad12 */
                        PS1_ORDER();
                        h = e->x;
                        code = o[1]; /* PS1-layout: pad1 of the pool header (ObjHdr) */
                        OH(o, 0x1C) = h;
                        PS1_ORDER();
                        OH(o, 0x1E) = e->y;
                        PS1_ORDER();
                        OH(o, 0x20) = e->z;
                        PS1_ORDER();
                        SPAWN_RECORD();
                    }
                    break;
                }
                }
            }
            PS1_ORDER();
            e++;
            i++;
        } while (e->id != -1);
    }
    *(s8 *)pair = -1;
    pair[1] = 0xFF;
    PS1_ORDER();
    w[8] = hdr->h2; /* PS1-layout: record +0x1C: the byte at the start of f1C */
    PS1_ORDER();
    w[9] = hdr->h0; /* PS1-layout: record +0x1D: a byte inside f1C */
    arg0->f08 = 1;
}

void func_80109AE8(StgRec *arg0) {
    PS1_FN(StgFn, D_801105D4[arg0->f08])(arg0);
}

void func_80109B24(StgRec *arg0) {
    u32 i;
    u8 *o;
    u8 *o2;

    arg0->f00 |= 6;
    func_8002F9C4((u8 *)arg0, (u8 *)arg0 + 3); /* PS1-layout: the sub-record at +3 */
    arg0->f40 = 0x02808080;
    OW((u8 *)arg0, 0x4C) = 0; /* PS1-layout */
    if (arg0->f03 == 0) {
        i = 0;
        do {
            o = func_80031618();
            if (o != NULL) {
                /* PS1-layout: the effect slot's bytes at 0, 2, 3 and 0xC */
                D_80110D58[i] = PS1_A(o);
                o[0] = 1;
                o[2] = 0x18;
                o[3] = 0;
                o[0xC] = arg0->f01;
            }
            i++;
        } while (i < 7);
    }
    o2 = func_80031734();
    if (o2 != NULL) {
        /* PS1-layout: the second slot's bytes at 0, 2, 3, 8, 0xC..0xF and the halfwords at 0x38..0x3C, words at 0x40 and 0x4C */
        o2[0] = arg0->f00;
        o2[2] = arg0->f02;
        o2[3] = 1;
        o2[0xC] = 0;
        o2[0xD] = 0;
        o2[0xE] = 0;
        o2[0xF] = 0;
        OH(o2, 0x38) = arg0->f38.x;
        OH(o2, 0x3A) = arg0->f38.y;
        OH(o2, 0x3C) = arg0->f38.z;
        func_8002F9C4(o2, o2 + 3);
        OW(o2, 0x40) = 0x2C808080;
        OW(o2, 0x4C) = 0;
        o2[8]++;
        arg0->f0D++;
        OW((u8 *)arg0, 0x48) = PS1_A(o2); /* PS1-layout */
    }
    arg0->f08++;
}

void func_80109C8C(StgRec *h) {
    StgMove *r = (StgMove *)h;
    MATRIX *temp_s0;

    temp_s0 = (MATRIX *)((u8 *)r + 0x18); /* PS1-layout */
    r->fix.x = 0;
    r->fix.z = 0;
    *(u32 *)&r->pos2.x = 0;
    *(u32 *)&r->pos2.z = 0;
    r->fix2.x = 0;
    r->ang.z = r->ang.z + 0x20;
    *(u32 *)&r->pos.z = 0x1000;
    r->fix.y = 0x1000;
    r->fix.w = 0x1000;
    RotMatrixY(r->ang.z, temp_s0);
    ScaleMatrix(temp_s0, D_801105C4);
}

void func_80109D00(StgRec *arg0) {
    u32 i;

    func_80031A4C((u8 *)arg0);
    if (arg0->f0D != 0) {
        func_80031A4C(PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x48))); /* PS1-layout */
    }
    i = 0;
    do {
        func_80031988(PS1_P(u8, D_80110D58[i]));
        i++;
    } while (i < 7);
}

void func_80109D74(StgFx *arg0) {
    PS1_FN(StgFxFn, D_80110604[arg0->f3])(arg0);
}

void func_80109DB0(StgRec *arg0) {
    PS1_FN(StgFn, D_80110624[arg0->f08])(arg0);
}

extern s16 D_800C1CA4[];
extern s16 D_800C1CA6;
extern s16 D_800C1CA8;
extern s16 D_800C1CAA;
extern s32 D_801105E0[3];
extern u8 D_801105EC[];
extern u8 D_801105F8[];
void func_8010A228(StgRec *arg0);

void func_80109DEC(StgRec *arg0) {
    PL_WORK *pl;
    u8 *p2c;
    s16 w; /* narrow copy of D_800C1CAA: loaded once and stored from the same register */
    s32 v;
    s16 w2; /* matching form: narrow copy of v for the halfword store, which keeps the load sign-extended and the store from a second register */
    s32 pad[4]; /* matching form: unused, gives the original's 0x48-byte frame */
    s16 x; /* the compared x, stored back as it is; matching form: a halfword, widening it changes 17 listing lines, the register choices and the frame (0x48 to 0x40) */
    s32 ux; /* the second copy reloads x as an unsigned halfword: the (u16) casts keep that load (also for y and z) */
    s16 *flag;
    s32 y;
    s32 z;
    u8 *pos;

    /* matching form: the matrix at 0x18 is set through words; equivalent named matrix-component stores change 43 listing lines and grow the function by 20 bytes */
    *(u32 *)((u8 *)arg0 + 0x18) /* PS1-layout */ = 0x1000;
    arg0->f20 = 0x1000;
    arg0->f28 = 0x1000;
    arg0->f1C = 0;
    arg0->f24 = 0;
    arg0->f2C = 0;
    arg0->f30 = 0;
    arg0->f34 = 0;
    /* matching form: the two halfword clears repeat part of the word clears above; dropping them changes 36 listing lines and shrinks the function by 8 bytes */
    *(s16 *)((u8 *)arg0 + 0x30) = 0; /* PS1-layout */
    *(s16 *)((u8 *)arg0 + 0x34) = 0; /* PS1-layout */
    arg0->f00 |= 6;
    *(s16 *)((u8 *)arg0 + 0x32) = (s32)((u32)arg0->f0F << 0x18) >> 0x14; /* PS1-layout */
    RotMatrixYXZ((SVECTOR *)((u8 *)arg0 + 0x30) /* PS1-layout */, (MATRIX *)((u8 *)arg0 + 0x18) /* PS1-layout */);
    pl = (PL_WORK *)D_800B51B0;
    p2c = (u8 *)arg0 + 0x2C; /* PS1-layout: f2C and the halfword at +0x32 */
    if (Game_stage[0] == 0xE) {
        func_8002F9C4((u8 *)arg0, NULL);
    } else {
        func_8002F9C4((u8 *)arg0, (u8 *)arg0 + 0xC); /* PS1-layout */
    }
    arg0->f0B = arg0->f0D;
    if (Game_stage[0] == 0xE || Game_stage[0] == 0x14 || *(u16 *)Game_stage /* PS1-layout: the original reads this test as a halfword */ == 0x13) {
        arg0->f10 = (s32)PS1_A(D_801105EC);
        if ((arg0->f05 & 0xF) != 0 || *(flag = D_800C1CA4) /* matching form: the address stays in a register for the store at the end of the success path */ != 0) {
            arg0->f09 = 0;
            arg0->state = 0;
            if (Game_stage[0] == 0xE) {
                arg0->f38.y = -0x181;
            } else if (Game_stage[0] == 0x14) { /* matching form: the two stages keep separate arms; one test of both folds to a range test */
                arg0->f38.y = -1;
            } else if (Game_stage[0] == 0x13) {
                arg0->f38.y = -1;
            }
            arg0->f0E = 8;
        } else {
            x = arg0->f38.x;
            if (x == pl->pos.x && arg0->f38.z == pl->pos.z) {
                pl->pos.x = x;
                pl->savedPos.x = x;
                y = (u16)arg0->f38.y;
                pl->pos.y = y;
                pl->savedPos.y = y;
                z = (u16)arg0->f38.z;
                pl->savedFix.x = (s32)((u32)(s32)pl->savedPos.x << 0x10);
                pl->pos.z = z;
                pl->savedPos.z = z;
                pl->savedFix.y = (s32)((u32)(s32)pl->savedPos.y << 0x10);
                pl->savedFix.z = (s32)((u32)(s32)pl->savedPos.z << 0x10);
                pl->rot.y = (*(u16 *)(p2c + 6) + 0x800) & 0xFFF; /* PS1-layout: halfword at +0x32 */
                pl->savedRot.y = pl->rot.y;
                if (func_80042238((u8 *)pl) != 1 || pl->kind == 3) {
                    return;
                }
                pl->kind = 3;
                pos = (u8 *)&arg0->f38;
                pl->f09 = 1;
                pl->fBD |= 0x10;
                ux = (u16)arg0->f38.x;
                pl->pos.x = ux;
                pl->savedPos.x = ux;
                y = (u16)arg0->f38.y;
                pl->pos.y = y;
                pl->savedPos.y = y;
                z = (u16)arg0->f38.z;
                pl->savedFix.x = (s32)((u32)(s32)pl->savedPos.x << 0x10);
                pl->savedRot.x = 0;
                pl->savedRot.z = 0;
                pl->f448 = 0;
                pl->pos.z = z;
                pl->savedPos.z = z;
                pl->savedFix.y = (s32)((u32)(s32)pl->savedPos.y << 0x10);
                pl->savedFix.z = (s32)((u32)(s32)pl->savedPos.z << 0x10);
                pl->rot.y = (*(u16 *)(p2c + 6) + 0x800) & 0xFFF; /* PS1-layout: halfword at +0x32 */
                pl->savedRot.y = pl->rot.y;
                arg0->f0E = 8;
                arg0->f09 = 2;
                *(u32 *)p2c = func_80048EA4(pos, D_801105E0, 0, 0xFFFF);
                func_8001A050(0x176, (StgPos *)pos);
                *flag = 1;
            } else {
                arg0->f09 = 0;
                arg0->state = 0;
                if (Game_stage[0] == 0xE) {
                    arg0->f38.y = -0x181;
                } else if (Game_stage[0] == 0x14) { /* matching form: separate arms, as above */
                    arg0->f38.y = -1;
                } else if (Game_stage[0] == 0x13) {
                    arg0->f38.y = -1;
                }
                arg0->f0E = 8;
                D_800C1CA4[0] = 1;
            }
        }
    } else {
        if ((s8)arg0->f0F == 0) {
            arg0->f10 = (s32)PS1_A(D_801105EC);
        } else {
            arg0->f10 = (s32)PS1_A(D_801105F8);
        }
        arg0->f09 = 0;
        arg0->state = 0;
        if ((arg0->f05 & 0xF) == 2) {
            w = D_800C1CAA;
            if (w != 0) {
                *(u32 *)p2c = arg0->f38.y;
                arg0->f38.y = w;
                arg0->f05 = 0x11;
            } else {
                *(u32 *)p2c = arg0->f38.y;
            }
        } else {
            *(u32 *)p2c = arg0->f38.y;
            v = (arg0->f0B == 0) ? D_800C1CA6 : D_800C1CA8;
            w2 = v;
            if (v != 0) {
                arg0->f38.y = w2;
                arg0->f05 = (arg0->f05 & 0xF0) | 2;
            }
        }
    }
    arg0->f08 = 1; /* matching form: stored before the colour word, which gives the constants the original registers */
    arg0->f40 = 0x2C808080;
    arg0->f0D = 0x78;
    func_8010A228(arg0);
}

void func_8010A228(StgRec *arg0) {
    PS1_FN(StgFn, D_80110630[arg0->f09])(arg0);
    func_80051B68((u8 *)arg0, 5, -1, 0);
}

void func_8010A284(u8 *arg0) {
    func_80031A4C(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text_80109094", func_8010A2A4);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text_80109094", func_8010A5D8);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text_80109094", func_8010A798);

void func_8010AA3C(StgRec *arg0) {
    St13Req *req = (St13Req *)D_800C3558;

    D_800C356C = 1;
    func_8001A050(0x179, &arg0->f38);
    if (Game_stage[0] == 0xE) {
        D_800C356E[0] = 0xC;
        D_800C3560[0] = 0xBEC;
        D_800C3562[0] = -1;
        D_800C356F[0] = 0;
        D_800C3564[0] = 0x13FD;
        D_800C356A[0] = 0;
    } else if (Game_stage[0] == 0x14) {
        D_800C356E[0] = 0xB;
        D_800C356F[0] = 2;
        D_800C3560[0] = -0x200;
        D_800C3562[0] = -0x101;
        D_800C3564[0] = -0x271;
        D_800C356A[0] = 0;
    } else if ((s8)D_800C1B8B[0] != 0) {
        D_800C356E[0] = 0x13;
        D_800C356F[0] = 0xC;
        D_800C3562[0] = -1;
        D_800C3564[0] = -0x1C0;
        D_800C3560[0] = 0;
        D_800C356A[0] = 0x800;
    } else {
        D_800C356E[0] = 0xA;
        D_800C3560[0] = -0x1A00;
        D_800C3562[0] = -0x601;
        D_800C356F[0] = 0;
        D_800C3564[0] = 0x17E0;
        D_800C356A[0] = 0;
    }
    req->b19 = 0xFF;
    req->b15 = 0;
    req->b18 = 2;
    arg0->f09 = arg0->f09 + 1;
}

void func_8010ABC4(StgRec *arg0) {
    if (D_800C356C == 2 && D_80098A72 == 0) {
        D_800C356C += 1;
        func_80042314(D_800B51B0);
    }
}

void func_8010AC1C(StgRec *arg0) {
    if (!(D_80098A58 & 0x08000000)) {
        arg0->f0E = 4;
        arg0->f09 = 2;
        func_8001A050(0x176, &arg0->f38);
        func_80053A08(0, 0x1B);
    }
}

void func_8010AC74(StgRec *arg0) {
    PS1_FN(StgFn, D_80110648[arg0->f08])(arg0);
}

void func_8010ACB0(StgRec *r) {
    u8 *b = (u8 *)r; /* PS1-layout */
    *(u32 *)(b + 0x18) = 0x1000; /* PS1-layout: record +0x18: a word inside pos */
    r->f1C = 0;
    r->f20 = 0x1000;
    r->f24 = 0;
    r->f28 = 0x1000;
    r->f2C = 0;
    r->f30 = 0;
    r->f34 = 0;
    *(u16 *)(b + 0x30) = 0; /* PS1-layout: record +0x30: the halfword at the start of f30 */
    *(u16 *)(b + 0x32) = 0; /* PS1-layout: record +0x32: a halfword inside f30 */
    *(u16 *)(b + 0x34) = 0; /* PS1-layout: record +0x34: the halfword at the start of f34 */
    *b |= 6;
    RotMatrixYXZ((SVECTOR *)(b + 0x30) /* PS1-layout: an SVECTOR over f30..f34 passed to RotMatrixYXZ */, (MATRIX *)(b + 0x18) /* PS1-layout: a MATRIX over +0x18..+0x37 passed to RotMatrixYXZ */);
    func_8002F9C4(b, b + 3); /* PS1-layout: the address of byte +3 of the record passed to func_8002F9C4 as a byte pointer */
    r->f08 = 1;
    r->f09 = 0;
    r->f40 = 0x2C808080;
    func_8010AD48(r);
}

void func_8010AD48(StgRec *arg0) {
    PS1_FN(StgFn, D_80110654[arg0->f09])(arg0);
}

void func_8010AD84(u8 *arg0) {
    func_80031A4C(arg0);
}

void func_8010ADA4(StgRec *arg0) {
    if (D_800B5226 != 0) {
        if (D_800B5270 == PS1_A(arg0)) {
            arg0->f09 = 1;
            arg0->f03 = 2;
            func_8001A050(0x113, &arg0->f38);
            func_8002F9C4((u8 *)arg0, &arg0->f03);
            arg0->f0D = 0x1E;
        }
    }
    func_80051B68((u8 *)arg0, 5, -1, 0);
}

void func_8010AE2C(StgRec *arg0) {
    StgPos p;

    if (arg0->f0D != 0) {
        arg0->f0D--;
        func_80051B68((u8 *)arg0, 5, -1, 0);
        return;
    }
    p = arg0->f38;
    p.y -= 0x301;
    p.x -= 0x3E;
    p.z -= 0x3E;
    func_8010D9F8(0, 4, 1, &p);
    p.x -= 0x3E;
    p.z -= 0x3E;
    func_8010D9F8(0, 5, 1, &p);
    p.x -= 0x3E;
    func_8010D9F8(0, 6, 1, &p);
    p.x -= 0x3E;
    func_8010D9F8(0, 6, 1, &p);

    p.x = arg0->f38.x;
    p.z = arg0->f38.z;
    p.x += 0x3E;
    p.z += 0x3E;
    func_8010D9F8(0, 6, 1, &p);
    p.x += 0x3E;
    p.z += 0x3E;
    func_8010D9F8(0, 5, 1, &p);
    p.x += 0x3E;
    func_8010D9F8(0, 4, 1, &p);
    p.x += 0x3E;
    func_8010D9F8(0, 6, 1, &p);

    p.x = arg0->f38.x;
    p.z = arg0->f38.z;
    p.x -= 0x3E;
    p.z += 0x3E;
    func_8010D9F8(0, 5, 1, &p);
    p.x -= 0x3E;
    p.z += 0x3E;
    func_8010D9F8(0, 6, 1, &p);
    p.x -= 0x3E;
    func_8010D9F8(0, 6, 1, &p);
    p.x -= 0x3E;
    func_8010D9F8(0, 4, 1, &p);

    p.x = arg0->f38.x;
    p.z = arg0->f38.z;
    p.x += 0x3E;
    p.z -= 0x3E;
    func_8010D9F8(0, 6, 1, &p);
    p.x += 0x3E;
    p.z -= 0x3E;
    func_8010D9F8(0, 4, 1, &p);
    p.x += 0x3E;
    func_8010D9F8(0, 5, 1, &p);
    p.x += 0x3E;
    func_8010D9F8(0, 4, 1, &p);

    func_80052528((s32)PS1_A(arg0));
    if (arg0->f05 != 0) {
        func_8001DA8C(0x60CU);
    }
    arg0->f08 = 2;
    func_8001A050(0x114, &arg0->f38);
}

void func_8010B164(StgRec *arg0) {
    PS1_FN(StgFn, D_80110648[arg0->f08])(arg0);
}

void func_8010B1A0(void) {}

void func_8010B1A8(StgFx *h) {
    StgRec *arg0 = (StgRec *)h;
    s32 scale[3];
    u8 *m;

    PS1_FN(StgFn, D_8011065C[arg0->f08])(arg0);
    m = (u8 *)arg0 + 0x18; /* PS1-layout: the sub-record at +0x18 */
    RotMatrixYXZ((SVECTOR *)((u8 *)arg0 + 0x30), (MATRIX *)m); /* PS1-layout: an SVECTOR over f30 and f34 */
    scale[0] = 0x1000;
    scale[1] = 0x1000;
    scale[2] = 0x1000;
    ScaleMatrix((MATRIX *)m, (VECTOR *)scale);
}

void func_8010B21C(StgRec *arg0) {
    s16 sp10[3];

    *(s16 *)((u8 *)arg0 + 0x30) = 0; /* PS1-layout */
    *(s16 *)((u8 *)arg0 + 0x32) = 0; /* PS1-layout */
    *(s16 *)((u8 *)arg0 + 0x34) = 0; /* PS1-layout */
    arg0->f00 |= 6;
    func_8002F9C4((u8 *)arg0, &arg0->f03);
    arg0->f08 = 1; /* matching form: stored before the colour word, which gives the constants the original registers and scheduling */
    arg0->f40 = 0x2C808080;
    arg0->f0D = 0x28;
    arg0->f09 = 0;
    arg0->f0E = 0x78;
    if (arg0->f0C == 0) {
        sp10[0] = -0x900;
        sp10[1] = -0x12B;
        sp10[2] = -0x2300;
        func_8003AC9C(func_80048D08(2, sp10), 0x61302);
    } else {
        sp10[0] = -0x1700;
        sp10[1] = -0x2AB;
        sp10[2] = -0x2300;
        func_8003AC9C(func_80048D08(2, sp10), 0x61402);
    }
}

void func_8010B2FC(StgRec *arg0) {
    PS1_FN(StgFn, D_80110668[arg0->f09])(arg0);
}

/* Stg_player_contact: contact test of a stage object (obj) with the player, a mode handler reached through the overlay's handler table. When the object's
 * position (+0x38) is within 0x384 of Player_work +0x14 (func_800302E4), the position in 16.16 is tested with func_80031DCC (arguments: the position,
 * the halfword +0x32 plus 0x400, 0x100, Player_work +0x1C, D_800B5206 and 0x800); on a hit the byte f09 becomes 1, an effect is started with func_8003AC9C(func_80048D08(2, offset), key) at a side offset chosen by
 * f0C (0: key 0x60302, otherwise 0x60402) and the sound 0x175 plays at the object's position. */
void Stg_player_contact(StgRec *obj) {
    s32 obj_pos16[3];
    s16 fx_offset[3];
    PL_WORK *player = (PL_WORK *)D_800B51B0; /* kept across the calls */

    if (func_800302E4((u8 *)&player->pos, (u8 *)obj + 0x38) < 0x384) { /* PS1-layout: the position at +0x38 */
        obj_pos16[0] = (s32)obj->f38.x * 0x10000;
        obj_pos16[1] = (s32)obj->f38.y * 0x10000;
        obj_pos16[2] = (s32)obj->f38.z * 0x10000;
        if (func_80031DCC((VECTOR *)obj_pos16, *(s16 *)((u8 *)obj + 0x32) + 0x400, 0x100, (VECTOR *)&player->fix, D_800B5206[0], 0x800) != 0) { /* PS1-layout: halfword at +0x32 */
            obj->f09 = 1;
            if (obj->f0C == 0) {
                fx_offset[0] = -0x900;
                fx_offset[1] = -0x12B;
                fx_offset[2] = -0x2300;
                func_8003AC9C(func_80048D08(2, fx_offset), 0x60302);
            } else {
                fx_offset[0] = -0x1700;
                fx_offset[1] = -0x2AB;
                fx_offset[2] = -0x2300;
                func_8003AC9C(func_80048D08(2, fx_offset), 0x60402);
            }
            func_8001A050(0x175, &obj->f38);
        }
    }
}

void func_8010B468(StgRec *arg0) {
    s16 temp_v0;

    temp_v0 = (*(u16 *)&arg0->f34 - 0x50) & 0xFFF;
    *(u16 *)&arg0->f34 = temp_v0;
    if (temp_v0 < 0xC01) {
        *(u16 *)&arg0->f34 = 0xC00U;
        arg0->f09 = 2;
    }
}

void func_8010B49C(void) {}

void func_8010B4A4(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    func_80031A4C(arg0);
}

void func_8010B4C4(void) {}

extern u32 D_80110674[];
typedef void StgFnU8(u8 *);

void func_8010B4CC(StgFx *arg0) {
    SVECTOR ang;
    VECTOR sc;
    MATRIX *mtx;

    mtx = (MATRIX *)((u8 *)arg0 + 0x18); /* PS1-layout */
    PS1_FN(StgFnU8, D_80110674[arg0->f08])((u8 *)arg0);
    ang.vx = 0;
    ang.vy = 0;
    ang.vz = 0;
    RotMatrixYXZ(&ang, mtx);
    sc.vx = 0x1000;
    sc.vy = arg0->f2C;
    sc.vz = 0x1000;
    ScaleMatrix(mtx, &sc);
}

void func_8010B554(u8 *arg0) {
    StgRec *r = (StgRec *)arg0;
    *(u32 *)((u8 *)r + 0x18) /* PS1-layout */ = 0x1000;
    r->f1C = 0;
    r->f20 = 0x1000;
    r->f24 = 0;
    r->f28 = 0x1000;
    r->f2C = 0;
    r->f30 = 0;
    r->f34 = 0;
    r->f00 |= 6;
    func_8002F9C4((u8 *)r, &r->f03);
    r->f08 = 1;
    r->f09 = 0;
    r->state = 0;
    r->f40 = 0x2C808080;
    r->f2C = 0x1000;
}

extern u32 D_80110680[];

/* h stays a byte pointer with a cast at each use: a StgRec * alias local moves the record into a different register and differs in 3 lines */
void func_8010B5D8(u8 *h) {
    StgPos sp28;
    u32 *hit = (u32 *)(h + 0x48); /* PS1-layout: the words at 0x48 and 0x4C, also the block passed to func_800341BC below */

    if (*hit != 0) {
        ((StgRec *)h)->f09 = 1;
    }
    sp28 = ((StgRec *)h)->f38;
    sp28.y -= 0x28;
    sp28.z -= 0x80;
    func_800341BC((u8 *)&sp28, 0x3C, 0, 0xC000, ((StgRec *)h)->f01, (u8 *)hit, 0x04000000, 0, 0x80);
    PS1_FN(StgFn, D_80110680[((StgRec *)h)->f09])((StgRec *)h);
    *(u32 *)(h + 0x48) = 0; /* PS1-layout: the word over f48 and f4A */
}

void func_8010B6A8(u8 *arg0) {
    func_80031A4C(arg0);
}

void func_8010B6C8(StgRec *arg0) {}

void func_8010B6D0(StgRec *arg0) {
    u32 *p = &arg0->f2C;
    u8 k = arg0->f05;

    if (k == 0) {
        if (func_8001DA58(0x605) == 0) {
            func_8001A050(0x11E, &arg0->f38);
        }
        func_8001DA8C(0x605);
    } else if (k == 1) {
        if (func_8001DA58(0x606) == 0) {
            func_8001A050(0x11E, &arg0->f38);
        }
        func_8001DA8C(0x606);
    } else if (k == 2) {
        if (func_8001DA58(0x604) == 0) {
            func_8001A050(0x11E, &arg0->f38);
        }
        func_8001DA8C(0x604);
    }
    *p = 0x10;
    arg0->f09 = 2;
    arg0->f0B = 0x80;
}

void func_8010B7A0(StgRec *r) {
    u32 t;

    if (r->f0B != 0) {
        r->f0B--;
        return;
    }
    t = r->f05;
    r->f2C = 0x1000;
    r->f09 = 0;
    if (t == 0) {
        func_8001DCD0(0x605);
    } else if (t == 1) {
        func_8001DCD0(0x606);
    } else if (t == 2) {
        func_8001DCD0(0x604);
    }
}

extern u32 D_8011068C[];

void func_8010B810(StgFx *arg0) {
    SVECTOR rot;
    VECTOR scale;
    MATRIX *m;

    m = (MATRIX *)((u8 *)arg0 + 0x18); /* PS1-layout: the matrix over f18..f34 */
    PS1_FN(StgFnU8, D_8011068C[arg0->f08])((u8 *)arg0);
    rot.vx = 0;
    rot.vy = 0x400;
    rot.vz = 0;
    RotMatrixYXZ(&rot, m);
    scale.vx = 0x1000;
    scale.vy = arg0->f2C;
    scale.vz = 0x1000;
    ScaleMatrix(m, &scale);
}

/* Stg_obj_init_child: first-mode handler of a stage record (obj), reached through the overlay's handler table. Sets the words +0x18, +0x20 and +0x28 to 0x1000 and
 * +0x1C, +0x24, +0x30 and +0x34 to 0, and sets the word +0x2C to 0 and, later in the function, to 0x1000 through a saved pointer (the original
 * stores through a pointer); ORs 6 into the flags byte f00, calls func_8002F9C4(obj, &f03) in stage 0xE (Game_stage[0]) and with &f0C in any other
 * stage, sets f40 = 0x2E808080, mode 1, sub-mode 0 and state 0, makes a child record with func_80031734 (which clears some of its header fields and sets its byte +6 to 3)
 * and, if there is one, initialises it: f00 = 1, type f02 = 0x16, the bytes f03, f0C..f0F, the mode and sub-mode and the state set to 0 and the position f38 set to a point the stage chooses
 * ((0x4FE, -0x256, 0xB00) in stage 0xE, (-0x100, -0xDC, 0x300) otherwise); no other field of the child is written here. The child's address is stored at obj +0x48, then
 * the overlay's next setup routine is called with obj. What the child is for is not known. */
void Stg_obj_init_child(u8 *obj_raw) {
    StgRec *obj = (StgRec *)obj_raw;
    u32 *word_2c = &obj->f2C; /* the second store to +0x2C goes through this pointer, taken once at the top as in the original */
    StgRec *child;

    *(u32 *)((u8 *)obj + 0x18) /* PS1-layout */ = 0x1000;
    obj->f1C = 0;
    obj->f20 = 0x1000;
    obj->f24 = 0;
    obj->f28 = 0x1000;
    obj->f2C = 0;
    obj->f30 = 0;
    obj->f34 = 0;
    obj->f00 |= 6;
    if (Game_stage[0] == 0xE) { /* codegen: one call per arm keeps a0 untouched in the first arm, as the original does */
        func_8002F9C4((u8 *)obj, &obj->f03);
    } else {
        func_8002F9C4((u8 *)obj, &obj->f0C);
    }
    obj->f40 = 0x2E808080;
    obj->f08 = 1;
    obj->f09 = 0;
    obj->state = 0;
    *word_2c = 0x1000;
    child = (StgRec *)func_80031734();
    if (child != NULL) {
        child->f00 = 1;
        child->f02 = 0x16;
        child->f03 = 0;
        child->f0C = 0;
        child->f0D = 0;
        child->f0E = 0;
        child->f0F = 0;
        child->f08 = 0;
        child->f09 = 0;
        child->state = 0;
        if (Game_stage[0] == 0xE) {
            child->f38.x = 0x4FE;
            child->f38.y = -0x256;
            child->f38.z = 0xB00;
        } else {
            child->f38.x = -0x100;
            child->f38.y = -0xDC;
            child->f38.z = 0x300;
        }
        *(u32 *)((u8 *)obj + 0x48) /* PS1-layout */ = PS1_A(child);
    }
    func_8010B9D0((u8 *)obj);
}

void func_8010B9D0(u8 *h) {
    StgRec *arg0 = (StgRec *)h; /* table handler type */
    StgPos sp28;
    u32 flag;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    u32 *timer = &arg0->f2C; /* codegen: the pointer kept in a saved register, as the original does */

    sp28 = arg0->f38;
    sp28.y -= 0x96;
    func_800341BC((u8 *)&sp28, 0x96, 0, 0x8000, arg0->f01, (u8 *)arg0 + 0x30 /* PS1-layout */, 0x04000001, 0, 0x80);
    if (arg0->state == 0) {
        flag = 0x605;
        if (Game_stage[0] == 0xE) {
            flag = 0x608;
        }
        if (func_8001DA58(flag) != 0) {
            func_80053A30();
            func_80053A08(0, 9);
            arg0->state = 1;
            D_800B526D |= 0x40;
        }
    }
    flag = 0x608;
    if (Game_stage[0] == 0xE) {
        flag = 0x60B;
    }
    if (arg0->state == 1 && (s32)D_80098A58 >= 0) {
        if (func_8001DA58(flag) != 0) {
            if ((u8)D_80098A58 == 0) {
                if (arg0->f0B == 0) {
                    func_8001A050(0x17A, &arg0->f38);
                    arg0->f0B++;
                }
                if (*timer != 0) {
                    *timer -= 0x40;
                    return;
                }
                arg0->f08 = 2;
                pl->fBD &= 0xBF;
                if (Game_stage[0] == 0xE) { /* codegen: one call per arm keeps the second store of 2 from sharing the constant, as the original does */
                    func_8001DA8C(0x1E);
                } else {
                    func_8001DA8C(0x27);
                }
                PS1_P(StgRec, *(u32 *)((u8 *)arg0 + 0x48))->f08 = 2; /* PS1-layout: the word at 0x48 is an object address */
                func_80017C30(8);
                return;
            }
            pl->fBD &= 0xBF;
            arg0->state = 0;
            if (Game_stage[0] == 0xE) {
                func_8001DCD0(0x608);
            } else if (Game_stage[0] == 0x14) {
                func_8001DCD0(0x605);
            }
        } else { /* codegen: this arm repeats the one above, as the original does */
            pl->fBD &= 0xBF;
            arg0->state = 0;
            if (Game_stage[0] == 0xE) {
                func_8001DCD0(0x608);
            } else if (Game_stage[0] == 0x14) {
                func_8001DCD0(0x605);
            }
        }
    }
}

void func_8010BC44(u8 *arg0) {
    func_80031A4C(arg0);
}

void func_8010BC64(StgFx *arg0) {
    PS1_FN(StgFxFn, D_801106A0[arg0->f3])(arg0);
}

void func_8010BCA0(StgRec *arg0) {
    PS1_FN(StgFn, D_801106B0[arg0->f08])(arg0);
}

void func_8010BD90(StgRec *arg0);

void func_8010BCDC(StgRec *arg0) {
    u32 kind;

    /* matching form: the matrix at 0x18 is set through words, as in the sibling initialisers */
    *(u32 *)((u8 *)arg0 + 0x18) /* PS1-layout */ = 0x1000;
    arg0->f1C = 0;
    arg0->f20 = 0x1000;
    arg0->f24 = 0;
    arg0->f28 = 0x1000;
    arg0->f2C = 0;
    arg0->f30 = 0;
    arg0->f34 = 0;
    /* matching form: the halfword clears repeat part of the word clears above */
    *(s16 *)((u8 *)arg0 + 0x2C) = 0; /* PS1-layout */
    *(s16 *)((u8 *)arg0 + 0x2E) = 0; /* PS1-layout */
    *(s16 *)((u8 *)arg0 + 0x30) = 0; /* PS1-layout */
    arg0->f00 |= 6;
    func_8002F9C4((u8 *)arg0, NULL);
    kind = arg0->f05;
    arg0->f08 = 1;
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0B = 0;
    arg0->f40 = 0x2C808080;
    /* matching form: the halfword at +0x34 is stored in each arm; the original's single store merges them */
    if (kind == 0) {
        *(s16 *)((u8 *)arg0 + 0x34) = 0x605; /* PS1-layout */
    } else if (kind == 1) {
        *(s16 *)((u8 *)arg0 + 0x34) = 0x606; /* PS1-layout */
    } else {
        *(s16 *)((u8 *)arg0 + 0x34) = 0x604; /* PS1-layout */
    }
    func_8010BD90(arg0);
}

void func_8010BD90(StgRec *arg0) {
    s32 scale[3];
    u8 *m;

    PS1_FN(StgFn, D_801106BC[arg0->f09])(arg0);
    m = (u8 *)arg0 + 0x18; /* PS1-layout: the sub-record at +0x18 */
    RotMatrixYXZ((SVECTOR *)((u8 *)arg0 + 0x2C), (MATRIX *)m); /* PS1-layout: an SVECTOR over f2C and f30 */
    scale[0] = 0x200;
    scale[1] = 0x200;
    scale[2] = 0x200;
    ScaleMatrix((MATRIX *)m, (VECTOR *)scale);
}

void func_8010BE04(u8 *arg0) {
    func_80031A4C(arg0);
}

void func_8010BE24(StgRec *arg0) {
    if (func_8001DA58(*(u16 *)((u8 *)arg0 + 0x34) /* PS1-layout */) == 0) {
        if (arg0->state != 0) {
            if (arg0->f0B == 0) {
                arg0->f40 = 0x2C808080;
                arg0->state = 0;
                arg0->f0B = 0x80;
            } else {
                arg0->f0B = arg0->f0B - 1;
            }
        } else if (arg0->f0B == 0) {
            /* matching form: f05 is re-read in each test (the original reloads it); caching it in a local changes 17 lines */
            if (arg0->f05 == 0) {
                arg0->f40 = 0x2C108010;
            } else if (arg0->f05 == 1) {
                arg0->f40 = 0x2C108080;
            } else {
                arg0->f40 = 0x2C101080;
            }
            arg0->state = 1;
            arg0->f0B = 2;
        } else {
            arg0->f0B = arg0->f0B - 1;
        }
    } else {
        arg0->f09 = 1;
        if (arg0->f05 == 0) {
            arg0->f40 = 0x2C108010;
        } else if (arg0->f05 == 1) {
            arg0->f40 = 0x2C108080;
        } else {
            arg0->f40 = 0x2C101080;
        }
    }
}

void func_8010BF34(StgRec *arg0) {
    if (func_8001DA58(*(u16 *)&arg0->f34) == 0) {
        arg0->f09 = 0;
        arg0->state = 0;
        arg0->f0B = 0;
    }
}

void func_8010BF78(StgRec *arg0) {
    PS1_FN(StgFn, D_801106C4[arg0->f08])(arg0);
}

u8 *Model_table_entry(u32, u32);
void Model_table_entry_set(u32 model, u32 idx, u8 *colour);
extern s32 D_80110698;
extern StgPos D_80110CF4[4][16];
extern u16 D_80110F42[][25];

void func_8010BFB4(StgRec *arg0) {
    StgPos col; /* matching form: the original copies the table row to the stack and hands that copy over (8 bytes, lwl/lwr) */
    u32 i;
    u16 *vtx;
    u8 *model;

    arg0->f30 = 0x400;
    arg0->f34 = 0;
    arg0->f00 |= 6;
    func_8002F9C4((u8 *)arg0, (u8 *)arg0 + 3); /* PS1-layout */
    arg0->f40 = 0x02808080;
    if (func_8001DA58(0x62D) != 0) {
        for (i = 0; i < 0x10; i++) {
            col = D_80110CF4[arg0->f03][i];
            Model_table_entry_set(*(u32 *)&arg0->pos, i | 0x10000, (u8 *)&col);
        }
    }
    if (arg0->f03 == 3) {
        func_8001DA8C(0x62D);
    }
    for (i = 0; i < 0x10; i++) {
        D_80110CF4[arg0->f03][i] = *(StgPos *)Model_table_entry(*(u32 *)&arg0->pos, i | 0x10000);
    }
    model = PS1_P(u8, *(u32 *)&arg0->pos);
    model = PS1_P(u8, *(u32 *)(model + 0x70) /* PS1-layout */);
    vtx = PS1_P(u16, *(u32 *)(model + 0x24) /* PS1-layout */);
    for (i = 0; i < 0x19; i++) {
        D_80110F42[arg0->f03][i] = vtx[1];
        vtx += 4;
    }
    arg0->state = (arg0->f03 - 1) * 0x10;
    *(s32 *)((u8 *)arg0 + 0x44) /* PS1-layout */ = func_80048C60((s16 *)&arg0->f38);
    *(s32 *)((u8 *)arg0 + 0xC) /* PS1-layout */ = ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[*(s32 *)((u8 *)arg0 + 0x44) /* PS1-layout */].node;
    arg0->f2C = func_8003AC24(D_80110698);
    arg0->f08 = 1;
    arg0->f09 = 0;
    arg0->f0B = 0;
}

extern u8 D_80110D74[3][16][8];
extern StgPos D_80110EF4[16];

void func_8010C1C0(StgRec *arg0) {
    SVECTOR sp10;
    union {
        StgPos p;
        u8 b[8];
    } col; /* eight bytes handed to Model_table_entry_set, written one byte at a time */
    s16 done; /* matching form: a narrow flag keeps the test on the register that holds it (a s32 drops the original's extra move) */
    u32 i;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 t;
    s32 off;
    u8 *model;
    u16 *vtx;

    if (arg0->f03 == 1) {
        if (func_8001DA58(0x604) != 0) {
            done = 1;
            arg0->f0B = 0;
        } else {
            arg0->f0B++;
            done = 0;
            if (arg0->f0B == 0x18) {
                func_8001A050(0x11D, &arg0->f38);
                arg0->f0B = 0;
            }
        }
    } else if (arg0->f03 == 2) { /* the three arms repeat the same flag test and timer step, one per arm as in the original */
        if ((func_8001DA58(0x604) == 0 || func_8001DA58(0x605) == 0 || func_8001DA58(0x606) == 0) && arg0->f34 != 0) {
            sp10.vx = -0x2100;
            sp10.vy = -0xC81;
            sp10.vz = 0x1500;
            func_8003AC9C(func_80048D08(0, (s16 *)&sp10), 0x71202);
            arg0->f34 = 0;
        }
        if (func_8001DA58(0x606) != 0) {
            done = 1;
            arg0->f0B = 0;
        } else {
            arg0->f0B++;
            done = 0;
            if (arg0->f0B == 0x18) {
                func_8001A050(0x11B, &arg0->f38);
                arg0->f0B = 0;
            }
        }
    } else {
        if (func_8001DA58(0x605) != 0) {
            done = 1;
            arg0->f0B = 0;
        } else {
            arg0->f0B++;
            done = 0;
            if (arg0->f0B == 0x18) {
                func_8001A050(0x11A, &arg0->f38);
                arg0->f0B = 0;
            }
        }
    }
    if (done == 0) {
        arg0->f40 = 0x02808080;
        arg0->state = arg0->state + 2;
        if (arg0->state >= 0x40) {
            arg0->state = 0;
        }
        off = arg0->state;
        for (i = 0; i < 0x10; i++) {
            col.p = D_80110EF4[i]; /* matching form: the whole 8-byte copy, every byte of it overwritten below */
            col.b[0] = D_80110D74[arg0->f03 - 1][i][0] + off;
            col.b[2] = D_80110D74[arg0->f03 - 1][i][2] + off;
            col.b[4] = D_80110D74[arg0->f03 - 1][i][4] + off;
            col.b[6] = D_80110D74[arg0->f03 - 1][i][6] + off;
            col.b[1] = D_80110D74[arg0->f03 - 1][i][1] - (arg0->f03 - 1) * 0x10;
            col.b[3] = D_80110D74[arg0->f03 - 1][i][3] - (arg0->f03 - 1) * 0x10;
            col.b[5] = D_80110D74[arg0->f03 - 1][i][5] - (arg0->f03 - 1) * 0x10;
            col.b[7] = D_80110D74[arg0->f03 - 1][i][7] - (arg0->f03 - 1) * 0x10;
            /* the model word is read again here and below: cached in a local, 84 differing lines, size 1236 -> 1264 B (formlint) */
            Model_table_entry_set(*(u32 *)&arg0->pos, i | 0x10000, col.b);
        }
        model = PS1_P(u8, *(u32 *)&arg0->pos);
        model = PS1_P(u8, *(u32 *)(model + 0x70) /* PS1-layout */);
        vtx = PS1_P(u16, *(u32 *)(model + 0x24) /* PS1-layout */);
        for (i = 0; i < 0x19; i++) {
            vtx[1] = D_80110F42[arg0->f03][i] - ((rand() & 7) - 4);
            vtx += 4;
        }
    } else {
        t = arg0->f03; /* matching form: the type is kept in a register and compared again after the calls */
        arg0->f40 = 0x02000000;
        if (t == 2 && func_8001DA58(0x604) != 0 && func_8001DA58(0x605) != 0 && func_8001DA58(0x606) != 0 && arg0->f03 == t && arg0->f34 == 0) {
            arg0->f34 = 1;
            sp10.vx = -0x2100;
            sp10.vy = -0xC81;
            sp10.vz = 0x1500;
            func_8003AC9C(func_80048D08(0, (s16 *)&sp10), 0x70202);
        }
    }
    if (pl->pos.x >= -0x211F) {
        sp10.vx = 0;
        sp10.vy = 0x800;
    } else {
        sp10.vx = 0;
        sp10.vy = 0;
    }
    sp10.vz = 0;
    RotMatrixYXZ(&sp10, (MATRIX *)((u8 *)arg0 + 0x18) /* PS1-layout */);
}

void func_8010C694(u8 *arg0) {
    func_80031A4C(arg0);
}

void func_8010C6B4(ObjHdr *h) {
    u8 var_s1; /* narrow counter: the original masks it with 0xFF */
    s32 var_s6;
    u32 var_a0;
    u32 var_s2;
    u32 var_s3;
    u32 *temp_s4;
    u32 var_s5;
    u32 var_a0_2;

    var_s6 = 0;
    var_s1 = 0;
    temp_s4 = (u32 *)((u8 *)h + 0x2C); /* PS1-layout: f2C, f30, f34 read through one base pointer */
    if (Game_stage[0] == 0xE) {
        var_a0 = 0x1E;
        var_s2 = 0x609;
        var_s3 = 0x60A;
        var_s5 = 0x60B;
        ((StgRec *)h)->f2C = 0x52E;
        ((StgRec *)h)->f30 = 0x52F;
        ((StgRec *)h)->f34 = 0x530; /* stored in each arm: one shared store after the chain takes another register */
    } else {
        var_a0 = 0x44;
        if (Game_stage[0] == 0x14) {
            var_a0 = 0x27;
            var_s2 = 0x606;
            var_s3 = 0x607;
            var_s5 = 0x608;
            ((StgRec *)h)->f2C = 0x531;
            ((StgRec *)h)->f30 = 0x532;
            ((StgRec *)h)->f34 = 0x533;
        } else {
            var_s2 = 0x63E;
            var_s3 = 0x63F;
            var_s5 = 0x640;
            ((StgRec *)h)->f2C = 0x534;
            ((StgRec *)h)->f30 = 0x535;
            ((StgRec *)h)->f34 = 0x536;
        }
    }
    if (func_8001DA58(var_a0) == 0) {
        if (func_8001DA58(temp_s4[0]) != 0) {
            var_s1 += 1;
        }
        if (func_8001DA58(temp_s4[1]) != 0) {
            var_s1 += 1;
        }
        if (func_8001DA58(temp_s4[2]) != 0) {
            var_s1 += 1;
        }
        if (var_s1 == 1) {
            func_8001DA8C(var_s2);
            if (Game_stage[0] == 0x13) {
                if ((func_8001DA58(0x4BU) == 0) && !(D_80098A58 & 0x800000)) {
                    func_8001DA8C(0x4BU);
                    func_80053A08(4, 0xE);
                    ((StgRec *)h)->f08 = ((StgRec *)h)->f08 + 1;
                }
            }
        } else if (var_s1 == 2) {
            func_8001DA8C(var_s2);
            var_a0_2 = var_s3;
            goto call_last; /* case 2 joins the last call of case 3 */
        } else if (var_s1 == 3) {
            func_8001DA8C(var_s2);
            func_8001DA8C(var_s3);
            var_a0_2 = var_s5;
call_last:
            func_8001DA8C(var_a0_2);
        }
        if (Game_stage[0] == 0xE) {
            var_s6 = D_801107D4[D_800C1B61[0]];
        } else if (Game_stage[0] == 0x14) {
            var_s6 = D_801107E0[D_800C1B61[0]];
        }
        if (Game_stage[0] == 0xE) {
            func_8010C968((StgRec *)h, var_s6);
            func_80031A4C((u8 *)h);
        } else if (Game_stage[0] == 0x14) {
            if (((StgRec *)h)->f09 == 0) {
                func_8010CC24((StgRec *)h, var_s6);
                ((StgRec *)h)->f09 = 1U;
            }
        }
    } else {
        func_80031A4C((u8 *)h);
    }
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text_80109094", func_8010C968);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text_80109094", func_8010CC24);

void func_8010D448(void);
extern u32 D_80110B24[];

/* Per-frame step of a stage object with a state table D_80110B24 (indexed by the byte at +0x08); the twin of st14 func_801044F8. When the byte at +0x03
 * is 0xFF it calls func_8010D448 and func_80031A4C(obj) and returns. Otherwise it runs the state handler and, unless scene flag 0x7B0 is set, sets the
 * colour word at +0x40: it projects three points (the player's D_800B51C4, an edge point at (-0x200, 0, 0) turned by the angle at +0x0C and moved by
 * the position at +0x38, and that position itself) and stores 0x2404040 when the player's projection lies "behind" the other two, else 0x808080. */
void func_8010CE08(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    SVECTOR scr_a, scr_b, scr_c, edge;
    VECTOR edge_off, view_a, view_b, view_c;
    MATRIX rot;
    s32 scr_b_x;
    s32 scr_a_x;
    s32 view_c_x;
    s32 view_b_x;
    s32 num;
    s32 den;

    if (obj->f03 == 0xFF) {
        func_8010D448();
        func_80031A4C((u8 *)obj);
        return;
    }
    PS1_FN(StgFn, D_80110B24[obj->f08])(obj);
    if (func_8001DA58(0x7B0) == 0) {
        edge.vx = -0x200;
        edge.vy = 0;
        edge.vz = 0;
        ((s32 *)&rot)[0] = 0x1000;
        ((s32 *)&rot)[1] = 0;
        ((s32 *)&rot)[2] = 0x1000;
        ((s32 *)&rot)[3] = 0;
        ((s32 *)&rot)[4] = 0x1000;
        RotMatrixY(obj->f0C * 0x400 + 0x800, &rot);
        ApplyMatrix(&rot, &edge, &edge_off);
        edge_off.vx += obj->f38.x;
        edge.vx = edge_off.vx;
        edge_off.vy += obj->f38.y;
        edge.vy = edge_off.vy;
        edge_off.vz += obj->f38.z;
        edge.vz = edge_off.vz;
        gte_ctc2_rt(MEMMAP_PTR(SCRATCHPAD(0x08)));
        gte_ctc2_tr(MEMMAP_PTR(SCRATCHPAD(0x08)));
        gte_lwc2(0, D_800B51C4, 0);
        gte_lwc2(1, D_800B51C4, 4);
        gte_ld_wait();
        gte_mvmva(1, 0, 0, 0, 0);
        gte_swc2(25, &view_a, 0);
        gte_swc2(26, &view_a, 4);
        gte_swc2(27, &view_a, 8);
        gte_ld_wait();
        gte_rtps();
        gte_swc2(14, &scr_a, 0);
        gte_lwc2(0, &edge, 0);
        gte_lwc2(1, &edge, 4);
        gte_ld_wait();
        gte_mvmva(1, 0, 0, 0, 0);
        gte_swc2(25, &view_b, 0);
        gte_swc2(26, &view_b, 4);
        gte_swc2(27, &view_b, 8);
        gte_ld_wait();
        gte_rtps();
        gte_swc2(14, &scr_b, 0);
        gte_lwc2(0, &obj->f38, 0);
        gte_lwc2(1, &obj->f38, 4);
        gte_ld_wait();
        gte_mvmva(1, 0, 0, 0, 0);
        gte_swc2(25, &view_c, 0);
        gte_swc2(26, &view_c, 4);
        gte_swc2(27, &view_c, 8);
        gte_ld_wait();
        gte_rtps();
        gte_swc2(14, &scr_c, 0);
        view_c_x = view_c.vx;
        view_b_x = view_b.vx;
        if (view_c_x != view_b_x) {
            /* matching form: view_b.vz is read twice, not cached; caching it in a local changes 2 listing lines */
            num = (s32)(((u32)view_c.vz - (u32)view_b.vz) * ((u32)view_a.vx - (u32)view_b_x));
            den = (s32)((u32)view_c_x - (u32)view_b_x);

            if ((s32)((u32)(num / den) + (u32)view_b.vz) < view_a.vz) {
                scr_a_x = scr_a.vx;
                scr_b_x = scr_b.vx;
                /* matching form: scr_c.vx is read twice, not cached; caching it in a local changes 12 listing lines (756 -> 748 B) */
                if ((scr_a_x < scr_b_x && scr_c.vx < scr_a_x) || (scr_b_x < scr_a_x && scr_a_x < scr_c.vx)) {
                    obj->f40 = 0x2404040;
                    return;
                }
            }
        }
    }
    obj->f40 = 0x808080;
}

void func_8010D0FC(StgRec *arg0) {
    arg0->f00 |= 2;
    arg0->f08++;
}

void func_8010D118(StgRec *arg0) {
    s32 pad[14]; /* unused: the original frame is larger than the locals need */

    if ((func_8001DA58(0x7B1U) != 0) && (*(u32 *)((u8 *)arg0 + 0x44) == func_80048C60((s16 *)&((PL_WORK *)D_800B51B0)->pos))) { /* PS1-layout: word over f44/f46 */
        arg0->f08 = 2;
        arg0->f0B = 0x10;
        func_8001DA8C(0x7B2U);
        func_8001A050(0x105, &arg0->f38);
    }
}

void func_8010D18C(StgRec *door) {
    /* PS1-layout: the matrix words at 0x18..0x28 and the words at 0x30 and 0x44 of the record */
    s32 *record_words = (s32 *)door;

    record_words[6] = 0x1000; /* matching: word-wise matrix initialization in this store order (typed matrix component stores, including the alignment halfword, change ten listing lines and add twenty bytes) */
    record_words[8] = 0x1000;
    record_words[10] = 0x1000;
    record_words[7] = 0;
    record_words[9] = 0;
    *(s16 *)&record_words[6] = (u32)door->f0B << 8;
    RotMatrixY((s32)((u32)(s32)door->f0C << 10), (MATRIX *)&record_words[6]);
    door->f0B -= 1;
    if (door->f0B == 0) {
        door->f08 += 1;
        door->f00 &= 0xFD;
        func_8001A008(0x185, 0, 0);
        func_8001DCD0(0x7B2);
        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[record_words[17]].node = record_words[12];
    }
}

void func_8010D250(StgRec *r) {
    if (func_8001DA58(0x7B0U) != 0) {
        if (func_8001DA58(0x7B1U) == 0) {
            u8 n;
            s32 rot;

            r->f0B = 0x10;
            *(s32 *)((u8 *)r + 0x18) /* PS1-layout */ = 0x1000;
            r->f20 = 0x1000;
            r->f28 = 0x1000;
            n = (u8)(r->f08 + 1);
            rot = r->f0C;
            r->f1C = 0;
            r->f24 = 0;
            *(s16 *)((u8 *)r + 0x18) /* PS1-layout */ = 0;
            r->f08 = n;
            RotMatrixY((s32)((u32)rot << 10), (MATRIX *)((u8 *)r + 0x18) /* PS1-layout */);
            r->f00 = (u8)(r->f00 | 2);
            func_8001DA8C(0x7B2U);
            func_8001A050(0x106, &r->f38);
        }
    } else if (*(s32 *)((u8 *)r + 0x44) /* PS1-layout */ != func_80048C60(D_800B51C4)) {
        u8 n;
        s32 rot;

        r->f0B = 0x10;
        *(s32 *)((u8 *)r + 0x18) /* PS1-layout */ = 0x1000;
        r->f20 = 0x1000;
        r->f28 = 0x1000;
        n = (u8)(r->f08 + 1);
        rot = r->f0C;
        r->f1C = 0;
        r->f24 = 0;
        *(s16 *)((u8 *)r + 0x18) /* PS1-layout */ = 0;
        r->f08 = n;
        RotMatrixY((s32)((u32)rot << 10), (MATRIX *)((u8 *)r + 0x18) /* PS1-layout */);
        r->f00 = (u8)(r->f00 | 2);
        func_8001DA8C(0x7B2U);
        func_8001A050(0x106, &r->f38);
        func_8001DCD0(0x7B1U);
    }
}

void func_8010D37C(StgRec *arg0) {
    arg0->f0B = arg0->f0B - 1;
    if (arg0->f0B == 0) {
        arg0->f08++;
        func_8001A008(0x186, 0, 0);
        func_8001DCD0(0x7B2U);
    }
    /* word stores into the matrix at +0x18 (diagonal 0x1000), then the first halfword rewritten: kept as the original does */
    *(u32 *)((u8 *)arg0 + 0x18) = 0x1000; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x20) = 0x1000; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x28) = 0x1000; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x1C) = 0; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x24) = 0; /* PS1-layout */
    *(s16 *)((u8 *)arg0 + 0x18) = (u32)(0x10 - arg0->f0B) << 8; /* PS1-layout */
    RotMatrixY((u32)(s32)arg0->f0C << 0xA, (MATRIX *)((u8 *)arg0 + 0x18) /* PS1-layout */);
}

void func_8010D41C(StgRec *door) {
    /* PS1-layout: the words at 0x2C and 0x44 of the record */
    s32 *record_words = (s32 *)door;

    ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[record_words[17]].node = record_words[11];
    door->f08 = 0;
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text_80109094", func_8010D448);

void func_8010D7EC(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    u32 temp_v1;
    u8 *temp_v0;

    PS1_FN(StgFn, D_80110BF0[arg0->f08])(arg0);
    if (arg0->f03 != 0) {
        temp_v0 = func_8002D464();
        *(s32 *)(temp_v0 + 4) = *(s32 *)((u8 *)arg0 + 0x18); /* PS1-layout: a word inside pos */
        *(s32 *)(temp_v0 + 8) = arg0->f1C; /* PS1-layout: +0x8 of the u8 * that func_8002D464 returns: no record type */
        *(s32 *)(temp_v0 + 0x10) = (s32)arg0->f20; /* PS1-layout: +0x10 of the u8 * that func_8002D464 returns: no record type */
        *(s32 *)(temp_v0 + 0xC) = (s32)arg0->f34; /* PS1-layout: +0xC of the u8 * that func_8002D464 returns: no record type */
        *(s32 *)(temp_v0 + 0x14) = ((StgMove *)arg0)->fix2.y; /* PS1-layout: +0x14 of the u8 * that func_8002D464 returns: no record type */
        temp_v1 = (u32)((StgMove *)arg0)->fix2.z;
        *(s32 *)(temp_v0 + 0x1C) = (s32)(temp_v1 & 0xFFFF); /* PS1-layout: +0x1C of the u8 * that func_8002D464 returns: no record type */
        *(u32 *)(temp_v0 + 0x24) = temp_v1 >> 0x10; /* PS1-layout: +0x24 of the u8 * that func_8002D464 returns: no record type */
        *(s32 *)(temp_v0 + 0x18) = *(u16 *)((u8 *)arg0 + 0x24); /* PS1-layout: f24 as u16 */
    }
}

void func_8010D8AC(StgRec *r) {
    if (r->f03 == 0) {
        r->f00 |= 2;
    }
    *(u16 *)&r->f30 = 0x10;
    r->f08++;
}

void func_8010D8E4(StgRec *r) {
    u8 *b = (u8 *)r; /* PS1-layout: the mover block of the record, offsets from 0x1C */
    u16 temp_v0;

    *(u16 *)(b + 0x1C) = (u16)(*(u16 *)(b + 0x1C) + *(u16 *)(b + 0x28)); /* PS1-layout: record +0x1C: the halfword at the start of f1C; record +0x28: the halfword at the start of f28 */
    temp_v0 = (u16)(*(u16 *)(b + 0x2A) + *(u16 *)(b + 0x2E)); /* PS1-layout: record +0x2A: a halfword inside f28; record +0x2E: a halfword inside f2C */
    *(u16 *)(b + 0x2A) = temp_v0; /* PS1-layout: record +0x2A: a halfword inside f28 */
    *(u16 *)(b + 0x1E) = (u16)(*(u16 *)(b + 0x1E) + temp_v0); /* PS1-layout: record +0x1E: a halfword inside f1C */
    *(u16 *)(b + 0x20) = (u16)(*(u16 *)(b + 0x20) + *(u16 *)(b + 0x2C)); /* PS1-layout: record +0x20: the halfword at the start of f20; record +0x2C: the halfword at the start of f2C */
    if ((s16)*(u16 *)(b + 0x2A) >= 0) { /* PS1-layout: record +0x2A: a halfword inside f28 */
        r->f08 = (u8)(r->f08 + 1);
    }
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text_80109094", func_8010D944);

void func_8010D9D8(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    func_80031988(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text_80109094", func_8010D9F8);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text_80109094", func_8010DC00);

void func_8010DE08(StgRec *arg0) {
    PS1_FN(StgFn, D_80110C10[arg0->f08])(arg0);
}

typedef struct St0eSparkInit {
    u8 f0;
    u8 pad1;
    u16 f2;
    u16 f4;
    u16 pad6;
} St0eSparkInit;
PS1_LAYOUT(St0eSparkInit, 8);

/* one spark of the record's table at 0x28 (stride 8) */
typedef struct St0eSpark {
    u8 f0;
    u8 f1;
    u8 f2;
    u8 f3;
    u8 f4;
    u8 pad5;
    u16 f6;
} St0eSpark;
PS1_LAYOUT(St0eSpark, 8);

extern St0eSparkInit D_80110C00[];

void func_8010DE44(StgRec *arg0) {
    u8 i; /* narrow loop index: u32/s32 changes 22 lines and shrinks 272 -> 256 B (formlint) */
    St0eSpark *sp;
    St0eSpark *tab;

    tab = (St0eSpark *)((u8 *)arg0 + 0x28) /* PS1-layout */;
    i = 0;
    arg0->f08 = 1;
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0B = 0;
    arg0->f0D = 0;
    arg0->f0E = 0;
    arg0->f0F = 0;
    do {
        tab[i].f0 = rand() & 0x1F; /* the record address is formed after the first rand: the original order */
        sp = tab + i;
        sp->f1 = rand() & 0xF;
        sp->f2 = (rand() & 0x3F) + 1;
        sp->f3 = D_80110C00[arg0->f03].f0 + (rand() & 0x1F);
        sp->f4 = D_80110C00[arg0->f03].f2;
        i++;
        sp->f6 = D_80110C00[arg0->f03].f4 + (rand() & 0x3F);
    } while (i < 4);
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text_80109094", func_8010DF54);

void func_8010E2B4(u8 *arg0) {
    func_80031988(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text_80109094", func_8010E2D4);

void func_8010E3CC(StgRec *arg0) {
    PS1_FN(StgFn, D_80110C58[arg0->f08])(arg0);
}

void func_8010E408(StgRec *arg0) {
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0B = 0;
    arg0->f08++;
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text_80109094", func_8010E424);

void func_8010E7BC(StgRec *arg0) {
    PS1_FN(StgFn, D_80110C60[arg0->f08])(arg0);
}

void func_8010E7F8(StgRec *arg0) {
    if (*(s8 *)&D_800C1B62 != 3 || D_800C1C84 == 0x3F) {
        arg0->f08 = 2;
        return;
    }
    arg0->f08 = 1;
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0B = 0;
}

void func_8010E844(StgRec *arg0) {
    PS1_FN(StgFn, D_80110C6C[arg0->f09])(arg0);
}

void func_8010E880(u8 *arg0) {
    func_800319F4(arg0);
}

typedef s32 St0eCondFn(StgRec *);
extern u32 D_80110C78[];
extern u32 D_80110CA8[];

void func_8010E8A0(StgRec *arg0) {
    s8 i; /* narrow loop index: s32 changes 39 lines and shrinks 372 -> 356 B (formlint) */
    s32 k;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    i = 0; /* matching form: the original clears the index before the entry test; without it the function is 368 B, not 372 */
    if (D_800C1B62[0] != 3 || D_800C1C84 == 0x3F) {
        arg0->f08 = 2;
        return;
    }
    arg0->f0C = -1;
    arg0->pos.x = (s32)((u32)(u16)pl->pos.x << 0x10) >> 0x19;
    arg0->pos.z = (s32)((u32)(u16)pl->pos.z << 0x10) >> 0x19;
    for (i = 0; i < 6; i++) {
        if (func_8010ECB0(arg0, &D_80110C90[i * 4]) != 0) {
            arg0->f0C = i;
            break;
        }
    }
    k = arg0->f0C;
    if (k != -1 && !((D_800C1C84 >> k) & 1) && PS1_FN(St0eCondFn, D_80110C78[k])(arg0) != 0 && func_8001DA58(D_80110CA8[arg0->f0C]) == 0) {
        if ((3 >> arg0->f0C) & 1) {
            arg0->f09 = 1;
        } else {
            arg0->f09 = 2;
        }
        arg0->state = 0;
    }
}

void func_8010EA14(StgRec *arg0) {
    u8 temp_s1;

    temp_s1 = arg0->state;
    switch (temp_s1) {
    case 0:
        if (D_80098A58 & 0x08000000) {
            break;
        }
        arg0->pos.x = (s16) ((s32) ((u32) (u16) D_800B51C4[0] << 0x10) >> 0x19);
        arg0->pos.z = (s16) ((s32) ((u32) (u16) D_800B51C8[0] << 0x10) >> 0x19);
        if (func_8010ECB0(arg0, (arg0->f0C * 4) + D_80110C90) != 0) {
            arg0->state = (u8) (arg0->state + 1);
            break;
        }
        arg0->f09 = 0;
        arg0->state = 0;
        break;
    case 1:
        func_80053A08(0, D_80110CC0[arg0->f0C]);
        D_800B526D |= 0x40;
        {
            u16 *flags = &D_800C1C84;
            *flags |= (u32) temp_s1 << arg0->f0C;
        }
        arg0->state = (u8) (arg0->state + 1);
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            D_800B526D &= 0xBF;
            arg0->f09 = 0;
            arg0->state = 0;
        }
        break;
    }
}

void func_8010EB78(StgRec *arg0) {
    u8 temp_s1;

    temp_s1 = arg0->state;
    switch (temp_s1) {
    case 0:
        if (D_80098A58 & 0x800000) {
            break;
        }
        arg0->pos.x = (s16) ((s32) ((u32) (u16) D_800B51C4[0] << 0x10) >> 0x19);
        arg0->pos.z = (s16) ((s32) ((u32) (u16) D_800B51C8[0] << 0x10) >> 0x19);
        if (func_8010ECB0(arg0, (arg0->f0C * 4) + D_80110C90) != 0) {
            arg0->state = (u8) (arg0->state + 1);
            break;
        }
        arg0->f09 = 0;
        arg0->state = 0;
        break;
    case 1:
        func_80053A08(4, D_80110CC0[arg0->f0C]);
        {
            u16 *flags = &D_800C1C84;
            *flags |= (u32) temp_s1 << arg0->f0C;
        }
        arg0->state = (u8) (arg0->state + 1);
        break;
    case 2:
        if (!(D_80098A58 & 0x800000)) {
            arg0->f09 = 0;
            arg0->state = 0;
        }
        break;
    }
}

s32 func_8010ECB0(void *arg0, void *arg1) {
    /* PS1-layout: arg1 is a 4-byte entry of the box table D_80110C90 (x, z, width, height) */
    StgRec *r = (StgRec *)arg0;
    u8 *box = (u8 *)arg1;
    u16 dx = (s8)r->pos.x - (s8)box[0]; /* u16 locals: a wider local changes 13 lines and shrinks the function from 100 to 84 B (the (s8) of a load folds into lb) */
    u16 dz; /* u16 as dx: u32/s32 changes 10 lines, 100 -> 80 B */

    if (dx < box[2]) { /* PS1-layout */
        dz = (s8)r->pos.z - (s8)box[1]; /* PS1-layout */
        if (dz < box[3]) { /* PS1-layout */
            return 1;
        }
    }
    return 0;
}

s32 func_8010ED14(StgRec *arg0) {
    if (func_8001DA58(0x604U) != 0) {
        if (func_8001DA58(0x605U) != 0) {
            if (func_8001DA58(0x606U) != 0) {
                return 0;
            }
        }
    }
    return 1;
}

s32 func_8010ED60(StgRec *arg0) {
    return 1;
}

void func_8010ED68(ObjHdr *arg0) {
    s32 i = 0x1F;
    u8 *p;

    do {
        p = func_800317AC(i);
        if (p != NULL) {
            ((ObjHdr *)p)->flag = 1;
            ((ObjHdr *)p)->kind = 0;
            break;
        }
    } while (--i >= 0);
    func_800319F4((u8 *)arg0);
}
