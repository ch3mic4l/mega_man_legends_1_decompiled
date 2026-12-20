#include "common.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "plwork.h"
#include "actorhelpers.h"

extern u16 D_800B52CC;
extern u16 Player_work_btn_special_attack;
s32 Actor_has_weapon_action(s8 *arg0);

extern u32 Shl0c_state_handlers[];

/* Runs the state handler of a stage record: calls the function that the table Shl0c_state_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void Stg_dispatch_state(StgRec *obj) {
    PS1_FN(StgFn, Shl0c_state_handlers[obj->f08])(obj);
}

void Table_lookup_entry_stage(u8 *, u8 *);
s32 Sound_queue_command_at(s32 arg0, StgPos *arg1);
void Shl_update_player_effect_contact(StgRec *);
extern s32 Shl0c_variant_scales[]; /* per variant f0F (the player's byte +0x558): the uniform ScaleMatrix factor of the effect's matrix +0x8C */
extern u8 Shl0c_collision_bounds[];

/* Init handler (f08 == 0): registers the record, aims it along the player's facing scaled by Shl0c_variant_scales[f0F], and seeds its position from
 * the player's sound position f3C8 one step ahead, then steps to the next state. */
void Shl_initialize_player_bound_effect(StgRec *rec) {
    PL_WORK *player = (PL_WORK *)Player_work;
    MATRIX *matrix;
    SVECTOR angles;
    StgPos origin;
    VECTOR direction;
    s32 pos_x;
    s32 pos_y;
    s32 pos_z;

    rec->f78 = PS1_A(Shl0c_collision_bounds);
    rec->f00 |= 6;
    rec->f06 |= 0x20;
    PS1_SET_HALF_PAIR(rec->fBC, rec->fBE, 0, 0);
    rec->fC0 = 0;
    rec->fC4 = 0;
    ((StgHitC4 *)((u8 *)rec + 0xC4))->hit_mask.w = 0; /* PS1-layout: the hit mask word (StgRec 0xC8) */
    Nearobj_mask_clear(rec->f0D);
    rec->f0F = *((u8 *)player + 0x558); /* PS1-layout */
    matrix = (MATRIX *)((u8 *)rec + 0x8C); /* PS1-layout */
    angles.vx = Camera_get_shot_pitch();
    angles.vz = 0;
    angles.vy = player->rot.y & 0xFFF;
    RotMatrixYXZ(&angles, matrix);
    direction.vz = Shl0c_variant_scales[(s8)rec->f0F];
    direction.vy = direction.vz;
    direction.vx = direction.vz;
    ScaleMatrix(matrix, &direction);
    angles.vx = 0;
    angles.vy = 0;
    angles.vz = -0x1000;
    ApplyMatrix(matrix, &angles, &direction);
    rec->vel_x = (u32)(direction.vx * 5) >> 1;
    rec->vel_y = (u32)(direction.vy * 5) >> 1;
    rec->vel_z = (u32)(direction.vz * 5) >> 1;
    origin = player->weapon_pos;
    ((StgMove *)rec)->fix.x = (s32)((u32)(s32)origin.x << 16) + (s32)((u32)(s32)rec->vel_x << 10);
    ((StgMove *)rec)->fix.y = (s32)((u32)(s32)origin.y << 16) + (s32)((u32)(s32)rec->vel_y << 10);
    ((StgMove *)rec)->fix.z = (s32)((u32)(s32)origin.z << 16) + (s32)((u32)(s32)rec->vel_z << 10);
    pos_x = ((StgRecPosHalves *)rec)->f1C_hi; /* PS1-layout: the upper halves of the 16.16 words */
    pos_y = ((StgRecPosHalves *)rec)->f20_hi; /* PS1-layout */
    pos_z = ((StgRecPosHalves *)rec)->f24_hi; /* PS1-layout */
    ((StgMove *)rec)->pos.x = pos_x;
    PS1_SET_BYTE_PAIR_HALF(rec->anim_id, rec->prev_anim_id, pos_x); /* fAC/fAD as one halfword */
    ((StgMove *)rec)->pos.y = pos_y;
    rec->fAE = pos_y;
    ((StgMove *)rec)->pos.z = pos_z;
    rec->fB0 = pos_z;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    rec->fB4 = 0x02808080;
    Table_lookup_entry_stage((u8 *)rec, 0);
    Shl_update_player_effect_contact(rec);
    Sound_queue_command_at(0x134, &rec->pos);
    rec->f08++;
}

