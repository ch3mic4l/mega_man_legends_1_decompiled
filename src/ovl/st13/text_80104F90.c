#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "ovl/stgspawnpass.h"
#include "ovl/stgrowspawn.h"
#include "ovl/stgwatch.h"
#include "ovl/titlectl.h"
#include "objhdr.h"
#include "stgqueue.h"
#include "scene.h"
#include "psyq/libc.h"
#include "memmap.h"
#include "playerpos.h"
#include "plwork.h"
#include "psyq/libgpu.h"
#include "gte.h"
#include "stagedata.h"
#include "actorhelpers.h"
#include "nearobj.h"
#include "gamehelpers.h"
#include "mojislot.h"
#include "bearing.h"
#include "stgreq_ids.h"
#include "playerpos.h"
#include "stage_id.h"
#include "entryalias.h"

/* DATA-OK: code, not data. The hex literals here are field offsets, masks and record constants; the unit passed the hygiene check's
 * 1024-literal limit as more of its functions became C. */
void Stg_actor_reaction_turn_quarter(StgRec *arg0);
void Pool_release_small_effect(u8 *arg0);
void Table_lookup_entry_stage(u8 *arg0, u8 *arg1);
void Stg_dispatch_held_burst_phase(StgRec *arg0);
s16 Stg_near_move_speed(StgRec *, s32);
void Moji_work_stop_all(void);
s32 Moji_start_stage_message(s32, s32);
extern s8 Game_work;
void Stg_actor_enter_phase1_clip_0F(void *arg0);
void Pool_defer_classC0_free(u8 *arg0);
void Pool_defer_class20_free(u8 *arg0);
void Pool_defer_classE0_free(u8 *arg0);
void Pool_defer_class60_free(u8 *arg0);
void Pool_defer_class40_free(u8 *arg0);
extern u8 St13_pool_20_handler_rows[];
extern u8 St13_pool_40_handler_rows[];
extern u8 St13_pool_60_handlers[];
extern u8 St13_stage_effect_kind_handlers[];
extern u8 St13_pool_C0_handlers[];
extern u8 St13_pool_E0_handlers[];
void Stg_install_kind_handlers(void);
void Stg_area_start_transition_0_on_flag_7B0(TitleCtl *);
void St13_idle_area_0A_and_0D(TitleCtl *);
void Scene_spawn_list(void *);
extern u8 St13_area_11_spawn_list[];
void St13_spawn_list_set_FF_72A4_11(TitleCtl *);
void St13_clear_scene_flags_621_to_63A(void);
extern s32 St13_area_12_spawn_list;
void St13_start_entry_script_and_clear_scene_flags(TitleCtl *);
s32 Stg_flag_1FF_set(TitleCtl *);
void Sce_flag_clear(u32 arg0);
extern u32 St13_actor_chaser_handlers[];
void St13_dispatch_actor_chaser(ObjHdr *arg0);
void Stg_actor_idle_until_hit(StgRec *);
void Stg_actor_anim_then_return_to_chase(StgRec *);
void Stg_dispatch_zero_or_other_state(StgRec *arg0);
void Stg_actor_chase_lead_in(StgRec *);
void Stg_actor_chase_player(StgRec *);
void Stg_dispatch_zero_or_other_state_b(StgRec *arg0);
void Stg_step_actor_chaser_mode_03_idle(StgRec *);
void Stg_actor_charge_until_anim_end(StgRec *);
void Stg_actor_turn_until_anim_end(StgRec *);
void Stg_dispatch_zero_or_other_state_c(StgRec *arg0);
extern u32 St13_actor_chaser_knockdown_handlers[];
void Stg_dispatch_state(StgRec *arg0);
void Stg_actor_return_to_chase(u8 *arg0);
void St13_defer_class40_free_1D1C(StgRec *arg0);
extern u32 St13_spark_emitter_handlers[];
void St13_dispatch_spark_emitter(ObjHdr *arg0);
void Stg_throwable_set_break_fx(StgRec *arg0, StgFx *arg1);
void Stg_fill_position_effect_19(StgRec *arg0, StgFx *arg1);
extern u32 St13_enemy_shot_handlers[];
void St13_dispatch_enemy_shot(ObjHdr *arg0);
void Stg_enemy_shot_release(StgRec *arg0);
extern u32 St13_leaper_handlers[];
void St13_dispatch_leaper(ObjHdr *arg0);
void Stg_leaper_tilt_forward(StgRec *);
void Stg_leaper_walk_step(StgRec *);
void Stg_dispatch_zero_or_other_state_d(StgRec *arg0);
void Stg_leaper_turn_to_player(StgRec *);
void Stg_leaper_approach_step(StgRec *);
void Stg_dispatch_zero_or_other_state_e(StgRec *arg0);
void Stg_leaper_leap_air(StgRec *);
void Stg_leaper_leap_rebound_fall(StgRec *);
void Stg_dispatch_zero_or_other_state_f(StgRec *arg0);
void St13_defer_record_10C_free_45F8(StgRec *arg0);
extern u32 St13_sprite_fx_handlers[];
void St13_dispatch_sprite_fx(ObjHdr *arg0);
void Stg_sprite_fx_fade_shrink(StgRec *arg0);
extern u32 St13_fx_subtype_handlers[];
void Stg_dispatch_subtype(ObjHdr *arg0);
extern u32 St13_wandering_spark_handlers[];
void St13_dispatch_wandering_spark(StgFx *arg0);
extern u32 St13_watch_handlers[];
void St13_dispatch_watch(ObjHdr *arg0);
void Stg_watch_update(StgRec *);
extern s8 D_800C1B61[];
extern u32 St13_watch_lists_by_stage[];
extern s8 Game_stage[];
extern u8 St13_watch_spawn_pairs[];
extern u8 St13_watch_first_spawn_id;

/* Sets f00 = 1, the bytes at +0x1C and +0x1D = -1, the word at +0x14 = an entry of
 * St13_watch_lists_by_stage[Game_stage[0]] indexed by D_800C1B61[0], the word at +0x18 = 0, the pair St13_watch_spawn_pairs =
 * -1 and St13_watch_first_spawn_id = 0xFF. Then by Game_stage[0] (0, 9, 14, 19, 20, 26, 29) calls Sce_flag_clear
 * with a different code each, sets f08 = 1 and calls Stg_watch_update(record).
 * Slot 0 of the watch record's state table St13_watch_handlers (indexed by f08; slot 1 Stg_watch_update). */
