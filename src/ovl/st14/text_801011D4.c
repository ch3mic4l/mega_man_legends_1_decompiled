/* DATA-OK: decompiled overlay code, not a data dump. The hex literals are record offsets, flag masks and instruction immediates read from the asm; the 1,024-literal limit is passed only because the file is long (2637+ lines of code). */
#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "ovl/stgspawnpass.h"
#include "ovl/stgrowspawn.h"
#include "ovl/stgsparkline.h"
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
#include "stage_id.h"
s32 Chase_step_toward_player(void *, u8 *);
void Stg_actor_reaction_turn_quarter(StgRec *arg0);
void St14_boss_enter_state_1(StgRec *arg0);
void Pool_defer_classC0_free(u8 *arg0);
void Pool_defer_class60_free(u8 *arg0);
void Pool_defer_class20_free(u8 *arg0);
void Pool_release_small_effect(u8 *arg0);
void Pool_defer_classE0_free(u8 *arg0);
extern u8 St14_pool_20_handler_rows[];
extern u8 St14_pool_40_handler_rows[];
extern u8 St14_pool_60_handlers[];
extern u8 St14_stage_effect_kind_handlers[];
extern u8 St14_pool_C0_handlers[];
extern u8 St14_pool_E0_handlers[];
void Stg_install_kind_handlers(void);
extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 St14_area_handler_rows[];
extern u8 D_800989F8[];
void Stg_area_row_handler_run(void);
void Stg_area_start_transition_0_on_flag_7B0_1(StgRec *arg0);
void Stg_area_start_transition_0_on_flag_7B0_2(StgRec *arg0);
extern u32 St14_scene_25_phases[];
void Stg_dispatch_f04(StgRec *arg0);
void St14_idle_scene_25_cue_01(StgHdlRec *h);
extern u32 St14_scene_1B_phases[];
void Stg_dispatch_f04_b(StgRec *arg0);
void St14_idle_scene_1B_cue_01(StgHdlRec *h);
void St14_cue_02_step_linked_actor_phases_3_4(StgHdlRec *h);
extern u32 St14_watch_handlers[];
void St14_dispatch_watch(ObjHdr *arg0);
extern u32 St14_watch_lists_by_stage[];
extern u8 St14_watch_spawn_pairs[];
extern u8 St14_watch_first_spawn_id;
extern s8 Game_stage[];
void Stg_watch_update(StgRec *arg0);

/* The Stg_watch_init family (same asm, tools/families.py --extent; m7-extfam1 r1): also st13. */
/* The set-up of the stage-watch record of stage 20's overlay (the same function as st13's Stg_watch_init and its five siblings, whose watch-list form
 * is in include/ovl/stgwatch.h): marks the record in use (f00 = 1), clears its two key bytes at +0x1C / +0x1D to -1, loads its first word from the per-stage
 * table St14_watch_lists_by_stage[Game_stage] indexed by the entry-point byte D_800C1B61, clears the next word, empties the list at St14_watch_spawn_pairs and starts the stage's
 * sound/event request through Sce_flag_clear (a number per stage: 0x630, 0x610, 0x620, 0x609, 0x605, 0x604), then goes to state 1 and runs Stg_watch_update. */
