#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "scene.h"
#include "memmap.h"
#include "plwork.h"
#include "objhdr.h"
s32 func_8003648C(void *, u8 *);
void func_80109E1C(StgRec *arg0);
void func_8010F888(StgRec *arg0);
void func_800319F4(u8 *arg0);
void func_800318D8(u8 *arg0);
void func_80031824(u8 *arg0);
void func_80031988(u8 *arg0);
void func_80031A4C(u8 *arg0);
extern u8 D_801144F4[];
extern u8 D_80114634[];
extern u8 D_80114694[];
extern u8 D_80114754[];
extern u8 D_801147D4[];
extern u8 D_8011485C[];
void func_801001E8(void);
extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 D_80114FB8[];
extern u8 D_800989F8[];
void func_801003F4(void);
void func_801004B4(StgRec *arg0);
void func_801004E4(StgRec *arg0);
extern u32 D_80115088[];
void func_80100748(StgRec *arg0);
void func_80100C94(StgHdlRec *h);
extern u32 D_80115244[];
void func_80100CC4(StgRec *arg0);
void Cd_enqueue_4_id(u32 id);
void func_8001D854(u8);
s32 func_8001D878(void);
void func_8001E6C0(s32, s32, s32);
u8 *func_8001EAE8(u8 *rec);
void func_8001F1DC(void);
s32 func_80042238(u8 *);
extern u8 D_80098788;
extern s16 D_80098A72[];
extern u32 D_800BC7F0;
extern u8 D_80115250[];
extern u8 D_80115264[];
extern u8 D_801152B4[];
extern u8 D_801153E4[];
extern u8 D_801153F4[];

s32 func_8001DE84(void);
void func_8001EC0C(void);
void func_8001F070(void);
void func_8002EE90(s32 a, s32 b);

/* Switch on the byte f05. Case 0: when func_80042238(D_800B51B0) is nonzero, sets state to 0x80,
 * calls func_8001D854(0x10) and increments f05. Case 1: when D_80098788 is 0, clears mask 0x03 of
 * the player's f00, calls func_8002EE90 three times (0x10, 0x80; 0x56, 5; 0x28, 0x80) and
 * func_8001E6C0(0, 0, 0), zeroes the word at +0xC, stores the addresses of D_80115264 into
 * D_800BC7F0 and of D_801153E4 into the word at +0xA4, calls func_8001EAE8(D_80115250),
 * func_8001EC0C and func_8001F070 and increments f05. Case 2: when D_80098A72[0] is 0, calls
 * Cd_enqueue_4_id(0x2000001B) and increments f05; then (in any case) func_8001EC0C and
 * func_8001F070. Case 3: increments f05 when func_8001D878() is nonzero; then the same two calls.
 * Case 4: when D_80098A72[0] is 0, calls func_8001F1DC, stores the addresses of D_801152B4 into
 * D_800BC7F0 and of D_801153F4 into the word at +0xA4, sets f05 to 0, keeps only mask 0x01 of
 * state and increments f04; then the same two calls. After the switch, whatever the case: when
 * func_8001DE84() is nonzero, sets mask 0x01 of state. */
void func_80100D00(StgRec *rec) {

    switch (rec->f05) {
    case 0:
        if (func_80042238(D_800B51B0) != 0) {
            rec->state = 0x80;
            func_8001D854(0x10);
            rec->f05 = rec->f05 + 1;
        }
        break;
    case 1:
        if (D_80098788 == 0) {
            ((PL_WORK *)D_800B51B0)->f00 &= 0xFC;
            func_8002EE90(0x10, 0x80);
            func_8002EE90(0x56, 5);
            func_8002EE90(0x28, 0x80);
            func_8001E6C0(0, 0, 0);
            *(s32 *)((u8 *)rec + 0xC) = 0; /* PS1-layout */
            D_800BC7F0 = PS1_A(D_80115264);
            *(u32 *)((u8 *)rec + 0xA4) = PS1_A(D_801153E4); /* PS1-layout */
            func_8001EAE8(D_80115250);
            func_8001EC0C();
            func_8001F070();
            rec->f05 = rec->f05 + 1;
        }
        break;
    case 2:
        if (D_80098A72[0] == 0) {
            Cd_enqueue_4_id(0x2000001B);
            rec->f05 = rec->f05 + 1;
        }
        func_8001EC0C();
        func_8001F070();
        break;
    case 3:
        if (func_8001D878() != 0) {
            rec->f05 = rec->f05 + 1;
        }
        func_8001EC0C();
        func_8001F070();
        break;
    case 4:
        if (D_80098A72[0] == 0) {
            func_8001F1DC();
            D_800BC7F0 = PS1_A(D_801152B4);
            *(u32 *)((u8 *)rec + 0xA4) = PS1_A(D_801153F4); /* PS1-layout */
            rec->f05 = 0;
            rec->state = rec->state & 1;
            rec->f04++;
        }
        func_8001EC0C();
        func_8001F070();
        break;
    }
    if (func_8001DE84() != 0) {
        rec->state = rec->state | 1;
    }
}