void Stg_watch_init(StgRec *rec) {
    u32 first;

    StgWatchArea *watch = (StgWatchArea *)((u8 *)rec + 0x14); /* PS1-layout: the watch record's own fields (include/ovl/stgwatch.h); f09 and key are its signed bytes 0x1D and 0x1C */

    rec->f00 = 1;
    watch->f09 = -1;
    watch->key = -1;
    /* the table word is read before the +0x18 store, as the original does (a temporary kept for the match) */
    first = PS1_P(u32, St13_watch_lists_by_stage[Game_stage[0]])[D_800C1B61[0]];
    STG_SET_HALF_PAIR(rec->pos.z, rec->pos.w, 0, 0);
    STG_SET_HALF_PAIR_WORD(rec->pos.x, rec->pos.y, first);
    *(s8 *)St13_watch_spawn_pairs = -1;
    St13_watch_first_spawn_id = 0xFF;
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

/* MATCHING since m7-fableswarm1 (FUNCTIONAL before); its functest is kept (src/pc/functest/st00_Stg_watch_update.c, its second unit). */
extern u32 Pool_class20_in_use, Pool_class60_in_use, Pool_classE0_in_use;
extern u32 Pool_class40_in_use[]; /* declared again below */
extern u32 St13_watch_prev_class40_mask, St13_watch_prev_class20_mask, St13_watch_prev_class60_mask, St13_watch_prev_classE0_mask;
void Sce_flag_set(u32);

/* The same function as st00's Stg_watch_update (identical asm under masking of the relocations; include/ovl/stgwatch.h). Walks the record's watch list (StgWatchArea `list`, the word +0x14; entries StgWatch up to the one whose first halfword is -1) with the pairs of bytes St13_watch_spawn_pairs
 * (a slot number of the entry's targets, a code; the list ends at a code of 0xFF, the first code is St13_watch_first_spawn_id, which is 0xFF for an empty list):
 *   - an entry whose key is the area's `key` (the record's signed byte +0x1C): for each pair whose code names one of the four pad classes and whose bit changed
 *     (set in the copy and different now: the bit 31 - (code & 0x1F)), the flag number at +0x14 of the entry's target record `slot` is set (Sce_flag_set);
 *   - another entry, when the player's cell is inside its box ((x >> 9) - x0 below w, same for z): the area's `current` (the record's word +0x18) = the entry's address and
 *     its byte +8 = 2 and, unless byte +0x1C is -1 or St13_watch_first_spawn_id is 0xFF, for each pair of a class: the object Nearobj_lookup_id(code) is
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
                    if (key != -1 && (slot = St13_watch_spawn_pairs, St13_watch_first_spawn_id != 0xFF)) {
                        code = slot + 1; /* PS1-layout: a pair is two bytes (slot, code); `code` walks the code bytes */
                        do {
                            switch (Pool_class_of_id(*code)) {
                            case 0x20: {
                                StgRec *object = (StgRec *)Nearobj_lookup_id(*code);

                                work_b = (Pool_class20_in_use ^ St13_watch_prev_class20_mask) & St13_watch_prev_class20_mask;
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

                                work_b = (Pool_class40_in_use[0] ^ St13_watch_prev_class40_mask) & St13_watch_prev_class40_mask;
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

                                work_b = (Pool_class60_in_use ^ St13_watch_prev_class60_mask) & St13_watch_prev_class60_mask;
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

                                work_b = (Pool_classE0_in_use ^ St13_watch_prev_classE0_mask) & St13_watch_prev_classE0_mask;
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
            } else if (slot = St13_watch_spawn_pairs, St13_watch_first_spawn_id != 0xFF) {
                code = slot + 1; /* PS1-layout: as above */
                do {
                    switch (Pool_class_of_id(*code)) {
                    case 0x20:
                        work_b = (Pool_class20_in_use ^ St13_watch_prev_class20_mask) & St13_watch_prev_class20_mask;
                        work_a = *code & 0x1F;
                        if ((work_b & ((1u << 31) >> work_a)) != 0) {
                            Sce_flag_set(*(u32 *)(PS1_P(u8, ent->targets) + (s8)*slot * 24 + 0x14));
                        }
                        code += 2;
                        break;
                    case 0x40:
                        work_b = (Pool_class40_in_use[0] ^ St13_watch_prev_class40_mask) & St13_watch_prev_class40_mask;
                        work_a = *code & 0x1F;
                        if ((work_b & ((1u << 31) >> work_a)) != 0) {
                            Sce_flag_set(*(u32 *)(PS1_P(u8, ent->targets) + (s8)*slot * 24 + 0x14));
                        }
                        code += 2;
                        break;
                    case 0x60:
                        work_b = (Pool_class60_in_use ^ St13_watch_prev_class60_mask) & St13_watch_prev_class60_mask;
                        work_a = *code & 0x1F;
                        if ((work_b & ((1u << 31) >> work_a)) != 0) {
                            Sce_flag_set(*(u32 *)(PS1_P(u8, ent->targets) + (s8)*slot * 24 + 0x14));
                        }
                        code += 2;
                        break;
                    case 0xE0:
                        work_b = (Pool_classE0_in_use ^ St13_watch_prev_classE0_mask) & St13_watch_prev_classE0_mask;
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
    St13_watch_prev_class20_mask = Pool_class20_in_use;
    St13_watch_prev_class40_mask = Pool_class40_in_use[0];
    St13_watch_prev_class60_mask = Pool_class60_in_use;
    St13_watch_prev_classE0_mask = Pool_classE0_in_use;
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
/* Walks the StgSpawnEnt list of the header at the word +0x18 until id == -1; for each entry whose
 * Sce_flag_test(flag) == 0, by cls 0x20/0x40/0x60/0xE0 calls
 * Pool_take_class20_actor/80031498/80031518/80031734 and, if it returns non-NULL, fills the new object from
 * the entry and appends (code, index) to the St13_watch_spawn_pairs pair list. After the loop writes the pair
 * terminator (-1, 0xFF), bytes +0x1C and +0x1D from the header's h2 and h0, and f08 = 1.
 * Slot 2 of the watch record's state table St13_watch_handlers (indexed by f08; slot 1 Stg_watch_update). */
void Stg_watch_spawn_list(StgRec *rec) {
    /* PS1-layout: the word +0x18 and the bytes 0x1C and 0x1D of the record */
    s32 i = 0;
    StgSpawnHdr *hdr = PS1_P(StgSpawnHdr, *(u32 *)((u8 *)rec + 0x18 /* PS1-layout */));
    StgSpawnEnt *e = PS1_P(StgSpawnEnt, hdr->list);
    u8 *pair = St13_watch_spawn_pairs;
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
    rec->f08 = 1;
}

extern u32 St13_object_subtype_handlers[];

/* Calls St13_object_subtype_handlers[f3](record). */
void Stg_dispatch_subtype_b(ObjHdr *h) {
    StgFx *fx = (StgFx *)h;
    PS1_FN(StgFxFn, St13_object_subtype_handlers[fx->f3])(fx);
}

extern u32 St13_entry_object_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St13_entry_object_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St13_dispatch_entry_object(StgFx *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St13_entry_object_handlers[obj->f08])(obj);
}

s32 Actor_end_check(u8 *);
extern s16 D_800C1CA4[];
extern s16 D_800C1CA6;
extern s16 D_800C1CA8;
extern s16 D_800C1CAA;
extern s32 St13_entry_object_ground_probe_vector[3];
extern u8 St13_entry_object_default_reach_box[];
extern u8 St13_entry_object_alternate_reach_box[];
void Stg_entry_object_step(StgRec *arg0);

/* The same body as st14 Stg_init_entry_object (the setup of a stage entry object; see there). */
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
        obj->f10 = (s32)PS1_A(St13_entry_object_default_reach_box);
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
                *(u32 *)p2c = Map_probe_floor(pos, St13_entry_object_ground_probe_vector, 0, 0xFFFF);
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
            obj->f10 = (s32)PS1_A(St13_entry_object_default_reach_box);
        } else {
            obj->f10 = (s32)PS1_A(St13_entry_object_alternate_reach_box);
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
extern u32 St13_entry_object_state_handlers[];

/* Calls St13_entry_object_state_handlers[byte at +9](record), then Hit_queue_test(record, 5, -1, 0). */
void Stg_entry_object_step(StgRec *rec) {
    PS1_FN(StgFn, St13_entry_object_state_handlers[rec->f09])(rec);
    Hit_queue_test((u8 *)rec, 5, -1, 0);
}

/* Hands the record `rec` back to the 0x50-byte actor pool at Pool_classE0_records: one call of Pool_defer_classE0_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St13_defer_classE0_free_5EF4(StgRec *rec) {
    Pool_defer_classE0_free((u8 *)rec);
}

extern u32 D_80098A58;

/*
 * Phase 0 of the entry object, a lift (St13_entry_object_state_handlers[0], run by Stg_entry_object_step; phases 1 and 2 are Stg_lift_slide_to_limit and
 * Stg_lift_carry_player). The body tests the stage number, 0xE, 0x13 or 0x14, and scene flags 0x49, 0x6B and 0x64B. State +0x0A 0 waits: the player's heading rot.y has to lie between the object's heading
 * (the halfword at +0x32) + 0x620 and + 0x9E0 and the player has to be bound to the object (f184 holds its address); then the state goes to 1, the player's
 * binding is cleared, bit 6 of its byte +0xBD is set and a sound request goes out (0x13 in stages 0xE and 0x14, 0x17 when the byte +0x05 is 0, else 6 unless
 * flag 0x49 is set). State 1 reads D_80098A58 (as 0 when flag 0x49 is set): with a non-negative value whose low byte is 0 and Actor_end_check(player) true it
 * starts the use animation (sound 0x178, the byte +0x0E set to +-0xC or 4/0xC and the sub-state +0x09 to 1, 2 or 5, and for +0x05 & 0xF == 2 it
 * puts the player in mode 3 with its position saved at +0x428..+0x442); otherwise it clears bit 6 of the player's +0xBD and goes back to state 0.
 */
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
 * 0x179. Also in st0e, st14. */
void Stg_lift_slide_to_limit(StgRec *obj) {
    s32 dist;
    s32 new_y;
    s16 step; /* s16: the signed step is loaded as lbu + sll/sra 24 only through a halfword temp */

    /* PS1-layout: the object's y (f38.y) is read and written as the unsigned halfword at +0x3A, as in Stg_lift_carry_player */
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

extern s32 D_800B55DC;
extern u16 D_800B55EA;
extern s16 D_800B5206[];
void Actor_work_clear(u8 *);

/* A lift step: the object's y moves by f0E a frame toward the limit f2C, carrying the player (Player_work +0x43A, or
 * D_800B55EA in other stages); at the limit it frees the player (Actor_work_clear), clears its state and plays sound 0x177.
 * PS1-layout: Player_work +0x42C / +0x43A have no named fields, and the object's y is read and written as a plain halfword
 * at +0x3A (the named f38.y lets cc1 hoist the D_800B55EA load above the store; the halfword view keeps the original's order).
 * Also in st0e, st14. */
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
extern s16 D_800C3560[], D_800C3562[], D_800C3564[], D_800C356A[];
extern s8 D_800C356C;
s32 Sound_queue_command_at(s32 arg0, StgPos *arg1);

/* Plays sound 0x179 and loads a fixed camera entry (D_800C3560..D_800C3571, D_800C356C = 1) chosen by the stage, then
 * f09++. Also in st0e, st14. */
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

extern s16 Fade_timer;
/* When D_800C356C == 2 and Fade_timer == 0: D_800C356C += 1 and Actor_work_clear(Player_work). */
void Stg_entry_object_wait_camera_reset_player(StgRec *rec) {
    if (D_800C356C == 2 && Fade_timer == 0) {
        D_800C356C += 1;
        Actor_work_clear(Player_work);
    }
}

/* When mask 0x08000000 of D_80098A58 is clear: f0E = 4, f09 = 2, Sound_queue_command_at(0x176, &f38),
 * Moji_start_stage_message(0, 0x1B). */
void Stg_entry_object_wait_text_start_carry(StgRec *rec) {
    if (!(D_80098A58 & 0x08000000)) {
        rec->f0E = 4;
        rec->f09 = 2;
        Sound_queue_command_at(0x176, &rec->f38);
        Moji_start_stage_message(0, 0x1B);
    }
}

extern u32 St13_burst_object_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St13_burst_object_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St13_dispatch_burst_object(StgFx *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St13_burst_object_handlers[obj->f08])(obj);
}

/* Sets the words at +0x18..+0x34 to 0x1000/0 (identity scale), the halfwords at
 * +0x30/+0x32/+0x34 = 0, mask 0x06 ORed into byte 0, RotMatrixYXZ from the vector at +0x30 into
 * the matrix at +0x18, Table_lookup_entry_stage(b, b + 3), f08 = 1, f09 = 0, the word at +0x40 = 0x2C808080,
 * then Stg_dispatch_held_burst_phase(record). */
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
    r->f00 |= 6;
    RotMatrixYXZ((SVECTOR *)(b + 0x30) /* PS1-layout */, (MATRIX *)(b + 0x18) /* PS1-layout */);
    Table_lookup_entry_stage(b, b + 3 /* PS1-layout: record flags byte +3 */);
    r->f08 = 1;
    r->f09 = 0;
    r->f40 = 0x2C808080;
    Stg_dispatch_held_burst_phase(r);
}

extern u32 St13_burst_object_phase_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St13_burst_object_phase_handlers holds at the record's byte f09 (offset 0x09), with the record as its argument. */
void Stg_dispatch_held_burst_phase(StgRec *obj) {
    PS1_FN(StgFn, St13_burst_object_phase_handlers[obj->f09])(obj);
}

/* Hands the record `rec` back to the 0x50-byte actor pool at Pool_classE0_records: one call of Pool_defer_classE0_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St13_defer_classE0_free_69F4(StgRec *rec) {
    Pool_defer_classE0_free((u8 *)rec);
}

extern s8 Player_work_carry;
extern u32 Player_work_carry_addr;
/* When Player_work_carry != 0 and Player_work_carry_addr equals the record's address: f09 = 1, f03 = 2,
 * Sound_queue_command_at(0x113, &f38), Table_lookup_entry_stage(record, &f03), f0D = 0x1E. Hit_queue_test(record, 5,
 * -1, 0) is called in every case. */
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

void Contact_clear_carry_links(s32 arg0);
void func_8010D9F8(s32, s32, s32, void *);

/* After the f0D delay, 16 calls of overlay-local func_8010D9F8(0, kind, 1, &p) (a stale instruction tail: the PC
 * build stops there) on a square around a point 0x301 above the object, Contact_clear_carry_links, scene flag 0x60C when f05
 * is set; then f08 = 2 and sound 0x114. Same body as st0e Stg_spawn_burst_square_and_finish and st14 St14_call_stale_tail_at_square_offsets. */
void St13_call_stale_tail_at_square_offsets(StgRec *rec) {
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
    func_8010D9F8(0, 4, 1, &p);
    p.x -= 0x3E;
    p.z -= 0x3E;
    func_8010D9F8(0, 5, 1, &p);
    p.x -= 0x3E;
    func_8010D9F8(0, 6, 1, &p);
    p.x -= 0x3E;
    func_8010D9F8(0, 6, 1, &p);

    p.x = rec->f38.x;
    p.z = rec->f38.z;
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

    p.x = rec->f38.x;
    p.z = rec->f38.z;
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

    p.x = rec->f38.x;
    p.z = rec->f38.z;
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

    Contact_clear_carry_links((s32)PS1_A(rec));
    if (rec->f05 != 0) {
        Sce_flag_set(0x60CU);
    }
    rec->f08 = 2;
    Sound_queue_command_at(0x114, &rec->f38);
}


/* Runs the state handler of a stage record: calls the function that the table St13_burst_object_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St13_dispatch_burst_object_b(StgFx *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St13_burst_object_handlers[obj->f08])(obj);
}

/* Subtype 3 of St13_object_subtype_handlers, the table Stg_dispatch_subtype_b calls by an object's subtype byte f3 (the same eight
 * slots as st0e's St0e_object_subtype_handlers): an empty step, so a subtype-3 object does nothing. */
void Stg_step_subtype_3_idle(StgFx *fx) {}

typedef void StgFnU8(u8 *);

extern u32 St13_player_contact_handlers[];

/* Calls St13_player_contact_handlers[f08](record), then RotMatrixYXZ from the vector at +0x30 into the matrix at
 * +0x18 and ScaleMatrix on it with (0x1000, 0x1000, 0x1000). */
void Stg_player_contact_frame_update(StgFx *h) {
    StgRec *rec = (StgRec *)h;
    VECTOR scale;

    PS1_FN(StgFn, St13_player_contact_handlers[rec->f08])(rec);
    RotMatrixYXZ((SVECTOR *)((u8 *)rec + 0x30) /* PS1-layout */, (MATRIX *)((u8 *)rec + 0x18) /* PS1-layout */);
    scale.vx = 0x1000;
    scale.vy = 0x1000;
    scale.vz = 0x1000;
    ScaleMatrix((MATRIX *)((u8 *)rec + 0x18) /* PS1-layout */, &scale);
}

s32 Map_tile_in_stage_rect(s32 arg0, s16 *arg1);

/* Set-up of a st13 stage record: zeroes the three halfwords at +0x30, sets bits 1 and 2 of f00, runs Table_lookup_entry_stage on it,
 * stores its draw constants (colour word 0x2C808080: code 0x2C, grey 0x80) and then, for one of two fixed map coordinates picked by
 * f0C, has Stage_idx_swap_node install the HED node of key 0x61302 / 0x61402 in the IDX slot Map_tile_in_stage_rect gives (the record's
 * position is not set from them). Twins: st0e Stg_init_and_set_tile_node, st14 Stg_init_and_set_tile_node. */
void Stg_init_and_set_tile_node(StgRec *rec) {
    s16 spawn_pos[3];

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
        spawn_pos[0] = -0x900;
        spawn_pos[1] = -0x12B;
        spawn_pos[2] = -0x2300;
        Stage_idx_swap_node(Map_tile_in_stage_rect(2, spawn_pos), 0x61302);
    } else {
        spawn_pos[0] = -0x1700;
        spawn_pos[1] = -0x2AB;
        spawn_pos[2] = -0x2300;
        Stage_idx_swap_node(Map_tile_in_stage_rect(2, spawn_pos), 0x61402);
    }
}

extern u32 St13_player_contact_state_handlers[];

/* Slot 1 of the contact object's state table (run by f08): runs the sub-state by f09, starting with Stg_player_contact (0), which sets f09 to 1 on a hit.
 * Runs the state handler of a stage record: calls the function that the table St13_player_contact_state_handlers holds at the record's byte f09 (offset 0x09), with the record as its argument. */
void Stg_player_contact_state_run(StgRec *obj) {
    PS1_FN(StgFn, St13_player_contact_state_handlers[obj->f09])(obj);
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

/* f09 state 1 of the contact object's sub-state table (St13_player_contact_state_handlers[1]), after Stg_player_contact sets f09 = 1 on a hit:
 * each tick turns the Z angle f34 (the SVECTOR at f30 that the frame update turns into its matrix) by -0x50, kept
 * in 0..0xFFF; once it is 0xC00 or less (a quarter turn from 0) clamps it to 0xC00 and f09 = 2, the empty state. */
void Stg_player_contact_tip_over(StgRec *rec) {
    s32 ang;

    ang = (*(u16 *)&rec->f34 - 0x50) & 0xFFF;
    *(u16 *)&rec->f34 = ang;
    if (ang < 0xC01) {
        *(u16 *)&rec->f34 = 0xC00U;
        rec->f09 = 2;
    }
}

/* f09 state 2 of the contact object's sub-state table St13_player_contact_state_handlers, after Stg_player_contact_tip_over: empty, so the
 * tipped object stays as it is (as in st0e). */
void Stg_player_contact_idle_after_tip_over(StgRec *rec) {}

/* State 2 of the player-contact object's table (slot 1 Stg_player_contact_state_run): the release.
 * Hands the record `rec` back to the 0x50-byte actor pool at Pool_classE0_records: one call of Pool_defer_classE0_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void Stg_player_contact_release(StgRec *rec) {
    Pool_defer_classE0_free((u8 *)rec);
}

/* Subtype 5 of St13_object_subtype_handlers (Stg_dispatch_subtype_b, by f3), between Stg_player_contact_frame_update and
 * Stg_hit_switch_frame_update: an empty step, as in st0e. */
void Stg_step_subtype_5_idle(StgFx *fx) {}

extern u32 St13_hit_switch_handlers[];

/* Calls St13_hit_switch_handlers[f08](r), then builds the matrix at +0x18 with RotMatrixYXZ from a zero rotation
 * and scales it with ScaleMatrix by (0x1000, f2C, 0x1000). */
void Stg_hit_switch_frame_update(StgFx *h) {
    StgRec *r = (StgRec *)h;
    SVECTOR rot;
    VECTOR scale;

    PS1_FN(StgFn, St13_hit_switch_handlers[r->f08])(r);
    rot.vx = 0;
    rot.vy = 0;
    rot.vz = 0;
    RotMatrixYXZ(&rot, (MATRIX *)((u8 *)r + 0x18) /* PS1-layout */);
    scale.vx = 0x1000;
    scale.vy = r->f2C;
    scale.vz = 0x1000;
    ScaleMatrix((MATRIX *)((u8 *)r + 0x18) /* PS1-layout */, &scale);
}


/* Sets the words at +0x18, f20, f28 to 0x1000 and f1C, f24, f30, f34 to 0, ORs mask 0x06
 * into f00, calls Table_lookup_entry_stage(r, &f03), sets f08 = 1, f09 = 0, state = 0, f40 = 0x2C808080 and
 * f2C = 0x1000 (f2C is first cleared, then set last). */
void Stg_hit_switch_init(StgRec *r) {
    STG_SET_HALF_PAIR(r->pos.z, r->pos.w, 0x1000, 0); /* one word store: the matrix's first word (0x1000, 0) */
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

extern u32 St13_hit_switch_state_handlers[];

/* If the word at +0x48 is nonzero sets f09 = 1; calls Nearobj_append_single with a copy of f38 lowered by
 * 0x28 in y and 0x80 in z, passing f01 and the +0x48 word's address; then calls St13_hit_switch_state_handlers[f09](r)
 * and clears the +0x48 word. */
void Stg_hit_switch_step(StgRec *rec) {
    StgPos pos;
    s32 *tail = (s32 *)((u8 *)rec + 0x48); /* PS1-layout: the word over f48 and the next halfword */

    if (*tail != 0) {
        rec->f09 = 1;
    }
    pos = rec->f38;
    pos.y -= 0x28;
    pos.z -= 0x80;
    Nearobj_append_single((u8 *)&pos, 0x3C, 0, 0xC000, rec->f01, (u8 *)tail, 0x04000000, 0, 0x80);
    PS1_FN(StgFn, St13_hit_switch_state_handlers[rec->f09])(rec);
    STG_SET_HALF_PAIR(rec->vel_z, rec->f4A, 0, 0); /* one word store (the +0x48 word) */
}

/* Hands the record `rec` back to the 0x50-byte actor pool at Pool_classE0_records: one call of Pool_defer_classE0_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St13_defer_classE0_free_7318(StgRec *rec) {
    Pool_defer_classE0_free((u8 *)rec);
}

/* f09 state 0 of the hit switch's sub-state table St13_hit_switch_state_handlers: the switch before a hit. Empty; Stg_hit_switch_step sets
 * f09 = 1 (Stg_hit_switch_press) when the hit word is nonzero (as in st0e). */
void Stg_hit_switch_idle_unpressed(StgRec *rec) {}

/* For f05 of 0, 1 or 2 takes scene flag 0x605, 0x606 or 0x604: if it is clear, plays sound 0x11E at f38; then sets it. Then sets f2C to
 * 0x10, f09 to 2 and f0B to 0x80. */
/* Checks scene flags for the record selection, plays its sound and sets its timer.
 * The hit switch's press state: f09 slot 1 of St13_hit_switch_state_handlers, between the empty slot 0 and
 * Stg_hit_switch_hold_release (slot 2), which undoes the scale and clears the flag (m7-stgapply53 r1). */
/* Equivalence test (kept): src/pc/functest/st13_Stg_hit_switch_press.c (the three flags, the sound only on a clear flag, the call order, the final stores). */
/* FAKEMATCH(D7): the &rec->f2C pointer formed at entry is held across up to three calls (Sce_flag_test, Sound_queue_command_at, Sce_flag_set) to its one store (D7, refused 2026-11-02; R2 scope: exactly one call, 2026-11-11 11:25) */
void Stg_hit_switch_press(StgRec *rec) {
    u32 flag_choice = rec->f05;
    u32 *timer = &rec->f2C; /* D7 R2 (2026-11-11): addiu s1,s0,0x2C before the flag/sound calls; real member, one later store. */

    if (flag_choice == 0) {
        if (Sce_flag_test(0x605) == 0) {
            Sound_queue_command_at(0x11E, &rec->f38);
        }
        Sce_flag_set(0x605);
    } else if (flag_choice == 1) {
        if (Sce_flag_test(0x606) == 0) {
            Sound_queue_command_at(0x11E, &rec->f38);
        }
        Sce_flag_set(0x606);
    } else if (flag_choice == 2) {
        if (Sce_flag_test(0x604) == 0) {
            Sound_queue_command_at(0x11E, &rec->f38);
        }
        Sce_flag_set(0x604);
    }
    *timer = 0x10;
    rec->f09 = 2;
    rec->f0B = 0x80;
}

/* While f0B is nonzero, decrements it and returns. Then sets the word at +0x2C to 0x1000 and f09 =
 * 0, and calls Sce_flag_clear(0x605), (0x606) or (0x604) for f05 == 0, 1 or 2 (nothing for other
 * values). */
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

extern u32 St13_switch_gate_handlers[];

/* Calls St13_switch_gate_handlers[f08](r), then builds the matrix at +0x18 with RotMatrixYXZ from rotation (0,
 * 0x400, 0) and scales it with ScaleMatrix by (0x1000, f2C, 0x1000). */
void Stg_switch_gate_frame_update(StgFx *h) {
    StgRec *r = (StgRec *)h;
    SVECTOR rot;
    VECTOR scale;

    PS1_FN(StgFnU8, St13_switch_gate_handlers[r->f08])((u8 *)r);
    rot.vx = 0;
    rot.vy = 0x400;
    rot.vz = 0;
    RotMatrixYXZ(&rot, (MATRIX *)((u8 *)r + 0x18) /* PS1-layout */);
    scale.vx = 0x1000;
    scale.vy = r->f2C;
    scale.vz = 0x1000;
    ScaleMatrix((MATRIX *)((u8 *)r + 0x18) /* PS1-layout */, &scale);
}

void Stg_scene_flag_wait_and_shrink(u8 *);

/* Stg_obj_init_child: first-mode handler of a stage record (obj), reached through the overlay's handler table. Sets the words +0x18, +0x20 and +0x28 to 0x1000 and
 * +0x1C, +0x24, +0x30 and +0x34 to 0, and sets the word +0x2C to 0 and, later in the function, to 0x1000 through a saved pointer (the original
 * stores through a pointer); ORs 6 into the flags byte f00, calls Table_lookup_entry_stage(obj, &f03) in stage 0xE (Game_stage[0]) and with &f0C in any other
 * stage, sets f40 = 0x2E808080, mode 1, sub-mode 0 and state 0, makes a child record with Pool_take_classE0_object (which clears some of its header fields and sets its byte +6 to 3)
 * and, if there is one, initialises it: f00 = 1, type f02 = 0x16, the bytes f03, f0C..f0F, the mode and sub-mode and the state set to 0 and the position f38 set to a point the stage chooses
 * ((0x4FE, -0x256, 0xB00) in stage 0xE, (-0x100, -0xDC, 0x300) otherwise); no other field of the child is written here. The child's address is stored at obj +0x48, then
 * the overlay's next setup routine is called with obj. What the child is for is not known. */
/* Initializes the object and its child, then runs the next setup step.
 * The child purpose and the remaining offset fields are unidentified. */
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
    u32 *timer = &obj->f2C; /* R2: real member address across one call. */
    StgChild16Rec *child;

    PS1_SET_HALF_PAIR(obj->pos.z, obj->pos.w, 0x1000, 0);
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
    *timer = 0x1000;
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
        PS1_SET_HALF_PAIR_WORD(obj->vel_z, obj->f4A, PS1_A(child));
    }
    Stg_scene_flag_wait_and_shrink((u8 *)obj);
}


/* State step of a record: calls Nearobj_append_single with the position f38 lowered by 0x96 and the address of +0x30. In state 0, when scene flag 0x605
 * (0x608 in stage 0xE) is set, calls func_80053A30 and Moji_start_stage_message(0, 9), sets state = 1 and sets bit 6 of D_800B526D. In state 1 (while the
 * signed D_80098A58 is >= 0), when scene flag 0x608 (0x60B in stage 0xE) is set and the low byte of D_80098A58 is 0: plays sound 0x17A once (f0B);
 * then if f2C is non-zero it subtracts 0x40 from f2C and returns, otherwise it sets f08 = 2, clears bit 6 of Player_work fBD, sets scene flag 0x1E (stage 0xE)
 * or 0x27, sets f08 = 2 on the object whose address is at +0x48, calls Fade_start_task(8) and returns. In every other state-1 case it clears bit 6 of
 * fBD, sets state = 0 and clears scene flag 0x608 (stage 0xE) or 0x605 (stage 0x14). */
/* Runs the scene-flag wait and timer step, updating the player and child on completion.
 * The owning scripted object is unidentified. */
/* FAKEMATCH(D7): the f2C address survives several calls; outside the one-call R2 exception (2026-11-11). */
void Stg_scene_flag_wait_and_shrink(u8 *header) {
    StgRec *rec = (StgRec *)header; /* table handler type */
    StgPos marker_pos;
    u32 scene_flag;
    PL_WORK *pl = (PL_WORK *)Player_work;
    u32 *timer = &rec->f2C; /* addiu s4,s0,0x2C (after Nearobj_append_single) precedes Sce_flag_test and later calls. */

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
            if ((u8)D_80098A58 == 0) { /* NEEDED: removing (u8): 1 differing line, same size. */
                if (rec->f0B == 0) {
                    Sound_queue_command_at(0x17A, &rec->f38);
                    rec->f0B++;
                }
                if (*timer != 0) {
                    *timer -= 0x40;
                    return;
                }
                rec->f08 = 2;
                pl->fBD &= 0xBF;
                if (Game_stage[0] == STAGE_CARDON_RUINS) {
                    Sce_flag_set(0x1E);
                } else {
                    Sce_flag_set(0x27);
                }
                PS1_P_LOW(StgRec, ((StgChildLinkRec *)rec)->child)->f08 = 2; /* no null test in the asm: a zero link (Pool_take_classE0_object full) stores to low RAM +8 */
                Fade_start_task(8);
                return;
            }
            pl->fBD &= 0xBF;
            rec->state = 0;
            if (Game_stage[0] == STAGE_CARDON_RUINS) {
                Sce_flag_clear(0x608);
            } else if (Game_stage[0] == STAGE_LAKE_RUINS) {
                Sce_flag_clear(0x605);
            }
        } else {
            pl->fBD &= 0xBF;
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

extern u32 St13_player_area_trigger_lists[];

/* Scans the stage's 10-byte area trigger records for the first rectangle containing the player.
 * Stores the matching row index and handler mode for the area dispatcher. */
void St13_find_player_area_trigger(StgRec *area) {
    u8 *row;
    s32 row_index;
    /* matching form: s16 `dx` (as s32: 35 differing lines, 264 -> 260 B); s16 `dz` (as s32: 5 differing lines, same size) */
    s16 dx;
    s16 dz;
    PL_WORK *player = (PL_WORK *)Player_work;

    row = PS1_P(u8, St13_player_area_trigger_lists[D_800C1B61[0]]);
    switch (area->f09) {
    case 0:
        if (row == NULL) {
            Pool_defer_classE0_free((u8 *)area);
            return;
        }
        area->f09 = area->f09 + 1;
    case 1:
        if ((s8)row[9] == -1) { /* PS1-layout */
            return;
        }
        row_index = 0;
        do {
            dx = player->pos.x - *(u16 *)row;
            dz = player->pos.z - *(u16 *)(row + 2); /* PS1-layout */
            if ((u32)dx < *(u16 *)(row + 4) && (u32)dz < *(u16 *)(row + 6)) { /* PS1-layout */
                area->f0C = row_index;
                area->f08 = area->f08 + 1;
                area->f09 = row[9]; /* PS1-layout */
                return;
            }
            row += 10;
            row_index++;
        } while ((s8)row[9] != -1); /* PS1-layout */
        break;
    }
}

/* If Sce_flag_test(0x4C) and Sce_flag_test(0x644) are both 0: Sce_flag_set(0x644),
 * Moji_start_stage_message(4, 7). The byte at +8 (f08) is cleared in every case. */
void St13_request_area_message_once(StgRec *area, u32 entry, s32 mode_offset) {
    if ((Sce_flag_test(0x4CU) == 0) && (Sce_flag_test(0x644U) == 0)) {
        Sce_flag_set(0x644U);
        Moji_start_stage_message(4, 7);
    }
    area->f08 = 0;
}

extern s8 D_800B5224[];

/* Waits for the player transition byte to clear and requests message 9 if the player is high enough. */
void St13_request_message_09_after_player_transition(StgRec *area, u32 entry, s32 mode_offset) {
    switch (area->state) {
    case 0:
        if ((Sce_flag_test(0x4C) != 0) || (Sce_flag_test(0x645) != 0) || (D_800B5224[0] == 0)) {
            area->f08 = 0;
            area->f09 = 0;
            return;
        }
        area->state = area->state + 1;
        return;
    case 1:
        if (D_800B5224[0] == 0) {
            if (D_800B51C6[0] >= -0x22) {
                Sce_flag_set(0x645);
                Moji_start_stage_message(4, 9);
            }
            area->f08 = 0;
            area->f09 = 0;
            area->state = 0;
        }
        return;
    }
}

extern u8 D_800C4C48[]; /* main's scene record */

/* After any running scene, takes player control and starts message 0x0B once.
 * Releases player control and clears the area state after the message ends. */
void St13_run_area_message_0B_once(StgRec *area, u32 entry, s32 mode_offset) {
    switch (area->state) {
    case 0:
        if (Sce_flag_test(0x4C) != 0 || Sce_flag_test(0x647) != 0) {
            area->f08 = 0;
            area->f09 = 0;
            return;
        }
        area->state = area->state + 1;
        /* fall through */
    case 1:
        if (D_800C4C48[0] != 0) {
            return;
        }
        area->state = area->state + 1;
        /* fall through */
    case 2:
        if (Actor_end_check(Player_work) != 0) {
            Sce_flag_set(0x647);
            Moji_start_stage_message(0, 0xB);
            area->state = area->state + 1;
        }
        break;
    case 3:
        if (!(D_80098A58 & 0x08000000)) {
            Actor_work_clear(Player_work);
            area->f08 = 0;
            area->f09 = 0;
        }
        break;
    }
}

extern u32 Pool_class40_in_use[];

/* Waits for the actor pool to become active and then clear before requesting message 0x10 once. */
void St13_request_message_10_after_actor_pool_clears(StgRec *area, u32 entry, s32 mode_offset) {
    switch (area->state) {
    case 0:
        if ((Sce_flag_test(0x53U) != 0) || (Sce_flag_test(0x64AU) != 0)) {
            area->f08 = 0;
            area->f09 = 0;
            return;
        }
        area->state = area->state + 1;
    case 1:
        if (Pool_class40_in_use[0] != 0) {
            area->state = area->state + 1;
            return;
        }
        return;
    case 2:
        if (Pool_class40_in_use[0] == 0) {
            Sce_flag_set(0x64AU);
            Moji_start_stage_message(0, 0x10);
            area->f08 = 0;
            area->f09 = 0;
            area->state = 0U;
        }
        break;
    }
}

extern u32 St13_player_area_trigger_actions[];
typedef void StgEntryFn(StgRec *, u32, s32);

/* State 1 of the area record (St13_player_area_trigger_handlers[1]), after St13_find_player_area_trigger has found the entry the player stands in (f0C = the entry's index, f09 = its mode byte): calls the mode's handler
 * St13_player_area_trigger_actions[f09] with the record, the address of that entry in the stage's table (St13_player_area_trigger_lists[D_800C1B61[0]] + f0C * 10) and the byte offset of the mode in the handler
 * table (f09 * 4). What the handlers do is not read. Equivalence test kept: src/pc/functest/st13_St13_dispatch_player_area_trigger.c.
 * The two arms are the same call: cc1 merges them into one call whose argument set-up is scheduled as the original's (the plain single call: 6 differing lines,
 * 100 vs 96 B; the test of the state byte is dropped with the merge). The earlier matching form tested a never-assigned local (docs/hard/hard-m7-sweep68.md). */
/* FAKEMATCH(D12, edited body): identical handler calls in the two arms of the state-byte test (F2, 2026-11-18 ruling). */
void St13_dispatch_player_area_trigger(StgRec *area) {
    if (area->state != 0) {
        /* NEEDED (formlint): reread area->f09 x4 cached in a new local of the field's own type: 8 differing lines, size 96 -> 100 B; reread area->f0C x2 cached in a new local of the field's own type: 15 differing lines, size 96 -> 108 B. */
        PS1_FN(StgEntryFn, St13_player_area_trigger_actions[area->f09])(area, St13_player_area_trigger_lists[D_800C1B61[0]] + area->f0C * 10, area->f09 * 4);
    } else {
        PS1_FN(StgEntryFn, St13_player_area_trigger_actions[area->f09])(area, St13_player_area_trigger_lists[D_800C1B61[0]] + area->f0C * 10, area->f09 * 4);
    }
}

extern u32 St13_player_area_trigger_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St13_player_area_trigger_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St13_dispatch_player_area_trigger_states(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St13_player_area_trigger_handlers[obj->f08])(obj);
}

void Stg_row_spawn_walk(StgRec *, u32);
void Stg_row_spawn_walk_all(StgRec *, u32);
extern u32 St13_cardon_ruins_area_spawn_rows[3];
extern u32 St13_lake_ruins_area_spawn_rows[5];

/* Picks flag numbers by Game_stage[0] (0xE, 0x14, else) and stores three of them in f2C/f30/f34.
 * If Sce_flag_test(a) is 0: counts how many of those three flags are set and calls Sce_flag_set
 * for the first 1/2/3 of e0..e2; for stage 0x13 and n == 1 may also set flag 0x4B
 * (Moji_start_stage_message(4, 0xE), f08++). Stage 0xE then calls Stg_row_spawn_walk + Pool_defer_classE0_free, stage 0x14
 * calls Stg_row_spawn_walk_all once (f09 = 1). If flag a is set, only Pool_defer_classE0_free(r). */
void Stg_flag_tally_spawn_rows(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    StgSpawnFlags2C *fl;
    u32 a;
    u32 e0;
    u32 e1;
    u32 e2;
    u32 table;
    u8 n; /* u8: the original masks the count with 0xFF before the compares */

    table = 0;
    n = 0;
    fl = (StgSpawnFlags2C *)((u8 *)rec + 0x2C); /* PS1-layout: the three flag numbers +0x2C, +0x30, +0x34 */
    if (Game_stage[0] == STAGE_CARDON_RUINS) {
        a = 0x1E;
        e0 = 0x609;
        e1 = 0x60A;
        e2 = 0x60B;
        rec->f2C = 0x52E;
        rec->f30 = 0x52F;
        rec->f34 = 0x530;
    } else {
        a = 0x44;
        if (Game_stage[0] == STAGE_LAKE_RUINS) {
            a = 0x27;
            e0 = 0x606;
            e1 = 0x607;
            e2 = 0x608;
            rec->f2C = 0x531;
            rec->f30 = 0x532;
            rec->f34 = 0x533;
        } else {
            e0 = 0x63E;
            e1 = 0x63F;
            e2 = 0x640;
            rec->f2C = 0x534;
            rec->f30 = 0x535;
            rec->f34 = 0x536;
        }
    }
    if (Sce_flag_test(a) == 0) {
        if (Sce_flag_test(fl->flag_select_2) != 0) {
            n += 1;
        }
        if (Sce_flag_test(fl->flag_select_1) != 0) {
            n += 1;
        }
        if (Sce_flag_test(fl->flag_latch) != 0) {
            n += 1;
        }
        if (n == 1) {
            Sce_flag_set(e0);
            if (Game_stage[0] == STAGE_CLOZER_RUINS) {
                if (Sce_flag_test(0x4B) == 0 && !(D_80098A58 & 0x800000)) {
                    Sce_flag_set(0x4B);
                    Moji_start_stage_message(4, 0xE);
                    rec->f08 += 1;
                }
            }
        } else if (n == 2) {
            Sce_flag_set(e0);
            Sce_flag_set(e1);
        } else if (n == 3) {
            Sce_flag_set(e0);
            Sce_flag_set(e1);
            Sce_flag_set(e2);
        }
        if (Game_stage[0] == STAGE_CARDON_RUINS) {
            table = St13_cardon_ruins_area_spawn_rows[D_800C1B61[0]];
        } else if (Game_stage[0] == STAGE_LAKE_RUINS) {
            table = St13_lake_ruins_area_spawn_rows[D_800C1B61[0]];
        }
        if (Game_stage[0] == STAGE_CARDON_RUINS) {
            Stg_row_spawn_walk(rec, table);
            Pool_defer_classE0_free((u8 *)rec);
        } else if (Game_stage[0] == STAGE_LAKE_RUINS) {
            if (rec->f09 == 0) {
                Stg_row_spawn_walk_all(rec, table);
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
 * Runs on stage 0xE from the stage's setup function. The same asm as the copies in st0e and st14 (include/ovl/stgrowspawn.h).
 * Skip latch: a 0x20 row inherits the latch of the row before it, whatever its kind; every other kind clears it on entry, and a 0x60
 * row of sub-kind 0x2A sets it again when its f2C / f30 flag blocks the spawn, which then also skips the 0x20 rows that follow.
 * Functest: src/pc/functest/st13_Stg_row_spawn_walk.c (all three copies). */
/* FAKEMATCH(narrow-latch): register-only s8 skip holds 0 or 1 across rows (user 2026-11-29 RB1). */
void Stg_row_spawn_walk(StgRec *rec, u32 table) {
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
extern u32 St13_squash_object_handlers[];

/*
 * Per-frame step of a stage object (st13; the same code as st14 Stg_obj_squash_run) with a state table St13_squash_object_handlers (indexed by the byte at +0x08). When the byte at +0x03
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
    PS1_FN(StgFn, St13_squash_object_handlers[obj->f08])(obj);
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

/* Slot 0 of the squash object's state table St13_squash_object_handlers: ORs mask 0x02 into f00 and increments f08. */
void Stg_obj_squash_init(StgRec *rec) {
    rec->f00 |= 2;
    rec->f08++;
}

/* If Sce_flag_test(0x7B1) is set and the word at +0x44 equals Map_cell_tile of the player's pos:
 * f08 = 2, f0B = 0x10, Sce_flag_set(0x7B2), Sound_queue_command_at(0x105, &f38). */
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

/* Sets the matrix at +0x18 to the diagonal 0x1000, then its first halfword to f0B << 8 and
 * RotMatrixY(f0C << 10) on it; decrements f0B. When f0B reaches 0: f08++, clears mask 0x02 of f00,
 * Sound_queue_command(0x185, 0, 0), Sce_flag_clear(0x7B2), and stores the word at +0x30 into the .node of
 * STAGE_IDX record [word at +0x44]. */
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

/* When Sce_flag_test(0x7B0) is set and Sce_flag_test(0x7B1) is not, or when 0x7B0 is clear and the
 * word at +0x44 differs from Map_cell_tile(Player_work_pos): f0B = 0x10, rebuilds the matrix at +0x18
 * (diagonal 0x1000, RotMatrixY(f0C << 10)), f08++, ORs mask 0x02 into f00, Sce_flag_set(0x7B2),
 * Sound_queue_command_at(0x106, &f38). Only the 0x7B0-clear path also calls Sce_flag_clear(0x7B1). */
void Stg_obj_regrow_start_on_flags(StgRec *r) {
    if (Sce_flag_test(0x7B0U) != 0) {
        if (Sce_flag_test(0x7B1U) == 0) {
            /* u8 kept: widening `n` to u32/s32 gives 4 differing lines (formlint) */
            u8 n;
            s32 rot;

            r->f0B = 0x10;
            STG_SET_HALF_PAIR(r->pos.z, r->pos.w, 0x1000, 0); /* one word store: the matrix's first word */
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
        STG_SET_HALF_PAIR(r->pos.z, r->pos.w, 0x1000, 0); /* one word store: the matrix's first word */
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

/* Decrements f0B; when it reaches 0: f08++, Sound_queue_command(0x186, 0, 0), Sce_flag_clear(0x7B2). In
 * every case it then rebuilds the matrix at +0x18 (diagonal 0x1000, first halfword (0x10 - f0B) <<
 * 8, RotMatrixY(f0C << 0xA)). */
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

/* Stores the word at +0x2C into the .node of STAGE_IDX record [word at +0x44] and clears f08. */
void Stg_tile_trigger_restore_node(StgRec *door) {
    /* PS1-layout: the words at 0x2C and 0x44 of the record */
    s32 *record_words = (s32 *)door;

    ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[record_words[17]].node = record_words[11];
    door->f08 = 0;
}

extern StgSpawnMap St13_spawn_maps[];
extern StgSpawnTurn St13_spawn_turn_offsets[];
extern u8 D_800C1B8E[];

/* Stg_obj_squash_run calls this when the object's subtype is 0xFF. St13_spawn_maps selects the spawn rows for the stage and entry.
 * Each positive tile in the window supplies a node key. A matching row requests two class 0x2F objects and positions each
 * with its row offsets and the turn offsets in St13_spawn_turn_offsets. Both objects share a row ID. D_800C1B8E advances once for the
 * match, including when either allocation fails. */
void Stg_spawn_pass(void) {
    s32 row;
    StgRec *obj;
    StgPos tile_pos; /* the tile's IDX position, copied here and never read (the original's dead 8-byte copy to the stack at sp+0x10) */
    s32 found;
    s32 entry_index;
    s32 x0, x1, y0, y1, x, y, kind_index, row_id, tile_index;
    u32 node_key;
    u32 rows_addr; /* the address of the entry's spawn list (PS1_P); its first value 1 is never followed (a found entry overwrites it, a miss returns) */

    rows_addr = 1;
    found = 0;
    for (entry_index = 0; St13_spawn_maps[entry_index].stage != 0xFF; entry_index++) {
        if (Game_stage[0] == St13_spawn_maps[entry_index].stage && Game_stage[1] == St13_spawn_maps[entry_index].entry) {
            rows_addr = St13_spawn_maps[entry_index].rows;
            found = 1;
            break;
        }
    }
    if (found) {
        row_id = D_800C1B8E[0];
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
                        if (PS1_P(StgSpawnRow, rows_addr)[row].key == node_key) {
                            for (kind_index = 0; kind_index < 2; kind_index++) {
                                obj = (StgRec *)Pool_take_classE0_object();
                                if (obj != NULL) {
                                    obj->f00 = 5;
                                    obj->f02 = 0x2F;
                                    obj->f03 = PS1_P(StgSpawnRow, rows_addr)[row].kind[kind_index] >> 4;
                                    Table_lookup_entry_stage((u8 *)obj, &obj->f03);
                                    obj->f0C = PS1_P(StgSpawnRow, rows_addr)[row].kind[kind_index] & 0xF;
                                    obj->f0D = row_id;
                                    tile_pos = IDX_TILES[tile_index].tile.pos;
                                    obj->f38.x = IDX_TILES[tile_index].rec.a + PS1_P(StgSpawnRow, rows_addr)[row].dx + St13_spawn_turn_offsets[obj->f0C].dx;
                                    obj->f38.z = St13_spawn_turn_offsets[obj->f0C].dz + (IDX_TILES[tile_index].rec.c + PS1_P(StgSpawnRow, rows_addr)[row].dz);
                                    obj->f38.y = IDX_TILES[tile_index].rec.b + PS1_P(StgSpawnRow, rows_addr)[row].dy;
                                    STG_SET_HALF_PAIR(obj->pos.z, obj->pos.w, 0x1000, 0);
                                    obj->f1C = 0;
                                    obj->f20 = 0x1000;
                                    obj->f24 = 0;
                                    obj->f28 = 0x1000;
                                    RotMatrixY((u32)(s32)obj->f0C << 10, (MATRIX *)((u8 *)obj + 0x18) /* PS1-layout */);
                                    STG_SET_HALF_PAIR(obj->vel_x, obj->vel_y, tile_index, 0);
                                    obj->f2C = IDX_TILES[tile_index].rec.node;
                                    obj->f30 = Stage_hed_find_node(PS1_P(StgSpawnRow, rows_addr)[row].head);
                                }
                            }
                            row_id++;
                            D_800C1B8E[0]++;
                        }
                        row++;
                    } while (PS1_P(StgSpawnRow, rows_addr)[row].head != 0);
                }
            }
        }
    }
}

extern u32 St13_near_actor_handlers[];

/* The per-frame step of the record whose state table starts Stg_near_actor_init: runs the handler by f08.
 * Runs the state handler of a stage record: calls the function that the table St13_near_actor_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void Stg_near_actor_run(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St13_near_actor_handlers[obj->f08])(obj);
}

/* The block at 0x348 of the record as this initialiser keeps its address in a register (PS1-layout: offsets from 0x348 in the comments; StgRec's sub, f350, f352,
 * f354 and f368). */
typedef struct {
    u16 flags;      /* 0x00 */
    u8 pad2[0x6];
    s16 f8;         /* 0x08 (StgRec f350) */
    u16 home_heading;         /* 0x0A (StgRec f352) */
    StgPos pos;     /* 0x0C (StgRec f354) */
    u8 pad14[0xC];
    u16 near_range;        /* 0x20 (StgRec f368) */
} StgSub348;
STATIC_ASSERT(sizeof(StgSub348) == 0x22, stgsub348_size);
extern u8 St13_near_actor_reach_box[];
void Actor_anim_select_yaw_pose(u8 *, s32, s32);
void Stg_near_actor_step(StgRec *);
/* Set-up of a "near actor", a stage object that is stepped, drawn and tested for collision only while the player is near (every stage overlay with such
 * objects carries a copy of this function and of Stg_near_actor_step; identical asm: tools/families.py). Sets bit 1 of the flag byte f00 and registers the record
 * with Table_lookup_entry_stage (passing the address of f03 when f03 is non-zero, else 0; what that does is not read). The kind f02 picks two 16-bit size words: f158 holds
 * the pair and f15C the second one (kind 0x26: 0x1D7; 0x24, 0x30, 0x42, 0x53, 0x5C, 0x44: 0x21A; 0x5E: 0x1C0 and 0x180; any other kind: 0x200). Sets the tint
 * f15E to 0x4210. Fills the block at 0x348 (StgSub348): flags = 2, f8 = 0, the half-width f368 of the near box (0x2710 when bit 4 of f0D is set, else 0x1388), a
 * copy of the position and the heading f56. Then points f10 at a stage-local table, clears f54, f58, f44, f48, f6E, fB0, fB2 and f78, sets f08 = 1 (the state
 * of the table whose handler is Stg_near_actor_step), state = 0, f0B = 0 and f09 = f0D & 7 (the mode), starts animation 0 (Actor_anim_select_yaw_pose) and runs
 * Stg_near_actor_step once. Argument: the actor record. Returns nothing. */
void Stg_near_actor_init(StgRec *actor) {
    StgSub348 *sub = (StgSub348 *)((u8 *)actor + 0x348); /* PS1-layout */
    u32 size_b;
    u32 kind;

    actor->f00 |= 2;
    if (actor->f03 != 0) {
        Table_lookup_entry_stage((u8 *)actor, &actor->f03);
    } else {
        Table_lookup_entry_stage((u8 *)actor, 0);
    }
    kind = actor->f02;
    if (kind == 0x26) {
        actor->scale_xy = 0x1D701D7;
        size_b = 0x1D7;
    } else if (kind == 0x24 || kind == 0x30 || kind == 0x42 || kind == 0x53 || kind == 0x5C || kind == 0x44) {
        actor->scale_xy = 0x21A021A;
        size_b = 0x21A;
    } else if (kind == 0x5E) {
        actor->scale_xy = 0x20001C0;
        size_b = 0x180;
    } else {
        actor->scale_xy = 0x2000200;
        size_b = 0x200;
    }
    STG_SET_SCALEZ_COLOUR(actor, size_b, 0);
    actor->f15E = 0x4210;
    sub->flags = 2;
    sub->f8 = 0;
    /* f0D read twice: caching it in a local gives 16 differing lines (448 -> 444 B) (formlint) */
    if (actor->f0D & 0x10) {
        sub->near_range = 0x2710;
    } else {
        sub->near_range = 0x1388;
    }
    sub->pos = actor->pos;
    sub->home_heading = actor->f56;
    actor->f10 = PS1_A(St13_near_actor_reach_box);
    actor->rot_x = 0;
    actor->rot_z = 0;
    actor->vel_x = 0;
    actor->vel_z = 0;
    actor->f6E = 0;
    actor->fB0 = 0;
    actor->fB2 = 0;
    actor->f78 = 0;
    actor->f08 = 1;
    actor->state = 0;
    actor->f0B = 0;
    actor->f09 = actor->f0D & 7;
    Actor_anim_select_yaw_pose((u8 *)actor, 0, 0);
    Stg_near_actor_step(actor);
}

u8 Stg_player_in_front_box(StgRec *, s32, s32);
extern u8 St13_near_actor_draw_parameters[];
extern u32 St13_near_actor_mode_handlers[];
void Stg_near_selected_mode_set(StgRec *);
void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);
void Actor_anim_tick_b(void *rec);

/* An actor's per-frame step while the player is near (state 1 of the state table; Stg_near_actor_init runs it once at the end of its set-up): only when the player
 * is inside the box of half-width f368 around the actor (Stg_player_in_front_box with no look-ahead) it keeps last frame's animation number (fAD = fAC), copies the position,
 * the fixed-point position and the rotation to their second copies, resets the tint f15E to 0x4210, calls Stg_near_selected_mode_set when the sub-record's flag 2 is set, runs the
 * mode handler St13_near_actor_mode_handlers[f09], puts the height f16/f20 on the ground (Record_height_probe) unless bit 0x20 of f0D is set, starts the new animation (Actor_anim_select_yaw_pose) when fAC
 * changed or else steps the current one (Actor_anim_tick_b), draws with the three words of the row St13_near_actor_draw_parameters[f02] (Shadow_queue_actor) when flag 2 of byte f00 is set, and
 * queues the collision test (Hit_queue_test) with kind 1, or 3 when the sub-record's flag 2 is clear. Argument: the actor record. The same function in every stage
 * overlay that has near actors (identical asm: tools/families.py); the two calls with the two kinds stay two calls, a single call with a ternary or a variable
 * for the kind changes 5 lines and the size (440 B vs 444 B). */
void Stg_near_actor_step(StgRec *actor) {
    s32 *shape = (s32 *)(St13_near_actor_draw_parameters + actor->f02 * 0xC); /* PS1-layout: a 3-word row of the table */
    StgSub *sub = &actor->sub;
    /* u8 kept: widening `anim` to s32/u32 gives 2 differing lines (formlint) */
    u8 anim;

    if (Stg_player_in_front_box(actor, 0, actor->f368)) {
        actor->prev_anim_id = actor->anim_id;
        ((StgMove *)actor)->pos2 = ((StgMove *)actor)->pos;
        ((StgMove *)actor)->fix2 = ((StgMove *)actor)->fix;
        ((StgMove *)actor)->rot2 = ((StgMove *)actor)->rot;
        actor->f15E = 0x4210;
        if (sub->flags & 2) {
            Stg_near_selected_mode_set(actor);
        }
        PS1_FN(StgFn, St13_near_actor_mode_handlers[actor->f09])(actor);
        if (!(actor->f0D & 0x20)) {
            actor->pos.y = Record_height_probe((u8 *)actor);
            actor->f20 = (u32)(s32)actor->pos.y << 16;
        }
        anim = actor->anim_id;
        if (actor->prev_anim_id != anim) {
            Actor_anim_select_yaw_pose((u8 *)actor, anim, 0);
        } else {
            Actor_anim_tick_b(actor);
        }
        if (actor->f00 & 2) {
            Shadow_queue_actor((u8 *)actor, shape[0], shape[1], shape[2]);
        }
        if (sub->flags & 2) {
            Hit_queue_test((u8 *)actor, 1, -1, 0);
        } else {
            Hit_queue_test((u8 *)actor, 3, -1, 0);
        }
    }
}

/* State 2 of the near-actor record (the table of Stg_near_actor_run): the release.
 * Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void Stg_near_actor_release(StgRec *rec) {
    Pool_defer_class20_free((u8 *)rec);
}

extern u32 St13_idle_state_handlers[];

/* Mode 0 of a near actor (the mode table of Stg_near_actor_step): stands, waits and plays its kind's idle action.
 * Runs the state handler of a stage record: calls the function that the table St13_idle_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void Stg_idle_run(StgRec *obj) {
    PS1_FN(StgFn, St13_idle_state_handlers[obj->state])(obj);
}

extern u8 St13_idle_wait_delays[][16];
s32 Stg_near_stand_anim(s32);
/* State 0 of the idle mode: the stand animation and a random wait f350 from the row f0E & 3, then state 1.
 * Sets fAC = Stg_near_stand_anim(f02), f350 = a random pick (rand() & 0xF) from St13_idle_wait_delays[f0E & 3], and
 * state++. */
void Stg_idle_wait_start(StgRec *rec) {
    u8 *row = St13_idle_wait_delays[rec->f0E & 3];

    rec->anim_id = Stg_near_stand_anim(rec->f02);
    rec->f350 = row[rand() & 0xF];
    rec->state++;
}

s32 Stg_near_action_anim(s32);

/* State 1 of the idle mode: counts the wait f350 down, then starts the kind's idle action animation (state 2; f350 = 0x78 for kind 0x49, else 1).
 * Decrements f350; when it reaches 0: f350 = 0x78 if f02 == 0x49, else 1; fAC =
 * Stg_near_action_anim(f02); state++. */
void Stg_idle_wait(StgRec *rec) {
    rec->f350--;
    if (rec->f350 == 0) {
        if (rec->f02 == 0x49) {
            rec->f350 = 0x78;
        } else {
            rec->f350 = 1;
        }
        rec->anim_id = Stg_near_action_anim(rec->f02);
        rec->state++;
    }
}

/* State 2 of the idle mode: after the countdown f350, waits for the animation's end mark (fA7 < 0): kind 0x49 then plays animation 9 (state 3), the others start over (state 0).
 * If f350 is 0, or is nonzero and decrements to 0: when the s8 fA7 is negative, f02 == 0x49 gives
 * fAC = 9 and state++, any other f02 gives state = 0. */
void Stg_idle_action_end(StgRec *rec) {
    if (rec->f350 == 0 || --rec->f350 == 0) {
        if (rec->fA7 < 0) {
            if (rec->f02 == 0x49) {
                rec->anim_id = 9;
                rec->state++;
            } else {
                rec->state = 0;
            }
        }
    }
}

/* State 3 of the idle mode (the table of Stg_idle_run): waits for the action animation to end, then the idle starts again.
 * Sets state = 0 when the s8 fA7 is negative. */
void Stg_idle_anim_wait(StgRec *rec) {
    if (rec->fA7 < 0) {
        rec->state = 0;
    }
}

extern u32 St13_near_mode1_state_handlers[];

/* Mode 1 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): one of the modes f0D & 7 can start an actor in (a walk along its path with turns and waits).
 * Runs the state handler of a stage record: calls the function that the table St13_near_mode1_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void Stg_near_mode1_run(StgRec *obj) {
    PS1_FN(StgFn, St13_near_mode1_state_handlers[obj->state])(obj);
}


/* State 0 of near-actor mode 1 (the table of Stg_near_mode1_run): sets up the walk leg.
 * Sets f35C = 0, f35E = f366 = f0E * 8, f44 = Stg_near_move_speed(r, 1), f46 = f48 = 0, state++. */
void Stg_near_mode1_begin(StgRec *rec) {
    rec->f35C = 0;
    rec->f35E = rec->f366 = rec->f0E * 8;
    rec->vel_x = Stg_near_move_speed(rec, 1);
    rec->vel_y = 0;
    rec->vel_z = 0;
    rec->state++;
}

extern u8 St13_near_mode1_delays[][16];
extern u8 St13_near_mode1_action_choices[];
s32 Stg_near_walk_anim(u8);
extern u8 St13_near_mode1_turn_delays[];
/* State 1 of near-actor mode 1 (the table of Stg_near_mode1_run): picks the next step of the walk.
 * Picks s = St13_near_mode1_action_choices[(f0D & 0x30) + (rand() & 0xF)]. s == 0: fAC = Stg_near_walk_anim(f02), f44 =
 * Stg_near_move_speed(r, 1). s == 1: fAC = Stg_near_stand_anim(f02), row St13_near_mode1_delays[1]. Otherwise: if f35E ==
 * f366 sets s = 0xFF, else fAC = Stg_near_walk_anim(f02), f64 from f352 (+0x800 and & 0xFFF when f35C
 * is 0), row St13_near_mode1_turn_delays. Always stores a random row entry in f350; unless s == 0xFF, state += s +
 * 1. */
void Stg_near_mode1_pick(StgRec *rec) {
    StgSubTail *t;
    u8 *row = St13_near_mode1_delays[0];
    u8 *idx = St13_near_mode1_action_choices + ((u8)rec->f0D & 0x30);
    /* NEEDED (formlint): widening s to either word type changes 14 lines (356 to 352 B). */
    u8 s;

    s = idx[rand() & 0xF];
    t = (StgSubTail *)((u8 *)rec + 0x348); /* PS1-layout */
    switch (s) {
    case 0:
        rec->anim_id = Stg_near_walk_anim(rec->f02);
        rec->vel_x = Stg_near_move_speed(rec, 1);
        break;
    case 1:
        rec->anim_id = Stg_near_stand_anim(rec->f02);
        row = St13_near_mode1_delays[1];
        break;
    default:
        if (t->f16 == (s16)t->f1E) {
            s = 0xFF;
            break;
        }
        rec->anim_id = Stg_near_walk_anim(rec->f02);
        /* NEEDED (formlint): caching fA changes 19 lines (356 to 340 B). */
        rec->f64 = (t->f14 != 0) ? t->home_heading : (t->home_heading + 0x800) & 0xFFF;
        row = St13_near_mode1_turn_delays;
        break;
    }
    t->countdown = row[rand() & 0xF];
    if (s != 0xFF) {
        s32 st = rec->state + 1;

        rec->state = s + st;
    }
}

/* State 2 of near-actor mode 1 (the table of Stg_near_mode1_run): walks one frame of the leg.
 * Calls Actor_move_by_heading(r, f44, 0, 0). If --f35E is 0: f64 = (f0F & 0xF, or f0F >> 4 when f35C is 0)
 * << 8 and state = 5. Otherwise if --f350 is 0: state = 1. Otherwise if Stg_player_in_front_box(r, 0x40,
 * 0x64) is nonzero: fAC = Stg_near_stand_anim(f02), f350 = 0x3C, state = 9. */
void Stg_near_mode1_walk(StgRec *rec) {
    Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
    if (--rec->f35E == 0) {
        /* matching form: `rec->f0F` read twice (cached in a local: 12 differing lines, 228 -> 216 B) */
        rec->f64 = ((rec->f35C != 0) ? (rec->f0F & 0xF) : (rec->f0F >> 4)) << 8;
        rec->state = 5;
    } else if (--rec->f350 == 0) {
        rec->state = 1;
    } else if (Stg_player_in_front_box(rec, 0x40, 0x64) != 0) {
        rec->anim_id = Stg_near_stand_anim(rec->f02);
        rec->f350 = 0x3C;
        rec->state = 9;
    }
}

/* State 3 of near-actor mode 1 (the table of Stg_near_mode1_run); the same code is Stg_near_mode2_wait and Stg_wander_wait.
 * Countdown step: decrements the record's halfword f350 and, when it reaches zero, sets its state byte to 1. */
void Stg_near_mode1_wait(StgRec *hdr) {
    if (--hdr->f350 == 0) {
        hdr->state = 1;
    }
}

s32 Bearing_step_toward_angle(s32, s32, s32);

/* State 4 of near-actor mode 1 (the table of Stg_near_mode1_run): turns to walk the leg back.
 * delta = Bearing_step_toward_angle(f64, f56, 0x40). When delta is 0: state = 1, f35C = 1 - f35C, f35E = f366
 * - f35E. In every case f56 = (f56 + delta) & 0xFFF. */
void Stg_near_mode1_turn_around(StgRec *rec) {
    s16 delta;

    delta = Bearing_step_toward_angle(rec->f64, rec->f56, 0x40);
    if (delta == 0) {
        rec->state = 1;
        rec->f35C = 1 - rec->f35C;
        rec->f35E = rec->f366 - rec->f35E;
    }
    rec->f56 = (rec->f56 + delta) & 0xFFF;
}

/* State 5 of near-actor mode 1 (the table of Stg_near_mode1_run): turns to the heading at the end of the leg.
 * delta = Bearing_step_toward_angle(f64, f56, 0x40). When delta is 0: f350 = 0x14, fAC = Stg_near_stand_anim(f02),
 * state++. In every case f56 = (f56 + delta) & 0xFFF. */
void Stg_near_mode1_leg_end_turn(StgRec *rec) {
    s16 delta = Bearing_step_toward_angle(rec->f64, rec->f56, 0x40);

    if (delta == 0) {
        rec->f350 = 0x14;
        rec->anim_id = Stg_near_stand_anim(rec->f02);
        rec->state++;
    }
    rec->f56 = (rec->f56 + delta) & 0xFFF;
}


/* State 6 of near-actor mode 1 (the table of Stg_near_mode1_run): starts the action at the end of the leg.
 * Decrements f350; when it reaches 0: fAC = Stg_near_action_anim(f02), f350 = 0x46, state++. */
void Stg_near_mode1_action_start(StgRec *rec) {
    rec->f350--;
    if (rec->f350 == 0) {
        rec->anim_id = Stg_near_action_anim(rec->f02);
        rec->f350 = 0x46;
        rec->state++;
    }
}

/* State 7 of near-actor mode 1 (the table of Stg_near_mode1_run): waits out the action, then heads back along the leg.
 * When the s8 fA7 is negative and f02 != 0x49, fAC = Stg_near_stand_anim(f02). Then --f350; when it
 * reaches 0: f02 == 0x49 gives fAC = 9 and state = 10, any other f02 gives fAC =
 * Stg_near_walk_anim(f02) and state++; also f64 = f352 (+0x800 and & 0xFFF when f35C is 0) and f35E =
 * f366. */
void Stg_near_mode1_action_wait(StgRec *rec) {
    StgSubTail *t = (StgSubTail *)((u8 *)rec + 0x348); /* PS1-layout */

    if (rec->fA7 < 0 && rec->f02 != 0x49) {
        rec->anim_id = Stg_near_stand_anim(rec->f02);
    }
    if (--t->countdown == 0) {
        if (rec->f02 == 0x49) {
            rec->anim_id = 9;
            rec->state = 10;
        } else {
            rec->anim_id = Stg_near_walk_anim(rec->f02);
            rec->state++;
        }
        /* NEEDED (formlint): caching fA changes 12 lines (232 to 216 B). */
        rec->f64 = (t->f14 != 0) ? t->home_heading : (t->home_heading + 0x800) & 0xFFF;
        t->f16 = t->f1E;
    }
}

/* State 8 of near-actor mode 1 (the table of Stg_near_mode1_run): turns to the leg heading, back at the start when the leg is done.
 * delta = Bearing_step_toward_angle(f64, f56, 0x40); f56 = (f56 + delta) & 0xFFF. When delta is 0: state = 1;
 * if f35C is nonzero, pos = f354, f1C/f20/f24 = pos << 16 and f56 = f352; then f35C = 1 - f35C. */
void Stg_near_mode1_turn_home(StgRec *rec) {
    StgMove *m = (StgMove *)rec;
    /* matching form: s16 `delta` (as s32: 1 differing line, 188 -> 184 B) */
    s16 delta = Bearing_step_toward_angle(rec->f64, rec->f56, 0x40);

    rec->f56 = (rec->f56 + delta) & 0xFFF;
    if (delta == 0) {
        rec->state = 1;
        if (rec->f35C != 0) {
            rec->pos = rec->f354;
            m->fix.x = (s32)((u32)m->pos.x << 16);
            m->fix.y = (s32)((u32)m->pos.y << 16);
            m->fix.z = (s32)((u32)m->pos.z << 16);
            rec->f56 = rec->f352;
        }
        rec->f35C = 1 - rec->f35C;
    }
}

/* State 9 of near-actor mode 1 (the table of Stg_near_mode1_run): waits while the player blocks the way.
 * When --f350 reaches 0: if Stg_player_in_front_box(r, 0x40, 0x64) is nonzero, then f35E >= f366 - 5 sets
 * f350 = 0x3C, else fAC = Stg_near_walk_anim(f02), state = 4, f64 = (f56 + 0x800) & 0xFFF; if it
 * returns 0, state = 1. */
void Stg_near_mode1_blocked_wait(StgRec *rec) {
    if (--rec->f350 == 0) {
        if (Stg_player_in_front_box(rec, 0x40, 0x64)) {
            if (rec->f35E >= rec->f366 - 5) {
                rec->f350 = 0x3C;
            } else {
                rec->anim_id = Stg_near_walk_anim(rec->f02);
                rec->state = 4;
                rec->f64 = (rec->f56 + 0x800) & 0xFFF;
            }
        } else {
            rec->state = 1;
        }
    }
}


/* State 10 of near-actor mode 1 (the table of Stg_near_mode1_run): waits for the animation to end.
 * When the s8 fA7 is negative: state = 8, fAC = Stg_near_walk_anim(f02). */
void Stg_near_mode1_anim_wait(StgRec *rec) {
    if (rec->fA7 < 0) {
        rec->state = 8;
        rec->anim_id = Stg_near_walk_anim(rec->f02);
    }
}

extern u32 St13_near_mode2_state_handlers[];

/* Mode 2 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): one of the modes f0D & 7 can start an actor in (a walk to and fro; the meaning of its tail flags is not read).
 * Runs the state handler of a stage record: calls the function that the table St13_near_mode2_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void Stg_near_mode2_run(StgRec *obj) {
    PS1_FN(StgFn, St13_near_mode2_state_handlers[obj->state])(obj);
}

/* State 0 of near-actor mode 2 (the table of Stg_near_mode2_run): sets up the to-and-fro walk.
 * Clears f35C, f35E, f362, f46 and f48, sets f360 = f366 = f0E << 3 and state++. */
void Stg_near_mode2_begin(StgRec *rec) {
    u32 state = rec->state;
    u32 e = rec->f0E;
    s32 v;
    rec->f35C = 0;
    rec->f35E = 0;
    rec->f362 = 0;
    rec->vel_y = 0;
    rec->vel_z = 0;
    state++;
    v = e << 3;
    rec->f366 = v;
    rec->f360 = v;
    rec->state = state;
}

extern u8 St13_near_mode2_delays[][16];
extern u8 St13_near_mode2_action_choices[];
/* State 1 of near-actor mode 2 (the table of Stg_near_mode2_run): picks the next step of the walk.
 * sel = St13_near_mode2_action_choices[rand() & 0xF]. Case 0 adds 1 (or 2 when f35E is non-zero) to the state; when bit 3 of f0D is set it sets f44 =
 * Stg_near_move_speed(rec, 2) and fAC = 2, otherwise f44 = Stg_near_move_speed(rec, 1) and fAC = Stg_near_walk_anim(f02). Case 1 sets fAC =
 * Stg_near_stand_anim(f02) and adds 3 to the state. Case 2 sets fAC = Stg_near_walk_anim(f02), f364 = (f56 + 0x800) & 0xFFF and adds 4 to the state.
 * Cases 0, 1 and 2 use row 0, 1 and 2 of St13_near_mode2_delays (any other sel row 0); the byte at a random index (rand() & 0xF) of that row is stored
 * in f8 of the tail at +0x348. */
/* FAKEMATCH(countdown-row): the countdowns row pointer is formed before rand() and read once after it (refused 2026-11-07) */
void Stg_near_mode2_pick(StgRec *rec) {
    StgSubTail *t;
    u8 *row = St13_near_mode2_delays[0];
    u8 sel = St13_near_mode2_action_choices[rand() & 0xF]; /* u8: the promoted body's type, kept token for token (the s32 form also matches but
                                         * re-edits the promoted body); u32 changes 19 lines (364 -> 340 B) */

    t = (StgSubTail *)((u8 *)rec + 0x348); /* PS1-layout */
    switch (sel) {
    case 0:
        if (rec->f35E == 0) {
            rec->state++;
        } else {
            rec->state += 2;
        }
        if ((u8)rec->f0D & 8) {
            rec->vel_x = Stg_near_move_speed(rec, 2);
            rec->anim_id = 2;
        } else {
            rec->vel_x = Stg_near_move_speed(rec, 1);
            rec->anim_id = Stg_near_walk_anim(rec->f02);
        }
        row = St13_near_mode2_delays[0];
        break;
    case 1:
        rec->anim_id = Stg_near_stand_anim(rec->f02);
        row = St13_near_mode2_delays[1];
        rec->state += 3;
        break;
    case 2:
        rec->anim_id = Stg_near_walk_anim(rec->f02);
        row = St13_near_mode2_delays[2];
        rec->f364 = (rec->f56 + 0x800) & 0xFFF;
        rec->state += 4;
        break;
    }
    t->countdown = row[rand() & 0xF];
}

/* State 2 of near-actor mode 2 (the table of Stg_near_mode2_run): walks one frame of the to-and-fro leg.
 * With f362 == 0, the snap (f56 = f352, pos = f354, f1C/f20/f24 = pos << 16) runs only when f35C is
 * 0 and f360 == f366; with f362 != 0 it runs when f35C is 0 and f360 == 1, with f56 = (f352 +
 * 0x800) & 0xFFF. Then Actor_move_by_heading(r, f44, 0, 0) and --f360: at 0, f64 = (f56 + 0x800) & 0xFFF,
 * f35E = 1 - f35E, state = 1; otherwise --f350: at 0 state = 1, else when Stg_player_in_front_box(r, 0x40,
 * 0x64) is nonzero, fAC = Stg_near_stand_anim(f02), f350 = 0x3C, state = 6. */
void Stg_near_mode2_walk(StgRec *rec) {
    StgSubTail *tail;

    tail = (StgSubTail *)((u8 *)rec + 0x348); /* PS1-layout: the tail of the record from +0x348 */
    if (rec->f362 == 0) {
        if ((rec->f35C == 0) && (rec->f360 == rec->f366)) {
            rec->f56 = rec->f352;
            rec->pos = rec->f354;
            goto snap;
        }
        /* codegen: the original reloads f362 through the tail pointer (+0x1A, same halfword as rec->f362, so this is always true here); rec->f362 compiles
         * differently (StgSubTail now declares f1A at +0x1A; raw tail + 0x1A form kept as-is) */
        if (*(s16 *)((u8 *)tail + 0x1A) == 0) { /* PS1-layout */
            goto step;
        }
    }
    if (tail->f14 == 0) {
        if (tail->f18 == 1) {
            rec->f56 = (tail->home_heading + 0x800) & 0xFFF;
            rec->pos = *(StgPos *)((u8 *)tail + 0xC); /* PS1-layout */
snap:
            rec->f1C = (s32)((u32)(s32)rec->pos.x << 16);
            rec->f20 = (u32)(s32)rec->pos.y << 16; /* the position's y, between x and z */
            rec->f24 = (u32)(s32)rec->pos.z << 16;
        }
    }
step:
    Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
    tail->f18--;
    if (tail->f18 == 0) {
        rec->f64 = (rec->f56 + 0x800) & 0xFFF;
        tail->f16 = 1 - tail->f16;
        rec->state = 1;
    } else {
        tail->countdown--;
        if (tail->countdown == 0) {
            rec->state = 1;
        } else if (Stg_player_in_front_box(rec, 0x40, 0x64)) {
            rec->anim_id = Stg_near_stand_anim(rec->f02);
            tail->countdown = 0x3C;
            rec->state = 6;
        }
    }
}

/* Stg_turn_step: heading step of a stage record, a mode handler the overlay's handler table calls with the record (obj). turn is the shortest signed turn
 * Bearing_step_toward_angle returns for the record's f64, its heading f56 and the byte f0F; it is made non-negative when f362 is 0 and non-positive otherwise. A zero
 * turn flips two flags of the tail block at +0x348 (f14 and f16 each become 1 - f), copies the tail's f1E to f18 and sets state 1; otherwise a countdown in
 * the tail (f8) ends in state 1, or, when Stg_player_in_front_box(obj, 0x40, 0x64) reports a hit, the countdown is reloaded with 0x3C, fAC gets Stg_near_stand_anim(f02),
 * state 6 is set and the function returns. In the other cases the heading f56 advances by turn (mod 0x1000) and Actor_move_by_heading is called with the record, f44,
 * 0 and 0. What the tail flags and the countdown stand for is not known. */
void Stg_turn_step(StgRec *obj) {
    StgSubTail *tail;
    s32 turn;

    turn = Bearing_step_toward_angle(obj->f64, obj->f56, (s8)obj->f0F);
    tail = (StgSubTail *)((u8 *)obj + 0x348); /* PS1-layout: the tail of the record from +0x348 */
    if (obj->f362 == 0 ? (s16)turn < 0 : (s16)turn > 0) { /* codegen: one combined condition and one negation reproduce the original branch layout; two nested ifs do not */
        turn = -turn;
    }
    if ((s16)turn == 0) {
        tail->f14 = 1 - tail->f14;
        tail->f18 = tail->f1E;
        tail->f16 = 1 - tail->f16;
        obj->state = 1;
    } else if (--tail->countdown == 0) {
        obj->state = 1;
    } else if (Stg_player_in_front_box(obj, 0x40, 0x64)) {
        obj->anim_id = Stg_near_stand_anim(obj->f02);
        tail->countdown = 0x3C;
        obj->state = 6;
        return;
    }
    obj->f56 = (obj->f56 + (s16)turn) & 0xFFF;
    Actor_move_by_heading((u8 *)obj, obj->vel_x, 0, 0);
}

/* State 4 of near-actor mode 2 (the table of Stg_near_mode2_run); the same code as Stg_near_mode1_wait.
 * Countdown step: decrements the record's halfword f350 and, when it reaches zero, sets its state byte to 1. */
void Stg_near_mode2_wait(StgRec *hdr) {
    if (--hdr->f350 == 0) {
        hdr->state = 1;
    }
}

/* State 5 of near-actor mode 2 (the table of Stg_near_mode2_run): turns to walk the leg back.
 * delta = Bearing_step_toward_angle(f364, f56, f350). When its low halfword is 0: f35C = 1 - f35C if f35E is
 * nonzero, state = 1, f362 = 1 - f362, f360 = f366 - f360 + 1. In every case f56 = (f56 +
 * (s16)delta) & 0xFFF. */
void Stg_near_mode2_turn_around(StgRec *rec) {
    s32 delta = Bearing_step_toward_angle(rec->f364, rec->f56, rec->f350);

    if ((s16)delta == 0) {
        if (rec->f35E != 0) {
            rec->f35C = 1 - rec->f35C;
        }
        rec->state = 1;
        rec->f362 = 1 - rec->f362;
        rec->f360 = rec->f366 - rec->f360 + 1;
    }
    rec->f56 = (rec->f56 + (s16)delta) & 0xFFF;
}

/* State 6 of near-actor mode 2 (the table of Stg_near_mode2_run): waits while the player blocks the way.
 * When --f350 reaches 0: if Stg_player_in_front_box(r, 0x40, 0x64) is nonzero, fAC = Stg_near_walk_anim(f02),
 * f350 = 0x64, state = 5, f364 = (f56 + 0x800) & 0xFFF; otherwise state = 1. */
void Stg_near_mode2_blocked_wait(StgRec *rec) {
    if (--rec->f350 == 0) {
        if (Stg_player_in_front_box(rec, 0x40, 0x64)) {
            rec->anim_id = Stg_near_walk_anim(rec->f02);
            rec->f350 = 0x64;
            rec->state = 5;
            rec->f364 = (rec->f56 + 0x800) & 0xFFF;
        } else {
            rec->state = 1;
        }
    }
}

extern u32 St13_wander_state_handlers[];

/* Mode 3 of a near actor (the mode table of Stg_near_actor_step): wanders around its home position inside a box.
 * Runs the state handler of a stage record: calls the function that the table St13_wander_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void Stg_wander_run(StgRec *obj) {
    PS1_FN(StgFn, St13_wander_state_handlers[obj->state])(obj);
}

/* State 0 of the wander mode: the walk speed and the home box size (f35C = f0E * 16, f35E = f0F * 16), then state 1 (Stg_wander_pick).
 * Sets f44 = Stg_near_move_speed(r, 1), f46 = f48 = 0, f35C = f0E * 0x10, f35E = f0F * 0x10 and state++. */
void Stg_wander_init(StgRec *rec) {
    rec->vel_x = Stg_near_move_speed(rec, 1);
    rec->vel_y = 0;
    rec->vel_z = 0;
    rec->f35C = rec->f0E * 0x10;
    rec->f35E = rec->f0F * 0x10;
    rec->state++;
}

/* The tail at 0x348 of the record as func_8010E73C sees it (PS1-layout: offsets from 0x348 in the comments): the home position at +0xC (StgRec f354) and the
 * box half-sizes at +0x14 / +0x16 (f35C / f35E) read unsigned around it, the countdown at +8 (f350) and the flag at +0x1E (f366). */
typedef struct {
    u8 pad0[0x8];
    s16 countdown;         /* 0x08 (StgRec f350) */
    u8 padA[0x2];
    StgPos pos;     /* 0x0C (StgRec f354) */
    u16 box_extent_x;        /* 0x14 (StgRec f35C) */
    u16 box_extent_z;        /* 0x16 (StgRec f35E) */
    u8 pad18[0x6];
    u16 state_after_turn;        /* 0x1E (StgRec f366) */
} StgSubBox;
PS1_LAYOUT(StgSubBox, 0x20);
extern u8 St13_wander_kind_2A_action_choices[];
extern u8 St13_wander_kind_2A_fast_walk_choices[];
extern u8 St13_wander_action_choices[];
extern u8 St13_wander_fast_walk_choices[];
extern u8 St13_wander_delays[];
/* State 1 of the wander mode (Stg_wander_run): draws an action from a random row (one row for kind 0x2A, one for the others): 0 walk
 * (state 2; animation 2 and Stg_near_move_speed sel 2 when f0D has mask 0x08 or a second random row says so), 1 stand (state 3), 2 walk in a circle
 * (state 4; only while the actor is inside its home box, f354 +- half of f35C / f35E, else no action this time), 3 turn to a random
 * heading (state 5, then back to 1). Then draws the countdown f350 from a third row. */
void Stg_wander_pick(StgRec *rec) {
    StgSubBox *t = (StgSubBox *)((u8 *)rec + 0x348); /* PS1-layout */
    u8 *row;
    u8 *away;
    u8 *wait;
    s32 hx;
    s32 hz;
    u16 dx; /* u16: the box test is unsigned on the halfword (andi at the compare); widening dx changes 32 lines (552 -> 548 B), dz 22 */
    u16 dz;
    u8 s;   /* u8: the row byte is kept narrow (andi 0xFF at the 0xFF test); widening it changes 33 lines (552 -> 548 B) */

    if (rec->f02 == 0x2A) {
        row = St13_wander_kind_2A_action_choices;
        away = St13_wander_kind_2A_fast_walk_choices;
        wait = St13_wander_delays; /* set in each arm: cc1 cross-jumps the two loads to the join, before rand() (one assignment after the if is scheduled after the call) */
    } else {
        row = St13_wander_action_choices;
        away = St13_wander_fast_walk_choices;
        wait = St13_wander_delays;
    }
    s = row[rand() & 0xF];
    switch (s) {
    case 0:
        if ((rec->f0D & 8) || away[rand() & 0xF] != 0) {
            rec->anim_id = 2;
            rec->vel_x = Stg_near_move_speed(rec, 2);
        } else {
            rec->anim_id = Stg_near_walk_anim(rec->f02);
            rec->vel_x = Stg_near_move_speed(rec, 1);
        }
        break;
    case 1:
        rec->anim_id = Stg_near_stand_anim(rec->f02);
        break;
    case 2:
        hx = t->box_extent_x;
        hz = t->box_extent_z;
        dx = rec->pos.x - t->pos.x + ((s16)hx >> 1);
        dz = rec->pos.z - t->pos.z + ((s16)hz >> 1);
        if (dx < (s16)hx && dz < (s16)hz) {
            rec->vel_x = Stg_near_move_speed(rec, 1);
            rec->anim_id = 2;
        } else {
            s = 0xFF;
        }
        break;
    default:
        rec->f64 = rand() & 0xFFF;
        rec->anim_id = Stg_near_walk_anim(rec->f02);
        t->state_after_turn = 1;
        break;
    }
    t->countdown = wait[rand() & 0xF];
    if (s != 0xFF) {
        s32 st = rec->state + 1;

        rec->state = s + st;
    }
}

/* State 2 of the wander mode: walks along the heading, kept inside the home box (at an edge it mirrors the heading and turns, state 5) until the countdown f350 ends; a player in front ends it (state 1, or for kind 0x2A the turn away, state 6).
 * If Stg_player_in_front_box(r, 0x40, 0x64) is nonzero: for f02 == 0x2A, f360 = state, f362 = fAC, state =
 * 6, else state = 1; returns either way. Otherwise Actor_move_by_heading(r, f44, 0, 0); clamps pos.x to
 * f354.x +/- f35C and pos.z to f358 +/- f35E; each clamp sets state = 5, f64 (0x1000 - f56 for x,
 * (0x800 - f56) & 0xFFF for z), f366 = 2 and f350 += 0xA. Then f1C/f20/f24 = pos << 16 and --f350
 * == 0 sets state = 1. */
void Stg_wander_walk(StgRec *rec) {
    StgSubTail *t = (StgSubTail *)((u8 *)rec + 0x348); /* PS1-layout */
    /* matching form: separate locals per axis, and the clamp arm written twice (cc1 would otherwise share it and change the registers) */
    s16 lo;
    s16 half;
    s32 cur;
    /* matching form: s16 `lo2` (as s32: 18 differing lines, 416 -> 412 B); s16 `half2` (as s32: 17 differing lines, 416 -> 412 B) */
    s16 lo2;
    s16 half2;
    s32 cur2;

    if (Stg_player_in_front_box(rec, 0x40, 0x64)) {
        if (rec->f02 == 0x2A) {
            u32 old = rec->state;

            rec->state = 6;
            rec->f360 = old;
            /* matching form: the `(u8)` cast (without it: 10 differing lines, 416 -> 424 B) */
            rec->f362 = (u8)rec->anim_id;
            return;
        }
        rec->state = 1;
        return;
    }
    Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
    lo = rec->f354.x;
    half = rec->f35C;
    cur = rec->pos.x;
    if ((lo + half) < cur) {
        rec->pos.x = lo + half;
        rec->state = 5;
        rec->f366 = 2;
        /* matching form: `rec->f56` read 4 times (cached in a local: 11 differing lines, 416 -> 412 B) */
        rec->f64 = 0x1000 - rec->f56;
        rec->f350 = rec->f350 + 0xA;
    } else if (cur < (lo - half)) {
        rec->pos.x = lo - half;
        rec->state = 5;
        rec->f366 = 2;
        rec->f64 = 0x1000 - rec->f56;
        rec->f350 = rec->f350 + 0xA;
    }
    lo2 = t->centre_z;
    half2 = t->f16;
    cur2 = rec->pos.z;
    if ((lo2 + half2) < cur2) {
        rec->pos.z = lo2 + half2;
        rec->state = 5;
        rec->f64 = (0x800 - rec->f56) & 0xFFF;
        t->f1E = 2;
        t->countdown = t->countdown + 0xA;
    } else if (cur2 < (lo2 - half2)) {
        rec->pos.z = lo2 - half2;
        rec->state = 5;
        rec->f64 = (0x800 - rec->f56) & 0xFFF;
        t->f1E = 2;
        t->countdown = t->countdown + 0xA;
    }
    rec->f1C = (s32)((u32)(s32)rec->pos.x << 16);
    rec->f20 = (u32)(s32)rec->pos.y << 16;
    rec->f24 = (u32)(s32)rec->pos.z << 16;
    if (--t->countdown == 0) {
        rec->state = 1;
    }
}

/* State 3 of the wander mode (the table of Stg_wander_run); the same code as Stg_near_mode1_wait.
 * Countdown step: decrements the record's halfword f350 and, when it reaches zero, sets its state byte to 1. */
void Stg_wander_wait(StgRec *hdr) {
    if (--hdr->f350 == 0) {
        hdr->state = 1;
    }
}

/* State 4 of the wander mode: walks in a circle (heading + 0x80 a frame) until the countdown f350 ends; a player in front starts the turn away (state 6).
 * If Stg_player_in_front_box(r, 0x40, 0x64) is nonzero: f360 = state, f362 = fAC, state = 6, fAC =
 * Stg_near_stand_anim(f02). Otherwise: --f350 == 0 sets state = 1, then Actor_move_by_heading(r, f44, 0, 0) and
 * f56 = (f56 + 0x80) & 0xFFF. */
void Stg_wander_circle(StgRec *rec) {
    if (Stg_player_in_front_box(rec, 0x40, 0x64)) {
        rec->f360 = rec->state;
        /* matching form: the `(u8)` cast (without it: 9 differing lines, 168 -> 176 B) */
        rec->f362 = (u8)rec->anim_id;
        rec->state = 6;
        rec->anim_id = Stg_near_stand_anim(rec->f02);
    } else {
        if (--rec->f350 == 0) {
            rec->state = 1;
        }
        Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
        rec->f56 = (rec->f56 + 0x80) & 0xFFF;
    }
}

s32 Bearing_step_toward_angle(s32, s32, s32);

/* State 5 of the wander mode: turns the heading toward f64 by the step Bearing_step_toward_angle(f64, f56, 0x40) returns; once there, the state f366 (1, or 2 back to the walk).
 * delta = Bearing_step_toward_angle(f64, f56, 0x40); when it is 0, state = f366. In every case f56 = (f56 +
 * delta) & 0xFFF. */
void Stg_wander_turn(StgRec *rec) {
    s16 delta;

    delta = Bearing_step_toward_angle(rec->f64, rec->f56, 0x40);
    if (delta == 0) {
        rec->state = rec->f366;
    }
    rec->f56 = (rec->f56 + delta) & 0xFFF;
}

/* State 6 of the wander mode (the player stood in front): f64 = the heading + 0x800, the walk animation, then the turn (state 5) and back to state 1.
 * Sets f64 = (f56 + 0x800) & 0xFFF, fAC = Stg_near_walk_anim(f02), f366 = 1 and state = 5. */
void Stg_wander_turn_away(StgRec *rec) {
    rec->f64 = (rec->f56 + 0x800) & 0xFFF;
    rec->anim_id = Stg_near_walk_anim(rec->f02);
    rec->f366 = 1;
    rec->state = 5;
}

extern u32 St13_near_mode4_step_handlers[];

/* Mode 4 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): its state table starts with a turn to face the player.
 * Runs the state handler of a stage record: calls the function that the table St13_near_mode4_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode4_run(StgRec *obj) {
    PS1_FN(StgFn, St13_near_mode4_step_handlers[obj->sub.cnt])(obj);
}

void Player_post_request(s32, s32, s32, s32);
/*
 * State 0 of near-actor mode 4 (the table of Stg_near_mode4_run): saves heading and animation, starts the turn to face the player.
 * Sub-state 0 of a stage object's "turn to face the player" routine: a handler picked by the object's sub-state counter
 * obj->sub.cnt (entry 0 of the state tables of near-actor modes 4 and 5: the mode 4 and mode 5 copies are identical code).
 *   - steps sub.cnt on, keeps the current heading f56 in sub.f4 and the animation byte fAC in sub.f2 (the last state puts
 *     the animation back);
 *   - sets fAC to the animation the stage helper picks for the object's kind (f02);
 *   - sets the turn limit sub.f6 to an eighth of the absolute angle from the heading to the player's position
 *     (Bearing_step_yaw with the limit 0x800, so the angle comes back unlimited);
 *   - calls Player_post_request with the object's position, 0, 0 and its byte f0C (what that starts is not read).
 * Reads Player_work_pos (the player's position). Returns nothing.
 */
void Stg_near_mode4_face_begin(StgRec *obj) {
    StgSub *sub;

    obj->sub.cnt++;
    obj->sub.f4 = obj->f56;
    obj->sub.f2 = obj->anim_id;
    obj->anim_id = Stg_near_stand_anim(obj->f02);
    sub = &obj->sub;
    /* (s16) casts kept: removing one gives 4, 8 or 6 differing lines (236 -> 228 B) (formlint) */
    sub->f6 = ((s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)Player_work_pos, obj->f56, 0x800) < 0) ? ((u32)-(s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)Player_work_pos, obj->f56, 0x800) >> 3)
                                                              : ((s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)Player_work_pos, obj->f56, 0x800) >> 3);
    Player_post_request((s32)PS1_A(&obj->pos), 0, 0, (u8)obj->f0C);
}

extern u32 D_80098A58;
extern s8 D_800987B0[];
/*
 * State 1 of near-actor mode 4 (also state 1 of mode 6): faces the player until the window flag, then the animation wait.
 * Sub-state 1 of a stage object's "turn to face the player" routine (the mode 4 copy, also state 1 of mode 6; the mode 5 copy is identical code). Every frame, unless bit 6 of f0D is set, it turns the heading f56 toward the player's position
 * by at most the turn limit sub.f6 (Bearing_step_yaw, result added modulo 0x1000). When bit 21 of the message window flags D_80098A58
 * is set it switches fAC to the stage helper's second animation pick for the object's kind (f02) and steps sub.cnt on.
 * Independently, when the byte D_800987B0[0] is 0 it aborts: sub.cnt = 3, clears bit 2 of sub.flags and sets fAC back to the
 * first animation pick. Reads Player_work (the player record). Returns nothing.
 */
void Stg_near_mode4_face_track(StgRec *obj) {
    StgSub *sub = &obj->sub;
    PL_WORK *pl = (PL_WORK *)Player_work;

    if (!((u8)obj->f0D & 0x40)) {
        obj->f56 = (obj->f56 + Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, sub->f6)) & 0xFFF;
        if (D_80098A58 & 0x200000) {
            obj->anim_id = Stg_near_action_anim(obj->f02);
            sub->cnt++;
        }
    }
    if (D_800987B0[0] == 0) {
        sub->cnt = 3;
        sub->flags &= 0xFFFB;
        obj->anim_id = Stg_near_stand_anim(obj->f02);
    }
}

extern s8 D_800987B0[];
/* State 2 of near-actor mode 4 (also of mode 6): keeps facing the player; when the animation ends (fA7 < 0) back to state 1.
 * f56 = (f56 + Bearing_step_yaw(&pos, Player_work_pos, f56, sub.f6)) & 0xFFF. When the s8 fA7 is negative:
 * fAC = Stg_near_stand_anim(f02) and sub.cnt--. Separately, when D_800987B0[0] is 0: sub.cnt = 3, clears
 * mask 0x0004 of sub.flags and fAC = Stg_near_stand_anim(f02). */
void Stg_near_mode4_face_anim_wait(StgRec *rec) {
    rec->f56 = (rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, rec->sub.f6)) & 0xFFF;
    if (rec->fA7 < 0) {
        rec->anim_id = Stg_near_stand_anim(rec->f02);
        rec->sub.cnt--;
    }
    if (D_800987B0[0] == 0) {
        rec->sub.cnt = 3;
        rec->sub.flags &= 0xFFFB;
        rec->anim_id = Stg_near_stand_anim(rec->f02);
    }
}

/* The early-end test of the face-the-player routine's last state (Stg_near_mode4_face_end and its mode 5 twin).
 * Returns 1 or 0 from the byte sub.f2 and the state: for sub.f2 == 1, 1 when state is 4, 5 or 8;
 * for sub.f2 == 3, 1 when state is 4 or 5; 0 otherwise. */
u8 Stg_near_face_skip_turn_back(StgRec *rec) {
    s32 s;

    switch (rec->sub.f2) {
    case 1:
        /* matching form: `rec->state` read twice (cached in a local: 8 differing lines, 132 -> 124 B) */
        s = rec->state;
        if (s >= 4) {
            if (s < 6) {
                return 1;
            }
            if (s == 8) {
                return 1;
            }
        }
        return 0;
    case 3:
        s = rec->state;
        if (s < 6) {
            if (s < 4) {
                return 0;
            }
            return 1;
        }
        return 0;
    default:
        return 0;
    }
    s = 0; /* dead code: the original has 8 more bytes after the switch */
    do {
    } while (s);
}

u8 Stg_near_face_skip_turn_back(StgRec *arg0);
/*
 * State 3 of near-actor mode 4 (also of mode 6): turns back to the saved heading and hands the actor back to its mode f0D & 7.
 * Last sub-state (sub.cnt 3) of a stage object's "turn to face the player" routine (the mode 4 copy, also state 3 of mode 6; the mode 5 copy is identical code): turns the heading f56 back toward the heading saved in sub.f4 by at most sub.f6 per call (Bearing_step_toward_angle gives
 * the limited signed turn). When that turn is 0, or bit 7 of f0D is set, or the stage's own predicate on the object (it
 * looks at sub.f2 and the state byte) says so, the routine ends: fAC gets the animation byte saved in sub.f2, bit 1 of
 * sub.flags is set and f09 = f0D & 7. Otherwise f56 is turned by the delta (modulo 0x1000). Returns nothing.
 */
void Stg_near_mode4_face_end(StgRec *obj) {
    StgSub *sub = &obj->sub;
    /* s16 kept: widening `delta` to s32 gives 3 differing lines (196 -> 192 B) (formlint) */
    s16 delta = Bearing_step_toward_angle(sub->f4, obj->f56, sub->f6);

    if (delta == 0 || ((u8)obj->f0D & 0x80) || Stg_near_face_skip_turn_back(obj)) {
        obj->anim_id = sub->f2;
        sub->flags |= 2;
        obj->f09 = (u8)obj->f0D & 7;
    } else {
        obj->f56 = (obj->f56 + delta) & 0xFFF;
    }
}

extern u32 St13_near_mode5_step_handlers[];

/* Mode 5 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): its state table starts with a turn to face the player.
 * Runs the state handler of a stage record: calls the function that the table St13_near_mode5_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode5_run(StgRec *obj) {
    PS1_FN(StgFn, St13_near_mode5_step_handlers[obj->sub.cnt])(obj);
}

/*
 * State 0 of near-actor mode 5 (the table of Stg_near_mode5_run): the same code as Stg_near_mode4_face_begin.
 * Sub-state 0 of a stage object's "turn to face the player" routine: a handler picked by the object's sub-state counter
 * obj->sub.cnt (entry 0 of the state tables of near-actor modes 4 and 5: the mode 4 and mode 5 copies are identical code).
 *   - steps sub.cnt on, keeps the current heading f56 in sub.f4 and the animation byte fAC in sub.f2 (the last state puts
 *     the animation back);
 *   - sets fAC to the animation the stage helper picks for the object's kind (f02);
 *   - sets the turn limit sub.f6 to an eighth of the absolute angle from the heading to the player's position
 *     (Bearing_step_yaw with the limit 0x800, so the angle comes back unlimited);
 *   - calls Player_post_request with the object's position, 0, 0 and its byte f0C (what that starts is not read).
 * Reads Player_work_pos (the player's position). Returns nothing.
 */
void Stg_near_mode5_face_begin(StgRec *obj) {
    StgSub *sub;

    obj->sub.cnt++;
    obj->sub.f4 = obj->f56;
    obj->sub.f2 = obj->anim_id;
    obj->anim_id = Stg_near_stand_anim(obj->f02);
    sub = &obj->sub;
    /* (s16) casts kept: removing one gives 4, 8 or 6 differing lines (236 -> 228 B) (formlint) */
    sub->f6 = ((s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)Player_work_pos, obj->f56, 0x800) < 0) ? ((u32)-(s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)Player_work_pos, obj->f56, 0x800) >> 3)
                                                              : ((s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)Player_work_pos, obj->f56, 0x800) >> 3);
    Player_post_request((s32)PS1_A(&obj->pos), 0, 0, (u8)obj->f0C);
}

