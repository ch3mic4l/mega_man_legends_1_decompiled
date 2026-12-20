#include "common.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "actorhelpers.h"
#include "psyq/libc.h"
#include "memmap.h"
#include "plwork.h"
#include "psyq/libgte.h"


extern u32 Shl0b_state_handlers[];
extern u8 Shl_ending_effect_variants[];

typedef void ShlFn(u8 *);

typedef struct { u8 b[8]; } B8;   /* an 8-byte block copied as bytes (lwl/lwr pairs in the asm), byte-aligned */

void Hit_queue_target(u8 *rec);

/* PS1-layout: the parts of the record of the SHL effect handlers that these functions read and write (offsets in the
 * comments; the rest is not understood yet). */
typedef struct ShlFxTail {
    s32 timer;     /* 0xCC: decremented each effect update */
    s32 alternate; /* 0xD0: chooses the tint and ending-effect row */
    s32 ending;    /* 0xD4: passed to the contact effect */
} ShlFxTail;
PS1_LAYOUT(ShlFxTail, 0xC);

typedef struct ShlFxRec {
    u8 pad0;
    u8 link_high_byte;         /* 0x01 */
    u8 pad2[0x6];
    u8 state;         /* 0x08 */
    u8 pad9[0xB];
    u16 pos_x;        /* 0x14 */
    u16 pos_y;        /* 0x16 */
    u16 pos_z;        /* 0x18 */
    u8 pad1A[0x2];
    s32 fix_x;        /* 0x1C */
    s32 fix_y;        /* 0x20 */
    s32 fix_z;        /* 0x24 */
    s32 fix_w;        /* 0x28 */
    u8 previous_pos[0x8];    /* 0x2C, copied from 0x14 */
    s32 previous_fix_x;        /* 0x34 */
    s32 previous_fix_y;        /* 0x38 */
    s32 previous_fix_z;        /* 0x3C */
    s32 previous_fix_w;        /* 0x40 */
    s16 vel_x;        /* 0x44 */
    u16 vel_y;        /* 0x46 */
    s16 vel_z;        /* 0x48 */
    u8 pad4A[0x4];
    u16 accel_y;        /* 0x4E */
    u8 pad50[0x24];
    u8 f74;         /* 0x74 */
    u8 pad75[0x7];
    s16 contact_stop;        /* 0x7C */
    u8 pad7E[0x2E];
    u16 display_x;        /* 0xAC */
    u16 display_y;        /* 0xAE */
    u16 display_z;        /* 0xB0 */
    u16 padB2;
    u32 tint;        /* 0xB4 */
    u8 padB8[4];
    u32 fBC;        /* 0xBC */
    u32 fC0;        /* 0xC0 */
    u32 hit_word;        /* 0xC4 */
    u32 near_slots;        /* 0xC8 */
    ShlFxTail tail; /* 0xCC: lifetime, alternate tint, ending */
} ShlFxRec;
STATIC_ASSERT(sizeof(ShlFxRec) == 0xD8, shlfxrec_size);

/* Calls the handler Shl0b_state_handlers[f08] with the record, then Hit_queue_target(rec). */
void Stg_dispatch_and_queue_contact(u8 *rec) {
    PS1_FN(ShlFn, Shl0b_state_handlers[((ShlFxRec *)rec)->state])(rec);
    Hit_queue_target(rec);
}

void Table_lookup_entry_stage(u8 *arg0, u8 *arg1);
void Shl_update_effect_contact(ShlFxRec *rec, s32 flags);
s32 Sound_queue_command_at(s32 id, StgPos *pos);
extern u8 Shl0b_collision_bounds[0xC];

/* Handler 0 clears the SHL effect's near-object mask, stores the address of Shl0b_collision_bounds at +0x78 and sets
 * a 240-frame life (+0xCC), the player's byte +0x54C as the colour choice (+0xD0) and the player's value 0xB
 * (+0xD4); builds the matrix +0x8C from the record's yaw +0x64, derives the velocity +0x44..+0x48 (5/2 of the
 * rotated -0x1000 z unit), copies the 16.16 position into the halfword positions (+0x14, +0xAC), sets the saved
 * position fix2 one step back and pos2 from it, scales the matrix to (0x200, 0x300, 0x200), picks the colour
 * +0xB4, registers the record, sets its 0x4000 contact box, plays sound 0x132 and goes to action 1. */
