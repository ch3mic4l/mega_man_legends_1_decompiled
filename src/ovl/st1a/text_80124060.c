#include "common.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "psyq/libgpu.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "stgspawn.h"
#include "actoranim.h"
#include "scene.h"
#include "psyq/libc.h"
#include "memmap.h"
#include "objhdr.h"
#include "stagedata.h"
#include "actorhelpers.h"
#include "playerpos.h"
#include "plwork.h"
#include "gte.h"
#include "stgqueue.h"
#include "ovl/stgspawnpass.h"
#include "ovl/st1a_decls.h"
#include "gamehelpers.h"
void func_80124158(StgRec *);
extern u32 D_801331B4[];
extern u8 D_8013975C[];
extern u8 D_8013975D;
extern s8 Game_stage[];

void func_80124060(StgRec *arg0) {
    arg0->f00 = 1;
    /* the bytes 0x1C and 0x1D of the record, inside f1C */
    *(s8 *)((u8 *)arg0 + 0x1D) = -1; /* PS1-layout */
    *(s8 *)((u8 *)arg0 + 0x1C) = -1; /* PS1-layout */
    /* the words +0x14 and +0x18 lie inside pos */
    *(u32 *)((u8 *)arg0 + 0x14) = PS1_P(u32, D_801331B4[Game_stage[0]])[D_800C1B61[0]]; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x18) = 0; /* PS1-layout */
    /* signed -1, kept in the register the two byte stores above use; the u8 form 0xFF loads a separate constant */
    *(s8 *)D_8013975C = -1;
    D_8013975D = 0xFF; /* a u8 0xFF: the original loads this constant separately from the -1 above */
    switch (Game_stage[0]) {
    case 0:
        func_8001DCD0(0x630);
        break;
    case 9: /* same call as case 14, kept as two arms so each ends in its own call (the original's table has distinct targets for the two) */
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
    func_80124158(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80124060", func_80124158);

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
void func_80124618(StgRec *arg0) {
    /* PS1-layout: the word +0x18 and the bytes 0x1C and 0x1D of the record */
    s32 i = 0;
    StgSpawnHdr *hdr = PS1_P(StgSpawnHdr, *(u32 *)((u8 *)arg0 + 0x18)); /* PS1-layout: a word inside pos */
    StgSpawnEnt *e = PS1_P(StgSpawnEnt, hdr->list);
    u8 *pair = D_8013975C;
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

void func_80124AB4(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    void *temp_s1;

    temp_s1 = (u8 *)arg0 + 0x48; /* PS1-layout: the halfword group at f48, wider than that one field */
    PS1_FN(StgFnArgs, D_80133234[arg0->f08])(arg0, D_800C4C48, temp_s1);
    func_80125438(arg0, temp_s1);
}

void func_80124B18(StgRec *arg0, void *arg1, void *arg2) {
    arg0->f00 |= 6;
    func_8002F9C4((u8 *)arg0, (u8 *)arg0 + 3); /* PS1-layout: the address of f03 passed to func_8002F9C4 as a byte pointer */
    arg0->f40 = 0x808080;
    ((u16 *)arg2)[0] = 0;
    ((u16 *)arg2)[1] = 0x1000;
    ((u16 *)arg2)[2] = 0;
    ((u16 *)arg2)[3] = D_80133264[arg0->f03];
    arg0->f09 = 0;
    arg0->f08 = arg0->f08 + 1;
}

void func_80124BA8(StgRec *h, void *arg1, void *arg2) {
    StgFx *arg0 = (StgFx *)h;
    PS1_FN(StgFxFnArgs, D_8013323C[arg0->f3])(arg0, arg1, arg2);
}

/* arg1->f09 and arg1->f10 are read afresh in each case on purpose: caching them in a local changes 4 and 17 lines (the function shrinks from 216 to 204 B). */
void func_80124BE4(StgFx *arg0, void *h1, void *arg2) {
    StgRec *arg1 = (StgRec *)h1;

    switch (arg0->f09) {
    case 0:
        if (arg1->f09 == 6) { /* f09 read afresh per case: a cached local changes 4 lines */
            if (arg1->f10 == 0x3C) { /* f10 likewise: a cached local changes 17 lines, 216 -> 204 B */
                goto advance;
            }
        }
        break;
    case 1:
        ((u16 *)arg2)[2] += 0xA;
        if ((s16)((u16 *)arg2)[2] == 0x500) {
            goto advance;
        }
        break;
    case 2:
        if (arg1->f09 == 0xD) { /* read afresh, see case 0 */
            if (arg1->f10 == 0x14) { /* read afresh, see case 0 */
                goto advance;
            }
        }
        break;
    case 3:
        ((u16 *)arg2)[2] -= 0xA;
        if ((s32)((u32)((u16 *)arg2)[2] << 0x10) == 0) {
        advance: /* shared tail: cases 0-2 jump into the last case's increment */
            arg0->f09++;
        }
        break;
    case 4:
        break;
    }
}

void func_80124CBC(StgFx *h, void *h1, void *h2) {
    StgRec *arg0 = (StgRec *)h;
    StgRec *arg1 = (StgRec *)h1;
    s16 *arg2 = (s16 *)h2;

    switch (arg0->f09) {
    case 0:
        /* arg1->f09 and arg1->f10 are read in place, not cached in locals: caching changes 4 and 17 differing lines and shrinks the function from 216 to 204 bytes */
        if (arg1->f09 == 6) {
            if (arg1->f10 == 0x3C) {
                arg0->f09 = arg0->f09 + 1;
            }
        }
        break;
    case 1:
        arg2[2] -= 0xA;
        if (arg2[2] == -0x500) {
            arg0->f09 = arg0->f09 + 1;
        }
        break;
    case 2:
        if (arg1->f09 == 0xD) {
            if (arg1->f10 == 0x14) {
                arg0->f09 = arg0->f09 + 1;
            }
        }
        break;
    case 3:
        arg2[2] += 0xA;
        if (arg2[2] == 0) {
            arg0->f09 = arg0->f09 + 1;
        }
        break;
    case 4:
        break;
    }
}

void func_801254E8(StgFx *arg0, StgRec *arg1);

void func_80124D94(StgFx *arg0, void *h1, void *arg2) {
    StgRec *arg1 = (StgRec *)h1;
    s32 s = arg0->f09; /* signed int, not u8: the original compares with slti, a u8 gives sltiu */

    if (s != 1) {
        if (s >= 2) {
            return;
        }
        if (s != 0) {
            return;
        }
        if (arg1->f09 == 3) {
            if ((u32)(arg1->f10 - 5) < 0x31U) {
                func_801254E8(arg0, arg1);
            }
            if (arg1->f10 == 0x3F) {
                arg0->f09 = arg0->f09 + 1;
            }
        }
    } else {
        ((u16 *)arg2)[3] += 0x10;
        if ((s16)((u16 *)arg2)[3] == 0x400) {
            arg0->f09 = arg0->f09 + 1;
        }
    }
}

void func_80124E50(StgFx *h, void *h1, void *h2) {
    StgRec *arg0 = (StgRec *)h;
    StgRec *arg1 = (StgRec *)h1;
    s16 *arg2 = (s16 *)h2;

    switch (arg0->f09) {
    case 0:
        if (arg1->f09 == 6) {
            if (arg1->f10 == 0xE) {
                func_801255CC(arg0);
                arg0->f09 = arg0->f09 + 1;
            }
        }
        break;
    case 1:
        arg2[1] -= 0x400;
        if (arg2[1] == 0x800) {
            arg0->f09 = arg0->f09 + 1;
        }
        break;
    case 2:
        if (arg1->f09 == 6) {
            if (arg1->f10 == 0x1E) {
                arg0->f09 = arg0->f09 + 1;
            }
        }
        break;
    case 3:
        arg2[1] -= 0x80;
        if (arg2[1] == 0) {
            arg0->f09 = arg0->f09 + 1;
        }
        break;
    case 4:
        break;
    }
}

void func_80124F4C(StgFx *h, void *h1, void *h2) {
    StgRec *arg0 = (StgRec *)h;
    StgRec *arg1 = (StgRec *)h1;
    s16 *arg2 = (s16 *)h2;

    switch (arg0->f09) {
    case 0:
        if (arg1->f09 == 6) {
            if (arg1->f10 == 0xA) {
                func_801255CC(arg0);
                arg0->f09 = arg0->f09 + 1;
            }
        }
        break;
    case 1:
        arg2[1] -= 0x400;
        if (arg2[1] == 0x800) {
            arg0->f09 = arg0->f09 + 1;
        }
        break;
    case 2:
        if (arg1->f09 == 6) {
            if (arg1->f10 == 0x1E) {
                arg0->f09 = arg0->f09 + 1;
            }
        }
        break;
    case 3:
        arg2[1] -= 0x80;
        if (arg2[1] == 0) {
            arg0->f09 = arg0->f09 + 1;
        }
        break;
    case 4:
        break;
    }
}

void func_80125048(StgFx *arg0, void *arg1, void *arg2) {
    StgRec *other = (StgRec *)arg1;
    u16 *v = (u16 *)arg2;
    s32 t;

    switch (arg0->f09) {
    case 0:
        if (other->f09 == 5 && other->f10 == 8) {
            func_801255CC((StgRec *)arg0);
            arg0->f09 += 1;
        }
        break;
    case 1:
        v[1] -= 0x400;
        if ((s16)v[1] == 0x800) {
            arg0->f09 += 1;
        }
        break;
    case 2:
        if (other->f09 == 6 && other->f10 == 0x1E) {
            arg0->f09 += 1;
        }
        break;
    case 3:
        t = v[1] - 0x80;
        v[1] = t;
        if (((u32)t << 16) == 0) {
            arg0->f09 += 1;
        }
        break;
    case 4:
        break;
    }
}

void func_80125144(StgFx *arg0, void *arg1, void *arg2) {
    StgRec *other = (StgRec *)arg1;
    u16 *v = (u16 *)arg2;
    s32 t;

    switch (arg0->f09) {
    case 0:
        if (other->f09 == 6 && other->f10 == 0xC) {
            func_801255CC((StgRec *)arg0);
            arg0->f09 += 1;
        }
        break;
    case 1:
        v[1] -= 0x400;
        if ((s16)v[1] == 0x800) {
            arg0->f09 += 1;
        }
        break;
    case 2:
        if (other->f09 == 6 && other->f10 == 0x1E) {
            arg0->f09 += 1;
        }
        break;
    case 3:
        t = v[1] - 0x80;
        v[1] = t;
        if (((u32)t << 16) == 0) {
            arg0->f09 += 1;
        }
        break;
    case 4:
        break;
    }
}

void func_80125240(StgFx *arg0, void *h1, void *h2) {
    StgRec *arg1 = (StgRec *)h1;
    s16 *arg2 = (s16 *)h2;

    switch (arg0->f09) {
    case 0:
        if ((arg1->f09 == 6) && (arg1->f10 == 8)) {
            func_801255CC((StgRec *)arg0);
            arg0->f09++;
        }
        break;
    case 1:
        arg2[1] -= 0x400;
        if (arg2[1] == 0x800) {
            arg0->f09++;
        }
        break;
    case 2:
        if ((arg1->f09 == 6) && (arg1->f10 == 0x1E)) {
            arg0->f09++;
        }
        break;
    case 3:
        arg2[1] -= 0x80;
        if (arg2[1] == 0) {
            arg0->f09++;
        }
        break;
    case 4:
        break;
    }
}

void func_8012533C(StgFx *arg0, void *h1, void *h2) {
    StgRec *arg1 = (StgRec *)h1;
    s16 *arg2 = (s16 *)h2;

    switch (arg0->f09) {
    case 0:
        if ((arg1->f09 == 4) && (arg1->f10 == 8)) {
            func_801255CC((StgRec *)arg0);
            arg0->f09++;
        }
        break;
    case 1:
        arg2[1] -= 0x400;
        if (arg2[1] == 0x800) {
            arg0->f09++;
        }
        break;
    case 2:
        if ((arg1->f09 == 6) && (arg1->f10 == 0x1E)) {
            arg0->f09++;
        }
        break;
    case 3:
        arg2[1] -= 0x80;
        if (arg2[1] == 0) {
            arg0->f09++;
        }
        break;
    case 4:
        break;
    }
}

void func_80125438(StgRec *arg0, s16 *arg1) {
    VECTOR sp10;
    MATRIX *temp_s0;

    *(s32 *)((u8 *)arg0 + 0x18) = 0x1000; /* PS1-layout */
    arg0->f1C = 0;
    arg0->f20 = 0x1000;
    arg0->f24 = 0;
    arg0->f28 = 0x1000;
    arg0->f2C = 0;
    arg0->f30 = 0;
    arg0->f34 = 0;
    if (arg0->f03 == 2) {
        sp10.vz = 0x11A0;
        sp10.vy = 0x11A0;
        sp10.vx = 0x11A0;
    } else {
        sp10.vz = 0x1000;
        sp10.vx = 0x1000;
        sp10.vy = arg1[1];
    }
    sp10.pad = 0;
    temp_s0 = (MATRIX *)((u8 *)arg0 + 0x18) /* PS1-layout */;
    ScaleMatrix(temp_s0, &sp10);
    RotMatrixY(arg1[2], temp_s0);
    RotMatrixZ(arg1[3], temp_s0);
}

u32 *func_8002D464(void);

void func_801254E8(StgFx *arg0, StgRec *arg1) {
    u32 *packet;
    u32 d = (arg1->f10 - 5) & 0xFF; /* mask kept: dropping it changes 4 lines and shrinks the function from 228 to 224 B (the original narrows to a byte) */
    StgPos *pos = &arg0->f38;

    packet = func_8002D464();
    /* the code word is stored in each arm: a shared temporary stored once after the if chain schedules differently */
    if (d < 0x10U) {
        packet[1] = (d * 8) | 0x2E000000;
    } else if (d >= 0x21U) {
        packet[1] = ((0x30 - d) * 8) | 0x2E000000;
    } else {
        packet[1] = 0x2E000080;
    }
    /* store order fixed by the match (the original writes the words in this order) */
    packet[2] = ((pos->x - 0x18) & 0xFFFF) | ((pos->y + 0x24) << 0x10);
    packet[4] = pos->z - 0x10;
    packet[7] = 0x7FA0;
    packet[9] = 0x7FBF;
    packet[3] = 0x3D4860A0;
    packet[5] = 0x2E60BF;
    packet[6] = 8;
    packet[8] = 8;
}

void func_801255CC(StgRec *arg0) {
    StgFx *temp_v0;

    temp_v0 = (StgFx *)func_80031618();
    if (temp_v0 != NULL) {
        ((ObjHdr *)temp_v0)->flag = 1;
        ((ObjHdr *)temp_v0)->kind = 0x1C;
        temp_v0->f3 = 0;
        temp_v0->f0C = arg0->f01;
        temp_v0->f0D = arg0->f03;
    }
}

void func_80125628(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    VECTOR sp10;
    SVECTOR sp20;
    SVECTOR sp28;
    StgRec *anchor;
    s32 sub;

    switch (arg0->f08) {
    case 0:
        arg0->f00 |= 6;
        func_8002F9C4((u8 *)arg0, (u8 *)arg0 + 3 /* PS1-layout */);
        arg0->f40 = 0x808080;
        arg0->f08++;
        /* fallthrough */
    case 1:
        sub = arg0->f09;
        if (sub == 0) {
            anchor = (StgRec *)func_80036294(*(u8 *)&arg0->f0C); /* unsigned load (lbu) of the s8 field */
            *(MATRIX *)((u8 *)arg0 + 0x18) = *(MATRIX *)((u8 *)anchor + 0x1E8); /* PS1-layout */
            sp20.vx = 0;
            sp20.vy = ((StgMove *)arg0)->ang.y + 0x5DC;
            sp20.vz = 0;
            ApplyMatrixSV((MATRIX *)((u8 *)anchor + 0x1E8) /* PS1-layout */, &sp20, &sp28);
            arg0->f38.x = sp28.vx + anchor->f180[0].vx;
            arg0->f38.y = sp28.vy + anchor->f180[0].vy;
            arg0->f38.z = sp28.vz + anchor->f180[0].vz;
        } else if (sub == 1) { /* arms 1 and 2 are identical, kept apart: 'sub == 1 || sub == 2' folds into one range test (addiu -1, sltiu) instead of the original's beq/bne pair */
            sp20.vx = 0;
            sp20.vy = 0;
            sp20.vz = 0x200;
            RotMatrixYXZ(&sp20, (MATRIX *)((u8 *)arg0 + 0x18) /* PS1-layout */);
            sp10.vx = 0x200;
            sp10.vy = 0x200;
            sp10.vz = 0x200;
            ScaleMatrix((MATRIX *)((u8 *)arg0 + 0x18) /* PS1-layout */, &sp10);
            sp20.vx = 0;
            sp20.vy = ((StgMove *)arg0)->ang.y;
            sp20.vz = 0;
            ApplyMatrixSV((MATRIX *)((u8 *)arg0 + 0x18) /* PS1-layout */, &sp20, &sp28);
            arg0->f38.x = sp28.vx;
            arg0->f38.y = sp28.vy;
            arg0->f38.z = sp28.vz;
        } else if (sub == 2) {
            sp20.vx = 0;
            sp20.vy = 0;
            sp20.vz = 0x200;
            RotMatrixYXZ(&sp20, (MATRIX *)((u8 *)arg0 + 0x18) /* PS1-layout */);
            sp10.vx = 0x200;
            sp10.vy = 0x200;
            sp10.vz = 0x200;
            ScaleMatrix((MATRIX *)((u8 *)arg0 + 0x18) /* PS1-layout */, &sp10);
            sp20.vx = 0;
            sp20.vy = ((StgMove *)arg0)->ang.y;
            sp20.vz = 0;
            ApplyMatrixSV((MATRIX *)((u8 *)arg0 + 0x18) /* PS1-layout */, &sp20, &sp28);
            arg0->f38.x = sp28.vx;
            arg0->f38.y = sp28.vy;
            arg0->f38.z = sp28.vz;
        } else if (sub == 3) {
            sp20.vx = 0;
            sp20.vy = 0;
            sp20.vz = 0;
            RotMatrixYXZ(&sp20, (MATRIX *)((u8 *)arg0 + 0x18) /* PS1-layout */);
            sp10.vx = 0x800;
            sp10.vy = 0x800;
            sp10.vz = 0x800;
            ScaleMatrix((MATRIX *)((u8 *)arg0 + 0x18) /* PS1-layout */, &sp10);
        }
        break;
    }
}

void func_80125E80(void);
extern u32 D_801335A8[];

void func_80125840(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    SVECTOR scr_a, scr_b, scr_c, edge;
    VECTOR edge_off, view_a, view_b, view_c;
    MATRIX rot;
    s32 view_c_x;
    s32 view_b_x;
    s32 scr_a_x;
    s32 scr_b_x;
    s32 num;
    s32 den;

    if (obj->f03 == 0xFF) {
        func_80125E80();
        func_80031A4C((u8 *)obj);
        return;
    }
    PS1_FN(StgFn, D_801335A8[obj->f08])(obj);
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
            /* matching form: view_b.vz is read twice, not cached; caching it changes 2 listing lines */
            num = (s32)(((u32)view_c.vz - (u32)view_b.vz) * ((u32)view_a.vx - (u32)view_b_x));
            den = (s32)((u32)view_c_x - (u32)view_b_x);

            if ((s32)((u32)(num / den) + (u32)view_b.vz) < view_a.vz) {
                scr_a_x = scr_a.vx;
                scr_b_x = scr_b.vx;
                /* matching form: scr_c.vx is read twice, not cached; caching it changes 12 listing lines (756 -> 748 B) */
                if ((scr_a_x < scr_b_x && scr_c.vx < scr_a_x) || (scr_b_x < scr_a_x && scr_a_x < scr_c.vx)) {
                    obj->f40 = 0x2404040;
                    return;
                }
            }
        }
    }
    obj->f40 = 0x808080;
}

void func_80125B34(StgRec *arg0) {
    arg0->f00 |= 2;
    arg0->f08++;
}

void func_80125B50(StgRec *arg0) {
    s32 pad[14]; /* unused: the original frame is larger than the locals need */

    if ((func_8001DA58(0x7B1U) != 0) && (*(u32 *)((u8 *)arg0 + 0x44) == func_80048C60((s16 *)&((PL_WORK *)D_800B51B0)->pos))) { /* PS1-layout: word over f44/f46 */
        arg0->f08 = 2;
        arg0->f0B = 0x10;
        func_8001DA8C(0x7B2U);
        func_8001A050(0x105, &arg0->f38);
    }
}

void func_80125BC4(StgRec *door) {
    /* PS1-layout: the matrix words at 0x18..0x28 and the words at 0x30 and 0x44 of the record */
    s32 *record_words = (s32 *)door;

    record_words[6] = 0x1000; /* matching: word-wise matrix initialization in this store order (typed matrix component stores, including the alignment halfword, change ten listing lines and grow the function from 196 to 216 bytes) */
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

void func_80125C88(StgRec *r) {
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

void func_80125DB4(StgRec *arg0) {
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

void func_80125E54(StgRec *door) {
    /* PS1-layout: the words at 0x2C and 0x44 of the record */
    s32 *record_words = (s32 *)door;

    ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[record_words[17]].node = record_words[11];
    door->f08 = 0;
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80124060", func_80125E80);

void func_80126224(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    void *temp_s1;

    temp_s1 = &arg0->f48;
    PS1_FN(StgFnArgs, D_801335C0[arg0->f08])(arg0, D_800C4C48, temp_s1);
    func_8012642C(arg0, temp_s1);
}

void func_80126288(StgRec *arg0, void *arg1, void *arg2) {
    arg0->f00 |= 6;
    func_8002F9C4((u8 *)arg0, NULL);
    arg0->f40 = 0x808080;
    if (arg0->f03 == 0) {
        arg0->f38.y = 0x100;
    }
    arg0->f09 = 0;
    arg0->f08 = (u8) (arg0->f08 + 1);
}

void func_801262EC(StgRec *h, void *arg1, void *arg2) {
    StgFx *arg0 = (StgFx *)h;
    PS1_FN(StgFxFn, D_801335C8[arg0->f3])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80124060", func_80126328);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80124060", func_801263A8);

void func_8012642C(void *h, void *arg1) {
    StgRec *arg0 = (StgRec *)h;
    VECTOR sp10;

    *(u32 *)((u8 *)arg0 + 0x18) = 0x1000; /* PS1-layout */
    arg0->f1C = 0;
    arg0->f20 = 0x1000;
    arg0->f24 = 0;
    arg0->f28 = 0x1000;
    arg0->f2C = 0;
    arg0->f30 = 0;
    arg0->f34 = 0;
    sp10.vx = 0x1000;
    sp10.vy = 0x1000;
    sp10.vz = 0x1000;
    sp10.pad = 0;
    ScaleMatrix((MATRIX *)((u8 *)arg0 + 0x18) /* PS1-layout */, &sp10);
    RotMatrixY((u32)(s32)arg0->f0C << 6, (MATRIX *)((u8 *)arg0 + 0x18) /* PS1-layout */);
}

void func_801264AC(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    PS1_FN(StgFn, D_801335D0[arg0->f08])(arg0);
    func_801273A0(arg0);
    if ((s8)arg0->f0F != 0) {
        func_8012751C(arg0);
    }
}

void func_80126514(StgRec *h) {
    StgFx *arg0 = (StgFx *)h;
    PS1_FN(StgFxFn, D_801335DC[arg0->f3])(arg0);
}

void func_80126550(StgFx *h) {
    *(u32 *)((u8 *)((StgRec *)h) + 0x44) = 0; /* PS1-layout: a word over f44 and f46 */
    if (func_8001DA58(0x5AU) != 0) {
        func_8003AC9C(func_80048C60((s16 *)D_8013361C), 0x10060200);
        func_8003AC9C(func_80048C60((s16 *)(D_8013361C + 0x28)), 0x10060300);
        ((StgRec *)h)->f08 = 2;
        return;
    }
    func_8012742C((StgRec *)h);
    ((StgRec *)h)->f0C = 0;
    ((StgRec *)h)->f0D = 0;
    ((StgRec *)h)->f0F = 1;
    func_8012748C((StgRec *)h);
}

void func_801265F4(StgFx *h) {
    *(u32 *)((u8 *)((StgRec *)h) + 0x44) = 0; /* PS1-layout: a word over f44 and f46 */
    if (func_8001DA58(0x5BU) != 0) {
        func_8003AC9C(func_80048C60((s16 *)D_80133624), 0x10060200);
        func_8003AC9C(func_80048C60((s16 *)(D_80133624 + 0x28)), 0x10060300);
        ((StgRec *)h)->f08 = 2;
        return;
    }
    func_8012742C((StgRec *)h);
    ((StgRec *)h)->f0C = 0;
    ((StgRec *)h)->f0D = 0;
    ((StgRec *)h)->f0F = 1;
    func_8012748C((StgRec *)h);
}

void func_80126698(StgFx *h) {
    *(u32 *)((u8 *)((StgRec *)h) + 0x44) = 0; /* PS1-layout: a word over f44 and f46 */
    if (func_8001DA58(0x5CU) != 0) {
        func_8003AC9C(func_80048C60((s16 *)D_8013362C), 0x10060200);
        func_8003AC9C(func_80048C60((s16 *)(D_8013362C + 0x28)), 0x10060300);
        ((StgRec *)h)->f08 = 2;
        return;
    }
    func_8012742C((StgRec *)h);
    ((StgRec *)h)->f0C = 0;
    ((StgRec *)h)->f0D = 0;
    ((StgRec *)h)->f0F = 1;
    func_8012748C((StgRec *)h);
}

void func_8012673C(StgRec *arg0) {
    *(u32 *)((u8 *)arg0 + 0x44) = 0; /* PS1-layout: a word over f44 and f46, one store */
    func_8012742C(arg0);
    arg0->f0C = 0;
    arg0->f0D = 0;
    arg0->f0F = 1;
    func_8012748C(arg0);
}

void func_80126780(StgFx *arg0) {
    *(u32 *)((u8 *)((StgRec *)arg0) + 0x44) = 0; /* PS1-layout: a word over f44 and f46 */
    if (func_8001DA58(0x56U) != 0) {
        func_8003AC9C(func_80048C60((s16 *)D_8013363C), 0x10060100);
        func_8003AC9C(func_80048C60((s16 *)(D_8013363C + 0x28)), 0x10060102);
        ((StgRec *)arg0)->f08 = 2;
        return;
    }
    ((StgRec *)arg0)->f02 = 0x2F;
    func_8012742C((StgRec *)arg0);
    ((StgRec *)arg0)->f02 = 0x36;
    ((StgRec *)arg0)->f0C = 0;
    ((StgRec *)arg0)->f0D = 0;
    ((StgRec *)arg0)->f0F = 1;
    func_8012748C((StgRec *)arg0);
}

void func_80126830(StgFx *arg0) {
    if (PS1_P(StgRec, *(u32 *)((u8 *)((StgRec *)arg0) + 0x44))->f03 == 4) { /* PS1-layout: the stored address is a word over f44 and f46 */
        ((StgRec *)arg0)->f02 = 0x2F;
    }
    func_8012742C((StgRec *)arg0);
    ((StgRec *)arg0)->f02 = 0x36;
    ((StgRec *)arg0)->f0C = 1;
    ((StgRec *)arg0)->f0D = 1;
    ((StgRec *)arg0)->f0F = 0;
}

void func_80126890(StgFx *arg0) {
    StgRec *r = (StgRec *)arg0;

    *(u32 *)((u8 *)r + 0x44) = 0; /* PS1-layout: a word over f44 and f46 */
    func_8012742C(r);
    r->f0C = 2;
    r->f0F = 0;
    r->f0D = r->f03 != 6;
}

void func_801268D8(StgRec *h) {
    StgFx *arg0 = (StgFx *)h;
    PS1_FN(StgFxFn, D_801335FC[arg0->f3])(arg0);
}

void func_80126914(StgFx *arg0) {
    s32 temp_v1;
    s8 temp_v0;
    u8 temp_a0;

    temp_a0 = ((StgRec *)arg0)->f09;
    temp_v1 = temp_a0 & 0xFF;
    switch (temp_v1) {
    case 0:
        if (D_800C1C84[0] & 1) {
            ((StgRec *)arg0)->f09 = (u8)(temp_a0 + 1);
            return;
        }
        return;
    case 1:
        if (!(D_80098A58 & 0x08000000)) {
            func_80053A08(0, 0xB);
            D_800C1C84[0] &= ~1;
            D_800B526D[0] |= 0x40;
            ((StgRec *)arg0)->f09 = (u8)(((StgRec *)arg0)->f09 + 1);
            return;
        }
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            if (func_8001DA58(0x5AU) != 0) {
                ((StgRec *)arg0)->f09 = (u8)(((StgRec *)arg0)->f09 + 1);
                return;
            }
            D_800B526D[0] &= 0xBF;
            ((StgRec *)arg0)->f09 = 0U;
            return;
        }
        break;
    case 3:
        if ((s8)((StgRec *)arg0)->f0E == 0x20) {
            func_8001A008(0x105, 0, 0);
        }
        temp_v0 = (u8)((StgRec *)arg0)->f0E - 1;
        ((StgRec *)arg0)->f0E = temp_v0;
        if (((u32)temp_v0 << 0x18) == 0) {
            func_8001A008(0x185, 0, 0);
            func_8003AC9C(func_80048C60((s16 *)D_8013361C), 0x10060200);
            func_8003AC9C(func_80048C60((s16 *)(D_8013361C + 0x28)), 0x10060300);
            D_800B526D[0] &= 0xBF;
            ((StgRec *)arg0)->f08 = 2;
        }
        break;
    }
}

void func_80126AF0(StgFx *arg0) {
    s32 temp_v1;
    s8 temp_v0;
    u8 temp_a0;

    temp_a0 = ((StgRec *)arg0)->f09;
    temp_v1 = temp_a0 & 0xFF;
    switch (temp_v1) {
    case 0:
        if (D_800C1C84[0] & 2) {
            ((StgRec *)arg0)->f09 = (u8)(temp_a0 + 1);
            return;
        }
        return;
    case 1:
        if (!(D_80098A58 & 0x08000000)) {
            func_80053A08(0, 0xF);
            D_800C1C84[0] &= ~2;
            D_800B526D[0] |= 0x40;
            ((StgRec *)arg0)->f09 = (u8)(((StgRec *)arg0)->f09 + 1);
            return;
        }
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            if (func_8001DA58(0x5BU) != 0) {
                ((StgRec *)arg0)->f09 = (u8)(((StgRec *)arg0)->f09 + 1);
                return;
            }
            D_800B526D[0] &= 0xBF;
            ((StgRec *)arg0)->f09 = 0U;
            return;
        }
        break;
    case 3:
        if ((s8)((StgRec *)arg0)->f0E == 0x20) {
            func_8001A008(0x105, 0, 0);
        }
        temp_v0 = (u8)((StgRec *)arg0)->f0E - 1;
        ((StgRec *)arg0)->f0E = temp_v0;
        if (((u32)temp_v0 << 0x18) == 0) {
            func_8001A008(0x185, 0, 0);
            func_8003AC9C(func_80048C60((s16 *)D_80133624), 0x10060200);
            func_8003AC9C(func_80048C60((s16 *)(D_80133624 + 0x28)), 0x10060300);
            D_800B526D[0] &= 0xBF;
            ((StgRec *)arg0)->f08 = 2;
        }
        break;
    }
}

void func_80126CCC(StgFx *arg0) {
    s32 temp_v1;
    s8 temp_v0;
    u8 temp_a0;

    temp_a0 = ((StgRec *)arg0)->f09;
    temp_v1 = temp_a0 & 0xFF;
    switch (temp_v1) {
    case 0:
        if (D_800C1C84[0] & 4) {
            ((StgRec *)arg0)->f09 = (u8)(temp_a0 + 1);
            return;
        }
        return;
    case 1:
        if (!(D_80098A58 & 0x08000000)) {
            func_80053A08(0, 0x11);
            D_800C1C84[0] &= ~4;
            D_800B526D[0] |= 0x40;
            ((StgRec *)arg0)->f09 = (u8)(((StgRec *)arg0)->f09 + 1);
            return;
        }
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            if (func_8001DA58(0x5CU) != 0) {
                ((StgRec *)arg0)->f09 = (u8)(((StgRec *)arg0)->f09 + 1);
                return;
            }
            D_800B526D[0] &= 0xBF;
            ((StgRec *)arg0)->f09 = 0U;
            return;
        }
        break;
    case 3:
        if ((s8)((StgRec *)arg0)->f0E == 0x20) {
            func_8001A008(0x105, 0, 0);
        }
        temp_v0 = (u8)((StgRec *)arg0)->f0E - 1;
        ((StgRec *)arg0)->f0E = temp_v0;
        if (((u32)temp_v0 << 0x18) == 0) {
            func_8001A008(0x185, 0, 0);
            func_8003AC9C(func_80048C60((s16 *)D_8013362C), 0x10060200);
            func_8003AC9C(func_80048C60((s16 *)(D_8013362C + 0x28)), 0x10060300);
            D_800B526D[0] &= 0xBF;
            ((StgRec *)arg0)->f08 = 2;
        }
        break;
    }
}

extern u8 D_80133634[];

void func_80126EA8(StgFx *h) {
    StgRec *arg0 = (StgRec *)h;
    s32 z;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (arg0->f09) {
    case 0:
        if (D_800C1C84[0] & 8) {
            arg0->f09++;
        }
        break;
    case 1:
        if (*(s8 *)&arg0->f0E == 0x20) {
            func_8001A008(0x105, 0, 0);
        }
        arg0->f0E--;
        if (*(s8 *)&arg0->f0E == 0) {
            func_8001A008(0x185, 0, 0);
            func_8003AC9C(func_80048C60((s16 *)D_80133634), 0x10060200);
            func_8003AC9C(func_80048C60((s16 *)(D_80133634 + 0x28)), 0x10060300);
            arg0->f09++;
        }
        break;
    case 2:
        z = pl->pos.z;
        if ((z - 0x500 < 0 ? 0x500 - z : z - 0x500) >= 0x201) {
            func_8003AC9C(func_80048C60((s16 *)D_80133634), 0x63200);
            func_8003AC9C(func_80048C60((s16 *)(D_80133634 + 0x28)), 0x63300);
            arg0->f09++;
        }
        break;
    case 3:
        if (*(s8 *)&arg0->f0E == 0) {
            func_8001A008(0x106, 0, 0);
        }
        arg0->f0E++;
        if (*(s8 *)&arg0->f0E == 0x20) {
            func_8001A008(0x186, 0, 0);
            arg0->f09 = 0;
        }
        break;
    }
    if (*(s8 *)&arg0->f0E == 0) {
        arg0->f00 &= ~2;
    } else {
        arg0->f00 |= 2;
    }
    D_800C1C84[0] &= ~8;
}

void func_801270D4(StgFx *arg0) {
    s8 temp_v0;
    u8 temp_v1;

    temp_v1 = ((StgRec *)arg0)->f09;
    switch (temp_v1) {
    case 0:
        if (D_800C1C8C[0] == 1) {
            D_800C1C8C[0] = 0;
            ((StgRec *)arg0)->f09 = 3U;
            return;
        }
        if (D_800C1C84[0] & 0x10) {
            ((StgRec *)arg0)->f09 = 1U;
            return;
        }
        return;
    case 1:
        if (!(D_80098A58 & 0x08000000)) {
            func_80053A08(0, 0x13);
            D_800C1C84[0] &= ~0x10;
            D_800B526D[0] |= 0x40;
            ((StgRec *)arg0)->f09 = (u8)(((StgRec *)arg0)->f09 + 1);
            return;
        }
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            D_800B526D[0] &= 0xBF;
            ((StgRec *)arg0)->f09 = 0U;
            return;
        }
        break;
    case 3:
        if ((s8)((StgRec *)arg0)->f0E == 0x20) {
            func_8001A008(0x105, 0, 0);
        }
        temp_v0 = (u8)((StgRec *)arg0)->f0E - 1;
        ((StgRec *)arg0)->f0E = temp_v0;
        if (((u32)temp_v0 << 0x18) == 0) {
            func_8001A008(0x185, 0, 0);
            func_8003AC9C(func_80048C60((s16 *)D_8013363C), 0x10060100);
            func_8003AC9C(func_80048C60((s16 *)(D_8013363C + 0x28)), 0x10060102);
            ((StgRec *)arg0)->f08 = 2;
        }
        break;
    }
}

void func_801272A4(StgFx *h) {
    StgRec *arg0 = (StgRec *)h;

    u8 var_v0;
    StgRec *temp_v1;

    temp_v1 = PS1_P(StgRec, *(u32 *)((u8 *)arg0 + 0x44)); /* PS1-layout: a word over f44 and f46 */
    arg0->f08 = temp_v1->f08;
    arg0->f0E = temp_v1->f0E;
    arg0->f40 = temp_v1->f40;
    if ((s8)arg0->f0E == 0) {
        var_v0 = arg0->f00 & 0xFD;
    } else {
        var_v0 = arg0->f00 | 2;
    }
    arg0->f00 = var_v0;
}

void func_801272F8(StgFx *h) {
    u8 raw = ((StgRec *)h)->f09; /* narrow copy kept for the match: a u32/s32 local drops the andi and shrinks the function from 136 to 132 bytes (9 differing lines) */
    s32 state = raw;
    u32 t;

    if (state != 1) {
        if (state >= 2) {
            return;
        }
        if (state != 0) {
            return;
        }
        if ((D_800C4C51 == 0x21) && (D_800C4C58 == 0)) {
            ((StgRec *)h)->f09 = raw + 1;
        }
    } else {
        t = ((StgRec *)h)->f0E - 1;
        ((StgRec *)h)->f0E = t;
        if ((t << 0x18) == 0) {
            ((StgRec *)h)->f09 = ((StgRec *)h)->f09 + 1;
        }
    }
}

void func_80127380(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    func_80031A4C(arg0);
}

void func_801273A0(StgRec *arg0) {
    VECTOR sp10;
    MATRIX *mtx = (MATRIX *)((u8 *)arg0 + 0x18) /* PS1-layout */;
    s32 vx = (u32)(s32)(s8)arg0->f0E << 7; /* read first, as the original does: the lb sits before the matrix stores */

    *(u32 *)((u8 *)arg0 + 0x18) = 0x1000; /* PS1-layout */
    arg0->f1C = 0;
    arg0->f20 = 0x1000;
    arg0->f24 = 0;
    arg0->f28 = 0x1000;
    arg0->f2C = 0;
    arg0->f30 = 0;
    arg0->f34 = 0;
    sp10.vy = 0x1000;
    sp10.vz = 0x1000;
    sp10.pad = 0;
    sp10.vx = vx;
    ScaleMatrix(mtx, &sp10);
    RotMatrixY((arg0->f0D != 0) << 0xB, mtx);
}

void func_8012742C(StgRec *arg0) {
    arg0->f00 |= 6;
    func_8002F9C4((u8 *)arg0, NULL);
    arg0->f40 = 0x808080;
    arg0->f0E = 0x20;
    arg0->f08 = 1;
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0B = 0;
}

void func_8012748C(StgRec *arg0) {
    StgRec *temp_v0;
    u16 x; /* narrow: s32/u32 changes 2 lines (halfword sum kept as in the original) */
    u16 z; /* narrow: s32/u32 changes 1 line */

    temp_v0 = (StgRec *)func_80031734();
    if (temp_v0 != NULL) {
        ((ObjHdr *)temp_v0)->flag = 1;
        ((ObjHdr *)temp_v0)->kind = 0x36;
        temp_v0->f03 = 5;
        /* f38.x is read in each arm: caching it in a local changes 11 lines and shrinks the function from 144 to 128 bytes */
        if (arg0->f03 != 4) {
            x = arg0->f38.x + 0x300;
        } else {
            x = arg0->f38.x + 0x200;
        }
        temp_v0->f38.x = x;
        temp_v0->f38.y = arg0->f38.y;
        z = arg0->f38.z; /* read before the f44 word store, as the original does */
        *(u32 *)((u8 *)temp_v0 + 0x44) = PS1_A(arg0); /* PS1-layout: a word over f44 and f46 */
        temp_v0->f38.z = z;
        *(u32 *)((u8 *)arg0 + 0x44) = PS1_A(temp_v0); /* PS1-layout: a word over f44 and f46 */
    }
}

void func_8012751C(StgRec *arg0) {
    SVECTOR scr_a, scr_b, scr_c, edge;
    VECTOR edge_off, view_a, view_b, view_c;
    MATRIX rot;
    s32 num;
    s32 den;
    s32 view_c_x;
    s32 view_b_x;
    s32 scr_a_x;
    s32 scr_b_x;

    s32 reach = 0x200;

    if (arg0->f03 != 4) {
        reach = 0x300;
    }
    edge.vx = reach;
    edge.vy = 0;
    edge.vz = 0;
    ((s32 *)&rot)[0] = 0x1000;
    ((s32 *)&rot)[1] = 0;
    ((s32 *)&rot)[2] = 0x1000;
    ((s32 *)&rot)[3] = 0;
    ((s32 *)&rot)[4] = 0x1000;
    RotMatrixY((arg0->f0D != 0) << 11, &rot);
    ApplyMatrix(&rot, &edge, &edge_off);
    edge_off.vx += arg0->f38.x;
    edge.vx = edge_off.vx;
    edge_off.vy += arg0->f38.y;
    edge.vy = edge_off.vy;
    edge_off.vz += arg0->f38.z;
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
    gte_lwc2(0, &arg0->f38, 0);
    gte_lwc2(1, &arg0->f38, 4);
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
        /* matching form: view_b.vz is read twice, not cached; caching it changes 2 listing lines */
        num = (s32)(((u32)view_c.vz - (u32)view_b.vz) * ((u32)view_a.vx - (u32)view_b_x));
        den = (s32)((u32)view_c_x - (u32)view_b_x);
        if ((s32)((u32)(num / den) + (u32)view_b.vz) < view_a.vz) {
            scr_a_x = scr_a.vx;
            scr_b_x = scr_b.vx;
            /* matching form: scr_c.vx is read twice, not cached; caching it changes 10 listing lines (680 -> 672 B) */
            if ((scr_a_x < scr_b_x && scr_c.vx < scr_a_x) || (scr_b_x < scr_a_x && scr_a_x < scr_c.vx)) {
                arg0->f40 = 0x2404040;
                return;
            }
        }
    }
    arg0->f40 = 0x808080;
}

