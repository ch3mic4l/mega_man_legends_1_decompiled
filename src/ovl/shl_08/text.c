#include "common.h"
#include "ps1ptr.h"
#include "ovl/shlrec.h"
#include "ovl/stgrec.h"
#include "psyq/libgte.h"
#include "psyq/libc.h"
#include "actorhelpers.h"
#include "stgqueue.h"
#include "plwork.h"
#include "nearobj.h"

extern s8 D_800B56E4;
extern u8 Shl08_impact_variants[];
extern u32 Shl08_state_handlers[];

void Hit_queue_target(u8 *rec);

/* The record's byte +8 picks a handler from the table Shl08_state_handlers; the record then goes to Hit_queue_target. */
/* Runs the shell state selected by f08, then queues its contact target and clears f7C.
 * Called by the shell overlay entry table; the state table is local to this shell.
 * Family name; the main and stage copies keep their address names (other lanes). */
void Stg_dispatch_and_queue_contact(StgRec *rec) {
    PS1_FN(StgFn, Shl08_state_handlers[rec->f08])(rec);
    Hit_queue_target((u8 *)rec);
}

void Table_lookup_entry_stage(u8 *arg0, u8 *arg1);
void Shl08_register_collision(StgRec *rec);
extern u8 Shl08_collision_bounds[0x1C];

/* Initialises f78 = the address of Shl08_collision_bounds; fC4 and the word at +0xC8 = 0; f00 |= 6; f06 |= 0x20.
 * Builds a rotation matrix at +0x8C with RotMatrixYXZ from angles (Camera_get_shot_pitch() plus a random
 * -8..6, then (f64 & 0xFFF) plus a random -8..6, and 0), sets f44, f46, f48 = ApplyMatrix of (0,
 * 0, -0x1000) through it, then ScaleMatrix(matrix, 0x200 each). Clears f4C, f4E, f50, f7C. pos.x,
 * pos.y, pos.z = the halfwords at +0x1E, +0x22, +0x26 (the upper halves of the 16.16 coordinates),
 * copied also to the halfword at +0xAC, fAE and fB0; fix2/pos2 = fix/pos; the
 * 8-byte slots at +0xD4, +0xDC, +0xE4, +0xEC are all set to pos; fB4 = 0x808080;
 * Table_lookup_entry_stage(rec, 0). When f03 >= 0x80 and the words at +0xBC and fC0 are both 0:
 * Nearobj_mask_clear(f0D) and f03 = 0. Then f0B = Weapon_get_slot_range(Player_work, 8); f08 += 1;
 * Shl08_register_collision(rec); Sound_queue_command_at(0x12D, &pos). */
/* Initializes an aimed shot with random spread, a matrix and four saved trail positions.
 * Uses the player lifetime, registers collision and queues the firing sound.
 * Missing target coordinates clear homing mode and its near-object mask; runs as state 0. */
void Shl08_initialize_homing_shot(StgRec *rec) {
    SVECTOR transform_input;
    VECTOR direction;
    MATRIX *matrix;
    s32 pitch;

    rec->f78 = PS1_A(Shl08_collision_bounds);
    rec->fC4 = 0;
    ((StgHitC4 *)((u8 *)rec + 0xC4))->hit_mask.w = 0; /* PS1-layout: the hit mask word (StgRec 0xC8) */
    rec->f00 |= 6;
    rec->f06 |= 0x20;
    pitch = Camera_get_shot_pitch();
    transform_input.vx = pitch + ((rand() & 7) - 4) * 2;
    matrix = (MATRIX *)((u8 *)rec + 0x8C); /* PS1-layout */
    transform_input.vy = ((u16)rec->f64 & 0xFFF) + ((rand() & 7) - 4) * 2;
    transform_input.vz = 0;
    RotMatrixYXZ(&transform_input, matrix);
    transform_input.vx = 0;
    transform_input.vy = 0;
    transform_input.vz = -0x1000;
    ApplyMatrix(matrix, &transform_input, &direction);
    rec->vel_x = direction.vx;
    rec->vel_y = direction.vy;
    rec->vel_z = direction.vz;
    direction.vy = 0x200;
    direction.vz = 0x200;
    direction.vx = 0x200;
    ScaleMatrix(matrix, &direction);
    rec->accel_x = 0;
    rec->accel_y = 0;
    rec->f50 = 0;
    rec->f7C = 0;
    rec->pos.x = ((StgRecPosHalves *)rec)->f1C_hi; /* PS1-layout: the upper half of the 16.16 x */
    PS1_SET_BYTE_PAIR_HALF(rec->anim_id, rec->prev_anim_id, rec->pos.x); /* fAC is a signed byte, the copy is a halfword */
    rec->pos.y = ((StgRecPosHalves *)rec)->f20_hi; /* PS1-layout */
    rec->fAE = rec->pos.y;
    rec->pos.z = ((StgRecPosHalves *)rec)->f24_hi; /* PS1-layout */
    rec->fB0 = rec->pos.z;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    *(StgPos *)((u8 *)rec + 0xD4) = rec->pos; /* PS1-layout */
    *(StgPos *)((u8 *)rec + 0xDC) = *(StgPos *)((u8 *)rec + 0xD4); /* PS1-layout */
    *(StgPos *)((u8 *)rec + 0xE4) = *(StgPos *)((u8 *)rec + 0xDC); /* PS1-layout */
    *(StgPos *)((u8 *)rec + 0xEC) = *(StgPos *)((u8 *)rec + 0xE4); /* PS1-layout */
    rec->fB4 = 0x808080;
    Table_lookup_entry_stage((u8 *)rec, 0);
    if (rec->f03 >= 0x80 && (((StgRecWords *)rec)->wBC /* PS1-layout */ | (u32)rec->fC0) == 0) {
        Nearobj_mask_clear(rec->f0D);
        rec->f03 = 0;
    }
    rec->f0B = Weapon_get_slot_range(Player_work, 8);
    rec->f08 = rec->f08 + 1;
    Shl08_register_collision(rec);
    Sound_queue_command_at(0x12D, &rec->pos);
}

