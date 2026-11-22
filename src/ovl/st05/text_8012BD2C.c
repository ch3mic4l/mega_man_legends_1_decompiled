/* DATA-OK: code, not data. The hex literals are record field offsets, masks, limits and flag values; the unit passed the hygiene check's 1024-literal limit
 * as more of its functions became C (the swarm run and lane 3 together). */
#include "common.h"
#include "nearobj.h"
#include "actoranim.h"
#include "memmap.h"
#include "mojislot.h"
#include "objhdr.h"
#include "ovl/stgrec.h"
#include "ovl/st05obj.h"
#include "ovl/titlectl.h"
#include "plwork.h"
#include "ps1ptr.h"
#include "rec16.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "playerpos.h"
#include "bearing.h"
#include "psyq/libc.h"
#include "psyq/libgpu.h"
#include "scene.h"
#include "actorhelpers.h"
extern u16 Game_stage;
void func_80052528(s32 arg0);
void func_80105C18(s32);
s32 func_8003648C(void *, u8 *);
void func_8001EC0C(void);
void func_8001F070(void);
void Stg_leash_obj_hover(StgRec *);
void func_801267B0(StgRec *, s32);
s16 Stg_near_move_speed(StgRec *, s32);
void Moji_work_stop_all(void);
extern s8 D_800C1B10[];
void func_80031A4C(u8 *arg0);
void func_800318D8(u8 *arg0);
void func_8003187C(u8 *arg0);
void func_80031824(u8 *arg0);
extern u32 D_8012D9C4[], D_8012DB04[], D_8012DB2C[], D_8012DBEC[], D_8012DC1C[], D_8012DC30[];
void func_8010088C(void);
extern u32 D_8012DCFC[], D_8012DFB8[], D_8012E1F4[], D_8012E438[];
extern u32 D_8012E208[], D_8012E2D0[]; /* 40-byte and 8-byte records, passed on by address */
extern s16 D_8012E44C[];
extern s8 D_800C1B61[], D_800C356D[];
extern s8 D_800B5320[], D_800B5321[], D_800B55FE[];
extern u8 D_80164004[], D_80164005[], D_80164006[], D_80164007[];
extern u8 D_80164008[]; /* a word per entry (PS1-layout) */
void func_8005DC10(s32);
void func_80106B28(void);
s32 Map_cell_tile(s16 *);
void Stg_entry_setup(void);
void func_80100B5C(TitleCtl *arg0);
s32 func_8001A050(s32 arg0, StgPos *arg1);
extern u32 D_80137DA0;
void func_80100D90(TitleCtl *h);
void func_8003187C(u8 *rec);
void func_801011A0(TitleCtl *h);
void func_80101220(TitleCtl *arg0);
void func_80101228(TitleCtl *h);
void func_8002D320(u32, u32, s32);
s32 func_8002D404(u32, s32, s32, u32);
extern s8 D_8012E45C;
extern s8 D_8012E45D;
void func_8010127C(TitleCtl *h);
void func_801013E0(StgHdlRec *arg0);
void func_801016E8(TitleCtl *arg0);
u8 *func_80031418(void);
u8 *func_80031498(void);
void func_80030150(s32 *, s16 *);
void func_801016F0(void);
extern u8 D_800A395A;
extern u8 D_800A395B;
extern s32 D_8012E874[0x1D];
extern s32 D_8012EE28[4];
extern s8 D_80137DF8;
extern s8 D_80137DBC;
extern u32 D_800BC7F0;
void func_8001E6C0(s32, s32, s32);
u8 *func_8001EAE8(u8 *arg0);
void func_801019DC(StgRec *arg0);
void func_80101BE4(StgHdlRec *arg0);
void Cd_enqueue_6(s32 arg0);
void Pool_free_below_entry_area(u8 *);
extern s16 D_800B51B8;
void func_80101ED0(TitleCtl *h);
typedef struct {
    u8 pad0[0xA];
    s16 fA;         /* 0x0A */
} StgHalfA;
STATIC_ASSERT(sizeof(StgHalfA) == 0xC, stghalfa_size);
void func_801028D0(s32);
void func_80101FC0(TitleCtl *h);
extern s8 D_80137DC4;
extern s8 D_80137DC5;
extern s8 D_80137DC6;
extern s8 D_80137DD4;
extern s8 D_80137DD5;
extern s8 D_80137DD6;
void func_80102008(TitleCtl *h);
void func_801028D0(s32 arg0);
void func_801020B4(TitleCtl *h);
void func_80102130(TitleCtl *h);
void func_80102150(TitleCtl *h);
void func_8010216C(TitleCtl *h);
void func_80102188(TitleCtl *h);
extern u16 D_800B55E8;
extern s16 D_800B55EA;
extern s16 D_800B55EC;
extern s32 D_800B55D8;
extern s32 D_800B55DC;
extern s32 D_800B55E0;
extern s16 D_800B55F0;
extern u16 D_800B55F2;
extern s16 D_800B55F4;
extern u8 D_800B55F8;
extern s8 D_800B5318;
extern s8 D_800B5319;
void func_801021F4(TitleCtl *arg0);
void func_80102374(TitleCtl *h);
extern s8 D_800B5224[];
extern s16 D_80137DA8;
void func_801023AC(TitleCtl *h);
void func_8010249C(TitleCtl *h);
void func_80102854(TitleCtl *h);
void func_801028B8(TitleCtl *arg0);
extern s16 D_800C3560;
extern s16 D_800C3562;
extern s16 D_800C3564;
extern s16 D_800C356A;
extern s8 D_800C356C;
extern u8 D_800C3570;
extern u8 D_800C3571;
void func_800176DC(void *src, void *dst, s32 blocks);
extern u32 D_80098934[];
extern u8 D_80137DC0[];
extern u8 D_80137DE0[];
void func_80102944(void);
extern u32 D_8012EF08[];
void func_80102A6C(StgRec *arg0);
void func_80103558(TitleCtl *arg0);
void func_80103768(s32);
void func_801037CC(u8 *);
void func_80103560(TitleCtl *h);
void func_80103744(StgRec *rec);
void func_80103610(TitleCtl *h);
void func_80031988(u8 *arg0);
extern u8 D_800A3B40[];
extern u8 D_8012EF28[0x14];
void func_80103660(TitleCtl *arg0);
extern u8 D_8012EF3C[];
void func_801036C8(TitleCtl *h);
void func_80103734(TitleCtl *arg0);
void func_8010373C(TitleCtl *arg0);
typedef struct {
    u16 cur;        /* 0x00 */
    u16 prev;       /* 0x02, also the global D_80137E02 */
    s16 idx;        /* 0x04, also the global D_80137E04 */
    u16 f06;        /* 0x06 */
    u16 f08;        /* 0x08 */
    s16 idx2;       /* 0x0A */
    u32 tab;        /* 0x0C PS1 address of a s16 table, also the global D_80137E0C */
    u32 tab2;       /* 0x10 PS1 address of a u16 table */
} StgCursor;
PS1_LAYOUT(StgCursor, 0x14);
extern StgCursor D_80137E00;
extern u16 D_80137E02;
extern s16 D_80137E04;
extern u32 D_80137E0C;
void func_801037CC(u8 *arg0);
typedef struct {
    u8 flags;
    u8 pad1[3];
    u32 fn;
    u8 pad8[4];
} ObjSlot;
PS1_LAYOUT(ObjSlot, 12);
typedef void SlotFn(ObjSlot *);
extern ObjSlot D_80137E18[8];
extern u32 D_8012F458[];
void func_8001DCD0(u32 n);
/* The title screen's per-frame step: the handler of the controller's state D_8012F458[c->state], then the code of every live slot of D_80137E18 (called with the
 * slot), then func_8001DCD0 on the four flags 0x619..0x61C. */
void func_80103A58(TitleCtl *c);
extern u8 D_800A395C;
extern s8 D_800C1B11;
extern u32 D_80130224[], D_801302AC[];
s32 func_80042238(u8 *);
void func_80042314(u8 *);
void func_8001F1DC(void);
void func_8001A008(u16, s32, s32);
void func_8001F158(void);
s32 func_8001DE84(void);
void func_80063BA8(void);
void Cd_enqueue_2(s32, s32, s32);
void func_8001B314(void);
void func_80105D08(void);
void func_8010602C(s32, s32);
void func_80106074(s32);
void func_80106098(void);
void Stg_step_title_continue(TitleCtl *c);
void func_80105220(TitleCtl *c);
void func_80105BF0(TitleCtl *arg0);
s32 func_8002FE74(u32 arg0);
extern u32 D_8012F454;
extern u32 D_80138038[];
extern u32 D_80130638[];
void func_8010602C(s32 arg0, s32 arg1);
void func_80106074(s32 arg0);
void func_80106514(void);
void func_8010651C(void);
void func_80106524(StgHdlRec *arg0);
void func_80017C30(u32);
extern u32 D_80098A58;
void func_80106670(TitleCtl *h);
void func_801067D0(TitleCtl *h);
void func_80106840(TitleCtl *h);
void func_8010689C(void);
void func_8002EE90(s32 a, s32 b);
extern s32 D_801307FC;
void func_801068A4(StgRec *arg0);
void func_801068F4(StgHdlRec *arg0);
extern s32 D_801309B4;
extern StgEnt8 D_801309BC[];
extern s32 D_800989FC;
extern s8 D_800C1B62[];
void func_80107DB4(void);
extern u32 D_80130970[], D_80130930[];
extern TitleCtl D_800989F8;
/* Run the handler the current entry D_800C1B61 selects on the title controller: from the stage's own table while the scene
 * flag 0x1FF is clear (a stage byte of 0xB sets the flag instead), then from the table the stage byte D_800C1B62 selects
 * once the flag is set. */
void func_80106C08(void);
extern s32 D_80130A2C, D_80130A34;
extern s16 D_80130A3C[];
void func_80107CEC(void);
/* A title controller handler, a state machine on c->state: 0 starts the scene (flag 0x59 set: straight to 5, flag 9 set: to 3), 1 and 2 wait for the
 * flags 0x611 and 0x620, 3 applies a flag row, 4 waits for 0x660, 5 ends it (state 0xFF). The original has no jump table (cc1 makes
 * one for a six-way switch), only the balanced compare tree 3, 1, <2, 0, 5, <5, so the dispatch is written out with gotos. */
