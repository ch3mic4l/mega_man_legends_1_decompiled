#include "common.h"
#include "ps1ptr.h"
#include "ps1ops.h"
#include "memmap.h"
#include "psyq/libcd.h"
#include "psyq/libgpu.h"
#include "psyq/libsnd.h"
#include "psyq/libgte.h"
#include "stgqueue.h"
#include "stgspawn.h"
#include "stgscroll.h"
#include "scene.h"
#include "cdqueue.h"
#include "gamehelpers.h"
#include "sndseq.h"
#include "actorhelpers.h"
#include "plwork.h"
#include "objhdr.h"
#include "stgreq_ids.h"
#include "ovl/titlectl.h"

extern u8 D_800C4C48[]; /* the record Scene_start_transition sets up, 0x60+ bytes (PS1-layout); declared the same in cd_loader.c */
extern u8 Scene_mode[];
extern u8 D_800C4C51, D_800C4C52, D_800C4C53;
extern s32 D_800C4C54, D_800C4C58, Scene_script_total_frames, Scene_script_first_selector_frames, Scene_script_second_selector_frames, Scene_script_record_address;

/* Starts the requested transition while Player_work.life is nonnegative.
 * Sets the active byte and mode in D_800C4C48, clears its state and counters,
 * and clears 16 words starting at +0x24, including the saved actor slots. */
void Scene_start_transition(s32 mode) {
    u8 *transition;
    s32 *clear_word;
    s32 word_index;

    if (((PL_WORK *)Player_work)->life >= 0) {
        word_index = 15;
        transition = D_800C4C48;
        clear_word = (s32 *)(transition + 0x3C);
        *transition = 1;
        D_800C4C51 = 0;
        D_800C4C50 = 0;
        Scene_mode[0] = mode;
        D_800C4C58 = 0;
        D_800C4C54 = 0;
        Scene_script_second_selector_frames = 0;
        Scene_script_first_selector_frames = 0;
        Scene_script_total_frames = 0;
        D_800C4C4C = 0;
        D_800C4C53 = 0;
        D_800C4C52 = 0;
        Scene_script_record_address = 0;
        do {
            clear_word[9] = 0;
            word_index--;
            clear_word--;
        } while (word_index >= 0);
    }
}

extern s8 Game_scene_skip_allowed;
extern u16 Pad_state_port1_edge;

/* Checks for a scene skip on pad press mask 0x08.
 * The press is accepted if the override byte is set or the current scene's event flag is set. */
s32 Scene_check_skip_request(void) {
    if (Game_scene_skip_allowed != 0 || Sce_flag_test(Scene_mode[0] + 0x380) != 0) {
        if (Pad_state_port1_edge & 8) {
            return 1;
        }
    }
    return 0;
}

/* Does nothing. It is the filler entry of many handler tables of the overlays, which call it as void(TitleCtl *) (the title
 * dispatch, 38 tables), void(StgRec *) (51) or void(s32 *) (6): the PS1 passes whatever a0 holds and nothing is read. One definition has
 * one type, so this one has the title one; on the PC the other two types call their own twins (Scene_idle_handler_stg, Scene_idle_handler_s32,
 * src/pc/runtime/fntwins.c), which PS1_FN picks by the call type, and tools/tablecheck.py knows them. */
void Scene_idle_handler(TitleCtl *ctl) {
}

extern s32 Scene_spawned_actor_mask;
/* The actor address of each of the 32 tracked slots (0x800ACD40..0x800ACDBF). Slot 31's word also carries its own linked label,
 * Scene_spawned_actor_last_address (0x800ACDBC), where the clear below starts. */
extern u32 Scene_spawned_actor_addresses[32];

/* Clears the scene's tracked-slot mask and 32 saved actor addresses.
 * Stage setup calls this before applying the area lock flags.
 * Walk backward from slot 31's word, translating each store. */
void Scene_clear_spawned_actor_tracking(void) {
    u32 slot_address;
    s32 slot_index;

    Scene_spawned_actor_mask = 0;
    slot_index = 0x1F;
    slot_address = PS1_A(&Scene_spawned_actor_addresses[0x1F]);
    do {
        *PS1_P(s32, slot_address) = 0;
        slot_index--;
        slot_address -= 4;
    } while (slot_index >= 0);
}

extern u32 Scene_slot_actors[]; /* extent unknown; incomplete array preserves absolute addressing */

