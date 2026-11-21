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
#include "stgmove.h"
#include "stagedata.h"
#include "ovl/stganim.h"
#include "actorhelpers.h"
#include "psyq/libgpu.h"
#include "gte.h"
#include "ovl/st1d_decls.h"
#include "ovl/stgspawnpass.h"
#include "ovl/stgwatch.h"
#include "stage_id.h"
extern u32 D_80114F30[];
extern u8 D_8011A6D8[];
extern u8 D_8011A6D9;
void func_801109A4(StgRec *arg0);

/* The stage object's set-up (the stage's spawner): class 1, the two bytes at 0x1C/0x1D -1, the word at +0x14 from the table D_80114F30 (by stage, then entry point) and the word at +0x18 zero;
 * the spawn-list pair D_8011A6D8 is ended (-1, 0xFF); for the stages 0, 9, 14, 19, 20, 26 and 29 a scenario flag is cleared first (0x630, 0x610, 0x610, 0x620, 0x609, 0x605, 0x604); then f08 = 1 and
 * the first step func_801109A4 runs. */
void func_801108AC(StgRec *obj) {
    u32 start;

    obj->f00 = 1;
    *(s8 *)((u8 *)obj + 0x1D) = -1; /* PS1-layout */
    *(s8 *)((u8 *)obj + 0x1C) = -1; /* PS1-layout */
    start = PS1_P(u32, D_80114F30[Game_stage[0]])[D_800C1B61[0]];
    STG_SET_HALF_PAIR(obj->pos.z, obj->pos.w, 0, 0);
    STG_SET_HALF_PAIR_WORD(obj->pos.x, obj->pos.y, start);
    *(s8 *)D_8011A6D8 = -1;
    D_8011A6D9 = 0xFF;
    switch (Game_stage[0]) {
    case STAGE_OPENING_RUIN:
        func_8001DCD0(0x630);
        break;
    case STAGE_RUINS:
        func_8001DCD0(0x610);
        break;
    case STAGE_CARDON_RUINS:
        func_8001DCD0(0x610);
        break;
    case STAGE_CLOZER_RUINS:
        func_8001DCD0(0x620);
        break;
    case STAGE_LAKE_RUINS:
        func_8001DCD0(0x609);
        break;
    case STAGE_MAIN_GATE:
        func_8001DCD0(0x605);
        break;
    case STAGE_SUB_CITY:
        func_8001DCD0(0x604);
        break;
    }
    obj->f08 = 1;
    func_801109A4(obj);
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by the functest (src/pc/functest/st00_func_80111810.c, its third unit). */
extern u32 D_800987E8, D_800987CC, D_800989CC;
extern u32 D_80098B20[]; /* declared again below */
extern u32 D_8011A6C8, D_8011A6CC, D_8011A6D0, D_8011A6D4;
void func_8001DA8C(u32);

/* The same function as st00's func_80111810 and st13's func_80105088 (identical asm under masking of the relocations; include/ovl/stgwatch.h). Walks the record's watch list (the word +0x14, entries StgWatch up to the one whose first halfword is -1) with the pairs of bytes D_8011A6D8
 * (a slot number of the entry's targets, a code; the list ends at a code of 0xFF, the first code is D_8011A6D9, which is 0xFF for an empty list):
 *   - an entry whose key is the record's signed byte +0x1C: for each pair whose code names one of the four pad classes and whose bit changed
 *     (STG_EDGE), the flag number at +0x14 of the entry's target record `slot` is set (func_8001DA8C);
 *   - another entry, when the player's cell is inside its box ((x >> 9) - x0 below w, same for z): the record's word +0x18 = the entry's address and
 *     its byte +8 = 2 and, unless byte +0x1C is -1 or D_8011A6D9 is 0xFF, for each pair of a class: the object func_80036294(code) is
 *     set to state 2 and its handler called, or, when the bit changed, the flag set as above. The handler is picked from the scratchpad tables
 *     0x58 / 0x5C (by the object's bytes +2 and +4), 0x60 and 0x6C (by +2) for the classes 0x20, 0x40, 0x60 and 0xE0.
 * At the end the four pad words are copied to their copies. */
void func_801109A4(StgRec *rec) {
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
                    if ((s8)((u8 *)w)[8] != -1 && (s1 = D_8011A6D8, D_8011A6D9 != 0xFF)) { /* PS1-layout */
                        s0 = s1 + 1;
                        do {
                            ObjHdr *o;

                            switch (func_8002FE74(s0[0])) {
                            case 0x20:
                                o = (ObjHdr *)func_80036294(s0[0]);
                                if (STG_EDGE(D_800987E8, D_8011A6CC, s0[0]) != 0) {
                                    goto notify;
                                }
                                ((u8 *)o)[8] = 2; /* PS1-layout: the state byte of the object */
                                PS1_FN(ObjCall, PS1_P(u32, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)))[o->kind])[o->sub])(o);
                                s0 += 2;
                                break;
                            case 0x40:
                                o = (ObjHdr *)func_80036294(s0[0]);
                                if (STG_EDGE(D_80098B20[0], D_8011A6C8, s0[0]) != 0) {
                                    goto notify;
                                }
                                ((u8 *)o)[8] = 2; /* PS1-layout */
                                PS1_FN(ObjCall, PS1_P(u32, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)))[o->kind])[o->sub])(o);
                                s0 += 2;
                                break;
                            case 0x60:
                                o = (ObjHdr *)func_80036294(s0[0]);
                                if (STG_EDGE(D_800987CC, D_8011A6D0, s0[0]) != 0) {
                                    goto notify;
                                }
                                ((u8 *)o)[8] = 2; /* PS1-layout */
                                PS1_FN(ObjCall, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)))[o->kind])(o);
                                s0 += 2;
                                break;
                            case 0xE0:
                                o = (ObjHdr *)func_80036294(s0[0]);
                                if (STG_EDGE(D_800989CC, D_8011A6D4, s0[0]) != 0) {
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
            } else if (s1 = D_8011A6D8, D_8011A6D9 != 0xFF) {
                s0 = s1 + 1;
                do {
                    u32 cur, prev;

                    switch (func_8002FE74(s0[0])) {
                    case 0x20:
                        cur = D_800987E8;
                        prev = D_8011A6CC;
                        break;
                    case 0x40:
                        cur = D_80098B20[0];
                        prev = D_8011A6C8;
                        break;
                    case 0x60:
                        cur = D_800987CC;
                        prev = D_8011A6D0;
                        break;
                    case 0xE0:
                        cur = D_800989CC;
                        prev = D_8011A6D4;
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

        D_8011A6CC = v0;
        D_8011A6C8 = v1;
        D_8011A6D0 = v2;
        D_8011A6D4 = v3;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_801108AC", func_801109A4);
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
/* Walks the spawn list whose header address is the word at +0x18 (entries at hdr->list), from
 * the first entry to the one with id -1. For each entry whose scene flag is clear
 * (Sce_flag_test(e->flag) == 0), the class e->cls 0x20, 0x40, 0x60 or 0xE0 takes an object from
 * func_80031418, func_80031498, func_80031518 or func_80031734; when that is nonzero it is
 * filled from the entry (id, b2, b3, w8, the position, and b4, b5 for 0x20 and 0x40) and the
 * pair (entry index i, the object's byte 1) is appended to D_8011A6D8. Other classes are
 * skipped; i counts every entry. After the loop the pair list is ended with -1, 0xFF, the record
 * bytes at +0x1C and +0x1D are set from hdr->h2 and hdr->h0, and f08 = 1. */
void func_80110E64(StgRec *rec) {
    /* PS1-layout: the word +0x18 and the bytes 0x1C and 0x1D of the record */
    s32 i = 0;
    StgSpawnHdr *hdr = PS1_P(StgSpawnHdr, *(u32 *)((u8 *)rec + 0x18)); /* PS1-layout: a word inside pos */
    StgSpawnEnt *e = PS1_P(StgSpawnEnt, hdr->list);
    u8 *pair = D_8011A6D8;
    u8 *w = (u8 *)rec + 0x14;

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
    rec->f08 = 1;
}

void func_801113A4(void);

/* A stage object's per-frame step. Script number f03 = 0xFF: func_801113A4 runs and the object is handed to func_80031A4C (freed). Otherwise the first tick (f08 = 0) sets bit 1 of f00 and moves the
 * state f08 to 1, and every tick sets the colour word f40: 0x2404040 when the player's heading D_800B5206 lies outside 0x3AC..0xC53, else 0x808080 (the `(u16)` cast is needed for the match). It takes the ObjHdr * the table D_80114394 calls it with and works on its StgRec view. */
void func_80111300(ObjHdr *obj) {
    if (((StgRec *)obj)->f03 == 0xFF) {
        func_801113A4();
        func_80031A4C((u8 *)obj);
    } else {
        if (((StgRec *)obj)->f08 == 0) {
            ((StgRec *)obj)->f00 |= 2;
            ((StgRec *)obj)->f08++;
        }
        if ((u32)((u16)D_800B5206[0] - 0x3AC) >= 0x8A9) {
            ((StgRec *)obj)->f40 = 0x2404040;
        } else {
            ((StgRec *)obj)->f40 = 0x808080;
        }
    }
}

#ifdef NON_MATCHING
extern StgSpawnMap D_80114FD0[];
extern u16 D_80114FF0[];
extern u8 D_800C1B8E[];

/* FUNCTIONAL: equivalence checked against the asm by the functest (src/pc/functest/stg_spawn_pass.c). The best hand form is 56 differing lines, 932 B against 936
 * (docs/hard-m7-sweep70.md); this is the readable form of the same loop, which has a dead 8-byte copy of the tile's position to the stack (not written here).
 * The stage spawn pass (the shape of st0e func_8010D448 and st1a func_80125E80, include/ovl/stgspawnpass.h): when the table D_80114FD0 has an entry for the stage
 * and entry point (Game_stage, D_800C1B61), it walks the tiles of the scratchpad window (x from TILEWIN_X0 to X1, y from Y0 to Y1) and, for each tile index > 0, the entry's list of spawn
 * rows (ended by a row whose head word is 0). Each row whose key word equals the first word of the tile's node makes two objects (class 0x34, state 5; the high nibble of
 * kind[k] is f03, the low nibble the turn f0C in quarters), placed at the tile's position plus the row's offsets and the turn's offset pair, with the matrix at +0x18 turned about Y. The counter
 * D_800C1B8E is bumped once per row, and the running count goes into each object's f0D. */
void func_801113A4(void) {
    StgSpawnMap *m;
    StgSpawnRow *row;
    StgRec *o;
    s16 *tiles;
    u32 rows = 0;
    s32 found = 0;
    s32 x, y, x0, y0, x1, y1, k, cnt, cell, off, nodekey;

    for (m = D_80114FD0; m->stage != 0xFF; m++) {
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
                            o->f02 = 0x34;
                            o->f03 = row->kind[k] >> 4;
                            func_8002F9C4((u8 *)o, (u8 *)o + 3); /* PS1-layout: the address of f03 as a byte pointer */
                            o->f0D = cnt;
                            o->f0C = row->kind[k] & 0xF;
                            o->f38.x = D_80114FF0[o->f0C * 2] + IDX_TILE_X(off) + row->dx;
                            o->f38.z = D_80114FF0[o->f0C * 2 + 1] + IDX_TILE_Z(off) + row->dz;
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
INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_801108AC", func_801113A4);
#endif

void func_80111D78(void);

/* A stage object's per-frame step (the dispatch type StgFn). Script number f03 = 1: func_80111D78 runs and the object is handed to func_80031A4C (freed).
 * Otherwise the handler D_80115000[f08] runs, then the colour word f40 is set: 0x2404040 when the player's heading D_800B5206 (12 bits) is within 0x3AC of f0C quarter
 * turns (f0C << 10; for f0C = 0 the test is the same window about 0 as func_80111300's), else 0x808080. */
void func_8011174C(ObjHdr *obj) {
    s32 d;
    s32 turn;

    if (((StgRec *)obj)->f03 == 1) {
        func_80111D78();
        func_80031A4C((u8 *)obj);
    } else {
        PS1_FN(StgFn, D_80115000[((StgRec *)obj)->f08])((StgRec *)obj);
        turn = ((StgRec *)obj)->f0C;
        if (turn == 0) {
            if ((u32)((u16)D_800B5206[0] - 0x3AC) < 0x8A9) { /* the plain form without the (u16) differs in 1 line (formlint) */
                ((StgRec *)obj)->f40 = 0x808080;
            } else {
                ((StgRec *)obj)->f40 = 0x2404040;
            }
        } else {
            d = (D_800B5206[0] & 0xFFF) - (s32)((u32)turn << 10);
            if (d < 0)
                d = -d;
            if (d < 0x3AC) {
                ((StgRec *)obj)->f40 = 0x2404040;
            } else {
                ((StgRec *)obj)->f40 = 0x808080;
            }
        }
    }
}

extern u8 D_80115294[];

/* A stage object's first tick (state f08 becomes 7, the data pointer f10 D_80115294, bit 1 of f00 set). A first-generation object (f03 = 0) looks up the scenario flag for the entry point
 * (0x66 for entries 0 and 3, 0x67 for 1 and 4, 0x68 for 2 and 5; any other entry tests flag 0): f0E becomes 0 when it is set, else 0xA. */
void func_80111830(StgRec *obj) {
    u32 flag = 0;

    obj->f08 = 7;
    obj->f10 = PS1_A(D_80115294);
    obj->f00 |= 2;
    if (obj->f03 == 0) {
        switch (D_800C1B61[0]) {
        case 0:
        case 3:
            flag = 0x66;
            break;
        case 1:
        case 4:
            flag = 0x67;
            break;
        case 2:
        case 5:
            flag = 0x68;
            break;
        }
        if (Sce_flag_test(flag) != 0) {
            obj->f0E = 0;
        } else {
            obj->f0E = 0xA;
        }
    }
}


extern u32 D_800987E8;
extern u32 D_80098B20[];

/* The stage object's idle tick (the object 0x66-0x68 / 0x616-0x618 pair of the entry point): while f0E is 0 and neither pad word D_800987E8 nor D_80098B20 has a bit set, scenario flag 0x616 / 0x617 / 0x618
 * is set by entry point 0 / 1 / 2. A first-generation object (f03 = 0) counts f0E down; at 0, if a pad bit is set and scenario flag 0x66-0x68 (by entry point, see func_80111830) is clear, it
 * lets go of the player when the player is bound to it (f184) and sets flag 0x65 once with a message; otherwise it goes to state 3 (f0B = 0x10, effect 0x105 at its position, flag 0x66-0x68). Any other object
 * releases the player when bound and, the first time (fBD bit 0x40), sets flag 0x5F and goes to state 6. */
void func_801118E0(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    u32 flag = 0;
    s8 cnt; /* s8: an s32 gives 17 differing lines (528 -> 524 B) */

    if ((s8)obj->f0E == 0 && D_800987E8 == 0 && D_80098B20[0] == 0) {
        switch (D_800C1B61[0]) {
        case 0:
            func_8001DA8C(0x616);
            break;
        case 1:
            func_8001DA8C(0x617);
            break;
        case 2:
            func_8001DA8C(0x618);
            break;
        }
    }
    if (obj->f03 == 0) {
        switch (D_800C1B61[0]) {
        case 0:
        case 3:
            flag = 0x66;
            break;
        case 1:
        case 4:
            flag = 0x67;
            break;
        case 2:
        case 5:
            flag = 0x68;
            break;
        }
        cnt = obj->f0E;
        if (cnt == 0) {
            if ((D_800987E8 == 0 && D_80098B20[0] == 0) || Sce_flag_test(flag) != 0) {
                obj->f08 = 3;
                obj->f0B = 0x10;
                func_8001A050(0x105, &obj->f38);
                func_8001DA8C(flag);
                return;
            }
            if (pl->f184 == PS1_A(obj)) {
                pl->f184 = 0;
                if (Sce_flag_test(0x65) == 0) {
                    func_80053A08(0, 2);
                    func_8001DA8C(0x65);
                }
            }
        } else {
            obj->f0E = cnt - 1;
        }
    } else if (pl->f184 == PS1_A(obj)) {
        pl->f184 = 0;
        if ((pl->fBD & 0x40) == 0) {
            pl->fBD |= 0x40;
            func_80017C30(0xA);
            func_8001DA8C(0x5F);
            obj->f08 = 6;
            obj->f09 = 0;
        }
    }
}

/* Rotates the class-0x35 tile object's matrix and counts down its size byte.
 * On expiry, plays sound 0x10, advances its state and clears flag mask 0x02.
 * Restores the saved node to the object's IDX tile row.
 * Runs each frame while the tile object returns to its original state. */
void Stg_tile_restore_tick(StgRec *obj) {
    /* PS1-layout: the matrix words at 0x18..0x28 of the record and the word f44 */
    STG_SET_HALF_PAIR(obj->pos.z, obj->pos.w, 0x1000, 0);
    *(s32 *)((u8 *)obj + 0x20) = 0x1000; /* PS1-layout */
    *(s32 *)((u8 *)obj + 0x28) = 0x1000; /* PS1-layout */
    obj->f1C = 0;
    obj->f24 = 0;
    *(s16 *)((u8 *)obj + 0x18) = (u32)obj->f0B << 8; /* PS1-layout */
    RotMatrixY((u32)(s32)obj->f0C << 10, (MATRIX *)((u8 *)obj + 0x18));
    obj->f0B = obj->f0B - 1;
    if (obj->f0B == 0) {
        func_8001B2F0(0x10);
        obj->f08 = obj->f08 + 1;
        obj->f00 = obj->f00 & 0xFD;
        PS1_P(IdxRecord, STAGE_IDX)[*(s32 *)((u8 *)obj + 0x44)].node = obj->f30; /* PS1-layout */
    }
}

/* Adds 1 to f08 when Sce_flag_test(0x5F) is nonzero. */
void func_80111BA8(StgRec *rec) {
    if (Sce_flag_test(0x5F) != 0) {
        rec->f08 =  (rec->f08 + 1);
    }
}

/* Sets the node field of entry idx of the table at STAGE_IDX to f2C, where idx is the word at +0x44, and sets f08 = 2. */
void func_80111BEC(StgRec *rec) {
    s32 idx = *(s32 *)((u8 *)rec + 0x44); /* PS1-layout: +0x44 is a word over f44/f46 */

    ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[idx].node = rec->f2C;
    rec->f08 = 2;
}

/* f09 == 0: D_800C356C = 1, D_800C356E = 0x1D; with temp = D_800C1B61[0] * 10 the halfwords D_800C3560[0], D_800C3562[0], D_800C3564[0] and D_800C356A[0] are loaded from D_80115258, D_8011525A, D_8011525C and D_8011525E at offset temp, D_800C3571[0] = 0xFF, D_800C356D[0] = 0, D_800C3570[0] = 2, D_800C356F = D_80115260[temp], f09 += 1 and it returns. Otherwise, when D_800C356C is 2: D_800C356C = 3, func_80042314(D_800B51B0) and f08 = 2. */
/* FUNCTIONAL: functest st1d_func_80111C1C; only the byte-offset cast reads match (refused), the typed row is 24 lines, 308/304 B (docs/hard-m7-retry20c.md). */
#ifdef NON_MATCHING
void func_80111C1C(StgRec *rec) {
    s32 row_offset;

    if (rec->f09 == 0) {
        D_800C356C = 1;
        D_800C356E = 0x1D;
        row_offset = D_800C1B61[0] * 0xA;
        D_800C3560[0] = *(u16 *)(D_80115258 + row_offset);
        D_800C3562[0] = *(u16 *)(D_8011525A + row_offset);
        D_800C3564[0] = *(u16 *)(D_8011525C + row_offset);
        D_800C356A[0] = *(u16 *)(D_8011525E + row_offset);
        D_800C356F = D_80115260[row_offset];
        D_800C3571[0] = 0xFF;
        D_800C356D[0] = 0;
        D_800C3570[0] = 2;
        rec->f09 = rec->f09 + 1;
        return;
    }
    if (D_800C356C == 2) {
        D_800C356C += 1;
        func_80042314(D_800B51B0);
        rec->f08 = 2;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_801108AC", func_80111C1C);
#endif

/* Hands the record `rec` back to the 0x50-byte actor pool at D_800BF118: one call of func_80031A4C, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_80111D4C(StgRec *rec) {
    func_80031A4C((u8 *)rec);
}

/* Sets f08 = 1. */
void func_80111D6C(StgRec *rec) {
    rec->f08 = 1;
}

#ifdef NON_MATCHING
extern StgSpawnMap D_80115220[];
extern u32 D_8011A758;

/* FUNCTIONAL: equivalence checked against the asm by the functest (src/pc/functest/st1d_func_80111D78.c); not matched (docs/hard-m7-cgen1h.md): this form (two written-out
 * groups, numeric STAGE_IDX tile reads, s8 done flags) is 32 differing lines, 1252 B against 1248, all but one only relocation names: group 1's `li` of match is not in the
 * branch delay slot. The word store over f44/f46 (tile index, 0) needs the computed-pair macro (2026-11-10, not written yet), so it cannot be MATCHING before that.
 * The spawn pass of the stage-object step func_8011174C (a variant of func_801113A4's tile walk): when the table D_80115220 has an entry for the stage and entry point
 * (Game_stage[0], [1]), it walks the tiles of the scratchpad window and, for each tile index > 0, publishes the tile's node key in D_8011A758 and looks at two groups of the
 * entry's rows (row 0 and row 1 of the list, 0x10 bytes each): a group that has not made an object yet and whose head word or key word equals D_8011A758 makes two objects
 * (class 0x35, state 5) from its row and the row two places on (rows g, g + 2; f03 0 then 2). When the head word is the one that matched, the object's row first retargets
 * the tile: D_8011A758 = the row's head word and the tile's node = func_8003AC24(the row's key). Group 1 compares with D_8011A758 as group 0 left it. Each object has
 * its turn f0C and f0D from the row's two kind bytes, a position from the tile plus the row's dx, dz (the y is the tile's), the matrix turned about Y by the turn, the tile index in f44, the tile's
 * node in f2C and func_8003AC24(head) in f30. A group is done once one of its allocations succeeded. */
void func_80111D78(void) {
    StgSpawnRow *list = NULL;
    StgSpawnRow *row;
    StgRec *o;
    s32 found = 0;
    s32 mi;
    s32 x0, x1, y0, y1;
    s32 x, y;
    s32 i;
    s32 cell;
    s32 off;
    u8 match;
    s8 done0 = 0, done1 = 0;

    for (mi = 0; D_80115220[mi].stage != 0xFF; mi++) {
        if (Game_stage[0] == D_80115220[mi].stage && Game_stage[1] == D_80115220[mi].entry) {
            list = PS1_P(StgSpawnRow, D_80115220[mi].rows);
            found = 1;
            break;
        }
    }
    if (found) {
        x0 = TILEWIN_X0;
        x1 = TILEWIN_X1;
        y0 = TILEWIN_Y0;
        y1 = TILEWIN_Y1;
        func_8001DCD0(0x5F);
        for (y = y0; y < y1; y++) {
            for (x = x0; x < x1; x++) {
                cell = (PS1_P(s16, TILEWIN_MAP) + (x - x0))[(y - y0) * TILEWIN_WIDTH];
                if (cell > 0) {
                    D_8011A758 = *PS1_P(u32, (*PS1_P(u32, STAGE_IDX + 8 + cell * 12)));
                    if (done0 == 0 && (list[0].head == D_8011A758 || list[0].key == D_8011A758)) {
                        i = 0;
                        match = list[0].head == D_8011A758;
                        off = cell * 12;
                        for (; i < 4; i += 2) {
                            row = &list[i];
                            if (match) {
                                D_8011A758 = row->head;
                                (*PS1_P(u32, STAGE_IDX + 8 + (off))) = func_8003AC24(row->key);
                            }
                            o = (StgRec *)func_80031734();
                            if (o != NULL) {
                                done0 = 1;
                                o->f00 = 5;
                                o->f02 = 0x35;
                                if (i == 0)
                                    o->f03 = 0;
                                else
                                    o->f03 = 2;
                                o->f0D = row->kind[1];
                                func_8002F9C4((u8 *)o, (u8 *)o + 0xD); /* PS1-layout: the address of f0D as a byte pointer */
                                o->f0C = row->kind[0];
                                STG_SET_HALF_PAIR(o->pos.z, o->pos.w, 0x1000, 0);
                                o->f1C = 0;
                                o->f20 = 0x1000;
                                o->f24 = 0;
                                o->f28 = 0x1000;
                                o->f38.x = IDX_TILE_X(off) + row->dx;
                                o->f38.z = (*PS1_P(u16, STAGE_IDX + 4 + (off))) + row->dz;
                                o->f38.y = (*PS1_P(u16, STAGE_IDX + 2 + (off)));
                                RotMatrixY((u32)(s32)o->f0C << 10, (MATRIX *)((u8 *)o + 0x18) /* PS1-layout */);
                                STG_SET_HALF_PAIR(o->f44, o->f46, cell, 0);
                                o->f2C = (*PS1_P(u32, STAGE_IDX + 8 + (off)));
                                o->f30 = func_8003AC24(row->head);
                            }
                        }
                    }
                    if (done1 == 0 && (list[1].head == D_8011A758 || list[1].key == D_8011A758)) {
                        i = 1;
                        match = list[1].head == D_8011A758;
                        off = cell * 12;
                        for (; i < 4; i += 2) {
                            row = &list[i];
                            if (match) {
                                D_8011A758 = row->head;
                                (*PS1_P(u32, STAGE_IDX + 8 + (off))) = func_8003AC24(row->key);
                            }
                            o = (StgRec *)func_80031734();
                            if (o != NULL) {
                                done1 = 1;
                                o->f00 = 5;
                                o->f02 = 0x35;
                                if (i == 1)
                                    o->f03 = 0;
                                else
                                    o->f03 = 2;
                                o->f0D = row->kind[1];
                                func_8002F9C4((u8 *)o, (u8 *)o + 0xD); /* PS1-layout: the address of f0D as a byte pointer */
                                o->f0C = row->kind[0];
                                STG_SET_HALF_PAIR(o->pos.z, o->pos.w, 0x1000, 0);
                                o->f1C = 0;
                                o->f20 = 0x1000;
                                o->f24 = 0;
                                o->f28 = 0x1000;
                                o->f38.x = IDX_TILE_X(off) + row->dx;
                                o->f38.z = (*PS1_P(u16, STAGE_IDX + 4 + (off))) + row->dz;
                                o->f38.y = (*PS1_P(u16, STAGE_IDX + 2 + (off)));
                                RotMatrixY((u32)(s32)o->f0C << 10, (MATRIX *)((u8 *)o + 0x18) /* PS1-layout */);
                                STG_SET_HALF_PAIR(o->f44, o->f46, cell, 0);
                                o->f2C = (*PS1_P(u32, STAGE_IDX + 8 + (off)));
                                o->f30 = func_8003AC24(row->head);
                            }
                        }
                    }
                }
            }
        }
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_801108AC", func_80111D78);
#endif

/* Runs the state handler of a stage record: calls the function that the table D_801152A0 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80112258(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_801152A0[obj->f08])(obj);
}

INCLUDE_RODATA("asm/us/ovl/st1d/nonmatchings/text_801108AC", D_801001D8);

INCLUDE_RODATA("asm/us/ovl/st1d/nonmatchings/text_801108AC", D_801001DC);

/* Init of an effect record: kind |= 2, then a switch on f3. Every case sets f14, f22 and f23, and returns. 0: f14 = 0x3D48000E, f22 = 0x40, f23 = 0x20, f24 = 0x30, f08 = 1, f18 = 0x2E808080, f0B = 3. 1: f24 = 1, f14 = 0x3D48000E, f08 = 2, f09 = 1, f22 = 0x40, f23 = 0x20, the halfword over f0A and f0B = 0, then by the signed byte f0C (f18, f26) = 0: (0x2E000080, 8), 1: (0x2E008000, 0x800), 2: (0x2E008080, 0x808). 2: f14 = 0x3D48000E, f22 = 0x40, f23 = 0x20, f18 = 0x2E000080, f08 = 3, f26 = 0x10, the halfword over f0A and f0B = 0, f24 = 0x28, f09 = f3. 3: f14 = 0x3D48002E, f22 = 0xE0, f23 = 0x60, f08 = 4, f09 = 0xC, the halfword over f0A and f0B = 0, f18 = 0x2E808080, f26 = 0; copies three bytes of each of D_801001D8 and D_801001DC into the rows tab[0..7] and tab[8..15], f24 = tab[f0C] and f0C = tab[f0C + 8] (f0C a signed byte, read twice), kind |= 0x20. 4: f14 = 0x3D08000E, f22 = 0xE0, f23 = 0x20, f08 = 3, f18 = 0x2E000080, f09 = 0, the halfword over f0A and f0B = 0, f26 = 0, f24 = 0x28, kind |= 0x20. */
void func_80112294(StgRec *rec) {
    StgFx *fx = (StgFx *)rec; /* called through a StgRec handler table; the effect-record view */
    s8 tab[16]; /* two 8-byte rows */
    s32 k;

    fx->kind |= 2;
    /* NEEDED (formlint): f3 read by the switch and again for f09; cached, 12 differing lines. */
    switch (fx->f3) {
    case 0:
        fx->f14 = 0x3D48000E;
        fx->f22 = 0x40;
        fx->f23 = 0x20;
        fx->f24 = 0x30;
        fx->f08 = 1;
        fx->f18 = 0x2E808080;
        fx->f0B = 3;
        return;
    case 1:
        fx->f24 = 1;
        fx->f14 = 0x3D48000E;
        k = *(s8 *)((u8 *)fx + 0xC) /* PS1-layout */;
        fx->f08 = 2;
        fx->f09 = 1;
        fx->f22 = 0x40;
        fx->f23 = 0x20;
        STG_SET_BYTE_PAIR(fx->f0A, fx->f0B, 0, 0);
        switch (k) {
        case 0:
            fx->f18 = 0x2E000080;
            fx->f26 = 8;
            return;
        case 1:
            fx->f18 = 0x2E008000;
            fx->f26 = 0x800;
            return;
        case 2:
            fx->f18 = 0x2E008080;
            fx->f26 = 0x808;
            return;
        }
        break;
    case 2:
        fx->f14 = 0x3D48000E;
        fx->f22 = 0x40;
        fx->f23 = 0x20;
        fx->f18 = 0x2E000080;
        fx->f08 = 3;
        fx->f26 = 0x10;
        STG_SET_BYTE_PAIR(fx->f0A, fx->f0B, 0, 0);
        fx->f24 = 0x28;
        fx->f09 = fx->f3;
        return;
    case 3:
        fx->f14 = 0x3D48002E;
        fx->f22 = 0xE0;
        fx->f23 = 0x60;
        fx->f08 = 4;
        fx->f09 = 0xC;
        STG_SET_BYTE_PAIR(fx->f0A, fx->f0B, 0, 0);
        fx->f18 = 0x2E808080;
        fx->f26 = 0;
        *(Row3 *)&tab[0] = D_801001D8;
        *(Row3 *)&tab[8] = D_801001DC;
        PS1_RESIDUE(tab[3]); /* Original PS1 stack residue: only 3 bytes of each row are copied; zero on the host. */
        PS1_RESIDUE(tab[4]);
        PS1_RESIDUE(tab[5]);
        PS1_RESIDUE(tab[6]);
        PS1_RESIDUE(tab[7]);
        PS1_RESIDUE(tab[11]);
        PS1_RESIDUE(tab[12]);
        PS1_RESIDUE(tab[13]);
        PS1_RESIDUE(tab[14]);
        PS1_RESIDUE(tab[15]);
        /* the table index is the signed byte f0C, read twice like the asm */
        fx->f24 = (u8)*(tab + *(s8 *)((u8 *)fx + 0xC) /* PS1-layout */);
        fx->f0C = (tab + *(s8 *)((u8 *)fx + 0xC) /* PS1-layout */)[8];
        fx->kind |= 0x20;
        return;
    case 4:
        fx->f14 = 0x3D08000E;
        fx->f22 = 0xE0;
        fx->f23 = 0x20;
        fx->f08 = 3;
        fx->f18 = 0x2E000080;
        fx->f09 = 0;
        STG_SET_BYTE_PAIR(fx->f0A, fx->f0B, 0, 0);
        fx->f26 = 0;
        fx->f24 = 0x28;
        fx->kind |= 0x20;
        return;
    }
}

/* Decrements f0B; at 0 calls func_80031988(rec) and returns. Otherwise adds 0xFFDFDFE0 to the word at +0x18 and 8 to the halfword at +0x24. */
void func_80112524(StgRec *rec) {
    rec->f0B--;
    if (rec->f0B == 0) {
        func_80031988((u8 *)rec);
        return;
    }
    *(s32 *)((u8 *)rec + 0x18) += 0xFFDFDFE0; /* PS1-layout */
    *(u16 *)((u8 *)rec + 0x24) += 8; /* PS1-layout */
}

/* Switch on f09 (signed). 2 and above return. 0: f09 = 1 and, by the signed byte f0C, (f18, f26) = 0: (0x2E000080, 8), 1: (0x2E008000, 0x800), 2: (0x2E008080, 0x808); then continues as 1. 1: with temp = the halfword f24, at or above 0x20 it sets f09 = 2, f24 = 0 and returns; otherwise f24 = temp + 6 and f18 += f26. */
void func_80112588(StgRec *h) {
    StgFx *fx = (StgFx *)h;
    s16 temp; /* matching: temp stays an s16 (an s32 local removes the original extra move and the eight-byte frame, changes twelve listing lines and shrinks the function from 228 to 216 bytes) */
    s32 mode;

    mode = fx->f09; /* s32 local: the original compares signed (slti), a u8 field gives sltiu */
    if (mode != 1) {
        if (mode >= 2) {
            return;
        }
        if (mode != 0) {
            return;
        }
        fx->f09 = 1;
        switch (*(s8 *)&fx->f0C) {
        case 0:
            fx->f18 = 0x2E000080;
            fx->f26 = 8;
            break;
        case 1:
            fx->f18 = 0x2E008000;
            fx->f26 = 0x800;
            break;
        case 2:
            fx->f18 = 0x2E008080;
            fx->f26 = 0x808;
            break;
        }
    }
    temp = fx->f24;
    if (temp >= 0x20) {
        fx->f09 = 2;
        fx->f24 = 0;
        return;
    }
    fx->f24 = temp + 6;
    fx->f18 += fx->f26;
}

/* When f24 is 0 or below, calls func_80031988(rec) and returns. Otherwise f24 -= 8 and f18 -= f26. */
void func_8011266C(StgRec *h) {
    if (((StgFx *)h)->f24 <= 0) {
        func_80031988((u8 *)h);
        return;
    }
    ((StgFx *)h)->f24 -= 8;
    ((StgFx *)h)->f18 -= ((StgFx *)h)->f26;
}

/* When f09 is 0, calls func_80031988(rec) and returns. Otherwise adds 0xFFF5F5F6 to the word at +0x18 and f0C to the halfword at +0x24, and decrements f09. */
void func_801126C0(StgRec *rec) {
    if (rec->f09 == 0) {
        func_80031988((u8 *)rec);
        return;
    }
    *(s32 *)((u8 *)rec + 0x18) += 0xFFF5F5F6; /* PS1-layout */
    *(u16 *)((u8 *)rec + 0x24) += rec->f0C; /* PS1-layout */
    rec->f09--;
}

/* The animation record's per-frame step: its state table holds Stg_anim_start (0) and Stg_anim_update (1).
 * Runs the state handler of a stage record: calls the function that the table D_8011557C holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void Stg_anim_run(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_8011557C[obj->f08])(obj);
}

extern u32 D_8011546C[];

/* Starts the animation script of the object (the script table D_8011546C, indexed by the script number script_id): the script address goes to both the first entry (script) and the current entry (entry),
 * the tick counter starts at 0 for the entry's duration, the current frame's image words are addressed from the entry's frame index (the first step of Stg_anim_advance, which then runs once; a non-zero result
 * hands the object to func_800319F4), and the state f08 becomes 1. (It takes the StgRec * of the dispatch type StgFn and works on its StgAnim view.) */
void Stg_anim_start(StgRec *obj) {
    /* The statement order is needed for the match: store the duration entry_ticks, read the script's first entry, then clear ticks_shown; clearing ticks_shown before the duration store gives 4 differing lines and 160 B instead of 156. */
    StgAnimCmd *cur, *first; /* the entry (for its duration) and the script's first entry (for its frame index): the same record read twice */
    ((StgAnim *)obj)->script = ((StgAnim *)obj)->entry = D_8011546C[((StgAnim *)obj)->script_id];
    cur = PS1_P(StgAnimCmd, ((StgAnim *)obj)->entry);
    ((StgAnim *)obj)->entry_ticks = cur->dur;
    first = PS1_P(StgAnimCmd, ((StgAnim *)obj)->script);
    ((StgAnim *)obj)->ticks_shown = 0;
    ((StgAnim *)obj)->cur_image = PS1_A(D_800AD168) + (first->lo + ((u32)first->hi << 8)) * 2;
    if (Stg_anim_advance((StgAnim *)obj)) {
        func_800319F4((u8 *)obj);
    }
    ((StgAnim *)obj)->f08 = 1;
}

/* State 1 of the animation record (after Stg_anim_start): ticks, Stg_anim_advance at the end of an entry, the palette step.
 * Increments f0D; once f0C is below the signed f0D, a non-zero Stg_anim_advance(rec) calls func_800319F4(rec). Then Stg_anim_palette_step(rec). */
void Stg_anim_update(StgRec *rec) {
    rec->f0D++;
    if (rec->f0C < rec->f0D) {
        if (Stg_anim_advance((StgAnim *)rec)) {
            func_800319F4((u8 *)rec);
        }
    }
    Stg_anim_palette_step((StgAnim *)rec);
}

extern u16 D_801154D8[];
extern u16 D_801154DA[];
extern u16 D_801154DC[];

/* Per-frame step of an animation slot (the same as st08 Stg_anim_palette_step, st17 and the other copies): the script number (byte +3) selects a row of three halfwords in D_801154D8: the index of the first
 * halfword of the slot's area in main's image-word table D_800AD168, the number of halfwords, and a blend flag. With the flag set every halfword of the image at the address
 * in +0x14 is blended toward the one at the address in +0x18: each 5-bit channel moves by ticks_shown of entry_ticks, and the result is stored with bit 15 set. With the flag clear
 * the halfwords at the address in +0x14 are copied into the area in blocks of 32 bytes (func_800176DC), only when the tick ticks_shown is 0. */
void Stg_anim_palette_step(StgAnim *a) {
    /* unused frame slot shared with the sibling Stg_anim_palette_step functions (st00 text_80118B1C.c and the others): the same 48 B frame,
     * ra saved at sp+40 and nothing else live in it, so the original frame is 0x10 bytes larger than the live locals need (kept for the match) */
    s32 pad[4];
    s32 base = D_801154D8[a->script_id * 3];
    s32 fade = D_801154DC[a->script_id * 3];
    s32 n = D_801154DA[a->script_id * 3];
    if (fade != 0) {
        s32 i;
        for (i = 0; i < n; i++) {
            s32 t = a->ticks_shown; /* read in the loop, as in the st00 sibling */
            s32 p = PS1_P(u16, a->prev_image)[i];
            s32 q = PS1_P(u16, a->cur_image)[i];
            s32 r = p & 0x1F;
            s32 g = (p & 0x3E0) >> 5;
            s32 bl = (p & 0x7C00) >> 10;
            s32 d = a->entry_ticks;
            r += (((q & 0x1F) - r) * t) / d;
            g += (((((q & 0x3E0) >> 5)) - g) * t) / d;
            bl += (((((q & 0x7C00) >> 10)) - bl) * t) / d;
            /* shifted as u32 (the interpolated channel can go negative, and a signed << of that is UB); the (s32) on the green term keeps the ~0x7FFF OR signed, as in st00 */
            *(u16 *)(D_800AD168 + (base + i) * 2) = r | ((s32)((u32)g << 5) | ~0x7FFF) | ((u32)bl << 10);
        }
        return;
    }
    if (a->ticks_shown == 0) {
        func_800176DC(PS1_P(u8, a->prev_image), D_800AD168 + base * 2, n / 16);
    }
}

/* Moves the animation record to its next command (called by Stg_anim_update); -1 when the list has ended.
 * Steps the animation script of a. prev_image = cur_image. With the control byte ctl of the
 * current entry: ctl >= 0 moves the entry on by 4; ctl == -1 returns -1 when entry_ticks equals
 * ticks_shown (else the same entry is reloaded); any other negative ctl sets the entry to script
 * + (ctl & 0x7F) * 4. Then entry_ticks = the entry's dur byte, ticks_shown = 0, cur_image =
 * D_800AD168 + (lo + (hi << 8)) * 2, and it returns 0. */
s32 Stg_anim_advance(StgAnim *a) {
    StgAnimCmd *c;
    s8 ctl; /* s8: an s32 gives 9 differing lines (180 -> 172 B) */
    c = PS1_P(StgAnimCmd, a->entry);
    a->prev_image = a->cur_image;
    ctl = c->ctl;
    if (ctl < 0) {
        if (ctl == -1) {
            if (a->entry_ticks == a->ticks_shown) {
                return -1;
            }
        } else {
            a->entry = a->script + (ctl & 0x7F) * 4;
        }
    } else {
        a->entry = a->entry + 4;
    }
    c = PS1_P(StgAnimCmd, a->entry);
    a->entry_ticks = c->dur;
    a->ticks_shown = 0;
    a->cur_image = PS1_A(D_800AD168) + (c->lo + ((u32)c->hi << 8)) * 2;
    return 0;
}

/* Runs the state handler of a stage record: calls the function that the table D_80115584 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80112B18(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_80115584[obj->f08])(obj);
}

/* Calls D_8011558C[f3](rec). */
void func_80112B54(StgRec *h) {
    StgFx *fx = (StgFx *)h;
    PS1_FN(StgFxFn, D_8011558C[fx->f3])(fx);
}

/* Hands the record `rec` back to the 0x24-byte actor pool at D_800A2D08: one call of func_800319F4, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_80112B90(StgRec *rec) {
    func_800319F4((u8 *)rec);
}