s32 Shl_test_nearby_record_bearing(StgRec *);

s32 Shl_test_player_effect_end(void);

/* When Shl_test_player_effect_end() is nonzero (low byte): Sound_queue_command_at(0x135, &pos) and Pool_defer_child_effect_free(rec).
 * Otherwise sets fB4 = 0x02808080, then when fC4 & 0x0C000000 fB4 = 0x02E0E0E0 and byte +0x44C
 * of the player work |= 3, else when Shl_test_nearby_record_bearing(rec) is nonzero that byte |= 1; then on the
 * halfword at player +0x55A: 0 does the same Sound_queue_command_at/Pool_defer_child_effect_free pair, else it counts
 * down unless 0x7FFF, builds the matrix at +0x8C (RotMatrixYXZ of Camera_get_shot_pitch() and the
 * player's rot.y, ScaleMatrix by Shl0c_variant_scales[f0F]), applies it to (0, 0, -0x1000) for f44/f46/f48
 * = (5 * result) >> 1 per axis, sets fix = (the player's f3C8 position << 16) + (f44/f46/f48 << 10) and pos = the
 * upper halves of fix (also stored at +0xAC..+0xB0), copies fix/pos to fix2/pos2 and calls Shl_update_player_effect_contact(rec). */
/* Follows the player aim and the player's f3C8 position each frame.
 * Contact and nearby-record tests set player flags at +0x44C; the player
 * gate or the +0x55A timer ends it with sound 0x135, otherwise it refreshes contact.
 * State 1 of Shl0c_state_handlers, after Shl_initialize_player_bound_effect. */
