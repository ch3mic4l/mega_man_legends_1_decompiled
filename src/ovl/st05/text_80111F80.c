/* DATA-OK: code, not data. The hex literals are record field offsets, masks, limits and flag values; the unit passed the hygiene check's 1024-literal limit
 * as more of its functions became C (the swarm run and lane 3 together). */
#include "common.h"
#include "gamehelpers.h"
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

/* The vector at index n of the record's f180 table, n a halfword the record holds (f3A: the game sets 3 or 5, the asm takes any value and the test feeds -2..5): the address is the record's +0x180 plus a
 * signed byte displacement of 8 * n, which stays inside the record, not a pointer formed from the array outside its bounds. */
#define F180_AT(obj, n) ((SVECTOR *)((u8 *)(obj) + 0x180 + (s32)(n) * 8)) /* PS1-layout */
extern u16 Game_stage;
void func_80052528(s32 arg0);
void func_80105C18(s32);
s32 func_8003648C(void *, u8 *);
void func_8001EC0C(void);
void func_8001F070(void);
void func_801168C0(StgRec *);
void func_801267B0(StgRec *, s32);
s16 func_8010FD18(StgRec *, s32);
void func_80053A30(void);
extern s8 D_800C1B10;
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
s32 func_80048C60(s16 *);
void Stg_entry_setup(void);
void func_80100B5C(StgHdlRec *arg0);
s32 func_8001A050(s32 arg0, StgPos *arg1);
extern u32 D_80137DA0;
void func_80100D90(StgHdlRec *h);
void func_8003187C(u8 *rec);
void func_801011A0(StgHdlRec *h);
void func_80101220(void);
void func_80101228(StgHdlRec *h);
void func_8002D320(u32, u32, s32);
s32 func_8002D404(u32, s32, s32, u32);
extern s8 D_8012E45C;
extern s8 D_8012E45D;
void func_8010127C(StgHdlRec *h);
void func_801013E0(StgHdlRec *arg0);
void func_801016E8(void);
u8 *func_80031418(void);
u8 *func_80031498(void);
void func_80030150(s32 *, s16 *);
void func_801016F0(void);
extern u8 D_800A395A;
extern u8 D_800A395B;
extern u8 D_8012E7FC[0x78];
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
void func_80101ED0(StgHdlRec *h);
typedef struct {
    u8 pad0[0xA];
    s16 fA;         /* 0x0A */
} StgHalfA;
STATIC_ASSERT(sizeof(StgHalfA) == 0xC, stghalfa_size);
void func_801028D0(s32);
void func_80101FC0(StgHdlRec *h);
extern s8 D_80137DC4;
extern s8 D_80137DC5;
extern s8 D_80137DC6;
extern s8 D_80137DD4;
extern s8 D_80137DD5;
extern s8 D_80137DD6;
void func_80102008(StgHdlRec *h);
void func_801028D0(s32 arg0);
void func_801020B4(StgHdlRec *h);
void func_80102130(StgHdlRec *h);
void func_80102150(StgHdlRec *h);
void func_8010216C(StgHdlRec *h);
void func_80102188(StgHdlRec *h);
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
void func_801021F4(StgHdlRec *arg0);
void func_80102374(StgHdlRec *h);
extern s8 D_800B5224[];
extern s16 D_80137DA8;
void func_801023AC(StgHdlRec *h);
void func_8010249C(StgHdlRec *h);
void func_80102854(StgHdlRec *h);
void func_801028B8(StgHdlRec *arg0);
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
void func_80103558(StgHdlRec *arg0);
void func_80103768(s32);
void func_801037CC(u8 *);
void func_80103560(StgHdlRec *h);
void func_80103744(StgRec *rec);
void func_80103610(StgHdlRec *h);
void func_80031988(u8 *arg0);
extern u8 D_800A3B40[];
extern u8 D_8012EF28[0x14];
void func_80103660(StgHdlRec *arg0);
extern u8 D_8012EF3C[];
void func_801036C8(StgHdlRec *h);
void func_80103734(void);
void func_8010373C(void);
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
void func_80103B10(TitleCtl *c);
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
void func_80107010(StgRec *arg0);
s32 func_80048E18();
s32 func_80107D68(void);
extern s32 D_80130984;
void func_80107054(TitleCtl *h);
void func_801070D0(TitleCtl *h);
void func_80107198(StgRec *arg0);
void func_80107258(StgRec *arg0);
void func_8010729C(void);
void func_80107320(StgRec *arg0);
void func_801073E0(TitleCtl *arg0);
void func_801074A8(TitleCtl *arg0);
void func_80107570(StgRec *arg0);
void func_801075B4(TitleCtl *h);
void func_80107660(StgRec *arg0);
void func_801076A4(StgRec *arg0);
void func_801076E8(TitleCtl *h);
void func_80107794(StgRec *arg0);
void func_801077D8(StgRec *arg0);
void func_8010781C(TitleCtl *h);
void func_801078C8(StgRec *arg0);
void func_8010790C(StgRec *arg0);
void func_80107950(TitleCtl *h);
s32 func_80107CC8(TitleCtl *c);
/* Creates two objects of the pool func_80031418 hands out: byte +0 = 1, +2 = 0x32, +3 and +4 = 0, +0xC = the index 0 or 1.
 * A full pool skips the object. */