void Stg_watch_init(StgRec *rec) {
    u32 first;
    StgWatchArea *watch = (StgWatchArea *)((u8 *)rec + 0x14); /* PS1-layout */

    rec->f00 = 1;
    watch->f09 = -1;
    watch->key = -1;
    /* the table word is read before the +0x18 store, as the original does (a temporary kept for the match) */
    first = PS1_P(u32, St14_watch_lists_by_stage[Game_stage[0]])[D_800C1B61[0]];
    STG_SET_HALF_PAIR(rec->pos.z, rec->pos.w, 0, 0);
    STG_SET_HALF_PAIR_WORD(rec->pos.x, rec->pos.y, first);
    *(s8 *)St14_watch_spawn_pairs = -1;
    St14_watch_first_spawn_id = 0xFF;
    switch (Game_stage[0]) {
    case STAGE_OPENING_RUIN:
        Sce_flag_clear(0x630);
        break;
    case STAGE_RUINS: /* cases 9 and 14 keep separate identical bodies: grouping the labels changes the switch code and table */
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
    rec->f08 = 1;
    Stg_watch_update(rec);
}

/* MATCHING since m7-fableswarm1 (FUNCTIONAL before); its functest is kept (src/pc/functest/st00_Stg_watch_update.c, its sixth unit). */
extern u32 Pool_class20_in_use, Pool_class60_in_use, Pool_classE0_in_use;
extern u32 Pool_class40_in_use[];
extern u32 St14_watch_prev_class40_mask, St14_watch_prev_class20_mask, St14_watch_prev_class60_mask, St14_watch_prev_classE0_mask;

/* The same function as st00's Stg_watch_update, st13's Stg_watch_update, st1d's Stg_watch_update and st09's Stg_watch_update (identical asm under masking of the relocations; include/ovl/stgwatch.h). Walks the record's watch list (StgWatchArea `list`, the word +0x14; entries StgWatch up to the one whose first halfword is -1) with the pairs of bytes St14_watch_spawn_pairs
 * (a slot number of the entry's targets, a code; the list ends at a code of 0xFF, the first code is St14_watch_first_spawn_id, which is 0xFF for an empty list):
 *   - an entry whose key is the area's `key` (the record's signed byte +0x1C): for each pair whose code names one of the four pad classes and whose bit changed
 *     (set in the copy and different now: the bit 31 - (code & 0x1F)), the flag number at +0x14 of the entry's target record `slot` is set (Sce_flag_set);
 *   - another entry, when the player's cell is inside its box ((x >> 9) - x0 below w, same for z): the area's `current` (the record's word +0x18) = the entry's address and
 *     its byte +8 = 2 and, unless byte +0x1C is -1 or St14_watch_first_spawn_id is 0xFF, for each pair of a class: the object Nearobj_lookup_id(code) is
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
                    if (key != -1 && (slot = St14_watch_spawn_pairs, St14_watch_first_spawn_id != 0xFF)) {
                        code = slot + 1; /* PS1-layout: a pair is two bytes (slot, code); `code` walks the code bytes */
                        do {
                            switch (Pool_class_of_id(*code)) {
                            case 0x20: {
                                StgRec *object = (StgRec *)Nearobj_lookup_id(*code);

                                work_b = (Pool_class20_in_use ^ St14_watch_prev_class20_mask) & St14_watch_prev_class20_mask;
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

                                work_b = (Pool_class40_in_use[0] ^ St14_watch_prev_class40_mask) & St14_watch_prev_class40_mask;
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

                                work_b = (Pool_class60_in_use ^ St14_watch_prev_class60_mask) & St14_watch_prev_class60_mask;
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

                                work_b = (Pool_classE0_in_use ^ St14_watch_prev_classE0_mask) & St14_watch_prev_classE0_mask;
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
            } else if (slot = St14_watch_spawn_pairs, St14_watch_first_spawn_id != 0xFF) {
                code = slot + 1; /* PS1-layout: as above */
                do {
                    switch (Pool_class_of_id(*code)) {
                    case 0x20:
                        work_b = (Pool_class20_in_use ^ St14_watch_prev_class20_mask) & St14_watch_prev_class20_mask;
                        work_a = *code & 0x1F;
                        if ((work_b & ((1u << 31) >> work_a)) != 0) {
                            Sce_flag_set(*(u32 *)(PS1_P(u8, ent->targets) + (s8)*slot * 24 + 0x14));
                        }
                        code += 2;
                        break;
                    case 0x40:
                        work_b = (Pool_class40_in_use[0] ^ St14_watch_prev_class40_mask) & St14_watch_prev_class40_mask;
                        work_a = *code & 0x1F;
                        if ((work_b & ((1u << 31) >> work_a)) != 0) {
                            Sce_flag_set(*(u32 *)(PS1_P(u8, ent->targets) + (s8)*slot * 24 + 0x14));
                        }
                        code += 2;
                        break;
                    case 0x60:
                        work_b = (Pool_class60_in_use ^ St14_watch_prev_class60_mask) & St14_watch_prev_class60_mask;
                        work_a = *code & 0x1F;
                        if ((work_b & ((1u << 31) >> work_a)) != 0) {
                            Sce_flag_set(*(u32 *)(PS1_P(u8, ent->targets) + (s8)*slot * 24 + 0x14));
                        }
                        code += 2;
                        break;
                    case 0xE0:
                        work_b = (Pool_classE0_in_use ^ St14_watch_prev_classE0_mask) & St14_watch_prev_classE0_mask;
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
    St14_watch_prev_class20_mask = Pool_class20_in_use;
    St14_watch_prev_class40_mask = Pool_class40_in_use[0];
    St14_watch_prev_class60_mask = Pool_class60_in_use;
    St14_watch_prev_classE0_mask = Pool_classE0_in_use;
}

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
u8 *Pool_take_class20_actor(void);
u8 *Pool_take_class40_actor(void);
u8 *Pool_take_class60_actor(void);
u8 *Pool_take_classE0_object(void);
/* Walks the entry list of the header pointed to by the word at +0x18, until an entry with id == -1.
 * For each entry whose Sce_flag_test(flag) == 0, switch on its cls: 0x20 takes a slot from Pool_take_class20_actor, 0x40 from Pool_take_class40_actor, 0x60 from Pool_take_class60_actor, 0xE0 from Pool_take_classE0_object; when the slot is not NULL it is filled from the entry (the SPAWN_ macros, plus the halfwords at +0x1C, +0x1E, +0x20 for 0xE0).
 * Afterwards the next free pair of St14_watch_spawn_pairs (past the pairs written) = -1, 0xFF, the bytes at +0x1C and +0x1D = the header halfword fields h2 and h0, f08 = 1. */
void Stg_watch_spawn_list(StgRec *rec) {
    s32 i = 0;
    StgSpawnHdr *hdr = PS1_P(StgSpawnHdr, ((StgWatchArea *)((u8 *)rec + 0x14))->current); /* PS1-layout */
    StgSpawnEnt *e = PS1_P(StgSpawnEnt, hdr->list);
    u8 *pair = St14_watch_spawn_pairs;
    /* kept separate from the inline +0x14 load above so the prologue stays byte-identical (not folded in this comment-only sweep) */
    StgWatchArea *w = (StgWatchArea *)((u8 *)rec + 0x14); /* PS1-layout */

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
    w->key = hdr->h2;
    PS1_ORDER();
    w->f09 = hdr->h0;
    rec->f08 = 1;
}

extern u32 St14_spinning_object_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St14_spinning_object_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St14_dispatch_spinning_object(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St14_spinning_object_handlers[obj->f08])(obj);
}

extern u32 St14_spin_object_effects[];
void Table_lookup_entry_stage(u8 *, u8 *);

/* Init: f00 |= 6; Table_lookup_entry_stage(rec, rec + 3); f40 = 0x02808080; word +0x4C = 0.
 * If f03 == 0: 7 times Pool_take_small_effect(); a non-NULL slot is stored in St14_spin_object_effects[i] with bytes 0 = 1, 2 = 0x18, 3 = 0, 0xC = f01.
 * Then Pool_take_classE0_object(): a non-NULL slot gets bytes 0 = f00, 2 = f02, 3 = 1, 0xC..0xF = 0, 8++, halfwords at 0x38, 0x3A, 0x3C = f38.x, .y, .z, Table_lookup_entry_stage(slot, slot + 3), words 0x40 = 0x2C808080, 0x4C = 0; the record gets f0D++ and its word at +0x48 = the slot address. f08++. */
void Stg_spin_object_init(StgRec *rec) {
    u32 i;
    u8 *o;
    u8 *o2;

    rec->f00 |= 6;
    Table_lookup_entry_stage((u8 *)rec, (u8 *)rec + 3); /* PS1-layout: the sub-record at +3 */
    rec->f40 = 0x02808080;
    OW((u8 *)rec, 0x4C) = 0; /* PS1-layout */
    if (rec->f03 == 0) {
        i = 0;
        do {
            o = Pool_take_small_effect();
            if (o != NULL) {
                /* PS1-layout: the effect slot's bytes at 0, 2, 3 and 0xC */
                St14_spin_object_effects[i] = PS1_A(o);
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
        Table_lookup_entry_stage(o2, o2 + 3);
        OW(o2, 0x40) = 0x2C808080;
        OW(o2, 0x4C) = 0;
        o2[8]++;
        rec->f0D++;
        OW((u8 *)rec, 0x48) = PS1_A(o2); /* PS1-layout */
    }
    rec->f08++;
}

extern VECTOR St14_spin_object_scale_vector[];

/* fix.x, fix.z = 0; the words at pos2.x and pos2.z (halfwords x, y and z, w) = 0; fix2.x = 0; ang.z += 0x20; the word at pos.z = 0x1000 (z = 0x1000, w = 0); fix.y = fix.w = 0x1000; RotMatrixY(ang.z, matrix at +0x18); ScaleMatrix(matrix, St14_spin_object_scale_vector). */
void Stg_spin_object_turn_step(StgRec *h) {
    StgMove *r = (StgMove *)h;
    MATRIX *matrix;

    matrix = (MATRIX *)((u8 *)r + 0x18); /* PS1-layout */
    r->fix.x = 0;
    r->fix.z = 0;
    STG_SET_HALF_PAIR(r->pos2.x, r->pos2.y, 0, 0);
    STG_SET_HALF_PAIR(r->pos2.z, r->pos2.w, 0, 0);
    r->fix2.x = 0;
    r->ang.z = r->ang.z + 0x20;
    STG_SET_HALF_PAIR(r->pos.z, r->pos.w, 0x1000, 0);
    r->fix.y = 0x1000;
    r->fix.w = 0x1000;
    RotMatrixY(r->ang.z, matrix);
    ScaleMatrix(matrix, St14_spin_object_scale_vector);
}


/* Pool_defer_classE0_free(rec); if f0D != 0, Pool_defer_classE0_free on the record pointed to by the word at +0x48. Then Pool_release_small_effect on each of the 7 pointers St14_spin_object_effects[0..6]. */
void Stg_spin_object_release(StgRec *rec) {
    u32 i;

    Pool_defer_classE0_free((u8 *)rec);
    if (rec->f0D != 0) {
        Pool_defer_classE0_free(PS1_P(u8, *(u32 *)((u8 *)rec + 0x48))); /* PS1-layout */
    }
    i = 0;
    do {
        Pool_release_small_effect(PS1_P(u8, St14_spin_object_effects[i]));
        i++;
    } while (i < 7);
}

extern u32 St14_entry_and_switch_subtypes[];

/* Calls St14_entry_and_switch_subtypes[f3](rec). */
void Stg_dispatch_subtype(ObjHdr *h) {
    StgFx *fx = (StgFx *)h;
    PS1_FN(StgFxFn, St14_entry_and_switch_subtypes[fx->f3])(fx);
}

extern u32 St14_entry_object_states[];

/* Runs the state handler of a stage record: calls the function that the table St14_entry_object_states holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St14_dispatch_entry_object(StgFx *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St14_entry_object_states[obj->f08])(obj);
}

s32 Actor_end_check(u8 *);
extern s16 D_800C1CA4[];
extern s16 D_800C1CA6;
extern s16 D_800C1CA8;
extern s16 D_800C1CAA;
extern s32 St14_entry_object_ground_probe_vector[3];
extern u8 St14_entry_object_default_reach_box[];
extern u8 St14_entry_object_alternate_reach_box[];
void Stg_entry_object_step(StgRec *arg0);

/* Setup of a stage entry object (the same body as st0e Stg_init_entry_object and the twins in st13 and st14): sets the matrix at +0x18 to a scale of 0x1000, turns it by the
 * heading f0F (RotMatrixYXZ) and registers the object (Table_lookup_entry_stage). In the stages 0xE, 0x14 and 0x13 it either marks the object as used (f05 low nibble set, or the saved
 * flag D_800C1CA4 set: state 0, f38.y set to -0x181 or -1, f0E = 8) or, when the player stands on the object's x and z, puts the player at the object (position, saved
 * position, heading + 0x800), starts the effect Map_probe_floor with sound 0x176, sets f0E = 8, f09 = 2 and D_800C1CA4 = 1 (not when the player kind is already 3). In the other
 * stages it picks the table by the sign of f0F and applies the saved offsets D_800C1CAA, CA6 and CA8 to f38.y. The object is unidentified. */
/* PS1EXACT(M34/P4/D17/D7): The word at +0x28 writes matrix padding through the record view. Keep pad[4], the saved flag address and raw +0x2C pointer. */
void Stg_init_entry_object(StgRec *obj) {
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
    STG_SET_HALF_PAIR(obj->pos.z, obj->pos.w, 0x1000, 0);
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
    pl = (PL_WORK *)Player_work;
    p2c = (u8 *)obj + 0x2C; /* PS1-layout: f2C and the halfword at +0x32 */
    if (Game_stage[0] == STAGE_CARDON_RUINS) {
        Table_lookup_entry_stage((u8 *)obj, NULL);
    } else {
        Table_lookup_entry_stage((u8 *)obj, (u8 *)obj + 0xC); /* PS1-layout */
    }
    obj->f0B = obj->f0D;
    if (Game_stage[0] == STAGE_CARDON_RUINS || Game_stage[0] == STAGE_LAKE_RUINS || PS1_GET_BYTE_PAIR_HALF(Game_stage[0], D_800C1B61[0]) /* one lhu over the stage and the area */ == STAGE_AREA(STAGE_CLOZER_RUINS, 0)) {
        obj->f10 = (s32)PS1_A(St14_entry_object_default_reach_box);
        if ((obj->f05 & 0xF) != 0 || *(flag = D_800C1CA4) /* matching form: the address stays in a register for the store at the end of the success path */ != 0) {
            obj->f09 = 0;
            obj->state = 0;
            if (Game_stage[0] == STAGE_CARDON_RUINS) {
                obj->f38.y = -0x181;
            } else if (Game_stage[0] == STAGE_LAKE_RUINS) { /* matching form: the two stages keep separate arms; one test of both folds to a range test */
                obj->f38.y = -1;
            } else if (Game_stage[0] == STAGE_CLOZER_RUINS) {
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
                if (Actor_end_check((u8 *)pl) != 1 || pl->kind == 3) {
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
                *(u32 *)p2c = Map_probe_floor(pos, St14_entry_object_ground_probe_vector, 0, 0xFFFF);
                Sound_queue_command_at(0x176, (StgPos *)pos);
                *flag = 1;
            } else {
                obj->f09 = 0;
                obj->state = 0;
                if (Game_stage[0] == STAGE_CARDON_RUINS) {
                    obj->f38.y = -0x181;
                } else if (Game_stage[0] == STAGE_LAKE_RUINS) { /* matching form: separate arms, as above */
                    obj->f38.y = -1;
                } else if (Game_stage[0] == STAGE_CLOZER_RUINS) {
                    obj->f38.y = -1;
                }
                obj->f0E = 8;
                D_800C1CA4[0] = 1;
            }
        }
    } else {
        if ((s8)obj->f0F == 0) {
            obj->f10 = (s32)PS1_A(St14_entry_object_default_reach_box);
        } else {
            obj->f10 = (s32)PS1_A(St14_entry_object_alternate_reach_box);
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
    Stg_entry_object_step(obj);
}

void Hit_queue_test(u8 *, s32, s32, u32);
extern u32 St14_entry_object_phases[];

/* Calls St14_entry_object_phases[f09](rec), then Hit_queue_test(rec, 5, -1, 0). */
void Stg_entry_object_step(StgRec *rec) {
    PS1_FN(StgFn, St14_entry_object_phases[rec->f09])(rec);
    Hit_queue_test((u8 *)rec, 5, -1, 0);
}

/* Hands the record `rec` back to the 0x50-byte actor pool at Pool_classE0_records: one call of Pool_defer_classE0_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St14_defer_classE0_free_23C4(StgRec *rec) {
    Pool_defer_classE0_free((u8 *)rec);
}

extern u32 D_80098A58;
s32 Moji_start_stage_message(s32, s32);
/* Phase 0 of the entry object, a lift (St14_entry_object_phases[0], run by Stg_entry_object_step; phases 1 and 2 are
 * Stg_lift_slide_to_limit and Stg_lift_carry_player). Checks the bound player's heading against the gate heading.
 * Scene flags and the player's readiness govern the gate's use animation
 * and sounds. Some uses also save the player's position and change mode.
 * Same body as st13's Stg_entry_object_wait_player_use (tools/families.py). */
/* FAKEMATCH(D7, edited body): the &gate sub-record address (StgTurnGateRec form 2, 2026-11-18 19:45) is formed at entry and read once, for the heading, after the flag calls (D7, refused 2026-10-26 / 11-02). */
void Stg_entry_object_wait_player_use(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)Player_work;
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
                    Moji_start_stage_message(0, 0x13);
                    return;
                }
                if (obj->f05 == 0) {
                    Moji_start_stage_message(0, 0x17);
                    return;
                }
                if (Sce_flag_test(0x49) == 0) {
                    Moji_start_stage_message(0, 6);
                }
            }
        } else if (msg_flags >= 0) {
            if ((msg_flags & 0xFF) == 0) {
                if (Actor_end_check((u8 *)pl) == 0) {
                    return;
                }
                if (Game_stage[0] == STAGE_CARDON_RUINS || Game_stage[0] == STAGE_LAKE_RUINS || PS1_GET_BYTE_PAIR_HALF(Game_stage[0], D_800C1B61[0]) /* one lhu over the stage and the area */ == STAGE_AREA(STAGE_CLOZER_RUINS, 0)) {
                    obj->f09 = 1;
                    obj->f0D = -0x61;
                    dir = *(s8 *)&obj->f0E; /* matching form: the signed byte loaded into a local (a direct negate of the view loads it unsigned) */
                    obj->f0E = -dir;
                    Sound_queue_command_at(0x178, &obj->f38);
                    return;
                }
                if (Sce_flag_test(0x49) != 0) {
                    heading_sfx = 0x178;
                    if ((obj->f05 & 0xF) == 2) {
                        Actor_end_check((u8 *)pl);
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
                                Sound_queue_command_at(0x176, &obj->f38);
                                return;
                            }
                            obj->f0E = 0xC;
                            Sce_flag_set(0x6B);
                            Moji_start_stage_message(0, 0x13);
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
                    Sound_queue_command_at(heading_sfx, snd_pos);
                    return;
                }
            }
            pl->fBD &= 0xBF;
            obj->state = 0;
        }
    }
}

extern u8 D_800B526D;
/* A lift's slide: the object's y moves by f0E a frame; in stages 0xE, 0x14 and 0x13 for a fixed count (sound 0xA,
 * phase 3), elsewhere toward the limit f2C, where it clamps, frees the player (flag 0x40 of D_800B526D) and plays sound
 * 0x179. Also in st0e, st13. */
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
            Sound_queue_command_at(0x179, &obj->f38);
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
            Sound_queue_command_at(0x179, &obj->f38);
            obj->f05 = (obj->f05 & 0xF0) | 2;
            D_800C1CAA = 0;
        }
    }
}

void Actor_work_clear(u8 *);
extern u16 D_800B55EA;
extern s32 D_800B55DC;
extern s16 D_800B5206[];
/* A lift step: the object's y moves by f0E a frame toward the limit f2C, carrying the player (Player_work +0x43A, or
 * D_800B55EA in other stages); at the limit it frees the player (Actor_work_clear), clears its state and plays sound 0x177.
 * PS1-layout: Player_work +0x42C / +0x43A have no named fields, and the object's y is read and written as a plain halfword
 * at +0x3A (the named f38.y lets cc1 hoist the D_800B55EA load above the store; the halfword view keeps the original's order).
 * Also in st0e, st13. */
void Stg_lift_carry_player(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    u32 *p2c = &rec->f2C;
    s32 d;

    if (Game_stage[0] == STAGE_CARDON_RUINS || Game_stage[0] == STAGE_LAKE_RUINS || PS1_GET_BYTE_PAIR_HALF(Game_stage[0], D_800C1B61[0]) /* one lhu over the stage and the area */ == STAGE_AREA(STAGE_CLOZER_RUINS, 0)) {
        rec->f38.y += (s8)rec->f0E; /* (s8) needed: the step is signed; without it 35 lines differ, 676 -> 668 B */
        *(s32 *)((u8 *)pl + 0x42C) = (u32)(*(u16 *)((u8 *)pl + 0x43A) = *(u16 *)((u8 *)pl + 0x43A) + (s8)rec->f0E) << 16; /* PS1-layout */
        if (*(s16 *)((u8 *)rec + 0x3A) >= (s32)*p2c) { /* PS1-layout */
            Actor_work_clear((u8 *)pl);
            pl->fBD &= 0xBF;
            *(s16 *)((u8 *)rec + 0x3A) = *p2c; /* PS1-layout */
            rec->f09 = 0;
            rec->state = 0;
            Sound_queue_command_at(0x177, &rec->f38);
        }
    } else if (!(rec->f05 & 0xF0)) {
        /* (s8) needed: without it 35 lines differ, 676 -> 668 B */
        *(s16 *)((u8 *)rec + 0x3A) += (s8)rec->f0E; /* PS1-layout */
        PS1_RAM_REF(s32, D_800B55DC) = (u32)(PS1_RAM_REF(u16, D_800B55EA) += (s8)rec->f0E) << 16;
        if (*(s16 *)((u8 *)rec + 0x3A) >= (s32)*p2c) { /* PS1-layout */
            Actor_work_clear((u8 *)pl);
            rec->f09 = 0;
            PS1_RAM_REF(u8, D_800B526D) &= 0xBF;
            rec->state = 0;
            rec->f05 = (rec->f05 & 0xF0) | 1;
            Sound_queue_command_at(0x177, &rec->f38);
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
            Actor_work_clear((u8 *)pl);
            rec->f09 = 0;
            PS1_RAM_REF(u8, D_800B526D) &= 0xBF;
            rec->state = 0;
            D_800C1CAA = *(u16 *)((u8 *)rec + 0x3A); /* PS1-layout */
            rec->f05 = (rec->f05 & 0xF0) | 1;
            Sound_queue_command_at(0x177, &rec->f38);
        }
    }
}

/* The request record at Stage_request (PS1-layout, the same bytes as st0d's St0dReq). */
typedef struct {
    u8 pad00[0x15];
    s8 b15;      /* 0x15, D_800C356D */
    u8 pad16[0x2];
    u8 b18;      /* 0x18, D_800C3570 */
    u8 b19;      /* 0x19, D_800C3571 */
} St13Req;
PS1_LAYOUT(St13Req, 0x1A);
extern u8 Stage_request[];
extern s8 D_800C356C;
extern s16 D_800C3560[];
extern s16 D_800C3562[];
extern s16 D_800C3564[];
extern s16 D_800C356A[];
/* Plays sound 0x179 and loads a fixed camera entry (D_800C3560..D_800C3571, D_800C356C = 1) chosen by the stage, then
 * f09++. Also in st0e, st13. */
void Stg_set_camera_by_stage(StgRec *rec) {
    St13Req *req = (St13Req *)Stage_request;

    D_800C356C = 1;
    Sound_queue_command_at(0x179, &rec->f38);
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

extern s16 Fade_timer[];
/* If D_800C356C == 2 and Fade_timer[0] == 0: D_800C356C++, Actor_work_clear(Player_work). */
void Stg_entry_object_wait_camera_reset_player(StgRec *rec) {
    if (D_800C356C == 2 && Fade_timer[0] == 0) {
        D_800C356C += 1;
        Actor_work_clear(Player_work);
    }
}

/* If D_80098A58 & 0x08000000 is clear: f0E = 4, f09 = 2, Sound_queue_command_at(0x176, &f38), Moji_start_stage_message(0, 0x1B). */
void Stg_entry_object_wait_text_start_carry(StgRec *rec) {
    if (!(D_80098A58 & 0x08000000)) {
        rec->f0E = 4;
        rec->f09 = 2;
        Sound_queue_command_at(0x176, &rec->f38);
        Moji_start_stage_message(0, 0x1B);
    }
}

extern u32 St14_burst_object_states[];

/* Runs the state handler of a stage record: calls the function that the table St14_burst_object_states holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St14_dispatch_burst_object(StgFx *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St14_burst_object_states[obj->f08])(obj);
}

void Stg_dispatch_held_burst_phase(StgRec *arg0);
/* Init: the matrix at +0x18 gets 0x1000 in the words at +0x18, +0x20, +0x28 and 0 in the words at +0x1C, +0x24, +0x2C, +0x30, +0x34; the halfwords at +0x30, +0x32, +0x34 = 0; byte 0 |= 6.
 * RotMatrixYXZ(vector at +0x30, matrix at +0x18); Table_lookup_entry_stage(rec, rec + 3); f08 = 1, f09 = 0; word +0x40 = 0x2C808080; Stg_dispatch_held_burst_phase(rec). */
void Stg_burst_object_init(StgRec *r) {
    u8 *b = (u8 *)r; /* PS1-layout */
    /* PS1-layout: identity matrix at +0x18..+0x34, angles at +0x30..+0x34,
     * state bytes +8/+9 and colour word +0x40 in the enclosing record. */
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
    RotMatrixYXZ((SVECTOR *)(b + 0x30) /* PS1-layout */, (MATRIX *)(b + 0x18) /* PS1-layout */);
    Table_lookup_entry_stage(b, b + 3 /* PS1-layout: record flags byte +3 */);
    *(u8 *)(b + 8) = 1;
    *(u8 *)(b + 9) = 0;
    *(u32 *)(b + 0x40) = 0x2C808080;
    Stg_dispatch_held_burst_phase(r);
}

extern u32 St14_held_burst_phases[];

/* Runs the state handler of a stage record: calls the function that the table St14_held_burst_phases holds at the record's byte f09 (offset 0x09), with the record as its argument. */
void Stg_dispatch_held_burst_phase(StgRec *obj) {
    PS1_FN(StgFn, St14_held_burst_phases[obj->f09])(obj);
}

/* Hands the record `rec` back to the 0x50-byte actor pool at Pool_classE0_records: one call of Pool_defer_classE0_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St14_defer_classE0_free_2EC4(StgRec *rec) {
    Pool_defer_classE0_free((u8 *)rec);
}

extern s8 Player_work_carry;
extern u32 Player_work_carry_addr;
/* If Player_work_carry != 0 and Player_work_carry_addr equals this record's address: f09 = 1, f03 = 2, Sound_queue_command_at(0x113, &f38), Table_lookup_entry_stage(rec, &f03), f0D = 0x1E. Always Hit_queue_test(rec, 5, -1, 0). */
void Stg_burst_object_wait_hold(StgRec *rec) {
    if (Player_work_carry != 0) {
        if (Player_work_carry_addr == PS1_A(rec)) {
            rec->f09 = 1;
            rec->f03 = 2;
            Sound_queue_command_at(0x113, &rec->f38);
            Table_lookup_entry_stage((u8 *)rec, &rec->f03);
            rec->f0D = 0x1E;
        }
    }
    Hit_queue_test((u8 *)rec, 5, -1, 0);
}

void St14_stop_at_crossing_fx_tail(s32, s32, s32, void *);
void Contact_clear_carry_links(s32 arg0);
/* After the f0D delay, 16 calls of overlay-local St14_stop_at_crossing_fx_tail(0, kind, 1, &p) (a stale instruction tail: the PC
 * build stops there) on a square around a point 0x301 above the object, Contact_clear_carry_links, scene flag 0x60C when f05
 * is set; then f08 = 2 and sound 0x114. Same body as st0e Stg_spawn_burst_square_and_finish and st13 St13_call_stale_tail_at_square_offsets. */
void St14_call_stale_tail_at_square_offsets(StgRec *rec) {
    StgPos p;

    if (rec->f0D != 0) {
        rec->f0D--;
        Hit_queue_test((u8 *)rec, 5, -1, 0);
        return;
    }
    p = rec->f38;
    p.y -= 0x301;
    p.x -= 0x3E;
    p.z -= 0x3E;
    St14_stop_at_crossing_fx_tail(0, 4, 1, &p);
    p.x -= 0x3E;
    p.z -= 0x3E;
    St14_stop_at_crossing_fx_tail(0, 5, 1, &p);
    p.x -= 0x3E;
    St14_stop_at_crossing_fx_tail(0, 6, 1, &p);
    p.x -= 0x3E;
    St14_stop_at_crossing_fx_tail(0, 6, 1, &p);

    p.x = rec->f38.x;
    p.z = rec->f38.z;
    p.x += 0x3E;
    p.z += 0x3E;
    St14_stop_at_crossing_fx_tail(0, 6, 1, &p);
    p.x += 0x3E;
    p.z += 0x3E;
    St14_stop_at_crossing_fx_tail(0, 5, 1, &p);
    p.x += 0x3E;
    St14_stop_at_crossing_fx_tail(0, 4, 1, &p);
    p.x += 0x3E;
    St14_stop_at_crossing_fx_tail(0, 6, 1, &p);

    p.x = rec->f38.x;
    p.z = rec->f38.z;
    p.x -= 0x3E;
    p.z += 0x3E;
    St14_stop_at_crossing_fx_tail(0, 5, 1, &p);
    p.x -= 0x3E;
    p.z += 0x3E;
    St14_stop_at_crossing_fx_tail(0, 6, 1, &p);
    p.x -= 0x3E;
    St14_stop_at_crossing_fx_tail(0, 6, 1, &p);
    p.x -= 0x3E;
    St14_stop_at_crossing_fx_tail(0, 4, 1, &p);

    p.x = rec->f38.x;
    p.z = rec->f38.z;
    p.x += 0x3E;
    p.z -= 0x3E;
    St14_stop_at_crossing_fx_tail(0, 6, 1, &p);
    p.x += 0x3E;
    p.z -= 0x3E;
    St14_stop_at_crossing_fx_tail(0, 4, 1, &p);
    p.x += 0x3E;
    St14_stop_at_crossing_fx_tail(0, 5, 1, &p);
    p.x += 0x3E;
    St14_stop_at_crossing_fx_tail(0, 4, 1, &p);

    Contact_clear_carry_links((s32)PS1_A(rec));
    if (rec->f05 != 0) {
        Sce_flag_set(0x60CU);
    }
    rec->f08 = 2;
    Sound_queue_command_at(0x114, &rec->f38);
}


/* Runs the state handler of a stage record: calls the function that the table St14_burst_object_states holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St14_dispatch_burst_object_b(StgFx *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St14_burst_object_states[obj->f08])(obj);
}

/* St14_entry_and_switch_subtypes[f03], slot 3, between the burst and player-contact dispatchers. This slot returns without changing the record. */
void St14_idle_entry_and_switch_subtype_3(StgFx *unused) {}

extern u32 St14_player_contact_states[];

/* Per-frame step of an effect record (StgFx): runs the state handler St14_player_contact_states[f08], then builds the matrix at +0x18 from the
 * rotation at +0x30 and scales it by 0x1000 (unit scale). */
void Stg_player_contact_frame_update(StgFx *fx) {
    VECTOR scale;
    MATRIX *mat;

    PS1_FN(StgFxFn, St14_player_contact_states[fx->f08])(fx);
    mat = (MATRIX *)((u8 *)fx + 0x18) /* PS1-layout */;
    RotMatrixYXZ((SVECTOR *)((u8 *)fx + 0x30) /* PS1-layout */, mat);
    scale.vx = 0x1000;
    scale.vy = 0x1000;
    scale.vz = 0x1000;
    ScaleMatrix(mat, &scale);
}

s32 Map_tile_in_stage_rect(s32 arg0, s16 *arg1);
/* Clears the halfwords at +0x30..+0x34, ORs 6 into f00 (bits 1 and 2), calls Table_lookup_entry_stage with &f03, sets f08 = 1, f40 = 0x2C808080,
 * f0D = 0x28, f09 = 0 and f0E = 0x78, then calls Stage_idx_swap_node(Map_tile_in_stage_rect(2, tile_pos), key) with a fixed map coordinate and HED key
 * chosen by f0C (0: key 0x61302, otherwise 0x61402). */
void Stg_init_and_set_tile_node(StgFx *h) {
    StgRec *rec = (StgRec *)h;
    s16 tile_pos[3];

    *(s16 *)((u8 *)rec + 0x30) = 0; /* PS1-layout */
    *(s16 *)((u8 *)rec + 0x32) = 0; /* PS1-layout */
    *(s16 *)((u8 *)rec + 0x34) = 0; /* PS1-layout */
    rec->f00 |= 6;
    Table_lookup_entry_stage((u8 *)rec, &rec->f03);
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

extern u32 St14_player_contact_phases[];

/* Slot 1 of the contact object's state table (run by f08): runs the sub-state by f09, starting with Stg_player_contact (0), which sets f09 to 1 on a hit.
 * Runs the state handler of a stage record: calls the function that the table St14_player_contact_phases holds at the record's byte f09 (offset 0x09), with the record as its argument. */
void Stg_player_contact_state_run(StgFx *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St14_player_contact_phases[obj->f09])(obj);
}

s32 Math_distance_3s16_rec(u8 *, u8 *);
/* Stg_player_contact: contact test of a stage object (obj) with the player, a mode handler reached through the overlay's handler table. When the object's
 * position (+0x38) is within 0x384 of Player_work +0x14 (Math_distance_3s16_rec), the position in 16.16 is tested with Bearing_in_opposed_windows_vec (arguments: the position,
 * the halfword +0x32 plus 0x400, 0x100, Player_work +0x1C, D_800B5206 and 0x800); on a hit the byte f09 becomes 1, an effect is started with Stage_idx_swap_node(Map_tile_in_stage_rect(2, offset), key) at a side offset chosen by
 * f0C (0: key 0x60302, otherwise 0x60402) and the sound 0x175 plays at the object's position. */
void Stg_player_contact(StgRec *obj) {
    s32 obj_pos16[3];
    s16 fx_offset[3];
    PL_WORK *player = (PL_WORK *)Player_work; /* kept across the calls */

    if (Math_distance_3s16_rec((u8 *)&player->pos, (u8 *)obj + 0x38) < 0x384) { /* PS1-layout: the position at +0x38 */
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
            Sound_queue_command_at(0x175, &obj->f38);
        }
    }
}

/* f09 state 1 of the contact object's sub-state table (St14_player_contact_phases[1]), after Stg_player_contact sets f09 = 1 on a hit:
 * each tick turns the Z angle f34 (the SVECTOR at f30 that the frame update turns into its matrix) by -0x50, kept
 * in 0..0xFFF; once it is 0xC00 or less (a quarter turn from 0) clamps it to 0xC00 and f09 = 2, the empty state. */
void Stg_player_contact_tip_over(StgRec *rec) {
    s32 angle;

    angle = (*(u16 *)&rec->f34 - 0x50) & 0xFFF;
    *(u16 *)&rec->f34 = angle;
    if (angle < 0xC01) {
        *(u16 *)&rec->f34 = 0xC00U;
        rec->f09 = 2;
    }
}

/* St14_player_contact_phases[f09], slot 2, following Stg_player_contact_tip_over. This slot returns without changing the record. */
void St14_idle_player_contact_phase_2(StgRec *unused) {}

/* State 2 of the player-contact object's table (slot 1 Stg_player_contact_state_run): the release.
 * Pool_defer_classE0_free(rec). */
void Stg_player_contact_release(StgFx *h) {
    u8 *effect_bytes = (u8 *)h;
    Pool_defer_classE0_free(effect_bytes);
}

/* St14_entry_and_switch_subtypes[f03], slot 5, between the player-contact and hit-switch dispatchers. This slot returns without changing the record. */
void St14_idle_entry_and_switch_subtype_5(StgFx *unused) {}

typedef void StgU8Fn(u8 *);
extern u32 St14_hit_switch_states[];

/* Calls St14_hit_switch_states[f08](rec). Then RotMatrixYXZ with a zero rotation vector on the matrix at +0x18, and ScaleMatrix with the vector (0x1000, f2C, 0x1000). */
void Stg_hit_switch_frame_update(StgFx *h) {
    StgRec *rec = (StgRec *)h; /* PS1-layout */
    SVECTOR rot;
    VECTOR scale;
    MATRIX *m;

    PS1_FN(StgU8Fn, St14_hit_switch_states[rec->f08])((u8 *)rec);
    m = (MATRIX *)((u8 *)rec + 0x18) /* PS1-layout */;
    rot.vx = 0;
    rot.vy = 0;
    rot.vz = 0;
    RotMatrixYXZ(&rot, m);
    scale.vx = 0x1000;
    scale.vy = rec->f2C;
    scale.vz = 0x1000;
    ScaleMatrix(m, &scale);
}

/* Init: the matrix at +0x18 diagonal words 0x1000 (f18, f20, f28), f1C, f24, f30, f34 = 0, f2C = 0x1000; f00 |= 6; Table_lookup_entry_stage(rec, &f03); f08 = 1, f09 = 0, state = 0, f40 = 0x2C808080. */
void Stg_hit_switch_init(u8 *record_bytes) {
    StgRec *r = (StgRec *)record_bytes;
    STG_SET_HALF_PAIR(r->pos.z, r->pos.w, 0x1000, 0);
    r->f1C = 0;
    r->f20 = 0x1000;
    r->f24 = 0;
    r->f28 = 0x1000;
    r->f2C = 0;
    r->f30 = 0;
    r->f34 = 0;
    r->f00 |= 6;
    Table_lookup_entry_stage((u8 *)r, &r->f03);
    r->f08 = 1;
    r->f09 = 0;
    r->state = 0;
    r->f40 = 0x2C808080;
    r->f2C = 0x1000;
}

extern u32 St14_hit_switch_phases[];

/* Reached through St14_hit_switch_states as a u8 * handler: the record is viewed in place; a StgRec * local copy of the parameter gives 3 differing lines. */
/* Step of a stage object (kind not shown; r is the record): when the word at +0x48 is non-zero it sets f09 to 1, then fires
 * Nearobj_append_single (0x3C) from the position f38 lowered by 0x28 in y and 0x80 in z, runs the state handler St14_hit_switch_phases[f09] and
 * clears the word at +0x48. */
void Stg_hit_switch_step(u8 *obj) {
    StgPos spot;
    u32 *flag_word = (u32 *)(obj + 0x48); /* PS1-layout */

    if (*flag_word != 0) {
        ((StgRec *)obj)->f09 = 1;
    }
    spot = ((StgRec *)obj)->f38;
    spot.y -= 0x28;
    spot.z -= 0x80;
    Nearobj_append_single((u8 *)&spot, 0x3C, 0, 0xC000, ((StgRec *)obj)->f01, (u8 *)flag_word, 0x04000000, 0, 0x80);
    PS1_FN(StgFn, St14_hit_switch_phases[((StgRec *)obj)->f09])((StgRec *)obj);
    *flag_word = 0;
}

/* Hands the record `rec` back to the 0x50-byte actor pool at Pool_classE0_records: one call of Pool_defer_classE0_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St14_defer_classE0_free_37E8(u8 *rec) {
    Pool_defer_classE0_free(rec);
}

/* St14_hit_switch_phases[f09], slot 0, immediately before Stg_hit_switch_press. This slot returns without changing the record. */
void St14_idle_hit_switch_phase_0(StgRec *unused) {}

/* Set the scene flag selected by f05, playing sound 0x11E if it was clear.
 * Collapse the vertical scale and start the f09/f0B transition. */
/* The hit switch's press state: f09 slot 1 of St14_hit_switch_phases; f09 = 2 hands over to Stg_hit_switch_hold_release at once,
 * which counts f0B down on the later dispatches (m7-stgapply53 r1; same code as the st0e and st13 copies). */
/* Equivalence test (kept): src/pc/functest/st14_Stg_hit_switch_press.c (the three flags, the sound only on a clear flag, the call order, the final stores). */
/* FAKEMATCH(D7): the &rec->f2C pointer formed at entry is held across up to three calls (Sce_flag_test, Sound_queue_command_at, Sce_flag_set) to its one store (D7, refused 2026-11-02; R2 scope: exactly one call, 2026-11-11 11:25) */
void Stg_hit_switch_press(StgRec *rec) {
    u32 *scale_word = &rec->f2C; /* D7 R2 (2026-11-11): real u32 member; addiu s1, s0, 0x2C at 0x80103830 precedes Sce_flag_test. */
    u32 variant = rec->f05;

    if (variant == 0) {
        if (Sce_flag_test(0x605) == 0) {
            Sound_queue_command_at(0x11E, &rec->f38);
        }
        Sce_flag_set(0x605);
    } else if (variant == 1) {
        if (Sce_flag_test(0x606) == 0) {
            Sound_queue_command_at(0x11E, &rec->f38);
        }
        Sce_flag_set(0x606);
    } else if (variant == 2) {
        if (Sce_flag_test(0x604) == 0) {
            Sound_queue_command_at(0x11E, &rec->f38);
        }
        Sce_flag_set(0x604);
    }
    *scale_word = 0x10;
    rec->f09 = 2;
    rec->f0B = 0x80;
}

void Sce_flag_clear(u32 arg0);
/* If f0B != 0: f0B--, return. Otherwise word +0x2C = 0x1000, f09 = 0, then Sce_flag_clear(0x605) if f05 == 0, 0x606 if f05 == 1, 0x604 if f05 == 2. */
void Stg_hit_switch_hold_release(StgRec *r) {
    u32 t;

    if (r->f0B != 0) {
        r->f0B--;
        return;
    }
    t = r->f05;
    *(s32 *)((u8 *)r + 0x2C) = 0x1000; /* PS1-layout */
    r->f09 = 0;
    if (t == 0) {
        Sce_flag_clear(0x605);
    } else if (t == 1) {
        Sce_flag_clear(0x606);
    } else if (t == 2) {
        Sce_flag_clear(0x604);
    }
}

extern u32 St14_switch_gate_states[];

/* Calls St14_switch_gate_states[f08](h); then rebuilds the matrix at +0x18 with RotMatrixYXZ from the rotation (0, 0x400, 0) and ScaleMatrix with (0x1000, f2C, 0x1000). */
void Stg_switch_gate_frame_update(StgFx *h) {
    SVECTOR rot;
    VECTOR scale;
    MATRIX *m;

    PS1_FN(StgU8Fn, St14_switch_gate_states[h->f08])((u8 *)h);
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

void Stg_scene_flag_wait_and_shrink(u8 *h);
/* Initialise the first-mode object and create its child at the stage-specific position.
 * Set the matrix, flags and state, retain the child address at f48/f4A, then run the state step.
 * The child kind is unknown. */
/* Class-E0 kind 0x16: the allocator returns a 0x50-byte slot.
 * This initializer uses only the header and the position at +0x38. */
typedef struct {
 STG_REC_HEAD_PREFIX u8 f0F; STG_REC_010_B STG_REC_02C_GENERIC
 StgPos f38;
} StgChild16Rec;
PS1_LAYOUT(StgChild16Rec,0x40);
STATIC_ASSERT(STG_OFF(StgChild16Rec,f38)==0x38,child16_position);

/* FAKEMATCH(D7, edited body): conservatively retain the saved member-address tier; f2C actually satisfies R2 (one registration call before its store, no intermediate view; the allocator follows the store); D7 refused 2026-11-02, allowed 2026-11-18. */
void Stg_obj_init_child(u8 *obj_raw) {
    StgRec *obj = (StgRec *)obj_raw;
    u32 *scale_word = &obj->f2C; /* R2: real member address across one call. */
    StgChild16Rec *child;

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
        Table_lookup_entry_stage((u8 *)obj, &obj->f03);
    } else {
        Table_lookup_entry_stage((u8 *)obj, &obj->f0C);
    }
    obj->f40 = 0x2E808080;
    obj->f08 = 1;
    obj->f09 = 0;
    obj->state = 0;
    *scale_word = 0x1000;
    child = (StgChild16Rec *)Pool_take_classE0_object();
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
    Stg_scene_flag_wait_and_shrink((u8 *)obj);
}

void Moji_work_stop_all(void);
/* Test the lowered object position and advance the scene-flag transition.
 * Stop the message display when activated, play sound 0x17A once, and shrink the vertical scale.
 * On completion advance both objects; cancellation clears the player bit and scene flag. */
/* FAKEMATCH(D7): the f2C address survives several calls; outside the one-call R2 exception (2026-11-11). */
void Stg_scene_flag_wait_and_shrink(u8 *rec_raw) {
    StgRec *rec = (StgRec *)rec_raw; /* table handler type */
    StgPos marker_pos;
    u32 scene_flag;
    PL_WORK *player = (PL_WORK *)Player_work;
    u32 *scale_word = &rec->f2C; /* addiu s4,s0,0x2C (after Nearobj_append_single) precedes Sce_flag_test and later calls. */

    marker_pos = rec->f38;
    marker_pos.y -= 0x96;
    Nearobj_append_single((u8 *)&marker_pos, 0x96, 0, 0x8000, rec->f01, (u8 *)rec + 0x30 /* PS1-layout */, 0x04000001, 0, 0x80);
    if (rec->state == 0) {
        scene_flag = 0x605;
        if (Game_stage[0] == STAGE_CARDON_RUINS) {
            scene_flag = 0x608;
        }
        if (Sce_flag_test(scene_flag) != 0) {
            Moji_work_stop_all();
            Moji_start_stage_message(0, 9);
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
                    Sound_queue_command_at(0x17A, &rec->f38);
                    rec->f0B++;
                }
                if (*scale_word != 0) {
                    *scale_word -= 0x40;
                    return;
                }
                rec->f08 = 2;
                player->fBD &= 0xBF;
                if (Game_stage[0] == STAGE_CARDON_RUINS) {
                    Sce_flag_set(0x1E);
                } else {
                    Sce_flag_set(0x27);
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
void Stg_obj_child_release(u8 *rec) {
    Pool_defer_classE0_free(rec);
}

void Stg_row_spawn_walk(StgRec *, s32);
void Stg_row_spawn_walk_all(StgRec *arg0, u32 arg1);
extern s32 St14_cardon_spawn_row_lists[];
extern s32 St14_lake_spawn_row_lists[];

/* By Game_stage[0] (0xE, 0x14, otherwise) it picks a flag a0 (0x1E, 0x27, 0x44), three Sce_flag_set ids s2, s3, s5 (0x609..0x60B, 0x606..0x608, 0x63E..0x640) and stores three flag ids in f2C, f30, f34 (0x52E..0x530, 0x531..0x533, 0x534..0x536).
 * If Sce_flag_test(a0) == 0: n = number of set Sce flags among f2C, f30, f34. n == 1: Sce_flag_set(s2), and on stage 0x13 when Sce_flag_test(0x4B) == 0 and D_80098A58 has no mask 0x800000: Sce_flag_set(0x4B), Moji_start_stage_message(4, 0xE), f08++. n == 2: s2, s3. n == 3: s2, s3, s5.
 * sel = St14_cardon_spawn_row_lists[D_800C1B61[0]] on stage 0xE, St14_lake_spawn_row_lists[D_800C1B61[0]] on stage 0x14, else 0. Stage 0xE: Stg_row_spawn_walk(rec, sel), Pool_defer_classE0_free(rec). Stage 0x14: if f09 == 0, Stg_row_spawn_walk_all(rec, sel), f09 = 1.
 * If the a0 flag is already set: Pool_defer_classE0_free(rec). */
void Stg_flag_tally_spawn_rows(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    s32 sel = 0;
    s32 n = 0;
    s32 cnt;
    u32 *flag = (u32 *)((u8 *)rec + 0x2C); /* PS1-layout */
    u32 a0;
    u32 s2;
    u32 s3;
    u32 s5;

    if (Game_stage[0] == STAGE_CARDON_RUINS) {
        a0 = 0x1E;
        s2 = 0x609;
        s3 = 0x60A;
        s5 = 0x60B;
        rec->f2C = 0x52E;
        rec->f30 = 0x52F;
        rec->f34 = 0x530;
    } else if (Game_stage[0] == STAGE_LAKE_RUINS) {
        a0 = 0x27;
        s2 = 0x606;
        s3 = 0x607;
        s5 = 0x608;
        rec->f2C = 0x531;
        rec->f30 = 0x532;
        rec->f34 = 0x533;
    } else {
        a0 = 0x44;
        s2 = 0x63E;
        s3 = 0x63F;
        s5 = 0x640;
        rec->f2C = 0x534;
        rec->f30 = 0x535;
        rec->f34 = 0x536;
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
            Sce_flag_set(s2);
            if (Game_stage[0] == STAGE_CLOZER_RUINS) {
                if (Sce_flag_test(0x4B) == 0 && !(D_80098A58 & 0x800000)) {
                    Sce_flag_set(0x4B);
                    Moji_start_stage_message(4, 0xE);
                    rec->f08++;
                }
            }
        } else if (cnt == 2) {
            Sce_flag_set(s2);
            Sce_flag_set(s3);
        } else if (cnt == 3) {
            Sce_flag_set(s2);
            Sce_flag_set(s3);
            Sce_flag_set(s5);
        }
        if (Game_stage[0] == STAGE_CARDON_RUINS) {
            sel = St14_cardon_spawn_row_lists[D_800C1B61[0]];
        } else if (Game_stage[0] == STAGE_LAKE_RUINS) {
            sel = St14_lake_spawn_row_lists[D_800C1B61[0]];
        }
        if (Game_stage[0] == STAGE_CARDON_RUINS) {
            Stg_row_spawn_walk(rec, sel);
            Pool_defer_classE0_free((u8 *)rec);
        } else if (Game_stage[0] == STAGE_LAKE_RUINS) {
            if (rec->f09 == 0) {
                Stg_row_spawn_walk_all(rec, sel);
                rec->f09 = 1;
            }
        }
    } else {
        Pool_defer_classE0_free((u8 *)rec);
    }
}

/* Makes one object per row of the spawn-row list at `table` (0x14-byte rows, ended by a row whose first byte is -1), copying the
 * row's fields in: kinds 0x20 and 0x60 from the actor pools (Pool_take_class20_actor / Pool_take_class60_actor), kind 0xE0 from Pool_take_classE0_object. Scene flags
 * skip rows: rec f34 for a 0x20 row of sub-kind 0x35 (latched: see below), f2C / f30 for a 0x60 row of sub-kind 0x2A.
 * Runs on stage 0xE from the stage's setup function. The same asm as the copies in st0e and st13 (include/ovl/stgrowspawn.h).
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
                obj = (StgRowObj *)Pool_take_class60_actor();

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

typedef struct {
    s8 spawn_flags;
    u8 pool_class;
    u8 object_kind;
    u8 f03;
    u8 f04;
    u8 f05;
    u8 f06;
    u8 heading_byte;
    u8 f08;
    u8 f09;
    u8 f0A;
    u8 f0B;
    u16 pos_x;
    u16 pos_y;
    u16 pos_z;
    u8 pad12[2];
} StgSpawnRow20;
PS1_LAYOUT(StgSpawnRow20, 0x14);
/* Walks every 0x14-byte spawn row at `table` up to the flag == -1 row, unlike Stg_row_spawn_walk with no scene-flag skip, and
 * spawns only kinds 0x20 and 0xE0, each when its pool hands out a record: kind 0x20 from Pool_take_class20_actor (the row's bytes,
 * f56 = row heading << 4, pos and f1C/f20/f24 = pos << 16), kind 0xE0 from Pool_take_classE0_object (the row's bytes, the
 * position in f38). Other kinds and a NULL from the pool spawn nothing. `rec` is not read. */
void Stg_row_spawn_walk_all(StgRec *rec, u32 table) {
    StgSpawnRow20 *row;
    StgRec *actor;
    StgRec *slot; /* a second local for the 0xE0 arm: with one shared local cc1 numbers the register differently (v1 vs a0) */

    row = PS1_P(StgSpawnRow20, table);
    if (row->spawn_flags != -1) {
        do {
            if (row->pool_class == 0x20) {
                actor = (StgRec *)Pool_take_class20_actor();
                if (actor != NULL) {
                    actor->f00 = row->spawn_flags;
                    actor->f02 = row->object_kind;
                    actor->f03 = row->f03;
                    actor->f04 = row->f04;
                    actor->f05 = row->f05;
                    actor->f56 = (u32)row->heading_byte << 4;
                    actor->f0C = row->f08;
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
            } else if (row->pool_class == 0xE0) {
                slot = (StgRec *)Pool_take_classE0_object();
                if (slot != NULL) {
                    slot->f00 = row->spawn_flags;
                    slot->f02 = row->object_kind;
                    slot->f03 = row->f03;
                    slot->f04 = row->f04;
                    slot->f05 = row->f05;
                    slot->f0C = row->f08;
                    slot->f0D = row->f09;
                    slot->f0E = row->f0A;
                    slot->f0F = row->f0B;
                    slot->f38.x = row->pos_x;
                    slot->f38.y = row->pos_y;
                    slot->f38.z = row->pos_z;
                }
            }
            row++;
        } while (row->spawn_flags != -1);
    }
}

void Stg_spawn_pass(void);
extern u32 St14_squash_object_states[];

/*
 * Per-frame step of a stage object (st14) with a state table St14_squash_object_states (indexed by the byte at +0x08). When the byte at +0x03
 * is 0xFF it calls Stg_spawn_pass and Pool_defer_classE0_free(obj) and returns. Otherwise it runs the state handler and, unless scene flag
 * 0x7B0 is set, sets the colour word at +0x40: it projects three points (the player's Player_work_pos, an edge point at (-0x200, 0, 0)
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
    PS1_FN(StgFn, St14_squash_object_states[obj->f08])(obj);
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
        gte_lwc2(0, Player_work_pos, 0);
        gte_lwc2(1, Player_work_pos, 4);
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

/* Slot 0 of the squash object's state table St14_squash_object_states: f00 |= 2; f08++. */
void Stg_obj_squash_init(StgRec *rec) {
    rec->f00 |= 2;
    rec->f08++;
}

/* If Sce_flag_test(0x7B1) != 0 and the word at +0x44 equals Map_cell_tile of the player position (PL_WORK pos): f08 = 2, f0B = 0x10, Sce_flag_set(0x7B2), Sound_queue_command_at(0x105, &f38). */
/* FAKEMATCH(frame-pad): the unused pad[14] gives the original's 80 B frame (sp+16..71 unused); its frame siblings are in other overlays (refused 2026-11-04, 2026-11-07: same-file sibling only) */
void Stg_door_open_on_flag_7B1_at_tile(StgRec *rec) {
    /* unused frame slot shared with the sibling functions st09:Stg_door_open_on_flag_7B1_at_tile, st09:Stg_door_open_on_flag_7B1_at_tile_b, st0e:Stg_door_open_on_flag_7B1_at_tile (in other stage overlays): the same 80 B frame, registers saved at sp+72/76, unused local area sp+16..71 */
    s32 pad[14]; /* unused: the original frame is larger than the locals need */

    if ((Sce_flag_test(0x7B1U) != 0) && (*(u32 *)((u8 *)rec + 0x44) == Map_cell_tile((s16 *)&((PL_WORK *)Player_work)->pos))) { /* PS1-layout: word over f44/f46 */
        rec->f08 = 2;
        rec->f0B = 0x10;
        Sce_flag_set(0x7B2U);
        Sound_queue_command_at(0x105, &rec->f38);
    }
}

/* Sets the matrix at +0x18 to diagonal 0x1000 (words 0x18, 0x20, 0x28; words 0x1C, 0x24 = 0), halfword +0x18 = f0B << 8, then RotMatrixY(f0C << 10, matrix). f0B--; when it reaches 0: f08++, f00 &= 0xFD, Sound_queue_command(0x185, 0, 0), Sce_flag_clear(0x7B2), and the STAGE_IDX entry indexed by the word at +0x44 gets node = the word at +0x30. */
void Stg_obj_squash_x_hide(StgRec *door) {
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
        Sound_queue_command(0x185, 0, 0);
        Sce_flag_clear(0x7B2);
        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[record_words[17]].node = record_words[12];
    }
}

/* If Sce_flag_test(0x7B0) != 0 and Sce_flag_test(0x7B1) == 0, or if it is 0 and the word at +0x44 differs from Map_cell_tile(Player_work_pos): f0B = 0x10; matrix at +0x18 = diagonal 0x1000 with the halfword +0x18 = 0 and words 0x1C, 0x24 = 0; f08++; RotMatrixY(f0C << 10, matrix); f00 |= 2; Sce_flag_set(0x7B2); Sound_queue_command_at(0x106, &f38). The second case also calls Sce_flag_clear(0x7B1). */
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
            r->pos.z = 0;
            r->f08 = n;
            RotMatrixY((s32)((u32)rot << 10), (MATRIX *)((u8 *)r + 0x18) /* PS1-layout */);
            r->f00 = (r->f00 | 2);
            Sce_flag_set(0x7B2U);
            Sound_queue_command_at(0x106, &r->f38);
        }
    } else if (*(s32 *)((u8 *)r + 0x44) /* PS1-layout */ != Map_cell_tile(Player_work_pos)) {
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
        r->pos.z = 0;
        r->f08 = n;
        RotMatrixY((s32)((u32)rot << 10), (MATRIX *)((u8 *)r + 0x18) /* PS1-layout */);
        r->f00 = (r->f00 | 2);
        Sce_flag_set(0x7B2U);
        Sound_queue_command_at(0x106, &r->f38);
        Sce_flag_clear(0x7B1U);
    }
}

