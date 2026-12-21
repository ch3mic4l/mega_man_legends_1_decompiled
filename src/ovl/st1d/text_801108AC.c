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
extern u32 St1d_watch_lists_by_stage[];
extern u8 St1d_watch_spawn_pairs[];
extern u8 Subcity_watch_first_spawn_id;
void Stg_watch_update(StgRec *rec);

/* The Stg_watch_init family (same asm, tools/families.py --extent; m7-extfam1 r1): also st13. */
/* The stage object's set-up (the stage's spawner): class 1, the two bytes at 0x1C/0x1D -1, the word at +0x14 from the table St1d_watch_lists_by_stage (by stage, then entry point) and the word at +0x18 zero;
 * the spawn-list pair St1d_watch_spawn_pairs is ended (-1, 0xFF); for the stages 0, 9, 14, 19, 20, 26 and 29 a scenario flag is cleared first (0x630, 0x610, 0x610, 0x620, 0x609, 0x605, 0x604); then f08 = 1 and
 * the first step Stg_watch_update runs. */
void Stg_watch_init(StgRec *obj) {
    StgWatchArea *watch = (StgWatchArea *)((u8 *)obj + 0x14); /* PS1-layout: the watch record's own fields (stgwatch.h) */
    u32 start;

    obj->f00 = 1;
    watch->f09 = -1;
    watch->key = -1;
    start = PS1_P(u32, St1d_watch_lists_by_stage[Game_stage[0]])[D_800C1B61[0]];
    STG_SET_HALF_PAIR(obj->pos.z, obj->pos.w, 0, 0);
    STG_SET_HALF_PAIR_WORD(obj->pos.x, obj->pos.y, start);
    *(s8 *)St1d_watch_spawn_pairs = -1;
    Subcity_watch_first_spawn_id = 0xFF;
    switch (Game_stage[0]) {
    case STAGE_OPENING_RUIN:
        Sce_flag_clear(0x630);
        break;
    case STAGE_RUINS:
        Sce_flag_clear(0x610);
        break;
    case STAGE_CARDON_RUINS:
        Sce_flag_clear(0x610);
        break;
    case STAGE_CLOZER_RUINS:
        Sce_flag_clear(0x620);
        break;
    case STAGE_LAKE_RUINS:
        Sce_flag_clear(0x609);
        break;
    case STAGE_MAIN_GATE:
        Sce_flag_clear(0x605);
        break;
    case STAGE_SUB_CITY:
        Sce_flag_clear(0x604);
        break;
    }
    obj->f08 = 1;
    Stg_watch_update(obj);
}

/* MATCHING since m7-fableswarm1 (FUNCTIONAL before); its functest is kept (src/pc/functest/st00_Stg_watch_update.c, its third unit). */
extern u32 Pool_class20_in_use, Pool_class60_in_use, Pool_classE0_in_use;
extern u32 Pool_class40_in_use[]; /* declared again below */
extern u32 St1d_watch_previous_pool_40_mask, St1d_watch_previous_pool_20_mask, St1d_watch_previous_pool_60_mask, St1d_watch_previous_pool_E0_mask;
void Sce_flag_set(u32);