void Stg_step_uptown_attack(TitleCtl *c);
void func_80107010(TitleCtl *arg0);
s32 func_80048E18();
s32 func_80107D68(void);
extern s32 D_80130984;
void func_80107054(TitleCtl *h);
void func_801070D0(TitleCtl *h);
void func_80107198(TitleCtl *arg0);
void func_80107258(TitleCtl *arg0);
void func_8010729C(TitleCtl *arg0);
void func_80107320(TitleCtl *arg0);
void func_801073E0(TitleCtl *arg0);
void func_801074A8(TitleCtl *arg0);
void func_80107570(TitleCtl *arg0);
void func_801075B4(TitleCtl *h);
void func_80107660(TitleCtl *arg0);
void func_801076A4(TitleCtl *arg0);
void func_801076E8(TitleCtl *h);
void func_80107794(TitleCtl *arg0);
void func_801077D8(TitleCtl *arg0);
void func_8010781C(TitleCtl *h);
void func_801078C8(TitleCtl *arg0);
void func_8010790C(TitleCtl *arg0);
void func_80107950(TitleCtl *h);
s32 func_80107CC8(TitleCtl *c);
/* Creates two objects of the pool func_80031418 hands out: byte +0 = 1, +2 = 0x32, +3 and +4 = 0, +0xC = the index 0 or 1.
 * A full pool skips the object. */
u8 *func_80031734(void);
void func_80109E70(StgRec *arg0);
extern u32 D_80130AAC[];
void func_8010A814(ObjHdr *h);
void Stg_actor_shadow_release(StgRec *h);
extern u32 D_80130AF0[];
void func_8010B814(ObjHdr *arg0);
extern u8 D_800C4C4F;
void func_800322A8(u8 *, s32, s32);
void func_80032488(void *);
void func_8010BAD0(StgRec *arg0);
extern u32 D_80130AFC[];
void func_8010BBC0(ObjHdr *arg0);
extern u32 D_80130B08[];
void func_8002C8CC(u8 *actor, s32 flags8, s32 div64, s32 top2);
void func_80032488(void *rec);
void func_8010BD0C(StgRec *arg0);
void func_8010BE44(StgRec *arg0);
void func_8010BFA4(StgRec *arg0);
extern u32 D_80130B3C[];
void func_8010C1A8(ObjHdr *h);
extern u32 D_80098844;
extern u8 D_80130B60[];
void func_8002F9C4(u8 *, u8 *);
void func_80036478(u8 *, u8, u32);
void func_8010C1F4(StgRec *arg0);
void func_8010C644(StgRec *h);
void func_8010CE38(StgRec *arg0);
extern u32 D_801310E8[];
void Stg_near_actor_run(ObjHdr *arg0);
void Stg_near_actor_release(StgRec *arg0);
extern u32 D_80131118[];
void Stg_idle_run(StgRec *arg0);
extern u8 D_80131128[][16];
s32 func_8010FCC8(s32);
void Stg_idle_wait_start(StgRec *arg0);
s32 Stg_near_action_anim(s32);
void Stg_idle_wait(StgRec *arg0);
void Stg_idle_action_end(StgRec *arg0);
void Stg_idle_anim_wait(StgRec *arg0);
extern u32 D_80131168[];
void Stg_near_mode1_run(StgRec *arg0);
void Stg_near_mode1_begin(StgRec *arg0);
extern u8 D_801311D4[][16];
extern u8 D_80131194[];
s32 Stg_near_walk_anim(u8);
extern u8 D_801311F4[];
void Stg_near_mode1_pick(StgRec *arg0);
u8 Stg_player_in_front_box(StgRec *, s32, s32);
void Stg_near_mode1_walk(StgRec *arg0);
void Stg_near_mode1_wait(StgRec *arg0);
s32 func_80031D5C(s32, s32, s32);
void Stg_near_mode1_turn_around(StgRec *arg0);
void Stg_near_mode1_leg_end_turn(StgRec *arg0);
void Stg_near_mode1_action_start(StgRec *arg0);
void Stg_near_mode1_action_wait(StgRec *arg0);
void Stg_near_mode1_turn_home(StgRec *arg0);
void Stg_near_mode1_blocked_wait(StgRec *arg0);
void Stg_near_mode1_anim_wait(StgRec *arg0);
extern u32 D_80131204[];
void Stg_near_mode2_run(StgRec *arg0);
void Stg_near_mode2_begin(StgRec *arg0);
extern u8 D_80131230[][16];
extern u8 D_80131220[];
void Stg_near_mode2_pick(StgRec *arg0);
void Stg_near_mode2_wait(StgRec *arg0);
void Stg_near_mode2_turn_around(StgRec *arg0);
void Stg_near_mode2_blocked_wait(StgRec *arg0);
extern u32 D_80131260[];
void Stg_wander_run(StgRec *arg0);
void Stg_wander_init(StgRec *arg0);
void Stg_wander_wait(StgRec *arg0);
void Stg_wander_circle(StgRec *arg0);
void Stg_wander_turn(StgRec *arg0);
void Stg_wander_turn_away(StgRec *arg0);
extern u32 D_801312CC[];
void Stg_near_mode4_run(StgRec *arg0);
void func_80063BC8(s32, s32, s32, s32);
void Stg_near_mode4_face_begin(StgRec *arg0);
extern s8 D_800987B0[];
void Stg_near_mode4_face_track(StgRec *arg0);
void Stg_near_mode4_face_anim_wait(StgRec *arg0);
u8 Stg_near_face_skip_turn_back(StgRec *);
void Stg_near_mode4_face_end(StgRec *arg0);
extern u32 D_801312DC[];
void Stg_near_mode5_run(StgRec *arg0);
void Stg_near_mode5_face_begin(StgRec *arg0);
void Stg_near_mode5_face_track(StgRec *arg0);
void Stg_near_mode5_face_end(StgRec *arg0);
extern u32 D_801312E8[];
void Stg_near_mode6_run(StgRec *arg0);
void Stg_near_mode6_begin(StgRec *arg0);
void Stg_near_mode6_behind_wait(StgRec *arg0);
void Stg_near_mode6_behind_end(StgRec *arg0);
extern u32 D_80131300[];
void Stg_near_mode7_run(StgRec *arg0);
u32 func_8003A13C(void);
void Stg_near_mode7_request_post(StgRec *arg0);
s32 Camera_move_end_scene_restore(void);
void Stg_near_mode7_face_track(StgRec *arg0);
void Stg_near_mode7_play_wait(StgRec *arg0);
extern u8 D_800B51B9;
extern u8 D_800B51BA;
void Stg_near_mode7_face_end(StgRec *arg0);
extern u32 D_80131314[];
void Stg_near_mode8_run(StgRec *arg0);
void Stg_near_mode8_face_begin(StgRec *arg0);
void Stg_near_mode8_face_track(StgRec *arg0);
void Stg_near_mode8_face_end(StgRec *arg0);
extern u32 D_800B5334;
void Stg_near_selected_mode_set(StgRec *arg0);
s32 func_8010FCC8(s32 arg0);
extern u8 D_8013106C[];
extern u32 D_80131320[];
void func_8010FE10(ObjHdr *arg0);
extern u32 D_8013132C[];
void func_80031824(u8 *);
void func_80032304(u8 *, s32, s32);
void func_8003346C(u8 *);
void func_80051B68(u8 *, s32, s32, u32);
void func_8010FF58(StgRec *arg0);
void func_801100BC(StgRec *arg0);
void func_801100DC(StgRec *arg0);
void func_801100FC(StgRec *arg0);
extern u32 D_80131344[];
s32 func_80048E6C(u8 *);
typedef struct {
    u16 f00;
    s32 f04;
    u16 f08;
    u16 f0A;
    u16 f0C;
} StgCnt;
PS1_LAYOUT(StgCnt, 0x10);
typedef void StgFnS(StgRec *, StgRec *, StgCnt *);
void func_8011049C(StgRec *arg0, StgRec *arg1, StgCnt *arg2);
void func_801107D8(StgRec *arg0, StgRec *arg1, StgCnt *arg2);
void func_80110550(StgRec *arg0, StgRec *arg1, StgCnt *arg2);
void func_80110970(StgRec *arg0);
void func_80110A00(StgRec *arg0);
void func_80110B78(StgRec *arg0);
extern u32 D_80131364[];
void func_8002C8CC(u8 *actor, s32 flags8, s32 div64, s32 top2);
void Stg_actor_slot_run(ObjHdr *h);
void func_80111430(u8 *arg0, u8 arg1);
void func_80111450(u8 *arg0, u8 arg1);
extern u32 D_8013136C[];
void Stg_npc_rise_away_run(StgRec *arg0);
void func_80112230(StgRec *arg0);
extern u32 D_801313F8[];
void func_801143D8(StgRec *arg0);
void func_801144D4(StgRec *arg0);
void func_8011466C(StgRec *arg0);
extern u32 D_80131424[];
void func_801146EC(StgRec *arg0);
extern u32 D_80131430[];
void func_8011472C(StgRec *arg0);
extern u16 D_8013179C[];
void func_80114B8C(StgRec *arg0);
void func_80114CA0(StgRec *arg0);
void func_80115DD8(StgRec *r);
extern u32 D_801317DC[];
typedef void StgFnW(StgRec *, u32);
void Stg_leash_obj_wander(StgRec *arg0);
void Stg_leash_obj_release(StgRec *arg0);
void Stg_leash_obj_pick_wander(StgRec *arg0);
extern u32 D_801317FC[];
void func_801169F0(ObjHdr *arg0);
extern u32 D_80131808[];
void func_80116B70(StgRec *arg0);
void func_80116CD0(StgRec *arg0);
void func_80116CF0(StgRec *arg0);
extern u32 D_80131820[];
extern s32 D_80131824[3];
void func_80117130(StgRec *arg0);
s32 func_80117300(void);
extern u32 D_80131830[];
void func_80117344(ObjHdr *arg0);
extern u32 D_8013183C[];
void func_80117490(StgRec *arg0);
void func_801175C8(StgRec *arg0);
void func_801175E8(StgRec *arg0);
void func_801183FC(StgRec *arg0);
void func_80118640(StgRec *arg0);
extern u8 D_800B526D;
extern u8 D_800C4C48[];
extern u8 D_800C4C49;
extern s32 D_80131894[];
void func_80118684(StgRec *arg0);
extern u32 D_801318D8[];
void St05_run_paprika_scene(StgRec *arg0);
void func_801187DC(StgRec *arg0);
void func_80118BD0(StgRec *arg0);
void func_800322A8(u8 *arg0, s32 arg1, s32 arg2);
void func_80118D1C(StgRec *arg0);
extern u32 D_801318F4[];
s32 func_8004B414(u8 *);
typedef void St05ObjFn(u8 *, u8 *);
/* The per-step driver of a stage object (PS1-layout: the record's offsets in the code, its sub-block at +0x328). Saves the animation index +0xAC
 * to +0xAD, copies the motion block (pos2 = pos, fix2 = fix, rot2 = rot), sets the colour +0x15E to 0x4210 and the random word +0x32A, and runs
 * the kind handler D_801318F4[+8] on the record and the sub-block. Then it steps the animation: with sub-block flag 0x200 or index 1 it
 * restarts it (func_800322A8 when the index changed, else func_80032488); otherwise it continues it (func_80032304 or func_80032538), puts the
 * halfword +0x54 (or +0x58 when that is zero) into the scratchpad halfwords 0x128/0x12C and runs func_8003346C. It stores the collision flags
 * func_8004B414 returns in the sub-block (+0x18), sets +0x1C when the height func_80048E6C finds equals +0x16 and none of 0x1000 is set, and
 * starts the effect func_800341BC on +0x180. FUNCTIONAL: 14 lines differ from the target (the argument set-up of the last call is scheduled
 * differently, a register for the 9th argument; hand score 611, permuter 390 on its own context, 15 minutes). Equivalence test:
 * src/pc/functest/st05_func_80118DE0.c. */