/* f0B--; when it reaches 0: f08++, Sound_queue_command(0x186, 0, 0), Sce_flag_clear(0x7B2). Always sets the matrix at +0x18 to diagonal 0x1000 (words 0x1C, 0x24 = 0), halfword +0x18 = (0x10 - f0B) << 8, then RotMatrixY(f0C << 10, matrix). */
void Stg_obj_regrow_x(StgRec *rec) {
    rec->f0B = rec->f0B - 1;
    if (rec->f0B == 0) {
        rec->f08++;
        Sound_queue_command(0x186, 0, 0);
        Sce_flag_clear(0x7B2U);
    }
    /* word stores into the matrix at +0x18 (diagonal 0x1000), then the first halfword rewritten: kept as the original does */
    STG_SET_HALF_PAIR(rec->pos.z, rec->pos.w, 0x1000, 0);
    rec->f20 = 0x1000;
    rec->f28 = 0x1000;
    *(u32 *)((u8 *)rec + 0x1C) = 0; /* PS1-layout: an unsigned word store; StgRec's f1C is s32 */
    rec->f24 = 0;
    rec->pos.z = (u32)(0x10 - rec->f0B) << 8;
    RotMatrixY((u32)(s32)rec->f0C << 0xA, (MATRIX *)((u8 *)rec + 0x18) /* PS1-layout */);
}