/* The same function as st00's Stg_watch_update and st13's Stg_watch_update (identical asm under masking of the relocations; include/ovl/stgwatch.h). Walks the record's watch list (StgWatchArea `list`, the word +0x14; entries StgWatch up to the one whose first halfword is -1) with the pairs of bytes St1d_watch_spawn_pairs
 * (a slot number of the entry's targets, a code; the list ends at a code of 0xFF, the first code is Subcity_watch_first_spawn_id, which is 0xFF for an empty list):
 *   - an entry whose key is the area's `key` (the record's signed byte +0x1C): for each pair whose code names one of the four pad classes and whose bit changed
 *     (set in the copy and different now: the bit 31 - (code & 0x1F)), the flag number at +0x14 of the entry's target record `slot` is set (Sce_flag_set);
 *   - another entry, when the player's cell is inside its box ((x >> 9) - x0 below w, same for z): the area's `current` (the record's word +0x18) = the entry's address and
 *     its byte +8 = 2 and, unless byte +0x1C is -1 or Subcity_watch_first_spawn_id is 0xFF, for each pair of a class: the object Nearobj_lookup_id(code) is
 *     set to state 2 and its handler called, or, when the bit changed, the flag set as above. The handler is picked from the scratchpad tables
 *     0x58 / 0x5C (by the object's bytes +2 and +4), 0x60 and 0x6C (by +2) for the classes 0x20, 0x40, 0x60 and 0xE0.
 * At the end the four pad words are copied to their copies. */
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
                work_a = (Player_work_pos[0] >> 9) - ent->x;
                work_b = (D_800B51C8[0] >> 9) - ent->z;
                if (work_a < ent->w && work_b < ent->h) {
                    if (key != -1 && (slot = St1d_watch_spawn_pairs, Subcity_watch_first_spawn_id != 0xFF)) {
                        code = slot + 1; /* PS1-layout: a pair is two bytes (slot, code); `code` walks the code bytes */
                        do {
                            switch (Pool_class_of_id(*code)) {
                            case 0x20: {
                                StgRec *object = (StgRec *)Nearobj_lookup_id(*code);

                                work_b = (Pool_class20_in_use ^ St1d_watch_previous_pool_20_mask) & St1d_watch_previous_pool_20_mask;
                                work_a = *code & 0x1F;
                                if ((work_b & ((1u << 31) >> work_a)) != 0) {
                                    code += 2;
                                    Sce_flag_set(*(u32 *)(PS1_P(u8, ent->targets) + (s8)*slot * 24 + 0x14));
                                    break;
                                }
                                object->f08 = 2;
                                PS1_FN(ObjCall, PS1_P(u32, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)))[object->f02])[object->f04])((ObjHdr *)object);
                                code += 2;
                                break;
                            }
                            case 0x40: {
                                StgRec *object = (StgRec *)Nearobj_lookup_id(*code);

                                work_b = (Pool_class40_in_use[0] ^ St1d_watch_previous_pool_40_mask) & St1d_watch_previous_pool_40_mask;
                                work_a = *code & 0x1F;
                                if ((work_b & ((1u << 31) >> work_a)) != 0) {
                                    code += 2;
                                    Sce_flag_set(*(u32 *)(PS1_P(u8, ent->targets) + (s8)*slot * 24 + 0x14));
                                    break;
                                }
                                object->f08 = 2;
                                PS1_FN(ObjCall, PS1_P(u32, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)))[object->f02])[object->f04])((ObjHdr *)object);
                                code += 2;
                                break;
                            }
                            case 0x60: {
                                StgRec *object = (StgRec *)Nearobj_lookup_id(*code);

                                work_b = (Pool_class60_in_use ^ St1d_watch_previous_pool_60_mask) & St1d_watch_previous_pool_60_mask;
                                work_a = *code & 0x1F;
                                if ((work_b & ((1u << 31) >> work_a)) != 0) {
                                    code += 2;
                                    Sce_flag_set(*(u32 *)(PS1_P(u8, ent->targets) + (s8)*slot * 24 + 0x14));
                                    break;
                                }
                                object->f08 = 2;
                                PS1_FN(ObjCall, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)))[object->f02])((ObjHdr *)object);
                                code += 2;
                                break;
                            }
                            case 0xE0: {
                                StgRec *object = (StgRec *)Nearobj_lookup_id(*code);

                                work_b = (Pool_classE0_in_use ^ St1d_watch_previous_pool_E0_mask) & St1d_watch_previous_pool_E0_mask;
                                work_a = *code & 0x1F;
                                if ((work_b & ((1u << 31) >> work_a)) != 0) {
                                    code += 2;
                                    Sce_flag_set(*(u32 *)(PS1_P(u8, ent->targets) + (s8)*slot * 24 + 0x14));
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
            } else if (slot = St1d_watch_spawn_pairs, Subcity_watch_first_spawn_id != 0xFF) {
                code = slot + 1; /* PS1-layout: as above */
                do {
                    switch (Pool_class_of_id(*code)) {
                    case 0x20:
                        work_b = (Pool_class20_in_use ^ St1d_watch_previous_pool_20_mask) & St1d_watch_previous_pool_20_mask;
                        work_a = *code & 0x1F;
                        if ((work_b & ((1u << 31) >> work_a)) != 0) {
                            Sce_flag_set(*(u32 *)(PS1_P(u8, ent->targets) + (s8)*slot * 24 + 0x14));
                        }
                        code += 2;
                        break;
                    case 0x40:
                        work_b = (Pool_class40_in_use[0] ^ St1d_watch_previous_pool_40_mask) & St1d_watch_previous_pool_40_mask;
                        work_a = *code & 0x1F;
                        if ((work_b & ((1u << 31) >> work_a)) != 0) {
                            Sce_flag_set(*(u32 *)(PS1_P(u8, ent->targets) + (s8)*slot * 24 + 0x14));
                        }
                        code += 2;
                        break;
                    case 0x60:
                        work_b = (Pool_class60_in_use ^ St1d_watch_previous_pool_60_mask) & St1d_watch_previous_pool_60_mask;
                        work_a = *code & 0x1F;
                        if ((work_b & ((1u << 31) >> work_a)) != 0) {
                            Sce_flag_set(*(u32 *)(PS1_P(u8, ent->targets) + (s8)*slot * 24 + 0x14));
                        }
                        code += 2;
                        break;
                    case 0xE0:
                        work_b = (Pool_classE0_in_use ^ St1d_watch_previous_pool_E0_mask) & St1d_watch_previous_pool_E0_mask;
                        work_a = *code & 0x1F;
                        if ((work_b & ((1u << 31) >> work_a)) != 0) {
                            Sce_flag_set(*(u32 *)(PS1_P(u8, ent->targets) + (s8)*slot * 24 + 0x14));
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
    St1d_watch_previous_pool_20_mask = Pool_class20_in_use;
    St1d_watch_previous_pool_40_mask = Pool_class40_in_use[0];
    St1d_watch_previous_pool_60_mask = Pool_class60_in_use;
    St1d_watch_previous_pool_E0_mask = Pool_classE0_in_use;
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
/* Walks the spawn list whose header address is the word at +0x18 (entries at hdr->list), from
 * the first entry to the one with id -1. For each entry whose scene flag is clear
 * (Sce_flag_test(e->flag) == 0), the class e->cls 0x20, 0x40, 0x60 or 0xE0 takes an object from
 * Pool_take_class20_actor, Pool_take_class40_actor, Pool_take_class60_actor or Pool_take_classE0_object; when that is nonzero it is
 * filled from the entry (id, b2, b3, w8, the position, and b4, b5 for 0x20 and 0x40) and the
 * pair (entry index i, the object's byte 1) is appended to St1d_watch_spawn_pairs. Other classes are
 * skipped; i counts every entry. After the loop the pair list is ended with -1, 0xFF, the record
 * bytes at +0x1C and +0x1D are set from hdr->h2 and hdr->h0, and f08 = 1.
 * Slot 2 of the watch record's state table St1d_watch_handlers (indexed by f08; slot 1 Stg_watch_update). */
void Stg_watch_spawn_list(StgRec *rec) {
    /* PS1-layout: the word +0x18 and the bytes 0x1C and 0x1D of the record */
    s32 i = 0;
    StgSpawnHdr *hdr = PS1_P(StgSpawnHdr, *(u32 *)((u8 *)rec + 0x18)); /* PS1-layout: a word inside pos */
    StgSpawnEnt *e = PS1_P(StgSpawnEnt, hdr->list);
    u8 *pair = St1d_watch_spawn_pairs;
    u8 *w = (u8 *)rec + 0x14;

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
                    u8 *o = Pool_take_class60_actor();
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
    w[8] = hdr->h2; /* PS1-layout: record +0x1C: the byte at the start of f1C */
    PS1_ORDER();
    w[9] = hdr->h0; /* PS1-layout: record +0x1D: a byte inside f1C */
    rec->f08 = 1;
}

void Stg_spawn_pass(void);

/* Script 0xFF runs the row spawn pass and releases this object.
 * Other scripts enable the object on its first tick and color it
 * from the player's yaw. The u16 heading cast is needed for the match. */
void Subcity_step_spawn_rows_or_facing_tint(ObjHdr *object) {
    if (((StgRec *)object)->f03 == 0xFF) {
        Stg_spawn_pass();
        Pool_defer_classE0_free((u8 *)object);
    } else {
        if (((StgRec *)object)->f08 == 0) {
            ((StgRec *)object)->f00 |= 2;
            ((StgRec *)object)->f08++;
        }
        if ((u32)((u16)D_800B5206[0] - 0x3AC) >= 0x8A9) {
            ((StgRec *)object)->f40 = 0x2404040;
        } else {
            ((StgRec *)object)->f40 = 0x808080;
        }
    }
}

extern StgSpawnMap Subcity_spawn_maps[];
extern StgSpawnTurn Subcity_spawn_turn_offsets[]; /* unsized: the code indexes it by the kind byte's low nibble without a bound (game data uses 0..3) */
extern u8 D_800C1B8E[];

/* Run by Subcity_step_spawn_rows_or_facing_tint (script 0xFF). When Subcity_spawn_maps has an entry for Game_stage[0] / [1], walks the scratchpad tile window and,
 * for each tile whose node key a row of that entry's spawn list matches, makes two class-0x34 objects (Pool_take_classE0_object) at the tile's IDX position
 * plus the row's offsets and the turn's offsets (Subcity_spawn_turn_offsets), turned f0C quarters about Y. D_800C1B8E counts the matched rows (the count goes into f0D).
 * The same loop as st0e and st1a Stg_spawn_pass (include/ovl/stgspawnpass.h). */
void Stg_spawn_pass(void) {
    s32 row;
    StgRec *obj;
    StgPos tile_pos; /* the tile's IDX position, copied here and never read (the original's dead 8-byte copy to the stack at sp+0x10) */
    s32 found = 0;
    s32 map;
    s32 x0, x1, y0, y1, x, y, which, count, tile_index;
    u32 node_key;
    StgSpawnRow *rows = PS1_P(StgSpawnRow, Subcity_spawn_maps[0].rows);

    for (map = 0; Subcity_spawn_maps[map].stage != 0xFF; map++) {
        if (Game_stage[0] == Subcity_spawn_maps[map].stage && Game_stage[1] == Subcity_spawn_maps[map].entry) {
            rows = PS1_P(StgSpawnRow, Subcity_spawn_maps[map].rows);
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
                        if (rows[row].key == node_key) {
                            for (which = 0; which < 2; which++) {
                                obj = (StgRec *)Pool_take_classE0_object();
                                if (obj != NULL) {
                                    obj->f00 = 5;
                                    obj->f02 = 0x34;
                                    obj->f03 = rows[row].kind[which] >> 4;
                                    Table_lookup_entry_stage((u8 *)obj, (u8 *)obj + 3); /* PS1-layout: the address of f03 as a byte pointer */
                                    obj->f0C = rows[row].kind[which] & 0xF;
                                    obj->f0D = count;
                                    tile_pos = IDX_TILES[tile_index].tile.pos;
                                    obj->f38.x = IDX_TILES[tile_index].rec.a + rows[row].dx + Subcity_spawn_turn_offsets[obj->f0C].dx;
                                    obj->f38.z = Subcity_spawn_turn_offsets[obj->f0C].dz + (IDX_TILES[tile_index].rec.c + rows[row].dz);
                                    obj->f38.y = IDX_TILES[tile_index].rec.b + rows[row].dy;
                                    STG_SET_HALF_PAIR(obj->pos.z, obj->pos.w, 0x1000, 0);
                                    obj->f1C = 0;
                                    obj->f20 = 0x1000;
                                    obj->f24 = 0;
                                    obj->f28 = 0x1000;
                                    RotMatrixY((u32)(s32)obj->f0C << 10, (MATRIX *)((u8 *)obj + 0x18) /* PS1-layout */);
                                    STG_SET_HALF_PAIR(obj->vel_x, obj->vel_y, tile_index, 0);
                                    obj->f2C = IDX_TILES[tile_index].rec.node;
                                    obj->f30 = Stage_hed_find_node(rows[row].head);
                                }
                            }
                            count++;
                            D_800C1B8E[0]++;
                        }
                        row++;
                    } while (rows[row].head != 0);
                }
            }
        }
    }
}

void Stg_spawn_pass_nodes(void);

/* Script 1 runs the node spawn pass and releases this object.
 * Otherwise runs its state handler and colors it from player yaw
 * relative to the object's quarter turn. */
void Subcity_step_spawn_nodes_or_facing_tint(ObjHdr *object) {
    s32 heading_delta;
    s32 turn;

    if (((StgRec *)object)->f03 == 1) {
        Stg_spawn_pass_nodes();
        Pool_defer_classE0_free((u8 *)object);
    } else {
        PS1_FN(StgFn, Subcity_key_door_handlers[((StgRec *)object)->f08])((StgRec *)object);
        turn = ((StgRec *)object)->f0C;
        if (turn == 0) {
            if ((u32)((u16)D_800B5206[0] - 0x3AC) < 0x8A9) { /* the plain form without the (u16) differs in 1 line (formlint) */
                ((StgRec *)object)->f40 = 0x808080;
            } else {
                ((StgRec *)object)->f40 = 0x2404040;
            }
        } else {
            heading_delta = (D_800B5206[0] & 0xFFF) - (s32)((u32)turn << 10);
            if (heading_delta < 0)
                heading_delta = -heading_delta;
            if (heading_delta < 0x3AC) {
                ((StgRec *)object)->f40 = 0x2404040;
            } else {
                ((StgRec *)object)->f40 = 0x808080;
            }
        }
    }
}

extern u8 St1d_key_door_reach_box[];

/* Installs the key door's data and initial state. The outer door
 * starts with a short delay on streets whose clear flag is unset. */
void Subcity_init_key_door(StgRec *door) {
    u32 clear_flag = 0;

    door->f08 = 7;
    door->f10 = PS1_A(St1d_key_door_reach_box);
    door->f00 |= 2;
    if (door->f03 == 0) {
        switch (D_800C1B61[0]) {
        case 0:
        case 3:
            clear_flag = 0x66;
            break;
        case 1:
        case 4:
            clear_flag = 0x67;
            break;
        case 2:
        case 5:
            clear_flag = 0x68;
            break;
        }
        if (Sce_flag_test(clear_flag) != 0) {
            door->f0E = 0;
        } else {
            door->f0E = 0xA;
        }
    }
}


extern u32 Pool_class20_in_use;
extern u32 Pool_class40_in_use[];

/* The outer key door unlocks after its delay and the street's enemy
 * pools clear. Player interaction with the inner door sets flag 0x5F
 * and starts the key-room transfer. */
void Subcity_step_key_door(StgRec *door) {
    PL_WORK *player = (PL_WORK *)Player_work;
    u32 clear_flag = 0;
    s8 delay; /* s8: an s32 gives 17 differing lines (528 -> 524 B) */

    if ((s8)door->f0E == 0 && Pool_class20_in_use == 0 && Pool_class40_in_use[0] == 0) {
        switch (D_800C1B61[0]) {
        case 0:
            Sce_flag_set(0x616);
            break;
        case 1:
            Sce_flag_set(0x617);
            break;
        case 2:
            Sce_flag_set(0x618);
            break;
        }
    }
    if (door->f03 == 0) {
        switch (D_800C1B61[0]) {
        case 0:
        case 3:
            clear_flag = 0x66;
            break;
        case 1:
        case 4:
            clear_flag = 0x67;
            break;
        case 2:
        case 5:
            clear_flag = 0x68;
            break;
        }
        delay = door->f0E;
        if (delay == 0) {
            if ((Pool_class20_in_use == 0 && Pool_class40_in_use[0] == 0) || Sce_flag_test(clear_flag) != 0) {
                door->f08 = 3;
                door->f0B = 0x10;
                Sound_queue_command_at(0x105, &door->f38);
                Sce_flag_set(clear_flag);
                return;
            }
            if (player->f184 == PS1_A(door)) {
                player->f184 = 0;
                if (Sce_flag_test(0x65) == 0) {
                    Moji_start_stage_message(0, 2);
                    Sce_flag_set(0x65);
                }
            }
        } else {
            door->f0E = delay - 1;
        }
    } else if (player->f184 == PS1_A(door)) {
        player->f184 = 0;
        if ((player->fBD & 0x40) == 0) {
            player->fBD |= 0x40;
            Fade_start_task(0xA);
            Sce_flag_set(0x5F);
            door->f08 = 6;
            door->f09 = 0;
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
    obj->pos.z = (u32)obj->f0B << 8; /* the matrix entry m[0][0] at 0x18 (StgRec pos.z, s16 sh) */
    RotMatrixY((u32)(s32)obj->f0C << 10, (MATRIX *)((u8 *)obj + 0x18));
    obj->f0B = obj->f0B - 1;
    if (obj->f0B == 0) {
        Sound_key_off_voice(0x10);
        obj->f08 = obj->f08 + 1;
        obj->f00 = obj->f00 & 0xFD;
        PS1_P(IdxRecord, STAGE_IDX)[*(s32 *)((u8 *)obj + 0x44)].node = obj->f30; /* PS1-layout */
    }
}

/* Waits for the transfer flag set by the inner key door before
 * advancing the outer door's state. */
void Subcity_wait_key_door_transfer(StgRec *door) {
    if (Sce_flag_test(0x5F) != 0) {
        door->f08 =  (door->f08 + 1);
    }
}

/* Restores the saved key door node to its tile row and sets the
 * door's state to 2. */
void Subcity_restore_key_door_node(StgRec *door) {
    s32 tile_index = *(s32 *)((u8 *)door + 0x44); /* PS1-layout: +0x44 is a word over f44/f46 */

    ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[tile_index].node = door->f2C;
    door->f08 = 2;
}

/* f09 == 0: D_800C356C = 1, Stage_request_stage = 0x1D; with temp = D_800C1B61[0] * 10 the halfwords D_800C3560[0], D_800C3562[0], D_800C3564[0] and D_800C356A[0] are loaded from Subcity_reentry_x, Subcity_reentry_y, Subcity_reentry_z and Subcity_reentry_angle at offset temp, D_800C3571[0] = 0xFF, D_800C356D[0] = 0, D_800C3570[0] = 2, Stage_request_entry = Subcity_reentry_entry[temp], f09 += 1 and it returns. Otherwise, when D_800C356C is 2: D_800C356C = 3, Actor_work_clear(Player_work) and f08 = 2. */
/* PS1-layout: the signed selector advances each field address in ten-byte steps. */
/* FAKEMATCH(ps1-split, edited body): PS1_GET_BYTES_HALF reads the four aligned halfwords from byte data (R1, 2026-11-19). */
void Subcity_request_area_reentry(StgRec *rec) {
    s32 row_offset;

    if (rec->f09 == 0) {
        D_800C356C = 1;
        Stage_request_stage = 0x1D;
        row_offset = D_800C1B61[0] * 0xA;
        D_800C3560[0] = PS1_GET_BYTES_HALF(PS1_P(u8, PS1_A(Subcity_reentry_x) + (u32)row_offset));
        D_800C3562[0] = PS1_GET_BYTES_HALF(PS1_P(u8, PS1_A(Subcity_reentry_y) + (u32)row_offset));
        D_800C3564[0] = PS1_GET_BYTES_HALF(PS1_P(u8, PS1_A(Subcity_reentry_z) + (u32)row_offset));
        D_800C356A[0] = PS1_GET_BYTES_HALF(PS1_P(u8, PS1_A(Subcity_reentry_angle) + (u32)row_offset));
        Stage_request_entry = *PS1_P(u8, PS1_A(Subcity_reentry_entry) + (u32)row_offset);
        D_800C3571[0] = 0xFF;
        D_800C356D[0] = 0;
        D_800C3570[0] = 2;
        rec->f09 = rec->f09 + 1;
        return;
    }
    if (D_800C356C == 2) {
        D_800C356C += 1;
        Actor_work_clear(Player_work);
        rec->f08 = 2;
    }
}

/* Hands the record `rec` back to the 0x50-byte actor pool at Pool_classE0_records: one call of Pool_defer_classE0_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St1d_defer_classE0_free_1D4C(StgRec *rec) {
    Pool_defer_classE0_free((u8 *)rec);
}

/* Sets f08 = 1. */
/* Sets the mode byte f08 to 1. */
void Stg_set_mode_1(StgRec *rec) {
    rec->f08 = 1;
}

#ifdef NON_MATCHING
extern StgSpawnMap Subcity_node_spawn_maps[];
extern u32 Subcity_spawn_node_key;

/* FUNCTIONAL: equivalence checked against the asm by the functest (src/pc/functest/st1d_Stg_spawn_pass_nodes.c); not matched (docs/hard/hard-m7-cgen1h.md): this form (two written-out
 * groups, numeric STAGE_IDX tile reads, s8 done flags) is 32 differing lines, 1252 B against 1248, all but one only relocation names: group 1's `li` of match is not in the
 * branch delay slot. The word store over f44/f46 (tile index, 0) needs the computed-pair macro (2026-11-10, not written yet), so it cannot be MATCHING before that.
 * The spawn pass of the stage-object step Subcity_step_spawn_nodes_or_facing_tint (a variant of Stg_spawn_pass's tile walk): when the table Subcity_node_spawn_maps has an entry for the stage and entry point
 * (Game_stage[0], [1]), it walks the tiles of the scratchpad window and, for each tile index > 0, publishes the tile's node key in Subcity_spawn_node_key and looks at two groups of the
 * entry's rows (row 0 and row 1 of the list, 0x10 bytes each): a group that has not made an object yet and whose head word or key word equals Subcity_spawn_node_key makes two objects
 * (class 0x35, state 5) from its row and the row two places on (rows g, g + 2; f03 0 then 2). When the head word is the one that matched, the object's row first retargets
 * the tile: Subcity_spawn_node_key = the row's head word and the tile's node = Stage_hed_find_node(the row's key). Group 1 compares with Subcity_spawn_node_key as group 0 left it. Each object has
 * its turn f0C and f0D from the row's two kind bytes, a position from the tile plus the row's dx, dz (the y is the tile's), the matrix turned about Y by the turn, the tile index in f44, the tile's
 * node in f2C and Stage_hed_find_node(head) in f30. A group is done once one of its allocations succeeded. */
void Stg_spawn_pass_nodes(void) {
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

    for (mi = 0; Subcity_node_spawn_maps[mi].stage != 0xFF; mi++) {
        if (Game_stage[0] == Subcity_node_spawn_maps[mi].stage && Game_stage[1] == Subcity_node_spawn_maps[mi].entry) {
            list = PS1_P(StgSpawnRow, Subcity_node_spawn_maps[mi].rows);
            found = 1;
            break;
        }
    }
    if (found) {
        x0 = TILEWIN_X0;
        x1 = TILEWIN_X1;
        y0 = TILEWIN_Y0;
        y1 = TILEWIN_Y1;
        Sce_flag_clear(0x5F);
        for (y = y0; y < y1; y++) {
            for (x = x0; x < x1; x++) {
                cell = (PS1_P(s16, TILEWIN_MAP) + (x - x0))[(y - y0) * TILEWIN_WIDTH];
                if (cell > 0) {
                    Subcity_spawn_node_key = *PS1_P(u32, (*PS1_P(u32, STAGE_IDX + 8 + cell * 12)));
                    if (done0 == 0 && (list[0].head == Subcity_spawn_node_key || list[0].key == Subcity_spawn_node_key)) {
                        i = 0;
                        match = list[0].head == Subcity_spawn_node_key;
                        off = cell * 12;
                        for (; i < 4; i += 2) {
                            row = &list[i];
                            if (match) {
                                Subcity_spawn_node_key = row->head;
                                (*PS1_P(u32, STAGE_IDX + 8 + (off))) = Stage_hed_find_node(row->key);
                            }
                            o = (StgRec *)Pool_take_classE0_object();
                            if (o != NULL) {
                                done0 = 1;
                                o->f00 = 5;
                                o->f02 = 0x35;
                                if (i == 0)
                                    o->f03 = 0;
                                else
                                    o->f03 = 2;
                                o->f0D = row->kind[1];
                                Table_lookup_entry_stage((u8 *)o, (u8 *)o + 0xD); /* PS1-layout: the address of f0D as a byte pointer */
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
                                STG_SET_HALF_PAIR(o->vel_x, o->vel_y, cell, 0);
                                o->f2C = (*PS1_P(u32, STAGE_IDX + 8 + (off)));
                                o->f30 = Stage_hed_find_node(row->head);
                            }
                        }
                    }
                    if (done1 == 0 && (list[1].head == Subcity_spawn_node_key || list[1].key == Subcity_spawn_node_key)) {
                        i = 1;
                        match = list[1].head == Subcity_spawn_node_key;
                        off = cell * 12;
                        for (; i < 4; i += 2) {
                            row = &list[i];
                            if (match) {
                                Subcity_spawn_node_key = row->head;
                                (*PS1_P(u32, STAGE_IDX + 8 + (off))) = Stage_hed_find_node(row->key);
                            }
                            o = (StgRec *)Pool_take_classE0_object();
                            if (o != NULL) {
                                done1 = 1;
                                o->f00 = 5;
                                o->f02 = 0x35;
                                if (i == 1)
                                    o->f03 = 0;
                                else
                                    o->f03 = 2;
                                o->f0D = row->kind[1];
                                Table_lookup_entry_stage((u8 *)o, (u8 *)o + 0xD); /* PS1-layout: the address of f0D as a byte pointer */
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
                                STG_SET_HALF_PAIR(o->vel_x, o->vel_y, cell, 0);
                                o->f2C = (*PS1_P(u32, STAGE_IDX + 8 + (off)));
                                o->f30 = Stage_hed_find_node(row->head);
                            }
                        }
                    }
                }
            }
        }
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_801108AC", Stg_spawn_pass_nodes);
#endif

/* Runs the state handler of a stage record: calls the function that the table St1d_sprite_fx_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St1d_dispatch_sprite_fx(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St1d_sprite_fx_handlers[obj->f08])(obj);
}

INCLUDE_RODATA("asm/us/ovl/st1d/nonmatchings/text_801108AC", St1d_sprite_fx_kind_3_sizes);

INCLUDE_RODATA("asm/us/ovl/st1d/nonmatchings/text_801108AC", St1d_sprite_fx_kind_3_modes);

/* Init of an effect record: kind |= 2, then a switch on f3. Every case sets f14, f22 and f23, and returns. 0: f14 = 0x3D48000E, f22 = 0x40, f23 = 0x20, f24 = 0x30, f08 = 1, f18 = 0x2E808080, f0B = 3. 1: f24 = 1, f14 = 0x3D48000E, f08 = 2, f09 = 1, f22 = 0x40, f23 = 0x20, the halfword over f0A and f0B = 0, then by the signed byte f0C (f18, f26) = 0: (0x2E000080, 8), 1: (0x2E008000, 0x800), 2: (0x2E008080, 0x808). 2: f14 = 0x3D48000E, f22 = 0x40, f23 = 0x20, f18 = 0x2E000080, f08 = 3, f26 = 0x10, the halfword over f0A and f0B = 0, f24 = 0x28, f09 = f3. 3: f14 = 0x3D48002E, f22 = 0xE0, f23 = 0x60, f08 = 4, f09 = 0xC, the halfword over f0A and f0B = 0, f18 = 0x2E808080, f26 = 0; copies three bytes of each of St1d_sprite_fx_kind_3_sizes and St1d_sprite_fx_kind_3_modes into the rows tab[0..7] and tab[8..15], f24 = tab[f0C] and f0C = tab[f0C + 8] (f0C a signed byte, read twice), kind |= 0x20. 4: f14 = 0x3D08000E, f22 = 0xE0, f23 = 0x20, f08 = 3, f18 = 0x2E000080, f09 = 0, the halfword over f0A and f0B = 0, f26 = 0, f24 = 0x28, kind |= 0x20.
 * Slot 0 of the sprite effect's state table (by f08) St1d_sprite_fx_handlers. */
void Stg_sprite_fx_init(StgRec *rec) {
    StgFx *fx = (StgFx *)rec; /* called through a StgRec handler table; the effect-record view */
    s8 tab[16]; /* two 8-byte rows */
    s32 k;

    fx->flag |= 2;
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
        /* NEEDED: rec->f0C (StgRec, s8) in these three reads grows the body by 0x10 (m7-subrec120 743461cf21, red); kept raw */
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
        *(Row3 *)&tab[0] = St1d_sprite_fx_kind_3_sizes;
        *(Row3 *)&tab[8] = St1d_sprite_fx_kind_3_modes;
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
        fx->flag |= 0x20;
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
        fx->flag |= 0x20;
        return;
    }
}

/* Decrements f0B; at 0 calls Pool_release_small_effect(rec) and returns. Otherwise adds 0xFFDFDFE0 to the word at +0x18 and 8 to the halfword at +0x24.
 * Slot 1 of the sprite effect's state table (by f08) St1d_sprite_fx_handlers. */
void Stg_sprite_fx_fade_grow(StgRec *rec) {
    rec->f0B--;
    if (rec->f0B == 0) {
        Pool_release_small_effect((u8 *)rec);
        return;
    }
    ((StgFx *)rec)->f18 += 0xFFDFDFE0;
    ((StgRecPosHalves *)rec)->f24_lo += 8; /* PS1-layout */
}

/* Switch on f09 (signed). 2 and above return. 0: f09 = 1 and, by the signed byte f0C, (f18, f26) = 0: (0x2E000080, 8), 1: (0x2E008000, 0x800), 2: (0x2E008080, 0x808); then continues as 1. 1: with temp = the halfword f24, at or above 0x20 it sets f09 = 2, f24 = 0 and returns; otherwise f24 = temp + 6 and f18 += f26.
 * Slot 2 of the sprite effect's state table (by f08) St1d_sprite_fx_handlers. */
void Stg_sprite_fx_brighten(StgRec *h) {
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

/* When f24 is 0 or below, calls Pool_release_small_effect(rec) and returns. Otherwise f24 -= 8 and f18 -= f26.
 * Slot 3 of the sprite effect's state table (by f08) St1d_sprite_fx_handlers. */
void Stg_sprite_fx_fade_shrink(StgRec *h) {
    if (((StgFx *)h)->f24 <= 0) {
        Pool_release_small_effect((u8 *)h);
        return;
    }
    ((StgFx *)h)->f24 -= 8;
    ((StgFx *)h)->f18 -= ((StgFx *)h)->f26;
}

/* When f09 is 0, calls Pool_release_small_effect(rec) and returns. Otherwise adds 0xFFF5F5F6 to the word at +0x18 and f0C to the halfword at +0x24, and decrements f09.
 * Slot 4 of the sprite effect's state table (by f08) St1d_sprite_fx_handlers. */
void Stg_sprite_fx_fade_spread(StgRec *rec) {
    if (rec->f09 == 0) {
        Pool_release_small_effect((u8 *)rec);
        return;
    }
    ((StgFx *)rec)->f18 += 0xFFF5F5F6;
    ((StgRecPosHalves *)rec)->f24_lo += rec->f0C; /* PS1-layout */
    rec->f09--;
}

/* The animation record's per-frame step: its state table holds Stg_anim_start (0) and Stg_anim_update (1).
 * Runs the state handler of a stage record: calls the function that the table St1d_anim_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void Stg_anim_run(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St1d_anim_handlers[obj->f08])(obj);
}

extern u32 St1d_anim_scripts[];

/* Starts the animation script of the object (the script table St1d_anim_scripts, indexed by the script number script_id): the script address goes to both the first entry (script) and the current entry (entry),
 * the tick counter starts at 0 for the entry's duration, the current frame's image words are addressed from the entry's frame index (the first step of Stg_anim_advance, which then runs once; a non-zero result
 * hands the object to Pool_defer_classC0_free), and the state f08 becomes 1. (It takes the StgRec * of the dispatch type StgFn and works on its StgAnim view.) */
void Stg_anim_start(StgRec *obj) {
    /* The statement order is needed for the match: store the duration entry_ticks, read the script's first entry, then clear ticks_shown; clearing ticks_shown before the duration store gives 4 differing lines and 160 B instead of 156. */
    StgAnimCmd *cur, *first; /* the entry (for its duration) and the script's first entry (for its frame index): the same record read twice */
    ((StgAnim *)obj)->script = ((StgAnim *)obj)->entry = St1d_anim_scripts[((StgAnim *)obj)->script_id];
    cur = PS1_P(StgAnimCmd, ((StgAnim *)obj)->entry);
    ((StgAnim *)obj)->entry_ticks = cur->dur;
    first = PS1_P(StgAnimCmd, ((StgAnim *)obj)->script);
    ((StgAnim *)obj)->ticks_shown = 0;
    ((StgAnim *)obj)->cur_image = PS1_A(D_800AD168) + (first->lo + ((u32)first->hi << 8)) * 2;
    if (Stg_anim_advance((StgAnim *)obj)) {
        Pool_defer_classC0_free((u8 *)obj);
    }
    ((StgAnim *)obj)->mode = 1;
}

/* State 1 of the animation record (after Stg_anim_start): ticks, Stg_anim_advance at the end of an entry, the palette step.
 * Increments f0D; once f0C is below the signed f0D, a non-zero Stg_anim_advance(rec) calls Pool_defer_classC0_free(rec). Then Stg_anim_palette_step(rec). */
void Stg_anim_update(StgRec *rec) {
    rec->f0D++;
    if (rec->f0C < rec->f0D) {
        if (Stg_anim_advance((StgAnim *)rec)) {
            Pool_defer_classC0_free((u8 *)rec);
        }
    }
    Stg_anim_palette_step((StgAnim *)rec);
}

extern u16 St1d_anim_palette_bases[];
extern u16 Subcity_anim_palette_counts[];
extern u16 St1d_anim_palette_fades[];

/* Per-frame step of an animation slot (the same as st08 Stg_anim_palette_step, st17 and the other copies): the script number (byte +3) selects a row of three halfwords in St1d_anim_palette_bases: the index of the first
 * halfword of the slot's area in main's image-word table D_800AD168, the number of halfwords, and a blend flag. With the flag set every halfword of the image at the address
 * in +0x14 is blended toward the one at the address in +0x18: each 5-bit channel moves by ticks_shown of entry_ticks, and the result is stored with bit 15 set. With the flag clear
 * the halfwords at the address in +0x14 are copied into the area in blocks of 32 bytes (Memory_copy_blocks32), only when the tick ticks_shown is 0. */
/* FAKEMATCH(frame-pad): the unused frame local gives the original's 48 B frame (ra at sp+40, nothing else live in it); its frame siblings are in other overlays (refused 2026-11-04, 2026-11-07: same-file sibling only) */
void Stg_anim_palette_step(StgAnim *a) {
    /* unused frame slot shared with the sibling Stg_anim_palette_step functions (st00 sprite_palette_anim.c and the others): the same 48 B frame,
     * ra saved at sp+40 and nothing else live in it, so the original frame is 0x10 bytes larger than the live locals need (kept for the match) */
    s32 pad[4];
    s32 base = St1d_anim_palette_bases[a->script_id * 3];
    s32 fade = St1d_anim_palette_fades[a->script_id * 3];
    s32 n = Subcity_anim_palette_counts[a->script_id * 3];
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
        Memory_copy_blocks32(PS1_P(u8, a->prev_image), D_800AD168 + base * 2, n / 16);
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

/* Runs the state handler of a stage record: calls the function that the table Subcity_street_controller_states holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St1d_dispatch_subtype(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, Subcity_street_controller_states[obj->f08])(obj);
}

/* Calls Subcity_street_controller_kinds[f3](rec). */
void Stg_dispatch_subtype(StgRec *h) {
    StgFx *fx = (StgFx *)h;
    PS1_FN(StgFxFn, Subcity_street_controller_kinds[fx->f3])(fx);
}

/* Hands the record `rec` back to the 0x24-byte actor pool at Pool_classC0_records: one call of Pool_defer_classC0_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St1d_defer_record_24_free_2B90(StgRec *rec) {
    Pool_defer_classC0_free((u8 *)rec);
}