/*
 * State 1 of near-actor mode 5: the same code as Stg_near_mode4_face_track; here sub.cnt + 1 is the turn back.
 * Sub-state 1 of a stage object's "turn to face the player" routine (the mode 5 copy; the mode 4 copy is identical code). Every frame, unless bit 6 of f0D is set, it turns the heading f56 toward the player's position
 * by at most the turn limit sub.f6 (Bearing_step_yaw, result added modulo 0x1000). When bit 21 of the message window flags D_80098A58
 * is set it switches fAC to the stage helper's second animation pick for the object's kind (f02) and steps sub.cnt on.
 * Independently, when the byte D_800987B0[0] is 0 it aborts: sub.cnt = 3, clears bit 2 of sub.flags and sets fAC back to the
 * first animation pick. Reads Player_work (the player record). Returns nothing.
 */
void Stg_near_mode5_face_track(StgRec *obj) {
    StgSub *sub = &obj->sub;
    PL_WORK *pl = (PL_WORK *)Player_work;

    if (!((u8)obj->f0D & 0x40)) {
        obj->f56 = (obj->f56 + Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, sub->f6)) & 0xFFF;
        if (D_80098A58 & 0x200000) {
            obj->anim_id = Stg_near_action_anim(obj->f02);
            sub->cnt++;
        }
    }
    if (D_800987B0[0] == 0) {
        sub->cnt = 3;
        sub->flags &= 0xFFFB;
        obj->anim_id = Stg_near_stand_anim(obj->f02);
    }
}