/* Spawns every record of the spawn list `list` (word 0 = the count, word 1 = the address of its 0x14-byte records) with Scene_spawn_record and, for each, copies the slot's actor address (the record's
 * byte 0 picks the slot) from Scene_slot_actors to Scene_spawned_actor_addresses, clears bit 5 of the actor's byte 6 and flags the slot in the mask Scene_spawned_actor_mask (bit 31 - slot); the loop of Scene_spawn_list_entry.
 * Codegen: the dead store `zero = 0` in the loop test and the record address as a u32 sum are what give the registers (found by the permuter, then by hand); `i` is an s16 (an s32 gives 41 differing lines, 204 B instead of 220 B). */
void Scene_spawn_list(void *data) {
    u32 *list = data;
    s16 i; /* s16: an s32 gives 41 differing lines (see above); asm: `sll v0,s1,16; sra v0,v0,16` narrows the counter (s1/v0) that an addiu steps */
    u8 *rec;
    s32 slot;
    u32 word, addr;
    s32 zero;

    if (list[0] != 0) {
        i = 0;
        do {
            addr = i * 0x14 + list[1]; /* PS1-layout: 0x14-byte records */
            rec = PS1_P(u8, addr);
            slot = rec[0]; /* PS1-layout */
            Scene_spawn_record(rec);
            i++;
            word = Scene_spawned_actor_addresses[slot] = Scene_slot_actors[slot];
            PS1_P(ObjHdr, word)->mask &= 0xDF;
            Scene_spawned_actor_mask |= (1U << 31) >> slot;
        } while ((u32)i < list[zero = 0]);
    }
}

/* Spawns one 0x14-byte entry of the scene's actor list through Scene_spawn_record.
 * Saves the actor address for release and sets the slot's bit in Scene_spawned_actor_mask. */
void Scene_spawn_list_entry(u32 *list, s32 index) {
    u8 *records = PS1_P(u8, list[1]);
    s32 slot = (records + index * 0x14)[0]; /* PS1-layout: 0x14-byte records */
    u32 actor_addr;

    Scene_spawn_record(records + index * 0x14);
    actor_addr = Scene_slot_actors[slot];
    Scene_spawned_actor_mask |= (1U << 31) >> slot;
    Scene_spawned_actor_addresses[slot] = actor_addr;
}

/* Flutter calls this before installing the next scene actors. In st19 it
 * runs when flag 0x34 starts the transition to mode 0x42.
 * Walk Scene_spawned_actor_mask from slot 0 and clear each bit after dispatch.
 * Class 0x20 kind 0x10 goes directly to the pool release helper. */
void Scene_release_spawned_actors(void) {
    s32 slot_index = 0;

    if (Scene_spawned_actor_mask != 0) {
        do {
            if (Scene_spawned_actor_mask & ((1U << 31) >> slot_index)) {
                ObjHdr *actor = PS1_P(ObjHdr, Scene_spawned_actor_addresses[slot_index]);
                u8 *actor_bytes = (u8 *)actor; /* PS1-layout: the byte +8 of the actor (past ObjHdr) */
                s32 actor_class = Pool_class_of_id(actor->pool_id);

                switch (actor_class) {
                case 0x40:
                    actor_bytes[8] = 2; /* PS1-layout */
                    PS1_FN(ObjCall, PS1_P(u32, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)))[actor->kind])[actor->sub])(actor);
                    break;
                case 0x20:
                    if (actor->kind != 0x10) {
                        actor_bytes[8] = 2; /* PS1-layout */
                        PS1_FN(ObjCall, PS1_P(u32, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)))[actor->kind])[actor->sub])(actor);
                    } else {
                        Pool_defer_class20_free(actor_bytes);
                    }
                    break;
                case 0x60:
                    actor_bytes[8] = 2; /* PS1-layout */
                    PS1_FN(ObjCall, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)))[actor->kind])(actor);
                    break;
                case 0xE0:
                    actor_bytes[8] = 2; /* PS1-layout */
                    PS1_FN(ObjCall, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)))[actor->kind])(actor);
                    break;
                }
                Scene_spawned_actor_mask &= ~((1U << 31) >> slot_index);
            }
            slot_index++;
        } while (Scene_spawned_actor_mask != 0);
    }
}

/* Releases one tracked actor using the class dispatch from Scene_release_spawned_actors.
 * If the narrowed slot index is marked in Scene_spawned_actor_mask, clear its bit after dispatch. */