/* The STAGE_IDX entry indexed by the word at +0x44 gets node = the word at +0x2C; f08 = 0. */
void Stg_tile_trigger_restore_node(StgRec *door) {
    /* PS1-layout: the words at 0x2C and 0x44 of the record */
    s32 *record_words = (s32 *)door;

    ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[record_words[17]].node = record_words[11];
    door->f08 = 0;
}

extern StgSpawnMap St14_spawn_maps[];
extern StgSpawnTurn St14_spawn_turn_offsets[]; /* unsized: the code indexes it by the kind byte's low nibble without a bound (game data uses 0..3) */
extern u8 D_800C1B8E[];

/* Run by Stg_obj_squash_run when its object's f03 is 0xFF. When St14_spawn_maps has an entry for Game_stage[0] / [1], walks the scratchpad tile window and,
 * for each tile whose node key a row of that entry's spawn list matches, makes two class-0x2F objects (Pool_take_classE0_object) at the tile's IDX position
 * plus the row's offsets and the turn's offsets (St14_spawn_turn_offsets), turned f0C quarters about Y. D_800C1B8E counts the matched rows (the count goes into f0D).
 * The same loop as st1d Stg_spawn_pass (include/ovl/stgspawnpass.h). */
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
    for (map = 0; St14_spawn_maps[map].stage != 0xFF; map++) {
        if (Game_stage[0] == St14_spawn_maps[map].stage && Game_stage[1] == St14_spawn_maps[map].entry) {
            rows = St14_spawn_maps[map].rows;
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
                                    Table_lookup_entry_stage((u8 *)obj, (u8 *)obj + 3); /* PS1-layout: the address of f03 as a byte pointer */
                                    obj->f0C = PS1_P(StgSpawnRow, rows)[row].kind[which] & 0xF;
                                    obj->f0D = count;
                                    tile_pos = IDX_TILES[tile_index].tile.pos;
                                    obj->f38.x = IDX_TILES[tile_index].rec.a + PS1_P(StgSpawnRow, rows)[row].dx + St14_spawn_turn_offsets[obj->f0C].dx;
                                    obj->f38.z = St14_spawn_turn_offsets[obj->f0C].dz + (IDX_TILES[tile_index].rec.c + PS1_P(StgSpawnRow, rows)[row].dz);
                                    obj->f38.y = IDX_TILES[tile_index].rec.b + PS1_P(StgSpawnRow, rows)[row].dy;
                                    STG_SET_HALF_PAIR(obj->pos.z, obj->pos.w, 0x1000, 0);
                                    obj->f1C = 0;
                                    obj->f20 = 0x1000;
                                    obj->f24 = 0;
                                    obj->f28 = 0x1000;
                                    RotMatrixY((u32)(s32)obj->f0C << 10, (MATRIX *)((u8 *)obj + 0x18) /* PS1-layout */);
                                    STG_SET_HALF_PAIR(obj->vel_x, obj->vel_y, tile_index, 0);
                                    obj->f2C = IDX_TILES[tile_index].rec.node;
                                    obj->f30 = Stage_hed_find_node(PS1_P(StgSpawnRow, rows)[row].head);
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

extern u32 St14_sprite_fx_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St14_sprite_fx_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St14_dispatch_sprite_fx(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St14_sprite_fx_handlers[obj->f08])(obj);
}

INCLUDE_RODATA("asm/us/ovl/st14/nonmatchings/text_801011D4", St14_sprite_fx_kind_3_sizes);

INCLUDE_RODATA("asm/us/ovl/st14/nonmatchings/text_801011D4", St14_sprite_fx_kind_3_modes);

/* Sets up a stage 9 effect record by the kind in its byte +3 (`h` is the record, an StgFx; the caller is not traced; it calls nothing). Every kind first sets bit 1 of the flag
 * byte; kinds above 4 do no more. It stores the three words of the picture (+0x14, +0x18 and the halfwords +0x24 / +0x26), the size bytes +0x22 / +0x23 and the state bytes
 * +8 / +9 (+0xA / +0xB) of each kind: kind 0 and kind 2 are the plain ones, kind 1 picks the colour word and the halfword +0x26 by the signed byte +0xC (0, 1, 2),
 * kind 4 is kind 2's twin with the flag 0x20. Kind 3 copies the two three-byte tables St14_sprite_fx_kind_3_sizes and St14_sprite_fx_kind_3_modes to the stack and sets the halfword +0x24 from the first by
 * the index in +0xC and replaces +0xC by the entry of the second, with flag 0x20. What the kinds stand for is not decoded. Its equivalence test, src/pc/functest/st09_Stg_sprite_fx_init.c, stays. */
typedef struct {
    s8 b[3];
} Bytes3;
extern Bytes3 St14_sprite_fx_kind_3_sizes;
extern Bytes3 St14_sprite_fx_kind_3_modes;
/* The same function as st09's Stg_sprite_fx_init (identical asm: tools/families.py). */
/* Initializes effect packet fields and state according to f3, with f0C
 * selecting colour or table entries in some cases. Sets mask 0x02 in kind,
 * and mask 0x20 for modes 3 and 4; the effect identity is unknown.
 * Slot 0 of the sprite effect's state table (by f08) St14_sprite_fx_handlers. */
void Stg_sprite_fx_init(StgRec *h) {
    StgFx *obj = (StgFx *)h;
    Bytes3 size_table;
    Bytes3 mode_table;

    obj->flag |= 2;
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
        STG_SET_BYTE_PAIR(obj->f0A, obj->f0B, 0, 0);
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
        STG_SET_BYTE_PAIR(obj->f0A, obj->f0B, 0, 0);
        obj->f24 = 0x28;
        obj->f09 = obj->f3; /* re-reads f3 after the stores: a local copy of the kind changes the code (12 differing lines) */
        break;
    case 3:
        obj->f14 = 0x3D48002E;
        obj->f22 = 0xE0;
        obj->f23 = 0x60;
        obj->f08 = 4;
        obj->f09 = 0xC;
        STG_SET_BYTE_PAIR(obj->f0A, obj->f0B, 0, 0);
        obj->f18 = 0x2E808080;
        obj->f26 = 0;
        size_table = St14_sprite_fx_kind_3_sizes;
        mode_table = St14_sprite_fx_kind_3_modes;
        obj->f24 = *((u8 *)&size_table + (s8)obj->f0C);
        obj->f0C = *((u8 *)&mode_table + (s8)obj->f0C);
        obj->flag |= 0x20;
        break;
    case 4:
        obj->f14 = 0x3D08000E;
        obj->f22 = 0xE0;
        obj->f23 = 0x20;
        obj->f08 = 3;
        obj->f18 = 0x2E000080;
        obj->f09 = 0;
        STG_SET_BYTE_PAIR(obj->f0A, obj->f0B, 0, 0);
        obj->f26 = 0;
        obj->f24 = 0x28;
        obj->flag |= 0x20;
        break;
    }
}

