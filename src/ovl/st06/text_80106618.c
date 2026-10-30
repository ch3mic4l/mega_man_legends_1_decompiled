#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "psyq/libc.h"
#include "actoranim.h"
#include "scene.h"
#include "memmap.h"
#include "objhdr.h"
#include "ovl/titlectl.h"
#include "playerpos.h"
#include "plwork.h"
#include "ovl/st06_decls.h"
/* A scripted scene step on the player record (arg0 is the player, so its Player_work fields are reached through a cast of arg0 itself: a separate PL_WORK local
 * gets its own register and 15 lines differ). Step +0xD: 0 sets mode 0x30; 1 waits for the scene byte +9 to be 1; 2 sets mode 0xC and clears the timer +0xE; 3 counts the timer
 * to 0x3C while moving the saved position z on by 0x50000; 4 turns the saved heading to 0x700, mode 0x30 and nudges x by 0x64; 5 waits for the scene byte +9 to be 5 and sets heading 0x800. */
void func_80106618(StgRec *arg0) {
    u8 *scene = D_800C4C48;

    switch ((s8)((PL_WORK *)arg0)->f0D) {
    case 0:
        ((PL_WORK *)arg0)->f448 = 0x30;
        ((PL_WORK *)arg0)->f0D++;
        break;
    case 1:
        if (scene[9] == 1) {
            ((PL_WORK *)arg0)->f0D++;
        }
        break;
    case 2:
        ((PL_WORK *)arg0)->f448 = 0xC;
        arg0->f0E = 0;
        ((PL_WORK *)arg0)->f0D++;
        break;
    case 3:
        arg0->f0E++;
        ((PL_WORK *)arg0)->savedFix.z += 0x50000;
        if ((s8)arg0->f0E == 0x3C) {
            ((PL_WORK *)arg0)->f0D++;
        }
        break;
    case 4:
        ((PL_WORK *)arg0)->savedRot.y = 0x700;
        ((PL_WORK *)arg0)->f448 = 0x30;
        ((PL_WORK *)arg0)->savedFix.x += 0x64;
        ((PL_WORK *)arg0)->f0D++;
        break;
    case 5:
        if (scene[9] == 5) {
            ((PL_WORK *)arg0)->savedRot.y = 0x800;
            ((PL_WORK *)arg0)->f0D++;
        }
        break;
    case 6:
        break;
    }
}

extern u32 D_801245AC[];

/* Calls the function D_801245AC[f0C] (f0C at +0x0C) with the record, then func_80030150 with the address of the record's
 * s32 at +0x428 and of its s16 at +0x438, and again with the addresses of its fix and pos fields. */
void func_80106720(u8 *h) {
    PS1_FN(StgFn, D_801245AC[((StgRec *)h)->f0C])((StgRec *)h);
    func_80030150((s32 *)(h + 0x428) /* PS1-layout */, (s16 *)(h + 0x438) /* PS1-layout */);
    func_80030150((s32 *)&((StgMove *)h)->fix, (s16 *)&((StgMove *)h)->pos);
}

/* At f10 (+0x10) == 0: D_800B55E0 = 0xFE3E0000, D_800B55D8 = 0, D_800B55DC = 0, D_800B55F2 = 0x800. */
void func_80106780(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f10 == 0) {
        D_800B55E0 = 0xFE3E0000;
        D_800B55D8 = 0;
        D_800B55DC = 0;
        D_800B55F2 = 0x800;
    }
}

void func_801067BC(StgHdlRec *arg0) {}

void func_801067C4(StgHdlRec *arg0) {}

/* Init of the stage record: func_8001E6C0(0, 0, 0), D_800BC7F0 = D_80124484, fA4 (+0xA4) = D_801245B0; clears bit 0x20 of byte +6
 * of the two spawned records at D_80124434 and D_80124434 + 0x14 (func_8001EAE8); D_800B51B8 = 3, D_800B51B9 = 1, D_800B51BC = 0. */
