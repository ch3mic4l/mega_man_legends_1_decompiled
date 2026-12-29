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
extern u8 D_800B526D[]; /* an array here (one shared address register); main_gate_scenes.c and title_sequence.c read it as a byte */
extern u8 St1a_watch_spawn_pairs[];
extern u8 St1a_watch_first_spawn_id;
extern u32 St1a_watch_lists_by_stage[];
void Stg_watch_update(StgRec *);

/* Game_stage seen as a member of a one-byte record (PS1-layout), as in st09's Stg_watch_init (the same function): a member access is reloaded after the stores below,
 * a plain read of the scalar is kept in a register from the first use */
typedef struct { s8 v; } Stage1;
PS1_LAYOUT(Stage1, 1);

/* The Stg_watch_init family (same asm, tools/families.py --extent; m7-extfam1 r1): also st13. */
/* Init: f00 = 1, the bytes at +0x1C and +0x1D = -1, the word at +0x14 = the word at index
 * D_800C1B61[0] of the table St1a_watch_lists_by_stage[Game_stage byte] (an address, followed with PS1_P), the
 * word at +0x18 = 0, St1a_watch_spawn_pairs = -1 (as s8), St1a_watch_first_spawn_id = 0xFF. Then a switch on the Game_stage
 * byte calls Sce_flag_clear with 0x630 (0), 0x610 (9 and 14), 0x620 (19), 0x609 (20), 0x605 (26) or
 * 0x604 (29); other stages call nothing. Last: f08 = 1, Stg_watch_update(rec). */
void Stg_watch_init(StgRec *record) {
    /* PS1-layout: the word at 0x18 and the bytes 0x1C and 0x1D of the record; the -1 stores are s8 so that they stay apart from the 0xFF below (u8 shares one register) */
    record->f00 = 1;
    *((s8 *)record + 0x1D) = -1;
    *((s8 *)record + 0x1C) = -1;
    *(u32 *)&record->pos = PS1_P(u32, St1a_watch_lists_by_stage[((Stage1 *)&Game_stage)->v])[D_800C1B61[0]];
    STG_SET_HALF_PAIR(record->pos.z, record->pos.w, 0, 0);
    *(s8 *)St1a_watch_spawn_pairs = -1;
    St1a_watch_first_spawn_id = 0xFF;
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
    record->f08 = 1;
    Stg_watch_update(record);
}

/* MATCHING since m7-fableswarm1 (FUNCTIONAL before); its functest is kept (src/pc/functest/st00_Stg_watch_update.c, its seventh unit). */
extern u32 Pool_class20_in_use, Pool_class60_in_use, Pool_classE0_in_use;
extern u32 Pool_class40_in_use[];
extern u32 St1a_watch_previous_pool_40, St1a_watch_previous_pool_20, St1a_watch_previous_pool_60, St1a_watch_previous_pool_e0;