void func_801277C4(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    PS1_FN(StgFn, D_8013366C[arg0->f08])(arg0);
    func_80127F3C(arg0);
}

void func_80127814(StgRec *h) {
    StgFx *arg0 = (StgFx *)h;
    PS1_FN(StgFxFn, D_80133678[arg0->f3])(arg0);
}

void func_80127850(StgRec *arg0) {
    *(u32 *)((u8 *)arg0 + 0x44) = 0; /* PS1-layout: a word over f44 and f46, one store */
    func_8012800C(arg0);
    arg0->f0C = 0;
    arg0->f0D = 0;
    func_8012806C(arg0);
}

void func_8012788C(StgRec *arg0) {
    func_8012800C(arg0);
    arg0->f0C = 1;
    arg0->f0D = 1;
}

void func_801278C0(StgFx *h) {
    StgRec *arg0 = (StgRec *)h;
    s8 i; /* narrow counter: the original sign-extends it each pass; an s32 changes 8 lines and shrinks the function from 296 to 284 bytes */
    StgFx *fx;

    if (func_8001DA58(0x57) != 0 || func_8001DA58(0x58) != 0 || func_8001DA58(0x6C) != 0) {
        arg0->f08 = 2;
        return;
    }
    *(u32 *)((u8 *)arg0 + 0x44) = 0; /* PS1-layout: a word over f44 and f46 */
    arg0->f02 = 0x16;
    arg0->f03 = 0;
    arg0->f00 |= 6;
    func_8002F9C4((u8 *)arg0, (u8 *)arg0 + 3); /* PS1-layout: the address of f03 passed as a byte pointer */
    arg0->f02 = 0x37;
    arg0->f03 = 2;
    arg0->f40 = 0x2808080;
    func_801280DC(arg0);
    i = 0;
    do {
        fx = (StgFx *)func_80031618();
        if (fx != NULL) {
            fx->kind = 1;
            fx->f2 = 0x18;
            fx->f3 = 1;
            fx->f0C = arg0->f01;
        }
        i++;
    } while (i < 0xC);
    *(u32 *)((u8 *)arg0 + 0x48) = 0; /* PS1-layout: a word over f48 and f4A */
    arg0->f08 = 1;
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0B = 0;
}

void func_801279E8(StgRec *arg0) {
    arg0->f02 = 0x16;
    arg0->f03 = 1;
    arg0->f00 |= 6;
    func_8002F9C4((u8 *)arg0, &arg0->f03);
    arg0->f02 = 0x37;
    arg0->f03 = 3;
    arg0->f40 = 0x2C808080;
    *(u32 *)((u8 *)arg0 + 0x48) = 0; /* PS1-layout: a word over f48 and the 2 bytes of pad4A after it */
    arg0->f08 = 1;
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0B = 0;
}

void func_80127A68(StgRec *arg0) {
    func_8012800C(arg0);
    arg0->f0C = 2;
    arg0->f0D = (s8) (arg0->f03 != 4);
}

void func_80127AA8(StgRec *h) {
    StgFx *arg0 = (StgFx *)h;
    PS1_FN(StgFxFn, D_80133690[arg0->f3])(arg0);
}