void func_80118DE0(ObjHdr *h);
extern u8 D_80131920[];
/* The stage object record the kind handlers of func_80118DE0 work on, the fields func_80118FF8 sets (PS1-layout, offsets in the comments) and its
 * sub-block at +0x328; D_80131910 is a table of 8-byte start entries (x, y, z, f56). */
#include "stgpos.h"
#include "ovl/stganim.h"
typedef struct {
    u8 f00;        /* 0x00 */
    u8 pad01;
    u8 f02;        /* 0x02 */
    u8 pad03[0x5];
    u8 f08;        /* 0x08 */
    u8 f09;        /* 0x09 */
    u8 f0A;        /* 0x0A */
    u8 pad0B;
    s8 f0C;        /* 0x0C */
    u8 pad0D[0x7];
    StgPos pos;    /* 0x14 */
    s32 x32;       /* 0x1C */
    s32 y32;       /* 0x20 */
    s32 z32;       /* 0x24 */
    u8 pad28[0x2C];
    s16 f54;       /* 0x54 */
    u16 f56;       /* 0x56 */
    s16 f58;       /* 0x58 */
    u8 pad5A[0xA];
    s32 f64;       /* 0x64 */
    u8 pad68[0x6];
    s16 f6E;       /* 0x6E */
    u8 pad70[0x8];
    u32 f78;       /* 0x78 */
    u8 pad7C[0x30];
    u8 fAC;        /* 0xAC */
    u8 fAD;        /* 0xAD */
    u8 padAE[0x2];
    s16 fB0;       /* 0xB0 */
    s16 fB2;       /* 0xB2 */
    u8 padB4[0xA4];
    u32 f158;      /* 0x158 */
    s32 f15C;      /* 0x15C; its upper half is f15E ((s16 *)&f15C)[1], stored after it */
} St05Obj;
STATIC_ASSERT(sizeof(St05Obj) == 0x160, st05obj_size);
typedef struct {
    s16 f00;       /* 0x00 */
    u8 pad02[0x2];
    s16 f04;       /* 0x04 */
    s16 f06;       /* 0x06 */
    s16 f08;       /* 0x08 */
    u8 pad0A[0x2];
    s16 f0C;       /* 0x0C */
    u8 pad0E[0x2];
    s16 f10;       /* 0x10 */
    s16 f12;       /* 0x12 */
    s16 f14;       /* 0x14 */
    u8 pad16[0x2];
    s32 f18;       /* 0x18 */
    s32 f1C;       /* 0x1C */
    s32 f20;       /* 0x20 */
    s32 f24;       /* 0x24 */
} St05Sub;
typedef struct {
    u16 x, y, z, f56;
} St05Start;
STATIC_ASSERT(sizeof(St05Start) == 8, st05start_size);
STATIC_ASSERT(sizeof(St05Sub) == 0x28, st05sub_size);
extern St05Start D_80131910[];
/* Kind handler 0 of the stage object's step driver func_80118DE0 (D_801318F4[0]), the set-up run: o is the object record, s its sub-block at +0x328. It sets the
 * sub-block's counters, calls func_80036478 on +0x28 and the bank wrapper func_8002F9C4, and fills the record's position (+0x14, from the start entry
 * D_80131910[+0xC], 8 bytes each), its 16.16 copies (+0x1C..+0x24), the colour and the height-derived +0x6E/+0xB0/+0xB2 (the record at +0x2's byte +8, times 16).
 * FUNCTIONAL: 41 lines differ from the target (the loads of the start entry are scheduled earlier; permuter 10 minutes, best 1695 on its own context). Equivalence
 * test: src/pc/functest/st05_func_80118FF8.c. */
void func_80118FF8(u8 *rec, u8 *sub);
extern u32 D_80131900[];
/* The records func_801193C8 works on (PS1-layout, offsets in the comments): the object (position +0x14, the hit points +0x6E, their previous value +0xB2, the colour +0x15E) and its
 * sub-block (flag halfword +0, the damage word +0x20: the low 24 bits are the amount, 0x18000000 the kinds that hurt). */
typedef struct {
    u8 pad00[0x14];
    StgPos pos;   /* 0x14 */
    u8 pad1C[0x6E - 0x1C];
    u16 f6E;      /* 0x6E */
    u8 pad70[0xB2 - 0x70];
    u16 fB2;      /* 0xB2 */
    u8 padB4[0x15E - 0xB4];
    u16 f15E;     /* 0x15E */
} St05Hit;
PS1_LAYOUT(St05Hit, 0x160);
typedef struct {
    u16 flags;    /* 0x00 */
    u8 pad02[0x1E];
    u32 f20;      /* 0x20 */
} St05HitSub;
PS1_LAYOUT(St05HitSub, 0x24);
void func_801193C8(St05Hit *, St05HitSub *);
void func_8011948C(u8 *, u16 *);
s32 func_8011953C(s16, s16, u32);
void func_80119718(u8 *, u16 *);
void func_80119A90(u8 *, u16 *);
void func_80119BE0(u8 *, u16 *);
typedef void St05PhaseFn(u8 *, u16 *);
/* A stage object's per-frame handler (PS1-layout: rec byte +9 is the phase, +0xAC the animation index, +0xA7 a signed counter; s the flag halfword of the sub-block, bit 1 = set
 * up the object, 2 = restart, 4 = key 1, 0x200 = hold, 0x400 = key 2, 1 = phase change). Runs the helpers, steps the animation index (0 -> 1 or 2 on the keys, 1 -> 0, 1 or 2 when
 * +0xA7 is -1, 2 -> 3 then), runs the phase handler D_80131900[+9], and on the phase-change bit moves the phase on (0 and 2: 3 on hold else 1; 1: 3 on hold else 2; 3: the
 * counter +8 = 2 and phase 0; else only +0xA = 0) and clears the bit. */
void func_80119188(u8 *rec, u8 *sub);
s32 func_8001A050(s32, StgPos *);
/* Applies the damage word of the sub-block to the object: with a nonzero amount (low 24 bits of +0x20) and a hurting kind (0x18000000) the hit points +0x6E go down by the
 * amount (the old value to +0xB2; at or below zero the flags get bit 9 and bit 0 set, bits 1, 5, 6 and 7 cleared), the effect 0xA0 starts at the position and the colour +0x15E
 * becomes 0x7FFF; a nonzero amount of another kind starts the effect 0xA3; either way flag bit 2 is set. With a zero amount flag bit 2 is cleared. */
void func_801193C8(St05Hit *o, St05HitSub *s);
/* A stage object's timer and turn test (PS1-layout: s the flag halfword of the sub-block, +6 a signed counter; bit 0x10 = counting down, 8 = waiting for the turn): while bit 0x10 is
 * set the counter runs down by one per frame and the rest waits; at zero the bit is cleared. With bit 8 set, func_8011953C is asked about the position (x +0x14, z +0x18) and the
 * facing ((angle +0x56 + 0x200) & 0xFFF in quarters), and a non-zero answer clears the bit. */
void func_8011948C(u8 *rec, u16 *s);
/* Is the point (x, z) outside the box the object may walk in when it faces the quarter d (0..3, from func_8011948C)? Returns 1 outside, 0 inside (and for any other d). The
 * plane is cut at x = 0x200 and z = 0x1000 into three regions with their own limits (x -0x848 / 0x200..0x1A00, z 0x1000..0x20B4 / below -0x200); the quarters pick which limits
 * count. Matching: a switch per region, `if (a || b) return 1; break;` per case and one `return 0` at the end. */
s32 func_8011953C(s16 x, s16 z, u32 d);
void func_8011986C(StgRec *, u16 *);
/* A stage object's turn (PS1-layout: s the flag halfword of the sub-block, +8 a halfword counter; bit 0x80 = turning, 0x100 = turned, 0x800 = effect started; rec +0xAC the
 * animation index, f54 the turn angle, f80 a 16.16 height): the animation index 1 clears bit 0x80; while it is set the angle runs up by 0x20 to 0x200 (then bit 0x100) and the
 * counter +8 counts, func_8011986C every fourth step; when not, +8 and bit 0x100 are cleared and the angle runs down by 0x20 to 0. A height up to 0x8FFFF starts the effect 0x150
 * once (bit 0x800); above 0x240000 the bit is cleared. */
void func_80119718(u8 *rec, u16 *s);
extern s16 D_8013192C[36];
/* A stage object's sway (PS1-layout: s the flag halfword of the sub-block, +2 a halfword whose bits 4..5 are the rest frame, +0xC a signed frame counter, -1 = settling; rec f56
 * the yaw, f58 the lean): bit 0x40 / 0x20 turns the yaw by +0x20 / -0x20 (mod 0x1000) and leans it down to -0x80 / up to 0x80 in steps of 8, counter = -1; otherwise, counter -1: the
 * lean settles to 0 by 8, then the counter is the rest frame; else the lean follows the table D_8013192C[counter % 36] and the counter runs up (mod 0x8000). */