/*
 * State 2 of near-actor mode 5: the same code as Stg_near_mode4_face_end.
 * Last sub-state (sub.cnt 2 in mode 5) of a stage object's "turn to face the player" routine (the mode 5 copy; the mode 4 copy is identical code): turns the heading f56 back toward the heading saved in sub.f4 by at most sub.f6 per call (Bearing_step_toward_angle gives
 * the limited signed turn). When that turn is 0, or bit 7 of f0D is set, or the stage's own predicate on the object (it
 * looks at sub.f2 and the state byte) says so, the routine ends: fAC gets the animation byte saved in sub.f2, bit 1 of
 * sub.flags is set and f09 = f0D & 7. Otherwise f56 is turned by the delta (modulo 0x1000). Returns nothing.
 */
void Stg_near_mode5_face_end(StgRec *obj) {
    StgSub *sub = &obj->sub;
    /* s16 kept: widening `delta` to s32 gives 3 differing lines (196 -> 192 B) (formlint) */
    s16 delta = Bearing_step_toward_angle(sub->f4, obj->f56, sub->f6);

    if (delta == 0 || ((u8)obj->f0D & 0x80) || Stg_near_face_skip_turn_back(obj)) {
        obj->anim_id = sub->f2;
        sub->flags |= 2;
        obj->f09 = (u8)obj->f0D & 7;
    } else {
        obj->f56 = (obj->f56 + delta) & 0xFFF;
    }
}

extern u32 St13_near_mode6_step_handlers[];

/* Mode 6 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): the mode Stg_near_selected_mode_set picks for kind 0x34 when the player selects the actor.
 * Runs the state handler of a stage record: calls the function that the table St13_near_mode6_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode6_run(StgRec *obj) {
    PS1_FN(StgFn, St13_near_mode6_step_handlers[obj->sub.cnt])(obj);
}

/* State 0 of near-actor mode 6 (kind 0x34 when selected): a player in front gets the face-the-player states 1..3 (message f0C), else states 4..5 (f0C + 1).
 * Copies f56 to sub.f4 and fAC to sub.f2, then r = Stg_player_in_front_box(r, 0xFA, 0xC8). When r is
 * when nonzero, fAC = Stg_near_stand_anim(f02), sub.f6 = Bearing_step_yaw(&pos, player pos, f56, 0x800) as s16,
 * made positive and >> 3, sub.cnt++, k = f0C. Otherwise: g = Bearing_step_yaw(..., 0x20) > 0, sub.f6
 * = g, fAC = 3 if g else 4, sub.cnt = 4, k = f0C + 1. Always ends with Player_post_request(&pos, 0, 0,
 * k). */
void Stg_near_mode6_begin(StgRec *rec) {
    StgSub *sub;
    u32 r;
    PL_WORK *pl = (PL_WORK *)Player_work; /* Player_work (PS1-layout) */
    s32 k;

    rec->sub.f4 = rec->f56;
    rec->sub.f2 = rec->anim_id;
    r = Stg_player_in_front_box(rec, 0xFA, 0xC8);
    sub = &rec->sub;
    if (r) {
        rec->anim_id = Stg_near_stand_anim(rec->f02);
        /* NEEDED (formlint): dropping either cast on this line changes 6 or 7 lines (340 to 336 or 332 B). */
        /* Dropping the cast in the final arm changes 9 lines (340 to 332 B). */
        sub->f6 = ((s16)Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x800) < 0) ? ((u32)-(s16)Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x800) >> 3)
                                                                      : ((s16)Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x800) >> 3);
        sub->cnt++;
        /* NEEDED (formlint): dropping the cast changes 1 line. */
        k = (u8)rec->f0C;
    } else {
        /* NEEDED (formlint): dropping the cast changes 5 lines (340 to 336 B). */
        s32 g = (s16)Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x20) > 0;

        sub->f6 = g;
        rec->anim_id = g ? 3 : 4;
        sub->cnt = 4;
        k = (u8)rec->f0C + 1;
    }
    Player_post_request((s32)PS1_A(&rec->pos), 0, 0, (u8)k);
}

extern s8 D_800987B0[];

/* State 4 of near-actor mode 6 (the player was not in front): waits for the posted request (D_800987B0) to end, then animation 5 or 6 by the side.
 * When D_800987B0[0] is 0: clears mask 0x0004 of sub.flags, fAC = 5 if sub.f6 is nonzero else 6,
 * and sub.cnt++. */
void Stg_near_mode6_behind_wait(StgRec *rec) {
    StgSub *s = &rec->sub;

    if (D_800987B0[0] == 0) {
        s->flags &= 0xFFFB;
        if (s->f6 != 0) {
            rec->anim_id = 5;
        } else {
            rec->anim_id = 6;
        }
        s->cnt++;
    }
}


/* State 5 of near-actor mode 6: when the animation ends, restores the saved animation and hands the actor back to its mode f0D & 7.
 * When the s8 fA7 is negative: fAC = Stg_near_stand_anim(f02), then fAC = sub.f2 (overwriting it), sets
 * mask 0x0002 in sub.flags and f09 = f0D & 7. */
void Stg_near_mode6_behind_end(StgRec *rec) {
    if (rec->fA7 < 0) {
        rec->anim_id = Stg_near_stand_anim(rec->f02);
        rec->anim_id = rec->sub.f2;
        rec->sub.flags |= 2;
        rec->f09 = rec->f0D & 7;
    }
}

extern u32 St13_near_mode7_step_handlers[];

/* Mode 7 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): the mode Stg_near_selected_mode_set picks for kind 0x11 when the player selects the actor.
 * Runs the state handler of a stage record: calls the function that the table St13_near_mode7_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode7_run(StgRec *obj) {
    PS1_FN(StgFn, St13_near_mode7_step_handlers[obj->sub.cnt])(obj);
}

extern u8 D_800B51B9;
extern u8 D_800B51BA;
void Camera_move_start_scene_hold(s32 *, s32, s32, s32);
s32 Bearing_between_svec(SVECTOR *a, SVECTOR *b);
extern s32 D_800A396C;
/* State 0 of near-actor mode 7 (kind 0x11 when selected): player byte +9 = 0x10 and flag 2 off, the scene camera on the actor, the turn to face the player.
 * Copies f56 to sub.f4 and fAC to sub.f2, sets D_800B51B9 = 0x10, D_800B51BA = 0, clears mask 0x02
 * of the player byte f00, then calls Camera_move_start_scene_hold(v, 0x100, Bearing_between_svec(&pos
 * copy, player pos), D_800A396C + 0x6C) with v = {pos.x, pos.y - 0x30, pos.z, host zero}. Then fAC
 * = Stg_near_stand_anim(f02), sub.f6 = Bearing_step_yaw(&pos, player pos, f56, 0x800) as s16 (negated and
 * >> 3 when negative, else >> 3) and sub.cnt++. */
void Stg_near_mode7_camera_begin(StgRec *rec) {
    s32 v[4]; /* Camera_move_start_scene_hold passes it on to a copy of four words */
    SVECTOR from;
    PL_WORK *pl = (PL_WORK *)Player_work;
    StgSub *sub;

    rec->sub.f4 = rec->f56;
    rec->sub.f2 = rec->anim_id;
    D_800B51B9 = 0x10;
    D_800B51BA = 0;
    pl->f00 &= 0xFD;
    from = *(SVECTOR *)&rec->pos;
    v[0] = rec->pos.x;
    v[1] = rec->pos.y - 0x30;
    v[2] = rec->pos.z;
    PS1_RESIDUE(v[3]); /* the fourth word is stack residue on the PS1; the copy reads it, so it is zero on the host */
    Camera_move_start_scene_hold(v, 0x100, Bearing_between_svec(&from, (SVECTOR *)&pl->pos), D_800A396C + 0x6C);
    rec->anim_id = Stg_near_stand_anim(rec->f02);
    sub = &rec->sub;
    /* Matching form: repeat the bearing call in each arm, as in the original; do not cache the sign-test result. */
    sub->f6 = ((s16)Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x800) < 0)
                  ? ((u32)-(s16)Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x800) >> 3)
                  : ((s16)Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x800) >> 3); /* matching: the (s16) cast of the turn (without it 6 differing lines, 352 -> 344 B) */
    sub->cnt++;
}

u32 Camera_is_blending(void);
void Player_post_request(s32, s32, s32, s32);
/* State 1 of near-actor mode 7: once Camera_is_blending is 0, posts request 0xD (f0C) and goes on; faces the player meanwhile.
 * When Camera_is_blending() is 0: Player_post_request(&pos, 0xD, 0, f0C) and sub.cnt++. Always: f56 = (f56 +
 * Bearing_step_yaw(&pos, player pos, f56, sub.f6)) & 0xFFF. */
void Stg_near_mode7_request_post(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)Player_work; /* Player_work (PS1-layout) */

    if (Camera_is_blending() == 0) {
        Player_post_request((s32)PS1_A(&rec->pos), 0xD, 0, (u8)rec->f0C);
        rec->sub.cnt++;
    }
    rec->f56 = (rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, rec->sub.f6)) & 0xFFF;
}

s32 Camera_move_end_scene_restore(void);
/* State 2 of near-actor mode 7: faces the player; request done: camera back and state 4; main state 6 entered: state 3.
 * Always f56 = (f56 + Bearing_step_yaw(&pos, Player_work_pos, f56, sub.f6)) & 0xFFF. Then when
 * D_800987B0[0] is 0: clears mask 0x0004 of sub.flags, sub.cnt += 2, fAC = Stg_near_stand_anim(f02),
 * Camera_move_end_scene_restore(); otherwise when Game_work == 6: sub.cnt++. */
void Stg_near_mode7_face_track(StgRec *rec) {
    rec->f56 = (rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, rec->sub.f6)) & 0xFFF;
    if (D_800987B0[0] == 0) {
        rec->sub.flags &= 0xFFFB;
        rec->sub.cnt += 2;
        rec->anim_id = Stg_near_stand_anim(rec->f02);
        Camera_move_end_scene_restore();
    } else if (Game_work == 6) {
        rec->sub.cnt++;
    }
}

/* State 3 of near-actor mode 7: waits for main state 3 (Game_play_state) to come back, stops the texts and goes back to state 2.
 * When Game_work == 3: Moji_work_stop_all(), Moji_start_stage_message(0, 0xDC) and sub.cnt--. */
void Stg_near_mode7_play_wait(StgRec *rec) {
    if (Game_work == 3) {
        Moji_work_stop_all();
        Moji_start_stage_message(0, 0xDC);
        rec->sub.cnt--;
    }
}

/* State 4 of near-actor mode 7: turns back to the saved heading; then clears player byte +9, sets its flag 2 and hands the actor back to its mode f0D & 7.
 * delta = Bearing_step_toward_angle(sub.f4, f56, sub.f6). When (s16)delta is 0 or mask 0x80 of f0D is set, and
 * Camera_is_blending() is 0: D_800B51B9 = 0, D_800B51BA = 0, sets mask 0x02 of the player byte f00, fAC
 * = sub.f2, sets mask 0x0002 in sub.flags and f09 = f0D & 7. Always f56 = (f56 + (s16)delta) &
 * 0xFFF. */
void Stg_near_mode7_face_end(StgRec *rec) {
    StgSub *sub = &rec->sub;
    PL_WORK *pl = (PL_WORK *)Player_work;
    s32 delta = Bearing_step_toward_angle(sub->f4, rec->f56, sub->f6);

    if ((s16)delta == 0 || ((u8)rec->f0D & 0x80)) {
        if (Camera_is_blending() == 0) {
            D_800B51B9 = 0;
            D_800B51BA = 0;
            pl->f00 |= 2;
            rec->anim_id = sub->f2;
            sub->flags |= 2;
            rec->f09 = (u8)rec->f0D & 7;
        }
    }
    rec->f56 = (rec->f56 + (s16)delta) & 0xFFF;
}

extern u32 St13_near_mode8_step_handlers[];

/* Mode 8 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): the mode Stg_near_selected_mode_set picks for kind 0x49 when the player selects the actor.
 * Runs the state handler of a stage record: calls the function that the table St13_near_mode8_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode8_run(StgRec *obj) {
    PS1_FN(StgFn, St13_near_mode8_step_handlers[obj->sub.cnt])(obj);
}

/* State 0 of near-actor mode 8 (kind 0x49 when selected): animation 8, saves heading and animation, starts the turn to face the player (request f0C).
 * Sets fAC = 8, sub.cnt++, sub.f4 = f56, sub.f2 = the old fAC and sub.f6 = Bearing_step_yaw(&pos,
 * Player_work_pos, f56, 0x800) as s16 (negated and >> 3 when negative, else >> 3); then
 * Player_post_request(&pos, 0, 0, f0C). */
void Stg_near_mode8_face_begin(StgRec *rec) {
    StgSub *sub;
    /* matching form: u8 `old` (as u32 or s32: 1 differing line, same size) */
    u8 old = rec->anim_id;

    rec->anim_id = 8;
    rec->sub.cnt++;
    rec->sub.f4 = rec->f56;
    rec->sub.f2 = old;
    sub = &rec->sub;
    /* matching form: the three `(s16)` casts (without one: 3 to 7 differing lines, 232 -> 224 B) */
    sub->f6 = ((s16)Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, 0x800) < 0) ? ((u32)-(s16)Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, 0x800) >> 3)
                                                              : ((s16)Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, 0x800) >> 3);
    Player_post_request((s32)PS1_A(&rec->pos), 0, 0, (u8)rec->f0C);
}

/* State 1 of near-actor mode 8: faces the player until the posted request (D_800987B0) ends, then animation 9.
 * Always f56 = (f56 + Bearing_step_yaw(&pos, Player_work_pos, f56, sub.f6)) & 0xFFF. When D_800987B0[0]
 * is 0, fAC = 9, clears mask 0x0004 of sub.flags and sub.cnt++. */
void Stg_near_mode8_face_track(StgRec *rec) {
    rec->f56 = (rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, rec->sub.f6)) & 0xFFF;
    if (D_800987B0[0] == 0) {
        rec->anim_id = 9;
        rec->sub.flags &= 0xFFFB;
        rec->sub.cnt++;
    }
}

/* State 2 of near-actor mode 8: turns back to the saved heading; with the animation ended, restores it and hands the actor back to its mode f0D & 7.
 * delta = Bearing_step_toward_angle(sub.f4, f56, sub.f6). When the s8 fA7 is negative and (s16)delta is 0: fAC
 * = Stg_near_stand_anim(f02), then fAC = sub.f2 (overwriting it), sets mask 0x0002 in sub.flags and f09
 * = f0D & 7. Always f56 = (f56 + (s16)delta) & 0xFFF. */
void Stg_near_mode8_face_end(StgRec *rec) {
    s32 delta = Bearing_step_toward_angle(rec->sub.f4, rec->f56, rec->sub.f6);

    if (rec->fA7 < 0 && (s16)delta == 0) {
        rec->anim_id = Stg_near_stand_anim(rec->f02);
        rec->anim_id = rec->sub.f2;
        rec->sub.flags |= 2;
        rec->f09 = rec->f0D & 7;
    }
    rec->f56 = (rec->f56 + (s16)delta) & 0xFFF;
}

extern u32 D_800B5334;

/* Called by Stg_near_actor_step when the sub-record's flag 2 is set: switches the actor the player has selected to its mode for the kind.
 * When the record at D_800B5334 is rec itself: f09 = 6 for f02 == 0x34, 7 for 0x11, 8 for 0x49,
 * else 4; then sub.cnt = 0 and sub.flags = (sub.flags | 4) & 0xFFFD (sets mask 0x0004, clears mask
 * 0x0002). */
void Stg_near_selected_mode_set(StgRec *rec) {
    StgRec *obj;
    StgSub *sub;
    u32 kind;

    obj = PS1_P(StgRec, D_800B5334);
    sub = &rec->sub;
    if (obj == rec) {
        kind = obj->f02;
        if (kind == 0x34) {
            obj->f09 = 6;
        } else if (kind == 0x11) {
            obj->f09 = 7;
        } else if (kind == 0x49) {
            obj->f09 = 8;
        } else {
            obj->f09 = 4;
        }
        sub->cnt = 0;
        sub->flags = (sub->flags | 4) & 0xFFFD;
    }
}

/* The action animation of a near actor of kind f02, which the idle and other mode handlers play after a wait (stored in fAC).
 * Returns by the low byte of kind: 0 for 0, 0x39 and 0x50; 1 for 0x11; 9 for 0x2A; (rand() & 1) |
 * 8 for 0x53; 8 otherwise. */
s32 Stg_near_action_anim(s32 kind) {
    switch (kind & 0xFF) {
    case 0:
    case 0x39:
    case 0x50:
        return 0;
    case 0x11:
        return 1;
    case 0x2A:
        return 9;
    case 0x53:
        return (rand() & 1) | 8;
    default:
        return 8;
    }
}

/* Returns 1 when the low byte of kind is 0x11, else 0. */
s32 Stg_near_stand_anim(s32 kind) {
    return (kind & 0xFF) == 0x11;
}

/* The walk animation of a near actor of kind f02 (callers store it in fAC beside the walk speed of Stg_near_move_speed).
 * Returns 0 when kind is 0x39, 0x4C or 0x4D, else 1. */
s32 Stg_near_walk_anim(u8 kind) {
    switch (kind) {
    case 0x39:
    case 0x4C:
    case 0x4D:
        return 0;
    }
    return 1;
}

extern u8 St13_near_walk_speeds[];

/* The move speed of a near actor (stored in f44): sel 1 the kind's walk speed from its byte table, else a run speed by kind (0x40, 0x140 or 0x180).
 * Returns St13_near_walk_speeds[f02] when the low byte of mode is 1; otherwise 0x40 for f02 == 0x2A, 0x140
 * for f02 == 5 and 0x180 for any other f02. */
s16 Stg_near_move_speed(StgRec *rec, s32 mode) {
    if ((u8)mode != 1) {
        /* matching form: `rec->f02` read 3 times (cached in a local: 5 differing lines, same size) */
        if (rec->f02 == 0x2A) {
            return 0x40;
        }
        if (rec->f02 == 5) {
            return 0x140;
        }
        return 0x180;
    }
    return St13_near_walk_speeds[rec->f02];
}

/* Whether the player is within a box in front of the object: the centre is the object's x and z (+0x14, +0x18) displaced by about `ahead` position units along its heading f56
 * (the `<< 4` only adapts the scale of Offset_rotate_y, which takes the offset as a fixed-point value and turns it by the heading; the two offset halfwords used here are the upper halves of
 * its x and z words), and the box reaches `margin` either side: the 16-bit distances to the player (Player_work_pos, D_800B51C8), plus `margin`, are both below twice `margin` (unsigned
 * halfwords). The two offset halfwords are read into s32 temporaries first (matching: reading them inside the sums changes the load order and the signedness).
 * The same function as st05's Stg_player_in_front_box (identical asm: tools/families.py). */
u8 Stg_player_in_front_box(StgRec *obj, s32 ahead, s32 margin) {
    s32 offset[4]; /* a VECTOR: Offset_rotate_y writes all four words; the halfwords at +2 and +10 are read (PS1-layout) */
    s32 lim;
    u16 dx; /* matching: u16 (a wider local gives 164 B) */
    s32 dz;
    s32 offset_x;
    s32 offset_z;

    Offset_rotate_y(offset, obj->f56, (s16)((u32)ahead << 4), 0, 0);
    offset_x = ((s16 *)offset)[1];
    offset_z = ((s16 *)offset)[5];
    dx = margin + (obj->pos.x + offset_x - Player_work_pos[0]);
    dz = margin + ((u16)obj->pos.z + offset_z - (u16)D_800B51C8[0]);
    lim = (u16)margin << 1;
    if (dx < lim) {
        if ((u16)dz < lim) {
            return 1;
        }
    }
    return 0;
}

extern u32 St13_actor_slot_handlers[];

/* Copies pos, fix and rot to pos2, fix2 and rot2, calls the handler St13_actor_slot_handlers[f03](r), then when
 * mask 0x02 of f00 is set calls Shadow_queue_actor(r, 0xC, 0x200, 0).
 * Entry of the kind table D_80116060: keeps last frame's position, runs the handler row entry at the byte +3, draws the shadow with flag 2. */
void Stg_actor_slot_run(ObjHdr *h) {
    StgRec *rec = (StgRec *)h; /* table handler type */
    StgMove *m = (StgMove *)rec;

    m->pos2 = m->pos;
    m->fix2 = m->fix;
    m->rot2 = m->rot;
    PS1_FN(StgFn, St13_actor_slot_handlers[rec->f03])(rec);
    if (rec->f00 & 2) {
        Shadow_queue_actor((u8 *)rec, 0xC, 0x200, 0);
    }
}

void Chase_init(u8 *, u8, u32);
s32 Record_height_probe(u8 *);
void *Stg_turn_offset_by_heading(void *, s32, s16, s16, s32);
extern u32 D_80098844;
extern u8 St13_variant_actor_ground_probe_vector[];
extern u8 St13_interactive_object_reach_box[];
extern u8 St13_interactive_object_ground_probe_vector[];

/* The interactive object's record through its position copy at +0x310 (a kind type, docs/record-kinds.md form 2: the handlers keep the
 * table's StgRec * and cast at the access; PS1_LAYOUT below). `near_pos` is the box corner turned by the heading plus the position:
 * Stg_interactive_object_setup builds it, Stg_interactive_object_destroy drops its effect there (Stg_interactive_object_run hands its
 * address to Nearobj_append_single). The generic StgRec has the halfwords f310, f312 and the word f314 there. */
typedef struct {
    STG_REC_HEAD_PREFIX
    u8 f0F;
    STG_REC_010
    STG_REC_0C4_GENERIC
    STG_REC_0CC
    STG_REC_180_GENERIC
    STG_REC_2C8
    u16 group_flags;       /* 0x308, the group flags */
    u16 f30A;       /* 0x30A */
    s16 near_value_lo;       /* 0x30C */
    s16 near_value_hi;       /* 0x30E */
    StgPos near_pos; /* 0x310 */
} St13InteractRec;
PS1_LAYOUT(St13InteractRec, 0x318);
STATIC_ASSERT(STG_OFF(St13InteractRec, group_flags) == 0x308, st13_interact_off_308);
STATIC_ASSERT(STG_OFF(St13InteractRec, near_pos) == 0x310, st13_interact_off_310);

/* Init of an actor slot: flag bits 1 and 2, size words 0x200, colour 0x4210, height from Record_height_probe, the animation rows, group flags 0 and word
 * 0x08880000, the box (-0x30, -0x48, 0, 0x48) and Chase_init on +0x328. The position copy at +0x310 is the box turned by the heading f56
 * plus the record's position; f6E, fB0 and fB2 = descriptor byte 8 of D_80098844 (by f02).
 * Called by the object's slot 0 state (Stg_interactive_object_state in st00) and Stg_interactive_object_talk (f09 0): sets the interactive object's flags, box and animation rows. */
void Stg_interactive_object_setup(StgRec *rec) {
    StgBox318 *box = (StgBox318 *)((u8 *)rec + 0x318); /* PS1-layout: the box halfwords from +0x318 */
    StgPos *sum = &((St13InteractRec *)rec)->near_pos; /* the position copy at +0x310 */
    StgPos turned;
    s32 height;
    s32 descriptor_value;

    rec->rot_x = 0;
    rec->rot_z = 0;
    rec->f64 = 0x40;
    rec->f00 |= 6;
    Table_lookup_entry_stage((u8 *)rec, 0);
    rec->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(rec, 0x200, 0);
    rec->f15E = 0x4210;
    height = Record_height_probe((u8 *)rec);
    rec->pos.y = height;
    rec->f20 = (u32)height << 0x10;
    rec->f78 = (s32)PS1_A(St13_interactive_object_ground_probe_vector);
    rec->f10 = (s32)PS1_A(St13_interactive_object_reach_box);
    rec->vel_x = 0xA;
    rec->vel_y = 0;
    rec->vel_z = 0;
    rec->f74 = 0;
    rec->f308 = 0;
    *sum = rec->pos;
    box->x = -0x30;
    box->y = -0x48;
    box->f6 = 0x48;
    rec->f31C = 0;
    STG_SET_HALF_PAIR(rec->f30C, rec->f30E, 0, 0x888);
    rec->f30A = 0;
    Chase_init((u8 *)rec + 0x328, 0, -0x60); /* PS1-layout */
    Stg_turn_offset_by_heading(&turned, rec->f56, box->x, box->y, (s16)rec->f31C);
    *sum = turned;
    sum->x += rec->pos.x;
    sum->y += rec->pos.y;
    sum->z += rec->pos.z;
    descriptor_value = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[8];
    rec->f09 = 0;
    rec->f6E = descriptor_value;
    rec->fB0 = descriptor_value;
    rec->fB2 = descriptor_value;
}

s32 Stg_interactive_object_available(StgRec *);
s32 Stg_interactive_object_facing_test(StgRec *);

/* Switch on f08 (cases 0-10); case 0 runs Stg_interactive_object_setup first and cases 0 and 1 fall through into
 * the next case; case 10 calls Pool_apply_flags(0x3FE, 2) and Actor_work_clear(player), clears player
 * f184, sets mask 0x02 in the player's f00, clears mask 0x02 of the halfword at +0x308 and sets
 * f08 = 1. After the switch it always calls Hit_queue_test(obj, 1, 0, 0) and
 * Nearobj_append_single(&pos, 0x28, 0, 0x8000, f01, ...) and clears the word at +0x320. The body is st0e's copy (the same asm), which needs
 * no frame pad (m7-stgapply63 r1: the pad local of the earlier form was devicelint D5). */