void Shl_initialize_timed_effect(u8 *effect_ptr) {
    StgRec *effect = (StgRec *)effect_ptr;
    MATRIX *matrix;
    SVECTOR angles;
    VECTOR vector;
    s32 x;
    s32 y;
    s32 z;

    matrix = (MATRIX *)((u8 *)effect + 0x8C); /* PS1-layout */
    Nearobj_mask_clear(effect->f0D);
    effect->f78 = PS1_A(Shl0b_collision_bounds);
    effect->f74 = 1;
    effect->fCC = 0xF0;
    STG_SET_HALF_PAIR(effect->fBC, effect->fBE, 0, 0);
    effect->fC0 = 0;
    effect->fC4 = 0;
    ((ShlFxRec *)effect)->near_slots = 0;
    effect->f00 |= 6;
    effect->f06 |= 0x20;
    effect->fD0 = *(s8 *)((u8 *)(PL_WORK *)Player_work + 0x54C); /* PS1-layout: the player's byte +0x54C */
    effect->fD4 = Weapon_get_slot_hit_value(Player_work, 0xB);
    angles.vx = 0;
    angles.vy = (u16)effect->f64 & 0xFFF;
    angles.vz = 0;
    RotMatrixYXZ(&angles, matrix);
    vector.vy = 0x1000; /* store order kept for the match (y, z, x; the same below) */
    vector.vz = 0x1000;
    vector.vx = 0x1000;
    ScaleMatrix(matrix, &vector);
    angles.vx = 0;
    angles.vy = 0;
    angles.vz = -0x1000;
    ApplyMatrix(matrix, &angles, &vector);
    effect->vel_x = (u32)(vector.vx * 5) >> 1;
    effect->vel_y = (u32)(vector.vy * 5) >> 1;
    effect->vel_z = (u32)(vector.vz * 5) >> 1;
    effect->accel_x = 0;
    effect->accel_y = 0x200;
    effect->f50 = 0;
    x = ((StgRecPosHalves *)effect)->f1C_hi; /* PS1-layout: the upper halves of fix */
    y = ((StgRecPosHalves *)effect)->f20_hi; /* PS1-layout */
    z = ((StgRecPosHalves *)effect)->f24_hi; /* PS1-layout */
    ((StgMove *)effect)->pos.x = x;
    PS1_SET_BYTE_PAIR_HALF(effect->anim_id, effect->prev_anim_id, x); /* the halfword at +0xAC (fAC is a byte in StgRec) */
    ((StgMove *)effect)->pos.y = y;
    effect->fAE = y;
    ((StgMove *)effect)->pos.z = z;
    effect->fB0 = z;
    ((StgMove *)effect)->fix2 = ((StgMove *)effect)->fix;
    ((StgMove *)effect)->fix2.x -= (u32)(s32)effect->vel_x << 8;
    ((StgMove *)effect)->fix2.y -= (u32)(s32)effect->vel_y << 8;
    ((StgMove *)effect)->fix2.z -= (u32)(s32)effect->vel_z << 8;
    /* The upper halves of fix2 as signed halfword loads (lh): the shift form gives them, a halfword view gives lhu. */
    ((StgMove *)effect)->pos2.x = ((StgMove *)effect)->fix2.x >> 16;
    ((StgMove *)effect)->pos2.y = ((StgMove *)effect)->fix2.y >> 16;
    ((StgMove *)effect)->pos2.z = ((StgMove *)effect)->fix2.z >> 16;
    effect->f7C = 0;
    vector.vz = 0x200; /* store order kept for the match (z, x, y) */
    vector.vx = 0x200;
    vector.vy = 0x300;
    ScaleMatrix(matrix, &vector);
    /* The colour store is written in each arm (a shared local hoists the common lui above the test). */
    if (effect->fD0 != 0) {
        effect->fB4 = 0x8080C0;
    } else {
        effect->fB4 = 0x808080;
    }
    Table_lookup_entry_stage((u8 *)effect, NULL);
    Shl_update_effect_contact((ShlFxRec *)effect, 0x4000);
    Sound_queue_command_at(0x132, &((StgMove *)effect)->pos);
    effect->f08 = 1;
}

s32 Map_cell_tile(s16 *arg0);
s32 Contact_move_actor(u8 *rec);

void Shl_spawn_ending_effect(u8 *rec);