void func_80119A90(u8 *rec, u16 *s);
s32 func_80048EA4(u8 *, s32 *, s32, u32);
/* A stage object's bob toward the floor (PS1-layout: s the flag halfword of the sub-block, +0x12 / +0x14 the speeds down / up): Offset_rotate_y turns the offset (0, 0x300 with bits 0x60,
 * else 0x1800) by the yaw f56 (+0x80 with bits 0x60) into a vector, which is added to the 16.16 position (x +0x1C, z +0x24) and rounded to the halfword point `pos`; the height probe
 * func_80048EA4 (the vector D_80131920) then picks the limit -0x340 (floor at or above -0x27F) or -0x4C0, and the height pos.y (+0x16) moves toward it: down by the speed +0x12
 * (which grows by 8 up to 0x18 while moving, +0x14 reset to 8) or up by +0x14 (likewise), never past the limit; at the limit both speeds are 8. +0x20 = height << 16. The offset
 * function takes `s32` arguments (the asm passes yaw + 0x80 without narrowing it; Offset_rotate_y narrows the angle and offsets to halfwords itself); the probe's last argument is the all-ones mask 0xFFFF. */
#define SW ((StgRec *)rec)
void func_80119BE0(u8 *rec, u16 *s);
#undef SW
extern s16 D_800BBCF8[];
/* A stage object's phase-0 handler (PS1-layout: s the flag halfword of the sub-block, +4 a halfword step counter): while the flag 0x610 is clear the height pos.y (+0x16) follows the
 * sine table D_800BBCF8 (a 2-byte stride, the counter's low six bits) times 3 / 0x200 below -0x400 and the counter runs up; when it is set the height is -0x400, the counter 0 and
 * the sub-block's bit 0 is set. +0x20 = height << 16. */
void func_80119E3C(u8 *rec, u16 *s);
void func_8011A7C8(u8 *arg0, u8 *sub);
void func_8011B094(StgRec *arg0);
void func_8011B52C(StgRec *arg0);
void func_8011B8F0(StgRec *arg0);
void func_8011C9B0(StgRec *);
s32 func_8011D0E8(StgRec *, s32, s32);
void func_8011BCF4(StgRec *arg0);
void St05_step_ground_wave(StgRec *);
void func_8011BF0C(StgRec *arg0);
extern u32 D_80131A5C[];
void func_8011DDF8(ObjHdr *h);
void func_8011E704(StgRec *arg0);
void func_8011F5A0(StgRec *arg0);
extern u32 D_80131B1C[];
void func_8011EBAC(StgRec *arg0);
void func_8011EBFC(StgRec *arg0);
void func_80120120(StgRec *, StgTabRec *);
typedef void StgFnT(StgRec *, StgTabRec *);
extern u32 D_80131B9C[];
void func_80120434(StgRec *);
void func_80120348(StgRec *);
extern u8 D_80131BBC[];
void func_8011F988(StgRec *arg0, void *arg1);
void func_8011FEC8(StgRec *arg0, void *arg1);
void func_80120050(StgRec *arg0, void *arg1);
extern u32 D_80131C64[];
extern u32 D_80131C80[];
void func_801200DC(u8 *arg0, s32 arg1);
extern u8 D_80131C9C[];
extern u8 D_80131CA4[];
void func_80120268(StgRec *arg0);
extern u8 D_80131CAC[];
extern u8 D_80131CB4[];
extern u8 D_80131CBC[];
void func_80120348(StgRec *arg0);
extern u32 D_80131CDC[];
void Stg_sprite_drop_run(ObjHdr *arg0);
void func_801209F8(StgRec *arg0, StgFx *arg1);
void func_80120A38(StgRec *arg0, StgFx *arg1);
extern u32 D_80132124[];
void func_80120A68(ObjHdr *arg0);
void func_80120E74(StgRec *arg0);
void func_80120E94(StgRec *arg0);
void func_80122858(StgRec *arg0, StgFx *arg1);
void Stg_fill_position_effect_19(StgRec *arg0, StgFx *arg1);
extern u32 D_80132190[];
void func_80122E60(StgRec *arg0);
extern u32 D_801321B4[];
void func_801230E8(ObjHdr *arg0);
void func_8012354C(StgRec *arg0);
void func_80124474(StgRec *arg0);
s32 func_80124494(u8 *arg0);
s32 func_801244B8(u8 *arg0);
s32 Math_heading_xz(s32, s32, s32, s32);
extern u32 D_80132288[];
void func_80124B7C(StgRec *arg0);
void func_80124C8C(StgRec *arg0);
void func_80124E28(u8 *arg0, s16 arg1);
void func_80124E88(StgRec *arg0);
void func_801251FC(StgRec *arg0);
extern u32 D_801322A0[];
void func_80125354(StgRec *arg0);
void func_80125390(StgRec *arg0);
extern u32 D_801322A8[];
void func_801253B0(StgRec *arg0);
void func_801253EC(StgRec *arg0);
extern u32 D_801322B8[];
void func_80125600(StgRec *arg0);
extern u32 D_801322C4[];
void func_8012563C(ObjHdr *h);
extern u32 D_801323AC[];
typedef void StgFnA(StgRec *, u32);
extern u16 D_8013231C[];
extern u16 D_8013231E[];
extern u16 D_80132320[];
void func_80125724(StgRec *arg0);
void func_80125C54(StgRec *);
void func_80125C84(StgRec *);
void func_80125D5C(StgRec *arg0);
extern u8 D_801322CC[];
extern u8 D_801322CD[];
extern u8 D_801322E4[];
void func_80125E58(StgRec *arg0);
extern u32 D_801323CC[];
void func_80125FBC(StgRec *arg0);
extern u32 D_801323E4[];
void func_80125FF8(StgRec *arg0);
void func_80126034(StgRec *arg0);
void func_8012603C(StgRec *arg0);
void func_801260D0(StgRec *arg0);
void func_80039820(void);
void func_80126440(StgRec *arg0);
void func_80042314(u8 *arg0);
void func_8012649C(StgRec *arg0);
void func_80051BAC(u8 *rec);
extern u32 D_80132400[];
void Stg_dispatch_and_queue_contact(ObjHdr *h);
extern u32 D_80132408[];
void func_80127154(ObjHdr *arg0);
void func_801272A0(StgRec *arg0);
void func_801272A8(StgRec *arg0);
extern u32 D_80137618[];
void func_801272B0(ObjHdr *h);
/* The record Stg_tile_cube_init sets up (PS1-layout, offsets in the comments): +0x18 is a MATRIX whose rotation part is five words, +0x44 the PS1 address of a
 * 12-byte table entry (Model_table_entry on the model at +0x14) that receives eight colour words picked by the byte at +3. */
typedef struct {
    u8 f00;
    u8 pad01[2];
    u8 f03;
    u8 pad04[4];
    u8 f08;
    u8 pad09[3];
    s8 f0C;
    u8 pad0D[7];
    u32 f14;
    u32 m[5];
    u8 pad2C[0x40 - 0x2C];
    u32 f40;
    u32 f44;
} St05Cube;
PS1_LAYOUT(St05Cube, 0x48);
u8 *Model_table_entry(u32, u32);
#define CUBE_W(o, n, v) (*PS1_P(u32, (o)->f44 + (n)) = (v))
/* Sets up the record: bit 1 and 2 of its first byte, the bank wrapper on +3, an identity matrix turned about Y by the byte at +0xC, the colour 0x808080 at +0x40, and
 * (after the counter at +8 goes up by one) the table entry of the model at +0x14, whose words are filled with the colour pattern of kind +3 (0..3). */
void Stg_tile_cube_init(StgRec *arg0);
void Stg_tile_cube_wait_event_set(StgRec *arg0);
void func_801278C8(StgRec *arg0);
void func_801278D0(StgRec *arg0);
extern u32 D_80137644[];
void func_801278D8(ObjHdr *arg0);
void func_801279A8(StgRec *arg0);
extern u32 D_8013764C[];
void func_801279D0(ObjHdr *arg0);
extern u8 D_80137FA0[];
extern u16 D_80137FB0;
void func_80127AD0(StgRec *arg0);
void func_80127C28(StgRec *arg0);
/* The effect record func_80127C48 starts (PS1-layout, offsets in the comments): byte +1 is the effect's owner id, +8 the kind, +0x38 a position, +0x48 the word
 * func_800341BC writes its handle into. */
typedef struct {
    u8 pad0;
    u8 f01;       /* 0x01 */
    u8 pad02[6];
    u8 f08;       /* 0x08 */
    u8 pad09[0x2F];
    StgPos f38;   /* 0x38 */
    u32 f40;      /* 0x40 */
    u8 pad44[4];
    u32 f48;      /* 0x48 */
} St05Fx;
PS1_LAYOUT(St05Fx, 0x4C);
extern u32 D_80137658[];
/* Runs the kind handler D_80137658[+8] after func_80051B68(rec, 7, 0, 0), then starts the effect func_800341BC at the record's +0x38 position lowered by
 * 0x50 (a local copy), owner id +1, handle word +0x48, which it clears afterwards. */
void func_80127C48(ObjHdr *h);
typedef struct {
    u8 f00;
    u8 pad01[2];
    u8 f03;
    u8 pad04[4];
    u8 f08;
    u8 f09;
    u8 f0A;
    u8 pad0B;
    u8 f0C;
    s8 f0D;
    u8 pad0E;
    s8 f0F;
    u32 f10;      /* 0x10, the PS1 address of D_80137674 / D_801376B4 */
    u8 pad14[4];
    u32 m[8];     /* 0x18 */
    u8 pad38[6];
    s16 f3E;      /* 0x3E */
    u32 f40;      /* 0x40 */
    s32 f44;      /* 0x44 */
    u32 f48;      /* 0x48 */
    u32 f4C;      /* 0x4C */
} St05Orb;
PS1_LAYOUT(St05Orb, 0x50);
extern u8 D_80137674[];
/* The two set-ups view their StgRec parameter as the orb record through a macro, not a local (a pointer local is the other spelling). */
#define ORB ((St05Orb *)arg0)
/* Sets up the record: bit 1 and 2 of its first byte, the bank wrapper on +3, an identity matrix turned about Y by the low two bits of +3, the colour 0x808080 at +0x40, the
 * table at +0x10 and the counter +8 up by one; on stage 0x105 the flags 0x681.. of the owner in +0xD decide: the first calls func_80031A4C, the second turns bit 1 of +0xC on and
 * moves +3 on by 4, the third sets bit 0 of +0xC. */
