#include "common.h"
#include "psyq/libgte.h"
#include "psyq/libgpu.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "stgqueue.h"
#include "stgspawn.h"
#include "actoranim.h"
#include "plwork.h"
#include "cdqueue.h"
#include "memmap.h"
#include "ovl/stganim.h"
#include "stgreq_ids.h"
extern u8 D_80122060[];
extern u8 D_80122074[];
extern u8 D_80121AA8[];
void func_800334C4(u8 *arg0);
void func_8010B7A4(u8 *arg0);
void func_8010534C(StgRec *);
void func_80105388(StgRec *);
void func_8010526C(StgRec *);
void func_8011058C(void *arg0);
void func_800319F4(u8 *arg0);
void func_80031988(u8 *arg0);
void func_80100704(void);
extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 D_8011AEA4[];
extern u8 D_800989F8[];
void func_8010070C(void);
void func_80100760(StgRec *arg0);
void func_80100768(StgRec *arg0);
void func_80100770(StgRec *arg0);
extern u32 D_8011AEE4[];
void func_8010093C(ObjHdr *arg0);
void func_80101D04(StgRec89 *arg0, s32 arg1);
extern u32 D_8011AF14[];
void func_80101D10(ObjHdr *arg0);
extern u32 D_8011B028[];
void func_80102FD8(ObjHdr *arg0);
void func_801052F8(StgRec *arg0);
void func_8010532C(StgRec *arg0);
extern u32 D_8011B0AC[];
void func_8010534C(StgRec *arg0);
void func_801054D0(ObjHdr *h);
extern u32 D_8011B4FC[];
void func_80105D04(ObjHdr *arg0);
extern u32 D_8011B5A4[];
void func_80106E94(void *arg0, StgInitA *arg1, s32 arg2);
extern u32 D_8011B5B4[];
void func_80106EBC(void *arg0, StgInitB *arg1, s32 arg2);
extern u32 D_8011B5F8[];
void func_801072E0(void *arg0, StgInitA *arg1, s32 arg2);
extern u32 D_8011B600[];
void func_80107308(void *arg0, StgInitB *arg1, s32 arg2);
extern u32 D_8011B774[];
void func_80107EA8(void *arg0, StgInitA *arg1, s32 arg2);
extern u32 D_8011B780[];
void func_80107ED0(void *arg0, StgInitB *arg1, s32 arg2);
extern u32 D_8011B7F4[];
void func_8010832C(void *arg0, StgInitA *arg1, s32 arg2);
extern u32 D_8011B804[];
void func_80108354(void *arg0, StgInitB *arg1, s32 arg2);
extern u32 D_8011B954[];
void func_8010919C(void *arg0, StgInitA *arg1, s32 arg2);
extern u32 D_8011B978[];
void func_801091C4(void *arg0, StgInitB *arg1, s32 arg2);
extern u32 D_8011BA68[];
void func_8010971C(void *arg0, StgInitA *arg1, s32 arg2);
extern u32 D_8011BA90[];
void func_80109744(void *arg0, StgInitB *arg1, s32 arg2);
extern u32 D_8011BCD4[];
void func_8010A4F4(ObjHdr *arg0);
extern u32 D_8011BD08[];
void func_8010AB3C(StgRec *arg0);
extern u32 D_8011BD1C[];
void func_8010B0F4(StgRec *arg0);
void func_8010BEF0(StgRec *arg0);
void func_8010F5D0(StgRec *h, s32 *arg1);
extern u32 D_8011C0E0[];
void func_8010FAE0(ObjHdr *arg0);
void func_8011033C(StgRec *arg0);
void func_80110344(StgRec *arg0);
void func_80110368(StgRec *arg0);
void func_80110398(StgRec *arg0);
void func_801103A0(StgRec *arg0);
void func_801103F4(StgRec *arg0);
void func_80110414(StgRec *arg0);
extern u32 D_8011C104[];
void func_801106D8(ObjHdr *arg0);
void func_80110C0C(StgRec *arg0, StgFx *arg1);
void func_80110C4C(StgRec *arg0, StgFx *arg1);
extern u32 D_8011C128[];
void func_80110C7C(ObjHdr *arg0);
extern u32 D_8011C250[];
void func_80113088(ObjHdr *arg0);
extern u32 D_8011C288[];
void func_8011381C(ObjHdr *arg0);
extern u32 D_8011C290[];
void func_80113858(StgFx *arg0);
void func_80113A70(StgRec *arg0);
extern u32 D_8011C2B0[];
void func_80113BE0(StgFx *arg0);
extern u32 D_8011C588[];
void Stg_anim_run(ObjHdr *arg0);
s32 Stg_anim_advance(StgAnim *a);
void Stg_anim_palette_step(StgAnim *);
void Stg_anim_update(StgRec *arg0);
void func_80114D30(void);
extern u32 D_8011C620[];
void func_80114D94(ObjHdr *arg0);
extern u32 D_8011C63C[];
void func_80114EC4(StgRec *arg0);
void func_80115014(StgRec *arg0);
void Cd_enqueue_2(s32, s32, s32);
void func_8001A008(u16 arg0, s32 arg1, s32 arg2);
void func_8001DA8C(u32);
void func_80053AA4(s32);
void func_8005D6E8(void *);
void func_8005D87C(void);
s32 func_80042238(u8 *);
void func_80017C30(u32);
void func_80116510(StgRec *r);
s32 func_80116900(void);
s32 func_80053A08(s32, s32);
extern u32 D_80098A58;
extern s16 D_80098A72;
extern u8 D_80098788;
extern u32 D_80122B50;
void func_8001D854(u8 arg0);
void func_8011606C(StgRec *arg0);
void St17_step_air_battle_lead_in(StgRec *);
s32 func_801166C8(StgRec *arg0);

/* Switch on f09. Case 0 calls func_80017C30(1), func_8001A008(0x181, 0, 0) and func_8011606C(rec),
 * clears f0C and f0D. Case 1 waits for D_80098A72 == 0, then resets f0E, f0F (5), f1C, state and
 * f0B. Case 2 calls St17_step_air_battle_lead_in. Case 3 calls func_80116510 and, when f0C != f0D, func_801166C8;
 * if that returns nonzero, func_80116900 decides between advancing f09 and returning to f08 = 2,
 * f09 = 0, state = 0; f0D = f0C runs regardless. Case 4 counts f1C to 0x78, then sets mask 0x40 in
 * Player_work fBD. Cases 5 to 7 run the exit sequence (func_80053AA4 and Cd_enqueue_2 when mask
 * 0x800000 of D_80098A58 is set, player kind = 3 once func_80042238 reports ready,
 * func_8001DA8C(0x605), f08 = 3). */
void func_8011552C(StgFx *h) {
    StgRec *obj = (StgRec *)h;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (obj->f09) {
    case 0:
        func_80017C30(1);
        func_8001A008(0x181, 0, 0);
        func_8011606C(obj);
        obj->f0D = 0;
        obj->f0C = 0;
        obj->f09 += 1;
        break;
    case 1:
        if (D_80098A72 == 0) {
            obj->f0E = 0;
            obj->f0F = 5;
            obj->f1C = 0;
            obj->state = 0;
            obj->f0B = 0;
            obj->f09 += 1;
        }
        break;
    case 2:
        St17_step_air_battle_lead_in(obj);
        break;
    case 3:
        func_80116510(obj);
        if (obj->f0C != obj->f0D) {
            if (func_801166C8(obj) != 0) {
                if (func_80116900() != 0) {
                    obj->f09 += 1;
                } else {
                    obj->f08 = 2;
                    obj->f09 = 0;
                    obj->state = 0;
                }
            }
        }
        obj->f0D = obj->f0C;
        break;
    case 4:
        obj->f1C += 1;
        if (obj->f1C == 0x78) {
            pl->fBD |= 0x40;
            obj->f09 += 1;
        }
        break;
    case 5:
        func_8001D854(0x10);
        func_80017C30(9);
        func_8001A008(0x182, 0, 0);
        func_8001A008(0x184, 0, 0);
        obj->f09 += 1;
        break;
    case 6:
        if ((D_80098A72 == 0) && (D_80098788 == 0) && (func_80042238((u8 *)pl) != 0)) {
            pl->kind = 3;
            pl->f09 = 0;
            obj->f09 += 1;
        }
        break;
    case 7:
        if (D_80098A58 & 0x800000) {
            func_80053AA4(4);
            Cd_enqueue_2(0, 1, 0);
        }
        func_8005D87C();
        pl->f76 = 0;
        pl->f00 &= 0xFE;
        func_8001DA8C(0x605);
        obj->f08 = 3;
        obj->f09 = 0;
        obj->state = 0;
        obj->f0B = 0;
        break;
    }
}

void func_80063F28(s32 arg0);

/* Switch on f09, each case returns. Cases 0 and 1 call func_8001A008, func_80017C30 and
 * func_80053A08; case 2 calls func_80116510; when the s8 at +0xC of the record at D_80122B50 is 1,
 * it advances f09 if func_80116900 is nonzero and otherwise sets f08 = 2, f09 = 0, state = 0. Case
 * 3 counts f1C (func_80053A08(0, 3) and func_8001D854(0x10) at 0, mask 0x40 set in fBD at 0x78).
 * Case 4 calls func_80017C30(9) and func_8001A008. Case 5 waits for D_80098A72 == 0, D_80098788 ==
 * 0 and func_80042238, then sets player kind = 3. Case 6 runs the exit sequence (func_8005D6E8 on
 * the D_80122B50 record, func_8001DA8C(0x606), f08 = 3). */
void func_80115780(StgFx *h) {
    StgRec *obj = (StgRec *)h;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (obj->f09) {
    case 0:
        func_8001A008(0x13, 0, 0);
        func_8001A008(0x181, 0, 0);
        func_8001A008(0x183, 0, 0);
        func_80017C30(1);
        obj->f1C = 0;
        obj->f09 += 1;
        return;
    case 1:
        if (D_80098A72 == 0) {
            pl->fBD = pl->fBD & 0xBF;
            func_80053A08(4, 5);
            obj->f0B = 0;
            obj->f09 += 1;
        }
        return;
    case 2:
        func_80116510(obj);
        if (*(s8 *)(PS1_P(u8, D_80122B50) + 0xC /* PS1-layout */) == 1) {
            if (func_80116900() != 0) {
                obj->f09 += 1;
                return;
            }
            obj->f08 = 2;
            obj->f09 = 0;
            obj->state = 0;
        }
        return;
    case 3:
        if (obj->f1C == 0) {
            func_80053A08(0, 3);
            func_8001D854(0x10);
        } else if (obj->f1C == 0x78) {
            pl->fBD = pl->fBD | 0x40;
            obj->f09 += 1;
        }
        obj->f1C += 1;
        return;
    case 4:
        func_80017C30(9);
        func_8001A008(0x182, 0, 0);
        func_8001A008(0x184, 0, 0);
        obj->f09 += 1;
        return;
    case 5:
        if ((D_80098A72 == 0) && (D_80098788 == 0) && (func_80042238((u8 *)pl) != 0)) {
            if (D_80098A58 & 0x08000000) {
                func_80053AA4(0);
                func_80063F28(-1);
            }
            pl->kind = 3;
            pl->f09 = 0;
            obj->f09 += 1;
        }
        return;
    case 6:
        if (D_80098A58 & 0x800000) {
            func_80053AA4(4);
            Cd_enqueue_2(0, 1, 0);
        }
        func_8005D87C();
        func_8005D6E8(PS1_P(void, D_80122B50));
        pl->f76 = 0;
        pl->f00 &= 0xFE;
        func_8001DA8C(0x606);
        obj->f08 = 3;
        obj->f09 = 0;
        obj->state = 0;
        obj->f0B = 0;
        return;
    }
}


/* Switch on f09, each case returns. Case 0 calls func_8001A008 and func_80017C30; case 1 waits for
 * D_80098A72 == 0, then clears mask 0x40 of fBD. Case 2 calls func_80116510; when the s8 at +0xC
 * of the record at D_80122B50 is 1, func_80116900 nonzero sets mask 0x40 of fBD and advances f09,
 * zero gives f08 = 2, f09 = 0, state = 0. Case 3 calls func_80017C30(9) and func_8001A008(0x182,
 * 0, 0). Case 4 waits for D_80098A72 == 0, D_80098788 == 0 and func_80042238, then sets player
 * kind = 3. Case 5 runs the exit sequence (func_8005D6E8 on the D_80122B50 record,
 * func_8001DA8C(0x607), f08 = 3). */