u8 *func_80031734(void);
void func_80109E70(StgRec *arg0);
extern u32 D_80130AAC[];
void func_8010A814(ObjHdr *h);
void func_8010AC70(StgRec *h);
extern u32 D_80130AF0[];
void func_8010B814(StgRec *arg0);
extern u8 D_800C4C4F;
void func_800322A8(u8 *, s32, s32);
void func_80032488(void *);
void func_8010BAD0(StgRec *arg0);
extern u32 D_80130AFC[];
void func_8010BBC0(StgRec *arg0);
extern u32 D_80130B08[];
void func_8002C8CC(u8 *, s32, s32, s32);
void func_80032488(void *rec);
void func_8010BD0C(StgRec *arg0);
void func_8010BE44(u8 *arg0);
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
void func_8010D400(StgRec *arg0);
void func_8010D7B8(u8 *arg0);
extern u32 D_80131118[];
void func_8010D7D8(StgRec *arg0);
extern u8 D_80131128[][16];
s32 func_8010FCC8(s32);
void func_8010D814(StgRec *arg0);
s32 func_8010FC28(s32);
void func_8010D884(StgRec *arg0);
void func_8010D8F8(StgRec *arg0);
void func_8010D960(StgRec *arg0);
extern u32 D_80131168[];
void func_8010D97C(StgRec *arg0);
void func_8010D9B8(StgRec *arg0);
extern u8 D_801311D4[][16];
extern u8 D_80131194[];
s32 func_8010FCD8(u8);
extern u8 D_801311F4[];
void func_8010DA10(StgRec *arg0);
u8 Stg_player_in_front_box(StgRec *, s32, s32);
void func_8010DB74(StgRec *arg0);
void func_8010DC58(u8 *arg0);
s32 func_80031D5C(s32, s32, s32);
void func_8010DC80(StgRec *arg0);
void func_8010DCFC(StgRec *arg0);
void func_8010DD78(StgRec *arg0);
void func_8010DDDC(StgRec *arg0);
void func_8010DEC4(StgRec *arg0);
void func_8010DF80(StgRec *arg0);
void func_8010E024(StgRec *arg0);
extern u32 D_80131204[];
void func_8010E068(StgRec *arg0);
void func_8010E0A4(StgRec *arg0);
extern u8 D_80131230[][16];
extern u8 D_80131220[];
void func_8010E0D8(StgRec *arg0);
void func_8010E548(u8 *arg0);
void func_8010E570(StgRec *arg0);
void func_8010E618(StgRec *arg0);
extern u32 D_80131260[];
void func_8010E6A4(StgRec *arg0);
void func_8010E6E0(StgRec *arg0);
void func_8010EB04(u8 *arg0);
void func_8010EB2C(StgRec *arg0);
void func_8010EBD4(StgRec *arg0);
void func_8010EC38(StgRec *arg0);
extern u32 D_801312CC[];
void func_8010EC88(StgRec *arg0);
void func_80063BC8(s32, s32, s32, s32);
void func_8010ECC4(StgRec *arg0);
extern s8 D_800987B0[];
void func_8010EDB0(StgRec *arg0);
void func_8010EE84(StgRec *arg0);
u8 func_8010EF28(StgRec *);
void func_8010EFAC(StgRec *arg0);
extern u32 D_801312DC[];
void func_8010F070(StgRec *arg0);
void func_8010F0AC(StgRec *arg0);
void func_8010F198(StgRec *arg0);
void func_8010F26C(StgRec *arg0);
extern u32 D_801312E8[];
void func_8010F330(StgRec *arg0);
void func_8010F36C(StgRec *arg0);
void func_8010F4C0(StgRec *arg0);
void func_8010F510(StgRec *arg0);
extern u32 D_80131300[];
void func_8010F574(StgRec *arg0);
u32 func_8003A13C(void);
void func_8010F710(StgRec *arg0);
s32 Camera_move_end_scene_restore(void);
void func_8010F798(StgRec *arg0);
void func_8010F850(StgRec *arg0);
extern u8 D_800B51B9;
extern u8 D_800B51BA;
void func_8010F8A8(StgRec *arg0);
extern u32 D_80131314[];
void func_8010F97C(StgRec *arg0);
void func_8010F9B8(StgRec *arg0);
void func_8010FAA0(StgRec *arg0);
void func_8010FB20(StgRec *arg0);
extern u32 D_800B5334;
void func_8010FBC0(StgRec *arg0);
s32 func_8010FC28(s32 arg0);
s32 func_8010FCC8(s32 arg0);
s32 func_8010FCD8(u8 arg0);
extern u8 D_8013106C[];
s16 func_8010FD18(StgRec *arg0, s32 arg1);
extern u32 D_80131320[];
void func_8010FE10(StgRec *arg0);
extern u32 D_8013132C[];
void func_80031824(u8 *);
void func_80032304(u8 *, s32, s32);
void func_8003346C(u8 *);
void func_80051B68(u8 *, s32, s32, u32);
void func_8010FF58(StgRec *arg0);
void func_801100BC(u8 *arg0);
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
void func_8002C8CC(u8 *arg0, s32 arg1, s32 arg2, s32 arg3);
void func_80110B98(ObjHdr *h);
void func_80111430(u8 *arg0, u8 arg1);
void func_80111450(u8 *arg0, u8 arg1);
extern u32 D_8013136C[];
void func_801116F0(StgRec *arg0);
extern u32 D_80131398[];
extern u32 D_80138078;
extern u32 D_80138080;
/* Entry 1 of the mode table D_80131380 (the same step as func_8011214C, with a hand-over of the sub-state at the end): the flags bit 8 of the sub-record at +0x328 is set when func_800364B0
 * (the block at +0x34C, the object, the heading +0x56) says so and cleared otherwise, and the sub-state routine D_80131398[f09] runs. When it left bit 0 of the flags set, the next sub-state is
 * chosen from the one just done: sub-states 0, 6 and 8 (7 first sets D_80138078 = 0 and D_80138080 = 0xF0) go to 6 when bit 0 of the byte +0xE, bit 8 of the flags or bit 0 of the byte +0xF is
 * set (that bit 0 of +0xF is then cleared), else back to 0; 1 and 3 go to 3 under the same condition (bit 0 of +0xF cleared), else to 1; any other sub-state keeps its number. The halfword
 * +0xA is cleared and bit 0 of the flags too. The two counters at sub-record +0xA and +0x38 count down to 0. */
void func_80111F80(StgRec *obj) {
    St05Rec328 *sub = (St05Rec328 *)((u8 *)obj + 0x328); /* PS1-layout */
    u8 state;

    if (func_800364B0((u8 *)obj + 0x34C /* PS1-layout */, (u8 *)obj, obj->f56)) {
        sub->flags |= 0x100;
    } else {
        sub->flags &= 0xFEFF;
    }
    PS1_FN(StgFn, D_80131398[obj->f09])(obj);
    if (sub->flags & 1) {
        switch (obj->f09) {
        case 7:
            D_80138078 = 0;
            D_80138080 = 0xF0;
        case 0:
        case 6:
        case 8:
            if ((obj->f0E & 1) || (sub->flags & 0x100) || (obj->f0F & 1)) {
                state = 6;
                obj->f09 = state;
                obj->f0F &= 0xFE;
            } else {
                obj->f09 = 0;
            }
            break;
        case 1:
        case 3:
            /* matching form: each arm stores f09 and clears f0F bit 0 itself; hoisting the clear after the if, or sharing the sub-state in a variable, loses MATCH (tried, as in the 0/6/8 arm) */
            if ((obj->f0E & 1) || (sub->flags & 0x100) || (obj->f0F & 1)) {
                obj->f09 = 3;
                obj->f0F &= 0xFE;
            } else {
                obj->f09 = 1;
                obj->f0F &= 0xFE;
            }
            break;
        }
        *(u16 *)((u8 *)obj + 0xA) = 0; /* PS1-layout: the halfword over state and f0B */
        sub->flags &= 0xFFFE;
    }
    if (sub->fA != 0) {
        sub->fA--;
    }
    if (sub->f38 != 0) {
        sub->f38--;
    }
}

/* Entry 5 of the mode table D_80131380 (the mode of the objects whose table entry has bit 2 in its byte +0xF): the step of the sub-record at +0x328 by sub-state. It sets bit 8 of the
 * sub-record's flags when func_800364B0 (the block at +0x34C, the object, the heading +0x56) says so and clears it otherwise, runs the sub-state routine D_80131398[f09], and when the
 * routine left bit 0 of the flags set it goes back to sub-state 1 (halfword +0xA cleared, bit 0 cleared). The two counters at sub-record +0xA and +0x38 count down to 0. */
void func_8011214C(StgRec *obj) {
    St05Rec328 *sub = (St05Rec328 *)((u8 *)obj + 0x328); /* PS1-layout */

    if (func_800364B0((u8 *)obj + 0x34C /* PS1-layout */, (u8 *)obj, obj->f56)) {
        sub->flags |= 0x100;
    } else {
        sub->flags &= 0xFEFF;
    }
    PS1_FN(StgFn, D_80131398[obj->f09])(obj);
    if (sub->flags & 1) {
        obj->f09 = 1;
        *(u16 *)((u8 *)obj + 0xA) = 0; /* PS1-layout: the halfword over state and f0B */
        sub->flags &= 0xFFFE;
    }
    if (sub->fA != 0) {
        sub->fA--;
    }
    if (sub->f38 != 0) {
        sub->f38--;
    }
}

/* Mode 2 of the stage object's mode table D_80131380: gives the object's pool slot back and then the slot of the object linked at +0x36C. The link is 0 when the allocation
 * of that companion failed (the pool was full); the original then still runs func_80031824 on address 0 (PS1_P_LOW, as the companion update in func_80111898 does). */
void func_80112230(StgRec *arg0) {
    func_80031824((u8 *)arg0);
    func_80031824(PS1_P_LOW(u8, *(u32 *)((u8 *)arg0 + 0x36C))); /* PS1-layout: the link word at +0x36C (the member f36C is two bytes wide) */
}

void func_80112264(StgRec *arg0) {
    func_80112284(arg0);
}