#ifdef NON_MATCHING
void func_801067CC(StgHdlRec *arg0) {
    s32 i;
    u8 *rec = D_80124434;

    func_8001E6C0(0, 0, 0);
    D_800BC7F0 = PS1_A(D_80124484);
    arg0->fA4 = PS1_A(D_801245B0);
    for (i = 0; i < 2; i++) {
        u8 *spawned = func_8001EAE8(rec);
        spawned[6] &= 0xDF; /* PS1-layout: object flag byte +6 */
        rec += 0x14;
    }
    D_800B51B8 = 3;
    D_800B51B9 = 1;
    D_800B51BC = 0;
}
#else
INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80106618", func_801067CC);
#endif

/* Unless f08 (+0x08) is 0xFF, calls the handler stored as word 1 of the table at fA4 (+0xA4) with the record. */
void func_8010687C(StgHdlRec *arg0) {
    if (arg0->f08 != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, arg0->fA4)[1])(arg0);
    }
}

/* Switch on the step byte f04 (+0x04). 0: when func_80042238(Player_work) is non-zero calls func_801067CC and
 * func_8001EC0C and steps. 1, 2: step. 3: steps if the first byte of the fA4 (+0xA4) table is 0xFF; jumps to step 10 if
 * func_8001DE84() is non-zero; falls into 4. 4: runs func_8010687C, func_80106720(Player_work), func_8001EC0C and
 * func_8001F070; if still at step 4 moves to 0xB. 10: func_80053AA4(0), Cd_enqueue_2(0, 1, 0), D_800A395C = 1,
 * func_80039820, func_8001DA8C(0x52B), step. 11: func_80042314(Player_work), D_800A395C = 1, func_8003A264, D_800989FD = 1,
 * clears byte 0, func_8001E3F0(0x16), func_8001D974. */
void func_801068BC(StgHdlRec *arg0) {
    switch (arg0->pad0[4]) {
    case 0:
        if (func_80042238(D_800B51B0) != 0) {
            func_801067CC(arg0);
            func_8001EC0C();
            arg0->pad0[4] += 1;
        }
        break;
    case 1:
    case 2:
        arg0->pad0[4] += 1;
        break;
    case 3:
        if (*PS1_P(u8, arg0->fA4) == 0xFF) {
            arg0->pad0[4] += 1;
        }
        if (func_8001DE84() != 0) {
            arg0->pad0[4] = 0xA;
        }
        /* fallthrough */
    case 4:
        func_8010687C(arg0);
        func_80106720(D_800B51B0);
        func_8001EC0C();
        func_8001F070();
        if (arg0->pad0[4] == 4) {
            arg0->pad0[4] = 0xB;
        }
        break;
    case 10:
        func_80053AA4(0);
        Cd_enqueue_2(0, 1, 0);
        D_800A395C = 1;
        func_80039820();
        func_8001DA8C(0x52BU);
        arg0->pad0[4] += 1;
        break;
    case 11:
        func_80042314(D_800B51B0);
        D_800A395C = 1;
        func_8003A264();
        D_800989FD = 1;
        arg0->pad0[0] = 0;
        func_8001E3F0(0x16);
        func_8001D974();
        break;
    }
}

/* Stores the four arguments to D_800C3560, D_800C3562, D_800C3564 and D_800C356A and sets D_800C356C = 1, D_800C356E = 6,
 * D_800C3571 = 0xA, D_800C356F = 0, D_800C356D = 0, D_800C3570 = 2. */
void func_80106A44(s16 arg0, s16 arg1, s16 arg2, s16 arg3) {
    D_800C356C = 1;
    D_800C356E = 6;
    D_800C3571 = 0xA;
    D_800C356F = 0;
    D_800C3560 = arg0;
    D_800C3562 = arg1;
    D_800C3564 = arg2;
    D_800C356A = arg3;
    D_800C356D = 0;
    D_800C3570 = 2;
}

