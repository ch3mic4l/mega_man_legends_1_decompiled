/* DATA-OK: decompiled code, not game data. The hex literals are record offsets, flag masks and addresses read from the asm; the 1,024-literal limit is passed only because the file is long and commented. */
#include "common.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "ps1ops.h"
#include "ovl/stgrec.h"
#include "ovl/stgrowspawn.h"
#include "ovl/stgspawnpass.h"
#include "psyq/libc.h"
#include "psyq/libgte.h"
#include "stgqueue.h"
#include "scene.h"
#include "memmap.h"
#include "objhdr.h"
#include "ovl/stgwatch.h"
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
extern u8 D_80110CD8[];
extern u8 D_80110CD9;
extern u32 D_80110544[];
void func_8010918C(StgRec *);

/* Game_stage seen as a member of a one-byte record (PS1-layout), as in st09's func_801178B4 (the same function): a member access is reloaded after the stores below,
 * a plain read of the scalar is kept in a register from the first use */
typedef struct { s8 v; } Stage1;
PS1_LAYOUT(Stage1, 1);

/* Init: f00 = 1; bytes 0x1C and 0x1D = -1; the word at pos (+0x14) = D_80110544[Game_stage][D_800C1B61[0]] (a PS1
 * address), the word at +0x18 = 0; D_80110CD8[0] = -1, D_80110CD9 = 0xFF. Switch on Game_stage: func_8001DCD0 with
 * 0x630 (stage 0), 0x610 (9, 14), 0x620 (19), 0x609 (20), 0x605 (26), 0x604 (29). Then f08 = 1,
 * func_8010918C(rec). */
