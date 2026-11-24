#ifndef OVL_ST1D_DECLS_H
#define OVL_ST1D_DECLS_H

#include "nearobj.h"
#include "common.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "stgmove.h"
#include "actoranim.h"
#include "scene.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "plwork.h"
#include "psyq/libgpu.h"
#include "gamehelpers.h"
#include "stgturn.h"
#include "playerpos.h"
#include "gte.h"
#include "actorhelpers.h"
#include "bearing.h"
#include "psyq/libgte.h"
#include "stagedata.h"
#include "ovl/stganim.h"
#include "stgreq_ids.h"

/* The declarations shared by the code files of the st1d overlay (src/ovl/st1d/): its types, the data its code reads and every function it calls. */
/* The sub-record at 0x328 of this kind of stage object (PS1-layout, 0x50 bytes seen): flags, a shadow record at 0xC, a turn rate at 0x3C, the addresses of two
 * child records at 0x44 and a loop index at 0x4C. */
typedef struct {
    u16 flags;      /* 0x00 */
    u8 pad02[0x6];
    u16 f08;        /* 0x08 */
    u8 pad0A[0x2];
    StgPos pos;     /* 0x0C */
    u32 f14;        /* 0x14 */
    u8 pad18[0x24];
    u16 f3C;        /* 0x3C */
    u8 pad3E[0x6];
    u32 f44[2];     /* 0x44, addresses of child records (PS1_P) */
    s32 f4C;        /* 0x4C */
} St1dRec328;
PS1_LAYOUT(St1dRec328, 0x50);
/* The group at 0x328 of the record as Stg_obj_links_step_head_track and Stg_actor_mode_update (was func_80105914) see it (PS1-layout, offsets from 0x328): the flags at the start, the halfword at +6
 * (a table index, func_80047228's argument), the countdown halfwords at +0xA, +0x34, +0x36 and +0x38, the heading at +0x3C, the addresses of three objects at
 * +0x40, +0x44 and +0x48 and of the made effect record at +0x50 (the latter two functions' StgFx pool slot). */
typedef struct {
    u16 flags;      /* 0x00 */
    u8 pad02[0x4];
    s16 f06;        /* 0x06 */
    u8 pad08[0x2];
    s16 f0A;        /* 0x0A */
    u8 pad0C[0x28];
    s16 f34;        /* 0x34 */
    s16 f36;        /* 0x36 */
    u16 f38;        /* 0x38 */
    u8 pad3A[0x2];
    u16 f3C;        /* 0x3C */
    u8 pad3E[0x2];
    u32 f40;        /* 0x40, address of an object (PS1_P) */
    u32 f44;        /* 0x44, address of an object (PS1_P) */
    u32 f48;        /* 0x48, address of an object (PS1_P) */
    u8 pad4C[0x4];
    u32 f50;        /* 0x50, address of the made effect record (PS1_P) */
} Stg1dGrp328D;
PS1_LAYOUT(Stg1dGrp328D, 0x54);
/* The group at 0x328 of the record as Stg_dash_and_slide_attack sees it (PS1-layout, offsets from 0x328): the flags at the start, a countdown halfword at +4 and a
 * second halfword at +8, the heading at +0x3C, the addresses of three objects at +0x40, +0x44 and +0x48, of the made record at +0x54 and of the player at +0x58. */