/* PS1-layout: fade_grow and fade_spread both read f18 with lw and f24
 * with lhu. StgFx's signed f24 describes other effect states. */
typedef struct {
    u8 pad00[0x18];
    s32 colour;
    u8 pad1C[8];
    u16 size;
    u8 pad26[2];
} St14SpriteFadeRec;
PS1_LAYOUT(St14SpriteFadeRec, 0x28);

/* f0B--; when it reaches 0: Pool_release_small_effect(rec), return. Otherwise the word at +0x18 -= 0x202020 and the halfword at +0x24 += 8.
 * Slot 1 of the sprite effect's state table (by f08) St14_sprite_fx_handlers. */
void Stg_sprite_fx_fade_grow(StgRec *rec) {
    rec->f0B--;
    if (rec->f0B == 0) {
        Pool_release_small_effect((u8 *)rec);
        return;
    }
    ((St14SpriteFadeRec *)rec)->colour += 0xFFDFDFE0;
    ((St14SpriteFadeRec *)rec)->size += 8;
}

/* State f09. 0: f09 = 1 and by the signed byte f0C, 0: f18 = 0x2E000080, f26 = 8; 1: f18 = 0x2E008000, f26 = 0x800; 2: f18 = 0x2E008080, f26 = 0x808 (then falls into the step). 1: if f24 >= 0x20, f09 = 2 and f24 = 0; else f24 += 6 and f18 += f26. 2 and above: nothing.
 * Slot 2 of the sprite effect's state table (by f08) St14_sprite_fx_handlers. */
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