void func_80127D08(StgRec *arg0);
u8 Stg_player_in_reach(StgRec *, StgRec *);
s32 Stg_selected_react(StgRec *);
#define W48(r) (*(s32 *)((u8 *)(r) + 0x48))
/* A stage object's hit test: when Stg_player_in_reach reports the player (D_800B51B0) in reach, Stg_selected_react may advance the state (+8); then the word at +0x48 with bit 29 set
 * sets the mode +9 = 3 and +0xA = 0 and advances +8, and with bit 31 set (a negative word) the mode +9 = 3, +0xA = 0x1E, bit 3 of +0xC and advances +8. */
void func_80127E64(StgRec *arg0);
extern u32 D_80137664[];
void func_80127F1C(StgRec *arg0);
void Stg_flag_681_set(u8 arg0, u8 arg1);
extern u32 D_80137690[];
void Stg_award_a_run(ObjHdr *arg0);
extern u8 D_801376B4[];
/* Sets up the record like func_80127D08 (bits 1 and 2 of the first byte, the bank wrapper on +3, the identity matrix turned about Y by +0xF, the colour 0x808080, the table at
 * +0x10, the counter +8 up by one), but first, when +3 is zero, moves the halfword +0x3E into the word +0x44 and clears it. */
void Stg_award_a_init(StgRec *arg0);
#undef ORB
extern u32 D_8013769C[];
/* The twin of func_80127C48 for the stage object whose kind is the byte +3: runs the handler D_8013769C[+3], then, unless the kind is 2, func_80051B68(rec, 7, 0, 0) and starts the effect
 * func_800341BC at the record's +0x38 position lowered by 0x2D (a local copy), owner id +1, handle word +0x48, which it clears afterwards. */
void Stg_award_a_update(StgRec *arg0);
void Stg_award_a_end(StgRec *arg0);
extern u32 D_801376A8[];
void Stg_award_a_state_run(StgRec *arg0);
s32 Stg_award_a_ready(StgRec *);
void Stg_award_a_part_spawn(StgRec *);
/* A stage object's state 0 of its kind-8 table: the player's grab target (D_800B5334) being this object sets mode 1 and clears +0xA; otherwise the word at +0x48 with bit 29
 * set picks mode 2 when Stg_award_a_ready says so, else Stg_award_a_part_spawn and the effect 0x13D at the position (+0x38); a negative word sets mode 0 and advances +8. */
void Stg_award_a_wait(StgRec *arg0);
void Stg_award_b_end(StgRec *arg0);
extern u32 D_80137744[];
void Stg_stage_slots_run(ObjHdr *arg0);
void func_80129DCC(StgRec *arg0);
extern u32 D_80137754[];
void func_8012A920(ObjHdr *h);
void func_8012AA30(StgRec *arg0);
extern u32 D_801378A0[];
void func_8012B078(ObjHdr *arg0);
void func_8012B298(StgRec *arg0);
void func_8012B44C(StgRec *arg0);
void func_8012B680(StgRec *arg0);
void func_8001A008(u16 arg0, s32 arg1, s32 arg2);
void func_8012B8FC(StgRec *arg0);
void func_8001D854(u8);
void func_8012BB3C(void);
extern u8 D_80098788;
extern s16 D_80098A72;
extern s16 D_800AD146;
void func_8012BBF8(StgRec *arg0);
void Cd_enqueue_4_id(u32);
void func_8012B544(StgRec *);
extern u8 D_801378BC[];
extern u8 D_801378BD[];
#ifdef NON_MATCHING
/* A 0x30-byte record of the table D_800C1BA0, indexed by the entry index f0F; only its first word (a count that stops at 3) is used here. */
typedef struct {
    u32 count;
    u8 f04[0x2C];
} StgCountRec;
PS1_LAYOUT(StgCountRec, 0x30);
extern StgCountRec D_800C1BA0[];
#endif

/* The st05 timed-trial kind (func_8012BD2C, func_8012BF74; table row f0E, entry index f0F): its word at +0x48 is a 32-bit timer, cleared
 * as one word in state 3, counted up each frame while f0D is 0 (otherwise f0D itself counts down) and compared unsigned with
 * D_801379E4[f0F].limit[count] (m7-union1 R1). */
typedef struct St05TrialRec {
    STG_REC_HEAD_PREFIX
    u8 f0F;         /* 0x0F, the entry index, read as a signed byte */
    STG_REC_010_A
    u32 timer;      /* 0x48 */
} St05TrialRec;
PS1_LAYOUT(St05TrialRec, 0x4C);
#ifndef VERSION_PC
STATIC_ASSERT(STG_OFF(St05TrialRec, timer) == 0x48, st05trialrec_off_timer);
#endif

/* Sequence step of the st05 record (state byte +0xA, table row f0E, entry index f0F as a signed byte): state 0 requests the row's first message D_801378BC[f0E * 5];
 * state 1 waits for the message window (D_80098A58 bit 0x08000000) and reads the next entry from the row (D_801378BD + f0E * 5, indexed by the window word's low byte),
 * 0xFF ends the sequence (f09 cleared, state 0, f08 counted up), else it becomes f0F and sound 9 starts; state 2 waits for D_80098A72, then func_8002EE90(0x18, 0x80)
 * and func_8012B680; state 3 starts sound 1, func_8012B544 and clears f0C, the word at +0x48 and f0D; state 4 requests message index * 4 + count + 0x4E (count
 * from D_800C1BA0) once D_80098A72 and D_80098788 are 0; state 5 requests messages 0x39 and index * 4 + count + 0x64, queues the disc job 0x2001000D, goes back to
 * state 0 and counts f09 up. States 0 to 4 advance the state in every arm (the advance is written in each arm).
 * The count is the zero word of record f0F * 3 of D_800C1B94 (three Rec16 records per entry; f0F is 0..2, the entries of D_801378BD's rows). */
void func_8012BD2C(StgRec *obj) {
    switch (obj->state) {
    case 0:
        /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
        /* NEEDED (formlint): reread `obj->f0E` x2 cached in a new local of the field's own type: 5 differing
         * lines. */
        func_80053A08(0, D_801378BC[(s8)obj->f0E * 5]);
        obj->state += 1;
        return;
    case 1:
        if (!(D_80098A58 & 0x08000000)) {
            /* the low byte is taken into a local before the row address is formed: written inside the index the compiler masks it after the adds (the original masks in the branch's delay slot) */
            /* NEEDED (formlint): mask `& 0xFF` removed: 1 differing line. */
            u32 pick = D_80098A58 & 0xFF;
            /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
            u8 *row = (s8)obj->f0E * 5 + D_801378BD;
            /* NEEDED (formlint): local `entry`: u8 -> u32: 22 differing lines, size 584 -> 580 B. */
            /* NEEDED (formlint): local `entry`: u8 -> s32: 22 differing lines, size 584 -> 580 B. */
            u8 entry = row[pick]; /* narrow: a u32 or s32 local drops the `andi` that narrows the entry before the 0xFF test (22 differing lines, 584 -> 580 B) */

            if (entry == 0xFF) {
                obj->f09 = 0;
                obj->state = 0;
                obj->f08 += 1;
                return;
            }
            obj->f0F = entry;
            func_80017C30(9);
            obj->state += 1;
        }
        return;
    case 2:
        if (D_80098A72 == 0) {
            func_8002EE90(0x18, 0x80);
            func_8012B680(obj);
            obj->state += 1;
        }
        break;
    case 3:
        func_80017C30(1);
        func_8012B544(obj);
        obj->f0C = 0;
        ((St05TrialRec *)obj)->timer = 0;
        obj->f0D = 0;
        obj->state += 1;
        break;
    case 4:
        if ((D_80098A72 == 0) && (D_80098788 == 0)) {
            {
                /* NEEDED (formlint): cast `(s8)` removed (expression): 17 differing lines, size 584 -> 588 B. */
                u32 msg = D_800C1B94[(s8)obj->f0F * 3].zero + 0x4E; /* summed first: in one expression the compiler adds index * 4 + 0x4E before the count */

                /* NEEDED (formlint): cast `(s8)` removed (expression): 21 differing lines, size 584 -> 588 B. */
                func_80053A08(0, (s8)obj->f0F * 4 + msg);
            }
            func_8001D854(0x10);
            obj->state += 1;
        }
        break;
    case 5:
        if (!(D_80098A58 & 0x08000000) && (D_80098788 == 0)) {
            func_80042314(D_800B51B0);
            func_80053A08(2, 0x39);
            {
                /* NEEDED (formlint): cast `(s8)` removed (expression): 7 differing lines, size 584 -> 588 B. */
                u32 msg = D_800C1B94[(s8)obj->f0F * 3].zero + 0x64; /* same split as in state 4 */

                /* NEEDED (formlint): cast `(s8)` removed (expression): 11 differing lines, size 584 -> 588 B. */
                func_80053A08(3, (s8)obj->f0F * 4 + msg);
            }
            Cd_enqueue_4_id(0x2001000D);
            obj->state = 0;
            obj->f09 += 1;
        }
        break;
    }
}

extern u8 D_80138018;
void func_80053AA4(s32 slot);
u8 St05_test_gate_crossed(StgRec *r);
s32 func_8012BA14(StgRec *r);
/* When f0D (signed byte) is 0 adds 1 to the word at +0x48; otherwise subtracts 1 from f0D itself (first, when f0D is a multiple of 7:
 * func_8001A050(0x169, player pos)). Then switches on St05_test_gate_crossed(record). Result 1: state = 0, f09 += 1. Result 2: func_8001A050(0x16A, player pos),
 * D_80138018 = func_8012BA14(record), f09 += 1, and state = 3 if D_80138018 is nonzero and the count of entry f0F is 3 and
 * Sce_flag_test(f0F + 0x201) is 0 (else 2); with D_80138018 0 the same test gives 5 (else 4). Result 3: func_8001A050(0x167, ...), then as 0.
 * Result 0: when the word at +0x48 is at least D_801379E4[f0F].limit[count], state = 1 and f09 += 1. Last, when f09 is 2:
 * func_80053AA4(2), func_80053AA4(3), func_8001D854(0x40).
 * The count is the zero word of record f0F * 3 of D_800C1B94 (three Rec16 records per entry; f0F is 0..2, the entries of D_801378BD's rows). */