void Stg_interactive_object_state(StgRec *obj) {
    u8 *grp = (u8 *)obj + 0x308; /* PS1-layout: the group, flags at +0 and the effect word at +0x18 */
    PL_WORK *player = (PL_WORK *)Player_work;
    u8 nextState; /* a byte (or s16): as an s32, 11 differing lines */

    switch (obj->f08) {
    case 0:
        Stg_interactive_object_setup(obj);
        obj->f08 = obj->f08 + 1;
        /* fallthrough */
    case 1:
        if (Stg_interactive_object_available(obj) & 0xFF) {
            Actor_anim_select_yaw_pose((u8 *)obj, 0, 0);
        } else {
            Actor_anim_select_yaw_pose((u8 *)obj, 2, 0x10);
            *(u16 *)grp |= 2;
        }
        obj->f08 = obj->f08 + 1;
        /* fallthrough */
    case 2:
        if (player->f184 != PS1_A(obj)) {
            break;
        }
        if (Stg_interactive_object_facing_test(obj) & 0xFF) { /* a byte answer: without the mask, 28 differing lines, 1076 B (tools/formlint.py) */
            obj->f08 = obj->f08 + 1;
        } else {
            player->f184 = 0;
        }
        break;
    case 3:
        if (Actor_end_check((u8 *)player) != 0) {
            player->kind = 3;
            player->f09 = 0;
            player->f448 = 0x30;
            STG_SET_BYTE_QUAD(player->f0C, player->f0D, player->f0E, player->f0F, 0, 0, 0, 0);
            Pool_apply_flags(0x3FE, 1);
            nextState = obj->f08 + 1;
            obj->f00 = obj->f00 | 1;
            obj->f06 = obj->f06 | 1;
            obj->f08 = nextState;
        }
        break;
    case 4:
        obj->f08 = obj->f08 + 1;
        break;
    case 5:
        if (!(*(u16 *)grp & 2)) {
            Actor_anim_select_yaw_pose((u8 *)obj, 1, 0);
            Sound_queue_command_at(0x103, &obj->pos);
        } else {
            obj->f08 = obj->f08 + 1;
        }
        obj->f08 = obj->f08 + 1;
        break;
    case 7:
        if (Stg_interactive_object_available(obj) & 0xFF) { /* a byte answer: without the mask, 23 differing lines, 1076 B (tools/formlint.py) */
            s8 kind = obj->f0D; /* s8: as an s32, 36 differing lines, 1072 B (tools/formlint.py) */

            if (kind == 0) {
                Player_post_request(PS1_A(&obj->pos), 2, 0, (s8)obj->f0E);
            } else if (kind == 1) {
                Player_post_request(PS1_A(&obj->pos), 2, 0, 0);
            } else if (kind & 0x80) {
                s32 amount = ((kind & 0x7F) << 8) | obj->f0E;

                amount = amount * 10;
                Moji_start_row_message(2, 1, amount / 10, 0);
                Sce_flag_set(obj->f0C + 0x400);
            } else if ((s8)obj->f0E == -1) {
                Moji_start_row_message(2, 2, 0, 0);
            } else {
                s32 flagIdx = obj->f0C;

                if (flagIdx == 0x40 || flagIdx == 0x42) {
                    Player_post_request(PS1_A(&obj->pos), 2, 0, 0xC);
                } else {
                    Moji_start_row_message(2, 0, obj->f0E, 0);
                }
                Sce_flag_set(obj->f0C + 0x400);
                player->f448 = 0x35;
            }
        } else {
            Moji_start_row_message(2, 2, 0, 0);
        }
        obj->f08 = obj->f08 + 1;
        break;
    case 8:
        if (D_80098A58 & 0x08000000) {
            break;
        }
        if (!(*(u16 *)grp & 2)) {
            Actor_anim_select_yaw_pose((u8 *)obj, 2, 0);
            Sound_queue_command_at(0x104, &obj->pos);
        } else {
            obj->f08 = obj->f08 + 1;
        }
        obj->f08 = obj->f08 + 1;
        break;
    case 6:
    case 9:
        if (obj->fA7 < 0) {
            obj->f08 = obj->f08 + 1;
        }
        Actor_anim_tick_b(obj);
        break;
    case 10:
        Pool_apply_flags(0x3FE, 2);
        Actor_work_clear((u8 *)player);
        player->f184 = 0;
        player->f00 = player->f00 | 2;
        *(u16 *)grp &= 0xFFFD;
        obj->f08 = 1;
        break;
    }
    Hit_queue_test((u8 *)obj, 1, 0, 0);
    Nearobj_append_single((u8 *)&obj->pos, 0x28, 0, 0x8000, obj->f01, grp + 0x18, 0x04000000, 0, 0x80); /* PS1-layout */
    *(u32 *)(grp + 0x18) = 0; /* PS1-layout */
}

s32 Chase_step_toward_player(void *, u8 *);
extern u32 St13_interactive_object_handlers[];

/* Per-frame step of a stage object of this overlay (an entry of the object table, run for the kinds that use the mode table St13_interactive_object_handlers):
 * remembers the animation number (fAC into fAD), sets the colour halfword f15E to 0x4210, and for a nonzero mode asks Chase_step_toward_player
 * about the chase record at +0x328 and sets or clears bit 0 of the flag halfword at +0x308 from its answer. Then it runs the mode
 * handler St13_interactive_object_handlers[mode] (mode = byte +8). Mode 0 queues a hit test of the object (Hit_queue_test); any other mode appends the near-object record at
 * +0x310 (Nearobj_append_single, from the halfword +0x31E, the byte +1, the word at +0x30C and the address of the word at +0x320). If the animation number did
 * not change, the animation is ticked (Actor_anim_tick_b). The word at +0x320 is cleared last. `ext` is the group at +0x308.
 * Slot 1 of the interactive object's two-entry table St13_actor_slot_handlers (its slot 0 is this overlay's own handler, not st00's Stg_interactive_object_state): its per-frame run through the five-entry f08 table. */
void Stg_interactive_object_run(StgRec *obj) {
    u8 *ext;

    obj->prev_anim_id = obj->anim_id;
    ext = (u8 *)obj + 0x308; /* PS1-layout */
    obj->f15E = 0x4210;
    if (obj->f08 != 0) {
        if (Chase_step_toward_player((u8 *)obj + 0x328 /* PS1-layout */, (u8 *)obj)) {
            obj->f308 = obj->f308 | 1;
        } else {
            obj->f308 = obj->f308 & 0xFFFE;
        }
    }
    PS1_FN(StgFn, St13_interactive_object_handlers[obj->f08])(obj);
    if (obj->f08 == 0) {
        Hit_queue_test((u8 *)obj, 1, -1, 0x01000000);
    } else {
        Nearobj_append_single(ext + 8 /* PS1-layout */, *(s16 *)(ext + 0x16) /* PS1-layout */, 0, 0x8000, obj->f01, ext + 0x18 /* PS1-layout */, *(s32 *)(ext + 4) /* PS1-layout */, 0, 0);
    }
    if (obj->prev_anim_id == (u8)obj->anim_id) {
        Actor_anim_tick_b(obj);
    }
    *(s32 *)(ext + 0x18) = 0; /* PS1-layout */
}

extern u32 D_8008CE74;

/* Switch on f09. 0: calls Stg_interactive_object_setup, Actor_anim_select_yaw_pose(r, 0, 0), f09 += 1. 1: when Player_work f184 equals this record, f09 += 1 if
 * Stg_interactive_object_facing_test(r) & 0xFF is non-zero, else f184 = 0. 2: f09 += 1. 3: calls Moji_start_slot_message(4, D_8008CE74, -1), Actor_anim_select_yaw_pose(r, 1, 0), plays
 * sound 0x103 at the position, f09 += 1 and falls into 4: f184 = 0, state = 1, f09 += 1. 5: state -= 1; when it reaches 0 sets f08 = 1, f09 = 0,
 * state = 0x2D and the word at +0x30C to 0x048C0002. */
/* Runs the record state step, including player checks, sound and control-field updates.
 * The object kind is unidentified, so its offset name stays.
 * Slot 0 of the interactive object's f08 table St13_interactive_object_handlers: waits to be the player's selection, then shows text slot 4. */
void Stg_interactive_object_talk(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    StgArea308 *group = (StgArea308 *)((u8 *)rec + 0x308); /* PS1-layout; D7 R1 (2026-11-11): addiu a0,s0,0x308 before the switch; case 5 has no intervening call. */

    switch (rec->f09) {
    case 0:
        Stg_interactive_object_setup(rec);
        Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
        rec->f09 = rec->f09 + 1;
        break;
    case 1:
        if (pl->f184 == PS1_A(rec)) {
            if (Stg_interactive_object_facing_test(rec) & 0xFF) { /* NEEDED: removing this mask: 11 differing lines, 352 -> 348 B. */
                rec->f09 = rec->f09 + 1;
            } else {
                pl->f184 = 0;
            }
        }
        break;
    case 2:
        rec->f09 = rec->f09 + 1;
        break;
    case 3:
        Moji_start_slot_message(4, D_8008CE74, -1);
        Actor_anim_select_yaw_pose((u8 *)rec, 1, 0);
        Sound_queue_command_at(0x103, &rec->pos);
        rec->f09 = rec->f09 + 1;
        /* fall through */
    case 4:
        pl->f184 = 0;
        rec->state = 1;
        rec->f09 = rec->f09 + 1;
        break;
    case 5:
        /* NEEDED: caching the state reload: 8 differing lines, 352 -> 348 B. */
        rec->state = rec->state - 1;
        if (rec->state == 0) {
            rec->f08 = 1;
            rec->f09 = 0;
            rec->state = 0x2D;
            PS1_SET_HALF_PAIR(group->f30C, group->f30E, 2, 0x48C);
        }
        break;
    }
}

void Stg_interactive_object_take_damage(StgRec *);
/* Switch on f09: 0 sets f09 = 1 and falls into 1, which decrements the byte at +0x0A (state) and,
 * when it reaches 0, sets f08 = 3 and f09 = 0. Always ends with Stg_interactive_object_take_damage(r).
 * Slot 1 of the interactive object's f08 table St13_interactive_object_handlers: ticks its countdown and steps on when it runs out; damage through Stg_interactive_object_take_damage. */
void Stg_interactive_object_countdown(StgRec *rec) {
    u8 step = rec->f09;
    /* matching form: u8 `left` (as u32 or s32: 5 differing lines, 112 -> 108 B) */
    u8 left;

    switch (step) {
    case 0:
        rec->f09 = step + 1;
    case 1:
        left = rec->state - 1; /* the countdown byte past f09 */
        rec->state = left;
        if (left == 0) {
            rec->f08 = 3;
            rec->f09 = 0;
        }
        break;
    }
    Stg_interactive_object_take_damage(rec);
}

s32 Stg_interactive_object_spawn_ahead(StgRec *);

/* Switch on f09: 0 sets f09++ when mask 0x01 of the halfword at +0x308 is set; 1, 3 and 5 set
 * state = 4 and f09++ when Stg_interactive_object_spawn_ahead(r) returns nonzero; 2, 4 and 6 decrement state and do
 * f09++ when it reaches 0; 7 sets f08 = 1, f09 = 0, state = 0x1E. Always ends with
 * Stg_interactive_object_take_damage(r).
 * Slot 3 of the interactive object's five-entry f08 table St13_interactive_object_handlers (slot 0 Stg_interactive_object_talk, slot 1 Stg_interactive_object_countdown): once group flag 1 of +0x308 is set it tries a spawn (Stg_interactive_object_spawn_ahead) on each update until one succeeds (a failed allocation is retried on a later update); each success starts a four-update countdown in state before the next attempt, and after the third spawn's countdown it goes back to slot 1 with state 0x1E. */
void Stg_interactive_object_spawn_three(StgRec *rec) {
    u32 left;
    u16 *flags = &rec->f308; /* the group flags at +0x308 */

    switch (rec->f09) {
    case 0:
        if (*flags & 1) {
            rec->f09++;
        }
        break;
    case 1:
    case 3:
    case 5:
        /* matching form: the `& 0xFF` mask (without it: 10 differing lines, 220 -> 216 B) */
        if (Stg_interactive_object_spawn_ahead(rec) & 0xFF) {
            rec->state = 4;
            rec->f09++;
        }
        break;
    case 2:
    case 4:
    case 6:
        left = rec->state - 1;
        rec->state = left;
        if (!(left & 0xFF)) {
            rec->f09++;
        }
        break;
    case 7:
        rec->f08 = 1;
        rec->f09 = 0;
        rec->state = 0x1E;
        break;
    }
    Stg_interactive_object_take_damage(rec);
}

void Stage_pickup_drop_first(void *, void *);

/* When Pool_take_small_effect() returns a record: kind = 5, f2 = 0x80, f3 = 0, f38 = the StgPos at +0x310
 * of r, then Stage_pickup_drop_first(r, &pos) and Pool_defer_class20_free(r).
 * Slot 4 of the interactive object's f08 table St13_interactive_object_handlers; Stg_interactive_object_take_damage selects it when f6E <= 0 after a hit. */
void Stg_interactive_object_destroy(StgRec *rec) {
    StgFx *fx = (StgFx *)Pool_take_small_effect();

    if (fx != 0) {
        fx->flag = 5;
        fx->kind = 0x80;
        fx->f3 = 0;
        fx->pos = ((St13InteractRec *)rec)->near_pos;
        Stage_pickup_drop_first(rec, &rec->pos);
        Pool_defer_class20_free((u8 *)rec);
    }
}

/* Calls Pool_defer_class20_free(r). */
void St13_defer_record_3C0_free_C400(StgRec *rec) {
    Pool_defer_class20_free((u8 *)rec);
}

/* Readiness test of a stage record: 1 when scene flag 0x400 + f0C is still clear and the
 * signed byte f0E is set (not -1), else 0. Callers test only the low byte. Written as an
 * early return: a single `return a && b` form turns into gcc's store-flag tail. */
s32 Stg_interactive_object_available(StgRec *obj) {
    if (Sce_flag_test(obj->f0C + 0x400) != 0 || (s8)obj->f0E == -1) {
        return 0;
    }
    return 1;
}

s32 Actor_probe_target_direction(u8 *, u8 *, s16 *, s32 *);

/* Copies the StgPos at +0x180 to +0xC4 of r and the player pos to the player fC4, then calls
 * Actor_probe_target_direction(r, player, {2, 9, 4}, out); returns 0 when mask 0x10 of its result is set, else 1. */
s32 Stg_interactive_object_facing_test(StgRec *rec) {
    s32 out[4];
    s16 ids[3];

    *(StgPos *)((u8 *)rec + 0xC4) = *(StgPos *)((u8 *)rec + 0x180); /* PS1-layout */
    ((PL_WORK *)Player_work)->fC4 = ((PL_WORK *)Player_work)->pos;
    ids[0] = 2;
    ids[1] = 9;
    ids[2] = 4;
    if (Actor_probe_target_direction((u8 *)rec, Player_work, ids, out) & 0x10) {
        return 0;
    }
    return 1;
}

/* With w = the word at f320 and damage = w & 0xFFFFFF: when damage is nonzero and mask 0x38000000
 * of w is set, fB2 = f6E, f6E -= damage, f30A = 0xA, f08 = 4 and f09 = 0 when f6E is then <= 0
 * (s16), and f15E = 0x7FFF.
 * Called each frame by Stg_interactive_object_countdown and Stg_interactive_object_spawn_three; at f6E <= 0 it selects slot 4 (Stg_interactive_object_destroy). */
void Stg_interactive_object_take_damage(StgRec *rec) {
    u32 damage;
    u32 w;

    w = *(u32 *)&rec->f320; /* vx and vy as one word */
    damage = w & (0x1000000 - 1); /* low 24 bits: the damage amount */
    if ((damage != 0) && (w & 0x38000000)) {
        rec->fB2 = rec->f6E;
        rec->f6E -= damage;
        rec->f30A = 0xA;
        if (rec->f6E <= 0) {
            rec->f08 = 4;
            rec->f09 = 0;
        }
        rec->f15E = 0x7FFF;
    }
}

/* Builds a Y-rotation matrix (angle yaw, plus 0x800 when dz < 0) and rotates the vector (dx,
 * dy, -dz) with ApplyMatrixSV, dx and dz negated first when dz < 0; stores the result at
 * dst and returns dst.
 * Stg_interactive_object_setup turns its box corner by the heading f56 with it. */
void *Stg_turn_offset_by_heading(void *dst, s32 yaw, s16 dz, s16 dy, s32 dx) {
    StgPos in;
    StgPos out;
    s32 mtx[8];
    s16 z_pos;
    s16 x_adj;
    s32 ang;

    ang = yaw;
    z_pos = dz;
    x_adj = dx;
    if (dz < 0) {
        z_pos = -dz;
        x_adj = -dx;
        ang += 0x800;
    }
    mtx[0] = 0x1000;
    mtx[1] = 0;
    mtx[2] = 0x1000;
    mtx[3] = 0;
    mtx[4] = 0x1000;
    mtx[5] = 0;
    mtx[6] = 0;
    mtx[7] = 0;
    RotMatrixY(ang, (MATRIX *)mtx);
    in.x = x_adj;
    in.y = dy;
    in.z = -z_pos;
    ApplyMatrixSV((MATRIX *)mtx, (SVECTOR *)&in, (SVECTOR *)&out);
    *(StgPos *)dst = out;
    return dst;
}

/* When Pool_take_class60_actor() returns a record: sets its bytes 0, 2 and 3 to 3, 6 and 0, calls
 * Actor_move_by_heading(r, 0x6E, 0, 0), lowers pos.y by 0x3C, copies pos and pos << 16 into the new
 * record, sets its words +0x9C = 0x20, +0xA0 = 0x10 and halfword +0x64 = f56, restores r's pos and
 * fix from pos2 and fix2 and calls Sound_queue_command_at(0xB2, &pos). Returns 1 when a record was taken,
 * else 0. */
/* Spawns a positioned effect, restores the source pose and plays sound 0xB2.
 * Returns whether allocation succeeded.
 * Called by Stg_interactive_object_spawn_three (slot 3 of the interactive object's f08 table) once per spawn. */
s32 Stg_interactive_object_spawn_ahead(StgRec *rec) {
    u8 *obj;
    StgMove *source_move;
    StgMove *new_move;

    obj = Pool_take_class60_actor();
    if (obj != NULL) {
        new_move = (StgMove *)obj;
        source_move = (StgMove *)rec;
        ((StgRec *)obj)->f00 = 3;
        ((StgRec *)obj)->f02 = 6;
        ((StgRec *)obj)->f03 = 0;
        Actor_move_by_heading((u8 *)rec, 0x6E, 0, 0);
        source_move->pos.y -= 0x3C;
        new_move->pos = source_move->pos;
        new_move->fix.x = (s32)((u32)new_move->pos.x << 0x10);
        new_move->fix.y = (s32)((u32)new_move->pos.y << 0x10);
        new_move->fix.z = (s32)((u32)new_move->pos.z << 0x10);
        /* Carry Q1 (2026-11-11): read rec before the may-alias obj stores. */
        *(u16 *)(obj + 0x64) = rec->f56; /* PS1-layout */
        ((StgRec *)obj)->f9C = 0x20; /* the new record's words f9C and fA0 (StgRec, form 2) */
        ((StgRec *)obj)->fA0 = 0x10;
        source_move->pos = source_move->pos2;
        source_move->fix = source_move->fix2;
        Sound_queue_command_at(0xB2, &source_move->pos);
    }
    return obj != NULL;
}

extern u32 St13_actor_variant_handlers[];

/* Per-frame step of a stage object of this overlay (an entry of the object table, mode table St13_actor_variant_handlers): the position, fixed-point position
 * and rotation are copied to their "previous" slots (pos2, fix2, rot2), the colour halfword f15E is set to 0x4210 and f1DA to a random
 * number. A record of type 2 (byte +3) in a nonzero mode gets bit 1 of its flag byte set before the mode handler St13_actor_variant_handlers[mode] runs
 * (byte +8) and may have it cleared afterwards. For such a record the signed byte at +0x64 (`flash[0]`) drives two sounds: 0x191 at the
 * record's position when it turns positive and 0x190 when it is back to zero, the byte at +0x67 remembering which one was played. If the colour has bit 15
 * set and the byte at +0x66 is zero, the flag bit is cleared again. For a record of type 2 (any mode) a nonzero low 24 bits of the word at +0x350 force the colour to 0x7FFF. The word
 * at +0x350 is cleared last. `ext` is the group at +0x348. The object is not known, so the function keeps its address name. */
void Stg_actor_variant_run(ObjHdr *h) {
    StgRec *obj = (StgRec *)h; /* table handler type */
    s8 *flash;
    u8 *ext;

    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    obj->f15E = 0x4210;
    ext = (u8 *)obj + 0x348; /* PS1-layout */
    obj->f1DA = rand();
    flash = (s8 *)obj + 0x64; /* PS1-layout */
    if (obj->f03 == 2) {
        if (obj->f08 != 0) {
            obj->f00 |= 2;
        }
    }
    PS1_FN(StgFn, St13_actor_variant_handlers[obj->f08])(obj);
    if (obj->f03 == 2) {
        if (obj->f08 != 0) {
            if (flash[3] != 0) { /* PS1-layout */
                if (flash[0] == 0) { /* PS1-layout */
                    Sound_queue_command_at(0x190, &((StgMove *)obj)->pos);
                    flash[3] = 0; /* PS1-layout */
                }
                if (flash[3] == 0) { /* PS1-layout */
                    goto lo;
                }
            } else {
            lo:
                if (flash[0] > 0) { /* PS1-layout */
                    Sound_queue_command_at(0x191, &((StgMove *)obj)->pos);
                    flash[3] = 1; /* PS1-layout */
                }
            }
            if (((s16)obj->f15E & 0x8000) && flash[2] == 0) { /* PS1-layout */
                obj->f00 &= 0xFD;
            }
        }
        if (obj->f03 == 2 && (*(s32 *)(ext + 8) & 16777215)) { /* PS1-layout */
            obj->f15E = 0x7FFF;
        }
    }
    *(s32 *)(ext + 8) = 0; /* PS1-layout */
}

void Stg_actor_variant_step(StgRec *);
void Actor_reset_13_joint_scales(u8 *);

/* Sets the actor type, life and variant fields from the descriptor table.
 * Initializes the motion block, starts its animation and enters its first tick. */
/* FAKEMATCH(D7, edited body): holds the hit member address across Actor_anim_select_yaw_pose for the damage store (D7, 2026-10-26). The descriptor byte 0xB store is written ahead of the f1DC..fCA stores (Carry Q1, user 2026-11-11: the asm loads it first, and that load through the descriptor table cannot move above the may-alias byte stores through actor). */
void Stg_actor_variant_init(StgRec *actor) {
    StgVariantHit *hit;
    s32 type_life;

    Actor_reset_13_joint_scales((u8 *)actor);
    actor->rot_x = 0;
    actor->rot_z = 0;
    actor->f00 |= 2;
    Table_lookup_entry_stage((u8 *)actor, 0);
    actor->scale_xy = 0x01000100;
    STG_SET_SCALEZ_COLOUR(actor, 0x100, 0);
    actor->f78 = (s32)PS1_A(St13_variant_actor_ground_probe_vector);
    STG_SET_BYTE_QUAD(((StgVariantRec *)actor)->colour_r, ((StgVariantRec *)actor)->colour_g,
                      ((StgVariantRec *)actor)->colour_b, ((StgVariantRec *)actor)->sound_latch, 0, 0, 0, 0);
    STG_SET_BYTE_QUAD(actor->f70, actor->f71, actor->f72, actor->f73, 0, 0, 0, 0);
    STG_SET_BYTE_QUAD(actor->f74, actor->f75, actor->f76, actor->f77, 0, 0, 0, 0);
    actor->f386 = 0;
    actor->f73 = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xA];
    ((StgVariantRec *)actor)->descriptor_flags = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xB]; /* Carry Q1 (user 2026-11-11): stored ahead of the f1DC..fCA stores, as the asm loads it first */
    actor->f1DC = 0;
    actor->f1D8 = 0;
    actor->f1DD = 0x1E;
    ((StgVariantRec *)actor)->sound_latch = 0;
    actor->fCA = 0;
    Chase_init((u8 *)actor + 0x368, 5, -0x60); /* PS1-layout */
    type_life = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8] << 4;
    hit = &((StgVariantRec *)actor)->hit;
    actor->f6E = type_life;
    actor->fB0 = type_life;
    actor->fB2 = type_life;
    actor->f08 = 1;
    if (actor->f03 == 0) {
        actor->vel_x = 0x50;
        actor->f09 = 0;
        actor->state = 0;
        actor->f0F = 0;
        actor->anim_id = 1;
        actor->f385 = 0x78;
        actor->f384 = 0;
    } else {
        actor->f08 = 3;
        actor->vel_x = 0x1E0;
        actor->anim_id = 0;
        actor->f385 = 0x78;
        actor->f384 = 0;
    }
    actor->f15E = 0x4210;
    actor->accel_y = 0x30;
    Actor_anim_select_yaw_pose((u8 *)actor, (u8)actor->anim_id, 0); /* (u8) kept: fAC is s8, the plain form loads it with lb where the original has lbu (1 differing line) */
    hit->damage = 0;
    Stg_actor_variant_step(actor);
}

extern u32 St13_actor_variant_state_handlers[];
void Stg_actor_ground_follow(StgRec *arg0);
s32 Bearing_turn_quadrant(StgPos *pos, u8 *sub, s16 angle, s32 flag);

/* The small groups the handler keeps registers on (PS1-layout, offsets from the record start in the comments). */
typedef struct {
    s32 collision_result;         /* 0xC4 */
    u16 near_attributes;         /* 0xC8 */
    u8 action_flags;          /* 0xCA (StgRec fCA) */
    u8 chase_timer;          /* 0xCB */
} St13GrpC4;
PS1_LAYOUT(St13GrpC4, 8);

typedef struct {
    s16 damage_accum;         /* 0x1D8 (StgRec f1D8) */
    s16 frame_random;         /* 0x1DA */
    u8 hit_count;          /* 0x1DC */
    u8 hit_window;          /* 0x1DD */
    u8 pad6[0x2];
} St13Grp1D8;
PS1_LAYOUT(St13Grp1D8, 8);

/* The three 5-bit colour channels at 0x64..0x66 of the record as the tint handlers read them, unsigned (lbu; PS1-layout: StgRec's f64 and the low
 * byte of f66; StgBytes64 is the signed view of the same bytes, StgVariantRec's colour_r..colour_b the whole-record one). The handlers pack them
 * into f15E (r | g << 5 | b << 10) and keep the address in a register. Readers (each field): Stg_actor_patrol_step, Stg_state_tint_step,
 * Stg_actor_knockback_step, Stg_actor_reaction_step; Stg_actor_variant_wait_player_near clears them. */
typedef struct {
    u8 r;           /* 0x00 (0x64) */
    u8 g;           /* 0x01 (0x65) */
    u8 b;           /* 0x02 (0x66) */
} St13Colour64;
PS1_LAYOUT(St13Colour64, 3);

/* Per-frame update of a st13 enemy: takes the damage word at 0x350 off the life (hit reactions by mode f09), picks the mode from the distance to the player
 * when it is not hit, runs the mode handler from St13_actor_variant_state_handlers, then plays the hit sounds, starts the 0x348 effect (and, with bit 2 of fCA, the two at the matrices
 * 0x228 and 0x268). The groups at 0xC4, 0x1D8 and 0x348 are reached through pointers the compiler keeps in registers; where the asm uses the record register
 * instead, the code names the record's field.
 * Slot 1 of the actor variant's state table (St13_actor_variant_handlers), after Stg_actor_variant_init: the per-frame step. */
/* PS1EXACT(D22/D17/P4/P5): Raw words at +0x350 and +0x08 accompany matrix views, position copies and a cast counter read. */
void Stg_actor_variant_step(StgRec *actor) {
    s16 local_off[4];
    VECTOR world_off;
    u8 *tail = (u8 *)actor + 0x348; /* PS1-layout */
    St13GrpC4 *flags = (St13GrpC4 *)((u8 *)actor + 0xC4); /* PS1-layout */
    u8 *cnt = (u8 *)actor + 0x1D8; /* PS1-layout */
    StgBytes64 *bytes64 = (StgBytes64 *)((u8 *)actor + 0x64); /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)Player_work;
    u32 dmg;
    s32 r;
    u8 st; /* narrow: widening it to s32 or u32 changes 16 lines and shrinks the function from 2324 to 2316 bytes (formlint) */

    actor->fCA &= 0xF7;
    if (Chase_step_toward_player((u8 *)actor + 0x368 /* PS1-layout */, (u8 *)actor) != 0) {
        actor->fCA |= 8;
    }
    if (actor->f1DD != 0) {
        actor->f1DD--;
    }
    if ((u16)actor->f1D8 != 0) {
        actor->f1D8--;
    }
    dmg = PS1_GET_HALF_PAIR_WORD(actor->f350, actor->f352) & PSX_TAG_ADDR_MASK; /* the damage word over f350 and f352 */
    if (dmg != 0) {
        if (actor->f09 == 1) {
            actor->f1DC++;
        }
        actor->fB2 = actor->f6E;
        actor->f6E -= dmg;
        actor->f1D8 += dmg;
        if (actor->f6E <= 0) {
            actor->f09 = 7;
            actor->fCA &= 0xFD;
        } else {
            actor->f15E = 0x7FFF;
            if ((!(actor->fCA & 0x10) && (u16)actor->f1D8 >= PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[9] /* PS1-layout: descriptor byte +9 */) || (PS1_GET_HALF_PAIR_WORD(actor->f350, actor->f352) & 0x20000000)) {
                if (actor->f09 != 5) {
                    Sound_queue_command_at(0xA2, &actor->pos);
                    flags->action_flags = (flags->action_flags | 0x10) & 0xDF;
                    *(u16 *)cnt = 0;
                    cnt[4] = 0; /* PS1-layout */
                    cnt[5] = 0x1E; /* PS1-layout */
                    actor->f09 = 6;
                    r = Bearing_turn_quadrant(&actor->pos, tail + 0x10, actor->f56, 0); /* PS1-layout */
                    actor->vel_x = 0xC0;
                    actor->vel_y = -0xC0;
                    flags->action_flags &= 0xFD;
                    actor->f56 = (r + 0x800) & 0xFFF;
                    if (!(r & 0xFFFF0000)) {
                        actor->state = 0;
                        actor->anim_id = 8;
                        Actor_anim_select_yaw_pose((u8 *)actor, 8, 0);
                    } else {
                        actor->state = 1;
                        actor->anim_id = 0xA;
                        Actor_anim_select_yaw_pose((u8 *)actor, 0xA, 0);
                    }
                }
            } else {
                Sound_queue_command_at(0xA0, &actor->pos);
                if (actor->f1DD != 0) {
                    if (actor->f1DC == 2 && actor->f09 != 5) {
                        actor->f09 = 5;
                        actor->state = 0;
                        actor->anim_id = 6;
                        Actor_anim_select_yaw_pose((u8 *)actor, 6, 0);
                        actor->fCA |= 0x40;
                    }
                } else {
                    actor->f1DD = 0x1E;
                    actor->f1DC = 0;
                    if (Bearing_in_opposed_windows_vec((VECTOR *)&((StgMove *)actor)->fix, actor->f56, 0x400, (VECTOR *)&pl->fix, pl->rot.y, 0x400) == 0 && actor->f09 != 8) {
                        actor->f09 = 6;
                        actor->state = 4;
                        Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&pl->pos, actor->f56, actor->f382);
                        actor->anim_id = 0xD;
                        Actor_anim_select_yaw_pose((u8 *)actor, 0xD, 0);
                    }
                }
            }
        }
    } else {
        st = actor->f09;
        if (!(st >= 2 && st < 4) && !(st >= 4 && st < 6) && !(actor->fCA & 0x10) && st != 8) { /* Matching form: a u8 copy of f09 with range tests ((u32)(st - 2) < 2 adds a mask) */
            s8 cd = actor->f386; /* matching form: a signed byte copy, an s32 local changes 34 listing lines and shrinks the function from 2324 to 2320 bytes */
            if (cd != 0) {
                actor->f386 = cd - 1;
            }
            if (actor->fCA & 8) {
                if (actor->f09 != 1) {
                    if (Bearing_in_opposed_windows_vec((VECTOR *)&((StgMove *)actor)->fix, actor->f56, 0x400, (VECTOR *)&pl->fix, pl->rot.y, 0x400) != 0) {
                        u32 d = actor->f80;
                        if (d > 0x80000) {
                            actor->f09 = 1;
                            actor->state = 0;
                        } else {
                            if (d <= 0x1E847 && actor->f386 == 0) {
                                if (actor->f03 != 2) {
                                    actor->f09 = 3;
                                    actor->state = 0;
                                } else {
                                    actor->f09 = 3;
                                    actor->state = 5;
                                    bytes64->blue = 0;
                                    bytes64->green = 0;
                                    bytes64->red = 0;
                                }
                                ((StgTail348 *)tail)->u38.h.f382 = 0x80;
                            } else {
                                actor->f09 = 0;
                                actor->state = 6;
                                if (!(flags->action_flags & 0x80)) {
                                    flags->chase_timer = 0;
                                    flags->action_flags |= 0x80;
                                }
                                ((StgTail348 *)tail)->u38.h.f382 = 0x10;
                                if (actor->f03 != 2 && !(flags->action_flags & 1)) {
                                    actor->f09 = 4;
                                    actor->anim_id = 5;
                                    flags->action_flags = (flags->action_flags | 3) & 0x7F;
                                    Actor_anim_select_yaw_pose((u8 *)actor, (u8)actor->anim_id, 0); /* fAC read back after its store, as the original does: caching it in a local changes 21 lines and shrinks the function from 2324 to 2320 bytes (formlint) */
                                }
                            }
                        }
                    } else {
                        actor->f09 = 0;
                        actor->state = 6;
                        if (!(actor->fCA & 0x80)) {
                            actor->fCB = 0;
                            actor->fCA |= 0x80;
                        }
                        actor->f382 = 0x10;
                        if ((u32)actor->f80 <= 0x1E847) {
                            if (actor->f386 == 0) {
                                if (actor->f03 != 2) {
                                    actor->f09 = 3;
                                    actor->state = 0;
                                } else {
                                    actor->f09 = 3;
                                    actor->state = 5;
                                    bytes64->blue = 0;
                                    bytes64->green = 0;
                                    bytes64->red = 0;
                                }
                                flags->action_flags &= 0x7F;
                                ((StgTail348 *)tail)->u38.h.f382 = 0x80;
                            }
                        }
                    }
                }
                if ((PS1_GET_BYTE_QUAD_WORD(actor->f08, actor->f09, actor->state, actor->f0B) & 0xFFFF00) == 0x60000 && (u8)actor->anim_id != 1) {
                    actor->anim_id = 1;
                    Actor_anim_select_yaw_pose((u8 *)actor, 1, 0);
                }
            } else if (actor->f09 == 0) {
                if (actor->state == 6) {
                    actor->vel_x = 0x50;
                    actor->state = 0;
                    actor->f0F = 0;
                    actor->f385 = 0x78;
                    actor->f384 = 0;
                    actor->fCA &= 0x7E;
                }
            }
        }
    }
    PS1_FN(StgFn, St13_actor_variant_state_handlers[actor->f09])(actor);
    if (*(u8 *)&actor->fA6 & 4) {
        Sound_queue_command_at(0x159, &actor->pos);
    } else if (*(u8 *)&actor->fA6 & 8) {
        Sound_queue_command_at(0x15A, &actor->pos);
    }
    st = actor->f09; /* Matching form: u8 copy and range test, as above */
    if (!(st >= 5 && st < 7) && st != 7) {
        Stg_actor_ground_follow(actor);
    }
    if (actor->f03 == 2) {
        if (((s16)actor->f15E & 0x8000) && bytes64->blue == 0) {
            actor->f00 &= 0xFD;
        }
        if (!(actor->f00 & 2)) { /* Matching form: the copy and the call are written in each arm (the arms differ in the last argument only) */
            *(StgPos *)tail = *(StgPos *)&actor->f180[0]; /* PS1-layout */
            Nearobj_append_single(tail, 0x50, 0, 0x8000, actor->f01, tail + 8 /* PS1-layout */, (s8)actor->f73 | 0x04080000, 0x800000, 0x80); /* PS1-layout */
        } else {
            *(StgPos *)tail = *(StgPos *)&actor->f180[0]; /* PS1-layout */
            Nearobj_append_single(tail, 0x50, 0, 0x8000, actor->f01, tail + 8 /* PS1-layout */, (s8)actor->f73 | 0x04080000, 0x800000, 0); /* PS1-layout */
        }
    } else {
        *(StgPos *)tail = *(StgPos *)&actor->f180[0]; /* PS1-layout */
        Nearobj_append_single(tail, 0x50, 0, 0x8000, actor->f01, tail + 8 /* PS1-layout */, (s8)actor->f73 | 0x04080000, 0x800000, 0); /* PS1-layout */
    }
    if (flags->action_flags & 2) {
        local_off[0] = 0;
        local_off[1] = 0x4D0;
        local_off[2] = -0x20;
        ApplyMatrix((MATRIX *)((u8 *)actor + 0x228) /* PS1-layout */, (SVECTOR *)local_off, &world_off);
        ((StgPos *)tail)->x = actor->f180[2].vx + world_off.vx;
        ((StgPos *)tail)->y = actor->f180[2].vy + world_off.vy;
        ((StgPos *)tail)->z = actor->f180[2].vz + world_off.vz;
        Nearobj_append_single(tail, 0x28, 0, 0x8000, actor->f01, tail + 0x18 /* PS1-layout */, flags->near_attributes | 0x05080000, 0, 0x80); /* PS1-layout */
        ApplyMatrix((MATRIX *)((u8 *)actor + 0x268) /* PS1-layout */, (SVECTOR *)local_off, &world_off);
        ((StgPos *)tail)->x = actor->f180[4].vx + world_off.vx;
        ((StgPos *)tail)->y = actor->f180[4].vy + world_off.vy;
        ((StgPos *)tail)->z = actor->f180[4].vz + world_off.vz;
        Nearobj_append_single(tail, 0x28, 0, 0x8000, actor->f01, tail + 0x18 /* PS1-layout */, flags->near_attributes | 0x05080000, 0, 0x80); /* PS1-layout */
    }
    if (actor->f03 != 2 && (actor->f00 & 2)) {
        Shadow_queue_actor((u8 *)actor, 0xA0, 0x200, 0);
    }
}