extern s16 D_80137F30[4];
extern s32 D_80137F38[4];
/* The work of sub-state 0 of D_80131398 (func_80112264 calls it): the approach of the stage object to the object linked at +0x35C, by its own state +0xA. State 0
 * (first frame): state 1, animation 0, the halfword +0x330 cleared and the countdown at sub-record +4 set to 0x20; the target's 16-bit position (+0x14) and its fixed-point words (+0x1C..+0x28)
 * go to the scratch globals D_80137F30 / D_80137F38, func_8002FFC4 moves that position by 0x100 along the target's heading +0x56, and the turn rate +0x66 is the heading to the target
 * (func_80031BEC from the object to the scratch position, limit 0x800) divided by 32. State 1: the countdown at sub-record +4 steps down; while it is not negative the heading +0x56 turns
 * by +0x66, else the object goes to state 2 and takes the heading of the near-object entry at sub-record +0x34. State 2: only the last test. Last (states 0 to 2): bit 0 of the sub-record's
 * flags is set when bit 8 of the flags or bit 0 of +0xF or bit 0 of +0xE is set. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with a comment that justifies the code by the compiler's output (D10) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_80112284(StgRec *obj) {
    St05Rec328 *sub = (St05Rec328 *)((u8 *)obj + 0x328); /* PS1-layout */

    switch (obj->state) {
    case 0:
        obj->state++;
        obj->fAC = 0;
        obj->f330 = 0;
        obj->f32C = 0x20;
        /* matching form: the link word at +0x35C is loaded again at each of the three uses below, not kept in a local pointer; a target-pointer local changes the register allocation and loses MATCH (the original reloads it) */
        *(St05P8 *)D_80137F30 = *(St05P8 *)(PS1_P(u8, *(u32 *)((u8 *)obj + 0x35C)) + 0x14); /* PS1-layout: the link is a word (StgRec types its low half f35C) */
        *(St05P16 *)D_80137F38 = *(St05P16 *)(PS1_P(u8, *(u32 *)((u8 *)obj + 0x35C)) + 0x1C); /* PS1-layout */
        func_8002FFC4(D_80137F30, D_80137F38, *(s16 *)(PS1_P(u8, *(u32 *)((u8 *)obj + 0x35C)) + 0x56), 0x100, 0, 0); /* PS1-layout */
        obj->f66 = func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)D_80137F30, obj->f56, 0x800) >> 5;
        /* fallthrough */
    case 1:
        if ((s16)(sub->f4.h = sub->f4.h - 1) < 0) {
            obj->state++;
            obj->f56 = PS1_P(StgRec, sub->f34)->f56;
        } else {
            obj->f56 = (obj->f56 + obj->f66) & 0xFFF;
        }
        /* fallthrough */
    case 2:
        if ((sub->flags & 0x100) || (obj->f0F & 1) || (obj->f0E & 1)) {
            sub->flags |= 1;
        }
        break;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text_80111F80", func_80112284);
#endif

extern u32 D_80138094;
void func_8002FEA4(u8 *, s32, s32, s32);
u8 *func_80031618(void);
/* Sub-state 2 of the sub-record at +0x328 (D_80131398[2], so StgFn; f09 = 2): the throw. No store of 2 into f09 of this object class exists in the overlay's C or asm, and the set-up func_80111CEC
 * overwrites any creation value with 1, 3 or 4 [A]; it was reached by setting f09 = 2 with gdb on a live object of mode 1 (docs/pc-card-t9.md, T9zf). State 0: state 1, the animation byte +0xAC = 0xA, the sub-record's
 * countdown +4 = 0x3C and +8 = 0, bit 6 of the flags, the heading +0x56 = the heading of the object linked at +0x35C, func_80052528 on the object, and the byte +9 = 0xF in the object linked at +0x36C.
 * State 1 (also the rest of state 0): when the countdown is 0x2B the flags' bit 7 is cleared and the companion (sub-record +0x44) is restarted: mode 0, bytes +3 and +4 = 1, the heading of the near-object
 * entry at sub-record +0x34, its position the vector +0x188 of the object (and the fixed-point words +0x1C..+0x24 from it), func_8002FEA4 with -0x300, -0x400, and the effect 0xE4 at the object. Each frame the
 * countdown steps down; below 0: with bit 6 of the byte +0xF the record D_80138094 names gets the byte +9 = 3, the halfword +0xA = 0, the object's position (+0x14, 8 bytes) and the four words +0x1C..+0x28;
 * a new object (func_80031618: byte +0 = 5, +2 = 0x80, +3 = 0x42, its position the vector +0x180 of the object) is linked at sub-record +0x4C (none free: nothing); with bit 9 of the flags the
 * object is given back (func_80031824); the byte +0xF is cleared and the bits 0 and 1 of the byte +0. */
void func_80112444(StgRec *obj) {
    St05Rec328 *sub = (St05Rec328 *)((u8 *)obj + 0x328); /* PS1-layout */
    u16 heading;

    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->fAC = 0xA;
        heading = PS1_P(StgRec, *(u32 *)((u8 *)obj + 0x35C))->f56; /* PS1-layout */
        obj->f32C = 0x3C;
        obj->f330 = 0;
        sub->flags |= 0x40;
        obj->f56 = heading;
        func_80052528(PS1_A(obj));
        PS1_P(u8, *(u32 *)((u8 *)obj + 0x36C))[9] = 0xF; /* PS1-layout */
    case 1:
        if (sub->f4.h == 0x2B) {
            sub->flags &= 0xFF7F;
            PS1_P(StgRec, sub->f44)->f08 = 0;
            PS1_P(StgRec, sub->f44)->f03 = 1;
            PS1_P(StgRec, sub->f44)->f04 = 1;
            PS1_P(StgRec, sub->f44)->f56 = PS1_P(StgRec, sub->f34)->f56;
            *(St05P8 *)&PS1_P(StgRec, sub->f44)->pos = *(St05P8 *)&obj->f180[1]; /* PS1-layout */
            PS1_P(StgRec, sub->f44)->f1C = (u32)PS1_P(StgRec, sub->f44)->pos.x << 16;
            PS1_P(StgRec, sub->f44)->f20 = (u32)PS1_P(StgRec, sub->f44)->pos.y << 16;
            PS1_P(StgRec, sub->f44)->f24 = (u32)PS1_P(StgRec, sub->f44)->pos.z << 16;
            func_8002FEA4(PS1_P(u8, sub->f44), -0x300, -0x400, 0);
            func_8001A050(0xE4, &obj->pos);
        }
        sub->f4.h--;
        if (sub->f4.h < 0) {
            if (obj->f0F & 0x40) {
                PS1_P(u8, D_80138094)[9] = 3;
                ((StgStateHw *)PS1_P(u8, D_80138094))->state_f0B = 0;
                *(St05P8 *)(PS1_P(u8, D_80138094) + 0x14) = *(St05P8 *)&obj->pos; /* PS1-layout */
                *(St05P16 *)(PS1_P(u8, D_80138094) + 0x1C) = *(St05P16 *)((u8 *)obj + 0x1C); /* PS1-layout: the four words at 0x1C..0x28 */
            }
            sub->f4C = PS1_A(func_80031618());
            if (sub->f4C != 0) {
                *PS1_P(u8, sub->f4C) = 5;
                PS1_P(StgRec, sub->f4C)->f02 = 0x80;
                PS1_P(StgRec, sub->f4C)->f03 = 0x42;
                *(St05P8 *)(PS1_P(u8, sub->f4C) + 0x38) = *(St05P8 *)&obj->f180[0]; /* PS1-layout */
            }
            if (sub->flags & 0x200) {
                func_80031824((u8 *)obj);
            }
            obj->f0F = 0;
            obj->f00 &= 0xFC;
        }
        break;
    }
}