void func_8012BF74(StgRec *obj) {
    s32 entry;
    /* NEEDED (formlint): local `count`: s8 -> s32: 22 differing lines, size 640 -> 632 B. */
    s8 count; /* stays s8 like the field f0D: widening it to s32 changes 23 lines */

    count = obj->f0D;
    if (count == 0) {
        ((St05TrialRec *)obj)->timer += 1;
    } else {
        if (count % 7 == 0) {
            func_8001A050(0x169, &((PL_WORK *)D_800B51B0)->pos);
        }
        obj->f0D -= 1;
    }
    switch (St05_test_gate_crossed(obj)) {
    case 1:
        obj->state = 0;
        obj->f09 += 1;
        break;
    case 2:
        func_8001A050(0x16A, &((PL_WORK *)D_800B51B0)->pos);
        D_80138018 = func_8012BA14(obj);
        obj->f09 += 1;
        if (D_80138018 != 0) {
            /* NEEDED (formlint): cast `(s8)` removed: 1 differing line. */
            entry = (s8)obj->f0F; /* the entry index is a signed byte (lb); without the cast it is read unsigned (lbu, 1 line) */
            if (D_800C1B94[entry * 3].zero == 3 && Sce_flag_test(entry + 0x201) == 0) {
                obj->state = 3;
            } else {
                obj->state = 2;
            }
        } else {
            /* NEEDED (formlint): cast `(s8)` removed: 1 differing line. */
            entry = (s8)obj->f0F; /* the entry index is a signed byte (lb); without the cast it is read unsigned (lbu, 1 line) */
            if (D_800C1B94[entry * 3].zero == 3 && Sce_flag_test(entry + 0x201) == 0) {
                obj->state = 5;
            } else {
                obj->state = 4;
            }
        }
        break;
    case 3:
        func_8001A050(0x167, &((PL_WORK *)D_800B51B0)->pos);
        /* fall through */
    case 0:
        /* NEEDED (formlint): cast `(s8)` removed: 1 differing line. */
        entry = (s8)obj->f0F; /* the entry index is a signed byte (lb); without the cast it is read unsigned (lbu, 1 line) */
        if (((St05TrialRec *)obj)->timer >= D_801379E4[entry].limit[D_800C1B94[entry * 3].zero]) {
            obj->state = 1;
            obj->f09 += 1;
        }
        break;
    }
    if (obj->f09 == 2) {
        func_80053AA4(2);
        func_80053AA4(3);
        func_8001D854(0x40);
    }
}

/* Sequence step of the st05 record (state byte f0B): state 0 waits for the player check func_80042238, requests message 0x32 and advances; state 1 waits for
 * the message window (D_80098A58 bit 0x08000000) and sound slot 0 to finish, then func_8012B8FC resets the record. */
s32 func_8001A0A8(s32 idx);

/* Switch on f0B: 0: when func_80042238(player) is nonzero, func_80053A08(0, 0x32) and f0B += 1; 1: when mask 0x08000000 of D_80098A58 is
 * clear and func_8001A0A8(0) is 0, calls func_8012B8FC(record). */
void St05_step_message_32(StgRec *obj) {
    switch (obj->f0B) {
    case 0:
        if (func_80042238(D_800B51B0) != 0) {
            func_80053A08(0, 0x32);
            obj->f0B += 1;
        }
        return;
    case 1:
        if (!(D_80098A58 & 0x08000000) && (func_8001A0A8(0) == 0)) {
            func_8012B8FC(obj);
        }
        return;
    }
}

/* Same step as St05_step_message_32 with message 0x34: state 0 waits for func_80042238 and requests it, state 1 waits for the message window and sound slot 0, then func_8012B8FC resets the record. */
void St05_step_message_34(StgRec *obj) {
    switch (obj->f0B) {
    case 0:
        if (func_80042238(D_800B51B0) != 0) {
            func_80053A08(0, 0x34);
            obj->f0B += 1;
        }
        return;
    case 1:
        if (!(D_80098A58 & 0x08000000) && (func_8001A0A8(0) == 0)) {
            func_8012B8FC(obj);
        }
        return;
    }
}


void func_8001E3F0(s32 which);
void func_8005C218(s32 value);
void func_8005C24C(s32 value);

void St05_set_message_value_by_count(StgRec *);

/* Sequence step of the st05 record like func_8012C6A0 (state f0B, entry index f0F as a signed byte), with message 0x35: state 0 waits for func_80042238, sets the
 * record up (St05_set_message_value_by_count), starts sound 7 and counts D_800C1BA0[index].count up to 3; state 1 jumps to state 3 when D_80138018 is 3 or more, otherwise (and once
 * the message window D_80098A58 bit 0x08000000 is free) requests message 2 after func_8005C24C(index * 3 + D_80138018); state 2 requests message index + 3;
 * state 3 waits for the window and sound slot 0, then func_8012B8FC resets the record.
 * FUNCTIONAL: reads D_800C1BA0, a view that starts 8 bytes into a Row16 element (D8, refused); the PS1 build is INCLUDE_ASM. */
#ifdef NON_MATCHING
void St05_step_message_35(StgRec *rec) {
    u32 count;

    switch (rec->f0B) {
    case 0:
        if (func_80042238(D_800B51B0) != 0) {
            St05_set_message_value_by_count(rec);
            func_8001E3F0(7);
            func_80053A08(0, 0x35);
            /* device: mid-record extern view (D8), refused */
            count = D_800C1BA0[(s8)rec->f0F].count;
            if (count < 3) {
                /* device: mid-record extern view (D8), refused */
                D_800C1BA0[(s8)rec->f0F].count = count + 1;
            }
            rec->f0B += 1;
        }
        break;
    case 1:
        if (D_80138018 < 3U) {
            if (!(D_80098A58 & 0x08000000)) {
                func_8005C24C((s8)rec->f0F * 3 + D_80138018);
                func_80053A08(0, 2);
                rec->f0B += 1;
            }
        } else {
            rec->f0B = 3;
        }
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            func_80053A08(0, (s8)rec->f0F + 3);
            rec->f0B += 1;
        }
        break;
    case 3:
        if (!(D_80098A58 & 0x08000000) && (func_8001A0A8(0) == 0)) {
            func_8012B8FC(rec);
        }
        break;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text_8012BD2C", St05_step_message_35);
#endif

/* Switch on f0B (index = f0F as a signed byte). 0: when func_80042238(player) is nonzero, calls func_8001DA8C(index + 0x201),
 * func_8005C218(D_801379E4[index].f28), func_8001E3F0(7), func_80053A08(0, 0x36) and f0B += 1. 1: when D_80138018 is below 3 and
 * mask 0x08000000 of D_80098A58 is clear: func_8005C24C(index * 3 + D_80138018), func_80053A08(0, 2), f0B += 1; when it is 3 or more, f0B = 3.
 * 2: when that mask is clear, func_80053A08(0, index + 3) and f0B += 1. 3: when the mask is clear and func_8001A0A8(0) is 0,
 * calls func_8001DA8C(index + 0x201) and func_8012B8FC(record). */
void func_8012C4F4(StgRec *obj) {
    switch (obj->f0B) {
    case 0:
        if (func_80042238(D_800B51B0) != 0) {
            /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
            func_8001DA8C((s8)obj->f0F + 0x201);
            /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
            func_8005C218(D_801379E4[(s8)obj->f0F].f28);
            func_8001E3F0(7);
            func_80053A08(0, 0x36);
            obj->f0B += 1;
        }
        break;
    case 1:
        if (D_80138018 < 3U) {
            if (!(D_80098A58 & 0x08000000)) {
                /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
                func_8005C24C((s8)obj->f0F * 3 + D_80138018);
                func_80053A08(0, 2);
                obj->f0B += 1;
            }
        } else {
            obj->f0B = 3;
        }
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
            func_80053A08(0, (s8)obj->f0F + 3);
            obj->f0B += 1;
        }
        break;
    case 3:
        if (!(D_80098A58 & 0x08000000) && (func_8001A0A8(0) == 0)) {
            /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
            func_8001DA8C((s8)obj->f0F + 0x201);
            func_8012B8FC(obj);
        }
        break;
    }
}

/* Sequence step of the st05 record like func_8012C830 (state f0B, entry index f0F as a signed byte): state 0 waits for func_80042238, sets the record up
 * (St05_set_message_value_by_count), starts sound 7 and message 0x37 and counts D_800C1BA0[index].count up to 3; states 1 and 2 request message 2 (after func_8005C24C(index * 3 + D_80138018))
 * and message index + 3 once the window (D_80098A58 bit 0x08000000) is free; state 3 waits for the window and sound slot 0, then func_8012B8FC resets the record.
 * The request and the advance of f0B are written in every arm (cc1 merges the tails).
 * The count is the zero word of record f0F * 3 of D_800C1B94 (three Rec16 records per entry; f0F is 0..2, the entries of D_801378BD's rows). */
void func_8012C6A0(StgRec *obj) {
    u32 count;

    switch (obj->f0B) {
    case 0:
        if (func_80042238(D_800B51B0) != 0) {
            St05_set_message_value_by_count(obj);
            func_8001E3F0(7);
            func_80053A08(0, 0x37);
            /* NEEDED (formlint): cast `(s8)` removed (expression): 23 differing lines, size 400 -> 420 B. */
            count = D_800C1B94[(s8)obj->f0F * 3].zero;
            if (count < 3) {
                /* NEEDED (formlint): cast `(s8)` removed (expression): 25 differing lines, size 400 -> 416 B. */
                D_800C1B94[(s8)obj->f0F * 3].zero = count + 1;
            }
            obj->f0B += 1;
        }
        break;
    case 1:
        if (!(D_80098A58 & 0x08000000)) {
            /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
            func_8005C24C((s8)obj->f0F * 3 + D_80138018);
            func_80053A08(0, 2);
            obj->f0B += 1;
        }
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
            func_80053A08(0, (s8)obj->f0F + 3);
            obj->f0B += 1;
        }
        break;
    case 3:
        if (!(D_80098A58 & 0x08000000) && (func_8001A0A8(0) == 0)) {
            func_8012B8FC(obj);
        }
        break;
    }
}


/* Sequence step of the st05 record (state byte f0B, entry index f0F as a signed byte): state 0 waits for func_80042238, sets flag 0x201 + index, starts
 * the table entry D_801379E4[index].f28 and sound 7, requests message 0x4D; state 1 waits for the message window (D_80098A58 bit 0x08000000), requests
 * message 2 after func_8005C24C(index * 3 + D_80138018); state 2 requests message index + 3 once the window is free; each advances f0B (the request and the
 * advance are written in every arm: a shared tail goto is what m2c made, cc1 merges the tails itself). State 3 waits for the window and sound slot 0, then func_8012B8FC resets the record. */