typedef struct {
    u16 flags;      /* 0x00 */
    u8 pad02[0x2];
    s16 f04;        /* 0x04 */
    u8 pad06[0x2];
    s16 f08;        /* 0x08 */
    u8 pad0A[0x32];
    u16 f3C;        /* 0x3C */
    u8 pad3E[0x2];
    u32 f40;        /* 0x40, address of an object (PS1_P) */
    u32 f44;        /* 0x44, address of an object (PS1_P) */
    u32 f48;        /* 0x48, address of an object (PS1_P) */
    u8 pad4C[0x8];
    u32 f54;        /* 0x54, address of the made record (PS1_P) */
    u32 f58;        /* 0x58, address of the player record (PS1_P) */
} Stg1dGrp328C;
PS1_LAYOUT(Stg1dGrp328C, 0x5C);
typedef void StgFnU8(u8 *);
typedef struct {
    u8 b[8];
} Bytes8U; /* unaligned-capable 8-byte copy unit */
/* The group at 0x348 of the record through its flags at +0x6C (PS1-layout, 0x70 bytes from the record offset 0x348). */
typedef struct {
    u16 f00;
    s16 f02;
    s16 f04;
    u8 pad06[0x2];
    u32 f08;
    u8 pad0C[0xC];
    u8 chase[0x10]; /* 0x18 (record +0x360): the chase record func_80036478 sets up (kind +6, state +7, height +0xF) */
    u8 pad28[0x38];
    s32 f60;
    s16 f64;
    u16 f66;
    u8 pad68[0x4];
    u8 f6C;
    u8 pad6D[0x3];
} StgActTail;
PS1_LAYOUT(StgActTail, 0x70);
STATIC_ASSERT(STG_OFF(StgActTail, chase) == 0x18, stgacttail_off_chase);
STATIC_ASSERT(STG_OFF(StgActTail, f60) == 0x60, stgacttail_off_f60);
/* The effect record func_80031518 returns, as this spawner fills it (PS1-layout: the kind bytes, the byte at +0xF, the position at +0x14 and the
 * 16.16 position at +0x1C). */
