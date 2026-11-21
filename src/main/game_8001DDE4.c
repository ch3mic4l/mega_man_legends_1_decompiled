#include "common.h"
#include "ps1ptr.h"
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

extern u8 D_800C4C48[]; /* the record func_8001DDE4 sets up, 0x60+ bytes (PS1-layout); declared the same in game_80017618.c */
extern u8 D_800C4C49, D_800C4C51, D_800C4C52, D_800C4C53;
extern s32 D_800C4C54, D_800C4C58, Scene_script_total_frames, Scene_script_first_selector_frames, D_800C4C64, Scene_script_record_address;

/* Starts the requested transition while Player_work.life is nonnegative.
 * Sets the active byte and mode in D_800C4C48, clears its state and counters,
 * and clears 16 words starting at +0x24, including the saved actor slots. */
void func_8001DDE4(s32 mode) {
    u8 *transition;
    s32 *clear_word;
    s32 word_index;

    if (((PL_WORK *)D_800B51B0)->life >= 0) {
        word_index = 15;
        transition = D_800C4C48;
        clear_word = (s32 *)(transition + 0x3C);
        *transition = 1;
        D_800C4C51 = 0;
        D_800C4C50 = 0;
        D_800C4C49 = mode;
        D_800C4C58 = 0;
        D_800C4C54 = 0;
        D_800C4C64 = 0;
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

extern s8 D_800C1B6A;
extern u16 D_800C0C2A;

/* Checks for a scene skip on pad press mask 0x08.
 * The press is accepted if the override byte is set or the current scene's event flag is set. */
s32 func_8001DE84(void) {
    if (D_800C1B6A != 0 || Sce_flag_test(D_800C4C49 + 0x380) != 0) {
        if (D_800C0C2A & 8) {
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
extern s32 D_800ACDBC;

/* Clears the scene's tracked-slot mask and 32 saved actor addresses.
 * The cursor is a PS1 address translated per store, ending at the first word. */
void func_8001DEE4(void) {
    u32 slot_addr;
    s32 slots_left;

    Scene_spawned_actor_mask = 0;
    slots_left = 0x1F;
    slot_addr = PS1_A(&D_800ACDBC);
    do {
        *PS1_P(s32, slot_addr) = 0;
        slots_left--;
        slot_addr -= 4;
    } while (slots_left >= 0);
}

extern u32 D_800C4C6C[]; /* extent unknown; incomplete array preserves absolute addressing */
extern u32 D_800ACD40[]; /* extent unknown; incomplete array preserves absolute addressing */

/* Spawns every record of the spawn list `list` (word 0 = the count, word 1 = the address of its 0x14-byte records) with func_8001EAE8 and, for each, copies the slot's actor address (the record's
 * byte 0 picks the slot) from D_800C4C6C to D_800ACD40, clears bit 5 of the actor's byte 6 and flags the slot in the mask Scene_spawned_actor_mask (bit 31 - slot); the loop of Scene_spawn_list_entry.
 * Codegen: the dead store `zero = 0` in the loop test and the record address as a u32 sum are what give the registers (found by the permuter, then by hand); `i` is an s16 (an s32 gives 41 differing lines, 204 B instead of 220 B). */
void func_8001DF10(void *data) {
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
            func_8001EAE8(rec);
            i++;
            word = D_800ACD40[slot] = D_800C4C6C[slot];
            PS1_P(u8, word)[6] &= 0xDF;
            Scene_spawned_actor_mask |= (1U << 31) >> slot;
        } while ((u32)i < list[zero = 0]);
    }
}

/* Spawns one 0x14-byte entry of the scene's actor list through func_8001EAE8.
 * Saves the actor address for release and sets the slot's bit in Scene_spawned_actor_mask. */
void Scene_spawn_list_entry(u32 *list, s32 index) {
    u8 *records = PS1_P(u8, list[1]);
    s32 slot = (records + index * 0x14)[0]; /* PS1-layout: 0x14-byte records */
    u32 actor_addr;

    func_8001EAE8(records + index * 0x14);
    actor_addr = D_800C4C6C[slot];
    Scene_spawned_actor_mask |= (1U << 31) >> slot;
    D_800ACD40[slot] = actor_addr;
}

/* Releases the actors tracked by Scene_spawned_actor_mask, from slot 0 upward.
 * Sends the actor to its class-specific release handler, then clears the slot bit.
 * The class 0x20 kind 0x10 actor goes directly to the pool release helper. */
void func_8001E068(void) {
    s32 slot = 0;

    if (Scene_spawned_actor_mask != 0) {
        do {
            if (Scene_spawned_actor_mask & ((1U << 31) >> slot)) {
                ObjHdr *actor = PS1_P(ObjHdr, D_800ACD40[slot]);
                u8 *actor_bytes = (u8 *)actor; /* PS1-layout: the bytes +1 and +8 of the actor */
                s32 class = func_8002FE74(actor_bytes[1]); /* PS1-layout */

                switch (class) {
                case 0x40:
                    actor_bytes[8] = 2; /* PS1-layout */
                    PS1_FN(ObjCall, PS1_P(u32, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)))[actor->kind])[actor->sub])(actor);
                    break;
                case 0x20:
                    if (actor->kind != 0x10) {
                        actor_bytes[8] = 2; /* PS1-layout */
                        PS1_FN(ObjCall, PS1_P(u32, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)))[actor->kind])[actor->sub])(actor);
                    } else {
                        func_80031824(actor_bytes);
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
            slot++;
        } while (Scene_spawned_actor_mask != 0);
    }
}