extern u8 D_8009F108[];
extern s8 D_800C1B88;

/* When func_80042238(Player_work) is non-zero: scans the 16 slots of D_8009F108 (0x3C0 bytes each) for the first with a
 * non-zero first byte and byte 2 == 5 and stores the slot's address in f24 (+0x24) (the address past the 16th slot if none
 * matches). Then D_800C1B88 = 1, D_800C1B89[0] = 6, D_800C1B8A[0] = 0, ORs 0x20 into D_800B526D and clears 0x40, calls
 * func_8001DA8C with 0x318, 0x319 and 0x31A, sets D_8012BA00 = 0, clears f05, f06 and f07 and steps f04. */
void func_80106AAC(StgRec *arg0) {
    s32 i;
    u8 *slot;

    if (func_80042238(D_800B51B0) != 0) {
        i = 0;
        slot = D_8009F108;
        for (; i < 16; i++) {
            if (*(s8 *)slot != 0 && slot[2] == 5) {
                break;
            }
            slot += 0x3C0;
        }
        /* Raw store instead of arg0->f24 = ...: the field store is scheduled after the load of D_800B526D (4 differing lines); the raw one stays first. */
        *(u32 *)((u8 *)arg0 + 0x24) = PS1_A(slot); /* PS1-layout */
        D_800C1B88 = 1;
        D_800C1B89[0] = 6;
        D_800C1B8A[0] = 0;
        D_800B526D = (D_800B526D | 0x20) & 0xBF;
        func_8001DA8C(0x318);
        func_8001DA8C(0x319);
        func_8001DA8C(0x31A);
        D_8012BA00 = 0;
        arg0->f05 = 0;
        arg0->f06 = 0;
        arg0->f07 = 0;
        arg0->f04 += 1;
    }
}

extern u8 D_800BC730[]; /* an object record (PS1-layout) */
void Camera_move_start(s32 *, s32, s32, s32);

/* A view of the camera object D_800BC730: the eye words at 0x10..0x18 and the target words at 0x40..0x48. */
typedef struct {
    u8 pad00[0x10];
    s32 eye[3];   /* 0x10 */
    u8 pad1C[0x24];
    s32 at[3];    /* 0x40 */
} StgCamObj;
PS1_LAYOUT(StgCamObj, 0x4C);

/* The scripted scene with the object at arg0->f24 (rec) and the one at arg0->f28 (step +5 = arg0->f05, phase +4 = arg0->f04): camera moves
 * and messages (func_80053A08) in turn, the object made at step 5 (it becomes arg0->f24), the two objects of step 7 (stored at +0x28 and
 * +0x2C), the player placed beside rec at step 8, rec turning to the other object, then the player turned and walked off; phase 1 ends
 * with func_80053AA4 and Cd_enqueue_2 once the scene and the messages are idle. */