void func_80115A24(StgFx *h) {
    StgRec *obj = (StgRec *)h;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (obj->f09) {
    case 0:
        func_8001A008(0x14, 0, 0);
        func_8001A008(0x181, 0, 0);
        func_80017C30(1);
        obj->f09 += 1;
        return;
    case 1:
        if (D_80098A72 == 0) {
            pl->fBD = pl->fBD & 0xBF;
            func_80053A08(4, 0xC);
            obj->f0B = 0;
            obj->f09 += 1;
        }
        return;
    case 2:
        func_80116510(obj);
        if (*(s8 *)(PS1_P(u8, D_80122B50) + 0xC /* PS1-layout */) == 1) {
            if (func_80116900() != 0) {
                pl->fBD = pl->fBD | 0x40;
                obj->f09 += 1;
                return;
            }
            obj->f08 = 2;
            obj->f09 = 0;
            obj->state = 0;
        }
        return;
    case 3:
        func_80017C30(9);
        func_8001A008(0x182, 0, 0);
        obj->f09 += 1;
        return;
    case 4:
        if ((D_80098A72 == 0) && (D_80098788 == 0) && (func_80042238((u8 *)pl) != 0)) {
            pl->kind = 3;
            pl->f09 = 0;
            obj->f09 += 1;
        }
        return;
    case 5:
        if (D_80098A58 & 0x800000) {
            func_80053AA4(4);
            Cd_enqueue_2(0, 1, 0);
        }
        func_8005D87C();
        func_8005D6E8(PS1_P(void, D_80122B50));
        pl->f76 = 0;
        pl->f00 &= 0xFE;
        func_8001DA8C(0x607);
        obj->f08 = 3;
        obj->f09 = 0;
        obj->state = 0;
        obj->f0B = 0;
        return;
    }
}

u8 *func_80031418(void);
u8 *func_80031498(void);
void Hud_row_take(u8 *, s32, s32, s32, s32);
void func_8005D844(s16, s16, u8);
extern u16 D_800C1B6E;
extern s16 D_800C1B6C;
extern u32 D_80098844;
extern u32 D_80122B48;
extern u32 D_80122B4C;

/* Sets up the stage's effect records for the owner record: one pool record linked back to owner (its slot in D_80122B48,
 * D_800C1B6C stock raised or reset), then a camera record (owner f03 0) or a pod record with a HUD row (Hud_row_take), each
 * kept in D_80122B4C / D_80122B50. */
