#include "common.h"
#include "ovl/stgrec.h"
#include "nearobj.h"
#include "gamehelpers.h"
#include "stgmove.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "cdring.h"
#include "psyq/libc.h"
#include "psyq/libgte.h"
#include "seekrec.h"
#include "scene.h"
#include "plwork.h"
#include "actorhelpers.h"
#include "actoranim.h"
#include "gauge.h"
#include "cornerrec.h"

/* DATA-OK: code, not data. The hex literals here are field offsets, masks and addresses of actor records; the unit passed the hygiene check's 1024-literal limit as more of
 * its functions became C. */

void Actor_stage_reset(void *actor, s32 restore_save);

/* Actor_stage_reset on the player work Player_work, passing restore_save on. */
void Player_stage_reset(s32 restore_save) {
    Actor_stage_reset(Player_work, restore_save);
}



typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */

typedef struct {
    u32 w[4];
} Words16; /* aligned 16-byte copy unit */

typedef struct {
    u8 b0, pad1;
    union { s16 h; u8 b[2]; } h2;
    s16 h4;
    u8 b6, pad7;
    u32 w8, wC;
    u8 pad10[0x6E - 0x10];
    s16 h6E;
    u8 pad70[4];
    u8 b74, b75, b76, b77;
    u32 addr78;
    u8 pad7C[0xB0 - 0x7C];
    s16 hB0;
    u8 padB2[0xBD - 0xB2];
    u8 bBD;
    u8 padBE[0x110 - 0xBE];
    u8 b110, b111;
    u8 pad112[0x16A - 0x112];
    u8 b16A, b16B, b16C;
    u8 pad16D[3];
    u8 b170, b171, b172, b173;
    u8 pad174[0x184 - 0x174];
    u32 w184;
    u8 pad188[0x449 - 0x188];
    u8 b449;
    u8 pad44A[2];
    u8 b44C, pad44D, b44E, b44F;
    u32 w450;
    u32 w454[8];
    u32 w474[32];
    u32 w4F4[64];
} ActorInit;
PS1_LAYOUT(ActorInit, 0x5F4);

/* The save image staged in Cd_sector_ring: the fields Actor_stage_reset copies out (PS1-layout offsets from the ring's start). */
typedef struct {
    u8 pad0[0x1CE];
    u16 h1CE;
    u8 pad1D0[4];
    u8 b1D4, b1D5, b1D6, pad1D7, b1D8, b1D9, b1DA, b1DB, b1DC, pad1DD, b1DE, b1DF;
    u8 pad1E0[0x208 - 0x1E0];
    u32 w208;
    u32 src20C[8]; /* 0x20C..0x22B */
} SaveStage;
PS1_LAYOUT(SaveStage, 0x22C); /* the view's extent (up to the last word copied out), not the size of the staged save image */

extern u32 Pool_player_in_use[]; /* outside the gp window: [] */
extern u8 D_80097D90[];
extern s8 D_800C1B92[]; /* inside Game_work; [] keeps it outside the gp window */
void Memory_range_zero(void *first, void *last);
void Memory_copy_blocks32(void *src, void *dst, s32 blocks);
void Player_reset_weapon_slots(u8 *player);

/* Reset an actor for a new stage; copy row Game_pad_mask_selection of Actor_pad_mask_rows into it with Actor_pad_masks_load.
 * Use defaults when restore_save is zero; otherwise read Cd_sector_ring.
 * Call Player_reset_weapon_slots for defaults or Player_refill_selected_weapon after restoration. */
void Actor_stage_reset(void *actor, s32 restore_save) {
    SaveStage *save_image;

    Pool_player_in_use[0] = 1u << 31; /* a flag word; bit 31 only */
    save_image = (SaveStage *)Cd_sector_ring.bytes;
    if (D_800C1B92[0] & 0x80) {
        ((ActorInit *)actor)->b0 = 0;
        ((ActorInit *)actor)->b6 = 0;
    } else {
        ((ActorInit *)actor)->b0 = 3;
        ((ActorInit *)actor)->b6 = 3;
        ((ActorInit *)actor)->h2.h = 0;
        ((ActorInit *)actor)->h4 = 0;
        ((ActorInit *)actor)->wC = 0;
        ((ActorInit *)actor)->w8 = 0;
    }
    ((ActorInit *)actor)->addr78 = PS1_A(D_80097D90);
    ((ActorInit *)actor)->bBD = 0;
    ((ActorInit *)actor)->b75 = 0;
    ((ActorInit *)actor)->b74 = 0;
    ((ActorInit *)actor)->b77 = 0;
    ((ActorInit *)actor)->b76 = 0;
    ((ActorInit *)actor)->w184 = 0;
    ((ActorInit *)actor)->b110 = 0;
    ((ActorInit *)actor)->b111 = 0;
    ((ActorInit *)actor)->b449 = 0;
    if ((u8 *)actor == Player_work) {
        ((ActorInit *)actor)->h2.b[0] = 0;
    } else {
        ((ActorInit *)actor)->h2.b[0] = 1;
    }
    Actor_pad_masks_load((CornerRec *)actor, Game_pad_mask_selection[0]);
    if (restore_save == 0) {
        ((ActorInit *)actor)->hB0 = 0x50;
        ((ActorInit *)actor)->h6E = 0x50;
        ((ActorInit *)actor)->b16A = 0;
        ((ActorInit *)actor)->b16B = 0;
        ((ActorInit *)actor)->b16C = 0;
        ((ActorInit *)actor)->b170 = 0;
        ((ActorInit *)actor)->b172 = 0;
        ((ActorInit *)actor)->b171 = 0;
        ((ActorInit *)actor)->b173 = 1;
        ((ActorInit *)actor)->b44C = 0;
        ((ActorInit *)actor)->b44E = 0;
        ((ActorInit *)actor)->w450 = 0;
        Memory_range_zero(&((ActorInit *)actor)->w454[0], &((ActorInit *)actor)->w454[1]);
        Memory_range_zero(&((ActorInit *)actor)->w474[0], &((ActorInit *)actor)->w474[15]); /* inclusive: the last word cleared is +0x4B0 */
        Player_reset_weapon_slots((u8 *)actor);
    } else {
        ((ActorInit *)actor)->h6E = ((ActorInit *)actor)->hB0 = save_image->h1CE;
        ((ActorInit *)actor)->b16A = save_image->b1D4;
        ((ActorInit *)actor)->b16B = save_image->b1D5;
        ((ActorInit *)actor)->b16C = save_image->b1D6;
        ((ActorInit *)actor)->b170 = save_image->b1D8;
        ((ActorInit *)actor)->b171 = save_image->b1D9;
        ((ActorInit *)actor)->b172 = save_image->b1DA;
        ((ActorInit *)actor)->b173 = save_image->b1DB;
        ((ActorInit *)actor)->b44C = save_image->b1DC;
        ((ActorInit *)actor)->b44E = save_image->b1DE;
        ((ActorInit *)actor)->b44F = save_image->b1DF;
        ((ActorInit *)actor)->w450 = save_image->w208;
        Memory_copy_blocks32(save_image->src20C, ((ActorInit *)actor)->w454, 1);
        Memory_copy_blocks32((u8 *)save_image + 0x1C80, ((ActorInit *)actor)->w474, 4); /* PS1-layout */
        Memory_copy_blocks32((u8 *)save_image + 0x22C, ((ActorInit *)actor)->w4F4, 8); /* PS1-layout */
        Player_refill_selected_weapon();
    }
}

extern u16 Pad_state_port1_now[], D_800C0F96[], Player_second_scripted_input[]; /* first pad input and two scripted input rows; [] keeps absolute addressing */
void Actor_mode_step(void *rec);

/* Player record i of Player_work, and its input halfwords +0x11C..+0x122 (not named in PL_WORK yet). */
#define PL(i) (((PL_WORK *)Player_work)[i])
#define PL_INPUT16(i, o) (*(u16 *)((u8 *)&PL(i) + 0x11C + (o))) /* PS1-layout */
#define PL_INPUT32(i, o) (*(u32 *)((u8 *)&PL(i) + 0x11C + (o))) /* PS1-layout */
/* Copies the four halfwords of an input row (at +0, +4, +6, +8) to player i. */
#define SET_INPUT(i, row) \
    (PL_INPUT16(i, 0) = (row)[0], PL_INPUT16(i, 2) = (row)[2], PL_INPUT16(i, 4) = (row)[3], PL_INPUT16(i, 6) = (row)[4])
#define CLEAR_INPUT(i) (PL_INPUT32(i, 0) = 0, PL_INPUT32(i, 4) = 0)
/* The first player's position, fix and rotation back from the saved copies, and bit 4 of fBD cleared. */
#define RESTORE_SAVED() \
    (PL(0).pos = PL(0).savedPos, PL(0).fix = PL(0).savedFix, PL(0).rot = PL(0).savedRot, PL(0).fBD &= 0xEF)

/* Game_step_frame calls this for live players. Copies a pad or scripted input row into
 * each player record, or clears the input. Restores player 0's saved pose when requested
 * on the scripted or cleared path, then advances the player mode and animation. */
/* The status tests and calls follow the original's merged control flow: one restore
 * test after the if costs 4 listing lines; two separate mode calls cost 89 lines (604 -> 616 B). */
void Player_step_input(void) {
    s32 input_flags;

    if ((s8)PL(0).f00 & PL(0).f06 & 1) {
        input_flags = PL(0).fBD;
        if (!(input_flags & 0x40)) {
            if (!(input_flags & 0x20)) {
                SET_INPUT(0, Pad_state_port1_now);
                PC_HOOK(player_input, &PL(0));
            } else {
                SET_INPUT(0, D_800C0F96);
                if (input_flags & 0x10) {
                    RESTORE_SAVED();
                }
            }
        } else {
            CLEAR_INPUT(0);
            if (input_flags & 0x10) {
                RESTORE_SAVED();
            }
        }
        Actor_mode_step(&PL(0));
    }
    if ((s8)PL(1).f00 & PL(1).f06 & 1) {
        if (!(PL(1).fBD & 0x40)) {
            SET_INPUT(1, Player_second_scripted_input);
        } else {
            CLEAR_INPUT(1);
        }
        Actor_mode_step(&PL(1));
    }
}

void Actor_frame_update(u8 *rec);

/* For each of the two player records (Player_work, 0x5F4 bytes apart) that is live (bit 0 of the flag byte and of the mask byte at +6): updates
 * it with Actor_frame_update, and unless the bytes at +0x449 and +0x110 are set starts Nearobj_append_single on the record's +0x3E8 block with the
 * record's byte +1 and its +0x188 block (the second record passes 0x2000 where the first passes 0).
 * The two records written out, as the asm has them: cc1 reaches each field of Player_work[i] by its own absolute address (D_800B51B6,
 * D_800B55F9, ...) and keeps only the record's address in s0. As a loop over a record pointer: 69 differing lines, 200 against 320 B; unrolled
 * through one record pointer: 4 lines. */
void Player_records_update(void) {
    if ((s8)PL(0).f00 & PL(0).f06 & 1) {
        Actor_frame_update((u8 *)&PL(0));
        if ((s8)PL(0).f449 == 0 && (s8)PL(0).f110 == 0) {
            Nearobj_append_single((u8 *)&PL(0) + 0x3E8, 0x20, 0, 0, ((u8 *)&PL(0))[1], (u8 *)&PL(0) + 0x188, 0x02000000, 0x800000, 0); /* PS1-layout */
        }
    }
    if ((s8)PL(1).f00 & PL(1).f06 & 1) {
        Actor_frame_update((u8 *)&PL(1));
        if ((s8)PL(1).f449 == 0 && (s8)PL(1).f110 == 0) {
            Nearobj_append_single((u8 *)&PL(1) + 0x3E8, 0x20, 0, 0x2000, ((u8 *)&PL(1))[1], (u8 *)&PL(1) + 0x188, 0x02000000, 0x800000, 0); /* PS1-layout */
        }
    }
}
#undef PL

/* The part of an actor record (PS1-layout) that Actor_mode_step reads and writes. */
typedef struct {
    u8 pad0[8];
    u8 mode;
    u8 padn[0xA4 - 9];
    u8 primary_anim_phase;
    u8 pad_a5[0xAC - 0xA5];
    u8 primary_anim, primary_anim_last;
    u8 pad_ae[0x100 - 0xAE];
    u8 secondary_anim_phase;
    u8 pad101[3];
    u8 secondary_anim, secondary_anim_last;
    u8 pad106[0x174 - 0x106];
    u8 f174;
} ActRec;
PS1_LAYOUT(ActRec, 0x175);
typedef void ActFn(ActRec *r);
extern u32 Actor_mode_handlers[]; /* per mode: PS1 code address of the handler; unsized, so not gp-relative */
void Actor_anim_step_primary(u8 *actor, u8 unused);
void Actor_anim_step_secondary(void *, s32, s32);
s32 Actor_has_weapon_action(s8 *rec);

/* Player_step_input calls this once for each live player record.
 * Dispatches the actor mode and updates both animation channels,
 * starting a new animation if its key changed or stepping the current one. */
void Actor_mode_step(void *rec) {
    ActRec *actor = rec;

    PS1_FN(ActFn, Actor_mode_handlers[actor->mode])(actor);
    if (Actor_has_weapon_action((s8 *)actor) == 0) {
        actor->secondary_anim = actor->primary_anim;
        actor->secondary_anim_phase = actor->primary_anim_phase;
    }
    if (actor->secondary_anim != actor->secondary_anim_last) {
        Actor_anim_select(actor, actor->f174 & 3, actor->secondary_anim, actor->secondary_anim_phase);
        actor->secondary_anim_last = actor->secondary_anim;
    } else {
        Actor_anim_step_secondary(actor, actor->f174 & 3, actor->secondary_anim);
    }
    if (actor->primary_anim != actor->primary_anim_last) {
        Actor_anim_start(actor, actor->primary_anim, actor->primary_anim_phase);
    } else {
        Actor_anim_step_primary((u8 *)actor, actor->primary_anim);
    }
}

void Sound_queue_command(u16 id, s32 word_a, s32 word_b);
s32 Record_height_probe(u8 *rec);
s32 Contact_move_actor(u8 *rec);
u16 Stage_trigger_test(u8 *rec);
void Contact_carry_actor_pose(u8 *rec, u8 *o);
void Contact_carry_actor_saved_pose(u8 *rec, u8 *o);
void Shadow_queue_actor_unclamped(u8 *actor, s32 flags8, s32 div64, s32 top2);
void Actor_texture_select_cells(s32 rec, u32 cell_a, u32 cell_b);
void Actor_anim_decode_frames(void *rec);
void Actor_pose_build(void *rec);

/* Player_records_update calls this for each live actor. Applies attachment and floor
 * collision, starts a fall or snaps to the floor as needed, and restores the saved position
 * if the move fails. Then updates the animation data and builds the actor's pose. */
/* PS1-layout */
void Actor_frame_update(u8 *rec) {
    s32 actor_height;
    s32 floor_height;

    if (*(s8 *)(rec + 0x74) == 1 && (*(u16 *)(rec + 0x7C) & 0x2000) && (u8)(rec[9] - 7) < 2 && rec[0xA] < 4) {
        Actor_anim_request(rec, 0x15, 0, 1);
        rec[0xA] = 4;
        ((StgRec *)rec)->vel_y = 0;
        ((StgRec *)rec)->accel_y = 0;
    }
    if ((u8)(rec[8] - 1) < 2 && *(s8 *)(rec + 0x76) != 0) {
        Contact_carry_actor_pose(rec, PS1_P(u8, *(u32 *)(rec + 0xC0))); /* PS1-layout */
    }
    if (rec[8] == 3 && *(s8 *)(rec + 0x76) != 0) {
        Contact_carry_actor_saved_pose(rec, PS1_P(u8, *(u32 *)(rec + 0xC0))); /* PS1-layout */
    }
    if (Sce_flag_test(0x200) == 0) {
        Stage_trigger_test(rec);
    }
    if ((u8)(rec[8] - 1) < 2 && (*(u32 *)(rec + 0x74) & 0xFF00FF) == 0) {
        actor_height = ((StgMove *)rec)->pos.y;
        floor_height = Record_height_probe(rec) - *PS1_P(s16, *(u32 *)(rec + 0x78) + 0xA); /* PS1-layout */
        if (actor_height < floor_height - 0x20) {
            if (*(s8 *)(rec + 0x75) == 0) {
                if (rec[9] == 0xE) {
                    Camera_reset_aim_view();
                    *(u16 *)(rec + 0x108) = 0;
                }
                if (rec[9] == 3 && rec[0xA] < 5) {
                    Sound_queue_command(0x8E, 0, 0);
                    Sound_queue_command(0x8F, 0, 0);
                }
                rec[9] = 7;
                *(u16 *)(rec + 0xA) = 4;
                ((StgRec *)rec)->vel_y = 0;
                rec[0x168] = 0;
                rec[0x169] = 0;
                rec[0x110] = 1;
                rec[0x111] = 0;
            }
            rec[0x74] = 1;
        } else if (((StgMove *)rec)->pos.y < floor_height) {
            ((StgMove *)rec)->pos.y = floor_height;
            ((StgMove *)rec)->fix.y = (u32)floor_height << 16;
        }
    }
    if (Contact_move_actor(rec) < 0) {
        ((StgRec *)rec)->vel_z = 0;
        ((StgRec *)rec)->vel_x = 0;
        *(u16 *)(rec + 0x14) = *(u16 *)(rec + 0x2C);
        *(u16 *)(rec + 0x18) = *(u16 *)(rec + 0x30);
        ((StgMove *)rec)->fix.x = ((StgMove *)rec)->fix2.x;
        ((StgMove *)rec)->fix.z = ((StgMove *)rec)->fix2.z;
        if (*(s8 *)(rec + 0x74) != 0) {
            rec[0x74] = 0;
            ((StgRec *)rec)->vel_y = 0;
            *(u16 *)(rec + 0x16) = *(u16 *)(rec + 0x2E);
            ((StgMove *)rec)->fix.y = ((StgMove *)rec)->fix2.y;
        }
    }
    /* PS1-layout: actor texture cells at +0x168 and +0x169. */
    Actor_texture_select_cells((s32)PS1_A(rec), *(s8 *)(rec + 0x168), *(s8 *)(rec + 0x169));
    Actor_anim_decode_frames(rec);
    Actor_pose_build(rec);
    if (rec[0] & 2) {
        Shadow_queue_actor_unclamped(rec, 0x32, 0x2AB, 0);
    }
}

/* The part of an actor record (PS1-layout) that Actor_mode_init resets. */
typedef struct {
    u8 pad0[6];
    u8 flags;
    u8 pad7;
    s32 mode;
    u8 pad_c[0x44 - 0xC];
    s16 f44, f46, f48;
    u8 pad4a[0x6C - 0x4A];
    s16 f6C;
    u8 pad6e[0x71 - 0x6E];
    u8 f71;
    u8 pad72;
    u8 f73;
    u8 pad74[0xAC - 0x74];
    u8 primary_anim, primary_anim_last;
    u8 padae[0x104 - 0xAE];
    u8 secondary_anim, secondary_anim_last;
    u8 pad106[2];
    s16 f108, f10A;
    u8 pad10c[0x110 - 0x10C];
    u8 f110;
    u8 pad111;
    u8 move_dir, move_dir_prev;
    s16 f114, move_angle, f118;
    u8 pad11a[0x168 - 0x11A];
    u8 f168, f169;
    u8 pad16a[0x174 - 0x16A];
    u8 f174, f175;
    u8 pad176;
    u8 f177;
    u8 pad178[0x184 - 0x178];
    s32 f184, f188, f18C, f190, f194;
    u8 pad198[0x44A - 0x198];
    u8 modifier_hold_frames, f44B;
} ActReset;
PS1_LAYOUT(ActReset, 0x44C);

/* Mode 0 in the actor mode table. Clears movement and animation state,
 * enables the actor flags and puts the record in mode 1. Queues animation
 * 0 and selects the initial animation 5. */
void Actor_mode_init(void *rec) {
    ActReset *actor = rec;

    actor->mode = 1;
    actor->f6C = 0x3C;
    actor->f44 = 0;
    actor->f46 = 0;
    actor->f48 = 0;
    actor->f114 = 0;
    actor->move_angle = 0;
    actor->f118 = 0;
    actor->move_dir = 0;
    actor->move_dir_prev = 0;
    actor->f110 = 0;
    actor->f71 = 0;
    actor->f73 = 0;
    actor->f188 = 0;
    actor->f18C = 0;
    actor->f190 = 0;
    actor->f194 = 0;
    actor->f168 = 0;
    actor->f169 = 0;
    actor->secondary_anim = 0;
    actor->primary_anim = 0;
    actor->secondary_anim_last = 0;
    actor->primary_anim_last = 0;
    actor->f174 = 0;
    actor->f177 = 0;
    actor->f175 = 7;
    actor->f108 = 0;
    actor->f10A = 0;
    actor->f44B = 0;
    actor->modifier_hold_frames = 0;
    actor->f184 = 0;
    actor->flags |= 3;
    Actor_anim_request(actor, 0, 0, 1);
    Actor_anim_select(actor, 0, 5, 0);
}

typedef void RecFn(u8 *rec);
/* Each entry is a PS1 code address indexed by the current action byte (+9).
 * Actor_action_step reads the action again after the first handler returns. */
extern u32 Actor_action_first_handlers[], Actor_action_second_handlers[];
s32 Map_probe_trigger_part(SVECTOR *pos);
void Player_hit_react(u8 *rec);
void Hit_queue_target(u8 *rec);

/* The per-frame step of a player record: saves the position (+0x14..+0x2B to +0x2C..+0x43) and the pair +0x54 to +0x5C, copies +0xAC to +0xAD, +0x6E to
 * +0xB2, +0x74 to +0x75 and +0x76 to +0x77 and clears the bit 0x08 of +0xBD, then runs the collision test Map_probe_trigger_part on the position: a nonzero result starts
 * action 0xA with that value in +0xB; a zero result with +8 = 0xA00 (byte +9 = 0xA, byte +0xA = 0) sets phase 1. The flag byte +6 gets bits 0 and 1 (action 0 with
 * +0x449 zero and +0x110 zero: and Player_hit_react runs; a countdown +0x111 in +0x110 > 0 clears bit 1 while it has bit 1 set, and ends at 0 with +0x71 cleared).
 * +0x174 bits 6 and 7 select Weapon_dispatch_normal (0x80) or Weapon_dispatch_special; +0x188 is cleared. Unless +0xBD has bit 7, the handlers Actor_action_first_handlers[+9] and then
 * Actor_action_second_handlers[+9] (the byte read again) run on the record; Contact_move_actor with +0x74 = 1, its bit 0x2000 set, action 7 or 8 below phase 4 starts sound 0x15
 * (Actor_anim_request) and phase 4; Hit_queue_target ends it. The record is accessed at raw byte offsets: the position
 * copy is an SVECTOR then a VECTOR, which is what gives the asm its unaligned and aligned word moves. */