/* If f24 <= 0: Pool_release_small_effect(rec), return. Otherwise f24 -= 8 and f18 -= f26.
 * Slot 3 of the sprite effect's state table (by f08) St14_sprite_fx_handlers. */
void Stg_sprite_fx_fade_shrink(StgRec *h) {
    if (((StgFx *)h)->f24 <= 0) {
        Pool_release_small_effect((u8 *)h);
        return;
    }
    ((StgFx *)h)->f24 -= 8;
    ((StgFx *)h)->f18 -= ((StgFx *)h)->f26;
}

/* If f09 == 0: Pool_release_small_effect(rec), return. Otherwise the word at +0x18 -= 0x0A0A0A, the halfword at +0x24 += f0C, f09--.
 * Slot 4 of the sprite effect's state table (by f08) St14_sprite_fx_handlers. */
void Stg_sprite_fx_fade_spread(StgRec *rec) {
    if (rec->f09 == 0) {
        Pool_release_small_effect((u8 *)rec);
        return;
    }
    ((St14SpriteFadeRec *)rec)->colour += 0xFFF5F5F6;
    ((St14SpriteFadeRec *)rec)->size += rec->f0C;
    rec->f09--;
}

extern u32 St14_growing_fading_effect_states[];

/* Runs the state handler of a stage record: calls the function that the table St14_growing_fading_effect_states holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St14_dispatch_growing_fading_effect(ObjHdr *hdr) {
    PS1_FN(StgFn, St14_growing_fading_effect_states[((StgRec *)hdr)->f08])(((StgRec *)hdr));
}

extern u16 St14_growing_effect_even_scale_rates[];
extern u16 St14_growing_effect_odd_scale_rates[];
extern u16 St14_growing_effect_scale_accelerations[];
extern u16 St14_growing_effect_axis_scale_rates[];
extern u16 St14_growing_effect_axis_scale_accelerations[];
extern u16 St14_growing_effect_initial_shades[];

/* The six halfwords at +0x2C that St14_init_growing_fading_effect seeds from its tables (PS1-layout; meanings not known beyond their use below). */
typedef struct { s16 v0, v1, v2, v3, v4, v5; } St14Motion;
PS1_LAYOUT(St14Motion, 0x0C);

/* Init: f00 |= 2. Halfwords at +0x2C..+0x36: [2] = 0, [0] = St14_growing_effect_odd_scale_rates[f03 * 4] if f0C has mask 1 else St14_growing_effect_even_scale_rates[f03 * 4], [1] = St14_growing_effect_scale_accelerations[f03 * 4], [3] = St14_growing_effect_axis_scale_rates[f03 * 4], [4] = St14_growing_effect_axis_scale_accelerations[f03 * 4], [5] = 0. Table_lookup_entry_stage(rec, &f03).
 * Matrix at +0x18: RotMatrixYXZ with rotation (0, ((f0C << 10) & 0x800) - 0x400, 0), then ScaleMatrix by the halfword [2] on all three axes. f40 = 0x02808080, state = 0x80, f09 = 0, f08++, f0B = St14_growing_effect_initial_shades[f03]. */
void St14_init_growing_fading_effect(StgRec *r) {
    St14Motion *p = (St14Motion *)((u8 *)r + 0x2C) /* PS1-layout */;
    SVECTOR rot;
    VECTOR scale;
    MATRIX *m;

    r->f00 |= 2;
    p->v2 = 0;
    if (r->f0C & 1) {
        p->v0 = St14_growing_effect_odd_scale_rates[r->f03 * 4];
    } else {
        p->v0 = St14_growing_effect_even_scale_rates[r->f03 * 4];
    }
    p->v1 = St14_growing_effect_scale_accelerations[r->f03 * 4];
    p->v3 = St14_growing_effect_axis_scale_rates[r->f03 * 4];
    p->v4 = St14_growing_effect_axis_scale_accelerations[r->f03 * 4];
    p->v5 = 0;
    Table_lookup_entry_stage((u8 *)r, &r->f03);
    m = (MATRIX *)((u8 *)r + 0x18) /* PS1-layout */;
    rot.vx = 0;
    rot.vy = (((u32)(s32)r->f0C << 10) & 0x800) - 0x400;
    rot.vz = 0;
    RotMatrixYXZ(&rot, m);
    scale.vx = scale.vy = scale.vz = p->v2;
    ScaleMatrix(m, &scale);
    r->f40 = 0x02808080;
    r->state = 0x80;
    r->f09 = 0;
    r->f08 = r->f08 + 1;
    r->f0B = St14_growing_effect_initial_shades[r->f03];
}