void func_8012C830(StgRec *obj) {
    switch (obj->f0B) {
    case 0:
        if (func_80042238(D_800B51B0) != 0) {
            /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
            func_8001DA8C((s8)obj->f0F + 0x201);
            /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
            func_8005C218(D_801379E4[(s8)obj->f0F].f28); /* u8 table byte, widened by the s32 parameter */
            func_8001E3F0(7);
            func_80053A08(0, 0x4D);
            obj->f0B += 1;
        }
        break;
    case 1:
        if (!(D_80098A58 & 0x08000000)) {
            /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
            func_8005C24C((s8)obj->f0F * 3 + D_80138018);
            func_80053A08(0, 2);
            obj->f0B += 1;
        }
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
            func_80053A08(0, (s8)obj->f0F + 3);
            obj->f0B += 1;
        }
        break;
    case 3:
        if (!(D_80098A58 & 0x08000000) && (func_8001A0A8(0) == 0)) {
            func_8012B8FC(obj);
        }
        break;
    }
}

extern u32 D_80137A80[];

/* Runs the state handler of a stage record: calls the function that the table D_80137A80 holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void func_8012C9B0(StgRec *obj) {
    PS1_FN(StgFn, D_80137A80[obj->state])(obj);
}

void func_8005C230(s32);
extern u32 D_80137A98[];

/* Calls the function in D_80137A98 at index f09 with the record, then func_8005C230 with the word at f48. */
void func_8012C9EC(StgRec *obj) {
    PS1_FN(StgFn, D_80137A98[obj->f09])(obj);
    func_8005C230(*(s32 *)&obj->f48); /* PS1-layout */
}

extern s8 D_800C1B88;
extern u8 D_800C356E;
extern u8 D_800C356F;

/* Sequence step of an st05 record (state byte f09): state 0 requests message 0x38; state 1 waits for the message window (D_80098A58 bit 0x08000000), then
 * fills the request block D_800C3560..D_800C3571 (mode D_800C356C = 1); state 2, once that mode has reached 2, steps it to 3, sets D_800AD146 and the
 * flags 0x7E0 and 0x200, D_800C1B88 = 1, then calls func_80042314 on the player and func_80031A4C on the record. */
void func_8012CA40(StgRec *obj) {
    switch (obj->f09) {
    case 0:
        func_80053A08(0, 0x38);
        obj->f09 += 1;
        return;
    case 1:
        if (!(D_80098A58 & 0x08000000)) {
            D_800C356C = 1; /* the request block in the order func_80106524 (st05) fills it too */
            D_800C356E = 8;
            D_800C356F = 2;
            D_800C3560 = 0x35F;
            D_800C3562 = -0x41;
            D_800C3564 = 0x160;
            D_800C356A = 0xC00;
            D_800C356D[0] = 0;
            D_800C3571 = 0xA;
            D_800C3570 = 2;
            obj->f09 += 1;
        }
        return;
    case 2:
        if (D_800C356C == 2) {
            D_800C356C++;
            D_800AD146 = 0x7F;
            func_8001DCD0(0x7E0);
            func_8001DCD0(0x200);
            D_800C1B88 = 1;
            func_80042314(D_800B51B0);
            func_80031A4C((u8 *)obj);
        }
        break;
    }
}

typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */

extern u32 D_80137AA4[];

/* Calls the function in D_80137AA4 at index f08 with the record, then copies 8 bytes from D_800B51DC to offset 0x14 of the record. */
void func_8012CBA8(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    PS1_FN(StgFn, D_80137AA4[obj->f08])(obj);
    /* PS1-layout: record views use the explicit byte offsets below. */
    *(Bytes8 *)((u8 *)obj + 0x14) = *(Bytes8 *)D_800B51DC;
}

extern u32 D_80137AB0[];
extern u32 D_80137AC0[];

/* Calls the function at index f03 of D_80137AB0 when f0D is 0, otherwise of D_80137AC0, with the record. */
void func_8012CC18(ObjHdr *h) {
    if (((StgRec *)h)->f0D == 0) {
        PS1_FN(StgFn, D_80137AB0[((StgRec *)h)->f03])((StgRec *)h);
    } else {
        PS1_FN(StgFn, D_80137AC0[((StgRec *)h)->f03])((StgRec *)h);
    }
}

/* The effect-record steps below are entries of the tables D_80137AB0/C0 (called as StgFn, taking a StgRec); the record is an effect record (StgFx). */
#define FX(r) ((StgFx *)(r))

/* Step of a short-lived spark effect record (called by the pool dispatcher func_800172F4 once a frame): every 4th count of its age (f09 below 7) it takes a free record
 * (func_80031618) and copies its position words, colour (f0C) and owner bytes into it as a kind-3 trail record living 8 frames (f0E) with the fixed colour words
 * 0x3D48004E / 0x2E404040, a start brightness of 0x20 and a size of 1 or 2; the age advances by 0 or 1 a frame, and at 7 the record frees itself (func_80031988). */
void func_8012CC84(StgRec *rec) {
    StgFx *child;
    u32 age = FX(rec)->f09; /* frames the record has lived (f09) */

    if (age < 7) {
        if ((age & 3) == 0) {
            child = (StgFx *)func_80031618();
            if (child != NULL) {
                child->kind = 3;
                child->f2 = FX(rec)->f2;
                child->f3 = FX(rec)->f3;
                child->f0C = FX(rec)->f0C;
                child->f0D = 1;
                child->f0E = 8;
                child->f20 = FX(rec)->f20;
                child->f1C = FX(rec)->f1C;
                child->f1E = FX(rec)->f1E;
                child->f14 = 0x3D48004E;
                child->f18 = 0x2E404040;
                child->f22 = 0x20;
                child->f23 = 0;
                child->f24 = (rand() & 1) + 1;
            }
        }
        FX(rec)->f09 += rand() & 1;
    } else {
        func_80031988((u8 *)rec);
    }
}

/* A third spark step with a life count (f0E, a signed byte of frames left; an odd/even count picks the drift): while it is above 0, every 3rd count the brightness f22 (below 0x80) rises by 0x20;
 * the position words f1C and f20 each drift by a random 0 or 1, f1E falls by 1 or 2 (the count's parity) plus a random 0 or 1, and on an even count the size f24 grows by 1; the word f18 steps by -0x20202
 * and the count falls by 1. At 0 or below the record frees itself (func_80031988). */
void func_8012CD7C(StgRec *rec) {
    s8 life = FX(rec)->f0E; /* signed byte local: an s32 gives 300 B (9 differing lines) instead of 316 B */

    if (life > 0) {
        if (life % 3 == 0 && FX(rec)->f22 < 0x80) {
            FX(rec)->f22 += 0x20;
        }
        FX(rec)->f1C += rand() & 1;
        FX(rec)->f20 += rand() & 1;
        if ((FX(rec)->f0E & 1) == 0) {
            FX(rec)->f1E -= 2 + (rand() & 1);
        } else {
            FX(rec)->f1E -= 1 + (rand() & 1);
        }
        if ((FX(rec)->f0E & 1) == 0) {
            FX(rec)->f24 += 1;
        }
        FX(rec)->f18 += 0xFFFDFDFE;
        FX(rec)->f0E--;
    } else {
        func_80031988((u8 *)rec);
    }
}

/* The same step with a longer life (age below 0x30, a trail record every 16th count): the new kind-3 record lives 0x10 frames, its position is the parent's plus a random
 * 0..3 on each axis, its size is 2 or 3, and the age advances by 0..3 a frame. */
void func_8012CEB8(StgRec *rec) {
    StgFx *child;
    s32 r;
    u32 age = FX(rec)->f09; /* frames the record has lived (f09) */

    if (age < 0x30) {
        if ((age & 0xF) == 0) {
            child = (StgFx *)func_80031618();
            if (child != NULL) {
                child->kind = 3;
                child->f2 = FX(rec)->f2;
                child->f3 = FX(rec)->f3;
                child->f0C = FX(rec)->f0C;
                child->f0D = 1;
                child->f0E = 0x10;
                child->f20 = FX(rec)->f20 + (rand() & 3);
                child->f1C = FX(rec)->f1C + (rand() & 3);
                r = rand();
                child->f1E = FX(rec)->f1E + (r & 3);
                child->f14 = 0x3D48004E;
                child->f18 = 0x2E404040;
                child->f22 = 0x20;
                child->f23 = 0;
                child->f24 = (rand() & 1) + 2;
            }
        }
        FX(rec)->f09 += rand() & 3;
    } else {
        func_80031988((u8 *)rec);
    }
}

/* Step of a kind-3 trail record: f0E is its remaining life in frames. While it is above 0, every frame the position words f1C and f20 drift by a random 0 or 1 and f1E falls by
 * 1 or 2 plus a random 0 or 1 (2 on even lives, 1 on odd); on every 6th life (life % 6 == 0) the brightness f22 first grows by 0x20 while it is below 0x80; the size f24 grows on
 * even lives, the colour word f18 goes darker by 0x20202 and the life counts down. At 0 the record frees itself (func_80031988). */
void func_8012CFDC(StgRec *rec) {
    s8 life = FX(rec)->f0E; /* signed byte: the sign test and the `% 6` narrow to a byte in the original (s32 gives 304 B) */

    if (life > 0) {
        if (life % 6 == 0 && FX(rec)->f22 < 0x80) {
            FX(rec)->f22 += 0x20;
        }
        FX(rec)->f1C += rand() & 1;
        FX(rec)->f20 += rand() & 1;
        if ((FX(rec)->f0E & 1) == 0) {
            FX(rec)->f1E += -2 - (rand() & 1);
        } else {
            FX(rec)->f1E += -1 - (rand() & 1);
        }
        if ((FX(rec)->f0E & 1) == 0) {
            FX(rec)->f24 += 1;
        }
        FX(rec)->f18 += -0x20202;
        FX(rec)->f0E--;
    } else {
        func_80031988((u8 *)rec);
    }
}
#undef FX

/* The same function as st08's func_80111248 (identical asm: tools/families.py). */
/* When f0F enables the source update, advances f09 and uses mask 0x07 of that
 * counter to gate kind 3 allocation through func_80031618. Copies source fields
 * into the new effect and varies its position, lifetime and size. */