void func_80106B98(StgRec *arg0) {
    StgRec *rec = PS1_P(StgRec, arg0->f24);
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    StgCamObj *cam = (StgCamObj *)D_800BC730; /* PS1-layout */
    StgMove *e;
    StgRec *aux;
    s32 target[3]; /* the point Camera_move_start turns to */
    s8 *cnt;
    u8 *walk;
    SVECTOR *pa;
    SVECTOR *pb;
    s32 i;
    s32 x;
    s32 t;
    s16 turn; /* stays s16: widening it to s32 gives 40 differing lines and 2172 bytes, not 2176 */

    switch (arg0->f05) {
    case 0:
        func_80053A08(0, 0x15);
        arg0->f05++;
        break;
    case 1:
        if (!(D_80098A58 & 0x08000000)) {
            target[0] = rec->pos.x;
            target[1] = rec->pos.y - 0x80;
            target[2] = rec->pos.z - 0x102;
            Camera_move_start(target, 0, 0, 0);
            D_8012BA00 = 1;
            arg0->f05++;
        }
        break;
    case 2:
        if (func_8003A13C() == 0) {
            rec->f0E = 8;
            rec->f0D = 1;
            func_80053A08(0, 0x16);
            arg0->f05++;
        }
        break;
    case 3:
        if (!(D_80098A58 & 0x08000000)) {
            func_80106A44(0x200, -0x300, 0x9E1, 0);
            arg0->f05++;
        }
        break;
    case 4:
        cnt = &D_800C356C; /* read and written through its address: the plain `D_800C356C` form makes the function 2180 bytes, not 2176 */
        if (*cnt == 2) {
            *cnt += 1;
            func_80039E50();
            D_8012BA00 = 0;
            arg0->f05++;
        }
        break;
    case 5:
        if (D_800C356C == 0) {
            rec = (StgRec *)func_80031418();
            if (rec != NULL) {
                rec->f00 = 1;
                rec->f02 = 5;
                rec->f04 = 5;
                rec->f03 = 0;
                rec->f0E = 0;
                rec->pos.x = 0x2C2;
                rec->pos.y = -0x301;
                rec->pos.z = 0x7D0;
                rec->f56 = 0x800;
                ((StgMove *)rec)->fix.x = (u32)(s32)rec->pos.x << 0x10;
                ((StgMove *)rec)->fix.y = (u32)(s32)rec->pos.y << 0x10;
                ((StgMove *)rec)->fix.z = (u32)(s32)rec->pos.z << 0x10;
                arg0->f24 = PS1_A(rec);
            }
            func_8001E6C0(0, 0, 0);
            /* the camera is aimed at the new object even when none was made: the original then reads through the null result, i.e. low RAM,
             * which PS1_P_LOW maps on the PC (the allocation-success guard above stays) */
            cam->eye[0] = (u32)(s32)PS1_P_LOW(StgRec, PS1_A(rec))->pos.x << 0x10;
            cam->eye[1] = (u32)(PS1_P_LOW(StgRec, PS1_A(rec))->pos.y - 0x84) << 0x10;
            cam->eye[2] = (u32)(PS1_P_LOW(StgRec, PS1_A(rec))->pos.z + 0x120) << 0x10;
            cam->at[0] = 0x08000000;
            cam->at[1] = 0;
            cam->at[2] = 0xFFE00000;
            arg0->f05++;
        }
        break;
    case 6:
        if (D_80098A72 == 0) {
            rec->f0E = 8;
            rec->f0D = 1;
            func_80053A08(0, 0x6C);
            arg0->f05++;
        }
        break;
    case 7:
        if (!(D_80098A58 & 0x08000000)) {
            i = 0;
            walk = (u8 *)arg0;
            x = 0x1DDF;
            cam->eye[0] = 0x09300000;
            cam->eye[1] = 0xF8EB0000;
            cam->eye[2] = 0x06DB0000;
            cam->at[0] = 0x06100000;
            cam->at[1] = 0x01540000;
            cam->at[2] = 0xFFE00000;
            do {
                e = (StgMove *)func_80031518();
                if (e != NULL) {
                    e->pos.x = x;
                    ((StgRec *)e)->f00 = 1;
                    ((StgRec *)e)->f02 = 0x29;
                    e->pos.y = -0x301;
                    e->pos.z = -0x3E8;
                    ((StgRec *)e)->f56 = 0x400;
                    ((StgRec *)e)->f44 = 0x500;
                    e->fix.x = (u32)(s32)e->pos.x << 0x10;
                    e->fix.y = (u32)(s32)e->pos.y << 0x10;
                    e->fix.z = (u32)(s32)e->pos.z << 0x10;
                    *(u32 *)(walk + 0x28) = PS1_A(e); /* PS1-layout: the words at 0x28 and 0x2C */
                }
                walk += 4;
                i++;
                x += 0x35C;
            } while (i < 2);
            rec->f0E = 0;
            rec->f0D = 1;
            func_8001A008(0x18E, 1, 0);
            arg0->f05++;
        }
        break;
    case 8:
        aux = PS1_P(StgRec, arg0->f28);
        if (aux->pos.x < 0xBB8) {
            cam->eye[0] = 0x02FA0000;
            cam->eye[1] = 0xFC720000;
            cam->eye[2] = 0x08C60000;
            cam->at[0] = 0x08D00000;
            cam->at[1] = 0x00340000;
            cam->at[2] = 0xFFE00000;
            pl->kind = 3;
            pl->f09 = 1;
            pl->fBD |= 0x10;
            pl->savedPos.x = rec->pos.x - 0x64;
            pl->savedPos.y = pl->pos.y;
            pl->savedPos.z = rec->pos.z + 0x64;
            pl->savedFix.x = (u32)(s32)pl->savedPos.x << 0x10;
            pl->savedFix.y = (u32)(s32)pl->savedPos.y << 0x10;
            pl->savedFix.z = (u32)(s32)pl->savedPos.z << 0x10;
            pl->savedRot.x = 0;
            pl->savedRot.y = func_80031198((SVECTOR *)&pl->savedPos, (SVECTOR *)&rec->pos);
            pl->savedRot.z = 0;
            pl->f448 = 0x30;
            func_8001A008(0x18F, 1, 0);
            PS1_P(StgRec, arg0->f24)->f56 = 0;
            arg0->f05++;
        }
        break;
    case 9:
        pa = (SVECTOR *)&rec->pos;
        pb = (SVECTOR *)&PS1_P(StgRec, arg0->f28)->pos;
        func_80031BEC(pa, pb, rec->f56, 0x40); /* the first turn step's result is not used (two calls in the original) */
        if (rec->f56 < 0x200) {
            turn = func_80031BEC(pa, pb, rec->f56, 0x40);
            if (turn > 0) {
                rec->f56 += turn;
            }
        } else {
            func_80053A08(0, 0x6D);
            arg0->f05++;
        }
        break;
    case 10:
        if (!(D_80098A58 & 0x08000000)) {
            arg0->f10 = 0x10;
            arg0->f05++;
        }
        break;
    case 11:
        if (arg0->f10 != 0) {
            arg0->f10--;
            cam->eye[0] += 880640.0; /* double arithmetic, as the original (__floatsidf/__adddf3/__fixdfsi) */
            cam->eye[2] += -802816.0;
            cam->at[0] += 3223552.0;
            cam->at[1] += 0x20000;
        }
        t = func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x40);
        rec->f56 += t;
        if (arg0->f10 == 0 && (s16)t == 0) {
            func_80053A08(0, 0x6E);
            pl->f448 = 0x32;
            arg0->f05++;
        }
        break;
    case 12:
        if (!(D_80098A58 & 0x08000000)) {
            func_80053A08(0, 0x6F);
            rec->f0E = 8;
            rec->f0D = 1;
            arg0->f05++;
        }
        break;
    case 13:
        if (!(D_80098A58 & 0x08000000)) {
            func_80053A08(0, 0x70);
            pl->f448 = 0x32;
            arg0->f05++;
        }
        break;
    case 14:
        if (!(D_80098A58 & 0x08000000)) {
            func_80053A08(0, 0x71);
            rec->f0E = 8;
            rec->f0D = 1;
            arg0->f05++;
        }
        break;
    case 15:
        if (!(D_80098A58 & 0x08000000)) {
            func_80053A08(0, 0x72);
            pl->f448 = 0x32;
            arg0->f05++;
        }
        break;
    case 16:
        if (!(D_80098A58 & 0x08000000)) {
            pl->f448 = 0xD;
            arg0->f10 = 0x10;
            arg0->f05++;
        }
        break;
    case 17:
        if (arg0->f10 != 0) {
            arg0->f10--;
            pl->savedRot.y += 0x80;
        } else {
            pl->f448 = 1;
            arg0->f10 = 0x1E;
            arg0->f05++;
        }
        break;
    case 18:
        if (arg0->f10 != 0) {
            arg0->f10--;
            pl->fBD |= 0x10;
            pl->savedPos.x -= 0x14;
            pl->savedPos.z += 0x14;
            pl->savedFix.x = (u32)(s32)pl->savedPos.x << 0x10;
            pl->savedFix.z = (u32)(s32)pl->savedPos.z << 0x10;
        } else {
            arg0->f05 = 0;
            arg0->f04++;
        }
        break;
    }
    if (func_8001DE84() != 0 && D_800C356C == 0 && D_80098A72 == 0 && arg0->f04 == 1) {
        func_80053AA4(0);
        Cd_enqueue_2(0, 1, 0);
        arg0->f05 = 0;
        arg0->f04++;
    }
}