/* PS1-layout */
void Actor_action_step(u8 *rec) {
    s32 hurt_state;
    s32 result;
    s32 blink;
    u32 mode_bits;

    /* PS1-layout: the record's raw byte offsets */
    *(SVECTOR *)(rec + 0x2C) = *(SVECTOR *)(rec + 0x14);
    *(VECTOR *)(rec + 0x34) = *(VECTOR *)(rec + 0x1C);
    *(SVECTOR *)(rec + 0x5C) = *(SVECTOR *)(rec + 0x54);
    ((ActRec *)rec)->primary_anim_last = ((ActRec *)rec)->primary_anim;
    *(u16 *)(rec + 0xB2) = *(u16 *)(rec + 0x6E);
    rec[0x75] = rec[0x74];
    rec[0x77] = rec[0x76];
    rec[0xBD] &= 0xF7;
    result = Map_probe_trigger_part((SVECTOR *)(rec + 0x14));
    if (result != 0) {
        ((StgRec *)rec)->f09 = 0xA;
        ((StgRec *)rec)->state = 0;
        ((StgRec *)rec)->f0B = result;
    } else if ((*(u32 *)(rec + 8) & 0xFFFF00) == 0xA00) { /* PS1-layout */
        ((StgRec *)rec)->state = 1;
    }
    if (*(s8 *)(rec + 0x449) == 0) {
        /* PS1-layout: the record's raw byte offsets */
        hurt_state = *(s8 *)(rec + 0x110);
        if (hurt_state == 0) {
            ((StgRec *)rec)->f06 |= 3;
            Player_hit_react(rec);
        } else if (hurt_state > 0) {
            /* PS1-layout: the record's raw byte offsets */
            blink = rec[0x111] - 1;
            rec[0x111] = blink;
            if ((s8)blink < 0) {
                rec[0x71] = 0;
                rec[0x110] = 0;
                ((StgRec *)rec)->f06 |= 3;
            } else if (blink & 2) {
                ((StgRec *)rec)->f06 &= 0xFD;
            } else {
                ((StgRec *)rec)->f06 |= 3;
            }
        } else {
            ((StgRec *)rec)->f06 |= 3;
        }
    } else {
        ((StgRec *)rec)->f06 |= 3;
    }
    /* PS1-layout: the record's raw byte offsets */
    mode_bits = *(s8 *)(rec + 0x174) & 0xC0;
    *(s32 *)(rec + 0x188) = 0;
    if (mode_bits != 0) {
        if (mode_bits == 0x80) {
            Weapon_dispatch_normal(rec);
        } else {
            Weapon_dispatch_special(rec);
        }
    }
    if (!(*(s8 *)(rec + 0xBD) & 0x80)) {
        PC_HOOK(lock_run_begin, rec);
        PC_HOOK(run_begin, rec);
        PS1_FN(RecFn, Actor_action_first_handlers[((StgRec *)rec)->f09])(rec);
        PS1_FN(RecFn, Actor_action_second_handlers[((StgRec *)rec)->f09])(rec);
        PC_HOOK(run_end, rec);
        PC_HOOK(lock_run_end, rec);
    }
    /* PS1-layout: the record's raw byte offsets */
    result = Contact_move_actor(rec);
    if (*(s8 *)(rec + 0x74) == 1 && (result & 0x2000) && (u8)(((StgRec *)rec)->f09 - 7) < 2 && ((StgRec *)rec)->state < 4) {
        Actor_anim_request(rec, 0x15, 0, 1);
        ((StgRec *)rec)->state = 4;
        ((StgRec *)rec)->vel_y = 0;
        ((StgRec *)rec)->accel_y = 0;
    }
    Hit_queue_target(rec);
}


/* Starts the idle animation of an actor record (PS1-layout): the first time (+0xA clear) sets +0xA = 1, clears the halfwords +0x44 and +0x48, drops the low two bits of
 * +0x174 and starts animation 0 through Actor_action_set_flag0 and Actor_anim_request (with the picks 0x40 / 0x60 and +0x100 when one of the bits 0xC0 of +0x174 or +0x177 is set);
 * afterwards clears +0x44D and +0xB4 and starts animation 0 only when neither +0x174 & 0xC0 nor +0x177 is set. */
void Actor_action_stand(u8 *rec) {
    u32 v;

    if (((StgRec *)rec)->state == 0) {
        ((StgRec *)rec)->state = 1;
        ((StgRec *)rec)->vel_x = 0;
        ((StgRec *)rec)->vel_z = 0;
        v = ((ActRec *)rec)->f174 & 0xFC;
        ((ActRec *)rec)->f174 = v;
        if (!(v & 0xC0) && *(s8 *)(rec + 0x177) == 0) {
            Actor_action_set_flag0(rec);
            Actor_anim_request(rec, 0, 0, 0);
        } else if (((ActRec *)rec)->f174 & 0x40) {
            Actor_anim_request(rec, 0x40, ((ActRec *)rec)->secondary_anim_phase, 0);
        } else {
            Actor_anim_request(rec, 0x60, ((ActRec *)rec)->secondary_anim_phase, 0);
        }
    } else {
        rec[0x44D] = 0;
        *(s16 *)(rec + 0xB4) = 0;
        if (!(*(s8 *)(rec + 0x174) & 0xC0) && *(s8 *)(rec + 0x177) == 0) {
            Actor_anim_request(rec, 0, 0, 0);
        }
    }
}

/* Walks the actor forward or backward in action 1. The direction selects
 * the movement speed, animation and turn rate. Moves along the actor's
 * facing and requests a footstep sound on animation cue. */
void Actor_action_walk(u8 *rec) {
    u32 walk_flags;

    if (((StgRec *)rec)->state == 0) {
        ((StgRec *)rec)->state = 1;
        ((StgRec *)rec)->vel_z = 0;
        if (((StgRec *)rec)->f0B == 0) {
            ((StgRec *)rec)->vel_x = 0x50;
        } else {
            ((StgRec *)rec)->vel_x = -0x50;
        }
        walk_flags = ((ActRec *)rec)->f174 | 4;
        ((ActRec *)rec)->f174 = walk_flags;
        if ((walk_flags & 0xC0) || *(s8 *)(rec + 0x177) != 0) { /* PS1-layout */
            if (walk_flags & 0x40) {
                Actor_anim_request(rec, 0x40, ((ActRec *)rec)->secondary_anim_phase, 0);
            } else {
                Actor_anim_request(rec, 0x60, ((ActRec *)rec)->secondary_anim_phase, 0);
            }
            return;
        }
    }
    if (!(*(s8 *)(rec + 0x174) & 0xC0) && *(s8 *)(rec + 0x177) == 0) {
        if (((StgRec *)rec)->f0B == 0) {
            Actor_anim_request(rec, 0xC, 0, 0);
            Actor_turn_accel_from_input(rec, 0x20, 0x20);
        } else {
            Actor_anim_request(rec, 0xD, 0, 0);
            Actor_turn_accel_from_input(rec, 0x40, 0x40);
        }
        if (((StgRec *)rec)->fA6 & 0x80) {
            Sound_queue_command(0x90, 0, 0);
        }
        Actor_move_local(rec, ((StgRec *)rec)->vel_x, 0, 0);
    }
}

void Actor_turn_by_buttons(u8 *rec, s16 idx);

/* Turn-in-place action of an actor record (entry 2 of Actor_action_second_handlers), a state machine on the phase byte +0xA. Phase 0 sets the angle +0x116 from the
 * facing +0x112 (0..3) and picks the turn animation from the facing +0x113; phases 1..4 wait for animation flags (+0xA4, +0xA7, +0xA6); phase 5
 * starts the closing animation, phase 6 clears the state when +0xA6 == 1. Calls Actor_turn_by_buttons(rec, +0x112) on most phases. */
/* PS1-layout */
void Actor_action_turn_in_place(u8 *rec) {
    s32 anim = 0; /* the turn animation phase 0 picks */

    switch (((StgRec *)rec)->state) {
    case 0:
        switch (*(s8 *)(rec + 0x112)) { /* PS1-layout */
        case 0:
            ((ActReset *)rec)->move_angle = 0;
            switch (((StgRec *)rec)->f113) {
            case 0:
                anim = 4;
                goto turn_start;
            case 1:
                anim = 5;
                break;
            case 2:
                anim = 9;
                break;
            case 3:
                anim = 7;
                break;
            default:
                goto turn_start;
            }
            break;
        case 1:
            ((ActReset *)rec)->move_angle = 0x400;
            switch (((StgRec *)rec)->f113) {
            case 3:
                anim = 9;
                break;
            case 0:
                anim = 7;
                break;
            case 2:
                anim = 5;
                break;
            }
            break;
        case 2:
            ((ActReset *)rec)->move_angle = 0x800;
            switch (((StgRec *)rec)->f113) {
            case 3:
                anim = 5;
                break;
            case 0:
                anim = 9;
                break;
            case 1:
                anim = 7;
                break;
            }
            break;
        case 3:
            ((ActReset *)rec)->move_angle = -0x400;
            switch (((StgRec *)rec)->f113) {
            case 1:
                anim = 9;
                break;
            case 0:
                anim = 5;
                break;
            case 2:
                anim = 7;
                break;
            }
            break;
        default:
            goto turn_start;
        }
        Actor_action_flags_reset(rec);
    turn_start:
        ((StgRec *)rec)->vel_x = 0x200;
        rec[0x113] = 0; /* PS1-layout */
        ((StgRec *)rec)->state += 2;
        ((ActReset *)rec)->f174 |= 4;
        Actor_anim_request(rec, anim, 0, 1);
        Actor_turn_by_buttons(rec, *(s8 *)(rec + 0x112)); /* PS1-layout */
        break;
    case 1:
        if (((StgRec *)rec)->fA4 == 1) {
            ((StgRec *)rec)->state = ((StgRec *)rec)->state + 1;
        }
        break;
    case 2:
        if (((StgRec *)rec)->fA7 == -1) {
            rec[0x44D] = 1;
            ((StgRec *)rec)->state += 2;
            Actor_action_set_flag0(rec);
            if (*(s8 *)(rec + 0x112) != 1) { /* PS1-layout */
                Actor_anim_request(rec, 1, 0, 0);
            } else {
                Actor_anim_request(rec, 1, 9, 0);
            }
        }
        Actor_turn_by_buttons(rec, *(s8 *)(rec + 0x112)); /* PS1-layout */
        break;
    case 3:
        if (((StgRec *)rec)->fA4 == 5) {
            rec[0x44D] = 1;
            ((StgRec *)rec)->state += 1;
        }
        /* fall through */
    case 4:
        Actor_turn_accel_from_input(rec, 0x28, 0x28);
        Actor_turn_by_buttons(rec, *(s8 *)(rec + 0x112)); /* PS1-layout */
        if (((StgRec *)rec)->fA6 & 0x80) {
            Sound_queue_command(0x91, 0, 0);
        }
        break;
    case 5:
        switch (*(s8 *)(rec + 0x112)) {
        case 0:
            ((StgRec *)rec)->f09 = 0;
            *(s16 *)(rec + 0xA) = 0;
            break;
        case 1:
            Actor_action_flags_reset(rec);
            Actor_anim_request(rec, 8, 0, 0);
            break;
        case 2:
            Actor_action_flags_reset(rec);
            Actor_anim_request(rec, 0xA, 0, 0);
            break;
        case 3:
            Actor_action_flags_reset(rec);
            Actor_anim_request(rec, 6, 0, 0);
            break;
        }
        ((StgRec *)rec)->accel_x = 0x30;
        ((StgRec *)rec)->state++;
        Actor_turn_by_buttons(rec, *(s8 *)(rec + 0x112)); /* PS1-layout */
        break;
    case 6:
        if (((StgRec *)rec)->fA6 == 1) {
            ((StgRec *)rec)->f09 = 0;
            *(s16 *)(rec + 0xA) = 0;
            ((ActReset *)rec)->move_angle = 0;
            ((ActReset *)rec)->move_dir = 0;
            ((StgRec *)rec)->vel_x = 0;
            *(s16 *)(rec + 0xB4) = 0;
            Actor_action_set_flag0(rec);
            Actor_anim_request(rec, 0, 0, 0);
        }
        break;
    default:
        break;
    }
}


/* The turn-by-buttons step of an actor record: the row idx (8 bytes each from +0x148) holds a button mask and a select mask; when the held buttons (+0x11C) meet part of the mask
 * (some but not all of it) the halfword +0x48 becomes -0x140 (a select button held) or +0x140, and, unless the held buttons meet +0x128 | +0x12A, +0xB4 becomes 0x40 / -0x40; else
 * +0x48 = 0. Then Actor_move_local(rec, +0x44, 0, +0x48). MATCHING (m7-farmperm3: a farm permuter hit): the mask and select words are s32 locals; as u16 locals the test
 * of the held buttons against them compiled differently (`held` stays u16 too: s32 or u32 there is 10 differing lines). */
/* PS1-layout */
void Actor_turn_by_buttons(u8 *rec, s16 idx) {
    u8 *row = rec + idx * 8;
    /* held is u16: u32 or s32 is 10 differing lines */
    u16 held = *(u16 *)(rec + 0x11C); /* PS1-layout */
    s32 mask = *(u16 *)(row + 0x148); /* PS1-layout */
    s32 sel = *(u16 *)(row + 0x14A); /* PS1-layout */
    s32 both = held & mask;
    s32 x, z;

    if (both != 0 && both != mask) {
        if (held & sel) {
            *(s16 *)(rec + 0x48) = -0x140;
            if (!(held & (*(u16 *)(rec + 0x128) | *(u16 *)(rec + 0x12A)))) {
                *(s16 *)(rec + 0xB4) = 0x40;
            }
        } else {
            *(s16 *)(rec + 0x48) = 0x140;
            if (!(held & (*(u16 *)(rec + 0x128) | *(u16 *)(rec + 0x12A)))) {
                *(s16 *)(rec + 0xB4) = -0x40;
            }
        }
    } else {
        *(s16 *)(rec + 0x48) = 0;
    }
    z = *(s16 *)(rec + 0x44);
    x = *(s16 *)(rec + 0x48);
    Actor_move_local(rec, z, 0, x);
}

u8 *Pool_take_small_effect(void);
struct PosSrc;
struct PosDst;
void Actor_init_effect_83(struct PosSrc *actor, struct PosDst *effect, s16 position_mode);

/* An actor record's step machine on the phase byte +0xA (the button-held halfword +0x11C, the press edges +0x11E): phase 0 starts animation 0x38; 1 sends
 * the pool command 0x89 for the buttons of +0x128 / +0x12A; 2, 3 wait for the byte +0xA6 and the end of the move (+0xA7 = -1, cue 0x8C); 4 picks the
 * turn rate and the animation (0x39 / 0x3C / 0x3D) from the held button groups (+0x124.., +0x12C, +0x12E) and moves the record with Actor_move_local;
 * 5 slows it down and resets. Phases 3 and 4 send the same command again for newly pressed buttons. Form notes: the two button groups are
 * separate locals and the groups' masks are written `held & group` (the operand order of the `and` follows the pseudo numbers); `mask` is built from a
 * second load of +0x12E (a shared local: 7 differing lines). */
/* PS1-layout */
void Actor_action_steer_forward(u8 *rec) {
    /* PS1-layout */
    u16 held = *(u16 *)(rec + 0x11C); /* u16: as u32 or s32, 5 differing lines */
    /* PS1-layout */
    u16 pressed_buttons = *(u16 *)(rec + 0x11E); /* u16: as u32 or s32, 2 differing lines */
    u8 *command;
    s32 turn_side;
    u16 primary_speed_mask; /* u16: as u32 or s32, 5 differing lines */
    u16 turn_side_mask; /* u16: as u32 or s32, 34 differing lines, 1,276 -> 1,284 B */
    s32 mask;
    s32 held_turn_buttons;

    switch (((StgRec *)rec)->state) {
    case 0:
        ((ActReset *)rec)->f174 |= 4;
        Actor_anim_request(rec, 0x38, 0, 0);
        ((ActReset *)rec)->modifier_hold_frames++;
        ((StgRec *)rec)->state += 2;
        break;
    case 1:
        if (((PL_WORK *)rec)->btn_turn_left & held) {
            command = Pool_take_small_effect();
            if (command != 0) {
                command[0] = 1; /* PS1-layout */
                command[2] = 0x89; /* PS1-layout */
                command[3] = 0; /* PS1-layout */
            }
        }
        if (((PL_WORK *)rec)->btn_turn_right & held) {
            command = Pool_take_small_effect();
            if (command != 0) {
                command[0] = 1; /* PS1-layout */
                command[2] = 0x89; /* PS1-layout */
                command[3] = 1; /* PS1-layout */
            }
        }
        ((StgRec *)rec)->state++;
        /* fall through */
    case 2:
        if (((StgRec *)rec)->fA6 == 0) {
            ((ActReset *)rec)->modifier_hold_frames++;
            break;
        }
        ((StgRec *)rec)->state = 3;
        ((StgRec *)rec)->vel_x = 0x340;
        /* fall through */
    case 3:
        if (((StgRec *)rec)->fA7 != -1) {
            Actor_move_local(rec, ((StgRec *)rec)->vel_x, 0, 0);
            break;
        }
        Sound_queue_command(0x8C, 0, 0);
        ((StgRec *)rec)->state++;
        /* fall through */
    case 4:
        primary_speed_mask = ((PL_WORK *)rec)->btn_forward;
        if (held & (primary_speed_mask | ((PL_WORK *)rec)->btn_back)) {
            if (held & primary_speed_mask) {
                turn_side = Actor_turn_accel_from_input(rec, 0x10, 0x10);
                ((StgRec *)rec)->vel_x = 0x400;
                *(u16 *)(rec + 0x48) = 0xC0; /* PS1-layout */
            } else {
                turn_side = Actor_turn_accel_from_input(rec, 0x20, 0x20);
                ((StgRec *)rec)->vel_x = 0x280;
                *(u16 *)(rec + 0x48) = 0x140; /* PS1-layout */
                command = Pool_take_small_effect();
                if (command != 0) {
                    Actor_init_effect_83((struct PosSrc *)rec, (struct PosDst *)command, 1);
                }
                command = Pool_take_small_effect();
                if (command != 0) {
                    Actor_init_effect_83((struct PosSrc *)rec, (struct PosDst *)command, 2);
                }
            }
        } else {
            turn_side = Actor_turn_accel_from_input(rec, 0x18, 0x18);
            ((StgRec *)rec)->vel_x = 0x340;
            *(u16 *)(rec + 0x48) = 0x100; /* PS1-layout */
        }
        mask = ((PL_WORK *)rec)->btn_side_left | ((PL_WORK *)rec)->btn_side_right;
        turn_side_mask = ((PL_WORK *)rec)->btn_side_right;
        held_turn_buttons = held & mask;
        if (held_turn_buttons != 0 && held_turn_buttons != mask) {
            if (held & turn_side_mask) {
                if (turn_side == 0) {
                    turn_side = 1;
                }
                *(u16 *)(rec + 0x48) = -*(u16 *)(rec + 0x48); /* PS1-layout */
                if (!(held & (((PL_WORK *)rec)->btn_turn_left | ((PL_WORK *)rec)->btn_turn_right))) {
                    *(s16 *)(rec + 0xB4) = 0x40; /* PS1-layout */
                }
            } else {
                if (turn_side == 0) {
                    turn_side = 2;
                }
                if (!(held & (((PL_WORK *)rec)->btn_turn_left | ((PL_WORK *)rec)->btn_turn_right))) {
                    *(s16 *)(rec + 0xB4) = -0x40; /* PS1-layout */
                }
            }
        } else {
            *(u16 *)(rec + 0x48) = 0; /* PS1-layout */
        }
        switch (turn_side) {
        case 0:
            Actor_anim_request(rec, 0x39, 0, 0);
            Sound_queue_command(0x8F, 0, 0);
            break;
        case 1:
            Actor_anim_request(rec, 0x3C, 0, 0);
            if (((PL_WORK *)rec)->btn_turn_left & held) {
                Sound_queue_command(0x8F, 0, 0);
            }
            break;
        case 2:
            Actor_anim_request(rec, 0x3D, 0, 0);
            if (((PL_WORK *)rec)->btn_turn_right & held) {
                Sound_queue_command(0x8F, 0, 0);
            }
            break;
        }
        Actor_move_local(rec, ((StgRec *)rec)->vel_x, 0, ((StgRec *)rec)->vel_z);
        ((PL_WORK *)rec)->f44D = 1;
        if (!(((PL_WORK *)rec)->btn_modifier & held) || !(((PL_WORK *)rec)->f16B & 2)) {
            Sound_queue_command(0x8E, 0, 0);
            Sound_queue_command(0x8F, 0, 0);
            Actor_anim_request(rec, 0x3A, 0, 0);
            ((StgRec *)rec)->state++;
        }
        break;
    case 5:
        ((StgRec *)rec)->vel_x = *(u16 *)(rec + 0x44) - 0x28; /* PS1-layout */
        Actor_turn_accel_from_input(rec, 0x20, 0x20);
        Actor_move_local(rec, ((StgRec *)rec)->vel_x, 0, 0);
        if (((StgRec *)rec)->fA7 == -1) {
            ((StgRec *)rec)->f09 = 0;
            *(s16 *)(rec + 0xA) = 0; /* PS1-layout */
            ((StgRec *)rec)->vel_x = 0;
            ((ActReset *)rec)->modifier_hold_frames = 0;
        }
        break;
    }
    if ((u32)(((StgRec *)rec)->state - 3) < 2) {
        if (((PL_WORK *)rec)->btn_turn_right & pressed_buttons) {
            command = Pool_take_small_effect();
            if (command != 0) {
                command[0] = 1; /* PS1-layout */
                command[2] = 0x89; /* PS1-layout */
                command[3] = 1; /* PS1-layout */
            }
        }
        if (((PL_WORK *)rec)->btn_turn_left & pressed_buttons) {
            command = Pool_take_small_effect();
            if (command != 0) {
                command[0] = 1; /* PS1-layout */
                command[2] = 0x89; /* PS1-layout */
                command[3] = 0; /* PS1-layout */
            }
        }
    }
}

/* Action 4 (Actor_try_turn enters it while a turn button is held) picks the turn animation from the active weapon and held buttons.
 * With no active weapon, holding both turn buttons plays the standing animation.
 * The modifier reduces the step and maximum turn passed to Actor_turn_accel_from_input. */
/* FAKEMATCH(D12): identical arms (the two Actor_anim_request(rec, 0xD, 0, 0) calls); ruling 2026-11-18 (F2), applied 2026-11-26 */
void Actor_action_held_turn(u8 *rec) {
    /* a halfword (as s32 or u32: 1 differing line) */
    u16 held = *(u16 *)(rec + 0x11C); /* PS1-layout */
    u32 turn_step;
    s32 turn_limit;

    if (rec[0xA] == 0) {
        rec[0xA]++; /* PS1-layout */
        *(s16 *)(rec + 0xB6) = 0;
        rec[0x44D] = 0;
    }
    if ((held & *(u16 *)(rec + 0x134)) != 0) {
        turn_step = 2;
        turn_limit = 0x20;
    } else {
        turn_step = 4;
        turn_limit = 0x48;
    }
    if ((*(s8 *)(rec + 0x174) & 0xC0) == 0) {
        /* a halfword (as s32 or u32: 9 differing lines) */
        u16 left = *(u16 *)(rec + 0x128); /* PS1-layout */
        u32 turn_buttons = left | *(u16 *)(rec + 0x12A); /* PS1-layout */

        if ((held & turn_buttons) != turn_buttons) {
            /* Same call in both arms: the asm keeps the held & left test as a real beqz with each arm's own
             * a0/a1 set-up (li a1,0xD twice); allowed by the user 2026-11-11 (small Q3). */
            if (held & left) {
                Actor_anim_request(rec, 0xD, 0, 0);
            } else {
                Actor_anim_request(rec, 0xD, 0, 0);
            }
        } else {
            Actor_anim_request(rec, 0, 0, 0);
        }
    } else if ((*(s8 *)(rec + 0x174) & 0x80) != 0) {
        Actor_anim_request(rec, 0x60, 0, 0);
    } else {
        Actor_anim_request(rec, 0x40, 0, 0);
    }
    Actor_turn_accel_from_input(rec, turn_step, turn_limit);
}

/* Action 5 turns by fixed steps for the selected direction.
 * It tracks the requested button while turning and clears the action when
 * the accumulated turn reaches the end. */