/* State 2 of the actor variant's table (slot 0 Stg_actor_variant_init): the release.
 * Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void Stg_actor_variant_release(StgRec *rec) {
    Pool_defer_class20_free((u8 *)rec);
}


/* When f80 (u32) is <= 0x80000 or the halfword at Game_stage is 0x21D: f08 = 1, f09 = 5, state =
 * 0, fAC = 6, Actor_anim_select_yaw_pose(r, 6, 0), fCA |= 0x40; otherwise Actor_anim_tick_b(r). Then, in either
 * case, when f03 == 2: the halfword at f15E = -0x8000 and the bytes at +0x64..+0x66 = 0. */
void Stg_actor_variant_wait_player_near(StgRec *rec) {
    St13Colour64 *b64;

    void Actor_anim_select_yaw_pose(u8 *rec, s32 anim_id, s32 entry_idx);

    b64 = (St13Colour64 *)((u8 *)rec + 0x64); /* PS1-layout */
    if (((u32)rec->f80 <= 0x80000U) || (PS1_GET_BYTE_PAIR_HALF(Game_stage[0], D_800C1B61[0]) /* one lhu over the stage and the area */ == STAGE_AREA(STAGE_SUB_CITY, 2))) {
        rec->f08 = 1;
        rec->f09 = 5;
        rec->state = 0;
        rec->anim_id = 6;
        Actor_anim_select_yaw_pose((u8 *)rec, 6, 0);
        rec->fCA |= 0x40;
    } else {
        Actor_anim_tick_b(rec);
    }
    if (rec->f03 == 2) {
        *(s16 *)&rec->f15E = -0x8000;
        b64->b = 0;
        b64->g = 0;
        b64->r = 0;
    }
}

extern u32 St13_patrol_states[];

/* Colour-fade step of a stage object: runs the state handler St13_patrol_states[state]; while f03 is 2 it packs the three 5-bit colour
 * channels kept in the bytes at +0x64..+0x66 into the colour halfword f15E (red | green << 5 | blue << 10), lowers the first
 * two channels by 4 each frame and, once the first drops below zero, zeroes both and sets bit 0x8000 of f15E; with that bit
 * set the third channel counts down by one to zero. The object's kind is not shown by the code. */
void Stg_actor_patrol_step(StgRec *obj) {
    St13Colour64 *chan = (St13Colour64 *)((u8 *)obj + 0x64); /* PS1-layout: the three colour bytes at 0x64..0x66 */
    s32 red, green, blue;

    PS1_FN(StgFn, St13_patrol_states[obj->state])(obj);
    if (obj->f03 == 2) {
        red = chan->r & 0x1F;
        green = chan->g & 0x1F;
        blue = chan->b & 0x1F;
        obj->f15E = red | ((u32)green << 5) | ((u32)blue << 10);
        chan->r -= 4;
        chan->g -= 4;
        if ((s8)chan->r < 0) {
            chan->r = 0;
            chan->g = 0;
            obj->f15E |= 0x8000;
        }
        if ((s16)obj->f15E & 0x8000) {
            chan->b--;
            if ((s8)chan->b < 0) {
                chan->b = 0;
            }
        }
    }
}

void Stg_actor_patrol_turn_back(StgRec *arg0);

/* When any of mask 0xF00 of fC4 is set: f380 = (f56 + 0x800) & 0xFFF, state = 5, fAC = 0xE if f56
 * > f380 else 0xD, Actor_anim_select_yaw_pose(r, fAC, 0), Stg_actor_patrol_turn_back(r) and return. Otherwise
 * Actor_move_by_heading(r, f44, 0, 0); then a nonzero f385 is decremented, and at 0 with fA6 == 1 and
 * (mask 0x01 of f1DA set or the byte at +0x384, bumped first when f0F is 0, equals 1) it sets
 * state = 3, f0D = -0x80, f0E = 0, f0F = 3, copies pos to the StgPos at +0x378, f385 = 0xA, byte
 * +0x384 = 0, f380 = f56. If that byte is not 1 it sets f385 = 0x78 and f0F = 0 instead. */
void Stg_actor_patrol_walk(StgRec *rec) {
    s8 timer;
    s32 grp;

    if (rec->fC4 & 0xF00) {
        rec->f380 = (rec->f56 + 0x800) & 0xFFF;
        rec->state = 5;
        if (rec->f56 > rec->f380) { /* operand order kept for the match */
            rec->anim_id = 0xE;
        } else {
            rec->anim_id = 0xD;
        }
        Actor_anim_select_yaw_pose((u8 *)rec, (u8)rec->anim_id, 0);
        Stg_actor_patrol_turn_back((StgRec *)rec);
        return;
    }
    Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
    timer = rec->f385;
    if (timer == 0) {
        grp = rec->fA6;
        if (grp == 1) {
            if (!(rec->f1DA & 1)) {
                if (*(s8 *)&rec->f0F == 0) {
                    rec->f384 += 1;
                }
                if (rec->f384 != grp) {
                    rec->f385 = 0x78;
                    rec->f0F = 0;
                    return;
                }
            }
            rec->state = 3;
            rec->f0D = -0x80;
            rec->f0E = 0;
            rec->f0F = 3;
            *(StgPos *)((u8 *)rec + 0x378) = rec->pos; /* PS1-layout */
            rec->f385 = 0xA;
            rec->f384 = 0;
            rec->f380 = rec->f56;
        }
    } else {
        rec->f385 = timer - 1;
    }
}

/* If (s8)f0E is 0: when f56 == (f380 - 0x400) & 0xFFF go to the arrival step, else f56 -= 0x40.
 * Otherwise, when f56 == (f380 + 0x400) & 0xFFF go to the arrival step, else f56 += 0x40. The
 * arrival step sets state = 2 and f385 = 5 and leaves f56 alone. All paths end with f56 &= 0xFFF. */
void Stg_actor_reaction_turn_quarter(StgRec *h) {
    u8 *raw = (u8 *)h;
    StgRec *r;
    s16 next; /* s16 kept: an s32 gives 17 differing lines, 136 -> 116 B (formlint) */

    r = (StgRec *)raw;
    if ((s8) r->f0E == 0) {
        if (r->f56 == ((r->f380 - 0x400) & 0xFFF)) { /* r->f380 read twice: one cached local gives 5 differing lines (formlint) */
            goto arrived;
        }
        next = r->f56 - 0x40;
        goto store;
    }
    if (r->f56 != ((r->f380 + 0x400) & 0xFFF)) {
        goto store_up;
    }
arrived:
    r->state = 2;
    r->f385 = 5;
    goto masked;
store_up:
    next = r->f56 + 0x40;
store:
    r->f56 = next;
masked:
    r->f56 = (u16) r->f56 & 0xFFF;
}

/* Decrements the byte f385; when the result's low byte is 0: f44 = 0x50, f385 = 0x78, state = 0,
 * fAC = 1, mask 0x01 cleared in fCA, Actor_anim_select_yaw_pose(r, 1, 0). */
void Stg_actor_patrol_resume_walk(StgRec *rec) {
    s32 timer;

    timer = *(u8 *)&rec->f385 - 1;
    *(u8 *)&rec->f385 = timer;
    /* low-byte zero test kept: a direct byte test emits andi 0xFF instead of the original sll 24, and a full-width test would lose the wraparound */
    if (((u32)timer << 0x18) == 0) {
        rec->vel_x = 0x50;
        *(u8 *)&rec->f385 = 0x78;
        rec->state = 0;
        rec->anim_id = 1;
        rec->fCA = rec->fCA & 0xFE;
        Actor_anim_select_yaw_pose((u8 *)rec, 1, 0);
    }
}

/* State 3 of the foe's patrol table (slot 3 of St13_patrol_states).
 * Sets state = 1 and f385 = 0xA; when mask 0x01 of f1DA is set f0E = 0 and fAC = 0xD, else f0E = 1
 * and fAC = 0xE; then calls Actor_anim_select_yaw_pose(r, fAC, 0). */
void Stg_actor_patrol_look_start(StgRec *rec) {
    rec->state = 1;
    rec->f385 = 0xA;
    if ((u16)rec->f1DA & 1) {
        rec->f0E = 0;
        rec->anim_id = 0xD;
    } else {
        rec->f0E = 1;
        rec->anim_id = 0xE;
    }
    Actor_anim_select_yaw_pose((u8 *)rec, (u8)rec->anim_id, 0);
}

/* Slot 4 of the patrol actor's state table St13_patrol_states (after Stg_actor_patrol_look_start, which sets f385 = 0xA):
 * When f385 is 0 sets state = 1; otherwise decrements f385. */
void Stg_actor_patrol_wait_timer(StgRec *rec) {
    if (rec->f385 == 0) {
        rec->state = 1;
        return;
    }
    rec->f385--;
}

/* Steps f56 by 0x80 toward f380 (+0x80 when f380 >= f56, else -0x80) unless they are equal; when
 * equal, f44 = 0x50, state = 0, f0F = 0, byte +0x384 = 0, fAC = 1, mask 0x01 cleared in fCA,
 * Actor_anim_select_yaw_pose(r, 1, 0). Always ends with f56 &= 0xFFF. */
void Stg_actor_patrol_turn_back(StgRec *h) {
    u8 *p = (u8 *)h;
    StgRec *r = (StgRec *)p;
    /* kept s16: widening changes the code (the function shrinks by 8 bytes) */
    s16 heading = r->f56;
    s32 target = r->f380;

    if (heading == target) {
        r->vel_x = 0x50;
        r->state = 0;
        r->f0F = 0;
        r->f384 = 0;
        r->anim_id = 1;
        r->fCA = r->fCA & 0xFE;
        Actor_anim_select_yaw_pose(p, 1, 0);
    } else {
        if (target >= heading) { /* the store sits in each arm: a shared temporary takes another register */
            r->f56 = heading + 0x80;
        } else {
            r->f56 = heading - 0x80;
        }
    }
    r->f56 = (u16)r->f56 & 0xFFF;
}

/* Turns f56 toward the player position Player_work_pos (Bearing_step_yaw, rate f382) and moves by f44 (Actor_move_by_heading). With f03 2, f09 0 and
 * state 6 it does so only while the counter fCB is below 0xB4, counting it; at the limit it clears it and the state, sets f09 = 1 and
 * clears mask 0x80 of fCA. The same function as st0e and st14 Stg_chase_player_timed (268 B). The split cut its last 60 B off as
 * func_8010D9F8 (the PS1_ENTRY_ALIAS line below). */
/* FAKEMATCH(ps1-split, D7, edited body): the mode test reads f08..f0B as one word through PS1_GET_BYTE_QUAD_WORD (a cast word read over byte fields, refused 2026-11-03; R1, user 2026-11-19); the tail pointer is formed at the top and read after the calls on the last path (D7, refused 2026-11-02); functest st13_Stg_chase_player_timed */
void Stg_chase_player_timed(StgRec *rec) {
    StgTail348 *tail = (StgTail348 *)((u8 *)rec + 0x348); /* PS1-layout: D7 R1, the asm forms this address at the top (addiu a1,s0,0x348)
                                                           * and reads f382 through it (lh a3,0x3A(a1)) on the last path, with no call between */

    if (rec->f03 == 2 && (PS1_GET_BYTE_QUAD_WORD(rec->f08, rec->f09, rec->state, rec->f0B) & 0xFFFF00) == 0x60000) {
        if (rec->fCB < 0xB4U) {
            rec->f56 = (rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, PLAYER_POS_SVECTOR(), rec->f56, rec->f382)) & 0xFFF;
            Actor_move_by_heading((u8 *)rec, (s32)rec->vel_x, 0, 0);
            rec->fCB++;
            return;
        }
        rec->fCB = 0;
        rec->f09 = 1;
        rec->state = 0;
        rec->fCA &= 0x7F;
        return;
    }
    rec->f56 = (rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, PLAYER_POS_SVECTOR(), rec->f56, tail->u38.h.f382)) & 0xFFF;
    Actor_move_by_heading((u8 *)rec, (s32)rec->vel_x, 0, 0);
}

/* Not a function: the PS1 symbol is the last 60 B of Stg_chase_player_timed above (its tail, which runs on that function's s0/s1
 * and pops its frame), so it is a second entry into that C, not code of its own ([M42], docs/dualentry-survey.md DE2). Its only
 * callers are the 16 calls func_8010D9F8(0, k, 1, &p) in St13_call_stale_tail_at_square_offsets (this file), a stale copy of st0e
 * code meant for st0e's spark ring at the same address. 1.0 is the unchanged game, so the PC build stops there with the
 * missing-function report (include/entryalias.h STOP, pc_hook_stale_tail_entry). */
PS1_ENTRY_ALIAS(func_8010D9F8, Stg_chase_player_timed, 208, 60, STOP);

extern u32 St13_approach_states[];

/* An object-loop step: runs the record's per-state handler St13_approach_states[state], then, for a record with f03 == 2, steps its tint: while the countdown f387 is
 * zero it packs the three 5-bit channels in the bytes +0x64, +0x65, +0x66 into the halfword f15E with the top bit set, raises the +0x66 channel by one and,
 * once that reaches 0x10, clears the top bit, pins it at 0x10 and raises the other two by four (until the +0x64 one is 0x10); while f387 is non-zero it
 * counts it down and resets the tint to the bare top bit with the three channels cleared. What f15E colours is not read. */
void Stg_state_tint_step(StgRec *obj) {
    St13Colour64 *ramp;
    s8 hold; /* s32: 10 differing lines, 272 -> 268 B */
    s32 tint;
    u8 n; /* u32 or s32: 17 differing lines */

    PS1_FN(StgFn, St13_approach_states[obj->state])(obj);
    /* PS1-layout: ramp is the three colour bytes at +0x64, +0x65, +0x66 of the record */
    ramp = (St13Colour64 *)((u8 *)obj + 0x64);
    if (obj->f03 == 2) {
        hold = *(s8 *)&obj->f387;
        if (hold == 0) {
            /* the three 5-bit channels are read into narrow locals first (the original loads all three bytes before the masks);
             * as u32/s32: b0 12, b1 13, b2 4 differing lines; with the masks inline instead of locals: 13 to 16 lines. */
            u8 b0 = ramp->r & 0x1F;
            u8 b1 = ramp->g & 0x1F;
            u8 b2 = ramp->b & 0x1F; /* u8: see above */
            obj->f15E = (b0 | (b1 << 5)) | ((u32)b2 << 10);
            /* the +0x66 channel (b) steps up */
            n = ramp->b + 1;
            ramp->b = n;
            tint = obj->f15E | (-0x8000);
            obj->f15E = tint;
            /* the ramp bytes again */
            if ((s8)ramp->b >= 0x10) {
                obj->f15E = tint & 0x7FFF;
                ramp->b = 0x10;
                /* channels +0x64, +0x65 (r, g) */
                if ((s8)ramp->r != 0x10) {
                    ramp->r = ramp->r + 4;
                    ramp->g = ramp->g + 4;
                }
            }
        } else {
            obj->f387 = hold - 1;
            *(s16 *)&obj->f15E = -0x8000;
            /* the three channels cleared */
            ramp->b = 0;
            ramp->g = 0;
            ramp->r = 0;
        }
    }
}

/* State 0 of the foe's approach table (slot 0 of St13_approach_states).
 * Sets fAC = 0, calls Actor_anim_select_yaw_pose(r, 0, 0), then f385 = 0xA, f1DE = 0x5A, state = 1, f387 = 1. */
void Stg_actor_approach_start(StgRec *rec) {
    rec->anim_id = 0;
    Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
    rec->f385 = 0xA;
    rec->f1DE = 0x5A;
    rec->state = 1;
    rec->f387 = 1;
}

/* Sets f387 = 1. When f385 is nonzero: decrements it, adds Bearing_step_yaw(pos, player pos, f56,
 * 0x80) to f56 (& 0xFFF) and returns. Otherwise: fAC = 2, Actor_anim_select_yaw_pose(r, 2, 0); when f03 == 2
 * f387 = 7 and the bytes at +0x64..+0x66 = 0; then f44 = 0x1E0, state = 2, f382 = 0x10. */
void Stg_actor_approach_aim(StgRec *rec) {
    s8 t;

    rec->f387 = 1;
    t = rec->f385;
    if (t != 0) {
        rec->f385 = --t;
        rec->f56 = (rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, rec->f56, 0x80)) & 0xFFF;
        return;
    }
    rec->anim_id = 2;
    Actor_anim_select_yaw_pose((u8 *)rec, 2, 0);
    if (rec->f03 == 2) {
        rec->f387 = 7;
        ((StgVariantRec *)rec)->colour_r = 0; /* the u8 colour bytes at 0x64..0x66 (kind type, form 2) */
        ((StgVariantRec *)rec)->colour_g = 0;
        ((StgVariantRec *)rec)->colour_b = 0;
    }
    rec->vel_x = 0x1E0;
    rec->state = 2;
    rec->f382 = 0x10;
}

void Stg_chase_player_timed(StgRec *);
void Stg_actor_approach_give_up(StgRec *);
void Stg_actor_update_fade(StgRec *);
extern u8 Player_work_fix[]; /* Player_work + 0x1C (PL_WORK fix), a symbol of its own in the original */

/* Approach step of a stage enemy (rec): when the player leaves its bearing windows (Bearing_in_opposed_windows_vec) or the timer f1DE runs
 * out, it goes back to state 0 with animation 6 (f03 2, timer out) or to state 3 through Stg_actor_approach_give_up. Otherwise it counts
 * f1DE down; within range (f80 <= 0x1387F) it starts animation 4 with sound 0x15B, copies byte 0xC of its D_80098844
 * descriptor to +0xC8 and calls Stg_actor_update_fade, else Stg_chase_player_timed. */
void Stg_actor_approach_chase(StgRec *rec) {
    /* f1DE is read again below, not cached in a local: the local form differs in 26 lines */
    if ((Bearing_in_opposed_windows_vec((VECTOR *)((u8 *)rec + 0x1C /* PS1-layout */), rec->f56, 0x400, (VECTOR *)Player_work_fix, D_800B5206[0], 0x400) == 0) || (rec->f1DE == 0)) {
        if ((rec->f03 == 2) && (rec->f1DE == 0)) {
            rec->f09 = 5;
            rec->state = 0;
            rec->anim_id = 6;
            Actor_anim_select_yaw_pose((u8 *)rec, 6, 0);
            rec->fCA |= 0x40;
            return;
        }
        rec->state = 3;
        rec->f385 = 0x14;
        rec->fCB = 0;
        rec->fCA |= 0x80;
        Stg_actor_approach_give_up(rec);
        return;
    }
    rec->f1DE--;
    if ((u32)rec->f80 <= 0x1387F) {
        rec->anim_id = 4;
        rec->f09 = 2;
        rec->fCA |= 2;
        Actor_anim_select_yaw_pose((u8 *)rec, (u8)rec->anim_id, 0);
        Sound_queue_command_at(0x15B, &rec->pos);
        *(s16 *)((u8 *)rec + 0xC8) = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[0xC]; /* PS1-layout */
        Stg_actor_update_fade(rec);
        return;
    }
    Stg_chase_player_timed(rec);
}

/* When any of mask 0xF00 of fC4 is set: f44 = 0x50, state = 5, f09 = 0, f380 = (f56 + 0x800) &
 * 0xFFF, fAC = 0xE if f380 < f56 else 0xD, Actor_anim_select_yaw_pose(r, fAC, 0), Stg_actor_patrol_turn_back(r) and return.
 * Otherwise a nonzero f385 gets Actor_move_by_heading(r, f44, 0, 0) and a decrement; with f385 at 0 and
 * fA6 != 1 it only calls Actor_move_by_heading; with fA6 == 1 it sets f09 = 0 and f44 = 0x50. */
void Stg_actor_approach_give_up(StgRec *rec) {
    if (rec->fC4 & 0xF00) {
        rec->vel_x = 0x50;
        rec->state = 5;
        rec->f09 = 0;
        rec->f380 = (rec->f56 + 0x800) & 0xFFF; /* f56 is read again below, not cached in a local: the local form is 244 -> 248 B, 11 differing lines */
        if (rec->f380 < rec->f56) {
            rec->anim_id = 0xE;
        } else {
            rec->anim_id = 0xD;
        }
        Actor_anim_select_yaw_pose((u8 *)rec, (u8)rec->anim_id, 0);
        Stg_actor_patrol_turn_back((void *)rec); /* void *: the copies in other overlays declare this callee with a StgRec * or a u8 * parameter */
        return;
    }
    if (rec->f385 != 0) {
        Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
        rec->f385 = rec->f385 - 1;
        return;
    }
    if (rec->fA6 != 1) {
        Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
        return;
    }
    rec->f09 = 0;
    rec->vel_x = 0x50;
}

/* Decrements f385 when it is nonzero; otherwise sets f09 = 0 and f44 = 0x50. */
void Stg_actor_approach_return_after_wait(StgRec *rec) {
    if (rec->f385 != 0) {
        rec->f385--;
        return;
    }
    rec->f09 = 0;
    rec->vel_x = 0x50;
}

/* Per-frame update: runs Stg_chase_player_timed while fA6 == 0 (f382 = 0x20). In f03 state 2
 * it packs the bytes +0x64..+0x66 into the 5:5:5 colour f15E and steps the
 * fade (bit 15 set until +0x66 reaches 0x10). On fA7 == -1, state 2 sets
 * f09 = 8 and state 0; others reset f09/f44, +0x382/+0x386 and fCA/fCB. */
void Stg_actor_update_fade(StgRec *rec) {
    StgBytes64 *fade = (StgBytes64 *)((u8 *)rec + 0x64); /* PS1-layout */
    u8 *group = (u8 *)rec + 0x348; /* PS1-layout */
    St13GrpC4 *flags = (St13GrpC4 *)((u8 *)rec + 0xC4); /* PS1-layout: the group at 0xC4 (fCA is its f6, fCB its f7) */
    u32 tint;

    if (rec->fA6 == 0) {
        rec->f382 = 0x20;
        Stg_chase_player_timed(rec);
    }
    if (rec->f03 == 2) { /* f03 reread below, not cached: a local is 5 differing lines (formlint) */
        rec->f15E = (fade->red & 0x1F) | ((fade->green & 0x1F) << 5) | ((fade->blue & 0x1F) << 10); /* f0 reread below, not cached: a local is 35 differing lines, 340 -> 348 B (formlint) */
        fade->blue++;
        tint = rec->f15E | (-0x8000);
        rec->f15E = tint;
        if (fade->blue >= 0x10) {
            rec->f15E = tint & 0x7FFF;
            fade->blue = 0x10;
            if (fade->red != 0x10) {
                fade->red += 4;
                fade->green += 4;
            }
        }
    }
    if (rec->fA7 == -1) {
        if (rec->f03 != 2) {
            flags->action_flags &= 0xFD;
            rec->vel_x = 0x50;
            rec->f09 = 0;
            *(s16 *)(group + 0x3A) = 0x10; /* PS1-layout */
            group[0x3E] = 0x3C; /* PS1-layout */
            flags->action_flags |= 0x80;
            flags->chase_timer = 0;
        } else {
            rec->f09 = 8;
            rec->state = 0;
        }
    }
}

extern u32 St13_close_range_states[];

/* Runs the state handler of a stage record: calls the function that the table St13_close_range_states holds at the record's state byte state (offset 0x0A), with the record as its argument. */
/* Calls this record's state-indexed table entry with the record. */
void Stg_dispatch_state_b(StgRec *obj) {
    PS1_FN(StgFn, St13_close_range_states[obj->state])(obj);
}

/* State 0 of the foe's close-range mode (slot 0 of St13_close_range_states).
 * Adds step = Bearing_step_yaw(pos, player pos, f56, f382) to f56 (& 0xFFF); when the low halfword of
 * step is 0: fAC = 3, mask 0x02 set in fCA, Actor_anim_select_yaw_pose(r, fAC, 0), state = 1, and the halfword
 * at +0xC8 = byte 0xB of the record D_80098844[f02] points to. */
void Stg_actor_close_face_player(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    s32 step;
    s32 model;

    step = Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, rec->f382);
    rec->f56 = (rec->f56 + step) & 0xFFF;
    if ((s16)step == 0) {
        rec->anim_id = 3;
        rec->fCA = rec->fCA | 2;
        Actor_anim_select_yaw_pose((u8 *)rec, (u8)rec->anim_id /* unsigned reload (lbu) of the s8 field, kept for the match */, 0);
        /* the descriptor byte is read before the state store, kept for the match */
        model = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[0xB]; /* PS1-layout: model byte at descriptor +0xB */
        rec->state = 1;
        *(s16 *)((u8 *)rec + 0xC8) = model; /* PS1-layout */
    }
}

/* State 1 of the foe's close-range mode: when the animation event fA6 is 2, state = 2 (the ramp-up).
 * The Stg_actor_close_wait_event family: six copies in st09, st0e, st13, st14 and st1d (two foes) (tools/families.py --extent). */
void Stg_actor_close_wait_event(StgRec *rec) {
    if (rec->fA6 == 2) {
        rec->state = 2;
    }
}

/* State 2 of the foe's close-range mode: f395 += 8 each frame; when the animation event fA6 is 1, state = 3 (the ramp-down).
 * The Stg_actor_close_ramp_up family: six copies in st09, st0e, st13, st14 and st1d (two foes) (tools/families.py --extent). */
void Stg_actor_close_ramp_up(StgRec *rec) {
    rec->f395 += 8;
    if (rec->fA6 == 1) {
        rec->state = 3;
    }
}

/* State 3 of the foe's close-range mode: f395 -= 8 each frame; once f395 is below 0x21, state = 4 (Stg_actor_close_end) and fCA mask 2 cleared.
 * The Stg_actor_close_ramp_down family: six copies in st09, st0e, st13, st14 and st1d (two foes) (tools/families.py --extent). */
void Stg_actor_close_ramp_down(StgRec *rec) {
    rec->f395 -= 8;
    if (rec->f395 < 0x21) {
        rec->state = 4;
        rec->fCA &= 0xFD;
    }
}

/* Only when fA7 == -1: byte +0x386 = 0x3C; f03 != 2 gives f09 = 0, state = 6, else f09 = 8, state
 * = 0; when mask 0x80 of the byte +0xCA is set, the byte +0xCB = 0 (and +0xCA keeps the mask);
 * then the halfword at +0x382 = 0x10, fAC = 1, Actor_anim_select_yaw_pose(r, 1, 0). */
/* State 4 of the foe's close-range mode (slot 4 of St13_close_range_states). */
void Stg_actor_close_end(StgRec *rec) {
    StgTail348 *grp = (StgTail348 *)((u8 *)rec + 0x348); /* PS1-layout: the tail at 0x348 (f382 is its u38.h.f382) */
    St13GrpC4 *flags = (St13GrpC4 *)((u8 *)rec + 0xC4); /* PS1-layout: the group at 0xC4 (fCA is its f6, fCB its f7) */

    if (rec->fA7 == -1) {
        *((u8 *)rec + 0x386) = 0x3C; /* PS1-layout */
        if (rec->f03 != 2) {
            rec->f09 = 0;
            rec->state = 6;
        } else {
            rec->f09 = 8;
            rec->state = 0;
        }
        if (flags->action_flags & 0x80) {
            flags->chase_timer = 0;
            flags->action_flags = flags->action_flags | 0x80;
        }
        grp->u38.h.f382 = 0x10;
        rec->anim_id = 1;
        Actor_anim_select_yaw_pose((u8 *)rec, 1, 0);
    }
}

/* One colour-fade step of the stage actor (the Stg_actor_* family): starts animation 5 (fAC, Actor_anim_select_yaw_pose) and sets state 6,
 * packs the 5-bit channels +0x64..+0x66 into f15E with bit 15 set and counts +0x66 up; at 0x10 bit 15 is cleared and +0x64/+0x65
 * rise by 4 until +0x64 is 0x10. What f15E colours is not read. Same asm in st09/st0e/st13/st14 and twice in st1d (docs/naming.md). */
void Stg_actor_fade_step(StgRec *rec) {
    StgBytes64 *fade = (StgBytes64 *)((u8 *)rec + 0x64); /* PS1-layout */
    u32 tint;

    rec->anim_id = 5;
    Actor_anim_select_yaw_pose((u8 *)rec, 5, 0);
    rec->state = 6;
    rec->f15E = (fade->red & 0x1F) | ((fade->green & 0x1F) << 5) | ((fade->blue & 0x1F) << 10); /* f0 reread below, not cached: a local is 33 differing lines, 200 -> 208 B (formlint) */
    fade->blue++;
    tint = rec->f15E | (-0x8000);
    rec->f15E = tint;
    if (fade->blue >= 0x10) {
        rec->f15E = tint & 0x7FFF;
        fade->blue = 0x10;
        if (fade->red != 0x10) {
            fade->red += 4;
            fade->green += 4;
        }
    }
}

/* Stg_actor_face_player_fade: turns the heading f56 toward the player
 * (Bearing_step_yaw, limit f382), resets state to 0 once fA7 == -1, then
 * runs the Stg_actor_fade_step fade on the bytes +0x64..+0x66 into f15E.
 * The actor identity is unknown. */
void Stg_actor_face_player_fade(StgRec *rec) {
    StgBytes64 *fade = (StgBytes64 *)((u8 *)rec + 0x64); /* PS1-layout */
    s32 turn = Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, rec->f382);
    u32 tint;

    rec->f56 = (rec->f56 + turn) & 0xFFF; /* f56 is read after the call */
    if (rec->fA7 == -1) {
        rec->state = 0;
    }
    rec->f15E = (fade->red & 0x1F) | ((fade->green & 0x1F) << 5) | ((fade->blue & 0x1F) << 10); /* f0 reread below, not cached: a local is 30 differing lines, 236 -> 244 B (formlint) */
    fade->blue++;
    tint = rec->f15E | (-0x8000);
    rec->f15E = tint;
    if (fade->blue >= 0x10) {
        rec->f15E = tint & 0x7FFF;
        fade->blue = 0x10;
        if (fade->red != 0x10) {
            fade->red += 4;
            fade->green += 4;
        }
    }
}