/* Per-frame step of the effect St14_init_growing_fading_effect sets up: steps the motion halfwords at +0x2C and the colour word f40 (f03 != 0: shade from f0B,
 * counting down; else shade from state, falling by 0x10, after a grow phase whose end spawns one kind-5 effect via Pool_take_small_effect).
 * Frees the record (Pool_release_small_effect) when it runs out, else rebuilds the matrix at +0x18 (RotMatrixYXZ, ScaleMatrix). */
void St14_step_growing_fading_effect(StgRec *rec) {
    St14Motion *motion = (St14Motion *)((u8 *)rec + 0x2C); /* PS1-layout */
    SVECTOR rot;
    VECTOR scale;
    StgFx *fx;
    u8 shade; /* NEEDED: a u32 or s32 local is 6 differing lines */
    u32 colour;

    /* NEEDED: motion->v0 is read again below; caching it in an s16 local is 19 differing lines */
    motion->v0 = motion->v0 + motion->v1;
    motion->v2 = motion->v2 + motion->v0;
    if (rec->f03 != 0) {
        shade = rec->f0B;
        colour = shade * 4;
        if (shade != 0) {
            rec->f0B--;
        }
        rec->f40 = 0x02000000 | (colour << 16) | (colour << 8) | colour;
        if (motion->v0 < 0) {
            Pool_release_small_effect((u8 *)rec);
            return;
        }
        scale.vx = scale.vy = scale.vz = motion->v2;
    } else {
        if (motion->v3 > 0) {
            motion->v3 = motion->v3 + motion->v4;
            motion->v5 = motion->v5 + motion->v3;
            if (motion->v3 == 0) {
                if (rec->f0C & 1) {
                    motion->v1 = motion->v5 * 3 / 4;
                } else {
                    motion->v1 = motion->v5 / 2;
                }
                fx = (StgFx *)Pool_take_small_effect();
                if (fx != NULL) {
                    fx->flag = 5;
                    fx->kind = 0x17;
                    fx->f3 = 1;
                    fx->f0C = rec->f0C;
                    fx->pos = rec->f38;
                }
            }
        }
        if (motion->v3 <= 0) {
            shade = rec->state;
            if (shade != 0) {
                rec->state -= 0x10;
            }
            rec->f40 = 0x02000000 | ((u32)shade << 16) | ((u32)shade << 8) | shade;
            motion->v5 = motion->v5 - 0x32;
            motion->v1 = motion->v1 + 0x14;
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
            Pool_release_small_effect((u8 *)rec);
            return;
        }
    }
    rot.vx = 0;
    rot.vy = (((u32)(s32)rec->f0C << 10) & 0x800) - 0x400;
    rot.vz = 0;
    RotMatrixYXZ(&rot, (MATRIX *)((u8 *)rec + 0x18)); /* PS1-layout */
    ScaleMatrix((MATRIX *)((u8 *)rec + 0x18), &scale); /* PS1-layout */
}

/* Hands the record `rec` back to the 0x48-byte record pool at Pool_class80_records: one call of Pool_release_small_effect, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St14_defer_record_48_free_583C(StgRec *rec) {
    Pool_release_small_effect((u8 *)rec);
}

extern u32 St14_spark_states[];

/* Runs the state handler of a stage record: calls the function that the table St14_spark_states holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St14_dispatch_sparks(ObjHdr *hdr) {
    PS1_FN(StgFn, St14_spark_states[((StgRec *)hdr)->f08])(((StgRec *)hdr));
}

/* The table at St14_sparks_subtype_parameters has 8-byte rows indexed by the record's byte at 3: a base byte at 0, then halfwords at 2 and 4. */
typedef struct {
    u8 val;
    u8 pad1;
    u16 h2;
    u16 h4;
    u16 pad6;
} Stg5A64Row;
PS1_LAYOUT(Stg5A64Row, 8);
extern Stg5A64Row St14_sparks_subtype_parameters[];

/* One of the four 8-byte entries at 0x28 of the record (PS1-layout). */
typedef struct {
    u8 yaw;
    u8 pitch;
    s8 delay;
    u8 length;
    u8 speed;
    u8 pad5;
    s16 radius;
} Stg5898Ent;
PS1_LAYOUT(Stg5898Ent, 8);

/* Slot 0 of the spark effect's state table (St14_spark_states[0]; slot 1 Stg_fx_sparks_update): f08 = 1, clears f09, state,
 * f0B and f0D..f0F, then seeds the four 8-byte sparks at +0x28 from rand(): byte 0 0..0x1F, byte 1 0..0xF, byte 2
 * (the lifetime) 1..0x40, byte 3 the f03 row's byte + 0..0x1F, byte 4 the row's halfword 2 (its low byte), halfword 6
 * the row's halfword 4 + 0..0x3F; the rows: St14_sparks_subtype_parameters. The same function as the st0e and st1a copies (identical asm). */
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
        sparks[i].yaw = rand() & 0x1F;
        sparks[i].pitch = rand() & 0xF;
        sparks[i].delay = (rand() & 0x3F) + 1;
        sparks[i].length = St14_sparks_subtype_parameters[fx->f03].val + (rand() & 0x1F);
        sparks[i].speed = St14_sparks_subtype_parameters[fx->f03].h2;
        sparks[i].radius = St14_sparks_subtype_parameters[fx->f03].h4 + (rand() & 0x3F);
    }
}

void Stg_fx_spark_line(StgSparkPt end, StgSparkPt start, u8 bright);
#ifdef NON_MATCHING
/* Updates four sparks relative to their owner, emits their line packets,
 * and reseeds expired sparks from the stage configuration and RNG. */