void Scene_release_spawned_actor(s32 slot_index) {
    s8 slot = slot_index; /* the asm narrows the argument to a byte (sll/sra 24) */
    if (Scene_spawned_actor_mask & ((1U << 31) >> slot)) {
        ObjHdr *actor = PS1_P(ObjHdr, Scene_spawned_actor_addresses[slot]);
        u8 *actor_bytes = (u8 *)actor; /* PS1-layout: the byte +8 of the actor (past ObjHdr) */

        switch (Pool_class_of_id(actor->pool_id)) {
        case 0x40:
            actor_bytes[8] = 2; /* PS1-layout */
            PS1_FN(ObjCall, PS1_P(u32, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)))[actor->kind])[actor->sub])(actor);
            break;
        case 0x20:
            if (actor->kind != 0x10) {
                actor_bytes[8] = 2; /* PS1-layout */
                PS1_FN(ObjCall, PS1_P(u32, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)))[actor->kind])[actor->sub])(actor);
            } else {
                Pool_defer_class20_free(actor_bytes);
            }
            break;
        case 0x60:
            actor_bytes[8] = 2; /* PS1-layout */
            PS1_FN(ObjCall, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)))[actor->kind])(actor);
            break;
        case 0xE0:
            actor_bytes[8] = 2; /* PS1-layout */
            PS1_FN(ObjCall, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)))[actor->kind])(actor);
            break;
        }
        Scene_spawned_actor_mask &= ~((1U << 31) >> slot);
    }
}

/* Sets the selected flag in the 0x2E0..0x2EB scene group and clears its peers.
 * An argument outside the group clears all twelve flags.
 * Flutter takeoff selects 0x2EB. The first-time st0d setup selects 0x2EA. */
void Sce_flag_select_in_group(u32 selected_flag) {
    u32 group_flag;

    for (group_flag = 0x2E0; group_flag < 0x2EC; group_flag++) {
        if (selected_flag == group_flag) {
            Sce_flag_set(group_flag);
        } else {
            Sce_flag_clear(group_flag);
        }
    }
}

extern u16 Scene_fade_level_steps[]; /* extent unknown; incomplete array preserves absolute addressing */
extern u16 Game_fade_level[]; /* the fade level; extent unknown, an incomplete array keeps absolute addressing */
void Fade_build_darkened_palettes(void);

/* Adds the signed table step selected by step_index to the fade level.
 * Clamps the new level to 0..255 and redraws the darkened palette. */
void Scene_add_fade_step(s32 step_index) {
    s32 level = Game_fade_level[0] + Scene_fade_level_steps[(s16)step_index];

    Game_fade_level[0] = level;
    if ((s16)level < 0) {
        Game_fade_level[0] = 0;
    } else if ((s16)level >= 0x100) {
        Game_fade_level[0] = 0xFF;
    }
    Fade_build_darkened_palettes();
}

/* Updates two scene flags for the slot. The primary flag at slot + 0x7E0
 * follows enable_primary. The secondary flag at slot + 0x7C0 is set
 * only when both enables are set. The table reader passes bits 0 and 1
 * of the second byte as those enables. */
void Scene_update_paired_slot_flags(s32 slot, s32 enable_primary, s32 enable_secondary) {
    if (enable_primary != 0) {
        Sce_flag_set(slot + 0x7E0);
        if (enable_secondary != 0) {
            Sce_flag_set(slot + 0x7C0);
            return;
        }
    } else {
        Sce_flag_clear(slot + 0x7E0);
    }
    Sce_flag_clear(slot + 0x7C0);
}

/* Applies up to eight area lock entries from parallel ID and flag rows.
 * A zero ID ends the row and flag byte 0xFF skips that entry. Otherwise
 * Scene_update_paired_slot_flags applies flag bits 0 and 1 to the two slot families.
 * Equivalence test: src/pc/functest/Scene_apply_area_lock_rows.c. */
/* FAKEMATCH(F1, edited body): the counter and first-table steps each in a one-statement do { } while (0) (refused 2026-11-03; F1 class 2026-11-18) */
void Scene_apply_area_lock_rows(u8 *tab_a, u8 *tab_b) {
    s32 i = 0;

    do {
        u32 a = *tab_a;
        u8 b; /* u8: the original masks the byte for Scene_update_paired_slot_flags's arguments as a byte (u32 or s32 differ) */

        if (a == 0) {
            return;
        }
        b = *tab_b;
        if (b != 0xFF) {
            Scene_update_paired_slot_flags(a, b & 1, (b >> 1) & 1);
        }
        do {
            i++;
        } while (0);
        tab_b++;
        do {
            tab_a++;
        } while (0);
    } while (i < 8);
}

