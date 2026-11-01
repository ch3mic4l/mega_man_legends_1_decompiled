/* DATA-OK: decompiled overlay code, not a data dump. The hex literals are record offsets, flag masks and instruction immediates read from the asm; the 1,024-literal limit is passed only because the file is long (2637+ lines of code). */
#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "ovl/stgspawnpass.h"
#include "ovl/stgrowspawn.h"
#include "stgqueue.h"
#include "scene.h"
#include "memmap.h"
#include "stgturn.h"
#include "playerpos.h"
#include "psyq/libgpu.h"
#include "gte.h"
#include "actorhelpers.h"
#include "plwork.h"
#include "stagedata.h"
#include "nearobj.h"
#include "gamehelpers.h"
#include "objhdr.h"
#include "ovl/stgwatch.h"
#include "psyq/libc.h"
#include "bearing.h"
#include "stgreq_ids.h"
#include "stgmove.h"
#include "ovl/titlectl.h"
s32 func_8003648C(void *, u8 *);
void func_80109E1C(StgRec *arg0);
void func_8010F888(StgRec *arg0);
void func_800319F4(u8 *arg0);
void func_800318D8(u8 *arg0);
void func_80031824(u8 *arg0);
void func_80031988(u8 *arg0);
void func_80031A4C(u8 *arg0);
extern u8 D_801144F4[];
extern u8 D_80114634[];
extern u8 D_80114694[];
extern u8 D_80114754[];
extern u8 D_801147D4[];
extern u8 D_8011485C[];
void func_801001E8(void);
extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 D_80114FB8[];
extern u8 D_800989F8[];
void func_801003F4(void);
void func_801004B4(StgRec *arg0);
void func_801004E4(StgRec *arg0);
extern u32 D_80115088[];
void func_80100748(StgRec *arg0);
void func_80100C94(StgHdlRec *h);
extern u32 D_80115244[];
void func_80100CC4(StgRec *arg0);
void func_801010A0(StgHdlRec *h);
void func_801010A8(StgHdlRec *h);
extern u32 D_80115414[];
void func_80101198(ObjHdr *arg0);
extern u32 D_80115420[];
extern u8 D_80116260[];
extern u8 D_80116261;
extern s8 Game_stage[];
void func_801012CC(StgRec *arg0);

/* The set-up of the stage-watch record of stage 20's overlay (the same function as st13's func_80104F90 and its five siblings, whose watch-list form
 * is in include/ovl/stgwatch.h): marks the record in use (f00 = 1), clears its two key bytes at +0x1C / +0x1D to -1, loads its first word from the per-stage
 * table D_80115420[Game_stage] indexed by the entry-point byte D_800C1B61, clears the next word, empties the list at D_80116260 and starts the stage's
 * sound/event request through func_8001DCD0 (a number per stage: 0x630, 0x610, 0x620, 0x609, 0x605, 0x604), then goes to state 1 and runs func_801012CC. */