/* PS1-layout */
void Actor_action_snap_turn(u8 *rec) {
    switch (((StgRec *)rec)->state) {
    case 0:
        switch (*(s8 *)(rec + 0x112)) {
        /* PS1-layout: mixed-sign turn delta +0x10E and button +0x164. */
        case 1:
            *(s16 *)(rec + 0x10E) = -0x80;
            *(u16 *)(rec + 0x164) = ((PL_WORK *)rec)->btn_side_left;
            break;
        case 2:
            *(u16 *)(rec + 0x10E) = 0x100;
            *(u16 *)(rec + 0x164) = ((PL_WORK *)rec)->btn_back;
            break;
        case 3:
            *(u16 *)(rec + 0x10E) = 0x80;
            *(u16 *)(rec + 0x164) = ((PL_WORK *)rec)->btn_side_right;
            break;
        }
        ((StgRec *)rec)->state++;
    case 1: {
        u32 held = *(u16 *)(rec + 0x11C); /* PS1-layout */
        s32 turn_button = *(s16 *)(rec + 0x164); /* PS1-layout */

        if (!(held & turn_button) || (held & (((PL_WORK *)rec)->btn_forward | ((PL_WORK *)rec)->btn_back | (((PL_WORK *)rec)->btn_side_left | ((PL_WORK *)rec)->btn_side_right)) & ~turn_button)) {
            *(s16 *)(rec + 0x164) = 0;
        }
        *(u16 *)(rec + 0x56) = (*(u16 *)(rec + 0x56) + *(u16 *)(rec + 0x10E)) & 0xFFF;
        *(u16 *)(rec + 0x116) = (*(u16 *)(rec + 0x116) + *(u16 *)(rec + 0x10E)) & 0xFFF;
        if (*(u16 *)(rec + 0x116) == 0) {
            ((ActReset *)rec)->move_dir = 0;
            ((StgRec *)rec)->f09 = 0;
            if (*(s16 *)(rec + 0x164) != 0) {
                *(u16 *)(rec + 0xA) = 0x100;
            } else {
                *(u16 *)(rec + 0xA) = 0;
            }
            Actor_action_set_flag0(rec);
        }
        break;
    }
    }
    if (!(((PL_WORK *)rec)->f174 & 0xC0) && *(s8 *)(rec + 0x177) == 0) { /* PS1-layout: signed byte +0x177. */
        *(u16 *)(rec + 0xB4) = 0;
        Actor_anim_request(rec, 0, 0, 0);
    }
}

/* The side step of an actor record (an action of an actor record run by Actor_action_step, like Actor_action_walk; the play path reaches it by START presses and then RIGHT+CIRCLE held), PS1-layout.
 * The first call (phase byte +0xA is 0) sets the phase to 1, clears the halfword +0xB4 and sets bit 2 of +0x174. Then, with the pad word +0x11C: holding every button of the word pair
 * +0x130 / +0x132 does not move (+0x48 = 0); otherwise holding a button of the first word +0x130 sets +0x48 = +0x20 and starts animation 0xF, else +0x48 = -0x20 and animation 0xE.
 * The record is then moved by (0, 0, +0x48) turned by its angle (Actor_move_local), and sound 0x95 is requested while the animation byte +0xA4 is 8 (what the sound is for is not known). The name stays: which
 * action slot this is, and which axis the third component is, is not seen. */
void Actor_action_side_step(u8 *rec) {
    u32 pad = *(u16 *)(rec + 0x11C); /* PS1-layout */
    u16 first; /* u16: as u32 or s32, 5 differing lines */
    u32 pair;

    if (((StgRec *)rec)->state == 0) {
        ((StgRec *)rec)->state = 1;
        *(s16 *)(rec + 0xB4) = 0;
        ((ActReset *)rec)->f174 |= 4;
    }
    first = *(u16 *)(rec + 0x130);
    pair = first | *(u16 *)(rec + 0x132);
    if ((pad & pair) != pair) {
        if (pad & first) {
            ((StgRec *)rec)->vel_z = 0x20;
            Actor_anim_request(rec, 0xF, 0, 0);
        } else {
            ((StgRec *)rec)->vel_z = -0x20;
            Actor_anim_request(rec, 0xE, 0, 0);
        }
    } else {
        ((StgRec *)rec)->vel_z = 0;
    }
    Actor_move_local(rec, 0, 0, ((StgRec *)rec)->vel_z);
    if (((StgRec *)rec)->fA4 == 8) {
        Sound_queue_command(0x95, 0, 0);
    }
}

void Actor_stick_step(u8 *rec, s16 idx);

/* Actor action 7, started by Actor_try_jump on the jump button. Wait for the take-off animation,
 * then set upward speed and steer with Actor_stick_step. Releasing the button shortens the rise.
 * The seven jump-table slots include an explicit empty case 6. */
/* PS1-layout */
void Actor_action_jump(u8 *rec) {
    /* held_buttons is u16 (u32 or s32 is 2 differing lines) and vertical_speed is s16 (s32 is 31 differing lines: the sign extension of the stored sum) */
    u16 held_buttons = *(u16 *)(rec + 0x11C); /* PS1-layout */
    s16 vertical_speed;

    switch (((StgRec *)rec)->state) {
    case 0:
        ((ActReset *)rec)->move_dir = 0;
        ((ActReset *)rec)->move_angle = 0;
        *(s16 *)(rec + 0xB4) = 0;
        ((StgRec *)rec)->state = ((StgRec *)rec)->state + 1;
        if (!(held_buttons & *(u16 *)(rec + 0x148))) { /* PS1-layout */
            ((StgRec *)rec)->vel_z = 0;
        }
        Actor_action_flags_reset(rec);
        Actor_anim_request(rec, 0x10, 0, 1);
        break;
    case 1:
        if (((StgRec *)rec)->fA7 == -1) {
            *(s8 *)(rec + 0x74) = 1;
            ((StgRec *)rec)->state = ((StgRec *)rec)->state + 1;
            ((ActReset *)rec)->primary_anim_last = ((ActReset *)rec)->primary_anim;
            if (((PL_WORK *)rec)->f16B & 1) {
                ((StgRec *)rec)->vel_y = -0x320;
            } else {
                ((StgRec *)rec)->vel_y = -0x1C0;
            }
            Actor_action_set_flag0(rec);
            Actor_anim_request(rec, 0x11, 0, 1);
            Actor_stick_step(rec, 0);
            Sound_queue_command(0x92, 0, 0);
        }
        break;
    case 2:
        Actor_stick_step(rec, *(s8 *)(rec + 0x112)); /* PS1-layout */
        if (held_buttons & ((PL_WORK *)rec)->btn_jump) {
            vertical_speed = (*(s16 *)(rec + 0x46) = *(u16 *)(rec + 0x46) + 0x30); /* PS1-layout */
            if (vertical_speed >= 0) {
                Actor_anim_request(rec, 0x12, 0, 1);
                ((StgRec *)rec)->state = ((StgRec *)rec)->state + 2;
            }
        } else {
            ((StgRec *)rec)->state = ((StgRec *)rec)->state + 1;
        }
        break;
    case 3:
        Actor_stick_step(rec, *(s8 *)(rec + 0x112)); /* PS1-layout */
        vertical_speed = ((StgRec *)rec)->vel_y;
        if (-vertical_speed >= 0x241) {
            ((StgRec *)rec)->vel_y = vertical_speed + 0x240;
        } else {
            Actor_anim_request(rec, 0x12, 0, 1);
            ((StgRec *)rec)->vel_y = 0;
            ((StgRec *)rec)->state = ((StgRec *)rec)->state + 2;
        }
        break;
    case 4:
        Actor_anim_request(rec, 0x12, 0, 1);
        ((StgRec *)rec)->state = ((StgRec *)rec)->state + 1;
        /* fall through */
    case 5:
        Actor_stick_step(rec, *(s8 *)(rec + 0x112)); /* PS1-layout */
        *(s16 *)(rec + 0x46) = *(u16 *)(rec + 0x46) + 0x30;
        break;
    case 6:
    default:
        break;
    }
}


/* Phase 6's two endings: start the facing's animation (not forced) and step the phase, or take the turn. */
#define PHASE6_START(anim)                \
    Actor_anim_request(rec, (anim), 0, 0);     \
    rec[0xA] = rec[0xA] + 1
#define PHASE6_TURN()                     \
    *(s16 *)(rec + 0x44) = 0x200;         \
    rec[9] = 2;                           \
    *(s16 *)(rec + 0x46) = 0;             \
    *(s16 *)(rec + 0xA) = 2;              \
    Actor_anim_request(rec, 0x17, 0, 0)

/* Step action 8 from takeoff through landing. The jump edge in
 * Actor_try_jump_with_recovery selects it. Held input affects airborne deceleration.
 * The final phases choose recovery animations from facing and input,
 * then clear the action and phase to return to idle. */
/* MATCHING (m7-lane6big2; FUNCTIONAL before, docs/hard-ptrorder.md): phase 6 is a switch on +0x112 whose facings each keep their own start and
 * turn endings (gcc's cross-jumping folds the copies into the asm's shared tails; facings 1..3 as one `&&` test), phase 3 reads +0x46 again for
 * the step (`+=`), and phase 0 indexes the stick table with a shift. Equivalence test: src/pc/functest/Actor_action_jump_land.c. */
/* PS1-layout */
void Actor_action_jump_land(u8 *rec) {
    u16 held_buttons = *(u16 *)(rec + 0x11C); /* PS1-layout; a halfword, as the asm keeps it (as u32 or s32: 10 differing lines) */
    s16 vertical_speed; /* the phase 1/2 sum is truncated to 16 bits before its sign test (as s32: 37 lines, 1,032 B) */

    switch (rec[0xA]) {
    case 0:
        rec[0x74] = 1;
        rec[0x44D] = 1;
        rec[0xA] = rec[0xA] + 2;
        rec[0xAD] = rec[0xAC];
        if (rec[0x16B] & 1) {
            *(s16 *)(rec + 0x46) = -0x320;
        } else {
            *(s16 *)(rec + 0x46) = -0x1C0;
        }
        if (!(held_buttons & *(u16 *)(rec + (s32)((u32)*(s8 *)(rec + 0x112) << 3) + 0x148))) { /* PS1-layout */
            *(s16 *)(rec + 0x48) = 0;
        }
        Actor_action_set_flag0(rec);
        Actor_anim_request(rec, 0x14, 0, 1);
        Actor_stick_step(rec, *(s8 *)(rec + 0x112)); /* PS1-layout */
        Sound_queue_command(0x92, 0, 0);
        break;
    case 1:
    case 2:
        Actor_stick_step(rec, *(s8 *)(rec + 0x112)); /* PS1-layout */
        if (held_buttons & *(u16 *)(rec + 0x138)) { /* PS1-layout */
            vertical_speed = *(u16 *)(rec + 0x46) + 0x30; /* PS1-layout */
            *(s16 *)(rec + 0x46) = vertical_speed; /* PS1-layout */
            if (vertical_speed >= 0) {
                Actor_anim_request(rec, 0x15, 0, 1);
                rec[0xA] = rec[0xA] + 3;
            }
        } else {
            rec[0xA] = rec[0xA] + 1;
        }
        break;
    case 3:
        Actor_stick_step(rec, *(s8 *)(rec + 0x112)); /* PS1-layout */
        if (-*(s16 *)(rec + 0x46) >= 0x241) { /* PS1-layout */
            *(s16 *)(rec + 0x46) += 0x240; /* PS1-layout */
        } else {
            Actor_anim_request(rec, 0x15, 0, 1);
            *(s16 *)(rec + 0x46) = 0;
            rec[0xA] = rec[0xA] + 2;
        }
        break;
    case 4:
        Actor_anim_request(rec, 0x12, 0, 1);
        *(s16 *)(rec + 0x44) = 0x200;
        rec[0xA] = rec[0xA] + 1;
        /* fall through */
    case 5:
        Actor_stick_step(rec, *(s8 *)(rec + 0x112)); /* PS1-layout */
        *(s16 *)(rec + 0x46) = *(u16 *)(rec + 0x46) + 0x30;
        break;
    case 6:
        if (*(s8 *)(rec + 0xA7) == -1) {
            Actor_action_flags_reset(rec);
            switch (*(s8 *)(rec + 0x112)) { /* PS1-layout */
            case 0:
                if (!(held_buttons & *(u16 *)(rec + 0x134))) { /* PS1-layout */
                    if (held_buttons & *(u16 *)(rec + 0x124)) { /* PS1-layout */
                        PHASE6_TURN();
                    } else {
                        PHASE6_START(0x2A);
                    }
                } else {
                    if (rec[0x44A] >= 0x11) { /* PS1-layout */
                        rec[9] = 3;
                        *(s16 *)(rec + 0xA) = 1;
                        *(s16 *)(rec + 0x44) = 0x300;
                        *(s16 *)(rec + 0x48) = 0;
                        Actor_anim_request(rec, 0x3B, 0, 0);
                    } else {
                        PHASE6_START(0x2A);
                    }
                }
                break;
            case 1:
                if (!(held_buttons & *(u16 *)(rec + 0x134)) && (held_buttons & *(u16 *)(rec + 0x12C))) { /* PS1-layout */
                    PHASE6_TURN();
                } else {
                    PHASE6_START(0x2B);
                }
                break;
            case 2:
                if (!(held_buttons & *(u16 *)(rec + 0x134)) && (held_buttons & *(u16 *)(rec + 0x126))) { /* PS1-layout */
                    PHASE6_TURN();
                } else {
                    PHASE6_START(0x2D);
                }
                break;
            case 3:
                if (!(held_buttons & *(u16 *)(rec + 0x134)) && (held_buttons & *(u16 *)(rec + 0x12E))) { /* PS1-layout */
                    PHASE6_TURN();
                } else {
                    PHASE6_START(0x2C);
                }
                break;
            default:
                PHASE6_TURN();
                break;
            }
        }
        break;
    case 7:
        if (*(s8 *)(rec + 0xA7) == -1) {
            rec[9] = 0;
            *(s16 *)(rec + 0xA) = 0;
            *(s16 *)(rec + 0x44) = 0;
            *(s16 *)(rec + 0x48) = 0;
            rec[0x44A] = 0;
            Actor_action_set_flag0(rec);
            Actor_anim_request(rec, 0, 0, 0);
            *(s16 *)(rec + 0x116) = 0;
            rec[0x112] = 0;
            *(s16 *)(rec + 0xB4) = 0;
        }
        break;
    default:
        break;
    }
}
#undef PHASE6_START
#undef PHASE6_TURN


/* One stick step of an actor record: the stick-word pair idx of the table at +0x144 (two halfwords of mask and direction, 8 bytes per entry; the second pair +0x148 + 8 * idx) moves +0x44
 * (forward, +-0x28, clamped to +-0x280) and +0x48 (sideways, +-0x20 clamped to +-0x100, cleared when the buttons equal the word), Actor_turn_accel_from_input steps the turn +0xB4, Actor_move_local moves the
 * position by (+0x44, +0x46, +0x48); with +0x74 zero (off the ground) the fall starts: animation 0x13 (+9 = 7) or 0x16, sound 0x93, +9 = 8, +0xA = 6. The record is accessed at raw byte offsets. */
/* PS1-layout */
void Actor_stick_step(u8 *rec, s16 idx) {
    u16 mask; /* u16: as u32 or s32, 22 differing lines, 444 -> 436 B */
    u32 m0, m1;
    u32 v;
    s16 h; /* s16: as s32, 15 differing lines, 444 -> 412 B */

    m0 = *(u16 *)(rec + ((s32)((u32)idx << 3) + 0x144));
    m1 = *(u16 *)(rec + ((s32)((u32)idx << 3) + 0x146));
    mask = *(u16 *)(rec + 0x11C);
    v = mask & m0;
    if (v != 0 && v != m0) {
        if (mask & m1) {
            h = *(u16 *)(rec + 0x44) + 0x28;
            *(s16 *)(rec + 0x44) = h;
            if (h > 0x280) {
                *(s16 *)(rec + 0x44) = 0x280;
            }
        } else {
            h = *(u16 *)(rec + 0x44) - 0x28;
            *(s16 *)(rec + 0x44) = h;
            if (h < -0x280) {
                *(s16 *)(rec + 0x44) = -0x280;
            }
        }
    }
    /* The whole signed offset (0x140 for idx -1) is added to rec once. NEEDED: the unsigned sum puts rec first in the addu as the asm does; the
     * first pair's signed sum `((s32)((u32)idx << 3) + 0x148)` swaps the addu operands here (1 differing line), the unsigned sum there (1 line). */
    m0 = *(u16 *)(rec + (s32)(((u32)idx << 3) + 0x148));
    m1 = *(u16 *)(rec + (s32)(((u32)idx << 3) + 0x14A));
    v = mask & m0;
    if (v != 0) {
        if (v != m0) {
            if (mask & m1) {
                h = *(u16 *)(rec + 0x48) - 0x20;
                *(s16 *)(rec + 0x48) = h;
                if (h < -0x100) {
                    *(s16 *)(rec + 0x48) = -0x100;
                }
            } else {
                h = *(u16 *)(rec + 0x48) + 0x20;
                *(s16 *)(rec + 0x48) = h;
                if (h > 0x100) {
                    *(s16 *)(rec + 0x48) = 0x100;
                }
            }
        } else {
            *(s16 *)(rec + 0x48) = 0;
        }
    }
    Actor_turn_accel_from_input(rec, 4, 0x20);
    Actor_move_local(rec, *(s16 *)(rec + 0x44) /* PS1-layout */, *(s16 *)(rec + 0x46) /* PS1-layout */, *(s16 *)(rec + 0x48) /* PS1-layout */);
    if (*(s8 *)(rec + 0x74) == 0) {
        if (rec[9] == 7) {
            Actor_anim_request(rec, 0x13, 0, 1);
        } else {
            Actor_anim_request(rec, 0x16, 0, 1);
        }
        Sound_queue_command(0x93, 0, 0);
        rec[9] = 8;
        rec[0xA] = 6;
    }
}

/* Action 9. Leaps to the side selected by the action starter, then moves forward
 * while falling. Waits for landing and the landing animation before handing
 * off to action 8, or to action 7 if the animation ends while still airborne. */
void Actor_action_leap_sideways(u8 *rec) {
    s32 animation_state;

    switch (rec[0xA]) { /* PS1-layout */
    case 0:
        *(s8 *)(rec + 0x110) = -1; /* PS1-layout */
        if (*(s8 *)(rec + 0xA7) != -1) { /* PS1-layout */
            return;
        }
        rec[0x74] = 1; /* PS1-layout */
        *(s16 *)(rec + 0x44) = 0; /* PS1-layout */
        *(s16 *)(rec + 0x46) = 0; /* PS1-layout */
        rec[0xA] += 1; /* PS1-layout */
        if (rec[0xB] != 0) { /* PS1-layout */
            *(s16 *)(rec + 0x48) = -0x200; /* PS1-layout */
            Actor_anim_request(rec, 0x18, 0, 1);
        } else {
            *(s16 *)(rec + 0x48) = 0x200; /* PS1-layout */
            Actor_anim_request(rec, 0x19, 0, 1);
        }
        Sound_queue_command(0x92, 0, 0);
        return;
    case 1:
        animation_state = *(s8 *)(rec + 0xA7); /* PS1-layout */
        if (animation_state == -1) {
            *(s16 *)(rec + 0x44) = 0x200; /* PS1-layout */
            *(s16 *)(rec + 0x46) = -0x80; /* PS1-layout */
            *(s16 *)(rec + 0x48) = 0; /* PS1-layout */
            rec[0xA] += 1; /* PS1-layout */
            if (rec[0xB] != 0) { /* PS1-layout */
                rec[0x112] = 3; /* PS1-layout */
                *(s16 *)(rec + 0x116) = -0x400; /* PS1-layout */
            } else {
                rec[0x112] = 1; /* PS1-layout */
                *(s16 *)(rec + 0x116) = 0x400; /* PS1-layout */
            }
            Actor_anim_request(rec, 0x1A, 0, 1);
        }
        rec[0x74] = 1; /* PS1-layout */
        break;
    case 2:
        *(u16 *)(rec + 0x46) += 0x30; /* PS1-layout */
        if (*(s8 *)(rec + 0xA7) == -1) { /* PS1-layout */
            rec[0x110] = 0; /* PS1-layout */
            if (*(s8 *)(rec + 0x74) != 0) { /* PS1-layout */
                rec[0xA] += 1; /* PS1-layout */
                Actor_anim_request(rec, 0x1C, 0, 1);
            } else {
                *(s16 *)(rec + 0x46) = 0; /* PS1-layout */
                rec[0xA] += 2; /* PS1-layout */
                Actor_anim_request(rec, 0x1B, 0, 1);
            }
        } else {
            rec[0x74] = 1; /* PS1-layout */
        }
        break;
    case 3:
        *(u16 *)(rec + 0x46) += 0x30; /* PS1-layout */
        if (*(s8 *)(rec + 0x74) == 0) { /* PS1-layout */
            rec[0xA] += 1; /* PS1-layout */
            *(s16 *)(rec + 0x46) = 0; /* PS1-layout */
            Actor_anim_request(rec, 0x1B, rec[0xA4], 1); /* PS1-layout */
        } else if (*(s8 *)(rec + 0xA7) == -1) { /* PS1-layout */
            Actor_anim_request(rec, 0x12, 0, 1);
            rec[9] = 7; /* PS1-layout */
            rec[0xA] = 5; /* PS1-layout */
        }
        break;
    case 4:
        if (*(s8 *)(rec + 0xA6) == 1) { /* PS1-layout */
            if (rec[0xB] != 0) { /* PS1-layout */
                *(s16 *)(rec + 0x48) = 0xC0; /* PS1-layout */
            } else {
                *(s16 *)(rec + 0x48) = -0xC0; /* PS1-layout */
            }
            Sound_queue_command(0x93, 0, 0);
            rec[9] = 8; /* PS1-layout */
            rec[0xA] = 6; /* PS1-layout */
            return;
        }
        break;
    }
    /* PS1-layout: halfwords +0x44, +0x46 and +0x48 */
    Actor_move_local(rec, *(s16 *)(rec + 0x44), *(s16 *)(rec + 0x46), *(s16 *)(rec + 0x48));
}

/* Action 10. Actor_action_step supplies the displacement direction from the map collision
 * probe. The first phase moves the actor away from the obstruction and queues a command at
 * the resulting position. The next phase starts the follow-up animation when the probe clears. */
void Actor_action_clear_obstruction(u8 *rec) {
    u8 *effect_record;

    switch (rec[0xA]) { /* PS1-layout */
    case 0:
        switch (rec[0xB]) { /* PS1-layout */
        case 1:
            *(s32 *)(rec + 0x24) -= 0x180000; /* PS1-layout */
            *(s32 *)(rec + 0x20) += 0x200000; /* PS1-layout */
            break;
        case 2:
            *(s32 *)(rec + 0x24) += 0x180000; /* PS1-layout */
            *(s32 *)(rec + 0x20) += 0x200000; /* PS1-layout */
            break;
        case 3:
            *(s32 *)(rec + 0x1C) += 0x180000; /* PS1-layout */
            *(s32 *)(rec + 0x20) += 0x200000; /* PS1-layout */
            break;
        case 4:
            *(s32 *)(rec + 0x1C) -= 0x180000; /* PS1-layout */
            *(s32 *)(rec + 0x20) += 0x200000; /* PS1-layout */
            break;
        case 5:
            *(s32 *)(rec + 0x1C) += 0xC0000; /* PS1-layout */
            *(s32 *)(rec + 0x24) -= 0xC0000; /* PS1-layout */
            *(s32 *)(rec + 0x20) += 0x200000; /* PS1-layout */
            break;
        case 6:
            *(s32 *)(rec + 0x1C) -= 0xC0000; /* PS1-layout */
            *(s32 *)(rec + 0x24) += 0xC0000; /* PS1-layout */
            *(s32 *)(rec + 0x20) += 0x200000; /* PS1-layout */
            break;
        case 7:
            *(s32 *)(rec + 0x1C) -= 0xC0000; /* PS1-layout */
            *(s32 *)(rec + 0x24) -= 0xC0000; /* PS1-layout */
            *(s32 *)(rec + 0x20) += 0x200000; /* PS1-layout */
            break;
        case 8:
            *(s32 *)(rec + 0x1C) += 0xC0000; /* PS1-layout */
            *(s32 *)(rec + 0x24) += 0xC0000; /* PS1-layout */
            *(s32 *)(rec + 0x20) += 0x200000; /* PS1-layout */
            break;
        }
        effect_record = Pool_take_small_effect();
        if (effect_record != 0) {
            Actor_init_effect_83((struct PosSrc *)rec, (struct PosDst *)effect_record, 0);
        }
        Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values); /* PS1-layout */
        Actor_anim_request(rec, 0x12, 0, 0);
        *(s16 *)(rec + 0x48) = 0; /* PS1-layout */
        *(s16 *)(rec + 0x46) = 0; /* PS1-layout */
        *(s16 *)(rec + 0x44) = 0; /* PS1-layout */
        break;
    case 1:
        Actor_anim_request(rec, 0x13, 0, 1);
        rec[0xA]++; /* PS1-layout */
        break;
    case 2:
        if (*(s8 *)(rec + 0xA7) == -1) { /* PS1-layout */
            rec[9] = 8; /* PS1-layout */
            rec[0xA] = 6; /* PS1-layout */
        }
        break;
    }
}