extern u8 Camera_eye_object[], Camera_follow_actor, Camera_follow_slot; /* Camera_eye_object: the camera object (PS1-layout) */
extern u32 Scene_slot_actors[];
extern s32 Camera_motion_pos_x[], Camera_motion_pos_z, Camera_view_offset_x, D_800BC7D4, Camera_view_offset_z, Camera_follow_offset_x, Camera_follow_offset_y, Camera_follow_offset_z;
void Camera_set_orbit_view(s32 *origin, s32 distance, s32 yaw, s32 pitch);
void Camera_aim_scene_at_point(s32 *eye, s32 *target);

/* The camera object at Camera_eye_object, as far as Camera_build_eye reads it (PS1-layout). */
typedef struct {
    u8 pad00[8];
    u8 mode;        /* 0x08: 0 = orbit by the stored angles, else aim at target + offset */
    u8 pad09[0x37];
    s32 orbit[3];   /* 0x40: 16.16 yaw, pitch, distance (their upper halves are passed on) */
    u8 pad4C[0x24];
    s32 target[3];  /* 0x70: 16.16 point */
    u8 pad7C[0x24];
    s32 offset[3];  /* 0xA0: 16.16 offset added to the target */
} CameraEyeObj;
PS1_LAYOUT(CameraEyeObj, 0xAC);

/* Builds the camera eye from its 16.16 position and offset, or follows the
 * selected actor slot and saves the offset position. The camera's mode byte
 * selects between the stored orbit angles and aiming at target + offset; the
 * aim call takes two arguments (CAMHAND1-Q1 (a), user 2026-12-15). */
/* FAKEMATCH(ps1-split, edited body): the upper halves of the three orbit words through PS1_GET_WORD_HI_S16 (R1, user 2026-11-19), and the eye's fourth word left unset as in the original (PS1_RESIDUE: R2, user 2026-11-19). Functest src/pc/functest/Camera_build_eye.c. */
void Camera_build_eye(void) {
    s32 eye[4]; /* VECTOR: the callees copy/read four words (Camera_set_orbit_view, Camera_build_orbit_matrix's vec[3]) */
    s32 target[3];
    s32 eye_z_fixed;
    CameraEyeObj *obj = PS1_P(CameraEyeObj, PS1_A(Camera_eye_object));

    PS1_RESIDUE(eye[3]);
    if (Camera_follow_actor == 0) {
        s32 x = Camera_motion_pos_x[0] + Camera_view_offset_x;
        s32 y = Camera_motion_pos_y[0] + D_800BC7D4;

        eye[0] = x >> 16;
        eye[1] = y >> 16;
        eye[2] = (Camera_motion_pos_z + Camera_view_offset_z) >> 16;
    } else {
        /* the actor's words 7..9 (+0x1C..+0x24, StgMove's fix position) */
        s32 *actor_words = PS1_P(s32, Scene_slot_actors[Camera_follow_slot]);

        Camera_motion_pos_x[0] = actor_words[7] + Camera_follow_offset_x;
        Camera_motion_pos_y[0] = actor_words[8] + Camera_follow_offset_y;
        eye_z_fixed = actor_words[9] + Camera_follow_offset_z;
        eye[0] = Camera_motion_pos_x[0] >> 16;
        eye[1] = Camera_motion_pos_y[0] >> 16;
        Camera_motion_pos_z = eye_z_fixed;
        eye[2] = eye_z_fixed >> 16;
    }
    if (obj->mode == 0) {
        Camera_set_orbit_view(eye, PS1_GET_WORD_HI_S16(obj->orbit[2]), PS1_GET_WORD_HI_S16(obj->orbit[0]),
                              PS1_GET_WORD_HI_S16(obj->orbit[1]));
        return;
    }
    target[0] = (obj->target[0] + obj->offset[0]) >> 16;
    target[1] = (obj->target[1] + obj->offset[1]) >> 16;
    target[2] = (obj->target[2] + obj->offset[2]) >> 16;
    Camera_aim_scene_at_point(eye, target);
}

