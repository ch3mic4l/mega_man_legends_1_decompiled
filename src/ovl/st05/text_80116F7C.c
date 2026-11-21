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
s32 func_801171D0(StgRec *);
extern u8 D_800987B5;

void func_80117130(StgRec *rec);
s32 func_80117300(void);

/* Switch on f08. Case 0: func_80117130(rec), f08++. Case 1: f08++ when func_801171D0(rec) is
 * nonzero. Case 2: turns f56 toward the player (f56 = (f56 + func_80031BEC(&pos, &pl->pos, f56,
 * f64)) & 0xFFF); when the turn is 0 as an s16 and func_8003A13C() is 0: func_80063BC8(&pos, 3,
 * 0, func_80117300()), func_800322A8(rec, 8, 0), f09 = 0, f08++. Case 3: when D_800987B0[0] is
 * 0: Camera_move_end_scene_restore(); when D_800987B5 is 0x48 also func_8001DCD0(0x546),
 * func_8001DCD0(0x235), func_8001DA8C(0x213), f08 = 0xA; then f08++. Case 4: when
 * func_8003A13C() is 0: pl->fBD &= 0xBF, pl->f00 |= 2, f08 = 1. Always ends with
 * func_80051B68(rec, 1, -1, 0). */
void func_80116F7C(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 turn;

    switch (obj->f08) {
    case 0:
        func_80117130(obj);
        obj->f08 = obj->f08 + 1;
        break;
    case 1:
        if (func_801171D0(obj) != 0) {
            obj->f08 = obj->f08 + 1;
        }
        break;
    case 2:
        turn = func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, obj->f64);
        obj->f56 = (obj->f56 + turn) & 0xFFF;
        /* NEEDED (formlint): cast `(s16)` removed (expression): 12 differing lines, size 436 -> 432 B. */
        if ((s16)turn == 0) {
            if (func_8003A13C() == 0) {
                func_80063BC8((s32)PS1_A(&obj->pos), 3, 0, func_80117300());
                func_800322A8((u8 *)obj, 8, 0);
                obj->f09 = 0;
                obj->f08 = obj->f08 + 1;
            }
        }
        break;
    case 3:
        if (D_800987B0[0] == 0) {
            Camera_move_end_scene_restore();
            if (D_800987B5 == 0x48) {
                func_8001DCD0(0x546U);
                func_8001DCD0(0x235U);
                func_8001DA8C(0x213U);
                obj->f08 = 0xA;
            }
            obj->f08 = obj->f08 + 1;
        }
        break;
    case 4:
        if (func_8003A13C() == 0) {
            pl->fBD = pl->fBD & 0xBF;
            pl->f00 |= 2;
            obj->f08 = 1;
        }
        break;
    }
    func_80051B68((u8 *)obj, 1, -1, 0U);
}

extern s32 D_80131824[3];

/* Step 0 of func_80116F7C: marks the record live (f00 mask 0x02), f64 = 0x80, scale 0x1D7 and colour 0x4210, puts it on
 * the ground (func_80048E6C: pos.y and the 16.16 f20), clears f6E/fB0/fB2/f78, f10 = &D_80131824, starts animation 0
 * (func_800322A8) and sets f09 = 0. */
void func_80117130(StgRec *rec) {
    s32 ground_y;

    rec->f64 = 0x80;
    rec->f00 |= 2;
    func_8002F9C4((u8 *)rec, 0);
    rec->f158 = 0x1D701D7;
    STG_SET_SCALEZ_COLOUR(rec, 0x1D7, 0);
    rec->f15E = 0x4210;
    rec->f78 = 0;
    ground_y = func_80048E6C((u8 *)rec);
    rec->pos.y = ground_y;
    rec->f20 = (s32)((u32)ground_y << 16);
    rec->f6E = 0;
    rec->fB0 = 0;
    rec->fB2 = 0;
    rec->f10 = (s32)PS1_A(D_80131824);
    func_800322A8((u8 *)rec, 0, 0);
    rec->f09 = 0;
}

extern s32 D_80137F68[4];
extern s32 D_800A396C;
void Camera_move_start_scene_hold(s32 *, s32, s32, s32);
/* The same function as st04's func_8010528C (identical asm: tools/families.py). */
/* Starts the scene hold only for the actor identified by D_800B5334. Uses the player and
 * actor positions to record a turn amount and sets player fields before handing the actor's
 * first f180 vector, raised by 0x20 (y - 0x20), to Camera_move_start_scene_hold. */
s32 func_801171D0(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    SVECTOR *actor_pos;
    SVECTOR *player_pos;

    if (D_800B5334 == PS1_A(obj)) {
        actor_pos = (SVECTOR *)&obj->pos;
        player_pos = (SVECTOR *)&pl->pos;
        /* |angle| >> 3: the call is repeated in the condition and in each arm (no shared temporary) */
        /* NEEDED (formlint): cast `(s16)` removed: 5 differing lines, size 304 -> 300 B. */
        /* NEEDED (formlint): cast `(s16)` removed: 9 differing lines, size 304 -> 296 B. */
        obj->f64 = ((s16)func_80031BEC(actor_pos, player_pos, obj->f56, 0x800) < 0) ? ((u32)-(s16)func_80031BEC(actor_pos, player_pos, obj->f56, 0x800) >> 3)
                                                                     /* NEEDED (formlint): cast `(s16)` removed: 11 differing lines,
                                                                      * size 304 -> 296 B. */
                                                                     : ((s16)func_80031BEC(actor_pos, player_pos, obj->f56, 0x800) >> 3);
        pl->f184 = 0;
        pl->f00 &= 0xFD;
        pl->fBD |= 0x40;
        D_80137F68[0] = obj->f180[0].vx;
        D_80137F68[1] = obj->f180[0].vy - 0x20;
        D_80137F68[2] = obj->f180[0].vz;
        Camera_move_start_scene_hold(D_80137F68, 0x100, func_80031198((SVECTOR *)&pl->pos, (SVECTOR *)&obj->pos) + 0x800, D_800A396C);
        return 1;
    }
    return 0;
}

/* Returns 0x4A when Sce_flag_test(0x679) is nonzero; otherwise 0x48 when Sce_flag_test(0x546) is
 * nonzero, else 0x46. */
s32 func_80117300(void) {
    s32 selection;

    if (Sce_flag_test(0x679) == 0) {
        if (Sce_flag_test(0x546) != 0) {
            selection = 0x48;
        } else {
            selection = 0x46;
        }
    } else {
        selection = 0x4A;
    }
    return selection;
}

extern u32 D_80131830[];

/* Runs the state handler of a stage record: calls the function that the table D_80131830 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80117344(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_80131830[obj->f08])(obj);
}

extern u8 D_8013184C[];
void func_80117490(StgRec *arg0);

/* Init: f00 |= 2, func_8002F9C4(rec, NULL), f158 = 0x02000200, the word at +0x15C = 0x200 then
 * f15E = 0x4210, f368 = 0, the word at +0x36C = 0; copies pos to the StgPos at +0x374 and calls
 * func_8002FFC4 on it with a local copy of fix, f56, 0x100, 0, 0; f6E, fB0, fB2 = 0x80; f78 =
 * the address of D_8013184C; f10, f54, f58 and the words at +0x44 and +0x48 = 0; f08 = 1, f09 =
 * 0, the halfword at +0xA = 0; func_800322A8(rec, 0, 0), then func_80117490(rec). */
/* The st05 kind whose state table is D_80131830 (init func_80117380, then func_80117490 and func_801175C8; dispatcher
 * func_80117344): the generic record up to 0x373, then a position at 0x374 that the init copies from pos as one 8-byte record and
 * hands to func_8002FFC4 as the position it moves. Nothing else of the kind reads or writes 0x374..0x37B (the three handlers' asm). */
typedef struct St05HomeRec {
    STG_REC_HEAD
    STG_REC_350_GENERIC
    STG_REC_354
    STG_REC_364_GENERIC
    STG_REC_36C_GENERIC
    u32 f370;       /* 0x370 */
    StgPosArr home; /* 0x374, pos at init, moved by func_8002FFC4 (which indexes it [0..2]) */
} St05HomeRec;
PS1_LAYOUT(St05HomeRec, 0x37C);
#ifndef VERSION_PC
STATIC_ASSERT(STG_OFF(St05HomeRec, f370) == 0x370, st05homerec_off_f370);
STATIC_ASSERT(STG_OFF(St05HomeRec, home) == 0x374, st05homerec_off_home);
#endif

/* The cast stores at +0x15C, +0x36C, +0x44, +0x48 and +0xA are the pair macros (m7-matchsweep2); the position at +0x374 is the
 * kind's own (St05HomeRec, form 2, docs/record-kinds.md). */