extern u32 D_801380A0[];
extern u32 D_801380A4;
extern u32 D_801380A8;
extern s32 D_80138024;
extern u8 D_801313D4[];
extern u8 D_800B51B0[];
/* Sub-state 3 of the sub-record at +0x328 (D_80131398[3], f09 = 3; the part that turns toward the player and drops a shot): the sub-record's word +0x54 is set to the address
 * of the player's record every frame. State 0 starts it: state 1, counter +8 cleared, flags bit 2, func_80036470 on the block at sub-record +0x24, the halfword +6 set to 0x5A, and bit 0 of the byte +0xF
 * of the three objects D_801380A0 / D_801380A4 / D_801380A8 set. State 1 picks the side: the turn (func_80031BEC from the object to the player's position +0x14, limit 0x800) decides between the
 * vector index 3 (negative; the pitch angle is the halfword at sub-record +0x40) and 5 (the one at +0x42), whose address goes to +0x3C. State 2 turns the heading +0x56 (limit 0x20) and that pitch angle (func_80031CA4,
 * limit 0x10) toward the vector at +0x3E8 of the player's record; when sub-record +0x38 is 0 and both turns came to less than their limits, state 3 and the countdown +4 is read from the byte table D_801313D4
 * by the byte +3. State 3 keeps turning the pitch; when D_80138024 equals the byte +3, +0x38 is 0 and +0x80 is below 0xC80000, a shot object (func_80031518: byte +0 = 1, +2 = 0x2E, +3 = 0x40 or 0x41
 * by the side, the heading and the pitch angle plus 0x400 as +0x64 / +0x66, the vector copied as its position and as its 16.16 position, sound 0xE3) is made and +0x38 set to 5; then the countdown
 * +4 runs out, and either state 4 comes (+4 = 0x1E) or, when D_80138024 is another number, the flags bit 0 is set and the byte +0xF bit 0 cleared. State 4 counts +4 down and, below 0, sets the flags bit 0, steps
 * D_80138024 modulo 3 and clears the byte +0xF bit 0. Named Stg_turn_shoot_substate since m7-swfix16 (from the behaviour: it turns a vector of the object toward the player and drops a shot; which stage object this is
 * is not known). Matching: the shot's byte +3 is stored in each branch of an if/else on the side (each branch reads the shot's address +0x50 again);
 * from a local after the if, the FUNCTIONAL form: 18 differing lines, 1156 vs 1164 B. Equivalence test (kept): src/pc/functest/st05_Stg_turn_shoot_substate.c. */
void Stg_turn_shoot_substate(StgRec *obj) {
    St05Rec328 *sub = (St05Rec328 *)((u8 *)obj + 0x328); /* PS1-layout */
    s32 yaw;
    u16 pitch; /* u16: the turn's result is truncated where the asm keeps it (s32 or u32: 21 differing lines, 1160 vs 1164 B) */
    u16 *ang;

    sub->f54 = PS1_A(D_800B51B0);
    switch (obj->state) {
    case 0:
        obj->state = 1;
        sub->f8 = 0;
        sub->flags |= 4;
        func_80036470((u8 *)sub + 0x24);
        sub->f4.hs[1] = 0x5A;
        PS1_P(u8, D_801380A0[0])[0xF] |= 1;
        PS1_P(u8, D_801380A4)[0xF] |= 1;
        PS1_P(u8, D_801380A8)[0xF] |= 1;
    case 1:
        if (func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)(PS1_P(u8, sub->f54) + 0x14), obj->f56, 0x800) < 0) {
            sub->f3A = 3;
            sub->f3C = PS1_A(&sub->f40[0]);
        } else {
            sub->f3A = 5;
            sub->f3C = PS1_A(&sub->f40[1]);
        }
        obj->state = 2;
    case 2:
        /* f3A is 3 or 5 in the game, but the asm takes any halfword (the functest feeds -2..5): the vector is F180_AT, a byte displacement inside the record (see its definition) */
        yaw = func_80031BEC(F180_AT(obj, sub->f3A), (SVECTOR *)(PS1_P(u8, sub->f54) + 0x3E8 /* PS1-layout: the player's vector */), obj->f56, 0x20);
        obj->f56 = (obj->f56 + yaw) & 0xFFF;
        pitch = func_80031CA4(F180_AT(obj, sub->f3A), (SVECTOR *)(PS1_P(u8, sub->f54) + 0x3E8 /* PS1-layout: the player's vector */), *PS1_P(s16, sub->f3C), 0x10);
        ang = PS1_P(u16, sub->f3C);
        *ang = (*ang + pitch) & 0xFFF;
        if (sub->f38 == 0) {
            if ((s16)yaw >= 0 ? (s16)yaw < 0x20 : -(s16)yaw < 0x20) {
                if ((s16)pitch >= 0 ? (s16)pitch < 0x10 : -(s16)pitch < 0x10) {
                    obj->state = 3;
                    sub->f4.h = D_801313D4[obj->f03];
                }
            }
        }
        break;
    case 3:
        pitch = func_80031CA4(F180_AT(obj, sub->f3A), (SVECTOR *)(PS1_P(u8, sub->f54) + 0x3E8 /* PS1-layout: the player's vector */), *PS1_P(s16, sub->f3C), 0x10);
        ang = PS1_P(u16, sub->f3C);
        *ang = (*ang + pitch) & 0xFFF;
        if (D_80138024 == obj->f03 && sub->f38 == 0 && (u32)obj->f80 <= 0xC7FFFF) {
            sub->f50 = PS1_A(func_80031518());
            /* the shot's address is read from +0x50 again for every store, as the asm does (cached in a local: 50 differing lines, 1108 vs 1164 B; tools/diff.py on the built tree after that temporary edit) */
            if (sub->f50 != 0) {
                PS1_P(StgRec, sub->f50)->f00 = 1;
                PS1_P(StgRec, sub->f50)->f02 = 0x2E;
                if (sub->f3A == 3) {
                    PS1_P(StgRec, sub->f50)->f03 = 0x40;
                } else {
                    PS1_P(StgRec, sub->f50)->f03 = 0x41;
                }
                PS1_P(StgRec, sub->f50)->f64 = obj->f56;
                PS1_P(StgRec, sub->f50)->f66 = (*PS1_P(u16, sub->f3C) + 0x400) & 0xFFF;
                *(St05P8 *)&PS1_P(StgRec, sub->f50)->pos = *(St05P8 *)F180_AT(obj, sub->f3A);
                PS1_P(StgRec, sub->f50)->f1C = (u32)PS1_P(StgRec, sub->f50)->pos.x << 16;
                PS1_P(StgRec, sub->f50)->f20 = (u32)PS1_P(StgRec, sub->f50)->pos.y << 16;
                PS1_P(StgRec, sub->f50)->f24 = (u32)PS1_P(StgRec, sub->f50)->pos.z << 16;
                sub->f38 = 5;
                func_8001A050(0xE3, &obj->pos);
            }
        }
        if (sub->f4.h != 0) {
            sub->f4.h--;
            break;
        }
        if (D_80138024 == obj->f03) {
            obj->state++;
            sub->f4.h = 0x1E;
            break;
        }
        sub->flags |= 1;
        obj->f0F &= 0xFE;
        break;
    case 4:
        sub->f4.h--;
        if (sub->f4.h < 0) {
            sub->flags |= 1;
            D_80138024 = (D_80138024 + 1) % 3;
            obj->f0F &= 0xFE;
        }
        break;
    }
}

extern u32 D_801313C8[];
extern u8 D_801313D8[];
/* Sub-state 6 of the sub-record at +0x328 (D_80131398[6], f09 = 6; the second turn-and-shoot part). No store of 6 into f09 comes from outside func_80111F80's hand-over
 * (from sub-state 0, 6, 7 or 8 when a hit is pending), and the set-up func_80111CEC forces 1, 3 or 4 [A]; it was reached by setting f09 = 6 with gdb on a live object of mode 1 (docs/pc-card-t9.md, T9zf). As in sub-state 3 the
 * sub-record's word +0x54 is set to the address of the player's record first. Steps 0 to 3 of the byte +0xA: 0 starts it (state 1, counter +8 cleared, flags bit 2, func_80036470 on the block at +0x34C, the halfword
 * +6 = 0x5A); 1 picks the side by the turn toward the player (vector index 3, angle +0x40, or 5, angle +0x42); 2 turns the heading (limit 0x20) and that angle (limit 0x10) toward the player's vector +0x3E8 and, when
 * the counter +0x38 is 0 and both turns came to less than their limits, goes to 3 with the countdown +4 from the byte table D_801313D8 by the byte +3; 3 keeps turning the angle and, when +0x38 is 0 and the
 * word +0x80 is below D_801313C8[byte +3], makes a shot object like sub-state 3's (func_80031518: byte +0 = 1, +2 = 0x2E, +3 = 0x40 or 0x41 by the side, +0x64 = the heading, +0x66 = the angle + 0x400, the vector
 * as its position, sound 0xE3, +0x38 = 5); the countdown +4 steps down and below 0 the step goes back to 1, +0x38 = 0x2D and, unless the flags have bit 8, bit 0 of the flags is set. Then, whatever the step, unless bit 6 of the
 * byte +0xF or bit 9 of the flags is set or the halfword +6 is not 0, the phase byte +0xB (0 to 4) runs: 0 waits until the word +0x80 is at most 0x200000 and func_80031DCC (main) says 0 (object, near-object heading, 0x600,
 * player, player heading, 0x800), then phase 1 with bits 3 and 7 of the byte +0xE, the 8 bytes +0x54 of the object copied to the companion (+0x44), its height +0x16 = the object's +0x182 - 0xD0 (and the word +0x20 from it);
 * 1 sound 0xDF, phase 2, the counter +0xC = 8, +0xAC = 1; 2 counts +0xC down and at 0 goes to phase 3 with the companion's byte +9 = 0x11 and halfword +0xA = 0; 3 waits for the companion's byte +0xD to be 1, then phase 4,
 * +0xC = 8, +0xAC = 2; 4 counts +0xC down and at 0 goes to phase 0 with +0xAC = 0, bit 7 of the byte +0xE cleared, the halfword +6 = 0x5A and bit 3 of the byte +0xE cleared. Last, the halfword +6 counts down to 0. */