/* Switch on the sub-step f05 (+0x05). 0: func_80106A44(0x1A9, -0x301, 0x1940, 0x800) and next sub-step. 1: when
 * D_800C356C == 2: calls func_80039E50() if D_8012BA00 is non-zero, increments D_800C356C, calls
 * func_80042314(Player_work), sets D_800A395C = 1, calls func_80039820() and clears byte 0. */
void func_80107418(StgRec *h) {
    s8 *temp_s0;

    switch (h->f05) {
    case 0:
        func_80106A44(0x1A9, -0x301, 0x1940, 0x800);
        h->f05 = h->f05 + 1;
        break;
    case 1:
        temp_s0 = &D_800C356C;
        if (*temp_s0 == 2) {
            if (D_8012BA00 != 0) {
                func_80039E50();
            }
            *temp_s0 = *temp_s0 + 1;
            func_80042314(D_800B51B0);
            D_800A395C = 1;
            func_80039820();
            h->f00 = 0;
        }
        break;
    }
}

/* Runs the handler of a stage record: calls the function that the table D_801245F0 holds at the record's byte f04 (offset 0x04), with the record as its argument. */
void func_801074F0(StgRec *obj) {
    PS1_FN(StgFn, D_801245F0[obj->f04])(obj);
}

/* At f10 (+0x10) == 0: func_8001DCD0(f06 + 0x243) and func_80053A08(0, 0x49). Once mask 0x08000000 of D_80098A58 is clear:
 * func_80017C30(9), clears the state byte (+0x0A) and calls func_8001F158(). */