void Stg_fx_sparks_update(StgRec *effect) {
    Stg5898Ent *ents = (Stg5898Ent *)((u8 *)effect + 0x28); /* PS1-layout */
    StgRec *owner = (StgRec *)Nearobj_lookup_id((s8)effect->f0C);
    u8 i;
    for (i = 0; i < 4; i++) {
        if (ents[i].delay == 0) {
            s32 angle = (s16)((u32)ents[i].pitch << 8);
            s32 yaw = ents[i].yaw << 7;
            s32 radial, height, brightness;
            SVECTOR p0, p1;
            /* The asm leaves sp+0x28..0x37 unused, covered by same-file
             * Stg_door_open_on_flag_7B1_at_tile (11-07 rule); 8 bytes of locals give the 0x60 frame. */
            s32 unused[2];
            radial = (rsin(angle) * ents[i].radius) >> 12;
            height = (rcos(angle) * ents[i].radius) >> 12;
            p0.vx = owner->f38.x + ((rsin(yaw) * (s16)radial) >> 12);
            p0.vz = owner->f38.z + ((rcos(yaw) * (s16)radial) >> 12);
            p0.vy = owner->f38.y + height;
            radial = (rsin(angle) * (ents[i].radius + ents[i].length)) >> 12;
            height = (rcos(angle) * (ents[i].radius + ents[i].length)) >> 12;
            p1.vx = owner->f38.x + ((rsin(yaw) * (s16)radial) >> 12);
            p1.vz = owner->f38.z + ((rcos(yaw) * (s16)radial) >> 12);
            p1.vy = owner->f38.y + height;
            brightness = ents[i].radius >= 24 ? 16 : ents[i].radius - 8;
            {
                /* The target passes the unwritten SVECTOR pads as the z words' upper halves; the
                 * callee reads only each low half (StgSparkPt, include/ovl/stgsparkline.h). */
                StgSparkPt end = {(u16)p0.vx | ((u32)(u16)p0.vy << 16), p0.vz, 0};
                StgSparkPt start = {(u16)p1.vx | ((u32)(u16)p1.vy << 16), p1.vz, 0};
                Stg_fx_spark_line(end, start, brightness);
            }
            if ((*(u16 *)MEMMAP_PTR(SCRATCHPAD(2)) & 1) && ents[i].speed != 2)
                ents[i].speed--;
            ents[i].radius -= ents[i].speed;
            if (ents[i].radius < 8) {
                ents[i].yaw = rand() & 0x1f;
                ents[i].pitch = rand() & 0x0f;
                ents[i].delay = (rand() & 0x3f) + 1;
                ents[i].length = St14_sparks_subtype_parameters[effect->f03].val + (rand() & 0x1f);
                ents[i].speed = St14_sparks_subtype_parameters[effect->f03].h2;
                ents[i].radius = St14_sparks_subtype_parameters[effect->f03].h4 + (rand() & 0x3f);
            }
        } else {
            ents[i].delay--;
        }
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_801011D4", Stg_fx_sparks_update);
#endif

/* Hands the record `rec` back to the 0x48-byte record pool at Pool_class80_records: one call of Pool_release_small_effect, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St14_defer_record_48_free_5D08(StgRec *rec) {
    Pool_release_small_effect((u8 *)rec);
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

void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);
void Actor_anim_tick_b(void *rec);
void Actor_anim_select_yaw_pose(u8 *, s32, s32);
extern u32 St14_actor_frame_handlers[];

/* The per-frame step (ObjCall) of the hopping +0x328 actor: copies fAC to fAD and pos, fix and rot to their previous copies,
 * sets the colour f15E = 0x4210 and a random f32A (rand()), runs the outer handler st14 St14_actor_frame_handlers[f08] (init, modes, ...), then restarts
 * the animation (Actor_anim_select_yaw_pose) when fAC changed, else steps it (Actor_anim_tick_b). With f00 mask 2 it draws (Shadow_queue_actor, 0x30,
 * 0x200); with f00 mask 1 and group flag 4 it copies the 8 bytes at +0x180 to +0x334 and calls Nearobj_append_single (0x50) from there.
 * The hit word +0x33C is cleared every frame. */
void Stg_actor_frame_update(ObjHdr *h) {
    StgRec *rec = (StgRec *)h; /* PS1-layout */
    u8 *grp;

    rec->prev_anim_id = rec->anim_id;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    rec->f15E = 0x4210;
    rec->f32A = rand();
    PS1_FN(StgU8Fn, St14_actor_frame_handlers[rec->f08])((u8 *)rec);
    grp = (u8 *)rec + 0x328; /* PS1-layout: the sub-record at +0x328, kept as bytes for the unsigned +8 read below (StgGrp328's f08 is s16); its other fields go through a StgGrp328 view */
    if (rec->prev_anim_id != *(u8 *)&rec->anim_id) {
        Actor_anim_select_yaw_pose((u8 *)rec, *(u8 *)&rec->anim_id, 0);
    } else {
        Actor_anim_tick_b(rec);
    }
    if (rec->f00 & 2) {
        Shadow_queue_actor((u8 *)rec, 0x30, 0x200, 0);
    }
    if ((rec->f00 & 1) && (((StgGrp328 *)grp)->f00 & 4)) {
        *(SVECTOR *)(grp + 0xC) = rec->f180[0]; /* PS1-layout: an 8-byte copy into the group's bytes at +0xC (no typed member) */
        Nearobj_append_single(grp + 0xC /* PS1-layout */, 0x50, 0, 0x8000, rec->f01, grp + 0x14 /* PS1-layout */, *(u16 *)(grp + 8) /* PS1-layout: an unsigned read (lhu); the group's f08 is s16 */ | 0x4880000, 0x800000, 0);
    }
    ((StgGrp328 *)grp)->f14 = 0;
}

void Chase_init(u8 *, u8, u32);
extern u32 D_80098844;
extern u8 St14_hopping_actor_ground_probe_vector[];
s32 Record_height_probe(u8 *);
/* Init of the group actor: clears its motion words, sets the group at +0x328 (f03 mask 0x20 and f0C mask 0x10 pick its values) and the life
 * (f6E, fB0, fB2) from the descriptor table D_80098844. With f03 mask 0x40 it starts 0x20 lower (pos.y += 0x20, negative Y is up) with f09 = 8,
 * animation 0xC; else on the ground (Record_height_probe) with f09 = 0, animation 0. Slot 0 of the outer handler table. */
void Stg_actor_setup(u8 *h) {
    StgRec *rec = (StgRec *)h; /* PS1-layout: St14_actor_frame_handlers calls its handlers with a u8 * */
    StgGrp328 *group;
    s32 life;
    s32 height;

    rec->rot_x = 0;
    rec->rot_z = 0;
    STG_SET_HALF_PAIR(rec->f64, rec->f66, 0, 0);
    ((StgMove *)rec)->ang.x = 0;
    ((StgMove *)rec)->ang.y = 0;
    rec->f00 |= 2;
    Table_lookup_entry_stage((u8 *)rec, 0);
    rec->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(rec, 0x200, 0); /* f15E is set again below */
    group = (StgGrp328 *)((u8 *)rec + 0x328); /* PS1-layout: the sub-record at +0x328, viewed as StgGrp328 */
    if (rec->f03 & 0x20) {
        group->f00 = 0;
    } else {
        group->f00 = 0xE;
    }
    STG_SET_HALF_PAIR(group->f04, group->f06, 0, 0);
    if (rec->f0C & 0x10) {
        group->f06 = 1;
    }
    STG_SET_HALF_PAIR(group->f08, group->f0A, 0, 0);
    group->f14 = 0;
    group->f18 = 0;
    /* NEEDED: the descriptor bytes read rec->f02 again at each use (a cached local: 73 differing lines) */
    Chase_init((u8 *)group + 0x24 /* PS1-layout: the address of +0x24 of the sub-record at +0x328 passed to Chase_init as a byte pointer */, PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[group->f06 * 16 + 0xF], -0x60);
    group->f34 = 0;
    group->f36 = 0;
    group->f38 = 4;
    group->f3A = rec->pos.w;
    group->f40 = 0;
    group->f44 = 0;
    group->f48 = 0;
    life = (PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[group->f06 * 16 + 8] << 4) * ((rec->f0F & 0x7F) + 1);
    rec->f10 = 0;
    rec->f78 = PS1_A(St14_hopping_actor_ground_probe_vector);
    rec->f6E = life;
    rec->fB0 = life;
    rec->fB2 = life;
    if (rec->f03 & 0x40) {
        rec->f08 = 1;
        rec->f09 = 8;
        ((StgStateHw *)rec)->state_f0B = 0; /* PS1-layout: the halfword over state and f0B */
        ((StgMove *)rec)->pos.y += 0x20;
        ((StgMove *)rec)->fix.y = ((u32)((StgMove *)rec)->pos.y) << 16;
        Actor_anim_select_yaw_pose((u8 *)rec, 0xC, 0);
    } else {
        height = Record_height_probe((u8 *)rec);
        ((StgMove *)rec)->pos.y = height;
        ((StgMove *)rec)->fix.y = (u32)height << 16;
        rec->f08 = 1;
        rec->f09 = 0;
        ((StgStateHw *)rec)->state_f0B = 0; /* PS1-layout: a halfword over state and f0B */
        Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
    }
    rec->f15E = 0x4210;
}

s32 Stg_turn_pick_weighted(StgRec *);
s32 Stg_actor_take_hit(StgRec *);
u8 *Pool_take_small_effect(void);
extern u32 St14_actor_mode_handlers[];

/* The mode wrapper of the hopping +0x328 actor (outer handler f08 = 1): group flag 0x10 = Chase_step_toward_player finds the +0x34C record in
 * contact (never with f03 mask 0x20); group flag 2 runs Stg_actor_take_hit; then the mode st14 St14_actor_mode_handlers[f09]. When the mode sets group
 * flag 1 ("done"): mode 1 returns to f0E; mode 6 goes to 5 (Stg_bounce_update) when f6E < 0x33; else mode 9 with flag 0x10, or
 * Stg_turn_pick_weighted. Counts +0x35C, +0x35E and +0x332 down to 0; with group flag 0x40 counts +0x360 and, below 0, starts an
 * effect (Pool_take_small_effect, kind 5, at pos), calls Pool_defer_class20_free and Stage_pickup_drop_row (with +0x32E) and plays sound 0xA1 (the death
 * path: Stg_actor_take_hit sets flag 0x40 when f6E <= 0). */
void Stg_actor_mode_update(u8 *h) {
    StgRec *rec = (StgRec *)h; /* PS1-layout */
    u8 *grp = (u8 *)rec + 0x328; /* PS1-layout: the sub-record at +0x328, kept as bytes for the mixed-sign +0xA and +0x38 accesses below; its other fields go through a StgGrp328 view */
    StgFx *fx;

    if (!(rec->f03 & 0x20) && Chase_step_toward_player((u8 *)rec + 0x34C /* PS1-layout */, (u8 *)rec) != 0) {
        rec->f328 |= 0x10;
    } else {
        ((StgGrp328 *)grp)->f00 &= 0xFFEF;
    }
    if (((StgGrp328 *)grp)->f00 & 2) {
        Stg_actor_take_hit(rec);
    }
    PS1_FN(StgFn, St14_actor_mode_handlers[rec->f09])(rec); /* f09 is reread here, not cached in a local: a local changes 24 lines */
    if (((StgGrp328 *)grp)->f00 & 1) {
        switch (rec->f09) {
        case 1:
            rec->f09 = rec->f0E;
            break;
        case 6:
            if (rec->f6E < 0x33) {
                rec->f09 = 5;
            } else if (((StgGrp328 *)grp)->f00 & 0x10) {
                rec->f09 = 9;
            } else {
                Stg_turn_pick_weighted(rec);
            }
            break;
        default:
            if (((StgGrp328 *)grp)->f00 & 0x10) {
                rec->f09 = 9;
            } else {
                Stg_turn_pick_weighted(rec);
            }
            break;
        }
        STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
        rec->f03 &= 0xBF;
        ((StgGrp328 *)grp)->f00 &= 0xFFFE;
    }
    if (((StgGrp328 *)grp)->f34 != 0) {
        ((StgGrp328 *)grp)->f34 -= 1;
    }
    if (((StgGrp328 *)grp)->f36 != 0) {
        ((StgGrp328 *)grp)->f36 -= 1;
    }
    if (*(s16 *)(grp + 0xA) != 0) { /* PS1-layout: signed accesses (lh); the group's f0A is u16 */
        *(s16 *)(grp + 0xA) -= 1; /* PS1-layout */
    }
    if (((StgGrp328 *)grp)->f00 & 0x40) {
        ((StgGrp328 *)grp)->f38 -= 1;
        if (*(s16 *)(grp + 0x38) < 0) { /* PS1-layout: a signed read (lh); the group's f38 is u16 */
            fx = (StgFx *)Pool_take_small_effect();
            ((StgGrp328 *)grp)->f40 = PS1_A(fx);
            if (fx != 0) {
                fx->flag = 5;
                PS1_P(StgFx, ((StgGrp328 *)grp)->f40)->kind = 0x80; /* NEEDED: the group's f40 is reread at each of the three uses (cached in a local: 8 differing lines, 612 -> 604 B) */
                PS1_P(StgFx, ((StgGrp328 *)grp)->f40)->f3 = 0x41;
                PS1_P(StgFx, ((StgGrp328 *)grp)->f40)->pos = rec->pos;
            }
            Pool_defer_class20_free((u8 *)rec);
            Stage_pickup_drop_row(rec, (u8 *)rec + 0x180 /* PS1-layout */, ((StgGrp328 *)grp)->f06);
            Sound_queue_command_at(0xA1, (StgPos *)((u8 *)rec + 0x180) /* PS1-layout */);
        }
    }
}

/* Calls Pool_defer_class20_free(rec). */
void St14_defer_record_3C0_free_6418(u8 *record_bytes) {
    Pool_defer_class20_free(record_bytes);
}

s32 Sce_flag_test(u32 n);

/* Switch on state. 0: state = 1 (2 if f03 has mask 0x80); fAC = 0; the halfword at +0x32C = 0x1E; f330 = 0; f03 &= 0x7F; falls into 1.
 * 1: the halfword at +0x32C -= 1; when it goes below 0, the halfword at +0x328 |= 1.
 * 2: f328 |= 0x20. Then f09 = 3 and the halfword at +0xA = 0 when f03 has mask 0x20 and Sce_flag_test(the halfword at +0x362) != 0, or when f03 lacks mask 0x20 and (f80 <= 0x31FFFF or (the word at +0x33C & PSX_TAG_ADDR_MASK) != 0). */
void Stg_actor_wait_or_wake(StgRec *rec) {
    s32 condition;
    u32 remaining;
    u16 *group_words;

    group_words = (u16 *)((u8 *)rec + 0x328); /* PS1-layout */
    switch (rec->state) {
    case 0:
        rec->state = 1;
        if (rec->f03 & 0x80) {
            rec->state = 2;
        }
        rec->anim_id = 0;
        rec->f32C = 0x1E;
        rec->f330 = 0;
        rec->f03 = (rec->f03 & 0x7F);
        /* fallthrough */
    case 1:
        remaining = group_words[2] - 1;
        group_words[2] = remaining;
        if ((s16)remaining < 0) {
            group_words[0] |= 1;
            return;
        }
        return;
    case 2:
        rec->f328 |= 0x20;
        if (rec->f03 & 0x20) {
            condition = Sce_flag_test((u32)(u16)rec->f362);
            goto block_15;
        }
        if ((u32)rec->f80 > 0x31FFFFU) {
            condition = rec->f33C & PSX_TAG_ADDR_MASK;
block_15:
            if (condition != 0) {
                goto block_16;
            }
        } else {
block_16:
            rec->f09 = 3;
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
        }
        break;
    }
}

/* Mode 1 of the hopping +0x328 actor (entry 1 of its f09 table st14 St14_actor_mode_handlers): turns to face the player. State 0 sets the turn limit
 * f66 = |Bearing_step_yaw(pos, player, f56, 0x800)| >> 3 (an eighth of the angle to the player) and the counter +0x32C = 8; each
 * frame then turns f56 toward the player by at most f66 (the step kept at +0x36C) and counts down, setting group flag 1
 * ("mode done") once the counter is below 0. Wander walk and the approach send here after a wall or a height step. */
void Stg_actor_turn_to_player(StgRec *rec) {
    StgGrp328 *grp = (StgGrp328 *)((u8 *)rec + 0x328); /* PS1-layout: the sub-record at +0x328, viewed as StgGrp328 */
    s32 step;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 1;
        rec->f66 = (u32)(Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, 0x800) < 0 ? -Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, 0x800)
                                                                                      : Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, 0x800)) >> 3;
        grp->f04 = 8;
        grp->f08 = 0;
    case 1:
        *(u16 *)((u8 *)grp + 4) -= 1; /* PS1-layout: unsigned accesses; the group's f04 is s16 */
        if ((s16)*(u16 *)((u8 *)grp + 4) < 0) { /* PS1-layout */
            grp->f00 |= 1;
        }
        step = Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, rec->f66);
        grp->f44 = step;
        rec->f56 = (rec->f56 + step) & 0xFFF;
        break;
    }
}

/* Switch on state. 0: state = 1; fAC = 1; the halfword at +0x330 = 0; falls into 1.
 * 1: if fA6 == 1: Sound_queue_command_at(0xB0, &pos). f56 = (f56 + f66) & 0xFFF; Actor_move_by_heading(rec, 0x34, 0, 0); the word at +0x370 = Contact_move_actor(rec); pos.y = Record_height_probe(rec), fix.y = pos.y << 16.
 * Then: if |pos.y - pos2.y| > 0x20: pos = pos2, fix = fix2, f09 = 1, the halfword at +0xA = 0, f0E = 4 if the halfword at +0x328 has mask 0x10 else 2. Else if the word at +0x370 has a mask in 0xF00: f09 = 1, the halfword at +0xA = 0, f0E = 4 or 2 the same way (pos kept). Else if the halfword at +0x328 has mask 0x10: it |= 1. */
void Stg_actor_wander_walk(StgRec *rec) {
    StgGrp328 *group = (StgGrp328 *)((u8 *)rec + 0x328); /* PS1-layout: the sub-record at +0x328, viewed as StgGrp328 */
    s32 height;
    s32 pos_y;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 1;
        rec->f330 = 0;
    case 1:
        if (rec->fA6 == 1) {
            Sound_queue_command_at(0xB0, &rec->pos);
        }
        rec->f56 = (rec->f56 + rec->f66) & 0xFFF;
        Actor_move_by_heading((u8 *)rec, 0x34, 0, 0);
        group->f48 = Contact_move_actor((u8 *)rec);
        height = Record_height_probe((u8 *)rec);
        rec->pos.y = height;
        ((StgMove *)rec)->fix.y = (u32)height << 16;
        pos_y = rec->pos.y;
        if (pos_y - ((StgMove *)rec)->pos2.y >= 0 ? pos_y - ((StgMove *)rec)->pos2.y >= 0x21 : ((StgMove *)rec)->pos2.y - pos_y >= 0x21) {
            ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
            ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
            rec->f09 = 1;
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            if (group->f00 & 0x10) { /* NEEDED: group->f00 is reread at each use (cached in a local: 23 differing lines, 444 -> 432 B) */
                rec->f0E = 4;
            } else {
                rec->f0E = 2;
            }
        } else if (group->f48 & 0xF00) { /* the arms of the height jump above and of these bits are two copies of the same stores, as the asm has them (not merged into one tail) */
            rec->f09 = 1;
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            if (group->f00 & 0x10) {
                rec->f0E = 4;
            } else {
                rec->f0E = 2;
            }
        } else if (group->f00 & 0x10) {
            group->f00 |= 1;
        }
        break;
    }
}