void func_80112B58(StgRec *obj) {
    St05Rec328 *sub = (St05Rec328 *)((u8 *)obj + 0x328); /* PS1-layout */
    s32 yaw;
    u16 pitch; /* NEEDED: `pitch` stays u16: as u32 it changes 23 differing lines, size 1448 -> 1444 B */
    u16 *ang;
    u8 *shot;

    sub->f54 = PS1_A(D_800B51B0);
    switch (obj->state) {
    case 0:
        obj->state = 1;
        sub->f8 = 0;
        sub->flags |= 4;
        func_80036470((u8 *)obj + 0x34C); /* PS1-layout */
        sub->f4.hs[1] = 0x5A;
    case 1:
        if (func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)(PS1_P(u8, sub->f54) + 0x14), obj->f56, 0x800) < 0) {
            sub->f3A = 3;
            sub->f3C = PS1_A(&sub->f40[0]);
        } else {
            sub->f3A = 5;
            sub->f3C = PS1_A(&sub->f40[1]);
        }
        obj->state = 2;
    case 2:
        /* f3A is 3 or 5 in the game, but the asm takes any halfword (the functest feeds -2..5): the vector is F180_AT, a byte displacement inside the record (see its definition) */
        yaw = func_80031BEC(F180_AT(obj, sub->f3A), (SVECTOR *)(PS1_P(u8, sub->f54) + 0x3E8 /* PS1-layout: the player's vector */), obj->f56, 0x20);
        obj->f56 = (obj->f56 + yaw) & 0xFFF;
        pitch = func_80031CA4(F180_AT(obj, sub->f3A), (SVECTOR *)(PS1_P(u8, sub->f54) + 0x3E8 /* PS1-layout: the player's vector */), *PS1_P(s16, sub->f3C), 0x10);
        ang = PS1_P(u16, sub->f3C);
        *ang = (*ang + pitch) & 0xFFF;
        if (sub->f38 == 0) {
            if ((s16)yaw >= 0 ? (s16)yaw < 0x20 : -(s16)yaw < 0x20) {
                if ((s16)pitch >= 0 ? (s16)pitch < 0x10 : -(s16)pitch < 0x10) {
                    obj->state = 3;
                    sub->f4.h = D_801313D8[obj->f03];
                }
            }
        }
        break;
    case 3:
        pitch = func_80031CA4(F180_AT(obj, sub->f3A), (SVECTOR *)(D_800B51B0 + 0x3E8 /* PS1-layout: the player's vector */), *PS1_P(s16, sub->f3C), 0x10);
        ang = PS1_P(u16, sub->f3C);
        *ang = (*ang + pitch) & 0xFFF;
        if (sub->f38 == 0 && (u32)obj->f80 < D_801313C8[obj->f03]) {
            shot = func_80031518();
            sub->f50 = PS1_A(shot);
            if (shot != 0) {
                *shot = 1;
                PS1_P(StgRec, sub->f50)->f02 = 0x2E;
                /* matching form: the if/else with a store in each arm; a conditional expression (f03 = cond ? 0x40 : 0x41) is 16 bytes shorter and does not match (tried) */
                if (3 == obj->f362) {
                    PS1_P(StgRec, sub->f50)->f03 = 0x40;
                } else {
                    PS1_P(StgRec, sub->f50)->f03 = 0x41;
                }
                PS1_P(StgRec, sub->f50)->f64 = obj->f56;
                PS1_P(StgRec, sub->f50)->f66 = (*PS1_P(u16, sub->f3C) + 0x400) & 0xFFF;
                *(St05P8 *)&PS1_P(StgRec, sub->f50)->pos = *(St05P8 *)F180_AT(obj, sub->f3A);
                PS1_P(StgRec, sub->f50)->f1C = (u32)PS1_P(StgRec, sub->f50)->pos.x << 16;
                PS1_P(StgRec, sub->f50)->f20 = (u32)PS1_P(StgRec, sub->f50)->pos.y << 16;
                PS1_P(StgRec, sub->f50)->f24 = (u32)PS1_P(StgRec, sub->f50)->pos.z << 16;
                sub->f38 = 5;
                func_8001A050(0xE3, &obj->pos);
            }
        }
        sub->f4.h--;
        if (sub->f4.h < 0) {
            obj->state = 1;
            sub->f38 = 0x2D;
            if (!(sub->flags & 0x100)) {
                sub->flags |= 1;
            }
        }
        break;
    }
    if (!(obj->f0F & 0x40) && !(sub->flags & 0x200) && sub->f4.hs[1] == 0) {
        switch (obj->f0B) {
        case 0:
            if ((u32)obj->f80 > 0x200000) {
                break;
            }
            if (func_80031DCC((VECTOR *)((u8 *)obj + 0x1C /* PS1-layout */), PS1_P(StgRec, sub->f34)->f56, 0x600, (VECTOR *)(PS1_P(u8, sub->f54) + 0x1C /* PS1-layout */), PS1_P(StgRec, sub->f54)->f56, 0x800) != 0) {
                break;
            }
            obj->f0B = 1;
            obj->f0E |= 0x88;
            *(St05P8 *)(PS1_P(u8, sub->f44) + 0x54) = *(St05P8 *)((u8 *)obj + 0x54); /* PS1-layout: the 8 bytes at +0x54 */
            PS1_P(StgRec, sub->f44)->pos.y = (u16)obj->f180[0].vy - 0xD0;
            PS1_P(StgRec, sub->f44)->f20 = (u32)PS1_P(StgRec, sub->f44)->pos.y << 16;
        case 1:
            obj->f0B = 2;
            obj->f0C = 8;
            obj->fAC = 1;
            func_8001A050(0xDF, &obj->pos);
        case 2:
            obj->f0C--;
            if (obj->f0C != 0) {
                break;
            }
            obj->f0B = 3;
            PS1_P(StgRec, sub->f44)->f09 = 0x11;
            ((StgStateHw *)PS1_P(u8, sub->f44))->state_f0B = 0;
            break;
        case 3:
            if (PS1_P(StgRec, sub->f44)->f0D == 1) {
                obj->f0B = 4;
                obj->f0C = 8;
                obj->fAC = 2;
            }
            break;
        case 4:
            obj->f0C--;
            if (obj->f0C != 0) {
                break;
            }
            obj->f0B = 0;
            obj->fAC = 0;
            obj->f0E &= 0x7F;
            sub->f4.hs[1] = 0x5A;
            obj->f0E &= 0xF7;
            break;
        }
    }
    if (sub->f4.hs[1] != 0) {
        sub->f4.hs[1]--;
    }
}