void func_8012D11C(StgRec *rec) {
    StgFx *source = (StgFx *)rec;
    StgFx *child;

    if (source->f0F == 1) {
        if (!(source->f09 & 7)) {
            child = (StgFx *)func_80031618();
            if (child != NULL) {
                child->kind = 3;
                child->f2 = source->f2;
                child->f3 = source->f3;
                child->f0C = source->f0C; /* f0C copied before the f0D store: store order kept for the match */
                child->f0D = 1;
                child->f0E = 0x40 - (rand() & 0xF);
                child->f0F = source->f0F;
                child->f1C = source->f1C - (rand() & 0x7F);
                child->f20 = source->f20 - (rand() & 0x7F);
                child->f1E = source->f1E; /* f1E before f14/f18: store order kept for the match */
                child->f14 = 0x3D48004E;
                child->f18 = 0x2E404040;
                child->f22 = 0x20;
                child->f23 = 0;
                child->f24 = (rand() & 0x3F) + 0xDC;
            }
        }
        source->f09 += rand() & 3;
    }
}

/* Step of a sinking kind-3 trail record (called through the tables D_80137AB0/C0 as a StgFn): f0E is its remaining life in frames. While it is above 0, every frame the
 * position words f1C and f20 each fall by a random 0..7, f1E falls by 10 plus a random 0..7, the size f24 grows by 2, the colour word f18 goes darker by 0x10101 and the
 * life counts down. At 0 the record frees itself (func_80031988). */
void func_8012D244(StgRec *rec) {
    StgFx *fx = (StgFx *)rec;
    s8 life = fx->f0E; /* signed byte local: the original tests the life with a signed byte load (lb); an s32 local changes 1 line (lbu) */

    if (life > 0) {
        fx->f1C -= rand() & 7;
        fx->f20 -= rand() & 7;
        fx->f1E -= 10 + (rand() & 7);
        fx->f0E--;
        fx->f24 += 2;
        fx->f18 += -0x10101;
    } else {
        func_80031988((u8 *)rec);
    }
}

/* Step of a kind-3 trail spawner: f09 is its age. Below 7, every 4th age it takes a record from the pool (func_80031618) and fills it as a kind-3 trail record
 * (colour words f14/f18, brightness f22 = 0x20, size f24 = 0xA0 + a random 0..31) at its own position, with the life f0E lowered by a random 0..15 and the positions f1C/f20 by a
 * random 0..63; the age then grows by a random 0 or 1. From age 7 the spawner frees itself (func_80031988). */
void func_8012D2F4(StgRec *obj) {
    StgFx *fx; /* every use of obj is cast: a StgFx * local copy of it lands in s2 (308 B, 17 differing lines) */

    if (((StgFx *)obj)->f09 < 7U) {
        if (!(((StgFx *)obj)->f09 & 3)) {
            fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                fx->kind = 3;
                fx->f2 = ((StgFx *)obj)->f2;
                fx->f3 = ((StgFx *)obj)->f3;
                fx->f0C = ((StgFx *)obj)->f0C; /* f0C copied before the f0D store: store order kept for the match */
                fx->f0D = 1;
                fx->f0E = ((StgFx *)obj)->f0E - (rand() & 0xF);
                fx->f0F = ((StgFx *)obj)->f0F;
                fx->f1C = ((StgFx *)obj)->f1C - (rand() & 0x3F);
                fx->f20 = ((StgFx *)obj)->f20 - (rand() & 0x3F);
                fx->f1E = ((StgFx *)obj)->f1E;
                fx->f14 = 0x3D48004E;
                fx->f18 = 0x2E404040;
                fx->f22 = 0x20;
                fx->f23 = 0;
                fx->f24 = (rand() & 0x1F) + 0xA0;
            }
        }
        ((StgFx *)obj)->f09 += rand() & 1;
        return;
    }
    func_80031988((u8 *)obj);
}

/* The same function as st08's func_8011154C (identical asm: tools/families.py). */
/* Steps a live effect by moving it with random offsets, increasing its size, adjusting
 * its packed colour and counting down its signed lifetime. Calls func_80031988
 * when its lifetime is nonpositive. */
void func_8012D420(StgRec *obj) {
    if (*(s8 *)&((StgFx *)obj)->f0E > 0) {
        ((StgFx *)obj)->f1C = ((StgFx *)obj)->f1C - (rand() & 3);
        ((StgFx *)obj)->f20 = ((StgFx *)obj)->f20 - (rand() & 3);
        ((StgFx *)obj)->f1E = ((StgFx *)obj)->f1E - (((StgFx *)obj)->f0F + (rand() & 3));
        ((StgFx *)obj)->f0E--;
        ((StgFx *)obj)->f24 += 2;
        ((StgFx *)obj)->f18 += 0xFFFEFEFF;
        return;
    }
    func_80031988((u8 *)obj);
}

extern u32 D_80137D98[];

/* The animation record's per-frame step: its state table holds Stg_anim_start (0) and Stg_anim_update (1).
 * Runs the state handler of a stage record: calls the function that the table D_80137D98 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void Stg_anim_run(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_80137D98[obj->f08])(obj);
}

extern u32 D_80137C88[];
extern u8 D_800AD168[]; /* main's image-word table */
s32 Stg_anim_advance(StgAnim *a);
void func_800319F4(u8 *);

/* State 0 of the animation slot (entry 0 of D_80137D98, which Stg_anim_run dispatches on f08): starts the script D_80137C88[script_id] (it is both the first and the current entry),
 * shows the first entry's frame for its ticks, steps once with Stg_anim_advance (the slot is released when the script is already over) and switches to state 1 (Stg_anim_update).
 * MATCHING; the order below is the one cc1 reloads script in (a read of script placed before the cur_image store was folded into the register). */
void Stg_anim_start(StgRec *obj) {
    StgAnim *a = (StgAnim *)obj;
    StgAnimCmd *first;
    u32 script;
    s32 ticks;

    script = D_80137C88[obj->f03];
    a->entry = script;
    a->script = script;
    ticks = PS1_P(StgAnimCmd, a->entry)->dur;
    a->ticks_shown = 0;
    a->entry_ticks = ticks;
    first = PS1_P(StgAnimCmd, a->script);
    a->cur_image = PS1_A(D_800AD168) + (first->lo + ((u32)first->hi << 8)) * 2;
    if (Stg_anim_advance(a)) {
        func_800319F4((u8 *)a);
    }
    obj->f08 = 1;
}

void Stg_anim_palette_step(StgAnim *);
/* State 1 of the animation record (after Stg_anim_start): ticks, Stg_anim_advance at the end of an entry, the palette step.
 * Adds 1 to f0D; when f0C is below f0D (both as signed bytes) calls Stg_anim_advance on the record and, if it returns nonzero,
 * func_800319F4(record). Stg_anim_palette_step(record) is called in every case. */
void Stg_anim_update(StgRec *rec) {
    rec->f0D++;
    if (rec->f0C < rec->f0D) {
        if (Stg_anim_advance((StgAnim *)rec)) {
            func_800319F4((u8 *)rec);
        }
    }
    Stg_anim_palette_step((StgAnim *)rec);
}

extern u16 D_80137CF4[];
extern u16 D_80137CF6[];
extern u16 D_80137CF8[];

/* The palette step of an animation slot (called by Stg_anim_update after the tick): the table entry D_80137CF4[script_id * 3] is three halfwords: the first word of the image-word table D_800AD168 to
 * write, how many words, and the mode. Mode nonzero: each of the words is blended per 5-bit colour channel from the word at prev_image towards the word at cur_image by ticks_shown / entry_ticks (integer division towards
 * zero), with bit 15 set. Mode 0: on the first tick of the entry (ticks_shown is 0) the words at prev_image are copied there, count / 16 blocks of 32 bytes (func_800176DC). A zero entry_ticks traps (break 7) in the asm; the game never gives one. */
void Stg_anim_palette_step(StgAnim *a) {
    /* unused frame slot shared with the sibling Stg_anim_palette_step functions (st00 text_80118B1C.c and the others): the same 48 B frame,
     * ra saved at sp+40 and nothing else live in it, so the original frame is 0x10 bytes larger than the live locals need (kept for the match) */
    s32 pad[4];
    s32 base = D_80137CF4[a->script_id * 3];
    s32 fade = D_80137CF8[a->script_id * 3];
    s32 n = D_80137CF6[a->script_id * 3];
    if (fade != 0) {
        s32 i;
        for (i = 0; i < n; i++) {
            s32 t = a->ticks_shown; /* read in the loop, as in the st00 sibling */
            s32 p = PS1_P(u16, a->prev_image)[i];
            s32 q = PS1_P(u16, a->cur_image)[i];
            s32 r = p & 0x1F;
            s32 g = (p & 0x3E0) >> 5;
            s32 bl = (p & 0x7C00) >> 10;
            s32 d = a->entry_ticks;
            r += (((q & 0x1F) - r) * t) / d;
            g += (((((q & 0x3E0) >> 5)) - g) * t) / d;
            bl += (((((q & 0x7C00) >> 10)) - bl) * t) / d;
            /* shifted as u32 (the interpolated channel can go negative, and a signed << of that is UB); the (s32) on the green term keeps the ~0x7FFF OR signed, as in st00 */
            *(u16 *)(D_800AD168 + (base + i) * 2) = r | ((s32)((u32)g << 5) | ~0x7FFF) | ((u32)bl << 10);
        }
        return;
    }
    if (a->ticks_shown == 0) {
        func_800176DC(PS1_P(u8, a->prev_image), D_800AD168 + base * 2, n / 16);
    }
}

/* Moves the animation record to its next command (called by Stg_anim_update); -1 when the list has ended.
 * Steps the animation entry: prev_image = cur_image, then by the control byte of the current entry: -1 returns -1 when entry_ticks equals
 * ticks_shown (nothing else is changed); another negative value sets entry to script + (ctl & 0x7F) * 4; a value >= 0 adds 4 to entry. Otherwise
 * it loads entry_ticks from the new entry's duration, clears ticks_shown, sets cur_image from the entry's frame index and returns 0. */
s32 Stg_anim_advance(StgAnim *a) {
    StgAnimCmd *c;
    s8 ctl; /* s8: an s32 gives 9 differing lines (180 -> 172 B) */
    c = PS1_P(StgAnimCmd, a->entry);
    a->prev_image = a->cur_image;
    ctl = c->ctl;
    if (ctl < 0) {
        if (ctl == -1) {
            if (a->entry_ticks == a->ticks_shown) {
                return -1;
            }
        } else {
            a->entry = a->script + (ctl & 0x7F) * 4;
        }
    } else {
        a->entry = a->entry + 4;
    }
    c = PS1_P(StgAnimCmd, a->entry);
    a->entry_ticks = c->dur;
    a->ticks_shown = 0;
    a->cur_image = PS1_A(D_800AD168) + (c->lo + ((u32)c->hi << 8)) * 2;
    return 0;
}