void func_80109094(StgRec *arg0) {
    /* PS1-layout: the word at 0x18 and the bytes 0x1C and 0x1D of the record; the -1 stores are s8 so that they stay apart from the 0xFF below (u8 shares one register) */
    arg0->f00 = 1;
    *((s8 *)arg0 + 0x1D) = -1;
    *((s8 *)arg0 + 0x1C) = -1;
    *(u32 *)&arg0->pos = PS1_P(u32, D_80110544[((Stage1 *)&Game_stage)->v])[D_800C1B61[0]];
    *(u32 *)((u8 *)arg0 + 0x18) = 0; /* PS1-layout: the word 0x18..0x1B */
    *(s8 *)D_80110CD8 = -1;
    D_80110CD9 = 0xFF;
    switch (((Stage1 *)&Game_stage)->v) {
    case 0:
        func_8001DCD0(0x630);
        break;
    case 9:
        func_8001DCD0(0x610);
        break;
    case 14: /* a separate arm: the merged case 9/14 label changes lines and shrinks the function by 8 bytes */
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

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by the functest (src/pc/functest/st00_func_80111810.c, its fifth unit). */
extern u32 D_800987E8, D_800987CC, D_800989CC;
extern u32 D_80098B20[];
extern u32 D_80110CC8, D_80110CCC, D_80110CD0, D_80110CD4;

/* The same function as st00's func_80111810, st13's func_80105088, st1d's func_801109A4 and st09's func_801179AC (identical asm under masking of the relocations; include/ovl/stgwatch.h). Walks the record's watch list (the word +0x14, entries StgWatch up to the one whose first halfword is -1) with the pairs of bytes D_80110CD8
 * (a slot number of the entry's targets, a code; the list ends at a code of 0xFF, the first code is D_80110CD9, which is 0xFF for an empty list):
 *   - an entry whose key is the record's signed byte +0x1C: for each pair whose code names one of the four pad classes and whose bit changed
 *     (STG_EDGE), the flag number at +0x14 of the entry's target record `slot` is set (func_8001DA8C);
 *   - another entry, when the player's cell is inside its box ((x >> 9) - x0 below w, same for z): the record's word +0x18 = the entry's address and
 *     its byte +8 = 2 and, unless byte +0x1C is -1 or D_80110CD9 is 0xFF, for each pair of a class: the object func_80036294(code) is
 *     set to state 2 and its handler called, or, when the bit changed, the flag set as above. The handler is picked from the scratchpad tables
 *     0x58 / 0x5C (by the object's bytes +2 and +4), 0x60 and 0x6C (by +2) for the classes 0x20, 0x40, 0x60 and 0xE0.
 * At the end the four pad words are copied to their copies. */
void func_8010918C(StgRec *rec) {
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
                    if ((s8)((u8 *)w)[8] != -1 && D_80110CD9 != 0xFF) { /* PS1-layout */
                        s1 = D_80110CD8;
                        s0 = s1 + 1;
                        do {
                            ObjHdr *o;

                            switch (func_8002FE74(s0[0])) {
                            case 0x20:
                                o = (ObjHdr *)func_80036294(s0[0]);
                                if (STG_EDGE(D_800987E8, D_80110CCC, s0[0]) != 0) {
                                    goto notify;
                                }
                                ((u8 *)o)[8] = 2; /* PS1-layout: the state byte of the object */
                                s0 += 2;
                                PS1_FN(ObjCall, PS1_P(u32, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)))[o->kind])[o->sub])(o);
                                break;
                            case 0x40:
                                o = (ObjHdr *)func_80036294(s0[0]);
                                if (STG_EDGE(D_80098B20[0], D_80110CC8, s0[0]) != 0) {
                                    goto notify;
                                }
                                ((u8 *)o)[8] = 2; /* PS1-layout */
                                s0 += 2;
                                PS1_FN(ObjCall, PS1_P(u32, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)))[o->kind])[o->sub])(o);
                                break;
                            case 0x60:
                                o = (ObjHdr *)func_80036294(s0[0]);
                                if (STG_EDGE(D_800987CC, D_80110CD0, s0[0]) != 0) {
                                    goto notify;
                                }
                                ((u8 *)o)[8] = 2; /* PS1-layout */
                                s0 += 2;
                                PS1_FN(ObjCall, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)))[o->kind])(o);
                                break;
                            case 0xE0:
                                o = (ObjHdr *)func_80036294(s0[0]);
                                if (STG_EDGE(D_800989CC, D_80110CD4, s0[0]) != 0) {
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
            } else if (D_80110CD9 != 0xFF) {
                s1 = D_80110CD8;
                s0 = s1 + 1;
                do {
                    u32 cur, prev;

                    switch (func_8002FE74(s0[0])) {
                    case 0x20:
                        cur = D_800987E8;
                        prev = D_80110CCC;
                        break;
                    case 0x40:
                        cur = D_80098B20[0];
                        prev = D_80110CC8;
                        break;
                    case 0x60:
                        cur = D_800987CC;
                        prev = D_80110CD0;
                        break;
                    case 0xE0:
                        cur = D_800989CC;
                        prev = D_80110CD4;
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

        D_80110CCC = v0;
        D_80110CC8 = v1;
        D_80110CD0 = v2;
        D_80110CD4 = v3;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text_80109094", func_8010918C);
#endif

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
/* Walks the StgSpawnEnt list whose address is at hdr+8 (hdr is the record's word at +0x18) until id == -1. For
 * each entry whose flag Sce_flag_test(e->flag) is 0, switch on e->cls: 0x20 func_80031418, 0x40 func_80031498,
 * 0x60 func_80031518, 0xE0 func_80031734 allocate an object; when non-NULL it is filled from the entry and the
 * pair (entry index, object byte 1) is appended at D_80110CD8. After the loop it writes -1 and 0xFF at the current
 * pair slot, copies hdr->h2 to byte 0x1C and hdr->h0 to byte 0x1D, and sets f08 = 1. */
void func_8010964C(StgRec *arg0) {
    /* PS1-layout: the word +0x18 and the bytes 0x1C and 0x1D of the record */
    s32 i = 0;
    StgSpawnHdr *hdr = PS1_P(StgSpawnHdr, *(u32 *)((u8 *)arg0 + 0x18)); /* PS1-layout: a word inside pos */
    StgSpawnEnt *e = PS1_P(StgSpawnEnt, hdr->list);
    u8 *pair = D_80110CD8;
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

/* Runs the state handler of a stage record: calls the function that the table D_801105D4 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80109AE8(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_801105D4[obj->f08])(obj);
}

/* f00 |= 6, func_8002F9C4(rec, rec + 3), f40 = 0x02808080, the word at +0x4C = 0. When f03 == 0: 7 times
 * func_80031618(); each non-NULL object address goes to D_80110D58[i] and its bytes 0, 2, 3 and 0xC are set to 1,
 * 0x18, 0 and f01. Then o = func_80031734(); when non-NULL it is set up from f00, f02, f38 and colour 0x2C808080,
 * o[8]++, f0D++ and the record's word at +0x48 = its address. f08++ runs in every case. */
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

/* On the StgMove view: clears fix.x, fix.z, the words of pos2.x and pos2.z and fix2.x; ang.z += 0x20; sets the
 * word at pos.z and fix.y/fix.w to 0x1000; RotMatrixY(ang.z, matrix at +0x18), then ScaleMatrix(matrix,
 * D_801105C4). */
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

/* func_80031A4C(rec); when f0D != 0 also func_80031A4C on the record whose address is at +0x48. Then for i in
 * 0..6: func_80031988 on the object at D_80110D58[i]. */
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

/* Calls D_80110604[f3](fx) as a StgFxFn. */
void func_80109D74(ObjHdr *h) {
    StgFx *arg0 = (StgFx *)h;
    PS1_FN(StgFxFn, D_80110604[arg0->f3])(arg0);
}

/* Runs the state handler of a stage record: calls the function that the table D_80110624 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80109DB0(StgFx *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_80110624[obj->f08])(obj);
}

extern s16 D_800C1CA4[];
extern s16 D_800C1CA6;
extern s16 D_800C1CA8;
extern s16 D_800C1CAA;
extern s32 D_801105E0[3];
extern u8 D_801105EC[];
extern u8 D_801105F8[];
void func_8010A228(StgRec *arg0);

/* Builds the matrix at +0x18 (diagonal 0x1000, the rest of f1C..f34 cleared), f00 |= 6, sets the halfword at +0x32
 * to f0F as s8 times 16 and calls RotMatrixYXZ on the SVECTOR at +0x30. func_8002F9C4(rec, NULL) in stage 0xE,
 * else (rec, rec + 0xC); f0B = f0D. In stages 0xE and 0x14 (and when the halfword at Game_stage is 0x13): f10 =
 * D_801105EC and, depending on f05, *D_800C1CA4 and whether f38 matches the player's pos, either resets f09/state,
 * sets f38.y and f0E = 8, or moves the player to f38 and starts func_8001A050(0x176). Other stages pick f10 from
 * f0F, then adjust f38.y and f05 from D_800C1CAA, D_800C1CA6 or D_800C1CA8. Always ends with f08 = 1, f40 =
 * 0x2C808080, f0D = 0x78, func_8010A228(rec). */
void func_80109DEC(StgRec *arg0) {
    PL_WORK *pl;
    u8 *p2c;
    s16 w; /* narrow copy of D_800C1CAA: loaded once and stored from the same register */
    s32 v;
    s16 w2; /* matching form: narrow copy of v for the halfword store, which keeps the load sign-extended and the store from a second register */
    /* unused frame slot shared with the sibling functions st13:func_80105A5C, st14:func_80101F2C (in other stage overlays): the same 72 B frame, registers saved at sp+48/52/56/60/64/68, unused local area sp+16..47 */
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
                y = (u16)arg0->f38.y; /* kept as written: cast `(u16)` removed: 1 differing line */
                pl->pos.y = y;
                pl->savedPos.y = y;
                z = (u16)arg0->f38.z; /* kept as written: cast `(u16)` removed: 1 differing line */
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
                ux = (u16)arg0->f38.x; /* kept as written: cast `(u16)` removed: 1 differing line */
                pl->pos.x = ux;
                pl->savedPos.x = ux;
                y = (u16)arg0->f38.y; /* kept as written: cast `(u16)` removed: 1 differing line */
                pl->pos.y = y;
                pl->savedPos.y = y;
                z = (u16)arg0->f38.z; /* kept as written: cast `(u16)` removed: 1 differing line */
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

/* Calls D_80110630[f09](rec) as a StgFn, then func_80051B68(rec, 5, -1, 0). */
void func_8010A228(StgRec *arg0) {
    PS1_FN(StgFn, D_80110630[arg0->f09])(arg0);
    func_80051B68((u8 *)arg0, 5, -1, 0);
}

/* Hands the record `rec` back to the 0x50-byte actor pool at D_800BF118: one call of func_80031A4C, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_8010A284(StgRec *rec) {
    func_80031A4C((u8 *)rec);
}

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
void func_8010A2A4(StgRec *obj) {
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
INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text_80109094", func_8010A2A4);
#endif

/*
 * A per-frame step of a stage object that slides vertically (st13): the object's y (the halfword at +0x3A of f38) moves by the signed step f0E each frame.
 * Stages 0xE, 0x14 and 0x13 run a fixed number of frames (the counter f0D counts down to 0x30) and then play the sound 0xA and switch the object to
 * phase 3. Every other stage moves toward the limit in f2C: when the distance reaches 0x2E0 (first phase, f05 high nibble clear) or the limit is crossed
 * (later phases), the y is clamped back, the player's 0x40 flag in D_800B526D is cleared, the state clears and the sound 0x179 plays at the object.
 * The first-phase end also stores the y in D_800C1CA6 or D_800C1CA8 (by f0B); the later-phase end clears D_800C1CAA. The owner object is not known, so the name stays.
 * Argument: the object record. No return value.
 * The same function as st13's func_80106248 (identical asm: tools/families.py). */
void func_8010A5D8(StgRec *obj) {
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

/*
 * A ramp step of a stage object (st13; the same code as st0e's func_8010A798 and st14's func_801028D8): the position's y (f38.y) moves by the signed step f0E each frame
 * toward the limit in f2C. Stages 0xE, 0x14 and 0x13 also move the player's counter (Player_work +0x43A, mirrored shifted up 16 into +0x42C); the other stages move
 * the globals D_800B55EA / D_800B55DC instead. On reaching the limit the player is released (func_80042314, the 0x40 flag of +0xBD or D_800B526D), the state clears and
 * the sound 0x177 plays at the object. Once the game is past the first phase (f05 high nibble set) the step only runs while the heading D_800B5206 is 0x7FF and ends by
 * distance (0x460) instead of at the limit, remembering the position in D_800C1CAA.
 * PS1-layout: Player_work +0x42C / +0x43A have no named fields, and the object's y is read and written as a plain halfword at +0x3A (the named f38.y lets cc1 hoist
 * the D_800B55EA load above the store; the halfword view keeps the original's order).
 * The same function as st13's func_80106408 (identical asm: tools/families.py). */
void func_8010A798(StgRec *arg0) {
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

/* func_8001A050(0x179, &f38); D_800C356C = 1; by Game_stage (0xE, 0x14, else D_800C1B8B[0] != 0 or not) stores
 * constants into D_800C3560, D_800C3562, D_800C3564, D_800C356A, D_800C356E and D_800C356F. Always then D_800C3571
 * = 0xFF, D_800C356D = 0, D_800C3570 = 2, f09++. */
void func_8010AA3C(StgRec *arg0) {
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

/* When D_800C356C == 2 and D_80098A72 == 0: D_800C356C += 1 and func_80042314(D_800B51B0). */
void func_8010ABC4(StgRec *arg0) {
    if (D_800C356C == 2 && D_80098A72 == 0) {
        D_800C356C += 1;
        func_80042314(D_800B51B0);
    }
}

/* When mask 0x08000000 of D_80098A58 is clear: f0E = 4, f09 = 2, func_8001A050(0x176, &f38), func_80053A08(0,
 * 0x1B). */
void func_8010AC1C(StgRec *arg0) {
    if (!(D_80098A58 & 0x08000000)) {
        arg0->f0E = 4;
        arg0->f09 = 2;
        func_8001A050(0x176, &arg0->f38);
        func_80053A08(0, 0x1B);
    }
}

/* Runs the state handler of a stage record: calls the function that the table D_80110648 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_8010AC74(StgFx *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_80110648[obj->f08])(obj);
}

/* Init: matrix at +0x18 with diagonal 0x1000 and the rest of f1C..f34 cleared, halfwords at +0x30, +0x32, +0x34 =
 * 0, f00 |= 6, RotMatrixYXZ(SVECTOR +0x30, MATRIX +0x18), func_8002F9C4(rec, rec + 3), f08 = 1, f09 = 0, f40 =
 * 0x2C808080, then func_8010AD48(rec). */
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

/* Runs the state handler of a stage record: calls the function that the table D_80110654 holds at the record's byte f09 (offset 0x09), with the record as its argument. */
void func_8010AD48(StgRec *obj) {
    PS1_FN(StgFn, D_80110654[obj->f09])(obj);
}

/* Hands the record `rec` back to the 0x50-byte actor pool at D_800BF118: one call of func_80031A4C, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_8010AD84(StgRec *rec) {
    func_80031A4C((u8 *)rec);
}

/* When D_800B5226 != 0 and D_800B5270 equals the record's address: f09 = 1, f03 = 2, func_8001A050(0x113, &f38),
 * func_8002F9C4(rec, &f03), f0D = 0x1E. Always func_80051B68(rec, 5, -1, 0). */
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

/* When f0D != 0: f0D--, func_80051B68(rec, 5, -1, 0) and return. Otherwise copies f38 to a local p with p.y -=
 * 0x301 and calls func_8010D9F8(0, k, 1, &p) 16 times in four runs of four, with p.x and p.z moved by 0x3E in the
 * four sign combinations (p.x and p.z are reset from f38 between runs). Then func_80052528(address of rec); when
 * f05 != 0: func_8001DA8C(0x60C). f08 = 2 and func_8001A050(0x114, &f38) run in every case. */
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

/* Runs the state handler of a stage record: calls the function that the table D_80110648 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_8010B164(StgFx *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_80110648[obj->f08])(obj);
}

void func_8010B1A0(StgFx *arg0) {}

/* Calls D_8011065C[f08](rec) as a StgFn, then RotMatrixYXZ(SVECTOR at +0x30, MATRIX at +0x18) and ScaleMatrix with
 * a vector of three 0x1000. */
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

/* Initialises a record: clears the halfwords at +0x30..+0x34, sets bits 1-2 of f00, calls func_8002F9C4 with &f03, sets f08 = 1,
 * f40 = 0x2C808080, f0D = 0x28, f09 = 0, f0E = 0x78, then calls func_8003AC9C(func_80048D08(2, pos), key) with a fixed position and
 * key chosen by f0C (0: key 0x61302, otherwise 0x61402). */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with a comment that justifies the code by the compiler's output (D10) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_8010B21C(StgRec *rec) {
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
INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text_80109094", func_8010B21C);
#endif

/* Runs the state handler of a stage record: calls the function that the table D_80110668 holds at the record's byte f09 (offset 0x09), with the record as its argument. */
void func_8010B2FC(StgRec *obj) {
    PS1_FN(StgFn, D_80110668[obj->f09])(obj);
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

/* The halfword at f34 = (f34 - 0x50) & 0xFFF; when that value is below 0xC01: the halfword = 0xC00 and f09 = 2. */
void func_8010B468(StgRec *arg0) {
    s16 temp_v0;

    temp_v0 = (*(u16 *)&arg0->f34 - 0x50) & 0xFFF;
    *(u16 *)&arg0->f34 = temp_v0;
    if (temp_v0 < 0xC01) {
        *(u16 *)&arg0->f34 = 0xC00U;
        arg0->f09 = 2;
    }
}

void func_8010B49C(StgRec *arg0) {}

/* Hands the record `rec` back to the 0x50-byte actor pool at D_800BF118: one call of func_80031A4C, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_8010B4A4(StgRec *rec) {
    func_80031A4C((u8 *)rec);
}

void func_8010B4C4(StgFx *arg0) {}

extern u32 D_80110674[];
typedef void StgFnU8(u8 *);

/* Calls D_80110674[f08](rec) as a StgFnU8, RotMatrixYXZ with a zero SVECTOR on the matrix at +0x18, then
 * ScaleMatrix with the vector (0x1000, f2C, 0x1000). */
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

/* Init: matrix words at +0x18 (diagonal 0x1000; f1C, f24, f2C, f30, f34 cleared), f00 |= 6, func_8002F9C4(rec,
 * &f03), f08 = 1, f09 = 0, state = 0, f40 = 0x2C808080 and finally f2C = 0x1000. */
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

/* Per-frame handler of an st0e stage object (installed through the object table; caller not visible in C): when the hit word over f48/f4A is nonzero, sets f09 to 1;
 * then calls func_800341BC (an area test whose purpose is unclear) at the position f38 moved by y -0x28 and z -0x80, runs the sub-handler D_80110680[f09], and clears the hit word.
 * Argument: the object record (as u8 * for the table). No return value. */
void func_8010B5D8(u8 *obj) {
    u32 *hit = (u32 *)((u8 *)obj + 0x48); /* PS1-layout: a word over f48/f4A */
    StgRec *rec = (StgRec *)obj; /* table handler type */
    StgPos pos;

    if (*hit != 0) {
        rec->f09 = 1;
    }
    pos = rec->f38;
    pos.y -= 0x28;
    pos.z -= 0x80;
    func_800341BC((u8 *)&pos, 0x3C, 0, 0xC000, rec->f01, (u8 *)hit, 0x04000000, 0, 0x80);
    PS1_FN(StgFn, D_80110680[rec->f09])(rec);
    *hit = 0;
}

/* Hands the record `rec` back to the 0x50-byte actor pool at D_800BF118: one call of func_80031A4C, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_8010B6A8(u8 *rec) {
    func_80031A4C(rec);
}

void func_8010B6C8(StgRec *arg0) {}

/* For f05 of 0, 1 or 2 takes scene flag 0x605, 0x606 or 0x604: if it is clear, plays sound 0x11E at f38; then sets it. Then sets f2C to
 * 0x10, f09 to 2 and f0B to 0x80. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_8010B6D0(StgRec *rec) {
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
INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text_80109094", func_8010B6D0);
#endif

/* When f0B != 0: f0B-- and return. Otherwise f2C = 0x1000, f09 = 0, then func_8001DCD0 with 0x605, 0x606 or 0x604
 * for f05 = 0, 1 or 2. */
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

/* Calls D_8011068C[f08](rec) as a StgFn, RotMatrixYXZ with SVECTOR (0, 0x400, 0) on the matrix at +0x18, then
 * ScaleMatrix with the vector (0x1000, f2C, 0x1000). */
void func_8010B810(StgFx *arg0) {
    SVECTOR rot;
    VECTOR scale;
    MATRIX *m;

    m = (MATRIX *)((u8 *)arg0 + 0x18); /* PS1-layout: the matrix over f18..f34 */
    PS1_FN(StgFn, D_8011068C[arg0->f08])((StgRec *)arg0);
    rot.vx = 0;
    rot.vy = 0x400;
    rot.vz = 0;
    RotMatrixYXZ(&rot, m);
    scale.vx = 0x1000;
    scale.vy = arg0->f2C;
    scale.vz = 0x1000;
    ScaleMatrix(m, &scale);
}

u8 *Model_table_entry(u32, u32);

/* Stg_obj_init_child: first-mode handler of a stage record (obj), reached through the overlay's handler table. Sets the words +0x18, +0x20 and +0x28 to 0x1000 and
 * +0x1C, +0x24, +0x30 and +0x34 to 0, and sets the word +0x2C to 0 and, later in the function, to 0x1000 through a saved pointer (the original
 * stores through a pointer); ORs 6 into the flags byte f00, calls func_8002F9C4(obj, &f03) in stage 0xE (Game_stage[0]) and with &f0C in any other
 * stage, sets f40 = 0x2E808080, mode 1, sub-mode 0 and state 0, makes a child record with func_80031734 (which clears some of its header fields and sets its byte +6 to 3)
 * and, if there is one, initialises it: f00 = 1, type f02 = 0x16, the bytes f03, f0C..f0F, the mode and sub-mode and the state set to 0 and the position f38 set to a point the stage chooses
 * ((0x4FE, -0x256, 0xB00) in stage 0xE, (-0x100, -0xDC, 0x300) otherwise); no other field of the child is written here. The child's address is stored at obj +0x48, then
 * the overlay's next setup routine is called with obj. What the child is for is not known. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void Stg_obj_init_child(StgRec *obj) {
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
    func_8010B9D0(obj);
}
#else
INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text_80109094", Stg_obj_init_child);
#endif

/* State step of a record: calls func_800341BC with the position f38 lowered by 0x96 and the address of +0x30. In state 0, when scene flag
 * 0x605 (0x608 in stage 0xE) is set, calls func_80053A30 and func_80053A08(0, 9), sets state = 1 and sets bit 6 of D_800B526D. In state 1
 * (while the signed D_80098A58 is >= 0), when scene flag 0x608 (0x60B in stage 0xE) is set and the low byte of D_80098A58 is 0: plays sound
 * 0x17A once (f0B), then, while f2C is non-zero, subtracts 0x40 from it and returns; once it is zero sets f08 = 2, clears bit 6 of
 * Player_work fBD, sets scene flag 0x1E (stage 0xE) or 0x27, sets f08 = 2 on the object whose address is at +0x48, calls func_80017C30(8)
 * and returns. In every other state-1 case it clears bit 6 of fBD, sets state = 0 and clears scene flag 0x608 (stage 0xE) or 0x605 (stage
 * 0x14). */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with a comment that justifies the code by the compiler's output (D10) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_8010B9D0(StgRec *rec) {
    StgPos anchor;
    u32 flag;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    u32 *timer = &rec->f2C; /* codegen: the pointer kept in a saved register, as the original does */

    anchor = rec->f38;
    anchor.y -= 0x96;
    func_800341BC((u8 *)&anchor, 0x96, 0, 0x8000, rec->f01, (u8 *)rec + 0x30 /* PS1-layout */, 0x04000001, 0, 0x80);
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
INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text_80109094", func_8010B9D0);
#endif

/* Hands the record `rec` back to the 0x50-byte actor pool at D_800BF118: one call of func_80031A4C, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_8010BC44(StgRec *rec) {
    func_80031A4C((u8 *)rec);
}

/* Calls D_801106A0[f3](rec) as a StgFxFn. */
void func_8010BC64(ObjHdr *h) {
    StgFx *arg0 = (StgFx *)h;
    PS1_FN(StgFxFn, D_801106A0[arg0->f3])(arg0);
}

/* Runs the state handler of a stage record: calls the function that the table D_801106B0 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_8010BCA0(StgFx *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_801106B0[obj->f08])(obj);
}

void func_8010BD90(StgRec *arg0);

/* Init: matrix at +0x18 with diagonal 0x1000, halfwords at +0x2C, +0x2E, +0x30 = 0, f00 |= 6, func_8002F9C4(rec,
 * NULL), f08 = 1, f09 = 0, state = 0, f0B = 0, f40 = 0x2C808080; the halfword at +0x34 = 0x605, 0x606 or 0x604 for
 * f05 = 0, 1 or otherwise; then func_8010BD90(rec). */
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

/* Calls D_801106BC[f09](rec) as a StgFn, RotMatrixYXZ(SVECTOR at +0x2C, MATRIX at +0x18), then ScaleMatrix with a
 * vector of three 0x200. */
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

/* func_80031A4C(rec). */
void func_8010BE04(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    func_80031A4C(arg0);
}

/* When Sce_flag_test(halfword at +0x34) == 0: if state != 0, then when f0B == 0 f40 = 0x2C808080, state = 0, f0B =
 * 0x80, else f0B--; if state == 0, then when f0B == 0 f40 = a colour chosen by f05, state = 1, f0B = 2, else
 * f0B--. When the flag is set: f09 = 1 and f40 = the same colour by f05. */
void func_8010BE24(StgRec *arg0) {
    if (Sce_flag_test(*(u16 *)((u8 *)arg0 + 0x34) /* PS1-layout */) == 0) {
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

/* When Sce_flag_test(halfword at +0x34) == 0: f09 = 0, state = 0, f0B = 0. */
void func_8010BF34(StgRec *arg0) {
    if (Sce_flag_test(*(u16 *)&arg0->f34) == 0) {
        arg0->f09 = 0;
        arg0->state = 0;
        arg0->f0B = 0;
    }
}

/* Calls D_801106C4[f08](rec) as a StgFn. */
void func_8010BF78(StgFx *h) {
    StgRec *arg0 = (StgRec *)h;
    PS1_FN(StgFn, D_801106C4[arg0->f08])(arg0);
}
extern s32 D_80110698;
extern StgPos D_80110CF4[4][16];

void Model_table_entry_set(u32 model, s32 idx, u8 *colour);
extern u16 D_80110F42[][25];

/* Init: f30 = 0x400, f34 = 0, f00 |= 6, func_8002F9C4(rec, rec + 3), f40 = 0x02808080. When Sce_flag_test(0x62D)
 * != 0 restores the 16 Model_table_entry words from D_80110CF4[f03]; when f03 == 3 sets flag 0x62D. Then saves
 * those 16 entries and 0x19 vertex halfwords of the model into D_80110CF4[f03] and D_80110F42[f03], state = (f03 -
 * 1) * 0x10, the word at +0x44 = Map_cell_tile(&f38), the word at +0xC = STAGE_IDX[that].node, f2C =
 * func_8003AC24(D_80110698), f08 = 1, f09 = 0, f0B = 0. */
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
    if (Sce_flag_test(0x62D) != 0) {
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
    *(s32 *)((u8 *)arg0 + 0x44) /* PS1-layout */ = Map_cell_tile((s16 *)&arg0->f38);
    *(s32 *)((u8 *)arg0 + 0xC) /* PS1-layout */ = ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[*(s32 *)((u8 *)arg0 + 0x44) /* PS1-layout */].node;
    arg0->f2C = func_8003AC24(D_80110698);
    arg0->f08 = 1;
    arg0->f09 = 0;
    arg0->f0B = 0;
}
extern u8 D_80110D74[3][16][8];
extern StgPos D_80110EF4[16];

/* Per frame by f03 (1, 2, else) tests Sce_flag_test of 0x604, 0x606 or 0x605 to set done. When not done: f0B++, at
 * 0x18 func_8001A050(0x11D, 0x11B or 0x11A, &f38) and f0B = 0; when done f0B = 0. Not done: f40 = 0x02808080,
 * state += 2 wrapping to 0 at 0x40, rewrites the model's 0x10 colour entries and 0x19 vertex halfwords (with
 * rand()). Done: f40 = 0x02000000, and for f03 == 2 with all three flags set and f34 == 0 sets f34 = 1 and calls
 * func_8003AC9C. At the end RotMatrixYXZ with y = 0x800 when the player's pos.x >= -0x211F, else 0. */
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
        if (Sce_flag_test(0x604) != 0) {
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
        if ((Sce_flag_test(0x604) == 0 || Sce_flag_test(0x605) == 0 || Sce_flag_test(0x606) == 0) && arg0->f34 != 0) {
            sp10.vx = -0x2100;
            sp10.vy = -0xC81;
            sp10.vz = 0x1500;
            func_8003AC9C(func_80048D08(0, (s16 *)&sp10), 0x71202);
            arg0->f34 = 0;
        }
        if (Sce_flag_test(0x606) != 0) {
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
        if (Sce_flag_test(0x605) != 0) {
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
        if (t == 2 && Sce_flag_test(0x604) != 0 && Sce_flag_test(0x605) != 0 && Sce_flag_test(0x606) != 0 && arg0->f03 == t && arg0->f34 == 0) {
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

/* Hands the record `rec` back to the 0x50-byte actor pool at D_800BF118: one call of func_80031A4C, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_8010C694(StgRec *rec) {
    func_80031A4C((u8 *)rec);
}

/* By Game_stage (0xE, 0x14, else) picks a flag to test and flags set s2/s3/s5, and stores three flag numbers into
 * f2C, f30 and f34. When the first flag is clear: counts how many of the three f2C/f30/f34 flags are set; 1 sets
 * s2 (plus, in stage 0x13 with flag 0x4B clear and D_80098A58 mask 0x800000 clear, sets 0x4B, calls
 * func_80053A08(4, 0xE) and f08++), 2 sets s2 and s3, 3 sets s2, s3 and s5. Then stage 0xE calls
 * func_8010C968(rec, D_801107D4[D_800C1B61[0]]) and func_80031A4C; stage 0x14 with f09 == 0 calls
 * func_8010CC24(rec, D_801107E0[D_800C1B61[0]]) and sets f09 = 1. When the first flag is set: func_80031A4C(rec). */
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
    if (Sce_flag_test(var_a0) == 0) {
        if (Sce_flag_test(temp_s4[0]) != 0) {
            var_s1 += 1;
        }
        if (Sce_flag_test(temp_s4[1]) != 0) {
            var_s1 += 1;
        }
        if (Sce_flag_test(temp_s4[2]) != 0) {
            var_s1 += 1;
        }
        if (var_s1 == 1) {
            func_8001DA8C(var_s2);
            if (Game_stage[0] == 0x13) {
                if ((Sce_flag_test(0x4BU) == 0) && !(D_80098A58 & 0x800000)) {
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

/* Calls Stg_row_spawn_walk(rec, table) (include/ovl/stgrowspawn.h): it walks the row list at address `table` and makes an object for each row of
 * kind 0x20, 0x60 or 0xE0; some rows are skipped on the scene flags numbered by f2C, f30 and f34 of `rec`. */
#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by the functest (src/pc/functest/st13_func_80108090.c, which runs this copy and its two siblings: st0e func_8010C968, st13 func_80108090, st14
 * func_80104058; identical asm under masking of the relocations, 700 bytes). The honest form measures 708 bytes against 700 (docs/hard-m7-families4.md; the register split of the skip flag and the
 * place of the 0xE0 arm). The walker is in include/ovl/stgrowspawn.h. */
void func_8010C968(StgRec *rec, s32 table) {
    Stg_row_spawn_walk(rec, (u32)table);
}
#else
INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text_80109094", func_8010C968);
#endif

/* The same function as st13's func_8010834C (identical asm: tools/families.py). */
void func_8010CC24(StgRec *arg0, u32 arg1) {
    StgSpawnRow14 *r;
    StgRec *obj;
    StgRec *obj2; /* a second local for the 0xE0 arm: with one shared local cc1 numbers the register differently (v1 vs a0) */

    r = PS1_P(StgSpawnRow14, arg1);
    if (r->f00 != -1) {
        do {
            if (r->kind == 0x20) {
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
            } else if (r->kind == 0xE0) {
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

void func_8010D448(void);
extern u32 D_80110B24[];

/*
 * Per-frame step of a stage object (the same code as st13's func_80108530, identical asm) with a state table D_80110B24 (indexed by the byte at +0x08). When the byte at +0x03
 * is 0xFF it calls func_8010D448 and func_80031A4C(obj) and returns. Otherwise it runs the state handler and, unless scene flag
 * 0x7B0 is set, sets the colour word at +0x40: it projects three points (the player's D_800B51C4, an edge point at (-0x200, 0, 0)
 * turned by the angle at +0x0C and moved by the position at +0x38, and that position itself), tests where the player's projection
 * lies against the other two (by depth, then by screen x) and stores 0x2404040 when the test says "behind", else 0x808080.
 * What the object is (a door?) is not known; this reads like a front/behind shading of it.
 */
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


/* f00 |= 2 and f08++. */
void func_8010D0FC(StgRec *arg0) {
    arg0->f00 |= 2;
    arg0->f08++;
}

/* When Sce_flag_test(0x7B1) != 0 and the word at +0x44 equals Map_cell_tile(player pos): f08 = 2, f0B = 0x10,
 * func_8001DA8C(0x7B2), func_8001A050(0x105, &f38). */
void func_8010D118(StgRec *arg0) {
    /* unused frame slot shared with the sibling functions st09:func_80119390, st09:func_80119D6C, st13:func_80108840 (in other stage overlays): the same 80 B frame, registers saved at sp+72/76, unused local area sp+16..71 */
    s32 pad[14]; /* unused: the original frame is larger than the locals need */

    if ((Sce_flag_test(0x7B1U) != 0) && (*(u32 *)((u8 *)arg0 + 0x44) == Map_cell_tile((s16 *)&((PL_WORK *)D_800B51B0)->pos))) { /* PS1-layout: word over f44/f46 */
        arg0->f08 = 2;
        arg0->f0B = 0x10;
        func_8001DA8C(0x7B2U);
        func_8001A050(0x105, &arg0->f38);
    }
}

/* Sets the matrix at +0x18 to diagonal 0x1000 with the halfword at 0x18 = f0B << 8, RotMatrixY(f0C << 10, matrix
 * at +0x18); then f0B--; when f0B == 0: f08++, f00 &= 0xFD, func_8001A008(0x185, 0, 0), func_8001DCD0(0x7B2),
 * STAGE_IDX[word at +0x44].node = the word at +0x30. */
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

/* When Sce_flag_test(0x7B0) != 0: runs the trigger only if Sce_flag_test(0x7B1) == 0. Otherwise: when the word at
 * +0x44 != Map_cell_tile(D_800B51C4) runs the trigger and then func_8001DCD0(0x7B1). Trigger: f0B = 0x10, matrix
 * at +0x18 reset to diagonal 0x1000 with the halfword at 0x18 = 0, f08++, RotMatrixY(f0C << 10), f00 |= 2,
 * func_8001DA8C(0x7B2), func_8001A050(0x106, &f38). */
void func_8010D250(StgRec *r) {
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

/* f0B--; when it reaches 0: f08++, func_8001A008(0x186, 0, 0), func_8001DCD0(0x7B2). Always then rebuilds the
 * matrix at +0x18 as diagonal 0x1000 with the halfword at 0x18 = (0x10 - f0B) << 8 and RotMatrixY(f0C << 10,
 * matrix at +0x18). */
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

/* STAGE_IDX[word at +0x44].node = the word at +0x2C; f08 = 0. */
void func_8010D41C(StgRec *door) {
    /* PS1-layout: the words at 0x2C and 0x44 of the record */
    s32 *record_words = (s32 *)door;

    ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[record_words[17]].node = record_words[11];
    door->f08 = 0;
}

#ifdef NON_MATCHING
extern StgSpawnMap D_801109D4[];
extern u16 D_80110B14[];
extern u8 D_800C1B8E[];

/* FUNCTIONAL: equivalence checked against the asm by the functest (src/pc/functest/stg_spawn_pass.c, its sixth and seventh units). Same asm as st13 func_80108B70 under masking of the relocations (932 B); the best hand form of that
 * body is 167 to 181 differing lines (docs/hard-m7-sweep71.md); this is the readable form of the same loop, which has a dead 8-byte copy of the tile's position to the stack (not written here).
 * The stage spawn pass (the shape of st13 func_80108B70, include/ovl/stgspawnpass.h): when the table D_801109D4 has an entry for the stage
 * and entry point (Game_stage, D_800C1B61), it walks the tiles of the scratchpad window (x from TILEWIN_X0 to X1, y from Y0 to Y1) and, for each tile index > 0, the entry's list of spawn
 * rows (ended by a row whose head word is 0). Each row whose key word equals the first word of the tile's node makes two objects (class 0x2F, state 5; the high nibble of
 * kind[k] is f03, the low nibble the turn f0C in quarters), placed at the tile's position plus the row's offsets and the turn's offset pair, with the matrix at +0x18 turned about Y. The counter
 * D_800C1B8E is bumped once per row, and the running count goes into each object's f0D. */
void func_8010D448(void) {
    StgSpawnMap *m;
    StgSpawnRow *row;
    StgRec *o;
    s16 *tiles;
    u32 rows = 0;
    s32 found = 0;
    s32 x, y, x0, y0, x1, y1, k, cnt, cell, off, nodekey;

    for (m = D_801109D4; m->stage != 0xFF; m++) {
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
                            o->f38.x = D_80110B14[o->f0C * 2] + IDX_TILE_X(off) + row->dx;
                            o->f38.z = D_80110B14[o->f0C * 2 + 1] + IDX_TILE_Z(off) + row->dz;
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
INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text_80109094", func_8010D448);
#endif

/* Calls D_80110BF0[f08](rec) as a StgFn. When f03 != 0: t = func_8002D464() and stores into it +4 = the word at
 * rec+0x18, +8 = f1C, +0x10 = f20, +0xC = f34, +0x14 = fix2.y, +0x1C = the low 16 bits and +0x24 = the high 16
 * bits of fix2.z, +0x18 = the u16 at rec+0x24. */
void func_8010D7EC(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    u32 temp_v1;
    u8 *temp_v0;

    PS1_FN(StgFn, D_80110BF0[arg0->f08])(arg0);
    if (arg0->f03 != 0) {
        temp_v0 = (u8 *)func_8002D464();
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

/* When f03 == 0: f00 |= 2. Then the halfword at +0x30 = 0x10 and f08++. */
void func_8010D8AC(StgRec *r) {
    if (r->f03 == 0) {
        r->f00 |= 2;
    }
    *(u16 *)&r->f30 = 0x10;
    r->f08++;
}

/* Halfword adds at record offsets: +0x1C += +0x28; +0x2A += +0x2E; +0x1E += the new +0x2A; +0x20 += +0x2C. When
 * (s16) the halfword at +0x2A is >= 0: f08++. */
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

/* State 2 of the effect record's state table st0b's D_8011BE20: counts the lifetime halfword at +0x30 down (at zero the state byte at +0x08 moves on),
 * writes the record's packet colour word at +0x18 as code 0x2E with the remaining lifetime as a grey level (eight times it in each of the three
 * colour bytes: the effect fades out), and moves the record: its position halfwords +0x1C, +0x1E, +0x20 by the velocities +0x28, +0x2A, +0x2C,
 * the velocity +0x2A by the acceleration +0x2E first. Argument: the record. Runs once per frame from the record's object-loop handler
 * (st0b's func_80114E5C).
 * The same function as st0b's Stg_effect_fade_step (identical asm: tools/families.py). */
void func_8010D944(StgRec *h) {
    u32 ticks;
    u32 level;
    u32 grey;

    /* PS1-layout: ((u8 *)h) is the record, viewed as its mover block with offsets from 0x1C */
    ticks = *(u16 *)(((u8 *)h) + 0x30) - 1;
    *(u16 *)(((u8 *)h) + 0x30) = ticks;
    if ((ticks << 16) == 0) {
        ((u8 *)h)[0x8]++; /* PS1-layout */
    }
    level = *(s16 *)(((u8 *)h) + 0x30); /* PS1-layout */
    grey = level * 8;
    /* The code byte is stored first and read back into the colour word: the permuter's form. The plain one-expression word
     * `(((level << 11) | 0x2E000000) | (level << 19)) | grey` (the other operand orders are worse) swaps the two shifts: 2 differing lines, the same size. */
    *(u32 *)(((u8 *)h) + 0x18) = 0x2E000000; /* PS1-layout */
    *(u32 *)(((u8 *)h) + 0x18) = (level << 19) | ((level << 11) | *(u32 *)(((u8 *)h) + 0x18)) | grey; /* PS1-layout */
    /* PS1-layout: the position and velocity halfwords */
    *(u16 *)(((u8 *)h) + 0x1C) = *(u16 *)(((u8 *)h) + 0x1C) + *(u16 *)(((u8 *)h) + 0x28);
    *(u16 *)(((u8 *)h) + 0x2A) = *(u16 *)(((u8 *)h) + 0x2A) + *(u16 *)(((u8 *)h) + 0x2E);
    *(u16 *)(((u8 *)h) + 0x1E) = *(u16 *)(((u8 *)h) + 0x1E) + *(u16 *)(((u8 *)h) + 0x2A);
    *(u16 *)(((u8 *)h) + 0x20) = *(u16 *)(((u8 *)h) + 0x20) + *(u16 *)(((u8 *)h) + 0x2C);
}

/* Hands the record `rec` back to the 0x48-byte record pool at D_800A3B40: one call of func_80031988, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_8010D9D8(StgRec *rec) {
    func_80031988((u8 *)rec);
}

/* FUNCTIONAL: equivalence checked against the asm by the functest (src/pc/functest/st0e_func_8010D9F8.c). Plain C stays 61 differing lines short (520 B equal size; farm permuter 20 min, best score 160): cc1 hoists the
 * whole table row address out of the loop in every form tried, the target only `idx * 0x14` (docs/hard-m7-families10.md).
 *
 * A ring of `count` sparks around the position `pos` (three halfwords): the first angle is rand() & 0xFFF, each spark advances it by 0x1000 / count plus rand() & 0x3F (drawn after a missing record too).
 * Every spark takes a record from func_80031618 (none: skipped) and sets kind 1, 0x11, the byte f3 = `kind`, the byte f0C = `idx` and the word f18 = 0x2E808080. `kind` 0 reads the row `idx` of the 0x10-byte table
 * D_80110B3C (word +8 to f14, bytes +C / +D to f22 / f23), any other kind the row of the 0x14-byte table D_80110BDC (words +8, +C, +0x10 to +0x34, +0x38, +0x3C); both rows begin with a signed speed, three
 * halfwords: the speeds f28 / f2C are the row speed times rsin / rcos of the angle >> 12, f2A / f2E / f24 the row halfwords +2 / +4 / +6. count 0 divides by zero (the asm traps). */
typedef struct {
    s16 speed;
    u16 f2;
    u16 f4;
    u16 f6;
    u32 f8;
    u8 fC;
    u8 fD;
    u8 padE[2];
} StgSparkRowA;
STATIC_ASSERT(sizeof(StgSparkRowA) == 0x10, stgsparkrowa_size);

typedef struct {
    s16 speed;
    u16 f2;
    u16 f4;
    u16 f6;
    u32 f8;
    u32 fC;
    u32 f10;
} StgSparkRowB;
STATIC_ASSERT(sizeof(StgSparkRowB) == 0x14, stgsparkrowb_size);

/* The twelve bytes both spark rows begin with: the radial speed (scaled by rsin / rcos of the spark's angle), three halfwords the spark keeps as they are, and the word f8. */
typedef struct {
    s16 speed;
    u16 f2;
    u16 f4;
    u16 f6;
    u32 f8;
} StgSparkHead;
PS1_LAYOUT(StgSparkHead, 0x0C);

typedef union {
    StgSparkHead head;
    StgSparkRowA a;
    StgSparkRowB b;
} StgSparkRow;
PS1_LAYOUT(StgSparkRow, 0x14);

extern StgSparkRowA D_80110B3C[];
extern StgSparkRowB D_80110BDC[];

/* Spawns `count` effect records (func_80031618) at the position `pos`, from a random start angle advanced by 0x1000 / count plus a small random
 * amount per record; the angle and the first halfword of a table row (idx) give two halfwords of the record through rsin/rcos. Kind 0 reads the
 * row from one table (D_80110B3C), any other kind from a second one (D_80110BDC). */
#ifdef NON_MATCHING
void func_8010D9F8(s32 kind, s32 idx, s32 count, void *pos) {
    s16 *origin = pos;
    s32 angle = rand() & 0xFFF;
    s32 step = 0x1000 / count;
    s32 i;
    StgFx *fx;
    s16 *speed_row;

    for (i = 0; i < count; i++) {
        fx = (StgFx *)func_80031618();
        if (fx != NULL) {
            fx->kind = 1;
            fx->f2 = 0x11;
            fx->f3 = kind;
            fx->f0C = idx;
            fx->f18 = 0x2E808080;
            fx->f1C = origin[0];
            fx->f1E = origin[1];
            fx->f20 = origin[2];
            if (kind != 0) {
                StgSparkRowB *b = &D_80110BDC[idx];

                fx->f34 = b->f8;
                *(u32 *)((u8 *)fx + 0x38) /* PS1-layout */ = b->fC;
                *(u32 *)((u8 *)fx + 0x3C) /* PS1-layout */ = b->f10;
                speed_row = (s16 *)b;
            } else {
                StgSparkRowA *a = &D_80110B3C[idx];

                fx->f14 = a->f8;
                fx->f22 = a->fC;
                fx->f23 = a->fD;
                speed_row = (s16 *)a;
            }
            *(s16 *)((u8 *)fx + 0x28) /* PS1-layout */ = (rsin(angle) * speed_row[0]) >> 12;
            *(s16 *)((u8 *)fx + 0x2C) /* PS1-layout */ = (rcos(angle) * speed_row[0]) >> 12;
            *(u16 *)((u8 *)fx + 0x2A) /* PS1-layout */ = speed_row[1];
            *(u16 *)((u8 *)fx + 0x2E) /* PS1-layout */ = speed_row[2];
            fx->f24 = speed_row[3];
        }
        angle += step + (rand() & 0x3F);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text_80109094", func_8010D9F8);
#endif

/* A ring of `count` sparks around the position `pos` (three halfwords), the angle running from `start` by (end - start) / count plus rand() & 0x3F per spark (drawn after a missing record too); the same
 * spawner as st0b's func_80115270. Each spark takes a record from func_80031618 (none: skipped); `kind` 0 reads row `idx` of the 0x10-byte table D_80110B3C, any other kind the 0x14-byte table D_80110BDC.
 * Both rows begin with the head speed, three halfwords and a word, so one row pointer serves both arms (the target keeps only idx * 0x14 hoisted). count 0 divides by zero (the asm traps). */
void func_8010DC00(s32 kind, s32 idx, s32 count, s16 *pos, s32 start, s32 end) {
    s32 angle = start;
    s32 step = (end - start) / count;
    s32 i;
    StgFx *fx;
    StgSparkRow *row;

    for (i = 0; i < count; i++) {
        fx = (StgFx *)func_80031618();
        if (fx != NULL) {
            fx->kind = 1;
            fx->f2 = 0x11;
            fx->f3 = kind;
            fx->f0C = idx;
            fx->f18 = 0x2E808080;
            fx->f1C = pos[0];
            fx->f1E = pos[1];
            fx->f20 = pos[2];
            if (kind != 0) {
                row = (StgSparkRow *)&D_80110BDC[idx];
                fx->f34 = row->b.f8;
                *(u32 *)((u8 *)fx + 0x38) /* PS1-layout */ = row->b.fC;
                *(u32 *)((u8 *)fx + 0x3C) /* PS1-layout */ = row->b.f10;
            } else {
                row = (StgSparkRow *)&D_80110B3C[idx];
                fx->f14 = row->a.f8;
                fx->f22 = row->a.fC;
                fx->f23 = row->a.fD;
            }
            *(s16 *)((u8 *)fx + 0x28) /* PS1-layout */ = (rsin(angle) * row->head.speed) >> 12;
            *(s16 *)((u8 *)fx + 0x2C) /* PS1-layout */ = (rcos(angle) * row->head.speed) >> 12;
            *(u16 *)((u8 *)fx + 0x2A) /* PS1-layout */ = row->head.f2;
            *(u16 *)((u8 *)fx + 0x2E) /* PS1-layout */ = row->head.f4;
            fx->f24 = row->head.f6;
        }
        angle += step + (rand() & 0x3F);
    }
}

/* Runs the state handler of a stage record: calls the function that the table D_80110C10 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_8010DE08(ObjHdr *hdr) {
    PS1_FN(StgFn, D_80110C10[((StgRec *)hdr)->f08])(((StgRec *)hdr));
}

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
/* The same function as st14's func_80105898 (identical asm: tools/families.py). */
void func_8010DE44(StgRec *arg0) {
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
        e->f3 = D_80110C00[arg0->f03].val + (rand() & 0x1F);
        e->f4 = D_80110C00[arg0->f03].h2;
        i += 1;
        e->f6 = D_80110C00[arg0->f03].h4 + (rand() & 0x3F);
    } while ((u32)(i & 0xFF) < 4U);
}

void func_8010E2D4(u32, u16, u32, s16, u8);
#ifdef NON_MATCHING
/* Read the signed radius through bytes: the entries share the record's storage. */
static s16 st0e_spark_radius(const u8 *e) {
    s16 value;
    memcpy(&value, e + 6, sizeof value); /* PS1-layout */
    return value;
}
static void st0e_spark_set_radius(u8 *e, s16 value) {
    memcpy(e + 6, &value, sizeof value); /* PS1-layout */
}
/* Updates four sparks relative to their owner, emits their line packets,
 * and reseeds expired sparks from the stage configuration and RNG. */
void func_8010DF54(StgRec *effect) {
    StgRec *owner = (StgRec *)func_80036294((s8)effect->f0C);
    u8 *entries = (u8 *)effect + 0x28; /* PS1-layout: four 8-byte entries in the record */
    u32 spark;
    for (spark = 0; spark < 4; ++spark) {
        u8 *entry = entries + spark * 8;
        if (entry[2] == 0) { /* PS1-layout */
            s32 angle = (s16)((u32)entry[1] << 8); /* PS1-layout */
            s32 yaw = (s32)entry[0] * 128; /* PS1-layout */
            s32 radial = (rsin(angle) * st0e_spark_radius(entry)) >> 12;
            s32 height = (rcos(angle) * st0e_spark_radius(entry)) >> 12;
            u16 x0 = (u16)(owner->f38.x + ((rsin(yaw) * (s16)radial) >> 12));
            u16 z0 = (u16)(owner->f38.z + ((rcos(yaw) * (s16)radial) >> 12));
            u16 y0 = (u16)(owner->f38.y + height);
            u16 x1, y1, z1;
            s32 brightness;
            radial = (rsin(angle) * (st0e_spark_radius(entry) + entry[3])) >> 12; /* PS1-layout */
            height = (rcos(angle) * (st0e_spark_radius(entry) + entry[3])) >> 12; /* PS1-layout */
            x1 = (u16)(owner->f38.x + ((rsin(yaw) * (s16)radial) >> 12));
            z1 = (u16)(owner->f38.z + ((rcos(yaw) * (s16)radial) >> 12));
            y1 = (u16)(owner->f38.y + height);
            brightness = st0e_spark_radius(entry) >= 24 ? 16 : st0e_spark_radius(entry) - 8;
            /* The target passes unwritten upper halves for the z words; the callee
             * consumes only each low half, so no uninitialised value is needed. */
            func_8010E2D4((u32)x0 | ((u32)y0 << 16), z0,
                          (u32)x1 | ((u32)y1 << 16), (s16)z1, (u8)brightness);
            if ((*(u16 *)MEMMAP_PTR(SCRATCHPAD(2)) & 1) && entry[4] != 2) /* PS1-layout */
                entry[4]--; /* PS1-layout */
            st0e_spark_set_radius(entry, (u16)st0e_spark_radius(entry) - entry[4]); /* PS1-layout */
            if (st0e_spark_radius(entry) < 8) {
                entry[0] = rand() & 0x1f; /* PS1-layout */
                entry[1] = rand() & 0x0f; /* PS1-layout */
                entry[2] = (rand() & 0x3f) + 1; /* PS1-layout */
                entry[3] = D_80110C00[effect->f03].val + (rand() & 0x1f); /* PS1-layout */
                entry[4] = D_80110C00[effect->f03].h2; /* PS1-layout */
                st0e_spark_set_radius(entry, D_80110C00[effect->f03].h4 + (rand() & 0x3f));
            }
        } else {
            entry[2]--; /* PS1-layout */
        }
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text_80109094", func_8010DF54);
#endif

/* Hands the record `rec` back to the 0x48-byte record pool at D_800A3B40: one call of func_80031988, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_8010E2B4(StgRec *rec) {
    func_80031988((u8 *)rec);
}

#ifdef NON_MATCHING
/* Queues one shaded 3D line (code 0x52) in a func_8002D4B8 slot: three rand() colour bytes scaled by arg4, the endpoints arg2 and arg0, z from arg3 and arg1. */
typedef struct {
    u32 xy0;  /*0x00*/
    u32 rgb0; /*0x04, colour | code 0x52*/
    u32 xy1;  /*0x08*/
    u32 rgb1; /*0x0C*/
    u32 z;    /*0x10*/
    u32 f14;
    u32 tpage; /*0x18*/
    u32 f1C;
} St0eSparkLine;
PS1_LAYOUT(St0eSparkLine, 0x20);
u32 *func_8002D4B8(void);
void func_8010E2D4(u32 arg0, u16 arg1, u32 arg2, s16 arg3, u8 arg4) {
    St0eSparkLine *line;
    u32 r, g, b;

    r = (rand() & 7) + 6;
    r = r * arg4;
    g = (rand() & 7) + 6;
    g = g * arg4;
    b = (rand() & 7) + 6;
    b = b * arg4;
    line = (St0eSparkLine *)func_8002D4B8(); /* no NULL check, as in the asm */
    line->xy0 = arg2;
    line->rgb1 = 0x10101;
    line->xy1 = arg0;
    line->rgb0 = ((r & 0xFF) << 16) | (((g & 0xFF) << 8) | 0x52000000) | (b & 0xFF);
    line->tpage = 0xE1000020;
    line->z = ((u32)(s32)arg3 << 16) + arg1;
}
#else
INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text_80109094", func_8010E2D4);
#endif

/* Runs the state handler of a stage record: calls the function that the table D_80110C58 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_8010E3CC(ObjHdr *hdr) {
    PS1_FN(StgFn, D_80110C58[((StgRec *)hdr)->f08])(((StgRec *)hdr));
}

/* f09 = 0, state = 0, f0B = 0, f08++. */
void func_8010E408(StgRec *arg0) {
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0B = 0;
    arg0->f08++;
}

/* One 12-byte scroll configuration row. */
typedef struct {
    s16 x0, y0, x1, y1;
    u8 step, pad;
    u16 flag;
} St0eScrollRow;
PS1_LAYOUT(St0eScrollRow, 12);
typedef struct { u8 pad[0x88]; u32 ot; } St0eScrollDB;
PS1_LAYOUT(St0eScrollDB, 0x8c);
extern St0eScrollRow D_80110C1C[];
extern u32 D_80098934[];

/* Reads the selected scroll row and scene flag, emits moves for the enabled
 * texture strips, and wraps their phase according to the direction byte. */
void func_8010E424(StgRec *rec) {
    s32 row_index = rec->f03;
    s32 phase = rec->state;
    u32 *ot;
    DR_MOVE *move;
    RECT rect;
    if (!Sce_flag_test(D_80110C1C[row_index].flag)) return;
    if ((s8)rec->f0C != 2) {
        *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) += sizeof(*move); move = PS1_P(DR_MOVE, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) - sizeof(*move));
        rect.x = D_80110C1C[row_index].x0; rect.y = D_80110C1C[row_index].y0 + phase; rect.w = 16; rect.h = 64 - phase;
        SetDrawMove(move, &rect, D_80110C1C[row_index].x0, D_80110C1C[row_index].y0 - 64);
        ot = &PS1_P(St0eScrollDB, D_80098934[0])->ot; addPrim(ot, move);
        if (phase) {
            *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) += sizeof(*move); move = PS1_P(DR_MOVE, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) - sizeof(*move));
            rect.y = D_80110C1C[row_index].y0; rect.h = phase;
            SetDrawMove(move, &rect, D_80110C1C[row_index].x0, D_80110C1C[row_index].y0 - phase);
            ot = &PS1_P(St0eScrollDB, D_80098934[0])->ot; addPrim(ot, move);
        }
    }
    phase >>= 1;
    if ((s8)rec->f0C != 1) {
        *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) += sizeof(*move); move = PS1_P(DR_MOVE, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) - sizeof(*move));
        rect.x = D_80110C1C[row_index].x1; rect.y = D_80110C1C[row_index].y1 + phase; rect.w = 8; rect.h = 32 - phase;
        SetDrawMove(move, &rect, D_80110C1C[row_index].x1, D_80110C1C[row_index].y1 - 32);
        ot = &PS1_P(St0eScrollDB, D_80098934[0])->ot; addPrim(ot, move);
        if (phase) {
            *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) += sizeof(*move); move = PS1_P(DR_MOVE, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) - sizeof(*move));
            rect.y = D_80110C1C[row_index].y1; rect.h = phase;
            SetDrawMove(move, &rect, D_80110C1C[row_index].x1, D_80110C1C[row_index].y1 - phase);
            ot = &PS1_P(St0eScrollDB, D_80098934[0])->ot; addPrim(ot, move);
        }
    }
    if (rec->f0B) rec->state = (rec->state + D_80110C1C[row_index].step) & 0x3f;
    else rec->state = (rec->state - D_80110C1C[row_index].step) & 0x3f;
}

/* Runs the state handler of a stage record: calls the function that the table D_80110C60 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_8010E7BC(ObjHdr *hdr) {
    PS1_FN(StgFn, D_80110C60[((StgRec *)hdr)->f08])(((StgRec *)hdr));
}

/* When D_800C1B62[0] != 3 or D_800C1C84 == 0x3F: f08 = 2. Otherwise f08 = 1, f09 = 0, state = 0, f0B = 0. */
void func_8010E7F8(StgRec *arg0) {
    if (D_800C1B62[0] != 3 || D_800C1C84 == 0x3F) {
        arg0->f08 = 2;
        return;
    }
    arg0->f08 = 1;
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0B = 0;
}

/* Calls D_80110C6C[f09](rec) as a StgFn. */
void func_8010E844(StgRec *arg0) {
    PS1_FN(StgFn, D_80110C6C[arg0->f09])(arg0);
}

/* func_800319F4(rec). */
void func_8010E880(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    func_800319F4(arg0);
}
extern u32 D_80110C78[];
extern u32 D_80110CA8[];

typedef s32 St0eCondFn(StgRec *);

/* Entry check for a trigger zone: while the game is in mode 3 and not all six bits of the zones-done mask D_800C1C84
 * are set (func_8010EA14 sets bit f0C), takes the player's halfword position >> 9 and finds the zone slot (0..5) whose
 * D_80110C90 box func_8010ECB0 accepts. With its bit clear, its condition true and its Sce_flag clear: f09 = 1
 * (slots 0..1) or 2, state = 0. */
void func_8010E8A0(StgRec *rec) {
    /* s8: the asm sign-extends slot (sll 24; sra 24). slot = 0 is its only init (not the dead i = 0 before a for-init that
     * hard-m7-sw29 rejected); written as a for-init instead, it gives 17 lines off, 368 vs 372 B. */
    s8 slot = 0;

    if (D_800C1B62[0] != 3 || D_800C1C84 == 0x3F) {
        rec->f08 = 2;
        return;
    }
    rec->f0C = -1;
    rec->pos.x = (s32)((u32)(u16)D_800B51C4[0] << 0x10) >> 0x19;
    rec->pos.z = (s32)((u32)(u16)D_800B51C8[0] << 0x10) >> 0x19;
    for (; slot < 6; slot++) {
        if (func_8010ECB0(rec, (slot * 4) + D_80110C90) != 0) {
            rec->f0C = slot;
            break;
        }
    }
    if (rec->f0C == -1) {
        return;
    }
    if (PS1_SRAV(D_800C1C84, rec->f0C) & 1) {
        return;
    }
    if (PS1_FN(St0eCondFn, D_80110C78[rec->f0C])(rec) == 0) {
        return;
    }
    if (Sce_flag_test(D_80110CA8[rec->f0C]) != 0) {
        return;
    }
    /* f0C is reread: Sce_flag_test may change it. SRAV masks the count (PS1_SRAV). */
    if (PS1_SRAV(3, rec->f0C) & 1) {
        rec->f09 = 1;
    } else {
        rec->f09 = 2;
    }
    rec->state = 0;
}

/* Switch on state. 0: unless mask 0x08000000 of D_80098A58 is set, pos.x and pos.z = the player's
 * D_800B51C4/D_800B51C8 halfword >> 9; when func_8010ECB0(rec, D_80110C90 + f0C * 4) != 0 state++, else f09 = 0
 * and state = 0. 1: func_80053A08(0, D_80110CC0[f0C]), D_800B526D |= 0x40, D_800C1C84 |= 1 << f0C, state++. 2:
 * when mask 0x08000000 of D_80098A58 is clear: D_800B526D &= 0xBF, f09 = 0, state = 0. */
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

/* As func_8010EA14 but testing mask 0x800000 of D_80098A58, with func_80053A08(4, D_80110CC0[f0C]) and no
 * D_800B526D changes. */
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

/* Returns 1 when (u16)((s8)pos.x - (s8)box[0]) < box[2] and (u16)((s8)pos.z - (s8)box[1]) < box[3], else 0 (box =
 * the 4-byte entry arg1). */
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

/* Returns 0 when Sce_flag_test of 0x604, 0x605 and 0x606 are all nonzero, else 1. */
s32 func_8010ED14(StgRec *arg0) {
    if (Sce_flag_test(0x604U) != 0) {
        if (Sce_flag_test(0x605U) != 0) {
            if (Sce_flag_test(0x606U) != 0) {
                return 0;
            }
        }
    }
    return 1;
}

/* Returns 1. */
s32 func_8010ED60(StgRec *arg0) {
    return 1;
}

/* For i from 0x1F down to 0: p = func_800317AC(i); at the first non-NULL p sets its flag = 1 and kind = 0 and
 * stops. Then func_800319F4(arg0). */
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