void Camera_reset_follow_state(void);

/* Play the light hit reaction selected by Actor_hit_reaction_start.
 * Start the animation and slide in the direction set by the hit. Slow to a stop
 * and wait for the animation to end before returning to action 8, phase 6.
 * PS1-layout: raw actor record fields. */
void Actor_action_slide_from_hit(u8 *rec) {
    switch (rec[0xA]) {
    case 0:
        if (rec[0xB] == 0) {
            Actor_anim_request(rec, 0x20, 0, 1);
            *(s16 *)(rec + 0x44) = -0x200;
        } else {
            Actor_anim_request(rec, 0x21, 0, 1);
            *(s16 *)(rec + 0x44) = 0x200;
        }
        *(s16 *)(rec + 0x46) = 0;
        *(s16 *)(rec + 0x48) = 0;
        rec[0x168] = 1;
        rec[0x169] = 1;
        rec[0x44A] = 0;
        Actor_action_flags_reset(rec);
        Actor_move_local(rec, *(s16 *)(rec + 0x44) /* PS1-layout */, *(s16 *)(rec + 0x46) /* PS1-layout */, *(s16 *)(rec + 0x48) /* PS1-layout */);
        Sound_key_off_voice(0x16);
        Sound_queue_command(0x97, 0, 0);
        Camera_reset_follow_state();
        *(s16 *)(rec + 0x108) = 0;
        rec[0xA]++;
        break;
    case 1:
        if (*(s8 *)(rec + 0xA6) == 1) {
            rec[0xA]++;
        }
        /* fall through: case 2 (the same step) */
    case 2:
        if (rec[0xB] == 0) {
            *(u16 *)(rec + 0x44) += 0x40;
        } else {
            *(u16 *)(rec + 0x44) -= 0x40;
        }
        if (*(s16 *)(rec + 0x44) != 0) {
            Actor_move_local(rec, *(s16 *)(rec + 0x44) /* PS1-layout */, *(s16 *)(rec + 0x46) /* PS1-layout */, *(s16 *)(rec + 0x48) /* PS1-layout */);
        } else {
            *(s16 *)(rec + 0x44) = 0;
            rec[0xA]++;
        }
        break;
    case 3:
        if (*(s8 *)(rec + 0xA7) == -1) {
            rec[9] = 8;
            rec[0xA] = 6;
            rec[0x71] = 0;
            rec[0x168] = 0;
            rec[0x169] = 0;
        }
        break;
    }
}

extern u8 Camera_ledge_command[];
void Camera_replace_queued_command(s32 command_address);
s32 Hud_check_or_open_life_gauge(s32 request_open);
#include "distbyte.h"

/* Action 0xC. Starts a backward fall for the heavy hit reaction.
 * Advances the vertical speed until landing, then changes the animation and
 * either restores facing for recovery or enters actor mode 2. PS1-layout. */
void Actor_action_reel_from_hit(u8 *rec) {
    switch (rec[0xA]) {
    case 0:
    case 1:
        Actor_anim_request(rec, 0x22, -(rec[0xA] != 0) & 6, 1); /* PS1-layout */
        *(s16 *)(rec + 0x44) = -0x200;
        Actor_action_flags_reset(rec);
        *(s16 *)(rec + 0x46) = -0x160;
        *(s16 *)(rec + 0x48) = 0;
        rec[0x74] = 1;
        *(s8 *)(rec + 0x110) = -1;
        rec[0x168] = 1;
        rec[0x169] = 1;
        rec[0x44A] = 0;
        Actor_move_local(rec, *(s16 *)(rec + 0x44) /* PS1-layout */, *(s16 *)(rec + 0x46) /* PS1-layout */, *(s16 *)(rec + 0x48) /* PS1-layout */);
        Sound_key_off_voice(0x16);
        Sound_queue_command(0x98, 0, 0);
        Camera_reset_follow_state();
        *(s16 *)(rec + 0x108) = 0;
        rec[0xA]++;
        break;
    case 2:
        if (*(s8 *)(rec + 0x74) == 0) {
            Actor_anim_request(rec, 0x23, 0, 1);
            Sound_queue_command(0x99, 0, 0);
            rec[0xA]++;
        } else {
            if (*(s8 *)(rec + 0xA6) == 1) {
                rec[0xA] += 2;
            }
            *(u16 *)(rec + 0x46) += 0x30;
            Actor_move_local(rec, *(s16 *)(rec + 0x44) /* PS1-layout */, *(s16 *)(rec + 0x46) /* PS1-layout */, *(s16 *)(rec + 0x48) /* PS1-layout */);
        }
        break;
    case 3:
        if (*(s8 *)(rec + 0xA7) == -1) {
            if (*(s16 *)(rec + 0x6E) >= 0) {
                Actor_anim_request(rec, 0x25, 0, 1);
                rec[0x112] = 0;
                *(u16 *)(rec + 0x56) -= *(u16 *)(rec + 0x116);
                *(u16 *)(rec + 0x116) = 0;
                Camera_replace_queued_command(PS1_A(Camera_ledge_command));
                Hud_life_gauge_close();
                rec[9] = 8;
                rec[0xA] = 6;
                rec[0x110] = 1;
                rec[0x71] = 0;
                rec[0x168] = 0;
                rec[0x169] = 0;
                rec[0x111] = 0x30;
            } else {
                rec[8] = 2;
                rec[9] = 0;
            }
        }
        break;
    case 4:
        if (*(s8 *)(rec + 0x74) == 0) {
            Actor_anim_request(rec, 0x24, 0, 1);
            if (Hud_check_or_open_life_gauge(8) != 0) {
                if (*(s8 *)(rec + 0x16A) == 0) {
                    *(u16 *)(rec + 0x6E) -= 8;
                }
            }
            Camera_set_shake_from_distance(0x1E, 0x400, 0x2800, (s16 *)(rec + 0x14)); /* PS1-layout */
            Sound_queue_command(0x99, 0, 0);
            rec[0xA]++;
        } else {
            *(u16 *)(rec + 0x46) += 0x30;
            Actor_move_local(rec, *(s16 *)(rec + 0x44) /* PS1-layout */, *(s16 *)(rec + 0x46) /* PS1-layout */, *(s16 *)(rec + 0x48) /* PS1-layout */);
        }
        break;
    case 5:
        if (*(s8 *)(rec + 0xA7) == -1) {
            if (*(s16 *)(rec + 0x6E) >= 0) {
                Actor_anim_request(rec, 0x29, 0, 1);
                rec[0x112] = 0;
                *(u16 *)(rec + 0x56) -= *(u16 *)(rec + 0x116);
                *(u16 *)(rec + 0x116) = 0;
                Camera_replace_queued_command(PS1_A(Camera_ledge_command));
                Hud_life_gauge_close();
                rec[9] = 8;
                rec[0xA] = 6;
                rec[0x110] = 1;
                rec[0x71] = 0;
                rec[0x168] = 0;
                rec[0x169] = 0;
                rec[0x111] = 0x30;
            } else {
                rec[8] = 2;
                rec[9] = 0;
            }
        }
        break;
    }
}

void Actor_fall_start(u8 *rec);

/* Actor action 13, entered by Actor_try_ledge_step on reaching a ledge. Wait for the initial animation,
 * then probe ahead of the actor with Map_probe_floor. Step onto a valid floor or start a fall.
 * Held buttons select the follow-up animation or drop. Record accesses use the PS1 layout. */
void Actor_action_step_ledge(u8 *rec) {
    u16 held_buttons = *(u16 *)(rec + 0x11C); /* PS1-layout */
    struct {
        u16 vx, vy, vz, vpad; /* unsigned halfwords: the asm zero-extends them (lhu) and a wider field changes 40+ lines (formlint) */
    } ahead;
    s32 quadrant;
    s32 floor;
    s32 height;
    s32 gap;
    s32 edge;

    switch (rec[0xA]) { /* PS1-layout */
    case 0:
        Actor_action_flags_reset(rec);
        Actor_anim_request(rec, 0x1D, 0, 0);
        Sound_queue_command(0x9F, 0, 0);
        rec[0x44A] = 0; /* PS1-layout */
        *(u16 *)(rec + 0xB4) = 0; /* PS1-layout */
        rec[0x44D] = 0; /* PS1-layout */
        rec[0xA]++; /* PS1-layout */
        break;
    case 1:
        if (*(s8 *)(rec + 0xA7) == -1) { /* PS1-layout */
            Actor_anim_request(rec, 0x1E, 0, 0);
            rec[0xA]++; /* PS1-layout */
        }
        break;
    case 2:
        if (*(u16 *)(rec + 0x126) & held_buttons) { /* PS1-layout */
            rec[0xA] = 6; /* PS1-layout */
            break;
        }
        ahead = *(typeof(ahead) *)(rec + 0x14); /* PS1-layout */
        quadrant = ((*(s16 *)(rec + 0x56) - *(s16 *)(rec + 0x116)) + 0x200) >> 10; /* PS1-layout */
        if (quadrant & 1) {
            if (quadrant & 2) {
                edge = ahead.vx + 1;
                ahead.vx = *PS1_P(u16, *(u32 *)(rec + 0x78) + 2) + edge; /* PS1-layout */
            } else {
                edge = ahead.vx - 1;
                ahead.vx = *PS1_P(u16, *(u32 *)(rec + 0x78) + 0) + edge; /* PS1-layout */
            }
        } else {
            if (quadrant & 2) {
                edge = ahead.vz + 1;
                ahead.vz = *PS1_P(u16, *(u32 *)(rec + 0x78) + 6) + edge; /* PS1-layout */
            } else {
                edge = ahead.vz - 1;
                ahead.vz = *PS1_P(u16, *(u32 *)(rec + 0x78) + 4) + edge; /* PS1-layout */
            }
        }
        ahead.vy -= 0x98;
        floor = Map_probe_floor((u8 *)&ahead, NULL, 0, rec[1]) + 0x98; /* PS1-layout */
        height = *(s16 *)(rec + 0x16); /* PS1-layout */
        gap = height - floor;
        /* the step-up stores are written in both arms of the sign test (one copy per arm is the form that matches; the test of the held buttons follows them) */
        if (gap >= 0) {
            if (gap < 0x20) {
                *(s16 *)(rec + 0x16) = floor; /* PS1-layout */
                *(s32 *)(rec + 0x20) = (u32)floor << 16; /* PS1-layout */
            } else {
                Actor_fall_start(rec);
                break;
            }
        } else {
            if (floor - height < 0x20) {
                *(s16 *)(rec + 0x16) = floor; /* PS1-layout */
                *(s32 *)(rec + 0x20) = (u32)floor << 16; /* PS1-layout */
            } else {
                Actor_fall_start(rec);
                break;
            }
        }
        if (*(u16 *)(rec + 0x124) & held_buttons) { /* PS1-layout */
            rec[0x75] = 2; /* PS1-layout */
            rec[0x74] = 2; /* PS1-layout */
            rec[0x76] = 0; /* PS1-layout */
            *(s16 *)(rec + 0x44) = 0; /* PS1-layout */
            *(s16 *)(rec + 0x48) = 0; /* PS1-layout */
            rec[0xA]++; /* PS1-layout */
            *(s16 *)(rec + 0x46) = ((*(u16 *)(rec + 0x16) - *(u16 *)(rec + 0x2E)) << 5) - 0x90; /* PS1-layout */
            Actor_anim_request(rec, 0x1F, 0, 0);
        }
        break;
    case 3:
        Actor_move_local(rec, 0, *(s16 *)(rec + 0x46), 0); /* PS1-layout */
        if (*(s8 *)(rec + 0xA6) == 1) { /* PS1-layout */
            rec[0xA]++; /* PS1-layout */
        }
        break;
    case 4:
        *(s16 *)(rec + 0x44) = 0x50; /* PS1-layout */
        *(s16 *)(rec + 0x46) = -0x1B0; /* PS1-layout */
        *(s16 *)(rec + 0x48) = 0; /* PS1-layout */
        /* PS1-layout: halfwords +0x44 and +0x46 */
        Actor_move_local(rec, *(s16 *)(rec + 0x44), *(s16 *)(rec + 0x46), 0);
        rec[0xA]++; /* PS1-layout */
        break;
    case 5:
        *(u16 *)(rec + 0x46) += 0x30; /* PS1-layout */
        /* PS1-layout: halfwords +0x44 and +0x46 */
        Actor_move_local(rec, *(s16 *)(rec + 0x44), *(s16 *)(rec + 0x46), 0);
        if (*(s8 *)(rec + 0x74) == 0) { /* PS1-layout */
            Actor_anim_request(rec, 0x13, 0, 1);
            Sound_queue_command(0x93, 0, 0);
            rec[9] = 8; /* PS1-layout */
            rec[0xA] = 6; /* PS1-layout */
        }
        if (*(s8 *)(rec + 0xA7) == -1) { /* PS1-layout */
            Actor_fall_start(rec);
        }
        break;
    case 6:
        *(s16 *)(rec + 0x44) = -0x2A; /* PS1-layout */
        *(s16 *)(rec + 0x46) = 0; /* PS1-layout */
        *(s16 *)(rec + 0x48) = 0; /* PS1-layout */
        Actor_move_local(rec, *(s16 *)(rec + 0x44), 0, 0); /* PS1-layout */
        Actor_fall_start(rec);
        break;
    }
}

/* Starts the fall of an actor record (PS1-layout: raw byte offsets): mode 7, phase 4, +0x74 = +0x75 = 1, animation 0x12 (the tail of Actor_check_floor_drop without the turn halfwords). */
void Actor_fall_start(u8 *rec) {
    rec[9] = 7; /* PS1-layout */
    *(s16 *)(rec + 0xA) = 4; /* PS1-layout */
    rec[0x75] = 1; /* PS1-layout */
    rec[0x74] = 1; /* PS1-layout */
    Actor_action_set_flag0(rec);
    Actor_anim_request(rec, 0x12, 0, 1);
}

/* A step of the play path's player record (PS1-layout; byte +0xA the phase, +0x174 the lock-on/target bits 0xC0): the first call sets the phase to 1 and clears the three position
 * halfwords (+0x44..+0x48) and +0x108, +0x10A, +0x10E. With a target record (the PS1 address Nearobj_target, 0 for none), bit 1 of Hud_drawn_gauges and Actor_manual_aim_requested(rec) == 0, it aims
 * at the target: the bearing of the record's position (+0x14) to the target's
 * (Math_bearing_between_positions, & 0xFFF) goes to +0x10A, the turn needed against the heading +0x56 (wrapped into -0x800..0x800) goes to Actor_turn_heading with the lock-on test (flag 1 when no
 * lock-on bit, else 0 unless Actor_test_held_weapon_request says the button is held), and the pitch +0x108 follows the elevation (Math_pitch_between_positions - 0xC00) with an acceleration +0x10E that grows by 4 up
 * to 0x40 (or -4 down to -0x40) while the pitch is below (above) the elevation and drops to 0 on a reversal; the pitch stays within +-0x1C0, then Camera_set_aim_pitch(pitch, 0x15E). Without
 * a target: Actor_aim_pitch_from_input(rec, 2, 0x40), Camera_set_aim_pitch(pitch, 0x15E), +0x10E = 0, and Actor_aim_turn_step(rec, 4, 0x48, 1) when no lock-on bit, else (Actor_weapon_blocks_turn_movement == 0) the same with 0, else
 * the halfword +0xB4 = 0. */
extern s32 Nearobj_target[]; /* the PS1 address of the target record (0 for none) */
extern u32 Hud_drawn_gauges[];

void Actor_action_aim_target(u8 *rec) {
    u32 tgt;
    s32 aim, cur;
    s16 cur2, step; /* s16 NEEDED: as s32, cur2 gives 29 and step 32 differing lines, 712 -> 708 B (formlint) */

    if (rec[0xA] == 0) {
        rec[0xA] = 1;
        *(s16 *)(rec + 0x44) = 0;
        *(s16 *)(rec + 0x46) = 0;
        *(s16 *)(rec + 0x48) = 0;
        *(s16 *)(rec + 0x108) = 0;
        *(s16 *)(rec + 0x10A) = 0;
        *(s16 *)(rec + 0x10E) = 0;
    }
    tgt = Nearobj_target[0];
    if (tgt == 0 || !(Hud_drawn_gauges[0] & 2) || Actor_manual_aim_requested(rec) != 0) {
        Actor_aim_pitch_from_input(rec, 2, 0x40);
        PC_HOOK(aim_pitch, rec, 0);
        Camera_set_aim_pitch(*(s16 *)(rec + 0x108), 0x15E); /* PS1-layout: actor aim pitch */
        *(s16 *)(rec + 0x10E) = 0;
        if (!(*(s8 *)(rec + 0x174) & 0xC0)) {
            Actor_aim_turn_step(rec, 4, 0x48, 1);
        } else if (Actor_weapon_blocks_turn_movement(rec) == 0) {
            Actor_aim_turn_step(rec, 4, 0x48, 0);
        } else {
            *(s16 *)(rec + 0xB4) = 0;
        }
    } else {
        *(s16 *)(rec + 0x10A) = Math_bearing_between_positions(rec + 0x14, PS1_P(u8, tgt) + 0x14) & 0xFFF; /* PS1-layout */
        aim = *(s16 *)(rec + 0x56) - *(s16 *)(rec + 0x10A);
        if (aim > 0x800) {
            aim -= 0x1000;
        }
        if (aim < -0x800) {
            aim += 0x1000;
        }
        if (!(*(s8 *)(rec + 0x174) & 0xC0)) {
            Actor_turn_heading(rec, aim, 1);
        } else if (Actor_test_held_weapon_request(rec) == 0) {
            Actor_turn_heading(rec, aim, 0);
        }
        aim = Math_pitch_between_positions(rec + 0x14, PS1_P(u8, tgt) + 0x14) - 0xC00; /* PS1-layout: both positions at +0x14 */
        cur = *(s16 *)(rec + 0x108);
        if (aim == cur) {
            *(s16 *)(rec + 0x10E) = 0;
        } else if (aim - cur > 0) {
            if (*(s16 *)(rec + 0x10E) < 0) {
                *(s16 *)(rec + 0x10E) = 0;
            } else {
                *(s16 *)(rec + 0x10E) += 4;
                if (*(s16 *)(rec + 0x10E) > 0x40) {
                    *(s16 *)(rec + 0x10E) = 0x40;
                }
            }
            cur2 = *(s16 *)(rec + 0x108);
            step = *(s16 *)(rec + 0x10E);
            if (aim - cur2 > step) {
                *(s16 *)(rec + 0x108) = cur2 + step;
            } else {
                *(s16 *)(rec + 0x108) = aim;
            }
            if (*(s16 *)(rec + 0x108) > 0x1C0) {
                *(s16 *)(rec + 0x108) = 0x1C0;
            }
        } else {
            if (*(s16 *)(rec + 0x10E) > 0) {
                *(s16 *)(rec + 0x10E) = 0;
            } else {
                *(s16 *)(rec + 0x10E) -= 4;
                if (*(s16 *)(rec + 0x10E) < -0x40) {
                    *(s16 *)(rec + 0x10E) = -0x40;
                }
            }
            if (aim - *(s16 *)(rec + 0x108) < *(s16 *)(rec + 0x10E)) {
                *(s16 *)(rec + 0x108) += *(s16 *)(rec + 0x10E);
            } else {
                *(s16 *)(rec + 0x108) = aim;
            }
            if (*(s16 *)(rec + 0x108) < -0x1C0) {
                *(s16 *)(rec + 0x108) = -0x1C0;
            }
        }
        PC_HOOK(aim_pitch, rec, 1);
        Camera_set_aim_pitch(*(s16 *)(rec + 0x108), 0x15E); /* PS1-layout: actor aim pitch */
    }
}

/* The heading +0x56 turns towards the bearing +0x10A: a turn `turn` (the heading minus the bearing, -0x800..0x800) of less than 0x80 either way snaps to it (+0xB4 = 0), else the
 * heading moves by 0x80 against the sign of `turn` (+0xB4 = -0x80 or 0x80, added to +0x56). With `flag` the animation call Actor_anim_request(rec, 0, ...) (snapped: 0, else 0xD). */
/* MATCHING (m7-swfix21; was FUNCTIONAL, 8 differing lines): the magnitude as a conditional expression in the test, with no local (a `mag` local moved the
 * abs ahead of the prologue's stores and kept the first call's `move a0,s0`). Native test src/pc/functest/Actor_turn_heading.c (kept). */
void Actor_turn_heading(u8 *rec, s32 turn, s32 flag) {
    if ((turn < 0 ? -turn : turn) < 0x80) {
        u32 head = *(u16 *)(rec + 0x10A); /* PS1-layout */

        *(u16 *)(rec + 0xB4) = 0;
        *(u16 *)(rec + 0x56) = head;
        if (flag != 0) {
            Actor_anim_request(rec, 0, 0, 0);
        }
    } else {
        if (turn > 0) {
            *(s16 *)(rec + 0xB4) = -0x80;
        } else {
            *(s16 *)(rec + 0xB4) = 0x80;
        }
        if (flag != 0) {
            Actor_anim_request(rec, 0xD, 0, 0);
        }
        *(u16 *)(rec + 0x56) += *(u16 *)(rec + 0xB4);
    }
}

extern u8 D_800C1B93[]; /* inside Game_work (+0x83): a flag byte (outside the gp window) */
extern s8 Game_manual_aim_forced[]; /* inside Game_work (+0x56): a signed flag byte */

/* A nonzero return selects manual aim even with a target available. One parameter: the body never reads a1 (it loads +0x11C into a1 first) and its one caller passes
 * only the record (Actor_action_aim_target's call slot holds `move a0,s0`, no a1 load).
 * Game_work +0x56 forces manual aim. In mode 0, the +0x13E button
 * requests it. In mode 1, it stays active unless +0x140 is held. */
s32 Actor_manual_aim_requested(u8 *actor) {
    u32 held_buttons = *(u16 *)(actor + 0x11C); /* PS1-layout */
    s32 lock_mode;

    if (Game_manual_aim_forced[0] == 0) {
#ifdef VERSION_PC
        if (PC_HOOK(manual_aim, actor, &lock_mode)) { /* 2.0 aim: manual unless the lock-on button is held (include/pc_hooks.h) */
            return lock_mode;
        }
#endif
        lock_mode = D_800C1B93[0];
        if (lock_mode != 0 || (held_buttons & *(u16 *)(actor + 0x13E)) == 0) { /* PS1-layout */
            if (lock_mode != 1 || (held_buttons & *(u16 *)(actor + 0x140)) != 0) { /* PS1-layout */
                return 0;
            }
        }
    }
    return 1;
}

/* Action 0xF starts animation 0x80 and holds the saved pose.
 * Copies the current position and rotation to the previous-frame fields,
 * reloads the saved pose, and resumes Actor_action_reel_from_hit in phase 2. */
void Actor_action_hold_saved_pose(u8 *rec) {
    /* PS1-layout: the record's state +0xA, bytes +9, +0xAC, +0xAD and the fields at +0x14, +0x1C, +0x2C, +0x34, +0x54, +0x5C, +0x428, +0x438, +0x440 */
    switch (((StgRec *)rec)->state) {
    case 0:
        Actor_anim_request(rec, 0x80, 0, 1);
        ((StgRec *)rec)->state++;
        break;
    case 1:
        *(Bytes8 *)&rec[0x2C] = *(Bytes8 *)&rec[0x14]; /* PS1-layout: fields of the record */
        *(Words16 *)&rec[0x34] = *(Words16 *)&rec[0x1C]; /* PS1-layout */
        *(Bytes8 *)&rec[0x5C] = *(Bytes8 *)&rec[0x54]; /* PS1-layout */
        rec[0xAD] = rec[0xAC]; /* PS1-layout */
        *(Bytes8 *)&rec[0x14] = *(Bytes8 *)&rec[0x438]; /* PS1-layout */
        *(Words16 *)&rec[0x1C] = *(Words16 *)&rec[0x428]; /* PS1-layout */
        *(Bytes8 *)&rec[0x54] = *(Bytes8 *)&rec[0x440]; /* PS1-layout */
        break;
    case 2:
        ((StgRec *)rec)->f09 = 0xC;
        ((StgRec *)rec)->state = 0;
        break;
    }
}