void Shl_update_player_bound_effect(StgRec *rec) {
    MATRIX *matrix;
    u8 *pos_copy;
    SVECTOR angles;
    StgPos origin;
    VECTOR work_vec;
    u32 pos_half;
    u32 pos_x;
    s16 *timer;
    u8 *player_flags;

    pos_copy = (u8 *)rec + 0x88; /* PS1-layout */
    if ((Shl_test_player_effect_end() & 0xFF) != 0) { /* NEEDED mask 0xFF: removed, 6 differing lines (formlint) */
        Sound_queue_command_at(0x135, &rec->pos);
        Pool_defer_child_effect_free((u8 *)rec);
    } else {
        rec->fB4 = 0x02808080;
        if (rec->fC4 & 0x0C000000) {
            rec->fB4 = 0x02E0E0E0;
            player_flags = Player_work + 0x44C; /* PS1-layout */ /* address in a register shared by the load and the store, as in the other arm */
            *player_flags |= 3; /* PS1-layout */
        } else if (Shl_test_nearby_record_bearing(rec) & 0xFF) { /* NEEDED mask 0xFF: removed, 12 differing lines, 672 -> 668 B (formlint) */
            player_flags = Player_work + 0x44C; /* PS1-layout */
            *player_flags |= 1; /* PS1-layout */
        }
        timer = (s16 *)(Player_work + 0x55A); /* PS1-layout */ /* the address is kept in a register across the load and the store; reading it directly reloads it */
        if (*timer == 0) { /* PS1-layout */
            Sound_queue_command_at(0x135, &rec->pos);
            Pool_defer_child_effect_free((u8 *)rec);
        } else {
            if (*timer != 0x7FFF) { /* PS1-layout */
                *timer -= 1; /* PS1-layout */
            }
            matrix = (MATRIX *)((u8 *)rec + 0x8C); /* PS1-layout */
            angles.vx = Camera_get_shot_pitch();
            angles.vz = 0;
            angles.vy = (u16)((PL_WORK *)Player_work)->rot.y & 0xFFF;
            RotMatrixYXZ(&angles, matrix);
            work_vec.vz = Shl0c_variant_scales[(s8)rec->f0F];
            work_vec.vy = work_vec.vz;
            work_vec.vx = work_vec.vz;
            ScaleMatrix(matrix, &work_vec);
            angles.vx = 0;
            angles.vy = 0;
            angles.vz = -0x1000;
            ApplyMatrix(matrix, &angles, &work_vec);
            rec->vel_x = (u32)(work_vec.vx * 5) >> 1;
            rec->vel_y = (u32)(work_vec.vy * 5) >> 1;
            rec->vel_z = (u32)(work_vec.vz * 5) >> 1;
            origin = ((PL_WORK *)Player_work)->weapon_pos;
            ((StgMove *)rec)->fix.x = (s32)((u32)(s32)origin.x << 16) + (s32)((u32)(s32)rec->vel_x << 10);
            pos_x = ((StgRecPosHalves *)rec)->f1C_hi; /* PS1-layout */ /* read early (before the fix.y store) to match the original load order and register */
            ((StgMove *)rec)->fix.y = (s32)((u32)(s32)origin.y << 16) + (s32)((u32)(s32)rec->vel_y << 10);
            ((StgMove *)rec)->fix.z = (s32)((u32)(s32)origin.z << 16) + (s32)((u32)(s32)rec->vel_z << 10);
            ((StgMove *)rec)->pos.x = pos_x;
            *(u16 *)(pos_copy + 0x24) = pos_x; /* PS1-layout */
            pos_half = ((StgRecPosHalves *)rec)->f20_hi; /* PS1-layout */
            ((StgMove *)rec)->pos.y = pos_half;
            *(u16 *)(pos_copy + 0x26) = pos_half; /* PS1-layout */
            pos_half = ((StgRecPosHalves *)rec)->f24_hi; /* PS1-layout */
            ((StgMove *)rec)->pos.z = pos_half;
            *(u16 *)(pos_copy + 0x28) = pos_half; /* PS1-layout */
            ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
            ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
            Shl_update_player_effect_contact(rec);
        }
    }
}

/* Returns 0 when the flag halfwords 0x52CC and 0x52EC share a bit and Actor_has_weapon_action returns nonzero for the player record; otherwise 1. */
/* Returns zero only when the player flag halfwords share a mask and
 * Actor_has_weapon_action succeeds; otherwise one. The player-bound effect's end gate;
 * the same family as shl_0d's copy. */
s32 Shl_test_player_effect_end(void) {
    if (D_800B52CC & Player_work_btn_special_attack) {
        if (Actor_has_weapon_action((s8 *)Player_work) != 0) {
            return 0;
        }
    }
    return 1;
}


extern s32 Shl0c_contact_radii[];

/* PS1-layout: the four words at 0xBC of the record, the sub-blocks Nearobj_append_single works on (offsets from the record start). */
typedef struct {
    u8 pad0[0xBC];
    u32 first_hit_word;        /* 0xBC */
    u32 first_near_slots;        /* 0xC0 */
    u32 second_hit_word;        /* 0xC4 */
    u32 second_near_slots;        /* 0xC8 */
} StgSubWords;
STATIC_ASSERT(sizeof(StgSubWords) == 0xCC, stgsubwords_size);

/* pos = (fix + (f44/f46/f48 << 10)) >> 16 per axis; calls Nearobj_append_single with it and
 * Shl0c_contact_radii[f0F] twice (output block +0xC4 with 0x02000001, then +0xBC with 0x28000001 and
 * 0x4000); then zeroes the four words at +0xBC..+0xC8. */
/* Registers two contact areas ahead of the fixed-point position using
 * Shl0c_contact_radii[f0F], then clears their results.
 * Called during initialization and updates. */