#ifdef NON_MATCHING
void Stg_spawn_linked_records(StgRec *owner) {
    StgRec *pool_rec;
    u16 *level;
    StgRec *cam;
    StgRec *pod;

    D_800C1B6E = PS1_P(u8, PS1_P(u32, D_80098844)[0x28 / 4])[8] << 5;
    pool_rec = (StgRec *)func_80031418();
    if (pool_rec != NULL) {
        pool_rec->f00 = 1;
        pool_rec->f02 = 0xA;
        pool_rec->f04 = 1;
        pool_rec->f03 = owner->f03;
        pool_rec->pos.x = 0;
        pool_rec->pos.y = -0x400;
        pool_rec->pos.z = 0;
        pool_rec->f58 = 0;
        pool_rec->f56 = 0;
        pool_rec->f54 = 0;
        pool_rec->f48 = 0;
        pool_rec->f46 = 0;
        pool_rec->f44 = 0;
        pool_rec->f1C = (u32)(s32)pool_rec->pos.x << 16;
        pool_rec->f24 = (u32)(s32)pool_rec->pos.z << 16;
        pool_rec->f20 = (u32)(s32)pool_rec->pos.y << 16;
        ((StgMove *)pool_rec)->pos2 = ((StgMove *)pool_rec)->pos;
        ((StgMove *)pool_rec)->fix2 = ((StgMove *)pool_rec)->fix;
        ((StgMove *)pool_rec)->rot2 = ((StgMove *)pool_rec)->rot;
        *(u32 *)((u8 *)pool_rec + 0x328) = PS1_A(owner); /* PS1-layout */
        if (pool_rec->f03 == 0) {
            D_800C1B6C = D_800C1B6E;
            pool_rec->fAC = 0;
            pool_rec->fAD = 0xFF;
            pool_rec->f0C = 0;
        } else {
            level = &D_800C1B6C;
            *level = *level + (PS1_P(u8, PS1_P(u32, D_80098844)[0x28 / 4])[0xB] << 5);
            if ((s16)*level > (s16)D_800C1B6E) {
                *level = D_800C1B6E;
            }
            pool_rec->fAC = 1;
            pool_rec->fAD = 0xFF;
            pool_rec->f0C = 0x2E;
        }
        D_80122B48 = PS1_A(pool_rec);
    }
    func_8005D844(0, 0, PS1_P(u8, PS1_P(u32, D_80098844)[0x28 / 4])[0xA]);
    if (owner->f03 == 0) {
        cam = (StgRec *)func_80031418();
        if (cam != NULL) {
            cam->pos.x = 0;
            cam->f00 = 1;
            cam->f02 = 0x66;
            cam->pos.y = -0xC00;
            cam->pos.z = 0x3070;
            cam->f03 = 0;
            cam->f58 = 0;
            cam->f56 = 0;
            cam->f54 = 0;
            cam->f48 = 0;
            cam->f46 = 0;
            cam->f44 = 0;
            cam->f1C = (u32)(s32)cam->pos.x << 16;
            cam->f20 = (u32)(s32)cam->pos.y << 16;
            cam->f24 = (u32)(s32)cam->pos.z << 16;
            ((StgMove *)cam)->pos2 = ((StgMove *)cam)->pos;
            ((StgMove *)cam)->fix2 = ((StgMove *)cam)->fix;
            ((StgMove *)cam)->rot2 = ((StgMove *)cam)->rot;
            cam->f0C = 5;
            D_80122B4C = PS1_A(cam);
        }
    } else {
        pod = (StgRec *)func_80031498();
        if (pod != NULL) {
            pod->f00 = 1;
            if (owner->f03 == 1) {
                pod->f02 = 0x12;
                pod->pos.y = -0x1A00;
                pod->f03 = 1;
                pod->pos.x = 0;
                pod->pos.z = 0x600;
                pod->f56 = 0;
                pod->fB0 = 0;
                pod->f6E = 0;
                Hud_row_take((u8 *)pod, 0, 0, 0x60, 0x2C004000);
            } else {
                pod->f02 = 0xF;
                pod->pos.y = -0x800;
                pod->pos.z = 0x800;
                pod->f03 = 0;
                pod->pos.x = 0;
                pod->f56 = 0x400;
                pod->fB0 = 0;
                pod->f6E = 0;
                Hud_row_take((u8 *)pod, 0, 0, 0x50, 0x2C004080);
            }
            pod->f04 = 0;
            pod->f58 = 0;
            pod->f54 = 0;
            pod->f48 = 0;
            pod->f46 = 0;
            pod->f44 = 0;
            pod->f1C = (u32)(s32)pod->pos.x << 16;
            pod->f20 = (u32)(s32)pod->pos.y << 16;
            pod->f24 = (u32)(s32)pod->pos.z << 16;
            ((StgMove *)pod)->pos2 = ((StgMove *)pod)->pos;
            ((StgMove *)pod)->fix2 = ((StgMove *)pod)->fix;
            ((StgMove *)pod)->rot2 = ((StgMove *)pod)->rot;
            if (pod->f02 == 0x12) {
                *(u32 *)((u8 *)pod + 0x3C0) = PS1_A(owner); /* PS1-layout */
            }
            D_80122B50 = PS1_A(pod);
        }
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_8011552C", Stg_spawn_linked_records);
#endif

extern u32 D_80122B54[];

/* Loops i over 0 to 4 (s8 counter). Each non-NULL result of func_80031418() is initialised (f00 =
 * 1, f02 = 0x32, f04 = 3, f0E = 5, f0C = f0D = i), given pos.x and pos.z from a five-entry switch
 * on i and pos.y = -0x880, linked back to obj through the word at +0x308, has f1C, f20, f24 set
 * to pos.x, pos.y, pos.z shifted left 16, and is stored in D_80122B54[i]. */
void func_8011606C(StgRec *obj) {
    StgRec *r;
    s8 i; /* asm: `sll v0,s0,24; sra v1,v0,24` narrows the counter (s0/v1) that an addiu steps */

    i = 0;
    do {
        r = (StgRec *)func_80031418();
        if (r != NULL) {
            r->f00 = 1;
            r->f02 = 0x32;
            r->f04 = 3;
            r->f0E = 5;
            r->f03 = 0;
            r->f0C = i;
            r->f0D = i;
            r->f0F = 0;
            switch (i) {
            case 3:
                r->pos.x = -0x400;
                r->pos.z = 0x2600;
                break;
            case 1:
                r->pos.x = -0x200;
                r->pos.z = 0x2300;
                break;
            case 0:
                r->pos.x = 0;
                r->pos.z = 0x2000;
                break;
            case 2:
                r->pos.x = 0x200;
                r->pos.z = 0x2300;
                break;
            case 4:
                r->pos.x = 0x400;
                r->pos.z = 0x2600;
                break;
            }
            r->pos.y = -0x880;
            r->f58 = 0;
            r->f56 = 0;
            r->f54 = 0;
            *(u32 *)((u8 *)r + 0x308) = PS1_A(obj); /* PS1-layout */
            r->f1C = (u32)(s32)r->pos.x << 16;
            r->f20 = (u32)(s32)r->pos.y << 16;
            r->f24 = (u32)(s32)r->pos.z << 16;
            D_80122B54[i] = PS1_A(r);
        }
        i += 1;
    } while (i < 5);
}

void func_8001B2F0(s16 arg0);
extern u16 D_800C0F96[];
s32 func_8001DE84(void);
void func_80042314(u8 *);

/* Entry check: when state < 3 and func_8001DE84() is nonzero, it runs func_8001B2F0(0x11), edits
 * the D_80122B48 record and sets state = 3, f0E = 1. Then a switch on state. Cases 0, 1, 2 and 4
 * count f1C up and act at fixed counts: case 0 steps state at 40, case 1 (it sets D_800C0F96[0] to
 * the OR of three PL_WORK halfwords) at 0x6C, case 2 sets state = 6 at 0x140, case 4 steps state
 * at 0xF. Cases 3 and 5 wait for D_80098A72 == 0, case 7 for mask 0x08000000 of D_80098A58 to
 * clear; case 8 calls func_80042314(Player_work), clears f1C and state and does f09++. */
/* Step the air-battle lead-in before the active controller phase.
 * Run the timed cues, wait for the CD conditions and advance the scene. */
void St17_step_air_battle_lead_in(StgRec *scene) {
    PL_WORK *player = (PL_WORK *)D_800B51B0;
    /* one counter local per case: a shared one takes other registers (the compare constant is loaded before the add) */
    s32 intro_frame;
    s32 input_frame;
    s32 cue_frame;
    s32 settle_frame;

    if ((scene->state < 3U) && (func_8001DE84() != 0)) {
        if (D_80098A58 & 0x08000000) {
            func_80053AA4(0);
            Cd_enqueue_2(0, 1, 0);
        }
        func_8001B2F0(0x11);
        PS1_P(StgRec, D_80122B48)->fAC = 1;
        PS1_P(StgRec, D_80122B48)->fAD = 0xFF;
        PS1_P(StgRec, D_80122B48)->f0C = 0x2E;
        func_80017C30(9);
        scene->f0E = 1;
        scene->state = 3;
    }
    switch (scene->state) {
    case 0:
        D_800C0F96[0] = 0;
        intro_frame = scene->f1C + 1;
        scene->f1C = intro_frame;
        if (intro_frame == 6) {
            func_80053A08(0, 1);
            return;
        }
        if (intro_frame == 10) {
            func_8001A008(0x19E, 0, 0);
            return;
        }
        if (intro_frame == 40) {
            scene->state += 1;
        }
        return;
    case 1:
        D_800C0F96[0] = player->f140 | (player->f126 | player->f13E);
        input_frame = scene->f1C + 1;
        scene->f1C = input_frame;
        if (input_frame == 0x6C) {
            scene->state += 1;
        }
        return;
    case 2:
        D_800C0F96[0] = 0;
        cue_frame = scene->f1C + 1;
        scene->f1C = cue_frame;
        if (cue_frame == 0xA0) {
            func_8001A008(0x19F, 0, 0);
            return;
        }
        if (cue_frame == 0xB4) {
            PS1_P(StgRec, D_80122B48)->fAC = 1;
            PS1_P(StgRec, D_80122B48)->fAD = 0xFF;
            PS1_P(StgRec, D_80122B48)->f0C = 0;
            return;
        }
        if (cue_frame == 0x140) {
            scene->state = 6;
        }
        return;
    case 3:
        if (D_80098A72 == 0) {
            D_800C0F96[0] = 0;
            scene->f1C = 0;
            scene->f0E = 2;
            scene->state += 1;
        }
        return;
    case 4:
        settle_frame = scene->f1C + 1;
        scene->f1C = settle_frame;
        if (settle_frame == 0xF) {
            func_80017C30(1);
            scene->f1C = 0;
            scene->state += 1;
        }
        return;
    case 5:
        if (D_80098A72 == 0) {
            scene->state += 1;
        }
        return;
    case 6:
        if (D_80098A58 & 0x08000000) {
            func_80053AA4(0);
            Cd_enqueue_2(0, 1, 0);
        }
        func_80053A08(0, 0);
        func_8001A008(0x182, 0, 0);
        scene->state += 1;
        return;
    case 7:
        if ((D_80098A58 & 0x08000000) == 0) {
            scene->state += 1;
        }
        return;
    case 8:
        func_80042314((u8 *)player);
        func_8001A008(0x12, 0, 0);
        func_8001A008(0x19F, 0, 0);
        func_8001A008(0x181, 0, 0);
        scene->f1C = 0;
        scene->state = 0;
        scene->f09 += 1;
        break;
    }
}


/* Reads cur = u16 D_800C1B6C and max = s16 D_800C1B6E. Switch on f0B. Case 0 picks f0B = 1, 2, 3
 * or 5 by comparing (s16)cur against max / 4 * 3, max / 2, max / 4 (greater than). Cases 1 to 3
 * set f0B = 4 after func_80053A08(4, 0xD / 0xE / 0xF) once (s16)cur <= the same limits. Case 4
 * resets f0B to 0 when mask 0x800000 of D_80098A58 is clear. After the switch, when cur == 0
 * (unsigned): f08 = 2, f09 = 0, state = 0. */
void func_80116510(StgRec *r) {
    u16 cur = D_800C1B6C;
    s16 max = D_800C1B6E;

    switch (r->f0B) {
    case 0:
        if ((s16)cur > max / 4 * 3) {
            r->f0B = 1;
        } else if ((s16)cur > max / 2) {
            r->f0B = 2;
        } else if ((s16)cur > max / 4) {
            r->f0B = 3;
        } else {
            r->f0B = 5;
        }
        break;
    case 1:
        if ((s16)cur <= max / 4 * 3) {
            func_80053A08(4, 0xD);
            r->f0B = 4;
        }
        break;
    case 2:
        if ((s16)cur <= max / 2) {
            func_80053A08(4, 0xE);
            r->f0B = 4;
        }
        break;
    case 3:
        if ((s16)cur <= max / 4) {
            func_80053A08(4, 0xF);
            r->f0B = 4;
        }
        break;
    case 4:
        if (!(D_80098A58 & 0x800000)) {
            r->f0B = 0;
        }
        break;
    case 5:
        break;
    }
    if (cur == 0) {
        r->f08 = 2;
        r->f09 = 0;
        r->state = 0;
    }
}


/* cnt counts which of the masks 0x01, 0x02, 0x04, 0x08 and 0x10 are clear in the s8 f0C. Switch on cnt. Case 0 calls
 * func_8001A008(0x183, 0, 0), clears f0C of the D_80122B4C record and returns 1. Cases 1 and 2
 * walk the clear-bit entries of D_80122B54 and, only for entries whose f0F is 0, set f0D, f0E and
 * f0F = 1 (case 1 f0D = 0, f0E = 1; case 2 f0D = running count, f0E = 2), then set obj f0F = 0 or
 * 2. Other counts (3 to 5) set f0D = running count and f0E = cnt on every clear-mask entry, whatever its f0F. Counts above 0 end
 * with f0C = cnt on the D_80122B4C record and return 0. */
s32 func_801166C8(StgRec *obj) {
    s8 i; /* signed-byte loop counter and count: widening either changes the code (86 and 12 lines); asm: `sll v0,v0,24; sra v0,v0,24` narrows the counter (v0/v0) that an addiu steps */
    s8 cnt;
    s32 n;
    s32 mask;

    i = 0;
    cnt = 0;
    mask = obj->f0C;
    do {
        if (!((mask >> i) & 1)) {
            cnt += 1;
        }
        i += 1;
    } while (i < 5);
    switch (cnt) {
    case 0:
        func_8001A008(0x183, 0, 0);
        PS1_P(StgRec, D_80122B4C)->f0C = 0;
        return 1;
    case 1:
        i = 0;
        do {
            if (!((obj->f0C >> i) & 1)) {
                u32 *p = &D_80122B54[i];
                StgRec *e = PS1_P(StgRec, *p); /* the table entry is reloaded for each store; one pointer compiles differently */
                if (*(s8 *)&e->f0F == 0) {
                    e->f0D = 0;
                    PS1_P(StgRec, *p)->f0E = 1;
                    PS1_P(StgRec, *p)->f0F = 1;
                }
            }
            i += 1;
        } while (i < 5);
        obj->f0F = 0;
        break;
    case 2:
        i = 0;
        n = 0;
        do {
            if (!((obj->f0C >> i) & 1)) {
                u32 *p = &D_80122B54[i];
                StgRec *e = PS1_P(StgRec, *p); /* the table entry is reloaded for each store; one pointer compiles differently */
                if (*(s8 *)&e->f0F == 0) {
                    e->f0D = n;
                    PS1_P(StgRec, *p)->f0E = 2;
                    n += 1;
                    PS1_P(StgRec, *p)->f0F = 1;
                }
            }
            i += 1;
        } while (i < 5);
        obj->f0F = 2;
        break;
    default:
        i = 0;
        n = 0;
        do {
            if (!((obj->f0C >> i) & 1)) {
                u32 *p = &D_80122B54[i];
                PS1_P(StgRec, *p)->f0D = n;
                n += 1;
                PS1_P(StgRec, *p)->f0E = cnt;
            }
            i += 1;
        } while (i < 5);
        break;
    }
    PS1_P(StgRec, D_80122B4C)->f0C = cnt;
    return 0;
}

extern u32 D_800C1C84[];
/* When the s16 D_800C1B6C is > 0: the halfword at D_800C1C84 = 0xFFFF and return 1; otherwise
 * return 0. */
s32 func_80116900(void) {
    if (D_800C1B6C > 0) {
        *(u16 *)D_800C1C84 = 0xFFFF; /* PS1-layout */
        return 1;
    }
    return 0;
}

extern u32 D_8011C648[];

/* Calls the handler that the table D_8011C648 holds at index f3, with the record. */
void func_80116930(ObjHdr *h) {
    StgFx *fx = (StgFx *)h;
    PS1_FN(StgFxFn, D_8011C648[fx->f3])(fx);
}

extern s16 D_800C1C86[];

/* Scroll animation of the 12-byte records at STAGE_IDX + 0x10: the first call sets the counter
 * D_800C1C86[0] to -0x200 and shifts each record back by 0x200; later calls add 0x40 to the counter
 * and to each record, and at 0x200 the records jump back by 0x3C0 and the counter restarts at -0x200. */
void func_8011696C(StgFx *st) {
    u32 rec;

    if (st->f08 == 0) {
        if (D_800C1C86[0] == 0) {
            D_800C1C86[0] = -0x200;
            rec = STAGE_IDX + 0x10;
            for (;;) {
                u32 node = *PS1_P(u32, rec + 4);
                if (node == 0) { break; }
                *PS1_P(u16, rec) -= 0x200;
                rec += 0xC;
            }
        }
        st->f08++;
        return;
    }
    D_800C1C86[0] += 0x40;
    rec = 0x10; /* offset of the first record from STAGE_IDX (the loop above walks full addresses; the same form here is 5 lines off) */
    for (;;) {
        u32 node = *PS1_P(u32, STAGE_IDX + rec + 4);
        if (node == 0) { break; }
        if (D_800C1C86[0] == 0x200) {
            *PS1_P(u16, STAGE_IDX + rec) -= 0x3C0;
        } else {
            *PS1_P(u16, STAGE_IDX + rec) += 0x40;
        }
        rec += 0xC;
    }
    if (D_800C1C86[0] == 0x200) {
        D_800C1C86[0] = -0x200;
    }
}

/* Walks the 12-byte records from STAGE_IDX + 0x10 while the word at +4 is nonzero: the halfword at
 * +0 of each -= D_800C1C86[0]. After the walk: D_800C1C86[0] = 0 and func_800319F4(rec). */
void func_80116A64(StgFx *fx) {
    u16 *dec = D_800C1C86; /* matching form: the pointer keeps the address of D_800C1C86 in a register across the loop */
    u32 rec; /* PS1 address of a 12-byte record: a halfword at +0, an address word at +4 (0 ends the walk) */

    rec = STAGE_IDX + 0x10;
    for (;;) {
        u32 node = *PS1_P(u32, rec + 4); /* matching form: testing the load directly rotates the loop (test at the bottom) */

        if (node == 0) {
            break;
        }
        *PS1_P(u16, rec) -= *dec;
        rec += 0xC;
    }
    D_800C1C86[0] = 0;
    func_800319F4((u8 *)fx);
}

extern u32 D_80121230[];

/* Runs the handler of a stage record: calls the function that the table D_80121230 holds at the record's byte f04 (offset 0x04), with the record as its argument. */
void func_80116AC8(StgRec *obj) {
    PS1_FN(StgFn, D_80121230[obj->f04])(obj);
}

extern u8 D_800BBA90;
extern s8 D_800BBAC8[];
extern u16 D_800B55E8;
extern u16 D_800B55EA;
extern u16 D_800B55EC;
extern u16 D_800B55F2;
void St17_copy_title_record_entry(s32 selection_index, s32 entry_index);
u8 *func_8001EAE8(u8 *arg0);
extern u8 D_8012123C[];
s32 func_8001D878(void);
void func_8001F1DC(void);
void func_8002EE90(s32 a, s32 b);
void func_8001EC0C(void);
void func_8001F070(void);
extern u32 D_800BC7F0;
void Cd_enqueue_4_id(u32);
void func_8001E6C0(s32, s32, s32);

extern u8 D_800B51B8;
extern u8 D_800B51B9;
extern u8 D_800B5224;
extern u8 D_800B5226;
extern u8 D_800B526D;
extern s32 D_800B55D8;
extern s32 D_800B55DC;
extern s32 D_800B55E0;
extern s16 D_800B55F0;
extern s16 D_800B55F4;
extern u8 D_800B55F8;
extern s16 D_800BBAB0;
extern s16 D_800BBAE8;
extern u8 D_80121318[];
extern u8 D_80121368[];
extern u8 D_801218D0[];
extern u8 D_801218E0[];

/* The step of the stage sequence in its phase before func_80116D94 (the phase is f04, the sub-step f05): 0 sets up the screen (sound 0x5E, two
 * D_8012123C calls, the tables D_80121318/D_801218D0), 1 waits for func_80042238 on the player, then resets the player and camera words and
 * clears bit 1 of the player flags, 2 queues the CD id 0x20010002 once D_80098A72 is 0, 3 waits for func_8001D878, switches to the tables
 * D_80121368/D_801218E0, clears the sub-steps and goes to the next phase. func_8001DE84 sets bit 0 of the state byte. */
void func_80116B04(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (rec->f05) {
    case 0:
        func_8002EE90(0x5E, 0x80);
        func_8001E6C0(0, 0, 0);
        rec->state = 0x80;
        STG_SET_BYTE_QUAD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, 0, 0, 0, 0);
        D_800BC7F0 = PS1_A(D_80121318);
        ((StgHdlRec *)rec)->fA4 = PS1_A(D_801218D0);
        func_8001EAE8(D_8012123C);
        func_8001EAE8(D_8012123C + 0x14);
        St17_copy_title_record_entry(0, 0);
        D_800BBAB0 = 0;
        D_800BBA90 = 3;
        St17_copy_title_record_entry(1, 1);
        D_800BBAE8 = 0;
        D_800BBAC8[0] = 3;
        rec->f05 = rec->f05 + 1;
        break;
    case 1:
        if (func_80042238((u8 *)pl) != 0) {
            D_800B51B8 = 3;
            D_800B51B9 = 1;
            D_800B55F8 = 0x30;
            D_800B5226 = 0;
            D_800B5224 = 0;
            D_800B55E8 = 0;
            D_800B55EA = 0;
            D_800B55EC = 0;
            D_800B55D8 = 0;
            D_800B55DC = 0;
            D_800B55E0 = 0;
            D_800B55F0 = 0;
            D_800B55F2 = 0;
            D_800B55F4 = 0;
            D_800B526D |= 0x10;
            pl->f00 &= 0xFD;
            rec->f05 = rec->f05 + 1;
        }
        break;
    case 2:
        if (D_80098A72 == 0) {
            Cd_enqueue_4_id(0x20010002);
            rec->f05 = rec->f05 + 1;
        }
        break;
    case 3:
        if (func_8001D878() != 0) {
            func_8001F1DC();
            D_800BC7F0 = PS1_A(D_80121368);
            ((StgHdlRec *)rec)->fA4 = PS1_A(D_801218E0);
            D_800BBAB0 = 0x8C;
            D_800BBAE8 = -0x3C;
            /* Codegen: next and flags are read into locals before f05-f07 are cleared; this gives the original's load order
             * (f04 and state loaded, then the three zero stores, then the two stores back). Keep the order. */
            {
                u8 next = rec->f04 + 1;
                u32 flags = rec->state & 1;
                rec->f05 = 0;
                rec->f06 = 0;
                rec->f07 = 0;
                rec->state = flags;
                rec->f04 = next;
            }
        }
        break;
    }
    if (func_8001DE84() != 0) {
        rec->state = rec->state | 1;
    }
    func_8001EC0C();
    func_8001F070();
}

/* When f08 == 0xFF, func_80017C30(0x14), f05 = 0 and f04 += 1. Otherwise it first calls the
 * handler (word 1 of the table at fA4) with the record, and only if func_8001DE84() is nonzero or
 * state == 1 does it then do func_80017C30(8), f05 = 0, f04 += 1. In both cases func_8001EC0C and
 * func_8001F070 follow. */
void func_80116D94(StgRec *r) {
    u32 transition_value;

    if (r->f08 == 0xFF) {
        transition_value = 0x14;
    } else {
        PS1_FN(StgFn, PS1_P(u32, ((StgHdlRec *)r)->fA4)[1])(r);
        if (func_8001DE84() == 0 && r->state != 1) {
            goto skip_reset;
        }
        transition_value = 8;
    }
    func_80017C30(transition_value);
    r->f05 = 0;
    r->f04 = (u8) (r->f04 + 1);
skip_reset:
    func_8001EC0C();
    func_8001F070();
}

extern s8 D_800C356C[];
extern s8 D_800C356D[];
extern u8 D_800C3571[];
extern u8 D_800C3570[];
extern s16 D_800C3560[];
extern s16 D_800C3562[];
extern s16 D_800C3564[];
extern s16 D_800C356A[];
void func_8003697C(void);
void func_80039820(void);
extern s8 D_800A395C;

/* Switch on f05. Case 0, only once D_80098A72 is 0, sets D_800BBA90 and D_800BBAC8[0] to 0, calls
 * func_8002EE90(0x5E, 0x80), sets the player (kind 3, f09 1, saved position, fix and rotation
 * words, f448/f168/f169 = 0, mask 0x10 of fBD), then Cd_enqueue_2(0, 1, 0), func_8003697C,
 * D_800A395C = 1, func_80039820 and f05++. Case 1 calls func_80042314 on the player, sets f76 = 0,
 * mask 0x40 of fBD and f00 &= 0xFC, then f05++. Case 2 sets the D_800C356x request globals and
 * clears f00. After the switch, when state != 0, func_8001EC0C and func_8001F070. */
void func_80116E28(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (obj->f05) {
    case 0:
        if (D_80098A72 == 0) {
            D_800BBA90 = 0;
            D_800BBAC8[0] = 0;
            func_8002EE90(0x5E, 0x80);
            pl->kind = 3;
            pl->f09 = 1; /* stored here, ahead of the 55xx words, so the constant 1 is loaded first as in the original */
            pl->savedPos.y = -0x5C1;
            pl->savedFix.y = 0xFA3F0000;
            pl->savedPos.x = 0;
            pl->savedPos.z = 0;
            pl->savedFix.x = 0;
            pl->savedFix.z = 0;
            pl->savedRot.z = 0;
            pl->savedRot.x = 0;
            pl->savedRot.y = 0x800;
            pl->f448 = 0;
            pl->f168 = 0;
            pl->f169 = 0;
            pl->fBD |= 0x10;
            Cd_enqueue_2(0, 1, 0);
            func_8003697C();
            D_800A395C = 1;
            func_80039820();
            obj->f05 += 1;
        }
        break;
    case 1:
        func_80042314((u8 *)pl);
        pl->f76 = 0;
        pl->fBD |= 0x40;
        pl->f00 &= 0xFC;
        obj->f05 += 1;
        break;
    case 2:
        D_800C356C[0] = -1;
        D_800C356E = 0x17;
        D_800C356F = 3;
        D_800C3562[0] = -0x5C1;
        D_800C356A[0] = 0x800;
        D_800C3560[0] = 0;
        D_800C3564[0] = 0;
        D_800C356D[0] = 0;
        D_800C3571[0] = 0xFF;
        D_800C3570[0] = 0xFF;
        obj->f00 = 0;
        break;
    }
    if (obj->state != 0) {
        func_8001EC0C();
        func_8001F070();
    }
}

extern s8 D_800BBABF;

/* Switch on f10. Case 0x186 sets f0C = 1 on the record at f28 and D_800BBABF = 2; case 0x1E0 sets
 * f0C = 1 on the record at f24; case 0x212 sets f0C = 2 on the record at f28. */
void func_80117058(StgRec *obj) {
    switch (obj->f10) {
    case 0x186:
        /* NEEDED (formlint plain variants): reread obj->f28 x2 cached in a new local of the field's
         * own type: 11 differing lines, size 124 -> 120 B.
         */
        PS1_P(StgRec, obj->f28)->f0C = 1;
        D_800BBABF = 2;
        break;
    case 0x1E0:
        PS1_P(StgRec, obj->f24)->f0C = 1;
        break;
    case 0x212:
        PS1_P(StgRec, obj->f28)->f0C = 2;
        break;
    }
}

void func_80117AA4(s32 arg0);
void func_80117B08(u8 *);
void St17_request_entry_2arg(s32 arg0, s32 arg1);
void func_8003187C(u8 *rec);
void func_80031824(u8 *arg0);

/* Switch on f10. Case 0 calls St17_request_entry_2arg(0, 1). Case 1 sets D_800BBAC8[0] = 0, calls
 * St17_copy_title_record_entry(5, 0), sets D_800BBA90 = 3 and D_800BBABF = 6, calls func_80031824 on the object
 * at f24 and func_8003187C on the one at f28, then sets the player (f448 = 0x80, saved position,
 * fix and rotation words, f00 |= 2) and calls func_80117AA4(0). Cases 0xF and 0x1E call
 * func_80117AA4(1), case 0x32 func_80117AA4(2), case 0x46 func_80117AA4(0). After the switch,
 * always func_80117B08(player). */
void func_801170D4(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (obj->f10) {
    case 0:
        St17_request_entry_2arg(0, 1);
        break;
    case 1:
        D_800BBAC8[0] = 0;
        St17_copy_title_record_entry(5, 0);
        D_800BBA90 = 3;
        D_800BBABF = 6;
        /* the raw word read keeps the load after the stores (obj->f24 hoists it above them), as in func_8011748C */
        func_80031824(PS1_P(u8, *(u32 *)((u8 *)obj + 0x24) /* PS1-layout */));
        func_8003187C(PS1_P(u8, obj->f28));
        pl->f448 = 0x80;
        pl->savedPos.x = -0x1A4;
        pl->savedPos.y = 0x14;
        pl->savedPos.z = -0x12C;
        pl->savedFix.x = -0x01A40000;
        pl->savedFix.y = 0x140000;
        pl->savedFix.z = -0x012C0000;
        pl->savedRot.x = 0;
        pl->savedRot.y = 0x400;
        pl->savedRot.z = 0;
        pl->f00 |= 2;
        func_80117AA4(0);
        break;
    case 0xF:
    case 0x1E:
        func_80117AA4(1);
        break;
    case 0x32:
        func_80117AA4(2);
        break;
    case 0x46:
        func_80117AA4(0);
        break;
    }
    func_80117B08((u8 *)pl);
}



extern u8 D_80121278[];

/* When f10 == 0: D_800BBA90 = 0, Player_work f00 &= 0xFD (clears flag bit 1), func_8001EAE8(D_80121278),
 * St17_request_entry_2arg(0, 2). */
void func_80117264(StgRec *rec) {
    if (rec->f10 == 0) {
        D_800BBA90 = 0;
        ((PL_WORK *)D_800B51B0)->f00 &= 0xFD;
        func_8001EAE8(D_80121278);
        St17_request_entry_2arg(0, 2);
    }
}

/* When f10 == 0: the record at f28 gets f09 = 2, state = 0 and f0D += 1. */
void func_801172C0(StgRec *obj) {
    StgRec *linked_obj;

    if (obj->f10 == 0) {
        linked_obj = PS1_P(StgRec, obj->f28);
        linked_obj->f09 = 2;
        linked_obj->state = 0;
        linked_obj->f0D += 1;
    }
}

extern s8 D_800BBAF7;
extern u8 D_801212DC[];

/* When f10 == 0: St17_copy_title_record_entry(1, 1), D_800BBAC8[0] = 3, D_800BBAF7 = 6, func_8003187C on the
 * object at f24, func_8001EAE8(D_801212DC), St17_request_entry_2arg(0, 3). */
void func_801172F4(StgRec *obj) {
    if (obj->f10 == 0) {
        St17_copy_title_record_entry(1, 1);
        D_800BBAC8[0] = 3;
        D_800BBAF7 = 6;
        func_8003187C(PS1_P(u8, *(u32 *)((u8 *)obj + 0x24) /* PS1-layout */));
        func_8001EAE8(D_801212DC);
        St17_request_entry_2arg(0, 3);
    }
}

/* When f10 == 0: byte 0 of the object at f28 &= 0xFD, func_8001EAE8(D_80121278), St17_request_entry_2arg(0,
 * 2). */
void func_80117370(StgRec *obj) {
    u8 *temp;

    if (obj->f10 == 0) {
        temp = PS1_P(u8, obj->f28);
        *temp &= 0xFD;
        func_8001EAE8(D_80121278);
        St17_request_entry_2arg(0, 2);
    }
}

/* When f10 == 0: func_8003187C on the object at f24, byte 0 of the object at f28 |= 2,
 * St17_request_entry_2arg(0, 3). */
void func_801173C4(StgRec *obj) {
    if (obj->f10 == 0) {
        func_8003187C(PS1_P(u8, obj->f24));
        *PS1_P(u8, obj->f28) |= 2;
        St17_request_entry_2arg(0, 3);
    }
}

/* When f10 == 0: D_800BBA90 = 0, St17_copy_title_record_entry(2, 1), D_800BBAC8[0] = 3, func_80031824 on the
 * object at f28, func_8001EAE8(D_8012123C). */
void func_80117420(StgRec *obj) {
    if (obj->f10 == 0) {
        D_800BBA90 = 0;
        St17_copy_title_record_entry(2, 1);
        D_800BBAC8[0] = 3;
        func_80031824(PS1_P(u8, obj->f28));
        func_8001EAE8(D_8012123C);
    }
}

extern s32 D_800BC7D4;
extern u8 D_801212F0[];
extern s16 D_80121978[4];

/* Switch on f10. Case 0 sets D_800BBAC8[0] = 0, calls St17_copy_title_record_entry(3, 0), sets D_800BBA90 = 3 and
 * D_800BBABF = 6, calls func_80031824 on the object at f24, func_8001EAE8 on D_801212F0 and
 * D_801212F0 + 0x14, and St17_request_entry_2arg(0, 1). Case 0x1E does f06 += 1; case 0x50 sets f06 = 0 and
 * D_800BC7D4 = 0. After the switch, whenever f06 != 0, D_800BC7D4 = the s16 D_80121978[(scratchpad
 * halfword at +0x2) & 3] shifted left 16. */
void func_8011748C(StgRec *obj) {
    switch (obj->f10) {
    case 0x0:
        D_800BBAC8[0] = 0;
        St17_copy_title_record_entry(3, 0);
        D_800BBA90 = 3;
        D_800BBABF = 6;
        /* the raw word read keeps the load after the stores (obj->f24 hoists it above them), as in func_801172F4 */
        func_80031824(PS1_P(u8, *(u32 *)((u8 *)obj + 0x24) /* PS1-layout */));
        func_8001EAE8(D_801212F0);
        func_8001EAE8(D_801212F0 + 0x14);
        St17_request_entry_2arg(0, 1);
        break;
    case 0x1E:
        obj->f06 += 1;
        break;
    case 0x50:
        obj->f06 = 0;
        D_800BC7D4 = 0;
        break;
    }
    if (obj->f06 != 0) {
        D_800BC7D4 = (u32)(s32)D_80121978[*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 3] << 16;
    }
}


/* When f10 == 0: St17_copy_title_record_entry(0xC, 0), St17_copy_title_record_entry(6, 1), D_800BBAC8[0] = 3, D_800BBAF7 = 2,
 * func_8003187C on the object at f24, func_80031824 on the one at f28, func_8001EAE8(D_8012123C),
 * St17_request_entry_2arg(0, 3). */
void func_801175B4(StgRec *obj) {
    if (obj->f10 == 0) {
        St17_copy_title_record_entry(0xC, 0);
        St17_copy_title_record_entry(6, 1);
        D_800BBAC8[0] = 3;
        D_800BBAF7 = 2;
        /* matching form: obj->f24 here hoists the load above the second byte store */
        func_8003187C(PS1_P(u8, *(u32 *)((u8 *)obj + 0x24) /* PS1-layout */));
        func_80031824(PS1_P(u8, obj->f28));
        func_8001EAE8(D_8012123C);
        St17_request_entry_2arg(0, 3);
    }
}

/* When f10 == 0: D_800BBA90 = 0, D_800BBAC8[0] = 0, func_80031824 on the object at f24,
 * func_8001EAE8(D_80121278), St17_request_entry_2arg(0, 2). */
void func_80117648(StgRec *obj) {
    if (obj->f10 == 0) {
        D_800BBA90 = 0;
        D_800BBAC8[0] = 0;
        /* the raw word read keeps the load after the stores (obj->f24 hoists it above them), as in func_801172F4 */
        func_80031824(PS1_P(u8, *(u32 *)((u8 *)obj + 0x24) /* PS1-layout */));
        func_8001EAE8(D_80121278);
        St17_request_entry_2arg(0, 2);
    }
}

extern u8 D_80121250[];

/* When f10 == 0: St17_copy_title_record_entry(0xD, 0), D_800BBA90 = 3, St17_copy_title_record_entry(7, 1), D_800BBAC8[0] = 3,
 * D_800BBAF7 = 2, func_8003187C on the object at f24, func_8001EAE8(D_80121250), St17_request_entry_2arg(0,
 * 3). */
void func_801176A8(StgRec *obj) {
    if (obj->f10 == 0) {
        St17_copy_title_record_entry(0xD, 0);
        D_800BBA90 = 3;
        St17_copy_title_record_entry(7, 1);
        D_800BBAC8[0] = 3;
        D_800BBAF7 = 2;
        func_8003187C(PS1_P(u8, *(u32 *)((u8 *)obj + 0x24) /* PS1-layout */));
        func_8001EAE8(D_80121250);
        St17_request_entry_2arg(0, 3);
    }
}

/* When f10 == 0: St17_copy_title_record_entry(8, 0), D_800BBA90 = 3, D_800BBABF = 2, St17_copy_title_record_entry(9, 1),
 * D_800BBAC8[0] = 3, D_800BBAF7 = 6, func_8003187C on the object at f28,
 * func_8001EAE8(D_8012123C). Separately, when f10 == 0x7C, D_800BBABF = 6. */
void func_80117740(StgRec *obj) {
    if (obj->f10 == 0) {
        St17_copy_title_record_entry(8, 0);
        D_800BBA90 = 3;
        D_800BBABF = 2;
        St17_copy_title_record_entry(9, 1);
        D_800BBAC8[0] = 3;
        D_800BBAF7 = 6;
        /* the raw word read keeps the load after the stores (obj->f28 hoists it above them), as in func_801172F4 */
        func_8003187C(PS1_P(u8, *(u32 *)((u8 *)obj + 0x28) /* PS1-layout */));
        func_8001EAE8(D_8012123C);
    }
    if (obj->f10 == 0x7C) {
        D_800BBABF = 6;
    }
}

/* When f10 == 0: D_800BBA90 = 0, D_800BBAC8[0] = 0, and the record at f24 gets f09 = 5 and state =
 * 0. */
void func_801177F0(StgRec *obj) {
    if (obj->f10 == 0) {
        D_800BBA90 = 0;
        D_800BBAC8[0] = 0;
        /* the raw word read keeps the load after the stores (obj->f24 hoists it above them), as in func_801172F4 */
        PS1_P(StgRec, *(u32 *)((u8 *)obj + 0x24) /* PS1-layout */)->f09 = 5;
        PS1_P(StgRec, obj->f24)->state = 0;
    }
}

/* When f10 == 0: St17_copy_title_record_entry(0xB, 0), D_800BBA90 = 3, D_800BBABF = 2, St17_copy_title_record_entry(0xA, 1),
 * D_800BBAC8[0] = 3, D_800BBAF7 = 6, func_8001EAE8(D_80121250), and the record at f24 gets f09 = 6
 * and state = 0. Separately, when f10 == 0x7A, D_800BBABF = 6. */
void func_80117830(StgRec *obj) {
    if (obj->f10 == 0) {
        St17_copy_title_record_entry(0xB, 0);
        D_800BBA90 = 3;
        D_800BBABF = 2;
        St17_copy_title_record_entry(0xA, 1);
        D_800BBAC8[0] = 3;
        D_800BBAF7 = 6;
        func_8001EAE8(D_80121250);
        /* NEEDED (formlint plain variants): reread obj->f24 x2 cached in a new local of the field's
         * own type: 6 differing lines, size 188 -> 180 B.
         */
        PS1_P(StgRec, obj->f24)->f09 = 6;
        PS1_P(StgRec, obj->f24)->state = 0;
    }
    if (obj->f10 == 0x7A) {
        D_800BBABF = 6;
    }
}

/* When f10 == 0: D_800BBA90 = 0, D_800BBAC8[0] = 0, the record at f28 gets f09 = 4 and state = 0,
 * and func_80031824 is called on the object at f24. */
void func_801178EC(StgRec *obj) {
    if (obj->f10 == 0) {
        D_800BBA90 = 0;
        D_800BBAC8[0] = 0;
        /* the f28 word is read through a plain pointer, not `obj->f28`: as a struct field cc1 hoists the load above the two global stores */
        PS1_P(StgRec, *(u32 *)((u8 *)obj + 0x28) /* PS1-layout */)->f09 = 4;
        PS1_P(StgRec, *(u32 *)((u8 *)obj + 0x28) /* PS1-layout */)->state = 0;
        func_80031824(PS1_P(u8, obj->f24));
    }
}

/* When f10 == 0: func_8003187C on the object at f28, func_8001EAE8 on D_80121278 plus 0, 0x14,
 * 0x28, 0x3C and 0x50, then St17_request_entry_2arg(0, 2). */
void func_80117948(StgRec *obj) {
    if (obj->f10 == 0) {
        func_8003187C(PS1_P(u8, obj->f28));
        func_8001EAE8(D_80121278);
        func_8001EAE8(D_80121278 + 0x14);
        func_8001EAE8(D_80121278 + 0x28);
        func_8001EAE8(D_80121278 + 0x3C);
        func_8001EAE8(D_80121278 + 0x50);
        St17_request_entry_2arg(0, 2);
    }
}

/* When f10 == 0: func_80031824 on the objects at f28, f2C, f30 and f34, and the record at f24 gets
 * f09 = 6 and f0D += 1. */
void func_801179C0(StgRec *obj) {
    StgRec *linked_obj;

    if (obj->f10 == 0) {
        func_80031824(PS1_P(u8, obj->f28));
        func_80031824(PS1_P(u8, obj->f2C));
        func_80031824(PS1_P(u8, obj->f30));
        func_80031824(PS1_P(u8, obj->f34));
        linked_obj = PS1_P(StgRec, obj->f24);
        linked_obj->f09 = 6;
        linked_obj->f0D = linked_obj->f0D + 1;
    }
}

/* Sets the request globals D_800C356C[0] = -1, D_800C356E = 0x17, D_800C356F = mode, D_800C356D[0]
 * = 0, D_800C3571[0] and D_800C3570[0] = 0xFF, and the halfwords D_800C3560, D_800C3562,
 * D_800C3564 and D_800C356A [0] = 0. unused is not used. */
void St17_request_entry_2arg(s32 unused, s32 mode) {
    D_800C356C[0] = -1;
    D_800C356E = 0x17;
    D_800C356F = mode;
    D_800C356D[0] = 0;
    D_800C3571[0] = 0xFF;
    D_800C3570[0] = 0xFF;
    D_800C3560[0] = 0;
    D_800C3562[0] = 0;
    D_800C3564[0] = 0;
    D_800C356A[0] = 0;
}

extern s32 D_801219B0[3];
extern s32 D_801219BC[3];
extern s8 D_80122B68;
extern s8 D_80122B69;
extern s8 D_80122B6A;
extern s8 D_80122B6B;
extern s8 D_80122B6C;
extern s8 D_80122B6D;
extern s32 D_80122B70;
extern s32 D_80122B74;

/* The same function as st19's func_80111C08 (identical asm: tools/families.py). */
#ifdef NON_MATCHING
void func_80117AA4(s32 table_index) {
    u32 t; /* the first table read is kept in a local, taken between the stores as the original does */
    D_80122B6A = 0;
    D_80122B69 = 0;
    D_80122B68 = 0;
    /* byte-offset table reads: D_801219B0[table_index] lets cc1 hoist both loads to the top (14 lines differ) */
    /* device: carry temp across a store, refused 2026-11-02 */
    t = *(u32 *)((u8 *)D_801219B0 + table_index * 4);
    D_80122B6D = 0;
    D_80122B6C = 0;
    D_80122B6B = 0;
    D_80122B70 = t;
    D_80122B74 = *(u32 *)((u8 *)D_801219BC + table_index * 4);
}
#else
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_8011552C", func_80117AA4);
#endif

/* The two-channel script cursor at D_80122B68 (PS1-layout): f2/f8 and f5/fC are index and data address of each channel. */
typedef struct {
    u8 f0;          /* 0x00 */
    u8 f1;          /* 0x01 */
    s8 f2;          /* 0x02 */
    u8 f3;          /* 0x03 */
    u8 f4;          /* 0x04 */
    s8 f5;          /* 0x05 */
    u8 pad6[0x2];
    u32 f8;         /* 0x08 */
    u32 fC;         /* 0x0C */
} StgScriptCur;
PS1_LAYOUT(StgScriptCur, 0x10);

/* The same function as st19's func_80111C6C (identical asm: tools/families.py). The script addresses are 0 until func_80117AA4 sets
 * them, and the first call after the overlay loads reads low RAM through them (PS1_P_LOW; Redux, m7-stagefix3). */
void func_80117B08(u8 *player_bytes) {
    s8 code;
    /* the asm forms the cursor address once in a1; direct field accesses re-form it each time (276 vs 228 bytes) */
    StgScriptCur *cur = PS1_P(StgScriptCur, PS1_A(&D_80122B68)); /* PS1-layout: D_80122B68 is the first byte of the 0x10-byte cursor */

    code = PS1_P_LOW(s8, D_80122B70)[D_80122B6A + 1];
    if (code != 0x7E) {
        if (code == 0x7F) {
            D_80122B6A = 0;
        } else {
            D_80122B6A = D_80122B6A + 1;
        }
    }
    cur->f1 = cur->f0 = PS1_P_LOW(u8, cur->f8)[cur->f2];
    /* cur->fC is read twice (not cached in a local): caching it changes 7 lines; code is s8 because the asm does lb (a s32 local changes 23 lines) */
    code = PS1_P_LOW(s8, cur->fC)[cur->f5 + 1];
    if (code != 0x7E) {
        if (code == 0x7F) {
            cur->f5 = 0;
        } else {
            cur->f5 = cur->f5 + 1;
        }
    }
    cur->f4 = cur->f3 = PS1_P_LOW(u8, cur->fC)[cur->f5];
    ((PL_WORK *)player_bytes)->f168 = cur->f0;
    ((PL_WORK *)player_bytes)->f169 = cur->f3;
}

typedef struct {
    u16 h[2];
} Half2; /* a halfword-aligned 4-byte copy unit (lwl/lwr) */
PS1_LAYOUT(Half2, 4);
typedef struct {
    s32 w[2];
} Word2; /* a word-aligned 8-byte copy unit (lw/sw pairs) */
PS1_LAYOUT(Word2, 8);
extern u8 D_800BBA94[0x38 * 5]; /* the title records at D_800BBA90 + 4 (0x38-byte stride, PS1-layout): fields at +0, +8, +0xC, +0x14, +0x1C, +0x1E */
extern u8 D_801219C8[];

/* Copies entry (s8)selection_index of the 8-byte-stride table D_801219C8 into title record (s8)entry_index
 * (0x38-byte stride) of D_800BBA94. The entry's first halfword is stored at +8 and, shifted left
 * 16, as a word at +0; then the record's halfword pair at +8 is copied to +0x14 and its 8 bytes at
 * +0 to +0xC, and the entry's halfwords at +2 and +4 go to +0x1C and +0x1E. */
void St17_copy_title_record_entry(s32 selection_index, s32 entry_index) {
    /* record_offset is computed before selection_offset: the original narrows entry_index first */
    s32 record_offset = (s8)entry_index * 0x38;
    s32 selection_offset = (s8)selection_index * 8;
    s32 first_halfword = *(u16 *)(D_801219C8 + selection_offset);

    *(u16 *)(D_800BBA94 + 8 + record_offset) = first_halfword; /* PS1-layout */
    *(u32 *)(D_800BBA94 + record_offset) = (u32)first_halfword << 0x10; /* PS1-layout */
    *(Half2 *)(D_800BBA94 + 0x14 + record_offset) = *(Half2 *)(D_800BBA94 + 8 + record_offset); /* PS1-layout */
    *(Word2 *)(D_800BBA94 + 0xC + record_offset) = *(Word2 *)(D_800BBA94 + record_offset); /* PS1-layout */
    *(u16 *)(D_800BBA94 + 0x1C + record_offset) = *(u16 *)(D_801219C8 + selection_offset + 2); /* PS1-layout */
    *(u16 *)(D_800BBA94 + 0x1E + record_offset) = *(u16 *)(D_801219C8 + selection_offset + 4); /* PS1-layout */
}

extern u32 D_80121A38[];

/* Calls the handler at index f04 of the table D_80121A38 with the record. */
void func_80117CB0(StgRec *obj) {
    PS1_FN(StgFn, D_80121A38[obj->f04])(obj);
}

extern u8 D_80121A44[];
extern u8 D_80121ABC[];
extern u8 D_80121B08[];

/* Switch on f05. Case 0 calls func_8002EE90(0x5E, 0x80) and func_8001E6C0(0, 0, 0), sets
 * D_800BC7F0 to the address of D_80121ABC and fA4 to that of D_80121B08, clears the word at +0xC,
 * calls func_8001EAE8 on D_80121A44 and D_80121A44 + 0x14, sets state = 0x80 and f05++. Case 1,
 * when func_80042238(player) is nonzero, sets the player (kind 3, f09 1, f76 1, f74 0, mask 0x10
 * of fBD, mask 3 of f00, fC0 = f28, saved words, f448 = 0x30) and f05++. Case 2, once D_80098A72
 * is 0, calls Cd_enqueue_4_id(0x20010003), clears f05, f06 and f07 and does f04++. After the
 * switch, state |= 1 when func_8001DE84() is nonzero; func_8001EC0C and func_8001F070 always. */
void func_80117CEC(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (rec->f05) {
    case 0:
        func_8002EE90(0x5E, 0x80);
        func_8001E6C0(0, 0, 0);
        D_800BC7F0 = PS1_A(D_80121ABC);
        ((StgHdlRec *)rec)->fA4 = PS1_A(D_80121B08);
        STG_SET_BYTE_QUAD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, 0, 0, 0, 0);
        func_8001EAE8(D_80121A44);
        func_8001EAE8(D_80121A44 + 0x14);
        rec->state = 0x80;
        rec->f05 = rec->f05 + 1;
        break;
    case 1:
        if (func_80042238((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 1;
            pl->f76 = 1;
            pl->f74 = 0;
            pl->fBD |= 0x10;
            pl->f00 |= 3;
            pl->fC0 = rec->f28;
            pl->savedPos.y = -0x5C1;
            pl->savedPos.z = -0x100;
            pl->savedFix.y = -0x05C10000;
            pl->savedFix.z = -0x01000000;
            pl->savedRot.y = 0x400;
            pl->savedPos.x = 0;
            pl->savedFix.x = 0;
            pl->savedRot.x = 0;
            pl->savedRot.z = 0;
            pl->f448 = 0x30;
            rec->f05 = rec->f05 + 1;
        }
        break;
    case 2:
        if (D_80098A72 == 0) {
            Cd_enqueue_4_id(0x20010003);
            rec->f05 = 0;
            rec->f06 = 0;
            rec->f07 = 0;
            rec->f04 = rec->f04 + 1;
        }
        break;
    }
    if (func_8001DE84() != 0) {
        rec->state = rec->state | 1;
    }
    func_8001EC0C();
    func_8001F070();
}

extern u8 D_80121B18[];
extern u8 D_80121F08[];

/* Switch on f05 over a handler (word 1 of the table at fA4). Case 0 calls func_8001EC0C and, only
 * if func_8001D878() is nonzero, loads D_800BC7F0 and fA4 (D_80121B18, D_80121F08), calls
 * func_80017C30(1) and sets f05 = 1. Case 1 clears mask 0x80 of state and does f05++ only once
 * D_80098A72 is 0, and always falls through. Case 2 calls the handler; with mask 0x80 of state clear and mask
 * 0x01 set it sets state |= 2, calls func_80017C30(8), f05 = 0 and f04++; func_8001EC0C follows.
 * Case 3 calls only the handler and func_8001EC0C. Case 4 does the case 2 advance without state |=
 * 2 when f08 != 0xFF, or just f05 = 0 and f04++ when f08 == 0xFF, then func_8001EC0C. Afterwards
 * state |= 1 when func_8001DE84() is nonzero, and func_8001F070. */
void func_80117EFC(StgRec *r) {
    u8 st;

    switch (r->f05) {
    case 0:
        func_8001EC0C();
        if (func_8001D878() != 0) {
            func_8001F1DC();
            D_800BC7F0 = PS1_A(D_80121B18);
            ((StgHdlRec *)r)->fA4 = PS1_A(D_80121F08);
            func_80017C30(1);
            r->f05 = 1;
        }
        break;
    case 1:
        if (D_80098A72 == 0) {
            r->state = r->state & 0x7F;
            r->f05++;
        }
        /* fall through */
    case 2:
        PS1_FN(StgFn, PS1_P(u32, ((StgHdlRec *)r)->fA4)[1])(r);
        st = r->state;
        if (!(st & 0x80) && (st & 1)) {
            r->state = st | 2;
            func_80017C30(8);
            r->f05 = 0;
            r->f04 = (u8) (r->f04 + 1);
        }
        func_8001EC0C();
        break;
    case 3:
        PS1_FN(StgFn, PS1_P(u32, ((StgHdlRec *)r)->fA4)[1])(r);
        func_8001EC0C();
        break;
    case 4:
        if (r->f08 != 0xFF) {
            PS1_FN(StgFn, PS1_P(u32, ((StgHdlRec *)r)->fA4)[1])(r);
            st = r->state;
            if (!(st & 0x80) && (st & 1)) {
                func_80017C30(8);
                r->f05 = 0;
                r->f04 = (u8) (r->f04 + 1);
            }
        } else {
            r->f05 = 0;
            r->f04 = (u8) (r->f04 + 1);
        }
        func_8001EC0C();
        break;
    }
    if (func_8001DE84() != 0) {
        r->state = r->state | 1;
    }
    func_8001F070();
}

/* A scene-start step of the stage-17 sequence (sub-step f05; the same opening as func_80116E28): 0, once D_80098A72 is 0, sets the player up (kind 3, mode f09 1, the saved position, fix and rotation words and the bytes at +0x168/+0x169, bit 0x10 of fBD), starts the screen
 * effect (func_8003697C, func_80039820) and the CD (Cd_enqueue_2, and Cd_enqueue_6(0xB0) when bit 2 of the state byte is set); 1 resets the player (func_80042314, f76, the low two bits of f00),
 * plays sound 0x5E and goes to 2 (CD wait) or 3 by that same bit; 2 waits for the CD to be idle; 3 sets the scene record's words (the D_800C356x group), bit 0x40 of fBD and clears f00. */
void func_801180B4(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (obj->f05) {
    case 0:
        if (D_80098A72 == 0) {
            pl->kind = 3;
            pl->f09 = 1; /* stored here, ahead of the saved-position words, so the constant 1 is loaded first as in the original */
            pl->savedPos.y = -0x5C1;
            pl->savedFix.y = 0xFA3F0000;
            pl->savedPos.x = 0;
            pl->savedPos.z = 0;
            pl->savedFix.x = 0;
            pl->savedFix.z = 0;
            pl->savedRot.z = 0;
            pl->savedRot.x = 0;
            pl->savedRot.y = 0x800;
            pl->f448 = 0;
            pl->f168 = 0;
            pl->f169 = 0;
            pl->fBD |= 0x10;
            func_8003697C();
            D_800A395C = 1;
            func_80039820();
            Cd_enqueue_2(0, 1, 0);
            if (obj->state & 2) {
                Cd_enqueue_6(0xB0);
            }
            obj->f05 += 1;
        }
        break;
    case 1:
        func_80042314((u8 *)pl);
        pl->f76 = 0;
        pl->f00 &= 0xFC;
        func_8002EE90(0x5E, 0x80);
        if (obj->state & 2) {
            obj->f05 = 2;
        } else {
            obj->f05 = 3;
        }
        break;
    case 2:
        if (Cd_is_busy() == 0) {
            obj->f05 += 1;
        }
        break;
    case 3:
        D_800C356C[0] = -1;
        D_800C356E = 0x17;
        D_800C356F = 3;
        D_800C3562[0] = -0x5C1;
        D_800C356A[0] = 0x800;
        D_800C3560[0] = 0;
        D_800C3564[0] = 0;
        D_800C356D[0] = 0;
        D_800C3571[0] = 0xFF;
        D_800C3570[0] = 0xFF;
        pl->fBD |= 0x40;
        obj->f00 = 0;
        break;
    }
}

/* When f10 == 1: the record at f24 gets f09 = 1 and the record at f28 gets f08 = 2. */
void func_80118310(StgRec *obj) {
    if (obj->f10 == 1) {
        PS1_P(StgRec, obj->f24)->f09 = 1;
        PS1_P(StgRec, obj->f28)->f08 = 2;
    }
}

void func_801189F0(StgRec *);
void func_80118BB4(PL_WORK *);
void func_80118B44(s32 arg0);
void func_80118B7C(s32 arg0);

/* When f10 == 0, sets up the record at f28 (pos.y -0x400, f20 0xFC000000, other position and f1C,
 * f24, f54, f56, f58 words 0, f08 = 3), the player (f09 1, kind 3, saved position, fix and
 * rotation words, f448 = 0x81, mask 0x10 of fBD), calls func_80118B44(0) and func_80118B7C(0),
 * sets up the record at f24 (pos -0x1000, -0x1400, 0x1000, f1C 0xF0000000, f20 0xEC000000, f24
 * 0x10000000, f54/f56/f58 = 0, f09 = 0) and clears f0B and f06 on this record. When f10 == 0x1E it
 * calls func_80118B44(2) and func_80118B7C(2). In every case func_801189F0(record) and
 * func_80118BB4(player) follow. */
void func_80118340(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    StgRec *a;
    StgRec *b;
    s32 t;

    t = obj->f10;
    if (t == 0) {
        a = PS1_P(StgRec, obj->f28);
        a->pos.y = -0x400;
        a->f20 = 0xFC000000;
        a->pos.x = 0;
        a->pos.z = 0;
        a->f1C = 0;
        a->f24 = 0;
        a->f54 = 0;
        a->f56 = 0;
        a->f58 = 0;
        a->f08 = 3;
        pl->f09 = 1;
        pl->savedPos.y = -0x5C1;
        pl->savedPos.z = -0x100;
        pl->savedFix.y = 0xFA3F0000;
        pl->savedFix.z = -0x1000000;
        pl->savedRot.y = 0x400;
        pl->kind = 3;
        pl->savedPos.x = 0;
        pl->savedFix.x = 0;
        pl->savedRot.z = 0;
        pl->savedRot.x = 0;
        pl->f448 = 0x81;
        pl->fBD |= 0x10;
        func_80118B44(0);
        func_80118B7C(0);
        b = PS1_P(StgRec, obj->f24);
        b->pos.x = -0x1000;
        b->pos.y = -0x1400;
        b->pos.z = 0x1000;
        b->f1C = 0xF0000000;
        b->f20 = 0xEC000000;
        b->f24 = 0x10000000;
        b->f54 = 0;
        b->f56 = 0;
        b->f58 = 0;
        b->f09 = 0;
        obj->f0B = 0;
        obj->f06 = 0;
    } else if (t == 0x1E) {
        func_80118B44(2);
        func_80118B7C(2);
    }
    func_801189F0(obj);
    func_80118BB4((PL_WORK *)D_800B51B0);
}


/* Switch on f10. Case 0x19 sets the player's f448 = 0x82 and calls func_80118B7C(3); case 0x23
 * calls func_80118B44(2) and func_80118B7C(1); case 0x2D calls func_80118B7C(3); case 0x41 calls
 * func_80118B7C(1). After the switch, always func_801189F0(record) and func_80118BB4(player). */
void func_801184CC(StgRec *obj) {
    switch (obj->f10) {
    case 0x19:
        ((PL_WORK *)D_800B51B0)->f448 = 0x82;
        func_80118B7C(3);
        break;
    case 0x23:
        func_80118B44(2);
        func_80118B7C(1);
        break;
    case 0x2D:
        func_80118B7C(3);
        break;
    case 0x41:
        func_80118B7C(1);
        break;
    }
    func_801189F0(obj);
    func_80118BB4((PL_WORK *)D_800B51B0);
}

extern u8 D_80121A6C[];
void func_8011896C(u8 *arg0, s32 arg1);
extern u8 D_800C3558[];

/* Two-step handler, step in f10. Step 0 clears the player's f448 byte, clears bit 1 of the flag byte of the player and
 * of the f28 and f24 objects, and issues two func_8001EAE8 calls and a func_8011896C(D_800C3558, 1) request. Step 1
 * takes a pool slot and initialises its bytes +0, +2 and +0xF. */
void func_80118578(StgRec *stg) {
    u8 *obj;
    s32 lock_clear; /* ~2, held in its own register for the three flag clears (user 2026-11-03) */

    if (stg->f10 == 0) {
        lock_clear = ~2;
        ((PL_WORK *)D_800B51B0)->f448 = 0;
        ((PL_WORK *)D_800B51B0)->f00 &= lock_clear;
        *PS1_P(u8, stg->f28) &= lock_clear; /* PS1-layout */
        *PS1_P(u8, stg->f24) &= lock_clear; /* PS1-layout */
        func_8001EAE8(D_80121A6C);
        func_8001EAE8(D_80121A6C + 0x14);
        func_8011896C(D_800C3558, 1);
    } else if (stg->f10 == 1) {
        obj = Pool_take_classC0_object();
        if (obj != NULL) {
            obj[0] = 1; /* PS1-layout */
            obj[2] = 6; /* PS1-layout */
            obj[0xF] = 0; /* PS1-layout */
        }
    }
}

/* Empty handler; the argument is unused. */
void func_8011864C(StgRec *unused_0) {}

/* Empty handler; the argument is unused. */
void func_80118654(StgRec *unused_0) {}

void func_8001F158(void);

/* Sequence step. When f10 == 0, f06 = 0. Then a switch on f06. Case 0 sets mask 0x02 on the
 * player's f00 and on byte 0 of the f28 and f24 objects, sets byte +8 of the f28 object = 4,
 * releases the f2C and f30 objects (func_8003187C, func_80031824) and clears both fields, calls
 * func_8011896C(D_800C3558, 3), sets state |= 0x80, calls func_8001A008 with 0x181 and 0x183 and
 * does f06++. Case 1 at f10 == 0x14 calls Cd_enqueue_6(0xB0), sets f05 = 3 and does f06++. Case 2
 * at f10 == 0x5A does f06++. Case 3, when Cd_is_busy() is 0, calls Cd_enqueue_4_id(0x20010004) and
 * does f06++. Case 4, when func_8001D878() is nonzero, calls func_8001A008 with 0x182 and 0x184,
 * clears f06 and calls func_8001F158. */
void func_8011865C(StgRec *r) {
    PL_WORK *pl;
    u8 *obj;

    if (r->f10 == 0) {
        r->f06 = 0;
    }
    switch (r->f06) {
    case 0:
        pl = (PL_WORK *)D_800B51B0;
        pl->f00 |= 2;
        obj = PS1_P(u8, r->f28);
        *obj |= 2;
        PS1_P(u8, r->f28)[8] = 4; /* PS1-layout */
        obj = PS1_P(u8, r->f24);
        *obj |= 2;
        func_8003187C(PS1_P(u8, r->f2C));
        func_80031824(PS1_P(u8, r->f30));
        r->f2C = 0;
        r->f30 = 0;
        func_8011896C(D_800C3558, 3);
        r->state = r->state | 0x80;
        func_8001A008(0x181, 0, 0);
        func_8001A008(0x183, 0, 0);
        r->f06 = r->f06 + 1;
        break;
    case 1:
        if (r->f10 == 0x14) {
            Cd_enqueue_6(0xB0);
            r->f05 = 3;
            r->f06 = r->f06 + 1;
        }
        break;
    case 2:
        if (r->f10 == 0x5A) {
            r->f06 = r->f06 + 1;
        }
        break;
    case 3:
        if (Cd_is_busy() == 0) {
            Cd_enqueue_4_id(0x20010004);
            r->f06 = r->f06 + 1;
        }
        break;
    case 4:
        if (func_8001D878() != 0) {
            func_8001A008(0x182, 0, 0);
            func_8001A008(0x184, 0, 0);
            r->f06 = 0;
            func_8001F158();
        }
        break;
    }
}

extern u8 D_80121A94[];

/* When f10 == 1: f05 = 4, state &= 0x7F, the player's f00 and byte 0 of the f28 object each &= ~2,
 * func_8003187C on the f24 object, func_8001EAE8(D_80121A94), func_8011896C(D_800C3558, 2). */
void func_80118818(StgRec *obj) {
    PL_WORK *pl;
    u8 *linked_bytes;
    s32 mask = ~2; /* matching form: keeps -3 in one register for both ANDs (plain &= ~2 compiles to andi 0xFD) */

    if (obj->f10 == 1) {
        obj->f05 = 4;
        obj->state = obj->state & 0x7F;
        pl = (PL_WORK *)D_800B51B0;
        pl->f00 &= mask;
        linked_bytes = PS1_P(u8, obj->f28);
        *linked_bytes &= mask;
        func_8003187C(PS1_P(u8, obj->f24));
        func_8001EAE8(D_80121A94);
        func_8011896C(D_800C3558, 2);
    }
}

/* Empty handler; the argument is unused. */
void func_801188B0(StgRec *unused_0) {}

/* Empty handler; the argument is unused. */
void func_801188B8(StgRec *unused_0) {}

/* When f10 == 0: func_8001EAE8(D_80121AA8). */
void func_801188C0(StgRec *obj) {
    if (obj->f10 == 0) {
        func_8001EAE8(D_80121AA8);
    }
}

/* When f10 == 0: func_8003187C on the object whose address is the word at f38. */
void func_801188F8(StgRec *obj) {
    if (obj->f10 == 0) {
        func_8003187C(PS1_P(u8, *(u32 *)&obj->f38));
    }
}

void func_80017C30(u32 arg0);

/* When f10 == 0x154: state |= 0x80 and func_80017C30(0xA). */
void func_8011892C(StgRec *obj) {
    if (obj->f10 == 0x154) {
        obj->state |= 0x80;
        func_80017C30(0xA);
    }
}

/* Sets the request globals D_800C356F = mode, D_800C356C[0] = -1, D_800C356E = 0x17, D_800C356D[0]
 * = 0, D_800C3571[0] and D_800C3570[0] = 0xFF, and D_800C3560, D_800C3562, D_800C3564 and
 * D_800C356A [0] from D_800B55E8, D_800B55EA, D_800B55EC and D_800B55F2. unused_0 is not used. */
void func_8011896C(u8 *unused_0, s32 mode) {
    D_800C356F = mode;
    D_800C356C[0] = -1;
    D_800C356E = 0x17;
    D_800C356D[0] = 0;
    D_800C3571[0] = 0xFF;
    D_800C3570[0] = 0xFF;
    D_800C3560[0] = D_800B55E8;
    D_800C3562[0] = D_800B55EA;
    D_800C3564[0] = D_800B55EC;
    D_800C356A[0] = D_800B55F2;
}

/* The display buffer D_80098934 points at (PS1-layout, partial): its ordering table head at 0x74. */
typedef struct {
    u8 pad0[0x74];
    u32 ot;
} StgDB;
PS1_LAYOUT(StgDB, 0x78);
extern u32 D_80098934[];

/* A full-screen tile (TILE, 0x10 bytes) whose grey level is the fade counter f0B (counts up to 0x1E), and the draw-mode word
 * (DR_MODE) at +0x28, both linked into the display buffer's ordering-table head (0x74) with addPrim. */
void func_801189F0(StgRec *obj) {
    TILE *tile;
    DR_MODE *dm;
    StgDB *db;
    /* NEEDED (formlint plain variants): local lvl: u8 -> s32: 1 differing lines.
     */
    u8 lvl;
    u8 *base;

    tile = PS1_P(TILE, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
    setlen(tile, 3);
    tile->code = 0x60;
    /* Matching form: the width, y, x, height stores keep the original order (swapping x/y, or grouping width/height before x/y, changes the listing). */
    tile->w = 0x140;
    tile->y0 = 0;
    tile->x0 = 0;
    tile->h = 0xF0;
    tile->code |= 2;
    lvl = obj->f0B;
    /* Matching form: the B/G/R stores are written in both arms (R/G/B order, or one set of stores after the branch, changes the listing). */
    if (lvl < 0x1E) {
        tile->b0 = lvl;
        tile->g0 = lvl;
        tile->r0 = lvl;
        obj->f0B += 1;
    } else {
        tile->b0 = 0x1E;
        tile->g0 = 0x1E;
        tile->r0 = 0x1E;
    }
    base = PS1_P(u8, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
    dm = (DR_MODE *)(base + 0x28); /* PS1-layout */
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) = PS1_A(dm);
    SetDrawMode(dm, 0, 0, 0x4F, 0);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) += 0x28;
    db = PS1_P(StgDB, D_80098934[0]);
    addPrim(&db->ot, tile);
    addPrim(&db->ot, dm);
}

extern u8 D_80122B82;
extern u8 D_80122B81;
extern u8 D_80122B80;
extern u32 D_80121FBC[];
extern u32 D_80122B78;
/* Clears the bytes D_80122B80, D_80122B81 and D_80122B82 and sets the word D_80122B78 =
 * D_80121FBC[script_index]. */
void func_80118B44(s32 script_index) {
    u32 *p = &D_80121FBC[script_index];

    D_80122B82 = 0;
    D_80122B81 = 0;
    D_80122B80 = 0;
    D_80122B78 = *p;
}

extern u8 D_80122B85;
extern u8 D_80122B84;
extern u8 D_80122B83;
extern u32 D_80121FCC[];
extern u32 D_80122B7C;
/* Clears the bytes D_80122B83, D_80122B84 and D_80122B85 and sets the word D_80122B7C =
 * D_80121FCC[script_index]. */
void func_80118B7C(s32 script_index) {
    u32 *p = &D_80121FCC[script_index];

    D_80122B85 = 0;
    D_80122B84 = 0;
    D_80122B83 = 0;
    D_80122B7C = *p;
}

/* Two byte scripts stepped together (the setters above load them): per script its address, the entry read now and the one
 * before, and the position in it. At D_80122B78, which the setters write as separate u32/u8 globals. */
typedef struct {
    u32 script1;
    u32 script2;
    u8 cur1;
    u8 prev1;
    s8 idx1;
    u8 cur2;
    u8 prev2;
    s8 idx2;
} StgVoicePair;

/* One step of the two byte scripts: each reads the entry after its position, 0x7E holds the position, 0x7F wraps it to the start,
 * anything else advances it; the entry now at each position is kept (cur, prev) and copied to the player's bytes 0x168 and 0x169
 * (`player` is Player_work, D_800B51B0). */
void func_80118BB4(PL_WORK *player) {
    StgVoicePair *voice = (StgVoicePair *)&D_80122B78; /* PS1-layout */
    s8 next; /* s8: as s32 it is 22 lines off, 220 B against 224 B */

    /* the first script's position is read through its own symbol, not voice, as the original does; script1 is read from voice twice, not cached in a
     * local: the cached form is 220 B against 224 B (6 lines differ) */
    next = *(s8 *)((s8)D_80122B82 + 1 + PS1_P(u8, voice->script1));
    if (next != 0x7E) {
        if (next == 0x7F) {
            D_80122B82 = 0;
        } else {
            D_80122B82 = D_80122B82 + 1;
        }
    }
    voice->prev1 = voice->cur1 = *(PS1_P(u8, voice->script1) + voice->idx1);
    /* script2 is read from voice twice, not cached in a local: the cached form is 220 B against 224 B (7 lines differ) */
    next = *(s8 *)(voice->idx2 + 1 + PS1_P(u8, voice->script2));
    if (next != 0x7E) {
        if (next == 0x7F) {
            voice->idx2 = 0;
        } else {
            voice->idx2 = voice->idx2 + 1;
        }
    }
    voice->prev2 = voice->cur2 = *(PS1_P(u8, voice->script2) + voice->idx2);
    player->f168 = voice->cur1;
    player->f169 = voice->cur2;
}

extern u32 D_80121FDC[];

/* Runs the handler of a stage record: calls the function that the table D_80121FDC holds at the record's byte f04 (offset 0x04), with the record as its argument. */
void func_80118C94(StgRec *obj) {
    PS1_FN(StgFn, D_80121FDC[obj->f04])(obj);
}

extern u8 D_80121FE8[];
extern u8 D_80121FFC[];
extern u8 D_80122088[];
extern u8 D_801220D4[];

/* Switch on f05. Case 0 calls func_8002EE90(0x5E, 0x80) and func_8001E6C0(0, 0, 0), sets
 * D_800BC7F0 and fA4 to the addresses of D_80122088 and D_801220D4, clears the word at +0xC, calls
 * func_8001EAE8(D_80121FE8), sets state = 0x80 and f05++. Case 1 calls func_8001EAE8(D_80121FFC),
 * does f05++ and falls through. Case 2, when func_80042238(player) is nonzero, sets the player
 * (kind 3, f09 1, f76 1, f74 0, mask 0x10 of fBD, mask 3 of f00, fC0 = f24, saved words, f448 =
 * 0x30), calls func_80017C30(1) and does f05++. Case 3, once D_80098A72 is 0, calls
 * Cd_enqueue_4_id(0x20010006), clears f05, f06 and f07 and does f04++. Afterwards state |= 1 when
 * func_8001DE84() is nonzero, and func_8001EC0C and func_8001F070 run regardless. */
void func_80118CD0(StgRec *r) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (r->f05) {
    case 0:
        func_8002EE90(0x5E, 0x80);
        func_8001E6C0(0, 0, 0);
        D_800BC7F0 = PS1_A(D_80122088);
        ((StgHdlRec *)r)->fA4 = PS1_A(D_801220D4);
        STG_SET_BYTE_QUAD(r->f0C, r->f0D, r->f0E, r->f0F, 0, 0, 0, 0);
        func_8001EAE8(D_80121FE8);
        r->state = 0x80;
        r->f05 = r->f05 + 1;
        break;
    case 1:
        func_8001EAE8(D_80121FFC);
        r->f05 = r->f05 + 1;
        /* fall through */
    case 2:
        if (func_80042238((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 1;
            pl->f76 = 1;
            pl->f74 = 0;
            pl->fBD = pl->fBD | 0x10;
            pl->f00 = pl->f00 | 3;
            pl->fC0 = r->f24;
            /* matching form: the saved vectors are stored interleaved, nonzero components before the zero ones (grouping them by vector changes 12 lines) */
            pl->savedPos.y = -0x29C1;
            pl->savedPos.z = -0x100;
            pl->savedFix.y = 0xD63F0000;
            pl->savedFix.z = (u32)0xFF << 0x18;
            pl->savedRot.y = 0x400;
            pl->savedPos.x = 0;
            pl->savedFix.x = 0;
            pl->savedRot.x = 0;
            pl->savedRot.z = 0;
            pl->f448 = 0x30;
            func_80017C30(1);
            r->f05 = r->f05 + 1;
        }
        break;
    case 3:
        if (D_80098A72 == 0) {
            Cd_enqueue_4_id(0x20010006);
            r->f05 = 0;
            r->f06 = 0;
            r->f07 = 0;
            r->f04 = r->f04 + 1;
        }
        break;
    }
    if (func_8001DE84() != 0) {
        r->state = r->state | 1;
    }
    func_8001EC0C();
    func_8001F070();
}

extern u8 D_801220E4[];
extern u8 D_80122628[];

/* Switch on f05 over a handler (word 1 of the table at fA4). Case 0 calls func_8001EC0C and, only
 * if func_8001D878() is nonzero, calls func_8001F1DC, loads D_800BC7F0 and fA4 (D_801220E4,
 * D_80122628), sets f05 = 1 and clears mask 0x80 of state. Case 1 calls the handler; with mask
 * 0x80 of state clear and mask 0x01 set it sets state |= 2, calls func_80017C30(8), f05 = 0 and
 * f04++; func_8001EC0C follows. Case 2 calls only the handler and func_8001EC0C. Case 3 does the
 * case 1 advance without state |= 2 when f08 != 0xFF, or just f05 = 0 and f04++ when f08 == 0xFF,
 * then func_8001EC0C. Afterwards state |= 1 when func_8001DE84() is nonzero, and func_8001F070. */
void func_80118EC0(StgRec *r) {
    u8 st;

    switch (r->f05) {
    case 0:
        func_8001EC0C();
        if (func_8001D878() != 0) {
            func_8001F1DC();
            D_800BC7F0 = PS1_A(D_801220E4);
            ((StgHdlRec *)r)->fA4 = PS1_A(D_80122628);
            r->f05 = 1;
            r->state = r->state & 0x7F;
        }
        break;
    case 1:
        PS1_FN(StgFn, PS1_P(u32, ((StgHdlRec *)r)->fA4)[1])(r);
        st = r->state;
        if (!(st & 0x80) && (st & 1)) {
            r->state = st | 2;
            func_80017C30(8);
            r->f05 = 0;
            r->f04 = (u8) (r->f04 + 1);
        }
        func_8001EC0C();
        break;
    case 2:
        PS1_FN(StgFn, PS1_P(u32, ((StgHdlRec *)r)->fA4)[1])(r);
        func_8001EC0C();
        break;
    case 3:
        if (r->f08 != 0xFF) {
            PS1_FN(StgFn, PS1_P(u32, ((StgHdlRec *)r)->fA4)[1])(r);
            st = r->state;
            if (!(st & 0x80) && (st & 1)) {
                func_80017C30(8);
                r->f05 = 0;
                r->f04 = (u8) (r->f04 + 1);
            }
        } else {
            r->f05 = 0;
            r->f04 = (u8) (r->f04 + 1);
        }
        func_8001EC0C();
        break;
    }
    if (func_8001DE84() != 0) {
        r->state = r->state | 1;
    }
    func_8001F070();
}

/* A scene-start step of the stage-17 sequence (sub-step f05; the same opening as func_80116E28): 0, once D_80098A72 is 0, sets the player up (kind 3, mode f09 1, the saved position, fix and rotation words, bit 0x10 of fBD), starts the screen
 * effect (func_8003697C, func_80039820) and the CD (Cd_enqueue_2, and Cd_enqueue_6(0xB1) when bit 2 of the state byte is set); 1 resets the player (func_80042314, f76, the low two bits of f00),
 * plays sound 0x5E and goes to 2 (CD wait) or 3 by that same bit; 2 waits for the CD to be idle; 3 sets the scene record's words (the D_800C356x group), bit 0x40 of fBD and clears f00. */
void func_80119068(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (obj->f05) {
    case 0:
        if (D_80098A72 == 0) {
            pl->kind = 3;
            pl->f09 = 1; /* stored here, ahead of the saved-position words, so the constant 1 is loaded first as in the original */
            pl->savedPos.y = -0x5C1;
            pl->savedFix.y = 0xFA3F0000;
            pl->savedPos.x = 0;
            pl->savedPos.z = 0;
            pl->savedFix.x = 0;
            pl->savedFix.z = 0;
            pl->savedRot.z = 0;
            pl->savedRot.x = 0;
            pl->savedRot.y = 0x800;
            pl->f448 = 0;
            pl->fBD |= 0x10;
            func_8003697C();
            D_800A395C = 1;
            func_80039820();
            Cd_enqueue_2(0, 1, 0);
            if (obj->state & 2) {
                Cd_enqueue_6(0xB1);
            }
            obj->f05 += 1;
        }
        break;
    case 1:
        func_80042314((u8 *)pl);
        pl->f76 = 0;
        pl->f00 &= 0xFC;
        func_8002EE90(0x5E, 0x80);
        if (obj->state & 2) {
            obj->f05 = 2;
        } else {
            obj->f05 = 3;
        }
        break;
    case 2:
        if (Cd_is_busy() == 0) {
            obj->f05 += 1;
        }
        break;
    case 3:
        D_800C356C[0] = -1;
        D_800C356E = 0x17;
        D_800C356F = 3;
        D_800C3562[0] = -0x5C1;
        D_800C356A[0] = 0x800;
        D_800C3560[0] = 0;
        D_800C3564[0] = 0;
        D_800C356D[0] = 0;
        D_800C3571[0] = 0xFF;
        D_800C3570[0] = 0xFF;
        pl->fBD |= 0x40;
        obj->f00 = 0;
        break;
    }
}

/* Empty handler; the argument is unused. */
void func_801192B4(StgRec *unused_0) {}

/* Empty handler; the argument is unused. */
void func_801192BC(StgRec *unused_0) {}

extern u8 D_80122010[];
void func_80119838(u8 *arg0, s32 arg1);

/* When f10 == 0: the player's f448 = 0, mask ~2 cleared from the player's f00 and from byte 0 of
 * the f24 and f28 objects, func_8001EAE8 on D_80122010 and D_80122010 + 0x14,
 * func_80119838(D_800C3558, 1). Otherwise, when f10 == 1: obj = Pool_take_classC0_object() and, if it is
 * nonnull, its byte 0 = 1, byte 2 = 6 and byte 0xF = 0. */
void func_801192C4(StgRec *record) {
    u8 *obj;
    s32 mask;
    PL_WORK *pl;

    if (record->f10 == 0) {
        mask = ~2; /* a register mask shared by the three clears; literal ~2 each time compiles differently */
        pl = (PL_WORK *)D_800B51B0;
        pl->f448 = 0;
        pl->f00 &= mask;
        obj = PS1_P(u8, record->f24);
        obj[0] &= mask; /* PS1-layout */
        obj = PS1_P(u8, record->f28);
        obj[0] &= mask; /* PS1-layout */
        func_8001EAE8(D_80122010);
        func_8001EAE8(D_80122010 + 0x14);
        func_80119838(D_800C3558, 1);
    } else if (record->f10 == 1) {
        obj = Pool_take_classC0_object();
        if (obj != NULL) {
            obj[0] = 1; /* PS1-layout */
            obj[2] = 6; /* PS1-layout */
            obj[0xF] = 0; /* PS1-layout */
        }
    }
}

/* When f10 == 0: the player's f00 |= 2; byte 0 of the f24 object |= 2 and its byte +8 += 1; byte 0
 * of the f28 object |= 2; func_8003187C on the f2C object, func_80031824 on the f30 object; f2C
 * and f30 = 0; func_80119838(D_800C3558, 3). */
void func_80119398(StgRec *record) {
    u8 *obj;
    u8 *other;
    /* NEEDED (formlint plain variants): local count: u8 -> u32: 4 differing lines. local count: u8
     * -> s32: 4 differing lines.
     */
    u8 count;
    PL_WORK *pl;

    obj = PS1_P(u8, record->f24);
    if (record->f10 == 0) {
        pl = (PL_WORK *)D_800B51B0;
        pl->f00 |= 2;
        count = obj[8] + 1; /* read first and stored last: kept for the match (plain obj[8] += 1 stores in the other order) */ /* PS1-layout */
        obj[0] |= 2; /* PS1-layout */
        obj[8] = count; /* PS1-layout */
        other = PS1_P(u8, record->f28);
        other[0] |= 2; /* PS1-layout */
        func_8003187C(PS1_P(u8, record->f2C));
        func_80031824(PS1_P(u8, record->f30));
        record->f2C = 0;
        record->f30 = 0;
        func_80119838(D_800C3558, 3);
    }
}

/* When f10 == 0: f08 += 1 on the record at f24. */
void func_80119444(StgRec *obj) {
    if (obj->f10 == 0) {
        PS1_P(StgRec, obj->f24)->f08 += 1;
    }
}