/* The same function as st00's Stg_watch_update, st13's Stg_watch_update, st1d's Stg_watch_update and st09's Stg_watch_update (identical asm under masking of the relocations; include/ovl/stgwatch.h). Walks the record's watch list (StgWatchArea `list`, the word +0x14; entries StgWatch up to the one whose first halfword is -1) with the pairs of bytes St1a_watch_spawn_pairs
 * (a slot number of the entry's targets, a code; the list ends at a code of 0xFF, the first code is St1a_watch_first_spawn_id, which is 0xFF for an empty list):
 *   - an entry whose key is the area's `key` (the record's signed byte +0x1C): for each pair whose code names one of the four pad classes and whose bit changed
 *     (set in the copy and different now: the bit 31 - (code & 0x1F)), the flag number at +0x14 of the entry's target record `slot` is set (Sce_flag_set);
 *   - another entry, when the player's cell is inside its box ((x >> 9) - x0 below w, same for z): the area's `current` (the record's word +0x18) = the entry's address and
 *     its byte +8 = 2 and, unless byte +0x1C is -1 or St1a_watch_first_spawn_id is 0xFF, for each pair of a class: the object Nearobj_lookup_id(code) is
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
                    if (key != -1 && (slot = St1a_watch_spawn_pairs, St1a_watch_first_spawn_id != 0xFF)) {
                        code = slot + 1; /* PS1-layout: a pair is two bytes (slot, code); `code` walks the code bytes */
                        do {
                            switch (Pool_class_of_id(*code)) {
                            case 0x20: {
                                StgRec *object = (StgRec *)Nearobj_lookup_id(*code);

                                work_b = (Pool_class20_in_use ^ St1a_watch_previous_pool_20) & St1a_watch_previous_pool_20;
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

                                work_b = (Pool_class40_in_use[0] ^ St1a_watch_previous_pool_40) & St1a_watch_previous_pool_40;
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

                                work_b = (Pool_class60_in_use ^ St1a_watch_previous_pool_60) & St1a_watch_previous_pool_60;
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

                                work_b = (Pool_classE0_in_use ^ St1a_watch_previous_pool_e0) & St1a_watch_previous_pool_e0;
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
            } else if (slot = St1a_watch_spawn_pairs, St1a_watch_first_spawn_id != 0xFF) {
                code = slot + 1; /* PS1-layout: as above */
                do {
                    switch (Pool_class_of_id(*code)) {
                    case 0x20:
                        work_b = (Pool_class20_in_use ^ St1a_watch_previous_pool_20) & St1a_watch_previous_pool_20;
                        work_a = *code & 0x1F;
                        if ((work_b & ((1u << 31) >> work_a)) != 0) {
                            Sce_flag_set(*(u32 *)(PS1_P(u8, ent->targets) + (s8)*slot * 24 + 0x14));
                        }
                        code += 2;
                        break;
                    case 0x40:
                        work_b = (Pool_class40_in_use[0] ^ St1a_watch_previous_pool_40) & St1a_watch_previous_pool_40;
                        work_a = *code & 0x1F;
                        if ((work_b & ((1u << 31) >> work_a)) != 0) {
                            Sce_flag_set(*(u32 *)(PS1_P(u8, ent->targets) + (s8)*slot * 24 + 0x14));
                        }
                        code += 2;
                        break;
                    case 0x60:
                        work_b = (Pool_class60_in_use ^ St1a_watch_previous_pool_60) & St1a_watch_previous_pool_60;
                        work_a = *code & 0x1F;
                        if ((work_b & ((1u << 31) >> work_a)) != 0) {
                            Sce_flag_set(*(u32 *)(PS1_P(u8, ent->targets) + (s8)*slot * 24 + 0x14));
                        }
                        code += 2;
                        break;
                    case 0xE0:
                        work_b = (Pool_classE0_in_use ^ St1a_watch_previous_pool_e0) & St1a_watch_previous_pool_e0;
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
    St1a_watch_previous_pool_20 = Pool_class20_in_use;
    St1a_watch_previous_pool_40 = Pool_class40_in_use[0];
    St1a_watch_previous_pool_60 = Pool_class60_in_use;
    St1a_watch_previous_pool_e0 = Pool_classE0_in_use;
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
/* Spawns objects from the list the word at +0x18 points to (hdr = that address, entries from
 * hdr->list, until an entry with id == -1). For each entry with Sce_flag_test(flag) == 0, by cls:
 * 0x20 allocates with Pool_take_class20_actor, 0x40 with Pool_take_class40_actor, 0x60 with Pool_take_class60_actor, 0xE0 with
 * Pool_take_classE0_object; other classes are skipped. A non-NULL object is filled from the entry (which
 * fields depends on the class) and the pair (entry index, the object's byte +1) is appended at
 * St1a_watch_spawn_pairs. After the loop: the next pair slot gets -1 and 0xFF, the byte at +0x1C =
 * (u8)hdr->h2, the byte at +0x1D = (u8)hdr->h0, f08 = 1.
 * Slot 2 of the watch record's state table St1a_watch_handlers (indexed by f08; slot 1 Stg_watch_update). */
void Stg_watch_spawn_list(StgRec *record) {
    s32 i = 0;
    StgWatchArea *w = (StgWatchArea *)((u8 *)record + 0x14); /* PS1-layout */
    StgSpawnHdr *hdr = PS1_P(StgSpawnHdr, w->current);
    StgSpawnEnt *e = PS1_P(StgSpawnEnt, hdr->list);
    u8 *pair = St1a_watch_spawn_pairs;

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
    ((u8 *)w)[8] = hdr->h2; /* PS1-layout: record +0x1C: the byte at the start of f1C */
    PS1_ORDER();
    ((u8 *)w)[9] = hdr->h0; /* PS1-layout: record +0x1D: a byte inside f1C */
    record->f08 = 1;
}

/* Step of the kind-0x26 quad actor (St1a_pool_E0_handlers[0x26]): runs its f08 state from St1a_kind_26_quad_actor_states (0 is
 * MainGate_init_quad_actor_transform) with the scene work and the halfwords at +0x48, then
 * MainGate_apply_actor_scale_and_rotation. Same family as MainGate_step_kind_31_vertical_effect. */
void MainGate_step_kind_26_quad_actor(ObjHdr *h) {
    StgRec *record = (StgRec *)h;
    void *sub;

    sub = (u8 *)record + 0x48; /* PS1-layout: the halfword group at f48, wider than that one field */
    PS1_FN(StgFnArgs, St1a_kind_26_quad_actor_states[record->f08])(record, D_800C4C48, sub);
    MainGate_apply_actor_scale_and_rotation(record, sub);
}

/* Four-halfword state passed from actor +0x48 by MainGate_step_kind_26_quad_actor. */
typedef struct {
    s16 f00;
    s16 scale_y;
    s16 angle_y;
    s16 angle_z;
} MainGateQuadTransform;
PS1_LAYOUT(MainGateQuadTransform, 8);

/* Selects the actor variant, initializes shade and transform, and
 * advances to the next state. The variant selects the Z angle. */
void MainGate_init_quad_actor_transform(StgRec *actor, void *unused, void *sub_data) {
    MainGateQuadTransform *transform = sub_data;

    actor->f00 |= 6;
    Table_lookup_entry_stage((u8 *)actor, &actor->f03);
    actor->f40 = 0x808080;
    transform->f00 = 0;
    transform->scale_y = 0x1000;
    transform->angle_y = 0;
    transform->angle_z = St1a_quad_actor_variant_z_angles[actor->f03];
    actor->f09 = 0;
    actor->f08 = actor->f08 + 1;
}

/* Calls St1a_quad_actor_subtypes[f3](fx, partner_data, sub_data). */
void Stg_dispatch_subtype(StgRec *h, void *partner_data, void *sub_data) {
    StgFx *fx = (StgFx *)h;
    PS1_FN(StgFxFnArgs, St1a_quad_actor_subtypes[fx->f3])(fx, partner_data, sub_data);
}

/* Stage object step with a partner record and a sub-record (caller not visible in C): waits for the partner to reach f09 6 / f10 0x3C, ramps the sub-record's third halfword up by 0xA to 0x500, waits for f09 0xD / f10 0x14, ramps it back down to 0, then idles (state f09 0 to 4). */
void MainGate_step_quad_actor_angle_y_cues(StgFx *fx, void *partner_h, void *sub_h) {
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

/* Sibling of MainGate_step_quad_actor_angle_y_cues / MainGate_shrink_quad_scale_y_on_cue_06_0E (same four-state switch on f09 over a partner record and a sub-record halfword); the constants differ, see the body. */
void MainGate_turn_quad_angle_y_on_cues_06_0D(StgFx *fx, void *partner_h, void *sub_h) {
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

void MainGate_draw_timed_red_quad(StgRec *obj, StgRec *partner);
/* Handler of a stage object with a partner record and a sub-record (caller not visible in C): f09 0 waits for the partner's f09 to be 3, runs MainGate_draw_timed_red_quad
 * while the partner's f10 is within 5..0x35 and advances f09 when f10 reaches 0x3F; f09 1 counts the halfword at sub[3] up by 0x10 and advances f09 at 0x400. */
void MainGate_step_timed_red_quad_and_ramp(StgFx *obj, void *partner_h, void *sub_h) {
    StgRec *partner = (StgRec *)partner_h;
    s16 *sub = (s16 *)sub_h;

    switch (obj->f09) {
    case 0:
        if (partner->f09 == 3) {
            if (((u32)partner->f10 - 5u) < 0x31) {
                MainGate_draw_timed_red_quad((StgRec *)obj, partner);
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

/* Same shape as MainGate_step_quad_actor_angle_y_cues on the sub-record's second halfword: partner f09 6 / f10 0xE spawns MainGate_spawn_kind_1C_effect, the halfword falls by 0x400 to 0x800, then partner f10 0x1E, then falls by 0x80 to 0. */
void MainGate_shrink_quad_scale_y_on_cue_06_0E(StgFx *fx, void *partner_h, void *sub_h) {
    StgRec *partner = (StgRec *)partner_h;
    s16 *sub = (s16 *)sub_h;

    switch (fx->f09) {
    case 0:
        if ((partner->f09 == 6) && (partner->f10 == 0xE)) {
            MainGate_spawn_kind_1C_effect((StgRec *)fx);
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

/* Sibling of MainGate_step_quad_actor_angle_y_cues / MainGate_shrink_quad_scale_y_on_cue_06_0E (same four-state switch on f09 over a partner record and a sub-record halfword); the constants differ, see the body. */
void MainGate_shrink_quad_scale_y_on_cue_06_0A(StgFx *fx, void *partner_h, void *sub_h) {
    StgRec *partner = (StgRec *)partner_h;
    s16 *sub = (s16 *)sub_h;

    switch (fx->f09) {
    case 0:
        if ((partner->f09 == 6) && (partner->f10 == 0xA)) {
            MainGate_spawn_kind_1C_effect((StgRec *)fx);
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

/* Sibling of MainGate_step_quad_actor_angle_y_cues / MainGate_shrink_quad_scale_y_on_cue_06_0E (same four-state switch on f09 over a partner record and a sub-record halfword); the constants differ, see the body. */
void MainGate_shrink_quad_scale_y_on_cue_05_08(StgFx *fx, void *partner_h, void *sub_h) {
    StgRec *partner = (StgRec *)partner_h;
    s16 *sub = (s16 *)sub_h;

    switch (fx->f09) {
    case 0:
        if ((partner->f09 == 5) && (partner->f10 == 8)) {
            MainGate_spawn_kind_1C_effect((StgRec *)fx);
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

/* Sibling of MainGate_step_quad_actor_angle_y_cues / MainGate_shrink_quad_scale_y_on_cue_06_0E (same four-state switch on f09 over a partner record and a sub-record halfword); the constants differ, see the body. */
void MainGate_step_quad_actor_6_scale_y_cues(StgFx *fx, void *partner_h, void *sub_h) {
    StgRec *partner = (StgRec *)partner_h;
    s16 *sub = (s16 *)sub_h;

    switch (fx->f09) {
    case 0:
        if ((partner->f09 == 6) && (partner->f10 == 0xC)) {
            MainGate_spawn_kind_1C_effect((StgRec *)fx);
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
 * MainGate_spawn_kind_1C_effect(fx) and f09++. Case 1: sub[1] -= 0x400; when it == 0x800: f09++. Case 2: when the
 * partner's f09 == 6 and its f10 == 0x1E: f09++. Case 3: sub[1] -= 0x80; when it == 0: f09++.
 * Case 4: nothing. */
void MainGate_step_quad_actor_7_scale_y_cues(StgFx *fx, void *h1, void *h2) {
    StgRec *partner = (StgRec *)h1;
    s16 *sub = (s16 *)h2;

    switch (fx->f09) {
    case 0:
        if ((partner->f09 == 6) && (partner->f10 == 8)) {
            MainGate_spawn_kind_1C_effect((StgRec *)fx);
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

/* Same as MainGate_step_quad_actor_7_scale_y_cues except that case 0 waits for the partner's f09 == 4 (not 6) with f10
 * == 8: switch on fx f09 (sub is a s16 array). Case 1: sub[1] -= 0x400; when it == 0x800: f09++.
 * Case 2: when the partner's f09 == 6 and its f10 == 0x1E: f09++. Case 3: sub[1] -= 0x80; when
 * it == 0: f09++. Case 4: nothing. */
void MainGate_step_quad_actor_8_scale_y_cues(StgFx *fx, void *h1, void *h2) {
    StgRec *partner = (StgRec *)h1;
    s16 *sub = (s16 *)h2;

    switch (fx->f09) {
    case 0:
        if ((partner->f09 == 4) && (partner->f10 == 8)) {
            MainGate_spawn_kind_1C_effect((StgRec *)fx);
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
void MainGate_apply_actor_scale_and_rotation(StgRec *record, s16 *sub) {
    VECTOR scale;
    MATRIX *matrix;

    STG_SET_HALF_PAIR(record->pos.z, record->pos.w, 0x1000, 0);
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

u32 *Effect_take_sprite_primitive(void);

/* Draws a textured red quad at the actor's position. The linked
 * record's age ramps the colour up, holds it and ramps it down. */
void MainGate_draw_timed_red_quad(StgRec *actor, StgRec *linked) {
    u32 age = ((u32)linked->f10 - 5) & 255;
    StgPos *position = &actor->f38;
    u32 *packet;

    PC_HOOK(key_part, 0);
    packet = Effect_take_sprite_primitive();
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

/* fx = Pool_take_small_effect(); when non-NULL: flag = 1, kind = 0x1C, f3 = 0, f0C = rec f01, f0D = rec
 * f03. */
void MainGate_spawn_kind_1C_effect(StgRec *record) {
    StgFx *spawned;

    spawned = (StgFx *)Pool_take_small_effect();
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
void Stg_object_matrix_step(ObjHdr *header) {
    StgRec *record = (StgRec *)header;
    VECTOR scale;
    SVECTOR rotation;
    SVECTOR position;
    StgRec *anchor;
    s32 substate;

    switch (record->f08) {
    case 0:
        record->f00 |= 6;
        Table_lookup_entry_stage((u8 *)record, &record->f03);
        record->f40 = 0x808080;
        record->f08++;
        /* fallthrough */
    case 1:
        substate = record->f09;
        if (substate == 0) {
            anchor = (StgRec *)Nearobj_lookup_id(*(u8 *)&record->f0C); /* unsigned load (lbu) of the s8 field */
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


void Stg_spawn_pass(void);
extern u32 St1a_squash_object_states[];

/*
 * Per-frame step of a stage object (the same code as st13's Stg_obj_squash_run, identical asm) with a state table St1a_squash_object_states (indexed by the byte at +0x08). When the byte at +0x03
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
    PS1_FN(StgFn, St1a_squash_object_states[obj->f08])(obj);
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


/* Slot 0 of the squash object's state table St1a_squash_object_states: f00 |= 2; f08++. */
void Stg_obj_squash_init(StgRec *record) {
    record->f00 |= 2;
    record->f08++;
}

/* When Sce_flag_test(0x7B1) != 0 and the word at +0x44 equals Map_cell_tile(player pos): f08 = 2,
 * f0B = 0x10, Sce_flag_set(0x7B2), Sound_queue_command_at(0x105, &f38). */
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

/* Sets the matrix words at +0x18, +0x20, +0x28 to 0x1000 and +0x1C, +0x24 to 0, then the halfword
 * at +0x18 = (u32)f0B << 8, RotMatrixY((s32)f0C << 10) on the matrix at +0x18, and f0B -= 1. When
 * f0B is then 0: f08 += 1, f00 &= 0xFD, Sound_queue_command(0x185, 0, 0), Sce_flag_clear(0x7B2), and the
 * node of the STAGE_IDX record indexed by the word at +0x44 is set to the word at +0x30. */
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

/* When Sce_flag_test(0x7B0) != 0: only if Sce_flag_test(0x7B1) == 0 does the setup run. Otherwise
 * (0x7B0 clear): the setup runs when the word at +0x44 != Map_cell_tile(Player_work_pos), followed by
 * Sce_flag_clear(0x7B1). Setup: f0B = 0x10; the matrix words at +0x18, +0x20, +0x28 = 0x1000, +0x1C
 * and +0x24 = 0, then the halfword at +0x18 = 0; f08 = (u8)(f08 + 1); RotMatrixY((s32)f0C << 10)
 * on the matrix at +0x18; f00 |= 2; Sce_flag_set(0x7B2); Sound_queue_command_at(0x106, &f38). */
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

/* f0B -= 1; when it is 0: f08++, Sound_queue_command(0x186, 0, 0), Sce_flag_clear(0x7B2). Always
 * after that: the matrix words at +0x18, +0x20, +0x28 = 0x1000 and +0x1C, +0x24 = 0, the halfword at
 * +0x18 = (u32)(0x10 - f0B) << 8, RotMatrixY((s32)f0C << 10) on the matrix at +0x18. */
void Stg_obj_regrow_x(StgRec *record) {
    record->f0B = record->f0B - 1;
    if (record->f0B == 0) {
        record->f08++;
        Sound_queue_command(0x186, 0, 0);
        Sce_flag_clear(0x7B2U);
    }
    /* word stores into the matrix at +0x18 (diagonal 0x1000), then the first halfword rewritten: kept as the original does */
    STG_SET_HALF_PAIR(record->pos.z, record->pos.w, 0x1000, 0);
    record->f20 = 0x1000;
    record->f28 = 0x1000;
    *(u32 *)((u8 *)record + 0x1C) = 0; /* PS1-layout: kept raw (StgRec.f1C is s32 vs original u32 cast) */
    record->f24 = 0;
    record->pos.z = (u32)(0x10 - record->f0B) << 8;
    RotMatrixY((u32)(s32)record->f0C << 0xA, (MATRIX *)((u8 *)record + 0x18) /* PS1-layout */);
}

/* The node of the STAGE_IDX record indexed by the word at +0x44 is set to the word at +0x2C; f08 =
 * 0. */
void Stg_tile_trigger_restore_node(StgRec *door) {
    /* PS1-layout: the words at 0x2C and 0x44 of the record */
    s32 *record_words = (s32 *)door;

    ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[record_words[17]].node = record_words[11];
    door->f08 = 0;
}

extern StgSpawnMap St1a_spawn_maps[];
extern StgSpawnTurn St1a_spawn_turn_offsets[]; /* unsized: the code indexes it by the kind byte's low nibble without a bound (game data uses 0..3) */
extern u8 D_800C1B8E[];

/* Run by Stg_obj_squash_run when its object's f03 is 0xFF. When St1a_spawn_maps has an entry for Game_stage[0] / [1], walks the scratchpad tile window and,
 * for each tile whose node key a row of that entry's spawn list matches, makes two class-0x2F objects (Pool_take_classE0_object) at the tile's IDX position
 * plus the row's offsets and the turn's offsets (St1a_spawn_turn_offsets), turned f0C quarters about Y. D_800C1B8E counts the matched rows (the count goes into f0D).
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
    for (map = 0; St1a_spawn_maps[map].stage != 0xFF; map++) {
        if (Game_stage[0] == St1a_spawn_maps[map].stage && Game_stage[1] == St1a_spawn_maps[map].entry) {
            rows = St1a_spawn_maps[map].rows;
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
                                    Table_lookup_entry_stage((u8 *)obj, &obj->f03);
                                    obj->f0C = PS1_P(StgSpawnRow, rows)[row].kind[which] & 0xF;
                                    obj->f0D = count;
                                    tile_pos = IDX_TILES[tile_index].tile.pos;
                                    obj->f38.x = IDX_TILES[tile_index].rec.a + PS1_P(StgSpawnRow, rows)[row].dx + St1a_spawn_turn_offsets[obj->f0C].dx;
                                    obj->f38.z = St1a_spawn_turn_offsets[obj->f0C].dz + (IDX_TILES[tile_index].rec.c + PS1_P(StgSpawnRow, rows)[row].dz);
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

/* Runs the vertical effect's current state, then applies its yaw matrix. */
void MainGate_step_kind_31_vertical_effect(ObjHdr *header) {
    StgRec *record = (StgRec *)header;
    void *sub;

    sub = &record->vel_z;
    PS1_FN(StgFnArgs, St1a_kind_31_vertical_effect_states[record->f08])(record, D_800C4C48, sub);
    MainGate_apply_effect_yaw(record, sub);
}

/* Initializes the kind 0x31 effect's graphics, colour and phase.
 * Variant zero starts with a vertical offset of 0x100. */
void MainGate_init_kind_31_vertical_effect(StgRec *actor, void *unused_scene, void *unused_subrecord) {
    actor->f00 |= 6;
    Table_lookup_entry_stage((u8 *)actor, NULL);
    actor->f40 = 0x808080;
    if (actor->f03 == 0) {
        actor->f38.y = 0x100;
    }
    actor->f09 = 0;
    actor->f08 = actor->f08 + 1;
}

/* Calls St1a_kind_31_vertical_effect_subtypes[f3](fx, scene_data, sub_data). */
void Stg_dispatch_subtype_b(StgRec *h, void *scene_data, void *sub_data) {
    StgFx *fx = (StgFx *)h;
    PS1_FN(StgFxFnArgs, St1a_kind_31_vertical_effect_subtypes[fx->f3])(fx, scene_data, sub_data);
}

/* Starts lowering on cue 0x19, frame 5.
 * Stops once the vertical offset reaches zero. */
void MainGate_lower_kind_31_effect_on_cue_19(StgFx *effect, void *scene_data, void *unused_data) { /* a StgFxFnArgs handler: the third argument is not used */
    StgRec *scene = (StgRec *)scene_data;
    u8 state = effect->f09; /* a u8 local: as a u32 or an s32, 7 differing lines, size 128 -> 124 B (formlint) */

    switch (state) {
    case 0:
        if (scene->f09 == 0x19 && scene->f10 == 5) {
            effect->f09 = state + 1;
        }
        break;
    case 1:
        effect->pos.y -= 0x20;
        if (effect->pos.y == 0) {
            effect->f09 = effect->f09 + 1;
        }
        break;
    case 2: /* the state both earlier states lead to: nothing to do */
        break;
    }
}

/* Starts rising on cue 4, frame 0x55.
 * Stops after the vertical offset reaches 0x100. */
void MainGate_raise_kind_31_effect_on_cue_04(StgFx *effect, void *scene_data, void *unused_data) { /* a StgFxFnArgs handler: the third argument is not used */
    StgRec *scene = (StgRec *)scene_data; /* the scene record the dispatcher Stg_dispatch_subtype_b passes on */
    s32 state = effect->f09;

    switch (state) {
    case 0:
        if (scene->f09 == 4 && scene->f10 == 0x55) {
            effect->f09++;
        }
        break;
    case 1:
        effect->pos.y += 8;
        if (effect->pos.y == 0x100) {
            effect->f09++;
        }
        break;
    case 2:
        break;
    }
}

/* Builds the object's rotation matrix at +0x18 (identity scaled by 0x1000 on every axis,
 * i.e. unscaled), then turns it about Y by the signed byte f0C << 6. Called by
 * MainGate_step_kind_31_vertical_effect after the state handler; the second parameter is not used. */
void MainGate_apply_effect_yaw(void *h, void *unused) {
    StgRec *rec = (StgRec *)h;
    MATRIX *m = (MATRIX *)((u8 *)rec + 0x18); /* PS1-layout */
    VECTOR scale;

    STG_SET_HALF_PAIR(rec->pos.z, rec->pos.w, 0x1000, 0);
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

/* Runs the tile pair's current state and updates its matrix.
 * Applies the camera-facing shading test when requested. */
void MainGate_step_kind_36_tile_pair(ObjHdr *header) {
    StgRec *record = (StgRec *)header;
    PS1_FN(StgFn, St1a_kind_36_tile_pair_states[record->f08])(record);
    MainGate_set_companion_scale_and_yaw(record);
    if ((s8)record->f0F != 0) {
        MainGate_shade_tile_companion(record);
    }
}

/* Calls St1a_kind_36_tile_pair_init_subtypes[f3](fx). */
void Stg_dispatch_subtype_c(StgRec *h) {
    StgFx *fx = (StgFx *)h;
    PS1_FN(StgFxFn, St1a_kind_36_tile_pair_init_subtypes[fx->f3])(fx);
}

/* The word at +0x44 = 0. When Sce_flag_test(0x5A) != 0: Stage_idx_swap_node(Map_cell_tile(St1a_key_shutter_0_tile_point),
 * 0x10060200) and the same with St1a_key_shutter_0_tile_point + 0x28 and 0x10060300, f08 = 2, return. Otherwise:
 * MainGate_init_kind_36_common(rec), f0C = 0, f0D = 0, f0F = 1, MainGate_spawn_companion_kind_36(rec). */
void Stg_init_tile_pair_flag_5A(StgFx *h) {
    STG_SET_HALF_PAIR(((StgRec *)h)->vel_x, ((StgRec *)h)->vel_y, 0, 0);
    if (Sce_flag_test(0x5AU) != 0) {
        Stage_idx_swap_node(Map_cell_tile((s16 *)St1a_key_shutter_0_tile_point), 0x10060200);
        Stage_idx_swap_node(Map_cell_tile((s16 *)(St1a_key_shutter_0_tile_point + 0x28)), 0x10060300);
        ((StgRec *)h)->f08 = 2;
        return;
    }
    MainGate_init_kind_36_common((StgRec *)h);
    ((StgRec *)h)->f0C = 0;
    ((StgRec *)h)->f0D = 0;
    ((StgRec *)h)->f0F = 1;
    MainGate_spawn_companion_kind_36((StgRec *)h);
}

/* The word at +0x44 = 0. When Sce_flag_test(0x5B) != 0: Stage_idx_swap_node(Map_cell_tile(St1a_key_shutter_1_tile_point),
 * 0x10060200) and the same with St1a_key_shutter_1_tile_point + 0x28 and 0x10060300, f08 = 2, return. Otherwise:
 * MainGate_init_kind_36_common(rec), f0C = 0, f0D = 0, f0F = 1, MainGate_spawn_companion_kind_36(rec). */
void Stg_init_tile_pair_flag_5B(StgFx *h) {
    STG_SET_HALF_PAIR(((StgRec *)h)->vel_x, ((StgRec *)h)->vel_y, 0, 0);
    if (Sce_flag_test(0x5BU) != 0) {
        Stage_idx_swap_node(Map_cell_tile((s16 *)St1a_key_shutter_1_tile_point), 0x10060200);
        Stage_idx_swap_node(Map_cell_tile((s16 *)(St1a_key_shutter_1_tile_point + 0x28)), 0x10060300);
        ((StgRec *)h)->f08 = 2;
        return;
    }
    MainGate_init_kind_36_common((StgRec *)h);
    ((StgRec *)h)->f0C = 0;
    ((StgRec *)h)->f0D = 0;
    ((StgRec *)h)->f0F = 1;
    MainGate_spawn_companion_kind_36((StgRec *)h);
}

/* The word at +0x44 = 0. When Sce_flag_test(0x5C) != 0: Stage_idx_swap_node(Map_cell_tile(St1a_key_shutter_2_tile_point),
 * 0x10060200) and the same with St1a_key_shutter_2_tile_point + 0x28 and 0x10060300, f08 = 2, return. Otherwise:
 * MainGate_init_kind_36_common(rec), f0C = 0, f0D = 0, f0F = 1, MainGate_spawn_companion_kind_36(rec). */
void Stg_init_tile_pair_flag_5C(StgFx *h) {
    STG_SET_HALF_PAIR(((StgRec *)h)->vel_x, ((StgRec *)h)->vel_y, 0, 0);
    if (Sce_flag_test(0x5CU) != 0) {
        Stage_idx_swap_node(Map_cell_tile((s16 *)St1a_key_shutter_2_tile_point), 0x10060200);
        Stage_idx_swap_node(Map_cell_tile((s16 *)(St1a_key_shutter_2_tile_point + 0x28)), 0x10060300);
        ((StgRec *)h)->f08 = 2;
        return;
    }
    MainGate_init_kind_36_common((StgRec *)h);
    ((StgRec *)h)->f0C = 0;
    ((StgRec *)h)->f0D = 0;
    ((StgRec *)h)->f0F = 1;
    MainGate_spawn_companion_kind_36((StgRec *)h);
}

/* The word at +0x44 = 0; MainGate_init_kind_36_common(rec); f0C = 0, f0D = 0, f0F = 1; MainGate_spawn_companion_kind_36(rec). */
void MainGate_init_kind_36_variant_3_and_companion(StgFx *h) {
    *(u32 *)((u8 *)h + 0x44) = 0; /* PS1-layout: a word over f44 and f46, one store */
    MainGate_init_kind_36_common(((StgRec *)h));
    ((StgRec *)h)->f0C = 0;
    ((StgRec *)h)->f0D = 0;
    ((StgRec *)h)->f0F = 1;
    MainGate_spawn_companion_kind_36(((StgRec *)h));
}

/* The word at +0x44 = 0. When Sce_flag_test(0x56) != 0: Stage_idx_swap_node(Map_cell_tile(St1a_south_shutter_tile_point),
 * 0x10060100) and, with St1a_south_shutter_tile_point + 0x28, 0x10060102; f08 = 2; return. Otherwise: f02 = 0x2F,
 * MainGate_init_kind_36_common(rec), f02 = 0x36, f0C = 0, f0D = 0, f0F = 1, MainGate_spawn_companion_kind_36(rec). */
void Stg_init_tile_pair_flag_56(StgFx *fx) {
    STG_SET_HALF_PAIR(((StgRec *)fx)->vel_x, ((StgRec *)fx)->vel_y, 0, 0);
    if (Sce_flag_test(0x56U) != 0) {
        Stage_idx_swap_node(Map_cell_tile((s16 *)St1a_south_shutter_tile_point), 0x10060100);
        Stage_idx_swap_node(Map_cell_tile((s16 *)(St1a_south_shutter_tile_point + 0x28)), 0x10060102);
        ((StgRec *)fx)->f08 = 2;
        return;
    }
    ((StgRec *)fx)->f02 = 0x2F;
    MainGate_init_kind_36_common((StgRec *)fx);
    ((StgRec *)fx)->f02 = 0x36;
    ((StgRec *)fx)->f0C = 0;
    ((StgRec *)fx)->f0D = 0;
    ((StgRec *)fx)->f0F = 1;
    MainGate_spawn_companion_kind_36((StgRec *)fx);
}

/* When f03 of the record whose address is the word at +0x44 is 4: f02 = 0x2F. Then, always:
 * MainGate_init_kind_36_common(rec), f02 = 0x36, f0C = 1, f0D = 1, f0F = 0. */
void MainGate_init_kind_36_variant_5(StgFx *fx) {
    if (PS1_P(StgRec, *(u32 *)((u8 *)((StgRec *)fx) + 0x44))->f03 == 4) { /* PS1-layout: the stored address is a word over f44 and f46 */
        ((StgRec *)fx)->f02 = 0x2F;
    }
    MainGate_init_kind_36_common((StgRec *)fx);
    ((StgRec *)fx)->f02 = 0x36;
    ((StgRec *)fx)->f0C = 1;
    ((StgRec *)fx)->f0D = 1;
    ((StgRec *)fx)->f0F = 0;
}

/* Initializes kind 0x36 variants 6 and 7. Clears the companion
 * address and sets the orientation from the variant. */
void MainGate_init_kind_36_variants_6_7(StgFx *fx) {
    StgRec *record = (StgRec *)fx;

    STG_SET_HALF_PAIR(record->vel_x, record->vel_y, 0, 0);
    MainGate_init_kind_36_common(record);
    record->f0C = 2;
    record->f0F = 0;
    record->f0D = record->f03 != 6;
}

/* Calls St1a_kind_36_tile_pair_step_subtypes[f3](fx). */
void Stg_dispatch_subtype_d(StgRec *h) {
    StgFx *fx = (StgFx *)h;
    PS1_FN(StgFxFn, St1a_kind_36_tile_pair_step_subtypes[fx->f3])(fx);
}

/* Waits for the key question, then checks scene flag 0x5A.
 * If the key was accepted, counts down, plays the shutter sounds
 * and updates both map cells before advancing the shutter mode. */
void MainGate_step_key_shutter_0(StgFx *shutter) {
    s32 phase;
    s32 countdown;
    u32 phase_byte;

    phase_byte = ((StgRec *)shutter)->f09;
    phase = phase_byte & 0xFF; /* mask 0xFF kept: without it 19 differing lines, size 476 -> 472 B (formlint) */
    switch (phase) {
    case 0:
        if (D_800C1C84[0] & 1) {
            ((StgRec *)shutter)->f09 = (phase_byte + 1);
            return;
        }
        return;
    case 1:
        if (!(D_80098A58 & 0x08000000)) {
            Moji_start_stage_message(0, 0xB);
            D_800C1C84[0] &= ~1;
            D_800B526D[0] |= 0x40;
            ((StgRec *)shutter)->f09 = (((StgRec *)shutter)->f09 + 1);
            return;
        }
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            if (Sce_flag_test(0x5AU) != 0) {
                ((StgRec *)shutter)->f09 = (((StgRec *)shutter)->f09 + 1);
                return;
            }
            D_800B526D[0] &= 0xBF;
            ((StgRec *)shutter)->f09 = 0U;
            return;
        }
        break;
    case 3:
        if ((s8)((StgRec *)shutter)->f0E == 0x20) {
            Sound_queue_command(0x105, 0, 0);
        }
        countdown = (u8)((StgRec *)shutter)->f0E - 1;
        ((StgRec *)shutter)->f0E = countdown;
        if (((u32)countdown << 0x18) == 0) {
            Sound_queue_command(0x185, 0, 0);
            Stage_idx_swap_node(Map_cell_tile((s16 *)St1a_key_shutter_0_tile_point), 0x10060200);
            Stage_idx_swap_node(Map_cell_tile((s16 *)(St1a_key_shutter_0_tile_point + 0x28)), 0x10060300);
            D_800B526D[0] &= 0xBF;
            ((StgRec *)shutter)->f08 = 2;
        }
        break;
    }
}

/* Waits for the key question, then checks scene flag 0x5B.
 * If the key was accepted, counts down, plays the shutter sounds
 * and updates both map cells before advancing the shutter mode. */
void MainGate_step_key_shutter_1(StgFx *shutter) {
    s32 phase;
    s32 countdown;
    u32 phase_byte;

    phase_byte = ((StgRec *)shutter)->f09;
    phase = phase_byte & 0xFF; /* mask 0xFF kept: without it 19 differing lines, size 476 -> 472 B (formlint) */
    switch (phase) {
    case 0:
        if (D_800C1C84[0] & 2) {
            ((StgRec *)shutter)->f09 = (phase_byte + 1);
            return;
        }
        return;
    case 1:
        if (!(D_80098A58 & 0x08000000)) {
            Moji_start_stage_message(0, 0xF);
            D_800C1C84[0] &= ~2;
            D_800B526D[0] |= 0x40;
            ((StgRec *)shutter)->f09 = (((StgRec *)shutter)->f09 + 1);
            return;
        }
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            if (Sce_flag_test(0x5BU) != 0) {
                ((StgRec *)shutter)->f09 = (((StgRec *)shutter)->f09 + 1);
                return;
            }
            D_800B526D[0] &= 0xBF;
            ((StgRec *)shutter)->f09 = 0U;
            return;
        }
        break;
    case 3:
        if ((s8)((StgRec *)shutter)->f0E == 0x20) {
            Sound_queue_command(0x105, 0, 0);
        }
        countdown = (u8)((StgRec *)shutter)->f0E - 1;
        ((StgRec *)shutter)->f0E = countdown;
        if (((u32)countdown << 0x18) == 0) {
            Sound_queue_command(0x185, 0, 0);
            Stage_idx_swap_node(Map_cell_tile((s16 *)St1a_key_shutter_1_tile_point), 0x10060200);
            Stage_idx_swap_node(Map_cell_tile((s16 *)(St1a_key_shutter_1_tile_point + 0x28)), 0x10060300);
            D_800B526D[0] &= 0xBF;
            ((StgRec *)shutter)->f08 = 2;
        }
        break;
    }
}

/* Waits for the key question, then checks scene flag 0x5C.
 * If the key was accepted, counts down, plays the shutter sounds
 * and updates both map cells before advancing the shutter mode. */
void MainGate_step_key_shutter_2(StgFx *shutter) {
    s32 phase;
    s32 countdown;
    u32 phase_byte;

    phase_byte = ((StgRec *)shutter)->f09;
    phase = phase_byte & 0xFF; /* mask 0xFF kept: without it 19 differing lines, size 476 -> 472 B (formlint) */
    switch (phase) {
    case 0:
        if (D_800C1C84[0] & 4) {
            ((StgRec *)shutter)->f09 = (phase_byte + 1);
            return;
        }
        return;
    case 1:
        if (!(D_80098A58 & 0x08000000)) {
            Moji_start_stage_message(0, 0x11);
            D_800C1C84[0] &= ~4;
            D_800B526D[0] |= 0x40;
            ((StgRec *)shutter)->f09 = (((StgRec *)shutter)->f09 + 1);
            return;
        }
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            if (Sce_flag_test(0x5CU) != 0) {
                ((StgRec *)shutter)->f09 = (((StgRec *)shutter)->f09 + 1);
                return;
            }
            D_800B526D[0] &= 0xBF;
            ((StgRec *)shutter)->f09 = 0U;
            return;
        }
        break;
    case 3:
        if ((s8)((StgRec *)shutter)->f0E == 0x20) {
            Sound_queue_command(0x105, 0, 0);
        }
        countdown = (u8)((StgRec *)shutter)->f0E - 1;
        ((StgRec *)shutter)->f0E = countdown;
        if (((u32)countdown << 0x18) == 0) {
            Sound_queue_command(0x185, 0, 0);
            Stage_idx_swap_node(Map_cell_tile((s16 *)St1a_key_shutter_2_tile_point), 0x10060200);
            Stage_idx_swap_node(Map_cell_tile((s16 *)(St1a_key_shutter_2_tile_point + 0x28)), 0x10060300);
            D_800B526D[0] &= 0xBF;
            ((StgRec *)shutter)->f08 = 2;
        }
        break;
    }
}

extern u8 St1a_proximity_tile_pair_point[];
/* Starts on trigger bit 0x08 and changes two tiles with timed sounds.
 * The tiles return to their initial values after the player moves away. */
void MainGate_step_proximity_tile_pair(StgFx *fx) {
    StgRec *record = (StgRec *)fx;
    s32 player_offset_z;

    switch (record->f09) {
    case 0:
        if (D_800C1C84[0] & 8) {
            record->f09++;
        }
        break;
    case 1:
        if ((s8)record->f0E == 0x20) { /* (s8) kept: the original reads the byte signed; the plain u8 form changes 1 line */
            Sound_queue_command(0x105, 0, 0);
        }
        record->f0E--;
        if ((s8)record->f0E == 0) { /* (s8) kept: plain u8 form changes 2 lines */
            Sound_queue_command(0x185, 0, 0);
            Stage_idx_swap_node(Map_cell_tile((s16 *)St1a_proximity_tile_pair_point), 0x10060200);
            Stage_idx_swap_node(Map_cell_tile((s16 *)(St1a_proximity_tile_pair_point + 0x28)), 0x10060300);
            record->f09++;
        }
        break;
    case 2:
        player_offset_z = D_800B51C8[0] - 0x500;
        if (player_offset_z >= 0 ? player_offset_z >= 0x201 : 0x500 - D_800B51C8[0] >= 0x201) {
            Stage_idx_swap_node(Map_cell_tile((s16 *)St1a_proximity_tile_pair_point), 0x63200);
            Stage_idx_swap_node(Map_cell_tile((s16 *)(St1a_proximity_tile_pair_point + 0x28)), 0x63300);
            record->f09++;
        }
        break;
    case 3:
        if ((s8)record->f0E == 0) { /* (s8) kept: plain u8 form changes 1 line */
            Sound_queue_command(0x106, 0, 0);
        }
        record->f0E++;
        if ((s8)record->f0E == 0x20) { /* (s8) kept: plain u8 form changes 9 lines, 556 -> 552 B */
            Sound_queue_command(0x186, 0, 0);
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

/* Shows the shutter message on interaction. Once the terminal
 * signals, plays the opening sounds and swaps the two map tiles. */
void MainGate_step_south_shutter(StgFx *shutter) {
    s32 countdown;
    s32 phase;

    phase = ((StgRec *)shutter)->f09;
    switch (phase) {
    case 0:
        if (D_800C1C8C[0] == 1) {
            D_800C1C8C[0] = 0;
            ((StgRec *)shutter)->f09 = 3U;
            return;
        }
        if (D_800C1C84[0] & 0x10) {
            ((StgRec *)shutter)->f09 = 1U;
            return;
        }
        return;
    case 1:
        if (!(D_80098A58 & 0x08000000)) {
            Moji_start_stage_message(0, 0x13);
            D_800C1C84[0] &= ~0x10;
            D_800B526D[0] |= 0x40;
            ((StgRec *)shutter)->f09 = (((StgRec *)shutter)->f09 + 1);
            return;
        }
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            D_800B526D[0] &= 0xBF;
            ((StgRec *)shutter)->f09 = 0U;
            return;
        }
        break;
    case 3:
        if ((s8)((StgRec *)shutter)->f0E == 0x20) {
            Sound_queue_command(0x105, 0, 0);
        }
        countdown = (u8)((StgRec *)shutter)->f0E - 1;
        ((StgRec *)shutter)->f0E = countdown;
        if (((u32)countdown << 0x18) == 0) {
            Sound_queue_command(0x185, 0, 0);
            Stage_idx_swap_node(Map_cell_tile((s16 *)St1a_south_shutter_tile_point), 0x10060100);
            Stage_idx_swap_node(Map_cell_tile((s16 *)(St1a_south_shutter_tile_point + 0x28)), 0x10060102);
            ((StgRec *)shutter)->f08 = 2;
        }
        break;
    }
}

/* Copies f08, f0E and f40 from the record whose address is the word at +0x44; then when (s8)f0E ==
 * 0, f00 &= 0xFD, otherwise f00 |= 2. */
void MainGate_step_kind_36_variant_5_follow_link(StgFx *h) {
    StgRec *rec = (StgRec *)h;

    u32 f00_val;
    StgRec *src;

    src = PS1_P(StgRec, ((StgRecWords *)rec)->w44); /* PS1-layout: a word over f44 and f46 */
    rec->f08 = src->f08;
    rec->f0E = src->f0E;
    rec->f40 = src->f40;
    if ((s8)rec->f0E == 0) {
        f00_val = rec->f00 & 0xFD; /* kept as written (formlint: reread `rec->f00` x2 cached in a new local of the field's own type gives 9 differing lines, size 84 -> 72 B) */
    } else {
        f00_val = rec->f00 | 2;
    }
    rec->f00 = f00_val;
}

/* State handler of a stage object (indexed by f09 through a table; caller not visible
 * in C): state 0 waits for D_800C4C51 == 0x21 and D_800C4C58 == 0, then advances f09;
 * state 1 counts the signed byte f0E down and advances f09 when it hits 0; state 2 idles. */
void MainGate_wait_finale_cue_21_countdown(StgFx *h) {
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

/* Hands the record `rec` back to the 0x50-byte actor pool at Pool_classE0_records: one call of Pool_defer_classE0_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St1a_defer_classE0_free_7380(StgRec *rec) {
    Pool_defer_classE0_free((u8 *)rec);
}

/* The matrix at 0x18 of the record (PS1-layout): identity, scaled in x by the signed byte +0xE times 128 (y and z unscaled), turned about y by half a turn when the signed byte +0xD is not 0. */
void MainGate_set_companion_scale_and_yaw(StgRec *record) {
    VECTOR scale;
    MATRIX *mat;
    s32 w = (s8)record->f0E; /* the cast is needed: f0E is a u8 field and the original loads it signed (lb); without it the load is an lbu, 1 differing line */

    STG_SET_HALF_PAIR(record->pos.z, record->pos.w, 0x1000, 0);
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

/* The common part of every kind-0x36 init (all eight St1a_kind_36_tile_pair_init_subtypes variants call it): f00 |= 6, registers the record in the stage bank
 * (Table_lookup_entry_stage), colour f40 = 0x808080, f0E = 0x20, then f08 = 1 with f09, state and f0B cleared. Same family as
 * MainGate_init_kind_37_common. */
void MainGate_init_kind_36_common(StgRec *record) {
    record->f00 |= 6;
    Table_lookup_entry_stage((u8 *)record, NULL);
    record->f40 = 0x808080;
    record->f0E = 0x20;
    record->f08 = 1;
    record->f09 = 0;
    record->state = 0;
    record->f0B = 0;
}

u8 *Pool_take_classE0_object(void);
/* A companion object of kind 0x36 (state 5) whose position is the record's f38 with x moved by 0x300 (0x200 when the record's byte +3 is 4)
 * and y and z copied; the two point at each other through the word at +0x44 (PS1-layout). */
void MainGate_spawn_companion_kind_36(StgRec *record) {
    StgRec *obj = (StgRec *)Pool_take_classE0_object();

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
        ((StgRecWords *)obj)->w44 = PS1_A(record); /* PS1-layout */
        ((StgRecWords *)record)->w44 = PS1_A(obj); /* PS1-layout */
    }
}

/* The front/behind shading of the companion object (kind 0x36) set up by MainGate_spawn_companion_kind_36: the same projection test as Stg_obj_squash_run (three points through the GTE: the player's
 * Player_work_pos, an edge point and the record's position f38, the edge point at (0x200, 0, 0), or 0x300 when the byte +3 is not 4, turned half a turn when the signed byte +0xD is
 * not 0 and moved by the position); the colour word +0x40 is 0x2404040 when the test says "behind", else 0x808080. */
void MainGate_shade_tile_companion(StgRec *record) {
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

/* Per-frame step of a stage record: runs its state handler by f08, then Hit_queue_target queues it (flag byte mask 3) and clears +0x7C.
 * Calls St1a_kind_37_contact_states[f08](rec), then MainGate_set_effect_variant_matrix(rec). */
void Stg_dispatch_and_queue_contact(ObjHdr *h) {
    StgRec *record = (StgRec *)h;
    PS1_FN(StgFn, St1a_kind_37_contact_states[record->f08])(record);
    MainGate_set_effect_variant_matrix(record);
}

/* Calls St1a_kind_37_init_subtypes[f3](fx). */
void Stg_dispatch_subtype_e(StgRec *h) {
    StgFx *fx = (StgFx *)h;
    PS1_FN(StgFxFn, St1a_kind_37_init_subtypes[fx->f3])(fx);
}

/* The word at +0x44 = 0; MainGate_init_kind_37_common(rec); f0C = 0; f0D = 0; MainGate_spawn_kind_37_variant_1_partner(rec). */
void MainGate_init_kind_37_variant_0(StgFx *h) {
    StgRec *record = (StgRec *)h;
    STG_SET_HALF_PAIR(record->vel_x, record->vel_y, 0, 0);
    MainGate_init_kind_37_common(record);
    record->f0C = 0;
    record->f0D = 0;
    MainGate_spawn_kind_37_variant_1_partner(record);
}

/* MainGate_init_kind_37_common(rec); f0C = 1; f0D = 1. */
void MainGate_init_kind_37_variant_1(StgFx *h) {
    StgRec *record = (StgRec *)h;
    MainGate_init_kind_37_common(record);
    record->f0C = 1;
    record->f0D = 1;
}

/* Initializes the kind-0x37 effect and spawns twelve particles
 * unless a scene flag suppresses the effect. */
void MainGate_init_kind_37_particle_source(StgFx *h) {
    StgRec *record = (StgRec *)h;
    s8 slot; /* narrow counter: the original sign-extends it each pass; an s32 changes 8 lines and shrinks the function from 296 to 284 bytes */
    StgFx *particle;

    if (Sce_flag_test(0x57) != 0 || Sce_flag_test(0x58) != 0 || Sce_flag_test(0x6C) != 0) {
        record->f08 = 2;
        return;
    }
    STG_SET_HALF_PAIR(record->vel_x, record->vel_y, 0, 0);
    record->f02 = 0x16;
    record->f03 = 0;
    record->f00 |= 6;
    Table_lookup_entry_stage((u8 *)record, &record->f03);
    record->f02 = 0x37;
    record->f03 = 2;
    record->f40 = 0x2808080;
    MainGate_spawn_kind_37_variant_3_partner(record);
    slot = 0;
    do {
        particle = (StgFx *)Pool_take_small_effect();
        if (particle != NULL) {
            particle->flag = 1;
            particle->kind = 0x18;
            particle->f3 = 1;
            particle->f0C = record->f01;
        }
        slot++;
    } while (slot < 0xC);
    STG_SET_HALF_PAIR(record->vel_z, record->f4A, 0, 0);
    record->f08 = 1;
    record->f09 = 0;
    record->state = 0;
    record->f0B = 0;
}

/* Registers the bank entry for kind 0x16, variant 1,
 * then sets up kind 0x37, variant 3 for its first update. */
void MainGate_init_kind_37_variant_3(StgFx *effect) {
    StgRec *record = (StgRec *)effect;
    record->f02 = 0x16;
    record->f03 = 1;
    record->f00 |= 6;
    Table_lookup_entry_stage((u8 *)record, &record->f03);
    record->f02 = 0x37;
    record->f03 = 3;
    record->f40 = 0x2C808080;
    STG_SET_HALF_PAIR(record->vel_z, record->f4A, 0, 0);
    record->f08 = 1;
    record->f09 = 0;
    record->state = 0;
    record->f0B = 0;
}

/* Initializes kind 0x37 variants 4 and 5. Both start in
 * mode 2, with an orientation byte selected by the variant. */
void MainGate_init_kind_37_variants_4_5(StgFx *effect) {
    StgRec *record = (StgRec *)effect;
    MainGate_init_kind_37_common(record);
    record->f0C = 2;
    record->f0D = record->f03 != 4;
}

/* Calls St1a_kind_37_step_subtypes[f3](fx). */
void Stg_dispatch_subtype_f(StgRec *h) {
    StgFx *fx = (StgFx *)h;
    PS1_FN(StgFxFn, St1a_kind_37_step_subtypes[fx->f3])(fx);
}