/* The tail of the record at 0x348 as this spawner reads it: the halfword at +0x6A (PS1-layout, 0x6C bytes from the record offset 0x348). */
typedef struct {
    u8 pad0[0x6A];
    u16 f6A;
} StgBurstSub;
PS1_LAYOUT(StgBurstSub, 0x6C);
typedef struct {
    u8 kind;        /* 0x00 */
    u8 pad1;
    u8 f2;          /* 0x02 */
    u8 pad3;
    u8 f4;          /* 0x04 */
    u8 pad5[0xA];
    s8 fF;          /* 0x0F */
    u8 pad10[0x4];
    StgPos pos;     /* 0x14 */
    StgPos32 fix;   /* 0x1C */
    u8 pad2C[0x28]; /* 0x2C: the helpers Effect_set_velocity_toward_point and Math_aim_at_target_with_lead write halfwords at 0x44..0x50 of the spawned record */
} StgBurst;
PS1_LAYOUT(StgBurst, 0x54);
/* The head of the record through its 0x90 trail, for the halfword/byte fields the compiler keeps apart from the char stores (PS1-layout). */
typedef struct {
    u8 pad0[0x90];
    u16 f90;        /* 0x90 */
    u16 f92;        /* 0x92 */
    u16 f94;        /* 0x94 */
    u8 f96;         /* 0x96 */
    u8 f97;         /* 0x97 */
    u16 f98;        /* 0x98 */
    u16 f9A;        /* 0x9A */
    u32 f9C;        /* 0x9C */
} StgTail90;
PS1_LAYOUT(StgTail90, 0xA0);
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
typedef struct {
    s8 b[3];
} Row3;
PS1_LAYOUT(Row3, 3);
extern u8 D_80098788;
extern u32 D_80098844;
extern u8 D_800989F8[];
extern s32 D_800989FC;
extern u32 D_80098A58;
extern u8 D_800AD168[]; /* main's image-word table */
extern s16 D_800B51C8[];
extern u8 D_800B51CC[]; /* Player_work + 0x1C (PL_WORK fix), a symbol of its own in the original */
extern s16 D_800B5206[];
extern s8 D_800B5320;
extern s8 D_800C1B61[];
extern s8 D_800C1B62[];
extern s16 D_800C3560[];
extern s16 D_800C3562[];
extern s16 D_800C3564[];
extern s16 D_800C356A[];
extern s8 D_800C356C; /* scalar as main's game_800155A4.c: [0] twice in one block shares the address and breaks the match */
extern s8 D_800C356D[];
extern u8 D_800C3570[];
extern u8 D_800C3571[];
extern Row3 D_801001D8;
extern Row3 D_801001DC;
extern s32 D_801140A4;
extern s32 D_80114244;
extern s32 D_801142A4;
extern s32 D_801142CC;
extern s32 D_8011430C;
extern s32 D_80114394;
extern u32 D_80114A28[];
extern u32 D_80114A68[];
extern u32 D_80114A80[];
extern u32 D_80114AA8[];
extern u8 D_80114AB0[];
extern u8 D_80114AB2[];
extern u8 D_80114AB4[];
extern u8 D_80114AB6[];
extern u32 D_80114BA0[];
extern u32 D_80114BB4[];
extern u8 D_80114BEC[]; /* the overlay table whose address f78 holds */
extern s16 D_80114BF8[];
extern u8 D_80114BFC[];
extern u32 D_80114C14[];
extern u8 D_80114C40[];
extern u8 D_80114C58[];
extern u8 D_80114C64[];
extern StgPos D_80114C74;
extern u32 D_80114C88[];
extern u32 D_80114D14[];
extern u32 D_80114D3C[];
extern u32 D_80114D50[];
extern u32 D_80114D68[];
extern u32 D_80114DC0[];
extern u32 D_80114DCC[];
extern u8 D_80114DF0[];
extern u8 D_80114DF1[];
extern u16 D_80114E00[];
extern u32 D_80114E2C[];
extern u8 D_80114E38[];
extern u32 D_80114E44[];
extern u32 D_80114EA8[];
extern u32 D_80114EC4[];
extern u8 D_80114EE4[];
extern u8 D_80114EE5[];
extern u8 D_80114EF0[];
extern u8 D_80114EF1[];
extern u32 D_80114EFC[];
extern u32 D_80114F08[];
extern u8 D_80114F1C[];
extern u8 D_80114F1D[];
extern u32 D_80114F24[];
extern u8 D_80115258[];
extern u8 D_8011525A[];
extern u8 D_8011525C[];
extern u8 D_8011525E[];
extern u8 D_80115260[];
extern u32 D_80115000[];
extern u32 D_801152A0[];
extern u32 D_8011557C[];
extern u32 D_80115584[];
extern u32 D_8011558C[];
extern s16 D_80115598[];
extern u32 D_801155A0[];
extern u32 D_801155AC[];
extern u32 D_801155B8[];
extern u32 D_801155CC[];
extern u8 D_801155E0[];
extern u8 D_801155EC[];
extern StgPos D_8011A698;
extern StgPos32 D_8011A6A0;
extern s8 Game_stage[];
void func_8001D854(u8 arg0);
s32 Sce_flag_test(u32 n);
void func_8001DA8C(u32);
void Game_advance_pending_chapter(void);
void func_8001E460(s32 arg0, s32 arg1, s32 arg2);
void func_8002C8CC(u8 *actor, s32 flags8, s32 div64, s32 top2);
void func_8002CA10(void *, s32, s32, s32);
void func_8002F9C4(u8 *, u8 *);
void func_8002FEA4(u8 *rec, s32 a, s32 b, s32 c);
s32 func_80030254(u8 *, StgRec *);
void Math_aim_at_target_with_lead(u8 *, PL_WORK *, s32, s32, s32);
void Effect_set_velocity_toward_point(u8 *, StgPos *, s32);
s32 func_80031198(SVECTOR *, SVECTOR *);
u8 *func_80031418(void);
u8 *func_80031498(void);
u8 *func_80031518(void);
u8 *Pool_take_classE0_object(void);
u8 *func_800317AC(s32 arg0);
void func_80031824(u8 *arg0);
void func_8003187C(u8 *arg0);
void func_800318D8(u8 *arg0);
void func_80031988(u8 *arg0);
void func_800319F4(u8 *arg0);
void func_80031A4C(u8 *arg0);
void func_800322A8(u8 *, s32, s32);
void func_80032304(u8 *, s32, s32);
void func_80032488(void *rec);
void func_8003346C(u8 *);
void Actor_reset_13_joint_scales(u8 *);
void Actor_joint_pose_build(u8 *rec, MATRIX *m);
void func_80036478(u8 *, u8, u32);
s32 func_8003648C(void *, u8 *);
void func_80037738(s32 a, s32 b);
void func_80042314(u8 *arg0);
void func_80047148(void *, void *);
s32 func_80048E6C(u8 *);
s32 func_80049C24(u8 *);
s32 func_8004B414(u8 *);
void func_80051B68(u8 *rec, s32 kind, s32 arg, u32 val);
s32 func_80053A08(s32, s32);
void func_80100288(void);
void func_80100460(void);
void Stg_area_row_handler_run(void);
void Subcity_area_0_enable_slot_0_until_flag_616(StgRec *h);
void Subcity_area_1_enable_slot_0_until_flag_617(StgRec *h);
void Subcity_area_2_enable_slot_0_until_flag_618(StgRec *h);
void func_80100674(StgRec *arg0);
void func_8010067C(StgRec *arg0);
void func_80100684(StgRec *arg0);
void St1d_actor_and_child_run(ObjHdr *h);
void func_80100E38(StgRec *h);
void Stg_dispatch_f0B_handler(StgRec *arg0);
void Stg_link_wait_step(StgRec *rec);
void St1d_path_start_anim_by_link_byte(StgRec *h);
/* PS1-layout: the halfword at +0x430 counts frames up to 0x5A, then the byte at +0xAC is set to 4; before that the handler at
 * D_80114AA8[byte +9] runs on the record. */