extern u8 D_800A395C[]; /* [] as in collide_moji_hud.c (one declaration per global) */
extern u8 Camera_aim_mode;
extern s32 Camera_follow_position, Camera_follow_position_y, Camera_follow_position_z, D_800A396C, Camera_yaw[], D_800A3964;
extern s32 Camera_view_offset_x, D_800BC7D4, Camera_view_offset_z, Camera_motion_pos_z, D_800BC750, D_800BC754, D_800BC758, Camera_motion_angle_x, Camera_motion_angle_y, Camera_motion_angle_z;
extern s32 Camera_motion_pos_x[], D_800BC780, D_800BC784, D_800BC788, D_800BC7B0, D_800BC7B4, D_800BC7B8;
void Camera_set_shake_offset(s32 power);

/* Initializes scripted camera motion in mode 3. Saves the current eye and
 * the low 12 bits of each angle as 16.16 values and clears the three rate
 * vectors and the motion flag. The free camera worker adds the supplied
 * 16.16 offsets to the eye. Stage handlers usually pass zero offsets. */
void Camera_init_scene_motion(s32 offset_x, s32 offset_y, s32 offset_z) {
    PC_HOOK(interp_event, 9);
    Camera_view_offset_x = (u32)offset_x << 16;
    D_800A395C[0] = 3;
    D_800BC7D4 = (u32)offset_y << 16;
    Camera_view_offset_z = (u32)offset_z << 16;
    D_800BC758 = 0;
    D_800BC754 = 0;
    D_800BC750 = 0;
    D_800BC788 = 0;
    D_800BC784 = 0;
    D_800BC780 = 0;
    D_800BC7B8 = 0;
    D_800BC7B4 = 0;
    D_800BC7B0 = 0;
    Camera_aim_mode = 0;
    Camera_motion_pos_x[0] = (u32)Camera_follow_position << 16;
    Camera_motion_pos_y[0] = (u32)Camera_follow_position_y << 16;
    Camera_motion_pos_z = (u32)Camera_follow_position_z << 16;
    Camera_motion_angle_x = (Camera_yaw[0] & 0xFFF) << 16;
    Camera_motion_angle_y = (D_800A396C & 0xFFF) << 16;
    Camera_motion_angle_z = (D_800A3964 & 0xFFF) << 16;
    Camera_set_shake_offset(0);
}

extern s32 Camera_motion_pos_x[];
extern s32 Camera_motion_pos_z;

/* Stores x, y and z as the 16.16 fixed-point triple at Camera_motion_pos_x / Camera_motion_pos_y / Camera_motion_pos_z. */
void Camera_set_motion_position(s32 x, s32 y, s32 z) {
    PC_HOOK(interp_event, 22);
    Camera_motion_pos_x[0] = (u32)x << 16;
    Camera_motion_pos_y[0] = (u32)y << 16;
    Camera_motion_pos_z = (u32)z << 16;
}

extern s32 Camera_motion_angle_x;
extern s32 Camera_motion_angle_y;
extern s32 Camera_motion_angle_z;

/* Stores x, y and z as the 16.16 fixed-point triple at Camera_motion_angle_x / Camera_motion_angle_y / Camera_motion_angle_z. */
void Camera_set_motion_angles(s32 x, s32 y, s32 z) {
    PC_HOOK(interp_event, 23);
    Camera_motion_angle_x = (u32)x << 16;
    Camera_motion_angle_y = (u32)y << 16;
    Camera_motion_angle_z = (u32)z << 16;
}

extern s32 Math_heading_quadrant_bases[]; /* the four base angles, 0x800 = half a turn */

/* Computes the 12-bit XZ heading from signed halfword coordinates. The signs
 * of dx and dz select the quadrant and whether to add or subtract catan of the
 * scaled absolute slope. With dx == 0, returns 0x800 for dz >= 0, else 0. */
s32 Math_heading_xz(s32 x0, s32 z0, s32 x1, s32 z1) {
    s32 dx = (s16)x1 - (s16)x0;
    s32 dz = (s16)z1 - (s16)z0;
    s32 scaled_dz = dz * 4096;
    s32 quadrant = 0;

    if (dx < 0) {
        dx = -dx;
        quadrant = 2;
    }
    if (scaled_dz < 0) {
        scaled_dz = -scaled_dz;
        quadrant++;
    }
    if (dx == 0) {
        return (1 - quadrant) * 2048;
    }
    if (quadrant == 0 || quadrant == 3) {
        return Math_heading_quadrant_bases[quadrant] - catan(scaled_dz / dx);
    }
    return catan(scaled_dz / dx) + Math_heading_quadrant_bases[quadrant];
}

/* Equivalence test: src/pc/functest/Scene_alloc_actor_for_slot.c (kept). */
u8 *Pool_take_class20_actor(void);
u8 *Pool_take_class40_actor(void);
u8 *Pool_take_class60_actor(void);
u8 *Pool_take_classE0_object(void);