/* A phase of a title-style controller (f04 the phase, f05 the step, fA4 the callback record): with f08 0xFF it moves to the
 * next phase; otherwise it calls the callback (second word of the fA4 record) and moves on when func_8001DE84 reports an input
 * or state is 1. Ends with func_8001EC0C and func_8001F070. */
void func_80100EF0(StgRec *ctl) {
    if (ctl->f08 == 0xFF) {
        ctl->f05 = 0;
        ctl->f04 += 1;
    } else {
        PS1_FN(StgHdlFn, PS1_P(u32, ((StgHdlRec *)ctl)->fA4)[1])((StgHdlRec *)ctl);
        if (func_8001DE84() != 0 || ctl->state == 1) {
            ctl->f05 = 0;
            ctl->f04 += 1;
        }
    }
    func_8001EC0C();
    func_8001F070();
}

void Cd_enqueue_2(s32, s32, s32);
void func_8001A008(u16, s32, s32);
void func_8003187C(u8 *);
void func_8003697C(void);
void func_80039820(void);
void func_80042314(u8 *);
void St14_spawn_scene_hud_actor(void);
extern u8 D_800A395C;

/* Finishes the Lake Ruins scene, returns the linked actor to its pool,
 * and sets the player flags. Spawns the HUD actor, plays sound 0x28,
 * and clears the scene controller's state. */
void St14_finish_lake_scene_and_restore_player(StgRec *controller) {
    Cd_enqueue_2(0, 1, 0);
    func_8002EE90(0x56, 0xA);
    func_8003187C(PS1_P(u8, controller->f24));
    St14_spawn_scene_hud_actor();
    func_80042314(D_800B51B0);
    ((PL_WORK *)D_800B51B0)->f00 |= 3;
    func_8003697C();
    D_800A395C = 1;
    func_80039820();
    func_8001A008((s16)0x28, 0, 0);
    controller->f00 = 0;
}

/* Switch on f10, acting on the object at f24. 0xEB: sets its f09 to 1 and f0D and f0E to 0. 0x14F:
 * increments its f0D and f0E. 0x163: sets its f09 to 2 and state to 0. Other values do nothing. */
void func_80101024(StgHdlRec *h) {
    StgRec *rec = (StgRec *)h;
    StgRec *linked_rec;

    linked_rec = PS1_P(StgRec, rec->f24);
    switch (rec->f10) {
    case 0xEB:
        linked_rec->f09 = 1;
        linked_rec->f0D = 0;
        linked_rec->f0E = 0;
        return;
    case 0x14F:
        linked_rec->f0D++;
        linked_rec->f0E++;
        return;
    case 0x163:
        linked_rec->f09 = 2;
        linked_rec->state = 0;
        return;
    }
}

/* Empty handler; its arguments are unused and it makes no calls.
 * The owning object is unidentified. */
void func_801010A0(StgHdlRec *h) {}

/* Switch on f10, acting on the object at f24. 0: sets its f09 to 3 and f0E to 0. 0x64: sets its
 * f09 to 4 and f0D to 0. Other values do nothing. */
void func_801010A8(StgHdlRec *h) {
    StgRec *rec = (StgRec *)h;
    StgRec *obj;

    switch (rec->f10) {
    case 0x0:
        obj = PS1_P(StgRec, rec->f24);
        obj->f09 = 3;
        obj->f0E = 0;
        return;
    case 0x64:
        obj = PS1_P(StgRec, rec->f24);
        obj->f09 = 4;
        obj->f0D = 0;
        return;
    }
}

u8 *func_80031498(void);
void Hud_row_take(u8 *, s32, s32, s32, s32);

/* Takes a scene slot for kind 0x17 and sets its fixed placement.
 * Binds HUD row 0x51 after initializing the integer and 16.16 positions. */
void St14_spawn_scene_hud_actor(void) {
    u8 *slot;
    StgMove *actor;

    slot = func_80031498();
    if (slot != NULL) {
        actor = (StgMove *)slot;
        /* PS1-layout: slot bytes +0x00, +0x02, +0x03, +0x04, +0x08, and +0x0C
         * through +0x0F hold the stage record header and state. */
        slot[0] = 1;
        slot[2] = 0x17;
        actor->pos.x = -0x104;
        actor->pos.y = 0;
        actor->pos.z = -0x15E0;
        slot[4] = 0;
        slot[3] = 0;
        slot[0xC] = 0;
        slot[0xD] = 0;
        slot[0xE] = 0;
        slot[0xF] = 0;
        slot[8] = 0;
        actor->fix.x = (u32)actor->pos.x << 0x10;
        actor->fix.y = (u32)actor->pos.y << 0x10;
        actor->fix.z = (u32)actor->pos.z << 0x10;
        Hud_row_take(slot, 0, 0, 0x51, 0x7080);
    }
}

extern u32 D_80115414[];

/* Runs the state handler of a stage record: calls the function that the table D_80115414 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80101198(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_80115414[obj->f08])(obj);
}