void func_801011D4(StgRec *arg0) {
    u32 first;

    /* PS1-layout: the words +0x14 and +0x18 and the bytes 0x1C and 0x1D of the record */
    arg0->f00 = 1;
    *(s8 *)((u8 *)arg0 + 0x1D) = -1; /* PS1-layout */
    *(s8 *)((u8 *)arg0 + 0x1C) = -1; /* PS1-layout */
    /* the table word is read before the +0x18 store, as the original does (a temporary kept for the match) */
    first = PS1_P(u32, D_80115420[Game_stage[0]])[D_800C1B61[0]];
    *(u32 *)((u8 *)arg0 + 0x18) = 0; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x14) = first; /* PS1-layout */
    *(s8 *)D_80116260 = -1;
    D_80116261 = 0xFF;
    switch (Game_stage[0]) {
    case 0:
        func_8001DCD0(0x630);
        break;
    case 9: /* cases 9 and 14 keep separate identical bodies: grouping the labels changes the switch code and table */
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
    func_801012CC(arg0);
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by the functest (src/pc/functest/st00_func_80111810.c, its sixth unit). */
extern u32 D_800987E8, D_800987CC, D_800989CC;
extern u32 D_80098B20[];
extern u32 D_80116250, D_80116254, D_80116258, D_8011625C;

/* The same function as st00's func_80111810, st13's func_80105088, st1d's func_801109A4 and st09's func_801179AC (identical asm under masking of the relocations; include/ovl/stgwatch.h). Walks the record's watch list (the word +0x14, entries StgWatch up to the one whose first halfword is -1) with the pairs of bytes D_80116260
 * (a slot number of the entry's targets, a code; the list ends at a code of 0xFF, the first code is D_80116261, which is 0xFF for an empty list):
 *   - an entry whose key is the record's signed byte +0x1C: for each pair whose code names one of the four pad classes and whose bit changed
 *     (STG_EDGE), the flag number at +0x14 of the entry's target record `slot` is set (func_8001DA8C);
 *   - another entry, when the player's cell is inside its box ((x >> 9) - x0 below w, same for z): the record's word +0x18 = the entry's address and
 *     its byte +8 = 2 and, unless byte +0x1C is -1 or D_80116261 is 0xFF, for each pair of a class: the object func_80036294(code) is
 *     set to state 2 and its handler called, or, when the bit changed, the flag set as above. The handler is picked from the scratchpad tables
 *     0x58 / 0x5C (by the object's bytes +2 and +4), 0x60 and 0x6C (by +2) for the classes 0x20, 0x40, 0x60 and 0xE0.
 * At the end the four pad words are copied to their copies. */
void func_801012CC(StgRec *rec) {
    /* PS1-layout: the words at 0x14 and 0x18 and the byte 0x1C of the record */
    u32 *w = (u32 *)((u8 *)rec + 0x14);
    u32 e = w[0]; /* the entry's address as stored (KSEG0 or KSEG1): w[1] gets the same form */
    StgWatch *ent = PS1_P(StgWatch, e);
    u8 *s0, *s1;

    if (ent->end != -1) {
        do {
            if (ent->key != (s8)((u8 *)w)[8]) { /* PS1-layout */
                u32 dx = (D_800B51C4[0] >> 9) - ent->x;
                u32 dz = (D_800B51C8[0] >> 9) - ent->z;

                if (dx < ent->w && dz < ent->h) {
                    if ((s8)((u8 *)w)[8] != -1 && D_80116261 != 0xFF) { /* PS1-layout */
                        s1 = D_80116260;
                        s0 = s1 + 1;
                        do {
                            ObjHdr *o;

                            switch (func_8002FE74(s0[0])) {
                            case 0x20:
                                o = (ObjHdr *)func_80036294(s0[0]);
                                if (STG_EDGE(D_800987E8, D_80116254, s0[0]) != 0) {
                                    goto notify;
                                }
                                ((u8 *)o)[8] = 2; /* PS1-layout: the state byte of the object */
                                s0 += 2;
                                PS1_FN(ObjCall, PS1_P(u32, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)))[o->kind])[o->sub])(o);
                                break;
                            case 0x40:
                                o = (ObjHdr *)func_80036294(s0[0]);
                                if (STG_EDGE(D_80098B20[0], D_80116250, s0[0]) != 0) {
                                    goto notify;
                                }
                                ((u8 *)o)[8] = 2; /* PS1-layout */
                                s0 += 2;
                                PS1_FN(ObjCall, PS1_P(u32, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)))[o->kind])[o->sub])(o);
                                break;
                            case 0x60:
                                o = (ObjHdr *)func_80036294(s0[0]);
                                if (STG_EDGE(D_800987CC, D_80116258, s0[0]) != 0) {
                                    goto notify;
                                }
                                ((u8 *)o)[8] = 2; /* PS1-layout */
                                s0 += 2;
                                PS1_FN(ObjCall, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)))[o->kind])(o);
                                break;
                            case 0xE0:
                                o = (ObjHdr *)func_80036294(s0[0]);
                                if (STG_EDGE(D_800989CC, D_8011625C, s0[0]) != 0) {
                                notify:
                                    s0 += 2;
                                    func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)s1[0] * 24 + 0x14));
                                    break;
                                }
                                ((u8 *)o)[8] = 2; /* PS1-layout */
                                s0 += 2;
                                PS1_FN(ObjCall, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)))[o->kind])(o);
                                break;
                            default:
                                s0 += 2;
                                break;
                            }
                            s1 += 2;
                        } while (s0[0] != 0xFF);
                    }
                    w[1] = e;
                    rec->f08 = 2;
                }
            } else if (D_80116261 != 0xFF) {
                s1 = D_80116260;
                s0 = s1 + 1;
                do {
                    u32 cur, prev;

                    switch (func_8002FE74(s0[0])) {
                    case 0x20:
                        cur = D_800987E8;
                        prev = D_80116254;
                        break;
                    case 0x40:
                        cur = D_80098B20[0];
                        prev = D_80116250;
                        break;
                    case 0x60:
                        cur = D_800987CC;
                        prev = D_80116258;
                        break;
                    case 0xE0:
                        cur = D_800989CC;
                        prev = D_8011625C;
                        break;
                    default:
                        s0 += 2;
                        goto next;
                    }
                    if (STG_EDGE(cur, prev, s0[0]) != 0) {
                        func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)s1[0] * 24 + 0x14));
                    }
                    s0 += 2;
                next:
                    s1 += 2;
                } while (s0[0] != 0xFF);
            }
            e += 0xC;
            ent = PS1_P(StgWatch, e);
        } while (ent->end != -1);
    }
    {
        u32 v0 = D_800987E8, v1 = D_80098B20[0], v2 = D_800987CC, v3 = D_800989CC;

        D_80116254 = v0;
        D_80116250 = v1;
        D_80116258 = v2;
        D_8011625C = v3;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_801011D4", func_801012CC);
#endif

/* A 0x18-byte entry of the stage's spawn list (PS1-layout); the list ends at a first byte of -1. */
typedef struct {
    s8 id;       /* 0x00: becomes the object's byte 0 */
    u8 cls;      /* 0x01: the object class: 0x20, 0x40, 0x60 or 0xE0 (any other: the entry is skipped) */
    u8 b2, b3;   /* 0x02, 0x03: the object's bytes 2 and 3 */
    u8 b4, b5;   /* 0x04, 0x05: its bytes 4 and 5 (classes 0x20 and 0x40 only) */
    u8 pad6;
    u8 b7;       /* 0x07: the object's halfwords +0x56 and +0x5E get it << 4 (classes 0x20, 0x40, 0x60) */
    u32 w8;      /* 0x08: the object's word +0xC */
    s16 x, y, z; /* 0x0C, 0x0E, 0x10: the position */
    u16 pad12;
    u32 flag;    /* 0x14: a scene flag number: when set, the entry is skipped */
} StgSpawnEnt;
PS1_LAYOUT(StgSpawnEnt, 0x18);
typedef struct { s16 a, b, c, d; } P8; /* two words copied as one unit (lwl/lwr pairs in the asm), halfword aligned */
PS1_LAYOUT(P8, 8);
/* The header of a stage's spawn list (PS1-layout): the list at +8. */
typedef struct {
    u16 h0, h2;
    u32 pad4;
    u32 list; /* 0x08: the PS1 address of the StgSpawnEnt list */
} StgSpawnHdr;
PS1_LAYOUT(StgSpawnHdr, 12);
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
    *(P8 *)((o) + 0x2C) = *(P8 *)((u8 *)e + 0xC);        \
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
u8 *func_80031418(void);
u8 *func_80031498(void);
u8 *func_80031518(void);
u8 *func_80031734(void);
/* Walks the entry list of the header pointed to by the word at +0x18, until an entry with id == -1.
 * For each entry whose Sce_flag_test(flag) == 0, switch on its cls: 0x20 takes a slot from func_80031418, 0x40 from func_80031498, 0x60 from func_80031518, 0xE0 from func_80031734; when the slot is not NULL it is filled from the entry (the SPAWN_ macros, plus the halfwords at +0x1C, +0x1E, +0x20 for 0xE0).
 * Afterwards the next free pair of D_80116260 (past the pairs written) = -1, 0xFF, the bytes at +0x1C and +0x1D = the header halfword fields h2 and h0, f08 = 1. */
void func_8010178C(StgRec *arg0) {
    /* PS1-layout: the word +0x18 and the bytes 0x1C and 0x1D of the record */
    s32 i = 0;
    StgSpawnHdr *hdr = PS1_P(StgSpawnHdr, *(u32 *)((u8 *)arg0 + 0x18));
    StgSpawnEnt *e = PS1_P(StgSpawnEnt, hdr->list);
    u8 *pair = D_80116260;
    u8 *w = (u8 *)arg0 + 0x14;

    if (e->id != -1) {
        do {
            if (Sce_flag_test(e->flag) == 0) {
                switch (e->cls) {
                case 0x20: {
                    u8 *o = func_80031418();
                    if (o != 0) {
                        u32 code;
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
                        u32 code;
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
                        u32 code;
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
                        u32 code;
                        /* u16 kept: widening `h` to u32/s32 gives 1 differing line (formlint) */
                        u16 h;

                        SPAWN_B0(o);
                        OW(o, 0xC) = e->w8;
                        PS1_ORDER();
                        *(P8 *)(o + 0x38) = *(P8 *)((u8 *)e + 0xC);
                        PS1_ORDER();
                        h = e->x;
                        code = o[1];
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
    w[8] = hdr->h2;
    PS1_ORDER();
    w[9] = hdr->h0;
    arg0->f08 = 1;
}

extern u32 D_801154B0[];

/* Runs the state handler of a stage record: calls the function that the table D_801154B0 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80101C28(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_801154B0[obj->f08])(obj);
}

extern u32 D_801162E0[];
void func_8002F9C4(u8 *, u8 *);

/* Init: f00 |= 6; func_8002F9C4(rec, rec + 3); f40 = 0x02808080; word +0x4C = 0.
 * If f03 == 0: 7 times func_80031618(); a non-NULL slot is stored in D_801162E0[i] with bytes 0 = 1, 2 = 0x18, 3 = 0, 0xC = f01.
 * Then func_80031734(): a non-NULL slot gets bytes 0 = f00, 2 = f02, 3 = 1, 0xC..0xF = 0, 8++, halfwords at 0x38, 0x3A, 0x3C = f38.x, .y, .z, func_8002F9C4(slot, slot + 3), words 0x40 = 0x2C808080, 0x4C = 0; the record gets f0D++ and its word at +0x48 = the slot address. f08++. */
void func_80101C64(StgRec *arg0) {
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
                D_801162E0[i] = PS1_A(o);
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

extern VECTOR D_801154A0[];

/* fix.x, fix.z = 0; the words at pos2.x and pos2.z (halfwords x, y and z, w) = 0; fix2.x = 0; ang.z += 0x20; the word at pos.z = 0x1000 (z = 0x1000, w = 0); fix.y = fix.w = 0x1000; RotMatrixY(ang.z, matrix at +0x18); ScaleMatrix(matrix, D_801154A0). */
void func_80101DCC(StgRec *h) {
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
    ScaleMatrix(temp_s0, D_801154A0);
}


/* func_80031A4C(rec); if f0D != 0, func_80031A4C on the record pointed to by the word at +0x48. Then func_80031988 on each of the 7 pointers D_801162E0[0..6]. */
void func_80101E40(StgRec *arg0) {
    u32 i;

    func_80031A4C((u8 *)arg0);
    if (arg0->f0D != 0) {
        func_80031A4C(PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x48))); /* PS1-layout */
    }
    i = 0;
    do {
        func_80031988(PS1_P(u8, D_801162E0[i]));
        i++;
    } while (i < 7);
}

extern u32 D_801154E0[];

/* Calls D_801154E0[f3](rec). */
void func_80101EB4(ObjHdr *h) {
    StgFx *arg0 = (StgFx *)h;
    PS1_FN(StgFxFn, D_801154E0[arg0->f3])(arg0);
}

extern u32 D_80115500[];

/* Runs the state handler of a stage record: calls the function that the table D_80115500 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80101EF0(StgFx *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_80115500[obj->f08])(obj);
}

s32 func_80042238(u8 *);
extern s16 D_800C1CA4[];
extern s16 D_800C1CA6;
extern s16 D_800C1CA8;
extern s16 D_800C1CAA;
extern s32 D_801154BC[3];
extern u8 D_801154C8[];
extern u8 D_801154D4[];
void func_80102368(StgRec *arg0);

/* Setup of a stage entry object (the same body as st0e func_80109DEC and the twins in st13 and st14): sets the matrix at +0x18 to a scale of 0x1000, turns it by the
 * heading f0F (RotMatrixYXZ) and registers the object (func_8002F9C4). In the stages 0xE, 0x14 and 0x13 it either marks the object as used (f05 low nibble set, or the saved
 * flag D_800C1CA4 set: state 0, f38.y set to -0x181 or -1, f0E = 8) or, when the player stands on the object's x and z, puts the player at the object (position, saved
 * position, heading + 0x800), starts the effect func_80048EA4 with sound 0x176, sets f0E = 8, f09 = 2 and D_800C1CA4 = 1 (not when the player kind is already 3). In the other
 * stages it picks the table by the sign of f0F and applies the saved offsets D_800C1CAA, CA6 and CA8 to f38.y. The object is unidentified, so it keeps its address name. */
void func_80101F2C(StgRec *obj) {
    PL_WORK *pl;
    u8 *p2c;
    s16 w; /* narrow copy of D_800C1CAA: loaded once and stored from the same register */
    s32 v;
    s16 w2; /* matching form: narrow copy of v for the halfword store, which keeps the load sign-extended and the store from a second register */
    /* unused frame slot shared with the sibling functions st0e:func_80109DEC, st13:func_80105A5C (in other stage overlays): the same 72 B frame, registers saved at sp+48/52/56/60/64/68, unused local area sp+16..47 */
    s32 pad[4]; /* matching form: unused, gives the original's 0x48-byte frame */
    s16 x; /* the compared x, stored back as it is; matching form: a halfword, widening it changes 17 listing lines, the register choices and the frame (0x48 to 0x40) */
    s32 ux; /* the second copy reloads x as an unsigned halfword: the (u16) casts keep that load (also for y and z) */
    s16 *flag;
    s32 y;
    s32 z;
    u8 *pos;

    /* matching form: the matrix at 0x18 is set through words; equivalent named matrix-component stores change 43 listing lines and grow the function by 20 bytes */
    *(u32 *)((u8 *)obj + 0x18) /* PS1-layout */ = 0x1000;
    obj->f20 = 0x1000;
    obj->f28 = 0x1000;
    obj->f1C = 0;
    obj->f24 = 0;
    obj->f2C = 0;
    obj->f30 = 0;
    obj->f34 = 0;
    /* matching form: the two halfword clears repeat part of the word clears above; dropping them changes 36 listing lines and shrinks the function by 8 bytes */
    *(s16 *)((u8 *)obj + 0x30) = 0; /* PS1-layout */
    *(s16 *)((u8 *)obj + 0x34) = 0; /* PS1-layout */
    obj->f00 |= 6;
    *(s16 *)((u8 *)obj + 0x32) = (s32)((u32)obj->f0F << 0x18) >> 0x14; /* PS1-layout */
    RotMatrixYXZ((SVECTOR *)((u8 *)obj + 0x30) /* PS1-layout */, (MATRIX *)((u8 *)obj + 0x18) /* PS1-layout */);
    pl = (PL_WORK *)D_800B51B0;
    p2c = (u8 *)obj + 0x2C; /* PS1-layout: f2C and the halfword at +0x32 */
    if (Game_stage[0] == 0xE) {
        func_8002F9C4((u8 *)obj, NULL);
    } else {
        func_8002F9C4((u8 *)obj, (u8 *)obj + 0xC); /* PS1-layout */
    }
    obj->f0B = obj->f0D;
    if (Game_stage[0] == 0xE || Game_stage[0] == 0x14 || *(u16 *)Game_stage /* PS1-layout: the original reads this test as a halfword */ == 0x13) {
        obj->f10 = (s32)PS1_A(D_801154C8);
        if ((obj->f05 & 0xF) != 0 || *(flag = D_800C1CA4) /* matching form: the address stays in a register for the store at the end of the success path */ != 0) {
            obj->f09 = 0;
            obj->state = 0;
            if (Game_stage[0] == 0xE) {
                obj->f38.y = -0x181;
            } else if (Game_stage[0] == 0x14) { /* matching form: the two stages keep separate arms; one test of both folds to a range test */
                obj->f38.y = -1;
            } else if (Game_stage[0] == 0x13) {
                obj->f38.y = -1;
            }
            obj->f0E = 8;
        } else {
            x = obj->f38.x;
            if (x == pl->pos.x && obj->f38.z == pl->pos.z) {
                pl->pos.x = x;
                pl->savedPos.x = x;
                y = (u16)obj->f38.y; /* kept as written: cast `(u16)` removed: 1 differing line */
                pl->pos.y = y;
                pl->savedPos.y = y;
                z = (u16)obj->f38.z; /* kept as written: cast `(u16)` removed: 1 differing line */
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
                pos = (u8 *)&obj->f38;
                pl->f09 = 1;
                pl->fBD |= 0x10;
                ux = (u16)obj->f38.x; /* kept as written: cast `(u16)` removed: 1 differing line */
                pl->pos.x = ux;
                pl->savedPos.x = ux;
                y = (u16)obj->f38.y; /* kept as written: cast `(u16)` removed: 1 differing line */
                pl->pos.y = y;
                pl->savedPos.y = y;
                z = (u16)obj->f38.z; /* kept as written: cast `(u16)` removed: 1 differing line */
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
                obj->f0E = 8;
                obj->f09 = 2;
                *(u32 *)p2c = func_80048EA4(pos, D_801154BC, 0, 0xFFFF);
                func_8001A050(0x176, (StgPos *)pos);
                *flag = 1;
            } else {
                obj->f09 = 0;
                obj->state = 0;
                if (Game_stage[0] == 0xE) {
                    obj->f38.y = -0x181;
                } else if (Game_stage[0] == 0x14) { /* matching form: separate arms, as above */
                    obj->f38.y = -1;
                } else if (Game_stage[0] == 0x13) {
                    obj->f38.y = -1;
                }
                obj->f0E = 8;
                D_800C1CA4[0] = 1;
            }
        }
    } else {
        if ((s8)obj->f0F == 0) {
            obj->f10 = (s32)PS1_A(D_801154C8);
        } else {
            obj->f10 = (s32)PS1_A(D_801154D4);
        }
        obj->f09 = 0;
        obj->state = 0;
        if ((obj->f05 & 0xF) == 2) {
            w = D_800C1CAA;
            if (w != 0) {
                *(u32 *)p2c = obj->f38.y;
                obj->f38.y = w;
                obj->f05 = 0x11;
            } else {
                *(u32 *)p2c = obj->f38.y;
            }
        } else {
            *(u32 *)p2c = obj->f38.y;
            v = (obj->f0B == 0) ? D_800C1CA6 : D_800C1CA8;
            w2 = v;
            if (v != 0) {
                obj->f38.y = w2;
                obj->f05 = (obj->f05 & 0xF0) | 2;
            }
        }
    }
    obj->f08 = 1; /* matching form: stored before the colour word, which gives the constants the original registers */
    obj->f40 = 0x2C808080;
    obj->f0D = 0x78;
    func_80102368(obj);
}

void func_80051B68(u8 *, s32, s32, u32);
extern u32 D_8011550C[];

/* Calls D_8011550C[f09](rec), then func_80051B68(rec, 5, -1, 0). */
void func_80102368(StgRec *arg0) {
    PS1_FN(StgFn, D_8011550C[arg0->f09])(arg0);
    func_80051B68((u8 *)arg0, 5, -1, 0);
}

/* Hands the record `rec` back to the 0x50-byte actor pool at D_800BF118: one call of func_80031A4C, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_801023C4(StgRec *rec) {
    func_80031A4C((u8 *)rec);
}

extern u32 D_80098A58;
s32 func_80053A08(s32, s32);
/*
 * Per-frame step of a stage object the player can open or enter (the body tests the stage number, 0xE, 0x13 or 0x14, and scene flags 0x49, 0x6B and 0x64B;
 * whether it is a door is a guess). State +0x0A 0 waits: the player's heading rot.y has to lie between the object's heading
 * (the halfword at +0x32) + 0x620 and + 0x9E0 and the player has to be bound to the object (f184 holds its address); then the state goes to 1, the player's
 * binding is cleared, bit 6 of its byte +0xBD is set and a sound request goes out (0x13 in stages 0xE and 0x14, 0x17 when the byte +0x05 is 0, else 6 unless
 * flag 0x49 is set). State 1 reads D_80098A58 (as 0 when flag 0x49 is set): with a non-negative value whose low byte is 0 and func_80042238(player) true it
 * starts the use animation (sound 0x178, the byte +0x0E set to +-0xC or 4/0xC and the sub-state +0x09 to 1, 2 or 5, and for +0x05 & 0xF == 2 it
 * puts the player in mode 3 with its position saved at +0x428..+0x442); otherwise it clears bit 6 of the player's +0xBD and goes back to state 0.
 * The same function as st13's func_80105F14 (identical asm: tools/families.py). */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_801023E4(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    u8 *p2c = (u8 *)obj + 0x2C; /* PS1-layout: the halfword at +0x32 */
    s32 msg_flags;
    s32 heading_sfx; /* matching form: one local for the heading and for the sound number (separate locals change the temporaries of the player copy: 12 listing lines) */
    StgPos *snd_pos;
    s32 phase;
    s32 dir;
    s32 fix_x;

    if (Game_stage[0] != 0x13 || Sce_flag_test(0x64B) == 0) {
        if (obj->state == 1 || Sce_flag_test(0x49) == 0) {
            msg_flags = D_80098A58;
        } else {
            msg_flags = 0;
        }
        if (obj->state == 0) {
            heading_sfx = *(s16 *)(p2c + 6); /* PS1-layout */
            if (((heading_sfx + 0x620) & 0xFFF) < pl->rot.y && pl->rot.y < ((heading_sfx + 0x9E0) & 0xFFF) && pl->f184 == PS1_A(obj)) {
                obj->state = 1;
                pl->f184 = 0;
                pl->fBD |= 0x40;
                if (Game_stage[0] == 0xE || Game_stage[0] == 0x14) {
                    func_80053A08(0, 0x13);
                    return;
                }
                if (obj->f05 == 0) {
                    func_80053A08(0, 0x17);
                    return;
                }
                if (Sce_flag_test(0x49) == 0) {
                    func_80053A08(0, 6);
                }
            }
        } else if (msg_flags >= 0) {
            if ((msg_flags & 0xFF) == 0) {
                if (func_80042238((u8 *)pl) == 0) {
                    return;
                }
                if (Game_stage[0] == 0xE || Game_stage[0] == 0x14 || *(u16 *)Game_stage /* PS1-layout: the original reads this test as a halfword */ == 0x13) {
                    obj->f09 = 1;
                    obj->f0D = -0x61;
                    dir = *(s8 *)&obj->f0E; /* matching form: the signed byte loaded into a local (a direct negate of the view loads it unsigned) */
                    obj->f0E = -dir;
                    func_8001A050(0x178, &obj->f38);
                    return;
                }
                if (Sce_flag_test(0x49) != 0) {
                    heading_sfx = 0x178;
                    if ((obj->f05 & 0xF) == 2) {
                        func_80042238((u8 *)pl);
                        pl->kind = 3;
                        pl->f09 = 1;
                        pl->savedPos.x = pl->pos.x;
                        pl->fBD |= 0x10;
                        pl->savedPos.y = pl->pos.y;
                        pl->savedRot.x = 0;
                        pl->savedRot.z = 0;
                        pl->f448 = 0;
                        pl->savedPos.z = pl->pos.z;
                        /* matching form: the x word is computed before the heading is copied; computing it in place changes 6 listing lines (temporaries of the copies) */
                        fix_x = (u32)(s32)pl->savedPos.x << 0x10;
                        pl->savedRot.y = pl->rot.y;
                        pl->savedFix.x = fix_x;
                        pl->savedFix.y = (s32)((u32)(s32)pl->savedPos.y << 0x10);
                        pl->savedFix.z = (s32)((u32)(s32)pl->savedPos.z << 0x10);
                        heading_sfx = 0x176;
                        if ((obj->f05 & 0xF0) != 0) {
                            if (Sce_flag_test(0x6B) != 0) {
                                obj->f0E = 4;
                                obj->f09 = 2;
                                pl->savedRot.y = 0x7FF;
                                func_8001A050(0x176, &obj->f38);
                                return;
                            }
                            obj->f0E = 0xC;
                            func_8001DA8C(0x6B);
                            func_80053A08(0, 0x13);
                            obj->f09 = 5;
                            pl->savedRot.y = 0x7FF;
                            return;
                        }
                        snd_pos = &obj->f38;
                        obj->f0E = 0xC;
                        phase = 2;
                    } else {
                        snd_pos = &obj->f38;
                        *(s8 *)&obj->f0E = -0xC;
                        phase = 1;
                    }
                    obj->f09 = phase;
                    func_8001A050(heading_sfx, snd_pos);
                    return;
                }
            }
            pl->fBD &= 0xBF;
            obj->state = 0;
        }
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_801011D4", func_801023E4);
#endif

extern u8 D_800B526D;
/*
 * A per-frame step of a stage object that slides vertically (st13): the object's y (the halfword at +0x3A of f38) moves by the signed step f0E each frame.
 * Stages 0xE, 0x14 and 0x13 run a fixed number of frames (the counter f0D counts down to 0x30) and then play the sound 0xA and switch the object to
 * phase 3. Every other stage moves toward the limit in f2C: when the distance reaches 0x2E0 (first phase, f05 high nibble clear) or the limit is crossed
 * (later phases), the y is clamped back, the player's 0x40 flag in D_800B526D is cleared, the state clears and the sound 0x179 plays at the object.
 * The first-phase end also stores the y in D_800C1CA6 or D_800C1CA8 (by f0B); the later-phase end clears D_800C1CAA. The owner object is not known, so the name stays.
 * Argument: the object record. No return value.
 * The same function as st13's func_80106248 (identical asm: tools/families.py). */
void func_80102718(StgRec *obj) {
    s32 dist;
    s32 new_y;
    s16 step; /* s16: the signed step is loaded as lbu + sll/sra 24 only through a halfword temp */

    /* PS1-layout: the object's y (f38.y) is read and written as the unsigned halfword at +0x3A, as in func_80106408 */
    if (Game_stage[0] == 0xE || Game_stage[0] == 0x14 || *(u16 *)Game_stage /* PS1-layout: the original reads this test as a halfword */ == 0x13) {
        if (obj->f0D != 0x30) {
            /* kept as written: cast `(s8)` removed changes 23 lines (448 -> 440 B) */
            *(u16 *)((u8 *)obj + 0x3A) += (s8)obj->f0E; /* PS1-layout */
            obj->f0D--;
            return;
        }
        func_80017C30(0xA);
        obj->f09 = 3;
        return;
    }
    step = obj->f0E;
    step = (s8)step; /* kept as written: cast `(s8)` removed changes 29 lines (448 -> 440 B) */
    new_y = *(u16 *)((u8 *)obj + 0x3A) + step; /* PS1-layout */
    *(u16 *)((u8 *)obj + 0x3A) = new_y; /* PS1-layout */
    if (!(obj->f05 & 0xF0)) {
        dist = (s16)new_y; /* kept as written: cast `(s16)` removed changes 10 lines (448 -> 444 B) */
        dist = dist - (s32)obj->f2C;
        if ((dist < 0 ? -dist : dist) >= 0x2E0) {
            *(u16 *)((u8 *)obj + 0x3A) = obj->f2C - 0x2E0; /* PS1-layout */
            obj->f09 = 0;
            D_800B526D &= 0xBF;
            obj->state = 0;
            func_8001A050(0x179, &obj->f38);
            obj->f05 = (obj->f05 & 0xF0) | 2;
            if (obj->f0B == 0) {
                D_800C1CA6 = *(u16 *)((u8 *)obj + 0x3A); /* PS1-layout */
                return;
            }
            D_800C1CA8 = *(u16 *)((u8 *)obj + 0x3A); /* PS1-layout */
        }
    } else {
        if ((s32)obj->f2C >= (s16)new_y) {
            *(u16 *)((u8 *)obj + 0x3A) = (new_y + 0x10) + (new_y - (s32)obj->f2C); /* PS1-layout */
            obj->f09 = 0;
            D_800B526D &= 0xBF;
            obj->state = 0;
            func_8001A050(0x179, &obj->f38);
            obj->f05 = (obj->f05 & 0xF0) | 2;
            D_800C1CAA = 0;
        }
    }
}

void func_80042314(u8 *);
extern u16 D_800B55EA;
extern s32 D_800B55DC;
extern s16 D_800B5206[];
/*
 * A ramp step of a stage object (st13; the same code as st0e's func_8010A798 and st14's func_801028D8): the position's y (f38.y) moves by the signed step f0E each frame
 * toward the limit in f2C. Stages 0xE, 0x14 and 0x13 also move the player's counter (Player_work +0x43A, mirrored shifted up 16 into +0x42C); the other stages move
 * the globals D_800B55EA / D_800B55DC instead. On reaching the limit the player is released (func_80042314, the 0x40 flag of +0xBD or D_800B526D), the state clears and
 * the sound 0x177 plays at the object. Once the game is past the first phase (f05 high nibble set) the step only runs while the heading D_800B5206 is 0x7FF and ends by
 * distance (0x460) instead of at the limit, remembering the position in D_800C1CAA.
 * PS1-layout: Player_work +0x42C / +0x43A have no named fields, and the object's y is read and written as a plain halfword at +0x3A (the named f38.y lets cc1 hoist
 * the D_800B55EA load above the store; the halfword view keeps the original's order).
 * The same function as st13's func_80106408 (identical asm: tools/families.py). */
void func_801028D8(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    u32 *p2c = &arg0->f2C;
    s32 d;

    if (Game_stage[0] == 0xE || Game_stage[0] == 0x14 || *(u16 *)Game_stage /* PS1-layout: the original reads this test as a halfword */ == 0x13) {
        arg0->f38.y += (s8)arg0->f0E; /* (s8) needed: the step is signed; without it 35 lines differ, 676 -> 668 B */
        *(s32 *)((u8 *)pl + 0x42C) = (*(u16 *)((u8 *)pl + 0x43A) = *(u16 *)((u8 *)pl + 0x43A) + (s8)arg0->f0E) << 16; /* PS1-layout */
        if (*(s16 *)((u8 *)arg0 + 0x3A) >= (s32)*p2c) { /* PS1-layout */
            func_80042314((u8 *)pl);
            pl->fBD &= 0xBF;
            *(s16 *)((u8 *)arg0 + 0x3A) = *p2c; /* PS1-layout */
            arg0->f09 = 0;
            arg0->state = 0;
            func_8001A050(0x177, &arg0->f38);
        }
    } else if (!(arg0->f05 & 0xF0)) {
        /* (s8) needed: without it 35 lines differ, 676 -> 668 B */
        *(s16 *)((u8 *)arg0 + 0x3A) += (s8)arg0->f0E; /* PS1-layout */
        D_800B55DC = (D_800B55EA += (s8)arg0->f0E) << 16;
        if (*(s16 *)((u8 *)arg0 + 0x3A) >= (s32)*p2c) { /* PS1-layout */
            func_80042314((u8 *)pl);
            arg0->f09 = 0;
            D_800B526D &= 0xBF;
            arg0->state = 0;
            arg0->f05 = (arg0->f05 & 0xF0) | 1;
            func_8001A050(0x177, &arg0->f38);
            if (arg0->f0B == 0) {
                D_800C1CA6 = 0;
                return;
            }
            D_800C1CA8 = 0;
        }
    } else {
        if (D_800B5206[0] == 0x7FF) {
            /* (s8) needed: without it 22 lines differ, 676 -> 668 B */
            *(s16 *)((u8 *)arg0 + 0x3A) += (s8)arg0->f0E; /* PS1-layout */
            D_800B55DC = (D_800B55EA += (s8)arg0->f0E) << 16;
        }
        d = *(s16 *)((u8 *)arg0 + 0x3A) - (s32)arg0->f2C; /* PS1-layout */
        if ((d < 0 ? -d : d) >= 0x460) {
            func_80042314((u8 *)pl);
            arg0->f09 = 0;
            D_800B526D &= 0xBF;
            arg0->state = 0;
            D_800C1CAA = *(u16 *)((u8 *)arg0 + 0x3A); /* PS1-layout */
            arg0->f05 = (arg0->f05 & 0xF0) | 1;
            func_8001A050(0x177, &arg0->f38);
        }
    }
}

/* The request record at D_800C3558 (PS1-layout, the same bytes as st0d's St0dReq). */
typedef struct {
    u8 pad00[0x15];
    s8 b15;      /* 0x15, D_800C356D */
    u8 pad16[0x2];
    u8 b18;      /* 0x18, D_800C3570 */
    u8 b19;      /* 0x19, D_800C3571 */
} St13Req;
PS1_LAYOUT(St13Req, 0x1A);
extern u8 D_800C3558[];
extern s8 D_800C356C;
extern s16 D_800C3560[];
extern s16 D_800C3562[];
extern s16 D_800C3564[];
extern s16 D_800C356A[];
/* D_800C356C = 1; func_8001A050(0x179, &f38). Then D_800C356E, D_800C356F, D_800C3560[0], D_800C3562[0], D_800C3564[0], D_800C356A[0] by Game_stage[0]:
 * 0xE: 0xC, 0, 0xBEC, -1, 0x13FD, 0. 0x14: 0xB, 2, -0x200, -0x101, -0x271, 0.
 * else if the signed byte D_800C1B8B[0] != 0: 0x13, 0xC, 0, -1, -0x1C0, 0x800. Otherwise: 0xA, 0, -0x1A00, -0x601, 0x17E0, 0.
 * Then the request at D_800C3558 gets b19 = 0xFF, b15 = 0, b18 = 2; f09++. */
void func_80102B7C(StgRec *arg0) {
    St13Req *req = (St13Req *)D_800C3558;

    D_800C356C = 1;
    func_8001A050(0x179, &arg0->f38);
    if (Game_stage[0] == 0xE) {
        D_800C356E = 0xC;
        D_800C3560[0] = 0xBEC;
        D_800C3562[0] = -1;
        D_800C356F = 0;
        D_800C3564[0] = 0x13FD;
        D_800C356A[0] = 0;
    } else if (Game_stage[0] == 0x14) {
        D_800C356E = 0xB;
        D_800C356F = 2;
        D_800C3560[0] = -0x200;
        D_800C3562[0] = -0x101;
        D_800C3564[0] = -0x271;
        D_800C356A[0] = 0;
    } else if ((s8)D_800C1B8B[0] != 0) {
        D_800C356E = 0x13;
        D_800C356F = 0xC;
        D_800C3562[0] = -1;
        D_800C3564[0] = -0x1C0;
        D_800C3560[0] = 0;
        D_800C356A[0] = 0x800;
    } else {
        D_800C356E = 0xA;
        D_800C3560[0] = -0x1A00;
        D_800C3562[0] = -0x601;
        D_800C356F = 0;
        D_800C3564[0] = 0x17E0;
        D_800C356A[0] = 0;
    }
    req->b19 = 0xFF;
    req->b15 = 0;
    req->b18 = 2;
    arg0->f09 = arg0->f09 + 1;
}

extern s16 D_80098A72[];
/* If D_800C356C == 2 and D_80098A72[0] == 0: D_800C356C++, func_80042314(D_800B51B0). */
void func_80102D04(StgRec *arg0) {
    if (D_800C356C == 2 && D_80098A72[0] == 0) {
        D_800C356C += 1;
        func_80042314(D_800B51B0);
    }
}

/* If D_80098A58 & 0x08000000 is clear: f0E = 4, f09 = 2, func_8001A050(0x176, &f38), func_80053A08(0, 0x1B). */
void func_80102D5C(StgRec *arg0) {
    if (!(D_80098A58 & 0x08000000)) {
        arg0->f0E = 4;
        arg0->f09 = 2;
        func_8001A050(0x176, &arg0->f38);
        func_80053A08(0, 0x1B);
    }
}

extern u32 D_80115524[];

/* Runs the state handler of a stage record: calls the function that the table D_80115524 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80102DB4(StgFx *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_80115524[obj->f08])(obj);
}

void func_80102E88(StgRec *arg0);
/* Init: the matrix at +0x18 gets 0x1000 in the words at +0x18, +0x20, +0x28 and 0 in the words at +0x1C, +0x24, +0x2C, +0x30, +0x34; the halfwords at +0x30, +0x32, +0x34 = 0; byte 0 |= 6.
 * RotMatrixYXZ(vector at +0x30, matrix at +0x18); func_8002F9C4(rec, rec + 3); f08 = 1, f09 = 0; word +0x40 = 0x2C808080; func_80102E88(rec). */
void func_80102DF0(StgRec *r) {
    u8 *b = (u8 *)r; /* PS1-layout */
    *(u32 *)(b + 0x18) = 0x1000;
    *(u32 *)(b + 0x1C) = 0;
    *(u32 *)(b + 0x20) = 0x1000;
    *(u32 *)(b + 0x24) = 0;
    *(u32 *)(b + 0x28) = 0x1000;
    *(u32 *)(b + 0x2C) = 0;
    *(u32 *)(b + 0x30) = 0;
    *(u32 *)(b + 0x34) = 0;
    *(u16 *)(b + 0x30) = 0;
    *(u16 *)(b + 0x32) = 0;
    *(u16 *)(b + 0x34) = 0;
    *b |= 6;
    RotMatrixYXZ((SVECTOR *)(b + 0x30), (MATRIX *)(b + 0x18));
    func_8002F9C4(b, b + 3);
    *(u8 *)(b + 8) = 1;
    *(u8 *)(b + 9) = 0;
    *(u32 *)(b + 0x40) = 0x2C808080;
    func_80102E88(r);
}

extern u32 D_80115530[];

/* Runs the state handler of a stage record: calls the function that the table D_80115530 holds at the record's byte f09 (offset 0x09), with the record as its argument. */
void func_80102E88(StgRec *obj) {
    PS1_FN(StgFn, D_80115530[obj->f09])(obj);
}

/* Hands the record `rec` back to the 0x50-byte actor pool at D_800BF118: one call of func_80031A4C, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_80102EC4(StgRec *rec) {
    func_80031A4C((u8 *)rec);
}

extern s8 D_800B5226;
extern u32 D_800B5270;
/* If D_800B5226 != 0 and D_800B5270 equals this record's address: f09 = 1, f03 = 2, func_8001A050(0x113, &f38), func_8002F9C4(rec, &f03), f0D = 0x1E. Always func_80051B68(rec, 5, -1, 0). */
void func_80102EE4(StgRec *arg0) {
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

void func_8010D9F8(s32, s32, s32, void *);
void func_80052528(s32 arg0);
/* If f0D != 0: f0D--, func_80051B68(rec, 5, -1, 0), return.
 * Otherwise 16 calls of func_8010D9F8(0, kind, 1, &p) with p starting at f38 (y - 0x301): four diagonal runs from f38, each stepping x and z by 0x3E (the first two steps of each run move x and z: -x/-z, then +x/+z, -x/+z, +x/-z for the four runs; the third and fourth step of a run move only x). Kinds per run: 4,5,6,6 / 6,5,4,6 / 5,6,6,4 / 6,4,5,4.
 * Then func_80052528(rec); if f05 != 0 func_8001DA8C(0x60C); f08 = 2; func_8001A050(0x114, &f38). */
void func_80102F6C(StgRec *arg0) {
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

extern u32 D_80115524[];

/* Runs the state handler of a stage record: calls the function that the table D_80115524 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_801032A4(StgFx *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_80115524[obj->f08])(obj);
}

/* Empty handler; its arguments are unused and it makes no calls.
 * The owning object is unidentified. */
void func_801032E0(StgFx *unused) {}

extern u32 D_80115538[];

/* Per-frame step of an effect record (StgFx): runs the state handler D_80115538[f08], then builds the matrix at +0x18 from the
 * rotation at +0x30 and scales it by 0x1000 (unit scale). */
void func_801032E8(StgFx *fx) {
    VECTOR scale;
    MATRIX *mat;

    PS1_FN(StgFxFn, D_80115538[fx->f08])(fx);
    mat = (MATRIX *)((u8 *)fx + 0x18) /* PS1-layout */;
    RotMatrixYXZ((SVECTOR *)((u8 *)fx + 0x30) /* PS1-layout */, mat);
    scale.vx = 0x1000;
    scale.vy = 0x1000;
    scale.vz = 0x1000;
    ScaleMatrix(mat, &scale);
}

s32 func_80048D08(s32 arg0, s16 *arg1);
/* Clears the halfwords at +0x30..+0x34, ORs 6 into f00 (bits 1 and 2), calls func_8002F9C4 with &f03, sets f08 = 1, f40 = 0x2C808080,
 * f0D = 0x28, f09 = 0 and f0E = 0x78, then calls func_8003AC9C(func_80048D08(2, spawn_pos), key) with a fixed position and key
 * chosen by f0C (0: key 0x61302, otherwise 0x61402). */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with a comment that justifies the code by the compiler's output (D10) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_8010335C(StgFx *h) {
    StgRec *rec = (StgRec *)h;
    s16 spawn_pos[3];

    *(s16 *)((u8 *)rec + 0x30) = 0; /* PS1-layout */
    *(s16 *)((u8 *)rec + 0x32) = 0; /* PS1-layout */
    *(s16 *)((u8 *)rec + 0x34) = 0; /* PS1-layout */
    rec->f00 |= 6;
    func_8002F9C4((u8 *)rec, &rec->f03);
    rec->f08 = 1; /* matching form: stored before the colour word, which gives the constants the original registers and scheduling */
    rec->f40 = 0x2C808080;
    rec->f0D = 0x28;
    rec->f09 = 0;
    rec->f0E = 0x78;
    if (rec->f0C == 0) {
        spawn_pos[0] = -0x900;
        spawn_pos[1] = -0x12B;
        spawn_pos[2] = -0x2300;
        func_8003AC9C(func_80048D08(2, spawn_pos), 0x61302);
    } else {
        spawn_pos[0] = -0x1700;
        spawn_pos[1] = -0x2AB;
        spawn_pos[2] = -0x2300;
        func_8003AC9C(func_80048D08(2, spawn_pos), 0x61402);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_801011D4", func_8010335C);
#endif

extern u32 D_80115544[];

/* Runs the state handler of a stage record: calls the function that the table D_80115544 holds at the record's byte f09 (offset 0x09), with the record as its argument. */
void func_8010343C(StgFx *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_80115544[obj->f09])(obj);
}

s32 func_800302E4(u8 *, u8 *);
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

/* The halfword at f34 = (f34 - 0x50) & 0xFFF; if it is now at most 0xC00: f34 = 0xC00, f09 = 2. */
void func_801035A8(StgRec *arg0) {
    s16 temp_v0;

    temp_v0 = (*(u16 *)&arg0->f34 - 0x50) & 0xFFF;
    *(u16 *)&arg0->f34 = temp_v0;
    if (temp_v0 < 0xC01) {
        *(u16 *)&arg0->f34 = 0xC00U;
        arg0->f09 = 2;
    }
}

/* Empty handler; its arguments are unused and it makes no calls.
 * The owning object is unidentified. */
void func_801035DC(StgRec *unused) {}

/* func_80031A4C(rec). */
void func_801035E4(StgFx *h) {
    u8 *arg0 = (u8 *)h;
    func_80031A4C(arg0);
}

/* Empty handler; its arguments are unused and it makes no calls.
 * The owning object is unidentified. */
void func_80103604(StgFx *unused) {}

typedef void StgU8Fn(u8 *);
extern u32 D_80115550[];

/* Calls D_80115550[f08](rec). Then RotMatrixYXZ with a zero rotation vector on the matrix at +0x18, and ScaleMatrix with the vector (0x1000, f2C, 0x1000). */
void func_8010360C(StgFx *h) {
    StgRec *arg0 = (StgRec *)h; /* PS1-layout */
    SVECTOR rot;
    VECTOR scale;
    MATRIX *m;

    PS1_FN(StgU8Fn, D_80115550[arg0->f08])((u8 *)arg0);
    m = (MATRIX *)((u8 *)arg0 + 0x18) /* PS1-layout */;
    rot.vx = 0;
    rot.vy = 0;
    rot.vz = 0;
    RotMatrixYXZ(&rot, m);
    scale.vx = 0x1000;
    scale.vy = arg0->f2C;
    scale.vz = 0x1000;
    ScaleMatrix(m, &scale);
}

/* Init: the matrix at +0x18 diagonal words 0x1000 (f18, f20, f28), f1C, f24, f30, f34 = 0, f2C = 0x1000; f00 |= 6; func_8002F9C4(rec, &f03); f08 = 1, f09 = 0, state = 0, f40 = 0x2C808080. */
void func_80103694(u8 *arg0) {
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

extern u32 D_8011555C[];

/* Reached through D_80115550 as a u8 * handler: the record is viewed in place; a StgRec * local copy of the parameter gives 3 differing lines. */
/* Step of a stage object (kind not shown; r is the record): when the word at +0x48 is non-zero it sets f09 to 1, then fires
 * func_800341BC (0x3C) from the position f38 lowered by 0x28 in y and 0x80 in z, runs the state handler D_8011555C[f09] and
 * clears the word at +0x48. */
void func_80103718(u8 *obj) {
    StgPos spot;
    u32 *flag_word = (u32 *)(obj + 0x48); /* PS1-layout */

    if (*flag_word != 0) {
        ((StgRec *)obj)->f09 = 1;
    }
    spot = ((StgRec *)obj)->f38;
    spot.y -= 0x28;
    spot.z -= 0x80;
    func_800341BC((u8 *)&spot, 0x3C, 0, 0xC000, ((StgRec *)obj)->f01, (u8 *)flag_word, 0x04000000, 0, 0x80);
    PS1_FN(StgFn, D_8011555C[((StgRec *)obj)->f09])((StgRec *)obj);
    *flag_word = 0;
}

/* Hands the record `rec` back to the 0x50-byte actor pool at D_800BF118: one call of func_80031A4C, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_801037E8(u8 *rec) {
    func_80031A4C(rec);
}

/* Empty handler; its arguments are unused and it makes no calls.
 * The owning object is unidentified. */
void func_80103808(StgRec *unused) {}

/* For f05 of 0, 1 or 2 takes scene flag 0x605, 0x606 or 0x604: if it is clear, plays sound 0x11E at f38; then sets it. Then sets f2C to
 * 0x10, f09 to 2 and f0B to 0x80. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_80103810(StgRec *rec) {
    u32 *p = &rec->f2C;
    u8 k = rec->f05;

    if (k == 0) {
        if (Sce_flag_test(0x605) == 0) {
            func_8001A050(0x11E, &rec->f38);
        }
        func_8001DA8C(0x605);
    } else if (k == 1) {
        if (Sce_flag_test(0x606) == 0) {
            func_8001A050(0x11E, &rec->f38);
        }
        func_8001DA8C(0x606);
    } else if (k == 2) {
        if (Sce_flag_test(0x604) == 0) {
            func_8001A050(0x11E, &rec->f38);
        }
        func_8001DA8C(0x604);
    }
    *p = 0x10;
    rec->f09 = 2;
    rec->f0B = 0x80;
}
#else
INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_801011D4", func_80103810);
#endif

void func_8001DCD0(u32 arg0);
/* If f0B != 0: f0B--, return. Otherwise word +0x2C = 0x1000, f09 = 0, then func_8001DCD0(0x605) if f05 == 0, 0x606 if f05 == 1, 0x604 if f05 == 2. */
void func_801038E0(StgRec *r) {
    u32 t;

    if (r->f0B != 0) {
        r->f0B--;
        return;
    }
    t = r->f05;
    *(s32 *)((u8 *)r + 0x2C) = 0x1000; /* PS1-layout */
    r->f09 = 0;
    if (t == 0) {
        func_8001DCD0(0x605);
    } else if (t == 1) {
        func_8001DCD0(0x606);
    } else if (t == 2) {
        func_8001DCD0(0x604);
    }
}

extern u32 D_80115568[];

/* Calls D_80115568[f08](h); then rebuilds the matrix at +0x18 with RotMatrixYXZ from the rotation (0, 0x400, 0) and ScaleMatrix with (0x1000, f2C, 0x1000). */
void func_80103950(StgFx *h) {
    SVECTOR rot;
    VECTOR scale;
    MATRIX *m;

    PS1_FN(StgU8Fn, D_80115568[h->f08])((u8 *)h);
    m = (MATRIX *)((u8 *)h + 0x18) /* PS1-layout */;
    rot.vx = 0;
    rot.vy = 0x400;
    rot.vz = 0;
    RotMatrixYXZ(&rot, m);
    scale.vx = 0x1000;
    scale.vy = h->f2C;
    scale.vz = 0x1000;
    ScaleMatrix(m, &scale);
}

void func_80103B10(u8 *h);
/* Stg_obj_init_child: first-mode handler of a stage record (obj), reached through the overlay's handler table. Sets the words +0x18, +0x20 and +0x28 to 0x1000 and
 * +0x1C, +0x24, +0x30 and +0x34 to 0, and sets the word +0x2C to 0 and, later in the function, to 0x1000 through a saved pointer (the original
 * stores through a pointer); ORs 6 into the flags byte f00, calls func_8002F9C4(obj, &f03) in stage 0xE (Game_stage[0]) and with &f0C in any other
 * stage, sets f40 = 0x2E808080, mode 1, sub-mode 0 and state 0, makes a child record with func_80031734 (which clears some of its header fields and sets its byte +6 to 3)
 * and, if there is one, initialises it: f00 = 1, type f02 = 0x16, the bytes f03, f0C..f0F, the mode and sub-mode and the state set to 0 and the position f38 set to a point the stage chooses
 * ((0x4FE, -0x256, 0xB00) in stage 0xE, (-0x100, -0xDC, 0x300) otherwise); no other field of the child is written here. The child's address is stored at obj +0x48, then
 * the overlay's next setup routine is called with obj. What the child is for is not known. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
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
    func_80103B10((u8 *)obj);
}
#else
INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_801011D4", Stg_obj_init_child);
#endif

void Moji_work_stop_all(void);
/* State step of a record: calls func_800341BC with the position f38 lowered by 0x96 and the address of +0x30. In state 0, when scene flag 0x605
 * (0x608 in stage 0xE) is set, calls Moji_work_stop_all and func_80053A08(0, 9), sets state = 1 and sets bit 6 of D_800B526D. In state 1 (while the
 * signed D_80098A58 is >= 0), when scene flag 0x608 (0x60B in stage 0xE) is set and the low byte of D_80098A58 is 0: plays sound 0x17A once (f0B);
 * then if f2C is non-zero it subtracts 0x40 from f2C and returns, otherwise it sets f08 = 2, clears bit 6 of Player_work fBD, sets scene flag 0x1E (stage 0xE)
 * or 0x27, sets f08 = 2 on the object whose address is at +0x48, calls func_80017C30(8) and returns. In every other state-1 case it clears bit 6 of
 * fBD, sets state = 0 and clears scene flag 0x608 (stage 0xE) or 0x605 (stage 0x14). */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with a comment that justifies the code by the compiler's output (D10) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_80103B10(u8 *h) {
    StgRec *rec = (StgRec *)h; /* table handler type */
    StgPos marker_pos;
    u32 flag;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    u32 *timer = &rec->f2C; /* codegen: the pointer kept in a saved register, as the original does */

    marker_pos = rec->f38;
    marker_pos.y -= 0x96;
    func_800341BC((u8 *)&marker_pos, 0x96, 0, 0x8000, rec->f01, (u8 *)rec + 0x30 /* PS1-layout */, 0x04000001, 0, 0x80);
    if (rec->state == 0) {
        flag = 0x605;
        if (Game_stage[0] == 0xE) {
            flag = 0x608;
        }
        if (Sce_flag_test(flag) != 0) {
            Moji_work_stop_all();
            func_80053A08(0, 9);
            rec->state = 1;
            D_800B526D |= 0x40;
        }
    }
    flag = 0x608;
    if (Game_stage[0] == 0xE) {
        flag = 0x60B;
    }
    if (rec->state == 1 && (s32)D_80098A58 >= 0) {
        if (Sce_flag_test(flag) != 0) {
            if ((u8)D_80098A58 == 0) {
                if (rec->f0B == 0) {
                    func_8001A050(0x17A, &rec->f38);
                    rec->f0B++;
                }
                if (*timer != 0) {
                    *timer -= 0x40;
                    return;
                }
                rec->f08 = 2;
                pl->fBD &= 0xBF;
                if (Game_stage[0] == 0xE) { /* codegen: one call per arm keeps the second store of 2 from sharing the constant, as the original does */
                    func_8001DA8C(0x1E);
                } else {
                    func_8001DA8C(0x27);
                }
                PS1_P(StgRec, *(u32 *)((u8 *)rec + 0x48))->f08 = 2; /* PS1-layout: the word at 0x48 is an object address */
                func_80017C30(8);
                return;
            }
            pl->fBD &= 0xBF;
            rec->state = 0;
            if (Game_stage[0] == 0xE) {
                func_8001DCD0(0x608);
            } else if (Game_stage[0] == 0x14) {
                func_8001DCD0(0x605);
            }
        } else { /* codegen: this arm repeats the one above, as the original does */
            pl->fBD &= 0xBF;
            rec->state = 0;
            if (Game_stage[0] == 0xE) {
                func_8001DCD0(0x608);
            } else if (Game_stage[0] == 0x14) {
                func_8001DCD0(0x605);
            }
        }
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_801011D4", func_80103B10);
#endif

/* Hands the record `rec` back to the 0x50-byte actor pool at D_800BF118: one call of func_80031A4C, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_80103D84(u8 *rec) {
    func_80031A4C(rec);
}

void func_80104058(StgRec *, s32);
void func_80104314(StgRec *arg0, u32 arg1);
extern s32 D_80115678[];
extern s32 D_80115684[];

/* By Game_stage[0] (0xE, 0x14, otherwise) it picks a flag a0 (0x1E, 0x27, 0x44), three func_8001DA8C ids s2, s3, s5 (0x609..0x60B, 0x606..0x608, 0x63E..0x640) and stores three flag ids in f2C, f30, f34 (0x52E..0x530, 0x531..0x533, 0x534..0x536).
 * If Sce_flag_test(a0) == 0: n = number of set Sce flags among f2C, f30, f34. n == 1: func_8001DA8C(s2), and on stage 0x13 when Sce_flag_test(0x4B) == 0 and D_80098A58 has no mask 0x800000: func_8001DA8C(0x4B), func_80053A08(4, 0xE), f08++. n == 2: s2, s3. n == 3: s2, s3, s5.
 * sel = D_80115678[D_800C1B61[0]] on stage 0xE, D_80115684[D_800C1B61[0]] on stage 0x14, else 0. Stage 0xE: func_80104058(rec, sel), func_80031A4C(rec). Stage 0x14: if f09 == 0, func_80104314(rec, sel), f09 = 1.
 * If the a0 flag is already set: func_80031A4C(rec). */
void func_80103DA4(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    s32 sel = 0;
    s32 n = 0;
    s32 cnt;
    u32 *flag = (u32 *)((u8 *)arg0 + 0x2C); /* PS1-layout */
    u32 a0;
    u32 s2;
    u32 s3;
    u32 s5;

    if (Game_stage[0] == 0xE) {
        a0 = 0x1E;
        s2 = 0x609;
        s3 = 0x60A;
        s5 = 0x60B;
        arg0->f2C = 0x52E;
        arg0->f30 = 0x52F;
        arg0->f34 = 0x530;
    } else if (Game_stage[0] == 0x14) {
        a0 = 0x27;
        s2 = 0x606;
        s3 = 0x607;
        s5 = 0x608;
        arg0->f2C = 0x531;
        arg0->f30 = 0x532;
        arg0->f34 = 0x533;
    } else {
        a0 = 0x44;
        s2 = 0x63E;
        s3 = 0x63F;
        s5 = 0x640;
        arg0->f2C = 0x534;
        arg0->f30 = 0x535;
        arg0->f34 = 0x536;
    }
    if (Sce_flag_test(a0) == 0) {
        if (Sce_flag_test(flag[0]) != 0) {
            n++;
        }
        if (Sce_flag_test(flag[1]) != 0) {
            n++;
        }
        if (Sce_flag_test(flag[2]) != 0) {
            n++;
        }
        cnt = n & 0xFF; /* the count is a byte: the mask is kept as the original computes it after the last test */
        if (cnt == 1) {
            func_8001DA8C(s2);
            if (Game_stage[0] == 0x13) {
                if (Sce_flag_test(0x4B) == 0 && !(D_80098A58 & 0x800000)) {
                    func_8001DA8C(0x4B);
                    func_80053A08(4, 0xE);
                    arg0->f08++;
                }
            }
        } else if (cnt == 2) {
            func_8001DA8C(s2);
            func_8001DA8C(s3);
        } else if (cnt == 3) {
            func_8001DA8C(s2);
            func_8001DA8C(s3);
            func_8001DA8C(s5);
        }
        if (Game_stage[0] == 0xE) {
            sel = D_80115678[D_800C1B61[0]];
        } else if (Game_stage[0] == 0x14) {
            sel = D_80115684[D_800C1B61[0]];
        }
        if (Game_stage[0] == 0xE) {
            func_80104058(arg0, sel);
            func_80031A4C((u8 *)arg0);
        } else if (Game_stage[0] == 0x14) {
            if (arg0->f09 == 0) {
                func_80104314(arg0, sel);
                arg0->f09 = 1;
            }
        }
    } else {
        func_80031A4C((u8 *)arg0);
    }
}

/* Calls Stg_row_spawn_walk(rec, table) (include/ovl/stgrowspawn.h): it walks the row list at address `table` and makes an object for each row of
 * kind 0x20, 0x60 or 0xE0; some rows are skipped on the scene flags numbered by f2C, f30 and f34 of `rec`. */
#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by the functest (src/pc/functest/st13_func_80108090.c, which runs this copy and its two siblings: st0e func_8010C968, st13 func_80108090, st14
 * func_80104058; identical asm under masking of the relocations, 700 bytes). The honest form measures 708 bytes against 700 (docs/hard-m7-families4.md; the register split of the skip flag and the
 * place of the 0xE0 arm). The walker is in include/ovl/stgrowspawn.h. */
void func_80104058(StgRec *rec, s32 table) {
    Stg_row_spawn_walk(rec, (u32)table);
}
#else
INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_801011D4", func_80104058);
#endif

typedef struct {
    s8 f00;
    u8 f01;
    u8 f02;
    u8 f03;
    u8 f04;
    u8 f05;
    u8 f06;
    u8 f07;
    u8 f08;
    u8 f09;
    u8 f0A;
    u8 f0B;
    u16 f0C;
    u16 f0E;
    u16 f10;
    u8 pad12[2];
} StgSpawnRow20;
PS1_LAYOUT(StgSpawnRow20, 0x14);
/* Walks the table at arg1 (rows of 0x14 bytes) until a row with f00 == -1. For each row, cls f01 == 0x20: slot from func_80031418, and 0xE0: slot from func_80031734. A non-NULL slot gets f00, f02..f05, f0C..f0F from the row (f08..f0B), and the position (rows f0C, f0E, f10). The 0x20 slot also gets f56 = row f07 << 4 and the fixed-point copies f1C, f20, f24 = pos << 16; the 0xE0 slot has the position in f38. */
void func_80104314(StgRec *arg0, u32 arg1) {
    StgSpawnRow20 *r;
    StgRec *obj;
    StgRec *obj2; /* a second local for the 0xE0 arm: with one shared local cc1 numbers the register differently (v1 vs a0) */

    r = PS1_P(StgSpawnRow20, arg1);
    if (r->f00 != -1) {
        do {
            if (r->f01 == 0x20) {
                obj = (StgRec *)func_80031418();
                if (obj != NULL) {
                    obj->f00 = r->f00;
                    obj->f02 = r->f02;
                    obj->f03 = r->f03;
                    obj->f04 = r->f04;
                    obj->f05 = r->f05;
                    obj->f56 = (u32)r->f07 << 4;
                    obj->f0C = r->f08;
                    obj->f0D = r->f09;
                    obj->f0E = r->f0A;
                    obj->f0F = r->f0B;
                    obj->pos.x = r->f0C;
                    obj->pos.y = r->f0E;
                    obj->pos.z = r->f10;
                    obj->f1C = (u32)obj->pos.x << 16;
                    obj->f20 = (u32)obj->pos.y << 16;
                    obj->f24 = (u32)obj->pos.z << 16;
                }
            } else if (r->f01 == 0xE0) {
                obj2 = (StgRec *)func_80031734();
                if (obj2 != NULL) {
                    obj2->f00 = r->f00;
                    obj2->f02 = r->f02;
                    obj2->f03 = r->f03;
                    obj2->f04 = r->f04;
                    obj2->f05 = r->f05;
                    obj2->f0C = r->f08;
                    obj2->f0D = r->f09;
                    obj2->f0E = r->f0A;
                    obj2->f0F = r->f0B;
                    obj2->f38.x = r->f0C;
                    obj2->f38.y = r->f0E;
                    obj2->f38.z = r->f10;
                }
            }
            r++;
        } while (r->f00 != -1);
    }
}

void func_80104B38(void);
extern u32 D_801159C8[];

/*
 * Per-frame step of a stage object (st14) with a state table D_801159C8 (indexed by the byte at +0x08). When the byte at +0x03
 * is 0xFF it calls func_80104B38 and func_80031A4C(obj) and returns. Otherwise it runs the state handler and, unless scene flag
 * 0x7B0 is set, sets the colour word at +0x40: it projects three points (the player's D_800B51C4, an edge point at (-0x200, 0, 0)
 * turned by the angle at +0x0C and moved by the position at +0x38, and that position itself), tests where the player's projection
 * lies against the other two (by depth, then by screen x) and stores 0x2404040 when the test says "behind", else 0x808080.
 * What the object is (a door?) is not known; this reads like a front/behind shading of it.
 */
void func_801044F8(ObjHdr *h) {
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
        func_80104B38();
        func_80031A4C((u8 *)obj);
        return;
    }
    PS1_FN(StgFn, D_801159C8[obj->f08])(obj);
    if (Sce_flag_test(0x7B0) == 0) {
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

/* f00 |= 2; f08++. */
void func_801047EC(StgRec *arg0) {
    arg0->f00 |= 2;
    arg0->f08++;
}

/* If Sce_flag_test(0x7B1) != 0 and the word at +0x44 equals Map_cell_tile of the player position (PL_WORK pos): f08 = 2, f0B = 0x10, func_8001DA8C(0x7B2), func_8001A050(0x105, &f38). */
void func_80104808(StgRec *arg0) {
    /* unused frame slot shared with the sibling functions st09:func_80119390, st09:func_80119D6C, st0e:func_8010D118 (in other stage overlays): the same 80 B frame, registers saved at sp+72/76, unused local area sp+16..71 */
    s32 pad[14]; /* unused: the original frame is larger than the locals need */

    if ((Sce_flag_test(0x7B1U) != 0) && (*(u32 *)((u8 *)arg0 + 0x44) == Map_cell_tile((s16 *)&((PL_WORK *)D_800B51B0)->pos))) { /* PS1-layout: word over f44/f46 */
        arg0->f08 = 2;
        arg0->f0B = 0x10;
        func_8001DA8C(0x7B2U);
        func_8001A050(0x105, &arg0->f38);
    }
}

/* Sets the matrix at +0x18 to diagonal 0x1000 (words 0x18, 0x20, 0x28; words 0x1C, 0x24 = 0), halfword +0x18 = f0B << 8, then RotMatrixY(f0C << 10, matrix). f0B--; when it reaches 0: f08++, f00 &= 0xFD, func_8001A008(0x185, 0, 0), func_8001DCD0(0x7B2), and the STAGE_IDX entry indexed by the word at +0x44 gets node = the word at +0x30. */
void func_8010487C(StgRec *door) {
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

/* If Sce_flag_test(0x7B0) != 0 and Sce_flag_test(0x7B1) == 0, or if it is 0 and the word at +0x44 differs from Map_cell_tile(D_800B51C4): f0B = 0x10; matrix at +0x18 = diagonal 0x1000 with the halfword +0x18 = 0 and words 0x1C, 0x24 = 0; f08++; RotMatrixY(f0C << 10, matrix); f00 |= 2; func_8001DA8C(0x7B2); func_8001A050(0x106, &f38). The second case also calls func_8001DCD0(0x7B1). */
void func_80104940(StgRec *r) {
    if (Sce_flag_test(0x7B0U) != 0) {
        if (Sce_flag_test(0x7B1U) == 0) {
            /* u8 kept: widening `n` to u32/s32 gives 4 differing lines (formlint) */
            u8 n;
            s32 rot;

            r->f0B = 0x10;
            *(s32 *)((u8 *)r + 0x18) /* PS1-layout */ = 0x1000;
            r->f20 = 0x1000;
            r->f28 = 0x1000;
            n = (r->f08 + 1);
            rot = r->f0C;
            r->f1C = 0;
            r->f24 = 0;
            *(s16 *)((u8 *)r + 0x18) /* PS1-layout */ = 0;
            r->f08 = n;
            RotMatrixY((s32)((u32)rot << 10), (MATRIX *)((u8 *)r + 0x18) /* PS1-layout */);
            r->f00 = (r->f00 | 2);
            func_8001DA8C(0x7B2U);
            func_8001A050(0x106, &r->f38);
        }
    } else if (*(s32 *)((u8 *)r + 0x44) /* PS1-layout */ != Map_cell_tile(D_800B51C4)) {
        /* u8 kept: widening `n` to u32/s32 gives 4 differing lines (formlint) */
        u8 n;
        s32 rot;

        r->f0B = 0x10;
        *(s32 *)((u8 *)r + 0x18) /* PS1-layout */ = 0x1000;
        r->f20 = 0x1000;
        r->f28 = 0x1000;
        n = (r->f08 + 1);
        rot = r->f0C;
        r->f1C = 0;
        r->f24 = 0;
        *(s16 *)((u8 *)r + 0x18) /* PS1-layout */ = 0;
        r->f08 = n;
        RotMatrixY((s32)((u32)rot << 10), (MATRIX *)((u8 *)r + 0x18) /* PS1-layout */);
        r->f00 = (r->f00 | 2);
        func_8001DA8C(0x7B2U);
        func_8001A050(0x106, &r->f38);
        func_8001DCD0(0x7B1U);
    }
}

/* f0B--; when it reaches 0: f08++, func_8001A008(0x186, 0, 0), func_8001DCD0(0x7B2). Always sets the matrix at +0x18 to diagonal 0x1000 (words 0x1C, 0x24 = 0), halfword +0x18 = (0x10 - f0B) << 8, then RotMatrixY(f0C << 10, matrix). */
void func_80104A6C(StgRec *arg0) {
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

/* The STAGE_IDX entry indexed by the word at +0x44 gets node = the word at +0x2C; f08 = 0. */
void func_80104B0C(StgRec *door) {
    /* PS1-layout: the words at 0x2C and 0x44 of the record */
    s32 *record_words = (s32 *)door;

    ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[record_words[17]].node = record_words[11];
    door->f08 = 0;
}

#ifdef NON_MATCHING
extern StgSpawnMap D_80115878[];
extern u16 D_801159B8[];
extern u8 D_800C1B8E[];

/* FUNCTIONAL: equivalence checked against the asm by the functest (src/pc/functest/stg_spawn_pass.c). The best hand form is 167 to 181 differing lines against 932 B
 * (docs/hard-m7-sweep71.md); this is the readable form of the same loop, which has a dead 8-byte copy of the tile's position to the stack (not written here).
 * The stage spawn pass (the shape of st0e func_8010D448 and st1a func_80125E80, include/ovl/stgspawnpass.h): when the table D_80115878 has an entry for the stage
 * and entry point (Game_stage, D_800C1B61), it walks the tiles of the scratchpad window (x from TILEWIN_X0 to X1, y from Y0 to Y1) and, for each tile index > 0, the entry's list of spawn
 * rows (ended by a row whose head word is 0). Each row whose key word equals the first word of the tile's node makes two objects (class 0x2F, state 5; the high nibble of
 * kind[k] is f03, the low nibble the turn f0C in quarters), placed at the tile's position plus the row's offsets and the turn's offset pair, with the matrix at +0x18 turned about Y. The counter
 * D_800C1B8E is bumped once per row, and the running count goes into each object's f0D. */
void func_80104B38(void) {
    StgSpawnMap *m;
    StgSpawnRow *row;
    StgRec *o;
    s16 *tiles;
    u32 rows = 0;
    s32 found = 0;
    s32 x, y, x0, y0, x1, y1, k, cnt, cell, off, nodekey;

    for (m = D_80115878; m->stage != 0xFF; m++) {
        if (Game_stage[0] == m->stage && D_800C1B61[0] == m->entry) {
            rows = m->rows;
            found = 1;
            break;
        }
    }
    if (found) {
        cnt = D_800C1B8E[0];
        y0 = TILEWIN_Y0;
        y1 = TILEWIN_Y1;
        x0 = TILEWIN_X0;
        x1 = TILEWIN_X1;
        for (y = y0; y < y1; y++) {
            for (x = x0; x < x1; x++) {
                tiles = PS1_P(s16, TILEWIN_MAP);
                cell = tiles[(y - y0) * TILEWIN_WIDTH + (x - x0)];
                if (cell <= 0)
                    continue;
                off = cell * 12;
                nodekey = *PS1_P(s32, IDX_TILE_NODE(off));
                row = PS1_P(StgSpawnRow, rows);
                do {
                    if (row->key == (u32)nodekey) {
                        for (k = 0; k < 2; k++) {
                            o = (StgRec *)func_80031734();
                            if (o == NULL)
                                continue;
                            o->f00 = 5;
                            o->f02 = 0x2F;
                            o->f03 = row->kind[k] >> 4;
                            func_8002F9C4((u8 *)o, (u8 *)o + 3); /* PS1-layout: the address of f03 as a byte pointer */
                            o->f0D = cnt;
                            o->f0C = row->kind[k] & 0xF;
                            o->f38.x = D_801159B8[o->f0C * 2] + IDX_TILE_X(off) + row->dx;
                            o->f38.z = D_801159B8[o->f0C * 2 + 1] + IDX_TILE_Z(off) + row->dz;
                            o->f38.y = IDX_TILE_Y(off) + row->dy;
                            *(s32 *)((u8 *)o + 0x18) /* PS1-layout */ = 0x1000;
                            o->f1C = 0;
                            o->f20 = 0x1000;
                            o->f24 = 0;
                            o->f28 = 0x1000;
                            RotMatrixY((u32)(s32)o->f0C << 10, (MATRIX *)((u8 *)o + 0x18) /* PS1-layout */);
                            *(s32 *)((u8 *)o + 0x44) /* PS1-layout: a word over f44/f46 */ = cell;
                            o->f2C = IDX_TILE_NODE(off);
                            o->f30 = func_8003AC24(row->head);
                        }
                        cnt++;
                        D_800C1B8E[0]++;
                    }
                    row++;
                } while (row->head != 0);
            }
        }
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_801011D4", func_80104B38);
#endif

extern u32 D_801159E0[];

/* Runs the state handler of a stage record: calls the function that the table D_801159E0 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80104EDC(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_801159E0[obj->f08])(obj);
}

INCLUDE_RODATA("asm/us/ovl/st14/nonmatchings/text_801011D4", D_801000A4);

INCLUDE_RODATA("asm/us/ovl/st14/nonmatchings/text_801011D4", D_801000A8);

/* Sets up a stage 9 effect record by the kind in its byte +3 (`h` is the record, an StgFx; the caller is not traced; it calls nothing). Every kind first sets bit 1 of the flag
 * byte; kinds above 4 do no more. It stores the three words of the picture (+0x14, +0x18 and the halfwords +0x24 / +0x26), the size bytes +0x22 / +0x23 and the state bytes
 * +8 / +9 (+0xA / +0xB) of each kind: kind 0 and kind 2 are the plain ones, kind 1 picks the colour word and the halfword +0x26 by the signed byte +0xC (0, 1, 2),
 * kind 4 is kind 2's twin with the flag 0x20. Kind 3 copies the two three-byte tables D_8010029C and D_801002A0 to the stack and sets the halfword +0x24 from the first by
 * the index in +0xC and replaces +0xC by the entry of the second, with flag 0x20. What the kinds stand for is not decoded. Proposed name: Stg09_fx_init (docs/naming.md); its equivalence test, src/pc/functest/st09_func_80116C14.c, stays. */
typedef struct {
    s8 b[3];
} Bytes3;
extern Bytes3 D_801000A4;
extern Bytes3 D_801000A8;
/* The same function as st09's func_80116C14 (identical asm: tools/families.py). */
/* Initializes effect packet fields and state according to f3, with f0C
 * selecting colour or table entries in some cases. Sets mask 0x02 in kind,
 * and mask 0x20 for modes 3 and 4; the effect identity is unknown. */
void func_80104F18(StgRec *h) {
    StgFx *obj = (StgFx *)h;
    Bytes3 size_table;
    Bytes3 mode_table;

    obj->kind |= 2;
    switch (obj->f3) {
    case 0:
        obj->f14 = 0x3D48000E;
        obj->f22 = 0x40;
        obj->f23 = 0x20;
        obj->f24 = 0x30;
        obj->f08 = 1;
        obj->f18 = 0x2E808080;
        obj->f0B = 3;
        break;
    case 1:
        obj->f24 = 1;
        obj->f14 = 0x3D48000E;
        obj->f08 = 2;
        obj->f09 = 1;
        obj->f22 = 0x40;
        obj->f23 = 0x20;
        *(u16 *)((u8 *)obj + 0xA) = 0; /* PS1-layout: a halfword over f0A and f0B */
        switch ((s8)obj->f0C) {
        case 0:
            obj->f18 = 0x2E000080;
            obj->f26 = 8;
            break;
        case 1:
            obj->f18 = 0x2E008000;
            obj->f26 = 0x800;
            break;
        case 2:
            obj->f18 = 0x2E008080;
            obj->f26 = 0x808;
            break;
        }
        break;
    case 2:
        obj->f14 = 0x3D48000E;
        obj->f22 = 0x40;
        obj->f23 = 0x20;
        obj->f08 = 3;
        obj->f18 = 0x2E000080;
        obj->f26 = 0x10;
        *(u16 *)((u8 *)obj + 0xA) = 0; /* PS1-layout */
        obj->f24 = 0x28;
        obj->f09 = obj->f3; /* re-reads f3 after the stores: a local copy of the kind changes the code (12 differing lines) */
        break;
    case 3:
        obj->f14 = 0x3D48002E;
        obj->f22 = 0xE0;
        obj->f23 = 0x60;
        obj->f08 = 4;
        obj->f09 = 0xC;
        *(u16 *)((u8 *)obj + 0xA) = 0; /* PS1-layout */
        obj->f18 = 0x2E808080;
        obj->f26 = 0;
        size_table = D_801000A4;
        mode_table = D_801000A8;
        obj->f24 = *((u8 *)&size_table + (s8)obj->f0C);
        obj->f0C = *((u8 *)&mode_table + (s8)obj->f0C);
        obj->kind |= 0x20;
        break;
    case 4:
        obj->f14 = 0x3D08000E;
        obj->f22 = 0xE0;
        obj->f23 = 0x20;
        obj->f08 = 3;
        obj->f18 = 0x2E000080;
        obj->f09 = 0;
        *(u16 *)((u8 *)obj + 0xA) = 0; /* PS1-layout */
        obj->f26 = 0;
        obj->f24 = 0x28;
        obj->kind |= 0x20;
        break;
    }
}

/* f0B--; when it reaches 0: func_80031988(rec), return. Otherwise the word at +0x18 -= 0x202020 and the halfword at +0x24 += 8. */
void func_801051A8(StgRec *arg0) {
    arg0->f0B--;
    if (arg0->f0B == 0) {
        func_80031988((u8 *)arg0);
        return;
    }
    *(s32 *)((u8 *)arg0 + 0x18) += 0xFFDFDFE0; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x24) += 8; /* PS1-layout */
}

/* State f09. 0: f09 = 1 and by the signed byte f0C, 0: f18 = 0x2E000080, f26 = 8; 1: f18 = 0x2E008000, f26 = 0x800; 2: f18 = 0x2E008080, f26 = 0x808 (then falls into the step). 1: if f24 >= 0x20, f09 = 2 and f24 = 0; else f24 += 6 and f18 += f26. 2 and above: nothing. */
void func_8010520C(StgRec *h) {
    StgFx *arg0 = (StgFx *)h;
    s16 temp; /* matching: temp stays an s16 (an s32 local removes the original extra move and the eight-byte frame, changes twelve listing lines and shrinks the function from 228 to 216 bytes) */
    s32 mode;

    mode = arg0->f09; /* s32 local: the original compares signed (slti), a u8 field gives sltiu */
    if (mode != 1) {
        if (mode >= 2) {
            return;
        }
        if (mode != 0) {
            return;
        }
        arg0->f09 = 1;
        switch (*(s8 *)&arg0->f0C) {
        case 0:
            arg0->f18 = 0x2E000080;
            arg0->f26 = 8;
            break;
        case 1:
            arg0->f18 = 0x2E008000;
            arg0->f26 = 0x800;
            break;
        case 2:
            arg0->f18 = 0x2E008080;
            arg0->f26 = 0x808;
            break;
        }
    }
    temp = arg0->f24;
    if (temp >= 0x20) {
        arg0->f09 = 2;
        arg0->f24 = 0;
        return;
    }
    arg0->f24 = temp + 6;
    arg0->f18 += arg0->f26;
}

/* If f24 <= 0: func_80031988(rec), return. Otherwise f24 -= 8 and f18 -= f26. */
void func_801052F0(StgRec *h) {
    if (((StgFx *)h)->f24 <= 0) {
        func_80031988((u8 *)h);
        return;
    }
    ((StgFx *)h)->f24 -= 8;
    ((StgFx *)h)->f18 -= ((StgFx *)h)->f26;
}

/* If f09 == 0: func_80031988(rec), return. Otherwise the word at +0x18 -= 0x0A0A0A, the halfword at +0x24 += f0C, f09--. */
void func_80105344(StgRec *arg0) {
    if (arg0->f09 == 0) {
        func_80031988((u8 *)arg0);
        return;
    }
    *(s32 *)((u8 *)arg0 + 0x18) += 0xFFF5F5F6; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x24) += arg0->f0C; /* PS1-layout */
    arg0->f09--;
}

extern u32 D_80115A58[];

/* Runs the state handler of a stage record: calls the function that the table D_80115A58 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_801053B4(ObjHdr *hdr) {
    PS1_FN(StgFn, D_80115A58[((StgRec *)hdr)->f08])(((StgRec *)hdr));
}

extern u16 D_801159F4[];
extern u16 D_801159F6[];
extern u16 D_80115A0C[];
extern u16 D_80115A24[];
extern u16 D_80115A3C[];
extern u16 D_80115A54[];

/* Init: f00 |= 2. Halfwords at +0x2C..+0x36: [2] = 0, [0] = D_801159F6[f03 * 4] if f0C has mask 1 else D_801159F4[f03 * 4], [1] = D_80115A0C[f03 * 4], [3] = D_80115A24[f03 * 4], [4] = D_80115A3C[f03 * 4], [5] = 0. func_8002F9C4(rec, &f03).
 * Matrix at +0x18: RotMatrixYXZ with rotation (0, ((f0C << 10) & 0x800) - 0x400, 0), then ScaleMatrix by the halfword [2] on all three axes. f40 = 0x02808080, state = 0x80, f09 = 0, f08++, f0B = D_80115A54[f03]. */
void func_801053F0(StgRec *r) {
    s16 *p = (s16 *)((u8 *)r + 0x2C) /* PS1-layout */;
    SVECTOR rot;
    VECTOR scale;
    MATRIX *m;

    r->f00 |= 2;
    p[2] = 0;
    if (r->f0C & 1) {
        p[0] = D_801159F6[r->f03 * 4];
    } else {
        p[0] = D_801159F4[r->f03 * 4];
    }
    p[1] = D_80115A0C[r->f03 * 4];
    p[3] = D_80115A24[r->f03 * 4];
    p[4] = D_80115A3C[r->f03 * 4];
    p[5] = 0;
    func_8002F9C4((u8 *)r, &r->f03);
    m = (MATRIX *)((u8 *)r + 0x18) /* PS1-layout */;
    rot.vx = 0;
    rot.vy = (((u32)(s32)r->f0C << 10) & 0x800) - 0x400;
    rot.vz = 0;
    RotMatrixYXZ(&rot, m);
    scale.vx = scale.vy = scale.vz = p[2];
    ScaleMatrix(m, &scale);
    r->f40 = 0x02808080;
    r->state = 0x80;
    r->f09 = 0;
    r->f08 = r->f08 + 1;
    r->f0B = D_80115A54[r->f03];
}

#ifdef NON_MATCHING
typedef struct { s16 v0, v1, v2, v3, v4, v5; } St14Motion;

/* Advances the effect motion and colour, spawning a child at the transition.
 * Frees expired records; otherwise updates the rotation and scale matrices. */
void func_80105578(StgRec *rec) {
    St14Motion *motion = PS1_P(St14Motion, PS1_A(rec) + 0x2C); /* PS1-layout */
    SVECTOR rot;
    VECTOR scale;
    StgFx *fx;
    u8 shade;
    u32 colour;

    motion->v0 = (u16)motion->v0 + (u16)motion->v1;
    motion->v2 = (u16)motion->v2 + (u16)motion->v0;
    if (rec->f03 != 0) {
        shade = rec->f0B;
        colour = shade * 4;
        if (shade != 0) {
            rec->f0B--;
        }
        rec->f40 = 0x02000000 | (colour << 16) | (colour << 8) | colour;
        if (motion->v0 < 0) {
            func_80031988((u8 *)rec);
            return;
        }
        scale.vx = scale.vy = scale.vz = motion->v2;
    } else {
        if (motion->v3 > 0) {
            motion->v3 = motion->v3 + (u16)motion->v4;
            motion->v5 = (u16)motion->v5 + motion->v3;
            if (motion->v3 == 0) {
                if (rec->f0C & 1) {
                    motion->v1 = motion->v5 * 3 / 4;
                } else {
                    motion->v1 = motion->v5 / 2;
                }
                fx = (StgFx *)func_80031618();
                if (fx != NULL) {
                    fx->kind = 5;
                    fx->f2 = 0x17;
                    fx->f3 = 1;
                    fx->f0C = rec->f0C;
                    fx->f38 = rec->f38;
                }
            }
        }
        if (motion->v3 <= 0) {
            shade = rec->state;
            if (shade != 0) {
                rec->state -= 0x10;
            }
            rec->f40 = (((u32)shade << 8) | 0x02000000) | ((u32)shade << 16) | shade;
            motion->v5 = (u16)motion->v5 - 0x32;
            motion->v1 = (u16)motion->v1 + 0x14;
            scale.vx = scale.vy = motion->v1;
        } else {
            if (rec->f0C & 1) {
                scale.vx = scale.vy = motion->v5 * 3 / 4;
            } else {
                scale.vx = scale.vy = motion->v5 / 2;
            }
        }
        scale.vz = motion->v5 * 2;
        if (motion->v5 < 0 || rec->state == 0) {
            func_80031988((u8 *)rec);
            return;
        }
    }
    rot.vx = 0;
    rot.vy = (((u32)(s32)rec->f0C << 10) & 0x800) - 0x400;
    rot.vz = 0;
    RotMatrixYXZ(&rot, PS1_P(MATRIX, PS1_A(rec) + 0x18)); /* PS1-layout */
    ScaleMatrix(PS1_P(MATRIX, PS1_A(rec) + 0x18), &scale); /* PS1-layout */
}

#else
INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_801011D4", func_80105578);
#endif

/* Hands the record `rec` back to the 0x48-byte record pool at D_800A3B40: one call of func_80031988, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_8010583C(StgRec *rec) {
    func_80031988((u8 *)rec);
}

extern u32 D_80115A74[];

/* Runs the state handler of a stage record: calls the function that the table D_80115A74 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_8010585C(ObjHdr *hdr) {
    PS1_FN(StgFn, D_80115A74[((StgRec *)hdr)->f08])(((StgRec *)hdr));
}

/* The table at D_80115A64 has 8-byte rows indexed by the record's byte at 3: a base byte at 0, then halfwords at 2 and 4. */
typedef struct {
    u8 val;
    u8 pad1;
    u16 h2;
    u16 h4;
    u16 pad6;
} Stg5A64Row;
PS1_LAYOUT(Stg5A64Row, 8);
extern Stg5A64Row D_80115A64[];

/* One of the four 8-byte entries at 0x28 of the record (PS1-layout). */
typedef struct {
    u8 f0;
    u8 f1;
    u8 f2;
    u8 f3;
    u8 f4;
    u8 pad5;
    s16 f6;
} Stg5898Ent;
PS1_LAYOUT(Stg5898Ent, 8);

/* Init: f08 = 1; f09, state, f0B, f0D, f0E, f0F = 0. Fills four 8-byte entries at +0x28 with rand(): f0 = rand() & 0x1F, f1 = rand() & 0xF, f2 = (rand() & 0x3F) + 1, f3 = D_80115A64[f03].val + (rand() & 0x1F), f4 = D_80115A64[f03].h2, f6 = D_80115A64[f03].h4 + (rand() & 0x3F). */
void func_80105898(StgRec *arg0) {
    s32 i;
    Stg5898Ent *e;
    Stg5898Ent *ents;
    s32 t;

    ents = (Stg5898Ent *)((u8 *)arg0 + 0x28) /* PS1-layout */;
    i = 0;
    arg0->f08 = 1;
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0B = 0;
    arg0->f0D = 0;
    arg0->f0E = 0;
    arg0->f0F = 0;
    do {
        t = rand();
        e = PS1_P(Stg5898Ent, (i & 0xFF) * 8 + PS1_A(ents)); /* index first: the original adds the index to the base; the byte masks keep the index a byte (without them the address and the loop test differ) */
        e->f0 = t & 0x1F;
        e->f1 = rand() & 0xF;
        e->f2 = (rand() & 0x3F) + 1;
        e->f3 = D_80115A64[arg0->f03].val + (rand() & 0x1F);
        e->f4 = D_80115A64[arg0->f03].h2;
        i += 1;
        e->f6 = D_80115A64[arg0->f03].h4 + (rand() & 0x3F);
    } while ((u32)(i & 0xFF) < 4U);
}

void func_80105D28(u32 end_xy, u16 end_z, u32 start_xy, s16 start_z, u8 bright);
#ifdef NON_MATCHING
/* Read the signed radius through bytes: the entries share the record's storage. */
static s16 st14_spark_radius(const u8 *e) {
    s16 value;
    memcpy(&value, e + 6, sizeof value); /* PS1-layout */
    return value;
}
/* Writes the signed radius into bytes 6 and 7 of a shared spark entry. */
static void st14_spark_set_radius(u8 *e, s16 value) {
    memcpy(e + 6, &value, sizeof value); /* PS1-layout */
}
/* Advances four sparks and emits their line packets. */
void func_801059A8(StgRec *arg0) {
    StgRec *obj = (StgRec *)func_80036294((s8)arg0->f0C);
    Stg5898Ent *entries = (Stg5898Ent *)((u8 *)arg0 + 0x28); /* PS1-layout: actual four-entry record, signed radius in h6. */
    u32 i;
    for (i = 0; i < 4; ++i) {
        Stg5898Ent *e = &entries[i];
        if (e->f2 == 0) { /* PS1-layout */
            struct { u16 x0, y0, z0, x1, y1, z1; } ends;
            s32 bright;
            s32 angle = (s16)((u32)e->f1 << 8); /* PS1-layout */
            s32 yaw = (s32)e->f0 * 128; /* PS1-layout */
            s32 radial = (rsin(angle) * ((s16)e->f6)) >> 12;
            s32 height = (rcos(angle) * ((s16)e->f6)) >> 12;
            ends.x0 = (u16)(obj->f38.x + ((rsin(yaw) * (s16)radial) >> 12));
            ends.z0 = (u16)(obj->f38.z + ((rcos(yaw) * (s16)radial) >> 12));
            ends.y0 = (u16)(obj->f38.y + height);
            radial = (rsin(angle) * (((s16)e->f6) + e->f3)) >> 12; /* PS1-layout */
            height = (rcos(angle) * (((s16)e->f6) + e->f3)) >> 12; /* PS1-layout */
            ends.x1 = (u16)(obj->f38.x + ((rsin(yaw) * (s16)radial) >> 12));
            ends.z1 = (u16)(obj->f38.z + ((rcos(yaw) * (s16)radial) >> 12));
            ends.y1 = (u16)(obj->f38.y + height);
            bright = ((s16)e->f6) >= 24 ? 16 : ((s16)e->f6) - 8;
            /* The target passes unwritten upper halves for the z words; the callee
             * consumes only each low half, so no uninitialised value is needed. */
            func_80105D28((u32)ends.x0 | ((u32)ends.y0 << 16), ends.z0,
                          (u32)ends.x1 | ((u32)ends.y1 << 16), (s16)ends.z1, (u8)bright);
            if ((*(u16 *)MEMMAP_PTR(SCRATCHPAD(2)) & 1) && e->f4 != 2) /* PS1-layout */
                e->f4--; /* PS1-layout */
            e->f6 = (u16)((u16)((s16)e->f6) - e->f4); /* PS1-layout */
            if (((s16)e->f6) < 8) {
                e->f0 = rand() & 0x1f; /* PS1-layout */
                e->f1 = rand() & 0x0f; /* PS1-layout */
                e->f2 = (rand() & 0x3f) + 1; /* PS1-layout */
                e->f3 = D_80115A64[arg0->f03].val + (rand() & 0x1f); /* PS1-layout */
                e->f4 = D_80115A64[arg0->f03].h2; /* PS1-layout */
                e->f6 = (u16)(D_80115A64[arg0->f03].h4 + (rand() & 0x3f));
            }
        } else {
            e->f2--; /* PS1-layout */
        }
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_801011D4", func_801059A8);
#endif

/* Hands the record `rec` back to the 0x48-byte record pool at D_800A3B40: one call of func_80031988, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_80105D08(StgRec *rec) {
    func_80031988((u8 *)rec);
}

#ifdef NON_MATCHING
/* A 0x20-byte slot of the line buffer func_8002D4B8 hands out: a shaded 3D line (LINE_G2 code 0x52), as in shl_08 (PS1-layout, 0x20 bytes). */
typedef struct {
    u32 xy0;   /* 0x00 */
    u32 rgb0;  /* 0x04, colour | code 0x52 */
    u32 xy1;   /* 0x08 */
    u32 rgb1;  /* 0x0C */
    u32 z;     /* 0x10, (z0 << 16) + z1 */
    u32 f14;   /* 0x14 */
    u32 tpage; /* 0x18 */
    u32 f1C;   /* 0x1C */
} St14SparkLine;
PS1_LAYOUT(St14SparkLine, 0x20);

u32 *func_8002D4B8(void);

/* Spark-line effect: queues one shaded 3D line in a slot of func_8002D4B8's buffer, from start_xy (depth start_z) to end_xy (depth end_z),
 * each colour channel a random 6..13 times `bright`. Proposed name Stg_fx_spark_line. */
void func_80105D28(u32 end_xy, u16 end_z, u32 start_xy, s16 start_z, u8 bright) {
    St14SparkLine *line;
    u32 red, green, blue;

    red = (rand() & 7) + 6;
    red = red * bright;
    green = (rand() & 7) + 6;
    green = green * bright;
    blue = (rand() & 7) + 6;
    blue = blue * bright;
    line = (St14SparkLine *)func_8002D4B8(); /* no NULL check, as in the asm */
    line->xy0 = start_xy;
    line->rgb1 = 0x10101;
    line->xy1 = end_xy;
    line->rgb0 = ((red & 0xFF) << 16) | (((green & 0xFF) << 8) | 0x52000000) | (blue & 0xFF);
    line->tpage = 0xE1000020;
    line->z = ((u32)(s32)start_z << 16) + end_z;
}
#else
INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_801011D4", func_80105D28);
#endif

void func_8002C8CC(u8 *arg0, s32 arg1, s32 arg2, s32 arg3);
void func_80032488(void *rec);
void func_800322A8(u8 *, s32, s32);
extern u32 D_80115A80[];

/* Per tick: fAD = fAC; pos2, fix2, rot2 = pos, fix, rot; f15E = 0x4210; f32A = rand(); calls D_80115A80[f08](rec).
 * Then if fAD != the byte fAC: func_800322A8(rec, fAC byte, 0), else func_80032488(rec). If f00 has mask 2: func_8002C8CC(rec, 0x30, 0x200, 0). If f00 has mask 1 and the halfword at +0x328 has mask 4: copies the 8-byte value at +0x180 to +0x334 and calls func_800341BC(+0x334, 0x50, 0, 0x8000, f01, +0x33C, halfword(+0x330) | 0x4880000, 0x800000, 0). Finally the word at +0x33C = 0. */
void func_80105E20(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h; /* PS1-layout */
    u8 *s;

    arg0->fAD = arg0->fAC;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    arg0->f15E = 0x4210;
    arg0->f32A = rand();
    PS1_FN(StgU8Fn, D_80115A80[arg0->f08])((u8 *)arg0);
    s = (u8 *)arg0 + 0x328; /* PS1-layout */
    if (arg0->fAD != *(u8 *)&arg0->fAC) {
        func_800322A8((u8 *)arg0, *(u8 *)&arg0->fAC, 0);
    } else {
        func_80032488(arg0);
    }
    if (arg0->f00 & 2) {
        func_8002C8CC((u8 *)arg0, 0x30, 0x200, 0);
    }
    if ((arg0->f00 & 1) && (*(u16 *)s & 4)) {
        *(P8 *)(s + 0xC) = *(P8 *)((u8 *)arg0 + 0x180); /* PS1-layout */
        func_800341BC(s + 0xC /* PS1-layout */, 0x50, 0, 0x8000, arg0->f01, s + 0x14 /* PS1-layout */, *(u16 *)(s + 8) /* PS1-layout */ | 0x4880000, 0x800000, 0);
    }
    *(u32 *)(s + 0x14) = 0; /* PS1-layout */
}

void func_80036478(u8 *, u8, u32);
extern u32 D_80098844;
extern u8 D_80115AB8[];
s32 func_80048E6C(u8 *);
/* Init: halfwords +0x54, +0x58 = 0; words +0x64, +0x44, +0x48 = 0; f00 |= 2; func_8002F9C4(rec, 0); f158 = 0x02000200; word +0x15C = 0x200; f10 = 0; f78 = address of D_80115AB8; f15E = 0x4210.
 * State block at +0x328 (offsets from its start): halfword 0 = 0 if f03 has mask 0x20 else 0xE; word 4 = 0; halfword 6 = 1 if f0C has mask 0x10; words 8, 0x14, 0x18 = 0; func_80036478(+0x24, a byte of the D_80098844 table selected by f02 and halfword 6, -0x60); halfwords 0x34, 0x36 = 0, 0x38 = 4, 0x3A = the halfword at rec +0x1A; word 0x40 = 0; halfword 0x44 = 0; word 0x48 = 0.
 * v = (table byte << 4) * ((f0F & 0x7F) + 1) goes into the halfwords +0x6E, +0xB0, +0xB2.
 * If f03 has mask 0x40: f08 = 1, f09 = 8, the halfword at +0xA = 0, pos.y += 0x20, fix.y = pos.y << 16, func_800322A8(rec, 0xC, 0).
 * Else: y = func_80048E6C(rec), pos.y = y, fix.y = y << 16, f08 = 1, f09 = 0, the halfword at +0xA = 0, func_800322A8(rec, 0, 0). */
void func_80105FC4(u8 *h) {
    StgRec *arg0 = (StgRec *)h; /* PS1-layout */
    u8 *s;
    s32 v;
    s32 y;

    *(u16 *)((u8 *)arg0 + 0x54) = 0;
    *(u16 *)((u8 *)arg0 + 0x58) = 0;
    *(u32 *)((u8 *)arg0 + 0x64) = 0;
    *(u32 *)((u8 *)arg0 + 0x44) = 0;
    *(u32 *)((u8 *)arg0 + 0x48) = 0;
    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, 0);
    arg0->f158 = 0x02000200;
    *(u32 *)&arg0->f15C = 0x200; /* PS1-layout: a word over f15C and f15E, f15E is set below */
    s = (u8 *)arg0 + 0x328;
    if (arg0->f03 & 0x20) {
        *(u16 *)s = 0;
    } else {
        *(u16 *)s = 0xE;
    }
    *(u32 *)(s + 4) = 0;
    if (arg0->f0C & 0x10) {
        *(s16 *)(s + 6) = 1;
    }
    *(u32 *)(s + 8) = 0;
    *(u32 *)(s + 0x14) = 0;
    *(u32 *)(s + 0x18) = 0;
    func_80036478(s + 0x24, PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[*(s16 *)(s + 6) * 16 + 0xF], -0x60);
    *(u16 *)(s + 0x34) = 0;
    *(u16 *)(s + 0x36) = 0;
    *(u16 *)(s + 0x38) = 4;
    *(u16 *)(s + 0x3A) = *(u16 *)((u8 *)arg0 + 0x1A);
    *(u32 *)(s + 0x40) = 0;
    *(u16 *)(s + 0x44) = 0;
    *(u32 *)(s + 0x48) = 0;
    v = (PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[*(s16 *)(s + 6) * 16 + 8] << 4) * ((arg0->f0F & 0x7F) + 1);
    arg0->f10 = 0;
    arg0->f78 = PS1_A(D_80115AB8);
    *(u16 *)((u8 *)arg0 + 0x6E) = v;
    *(u16 *)((u8 *)arg0 + 0xB0) = v;
    *(u16 *)((u8 *)arg0 + 0xB2) = v;
    if (arg0->f03 & 0x40) {
        arg0->f08 = 1;
        arg0->f09 = 8;
        *(u16 *)&arg0->state = 0; /* PS1-layout: the halfword over state and f0B */
        ((StgMove *)arg0)->pos.y += 0x20;
        ((StgMove *)arg0)->fix.y = ((u32)((StgMove *)arg0)->pos.y) << 16;
        func_800322A8((u8 *)arg0, 0xC, 0);
    } else {
        y = func_80048E6C((u8 *)arg0);
        ((StgMove *)arg0)->pos.y = y;
        ((StgMove *)arg0)->fix.y = (u32)y << 16;
        arg0->f08 = 1;
        arg0->f09 = 0;
        *(u16 *)&arg0->state = 0;
        func_800322A8((u8 *)arg0, 0, 0);
    }
    arg0->f15E = 0x4210;
}

s32 func_80107B60(StgRec *);
s32 func_80107D64(StgRec *);
u8 *func_80031618(void);
extern u32 D_80115A8C[];

/* State block b = halfword at +0x328. If f03 lacks mask 0x20 and func_8003648C(+0x34C, rec) != 0: b |= 0x10, else b &= ~0x10. If b has mask 2: func_80107D64(rec). Calls D_80115A8C[f09](rec).
 * If b has mask 1: f09 = f0E when f09 == 1; when f09 == 6 and the halfword at +0x6E < 0x33, f09 = 5; otherwise (including 6 above that) f09 = 9 if b has mask 0x10, else func_80107B60(rec). Then the halfword at +0xA = 0, f03 &= 0xBF, b &= ~1.
 * The halfwords at +0x35C, +0x35E and +0x332 are each decremented when not 0. If b has mask 0x40: the halfword at +0x360 -= 1; when it goes below 0: func_80031618() slot stored in the word at +0x368; a non-NULL slot gets kind = 5, f2 = 0x80, f3 = 0x41, f38 = pos; then, NULL or not, func_80031824(rec), func_80047228(rec, rec + 0x180, the halfword at +0x32E), func_8001A050(0xA1, rec + 0x180). */
void func_801061B4(u8 *h) {
    StgRec *arg0 = (StgRec *)h; /* PS1-layout */
    u8 *s = (u8 *)arg0 + 0x328; /* PS1-layout */
    StgFx *fx;

    if (!(arg0->f03 & 0x20) && func_8003648C((u8 *)arg0 + 0x34C /* PS1-layout */, (u8 *)arg0) != 0) {
        *(u16 *)((u8 *)arg0 + 0x328) |= 0x10; /* PS1-layout */
    } else {
        *(u16 *)s &= 0xFFEF;
    }
    if (*(u16 *)s & 2) {
        func_80107D64(arg0);
    }
    PS1_FN(StgFn, D_80115A8C[arg0->f09])(arg0);
    if (*(u16 *)s & 1) {
        switch (arg0->f09) {
        case 1:
            arg0->f09 = arg0->f0E;
            break;
        case 6:
            if (*(s16 *)((u8 *)arg0 + 0x6E) /* PS1-layout */ < 0x33) {
                arg0->f09 = 5;
            } else if (*(u16 *)s & 0x10) {
                arg0->f09 = 9;
            } else {
                func_80107B60(arg0);
            }
            break;
        default:
            if (*(u16 *)s & 0x10) {
                arg0->f09 = 9;
            } else {
                func_80107B60(arg0);
            }
            break;
        }
        *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout: the halfword over state and f0B */
        arg0->f03 &= 0xBF;
        *(u16 *)s &= 0xFFFE;
    }
    if (*(s16 *)(s + 0x34) != 0) { /* PS1-layout */
        *(s16 *)(s + 0x34) -= 1; /* PS1-layout */
    }
    if (*(s16 *)(s + 0x36) != 0) { /* PS1-layout */
        *(s16 *)(s + 0x36) -= 1; /* PS1-layout */
    }
    if (*(s16 *)(s + 0xA) != 0) { /* PS1-layout */
        *(s16 *)(s + 0xA) -= 1; /* PS1-layout */
    }
    if (*(u16 *)s & 0x40) {
        *(u16 *)(s + 0x38) -= 1; /* PS1-layout */
        if (*(s16 *)(s + 0x38) < 0) { /* PS1-layout */
            fx = (StgFx *)func_80031618();
            *(u32 *)(s + 0x40) = PS1_A(fx); /* PS1-layout */
            if (fx != 0) {
                fx->kind = 5;
                PS1_P(StgFx, *(u32 *)(s + 0x40))->f2 = 0x80; /* PS1-layout */
                PS1_P(StgFx, *(u32 *)(s + 0x40))->f3 = 0x41; /* PS1-layout */
                PS1_P(StgFx, *(u32 *)(s + 0x40))->f38 = arg0->pos; /* PS1-layout */
            }
            func_80031824((u8 *)arg0);
            func_80047228(arg0, (u8 *)arg0 + 0x180 /* PS1-layout */, *(s16 *)(s + 6)); /* PS1-layout */
            func_8001A050(0xA1, (StgPos *)((u8 *)arg0 + 0x180) /* PS1-layout */);
        }
    }
}

/* Calls func_80031824(rec). */
void func_80106418(u8 *arg0) {
    func_80031824(arg0);
}

s32 Sce_flag_test(u32 n);

/* Switch on state. 0: state = 1 (2 if f03 has mask 0x80); fAC = 0; the halfword at +0x32C = 0x1E; f330 = 0; f03 &= 0x7F; falls into 1.
 * 1: the halfword at +0x32C -= 1; when it goes below 0, the halfword at +0x328 |= 1.
 * 2: f328 |= 0x20. Then f09 = 3 and the halfword at +0xA = 0 when f03 has mask 0x20 and Sce_flag_test(the halfword at +0x362) != 0, or when f03 lacks mask 0x20 and (f80 <= 0x31FFFF or (the word at +0x33C & PSX_TAG_ADDR_MASK) != 0). */
void func_80106438(StgRec *arg0) {
    s32 var_v0;
    u32 temp_v0;
    u16 *temp_a0;

    temp_a0 = (u16 *)((u8 *)arg0 + 0x328); /* PS1-layout */
    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        if (arg0->f03 & 0x80) {
            arg0->state = 2;
        }
        arg0->fAC = 0;
        arg0->f32C = 0x1E;
        arg0->f330 = 0;
        arg0->f03 = (arg0->f03 & 0x7F);
        /* fallthrough */
    case 1:
        temp_v0 = temp_a0[2] - 1;
        temp_a0[2] = temp_v0;
        if ((s16)temp_v0 < 0) {
            temp_a0[0] |= 1;
            return;
        }
        return;
    case 2:
        arg0->f328 |= 0x20;
        if (arg0->f03 & 0x20) {
            var_v0 = Sce_flag_test((u32)(u16)arg0->f362);
            goto block_15;
        }
        if ((u32)arg0->f80 > 0x31FFFFU) {
            var_v0 = arg0->f33C & PSX_TAG_ADDR_MASK;
block_15:
            if (var_v0 != 0) {
                goto block_16;
            }
        } else {
block_16:
            arg0->f09 = 3;
            *(u16 *)((u8 *)arg0 + 0x0A) = 0; /* PS1-layout */
        }
        break;
    }
}

/* Switch on state. 0: state = 1; fAC = 1; f66 = abs(func_80031BEC(&pos, D_800B51C4, f56, 0x800)) >> 3; halfword +0x32C = 8; halfword +0x330 = 0; falls into 1.
 * 1: the halfword at +0x32C -= 1, and when it goes below 0 the halfword at +0x328 |= 1. step = func_80031BEC(&pos, D_800B51C4, f56, f66); the halfword at +0x36C = step; f56 = (f56 + step) & 0xFFF. */
void func_80106568(StgRec *arg0) {
    u8 *s = (u8 *)arg0 + 0x328;
    s16 step;

    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 1;
        arg0->f66 = (u32)(func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) < 0 ? -func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800)
                                                                                      : func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800)) >> 3;
        *(s16 *)(s + 4) = 8;
        *(s16 *)(s + 8) = 0;
    case 1:
        *(u16 *)(s + 4) -= 1;
        if ((s16)*(u16 *)(s + 4) < 0) {
            *(u16 *)s |= 1;
        }
        step = func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, arg0->f66);
        *(s16 *)(s + 0x44) = step;
        arg0->f56 = (arg0->f56 + step) & 0xFFF;
        break;
    }
}

/* Switch on state. 0: state = 1; fAC = 1; the halfword at +0x330 = 0; falls into 1.
 * 1: if fA6 == 1: func_8001A050(0xB0, &pos). f56 = (f56 + f66) & 0xFFF; func_8002FEA4(rec, 0x34, 0, 0); the word at +0x370 = func_8004B414(rec); pos.y = func_80048E6C(rec), fix.y = pos.y << 16.
 * Then: if |pos.y - pos2.y| > 0x20: pos = pos2, fix = fix2, f09 = 1, the halfword at +0xA = 0, f0E = 4 if the halfword at +0x328 has mask 0x10 else 2. Else if the word at +0x370 has a mask in 0xF00: f09 = 1, the halfword at +0xA = 0, f0E = 4 or 2 the same way (pos kept). Else if the halfword at +0x328 has mask 0x10: it |= 1. */
void func_80106694(StgRec *rec) {
    u8 *group = (u8 *)rec + 0x328; /* PS1-layout */
    s32 height;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->fAC = 1;
        *(s16 *)((u8 *)rec + 0x330) = 0; /* PS1-layout */
    case 1:
        if (rec->fA6 == 1) {
            func_8001A050(0xB0, &rec->pos);
        }
        rec->f56 = (rec->f56 + rec->f66) & 0xFFF;
        func_8002FEA4((u8 *)rec, 0x34, 0, 0);
        *(s32 *)(group + 0x48) = func_8004B414((u8 *)rec); /* PS1-layout */
        height = func_80048E6C((u8 *)rec);
        rec->pos.y = height;
        ((StgMove *)rec)->fix.y = (u32)height << 16;
        if (rec->pos.y - ((StgMove *)rec)->pos2.y >= 0 ? rec->pos.y - ((StgMove *)rec)->pos2.y >= 0x21 : ((StgMove *)rec)->pos2.y - rec->pos.y >= 0x21) {
            ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
            ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
            rec->f09 = 1;
            *(u16 *)((u8 *)rec + 0xA) = 0; /* PS1-layout; matching: the combined state/f0B halfword clear (two named byte clears change nine listing lines and grow the function by 8 bytes) */
            if (*(u16 *)group & 0x10) {
                rec->f0E = 4;
            } else {
                rec->f0E = 2;
            }
        } else if (*(s32 *)(group + 0x48) & 0xF00) { /* PS1-layout; the arms of the height jump above and of these bits are two copies of the same stores, as the asm has them (not merged into one tail) */
            rec->f09 = 1;
            *(u16 *)((u8 *)rec + 0xA) = 0; /* PS1-layout; matching: the combined state/f0B halfword clear (two named byte clears change nine listing lines and grow the function by 8 bytes) */
            if (*(u16 *)group & 0x10) {
                rec->f0E = 4;
            } else {
                rec->f0E = 2;
            }
        } else if (*(u16 *)group & 0x10) {
            *(u16 *)group |= 1;
        }
        break;
    }
}