/* When Contact_probe_and_damage(rec, 0) is 0x7FFF, f7C is nonzero or Map_cell_tile at +0x14 is 0: Shl_spawn_ending_effect, Pool_defer_child_effect_free
 * and return. Otherwise: copies f1C/f20/f24/f28 to f34..f40 and the 8 bytes at +0x14 to f2C, adds f4E to the halfword
 * f46, adds f44/f46/f48 << 8 to f1C/f20/f24 and copies their upper halves to f14/f16/f18 and fAC/fAE/fB0. Then
 * Contact_move_actor(rec): a negative result sets f74 = 0 and f08 = 2; otherwise mask 0x1000 of it does the same, and
 * Contact_reflect_speed(rec + 0x44, result) is called. Ends with Shl_update_effect_contact(rec, 0x4000). */
void Shl_update_airborne_effect(u8 *effect_ptr) {
    ShlFxRec *effect = (ShlFxRec *)effect_ptr;
    s32 result;
    u32 pos_y;
    u32 pos_x;
    u32 pos_z;

    if ((Contact_probe_and_damage((u8 *)effect, 0) == 0x7FFF) || (effect->contact_stop != 0) || (Map_cell_tile((s16 *)((u8 *)effect + 0x14)) == 0 /* PS1-layout */)) {
        Shl_spawn_ending_effect((u8 *)effect);
        Pool_defer_child_effect_free((u8 *)effect);
        return;
    }
    effect->previous_fix_x = effect->fix_x;
    effect->previous_fix_y = effect->fix_y;
    effect->previous_fix_z = effect->fix_z;
    effect->previous_fix_w = effect->fix_w;
    *(B8 *)effect->previous_pos = *(B8 *)((u8 *)effect + 0x14); /* PS1-layout */
    /* `effect->vel_y` is read 2 times: cached in a local it gives 35 differing lines (368 -> 364 B) (formlint) */
    effect->vel_y = (effect->vel_y + effect->accel_y);
    effect->fix_x = effect->fix_x + (s32)((u32)(s32)effect->vel_x << 8);
    effect->fix_z = effect->fix_z + (s32)((u32)(s32)effect->vel_z << 8);
    effect->fix_y = effect->fix_y + (s32)((u32)(s32)(s16)effect->vel_y << 8);
    pos_x = *(u16 *)((u8 *)effect + 0x1E); /* PS1-layout: the upper half of f1C */
    pos_y = *(u16 *)((u8 *)effect + 0x22); /* PS1-layout: the upper half of f20 */
    pos_z = *(u16 *)((u8 *)effect + 0x26); /* PS1-layout: the upper half of f24 */
    effect->pos_x = pos_x;
    effect->display_x = pos_x;
    effect->pos_z = pos_z;
    effect->display_z = pos_z;
    effect->pos_y = pos_y;
    effect->display_y = pos_y;
    result = Contact_move_actor((u8 *)effect);
    if (result >= 0) {
        if (result & 0x1000) {
            effect->f74 = 0;
            effect->state = 2;
        }
        Contact_reflect_speed((SVECTOR *)((u8 *)effect + 0x44), result); /* PS1-layout */
    } else {
        effect->f74 = 0;
        effect->state = 2;
    }
    Shl_update_effect_contact(effect, 0x4000);
}

u16 Stage_trigger_test(u8 *rec);
s32 Record_height_probe(u8 *arg0);

/* Per-frame step of a grounded SHL effect: when the probe Contact_probe_and_damage finds no floor (0x7FFF) it spawns the
 * end effect and frees the record; otherwise it saves the previous motion (fix2 = fix, pos2 = pos), runs the
 * motion/collision helpers, snaps the height to the floor Record_height_probe finds (the halfword +0x16 and its 16.16
 * copy +0x20), copies the position into +0xAC..+0xB0, and when the existing timer (+0xCC) expires, reloads it with 60 and goes to
 * action 3. Ends with the 0x6000 contact box of Shl_update_effect_contact. */