/* Allocates from the pool selected by the actor class (c). Initializes the
 * live flags, kind byte (b) and class-specific fields from the spawn data (d),
 * then publishes and returns the actor in the requested scene slot (a). */
/* FAKEMATCH(F1, D12, edited body): case 0x20 calls Pool_take_class20_actor in two identical arms of an `if (d)` (F2), and the class 0x20/0x40/0x60 fill sits in a one-statement do { } while (0) (refused 2026-11-02 / 11-03; F1 and F2 classes 2026-11-18) */
u8 *Scene_alloc_actor_for_slot(s32 a, s32 b, s32 c, u8 *d) {
    u8 *act = 0;
    u8 *p;

    switch (c) {
    case 0x20:
        if (d) {
            p = Pool_take_class20_actor();
            break;
        } else {
            p = Pool_take_class20_actor();
            break;
        }
    case 0x40:
        p = Pool_take_class40_actor();
        break;
    case 0xE0:
        p = Pool_take_classE0_object();
        if (p != 0) {
            /* PS1-layout: the actor's bytes +0, +2, +6 and words +0x38, +0x3C; the block's words +0, +4 */
            p[0] = 1;
            p[2] = b;
            p[6] |= 0x20;
            *(s32 *)(p + 0x38) = *(s32 *)d;
            *(s32 *)(p + 0x3C) = *(s32 *)(d + 4);
            act = p;
            Scene_slot_actors[a] = PS1_A(act);
        }
        return act;
    case 0x60:
        p = Pool_take_class60_actor();
        break;
    default:
        return act;
    }
    do {
        if (p != 0) {
            /* PS1-layout: the actor's bytes +0, +2, +6, word +0x14, halfwords +0x18, +0x54, +0x56, +0x58 and words +0x1C, +0x20, +0x24; the block's word +0
             * and halfwords +0, +2, +4, +6 */
            p[0] = 1;
            p[2] = b;
            p[6] |= 0x20;
            *(s32 *)(p + 0x14) = *(s32 *)d;
            *(u16 *)(p + 0x18) = *(u16 *)(d + 4);
            *(s16 *)(p + 0x54) = 0;
            *(s16 *)(p + 0x58) = 0;
            *(u16 *)(p + 0x56) = *(u16 *)(d + 6);
            *(s32 *)(p + 0x1C) = (u32)(s32)*(s16 *)d << 16;
            *(s32 *)(p + 0x20) = (u32)(s32)*(s16 *)(d + 2) << 16;
            *(s32 *)(p + 0x24) = (u32)(s32)*(s16 *)(d + 4) << 16;
            act = p;
            Scene_slot_actors[a] = PS1_A(act);
        }
    } while (0);
    return act;
}

u8 *Scene_alloc_actor_for_slot(s32 a, s32 b, s32 c, u8 *d);

/* Spawns an actor from the record's slot, kind, class and extra data.
 * For classes 0x20, 0x40, 0x60 and 0xE0 also fills actor bytes +3/+4 and word +0xC.
 * Returns the new actor or zero if allocation failed. */
u8 *Scene_spawn_record(u8 *spawn_record) {
    u8 *actor;
    s32 actor_class;

    /* PS1-layout */
    actor = Scene_alloc_actor_for_slot(spawn_record[0], spawn_record[1], spawn_record[3], spawn_record + 0xC); /* PS1-layout */
    if (actor == 0) {
        return 0;
    }
    actor_class = spawn_record[3]; /* PS1-layout */
    switch (actor_class) {
    case 0x20:
    case 0x40:
    case 0x60:
    case 0xE0:
        actor[3] = spawn_record[4]; /* PS1-layout */
        actor[4] = spawn_record[2]; /* PS1-layout */
        *(s32 *)(actor + 0xC) = *(s32 *)(spawn_record + 8); /* PS1-layout */
        break;
    }
    return actor;
}

/* Spawns the supplied record and clears bit 5 of the new actor's byte 6.
 * Restores the previous saved actor address for the slot in the record's
 * first byte and returns the new actor. */
u8 *Scene_spawn_preserving_slot(u8 *spawn_record) {
    u32 saved_actor_addr = Scene_slot_actors[*spawn_record];
    u8 *actor = Scene_spawn_record(spawn_record);

    ((ObjHdr *)actor)->mask &= 0xDF; /* ObjHdr byte 6; Scene_spawn_list clears the same bit */
    Scene_slot_actors[*spawn_record] = saved_actor_addr;
    return actor;
}

