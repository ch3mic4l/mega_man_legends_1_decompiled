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
#include "ovl/stgwatch.h"
#include "stagedata.h"
#include "actorhelpers.h"
#include "playerpos.h"
#include "plwork.h"
#include "gte.h"
#include "stgqueue.h"
#include "ovl/stgspawnpass.h"
#include "ovl/st1a_decls.h"
#include "gamehelpers.h"
extern u8 D_800B526D[]; /* an array here (one shared address register); text.c and text_80103CB8.c read it as a byte */
extern u8 D_8013975C[];
extern u8 D_8013975D;
extern u32 D_801331B4[];
void func_80124158(StgRec *);

/* Game_stage seen as a member of a one-byte record (PS1-layout), as in st09's func_801178B4 (the same function): a member access is reloaded after the stores below,
 * a plain read of the scalar is kept in a register from the first use */
typedef struct { s8 v; } Stage1;
PS1_LAYOUT(Stage1, 1);

/* Init: f00 = 1, the bytes at +0x1C and +0x1D = -1, the word at +0x14 = the word at index
 * D_800C1B61[0] of the table D_801331B4[Game_stage byte] (an address, followed with PS1_P), the
 * word at +0x18 = 0, D_8013975C = -1 (as s8), D_8013975D = 0xFF. Then a switch on the Game_stage
 * byte calls func_8001DCD0 with 0x630 (0), 0x610 (9 and 14), 0x620 (19), 0x609 (20), 0x605 (26) or
 * 0x604 (29); other stages call nothing. Last: f08 = 1, func_80124158(rec). */
