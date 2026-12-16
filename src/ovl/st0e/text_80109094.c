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
#include "ovl/stgsparkline.h"
#include "stage_id.h"
extern u8 St0e_watch_spawn_pairs[];
extern u8 St0e_watch_first_spawn_id;
extern u32 St0e_watch_lists_by_stage[];
void Stg_watch_update(StgRec *);

/* Game_stage seen as a member of a one-byte record (PS1-layout), as in st09's Stg_watch_init (the same function): a member access is reloaded after the stores below,
 * a plain read of the scalar is kept in a register from the first use */
typedef struct { s8 v; } Stage1;
PS1_LAYOUT(Stage1, 1);

/* The Stg_watch_init family (same asm, tools/families.py --extent; m7-extfam1 r1): also st13. */
/* Init: f00 = 1; bytes 0x1C and 0x1D = -1; the word at pos (+0x14) = St0e_watch_lists_by_stage[Game_stage][D_800C1B61[0]] (a PS1
 * address), the word at +0x18 = 0; St0e_watch_spawn_pairs[0] = -1, St0e_watch_first_spawn_id = 0xFF. Switch on Game_stage: Sce_flag_clear with
 * 0x630 (stage 0), 0x610 (9, 14), 0x620 (19), 0x609 (20), 0x605 (26), 0x604 (29). Then f08 = 1,
 * Stg_watch_update(rec). */
void Stg_watch_init(StgRec *rec) {
    /* PS1-layout: the word at 0x18 and the bytes 0x1C and 0x1D of the record; the -1 stores are s8 so that they stay apart from the 0xFF below (u8 shares one register) */
    rec->f00 = 1;
    *((s8 *)rec + 0x1D) = -1;
    *((s8 *)rec + 0x1C) = -1;
    *(u32 *)&rec->pos = PS1_P(u32, St0e_watch_lists_by_stage[((Stage1 *)&Game_stage)->v])[D_800C1B61[0]];
    STG_SET_HALF_PAIR(rec->pos.z, rec->pos.w, 0, 0);
    *(s8 *)St0e_watch_spawn_pairs = -1;
    St0e_watch_first_spawn_id = 0xFF;
    switch (((Stage1 *)&Game_stage)->v) {
    case 0:
        Sce_flag_clear(0x630);
        break;
    case 9:
        Sce_flag_clear(0x610);
        break;
    case 14: /* a separate arm: the merged case 9/14 label changes lines and shrinks the function by 8 bytes */
        Sce_flag_clear(0x610);
        break;
    case 19:
        Sce_flag_clear(0x620);
        break;
    case 20:
        Sce_flag_clear(0x609);
        break;
    case 26:
        Sce_flag_clear(0x605);
        break;
    case 29:
        Sce_flag_clear(0x604);
        break;
    }
    rec->f08 = 1;
    Stg_watch_update(rec);
}

/* MATCHING since m7-f191watch1 (FUNCTIONAL before); its functest is kept (src/pc/functest/st00_Stg_watch_update.c, its fifth unit). */
extern u32 D_800987E8, D_800987CC, D_800989CC;
extern u32 D_80098B20[];
extern u32 St0e_watch_prev_class40_mask, St0e_watch_prev_class20_mask, St0e_watch_prev_class60_mask, St0e_watch_prev_classE0_mask;

/* The per-frame state (slot 1 of St0e_watch_handlers) of the stage's watch record: the same function as the Stg_watch_update of st00, st09, st13, st14, st1a and st1d (identical asm under masking of the relocations; include/ovl/stgwatch.h). Walks the record's watch list (StgWatchArea `list`, the word +0x14; entries StgWatch up to the one whose first halfword is -1) with the pairs of bytes St0e_watch_spawn_pairs
 * (a slot number of the entry's targets, a code; the list ends at a code of 0xFF, the first code is St0e_watch_first_spawn_id, which is 0xFF for an empty list):
 *   - an entry whose key is the area's `key` (the record's signed byte +0x1C): for each pair whose code names one of the four pad classes and whose bit changed
 *     (set in the copy and different now: the bit 31 - (code & 0x1F)), the flag number at +0x14 of the entry's target record `slot` is set (func_8001DA8C);
 *   - another entry, when the player's cell is inside its box ((x >> 9) - x0 below w, same for z): the area's `current` (the record's word +0x18) = the entry's address and
 *     its byte +8 = 2 and, unless byte +0x1C is -1 or St0e_watch_first_spawn_id is 0xFF, for each pair of a class: the object func_80036294(code) is
 *     set to state 2 and its handler called, or, when the bit changed, the flag set as above. The handler is picked from the scratchpad tables
 *     0x58 / 0x5C (by the object's bytes +2 and +4), 0x60 and 0x6C (by +2) for the classes 0x20, 0x40, 0x60 and 0xE0.
 * At the end the four pad words are copied to their copies (St0e_watch_prev_class20/40/60/E0_mask). */
void Stg_watch_update(StgRec *rec) {
    StgWatchArea *watch = (StgWatchArea *)((u8 *)rec + 0x14); /* PS1-layout: the watch record's own fields, three of them used here, also across the calls; the asm keeps this address in its own register (addiu s7,fp,0x14) */
    u32 entry_addr = watch->list; /* the entry's address as stored (KSEG0 or KSEG1): `current` gets the same form */
    u8 *code, *slot;
    /* Two work words, each holding two values in turn (the asm keeps each in one register, $a1 and $v1, for both): the player's cell distances from
     * the box corner (x in work_a, z in work_b), then for a pair the bit number of its code (work_a) and the bits that were set and changed (work_b). */
    u32 work_a, work_b;

    if (PS1_P(StgWatch, entry_addr)->end != -1) {
        do {
            StgWatch *ent = PS1_P(StgWatch, entry_addr);
            s8 key = watch->key; /* the field's own type: read once per entry (one lb), compared sign-extended with the entry's key and with -1 */

            if (ent->key != key) {
                work_a = (D_800B51C4[0] >> 9) - ent->x;
                work_b = (D_800B51C8[0] >> 9) - ent->z;
                if (work_a < ent->w && work_b < ent->h) {
                    if (key != -1 && (slot = St0e_watch_spawn_pairs, St0e_watch_first_spawn_id != 0xFF)) {
                        code = slot + 1; /* PS1-layout: a pair is two bytes (slot, code); `code` walks the code bytes */
                        do {
                            switch (Pool_class_of_id(*code)) {
                            case 0x20: {
                                StgRec *object = (StgRec *)func_80036294(*code);

                                work_b = (D_800987E8 ^ St0e_watch_prev_class20_mask) & St0e_watch_prev_class20_mask;
                                work_a = *code & 0x1F;
                                if ((work_b & ((1u << 31) >> work_a)) != 0) {
                                    code += 2;
                                    func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)*slot * 24 + 0x14));
                                    break;
                                }
                                object->f08 = 2;
                                PS1_FN(ObjCall, PS1_P(u32, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)))[object->f02])[object->f04])((ObjHdr *)object);
                                code += 2;
                                break;
                            }
                            case 0x40: {
                                StgRec *object = (StgRec *)func_80036294(*code);

                                work_b = (D_80098B20[0] ^ St0e_watch_prev_class40_mask) & St0e_watch_prev_class40_mask;
                                work_a = *code & 0x1F;
                                if ((work_b & ((1u << 31) >> work_a)) != 0) {
                                    code += 2;
                                    func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)*slot * 24 + 0x14));
                                    break;
                                }
                                object->f08 = 2;
                                PS1_FN(ObjCall, PS1_P(u32, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)))[object->f02])[object->f04])((ObjHdr *)object);
                                code += 2;
                                break;
                            }
                            case 0x60: {
                                StgRec *object = (StgRec *)func_80036294(*code);

                                work_b = (D_800987CC ^ St0e_watch_prev_class60_mask) & St0e_watch_prev_class60_mask;
                                work_a = *code & 0x1F;
                                if ((work_b & ((1u << 31) >> work_a)) != 0) {
                                    code += 2;
                                    func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)*slot * 24 + 0x14));
                                    break;
                                }
                                object->f08 = 2;
                                PS1_FN(ObjCall, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)))[object->f02])((ObjHdr *)object);
                                code += 2;
                                break;
                            }
                            case 0xE0: {
                                StgRec *object = (StgRec *)func_80036294(*code);

                                work_b = (D_800989CC ^ St0e_watch_prev_classE0_mask) & St0e_watch_prev_classE0_mask;
                                work_a = *code & 0x1F;
                                if ((work_b & ((1u << 31) >> work_a)) != 0) {
                                    code += 2;
                                    func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)*slot * 24 + 0x14));
                                    break;
                                }
                                object->f08 = 2;
                                PS1_FN(ObjCall, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)))[object->f02])((ObjHdr *)object);
                                code += 2;
                                break;
                            }
                            default:
                                code += 2;
                                break;
                            }
                            slot += 2;
                        } while (*code != 0xFF);
                    }
                    watch->current = entry_addr;
                    rec->f08 = 2;
                }
            } else if (slot = St0e_watch_spawn_pairs, St0e_watch_first_spawn_id != 0xFF) {
                code = slot + 1; /* PS1-layout: as above */
                do {
                    switch (Pool_class_of_id(*code)) {
                    case 0x20:
                        work_b = (D_800987E8 ^ St0e_watch_prev_class20_mask) & St0e_watch_prev_class20_mask;
                        work_a = *code & 0x1F;
                        if ((work_b & ((1u << 31) >> work_a)) != 0) {
                            func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)*slot * 24 + 0x14));
                        }
                        code += 2;
                        break;
                    case 0x40:
                        work_b = (D_80098B20[0] ^ St0e_watch_prev_class40_mask) & St0e_watch_prev_class40_mask;
                        work_a = *code & 0x1F;
                        if ((work_b & ((1u << 31) >> work_a)) != 0) {
                            func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)*slot * 24 + 0x14));
                        }
                        code += 2;
                        break;
                    case 0x60:
                        work_b = (D_800987CC ^ St0e_watch_prev_class60_mask) & St0e_watch_prev_class60_mask;
                        work_a = *code & 0x1F;
                        if ((work_b & ((1u << 31) >> work_a)) != 0) {
                            func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)*slot * 24 + 0x14));
                        }
                        code += 2;
                        break;
                    case 0xE0:
                        work_b = (D_800989CC ^ St0e_watch_prev_classE0_mask) & St0e_watch_prev_classE0_mask;
                        work_a = *code & 0x1F;
                        if ((work_b & ((1u << 31) >> work_a)) != 0) {
                            func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)*slot * 24 + 0x14));
                        }
                        code += 2;
                        break;
                    default:
                        code += 2;
                        break;
                    }
                    slot += 2;
                } while (*code != 0xFF);
            }
            entry_addr += sizeof(StgWatch);
        } while (PS1_P(StgWatch, entry_addr)->end != -1);
    }
    St0e_watch_prev_class20_mask = D_800987E8;
    St0e_watch_prev_class40_mask = D_80098B20[0];
    St0e_watch_prev_class60_mask = D_800987CC;
    St0e_watch_prev_classE0_mask = D_800989CC;
}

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
 * each entry whose flag Sce_flag_test(e->flag) is 0, switch on e->cls: 0x20 Pool_take_class20_actor, 0x40 Pool_take_class40_actor,
 * 0x60 func_80031518, 0xE0 Pool_take_classE0_object allocate an object; when non-NULL it is filled from the entry and the
 * pair (entry index, object byte 1) is appended at St0e_watch_spawn_pairs. After the loop it writes -1 and 0xFF at the current
 * pair slot, copies hdr->h2 to byte 0x1C and hdr->h0 to byte 0x1D, and sets f08 = 1.
 * Slot 2 of the watch record's state table St0e_watch_handlers (indexed by f08; slot 1 Stg_watch_update). */