extern u8 Camera_eye_object[]; /* the camera object (PS1-layout); declared the same in Camera_build_eye's FUNCTIONAL block */
extern u32 D_800BC7F0[]; /* one word, the address of a word that is -1 while the script is stopped; extent unknown, an incomplete array keeps absolute addressing in the -G32 files */
void Fog_first_setup(void);
void Fog_second_setup(void);
void Fog_third_setup(void);

#define OW(o) (*(s32 *)(camera + (o)))
#define SCENE_W(o) (*(u32 *)(scene_state + (o)))
/* Loads a 3-word vector command (after its head word) into the object's words at a, b and c and steps the script past it. */
#define SCRIPT PS1_P(u32, *(u32 *)(camera + 0xC0))
#define LOAD_VEC(a, b, c)         \
    OW(a) = SCRIPT[1];            \
    OW(b) = SCRIPT[2];            \
    OW(c) = SCRIPT[3];            \
    *(u32 *)(camera + 0xC0) += 0x10

/* Runs camera commands until a frame or selector wait blocks, or opcode 0xFF
 * holds the cursor on the end marker. A stop word of -1 skips command dispatch.
 * Commands update camera controls, motion vectors and fog. The three motion
 * vectors advance by their rates on every call, even while dispatch is stopped. */
/* MATCHING (m7-lane6big2): keep the scene record local, reread the script cursor
 * after stores and put case 0 first. Fixture: src/pc/functest/Camera_step_scene_script.c. */
void Camera_step_scene_script(void) {
    u8 *scene_state = D_800C4C48;
    u8 *camera = Camera_eye_object;
    s32 command_blocked;

    if (PS1_P(s32, D_800BC7F0[0])[0] != -1) {
        command_blocked = 0;
        do {
            u32 command = SCRIPT[0];

            switch (command >> 24) {
            case 0:
                if (SCENE_W(0x14) >= (SCRIPT[0] & ((1u << 24) - 1))) { /* a 24-bit frame count, not a tag address */
                    *(u32 *)(camera + 0xC0) += 4;
                } else {
                    command_blocked = 1;
                }
                break;
            case 1:
                if (scene_state[8] == ((command & 0xFF0000) >> 16) && SCENE_W(0x18) == (command & 0xFFFF)) {
                    *(u32 *)(camera + 0xC0) += 4;
                } else {
                    command_blocked = 1;
                }
                break;
            case 2:
                if (scene_state[9] == ((command & 0xFF0000) >> 16) && SCENE_W(0x1C) == (command & 0xFFFF)) {
                    *(u32 *)(camera + 0xC0) += 4;
                } else {
                    command_blocked = 1;
                }
                break;
            case 3:
                PC_HOOK(interp_event, 10);
                camera[8] = 0;
                *(u32 *)(camera + 0xC0) += 4;
                break;
            case 4:
                PC_HOOK(interp_event, 11);
                camera[8] = 1;
                *(u32 *)(camera + 0xC0) += 4;
                break;
            case 5:
                PC_HOOK(interp_event, 12);
                camera[3] = 0;
                *(u32 *)(camera + 0xC0) += 4;
                break;
            case 6:
                PC_HOOK(interp_event, 13);
                camera[3] = 1;
                *(u32 *)(camera + 0xC0) += 4;
                break;
            case 0x10:
                PC_HOOK(interp_event, 14);
                camera[3] = 0;
                LOAD_VEC(0x10, 0x14, 0x18);
                break;
            case 0x11:
                PC_HOOK(interp_event, 15);
                LOAD_VEC(0x40, 0x44, 0x48);
                break;
            case 0x12:
                LOAD_VEC(0x20, 0x24, 0x28);
                break;
            case 0x13:
                LOAD_VEC(0x50, 0x54, 0x58);
                break;
            case 0x14:
                PC_HOOK(interp_event, 16);
                camera[3] = 1;
                camera[9] = (SCRIPT[0] & 0xFF0000) >> 16;
                LOAD_VEC(0xB0, 0xB4, 0xB8);
                break;
            case 0x15:
                PC_HOOK(interp_event, 17);
                LOAD_VEC(0x70, 0x74, 0x78);
                break;
            case 0x16:
                LOAD_VEC(0x80, 0x84, 0x88);
                break;
            case 0x20:
                Fog_first_setup();
                *(u32 *)(camera + 0xC0) += 4;
                break;
            case 0x21:
                Fog_second_setup();
                *(u32 *)(camera + 0xC0) += 4;
                break;
            case 0x22:
                Fog_third_setup();
                *(u32 *)(camera + 0xC0) += 4;
                break;
            case 0xFF:
                command_blocked = 1;
                break;
            default:
                break; /* an unlisted opcode neither advances nor stops: the original spins on it */
            }
        } while (command_blocked == 0);
    }
    OW(0x10) += OW(0x20);
    OW(0x14) += OW(0x24);
    OW(0x18) += OW(0x28);
    OW(0x40) += OW(0x50);
    OW(0x44) += OW(0x54);
    OW(0x48) += OW(0x58);
    PC_HOOK(interp_target, camera[8], OW(0x70), OW(0x74), OW(0x78), OW(0x80), OW(0x84), OW(0x88)); /* PS1-layout */
    OW(0x70) += OW(0x80);
    OW(0x74) += OW(0x84);
    OW(0x78) += OW(0x88);
}
#undef OW
#undef SCENE_W
#undef LOAD_VEC
#undef SCRIPT