void Shl_update_grounded_effect(u8 *effect_ptr) {
    ShlFxRec *effect;

    if (Contact_probe_and_damage(effect_ptr, 0) == 0x7FFF) {
        Shl_spawn_ending_effect(effect_ptr);
        Pool_defer_child_effect_free(effect_ptr);
        return;
    }
    effect = (ShlFxRec *)effect_ptr;
    ((StgMove *)effect)->fix2 = ((StgMove *)effect)->fix;
    ((StgMove *)effect)->pos2 = ((StgMove *)effect)->pos;
    Stage_trigger_test((u8 *)effect);
    Contact_move_actor((u8 *)effect);
    /* The height is stored straight from the call and f16 is read back twice: caching the call's result in a local
     * folds the rereads (the lhu of +0x16 goes away), changing 14 lines and shrinking the function from 248 to 244 bytes. */
    effect->pos_y = Record_height_probe((u8 *)effect);
    effect->fix_y = (u32)effect->pos_y << 0x10;
    effect->display_x = effect->pos_x;
    effect->display_y = effect->pos_y;
    effect->display_z = effect->pos_z;
    if (--effect->tail.timer == 0) {
        effect->tail.timer = 0x3C;
        effect->state = 3;
    }
    Shl_update_effect_contact(effect, 0x6000);
}

/* Update a lit effect's motion, floor height and scratchpad-selected tint each frame.
 * The lifetime tail chooses the alternate tint and expires with an end effect;
 * otherwise update the contact box. Pad mask 0x02 selects the bright tint, and
 * mask 0x01 also plays sound 0x133 at the effect position. */
void Shl_update_timed_effect(u8 *fx) {
    ShlFxRec *effect;
    ShlFxTail *tail;
    StgPos *pos;
    u32 pad;

    tail = &((ShlFxRec *)fx)->tail;
    if (Contact_probe_and_damage(fx, 0) == 0x7FFF) {
        Shl_spawn_ending_effect(fx);
        Pool_defer_child_effect_free(fx);
    } else {
        effect = (ShlFxRec *)fx;
        pos = &((StgMove *)effect)->pos;
        ((StgMove *)effect)->fix2 = ((StgMove *)effect)->fix;
        ((StgMove *)effect)->pos2 = *pos;
        Stage_trigger_test((u8 *)effect);
        Contact_move_actor((u8 *)effect);
        /* NEEDED reload: caching f16 changes 12 lines, 336 -> 332 B (stageasm54). */
        effect->pos_y = Record_height_probe((u8 *)effect);
        effect->fix_y = (u32)effect->pos_y << 0x10;
        effect->display_x = effect->pos_x;
        effect->display_y = effect->pos_y;
        effect->display_z = effect->pos_z;
        pad = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2));
        if (pad & 2) {
            if (pad & 1) {
                Sound_queue_command_at(0x133, pos);
            }
            effect->tint = 0xE0E0E0;
        } else if (tail->alternate != 0) {
            effect->tint = 0x8080C0;
        } else {
            effect->tint = 0x808080;
        }
        /* NEEDED reload: caching timer changes 3 lines at the same 336 B (stageasm54). */
        tail->timer = (s32)((u32)tail->timer - 1u);
        if (tail->timer == 0) {
            Shl_spawn_ending_effect((u8 *)effect);
            Pool_defer_child_effect_free((u8 *)effect);
        } else {
            Shl_update_effect_contact(effect, 0x6000);
        }
    }
}

/* Builds a position (f14, f16 - 0x28, f18), calls Nearobj_append_single(&pos, 0x30, 0, flags & 0xFFFF, f01, rec + 0xC4,
 * fD4 | 0x08000000, 0, 0x80) and zeroes the words fBC, fC0, fC4 and fC8. */
void Shl_update_effect_contact(ShlFxRec *rec, s32 flags) {
    StgPos pos;

    pos.x = rec->pos_x;
    pos.y = rec->pos_y - 0x28;
    pos.z = rec->pos_z;
    Nearobj_append_single((u8 *)&pos, 0x30, 0, flags & 0xFFFF, rec->link_high_byte, (u8 *)rec + 0xC4 /* PS1-layout */, rec->tail.ending | 0x08000000, 0, 0x80);
    rec->fBC = 0;
    rec->fC0 = 0;
    rec->hit_word = 0;
    rec->near_slots = 0;
}

/* Takes a record from Pool_take_small_effect; if there is one: kind = 5, f2 = 0x80, f3 = 2, f0C = 1, f0E = 1,
 * f0D = Shl_ending_effect_variants[fD0 of the SHL record], and the 8 bytes at +0x14 of the SHL record are copied to its f38. */
void Shl_spawn_ending_effect(u8 *rec) {
    StgFx *fx;

    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        fx->flag = 5;
        fx->kind = 0x80;
        fx->f3 = 2;
        fx->f0C = 1;
        fx->f0D = Shl_ending_effect_variants[((ShlFxRec *)rec)->tail.alternate];
        fx->f0E = 1;
        memcpy(&fx->pos, rec + 0x14, 8);
    }
}
