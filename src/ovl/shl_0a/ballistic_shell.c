#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "actorhelpers.h"
#include "psyq/libgte.h"
#include "plwork.h"
#include "nearobj.h"

void Hit_queue_target(u8 *rec);
extern u32 Shl0a_state_handlers[];

/* Calls Shl0a_state_handlers[f08](rec), then Hit_queue_target(rec). */
void Stg_dispatch_and_queue_contact(StgHdlRec *rec) {
    PS1_FN(StgHdlFn, Shl0a_state_handlers[rec->first_selector])(rec);
    Hit_queue_target((u8 *)rec);
}

s32 Sound_queue_command_at(s32 id, StgPos *pos);
void Shl_update_shell_contact(StgRec *shell);
extern u8 Shl0a_collision_bounds[0xC];
extern u16 Shl_shell_widths[8];
extern s32 Shl0a_shell_texture_words[8];

/* The spawn of the shell: flags it (f00 |= 0xA, f06 |= 0x20), clears its near-object mask, aims it at the angle of Camera_get_shot_pitch less 0x80 and the
 * record's heading f64, and scales the unit forward vector by the speed Weapon_get_slot_range(player, 0xA) into f44..f48 (the vector itself kept at +0xA4) with an upward pull f4E of 0x200; the
 * position is taken from the high halfwords of the 16.16 words (and copied to +0x90), the player's byte +0x544 picks the word f88 from Shl0a_shell_texture_words and
 * the halfword +0x98 from Shl_shell_widths, the fixed-point position and the position are saved at +0x34 and +0x2C, and the launch sound 0x12F plays. */
void Shl_initialize_ballistic_shell(StgHdlRec *handler) {
    StgRec *shell = (StgRec *)handler;
    PL_WORK *player = (PL_WORK *)Player_work;
    SVECTOR direction;
    VECTOR rotated;
    MATRIX rotation;
    s32 speed;
    s32 x;
    s32 y;
    s32 z;

    shell->f00 |= 0xA;
    shell->f06 |= 0x20;
    Nearobj_mask_clear(shell->f0D);
    shell->fC4 = 0;
    *(s32 *)((u8 *)shell + 0xC8) = 0; /* PS1-layout */
    shell->f78 = PS1_A(Shl0a_collision_bounds);
    direction.vx = Camera_get_shot_pitch() - 0x80;
    direction.vy = shell->f64 & 0xFFF;
    direction.vz = 0;
    RotMatrixYXZ(&direction, &rotation);
    direction.vx = 0;
    direction.vy = 0;
    direction.vz = -0x1000;
    ApplyMatrix(&rotation, &direction, &rotated);
    direction.vx = rotated.vx;
    direction.vy = rotated.vy;
    direction.vz = rotated.vz;
    speed = Weapon_get_slot_range(Player_work, 0xA);
    shell->vel_x = (direction.vx * speed) >> 4;
    shell->vel_y = (direction.vy * speed) >> 4;
    shell->vel_z = (direction.vz * speed) >> 4;
    PS1_RESIDUE(direction.pad);
    *(SVECTOR *)((u8 *)shell + 0xA4) = direction; /* PS1-layout */
    shell->accel_x = 0;
    shell->accel_y = 0x200;
    shell->f50 = 0;
    shell->f88 = Shl0a_shell_texture_words[*((s8 *)player + 0x544)]; /* PS1-layout: the player's signed byte +0x544 (no named field); read as pointer + offset, which marks it an aggregate element so it stays after the f4C..f50 stores: the `*(s8 *)((u8 *)player + 0x544)` spelling moves the load above them and changes 20 lines */
    shell->f8C = 0x2C808080;
    x = ((StgRecPosHalves *)shell)->f1C_hi; /* PS1-layout: the high halfwords of the fixed-point words */
    y = ((StgRecPosHalves *)shell)->f20_hi; /* PS1-layout */
    z = ((StgRecPosHalves *)shell)->f24_hi; /* PS1-layout */
    shell->pos.x = x;
    *(u16 *)((u8 *)shell + 0x90) = x; /* PS1-layout: f90/f94 as halfwords */
    shell->pos.y = y;
    *(u16 *)((u8 *)shell + 0x92) = y; /* PS1-layout */
    shell->pos.z = z;
    *(u16 *)((u8 *)shell + 0x94) = z; /* PS1-layout */
    ((StgMove *)shell)->fix2 = ((StgMove *)shell)->fix;
    ((StgMove *)shell)->pos2 = ((StgMove *)shell)->pos;
    *(u8 *)((u8 *)shell + 0x96) = 0; /* PS1-layout */
    *(u8 *)((u8 *)shell + 0x97) = 0; /* PS1-layout */
    *(u16 *)((u8 *)shell + 0x98) = Shl_shell_widths[*(s8 *)((u8 *)player + 0x544)]; /* PS1-layout: the halfword at +0x98 and the player's byte +0x544 */
    shell->f7C = 0;
    shell->f0B = 0;
    shell->f09 = 0;
    shell->f08++;
    Shl_update_shell_contact(shell);
    Sound_queue_command_at(0x12F, &shell->pos);
}