void func_8010752C(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0) {
        func_8001DCD0(((StgRec *)h)->f06 + 0x243);
        func_80053A08(0, 0x49);
    }
    if (!(D_80098A58 & 0x08000000)) {
        func_80017C30(9);
        ((StgRec *)h)->state = 0;
        func_8001F158();
    }
}

/* When D_80098A72 is 0: func_8001EAE8(D_80124634 + f06 * 0x14); loads D_800B55E8/EA/EC from the 0x10-byte entry f06 of
 * the tables at D_801245FC/D_80124600/D_80124604, D_800B55D8/DC/E0 from the same words shifted left 16, and D_800B55F2 from
 * the entry in D_80124608. Then f07 = 1, func_8001E6C0(0, 0, 0), D_800BC7F0 = D_801247D8[f06], func_80017C30(1) and
 * func_8001F158(). */
void func_801075A0(StgHdlRec *arg0) {
    if (D_80098A72 == 0) {
        func_8001EAE8(D_80124634 + ((StgRec *)arg0)->f06 * 0x14);
        D_800B55E8 = *(s32 *)(D_801245FC + (((StgRec *)arg0)->f06 << 4)); /* PS1-layout: 0x10-byte entries indexed by f06, x/y/z/heading words at +0/+4/+8/+0xC (D_801245FC..D_80124608) */
        D_800B55EA = *(s32 *)(D_80124600 + (((StgRec *)arg0)->f06 << 4)); /* PS1-layout: same 0x10-byte entries */
        D_800B55EC = *(s32 *)(D_80124604 + (((StgRec *)arg0)->f06 << 4)); /* PS1-layout: same 0x10-byte entries */
        D_800B55D8 = (s32)((u32)*(s32 *)(D_801245FC + (((StgRec *)arg0)->f06 << 4)) << 16); /* PS1-layout: same 0x10-byte entries */
        D_800B55DC = (s32)((u32)*(s32 *)(D_80124600 + (((StgRec *)arg0)->f06 << 4)) << 16); /* PS1-layout: same 0x10-byte entries */
        D_800B55E0 = (s32)((u32)*(s32 *)(D_80124604 + (((StgRec *)arg0)->f06 << 4)) << 16); /* PS1-layout: same 0x10-byte entries */
        D_800B55F2 = *(s32 *)(D_80124608 + (((StgRec *)arg0)->f06 << 4)); /* PS1-layout: same 0x10-byte entries */
        ((StgRec *)arg0)->f07 = 1;
        func_8001E6C0(0, 0, 0);
        D_800BC7F0 = D_801247D8[((StgRec *)arg0)->f06];
        func_80017C30(1U);
        func_8001F158();
    }
}