void func_80117380(StgRec *obj) {
    StgPos32Arr fix;

    obj->f00 |= 2;
    func_8002F9C4((u8 *)obj, NULL);
    obj->f158 = 0x02000200;
    STG_SET_SCALEZ_COLOUR(obj, 0x200, 0); /* then f15E again below: the original stores the word, then the colour */
    obj->f15E = 0x4210;
    obj->f368 = 0;
    STG_SET_HALF_BYTE_BYTE(obj->f36C, obj->f36E, obj->f36F, 0, 0, 0);
    fix.point = ((StgMove *)obj)->fix;
    ((St05HomeRec *)obj)->home.point = ((StgMove *)obj)->pos;
    func_8002FFC4(((St05HomeRec *)obj)->home.values, fix.values, obj->f56, 0x100, 0, 0);
    obj->f6E = 0x80;
    obj->fB0 = 0x80;
    obj->fB2 = 0x80;
    obj->f78 = (s32)PS1_A(D_8013184C);
    obj->f10 = 0;
    obj->f54 = 0;
    obj->f58 = 0;
    STG_SET_HALF_PAIR(obj->f44, obj->f46, 0, 0);
    STG_SET_HALF_PAIR(obj->f48, obj->f4A, 0, 0);
    obj->f08 = 1;
    obj->f09 = 0;
    STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
    func_800322A8((u8 *)obj, 0, 0);
    func_80117490(obj);
}

extern u32 D_8013183C[];

/* Per frame: fAD = fAC; pos2, fix2, rot2 = pos, fix, rot; f15E = 0x4210; f36A = rand(); calls
 * D_8013183C[f09](rec). When f368 has mask 0x0001 set: f09 = 0, the halfword at state (+0xA) =
 * 0, mask 0x0001 of f368 cleared. Then func_800322A8(rec, fAC, 0) when fAD differs from fAC,
 * otherwise func_80032488(rec); when f00 has mask 0x02 set: func_8002C8CC(rec, 0x30, 0x200, 0). */
