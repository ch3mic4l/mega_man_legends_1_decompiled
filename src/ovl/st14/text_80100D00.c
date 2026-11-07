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
void func_801010F4(void);
extern u8 D_800A395C;

/* Calls Cd_enqueue_2(0, 1, 0), func_8002EE90(0x56, 0xA), func_8003187C(the object at f24),
 * func_801010F4() and func_80042314(D_800B51B0); sets mask 0x03 of the player's f00; calls
 * func_8003697C(); sets D_800A395C to 1; calls func_80039820() and func_8001A008(0x28, 0, 0); sets
 * f00 to 0. */
void func_80100F7C(StgRec *rec) {
    Cd_enqueue_2(0, 1, 0);
    func_8002EE90(0x56, 0xA);
    func_8003187C(PS1_P(u8, rec->f24));
    func_801010F4();
    func_80042314(D_800B51B0);
    ((PL_WORK *)D_800B51B0)->f00 |= 3;
    func_8003697C();
    D_800A395C = 1;
    func_80039820();
    func_8001A008((s16)0x28, 0, 0);
    rec->f00 = 0;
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
    StgRec *arg0 = (StgRec *)h;
    StgRec *temp_a0;

    switch (arg0->f10) {
    case 0x0:
        temp_a0 = PS1_P(StgRec, arg0->f24);
        temp_a0->f09 = 3;
        temp_a0->f0E = 0;
        return;
    case 0x64:
        temp_a0 = PS1_P(StgRec, arg0->f24);
        temp_a0->f09 = 4;
        temp_a0->f0D = 0;
        return;
    }
}

u8 *func_80031498(void);
void Hud_row_take(u8 *, s32, s32, s32, s32);

/* Takes a slot from func_80031498(); when it is not NULL: sets byte 0 to 1 and byte 2 to 0x17, pos
 * to (-0x104, 0, -0x15E0), bytes 3, 4, 8 and 0xC to 0xF to 0, the three fix words to the pos words
 * << 16, then calls Hud_row_take(slot, 0, 0, 0x51, 0x7080). */
void func_801010F4(void) {
    u8 *r;
    StgMove *m;

    r = func_80031498();
    if (r != NULL) {
        m = (StgMove *)r;
        r[0] = 1;
        r[2] = 0x17;
        m->pos.x = -0x104;
        m->pos.y = 0;
        m->pos.z = -0x15E0;
        r[4] = 0;
        r[3] = 0;
        r[0xC] = 0;
        r[0xD] = 0;
        r[0xE] = 0;
        r[0xF] = 0;
        r[8] = 0;
        m->fix.x = (u32)m->pos.x << 0x10;
        m->fix.y = (u32)m->pos.y << 0x10;
        m->fix.z = (u32)m->pos.z << 0x10;
        Hud_row_take(r, 0, 0, 0x51, 0x7080);
    }
}

extern u32 D_80115414[];

/* Runs the state handler of a stage record: calls the function that the table D_80115414 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80101198(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_80115414[obj->f08])(obj);
}