/* Enter the hold animation when a scene request starts. Phase 1 waits
 * for the scene to advance it. Play the exit animation, then go idle. */
void Actor_action_hold_for_scene(u8 *actor) {
    switch (((StgRec *)actor)->state) {
    case 0:
        Actor_anim_request(actor, 0x30, 0, 1);
        ((StgRec *)actor)->state++;
        break;
    case 1:
        break;
    case 2:
        Actor_anim_request(actor, 0x31, 0, 1);
        ((StgRec *)actor)->state++;
        break;
    case 3:
        if (((StgRec *)actor)->fA7 == -1) {
            ((StgRec *)actor)->f09 = 0;
            ((StgRec *)actor)->state = 0;
        }
        break;
    }
}

/* Actor_action_step dispatches action 0x11 here. On entry, request
 * animation 0x33 and advance the actor's action step to 1. */
void Actor_action_start_anim_33(u8 *actor) {
    if (((StgRec *)actor)->state == 0) {
        Actor_anim_request(actor, 0x33, 0, 1);
        ((StgRec *)actor)->state++;
    }
}

/* Actor_action_step dispatches action 0x12 here. On entry, request
 * animation 0x34 and advance the actor's action step to 1. */
void Actor_action_start_anim_34(u8 *actor) {
    if (((StgRec *)actor)->state == 0) {
        Actor_anim_request(actor, 0x34, 0, 1);
        ((StgRec *)actor)->state++;
    }
}

/* Actor_action_step dispatches action 0x13 here. On entry, request
 * animation 0x35 and advance the actor's action step to 1. */
void Actor_action_start_anim_35(u8 *actor) {
    if (((StgRec *)actor)->state == 0) {
        Actor_anim_request(actor, 0x35, 0, 1);
        ((StgRec *)actor)->state++;
    }
}

/* Actor_action_step dispatches action 0x14 here. On entry, request
 * animation 0x36 and advance the actor's action step to 1. */
void Actor_action_start_anim_36(u8 *actor) {
    if (((StgRec *)actor)->state == 0) {
        Actor_anim_request(actor, 0x36, 0, 1);
        ((StgRec *)actor)->state++;
    }
}

s32 Actor_try_enter_aim(u8 *actor);
s32 Actor_try_weapon_request(u8 *rec, s32 request);
s32 Actor_seek_target(u8 *rec);
s32 Actor_weapon_blocks_idle_starters(u8 *actor);
s32 Actor_try_jump(u8 *actor);
s32 Actor_test_weapon_start_frame(u8 *rec);
s32 Actor_try_move_forward(u8 *actor);
s32 Actor_try_move_left(u8 *actor, s32 use_edge);
s32 Actor_try_move_right(u8 *actor, s32 use_edge);
s32 Actor_try_move_back(u8 *actor, s32 use_edge);
s32 Actor_try_walk_forward(u8 *rec);
s32 Actor_try_side_step(u8 *actor, s32 use_edge);
s32 Actor_try_walk_backward(u8 *rec, s32 use_edge);
s32 Actor_try_turn(u8 *actor);
s32 Actor_try_steer_forward(u8 *rec);

/* Unsigned pad samples and the two opposing side-step masks. */
typedef struct {
    u8 pad0[0x11C];
    u16 held, pressed;
    u8 pad120[0x130 - 0x120];
    u16 f130, f132;
} ActButtons;
PS1_LAYOUT(ActButtons, 0x134);

/* Choose an action from idle (slot 0 of Actor_action_first_handlers). Track the target, then check weapon
 * requests and movement starters against the held buttons and the newly pressed direction.
 * Run the hold timer when no starter takes over. */
void Actor_action_choose_idle(u8 *rec) {
    u32 held_buttons = ((ActButtons *)rec)->held;
    u32 pressed_buttons = ((ActButtons *)rec)->pressed;

    if (Actor_try_enter_aim(rec) != 0 || Actor_seek_target(rec) != 0) {
        ((ActReset *)rec)->modifier_hold_frames = 0;
        return;
    }
    if (pressed_buttons & ((((PL_WORK *)rec)->btn_forward | ((PL_WORK *)rec)->btn_back) | (((PL_WORK *)rec)->btn_side_left | ((PL_WORK *)rec)->btn_side_right))) {
        ((StgRec *)rec)->f0B = 0;
    }
    if ((held_buttons & (((PL_WORK *)rec)->btn_jump | ((((PL_WORK *)rec)->btn_forward | ((PL_WORK *)rec)->btn_back) | (((PL_WORK *)rec)->btn_side_left | ((PL_WORK *)rec)->btn_side_right)) |
                 (((PL_WORK *)rec)->btn_normal_attack | ((PL_WORK *)rec)->btn_special_attack) | (((PL_WORK *)rec)->btn_turn_left | ((PL_WORK *)rec)->btn_turn_right))) ||
        (rec[0x176] & 3) != 0) { /* PS1-layout: action request bits */
        ((ActReset *)rec)->modifier_hold_frames = 0;
        if (Actor_weapon_blocks_idle_starters(rec) == 0) {
            Actor_try_weapon_request(rec, 0);
            if (Actor_try_jump(rec) != 0) {
                return;
            }
            /* The action argument selects the movement direction. */
            if (Actor_test_held_weapon_request(rec) != 0 || Actor_test_weapon_start_frame(rec) == 0 || ((StgRec *)rec)->f0B != 0 ||
                (Actor_try_move_forward(rec) == 0 && Actor_try_move_left(rec, ((StgRec *)rec)->f0B) == 0 && Actor_try_move_right(rec, ((StgRec *)rec)->f0B) == 0 &&
                 Actor_try_move_back(rec, ((StgRec *)rec)->f0B) == 0)) {
                if ((((PL_WORK *)rec)->f174 & 0xC0) == 0 && *(s8 *)(rec + 0x177) == 0) { /* PS1-layout: signed movement flag */
                    if (Actor_try_walk_forward(rec) != 0 || Actor_try_side_step(rec, ((StgRec *)rec)->f0B) != 0 || Actor_try_walk_backward(rec, ((StgRec *)rec)->f0B) != 0) {
                        return;
                    }
                }
            } else {
                return;
            }
        }
        if (Actor_weapon_blocks_turn_movement(rec) == 0) {
            Actor_try_turn(rec);
        }
    }
    Actor_try_steer_forward(rec);
}

/* The part of an actor record (PS1-layout) that Actor_action_choose_standing reads and writes: the step byte +9, the delay halfword +0xA (its high byte +0xB is read through `rec`), the facing +0x112, the held pad word +0x11C and the button masks. */
typedef struct {
    u8 pad0[9];
    u8 action;
    u16 f0A;
    u8 f0C_pad[0x112 - 0xC];
    u8 move_dir;
    u8 pad113[0x11C - 0x113];
    u16 held;
    u8 pad11E[0x124 - 0x11E];
    u16 btn_forward, btn_back;
    u8 pad128[0x12C - 0x128];
    u16 btn_side_left, btn_side_right;
    u8 pad130[0x134 - 0x130];
    u16 btn_modifier;
    u8 pad136[0x138 - 0x136];
    u16 btn_jump, btn_normal_attack, btn_special_attack;
    u8 pad13E[0x174 - 0x13E];
    s8 f174;
    u8 pad175[0x177 - 0x175];
    s8 f177;
} ActStand;
PS1_LAYOUT(ActStand, 0x178);

/* The action chooser of an actor record while it stands (the second one next to Actor_action_choose_idle): unless Actor_seek_target answers, a pad word +0x11C that shares a bit with the masks
 * +0x124/+0x126/+0x12C/+0x12E/+0x138/+0x13A/+0x13C runs Actor_try_weapon_request(rec, 0) and the action starters Actor_try_jump, Actor_try_move_forward, Actor_try_move_back(rec, 0) (the first to answer non-zero ends it),
 * then (byte +0x174 & 0xC0 and byte +0x177 clear) Actor_try_walk_forward and Actor_try_walk_backward(rec, 0). Any that leaves it standing sets the state: with byte +0xB set the mask +0x124, else +0x126, picks
 * the next step (byte +9 = 2, halfword +0xA = 0, byte +0x112 = 0 or 2) unless the mask +0x134 also matches; no matching mask (or no button at all) puts byte +9 and halfword +0xA to 0. */
void Actor_action_choose_standing(u8 *rec) {
    ActStand *a = (ActStand *)rec;
    u16 held = a->held; /* u16 like the field: u32 or s32 is 4 differing lines */

    if (Actor_seek_target(rec) == 0) {
        if ((held & (a->btn_jump | ((a->btn_forward | a->btn_back) | (a->btn_side_left | a->btn_side_right)) | (a->btn_normal_attack | a->btn_special_attack))) &&
            Actor_try_weapon_request(rec, 0) == 0) {
            if (Actor_try_jump(rec) == 0 && Actor_try_move_forward(rec) == 0 && Actor_try_move_back(rec, 0) == 0) {
                if ((a->f174 & 0xC0) == 0 && a->f177 == 0) {
                    if (Actor_try_walk_forward(rec) == 0 && Actor_try_walk_backward(rec, 0) == 0) {
                        if (rec[0xB] != 0) { /* PS1-layout: the high byte of the halfword +0xA (f0A) */
                            if (held & a->btn_forward) {
                                if ((held & a->btn_modifier) == 0) {
                                    a->action = 2;
                                    a->f0A = 0;
                                    a->move_dir = 0;
                                }
                            } else {
                                goto clear;
                            }
                        } else if (held & a->btn_back) {
                            if ((held & a->btn_modifier) == 0) {
                                a->action = 2;
                                a->f0A = 0;
                                a->move_dir = 2;
                            }
                        } else {
                            goto clear;
                        }
                    }
                } else {
                    goto clear;
                }
            }
        } else {
clear:
            a->action = 0;
            a->f0A = 0;
        }
    }
}

#define H16(o) (*(u16 *)(rec + (o)))

s32 Actor_try_jump_with_recovery(u8 *actor);

/* The walk/stand step of an actor record (PS1-layout; word 2 of the action table Actor_action_first_handlers), by the facing byte +0x112 (0..3; any other value only
 * raises the delay byte +0xA to 5). The held word +0x11C against the button masks +0x124 .. +0x13C: no button of the facing's set ends in the default
 * (+9 = 0 and Actor_action_flags_reset for the facing 0); a button starts Actor_try_weapon_request(rec, 1) and then the action starters Actor_try_jump_with_recovery, Actor_try_walk_backward,
 * Actor_try_move_back, Actor_try_move_forward, Actor_try_move_left, Actor_try_move_right in the facing's order, the first to answer non-zero ending it.
 * MATCHING (m7-lane6big2; FUNCTIONAL before, docs/hard-ptrorder.md): each facing ends in `break` to the delay clamp after the switch and keeps
 * its own copy of the run start (+9 = 5), which gcc's cross-jumping folds into facing 3's (the asm's shared tails); the facings are in order
 * 0..3 and facings 1 and 3 test their button pair in full twice (CSE shares it). Equivalence test: src/pc/functest/Actor_action_choose_by_facing.c. */
void Actor_action_choose_by_facing(u8 *rec) {
    u16 held_buttons = ((ActButtons *)rec)->held;
    s32 facing = *(s8 *)(rec + 0x112); /* PS1-layout */
    u32 pressed_buttons = ((ActButtons *)rec)->pressed;

    switch (facing) {
    case 0:
        if (held_buttons & (((PL_WORK *)rec)->btn_jump | ((((PL_WORK *)rec)->btn_forward | ((PL_WORK *)rec)->btn_back) | (((PL_WORK *)rec)->btn_side_left | ((PL_WORK *)rec)->btn_side_right)) | (((PL_WORK *)rec)->btn_normal_attack | ((PL_WORK *)rec)->btn_special_attack))) {
            Actor_try_weapon_request(rec, 1);
            if (Actor_try_jump_with_recovery(rec) != 0) {
                return;
            }
            if (Actor_try_walk_backward(rec, 0) != 0) {
                return;
            }
            if (Actor_try_move_back(rec, 0) != 0) {
                return;
            }
            if (held_buttons & ((PL_WORK *)rec)->btn_forward) {
                if (held_buttons & ((PL_WORK *)rec)->btn_modifier) {
                    ((StgRec *)rec)->f09 = 1;
                    H16(0xA) = 0;
                }
                return;
            }
        }
        ((StgRec *)rec)->f09 = 0;
        H16(0xA) = 0;
        Actor_action_flags_reset(rec);
        return;
    case 1:
        if ((held_buttons & (((PL_WORK *)rec)->btn_jump | ((((PL_WORK *)rec)->btn_forward | ((PL_WORK *)rec)->btn_back) | (((PL_WORK *)rec)->btn_side_left | ((PL_WORK *)rec)->btn_side_right)) | (((PL_WORK *)rec)->btn_normal_attack | ((PL_WORK *)rec)->btn_special_attack))) == 0 ||
            (held_buttons & (((PL_WORK *)rec)->btn_side_left | ((PL_WORK *)rec)->btn_side_right)) == (((PL_WORK *)rec)->btn_side_left | ((PL_WORK *)rec)->btn_side_right)) {
            break;
        }
        if (Actor_test_held_weapon_request(rec) != 0) {
            break;
        }
        Actor_try_weapon_request(rec, 1);
        if (Actor_try_jump_with_recovery(rec) != 0) {
            return;
        }
        if ((held_buttons & ((PL_WORK *)rec)->btn_modifier) == 0) {
            if (Actor_try_move_forward(rec) != 0) {
                return;
            }
            if (Actor_try_move_back(rec, 0) != 0) {
                return;
            }
            if (Actor_try_move_right(rec, 0) != 0) {
                return;
            }
            if (held_buttons & ((PL_WORK *)rec)->btn_side_left) {
                return;
            }
        } else {
            if (D_800C1B93[0] != 0) {
                break;
            }
            if (held_buttons & ((PL_WORK *)rec)->btn_side_left) {
                if (((StgRec *)rec)->state < 5) {
                    ((StgRec *)rec)->f09 = 5;
                    H16(0xA) = 0;
                    Actor_action_flags_reset(rec);
                }
                return;
            }
        }
        break;
    case 2:
        if ((held_buttons & (((PL_WORK *)rec)->btn_jump | ((((PL_WORK *)rec)->btn_forward | ((PL_WORK *)rec)->btn_back) | (((PL_WORK *)rec)->btn_side_left | ((PL_WORK *)rec)->btn_side_right)) | (((PL_WORK *)rec)->btn_normal_attack | ((PL_WORK *)rec)->btn_special_attack))) == 0) {
            break;
        }
        if (pressed_buttons & (((PL_WORK *)rec)->btn_normal_attack | ((PL_WORK *)rec)->btn_special_attack)) {
            if (pressed_buttons & ((PL_WORK *)rec)->btn_normal_attack) {
                rec[0x176] = 2; /* PS1-layout */
            } else {
                rec[0x176] = 1; /* PS1-layout */
            }
            break;
        }
        if (Actor_try_jump_with_recovery(rec) != 0) {
            return;
        }
        if ((held_buttons & ((PL_WORK *)rec)->btn_modifier) == 0) {
            if (held_buttons & ((PL_WORK *)rec)->btn_back) {
                return;
            }
            if (Actor_try_move_forward(rec) != 0) {
                return;
            }
            if (Actor_try_move_left(rec, 0) != 0) {
                return;
            }
            if (Actor_try_move_right(rec, 0) != 0) {
                return;
            }
        } else {
            if (D_800C1B93[0] != 0) {
                break;
            }
            if (held_buttons & ((PL_WORK *)rec)->btn_back) {
                if (((StgRec *)rec)->state < 5) {
                    ((StgRec *)rec)->f09 = 5;
                    H16(0xA) = 0;
                    Actor_action_flags_reset(rec);
                }
                return;
            }
        }
        break;
    case 3:
        if ((held_buttons & (((PL_WORK *)rec)->btn_jump | ((((PL_WORK *)rec)->btn_forward | ((PL_WORK *)rec)->btn_back) | (((PL_WORK *)rec)->btn_side_left | ((PL_WORK *)rec)->btn_side_right)) | (((PL_WORK *)rec)->btn_normal_attack | ((PL_WORK *)rec)->btn_special_attack))) == 0 ||
            (held_buttons & (((PL_WORK *)rec)->btn_side_left | ((PL_WORK *)rec)->btn_side_right)) == (((PL_WORK *)rec)->btn_side_left | ((PL_WORK *)rec)->btn_side_right)) {
            break;
        }
        if (Actor_test_held_weapon_request(rec) != 0) {
            break;
        }
        Actor_try_weapon_request(rec, 1);
        if (Actor_try_jump_with_recovery(rec) != 0) {
            return;
        }
        if (held_buttons & ((PL_WORK *)rec)->btn_modifier) {
            if (D_800C1B93[0] != 0) {
                break;
            }
            if (held_buttons & ((PL_WORK *)rec)->btn_side_right) {
                if (((StgRec *)rec)->state < 5) {
                    ((StgRec *)rec)->f09 = 5;
                    H16(0xA) = 0;
                    Actor_action_flags_reset(rec);
                }
                return;
            }
        } else {
            if (Actor_try_move_forward(rec) != 0) {
                return;
            }
            if (Actor_try_move_left(rec, 0) != 0) {
                return;
            }
            if (Actor_try_move_back(rec, 0) != 0) {
                return;
            }
            if (held_buttons & ((PL_WORK *)rec)->btn_side_right) {
                return;
            }
        }
        break;
    }
    if (((StgRec *)rec)->state < 5) {
        ((StgRec *)rec)->state = 5;
    }
}
#undef H16

/* Before phase 3 of steering, releasing the held steering mask clears
 * the modifier counter and plays sound 0x8F. If a jump cannot start,
 * return the actor to idle. */
void Actor_action_check_steer_release(u8 *actor) {
    u16 held_buttons = ((ActButtons *)actor)->held;

    if (((StgRec *)actor)->state < 3 && (held_buttons & ((PL_WORK *)actor)->btn_modifier) == 0) {
        ((ActReset *)actor)->modifier_hold_frames = 0;
        Sound_queue_command(0x8F, 0, 0);
        if (Actor_try_jump(actor) == 0) {
            ((StgRec *)actor)->f09 = 0;
            *(s16 *)(actor + 0xA) = 0; /* PS1-layout */
        }
    }
}

/* The action chooser of an actor record (PS1-layout): when Actor_weapon_blocks_turn_movement answers 0 and the pad word +0x11C meets one of +0x124, +0x126, +0x12C, +0x12E, +0x138, +0x13A, +0x13C, +0x128, +0x12A it tries the
 * starters in turn (Actor_try_weapon_request, Actor_try_jump, Actor_test_held_weapon_request, then Actor_try_move_left, Actor_try_move_right, Actor_try_move_forward and Actor_try_move_back, or the second group Actor_try_walk_forward, Actor_try_side_step, Actor_try_walk_backward, which is
 * left out when one of the bits 0xC0 of +0x174 or the byte +0x177 is set) and stops at the first that answers nonzero; with none, or when the word meets +0x128 / +0x12A at the end, it keeps the mode;
 * otherwise (and when the first test fails) it sets the mode byte +9 and the halfword +0xA to 0. */
void Actor_action_choose_followup(u8 *rec) {
    u32 held = ((ActButtons *)rec)->held;

    if (Actor_weapon_blocks_turn_movement(rec) == 0 && (held & (((((PL_WORK *)rec)->btn_jump | ((((PL_WORK *)rec)->btn_forward | ((PL_WORK *)rec)->btn_back) | (((PL_WORK *)rec)->btn_side_left | ((PL_WORK *)rec)->btn_side_right))) |
                                             (((PL_WORK *)rec)->btn_normal_attack | ((PL_WORK *)rec)->btn_special_attack)) |
                                            (((PL_WORK *)rec)->btn_turn_left | ((PL_WORK *)rec)->btn_turn_right))) != 0) {
        if (Actor_try_weapon_request(rec, 0) != 0 || Actor_try_jump(rec) != 0) {
            return;
        }
        if (Actor_test_held_weapon_request(rec) == 0) {
            if (Actor_try_move_left(rec, 0) != 0 || Actor_try_move_right(rec, 0) != 0 || Actor_try_move_forward(rec) != 0) {
                return;
            }
            if ((((PL_WORK *)rec)->f174 & 0xC0) != 0) {
                goto pad;
            }
            if (Actor_try_move_back(rec, 0) != 0) {
                return;
            }
        }
        if ((((PL_WORK *)rec)->f174 & 0xC0) == 0 && ((ActStand *)rec)->f177 == 0) {
            if (Actor_try_walk_forward(rec) != 0 || Actor_try_side_step(rec, 0) != 0 || Actor_try_walk_backward(rec, 0) != 0) {
                return;
            }
        }
pad:
        if ((held & (((PL_WORK *)rec)->btn_turn_left | ((PL_WORK *)rec)->btn_turn_right)) != 0) {
            return;
        }
    }
    ((StgRec *)rec)->f09 = 0;
    *(s16 *)(rec + 0xA) = 0; /* PS1-layout: packed phase */
}

/* Entry 5 of Actor_action_first_handlers (linked word 0x8008A00C), its only reference: an action with no first step, so it does nothing. */
void Actor_action_first_nop_5(void) {
}

/* Action 6 in Actor_action_first_handlers. Try weapon and movement requests for the
 * held inputs. If they do not keep the actor moving and the turn mask
 * permits it, reset the action and phase to idle. */
void Actor_action_choose_after_side_step(u8 *actor) {
    /* NEEDED: u16 stays an lhu. Widening to u32 or s32 differs by one instruction. */
    u16 held = *(u16 *)(actor + 0x11C); /* PS1-layout */

    if ((held & ((((PL_WORK *)actor)->btn_jump | ((((PL_WORK *)actor)->btn_forward | ((PL_WORK *)actor)->btn_back) | (((PL_WORK *)actor)->btn_side_left | ((PL_WORK *)actor)->btn_side_right))) |
                 (((PL_WORK *)actor)->btn_normal_attack | ((PL_WORK *)actor)->btn_special_attack) | (((ActButtons *)actor)->f130 | ((ActButtons *)actor)->f132))) != 0 &&
        Actor_try_weapon_request(actor, 0) == 0) {
        u32 opposed_buttons;

        if (Actor_try_jump(actor) != 0 || Actor_try_walk_forward(actor) != 0 || Actor_try_walk_backward(actor, 0) != 0 || Actor_try_move_back(actor, 0) != 0) {
            return;
        }
        opposed_buttons = ((ActButtons *)actor)->f130 | ((ActButtons *)actor)->f132;
        if ((held & opposed_buttons) != opposed_buttons && (held & ((PL_WORK *)actor)->btn_modifier) != 0) {
            return;
        }
    }
    /* PS1-layout: action and phase at +9 and +0xA. */
    ((StgRec *)actor)->f09 = 0;
    *(s16 *)(actor + 0xA) = 0;
}

s32 Actor_try_ledge_step(u8 *rec);
s32 Actor_try_steered_leap(u8 *actor);

/* Jump follow-up for actions 7 and 8 in Actor_action_first_handlers. Try the ledge step first.
 * Phase 1 on the ground may start a sideways leap. Otherwise try weapon
 * request 2 when the facing byte permits it. */
void Actor_action_choose_jump_followup(u8 *actor) {
    if (Actor_try_ledge_step(actor) == 0 && (*(s8 *)(actor + 0x74) != 0 || ((StgRec *)actor)->state != 1 || Actor_try_steered_leap(actor) == 0) && *(s8 *)(actor + 0x112) != 2) { /* PS1-layout */
        Actor_try_weapon_request(actor, 2);
    }
}