void func_80117490(StgRec *obj) {
    u8 anim;

    obj->fAD = obj->fAC;
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    obj->f15E = 0x4210;
    STG_SET_BYTE_PAIR_HALF(obj->f36A, obj->f36B, rand());
    PS1_FN(StgFn, D_8013183C[obj->f09])(obj);
    if (obj->f368 & 1) {
        obj->f09 = 0;
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        obj->f368 = obj->f368 & 0xFFFE;
    }
    anim = obj->fAC;
    if (obj->fAD != anim) {
        func_800322A8((u8 *)obj, (s32) anim, 0);
    } else {
        func_80032488(obj);
    }
    if (obj->f00 & 2) {
        func_8002C8CC((u8 *)obj, 0x30, 0x200, 0);
    }
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of func_80031824, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_801175C8(StgRec *rec) {
    func_80031824((u8 *)rec);
}

/* When state is 0: state++ and fAC = 0. */
void func_801175E8(StgRec *obj) {
    if (obj->state == 0) {
        obj->state++;
        obj->fAC = 0;
    }
}

/* A three-state timer: state 0 sets the anim byte fAC to 0x11 and goes to state 1; state 1 waits for the animation's end flag fA7 to go negative,
 * then clears fAC, sets a countdown f36C of 0x10..0x2F from the random seed f36A and goes to state 2; state 2 counts f36C down and at -1 sets
 * fAC back to 0x11 and returns to state 1. */
void func_80117608(StgRec *obj) {
    switch (obj->state) {
    case 0:
        obj->state++;
        obj->fAC = 0x11;
        break;
    case 1:
        if (obj->fA7 < 0) {
            obj->fAC = 0;
            obj->state++; /* stored before the countdown, as the original orders it */
            obj->f36C = (STG_GET_BYTE_PAIR_HALF(obj->f36A, obj->f36B) & 0x1F) + 0x10;
        }
        break;
    case 2:
        obj->f36C--;
        /* NEEDED (formlint): cast `(s16)` removed (expression): 11 differing lines, size 184 -> 156 B. */
        if ((s16)obj->f36C < 0) {
            obj->fAC = 0x11;
            obj->state--;
        }
        break;
    }
}

extern SVECTOR D_80131858[1]; /* the fixed point the record turns toward */

/* A two-phase turn of a record toward the fixed point D_80131858: phase 0 waits until fA7 goes negative, then sets fAC = 0x10 and the turn limit
 * f64 = 0x1E and goes on at once; phase 1 turns the heading f56 by func_80031BEC's limited angle each call and steps to phase 2 when the turn is 0. */
void func_801176C0(StgRec *r) {
    s32 turn;
    s32 state = r->state; /* signed: the range test is slti */

    /* a two-case switch (0 falls into 1) lowered to the compare chain the original has: == 1, >= 2, != 0 */
    if (state != 1) {
        if (state >= 2) {
            return;
        }
        if (state != 0) {
            return;
        }
        if (r->fA7 >= 0) {
            return;
        }
        r->state++;
        r->fAC = 0x10;
        r->f64 = 0x1E;
    }
    turn = func_80031BEC((SVECTOR *)&r->pos, D_80131858, r->f56, r->f64);
    if ((s16)turn != 0) {
        r->f56 = (r->f56 + turn) & 0xFFF;
    } else {
        r->state++;
    }
}

extern SVECTOR D_80131860[1];
extern s16 D_80131864;

/* Switch on state. Case 0: state++, fAC = 0x12, f36C = 0x10. Case 1: f36C--; when (s16)f36C < 0:
 * fAC = 1, f44 = 0x38, f64 = 0x20, state++. Case 2: when fA6 is nonzero func_8001A008(0x111, 0,
 * 0); f56 = (f56 + func_80031BEC(&pos, D_80131860, f56, f64)) & 0xFFF; func_8002FEA4(rec, f44,
 * f46, f48); when the squared x/z distance from D_80131860[0].vx and D_80131864 is below 0x800:
 * fAC = 0, f44 = 0, state++. */
void func_8011777C(StgRec *r) {
    s32 dx;
    s32 dz;

    switch (r->state) {
    case 0:
        r->state++;
        r->fAC = 0x12;
        r->f36C = 0x10;
        break;
    case 1:
        r->f36C = r->f36C - 1;
        /* f36C is reread for the test, not cached in a local: the local changes 3 lines */
        if ((s16)r->f36C < 0) {
            r->fAC = 1;
            r->f44 = 0x38;
            r->f64 = 0x20;
            r->state++;
        }
        break;
    case 2:
        if (r->fA6 != 0) {
            func_8001A008(0x111, 0, 0);
        }
        r->f56 = (r->f56 + func_80031BEC((SVECTOR *)&r->pos, D_80131860, r->f56, r->f64)) & 0xFFF;
        func_8002FEA4((u8 *)r, r->f44, r->f46, r->f48);
        dx = r->pos.x - D_80131860[0].vx;
        dz = r->pos.z - D_80131864;
        if (dx * dx + dz * dz < 0x800) {
            r->fAC = 0;
            r->f44 = 0;
            r->state++;
        }
        break;
    }
}

extern u32 D_80131868[]; /* per-kind init handlers (PS1_FN StgFn), indexed by f08 */

/* An init of a moving record: colour f15E = 0x4210, the motion block copied (rot2 = rot, fix2 = fix, pos2 = pos), the kind's handler from D_80131868
 * run on it, func_8002C8CC(0x30, 0x100) when flag bit 1 of f00 is set, then func_80051B68(3, -1, 0). */
void func_801178EC(ObjHdr *h) {
    StgRec *r = (StgRec *)h; /* called through D_8012D988 as an ObjHdr handler */
    /* unused frame slot shared with the sibling functions func_80100E08, func_80101330, Stg_leash_obj_hover (in this unit): the same 32 B frame, registers saved at sp+24/28, unused local area sp+16..23 */
    s32 pad[2]; /* unused: the original's frame is 8 bytes larger than the C needs (0x20, not 0x18) */

    r->f15E = 0x4210;
    ((StgMove *)h)->rot2 = ((StgMove *)h)->rot;
    ((StgMove *)h)->fix2 = ((StgMove *)h)->fix;
    ((StgMove *)h)->pos2 = ((StgMove *)h)->pos;
    PS1_FN(StgFn, D_80131868[r->f08])(r);
    if (r->f00 & 2) {
        func_8002C8CC((u8 *)h, 0x30, 0x100, 0);
    }
    func_80051B68((u8 *)h, 3, -1, 0);
}

extern u8 D_801318C0[12];
extern u8 D_801318CC[];
extern u32 D_8013808C;
extern s32 D_80131894[];

/* A set-up step (state-table entry): marks the record live, f78 = &D_801318CC, f10 = &D_801318C0, puts it on the ground,
 * scale 0x200, heading 0x400; clears the motion halfwords and f0D, copies pos into the 16.16 words f1C..f24, f0E =
 * D_80131894[0], starts the animation named by the word before D_80131894, stores the record's address in D_8013808C, f08++. */
void func_801179D4(StgRec *obj) {
    s32 ground_y;

    obj->f00 |= 2;
    func_8002F9C4((u8 *)obj, 0);
    obj->f78 = (s32)PS1_A(D_801318CC);
    obj->f10 = (s32)PS1_A(D_801318C0);
    /* the original's store order: f158 after the call, then pos.y (review m7-retry22b r1) */
    ground_y = func_80048E6C((u8 *)obj);
    obj->f158 = 0x02000200;
    obj->pos.y = ground_y;
    obj->f56 = 0x400;
    STG_SET_SCALEZ_COLOUR(obj, 0x200, 0);
    obj->f44 = 0;
    obj->f46 = 0;
    obj->f48 = 0;
    obj->f4C = 0;
    obj->f4E = 0;
    obj->f50 = 0;
    obj->f54 = 0;
    obj->f58 = 0;
    obj->f0D = 0;
    obj->f1C = (s32)((u32)(s32)obj->pos.x << 16);
    obj->f20 = (u32)(s32)obj->pos.y << 16;
    obj->f24 = (u32)(s32)obj->pos.z << 16;
    obj->f0E = D_80131894[0];
    func_800322A8((u8 *)obj, *PS1_P(s32, PS1_A(D_80131894) + (obj->f0D * 2 - 1) * 4) /* PS1-layout: f0D is 0 here, so this is the word before the table */, 0);
    D_8013808C = PS1_A(obj);
    obj->f08 = obj->f08 + 1;
}

extern s32 D_80131890[];
extern s32 D_80131898;
extern s32 D_801318A0;

/* Per frame: cnt = f0E, mode = f0D, f0E = cnt + 1. When (s8)cnt equals D_80131894[mode * 2],
 * switch on mode: mode 0 with (rand() & 3) == 0 sets f0D = 1 and func_800322A8(rec, D_80131898,
 * 0), else with a second (rand() & 3) == 0 sets f0D = 4, f08 = 2 and calls func_800322A8 with
 * D_80131894[f0D * 2 - 1], else func_8001A050(0x16F, &pos); mode 1: f0D = 2, func_800322A8(rec,
 * D_801318A0, 0); mode 2: f0D = 3 when (rand() & 1) == 0, then func_800322A8 with D_80131894[f0D
 * * 2 - 1]; mode 3: f0D = 0, func_800322A8(rec, D_80131890[0], 0), func_8001A050(0x16F, &pos);
 * every case ends with f0E = 0. Otherwise: func_8001A050(0x171, &pos) when f0D is 2 and f0E is
 * 8, then func_80032488(rec). Last: when pl->f184 is the address of rec: pl->f184 = 0, f0D = 0,
 * func_800322A8(rec, D_80131890[0], 0); with Sce_flag_test(0x640) nonzero f08 = 4 and f0B = 0,
 * else f08 = 3 and pl->f00 ^= 2; then f09 = 0 and pl->fBD |= 0x20. */
void func_80117AD8(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 cnt = obj->f0E;
    s32 mode = obj->f0D;

    obj->f0E = cnt + 1;
    /* NEEDED (formlint): cast `(s8)` removed (expression): 20 differing lines, size 548 -> 540 B. */
    if ((s8)cnt == D_80131894[mode * 2]) {
        switch (mode) {
        case 0:
            if ((rand() & 3) == 0) {
                obj->f0D = 1;
                func_800322A8((u8 *)obj, D_80131898, 0);
                obj->f0E = 0;
                break;
            }
            if ((rand() & 3) == 0) {
                obj->f0D = 4;
                obj->f08 = 2;
                func_800322A8((u8 *)obj, D_80131894[obj->f0D * 2 - 1], 0);
                obj->f0E = 0;
                break;
            }
            goto call_sound; /* case 0 without a roll shares the sound call at the end of case 3 (the original jumps into it) */
        case 1:
            obj->f0D = 2;
            func_800322A8((u8 *)obj, D_801318A0, 0);
            obj->f0E = 0;
            break;
        case 2:
            if ((rand() & 1) == 0) {
                obj->f0D = 3;
            }
            func_800322A8((u8 *)obj, D_80131894[obj->f0D * 2 - 1], 0);
            obj->f0E = 0;
            break;
        case 3:
            obj->f0D = 0;
            func_800322A8((u8 *)obj, D_80131890[0], 0);
call_sound:
            func_8001A050(0x16F, &obj->pos);
            obj->f0E = 0;
            break;
        default:
            obj->f0E = 0;
            break;
        }
    } else {
        if ((*(u32 *)((u8 *)obj + 0xC) & 0xFFFF00) /* PS1-layout: the bytes f0D, f0E compared as one word */ == 0x80200) {
            func_8001A050(0x171, &obj->pos);
        }
        func_80032488(obj);
    }
    if (pl->f184 == PS1_A(obj)) {
        pl->f184 = 0;
        obj->f0D = 0;
        func_800322A8((u8 *)obj, D_80131890[0], 0);
        if (Sce_flag_test(0x640U) != 0) {
            obj->f08 = 4;
            obj->f0B = 0;
        } else {
            obj->f08 = 3;
            pl->f00 ^= 2;
        }
        obj->f09 = 0;
        pl->fBD |= 0x20;
    }
}

/* func_80032488(rec); f0E++; f46 += f4E; pos.y += f46. When (s8)f0E is 8: func_8001A050(0x171,
 * &pos). When (s8)f0E equals D_80131894[f0D * 2]: f0D = 0, f0E = 0, func_800322A8 with the word
 * four bytes before D_80131894, f08--. Then when (s8)f0E is 3: f46 = -0x24, f4E = 8; else when
 * it is 11: f46 = 0, f4E = 0, pos.y = func_80048E6C(rec). */
void func_80117CFC(StgRec *obj) {
    func_80032488(obj);
    obj->f0E = obj->f0E + 1;
    /* NEEDED (formlint): reread `obj->f46` x2 cached in a new local of the field's own type: 7 differing lines. */
    obj->f46 = obj->f46 + obj->f4E;
    /* f46 is reread, not cached in a local: the local changes 7 lines (the f46 store comes earlier) */
    obj->pos.y = obj->pos.y + obj->f46;
    /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
    if ((s8)obj->f0E == 8) {
        func_8001A050(0x171, &obj->pos);
    }
    /* NEEDED (formlint): cast `(s8)` removed (expression): 5 differing lines, size 256 -> 252 B. */
    if ((s8)obj->f0E == D_80131894[obj->f0D * 2]) {
        obj->f0D = 0;
        obj->f0E = 0;
        func_800322A8((u8 *)obj, *PS1_P(s32, PS1_A(D_80131894) + (obj->f0D * 2 - 1) * 4) /* PS1-layout: f0D is 0 here, so this is the word before the table */, 0);
        obj->f08 = obj->f08 - 1;
    }
    /* NEEDED (formlint): cast `(s8)` removed (expression): 11 differing lines, size 256 -> 264 B. */
    if ((s8)obj->f0E == 3) {
        obj->f46 = -0x24;
        obj->f4E = 8;
    /* NEEDED (formlint): cast `(s8)` removed (expression): 11 differing lines, size 256 -> 264 B. */
    } else if ((s8)obj->f0E == 11) {
        obj->f46 = 0;
        obj->f4E = 0;
        obj->pos.y = func_80048E6C((u8 *)obj);
    }
}

extern s32 D_800A3964;
extern s32 D_800A3988;
extern u8 D_80138034;
extern u8 D_80138084;
extern u8 D_800B526D;
extern u8 D_800C4C48[];
extern u8 D_800C4C49;

/* func_80032488(rec), then switch on f09. Case 0: D_800C4C48[1] = 0xFF, D_800C4C48[0] = 1,
 * pl->f00 &= 0xFD, Camera_move_start_scene_hold with the vector (f180[0].vx, f180[0].vy - 0x20,
 * f180[0].vz), 0x100, 0x400, D_800A396C + 0x40; f09++. Case 1: when func_8003A13C() is 0:
 * func_80053A08(0, 0xB), f09++. Case 2: when mask 0x08000000 of D_80098A58 is clear: f09++,
 * Camera_move_end_scene_restore(). Case 3: when func_8003A13C() is 0: D_800A395A = D_80138084,
 * D_800A395B = D_80138034, D_800A3988 = D_800A3964, D_800B526D &= 0xDF, pl->f00 |= 2, f08 = 1,
 * f0E = D_80131894[f0D * 2], D_800C4C49 = 0, D_800C4C48[0] = 0. */
void func_80117DFC(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 v[4]; /* Camera_move_start_scene_hold passes it on to a copy of four words */
    /* NEEDED (formlint): local `step`: u8 -> u32: 29 differing lines, size 456 -> 436 B. */
    /* NEEDED (formlint): local `step`: u8 -> s32: 17 differing lines, size 456 -> 452 B. */
    u8 step; /* the byte stays narrow: case 2 stores step + 1 from the early load; s32 changes 17 lines (456 -> 452 B), u32 29 lines (456 -> 436 B) */

    func_80032488(obj);
    step = obj->f09;
    switch (step) {
    case 0:
        D_800C4C48[1] = 0xFF; /* PS1-layout: the byte after D_800C4C48 (D_800C4C49); written as the scalar the store is scheduled after the call setup */
        *D_800C4C48 = 1;
        pl->f00 &= 0xFD;
        v[0] = obj->f180[0].vx;
        v[1] = obj->f180[0].vy - 0x20;
        v[2] = obj->f180[0].vz;
        PS1_RESIDUE(v[3]); /* the fourth word is stack residue on the PS1; the copy reads it, so it is zero on the host */
        Camera_move_start_scene_hold(v, 0x100, 0x400, D_800A396C + 0x40);
        obj->f09 = obj->f09 + 1;
        break;
    case 1:
        if (func_8003A13C() == 0) {
            func_80053A08(0, 0xB);
            obj->f09 = obj->f09 + 1;
        }
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            obj->f09 = step + 1;
            Camera_move_end_scene_restore();
        }
        break;
    case 3:
        if (func_8003A13C() == 0) {
            D_800A395A = D_80138084;
            D_800A395B = D_80138034;
            D_800A3988 = D_800A3964;
            D_800B526D &= 0xDF;
            pl->f00 |= 2;
            obj->f08 = 1;
            obj->f0E = D_80131894[obj->f0D * 2];
            D_800C4C49 = 0;
            *D_800C4C48 = 0;
        }
        break;
    }
}

