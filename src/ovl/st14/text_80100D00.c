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
INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_80100D00", func_80100D00);

s32 func_8001DE84(void);
void func_8001EC0C(void);
void func_8001F070(void);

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
void func_8002EE90(s32 a, s32 b);
void func_8003187C(u8 *);
void func_8003697C(void);
void func_80039820(void);
void func_80042314(u8 *);
void func_801010F4(void);
extern u8 D_800A395C;

void func_80100F7C(StgRec *arg0) {
    Cd_enqueue_2(0, 1, 0);
    func_8002EE90(0x56, 0xA);
    func_8003187C(PS1_P(u8, arg0->f24));
    func_801010F4();
    func_80042314(D_800B51B0);
    ((PL_WORK *)D_800B51B0)->f00 |= 3;
    func_8003697C();
    D_800A395C = 1;
    func_80039820();
    func_8001A008((s16)0x28, 0, 0);
    arg0->f00 = 0;
}

void func_80101024(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    StgRec *temp_a0;

    temp_a0 = PS1_P(StgRec, arg0->f24);
    switch (arg0->f10) {
    case 0xEB:
        temp_a0->f09 = 1;
        temp_a0->f0D = 0;
        temp_a0->f0E = 0;
        return;
    case 0x14F:
        temp_a0->f0D++;
        temp_a0->f0E++;
        return;
    case 0x163:
        temp_a0->f09 = 2;
        temp_a0->state = 0;
        return;
    }
}

void func_801010A0(StgHdlRec *h) {}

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