/* When D_80098A72 is 0 sets the state byte (+0x0A) = 1 and calls func_8001F158(). */
void func_8010772C(StgHdlRec *h) {
    if (D_80098A72 == 0) {
        ((StgRec *)h)->state = 1;
        func_8001F158();
    }
}

/* At f10 (+0x10) == 1: func_80053A08(0, 0x4A) and f0E = 8, f0D = 1 on the record whose pointer is word f06 of the table at
 * +0x24. At f10 == 0x3D calls func_8001F158(). */
void func_8010775C(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 1) {
        func_80053A08(0, 0x4A);
        PS1_P(StgRec, *(u32 *)((u8 *)h + 0x24 + ((StgRec *)h)->f06 * 4))->f0E = 8; /* PS1-layout */
        PS1_P(StgRec, *(u32 *)((u8 *)h + 0x24 + ((StgRec *)h)->f06 * 4))->f0D = 1; /* PS1-layout */
    }
    if (((StgRec *)h)->f10 == 0x3D) {
        func_8001F158();
    }
}

/* From f10 (+0x10) >= 0xB6 on, once mask 0x08000000 of D_80098A58 is clear, calls func_8001F158(). */
void func_801077EC(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    if (!(D_80098A58 & 0x08000000) && (arg0->f10 >= 0xB6)) {
        func_8001F158();
    }
}

/* At f10 (+0x10) == 1: if (s8)func_80107DB0() is not -1, func_80053A08(0, 0x4B) and f0E = 8, f0D = 1 on the record whose
 * pointer is word f06 of the table at +0x24; otherwise func_80017C30(9), state byte (+0x0A) = 0 and f04 = 4. At any other
 * f10, once mask 0x08000000 of D_80098A58 is clear: func_80017C30(9), state byte = 0 and func_8001F158(). */
void func_80107834(StgHdlRec *h) {
    u8 *rec;

    rec = (u8 *)(StgRec *)h; /* PS1-layout: rec[6] indexes the word table at 0x24 */
    if (((StgRec *)h)->f10 == 1) {
        if ((s8)func_80107DB0() != -1) {
            func_80053A08(0, 0x4B);
            PS1_P(StgRec, *(u32 *)((((StgRec *)h)->f06 * 4) + rec + 0x24))->f0E = 8; /* PS1-layout: the word table at 0x24, indexed by f06 */
            PS1_P(StgRec, *(u32 *)((((StgRec *)h)->f06 * 4) + rec + 0x24))->f0D = 1; /* PS1-layout: the word table at 0x24, indexed by f06 */
            return;
        }
        func_80017C30(9);
        ((StgRec *)h)->state = 0;
        ((StgRec *)h)->f04 = 4;
        return;
    }
    if (!(D_80098A58 & 0x08000000)) {
        func_80017C30(9);
        ((StgRec *)h)->state = 0;
        func_8001F158();
    }
}