/* Adds Bearing_step_yaw(pos, Player_work_pos, f56, f382) to f56 (& 0xFFF). When fA7 == -1: f09 = 1, state
 * = 0. When f03 == 2: f15E = the low 5 bits of the bytes +0x64, +0x65, +0x66 packed at shifts 0,
 * 5, 10; then bytes +0x64 and +0x65 -= 4, and when (s8) byte +0x64 < 0 both become 0 and mask
 * 0x8000 is set in f15E; when mask 0x8000 of f15E is set, byte +0x66 -= 1 and is clamped to 0 when
 * (s8) negative. */
void Stg_actor_face_player_fadeout(StgRec *r) {
    u8 *c0;
    u8 *c1;
    u8 *c2;
    u32 v;
    s32 a, b, c;

    r->f56 = (r->f56 + Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)Player_work_pos, r->f56, r->f382)) & 0xFFF;
    if (r->fA7 == -1) {
        r->f09 = 1;
        r->state = 0;
    }
    if (r->f03 == 2) {
        c0 = (u8 *)&r->f64;
        c1 = c0 + 1;
        c2 = (u8 *)&r->f66;
        a = *c0 & 0x1F;
        b = *c1 & 0x1F;
        c = *c2 & 0x1F;
        r->f15E = a | ((u32)b << 5) | ((u32)c << 10);
        *c0 -= 4;
        *c1 -= 4;
        if ((s8)*c0 < 0) {
            *c0 = 0;
            *c1 = 0;
            r->f15E |= 0x8000;
        }
        if ((s16)r->f15E & 0x8000) {
            v = *c2 - 1;
            *c2 = v;
            if ((s8)v < 0) {
                *c2 = 0;
            }
        }
    }
}

extern u32 St13_actor_hop_handlers[];

/* Calls St13_actor_hop_handlers[state](r). When f03 == 2: with byte +0x66 == 0, the halfword f15E = -0x8000 and
 * bytes +0x64..+0x66 = 0; otherwise f15E packs the low 5 bits of bytes +0x64, +0x65, +0x66 (shifts
 * 0, 5, 10), bytes +0x64 and +0x65 -= 4 (both 0 and f15E |= 0x8000 when (s8) byte +0x64 < 0), and
 * byte +0x66 -= 1 (clamped to 0) when mask 0x8000 of f15E is set. Then Actor_anim_tick_b(r), fC4 =
 * Contact_move_actor(r), y = Record_height_probe(r); when mask 0x40 of the byte +0xCA is clear: if y - pos2.y
 * >= 0x10 and f09 != 5: f09 = 5, state = 0, fAC = 6, Actor_anim_select_yaw_pose(r, 6, 0) (nothing else when f09
 * is already 5); if y - pos2.y < 0x10: when f09 == 5 and state != 2, state = 2, fAC = 7,
 * Actor_anim_select_yaw_pose(r, 7, 0), f74 = 0; and in every y - pos2.y < 0x10 case pos.y = y and f20 = y << 16 (neither store
 * happens in the >= 0x10 case or when mask 0x40 is set). */
void Stg_actor_hop_step(StgRec *rec) {
    StgVariantRec *p = (StgVariantRec *)rec; /* PS1-layout: the whole-record view with the u8 colour bytes colour_r..colour_b at 0x64..0x66 */
    St13GrpC4 *c4; /* the group at 0xC4 (fC4 is its f0, fCA its f6) */
    s32 y;
    s8 b; /* NEEDED: `b` stays s8: as s32 it changes 23 differing lines, size 484 -> 480 B */

    c4 = (St13GrpC4 *)((u8 *)p + 0xC4); /* PS1-layout */
    PS1_FN(StgFn, St13_actor_hop_handlers[rec->state])(rec);
    if (rec->f03 == 2) {
        b = p->colour_b; /* read once: the original reuses this load for the test and the shift */
        if (b == 0) {
            *(s16 *)&rec->f15E = -0x8000; /* s16 store: the constant is loaded as -0x8000 (li), not 0x8000 (ori) */
            p->colour_b = 0;
            p->colour_g = 0;
            p->colour_r = 0;
        } else {
            rec->f15E = (p->colour_r & 0x1F) | ((p->colour_g & 0x1F) << 5) | ((b & 0x1F) << 10);
            p->colour_r -= 4;
            p->colour_g -= 4;
            if ((s8)p->colour_r < 0) {
                p->colour_r = 0;
                p->colour_g = 0;
                rec->f15E |= 0x8000;
            }
            if ((s16)rec->f15E & 0x8000) { /* s16: the original loads the halfword signed (lh) */
                p->colour_b -= 1;
                if ((s8)p->colour_b < 0) {
                    p->colour_b = 0;
                }
            }
        }
    }
    Actor_anim_tick_b(rec);
    c4->collision_result = Contact_move_actor((u8 *)rec);
    y = Record_height_probe((u8 *)rec);
    if (!(c4->action_flags & 0x40)) {
        if (y - ((StgMove *)rec)->pos2.y >= 0x10) {
            if (rec->f09 != 5) {
                rec->f09 = 5;
                rec->state = 0;
                rec->anim_id = 6;
                Actor_anim_select_yaw_pose((u8 *)rec, 6, 0);
            }
        } else {
            if (rec->f09 == 5) {
                if (rec->state != 2) {
                    rec->state = 2;
                    rec->anim_id = 7;
                    Actor_anim_select_yaw_pose((u8 *)rec, 7, 0);
                    rec->f74 = 0;
                }
            }
            rec->pos.y = y;
            rec->f20 = (u32)y << 16;
        }
    }
}

/* When fA6 == 1: f46 = -0x200, state = 1, f74 = 1, Sound_queue_command_at(0x15F, &pos). */
void Stg_actor_hop_start(StgRec *rec) {
    if (rec->fA6 == 1) {
        rec->vel_y = -0x200;
        rec->state = 1;
        rec->f74 = 1;
        Sound_queue_command_at(0x15F, &rec->pos);
    }
}

/* State 1 of the hop mode, the airborne step (table slot 1, between Stg_actor_hop_start and Stg_actor_hop_end): moves by f44 and the
 * vertical speed f46 (Actor_move_by_heading), then adds the gravity f4E to f46. Once f46 is 0 or more (past the top of the arc;
 * negative Y is up), turns f56 toward the player (Player_work_pos) with nominal step 0x10 (Bearing_step_yaw) when f1DC is 2, and clears
 * bit 0x40 of fCA. Six copies: st09, st0e, st13, st14 and st1d's two foes (tools/families.py --extent). */
void Stg_actor_hop_airborne(StgRec *rec) {
    s16 vel_y;

    /* matching form: `rec->vel_y` read twice (cached in a local: 27 differing lines, 156 -> 164 B) */
    Actor_move_by_heading((u8 *)rec, rec->vel_x, rec->vel_y, 0);
    vel_y = rec->vel_y + rec->accel_y;
    rec->vel_y = vel_y;
    if (vel_y >= 0) {
        if (rec->f1DC == 2) {
            rec->f56 = (rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, 0x10)) & 0xFFF;
        }
        rec->fCA &= 0xBF;
    }
}

void Actor_anim_select_yaw_pose(u8 *arg0, s32 arg1, s32 arg2);

/* When fA7 == -1: fAC = 1, Actor_anim_select_yaw_pose(r, 1, 0), f44 = 0x50, f09 = 0, state = 0, f0F = 0, f385 =
 * 0x78, byte +0x384 = 0, mask 0x03 cleared in fCA. */
void Stg_actor_hop_end(StgRec *rec) {
    if (rec->fA7 == -1) {
        rec->anim_id = 1;
        Actor_anim_select_yaw_pose((u8 *)rec, 1, 0);
        rec->vel_x = 0x50;
        rec->f09 = 0;
        rec->state = 0;
        rec->f0F = 0;
        rec->f385 = 0x78;
        rec->f384 = 0;
        rec->fCA &= 0xFC;
    }
}

/* An object step with a tint ramp: for a record with f03 == 2 it packs the three 5-bit channels in the bytes +0x64, +0x65, +0x66 into f15E with the top bit
 * set, raises the +0x66 channel by one and, once it reaches 0x10, clears the top bit, pins it at 0x10 and raises the other two by four (until the +0x64 one is
 * 0x10). Then it runs the state: 0 and 1 advance the position along the heading (f56, or f56 + 0x800) and the pitch f46; 2 waits for fA7 == -1 and starts
 * animation 0xC; 3 and 4 wait for fA7 == -1 and return to state 0 (animation 1, or mode 8 with the bit 0x10 of +0xCA), state 4 also turns f56 toward the player.
 * Finally it bounces the record (Contact_move_actor into +0xC4), and with the hit bits 0x300000 == 0x100000 at floor height it starts animation 9 or 0xB. */
void Stg_actor_knockback_step(StgRec *rec) {
    St13Colour64 *col = (St13Colour64 *)((u8 *)rec + 0x64); /* PS1-layout: the three colour channels at +0x64..+0x66 */
    u8 *tail = (u8 *)rec + 0x348; /* PS1-layout */
    u8 *grp = (u8 *)rec + 0xC4;   /* PS1-layout: kept raw: the flag word read at +4 has no typed form short of a ps1-split getter (devicelint D22) */
    s32 floor;

    if (rec->f03 == 2) {
        /* u8 locals (u32/s32: b0 12, b1 13, b2 4 differing lines): the three channels are masked into narrow locals first, as the original does */
        u8 b0 = col->r & 0x1F;
        u8 b1 = col->g & 0x1F;
        u8 b2 = col->b & 0x1F;
        u8 n; /* u8 (u32/s32: 17 differing lines) */
        s32 tint;

        rec->f15E = (b0 | (b1 << 5)) | ((u32)b2 << 10);
        n = col->b + 1;
        col->b = n;
        tint = rec->f15E | (-0x8000);
        rec->f15E = tint;
        if ((s8)col->b >= 0x10) { /* (s8): without the cast 15 differing lines */
            rec->f15E = tint & 0x7FFF;
            col->b = 0x10;
            if ((s8)col->r != 0x10) { /* (s8): without the cast 2 differing lines */
                col->r = col->r + 4;
                col->g = col->g + 4;
            }
        }
    }
    switch (rec->state) {
    case 0:
        Position_add_rotated_offset((s16 *)&rec->pos, (s32 *)((u8 *)rec + 0x1C) /* PS1-layout: three fix words */, (rec->f56 + 0x800) & 0xFFF, rec->vel_x, rec->vel_y, 0);
        rec->vel_y = rec->vel_y + rec->accel_y;
        break;

    case 1:
        Position_add_rotated_offset((s16 *)&rec->pos, (s32 *)((u8 *)rec + 0x1C) /* PS1-layout: three fix words */, rec->f56 & 0xFFF, rec->vel_x, rec->vel_y, 0);
        rec->vel_y = rec->vel_y + rec->accel_y;
        break;

    case 2:
        if (rec->fA7 == -1) {
            rec->anim_id = 0xC;
            Actor_anim_select_yaw_pose((u8 *)rec, 0xC, 0);
            rec->state = 3;
        }
        break;

    case 3:
    case 4:
        if (rec->fA7 == -1) {
            if ((rec->f03 == 2) && (grp[6] & 0x10)) { /* PS1-layout */
                rec->f09 = 8;
                rec->state = 0;
            } else {
                rec->anim_id = 1;
                Actor_anim_select_yaw_pose((u8 *)rec, 1, 0);
                rec->f09 = 0;
                rec->state = 0;
            }
            rec->vel_x = 0x50;
            rec->f0F = 0;
            tail[0x3D] = 0x78; /* PS1-layout */
            tail[0x3C] = 0;    /* PS1-layout */
            grp[6] = 0;        /* PS1-layout */
            rec->f395 = 0x20;
        }
        if (rec->state == 4) {
            rec->f56 = (rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, 0x80)) & 0xFFF;
        }
        break;
    }

    Actor_anim_tick_b(rec);
    *(s32 *)grp = Contact_move_actor((u8 *)rec); /* PS1-layout */
    floor = Record_height_probe((u8 *)rec);
    if (((*(u32 *)(grp + 4) & 0x300000) == 0x100000) && (floor == rec->pos.y)) { /* PS1-layout */
        if (rec->state == 0) {
            rec->anim_id = 9;
            Actor_anim_select_yaw_pose((u8 *)rec, 9, 0);
        } else {
            rec->anim_id = 0xB;
            Actor_anim_select_yaw_pose((u8 *)rec, 0xB, 0);
        }
        rec->state = 2;
        grp[6] = grp[6] | 0x20; /* PS1-layout */
    }
}

typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */
/* Defeat mode (slot 7 of the mode table): spawns a kind-0x80 effect (flag 5, f3 = 0x40) at the
 * point f180[0] and calls Stage_pickup_drop_first there; then f08 = 2 (the pool release) and f00 bit 1 is
 * cleared. */
void Stg_actor_defeat_release(StgRec *rec) {
    StgFx *effect;

    effect = (StgFx *)Pool_take_small_effect();
    if (effect != NULL) {
        ((ObjHdr *)effect)->flag = 5;
        ((ObjHdr *)effect)->kind = 0x80;
        effect->f3 = 0x40;
        *(Bytes8 *)&effect->pos = *(Bytes8 *)&rec->f180[0];
        Stage_pickup_drop_first(rec, &rec->f180[0]);
    }
    rec->f08 = 2;
    rec->f00 &= 0xFD;
}

extern u32 St13_actor_reaction_handlers[];

/* Colour-fade step of a stage object (as Stg_actor_patrol_step): runs St13_actor_reaction_handlers[state]; while the byte f387 is non-zero it only
 * counts f387 down and sets the colour halfword f15E to 0x4210, otherwise it runs the same fade of the three 5-bit colour
 * channels at +0x64..+0x66 into f15E. The object's kind is not shown by the code. */
void Stg_actor_reaction_step(StgRec *obj) {
    St13Colour64 *chan;
    s32 red, green, blue;
    s8 hold; /* an s8 local: as an s32, 10 differing lines, size 256 -> 252 B (formlint) */

    PS1_FN(StgFn, St13_actor_reaction_handlers[obj->state])(obj);
    hold = *(s8 *)&obj->f387;
    if (hold == 0) {
        /* PS1-layout: c[0..2] are the record's bytes 0x64..0x66 (colour channels) */
        chan = (St13Colour64 *)((u8 *)obj + 0x64); /* PS1-layout */
        red = chan->r & 0x1F;
        green = chan->g & 0x1F;
        blue = chan->b & 0x1F;
        obj->f15E = red | ((u32)green << 5) | ((u32)blue << 10);
        chan->r -= 4;
        chan->g -= 4;
        if ((s8)chan->r < 0) {
            chan->r = 0;
            chan->g = 0;
            obj->f15E |= 0x8000;
        }
        if ((s16)obj->f15E & 0x8000) {
            chan->b -= 1;
            if ((s8)chan->b < 0) {
                chan->b = 0;
            }
        }
    } else {
        obj->f387 = hold - 1;
        obj->f15E = 0x4210;
    }
}

/* Chooses animation D/E from the hit flag, saves the heading and enters state 1.
 * Sets the reaction flag and starts all three tint channels at 0x10. */
/* FAKEMATCH(D7, edited body): the +0x348 reaction pointer is formed before Actor_anim_select_yaw_pose and used once after it (D7, refused 2026-11-02; R2 is for real members only, 2026-11-11), as in the st09 copy; functest st13_Stg_actor_reaction_begin */
void Stg_actor_reaction_begin(StgRec *actor) {
    StgBytes64 *tint;
    u8 *reaction;

    reaction = (u8 *)actor + 0x348; /* PS1-layout */
    tint = (StgBytes64 *)((u8 *)actor + 0x64); /* PS1-layout */
    if (*(u16 *)&actor->f1DA & 1) {
        actor->anim_id = 0xD;
        Actor_anim_select_yaw_pose((u8 *)actor, 0xD, 0);
        actor->f0E = 0;
        *(u16 *)&actor->f380 = *(u16 *)&actor->f56;
    } else {
        actor->anim_id = 0xE;
        Actor_anim_select_yaw_pose((u8 *)actor, 0xE, 0);
        actor->f0E = 1;
        *(u16 *)&actor->f380 = *(u16 *)&actor->f56;
    }
    actor->state = 1;
    reaction[0x3F] = 1; /* PS1-layout: f387 */
    tint->red = 0x10;
    tint->green = 0x10;
    tint->blue = 0x10;
}

/* Calls Stg_actor_reaction_turn_quarter(r), then sets byte +0x387 = 1 and bytes +0x64, +0x65, +0x66 = 0x10. */
void Stg_actor_reaction_turn_hold_tint(StgRec *h) {
    Stg_actor_reaction_turn_quarter(h);
    h->f387 = 1;
    ((StgVariantRec *)h)->colour_r = 0x10; /* the u8 colour bytes at 0x64..0x66 (kind type, form 2) */
    ((StgVariantRec *)h)->colour_g = 0x10;
    ((StgVariantRec *)h)->colour_b = 0x10;
}

/* Sets fAC = 2, calls Actor_anim_select_yaw_pose(r, 2, 0), then state = 3, f44 = 0x1E0, f382 = 0x10, f387 = 0xF
 * and bytes +0x64, +0x65, +0x66 = 0x10. */
void Stg_actor_reaction_run_start(StgRec *rec) {
    rec->anim_id = 2;
    Actor_anim_select_yaw_pose((u8 *)rec, 2, 0);
    rec->state = 3;
    rec->vel_x = 0x1E0;
    rec->f382 = 0x10;
    rec->f387 = 0xF;
    ((StgVariantRec *)rec)->colour_r = 0x10; /* the u8 colour bytes at 0x64..0x66 (kind type, form 2) */
    ((StgVariantRec *)rec)->colour_g = 0x10;
    ((StgVariantRec *)rec)->colour_b = 0x10;
}

/* The same function as st0e's Stg_actor_reaction_run (identical asm: tools/families.py). */
/* Chooses the return yaw and starts a turn animation when contact flags
 * or f80 meet the turn condition. Otherwise continues forward movement. */
/* FAKEMATCH(D7, ps1-split, edited body): the +0x348 base survives animation for one store (D7, 2026-11-02). PS1_SET_HALF_VIA stores at +0x38 on PS1 and to f380 on PC (R1, 2026-11-19). */
void Stg_actor_reaction_run(StgRec *rec) {
    StgSub *sub = &rec->sub;
    if ((rec->fC4 & 0xF00) || (u32)rec->f80 > 0x200000U) {
        rec->f380 = (rec->f56 + 0x800) & 0xFFF;
        if (rec->f380 < rec->f56) {
            rec->anim_id = 0xE;
        } else {
            rec->anim_id = 0xD;
        }
        Actor_anim_select_yaw_pose((u8 *)rec, (u8)rec->anim_id, 0);
        rec->state = 4;
        PS1_SET_HALF_VIA(sub, 0x38, rec->f380, (rec->f56 + 0x800) & 0xFFF);
        return;
    }
    Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
}

/* When (s16) f56 equals f380: f44 = 0x50, f09 = 0, state = 0, f0F = 0, byte +0x384 = 0, fAC = 1,
 * mask 0x01 cleared in fCA, Actor_anim_select_yaw_pose(r, 1, 0); otherwise f56 -= 0x80 when f380 < f56, else +=
 * 0x80. Always ends with f56 &= 0xFFF. */
void Stg_actor_reaction_turn_back(StgRec *rec) {
    /* kept s16: an s32 local changes twelve instructions and shrinks the function by 8 bytes */
    s16 cur;

    cur = rec->f56;

    if (cur == rec->f380) {
        rec->vel_x = 0x50;
        rec->f09 = 0;
        rec->state = 0;
        rec->f0F = 0;
        rec->f384 = 0;
        rec->anim_id = 1;
        rec->fCA = rec->fCA & 0xFE;
        Actor_anim_select_yaw_pose((u8 *)rec, 1, 0);
    } else {
        rec->f56 = (rec->f380 < cur) ? cur - 0x80 : cur + 0x80;
    }
    rec->f56 = (u16)rec->f56 & 0xFFF;
}

/* Update collision flags and read the ground height after the mode handler.
 * A ground surface at least 0x10 below pos2.y starts the hop (mode 5, animation 6);
 * Y increases downward. Otherwise place the actor at the ground height and
 * update its fixed-point vertical position. */
void Stg_actor_ground_follow(StgRec *rec) {
    s32 ground_y;

    Actor_anim_tick_b(rec);
    rec->fC4 = Contact_move_actor((u8 *)rec);
    ground_y = Record_height_probe((u8 *)rec);
    if (ground_y - ((StgMove *)rec)->pos2.y >= 0x10) {
        rec->f09 = 5;
        rec->state = 0;
        rec->anim_id = 6;
        Actor_anim_select_yaw_pose((u8 *)rec, 6, 0);
        return;
    }
    rec->pos.y = ground_y;
    rec->f20 = (u32)ground_y << 16;
}

extern u32 St13_ground_obj_mode_handlers[8];

/* The ground object's effect tail holds the flags, attributes, spawn vector
 * and the two effect slots passed to Nearobj_append_single. */
typedef struct {
    u16 damage_lo;
    u8 damage_hi;
    u8 hit_flags;
    STG_REC_36C_GENERIC
    u32 f370;
    u16 f374;
    u16 f376;
} StgGroundNearFx;
PS1_LAYOUT(StgGroundNearFx, 0x10);
typedef struct {
    u16 push_lo;
    u16 push_hi_flags;
    s16 owner_slots_lo;
    s16 owner_slots_hi;
    s16 f380;
    s16 f382;
    u8 f384;
    s8 f385;
    s8 f386;
    u8 f387;
} StgGroundAheadFx;
PS1_LAYOUT(StgGroundAheadFx, 0x10);
typedef struct {
    StgSub sub;     /* 0x00 (StgRec sub) */
    s16 shot_cooldown;
    u16 f352;
    s16 reaction_heading;
    s16 reaction_heading_hi;
    u16 attr0;      /* 0x10 (StgRec f354.z) */
    s16 damage_accum;
    s16 attr1;      /* 0x14 (StgRec f35C) */
    s16 push_accum;
    SVECTOR at;      /* 0x18 (StgRec f360..f366) */
    StgGroundNearFx fx0;  /* 0x20 (StgRec f368..) */
    StgGroundAheadFx fx1;  /* 0x30 (StgRec f378..) */
} StgFxTail;
PS1_LAYOUT(StgFxTail, 0x40);

/* Ground-object record prefix through the chase state at +0x388. */
typedef struct {
    STG_REC_HEAD_PREFIX
    u8 f0F;
    STG_REC_010
    STG_REC_0C4_GENERIC
    STG_REC_0CC
    STG_REC_180_GENERIC
    STG_REC_2C8
    STG_REC_308_HEAD
    StgFxTail effects;
    u8 chase[0x10];
} StgGroundObject;
PS1_LAYOUT(StgGroundObject, 0x398);
STATIC_ASSERT(STG_OFF(StgGroundObject, chase) == 0x388, stg_ground_chase);
STATIC_ASSERT(STG_OFF(StgGroundObject, effects) == 0x348, stg_ground_fx_tail);
STATIC_ASSERT(STG_OFF(StgFxTail, at) == 0x18, stg_ground_fx_position);
STATIC_ASSERT(STG_OFF(StgFxTail, fx0) == 0x20, stg_ground_fx_near);
STATIC_ASSERT(STG_OFF(StgFxTail, fx1) == 0x30, stg_ground_fx_ahead);

/* The single entry of D_80116068, this runs mode St13_ground_obj_mode_handlers[f08] (entry 0
 * Stg_ground_obj_init) and updates the ground object's animation each frame.
 * Saves the previous motion, follows ground height when f74 is zero and queues
 * a shadow. Masks 0x01 and 0x02 in the effect flags select the effect at f180[0]
 * and the second one ahead of it. Both slot heads are cleared every frame. */
void Stg_ground_obj_run(ObjHdr *header) {
    StgRec *record = (StgRec *)header; /* table handler type */
    StgGroundObject *ground = (StgGroundObject *)header; /* per-kind layout */
    StgFxTail *effect_tail;
    u8 next_action; /* NEEDED (formlint): widening to s32 or u32 gives 2 differing lines, 828 -> 828 B. */
    s32 ground_y;
    s16 current_y; /* s16: an s32 is 24 differing lines, 828 -> 824 B (formlint) */

    record->prev_anim_id = record->anim_id;
    ((StgMove *)record)->pos2 = ((StgMove *)record)->pos;
    ((StgMove *)record)->fix2 = ((StgMove *)record)->fix;
    ((StgMove *)record)->rot2 = ((StgMove *)record)->rot;
    record->f15E = 0x4210;
    record->f75 = record->f74;
    STG_SET_BYTE_PAIR_HALF(record->sub.f2, record->sub.cnt, rand()); /* sh at +0x34A (8010F078): adjacent real bytes, one rand() evaluation */
    PS1_FN(StgFn, St13_ground_obj_mode_handlers[record->f08])(record);
    effect_tail = &ground->effects;
    /* the fixed-point position from the 16-bit one; stored x, y, z (z first: differing lines) */
    ((StgMove *)record)->fix.x = (u32)(s32)record->pos.x << 16;
    ((StgMove *)record)->fix.y = (u32)(s32)record->pos.y << 16;
    ((StgMove *)record)->fix.z = (u32)(s32)record->pos.z << 16;
    if (Chase_step_toward_player(ground->chase, (u8 *)record)) {
        record->sub.flags = record->sub.flags | 0x20;
    } else {
        record->sub.flags = record->sub.flags & 0xFFDF;
    }
    next_action = record->anim_id;
    if (record->prev_anim_id != next_action) {
        Actor_anim_select_yaw_pose((u8 *)record, next_action, 0);
    } else {
        Actor_anim_tick_b(record);
    }
    Contact_move_actor((u8 *)record);
    ground_y = Record_height_probe((u8 *)record);
    if ((s8)record->f74 == 0) {
        s32 height_delta = record->pos.y - (s16)ground_y;

        /* the distance test written as a conditional with the two differences, as the original branches on the sign first */
        if (height_delta >= 0 ? height_delta > 0x100 : (s16)ground_y - record->pos.y > 0x100) {
            record->f03 = 0;
        }
        current_y = record->pos.y;
        if (current_y < (s16)ground_y) {
            record->pos.y = current_y + 0x28;
            if ((s16)ground_y < record->pos.y) {
                record->pos.y = ground_y;
            }
        } else {
            record->pos.y = ground_y;
        }
    }
    Shadow_queue_actor((u8 *)record, 0x80, 0x200, 0);
    if (effect_tail->sub.flags & 1) {
        effect_tail->at = record->f180[0];
        Nearobj_append_single((u8 *)&effect_tail->at, 0x6E, 0, 0x8000, record->f01, (u8 *)&effect_tail->fx0, effect_tail->attr0 | 0x04880000, 0x800000, 0);
        if (effect_tail->sub.flags & 2) {
            effect_tail->at.vx = effect_tail->at.vx + (rsin(record->f56 + 0x800) * 0x64 >> 12);
            effect_tail->at.vz = effect_tail->at.vz + (rcos(record->f56 + 0x800) * 0x64 >> 12);
            Nearobj_append_single((u8 *)&effect_tail->at, 0x50, 0, 0x8000, record->f01, (u8 *)&effect_tail->fx1, effect_tail->attr1 | 0x04880000, 0x800000, 0);
        }
    }
    STG_SET_HALF_BYTE_BYTE(effect_tail->fx0.damage_lo, effect_tail->fx0.damage_hi, effect_tail->fx0.hit_flags, 0, 0, 0);
    STG_SET_HALF_PAIR(effect_tail->fx1.push_lo, effect_tail->fx1.push_hi_flags, 0, 0);
}

extern u8 St13_ground_object_ground_probe_vector[];

/* Clears f54, f58, f64, f66, f74 and the byte at +0x75, ORs 2 into f00 and sets f56 = (f0C << 9) & 0xE00. It calls Table_lookup_entry_stage(rec, 0),
 * sets f158, +0x15A and f15C to 0x200, calls Chase_init on +0x388 with 3 and -0xC8, and sets f78 = St13_ground_object_ground_probe_vector. From the record
 * D_80098844[f02] it takes byte 8 << 4 for f6E, fB0 and fB2, byte 0xB for f354.z and byte 0xC for f35C. pos.y = Record_height_probe(rec)
 * and f20 = pos.y << 16; f08 = 1, f09, state and f0B = 0; f15E = 0x4210; Actor_anim_select_yaw_pose(rec, 5, 0); sub.f4 = 0xB4, sub.f6 = 0, bit 0
 * set in sub.flags; f354.w, f35E, f350 and the words at +0x368, +0x36C, +0x378 and +0x37C are cleared and pos is copied to +0x398. */
void Stg_ground_obj_init(StgRec *rec) {
    s32 m;
    s32 h;

    rec->rot_x = 0;
    rec->rot_z = 0;
    rec->f64 = 0;
    rec->f66 = 0;
    rec->f74 = 0;
    rec->f75 = 0;
    rec->f00 |= 2;
    rec->f56 = ((u32)(s32)rec->f0C << 9) & 0xE00;
    Table_lookup_entry_stage((u8 *)rec, 0);
    *(u16 *)&rec->scale_xy = 0x200;
    *(u16 *)((u8 *)rec + 0x15A) = 0x200; /* PS1-layout */
    rec->f15C = 0x200;
    Chase_init((u8 *)rec + 0x388 /* PS1-layout */, 3, -0xC8);
    m = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[8] << 4;
    rec->f78 = (s32)PS1_A(St13_ground_object_ground_probe_vector);
    rec->f6E = m;
    rec->fB0 = m;
    rec->fB2 = m;
    h = Record_height_probe((u8 *)rec);
    rec->pos.y = h;
    rec->f20 = (u32)h << 0x10;
    rec->f08 = 1;
    rec->f09 = 0;
    rec->state = 0;
    rec->f0B = 0;
    rec->f15E = 0x4210;
    Actor_anim_select_yaw_pose((u8 *)rec, 5, 0);
    rec->sub.f4 = 0xB4;
    rec->sub.f6 = 0;
    rec->sub.flags |= 1;
    rec->f354.z = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[0xB];
    rec->f35C = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[0xC];
    rec->f354.w = 0;
    rec->f35E = 0;
    STG_SET_HALF_BYTE_BYTE(rec->f368, rec->f36A, rec->f36B, 0, 0, 0); /* one word store each (the two effect slots' heads) */
    STG_SET_HALF_BYTE_BYTE(rec->f36C, rec->f36E, rec->f36F, 0, 0, 0);
    STG_SET_HALF_PAIR(rec->f378, rec->f37A, 0, 0);
    STG_SET_HALF_PAIR(rec->f37C, rec->f37E, 0, 0);
    rec->f350 = 0;
    *(StgPos *)((u8 *)rec + 0x398) = rec->pos; /* PS1-layout */
}

s32 Stg_enemy_hit_step(StgRec *);

/* When f03 is non-zero and Math_distance_3s16_rec of pos and the position at +0x398 is >= 0xB, sets f08 = 6 and f09 = 0. Otherwise Stg_enemy_hit_step(rec) as
 * a signed byte: negative sets f08 = 5 and f09 = 0; positive sets f08 = 2, f09 = 0 and fAC = 0; zero, with bit 5 (0x20) of sub.flags set,
 * sets f56 = (f56 + Bearing_step_yaw(pos, player pos, f56, 0x34)) & 0xFFF and, when fA7 is negative, fAC = 0 and f08 += 1. */
/* Advances the motion action and chooses the next state from its collision result and flags.
 * The object kind is unidentified, so its offset name stays. */

/* FAKEMATCH(D7): early address retained across calls, refused 2026-10-26. */
void Stg_ground_obj_mode1_watch(StgRec *rec) {
    StgSub *sub = &rec->sub; /* D7 R2 (2026-11-11): addiu s1,s0,0x348 before Math_distance_3s16_rec / Stg_enemy_hit_step; real member, one flags read. */
    s8 result; /* matching: result stays a signed byte (widening it removes the original sign extension of the call result, changes six listing lines and shrinks the function from 232 to 224 bytes) */

    if (rec->f03 != 0 && Math_distance_3s16_rec((u8 *)&rec->pos, (u8 *)rec + 0x398 /* PS1-layout */) >= 0xB) {
        rec->f08 = 6;
        rec->f09 = 0;
        return;
    }
    result = Stg_enemy_hit_step(rec);
    if (result != 0) {
        if (result < 0) {
            rec->f08 = 5;
            rec->f09 = 0;
        } else {
            rec->f08 = 2;
            rec->f09 = 0;
            rec->anim_id = 0;
        }
        return;
    }
    if (sub->flags & 0x20) {
        PL_WORK *pl = (PL_WORK *)Player_work;

        rec->f56 = (rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x34)) & 0xFFF;
        if (rec->fA7 < 0) {
            rec->anim_id = 0;
            rec->f08 += 1;
        }
    }
}

extern u32 St13_ground_obj_mode2_handlers[];

/* Mode 2 of the ground object (f08 2: the shot sequence; its f09 steps aim at the player and spawn a shot): goes to mode 5 when
 * Stg_enemy_hit_step's byte is negative, else runs the f09 step, then counts down sub.f4 (the mode's timer) and f350 (the shot cooldown). */
void Stg_ground_obj_mode2_run(StgRec *rec) {
    s16 timer;
    /* matching form: s16 `cooldown` (as s32: 10 differing lines, 148 -> 144 B) */
    s16 cooldown;

    if ((s32)((u32)Stg_enemy_hit_step(rec) << 0x18) < 0) {
        rec->f08 = 5;
        rec->f09 = 0;
        return;
    }
    PS1_FN(StgFn, St13_ground_obj_mode2_handlers[rec->f09])(rec);
    timer = rec->sub.f4;
    if (timer != 0) {
        rec->sub.f4 = timer - 1;
    }
    cooldown = rec->f350;
    if (cooldown != 0) {
        rec->f350 = cooldown - 1;
    }
}

/* When (s8) fA7 < 0: fAC = 1, f350 = 0, f09 += 1 and the halfword at +0x34C = (the halfword at
 * +0x34A & 0x1F) + 0x1E. */