void func_80124060(StgRec *record) {
    /* PS1-layout: the word at 0x18 and the bytes 0x1C and 0x1D of the record; the -1 stores are s8 so that they stay apart from the 0xFF below (u8 shares one register) */
    record->f00 = 1;
    *((s8 *)record + 0x1D) = -1;
    *((s8 *)record + 0x1C) = -1;
    *(u32 *)&record->pos = PS1_P(u32, D_801331B4[((Stage1 *)&Game_stage)->v])[D_800C1B61[0]];
    *(u32 *)((u8 *)record + 0x18) = 0; /* PS1-layout: the word 0x18..0x1B */
    *(s8 *)D_8013975C = -1;
    D_8013975D = 0xFF;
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
    record->f08 = 1;
    func_80124158(record);
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by the functest (src/pc/functest/st00_func_80111810.c, its seventh unit). */
extern u32 D_800987E8, D_800987CC, D_800989CC;
extern u32 D_80098B20[];
extern u32 D_8013974C, D_80139750, D_80139754, D_80139758;

/* The same function as st00's func_80111810, st13's func_80105088, st1d's func_801109A4 and st09's func_801179AC (identical asm under masking of the relocations; include/ovl/stgwatch.h). Walks the record's watch list (the word +0x14, entries StgWatch up to the one whose first halfword is -1) with the pairs of bytes D_8013975C
 * (a slot number of the entry's targets, a code; the list ends at a code of 0xFF, the first code is D_8013975D, which is 0xFF for an empty list):
 *   - an entry whose key is the record's signed byte +0x1C: for each pair whose code names one of the four pad classes and whose bit changed
 *     (STG_EDGE), the flag number at +0x14 of the entry's target record `slot` is set (func_8001DA8C);
 *   - another entry, when the player's cell is inside its box ((x >> 9) - x0 below w, same for z): the record's word +0x18 = the entry's address and
 *     its byte +8 = 2 and, unless byte +0x1C is -1 or D_8013975D is 0xFF, for each pair of a class: the object func_80036294(code) is
 *     set to state 2 and its handler called, or, when the bit changed, the flag set as above. The handler is picked from the scratchpad tables
 *     0x58 / 0x5C (by the object's bytes +2 and +4), 0x60 and 0x6C (by +2) for the classes 0x20, 0x40, 0x60 and 0xE0.
 * At the end the four pad words are copied to their copies. */
void func_80124158(StgRec *rec) {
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
                    if ((s8)((u8 *)w)[8] != -1 && (s1 = D_8013975C, D_8013975D != 0xFF)) { /* PS1-layout */
                        s0 = s1 + 1;
                        do {
                            ObjHdr *o;

                            switch (func_8002FE74(s0[0])) {
                            case 0x20:
                                o = (ObjHdr *)func_80036294(s0[0]);
                                if (STG_EDGE(D_800987E8, D_80139750, s0[0]) != 0) {
                                    goto notify;
                                }
                                ((u8 *)o)[8] = 2; /* PS1-layout: the state byte of the object */
                                PS1_FN(ObjCall, PS1_P(u32, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)))[o->kind])[o->sub])(o);
                                s0 += 2;
                                break;
                            case 0x40:
                                o = (ObjHdr *)func_80036294(s0[0]);
                                if (STG_EDGE(D_80098B20[0], D_8013974C, s0[0]) != 0) {
                                    goto notify;
                                }
                                ((u8 *)o)[8] = 2; /* PS1-layout */
                                PS1_FN(ObjCall, PS1_P(u32, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)))[o->kind])[o->sub])(o);
                                s0 += 2;
                                break;
                            case 0x60:
                                o = (ObjHdr *)func_80036294(s0[0]);
                                if (STG_EDGE(D_800987CC, D_80139754, s0[0]) != 0) {
                                    goto notify;
                                }
                                ((u8 *)o)[8] = 2; /* PS1-layout */
                                PS1_FN(ObjCall, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)))[o->kind])(o);
                                s0 += 2;
                                break;
                            case 0xE0:
                                o = (ObjHdr *)func_80036294(s0[0]);
                                if (STG_EDGE(D_800989CC, D_80139758, s0[0]) != 0) {
                                notify:
                                    s0 += 2;
                                    func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)s1[0] * 24 + 0x14));
                                    break;
                                }
                                ((u8 *)o)[8] = 2; /* PS1-layout */
                                PS1_FN(ObjCall, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)))[o->kind])(o);
                                s0 += 2;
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
            } else if (s1 = D_8013975C, D_8013975D != 0xFF) {
                s0 = s1 + 1;
                do {
                    u32 cur, prev;

                    switch (func_8002FE74(s0[0])) {
                    case 0x20:
                        cur = D_800987E8;
                        prev = D_80139750;
                        break;
                    case 0x40:
                        cur = D_80098B20[0];
                        prev = D_8013974C;
                        break;
                    case 0x60:
                        cur = D_800987CC;
                        prev = D_80139754;
                        break;
                    case 0xE0:
                        cur = D_800989CC;
                        prev = D_80139758;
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

        D_80139750 = v0;
        D_8013974C = v1;
        D_80139754 = v2;
        D_80139758 = v3;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80124060", func_80124158);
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
/* Spawns objects from the list the word at +0x18 points to (hdr = that address, entries from
 * hdr->list, until an entry with id == -1). For each entry with Sce_flag_test(flag) == 0, by cls:
 * 0x20 allocates with func_80031418, 0x40 with func_80031498, 0x60 with func_80031518, 0xE0 with
 * func_80031734; other classes are skipped. A non-NULL object is filled from the entry (which
 * fields depends on the class) and the pair (entry index, the object's byte +1) is appended at
 * D_8013975C. After the loop: the next pair slot gets -1 and 0xFF, the byte at +0x1C =
 * (u8)hdr->h2, the byte at +0x1D = (u8)hdr->h0, f08 = 1. */
void func_80124618(StgRec *record) {
    /* PS1-layout: the word +0x18 and the bytes 0x1C and 0x1D of the record */
    s32 i = 0;
    StgSpawnHdr *hdr = PS1_P(StgSpawnHdr, *(u32 *)((u8 *)record + 0x18)); /* PS1-layout: a word inside pos */
    StgSpawnEnt *e = PS1_P(StgSpawnEnt, hdr->list);
    u8 *pair = D_8013975C;
    u8 *w = (u8 *)record + 0x14;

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
    record->f08 = 1;
}

/* Calls D_80133234[f08](rec, D_800C4C48, rec + 0x48), then func_80125438(rec, rec + 0x48). */
void func_80124AB4(ObjHdr *h) {
    StgRec *record = (StgRec *)h;
    void *sub;

    sub = (u8 *)record + 0x48; /* PS1-layout: the halfword group at f48, wider than that one field */
    PS1_FN(StgFnArgs, D_80133234[record->f08])(record, D_800C4C48, sub);
    func_80125438(record, sub);
}

/* f00 |= 6; func_8002F9C4(rec, &f03); f40 = 0x808080; the halfwords of sub_data = 0, 0x1000, 0,
 * D_80133264[f03]; f09 = 0; f08 += 1. */
void func_80124B18(StgRec *record, void *unused, void *sub_data) {
    record->f00 |= 6;
    func_8002F9C4((u8 *)record, (u8 *)record + 3); /* PS1-layout: the address of f03 passed to func_8002F9C4 as a byte pointer */
    record->f40 = 0x808080;
    ((u16 *)sub_data)[0] = 0;
    ((u16 *)sub_data)[1] = 0x1000;
    ((u16 *)sub_data)[2] = 0;
    ((u16 *)sub_data)[3] = D_80133264[record->f03];
    record->f09 = 0;
    record->f08 = record->f08 + 1;
}

/* Calls D_8013323C[f3](fx, partner_data, sub_data). */
void func_80124BA8(StgRec *h, void *partner_data, void *sub_data) {
    StgFx *fx = (StgFx *)h;
    PS1_FN(StgFxFnArgs, D_8013323C[fx->f3])(fx, partner_data, sub_data);
}

/* Stage object step with a partner record and a sub-record (caller not visible in C): waits for the partner to reach f09 6 / f10 0x3C, ramps the sub-record's third halfword up by 0xA to 0x500, waits for f09 0xD / f10 0x14, ramps it back down to 0, then idles (state f09 0 to 4). */
void func_80124BE4(StgFx *fx, void *partner_h, void *sub_h) {
    StgRec *partner = (StgRec *)partner_h;
    s16 *sub = (s16 *)sub_h;

    switch (fx->f09) {
    case 0:
        if ((partner->f09 == 6) && (partner->f10 == 0x3C)) { /* NEEDED: the partner fields are re-read at each use (a local copy changes the codegen) */
            fx->f09++;
        }
        break;
    case 1:
        sub[2] += 0xA;
        if (sub[2] == 0x500) {
            fx->f09++;
        }
        break;
    case 2:
        if ((partner->f09 == 0xD) && (partner->f10 == 0x14)) {
            fx->f09++;
        }
        break;
    case 3:
        sub[2] -= 0xA;
        if (sub[2] == 0) {
            fx->f09++;
        }
        break;
    case 4:
        break;
    }
}

/* Sibling of func_80124BE4 / func_80124E50 (same four-state switch on f09 over a partner record and a sub-record halfword); the constants differ, see the body. */
void func_80124CBC(StgFx *fx, void *partner_h, void *sub_h) {
    StgRec *partner = (StgRec *)partner_h;
    s16 *sub = (s16 *)sub_h;

    switch (fx->f09) {
    case 0:
        if ((partner->f09 == 6) && (partner->f10 == 0x3C)) { /* NEEDED: the partner fields are re-read at each use (a local copy changes the codegen) */
            fx->f09++;
        }
        break;
    case 1:
        sub[2] -= 0xA;
        if (sub[2] == -0x500) {
            fx->f09++;
        }
        break;
    case 2:
        if ((partner->f09 == 0xD) && (partner->f10 == 0x14)) {
            fx->f09++;
        }
        break;
    case 3:
        sub[2] += 0xA;
        if (sub[2] == 0) {
            fx->f09++;
        }
        break;
    case 4:
        break;
    }
}

void func_801254E8(StgRec *obj, StgRec *partner);
/* Handler of a stage object with a partner record and a sub-record (caller not visible in C): f09 0 waits for the partner's f09 to be 3, runs func_801254E8
 * while the partner's f10 is within 5..0x35 and advances f09 when f10 reaches 0x3F; f09 1 counts the halfword at sub[3] up by 0x10 and advances f09 at 0x400. */
void func_80124D94(StgFx *obj, void *partner_h, void *sub_h) {
    StgRec *partner = (StgRec *)partner_h;
    s16 *sub = (s16 *)sub_h;

    switch (obj->f09) {
    case 0:
        if (partner->f09 == 3) {
            if (((u32)partner->f10 - 5u) < 0x31) {
                func_801254E8((StgRec *)obj, partner);
            }
            if (partner->f10 == 0x3F) {
                obj->f09++;
            }
        }
        break;
    case 1:
        sub[3] += 0x10;
        if (sub[3] == 0x400) {
            obj->f09++;
        }
        break;
    case 2: /* empty: with only cases 0 and 1 cc1 compiles a compare chain in case order, not the original's tree (as func_8010C484) */
        break;
    }
}

/* Same shape as func_80124BE4 on the sub-record's second halfword: partner f09 6 / f10 0xE spawns func_801255CC, the halfword falls by 0x400 to 0x800, then partner f10 0x1E, then falls by 0x80 to 0. */
void func_80124E50(StgFx *fx, void *partner_h, void *sub_h) {
    StgRec *partner = (StgRec *)partner_h;
    s16 *sub = (s16 *)sub_h;

    switch (fx->f09) {
    case 0:
        if ((partner->f09 == 6) && (partner->f10 == 0xE)) {
            func_801255CC((StgRec *)fx);
            fx->f09++;
        }
        break;
    case 1:
        sub[1] -= 0x400;
        if (sub[1] == 0x800) {
            fx->f09++;
        }
        break;
    case 2:
        if ((partner->f09 == 6) && (partner->f10 == 0x1E)) {
            fx->f09++;
        }
        break;
    case 3:
        sub[1] -= 0x80;
        if (sub[1] == 0) {
            fx->f09++;
        }
        break;
    case 4:
        break;
    }
}

/* Sibling of func_80124BE4 / func_80124E50 (same four-state switch on f09 over a partner record and a sub-record halfword); the constants differ, see the body. */
void func_80124F4C(StgFx *fx, void *partner_h, void *sub_h) {
    StgRec *partner = (StgRec *)partner_h;
    s16 *sub = (s16 *)sub_h;

    switch (fx->f09) {
    case 0:
        if ((partner->f09 == 6) && (partner->f10 == 0xA)) {
            func_801255CC((StgRec *)fx);
            fx->f09++;
        }
        break;
    case 1:
        sub[1] -= 0x400;
        if (sub[1] == 0x800) {
            fx->f09++;
        }
        break;
    case 2:
        if ((partner->f09 == 6) && (partner->f10 == 0x1E)) {
            fx->f09++;
        }
        break;
    case 3:
        sub[1] -= 0x80;
        if (sub[1] == 0) {
            fx->f09++;
        }
        break;
    case 4:
        break;
    }
}

/* Sibling of func_80124BE4 / func_80124E50 (same four-state switch on f09 over a partner record and a sub-record halfword); the constants differ, see the body. */
void func_80125048(StgFx *fx, void *partner_h, void *sub_h) {
    StgRec *partner = (StgRec *)partner_h;
    s16 *sub = (s16 *)sub_h;

    switch (fx->f09) {
    case 0:
        if ((partner->f09 == 5) && (partner->f10 == 8)) {
            func_801255CC((StgRec *)fx);
            fx->f09++;
        }
        break;
    case 1:
        sub[1] -= 0x400;
        if (sub[1] == 0x800) {
            fx->f09++;
        }
        break;
    case 2:
        if ((partner->f09 == 6) && (partner->f10 == 0x1E)) {
            fx->f09++;
        }
        break;
    case 3:
        sub[1] -= 0x80;
        if (sub[1] == 0) {
            fx->f09++;
        }
        break;
    case 4:
        break;
    }
}

/* Sibling of func_80124BE4 / func_80124E50 (same four-state switch on f09 over a partner record and a sub-record halfword); the constants differ, see the body. */
void func_80125144(StgFx *fx, void *partner_h, void *sub_h) {
    StgRec *partner = (StgRec *)partner_h;
    s16 *sub = (s16 *)sub_h;

    switch (fx->f09) {
    case 0:
        if ((partner->f09 == 6) && (partner->f10 == 0xC)) {
            func_801255CC((StgRec *)fx);
            fx->f09++;
        }
        break;
    case 1:
        sub[1] -= 0x400;
        if (sub[1] == 0x800) {
            fx->f09++;
        }
        break;
    case 2:
        if ((partner->f09 == 6) && (partner->f10 == 0x1E)) {
            fx->f09++;
        }
        break;
    case 3:
        sub[1] -= 0x80;
        if (sub[1] == 0) {
            fx->f09++;
        }
        break;
    case 4:
        break;
    }
}

/* Switch on fx f09 (sub is a s16 array). Case 0: when the partner's f09 == 6 and its f10 == 8:
 * func_801255CC(fx) and f09++. Case 1: sub[1] -= 0x400; when it == 0x800: f09++. Case 2: when the
 * partner's f09 == 6 and its f10 == 0x1E: f09++. Case 3: sub[1] -= 0x80; when it == 0: f09++.
 * Case 4: nothing. */
void func_80125240(StgFx *fx, void *h1, void *h2) {
    StgRec *partner = (StgRec *)h1;
    s16 *sub = (s16 *)h2;

    switch (fx->f09) {
    case 0:
        if ((partner->f09 == 6) && (partner->f10 == 8)) {
            func_801255CC((StgRec *)fx);
            fx->f09++;
        }
        break;
    case 1:
        sub[1] -= 0x400;
        if (sub[1] == 0x800) {
            fx->f09++;
        }
        break;
    case 2:
        if ((partner->f09 == 6) && (partner->f10 == 0x1E)) {
            fx->f09++;
        }
        break;
    case 3:
        sub[1] -= 0x80;
        if (sub[1] == 0) {
            fx->f09++;
        }
        break;
    case 4:
        break;
    }
}

/* Same as func_80125240 except that case 0 waits for the partner's f09 == 4 (not 6) with f10
 * == 8: switch on fx f09 (sub is a s16 array). Case 1: sub[1] -= 0x400; when it == 0x800: f09++.
 * Case 2: when the partner's f09 == 6 and its f10 == 0x1E: f09++. Case 3: sub[1] -= 0x80; when
 * it == 0: f09++. Case 4: nothing. */
void func_8012533C(StgFx *fx, void *h1, void *h2) {
    StgRec *partner = (StgRec *)h1;
    s16 *sub = (s16 *)h2;

    switch (fx->f09) {
    case 0:
        if ((partner->f09 == 4) && (partner->f10 == 8)) {
            func_801255CC((StgRec *)fx);
            fx->f09++;
        }
        break;
    case 1:
        sub[1] -= 0x400;
        if (sub[1] == 0x800) {
            fx->f09++;
        }
        break;
    case 2:
        if ((partner->f09 == 6) && (partner->f10 == 0x1E)) {
            fx->f09++;
        }
        break;
    case 3:
        sub[1] -= 0x80;
        if (sub[1] == 0) {
            fx->f09++;
        }
        break;
    case 4:
        break;
    }
}

/* Sets the words at +0x18, +0x20, +0x28 to 0x1000 and +0x1C, +0x24, +0x2C, +0x30, +0x34 to 0;
 * scale (0x11A0, 0x11A0, 0x11A0) when f03 == 2, else (0x1000, sub[1], 0x1000); then ScaleMatrix
 * on the matrix at +0x18, RotMatrixY(sub[2]) and RotMatrixZ(sub[3]) on it. */
void func_80125438(StgRec *record, s16 *sub) {
    VECTOR scale;
    MATRIX *matrix;

    *(s32 *)((u8 *)record + 0x18) = 0x1000; /* PS1-layout */
    record->f1C = 0;
    record->f20 = 0x1000;
    record->f24 = 0;
    record->f28 = 0x1000;
    record->f2C = 0;
    record->f30 = 0;
    record->f34 = 0;
    if (record->f03 == 2) {
        scale.vz = 0x11A0;
        scale.vy = 0x11A0;
        scale.vx = 0x11A0;
    } else {
        scale.vz = 0x1000;
        scale.vx = 0x1000;
        scale.vy = sub[1];
    }
    scale.pad = 0;
    matrix = (MATRIX *)((u8 *)record + 0x18) /* PS1-layout */;
    ScaleMatrix(matrix, &scale);
    RotMatrixY(sub[2], matrix);
    RotMatrixZ(sub[3], matrix);
}

u32 *func_8002D464(void);

/* Adds a red quad at the object's position (f38) to the frame's packets (func_8002D464 allocates it). The shade comes from the partner's
 * counter f10 minus 5 (low byte): rising for 0..15, full (0x80) for 16..32, falling (48 - age) above 32. */
void func_801254E8(StgRec *obj, StgRec *partner) {
    u32 age = ((u32)partner->f10 - 5) & 255;
    StgPos *position = &obj->f38;
    u32 *packet = func_8002D464();

    if (age < 16) {
        packet[1] = 0x2E000000 | age * 8;
    } else if (age > 32) {
        packet[1] = 0x2E000000 | ((u32)(48 - age) * 8);
    } else {
        packet[1] = 0x2E000080;
    }
    packet[2] = ((position->x - 24) & 65535) | ((u32)(position->y + 36) << 16);
    packet[4] = position->z - 16;
    packet[7] = 0x7FA0;
    packet[9] = 0x7FBF;
    packet[3] = 0x3D4860A0;
    packet[5] = 0x002E60BF;
    packet[6] = 8;
    packet[8] = 8;
}

/* fx = func_80031618(); when non-NULL: flag = 1, kind = 0x1C, f3 = 0, f0C = rec f01, f0D = rec
 * f03. */
void func_801255CC(StgRec *record) {
    StgFx *spawned;

    spawned = (StgFx *)func_80031618();
    if (spawned != NULL) {
        ((ObjHdr *)spawned)->flag = 1;
        ((ObjHdr *)spawned)->kind = 0x1C;
        spawned->f3 = 0;
        spawned->f0C = record->f01;
        spawned->f0D = record->f03;
    }
}

/* Build the staged object matrix and the derived attachment position.
 * Substate zero copies the owner matrix; substates one and two are written
 * as separate identical arms (one `||` arm folds into a range test).
 * The other substates rotate and scale the local matrix through GTE helpers.
 * Preserve helper-visible writes and reload anchor coordinates after the call. */
void func_80125628(ObjHdr *header) {
    StgRec *record = (StgRec *)header;
    VECTOR scale;
    SVECTOR rotation;
    SVECTOR position;
    StgRec *anchor;
    s32 substate;

    switch (record->f08) {
    case 0:
        record->f00 |= 6;
        func_8002F9C4((u8 *)record, (u8 *)record + 3 /* PS1-layout */);
        record->f40 = 0x808080;
        record->f08++;
        /* fallthrough */
    case 1:
        substate = record->f09;
        if (substate == 0) {
            anchor = (StgRec *)func_80036294(*(u8 *)&record->f0C); /* unsigned load (lbu) of the s8 field */
            *(MATRIX *)((u8 *)record + 0x18) = *(MATRIX *)((u8 *)anchor + 0x1E8); /* PS1-layout */
            rotation.vx = 0;
            rotation.vy = (u32)((StgMove *)record)->ang.y + 0x5DCu;
            rotation.vz = 0;
            ApplyMatrixSV((MATRIX *)((u8 *)anchor + 0x1E8) /* PS1-layout */, &rotation, &position);
            record->f38.x = position.vx + anchor->f180[0].vx;
            record->f38.y = position.vy + anchor->f180[0].vy;
            record->f38.z = position.vz + anchor->f180[0].vz;
        } else if (substate == 1) {
            rotation.vx = 0;
            rotation.vy = 0;
            rotation.vz = 0x200;
            RotMatrixYXZ(&rotation, (MATRIX *)((u8 *)record + 0x18) /* PS1-layout */);
            scale.vx = 0x200;
            scale.vy = 0x200;
            scale.vz = 0x200;
            ScaleMatrix((MATRIX *)((u8 *)record + 0x18) /* PS1-layout */, &scale);
            rotation.vx = 0;
            rotation.vy = ((StgMove *)record)->ang.y;
            rotation.vz = 0;
            ApplyMatrixSV((MATRIX *)((u8 *)record + 0x18) /* PS1-layout */, &rotation, &position);
            record->f38.x = position.vx;
            record->f38.y = position.vy;
            record->f38.z = position.vz;
        } else if (substate == 2) {
            rotation.vx = 0;
            rotation.vy = 0;
            rotation.vz = 0x200;
            RotMatrixYXZ(&rotation, (MATRIX *)((u8 *)record + 0x18) /* PS1-layout */);
            scale.vx = 0x200;
            scale.vy = 0x200;
            scale.vz = 0x200;
            ScaleMatrix((MATRIX *)((u8 *)record + 0x18) /* PS1-layout */, &scale);
            rotation.vx = 0;
            rotation.vy = ((StgMove *)record)->ang.y;
            rotation.vz = 0;
            ApplyMatrixSV((MATRIX *)((u8 *)record + 0x18) /* PS1-layout */, &rotation, &position);
            record->f38.x = position.vx;
            record->f38.y = position.vy;
            record->f38.z = position.vz;
        } else if (substate == 3) {
            rotation.vx = 0;
            rotation.vy = 0;
            rotation.vz = 0;
            RotMatrixYXZ(&rotation, (MATRIX *)((u8 *)record + 0x18) /* PS1-layout */);
            scale.vx = 0x800;
            scale.vy = 0x800;
            scale.vz = 0x800;
            ScaleMatrix((MATRIX *)((u8 *)record + 0x18) /* PS1-layout */, &scale);
        }
        break;
    }
}


void func_80125E80(void);
extern u32 D_801335A8[];

/*
 * Per-frame step of a stage object (the same code as st13's func_80108530, identical asm) with a state table D_801335A8 (indexed by the byte at +0x08). When the byte at +0x03
 * is 0xFF it calls func_80125E80 and func_80031A4C(obj) and returns. Otherwise it runs the state handler and, unless scene flag
 * 0x7B0 is set, sets the colour word at +0x40: it projects three points (the player's D_800B51C4, an edge point at (-0x200, 0, 0)
 * turned by the angle at +0x0C and moved by the position at +0x38, and that position itself), tests where the player's projection
 * lies against the other two (by depth, then by screen x) and stores 0x2404040 when the test says "behind", else 0x808080.
 * What the object is (a door?) is not known; this reads like a front/behind shading of it.
 */
void func_80125840(ObjHdr *h) {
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
        func_80125E80();
        func_80031A4C((u8 *)obj);
        return;
    }
    PS1_FN(StgFn, D_801335A8[obj->f08])(obj);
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
void func_80125B34(StgRec *record) {
    record->f00 |= 2;
    record->f08++;
}

/* When Sce_flag_test(0x7B1) != 0 and the word at +0x44 equals Map_cell_tile(player pos): f08 = 2,
 * f0B = 0x10, func_8001DA8C(0x7B2), func_8001A050(0x105, &f38). */
void func_80125B50(StgRec *arg0) {
    /* unused frame slot shared with the sibling functions st09:func_80119390, st09:func_80119D6C, st0e:func_8010D118 (in other stage overlays): the same 80 B frame, registers saved at sp+72/76, unused local area sp+16..71 */
    s32 pad[14]; /* unused: the original frame is larger than the locals need */

    if ((Sce_flag_test(0x7B1U) != 0) && (*(u32 *)((u8 *)arg0 + 0x44) == Map_cell_tile((s16 *)&((PL_WORK *)D_800B51B0)->pos))) { /* PS1-layout: word over f44/f46 */
        arg0->f08 = 2;
        arg0->f0B = 0x10;
        func_8001DA8C(0x7B2U);
        func_8001A050(0x105, &arg0->f38);
    }
}

/* Sets the matrix words at +0x18, +0x20, +0x28 to 0x1000 and +0x1C, +0x24 to 0, then the halfword
 * at +0x18 = (u32)f0B << 8, RotMatrixY((s32)f0C << 10) on the matrix at +0x18, and f0B -= 1. When
 * f0B is then 0: f08 += 1, f00 &= 0xFD, func_8001A008(0x185, 0, 0), func_8001DCD0(0x7B2), and the
 * node of the STAGE_IDX record indexed by the word at +0x44 is set to the word at +0x30. */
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

/* When Sce_flag_test(0x7B0) != 0: only if Sce_flag_test(0x7B1) == 0 does the setup run. Otherwise
 * (0x7B0 clear): the setup runs when the word at +0x44 != Map_cell_tile(D_800B51C4), followed by
 * func_8001DCD0(0x7B1). Setup: f0B = 0x10; the matrix words at +0x18, +0x20, +0x28 = 0x1000, +0x1C
 * and +0x24 = 0, then the halfword at +0x18 = 0; f08 = (u8)(f08 + 1); RotMatrixY((s32)f0C << 10)
 * on the matrix at +0x18; f00 |= 2; func_8001DA8C(0x7B2); func_8001A050(0x106, &f38). */
void func_80125C88(StgRec *r) {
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

/* f0B -= 1; when it is 0: f08++, func_8001A008(0x186, 0, 0), func_8001DCD0(0x7B2). Always
 * after that: the matrix words at +0x18, +0x20, +0x28 = 0x1000 and +0x1C, +0x24 = 0, the halfword at
 * +0x18 = (u32)(0x10 - f0B) << 8, RotMatrixY((s32)f0C << 10) on the matrix at +0x18. */
void func_80125DB4(StgRec *record) {
    record->f0B = record->f0B - 1;
    if (record->f0B == 0) {
        record->f08++;
        func_8001A008(0x186, 0, 0);
        func_8001DCD0(0x7B2U);
    }
    /* word stores into the matrix at +0x18 (diagonal 0x1000), then the first halfword rewritten: kept as the original does */
    *(u32 *)((u8 *)record + 0x18) = 0x1000; /* PS1-layout */
    *(u32 *)((u8 *)record + 0x20) = 0x1000; /* PS1-layout */
    *(u32 *)((u8 *)record + 0x28) = 0x1000; /* PS1-layout */
    *(u32 *)((u8 *)record + 0x1C) = 0; /* PS1-layout */
    *(u32 *)((u8 *)record + 0x24) = 0; /* PS1-layout */
    *(s16 *)((u8 *)record + 0x18) = (u32)(0x10 - record->f0B) << 8; /* PS1-layout */
    RotMatrixY((u32)(s32)record->f0C << 0xA, (MATRIX *)((u8 *)record + 0x18) /* PS1-layout */);
}

/* The node of the STAGE_IDX record indexed by the word at +0x44 is set to the word at +0x2C; f08 =
 * 0. */
void func_80125E54(StgRec *door) {
    /* PS1-layout: the words at 0x2C and 0x44 of the record */
    s32 *record_words = (s32 *)door;

    ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[record_words[17]].node = record_words[11];
    door->f08 = 0;
}

#ifdef NON_MATCHING
extern StgSpawnMap D_80133458[];
extern u16 D_80133598[];
extern u8 D_800C1B8E[];

/* FUNCTIONAL: equivalence checked against the asm by the functest (src/pc/functest/stg_spawn_pass.c, its sixth and seventh units). Same asm as st13 func_80108B70 under masking of the relocations (932 B); the best hand form of that
 * body was 167 to 181 differing lines (docs/hard-m7-sweep71.md); this form is 149 (docs/hard-m7-stagebig1.md, stagebig2 r1). The asm has a dead 8-byte copy of the tile's position to the stack (not written here).
 * The stage spawn pass (the shape of st13 func_80108B70, include/ovl/stgspawnpass.h): when the table D_80133458 has an entry for the stage
 * and entry point (Game_stage, D_800C1B61), it walks the tiles of the scratchpad window (x from TILEWIN_X0 to X1, y from Y0 to Y1) and, for each tile index > 0, the entry's list of spawn
 * rows (ended by a row whose head word is 0). Each row whose key word equals the first word of the tile's node makes two objects (class 0x2F, state 5; the high nibble of
 * kind[k] is f03, the low nibble the turn f0C in quarters), placed at the tile's position plus the row's offsets and the turn's offset pair, with the matrix at +0x18 turned about Y. The counter
 * D_800C1B8E is bumped once per row, and the running count goes into each object's f0D. */
void func_80125E80(void) {
    s32 x0, x1, y0, y1;
    s32 y;
    s32 count;
    s32 key;
    StgSpawnRow *rows;
    StgSpawnRow *row;
    s32 mi;
    StgRec *o;
    u8 *rec;
    s32 found;
    s32 x;
    s32 cell;
    s32 off;
    s32 i;

    rows = 0;
    found = 0;
    for (mi = 0; D_80133458[mi].stage != 0xFF; mi++) {
        if (Game_stage[0] == D_80133458[mi].stage && D_800C1B61[0] == D_80133458[mi].entry) {
            found = 1;
            rows = PS1_P(StgSpawnRow, D_80133458[mi].rows);
            break;
        }
    }
    if (found) {
        count = D_800C1B8E[0];
        y = y0 = TILEWIN_Y0;
        y1 = TILEWIN_Y1;
        x0 = TILEWIN_X0;
        x1 = TILEWIN_X1;
        for (; y < y1; y++) {
            for (x = x0; x < x1; x++) {
                cell = (PS1_P(s16, TILEWIN_MAP) + (x - x0))[(y - y0) * TILEWIN_WIDTH];
                if (cell > 0) {
                    off = cell * 12;
                    key = *PS1_P(u32, IDX_TILE_NODE(off));
                    row = rows;
                    do {
                        if (row->key == key) {
                            for (i = 0; i < 2; i++) {
                                rec = func_80031734();
                                if (rec != NULL) {
                                    o = (StgRec *)rec;
                                    o->f00 = 5;
                                    o->f02 = 0x2F;
                                    o->f03 = row->kind[i] >> 4;
                                    func_8002F9C4(rec, &o->f03);
                                    o->f0C = row->kind[i] & 0xF;
                                    o->f0D = count;
                                    o->f38.x = IDX_TILE_X(off) + row->dx + D_80133598[o->f0C * 2];
                                    o->f38.z = IDX_TILE_Z(off) + row->dz + D_80133598[o->f0C * 2 + 1];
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
                            }
                            count++;
                            D_800C1B8E[0]++;
                        }
                        row++;
                    } while (row->head != 0);
                }
            }
        }
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80124060", func_80125E80);
#endif

/* Calls D_801335C0[f08](rec, D_800C4C48, &f48), then func_8012642C(rec, &f48). */
void func_80126224(ObjHdr *h) {
    StgRec *record = (StgRec *)h;
    void *sub;

    sub = &record->f48;
    PS1_FN(StgFnArgs, D_801335C0[record->f08])(record, D_800C4C48, sub);
    func_8012642C(record, sub);
}

/* f00 |= 6; func_8002F9C4(rec, NULL); f40 = 0x808080; when f03 == 0: f38.y = 0x100; f09 = 0; f08 =
 * (u8)(f08 + 1). */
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

/* Calls D_801335C8[f3](fx, scene_data, sub_data). */
void func_801262EC(StgRec *h, void *scene_data, void *sub_data) {
    StgFx *fx = (StgFx *)h;
    PS1_FN(StgFxFnArgs, D_801335C8[fx->f3])(fx, scene_data, sub_data);
}

/* Effect handler of D_801335C8 (StgFxFnArgs; the third argument is not used): state 0 waits until byte 9 of the part scene_data is
 * 0x19 and its word at +0x10 is 5, then goes to state 1; state 1 lowers f38.y by 0x20 each frame and, at 0, goes to state 2. */
void func_80126328(StgFx *fx, void *scene_data, void *unused) { /* a StgFxFnArgs handler: the third argument is not used */
    u8 state = fx->f09; /* a u8 local: as a u32 or an s32, 7 differing lines, size 128 -> 124 B (formlint) */

    switch (state) {
    case 0:
        if (((u8 *)scene_data)[9] == 0x19 && *(s32 *)((u8 *)scene_data + 0x10) == 5) { /* PS1-layout */
            fx->f09 = state + 1;
        }
        break;
    case 1:
        fx->f38.y -= 0x20;
        if (fx->f38.y == 0) {
            fx->f09 = fx->f09 + 1;
        }
        break;
    case 2: /* the state both earlier states lead to: nothing to do */
        break;
    }
}

/* Effect handler of D_801335C8 (StgFxFnArgs; the third argument is not used): state 0 waits until the scene record scene_data has
 * f09 4 and f10 0x55, then goes to state 1; state 1 raises f38.y by 8 each frame and, at 0x100, goes to state 2. */
void func_801263A8(StgFx *fx, void *scene_data, void *unused) { /* a StgFxFnArgs handler: the third argument is not used */
    StgRec *scene = (StgRec *)scene_data; /* the scene record the dispatcher func_801262EC passes on */
    s32 state = fx->f09;

    switch (state) {
    case 0:
        if (scene->f09 == 4 && scene->f10 == 0x55) {
            fx->f09++;
        }
        break;
    case 1:
        fx->f38.y += 8;
        if (fx->f38.y == 0x100) {
            fx->f09++;
        }
        break;
    case 2:
        break;
    }
}

/* Builds the object's rotation matrix at +0x18 (identity scaled by 0x1000 on every axis,
 * i.e. unscaled), then turns it about Y by the signed byte f0C << 6. Called by
 * func_80126224 after the state handler; the second parameter is not used. */
void func_8012642C(void *h, void *unused) {
    StgRec *rec = (StgRec *)h;
    MATRIX *m = (MATRIX *)((u8 *)rec + 0x18); /* PS1-layout */
    VECTOR scale;

    *(u32 *)((u8 *)rec + 0x18) = 0x1000; /* PS1-layout */
    rec->f1C = 0;
    rec->f20 = 0x1000;
    rec->f24 = 0;
    rec->f28 = 0x1000;
    rec->f2C = 0;
    rec->f30 = 0;
    rec->f34 = 0;
    scale.vx = 0x1000;
    scale.vy = 0x1000;
    scale.vz = 0x1000;
    scale.pad = 0;
    ScaleMatrix(m, &scale);
    RotMatrixY((u32)(s32)(s8)rec->f0C << 6, m);
}

/* Calls D_801335D0[f08](rec), then func_801273A0(rec); when (s8)f0F != 0: func_8012751C(rec). */
void func_801264AC(ObjHdr *h) {
    StgRec *record = (StgRec *)h;
    PS1_FN(StgFn, D_801335D0[record->f08])(record);
    func_801273A0(record);
    if ((s8)record->f0F != 0) {
        func_8012751C(record);
    }
}

/* Calls D_801335DC[f3](fx). */
void func_80126514(StgRec *h) {
    StgFx *fx = (StgFx *)h;
    PS1_FN(StgFxFn, D_801335DC[fx->f3])(fx);
}

/* The word at +0x44 = 0. When Sce_flag_test(0x5A) != 0: func_8003AC9C(Map_cell_tile(D_8013361C),
 * 0x10060200) and the same with D_8013361C + 0x28 and 0x10060300, f08 = 2, return. Otherwise:
 * func_8012742C(rec), f0C = 0, f0D = 0, f0F = 1, func_8012748C(rec). */
void func_80126550(StgFx *h) {
    *(u32 *)((u8 *)((StgRec *)h) + 0x44) = 0; /* PS1-layout: a word over f44 and f46 */
    if (Sce_flag_test(0x5AU) != 0) {
        func_8003AC9C(Map_cell_tile((s16 *)D_8013361C), 0x10060200);
        func_8003AC9C(Map_cell_tile((s16 *)(D_8013361C + 0x28)), 0x10060300);
        ((StgRec *)h)->f08 = 2;
        return;
    }
    func_8012742C((StgRec *)h);
    ((StgRec *)h)->f0C = 0;
    ((StgRec *)h)->f0D = 0;
    ((StgRec *)h)->f0F = 1;
    func_8012748C((StgRec *)h);
}

/* The word at +0x44 = 0. When Sce_flag_test(0x5B) != 0: func_8003AC9C(Map_cell_tile(D_80133624),
 * 0x10060200) and the same with D_80133624 + 0x28 and 0x10060300, f08 = 2, return. Otherwise:
 * func_8012742C(rec), f0C = 0, f0D = 0, f0F = 1, func_8012748C(rec). */
void func_801265F4(StgFx *h) {
    *(u32 *)((u8 *)((StgRec *)h) + 0x44) = 0; /* PS1-layout: a word over f44 and f46 */
    if (Sce_flag_test(0x5BU) != 0) {
        func_8003AC9C(Map_cell_tile((s16 *)D_80133624), 0x10060200);
        func_8003AC9C(Map_cell_tile((s16 *)(D_80133624 + 0x28)), 0x10060300);
        ((StgRec *)h)->f08 = 2;
        return;
    }
    func_8012742C((StgRec *)h);
    ((StgRec *)h)->f0C = 0;
    ((StgRec *)h)->f0D = 0;
    ((StgRec *)h)->f0F = 1;
    func_8012748C((StgRec *)h);
}

/* The word at +0x44 = 0. When Sce_flag_test(0x5C) != 0: func_8003AC9C(Map_cell_tile(D_8013362C),
 * 0x10060200) and the same with D_8013362C + 0x28 and 0x10060300, f08 = 2, return. Otherwise:
 * func_8012742C(rec), f0C = 0, f0D = 0, f0F = 1, func_8012748C(rec). */
void func_80126698(StgFx *h) {
    *(u32 *)((u8 *)((StgRec *)h) + 0x44) = 0; /* PS1-layout: a word over f44 and f46 */
    if (Sce_flag_test(0x5CU) != 0) {
        func_8003AC9C(Map_cell_tile((s16 *)D_8013362C), 0x10060200);
        func_8003AC9C(Map_cell_tile((s16 *)(D_8013362C + 0x28)), 0x10060300);
        ((StgRec *)h)->f08 = 2;
        return;
    }
    func_8012742C((StgRec *)h);
    ((StgRec *)h)->f0C = 0;
    ((StgRec *)h)->f0D = 0;
    ((StgRec *)h)->f0F = 1;
    func_8012748C((StgRec *)h);
}

/* The word at +0x44 = 0; func_8012742C(rec); f0C = 0, f0D = 0, f0F = 1; func_8012748C(rec). */
void func_8012673C(StgFx *h) {
    *(u32 *)((u8 *)h + 0x44) = 0; /* PS1-layout: a word over f44 and f46, one store */
    func_8012742C(((StgRec *)h));
    ((StgRec *)h)->f0C = 0;
    ((StgRec *)h)->f0D = 0;
    ((StgRec *)h)->f0F = 1;
    func_8012748C(((StgRec *)h));
}

/* The word at +0x44 = 0. When Sce_flag_test(0x56) != 0: func_8003AC9C(Map_cell_tile(D_8013363C),
 * 0x10060100) and, with D_8013363C + 0x28, 0x10060102; f08 = 2; return. Otherwise: f02 = 0x2F,
 * func_8012742C(rec), f02 = 0x36, f0C = 0, f0D = 0, f0F = 1, func_8012748C(rec). */
void func_80126780(StgFx *fx) {
    *(u32 *)((u8 *)((StgRec *)fx) + 0x44) = 0; /* PS1-layout: a word over f44 and f46 */
    if (Sce_flag_test(0x56U) != 0) {
        func_8003AC9C(Map_cell_tile((s16 *)D_8013363C), 0x10060100);
        func_8003AC9C(Map_cell_tile((s16 *)(D_8013363C + 0x28)), 0x10060102);
        ((StgRec *)fx)->f08 = 2;
        return;
    }
    ((StgRec *)fx)->f02 = 0x2F;
    func_8012742C((StgRec *)fx);
    ((StgRec *)fx)->f02 = 0x36;
    ((StgRec *)fx)->f0C = 0;
    ((StgRec *)fx)->f0D = 0;
    ((StgRec *)fx)->f0F = 1;
    func_8012748C((StgRec *)fx);
}

/* When f03 of the record whose address is the word at +0x44 is 4: f02 = 0x2F. Then, always:
 * func_8012742C(rec), f02 = 0x36, f0C = 1, f0D = 1, f0F = 0. */
void func_80126830(StgFx *fx) {
    if (PS1_P(StgRec, *(u32 *)((u8 *)((StgRec *)fx) + 0x44))->f03 == 4) { /* PS1-layout: the stored address is a word over f44 and f46 */
        ((StgRec *)fx)->f02 = 0x2F;
    }
    func_8012742C((StgRec *)fx);
    ((StgRec *)fx)->f02 = 0x36;
    ((StgRec *)fx)->f0C = 1;
    ((StgRec *)fx)->f0D = 1;
    ((StgRec *)fx)->f0F = 0;
}

/* The word at +0x44 = 0; func_8012742C(rec); f0C = 2; f0F = 0; f0D = (f03 != 6). */
void func_80126890(StgFx *fx) {
    StgRec *r = (StgRec *)fx;

    *(u32 *)((u8 *)r + 0x44) = 0; /* PS1-layout: a word over f44 and f46 */
    func_8012742C(r);
    r->f0C = 2;
    r->f0F = 0;
    r->f0D = r->f03 != 6;
}

/* Calls D_801335FC[f3](fx). */
void func_801268D8(StgRec *h) {
    StgFx *fx = (StgFx *)h;
    PS1_FN(StgFxFn, D_801335FC[fx->f3])(fx);
}

/* Switch on f09. Case 0: when the word D_800C1C84[0] has mask 0x1: f09++. Case 1: when D_80098A58
 * has no mask 0x08000000: func_80053A08(0, 0xB), clear mask 0x1 in D_800C1C84[0], set mask 0x40 in
 * D_800B526D[0], f09++. Case 2: when D_80098A58 has no mask 0x08000000: if Sce_flag_test(0x5A) !=
 * 0, f09++; otherwise clear mask 0x40 in D_800B526D[0] and f09 = 0. Case 3: when (s8)f0E == 0x20:
 * func_8001A008(0x105, 0, 0); then f0E -= 1 (stored as s8), and when it is 0: func_8001A008(0x185,
 * 0, 0), func_8003AC9C(Map_cell_tile(D_8013361C), 0x10060200), the same with D_8013361C + 0x28 and
 * 0x10060300, clear mask 0x40 in D_800B526D[0], f08 = 2. */
void func_80126914(StgFx *fx) {
    s32 phase;
    s32 countdown;
    u32 phase_byte;

    phase_byte = ((StgRec *)fx)->f09;
    phase = phase_byte & 0xFF; /* mask 0xFF kept: without it 19 differing lines, size 476 -> 472 B (formlint) */
    switch (phase) {
    case 0:
        if (D_800C1C84[0] & 1) {
            ((StgRec *)fx)->f09 = (phase_byte + 1);
            return;
        }
        return;
    case 1:
        if (!(D_80098A58 & 0x08000000)) {
            func_80053A08(0, 0xB);
            D_800C1C84[0] &= ~1;
            D_800B526D[0] |= 0x40;
            ((StgRec *)fx)->f09 = (((StgRec *)fx)->f09 + 1);
            return;
        }
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            if (Sce_flag_test(0x5AU) != 0) {
                ((StgRec *)fx)->f09 = (((StgRec *)fx)->f09 + 1);
                return;
            }
            D_800B526D[0] &= 0xBF;
            ((StgRec *)fx)->f09 = 0U;
            return;
        }
        break;
    case 3:
        if ((s8)((StgRec *)fx)->f0E == 0x20) {
            func_8001A008(0x105, 0, 0);
        }
        countdown = (u8)((StgRec *)fx)->f0E - 1;
        ((StgRec *)fx)->f0E = countdown;
        if (((u32)countdown << 0x18) == 0) {
            func_8001A008(0x185, 0, 0);
            func_8003AC9C(Map_cell_tile((s16 *)D_8013361C), 0x10060200);
            func_8003AC9C(Map_cell_tile((s16 *)(D_8013361C + 0x28)), 0x10060300);
            D_800B526D[0] &= 0xBF;
            ((StgRec *)fx)->f08 = 2;
        }
        break;
    }
}

/* Switch on f09. Case 0: when the word D_800C1C84[0] has mask 0x2: f09++. Case 1: when D_80098A58
 * has no mask 0x08000000: func_80053A08(0, 0xF), clear mask 0x2 in D_800C1C84[0], set mask 0x40 in
 * D_800B526D[0], f09++. Case 2: when D_80098A58 has no mask 0x08000000: if Sce_flag_test(0x5B) !=
 * 0, f09++; otherwise clear mask 0x40 in D_800B526D[0] and f09 = 0. Case 3: when (s8)f0E == 0x20:
 * func_8001A008(0x105, 0, 0); then f0E -= 1 (stored as s8), and when it is 0: func_8001A008(0x185,
 * 0, 0), func_8003AC9C(Map_cell_tile(D_80133624), 0x10060200), the same with D_80133624 + 0x28 and
 * 0x10060300, clear mask 0x40 in D_800B526D[0], f08 = 2. */
void func_80126AF0(StgFx *fx) {
    s32 phase;
    s32 countdown;
    u32 phase_byte;

    phase_byte = ((StgRec *)fx)->f09;
    phase = phase_byte & 0xFF; /* mask 0xFF kept: without it 19 differing lines, size 476 -> 472 B (formlint) */
    switch (phase) {
    case 0:
        if (D_800C1C84[0] & 2) {
            ((StgRec *)fx)->f09 = (phase_byte + 1);
            return;
        }
        return;
    case 1:
        if (!(D_80098A58 & 0x08000000)) {
            func_80053A08(0, 0xF);
            D_800C1C84[0] &= ~2;
            D_800B526D[0] |= 0x40;
            ((StgRec *)fx)->f09 = (((StgRec *)fx)->f09 + 1);
            return;
        }
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            if (Sce_flag_test(0x5BU) != 0) {
                ((StgRec *)fx)->f09 = (((StgRec *)fx)->f09 + 1);
                return;
            }
            D_800B526D[0] &= 0xBF;
            ((StgRec *)fx)->f09 = 0U;
            return;
        }
        break;
    case 3:
        if ((s8)((StgRec *)fx)->f0E == 0x20) {
            func_8001A008(0x105, 0, 0);
        }
        countdown = (u8)((StgRec *)fx)->f0E - 1;
        ((StgRec *)fx)->f0E = countdown;
        if (((u32)countdown << 0x18) == 0) {
            func_8001A008(0x185, 0, 0);
            func_8003AC9C(Map_cell_tile((s16 *)D_80133624), 0x10060200);
            func_8003AC9C(Map_cell_tile((s16 *)(D_80133624 + 0x28)), 0x10060300);
            D_800B526D[0] &= 0xBF;
            ((StgRec *)fx)->f08 = 2;
        }
        break;
    }
}

/* Switch on f09. Case 0: when the word D_800C1C84[0] has mask 0x4: f09++. Case 1: when
 * D_80098A58 has no mask 0x08000000: func_80053A08(0, 0x11), clear mask 0x4 in D_800C1C84[0],
 * set mask 0x40 in D_800B526D[0], f09++. Case 2: when D_80098A58 has no mask 0x08000000: if
 * Sce_flag_test(0x5C) != 0, f09++; otherwise clear mask 0x40 in D_800B526D[0] and f09 = 0.
 * Case 3: when (s8)f0E == 0x20: func_8001A008(0x105, 0, 0); then f0E -= 1 (stored as s8), and when it
 * is 0: func_8001A008(0x185, 0, 0), func_8003AC9C(Map_cell_tile(D_8013362C), 0x10060200), the
 * same with D_8013362C + 0x28 and 0x10060300, clear mask 0x40 in D_800B526D[0], f08 = 2. */
void func_80126CCC(StgFx *fx) {
    s32 phase;
    s32 countdown;
    u32 phase_byte;

    phase_byte = ((StgRec *)fx)->f09;
    phase = phase_byte & 0xFF; /* mask 0xFF kept: without it 19 differing lines, size 476 -> 472 B (formlint) */
    switch (phase) {
    case 0:
        if (D_800C1C84[0] & 4) {
            ((StgRec *)fx)->f09 = (phase_byte + 1);
            return;
        }
        return;
    case 1:
        if (!(D_80098A58 & 0x08000000)) {
            func_80053A08(0, 0x11);
            D_800C1C84[0] &= ~4;
            D_800B526D[0] |= 0x40;
            ((StgRec *)fx)->f09 = (((StgRec *)fx)->f09 + 1);
            return;
        }
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            if (Sce_flag_test(0x5CU) != 0) {
                ((StgRec *)fx)->f09 = (((StgRec *)fx)->f09 + 1);
                return;
            }
            D_800B526D[0] &= 0xBF;
            ((StgRec *)fx)->f09 = 0U;
            return;
        }
        break;
    case 3:
        if ((s8)((StgRec *)fx)->f0E == 0x20) {
            func_8001A008(0x105, 0, 0);
        }
        countdown = (u8)((StgRec *)fx)->f0E - 1;
        ((StgRec *)fx)->f0E = countdown;
        if (((u32)countdown << 0x18) == 0) {
            func_8001A008(0x185, 0, 0);
            func_8003AC9C(Map_cell_tile((s16 *)D_8013362C), 0x10060200);
            func_8003AC9C(Map_cell_tile((s16 *)(D_8013362C + 0x28)), 0x10060300);
            D_800B526D[0] &= 0xBF;
            ((StgRec *)fx)->f08 = 2;
        }
        break;
    }
}

extern u8 D_80133634[];
/* Switch on f09. Case 0: when the word D_800C1C84[0] has mask 0x8: f09++. Case 1: when (s8)f0E
 * == 0x20: func_8001A008(0x105, 0, 0); then f0E--, and when (s8)f0E == 0: func_8001A008(0x185,
 * 0, 0), func_8003AC9C(Map_cell_tile(D_80133634), 0x10060200), the same with D_80133634 + 0x28
 * and 0x10060300, f09++. Case 2: when the s16 D_800B51C8[0] differs from 0x500 by more
 * than 0x200: func_8003AC9C(Map_cell_tile(D_80133634), 0x63200), the same with D_80133634 + 0x28 and
 * 0x63300, f09++. Case 3: when (s8)f0E == 0: func_8001A008(0x106, 0, 0); then f0E++, and when
 * (s8)f0E == 0x20: func_8001A008(0x186, 0, 0), f09 = 0. After the switch, always: when (s8)f0E
 * == 0, f00 &= 0xFD, otherwise f00 |= 2; then clear mask 0x8 in D_800C1C84[0]. */
void func_80126EA8(StgFx *fx) {
    StgRec *record = (StgRec *)fx;
    s32 dz;

    switch (record->f09) {
    case 0:
        if (D_800C1C84[0] & 8) {
            record->f09++;
        }
        break;
    case 1:
        if ((s8)record->f0E == 0x20) { /* (s8) kept: the original reads the byte signed; the plain u8 form changes 1 line */
            func_8001A008(0x105, 0, 0);
        }
        record->f0E--;
        if ((s8)record->f0E == 0) { /* (s8) kept: plain u8 form changes 2 lines */
            func_8001A008(0x185, 0, 0);
            func_8003AC9C(Map_cell_tile((s16 *)D_80133634), 0x10060200);
            func_8003AC9C(Map_cell_tile((s16 *)(D_80133634 + 0x28)), 0x10060300);
            record->f09++;
        }
        break;
    case 2:
        dz = D_800B51C8[0] - 0x500;
        if (dz >= 0 ? dz >= 0x201 : 0x500 - D_800B51C8[0] >= 0x201) {
            func_8003AC9C(Map_cell_tile((s16 *)D_80133634), 0x63200);
            func_8003AC9C(Map_cell_tile((s16 *)(D_80133634 + 0x28)), 0x63300);
            record->f09++;
        }
        break;
    case 3:
        if ((s8)record->f0E == 0) { /* (s8) kept: plain u8 form changes 1 line */
            func_8001A008(0x106, 0, 0);
        }
        record->f0E++;
        if ((s8)record->f0E == 0x20) { /* (s8) kept: plain u8 form changes 9 lines, 556 -> 552 B */
            func_8001A008(0x186, 0, 0);
            record->f09 = 0;
        }
        break;
    }
    if ((s8)record->f0E == 0) { /* (s8) kept: plain u8 form changes 2 lines */
        record->f00 &= 0xFD;
    } else {
        record->f00 |= 2;
    }
    D_800C1C84[0] &= ~8;
}

/* Switch on f09. Case 0: when the halfword D_800C1C8C[0] == 1: D_800C1C8C[0] = 0, f09 = 3;
 * otherwise when the word D_800C1C84[0] has mask 0x10: f09 = 1. Case 1: when D_80098A58 has no
 * mask 0x08000000: func_80053A08(0, 0x13), clear mask 0x10 in D_800C1C84[0], set mask 0x40 in
 * D_800B526D[0], f09++. Case 2: when D_80098A58 has no mask 0x08000000: clear mask 0x40 in
 * D_800B526D[0], f09 = 0. Case 3: when (s8)f0E == 0x20: func_8001A008(0x105, 0, 0); then f0E -= 1
 * (stored as s8), and when it is 0: func_8001A008(0x185, 0, 0),
 * func_8003AC9C(Map_cell_tile(D_8013363C), 0x10060100), the same with D_8013363C + 0x28 and
 * 0x10060102, f08 = 2. */
void func_801270D4(StgFx *fx) {
    s32 countdown;
    s32 phase;

    phase = ((StgRec *)fx)->f09;
    switch (phase) {
    case 0:
        if (D_800C1C8C[0] == 1) {
            D_800C1C8C[0] = 0;
            ((StgRec *)fx)->f09 = 3U;
            return;
        }
        if (D_800C1C84[0] & 0x10) {
            ((StgRec *)fx)->f09 = 1U;
            return;
        }
        return;
    case 1:
        if (!(D_80098A58 & 0x08000000)) {
            func_80053A08(0, 0x13);
            D_800C1C84[0] &= ~0x10;
            D_800B526D[0] |= 0x40;
            ((StgRec *)fx)->f09 = (((StgRec *)fx)->f09 + 1);
            return;
        }
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            D_800B526D[0] &= 0xBF;
            ((StgRec *)fx)->f09 = 0U;
            return;
        }
        break;
    case 3:
        if ((s8)((StgRec *)fx)->f0E == 0x20) {
            func_8001A008(0x105, 0, 0);
        }
        countdown = (u8)((StgRec *)fx)->f0E - 1;
        ((StgRec *)fx)->f0E = countdown;
        if (((u32)countdown << 0x18) == 0) {
            func_8001A008(0x185, 0, 0);
            func_8003AC9C(Map_cell_tile((s16 *)D_8013363C), 0x10060100);
            func_8003AC9C(Map_cell_tile((s16 *)(D_8013363C + 0x28)), 0x10060102);
            ((StgRec *)fx)->f08 = 2;
        }
        break;
    }
}

/* Copies f08, f0E and f40 from the record whose address is the word at +0x44; then when (s8)f0E ==
 * 0, f00 &= 0xFD, otherwise f00 |= 2. */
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

/* State handler of a stage object (indexed by f09 through a table; caller not visible
 * in C): state 0 waits for D_800C4C51 == 0x21 and D_800C4C58 == 0, then advances f09;
 * state 1 counts the signed byte f0E down and advances f09 when it hits 0; state 2 idles. */
void func_801272F8(StgFx *h) {
    switch (((StgRec *)h)->f09) {
    case 0:
        if (D_800C4C51 == 0x21 && D_800C4C58 == 0) {
            ((StgRec *)h)->f09++;
        }
        break;
    case 1:
        ((StgRec *)h)->f0E--;
        if (*(s8 *)&((StgRec *)h)->f0E == 0) { /* sll 24: f0E is read as a signed byte here */
            ((StgRec *)h)->f09++;
        }
        break;
    case 2:
        break;
    }
}

/* Hands the record `rec` back to the 0x50-byte actor pool at D_800BF118: one call of func_80031A4C, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_80127380(StgRec *rec) {
    func_80031A4C((u8 *)rec);
}

/* The matrix at 0x18 of the record (PS1-layout): identity, scaled in x by the signed byte +0xE times 128 (y and z unscaled), turned about y by half a turn when the signed byte +0xD is not 0. */
void func_801273A0(StgRec *record) {
    VECTOR scale;
    MATRIX *mat;
    s32 w = (s8)record->f0E; /* the cast is needed: f0E is a u8 field and the original loads it signed (lb); without it the load is an lbu, 1 differing line */

    *(s32 *)((u8 *)record + 0x18) = 0x1000; /* PS1-layout */
    record->f1C = 0;
    record->f20 = 0x1000;
    record->f24 = 0;
    record->f28 = 0x1000;
    record->f2C = 0;
    record->f30 = 0;
    record->f34 = 0;
    scale.vy = 0x1000;
    scale.vz = 0x1000;
    scale.pad = 0;
    scale.vx = (u32)w << 7;
    mat = (MATRIX *)((u8 *)record + 0x18) /* PS1-layout */;
    ScaleMatrix(mat, &scale);
    RotMatrixY((record->f0D != 0) << 11, mat);
}

/* f00 |= 6; func_8002F9C4(rec, NULL); f40 = 0x808080; f0E = 0x20; f08 = 1; f09 = 0; state = 0; f0B
 * = 0. */
void func_8012742C(StgRec *record) {
    record->f00 |= 6;
    func_8002F9C4((u8 *)record, NULL);
    record->f40 = 0x808080;
    record->f0E = 0x20;
    record->f08 = 1;
    record->f09 = 0;
    record->state = 0;
    record->f0B = 0;
}

u8 *func_80031734(void);
/* A companion object of kind 0x36 (state 5) whose position is the record's f38 with x moved by 0x300 (0x200 when the record's byte +3 is 4)
 * and y and z copied; the two point at each other through the word at +0x44 (PS1-layout). */
void func_8012748C(StgRec *record) {
    StgRec *obj = (StgRec *)func_80031734();

    if (obj != NULL) {
        obj->f00 = 1;
        obj->f02 = 0x36;
        obj->f03 = 5;
        /* matching form: each arm rereads record->f38.x; caching it in a local shares one load and gives 11 differing lines, 128 B instead of 144 */
        if (record->f03 != 4) {
            obj->f38.x = record->f38.x + 0x300;
        } else {
            obj->f38.x = record->f38.x + 0x200;
        }
        obj->f38.y = record->f38.y;
        obj->f38.z = record->f38.z;
        *(u32 *)((u8 *)obj + 0x44) = PS1_A(record); /* PS1-layout */
        *(u32 *)((u8 *)record + 0x44) = PS1_A(obj); /* PS1-layout */
    }
}

/* The front/behind shading of the companion object (kind 0x36) set up by func_8012748C: the same projection test as func_80125840 (three points through the GTE: the player's
 * D_800B51C4, an edge point and the record's position f38, the edge point at (0x200, 0, 0), or 0x300 when the byte +3 is not 4, turned half a turn when the signed byte +0xD is
 * not 0 and moved by the position); the colour word +0x40 is 0x2404040 when the test says "behind", else 0x808080. */
void func_8012751C(StgRec *record) {
    SVECTOR scr_a, scr_b, scr_c, edge;
    VECTOR edge_off, view_a, view_b, view_c;
    MATRIX rot;
    s32 scr_b_x;
    s32 scr_a_x;
    s32 view_c_x;
    s32 view_b_x;
    s32 num;
    s32 den;
    s32 dist;

    dist = 0x200;
    if (record->f03 != 4) {
        dist = 0x300;
    }
    edge.vx = dist;
    edge.vy = 0;
    edge.vz = 0;
    ((s32 *)&rot)[0] = 0x1000;
    ((s32 *)&rot)[1] = 0;
    ((s32 *)&rot)[2] = 0x1000;
    ((s32 *)&rot)[3] = 0;
    ((s32 *)&rot)[4] = 0x1000;
    RotMatrixY((record->f0D != 0) << 11, &rot);
    ApplyMatrix(&rot, &edge, &edge_off);
    edge_off.vx += record->f38.x;
    edge.vx = edge_off.vx;
    edge_off.vy += record->f38.y;
    edge.vy = edge_off.vy;
    edge_off.vz += record->f38.z;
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
    gte_lwc2(0, &record->f38, 0);
    gte_lwc2(1, &record->f38, 4);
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
            /* matching form: scr_c.vx is read twice, not cached; caching it in a local changes 10 listing lines (680 -> 672 B) */
            if ((scr_a_x < scr_b_x && scr_c.vx < scr_a_x) || (scr_b_x < scr_a_x && scr_a_x < scr_c.vx)) {
                record->f40 = 0x2404040;
                return;
            }
        }
    }
    record->f40 = 0x808080;
}

/* Calls D_8013366C[f08](rec), then func_80127F3C(rec). */
void func_801277C4(ObjHdr *h) {
    StgRec *record = (StgRec *)h;
    PS1_FN(StgFn, D_8013366C[record->f08])(record);
    func_80127F3C(record);
}

/* Calls D_80133678[f3](fx). */
void func_80127814(StgRec *h) {
    StgFx *fx = (StgFx *)h;
    PS1_FN(StgFxFn, D_80133678[fx->f3])(fx);
}

/* The word at +0x44 = 0; func_8012800C(rec); f0C = 0; f0D = 0; func_8012806C(rec). */
void func_80127850(StgFx *h) {
    StgRec *record = (StgRec *)h;
    *(u32 *)((u8 *)record + 0x44) = 0; /* PS1-layout: a word over f44 and f46, one store */
    func_8012800C(record);
    record->f0C = 0;
    record->f0D = 0;
    func_8012806C(record);
}

/* func_8012800C(rec); f0C = 1; f0D = 1. */
void func_8012788C(StgFx *h) {
    StgRec *record = (StgRec *)h;
    func_8012800C(record);
    record->f0C = 1;
    record->f0D = 1;
}

/* When Sce_flag_test(0x57), Sce_flag_test(0x58) or Sce_flag_test(0x6C) is nonzero: f08 = 2 and
 * return. Otherwise: the word at +0x44 = 0; f02 = 0x16, f03 = 0, f00 |= 6; func_8002F9C4(rec,
 * &f03); f02 = 0x37, f03 = 2, f40 = 0x2808080; func_801280DC(rec); then 12 times: fx =
 * func_80031618() and, when it is non-NULL, fx->kind = 1, fx->f2 = 0x18, fx->f3 = 1, fx->f0C = f01
 * of rec. Finally the word at +0x48 = 0; f08 = 1; f09 = 0; state = 0; f0B = 0. */
void func_801278C0(StgFx *h) {
    StgRec *record = (StgRec *)h;
    s8 i; /* narrow counter: the original sign-extends it each pass; an s32 changes 8 lines and shrinks the function from 296 to 284 bytes */
    StgFx *fx;

    if (Sce_flag_test(0x57) != 0 || Sce_flag_test(0x58) != 0 || Sce_flag_test(0x6C) != 0) {
        record->f08 = 2;
        return;
    }
    *(u32 *)((u8 *)record + 0x44) = 0; /* PS1-layout: a word over f44 and f46 */
    record->f02 = 0x16;
    record->f03 = 0;
    record->f00 |= 6;
    func_8002F9C4((u8 *)record, (u8 *)record + 3); /* PS1-layout: the address of f03 passed as a byte pointer */
    record->f02 = 0x37;
    record->f03 = 2;
    record->f40 = 0x2808080;
    func_801280DC(record);
    i = 0;
    do {
        fx = (StgFx *)func_80031618();
        if (fx != NULL) {
            fx->kind = 1;
            fx->f2 = 0x18;
            fx->f3 = 1;
            fx->f0C = record->f01;
        }
        i++;
    } while (i < 0xC);
    *(u32 *)((u8 *)record + 0x48) = 0; /* PS1-layout: a word over f48 and f4A */
    record->f08 = 1;
    record->f09 = 0;
    record->state = 0;
    record->f0B = 0;
}

/* f02 = 0x16, f03 = 1, f00 |= 6; func_8002F9C4(rec, &f03); f02 = 0x37, f03 = 3, f40 = 0x2C808080;
 * the word at +0x48 = 0; f08 = 1; f09 = 0; state = 0; f0B = 0. */
void func_801279E8(StgFx *h) {
    StgRec *record = (StgRec *)h;
    record->f02 = 0x16;
    record->f03 = 1;
    record->f00 |= 6;
    func_8002F9C4((u8 *)record, &record->f03);
    record->f02 = 0x37;
    record->f03 = 3;
    record->f40 = 0x2C808080;
    *(u32 *)((u8 *)record + 0x48) = 0; /* PS1-layout: a word over f48 and the 2 bytes of pad4A after it */
    record->f08 = 1;
    record->f09 = 0;
    record->state = 0;
    record->f0B = 0;
}

/* func_8012800C(rec); f0C = 2; f0D = (f03 != 4). */
void func_80127A68(StgFx *h) {
    StgRec *record = (StgRec *)h;
    func_8012800C(record);
    record->f0C = 2;
    record->f0D = record->f03 != 4;
}

/* Calls D_80133690[f3](fx). */
void func_80127AA8(StgRec *h) {
    StgFx *fx = (StgFx *)h;
    PS1_FN(StgFxFn, D_80133690[fx->f3])(fx);
}