/* Entry 9 of Actor_action_first_handlers (linked word 0x8008A01C), its only reference: an action with no first step, so it does nothing. */
void Actor_action_first_nop_9(void) {
}

/* Entry 10 of Actor_action_first_handlers (linked word 0x8008A020), its only reference: an action with no first step, so it does nothing. */
void Actor_action_first_nop_10(void) {
}


/* Action 11 in Actor_action_first_handlers. After collision, try a
 * sideways leap when the actor is in phase 2. */
void Actor_action_try_phase_two_leap(u8 *actor) {
    if (((StgRec *)actor)->state == 2) {
        Actor_try_sideways_leap(actor);
    }
}

/* Entry 12 of Actor_action_first_handlers (linked word 0x8008A028), its only reference: an action with no first step, so it does nothing. */
void Actor_action_first_nop_12(void) {
}

/* During phase 1, compare the actor height with the probed floor less the
 * collision clearance. If it crosses that threshold, enter the fall phase
 * of the jump action and request the falling animation. */
void Actor_check_floor_drop(u8 *actor) {
    s32 actor_height;
    s32 floor_height;

    if (((StgRec *)actor)->state == 1) {
        actor_height = ((StgRec *)actor)->pos.y;
        floor_height = Record_height_probe(actor) - 0x20;
        if (floor_height - *PS1_P(s16, *(u32 *)(actor + 0x78) + 0xA) < actor_height) { /* PS1-layout */
            ((StgRec *)actor)->f09 = 7;
            *(s16 *)(actor + 0xA) = 4; /* PS1-layout */
            ((StgRec *)actor)->f75 = 1;
            ((StgRec *)actor)->f74 = 1;
            ((StgRec *)actor)->vel_x = -0x2A;
            ((StgRec *)actor)->vel_y = 0;
            ((StgRec *)actor)->vel_z = 0;
            Actor_action_set_flag0(actor);
            Actor_anim_request(actor, 0x12, 0, 1);
        }
    }
}

/* Offer a weapon request first. When the aim hold condition ends, clear
 * the action and phase, then reset the camera and actor aim pitch. The
 * button test uses the held input sampled before the weapon request. */
void Actor_action_check_aim_exit(u8 *actor) {
    /* PS1-layout: held input +0x11C, aim mask +0x140, action +9, phase +0xA and aim pitch +0x108. */
    /* NEEDED: u16 held_buttons; widening to u32 or s32 changes one instruction. */
    u16 held_buttons = *(u16 *)(actor + 0x11C);

    Actor_try_weapon_request(actor, 0);
    if (D_800C1B93[0] != 1 && (((PL_WORK *)actor)->btn_aim & held_buttons) == 0) {
        ((StgRec *)actor)->f09 = 0;
        *(s16 *)(actor + 0xA) = 0; /* PS1-layout */
        Camera_reset_aim_view();
        ((ActReset *)actor)->f108 = 0;
    }
}

/* Entry 15 of Actor_action_first_handlers (linked word 0x8008A034), its only reference: an action with no first step, so it does nothing. */
void Actor_action_first_nop_15(void) {
}

/* Entry 16 of Actor_action_first_handlers (linked word 0x8008A038), its only reference: an action with no first step, so it does nothing. */
void Actor_action_first_nop_16(void) {
}

/* Entry 17 of Actor_action_first_handlers (linked word 0x8008A03C), its only reference: an action with no first step, so it does nothing. */
void Actor_action_first_nop_17(void) {
}

/* Entry 18 of Actor_action_first_handlers (linked word 0x8008A040), its only reference: an action with no first step, so it does nothing. */
void Actor_action_first_nop_18(void) {
}

/* Entry 19 of Actor_action_first_handlers (linked word 0x8008A044), its only reference: an action with no first step, so it does nothing. */
void Actor_action_first_nop_19(void) {
}

/* Entry 20 of Actor_action_first_handlers (linked word 0x8008A048), its only reference: an action with no first step, so it does nothing. */
void Actor_action_first_nop_20(void) {
}

/* A check on an actor record: when the held buttons (+0x11C) meet the mask at +0x124 and the mask at +0x134, sets the byte +9 to 1 and clears the
 * halfword at +0xA and returns 1; else returns 0. */
s32 Actor_try_walk_forward(u8 *rec) {
    u16 held = ((ActButtons *)rec)->held;

    if ((held & ((PL_WORK *)rec)->btn_forward) == 0) {
        return 0;
    }
    if ((held & ((PL_WORK *)rec)->btn_modifier) == 0) {
        return 0;
    }
    ((StgRec *)rec)->f09 = 1;
    *(u16 *)(rec + 0xA) = 0;
    return 1;
}

extern u8 D_800C4C48[]; /* extent unknown; incomplete array preserves absolute addressing */

/* An action starter of an actor record (PS1-layout): with use_edge non-zero and D_800C4C48[0] zero the pad word is the edge word +0x11E, else the held word +0x11C;
 * when it meets both +0x126 and +0x134 it sets the mode byte +9 to 1 and the halfword +0xA to 0x100 and answers 1; else 0. */
s32 Actor_try_walk_backward(u8 *rec, s32 use_edge) {
    u16 pad;

    if (D_800C4C48[0] != 0 || use_edge == 0) {
        pad = ((ActButtons *)rec)->held;
    } else {
        pad = ((ActButtons *)rec)->pressed;
    }
    if ((pad & ((PL_WORK *)rec)->btn_back) && (pad & ((PL_WORK *)rec)->btn_modifier)) {
        ((StgRec *)rec)->f09 = 1;
        *(u16 *)(rec + 0xA) = 0x100;
        return 1;
    }
    return 0;
}

/* Start forward movement when its button is held and the modifier is clear.
 * Save the previous movement direction and return 1. */
s32 Actor_try_move_forward(u8 *actor) {
    /* NEEDED: u16 (as s32 or u32: 2 differing lines) */
    u16 held = *(u16 *)(actor + 0x11C); /* PS1-layout */
    u32 previous_direction;

    if ((held & ((PL_WORK *)actor)->btn_forward) && !(held & ((PL_WORK *)actor)->btn_modifier)) {
        previous_direction = ((ActReset *)actor)->move_dir;
        ((StgRec *)actor)->f09 = 2;
        *(u16 *)(actor + 0xA) = 0; /* PS1-layout */
        ((ActReset *)actor)->move_dir = 0;
        actor[0x113] = previous_direction; /* PS1-layout */
        return 1;
    }
    return 0;
}

/* Start a left strafe when the chosen buttons select left alone and the
 * modifier is clear. Save the previous movement direction and return 1. */
s32 Actor_try_move_left(u8 *actor, s32 use_edge) {
    u16 buttons;
    u16 left_mask; /* NEEDED: s32 or u32 changes 7 linked lines. */
    u32 side_mask;
    u32 previous_direction;

    if (D_800C4C48[0] != 0 || use_edge == 0) {
        buttons = ((ActButtons *)actor)->held;
    } else {
        buttons = ((ActButtons *)actor)->pressed;
    }
    left_mask = ((PL_WORK *)actor)->btn_side_left;
    side_mask = left_mask | ((PL_WORK *)actor)->btn_side_right;
    if ((buttons & side_mask) != side_mask && (buttons & left_mask) && !(buttons & ((PL_WORK *)actor)->btn_modifier)) {
        previous_direction = ((ActReset *)actor)->move_dir;
        ((StgRec *)actor)->f09 = 2;
        *(u16 *)(actor + 0xA) = 0; /* PS1-layout */
        ((ActReset *)actor)->move_dir = 1;
        actor[0x113] = previous_direction; /* PS1-layout */
        return 1;
    }
    return 0;
}

/* Start a right strafe when the chosen buttons select right alone and the
 * modifier is clear. Save the previous movement direction and return 1. */
s32 Actor_try_move_right(u8 *actor, s32 use_edge) {
    u16 buttons;
    u16 right_mask; /* NEEDED: s32 or u32 changes 1 linked line. */
    u16 side_mask; /* NEEDED: s32 or u32 changes 1 linked line. */
    u32 previous_direction;

    if (D_800C4C48[0] != 0 || use_edge == 0) {
        buttons = ((ActButtons *)actor)->held;
    } else {
        buttons = ((ActButtons *)actor)->pressed;
    }
    side_mask = ((PL_WORK *)actor)->btn_side_left;
    right_mask = ((PL_WORK *)actor)->btn_side_right;
    side_mask = side_mask | right_mask;
    if ((buttons & side_mask) != side_mask && (buttons & right_mask) && !(buttons & ((PL_WORK *)actor)->btn_modifier)) {
        previous_direction = ((ActReset *)actor)->move_dir;
        ((StgRec *)actor)->f09 = 2;
        *(u16 *)(actor + 0xA) = 0; /* PS1-layout */
        ((ActReset *)actor)->move_dir = 3;
        actor[0x113] = previous_direction; /* PS1-layout */
        return 1;
    }
    return 0;
}

/* Start backward movement when the chosen buttons include its mask and
 * the modifier is clear. Save the previous movement direction and return 1. */
s32 Actor_try_move_back(u8 *actor, s32 use_edge) {
    u16 buttons; /* NEEDED: s32 or u32 changes 2 linked lines. */
    u32 previous_direction;

    if (D_800C4C48[0] != 0 || use_edge == 0) {
        buttons = ((ActButtons *)actor)->held;
    } else {
        buttons = ((ActButtons *)actor)->pressed;
    }
    if ((buttons & ((PL_WORK *)actor)->btn_back) && !(buttons & ((PL_WORK *)actor)->btn_modifier)) {
        previous_direction = ((ActReset *)actor)->move_dir;
        ((StgRec *)actor)->f09 = 2;
        *(u16 *)(actor + 0xA) = 0; /* PS1-layout */
        ((ActReset *)actor)->move_dir = 2;
        actor[0x113] = previous_direction; /* PS1-layout */
        return 1;
    }
    return 0;
}

/* Counts held modifier frames while steering is enabled. Starts action 3
 * on the ninth frame or later when the inhibit byte is clear.
 * Returns 1 when the action starts. */
s32 Actor_try_steer_forward(u8 *rec) {
    ActReset *steer = (ActReset *)rec;
    u8 held_frames; /* Hold count wraps in the byte before the threshold test. */

    if ((((ActButtons *)rec)->held & ((PL_WORK *)rec)->btn_modifier) && (((PL_WORK *)rec)->f16B & 2)) {
        held_frames = steer->modifier_hold_frames + 1;
        steer->modifier_hold_frames = held_frames;
        if (held_frames >= 9 && steer->f44B == 0) {
            ((StgRec *)rec)->f09 = 3;
            *(s16 *)(rec + 0xA) = 0; /* PS1-layout: packed phase */
            return 1;
        }
        return 0;
    }
    steer->modifier_hold_frames = 0;
    return 0;
}

/* Enter action 4 and clear its phase when either turn mask is held. */
s32 Actor_try_turn(u8 *actor) {
    if (((ActButtons *)actor)->held & (((PL_WORK *)actor)->btn_turn_left | ((PL_WORK *)actor)->btn_turn_right)) {
        ((StgRec *)actor)->f09 = 4;
        *(s16 *)(actor + 0xA) = 0; /* PS1-layout */
        return 1;
    }
    return 0;
}

/* Enter action 6 when the modifier and a side direction are present.
 * Use the edge mask if requested and the held-input override is clear. */
s32 Actor_try_side_step(u8 *actor, s32 use_edge) {
    u16 buttons;

    if (D_800C4C48[0] != 0 || use_edge == 0) {
        buttons = ((ActButtons *)actor)->held;
    } else {
        buttons = ((ActButtons *)actor)->pressed;
    }
    if ((buttons & ((PL_WORK *)actor)->btn_modifier) == 0) {
        return 0;
    }
    if ((buttons & (((ActButtons *)actor)->f130 | ((ActButtons *)actor)->f132)) == 0) {
        return 0;
    }
    ((StgRec *)actor)->f09 = 6;
    *(u16 *)(actor + 0xA) = 0; /* PS1-layout */
    return 1;
}

/* The jump button edge starts action 7 and resets its phase. The caller
 * stops looking for other actions when this returns 1. */
s32 Actor_try_jump(u8 *actor) {
    if (((ActButtons *)actor)->pressed & ((PL_WORK *)actor)->btn_jump) {
        ((StgRec *)actor)->f09 = 7;
        *(s16 *) (actor + 0xA) = 0; /* PS1-layout */
        return 1;
    }
    return 0;
}

/* The jump button edge starts action 8, whose last phases handle landing
 * recovery. Returns 1 if this selected the action. */
s32 Actor_try_jump_with_recovery(u8 *actor) {
    /* PS1-layout: pressed buttons +0x11E, jump mask +0x138, action +9 and phase +0xA. */
    if (((ActButtons *)actor)->pressed & ((PL_WORK *)actor)->btn_jump) {
        ((StgRec *)actor)->f09 = 8;
        *(u16 *)(actor + 0xA) = 0; /* PS1-layout */
        return 1;
    }
    return 0;
}

/* Select the left or right sideways leap when the masked steering input
 * equals the left or right direction mask. Return 1 when the action starts. */
s32 Actor_try_steered_leap(u8 *actor) {
    u32 left = ((PL_WORK *)actor)->btn_turn_left;
    u32 right = ((PL_WORK *)actor)->btn_turn_right;
    u32 steer_buttons = ((ActButtons *)actor)->held & (left | right);

    if (steer_buttons == left) {
        ((StgRec *)actor)->f09 = 9;
        *(s16 *)(actor + 0xA) = 0; /* PS1-layout */
        return 1;
    }
    if (steer_buttons == right) {
        ((StgRec *)actor)->f09 = 9;
        *(s16 *)(actor + 0xA) = 0x100; /* PS1-layout */
        return 1;
    }
    return 0;
}

/* Start a sideways leap on the input edge. The held direction selects
 * the side. When both sides or neither are held, choose randomly.
 * Clear the two movement counters for the new action. */
s32 Actor_try_sideways_leap(u8 *actor) {
    u32 held = ((ActButtons *)actor)->held;

    if (((ActButtons *)actor)->pressed & ((PL_WORK *)actor)->btn_jump) {
        u32 right = held & (((PL_WORK *)actor)->btn_turn_right | ((PL_WORK *)actor)->btn_side_right);
        u32 left = held & (((PL_WORK *)actor)->btn_turn_left | ((PL_WORK *)actor)->btn_side_left);

        if ((right == 0) != (left == 0)) {
            if (left != 0) {
                ((StgRec *)actor)->f09 = 9;
                *(s16 *)(actor + 0xA) = 0; /* PS1-layout */
            } else {
                ((StgRec *)actor)->f09 = 9;
                *(s16 *)(actor + 0xA) = 0x100; /* PS1-layout */
            }
        } else if (rand() & 1) {
            ((StgRec *)actor)->f09 = 9;
            *(s16 *)(actor + 0xA) = 0; /* PS1-layout */
        } else {
            ((StgRec *)actor)->f09 = 9;
            *(s16 *)(actor + 0xA) = 0x100; /* PS1-layout */
        }
        ((PL_WORK *)actor)->f168 = 0;
        ((PL_WORK *)actor)->f169 = 0;
        return 1;
    }
    return 0;
}

s32 Map_wall_probe_actor(u8 *rec);
s32 Map_probe_floor(u8 *pos, s32 *vec, s32 dy, u32 cls);

/* A sideways step of the actor rec up onto a ledge (Actor_action_first_handlers entries 7 and 8 try it first). It needs the mode byte +0x74 set,
 * +0x46 above 0, the floor under the actor (Record_height_probe, less 0x30 and the halfword +0xA of the block at +0x78) not above its height +0x16, a wall
 * within 0x40 of the scratchpad probe point on the axis the heading names
 * (Map_wall_probe_actor), and two probe points 0x98 above the actor on that wall whose floors (Map_probe_floor) agree and lie 0x68..0x98 above it. Then x / z
 * step to the wall, the height becomes floor + 0x98, the heading snaps to the axis, the mode byte +9 becomes 0xD; returns 1. Else 0, the record unchanged.
 * The first floor has a temporary of its own, the +-1 sits inside the wall sum and |wall_dist| is not written back: each as the asm has it. */
s32 Actor_try_ledge_step(u8 *rec) {
    SVECTOR probe_a;
    SVECTOR probe_b;
    SVECTOR step;
    s32 height;
    s32 dir;
    s32 turn;
    s32 wall_dist;
    s32 floor_a;
    s32 floor_b;
    s32 floor_here;

    probe_b = *(SVECTOR *)(rec + 0x14); /* PS1-layout: the position (x, y, z, pad halfwords) at actor +0x14 */
    probe_a = probe_b;
    if (*(s8 *)(rec + 0x74) == 0) { /* PS1-layout: signed ground flag */
        return 0;
    }
    if (((StgRec *)rec)->vel_y <= 0) {
        return 0;
    }
    height = ((StgRec *)rec)->pos.y;
    floor_here = Record_height_probe(rec) - 0x30;
    if (floor_here - *PS1_P(s16, *(u32 *)(rec + 0x78) + 0xA) < height) { /* PS1-layout */
        return 0;
    }
    wall_dist = Map_wall_probe_actor(rec);
    dir = (((StgRec *)rec)->f56 - ((ActReset *)rec)->move_angle + 0x200) >> 10;
    turn = dir & 3;
    if (dir & 1) {
        probe_a.vz += *PS1_P(u16, *(u32 *)(rec + 0x78) + 4); /* PS1-layout */
        wall_dist -= *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC0));
        probe_b.vz += *PS1_P(u16, *(u32 *)(rec + 0x78) + 6); /* PS1-layout */
        step.vx = wall_dist;
        step.vz = 0;
        if (dir & 2) {
            probe_a.vx = probe_b.vx = probe_b.vx + (*PS1_P(u16, *(u32 *)(rec + 0x78) + 2) + wall_dist + 1); /* PS1-layout */
        } else {
            probe_a.vx = probe_b.vx = probe_b.vx + (*PS1_P(u16, *(u32 *)(rec + 0x78) + 0) + wall_dist - 1); /* PS1-layout */
        }
    } else {
        probe_a.vx += *PS1_P(u16, *(u32 *)(rec + 0x78) + 0); /* PS1-layout */
        wall_dist -= *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC4));
        probe_b.vx += *PS1_P(u16, *(u32 *)(rec + 0x78) + 2); /* PS1-layout */
        step.vx = 0;
        step.vz = wall_dist;
        if (dir & 2) {
            probe_a.vz = probe_b.vz = probe_b.vz + (*PS1_P(u16, *(u32 *)(rec + 0x78) + 6) + wall_dist + 1); /* PS1-layout */
        } else {
            probe_a.vz = probe_b.vz = probe_b.vz + (*PS1_P(u16, *(u32 *)(rec + 0x78) + 4) + wall_dist - 1); /* PS1-layout */
        }
    }
    if ((wall_dist < 0 ? -wall_dist : wall_dist) >= 0x41) {
        return 0;
    }
    probe_a.vy -= 0x98;
    probe_b.vy -= 0x98;
    floor_a = Map_probe_floor((u8 *)&probe_a, 0, 0, ((StgRec *)rec)->f01);
    floor_b = Map_probe_floor((u8 *)&probe_b, 0, 0, ((StgRec *)rec)->f01);
    if (floor_a != floor_b) {
        return 0;
    }
    if (!(floor_a < ((StgRec *)rec)->pos.y - 0x68)) {
        return 0;
    }
    if (!(((StgRec *)rec)->pos.y - 0x98 < floor_a)) {
        return 0;
    }
    *(s16 *)(rec + 0x14) += step.vx; /* PS1-layout */
    *(s16 *)(rec + 0x18) += step.vz; /* PS1-layout */
    ((StgRec *)rec)->pos.y = floor_a + 0x98;
    *(s32 *)(rec + 0x20) = (s32)((u32)(floor_a + 0x98) * 0x10000u); /* PS1-layout: fixed-point actor Y */
    ((StgRec *)rec)->f56 = (u32)turn << 10;
    ((ActReset *)rec)->move_angle = 0;
    ((ActReset *)rec)->move_dir = 0;
    Camera_replace_queued_command(PS1_A(Camera_ledge_command));
    ((StgRec *)rec)->f09 = 0xD;
    *(s16 *)(rec + 0xA) = (u32)turn << 8; /* PS1-layout: actor mode angle */
    return 1;
}


/* Enter action 0xE with its phase cleared when the aim button is held
 * or the aim mode byte is 1. Return 1 when aim starts. */
s32 Actor_try_enter_aim(u8 *actor) {
    u16 held_buttons = *(u16 *)(actor + 0x11C); /* PS1-layout */

    if (D_800C1B93[0] == 1 || (held_buttons & *(u16 *)(actor + 0x140)) != 0) { /* PS1-layout */
        actor[9] = 0xE; /* PS1-layout */
        *(s16 *)(actor + 0xA) = 0; /* PS1-layout */
        return 1;
    }
    return 0;
}

/* Enter the snap-turn action when the +0x13E input mask is held.
 * The snap-turn handler uses the direction already selected by the actor. */
s32 Actor_try_snap_turn(u8 *actor) {
    if ((*(u16 *)(actor + 0x11C) & *(u16 *)(actor + 0x13E)) != 0) { /* PS1-layout: the pad words +0x11C and +0x13E */
        actor[9] = 5; /* PS1-layout: the mode byte */
        *(s16 *)(actor + 0xA) = 0; /* PS1-layout: the step halfword */
        return 1;
    }
    return 0;
}

/* One 12-byte row of the table Weapon_attack_rows, indexed by the signed bytes +0x170 / +0x171 of an actor record; only the first byte is read here
 * (Weapon_attack_start_frames / Weapon_idle_start_allowed / Weapon_turn_allowed below reach bytes of the same rows). */
typedef struct {
    u8 b0;
    u8 pad[11];
} ActRow12;
PS1_LAYOUT(ActRow12, 12);
extern ActRow12 Weapon_attack_rows[];
s32 Actor_test_pool_room(void);
s32 Weapon_dispatch_attack_request(u8 *rec, s32 selector, s16 request, s32 weapon_kind);
void Weapon_apply_attack_selection(u8 *actor, s16 selector);

/* Matching; the native test src/pc/functest/Actor_try_weapon_request.c (pc_functest, over the real Weapon_dispatch_attack_request / Weapon_apply_attack_selection / Actor_test_pool_room chain) pins it too.
 * Two forms make it match: the table is an array of 12-byte rows (an unsized byte table indexed * 12 leaves an unused stack slot), and the
 * request is narrowed once to an s16 local (the asm's a1 -> a2 -> s2 copies).
 * Of an actor record (PS1-layout): the signed bytes +0x170 / +0x171 pick rows of Weapon_attack_rows (kind_a, kind_b their first bytes),
 * held = the halfword +0x11C (the bit set Actor_test_held_weapon_request also tests against +0x13A / +0x13C), req the request narrowed to a halfword. While the byte +0x174 has neither bit 6 nor 7: with the signed byte +0x177 = 1 and (halfword +0x13A & held, or the low two bits of +0x176 = 2)
 * and bits 0 and 2 of +0x175 set, Weapon_dispatch_attack_request(rec, 0, request, kind_b) answering nonzero accepts; with +0x177 = 2 and (+0x13C & held, or +0x176 & 3 = 1) and +0x175 & 3 = 3 and Actor_test_pool_room()
 * nonzero, Weapon_dispatch_attack_request(rec, 2, request, kind_a) nonzero accepts. An accept sets the halfword +0x178 to 1, the bytes +0x177 and +0x176 to 0 and answers 1. Else: (+0x13A & held or +0x176 & 3 = 2)
 * with the halfword at rec + (+0x171) * 8 + 0x4FA above 0 and +0x175 & 5 = 5 clears +0x176 and answers Weapon_dispatch_attack_request(rec, 4, request, kind_b); (+0x13C & held or +0x176 & 3 = 1) with the halfword
 * at rec + (+0x170) * 8 + 0x4FA above 0, +0x175 & 3 = 3 and Actor_test_pool_room() nonzero clears +0x176 and answers Weapon_dispatch_attack_request(rec, 6, request, kind_a). Otherwise clears +0x176 and answers 0. */