void Shl_update_player_effect_contact(StgRec *rec) {
    StgPos pos;
    StgMove *mv = (StgMove *)rec;
    StgSubWords *w = (StgSubWords *)rec;

    pos.x = (s32)((u32)mv->fix.x + ((u32)(s32)rec->vel_x << 10)) >> 16;
    pos.y = (s32)((u32)mv->fix.y + ((u32)(s32)rec->vel_y << 10)) >> 16;
    pos.z = (s32)((u32)mv->fix.z + ((u32)(s32)rec->vel_z << 10)) >> 16;
    Nearobj_append_single((u8 *)&pos, Shl0c_contact_radii[(s8)rec->f0F], 0, 0, rec->f01, (u8 *)w + 0xC4 /* PS1-layout */, 0x02000001, 0, 0x80);
    Nearobj_append_single((u8 *)&pos, Shl0c_contact_radii[(s8)rec->f0F], 0, 0x4000, rec->f01, (u8 *)w + 0xBC /* PS1-layout */, 0x28000001, 0, 0x80);
    w->first_hit_word = 0;
    w->first_near_slots = 0;
    w->second_hit_word = 0;
    w->second_near_slots = 0;
}

extern u8 Pool_class60_records[];
extern s32 Shl_record_bearing_half_angles[];

/* Returns 1 when some live record of the 32-entry table at Pool_class60_records lies within 2000 units of the player on every axis and within
 * ~1000 units in all, and its direction from the player is within the half-angle Shl_record_bearing_half_angles[f0F] of the player's facing (rot.y); else 0. */
/* Scans the 32 live records in Pool_class60_records and returns one for a record within
 * squared distance 999999 inside an open bearing window around the player's yaw
 * (half-angle Shl_record_bearing_half_angles[f0F]); otherwise zero. */
s32 Shl_test_nearby_record_bearing(StgRec *rec) {
    PL_WORK *player = (PL_WORK *)Player_work;
    StgPos player_pos;
    StgPos player_rot;
    StgPos other_pos;
    VECTOR delta;   /* the deltas, stored to the stack by the original but never read back from it (kept for the match: without it the frame shrinks and the three stores vanish) */
    u32 index;
    s32 half_angle;
    StgRec *other;
    s32 dx, dy, dz;
    s32 yaw;
    u32 bearing;
    u32 upper_angle;

    player_pos = player->pos;
    player_rot = player->rot;
    half_angle = Shl_record_bearing_half_angles[(s8)rec->f0F];
    for (index = 0; index < 0x20; index++) {
        other = (StgRec *)(Pool_class60_records + index * 0x10C); /* PS1-layout */
        if ((s8)other->f00 != 0) {
            other_pos = other->pos;
            dx = player_pos.x - other_pos.x;
            delta.vx = dx;
            if ((u32)(dx + 0x7D0) < 0xFA1) {
                dy = player_pos.y - other_pos.y;
                delta.vy = dy;
                if ((u32)(dy + 0x7D0) < 0xFA1) {
                    dz = player_pos.z - other_pos.z;
                    delta.vz = dz;
                    if ((u32)(dz + 0x7D0) < 0xFA1) {
                        if ((u32)(dx * dx + dy * dy + dz * dz) <= 999999) {
                            bearing = ratan2(dx, dz) & 0xFFF;
                            yaw = player_rot.y;
                            upper_angle = (yaw + half_angle) & 0xFFF;
                            /* the lower bound (yaw - half_angle) & 0xFFF is recomputed where it is needed: the original evaluates it lazily on each path */
                            if (upper_angle < (u32)yaw || (u32)yaw < ((yaw - half_angle) & 0xFFF)) {
                                /* the window wraps around 0x1000 */
                                if (bearing < upper_angle || ((yaw - half_angle) & 0xFFF) < bearing) {
                                    return 1;
                                }
                            } else {
                                if (bearing < upper_angle && ((yaw - half_angle) & 0xFFF) < bearing) {
                                    return 1;
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    return 0;
}