/* When D_80098A72 is 0: func_80031824 on the record whose pointer is word f06 of the table at +0x24; f06 = func_80107DB0();
 * func_8001EAE8(D_80124634 + f06 * 0x14); loads D_800B55E8/EA/EC, D_800B55D8/DC/E0 and D_800B55F2 from entry f06 of the
 * tables at D_801245FC..D_80124608 as in func_801075A0; calls func_8001F1DC(), func_8001E6C0(0, 0, 0), sets
 * D_800BC7F0 = D_801247D8[f06], func_80017C30(1); f04 = 3, f08 = 1, f10 = 0, f09 = 0, fA4 (+0xA4) = &D_801247F4 and
 * func_8001DCD0(f06 + 0x243). */
void func_80107908(StgHdlRec *arg0) {
    u8 temp_v0;

    if (D_80098A72 == 0) {
        func_80031824(PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x24 + ((StgRec *)arg0)->f06 * 4))); /* PS1-layout */
        temp_v0 = func_80107DB0();
        ((StgRec *)arg0)->f06 = temp_v0;
        func_8001EAE8(D_80124634 + (temp_v0 & 0xFF) * 0x14);
        D_800B55E8 = (s16) *(s32 *)(D_801245FC + (((StgRec *)arg0)->f06 << 4));
        D_800B55EA = (s16) *(s32 *)(D_80124600 + (((StgRec *)arg0)->f06 << 4));
        D_800B55EC = (s16) *(s32 *)(D_80124604 + (((StgRec *)arg0)->f06 << 4));
        D_800B55D8 = (s32)((u32)*(s32 *)(D_801245FC + (((StgRec *)arg0)->f06 << 4)) << 16);
        D_800B55DC = (s32)((u32)*(s32 *)(D_80124600 + (((StgRec *)arg0)->f06 << 4)) << 16);
        D_800B55E0 = (s32)((u32)*(s32 *)(D_80124604 + (((StgRec *)arg0)->f06 << 4)) << 16);
        D_800B55F2 = (s16) *(s32 *)(D_80124608 + (((StgRec *)arg0)->f06 << 4));
        func_8001F1DC();
        func_8001E6C0(0, 0, 0);
        D_800BC7F0 = D_801247D8[((StgRec *)arg0)->f06];
        func_80017C30(1U);
        ((StgRec *)arg0)->f04 = 3;
        ((StgRec *)arg0)->f08 = 1;
        ((StgRec *)arg0)->f10 = 0;
        ((StgRec *)arg0)->f09 = 0;
        ((StgHdlRec *)arg0)->fA4 = PS1_A(D_801247F4);
        func_8001DCD0(((StgRec *)arg0)->f06 + 0x243);
    }
}

void func_80107AE8(void) {}

/* Sets fA4 (+0xA4) = &D_801247E4, clears f0B, the state byte (+0x0A), the word at +0x0C and f07, calls func_8002EE90(0x56,
 * 5), f06 = func_80107DB0() and func_80107E08(record). */
void func_80107AF0(StgRec *arg0) {
    ((StgHdlRec *)arg0)->fA4 = PS1_A(D_801247E4);
    arg0->f0B = 0;
    arg0->state = 0;
    *(u32 *)((u8 *)arg0 + 0xC) = 0; /* PS1-layout: a word over f0C..f0F */
    arg0->f07 = 0;
    arg0->state = 0;
    func_8002EE90(0x56, 5);
    arg0->f06 = func_80107DB0();
    func_80107E08(arg0);
}

/* Unless f08 (+0x08) is 0xFF, calls the handler stored as word 1 of the table at fA4 (+0xA4) with the record. */
void func_80107B54(StgHdlRec *arg0) {
    if (arg0->f08 != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, arg0->fA4)[1])(arg0);
    }
}