void Shl_spawn_shell_burst(StgRec *shell);
extern u8 Shl0a_shell_frame_uv[16]; /* 8 byte pairs, indexed by (f0B & 7) * 2 */

/* The ballistic shell's record (PS1-layout): the generic head, then the shell's own copies of the last frame's position at +0x2C
 * and of its 16.16 position words at +0x34 (f1C, f20, f24, f28), and the display position at +0x90 whose two bytes take the
 * frame's pair from Shl0a_shell_frame_uv. A kind type (docs/record-kinds.md, form 2): Shl_update_ballistic_shell casts at each access. */
typedef struct {
    STG_REC_HEAD_PREFIX
    u8 f0F;
    STG_REC_010_B
    StgPos previous_pos;    /* 0x2C */
    StgPos32 previous_fix;  /* 0x34 */
    s16 vel_x;                /* 0x44: the speed x, y, z (f44, f46, f48) */
    s16 vel_y;
    STG_REC_048_GENERIC
    s16 accel_x;
    STG_REC_04E_TO_090
    StgPosUV display_pos;   /* 0x90 */
} Shl0aShellRec;
PS1_LAYOUT(Shl0aShellRec, 0x98);
STATIC_ASSERT(STG_OFF(Shl0aShellRec, previous_pos) == 0x2C, shl0a_shell_off_2c);
STATIC_ASSERT(STG_OFF(Shl0aShellRec, previous_fix) == 0x34, shl0a_shell_off_34);
STATIC_ASSERT(STG_OFF(Shl0aShellRec, accel_y) == 0x4E, shl0a_shell_off_4e);
STATIC_ASSERT(STG_OFF(Shl0aShellRec, display_pos) == 0x90, shl0a_shell_off_90);

/* Per-frame step of the shell: a hit (Contact_probe_and_damage with flag 0x40) or a run-out timer (f7C) ends it (the burst of Shl_spawn_shell_burst, the sound 0x130 at its
 * position, release by Pool_defer_child_effect_free); else the previous fixed-point position and the position are saved at +0x34 and +0x2C, the vertical speed f46 gains
 * f4E, the 16.16 position advances by the speed (f44, f46, f48) << 8, its high halfwords become the position (and its copy at +0x90), and the frame
 * counter f0B picks the byte pair at +0x96/+0x97 from Shl0a_shell_frame_uv before the near-object registration of Shl_update_shell_contact. */