/* Releases one tracked actor using the class dispatch from func_8001E068.
 * If the narrowed slot index is marked in Scene_spawned_actor_mask, clear its bit after dispatch. */
void func_8001E20C(s32 slot_index) {
    s8 slot = slot_index; /* the asm narrows the argument to a byte (sll/sra 24) */
    if (Scene_spawned_actor_mask & ((1U << 31) >> slot)) {
        ObjHdr *actor = PS1_P(ObjHdr, D_800ACD40[slot]);
        u8 *actor_bytes = (u8 *)actor; /* PS1-layout: the bytes +1 and +8 of the actor */

        switch (func_8002FE74(actor_bytes[1])) { /* PS1-layout */
        case 0x40:
            actor_bytes[8] = 2; /* PS1-layout */
            PS1_FN(ObjCall, PS1_P(u32, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)))[actor->kind])[actor->sub])(actor);
            break;
        case 0x20:
            if (actor->kind != 0x10) {
                actor_bytes[8] = 2; /* PS1-layout */
                PS1_FN(ObjCall, PS1_P(u32, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)))[actor->kind])[actor->sub])(actor);
            } else {
                func_80031824(actor_bytes);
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
 * An argument outside the group clears all twelve flags. */
void func_8001E390(u32 selected_flag) {
    u32 flag;

    for (flag = 0x2E0; flag < 0x2EC; flag++) {
        if (selected_flag == flag) {
            func_8001DA8C(flag);
        } else {
            func_8001DCD0(flag);
        }
    }
}

extern u16 Scene_fade_level_steps[]; /* extent unknown; incomplete array preserves absolute addressing */
extern u16 D_800C1B70[]; /* the fade level; extent unknown, an incomplete array keeps absolute addressing */
void Fade_build_darkened_palettes(void);

/* Adds the signed table step selected by step_index to the fade level.
 * Clamps the new level to 0..255 and redraws the darkened palette. */
void func_8001E3F0(s32 step_index) {
    s32 level = D_800C1B70[0] + Scene_fade_level_steps[(s16)step_index];

    D_800C1B70[0] = level;
    if ((s16)level < 0) {
        D_800C1B70[0] = 0;
    } else if ((s16)level >= 0x100) {
        D_800C1B70[0] = 0xFF;
    }
    Fade_build_darkened_palettes();
}

/* Updates two scene flags for the slot. The primary flag at slot + 0x7E0
 * follows enable_primary. The secondary flag at slot + 0x7C0 is set
 * only when both enables are set. The table reader passes bits 0 and 1
 * of the second byte as those enables. */
void func_8001E460(s32 slot, s32 enable_primary, s32 enable_secondary) {
    if (enable_primary != 0) {
        func_8001DA8C(slot + 0x7E0);
        if (enable_secondary != 0) {
            func_8001DA8C(slot + 0x7C0);
            return;
        }
    } else {
        func_8001DCD0(slot + 0x7E0);
    }
    func_8001DCD0(slot + 0x7C0);
}

/* Walks up to eight byte pairs and passes each first byte and the
 * second byte's low two bits to func_8001E460. Stops at a zero first
 * byte and skips pairs with a second byte of 0xFF.
 * Equivalence test: src/pc/functest/func_8001E4C4.c. */
/* FAKEMATCH(F1, edited body): the counter and first-table steps each in a one-statement do { } while (0) (refused 2026-11-03; F1 class 2026-11-18) */
void func_8001E4C4(u8 *tab_a, u8 *tab_b) {
    s32 i = 0;

    do {
        u32 a = *tab_a;
        u8 b; /* u8: the original masks the byte for func_8001E460's arguments as a byte (u32 or s32 differ) */

        if (a == 0) {
            return;
        }
        b = *tab_b;
        if (b != 0xFF) {
            func_8001E460(a, b & 1, (b >> 1) & 1);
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

/* Builds the camera eye from its 16.16 position and offset, or follows the
 * selected actor slot and saves the offset position. Camera byte +8 selects
 * between the stored angles and a target vector. */
#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. */
extern u8 D_800BC730[], D_800BC733, D_800BC739; /* D_800BC730: an object record (PS1-layout) */
extern u32 D_800C4C6C[];
extern s32 D_800BC740, D_800BC748, D_800BC7D0, D_800BC7D4, D_800BC7D8, D_800BC7E0, D_800BC7E4, D_800BC7E8;
void Camera_set_orbit_view(s32 *origin, s32 distance, s32 yaw, s32 pitch);
void Camera_aim_scene_at_point(s32 *arg0, s32 *arg1, s32 arg2, void *arg3);

void func_8001E550(void) {
    s32 eye[4]; /* VECTOR: the callees copy/read four words (Camera_set_orbit_view, func_80037FB4's vec[3]) */
    s32 target[3];
    s32 eye_z_fixed, target_z_offset;
    u8 *obj = D_800BC730;

    /* The original leaves this fourth stack word uninitialised, so eye[3] reaches D_800A39A0 / D_80098678[3] with whatever the stack held;
     * zero here is a deliberate value, and the boot RAM compare may see that word differ. */
    eye[3] = 0;

    if (D_800BC733 == 0) {
        s32 x = D_800BC740 + D_800BC7D0;
        s32 y = D_800BC744[0] + D_800BC7D4;

        eye[0] = x >> 16;
        eye[1] = y >> 16;
        eye_z_fixed = D_800BC748 + D_800BC7D8;
    } else {
        u8 *t = PS1_P(u8, D_800C4C6C[D_800BC739]);

        D_800BC740 = *(s32 *)(t + 0x1C) + D_800BC7E0; /* PS1-layout */
        D_800BC744[0] = *(s32 *)(t + 0x20) + D_800BC7E4;
        eye[0] = D_800BC740 >> 16;
        eye[1] = D_800BC744[0] >> 16;
        eye_z_fixed = *(s32 *)(t + 0x24) + D_800BC7E8; /* PS1-layout */
        D_800BC748 = eye_z_fixed;
    }
    eye[2] = eye_z_fixed >> 16;
    if (obj[8] == 0) {
        Camera_set_orbit_view(eye, *(s16 *)(obj + 0x4A), *(s16 *)(obj + 0x42), *(s16 *)(obj + 0x46)); /* PS1-layout */
        return;
    }
    target[0] = (*(s32 *)(obj + 0x70) + *(s32 *)(obj + 0xA0)) >> 16;
    target[1] = (*(s32 *)(obj + 0x74) + *(s32 *)(obj + 0xA4)) >> 16;
    target_z_offset = *(s32 *)(obj + 0xA8);
    target[2] = (*(s32 *)(obj + 0x78) + target_z_offset) >> 16;
    Camera_aim_scene_at_point(eye, target, target_z_offset, obj);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001DDE4", func_8001E550);
#endif

extern u8 D_800A395C[]; /* [] as in game_800485E4.c (one declaration per global) */
extern u8 D_800BC738;
extern s32 D_800A39A0, D_800A39A4, D_800A39A8, D_800A396C, D_800A3968, D_800A3964;
extern s32 D_800BC7D0, D_800BC7D4, D_800BC7D8, D_800BC748, D_800BC750, D_800BC754, D_800BC758, D_800BC770, D_800BC774, D_800BC778;
extern s32 D_800BC740, D_800BC780, D_800BC784, D_800BC788, D_800BC7B0, D_800BC7B4, D_800BC7B8;
void func_800398E0(s32 arg0);

/* Initializes scripted camera motion in mode 3. Saves the current eye and
 * the low 12 bits of each angle as 16.16 values and clears the three rate
 * vectors and the motion flag. The free camera worker adds the supplied
 * 16.16 offsets to the eye. Stage handlers usually pass zero offsets. */
void func_8001E6C0(s32 offset_x, s32 offset_y, s32 offset_z) {
    D_800BC7D0 = (u32)offset_x << 16;
    D_800A395C[0] = 3;
    D_800BC7D4 = (u32)offset_y << 16;
    D_800BC7D8 = (u32)offset_z << 16;
    D_800BC758 = 0;
    D_800BC754 = 0;
    D_800BC750 = 0;
    D_800BC788 = 0;
    D_800BC784 = 0;
    D_800BC780 = 0;
    D_800BC7B8 = 0;
    D_800BC7B4 = 0;
    D_800BC7B0 = 0;
    D_800BC738 = 0;
    D_800BC740 = (u32)D_800A39A0 << 16;
    D_800BC744[0] = (u32)D_800A39A4 << 16;
    D_800BC748 = (u32)D_800A39A8 << 16;
    D_800BC770 = (D_800A3968 & 0xFFF) << 16;
    D_800BC774 = (D_800A396C & 0xFFF) << 16;
    D_800BC778 = (D_800A3964 & 0xFFF) << 16;
    func_800398E0(0);
}

extern s32 D_800BC740;
extern s32 D_800BC748;

/* Stores x, y and z as the 16.16 fixed-point triple at D_800BC740 / D_800BC744 / D_800BC748. */
void Camera_set_motion_position(s32 x, s32 y, s32 z) {
    D_800BC740 = (u32)x << 16;
    D_800BC744[0] = (u32)y << 16;
    D_800BC748 = (u32)z << 16;
}

extern s32 D_800BC770;
extern s32 D_800BC774;
extern s32 D_800BC778;

/* Stores x, y and z as the 16.16 fixed-point triple at D_800BC770 / D_800BC774 / D_800BC778. */
void Camera_set_motion_angles(s32 x, s32 y, s32 z) {
    D_800BC770 = (u32)x << 16;
    D_800BC774 = (u32)y << 16;
    D_800BC778 = (u32)z << 16;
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

/* Equivalence test: src/pc/functest/func_8001E968.c (kept). */
u8 *func_80031418(void);
u8 *func_80031498(void);
u8 *func_80031518(void);
u8 *Pool_take_classE0_object(void);

/* Allocates from the pool selected by the actor class (c). Initializes the
 * live flags, kind byte (b) and class-specific fields from the spawn data (d),
 * then publishes and returns the actor in the requested scene slot (a). */
/* FAKEMATCH(F1, D12, edited body): case 0x20 calls func_80031418 in two identical arms of an `if (d)` (F2), and the class 0x20/0x40/0x60 fill sits in a one-statement do { } while (0) (refused 2026-11-02 / 11-03; F1 and F2 classes 2026-11-18) */
u8 *func_8001E968(s32 a, s32 b, s32 c, u8 *d) {
    u8 *act = 0;
    u8 *p;

    switch (c) {
    case 0x20:
        if (d) {
            p = func_80031418();
            break;
        } else {
            p = func_80031418();
            break;
        }
    case 0x40:
        p = func_80031498();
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
            D_800C4C6C[a] = PS1_A(act);
        }
        return act;
    case 0x60:
        p = func_80031518();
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
            D_800C4C6C[a] = PS1_A(act);
        }
    } while (0);
    return act;
}

u8 *func_8001E968(s32 a, s32 b, s32 c, u8 *d);

/* Spawns an actor from the record's slot, kind, class and extra data.
 * For classes 0x20, 0x40, 0x60 and 0xE0 also fills actor bytes +3/+4 and word +0xC.
 * Returns the new actor or zero if allocation failed. */
u8 *func_8001EAE8(u8 *spawn_record) {
    u8 *actor;
    s32 actor_class;

    /* PS1-layout */
    actor = func_8001E968(spawn_record[0], spawn_record[1], spawn_record[3], spawn_record + 0xC); /* PS1-layout */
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
u8 *func_8001EB98(u8 *spawn_record) {
    u32 saved_actor_addr = D_800C4C6C[*spawn_record];
    u8 *actor = func_8001EAE8(spawn_record);

    actor[6] &= 0xDF; /* PS1-layout */
    D_800C4C6C[*spawn_record] = saved_actor_addr;
    return actor;
}

extern u8 D_800BC730[]; /* the camera object (PS1-layout); declared the same in func_8001E550's FUNCTIONAL block */
extern u32 D_800BC7F0[]; /* one word, the address of a word that is -1 while the script is stopped; extent unknown, an incomplete array keeps absolute addressing in the -G32 files */
void func_8003697C(void);
void Fog_second_setup(void);
void Fog_third_setup(void);

#define OW(o) (*(s32 *)(obj + (o)))
#define SCENE_W(o) (*(u32 *)(scene + (o)))
/* Loads a 3-word vector command (after its head word) into the object's words at a, b and c and steps the script past it. */
#define SCRIPT PS1_P(u32, *(u32 *)(obj + 0xC0))
#define LOAD_VEC(a, b, c)         \
    OW(a) = SCRIPT[1];            \
    OW(b) = SCRIPT[2];            \
    OW(c) = SCRIPT[3];            \
    *(u32 *)(obj + 0xC0) += 0x10

/* The camera script player for the object D_800BC730 (PS1-layout; the script pointer is the PS1 address in its word at +0xC0), unless the
 * word D_800BC7F0 points to is -1: runs commands until one blocks. A command is a word whose top byte is the opcode: 0 waits until the scene
 * record's frame word (+0x14) reaches the low 24 bits (an unlisted opcode does nothing and is read again, as in the original); 1 and 2 wait for the scene's bytes +8 / +9 (operand byte) and
 * words +0x18 / +0x1C (operand halfword); 3 and 4 set the object byte +8, 5 and 6 its byte +3; 0x10..0x16 load a 16-byte vector command into
 * the object's position, rate or camera words (0x10 and 0x14 also set byte +3, 0x14 its byte +9); 0x20..0x22 call the fog set-ups; 0xFF stops. Then
 * the three position vectors (+0x10, +0x40, +0x70) are advanced by their rates (+0x20, +0x50, +0x80).
 * MATCHING (m7-lane6big2): the scene record is held in a pointer local, every read of the script goes through the object's word (the asm
 * reloads it after each store: case 0, 0x14 and the vector loads), and case 0 comes first (the asm's block order). Equivalence test (kept
 * from the FUNCTIONAL stage): src/pc/functest/func_8001EC0C.c. */
void func_8001EC0C(void) {
    u8 *scene = D_800C4C48;
    u8 *obj = D_800BC730;
    s32 stop_this_frame;

    if (PS1_P(s32, D_800BC7F0[0])[0] != -1) {
        stop_this_frame = 0;
        do {
            u32 command = SCRIPT[0];

            switch (command >> 24) {
            case 0:
                if (SCENE_W(0x14) >= (SCRIPT[0] & ((1u << 24) - 1))) { /* a 24-bit frame count, not a tag address */
                    *(u32 *)(obj + 0xC0) += 4;
                } else {
                    stop_this_frame = 1;
                }
                break;
            case 1:
                if (scene[8] == ((command & 0xFF0000) >> 16) && SCENE_W(0x18) == (command & 0xFFFF)) {
                    *(u32 *)(obj + 0xC0) += 4;
                } else {
                    stop_this_frame = 1;
                }
                break;
            case 2:
                if (scene[9] == ((command & 0xFF0000) >> 16) && SCENE_W(0x1C) == (command & 0xFFFF)) {
                    *(u32 *)(obj + 0xC0) += 4;
                } else {
                    stop_this_frame = 1;
                }
                break;
            case 3:
                obj[8] = 0;
                *(u32 *)(obj + 0xC0) += 4;
                break;
            case 4:
                obj[8] = 1;
                *(u32 *)(obj + 0xC0) += 4;
                break;
            case 5:
                obj[3] = 0;
                *(u32 *)(obj + 0xC0) += 4;
                break;
            case 6:
                obj[3] = 1;
                *(u32 *)(obj + 0xC0) += 4;
                break;
            case 0x10:
                obj[3] = 0;
                LOAD_VEC(0x10, 0x14, 0x18);
                break;
            case 0x11:
                LOAD_VEC(0x40, 0x44, 0x48);
                break;
            case 0x12:
                LOAD_VEC(0x20, 0x24, 0x28);
                break;
            case 0x13:
                LOAD_VEC(0x50, 0x54, 0x58);
                break;
            case 0x14:
                obj[3] = 1;
                obj[9] = (SCRIPT[0] & 0xFF0000) >> 16;
                LOAD_VEC(0xB0, 0xB4, 0xB8);
                break;
            case 0x15:
                LOAD_VEC(0x70, 0x74, 0x78);
                break;
            case 0x16:
                LOAD_VEC(0x80, 0x84, 0x88);
                break;
            case 0x20:
                func_8003697C();
                *(u32 *)(obj + 0xC0) += 4;
                break;
            case 0x21:
                Fog_second_setup();
                *(u32 *)(obj + 0xC0) += 4;
                break;
            case 0x22:
                Fog_third_setup();
                *(u32 *)(obj + 0xC0) += 4;
                break;
            case 0xFF:
                stop_this_frame = 1;
                break;
            default:
                break; /* an unlisted opcode neither advances nor stops: the original spins on it */
            }
        } while (stop_this_frame == 0);
    }
    OW(0x10) += OW(0x20);
    OW(0x14) += OW(0x24);
    OW(0x18) += OW(0x28);
    OW(0x40) += OW(0x50);
    OW(0x44) += OW(0x54);
    OW(0x48) += OW(0x58);
    OW(0x70) += OW(0x80);
    OW(0x74) += OW(0x84);
    OW(0x78) += OW(0x88);
}
#undef OW
#undef SCENE_W
#undef LOAD_VEC
#undef SCRIPT

/* Advances the four scene counters for one frame. The signed halfword at +2
 * holds the current record's duration, with -1 marking the end. On the frame
 * that reaches the duration, advances by eight bytes and resets the frame
 * counter and any counters tied to the changed selector bytes. */
void func_8001F070(void) {
    u8 *record = PS1_P(u8, Scene_script_record_address);
    s32 frame;

    Scene_script_total_frames++;
    Scene_script_first_selector_frames++;
    D_800C4C64++;
    frame = ++D_800C4C58;
    if (*(s16 *)(record + 2) != -1 && *(s16 *)(record + 2) == frame) { /* PS1-layout */
        Scene_script_record_address = PS1_A(record + 8); /* PS1-layout */
        if (D_800C4C50 != record[8]) { /* PS1-layout */
            Scene_script_first_selector_frames = 0;
            D_800C4C64 = 0;
        }
        D_800C4C50 = record[8]; /* PS1-layout */
        if (D_800C4C51 != record[9]) { /* PS1-layout */
            D_800C4C64 = 0;
        }
        D_800C4C51 = record[9]; /* PS1-layout */
        D_800C4C58 = 0;
    }
}

/* Forces the next eight-byte scene script record and clears its frame count.
 * If the first selector changes, both selector counters reset. If only the
 * second selector changes, only D_800C4C64 resets. */
void func_8001F158(void) {
    u8 *record = PS1_P(u8, Scene_script_record_address);

    Scene_script_record_address = PS1_A(record + 8); /* PS1-layout: the 8-byte script records, the bytes at +0x08/+0x09 of the next one */
    if (D_800C4C50 != record[8]) { /* PS1-layout */
        Scene_script_first_selector_frames = 0;
        D_800C4C64 = 0;
    }
    D_800C4C50 = record[8]; /* PS1-layout */
    if (D_800C4C51 != record[9]) { /* PS1-layout */
        D_800C4C64 = 0;
    }
    D_800C4C51 = record[9]; /* PS1-layout */
    D_800C4C58 = 0;
}

/* Clears the current record's frame count, the two selector counters,
 * and the selector bytes that the stage triggers read. The script cursor
 * and total frame count continue from their current values. */
void func_8001F1DC(void) {
    D_800C4C58 = 0;
    Scene_script_first_selector_frames = 0;
    D_800C4C64 = 0;
    D_800C4C50 = 0;
    D_800C4C51 = 0;
}

extern u32 D_800BC7F0[]; /* one word, the address of a word that is -1 while the script is stopped; extent unknown, an incomplete array keeps absolute addressing in the -G32 files */

/* Starts a scene script: D_800BC7F0 is the address `stop_word` (the word that is -1 while the script is stopped), Scene_script_record_address the address of the current
 * 8-byte record `records` (the script's first record, which func_8001F070 / func_8001F158 then step through), and the bytes at +0x00/+0x01 of that first
 * record are taken over into D_800C4C50/D_800C4C51 (the byte pair the stage triggers compare with, scene.h). Called by the overlays that run a camera or
 * scene script (st15, st1b, st1e). */
void func_8001F20C(u8 *records, u8 *stop_word) {
    D_800BC7F0[0] = PS1_A(stop_word);
    Scene_script_record_address = PS1_A(records);
    /* PS1-layout: the bytes +0x00 and +0x01 of the first record */
    D_800C4C50 = records[0];
    D_800C4C51 = records[1];
}