void Shl08_spawn_impact(ShlSrc *src);
void Shl08_draw_trail(StgRec *rec);
extern s8 D_800B56E6;
extern u16 Shl08_speed_scales[];

/* Per frame. When Contact_probe_and_damage(rec, 0x20) is nonzero or f7C is nonzero: Pool_defer_child_effect_free(rec),
 * Nearobj_mask_clear(f0D) if f03 >= 0x80, then Shl08_spawn_impact(rec) (no return; execution
 * continues). Then fix2/pos2 = fix/pos and the history slots at +0xD4..+0xEC shift by one (each
 * copied from the one before it, +0xD4 = pos). If f0B (post-decrement) was nonzero: when f03 >=
 * 0x80, with the word at +0xBC or fC0 nonzero it takes the vector (fBC, fBE, fC0) - pos (all three
 * shifted right by 2 when any component is outside -0x687E..0x687E), normalises it (VectorNormalS)
 * and blends it into the vector at +0x44 with Math_steer_direction(&out, &dir, +0x44, 0x424, 0x0F746EA4);
 * with both zero it calls Nearobj_mask_clear(f0D) and sets f03 = 0. Then f1C, f20, f24 += f44,
 * f46, f48 * Shl08_speed_scales[D_800B56E6] * 0x10; pos.x, y, z and the halfwords at +0xAC, +0xAE, +0xB0 =
 * the upper halves of the 16.16 coordinates at +0x1E, +0x22, +0x26. Otherwise (f0B was 0):
 * Pool_defer_child_effect_free(rec), Nearobj_mask_clear(f0D) if f03 >= 0x80, and returns. When not returned:
 * Shl08_register_collision(rec); Shl08_draw_trail(rec). */
/* Updates shot history, steering toward stored target coordinates while homing is active.
 * Advances by the selected speed, registers collision and draws its saved-position trail.
 * Contact emits an impact and continues the step; expiration releases the shot. */
