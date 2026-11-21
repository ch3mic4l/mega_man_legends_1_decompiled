/* DATA-OK: code, not data. The hex literals are record field offsets, masks, limits and flag values; the unit passed the hygiene check's 1024-literal limit
 * as more of its functions became C (the swarm run and lane 3 together). */
#include "common.h"
#include "nearobj.h"
#include "movecheck.h"
#include "actoranim.h"
#include "memmap.h"
#include "mojislot.h"
#include "objhdr.h"
#include "ovl/stgrec.h"
#include "ovl/stgcount.h"
#include "ovl/st05obj.h"
#include "ovl/titlectl.h"
#include "plwork.h"
#include "stagedata.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "playerpos.h"
#include "bearing.h"
#include "psyq/libc.h"
#include "psyq/libgpu.h"
#include "scene.h"
#include "stgreq_ids.h"
#include "actorhelpers.h"
#include "actorhit.h"
#include "stage_id.h"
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
void func_80106E38(TitleCtl *c);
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
extern u8 D_8013227C[];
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
void func_801116F0(StgRec *arg0);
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
void func_801186FC(StgRec *arg0);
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
#include "stgqueue.h"
#include "gamehelpers.h"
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
u8 *func_80031618(void);
void func_80047148(void *rec, void *pos);
/* A stage object's phase handler with its own state byte (rec +0xA; PS1-layout: s the flag halfword of the sub-block, +4 a halfword countdown, +0xA a frame counter, +0x16 the
 * height step, the words +0x18 / +0x1C two hit fields). State 0 starts the effect 0xA1 (a kind-5 record 0x41 at the position), arms the countdown (0x78), sets flag bit 2 and picks
 * state 1 or 2 by func_8011953C at the point 0x3C00 ahead (the facing in quarters). State 1 turns by 0x20 and moves 0xC0; with the point inside, the countdown is re-armed, flag
 * bit 3 set and the state moves on. State 2 moves 0x100; with the point inside and the floor probe func_80048EA4 at or above -0x27F, flag 0x400 and the next state; with the point
 * outside it turns and moves 0xC0. In states 1 and 2 the countdown runs down and at zero the state is 4. State 3 adds the step to the height (8, 0xC at frame 30, 0x10 at 50),
 * moving while the frame counter is below 0x3C, until the height reaches -0xBF or a hit field fires. State 4 keeps adding it, spawns a companion record (func_80031418) and calls
 * func_80047148 at count 4, the effect 0xA1 (a kind-5 record 0x42 at a random point near the position) every fourth count, and moves on after count 9. State 5 sets flag
 * bit 0. Below state 4 an effect record (kind 1, 0xB) is spawned at the position each frame. */
#define SW ((StgRec *)rec)
void func_8011A194(u8 *rec, u16 *s) {
    s32 off[4];
    s16 pos[4];
    StgFx *fx;
    StgRec *n;

    switch (SW->state) {
    case 0:
        fx = (StgFx *)func_80031618();
        if (fx != NULL) {
            fx->kind = 5;
            fx->f2 = 0x80;
            fx->f3 = 0x41;
            fx->f38 = SW->pos;
        }
        func_8001A050(0xA1, &SW->pos);
        s[2] = 0x78;
        s[11] = 8;
        s[5] = 0;
        s[0] |= 4;
        Offset_rotate_y(off, SW->f56, 0x3C00, 0, 0);
        off[0] += SW->f1C;
        off[2] += SW->f24;
        func_80030150(off, pos);
        SW->state = func_8011953C(pos[0], pos[2], ((SW->f56 + 0x200) & 0xFFF) / 0x400) ? 1 : 2;
        break;
    case 1:
        SW->f56 = (SW->f56 + 0x20) & 0xFFF;
        func_8002FEA4(rec, 0xC0, 0, 0);
        Offset_rotate_y(off, SW->f56, 0x3C00, 0, 0);
        off[0] += SW->f1C;
        off[2] += SW->f24;
        func_80030150(off, pos);
        if (func_8011953C(pos[0], pos[2], ((SW->f56 + 0x200) & 0xFFF) / 0x400) == 0) {
            s[2] = 0x78;
            s[0] |= 8;
            SW->state++;
        } else if ((s16)s[2] <= 0) {
            s[2] = 0;
            SW->state = 4;
        } else {
            s[2]--;
        }
        break;
    case 2:
        func_8002FEA4(rec, 0x100, 0, 0);
        Offset_rotate_y(off, SW->f56, 0x3C00, 0, 0);
        off[0] += SW->f1C;
        off[2] += SW->f24;
        func_80030150(off, pos);
        if (func_8011953C(pos[0], pos[2], ((SW->f56 + 0x200) & 0xFFF) / 0x400) == 0) {
            if (func_80048EA4((u8 *)pos, (s32 *)D_80131920, 0, 0xFFFF) >= -0x27F) {
                s[5] = 0;
                s[0] |= 0x400;
                SW->state++;
                break;
            }
        } else {
            SW->f56 = (SW->f56 + 0x20) & 0xFFF;
            func_8002FEA4(rec, 0xC0, 0, 0);
        }
        if ((s16)s[2] <= 0) {
            s[2] = 0;
            SW->state = 4;
        } else {
            s[2]--;
        }
        break;
    case 3:
        if ((s16)s[5] == 10) {
            s[11] = 8;
        }
        if ((s16)s[5] == 30) {
            s[11] = 0xC;
        } else if ((s16)s[5] == 50) {
            s[11] = 0x10;
        }
        if ((s16)s[5] < 0x3C) {
            func_8002FEA4(rec, 0x100, 0, 0);
        }
        SW->pos.y += s[11];
        SW->f20 = (u32)(s32)SW->pos.y << 16;
        if (SW->pos.y >= -0xBF || (*(u32 *)&s[12] & 0x1000) || *(s32 *)&s[14] == 1) { /* PS1-layout: the words +0x18 and +0x1C */
            s[2] = 0;
            SW->state++;
        }
        break;
    case 4:
        SW->pos.y += s[11];
        SW->f20 = (u32)(s32)SW->pos.y << 16;
        if ((s16)s[2] == 4) {
            SW->f00 &= 0xFD;
            n = (StgRec *)func_80031418();
            if (n != NULL) {
                n->f00 = 1;
                n->f02 = 0;
                n->f04 = 1;
                n->f03 = 1;
                *(u32 *)((u8 *)n + 0x8) = 0; /* PS1-layout: a word over f08 and f09 and the halfword at +0xA */
                *(u32 *)((u8 *)n + 0xC) = 0; /* PS1-layout */
                n->pos = SW->pos;
                n->f20 -= 0xC8; /* the original adjusts the word and overwrites it below */
                n->f1C = (u32)(s32)n->pos.x << 16;
                n->f20 = (u32)(s32)n->pos.y << 16;
                n->f24 = (u32)(s32)n->pos.z << 16;
                ((StgMove *)n)->rot = ((StgMove *)rec)->rot;
                func_8002FEA4((u8 *)n, -0x300, -0x400, 0);
            }
            func_80047148(rec, &SW->pos);
        }
        if (!(s[2] & 3)) {
            fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                fx->kind = 5;
                fx->f2 = 0x80;
                fx->f3 = 0x42;
                fx->f38.x = SW->pos.x + (rand() & 0x3F);
                fx->f38.y = SW->pos.y + (rand() & 0x3F);
                fx->f38.z = SW->pos.z + (rand() & 0x3F);
            }
            /* the original calls this unconditionally: with no effect allocated fx is 0 and the position read is low RAM at +0x38, which the PC maps explicitly */
            func_8001A050(0xA1, &PS1_P_LOW(StgFx, PS1_A(fx))->f38);
        }
        if ((s16)s[2] == 9) {
            SW->state++;
        } else {
            s[2]++;
        }
        break;
    case 5:
        s[0] |= 1;
        break;
    }
    if (SW->state < 4) {
        fx = (StgFx *)func_80031618();
        if (fx != NULL) {
            fx->kind = 1;
            fx->f2 = 0xB;
            fx->f3 = 3;
            fx->f0E = 0x14;
            fx->f0C = 0;
            fx->f0D = 0;
            fx->f0F = 8;
            fx->f1C = SW->pos.x;
            fx->f1E = SW->pos.y;
            fx->f20 = SW->pos.z;
            fx->f09 = s[1] & 0xF;
        }
    }
    s[5]++;
}
#undef SW

/* Calls func_80031824 with the record. */
void func_8011A7C8(u8 *record_bytes, u8 *sub) {
    func_80031824(record_bytes);
}

extern u32 D_80131974[];

/* Sets the halfword f15E to 0x4210; with the flag 0x02 of f00 set it calls func_8002C8CC(rec, 0x30, 0x200, 0). Runs the handler D_80131974[f08] on the record, then calls
 * func_80051B68(rec, 3, -1, 0) when the byte f09 is not 0, else func_80051B68(rec, 1, -1, 0). */
void func_8011A7E8(ObjHdr *h) {
    ((StgRec *)h)->f15E = 0x4210;
    if (((StgRec *)h)->f00 & 2) {
        func_8002C8CC((u8 *)h, 0x30, 0x200, 0);
    }
    PS1_FN(StgFn, D_80131974[((StgRec *)h)->f08])((StgRec *)h);
    /* Matching form: keep one call per arm; a shared call with a conditional argument changes codegen. */
    if (((StgRec *)h)->f09 != 0) {
        func_80051B68((u8 *)h, 3, -1, 0);
    } else {
        func_80051B68((u8 *)h, 1, -1, 0);
    }
}

/* Initializes the record. Sets the flag 0x02 of f00, calls func_8002F9C4(rec, NULL), sets f158, f15C and f15E, clears the fields f54, f58, f78, f10, f44, f46, f48, f4C, f4E, f50 and
 * f09, copies the position into the fixed words f1C/f20/f24 (<< 16) and into the second position pos2, f54/f56/f58 into rot2 and the three fixed words into fix2. Then it calls
 * func_800322A8(rec, f0E, 0), clears f0D and adds 1 to f08. */
void func_8011A87C(StgRec *obj) {
    obj->f00 |= 2;
    func_8002F9C4((u8 *)obj, NULL);
    obj->f158 = 0x02000200;
    STG_SET_SCALEZ_COLOUR(obj, 0x200, 0);
    obj->f54 = 0;
    obj->f58 = 0;
    obj->f78 = 0;
    obj->f10 = 0;
    obj->f44 = 0;
    obj->f46 = 0;
    /* NEEDED (formlint): reread `obj->pos.x` x2 cached in a new local of the field's own type: 54 differing lines,
     * size 268 -> 264 B. */
    obj->f1C = (u32)obj->pos.x << 0x10;
    /* `obj->pos.y` is read 2 times: cached in a local it gives 37 differing lines (268 -> 264 B) (formlint) */
    /* NEEDED (formlint): reread `obj->pos.y` x2 cached in a new local of the field's own type: 37 differing lines,
     * size 268 -> 264 B. */
    obj->f20 = (u32)obj->pos.y << 0x10;
    ((StgMove *)obj)->pos2.y = obj->pos.y;
    /* `obj->pos.z` is read 2 times: cached in a local it gives 33 differing lines (268 -> 264 B) (formlint) */
    /* NEEDED (formlint): reread `obj->pos.z` x2 cached in a new local of the field's own type: 33 differing lines,
     * size 268 -> 264 B. */
    obj->f24 = (u32)obj->pos.z << 0x10;
    obj->f15E = 0x4210;
    ((StgMove *)obj)->pos2.z = obj->pos.z;
    ((StgMove *)obj)->rot2.x = obj->f54;
    ((StgMove *)obj)->rot2.y = obj->f56;
    ((StgMove *)obj)->rot2.z = obj->f58;
    ((StgMove *)obj)->fix2.x = obj->f1C;
    ((StgMove *)obj)->fix2.y = obj->f20;
    ((StgMove *)obj)->fix2.z = obj->f24; /* store order kept for the match: fix2.z before pos2.x */
    ((StgMove *)obj)->pos2.x = obj->pos.x;
    obj->f48 = 0;
    obj->f4C = 0;
    obj->f4E = 0;
    obj->f50 = 0;
    obj->f09 = 0;
    /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
    func_800322A8((u8 *)obj, (s8)obj->f0E, 0);
    obj->f0D = 0;
    obj->f08 = obj->f08 + 1;
}

/* Moves the record with func_8002FEA4(rec, f44, 0, 0). If f0D is 0 it calls func_80032488(rec); otherwise it calls func_800322A8(rec, f0E, 0) and clears f0D. */
void func_8011A988(StgRec *obj) {
    func_8002FEA4((u8 *)obj, obj->f44, 0, 0);
    if (obj->f0D == 0) {
        func_80032488(obj);
        return;
    }
    /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
    func_800322A8((u8 *)obj, (s8)obj->f0E, 0);
    obj->f0D = 0;
}

extern u32 D_80131988[];
/* One row of D_801319D4: the window of a map cell (a position >> 9 on x and z) as signed bytes. */
typedef struct {
    s8 minx, minz, maxx, maxz;
} St05Win;
PS1_LAYOUT(St05Win, 4);
extern St05Win D_801319D4[16]; /* the windows of x and z */
void func_8002CA10(void *, s32, s32, s32);
s32 func_8011D830(StgRec *arg0);

/* The per-frame step of a stage object of the D_80131988 mode table (the twin of St05_actor_shadow_step for D_80130AB8): the previous-frame copies (the animation +0xAD, the position, fixed position and rotation), the 14
 * halfwords at +0x186 (stride 8) set to 0x4210, a random halfword and the square root of +0x80 in the sub-record at +0x440, the mode handler D_80131988[f08], the animation start (func_80032488, or func_800322A8 with the
 * new animation), the effect func_8011D830 with sub flag 8, the window of D_801319D4 the player (+0xEC, 0..16) and the object (+0xED, 0..3) stand in, and with sub flags 0x100 and 0x80 the shadow draws
 * (func_8002CA10) at the f180 vectors 0 and 3, 6, 9, 12 lifted by 0x1E0 and 0xA0. Reached after a poke (f09 := 4, f0A := 0 on a D_80132190 object, T9zk): func_80017094's object loop then runs it for another record. */
/* ObjCall handler (objhdr.h): the slot loop of func_80017094 calls it with the record as an ObjHdr. */
void func_8011A9EC(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    u8 *sub;
    u32 prev;
    u32 cur;
    s16 i; /* asm: `sll v0,s0,16; sra v0,v0,16` narrows the counter (s0/v0) that an addiu steps */
    s32 px;
    s32 pz;
    s32 ox;
    s32 oz;
    SVECTOR v;

    sub = (u8 *)obj + 0x440; /* PS1-layout */
    i = 0;
    obj->fAD = obj->fAC;
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    do {
        *(u16 *)((u8 *)obj + ((u32)(s32)i << 3) + 0x186) = 0x4210; /* PS1-layout */
        i++;
    } while (i < 14);
    *(u16 *)(sub + 2) = rand(); /* PS1-layout */
    *(s32 *)(sub + 0xE0) = SquareRoot0(obj->f80); /* PS1-layout */
    PS1_FN(StgFn, D_80131988[obj->f08])(obj);
    prev = obj->fAD;
    cur = *(u8 *)&obj->fAC;
    if (prev != cur) {
        func_800322A8((u8 *)obj, cur, 0);
    } else if (*(u16 *)sub & 0x10) {
        func_80032488(obj);
    } else {
        func_800322A8((u8 *)obj, prev, obj->fA4);
    }
    if (*(u16 *)sub & 8) {
        func_8011D830(obj);
    }
    px = (s16)pl->pos.x >> 9;
    for (i = 0; i < 16; i++) {
        if (!(px < D_801319D4[i].minx) && px < D_801319D4[i].maxx && !((pz = (s16)pl->pos.z >> 9) < D_801319D4[i].minz) && pz < D_801319D4[i].maxz) {
            break;
        }
    }
    *(s8 *)(sub + 0xEC) = i; /* PS1-layout */
    ox = (s16)obj->pos.x >> 9;
    for (i = 0; i < 4; i++) {
        if (!(ox < D_801319D4[i].minx) && ox < D_801319D4[i].maxx && !((oz = (s16)obj->pos.z >> 9) < D_801319D4[i].minz) && oz < D_801319D4[i].maxz) {
            break;
        }
    }
    if (i == 4) {
        i = 3;
    }
    *(s8 *)(sub + 0xED) = i; /* PS1-layout */
    if (*(u16 *)sub & 0x100) {
        v = *(SVECTOR *)((u8 *)obj + 0x180); /* PS1-layout */
        v.vy += 0x1E0;
        func_8002CA10(&v, 0x12C, 0x200, 0);
    }
    if (*(u16 *)sub & 0x80) {
        i = 3;
        do {
            v = *(SVECTOR *)((u8 *)obj + i * 8 + 0x180); /* PS1-layout */
            v.vy += 0xA0;
            func_8002CA10(&v, 0xC8, 0x155, obj->f56);
            i += 3;
        } while (i < 0xD);
    }
}

extern u8 D_801319C8[];
extern u32 D_8009884C;
void func_8002F9EC(u8 *, u8 *);

/* Entry 0 of D_80131988 (the mode table of func_8011A9EC): sets up the object whose state 3 is Stg_landing_sequence_step. Heading
 * from f0C when f03 is 0, bank func_8002F9C4 (func_8002F9EC for f03 1), draw words f158 = 0x04000400 and f15C = 0x400 (scale z,
 * colour f15E 0), the sub-record at +0x440 (flags 0x19E, nine 16-byte rows cleared, func_80036478 on +0xA0), hit points from
 * byte 8 of D_8009884C[f02] << 6, mode f08 = 1 (f03 0) or 3 (f03 1 or 2), animation 0, the 14 colour halfwords at +0x186 = 0x4210. */
#ifdef NON_MATCHING
/* FUNCTIONAL: the sub-record at +0x440 is a raw (u8 *) view held across calls (D7; it needs a typed sub-record first, with +4 written
 * as a word and later as a halfword); the cast stores at +0x64 and +0xA are the pair macros (m7-matchsweep2). */
void St05_init_landing_actor(StgRec *obj) {
    u8 *sub;
    s16 i; /* asm: `sll v0,v0,16; sra v0,v0,16` narrows the counter (v0/v0) that an addiu steps */
    s32 hp;

    obj->f00 |= 2;
    sub = (u8 *)obj + 0x440; /* PS1-layout */
    obj->f54 = 0;
    if (obj->f03 == 0) {
        obj->f56 = ((u32)(s32)obj->f0C << 9) & 0xE00;
    }
    obj->f58 = 0;
    STG_SET_HALF_PAIR(obj->f64, obj->f66, 0, 0);
    obj->f0C = obj->f0C & 0xF0;
    if (obj->f03 == 1) {
        func_8002F9EC((u8 *)obj, 0);
    } else {
        func_8002F9C4((u8 *)obj, 0);
    }
    obj->f158 = 0x04000400;
    STG_SET_SCALEZ_COLOUR(obj, 0x400, 0);
    *(u16 *)sub = 0x19E;
    *(u32 *)(sub + 4) = 0; /* PS1-layout */
    *(u32 *)(sub + 8) = 0; /* PS1-layout */
    i = 0;
    do {
        *(u32 *)(sub + ((u32)(s32)i << 4) + 0x10) = 0;
        *(u32 *)(sub + ((u32)(s32)i << 4) + 0x14) = 0;
        i++;
    } while (i < 9);
    func_80036478(sub + 0xA0, 0xA, -0x1F4); /* PS1-layout */
    hp = PS1_P(u8, PS1_P(u32, D_8009884C)[obj->f02])[8] << 6;
    obj->f78 = PS1_A(D_801319C8);
    obj->f6E = hp;
    obj->fB0 = hp;
    obj->fB2 = hp;
    switch (obj->f03) {
    case 0:
        obj->f08 = 1;
        obj->f09 = 0;
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        break;
    case 1:
        obj->f08 = 3;
        obj->f09 = 0;
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        break;
    case 2:
        obj->f08 = 3;
        obj->f09 = 0;
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        break;
    }
    func_800322A8((u8 *)obj, 0, 0);
    i = 0;
    do {
        *(u16 *)((u8 *)obj + ((u32)(s32)i << 3) + 0x186) = 0x4210; /* PS1-layout */
        i++;
    } while (i < 14);
    obj->f15E = 0;
    sub[0xED] = 1; /* PS1-layout */
    sub[0xEE] = 1; /* PS1-layout */
    sub[0xEB] = 0; /* PS1-layout */
    sub[0xEA] = 0; /* PS1-layout */
    *(u16 *)(sub + 4) = 0xF; /* PS1-layout */
}
#else
INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text_8011A194", St05_init_landing_actor);
#endif

extern u32 D_80131998[];
void func_8005D4C0(void);

/* Per-frame step of a stage object of this overlay (an entry of the object table, handler table D_80131998 indexed by the byte +9): with the word at +0x520
 * at most 0x1800 it calls func_8005D4C0 (no arguments); with bit 1 of the flag halfword f440 set it calls Stg_actor_apply_hit_damage; then the
 * handler D_80131998[byte +9] runs. If bit 0 of f440 is set it calls Stg_route_choose_move_state, clears the halfword at +0xA (state and the byte after it) and the bit. The halfword at +0x44A counts
 * down to zero, a hit test is queued (func_80051B68), and the nine words at +0x450, +0x460 .. +0x4D0 (every 0x10) are cleared. The object is not known, so the function keeps
 * its address name. */
void func_8011AFA0(StgRec *obj) {
    s32 left;
    u8 *row;

    if (*(u32 *)((u8 *)obj + 0x520) /* PS1-layout */ <= 0x1800) {
        func_8005D4C0();
    }
    if (obj->f440 & 2) {
        Stg_actor_apply_hit_damage(obj);
    }
    PS1_FN(StgFn, D_80131998[obj->f09])(obj);
    if (obj->f440 & 1) {
        Stg_route_choose_move_state(obj);
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        obj->f440 &= 0xFFFE;
    }
    if (*(s16 *)((u8 *)obj + 0x44A) /* PS1-layout */ != 0) {
        *(s16 *)((u8 *)obj + 0x44A) /* PS1-layout */ -= 1;
    }
    func_80051B68((u8 *)obj, 1, 0, 0x01000008);
    left = 8;
    row = (u8 *)obj + 0x4C0; /* PS1-layout */
    do {
        *(s32 *)(row + 0x10) /* PS1-layout */ = 0;
        left -= 1;
        row -= 0x10;
    } while (left >= 0);
}

/* Hands the record `rec` back to the 0x5A4-byte actor pool at D_800C3580: one call of func_8003187C, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_8011B094(StgRec *rec) {
    func_8003187C((u8 *)rec);
}

extern StgPos D_80131A14[];
s32 func_80030418(u8 *, u8 *, s16 *, s32 *);

#ifdef NON_MATCHING
/* Runs the eight-state landing sequence selected by f09. The flags/counter tail
 * controls animation, turning and the landing callback; states 3 and 5 tint
 * fourteen segments. FUNCTIONAL: position/fixed-coordinate scheduling differs
 * by 20 lines (score 440), 788 / 792 B; the state-5 temporary is a scheduling device. */
void Stg_landing_sequence_step(StgRec *obj) {
    u16 *cycle_words;
    s16 segment;
    s16 pitch;
    u16 counter;

    cycle_words = (u16 *)((u8 *)obj + 0x440); /* PS1-layout */
    switch (obj->f09) {
    case 0:
        break;
    case 1:
        obj->fAC = 0x10;
        if (obj->fA4 == 4) {
            cycle_words[2] = 0x78;
            cycle_words[0] &= 0xFFEF;
            obj->f09++;
        }
        break;
    case 2:
        if (cycle_words[2] & 1) {
            func_8011CF8C(obj);
        }
        counter = cycle_words[2] - 1;
        cycle_words[2] = counter;
        if ((s16)counter == 2) {
            cycle_words[0] |= 0x10;
        }
        if (((s16 *)cycle_words)[2] == 0) {
            obj->f46 = -0x1000;
            obj->f09++;
        }
        obj->f56 = (obj->f56 + 6) & 0xFFF;
        break;
    case 3:
        obj->fAC = 0x11;
        pitch = obj->f46 + 0x80;
        obj->f46 = pitch;
        func_8002FEA4((u8 *)obj, 0, pitch, 0);
        obj->f20 = (u32)(s32)obj->pos.y << 16;
        if (obj->state != 0) {
            segment = 0;
            do {
                *(u16 *)((u8 *)obj + ((u32)(s32)segment << 3) + 0x186) = 0x2108; /* PS1-layout */
                segment++;
            } while (segment < 14);
        }
        break;
    case 4:
        cycle_words[0] = (cycle_words[0] & 0xFE7F) | 0x10;
        obj->pos.x = 0x800;
        obj->pos.y = -1;
        obj->pos.z = 0x2A00;
        obj->f46 = -0x1400;
        obj->f09 = 3;
        obj->fAD = 0;
        obj->f56 = 0;
        obj->f1C = (u32)(s32)obj->pos.x << 16;
        obj->f24 = (u32)(s32)obj->pos.z << 16;
        goto set_height;
    case 5:
        cycle_words[0] |= 0x180;
        obj->pos.x = 0x400;
        obj->pos.y = -0x2800;
        obj->pos.z = 0x2100;
        counter = 1;
        obj->f09 = 3;
        obj->state = counter;
        obj->fAD = 0;
        obj->f46 = 0;
        /* field order: no moved statement reads a field another writes (reorder allowed, ruling 2026-11-02) */
        obj->f1C = (u32)(s32)obj->pos.x << 16;
        obj->f20 = (u32)(s32)obj->pos.y << 16;
        obj->f24 = (u32)(s32)obj->pos.z << 16;
        segment = 0;
        do {
            *(u16 *)((u8 *)obj + ((u32)(s32)segment << 3) + 0x186) = 0x2108; /* PS1-layout */
            segment++;
        } while (segment < 14);
        break;
    case 6:
        pitch = obj->f46 + 0x80;
        obj->f46 = pitch;
        func_8002FEA4((u8 *)obj, 0, pitch, 0);
        if (obj->pos.y >= 0) {
            obj->pos.y = -1;
            obj->f48 = 0;
            obj->f46 = 0;
            obj->f44 = 0;
            obj->fAC = 0x13;
            obj->f09 = 0;
            func_8011CF8C(obj);
        }
    set_height:
        obj->f20 = (u32)(s32)obj->pos.y << 16;
        break;
    case 7:
        cycle_words[0] &= 0xFE7F;
        obj->f09 = 0;
        break;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text_8011A194", Stg_landing_sequence_step);
#endif

/* Entry 0 of D_80131998 (the handler table of func_8011AFA0, selected by the byte f09 = 0): waits out the halfword counter at +0x444, decrementing it; at zero the state f09 becomes 1. */
void func_8011B3CC(StgRec *obj) {
    s16 count = *(s16 *)((u8 *)obj + 0x444) /* PS1-layout */;

    if (count != 0) {
        *(s16 *)((u8 *)obj + 0x444) /* PS1-layout */ = count - 1;
    } else {
        obj->f09 = 1;
    }
}

s32 func_8011D580(StgRec *);
void func_8011D6F8(StgRec *);

/* A three-state handler (PS1-layout: a halfword counter at +0x444). State 0 counts it down and at 0 or below clears fAC and moves on. State 1 moves on and sets the counter to 0x96 and the
 * halfword +0x448 to 0. State 2 with the flag 0x200 of f440 set steps on when the byte +0x52D is 1 and cancels otherwise; without it, a nonzero func_8011D580(rec) sets the flag 1 of f440,
 * else the counter runs down and at 0 or below cancels. A cancel sets the byte +0x52E to 1 and the flag 1 of f440; a step calls func_8011D6F8(rec). */
void func_8011B3FC(StgRec *obj) {
    switch (obj->state) {
    case 0:
        *(u16 *)((u8 *)obj + 0x444) -= 1; /* PS1-layout */
        /* NEEDED (formlint): cast `(s16)` removed (expression): 2 differing lines. */
        if ((s16)*(u16 *)((u8 *)obj + 0x444) <= 0) { /* PS1-layout */
            obj->fAC = 0;
            obj->state = obj->state + 1;
        }
        break;
    case 1:
        obj->state = obj->state + 1;
        *(u16 *)((u8 *)obj + 0x444) = 0x96; /* PS1-layout */
        *(u16 *)((u8 *)obj + 0x448) = 0; /* PS1-layout */
        break;
    case 2:
        if (obj->f440 & 0x200) {
            if (*(u8 *)((u8 *)obj + 0x52D) != 1) { /* PS1-layout */
                goto cancel;
            }
            goto step;
        }
        if (func_8011D580(obj) != 0) {
            obj->f440 = obj->f440 | 1;
            break;
        }
        *(u16 *)((u8 *)obj + 0x444) -= 1; /* PS1-layout */
        /* NEEDED (formlint): cast `(s16)` removed (expression): 2 differing lines. */
        if ((s16)*(u16 *)((u8 *)obj + 0x444) <= 0) { /* PS1-layout */
cancel:
            *(u8 *)((u8 *)obj + 0x52E) = 1; /* PS1-layout */
            obj->f440 = obj->f440 | 1;
            break;
        }
step:
        func_8011D6F8(obj);
        break;
    }
}

/* Empty stage handler; returns without reading or changing state. */
void func_8011B52C(StgRec *obj) {}

#ifdef NON_MATCHING
/* Blends the actor's heading, moves it to a table position, then turns toward
 * the player in 64-unit steps. The flags/counter tail also holds the two table
 * indices and turn direction; f0B marks state entry. FUNCTIONAL: 27 lines off,
 * 956 / 956 B; the case-1 load/store schedule differs. */
extern StgPos D_800B5274;

void St05_step_dash_to_point_face_player(StgRec *obj) {
    u8 *cycle_block = (u8 *)obj + 0x440; /* PS1-layout: the block at +0x440: flags +0, blend_step counter +4, table indices +0xED/+0xEE, direction +0xEF */
    PL_WORK *player = (PL_WORK *)D_800B51B0;
    s32 contact;
    u16 bearing;
    s16 turn_units;
    s32 blended_heading;
    s32 blend_step; /* the blend blend_step (state 0) */
    s32 turn_direction;

    if (obj->f0B == 0) {
        obj->f0B = 1;
        switch (obj->state) {
        case 0:
            obj->fAC = 2;
            break;
        case 1:
            obj->fAC = 3;
            func_8001A050(0xCB, &obj->pos);
            break;
        case 3:
            obj->fAC = 4;
            break;
        }
    } else {
        switch (obj->state) {
        case 0:
            blend_step = *(s16 *)(cycle_block + 4); /* PS1-layout */
            blended_heading = blend_step * *(s16 *)((u8 *)obj + 0x506) + (0xE - blend_step) * *(s16 *)((u8 *)obj + 0x4FE); /* PS1-layout */
            obj->f56 = blended_heading / 14;
            *(u16 *)(cycle_block + 4) += 1; /* PS1-layout */
            if (obj->fA7 == -1) {
                obj->state += 1;
                obj->f0B = 0;
                obj->f56 = *(u16 *)((u8 *)obj + 0x506); /* PS1-layout */
                *(u16 *)(cycle_block + 4) = D_80131A14[cycle_block[0xEE]].w + D_80131A14[cycle_block[0xED]].w; /* PS1-layout */
            }
            break;
        case 1:
            if (*(u16 *)(cycle_block + 4) & 1) { /* PS1-layout */
                func_8011CF8C(obj);
            }
            obj->f44 = 0x400;
            func_8002FEA4((u8 *)obj, 0x400, 0, 0);
            *(u16 *)(cycle_block + 4) -= 1; /* PS1-layout */
            if (*(s16 *)(cycle_block + 4) == 0) { /* PS1-layout */
                obj->f44 = 0;
                *(StgPos *)((u8 *)obj + 0x14) = D_80131A14[cycle_block[0xEE]]; /* PS1-layout */
                D_800B5274 = *(StgPos *)((u8 *)player + 0x14); /* PS1-layout */
                *(StgPos *)((u8 *)obj + 0xC4) = *(StgPos *)((u8 *)obj + 0x14); /* PS1-layout */
                *(s16 *)((u8 *)obj + 0x508) = 2; /* PS1-layout */
                *(s16 *)((u8 *)obj + 0x50A) = 9; /* PS1-layout */
                *(s16 *)((u8 *)obj + 0x50C) = 4; /* PS1-layout */
                contact = func_80030418((u8 *)obj, (u8 *)player, (s16 *)((u8 *)obj + 0x508) /* PS1-layout */, (s32 *)((u8 *)obj + 0x510) /* PS1-layout */);
                bearing = (func_80031198((SVECTOR *)&obj->pos, (SVECTOR *)&player->pos) + 0x1000) & 0xFFF; /* PS1-layout */
                if (contact & 1) {
                    *(s8 *)(cycle_block + 0xEF) = -1; /* PS1-layout */
                    turn_units = *(u16 *)&obj->f56 - (bearing - 0x1000);
                } else {
                    *(s8 *)(cycle_block + 0xEF) = 1; /* PS1-layout */
                    turn_units = *(u16 *)&obj->f56 - 0x1000; turn_units = bearing - turn_units;
                }
                *(s16 *)(cycle_block + 4) = (turn_units & 0xFFF) / 64; /* PS1-layout */
                obj->state += 1;
            }
            break;
        case 2:
            if (*(u16 *)(cycle_block + 4) & 1) { /* PS1-layout */
                func_8011CF8C(obj);
            }
            turn_direction = *(s8 *)(cycle_block + 0xEF); /* PS1-layout */
            obj->f56 = (*(u16 *)&obj->f56 + ((s32)((u32)turn_direction << 6))) & 0xFFF;
            *(u16 *)(cycle_block + 4) -= 1; /* PS1-layout */
            if ((s16)*(u16 *)(cycle_block + 4) <= 0) { /* PS1-layout */
                obj->f0B = 0;
                obj->state += 1;
            }
            break;
        case 3:
            if (obj->fA7 == -1) {
                *(u16 *)cycle_block |= 1;
            }
            break;
        }
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text_8011A194", St05_step_dash_to_point_face_player);
#endif

/* Empty stage handler; returns without reading or changing state. */
void func_8011B8F0(StgRec *obj) {}

void func_800398F8(s32 power, u32 near, u32 far, s16 *pos);

/* A state handler of a stage object (PS1-layout: a sub-block at +0x440 with a step counter at +4, a start position at +0xB8, a target at +0xC0 and a mode byte at +0xE8). The first call of a
 * state (f0B == 0) sets the animation fAC to 0x10, 0x11 (with sound 0xC9 at the position) or 0x12 for state 0, 1 or 2. Later calls move on from state 0 and 1 when fA7 is -1 (state 0 also sets
 * f74 to 1, f46 to -0x700 or -0xE00 by the mode byte and clears the counter); in state 3 they set the flag 1 of f440. While the signed byte f74 is nonzero, f46 grows by 0x80 and
 * func_8002FEA4(rec, 0, f46, 0) moves the record; pos.x, pos.z and the heading f56 are blended from the start to the target by counter / n (n is 0x1C, or 0x38 when the mode byte is not 0,
 * the heading corrected by 0x1000 across the wrap) and the counter runs up. At pos.y >= 0 the record lands on the target position and heading, the target is copied to the start,
 * state becomes 3, f44/f46/f48/f74 are cleared, fAC is 0x13, sound 0xCA plays and func_8011CF8C and func_800398F8(0x1E, 0x400, 0x2800, &pos) are called. Last the fixed words f1C/f20/f24 are
 * taken from the position. */
/* Prepare the jump, blend the actor's position and heading toward the target and apply gravity.
 * On landing, snap to the target, stop motion and play the sound and impact effects. */
void Stg_step_targeted_jump(StgRec *actor) {
    u8 *work = (u8 *)actor + 0x440; /* PS1-layout: the sub-block at +0x440 (counter +4, start position +0xB8, target +0xC0, flag byte +0xE8) */
    s16 duration; /* narrow local: with an s32 the divisor is copied into a0 and the code differs */
    s16 vertical_speed; /* narrow local: a wider one changes four lines even with the explicit (s16) truncation */
    u16 start_heading; /* u16: keeps the unsigned halfword load; a u32 changes 16 lines (1020 -> 1024 bytes) */
    s16 target_heading; /* narrow local: the heading to blend towards, 0x1000 added when the short way round wraps; an s32 shrinks the function to 1008 bytes */

    if (actor->f0B == 0) {
        actor->f0B = 1;
        switch (actor->state) {
        case 0:
            actor->fAC = 0x10;
            break;
        case 1:
            actor->fAC = 0x11;
            func_8001A050(0xC9, &actor->pos);
            break;
        case 2:
            actor->fAC = 0x12;
            break;
        }
    } else {
        switch (actor->state) {
        case 0:
            /* Keep the fA7 reads in each case. Caching them changes 20 assembly
               lines and grows the function from 1020 to 1024 bytes. */
            if (actor->fA7 == -1) {
                actor->state += 1;
                actor->f0B = 0;
                actor->f74 = 1;
                if (work[0xE8] == 0) /* PS1-layout */ {
                    actor->f46 = -0x700;
                } else {
                    actor->f46 = -0xE00;
                }
                *(s16 *)(work + 4) = 0; /* PS1-layout */
            }
            break;
        case 1:
            if (actor->fA7 == -1) {
                actor->state += 1;
                actor->f0B = 0;
            }
            break;
        case 3:
            if (actor->fA7 == -1) {
                actor->f440 |= 1;
            }
            break;
        }
    }
    if (*(s8 *)&actor->f74 != 0) { /* the asm tests the byte signed (lb) */
        duration = 0x38;
        if (work[0xE8] == 0) /* PS1-layout */ {
            duration = 0x1C;
        }
        vertical_speed = actor->f46 + 0x80;
        actor->f46 = vertical_speed;
        func_8002FEA4((u8 *)actor, 0, vertical_speed, 0);
        actor->pos.x = (*(s16 *)(work + 4) * *(s16 *)(work + 0xC0) + (duration - *(s16 *)(work + 4)) * *(s16 *)(work + 0xB8)) / duration; /* PS1-layout */
        actor->pos.z = (*(s16 *)(work + 4) * *(s16 *)(work + 0xC4) + (duration - *(s16 *)(work + 4)) * *(s16 *)(work + 0xBC)) / duration; /* PS1-layout */
        start_heading = *(u16 *)(work + 0xBE); /* PS1-layout */
        target_heading = *(s16 *)(work + 0xC6); /* PS1-layout */
        if (target_heading - *(s16 *)(work + 0xBE) >= 0x800) /* PS1-layout */ {
            start_heading += 0x1000;
        } else if (*(s16 *)(work + 0xBE) - target_heading >= 0x800) /* PS1-layout */ {
            target_heading += 0x1000;
        }
        actor->f56 = (*(s16 *)(work + 4) * target_heading + (duration - *(s16 *)(work + 4)) * (s16)start_heading) / duration; /* PS1-layout */
        *(u16 *)(work + 4) += 1; /* PS1-layout */
        if (actor->pos.y >= 0) {
            actor->pos = *(StgPos *)(work + 0xC0); /* PS1-layout */
            actor->pos.w = 0;
            actor->f56 = *(u16 *)(work + 0xC6); /* PS1-layout */
            *(StgPos *)(work + 0xB8) = *(StgPos *)(work + 0xC0); /* PS1-layout */
            actor->state = 3;
            actor->f48 = 0;
            actor->f46 = 0;
            actor->f44 = 0;
            actor->f74 = 0;
            actor->fAC = 0x13;
            func_8001A050(0xCA, &actor->pos);
            func_8011CF8C(actor);
            func_800398F8(0x1E, 0x400, 0x2800, (s16 *)&actor->pos);
        }
        /* matching form: y (0x20) is stored before z (0x24) */
        actor->f1C = (u32)(s32)actor->pos.x << 0x10;
        actor->f20 = (u32)(s32)actor->pos.y << 0x10;
        actor->f24 = (u32)(s32)actor->pos.z << 0x10;
    }
}

void func_8011C9B0(StgRec *);
s32 func_8011D0E8(StgRec *, s32, s32);

/* A state handler of a stage object (PS1-layout: a sub-block at +0x440, flags in the halfword +0). The first call of a state sets the animation fAC to 0x40 for state 0, 0x42 for state 0xFF,
 * else 0x41. In state 0, once fA7 is -1, it moves on and picks a pair of bytes by the mask 1 of the halfword +0x442 (the byte pad502[0x26] and [0x27] set to 0 and 8 or to 1 and 4, or, when the
 * byte [0x28] / [0x29] is 3 or the flag 0x400 is set, the bytes +0xE8 and +0xE9 set to 2 and 0x20 or to 3 and 8), and increments the byte +0xEA or +0xEB (mod 4). In state 0xFF it sets the flag 1 of
 * f440 when fA7 is -1. In other states, when the byte +0xE8 is 2 or fA7 is -1, it clears the halfword +0xE6, calls func_8011C9B0(rec), moves the state up by 1 (to 0xFF once it reaches the byte +0xE9),
 * clears f0B and sets fAD to 0xFF. Last it calls func_8011D0E8(rec, 2, 0x18), or 8 when the flag 0x400 is clear. */
void func_8011BCF4(StgRec *obj) {
    u8 *s1;
    /* NEEDED (formlint): local `st`: u8 -> u32: 14 differing lines, size 536 -> 532 B. */
    /* NEEDED (formlint): local `st`: u8 -> s32: 14 differing lines, size 536 -> 532 B. */
    u8 st;
    u32 post;
    s32 mode;
    s32 step_size;

    s1 = (u8 *)obj + 0x440; /* PS1-layout */
    if (obj->f0B == 0) {
        mode = obj->state;
        obj->f0B = 1;
        switch (mode) {
        case 0x0:
            obj->fAC = 0x40;
            break;
        case 0xFF:
            obj->fAC = 0x42;
            break;
        default:
            obj->fAC = 0x41;
            break;
        }
    } else {
        st = obj->state;
        switch (st) {
        case 0x0:
            /* NEEDED (formlint): reread `obj->fA7` x3 cached in a new local of the field's own type: 8 differing
             * lines. */
            if (obj->fA7 == -1) {
                obj->state = st + 1;
                obj->f0B = 0;
                if (*(u16 *)(s1 + 2) & 1) { /* PS1-layout */
                    if ((obj->pad502[0x28] != 3) && !(*(u16 *)s1 & 0x400)) {
                        obj->pad502[0x26] = 0;
                        obj->pad502[0x27] = 8;
                    } else {
                        s1[0xE8] = 2;
                        s1[0xE9] = 0x20;
                    }
                    s1[0xEA] = (s1[0xEA] + 1) & 3;
                } else {
                    if ((obj->pad502[0x29] != 3) && !(*(u16 *)s1 & 0x400)) {
                        obj->pad502[0x26] = 1;
                        obj->pad502[0x27] = 4;
                    } else {
                        s1[0xE8] = 3;
                        s1[0xE9] = 8;
                    }
                    s1[0xEB] = (s1[0xEB] + 1) & 3;
                }
            }
            break;
        case 0xFF:
            if (obj->fA7 == -1) {
                obj->f440 |= 1;
            }
            break;
        default:
            /* PS1-layout: record views use the explicit byte offsets below. */
            if ((s1[0xE8] == 2) || (obj->fA7 == -1)) {
                *(u16 *)(s1 + 0xE6) = 0; /* PS1-layout */
                func_8011C9B0(obj);
                post = obj->state;
                /* PS1-layout: record views use the explicit byte offsets below. */
                obj->state = (post < s1[0xE9]) ? post + 1 : 0xFF;
                obj->f0B = 0;
                obj->fAD = 0xFF;
            }
            break;
        }
    }
    step_size = 0x18;
    if (!(*(u16 *)s1 & 0x400)) {
        step_size = 8;
    }
    func_8011D0E8(obj, 2, step_size);
}

void St05_step_ground_wave(StgRec *);
s32 func_8011D0E8(StgRec *, s32, s32);

/* A state handler of a stage object (PS1-layout: flags in the halfword at +0x440, a halfword counter at +0x444). The first call of a state sets the animation fAC to 8 for state 0, 0xA for
 * state 0xFF, else 9 (state 1 also plays sound 0xCF at the position). In state 0, once fA7 is -1, it moves on, clears the counter and sets the flag 0x40. In state 0xFF it sets the flag 1 when fA7
 * is -1. In other states it moves the state up by 1 and counts the counter up; when the count is even it calls St05_step_ground_wave(rec) and, if the flag 0x40 is clear, sets the state to 0xFF and f0B to 0.
 * Last it calls func_8011D0E8(rec, 2, 6), or 2 when the flag 0x400 is clear. */
void func_8011BF0C(StgRec *obj) {
    u16 *sub_words;
    s32 step_size;
    s32 state_value;
    u32 counter;
    u32 state_byte;
    s32 initial_state;

    sub_words = (u16 *)((u8 *)obj + 0x440) /* PS1-layout */;
    if (obj->f0B == 0) {
        initial_state = obj->state;
        obj->f0B = 1U;
        switch (initial_state) {
        case 0x0:
            obj->fAC = 8;
            break;
        case 0xFF:
            obj->fAC = 0xA;
            break;
        case 0x1:
            func_8001A050(0xCF, (StgPos *)((u8 *)obj + 0x14) /* PS1-layout */);
            /* fallthrough */
        default:
            obj->fAC = 9;
            break;
        }
    } else {
        state_byte = obj->state;
        /* NEEDED (formlint): the mask stays: without it 11 lines differ and the function is 396 B, not 400. */
        state_value = state_byte & 0xFF;
        switch (state_value) {
        case 0x0:
            /* NEEDED (formlint): reread `obj->fA7` x2 cached in a new local of the field's own type: 4 differing
             * lines. */
            if (obj->fA7 == -1) {
                obj->state = state_byte + 1;
                obj->f0B = 0U;
                sub_words[2] = 0;
                sub_words[0] = sub_words[0] | 0x40;
            }
            break;
        case 0xFF:
            if (obj->fA7 == -1) {
                sub_words[0] = sub_words[0] | 1;
            }
            break;
        default:
            obj->state = obj->state + 1;
            counter = sub_words[2] + 1;
            sub_words[2] = counter;
            if (!(counter & 1)) {
                St05_step_ground_wave(obj);
                if (!(sub_words[0] & 0x40)) {
                    obj->state = 0xFFU;
                    obj->f0B = 0U;
                }
            }
            break;
        }
    }
    step_size = 6;
    if (!(sub_words[0] & 0x400)) {
        step_size = 2;
    }
    func_8011D0E8(obj, 2, step_size);
}

void Stg_spawn_player_orbit_shot(StgRec *);

/* Advances an actor through its animation gate and periodic child-spawn phase.
 * A signed timer threshold sets mask 0x01, while mask 0x400 selects the final
 * turn step. The cycle record holds the real flag, parameter and timer fields. */
typedef struct {
    u16 flags;
    u16 parameter;
    u16 timer;
} St05SpawnCycle;
PS1_LAYOUT(St05SpawnCycle, 6);
STATIC_ASSERT(STG_OFF(St05SpawnCycle, flags) == 0, spawn_cycle_flags);
STATIC_ASSERT(STG_OFF(St05SpawnCycle, timer) == 4, spawn_cycle_timer);

void Stg_run_periodic_spawn(StgRec *rec) {
    s32 mode;
    u32 timer;
    St05SpawnCycle *cycle = (St05SpawnCycle *)((u8 *)rec + 0x440); /* PS1-layout */

    if (rec->f0B == 0) {
        rec->f0B = 1;
        rec->fAC = 0x43;
    } else {
        switch (rec->state) {
        case 0:
            if (rec->fA4 == 0x10) {
                rec->state += 1;
                cycle->timer = 0;
            }
            break;
        case 1:
            timer = cycle->timer + 1;
            cycle->timer = timer;
            if (!(timer & 3)) {
                Stg_spawn_player_orbit_shot(rec);
            }
            /* NEEDED: signed halfword threshold; removing the cast differs by 2 lines. */
            if ((s16)cycle->timer >= 0x3D) {
                cycle->flags |= 1;
            }
            break;
        }
    }
    mode = 0x10;
    if (!(cycle->flags & 0x400)) {
        mode = 4;
    }
    func_8011D0E8(rec, 2, mode);
}

/* A state handler of a stage object (PS1-layout: a sub-block at +0x440 with flags +0, a halfword +2, a counter +4, mode bytes +0xE8/+0xE9, and the halfword spin f52). The first call of
 * a state sets the animation fAC to 2, 3 (with sound 0xCC) or 4 for state 0, 1 or 3. State 0, once fA7 is -1, sets the counter to 0x3C (0x78 when the flag 0x400 is set), clears the spin and
 * goes to state 1. State 1 runs the counter down (calling func_8011CF8C on odd values) and at 0 goes to state 2 with the counter 0x70 or 0x90 by the mode byte (the low bit of the halfword +2);
 * it calls func_8011D0E8(rec, 2, 0x10 or 8) and, when that returns the mask 2 and the byte +0xE9 is 0, goes to state 4 with the counter 0x40. State 2 runs the counter down, plays sound 0xCD every 10th
 * count, ramps the spin up (by 4 to 0x80, or by 2 to 0x40), then sets f44 from the halfword +2 (masked 0x3FF or 0x1FF) unless the flag 0x200 is set, may call func_8011C9B0 late in the count, adds the spin to the heading
 * f56 and moves with func_8002FEA4(rec, f44, 0, 0); at the end it clears f44 and the spin and goes to state 3. State 3 sets the flag 1 when fA7 is -1. State 4 calls func_8011D0E8(rec, 2, 0x20 or 0x10), counts
 * down, calls func_8011C9B0 every fourth count and at the end clears f44 and the spin and returns to state 3. */
/* Wind up the spinning attack, increase turn speed and move during the timed spin.
 * Switch to the alternate timed effect on its mode cue, then wait for the final animation. */
void Stg_step_spinning_attack(StgRec *actor) {
    u8 *work;
    s32 step_size;
    /* NEEDED (formlint): local `count`: u16 -> u32: 5 differing lines. */
    /* NEEDED (formlint): local `count`: u16 -> s32: 5 differing lines. */
    u16 count; /* u16: an s32 (with the explicit unsigned halfword loads) changes five lines and register choices */
    /* NEEDED (formlint): local `count_test`: s16 -> s32: 29 differing lines, size 1088 -> 1084 B. */
    s16 count_test; /* narrow: the original tests the halfword result (sll 16) after the store / remainder */
    s32 next_spin; /* s32: a u16 here swaps the v0/v1 registers of the counter */
    s32 state;

    work = (u8 *)actor + 0x440; /* PS1-layout */
    if (actor->f0B == 0) {
        state = actor->state;
        actor->f0B = 1;
        switch (state) {
        case 0:
            actor->fAC = 2;
            return;
        case 1:
            actor->fAC = 3;
            func_8001A050(0xCC, &actor->pos);
            return;
        case 3:
            actor->fAC = 4;
            return;
        }
    } else {
        state = actor->state;
        switch (state) {
        case 0:
            if (actor->fA7 == -1) {
                work[0xEE] = work[0xED]; /* PS1-layout */
                if (!(*(u16 *)work & 0x400)) {
                    *(u16 *)(work + 4) = 0x3C; /* PS1-layout */
                    work[0xE9] = work[2] & 3; /* PS1-layout */
                } else {
                    *(u16 *)(work + 4) = 0x78; /* PS1-layout */
                    work[0xE9] = 0; /* PS1-layout */
                }
                actor->f52 = 0;
                actor->state = 1;
                actor->f0B = 0;
            }
            return;
        case 1:
            if (*(u16 *)(work + 4) & 1) { /* PS1-layout */
                func_8011CF8C(actor);
            }
            count_test = *(u16 *)(work + 4) - 1; /* PS1-layout */
            *(u16 *)(work + 4) = count_test; /* PS1-layout */
            if (count_test == 0) {
                actor->state = 2;
                work[0xE8] = work[2] & 1; /* PS1-layout */
                if (work[0xE8] != 0) { /* PS1-layout */
                    *(u16 *)(work + 4) = 0x70; /* PS1-layout */
                } else {
                    *(u16 *)(work + 4) = 0x90; /* PS1-layout */
                }
            }
            step_size = 0x10;
            if (!(*(u16 *)work & 0x400)) {
                step_size = 8;
            }
            if ((func_8011D0E8(actor, 2, step_size) & 2) && (work[0xE9] == 0)) { /* PS1-layout */
                *(u16 *)(work + 4) = 0x40; /* PS1-layout */
                work[0xE8] = 0; /* PS1-layout */
                actor->state = 4;
                return;
            }
            break;
        case 2:
            if (*(u16 *)(work + 4) & 1) { /* PS1-layout */
                func_8011CF8C(actor);
            }
            count_test = *(s16 *)(work + 4) % 10; /* PS1-layout */
            if (count_test == 0) {
                func_8001A050(0xCD, &actor->pos);
            }
            count = *(u16 *)(work + 4); /* PS1-layout */
            *(u16 *)(work + 4) = count - 1; /* PS1-layout */
            if (count != 0) {
                if (work[0xE8] != 0) { /* PS1-layout */
                    if (actor->f52 < 0x80) {
                        actor->f52 += 4;
                    } else {
                        if (!(*(u16 *)work & 0x200)) {
                            actor->f44 = *(u16 *)(work + 2) & 0x3FF; /* PS1-layout */
                        } else {
                            actor->f44 = 0;
                        }
                        if (*(s16 *)(work + 4) >= 0x30) { /* PS1-layout */
                            if (*(u32 *)(work + 0xE0) >= 0x300) { /* PS1-layout */
                                *(u16 *)(work + 0xE6) = 5; /* PS1-layout */
                                func_8011C9B0(actor);
                            }
                        }
                    }
                } else {
                    if (actor->f52 < 0x40) {
                        actor->f52 += 2;
                    } else {
                        if (!(*(u16 *)work & 0x200)) {
                            actor->f44 = *(u16 *)(work + 2) & 0x1FF; /* PS1-layout */
                        } else {
                            actor->f44 = 0;
                        }
                        if ((u32)(*(u16 *)(work + 4) - 0x30) < 0x21) { /* PS1-layout */
                            if (*(u32 *)(work + 0xE0) >= 0x300) { /* PS1-layout */
                                func_8011C9B0(actor);
                            }
                        }
                    }
                }
                actor->f56 = (actor->f56 + actor->f52) & 0xFFF;
                func_8002FEA4((u8 *)actor, actor->f44, 0, 0);
                return;
            }
            actor->f44 = 0;
            actor->f52 = 0;
            actor->state = 3;
            actor->f0B = 0;
            return;
        case 3:
            if (actor->fA7 == -1) {
                *(u16 *)work |= 1;
                return;
            }
            break;
        case 4:
            if (*(u16 *)(work + 4) & 1) { /* PS1-layout */
                func_8011CF8C(actor);
            }
            step_size = 0x20;
            if (!(*(u16 *)work & 0x400)) {
                step_size = 0x10;
            }
            func_8011D0E8(actor, 2, step_size);
            count = *(u16 *)(work + 4); /* PS1-layout */
            next_spin = count - 1;
            *(u16 *)(work + 4) = next_spin; /* PS1-layout */
            if (count != 0) {
                if (!(next_spin & 3)) {
                    func_8011C9B0(actor);
                    return;
                }
            } else {
                actor->f44 = 0;
                actor->f52 = 0;
                actor->state = 3;
                actor->f0B = 0;
                return;
            }
            break;
        }
    }
}

/* Entry 10 (0xA) of D_80131998: the object's reaction when the damage it has taken adds up to its type's limit (Stg_actor_apply_hit_damage sets f09 = 0xA). State 0 starts it: animation 0x20, the turn
 * f44 = 0, the counter at +0x444 = 0x1C frames and flag 4 of f440 cleared (the flag Stg_actor_apply_hit_damage needs to add up damage: no new sum during the reaction). Every frame (state 1, also the first) the counter runs down and at 0 or less flags 1 and 4 are set (flag 1
 * makes func_8011AFA0 call Stg_route_choose_move_state and pick the next state, func_8011D6F8), the object moves by f44 * 8 (func_8002FEA4), takes the ground height func_80048E6C finds as pos.y (and the word f20),
 * and when that height is more than 0x20 away from the halfword at +0x2E (the y of the position copy at +0x2C..+0x33, with the words +0x34..+0x40 behind it) it goes back to that saved position and
 * its fixed-point words (+0x1C..+0x28). The name is open: "stagger" is a guess from the animation and the counter. */
void func_8011C5D8(StgRec *obj) {
    s32 y;
    s32 saved_y;
    s32 dy;
    s32 ground;
    u16 *blk = (u16 *)((u8 *)obj + 0x440); /* PS1-layout: the block at +0x440, flags +0, counter +4 */

    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->fAC = 0x20;
        obj->f44 = 0;
        *(u16 *)((u8 *)obj + 0x444) = 0x1C; /* PS1-layout */
        *(u16 *)((u8 *)obj + 0x448) = 0; /* PS1-layout */
        obj->f440 &= 0xFFFB;
        /* fall through */
    case 1:
        blk[2] -= 1;
        if ((s16)blk[2] <= 0) {
            blk[0] |= 5;
        }
        func_8002FEA4((u8 *)obj, (s32)((u32)(s32)obj->f44 << 3), 0, 0);
        func_8004B414((u8 *)obj);
        ground = func_80048E6C((u8 *)obj);
        obj->pos.y = ground;
        obj->f20 = (u32)ground << 16;
        y = obj->pos.y;
        saved_y = *(s16 *)((u8 *)obj + 0x2E); /* PS1-layout */
        dy = y - saved_y;
        if (dy >= 0) {
            if (dy < 0x21) {
                return;
            }
            goto copy;
        }
        if (saved_y - y >= 0x21) {
copy:
            *(St05P8 *)&obj->pos = *(St05P8 *)((u8 *)obj + 0x2C); /* PS1-layout */
            obj->f1C = *(s32 *)((u8 *)obj + 0x34); /* PS1-layout */
            obj->f20 = *(u32 *)((u8 *)obj + 0x38); /* PS1-layout */
            obj->f24 = *(u32 *)((u8 *)obj + 0x3C); /* PS1-layout */
            obj->f28 = *(u32 *)((u8 *)obj + 0x40); /* PS1-layout */
        }
        break;
    }
}

void func_8001B33C(void);
extern StgPos D_80131A1C;
extern u8 D_80131A4C[12];

/* Step of an effect object (stage 05): on a non-negative life it sets scene flag 0x660 and calls func_8001B33C. State 0 loads the position from D_80131A1C and its 16.16 copy; state 1 (0x30
 * frames) marks the sparks: every fourth frame it spawns an effect (kind 7) at one of the vectors f180[D_80131A4C[f0B >> 2]] and sets the byte at 0xF9 + 4 * that index; state 2 turns f46 by 0x80 per frame
 * and moves until f180[0].vy reaches -0x64; state 3 spawns the final effect (kind 7, id 0x24) at the position with y = -1 and hands the object over (f08 = 2, state 0). */
void func_8011C720(StgRec *obj) {
    StgFx *fx;
    StgPos p;
    u32 idx;
    /* NEEDED (formlint): local `t`: u16 -> u32: 1 differing line. */
    /* NEEDED (formlint): local `t`: u16 -> s32: 1 differing line. */
    u16 t; /* f46 + 0x80 as an unsigned halfword: the stored value and the s16 argument come from one register (matching form) */
    s32 off; /* idx * 4 kept in its own variable: written inline, the base and the offset are added in the other order (matching form) */
    /* NEEDED (formlint): local `next`: u8 -> u32: 9 differing lines. */
    /* NEEDED (formlint): local `next`: u8 -> s32: 9 differing lines. */
    u8 next; /* state + 1 read before the position copy is used: stored last, but a direct state++ there is scheduled after the loads (matching form) */

    if (((PL_WORK *)D_800B51B0)->life >= 0) {
        func_8001DA8C(0x660);
        func_8001B33C();
    }
    switch (obj->state) {
    case 0:
        obj->pos = D_80131A1C;
        next = obj->state + 1;
        obj->f1C = (u32)obj->pos.x << 0x10;
        obj->f20 = (u32)obj->pos.y << 0x10;
        obj->f24 = (u32)obj->pos.z << 0x10;
        obj->state = next;
        break;
    case 1:
        obj->fAC = 0x20;
        if (!(obj->f0B & 3)) {
            fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                fx->kind = 7;
                fx->f2 = 0x80;
                fx->f3 = 2;
                idx = D_80131A4C[obj->f0B >> 2];
                off = idx * 4;
                p = *(StgPos *)&obj->f180[idx];
                fx->f38 = p;
                *((s8 *)obj + off + 0xF9) = -1; /* PS1-layout */
            }
        }
        obj->f0B = obj->f0B + 1;
        if (obj->f0B >= 0x30) {
            obj->f0B = 0;
            obj->f46 = 0;
            obj->state = obj->state + 1;
        }
        break;
    case 2:
        t = obj->f46 + 0x80;
        obj->f46 = t;
        /* NEEDED (formlint): cast `(s16)` removed (expression): 7 differing lines, size 656 -> 652 B. */
        func_8002FEA4((u8 *)obj, 0, (s16)t, 0);
        if (obj->f180[0].vy >= -0x64) {
            obj->state = obj->state + 1;
        }
        break;
    case 3:
        p = obj->pos;
        p.y = -1;
        fx = (StgFx *)func_80031618();
        if (fx != NULL) {
            fx->kind = 7;
            fx->f2 = 0x80;
            fx->f3 = 0x24;
            fx->f38 = p;
        }
        obj->f08 = 2;
        obj->f09 = 0;
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        func_80052528((s32)PS1_A(obj));
        break;
    }
}

void func_80030934(u8 *, u8 *, s32, s32);
void func_80030EE8(u8 *, StgPos *, s32);
void func_8011D044(StgRec *arg0, s32 arg1);

/* Spawns the shot effect of the object func_8011BCF4 steps: a kind-3 record (byte +2 = 1, +4 = 0, +0xF = bit 0 of the byte +0x528) from the pool of func_80031518. The shot flies along
 * the object's heading f56 plus 0x800 plus a spread taken from the low bits of f442 (none when +0x528 has bit 0; 5 bits, or 7 bits when it has bit 1 too); its start (halfwords +0xC4..+0xC8, also copied to the
 * player record's fC4) lies f520 (word at +0x520) units along that direction from the object, at the player's height f3AA (+0x50 when +0xF is 1), and its fixed-point position (+0x1C..+0x24, then rounded by
 * func_80030150) is the object's f180[0] plus a small step in that direction. +0xF is 1: func_80030934 aims it at the player (the turn is the halfword +0x526 << 9) and the sound is 0xCE; else func_80030EE8 does and
 * the sound is 0xE3. The speed (0x28 / 0x78 or 0x60 / 0x80) is the larger one while bit 1 of +0x528 is set. Last, func_8011D044 adds the follow-up effect (its flag is bit 0 of +0x528). */
void func_8011C9B0(StgRec *rec) {
    StgRec *made; /* the pool record func_80031518 hands out (0 when the pool is full) */
    StgRec *e;
    s32 ang;
    /* Widening `spread`: s16 -> s32: formlint 7 differing lines, size 692 -> 684 B. */
    s16 spread;
    s32 c;
    s32 sn;
    PL_WORK *pl;
    u8 *flags;

    made = (StgRec *)func_80031518();
    flags = (u8 *)rec + 0x440; /* PS1-layout */
    pl = (PL_WORK *)D_800B51B0;
    e = made; /* a second name for the pointer: needed for the match (the permuter's finding) */
    if (e != NULL) {
        e->f00 = 3;
        e->f02 = 1;
        e->f04 = 0;
        e->f0F = rec->pad502[0x26] & 1;
        spread = e->f0F == 0 ? (!(rec->pad502[0x26] & 2) ? (*(u16 *)(flags + 2) & 0x1F) - 0x10 : (*(u16 *)(flags + 2) & 0x7F) - 0x40) : 0; /* PS1-layout */
        ang = spread + 0x800;
        c = rcos(rec->f56 + ang);
        sn = rsin(rec->f56 + ang);
        ((StgPos *)((u8 *)rec + 0xC4))->x = rec->pos.x + ((u32)(sn * *(s32 *)(flags + 0xE0)) >> 0xC); /* PS1-layout */
        if ((s8)e->f0F == 1) {
            /* Caching pl->f3AA: formlint 32 differing lines, size 692 -> 684 B. */
            ((StgPos *)((u8 *)rec + 0xC4))->y = pl->f3AA + 0x50; /* PS1-layout */
        } else {
            ((StgPos *)((u8 *)rec + 0xC4))->y = pl->f3AA; /* PS1-layout */
        }
        ((StgPos *)((u8 *)rec + 0xC4))->z = rec->pos.z + ((u32)(c * *(s32 *)(flags + 0xE0)) >> 0xC); /* PS1-layout */
        if ((s8)e->f0F == 1) {
            e->f1C = rec->f180[0].vx + ((sn * 3) >> 5);
            e->f20 = rec->f180[0].vy - 0x3C;
            e->f24 = rec->f180[0].vz + ((c * 3) >> 5);
        } else {
            e->f1C = rec->f180[0].vx + (sn >> 4);
            e->f20 = rec->f180[0].vy + 0x100;
            e->f24 = rec->f180[0].vz + (c >> 4);
        }
        e->f1C = (u32)e->f1C << 0x10;
        e->f20 = (u32)e->f20 << 0x10;
        e->f24 = (u32)e->f24 << 0x10;
        func_80030150(((StgMotionArr *)e)->fix.values, ((StgMotionArr *)e)->pos.values);
        pl->fC4.x = ((StgPos *)((u8 *)rec + 0xC4))->x; /* PS1-layout */
        pl->fC4.y = ((StgPos *)((u8 *)rec + 0xC4))->y; /* PS1-layout */
        pl->fC4.z = ((StgPos *)((u8 *)rec + 0xC4))->z; /* PS1-layout */
        if ((s8)e->f0F != 0) {
            func_80030934((u8 *)e, (u8 *)pl, (flags[0xE8] /* PS1-layout */ & 2) ? 0x78 : 0x28, *(s16 *)(flags + 0xE6) << 9); /* PS1-layout */
            func_8001A050(0xCE, &rec->pos);
        } else {
            func_80030EE8((u8 *)e, &pl->fC4, (flags[0xE8] & 2) ? 0x80 : 0x60); /* PS1-layout */
            func_8001A050(0xE3, &rec->pos);
        }
        func_8011D044(e, flags[0xE8] & 1); /* PS1-layout */
    }
}

s32 func_800302E4(u8 *, u8 *);
void func_80037738(s32 a, s32 b);

/* Called by func_8011BF0C on even counts: spawns fx kind 7 on the ground ahead of the record (distance (state + 4) << 6 along
 * f56 + 0x800). Clears mask 0x40 of f440 (ends the wave) when it is past range (state >= 0x3D), when func_80049C54 hits a tile
 * (then func_80037738(hit, 0x190)) or when the height probe is below -0x80. With no fx record it still probes address 0x24 (aborts on PC). */
#ifdef NON_MATCHING
/* FUNCTIONAL: the defined plain form is 39 lines off / score 426, 440 B against
 * 440 B, so the closer-only task rule retains this early flag pointer and reused
 * address/cosine local. The new fixture checks successful allocation and kills
 * the state-boundary mutant; allocation failure is a separately recorded abort. */
void St05_step_ground_wave(StgRec *rec) {
    StgFx *effect;
    s32 pos; /* PS1 address of the new effect's position (+0x14), 0 while there is no effect; it also holds the rcos result meanwhile (one variable for both, as the original's register allocation has it) */
    StgPos position;
    s32 hit_mask;
    s32 radial_product;
    u16 *flags = &rec->f440; /* the flag word's address taken up front, held in a register across the calls: needed for the match */

    pos = 0;
    effect = (StgFx *)func_80031618();
    if (effect != NULL) {
        effect->kind = 7;
        effect->f2 = 0x80;
        effect->f3 = 0xFE;
        pos = rcos(rec->f56 + 0x800);
        PS1_RESIDUE(position.w);
        radial_product = rsin(rec->f56 + 0x800) * (rec->state + 4);
        position.x = rec->pos.x + (radial_product >> 6);
        position.y = -1;
        position.z = rec->pos.z + ((pos * (rec->state + 4)) >> 6);
        pos = (s32)PS1_A(effect) + 0x14;
        effect->f38 = position;
    }
    if ((u32)func_800302E4((u8 *)&rec->pos, PS1_P(u8, pos + 0x24)) > *(u32 *)((u8 *)rec + 0x520) + 0x200 && rec->state >= 0x3D) { /* PS1-layout */
        rec->f440 &= 0xFFBF;
    }
    pos += 0x24; /* the effect's position copy at +0x38 */
    hit_mask = func_80049C54(PS1_P(u8, pos), PS1_P(u8, pos), NULL, 0xFFFF);
    if (hit_mask != 0) {
        if ((s16)func_80037BB4(hit_mask) != 0) { /* The asm tests the low signed halfword. */
            func_80037738(hit_mask, 0x190);
            *flags &= 0xFFBF;
        } else if (func_80048EA4(PS1_P(u8, pos), NULL, 0, *((u8 *)effect + 1)) < -0x80) { /* PS1-layout: the unnamed byte at +1 */
            *flags &= 0xFFBF;
        }
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text_8011A194", St05_step_ground_wave);
#endif

extern StgPos D_800B5274; /* the player record's fC4 (PL_WORK +0xC4), its own symbol in the original */

/* Allocate a child and launch it toward a radius/heading-selected point
 * around the player, copying the source vector to its fixed position. */
#ifdef NON_MATCHING
/* FUNCTIONAL: raw stores followed by shifted readbacks remain a device.
 * Fresh typed motion view is 24 lines / score 1240 / 340 B versus 5 lines /
 * 368 B. Independent fixture passes 31,201 checks, including failed allocation. */
void Stg_spawn_player_orbit_shot(StgRec *rec) {
    StgRec *child;
    StgPos *target;
    u16 heading;
    s32 cosine;
    s32 sine;
    s32 radius;

    child = (StgRec *)func_80031518();
    if (child != NULL) {
        child->f00 = 3;
        child->f02 = 1;
        child->f04 = 0;
        child->f0F = 1;
        heading = *(u16 *)((u8 *)rec + 0x442); /* PS1-layout */
        cosine = rcos(heading & 0xFFF);
        sine = rsin(heading & 0xFFF);
        radius = (((u32)heading << 0x12) >> 0x16) + 0x80;
        target = (StgPos *)((u8 *)rec + 0xC4); /* PS1-layout */
        target->x = ((PL_WORK *)D_800B51B0)->pos.x + ((sine * radius) >> 0xC);
        target->y = ((PL_WORK *)D_800B51B0)->pos.y;
        target->z = ((PL_WORK *)D_800B51B0)->pos.z + ((cosine * radius) >> 0xC);
        child->f1C = rec->f180[0].vx;
        child->f20 = rec->f180[0].vy - 0x104;
        child->f24 = rec->f180[0].vz; /* all three raw stores come before the shifts, read back from the record: the other order schedules differently */
        child->f1C = (u32)child->f1C << 0x10;
        child->f20 = (u32)child->f20 << 0x10;
        child->f24 = (u32)child->f24 << 0x10;
        func_80030150(((StgMotionArr *)child)->fix.values, ((StgMotionArr *)child)->pos.values);
        ((PL_WORK *)D_800B51B0)->fC4.x = target->x;
        ((PL_WORK *)D_800B51B0)->fC4.y = target->y;
        ((PL_WORK *)D_800B51B0)->fC4.z = target->z;
        func_80030934((u8 *)child, D_800B51B0, 0x32, 0);
        func_8001A050(0xCE, &rec->pos);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text_8011A194", Stg_spawn_player_orbit_shot);
#endif

/* Tries to allocate four kind-3 effects with func_80031618; a full pool skips that effect.
 * Reads x/z halfwords at obj + 0x198/0x19C, then every 0x18 bytes, and sets each effect's y to -0x14.
 * Object-state routines in this file call it. The visual meaning of kind 3 is unknown, so the function keeps its address name. */
void func_8011CF8C(StgRec *obj) {
    s16 i; /* NEEDED (formlint): s32 gives 39 differing lines, 184 -> 172 B; the asm sign-extends the counter by 16. */
    StgFx *fx;

    for (i = 0; i < 4; i++) {
        fx = (StgFx *)func_80031618();
        if (fx != NULL) {
            u8 *step = (u8 *)obj + (i + 1) * 0x18; /* PS1-layout: the (i + 1)-th 0x18-byte step from the record's start */

            fx->kind = 3;
            fx->f2 = 0x83;
            *((u8 *)fx + 4) = 0; /* PS1-layout: the unnamed byte at 0x04 */
            fx->f3 = 3;
            fx->f1C = *(u16 *)(step + 0x180); /* PS1-layout */
            fx->f1E = -0x14;
            fx->f20 = *(u16 *)(step + 0x184); /* PS1-layout */
        }
    }
}

/* Makes an effect record (func_80031618; nothing happens when the pool is full) with kind 1. When the low byte of variant is 0 it
 * gets f2 0x84, f3 1 and f0C 0x20, else f2 0x83 and f3 3; the byte at +4 is cleared in both. Its f1C, f1E and f20
 * halfwords are the x, y and z halfwords of the record's position. */
void func_8011D044(StgRec *obj, s32 variant) {
    StgFx *fx;

    fx = (StgFx *)func_80031618();
    if (fx == NULL) {
        return;
    }
    /* NEEDED (formlint): mask `& 0xFF` removed (expression): 2 differing lines. */
    if (!(variant & 0xFF)) {
        fx->kind = 1;
        fx->f2 = 0x84;
        fx->f3 = 1;
        *((u8 *)fx + 4) = 0; /* PS1-layout: the unnamed byte at 0x04 */
        fx->f0C = 0x20;
    } else {
        fx->kind = 1;
        fx->f2 = 0x83;
        *((u8 *)fx + 4) = 0; /* PS1-layout: the unnamed byte at 0x04 */
        fx->f3 = 3;
    }
    fx->f1C = *(u16 *)&((StgMove *)obj)->pos.x;
    fx->f1E = *(u16 *)&((StgMove *)obj)->pos.y;
    fx->f20 = *(u16 *)&((StgMove *)obj)->pos.z;
}

extern u8 D_800B5558[];

/* Adjusts the record's heading by the answer of func_80030418 (asm): copies the 6 bytes at D_800B5558 into the player record's fC4 (D_800B5274) and the record's f180[0]
 * vector into its own fC4, stores query_value, 9 and 4 as the halfwords at +0x508, +0x50A and +0x50C, and calls func_80030418 with the record, the player record, the halfwords at +0x508
 * and the words at +0x510. Unless bit 1 of its result is set, the heading f56 (12 bits) goes down by turn_step when bit 0 is set and up otherwise (kept to 12 bits). Returns the result. What
 * func_80030418 computes is not known, so the function keeps its address name; query_value is only known to be passed through. */
s32 func_8011D0E8(StgRec *obj, s32 query_value, s32 turn_step) {
    s32 result;

    D_800B5274 = *(StgPos *)D_800B5558;
    *(StgPos *)((u8 *)obj + 0xC4) = *(StgPos *)((u8 *)obj + 0x180); /* PS1-layout */
    *(s16 *)((u8 *)obj + 0x50A) = 9; /* PS1-layout */
    *(s16 *)((u8 *)obj + 0x508) = query_value; /* PS1-layout */
    *(s16 *)((u8 *)obj + 0x50C) = 4; /* PS1-layout */
    result = func_80030418((u8 *)obj, D_800B51B0, (s16 *)((u8 *)obj + 0x508) /* PS1-layout */, (s32 *)((u8 *)obj + 0x510) /* PS1-layout */);
    if (!(result & 2)) {
        if (result & 1) {
            obj->f56 = obj->f56 - turn_step;
        } else {
            obj->f56 = obj->f56 + turn_step;
        }
        obj->f56 = obj->f56 & 0xFFF;
    }
    return result;
}


/* Chooses the next movement state from the actor flags, route indices and player position.
 * Updates the turn subrecord, countdown and state; calls the bearing and movement helpers.
 * D_80131A14 holds route positions; the actor's game identity is unknown. */
#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by the native test src/pc/functest/st05_Stg_route_choose_move_state.c (pc_functest). Matching stopped at 73 differing lines (920 against 928 bytes; absolute angle-gap comparison, m7-stageasm53): the original keeps a copy of the wanted angle apart from the one it increments, and does not merge the tails of the two angle arms (docs/hard.md). */
void Stg_route_choose_move_state(StgRec *rec) {
    u8 *state_data = (u8 *)rec + 0x440; /* PS1-layout: the sub-record */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 angle, heading, gap, around, wanted, current;

    *(u16 *)(state_data + 4) = 0; /* PS1-layout */
    switch (rec->f09) {
    case 1:
        wanted = state_data[0xEE]; /* PS1-layout */
        current = state_data[0xED]; /* PS1-layout */
        if (current == wanted) {
            break;
        }
        angle = (s32)((u32)(current - wanted + 4) << 10);
        if (wanted == 3) {
            angle += 0x800;
        }
        angle &= 0xFFF;
        heading = rec->f56;
        around = angle - (heading - 0x1000);
        gap = angle - heading;
        if (around < (gap < 0 ? -gap : gap)) {
            angle += 0x1000;
        }
        *(StgPos *)(state_data + 0xB8) = rec->pos; /* PS1-layout */
        *(StgPos *)(state_data + 0xC0) = D_80131A14[state_data[0xED]]; /* PS1-layout */
        *(s16 *)(state_data + 0xC6) = angle; /* PS1-layout */
        *(u16 *)(state_data + 0xBE) = rec->f56; /* PS1-layout */
        if (rec->pos.x == D_80131A14[state_data[0xED]].x && rec->pos.z == D_80131A14[state_data[0xED]].z) { /* PS1-layout */
            rec->f09 = 3;
        } else {
            rec->f09 = 5;
            state_data[0xE8] = 0; /* PS1-layout */
            *(u16 *)state_data |= 0x40;
        }
        break;
    case 3:
        *(u16 *)(state_data + 4) = 10; /* PS1-layout */
        func_8011D6F8(rec);
        break;
    case 5:
        if (*(u16 *)state_data & 0x40) {
            rec->f09 = 3;
            *(u16 *)state_data &= 0xFFBF;
        } else {
            rec->f09 = 1;
            *(u16 *)(state_data + 4) = 0x1E; /* PS1-layout */
        }
        break;
    case 6:
        rec->f09 = 1;
        *(u16 *)(state_data + 4) = 0xF; /* PS1-layout */
        break;
    case 7:
        rec->f09 = 1;
        *(u16 *)(state_data + 4) = 0x1E; /* PS1-layout */
        break;
    case 8:
        rec->f09 = 1;
        *(u16 *)(state_data + 4) = 0x5A; /* PS1-layout */
        break;
    case 9:
        if ((*(u16 *)state_data & 0x200) && rec->pos.x == D_80131A14[1].x && rec->pos.z == D_80131A14[1].z) {
            rec->f09 = 1;
            *(u16 *)((u8 *)rec + 0xA) = 0; /* PS1-layout: the halfword over state and f0B */
            *(u16 *)(state_data + 4) = 10; /* PS1-layout */
            break;
        }
        *(StgPos *)(state_data + 0xB8) = rec->pos; /* PS1-layout */
        *(StgPos *)(state_data + 0xC0) = D_80131A14[state_data[0xEE]]; /* PS1-layout */
        *(s16 *)(state_data + 0xC6) = func_80031198((SVECTOR *)(state_data + 0xC0), (SVECTOR *)&pl->pos); /* PS1-layout */
        *(u16 *)(state_data + 0xBE) = rec->f56; /* PS1-layout */
        state_data[0xE8] = 0; /* PS1-layout */
        rec->f09 = 5;
        break;
    case 10:
        *(u16 *)state_data &= 0xFFBF;
        if (rec->f6E <= 0) {
            *(u16 *)state_data &= 0xFF3F;
            rec->f09 = 0xB;
            *(u16 *)((u8 *)rec + 0xA) = 0; /* PS1-layout */
            break;
        }
        if (state_data[0xED] == state_data[0xEE]) { /* PS1-layout */
            rec->f09 = 1;
            *(u16 *)((u8 *)rec + 0xA) = 0; /* PS1-layout */
            *(u16 *)(state_data + 4) = 1; /* PS1-layout */
            break;
        }
        *(StgPos *)(state_data + 0xB8) = rec->pos; /* PS1-layout */
        *(StgPos *)(state_data + 0xC0) = D_80131A14[state_data[0xED]]; /* PS1-layout */
        *(s16 *)(state_data + 0xC6) = func_80031198((SVECTOR *)(state_data + 0xC0), (SVECTOR *)&pl->pos); /* PS1-layout */
        *(u16 *)(state_data + 0xBE) = rec->f56; /* PS1-layout */
        state_data[0xE8] = 0; /* PS1-layout */
        rec->f09 = 5;
        break;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text_8011A194", Stg_route_choose_move_state);
#endif

/* Looks at the record's bytes +0x52D (a kind, 0 to 3) and +0x52C (a current value) and the low 2 bits of the halfword
 * +0x442. For a matching pair it stores 0 to 3 in the byte +0x52E and returns 1, else returns 0. Kind 0 stores 1 for
 * values 1, 5 and 8 (or 4 with the low bits 0). Kind 1 stores 0 for 0 (or 4 with the low bits 0), 2 for 2 (or 5 with the
 * low bits 0) and 3 for 3 and 0xE (or 8 with the low bits 0). Kind 2 stores 1 for 1, 4 and 8 (or 5 with the low bits 0).
 * Kind 3 stores 1 for 1, 4 and 5 (or 8 with the low bits 0). */
s32 func_8011D580(StgRec *obj) {
    u8 *p = (u8 *)obj + 0x440; /* PS1-layout */
    s32 ret = 0;
    s32 kind = *(u8 *)((u8 *)obj + 0x52D); /* PS1-layout */
    /* NEEDED (formlint): local `cur`: u8 -> u32: 30 differing lines, size 376 -> 356 B. */
    /* NEEDED (formlint): local `cur`: u8 -> s32: 30 differing lines, size 376 -> 356 B. */
    u8 cur = *(u8 *)((u8 *)obj + 0x52C); /* PS1-layout */
    s32 t0 = *(u16 *)((u8 *)obj + 0x442) & 3; /* PS1-layout */
    s32 t2 = t0; /* the original keeps a second copy for case 1 */

    switch (kind) {
    case 0:
        if (cur == 1 || cur == 5 || cur == 8 || (cur == 4 && t0 == 0)) {
            p[0xEE] = 1; /* PS1-layout */
            ret = 1;
        }
        break;
    case 1:
        if (cur == 0 || (cur == 4 && t2 == 0)) {
            p[0xEE] = 0; /* PS1-layout */
            ret = 1;
        } else if (cur == 2 || (cur == 5 && t2 == 0)) {
            p[0xEE] = 2; /* PS1-layout */
            ret = 1;
        } else if (cur == 3 || cur == 0xE || (cur == 8 && t2 == 0)) {
            p[0xEE] = 3; /* PS1-layout */
            ret = 1;
        }
        break;
    case 2:
        if (cur == 1 || cur == 4 || cur == 8 || (cur == 5 && t0 == 0)) {
            p[0xEE] = 1; /* PS1-layout */
            ret = 1;
        }
        break;
    case 3:
        if (cur == 1 || cur == 4 || cur == 5 || (cur == 8 && t0 == 0)) {
            p[0xEE] = 1; /* PS1-layout */
            ret = 1;
        }
        break;
    }
    return ret;
}

/* Picks the next state of the object (func_8011B3FC calls it at the end of its state 2): with the row
 * ((word at +0x520 << 6) >> 16, a signed 16-bit field) at 6 or more the state f09 becomes 1. Otherwise the halfword +0xA is cleared and f09 is the byte of the 6 x 4 table D_80131A34
 * at [row][halfword +0x442 & 3]; unless that is 9, and func_8011D0E8(obj, 9, 0) does not return bit 2, the object turns to the player: the position (+0x14) is copied to +0x4F8, the 8-byte
 * entry D_80131A14[byte +0x52E] to +0x500, the bearing of +0x500 to the player (func_80031198) is stored in the halfword +0x506, the byte +0x528 is cleared, f09 = 5, +0xA is
 * cleared and the heading f56 goes to +0x4FE. The odd spelling (the temporaries tbl and self, `(u8 *)obj` in most places and `o` in one) is what the permuter found to match. */
extern u8 D_80131A34[][4];

void func_8011D6F8(StgRec *obj) {
    u8 *o = (u8 *)obj; /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    u8 *tbl;
    StgRec *self;
    s32 row = (s32)(*(u32 *)((u8 *)obj + 0x520) << 6) >> 16; /* PS1-layout */

    if (row >= 6) {
        obj->f09 = 1;
    } else {
        obj->f09 = (tbl = D_80131A34[row])[*(u16 *)((u8 *)obj + 0x442) & 3]; /* PS1-layout */
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        if (obj->f09 != 9 && !(func_8011D0E8(obj, 9, 0) & 2)) {
            *(StgPos *)((u8 *)obj + 0x4F8) = obj->pos; /* PS1-layout */
            *(StgPos *)(o + 0x500) = D_80131A14[((u8 *)obj)[0x52E]]; /* PS1-layout */
            *(s16 *)((u8 *)obj + 0x506) = func_80031198((SVECTOR *)((u8 *)obj + 0x500), (SVECTOR *)&pl->pos); /* PS1-layout */
            ((u8 *)obj)[0x528] = 0; /* PS1-layout */
            obj->f09 = 5;
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
            self = obj;
            *(u16 *)((u8 *)obj + 0x4FE) = self->f56; /* PS1-layout */
        }
    }
}


/* Registers eight damage areas and one more for the record (always returns 1). The halfword +0x448 is first set from the
 * byte +0xA of the entry that the table D_8009884C holds at the record's f02. For each i from 0 to 7 the 8 bytes at
 * +0x198 + i * 0x18 (i below 4) or +0x130 + i * 0x18 are copied to +0x4F0 and passed to func_800341BC(+0x4F0, 0xC8, 0,
 * 0x8000, f01, +0x450 + i * 16, halfword +0x448 | 0x4880000, 0x800000, 0). Last the 8 bytes at +0x180 are copied to
 * +0x4F0, the halfwords +0x4F0 and +0x4F4 get rsin and rcos of (f56 + 0x800) >> 5 added, and func_800341BC is called
 * once more with +0x4D0 as its record. */
s32 func_8011D830(StgRec *obj) {
    u8 *s = (u8 *)obj + 0x440; /* PS1-layout: the effect sub-record */
    /* NEEDED (formlint): local `i`: s16 -> s32: 77 differing lines, size 476 -> 452 B. */
    s16 i; /* halfword index: the asm re-extends it (sll/sra 16) each pass */

    *(s16 *)(s + 8) = PS1_P(u8, *PS1_P(u32, D_8009884C + obj->f02 * 4))[0xA]; /* PS1-layout */
    for (i = 0; i < 8; i++) {
        /* e is formed in each arm: one shared pointer is hoisted and the addu operands swap */
        if (i < 4) {
            u8 *e = (u8 *)obj + i * 0x18;
            *(St05P8 *)(s + 0xB0) = *(St05P8 *)(e + 0x198); /* PS1-layout */
        } else {
            u8 *e = (u8 *)obj + i * 0x18;
            *(St05P8 *)(s + 0xB0) = *(St05P8 *)(e + 0x130); /* PS1-layout */
        }
        func_800341BC(s + 0xB0 /* PS1-layout */, 0xC8, 0, 0x8000, obj->f01, s + 0x10 /* PS1-layout */ + i * 16, *(u16 *)(s + 8) /* PS1-layout */ | 0x4880000, 0x800000, 0);
    }
    *(St05P8 *)(s + 0xB0) = *(St05P8 *)((u8 *)obj + 0x180); /* PS1-layout */
    *(u16 *)(s + 0xB0) += rsin(obj->f56 + 0x800) >> 5; /* PS1-layout */
    *(u16 *)(s + 0xB4) += rcos(obj->f56 + 0x800) >> 5; /* PS1-layout */
    func_800341BC(s + 0xB0 /* PS1-layout */, 0xC8, 0, 0x8000, obj->f01, s + 0x90 /* PS1-layout */, *(u16 *)(s + 8) /* PS1-layout */ | 0x4880000, 0x800000, 0);
    return 1;
}

/* PS1-layout views of the stage record for Stg_actor_apply_hit_damage. StgDmgRows: the 8-byte vectors from 0x180 as one run of 14 (StgRec declares f180[11], and this
 * function's rows reach the pad halfword of the 14th, +0x1EE; the view keeps a bounds-checked build in bounds). StgDmgSub: the damage block at +0x440. */
#define HIT_DAMAGE_MASK 0xFFFFFF /* the damage: the low 24 bits of a hit word (StgHitRow), not an OT link */
typedef struct {
    u8 head[0x180];
    SVECTOR row[14]; /* 0x180; the pad halfword of each is a brightness */
} StgDmgRows;
PS1_LAYOUT(StgDmgRows, 0x1F0);
typedef struct {
    u32 w; /* the damage in the low 24 bits (HIT_DAMAGE_MASK); it counts with bit 0x08000000 or 0x10000000 */
    u8 pad[12];
} StgHitRow;
PS1_LAYOUT(StgHitRow, 0x10);
typedef struct {
    u16 flags;        /* +0x00 (the record's f440) */
    u8 pad2[8];
    u16 sum;          /* +0x0A (record +0x44A), the damage added up while flag 4 is set */
    u8 padC[4];
    StgHitRow hit[9]; /* +0x10 (record +0x450) */
    u8 padA0[0x4D];
    u8 leave;         /* +0xED (record +0x52D), 1: the object leaves at 0 hit points */
    u8 padEE[2];
} StgDmgSub;
PS1_LAYOUT(StgDmgSub, 0xF0);

/* Apply the actor's nine queued hit rows while f440 mask 2 is set.
 * Update hit points, reaction sounds, and the type-specific health thresholds.
 * Mode 3 uses the rows for sound cues; the other modes can also change state. */
/* MATCHING (m7-swfix16; was FUNCTIONAL, "matching not tried"): the two groups are loops of their own with an s16 counter, the hit words are a typed
 * row array of the damage block (held in a pointer), each row store indexes the vectors with its own `i * 3 + n` (an ARRAY_REF: cc1 keeps the
 * `+ n` before the multiply as the original does), and the hit word is read twice where the test needs it. Measured in place with
 * tools/diff.py Stg_actor_apply_hit_damage --unit st05/text_8011A194 (the FUNCTIONAL form with --nonmatching): the FUNCTIONAL form, 171 differing lines,
 * 744 vs 1004 B; the two loops and the block pointer with byte-offset stores, 74 lines, 948 B; the row index in a variable of its own, 82 (same
 * size); the stores as vector elements indexed by a shared `k = i * 3`, 52; the typed hit rows, 49; the hit word read twice, 34, 1000 B; mode
 * 3 the same way, 31, 996 B; each store with its own `i * 3 + n`, MATCH. The row view held in a local pointer instead of the cast: 57, 1008 B. */
s32 Stg_actor_apply_hit_damage(StgRec *obj) {
    StgDmgSub *sub = (StgDmgSub *)((u8 *)obj + 0x440); /* PS1-layout */
    s32 sum = 0;
    s16 i; /* s16: as an s32, 139 differing lines, 932 B (tools/formlint.py); asm: `sll v0,s1,16; sra a1,v0,16` narrows the counter (s1/a1) that an addiu steps */
    u32 hit_word;
    s32 damage;
    s32 sound;
    s16 total; /* s16: as an s32, 2 differing lines (tools/formlint.py) */
    u8 *kind_info;

    obj->fB2 = obj->f6E;
    if (obj->f09 != 3) {
        for (i = 0; i < 4; i++) {
            damage = sub->hit[i].w & HIT_DAMAGE_MASK;
            if (damage != 0 && (sub->hit[i].w & 0x18000000)) {
                obj->f6E -= damage;
                ((StgDmgRows *)obj)->row[i * 3 + 1].pad = 0x7FFF;
                ((StgDmgRows *)obj)->row[i * 3 + 2].pad = 0x7FFF;
                ((StgDmgRows *)obj)->row[i * 3 + 3].pad = 0x7FFF;
                if (i == 0) {
                    sum += damage;
                    sound = 0xA2;
                } else {
                    sound = 0xA0;
                }
                func_8001A050(sound, &obj->pos);
            }
        }
        for (i = 4; i < 8; i++) {
            damage = sub->hit[i].w & HIT_DAMAGE_MASK;
            if (damage != 0 && (sub->hit[i].w & 0x18000000)) {
                obj->f6E -= damage;
                ((StgDmgRows *)obj)->row[(i - 4) * 3 + 1].pad = 0x7FFF;
                ((StgDmgRows *)obj)->row[(i - 4) * 3 + 2].pad = 0x7FFF;
                ((StgDmgRows *)obj)->row[(i - 4) * 3 + 3].pad = 0x7FFF;
                if (i == 4) {
                    sum += damage;
                    sound = 0xA2;
                } else {
                    sound = 0xA0;
                }
                func_8001A050(sound, &obj->pos);
            }
        }
        hit_word = sub->hit[8].w;
        damage = hit_word & HIT_DAMAGE_MASK;
        if (damage != 0 && (hit_word & 0x18000000)) {
            ((StgDmgRows *)obj)->row[0].pad = 0x7FFF;
            ((StgDmgRows *)obj)->row[13].pad = 0x7FFF;
            obj->f6E -= damage;
            func_8001A050(0xA0, &obj->pos);
        }
        if ((s8)obj->f74 == 1) {
            sum = 0;
        }
    } else {
        for (i = 0; i < 9; i++) {
            damage = sub->hit[i].w & HIT_DAMAGE_MASK;
            if (damage != 0 && (sub->hit[i].w & 0x18000000)) {
                func_8001A050(0xA3, &obj->pos);
            }
        }
    }
    if (obj->fB2 == obj->f6E) {
        return 1;
    }
    if (obj->f6E <= 0) {
        if (sub->leave == 1) {
            sub->flags = (sub->flags | 4) & 0xFF7D; /* read twice: cached in a local, 18 differing lines, 988 B (tools/formlint.py) */
            obj->f09 = 0xB;
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
            return 1;
        }
        obj->f6E = 1;
    }
    if (sub->flags & 4) {
        total = sub->sum + sum;
        sub->sum = total;
        kind_info = PS1_P(u8, PS1_P(u32, D_8009884C)[obj->f02]); /* f02 and the table read again each time: cached, 24 lines, 984 B (tools/formlint.py) */
        if (!(total < kind_info[9] * 4)) { /* PS1-layout */
            obj->f09 = 0xA;
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
            sub->sum = 0;
        }
    }
    kind_info = PS1_P(u8, PS1_P(u32, D_8009884C)[obj->f02]);
    if (!(kind_info[0xB] * 64 < obj->f6E)) { /* PS1-layout */
        sub->flags |= 0x200;
    }
    kind_info = PS1_P(u8, PS1_P(u32, D_8009884C)[obj->f02]);
    if (!(kind_info[0xC] * 64 < obj->f6E)) { /* PS1-layout */
        sub->flags |= 0x400;
    }
    return 1;
}

void func_8002C8CC(u8 *actor, s32 flags8, s32 div64, s32 top2);
extern u32 D_80131A5C[];

/* Runs the state handler that the table D_80131A5C holds at the byte f08 with the record. Then, when the mask 2 of f00 is set and
 * the word at +0x524 is not 0, calls func_8002C8CC(rec, 0x20, 0x200, 0). */
void func_8011DDF8(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    PS1_FN(StgFn, D_80131A5C[obj->f08])(obj);
    /* PS1-layout: record views use the explicit byte offsets below. */
    if ((obj->f00 & 2) && (*(s32 *)((u8 *)obj + 0x524) != 0)) {
        func_8002C8CC((u8 *)obj, 0x20, 0x200, 0);
    }
}

/* One 0x3C0-byte slot of the 16-slot object pool at D_8009F108 (PS1-layout): the flag byte at 0 (bit 0: in use) and the kind byte at 2. */
typedef struct {
    u8 f0;
    u8 f1;
    u8 f2;
    u8 pad3[0x3BD];
} StgPoolSlot;
PS1_LAYOUT(StgPoolSlot, 0x3C0);
extern StgPoolSlot D_8009F108[];
extern s32 D_80131A70[]; /* 8-byte entries: animation number, step count */
extern u8 D_80131B04[];
extern s16 D_8013807C;
extern u32 D_80138088;

/* Scratchpad +0x5C dispatches kind 9 in 0x5A4-byte slots. D_80131A5C
 * uses +0x520 as a pool-slot address and +0x524 to enable the draw queue. */
typedef struct {
    STG_REC_HEAD
    STG_REC_350_GENERIC
    STG_REC_354
    STG_REC_364_GENERIC
    STG_REC_36C_PREFIX
    u8 f4E0[0x14];
    u8 pad4F4[0xC];
    s16 f500;
    u8 pad502[0x1E];
    u32 linked_slot;
    s32 draw_enabled;
} St05Kind9Rec;
PS1_LAYOUT(St05Kind9Rec, 0x528);
STATIC_ASSERT(STG_OFF(St05Kind9Rec, linked_slot) == 0x520, st05_kind9_link);
STATIC_ASSERT(STG_OFF(St05Kind9Rec, draw_enabled) == 0x524, st05_kind9_draw);

/* Set-up step of st05 kind 9: clears its motion fields, sets f56 = f0C * 0x10, scale and colour, f10
 * (D_80131B04) and the ground height (func_80048E6C), starts animation row 0 of D_80131A70 (func_800322A8), keeps in +0x520 the
 * last D_8009F108 pool slot with mask 0x01 and kind 0x2A, clears +0x524 and D_8013807C, stores itself in D_80138088 and steps f08.
 * Calls func_8002F9C4(obj, NULL) first. */
/* FAKEMATCH(F1, edited body): one-statement loop keeps the draw flag clear before the owner store (ruling 2026-11-18). */
void func_8011DE74(StgRec *obj) {
    s32 ground;
    /* NEEDED (formlint): local `slot`: s16 -> s32: 27 differing lines, size 352 -> 324 B. */
    s16 slot; /* a signed halfword, as in the original: an s32 pool index changes the loop code; asm: `sll v0,a0,16; sra v0,v0,16` narrows the counter (a0/v0) that an addiu steps */

    obj->f54 = 0;
    obj->f58 = 0;
    obj->f00 |= 2;
    obj->f56 = obj->f0C * 0x10;
    D_8013807C = 0;
    func_8002F9C4((u8 *)obj, NULL);
    obj->f158 = 0x02000200;
    STG_SET_SCALEZ_COLOUR(obj, 0x200, 0);
    obj->f15E = 0x4210;
    obj->f78 = 0;
    obj->f10 = (s32)PS1_A(D_80131B04);
    ground = func_80048E6C((u8 *)obj);
    obj->pos.y = ground;
    obj->f20 = (u32)ground << 0x10;
    obj->f0D = 0;
    obj->f0E = D_80131A70[1];
    func_800322A8((u8 *)obj, D_80131A70[obj->f0D * 2], 0);
    for (slot = 0; slot < 0x10; slot++) {
        if ((D_8009F108[slot].f0 & 1) && D_8009F108[slot].f2 == 0x2A) {
            ((St05Kind9Rec *)obj)->linked_slot = PS1_A(&D_8009F108[slot]);
        }
    }
    obj->f09 = 0;
    do {
        ((St05Kind9Rec *)obj)->draw_enabled = 0;
    } while (0);
    D_80138088 = PS1_A(obj);
    obj->f08 = obj->f08 + 1;
}

extern s8 D_80131B00[];
extern s8 D_80131B01[];
extern s32 D_80131A88[];
void func_8011E750(StgRec *);

/* The per-frame step of a stage object that plays a table of animations (D_80131A70: rows of 8 bytes, the animation number and the count of frames it
 * lasts; row index f0D, frame counter f0E; the owner object is unknown, so no name). It copies the motion block (pos2 = pos, fix2 = fix, rot2 = rot),
 * counts a frame and, when the row's count is reached, changes f0D by the row (rows 0, 1, 4 and 7 step to the next row and start its animation with
 * func_800322A8, 3 and 5 only step on, 2, 6, 8 and 9 jump to the rows 9, 0, 3 and 0, the last three starting that animation) and clears f0E. Otherwise it jumps to row 3 when the pool slot at +0x520 is of kind 2 and D_8013807C is
 * not 1, or replays the animation (func_80032488) unless the row's number is -1. Then it starts the two sounds 0x10000F / 0x120011 of f88 with the
 * values D_80131B00 / D_80131B01 picked by D_8013807C, and when the player block is bound to this record (pl->f184) it hands over: f09 = 1, clears f0A
 * and f0F, sets a player flag and toggles another; f09 == 1 runs func_8011E750. */
void func_8011DFD4(StgRec *rec) {
    u32 ticks;
    s32 row;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    ticks = rec->f0E;
    row = rec->f0D;
    rec->f0E = ticks + 1;
    if ((s8)ticks == D_80131A70[row * 2 + 1]) {
        switch (row) {
        case 0:
            rec->f0D = rec->f0D + 1;
            func_800322A8((u8 *)rec, D_80131A70[rec->f0D * 2], 0);
            break;
        case 1:
            rec->f0D = rec->f0D + 1;
            func_800322A8((u8 *)rec, D_80131A70[rec->f0D * 2], 0);
            break;
        case 2:
            rec->f0D = 9;
            break;
        case 4:
            D_8013807C = 0;
            rec->f0D = rec->f0D + 1;
            func_800322A8((u8 *)rec, D_80131A70[rec->f0D * 2], 0);
            break;
        case 3:
        case 5:
            rec->f0D = rec->f0D + 1;
            break;
        case 7:
            rec->f0D = rec->f0D + 1;
            func_800322A8((u8 *)rec, D_80131A70[rec->f0D * 2], 0);
            break;
        case 8:
            D_8013807C = 1;
            rec->f0D = 3;
            func_800322A8((u8 *)rec, D_80131A88[0], 0);
            break;
        case 6:
        case 9:
            rec->f0D = 0;
            func_800322A8((u8 *)rec, D_80131A70[0], 0);
            break;
        }
        rec->f0E = 0;
    } else if (((u8 *)PS1_P(StgPoolSlot, *(u32 *)((u8 *)rec + 0x520)))[8] == 2 && D_8013807C != 1) { /* PS1-layout */
        D_8013807C = 1;
        rec->f0D = 3;
        rec->f0E = 0;
        func_800322A8((u8 *)rec, D_80131A70[rec->f0D * 2], 0);
    } else if (D_80131A70[rec->f0D * 2] != -1) {
        func_80032488(rec);
    }
    func_8002D320(rec->f88, 0x10000F, func_8002D404(D_80131B00[D_8013807C * 2], 0x33, 0x37, 5));
    func_8002D320(rec->f88, 0x120011, func_8002D404(D_80131B01[D_8013807C * 2], 0x33, 0x37, 5));
    if (pl->f184 == PS1_A(rec)) {
        rec->f09 = 1;
        rec->state = 0;
        rec->f0F = 0;
        pl->f184 = 0;
        pl->fBD |= 0x20;
        pl->f00 ^= 2;
    }
    if (rec->f09 == 1) {
        func_8011E750(rec);
    }
}

extern s32 D_80131AC0;

/* Steps the animation table D_80131A70 (8-byte rows: animation, frame count) for f0D. f0E is counted up; when its old value
 * equals the row's count the row is changed and f0E cleared. Rows 9, 10, 11, 13 and 15 start an animation (row 9 goes to row
 * 0xA with D_80131AC0, the others to the next row with its own animation); row 15 also sets the word +0x524 to 1. Rows 12, 14
 * and 16 only move to the next row; row 17 and others do nothing. When the count is not reached, a row whose animation is not
 * -1 gets func_80032488(rec), else the animation fAC is started again with fA4 (func_800322A8). */
void func_8011E334(StgRec *obj) {
    u8 e = obj->f0E++;
    /* NEEDED (formlint): local `d`: s8 -> s32: 36 differing lines, size 348 -> 344 B. */
    s8 d; /* a signed byte, with the casts below: an s32 local changes the code */

    d = obj->f0D;
    /* NEEDED (formlint): cast `(s8)` removed (expression): 32 differing lines, size 348 -> 340 B. */
    if ((s8)e == D_80131A70[d * 2 + 1]) {
        /* NEEDED (formlint): cast `(s8)` removed (expression): 40 differing lines, size 348 -> 336 B. */
        switch ((s8)(d - 9)) {
        case 0:
            obj->f0D = 0xA;
            func_800322A8((u8 *)obj, D_80131AC0, 0);
            break;
        case 1:
        case 2:
        case 4:
            obj->f0D = obj->f0D + 1;
            func_800322A8((u8 *)obj, D_80131A70[obj->f0D * 2], 0);
            break;
        case 6:
            obj->f0D = obj->f0D + 1;
            func_800322A8((u8 *)obj, D_80131A70[obj->f0D * 2], 0);
            *(s32 *)((u8 *)obj + 0x524) = 1; /* PS1-layout */
            break;
        case 3:
        case 5:
        case 7:
            obj->f0D = obj->f0D + 1;
            break;
        case 8: /* kept empty: the jump table has nine entries */
        default:
            break;
        }
        obj->f0E = 0;
    } else {
        if (D_80131A70[d * 2] != -1) {
            func_80032488(obj);
            return;
        }
        /* NEEDED (formlint): cast `(u8)` removed (expression): 1 differing line. */
        func_800322A8((u8 *)obj, (u8)obj->fAC, obj->fA4);
    }
}

/* A five-state effect step: state f0D 0 starts the animation and spawns one spark (kind 1, id 0x83, near the position), 1..3 count f0F frames (0x3C, 0x3C, 0x78), turn the
 * heading by -0x10 in states 2 and 3, move by 0x166 and spawn a spark each frame, then advance f0D. The spark block is written in each arm: cc1 merges the tails again. */
void func_8011E490(StgRec *obj) {
    StgFx *fx;
    u8 c;

    if (obj->fA4 == 4 || obj->fA4 == 0xA) {
        func_8001A050(0x112, &obj->pos);
    }
    switch (obj->f0D) {
    case 0:
        func_800322A8((u8 *)obj, 6, 4);
        func_8002FEA4((u8 *)obj, 0x166, 0, 0);
        fx = (StgFx *)func_80031618();
        if (fx != NULL) {
            fx->kind = 1;
            fx->f2 = 0x83;
            fx->f3 = 0;
            fx->f1C = obj->pos.x + (rand() & 0x3F) - 0x1F;
            fx->f1E = obj->pos.y + (rand() & 0x1F) - 0xF;
            fx->f20 = obj->pos.z + (rand() & 0x3F) - 0x1F;
        }
        obj->f0F = obj->f0F + 1;
        obj->f0D = (u8)obj->f0D + 1; /* lbu/addiu/sb: f0D is read unsigned here, a plain ++ takes lb */
        break;
    case 1:
        func_80032488(obj);
        c = obj->f0F + 1;
        obj->f0F = c;
        /* NEEDED (formlint): cast `(s8)` removed (expression): 5 differing lines. */
        if ((s8)c == 0x3C) {
            obj->f0F = 0;
            obj->f0D = (u8)obj->f0D + 1;
            break;
        }
        func_8002FEA4((u8 *)obj, 0x166, 0, 0);
        fx = (StgFx *)func_80031618();
        if (fx != NULL) {
            fx->kind = 1;
            fx->f2 = 0x83;
            fx->f3 = 0;
            fx->f1C = obj->pos.x + (rand() & 0x3F) - 0x1F;
            fx->f1E = obj->pos.y + (rand() & 0x1F) - 0xF;
            fx->f20 = obj->pos.z + (rand() & 0x3F) - 0x1F;
        }
        break;
    case 2:
        func_80032488(obj);
        c = obj->f0F + 1;
        obj->f0F = c;
        /* NEEDED (formlint): cast `(s8)` removed (expression): 5 differing lines. */
        if ((s8)c == 0x3C) {
            obj->f0F = 0;
            obj->f0D = (u8)obj->f0D + 2;
            break;
        }
        obj->f56 = (obj->f56 - 0x10) & 0xFFF;
        func_8002FEA4((u8 *)obj, 0x166, 0, 0);
        fx = (StgFx *)func_80031618();
        if (fx != NULL) {
            fx->kind = 1;
            fx->f2 = 0x83;
            fx->f3 = 0;
            fx->f1C = obj->pos.x + (rand() & 0x3F) - 0x1F;
            fx->f1E = obj->pos.y + (rand() & 0x1F) - 0xF;
            fx->f20 = obj->pos.z + (rand() & 0x3F) - 0x1F;
        }
        break;
    case 3:
        func_80032488(obj);
        c = obj->f0F + 1;
        obj->f0F = c;
        /* NEEDED (formlint): cast `(s8)` removed (expression): 5 differing lines. */
        if ((s8)c == 0x78) {
            obj->f0D = (u8)obj->f0D + 1;
            break;
        }
        obj->f56 = (obj->f56 - 0x10) & 0xFFF;
        func_8002FEA4((u8 *)obj, 0x166, 0, 0);
        fx = (StgFx *)func_80031618();
        if (fx != NULL) {
            fx->kind = 1;
            fx->f2 = 0x83;
            fx->f3 = 0;
            fx->f1C = obj->pos.x + (rand() & 0x3F) - 0x1F;
            fx->f1E = obj->pos.y + (rand() & 0x1F) - 0xF;
            fx->f20 = obj->pos.z + (rand() & 0x3F) - 0x1F;
        }
        break;
    case 4:
        break;
    }
}

void func_800322A8(u8 *arg0, s32 arg1, s32 arg2);

/* When f0F is 0, starts the animation 2 (func_800322A8) and adds 1 to f0F. */
void func_8011E704(StgRec *obj) {
    if (*(s8 *)&obj->f0F == 0) {
        func_800322A8((u8 *)obj, 2, 0);
        *(s8 *)&obj->f0F = *(s8 *)&obj->f0F + 1;
    }
}

void Camera_move_start_scene_hold(s32 *, s32, s32, s32);
extern s32 D_800A396C;
extern u32 D_8013808C;

/* A camera sequence driven by the state byte, for the record whose f180[0] is the focus. State 0 sets D_800C4C49 to 0xFF and
 * the byte D_800C4C48 to 1, clears the mask 2 of the player's f00, starts a camera hold (Camera_move_start_scene_hold) on f180[0]
 * with y + 0x10, clears f0F and moves on. States 1 and 3 wait for func_8003A13C() to return 0 and call func_80053A08(0, 1) or
 * (0, 0xB). State 2 waits for the mask 0x08000000 of D_80098A58 to clear, then starts a second hold at f180[0] of the record
 * whose address is in D_8013808C. State 4 waits for the same mask, then calls Camera_move_end_scene_restore. State 5 waits for
 * func_8003A13C() to return 0, then clears the mask 0x20 of the player's fBD, sets the mask 2 of its f00, clears f09, D_800C4C49
 * and the byte D_800C4C48. Every state but 5 and the waits moves the state up by 1. */
void func_8011E750(StgRec *obj) {
    s32 v[4]; /* Camera_move_start_scene_hold passes the pointer on to a copy of four words; the fourth is stack residue in the original */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    PS1_RESIDUE(v[3]);
    switch (obj->state) {
    case 0:
        D_800C4C48[1] = 0xFF; /* PS1-layout: the byte after D_800C4C48 (D_800C4C49); written as the scalar the store is scheduled after the call setup */
        *D_800C4C48 = 1;
        pl->f00 &= 0xFD;
        v[0] = obj->f180[0].vx;
        v[1] = obj->f180[0].vy + 0x10;
        v[2] = obj->f180[0].vz;
        Camera_move_start_scene_hold(v, 0x100, 0xC00, D_800A396C);
        obj->f0F = 0;
        obj->state = obj->state + 1;
        return;
    case 1:
        if (func_8003A13C() == 0) {
            func_80053A08(0, 1);
            obj->state = obj->state + 1;
        }
        return;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            obj->f0F = 0;
            obj->state = obj->state + 1;
            v[0] = PS1_P(StgRec, D_8013808C)->f180[0].vx;
            v[1] = PS1_P(StgRec, D_8013808C)->f180[0].vy;
            v[2] = PS1_P(StgRec, D_8013808C)->f180[0].vz;
            Camera_move_start_scene_hold(v, 0x100, 0x400, 0x100);
        }
        return;
    case 3:
        if (func_8003A13C() == 0) {
            func_80053A08(0, 0xB);
            obj->state = obj->state + 1;
        }
        return;
    case 4:
        if (!(D_80098A58 & 0x08000000)) {
            obj->state = obj->state + 1;
            Camera_move_end_scene_restore();
        }
        return;
    case 5:
        if (func_8003A13C() == 0) {
            pl->fBD &= 0xDF;
            pl->f00 |= 2;
            obj->f09 = 0;
            D_800C4C49 = 0;
            *D_800C4C48 = 0;
        }
        return;
    }
}

extern u32 D_80137F84;
extern u32 D_80137F8C;
/* the animation block at 0x500 of the record (PS1-layout): the flags and their previous value, the two table indices at 0x0A and 0x0C with the values read
 * from them (0x10, previous 0x0E and 0x12) and a random halfword at 0x14; f04 is the step's frame counter (Stg_step_actor_anim_timeline) */
typedef struct {
    u16 f00;
    u16 f02;
    s16 f04;
    u16 f06;
    u16 f08;
    u16 f0A;
    u16 f0C;
    u16 f0E;
    u16 f10;
    u16 f12;
    u16 f14;
} StgAnimBlk;
PS1_LAYOUT(StgAnimBlk, 0x16);

extern u32 D_80131B10[];
extern u32 D_80137F80;
extern u32 D_80137F88;

/* Matching: the colour is stored to f15E in each branch (one store of a local after the if: 7 differing lines, the colour in v1 instead of v0). Equivalence
 * test (kept): src/pc/functest/st05_func_8011E92C.c. */
/* The per-step handler of the object that Stg_init_animation_block sets up (entry 6 of the ObjCall table D_8012D9A4; the slot loop of func_80017094 calls it with the record as an ObjHdr): saves the animation index
 * fAC in fAD, copies the motion block (pos2 = pos, fix2 = fix, rot2 = rot), sets the colour f15E (0x4210, or by the low bit of the scratchpad halfword 2: 0x3126 / 0x3547 while f09 is 0), keeps
 * the previous flags and indices of the block at +0x500 and a random halfword in it, copies the two words D_80137F80 / D_80137F84 to D_80137F88 / D_80137F8C (before the call: EBAC's func_8011F5A0 compares them) and runs the state
 * handler D_80131B10[f08] on the record (the asm also leaves the two words in $a1 / $a2; the three handlers take only the record), restarts the animation when fAC changed (func_800322A8) or steps it (func_80032488 with the block's flag 1, else func_800322A8 with the same index and fA4), and
 * starts the sound effects 0x10000F / 0x120011 of the record's f88 when one of the block's two indices (+0x0C, +0x10) changed. */
/* ObjCall handler (objhdr.h): the slot loop of func_80017094 calls it with the record as an ObjHdr. */
void func_8011E92C(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    StgAnimBlk *q = (StgAnimBlk *)((u8 *)obj + 0x500); /* PS1-layout */
    s32 prev;
    s32 cur;
    s16 val; /* codegen: s16 (s32: 4 differing lines) */

    obj->fAD = obj->fAC;
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    if (obj->f09 == 0) {
        if (*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 1) {
            obj->f15E = 0x3126;
        } else {
            obj->f15E = 0x3547;
        }
    } else {
        obj->f15E = 0x4210;
    }
    q->f02 = q->f00;
    q->f14 = rand();
    q->f0E = q->f0C;
    q->f12 = q->f10;
    D_80137F88 = D_80137F80;
    D_80137F8C = D_80137F84;
    PS1_FN(StgFn, D_80131B10[obj->f08])(obj);
    prev = obj->fAD;
    cur = *(u8 *)&obj->fAC;
    if (prev != cur) {
        func_800322A8((u8 *)obj, cur, 0);
    } else if (q->f00 & 1) {
        func_80032488(obj);
    } else {
        func_800322A8((u8 *)obj, prev, obj->fA4);
    }
    val = q->f0C;
    if ((s16)q->f0E != val) {
        func_8002D320(obj->f88, 0x10000F, func_8002D404((u32)val, 0x33, 0x37, 5));
    }
    val = q->f10;
    if ((s16)q->f12 != val) {
        func_8002D320(obj->f88, 0x120011, func_8002D404((u32)val, 0x33, 0x37, 5));
    }
}

void func_8011EBAC(StgRec *arg0);

/* Initializes the actor's movement and animation block, then starts its first
 * state handler. The block's current and previous flags start at 1; its frame
 * counters and values start at zero. The engine initializes and selects motion
 * before the state byte advances and the animation dispatcher runs. */
void Stg_init_animation_block(StgRec *rec) {
    StgAnimBlk *animation = (StgAnimBlk *)((u8 *)rec + 0x500); /* PS1-layout */

    rec->f54 = 0;
    rec->f58 = 0;
    STG_SET_HALF_PAIR(rec->f64, rec->f66, 0, 0);
    animation->f00 = animation->f02 = 1;
    STG_SET_HALF_PAIR(animation->f04, animation->f06, 0, 0);
    STG_SET_HALF_PAIR(animation->f08, animation->f0A, 0, 0);
    STG_SET_HALF_PAIR(animation->f0C, animation->f0E, 0, 0);
    STG_SET_HALF_PAIR(animation->f10, animation->f12, 0, 0);
    rec->f00 |= 2;
    func_8002F9C4((u8 *)rec, NULL);
    rec->f158 = 0x02000200;
    STG_SET_SCALEZ_COLOUR(rec, 0x200, 0);
    func_800322A8((u8 *)rec, 0, 0);
    rec->f08 = rec->f08 + 1;
    func_8011EBAC(rec);
}

void func_8011F5A0(StgRec *arg0);
extern u32 D_80131B1C[];

/* Calls the handler that the table D_80131B1C holds at the byte f09 with the record, then func_8011F5A0(rec). */
void func_8011EBAC(StgRec *obj) {
    PS1_FN(StgFn, D_80131B1C[obj->f09])(obj);
    func_8011F5A0(obj);
}

/* Hands the record `rec` back to the 0x5A4-byte actor pool at D_800C3580: one call of func_8003187C, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_8011EBFC(StgRec *rec) {
    func_8003187C((u8 *)rec);
}

extern u32 D_80131B84[];
extern u32 D_80131B88[];
extern u32 D_80131B8C[];
extern u32 D_80131B90[];

/* Start the mode's animation by selecting its frame table and initial indices.
 * On later ticks advance the block counter and update the frame-step flag
 * and table indices at the mode's cue frames. */
void Stg_step_actor_anim_timeline(StgRec *obj) {
    StgAnimBlk *anim = (StgAnimBlk *)((u8 *)obj + 0x500); /* PS1-layout */
    u32 frame_table;

    if (obj->f0B == 0) {
        obj->f0B = 1;
        anim->f04 = 0;
        switch (obj->state) { /* reread: caching state changes 4 listing lines (formlint) */
        case 0:
            obj->fAC = 1;
            anim->f00 &= 0xFFFE;
            frame_table = D_80131B90[0];
            anim->f10 = 0xC;
            anim->f0C = 7;
            break;
        case 1:
            obj->fAC = 1;
            anim->f00 &= 0xFFFE;
            frame_table = D_80131B84[0];
            anim->f10 = 3;
            anim->f0C = 0;
            break;
        case 2:
            obj->fAC = 1;
            anim->f00 &= 0xFFFE;
            frame_table = D_80131B84[0];
            anim->f10 = 3;
            anim->f0C = 1;
            break;
        case 3:
            anim->f00 |= 1;
            frame_table = D_80131B88[0];
            anim->f10 = 4;
            anim->f0C = 4;
            break;
        case 4:
            obj->fAC = 2;
            frame_table = D_80131B8C[0];
            anim->f10 = 9;
            anim->f0C = 6;
            break;
        default:
            return;
        }
        D_80137F84 = frame_table;
    } else {
        /* The cue cases reread f04 after the increment. A cached local changes 61 lines (988 -> 1016 B). */
        anim->f04 = anim->f04 + 1;
        switch (obj->state) {
        case 0:
            switch (anim->f04) {
            case 0xA:
                anim->f00 |= 4;
                break;
            case 0xD2:
                anim->f10 = 0xC;
                anim->f00 &= 0xFFFB;
                break;
            }
            break;
        case 1:
            switch (anim->f04) {
            case 0x28:
                anim->f00 |= 4;
                break;
            case 0x46:
                anim->f10 = 3;
                anim->f00 &= 0xFFFB;
                break;
            }
            break;
        case 2:
            switch (anim->f04) {
            case 0xF:
            case 0x73:
                anim->f00 |= 4;
                break;
            case 0x55:
            case 0xC3:
                anim->f10 = 3;
                anim->f00 &= 0xFFFB;
                break;
            case 0xDD:
                anim->f0C = 3;
                break;
            case 0xDC:
            case 0xE0:
                anim->f0C = 2;
                break;
            }
            break;
        case 3:
            switch (anim->f04) {
            case 0x14:
            case 0x64:
                anim->f00 |= 4;
                break;
            case 0x50:
            case 0xD2:
                anim->f10 = 4;
                anim->f00 &= 0xFFFB;
                break;
            }
            if (anim->f04 == 0xFF) {
                anim->f0C = 5;
                anim->f10 = 5;
            }
            break;
        case 4:
            switch (anim->f04) {
            case 0xA:
                anim->f10 = 7;
                break;
            case 0x23:
                anim->f10 = 8;
                break;
            case 0x2D:
                anim->f00 |= 4;
                break;
            case 0x64:
                anim->f10 = 9;
                anim->f00 &= 0xFFFB;
                break;
            case 0x73:
            case 0xBE:
                anim->f00 |= 4;
                break;
            case 0xAA:
            case 0x17E:
                anim->f10 = 0xC;
                anim->f00 &= 0xFFFB;
                break;
            }
            if (anim->f04 == 0x6E) {
                obj->fAC = 3;
                frame_table = D_80131B90[0];
                anim->f10 = 0xC;
                anim->f0C = 7;
                D_80137F84 = frame_table;
            }
            break;
        }
    }
}

/* Per-frame animation script of a stage object, by mode (rec->state).
 * f0D set: restart in mode f0E. First frame of a mode: animation number fAC, sequence f0C and the
 * frame table D_80137F84 (one of D_80131B8C/B90/B94). Later frames: set or clear flag bits of the
 * block at +0x500 when its frame counter f04 reaches fixed values. Mode meanings are unknown. */
extern u32 D_80131B94[];

/* Run the animation mode selected by the stage actor.
 * On entry, set the animation and frame table. Update the flags at the mode's frame cues. */
void Stg_step_animation_state(StgRec *actor) {
    StgAnimBlk *animation_state = (StgAnimBlk *)((u8 *)actor + 0x500); /* PS1-layout */

    if (actor->f0D != 0) {
        u32 mode = actor->f0E;

        actor->f0D = 0;
        actor->f0B = 0;
        actor->state = mode;
    }
    if (actor->f0B == 0) {
        actor->f0B = 1;
        animation_state->f04 = 0;
        /* rec->state is read again here; a local copy gives 3 differing lines (formlint) */
        switch (actor->state) {
        case 0:
            actor->fAC = 4;
            animation_state->f00 &= 0xFFFE;
            animation_state->f0C = 7;
            D_80137F84 = D_80131B90[0];
            animation_state->f10 = 0xC;
            animation_state->f0E = 0xFF;
            animation_state->f12 = 0xFF;
            break;
        case 3:
            actor->fAC = 5;
            animation_state->f0C = 8;
            break;
        case 5:
            actor->fAC = 6;
            actor->f108 = 0x13;
            D_80137F84 = D_80131B94[0];
            animation_state->f10 = 0xF;
            animation_state->f0C = 9;
            break;
        case 6:
            actor->fAC = 7;
            actor->f108 = 4;
            break;
        case 8:
            D_80137F84 = D_80131B90[0];
            animation_state->f10 = 4;
            animation_state->f0C = 0xB;
            break;
        case 9:
            animation_state->f0C = 7;
            D_80137F84 = D_80131B8C[0];
            animation_state->f00 |= 4;
            break;
        }
    } else {
        /* f04 is read again at each use below; caching it in a local gives 85 differing lines (1448 -> 1484 B) (formlint) */
        animation_state->f04 = animation_state->f04 + 1;
        switch (actor->state) {
        case 0:
            switch (animation_state->f04) {
            case 0x28:
                animation_state->f00 |= 4;
                break;
            case 0x4B:
                animation_state->f10 = 0xC;
                animation_state->f00 &= 0xFFFB;
                break;
            }
            if (animation_state->f04 == 0x10) {
                animation_state->f00 |= 1;
                actor->f09 = 1;
            }
            break;
        case 1:
            switch (animation_state->f04) {
            case 0xA:
                animation_state->f00 |= 4;
                break;
            case 0x50:
                animation_state->f10 = 0xC;
                animation_state->f00 &= 0xFFFB;
                break;
            }
            break;
        case 3:
            switch (animation_state->f04) {
            case 5:
            case 0x32:
            case 0x5A:
                animation_state->f00 |= 4;
                break;
            case 0x1E:
            case 0x55:
            case 0x94:
                animation_state->f10 = 0xC;
                animation_state->f00 &= 0xFFFB;
                break;
            }
            break;
        case 5:
            switch (animation_state->f04) {
            case 0xA:
                animation_state->f00 |= 4;
                break;
            case 0x32:
            case 0xB4:
                animation_state->f0C = 0xA;
                break;
            case 0xAA:
                animation_state->f10 = 0xF;
                animation_state->f00 &= 0xFFFB;
                break;
            case 0x36:
            case 0xB8:
                animation_state->f0C = 9;
                break;
            }
            break;
        case 6:
            switch (animation_state->f04) {
            case 5:
            case 0xAA:
                animation_state->f00 |= 4;
                break;
            case 0x87:
            case 0xFF:
                animation_state->f10 = 0xF;
                animation_state->f00 &= 0xFFFB;
                break;
            case 0x28:
            case 0xC8:
                animation_state->f0C = 0xA;
                break;
            case 0x2C:
            case 0xCC:
                animation_state->f0C = 9;
                break;
            }
            break;
        case 8:
            switch (animation_state->f04) {
            case 0x1E:
            case 0x46:
            case 0x78:
            case 0xC8:
                animation_state->f00 |= 4;
                break;
            case 0x41:
            case 0x73:
            case 0xB9:
            case 0xFF:
                animation_state->f10 = 0xC;
                animation_state->f00 &= 0xFFFB;
                break;
            }
            switch (animation_state->f04) {
            case 0x1E:
                actor->fAC = 8;
                animation_state->f0C = 7;
                break;
            case 0x46:
                actor->fAC = 9;
                break;
            case 0x5A:
            case 0x7D:
                actor->fAD = 0;
                break;
            case 0xD2:
                actor->fAC = 0xA;
                break;
            }
            break;
        case 9:
            switch (animation_state->f04) {
            case 1:
                actor->fAC = 0xB;
                break;
            case 0xBE:
            case 0x113:
                actor->fAC = 0xC;
                break;
            case 0xF5:
                actor->fAC = 0xD;
                animation_state->f0C = 0xC;
                animation_state->f10 = 0x10;
                animation_state->f00 &= 0xFFFB;
                break;
            }
            break;
        }
    }
}

/* Steps the animation block at +0x500. When D_80137F84 differs from D_80137F8C, or the masks 4 of its flags f00 and f02 differ, the
 * index f0A is cleared. When the mask 4 of f00 is set: if f0A is a multiple of 3, f10 is set to the halfword that the address
 * in D_80137F84 holds at f0A / 3; then f0A is moved up by 1 and masked with 0xF. */
void func_8011F5A0(StgRec *obj) {
    StgAnimBlk *q = (StgAnimBlk *)((u8 *)obj + 0x500); /* PS1-layout */
    /* NEEDED (formlint): reread `q->f00` x2 cached in a new local of the field's own type: 18 differing lines,
     * size 192 -> 180 B. */
    if ((D_80137F84 != D_80137F8C) || ((q->f00 ^ q->f02) & 4)) {
        q->f0A = 0;
    }
    if (q->f00 & 4) {
        /* NEEDED (formlint): cast `(s16)` removed (expression): 22 differing lines, size 192 -> 220 B. */
        if ((s16)q->f0A % 3 == 0) {
            /* NEEDED (formlint): cast `(s16)` removed (expression): 23 differing lines, size 192 -> 216 B. */
            q->f10 = PS1_P(u16, D_80137F84)[(s16)q->f0A / 3];
        }
        q->f0A = (q->f0A + 1) & 0xF;
    }
}

void func_80120120(StgRec *, StgTabRec *);
typedef void StgFnT(StgRec *, StgTabRec *);
typedef void StgTabFn(StgRec *, void *); /* how the D_80131B9C handlers are defined */
extern u32 D_80131B9C[];

/* Copies the position, fix and rotation to their second copies (pos2, fix2, rot2), calls the handler that the table
 * D_80131B9C holds at f08 with the record and the block at +0x4E0, then func_80120120 with the same two. */
void func_8011F660(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;

    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    PS1_FN(StgTabFn, D_80131B9C[obj->f08])(obj, obj->f4E0);
    func_80120120(obj, (StgTabRec *)obj->f4E0);
}

extern u8 D_800C4C4D;
extern u8 D_800C4C51;
extern s32 D_800C4C58;
extern u8 D_80131BBC[];
void func_801200DC(u8 *, s32);
void func_80120268(StgRec *);
void func_80120348(StgRec *);

/* A handler of the table D_80131B9C (second argument the block at +0x4E0, whose byte +0x15 is used). The f09 switch. Case 0, first
 * call: sets up as func_8011DE74 does (func_8002F9C4(rec, rec + 3), f158, f15E, f78, the height from func_80048E6C), clears sub[0x15],
 * calls func_801200DC(sub, 0), starts the animation D_80131BBC[f08], calls func_80120268 and moves on; later calls call
 * func_80120268 when the mask 1 of fA4 is clear, then func_80032488. Case 1 does the same with the animation 0x19. Case 2 calls
 * func_80120268 when sub[0x15] is odd, adds 1 to it and starts the animation 0x1A. Case 3 starts 0x1A, then calls func_80120348
 * when fA4 is 9 and func_80032488; when D_800C4C4D is 4, D_800C4C51 is 0 and D_800C4C58 is 1 it clears f09 and the state and
 * adds 1 to f08. Last func_8002C8CC(rec, 0x30, 0x200, 0). */
void func_8011F720(StgRec *obj, void *sub_record) {
    u8 *sub = (u8 *)sub_record;
    /* NEEDED (formlint): local `h`: u16 -> u32: 1 differing line. */
    /* NEEDED (formlint): local `h`: u16 -> s32: 1 differing line. */
    u16 h; /* matching: an unsigned halfword copy of the height (s32 changes one listing line) */

    switch (obj->f09) {
    case 0:
        if (obj->state == 0) {
            obj->f00 |= 2;
            func_8002F9C4((u8 *)obj, (u8 *)obj + 3); /* PS1-layout */
            obj->f158 = 0x02000200;
            STG_SET_SCALEZ_COLOUR(obj, 0x200, 0);
            obj->f15E = 0x4210;
            obj->f78 = 0;
            h = obj->pos.y + func_80048E6C((u8 *)obj);
            obj->pos.y = h;
            obj->f20 = (u32)h << 0x10;
            sub[0x15] = 0; /* PS1-layout */
            func_801200DC(sub, 0);
            func_800322A8((u8 *)obj, (s32)D_80131BBC[obj->f08], 0);
            func_80120268(obj);
            obj->state = obj->state + 1;
        } else {
            if (!(obj->fA4 & 1)) {
                func_80120268(obj);
            }
            func_80032488(obj);
        }
        break;
    case 1:
        if (obj->state == 0) {
            func_800322A8((u8 *)obj, 0x19, 0);
            func_80120268(obj);
            obj->state = obj->state + 1;
        } else { /* same body as case 0's else arm, kept apart: cc1 merges the tails */
            if (!(obj->fA4 & 1)) {
                func_80120268(obj);
            }
            func_80032488(obj);
        }
        break;
    case 2:
        if (sub[0x15] & 1) { /* PS1-layout */
            func_80120268(obj);
        }
        sub[0x15] = sub[0x15] + 1; /* PS1-layout */
        func_800322A8((u8 *)obj, 0x1A, 0);
        break;
    case 3:
        if (obj->state == 0) {
            func_800322A8((u8 *)obj, 0x1A, 0);
            obj->state = obj->state + 1;
        } else {
            if (obj->fA4 == 9) {
                func_80120348(obj);
            }
            func_80032488(obj);
            if ((D_800C4C4D == 4) && (D_800C4C51 == 0)) {
                if (D_800C4C58 == 1) {
                    obj->f09 = 0;
                    obj->state = 0;
                    obj->f08 = obj->f08 + 1;
                }
            }
        }
        break;
    }
    func_8002C8CC((u8 *)obj, 0x30, 0x200, 0);
}

void func_80120434(StgRec *);

/* A handler of the table D_80131B9C with the block at +0x4E0 as the second argument. When f09 is 0 it clears the block's bytes +0x15 and
 * +0x14, calls func_801200DC(sub, 0) and func_80120348(rec), starts the animation D_80131BBC[f08] and adds 1 to f09; otherwise it calls
 * func_80032488. Then, when the byte +9 of D_800C4C48 is 0 and its word +0x10 is 0xE, 0x18 or 0x28, calls func_801200DC(sub, 1) and
 * func_80120434(rec). Ends with func_8002C8CC(rec, 0x30, 0x200, 0). */
void func_8011F988(StgRec *obj, void *sub_record) {
    u8 *scene = D_800C4C48;

    if (obj->f09 == 0) {
        /* PS1-layout: record views use the explicit byte offsets below. */
        *((u8 *)sub_record + 0x15) = 0;
        /* PS1-layout: record views use the explicit byte offsets below. */
        *((u8 *)sub_record + 0x14) = 0;
        func_801200DC(sub_record, 0);
        func_80120348(obj);
        func_800322A8((u8 *)obj, (s32)D_80131BBC[obj->f08], 0);
        obj->f09 = (u8)(obj->f09 + 1);
    } else {
        func_80032488(obj);
    }
    if ((scene[9] == 0) && ((*(s32 *)&scene[0x10] == 0xE) || (*(s32 *)&scene[0x10] == 0x18) || (*(s32 *)&scene[0x10] == 0x28))) {
        func_801200DC(sub_record, 1);
        func_80120434(obj);
    }
    func_8002C8CC((u8 *)obj, 0x30, 0x200, 0);
}

/* A handler of the table D_80131B9C. When f09 is 0 it calls func_801200DC(sub, 5), starts the animation D_80131BBC[f08], clears the
 * block's byte +0x16 and adds 1 to f09. Otherwise it switches on that byte: 0x14, 0x50 and 0x5 call func_801200DC(sub, 2); 0x87, 0x46
 * and 0xA call func_801200DC(sub, 5); then it calls func_80032488 and adds 1 to the byte. Ends with func_8002C8CC(rec, 0x30, 0x200, 0). */
void func_8011FA7C(StgRec *obj, void *sub_record) {
    if (obj->f09 == 0) {
        func_801200DC(sub_record, 5);
        func_800322A8((u8 *)obj, (s32)D_80131BBC[obj->f08], 0);
        *((u8 *)sub_record + 0x16) = 0; /* PS1-layout */
        obj->f09 = (u8)(obj->f09 + 1);
    } else {
        switch (*((u8 *)sub_record + 0x16)) { /* PS1-layout */
        case 0x14:
        case 0x50:
        case 0x5:
            func_801200DC(sub_record, 2);
            break;
        case 0x87:
        case 0x46:
        case 0xA:
            func_801200DC(sub_record, 5);
            break;
        }
        func_80032488(obj);
        *((u8 *)sub_record + 0x16) = *((u8 *)sub_record + 0x16) + 1; /* PS1-layout */
    }
    func_8002C8CC((u8 *)obj, 0x30, 0x200, 0);
}

/* A handler of the table D_80131B9C. When the byte D_800C4C4F is 3, adds 1 to f09 and to that byte. When f09 is 0 it calls
 * func_801200DC(sub, 3) and starts the animation D_80131BBC[f08]; otherwise, when fA7 is -1, it clears f09, adds 0x80 to f56 and adds 1 to
 * f08, then calls func_80032488. Ends with func_8002C8CC(rec, 0x30, 0x200, 0). */
void func_8011FBA4(StgRec *obj, void *sub_record) {
    if (D_800C4C4F == 3) {
        /* NEEDED (formlint): reread `obj->f09` x2 cached in a new local of the field's own type: 16 differing
         * lines, size 228 -> 216 B. */
        obj->f09 = (u8)(obj->f09 + 1);
        D_800C4C4F += 1;
    }
    if (obj->f09 == 0) {
        func_801200DC(sub_record, 3);
        func_800322A8((u8 *)obj, (s32)D_80131BBC[obj->f08], 0);
    } else {
        if (obj->fA7 == -1) {
            obj->f09 = 0;
            obj->f56 += 0x80;
            obj->f08++;
        }
        func_80032488(obj);
    }
    func_8002C8CC((u8 *)obj, 0x30, 0x200, 0);
}

/* A handler of the table D_80131B9C. When f09 is 0 it sets f56 to 0x800, starts the animation D_80131BBC[f08], clears the block's byte
 * +0x14 and adds 1 to f09. Otherwise: if the mask 0x80 of fA7 is set and the byte +0x14 is not 0, it clears f09 and adds 1 to f08; if
 * the mask is set and the byte is 0, it sets the byte to 1 and moves; if the mask is clear it moves (f24 += 0x43E1D, pos.z += 4).
 * Then func_80032488. When fA6 is not 0, plays the sound 0x111 (func_8001A008). Ends with func_8002C8CC(rec, 0x30, 0x200, 0). */
void func_8011FC88(StgRec *obj, void *sub_record) {
    /* NEEDED (formlint): local `phase`: u8 -> u32: 1 differing line. */
    /* NEEDED (formlint): local `phase`: u8 -> s32: 1 differing line. */
    u8 phase;

    if (obj->f09 == 0) {
        obj->f56 = 0x800;
        func_800322A8((u8 *)obj, (s32)D_80131BBC[obj->f08], 0);
        *((u8 *)sub_record + 0x14) = 0; /* PS1-layout */
        obj->f09 += 1;
    } else {
        if (obj->fA7 & 0x80) {
            phase = *((u8 *)sub_record + 0x14); /* PS1-layout */
            if (phase != 0) {
                obj->f09 = 0;
                obj->f08 += 1;
            } else {
                *((u8 *)sub_record + 0x14) = phase + 1; /* PS1-layout */
                goto advance;
            }
        } else {
advance:
            obj->f24 += 0x43E1D;
            ((StgMove *)obj)->pos.z += 4;
        }
        func_80032488(obj);
    }
    if (obj->fA6 != 0) {
        func_8001A008(0x111, 0, 0);
    }
    func_8002C8CC((u8 *)obj, 0x30, 0x200, 0);
}

/* A handler of the table D_80131B9C. When f09 is 0 it starts the animation D_80131BBC[f08], clears the block's byte +0x15 and adds 1 to
 * f09. Otherwise, when fA7 is -1 it clears f09 and adds 1 to f08; else, while the byte +0x15 is below 0x28, it moves the position by
 * (+3, -4, f1C += 0x30000, f20 -= 0x40000) on an even count and (+3, -3, f20 -= 0x68000) on an odd one, then adds 1 to the byte. Then
 * func_80032488. func_8002C8CC(rec, 0x30, 0x200, 0) is called only while the byte is below 8. */
void func_8011FD90(StgRec *obj, void *sub_record) {
    u8 *ex = (u8 *)sub_record;
    u32 t;

    if (obj->f09 == 0) {
        func_800322A8((u8 *)obj, (s32)D_80131BBC[obj->f08], 0);
        ex[0x15] = 0; /* PS1-layout */
        obj->f09 = (u8)(obj->f09 + 1);
    } else {
        if (obj->fA7 == -1) {
            obj->f09 = 0;
            obj->f08 = (u8)(obj->f08 + 1);
        } else {
            t = ex[0x15]; /* PS1-layout */
            if (t < 0x28) {
                if (!(t & 1)) {
                    obj->f20 += 0xFFFC0000;
                    obj->pos.y -= 4;
                } else {
                    obj->f20 += 0xFFF98000;
                    obj->pos.y -= 3;
                }
                obj->f1C += 0x30000;
                obj->pos.x += 3;
            }
            ex[0x15] = ex[0x15] + 1; /* PS1-layout */
        }
        func_80032488(obj);
    }
    if (ex[0x15] < 8) { /* PS1-layout */
        func_8002C8CC((u8 *)obj, 0x30, 0x200, 0);
    }
}

/* A handler of the table D_80131B9C. When f09 is 0 it adds 0x200 to f56, calls func_801200DC(sub, 6), starts the animation
 * D_80131BBC[f08], clears the block's bytes +0x15 and +0x16, adds 1 to f09 and returns. Otherwise, when fA7 is -1 it clears f09 and adds
 * 1 to f08; it switches on the byte +0x16 (0x41, 0xAA and 0 call func_801200DC(sub, 4); 0xFF, 0xA5 and 0x3C call func_801200DC(sub, 6))
 * and adds 1 to it. When the byte +0x15 is below 0xAA and fA4 is 0xE it restarts the animation D_80131BBC[f08] from frame 0xE, adds 1
 * to the byte +0x15 and returns; else it calls func_80032488. */
void func_8011FEC8(StgRec *obj, void *sub_record) {
    s32 table_index;
    /* NEEDED (formlint): local `timer`: u8 -> u32: 2 differing lines. */
    u8 timer;

    if (obj->f09 == 0) {
        *(u16 *)&obj->f56 += 0x200;
        func_801200DC(sub_record, 6);
        func_800322A8((u8 *)obj, (s32)D_80131BBC[obj->f08], 0);
        /* PS1-layout: record views use the explicit byte offsets below. */
        *((u8 *)sub_record + 0x15) = 0;
        /* PS1-layout: record views use the explicit byte offsets below. */
        *((u8 *)sub_record + 0x16) = 0;
        obj->f09 = (u8)(obj->f09 + 1);
        return;
    }
    if (obj->fA7 == -1) {
        obj->f09 = 0;
        obj->f08 = (u8)(obj->f08 + 1);
    }
    /* PS1-layout: record views use the explicit byte offsets below. */
    timer = *((u8 *)sub_record + 0x16);
    switch (timer) {
    case 0x41:
    case 0xAA:
    case 0x0:
        table_index = 4;
        func_801200DC(sub_record, table_index);
        break;
    case 0xFF:
    case 0xA5:
    case 0x3C:
        table_index = 6;
        func_801200DC(sub_record, table_index);
        break;
    }
    /* PS1-layout: record views use the explicit byte offsets below. */
    *((u8 *)sub_record + 0x16) += 1;
    /* PS1-layout: record views use the explicit byte offsets below. */
    if ((*((u8 *)sub_record + 0x15) < 0xAA) && (*((u8 *)obj + 0xA4) == 0xE)) {
        func_800322A8((u8 *)obj, (s32)D_80131BBC[obj->f08], 0xE);
        /* PS1-layout: record views use the explicit byte offsets below. */
        *((u8 *)sub_record + 0x15) += 1;
        return;
    }
    func_80032488(obj);
}

extern u8 D_80131BBC[];

/* A handler of the table D_80131B9C. When f09 is 0 it calls func_801200DC(sub, 3), starts the animation D_80131BBC[f08], adds 1 to f09
 * and returns. Otherwise it calls func_8003187C(rec) when fA7 is -1, then func_80032488. */
void func_80120050(StgRec *obj, void *sub_record) {
    if (obj->f09 == 0) {
        func_801200DC(sub_record, 3);
        func_800322A8((u8 *)obj, D_80131BBC[obj->f08], 0);
        obj->f09 = (u8) (obj->f09 + 1);
        return;
    }
    if (obj->fA7 == -1) {
        func_8003187C((u8 *)obj);
    }
    func_80032488(obj);
}

extern u32 D_80131C64[];
extern u32 D_80131C80[];

/* Clears the six halfwords at +0 to +0xA of the block and sets its words +0xC and +0x10 from D_80131C64[arg1] and D_80131C80[arg1]. */
void func_801200DC(u8 *block, s32 table_index) {
    StgTabRec *tab = (StgTabRec *)block;

    tab->f04 = 0;
    tab->f02 = 0;
    tab->f00 = 0;
    tab->f0A = 0;
    tab->f08 = 0;
    tab->f06 = 0;
    tab->f0C = D_80131C64[table_index];
    tab->f10 = D_80131C80[table_index];
}

/* Steps two halfword tables of the block (StgTabRec). For the first, f00 is saved to f02 and the index f04 advances along the halfwords
 * at the address f0C: unless the next entry is 0x3FFF it adds 1, or clears the index when that entry is 0x7FFF; f00 is then the entry at
 * the index. When it changed, func_8002D320(f88, 0x10000F, func_8002D404(value, 0x33, 0x37, 5)) is called. The second table does the
 * same with f06, f08, f0A and the address f10, and the call uses 0x120011. */
void func_80120120(StgRec *obj, StgTabRec *table_record) {
    StgTabRec *t = table_record;
    u16 val;

    t->f02 = (u16)t->f00;
    /* NEEDED (formlint): reread `t->f0C` x3 cached in a new local of the field's own type: 13 differing lines. */
    if (*(s16 *)(PS1_P(u8, (u32)t->f0C) + t->f04 * 2 + 2) != 0x3FFF) {
        if (*(s16 *)(PS1_P(u8, (u32)t->f0C) + t->f04 * 2 + 2) == 0x7FFF) {
            t->f04 = 0;
        } else {
            t->f04 = t->f04 + 1;
        }
    }
    val = *(u16 *)(PS1_P(u8, (u32)t->f0C) + t->f04 * 2);
    t->f00 = val;
    /* NEEDED (formlint): cast `(s16)` removed (expression): 13 differing lines, size 328 -> 332 B. */
    if ((s16)val != t->f02) {
        /* NEEDED (formlint): cast `(s16)` removed (expression): 10 differing lines. */
        func_8002D320(obj->f88, 0x10000F, func_8002D404((s16)val, 0x33, 0x37, 5));
    }

    t->f08 = (u16)t->f06;
    /* NEEDED (formlint): reread `t->f10` x3 cached in a new local of the field's own type: 10 differing lines. */
    if (*(s16 *)(PS1_P(u8, (u32)t->f10) + t->f0A * 2 + 2) != 0x3FFF) {
        if (*(s16 *)(PS1_P(u8, (u32)t->f10) + t->f0A * 2 + 2) == 0x7FFF) {
            t->f0A = 0;
        } else {
            t->f0A = t->f0A + 1;
        }
    }
    val = *(u16 *)(PS1_P(u8, (u32)t->f10) + t->f0A * 2);
    t->f06 = val;
    /* NEEDED (formlint): cast `(s16)` removed (expression): 12 differing lines, size 328 -> 332 B. */
    if ((s16)val != t->f08) {
        /* NEEDED (formlint): cast `(s16)` removed (expression): 10 differing lines. */
        func_8002D320(obj->f88, 0x120011, func_8002D404((s16)val, 0x33, 0x37, 5));
    }
}

extern u8 D_80131C9C[];
extern u8 D_80131CA4[];

/* Eight times, takes an effect record from func_80031618 and, when there is one, sets f00 to 1, f02 to 0xB, f03 to 1, clears f0C and f0D,
 * puts the halfwords +0x1C, +0x1E and +0x20 at the caller's pos.x + (s8)D_80131C9C[i], pos.y + (rand() & 0x3F) - 0x20 and
 * pos.z + (s8)D_80131CA4[i], and sets f09 to rand() & 0xF. */
void func_80120268(StgRec *obj) {
    s32 i;
    StgRec *fx;

    i = 0;
    do {
        fx = (StgRec *)func_80031618();
        if (fx != NULL) {
            fx->f00 = 1;
            fx->f02 = 0xB;
            fx->f03 = 1;
            fx->f0C = 0;
            fx->f0D = 0;
            /* NEEDED (formlint): cast `(s8)` removed (expression): 8 differing lines, size 224 -> 220 B. */
            *(s16 *)&fx->f1C = *(u16 *)&obj->pos.x + (s8)D_80131C9C[i]; /* PS1-layout */
            ((s16 *)&fx->f1C)[1] = (*(u16 *)&obj->pos.y + (rand() & 0x3F)) - 0x20; /* PS1-layout */
            /* NEEDED (formlint): cast `(s8)` removed (expression): 6 differing lines, size 224 -> 220 B. */
            *(s16 *)&fx->f20 = *(u16 *)&obj->pos.z + (s8)D_80131CA4[i]; /* PS1-layout */
            fx->f09 = rand() & 0xF;
        }
        i += 1;
    } while (i < 8);
}

extern u8 D_80131CAC[];
extern u8 D_80131CB4[];
extern u8 D_80131CBC[];

/* Like func_80120268: eight effect records, each placed at the caller's pos.x + (s8)D_80131CAC[i], pos.y + (s8)D_80131CB4[i] - 0x78 and
 * pos.z + (s8)D_80131CBC[i], with f09 set to rand() & 0xF. */
void func_80120348(StgRec *obj) {
    s32 i;
    StgRec *fx;

    i = 0;
    do {
        fx = (StgRec *)func_80031618();
        if (fx != NULL) {
            fx->f00 = 1;
            fx->f02 = 0xB;
            fx->f03 = 1;
            fx->f0C = 0;
            fx->f0D = 0;
            /* NEEDED (formlint): cast `(s8)` removed (expression): 10 differing lines, size 236 -> 232 B. */
            *(s16 *)&fx->f1C = *(u16 *)&obj->pos.x + (s8)D_80131CAC[i]; /* PS1-layout */
            /* NEEDED (formlint): cast `(s8)` removed (expression): 9 differing lines, size 236 -> 232 B. */
            ((s16 *)&fx->f1C)[1] = (*(u16 *)&obj->pos.y + (s8)D_80131CB4[i]) - 0x78; /* PS1-layout */
            /* NEEDED (formlint): cast `(s8)` removed (expression): 6 differing lines, size 236 -> 232 B. */
            *(s16 *)&fx->f20 = *(u16 *)&obj->pos.z + (s8)D_80131CBC[i]; /* PS1-layout */
            fx->f09 = rand() & 0xF;
        }
        i += 1;
    } while (i < 8);
}

/* Takes one effect record from func_80031618 and, when there is one, sets f00 to 1, f02 to 0xB, f03 to 0, clears f0C and f0D, puts the
 * halfwords +0x1C, +0x1E and +0x20 at pos.x + (rand() & 1) - 8, -0x84 and pos.z + (rand() & 1) - 0xF, and clears f09. */
void func_80120434(StgRec *obj) {
    StgRec *fx;
    s32 dx;
    s32 dz;

    fx = (StgRec *)func_80031618();
    if (fx != NULL) {
        fx->f00 = 1;
        fx->f02 = 0xB;
        fx->f03 = 0;
        fx->f0C = 0;
        fx->f0D = 0;
        dx = (rand() & 1) - 8;
        *(s16 *)&fx->f1C = *(u16 *)&obj->pos.x + dx; /* PS1-layout */
        ((s16 *)&fx->f1C)[1] = -0x84; /* PS1-layout */
        dz = (rand() & 1) - 0xF;
        *(s16 *)&fx->f20 = *(u16 *)&obj->pos.z + dz; /* PS1-layout */
        fx->f09 = 0; /* store order (this byte after the +0x20 halfword) kept for the match */
    }
}

extern u32 D_80131CDC[];
/* Copies pos, fix and rot to pos2, fix2 and rot2, then runs the handler that the table D_80131CDC holds at f08 with the record. */
void func_801204C4(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    PS1_FN(StgFn, D_80131CDC[obj->f08])(obj);
}


/* Two tables of six (byte, byte) pairs back to back; the second byte of each pair has its own symbol (element 1 of the table before it, indices stay >= 1 byte in). */
extern u8 D_80131CC4[12];
extern u8 D_80131CC5[11];
extern u8 D_80131CD0[12];
extern u8 D_80131CD1[11];

/* Sets up the effect record that func_801204C4 steps from its table D_80131CDC (state 0): bits 0x22 of f00, a sprite packet (+0x88 header, +0x8C colour, +0x90..+0x94 the position, +0x96 / +0x97 the
 * texture bytes: 0x40 / 0x80, or the first pair of D_80131CC4 (flag 8 clear) / D_80131CD0 with flag 1 of f0F set; +0x98 the size, +0x9A cleared), the kind byte f0E and the lifetime f0B from the flag bits
 * of f0F (1, 2, 0x10, 0x20), starts the effect func_800341BC on +0xBC and sets the state f08 to 2 when func_80049C24 returns nonzero, else to the next one.
 * Slot 0 of the sprite drop's state table (by f08) D_80131CDC. */
void Stg_sprite_drop_init(StgRec *obj) {
    u32 flags;

    obj->f00 |= 0x22;
    *(u16 *)((u8 *)obj + 0x9A) = 0; /* PS1-layout */
    /* `obj->f0F` is read 5 times: cached in a local it gives 33 differing lines (452 -> 436 B) (formlint) */
    /* NEEDED (formlint): reread `obj->f0F` x5 cached in a new local of the field's own type: 33 differing lines,
     * size 452 -> 436 B. */
    flags = obj->f0F;
    if (!(flags & 1)) {
        *((u8 *)obj + 0x96) = 0x40; /* PS1-layout */
        *((u8 *)obj + 0x97) = 0x80; /* PS1-layout */
        if (!(obj->f0F & 0x10)) {
            obj->f8C = 0x2C808080;
        } else {
            obj->f8C = 0x2C6060C0;
        }
        obj->f88 = 0x3D08000E;
    } else {
        if (!(flags & 8)) {
            *((u8 *)obj + 0x96) = D_80131CC4[0]; /* PS1-layout */
            *((u8 *)obj + 0x97) = D_80131CC5[0]; /* PS1-layout */
        } else {
            *((u8 *)obj + 0x96) = D_80131CD0[0]; /* PS1-layout */
            *((u8 *)obj + 0x97) = D_80131CD1[0]; /* PS1-layout */
        }
        obj->f8C = 0x2C808080;
        obj->f88 = 0x3D48000E;
    }
    *(u16 *)((u8 *)obj + 0x90) = obj->pos.x; /* PS1-layout */
    *(u16 *)((u8 *)obj + 0x92) = obj->pos.y; /* PS1-layout */
    *(u16 *)((u8 *)obj + 0x94) = obj->pos.z; /* PS1-layout */
    if (!(obj->f0F & 2)) {
        *(u16 *)((u8 *)obj + 0x98) = 0x20; /* PS1-layout */
        if (!(obj->f0F & 0x10)) {
            obj->f0E = 4;
        } else {
            obj->f0E = 0x20;
        }
    } else {
        *(u16 *)((u8 *)obj + 0x98) = 0x10; /* PS1-layout */
        obj->f0E = 8;
    }
    if (!(obj->f0F & 0x20)) {
        obj->f0B = 0xF0;
    } else {
        obj->f0B = 0x4B;
    }
    obj->f10 = 0;
    obj->f78 = 0;
    *(u32 *)((u8 *)obj + 0xBC) /* PS1-layout */ = 0;
    func_800341BC((u8 *)&obj->pos, *(u16 *)((u8 *)obj + 0x98) /* PS1-layout */, 0, 0xA000, obj->f01, (u8 *)obj + 0xBC /* PS1-layout */,
                  *(s8 *)&obj->f0E | 0x08000000, 0, 0x80);
    if (func_80049C24((u8 *)obj) != 0) {
        obj->f08 = 2;
    } else {
        obj->f08 = obj->f08 + 1;
    }
}

/* The step of the effect that Stg_sprite_drop_init sets up. f0B is counted down. With the mask 1 of f0F clear, the halfword +0x9A moves up by 8
 * (masked with 0x3F); with it set, the texture bytes +0x96 and +0x97 come from D_80131CC4/CC5 (or D_80131CD0/CD1 when the mask 8 of f0F
 * is set) at ((0xF0 - f0B) % 6) * 2, f8C is 0x2C808080 and func_8002CA10(&pos, 0x30, 0x200, 0) is called. While f0B is not 0 and
 * pos.y is below 0, f44, f46 and f48 gain f4C, f4E and f50, f1C, f20 and f24 gain those shifted left by 8, func_80030150 is called
 * on them and pos, and pos is copied to +0x90..+0x94; otherwise f00 is cleared and func_800318D8 is called. When the mask 0x02000000
 * of the word +0xBC is set, that word is cleared, f08 moves up by 1 and it returns. Else func_800341BC registers the area again,
 * +0xBC is cleared, and when func_80049C24 returns nonzero f08 moves up; when the mask 4 of f0F is clear it calls
 * func_80037738(result, 0x28).
 * Slot 1 of the sprite drop's state table (by f08) D_80131CDC. */
void Stg_sprite_drop_step(StgRec *rec) {
    u32 flags;
    /* Widening `t`: u8 -> u32: formlint 19 differing lines, size 616 -> 608 B. */
    /* Widening `t`: u8 -> s32: formlint 18 differing lines, size 616 -> 612 B. */
    u8 t;
    s32 rem;
    s32 r;

    flags = rec->f0F;
    t = rec->f0B - 1; /* narrow copy of the stored byte: the % 6 below reads it from the register, not from memory */
    rec->f0B = t;
    if (!(flags & 1)) {
        *(u16 *)((u8 *)rec + 0x9A) = (*(u16 *)((u8 *)rec + 0x9A) + 8) & 0x3F; /* PS1-layout */
    } else {
        rem = (0xF0 - t) % 6;
        if (!(flags & 8)) {
            *((u8 *)rec + 0x96) = D_80131CC4[rem * 2]; /* PS1-layout */
            *((u8 *)rec + 0x97) = D_80131CC5[rem * 2]; /* PS1-layout */
        } else {
            *((u8 *)rec + 0x96) = D_80131CD0[rem * 2]; /* PS1-layout */
            *((u8 *)rec + 0x97) = D_80131CD1[rem * 2]; /* PS1-layout */
        }
        rec->f8C = 0x2C808080;
        func_8002CA10(&rec->pos, 0x30, 0x200, 0);
    }
    if ((rec->f0B != 0) && (rec->pos.y < 0)) {
        /* Caching rec->f44: formlint 17 differing lines. */
        rec->f44 = rec->f44 + rec->f4C;
        /* Caching rec->f46: formlint 16 differing lines. */
        rec->f46 = rec->f46 + rec->f4E;
        /* Caching rec->f48: formlint 21 differing lines. */
        rec->f48 = rec->f48 + rec->f50;
        rec->f1C = rec->f1C + (s32)((u32)(s32)rec->f44 << 8);
        rec->f20 = rec->f20 + ((u32)(s32)rec->f46 << 8);
        rec->f24 = rec->f24 + ((u32)(s32)rec->f48 << 8);
        func_80030150(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
        *(u16 *)((u8 *)rec + 0x90) = rec->pos.x; /* PS1-layout */
        *(u16 *)((u8 *)rec + 0x92) = rec->pos.y; /* PS1-layout */
        *(u16 *)((u8 *)rec + 0x94) = rec->pos.z; /* PS1-layout */
    } else {
        rec->f00 = 0;
        func_800318D8((u8 *)rec);
    }
    if (*(u32 *)((u8 *)rec + 0xBC) /* PS1-layout */ & 0x02000000) {
        *(u32 *)((u8 *)rec + 0xBC) /* PS1-layout */ = 0;
        rec->f08 = rec->f08 + 1;
        return;
    }
    func_800341BC((u8 *)&rec->pos, *(u16 *)((u8 *)rec + 0x98) /* PS1-layout */, 0, 0xA000, rec->f01, (u8 *)rec + 0xBC /* PS1-layout */,
                  *(s8 *)&rec->f0E | 0x08000000, 0, 0x80);
    *(u32 *)((u8 *)rec + 0xBC) /* PS1-layout */ = 0;
    r = func_80049C24((u8 *)rec);
    if (r != 0) {
        rec->f08 = rec->f08 + 1;
    }
    if (!(rec->f0F & 4)) {
        func_80037738(r, 0x28);
    }
}

void func_801209F8(StgRec *arg0, StgFx *arg1);
void func_80120A38(StgRec *arg0, StgFx *arg1);

/* The end of a stage object: takes an effect record from the pool of func_80031618 and, when there is one, fills it from the object's position (func_801209F8, kind 7, when
 * bit 0 of the flag byte f0F is set, else func_80120A38, kind 3); then clears the object's f00 and frees it with func_800318D8.
 * Slot 2 of the sprite drop's state table (by f08) D_80131CDC. */
void Stg_sprite_drop_end(StgRec *obj) {
    StgFx *fx;

    fx = (StgFx *)func_80031618();
    if (fx != 0) {
        if (obj->f0F & 1) {
            func_801209F8(obj, fx);
        } else {
            func_80120A38(obj, fx);
        }
    }
    obj->f00 = 0;
    func_800318D8((u8 *)obj);
}

/* Fills the effect record fx (kind 7, f2 0x80, f3 0x42) and copies the position of obj into its f38. */
void func_801209F8(StgRec *obj, StgFx *fx) {
    fx->kind = 7;
    fx->f2 = 0x80;
    fx->f3 = 0x42;
    fx->f38 = obj->pos;
}

/* Fills the effect record fx (kind 3, f2 0x83, f3 0) with the halfwords f1C = pos.x of obj, f1E = -1 and f20 = pos.z of obj. */
void func_80120A38(StgRec *obj, StgFx *fx) {
    fx->kind = 3;
    fx->f2 = 0x83;
    fx->f3 = 0;
    fx->f1C = obj->pos.x;
    fx->f1E = -1;
    fx->f20 = obj->pos.z;
}

extern u32 D_80132124[];

/* Runs the state handler of a stage record: calls the function that the table D_80132124 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80120A68(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_80132124[obj->f08])(obj);
}

#define ST06_ENT(r) PS1_P(u8, (r)->f0D * 8 + (r)->fD0) /* PS1-layout: 8-byte table entries */
extern u32 D_801320A0[];
extern u32 D_801320CC[];
extern u32 D_801320F8[];
void func_80121770(StgRec *, s32);
typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */
/* The same function as st06's func_8011C1E8 (identical asm: tools/families.py). */
void func_80120AA4(StgRec *obj) {
    VECTOR scale;
    MATRIX *matrix;
    u32 dir;

    /* f0C is reread for each table: caching it in a local changes 17 lines and shrinks the function from 656 to 644 bytes */
    /* NEEDED (formlint): reread `obj->f0C` x3 cached in a new local of the field's own type: 17 differing lines,
     * size 656 -> 644 B. */
    obj->fCC = D_801320A0[obj->f0C];
    obj->fD0 = D_801320CC[obj->f0C];
    obj->fD4 = D_801320F8[obj->f0C];
    obj->f00 |= 2;
    ((StgMove *)obj)->pos.x = (s32)((u32)(ST06_ENT(obj)[0] - 0x40) << 9);
    ((StgMove *)obj)->pos.y = 0;
    ((StgMove *)obj)->pos.z = (s32)((u32)(ST06_ENT(obj)[1] - 0x40) << 9);
    ((StgMove *)obj)->fix.y = (s32)((u32)((StgMove *)obj)->pos.y << 16);
    obj->f54 = 0; /* store order kept for the match: here, after fix.y, the halfword store lands where the asm has it */
    ((StgMove *)obj)->fix.x = (s32)((u32)((StgMove *)obj)->pos.x << 16);
    ((StgMove *)obj)->fix.z = (s32)((u32)((StgMove *)obj)->pos.z << 16);
    obj->f56 = (ST06_ENT(obj)[3] & 0x30) << 6;
    obj->f58 = 0;
    dir = (u32)(ST06_ENT(obj)[3] & 0x30) >> 4;
    obj->fD9 = dir;
    obj->fD8 = dir;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    *(Bytes8 *)((u8 *)obj + 0x2C) = *(Bytes8 *)((u8 *)obj + 0x14); /* PS1-layout */
    *(Bytes8 *)((u8 *)obj + 0x5C) = *(Bytes8 *)((u8 *)obj + 0x54); /* PS1-layout */
    ((StgMove *)obj)->ang.x = 0;
    ((StgMove *)obj)->ang.y = 0;
    ((StgMove *)obj)->ang.z = 0;
    ((StgMove *)obj)->ang.w = 0;
    obj->fDC = ST06_ENT(obj)[2] << 4;
    obj->fDB = 0;
    obj->f78 = 0;
    ((StgMove *)obj)->pos.y = func_8004920C((s16 *)((u8 *)obj + 0x14)); /* PS1-layout */
    func_80121770(obj, 0x100);
    matrix = (MATRIX *)((u8 *)obj + 0x8C); /* PS1-layout */
    ((StgMove *)obj)->fix.y = (s32)((u32)((StgMove *)obj)->pos.y << 16);
    *(Bytes8 *)((u8 *)obj + 0xAC) = *(Bytes8 *)((u8 *)obj + 0x14); /* PS1-layout */
    RotMatrix((SVECTOR *)((u8 *)obj + 0x54), matrix); /* PS1-layout */
    scale.vx = 0x200;
    scale.vy = 0x200;
    scale.vz = 0x200;
    ScaleMatrix(matrix, &scale);
    obj->f03 = ST06_ENT(obj)[4];
    obj->fB4 = 0x808080;
    func_8002F9C4((u8 *)obj, &obj->f03);
    *(u16 *)((u8 *)obj + 0xE8) = 0; /* PS1-layout */
    *(u16 *)((u8 *)obj + 0xE6) = 0; /* PS1-layout */
    obj->f09 = 0;
    obj->f08++;
}

extern u32 D_80132134[];

/* Per-frame step of a stage object (its kind is not known; the mode handlers are the table D_80132134, indexed by f09): saves the position, fixed-point position and rotation
 * (pos2, fix2, rot2), clears the halfwords f54 and f58, calls the mode handler and sets the height pos.y from the ground under the position (func_8004920C, f20 = pos.y as 16.16),
 * then func_80121770 with 0x100. Last it copies the position to +0xAC, rebuilds the rotation matrix at +0x8C from the angles at +0x54 (RotMatrixYXZ) scaled by 0x200 on each axis
 * and queues the hit test func_80051B68 (kind 1, no id, flags 0x01000008). */
void func_80120D34(StgRec *rec) {
    u8 *bytes = (u8 *)rec; /* PS1-layout */
    StgMove *mv = (StgMove *)bytes; /* PS1-layout */
    VECTOR scale;
    MATRIX *mtx;

    mv->pos2 = mv->pos;
    mv->fix2 = mv->fix;
    mv->rot2 = mv->rot;
    rec->f58 = 0;
    rec->f54 = 0;
    PS1_FN(StgFn, D_80132134[rec->f09])(rec);
    rec->pos.y = func_8004920C((s16 *)&rec->pos);
    func_80121770(rec, 0x100);
    mtx = (MATRIX *)(bytes + 0x8C); /* PS1-layout */
    rec->f20 = (u32)rec->pos.y << 0x10;
    *(StgPos *)(bytes + 0xAC) = rec->pos; /* PS1-layout */
    RotMatrixYXZ((SVECTOR *)(bytes + 0x54), mtx); /* PS1-layout */
    scale.vx = 0x200;
    scale.vy = 0x200;
    scale.vz = 0x200;
    ScaleMatrix(mtx, &scale);
    func_80051B68((u8 *)rec, 1, -1, 0x01000008);
}

/* Hands the record `rec` back to the 32-slot actor pool at D_8009CF88 (0x10C bytes a slot): one call of func_800318D8, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_80120E74(StgRec *rec) {
    func_800318D8((u8 *)rec);
}

/* Empty stage handler; returns without reading or changing state. */
void func_80120E94(StgRec *obj) {}

void Stg_cell_select_next(StgRec *);

/* Calls Stg_cell_select_next() and adds 1 to f09. */
void func_80120E9C(StgRec *obj) {
    Stg_cell_select_next(obj);
    obj->f09 = obj->f09 + 1;
}

s32 Stg_route_check_entry(u8 *);
void Stg_track_place_record(StgRec *);
void Stg_route_update_speed(u8 *);

/* Calls Stg_route_update_speed(rec). When the low halfword of Stg_route_check_entry(rec) is 0 it calls func_8002FEA4(rec, f44, 0, 0) and returns. Otherwise
 * it sets the byte +9 to 2, adds (f44 * 3) >> 5 to the halfword +0xDE and calls Stg_track_place_record(rec). */
void func_80120ED4(StgRec *obj) {
    Stg_route_update_speed((u8 *)obj);
    if (((u32)Stg_route_check_entry((u8 *)obj) << 0x10) == 0) {
        /* NEEDED (formlint): reread `obj->f44` x2 cached in a new local of the field's own type: 24 differing
         * lines, size 124 -> 144 B. */
        func_8002FEA4((u8 *)obj, obj->f44, 0, 0); /* f44 read twice: cached in a local it is 24 differing lines, 144 B against 124 */
        return;
    }
    *((u8 *)obj + 0x9) /* PS1-layout */ = 2;
    *(u16 *)((u8 *)obj + 0xDE) /* PS1-layout */ = *(u16 *)((u8 *)obj + 0xDE) /* PS1-layout */ + ((s32)(obj->f44 * 3) >> 5);
    Stg_track_place_record(obj);
}

/* The sub-record at 0xCC as Stg_route_check_entry sees it (PS1-layout: offsets from 0xCC, with the StgRec offsets the same bytes have). */
typedef struct {
    u32 tbl;        /* 0x00 (fCC), address of the cell table (PS1_P) */
    u8 pad04[0x8];
    u8 dir;         /* 0x0C (0xD8) */
    u8 turn;        /* 0x0D (0xD9) */
    u8 idx;         /* 0x0E (0xDA) */
    u8 flags;       /* 0x0F (0xDB) */
    u8 pad10[0x2];
    s16 f12;        /* 0x12 (0xDE) */
    u8 pad14[0x2];
    s16 f16;        /* 0x16 (0xE2) */
    s16 f18;        /* 0x18 (0xE4) */
} StgSubCCCell;
PS1_LAYOUT(StgSubCCCell, 0x1C);

/* Steps the record along the cell it is leaving: once fDE (the blend, f44 * 3 / 32 a frame) passes 0x400 it turns f56 a quarter,
 * puts pos on the next cell edge (offset by side * f12 along the cell, 0x200 across it) and sets f09 = 1; before that it only calls Stg_track_place_record. */
void func_80120F50(StgRec *rec) {
    s8 side;
    u32 cdir;
    StgSubCCCell *cell = (StgSubCCCell *)((u8 *)rec + 0xCC); /* PS1-layout */

    Stg_route_update_speed((u8 *)rec);
    rec->fE0 = 0x7FFF;
    rec->fDE = rec->fDE + ((rec->f44 * 3) >> 5);
    if (rec->fDE > 0x400) {
        rec->fDE = rec->fDE - 0x400;
        if (PS1_P(u8, rec->fCC)[rec->fDA * 8 + 2] & 0x10) {
            side = -1;
            rec->f56 = ((rec->fD8 << 10) + 0xC00) & 0xFFF; /* NEEDED: fD8 read in each arm, as the asm does: cached in one local it changes 15 differing lines, size 508 -> 496 B */
        } else {
            side = 1;
            rec->f56 = ((rec->fD8 << 10) + 0x400) & 0xFFF;
        }
        rec->pos.x = cell->f16;
        rec->pos.z = cell->f18;
        cdir = cell->dir;
        /* f12 read in each arm: cached in a local it is 46 differing lines, 476 B against 508 */
        if (cdir == 0) {
            rec->pos.x -= side * cell->f12;
            rec->pos.z -= 0x200;
        } else if (cdir == 1) {
            rec->pos.x -= 0x200;
            rec->pos.z += side * cell->f12;
        } else if (cdir == 2) {
            rec->pos.x += side * cell->f12;
            rec->pos.z += 0x200;
        } else {
            rec->pos.x += 0x200;
            rec->pos.z -= side * cell->f12;
        }
        rec->f1C = (u32)(s32)rec->pos.x << 16;
        rec->f24 = (u32)(s32)rec->pos.z << 16;
        Stg_cell_select_next(rec);
        cell->flags &= 0xFE;
        cell->f12 = 0;
        rec->f09 = 1;
    } else {
        Stg_track_place_record(rec);
    }
}

/* Checks whether the actor has reached its route entry and prepares the next turn.
 * The cell sub-record receives the corner position, direction and turn distance.
 * Mask 0xE0 equal to 0x40 selects the next entry and returns 0; a reached entry returns 1.
 * FUNCTIONAL: 10 differing lines (score 100): the asm reloads sub->dir into v1, this C into a0 (docs/hard-m7-regperm2.md). */
#ifdef NON_MATCHING
s32 Stg_route_check_entry(u8 *record_bytes) {
    StgRec *obj = (StgRec *)record_bytes;
    StgSubCCCell *sub = (StgSubCCCell *)(record_bytes + 0xCC); /* PS1-layout */
    u8 direction;
    u8 turn_bit;
    s16 cell_z;
    s16 cell_x;
    s32 cell_offset_sum;
    s32 at_corner;
    s32 step; /* 0 or 2: step - 1 is the -1 / +1 edge offset */

    if ((sub->flags & 0xE0) == 0x40) {
        Stg_cell_select_next(obj);
        sub->flags &= 0xBF;
        return 0;
    }
    at_corner = 0;
    direction = obj->f56 >> 10;
    sub->dir = direction;
    cell_x = (obj->pos.x >> 9) + 0x40;
    cell_z = (obj->pos.z >> 9) + 0x40;
    if (direction == 0) {
        cell_z += 1;
    } else if (direction == 1) {
        cell_x += 1;
    }
    if (cell_x == PS1_P(u8, sub->tbl)[sub->idx * 8] && cell_z == PS1_P(u8, sub->tbl)[sub->idx * 8 + 1]) {
        turn_bit = (PS1_P(u8, sub->tbl)[sub->idx * 8 + 2] & 0x10) >> 4;
        cell_offset_sum = (obj->pos.x & 0x1FF) + (obj->pos.z & 0x1FF);
        sub->f12 = cell_offset_sum;
        if (sub->dir < 2) {
            sub->f12 = 0x200 - cell_offset_sum;
        }
        sub->f16 = cell_x - 0x40;
        sub->f18 = cell_z - 0x40;
        if (sub->dir & 1) {
            step = ((turn_bit + ((sub->dir >> 1) & 1) + 1) & 1) * 2;
            sub->f18 = sub->f18 + (step - 1);
        } else {
            sub->f16 += (((turn_bit + ((sub->dir >> 1) & 1)) & 1) * 2) - 1;
        }
        sub->f16 = (u32)(s32)sub->f16 << 9;
        sub->f18 = (u32)(s32)sub->f18 << 9;
        if (turn_bit) {
            sub->turn = (sub->dir + 3) & 3;
        } else {
            sub->turn = (sub->dir + 1) & 3;
        }
        at_corner = 1;
    }
    return at_corner;
}
#else
INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text_8011A194", Stg_route_check_entry);
#endif

/* Places the record at the point offset from its centre by a (cos, sin) step of its heading, then snaps it with func_80030150. */
#ifdef NON_MATCHING
void Stg_track_place_record(StgRec *rec) {
    s8 sign = 1;
    u32 cosv; /* unsigned steps preserve the MIPS low-word coordinate updates */
    u32 sinv;
    StgSubCCCell *sub = (StgSubCCCell *)((u8 *)rec + 0xCC); /* PS1-layout: centre, direction and heading cell */

    if (PS1_P(u8, rec->fCC)[rec->fDA * 8 + 2] & 0x10) {
        sign = -1;
    }
    cosv = rcos(rec->fDE) * 8192;
    sinv = rsin(rec->fDE) * 8192;
    rec->f1C = sub->f16 * 65536; /* PS1-layout */
    rec->f24 = sub->f18 * 65536; /* PS1-layout */
    if (rec->fD8 == 0) {
        rec->f24 -= sinv;
        rec->f1C += sign * cosv;
    } else if (rec->fD8 == 1) {
        rec->f1C -= sinv;
        rec->f24 -= sign * cosv;
    } else if (rec->fD8 == 2) {
        rec->f24 += sinv;
        rec->f1C -= sign * cosv;
    } else {
        rec->f1C += sinv;
        rec->f24 += sign * cosv;
    }
    func_80030150(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
    rec->f56 = (sub->dir << 10) + sign * (u16)sub->f12;
}
#else
INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text_8011A194", Stg_track_place_record);
#endif

/* Updates route speed and acceleration toward the target halfword at fDC.
 * The route entry and distance select braking thresholds and masks 0x01/0x10
 * in the cell flags; mask 0x04 of fDB raises the acceleration limit. */
#ifdef NON_MATCHING
void Stg_route_update_speed(u8 *record_bytes) {
    StgRec *obj = (StgRec *)record_bytes;
    StgSubCC *sub = (StgSubCC *)((u8 *)obj + 0xCC); /* PS1-layout */
    u8 flags = obj->fDB;
    s16 target_speed = obj->fDC;
    s32 accel_limit = 8;
    u8 *row = PS1_P(u8, obj->fCC) + obj->fDA * 8;
    s32 dx = ((row[0] - 0x40) * 512) - obj->pos.x; /* PS1-layout */
    s32 dz = ((row[1] - 0x40) * 512) - obj->pos.z; /* PS1-layout */
    s32 distance_sum;
    s32 braking_distance;
    u32 route_mode = row[2] & 0xE0; /* PS1-layout */

    if (dx < 0) {
        dx = -dx;
    }
    if (dz < 0) {
        dz = -dz;
    }
    distance_sum = dx + dz;
    obj->fE0 = distance_sum + 0x1FF;
    if (flags & 4) {
        accel_limit = 0x20;
    }
    if ((flags & 0x11) == 0) {
        if (route_mode != 0) {
            s32 speed_term = obj->f44;

            s32 base = (speed_term * ((speed_term >> 4) + 6)) >> 4;

            braking_distance = base + 0x180;
            if (route_mode == 0x40) {
                braking_distance = base + 0x380;
            } else if (route_mode == 0x60) {
                braking_distance = base + 0x580;
            }
            if (braking_distance >= (s16)distance_sum) {
                sub->f0F |= 0x10;
                obj->f4C = 0;
            }
        } else {
            s32 speed_term = obj->f44 - 0x140;

            braking_distance = ((speed_term * speed_term) >> 7) - speed_term + 0x400;
            if (braking_distance >= (s16)distance_sum) {
                obj->fDB = flags | 1;
                if (obj->f4C > 0) {
                    obj->f4C = 0;
                }
            }
        }
    }
    if (obj->f44 < target_speed) {
        if (obj->f4C < 0) {
            obj->f4C = 0;
        }
        if (obj->f44 < target_speed - 0xD) {
            if (obj->f4C < accel_limit) {
                obj->f4C++;
            }
        } else if (obj->f4C >= 3) {
            obj->f4C -= 2;
        } else {
            obj->f44 = target_speed;
            obj->f4C = 0;
        }
        obj->f44 += obj->f4C;
        if (obj->f44 > target_speed) {
            obj->f44 = target_speed;
            obj->f4C = 0;
        }
    } else if (target_speed < obj->f44) {
        if (obj->f4C > 0) {
            obj->f4C = 0;
        }
        if (target_speed + 0xD < obj->f44) {
            if (-accel_limit < obj->f4C) {
                obj->f4C--;
            }
        } else if (obj->f4C < -2) {
            obj->f4C += 2;
        } else {
            obj->f44 = target_speed;
            obj->f4C = 0;
        }
        obj->f44 += obj->f4C;
        if (obj->f44 < target_speed) {
            obj->f44 = target_speed;
            obj->f4C = 0;
        }
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text_8011A194", Stg_route_update_speed);
#endif

/* Tilts a stage object to the ground slope: samples the ground height (func_8004920C) at two points step apart along x (f56 bit 10 set) or z, centred on the
 * position and 0x80 above it, and adds three times the height difference, signed by f56 bit 11, to the pitch halfword f54. Then subtracts from f54 the
 * speed-like halfword f4C halved (f4C > 0) or doubled. Called with step 0x100 by func_80120D34; step 0 does nothing. */
void func_80121770(StgRec *rec, s32 step) {
    s16 probe[4]; /* probe[3] is never written: func_8004920C copies all 8 bytes to scratchpad 0xC0, and nothing reads 0xC6 (user 2026-11-16) */
    s16 dir_bits; /* NEEDED s16 (f56 >> 10 kept narrow): s32 costs 17 lines, 308 -> 304 B */
    s16 h_back;   /* NEEDED s16 (heights truncated to halfwords): s32 costs 16 lines, 308 -> 300 B */
    s16 h_fwd;    /* NEEDED s16 likewise: s32 costs 17 lines, 308 -> 304 B */
    s32 speed;
    if ((s16)step) {
        dir_bits = rec->f56 >> 10;
        probe[0] = rec->pos.x;
        probe[1] = rec->pos.y - 0x80;
        probe[2] = rec->pos.z;
        if (dir_bits & 1) {
            probe[0] = probe[0] - ((s16)step >> 1);
            h_back = func_8004920C(probe);
            probe[0] += step;
            h_fwd = func_8004920C(probe);
        } else {
            probe[2] = probe[2] - ((s16)step >> 1);
            h_back = func_8004920C(probe);
            probe[2] += step;
            h_fwd = func_8004920C(probe);
        }
        rec->f54 += ((dir_bits & 2) - 1) * (h_fwd - h_back) * 3;
        speed = rec->f4C;
        if (speed > 0) {
            rec->f54 -= speed >> 1;
        } else {
            rec->f54 -= (u32)speed << 1;
        }
    }
}

extern s16 D_80131CEC[][4];

/* Selects the next cell when a track starts or crosses a cell boundary.
 * Type 6 steps the sequence at fD4; other types try random cell transitions.
 * D_80131CEC supplies the sequence length in each 8-byte row; the other
 * columns and shared record fields are not decoded here. */
void Stg_cell_select_next(StgRec *rec) {
    StgSubCC *track = (StgSubCC *)((u8 *)rec + 0xCC); /* PS1-layout */
    s32 entry_index = rec->f0D;
    u8 *entry = PS1_P(u8, entry_index * 8 + (u32)rec->fD0);
    /* NEEDED: sll/sra 16 sign-extends the loop index in the asm; s32 differs in 37 lines (420 -> 392 B). */
    s16 choice;
    u32 next_cell;

    if (entry[4] == 6) { /* PS1-layout: type byte of the 8-byte entry */
        /* NEEDED: caching f09 differs in 38 lines (420 -> 416 B). */
        if (rec->f09 == 0) {
            *(s16 *)((u8 *)rec + 0xE6) /* PS1-layout */ = entry[5]; /* PS1-layout */
        }
        rec->fDA = PS1_P(u8, rec->fD4)[*(s16 *)((u8 *)rec + 0xE6)]; /* PS1-layout */
        *(s16 *)((u8 *)rec + 0xE6) /* PS1-layout */ =
            (*(s16 *)((u8 *)rec + 0xE6) + 1) % D_80131CEC[rec->f0C][0]; /* PS1-layout */
        return;
    }
    for (choice = 0; choice < 4; choice++) {
        u8 *choices;
        s32 random_bits;
        s32 threshold;
        if (rec->f09 == 0) {
            choices = PS1_P(u8, rec->f0D * 8 + (u32)track->f04 + choice);
            next_cell = choices[5]; /* PS1-layout: transition bytes of the 8-byte entry */
            if (choice == 2) {
                break;
            }
        } else {
            choices = PS1_P(u8, track->f0E * 8 + (u32)track->f00 + choice);
            next_cell = choices[4]; /* PS1-layout: transition bytes of the 8-byte entry */
            if (choice == 3) {
                break;
            }
        }
        random_bits = rand() >> (choice * 4);
        threshold = PS1_P(u8, track->f00)[next_cell * 8 + 2] & 0xF;
        if ((random_bits & 0xF) < threshold || threshold == 0) {
            break;
        }
    }
    track->f0E = next_cell;
}



extern u32 D_80132170[];
void func_80051BAC(u8 *rec);

/* Runs the handler that the table D_80132170 holds at f08 with the record. When the mask 1 of f03 is clear f0F moves up by 1; when f0F is 6 it
 * is cleared. The halfwords f90, +0x92 and f94 are gathered into a position; when the mask 1 of f03 is clear, func_800341BC registers a
 * 0x20 area there (flag 0x4000 when the state byte is not 0, else 0x8000, handle word +0x9C) and func_80051BAC(rec) is called. Ends with
 * func_8002C8CC(rec, 0x3C, 0x200, 0).
 * The throwable object's per-frame wrapper: runs its five-entry handler row D_8012DB2C (slot 0 Stg_throwable_launch). */
void Stg_throwable_run(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    u16 effect_pos[4]; /* func_800341BC copies 8 bytes from its first argument: the fourth halfword is never written (stack residue on the PS1) */

    PS1_RESIDUE(effect_pos[3]);
    PS1_FN(StgFn, D_80132170[obj->f08])(obj);
    /* NEEDED (formlint): reread `obj->f03` x2 cached in a new local of the field's own type: 9 differing lines,
     * size 296 -> 276 B. */
    if (!(obj->f03 & 1)) {
        /* NEEDED (formlint): reread `obj->f0F` x2 cached in a new local of the field's own type: 10 differing
         * lines, size 296 -> 292 B. */
        obj->f0F = (u8)(obj->f0F + 1);
    }
    /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
    if ((s8)obj->f0F == 6) {
        obj->f0F = 0;
    }
    effect_pos[0] = *(u16 *)&obj->f90;
    effect_pos[1] = *(u16 *)((u8 *)obj + 0x92); /* PS1-layout: the upper half of f90 */
    effect_pos[2] = *(u16 *)&obj->f94;
    if (!(obj->f03 & 1)) {
        /* the call is written in each arm: one call with a shared argument takes other registers */
        if (obj->state != 0) {
            func_800341BC((u8 *)effect_pos, 0x20, 0, 0x4000, (s32)obj->f01, (u8 *)obj + 0x9C, 0x08000000, 0, 0x80); /* PS1-layout: +0x9C is the handle word */
        } else {
            func_800341BC((u8 *)effect_pos, 0x20, 0, 0x8000, (s32)obj->f01, (u8 *)obj + 0x9C, 0x08000000, 0, 0x80); /* PS1-layout */
        }
        func_80051BAC((u8 *)obj);
    }
    func_8002C8CC((u8 *)obj, 0x3C, 0x200, 0);
}

extern u16 D_80132158[];
extern u16 D_8013215A[];
extern u16 D_80132140[];
extern u16 D_80132142[];
s32 Stg_throwable_hit_bounce(StgRec *arg0);
/* State 0 of the record's handler row: clears the state bytes and the animation frame, sets the velocity words +0x44/+0x48 from the yaw +0x64
 * (-sin and -cos times the speed +0x9C, shifted down by 4; +0x46 = -(+0xA0 << 8)), the fixed-point position +0x34/+0x3C behind the record, the
 * shape bytes +0x96/+0x97 from the frame table (D_80132158 with flag 0x80 of byte +3, else D_80132140), and starts the motion: Stg_throwable_hit_bounce may
 * jump to state 3; +0x90..+0x94 get the position, +0x92 less 0x10. Then the state is stepped.
 * The same function as st00's func_8010F47C (identical asm: tools/families.py).
 * Launch state of a throwable object (the handler row's state 0); its hits go to Stg_throwable_hit_bounce. */
void Stg_throwable_launch(StgRec *rec) {
    /* unused frame slot shared with the sibling functions func_8010F8E8, func_8010FC88 (in this unit): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 unused_frame[4]; /* unused: the original's frame has these 16 bytes */

    rec->f0B = 0;
    rec->state = 0;
    rec->f0C = 0;
    rec->f0E = 0;
    rec->f0F = 0;
    rec->f7C = 0;
    rec->f44 = (u32)(-rsin(rec->f64) * rec->f9C) >> 4;
    rec->f46 = -rec->fA0 << 8;
    rec->f48 = (u32)(-rcos(rec->f64) * rec->f9C) >> 4;
    rec->f4C = 0;
    rec->f50 = 0;
    rec->f9C = 0;
    rec->f88 = 0x3D48000E;
    rec->f4E = 0x200;
    rec->f8C = 0x2C808080;
    func_80030150(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values); /* PS1-layout */
    *(s32 *)((u8 *)rec + 0x34) = rec->f1C - ((u32)rec->f44 << 10); /* PS1-layout */
    *(s32 *)((u8 *)rec + 0x38) = rec->f20; /* PS1-layout */
    *(s32 *)((u8 *)rec + 0x3C) = rec->f24 - ((u32)rec->f48 << 10); /* PS1-layout */
    func_80030150(((StgMoveArr *)rec)->fix2.values, ((StgMoveArr *)rec)->pos2.values); /* PS1-layout */
    rec->f78 = 0;
    if (rec->f03 & 0x80) {
        /* kept as written: reread `rec->f0F` x4 cached in a local changes 34 lines (504 -> 516 B) */
        *((u8 *)rec + 0x96) = D_80132158[*(s8 *)&rec->f0F * 2]; /* PS1-layout */
        *((u8 *)rec + 0x97) = D_8013215A[*(s8 *)&rec->f0F * 2]; /* PS1-layout */
    } else {
        *((u8 *)rec + 0x96) = D_80132140[*(s8 *)&rec->f0F * 2]; /* PS1-layout */
        *((u8 *)rec + 0x97) = D_80132142[*(s8 *)&rec->f0F * 2]; /* PS1-layout */
    }
    *(u16 *)((u8 *)rec + 0x98) = 0x20; /* PS1-layout */
    rec->f74 = 1;
    rec->f00 |= 2;
    if ((s16)Stg_throwable_hit_bounce(rec)) { /* kept as written: cast `(s16)` removed changes 2 lines (504 -> 500 B) */
        rec->f08 = 3;
        rec->f0D = 0;
    }
    *(u16 *)((u8 *)rec + 0x90) = rec->pos.x; /* PS1-layout */
    *(u16 *)((u8 *)rec + 0x92) = rec->pos.y - 0x10; /* PS1-layout */
    *(u16 *)((u8 *)rec + 0x94) = rec->pos.z; /* PS1-layout */
    rec->f0E &= 0xFB;
    rec->f08++;
}

/* Two tables of 4-byte entries (two halfwords each); the second halfword has its own symbol, so it is indexed through it (entry index * 2). */
void func_80122858(StgRec *arg0, StgFx *arg1);
void Stg_integrate_clamped_velocity(StgRec *arg0);

/* Reads the hit flags f9C. With the mask 0x20000000 it sets f44 and f48 from the player's heading
 * (-rsin and -rcos times 0x20, shifted down by 4), f46 to -0x1000 and the state to 1 (then it goes on to the f7C test
 * below). Otherwise a hit mask (0x1C000000 in state 1,
 * 0x1A000000 in state 0) ends the record: f9C is cleared, an effect record from func_80031618 is filled by func_80122858 when there
 * is one, f00 is cleared and func_800318D8 is called; so does a nonzero f7C when the mask 1 of f03 is clear (with the mask set f7C is
 * cleared instead). Otherwise it copies fix and pos to fix2 and pos2, sets f8C to 0x2C808080, takes the shape bytes +0x96 and +0x97
 * from D_80132158/5A (the mask 0x80 of f03 set) or D_80132140/42 at (s8)f0F * 2, calls Stg_integrate_clamped_velocity, func_80030150 on both pairs and
 * Stg_throwable_hit_bounce; a nonzero (s16) result sets f08 to 3 and clears f0D; then f0C at 0x96 or more does the same, else f0C
 * moves up by 1. Last the
 * halfwords +0x90..+0x94 get the position (+0x92 less 0x10) and the byte +0x76 is cleared.
 * Slot 1 of the throwable's handler row D_80132170: its flight after a launch: integrates the velocity until a bounce or the f0C timeout moves it to slot 3; a 0x20000000 hit kicks it again, other hits end it. */
/* FAKEMATCH(frame-pad, D7, edited body): unused local sizes the original frame (2026-11-07), and the player yaw address is held across rsin for rcos (2026-10-26). */
void Stg_throwable_fly(StgRec *rec) {
    u32 flags;
    StgFx *fx;
    u8 life; /* unsigned copy of the s8 f0C: the compare is sltiu, not slti (matching form) */
    s32 pad[6]; /* unused: the original frame is 0x18 bytes larger than the C needs */

    flags = rec->f9C;
    if (flags & 0x20000000) {
        /* a pointer to the heading: the original holds its address in s0 across the rsin/rcos calls, direct pl->rot.y expressions reload it */
        s16 *heading = &((PL_WORK *)D_800B51B0)->rot.y;

        rec->f44 = (-rsin(*heading) * 0x20) >> 4;
        rec->f46 = -0x1000;
        rec->f48 = (-rcos(*heading) * 0x20) >> 4;
        rec->state = 1;
        rec->f9C = 0; /* matching: f9C is cleared again at step/despawn on paths that share these labels; dropping the first reset changes 17 listing lines and the size, the despawn one changes a line */
        goto step;
    }
    if (rec->state != 0) {
        if (!(flags & 0x1C000000)) {
            goto step;
        }
        goto despawn;
    }
    if (flags & 0x1A000000) {
        goto despawn;
    }
step:
    rec->f9C = 0;
    if (rec->f03 & 1) {
        goto clear;
    }
    if (rec->f7C == 0) {
        goto body;
    }
despawn:
    rec->f9C = 0;
    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        func_80122858(rec, fx);
    }
    rec->f00 = 0;
    func_800318D8((u8 *)rec);
    return;
clear:
    rec->f7C = 0;
body:
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    rec->f8C = 0x2C808080;
    if (rec->f03 & 0x80) {
        /* kept as written: reread `rec->f0F` x4 cached in a local changes 23 lines (628 -> 604 B) */
        ((StgEffectMotionRec *)rec)->shape_u = D_80132158[(s8)rec->f0F * 2];
        ((StgEffectMotionRec *)rec)->shape_v = D_8013215A[(s8)rec->f0F * 2];
    } else {
        ((StgEffectMotionRec *)rec)->shape_u = D_80132140[(s8)rec->f0F * 2];
        ((StgEffectMotionRec *)rec)->shape_v = D_80132142[(s8)rec->f0F * 2];
    }
    Stg_integrate_clamped_velocity(rec);
    func_80030150(((StgMoveArr *)rec)->fix2.values, ((StgMoveArr *)rec)->pos2.values);
    func_80030150(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
    if ((s16)Stg_throwable_hit_bounce(rec) != 0) { /* kept as written: cast `(s16)` removed changes 6 lines (628 -> 624 B) */
        rec->f08 = 3;
        rec->f0D = 0;
    }
    life = rec->f0C;
    if (life >= 0x96) {
        rec->f08 = 3;
        rec->f0D = 0;
    } else {
        rec->f0C = life + 1;
    }
    ((StgEffectMotionRec *)rec)->effect_x = rec->pos.x;
    ((StgEffectMotionRec *)rec)->effect_y = rec->pos.y - 0x10;
    ((StgEffectMotionRec *)rec)->effect_z = rec->pos.z;
    rec->f76 = 0;
}

/* Ends the object with an effect. The position and the halfwords +0x90..+0x94 are set from the high halfwords at +0x1E, +0x22 and +0x26,
 * f88 and f8C are 0x3D48000E and 0x2C808080, the shape bytes +0x96 and +0x97 come from D_80132158/5A (the mask 0x80 of f03 set) or
 * D_80132140/42 at (s8)f0F * 2, and the halfword +0x98 is 0x20. An effect record from func_80031618 is filled by func_80122858 when
 * there is one; then f00 is cleared and func_800318D8 is called.
 * Slot 2 of the throwable's handler row D_80132170: ends the object with its break effect and frees the record. */
void Stg_throwable_break(StgRec *obj) {
    s32 x;
    s32 y;
    s32 z;
    StgFx *fx;
    /* unused frame slot shared with the sibling functions func_80113100, func_8011E334, Stg_throwable_launch (in this unit): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 pad[4]; /* unused: the original frame is 0x10 bytes larger than the C needs */

    x = *(u16 *)((u8 *)obj + 0x1E); /* PS1-layout: the high halfwords of the fixed-point words */
    y = *(u16 *)((u8 *)obj + 0x22); /* PS1-layout */
    z = *(u16 *)((u8 *)obj + 0x26); /* PS1-layout */
    obj->f88 = 0x3D48000E;
    obj->f8C = 0x2C808080;
    obj->pos.x = x;
    *(u16 *)((u8 *)obj + 0x90) = x; /* PS1-layout */
    obj->pos.y = y;
    *(u16 *)((u8 *)obj + 0x92) = y; /* PS1-layout */
    obj->pos.z = z;
    *(u16 *)((u8 *)obj + 0x94) = z; /* PS1-layout */
    if (obj->f03 & 0x80) {
        /* kept as written: reread `obj->f0F` x4 cached in a local changes 20 lines (268 -> 248 B) */
        /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
        /* NEEDED (formlint): reread `obj->f0F` x4 cached in a new local of the field's own type: 20 differing
         * lines, size 268 -> 248 B. */
        *((u8 *)obj + 0x96) = D_80132158[(s8)obj->f0F * 2]; /* PS1-layout */
        /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
        *((u8 *)obj + 0x97) = D_8013215A[(s8)obj->f0F * 2]; /* PS1-layout */
    } else {
        /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
        *((u8 *)obj + 0x96) = D_80132140[(s8)obj->f0F * 2]; /* PS1-layout */
        /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
        *((u8 *)obj + 0x97) = D_80132142[(s8)obj->f0F * 2]; /* PS1-layout */
    }
    *(u16 *)((u8 *)obj + 0x98) = 0x20; /* PS1-layout */
    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        func_80122858(obj, fx);
    }
    obj->f00 = 0;
    func_800318D8((u8 *)obj);
}

extern s16 D_800B5206[];
/* State 1 of the record's other handler row (see func_8010F674, of which this is the variant without the +0x7C and flag-1 test): the flags +0x9C decide.
 * Bit 0x20000000 starts a throw along the player's yaw (speeds +0x44/+0x48 = -sin/-cos * 32 >> 4, +0x46 = -0x1000, states +8 and +0xA = 1, +0x4E = 0x200).
 * Else any hit flag (0x1C000000 in state 1, 0x1A000000 in state 0) ends the record: effect func_80122858, byte +0 = 0 and func_800318D8. Otherwise
 * the shape bytes +0x96/+0x97 come from the frame tables (as in func_8010F47C) while the speeds +0x44/+0x48 are not both 0, +0x34/+0x2C take the
 * positions, Stg_integrate_clamped_velocity steps, Stg_throwable_hit_bounce may hit, +0x90..+0x94 get the position (+0x92 less 0x10), and the counter +0xD (at most 0x1E, flashing
 * the colour word +0x8C on every frame whose bit it shares with 1 or, from 0xF on, -1) runs out into the hit code, written out at each of its three places (a goto to one copy does not match).
 * The same function as st00's Stg_step_launched_object_blink_out (identical asm: tools/families.py).
 * Slot 3 of the throwable's handler row D_80132170 (st00's Stg_step_launched_object_blink_out). */
/* FAKEMATCH(frame-pad, edited body): unused local sizes the original frame (2026-11-07). */
void Stg_step_launched_object_blink_out(StgRec *rec) {
    s32 unused_frame[4]; /* unused: the original's frame has these 16 bytes */
    StgFx *fx;
    s16 m;

    if (rec->f9C & 0x20000000) {
        rec->f44 = (s32)((u32)-rsin(D_800B5206[0]) << 5) >> 4;
        rec->f46 = -0x1000;
        rec->f48 = (s32)((u32)-rcos(D_800B5206[0]) << 5) >> 4;
        rec->state = 1;
        rec->f08 = 1;
        rec->f4C = 0;
        rec->f4E = 0x200;
        rec->f50 = 0;
        rec->f9C = 0;
    } else if (rec->state != 0) {
        if (rec->f9C & 0x1C000000) {
            rec->f9C = 0;
            fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                func_80122858(rec, fx);
            }
            rec->f00 = 0;
            func_800318D8((u8 *)rec);
            return;
        }
    } else if (rec->f9C & 0x1A000000) {
        rec->f9C = 0;
        fx = (StgFx *)func_80031618();
        if (fx != NULL) {
            func_80122858(rec, fx);
        }
        rec->f00 = 0;
        func_800318D8((u8 *)rec);
        return;
    }
    rec->f9C = 0;
    if (rec->f44 != 0 || rec->f46 != 0 || rec->f48 != 0) {
        if (rec->f03 & 0x80) {
            /* kept as written: reread `rec->f0F` x4 cached in a local changes 39 lines (660 -> 664 B) */
            ((StgEffectMotionRec *)rec)->shape_u = D_80132158[(s8)rec->f0F * 2];
            ((StgEffectMotionRec *)rec)->shape_v = D_8013215A[(s8)rec->f0F * 2];
        } else {
            ((StgEffectMotionRec *)rec)->shape_u = D_80132140[(s8)rec->f0F * 2];
            ((StgEffectMotionRec *)rec)->shape_v = D_80132142[(s8)rec->f0F * 2];
        }
    }
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->pos2 = rec->pos;
    Stg_integrate_clamped_velocity(rec);
    func_80030150(((StgMoveArr *)rec)->fix2.values, ((StgMoveArr *)rec)->pos2.values); /* PS1-layout */
    func_80030150(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values); /* PS1-layout */
    Stg_throwable_hit_bounce(rec);
    ((StgEffectMotionRec *)rec)->effect_x = rec->pos.x;
    ((StgEffectMotionRec *)rec)->effect_y = rec->pos.y - 0x10;
    ((StgEffectMotionRec *)rec)->effect_z = rec->pos.z;
    if (rec->f0D < 0x1E) {
        if (rec->f0D < 0xF) {
            m = 1;
        } else {
            m = -1;
        }
        if (rec->f0D & m) {
            if ((u8)rec->f8C == 0xFF) {
                rec->f8C = 0x2C808080;
            } else {
                rec->f8C = 0x2CFFFFFF;
            }
        }
        rec->f0D = rec->f0D + 1;
    } else {
        fx = (StgFx *)func_80031618();
        if (fx != NULL) {
            func_80122858(rec, fx);
        }
        rec->f00 = 0;
        func_800318D8((u8 *)rec);
    }
}

/* Sets f88 and f8C to 0x3D48000E and 0x2C808080, clears f7C and the byte +0x76, calls func_80030150 on the words +0x1C and the position at
 * +0x14, sets the halfwords +0x90..+0x94 to the position (+0x92 less 0x10), copies fix and pos to fix2 and pos2, takes the shape bytes
 * +0x96 and +0x97 from D_80132158/5A (the mask 0x80 of f03 set) or D_80132140/42 at (s8)f0F * 2, sets the halfword +0x98 to 0x20 and sets
 * the mask 2 in f00.
 * Slot 4 of the throwable's handler row D_80132170: holds the object still, refreshing its sprite fields at its position. */
void Stg_throwable_draw_still(StgRec *rec) {
    StgMove *m = (StgMove *)rec;
    /* unused frame slot shared with the sibling functions func_80113100, func_8011E334, Stg_throwable_launch (in this unit): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 pad[4]; /* unused: the original frame is 0x10 bytes larger than the C needs */

    rec->f88 = 0x3D48000E;
    rec->f8C = 0x2C808080;
    rec->f7C = 0;
    *(u8 *)((u8 *)rec + 0x76) = 0; /* PS1-layout */
    func_80030150(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values); /* PS1-layout */
    *(u16 *)((u8 *)rec + 0x90) = m->pos.x; /* PS1-layout */
    *(s16 *)((u8 *)rec + 0x92) = m->pos.y - 0x10; /* PS1-layout */
    *(u16 *)((u8 *)rec + 0x94) = m->pos.z; /* PS1-layout */
    m->fix2 = m->fix;
    m->pos2 = m->pos;
    if (rec->f03 & 0x80) {
        /* kept as written: reread `rec->f0F` x4 cached in a local changes 19 lines (332 -> 300 B) */
        *((u8 *)rec + 0x96) = D_80132158[(s8)rec->f0F * 2]; /* PS1-layout */
        *((u8 *)rec + 0x97) = D_8013215A[(s8)rec->f0F * 2]; /* PS1-layout */
    } else {
        *((u8 *)rec + 0x96) = D_80132140[(s8)rec->f0F * 2]; /* PS1-layout */
        *((u8 *)rec + 0x97) = D_80132142[(s8)rec->f0F * 2]; /* PS1-layout */
    }
    *(u16 *)((u8 *)rec + 0x98) = 0x20; /* PS1-layout */
    rec->f00 |= 2;
}

typedef struct { s32 w[13]; } StgBlk52; /* 0x34 bytes copied word by word */
PS1_LAYOUT(StgBlk52, 0x34);
void Stg_fill_position_effect_19(StgRec *, StgFx *);
/* Returns 1 only in the hit-mask 0x1000 branch when |f46| is at most 0xA00 (it then clears f44, f46, f48, f4C, f4E and f50), else 0.
 * It gets the hit mask from func_8004B414; with the mask 0x1000 and a larger |f46|, f46 becomes |f46 * 0xA0| >> 8 and f44 and f48 are
 * halved. Effects follow when the mask is nonzero. With 0x1000 and Game_stage 0xB with pos.y -1, the record is freed (func_80031930),
 * sound 0x102 plays (func_8001A050) and Stg_fill_position_effect_19 fills an effect record from func_80031618, which first gets the 0x34 bytes at +0x88
 * copied to its +0x14. Otherwise sound 0xB3 plays (skipped without 0x1000 when that stage and pos.y hold) and the effect record gets
 * kind 1, f2 0x83, f3 0 and the same copy. Last func_8004AC8C is called on the words at +0x44 with the hit mask.
 * The bounce hit test of a throwable object (called from Stg_throwable_launch and the flight states). */
s32 Stg_throwable_hit_bounce(StgRec *obj) {
    s32 ret = 0;
    s32 hit = func_8004B414((u8 *)obj);
    StgFx *fx;

    if (hit != 0) {
        if (hit & 0x1000) {
            if (obj->f46 >= 0 ? obj->f46 <= 0xA00 : -obj->f46 <= 0xA00) {
                ret = 1;
                obj->f44 = 0;
                obj->f46 = 0;
                obj->f48 = 0;
                obj->f4C = 0;
                obj->f4E = 0;
                obj->f50 = 0;
            } else {
                s32 t = obj->f46 * 0xA0;
                u32 r;

                r = (u32)t >> 8;
                if (t < 0) {
                    r = (u32)-t >> 8;
                }
                obj->f46 = r;
                obj->f44 = obj->f44 >> 1;
                obj->f48 = obj->f48 >> 1;
            }
            if (*(s8 *)&Game_stage == STAGE_LAKE_JYUN && obj->pos.y == -1) {
                func_80031930((u8 *)obj);
                func_8001A050(0x102, &obj->pos);
                fx = (StgFx *)func_80031618();
                if (fx != 0) {
                    *(StgBlk52 *)((u8 *)fx + 0x14) = *(StgBlk52 *)((u8 *)obj + 0x88); /* PS1-layout */
                }
                Stg_fill_position_effect_19(obj, fx);
            } else {
                func_8001A050(0xB3, &obj->pos);
                fx = (StgFx *)func_80031618();
                if (fx != 0) {
                    fx->kind = 1;
                    fx->f2 = 0x83;
                    fx->f3 = 0;
                    *(StgBlk52 *)((u8 *)fx + 0x14) = *(StgBlk52 *)((u8 *)obj + 0x88); /* PS1-layout */
                }
            }
        } else {
            if (!(*(s8 *)&Game_stage == STAGE_LAKE_JYUN && obj->pos.y == -1)) {
                func_8001A050(0xB3, &obj->pos);
            }
            fx = (StgFx *)func_80031618();
            if (fx != 0) {
                fx->kind = 1;
                fx->f2 = 0x83;
                fx->f3 = 0;
                *(StgBlk52 *)((u8 *)fx + 0x14) = *(StgBlk52 *)((u8 *)obj + 0x88); /* PS1-layout */
            }
        }
        func_8004AC8C((SVECTOR *)((u8 *)obj + 0x44), hit); /* PS1-layout */
    }
    return ret;
}

/* Velocity step: adds the accelerations f4C/f4E/f50 to the speeds f44/f46/f48, clamps each to +-0x6000 and adds each << 8 to the fixed-point position
 * f1C/f20/f24. The original then rewrites pos unchanged (STG_REWRITE_HALF). */
void Stg_integrate_clamped_velocity(StgRec *rec) {
    rec->f44 += rec->f4C;
    rec->f46 += rec->f4E;
    rec->f48 += rec->f50;
    if (rec->f44 < -0x6000) {
        rec->f44 = -0x6000;
    } else if (rec->f44 > 0x6000) {
        rec->f44 = 0x6000;
    }
    if (rec->f46 < -0x6000) {
        rec->f46 = -0x6000;
    } else if (rec->f46 > 0x6000) {
        rec->f46 = 0x6000;
    }
    if (rec->f48 < -0x6000) {
        rec->f48 = -0x6000;
    } else if (rec->f48 > 0x6000) {
        rec->f48 = 0x6000;
    }
    rec->f1C += (u32)rec->f44 << 8;
    rec->f20 += (u32)rec->f46 << 8;
    rec->f24 += (u32)rec->f48 << 8;
    STG_REWRITE_HALF(rec->pos.x);
    STG_REWRITE_HALF(rec->pos.y);
    STG_REWRITE_HALF(rec->pos.z);
}

/* Fills the effect record: kind 5, f2 0x80, f3 0x42 when the record's state is 0 else 2, and f38 = the record's position. */
void func_80122858(StgRec *obj, StgFx *fx) {
    fx->kind = 5;
    fx->f2 = 0x80;
    if (obj->state == 0) {
        fx->f3 = 0x42;
    } else {
        fx->f3 = 2;
    }
    fx->f38 = obj->pos;
}

/* Fills an effect record as kind 1, variant 0x19 at the record's position (shl_05's Stg_fill_position_effect_19).
 * Fills the effect record: kind 1, f2 0x19, f3 0 and f38 = the record's position. */
void Stg_fill_position_effect_19(StgRec *obj, StgFx *fx) {
    fx->kind = 1;
    fx->f2 = 0x19;
    fx->f3 = 0;
    fx->f38 = obj->pos;
}

extern u32 D_80132184[];

/* Per-frame step of a stage object the Leave choice runs (an entry of the dispatch table D_8012DB2C, an ObjCall; the object that
 * func_80122A9C sets up). Argument: the object slot. It first keeps last frame's values (the position at +0x14, the fixed-point
 * position at +0x1C..+0x28 and the rotation at +0x54 are copied to +0x2C, +0x34 and +0x5C), draws a random halfword into +0xBE,
 * and runs the sub-handler D_80132184[f08] (func_80122A9C is entry 0). Then it rebuilds the object's rotation matrix at +0x8C from
 * the three angles at +0x54 (RotMatrixYXZ) and scales it by 0x200 on every axis. With flag 2 set it calls func_8002C8CC with
 * values derived from the angle at +0x58 (what that call does is not known). With flag 1 and bit 2 of +0xBC set it lowers the
 * position by 0x20, appends a record to the near-object table with func_800341BC (nearobj_table.c) and puts the position back.
 * Which object this is on screen was not seen; hence no name. The word stores and views over the record are PS1 layout.
 * codegen: the slot is viewed through a cast at each use; a local StgRec * copy of the slot takes a second register (the original has one). */
#define OBJ ((StgRec *)obj)
#define MOVE ((StgMove *)obj)
void func_801228EC(ObjHdr *obj) {
    s32 scale_words[3];
    MATRIX *mtx;

    MOVE->pos2 = MOVE->pos;
    MOVE->fix2 = MOVE->fix;
    MOVE->rot2 = MOVE->rot;
    mtx = (MATRIX *)((u8 *)obj + 0x8C); /* PS1-layout */
    OBJ->fBE = rand();
    PS1_FN(StgFn, D_80132184[OBJ->f08])(OBJ);
    RotMatrixYXZ((SVECTOR *)((u8 *)obj + 0x54) /* PS1-layout */, mtx);
    scale_words[0] = 0x200;
    scale_words[1] = 0x200;
    scale_words[2] = 0x200;
    ScaleMatrix(mtx, (VECTOR *)scale_words);
    if (OBJ->f00 & 2) {
        func_8002C8CC((u8 *)obj, 0x32 - (OBJ->f58 >> 6), 0x2C0 - (OBJ->f58 >> 4) * 3, 0);
    }
    if ((OBJ->f00 & 1) && (OBJ->fBC & 2)) {
        OBJ->pos.y -= 0x20;
        MOVE->fix.y = OBJ->pos.y << 16;
        func_800341BC((u8 *)&OBJ->pos, 0x20, 0, 0x8000, OBJ->f01, (u8 *)obj + 0xC4, 0x04880000, 0, 0x80); /* PS1-layout */
        OBJ->pos.y += 0x20;
        MOVE->fix.y = OBJ->pos.y << 16;
    }
}
#undef OBJ
#undef MOVE

extern u8 D_801321A8[];

/* Entry 0 of the sub-handler table D_80132184 (called by func_801228EC through the record's byte +8): the set-up of the stage object func_801228EC runs
 * object. Argument: the object record. It stores the starting position at +0xAC, clears the motion words (+0x44, +0x48, +0x54,
 * +0x58, +0x64, +0x70, +0x74), sets the angle +0x54 to 0x400 and the heading +0x56 from the low three bits of f0C, turns flags 2 and 4
 * on, looks the object's table entry up (func_8002F9C4), clears fBC and fC0, builds the rotation matrix at +0x8C scaled by 0x200,
 * points +0x78 at D_801321A8 and leaves the object in sub-handler 1 (f08, f09 = 1) with the colour 0x808080. What D_801321A8
 * holds was not read. */
void func_80122A9C(StgRec *obj) {
    s32 scale_words[3];
    MATRIX *mtx;

    *(StgPos *)((u8 *)obj + 0xAC) = obj->pos; /* PS1-layout */
    STG_SET_HALF_PAIR(obj->f54, obj->f56, 0, 0);
    STG_SET_HALF_PAIR(obj->f58, obj->f5A, 0, 0);
    STG_SET_HALF_PAIR(obj->f44, obj->f46, 0, 0);
    STG_SET_HALF_PAIR(obj->f48, obj->f4A, 0, 0);
    STG_SET_HALF_PAIR(obj->f64, obj->f66, 0, 0);
    STG_SET_BYTE_QUAD(obj->f70, obj->f71, obj->f72, obj->f73, 0, 0, 0, 0);
    STG_SET_BYTE_QUAD(obj->f74, obj->f75, obj->f76, obj->f77, 0, 0, 0, 0);
    obj->f54 = 0x400;
    obj->f58 = 0;
    obj->f00 |= 6;
    obj->f56 = ((u32)(s32)obj->f0C << 9) & 0xE00;
    func_8002F9C4((u8 *)obj, NULL);
    mtx = (MATRIX *)((u8 *)obj + 0x8C); /* PS1-layout */
    obj->fBC = 0;
    obj->fC0 = 0;
    RotMatrixYXZ((SVECTOR *)((u8 *)obj + 0x54), mtx); /* PS1-layout */
    scale_words[0] = 0x200;
    scale_words[1] = 0x200;
    scale_words[2] = 0x200;
    ScaleMatrix(mtx, (VECTOR *)scale_words);
    obj->f78 = (s32)PS1_A(D_801321A8);
    obj->f6E = 0x400;
    obj->f10 = 0;
    obj->f08 = 1;
    obj->f09 = 1;
    ((StgStateHw *)obj)->state_f0B = 0;
    obj->fB4 = 0x808080;
}

extern u32 D_80132190[];

/* Runs the mode handler that D_80132190 holds at f09 with the record, then stores the position at +0xAC. When the flag 1 of fBC is set it
 * clears f09 and the halfword of state and f0B (+0xA) and clears that flag. */
void func_80122BA4(StgRec *obj) {
    PS1_FN(StgFn, D_80132190[obj->f09])(obj);
    *(StgPos *)((u8 *)obj + 0xAC) = obj->pos; /* PS1-layout */
    if (obj->fBC & 1) {
        obj->f09 = 0;
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        obj->fBC = obj->fBC & 0xFFFE;
    }
}

/* Hands the record `rec` back to the 32-slot actor pool at D_8009CF88 (0x10C bytes a slot): one call of func_800318D8, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_80122C34(StgRec *rec) {
    func_800318D8((u8 *)rec);
}

/* A mode handler of D_80132190 (called by
 * func_80122BA4 for the mode f09 = 0): state 0 sets the counter +0xC0 to 0x3C and bit 1 of the flags, state 1 counts it down while the object sinks by 2 a frame, and when it passes zero state 2 begins: the
 * height +0x4E is taken, +0x46 = 0x10, and from then on the object bobs (the height is +0x4E plus +0x46 times the sine table D_800BBCF8 at the counter, >> 12, the counter runs 0..0x3F), turns (+0x54 steps down
 * by 0x10, +0x56 up by 0x20, +0x58 up by 0x10 until it is 0x400, all modulo 0x1000). In every state the player is tested last: |dy| < 0x80 and dx * dx + dz * dz < 0x400 (the player's record at D_800B51B0) make the
 * sound 5 (func_8001A008), the mode f09 = 4 and the state 0. What the object is on screen was not seen.
 * MATCHING (m7-swfix16; was FUNCTIONAL): the touch test takes the three differences in a row (x, y, z) and the absolute value of dy as a
 * ternary in the condition. Measured in place with tools/diff.py func_80122C54 --unit st05/text_8011A194: the FUNCTIONAL form (the z
 * coordinates in locals of their own, `if (dy < 0) dy = -dy;` before dz), 22 differing lines, same size (the player's pointer in a2 for a3);
 * the three differences in a row with that `if`, 14 lines, 520 vs 524 B; dy's `if` and dz after it, 21; dz inside the condition, 22;
 * the ternary in the condition, MATCH. Equivalence test (kept): src/pc/functest/st05_func_80122C54.c. */
void func_80122C54(StgRec *obj) {
    StgSub *sub = (StgSub *)((u8 *)obj + 0xBC); /* PS1-layout: the flag/counter group at +0xBC */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 dx;
    s32 dz;
    s32 dy;
    s16 next_state; /* s16: as an s32, 4 differing lines (tools/diff.py func_80122C54 --unit st05/text_8011A194) */

    switch (obj->state) {
    case 0:
        *(s16 *)&obj->fC0 = 0x3C;
        next_state = obj->state + 1;
        obj->f00 |= 2;
        obj->state = next_state;
        /* fallthrough */
    case 1:
        *(u16 *)&sub->f4 = *(u16 *)&sub->f4 - 1;
        if ((s16)*(u16 *)&sub->f4 < 0) {
            obj->f46 = 0x10;
            obj->state = obj->state + 1;
            obj->f4E = obj->pos.y;
            *(u16 *)&sub->f4 = 0;
        } else {
            obj->pos.y = obj->pos.y - 2;
            obj->f20 = (s32)((u32)obj->f46 << 12);
            goto done;
        }
        /* fallthrough */
    case 2:
        if ((s16)*(u16 *)&sub->f4 == 0x40) {
            *(u16 *)&sub->f4 = 0;
        }
        if (obj->f54 != 0) {
            obj->f54 = (obj->f54 - 0x10) & 0xFFF;
        }
        obj->f56 = (obj->f56 + 0x20) & 0xFFF;
        if (obj->f58 != 0x400) {
            obj->f58 = (obj->f58 + 0x10) & 0xFFF;
        }
        obj->pos.y = obj->f4E + ((obj->f46 * D_800BBCF8[(s16)*(u16 *)&sub->f4]) >> 12);
        obj->f20 = (s32)((u32)obj->f46 << 12);
        *(u16 *)&sub->f4 = (*(u16 *)&sub->f4 + 1) & 0x3F;
    }
done:
    dx = obj->pos.x - pl->pos.x;
    dy = obj->pos.y - pl->pos.y;
    dz = obj->pos.z - pl->pos.z;
    if ((dy < 0 ? -dy : dy) < 0x80 && dx * dx + dz * dz < 0x400) {
        func_8001A008(5, 0, 0);
        obj->f09 = 4;
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
    }
}

/* Clears the mask 2 in f00. */
void func_80122E60(StgRec *obj) {
    obj->f00 &= 0xFD;
}

/* Sets the mask 2 in the first byte (f00). */
void func_80122E74(StgRec *obj) {
    *(u8 *)obj |= 2; /* PS1-layout */
}

/* Stg_move_hit_step: per-frame movement step of a stage record (obj), a mode handler reached through the overlay's handler table. In state 0 it first sets state 1,
 * f66 = 0x400 and bit 1 of the flags byte f00. Each frame adds the three accelerations f4C/f4E/f50 to the three speeds f44/f46/f48, adds each speed shifted left by
 * 8 to the matching fixed-point position word (+0x1C..+0x24), rounds the 16-bit position with func_80030150 and asks func_8004B414 for the hit mask; when its
 * bit 0x1000 is set: bit 0 of fBC is set if f66 is 0, the accelerations f4C and f50 are cleared, the speeds f44 and f48 are halved, the heading f56 advances by f66
 * (modulo 0x1000), f66 drops by 0x20 and bit 1 of fBC is set. What f66 and fBC stand for is not known. */
void Stg_move_hit_step(StgRec *obj) {
    s32 state;

    state = obj->state;
    if (state != 1) { /* codegen: the two-case switch is written as the compare chain the original dispatch produces (mode 1 first, then the range, then mode 0) */
        if (state >= 2) {
            return;
        }
        if (state != 0) {
            return;
        }
        obj->state = 1;
        obj->f66 = 0x400;
        obj->f00 |= 2;
    }
    obj->f44 = obj->f44 + obj->f4C;
    /* Caching obj->f46: formlint 19 differing lines. */
    obj->f46 = obj->f46 + obj->f4E;
    obj->f48 = obj->f48 + obj->f50;
    ((StgMove *)obj)->fix.x = ((StgMove *)obj)->fix.x + (s32)((u32)obj->f44 << 8);
    ((StgMove *)obj)->fix.y = ((StgMove *)obj)->fix.y + (s32)((u32)obj->f46 << 8);
    ((StgMove *)obj)->fix.z = ((StgMove *)obj)->fix.z + (s32)((u32)obj->f48 << 8);
    func_80030150(((StgMotionArr *)obj)->fix.values, ((StgMotionArr *)obj)->pos.values);
    if (func_8004B414((u8 *)obj) & 0x1000) {
        if (obj->f66 == 0) {
            obj->fBC = obj->fBC | 1;
        }
        obj->f4C = 0;
        obj->f50 = 0;
        obj->f44 = obj->f44 >> 1;
        obj->f48 = obj->f48 >> 1;
        obj->f56 = (obj->f56 + obj->f66) & 0xFFF;
        obj->f66 = obj->f66 - 0x20;
        obj->fBC = obj->fBC | 2;
    }
}

/* A mode handler of the overlay's table (the hop of a falling record): in state 0 it sets state 1, the speed f46 = -0x32, the acceleration f4E = 4 and bit 1 of the flags byte f00. Each frame the speed f46 is added to
 * the height pos.y (and, shifted left by 16, stored in the word +0x20) and the acceleration to the speed; when func_8004B414 reports the floor (bit 12) the state becomes 2 and bit 0 of fBC is set (func_80122BA4
 * then sends the record back to mode 0). */
void func_80122FE4(StgRec *obj) {
    s32 state;
    u16 y;

    state = obj->state;
    if (state != 1) { /* the two-case switch written as the compare chain the original dispatch produces (see Stg_move_hit_step) */
        if (state >= 2) {
            return;
        }
        if (state != 0) {
            return;
        }
        obj->state = 1;
        obj->f46 = -0x32;
        obj->f00 |= 2;
        obj->f4E = 4;
    }
    y = ((StgMove *)obj)->pos.y + obj->f46;
    ((StgMove *)obj)->pos.y = y;
    obj->f20 = (u32)y << 16;
    obj->f46 = obj->f46 + obj->f4E;
    if (func_8004B414((u8 *)obj) & 0x1000) {
        obj->state = 2;
        obj->fBC = obj->fBC | 1;
    }
}

/* In state 0 only, calls func_800318D8 on the record, plays func_8001DA8C(0x611) and adds 1 to the state. */
void func_80123094(StgRec *obj) {
    if (obj->state == 0) {
        func_800318D8((u8 *)obj);
        func_8001DA8C(0x611U);
        obj->state = (u8) (obj->state + 1);
    }
}

extern u32 D_801321B4[];

/* Runs the function that the table D_801321B4 holds at the effect record's f3, with the record. */
void func_801230E8(ObjHdr *h) {
    StgFx *effect = (StgFx *)h;
    PS1_FN(StgFxFn, D_801321B4[effect->f3])(effect);
}

extern u32 D_801321BC[];

/* Per-frame step of a stage effect (kind unknown): saves the previous position, rotation and fixed-point position, runs the mode handler D_801321BC[f08], rebuilds the
 * matrix at +0x8C from the angles at +0x54 scaled to 0x200 in all three axes, copies the position to +0xAC, and queues the hit test (bit 0 of the flags) and the draw (bit 1).
 * Kind 0 of the two-entry kind table D_801321B4 (by f3): the route actor's per-frame wrapper (its f08 table starts with Stg_route_actor_init). */
void Stg_route_actor_run(StgFx *h) {
    MATRIX *orient;
    s32 scale_xyz[3];

    ((StgMove *)h)->pos2 = ((StgMove *)h)->pos;
    ((StgMove *)h)->fix2 = ((StgMove *)h)->fix;
    ((StgMove *)h)->rot2 = ((StgMove *)h)->rot;
    PS1_FN(StgFn, D_801321BC[((StgRec *)h)->f08])((StgRec *)h);
    orient = (MATRIX *)((u8 *)h + 0x8C); /* PS1-layout */
    RotMatrixYXZ((SVECTOR *)((u8 *)h + 0x54), orient); /* PS1-layout */
    scale_xyz[0] = 0x200;
    scale_xyz[1] = 0x200;
    scale_xyz[2] = 0x200;
    ScaleMatrix(orient, (VECTOR *)scale_xyz);
    *(StgPos *)((u8 *)h + 0xAC) /* PS1-layout */ = ((StgMove *)h)->pos;
    if (((StgRec *)h)->f00 & 1) {
        func_80051B68((u8 *)h, 1, -1, 0x01000008);
    }
    if (((StgRec *)h)->f00 & 2) {
        func_8002C8CC((u8 *)h, 0x104, 0x200, 1);
    }
}

extern u8 D_80132264[];
extern u8 D_80132270[];
void Stg_route_actor_step(StgRec *);
/* Set-up of a stage object. It copies the position to +0xAC, clears f54, f56, f58, the words +0x44, +0x48, +0x64 and +0x74 and f70, sets
 * f4C to 2, calls func_8002F9C4, sets the byte +0xEC to 1 and the halfword +0xEA to 0x140, builds the rotation matrix at +0x8C scaled by
 * 0x200 on every axis, sets f6E to 0x400, +0x78 and f10 to the addresses of D_80132264 and D_80132270, f08 to 1, f09 to 0, fB4 to
 * 0x808080, the byte +0xEE to 0xF and the bytes +0xEF..+0xF2 to 0, then calls Stg_route_actor_step.
 * Slot 0 of the route actor's four-entry f08 table D_801321BC; its f09 mode table runs Stg_route_aim_point and the other route modes. */
void Stg_route_actor_init(StgRec *obj) {
    s32 scale_words[3];

    *(StgPos *)((u8 *)obj + 0xAC) = obj->pos; /* PS1-layout */
    obj->f54 = 0;
    obj->f56 = 0;
    obj->f58 = 0;
    STG_SET_HALF_PAIR(obj->f44, obj->f46, 0, 0);
    STG_SET_HALF_PAIR(obj->f48, obj->f4A, 0, 0);
    STG_SET_HALF_PAIR(obj->f64, obj->f66, 0, 0);
    STG_SET_BYTE_QUAD(obj->f70, obj->f71, obj->f72, obj->f73, 0, 0, 0, 0);
    STG_SET_BYTE_QUAD(obj->f74, obj->f75, obj->f76, obj->f77, 0, 0, 0, 0);
    obj->f4C = 2;
    func_8002F9C4((u8 *)obj, NULL);
    *(u8 *)((u8 *)obj + 0xEC) = 1; /* PS1-layout */
    *(s16 *)((u8 *)obj + 0xEA) = 0x140; /* PS1-layout */
    /* PS1-layout: record views use the explicit byte offsets below. */
    RotMatrixYXZ((SVECTOR *)((u8 *)obj + 0x54), (MATRIX *)((u8 *)obj + 0x8C)); /* PS1-layout */
    scale_words[0] = 0x200;
    scale_words[1] = 0x200;
    scale_words[2] = 0x200;
    ScaleMatrix((MATRIX *)((u8 *)obj + 0x8C), (VECTOR *)scale_words); /* PS1-layout */
    obj->f6E = 0x400;
    obj->f78 = (s32)PS1_A(D_80132264);
    obj->f10 = (s32)PS1_A(D_80132270);
    obj->f08 = 1;
    obj->f09 = 0;
    obj->fB4 = 0x808080;
    *(u8 *)((u8 *)obj + 0xEE) = 0xF; /* PS1-layout */
    *(u8 *)((u8 *)obj + 0xEF) = 0; /* PS1-layout */
    *(u8 *)((u8 *)obj + 0xF0) = 0; /* PS1-layout */
    *(u8 *)((u8 *)obj + 0xF1) = 0; /* PS1-layout */
    *(u8 *)((u8 *)obj + 0xF2) = 0; /* PS1-layout */
    Stg_route_actor_step(obj);
}

extern u32 D_801321CC[];
extern u8 D_80132260[];
void func_80123FB8(StgRec *arg0);

/* Does nothing unless f0C is 0. Then it calls func_80123FB8 and the handler D_801321CC[f09]. If the byte fF0 is 0, the player's life is below
 * half of its fB0 and the mask 0x08000000 of D_80098A58 is clear, it plays func_80053A08(0, 0x15) and sets fF0 to 1. The player's f71
 * drives the byte +0xF1 of the record: a nonzero value is cleared when f71 is not negative; when f71 is negative, the value is 0 and the mask is
 * clear, func_80053A08(0, D_80132260[+0xF2]) plays, +0xF1 becomes 1 and +0xF2 counts up to 2. When the player's f184 holds this record's
 * address it is cleared and, if the mask is clear, the player's fBD gets the mask 0x40, func_80042238 is called on the player,
 * func_80053A08(0, 0x13) plays and the record goes to f08 3, f09 0.
 * Slot 1 of the route actor's f08 table D_801321BC: runs the f09 route mode and requests its messages from the player's state. */
void Stg_route_actor_step(StgRec *obj) {
    StgSubCC *sub = (StgSubCC *)((u8 *)obj + 0xCC); /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    if (obj->f0C != 0) {
        return;
    }
    func_80123FB8(obj);
    PS1_FN(StgFn, D_801321CC[obj->f09])(obj);
    if (*(u8 *)&obj->fF0 == 0 && *(s16 *)((u8 *)pl + 0x6E) < pl->fB0 / 2 && !(D_80098A58 & 0x08000000)) { /* PS1-layout: the halfword at +0x6E */
        func_80053A08(0, 0x15);
        *(u8 *)&obj->fF0 = 1;
    }
    if (sub->f25 != 0) {
        /* NEEDED (formlint): reread `pl->f71` x2 cached in a new local of the field's own type: 12 differing
         * lines, size 456 -> 444 B. */
        if (pl->f71 >= 0) {
            sub->f25 = 0;
        }
    }
    if (pl->f71 < 0) {
        if (sub->f25 == 0 && !(D_80098A58 & 0x08000000)) {
            func_80053A08(0, D_80132260[sub->f26]);
            sub->f25 = 1;
            if (sub->f26 != 2) {
                sub->f26 = sub->f26 + 1;
            }
        }
    }
    if (pl->f184 == PS1_A(obj)) {
        pl->f184 = 0;
        if (!(D_80098A58 & 0x08000000)) {
            pl->fBD = pl->fBD | 0x40;
            func_80042238((u8 *)pl);
            func_80053A08(0, 0x13);
            obj->f08 = 3;
            obj->f09 = 0;
        }
    }
}

/* Hands the record `rec` back to the 32-slot actor pool at D_8009CF88 (0x10C bytes a slot): one call of func_800318D8, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_8012354C(StgRec *rec) {
    func_800318D8((u8 *)rec);
}

extern s16 D_80098A72;

/* With the mask 0x08000000 of D_80098A58 clear. f09 0 calls func_80017C30(0xA) and moves to f09 1 (returns). f09 1 stores constants in
 * D_800C3560..D_800C3571 and D_800C1B89/8A and moves to f09 2 (returns). Otherwise, when D_800C356C is 2 and D_80098A72 is 0, it adds 1
 * to D_800C356C and calls func_80042314 on the player's record. */
void func_8012356C(StgRec *obj) {
    if (!(D_80098A58 & 0x08000000)) {
        if (obj->f09 == 0) {
            func_80017C30(0xA);
            obj->f09 = obj->f09 + 1;
            return;
        }
        if (obj->f09 == 1) {
            D_800C356C = 1;
            D_800C356E = 3;
            D_800C356F = 1;
            D_800C356D[0] = 0;
            D_800C3560 = -0xCA0;
            D_800C3562 = -1;
            D_800C3564 = 0x600;
            D_800C356A = 0xC00;
            D_800C3571 = 0xFF;
            D_800C3570 = 2;
            D_800C1B89[0] = 3;
            D_800C1B8A[0] = 1;
            obj->f09 = obj->f09 + 1;
            return;
        }
        if ((D_800C356C == 2) && (D_80098A72 == 0)) {
            D_800C356C += 1;
            func_80042314(D_800B51B0);
        }
    }
}

s32 func_80031198(SVECTOR *a, SVECTOR *b);
extern u8 D_801321F0[];
/* Sets f56 to the func_80031198 angle (mask 0xFFF) from the position to the entry of D_801321F0 at the byte +0xEC (8 bytes an entry),
 * f09 to 1, and the words +0xDC and +0xE0 to the func_800302E4 result for the previous entry and that entry.
 * Slot 0 of the route actor's mode table D_801321CC (indexed by f09; slot 2 Stg_route_turn_advance). */
void Stg_route_aim_point(StgRec *obj) {
    s32 waypoint_offset;
    s32 segment_distance;

    obj->f56 = func_80031198((SVECTOR *)((u8 *)obj + 0x14) /* PS1-layout */, (SVECTOR *)(D_801321F0 + *((u8 *)obj + 0xEC) * 8) /* PS1-layout */) & 0xFFF;
    *((u8 *)obj + 0x9) /* PS1-layout */ = 1;
    /* PS1-layout: record views use the explicit byte offsets below. */
    waypoint_offset = *((u8 *)obj + 0xEC) * 8;
    segment_distance = func_800302E4(D_801321F0 + waypoint_offset - 8, D_801321F0 + waypoint_offset);
    *(s32 *)((u8 *)obj + 0xDC) /* PS1-layout */ = segment_distance;
    *(s32 *)((u8 *)obj + 0xE0) /* PS1-layout */ = segment_distance;
}

void func_80123F4C(StgMove *arg0);
/* Steps f44 up by f4C until it equals the halfword +0xEA, calls func_8002FEA4 with f44, func_80123F4C, then moves the word +0xDC to +0xE0 and
 * sets +0xDC to func_800302E4 from the position to the D_801321F0 entry at the byte +0xEC. When the new value is greater than the old,
 * +0xEC goes up by 1. At 0xD the record goes to f09 3 with f4C 0x200 and sound 0x180 (func_8001A050), returns. Otherwise f09 is 2,
 * +0xE4 is the func_80031198 angle to the next entry (mask 0xFFF), +0xE6 is |f56 - +0xE4| masked by 0xFFF (reduced to 0x1000 minus
 * that when it is 0x800 or more) and +0xE8 is half of it.
 * Slot 1 of the route actor's mode table D_801321CC (indexed by f09; slot 2 Stg_route_turn_advance). */
void Stg_route_walk_to_point(StgRec *obj) {
    s32 target_heading;
    /* NEEDED (formlint): local `speed`: s16 -> s32: 12 differing lines. */
    s16 speed;
    s16 turn_magnitude;
    s32 distance;
    s32 heading_delta;
    u8 *pos_bytes;
    /* NEEDED (formlint): local `next_waypoint`: u8 -> u32: 7 differing lines, size 352 -> 348 B. */
    /* NEEDED (formlint): local `next_waypoint`: u8 -> s32: 7 differing lines, size 352 -> 348 B. */
    u8 next_waypoint;

    speed = obj->f44;
    if (speed != *(s16 *)((u8 *)obj + 0xEA) /* PS1-layout */) {
        obj->f44 = (s16) (speed + (u16) obj->f4C);
    }
    func_8002FEA4((u8 *)obj, (s32) obj->f44, 0, 0);
    func_80123F4C((StgMove *) obj);
    pos_bytes = (u8 *)obj + 0x14 /* PS1-layout */;
    *(s32 *)((u8 *)obj + 0xE0) /* PS1-layout */ = *(s32 *)((u8 *)obj + 0xDC) /* PS1-layout */;
    distance = func_800302E4(pos_bytes, D_801321F0 + *((u8 *)obj + 0xEC) * 8 /* PS1-layout */);
    *(s32 *)((u8 *)obj + 0xDC) /* PS1-layout */ = distance;
    if (*(s32 *)((u8 *)obj + 0xE0) /* PS1-layout */ < distance) {
        next_waypoint = *((u8 *)obj + 0xEC) /* PS1-layout */ + 1;
        *((u8 *)obj + 0xEC) /* PS1-layout */ = next_waypoint;
        if (next_waypoint == 0xD) {
            *((u8 *)obj + 0x9) /* PS1-layout */ = 3;
            obj->f4C = 0x200;
            func_8001A050(0x180, (StgPos *) pos_bytes);
            return;
        }
        *((u8 *)obj + 0x9) /* PS1-layout */ = 2;
        target_heading = func_80031198((SVECTOR *) pos_bytes, (SVECTOR *) (D_801321F0 + *((u8 *)obj + 0xEC) * 8 /* PS1-layout */)) & 0xFFF;
        *(s16 *)((u8 *)obj + 0xE4) /* PS1-layout */ = target_heading;
        heading_delta = obj->f56 - target_heading;
        turn_magnitude = (s16) ((heading_delta < 0 ? -heading_delta : heading_delta) & 0xFFF);
        *(s16 *)((u8 *)obj + 0xE6) /* PS1-layout */ = turn_magnitude;
        if (turn_magnitude >= 0x800) {
            *(s16 *)((u8 *)obj + 0xE6) /* PS1-layout */ = (s16) (0x1000 - turn_magnitude);
        }
        /* NEEDED (formlint): cast `(s16)` removed (expression): 8 differing lines, size 352 -> 336 B. */
        *(s16 *)((u8 *)obj + 0xE8) /* PS1-layout */ = (s16) ((s16) (u16) *(s16 *)((u8 *)obj + 0xE6) /* PS1-layout */ / 2);
    }
}

#ifdef NON_MATCHING
/* The route block at 0xCC of the walker record (PS1-layout; offsets from 0xCC). */
typedef struct {
    u8 pad0[0x18];
    s16 heading; /* 0x18 (StgRec +0xE4) */
    s16 f1A;     /* 0x1A */
    s16 f1C;     /* 0x1C */
    u8 pad1E[0x2];
    u8 point;    /* 0x20, index into D_801321F0 (8 B each) */
} St05Route;
PS1_LAYOUT(St05Route, 0x22);

void Stg_route_point_event(StgRec *obj);

/* Turns f56 by 0x14 per call toward the route heading (the shorter way round: a gap of 0x800 or more flips the direction); once it
 * passes or reaches the heading it snaps to it, sets f09 = 3 and calls Stg_route_point_event. Then f44 -= f4C or += f4C (by f1A vs f1C),
 * func_8002FEA4, func_80123F4C and the new heading from func_80031198 against route point D_801321F0[point]. */
void Stg_route_turn_advance(StgRec *rec) {
    St05Route *route = (St05Route *)((u8 *)rec + 0xCC); /* PS1-layout */
    s32 diff = rec->f56 - route->heading;

    if ((diff < 0 ? -diff : diff) >= 0x800) {
        if (route->heading < rec->f56) {
            rec->f56 = (rec->f56 + 0x14) & 0xFFF;
            diff = rec->f56 - route->heading;
            if ((diff < 0 ? -diff : diff) < 0x800 && !(rec->f56 < route->heading)) {
                goto snap;
            }
        } else {
            rec->f56 = (rec->f56 - 0x14) & 0xFFF;
            diff = rec->f56 - route->heading;
            if ((diff < 0 ? -diff : diff) < 0x800 && !(route->heading < rec->f56)) {
                goto snap;
            }
        }
    } else if (route->heading < rec->f56) {
        rec->f56 = (rec->f56 - 0x14) & 0xFFF;
        if (!(route->heading < rec->f56)) {
            goto snap;
        }
    } else {
        rec->f56 = (rec->f56 + 0x14) & 0xFFF;
        if (!(rec->f56 < route->heading)) {
snap:
            rec->f56 = route->heading;
            rec->f09 = 3;
            Stg_route_point_event(rec);
        }
    }
    if (route->f1C < route->f1A) {
        rec->f44 = rec->f44 - rec->f4C;
    } else {
        rec->f44 = rec->f44 + rec->f4C;
    }
    func_8002FEA4((u8 *)rec, rec->f44, 0, 0);
    func_80123F4C((StgMove *)rec);
    route->heading = func_80031198((SVECTOR *)((u8 *)rec + 0x14) /* PS1-layout */, (SVECTOR *)(D_801321F0 + route->point * 8)) & 0xFFF;
}
#else
INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text_8011A194", Stg_route_turn_advance);
#endif

void func_8001D648(u32);
extern u8 D_801321E8[];

/* Runs on the byte +0xEC (the table index) of the record; the byte +0xEE holds contact masks. Case 2 by state: 0 plays func_80053A08(0, 0x17)
 * and clears f44, 1 waits for the mask 1 of +0xEE to clear and calls func_8001D648(0x140006), 2 plays func_80053A08(0, 0x16), 3 sets f09 0,
 * plays sound 0x17C, clears f44, calls Stg_route_aim_point and sets state 0 (states 0, 1 and 3 only with the mask 0x08000000
 * of D_80098A58 clear; states 0 to 2 move the state up by 1).
 * Cases 5, 7 and 10 test the mask 2, 4 and 8 of +0xEE: when it is clear the state goes up by 1, else sound 0x17D plays once (guard +0xEF)
 * and f44 is cleared; with a nonzero state it sets f09 0, plays sound 0x17C if f44 is 0, clears +0xEF, calls Stg_route_aim_point, sets state 0
 * (case 10 then calls func_8001D648(0x140009)). Case 12: state 0 sets the words +0xDC and +0xE0 from func_800302E4 on D_801321E8
 * entries and clears f44, state 1 sets f09 4 with sound 0x17B, then +0xED counts down and at 0 f09 is 1, f4C 0xF, sound 0x17E, state 0.
 * Case 13 steps the record with func_8002FEA4 while f44 is above 0 (f44 drops by f4C), else it sets f03 1, clears f44, f08, f09 and the
 * state and sets D_800C1B89[0] 0xC and D_800C1B8A[0] 0. Other values set f09 0 and call Stg_route_aim_point.
 * Slot 3 of the route actor's mode table D_801321CC (indexed by f09; slot 2 Stg_route_turn_advance). */
void Stg_route_point_event(StgRec *obj) {
    u8 *sub = (u8 *)obj + 0xCC; /* PS1-layout */
    /* NEEDED (formlint): local `st`: u8 -> u32: 35 differing lines, size 1036 -> 1032 B. */
    /* NEEDED (formlint): local `st`: u8 -> s32: 35 differing lines, size 1036 -> 1032 B. */
    u8 st; /* byte state like the original's; an s32 changes 35 lines (1036 -> 1032 bytes) */

    switch (*((u8 *)obj + 0xEC) /* PS1-layout */) {
    case 2:
        st = obj->state;
        if (st == 0) {
            if (!(D_80098A58 & 0x08000000)) {
                func_80053A08(0, 0x17);
                obj->f44 = 0;
                obj->state = obj->state + 1;
            }
        } else if (st == 1) {
            if (!(sub[0x22] & 1) && !(D_80098A58 & 0x08000000)) { /* PS1-layout */
                obj->state = st + 1;
                func_8001D648(0x140006);
            }
        } else if (st == 2) {
            func_80053A08(0, 0x16);
            obj->state = obj->state + 1;
        } else if (st == 3) {
            if (!(D_80098A58 & 0x08000000)) {
                obj->f09 = 0;
                func_8001A050(0x17C, &obj->pos);
                obj->f44 = 0;
                Stg_route_aim_point(obj);
                obj->state = 0;
            }
        }
        break;
    case 5: /* cases 5 and 7 keep separate bodies, as in the twin st08 Stg_route_point_event */
        if (!(sub[0x22] & 2)) { /* PS1-layout */
            obj->state = obj->state + 1;
        } else {
            if (sub[0x23] == 0) { /* PS1-layout */
                func_8001A050(0x17D, &obj->pos);
                sub[0x23] = 1; /* PS1-layout */
            }
            obj->f44 = 0;
        }
        if (obj->state != 0) {
            obj->f09 = 0;
            if (obj->f44 == 0) {
                func_8001A050(0x17C, &obj->pos);
            }
            sub[0x23] = 0; /* PS1-layout */
            Stg_route_aim_point(obj);
            obj->state = 0;
        }
        break;
    case 7:
        if (!(sub[0x22] & 4)) { /* PS1-layout */
            obj->state = obj->state + 1;
        } else {
            if (sub[0x23] == 0) { /* PS1-layout */
                func_8001A050(0x17D, &obj->pos);
                sub[0x23] = 1; /* PS1-layout */
            }
            obj->f44 = 0;
        }
        if (obj->state != 0) {
            obj->f09 = 0;
            if (obj->f44 == 0) {
                func_8001A050(0x17C, &obj->pos);
            }
            sub[0x23] = 0; /* PS1-layout */
            Stg_route_aim_point(obj);
            obj->state = 0;
        }
        break;
    case 10:
        if (!(sub[0x22] & 8)) { /* PS1-layout */
            obj->state = obj->state + 1;
        } else {
            if (sub[0x23] == 0) { /* PS1-layout */
                func_8001A050(0x17D, &obj->pos);
                sub[0x23] = 1; /* PS1-layout */
            }
            obj->f44 = 0;
        }
        if (obj->state != 0) {
            obj->f09 = 0;
            if (obj->f44 == 0) {
                func_8001A050(0x17C, &obj->pos);
            }
            sub[0x23] = 0; /* PS1-layout */
            Stg_route_aim_point(obj);
            obj->state = 0;
            func_8001D648(0x140009);
        }
        break;
    case 12:
        if (obj->state == 0) {
            if (sub[0x23] == 0) { /* PS1-layout */
                func_8001A050(0x17D, &obj->pos);
                sub[0x23] = 1; /* PS1-layout */
            }
            if (!(D_80098A58 & 0x08000000)) {
                s32 dist;
                obj->state = obj->state + 1;
                func_80053A08(0, 0x18);
                dist = func_800302E4(D_801321E8 + sub[0x20] /* PS1-layout */ * 8, D_801321E8 + 0x10 + sub[0x20] * 8); /* PS1-layout */
                *(s32 *)(sub + 0x10) = dist; /* PS1-layout */
                *(s32 *)(sub + 0x14) = dist; /* PS1-layout */
                obj->f44 = 0;
            }
        } else if (obj->state == 1) {
            if (!(D_80098A58 & 0x08000000)) {
                obj->f09 = 4;
                func_8001A050(0x17B, &obj->pos);
                obj->state = obj->state + 1;
            }
        } else {
            if (*(s8 *)(sub + 0x21) != 0) { /* PS1-layout */
                *(s8 *)(sub + 0x21) = *(s8 *)(sub + 0x21) - 1; /* PS1-layout */
            } else {
                obj->f09 = 1;
                obj->f4C = 0xF;
                func_8001A050(0x17E, &obj->pos);
                obj->state = 0;
            }
        }
        break;
    case 13:
        if (obj->f44 > 0) {
            func_8002FEA4((u8 *)obj, obj->f44, 0, 0);
            obj->f44 = (u16)obj->f44 - (u16)obj->f4C;
        } else {
            obj->f03 = 1;
            obj->f44 = 0;
            obj->f08 = 0;
            obj->f09 = 0;
            obj->state = 0;
            D_800C1B89[0] = 0xC;
            D_800C1B8A[0] = 0;
        }
        break;
    default:
        obj->f09 = 0;
        Stg_route_aim_point(obj);
        break;
    }
}

extern u8 D_801321F8[];
/* Raises f44 by f4C up to 0x140, lowers f56 by 10 down to 0x800, moves the position with func_8002FFC4 (angle f56 + 0x800, distance
 * f44) and calls func_80123F4C. It stores in +0xDC the func_800302E4 distance from the position to the D_801321F8 entry at the byte +0xEC
 * (8 bytes an entry). Below 0x25D it stores the distance to the entry before it in +0xDC and +0xE0, sets f09 3, the byte +0xED to 0x3C,
 * the halfword +0xEA to 0x400 and f44 to 0.
 * Slot 4 of the route actor's mode table D_801321CC (indexed by f09; slot 2 Stg_route_turn_advance). */
void Stg_route_curve_to_point(StgRec *r) {
    u8 *sub;
    s32 v;

    sub = (u8 *)r + 0xCC /* PS1-layout */;
    if (r->f44 != 0x140) {
        r->f44 = r->f44 + (u16)r->f4C;
    }
    if (r->f56 != 0x800) {
        r->f56 = r->f56 - 10;
        if (r->f56 < 0x800) {
            r->f56 = 0x800;
        }
    }
    func_8002FFC4((s16 *)&r->pos, (s32 *)((u8 *)r + 0x1C) /* PS1-layout: three fixed-point words */, r->f56 + 0x800, r->f44, 0, 0);
    func_80123F4C((StgMove *)r);
    v = func_800302E4((u8 *)&r->pos, D_801321F8 + sub[0x20] * 8);
    *(s32 *)(sub + 0x10) /* PS1-layout */ = v;
    if (v < 0x25D) {
        v = func_800302E4((u8 *)&r->pos, D_801321F8 + sub[0x20] * 8 - 8);
        *(s32 *)(sub + 0x10) /* PS1-layout */ = v;
        *(s32 *)(sub + 0x14) /* PS1-layout */ = v;
        r->f09 = 3;
        sub[0x21] = 0x3C;
        *(s16 *)(sub + 0x1E) /* PS1-layout */ = 0x400;
        r->f44 = 0;
    }
}

void func_8001DA8C(u32 n);
/* If func_80049C24 reports a hit on the record, it calls func_80037BB4 with the record, func_80037738 with the hit and 0x8000,
 * func_8001DA8C(0x30), func_8001DA8C(0x31C) and plays sound 0x17F at the position. */
void func_80123F4C(StgMove *obj) {
    s32 hit;

    s32 func_8001A050(s32 id, StgPos *pos);

    hit = func_80049C24((u8 *)obj);
    if (hit != 0) {
        func_80037BB4(PS1_A(obj)); /* the original passes the record where the definition takes a hit word (its result is dropped) */
        func_80037738(hit, 0x8000);
        func_8001DA8C(0x30U);
        func_8001DA8C(0x31CU);
        func_8001A050(0x17F, &obj->pos);
    }
}

/* For each of the four addresses at +0xCC, +0xD0, +0xD4 and +0xD8, whose target's byte 2 is not 0x33, it clears the mask 1, 2, 4 and 8
 * of the byte +0xEE. */
void func_80123FB8(StgRec *obj) {
    if (PS1_P(u8, *(u32 *)((u8 *)obj + 0xCC))[2] != 0x33) { /* PS1-layout */
        *((u8 *)obj + 0xEE) &= 0xFE; /* PS1-layout */
    }
    if (PS1_P(u8, *(u32 *)((u8 *)obj + 0xD0))[2] != 0x33) { /* PS1-layout */
        *((u8 *)obj + 0xEE) &= 0xFD; /* PS1-layout */
    }
    if (PS1_P(u8, *(u32 *)((u8 *)obj + 0xD4))[2] != 0x33) { /* PS1-layout */
        *((u8 *)obj + 0xEE) &= 0xFB; /* PS1-layout */
    }
    if (PS1_P(u8, *(u32 *)((u8 *)obj + 0xD8))[2] != 0x33) { /* PS1-layout */
        *((u8 *)obj + 0xEE) &= 0xF7; /* PS1-layout */
    }
}

extern u32 D_801321E0[];

/* Per-frame step of a stage effect: saves the previous position, rotation and fixed-point position, runs the handler D_801321E0[f08],
 * rebuilds the matrix at +0x8C from the angles at +0x54 scaled to 0x200 on every axis and copies the position to +0xAC. Mask 1 of f00
 * calls func_80051B68 (1, -1, 0x20000008), mask 2 calls func_8002C8CC (0x104, 0x200, 1).
 * Kind 1 of the two-entry kind table D_801321B4 (by f3): the per-frame wrapper of the standing actor whose state table holds Stg_facing_check. */
void Stg_facing_actor_run(StgFx *obj) {
    s32 scale_words[3];
    StgMove *m = (StgMove *)obj;

    m->pos2 = m->pos;
    m->fix2 = m->fix;
    m->rot2 = m->rot;
    PS1_FN(StgFn, D_801321E0[((StgRec *)obj)->f08])((StgRec *)obj);
    RotMatrixYXZ((SVECTOR *)((u8 *)obj + 0x54) /* PS1-layout */, (MATRIX *)((u8 *)obj + 0x8C)); /* PS1-layout */
    scale_words[0] = 0x200;
    scale_words[1] = 0x200;
    scale_words[2] = 0x200;
    ScaleMatrix((MATRIX *)((u8 *)obj + 0x8C), (VECTOR *)scale_words); /* PS1-layout */
    *(StgPos *)((u8 *)obj + 0xAC) = m->pos; /* PS1-layout */
    if (((StgRec *)obj)->f00 & 1) {
        func_80051B68((u8 *)obj, 1, -1, 0x20000008);
    }
    if (((StgRec *)obj)->f00 & 2) {
        func_8002C8CC((u8 *)obj, 0x104, 0x200, 1);
    }
}

/* Set-up of a stage object. It copies the position to +0xAC, clears f54, f58, the words +0x44, +0x48, +0x64 and +0x74 and f70, sets the
 * mask 6 in f00, calls func_8002F9C4, sets +0x78 and f10 to the addresses of D_80132264 and D_80132270, f08 to 3 when f0D is not 0
 * else 1, the state to 0 and fB4 to 0x808080. */
void func_801241A8(StgRec *obj) {
    /* the four clears at +0x44, +0x48, +0x64, +0x74 are word stores over the halfword/byte fields; narrower stores covering the same bytes grow the function 184 -> 200 bytes */
    *(StgPos *)((u8 *)obj + 0xAC) = obj->pos; /* PS1-layout */
    obj->f54 = 0;
    obj->f58 = 0;
    STG_SET_HALF_PAIR(obj->f44, obj->f46, 0, 0);
    STG_SET_HALF_PAIR(obj->f48, obj->f4A, 0, 0);
    STG_SET_HALF_PAIR(obj->f64, obj->f66, 0, 0);
    STG_SET_BYTE_QUAD(obj->f70, obj->f71, obj->f72, obj->f73, 0, 0, 0, 0);
    STG_SET_BYTE_QUAD(obj->f74, obj->f75, obj->f76, obj->f77, 0, 0, 0, 0);
    obj->f00 |= 6;
    func_8002F9C4((u8 *)obj, NULL);
    obj->f78 = (s32)PS1_A(D_80132264);
    obj->f10 = (s32)PS1_A(D_80132270);
    if (obj->f0D != 0) {
        obj->f08 = 3;
    } else {
        obj->f08 = 1;
    }
    obj->state = 0;
    obj->fB4 = 0x808080;
}

extern s8 D_800C1B91;
/* Stg_facing_check: handler of a stage record (obj) that is the player's current selection (D_800B5334 holds its address), reached through the overlay's handler
 * table. In stage 0x1B (Game_stage[0]): while the state byte is 0 and obj is the selection, the selection is cleared and, if the player's heading D_800B5206 is
 * within 0x180 of obj's heading f56 (the difference plus 0x180 below 0x300, modulo 0x1000) and D_80098A58 does not have bit 27 set, func_80063BC8 is called for
 * the player record (0, 0, 0xD2) and the state becomes 1. When the state is nonzero (whether or not obj is still the selection) and bit 27 of D_80098A58 is clear, the low byte of D_80098A58: 0 sets D_800C1B91 = 1 and state 0;
 * 1 just sets state 0 (no other value changes anything). In every other stage: if obj is the selection, the selection is cleared and the same heading test sets D_800C1B91 = 1. What
 * D_800B5334, D_80098A58 bit 27 and D_800C1B91 stand for is not known. */
void Stg_facing_check(StgRec *obj) {
    /* codegen: the heading is read through a plain halfword view (not the struct member), so it is loaded after the store to D_800B5334 as in the original */
    s32 flags_lo;

    if (*(s8 *)&Game_stage == STAGE_CARDON_FOREST_FLUTTER) {
        if (obj->state == 0) {
            if (D_800B5334 == PS1_A(obj)) {
                D_800B5334 = 0;
                if (((((((u16)D_800B5206[0] & 0xFFF) - (*(u16 *)((u8 *)obj + 0x56) & 0xFFF)) + 0x180) & 0xFFF) < 0x300) && !(D_80098A58 & 0x08000000)) { /* PS1-layout */
                    func_80063BC8((s32)PS1_A(D_800B51B0), 0, 0, 0xD2);
                    obj->state = 1;
                }
            }
        } else {
            if (!(D_80098A58 & 0x08000000)) {
                /* the mask is needed: without `& 0xFF` the function differs (1 differing line) */
                flags_lo = D_80098A58 & 0xFF;
                if (flags_lo == 0) {
                    D_800C1B91 = 1;
                    obj->state = 0;
                    return;
                }
                if (flags_lo == 1) {
                    obj->state = 0;
                    return;
                }
            }
        }
    } else if (D_800B5334 == PS1_A(obj)) {
        D_800B5334 = 0;
        if ((((((u16)D_800B5206[0] & 0xFFF) - (*(u16 *)((u8 *)obj + 0x56) & 0xFFF)) + 0x180) & 0xFFF) < 0x300) { /* PS1-layout */
            D_800C1B91 = 1;
        }
    }
}

/* By state. 0 adds 1 to the state, clears the words +0x44 and +0x48 and continues as state 1. 1 waits for the player's f184 to hold this
 * record's address, then calls func_80063BC8 with the position, 0, 0 and f0C and adds 1 to the state. 2 sets the state back to 1 when
 * D_800987B0[0] is 0. */
void func_801243B8(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    u8 state_byte = obj->state;
    s32 state = state_byte & 0xFF;

    switch (state) {
    case 0:
        obj->state = (u8)(state_byte + 1);
        *(u32 *)((u8 *)obj + 0x44) = 0; /* PS1-layout */
        *(u32 *)((u8 *)obj + 0x48) = 0; /* PS1-layout */
        /* fallthrough */
    case 1:
        if (pl->f184 == PS1_A(obj)) {
            func_80063BC8((s32)PS1_A(&obj->pos), 0, 0, obj->f0C);
            obj->state = obj->state + 1;
        }
        return;
    case 2:
        if (D_800987B0[0] == 0) {
            obj->state = 1;
        }
        break;
    }
}

/* Hands the record `rec` back to the 32-slot actor pool at D_8009CF88 (0x10C bytes a slot): one call of func_800318D8, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_80124474(StgRec *rec) {
    func_800318D8((u8 *)rec);
}

/* Returns whether func_8003648C(record + 0xCC, record) is nonzero. */
s32 func_80124494(u8 *record_bytes) {
    /* PS1-layout: a sub-record at +0xCC of an unidentified record */
    return func_8003648C(record_bytes + 0xCC, record_bytes) != 0;
}

/* Returns whether func_8003648C(record + 0xCC, record) is zero. */
s32 func_801244B8(u8 *record_bytes) {
    /* PS1-layout: a sub-record at +0xCC of an unidentified record */
    return func_8003648C(record_bytes + 0xCC, record_bytes) == 0;
}

/* Set-up of a stage object. It sets the mask 6 in f00, calls func_8002F9C4, sets +0x78 to the address of D_8013227C, f74 to 1 and f0C, f44
 * to 0, f56 and fDC to rand() & 0xFFF, fB4 to 0x808080, fE4 to 0x02000000, fE8 and fEC to 0 and calls func_80036478 on the sub-record at +0xCC
 * (1, -0x60). func_80048E6C gives a height h that is stored in fDE; if pos.y is greater than h - 0x82 (signed), pos.y is set to h - 0x82 and fE0 to 0x82,
 * else fE0 is pos.y - h. The halfword +0xE2 is set to -0x82 and f08 goes up by 1. */
/* Initializes animation and motion, clamps the height against ground minus 0x82 and seeds the sub-record.
 * The object kind and motion table are unidentified, so their offset names stay. */
void func_801244DC(StgRec *rec) {
    s32 ground_height;
    StgSubCC *sub;

    rec->f00 |= 6;
    func_8002F9C4((u8 *)rec, 0);
    rec->f78 = PS1_A(D_8013227C);
    rec->f74 = 1;
    rec->f0C = 0;
    rec->f44 = 0;
    rec->f56 = rand() & 0xFFF;
    sub = (StgSubCC *)((u8 *)rec + 0xCC); /* PS1-layout; small Q5 (2026-11-11): one pass plus the f16 store. */
    rec->fB4 = 0x808080;
    rec->fE4 = 0x02000000;
    func_80036478((u8 *)sub, 1, -0x60);
    rec->fEC = 0;
    rec->fE8 = 0;
    rec->fDC = rand() & 0xFFF;
    ground_height = func_80048E6C((u8 *)rec);
    rec->fDE = ground_height;
    if ((s16)ground_height - 0x82 < rec->pos.y) { /* NEEDED: signed return halfword (sll/sra 16); removing (s16): 13 lines, 256 -> 244 B. */
        rec->pos.y = ground_height - 0x82;
        rec->fE0 = 0x82;
    } else {
        rec->fE0 = rec->pos.y - ground_height;
    }
    sub->f16 = -0x82;
    rec->f08++;
}

s32 func_80124494(u8 *arg0);
/*
 * A stage object's per-frame step (st0e; the same code as the copies in the other stages): the phase fDC advances by 0x22 and, with the sine of it, sets f20 (the y
 * word, from fDE + fE0); f44 counts down by 5 to 0; func_8002FFC4 moves the object and, while func_8004B414 reports no hit, the height func_80048E6C returns pulls
 * the sub-record's halfword +0x12 toward it by at most 0xA per frame, and func_80030150 rounds the position.
 * The same function as st0e's func_80106F9C (identical asm: tools/families.py). */
void func_801245DC(StgRec *r) {
    StgSubCC *sub = (StgSubCC *)((u8 *)r + 0xCC); /* PS1-layout: the sub-record starts at +0xCC */
    u16 h; /* u16 needed: s32 / u32 differ by 6 lines */
    s16 d; /* s16 needed: s32 differs by 12 lines, 432 -> 420 B */

    if (func_80124494((u8 *)r) != 0) {
        r->f09 = 1;
        r->f46 = 0;
        r->f66 = r->f56;
    }
    r->fDC += 0x22;
    r->f20 = ((u32)(r->fDE + r->fE0) << 16) + (u32)(rsin(r->fDC) * 0x190);
    r->f56 = (r->f56 + 0x14) & 0xFFF;
    r->f44 -= 5;
    if (r->f44 < 0) {
        r->f44 = 0;
    }
    func_8002FFC4((s16 *)&((StgMove *)r)->pos, (s32 *)&((StgMove *)r)->fix, r->f66, r->f44, 0, 0);
    if (func_8004B414((u8 *)r) == 0) {
        h = func_80048E6C((u8 *)r);
        d = h - r->fDE;
        if (d >= 0 ? d >= 0xB : -d >= 0xB) {
            if ((s32)((u32)(s32)d << 16) >= 0) {
                sub->f12 += 0xA;
            } else {
                sub->f12 -= 0xA;
            }
        } else {
            sub->f12 = h;
        }
        r->f20 = ((u32)(sub->f12 + sub->f14) << 16) + (u32)(rsin(sub->f10) * 0x190);
        func_80030150(((StgMotionArr *)r)->fix.values, ((StgMotionArr *)r)->pos.values);
    }
}

s32 func_8004AE88(u16 *angle, s32 flags);
/* Steps the record's vertical offset and movement while turning f56.
 * f66 turns toward the player; func_8004B414 supplies collision flags.
 * Without a collision, the saved height approaches the floor probe; otherwise
 * func_8004AE88 updates f66. The object identity is unknown. */
/* The same function in st03 (func_801125F8), st0e (func_8010714C), st14 (func_801115E0), st1a (func_80120950) is in other files (refused as a frame sibling 2026-11-07). */
/* FAKEMATCH(frame-pad): an unused s32 pad[4] gives the original 0x10 bytes at sp+0x20..0x2F (unused pad locals, refused 2026-11-03; no same-file frame sibling covers the gap, refused 2026-11-07) */
void func_8012478C(StgRec *rec) {
    StgSubCC *sub = (StgSubCC *)((u8 *)rec + 0xCC); /* PS1-layout: the sub-record starts at +0xCC */
    u16 floor_height_bits; /* the floor height as a halfword: the asm compares and stores its low 16 bits */
    s16 height_delta; /* the height difference narrowed to 16 bits, as the asm tests it */
    s32 collision_flags;
    s32 velocity_step;
    s16 limit;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    SVECTOR here; /* written, never read: the original stores the position words' high halves at sp+0x18 */
    s32 pad[4]; /* never read or written: the frame bytes sp+0x20..0x2F */

    if (func_801244B8((u8 *)rec) != 0) {
        rec->f09 = 0;
    }
    rec->fDC += 0x22;
    rec->f20 = (u32)(rec->fDE + rec->fE0) << 16;
    velocity_step = 5;
    if ((s32)((u32)pl->fix.y - rec->f20) < 0) {
        velocity_step = -5;
    }
    rec->f46 = rec->f46 + velocity_step;
    if (rec->f46 >= 0 ? rec->f46 > 0xA0 : -rec->f46 > 0xA0) {
        if (rec->f46 > 0) {
            rec->f46 = 0xA0;
        } else {
            rec->f46 = -0xA0;
        }
    }
    sub->f14 += rec->f46 >> 4;
    limit = sub->f16;
    if (sub->f14 > limit) {
        sub->f14 = limit;
        rec->f46 = 0;
    }
    rec->f20 = ((u32)(sub->f12 + sub->f14) << 16);
    rec->f20 += (u32)(rsin(sub->f10) * 0x190);
    rec->f56 = (rec->f56 + 0x14) & 0xFFF;
    here.vx = ((StgMove *)rec)->fix.x >> 16;
    here.vy = ((StgMove *)rec)->fix.y >> 16;
    here.vz = ((StgMove *)rec)->fix.z >> 16;
    rec->f66 = (rec->f66 + func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f66, 0x20)) & 0xFFF;
    rec->f44 += 5;
    if (rec->f44 > 0xA0) {
        rec->f44 = 0xA0;
    }
    func_8002FFC4((s16 *)&((StgMove *)rec)->pos, (s32 *)&((StgMove *)rec)->fix, rec->f66, rec->f44, 0, 0);
    collision_flags = func_8004B414((u8 *)rec);
    if (collision_flags == 0) {
        floor_height_bits = func_80048E6C((u8 *)rec);
        if ((s16)floor_height_bits != sub->f12) {
            height_delta = floor_height_bits - sub->f12;
            if (height_delta >= 0 ? height_delta >= 0xB : -height_delta >= 0xB) {
                if (height_delta >= 0) {
                    sub->f12 += 0xA;
                } else {
                    sub->f12 -= 0xA;
                }
            } else {
                sub->f12 = floor_height_bits;
            }
            rec->f20 = ((u32)(sub->f12 + sub->f14) << 16);
            rec->f20 += (u32)(rsin(sub->f10) * 0x190);
            func_80030150(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
        }
    } else {
        func_8004AE88((u16 *)&rec->f66, collision_flags);
    }
}

/* Per-frame step of a thrown/flying stage record (r): while f0C is 1 it spins (f54, f56 += 0x190) and advances its fixed-point position along heading
 * f66 at speed 0x200 (func_8002FFC4). The word fE4 counts up by 0x330000; once it passes 0x2FFFFFF an effect record of kind 5 (f2 0x80, f3 0x42) is
 * spawned at r's position, r's mode f08 becomes 2 and func_80047148 is told of r and its position. func_8004B414 runs on r every frame.
 * The same function as st03's func_801128FC (identical asm: tools/families.py). */
void func_80124A90(StgRec *r) {
    StgFx *fx;
    s32 timer;

    if (r->f0C == 1) {
        r->f56 = r->f56 + 0x190;
        r->f54 = r->f54 + 0x190;
        func_8002FFC4((s16 *)&r->pos, (s32 *)((u8 *)r + 0x1C) /* PS1-layout: three fixed-point words */, r->f66, 0x200, 0, 0);
    }
    timer = r->fE4 + 0x330000;
    r->fE4 = timer;
    if (timer > 0x2FFFFFF) {
        fx = (StgFx *)func_80031618();
        if (fx != NULL) {
            fx->kind = 5;
            fx->f2 = 0x80;
            fx->f3 = 0x42;
            fx->f38 = r->pos;
        }
        r->f08 = 2;
        func_80047148(r, &r->pos);
    }
    func_8004B414((u8 *)r);
}

s32 func_8001E83C(s32, s32, s32, s32);
extern u32 D_80132288[];

/* Per-frame step of a stage object. When fE8 is nonzero: the mask 0x20000000 sets f0C 1, f09 2 and f66 from func_8001E83C(0, 0, fF0, fF4); the
 * mask 0x02000000 sets f09 2; the mask 0x08000000 together with a nonzero low 24 bits sets f09 2. It then runs the handler D_80132288[f09], registers
 * the record with func_800341BC (0x20 and the position at +0x14) and clears the word +0xE8. */
void func_80124B7C(StgRec *obj) {
    u32 hit_flags;
    u8 *sub_bytes;

    hit_flags = obj->fE8;
    sub_bytes = (u8 *)obj + 0xCC; /* PS1-layout */
    if (hit_flags != 0) {
        if (hit_flags & 0x20000000) {
            obj->f0C = 1;
            obj->f09 = 2;
            obj->f66 = func_8001E83C(0, 0, *(s16 *)&obj->fF0, *(s16 *)&obj->fF4); /* PS1-layout */
        }
        if (obj->fE8 & 0x02000000) {
            obj->f09 = 2;
        }
        hit_flags = obj->fE8;
        if ((hit_flags & 0x08000000) && (hit_flags & (~0U >> 8))) {
            obj->f09 = 2;
        }
    }
    PS1_FN(StgFn, D_80132288[obj->f09])(obj);
    /* PS1-layout: record views use the explicit byte offsets below. */
    func_800341BC((u8 *)obj + 0x14, 0x20, 0, 0x8000, obj->f01, sub_bytes + 0x1C, 0x04080000, 0x800000, 0);
    *(u32 *)(sub_bytes + 0x1C) = 0; /* PS1-layout */
}

/* Hands the record `rec` back to the 32-slot actor pool at D_8009CF88 (0x10C bytes a slot): one call of func_800318D8, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_80124C8C(StgRec *rec) {
    func_800318D8((u8 *)rec);
}

extern u32 D_80132294[];

/* Per-frame step of a scaled stage object (kind unknown): saves the previous position, rotation and fixed-point position, runs the mode handler D_80132294[f08], then
 * rebuilds the object's matrix from scratch: the scale (the halfword at +0xE6 in all three axes) times the rotation from the angles at +0x54, with the position
 * copy at +0xAC; draws it (func_8002CA10) when bit 2 of the flags is set. `ident` is the stack copy of an identity matrix the rotation is built in. */
void func_80124CAC(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    MATRIX *orient;
    s32 size;
    s32 ident[8];

    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    PS1_FN(StgFn, D_80132294[obj->f08])(obj);
    *(StgPos *)((u8 *)obj + 0xAC) /* PS1-layout */ = ((StgMove *)obj)->pos;
    orient = (MATRIX *)((u8 *)obj + 0x8C); /* PS1-layout */
    size = *(s16 *)((u8 *)obj + 0xE6); /* PS1-layout */
    obj->f8C = 0x1000;
    obj->f90 = 0;
    obj->f94 = 0x1000;
    obj->f98 = 0;
    obj->f9C = 0x1000;
    obj->fA0 = 0;
    *(s32 *)((u8 *)obj + 0xA4) = 0; /* PS1-layout */
    obj->fA8 = 0;
    *(s32 *)((u8 *)obj + 0x100) = size; /* PS1-layout */
    *(s32 *)((u8 *)obj + 0xFC) = size; /* PS1-layout */
    obj->fF8 = size;
    ScaleMatrix(orient, (VECTOR *)((u8 *)obj + 0xF8)); /* PS1-layout */
    ident[0] = 0x1000;
    ident[1] = 0;
    ident[2] = 0x1000;
    ident[3] = 0;
    ident[4] = 0x1000;
    ident[5] = 0;
    ident[6] = 0;
    ident[7] = 0;
    RotMatrix((SVECTOR *)((u8 *)obj + 0x54), (MATRIX *)ident); /* PS1-layout */
    MulMatrix(orient, (MATRIX *)ident);
    if (obj->f00 & 2) {
        func_8002CA10((u8 *)obj + 0xAC, 0x30, 0x200, obj->f56); /* PS1-layout */
    }
}

/* Builds the matrix at +0x8C of the record with RotMatrixYXZ from the angles at +0x54, then scales it by scale on all three axes. */
void func_80124E28(u8 *record_bytes, s16 scale) {
    VECTOR sc;

    /* PS1-layout: record views use the explicit byte offsets below. */
    RotMatrixYXZ((SVECTOR *)(record_bytes + 0x54), (MATRIX *)(record_bytes + 0x8C)); /* PS1-layout */
    sc.vx = scale;
    sc.vy = scale;
    sc.vz = scale;
    ScaleMatrix((MATRIX *)(record_bytes + 0x8C), &sc); /* PS1-layout */
}

/* Set-up of a stage record. It sets the mask 6 in f00, sets the fixed-point x and z words (fix and fix2) from pos.x and pos.z shifted left
 * by 16, takes pos.y from func_80048E6C and sets the fixed-point y words likewise, copies pos to pos2 and to +0xAC, clears rot.x, the word
 * at rot.z, ang.x, ang.y, the words +0x64 and +0x74, f70 and the word fBC, copies rot to rot2, calls func_80124E28(rec, 0x200) and
 * func_8002F9C4, sets fB4 to 0x808080 and adds 1 to f08. */
void func_80124E88(StgRec *rec) {
    s32 fixed_x;
    s32 fixed_z;
    s32 floor_y;
    s32 fixed_y;

    rec->f00 |= 6;
    fixed_x = (s32)((u32)((StgMove *)rec)->pos.x << 16);
    ((StgMove *)rec)->fix2.x = fixed_x;
    ((StgMove *)rec)->fix.x = fixed_x;
    fixed_z = (s32)((u32)((StgMove *)rec)->pos.z << 16);
    ((StgMove *)rec)->fix2.z = fixed_z;
    ((StgMove *)rec)->fix.z = fixed_z;
    floor_y = func_80048E6C((u8 *)rec);
    ((StgMove *)rec)->pos.y = floor_y;
    fixed_y = (s32)((u32)floor_y << 16);
    ((StgMove *)rec)->fix2.y = fixed_y;
    ((StgMove *)rec)->fix.y = fixed_y;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    *(StgPos *)((u8 *)rec + 0xAC) /* PS1-layout */ = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->rot.x = 0;
    STG_SET_HALF_PAIR(rec->f58, rec->f5A, 0, 0);
    ((StgMove *)rec)->ang.x = 0;
    ((StgMove *)rec)->ang.y = 0;
    STG_SET_HALF_PAIR(rec->f64, rec->f66, 0, 0);
    STG_SET_BYTE_QUAD(rec->f70, rec->f71, rec->f72, rec->f73, 0, 0, 0, 0);
    STG_SET_BYTE_QUAD(rec->f74, rec->f75, rec->f76, rec->f77, 0, 0, 0, 0);
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    STG_SET_HALF_PAIR(rec->fBC, rec->fBE, 0, 0);
    func_80124E28((u8 *)rec, 0x200);
    func_8002F9C4((u8 *)rec, (u8 *)rec + 3); /* PS1-layout: byte view beginning at record offset +0x03 */
    rec->fB4 = 0x808080;
    rec->f08 = rec->f08 + 1;
}

/* Uses the entry func_80036294(f0E). While f03 is below 4 (unsigned): fB4 is 0x404040 when the entry's byte +0xC is below f0F (both
 * signed), 0x808080 when it is above, and a grey that varies with the halfword at scratchpad offset 2 when equal; then func_80051B68(rec, 1, -1, 0)
 * and return. Otherwise, if the word fBC has the mask 0x22000000, it plays sound 0x168 at the player's position, sets the entry's byte +0xD
 * to 0x1E, f09 to 0 and adds 1 to f08; else it registers the record with func_800341BC (position y lowered by 0x32, 0x32, 0, 0x8000, f01,
 * the word +0xBC, 0x08800000, 0, 0x80) and clears the word fBC. */
void func_80124F9C(StgRec *obj) {
    StgPos effect_pos;
    u8 *ent;
    /* NEEDED (formlint): local `c`: u8 -> u32: 13 differing lines. */
    /* NEEDED (formlint): local `c`: u8 -> s32: 13 differing lines. */
    u8 c; /* narrow local: the brightness byte, masked to 0xFF as the asm does (andi 0xFF) */

    /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
    ent = func_80036294((s8)obj->f0E);
    if (obj->f03 < 4U) {
        /* NEEDED (formlint): cast `(s8)` removed (expression): 14 differing lines, size 392 -> 400 B. */
        /* NEEDED (formlint): cast `(s8)` removed (expression): 12 differing lines, size 392 -> 400 B. */
        if ((s8)ent[0xC] < (s8)obj->f0F) { /* PS1-layout */
            obj->fB4 = 0x404040;
        /* NEEDED (formlint): cast `(s8)` removed (expression): 21 differing lines, size 392 -> 396 B. */
        } else if ((s8)ent[0xC] == (s8)obj->f0F) { /* PS1-layout */
            /* NEEDED (formlint): local `t`: u16 -> u32: 1 differing line. */
            u16 t = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2));
            c = (t & 0x10) ? (((t & 0xF) * 8) | 0x80) : (-0x10 - ((t & 0xF) * 8));
            obj->fB4 = c | ((u32)c << 8) | ((u32)c << 0x10);
        } else {
            obj->fB4 = 0x808080;
        }
        func_80051B68((u8 *)obj, 1, -1, 0);
        return;
    }
    if (*(u32 *)((u8 *)obj + 0xBC) /* PS1-layout */ & 0x22000000) {
        func_8001A050(0x168, &((PL_WORK *)D_800B51B0)->pos);
        ent[0xD] = 0x1E; /* PS1-layout */
        obj->f09 = 0;
        obj->f08 = obj->f08 + 1;
        return;
    }
    effect_pos = *(StgPos *)((u8 *)obj + 0x14) /* PS1-layout */;
    effect_pos.y -= 0x32;
    func_800341BC((u8 *)&effect_pos, 0x32, 0, 0x8000, obj->f01, (u8 *)obj + 0xBC /* PS1-layout */, 0x08800000, 0, 0x80);
    *(u32 *)((u8 *)obj + 0xBC) /* PS1-layout */ = 0;
}

/* State step: sets the object's offset (f44, f46, f48) from the player's heading (rot.y): 0x600 times its sine and cosine as 4.12 values, negated, and f46 = -0x640; f4E = 0x80.
 * The two horizontal offsets are doubled when flag 0x20000000 of the word at +0xBC is set or the halfword at the player's +0x44 is 0x259 or more. Advances f09. */
void func_80125124(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    obj->f48 = -(rcos(pl->rot.y) * 0x600) >> 12;
    obj->f44 = -(rsin(pl->rot.y) * 0x600) >> 12;
    obj->f46 = -0x640;
    obj->f4E = 0x80;
    if ((*(u32 *)((u8 *)obj + 0xBC) /* PS1-layout */ & 0x20000000) || *(s16 *)&pl->ang.x /* PS1-layout: the low halfword */ >= 0x259) {
        obj->f44 = (u16)obj->f44 << 1;
        obj->f48 = (u16)obj->f48 << 1;
    }
    obj->f09++;
}

/* Per-frame step. It saves pos2, fix2 and rot2, adds 0x200 to rot.x and 0x100 to rot.y, calls func_80124E28(rec, 0x200), adds f4E to f46,
 * then adds f44, f48 and f46 shifted left by 12 to the fixed-point x, z and y words, calls func_80030150 and copies pos to +0xAC. If
 * func_8004B414 returns nonzero it clears f44, f46, f48, f4C, f4E and f50 and adds 1 to f08. */
void func_801251FC(StgRec *rec) {
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    ((StgMove *)rec)->rot.x = ((StgMove *)rec)->rot.x + 0x200;
    ((StgMove *)rec)->rot.y = ((StgMove *)rec)->rot.y + 0x100;
    func_80124E28((u8 *)rec, 0x200);
    /* Caching rec->f46: formlint 12 differing lines, size 344 -> 340 B. */
    rec->f46 = rec->f46 + rec->f4E;
    ((StgMove *)rec)->fix.x = ((StgMove *)rec)->fix.x + (s32)((u32)rec->f44 << 12);
    ((StgMove *)rec)->fix.z = ((StgMove *)rec)->fix.z + (s32)((u32)rec->f48 << 12);
    ((StgMove *)rec)->fix.y = ((StgMove *)rec)->fix.y + (s32)((u32)rec->f46 << 12);
    func_80030150(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
    *(StgPos *)((u8 *)rec + 0xAC) /* PS1-layout */ = ((StgMove *)rec)->pos;
    if (func_8004B414((u8 *)rec) != 0) {
        rec->f44 = 0;
        rec->f46 = 0;
        rec->f48 = 0;
        rec->f4C = 0;
        rec->f4E = 0;
        rec->f50 = 0;
        rec->f08 = rec->f08 + 1;
    }
}

extern u32 D_801322A0[];

/* Runs the state handler of a stage record: calls the function that the table D_801322A0 holds at the record's byte f09 (offset 0x09), with the record as its argument. */
void func_80125354(StgRec *obj) {
    PS1_FN(StgFn, D_801322A0[obj->f09])(obj);
}

/* Hands the record `rec` back to the 32-slot actor pool at D_8009CF88 (0x10C bytes a slot): one call of func_800318D8, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_80125390(StgRec *rec) {
    func_800318D8((u8 *)rec);
}

extern u32 D_801322A8[];

/* Runs the state handler of a stage record: calls the function that the table D_801322A8 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_801253B0(StgRec *obj) {
    PS1_FN(StgFn, D_801322A8[obj->f08])(obj);
}

/* Adds 1 to the byte f08 of the record. */
void func_801253EC(StgRec *h) {
    u8 *record_bytes = (u8 *)h;
    /* PS1-layout: byte counter at +8 of an unidentified record */
    record_bytes[8]++;
}

/* Set-up of a stage record at the player. It clears the mask 2 of the player's f00, copies the player's position to pos and to +0xAC, sets the
 * mask 6 in f00, clears rot.x, the words +0x58, +0x64, +0x74 and +0xBC, ang.x, ang.y and f70, sets both fixed-point positions from pos shifted
 * left by 16, calls func_80124E28(rec, 0x100), func_8002F9C4 with f02 temporarily 4 (then 0x1F), sets fB4 to 0x808080 and adds 1 to f08. */
void func_80125400(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    StgMove *m = (StgMove *)obj;

    pl->f00 &= 0xFD;
    m->pos = pl->pos;
    obj->f00 |= 6;
    *(StgPos *)((u8 *)obj + 0xAC) = m->pos; /* PS1-layout: fAC..fB2 as one position */
    m->rot.x = 0;
    STG_SET_HALF_PAIR(obj->f58, obj->f5A, 0, 0);
    m->ang.x = 0;
    m->ang.y = 0;
    STG_SET_HALF_PAIR(obj->f64, obj->f66, 0, 0);
    STG_SET_BYTE_QUAD(obj->f70, obj->f71, obj->f72, obj->f73, 0, 0, 0, 0);
    STG_SET_BYTE_QUAD(obj->f74, obj->f75, obj->f76, obj->f77, 0, 0, 0, 0);
    STG_SET_HALF_PAIR(obj->fBC, obj->fBE, 0, 0);
    m->fix2.x = (u32)(s32)m->pos.x << 16;
    m->fix.x = m->fix2.x;
    m->fix2.y = (u32)(s32)m->pos.y << 16;
    m->fix.y = m->fix2.y;
    m->fix2.z = (u32)(s32)m->pos.z << 16;
    m->fix.z = m->fix2.z;
    func_80124E28((u8 *)obj, 0x100);
    obj->f02 = 4;
    func_8002F9C4((u8 *)obj, (u8 *)obj + 3); /* PS1-layout */
    obj->f02 = 0x1F;
    obj->fB4 = 0x808080;
    obj->f08 += 1;
}

/* Copies the player's rotation and position to the record, calls func_80124E28(rec, 0x100), sets both fixed-point positions from pos shifted
 * left by 16, copies pos to +0xAC and calls func_8002C8CC(rec, 0x30, 0x200, 0). */
void func_8012551C(StgRec *rec) {
    u8 *record_bytes = (u8 *)rec;
    StgMove *m = (StgMove *)rec;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    m->rot = pl->rot;
    m->pos = pl->pos;
    func_80124E28(record_bytes, 0x100);
    m->fix.x = m->fix2.x = (u32)(s32)m->pos.x << 16;
    m->fix.y = m->fix2.y = (u32)(s32)m->pos.y << 16;
    m->fix.z = m->fix2.z = (u32)(s32)m->pos.z << 16;
    *(StgPos *)(record_bytes + 0xAC) = m->pos; /* PS1-layout */
    func_8002C8CC(record_bytes, 0x30, 0x200, 0);
}

extern u32 D_801322B8[];

/* Runs the state handler of a stage record: calls the function that the table D_801322B8 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80125600(StgRec *obj) {
    PS1_FN(StgFn, D_801322B8[obj->f08])(obj);
}

extern u32 D_801322C4[];

/* ObjCallR handler (objhdr.h): no result. */
void func_8012563C(ObjHdr *h) {
    PS1_FN(StgFn, D_801322C4[((StgRec *)h)->f0C])((StgRec *)h);
}

extern u32 D_801323AC[];
typedef void StgFnA(StgRec *, u32);

/* Per-frame step: copies the fixed-point position to fix2, f28 to f40, and saves pos2 and rot2, runs the handler D_801323AC[f08] and clears
 * the word +0xBC. */
void func_80125678(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;

    ((StgMove *)obj)->fix2.x = ((StgMove *)obj)->fix.x;
    ((StgMove *)obj)->fix2.y = ((StgMove *)obj)->fix.y;
    ((StgMove *)obj)->fix2.z = ((StgMove *)obj)->fix.z;
    obj->f40 = obj->f28;
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    PS1_FN(StgFn, D_801323AC[obj->f08])(obj);
    *(u32 *)((u8 *)obj + 0xBC) = 0; /* PS1-layout: fBC and fBE */
}

extern u16 D_8013231C[];
extern u16 D_8013231E[];
extern u16 D_80132320[];

/* Set-up of a stage record from the table entry f03 (8 bytes an entry) of the halfwords D_8013231C, D_8013231E and D_80132320: they give pos.x,
 * pos.y and pos.z; f1C, f20 and f24 are those shifted left by 16 (the y word from the table's y), then pos.y is replaced by func_8004920C. It sets
 * the mask 6 in f00, f4C to 0x10, f64 to 0x40, clears f44-f4E, f50, f54, f58, fCC and f78, copies pos to +0xAC, builds the matrix at +0x8C (RotMatrix
 * of the angles at +0x54, scaled by 0x200), sets fB4 to 0x808080, calls func_8002F9C4, sets f08 to 1 and f09, state and f0B to 0. */
void func_80125724(StgRec *obj) {
    VECTOR sc;
    MATRIX *matrix;
    u16 initial_z;

    obj->f00 |= 6;
    /* NEEDED (formlint): reread `obj->f03` x3 cached in a new local of the field's own type: 10 differing lines,
     * size 348 -> 340 B. */
    obj->pos.x = (s16)D_8013231C[obj->f03 * 4];
    obj->pos.y = (s16)D_8013231E[obj->f03 * 4];
    initial_z = D_80132320[obj->f03 * 4];
    obj->f1C = (s32)((u32)obj->pos.x << 0x10);
    obj->f4C = 0x10;
    obj->f64 = 0x40;
    obj->f48 = 0;
    obj->f46 = 0;
    obj->f44 = 0;
    obj->f50 = 0;
    obj->f4E = 0;
    obj->f54 = 0;
    obj->f58 = 0;
    obj->fCC = 0;
    obj->f78 = 0;
    obj->pos.z = initial_z;
    obj->f20 = (s32)((u32)obj->pos.y << 0x10);
    obj->f24 = (s32)((u32)obj->pos.z << 0x10);
    /* NEEDED (formlint): reread `obj->pos` x2 cached in a new local of the field's own type: 23 differing lines,
     * size 348 -> 380 B. */
    obj->pos.y = func_8004920C((s16 *)&obj->pos);
    *(StgPos *)((u8 *)obj + 0xAC) = obj->pos; /* PS1-layout */
    matrix = (MATRIX *)((u8 *)obj + 0x8C); /* PS1-layout */
    /* PS1-layout: record views use the explicit byte offsets below. */
    RotMatrix((SVECTOR *)((u8 *)obj + 0x54), matrix);
    sc.vx = 0x200;
    sc.vy = 0x200;
    sc.vz = 0x200;
    ScaleMatrix(matrix, &sc);
    obj->fB4 = 0x808080;
    /* PS1-layout: record views use the explicit byte offsets below. */
    func_8002F9C4((u8 *)obj, (u8 *)obj + 3);
    obj->f08 = 1;
    obj->f09 = 0;
    obj->state = 0;
    obj->f0B = 0;
}


void func_8001E3F0(s32);
/* Dispatches the actor's mode, consumes hit status
 * and updates its life, cooldown and spin. It moves the actor, rebuilds its
 * matrix and emits a collision effect after drawing. The actor identity and
 * the wider meanings of its mode and sound tables remain unknown. */
#ifdef NON_MATCHING
extern u32 D_801323C0[];
extern u8 D_801323A0[], D_801323A8[];
extern u16 D_80132390[];
void func_80125FBC(StgRec *);
void func_80125FF8(StgRec *);
typedef void St05HitStep(StgRec *);
/* The actor's coordinate block at +0x88: a flag word, its matrix and the saved position. */
typedef struct St05Coord {
    u32 flag;
    MATRIX matrix;
    StgPos saved;
} St05Coord;
PS1_LAYOUT(St05Coord, 0x2C);
STATIC_ASSERT(STG_OFF(St05Coord, matrix) == 4, st05coord_off_matrix);
STATIC_ASSERT(STG_OFF(St05Coord, saved) == 0x24, st05coord_off_saved);
void Stg_hit_spin_step(StgRec *obj) {
    St05Coord *coord;
    PL_WORK *player;
    StgPos effectPos;
    VECTOR scale;
    u32 hit;
    u32 spin;
    u32 decay;
    s32 delta;
    s32 cooldown;
    s32 sound;
    s32 phase;
    s8 count;
    u16 heading;

    PS1_FN(St05HitStep, D_801323C0[obj->f09])(obj);
    coord = (St05Coord *)((u8 *)obj + 0x88); /* PS1-layout: coordinate block */
    player = (PL_WORK *)D_800B51B0;
    if (obj->f0B != 0 && obj->f03 == 0) {
        func_80125FBC(obj);
        func_80125FF8(obj);
    } else {
        hit = *(u32 *)((u8 *)obj + 0xBC); /* PS1-layout: full hit-status word */
        if ((hit & 0x28000000) == 0x08000000 && (hit & 0x00FFFFFF) != 0) {
            obj->fCC = (u32)obj->fCC + 0x100;
            if (!(D_80098A58 & 0x08000000)) {
                if (obj->f03 == 0) {
                    phase = (s8)obj->f0F;
                    count = obj->f0C - 1;
                    sound = *PS1_P(u8, PS1_A(D_801323A0) + (u32)phase);
                    obj->f0C = count;
                    obj->f0F = (phase + 1) % 6;
                    if (count == 0) {
                        sound = 0;
                        obj->f58 = 0;
                        obj->f0B = 1;
                    }
                } else {
                    phase = (s8)obj->f0F;
                    sound = *PS1_P(u8, PS1_A(D_801323A8) + (u32)phase);
                    obj->f0F = (phase + 1) % 4;
                    func_8001E3F0(0x1C);
                }
                if (sound != 0) func_80053A08(0, sound);
            }
        }
        cooldown = (s8)obj->f0E;
        if (cooldown == 0) {
            if (*(u32 *)((u8 *)obj + 0xBC) & 0x02000000) { /* PS1-layout */
                delta = player->pos.y - obj->pos.y;
                if (delta < 0) delta = -delta;
                if (delta < 0x10) {
                    if (obj->f03 == 0 && (obj->f0C = (u8)obj->f0C - 1) == 0) {
                        obj->f58 = 0;
                        obj->f0B = 1;
                    } else {
                        obj->f0E = 0x18;
                    }
                    func_8001A050(0x189, &obj->pos);
                }
            }
        } else {
            if (cooldown >= 9) {
                obj->f56 = (u16)obj->f56 + D_80132390[cooldown & 7];
                func_801267B0(obj, 0);
            }
            obj->f0E--;
        }
    }
    func_8002FEA4((u8 *)obj, obj->f44, 0, 0);
    coord->saved = obj->pos;
    heading = obj->f56;
    obj->f56 = heading + ((u32)obj->fCC & 0xFFF);
    RotMatrixYXZ((SVECTOR *)((u8 *)obj + 0x54), &coord->matrix); /* PS1-layout: rotation triple */
    scale.vx = scale.vy = scale.vz = 0x200;
    ScaleMatrix(&coord->matrix, &scale);
    decay = (s32)obj->f64;
    spin = obj->fCC;
    obj->fCC = decay < spin ? spin - decay : 0;
    obj->f56 = heading;
    func_80051B68((u8 *)obj, 1, -1, 0x01000008);
    heading = obj->f56;
    effectPos = obj->pos;
    effectPos.y -= 0x50;
    /* Both library calls occur in the original path; their results are unused. */
    rsin((s16)heading);
    rcos((s16)heading);
    func_800341BC((u8 *)&effectPos, 0x80, 0, 0x8000, obj->f01,
                 (u8 *)obj + 0xBC, 0x08880000, 0, 0x80); /* PS1-layout: hit-status output */
    *(u32 *)((u8 *)obj + 0xBC) = 0; /* PS1-layout */
}
#else
INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text_8011A194", Stg_hit_spin_step);
#endif

/* Calls func_80052528 with the record's address, then frees the record with func_800318D8. */
void func_80125C54(StgRec *obj) {
    func_80052528(PS1_A(obj));
    func_800318D8((u8 *)obj);
}

/* Empty stage handler; returns without reading or changing state. */
void func_80125C84(StgRec *obj) {}

/* Calls func_80051B68(rec, 1, -1, 0), calls rsin and rcos on f56 and drops the results, then registers a copy of the position with y lowered
 * by 0x50 through func_800341BC (0x80, 0, 0x8000, f01, the word +0xBC, 0x08880000, 0, 0x80) and clears the word fBC. */
void func_80125C8C(StgRec *obj) {
    StgPos p;
    /* NEEDED (formlint): local `h`: s16 -> s32: 15 differing lines, size 208 -> 200 B. */
    s16 h;
    s32 t;

    func_80051B68((u8 *)obj, 1, -1, 0);
    h = obj->f56;
    p = obj->pos;
    p.y -= 0x50;
    rsin(h);
    t = p.x;
    p.x = t; /* the original writes x and z back to the stack copy; via an s32 local so they load signed (the plain p.x = p.x loads lhu) */
    rcos(h);
    t = p.z;
    p.z = t;
    func_800341BC((u8 *)&p, 0x80, 0, 0x8000, obj->f01, (u8 *)obj + 0xBC /* PS1-layout */, 0x08880000, 0, 0x80);
    *(u32 *)((u8 *)obj + 0xBC) = 0; /* PS1-layout: fBC and fBE together */
}

/* Sets f09 to 1. */
void func_80125D5C(StgRec *obj) {
    obj->f09 = 1;
}

s32 Stg_route_point_reached(StgRec *);
extern u8 D_801322CC[];
extern u8 D_801322CD[];
extern u8 D_801322E4[];

/* Adds f4C to f44, capped at 0x300. It then turns f56 toward a target point with func_80031BEC (angle f56, limit f64): the target's x and z are
 * D_801322CC and D_801322CD entries (indexed by the first byte of the 4-byte entry D_801322E4[state] times 2) shifted left by 8, and its y is pos.y.
 * f56 is kept to 12 bits. When Stg_route_point_reached returns nonzero (as an s16) f09 becomes 2. */
void func_80125D68(StgRec *obj) {
    SVECTOR v;
    u8 *e;

    obj->f44 += obj->f4C;
    if (obj->f44 > 0x300) {
        obj->f44 = 0x300;
    }
    e = D_801322E4 + obj->state * 4;
    v.vx = (u32)D_801322CC[*e * 2] << 8;
    v.vz = (u32)D_801322CD[*e * 2] << 8;
    v.vy = obj->pos.y;
    obj->f56 = (obj->f56 + func_80031BEC((SVECTOR *)&obj->pos, &v, obj->f56, obj->f64)) & 0xFFF;
    /* The asm tests the result's low 16 bits (sll 16); without the cast, 2 differing lines (240 -> 236 B). */
    if ((s16)Stg_route_point_reached(obj) != 0) {
        obj->f09 = 2;
    }
}

/* Same turn toward a target as func_80125D68, but the target comes from the entry's fourth byte (D_801322E4[state] byte 3). When func_80031BEC
 * returns 0 the state goes up by 1 (back to 0 once it reaches 0xE) and f09 becomes 1. */
void func_80125E58(StgRec *obj) {
    SVECTOR sp;
    u8 *route_entry;
    s32 turn_step;
    /* NEEDED (formlint): local `next_state`: u8 -> s32: 1 differing line. */
    u8 next_state;

    route_entry = D_801322E4 + obj->state * 4;
    sp.vx = D_801322CC[route_entry[3] * 2] << 8;
    sp.vz = D_801322CD[route_entry[3] * 2] << 8;
    sp.vy = *(u16 *)&obj->pos.y; /* PS1-layout */
    turn_step = func_80031BEC((SVECTOR *)&obj->pos, &sp, obj->f56, obj->f64);
    *(u16 *)&obj->f56 = (u16)((*(u16 *)&obj->f56 + turn_step) & 0xFFF); /* PS1-layout */
    if (turn_step == 0) {
        next_state = obj->state + 1;
        obj->state = next_state;
        if ((next_state & 0xFF) >= 0xE) {
            obj->state = 0;
        }
        obj->f09 = 1;
    }
}

/* Returns 1 when the object is within 0x200 of its route point on both x and z:
 * the point is the D_801322CC/D_801322CD byte pair (times 256) picked by the first
 * byte of entry D_801322E4[state]. func_80125D68 then sets f09 to 2. */
s32 Stg_route_point_reached(StgRec *obj) {
    u8 *entry;
    s32 x;
    s32 z;
    s32 dx;
    s32 dz;
    s32 px;
    s32 pz;

    entry = D_801322E4 + obj->state * 4;
    /* The coordinates are signed 16-bit: the asm sign-extends each shifted
     * byte (sll 24, sra 16); without the z cast 2 differing lines (136 -> 132 B),
     * without the x cast 13. */
    z = (s16)(D_801322CD[*entry * 2] << 8);
    x = (s16)(D_801322CC[*entry * 2] << 8);
    px = obj->pos.x;
    pz = obj->pos.z;
    dx = x - px;
    if ((dx < 0 ? -dx : dx) < 0x200) {
        dz = z - pz;
        if ((dz < 0 ? -dz : dz) < 0x200) {
            return 1;
        }
    }
    return 0;
}

extern u32 D_801323CC[];

/* Runs the handler that the table D_801323CC holds at f0B. */
void func_80125FBC(StgRec *obj) {
    PS1_FN(StgFn, D_801323CC[obj->f0B])(obj);
}

extern u32 D_801323E4[];

/* Runs the handler that the table D_801323E4 holds at f0C. */
void func_80125FF8(StgRec *obj) {
    PS1_FN(StgFn, D_801323E4[obj->f0C])(obj);
}

/* Empty stage handler; returns without reading or changing state. */
void func_80126034(StgRec *obj) {}

/* Takes f44 (v). If v is below 0x20 it adds 1 to f0B and clears f44 and f4C, else f44 becomes v - 0x20. When f44 is then below 0x100 and v was
 * at least 0x101 it plays sound 0x18B at the position. Ends with func_801267B0(rec, 1). */
void func_8012603C(StgRec *obj) {
    /* NEEDED (formlint): local `v`: s16 -> s32: 14 differing lines, size 148 -> 136 B. */
    s16 v = obj->f44;

    if (v < 0x20) {
        obj->f0B = obj->f0B + 1;
        obj->f44 = 0;
        obj->f4C = 0;
    } else {
        obj->f44 = v - 0x20;
    }
    if (obj->f44 < 0x100) {
        if (v >= 0x101) {
            func_8001A050(0x18B, &obj->pos);
        }
    }
    func_801267B0(obj, 1);
}


/* When the word fBC has the value 0x08000000 in the bits of the mask 0x08FFFFFF, it clears f44 and f4C of the record at the address fB8 and
 * sets its f08 to 4, sets f44 to 0x300, clears f4C, f4E and f50, adds 1 to f0B and plays sound 0x18A at the position. Ends with
 * func_801267B0(rec, 1). */
void func_801260D0(StgRec *rec) {
    StgRec *target;

    if (rec->fBC == 0 && (rec->fBE & 0x08FF) == 0x0800) {
        /* NEEDED: Caching the target address changes 8 lines (144 -> 140 B). */
        target = PS1_P(StgRec, rec->fB8);
        target->f4C = 0;
        target->f44 = 0;
        PS1_P(StgRec, rec->fB8)->f08 = 4;
        rec->f44 = 0x300;
        rec->f50 = 0;
        rec->f4E = 0;
        rec->f4C = 0;
        rec->f0B = rec->f0B + 1;
        func_8001A050(0x18A, &rec->pos);
    }
    func_801267B0(rec, 1);
}

extern u8 D_80132354[];
u8 *func_8001EB98(u8 *);

/*
 * Per-frame step of a stage object that bursts when its energy (f44) is used up or func_8004B414 reports a hit: until then it only
 * turns (f56 += 0x40) and drains f44 by 0x20. On the burst it spawns two copies of the pattern at D_80132354 (position, the 0x1C
 * and 0x54 blocks copied from the object, f56 moved by +- the scratchpad word & 0x1FF, f46 = -0xC0), a marker (+0x14 pattern, taking
 * the object's position and f56 >> 6 as f0F), and a third copy at the position of the record it points to (fB8), which it
 * hands to func_8002FEA4. Then it asks for one more record (func_80031618), types it (f00 = 5, f03 = 0x41), puts it 0x64 above the
 * object, links it as fB8 and moves itself to the next step (f0B + 1). Always ends with func_801267B0(obj, 1). What it is was not seen.
 */
void func_80126160(StgRec *obj) {
    StgRec *spawn;
    StgRec *mark;
    StgRec *fx;

    if (obj->f44 < 0x20 || func_8004B414((u8 *)obj) != 0) {
        spawn = (StgRec *)func_8001EB98(D_80132354);
        spawn->pos = obj->pos;
        *(StgPos32 *)&spawn->f1C = *(StgPos32 *)&obj->f1C; /* PS1-layout */
        *(StgPos *)((u8 *)spawn + 0x54) = *(StgPos *)((u8 *)obj + 0x54); /* PS1-layout */
        spawn->f56 = spawn->f56 + (*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 0x1FF);
        spawn->f46 = -0xC0;
        spawn = (StgRec *)func_8001EB98(D_80132354);
        spawn->pos = obj->pos;
        *(StgPos32 *)&spawn->f1C = *(StgPos32 *)&obj->f1C; /* PS1-layout */
        *(StgPos *)((u8 *)spawn + 0x54) = *(StgPos *)((u8 *)obj + 0x54); /* PS1-layout */
        spawn->f56 = spawn->f56 - (*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 0x1FF);
        spawn->f46 = -0xC0;
        mark = (StgRec *)func_8001EB98(D_80132354 + 0x14);
        mark->f38 = obj->pos;
        mark->f0F = (u8)obj->f56 >> 6;
        spawn = (StgRec *)func_8001EB98(D_80132354 + 0x28);
        spawn->pos = PS1_P(StgRec, obj->fB8)->pos; /* obj->fB8 is read three times: a local for it differs in 57 lines (728 B vs 736 B) */
        *(StgPos32 *)&spawn->f1C = *(StgPos32 *)&PS1_P(StgRec, obj->fB8)->f1C; /* PS1-layout */
        *(StgPos *)((u8 *)spawn + 0x54) = *(StgPos *)((u8 *)PS1_P(StgRec, obj->fB8) + 0x54); /* PS1-layout */
        func_8002FEA4((u8 *)spawn, 0, 0, -0xC80);
        fx = (StgRec *)func_80031618();
        if (fx != NULL) {
            fx->f00 = 5;
            fx->f02 = 0x80;
            fx->f03 = 0x41;
            fx->f38 = obj->pos;
            fx->f38.y = obj->pos.y - 0x64;
            obj->fB8 = PS1_A(fx);
            obj->f44 = 0;
            obj->f00 &= 0xFD;
            obj->f0B++;
        }
    } else {
        obj->f56 = (obj->f56 + 0x40) & 0xFFF;
        obj->f44 = obj->f44 - 0x20;
    }
    func_801267B0(obj, 1);
}

void func_80039820(void);

/* When the byte at the address fB8 is 0 it sets D_800A395C to 1, calls func_80039820 and adds 1 to f0B. */
void func_80126440(StgRec *obj) {
    if (*PS1_P(s8, obj->fB8) == 0) {
        D_800A395C = 1;
        func_80039820();
        obj->f0B = obj->f0B + 1;
    }
}

u32 func_8003A13C(void);
void func_80042314(u8 *arg0);

/* When func_8003A13C returns 0 it calls func_80042314 on the player, sets the mask 2 of the player's first byte, and sets f08 to 3 and f09,
 * state and f0B to 0. */
void func_8012649C(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    if (func_8003A13C() == 0) {
        func_80042314((u8 *)pl);
        pl->f00 |= 2;
        rec->f08 = 3;
        rec->f09 = 0;
        rec->state = 0;
        rec->f0B = 0;
    }
}

/* When func_80042238 on the player returns nonzero it sets the player's kind to 3, its f09 to 0 and its word at +0xC to 0, and adds 1 to this
 * record's f0C. */
void func_80126508(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    if (func_80042238((u8 *)pl) != 0) {
        pl->kind = 3;
        pl->f09 = 0;
        *(u32 *)((u8 *)pl + 0xC) = 0; /* PS1-layout */
        obj->f0C = obj->f0C + 1;
    }
}

s32 func_80030604(u8 *obj, u8 *pl, SVECTOR *a, VECTOR *b);
extern u16 D_800C0F96[];
extern s16 D_800C0F9A;

/* A scripted player sequence stepped by the player's f0C: clears the pad rows D_800C0F9A / D_800C0F96, then 0 and 1 advance, 2 picks the pad mask (f128 or f12A,
 * or-ed with f138) by the side func_80030604 reports and jumps to 10 or 20, which keep feeding it; f0D counts, and above 10 the sequence ends and obj's f0C advances. */
void func_8012656C(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    SVECTOR v;
    VECTOR out;

    D_800C0F9A = 0;
    D_800C0F96[0] = 0;
    /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
    switch ((s8)pl->f0C) {
    case 0:
        pl->f09++;
        pl->f0C++;
        break;
    case 1:
        pl->fBD |= 0x20;
        pl->f0C++;
        break;
    case 2:
        v.vx = 2;
        v.vy = 9;
        v.vz = 2;
        if (func_80030604((u8 *)obj, (u8 *)pl, &v, &out) & 1) {
            /* f128 and f138 read again in each case: caching f128 in a local changes 54 lines (388 -> 404 B), f138 45 lines */
            /* NEEDED (formlint): reread `pl->f128` x2 cached in a new local of the field's own type: 54 differing
             * lines, size 388 -> 404 B. */
            /* NEEDED (formlint): reread `pl->f138` x4 cached in a new local of the field's own type: 45 differing
             * lines. */
            s32 held = pl->f128 | pl->f138;

            pl->f0C = 10;
            D_800C0F9A = held;
            D_800C0F96[0] = held;
        } else {
            s32 held = pl->f12A | pl->f138;

            pl->f0C = 20;
            D_800C0F9A = held;
            D_800C0F96[0] = held;
        }
        break;
    case 10: {
        /* NEEDED (formlint): local `held`: u16 -> u32: 29 differing lines, size 388 -> 400 B. */
        /* NEEDED (formlint): local `held`: u16 -> s32: 29 differing lines, size 388 -> 400 B. */
        u16 held = pl->f128 | pl->f138; /* stays u16: s32 or u32 changes 29 lines (388 -> 400 B) */

        D_800C0F9A = held;
        D_800C0F96[0] = held;
        pl->f0C++;
    }
        /* fall through */
    case 11:
        pl->f0D++;
        break;
    case 20: {
        /* NEEDED (formlint): local `held`: u16 -> u32: 32 differing lines, size 388 -> 400 B. */
        /* NEEDED (formlint): local `held`: u16 -> s32: 32 differing lines, size 388 -> 400 B. */
        u16 held = pl->f12A | pl->f138; /* stays u16: s32 or u32 changes 32 lines (388 -> 400 B) */

        D_800C0F9A = held;
        D_800C0F96[0] = held;
        pl->f0C++;
    }
        /* fall through */
    case 21:
        pl->f0D++;
        break;
    }
    /* NEEDED (formlint): cast `(s8)` removed (expression): 2 differing lines. */
    if ((s8)pl->f0D >= 11) {
        PS1_SET_BYTE_QUAD(pl->f0C, pl->f0D, pl->f0E, pl->f0F, 0, 0, 0, 0);
        obj->f0C++;
    }
}

extern s32 D_800BC740[];
extern s32 D_800BC744[];
extern s32 D_800BC748[];
extern s32 D_800BC770[];
extern s32 D_800BC774[];
extern s32 D_800BC778[];

/* The camera triple at D_800BC740 and the one at D_800BC770 are declared as arrays and written through [0], as main does for D_800BC744: that keeps
 * the loads from the record behind the earlier stores, as in the original. */
void func_801266F0(StgRec *obj) {
    s32 yaw;
    if (obj->f0B >= 4U) {
        func_8001E6C0(0, 0, 0);
        D_800BC740[0] = (u32)(s32)obj->pos.x << 0x10;
        D_800BC744[0] = (u32)(s32)(obj->pos.y - 0x12C) << 0x10;
        D_800BC748[0] = (u32)(s32)obj->pos.z << 0x10;
        yaw = obj->f56 + 0x600; /* read before the two constant stores, as in the original */
        D_800BC774[0] = 0x01000000;
        D_800BC778[0] = 0x03000000;
        D_800BC770[0] = (u32)yaw << 0x10;
        *(u8 *)&obj->f0C += 1; /* f0C is s8 in StgRec, the original reads it unsigned (lbu) */
    }
}

/* If f0D is not 0, counts it down and returns. Otherwise allocates an effect record (func_80031618) and, when the low byte of variant is 0, sets it to kind 3 / 0x83
 * at the record's x and z plus a per-axis offset (the 16-bit player-minus-record difference when it is 0..15, else 0x64, or -0x64 when the difference is negative)
 * and y - 0x50, with f0D = 2. For any other variant it sets kind 1 / 0xB, f3 3, f0E 0x14 and f0F 8 at x, y - 0x50 and z - 0x28, with f0D = 8. */
void func_801267B0(StgRec *obj, s32 variant) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    StgFx *fx;
    /* NEEDED (formlint): local `dx`: s16 -> s32: 12 differing lines, size 400 -> 396 B. */
    s16 dx;
    /* NEEDED (formlint): local `dz`: s16 -> s32: 8 differing lines, size 400 -> 396 B. */
    s16 dz;

    if (obj->f0D != 0) {
        obj->f0D = obj->f0D - 1;
        return;
    }
    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        /* NEEDED (formlint): mask `& 0xFF` removed (expression): 2 differing lines. */
        if (!(variant & 0xFF)) {
            /* NEEDED (formlint): local `d`: s16 -> s32: 18 differing lines, size 400 -> 376 B. */
            s16 d; /* narrow local: the difference is truncated to 16 bits before the test and the sign check, as the asm does */
            /* NEEDED (formlint): reread `obj->pos.x` x3 cached in a new local of the field's own type: 19
             * differing lines, size 400 -> 384 B. */
            d = pl->pos.x - obj->pos.x;
            dx = d;
            if ((d >> 4) != 0) {
                dx = 0x64;
                if (d < 0) {
                    dx = -0x64;
                }
            }
            /* NEEDED (formlint): reread `obj->pos.z` x3 cached in a new local of the field's own type: 27
             * differing lines, size 400 -> 380 B. */
            d = pl->pos.z - obj->pos.z;
            dz = d;
            if ((d >> 4) != 0) {
                dz = 0x64;
                if (d < 0) {
                    dz = -0x64;
                }
            }
            fx->kind = 3;
            fx->f2 = 0x83;
            fx->f3 = 0;
            fx->f1C = obj->pos.x + dx;
            /* NEEDED (formlint): reread `obj->pos.y` x2 cached in a new local of the field's own type: 18
             * differing lines, size 400 -> 380 B. */
            fx->f1E = obj->pos.y - 0x50;
            fx->f20 = obj->pos.z + dz;
            obj->f0D = 2;
            return;
        }
        fx->kind = 1;
        fx->f2 = 0xB;
        fx->f3 = 3;
        fx->f0C = 0;
        fx->f0D = 0;
        fx->f0E = 0x14;
        fx->f0F = 8;
        fx->f1C = obj->pos.x;
        fx->f1E = obj->pos.y - 0x50;
        fx->f20 = obj->pos.z - 0x28;
        fx->f09 = 4; /* store order (this byte after the +0x20 halfword) kept for the match */
        obj->f0D = 8;
    }
}

extern u32 D_80132400[];

/* Per-frame step of a stage record: runs its state handler by f08, then func_80051BAC queues it (flag byte mask 3) and clears +0x7C. */
void Stg_dispatch_and_queue_contact(ObjHdr *h) {
    PS1_FN(StgFn, D_80132400[((StgRec *)h)->f08])((StgRec *)h);
    func_80051BAC((u8 *)(StgRec *)h);
}


void Stg_shot_fx_spawn(StgRec *rec, s32 mode);
void Stg_near_obj_register(StgRec *obj);
extern s8 D_800B56B7[], D_800B56B8[];
extern u8 D_801323F4[];

/* Initializes a shot from its heading or the player aim, with random spread.
 * Builds its matrix and velocity, saves its starting position, advances the shot
 * state, spawns its effect, registers it nearby, and plays sound 0x120. */
void Stg_shot_init(StgRec *shot) {
    SVECTOR rotation;
    VECTOR vector;
    MATRIX *matrix;
    u32 position_x;
    u32 position_y;
    u32 position_z;

    shot->fC4 = 0;
    *(s32 *)((u8 *)shot + 0xC8) = 0; /* PS1-layout */
    shot->f78 = PS1_A(D_801323F4);
    shot->f00 |= 6;
    shot->f06 |= 0x20;
    if (shot->f03 & 0x40) {
        rotation.vx = shot->f66;
    } else {
        Nearobj_mask_clear(shot->f0D);
        rotation.vx = func_80039B80();
    }
    rotation.vy = shot->f64 & 0xFFF;
    rotation.vz = 0;
    /* matching form: the f03 bit 6 test is made twice and every arm of the switch adds the spread to both angles itself, `case 2` sharing `default` (the range check of the
     * jump needs the case). Tried and not matching: one mask and base chosen first and a single pair of additions (900 B against 1,032); one switch on `(f03 & 0x40) ? 1 : level`
     * (984 B); the permuter (37,000 iterations, best score 1,845) found nothing nearer. */
    if (shot->f03 & 0x40) {
        rotation.vx += ((rand() & 7) - 4) * 2;
        rotation.vy += ((rand() & 7) - 4) * 2;
    } else {
        switch (D_800B56B8[0]) {
        case 0:
            rotation.vx += ((rand() & 3) - 2) * 2;
            rotation.vy += ((rand() & 3) - 2) * 2;
            break;
        case 1:
            rotation.vx += ((rand() & 7) - 4) * 2;
            rotation.vy += ((rand() & 7) - 4) * 2;
            break;
        case 2:
        default:
            rotation.vx += ((rand() & 0xF) - 8) * 2;
            rotation.vy += ((rand() & 0xF) - 8) * 2;
            break;
        }
    }
    matrix = (MATRIX *)((u8 *)shot + 0x8C); /* PS1-layout */
    RotMatrixYXZ(&rotation, matrix);
    /* Independent vector fields may be initialized in any order (11-01 ruling). */
    vector.vy = 0x1000;
    vector.vz = 0x1000;
    vector.vx = 0x1000;
    ScaleMatrix(matrix, &vector);
    rotation.vx = 0;
    rotation.vy = 0;
    rotation.vz = -0x1000;
    ApplyMatrix(matrix, &rotation, &vector);
    /* Unsigned products retain the PS1 word result before the logical shift. */
    if (!(shot->f03 & 0x40) && D_800B56B7[0] >= 3) {
        /* `vector.vx` is read 2 times: cached in a local it gives 14 differing lines (1032 -> 1012 B) (formlint) */
        shot->f44 = ((u32)vector.vx * 0xF) >> 1;
        /* `vector.vy` is read 2 times: cached in a local it gives 24 differing lines (1032 -> 1004 B) (formlint) */
        shot->f46 = ((u32)vector.vy * 0xF) >> 1;
        /* `vector.vz` is read 2 times: cached in a local it gives 24 differing lines (1032 -> 1008 B) (formlint) */
        shot->f48 = ((u32)vector.vz * 0xF) >> 1;
    } else {
        shot->f44 = ((u32)vector.vx * 0x19) >> 2;
        shot->f46 = ((u32)vector.vy * 0x19) >> 2;
        shot->f48 = ((u32)vector.vz * 0x19) >> 2;
    }
    shot->f4C = 0;
    shot->f4E = 0;
    shot->f50 = 0;
    shot->f7C = 0;
    /* Fixed-point position advances wrap at one PS1 word. */
    if (shot->f03 & 0x40) {
        shot->f1C = (u32)shot->f1C + shot->f44 * 0x1C0;
        shot->f20 = (u32)shot->f20 + shot->f46 * 0x1C0;
        shot->f24 = (u32)shot->f24 + shot->f48 * 0x1C0;
    }
    position_x = *(u16 *)((u8 *)shot + 0x1E); /* PS1-layout: the high halfwords of the fixed-point words */
    position_y = *(u16 *)((u8 *)shot + 0x22); /* PS1-layout */
    position_z = *(u16 *)((u8 *)shot + 0x26); /* PS1-layout */
    shot->pos.x = position_x;
    *(u16 *)((u8 *)shot + 0xAC) = position_x; /* PS1-layout: fAC/fAD as one halfword */
    shot->pos.y = position_y;
    shot->fAE = position_y;
    shot->pos.z = position_z;
    shot->fB0 = position_z;
    *(St05P16 *)((u8 *)shot + 0x34) = *(St05P16 *)((u8 *)shot + 0x1C); /* PS1-layout: the four words 0x1C..0x28 saved at 0x34..0x40 */
    *(StgPos *)((u8 *)shot + 0x2C) = shot->pos; /* PS1-layout: the copy of the position at +0x2C */
    shot->fB4 = 0x02808080;
    shot->f02 = 0x82;
    func_8002F9C4((u8 *)shot, NULL);
    shot->f02 = 0x2E;
    shot->f0B = func_80037634(D_800B51B0, 2);
    shot->f08++;
    Stg_shot_fx_spawn(shot, 0);
    Stg_near_obj_register(shot);
    func_8001A050(0x120, &shot->pos);
}

/* Per-frame step of an aimed shot (shl_02's Shl_update_aimed_shot is the same code).
 * Step of the shot: if func_80037694(rec, 0) is not 0 or f7C is not 0, frees the record (func_800318D8 when the mask 0x40 of f03 is set, else func_80031930)
 * and spawns the end effect (Stg_shot_fx_spawn with 1). Otherwise saves the fixed-point words 0x1C..0x28 at 0x34..0x40 and the position at +0x2C and, when the
 * counter f0B (post-decremented) was not 0, adds the velocity f44/f46/f48 shifted left by 8 to the words f1C/f20/f24, copies their high halves into pos and
 * fAC/fAE/fB0 and re-registers the record (Stg_near_obj_register). When the counter was 0 it frees the record as above. */
void Stg_update_aimed_shot(StgRec *r) {
    u32 x;
    u32 y;
    u32 z;

    if ((func_80037694((u8 *)r, 0) != 0) || (r->f7C != 0)) {
        if (r->f03 & 0x40) {
            func_800318D8((u8 *)r);
        } else {
            func_80031930((u8 *)r);
        }
        Stg_shot_fx_spawn(r, 1);
        return;
    }
    r->f34 = r->f1C;
    *(u32 *)((u8 *)r + 0x38) = r->f20; /* PS1-layout: the words at +0x38 and +0x3C */
    *(u32 *)((u8 *)r + 0x3C) = r->f24; /* PS1-layout */
    r->f40 = r->f28;
    *(StgPos *)((u8 *)r + 0x2C) = r->pos; /* PS1-layout: the copy of the position at +0x2C */
    if (r->f0B-- != 0) {
        r->f1C += (u32)(s32)r->f44 << 8;
        r->f20 += (u32)(s32)r->f46 << 8;
        r->f24 += (u32)(s32)r->f48 << 8;
        x = *(u16 *)((u8 *)r + 0x1E); /* PS1-layout: the high halfwords of the fixed-point words */
        y = *(u16 *)((u8 *)r + 0x22); /* PS1-layout */
        z = *(u16 *)((u8 *)r + 0x26); /* PS1-layout */
        r->pos.x = x;
        *(u16 *)((u8 *)r + 0xAC) = x; /* PS1-layout: fAC/fAD as one halfword */
        r->pos.y = y;
        r->fAE = y;
        r->pos.z = z;
        r->fB0 = z;
    } else {
        if (r->f03 & 0x40) {
            func_800318D8((u8 *)r);
            return;
        }
        func_80031930((u8 *)r);
        return;
    }
    Stg_near_obj_register(r);
}

/* Stg_near_obj_register: registers the stage record (obj) in the near-object table with func_8003430C. The first position is the record's own (+0x14) doubled
 * minus its copy at +0x2C (a vector on the stack, the second is the position +0x14), both with extent 0x20; the flag is 0xA000 with the constant tag
 * 0x08000005 when bit 6 of the byte +3 is set, otherwise 0x6000 when the signed byte +0xC is not 0 and 0x4000 when it is, and the tag is the player's table
 * value (func_800375D4(Player_work, 2), 0x1000 when D_800B5321 is 0) | 0x08000000. The other arguments are 0x200, the record's byte +1, its area +0xC4, 0 and
 * 0x80. Called directly by other functions of the overlay. */
void Stg_near_obj_register(StgRec *obj) {
    s16 rel_pos[4]; /* func_8003430C copies 8 bytes from its first argument: the fourth halfword is never written (stack residue on the PS1) */
    s32 player_val;

    PS1_RESIDUE(rel_pos[3]);
    player_val = func_800375D4(D_800B51B0, 2);
    rel_pos[0] = obj->pos.x * 2 - *(u16 *)((u8 *)obj + 0x2C); /* PS1-layout: the copy of the position at +0x2C */
    rel_pos[1] = obj->pos.y * 2 - *(u16 *)((u8 *)obj + 0x2E); /* PS1-layout */
    rel_pos[2] = obj->pos.z * 2 - *(u16 *)((u8 *)obj + 0x30); /* PS1-layout */
    if (D_800B5321[0] == 0) {
        player_val = 0x1000;
    }
    if (obj->f03 & 0x40) {
        func_8003430C((u8 *)rel_pos, 0x20, (u8 *)obj + 0x14, 0x20, 0x200, 0xA000, obj->f01, (u8 *)obj + 0xC4, 0x08000005, 0, 0x80);
    } else if (obj->f0C != 0) {
        func_8003430C((u8 *)rel_pos, 0x20, (u8 *)obj + 0x14, 0x20, 0x200, 0x6000, obj->f01, (u8 *)obj + 0xC4, player_val | 0x08000000, 0, 0x80);
    } else {
        func_8003430C((u8 *)rel_pos, 0x20, (u8 *)obj + 0x14, 0x20, 0x200, 0x4000, obj->f01, (u8 *)obj + 0xC4, player_val | 0x08000000, 0, 0x80);
    }
}

/* Spawns the effect record kind 1 / 0x85 for a shot (called by the shot's set-up Stg_shot_init with mode 0 and by its step with 1): the position (+0x14) goes to +0x1C of the new record and the
 * velocity (+0x44, +0x46, +0x48) to +0x30. The shot kinds 0x40..0x42 (byte +3) give the new record's byte +3 as mode + 0x10, the others mode; its word +0x40 is the shot's
 * yaw (+0x64) turned a quarter turn (+0x400 for 0x40 and the others, -0x400 for 0x41; & 0xFFF), or 0xFFFF for the kind 0x42. */
void Stg_shot_fx_spawn(StgRec *rec, s32 mode) {
    u32 kind; /* the kind byte f03, read once */
    StgFx *fx;

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 1;
        fx->f2 = 0x85;
        fx->f1C = *(u16 *)&rec->pos.x;
        fx->f1E = *(u16 *)&rec->pos.y;
        fx->f20 = *(u16 *)&rec->pos.z;
        *(u16 *)((u8 *)fx + 0x30) = rec->f44; /* PS1-layout: halfwords at +0x30, +0x32, +0x34 */
        *(u16 *)((u8 *)fx + 0x32) = rec->f46; /* PS1-layout */
        *(u16 *)((u8 *)fx + 0x34) = rec->f48; /* PS1-layout */
        /* matching form: the yaw and the byte +3 are stored in every arm of the chain. Tried and not matching: the default stores first and the kinds 0x41/0x42 overwriting
         * the yaw, then one `f03 >= 0x40 && f03 <= 0x42` test for the +0x10 (248 B against 256); a switch on f03 (280 B). */
        kind = rec->f03;
        if (kind == 0x40) {
            /* `rec->f64` is read 3 times: cached in a local it gives 36 differing lines (256 -> 264 B) (formlint) */
            fx->f40 = (rec->f64 + 0x400) & 0xFFF;
            fx->f3 = mode + 0x10;
        } else if (kind == 0x41) {
            fx->f40 = (rec->f64 - 0x400) & 0xFFF;
            fx->f3 = mode + 0x10;
        } else if (kind == 0x42) {
            fx->f40 = 0xFFFF;
            fx->f3 = mode + 0x10;
        } else {
            fx->f40 = (rec->f64 + 0x400) & 0xFFF;
            fx->f3 = mode;
        }
    }
}

extern u32 D_80132408[];

/* Runs the state handler of a stage record: calls the function that the table D_80132408 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80127154(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_80132408[obj->f08])(obj);
}

extern u32 D_80137F98;
extern u32 D_80137F9C;
void func_800319F4(u8 *arg0);

/* Looks up func_8003AC24(0x50000). If that is 0, calls func_800319F4(rec). Otherwise adds 1 to f08, takes the node at the returned address (masked with
 * PSX_TAG_ADDR_MASK), stores its two sub words in D_80137F98 and D_80137F9C, and loads the record's f1C and f20 from word 9 of the data each one points at. */
void func_80127190(StgRec *obj) {
    StgNode *n;
    s32 key = func_8003AC24(0x50000);
    u32 b;

    if (key == 0) {
        func_800319F4((u8 *)obj);
    } else {
        key = key & PSX_TAG_ADDR_MASK;
        obj->f08++;
        n = PS1_KUSEG_P(StgNode, key);
        D_80137F98 = n->sub[0];
        b = n->sub[1];
        obj->f1C = PS1_P(u32, n->sub[0])[9];
        D_80137F9C = b;
        obj->f20 = PS1_P(u32, n->sub[1])[9];
    }
}

/* Twice over (record words +0x1C and +0x20): takes the 8-word block that the word points at, adds 0x10001 to its words 0 and 1 and, when the first sum exceeds
 * 0xC0C0FEBF, resets them to 0xC080FE80 and 0xC0BFFEBF. The pair is then written to all four word pairs of the block. */
void func_80127224(StgRec *obj) {
    u8 *p;
    s32 i;
    u32 a;
    u32 b;
    u32 *temp;

    p = (u8 *)obj;
    i = 0;
    do {
        temp = PS1_P(u32, *(u32 *)(p + 0x1C));
        a = temp[0];
        b = temp[1];
        a += 0x10001;
        b += 0x10001;
        if (a > 0xC0C0FEBFU) {
            a = 0xC080FE80;
            b = 0xC0BFFEBF;
        }
        p += 4;
        i += 1;
        temp[0] = a;
        temp[1] = b;
        temp[2] = a;
        temp[3] = b;
        temp[4] = a;
        temp[5] = b;
        temp[6] = a;
        temp[7] = b;
    } while (i < 2);
}

/* Empty stage handler; returns without reading or changing state. */
void func_801272A0(StgRec *obj) {}

/* Empty stage handler; returns without reading or changing state. */
void func_801272A8(StgRec *obj) {}

extern u32 D_80137618[];

/* ObjCallR-style handler: calls the function that the table D_80137618 holds at the record's state byte f08, with the record as its argument. */
void func_801272B0(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;

    PS1_FN(StgFn, D_80137618[obj->f08])(obj);
}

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
 * (after the counter at +8 goes up by one) the table entry of the model at +0x14, whose words are filled with the colour pattern of kind +3 (0..3).
 * Slot 0 of the tile cube's seven-entry handler table D_80137618 (slots 1-4 wait, flatten, wait, restore; 5-6 no-ops). */
void Stg_tile_cube_init(StgRec *obj) {
    St05Cube *o = (St05Cube *)obj;

    o->f00 |= 6;
    func_8002F9C4((u8 *)o, (u8 *)o + 3);
    o->m[0] = 0x1000;
    o->m[1] = 0;
    o->m[2] = 0x1000;
    o->m[3] = 0;
    o->m[4] = 0x1000;
    RotMatrixY((s32)((u32)(s32)o->f0C << 10), (MATRIX *)o->m);
    o->f40 = 0x808080;
    o->f08 = o->f08 + 1;
    o->f44 = PS1_A(Model_table_entry(o->f14, 0x10000));
    switch (o->f03) {
    case 0:
        CUBE_W(o, 0x0, 0xB7D0B7E7);
        CUBE_W(o, 0x4, 0xA0D0A0E7);
        CUBE_W(o, 0xC, 0xA0FFA0E8);
        CUBE_W(o, 0x10, 0xB7FFB7E8);
        CUBE_W(o, 0x18, 0xCFD0CFE7);
        CUBE_W(o, 0x1C, 0xB8D0B8E7);
        CUBE_W(o, 0x24, 0xB8FFB8E8);
        CUBE_W(o, 0x28, 0xCFFFCFE8);
        break;
    case 1:
        CUBE_W(o, 0x0, 0xE7D0E7E7);
        CUBE_W(o, 0x4, 0xD0D0D0E7);
        CUBE_W(o, 0xC, 0xD0FFD0E8);
        CUBE_W(o, 0x10, 0xE7FFE7E8);
        CUBE_W(o, 0x18, 0xFFD0FFE7);
        CUBE_W(o, 0x1C, 0xE8D0E8E7);
        CUBE_W(o, 0x24, 0xE8FFE8E8);
        CUBE_W(o, 0x28, -0x18);
        break;
    case 2:
        CUBE_W(o, 0x0, 0xA7A0A7B7);
        CUBE_W(o, 0x4, 0x90A090B7);
        CUBE_W(o, 0xC, 0x90CF90B8);
        CUBE_W(o, 0x10, 0xA7CFA7B8);
        CUBE_W(o, 0x18, 0xBFA0BFB7);
        CUBE_W(o, 0x1C, 0xA8A0A8B7);
        CUBE_W(o, 0x24, 0xA8CFA8B8);
        CUBE_W(o, 0x28, 0xBFCFBFB8);
        break;
    case 3:
        CUBE_W(o, 0x0, 0x87D087E7);
        CUBE_W(o, 0x4, 0x70D070E7);
        CUBE_W(o, 0xC, 0x70FF70E8);
        CUBE_W(o, 0x10, 0x87FF87E8);
        CUBE_W(o, 0x18, 0x9FD09FE7);
        CUBE_W(o, 0x1C, 0x88D088E7);
        CUBE_W(o, 0x24, 0x88FF88E8);
        CUBE_W(o, 0x28, 0x9FFF9FE8);
        break;
    }
}

/* When the stage object's sector (Map_cell_tile of its position +0x38) is the player's (D_800B51C4) and scenario flag 0x7B1 is set: sets +0x0B to 0x18 and advances +0x08.
 * Slot 1 of the tile cube's handler table D_80137618: waits until the player stands on the cube's tile with event 0x7B1 set. */
void Stg_tile_cube_wait_event_set(StgRec *obj) {
    s32 a = Map_cell_tile((s16 *)&obj->f38);
    s32 b = Map_cell_tile(D_800B51C4);

    if (a == b && Sce_flag_test(0x7B1) != 0) {
        obj->f0B = 0x18;
        obj->f08 = obj->f08 + 1;
    }
}

extern u8 D_80137634[13];
extern u8 D_80137635[13];
extern u8 D_80137636[13];
extern u8 D_80137637[13];

/* Counts the byte at +0xB down to 0 (then the byte at +8 is advanced): the matrix at +0x18 is scaled on one axis by the count and turned about Y by the byte at +0xC, and the four
 * 12-byte table entries behind +0x44 have the colour bytes of the table at D_80137634 added.
 * Slot 2 of the tile cube's handler table D_80137618: flattens the cube over 24 frames (Y scale f0B/24) while shifting its colours. */
void Stg_tile_cube_flatten(StgRec *obj) {
    s32 i;
    s32 k; /* the byte offset into the tables, kept as its own counter beside i (stride 4 against 0xC) */
    /* unused frame slot shared with the sibling functions Stg_tile_cube_restore (in this unit): the same 48 B frame, registers saved at sp+40/44, unused local area sp+16..39 */
    s32 pad[4]; /* the frame is 0x10 larger than the locals need: unused local kept for the match */

    if (obj->f0B != 0) {
        obj->f0B--;
        /* matrix start written as five words, as the original: halfword stores (with the padding halfword) change 16 lines and the size */
        obj->f1C = 0;
        obj->f24 = 0;
        *(u32 *)&obj->pos.z = 0x1000; /* PS1-layout: matrix word at +0x18 */
        obj->f20 = 0x1000;
        obj->f28 = 0x1000;
        *(s16 *)&obj->f20 = (s32)((u32)obj->f0B << 0xC) / 24;
        RotMatrixY((s32)((u32)(s32)obj->f0C << 10), (MATRIX *)((u8 *)obj + 0x18)); /* PS1-layout */
        for (i = 0, k = 0; i < 4; i++, k += 4) {
            u8 *e = PS1_P(u8, *(u32 *)((u8 *)obj + 0x44)) + i * 0xC; /* PS1-layout: +0x44 holds the address of the model's table entry */

            e[1] += D_80137634[k]; /* PS1-layout */
            e[3] += D_80137635[k]; /* PS1-layout */
            e[5] += D_80137636[k]; /* PS1-layout */
            e[7] += D_80137637[k]; /* PS1-layout */
        }
        return;
    }
    obj->f08 = obj->f08 + 1;
}

/* Compares Map_cell_tile of the halfwords at +0x38 with Map_cell_tile(D_800B51C4); when they are equal and Sce_flag_test(0x7B1) is 0, clears f0B and adds 1 to f08.
 * Slot 3 of the tile cube's handler table D_80137618: waits until the player stands on the cube's tile with event 0x7B1 clear. */
void Stg_tile_cube_wait_event_clear(StgRec *obj) {
    s32 tile;

    tile = Map_cell_tile((s16 *)&obj->f38); /* PS1-layout */
    if ((tile == Map_cell_tile(D_800B51C4)) && (Sce_flag_test(0x7B1U) == 0)) {
        obj->f0B = 0;
        obj->f08 =  (obj->f08 + 1);
    }
}

/* Counts the byte at +0xB up to 0x18 (then the byte at +8 is set to 1): the matrix at +0x18 is scaled on one axis by the count and turned about Y by the byte at +0xC, and the four
 * 12-byte table entries behind +0x44 have the colour bytes of the table at D_80137634 taken off.
 * Slot 4 of the tile cube's handler table D_80137618: raises the cube back over 24 frames (the reverse of Stg_tile_cube_flatten), then slot 1 again. */
void Stg_tile_cube_restore(StgRec *obj) {
    s32 i;
    s32 k; /* the byte offset into the tables, kept as its own counter beside i (stride 4 against 0xC) */
    /* unused frame slot shared with the sibling functions Stg_tile_cube_flatten (in this unit): the same 48 B frame, registers saved at sp+40/44, unused local area sp+16..39 */
    s32 pad[4]; /* the frame is 0x10 larger than the locals need: unused local kept for the match */

    if (obj->f0B < 0x18U) {
        obj->f0B++;
        obj->f1C = 0;
        obj->f24 = 0;
        *(u32 *)&obj->pos.z = 0x1000; /* PS1-layout: matrix word at +0x18 */
        obj->f20 = 0x1000;
        obj->f28 = 0x1000;
        *(s16 *)&obj->f20 = (s32)((u32)obj->f0B << 0xC) / 24;
        RotMatrixY((s32)((u32)(s32)obj->f0C << 10), (MATRIX *)((u8 *)obj + 0x18)); /* PS1-layout */
        for (i = 0, k = 0; i < 4; i++, k += 4) {
            u8 *e = PS1_P(u8, *(u32 *)((u8 *)obj + 0x44)) + i * 0xC; /* PS1-layout: +0x44 holds the address of the model's table entry */

            e[1] -= D_80137634[k]; /* PS1-layout */
            e[3] -= D_80137635[k]; /* PS1-layout */
            e[5] -= D_80137636[k]; /* PS1-layout */
            e[7] -= D_80137637[k]; /* PS1-layout */
        }
        return;
    }
    obj->f08 = 1;
}

/* Empty stage handler; returns without reading or changing state. */
void func_801278C8(StgRec *obj) {}

/* Empty stage handler; returns without reading or changing state. */
void func_801278D0(StgRec *obj) {}

extern u32 D_80137644[];

/* Runs the state handler of a stage record: calls the function that the table D_80137644 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_801278D8(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_80137644[obj->f08])(obj);
}

/* Sets the matrix at +0x18 to identity (the words 0x18, 0x20, 0x28 = 0x1000, the rest 0), sets the mask 6 in f00, scales it by 0x200 on each axis, calls
 * func_8002F9C4(rec, NULL), sets the colour word f40 to 0x808080 and adds 1 to f08. */
void func_80127914(StgRec *obj) {
    VECTOR sc;

    *(u32 *)((u8 *)obj + 0x18) = 0x1000; /* PS1-layout */
    obj->f20 = 0x1000;
    obj->f28 = 0x1000;
    obj->f1C = 0;
    obj->f24 = 0;
    obj->f2C = 0;
    obj->f30 = 0;
    obj->f34 = 0;
    obj->f00 |= 6;
    sc.vz = 0x200;
    sc.vy = 0x200;
    sc.vx = 0x200;
    ScaleMatrix((MATRIX *)((u8 *)obj + 0x18), &sc); /* PS1-layout */
    func_8002F9C4((u8 *)obj, NULL);
    obj->f40 = 0x808080;
    obj->f08++;
}

void func_80051B68(u8 *, s32, s32, u32);

/* One-line wrapper: func_80051B68(rec, 7, 0, 0). */
void func_801279A8(StgRec *obj) {
    func_80051B68((u8 *)obj, 7, 0, 0);
}

extern u32 D_8013764C[];

/* Runs the state handler of a stage record: calls the function that the table D_8013764C holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_801279D0(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_8013764C[obj->f08])(obj);
}

extern u8 D_80137FA0[];
extern u16 D_80137FB0;
extern s32 D_80137FA4;
extern s32 D_80137FA8;

/* Waits for f0F (signed) to be not 0. Then sets the matrix at +0x18 to identity, sets the mask 6 in f00, stores 0x400 in D_80137FA0, D_80137FA4 and D_80137FA8
 * and scales the matrix by them, calls func_8002F9C4(rec, NULL), clears D_80137FB0, sets the colour word f40 to 0x808080, f0E to 0x10, f0F and f09 to 0, and adds 1 to f08. */
void func_80127A0C(StgRec *obj) {
    /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
    if ((s8)obj->f0F != 0) {
        *(u32 *)((u8 *)obj + 0x18) = 0x1000; /* PS1-layout */
        obj->f20 = 0x1000;
        obj->f28 = 0x1000;
        obj->f1C = 0;
        obj->f24 = 0;
        obj->f2C = 0;
        obj->f30 = 0;
        obj->f34 = 0;
        obj->f00 |= 6;
        /* matching form: the scale is stored z, y, x (forward order changes four lines) */
        D_80137FA8 = 0x400;
        D_80137FA4 = 0x400;
        *(s32 *)D_80137FA0 = 0x400;
        ScaleMatrix((MATRIX *)((u8 *)obj + 0x18), (VECTOR *)D_80137FA0); /* PS1-layout */
        func_8002F9C4((u8 *)obj, NULL);
        D_80137FB0 = 0;
        obj->f40 = 0x808080;
        obj->f0E = 0x10;
        obj->f0F = 0;
        obj->f09 = 0;
        obj->f08++;
    }
}

/* Switch on f09. 0: while f0E (signed) is not 0 counts it down and takes 0x40 off D_80137FB0, then sets f09 to 1. 1: when f0F is not 0 sets f09 to 2, f0E to 8 and
 * f0F to 0. 2: while f0E is not 0 counts it down and adds 0x80 to D_80137FB0, then adds 1 to f08. After the switch it rebuilds the matrix at +0x18 as identity,
 * turns it about X by (s16)D_80137FB0 (RotMatrixX) and scales it by the vector at D_80137FA0. */
void func_80127AD0(StgRec *obj) {
    MATRIX *matrix;
    /* NEEDED (formlint): local `first_countdown`: s8 -> s32: 17 differing lines, size 344 -> 340 B. */
    s8 first_countdown;
    /* NEEDED (formlint): local `second_countdown`: s8 -> s32: 16 differing lines, size 344 -> 340 B. */
    s8 second_countdown;
    /* NEEDED (formlint): local `state`: u8 -> u32: 17 differing lines, size 344 -> 324 B. */
    u8 state;

    state = obj->f09;
    switch (state) {
    case 0:
        first_countdown = (s8)obj->f0E;
        if (first_countdown != 0) {
            obj->f0E = (u8)(first_countdown - 1);
            D_80137FB0 -= 0x40;
        } else {
            obj->f09 = 1;
        }
        break;
    case 1:
        /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
        if ((s8)obj->f0F != 0) {
            obj->f09 = 2;
            obj->f0E = 8;
            obj->f0F = 0;
        }
        break;
    case 2:
        second_countdown = (s8)obj->f0E;
        if (second_countdown != 0) {
            obj->f0E = (u8)(second_countdown - 1);
            D_80137FB0 += 0x80;
        } else {
            obj->f08 = (u8)(obj->f08 + 1);
        }
        break;
    }
    matrix = (MATRIX *)((u8 *)obj + 0x18); /* PS1-layout */
    /* PS1-layout: record views use the explicit byte offsets below. */
    *(s32 *)((u8 *)obj + 0x18) = 0x1000;
    obj->f1C = 0;
    obj->f20 = 0x1000;
    obj->f24 = 0;
    obj->f28 = 0x1000;
    obj->f2C = 0;
    obj->f30 = 0;
    obj->f34 = 0;
    RotMatrixX((s32)(s16)D_80137FB0, matrix);
    ScaleMatrix(matrix, (VECTOR *)D_80137FA0);
}

/* Hands the record `rec` back to the 0x50-byte actor pool at D_800BF118: one call of func_80031A4C, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_80127C28(StgRec *rec) {
    func_80031A4C((u8 *)rec);
}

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
void func_80127C48(ObjHdr *h) {
    St05Fx *rec = (St05Fx *)h;
    StgPos p;

    func_80051B68((u8 *)rec, 7, 0, 0);
    PS1_FN(StgFn, D_80137658[rec->f08])((StgRec *)rec);
    p = rec->f38;
    p.y -= 0x50;
    func_800341BC((u8 *)&p, 0x64, 0, 0x8000, rec->f01, (u8 *)h + 0x48 /* PS1-layout: the handle word, a record member of the enclosing object */, 0x4000000, 0, 0x80);
    rec->f48 = 0;
}

/* The record func_80127D08 and Stg_award_a_init set up (PS1-layout, offsets in the comments): +0x18 is a MATRIX (rotation part 0x18..0x2C, translation 0x2C..0x34 zeroed here). */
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
#define ORB ((St05Orb *)obj)

/* Sets up the record: bit 1 and 2 of its first byte, the bank wrapper on +3, an identity matrix turned about Y by the low two bits of +3, the colour 0x808080 at +0x40, the
 * table at +0x10 and the counter +8 up by one; on stage 0x105 the flags 0x681.. of the owner in +0xD decide: the first calls func_80031A4C, the second turns bit 1 of +0xC on and
 * moves +3 on by 4, the third sets bit 0 of +0xC. */
void func_80127D08(StgRec *obj) {
    /* unused frame slot shared with the sibling functions func_801132AC, Stg_step_targeted_jump, Stg_award_a_give (in this unit): the same 48 B frame, registers saved at sp+32/36/40/44, unused local area sp+16..31 */
    s32 pad[4]; /* unused: the original keeps 16 bytes of locals here (frame 0x30) */
    s32 t;

    ORB->f00 |= 6;
    func_8002F9C4((u8 *)ORB, (u8 *)ORB + 3);
    ORB->m[0] = 0x1000;
    ORB->m[1] = 0;
    ORB->m[2] = 0x1000;
    ORB->m[3] = 0;
    ORB->m[4] = 0x1000;
    ORB->m[5] = 0;
    ORB->m[6] = 0;
    ORB->m[7] = 0;
    RotMatrixY((ORB->f03 & 3) << 10, (MATRIX *)ORB->m);
    ORB->f40 = 0x808080;
    ORB->f10 = PS1_A(D_80137674);
    ORB->f48 = 0;
    ORB->f4C = 0;
    ORB->f09 = 0;
    ORB->f0A = 0;
    ORB->f0C = 0;
    ORB->f0F = 0x28;
    ORB->f08 = ORB->f08 + 1;
    if (Game_stage == STAGE_AREA(STAGE_DOWNTOWN, 1)) {
        t = (s32)((u32)(s32)ORB->f0D << 2); /* the signed byte sign-extended, shifted unsigned (no left shift of a negative value) */
        if (Sce_flag_test(t + 0x681) != 0) {
            func_80031A4C((u8 *)ORB);
            return;
        }
        if (Sce_flag_test(t + 0x682) != 0) {
            ORB->f0C |= 2;
            ORB->f03 += 4;
            func_8002F9C4((u8 *)ORB, (u8 *)ORB + 3);
            return;
        }
        if (Sce_flag_test(t + 0x683) != 0) {
            ORB->f0C |= 1;
        }
    }
}

u8 Stg_player_in_reach(StgRec *, StgRec *);
s32 Stg_selected_react(StgRec *);

/* The word at +0x48 (the s16 pair f48/f4A read together; PS1-layout, taken from the whole record's bytes, not from the two-byte field). */
#define W48(r) (*(s32 *)((u8 *)(r) + 0x48))

/* A stage object's hit test: when Stg_player_in_reach reports the player (D_800B51B0) in reach, Stg_selected_react may advance the state (+8); then the word at +0x48 with bit 29 set
 * sets the mode +9 = 3 and +0xA = 0 and advances +8, and with bit 31 set (a negative word) the mode +9 = 3, +0xA = 0x1E, bit 3 of +0xC and advances +8. */
void func_80127E64(StgRec *obj) {
    if (Stg_player_in_reach(obj, (StgRec *)D_800B51B0) != 0) {
        if (Stg_selected_react(obj) != 0) {
            obj->f08 = obj->f08 + 1;
        }
        if ((W48(obj) & 0x20000000) != 0) {
            obj->f09 = 3;
            obj->state = 0;
            obj->f08 = obj->f08 + 1;
        }
    }
    if (W48(obj) < 0) {
        obj->f09 = 3;
        obj->state = 0x1E;
        obj->f0C |= 8;
        obj->f08++;
    }
}

extern u32 D_80137664[];

/* Runs the state handler of a stage record: calls the function that the table D_80137664 holds at the record's byte f09 (offset 0x09), with the record as its argument. */
void func_80127F1C(StgRec *obj) {
    PS1_FN(StgFn, D_80137664[obj->f09])(obj);
}

extern s32 D_8008CACC[];

/* Switch on the state byte. 0: sets f09 of the player work to 0x10, clears its byte +0xA and advances. 1: func_8005382C(0, D_8008CACC[f0B], -1) and advances.
 * 2: advances once the mask 0x08000000 of D_80098A58 is clear. 3: when func_8003A13C() returns 0 clears the player's f184, f09 and byte +0xA, sets f08 to 1,
 * f09 to 0 and the state to 0. After the switch, if the player's f09 is 0xB or 0xC it calls Moji_work_stop_all, clears the player's f184 and sets f08 to 1, f09 to 0 and the state to 0. */
void func_80127F58(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (obj->state) {
    case 0:
        pl->f09 = 0x10;
        *(u8 *)((u8 *)pl + 0xA) = 0; /* PS1-layout */
        obj->state = obj->state + 1;
        break;
    case 1:
        func_8005382C(0, D_8008CACC[obj->f0B], -1);
        obj->state = obj->state + 1;
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            obj->state = obj->state + 1;
        }
        break;
    case 3:
        if (func_8003A13C() == 0) {
            pl->f184 = 0;
            pl->f09 = 0;
            *(u8 *)((u8 *)pl + 0xA) = 0; /* PS1-layout */
            obj->f08 = 1;
            obj->f09 = 0;
            obj->state = 0;
        }
        break;
    }
    if ((u32)(pl->f09 - 0xB) < 2U) {
        Moji_work_stop_all();
        pl->f184 = 0;
        obj->f08 = 1;
        obj->f09 = 0;
        obj->state = 0;
    }
}

extern u32 D_8008CE08;
extern u32 D_8008CE00;
extern u32 D_8008CE04;
void func_80043340(s32, s32);
void Stg_flag_681_set(u8 arg0, u8 arg1);
extern u32 D_8008CE3C;
/* The same function as st08's func_8010D600 (identical asm: tools/families.py). */
void func_801280A8(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (obj->state) {
    case 0:
        pl->f09 = 0x10;
        *(u8 *)((u8 *)pl + 0xA) = 0; /* PS1-layout */
        obj->state++;
        break;
    case 1:
        func_8005382C(0, D_8008CACC[obj->f0B], -1);
        obj->state++;
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            /* NEEDED (formlint): mask `& 0xFF` removed (expression): 2 differing lines. */
            if (!(D_80098A58 & 0xFF)) {
                obj->state++;
            } else {
                obj->state = 0x14;
            }
        }
        break;
    case 3:
        if (func_8004327C(-0xA) < 0) {
            func_8005382C(0, D_8008CE08, -1);
            obj->state = 0x14;
        } else {
            Game_zenny_add(-0xA, 0, 0);
            obj->f0E = 0x10;
            obj->state++;
        }
        break;
    case 4:
        pl->f09 = 0x11;
        *(u8 *)((u8 *)pl + 0xA) = 0; /* PS1-layout */
        obj->state++;
        break;
    case 5:
        if (pl->fA7 < 0) {
            obj->f0E = 0x10;
            obj->state++;
        }
        break;
    case 6:
        if (*(s8 *)&obj->f0E == 0) {
            func_8001A050(0x13E, &obj->f38);
            obj->f0E = 0x10;
            obj->state++;
        } else {
            obj->f0E = *(s8 *)&obj->f0E - 1;
        }
        break;
    case 7:
        if (*(s8 *)&obj->f0E != 0) {
            obj->f0E = *(s8 *)&obj->f0E - 1;
        } else {
            func_8005382C(0, D_8008CE00, -1);
            obj->state++;
        }
        break;
    case 8:
        if (!(D_80098A58 & 0x08000000)) {
            pl->f09 = 0x14;
            *(u8 *)((u8 *)pl + 0xA) = 0; /* PS1-layout */
            func_8005382C(0, D_8008CE04, -1);
            func_8001A050(0x13F, &obj->f38);
            func_80043340(pl->fB0, 0);
            obj->f0C |= 1;
            Stg_flag_681_set((u8)obj->f0D, 2);
            obj->state++;
        }
        break;
    case 9:
        if (pl->fA7 < 0) {
            obj->state++;
        }
        break;
    case 10:
        if (!(D_80098A58 & 0x08000000)) {
            func_8005382C(0, D_8008CE3C, -1);
            pl->f09 = 0x13;
            *(u8 *)((u8 *)pl + 0xA) = 0; /* PS1-layout */
            obj->state++;
        }
        break;
    case 11:
        if (!(D_80098A58 & 0x08000000) && pl->fA7 < 0) {
            obj->state = 0x14;
        }
        break;
    case 12: case 13: case 14: case 15: case 16: case 17: case 18: case 19:
        break;
    case 20:
        if (!(D_80098A58 & 0x08000000)) {
            obj->state++;
        }
        break;
    case 21:
        if (func_8003A13C() == 0) {
            pl->f09 = 0;
            *(u8 *)((u8 *)pl + 0xA) = 0; /* PS1-layout */
            pl->f184 = 0;
            obj->f08 = 1;
            obj->f09 = 0;
            obj->state = 0;
        }
        break;
    }
    if ((u32)(pl->f09 - 0xB) < 2U) {
        Moji_work_stop_all();
        pl->f184 = 0;
        obj->f08 = 1;
        obj->f09 = 0;
        obj->state = 0;
    }
}

s32 func_8004324C(s8 *);
extern s16 D_80137680[4][2];
extern u32 D_8008CE0C;
void Stg_flags_220_advance(void);
/* The same function as st10's Stg_chance_event_step (identical asm: tools/families.py).
 * Slot 3 of the event object's four-entry handler table D_80137664. */
void Stg_chance_event_step(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    StgRec *p;
    u32 *m;
    StgPos *q;

    switch (obj->state) {
    case 0:
        pl->fBD |= 0x40;
        if (func_8004324C((s8 *)pl) == 0) {
            pl->f09 = 0x10;
            *(u8 *)((u8 *)pl + 0xA) = 0; /* PS1-layout */
            obj->state++;
        }
        break;
    case 1:
        if (obj->f0C & 2) {
            obj->state = 0x1E;
        } else if (rand() & 1) {
            Stg_flag_681_set(obj->f0D, 1);
            obj->state = 0x14;
            obj->f0C |= 2;
        } else {
            obj->f0E = 0x10;
            obj->state = 0xA;
        }
        break;
    case 10:
        /* NEEDED (formlint): cast `(s8)` removed (expression): 90 differing lines, size 1408 -> 1416 B. */
        if ((s8)obj->f0E == 0) {
            func_8001A050(0x13E, &obj->f38);
            obj->f0E = 0x10;
            obj->state++;
        } else {
            obj->f0E--;
        }
        break;
    case 11:
        /* NEEDED (formlint): cast `(s8)` removed (expression): 88 differing lines, size 1408 -> 1416 B. */
        if ((s8)obj->f0E != 0) {
            obj->f0E--;
        } else {
            func_8005382C(0, D_8008CE00, -1);
            obj->state++;
        }
        break;
    case 12:
        if (!(D_80098A58 & 0x08000000)) {
            pl->f09 = 0x14;
            *(u8 *)((u8 *)pl + 0xA) = 0; /* PS1-layout */
            func_8005382C(0, D_8008CE04, -1);
            func_8001A050(0x13F, &obj->f38);
            func_80043340(pl->fB0, 0);
            obj->state++;
        }
        break;
    case 13:
        if (pl->fA7 < 0) {
            obj->state++;
        }
        break;
    case 14:
        if (!(D_80098A58 & 0x08000000)) {
            func_8001E3F0(0);
            obj->state++;
        }
        break;
    case 15:
        if (!(D_80098A58 & 0x08000000)) {
            func_8005382C(0, D_8008CE3C, -1);
            pl->f09 = 0x13;
            *(u8 *)((u8 *)pl + 0xA) = 0; /* PS1-layout */
            obj->state++;
        }
        break;
    case 16:
        if (!(D_80098A58 & 0x08000000) && (pl->fA7 < 0)) {
            pl->f09 = 0x10;
            *(u8 *)((u8 *)pl + 0xA) = 0; /* PS1-layout */
            obj->state++;
        }
        break;
    case 17:
        if (!(D_80098A58 & 0x08000000) && (pl->fA7 < 0)) {
            obj->state = 0x28;
        }
        break;
    case 20:
        obj->f03 += 4;
        func_8002F9C4((u8 *)obj, &obj->f03);
        m = (u32 *)((u8 *)obj + 0x18); /* PS1-layout: the MATRIX at 0x18 is cleared with word stores, as the original does; matching form: named component stores (with the alignment halfword and the translation words) change 67 listing lines and grow the function from 1408 to 1428 bytes */
        m[0] = 0x1000;
        m[1] = 0;
        m[2] = 0x1000;
        m[3] = 0;
        m[4] = 0x1000;
        m[5] = 0;
        m[6] = 0;
        m[7] = 0;
        RotMatrixY((u32)(obj->f03 & 3) << 10, (MATRIX *)m);
        obj->f0B = 0;
        obj->state++;
        func_8001A050(0xA4, &obj->f38);
        break;
    case 21:
        p = (StgRec *)func_80031618();
        if (p != NULL) {
            p->f00 = 1;
            p->f02 = 0xB;
            p->f03 = 3;
            p->f0E = 0x14;
            p->f0C = 0;
            p->f0D = 0;
            p->f0F = 8;
            q = (StgPos *)((u8 *)p + 0x1C); /* PS1-layout */
            q->x = obj->f38.x + D_80137680[obj->f03 & 3][0];
            q->y = obj->f38.y - 0xC8;
            q->z = obj->f38.z;
            p->f09 = 4;
            obj->f0E = 2;
            obj->state++;
        }
        break;
    case 22:
        /* NEEDED (formlint): cast `(s8)` removed (expression): 91 differing lines, size 1408 -> 1416 B. */
        if ((s8)obj->f0E != 0) {
            obj->f0E--;
        } else if (obj->f0B < 8) {
            obj->state--;
            obj->f0B++;
        } else {
            obj->f0B = 0;
            obj->state++;
        }
        break;
    case 23:
        func_8005382C(0, D_8008CE0C, -1);
        obj->state++;
        break;
    case 24:
        if (!(D_80098A58 & 0x08000000)) {
            obj->state = 0x28;
        }
        break;
    case 30:
        p = (StgRec *)func_80031618();
        if (p != NULL) {
            p->f00 = 5;
            p->f02 = 0x80;
            p->f03 = 0x41;
            p->f38 = obj->f38;
            p->f38.y = obj->f38.y - 0x64;
            *(u32 *)((u8 *)obj + 0x44) = PS1_A(p); /* PS1-layout */
            obj->f00 &= 0xFD;
            if (!(obj->f0C & 8)) {
                Stg_flags_220_advance();
            }
            func_8001E3F0(1);
            obj->f0C |= 4;
            Stg_flag_681_set(obj->f0D, 0);
            obj->state++;
        }
        break;
    case 31:
        p = PS1_P(StgRec, *(u32 *)((u8 *)obj + 0x44)) /* PS1-layout */;
        /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
        if ((s8)p->f00 == 0) {
            obj->state = 0x28;
        }
        break;
    case 40:
        if (func_8003A13C() == 0) {
            if (!(obj->f0C & 8)) {
                pl->f09 = 0x10;
                *(u8 *)((u8 *)pl + 0xA) = 2; /* PS1-layout */
                pl->f184 = 0;
                pl->fBD &= 0xBF;
            }
            obj->state++;
        }
        break;
    case 41:
        obj->f08 = 1;
        obj->f09 = 0;
        obj->state = 0;
        if (obj->f0C & 4) {
            func_80031A4C((u8 *)obj);
        }
        break;
    }
    if ((u32)(pl->f09 - 0xB) < 2U) {
        Moji_work_stop_all();
        pl->f184 = 0;
        pl->fBD &= 0xBF;
        obj->f08 = 1;
        obj->f09 = 0;
        obj->state = 0;
        if (obj->f0C & 4) {
            func_80031A4C((u8 *)obj);
        }
    }
}

/* Is the player (arg1, a record with the same layout) within reach of the stage object obj's position (+0x38) in the direction its byte +3 gives (func_80031EF0, limits 0x1FF)? */
u8 Stg_player_in_reach(StgRec *obj, StgRec *pl) {
    return func_80031EF0((SVECTOR *)&obj->f38, ((obj->f03 << 10) - 0x400) & 0xC00, 0x1FF, (SVECTOR *)&pl->pos, pl->f56, 0x1FF);
}

/* Stg_selected_react: if obj (a stage record) is the player's current selection (D_800B5334 holds its address) it picks a reaction from the flag byte f0C and returns 1,
 * else it returns 0. Bit 1 of f0C gives f09 = 0 and f0B = 0xCB; otherwise bit 0 gives f09 = 1 and f0B = 0xCA; otherwise f09 = 2 and f0B = 0xCC. What f09 and the
 * 0xCA..0xCC values in f0B stand for is not known. */
s32 Stg_selected_react(StgRec *obj) {
    u8 cflags;
    s32 selected;

    /* codegen: the selection test goes through a local; written inline the compiler reuses the loaded address for the later field accesses */
    selected = D_800B5334 == PS1_A(obj);
    if (selected) {
        cflags = obj->f0C;
        if (cflags & 2) {
            obj->f09 = 0;
            obj->f0B = 0xCB;
        } else if (cflags & 1) {
            obj->f09 = 1;
            obj->f0B = 0xCA;
        } else {
            obj->f09 = 2;
            obj->f0B = 0xCC;
        }
        return 1;
    }
    return 0;
}

void func_8001E390(u32 arg0);

/* Scene flags 0x220 and 0x221 (func_8001DA8C sets a scene flag, func_8001DCD0 clears one). When both are set: clears both and calls func_8001E390(0x2E0). When only
 * 0x220 is set: clears 0x220 and sets 0x221. When 0x220 is clear: sets 0x220. */
void Stg_flags_220_advance(void) {
    if (Sce_flag_test(0x220U) != 0 && Sce_flag_test(0x221U) != 0) {
        func_8001DCD0(0x220U);
        func_8001DCD0(0x221U);
        func_8001E390(0x2E0);
        return;
    }
    if (Sce_flag_test(0x220U) != 0 || Sce_flag_test(0x221U) == 0) {
        if (Sce_flag_test(0x220U) != 0 && Sce_flag_test(0x221U) == 0) {
            func_8001DCD0(0x220U);
            func_8001DA8C(0x221U);
            return;
        }
    }
    func_8001DA8C(0x220U);
}

/* When Game_stage is 0x105: sets scene flag group * 4 + 0x681 + index (func_8001DA8C). */
void Stg_flag_681_set(u8 group, u8 index) {
    s32 t;
    if (Game_stage == STAGE_AREA(STAGE_DOWNTOWN, 1)) {
        t = group * 4 + 0x681;
        func_8001DA8C(t + index);
    }
}

extern u32 D_80137690[];

/* The per-frame step of the record whose state table starts Stg_award_a_init: runs the handler by f08.
 * Runs the state handler of a stage record: calls the function that the table D_80137690 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void Stg_award_a_run(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_80137690[obj->f08])(obj);
}

extern u8 D_801376B4[];

/* Sets up the record like func_80127D08 (bits 1 and 2 of the first byte, the bank wrapper on +3, the identity matrix turned about Y by +0xF, the colour 0x808080, the table at
 * +0x10, the counter +8 up by one), but first, when +3 is zero, moves the halfword +0x3E into the word +0x44 and clears it. */
void Stg_award_a_init(StgRec *obj) {
    /* unused frame slot shared with the sibling functions func_80113100, func_8011E334, Stg_throwable_launch (in this unit): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 pad[4]; /* unused: 16 bytes of locals in the original (frame 0x28) */
    s32 h;

    ORB->f00 |= 6;
    if (ORB->f03 == 0) {
        h = ORB->f3E;
        ORB->f3E = 0;
        ORB->f44 = h;
    }
    func_8002F9C4((u8 *)ORB, (u8 *)ORB + 3);
    ORB->m[0] = 0x1000;
    ORB->m[1] = 0;
    ORB->m[2] = 0x1000;
    ORB->m[3] = 0;
    ORB->m[4] = 0x1000;
    ORB->m[5] = 0;
    ORB->m[6] = 0;
    ORB->m[7] = 0;
    RotMatrixY((s32)((u32)(s32)ORB->f0F << 6), (MATRIX *)ORB->m);
    ORB->f40 = 0x808080;
    ORB->f10 = PS1_A(D_801376B4);
    ORB->f48 = 0;
    ORB->f4C = 0;
    ORB->f08 = ORB->f08 + 1;
}
#undef ORB

extern u32 D_8013769C[];

/* The twin of func_80127C48 for the stage object whose kind is the byte +3: runs the handler D_8013769C[+3], then, unless the kind is 2, func_80051B68(rec, 7, 0, 0) and starts the effect
 * func_800341BC at the record's +0x38 position lowered by 0x2D (a local copy), owner id +1, handle word +0x48, which it clears afterwards. */
void Stg_award_a_update(StgRec *obj) {
    StgPos p;

    /* NEEDED (formlint): reread `obj->f03` x2 cached in a new local of the field's own type: 22 differing lines,
     * size 208 -> 212 B. */
    PS1_FN(StgFn, D_8013769C[obj->f03])(obj);
    if (obj->f03 != 2) {
        func_80051B68((u8 *)obj, 7, 0, 0);
        p = obj->f38;
        p.y -= 0x2D;
        /* PS1-layout: record views use the explicit byte offsets below. */
        func_800341BC((u8 *)&p, 0x28, 0, 0x8000, obj->f01, (u8 *)obj + 0x48, 0x4000000, 0, 0x80);
        W48(obj) = 0;
    }
}

/* Allocates a record (func_80031618); when that works, sets its f00 to 5, f02 to 0x80 and f03 to 0x41, copies the position at +0x38 from this record with y lowered
 * by 0x28, and releases this record (func_80031A4C). */
void Stg_award_a_end(StgRec *obj) {
    StgRec *p = (StgRec *)func_80031618();

    if (p != 0) {
        p->f00 = 5;
        p->f02 = 0x80;
        p->f03 = 0x41;
        p->f38 = obj->f38;
        p->f38.y = obj->f38.y - 0x28;
        func_80031A4C((u8 *)obj);
    }
}

extern u32 D_801376A8[];

/* Kind 0 of award object A (slot 0 of the kind table Stg_award_a_update runs by +3): runs the state by f09 (Stg_award_a_wait, _give, _turn).
 * Runs the state handler of a stage record: calls the function that the table D_801376A8 holds at the record's byte f09 (offset 0x09), with the record as its argument. */
void Stg_award_a_state_run(StgRec *obj) {
    PS1_FN(StgFn, D_801376A8[obj->f09])(obj);
}

s32 Stg_award_a_ready(StgRec *arg0);
void Stg_award_a_part_spawn(StgRec *arg0);

/* A stage object's state 0 of its kind-8 table: the player's grab target (D_800B5334) being this object sets mode 1 and clears +0xA; otherwise the word at +0x48 with bit 29
 * set picks mode 2 when Stg_award_a_ready says so, else Stg_award_a_part_spawn and the effect 0x13D at the position (+0x38); a negative word sets mode 0 and advances +8. */
void Stg_award_a_wait(StgRec *obj) {
    s32 w;

    if (D_800B5334 == PS1_A(obj)) {
        obj->f09 = 1;
        obj->state = 0;
        return;
    }
    w = W48(obj);
    if ((w & 0x20000000) != 0) {
        /* NEEDED (formlint): cast `(u8)` removed: 6 differing lines, size 164 -> 160 B. */
        if ((u8)Stg_award_a_ready(obj) != 0) {
            obj->f09 = 2;
            return;
        }
        Stg_award_a_part_spawn(obj);
        func_8001A050(0x13D, &obj->f38);
        return;
    }
    if (w < 0) {
        obj->f09 = 0;
        obj->f08 = obj->f08 + 1;
    }
}

/* Switch on the state byte. 0: when func_80042238(player) is not 0, sets the player's kind to 3, f09 to 0, f448 to 0x30 and its word at +0xC to 0, and advances.
 * 1: if Stg_award_a_ready(rec) returns a nonzero low byte, acts on the signed f0D: 0 calls func_80063BC8(&f38, 2, 0, f0E); 1 does nothing; any other value with the mask
 * 0x80 calls func_8005C150(0, 1, n * 10 / 10, 0) with n = ((f0D & 0x7F) << 8) | f0E and sets scene flag f0C + 0x400; otherwise, when f0E (signed) is not -1, calls
 * func_8005C150(0, 0, f0E, 0) and sets the same flag, and when it is -1 calls func_8005C150(0, 2, 0, 0). A zero return from Stg_award_a_ready also calls
 * func_8005C150(0, 2, 0, 0). Then advances. 2: once the mask 0x08000000 of D_80098A58 is clear, calls func_80042314(player), clears its f184, sets the mask 2 in its
 * f00, and sets f09 and the state to 0. */
void Stg_award_a_give(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    /* NEEDED (formlint): local `v`: s8 -> s32: 25 differing lines, size 480 -> 476 B. */
    s8 v; /* signed byte as the original loads it; an s32 changes 25 lines (4 bytes shorter) */
    u32 n;
    u32 scaled;

    switch (obj->state) {
    case 0:
        if (func_80042238((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            pl->f448 = 0x30;
            STG_SET_BYTE_QUAD(pl->f0C, pl->f0D, pl->f0E, pl->f0F, 0, 0, 0, 0);
            obj->state = obj->state + 1;
        }
        break;
    case 1:
        /* the & 0xFF on the returned byte is kept: without it 11 lines change (4 bytes shorter) */
        /* NEEDED (formlint): mask `& 0xFF` removed: 11 differing lines, size 480 -> 476 B. */
        if (Stg_award_a_ready(obj) & 0xFF) {
            v = obj->f0D;
            if (v == 0) {
                /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
                func_80063BC8(PS1_A(&obj->f38), 2, 0, (s8)obj->f0E);
            } else if (v != 1) {
                if (v & 0x80) {
                    n = ((u32)(v & 0x7F) << 8) | obj->f0E;
                    scaled = n * 10; /* a separate statement: (n * 10) / 10 in one expression folds to n */
                    func_8005C150(0, 1, scaled / 10, 0);
                    func_8001DA8C((s8)obj->f0C + 0x400);
                /* NEEDED (formlint): cast `(s8)` removed (expression): 48 differing lines, size 480 -> 460 B. */
                } else if ((s8)obj->f0E != -1) {
                    func_8005C150(0, 0, obj->f0E, 0);
                    func_8001DA8C((s8)obj->f0C + 0x400);
                } else {
                    func_8005C150(0, 2, 0, 0);
                }
            }
        } else {
            func_8005C150(0, 2, 0, 0);
        }
        obj->state = obj->state + 1;
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            func_80042314((u8 *)pl);
            pl->f184 = 0;
            pl->f00 |= 2;
            obj->f09 = 0;
            obj->state = 0;
        }
        break;
    }
}

extern u16 D_801376C0[];


/* Steps a turning actor through sound, matrix rotation, event posting and reset states.
 * Reads the signed heading table D_801376C0 and scene flags; updates the record matrix
 * and heading bytes. The actor's game identity is unknown. */
void Stg_award_a_turn(StgRec *rec) {
    MATRIX *matrix;
    s32 table_index;

    switch (rec->state) {
    case 0:
        if (rec->f0D != 1) {
            func_8001A050(0x13C, &rec->f38);
        }
        rec->f0F = (rec->f0B + 0x10) & 0x3F;
        rec->state++;
    case 1:
        rec->state = rec->state + 1;
    case 2:
        /* NEEDED signed byte: removing the cast changes 1 line. */
        if ((s8)rec->f0F != rec->f0B) {
            *(u32 *)((u8 *)rec + 0x18) = 0x1000; /* PS1-layout */
            *(u32 *)((u8 *)rec + 0x1C) = 0; /* PS1-layout */
            *(u32 *)((u8 *)rec + 0x20) = 0x1000; /* PS1-layout */
            *(u32 *)((u8 *)rec + 0x24) = 0; /* PS1-layout */
            *(u32 *)((u8 *)rec + 0x28) = 0x1000; /* PS1-layout */
            *(u32 *)((u8 *)rec + 0x2C) = 0; /* PS1-layout */
            *(u32 *)((u8 *)rec + 0x30) = 0; /* PS1-layout */
            *(u32 *)((u8 *)rec + 0x34) = 0; /* PS1-layout */
            table_index = rec->f0B & 7;
            matrix = (MATRIX *)((u8 *)rec + 0x18); /* PS1-layout */
            /* NEEDED signed lh: removing the cast changes 8 lines, 420 -> 416 B. */
            RotMatrixZ((s16)D_801376C0[table_index] >> 2, matrix);
            RotMatrixY((u32)rec->f0B << 6, matrix);
            rec->f0B = (rec->f0B + 1) & 0x3F;
        } else if (rec->state == 2) {
            rec->state = rec->state + 1;
        }
        break;
    case 3:
        /* NEEDED signed sentinel: comparison/call casts cost 12/18 lines, 420 -> 408/428 B. */
        if (rec->f0D == 1 && (s8)rec->f0E != -1) {
            func_80063BC8((s32)PS1_A(&rec->f38), 2, 0, (s8)rec->f0E);
        }
        rec->state = rec->state + 1;
        break;
    case 4:
        if (!(D_80098A58 & 0x08000000)) {
            rec->f09 = 0;
            rec->state = 0;
            *(u32 *)((u8 *)rec + 0x48) = 0; /* PS1-layout */
        }
        break;
    }
}

/* Spawns a companion with func_80031734, copying the parent's f00/f02 and pose with y lowered by 0x50.
 * Links the companion to the parent, starts it at state 2 and advances the parent to state 1.
 * Calls func_8002F9C4 for both records and initializes the parent's matrix with its f0F Y rotation.
 * Nothing happens when no record is free. */
void Stg_award_a_part_spawn(StgRec *parent) {
    StgRec *child;

    child = (StgRec *)func_80031734();
    if (child != NULL) {
        /* Carry Q1: child may alias parent. The asm reads parent->f00 before the child
         * state store, and parent->f38.y before the child link/byte stores below. */
        child->f00 = parent->f00;
        child->f03 = 2;
        child->f02 = parent->f02;
        child->f38 = parent->f38;
        child->f38.y = parent->f38.y - 0x50;
        child->f09 = 0;
        child->f0B = 0;
        STG_SET_HALF_PAIR_WORD(child->f44, child->f46, PS1_A(parent));
        func_8002F9C4((u8 *)child, &child->f03);
        parent->f03 = 1;
        func_8002F9C4((u8 *)parent, &parent->f03);
        STG_SET_HALF_PAIR(parent->pos.z, parent->pos.w, 0x1000, 0); /* the matrix start: m[0][0] = 0x1000, m[0][1] = 0 */
        parent->f1C = 0;
        parent->f20 = 0x1000;
        parent->f24 = 0;
        parent->f28 = 0x1000;
        parent->f2C = 0;
        parent->f30 = 0;
        parent->f34 = 0;
        /* NEEDED (formlint): removing the signed-byte cast changes 1 instruction line. */
        RotMatrixY((s8)parent->f0F * 64, (MATRIX *)((u8 *)parent + 0x18)); /* PS1-layout: matrix view at +0x18 (8 words), libgte call */
        parent->f09 = 0;
    }
}

/* Builds the matrix at +0x18 as identity, turns it about Z by the entry (f0B & 7) of D_801376C0 (cast to s16) shifted right by 2 and then about Y by f0B times 64. */
void Stg_award_a_part_pose(StgRec *obj) {
    MATRIX *m;
    u32 k;

    k = obj->f0B & 7; /* read before the matrix stores, for the match */
    m = (MATRIX *)((u8 *)obj + 0x18); /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x18) = 0x1000; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x1C) = 0; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x20) = 0x1000; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x24) = 0; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x28) = 0x1000; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x2C) = 0; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x30) = 0; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x34) = 0; /* PS1-layout */
    /* NEEDED (formlint): cast `(s16)` removed (expression): 2 differing lines, size 140 -> 136 B. */
    RotMatrixZ((s16)D_801376C0[k] >> 2, m);
    RotMatrixY((s32)((u32)obj->f0B << 6), m);
}

void Stg_award_a_burst_spawn(StgRec *arg0);

/* Switch on f09 with fallthrough, the companion record child being the one whose address is the word at +0x44. 0: sets the word +0x4C to 0x200000, f09 to 1 and
 * the word +0x48 to f38.y << 16. 1: when the child's word +0xC masked with 0xFFFF00 is 0x100100 calls Stg_award_a_burst_spawn(child); adds 1 to f09. 2: takes
 * the word +0x4C off the word +0x48, stores its high half in f38.y and adds -0x40000 to +0x4C. If child f38.y - 0x50 is (signed) below the new f38.y the child gets
 * f03 0, f08 1, f09 0, words +0x48 and +0x4C 0, func_8002F9C4(child, child + 3) and an identity matrix at +0x18 rotated about X by 0, Y by f0B << 6 and Z by 0,
 * and this record is released (func_80031A4C). Otherwise this record gets an identity matrix at +0x18 turned about Z by the entry (child f0B & 7) of D_801376C0
 * (as s16) and about Y by the signed f0F times 64, and the child's f0B goes up by 1. */
void Stg_award_a_part_move(StgRec *obj) {
    StgRec *child = PS1_P(StgRec, *(u32 *)((u8 *)obj + 0x44)); /* PS1-layout: +0x44 holds the address of the companion record */
    MATRIX *cm; /* two matrix pointers (companion's and own) rather than one: one shared pointer takes another register */
    MATRIX *am;
    /* NEEDED (formlint): local `top`: u16 -> u32: 15 differing lines, size 504 -> 496 B. */
    /* NEEDED (formlint): local `top`: u16 -> s32: 15 differing lines, size 504 -> 496 B. */
    u16 top;
    /* NEEDED (formlint): local `lim`: s16 -> s32: 17 differing lines, size 504 -> 496 B. */
    s16 lim;

    switch (obj->f09) {
    case 0:
        *(s32 *)((u8 *)obj + 0x4C) = 0x200000; /* PS1-layout */
        obj->f09 = 1;
        *(s32 *)((u8 *)obj + 0x48) = (s32)((u32)(s32)obj->f38.y << 16); /* PS1-layout */
        /* fallthrough */
    case 1:
        if ((*(u32 *)((u8 *)child + 0xC) /* PS1-layout */ & 0xFFFF00) == 0x100100) {
            Stg_award_a_burst_spawn(child);
        }
        obj->f09 = obj->f09 + 1;
        /* fallthrough */
    case 2:
        lim = child->f38.y - 0x50; /* computed first and kept in a halfword local: written inline in the condition, the compare is scheduled after the stores */
        *(s32 *)((u8 *)obj + 0x48) = *(s32 *)((u8 *)obj + 0x48) - *(s32 *)((u8 *)obj + 0x4C); /* PS1-layout */
        top = obj->f4A; /* read once into a local: the original reuses the loaded register for the store and the compare */
        obj->f38.y = top;
        *(s32 *)((u8 *)obj + 0x4C) = *(s32 *)((u8 *)obj + 0x4C) + (s32)0xFFFC0000; /* PS1-layout */
        /* NEEDED (formlint): cast `(s16)` removed (expression): 15 differing lines, size 504 -> 496 B. */
        if (lim < (s16)top) {
            child->f03 = 0;
            child->f08 = 1;
            child->f09 = 0;
            *(s32 *)((u8 *)child + 0x48) = 0; /* PS1-layout */
            *(s32 *)((u8 *)child + 0x4C) = 0; /* PS1-layout */
            func_8002F9C4((u8 *)child, (u8 *)child + 3); /* PS1-layout */
            /* matching: the matrix is initialised word by word in this order (typed matrix entries change 26 listing lines and the size) */
            cm = (MATRIX *)((u8 *)child + 0x18); /* PS1-layout */
            *(u32 *)((u8 *)child + 0x18) = 0x1000; /* PS1-layout */
            *(u32 *)((u8 *)child + 0x1C) = 0; /* PS1-layout */
            *(u32 *)((u8 *)child + 0x20) = 0x1000; /* PS1-layout */
            *(u32 *)((u8 *)child + 0x24) = 0; /* PS1-layout */
            *(u32 *)((u8 *)child + 0x28) = 0x1000; /* PS1-layout */
            *(u32 *)((u8 *)child + 0x2C) = 0; /* PS1-layout */
            *(u32 *)((u8 *)child + 0x30) = 0; /* PS1-layout */
            *(u32 *)((u8 *)child + 0x34) = 0; /* PS1-layout */
            RotMatrixX(0, cm);
            RotMatrixY((s32)((u32)child->f0B << 6), cm);
            RotMatrixZ(0, cm);
            func_80031A4C((u8 *)obj);
            return;
        }
        /* matching: word-wise matrix initialisation as above (typed entries change 26 listing lines and the size) */
        *(u32 *)((u8 *)obj + 0x18) = 0x1000; /* PS1-layout */
        *(u32 *)((u8 *)obj + 0x1C) = 0; /* PS1-layout */
        *(u32 *)((u8 *)obj + 0x20) = 0x1000; /* PS1-layout */
        *(u32 *)((u8 *)obj + 0x24) = 0; /* PS1-layout */
        *(u32 *)((u8 *)obj + 0x28) = 0x1000; /* PS1-layout */
        *(u32 *)((u8 *)obj + 0x2C) = 0; /* PS1-layout */
        *(u32 *)((u8 *)obj + 0x30) = 0; /* PS1-layout */
        *(u32 *)((u8 *)obj + 0x34) = 0; /* PS1-layout */
        am = (MATRIX *)((u8 *)obj + 0x18); /* PS1-layout */
        /* NEEDED (formlint): cast `(s16)` removed (expression): 1 differing line. */
        RotMatrixZ((s16)D_801376C0[child->f0B & 7], am);
        RotMatrixY((s32)((u32)(s32)(*(s8 *)&obj->f0F) << 6), am);
        child->f0B += 1;
        return;
    }
}

s32 Sce_flag_test(u32 arg0);
/* Returns 1 when the word +0xC masked with 0xFFFF00 is not 0x100100, the word +0x44 is 0 or names a set scene flag (Sce_flag_test), scene flag f0C + 0x400
 * (f0C signed) is clear and the signed f0E is not -1; otherwise 0. */
s32 Stg_award_a_ready(StgRec *obj) {
    u32 scene_flag;

    scene_flag = *(u32 *)((u8 *)obj + 0x44) /* PS1-layout */;
    if ((*(u32 *)((u8 *)obj + 0xC) /* PS1-layout */ & 0xFFFF00) != 0x100100) {
        if (scene_flag == 0 || Sce_flag_test(scene_flag) != 0) {
            if (Sce_flag_test((s8)obj->f0C + 0x400) == 0) {
                /* NEEDED (formlint): cast `(s8)` removed (expression): 3 differing lines, size 136 -> 128 B. */
                if ((s8)obj->f0E != -1) {
                    return 1;
                }
            }
        }
    }
    return 0;
}

/* Three times (counter 0..2): allocates a record (func_80031418) and, when that works, sets f00 to 1, f02 to 0x10 and f04 to 1, copies the position at +0x38
 * of obj into its pos, sets f56 to the counter times 0x600 and loads the words f1C/f20/f24 with pos.x/y/z << 16. */
void Stg_award_a_burst_spawn(StgRec *obj) {
    s32 i;
    StgRec *fx;

    i = 0;
    do {
        fx = (StgRec *)func_80031418();
        if (fx != NULL) {
            fx->f00 = 1;
            fx->f02 = 0x10;
            fx->f04 = 1;
            fx->pos = obj->f38;
            /* NEEDED (formlint): mask `& 0xFF` removed (expression): 36 differing lines, size 200 -> 196 B. */
            fx->f56 = (i & 0xFF) * 0x600;
            fx->f1C = (s32)((u32)fx->pos.x << 16);
            fx->f20 = (s32)((u32)fx->pos.y << 16);
            fx->f24 = (s32)((u32)fx->pos.z << 16);
        }
        i += 1;
    /* NEEDED (formlint): mask `& 0xFF` removed (expression): 2 differing lines, size 200 -> 196 B. */
    } while ((u32) (i & 0xFF) < 3U);
}

extern u32 D_801376D0[];

/* Same shape as func_80127C48: the kind handler D_801376D0[+8], then the effect func_800341BC at the +0x38 position lowered by 0x2D (a local copy). */
void Stg_award_b_update(ObjHdr *h) {
    St05Fx *rec = (St05Fx *)h;
    StgPos p;

    func_80051B68((u8 *)rec, 7, 0, 0);
    PS1_FN(StgFn, D_801376D0[rec->f08])((StgRec *)rec);
    p = rec->f38;
    p.y -= 0x2D;
    func_800341BC((u8 *)&p, 0x32, 0, 0x8000, rec->f01, (u8 *)h + 0x48 /* PS1-layout: the handle word, a record member of the enclosing object */, 0x4000000, 0, 0x80);
    rec->f48 = 0;
}

extern u8 D_801376E0[];

/* Sets the mask 6 in f00, moves the word f38.w to the word +0x44 and clears it, calls func_8002F9C4(rec, &f03), sets an identity matrix at +0x18 turned about Y
 * by the signed f0F << 10, sets f40 to 0x808080 and f10 to the address of D_801376E0, clears the words +0x48 and +0x4C and adds 1 to f08. */
void Stg_award_b_init(StgRec *obj) {
    s32 scene_flag;
    u8 *r = (u8 *)obj;
    /* unused frame slot shared with the sibling functions func_80113100, func_8011E334, Stg_throwable_launch (in this unit): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 pad[4]; /* unused: keeps the original's 0x28-byte frame */

    obj->f00 |= 6;
    scene_flag = obj->f38.w;
    obj->f38.w = 0;
    *(s32 *)(r + 0x44) = scene_flag; /* PS1-layout */
    func_8002F9C4(r, &obj->f03);
    /* the matrix is initialised word by word (including the alignment halfword and translation words); component stores grow the function 164 -> 184 bytes */
    *(s32 *)(r + 0x18) = 0x1000; /* PS1-layout */
    *(s32 *)(r + 0x1C) = 0; /* PS1-layout */
    *(s32 *)(r + 0x20) = 0x1000; /* PS1-layout */
    *(s32 *)(r + 0x24) = 0; /* PS1-layout */
    *(s32 *)(r + 0x28) = 0x1000; /* PS1-layout */
    *(s32 *)(r + 0x2C) = 0; /* PS1-layout */
    *(s32 *)(r + 0x30) = 0; /* PS1-layout */
    *(s32 *)(r + 0x34) = 0; /* PS1-layout */
    RotMatrixY((s32)((u32)(s32)*(s8 *)&obj->f0F << 10), (MATRIX *)(r + 0x18)); /* PS1-layout */
    obj->f40 = 0x808080;
    obj->f10 = (s32)PS1_A(D_801376E0);
    *(s32 *)(r + 0x48) = 0; /* PS1-layout */
    *(s32 *)(r + 0x4C) = 0; /* PS1-layout */
    obj->f08 = obj->f08 + 1;
}

/* Adds 1 to f08 when D_800B5334 equals this record's address; then, if the word +0x48 is negative, sets f08 to 3. */
void Stg_award_b_wait(StgRec *obj) {
    if (D_800B5334 == PS1_A(obj)) {
        obj->f08 = obj->f08 + 1;
    }
    if (W48(obj) < 0) {
        obj->f08 = 3;
    }
}

s32 Stg_award_b_ready(StgRec *arg0);

/* Same steps as Stg_award_a_give, driven by f09 instead of the state byte and with Stg_award_b_ready as the check; the func_8005C150 calls take 1 as their first
 * argument, and the last step sets f08 to 1 and f09 to 0 once the mask 0x08000000 of D_80098A58 is clear (after func_80042314(player), the player's f184 cleared and
 * the mask 2 set in its f00). */
void Stg_award_b_give(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    /* NEEDED (formlint): local `v`: s8 -> s32: 25 differing lines, size 492 -> 488 B. */
    s8 v; /* signed byte as the original loads it; an s32 changes 25 lines (4 bytes shorter) */
    s32 n;
    s32 scaled;

    switch (obj->f09) {
    case 0:
        if (func_80042238((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            pl->f448 = 0x30;
            STG_SET_BYTE_QUAD(pl->f0C, pl->f0D, pl->f0E, pl->f0F, 0, 0, 0, 0);
            obj->f09 = obj->f09 + 1;
        }
        break;
    case 1:
        /* the & 0xFF on the returned byte is kept: without it 11 lines change (4 bytes shorter) */
        /* NEEDED (formlint): mask `& 0xFF` removed: 11 differing lines, size 492 -> 488 B. */
        if (Stg_award_b_ready(obj) & 0xFF) {
            v = obj->f0D;
            if (v == 0) {
                /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
                func_80063BC8(PS1_A(&obj->f38), 2, 0, (s8)obj->f0E);
            } else if (v != 1) {
                if (v & 0x80) {
                    n = ((u32)(v & 0x7F) << 8) | obj->f0E;
                    scaled = n * 10; /* a separate statement: (n * 10) / 10 in one expression folds to n */
                    func_8005C150(1, 1, scaled / 10, 0);
                    func_8001DA8C((s8)obj->f0C + 0x400);
                /* NEEDED (formlint): cast `(s8)` removed (expression): 51 differing lines, size 492 -> 472 B. */
                } else if ((s8)obj->f0E != -1) {
                    func_8005C150(1, 0, obj->f0E, 0);
                    func_8001DA8C((s8)obj->f0C + 0x400);
                } else {
                    func_8005C150(1, 2, 0, 0);
                }
            }
        } else {
            func_8005C150(1, 2, 0, 0);
        }
        obj->f09 = obj->f09 + 1;
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            func_80042314((u8 *)pl);
            pl->f184 = 0;
            pl->f00 |= 2;
            obj->f08 = 1;
            obj->f09 = 0;
        }
        break;
    }
}

/* Same body as Stg_award_a_end: allocates a record (func_80031618), sets its f00 to 5, f02 to 0x80, f03 to 0x41, copies the position at +0x38 with y lowered by 0x28
 * and releases this record (func_80031A4C). */
void Stg_award_b_end(StgRec *obj) {
    StgRec *p = (StgRec *)func_80031618();

    if (p != 0) {
        p->f00 = 5;
        p->f02 = 0x80;
        p->f03 = 0x41;
        p->f38 = obj->f38;
        p->f38.y = obj->f38.y - 0x28;
        func_80031A4C((u8 *)obj);
    }
}

/* Returns 1 when the word +0x44 is 0 or names a set scene flag (Sce_flag_test), scene flag f0C + 0x400 is clear and the signed f0E is not -1; otherwise 0. */
s32 Stg_award_b_ready(StgRec *obj) {
    u32 scene_flag = *(u32 *)((u8 *)obj + 0x44); /* PS1-layout */

    if (scene_flag == 0 || Sce_flag_test(scene_flag) != 0) {
        if (Sce_flag_test(obj->f0C + 0x400) == 0) {
            if (*(s8 *)&obj->f0E != -1) {
                return 1;
            }
        }
    }
    return 0;
}

extern u32 D_80137744[];

/* The per-frame step of the record whose state table starts Stg_stage_slots_create: runs the handler by f08.
 * Runs the state handler of a stage record: calls the function that the table D_80137744 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void Stg_stage_slots_run(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_80137744[obj->f08])(obj);
}

extern StgCountEnt D_801376EC[];
extern u32 D_80137FC8[];
/* The 32-slot record pool (0x10C bytes a slot) starting at D_8009CF88. */
extern u8 D_8009CF88[];
/* Creates record-pool slots for the stage and entry-point selection.
 * D_801376EC supplies each group count; D_80137FC8 holds the slots.
 * A nonzero entry point or unsupported stage releases this record.
 * The spawned objects have no established game name. */
void Stg_stage_slots_create(StgRec *rec) {
    s16 index; /* halfword loop index: widening it to s32 changes 51 lines and shrinks the function from 536 to 508 bytes; asm: `sll v0,s1,16; sra v0,v0,16` narrows the counter (s1/v0) that an addiu steps */
    StgRec *slot;
    /* Game_work (the byte array D_800C1B10) as a one-use pointer: the asm holds its
     * address from entry to the +0x51 entry-point read, no call between (11-02 ruling).
     * A direct D_800C1B10[0x51] read gives 532/536 B and 25 differing lines. */
    const s8 *game_work = D_800C1B10;

    switch (*(s8 *)&Game_stage) {
    case STAGE_DOWNTOWN:
        if (D_800C1B62[0] == 0) {
            rec->f03 = 0;
        } else if (D_800C1B62[0] == 1) {
            rec->f03 = 1;
        } else if (D_800C1B62[0] < 8) {
            rec->f03 = 2;
        } else {
            rec->f03 = 3;
        }
        break;
    case STAGE_CITY_HALL:
        if (D_800C1B62[0] == 0) {
            rec->f03 = 4;
        } else if (D_800C1B62[0] < 6) {
            rec->f03 = 5;
        } else if (D_800C1B62[0] < 8) {
            rec->f03 = 6;
        } else {
            rec->f03 = 7;
        }
        break;
    case STAGE_UPTOWN:
        if (D_800C1B62[0] < 8) {
            rec->f03 = 8;
        } else {
            rec->f03 = 9;
        }
        break;
    case STAGE_OLD_CITY:
        rec->f03 = 0xA;
        break;
    default:
        rec->f03 = 0xFF;
        break;
    }
    if (game_work[0x51] /* Game_work entry point */ != 0) {
        rec->f03 = 0xFF;
    }
    if (rec->f03 == 0xFF) {
        func_80031A4C((u8 *)rec);
        return;
    }
    for (index = 0; index < D_801376EC[rec->f03].count; index++) {
        slot = (StgRec *)func_80031518();
        if (slot == NULL) {
            continue;
        }
        slot->f00 = 5;
        slot->f02 = 4;
        slot->f0C = rec->f03;
        slot->f0D = index;
        *((u8 *)rec + 0x14 + index) = ((u32)PS1_A(slot) - (u32)PS1_A(D_8009CF88)) / 0x10C; /* PS1-layout */
        D_80137FC8[index] = PS1_A(slot);
    }
    rec->f08++;
}

void func_80129DD4(u8 *);
void func_80129E84(StgRec *);
void func_8012A778(StgRec *);

/* Calls func_80129DD4(rec), func_80129E84(rec) and func_8012A778(rec). */
void func_80129CE4(StgRec *obj) {
    func_80129DD4((u8 *)obj);
    func_80129E84(obj);
    func_8012A778(obj);
}


/* For each index below the count of the table entry D_801376EC[f03] calls func_800318D8 on the record whose address D_80137FC8[index] holds, then releases this record
 * (func_80031A4C). */
void func_80129D1C(StgRec *obj) {
    /* NEEDED (formlint): local `i`: s16 -> s32: 32 differing lines, size 176 -> 156 B. */
    s16 i; /* asm: `sll v0,v0,16; sra v0,v0,16` narrows the counter (v0/v0) that an addiu steps */

    for (i = 0; i < D_801376EC[((u8 *)obj)[3] /* PS1-layout: record header byte 3 */].count; i++) {
        func_800318D8(PS1_P(u8, D_80137FC8[i]));
    }
    func_80031A4C((u8 *)obj);
}

/* Empty stage handler; returns without reading or changing state. */
void func_80129DCC(StgRec *obj) {}

extern u8 D_80138008[];

/* For each index below the count of D_801376EC[byte 3], unpacks the bytes of the words at +0x14 into D_80138008[index] (the low byte of word index >> 2 shifted right by
 * (index & 3) * 8). */
void func_80129DD4(u8 *record_bytes) {
    /* NEEDED (formlint): local `i`: s16 -> s32: 31 differing lines, size 176 -> 144 B. */
    s16 i; /* asm: `sll v1,a1,16; sra v1,v1,16` narrows the counter (a1/v1) that an addiu steps */
    u32 word;

    word = 0;
    for (i = 0; i < D_801376EC[record_bytes[3] /* PS1-layout: record header byte 3 */].count; i++) {
        if ((i & 3) == 0) {
            word = ((u32 *)(record_bytes + 0x14))[i >> 2]; /* PS1-layout */
            D_80138008[i] = word;
        } else {
            D_80138008[i] = word >> ((i & 3) * 8);
        }
    }
}

/* The flag byte and the timer halfword of the sub-record at 0xCC (PS1-layout: StgRec 0xDB and 0xE8). */
typedef struct {
    u8 pad00[0xF];
    u8 f0F;         /* 0x0F (StgRec fDB) */
    u8 pad10[0xC];
    s16 f1C;        /* 0x1C (StgRec fE8) */
} StgSubCCTimer;
PS1_LAYOUT(StgSubCCTimer, 0x1E);
void Stg_route_check_separation(StgRec *, StgRec *);
s16 func_8012A3A8(StgRec *, StgRec *);
/* The same function as st06's func_8011A2B4 (identical asm: tools/families.py). */
void func_80129E84(StgRec *obj) {
    StgRec *r;
    StgSubCCTimer *sub;
    /* NEEDED (formlint): local `j`: s16 -> s32: 63 differing lines, size 744 -> 712 B. */
    s16 j;   /* narrow loop index kept: widening it to s32 changes 54 lines and shrinks the function from 744 to 712 bytes; asm: `sll v0,s6,16; sra a0,v0,16` narrows the counter (s6/a0) that an addiu steps */
    /* NEEDED (formlint): local `hit`: s16 -> s32: 35 differing lines, size 744 -> 740 B. */
    s16 hit; /* narrow result kept: s32 changes 33 lines and shrinks the function from 744 to 740 bytes */
    /* NEEDED (formlint): local `i`: s16 -> s32: 76 differing lines, size 744 -> 704 B. */
    s16 i;   /* narrow loop index kept: s32 changes 60 lines and shrinks the function from 744 to 704 bytes; asm: `sll v0,s6,16; sra a0,v0,16` narrows the counter (s6/a0) that an addiu steps */

    hit = 0;
    for (i = 0; i < D_801376EC[obj->f03].count; i++) {
        r = (StgRec *)(D_8009CF88 + D_80138008[i] * 0x10C); /* PS1-layout: 0x10C-byte slots */
        r->fDB &= 0xF9;
        sub = (StgSubCCTimer *)((u8 *)r + 0xCC); /* PS1-layout */
        for (j = 0; j < D_801376EC[obj->f03].count; j++) {
            if (i != j) {
                Stg_route_check_separation(r, (StgRec *)(D_8009CF88 + D_80138008[j] * 0x10C)); /* PS1-layout */
            }
        }
        if (sub->f0F & 0x20) {
            if ((sub->f0F & 0x50) == 0x50) {
                if (sub->f1C > 0) {
                    sub->f1C--;
                    continue;
                }
                sub->f0F &= 0xEF;
                sub->f1C = 0xF;
            }
            for (j = 0; j < D_801376EC[obj->f03].count; j++) {
                if (i != j) {
                    hit = func_8012A3A8(r, (StgRec *)(D_8009CF88 + D_80138008[j] * 0x10C)); /* PS1-layout */
                    if (hit == 0) {
                        break;
                    }
                }
            }
            if (hit != 0) {
                sub->f1C = (u16)sub->f1C + 1;
                if (sub->f1C >= 0x10) {
                    sub->f1C = 0;
                    if (!(sub->f0F & 0x40)) {
                        sub->f0F |= 1;
                    }
                    sub->f0F &= 0xCF;
                }
            } else {
                sub->f1C = 0;
            }
        }
    }
}

/* Compares route actors on the same axis cell using signed separation.
 * A nearer accepted actor can lower the target speed and sets mask 0x02;
 * separation below 0x3C0 sets mask 0x04 and a zero target speed. Saves the accepted distance. */
#ifdef NON_MATCHING
void Stg_route_check_separation(StgRec *obj, StgRec *other) {
    StgSubCC *cell = (StgSubCC *)((u8 *)obj + 0xCC); /* PS1-layout */
    StgSubCC *other_cell = (StgSubCC *)((u8 *)other + 0xCC); /* PS1-layout */
    u16 directions; /* four flag bytes combine to at most 0x3FFF */
    s16 obj_axis_cell;
    s16 other_axis_cell;
    s32 distance_limit;
    s32 signed_distance;
    s32 speed_delta;
    s16 narrow_distance;

    directions = obj->fD9 | (obj->fD8 << 2) | (other->fD9 << 4) | (other->fD8 << 6);
    if (directions & 1) {
        obj_axis_cell = (obj->pos.z >> 9) + 0x40;
        other_axis_cell = (other->pos.z >> 9) + 0x40;
        if (obj->f09 == 2 && (directions & 0xC) == 8) {
            obj_axis_cell += 1;
        }
        if (other->f09 == 2 && ((directions & 0x30) == 0 || (directions & 0xF3) == 0xB3 || (directions & 0xF3) == 0x91)) {
            other_axis_cell += 1;
        }
    } else {
        obj_axis_cell = (obj->pos.x >> 9) + 0x40;
        other_axis_cell = (other->pos.x >> 9) + 0x40;
        if (obj->f09 == 2 && (directions & 0xC) == 0xC) {
            obj_axis_cell += 1;
        }
        if (other->f09 == 2 && ((directions & 0x30) == 0x10 || (directions & 0xF3) == 0xE2 || (directions & 0xF3) == 0xC0)) {
            other_axis_cell += 1;
        }
    }
    if (obj_axis_cell != other_axis_cell) {
        return;
    }
    speed_delta = obj->f44 - other->f44;
    distance_limit = (speed_delta * ((speed_delta >> 4) + 6)) >> 4;
    if (obj->f44 > 0x100 || obj->f44 == 0) {
        distance_limit += 0x600;
    } else {
        distance_limit += 0x400;
    }
    if (directions & 1) {
        narrow_distance = signed_distance = ((directions & 3) - 2) * (other->pos.x - obj->pos.x);
    } else {
        narrow_distance = signed_distance = ((directions & 3) - 1) * (other->pos.z - obj->pos.z);
    }
    if (narrow_distance < 0 || narrow_distance >= distance_limit || narrow_distance >= cell->f14) {
        return;
    }
    if (obj->f44 > other_cell->f10) {
        cell->f10 = other_cell->f10;
    }
    cell->f0F |= 2;
    if (narrow_distance < 0x3C0) {
        cell->f0F |= 4;
        cell->f10 = 0;
    }
    cell->f14 = signed_distance;
}
#else
INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text_8011A194", Stg_route_check_separation);
#endif

/* Four halfwords of a box (PS1-layout, 8 bytes). */
typedef struct {
    s16 w0, w1, w2, w3;
} StgBox;
PS1_LAYOUT(StgBox, 8);

s16 func_8012A5E0(StgBox *arg0, s16 arg1, s16 arg2, s16 arg3);

/* Whether the move of the stage record `a` (heading `fD9`) stays inside the cells the record `b` allows: a four-halfword box of `a`'s cell and
 * `b`'s cell is tested by func_8012A5E0 once per flag bit of the cell's table entry (`f`); returns 0 as soon as one test fails. */
s16 func_8012A3A8(StgRec *a, StgRec *b) {
    StgBox box;
    StgSubCC *sub = (StgSubCC *)((u8 *)a + 0xCC); /* PS1-layout */
    s16 d; /* s16 needed: s32 is 17 differing lines, 568 -> 564 B */
    u32 f;
    s32 ok;
    s32 cx;
    s32 cz;

    d = a->fD9;
    cx = (a->pos.x >> 9) + 0x40;
    if (d == 3) {
        box.w0 = cx + 1;
    } else {
        box.w0 = cx;
    }
    cz = (a->pos.z >> 9) + 0x40;
    if (d == 2) {
        box.w1 = cz + 1;
    } else {
        box.w1 = cz;
    }
    box.w2 = (b->pos.x >> 9) + 0x40;
    box.w3 = (b->pos.z >> 9) + 0x40;
    f = PS1_P(u8, sub->f00 + sub->f0E * 8)[3]; /* PS1-layout */
    ok = 1;
    if ((!(f & 1) || func_8012A5E0(&box, d, 1, 0x10) != 0)
        && (!(f & 0x10) || func_8012A5E0(&box, (d + 2) & 3, -1, 0x10) != 0)
        && (!(f & 2) || func_8012A5E0(&box, d, 2, 0x10) != 0)
        && (!(f & 0x20) || func_8012A5E0(&box, (d + 2) & 3, -2, 0x10) != 0)
        && (!(f & 4) || func_8012A5E0(&box, d, 3, 0x10) != 0)
        && (!(f & 0x40) || func_8012A5E0(&box, (d + 2) & 3, -3, 0x10) != 0)
        && (!(f & 8) || func_8012A5E0(&box, (d + 3) & 3, -1, 0x10) != 0)) {
        if ((f & 0x80) && func_8012A5E0(&box, (d + 3) & 3, 0, 6) == 0) {
            ok = 0;
        }
    } else {
        ok = 0;
    }
    return ok;
}

/* A test on the four halfwords of `box`, one arrangement per side `direction` (0..3): returns 0 when one pair differs by `forward_gap` and the other coordinate lies
 * in the span `side_gap` wide, else 1. The result and every local are s16 (the callers sign-extend the result); the figures of an s32 local are on its line. */
s16 func_8012A5E0(StgBox *box, s16 direction, s16 forward_gap, s16 side_gap) {
    /* NEEDED (formlint): local `w0`: s16 -> s32: 43 differing lines, size 408 -> 384 B. */
    s16 w0 = box->w0; /* s32 here: 43 differing lines, 408 -> 384 B (the sign extensions fold away) */
    /* NEEDED (formlint): local `w1`: s16 -> s32: 44 differing lines, size 408 -> 384 B. */
    s16 w1 = box->w1; /* s32: 44 lines, 384 B */
    /* NEEDED (formlint): local `w2`: s16 -> s32: 41 differing lines, size 408 -> 376 B. */
    s16 w2 = box->w2; /* s32: 41 lines, 376 B */
    /* NEEDED (formlint): local `w3`: s16 -> s32: 40 differing lines, size 408 -> 376 B. */
    s16 w3 = box->w3; /* s32: 40 lines, 376 B */
    /* NEEDED (formlint): local `res`: s16 -> s32: 9 differing lines, size 408 -> 404 B. */
    s16 res = 1; /* s32: 9 lines, 404 B (the constant 1 is shared with the switch compare) */
    /* NEEDED (formlint): local `lo`: s16 -> s32: 17 differing lines. */
    s16 lo; /* s32: 17 lines (lo and hi swap registers) */
    /* NEEDED (formlint): local `hi`: s16 -> s32: 7 differing lines. */
    s16 hi; /* s32: 7 lines */

    switch (direction) {
    case 0:
        if (w3 == w1 - forward_gap) {
            lo = w2;
            hi = w0;
            if (lo >= hi - side_gap && hi + 1 >= lo) {
                res = 0;
            }
        }
        break;
    case 1:
        if (w2 == w0 - forward_gap) {
            lo = w3;
            if (lo >= w1 - 1 && w1 + side_gap >= lo) {
                res = 0;
            }
        }
        break;
    case 2:
        if (w3 == w1 + forward_gap) {
            lo = w2;
            if (lo >= w0 - 1 && w0 + side_gap >= lo) {
                res = 0;
            }
        }
        break;
    case 3:
        if (w2 == w0 + forward_gap) {
            lo = w3;
            hi = w1;
            if (lo >= hi - side_gap && hi + 1 >= lo) {
                res = 0;
            }
        }
        break;
    }
    return res;
}


void func_8012A83C(StgRec *);

/* For each index below the count of the table entry D_801376EC[f03], calls func_8012A83C on the record at D_8009CF88 + D_80138008[index] * 0x10C. */
void func_8012A778(StgRec *obj) {
    /* NEEDED (formlint): local `i`: s16 -> s32: 27 differing lines, size 196 -> 180 B. */
    s16 i; /* asm: `sll v0,s0,16; sra v0,v0,16` narrows the counter (s0/v0) that an addiu steps */

    for (i = 0; i < D_801376EC[obj->f03].count; i++) {
        func_8012A83C((StgRec *)(D_8009CF88 + D_80138008[i] * 0x10C /* PS1-layout */));
    }
}

/* Reads the byte 2 of the 8-byte entry fDA of the table at fCC (a). Returns at once if the mask 0x20 of fDB is set. If the mask 0x10 of fDB is set: clears fDC and,
 * when f44 is 0, either sets the masks 0x60 in fDB (mask 0x80 of a set; the halfword fE8 becomes 0xF, 0x1E or 0xF0 for a & 0xE0 equal to 0x80, 0xA0 or anything else) or
 * sets the mask 0x20 in fDB (mask 0x80 clear), then clears f4C. If the mask 0x10 is clear and the mask 2 of fDB is clear, sets fDC to 0x140 when the mask 1 of fDB is set,
 * else to the byte 2 of the 8-byte entry f0D of the table at fD0, shifted left by 4. */
void func_8012A83C(StgRec *obj) {
    u8 a = PS1_P(u8, obj->fCC + obj->fDA * 8)[2]; /* PS1-layout */
    u8 f = obj->fDB;
    u32 m = a & 0xE0;

    if (f & 0x20) {
        return;
    }
    if (f & 0x10) {
        obj->fDC = 0;
        if (obj->f44 != 0) {
            return;
        }
        if (a & 0x80) {
            obj->fDB |= 0x60;
            /* NEEDED (formlint): cast `(u8)` removed (expression): 3 differing lines. */
            if ((u8) m == 0x80) {
                *(s16 *)&obj->fE8 = 0xF;
            /* NEEDED (formlint): cast `(u8)` removed (expression): 3 differing lines. */
            } else if ((u8) m == 0xA0) {
                *(s16 *)&obj->fE8 = 0x1E;
            } else {
                *(s16 *)&obj->fE8 = 0xF0;
            }
        } else {
            obj->fDB |= 0x20;
        }
        obj->f4C = 0;
    } else if (!(f & 2)) {
        s32 v;

        if (f & 1) {
            v = 0x140;
        } else {
            v = PS1_P(u8, obj->fD0 + obj->f0D * 8)[2] << 4; /* PS1-layout */
        }
        obj->fDC = v;
    }
}

extern u32 D_80137754[];

/* Calls the handler that D_80137754 holds at f08 with the record, then clears the word at f48. */
void func_8012A920(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    PS1_FN(StgFn, D_80137754[rec->f08])(rec);
    STG_SET_HALF_PAIR(rec->f48, rec->f4A, 0, 0);
}

extern u8 D_80137760[];

/* Sets the mask 6 in f00, calls func_8002F9C4(rec, NULL) and builds the matrix at +0x18 (entries 0x1000 at +0x18, f20 and f28, zeros in f1C, f24, f2C, f30 and f34)
 * scaled by 0x400 on each axis (ScaleMatrix). Sets f38.y to func_80048EA4(&f38, NULL, 0, f01) - 0xA, f40 to 0x808080 and f10 to the address of D_80137760, clears the words
 * +0x48 and +0x4C and f09, and adds 1 to f08. */
void func_8012A96C(StgRec *obj) {
    VECTOR sc;
    s32 h;

    obj->f00 |= 6;
    func_8002F9C4((u8 *)obj, NULL);
    *(u32 *)((u8 *)obj + 0x18) = 0x1000; /* PS1-layout */
    obj->f20 = 0x1000;
    obj->f28 = 0x1000;
    obj->f1C = 0;
    obj->f24 = 0;
    obj->f2C = 0;
    obj->f30 = 0;
    obj->f34 = 0;
    /* matching form: the scale is stored z, y, x (forward order swaps two stack-store offsets) */
    sc.vz = 0x400;
    sc.vy = 0x400;
    sc.vx = 0x400;
    ScaleMatrix((MATRIX *)((u8 *)obj + 0x18), &sc); /* PS1-layout */
    h = func_80048EA4((u8 *)obj + 0x38 /* PS1-layout */, NULL, 0, obj->f01);
    obj->f40 = 0x808080;
    obj->f38.y = h - 0xA;
    obj->f10 = PS1_A(D_80137760);
    *(u32 *)((u8 *)obj + 0x48) = 0; /* PS1-layout: f48 and f4A together */
    *(u32 *)((u8 *)obj + 0x4C) = 0; /* PS1-layout: f4C and f4E together */
    obj->f09 = 0;
    obj->f08++;
}


/* If scene flag 0x670 is clear: counts f0D down when it is not 0; otherwise, when f0C is 0, clears f09, adds 1 to f08, sets scene flag 0x670 (func_8001DA8C) and returns, else
 * decrements f0C and reloads f0D with 0x3C. Then, if the record named by the player's f184 is this record, sets f09 to 0xA, adds 1 to f08, sets scene flag 0x670 and returns.
 * Otherwise calls func_800341BC(&f38, 0x28, 0, 0x8000, f01, &f48, 0x04000000, 0, 0x80). */
void func_8012AA30(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    if (Sce_flag_test(0x670) == 0) {
        if (obj->f0D != 0) {
            obj->f0D = obj->f0D - 1;
        } else if (obj->f0C == 0) {
            obj->f09 = 0;
            obj->f08 += 1;
            func_8001DA8C(0x670);
            return;
        } else {
            obj->f0C = obj->f0C - 1;
            obj->f0D = 0x3C;
        }
    }
    if (PS1_P(StgRec, pl->f184) == obj) {
        obj->f09 = 0xA;
        obj->f08 += 1;
        func_8001DA8C(0x670);
        return;
    }
    /* PS1-layout: record views use the explicit byte offsets below. */
    func_800341BC((u8 *)obj + 0x38, 0x28, 0, 0x8000, obj->f01, (u8 *)obj + 0x48, 0x04000000, 0, 0x80);
}