void St1d_path_step_90_frames_then_anim_4(StgRec *h);
void St1d_path_wait_fa7_then_reset(StgRec *h);
void St1d_path_wait_fa7_then_anim_2(StgRec *arg0);
void St1d_path_wait_link_fa7_then_anim_3(StgRec *h);
void St1d_step_burst_then_fade(StgRec *h);
/* PS1-layout: a table of 10-byte rows indexed by the byte at +0x438; the halfwords at +0x14, +0x18, +0x420 and +0x424 are set from
 * the rows, and the words at +0x1C and +0x20 from the halfwords at +0x14 and +0x16 (shifted up by 16). */
void Stg_path_load_row_and_target(u8 *arg0);
/* PS1-layout: the halfword at +0x56 advances by +0x426 (masked to 12 bits); the halfwords at +0x14 and +0x18 are +0x420 and +0x424
 * moved by the sine and cosine of the angle at +0x428 scaled by +0x42A, and the words at +0x1C, +0x20 and +0x24 are the halfwords
 * at +0x14, +0x16 and +0x18 shifted up by 16. */
void St1d_path_step_arc(u8 *arg0);
void Stg_path_load_row_position(u8 *arg0);
s32 func_80105318(StgRec *arg0);
void func_80105B78(StgRec *arg0);
s32 Stg_turn_pick_weighted(StgRec *);
void Stg_actor_spawn_shot(StgRec *arg0);
s32 Stg_actor_take_hit(StgRec *arg0);
void Stg_actor_with_children_step(StgRec *rec);
s32 Stg_actor_damage_take(StgRec *arg0);
void Stg_actor_variant_release(StgRec *arg0);
void func_8010944C(StgRec *arg0);
void func_80109590(StgRec *arg0);
void Stg_actor_patrol_turn_back(StgRec *arg0);
void Stg_actor_approach_give_up(StgRec *);
void Stg_actor_approach_return_after_wait(StgRec *arg0);
void Stg_actor_update_fade(StgRec *);
void func_80109D7C(StgRec *arg0);
void func_80109E60(StgRec *arg0);
void func_80109E7C(StgRec *arg0);
void func_80109EA4(StgRec *arg0);
void Stg_actor_hop_start(StgRec *arg0);
void Stg_actor_reaction_turn_hold_tint(StgRec *);
void func_8010B5B4(u8 *arg0);
void func_8010B6BC(StgRec *arg0);
void Subcity_start_actor_clip_5_unless_f0E_bit_2(StgRec *arg0);
void Subcity_wait_actor_fa7_then_mode_0(StgRec *arg0);
void St1d_step_countdown_point_fx(StgRec *o);
/* PS1-layout: the 8 bytes at +0x14 go to +0x2C and the 8 at +0x54 to +0x5C (unaligned), the words at +0x1C..+0x28 to +0x34..+0x40,
 * the halfword at +0x15E is 0x4210, the one at +0x3B2 a random value, the handler at D_80114DC0[byte +8] runs on the record, and
 * the word at +0x350 is cleared. */