void func_8001D854(u8 arg0);
extern u8 D_80098788;
extern s16 D_800AD146;

/* A cutscene step on the record's f0B: phase 0 waits for func_80042238 on the player, then puts the player in kind 3 (f09 and f448 cleared), requests music 0x10
 * and sets D_800AD146 = 0x64; phase 1 waits for the music request to clear, plays sound 0xB and steps f09 of the record (f0B back to 0). */
void func_80117FC4(StgRec *r) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (r->f0B) {
    case 0:
        if (func_80042238((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            pl->f448 = 0;
            func_8001D854(0x10);
            D_800AD146 = 0x64;
            r->f0B++;
        }
        break;
    case 1:
        if (D_80098788 == 0) {
            func_8001A008(0xB, 0, 0);
            r->f0B = 0;
            r->f09++;
        }
        break;
    }
}

extern s32 D_80138098;
extern s32 D_801380AC;
u32 Stg_distance_3s16(StgPos *arg0, StgPos *arg1);

/* Camera cut for a stage object: holds the camera on the midpoint of the object's first point (f180[0]) and the player, at the player's
 * bearing - 0x500; sets fB4 from func_80031BEC and starts func_800322A8 (0x14). Within 0x80 of the player it sets sub = 1 and the step
 * (D_80138098, D_801380AC) = 0xA8 along the object's bearing; otherwise sub = 0. Bumps f09. */
void func_80118090(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 look_at[4];
    SVECTOR *pos = (SVECTOR *)&obj->pos;
    s32 bearing;
    s32 away_ang;

    D_800C4C48[1] = 0xFF;
    *D_800C4C48 = 1;
    look_at[0] = (obj->f180[0].vx + D_800B51C4[0]) >> 1;
    look_at[1] = ((obj->f180[0].vy + D_800B51C6[0]) >> 1) - 0x60;
    look_at[2] = (obj->f180[0].vz + D_800B51C8[0]) >> 1;
    bearing = func_80031198((SVECTOR *)&pl->pos, pos);
    away_ang = func_80031198(pos, (SVECTOR *)&pl->pos);
    bearing -= 0x500;
    Camera_move_start_scene_hold(look_at, 0x180, bearing, D_800A396C);
    *(s16 *)&obj->fB4 = func_80031BEC(pos, (SVECTOR *)&pl->pos, obj->f56, 0x80); /* PS1-layout */
    func_800322A8((u8 *)obj, 0x14, 0);
    if (Stg_distance_3s16(&pl->pos, (StgPos *)pos) < 0x80) {
        *(u32 *)&obj->sub = 1; /* PS1-layout */
        D_801380AC = -(rcos(away_ang) * 0xA8) >> 10;
        D_80138098 = -(rsin(away_ang) * 0xA8) >> 10;
    } else {
        *(u32 *)&obj->sub = 0; /* PS1-layout */
    }
    obj->f09++;
}

/* Stage object that tracks the player: while the player is more than 0x80 away it flags the object, starts animation D_80131890 and faces
 * away (heading + 0x800). Later, with the func_8003A13C condition, it keeps turning toward the player's bearing, or adds the step fB4 to the
 * heading when the bearing is more than 0x82 off; once within 0x80 it pushes the player's saved position by (D_80138098, D_801380AC) << 8. */
void func_8011822C(StgRec *r) {
    PL_WORK *pl;

    pl = (PL_WORK *)D_800B51B0;
    if (func_8003A13C() == 0 && Stg_distance_3s16(&pl->pos, &r->pos) >= 0x80) {
        r->f09 = r->f09 + 1;
        D_800B55F8 = 0x82;
        r->f0F = 0;
        func_800322A8((u8 *)r, D_80131890[0], 0);
        D_800B55F2 = func_80031198((SVECTOR *)&pl->pos, (SVECTOR *)&r->pos);
        r->f56 = D_800B55F2 - 0x800;
        return;
    }
    if (func_8003A13C() != 0) {
        if (r->f56 - func_80031198((SVECTOR *)&r->pos, (SVECTOR *)&pl->pos) < 0) {
            if (((func_80031198((SVECTOR *)&r->pos, (SVECTOR *)&pl->pos) - r->f56) & 0xFFF) < 0x83) {
                goto track; /* the original's two near tests share one arm; a flag or a duplicated arm changes the layout */
            }
        } else if (((r->f56 - func_80031198((SVECTOR *)&r->pos, (SVECTOR *)&pl->pos)) & 0xFFF) < 0x83) {
            goto track;
        }
        r->f56 = *(u16 *)&r->f56 + *(u16 *)&r->fB4; /* PS1-layout: halfword views, the original loads both with lhu */
    } else {
track:
        r->f56 = func_80031198((SVECTOR *)&r->pos, (SVECTOR *)&pl->pos);
    }
    if (Stg_distance_3s16(&pl->pos, &r->pos) < 0x80) {
        pl->savedFix.x += (s32)((u32)D_80138098 << 8);
        pl->savedFix.z += (s32)((u32)D_801380AC << 8);
        func_80030150(((PlSavedMotionArr *)pl)->savedFix.values, ((PlSavedMotionArr *)pl)->savedPos.values);
        pl->f448 = 0xD;
        pl->savedRot.y = func_80031198((SVECTOR *)&pl->pos, (SVECTOR *)&r->pos);
    }
}

/* f0F++; when (s8)f0F is 8: func_80053A08(0, 4), f0C, f0E and f0F = 0, f09++. */
void func_801183FC(StgRec *obj) {
    u8 counter;

    counter = obj->f0F + 1;
    obj->f0F = counter;
    /* NEEDED (formlint): cast `(s8)` removed (expression): 2 differing lines, size 100 -> 96 B. */
    if ((s8) counter == 8) {
        func_80053A08(0, 4);
        obj->f0C = 0;
        obj->f0E = 0;
        obj->f0F = 0U;
        obj->f09 = (u8) (obj->f09 + 1);
    }
}

/* Timed state machine of a stage object: after the counter f0F passes 0xAA it counts f0E up and acts on the state f0C. State 0 integrates the
 * vertical velocity f46/f4E into the height and, at count 0x13, switches to state 1 with animation 2; at count 3 it sets the launch velocity, at
 * count 11 it lands the object on the height func_80048E6C finds. States 1 and 2 wait 12 counts, then enter states 2 and 3 (state 1 also sets the
 * sound D_800B55F8); state 3 waits 6 counts, plays animation 0 as state 4 and steps the sub-state f09. */
void func_80118460(StgRec *r) {
    u32 f;
    s32 e;

    f = r->f0F;
    r->f0F = f + 1;
    if (f >= 0xAA) {
        e = r->f0E + 1;
        r->f0E = e;
        switch (*(s8 *)&r->f0C) {
        case 0:
            /* f46 is stored and read back (not a cached local): a local for it changes 6 lines */
            r->f46 = r->f46 + r->f4E;
            r->pos.y = r->pos.y + r->f46;
            if (*(s8 *)&r->f0E == 0x13) {
                r->f0D = 2;
                r->f0C = 1;
                r->f0E = 0;
                func_800322A8((u8 *)r, D_80131890[r->f0D * 2], 0);
            }
            if (*(s8 *)&r->f0E == 3) {
                r->f46 = -0x24;
                r->f4E = 8;
            } else if (*(s8 *)&r->f0E == 11) {
                r->f46 = 0;
                r->f4E = 0;
                r->pos.y = func_80048E6C((u8 *)r);
            }
            break;
        case 1:
            if ((s8)e == 0xC) {
                D_800B55F8 = 0x83;
                r->f0D = 2;
                r->f0C = 2;
                r->f0E = 0;
                func_800322A8((u8 *)r, D_80131890[r->f0D * 2], 0);
            }
            break;
        case 2:
            if ((s8)e == 0xC) {
                r->f0D = 3;
                r->f0C = 3;
                r->f0E = 0;
                func_800322A8((u8 *)r, D_80131890[r->f0D * 2], 0);
            }
            break;
        case 3:
            if ((s8)e == 6) {
                r->f0D = 0;
                r->f0C = 4;
                r->f0E = 0;
                func_800322A8((u8 *)r, D_80131890[r->f0D * 2], 0);
                r->f09 = r->f09 + 1;
            }
            break;
        }
    }
}

/* When mask 0x08000000 of D_80098A58 is clear: f09++ and func_8001DA8C(0x641). */
void func_80118640(StgRec *obj) {
    if (!(D_80098A58 & 0x08000000)) {
        obj->f09 = (u8) (obj->f09 + 1);
        func_8001DA8C(0x641U);
    }
}

/* When func_8003A13C() is 0: D_800B526D &= 0xDF, f08 = 1, f0E = D_80131894[f0D * 2], D_800C4C49
 * = 0, D_800C4C48[0] = 0. */
void func_80118684(StgRec *obj) {
    if (func_8003A13C() == 0) {
        D_800B526D &= 0xDF;
        obj->f08 = 1;
        obj->f0E = (u8) D_80131894[obj->f0D * 2];
        D_800C4C49 = 0;
        D_800C4C48[0] = 0;
    }
}

void func_80032488(void *rec);
extern u32 D_801318D8[];

/* func_80032488(rec), then calls D_801318D8[f09](rec). */
void func_801186FC(StgRec *obj) {
    func_80032488(obj);
    PS1_FN(StgFn, D_801318D8[obj->f09])(obj);
}

/* Sub-state 0 of the object: places it at the fixed position (0x790, 0x105F), refreshes the halfword position from the fixed one, sets
 * a heading of 0x800, flags it and starts animation D_80131890; afterwards it just plays the animation. */
void func_80118748(StgRec *rec) {
    u8 next;

    if (rec->f09 == 0) {
        rec->f24 = 0x105F0000;
        rec->f1C = 0x07900000;
        func_80030150(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
        next = rec->f09 + 1; /* read before the f56 store, as the original orders it */
        rec->f56 = 0x800;
        rec->f0F = 0;
        rec->f00 |= 2;
        rec->f09 = next;
        func_800322A8((u8 *)rec, D_80131890[0], 0);
        return;
    }
    func_80032488(rec);
}

/* Switch on f09. Case 0: func_800322A8(rec, 0x14, 0), the halfword at +0xB4 = -0x80, f09++. Case
 * 1: func_80032488(rec); the halfword f56 += the halfword at +0xB4; when the new f56 is <= 0 as
 * an s16: f56 = 0, f48 = -0x719, f09++. Case 2: func_80032488(rec); f24 += f48 << 8;
 * func_80030150(&f1C, &pos). */
void func_801187DC(StgRec *rec) {
    s32 yaw_sum;
    s32 phase;

    phase = rec->f09;
    switch (phase) {
    case 0:
        func_800322A8((u8 *)rec, 0x14, 0);
        *(s16 *)&rec->fB4 = -0x80; /* PS1-layout */
        rec->f09 = rec->f09 + 1;
        break;
    case 1:
        func_80032488(rec);
        yaw_sum = *(u16 *)&rec->f56 + *(u16 *)&rec->fB4; /* PS1-layout */
        *(s16 *)&rec->f56 = yaw_sum;
        if ((s32)((u32)yaw_sum << 16) <= 0) {
            *(s16 *)&rec->f56 = 0;
            rec->f48 = -0x719;
            rec->f09 = rec->f09 + 1;
        }
        break;
    case 2:
        func_80032488(rec);
        rec->f24 = rec->f24 + ((u32)(s32)rec->f48 << 8);
        func_80030150(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
        break;
    }
}

extern u16 D_801318B8[];
void func_8001E3F0(s32);

void func_80033A28(u8 *);

s32 func_8004B414(u8 *);

/* Steps actor motion and responds to collision flags.
 * Reads the player and D_801318B8 motion table; updates the record, player and control globals,
 * and calls movement, sound and effect helpers. The actor's game identity is unknown. */
#ifdef NON_MATCHING
/* FUNCTIONAL: 12 differing lines (score 755), 796 / 784 B. Left: the hit path's f48/f44 >>= 2 fold into lhu/sll/sra (the original
 * keeps lh/sra), and the case-0 f46 read sits above the f4E/f0E stores, an order the 11-04 ruling refuses (docs/hard-m7-cgen1g.md). */
void St05_step_tossed_bounce(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 hit;
    s8 count;
    StgFx *fx;

    switch ((s8)rec->f0F) {
    case 0:
        func_8001DA8C(0x42);
        func_800322A8((u8 *)rec, 0x16, 0);
        rec->f48 = (s16)(-(rcos(pl->rot.y) * 1024) >> 12);
        rec->f44 = (s16)(-(rsin(pl->rot.y) * 1024) >> 12);
        rec->f46 = D_801318B8[0];
        rec->f4E = 0x80;
        rec->f0E = 0;
        rec->f0F++;
        pl->fBD |= 0x20;
        func_8001D854(0x10);
        func_8001E3F0(3);
        D_800AD146 = 0x64;
        break;
    case 1:
        if (D_80098788 == 0) {
            func_8001A008(0xB, 0, 0);
            rec->f0F++;
        }
        break;
    }
    if ((s8)rec->f0F != 0) {
        rec->f54 = (s16)((u16)rec->f54 + 0x200);
        rec->f56 = (s16)((u16)rec->f56 + 0x100);
        func_80032538(rec);
        func_80033A28((u8 *)rec);
        *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x128)) = rec->f54;
        func_8003346C((u8 *)rec);
        rec->f46 = (s16)((u16)rec->f46 + (u16)rec->f4E);
        rec->f1C = (s32)((u32)rec->f1C + ((u32)(s32)rec->f44 << 12));
        rec->f24 += (u32)(s32)rec->f48 << 12;
        rec->f20 += (u32)(s32)rec->f46 << 12;
        func_80030150(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
    }
    hit = func_8004B414((u8 *)rec);
    if (hit != 0) {
        func_8001A050(0x129, &rec->pos);
        if (hit & 0x1000) {
            count = (s8)rec->f0E;
            if (count >= 2) {
                rec->f0E++;
                rec->f44 = 0;
                rec->f46 = 0;
                rec->f48 = 0;
                rec->f4C = 0;
                rec->f4E = 0;
                rec->f50 = 0;
                rec->f54 = 0;
                return;
            }
            rec->f0E++;
            /* The signed byte selects a halfword even before this symbol. */
            rec->f46 = *PS1_P(s16, PS1_A(D_801318B8) + (u32)((s32)(s8)rec->f0E * 2));
            rec->f48 >>= 2;
            rec->f44 >>= 2;
            fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                fx->kind = 1;
                fx->f2 = 0x83;
                fx->f3 = 0;
                fx->f1C = rec->pos.x;
                fx->f1E = rec->pos.y;
                fx->f20 = rec->pos.z;
            }
        }
        func_8004AC8C(PS1_P(SVECTOR, PS1_A(rec) + 0x44), hit);
    }
    if ((s8)rec->f0E >= 3 && (s8)rec->f0F >= 2) {
        func_8001DA8C(0x642);
        pl->fBD &= 0xDF;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text_80116F7C", St05_step_tossed_bounce);
#endif

/* When (s8)f0F is 0x46 the halfword at +0xB4 = 0x40; when f56 >= 0x401 that halfword is set to
 * 0. Then, on the s8 value of f0F: when 0: f1C = 0x05430000, f20 = 0xFFFF0000, f24 = 0x11A00000,
 * func_80030150 of that to the vector at +0x14, f56 = 0, the +0xB4 halfword = 0, f0F++;
 * otherwise when >= 0xA: f56 += the +0xB4 halfword, func_8002FEA4(rec, 0x500, 0, 0), and when
 * func_80031618() returns a record: kind = 1, f2 = 0x83, f3 = 0, f1C, f1E, f20 from the
 * halfwords at +0x14, +0x16, +0x18 with rand() offsets. Always ends with func_80032488(rec) and
 * f0F++. */
void func_80118BD0(StgRec *rec) {
    s8 frame; /* s8 needed: s32 gives 1 differing line (formlint). */
    StgFx *effect;

    if ((s8)rec->f0F == 0x46) {
        *(u16 *)&rec->fB4 = 0x40;
    }
    if (rec->f56 >= 0x401) {
        *(u16 *)&rec->fB4 = 0;
    }
    frame = rec->f0F;
    if (frame == 0) {
        rec->f1C = 0x05430000;
        rec->f20 = 0xFFFF0000;
        rec->f24 = 0x11A00000;
        func_80030150(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
        rec->f56 = 0;
        *(u16 *)&rec->fB4 = 0;
        rec->f0F = rec->f0F + 1;
    } else if (frame >= 0xA) {
        rec->f56 = rec->f56 + *(u16 *)&rec->fB4;
        func_8002FEA4((u8 *)rec, 0x500, 0, 0);
        effect = (StgFx *)func_80031618();
        if (effect != NULL) {
            effect->kind = 1;
            effect->f2 = 0x83;
            effect->f3 = 0;
            effect->f1C = (*(u16 *)((u8 *)rec + 0x14) + (rand() & 0x1F)) - 0xF; /* PS1-layout: position halfwords at +0x14/+0x16/+0x18 */
            effect->f1E = *(u16 *)((u8 *)rec + 0x16) - (rand() & 0xF); /* PS1-layout: position halfwords at +0x14/+0x16/+0x18 */
            effect->f20 = (*(u16 *)((u8 *)rec + 0x18) + (rand() & 0x1F)) - 0xF; /* PS1-layout: position halfwords at +0x14/+0x16/+0x18 */
        }
    }
    func_80032488(rec);
    rec->f0F = rec->f0F + 1;
}

void func_80032488(void *rec);

/* When f09 is 0: func_800322A8(rec, 0x11, 0), f09++ and returns; otherwise func_80032488(rec). */
void func_80118D1C(StgRec *obj) {
    if (obj->f09 == 0) {
        func_800322A8((u8 *)obj, 0x11, 0);
        obj->f09 = (u8) (obj->f09 + 1);
        return;
    }
    func_80032488(obj);
}

/* The distance between two s16 position triples (main's Math_distance_3s16 is the same code).
 * Returns SquareRoot0(dx * dx + dy * dy + dz * dz) for the difference of the two positions. */
u32 Stg_distance_3s16(StgPos *pos, StgPos *other_pos) {
    s32 dx;
    s32 dy;
    s32 dz;

    dx = pos->x - other_pos->x;
    dy = pos->y - other_pos->y;
    dz = pos->z - other_pos->z;
    return SquareRoot0((dx * dx) + (dy * dy) + (dz * dz));
}

extern u32 D_801318F4[];

void func_80032304(u8 *, s32, s32);


s32 func_80048E6C(u8 *);

typedef void St05ObjFn(u8 *, u8 *);

/* The per-step driver of a stage object (PS1-layout: the record's offsets in the code, its sub-block at +0x328). Saves the animation index +0xAC
 * to +0xAD, copies the motion block (pos2 = pos, fix2 = fix, rot2 = rot), sets the colour +0x15E to 0x4210 and the random word +0x32A, and runs
 * the kind handler D_801318F4[+8] on the record and the sub-block. Then it steps the animation: with sub-block flag 0x200 or index 1 it
 * restarts it (func_800322A8 when the index changed, else func_80032488); otherwise it continues it (func_80032304 or func_80032538), puts the
 * halfword +0x54 (or +0x58 when that is zero) into the scratchpad halfwords 0x128/0x12C and runs func_8003346C. It stores the collision flags
 * func_8004B414 returns in the sub-block (+0x18), sets +0x1C when the height func_80048E6C finds equals +0x16 and none of 0x1000 is set, and
 * starts the effect func_800341BC on +0x180. Matching: the restart branch reads +0xAD and +0xAC again (it is also reached through the 0x200 test,
 * where +0xAC was not read; +0xAC kept in a local there: 2 differing lines), and of the last call's arguments only the ninth is computed into a
 * local first (the ninth written in the call too: 14 lines; the seventh in a local too: 14 lines). Equivalence test (kept):
 * src/pc/functest/st05_func_80118DE0.c. */
void func_80118DE0(ObjHdr *obj) {
    u8 *rec = (u8 *)obj;
    u8 *sub = rec + 0x328; /* PS1-layout */
    s32 hit;
    s32 anim;
    s16 val; /* s16: the height compare sign-extends the call's result through it (s32: 14 differing lines, 532 vs 536 B) */
    u16 *scratch;

    rec[0xAD] = rec[0xAC];
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    *(u16 *)(rec + 0x15E) = 0x4210;
    *(u16 *)(rec + 0x32A) = rand();
    PS1_FN(St05ObjFn, D_801318F4[rec[8]])(rec, sub); /* PS1-layout */
    if ((*(u16 *)sub & 0x200) || rec[0xAC] == 1) { /* PS1-layout */
        if (rec[0xAD] != rec[0xAC]) {           /* PS1-layout */
            func_800322A8(rec, rec[0xAC], 0);   /* PS1-layout */
        } else {
            func_80032488(rec);
        }
    } else {
        scratch = (u16 *)MEMMAP_PTR(SCRATCHPAD(0x128));
        anim = rec[0xAC]; /* PS1-layout */
        if (rec[0xAD] != anim) { /* PS1-layout */
            func_80032304(rec, anim, 0);
        } else {
            func_80032538(rec);
        }
        scratch[0] = *(u16 *)(rec + 0x54); /* PS1-layout */
        val = 0;
        if (*(s16 *)(rec + 0x54) == 0) {
            val = *(u16 *)(rec + 0x58); /* PS1-layout */
        }
        scratch[2] = val;
        func_8003346C(rec);
    }
    *(s32 *)(sub + 0x1C) = 0; /* PS1-layout */
    hit = func_8004B414(rec);
    *(s32 *)(sub + 0x18) = hit; /* PS1-layout */
    if (!(hit & 0x1000)) {
        val = func_80048E6C(rec); /* the call first, then the read of +0x16, as the asm */
        if (*(s16 *)(rec + 0x16) == val) { /* PS1-layout */
            *(s32 *)(sub + 0x1C) = 1; /* PS1-layout */
        }
    }
    val = (*(u16 *)sub >> 2) & 0x80;
    /* PS1-layout: the record's +0x180 and +1, the sub-block's +0x20 and +0x10 */
    func_800341BC(rec + 0x180, 0xC0, 0, 0x8000, rec[1], sub + 0x20, *(u16 *)(sub + 0x10) | 0x05880000, 0x800000, val);
    *(s32 *)(sub + 0x20) = 0;
}

extern u8 D_80131920[];
void func_80036478(u8 *, u8, u32);
void func_8002F9C4(u8 *, u8 *);

/* The stage object record the kind handlers of func_80118DE0 work on, the fields func_80118FF8 sets (PS1-layout, offsets in the comments) and its
 * sub-block at +0x328; D_80131910 is a table of 8-byte start entries (x, y, z, f56). */
#include "stgpos.h"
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
 * Matching: the sub-block's four zero words are stored before its two 8s (after them: 6 differing lines, the registers of the call's first two arguments
 * are scheduled differently). Equivalence test (kept): src/pc/functest/st05_func_80118FF8.c. */
void func_80118FF8(u8 *rec, u8 *sub) {
    St05Obj *o = (St05Obj *)rec;
    St05Sub *s = (St05Sub *)sub;
    St05Start *e;
    u32 cur;
    s32 z;
    s32 ty;
    s32 v;

    cur = PS1_A(D_80131910) + (u32)((s32)o->f0C * 8); /* the asm reads +0xC first; the displacement is signed and may lie before the table */
    s->f00 = 0xA;
    s->f04 = 0;
    s->f06 = 0;
    s->f08 = 0;
    s->f0C = -1;
    ty = PS1_P(u8, PS1_P(u32, D_80098844)[o->f02])[0xA]; /* the asm loads the type record's byte here, before the stores to +0x14, +0x12, +0x20.., which may overwrite it */
    s->f20 = 0;
    s->f24 = 0;
    s->f18 = 0;
    s->f1C = 0;
    s->f14 = 8;
    s->f12 = 8;
    e = PS1_P(St05Start, cur);
    s->f10 = ty;
    func_80036478((u8 *)s + 0x28, 0xB, 0);
    o->f00 |= 2;
    func_8002F9C4((u8 *)o, 0);
    o->f158 = 0x02000200;
    o->f15C = 0x200;
    ((s16 *)&o->f15C)[1] = 0x4210;
    o->f54 = 0;
    o->f56 = e->f56;
    o->f58 = 0;
    o->pos.x = e->x;
    o->pos.y = e->y;
    z = e->z; /* the asm loads it before the 16.16 store: the start entry may lie anywhere in RAM */
    o->x32 = (u32)(s32)o->pos.x << 16;
    o->fAD = 0xFF;
    o->f64 = 0;
    o->fAC = 0;
    o->pos.z = z;
    o->y32 = (u32)(s32)o->pos.y << 16;
    o->z32 = (u32)(s32)o->pos.z << 16;
    v = PS1_P(u8, PS1_P(u32, D_80098844)[o->f02])[8] << 4;
    o->f78 = PS1_A(D_80131920);
    o->f08 = 1;
    o->f09 = 0;
    o->f0A = 0;
    o->f6E = v;
    o->fB0 = v;
    o->fB2 = v;
}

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
void func_80119188(u8 *rec, u8 *sub) {
    u16 *s = (u16 *)sub;
    u16 a;

    if (*s & 2) {
        func_801193C8((St05Hit *)rec, (St05HitSub *)s);
    }
    func_8011948C(rec, s);
    if (!(*s & 0x200)) {
        func_80119718(rec, s);
        func_80119A90(rec, s);
        func_80119BE0(rec, s);
    }
    switch (rec[0xAC]) {
    case 0:
        if (*s & 4) {
            rec[0xAC] = 1;
        }
        if (*s & 0x400) {
            rec[0xAC] = 2;
        }
        break;
    case 1:
        if ((s8)rec[0xA7] == -1) {
            if (*s & 4) {
                rec[0xAC] = 1;
                rec[0xAD] = 0xFF;
            } else {
                rec[0xAC] = 0;
            }
        }
        if (*s & 0x400) {
            rec[0xAC] = 2;
        }
        break;
    case 2:
        if ((s8)rec[0xA7] == -1) {
            rec[0xAC] = 3;
        }
        break;
    }
    PS1_FN(St05PhaseFn, D_80131900[rec[9]])(rec, s);
    a = *s;
    if (a & 1) {
        switch (rec[9]) {
        case 0:
            if (a & 0x200) {
                rec[9] = 3;
            } else {
                rec[9] = 1;
            }
            break;
        case 1:
            if (a & 0x200) {
                rec[9] = 3;
            } else {
                rec[9] = 2;
            }
            break;
        case 2:
            if (a & 0x200) {
                rec[9] = 3;
            } else {
                rec[9] = 1;
            }
            break;
        case 3:
            rec[8] = 2;
            rec[9] = 0;
            break;
        }
        *(u16 *)(rec + 0xA) = 0;
        *s &= 0xFFFE;
    }
}

s32 func_8001A050(s32, StgPos *);

/* Applies the damage word of the sub-block to the object: with a nonzero amount (low 24 bits of +0x20) and a hurting kind (0x18000000) the hit points +0x6E go down by the
 * amount (the old value to +0xB2; at or below zero the flags get bit 9 and bit 0 set, bits 1, 5, 6 and 7 cleared), the effect 0xA0 starts at the position and the colour +0x15E
 * becomes 0x7FFF; a nonzero amount of another kind starts the effect 0xA3; either way flag bit 2 is set. With a zero amount flag bit 2 is cleared. */
void func_801193C8(St05Hit *o, St05HitSub *s) {
    u32 w = s->f20;
    u32 amount = w & ((1U << 24) - 1); /* the low 24 bits */
    u16 f;

    if (amount != 0) {
        if (w & 0x18000000) {
            o->fB2 = o->f6E;
            o->f6E -= amount;
            if ((s32)((u32)o->f6E << 16) <= 0) {
                s->flags = (s->flags & 0xFF1D) | 0x201;
            }
            func_8001A050(0xA0, &o->pos);
            o->f15E = 0x7FFF;
        } else {
            func_8001A050(0xA3, &o->pos);
        }
        f = s->flags | 4;
    } else {
        f = s->flags & 0xFFFB;
    }
    s->flags = f;
}

/* A stage object's timer and turn test (PS1-layout: s the flag halfword of the sub-block, +6 a signed counter; bit 0x10 = counting down, 8 = waiting for the turn): while bit 0x10 is
 * set the counter runs down by one per frame and the rest waits; at zero the bit is cleared. With bit 8 set, func_8011953C is asked about the position (x +0x14, z +0x18) and the
 * facing ((angle +0x56 + 0x200) & 0xFFF in quarters), and a non-zero answer clears the bit. */
void func_8011948C(u8 *rec, u16 *s) {
    u16 f = s[0];
    s32 a;
    s16 c;

    if (f & 0x10) {
        c = s[3];
        if (c > 0) {
            s[3] = c - 1;
            return;
        }
        s[0] = f & 0xFFEF;
    }
    if (s[0] & 8) {
        a = (((StgRec *)rec)->f56 + 0x200) & 0xFFF;
        if (func_8011953C(((StgRec *)rec)->pos.x, ((StgRec *)rec)->pos.z, a / 0x400)) {
            s[0] &= 0xFFF7;
        }
    }
}

/* Is the point (x, z) outside the box the object may walk in when it faces the quarter d (0..3, from func_8011948C)? Returns 1 outside, 0 inside (and for any other d). The
 * plane is cut at x = 0x200 and z = 0x1000 into three regions with their own limits (x -0x848 / 0x200..0x1A00, z 0x1000..0x20B4 / below -0x200); the quarters pick which limits
 * count. Matching: a switch per region, `if (a || b) return 1; break;` per case and one `return 0` at the end. */
s32 func_8011953C(s16 x, s16 z, u32 d) {
    if (x < 0x200) {
        switch ((s16)d) {
        case 0:
            if (x < -0x848 || z < 0x1000) {
                return 1;
            }
            break;
        case 1:
            if (x < -0x848 || z < 0x1000 || z >= 0x20B5) {
                return 1;
            }
            break;
        case 2:
            if (x < -0x848 || z >= 0x20B5) {
                return 1;
            }
            break;
        case 3:
            if (z < 0x1000 || z >= 0x20B5) {
                return 1;
            }
            break;
        default:
            break;
        }
    } else if (z > 0x1000) {
        switch ((s16)d) {
        case 0:
            if (x >= 0x1A01) {
                return 1;
            }
            break;
        case 1:
            if (z >= 0x20B5) {
                return 1;
            }
            break;
        case 2:
            if (x >= 0x1A01 || z >= 0x20B5) {
                return 1;
            }
            break;
        case 3:
            if (x >= 0x1A01 || z >= 0x20B5) {
                return 1;
            }
            break;
        default:
            break;
        }
    } else {
        switch ((s16)d) {
        case 0:
            if (x < 0x200 || x >= 0x1A01 || z < -0x200) {
                return 1;
            }
            break;
        case 1:
            if (z < -0x200) {
                return 1;
            }
            break;
        case 2:
            if (x < 0x200 || x >= 0x1A01) {
                return 1;
            }
            break;
        case 3:
            if (x >= 0x1A01 || z < -0x200) {
                return 1;
            }
            break;
        default:
            break;
        }
    }
    return 0;
}

void func_8011986C(StgRec *, u16 *);

/* A stage object's turn (PS1-layout: s the flag halfword of the sub-block, +8 a halfword counter; bit 0x80 = turning, 0x100 = turned, 0x800 = effect started; rec +0xAC the
 * animation index, f54 the turn angle, f80 a 16.16 height): the animation index 1 clears bit 0x80; while it is set the angle runs up by 0x20 to 0x200 (then bit 0x100) and the
 * counter +8 counts, func_8011986C every fourth step; when not, +8 and bit 0x100 are cleared and the angle runs down by 0x20 to 0. A height up to 0x8FFFF starts the effect 0x150
 * once (bit 0x800); above 0x240000 the bit is cleared. */
void func_80119718(u8 *rec, u16 *s) {
    if (rec[0xAC] == 1) {
        s[0] &= 0xFF7F;
    }
    if (s[0] & 0x80) {
        if (s[0] & 0x100) {
            if (!(s[4] & 3)) {
                func_8011986C((StgRec *)rec, s);
            }
            s[4] = s[4] + 1;
        } else {
            if (((StgRec *)rec)->f54 >= 0x200) {
                ((StgRec *)rec)->f54 = 0x200;
                s[0] |= 0x100;
            } else {
                ((StgRec *)rec)->f54 += 0x20;
            }
        }
    } else {
        s[4] = 0;
        s[0] &= 0xFEFF;
        if (((StgRec *)rec)->f54 > 0) {
            ((StgRec *)rec)->f54 -= 0x20;
        }
    }
    if ((u32)((StgRec *)rec)->f80 <= 0x8FFFF) {
        if (!(s[0] & 0x800)) {
            s[0] |= 0x800;
            func_8001A050(0x150, &((StgRec *)rec)->pos);
        }
    }
    if ((u32)((StgRec *)rec)->f80 > 0x240000) {
        s[0] &= 0xF7FF;
    }
}

/* Spawns the pair of objects either side of the record (the offset 0xC80 ahead, 0x1900 up, +-0x480 across, turned by the heading f56) and sends them off at
 * the angles of a vector 0x600 ahead; a sound (0xD0) plays at the second when any object came out. the second parameter is unused. */
void func_8011986C(StgRec *rec, u16 *unused) {
    s32 vec[4];
    StgPosArr ang;
    StgPos32 off;
    StgRec *o1;
    StgRec *o2;
    s32 n = 0;

    Offset_rotate_y(vec, rec->f56, 0x600, 0, 0);
    func_80030150(vec, ang.values);
    o1 = (StgRec *)func_80031518();
    if (o1 != NULL) {
        o1->f00 = 3;
        o1->f02 = 1;
        o1->f04 = 0;
        o1->f0F = 0x24;
        Offset_rotate_y((s32 *)&off, rec->f56, 0xC80, 0x1900, 0x480);
        ((StgMove *)o1)->fix = off;
        ((StgMove *)o1)->fix.x += rec->f1C;
        ((StgMove *)o1)->fix.y += rec->f20;
        ((StgMove *)o1)->fix.z += rec->f24;
        func_80030150(((StgMotionArr *)o1)->fix.values, ((StgMotionArr *)o1)->pos.values);
        o1->f44 = (u32)(s32)ang.point.x << 8;
        o1->f46 = 0x6000;
        o1->f48 = (u32)(s32)ang.point.z << 8;
        n = 1;
        o1->f4A = 0;
        o1->f50 = 0;
        o1->f4E = 0;
        o1->f4C = 0;
    }
    o2 = (StgRec *)func_80031518();
    if (o2 != NULL) {
        o2->f00 = 3;
        o2->f02 = 1;
        o2->f04 = 0;
        o2->f0F = 0x24;
        Offset_rotate_y((s32 *)&off, rec->f56, 0xC80, 0x1900, -0x480);
        ((StgMove *)o2)->fix = off;
        ((StgMove *)o2)->fix.x += rec->f1C;
        ((StgMove *)o2)->fix.y += rec->f20;
        ((StgMove *)o2)->fix.z += rec->f24;
        func_80030150(((StgMotionArr *)o2)->fix.values, ((StgMotionArr *)o2)->pos.values);
        o2->f44 = (u32)(s32)ang.point.x << 8;
        o2->f46 = 0x6000;
        o2->f48 = (u32)(s32)ang.point.z << 8;
        n = 1;
        o2->f4A = 0;
        o2->f50 = 0;
        o2->f4E = 0;
        o2->f4C = 0;
    }
    if (n != 0) {
        /* o2 is NULL when only the first spawn succeeded: the original passes o2 + 0x14 unchecked (RAM 0x14; m7-sanplay1) */
        func_8001A050(0xD0, &PS1_LOW_IF_NULL(StgMove, (StgMove *)o2)->pos);
    }
}

extern s16 D_8013192C[36];

/* A stage object's sway (PS1-layout: s the flag halfword of the sub-block, +2 a halfword whose bits 4..5 are the rest frame, +0xC a signed frame counter, -1 = settling; rec f56
 * the yaw, f58 the lean): bit 0x40 / 0x20 turns the yaw by +0x20 / -0x20 (mod 0x1000) and leans it down to -0x80 / up to 0x80 in steps of 8, counter = -1; otherwise, counter -1: the
 * lean settles to 0 by 8, then the counter is the rest frame; else the lean follows the table D_8013192C[counter % 36] and the counter runs up (mod 0x8000). */
void func_80119A90(u8 *rec, u16 *s) {
    u16 f = s[0];

    if (f & 0x40) {
        ((StgRec *)rec)->f56 = ((u16)((StgRec *)rec)->f56 + 0x20) & 0xFFF;
        if (((StgRec *)rec)->f58 >= -0x7F) {
            ((StgRec *)rec)->f58 -= 8;
        }
        *(s16 *)&s[6] = -1;
    } else if (f & 0x20) {
        ((StgRec *)rec)->f56 = ((u16)((StgRec *)rec)->f56 - 0x20) & 0xFFF;
        if (((StgRec *)rec)->f58 < 0x80) {
            ((StgRec *)rec)->f58 += 8;
        }
        *(s16 *)&s[6] = -1;
    } else if ((s16)s[6] == -1) {
        if (((StgRec *)rec)->f58 != 0) {
            if (((StgRec *)rec)->f58 > 0) {
                ((StgRec *)rec)->f58 -= 8;
            } else {
                ((StgRec *)rec)->f58 += 8;
            }
            if (((StgRec *)rec)->f58 != 0) {
                return;
            }
        }
        s[6] = (s[1] >> 4) & 3;
    } else {
        ((StgRec *)rec)->f58 = D_8013192C[(s16)s[6] % 36];
        s[6] = (s[6] + 1) & 0x7FFF;
    }
}

void func_80030150(s32 *, s16 *);
s32 func_80048EA4(u8 *, s32 *, s32, u32);

/* A stage object's bob toward the floor (PS1-layout: s the flag halfword of the sub-block, +0x12 / +0x14 the speeds down / up): Offset_rotate_y turns the offset (0, 0x300 with bits 0x60,
 * else 0x1800) by the yaw f56 (+0x80 with bits 0x60) into a vector, which is added to the 16.16 position (x +0x1C, z +0x24) and rounded to the halfword point `pos`; the height probe
 * func_80048EA4 (the vector D_80131920) then picks the limit -0x340 (floor at or above -0x27F) or -0x4C0, and the height pos.y (+0x16) moves toward it: down by the speed +0x12
 * (which grows by 8 up to 0x18 while moving, +0x14 reset to 8) or up by +0x14 (likewise), never past the limit; at the limit both speeds are 8. +0x20 = height << 16. The offset
 * function takes the yaw as a word (the asm passes yaw + 0x80 without narrowing it) and halfword offsets (Offset_rotate_y narrows them itself); the probe's last argument is the all-ones mask 0xFFFF. */
#define SW ((StgRec *)rec)
void func_80119BE0(u8 *rec, u16 *s) {
    s32 off[4];
    s16 pos[4];
    s16 lim; /* a halfword: as an s32 the function differs in 7 lines, size 432 -> 428 B (formlint) */
    s32 h;

    if (s[0] & 0x60) {
        Offset_rotate_y(off, SW->f56 + 0x80, 0x300, 0, 0);
    } else {
        Offset_rotate_y(off, SW->f56, 0x1800, 0, 0);
    }
    off[0] += SW->f1C;
    off[2] += SW->f24;
    func_80030150(off, pos);
    h = func_80048EA4((u8 *)pos, (s32 *)D_80131920, 0, 0xFFFF);
    lim = -0x4C0;
    if (h >= -0x27F) {
        lim = -0x340;
    }
    if (SW->pos.y > lim) {
        if ((s16)s[9] < 0x18) {
            s[9] = s[9] + 8;
        }
        s[10] = 8;
        SW->pos.y = (u16)SW->pos.y - s[9];
        if (SW->pos.y < lim) {
            SW->pos.y = lim;
        }
    } else if (SW->pos.y < lim) {
        if ((s16)s[10] < 0x18) {
            s[10] = s[10] + 8;
        }
        s[9] = 8;
        SW->pos.y = (u16)SW->pos.y + s[10];
        if (SW->pos.y > lim) {
            SW->pos.y = lim;
        }
    } else {
        s[10] = 8;
        s[9] = 8;
    }
    SW->f20 = (u32)(s32)SW->pos.y << 16;
}
#undef SW

s32 func_800310CC(VECTOR *a, VECTOR *b);

/* Whether the object faces the player: 1 if its yaw f56 is within 0x50 of the bearing from its fixed position (+0x1C) to the player's, else 0.
 * The difference goes through an abs()-style ternary that evaluates its argument in the test and again in the chosen arm, so the original calls
 * func_800310CC twice on either execution path (three static call sites; caching one bearing result changes 34 listing lines and shrinks the function from 172 to 108 bytes). The twin st0b:func_8010DB7C has the same bytes. */
s32 func_80119D90(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    VECTOR *pos = (VECTOR *)((u8 *)rec + 0x1C); /* PS1-layout */

    if ((rec->f56 - func_800310CC(pos, (VECTOR *)&pl->fix) < 0
             ? func_800310CC(pos, (VECTOR *)&pl->fix) - rec->f56
             : rec->f56 - func_800310CC(pos, (VECTOR *)&pl->fix)) < 0x50) {
        return 1;
    }
    return 0;
}

extern s16 D_800BBCF8[];

/* A stage object's phase-0 handler (PS1-layout: s the flag halfword of the sub-block, +4 a halfword step counter): while the flag 0x610 is clear the height pos.y (+0x16) follows the
 * sine table D_800BBCF8 (a 2-byte stride, the counter's low six bits) times 3 / 0x200 below -0x400 and the counter runs up; when it is set the height is -0x400, the counter 0 and
 * the sub-block's bit 0 is set. +0x20 = height << 16. */
void func_80119E3C(u8 *rec, u16 *s) {
    if (Sce_flag_test(0x610) == 0) {
        ((StgRec *)rec)->pos.y = ((D_800BBCF8[s[2] & 0x3F] * 3) >> 9) - 0x400;
        s[2] = s[2] + 1;
    } else {
        ((StgRec *)rec)->pos.y = -0x400;
        s[2] = 0;
        s[0] |= 1;
    }
    ((StgRec *)rec)->f20 = (u32)(s32)((StgRec *)rec)->pos.y << 16;
}

void func_80036470(u8 *);

/* A stage object's phase-1 handler (entry 1 of the phase table D_80131900, run by func_80119188; PS1-layout: s the flag halfword of the sub-block, +2 a seed, +4 a halfword step counter, +0x28 a work block).
 * rec +0xA counts calls: the first one sets the counter to seed % 40 + 0x5A. */
void Stg_obj_phase1_step(u8 *rec, u16 *s) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 r;

    if (rec[0xA] == 0) { /* PS1-layout */
        s[2] = (s16)s[1] % 40 + 0x5A;
        rec[0xA]++; /* PS1-layout */
    }
    if (s[0] & 8) {
        r = func_8003648C((u8 *)s + 0x28, rec); /* PS1-layout */
        func_8002FEA4(rec, 0x200, 0, 0);
        if (!(s[0] & 0x10)) {
            if (r == 0) {
                if ((s16)s[2] < 0) {
                    s[0] &= 0xFF7F;
                    /* the (s16) cast is the original's shift pair on the result: without it 4 lines differ and the function is 424 B, not 428 */
                    if ((s16)func_80031BEC((SVECTOR *)&((StgRec *)rec)->pos, (SVECTOR *)&pl->pos, ((StgRec *)rec)->f56, 0x800) > 0) {
                        s[0] |= 0x41;
                    } else {
                        s[0] |= 0x21;
                    }
                }
            } else {
                s[0] |= 0x80;
            }
        }
        if (!(s[0] & 0x80)) {
            s[2]--;
        }
    } else {
        func_80036470((u8 *)s + 0x28); /* PS1-layout */
        func_8002FEA4(rec, 0xC0, 0, 0);
        s[0] &= 0xFF7F;
        if (s[1] & 1) {
            s[0] |= 0x41;
        } else {
            s[0] |= 0x21;
        }
    }
}

/* A stage object's phase-2 handler (entry 2 of the phase table D_80131900, run by func_80119188; PS1-layout: s the flag halfword of the sub-block, +2 a seed, +4 a halfword countdown, +6 a halfword, +0x28 a work block).
 * The first call sets the countdown to (seed & 0x1F) + 0x40. With flag bit 3 the object ends the phase (flags: bits 5 and 6 cleared, bit 0 set) when it faces the player or the
 * countdown is 0; without it, when the countdown is 0 it sets +6 = 0x20 and the flags bits 5 and 6 cleared, bits 0, 3 and 4 set. The countdown goes down once a call. */
void Stg_obj_phase2_step(u8 *rec, u16 *s) {
    if (rec[0xA] == 0) { /* PS1-layout */
        s[2] = (s[1] & 0x1F) + 0x40;
        rec[0xA]++; /* PS1-layout */
    }
    func_8002FEA4(rec, 0xC0, 0, 0);
    if (s[0] & 8) {
        func_8003648C((u8 *)s + 0x28, rec); /* PS1-layout */
        if (func_80119D90((StgRec *)rec) != 0 || ((s16 *)s)[2] == 0) {
            s[0] = (s[0] & 0xFF9F) | 1;
        }
    } else {
        func_80036470((u8 *)s + 0x28); /* PS1-layout */
        if (((s16 *)s)[2] == 0) {
            s[3] = 0x20;
            s[0] = (s[0] & 0xFF9F) | 0x19;
        }
    }
    s[2]--;
}