s32 Actor_try_weapon_request(u8 *rec, s32 request) {
    /* PS1-layout: the record's raw byte offsets */
    s32 kind_a = Weapon_attack_rows[*(s8 *)(rec + 0x170)].b0;
    s32 kind_b = Weapon_attack_rows[*(s8 *)(rec + 0x171)].b0;
    u32 held = *(u16 *)(rec + 0x11C);
    s16 req = request; /* NEEDED: s16 (as s32: 13 differing lines, 660 B) */

    if ((*(s8 *)(rec + 0x174) & 0xC0) == 0) {
        if ((*(s8 *)(rec + 0x177) == 1 && ((*(u16 *)(rec + 0x13A) & held) != 0 || (rec[0x176] & 3) == 2) && (rec[0x175] & 5) == 5 && /* PS1-layout */
             Weapon_dispatch_attack_request(rec, 0, req, kind_b) != 0) ||
            (*(s8 *)(rec + 0x177) == 2 && ((*(u16 *)(rec + 0x13C) & held) != 0 || (rec[0x176] & 3) == 1) && (rec[0x175] & 3) == 3 && Actor_test_pool_room() != 0 && /* PS1-layout */
             Weapon_dispatch_attack_request(rec, 2, req, kind_a) != 0)) {
            *(s16 *)(rec + 0x178) = 1;
            rec[0x177] = 0;
            rec[0x176] = 0;
            return 1;
        }
        if ((*(u16 *)(rec + 0x13A) & held) != 0 || (rec[0x176] & 3) == 2) { /* PS1-layout */
            if (*(s16 *)(rec + (s32)((u32)*(s8 *)(rec + 0x171) << 3) + 0x4FA) > 0 && (rec[0x175] & 5) == 5) { /* PS1-layout */
                rec[0x176] = 0;
                return Weapon_dispatch_attack_request(rec, 4, req, kind_b);
            }
        }
        if ((*(u16 *)(rec + 0x13C) & held) != 0 || (rec[0x176] & 3) == 1) { /* PS1-layout */
            if (*(s16 *)(rec + (s32)((u32)*(s8 *)(rec + 0x170) << 3) + 0x4FA) > 0 && (rec[0x175] & 3) == 3 && Actor_test_pool_room() != 0) { /* PS1-layout */
                rec[0x176] = 0;
                return Weapon_dispatch_attack_request(rec, 6, req, kind_a);
            }
        }
    }
    rec[0x176] = 0;
    return 0;
}

/* Applies the weapon state request from Actor_try_weapon_request. Request 0
 * advances the selector. Requests 1 and 2 require a nonzero low halfword
 * of the weapon kind. A refused request 1 also clears the action and phase.
 * Other request values return success. The native fixture covers these paths. */
s32 Weapon_dispatch_attack_request(u8 *rec, s32 selector, s16 request, s32 weapon_kind) {
    switch (request) {
    case 0:
        Weapon_apply_attack_selection(rec, selector + 1);
        return 1;
    case 1:
        if (((u32)weapon_kind << 16) == 0) {
            /* PS1-layout: action at +9 and phase at +0xA. */
            rec[9] = 0;
            *(s16 *)(rec + 0xA) = 0;
            return 0;
        }
        Weapon_apply_attack_selection(rec, selector);
        return 1;
    case 2:
        if (((u32)weapon_kind << 16) == 0) {
            return 0;
        }
        Weapon_apply_attack_selection(rec, selector);
        return 1;
    default:
        return 1;
    }
}


/* Weapon requests use selectors 0–3 to store the attack state alone.
 * Selectors 4–7 also pick the normal or special attack animation.
 * The shared tail clears the attack counters and may restart the selected animation.
 * src/pc/functest/Weapon_apply_attack_selection.c exercises all selector paths. */
void Weapon_apply_attack_selection(u8 *actor, s16 selector) {
    switch (selector) {
        /* PS1-layout: selectors set attack state +0x174 and can set animation choice +0x104. */
    case 0:
        *(s8 *)(actor + 0x174) = 0x86;
        return;
    case 1:
        *(s8 *)(actor + 0x174) = 0x82;
        return;
    case 2:
        actor[0x174] = 0x45;
        return;
    case 3:
        actor[0x174] = 0x41;
        return;
    case 4:
        *(s8 *)(actor + 0x174) = 0x86;
        actor[0x104] = Weapon_select_normal_attack_animation(actor);
        break;
    case 5:
        *(s8 *)(actor + 0x174) = 0x82;
        actor[0x104] = Weapon_select_normal_attack_animation(actor);
        break;
    case 6:
        actor[0x174] = 0x45;
        actor[0x104] = Weapon_select_special_attack_animation(actor);
        break;
    case 7:
        actor[0x174] = 0x41;
        actor[0x104] = Weapon_select_special_attack_animation(actor);
        break;
    default:
        break;
    }
    /* PS1-layout: clears +0x178, +0x105 and +0x100. Checks +0x174 and animation bytes +0xAC/+0xAD. */
    *(s16 *)(actor + 0x178) = 0;
    actor[0x105] = 0;
    actor[0x100] = 0;
    if (!(actor[0x174] & 4) && actor[0xAC] == actor[0xAD]) {
        Actor_anim_request(actor, actor[0x104], 0, 1); /* PS1-layout */
    }
}

extern u8 Weapon_attack_start_frames[], Weapon_idle_start_allowed[]; /* weapon table row bytes +0 and +5; Weapon_attack_rows reaches byte +4 */

/* Idle action checks this before it can start certain moves. Returns 1 when no
 * weapon entry is active, or when the active entry's animation frame at +0x100
 * exceeds its first frame threshold. With both selector bits set it returns 0. */
s32 Actor_test_weapon_start_frame(u8 *rec) {
    /* PS1-layout: active weapon bits at +0x174, frame at +0x100, and entry indices at +0x170 and +0x171. */
    s32 active_weapon = *(s8 *)(rec + 0x174) & 0xC0;

    if (active_weapon == 0 || (active_weapon == 0x40 && rec[0x100] > Weapon_attack_start_frames[*(s8 *)(rec + 0x170) * 12]) || /* PS1-layout */
        (active_weapon == 0x80 && rec[0x100] > Weapon_attack_start_frames[*(s8 *)(rec + 0x171) * 12])) { /* PS1-layout */
        return 1;
    }
    return 0;
}

/* Test the held pad bits against each weapon slot's request mask.
 * A slot counts when its mask intersects the held bits and byte zero
 * of its weapon row is clear. The action chooser uses this to gate
 * the movement starters. */
s32 Actor_test_held_weapon_request(u8 *actor) {
    /* NEEDED: u16 (as s32 or u32 the two tests reorder: 2 differing lines) */
    u16 held = *(u16 *)(actor + 0x11C); /* PS1-layout */

    if (((held & *(u16 *)(actor + 0x13C)) && Weapon_attack_rows[*(s8 *)(actor + 0x170)].b0 == 0) || /* PS1-layout */
        ((held & *(u16 *)(actor + 0x13A)) && Weapon_attack_rows[*(s8 *)(actor + 0x171)].b0 == 0)) { /* PS1-layout */
        return 1;
    }
    return 0;
}

/* The idle chooser skips its weapon and movement starter block when
 * the active weapon's row has zero at byte +5. */
s32 Actor_weapon_blocks_idle_starters(u8 *actor) {
    s32 active_weapon = *(s8 *)(actor + 0x174) & 0xC0; /* PS1-layout */

    if ((active_weapon == 0x40 && Weapon_idle_start_allowed[*(s8 *)(actor + 0x170) * 12] == 0) || (active_weapon == 0x80 && Weapon_idle_start_allowed[*(s8 *)(actor + 0x171) * 12] == 0)) { /* PS1-layout */
        return 1;
    }
    return 0;
}

extern u8 Weapon_turn_allowed[]; /* the same 12-byte rows as Weapon_attack_start_frames, byte +6 */

/* A zero at byte +6 of the active weapon row suppresses turn and movement paths.
 * The no-target aiming path also checks this byte before continuing a turn. */
s32 Actor_weapon_blocks_turn_movement(u8 *actor) {
    s32 active_weapon = *(s8 *)(actor + 0x174) & 0xC0; /* PS1-layout */

    if ((active_weapon == 0x40 && Weapon_turn_allowed[*(s8 *)(actor + 0x170) * 12] == 0) || (active_weapon == 0x80 && Weapon_turn_allowed[*(s8 *)(actor + 0x171) * 12] == 0)) { /* PS1-layout */
        return 1;
    }
    return 0;
}

extern u8 D_8009F108[], Pool_class40_records[], Pool_class60_records[], Pool_classE0_records[]; /* actor pools: 16 x 0x3C0, 4 x 0x5A4, 32 x 0x10C, 32 x 0x50 (PS1-layout) */
u32 Camera_is_blending(void);

/* The head every pool record shares (PS1-layout): the live bits (+0, mask 3 = in use), the kind byte (+2), the owner word (+0x10), two positions (+0x14,
 * +0x1C, +0x38 as halfword triples) and the angle triple (+0x54). */
typedef struct {
    u8 flag, pad1, kind, pad3;
    u8 pad4[0xC];
    u32 owner;
    u16 pos[3];
    u8 pad1A[2];
    u16 pos_a[3];
    u8 pad22[0x38 - 0x22];
    u16 pos_b[3];
    u8 pad3E[0x54 - 0x3E];
    SVECTOR ang; /* +0x54. RotMatrixYXZ reads only the three angle halfwords. */
} PoolHead;
PS1_LAYOUT(PoolHead, 0x5C);

/* Fourth actor pool: 32 slots of 0x50 bytes; this pool uses the two stored positions. */
typedef struct {
    u8 flag, pad01, kind, pad03;
    u8 pad04[0xC];
    u32 owner;
    u16 pos[3];
    u8 pad1A[2];
    u16 pos_a[3];
    u8 pad22[0x38 - 0x22];
    u16 pos_b[3];
    u8 pad3E[0x50 - 0x3E];
} SeekPoolSlot50;
PS1_LAYOUT(SeekPoolSlot50, 0x50);

/* Selects the nearest live, reachable actor from four pools when targeting is allowed.
 * Stores its distance and PS1 address and returns 1 if it is within 0xD0;
 * otherwise clears the target address. The pool identities are not established.
 * Equivalence fixture retained: src/pc/functest/Actor_seek_target.c. */
s32 Actor_seek_target(u8 *actor_bytes) {
    SeekRec *actor = (SeekRec *)actor_bytes;
    u16 probe_pos[3];
    SVECTOR zero_angles;
    u32 best_distance;
    u32 target_address;
    u32 distance;
    PoolHead *candidate;
    SeekPoolSlot50 *candidate_slot;
    s32 i;
    u16 held_buttons; /* NEEDED: widening to u32 or s32 changes 2 lines; both stay 788 B. */
    u32 slot_flags;

    target_address = 0;
    if (Camera_is_blending() != 0 || (actor->b174 & 0xC0) != 0 || actor->b177 != 0) {
        return 0;
    }
    held_buttons = actor->held;
    /* RotMatrixYXZ reads vx, vy and vz on both targets. */
    zero_angles.vz = 0;
    zero_angles.vy = 0;
    zero_angles.vx = 0;
    best_distance = 0x7FFF;
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x100)) = rsin(actor->yaw);
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x102)) = rcos(actor->yaw);
    if ((held_buttons & actor->mask) != 0 && actor->mode == 0) {
        candidate = (PoolHead *)D_8009F108;
        for (i = 0; i < 0x10; i++, candidate = (PoolHead *)((u8 *)candidate + 0x3C0)) {
            if ((candidate->flag & 3) == 3 && candidate->owner != 0) {
                distance = Actor_probe_reach_box(actor, candidate->pos, &candidate->ang, candidate->owner);
                if (distance != 0 && distance < best_distance) {
                    best_distance = distance;
                    target_address = PS1_A(candidate);
                }
            }
        }
        candidate = (PoolHead *)Pool_class40_records;
        for (i = 0; i < 4; i++, candidate = (PoolHead *)((u8 *)candidate + 0x5A4)) {
            if ((candidate->flag & 3) == 3 && candidate->owner != 0) {
                distance = Actor_probe_reach_box(actor, candidate->pos, &candidate->ang, candidate->owner);
                if (distance != 0 && distance < best_distance) {
                    best_distance = distance;
                    target_address = PS1_A(candidate);
                }
            }
        }
        candidate = (PoolHead *)Pool_class60_records;
        for (i = 0; i < 0x20; i++, candidate = (PoolHead *)((u8 *)candidate + 0x10C)) {
            if ((candidate->flag & 3) == 3 && candidate->kind < 0x80 && candidate->owner != 0) {
                distance = Actor_probe_reach_box(actor, candidate->pos, &candidate->ang, candidate->owner);
                if (distance != 0 && distance < best_distance) {
                    best_distance = distance;
                    target_address = PS1_A(candidate);
                }
            }
        }
        candidate_slot = (SeekPoolSlot50 *)Pool_classE0_records;
        for (i = 0; i < 0x20; i++, candidate_slot++) {
            slot_flags = candidate_slot->flag;
            if ((slot_flags & 3) == 3 && candidate_slot->owner != 0) {
                if (slot_flags & 4) {
                    probe_pos[0] = candidate_slot->pos_b[0];
                    probe_pos[1] = candidate_slot->pos_b[1];
                    probe_pos[2] = candidate_slot->pos_b[2];
                } else {
                    probe_pos[0] = candidate_slot->pos_a[0];
                    probe_pos[1] = candidate_slot->pos_a[1];
                    probe_pos[2] = candidate_slot->pos_a[2];
                }
                distance = Actor_probe_reach_box(actor, probe_pos, &zero_angles, candidate_slot->owner);
                if (distance != 0 && distance < best_distance) {
                    best_distance = distance;
                    target_address = PS1_A(candidate_slot);
                }
            }
        }
        if (best_distance < 0xD0) {
            actor->dist = best_distance;
            actor->target = target_address;
            return 1;
        }
    }
    actor->target = 0;
    return 0;
}

void Math_rotate_point_about_pivot(MATRIX *m, VECTOR *a, VECTOR *b);
s32 Math_horizontal_distance(s16 *a, s16 *b);

/* The extent box of a pool record's owner (PS1-layout): the bounds along x (+0, +2), along z (+4, +6) and along y (+8, +0xA). */
typedef struct {
    s16 x0, x1, z0, z1, y0, y1;
} ReachBox;
PS1_LAYOUT(ReachBox, 0xC);

/* Actor_seek_target calls this for a pool object. Rotate its reach-box center about object_pos and test it against
 * three widening probes along the actor's facing using the scratchpad sine and cosine at +0x100 and +0x102.
 * Return the horizontal distance to the first hit, or zero if all three miss.
 * Equivalence fixture: src/pc/functest/Actor_probe_reach_box.c. */
u32 Actor_probe_reach_box(SeekRec *actor, u16 *object_pos, SVECTOR *rotation, u32 box_addr) {
    ReachBox *box = PS1_P(ReachBox, box_addr);
    SVECTOR probe;
    s16 rotated_pos[3];
    VECTOR rotated_center;
    VECTOR object_origin;
    MATRIX matrix;
    s32 mid_x, mid_z;
    s32 min_x, max_x, min_z, max_z;
    s32 step, probe_distance, margin;
    s32 center_x, center_y, center_z;
    s16 axis; /* Reuse axis after each coordinate has passed its bounds. */
    s16 probe_y, probe_z, probe_x;

    /* Convert to 16.16 before adding the box midpoint with word wrap. */
    object_origin.vx = (s16)object_pos[0] * 65536;
    rotated_center.vx = (u32)object_origin.vx + (u32)((box->x0 + box->x1) * 32768);
    object_origin.vz = (s16)object_pos[2] * 65536;
    rotated_center.vz = (u32)object_origin.vz + (u32)((box->z0 + box->z1) * 32768);
    object_origin.vy = (s16)object_pos[1] * 65536;
    rotated_center.vy = object_origin.vy;
    mid_x = (box->x0 + box->x1) / 2;
    min_x = box->x0 - mid_x;
    max_x = box->x1 - mid_x;
    /* NEEDED: caching z0 changes 19 lines and caching z1 changes 16, each shrinking 604 B to 600 B. */
    mid_z = (box->z0 + box->z1) / 2;
    min_z = box->z0 - mid_z;
    max_z = box->z1 - mid_z;
    RotMatrixYXZ(rotation, &matrix);
    Math_rotate_point_about_pivot(&matrix, &rotated_center, &object_origin);
    step = 0;
    margin = 0xC;
    probe_distance = 0x50;
    for (; step < 3; step++) {
        probe.vx = actor->pos[0] - (*(s16 *)MEMMAP_PTR(SCRATCHPAD(0x100)) * probe_distance) / 4096;
        probe.vz = actor->pos[2] - (*(s16 *)MEMMAP_PTR(SCRATCHPAD(0x102)) * probe_distance) / 4096;
        probe.vy = actor->pos[1];
        center_x = rotated_center.vx >> 16;
        center_y = rotated_center.vy >> 16;
        center_z = rotated_center.vz >> 16;
        rotated_pos[0] = center_x;
        rotated_pos[1] = center_y;
        rotated_pos[2] = center_z;
        probe_y = probe.vy;
        probe_z = probe.vz;
        probe_x = probe.vx;
        if (((axis = center_x) >= probe_x - margin - max_x) && probe_x + margin - min_x >= axis &&
            ((axis = center_z) >= probe_z - margin - max_z) && probe_z + margin - min_z >= axis &&
            ((axis = center_y) >= probe_y - box->y1)) {
            if (probe_y - box->y0 >= axis) {
                return Math_horizontal_distance(actor->pos, rotated_pos);
            }
        }
        margin += 0xC;
        probe_distance += 0x30;
    }
    return 0;
}

/* MATCHING (m7-swfix20; was FUNCTIONAL, 26 differing lines): the asm's forms, each measured in place: the amount re-tested through the
 * flags word (`flags & 0xFFFFFF`, not `dmg`, keeps the original's second test of it), `quad` an s8 and `life` an s16 (narrow locals take the
 * frame's 16 bytes the old `s32 pad[4]` stood for), the life re-read after its store, the heading as s16 (`+= jitter - 0x80`). Equivalence
 * test src/pc/functest/Player_hit_react.c (kept). */
extern u8 D_800C4C48[]; /* extent unknown; incomplete array preserves absolute addressing */
s32 Hud_test_inhibit_after_cooldown(void);
void Hud_hold_life_gauge_open(void);
s32 Bearing_between_svec(SVECTOR *a, SVECTOR *b);
void Actor_hit_reaction_start(u8 *rec, u32 flags);

/* The player's reaction to a hit, run by its per-frame step Actor_action_step when the bytes +0x449 and +0x110 are both 0. The record's word +0x188
 * holds the hit: its low 24 bits the damage, bit 24 a hit that counts with no damage (and runs Hud_check_or_open_life_gauge with it), bit 30 a call of
 * Hud_hold_life_gauge_open. Nothing happens while the first byte of Scene_work (D_800C4C48) is set. Without a hit, the counter +0x73 drops by 4 (to no
 * less than 0) unless the action (+9) is 0xB or 0xC. With one, the damage loses (damage * s8 +0x16C) / 4 but stays at least 1. The byte +0x71
 * (0 = not set yet) gets the quadrant, 1..4, of the hit's direction (the position block at +0x190 against the position +0x14 by Bearing_between_svec,
 * or ratan2 of the vector itself) relative to the heading +0x56 plus +0x116; quadrants 2 and 4 step the 2-bit byte +0x112 and +0x116 by a quarter
 * turn either way. When Hud_check_or_open_life_gauge or Hud_test_inhibit_after_cooldown report the hit, the life +0x6E drops by the damage (reaching 0 from above runs
 * Hud_hold_life_gauge_open) and the counter +0x73 rises by it: past (s8 +0x16A + 1) * 16 the action becomes 0xC (phase 1), else Actor_hit_reaction_start picks the
 * reaction; otherwise Actor_hit_reaction_start runs after Hud_check_or_open_life_gauge (life left) or Hud_hold_life_gauge_open. Last the heading moves by -0x80 or +0x80 at random
 * and byte +0xB is set when the quadrant is 1. */
void Player_hit_react(u8 *rec) {
    u32 flags;
    s32 dmg;
    s8 quad; /* codegen: s8 (as s32: 14 differing lines; the asm tests the byte and keeps a copy for the 0x7F test) */
    s32 ang;
    u8 *src;
    u8 count; /* codegen: u8 (as u32 or s32: 11 differing lines, 764 vs 760 B) */
    s32 jitter;
    s16 life; /* codegen: s16 (as s32: 13 differing lines); the narrow locals also give the frame its 16 bytes of locals */

    if (D_800C4C48[0] != 0) {
        return;
    }
    flags = *(u32 *)(rec + 0x188);
    dmg = flags & ((1 << 24) - 1); /* the low 24 bits: the damage amount (not an ordering-table link mask) */
    src = rec + 0x190; /* PS1-layout */
    if (dmg == 0 && (flags & 0x1000000) == 0) {
        goto small;
    }
    if (flags & ((1 << 24) - 1)) {
        dmg = dmg - ((dmg * *(s8 *)(rec + 0x16C)) >> 2);
        if (dmg == 0) {
            dmg = 1;
        }
    }
    quad = ((PL_WORK *)rec)->f71;
    if (quad <= 0) {
        if (quad == 0) {
            if (*(s16 *)(src + 6) != 0) { /* PS1-layout */
                ang = Bearing_between_svec((SVECTOR *)src, (SVECTOR *)(rec + 0x14)); /* PS1-layout */
            } else {
                ang = ratan2(*(s16 *)src, *(s16 *)(src + 4)) + 0x800; /* PS1-layout */
            }
            rec[0x71] = ((u32)(((ang - *(s16 *)(rec + 0x56)) + *(s16 *)(rec + 0x116) + 0x200) & 0xFFF) >> 10) + 1;
        } else if ((quad & 0x7F) == 1) {
            *(u16 *)(rec + 0x116) += 0x800;
        }
        switch (rec[0x71] & 0x7F) {
        case 2:
            rec[0x112] = (rec[0x112] + 1) & 3;
            *(u16 *)(rec + 0x116) += 0x400;
            break;
        case 4:
            rec[0x112] = (rec[0x112] - 1) & 3;
            *(u16 *)(rec + 0x116) -= 0x400;
            break;
        }
    }
    rec[0x174] = 0;
    rec[0x177] = 0;
    if (flags & 0x1000000) {
        Hud_check_or_open_life_gauge(dmg);
    }
    if (flags & 0x40000000) {
        Hud_hold_life_gauge_open();
    }
    if (Hud_check_or_open_life_gauge(0) != 0 || Hud_test_inhibit_after_cooldown() != 0) {
        life = ((StgRec *)rec)->f6E;
        if (life > 0) {
            ((StgRec *)rec)->f6E = life - dmg;
            if (((StgRec *)rec)->f6E <= 0) {
                ((StgRec *)rec)->f6E = 0;
                Hud_hold_life_gauge_open();
            }
        } else {
            ((StgRec *)rec)->f6E = life - dmg;
        }
        count = ((StgRec *)rec)->f73 + dmg;
        ((StgRec *)rec)->f73 = count;
        if ((s8)count > ((*(s8 *)(rec + 0x16A) + 1) << 4)) { /* PS1-layout */
            rec[9] = 0xC;
            rec[0xA] = 1;
        } else {
            Actor_hit_reaction_start(rec, flags);
        }
    } else {
        if (((StgRec *)rec)->f6E > 0) {
            Hud_check_or_open_life_gauge(dmg);
        } else {
            Hud_hold_life_gauge_open();
        }
        Actor_hit_reaction_start(rec, flags);
    }
    jitter = rand() & 0x100;
    *(s16 *)(rec + 0x56) += jitter - 0x80; /* PS1-layout */
    if ((rec[0x71] & 0x7F) == 1) {
        rec[0xB] = 1;
    } else {
        rec[0xB] = 0;
    }
    return;
small:
    if ((u8)(rec[9] - 0xB) >= 2) {
        count = ((StgRec *)rec)->f73 - 4;
        ((StgRec *)rec)->f73 = count;
        if ((s8)count < 0) {
            ((StgRec *)rec)->f73 = 0;
        }
    }
}