/* Sub-state 7 of the sub-record at +0x328 (D_80131398[7], so StgFn): selected by f09 = 7; no store of 7 into f09 of this object class was found in the overlay's C or asm (the 7 and 8 of func_8010FBC0 and func_80116254 belong to the classes with the sub-record at +0x348 and +0x308 and their own tables), so the byte can only come from the object's creation data [A] (docs/pc-card-t9.md, T9ze). State 0 sets the state 1, the byte +0xAC to 1 and
 * clears the counter +8 of the sub-record; state 1 turns the heading +0x56 toward the vector +0x14 of the object D_801380A0 holds for the byte +0xD (func_80031BEC, limit 0x20) and, when the turn
 * comes to 0, goes to state 2 with bit 4 of the byte +0xE set; state 2 waits until that object has the bit 4 of its byte +0xE (state 3) and counts the halfword +0xCA down while it is not 0; state 3
 * does the countdown and, at 0, goes to state 4 with the byte +0xF bit 6 set, +0xAC = 2, the sub-record's halfword +4 = 8 and, in the record D_80138094 names, the byte +9 = 1 and the halfword +0xA = 0;
 * state 4 counts the halfword +4 down and, below 0, clears the byte +0xAC and the bits 1 and 4 of the byte +0xE and sets the sub-record's flags bit 0. */
void func_80113100(StgRec *obj) {
    St05Rec328 *sub = (St05Rec328 *)((u8 *)obj + 0x328); /* PS1-layout */
    s32 yaw;

    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->fAC = 1;
        sub->f8 = 0;
    case 1:
        yaw = func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)(PS1_P(u8, D_801380A0[obj->f0D]) + 0x14), obj->f56, 0x20);
        obj->f56 = (obj->f56 + yaw) & 0xFFF;
        if ((s16)yaw < 0) {
            break;
        }
        if ((s16)yaw != 0) {
            break;
        }
        obj->state = 2;
        obj->f0E |= 0x10;
    case 2:
        if (PS1_P(u8, D_801380A0[obj->f0D])[0xE] & 0x10) {
            obj->state = 3;
        }
        if (*(s16 *)((u8 *)obj + 0xCA) != 0) { /* PS1-layout: the halfword countdown at +0xCA (fCA is its low byte) */
            *(s16 *)((u8 *)obj + 0xCA) = *(s16 *)((u8 *)obj + 0xCA) - 1;
        }
        break;
    case 3:
        if (*(s16 *)((u8 *)obj + 0xCA) == 0) { /* PS1-layout */
            obj->state = 4;
            obj->f0F |= 0x40;
            obj->fAC = 2;
            sub->f4.h = 8;
            PS1_P(u8, D_80138094)[9] = 1;
            ((StgStateHw *)PS1_P(u8, D_80138094))->state_f0B = 0;
        } else {
            *(s16 *)((u8 *)obj + 0xCA) = *(s16 *)((u8 *)obj + 0xCA) - 1; /* PS1-layout */
        }
        break;
    case 4:
        sub->f4.h--;
        if (sub->f4.h < 0) {
            obj->fAC = 0;
            obj->f0E &= 0xED;
            sub->flags |= 1;
        }
        break;
    }
}

/* Sub-state 8 of the sub-record at +0x328 (D_80131398[8], so StgFn): selected by f09 = 8, which no store in the overlay's C or asm gives to this object class either (see func_80113100) [A] (docs/pc-card-t9.md, T9ze). State 0 sets the state 1, the byte +0xAC to 1, the sub-record's
 * counter +8 to 0, its countdown +4 to 8 and bit 7 of the byte +0xE; state 1 turns the heading +0x56 toward the vector +0x14 of the object D_801380A0 holds for the byte +0xD (func_80031BEC, limit 0x20)
 * while the countdown runs down, and when it is 0 and the turn comes to 0 and that object has bit 4 or bit 6 in its byte +0xE, goes to state 2: the companion (the sub-record's address at +0x44) gets the byte
 * +0xE = the byte +0xD, the 8 bytes +0x54 of the object, the height +0x16 = the object's halfword +0x182 - 0xD0 (also as the word +0x20 shifted up by 16), the byte +9 = 0x12 and the halfword +0xA = 0; state 2
 * waits until the object linked at +0x36C has the byte +0xD equal to 1, then state 3, +0xAC = 2, countdown 8, bit 4 of the byte +0xE; state 3 counts down and below 0 clears +0xAC, bit 7 and bits 1 and 4 of the
 * byte +0xE and sets the sub-record's flags bit 0. */
void func_801132AC(StgRec *obj) {
    St05Rec328 *sub = (St05Rec328 *)((u8 *)obj + 0x328); /* PS1-layout */
    s32 yaw;

    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->fAC = 1;
        sub->f8 = 0;
        sub->f4.h = 8;
        obj->f0E |= 0x80;
    case 1:
        yaw = func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)(PS1_P(u8, D_801380A0[obj->f0D]) + 0x14), obj->f56, 0x20);
        obj->f56 = (obj->f56 + yaw) & 0xFFF;
        if (sub->f4.h == 0) {
            if ((s16)yaw >= 0) {
                if ((s16)yaw == 0) {
                    if (PS1_P(u8, D_801380A0[obj->f0D])[0xE] & 0x50) {
                        obj->state = 2;
                        PS1_P(StgRec, sub->f44)->f0E = obj->f0D;
                        *(St05P8 *)(PS1_P(u8, sub->f44) + 0x54) = *(St05P8 *)((u8 *)obj + 0x54); /* PS1-layout: the 8 bytes at +0x54 */
                        PS1_P(StgRec, sub->f44)->pos.y = (u16)obj->f180[0].vy - 0xD0;
                        PS1_P(StgRec, sub->f44)->f20 = (u32)PS1_P(StgRec, sub->f44)->pos.y << 16;
                        PS1_P(StgRec, sub->f44)->f09 = 0x12;
                        ((StgStateHw *)PS1_P(u8, sub->f44))->state_f0B = 0;
                    }
                }
            }
        } else {
            sub->f4.h--;
        }
        break;
    case 2:
        if (PS1_P(StgRec, *(u32 *)((u8 *)obj + 0x36C))->f0D == 1) { /* PS1-layout: the link word at +0x36C */
            obj->state = 3;
            obj->fAC = 2;
            sub->f4.h = 8;
            obj->f0E |= 0x10;
        }
        break;
    case 3:
        sub->f4.h--;
        if (sub->f4.h < 0) {
            obj->fAC = 0;
            obj->f0E &= 0x7F;
            sub->flags |= 1;
            obj->f0E &= 0xED;
        }
        break;
    }
}

extern u8 D_800B51B0[];
/* Sub-state 4 of func_8011214C (the sub-state table D_80131398, entry 4): the part turns toward the player. The sub-record's word +0x54 is set to the address of the player's
 * record every frame, and the target is the vector at +0x3E8 in it. The step byte +0xA is 0 until bit 3 of the byte +0xF of the near-object entry (sub-record +0x34) is set, then
 * 1: the counters at sub-record +0x38 (7) and +0x8 (0) are set, bit 2 of the flags is set and the sounds 0xE1 and 0xE2 play at the object's position; step 2 is the turning:
 * the heading +0x56 turns toward the target by up to 0x80 per frame (func_80031BEC) and the two pitch angles at sub-record +0x40 and +0x42 (func_80031CA4, from the vectors
 * at +0x198 and +0x1A8) the same; when all three steps are 0 the sub-state becomes 5 and the step 0. */