/* FAKEMATCH(frame-pad, D12, ps1-split, edited body): v, dir and out are unused frame locals for the original's 0x20 bytes at sp+16..47 (D5, refused 2026-11-01 / 11-07: its frame sibling shl_06 func_800D8A6C is in another overlay, refused 2026-11-04); the hit arms are two identical if/else arms (F2/D12, refused 2026-11-02, FAKEMATCH by the 2026-11-18 ruling); the high halfwords of the 16.16 words are read through PS1_GET_WORD_HI_U16 (cast-read, R1, user 2026-11-19); the shell's own fields through the Shl0aShellRec kind type (form 2). Functest shl_0a_Shl_update_ballistic_shell stays registered. */
void Shl_update_ballistic_shell(StgHdlRec *header) {
    StgRec *shell = (StgRec *)header;
    s32 x;
    s32 y;
    s32 z;
    s32 idx;
    s32 hit;
    /* unused frame slot shared with the sibling functions shl_06:func_800D8A6C (in other stage overlays): the same 56 B frame, registers saved at sp+48/52, unused local area sp+16..47 */
    VECTOR v;    /* matching: the original's frame holds the 32 bytes of the three vectors of the shell template's homing step (shl_08 Shl08_update_homing_shot), which this shell does not use (without them the frame is 0x18 instead of 0x38) */
    /* unused frame slot shared with the sibling functions shl_06:func_800D8A6C (in other stage overlays): the same 56 B frame, registers saved at sp+48/52, unused local area sp+16..47 */
    SVECTOR dir;
    /* unused frame slot shared with the sibling functions shl_06:func_800D8A6C (in other stage overlays): the same 56 B frame, registers saved at sp+48/52, unused local area sp+16..47 */
    SVECTOR out;

    hit = Contact_probe_and_damage((u8 *)shell, 0x40);
    if ((hit != 0) || (shell->f7C != 0)) {
        /* device: identical if/else arms (D12), refused 2026-11-02 */
        if (hit == 0x7FFF) { /* matching: the shell template tells a 0x7FFF hit (the record's byte +0xC7 set) from a mask hit, as main's func_80043A8C does; here both arms do the same, and the identical arms are kept apart because merging them into their single common body changes 9 lines and shrinks the function from 352 to 348 bytes */
            Shl_spawn_shell_burst(shell);
            Sound_queue_command_at(0x130, &shell->pos);
            Pool_defer_child_effect_free((u8 *)shell);
        } else {
            Shl_spawn_shell_burst(shell);
            Sound_queue_command_at(0x130, &shell->pos);
            Pool_defer_child_effect_free((u8 *)shell);
        }
        return;
    }
    ((Shl0aShellRec *)shell)->previous_fix.x = shell->f1C;
    ((Shl0aShellRec *)shell)->previous_fix.y = shell->f20;
    ((Shl0aShellRec *)shell)->previous_fix.z = shell->f24;
    ((Shl0aShellRec *)shell)->previous_fix.w = shell->f28;
    ((Shl0aShellRec *)shell)->previous_pos = shell->pos;
    shell->vel_y += shell->accel_y; /* f46 is read back below after this store (the original reloads it): caching it in a local changes 34 lines and grows the function from 352 to 356 bytes */
    shell->f1C += (u32)(s32)shell->vel_x << 8;
    shell->f24 += (u32)(s32)shell->vel_z << 8;
    shell->f20 += (u32)(s32)shell->vel_y << 8;
    x = PS1_GET_WORD_HI_U16(shell->f1C); /* the high halfwords of the 16.16 words */
    y = PS1_GET_WORD_HI_U16(shell->f20);
    z = PS1_GET_WORD_HI_U16(shell->f24);
    shell->pos.x = x;
    ((Shl0aShellRec *)shell)->display_pos.x = x;
    shell->pos.z = z;
    ((Shl0aShellRec *)shell)->display_pos.z = z;
    shell->pos.y = y;
    ((Shl0aShellRec *)shell)->display_pos.y = y;
    shell->f0B++;
    idx = (shell->f0B & 7) * 2;
    ((Shl0aShellRec *)shell)->display_pos.u = Shl0a_shell_frame_uv[idx];
    ((Shl0aShellRec *)shell)->display_pos.v = Shl0a_shell_frame_uv[idx + 1];
    Shl_update_shell_contact(shell);
}

extern s8 D_800B56F4;