/* Selects and starts the actor's hit-reaction mode from its condition and the hit flags (called by the damage code above); preserves an
 * early mode-0xB reaction only when that mode remains applicable. */
void Actor_hit_reaction_start(u8 *rec, u32 flags) {
    s32 v;

    if (*(s8 *)(rec + 0x74) != 0 || (flags & 0x41000000) != 0) {
        v = 0xC;
    } else if (*(s16 *)(rec + 0x6E) <= 0) {
        v = 0xC;
    } else {
        if (rec[9] == 0xB && rec[0xA] < 2) {
            return;
        }
        v = 0xB;
    }
    rec[9] = v;
    rec[0xA] = 0;
}

extern u8 Game_work[]; /* Game_work: the state byte +0 and the step byte +1 */

/* Saves the actor record's previous state (PS1-layout): the blocks +0x54, +0x14 and +0x1C go to +0x5C, +0x2C and +0x34, the bytes +0x74, +0xAC, +0x76 to +0x75, +0xAD, +0x77, the halfword +0x6E to
 * +0xB2; it calls Contact_move_actor in between. In mode +9 = 0 it sets the Game_work state byte to 9, the step byte to 0 and the mode to 1. */
void Actor_state_save(u8 *rec) {
    *(Bytes8 *)(rec + 0x5C) = *(Bytes8 *)(rec + 0x54);
    rec[0xAD] = rec[0xAC];
    *(u16 *)(rec + 0xB2) = *(u16 *)(rec + 0x6E);
    rec[0x75] = rec[0x74];
    rec[0x77] = rec[0x76];
    Contact_move_actor(rec);
    *(Bytes8 *)(rec + 0x2C) = *(Bytes8 *)(rec + 0x14);
    *(Words16 *)(rec + 0x34) = *(Words16 *)(rec + 0x1C);
    if (rec[9] == 0) {
        Game_work[0] = 9;
        Game_work[1] = 0;
        rec[9] = rec[9] + 1;
    }
}


/* Actor mode 3. Hold the saved position and rotation while a scene drives animation requests
 * through the byte at +0x448. On release, restore actor mode 1 and its status flag.
 * Call Hit_queue_target each frame. Record accesses use the PS1 layout. */
void Actor_step_scripted_pose(ActRec *act) {
    u8 *rec = (u8 *)act;
    u32 requested_animation;

    switch (rec[9]) {
    case 0:
        *(Bytes8 *)(rec + 0x438) = *(Bytes8 *)(rec + 0x14);
        *(Words16 *)(rec + 0x428) = *(Words16 *)(rec + 0x1C);
        *(Bytes8 *)(rec + 0x440) = *(Bytes8 *)(rec + 0x54);
        rec[0x448] = 0xFF;
        /* fall through */
    case 1:
        Actor_action_flags_reset(rec);
        rec[0xBD] = 0x40;
        rec[9] = 2;
        /* fall through */
    case 2:
        *(Bytes8 *)(rec + 0x2C) = *(Bytes8 *)(rec + 0x14);
        *(Words16 *)(rec + 0x34) = *(Words16 *)(rec + 0x1C);
        *(Bytes8 *)(rec + 0x5C) = *(Bytes8 *)(rec + 0x54);
        rec[0xAD] = rec[0xAC];
        *(Bytes8 *)(rec + 0x14) = *(Bytes8 *)(rec + 0x438);
        *(Words16 *)(rec + 0x1C) = *(Words16 *)(rec + 0x428);
        *(Bytes8 *)(rec + 0x54) = *(Bytes8 *)(rec + 0x440);
        rec[0xBD] &= 0xF7;
        requested_animation = rec[0x448]; /* PS1-layout */
        if (requested_animation != 0xFF) {
            if (rec[0xAC] != requested_animation) { /* PS1-layout */
                Actor_anim_request(rec, requested_animation, 0, 1);
                rec[0x448] = 0xFF;
            } else if (*(s8 *)(rec + 0xA7) == -1) {
                Actor_anim_request(rec, requested_animation, 0, 1);
                rec[0x448] = 0xFF;
            }
        }
        if (*(s8 *)(rec + 0xA6) & 0x80) {
            Sound_queue_command(0x90, 0, 0);
        }
        break;
    case 3:
        Actor_action_set_flag0(rec);
        *(s32 *)(rec + 8) = 1;
        rec[0xBD] = 8;
        break;
    }
    Hit_queue_target(rec);
}

/* The part of an actor record (PS1-layout) that Actor_anim_request reads and writes. */
typedef struct {
    u8 pad0[0xA4];
    u8 primary_anim_phase;
    u8 padA5[0xAC - 0xA5];
    u8 primary_anim, primary_anim_last;
} ActAnim;
PS1_LAYOUT(ActAnim, 0xAE);

/* Selects animation anim for an actor record (fAC) with phase phase (fA4), unless it is already the one that last started (fAD) and force
 * is 0 (force != 0 forgets fAD first). Switching between animations 1 and 0xC converts the running phase between the two frame counts:
 * 1 -> 0xC doubles it plus 4, wrapping at 0x20; 0xC -> 1 takes 4 off, wraps below 0, and halves. */
void Actor_anim_request(void *rec, u8 anim, s16 phase, u8 force) {
    ActAnim *r = rec;
    s32 t0;
    s32 t1;
    u32 c;

    if (force) {
        r->primary_anim_last = 0xFF;
        goto sel;
    }
    if (anim != r->primary_anim_last) { /* fAD read three times: cached in a local, 10 differing lines, 180 -> 168 B */
sel:
        if (anim != 1) {
            if (anim == 0xC && r->primary_anim_last == 1) {
                t0 = r->primary_anim_phase * 2; /* fA4 read twice: cached in a local, 14 differing lines, 180 -> 160 B */
                t1 = t0 + 4;
                phase = t1;
                if (t1 >= 0x20) {
                    phase = t0 - 0x1C;
                }
            }
        } else if (r->primary_anim_last == 0xC) {
            c = r->primary_anim_phase;
            t1 = c - 4;
            phase = t1;
            if (t1 < 0) {
                phase = c + 0x1C;
            }
            phase = phase >> 1;
        }
        r->primary_anim = anim;
        r->primary_anim_phase = phase;
    }
}


/* Moves the record by (forward, up, side) turned by its angle +0x56 without the offset +0x116 (taken off for the call and put back). */
/* PS1-layout */
void Actor_move_local(u8 *rec, s16 forward, s16 up, s16 side) {
    *(u16 *)(rec + 0x56) -= *(u16 *)(rec + 0x116);
    Actor_move_by_heading(rec, forward, up, side);
    *(u16 *)(rec + 0x56) += *(u16 *)(rec + 0x116);
}

extern s8 Game_aim_pitch_button_select[]; /* a game_work byte: the mode selector of the pad words below (see game.c, where it is cleared) */

/* Manual aim. If either pitch button is held, use the direction selected
 * by Game_work +0x55 for Actor_aim_pitch_step. Otherwise clear pitch speed. */
void Actor_aim_pitch_from_input(u8 *actor, s32 accel_step, s32 speed_limit) {
    u16 first_pitch_mask = *(u16 *)(actor + 0x124); /* PS1-layout */
    /* PS1-layout */
    u16 second_pitch_mask = *(u16 *)(actor + 0x126); /* u16: as u32 or s32, 4 differing lines */

    if (*(u16 *)(actor + 0x11C) & (first_pitch_mask | second_pitch_mask)) { /* PS1-layout */
        Actor_aim_pitch_step(actor, accel_step, speed_limit, Game_aim_pitch_button_select[0] == 0 ? first_pitch_mask : second_pitch_mask);
    } else {
        *(u16 *)(actor + 0x10C) = 0; /* PS1-layout */
    }
}

/* The pitch step of an actor record by one button (PS1-layout; the signed halfword +0x108 is the pitch of the aim, +-0x200 at most, Actor_action_aim_target passes it to Camera_set_aim_pitch; +0x10C its speed;
 * the caller Actor_aim_pitch_from_input is the R2 step). With the pad word +0x11C meeting `sel` (one of the two button halfwords) the speed is set to 0 when it is negative, else it grows by accel_step up to
 * speed_limit; without a hit it is set to 0 when positive, else it falls by accel_step down to -speed_limit. The pitch then changes by the speed and is clamped to +-0x200. */
void Actor_aim_pitch_step(u8 *rec, s32 accel_step, s32 speed_limit, u32 sel) {
    s16 speed;
    s16 pitch; /* s16: as s32, 10 differing lines */

    if (*(u16 *)(rec + 0x11C) & sel) {
        speed = *(s16 *)(rec + 0x10C);
        if (speed < 0) {
            *(s16 *)(rec + 0x10C) = 0;
        } else {
            speed += accel_step;
            *(s16 *)(rec + 0x10C) = speed;
            if (speed_limit < speed) {
                *(s16 *)(rec + 0x10C) = speed_limit;
            }
        }
        *(u16 *)(rec + 0x108) += *(u16 *)(rec + 0x10C);
        pitch = *(s16 *)(rec + 0x108);
        if (pitch > 0x200) {
            *(s16 *)(rec + 0x108) = 0x200;
        }
    } else {
        speed = *(s16 *)(rec + 0x10C);
        if (speed > 0) {
            *(s16 *)(rec + 0x10C) = 0;
        } else {
            speed -= accel_step;
            *(s16 *)(rec + 0x10C) = speed;
            if (speed < -speed_limit) {
                *(s16 *)(rec + 0x10C) = -speed_limit;
            }
        }
        *(u16 *)(rec + 0x108) += *(u16 *)(rec + 0x10C);
        pitch = *(s16 *)(rec + 0x108);
        if (pitch < -0x200) {
            *(s16 *)(rec + 0x108) = -0x200;
        }
    }
}

/* Apply input-driven turn acceleration when the buttons +0x11C hold some but not all bits of the
 * turn masks +0x128 | +0x12A: Actor_turn_accel steps +0xB4 (the +0x12A mask is its grow mask) and
 * its result (1 or 2) is returned. Otherwise clear the turn step +0xB4 and return 0. */
/* PS1-layout */
s32 Actor_turn_accel_from_input(u8 *actor, s32 turn_step, s32 turn_limit) {
    u32 turn_mask = *(u16 *)(actor + 0x128) | *(u16 *)(actor + 0x12A); /* PS1-layout */
    u32 held_turn = *(u16 *)(actor + 0x11C) & turn_mask; /* PS1-layout */
    s32 turn_side = 0;

    if (held_turn != 0 && held_turn != turn_mask) {
        turn_side = Actor_turn_accel(actor, turn_step, turn_limit, *(u16 *)(actor + 0x12A)); /* PS1-layout */
    } else {
        *(s16 *)(actor + 0xB4) = 0; /* PS1-layout */
    }
    return turn_side;
}

/* The turn step of the R2 (aim) mode: with the buttons +0x11C meeting the word pair +0x12A | +0x12E (the right turn) in some bits and the word pair +0x128 | +0x12C (the left turn)
 * in none, or the other way round, Actor_turn_accel steps +0xB4 by turn_step up to turn_limit (the right turn's word is its fourth argument) and its result (1 or 2) is returned; otherwise +0xB4 = 0
 * (returns 0). With `force` set it also starts the animation 0xD (turning) in the first case and the animation 0 (standing) in the second. */
/* PS1-layout */
/* FAKEMATCH(D12, edited body): identical animation calls keep the held buttons live across Actor_turn_accel (F2, 2026-11-18). */
s32 Actor_aim_turn_step(u8 *rec, s32 turn_step, s32 turn_limit, s32 force) {
    PL_WORK *pl = (PL_WORK *)rec;
    u32 right = pl->btn_turn_right | pl->btn_side_right;
    u32 held = *(u16 *)(rec + 0x11C); /* PS1-layout */
    u32 bits_right = held & right;
    u32 left = pl->btn_turn_left | pl->btn_side_left;
    s32 result = 0;

    if ((bits_right == 0) != ((held & left) == 0)) {
        result = Actor_turn_accel(rec, turn_step, turn_limit, right);
        if (force != 0) {
            if (held) {
                Actor_anim_request(rec, 0xD, 0, 0);
            } else {
                Actor_anim_request(rec, 0xD, 0, 0);
            }
        }
    } else {
        if (force != 0) {
            Actor_anim_request(rec, 0, 0, 0);
        }
        *(u16 *)(rec + 0xB4) = 0;
    }
    return result;
}

/* Steps the turn +0xB4 by turn_step (clamped to +-turn_limit): with the buttons meeting grow_mask it grows (cleared when it was negative), else it shrinks (cleared when it was positive); +0xB6 = the signed step; the angle +0x56
 * then adds +0xB4 (mod 0x1000). Returns 1 (growing) or 2. */
/* PS1-layout */
s32 Actor_turn_accel(u8 *rec, s32 turn_step, s32 turn_limit, s32 grow_mask) {
    s32 result;
    s16 turn; /* s16: as s32, 19 differing lines, 180 -> 160 B */

    if (*(u16 *)(rec + 0x11C) & grow_mask) { /* PS1-layout */
        turn = *(s16 *)(rec + 0xB4); /* PS1-layout */
        result = 1;
        if (turn >= 0) {
            turn += turn_step;
            *(s16 *)(rec + 0xB4) = turn; /* PS1-layout */
            if (turn_limit < turn) {
                *(s16 *)(rec + 0xB4) = turn_limit; /* PS1-layout */
            }
            *(s16 *)(rec + 0xB6) = turn_step; /* PS1-layout */
        } else {
            goto clear;
        }
    } else {
        turn = *(s16 *)(rec + 0xB4); /* PS1-layout */
        result = 2;
        if (turn > 0) {
clear:
            *(s16 *)(rec + 0xB4) = 0;
        } else {
            turn -= turn_step;
            *(s16 *)(rec + 0xB4) = turn; /* PS1-layout */
            if (turn < -turn_limit) {
                *(s16 *)(rec + 0xB4) = -turn_limit; /* PS1-layout */
            }
            *(s16 *)(rec + 0xB6) = -turn_step; /* PS1-layout */
        }
    }
    *(u16 *)(rec + 0x56) = (*(u16 *)(rec + 0x56) + *(u16 *)(rec + 0xB4)) & 0xFFF;
    return result;
}

extern s8 D_800B55F9[];  /* not $gp in the asm: [] */

/* While the player's life Player_life (PL_WORK.life) is not negative, sets the byte D_800B55F9 (PL_WORK.f449) and returns 1; else returns 0.
 * A nonzero f449 skips the player's hit registration (Nearobj_append_single in Player_records_update) and Player_hit_react. Boss damage steps
 * and scripted stage events call it; in a boss step whose boss life reached 0, the boss dies only while the player is alive. */
s32 Player_disable_hits_if_alive(void) {
    if (Player_life[0] >= 0) {
        D_800B55F9[0] = 1;
        return 1;
    }
    return 0;
}

/* MATCHING (m7-swfix18; was FUNCTIONAL): the C was already byte for byte the asm with D_800C1B93 declared [] (a scalar outside the gp
 * window), a MATCHING form since the m7-swfix17 ruling (docs/compiler.md "Extern redeclaration"). Native test src/pc/functest/Actor_end_check.c
 * (pc_functest: every branch of the record check, the flag byte, the want-check bytes, the 0x20D00 mask and the two key-offs). */
/* Scene entry waits for this check to return 1 before taking over the player.
 * Marks the actor and ends it if inactive, in state 3, or if Actor_has_weapon_action
 * rejects a kind-1 action 0 (or 0x0E when D_800C1B93 is set). Ending clears +0xB4
 * and keys off voices 0x16 and 0x17. Kind-1 action 0x0D advances from phase 2 to 6. */
s32 Actor_end_check(u8 *actor) {
    s32 action;

    *(s8 *)(actor + 0x449) = -1; /* PS1-layout */
    actor[0xBD] |= 0x40; /* PS1-layout */
    if (!(actor[0] & 1)) { /* PS1-layout */
        goto done;
    }
    if (actor[8] == 1) { /* PS1-layout */
        action = actor[9]; /* PS1-layout */
        if (action == 0 || (action == 0xE && D_800C1B93[0] != 0)) {
            if (Actor_has_weapon_action(actor) == 0) {
                goto done;
            }
        }
        if ((*(u32 *)(actor + 8) & 0xFFFF00) == 0x20D00) { /* PS1-layout */
            actor[0xA] = 6; /* PS1-layout */
        }
    }
    if (actor[8] != 3) { /* PS1-layout */
        return 0;
    }
done:
    *(s16 *)(actor + 0xB4) = 0; /* PS1-layout */
    Sound_key_off_voice(0x16);
    Sound_key_off_voice(0x17);
    return 1;
}

/* Scene transitions reset the actor's texture-cell selection and work fields here.
 * For a live actor, sets bytes +0 and +6 to 3. If it is also in state 3,
 * sets action 3 and returns. All other paths write 0x08 to +0xBD. */
void Actor_work_clear(u8 *actor) {
    Actor_texture_select_cells((s32)PS1_A(actor), 0, 0);
    actor[0x449] = 0; /* PS1-layout */
    actor[0x111] = 0; /* PS1-layout */
    actor[0x71] = 0; /* PS1-layout */
    actor[0x73] = 0; /* PS1-layout */
    *(s32 *)(actor + 0x188) = 0; /* PS1-layout */
    *(s32 *)(actor + 0x18C) = 0; /* PS1-layout */
    *(s32 *)(actor + 0x190) = 0; /* PS1-layout */
    *(s32 *)(actor + 0x194) = 0; /* PS1-layout */
    actor[0x168] = 0; /* PS1-layout */
    actor[0x169] = 0; /* PS1-layout */
    if (actor[0] & 1) { /* PS1-layout */
        actor[0] = 3; /* PS1-layout */
        actor[6] = 3; /* PS1-layout */
        if (actor[8] == 3) { /* PS1-layout */
            actor[9] = 3; /* PS1-layout */
            return;
        }
    }
    actor[0xBD] = 8; /* PS1-layout */
}

/* Resets the actor's action flags and saves its current animation and phase for later action checks. */
void Actor_action_flags_reset(u8 *rec) {
    ((ActReset *)rec)->f174 = 0;
    ((ActReset *)rec)->f177 = 0;
    ((ActReset *)rec)->f175 &= 0xFE;
    ((ActRec *)rec)->secondary_anim = ((ActRec *)rec)->primary_anim;
    ((ActRec *)rec)->secondary_anim_phase = ((ActRec *)rec)->primary_anim_phase;
}

/* Sets bit 0 (mask 0x01) of the actor's byte +0x175, the flag Actor_action_flags_reset clears. */
void Actor_action_set_flag0(u8 *rec) {
    ((ActReset *)rec)->f175 |= 1;
}

/* Choose the normal attack animation. Movement and jump actions use
 * the forward, left or right variant selected by the direction byte.
 * The base animation serves the other actions and directions. */
s32 Weapon_select_normal_attack_animation(u8 *actor) {
    switch (actor[9]) { /* PS1-layout */
    case 0:
    case 1:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 9:
    case 10:
        break;
    case 2:
    case 8:
        switch ((s8) actor[0x112]) { /* PS1-layout */
        case 0:
            return 0x61;
        case 1:
            return 0x63;
        case 3:
            return 0x62;
        }
        return 0x60;
    }
    return 0x60;
}

/* Choose the special attack animation. The movement and jump variants
 * follow the normal attack direction mapping, starting at animation 0x40. */
s32 Weapon_select_special_attack_animation(u8 *actor) {
    switch (actor[9]) { /* PS1-layout */
    case 0:
    case 1:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 9:
    case 10:
        break;
    case 2:
    case 8:
        switch ((s8) actor[0x112]) { /* PS1-layout */
        case 0:
            return 0x41;
        case 1:
            return 0x43;
        case 3:
            return 0x42;
        }
        return 0x40;
    }
    return 0x40;
}

/* PS1-layout views: the source record (byte +0xA, a pair index, then the table of 8-byte entries at +0x3A8) and the destination (a command
 * header of four bytes and the entry copied to +0x38). */
typedef struct {
    u8 pad0[0xA];
    u8 pair;
    u8 padB[0x3A8 - 0xB];
    Bytes8 tab[1];
} PairSrc;
typedef struct {
    u8 kind;
    u8 pad1;
    u8 flag;
    u8 count;
    u8 pad4[0x34];
    Bytes8 entry;
} PairDst;
PS1_LAYOUT(PairDst, 0x40);

/* Fills the command header dst (kind 7, flag 0x80, count 2) and copies the 8-byte entry of src's table at +0x3A8 picked by src's byte +0xA halved
 * (a pair index) to dst+0x38. The flag-0x80 twin of Actor_init_effect_83 (named after it); no caller found in the EXE or the overlays. */
void Actor_init_effect_80(PairSrc *src, PairDst *dst) {
    dst->kind = 7;
    dst->flag = 0x80;
    dst->count = 2;
    dst->entry = src->tab[src->pair >> 1];
}

typedef struct { u16 x, y, z; } PosU16;
/* PS1-layout views: the source record (three positions: the actor's at +0x14, two more at +0x400 and +0x418) and the destination (a command
 * header of four bytes and a position at +0x1C). */
typedef struct PosSrc {
    u8 pad0[0x14];
    PosU16 pos;
    u8 pad1A[0x400 - 0x1A];
    PosU16 pos400;
    u8 pad406[0x418 - 0x406];
    PosU16 pos418;
} PosSrc;
typedef struct PosDst {
    u8 kind;
    u8 pad1;
    u8 flag;
    u8 count;
    u8 pad4[0x18];
    PosU16 pos;
} PosDst;
PS1_LAYOUT(PosDst, 0x22);

/* Prepare the kind-3, flag-0x83 effect command for the actor action.
 * Mode 0 uses the actor position and modes 1 and 2 use its two alternate
 * positions. Raise Y by 0x10 for a recognized mode. */
void Actor_init_effect_83(PosSrc *actor, PosDst *effect, s16 position_mode) {
    effect->kind = 3;
    effect->flag = 0x83;
    effect->count = 0;
    switch (position_mode) {
    case 0:
        effect->pos.x = actor->pos.x;
        effect->pos.y = actor->pos.y + 0x10;
        effect->pos.z = actor->pos.z;
        break;
    case 1:
        effect->pos.x = actor->pos418.x;
        effect->pos.y = actor->pos418.y + 0x10;
        effect->pos.z = actor->pos418.z;
        break;
    case 2:
        effect->pos.x = actor->pos400.x;
        effect->pos.y = actor->pos400.y + 0x10;
        effect->pos.z = actor->pos400.z;
        break;
    }
}


extern u16 Actor_pad_mask_rows[]; /* rows of 16 halfwords; extent unknown */

/* Copy the layout row to the actor input masks, then use four of its
 * masks to build sixteen combined masks for the movement handlers. */
void Actor_pad_masks_load(CornerRec *actor, s32 row) {
    u16 *row_masks;
    u16 *table;
    u32 mask_index;

    mask_index = 0;
    table = Actor_pad_mask_rows;
    row_masks = (u16 *)((u8 *)table + row * 32);
    for (; mask_index < 16; mask_index++) {
        actor->src[mask_index] = *row_masks++;
    }
    actor->out[0] = actor->src[0] | actor->src[1];
    actor->out[1] = actor->src[0];
    actor->out[2] = actor->src[4] | actor->src[5];
    actor->out[3] = actor->src[5];
    actor->out[4] = actor->src[4] | actor->src[5];
    actor->out[5] = actor->src[4];
    actor->out[6] = actor->src[0] | actor->src[1];
    actor->out[7] = actor->src[0];
    actor->out[8] = actor->src[0] | actor->src[1];
    actor->out[9] = actor->src[1];
    actor->out[10] = actor->src[4] | actor->src[5];
    actor->out[11] = actor->src[4];
    actor->out[12] = actor->src[4] | actor->src[5];
    actor->out[13] = actor->src[5];
    actor->out[14] = actor->src[0] | actor->src[1];
    actor->out[15] = actor->src[1];
}