/* NEEDED fC0 reread: caching changes 24 lines, 856 -> 864 B (formlint). */
void Shl08_update_homing_shot(StgRec *rec) {
    VECTOR to_target;
    SVECTOR target_dir;
    SVECTOR steered;
    u8 *pos_copy;
    s32 scale;
    u32 pos_x, pos_y, pos_z; /* each loaded halfword is held for both of its stores: re-reading pos.x costs an extra load */

    if (Contact_probe_and_damage((u8 *)rec, 0x20) != 0 || rec->f7C != 0) {
        Pool_defer_child_effect_free((u8 *)rec);
        if (rec->f03 >= 0x80) {
            Nearobj_mask_clear(rec->f0D);
        }
        Shl08_spawn_impact((ShlSrc *)rec);
    }
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    /* each slot is copied from the one before it */
    *(StgPos *)((u8 *)rec + 0xEC) = *(StgPos *)((u8 *)rec + 0xE4); /* PS1-layout */
    *(StgPos *)((u8 *)rec + 0xE4) = *(StgPos *)((u8 *)rec + 0xDC); /* PS1-layout */
    *(StgPos *)((u8 *)rec + 0xDC) = *(StgPos *)((u8 *)rec + 0xD4); /* PS1-layout */
    *(StgPos *)((u8 *)rec + 0xD4) = rec->pos; /* PS1-layout */
    pos_copy = (u8 *)rec + 0x88; /* PS1-layout */
    if (rec->f0B-- != 0) {
        if (rec->f03 >= 0x80) {
            /* fC0 is read at each use (cached in a local: 24 differing lines, 856 -> 864 B) */
            if ((*(u32 *)((u8 *)rec + 0xBC) /* PS1-layout */ | (u32)rec->fC0) != 0) {
                to_target.vx = rec->fBC - rec->pos.x;
                to_target.vy = rec->fBE - rec->pos.y;
                to_target.vz = (s16)rec->fC0 - rec->pos.z;
                if ((u32)(to_target.vx + 0x687E) > 0xD0FC || (u32)(to_target.vy + 0x687E) > 0xD0FC || (u32)(to_target.vz + 0x687E) > 0xD0FC) {
                    to_target.vx = to_target.vx >> 2;
                    to_target.vy = to_target.vy >> 2;
                    to_target.vz = to_target.vz >> 2;
                }
                VectorNormalS(&to_target, &target_dir);
                PS1_RESIDUE(target_dir.pad); /* VectorNormalS leaves the halfword after the three coordinates alone: stack residue on the PS1, which Math_steer_direction copies on; zero on the host */
                Math_steer_direction(&steered, &target_dir, (SVECTOR *)((u8 *)rec + 0x44) /* PS1-layout */, 0x424, 0x0F746EA4);
                *(SVECTOR *)((u8 *)rec + 0x44) = steered; /* PS1-layout */
            } else {
                Nearobj_mask_clear(rec->f0D);
                rec->f03 = 0;
            }
        }
        scale = Shl08_speed_scales[D_800B56E6];
        rec->f1C = rec->f1C + rec->vel_x * scale * 0x10;
        pos_x = ((StgRecPosHalves *)rec)->f1C_hi; /* PS1-layout: the upper half of the 16.16 x */
        rec->f20 = rec->f20 + rec->vel_y * scale * 0x10;
        rec->pos.x = pos_x;
        rec->f24 = rec->f24 + rec->vel_z * scale * 0x10;
        *(u16 *)(pos_copy + 0x24) = pos_x; /* PS1-layout */
        pos_y = ((StgRecPosHalves *)rec)->f20_hi; /* PS1-layout */
        rec->pos.y = pos_y;
        *(u16 *)(pos_copy + 0x26) = pos_y; /* PS1-layout */
        pos_z = ((StgRecPosHalves *)rec)->f24_hi; /* PS1-layout */
        rec->pos.z = pos_z;
        *(u16 *)(pos_copy + 0x28) = pos_z; /* PS1-layout */
    } else {
        Pool_defer_child_effect_free((u8 *)rec);
        if (rec->f03 >= 0x80) {
            Nearobj_mask_clear(rec->f0D);
        }
        return;
    }
    Shl08_register_collision(rec);
    Shl08_draw_trail(rec);
}

/* Registers the record in the near-object table (Nearobj_append_pair): the first position is the record's +0x14, the second a stack copy of the
 * three halfwords at +0x2C, both with extent 0x30; the flag is 0x6000 when the signed byte +0xC is not 0 and 0x4000 when it is; the other
 * arguments are 0x200, the byte +1, the area +0xC4, the player's table value (Weapon_get_slot_hit_value, slot 8) | 0x88000000, 0 and 0x80. */
/* Registers current and previous shot positions with extent 0x30.
 * The player's slot-8 value supplies the contact tag; f0C selects mask 0x6000 or 0x4000.
 * Called at initialization and after each live flight step. */
void Shl08_register_collision(StgRec *rec) {
    s16 previous_pos[4]; /* Nearobj_append_pair copies 8 bytes from its third argument: the fourth halfword is never written (stack residue on the PS1) */
    s32 contact_value;

    PS1_RESIDUE(previous_pos[3]);
    contact_value = Weapon_get_slot_hit_value(Player_work, 8);
    previous_pos[0] = *(u16 *)((u8 *)rec + 0x2C); /* PS1-layout: the copy of the position at +0x2C */
    previous_pos[1] = *(u16 *)((u8 *)rec + 0x2E); /* PS1-layout */
    previous_pos[2] = *(u16 *)((u8 *)rec + 0x30); /* PS1-layout */
    if (rec->f0C != 0) { /* matching: the large Nearobj_append_pair call is written in both arms (one call with a local `s32 flag`, assigned from `rec->f0C` just before it, changes 21 listing lines and shrinks the function from 212 to 180 bytes) */
        Nearobj_append_pair((u8 *)rec + 0x14 /* PS1-layout */, 0x30, (u8 *)previous_pos, 0x30, 0x200, 0x6000, rec->f01, (u8 *)rec + 0xC4 /* PS1-layout */, contact_value | 0x88000000, 0, 0x80);
    } else {
        Nearobj_append_pair((u8 *)rec + 0x14 /* PS1-layout */, 0x30, (u8 *)previous_pos, 0x30, 0x200, 0x4000, rec->f01, (u8 *)rec + 0xC4 /* PS1-layout */, contact_value | 0x88000000, 0, 0x80);
    }
}