void Stg_watch_spawn_list(StgRec *rec) {
    s32 i = 0;
    StgSpawnHdr *hdr = PS1_P(StgSpawnHdr, ((StgWatchArea *)((u8 *)rec + 0x14))->current); /* PS1-layout: shared watch area at record +0x14 */
    StgSpawnEnt *e = PS1_P(StgSpawnEnt, hdr->list);
    u8 *pair = St0e_watch_spawn_pairs;
    StgWatchArea *w = (StgWatchArea *)((u8 *)rec + 0x14); /* PS1-layout: the shared watch area */

    if (e->id != -1) {
        do {
            if (Sce_flag_test(e->flag) == 0) {
                switch (e->cls) {
                case 0x20: {
                    u8 *o = Pool_take_class20_actor();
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
                    u8 *o = Pool_take_class40_actor();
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
                    u8 *o = Pool_take_classE0_object();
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
                        code = o[1]; /* PS1-layout: ObjHdr pool ID */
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
    w->key = hdr->h2;
    PS1_ORDER();
    w->f09 = hdr->h0;
    rec->f08 = 1;
}

/* Runs the state handler of a stage record: calls the function that the table St0e_spinning_object_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St0e_dispatch_spinning_object(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St0e_spinning_object_handlers[obj->f08])(obj);
}

/* f00 |= 6, func_8002F9C4(rec, rec + 3), f40 = 0x02808080, the word at +0x4C = 0. When f03 == 0: 7 times
 * func_80031618(); each non-NULL object address goes to St0e_spinning_object_effect_slots[i] and its bytes 0, 2, 3 and 0xC are set to 1,
 * 0x18, 0 and f01. Then o = Pool_take_classE0_object(); when non-NULL it is set up from f00, f02, f38 and colour 0x2C808080,
 * o[8]++, f0D++ and the record's child word (StgChildLinkRec.child, +0x48) = its address. f08++ runs in every case. */
void Stg_spin_object_init(StgRec *rec) {
    u32 i;
    u8 *o;
    u8 *o2;

    rec->f00 |= 6;
    func_8002F9C4((u8 *)rec, (u8 *)rec + 3); /* PS1-layout: the sub-record at +3 */
    rec->f40 = 0x02808080;
    OW((u8 *)rec, 0x4C) = 0; /* PS1-layout */
    if (rec->f03 == 0) {
        i = 0;
        do {
            o = func_80031618();
            if (o != NULL) {
                /* PS1-layout: the effect slot's bytes at 0, 2, 3 and 0xC */
                St0e_spinning_object_effect_slots[i] = PS1_A(o);
                o[0] = 1;
                o[2] = 0x18;
                o[3] = 0;
                o[0xC] = rec->f01;
            }
            i++;
        } while (i < 7);
    }
    o2 = Pool_take_classE0_object();
    if (o2 != NULL) {
        /* PS1-layout: the second slot's bytes at 0, 2, 3, 8, 0xC..0xF and the halfwords at 0x38..0x3C, words at 0x40 and 0x4C */
        o2[0] = rec->f00;
        o2[2] = rec->f02;
        o2[3] = 1;
        o2[0xC] = 0;
        o2[0xD] = 0;
        o2[0xE] = 0;
        o2[0xF] = 0;
        OH(o2, 0x38) = rec->f38.x;
        OH(o2, 0x3A) = rec->f38.y;
        OH(o2, 0x3C) = rec->f38.z;
        func_8002F9C4(o2, o2 + 3);
        OW(o2, 0x40) = 0x2C808080;
        OW(o2, 0x4C) = 0;
        o2[8]++;
        rec->f0D++;
        ((StgChildLinkRec *)rec)->child = PS1_A(o2);
    }
    rec->f08++;
}

/* On the StgMove view: clears fix.x, fix.z, the words of pos2.x and pos2.z and fix2.x; ang.z += 0x20; sets the
 * word at pos.z and fix.y/fix.w to 0x1000; RotMatrixY(ang.z, matrix at +0x18), then ScaleMatrix(matrix,
 * St0e_spin_object_scale). */
void Stg_spin_object_turn_step(StgRec *h) {
    StgMove *r = (StgMove *)h;
    MATRIX *mtx;

    mtx = (MATRIX *)((u8 *)r + 0x18); /* PS1-layout */
    r->fix.x = 0;
    r->fix.z = 0;
    STG_SET_HALF_PAIR(r->pos2.x, r->pos2.y, 0, 0);
    STG_SET_HALF_PAIR(r->pos2.z, r->pos2.w, 0, 0);
    r->fix2.x = 0;
    r->ang.z = r->ang.z + 0x20;
    STG_SET_HALF_PAIR(r->pos.z, r->pos.w, 0x1000, 0);
    r->fix.y = 0x1000;
    r->fix.w = 0x1000;
    RotMatrixY(r->ang.z, mtx);
    ScaleMatrix(mtx, St0e_spin_object_scale);
}

/* Pool_defer_classE0_free(rec); when f0D != 0 also Pool_defer_classE0_free on the record whose address is at +0x48. Then for i in
 * 0..6: func_80031988 on the object at St0e_spinning_object_effect_slots[i]. */
void Stg_spin_object_release(StgRec *rec) {
    u32 i;

    Pool_defer_classE0_free((u8 *)rec);
    if (rec->f0D != 0) {
        Pool_defer_classE0_free(PS1_P(u8, ((StgChildLinkRec *)rec)->child));
    }
    i = 0;
    do {
        func_80031988(PS1_P(u8, St0e_spinning_object_effect_slots[i]));
        i++;
    } while (i < 7);
}

/* Calls St0e_object_subtype_handlers[f3](fx) as a StgFxFn. */
void Stg_dispatch_subtype(ObjHdr *h) {
    StgFx *fx = (StgFx *)h;
    PS1_FN(StgFxFn, St0e_object_subtype_handlers[fx->f3])(fx);
}

/* Runs the state handler of a stage record: calls the function that the table St0e_entry_object_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St0e_dispatch_entry_object(StgFx *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St0e_entry_object_handlers[obj->f08])(obj);
}

extern s16 D_800C1CA4[];
extern s16 D_800C1CA6;
extern s16 D_800C1CA8;
extern s16 D_800C1CAA;
extern s32 St0e_entry_object_ground_probe_vector[3];
extern u8 St0e_entry_object_default_reach_box[];
extern u8 St0e_entry_object_alternate_reach_box[];
void Stg_entry_object_step(StgRec *arg0);

/* Builds the matrix at +0x18 (diagonal 0x1000, the rest of f1C..f34 cleared), f00 |= 6, sets the halfword at +0x32
 * to f0F as s8 times 16 and calls RotMatrixYXZ on the SVECTOR at +0x30. func_8002F9C4(rec, NULL) in stage 0xE,
 * else (rec, rec + 0xC); f0B = f0D. In stages 0xE and 0x14 (and when the halfword at Game_stage is 0x13): f10 =
 * St0e_entry_object_default_reach_box and, depending on f05, *D_800C1CA4 and whether f38 matches the player's pos, either resets f09/state,
 * sets f38.y and f0E = 8, or moves the player to f38 and starts func_8001A050(0x176). Other stages pick f10 from
 * f0F, then adjust f38.y and f05 from D_800C1CAA, D_800C1CA6 or D_800C1CA8. Always ends with f08 = 1, f40 =
 * 0x2C808080, f0D = 0x78, Stg_entry_object_step(rec). */
#ifdef NON_MATCHING
/* FUNCTIONAL: P-Q1 (2026-11-29) admits the register-only height copy w2. P-Q2 admits a typed matrix at +0x18.
 * This body retains pad[4] (frame-pad), the D_800C1CA4 address across three calls (addr-across-call), and the raw
 * +0x2C pointer (D7). PS1 build is INCLUDE_ASM. Functest: st0e_Stg_init_entry_object (entryinit.h). */
void Stg_init_entry_object(StgRec *rec) {
    PL_WORK *pl;
    u8 *p2c;
    s16 w; /* narrow copy of D_800C1CAA: loaded once and stored from the same register */
    s32 v;
    s16 w2; /* matching form: narrow copy of v for the halfword store, which keeps the load sign-extended and the store from a second register */
    /* unused: sizes the original's 72 B frame (unused local area sp+16..47); no same-file sibling covers it, so it is the frame-pad device (refused 2026-11-01 / 11-07; the copies in other overlays are not frame evidence, 11-04) */
    s32 pad[4];
    s16 x; /* the compared x, stored back as it is; matching form: a halfword, widening it changes 17 listing lines, the register choices and the frame (0x48 to 0x40) */
    s32 ux; /* the second copy reloads x as an unsigned halfword: the (u16) casts keep that load (also for y and z) */
    s16 *flag;
    s32 y;
    s32 z;
    u8 *pos;

    /* matching form: the matrix at 0x18 is set through words; equivalent named matrix-component stores change 43 listing lines and grow the function by 20 bytes */
    STG_SET_HALF_PAIR(rec->pos.z, rec->pos.w, 0x1000, 0);
    rec->f20 = 0x1000;
    rec->f28 = 0x1000;
    rec->f1C = 0;
    rec->f24 = 0;
    rec->f2C = 0;
    rec->f30 = 0;
    rec->f34 = 0;
    /* matching form: the two halfword clears repeat part of the word clears above; dropping them changes 36 listing lines and shrinks the function by 8 bytes */
    *(s16 *)((u8 *)rec + 0x30) = 0; /* PS1-layout */
    *(s16 *)((u8 *)rec + 0x34) = 0; /* PS1-layout */
    rec->f00 |= 6;
    *(s16 *)((u8 *)rec + 0x32) = (s32)((u32)rec->f0F << 0x18) >> 0x14; /* PS1-layout */
    RotMatrixYXZ((SVECTOR *)((u8 *)rec + 0x30) /* PS1-layout */, (MATRIX *)((u8 *)rec + 0x18) /* PS1-layout */);
    pl = (PL_WORK *)D_800B51B0;
    p2c = (u8 *)rec + 0x2C; /* PS1-layout: f2C and the halfword at +0x32 */
    if (Game_stage[0] == STAGE_CARDON_RUINS) {
        func_8002F9C4((u8 *)rec, NULL);
    } else {
        func_8002F9C4((u8 *)rec, (u8 *)rec + 0xC); /* PS1-layout */
    }
    rec->f0B = rec->f0D;
    if (Game_stage[0] == STAGE_CARDON_RUINS || Game_stage[0] == STAGE_LAKE_RUINS || PS1_GET_BYTE_PAIR_HALF(Game_stage[0], D_800C1B61[0]) /* one lhu over the stage and the area */ == STAGE_AREA(STAGE_CLOZER_RUINS, 0)) {
        rec->f10 = (s32)PS1_A(St0e_entry_object_default_reach_box);
        if ((rec->f05 & 0xF) != 0 || *(flag = D_800C1CA4) /* matching form: the address stays in a register for the store at the end of the success path */ != 0) {
            rec->f09 = 0;
            rec->state = 0;
            if (Game_stage[0] == STAGE_CARDON_RUINS) {
                rec->f38.y = -0x181;
            } else if (Game_stage[0] == STAGE_LAKE_RUINS) { /* matching form: the two stages keep separate arms; one test of both folds to a range test */
                rec->f38.y = -1;
            } else if (Game_stage[0] == STAGE_CLOZER_RUINS) {
                rec->f38.y = -1;
            }
            rec->f0E = 8;
        } else {
            x = rec->f38.x;
            if (x == pl->pos.x && rec->f38.z == pl->pos.z) {
                pl->pos.x = x;
                pl->savedPos.x = x;
                y = (u16)rec->f38.y; /* kept as written: cast `(u16)` removed: 1 differing line */
                pl->pos.y = y;
                pl->savedPos.y = y;
                z = (u16)rec->f38.z; /* kept as written: cast `(u16)` removed: 1 differing line */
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
                pos = (u8 *)&rec->f38;
                pl->f09 = 1;
                pl->fBD |= 0x10;
                ux = (u16)rec->f38.x; /* kept as written: cast `(u16)` removed: 1 differing line */
                pl->pos.x = ux;
                pl->savedPos.x = ux;
                y = (u16)rec->f38.y; /* kept as written: cast `(u16)` removed: 1 differing line */
                pl->pos.y = y;
                pl->savedPos.y = y;
                z = (u16)rec->f38.z; /* kept as written: cast `(u16)` removed: 1 differing line */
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
                rec->f0E = 8;
                rec->f09 = 2;
                *(u32 *)p2c = func_80048EA4(pos, St0e_entry_object_ground_probe_vector, 0, 0xFFFF);
                func_8001A050(0x176, (StgPos *)pos);
                *flag = 1;
            } else {
                rec->f09 = 0;
                rec->state = 0;
                if (Game_stage[0] == STAGE_CARDON_RUINS) {
                    rec->f38.y = -0x181;
                } else if (Game_stage[0] == STAGE_LAKE_RUINS) { /* matching form: separate arms, as above */
                    rec->f38.y = -1;
                } else if (Game_stage[0] == STAGE_CLOZER_RUINS) {
                    rec->f38.y = -1;
                }
                rec->f0E = 8;
                D_800C1CA4[0] = 1;
            }
        }
    } else {
        if ((s8)rec->f0F == 0) {
            rec->f10 = (s32)PS1_A(St0e_entry_object_default_reach_box);
        } else {
            rec->f10 = (s32)PS1_A(St0e_entry_object_alternate_reach_box);
        }
        rec->f09 = 0;
        rec->state = 0;
        if ((rec->f05 & 0xF) == 2) {
            w = D_800C1CAA;
            if (w != 0) {
                *(u32 *)p2c = rec->f38.y;
                rec->f38.y = w;
                rec->f05 = 0x11;
            } else {
                *(u32 *)p2c = rec->f38.y;
            }
        } else {
            *(u32 *)p2c = rec->f38.y;
            v = (rec->f0B == 0) ? D_800C1CA6 : D_800C1CA8;
            w2 = v;
            if (v != 0) {
                rec->f38.y = w2;
                rec->f05 = (rec->f05 & 0xF0) | 2;
            }
        }
    }
    rec->f08 = 1; /* matching form: stored before the colour word, which gives the constants the original registers */
    rec->f40 = 0x2C808080;
    rec->f0D = 0x78;
    Stg_entry_object_step(rec);
}
#else
INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text_80109094", Stg_init_entry_object);
#endif

/* Calls St0e_entry_object_phases[f09](rec) as a StgFn, then func_80051B68(rec, 5, -1, 0). */
void Stg_entry_object_step(StgRec *rec) {
    PS1_FN(StgFn, St0e_entry_object_phases[rec->f09])(rec);
    func_80051B68((u8 *)rec, 5, -1, 0);
}

/* Hands the record `rec` back to the 0x50-byte actor pool at Pool_classE0_records: one call of Pool_defer_classE0_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St0e_defer_classE0_free_A284(StgRec *rec) {
    Pool_defer_classE0_free((u8 *)rec);
}

/* Phase 0 of the entry object, a lift (St0e_entry_object_phases[0], run by Stg_entry_object_step; phases 1 and 2 are
 * Stg_lift_slide_to_limit and Stg_lift_carry_player). Checks the bound player's heading against the gate heading.
 * Scene flags and the player's readiness govern the gate's use animation
 * and sounds. Some uses also save the player's position and change mode.
 * Same body as st13's Stg_entry_object_wait_player_use (tools/families.py). */
/* FAKEMATCH(D7, edited body): the &gate sub-record address (StgTurnGateRec form 2, 2026-11-18 19:45) is formed at entry and read once, for the heading, after the flag calls (D7, refused 2026-10-26 / 11-02). */
void Stg_entry_object_wait_player_use(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    StgTurnGate2C *gate = &((StgTurnGateRec *)obj)->gate;
    s32 msg_flags;
    s32 heading_sfx; /* matching form: one local for the heading and for the sound number (separate locals change the temporaries of the player copy: 12 listing lines) */
    StgPos *snd_pos;
    s32 phase;
    s32 dir;
    s32 fix_x;

    if (Game_stage[0] != STAGE_CLOZER_RUINS || Sce_flag_test(0x64B) == 0) {
        if (obj->state == 1 || Sce_flag_test(0x49) == 0) {
            msg_flags = D_80098A58;
        } else {
            msg_flags = 0;
        }
        if (obj->state == 0) {
            heading_sfx = gate->rot.vy;
            if (((heading_sfx + 0x620) & 0xFFF) < pl->rot.y && pl->rot.y < ((heading_sfx + 0x9E0) & 0xFFF) && pl->f184 == PS1_A(obj)) {
                obj->state = 1;
                pl->f184 = 0;
                pl->fBD |= 0x40;
                if (Game_stage[0] == STAGE_CARDON_RUINS || Game_stage[0] == STAGE_LAKE_RUINS) {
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
                if (Game_stage[0] == STAGE_CARDON_RUINS || Game_stage[0] == STAGE_LAKE_RUINS || PS1_GET_BYTE_PAIR_HALF(Game_stage[0], D_800C1B61[0]) /* one lhu over the stage and the area */ == STAGE_AREA(STAGE_CLOZER_RUINS, 0)) {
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

/* A lift's slide: the object's y moves by f0E a frame; in stages 0xE, 0x14 and 0x13 for a fixed count (sound 0xA,
 * phase 3), elsewhere toward the limit f2C, where it clamps, frees the player (flag 0x40 of D_800B526D) and plays sound
 * 0x179. Also in st13, st14. */
void Stg_lift_slide_to_limit(StgRec *obj) {
    s32 dist;
    s32 new_y;
    s16 step; /* s16: the signed step is loaded as lbu + sll/sra 24 only through a halfword temp */

    /* PS1-layout: the object's y (f38.y) is read and written as the unsigned halfword at +0x3A, as in func_80106408 */
    if (Game_stage[0] == STAGE_CARDON_RUINS || Game_stage[0] == STAGE_LAKE_RUINS || PS1_GET_BYTE_PAIR_HALF(Game_stage[0], D_800C1B61[0]) /* one lhu over the stage and the area */ == STAGE_AREA(STAGE_CLOZER_RUINS, 0)) {
        if (obj->f0D != 0x30) {
            /* kept as written: cast `(s8)` removed changes 23 lines (448 -> 440 B) */
            *(u16 *)((u8 *)obj + 0x3A) += (s8)obj->f0E; /* PS1-layout */
            obj->f0D--;
            return;
        }
        Fade_start_task(0xA);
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

/* A lift step: the object's y moves by f0E a frame toward the limit f2C, carrying the player (Player_work +0x43A, or
 * D_800B55EA in other stages); at the limit it frees the player (func_80042314), clears its state and plays sound 0x177.
 * PS1-layout: Player_work +0x42C / +0x43A have no named fields, and the object's y is read and written as a plain halfword
 * at +0x3A (the named f38.y lets cc1 hoist the D_800B55EA load above the store; the halfword view keeps the original's order).
 * Also in st13, st14. */
void Stg_lift_carry_player(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    u32 *p2c = &rec->f2C;
    s32 d;

    if (Game_stage[0] == STAGE_CARDON_RUINS || Game_stage[0] == STAGE_LAKE_RUINS || PS1_GET_BYTE_PAIR_HALF(Game_stage[0], D_800C1B61[0]) /* one lhu over the stage and the area */ == STAGE_AREA(STAGE_CLOZER_RUINS, 0)) {
        rec->f38.y += (s8)rec->f0E; /* (s8) needed: the step is signed; without it 35 lines differ, 676 -> 668 B */
        *(s32 *)((u8 *)pl + 0x42C) = (u32)(*(u16 *)((u8 *)pl + 0x43A) = *(u16 *)((u8 *)pl + 0x43A) + (s8)rec->f0E) << 16; /* PS1-layout */
        if (*(s16 *)((u8 *)rec + 0x3A) >= (s32)*p2c) { /* PS1-layout */
            func_80042314((u8 *)pl);
            pl->fBD &= 0xBF;
            *(s16 *)((u8 *)rec + 0x3A) = *p2c; /* PS1-layout */
            rec->f09 = 0;
            rec->state = 0;
            func_8001A050(0x177, &rec->f38);
        }
    } else if (!(rec->f05 & 0xF0)) {
        /* (s8) needed: without it 35 lines differ, 676 -> 668 B */
        *(s16 *)((u8 *)rec + 0x3A) += (s8)rec->f0E; /* PS1-layout */
        PS1_RAM_REF(s32, D_800B55DC) = (u32)(PS1_RAM_REF(u16, D_800B55EA) += (s8)rec->f0E) << 16;
        if (*(s16 *)((u8 *)rec + 0x3A) >= (s32)*p2c) { /* PS1-layout */
            func_80042314((u8 *)pl);
            rec->f09 = 0;
            PS1_RAM_REF(u8, D_800B526D) &= 0xBF;
            rec->state = 0;
            rec->f05 = (rec->f05 & 0xF0) | 1;
            func_8001A050(0x177, &rec->f38);
            if (rec->f0B == 0) {
                D_800C1CA6 = 0;
                return;
            }
            D_800C1CA8 = 0;
        }
    } else {
        if (D_800B5206[0] == 0x7FF) {
            /* (s8) needed: without it 22 lines differ, 676 -> 668 B */
            *(s16 *)((u8 *)rec + 0x3A) += (s8)rec->f0E; /* PS1-layout */
            PS1_RAM_REF(s32, D_800B55DC) = (u32)(PS1_RAM_REF(u16, D_800B55EA) += (s8)rec->f0E) << 16;
        }
        d = *(s16 *)((u8 *)rec + 0x3A) - (s32)rec->f2C; /* PS1-layout */
        if ((d < 0 ? -d : d) >= 0x460) {
            func_80042314((u8 *)pl);
            rec->f09 = 0;
            PS1_RAM_REF(u8, D_800B526D) &= 0xBF;
            rec->state = 0;
            D_800C1CAA = *(u16 *)((u8 *)rec + 0x3A); /* PS1-layout */
            rec->f05 = (rec->f05 & 0xF0) | 1;
            func_8001A050(0x177, &rec->f38);
        }
    }
}

/* Plays sound 0x179 and loads a fixed camera entry (D_800C3560..D_800C3571, D_800C356C = 1) chosen by the stage, then
 * f09++. Also in st13, st14. */
void Stg_set_camera_by_stage(StgRec *rec) {
    St0dReq *req = &Stage_request;

    D_800C356C = 1;
    func_8001A050(0x179, &rec->f38);
    if (Game_stage[0] == STAGE_CARDON_RUINS) {
        Stage_request_stage = 0xC;
        D_800C3560[0] = 0xBEC;
        D_800C3562[0] = -1;
        Stage_request_entry = 0;
        D_800C3564[0] = 0x13FD;
        D_800C356A[0] = 0;
    } else if (Game_stage[0] == STAGE_LAKE_RUINS) {
        Stage_request_stage = 0xB;
        Stage_request_entry = 2;
        D_800C3560[0] = -0x200;
        D_800C3562[0] = -0x101;
        D_800C3564[0] = -0x271;
        D_800C356A[0] = 0;
    } else if ((s8)D_800C1B8B[0] != 0) {
        Stage_request_stage = 0x13;
        Stage_request_entry = 0xC;
        D_800C3562[0] = -1;
        D_800C3564[0] = -0x1C0;
        D_800C3560[0] = 0;
        D_800C356A[0] = 0x800;
    } else {
        Stage_request_stage = 0xA;
        D_800C3560[0] = -0x1A00;
        D_800C3562[0] = -0x601;
        Stage_request_entry = 0;
        D_800C3564[0] = 0x17E0;
        D_800C356A[0] = 0;
    }
    req->b19 = 0xFF;
    req->b15 = 0;
    req->b18 = 2;
    rec->f09 = rec->f09 + 1;
}

/* When D_800C356C == 2 and Fade_timer == 0: D_800C356C += 1 and func_80042314(D_800B51B0). */
void Stg_entry_object_wait_camera_reset_player(StgRec *rec) {
    if (D_800C356C == 2 && Fade_timer == 0) {
        D_800C356C += 1;
        func_80042314(D_800B51B0);
    }
}

/* When mask 0x08000000 of D_80098A58 is clear: f0E = 4, f09 = 2, func_8001A050(0x176, &f38), func_80053A08(0,
 * 0x1B). */
void Stg_entry_object_wait_text_start_carry(StgRec *rec) {
    if (!(D_80098A58 & 0x08000000)) {
        rec->f0E = 4;
        rec->f09 = 2;
        func_8001A050(0x176, &rec->f38);
        func_80053A08(0, 0x1B);
    }
}

/* Runs the state handler of a stage record: calls the function that the table St0e_burst_object_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St0e_dispatch_burst_object(StgFx *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St0e_burst_object_handlers[obj->f08])(obj);
}

/* Init: matrix at +0x18 with diagonal 0x1000 and the rest of f1C..f34 cleared, halfwords at +0x30, +0x32, +0x34 =
 * 0, f00 |= 6, RotMatrixYXZ(SVECTOR +0x30, MATRIX +0x18), func_8002F9C4(rec, rec + 3), f08 = 1, f09 = 0, f40 =
 * 0x2C808080, then Stg_dispatch_held_burst_phase(rec). */
void Stg_burst_object_init(StgRec *r) {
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
    Stg_dispatch_held_burst_phase(r);
}

/* Runs the state handler of a stage record: calls the function that the table St0e_held_burst_phases holds at the record's byte f09 (offset 0x09), with the record as its argument. */
void Stg_dispatch_held_burst_phase(StgRec *obj) {
    PS1_FN(StgFn, St0e_held_burst_phases[obj->f09])(obj);
}

/* Hands the record `rec` back to the 0x50-byte actor pool at Pool_classE0_records: one call of Pool_defer_classE0_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St0e_defer_classE0_free_AD84(StgRec *rec) {
    Pool_defer_classE0_free((u8 *)rec);
}

/* When D_800B5226 != 0 and D_800B5270 equals the record's address: f09 = 1, f03 = 2, func_8001A050(0x113, &f38),
 * func_8002F9C4(rec, &f03), f0D = 0x1E. Always func_80051B68(rec, 5, -1, 0). */
void Stg_burst_object_wait_hold(StgRec *rec) {
    if (D_800B5226 != 0) {
        if (D_800B5270 == PS1_A(rec)) {
            rec->f09 = 1;
            rec->f03 = 2;
            func_8001A050(0x113, &rec->f38);
            func_8002F9C4((u8 *)rec, &rec->f03);
            rec->f0D = 0x1E;
        }
    }
    func_80051B68((u8 *)rec, 5, -1, 0);
}

/* After the f0D delay, 16 radial bursts (Stg_fx_spawn_radial_burst) on a square around a point 0x301 above the
 * object, Contact_clear_carry_links, scene flag 0x60C when f05 is set; then f08 = 2 and sound 0x114. st13 St13_call_stale_tail_at_square_offsets and st14
 * func_80102F6C share the body but call an overlay-local stale tail (func_8010D9F8) in place of the burst. */
void Stg_spawn_burst_square_and_finish(StgRec *rec) {
    StgPos p;

    if (rec->f0D != 0) {
        rec->f0D--;
        func_80051B68((u8 *)rec, 5, -1, 0);
        return;
    }
    p = rec->f38;
    p.y -= 0x301;
    p.x -= 0x3E;
    p.z -= 0x3E;
    Stg_fx_spawn_radial_burst(0, 4, 1, &p);
    p.x -= 0x3E;
    p.z -= 0x3E;
    Stg_fx_spawn_radial_burst(0, 5, 1, &p);
    p.x -= 0x3E;
    Stg_fx_spawn_radial_burst(0, 6, 1, &p);
    p.x -= 0x3E;
    Stg_fx_spawn_radial_burst(0, 6, 1, &p);

    p.x = rec->f38.x;
    p.z = rec->f38.z;
    p.x += 0x3E;
    p.z += 0x3E;
    Stg_fx_spawn_radial_burst(0, 6, 1, &p);
    p.x += 0x3E;
    p.z += 0x3E;
    Stg_fx_spawn_radial_burst(0, 5, 1, &p);
    p.x += 0x3E;
    Stg_fx_spawn_radial_burst(0, 4, 1, &p);
    p.x += 0x3E;
    Stg_fx_spawn_radial_burst(0, 6, 1, &p);

    p.x = rec->f38.x;
    p.z = rec->f38.z;
    p.x -= 0x3E;
    p.z += 0x3E;
    Stg_fx_spawn_radial_burst(0, 5, 1, &p);
    p.x -= 0x3E;
    p.z += 0x3E;
    Stg_fx_spawn_radial_burst(0, 6, 1, &p);
    p.x -= 0x3E;
    Stg_fx_spawn_radial_burst(0, 6, 1, &p);
    p.x -= 0x3E;
    Stg_fx_spawn_radial_burst(0, 4, 1, &p);

    p.x = rec->f38.x;
    p.z = rec->f38.z;
    p.x += 0x3E;
    p.z -= 0x3E;
    Stg_fx_spawn_radial_burst(0, 6, 1, &p);
    p.x += 0x3E;
    p.z -= 0x3E;
    Stg_fx_spawn_radial_burst(0, 4, 1, &p);
    p.x += 0x3E;
    Stg_fx_spawn_radial_burst(0, 5, 1, &p);
    p.x += 0x3E;
    Stg_fx_spawn_radial_burst(0, 4, 1, &p);

    Contact_clear_carry_links((s32)PS1_A(rec));
    if (rec->f05 != 0) {
        func_8001DA8C(0x60CU);
    }
    rec->f08 = 2;
    func_8001A050(0x114, &rec->f38);
}

/* Runs the state handler of a stage record: calls the function that the table St0e_burst_object_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St0e_dispatch_burst_object_b(StgFx *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St0e_burst_object_handlers[obj->f08])(obj);
}

/* Subtype 3 of St0e_object_subtype_handlers, the table Stg_dispatch_subtype calls by an object's subtype byte f3 (0-2 the entry and
 * burst dispatchers, 4 Stg_player_contact_frame_update, 6-7 the hit switch and switch gate): an empty step, so a
 * subtype-3 object does nothing. The same slot and body as st13's copy. */
void Stg_step_subtype_3_idle(StgFx *unused) {}

/* Calls St0e_player_contact_states[f08](rec) as a StgFn, then RotMatrixYXZ(SVECTOR at +0x30, MATRIX at +0x18) and ScaleMatrix with
 * a vector of three 0x1000. */
void Stg_player_contact_frame_update(StgFx *h) {
    StgRec *rec = (StgRec *)h;
    s32 scale[3];
    u8 *m;

    PS1_FN(StgFn, St0e_player_contact_states[rec->f08])(rec);
    m = (u8 *)rec + 0x18; /* PS1-layout: the sub-record at +0x18 */
    RotMatrixYXZ((SVECTOR *)((u8 *)rec + 0x30), (MATRIX *)m); /* PS1-layout: an SVECTOR over f30 and f34 */
    scale[0] = 0x1000;
    scale[1] = 0x1000;
    scale[2] = 0x1000;
    ScaleMatrix((MATRIX *)m, (VECTOR *)scale);
}

/* Initialises a record: clears the halfwords at +0x30..+0x34, sets bits 1-2 of f00, calls func_8002F9C4 with &f03, sets f08 = 1,
 * f40 = 0x2C808080, f0D = 0x28, f09 = 0, f0E = 0x78, then calls Stage_idx_swap_node(Map_tile_in_stage_rect(2, pos), key) with a fixed map coordinate and
 * HED key chosen by f0C (0: key 0x61302, otherwise 0x61402). */
void Stg_init_and_set_tile_node(StgRec *rec) {
    s16 tile_pos[3];

    *(s16 *)((u8 *)rec + 0x30) = 0; /* PS1-layout */
    *(s16 *)((u8 *)rec + 0x32) = 0; /* PS1-layout */
    *(s16 *)((u8 *)rec + 0x34) = 0; /* PS1-layout */
    rec->f00 |= 6;
    func_8002F9C4((u8 *)rec, &rec->f03);
    rec->f08 = 1;
    rec->f40 = 0x2C808080;
    rec->f0D = 0x28;
    rec->f09 = 0;
    rec->f0E = 0x78;
    if (rec->f0C == 0) {
        tile_pos[0] = -0x900;
        tile_pos[1] = -0x12B;
        tile_pos[2] = -0x2300;
        Stage_idx_swap_node(Map_tile_in_stage_rect(2, tile_pos), 0x61302);
    } else {
        tile_pos[0] = -0x1700;
        tile_pos[1] = -0x2AB;
        tile_pos[2] = -0x2300;
        Stage_idx_swap_node(Map_tile_in_stage_rect(2, tile_pos), 0x61402);
    }
}

/* Slot 1 of the contact object's state table (run by f08): runs the sub-state by f09, starting with Stg_player_contact (0), which sets f09 to 1 on a hit.
 * Runs the state handler of a stage record: calls the function that the table St0e_player_contact_phases holds at the record's byte f09 (offset 0x09), with the record as its argument. */
void Stg_player_contact_state_run(StgRec *obj) {
    PS1_FN(StgFn, St0e_player_contact_phases[obj->f09])(obj);
}

/* Stg_player_contact: contact test of a stage object (obj) with the player, a mode handler reached through the overlay's handler table. When the object's
 * position (+0x38) is within 0x384 of Player_work +0x14 (func_800302E4), the position in 16.16 is tested with Bearing_in_opposed_windows_vec (arguments: the position,
 * the halfword +0x32 plus 0x400, 0x100, Player_work +0x1C, D_800B5206 and 0x800); on a hit the byte f09 becomes 1, an effect is started with Stage_idx_swap_node(Map_tile_in_stage_rect(2, offset), key) at a side offset chosen by
 * f0C (0: key 0x60302, otherwise 0x60402) and the sound 0x175 plays at the object's position. */
void Stg_player_contact(StgRec *obj) {
    s32 obj_pos16[3];
    s16 fx_offset[3];
    PL_WORK *player = (PL_WORK *)D_800B51B0; /* kept across the calls */

    if (func_800302E4((u8 *)&player->pos, (u8 *)obj + 0x38) < 0x384) { /* PS1-layout: the position at +0x38 */
        obj_pos16[0] = (s32)obj->f38.x * 0x10000;
        obj_pos16[1] = (s32)obj->f38.y * 0x10000;
        obj_pos16[2] = (s32)obj->f38.z * 0x10000;
        if (Bearing_in_opposed_windows_vec((VECTOR *)obj_pos16, *(s16 *)((u8 *)obj + 0x32) + 0x400, 0x100, (VECTOR *)&player->fix, D_800B5206[0], 0x800) != 0) { /* PS1-layout: halfword at +0x32 */
            obj->f09 = 1;
            if (obj->f0C == 0) {
                fx_offset[0] = -0x900;
                fx_offset[1] = -0x12B;
                fx_offset[2] = -0x2300;
                Stage_idx_swap_node(Map_tile_in_stage_rect(2, fx_offset), 0x60302);
            } else {
                fx_offset[0] = -0x1700;
                fx_offset[1] = -0x2AB;
                fx_offset[2] = -0x2300;
                Stage_idx_swap_node(Map_tile_in_stage_rect(2, fx_offset), 0x60402);
            }
            func_8001A050(0x175, &obj->f38);
        }
    }
}

/* f09 state 1 of the contact object's sub-state table (St0e_player_contact_phases[1]), after Stg_player_contact sets f09 = 1 on a hit:
 * each tick turns the Z angle f34 (the SVECTOR at f30 that the frame update turns into its matrix) by -0x50, kept
 * in 0..0xFFF; once it is 0xC00 or less (a quarter turn from 0) clamps it to 0xC00 and f09 = 2, the empty state. */
void Stg_player_contact_tip_over(StgRec *rec) {
    s32 val;

    val = (*(u16 *)&rec->f34 - 0x50) & 0xFFF;
    *(u16 *)&rec->f34 = val;
    if (val < 0xC01) {
        *(u16 *)&rec->f34 = 0xC00U;
        rec->f09 = 2;
    }
}

/* f09 state 2 of the contact object's sub-state table St0e_player_contact_phases (Stg_player_contact_state_run calls it by f09):
 * Stg_player_contact_tip_over moves to it once the Z angle reaches 0xC00. Empty, so the tipped object stays as it is.
 * The same slot and body as st13's copy. */
void Stg_player_contact_idle_after_tip_over(StgRec *unused) {}

/* State 2 of the player-contact object's table (slot 1 Stg_player_contact_state_run): the release.
 * Hands the record `rec` back to the 0x50-byte actor pool at Pool_classE0_records: one call of Pool_defer_classE0_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void Stg_player_contact_release(StgRec *rec) {
    Pool_defer_classE0_free((u8 *)rec);
}

/* Subtype 5 of St0e_object_subtype_handlers (Stg_dispatch_subtype, by f3), between Stg_player_contact_frame_update and
 * Stg_hit_switch_frame_update: an empty step. The same slot and body as st13's copy. */
void Stg_step_subtype_5_idle(StgFx *unused) {}

extern u32 St0e_hit_switch_states[];
typedef void StgFnU8(u8 *);

/* Calls St0e_hit_switch_states[f08](rec) as a StgFnU8, RotMatrixYXZ with a zero SVECTOR on the matrix at +0x18, then
 * ScaleMatrix with the vector (0x1000, f2C, 0x1000). */
void Stg_hit_switch_frame_update(StgFx *fx) {
    SVECTOR ang;
    VECTOR sc;
    MATRIX *mtx;

    mtx = (MATRIX *)((u8 *)fx + 0x18); /* PS1-layout */
    PS1_FN(StgFnU8, St0e_hit_switch_states[fx->f08])((u8 *)fx);
    ang.vx = 0;
    ang.vy = 0;
    ang.vz = 0;
    RotMatrixYXZ(&ang, mtx);
    sc.vx = 0x1000;
    sc.vy = fx->f2C;
    sc.vz = 0x1000;
    ScaleMatrix(mtx, &sc);
}

/* Init: matrix words at +0x18 (diagonal 0x1000; f1C, f24, f2C, f30, f34 cleared), f00 |= 6, func_8002F9C4(rec,
 * &f03), f08 = 1, f09 = 0, state = 0, f40 = 0x2C808080 and finally f2C = 0x1000. */
void Stg_hit_switch_init(u8 *obj) {
    StgRec *r = (StgRec *)obj;
    STG_SET_HALF_PAIR(r->pos.z, r->pos.w, 0x1000, 0);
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

extern u32 St0e_hit_switch_phases[];

/* Per-frame handler of an st0e stage object (installed through the object table; caller not visible in C): when the hit word over f48/f4A is nonzero, sets f09 to 1;
 * then calls func_800341BC (an area test whose purpose is unclear) at the position f38 moved by y -0x28 and z -0x80, runs the sub-handler St0e_hit_switch_phases[f09], and clears the hit word.
 * Argument: the object record (as u8 * for the table). No return value. */
void Stg_hit_switch_step(u8 *obj) {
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
    PS1_FN(StgFn, St0e_hit_switch_phases[rec->f09])(rec);
    *hit = 0;
}

/* Hands the record `rec` back to the 0x50-byte actor pool at Pool_classE0_records: one call of Pool_defer_classE0_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St0e_defer_classE0_free_B6A8(u8 *rec) {
    Pool_defer_classE0_free(rec);
}

/* f09 state 0 of the hit switch's sub-state table St0e_hit_switch_phases, which Stg_hit_switch_step runs each frame: the
 * switch before a hit. Empty; Stg_hit_switch_step itself sets f09 = 1 (Stg_hit_switch_press) when the hit word is
 * nonzero. The same slot and body as st13's copy. */
void Stg_hit_switch_idle_unpressed(StgRec *unused) {}

/* Set the scene flag selected by f05, playing sound 0x11E if it was clear.
 * Collapse the vertical scale and start the f09/f0B transition. */
/* The hit switch's press state: f09 slot 1 of St0e_hit_switch_phases; f09 = 2 hands over to Stg_hit_switch_hold_release at once,
 * which counts f0B down on the later dispatches (m7-stgapply53 r1; same code as the st13 and st14 copies). */
/* Equivalence test (kept): src/pc/functest/st0e_Stg_hit_switch_press.c (the three flags, the sound only on a clear flag, the call order, the final stores). */
/* FAKEMATCH(D7): the &rec->f2C pointer formed at entry is held across up to three calls (Sce_flag_test, func_8001A050, func_8001DA8C) to its one store (D7, refused 2026-11-02; R2 scope: exactly one call, 2026-11-11 11:25) */
void Stg_hit_switch_press(StgRec *rec) {
    u32 *scale_word = &rec->f2C; /* D7 R2 (2026-11-11): real u32 member; addiu s1, s0, 0x2C at 0x8010B6F0 precedes Sce_flag_test. */
    u32 variant = rec->f05;

    if (variant == 0) {
        if (Sce_flag_test(0x605) == 0) {
            func_8001A050(0x11E, &rec->f38);
        }
        func_8001DA8C(0x605);
    } else if (variant == 1) {
        if (Sce_flag_test(0x606) == 0) {
            func_8001A050(0x11E, &rec->f38);
        }
        func_8001DA8C(0x606);
    } else if (variant == 2) {
        if (Sce_flag_test(0x604) == 0) {
            func_8001A050(0x11E, &rec->f38);
        }
        func_8001DA8C(0x604);
    }
    *scale_word = 0x10;
    rec->f09 = 2;
    rec->f0B = 0x80;
}

/* When f0B != 0: f0B-- and return. Otherwise f2C = 0x1000, f09 = 0, then Sce_flag_clear with 0x605, 0x606 or 0x604
 * for f05 = 0, 1 or 2. */
void Stg_hit_switch_hold_release(StgRec *r) {
    u32 t;

    if (r->f0B != 0) {
        r->f0B--;
        return;
    }
    t = r->f05;
    r->f2C = 0x1000;
    r->f09 = 0;
    if (t == 0) {
        Sce_flag_clear(0x605);
    } else if (t == 1) {
        Sce_flag_clear(0x606);
    } else if (t == 2) {
        Sce_flag_clear(0x604);
    }
}

extern u32 St0e_switch_gate_states[];

/* Calls St0e_switch_gate_states[f08](rec) as a StgFn, RotMatrixYXZ with SVECTOR (0, 0x400, 0) on the matrix at +0x18, then
 * ScaleMatrix with the vector (0x1000, f2C, 0x1000). */
void Stg_switch_gate_frame_update(StgFx *fx) {
    SVECTOR rot;
    VECTOR scale;
    MATRIX *m;

    m = (MATRIX *)((u8 *)fx + 0x18); /* PS1-layout: the matrix over f18..f34 */
    PS1_FN(StgFn, St0e_switch_gate_states[fx->f08])((StgRec *)fx);
    rot.vx = 0;
    rot.vy = 0x400;
    rot.vz = 0;
    RotMatrixYXZ(&rot, m);
    scale.vx = 0x1000;
    scale.vy = fx->f2C;
    scale.vz = 0x1000;
    ScaleMatrix(m, &scale);
}

u8 *Model_table_entry(u32, u32);

/* Initialise the first-mode object and create its child at the stage-specific position.
 * Set the matrix, flags and state, retain the child address at f48/f4A, then run the state step.
 * The child kind is unknown. */
/* Retained under the D7 refusal. */
/* FAKEMATCH(D7): early member address held across a call (D7 refusal, 2026-10-26 / 2026-11-02). */
void Stg_obj_init_child(StgRec *obj) {
    u32 *scale_word = &obj->f2C; /* D7: early address of a real u32 member; addiu s2, s0, 0x2C at 0x8010B8F4 precedes func_8002F9C4. */
    StgRec *child;

    STG_SET_HALF_PAIR(obj->pos.z, obj->pos.w, 0x1000, 0);
    obj->f1C = 0;
    obj->f20 = 0x1000;
    obj->f24 = 0;
    obj->f28 = 0x1000;
    obj->f2C = 0;
    obj->f30 = 0;
    obj->f34 = 0;
    obj->f00 |= 6;
    if (Game_stage[0] == STAGE_CARDON_RUINS) {
        func_8002F9C4((u8 *)obj, &obj->f03);
    } else {
        func_8002F9C4((u8 *)obj, &obj->f0C);
    }
    obj->f40 = 0x2E808080;
    obj->f08 = 1;
    obj->f09 = 0;
    obj->state = 0;
    *scale_word = 0x1000;
    child = (StgRec *)Pool_take_classE0_object();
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
        if (Game_stage[0] == STAGE_CARDON_RUINS) {
            child->f38.x = 0x4FE;
            child->f38.y = -0x256;
            child->f38.z = 0xB00;
        } else {
            child->f38.x = -0x100;
            child->f38.y = -0xDC;
            child->f38.z = 0x300;
        }
        STG_SET_HALF_PAIR_WORD(obj->vel_z, obj->f4A, PS1_A(child));
    }
    Stg_scene_flag_wait_and_shrink(obj);
}

/* Test the lowered object position and advance the scene-flag transition.
 * Stop the message display when activated, play sound 0x17A once, and shrink the vertical scale.
 * On completion advance both objects; cancellation clears the player bit and scene flag. */
/* FAKEMATCH(D7): early address retained across calls, refused 2026-10-26. */
void Stg_scene_flag_wait_and_shrink(StgRec *rec) {
    StgPos marker_pos;
    u32 scene_flag;
    PL_WORK *player = (PL_WORK *)D_800B51B0;
    u32 *scale_word = &rec->f2C; /* D7 R2 (2026-11-11): real u32 member; addiu s4, s0, 0x2C at 0x8010BA6C precedes Sce_flag_test. */

    marker_pos = rec->f38;
    marker_pos.y -= 0x96;
    func_800341BC((u8 *)&marker_pos, 0x96, 0, 0x8000, rec->f01, (u8 *)rec + 0x30 /* PS1-layout */, 0x04000001, 0, 0x80);
    if (rec->state == 0) {
        scene_flag = 0x605;
        if (Game_stage[0] == STAGE_CARDON_RUINS) {
            scene_flag = 0x608;
        }
        if (Sce_flag_test(scene_flag) != 0) {
            Moji_work_stop_all();
            func_80053A08(0, 9);
            rec->state = 1;
            PS1_RAM_REF(u8, D_800B526D) |= 0x40;
        }
    }
    scene_flag = 0x608;
    if (Game_stage[0] == STAGE_CARDON_RUINS) {
        scene_flag = 0x60B;
    }
    if (rec->state == 1 && (s32)D_80098A58 >= 0) {
        if (Sce_flag_test(scene_flag) != 0) {
            if ((u8)D_80098A58 == 0) { /* NEEDED: low-byte test; removing (u8) changes 1 line. */
                if (rec->f0B == 0) {
                    func_8001A050(0x17A, &rec->f38);
                    rec->f0B++;
                }
                if (*scale_word != 0) {
                    *scale_word -= 0x40;
                    return;
                }
                rec->f08 = 2;
                player->fBD &= 0xBF;
                if (Game_stage[0] == STAGE_CARDON_RUINS) {
                    func_8001DA8C(0x1E);
                } else {
                    func_8001DA8C(0x27);
                }
                PS1_P_LOW(StgRec, ((StgChildLinkRec *)rec)->child)->f08 = 2; /* no null test in the asm: a zero link (Pool_take_classE0_object full) stores to low RAM +8 */
                Fade_start_task(8);
                return;
            }
            player->fBD &= 0xBF;
            rec->state = 0;
            if (Game_stage[0] == STAGE_CARDON_RUINS) {
                Sce_flag_clear(0x608);
            } else if (Game_stage[0] == STAGE_LAKE_RUINS) {
                Sce_flag_clear(0x605);
            }
        } else {
            player->fBD &= 0xBF;
            rec->state = 0;
            if (Game_stage[0] == STAGE_CARDON_RUINS) {
                Sce_flag_clear(0x608);
            } else if (Game_stage[0] == STAGE_LAKE_RUINS) {
                Sce_flag_clear(0x605);
            }
        }
    }
}

/* State 2 of the child object's table (slot 0 Stg_obj_init_child): the release.
 * Hands the record `rec` back to the 0x50-byte actor pool at Pool_classE0_records: one call of Pool_defer_classE0_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void Stg_obj_child_release(StgRec *rec) {
    Pool_defer_classE0_free((u8 *)rec);
}

/* Calls St0e_model_effect_subtype_handlers[f3](fx) as a StgFxFn. */
void Stg_dispatch_subtype_b(ObjHdr *h) {
    StgFx *fx = (StgFx *)h;
    PS1_FN(StgFxFn, St0e_model_effect_subtype_handlers[fx->f3])(fx);
}

/* Runs the state handler of a stage record: calls the function that the table St0e_eighth_scale_actor_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St0e_dispatch_eighth_scale_actor(StgFx *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St0e_eighth_scale_actor_handlers[obj->f08])(obj);
}

void St0e_step_eighth_scale_actor(StgRec *arg0);

/* Init: matrix at +0x18 with diagonal 0x1000, halfwords at +0x2C, +0x2E, +0x30 = 0, f00 |= 6, func_8002F9C4(rec,
 * NULL), f08 = 1, f09 = 0, state = 0, f0B = 0, f40 = 0x2C808080; the halfword at +0x34 = 0x605, 0x606 or 0x604 for
 * f05 = 0, 1 or otherwise; then St0e_step_eighth_scale_actor(rec). */
void St0e_init_eighth_scale_actor(StgRec *rec) {
    u32 kind;

    /* matching form: the matrix at 0x18 is set through words, as in the sibling initialisers */
    STG_SET_HALF_PAIR(rec->pos.z, rec->pos.w, 0x1000, 0);
    rec->f1C = 0;
    rec->f20 = 0x1000;
    rec->f24 = 0;
    rec->f28 = 0x1000;
    rec->f2C = 0;
    rec->f30 = 0;
    rec->f34 = 0;
    /* matching form: the halfword clears repeat part of the word clears above */
    *(s16 *)((u8 *)rec + 0x2C) = 0; /* PS1-layout */
    *(s16 *)((u8 *)rec + 0x2E) = 0; /* PS1-layout */
    *(s16 *)((u8 *)rec + 0x30) = 0; /* PS1-layout */
    rec->f00 |= 6;
    func_8002F9C4((u8 *)rec, NULL);
    kind = rec->f05;
    rec->f08 = 1;
    rec->f09 = 0;
    rec->state = 0;
    rec->f0B = 0;
    rec->f40 = 0x2C808080;
    /* matching form: the halfword at +0x34 is stored in each arm; the original's single store merges them */
    if (kind == 0) {
        *(s16 *)((u8 *)rec + 0x34) = 0x605; /* PS1-layout */
    } else if (kind == 1) {
        *(s16 *)((u8 *)rec + 0x34) = 0x606; /* PS1-layout */
    } else {
        *(s16 *)((u8 *)rec + 0x34) = 0x604; /* PS1-layout */
    }
    St0e_step_eighth_scale_actor(rec);
}

/* Calls St0e_eighth_scale_actor_mode_handlers[f09](rec) as a StgFn, RotMatrixYXZ(SVECTOR at +0x2C, MATRIX at +0x18), then ScaleMatrix with a
 * vector of three 0x200. */
void St0e_step_eighth_scale_actor(StgRec *rec) {
    s32 scale[3];
    u8 *m;

    PS1_FN(StgFn, St0e_eighth_scale_actor_mode_handlers[rec->f09])(rec);
    m = (u8 *)rec + 0x18; /* PS1-layout: the sub-record at +0x18 */
    RotMatrixYXZ((SVECTOR *)((u8 *)rec + 0x2C), (MATRIX *)m); /* PS1-layout: an SVECTOR over f2C and f30 */
    scale[0] = 0x200;
    scale[1] = 0x200;
    scale[2] = 0x200;
    ScaleMatrix((MATRIX *)m, (VECTOR *)scale);
}

/* Pool_defer_classE0_free(rec). */
void St0e_defer_classE0_free_BE04(StgRec *h) {
    u8 *p = (u8 *)h;
    Pool_defer_classE0_free(p);
}

/* When Sce_flag_test(halfword at +0x34) == 0: if state != 0, then when f0B == 0 f40 = 0x2C808080, state = 0, f0B =
 * 0x80, else f0B--; if state == 0, then when f0B == 0 f40 = a colour chosen by f05, state = 1, f0B = 2, else
 * f0B--. When the flag is set: f09 = 1 and f40 = the same colour by f05. */
void Stg_step_cardon_flagged_colour_pulse(StgRec *rec) {
    if (Sce_flag_test(*(u16 *)((u8 *)rec + 0x34) /* PS1-layout */) == 0) {
        if (rec->state != 0) {
            if (rec->f0B == 0) {
                rec->f40 = 0x2C808080;
                rec->state = 0;
                rec->f0B = 0x80;
            } else {
                rec->f0B = rec->f0B - 1;
            }
        } else if (rec->f0B == 0) {
            /* matching form: f05 is re-read in each test (the original reloads it); caching it in a local changes 17 lines */
            if (rec->f05 == 0) {
                rec->f40 = 0x2C108010;
            } else if (rec->f05 == 1) {
                rec->f40 = 0x2C108080;
            } else {
                rec->f40 = 0x2C101080;
            }
            rec->state = 1;
            rec->f0B = 2;
        } else {
            rec->f0B = rec->f0B - 1;
        }
    } else {
        rec->f09 = 1;
        if (rec->f05 == 0) {
            rec->f40 = 0x2C108010;
        } else if (rec->f05 == 1) {
            rec->f40 = 0x2C108080;
        } else {
            rec->f40 = 0x2C101080;
        }
    }
}

/* When Sce_flag_test(halfword at +0x34) == 0: f09 = 0, state = 0, f0B = 0. */
void St0e_reset_when_flag_clear(StgRec *rec) {
    if (Sce_flag_test(*(u16 *)&rec->f34) == 0) {
        rec->f09 = 0;
        rec->state = 0;
        rec->f0B = 0;
    }
}

/* Dispatch the flagged model effect's init, frame step or release by state byte f08. */
void St0e_dispatch_flagged_model_effect_state(StgFx *h) {
    StgRec *rec = (StgRec *)h;
    PS1_FN(StgFn, St0e_flagged_model_effect_states[rec->f08])(rec);
}
extern s32 St0e_flagged_model_node_key;
extern StgPos St0e_flagged_model_saved_colours[4][16];

void Model_table_entry_set(u32 model, u32 idx, u8 *colour);
extern u16 St0e_flagged_model_saved_vertex_y[][25];

/* Initialize the flagged model effect and its tile state.
 * Restore cached colours when flag 0x62D is set, then cache colours and vertices.
 * Select the state by model variant and prepare the effect texture. */
/* Partial record for the flagged effect. Map_cell_tile walks the halfword
 * array of the point at +0x38. The rest of the prefix is the stage record. */
typedef struct {
    STG_REC_HEAD_PREFIX
    u8 f0F;
    STG_REC_010_B
    STG_REC_02C_GENERIC
    StgPosArr f38;
    u32 f40;
    s16 f44, f46;
} St0eFlaggedModelEffect;
PS1_LAYOUT(St0eFlaggedModelEffect, 0x48);
#ifndef VERSION_PC
STATIC_ASSERT(STG_OFF(St0eFlaggedModelEffect, pos) == 0x14, st0e_effect_pos);
STATIC_ASSERT(STG_OFF(St0eFlaggedModelEffect, f0C) == 0x0C, st0e_effect_node);
STATIC_ASSERT(STG_OFF(St0eFlaggedModelEffect, f38) == 0x38, st0e_effect_point);
STATIC_ASSERT(STG_OFF(St0eFlaggedModelEffect, f44) == 0x44, st0e_effect_tile);
#endif

/* Model_table_entry returns the start of a 12-byte entry with its colour first. */
typedef struct {
    StgPos colour;
    u32 tail;
} St0eModelTableEntry;
PS1_LAYOUT(St0eModelTableEntry, 12);

/* The PC uses the declared fields and evaluates the IDX load once. */
/* FAKEMATCH(ps1-split, edited body): registered word operations at +0x14, +0x44 and +0x0C (2026-11-19). */
void Stg_init_flagged_model_effect(StgRec *rec) {
    St0eFlaggedModelEffect *effect = (St0eFlaggedModelEffect *)rec;
    StgPos col; /* The original passes a stack copy of the table colour. */
    u32 i;
    StgPos *vtx;
    u32 block;
    u32 node;

    effect->f30 = 0x400;
    effect->f34 = 0;
    effect->f00 |= 6;
    func_8002F9C4((u8 *)rec, &effect->f03);
    effect->f40 = 0x02808080;
    if (Sce_flag_test(0x62D) != 0) {
        for (i = 0; i < 0x10; i++) {
            col = St0e_flagged_model_saved_colours[effect->f03][i];
            Model_table_entry_set(PS1_GET_HALF_PAIR_WORD(effect->pos.x, effect->pos.y), i | 0x10000, (u8 *)&col);
        }
    }
    if (effect->f03 == 3) {
        func_8001DA8C(0x62D);
    }
    for (i = 0; i < 0x10; i++) {
        St0e_flagged_model_saved_colours[effect->f03][i] = ((St0eModelTableEntry *)Model_table_entry(
            PS1_GET_HALF_PAIR_WORD(effect->pos.x, effect->pos.y), i | 0x10000))->colour;
    }
    block = *PS1_P(u32, PS1_GET_HALF_PAIR_WORD(effect->pos.x, effect->pos.y) + 0x70); /* PS1-layout: first model table address */
    vtx = PS1_P(StgPos, *PS1_P(u32, block + 0x24)); /* PS1-layout: vertex stream address in the block */
    for (i = 0; i < 0x19; i++) {
        St0e_flagged_model_saved_vertex_y[effect->f03][i] = vtx->y;
        vtx++;
    }
    effect->state = (effect->f03 - 1) * 0x10;
    PS1_SET_HALF_PAIR_WORD(effect->f44, effect->f46, Map_cell_tile(effect->f38.values));
    node = ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[(s32)PS1_GET_HALF_PAIR_WORD(effect->f44, effect->f46)].node;
    PS1_SET_BYTE_QUAD_WORD(effect->f0C, effect->f0D, effect->f0E, effect->f0F, node);
    effect->f2C = func_8003AC24(St0e_flagged_model_node_key);
    effect->f08 = 1;
    effect->f09 = 0;
    effect->f0B = 0;
}
extern u8 St0e_flagged_model_colour_base_bytes[3][16][8];
extern StgPos St0e_flagged_model_entry_templates[16];

/* Per frame by f03 (1, 2, else) tests Sce_flag_test of 0x604, 0x606 or 0x605 to set done. When not done: f0B++, at
 * 0x18 func_8001A050(0x11D, 0x11B or 0x11A, &f38) and f0B = 0; when done f0B = 0. Not done: f40 = 0x02808080,
 * state += 2 wrapping to 0 at 0x40, rewrites the model's 0x10 colour entries and 0x19 vertex halfwords (with
 * rand()). Done: f40 = 0x02000000, and for f03 == 2 with all three flags set and f34 == 0 sets f34 = 1 and calls
 * Stage_idx_swap_node. At the end RotMatrixYXZ with y = 0x800 when the player's pos.x >= -0x211F, else 0. */
/* Play the kind's sound and animate its model colours and vertices until its scene flag is set.
 * Update the shared tile after all three flags are set and turn the effect toward the player's side. */
void Stg_step_flagged_model_effect(StgRec *record) {
    SVECTOR rotation;
    union {
        StgPos p;
        u8 b[8];
    } entry; /* eight bytes handed to Model_table_entry_set, written one byte at a time */
    s16 effect_done; /* matching form: a narrow flag keeps the test on the register that holds it (a s32 drops the original's extra move) */
    u32 index;
    PL_WORK *player = (PL_WORK *)D_800B51B0;
    s32 kind;
    s32 colour_phase;
    u8 *model;
    u16 *vertex;

    if (record->f03 == 1) {
        if (Sce_flag_test(0x604) != 0) {
            effect_done = 1;
            record->f0B = 0;
        } else {
            record->f0B++;
            effect_done = 0;
            if (record->f0B == 0x18) {
                func_8001A050(0x11D, &record->f38);
                record->f0B = 0;
            }
        }
    } else if (record->f03 == 2) { /* the three arms repeat the same flag test and timer step, one per arm as in the original */
        if ((Sce_flag_test(0x604) == 0 || Sce_flag_test(0x605) == 0 || Sce_flag_test(0x606) == 0) && record->f34 != 0) {
            rotation.vx = -0x2100;
            rotation.vy = -0xC81;
            rotation.vz = 0x1500;
            Stage_idx_swap_node(Map_tile_in_stage_rect(0, (s16 *)&rotation), 0x71202);
            record->f34 = 0;
        }
        if (Sce_flag_test(0x606) != 0) {
            effect_done = 1;
            record->f0B = 0;
        } else {
            record->f0B++;
            effect_done = 0;
            if (record->f0B == 0x18) {
                func_8001A050(0x11B, &record->f38);
                record->f0B = 0;
            }
        }
    } else {
        if (Sce_flag_test(0x605) != 0) {
            effect_done = 1;
            record->f0B = 0;
        } else {
            record->f0B++;
            effect_done = 0;
            if (record->f0B == 0x18) {
                func_8001A050(0x11A, &record->f38);
                record->f0B = 0;
            }
        }
    }
    if (effect_done == 0) {
        record->f40 = 0x02808080;
        record->state = record->state + 2;
        if (record->state >= 0x40) {
            record->state = 0;
        }
        colour_phase = record->state;
        for (index = 0; index < 0x10; index++) {
            entry.p = St0e_flagged_model_entry_templates[index]; /* matching form: the whole 8-byte copy, every byte of it overwritten below */
            entry.b[0] = St0e_flagged_model_colour_base_bytes[record->f03 - 1][index][0] + colour_phase;
            entry.b[2] = St0e_flagged_model_colour_base_bytes[record->f03 - 1][index][2] + colour_phase;
            entry.b[4] = St0e_flagged_model_colour_base_bytes[record->f03 - 1][index][4] + colour_phase;
            entry.b[6] = St0e_flagged_model_colour_base_bytes[record->f03 - 1][index][6] + colour_phase;
            entry.b[1] = St0e_flagged_model_colour_base_bytes[record->f03 - 1][index][1] - (record->f03 - 1) * 0x10;
            entry.b[3] = St0e_flagged_model_colour_base_bytes[record->f03 - 1][index][3] - (record->f03 - 1) * 0x10;
            entry.b[5] = St0e_flagged_model_colour_base_bytes[record->f03 - 1][index][5] - (record->f03 - 1) * 0x10;
            entry.b[7] = St0e_flagged_model_colour_base_bytes[record->f03 - 1][index][7] - (record->f03 - 1) * 0x10;
            /* the model word is read again here and below: cached in a local, 84 differing lines, size 1236 -> 1264 B (formlint) */
            Model_table_entry_set(*(u32 *)&record->pos, index | 0x10000, entry.b);
        }
        model = PS1_P(u8, *(u32 *)&record->pos);
        model = PS1_P(u8, *(u32 *)(model + 0x70) /* PS1-layout */);
        vertex = PS1_P(u16, *(u32 *)(model + 0x24) /* PS1-layout */);
        for (index = 0; index < 0x19; index++) {
            vertex[1] = St0e_flagged_model_saved_vertex_y[record->f03][index] - ((rand() & 7) - 4);
            vertex += 4;
        }
    } else {
        kind = record->f03; /* matching form: the type is kept in a register and compared again after the calls */
        record->f40 = 0x02000000;
        if (kind == 2 && Sce_flag_test(0x604) != 0 && Sce_flag_test(0x605) != 0 && Sce_flag_test(0x606) != 0 && record->f03 == kind && record->f34 == 0) {
            record->f34 = 1;
            rotation.vx = -0x2100;
            rotation.vy = -0xC81;
            rotation.vz = 0x1500;
            Stage_idx_swap_node(Map_tile_in_stage_rect(0, (s16 *)&rotation), 0x70202);
        }
    }
    if (player->pos.x >= -0x211F) {
        rotation.vx = 0;
        rotation.vy = 0x800;
    } else {
        rotation.vx = 0;
        rotation.vy = 0;
    }
    rotation.vz = 0;
    RotMatrixYXZ(&rotation, (MATRIX *)((u8 *)record + 0x18) /* PS1-layout */);
}

/* Hands the record `rec` back to the 0x50-byte actor pool at Pool_classE0_records: one call of Pool_defer_classE0_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St0e_defer_classE0_free_C694(StgRec *rec) {
    Pool_defer_classE0_free((u8 *)rec);
}

/* By Game_stage (0xE, 0x14, else) picks the flag `first` to test and the flags set1..set3, and stores three flag numbers into
 * f2C, f30 and f34. When the first flag is clear: counts how many of the three f2C/f30/f34 flags are set; 1 sets
^ * set1 (plus, in stage 0x13 with flag 0x4B clear and D_80098A58 mask 0x800000 clear, sets 0x4B, calls
 * func_80053A08(4, 0xE) and f08++), 2 sets set1 and set2, 3 sets set1, set2 and set3. Then stage 0xE calls
 * Stg_row_spawn_walk(rec, St0e_cardon_flag_tally_spawn_lists[D_800C1B61[0]]) and Pool_defer_classE0_free; stage 0x14 with f09 == 0 calls
 * Stg_row_spawn_walk_all(rec, St0e_lake_flag_tally_spawn_lists[D_800C1B61[0]]) and sets f09 = 1. When the first flag is set: Pool_defer_classE0_free(rec). */
void Stg_flag_tally_spawn_rows(ObjHdr *h) {
    u8 n; /* narrow counter: the original masks it with 0xFF */
    s32 table;
    u32 first;
    u32 set1;
    u32 set2;
    u32 *flagno;
    u32 set3;
    u32 last;

    table = 0;
    n = 0;
    flagno = (u32 *)((u8 *)h + 0x2C); /* PS1-layout: f2C, f30, f34 read through one base pointer */
    if (Game_stage[0] == STAGE_CARDON_RUINS) {
        first = 0x1E;
        set1 = 0x609;
        set2 = 0x60A;
        set3 = 0x60B;
        ((StgRec *)h)->f2C = 0x52E;
        ((StgRec *)h)->f30 = 0x52F;
        ((StgRec *)h)->f34 = 0x530; /* stored in each arm: one shared store after the chain takes another register */
    } else {
        first = 0x44;
        if (Game_stage[0] == STAGE_LAKE_RUINS) {
            first = 0x27;
            set1 = 0x606;
            set2 = 0x607;
            set3 = 0x608;
            ((StgRec *)h)->f2C = 0x531;
            ((StgRec *)h)->f30 = 0x532;
            ((StgRec *)h)->f34 = 0x533;
        } else {
            set1 = 0x63E;
            set2 = 0x63F;
            set3 = 0x640;
            ((StgRec *)h)->f2C = 0x534;
            ((StgRec *)h)->f30 = 0x535;
            ((StgRec *)h)->f34 = 0x536;
        }
    }
    if (Sce_flag_test(first) == 0) {
        if (Sce_flag_test(flagno[0]) != 0) {
            n += 1;
        }
        if (Sce_flag_test(flagno[1]) != 0) {
            n += 1;
        }
        if (Sce_flag_test(flagno[2]) != 0) {
            n += 1;
        }
        if (n == 1) {
            func_8001DA8C(set1);
            if (Game_stage[0] == STAGE_CLOZER_RUINS) {
                if ((Sce_flag_test(0x4BU) == 0) && !(D_80098A58 & 0x800000)) {
                    func_8001DA8C(0x4BU);
                    func_80053A08(4, 0xE);
                    ((StgRec *)h)->f08 = ((StgRec *)h)->f08 + 1;
                }
            }
        } else if (n == 2) {
            func_8001DA8C(set1);
            last = set2;
            goto call_last; /* case 2 joins the last call of case 3 */
        } else if (n == 3) {
            func_8001DA8C(set1);
            func_8001DA8C(set2);
            last = set3;
call_last:
            func_8001DA8C(last);
        }
        if (Game_stage[0] == STAGE_CARDON_RUINS) {
            table = St0e_cardon_flag_tally_spawn_lists[D_800C1B61[0]];
        } else if (Game_stage[0] == STAGE_LAKE_RUINS) {
            table = St0e_lake_flag_tally_spawn_lists[D_800C1B61[0]];
        }
        if (Game_stage[0] == STAGE_CARDON_RUINS) {
            Stg_row_spawn_walk((StgRec *)h, table);
            Pool_defer_classE0_free((u8 *)h);
        } else if (Game_stage[0] == STAGE_LAKE_RUINS) {
            if (((StgRec *)h)->f09 == 0) {
                Stg_row_spawn_walk_all((StgRec *)h, table);
                ((StgRec *)h)->f09 = 1U;
            }
        }
    } else {
        Pool_defer_classE0_free((u8 *)h);
    }
}

/* Makes one object per row of the spawn-row list at `table` (0x14-byte rows, ended by a row whose first byte is -1), copying the
 * row's fields in: kinds 0x20 and 0x60 from the actor pools (Pool_take_class20_actor / func_80031518), kind 0xE0 from Pool_take_classE0_object. Scene flags
 * skip rows: rec f34 for a 0x20 row of sub-kind 0x35 (latched: see below), f2C / f30 for a 0x60 row of sub-kind 0x2A.
 * Runs on stage 0xE from the stage's setup function. The same asm as the copies in st13 and st14 (include/ovl/stgrowspawn.h).
 * Skip latch: a 0x20 row inherits the latch of the row before it, whatever its kind; every other kind clears it on entry, and a 0x60
 * row of sub-kind 0x2A sets it again when its f2C / f30 flag blocks the spawn, which then also skips the 0x20 rows that follow.
 * Functest: src/pc/functest/st13_Stg_row_spawn_walk.c (all three copies). */
/* FAKEMATCH(narrow-latch): register-only s8 skip holds 0 or 1 across rows (user 2026-11-29 RB1). */
void Stg_row_spawn_walk(StgRec *rec, s32 table) {
    StgSpawnRow14 *row = PS1_P(StgSpawnRow14, table);
    StgSpawnFlags2C *flags = (StgSpawnFlags2C *)((u8 *)rec + 0x2C); /* PS1-layout */
    s8 skip = 0; /* a 0x20 row inherits it; other kinds clear it on entry, and a 0x60 row may set it again */

    do {
        StgRowObj *obj;

        if (row->kind == 0x20) {
            if (row->obj_kind == 0x35 && Sce_flag_test(flags->flag_latch) != 0) {
                skip = 1;
            }
            if (skip != 0) {
                continue;
            }
            if (Sce_flag_test(0x60C) != 0) {
                Sce_flag_clear(0x60C);
            }
            obj = (StgRowObj *)Pool_take_class20_actor();
            if (obj != NULL) {
                obj->flag = row->flag;
                obj->kind = row->obj_kind;
                obj->f03 = row->f03;
                obj->sub = row->sub;
                obj->f05 = row->f05;
                obj->heading = row->heading << 4;
                obj->f0C = row->flag_select;
                obj->f0D = row->f09;
                obj->f0E = row->f0A;
                obj->f0F = row->f0B;
                obj->pos_x = row->pos_x;
                obj->pos_y = row->pos_y;
                obj->pos_z = row->pos_z;
                obj->fix_x = (s32)((u32)(s32)obj->pos_x << 16);
                obj->fix_y = (s32)((u32)(s32)obj->pos_y << 16);
                obj->fix_z = (s32)((u32)(s32)obj->pos_z << 16);
            }
        } else {
            skip = 0;
            if (row->kind == 0x60) {
                if (row->obj_kind == 0x2A) {
                    if (row->flag_select == 2) {
                        skip = Sce_flag_test(flags->flag_select_2) != 0;
                    } else if (row->flag_select == 1) {
                        if (Sce_flag_test(flags->flag_select_1) != 0) {
                            skip = 1;
                        }
                    }
                }
                if (skip != 0) {
                    continue;
                }
                obj = (StgRowObj *)func_80031518();

                if (obj != NULL) {
                    obj->flag = row->flag;
                    obj->kind = row->obj_kind;
                    obj->f03 = row->f03;
                    obj->sub = row->sub;
                    obj->f05 = row->f05;
                    obj->heading = row->heading << 4;
                    obj->f0C = row->flag_select;
                    obj->f0D = row->f09;
                    obj->f0E = row->f0A;
                    obj->f0F = row->f0B;
                    obj->pos_x = row->pos_x;
                    obj->pos_y = row->pos_y;
                    obj->pos_z = row->pos_z;
                    obj->fix_x = (s32)((u32)(s32)obj->pos_x << 16);
                    obj->fix_y = (s32)((u32)(s32)obj->pos_y << 16);
                    obj->fix_z = (s32)((u32)(s32)obj->pos_z << 16);
                }
            } else if (row->kind == 0xE0) {
                StgRowRec *slot = (StgRowRec *)Pool_take_classE0_object();

                if (slot != NULL) {
                    slot->flag = row->flag;
                    slot->kind = row->obj_kind;
                    slot->f03 = row->f03;
                    slot->sub = row->sub;
                    slot->f05 = row->f05;
                    slot->f0C = row->flag_select;
                    slot->f0D = row->f09;
                    slot->f0E = row->f0A;
                    slot->f0F = row->f0B;
                    slot->pos_x = row->pos_x;
                    slot->pos_y = row->pos_y;
                    slot->pos_z = row->pos_z;
                }
            }
        }
    } while ((++row)->flag != -1);
}

/* Walks every 0x14-byte spawn row at `table` up to the flag == -1 row, unlike Stg_row_spawn_walk with no scene-flag skip, and
 * spawns only kinds 0x20 and 0xE0, each when its pool hands out a record: kind 0x20 from Pool_take_class20_actor (the row's bytes,
 * f56 = row heading << 4, pos and f1C/f20/f24 = pos << 16), kind 0xE0 from Pool_take_classE0_object (the row's bytes, the
 * position in f38). Other kinds and a NULL from the pool spawn nothing. `rec` is not read. */
void Stg_row_spawn_walk_all(StgRec *rec, u32 table) {
    StgSpawnRow14 *row;
    StgRec *actor;
    StgRec *slot; /* a second local for the 0xE0 arm: with one shared local cc1 numbers the register differently (v1 vs a0) */

    row = PS1_P(StgSpawnRow14, table);
    if (row->flag != -1) {
        do {
            if (row->kind == 0x20) {
                actor = (StgRec *)Pool_take_class20_actor();
                if (actor != NULL) {
                    actor->f00 = row->flag;
                    actor->f02 = row->obj_kind;
                    actor->f03 = row->f03;
                    actor->f04 = row->sub;
                    actor->f05 = row->f05;
                    actor->f56 = (u32)row->heading << 4;
                    actor->f0C = row->flag_select;
                    actor->f0D = row->f09;
                    actor->f0E = row->f0A;
                    actor->f0F = row->f0B;
                    actor->pos.x = row->pos_x;
                    actor->pos.y = row->pos_y;
                    actor->pos.z = row->pos_z;
                    actor->f1C = (u32)actor->pos.x << 16;
                    actor->f20 = (u32)actor->pos.y << 16;
                    actor->f24 = (u32)actor->pos.z << 16;
                }
            } else if (row->kind == 0xE0) {
                slot = (StgRec *)Pool_take_classE0_object();
                if (slot != NULL) {
                    slot->f00 = row->flag;
                    slot->f02 = row->obj_kind;
                    slot->f03 = row->f03;
                    slot->f04 = row->sub;
                    slot->f05 = row->f05;
                    slot->f0C = row->flag_select;
                    slot->f0D = row->f09;
                    slot->f0E = row->f0A;
                    slot->f0F = row->f0B;
                    slot->f38.x = row->pos_x;
                    slot->f38.y = row->pos_y;
                    slot->f38.z = row->pos_z;
                }
            }
            row++;
        } while (row->flag != -1);
    }
}

void Stg_spawn_pass(void);
extern u32 St0e_squash_object_states[];

/*
 * Per-frame step of a stage object (the same code as st13's Stg_obj_squash_run, identical asm) with a state table St0e_squash_object_states (indexed by the byte at +0x08). When the byte at +0x03
 * is 0xFF it calls Stg_spawn_pass and Pool_defer_classE0_free(obj) and returns. Otherwise it runs the state handler and, unless scene flag
 * 0x7B0 is set, sets the colour word at +0x40: it projects three points (the player's D_800B51C4, an edge point at (-0x200, 0, 0)
 * turned by the angle at +0x0C and moved by the position at +0x38, and that position itself), tests where the player's projection
 * lies against the other two (by depth, then by screen x) and stores 0x2404040 when the test says "behind", else 0x808080.
 * What the object is (a door?) is not known; this reads like a front/behind shading of it.
 */
void Stg_obj_squash_run(ObjHdr *h) {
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
        Stg_spawn_pass();
        Pool_defer_classE0_free((u8 *)obj);
        return;
    }
    PS1_FN(StgFn, St0e_squash_object_states[obj->f08])(obj);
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


/* Slot 0 of the squash object's state table St0e_squash_object_states: f00 |= 2 and f08++. */
void Stg_obj_squash_init(StgRec *rec) {
    rec->f00 |= 2;
    rec->f08++;
}

/* When Sce_flag_test(0x7B1) != 0 and the word at +0x44 equals Map_cell_tile(player pos): f08 = 2, f0B = 0x10,
 * func_8001DA8C(0x7B2), func_8001A050(0x105, &f38). */
/* FAKEMATCH(frame-pad): the unused pad[14] gives the original's 80 B frame (sp+16..71 unused); its frame siblings are in other overlays (refused 2026-11-04, 2026-11-07: same-file sibling only) */
void Stg_door_open_on_flag_7B1_at_tile(StgRec *rec) {
    /* unused frame slot shared with the sibling functions st09:Stg_door_open_on_flag_7B1_at_tile, st09:Stg_door_open_on_flag_7B1_at_tile_b, st13:Stg_door_open_on_flag_7B1_at_tile (in other stage overlays): the same 80 B frame, registers saved at sp+72/76, unused local area sp+16..71 */
    s32 pad[14]; /* unused: the original frame is larger than the locals need */

    if ((Sce_flag_test(0x7B1U) != 0) && (*(u32 *)((u8 *)rec + 0x44) == Map_cell_tile((s16 *)&((PL_WORK *)D_800B51B0)->pos))) { /* PS1-layout: word over f44/f46 */
        rec->f08 = 2;
        rec->f0B = 0x10;
        func_8001DA8C(0x7B2U);
        func_8001A050(0x105, &rec->f38);
    }
}

/* The tile-door actor's map cell word at +0x44 (read with lw by Stg_obj_squash_x_hide and
 * Stg_tile_trigger_restore_node, which index STAGE_IDX with it; Stg_obj_regrow_start_on_flags compares it on a frozen de2acc1 line, kept raw): the Map_cell_tile value
 * of the cell the door stands on. StgRec's own view has the halfword vel_x there. */
typedef struct {
    u8 pad00[0x44];
    s32 tile; /* 0x44 */
} St0eTileDoorRec;
PS1_LAYOUT(St0eTileDoorRec, 0x48);

/* Sets the matrix at +0x18 to diagonal 0x1000 with the halfword at 0x18 = f0B << 8, RotMatrixY(f0C << 10, matrix
 * at +0x18); then f0B--; when f0B == 0: f08++, f00 &= 0xFD, Sound_queue_command(0x185, 0, 0), Sce_flag_clear(0x7B2),
 * STAGE_IDX[word at +0x44].node = the word at +0x30. */
void Stg_obj_squash_x_hide(StgRec *door) {
    /* PS1-layout: the matrix words at 0x18..0x28 and the word at 0x30 of the record */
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
        Sound_queue_command(0x185, 0, 0);
        Sce_flag_clear(0x7B2);
        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[((St0eTileDoorRec *)door)->tile].node = record_words[12];
    }
}

/* When Sce_flag_test(0x7B0) != 0: runs the trigger only if Sce_flag_test(0x7B1) == 0. Otherwise: when the word at
 * +0x44 != Map_cell_tile(D_800B51C4) runs the trigger and then Sce_flag_clear(0x7B1). Trigger: f0B = 0x10, matrix
 * at +0x18 reset to diagonal 0x1000 with the halfword at 0x18 = 0, f08++, RotMatrixY(f0C << 10), f00 |= 2,
 * func_8001DA8C(0x7B2), func_8001A050(0x106, &f38). */
void Stg_obj_regrow_start_on_flags(StgRec *r) {
    if (Sce_flag_test(0x7B0U) != 0) {
        if (Sce_flag_test(0x7B1U) == 0) {
            /* u8 kept: widening `n` to u32/s32 gives 4 differing lines (formlint) */
            u8 n;
            s32 rot;

            r->f0B = 0x10;
            STG_SET_HALF_PAIR(r->pos.z, r->pos.w, 0x1000, 0);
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
        STG_SET_HALF_PAIR(r->pos.z, r->pos.w, 0x1000, 0);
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
        Sce_flag_clear(0x7B1U);
    }
}

/* f0B--; when it reaches 0: f08++, Sound_queue_command(0x186, 0, 0), Sce_flag_clear(0x7B2). Always then rebuilds the
 * matrix at +0x18 as diagonal 0x1000 with the halfword at 0x18 = (0x10 - f0B) << 8 and RotMatrixY(f0C << 10,
 * matrix at +0x18). */
void Stg_obj_regrow_x(StgRec *rec) {
    rec->f0B = rec->f0B - 1;
    if (rec->f0B == 0) {
        rec->f08++;
        Sound_queue_command(0x186, 0, 0);
        Sce_flag_clear(0x7B2U);
    }
    /* word stores into the matrix at +0x18 (diagonal 0x1000), then the first halfword rewritten: kept as the original does */
    STG_SET_HALF_PAIR(rec->pos.z, rec->pos.w, 0x1000, 0);
    *(u32 *)((u8 *)rec + 0x20) = 0x1000; /* PS1-layout */
    *(u32 *)((u8 *)rec + 0x28) = 0x1000; /* PS1-layout */
    *(u32 *)((u8 *)rec + 0x1C) = 0; /* PS1-layout */
    *(u32 *)((u8 *)rec + 0x24) = 0; /* PS1-layout */
    *(s16 *)((u8 *)rec + 0x18) = (u32)(0x10 - rec->f0B) << 8; /* PS1-layout */
    RotMatrixY((u32)(s32)rec->f0C << 0xA, (MATRIX *)((u8 *)rec + 0x18) /* PS1-layout */);
}

/* STAGE_IDX[word at +0x44].node = the word at +0x2C; f08 = 0. */
void Stg_tile_trigger_restore_node(StgRec *door) {
    /* PS1-layout: the word at 0x2C of the record */
    s32 *record_words = (s32 *)door;

    ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[((St0eTileDoorRec *)door)->tile].node = record_words[11];
    door->f08 = 0;
}

extern StgSpawnMap St0e_spawn_maps[];
extern StgSpawnTurn St0e_spawn_pass_offsets[];
extern u8 D_800C1B8E[];

/* For the current stage/entry, walk the scratchpad tile window and spawn two class-0x2F records per matching row.
 * Set their turn, position, matrix and node through the pool, entry lookup and RotMatrixY calls; bump the row count even if allocation fails. */
void Stg_spawn_pass(void) {
    s32 row;
    StgRec *obj;
    StgPos tile_pos; /* the tile's IDX position, copied here and never read (the original's dead 8-byte copy to the stack at sp+0x10) */
    s32 found;
    s32 map;
    s32 x0, x1, y0, y1, x, y, which, count, tile_index;
    u32 node_key;
    u32 rows; /* the address of the entry's spawn list (PS1_P); its first value 1 is never followed (a found entry overwrites it, a miss returns) */

    rows = 1;
    found = 0;
    for (map = 0; St0e_spawn_maps[map].stage != 0xFF; map++) {
        if (Game_stage[0] == St0e_spawn_maps[map].stage && Game_stage[1] == St0e_spawn_maps[map].entry) {
            rows = St0e_spawn_maps[map].rows;
            found = 1;
            break;
        }
    }
    if (found) {
        count = D_800C1B8E[0];
        y0 = TILEWIN_Y0;
        y1 = TILEWIN_Y1;
        x0 = TILEWIN_X0;
        x1 = TILEWIN_X1;
        for (y = y0; y < y1; y++) {
            for (x = x0; x < x1; x++) {
                tile_index = (PS1_P(s16, TILEWIN_MAP) + (x - x0))[(y - y0) * TILEWIN_WIDTH];
                if (tile_index > 0) {
                    node_key = *PS1_P(u32, IDX_TILES[tile_index].rec.node);
                    row = 0;
                    do {
                        if (PS1_P(StgSpawnRow, rows)[row].key == node_key) {
                            for (which = 0; which < 2; which++) {
                                obj = (StgRec *)Pool_take_classE0_object();
                                if (obj != NULL) {
                                    obj->f00 = 5;
                                    obj->f02 = 0x2F;
                                    obj->f03 = PS1_P(StgSpawnRow, rows)[row].kind[which] >> 4;
                                    func_8002F9C4((u8 *)obj, (u8 *)obj + 3); /* PS1-layout: the address of f03 as a byte pointer */
                                    obj->f0C = PS1_P(StgSpawnRow, rows)[row].kind[which] & 0xF;
                                    obj->f0D = count;
                                    tile_pos = IDX_TILES[tile_index].tile.pos;
                                    obj->f38.x = IDX_TILES[tile_index].rec.a + PS1_P(StgSpawnRow, rows)[row].dx + St0e_spawn_pass_offsets[obj->f0C].dx;
                                    obj->f38.z = St0e_spawn_pass_offsets[obj->f0C].dz + (IDX_TILES[tile_index].rec.c + PS1_P(StgSpawnRow, rows)[row].dz);
                                    obj->f38.y = IDX_TILES[tile_index].rec.b + PS1_P(StgSpawnRow, rows)[row].dy;
                                    STG_SET_HALF_PAIR(obj->pos.z, obj->pos.w, 0x1000, 0);
                                    obj->f1C = 0;
                                    obj->f20 = 0x1000;
                                    obj->f24 = 0;
                                    obj->f28 = 0x1000;
                                    RotMatrixY((u32)(s32)obj->f0C << 10, (MATRIX *)((u8 *)obj + 0x18) /* PS1-layout */);
                                    STG_SET_HALF_PAIR(obj->vel_x, obj->vel_y, tile_index, 0);
                                    obj->f2C = IDX_TILES[tile_index].rec.node;
                                    obj->f30 = func_8003AC24(PS1_P(StgSpawnRow, rows)[row].head);
                                }
                            }
                            count++;
                            D_800C1B8E[0]++;
                        }
                        row++;
                    } while (PS1_P(StgSpawnRow, rows)[row].head != 0);
                }
            }
        }
    }
}


/* Calls St0e_rising_sprite_effect_states[f08](rec) as a StgFn. When f03 != 0: out = Effect_take_sprite_primitive() and stores into it +4 = the word at
 * rec+0x18, +8 = f1C, +0x10 = f20, +0xC = f34, +0x14 = fix2.y, +0x1C = the low 16 bits and +0x24 = the high 16
 * bits of fix2.z, +0x18 = the u16 at rec+0x24. */
void Stg_object_step_then_fill_packet(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    u32 zw;
    u8 *out;

    PS1_FN(StgFn, St0e_rising_sprite_effect_states[rec->f08])(rec);
    if (rec->f03 != 0) {
        out = (u8 *)Effect_take_sprite_primitive();
        *(s32 *)(out + 4) = *(s32 *)((u8 *)rec + 0x18); /* PS1-layout: a word inside pos */
        *(s32 *)(out + 8) = rec->f1C; /* PS1-layout: +0x8 of the u8 * that Effect_take_sprite_primitive returns: no record type */
        *(s32 *)(out + 0x10) = (s32)rec->f20; /* PS1-layout: +0x10 of the u8 * that Effect_take_sprite_primitive returns: no record type */
        *(s32 *)(out + 0xC) = (s32)rec->f34; /* PS1-layout: +0xC of the u8 * that Effect_take_sprite_primitive returns: no record type */
        *(s32 *)(out + 0x14) = ((StgMove *)rec)->fix2.y; /* PS1-layout: +0x14 of the u8 * that Effect_take_sprite_primitive returns: no record type */
        zw = (u32)((StgMove *)rec)->fix2.z;
        *(s32 *)(out + 0x1C) = (s32)(zw & 0xFFFF); /* PS1-layout: +0x1C of the u8 * that Effect_take_sprite_primitive returns: no record type */
        *(u32 *)(out + 0x24) = zw >> 0x10; /* PS1-layout: +0x24 of the u8 * that Effect_take_sprite_primitive returns: no record type */
        *(s32 *)(out + 0x18) = ((StgRecPosHalves *)rec)->f24_lo; /* PS1-layout: f24 as u16 */
    }
}

/* When f03 == 0: f00 |= 2. Then the halfword at +0x30 = 0x10 and f08++. */
void Stg_effect_init_lifetime(StgRec *r) {
    if (r->f03 == 0) {
        r->f00 |= 2;
    }
    *(u16 *)&r->f30 = 0x10;
    r->f08++;
}

/* The rising sprite effect's mover halfwords (the st0b twin is St0bRiseFx): position x/y/z at 0x1C..0x20 and velocity x/y/z plus
 * the vertical acceleration at 0x28..0x2E, all unsigned halfwords (lhu in both readers, Stg_effect_rise_to_apex and
 * Stg_effect_fade_step; the signed apex test stays raw as required by subrec52). */
typedef struct {
    u8 pad00[0x1C];
    u16 x;       /* 0x1C */
    u16 y;       /* 0x1E */
    u16 z;       /* 0x20 */
    u8 pad22[0x6];
    u16 vel_x;   /* 0x28 */
    u16 vel_y;   /* 0x2A */
    u16 vel_z;   /* 0x2C */
    u16 accel_y; /* 0x2E */
} St0eRiseFx;
PS1_LAYOUT(St0eRiseFx, 0x30);

/* State 1 of the effect record's state table St0e_rising_sprite_effect_states (the st0b copy's twin): moves the effect by its velocity
 * each tick (x +0x1C += +0x28; the vertical velocity +0x2A += the acceleration +0x2E, then y +0x1E += it; z +0x20
 * += +0x2C, all halfwords). Once the vertical velocity is no longer negative (it has stopped rising, negative Y is
 * up) f08++ moves on to the fade step. */
void Stg_effect_rise_to_apex(StgRec *r) {
    u8 *b = (u8 *)r; /* PS1-layout: the mover block of the record, offsets from 0x1C */
    u32 sum_2a;

    ((St0eRiseFx *)r)->x = ((St0eRiseFx *)r)->x + ((St0eRiseFx *)r)->vel_x;
    sum_2a = ((St0eRiseFx *)r)->vel_y + ((St0eRiseFx *)r)->accel_y;
    ((St0eRiseFx *)r)->vel_y = sum_2a;
    ((St0eRiseFx *)r)->y = ((St0eRiseFx *)r)->y + sum_2a;
    ((St0eRiseFx *)r)->z = ((St0eRiseFx *)r)->z + ((St0eRiseFx *)r)->vel_z;
    if ((s16)*(u16 *)(b + 0x2A) >= 0) { /* PS1-layout: record +0x2A: a halfword inside f28 */
        r->f08 = r->f08 + 1;
    }
}

/* State 2 of the effect record's state table st0b's St0b_rising_sprite_effect_states: counts the lifetime halfword at +0x30 down (at zero the state byte at +0x08 moves on),
 * writes the record's packet colour word at +0x18 as code 0x2E with the remaining lifetime as a grey level (eight times it in each of the three
 * colour bytes: the effect fades out), and moves the record: its position halfwords +0x1C, +0x1E, +0x20 by the velocities +0x28, +0x2A, +0x2C,
 * the velocity +0x2A by the acceleration +0x2E first. Argument: the record. Runs once per frame from the record's object-loop handler
 * (st0b's Stg_object_step_then_fill_packet).
 * The same function as st0b's Stg_effect_fade_step (identical asm: tools/families.py).
 * State 2 of st0e's effect record table St0e_rising_sprite_effect_states: the copy of st0b's Stg_effect_fade_step. */
void Stg_effect_fade_step(StgRec *h) {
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
    /* the position and velocity halfwords */
    ((St0eRiseFx *)h)->x = ((St0eRiseFx *)h)->x + ((St0eRiseFx *)h)->vel_x;
    ((St0eRiseFx *)h)->vel_y = ((St0eRiseFx *)h)->vel_y + ((St0eRiseFx *)h)->accel_y;
    ((St0eRiseFx *)h)->y = ((St0eRiseFx *)h)->y + ((St0eRiseFx *)h)->vel_y;
    ((St0eRiseFx *)h)->z = ((St0eRiseFx *)h)->z + ((St0eRiseFx *)h)->vel_z;
}

/* Hands the record `rec` back to the 0x48-byte record pool at Pool_class80_records: one call of func_80031988, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St0e_defer_record_48_free_D9D8(StgRec *rec) {
    func_80031988((u8 *)rec);
}

/* FUNCTIONAL: equivalence checked against the asm by the functest (src/pc/functest/st0e_Stg_fx_spawn_radial_burst.c). Defined C (m7-cgen1c r2): each arm reads its row through the
 * row's own type into a local StgSparkHead, the row words +0xC / +0x10 go to the named halfwords of f38, the halfwords +0x28..+0x2E are masked stores of the named
 * StgFx words f28 / f2C, and count 0 stops through PC_HOOK(break_trap) where the asm traps. Masked objdiff: 133 lines, 656 B vs 520 (score 9694; r1's union-cast form
 * was score 15). The two blockers for MATCHING: the class-E word stores over f38 (computed-pair macro, m7-d16macros1) and the halfword stores over f28 / f2C
 * (docs/hard/hard-m7-cgen1c.md).
 *
 * A ring of `count` sparks around the position `pos` (three halfwords): the first angle is rand() & 0xFFF, each spark advances it by 0x1000 / count plus rand() & 0x3F (drawn after a missing record too).
 * Every spark takes a record from func_80031618 (none: skipped) and sets kind 1, 0x11, the byte f3 = `kind`, the byte f0C = `idx` and the word f18 = 0x2E808080. `kind` 0 reads the row `idx` of the 0x10-byte table
 * St0e_spark_burst_kind_0_rows (word +8 to f14, bytes +C / +D to f22 / f23), any other kind the row of the 0x14-byte table St0e_spark_burst_nonzero_kind_rows (words +8, +C, +0x10 to +0x34, +0x38, +0x3C); both rows begin with a signed speed, three
 * halfwords: the speeds f28 / f2C are the row speed times rsin / rcos of the angle >> 12, f2A / f2E / f24 the row halfwords +2 / +4 / +6. count 0 traps after the first draw. */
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

extern StgSparkRowA St0e_spark_burst_kind_0_rows[];
extern StgSparkRowB St0e_spark_burst_nonzero_kind_rows[];

/* Spawns `count` effect records (func_80031618) at the position `pos`, from a random start angle advanced by 0x1000 / count plus a small random
 * amount per record; the angle and the first halfword of a table row (idx) give two halfwords of the record through rsin/rcos. Kind 0 reads the
 * row from one table (St0e_spark_burst_kind_0_rows), any other kind from a second one (St0e_spark_burst_nonzero_kind_rows). */
#ifdef NON_MATCHING
void Stg_fx_spawn_radial_burst(s32 kind, s32 idx, s32 count, void *pos) {
    s16 *origin = pos;
    s32 angle = rand() & 0xFFF;
    s32 step;
    s32 i;
    StgFx *fx;
    StgSparkHead head; /* the row's common prefix, copied from the row's own type */
    s16 speed_sin, speed_cos;

    /* count 0: the asm's `div` traps (`break 7`) after the first draw; the PC build stops there (ps1_fatal), never dividing by zero */
    if (count == 0) {
        PC_HOOK(break_trap, 0, 7);
    }
    step = 0x1000 / count;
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
                const StgSparkRowB *b = &St0e_spark_burst_nonzero_kind_rows[idx];

                head.speed = b->speed;
                head.f2 = b->f2;
                head.f4 = b->f4;
                head.f6 = b->f6;
                fx->f34 = b->f8;
                /* the row words +0xC / +0x10 over the four halfwords of f38, low half first */
                fx->f38.x = (u16)b->fC;
                fx->f38.y = (u16)(b->fC >> 16);
                fx->f38.z = (u16)b->f10;
                fx->f38.w = (u16)(b->f10 >> 16);
            } else {
                const StgSparkRowA *a = &St0e_spark_burst_kind_0_rows[idx];

                head.speed = a->speed;
                head.f2 = a->f2;
                head.f4 = a->f4;
                head.f6 = a->f6;
                fx->f14 = a->f8;
                fx->f22 = a->fC;
                fx->f23 = a->fD;
            }
            /* the asm's halfword stores into the halves of the StgFx words f28 / f2C (+0x28, +0x2C, +0x2A, +0x2E, in its order), each as a masked
             * store of the named word that keeps the other half (low half at the lower address, as on the PS1) */
            speed_sin = (rsin(angle) * head.speed) >> 12;
            fx->f28 = (fx->f28 & ~0xFFFF) | (u16)speed_sin;
            speed_cos = (rcos(angle) * head.speed) >> 12;
            fx->f2C = (fx->f2C & ~0xFFFFu) | (u16)speed_cos;
            fx->f28 = (fx->f28 & 0xFFFF) | (s32)((u32)head.f2 << 16);
            fx->f2C = (fx->f2C & 0xFFFFu) | ((u32)head.f4 << 16);
            fx->f24 = head.f6;
        }
        angle += step + (rand() & 0x3F);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text_80109094", Stg_fx_spawn_radial_burst);
#endif

/* An arc of `count` sparks (the partial-ring sibling of Stg_fx_spawn_radial_burst; nothing in st0b or st0e calls it, no jal and no
 * table word) around the position `pos` (three halfwords), the angle running from `start` by (end - start) / count plus rand() & 0x3F per spark (drawn after a missing record too); the same
 * spawner as st0b's Stg_fx_spawn_arc_burst. Each spark takes a record from func_80031618 (none: skipped); `kind` 0 reads row `idx` of the 0x10-byte table St0e_spark_burst_kind_0_rows, any other kind the 0x14-byte table St0e_spark_burst_nonzero_kind_rows.
 * Both rows begin with the head speed, three halfwords and a word, so one row pointer serves both arms (the target keeps only idx * 0x14 hoisted). count 0 divides by zero (the asm traps). */
void Stg_fx_spawn_arc_burst(s32 kind, s32 idx, s32 count, s16 *pos, s32 start, s32 end) {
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
                row = (StgSparkRow *)&St0e_spark_burst_nonzero_kind_rows[idx];
                fx->f34 = row->b.f8;
                STG_SET_HALF_PAIR_WORD(fx->f38.x, fx->f38.y, row->b.fC);
                STG_SET_HALF_PAIR_WORD(fx->f38.z, fx->f38.w, row->b.f10);
            } else {
                row = (StgSparkRow *)&St0e_spark_burst_kind_0_rows[idx];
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

/* Runs the state handler of a stage record: calls the function that the table St0e_sparks_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St0e_dispatch_sparks(ObjHdr *hdr) {
    PS1_FN(StgFn, St0e_sparks_handlers[((StgRec *)hdr)->f08])(((StgRec *)hdr));
}

/* One of the four 8-byte entries at 0x28 of the record (PS1-layout). */
typedef struct {
    u8 f0;
    u8 f1;
    s8 f2;
    u8 f3;
    u8 f4;
    u8 pad5;
    s16 f6;
} Stg5898Ent;
PS1_LAYOUT(Stg5898Ent, 8);
/* Slot 0 of the spark effect's state table (St0e_sparks_handlers[0]; slot 1 Stg_fx_sparks_update): f08 = 1, clears f09, state,
 * f0B and f0D..f0F, then seeds the four 8-byte sparks at +0x28 from rand(): byte 0 0..0x1F, byte 1 0..0xF, byte 2
 * (the lifetime) 1..0x40, byte 3 the f03 row's byte + 0..0x1F, byte 4 the row's halfword 2 (its low byte), halfword 6
 * the row's halfword 4 + 0..0x3F; the rows: St0e_sparks_subtype_parameters. The same function as the st14 and st1a copies (identical asm). */
void Stg_fx_sparks_init(StgRec *fx) {
    u8 i; /* asm: `andi s0,s2,0xff` narrows the counter (s2) that an addiu steps; the loop test is `andi` + `sltiu 4` */
    Stg5898Ent *sparks;

    sparks = (Stg5898Ent *)((u8 *)fx + 0x28); /* PS1-layout */
    fx->f08 = 1;
    fx->f09 = 0;
    fx->state = 0;
    fx->f0B = 0;
    fx->f0D = 0;
    fx->f0E = 0;
    fx->f0F = 0;
    for (i = 0; i < 4; i++) {
        sparks[i].f0 = rand() & 0x1F;
        sparks[i].f1 = rand() & 0xF;
        sparks[i].f2 = (rand() & 0x3F) + 1;
        sparks[i].f3 = St0e_sparks_subtype_parameters[fx->f03].val + (rand() & 0x1F);
        sparks[i].f4 = St0e_sparks_subtype_parameters[fx->f03].h2;
        sparks[i].f6 = St0e_sparks_subtype_parameters[fx->f03].h4 + (rand() & 0x3F);
    }
}

void Stg_fx_spark_line(StgSparkPt end, StgSparkPt start, u8 bright);
#ifdef NON_MATCHING
/* Updates four sparks relative to their owner, emits their line packets,
 * and reseeds expired sparks from the stage configuration and RNG. */
void Stg_fx_sparks_update(StgRec *effect) {
    Stg5898Ent *ents = (Stg5898Ent *)((u8 *)effect + 0x28); /* PS1-layout */
    StgRec *owner = (StgRec *)func_80036294((s8)effect->f0C);
    u8 i;
    for (i = 0; i < 4; i++) {
        if (ents[i].f2 == 0) {
            s32 angle = (s16)((u32)ents[i].f1 << 8);
            s32 yaw = ents[i].f0 << 7;
            s32 radial, height, brightness;
            SVECTOR p0, p1;
            radial = (rsin(angle) * ents[i].f6) >> 12;
            height = (rcos(angle) * ents[i].f6) >> 12;
            p0.vx = owner->f38.x + ((rsin(yaw) * (s16)radial) >> 12);
            p0.vz = owner->f38.z + ((rcos(yaw) * (s16)radial) >> 12);
            p0.vy = owner->f38.y + height;
            radial = (rsin(angle) * (ents[i].f6 + ents[i].f3)) >> 12;
            height = (rcos(angle) * (ents[i].f6 + ents[i].f3)) >> 12;
            p1.vx = owner->f38.x + ((rsin(yaw) * (s16)radial) >> 12);
            p1.vz = owner->f38.z + ((rcos(yaw) * (s16)radial) >> 12);
            p1.vy = owner->f38.y + height;
            brightness = ents[i].f6 >= 24 ? 16 : ents[i].f6 - 8;
            {
                /* The target passes the unwritten SVECTOR pads as the z words' upper halves; the
                 * callee reads only each low half (StgSparkPt, include/ovl/stgsparkline.h). */
                StgSparkPt end = {(u16)p0.vx | ((u32)(u16)p0.vy << 16), p0.vz, 0};
                StgSparkPt start = {(u16)p1.vx | ((u32)(u16)p1.vy << 16), p1.vz, 0};
                Stg_fx_spark_line(end, start, brightness);
            }
            if ((*(u16 *)MEMMAP_PTR(SCRATCHPAD(2)) & 1) && ents[i].f4 != 2)
                ents[i].f4--;
            ents[i].f6 -= ents[i].f4;
            if (ents[i].f6 < 8) {
                ents[i].f0 = rand() & 0x1f;
                ents[i].f1 = rand() & 0x0f;
                ents[i].f2 = (rand() & 0x3f) + 1;
                ents[i].f3 = St0e_sparks_subtype_parameters[effect->f03].val + (rand() & 0x1f);
                ents[i].f4 = St0e_sparks_subtype_parameters[effect->f03].h2;
                ents[i].f6 = St0e_sparks_subtype_parameters[effect->f03].h4 + (rand() & 0x3f);
            }
        } else {
            ents[i].f2--;
        }
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text_80109094", Stg_fx_sparks_update);
#endif

/* Hands the record `rec` back to the 0x48-byte record pool at Pool_class80_records: one call of func_80031988, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St0e_defer_record_48_free_E2B4(StgRec *rec) {
    func_80031988((u8 *)rec);
}

/* Spark-line effect: queues one shaded 3D line in a slot of Effect_take_line_primitive's buffer, from start to end (each an x/y word and a
 * depth), each colour channel a random 6..13 times `bright`; called by Stg_fx_sparks_update for each live spark. */
void Stg_fx_spark_line(StgSparkPt end, StgSparkPt start, u8 bright) {
    StgSparkLine *line;
    u32 red, green, blue;

    red = ((rand() & 7) + 6) * bright;
    green = ((rand() & 7) + 6) * bright;
    blue = ((rand() & 7) + 6) * bright;
    line = (StgSparkLine *)Effect_take_line_primitive(); /* no NULL check, as in the asm */
    line->xy0 = start.xy;
    line->xy1 = end.xy;
    line->rgb0 = 0x52000000 | ((red & 0xFF) << 16) | ((green & 0xFF) << 8) | (blue & 0xFF);
    line->rgb1 = 0x10101;
    line->z = ((u32)start.z << 16) + (u16)end.z;
    line->tpage = 0xE1000020;
}

/* Runs the state handler of a stage record: calls the function that the table St0e_vram_strip_scroll_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St0e_dispatch_vram_strip_scroll(ObjHdr *hdr) {
    PS1_FN(StgFn, St0e_vram_strip_scroll_handlers[((StgRec *)hdr)->f08])(((StgRec *)hdr));
}

/* Slot 0 of the VRAM strip scroller's state table St0e_vram_strip_scroll_handlers (slot 1 Stg_vram_strip_scroll): f09 = 0, state = 0, f0B = 0, f08++. */
void Stg_vram_strip_scroll_init(StgRec *rec) {
    rec->f09 = 0;
    rec->state = 0;
    rec->f0B = 0;
    rec->f08++;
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
extern St0eScrollRow St0e_vram_strip_scroll_rows[];
extern u32 D_80098934[];

/* Texture scroll step: copy of st09 Stg_vram_strip_scroll (see there); functest st14_Stg_vram_strip_scroll runs all four.
 * Slot 1 of the scroll record's two-entry table St0e_vram_strip_scroll_handlers: scrolls two VRAM texture strips by its phase while the row's scene flag is set. */
void Stg_vram_strip_scroll(StgRec *rec) {
    s32 row_index = rec->f03;
    s32 phase = rec->state;
    u32 *ot;
    DR_MOVE *move;
    RECT rect;
    if (!Sce_flag_test(St0e_vram_strip_scroll_rows[row_index].flag)) return;
    if ((s8)rec->f0C != 2) {
        *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) += sizeof(*move); move = PS1_P(DR_MOVE, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) - sizeof(*move));
        rect.x = St0e_vram_strip_scroll_rows[row_index].x0; rect.y = St0e_vram_strip_scroll_rows[row_index].y0 + phase; rect.w = 16; rect.h = 64 - phase;
        SetDrawMove(move, &rect, St0e_vram_strip_scroll_rows[row_index].x0, St0e_vram_strip_scroll_rows[row_index].y0 - 64);
        ot = &PS1_P(St0eScrollDB, D_80098934[0])->ot; addPrim(ot, move);
        if (phase) {
            *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) += sizeof(*move); move = PS1_P(DR_MOVE, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) - sizeof(*move));
            rect.y = St0e_vram_strip_scroll_rows[row_index].y0; rect.h = phase;
            SetDrawMove(move, &rect, St0e_vram_strip_scroll_rows[row_index].x0, St0e_vram_strip_scroll_rows[row_index].y0 - phase);
            ot = &PS1_P(St0eScrollDB, D_80098934[0])->ot; addPrim(ot, move);
        }
    }
    phase >>= 1;
    if ((s8)rec->f0C != 1) {
        *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) += sizeof(*move); move = PS1_P(DR_MOVE, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) - sizeof(*move));
        rect.x = St0e_vram_strip_scroll_rows[row_index].x1; rect.y = St0e_vram_strip_scroll_rows[row_index].y1 + phase; rect.w = 8; rect.h = 32 - phase;
        SetDrawMove(move, &rect, St0e_vram_strip_scroll_rows[row_index].x1, St0e_vram_strip_scroll_rows[row_index].y1 - 32);
        ot = &PS1_P(St0eScrollDB, D_80098934[0])->ot; addPrim(ot, move);
        if (phase) {
            *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) += sizeof(*move); move = PS1_P(DR_MOVE, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) - sizeof(*move));
            rect.y = St0e_vram_strip_scroll_rows[row_index].y1; rect.h = phase;
            SetDrawMove(move, &rect, St0e_vram_strip_scroll_rows[row_index].x1, St0e_vram_strip_scroll_rows[row_index].y1 - phase);
            ot = &PS1_P(St0eScrollDB, D_80098934[0])->ot; addPrim(ot, move);
        }
    }
    if (rec->f0B) rec->state = (rec->state + St0e_vram_strip_scroll_rows[row_index].step) & 0x3f;
    else rec->state = (rec->state - St0e_vram_strip_scroll_rows[row_index].step) & 0x3f;
}

/* Runs the state handler of a stage record: calls the function that the table St0e_zone_prompt_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St0e_dispatch_zone_prompt(ObjHdr *hdr) {
    PS1_FN(StgFn, St0e_zone_prompt_handlers[((StgRec *)hdr)->f08])(((StgRec *)hdr));
}

/* Mode 0 of the Cardon prompt-zone trigger (St0e_zone_prompt_handlers, run by St0e_dispatch_zone_prompt): when D_800C1B62[0] is not 3 or all six zone
 * bits of D_800C1C84 are set (0x3F), goes to mode 2 (nothing left to prompt); otherwise mode 1 (St0e_select_prompt_zone through
 * St0e_dispatch_zone_prompt_phase) with f09, state and f0B cleared. St0e_select_prompt_zone repeats the same test. */
void St0e_init_prompt_zone_trigger(StgRec *rec) {
    if (D_800C1B62[0] != 3 || D_800C1C84 == 0x3F) {
        rec->f08 = 2;
        return;
    }
    rec->f08 = 1;
    rec->f09 = 0;
    rec->state = 0;
    rec->f0B = 0;
}

/* Calls St0e_zone_prompt_phases[f09](rec) as a StgFn. */
void St0e_dispatch_zone_prompt_phase(StgRec *rec) {
    PS1_FN(StgFn, St0e_zone_prompt_phases[rec->f09])(rec);
}

/* func_800319F4(rec). */
void St0e_defer_record_24_free_E880(StgRec *h) {
    u8 *p = (u8 *)h;
    func_800319F4(p);
}
extern u32 St0e_prompt_zone_conditions[];
extern u32 St0e_prompt_zone_flags[];

typedef s32 St0eCondFn(StgRec *);

/* Selects a Cardon prompt from the first of six boxes containing the player's tile.
 * Skips completed zones and checks the slot's condition and scene flag.
 * Slots 0 and 1 select the dialogue handler. Slots 2 through 5 select the notice handler. */
void St0e_select_prompt_zone(StgRec *trigger) {
    /* s8: the asm sign-extends slot (sll 24; sra 24). slot = 0 is its only init (not the dead i = 0 before a for-init that
     * hard-m7-sw29 rejected); written as a for-init instead, it gives 17 lines off, 368 vs 372 B. */
    s8 slot = 0;

    if (D_800C1B62[0] != 3 || D_800C1C84 == 0x3F) {
        trigger->f08 = 2;
        return;
    }
    trigger->f0C = -1;
    trigger->pos.x = (s32)((u32)(u16)D_800B51C4[0] << 0x10) >> 0x19;
    trigger->pos.z = (s32)((u32)(u16)D_800B51C8[0] << 0x10) >> 0x19;
    for (; slot < 6; slot++) {
        if (St0e_test_pos_in_zone_box(trigger, (slot * 4) + St0e_prompt_zone_boxes) != 0) {
            trigger->f0C = slot;
            break;
        }
    }
    if (trigger->f0C == -1) {
        return;
    }
    if (PS1_SRAV(D_800C1C84, trigger->f0C) & 1) {
        return;
    }
    if (PS1_FN(St0eCondFn, St0e_prompt_zone_conditions[trigger->f0C])(trigger) == 0) {
        return;
    }
    if (Sce_flag_test(St0e_prompt_zone_flags[trigger->f0C]) != 0) {
        return;
    }
    /* f0C is reread: Sce_flag_test may change it. SRAV masks the count (PS1_SRAV). */
    if (PS1_SRAV(3, trigger->f0C) & 1) {
        trigger->f09 = 1;
    } else {
        trigger->f09 = 2;
    }
    trigger->state = 0;
}

/* Checks that the player is still in the trigger zone, then requests its
 * message in window 0 and sets the player's 0x40 flag. Marks the zone
 * used and clears the player flag when the window closes. */
void St0e_step_zone_dialogue(StgRec *trigger) {
    s32 phase;

    phase = trigger->state;
    switch (phase) {
    case 0:
        if (D_80098A58 & 0x08000000) {
            break;
        }
        trigger->pos.x = (s32) ((u32) (u16) D_800B51C4[0] << 0x10) >> 0x19;
        trigger->pos.z = (s32) ((u32) (u16) D_800B51C8[0] << 0x10) >> 0x19;
        if (St0e_test_pos_in_zone_box(trigger, (trigger->f0C * 4) + St0e_prompt_zone_boxes) != 0) {
            trigger->state++;
            break;
        }
        trigger->f09 = 0;
        trigger->state = 0;
        break;
    case 1:
        func_80053A08(0, St0e_prompt_zone_message_ids[trigger->f0C]);
        D_800B526D |= 0x40;
        {
            u16 *used_zones = &D_800C1C84;
            *used_zones |= (u32) phase << trigger->f0C;
        }
        trigger->state++;
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            D_800B526D &= 0xBF;
            trigger->f09 = 0;
            trigger->state = 0;
        }
        break;
    }
}

/* Rechecks the player's trigger zone, requests its message in window 4,
 * and marks the zone used. Returns to zone scanning when the window closes. */
void St0e_step_zone_notice(StgRec *trigger) {
    s32 phase;

    phase = trigger->state;
    switch (phase) {
    case 0:
        if (D_80098A58 & 0x800000) {
            break;
        }
        trigger->pos.x = (s32) ((u32) (u16) D_800B51C4[0] << 0x10) >> 0x19;
        trigger->pos.z = (s32) ((u32) (u16) D_800B51C8[0] << 0x10) >> 0x19;
        if (St0e_test_pos_in_zone_box(trigger, (trigger->f0C * 4) + St0e_prompt_zone_boxes) != 0) {
            trigger->state++;
            break;
        }
        trigger->f09 = 0;
        trigger->state = 0;
        break;
    case 1:
        func_80053A08(4, St0e_prompt_zone_message_ids[trigger->f0C]);
        {
            u16 *used_zones = &D_800C1C84;
            *used_zones |= (u32) phase << trigger->f0C;
        }
        trigger->state++;
        break;
    case 2:
        if (!(D_80098A58 & 0x800000)) {
            trigger->f09 = 0;
            trigger->state = 0;
        }
        break;
    }
}

/* Returns 1 when (u16)((s8)pos.x - (s8)box[0]) < box[2] and (u16)((s8)pos.z - (s8)box[1]) < box[3], else 0 (box =
 * the 4-byte entry ent). */
s32 St0e_test_pos_in_zone_box(void *obj, void *ent) {
    /* PS1-layout: ent is a 4-byte entry of the box table St0e_prompt_zone_boxes (x, z, width, height) */
    StgRec *r = (StgRec *)obj;
    u8 *box = (u8 *)ent;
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
s32 St0e_trigger_unless_flags_604_to_606(StgRec *rec) {
    if (Sce_flag_test(0x604U) != 0) {
        if (Sce_flag_test(0x605U) != 0) {
            if (Sce_flag_test(0x606U) != 0) {
                return 0;
            }
        }
    }
    return 1;
}

/* The condition of Cardon prompt zones 0-4: St0e_select_prompt_zone calls St0e_prompt_zone_conditions[zone] and skips the zone on 0;
 * zone 5 uses St0e_trigger_unless_flags_604_to_606. Returns 1, so these five zones always pass this test (the
 * completed-zone mask and the scene flag of St0e_prompt_zone_flags still apply). */
s32 St0e_test_prompt_zone_always(StgRec *rec) {
    return 1;
}

/* For i from 0x1F down to 0: p = Pool_take_classE0_object_at(i); at the first non-NULL p sets its flag = 1 and kind = 0 and
 * stops. Then func_800319F4(hdr). */
void Stg_take_top_classE0_slot_and_free(ObjHdr *hdr) {
    s32 i = 0x1F;
    u8 *p;

    do {
        p = Pool_take_classE0_object_at(i);
        if (p != NULL) {
            ((ObjHdr *)p)->flag = 1;
            ((ObjHdr *)p)->kind = 0;
            break;
        }
    } while (--i >= 0);
    func_800319F4((u8 *)hdr);
}