void func_801134E0(StgRec *obj) {
    St05Rec328 *sub = (St05Rec328 *)((u8 *)obj + 0x328); /* PS1-layout */
    s32 yaw;
    s32 pitch_a;
    s32 pitch_b;

    sub->f54 = PS1_A(D_800B51B0);
    switch (obj->state) {
    case 0:
        if (!(PS1_P(u8, sub->f34)[0xF] & 8)) {
            break;
        }
        /* fall through */
    case 1:
        obj->state++;
        sub->f38 = 7;
        sub->f8 = 0;
        sub->flags |= 4;
        func_8001A050(0xE1, &obj->pos);
        func_8001A050(0xE2, &obj->pos);
        /* fall through */
    case 2:
        yaw = func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)(PS1_P(u8, sub->f54) + 0x3E8 /* PS1-layout: the player's vector */), obj->f56, 0x80);
        obj->f56 = (obj->f56 + yaw) & 0xFFF;
        pitch_a = func_80031CA4((SVECTOR *)&obj->f180[3], (SVECTOR *)(PS1_P(u8, sub->f54) + 0x3E8 /* PS1-layout: the player's vector */), sub->f40[0], 0x80);
        sub->f40[0] = (sub->f40[0] + pitch_a) & 0xFFF;
        pitch_b = func_80031CA4((SVECTOR *)&obj->f180[5], (SVECTOR *)(PS1_P(u8, sub->f54) + 0x3E8 /* PS1-layout: the player's vector */), sub->f40[1], 0x80);
        sub->f40[1] = (sub->f40[1] + pitch_b) & 0xFFF;
        if ((s16)yaw == 0 && (s16)pitch_a == 0 && (s16)pitch_b == 0) {
            obj->f09 = 5;
            *(u16 *)((u8 *)obj + 0xA) = 0; /* PS1-layout: the halfword over state and f0B */
        }
        break;
    }
}

/* Entry 5 of the sub-state table D_80131398 (the stage object with the sub-record at +0x328; the turn of func_801134E0 is entry 4):
 * the two sounds of its part. Argument: the object. State 0 looks at the flag byte at +0xF of the record that sub +0x34 points
 * to: bit 0x20 sends the object to f08 = 1, f09 = 3 (state byte cleared); bit 0x10 starts the first phase. The first phase (state 1)
 * sets fAC = 1, an eight-frame countdown in sub f4, clears sub f8 and the bit 0x10, and plays sound 0xDF at the object; state 2 waits
 * until the bit 0x10 comes again, clears it, and state 3 plays sound 0xE0 (fAC = 2, another eight frames); state 4 counts them
 * down and then sets fAC = 0 and the state back to 0. What the linked record is was not seen. */
void func_8011366C(StgRec *obj) {
    St05Rec328 *sub = (St05Rec328 *)((u8 *)obj + 0x328); /* PS1-layout */
    u8 b;

    switch (obj->state) {
    case 0:
        b = PS1_P(u8, sub->f34)[0xF];
        if (b & 0x20) {
            obj->f08 = 1;
            obj->f09 = 3;
            ((StgStateHw *)obj)->state_f0B = 0;
            break;
        }
        if (!(b & 0x10)) {
            break;
        }
        /* fall through */
    case 1:
        obj->fAC = 1;
        obj->state++;
        sub->f4.h = 8;
        sub->f8 = 0;
        PS1_P(u8, sub->f34)[0xF] &= 0xEF;
        func_8001A050(0xDF, &obj->pos);
        /* fall through */
    case 2:
        if (!(PS1_P(u8, sub->f34)[0xF] & 0x10)) {
            break;
        }
        PS1_P(u8, sub->f34)[0xF] &= 0xEF;
        /* fall through */
    case 3:
        obj->state = 4;
        obj->fAC = 2;
        sub->f4.h = 8;
        sub->f8 = 0;
        func_8001A050(0xE0, &obj->pos);
        /* fall through */
    case 4:
        sub->f4.h--;
        if (sub->f4.h < 0) {
            obj->fAC = 0;
            obj->state = 0;
        }
        break;
    }
}

typedef struct { s16 a, b, c, d; } P8; /* two words copied as one unit (lwl/lwr pairs in the asm), halfword aligned */
PS1_LAYOUT(P8, 8);
typedef struct {
    u16 flags;      /* 0x00: bit 3 = queue the shadow, bit 8 = turn the other way; bit 9 = no table entry (set-up by func_801139EC) */
    u16 f2;         /* 0x02 */
    u16 f4;         /* 0x04 */
    u16 f6;         /* 0x06 */
    u16 f8;         /* 0x08: or-ed into the shadow record's word g */
    u16 fA;         /* 0x0A */
    P8 pos;         /* 0x0C */
    u32 f14;        /* 0x14 */
    u32 f18;        /* 0x18 */
    u8 pad1C[0x18];
    u32 comp;       /* 0x34, address of the companion object made by the set-up func_801139EC (PS1_P) */
    u32 f38;        /* 0x38, address of a 0x14-byte table entry */
    u32 f3C;        /* 0x3C, address of a 0x14-byte table entry */
    u16 f40;        /* 0x40 */
    u16 f42;        /* 0x42 */
    u16 f44;        /* 0x44 */
    u8 pad46[2];
    u8 f48;         /* 0x48 */
    u8 f49;         /* 0x49 */
    u8 f4A;         /* 0x4A */
    u8 f4B;         /* 0x4B */
    u16 f4C;        /* 0x4C */
    u16 f4E;        /* 0x4E */
    u16 f50;        /* 0x50 */
    u16 f52;        /* 0x52 */
    u32 f54;        /* 0x54 */
} St05Rec308;
PS1_LAYOUT(St05Rec308, 0x58);
extern u32 D_801313DC[];
s32 func_800341BC(u8 *a, s32 b, s32 c, s32 d, s32 e, u8 *f, s32 g, s32 h, s32 i);

/* Entry 0 of the dispatch table D_8012D960: the per-frame step of a stage object with a sub-record at +0x308 (the twin of func_80107E08 for the +0x348 kind). It runs
 * the object's mode routine D_801313DC[f08] (also once ahead of the first frame, when the mode is 0), copies the position pairs (+0x14 -> +0x2C, +0x1C.. -> +0x34..,
 * +0x54 -> +0x5C) as the "previous frame" values, sets f15E to 0x4210 and f30A to a random number, then animates (func_80032304 when the animation byte
 * fAC changed, else func_80032538), turns the angle at +0x4E of the sub-record by a quarter of the turn rate f44 (negated when bit 8 of the sub-record's flags is set),
 * and publishes that angle (and its double) in the scratchpad words 0x138 / 0x148 for the draw. Bit 1 of f00 starts an effect (func_8002C8CC); bit 0 with bit 3 of
 * the flags queues the shadow record func_800341BC at the position +0x180 lowered by 0x40. The word at +0x14 of the sub-record is cleared at the end. Which
 * objects use it was not seen on screen. */
void func_801137AC(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    St05Rec308 *sub;

    if (obj->f08 == 0) {
        PS1_FN(StgFn, D_801313DC[0])(obj);
    }
    obj->fAD = obj->fAC;
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    obj->f15E = 0x4210;
    obj->f30A = rand();
    PS1_FN(StgFn, D_801313DC[obj->f08])(obj);
    sub = (St05Rec308 *)((u8 *)obj + 0x308); /* PS1-layout */
    if (obj->fAD != *(u8 *)&obj->fAC) {
        func_80032304((u8 *)obj, *(u8 *)&obj->fAC, *(s8 *)&obj->f350); /* PS1-layout */
    } else {
        func_80032538(obj);
    }
    sub->f48 = 0;
    if (sub->flags & 0x100) {
        sub->f4E = (sub->f4E + ((-obj->f44) >> 2)) & 0xFFF;
    } else {
        sub->f4E = (sub->f4E + (obj->f44 >> 2)) & 0xFFF;
    }
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x138)) = *(u16 *)((u8 *)sub + 0x4E);
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x148)) = *(u16 *)((u8 *)sub + 0x4E) * 2;
    func_8003346C((u8 *)obj);
    if (obj->f00 & 2) {
        func_8002C8CC((u8 *)obj, 0x80, 0x200, 1);
    }
    if ((obj->f00 & 1) && (sub->flags & 8)) {
        sub->pos = *(P8 *)((u8 *)obj + 0x180); /* PS1-layout */
        sub->pos.b -= 0x40;
        func_800341BC((u8 *)&sub->pos, 0xC8, 0, 0x8000, ((u8 *)obj)[1], (u8 *)sub + 0x14 /* PS1-layout */, sub->f8 | 0x4880000, 0x800000, 0);
    }
    sub->f14 = 0;
}

u8 *func_80031518(void);
extern u16 D_8013179C[];
extern u16 D_801317A4[];
extern u16 D_801317AC[];
extern u32 D_80131790[];
extern u8 D_801317B4[];
extern u8 D_801317B7[];
extern u8 D_801317BA[];
extern u8 D_8013143C[];
extern u32 D_801380A0[];
extern u32 D_801380B8[];
extern u32 D_801380A4;
extern u32 D_80138020;