void Stg_ground_obj_mode2_start(StgRec *rec) {
    if (rec->fA7 < 0) {
        s32 n = rec->f09; /* read first and stored last, to match the load/store order */
        rec->anim_id = 1;
        rec->f350 = 0;
        n++;
        rec->sub.f4 = (STG_GET_BYTE_PAIR_HALF(rec->sub.f2, rec->sub.cnt) /* the rand() halfword Stg_ground_obj_run stores */ & 0x1F) + 0x1E;
        rec->f09 = n;
    }
}

/* When (s8) fA7 < 0: d = (s16) Bearing_step_yaw(pos, Player_work_pos, f56, 0x400); fAC = 0x10 when |d| >=
 * 0x69; then f09 += 1 (also inside the fA7 test). */
void Stg_ground_obj_mode2_pick_turn_anim(StgRec *rec) {
    s32 d;

    if (rec->fA7 < 0) {
        /* matching form: the `(s16)` cast (without it: 3 differing lines, 144 -> 136 B) */
        d = (s16)Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, 0x400);
        if (d >= 0) {
            if (d >= 0x69) {
                goto block_5;
            }
        } else if (-d >= 0x69) {
block_5:
            rec->anim_id = 0x10;
        }
        rec->f09++;
    }
}

/* Adds Bearing_step_yaw(pos, Player_work_pos, f56, 0x34) to f56 (& 0xFFF); calls Sound_queue_command_at(0x1B6,
 * &pos) when the byte fA4 is 5 or 0x14; when the (s16) result has |value| < 0x34 sets fAC = 3 and
 * f09 += 1. */
void Stg_ground_obj_mode2_aim_at_player(StgRec *rec) {
    s32 turn;
    s32 turn16;
    u32 fa4;

    turn = Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, 0x34);
    rec->f56 = (rec->f56 + turn) & 0xFFF;
    fa4 = rec->fA4;
    if ((fa4 == 5) || (fa4 == 0x14)) {
        Sound_queue_command_at(0x1B6, &rec->pos);
    }
    /* matching form: the `(s16)` cast (without it: 9 differing lines, 208 -> 196 B) */
    turn16 = (s16) turn;
    if (turn16 >= 0) {
        if (turn16 < 0x34) {
            goto block_7;
        }
    } else if (-turn16 < 0x34) {
block_7:
        rec->anim_id = 3;
        rec->f09++;
    }
}

/* Only when fA7 < 0 and f350 == 0: Pool_take_class60_actor() gives a record; when it is non-NULL its bytes
 * 0, 2, 3 = 1, 9, 3, pos = the StgPos at +0x188 of r, fix = pos << 16, Position_add_rotated_offset(pos, fix, f56
 * & 0xFFF, 0x800, 0x140, 0) and the halfword at +0x64 = f56. Then, NULL or not: f350 = 0xF, fAC =
 * 4, f09 += 1. */
void Stg_ground_obj_mode2_fire_shot(StgRec *rec) {
    u8 *obj;
    StgMove *m;

    if ((rec->fA7 < 0) && (rec->f350 == 0)) {
        obj = Pool_take_class60_actor();
        if (obj != NULL) {
            m = (StgMove *)obj;
            ((StgRec *)obj)->f00 = 1;
            ((StgRec *)obj)->f02 = 9;
            ((StgRec *)obj)->f03 = 3;
            m->pos = *(StgPos *)((u8 *)rec + 0x188); /* PS1-layout */
            m->fix.x = (s32)((u32)m->pos.x << 0x10);
            m->fix.y = (s32)((u32)m->pos.y << 0x10);
            m->fix.z = (s32)((u32)m->pos.z << 0x10);
            /* matching form: `rec->f56` read twice (cached in a local: 41 differing lines, same size) */
            Position_add_rotated_offset((s16 *)&m->pos, (s32 *)&m->fix, rec->f56 & 0xFFF, 0x800, 0x140, 0);
            *(u16 *)(obj + 0x64) = rec->f56; /* PS1-layout */
        }
        rec->f350 = 0xF;
        rec->anim_id = 4;
        rec->f09++;
    }
}

/* Mode 2 step 4 (after the step that spawns the shot): on the animation's end (fA7 negative) fAC = 2 and the next step. */
void Stg_ground_obj_mode2_after_shot(StgRec *rec) {
    if (rec->fA7 < 0) {
        rec->anim_id = 2;
        rec->f09++;
    }
}

/* Last mode-2 step: on the animation's end goes back to step 1 (fAC = 1) for another shot; once the timer sub.f4 is 0 it leaves
 * for mode 3 (tethered: f03 set) or mode 6. */
void Stg_ground_obj_mode2_repeat(StgRec *rec) {
    if (rec->fA7 < 0) {
        rec->anim_id = 1;
        rec->f09 = 1;
        if (rec->sub.f4 == 0) {
            if (rec->f03 != 0) {
                rec->f08 = 3;
            } else {
                rec->f08 = 6;
            }
            rec->f09 = 0;
        }
    }
}

s8 Stg_ground_obj_take_push_hit(StgRec *);
extern u32 St13_ground_obj_mode3_handlers[];

/* Mode 3 of the ground object (f08 3, entered from mode 2 only when tethered, f03): a negative Stg_ground_obj_take_push_hit sends it
 * to mode 4 (fAC 9, sub flag 2 cleared); with no push hit, a negative Stg_enemy_hit_step byte to mode 5; else runs its f09 step. */
void Stg_ground_obj_mode3_run(StgRec *rec) {
    s32 push;

    push = Stg_ground_obj_take_push_hit(rec);
    if (push != 0) {
        if (push < 0) {
            rec->f08 = 4;
            rec->f09 = 0;
            rec->anim_id = 9;
            rec->sub.f4 = 0;
            rec->sub.flags &= 0xFFFD;
            return;
        }
    } else if ((s32)((u32)Stg_enemy_hit_step(rec) << 0x18) < 0) {
        rec->f08 = 5;
        rec->f09 = 0;
        return;
    }
    PS1_FN(StgFn, St13_ground_obj_mode3_handlers[rec->f09])(rec);
}

/* Mode 3 step 0: fAC = 5, sub flag 2 set, the timer sub.f4 = (the halfword at +0x34A & 0x1F) + 0x1E; next step. */
void Stg_ground_obj_mode3_start(StgRec *rec) {
    u32 next_step = rec->f09;
    u32 flags;
    u32 seed;

    rec->anim_id = 5;
    flags = rec->sub.flags;
    seed = STG_GET_BYTE_PAIR_HALF(rec->sub.f2, rec->sub.cnt); /* the rand() halfword Stg_ground_obj_run stores */
    next_step++;
    rec->sub.flags = flags | 2;
    rec->sub.f4 = (seed & 0x1F) + 0x1E;
    rec->f09 = next_step;
}

/* Mode 3 step 1: on each animation end counts the timer sub.f4 down; at 0, fAC = 0 and the next step. */
void Stg_ground_obj_mode3_count_down(StgRec *rec) {
    s16 left;

    if (rec->fA7 < 0) {
        left = rec->sub.f4 - 1;
        rec->sub.f4 = left;
        if (((u32)left << 0x10) == 0) {
            rec->anim_id = 0;
            rec->f09++;
        }
    }
}

/* Mode 3 step 2: on the animation's end back to mode 1 (f09 0), sub flag 2 cleared. */
void Stg_ground_obj_mode3_end(StgRec *rec) {
    if (rec->fA7 < 0) {
        rec->f08 = 1;
        rec->f09 = 0;
        rec->sub.flags &= 0xFFFD;
    }
}

/* Mode 4 of the ground object (after Stg_ground_obj_take_push_hit returned -1): moves along the push heading f354 at a speed set by
 * the frame count sub.f4 (0, 7, 9, 6, 3, then 0); on the animation's end mode 2 (untethered) or 6 (tethered, f03). A negative
 * Stg_enemy_hit_step byte sends it to mode 5. */
void Stg_ground_obj_mode4_pushed(StgRec *rec) {
    s16 speed; /* s16: as s32 22 lines differ */
    s16 frame; /* s16: as s32 10 lines differ, 256 vs 248 B */

    if (!((s32)((u32)Stg_enemy_hit_step(rec) << 0x18) < 0)) {
        frame = rec->sub.f4 + 1;
        speed = -(frame < 0x1B) & 3;
        rec->sub.f4 = frame;
        if (frame < 0x15) {
            speed = 6;
        }
        if (frame < 0xF) {
            speed = 9;
        }
        if (frame < 9) {
            speed = 7;
        }
        if (frame < 4) {
            speed = 0;
        }
        rec->pos.x = rec->pos.x + ((rsin(*(s32 *)&rec->f354 + 0x800) * speed) >> 0xC);
        rec->pos.z = rec->pos.z + ((rcos(*(s32 *)&rec->f354 + 0x800) * speed) >> 0xC);
        if (rec->fA7 < 0) {
            if (rec->f03 == 0) {
                rec->f08 = 2;
            } else {
                rec->f08 = 6;
            }
            rec->f09 = 0;
        }
    } else {
        rec->f08 = 5;
        rec->f09 = 0;
    }
}

extern u32 St13_ground_obj_mode5_handlers[];

/* Slot 5 of the ground-object state table (the one Stg_ground_obj_init heads, run by f08): runs the sub-state by f09 (entry 3 is Stg_push_step).
 * Runs the state handler of a stage record: calls the function that the table St13_ground_obj_mode5_handlers holds at the record's byte f09 (offset 0x09), with the record as its argument. */
void Stg_ground_obj_mode5_run(StgRec *obj) {
    PS1_FN(StgFn, St13_ground_obj_mode5_handlers[obj->f09])(obj);
}

/* Mode 5 step 0 (the knock-back after a hit, Stg_enemy_hit_step negative): fAC = 0xD with sub flag 8, else 0xA; f74 = 1 (no ground
 * follow in Stg_ground_obj_run), both sub counters cleared; next step. */
void Stg_ground_obj_mode5_start(StgRec *rec) {
    StgSub *sub = &rec->sub;

    if (sub->flags & 8) {
        rec->anim_id = 0xD;
    } else {
        rec->anim_id = 0xA;
    }
    rec->f74 = 1;
    sub->f4 = 0;
    sub->f6 = 0;
    rec->f09++;
}

/* Mode 5 step 1: thrown along f354 (speed 0x38 for 5 frames, 0x18 to frame 8, then 0) with a hop: y - 0x15 a frame for 5 frames (up:
 * negative Y is up), then + 0x15 to frame 8. On the animation's end fAC = 0xB (0xE with sub flag 8), f74 = 0, next step. */
void Stg_ground_obj_mode5_hop_back(StgRec *rec) {
    s16 speed; /* s16: as s32 26 lines differ */
    s32 dy;
    s16 frame; /* s16: as s32 17 lines differ */
    s32 hop_frame;
    s32 step_z;
    u16 next_hop; /* u16: as u32 5 lines differ */

    frame = rec->sub.f4;
    dy = 0;
    speed = -(frame < 9) & 0x18;
    if (frame < 5) {
        speed = 0x38;
    }
    hop_frame = rec->sub.f6; /* read once: rereading f6 at each use is 27 lines off, 280 vs 276 B */
    if (hop_frame < 9) {
        dy = 0x15;
    }
    if (hop_frame < 5) {
        dy = -0x15;
    }
    rec->sub.f4 = frame + 1;
    next_hop = rec->sub.f6 + 1;
    rec->sub.f6 = next_hop;
    rec->pos.x = rec->pos.x + ((rsin(*(s32 *)&rec->f354 + 0x800) * speed) >> 0xC);
    step_z = rcos(*(s32 *)&rec->f354 + 0x800) * speed;
    rec->pos.y = rec->pos.y + dy;
    rec->pos.z = rec->pos.z + (step_z >> 0xC);
    if (rec->fA7 < 0) {
        if (!(rec->sub.flags & 8)) {
            rec->anim_id = 0xB;
        } else {
            rec->anim_id = 0xE;
        }
        rec->f74 = 0;
        rec->f09++;
    }
}

/* Forward drift: pos.x / pos.z move by 5 along the heading word at +0x354 (rsin / rcos). When the animation ends (fA7 < 0):
 * with f6E zero it spawns a kind-5 effect at pos (Pool_take_small_effect) and sets f08 = 7, f09 = 0; otherwise fAC = 0xC, or 0xF
 * with sub flags mask 0x08, sub.f4 = 0 and f09 advances. Twins: st09 Stg_ground_obj_mode5_slide, st1a Stg_ground_obj_mode5_slide. */
void Stg_ground_obj_mode5_slide(StgRec *r) {
    StgSub *sub = &r->sub; /* typed sub-record, two fields (flags, f4) used through it (10-26 rule) */
    StgFx *fx;

    r->pos.x = r->pos.x + ((rsin(*(s32 *)&r->f354 + 0x800) * 5) >> 0xC);
    r->pos.z = r->pos.z + ((rcos(*(s32 *)&r->f354 + 0x800) * 5) >> 0xC);
    if (r->fA7 < 0) {
        if (r->f6E == 0) {
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != 0) {
                fx->flag = 5;
                fx->kind = 0x80;
                fx->f3 = 0x41;
                fx->pos = r->pos;
            }
            r->f08 = 7;
            r->f09 = 0;
            return;
        }
        if (!(sub->flags & 8)) {
            r->anim_id = 0xC;
        } else {
            r->anim_id = 0xF;
        }
        sub->f4 = 0;
        r->f09++;
    }
}

/* Stg_push_step: per-frame step of a stage record (obj) that is pushed along its heading f354, a mode handler reached through the overlay's handler table.
 * The frame counter sub.f4 (step) gives the push distance: 0 below 5, 0x15 below 0xB, 0xA below 0xE, 0 from then on. The counter is incremented, and obj's position x and z
 * move by the push times the sine and cosine (4096 = 1.0) of the heading. When the animation ends (fA7 negative) the mode f08 becomes 2 if f03 is 0, else 6,
 * and f09 is cleared. What the mode values stand for is not known. */
void Stg_push_step(StgRec *obj) {
    s16 step;
    s16 push;

    step = obj->sub.f4;
    push = -(step < 0xE) & 0xA;
    if (step < 0xB) {
        push = 0x15;
    }
    if (step < 5) {
        push = 0;
    }
    obj->sub.f4 = step + 1;
    obj->pos.x = (u16)obj->pos.x + ((rsin(*(s32 *)&obj->f354) * push) >> 0xC);
    obj->pos.z = (u16)obj->pos.z + ((rcos(*(s32 *)&obj->f354) * push) >> 0xC);
    if (obj->fA7 < 0) {
        /* codegen: the mode is stored in each arm (step shared temporary takes another register) */
        if (obj->f03 == 0) {
            obj->f08 = 2;
        } else {
            obj->f08 = 6;
        }
        obj->f09 = 0;
    }
}

extern u32 St13_ground_obj_mode6_handlers[];

/* Mode 6 of the ground object (a walk, toward the home point when tethered): a tethered one (f03) only plays sound 0xA3 for each hit
 * word (+0x368, +0x378) with mask 0x38000000; an untethered one goes to mode 4 on a negative Stg_ground_obj_take_push_hit and to
 * mode 5 on a negative Stg_enemy_hit_step byte. Then runs its f09 step. */
void Stg_ground_obj_mode6_run(StgRec *rec) {
    s32 push;

    if (rec->f03 != 0) {
        if (*(u32 *)((u8 *)rec + 0x368) & 0x38000000) /* PS1-layout: the word over f368 and f36A */ {
            Sound_queue_command_at(0xA3, &rec->pos);
        }
        if (*(u32 *)((u8 *)rec + 0x378) & 0x38000000) /* PS1-layout: the word over f378 and f37A */ {
            Sound_queue_command_at(0xA3, &rec->pos);
        }
    } else {
        push = Stg_ground_obj_take_push_hit(rec);
        if (push != 0) {
            if (push < 0) {
                rec->f08 = 4;
                rec->f09 = 0;
                rec->anim_id = 9;
                rec->sub.f4 = 0;
                rec->sub.flags &= 0xFFFD;
                return;
            }
        /* matching form: the `(s8)` cast (without it: 8 differing lines, 260 -> 256 B) */
        } else if ((s8)Stg_enemy_hit_step(rec) < 0) {
            rec->f08 = 5;
            rec->f09 = 0;
            return;
        }
    }
    PS1_FN(StgFn, St13_ground_obj_mode6_handlers[rec->f09])(rec);
}

/* Mode 6 step 0: a tethered one (f03) turns toward its home point (+0x398, set by Stg_ground_obj_init; up to 0x100); fAC = 6, sub
 * flag 2 set, next step. */
void Stg_ground_obj_mode6_start(StgRec *rec) {
    if (rec->f03 != 0) {
        rec->f56 = (rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)((u8 *)rec + 0x398) /* PS1-layout */, rec->f56, 0x100)) & 0xFFF;
    }
    rec->anim_id = 6;
    rec->sub.flags |= 2;
    rec->f09++;
}

/* The record's tail from the counters at 0x348 to the target position at 0x398/0x39C (PS1-layout: StgRec has only pad bytes there). */
typedef struct {
    StgSub counters;
    u8 pad8[0x48];
    s16 x;          /* 0x50 */
    s16 pad52;
    s16 z;          /* 0x54 */
} SeekTail;
PS1_LAYOUT(SeekTail, 0x56);

/* When f03 != 0 steers f56 as in func_8010FFF8. When fA7 < 0: with f03 != 0, vx = |pos.x - x of
 * the target at +0x398| / d and vz likewise with z (+0x39C), where d is about 6 * rsin (resp.
 * rcos) of f56 + 0x800 taken as a magnitude, each left 0 when d is 0, and the counter f4 = the
 * larger of vx and vz; with f03 == 0, f4 = (the halfword at +0x34A & 0x1F) + 0x1E. Then fAC = 8
 * and f09 += 1. */
void Stg_ground_obj_mode6_set_walk_frames(StgRec *rec) {
    SeekTail *sub;
    /* matching form: s16 `vx` (as s32: 12 differing lines, 612 -> 596 B); s16 `vz` (as s32: 12 differing lines, 612 -> 596 B) */
    s16 vx;
    s16 vz;
    s32 dx;
    s32 dz;
    /* matching form: s16 `d` (as s32: 11 differing lines, 612 -> 596 B); s16 `a` (as s32: 19 differing lines, same size) */
    s16 d;
    s16 a;
    /* matching form: s16 `b` (as s32: 19 differing lines, same size) */
    s16 b;

    sub = (SeekTail *)((u8 *)rec + 0x348); /* PS1-layout */
    if (rec->f03 != 0) {
        rec->f56 = (rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)((u8 *)rec + 0x398) /* PS1-layout */, rec->f56, 0x100)) & 0xFFF;
    }
    if (rec->fA7 < 0) {
        vz = 0;
        if (rec->f03 != 0) {
            vx = 0;
            /* The rsin call is repeated in the condition and in each arm: the repeats reproduce the original call sequence (one shared result changes the code). */
            if ((rsin(rec->f56 + 0x800) * 6) < 0) {
                d = -((rsin(rec->f56 + 0x800) * 6) >> 0xC);
            } else {
                d = (u32)(rsin(rec->f56 + 0x800) * 3) >> 0xB;
            }
            if (d != 0) {
                a = rec->pos.x;
                b = sub->x;
                dx = a - b;
                if (dx < 0) {
                    dx = b - a;
                }
                vx = dx / d;
            }
            /* The rcos call is repeated in the condition and in each arm: the repeats reproduce the original call sequence (one shared result changes the code). */
            if ((rcos(rec->f56 + 0x800) * 6) < 0) {
                d = -((rcos(rec->f56 + 0x800) * 6) >> 0xC);
            } else {
                d = (u32)(rcos(rec->f56 + 0x800) * 3) >> 0xB;
            }
            if (d != 0) {
                a = rec->pos.z;
                b = sub->z;
                dz = a - b;
                if (dz < 0) {
                    dz = b - a;
                }
                vz = dz / d;
            }
            if (vx < vz) {
                sub->counters.f4 = vz;
            } else {
                sub->counters.f4 = vx;
            }
        } else {
            rec->sub.f4 = (STG_GET_BYTE_PAIR_HALF(rec->sub.f2, rec->sub.cnt) & 0x1F) + 0x1E; /* the rand() halfword Stg_ground_obj_run stores */
        }
        rec->anim_id = 8;
        rec->f09 = rec->f09 + 1;
    }
}

/* When f03 == 0 or sub.f4 != 0: pos.x and pos.z advance by (rsin and rcos of f56 + 0x800) * 6 >>
 * 12, and a nonzero sub.f4 is decremented. Then Sound_queue_command_at(0x1B6, &pos) when the byte fA4 is 5
 * or 0x14; and when fA7 < 0 and sub.f4 is 0: fAC = 7, f09 += 1. */
/* FAKEMATCH(D12, D7, edited body): identical arms form the real sub-record address before the calls for the countdown reload (D12, refused 2026-11-02, admitted 2026-11-18; D7 R2 scope 2026-11-11). */
void Stg_ground_obj_mode6_walk(StgRec *r) {
    StgSub *sub;
    /* Widening the countdown to s32 changes 10 lines and shrinks 264 B to 260 B (formlint). */
    s16 t;
    u32 k;

    /* The two arms are identical on purpose: the branch keeps the later sub->f4 reload from being folded into r->sub.f4. */
    if (r->pos.z) {
        sub = &r->sub;
    } else {
        sub = &r->sub;
    }
    if (r->f03 == 0 || (s16)r->sub.f4 != 0) {
        r->pos.x = (u16)r->pos.x + ((rsin(r->f56 + 0x800) * 6) >> 0xC);
        r->pos.z = (u16)r->pos.z + ((rcos(r->f56 + 0x800) * 6) >> 0xC);
        t = sub->f4;
        if (t != 0) {
            sub->f4 = t - 1;
        }
    }
    k = r->fA4;
    if (k == 5 || k == 0x14) {
        Sound_queue_command_at(0x1B6, &r->pos);
    }
    if (r->fA7 < 0 && sub->f4 == 0) {
        r->anim_id = 7;
        r->f09++;
    }
}

/* Mode 6 step 3: on the animation's end goes to mode 2 (the shot sequence), sub flag 2 cleared. */
void Stg_ground_obj_mode6_end(StgRec *rec) {
    if (rec->fA7 < 0) {
        rec->f08 = 2;
        rec->f09 = 0;
        rec->sub.flags &= 0xFFFD;
    }
}

/* Mode 7 of the ground object (after Stg_ground_obj_mode5_slide's defeat): Stage_pickup_drop_first (record, record + 0x180), then hands
 * the record back to its pool (Pool_defer_class20_free, the deferred release). */
void Stg_ground_obj_mode7_release(StgRec *rec) {
    Stage_pickup_drop_first(rec, &rec->f180[0]);
    Pool_defer_class20_free((u8 *)rec);
}

/* Hit step of a stage enemy (rec): when the word at +0x368 has a step (low 24 bits) and a bit of mask 0x38000000, it adds
 * the step to f354.w, takes it from f6E (floor 0) and stores the bearing to +0x370 (Bearing_turn_quadrant) in the f354 word. Past
 * the descriptor's limit (D_80098844 byte 9) or with f6E at 0 it plays sound 0xA2, sets sub.flags 0x10 or 8 by that word's
 * high half and returns -1; else sound 0xA0 and 1. Returns 0 without a step. */
/* FAKEMATCH(ps1-split, D7, edited body): the hit word over f368/f36A/f36B read through PS1_GET_HALF_BYTE_BYTE_WORD and the f354 x/y word through PS1_GET_HALF_PAIR_WORD and PS1_SET_HALF_PAIR_WORD (R1, user 2026-11-19); the StgSubTail view of sub (+0x348) formed before the calls and used after them (D7). The body of st1a's Stg_enemy_hit_step (identical asm). */
s32 Stg_enemy_hit_step(StgRec *rec) {
    StgSubTail *tail;
    u32 hit_word;
    u32 damage;
    s32 hit;
    s32 limit; /* int, not u8: the compare below is signed (slt) */
    s8 ret; /* the callers test the signed byte */

    ret = 0;
    tail = (StgSubTail *)&rec->sub; /* the tail of the record from +0x348 (sub) */
    hit_word = PS1_GET_HALF_BYTE_BYTE_WORD(rec->f368, rec->f36A, rec->f36B);
    damage = hit_word & 0x00FFFFFF; /* the low 24 bits of the hit word */
    limit = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[9]; /* PS1-layout: limit byte at descriptor +9 */
    if (damage != 0 && (hit_word & 0x38000000)) {
        u32 life_left;
        rec->f354.w = (u16)rec->f354.w + damage;
        rec->fB2 = rec->f6E;
        life_left = (u16)rec->f6E - damage;
        rec->f6E = life_left;
        if ((s16)life_left < 0) {
            rec->f6E = 0;
        }
        hit = Bearing_turn_quadrant(&rec->pos, (u8 *)rec + 0x370 /* PS1-layout: Bearing_turn_quadrant's target record starts at f370 (the callee may read past the 4-byte field) */, rec->f56, 0);
        PS1_SET_HALF_PAIR_WORD(rec->f354.x, rec->f354.y, hit);
        rec->f15E = 0x7FFF;
        if (limit < (s32)(u16)rec->f354.w || (ret = 1, rec->f6E == 0)) {
            ret = -1;
            rec->f354.w = 0;
            Sound_queue_command_at(0xA2, &rec->pos);
            if (PS1_GET_HALF_PAIR_WORD(rec->f354.x, rec->f354.y) & 0xFFFF0000) {
                rec->sub.flags |= 0x10;
            } else {
                rec->sub.flags |= 8;
            }
        } else {
            Sound_queue_command_at(0xA0, &rec->pos);
        }
        hit = tail->fC;
        if (hit & 0xFFFF0000) {
            tail->fC = hit + 0x800;
        }
        tail->fC = (u16)tail->fC; /* the word keeps its low half: the high half is cleared */
    }
    return ret;
}

/* Push-hit test of the ground object (modes 3 and 6): a hit in the word at +0x378 with mask 0x38000000 adds its low 24 bits to f35E,
 * takes the push heading f354 from the hit (Bearing_turn_quadrant) and plays sound 0xA3. Past the kind's descriptor byte 0xA (or with mask
 * 0x20000000) it clears f35E and returns -1 (mode 4); else it moves 0x19 along f354 and returns 1. No hit: 0. */
s8 Stg_ground_obj_take_push_hit(StgRec *rec) {
    u32 hit_word;
    u32 push;
    s32 dir;
    s32 angle;
    s32 limit;
    s8 result; /* matching: result stays a signed byte (widening it replaces the return-path sll/sra with a move and shrinks the function from 336 to 332 bytes, even with an explicit return cast) */

    result = 0;
    hit_word = *(u32 *)((u8 *)rec + 0x378) /* PS1-layout */;
    push = hit_word & 0x00FFFFFF; /* the low 24 bits of the word: a step count, not an OT link */
    limit = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[0xA];
    if (push != 0 && (hit_word & 0x38000000)) {
        rec->f35E = rec->f35E + push;
        dir = Bearing_turn_quadrant(&rec->pos, (u8 *)rec + 0x380 /* PS1-layout */, rec->f56, 0);
        *(u32 *)&rec->f354 = dir; /* matching: word stores over the two halfwords at f354, including the later angle-only word store (named halfword stores change eleven listing lines and grow the function from 336 to 356 bytes; replacing just the final clear/store changes five lines and grows it by 4 bytes) */
        if (dir & 0xFFFF0000) {
            *(u32 *)&rec->f354 = dir + 0x800;
        }
        /* (u16) kept: without it 1 differing line (formlint) */
        angle = (u16)rec->f354.x;
        *(u32 *)&rec->f354 = angle;
        if (limit < rec->f35E || (*(u32 *)((u8 *)rec + 0x378) /* PS1-layout */ & 0x20000000)) {
            result = -1;
            rec->f35E = 0;
        } else {
            result = 1;
            rec->pos.x = rec->pos.x + ((rsin(angle + 0x800) * 0x19) >> 12);
            rec->pos.z = rec->pos.z + ((rcos(*(u32 *)&rec->f354 + 0x800) * 0x19) >> 12);
        }
        Sound_queue_command_at(0xA3, &rec->pos);
    }
    return result;
}

extern u32 St13_walker_handlers[];

/* Per-frame step of a stage object of this overlay (mode table St13_walker_handlers): copies the position, fixed-point position and rotation to their
 * "previous" slots, remembers the animation number (fAC into fAD), runs the mode handler St13_walker_handlers[mode] (byte +8), then ticks the animation
 * (Actor_anim_tick_b) once the byte +0xB is nonzero (the first frame only sets it to 1). With bit 1 of the flag byte set it queues a record for
 * the draw pass (Shadow_queue_actor, 0x30, 0x200); except in mode 7 it queues a hit test (Hit_queue_test); in mode 1 it copies the position to +0x35C and lowers
 * the second halfword of that copy (+0x35E) by 0x1E. The word at +0x354 is cleared last. `ext` is the group at +0x348. The object is not known, so the function
 * keeps its address name.
 * The walker's per-frame wrapper (the one entry of its kind table): runs its eight-entry state table St13_walker_handlers (slot 0 Stg_walker_init, slot 1 Stg_walker_step, slot 4 Stg_intro_step). */
void Stg_walker_run(ObjHdr *h) {
    StgRec *obj = (StgRec *)h; /* table handler type */
    u8 *ext;

    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    obj->prev_anim_id = obj->anim_id;
    PS1_FN(StgFn, St13_walker_handlers[obj->f08])(obj);
    ext = (u8 *)obj + 0x348; /* PS1-layout */
    if (obj->f0B != 0) {
        Actor_anim_tick_b(obj);
    } else {
        obj->f0B = obj->f0B + 1;
    }
    if (obj->f00 & 2) {
        Shadow_queue_actor((u8 *)obj, 0x30, 0x200, 0);
    }
    if (obj->f08 != 7) {
        Hit_queue_test((u8 *)obj, 2, -1, 0);
    }
    if (obj->f08 == 1) {
        *(StgPos *)(ext + 0x14) = ((StgMove *)obj)->pos; /* PS1-layout */
        *(u16 *)(ext + 0x16) = *(u16 *)(ext + 0x16) - 0x1E; /* PS1-layout */
    }
    *(s32 *)(ext + 0xC) = 0; /* PS1-layout */
}

extern u8 St13_walker_reach_box[];
extern u8 St13_walker_ground_probe_vector[];
extern u16 St13_walker_scales[];

/* Sets f54, f56, f58 = 0, f64 = 0x40, sets mask 0x02 in f00, Table_lookup_entry_stage(r, 0); f15E = 0x4210;
 * f15C and the halfwords at +0x15A and f158 = St13_walker_scales[(s8) f0E]; f78, f10 = the addresses
 * St13_walker_ground_probe_vector, St13_walker_reach_box; pos.y = Record_height_probe(r), f20 = y << 16, pos copied to the StgPos at
 * +0x36C; a run of fields zeroed (f08, f09, state, sub.flags among them) and the word at +0x350 =
 * 0x7FFFFFFF. Then by f03: 1 gives Actor_anim_select_yaw_pose(r, 3, 0) and f08 = 3; 2 gives Actor_anim_select_yaw_pose(r, 2,
 * 0), f08 = 7 and mask 0x02 cleared in f00; any other value gives Actor_anim_select_yaw_pose(r, 1, 0) and f08 =
 * 1.
 * Slot 0 of the walking object's two-entry handler table St13_walker_handlers. */
void Stg_walker_init(StgRec *rec) {
    u32 col;
    s32 y;

    rec->rot_x = 0;
    rec->f56 = 0;
    rec->rot_z = 0;
    rec->f64 = 0x40;
    rec->f00 |= 2;
    Table_lookup_entry_stage((u8 *)rec, 0);
    col = St13_walker_scales[(s8)rec->f0E];
    rec->f15E = 0x4210;
    rec->f78 = (s32)PS1_A(St13_walker_ground_probe_vector);
    rec->f15C = col;
    *(u16 *)((u8 *)rec + 0x15A) = col; /* PS1-layout */
    *(u16 *)&rec->scale_xy = col;
    y = Record_height_probe((u8 *)rec);
    rec->pos.y = y;
    rec->f20 = (u32)y << 16;
    *(StgPos *)((u8 *)rec + 0x36C) = rec->pos; /* PS1-layout */
    rec->f10 = (s32)PS1_A(St13_walker_reach_box);
    rec->f6E = 0;
    rec->fB0 = 0;
    rec->fB2 = 0;
    rec->vel_x = 0;
    rec->vel_y = 0;
    rec->vel_z = 0;
    rec->f74 = 0;
    rec->f0E = 0;
    rec->f0F = 0;
    rec->f08 = 0;
    rec->f09 = 0;
    rec->state = 0;
    rec->f0B = 0;
    rec->sub.flags = 0;
    *(u32 *)((u8 *)rec + 0x350) = 0x7FFFFFFF; /* PS1-layout */
    /* Word stores clear the two halves of f354: four halfword assignments change 6 listing lines and grow this function from 384 to 392 bytes. */
    *(u32 *)&rec->f354 = 0;
    STG_SET_HALF_PAIR(rec->f354.z, rec->f354.w, 0, 0);
    switch (rec->f03) {
    case 0: /* a case label shared with default: the original tests t < 2 after t == 1 */
    default:
        Actor_anim_select_yaw_pose((u8 *)rec, 1, 0);
        rec->f08 = 1;
        return;
    case 1:
        Actor_anim_select_yaw_pose((u8 *)rec, 3, 0);
        rec->f08 = 3;
        return;
    case 2:
        Actor_anim_select_yaw_pose((u8 *)rec, 2, 0);
        rec->f08 = 7;
        rec->f00 &= 0xFD;
        return;
    }
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St13_defer_record_3C0_free_09F0(StgRec *rec) {
    Pool_defer_class20_free((u8 *)rec);
}