/* Advances all four scene counters for one frame. At the record's duration
 * (signed halfword at +2), takes both selector bytes from the next record,
 * resets the current frame count and clears counters for changed selectors.
 * A duration of -1 keeps the current record. */
void Scene_step_script_record(void) {
    u8 *record = PS1_P(u8, Scene_script_record_address);
    s32 record_frame;

    Scene_script_total_frames++;
    Scene_script_first_selector_frames++;
    Scene_script_second_selector_frames++;
    record_frame = ++D_800C4C58;
    if (*(s16 *)(record + 2) != -1 && *(s16 *)(record + 2) == record_frame) { /* PS1-layout */
        Scene_script_record_address = PS1_A(record + 8); /* PS1-layout */
        if (D_800C4C50 != record[8]) { /* PS1-layout */
            Scene_script_first_selector_frames = 0;
            Scene_script_second_selector_frames = 0;
        }
        D_800C4C50 = record[8]; /* PS1-layout */
        if (D_800C4C51 != record[9]) { /* PS1-layout */
            Scene_script_second_selector_frames = 0;
        }
        D_800C4C51 = record[9]; /* PS1-layout */
        D_800C4C58 = 0;
    }
}

/* Forces the next eight-byte scene script record and clears its frame count.
 * If the first selector changes, both selector counters reset. If only the
 * second selector changes, only Scene_script_second_selector_frames resets. */
void Scene_advance_script_record(void) {
    u8 *current_record = PS1_P(u8, Scene_script_record_address);

    Scene_script_record_address = PS1_A(current_record + 8); /* PS1-layout: the 8-byte script records, the bytes at +0x08/+0x09 of the next one */
    if (D_800C4C50 != current_record[8]) { /* PS1-layout */
        Scene_script_first_selector_frames = 0;
        Scene_script_second_selector_frames = 0;
    }
    D_800C4C50 = current_record[8]; /* PS1-layout */
    if (D_800C4C51 != current_record[9]) { /* PS1-layout */
        Scene_script_second_selector_frames = 0;
    }
    D_800C4C51 = current_record[9]; /* PS1-layout */
    D_800C4C58 = 0;
}

/* Clears the current record's frame count, the two selector counters,
 * and the selector bytes that the stage triggers read. The script cursor
 * and total frame count continue from their current values. Stage transitions
 * call this before switching their selector data. */
void Scene_reset_script_counters(void) {
    D_800C4C58 = 0;
    Scene_script_first_selector_frames = 0;
    Scene_script_second_selector_frames = 0;
    D_800C4C50 = 0;
    D_800C4C51 = 0;
}

extern u32 D_800BC7F0[]; /* one word, the address of a word that is -1 while the script is stopped; extent unknown, an incomplete array keeps absolute addressing in the -G32 files */

/* Installs the first eight-byte scene record and the address of the camera
 * script word that reads -1 when stopped. Copies bytes +0 and +1 of the
 * record into the selectors read by stage triggers. Flutter calls this
 * after releasing the previous scene's actors. */
void Scene_start_script(u8 *first_record, u8 *stop_word) {
    D_800BC7F0[0] = PS1_A(stop_word);
    Scene_script_record_address = PS1_A(first_record);
    /* PS1-layout: the bytes +0x00 and +0x01 of the first record */
    D_800C4C50 = first_record[0];
    D_800C4C51 = first_record[1];
}