/* Entry 0 of the mode table D_801313DC (func_801137AC calls it when the mode byte +8 is 0): the set-up of a stage object with the sub-record at +0x308. The flag bits of the byte +3
 * pick the mode and the sub-record's flags: 0x20 mode 6 / flags 8, 0x40 mode 4 / flags 0x208, no 0x80 mode 1 (byte +9 = 5) / flags 8, else mode 5 / flags 0. A companion object
 * (func_80031418: type 0x1A, byte +3 = the kind, byte +0xD = the object's byte +1, the 8-byte vector +0x180 as its position and, shifted up by 16, as its fixed-point position)
 * is made and linked at sub-record +0x34; if the pool has none free the object is freed (func_80031824) and the set-up ends there. The kind is then cut to its low five bits
 * (byte +3 & 0x1F) and, unless the flags have bit 9, selects the turn rate +0x44, +0x4C and +0x66 from three halfword tables (D_8013179C, D_801317A4, D_801317AC), the heading
 * +0x56 comes from the low three bits of byte +0xC, the three halfwords +0x6E, +0xB0 and +0xB2 from byte 0xA of the type's table entry shifted left by five (D_80098844 by the byte +2), and the
 * object is put on the ground (func_80048E6C). The sub-record's flags get bits 1 and 2, func_80036478 takes the sub-record at +0x24 and the byte +0xF of the table entry. Unless bit 9 is set,
 * two 0x14-byte rows of the table D_80131790 (picked by D_801317B4 and D_801317BA per kind) are linked at +0x38 and +0x3C, their halfwords +4 and +6 copied to +0x40 and +0x44, and the
 * companion and the object itself are recorded by kind in D_801380A0 / D_801380B8 (the scratchpad byte 0 in D_80138020, D_80138080 cleared); kind 2 also makes a second object
 * (func_80031518: type 0xD) at D_80138094 and sets bit 6 of the byte +0xF of the object at D_801380A4. The animation is started (func_800322A8, 0). The matching form: the pointers
 * `scratch`, `obj_bytes` and `kind`, the `if (1)` and the tail-reloaded byte +3 are the compiler's register-allocation and scheduling needs, not meaning. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with a comment that justifies the code by the compiler's output (D10) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_801139EC(StgRec *obj) {
    St05Rec308 *sub = (St05Rec308 *)((u8 *)obj + 0x308); /* PS1-layout */
    u8 *comp;
    StgRec *comp_rec;
    u8 *scratch;
    u8 *obj_bytes;
    u8 kind;

    if (obj->f03 & 0x20) {
        obj->f08 = 6;
        obj->f09 = 0;
        sub->flags = 8;
    } else if (obj->f03 & 0x40) {
        obj->f08 = 4;
        obj->f09 = 0;
        sub->flags = 0x208;
    } else if (!(obj->f03 & 0x80)) {
        obj->f08 = 1;
        obj->f09 = 5;
        sub->flags = 8;
    } else {
        if (1) { /* matching form: shifts the register allocation */
            obj->f08 = 5;
        }
        obj->f09 = 0;
        sub->flags = 0;
    }
    *(u16 *)((u8 *)obj + 0xA) = 0; /* PS1-layout: the halfword over state and f0B */
    comp = func_80031418();
    sub->comp = PS1_A(comp);
    if (comp != 0) {
        *comp = 1;
        PS1_P(StgRec, sub->comp)->f02 = 0x1A;
        PS1_P(StgRec, sub->comp)->f03 = obj->f03;
        *(u32 *)((u8 *)PS1_P(StgRec, sub->comp) + 0x8) = 0; /* PS1-layout: a word over f08 and f09 and the halfword at +0xA */
        *(u32 *)((u8 *)PS1_P(StgRec, sub->comp) + 0xC) = *(u32 *)((u8 *)obj + 0xC); /* PS1-layout: the bytes f0C..f0F */
        PS1_P(StgRec, sub->comp)->f1C = obj->f180[0].vx << 16;
        PS1_P(StgRec, sub->comp)->f20 = obj->f180[0].vy << 16;
        PS1_P(StgRec, sub->comp)->f24 = obj->f180[0].vz << 16;
        comp_rec = PS1_P(StgRec, sub->comp);
        *(P8 *)((u8 *)comp_rec + 0x14) = *(P8 *)&obj->f180[0]; /* PS1-layout */
        PS1_P(StgRec, sub->comp)->f0D = obj->f01;
    } else {
        func_80031824((u8 *)obj);
        return;
    }
    obj->f54 = 0;
    obj->f58 = 0;
    *(u32 *)((u8 *)obj + 0x64) = 0; /* PS1-layout: a word over f64 and f66 */
    obj->f00 |= 2;
    obj->f56 = (obj->f0C << 9) & 0xE00;
    obj->f03 = obj->f03 & 0x1F;
    obj_bytes = (u8 *)obj;
    if (!(sub->flags & 0x200)) {
        obj->f44 = D_8013179C[obj->f03];
        obj->f4C = D_801317A4[obj->f03];
        obj->f66 = D_801317AC[obj->f03];
    }
    obj->f0C = obj->f0C & 0xF0;
    {
        s32 entry = PS1_P(u8, PS1_P(u32, D_80098844)[obj->f02])[obj->f03 + 0xA] << 5;
        obj->f78 = PS1_A(D_8013143C);
        obj->f10 = 0;
        obj->f6E = entry;
        obj->fB0 = entry;
        obj->fB2 = entry;
    }
    {
        s32 ground = func_80048E6C((u8 *)obj);
        obj->pos.y = ground;
        obj->f20 = ground << 16;
    }
    obj->f15E = 0x4210;
    func_8002F9C4((u8 *)obj, (u8 *)obj + 3);
    obj->f158 = 0x02000200;
    *(u32 *)((u8 *)obj + 0x15C) = 0x200; /* PS1-layout: a word over f15C and f15E */
    *(u32 *)((u8 *)sub + 4) = 0;  /* PS1-layout */
    scratch = (u8 *)MEMMAP_PTR(SCRATCHPAD(0));
    *(u32 *)((u8 *)sub + 8) = 0;  /* PS1-layout: a word over f8 and fA */
    sub->f14 = 0;
    sub->f18 = 0;
    sub->flags |= 6;
    func_80036478((u8 *)sub + 0x24, PS1_P(u8, PS1_P(u32, D_80098844)[obj->f02])[0xF], -0x200);
    if (!(sub->flags & 0x200)) {
        sub->f38 = D_80131790[obj->f03] + D_801317B4[obj->f03] * 0x14;
        sub->f3C = D_80131790[obj->f03] + D_801317BA[obj->f03] * 0x14;
        sub->f49 = 3;
        sub->f40 = ((u16 *)PS1_P(u8, sub->f38))[2];
        sub->f42 = 0;
        sub->f44 = ((u16 *)PS1_P(u8, sub->f38))[3];
        sub->f4A = D_801317B7[obj->f03];
        D_801380A0[obj->f03] = *(u32 *)((u8 *)sub + 0x34);
        kind = obj->f03;
        D_80138080 = 0;
        D_80138020 = *scratch;
        D_801380B8[kind] = PS1_A(obj);
        if (obj->f03 == 2) {
            D_80138094 = PS1_A(func_80031518());
            if (D_80138094 != 0) {
                PS1_P(u8, D_80138094)[0] = 1;
                PS1_P(u8, D_80138094)[2] = 0xD;
                PS1_P(u8, D_80138094)[3] = 0;
                PS1_P(u8, D_801380A4)[0xF] |= 0x40;
            }
        }
    }
    sub->f4C = 0;
    sub->f4E = 0;
    sub->f48 = 0;
    sub->f52 = 0;
    sub->f54 = 0x140;
    sub->f50 = 0;
    sub->f4B = 0;
    func_800322A8(obj_bytes, 0, 0);
}
#else
INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text_80111F80", func_801139EC);
#endif