/* Spawns effect records with Pool_take_small_effect(), each filled only when the allocation is not NULL
 * (kind = 5, f2 = 0x80, f3 = 2, f0E = 1, f38 as below). When D_800B56F4 == 0: one with f0D = 1 and
 * f38 = shell->pos, then four (i = 0 to 3) with f0D = 0 and f38 = shell->pos offset in x by (rcos(i <<
 * 10) * 0x96) >> 12 and in z by (rsin(i << 10) * 0x96) >> 12. Otherwise: one with f0D = 2 and f38
 * = obj->pos, then eight (i = 0 to 7) with f0D = 1 and the offsets from i << 9 with radius 0xFA. */
/* Allocates the shell's termination effects at its position: D_800B56F4 selects
 * a central effect plus four (radius 0x96) or eight (radius 0xFA) radial ones.
 * Called by the flight state when the shell ends. */
void Shl_spawn_shell_burst(StgRec *shell) {
    StgFx *effect;
    s32 i;

    if (D_800B56F4 == 0) {
        effect = (StgFx *)Pool_take_small_effect();
        if (effect != NULL) {
            effect->flag = 5;
            effect->kind = 0x80;
            effect->f3 = 2;
            effect->f0D = 1;
            effect->f0E = 1;
            effect->pos = shell->pos;
        }
        for (i = 0; i < 4; i++) {
            effect = (StgFx *)Pool_take_small_effect();
            if (effect != NULL) {
                effect->flag = 5;
                effect->kind = 0x80;
                effect->f3 = 2;
                effect->f0D = 0;
                effect->f0E = 1;
                effect->pos.x = shell->pos.x + ((rcos((u32)i << 10) * 0x96) >> 12);
                effect->pos.z = shell->pos.z + ((rsin((u32)i << 10) * 0x96) >> 12);
                effect->pos.y = shell->pos.y;
            }
        }
    } else {
        effect = (StgFx *)Pool_take_small_effect();
        if (effect != NULL) {
            effect->flag = 5;
            effect->kind = 0x80;
            effect->f3 = 2;
            effect->f0D = 2;
            effect->f0E = 1;
            effect->pos = shell->pos;
        }
        for (i = 0; i < 8; i++) {
            effect = (StgFx *)Pool_take_small_effect();
            if (effect != NULL) {
                effect->flag = 5;
                effect->kind = 0x80;
                effect->f3 = 2;
                effect->f0D = 1;
                effect->f0E = 1;
                effect->pos.x = shell->pos.x + ((rcos((u32)i << 9) * 0xFA) >> 12);
                effect->pos.z = shell->pos.z + ((rsin((u32)i << 9) * 0xFA) >> 12);
                effect->pos.y = shell->pos.y;
            }
        }
    }
}

/* width = the halfword at +0x98; damage = Weapon_get_slot_hit_value(Player_work, 1); calls Nearobj_append_pair with the
 * position at +0x14, width, the position at +0x2C, width, 0x200, 0x6000 when f0C != 0 (0x4000 otherwise),
 * f01, the area at +0xC4, damage | 0x88000000, 0 and 0x80. */
/* Registers contact between the current and saved shell positions, using its
 * width (+0x98) and the player's slot-1 damage value; f0C selects mask 0x6000 or 0x4000.
 * Called at initialization and by the flight state. */
void Shl_update_shell_contact(StgRec *shell) {
    s32 width = *(u16 *)&shell->f98;
    s32 damage = Weapon_get_slot_hit_value(Player_work, 1);

    if (shell->f0C != 0) { /* matching: the large Nearobj_append_pair call is written in both arms (one call with a conditional flag argument changes 20 listing lines and shrinks the function from 188 to 164 bytes) */
        Nearobj_append_pair((u8 *)shell + 0x14 /* PS1-layout */, width, (u8 *)shell + 0x2C /* PS1-layout */, width, 0x200, 0x6000, shell->f01, (u8 *)shell + 0xC4 /* PS1-layout */, damage | 0x88000000, 0, 0x80);
    } else {
        Nearobj_append_pair((u8 *)shell + 0x14 /* PS1-layout */, width, (u8 *)shell + 0x2C /* PS1-layout */, width, 0x200, 0x4000, shell->f01, (u8 *)shell + 0xC4 /* PS1-layout */, damage | 0x88000000, 0, 0x80);
    }
}