void func_8010B8D0(ObjHdr *h);
void func_8010BE74(StgRec *h);
void Stg_gunner_defeat_bursts(StgRec *r);
void func_8010D084(u8 *arg0);
void Stg_actor_variant_step_alt(u8 *);
void func_8010DD38(u8 *arg0);
void func_8010E068(StgRec *arg0);
void func_8010E0F0(StgRec *arg0);
void func_8010E1AC(StgRec *arg0);
void St1d_actor_turn_to_f380_then_patrol_walk(StgRec *arg0);
void St1d_actor_move_on_or_turn_at_wall(StgRec *arg0);
void St1d_actor_count_f385_then_patrol(StgRec *arg0);
void Stg_actor_update_fade_alt(StgRec *);
void func_8010E98C(StgRec *arg0);
void func_8010EA70(StgRec *arg0);
void func_8010EA8C(StgRec *arg0);
void func_8010EAB4(StgRec *arg0);
void St1d_actor_hop_launch_on_fa6(StgRec *arg0);
void St1d_actor_hop_end_then_patrol(StgRec *arg0);
void Stg_actor_reaction_turn_hold_tint_alt(StgRec *arg0);
void Subcity_start_actor_anim_02(StgRec *actor);
void func_8010F918(ObjHdr *arg0);
void Stg_sprite_drop_set_end_fx_kind7(StgRec *arg0, StgFx *arg1);
void Stg_sprite_drop_set_end_fx_kind3(StgRec *arg0, StgFx *arg1);
void func_8010FEBC(ObjHdr *arg0);
void Stg_enemy_shot_release(StgRec *arg0);
void func_80110870(ObjHdr *arg0);
void Subcity_wait_key_door_transfer(StgRec *door);
void Subcity_request_area_reentry(StgRec *arg0);
void func_80111D4C(StgRec *arg0);
void func_80111D6C(StgRec *arg0);
void func_80112258(ObjHdr *arg0);
void Stg_sprite_fx_fade_shrink(StgRec *arg0);
void Stg_anim_run(ObjHdr *arg0);
void Stg_anim_update(StgRec *arg0);
void Stg_anim_palette_step(StgAnim *);
s32 Stg_anim_advance(StgAnim *a);
void func_80112B18(ObjHdr *arg0);
void func_80112B54(StgRec *arg0);
void func_80112B90(StgRec *arg0);
void Subcity_step_street_sequence_fade(StgFx *ctl);
void *Stg_turn_offset_by_heading(void *, s32, s16, s16, s16);
s32 rcos(s32);
s32 rsin(s32);
extern u8 D_80113FC0[];
extern u8 D_80114C94[];
extern u8 D_80114C4C[];
extern u8 D_80114C4D[]; /* the asm reaches the second byte of the table through its own symbol */
extern u32 D_80114D30[];
extern u32 D_8008CE74;
extern u8 D_80114C70[];
extern u32 D_80114D00[];

#endif