/* Spawns an effect record (kind 5, f2 0x80, f3 2, f0E 1) when the allocator has a free one: f0D from the table Shl08_impact_variants at the byte
 * D_800B56E4, the position from the caller's halfwords 0x14, 0x16 and 0x18. */
/* Allocates an impact effect at the source position after shot contact.
 * Shl08_impact_variants selects the effect variant using D_800B56E4. */
void Shl08_spawn_impact(ShlSrc *src) {
    StgFx *fx;

    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        fx->flag = 5;
        fx->kind = 0x80;
        fx->f3 = 2;
        fx->f0D = Shl08_impact_variants[D_800B56E4];
        fx->f0E = 1;
        fx->pos.x = src->h14;
        fx->pos.y = src->h16;
        fx->pos.z = src->h18;
    }
}

/* A 0x20-byte slot of the line buffer Effect_take_line_primitive hands out: a shaded 3D line (LINE_G2 code 0x52) from one position to the next, the two z
 * values packed in one word and a texture-page word (PS1-layout, 0x20 bytes). */
typedef struct {
    u32 xy0;        /* 0x00, the x and y halfwords of the first position */
    u32 rgb0;       /* 0x04, colour | code 0x52 */
    u32 xy1;        /* 0x08 */
    u32 rgb1;       /* 0x0C */
    u32 z;          /* 0x10, (z0 << 16) | z1 */
    u32 f14;        /* 0x14 */
    u32 tpage;      /* 0x18, 0xE1000020 */
    u32 f1C;        /* 0x1C */
} ShlTrailLine;
PS1_LAYOUT(ShlTrailLine, 0x20);

u32 *Effect_take_line_primitive(void);
extern u32 Shl08_trail_colours[5]; /* Draws the record's trail as four shaded 3D lines: from the position +0x14 to the first saved position (+0xD4), then between the
 * saved positions +0xD4, +0xDC, +0xE4 and +0xEC, each line coloured from the pair of table entries that fades along the trail. */
/* the trail colours, brightest first */

/* Queues four shaded 3D lines from the shot through its four saved positions.
 * Uses Shl08_trail_colours for fading colours; unavailable line-buffer slots are skipped.
 * Called after each live flight step. */
/* Original-note local names: `i` is now `segment_index`. */
void Shl08_draw_trail(StgRec *rec) {
    ShlTrailLine *line;
    u8 *segment;
    s32 segment_index;

    line = (ShlTrailLine *)Effect_take_line_primitive();
    if (line != NULL) {
        line->xy0 = *(u32 *)&rec->pos;
        line->rgb0 = Shl08_trail_colours[1] | 0x52000000;
        line->xy1 = *(u32 *)((u8 *)rec + 0xD4); /* PS1-layout: the x and y of the first saved position */
        line->rgb1 = Shl08_trail_colours[0];
        line->z = ((u32)(s32)rec->pos.z << 16) | *(u16 *)((u8 *)rec + 0xD8); /* PS1-layout */
        line->tpage = 0xE1000020; /* stored after z: written before it, the constant's store moves ahead of z's loads and takes another register (13 lines per block) */
    }
    for (segment_index = 0; segment_index < 3; segment_index++) {
        line = (ShlTrailLine *)Effect_take_line_primitive();
        if (line != NULL) {
            segment = (u8 *)rec + segment_index * 8; /* PS1-layout: segment i runs between the saved positions at +0xD4 + segment_index * 8 and the next one */
            line->xy0 = *(u32 *)(segment + 0xD4); /* PS1-layout */
            line->rgb0 = Shl08_trail_colours[segment_index + 2] | 0x52000000;
            line->xy1 = *(u32 *)(segment + 0xDC); /* PS1-layout */
            line->rgb1 = Shl08_trail_colours[segment_index + 1];
            line->z = ((u32)*(s16 *)(segment + 0xD8) << 16) | *(u16 *)(segment + 0xE0); /* PS1-layout */
            line->tpage = 0xE1000020; /* stored after z, as above */
        }
    }
}
