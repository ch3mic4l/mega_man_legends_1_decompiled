#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "psyq/libgpu.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "stgspawn.h"
#include "actoranim.h"
#include "scene.h"
#include "psyq/libc.h"
#include "memmap.h"
#include "objhdr.h"
#include "stagedata.h"
#include "actorhelpers.h"
#include "playerpos.h"
#include "plwork.h"
#include "ovl/titlectl.h"
extern s16 D_800B51C4[4]; /* Player_work + 0x14: the position halfwords and the pad halfword; the callers copy all eight bytes (PS1-layout) */

extern u8 D_80130610[];

s32 func_8003648C(void *, u8 *);


s16 func_8010BE58(StgRec *, s32);

void func_80053A30(void);
s32 func_80053A08(s32, s32);
extern s8 D_800C1B10;

void func_80117758(void *arg0);

s32 func_80107110(s32 arg0);

void func_801022DC(s32 arg0, s32 arg1);

void func_80017C30(u32);
void func_8002F9C4(u8 *, u8 *);
void func_800322A8(u8 *, s32, s32);
void func_80032488(void *);


void func_800319F4(u8 *arg0);

void func_80031988(u8 *arg0);

void func_80031A4C(u8 *arg0);

void func_800318D8(u8 *arg0);

void func_8003187C(u8 *arg0);

void func_80031824(u8 *arg0);

extern s8 D_800B5320;
extern u32 D_8012D648[], D_8012D7C0[], D_8012D81C[], D_8012D8FC[], D_8012D984[], D_8012DA0C[];

void func_801006F8(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(D_8012D648);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(D_8012D7C0);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(D_8012D81C);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(D_8012D8FC);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(D_8012D984);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(D_8012DA0C);
    D_800B5320 = 0;
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80100768);

extern u32 D_800989FC;
void func_8010097C(void) {
    D_800989FC = 0;
}

extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 D_8012E8DC[];
extern u8 D_800989F8[];
void func_8010098C(void) {
    PS1_FN(StgFn, PS1_P(u32, D_8012E8DC[*(s8 *)&D_800C1B62])[*(s8 *)&D_800C1B61])((StgRec *)D_800989F8);
}

void func_8001D974(void);

void func_801009E0(StgRec *arg0) {
    if (func_8001DA58(0x7B0U) != 0) {
        func_8001DDE4(0);
        return;
    }
    switch (arg0->f04) {
    case 0:
        if (D_800C1B62[0] == 8) {
            arg0->f04 = 1;
        } else {
            arg0->f04 = 0xFF;
        }
        break;
    case 1:
        if (func_8001DA58(0x56U) != 0) {
            func_8001D974();
            arg0->f04 = 0xFF;
        }
        break;
    }
}

extern StgPos D_80100004;


void func_80100A80(StgRec *arg0) {
    StgPos pt = D_80100004;

    if (func_8001DA58(0x7B0U) != 0) {
        func_8001DDE4(0);
        return;
    }
    switch (arg0->f04) {
    case 0:
        if (func_8001DA58(0x35U) != 0) {
            func_8003AC9C(func_80048C60((s16 *)&pt), 0x31500);
            arg0->f04 = 0xFF;
        } else {
            arg0->f04 = 1;
        }
        break;
    case 1:
        if (func_8001DA58(0x604U) != 0) {
            func_8001DA8C(0x35U);
            func_8001DDE4(0x43);
            arg0->f04 = 0xFF;
        }
        break;
    }
}

void func_8001DF10();
extern s32 D_8012E944;

void func_80100B70(StgRec *arg0) {
    if (func_8001DA58(0x7B0U) != 0) {
        func_8001DDE4(0);
        return;
    }
    switch (arg0->f04) {
    case 0:
        if (func_8001DA58(0x57U) == 0) {
            func_8001DF10(&D_8012E944);
            arg0->f04 = 1;
        } else {
            arg0->f04 = 0xFF;
        }
        return;
    case 1:
        if (func_8001DA58(0x57U) != 0) {
            func_8001DA8C(0x57U);
            func_8001DDE4(0x44);
            arg0->f04 = 0xFF;
        }
        break;
    }
}

void func_80100C24(StgRec *arg0) {
    if (func_8001DA58(0x7B0) != 0) {
        func_8001DDE4(0);
    }
}

void func_80100C54(StgRec *arg0) {}

void func_80100C5C(StgRec *arg0) {
    if (func_8001DA58(0x7B0) != 0) {
        func_8001DDE4(0);
    }
}

void func_80100C8C(StgRec *arg0) {}

void func_80100C94(StgRec *arg0) {}

void func_80100C9C(StgRec *arg0) {}

void func_80100CA4(StgRec *arg0) {}

void func_80100CAC(StgRec *arg0) {}

void func_80100CB4(StgRec *arg0) {}

void func_80100CBC(StgRec *arg0) {}

void func_80100CC4(StgRec *arg0) {}

void func_80100CCC(StgRec *arg0) {}

void func_8001D854(u8);

void func_80100CD4(StgRec *arg0) {
    switch (arg0->f04) {
    case 0:
        if (func_8001DA58(0x58U) != 0) {
            if (func_8001DA58(0x6CU) == 0) {
                arg0->f04 = 2;
            } else {
                arg0->f04 = 0xFF;
            }
        } else {
            arg0->f04 = 1;
        }
        return;
    case 1:
        if (func_8001DA58(0x58U) != 0) {
            func_8001DA8C(0x58U);
            func_8001DDE4(0x45);
            arg0->f04 = 0xFF;
        }
        break;
    case 2:
        if (func_8001DA58(0x6CU) != 0) {
            func_8001DA8C(0x6CU);
            func_8001D854(0x10);
            func_80017C30(0xEU);
            func_8001DDE4(0x46);
            arg0->f04 = 0xFF;
        }
        break;
    }
}

void func_80100DB8(StgRec *arg0) {}

extern u32 D_8012E94C[];

void func_80100DC0(StgRec *arg0) {
    PS1_FN(StgFn, D_8012E94C[arg0->f04])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80100DFC);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80100FC4);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_801010E8);

void Cd_enqueue_4_id(u32);
s32 Cd_is_busy(void);
s32 func_8001D878(void);

void func_8001F158(void);
extern s32 D_801396FC;

void func_80101304(StgRec *arg0) {
    switch (arg0->f06) {
    case 0:
        if (Cd_is_busy() == 0) {
            arg0->f06 = arg0->f06 + 1;
        }
        return;
    case 1:
        if (arg0->f10 >= 0x96) {
            Cd_enqueue_4_id(0x20000017);
            arg0->f06 = arg0->f06 + 1;
        }
        return;
    case 2:
        if (func_8001D878() != 0) {
            arg0->f05 = 1;
            arg0->f06 = 0;
            arg0->state = (u8)(arg0->state & 0x7F);
            func_8001F158();
        }
        break;
    }
}

void func_801013D4(void) {}

s32 func_8003AC9C(s32 slot, s32 key);
extern u8 D_8012E958[];
extern s16 D_801396F4;

void func_801013DC(StgRec *arg0) {
    s8 temp_v0;
    s8 var_s0;

    var_s0 = 1;
    if (arg0->f10 == 0) {
        func_8003AC9C(D_801396F4, 0x70000);
        do {
            func_8001EAE8(D_8012E958 + var_s0 * 0x14);
            temp_v0 = var_s0 + 1;
            var_s0 = temp_v0;
        } while (temp_v0 < 0xB);
    }
}

void func_80101464(StgRec *arg0) {
    if (arg0->f10 == 0) {
        ((PL_WORK *)D_800B51B0)->f00 &= 0xFD;
    }
}

void func_80101494(void) {}

void func_8010149C(void) {}

u8 *func_80031618(void);

void func_801014A4(StgRec *arg0) {
    s8 i;
    s8 j;
    StgRec *rec;

    i = 0;
    if (arg0->f10 == 0) {
        do {
            rec = (StgRec *)func_80031618();
            if (rec != NULL) {
                rec->f00 = 1;
                rec->f02 = 0x1C;
                rec->f03 = 1;
                rec->f0C = 0;
                rec->f0D = i;
            }
            i++;
        } while (i < 0x20);
        PS1_P(StgRec, arg0->f30)->f00 &= 0xFD;
        j = 0xB;
        do {
            func_8001EAE8(D_8012E958 + j * 0x14);
            j++;
        } while (j < 0xE);
    }
}

void func_8010158C(StgRec *arg0) {
    s8 i;
    s32 mask;

    if (arg0->f10 == 0) {
        i = 4;
        mask = ~2;
        do {
            u8 *p = PS1_P(u8, ((u32 *)arg0)[9 + i]); /* PS1-layout: the object words from 0x24 */

            i++;
            *p &= mask;
        } while (i < 0xA);
    }
}

void func_801015E4(void) {}

void func_801015EC(void) {}

void func_801015F4(void) {}

void func_801015FC(void) {}

void func_80101604(void) {}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010160C);

void func_801017F4(void) {}

void func_801017FC(void) {}

void func_80101804(void) {}

void func_8010180C(void) {}

void func_80101814(void) {}

void func_8010181C(void) {}

void func_80101824(void) {}

void func_8010182C(StgRec *arg0) {
    StgRec *temp_v0;

    if (arg0->f10 == 0) {
        temp_v0 = PS1_P(StgRec, arg0->f24);
        temp_v0->pos.y = -1;
        temp_v0->pos.z = -0x200;
        temp_v0->f20 = 0xFFFF0000;
        temp_v0->f24 = 0xFE000000;
        temp_v0->pos.x = 0;
        temp_v0->f1C = 0;
        temp_v0->f58 = 0;
        temp_v0->f54 = 0;
        temp_v0->f56 = 0x800;
        arg0->f06 = 0;
    }
}

void func_80101884(void) {}

void func_8010188C(void) {}

void func_80101894(void) {}

void func_8010189C(StgRec *arg0) {
    s8 temp_v0_2;
    s8 var_s0;
    StgMove *temp_v0;

    var_s0 = 0xE;
    if (arg0->f10 == 0) {
        temp_v0 = PS1_P(StgMove, *(u32 *)&arg0->f50); /* PS1-layout */
        temp_v0->pos.y = -1;
        temp_v0->pos.z = 0x400;
        temp_v0->fix.y = -0x10000;
        temp_v0->pos.x = 0;
        temp_v0->fix.x = 0;
        temp_v0->fix.z = 0x04000000;
        temp_v0->rot.z = 0;
        temp_v0->rot.x = 0;
        temp_v0->rot.y = 0;
        do {
            func_8001EAE8(D_8012E958 + var_s0 * 0x14);
            temp_v0_2 = var_s0 + 1;
            var_s0 = temp_v0_2;
        } while (temp_v0_2 < 0x12);
    }
}

void func_8010194C(void) {}

void func_80101954(StgRec *arg0) {
    u8 i;
    u8 *fx;
    u8 *child;

    if (arg0->f10 == 0) {
        i = 0;
        do {
            child = PS1_P(u8, *(u32 *)((u8 *)arg0 + ((u32)i << 2) + 0x5C) /* PS1-layout */);
            fx = func_80031618();
            if (fx != NULL) {
                fx[0] = 1; /* PS1-layout */
                fx[2] = 0x1C; /* PS1-layout */
                fx[3] = 3; /* PS1-layout */
                fx[0xC] = child[1]; /* PS1-layout */
                fx[0xD] = 0; /* PS1-layout */
            }
            fx = func_80031618();
            if (fx != NULL) {
                fx[0] = 1; /* PS1-layout */
                fx[2] = 0x1C; /* PS1-layout */
                fx[3] = 4; /* PS1-layout */
                fx[0xC] = child[1]; /* PS1-layout */
                fx[0xD] = i; /* PS1-layout */
                fx[0xE] = 0; /* PS1-layout */
            }
            fx = func_80031618();
            if (fx != NULL) {
                fx[0] = 1; /* PS1-layout */
                fx[2] = 0x1C; /* PS1-layout */
                fx[3] = 4; /* PS1-layout */
                fx[0xC] = child[1]; /* PS1-layout */
                fx[0xD] = i; /* PS1-layout */
                fx[0xE] = 1; /* PS1-layout */
            }
            i++;
        } while (i < 4);
    }
    if (arg0->f10 >= 5) {
        func_801022DC((s32)PS1_A(arg0), 0);
    }
}

void func_80101A8C(StgRec *arg0) {
    if (arg0->f10 >= 5) {
        func_801022DC((s32)PS1_A(arg0), 0);
    }
}

void func_80101AC0(StgRec *arg0) {
    u8 *temp_a0;
    u8 *temp_v1;
    u8 temp_v0;

    if (arg0->f10 == 0) {
        temp_a0 = func_80031618();
        if (temp_a0 != NULL) {
            temp_v1 = PS1_P(u8, arg0->f24);
            temp_a0[0] = 1;
            temp_a0[2] = 0x1C;
            temp_a0[3] = 2;
            temp_v0 = temp_v1[1];
            temp_a0[0xD] = 0;
            temp_a0[0xC] = temp_v0;
        }
    }
    func_801022DC((s32)PS1_A(arg0), 0);
}

void func_80101B38(s32 arg0) {
    func_801022DC(arg0, 0x1);
}

void func_80101B58(s32 arg0) {
    func_801022DC(arg0, 0x2);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80101B78);

void func_80101BF0(StgRec *arg0) {
    u16 temp_v0;
    StgMove *temp_v1;

    temp_v1 = PS1_P(StgMove, *(u32 *)&arg0->f50); /* PS1-layout */
    temp_v0 = temp_v1->pos.z + 3;
    temp_v1->pos.z = temp_v0;
    temp_v1->fix.z = (s32)((u32)temp_v0 << 0x10);
}

void Cd_enqueue_2(s32, s32, s32);
void func_8001F580(s32, s32, s32);
void func_8002EE90(s32, s32);

void func_80101C14(StgRec *arg0) {
    u8 next;

    if (arg0->f10 == 0) {
        arg0->f06 = 0;
    }
    switch (arg0->f06) {
    case 0:
        func_8002EE90(0x156, 0x80);
        Cd_enqueue_2(0, 1, 0);
        next = (u8)(arg0->f06 + 1);
        arg0->state = (u8)(arg0->state | 0x80);
        arg0->f06 = next;
        return;
    case 1:
        func_8001F580(0xBD, 1, 1);
        arg0->f05 = 2;
        arg0->f06 = (u8)(arg0->f06 + 1);
        return;
    case 2:
        if (Cd_is_busy() != 0) {
            return;
        }
        arg0->f06 = (u8)(arg0->f06 + 1);
        return;
    case 3:
        if (arg0->f10 >= 0x78) {
            Cd_enqueue_4_id(0x20000018);
            arg0->f06 = (u8)(arg0->f06 + 1);
        }
        return;
    case 4:
        if (func_8001D878() != 0) {
            arg0->f05 = 3;
            arg0->f06 = 0;
            arg0->state = (u8)(arg0->state & 0x7F);
            func_8001F158();
        }
        break;
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80101D40);

void func_80101DB8(void) {}

void func_80101DC0(StgRec *arg0) {
    StgMove *temp_a1;

    if (arg0->f10 == 0) {
        temp_a1 = PS1_P(StgMove, arg0->f28);
        temp_a1->pos.x = -0x1EA;
        temp_a1->pos.z = -0x99C;
        temp_a1->fix.x = 0xFE160000;
        temp_a1->fix.z = 0xF6640000;
        temp_a1->pos.y = -1;
        temp_a1->fix.y = 0xFFFF0000;
        temp_a1->rot.z = 0;
        temp_a1->rot.x = 0;
        temp_a1->rot.y = 0x9C8;
        temp_a1 = PS1_P(StgMove, arg0->f2C);
        temp_a1->pos.x = -0x19E;
        temp_a1->pos.z = -0x950;
        temp_a1->fix.x = 0xFE620000;
        temp_a1->pos.y = -1;
        temp_a1->fix.y = 0xFFFF0000;
        temp_a1->fix.z = 0xF6B00000;
        temp_a1->rot.z = 0;
        temp_a1->rot.x = 0;
        temp_a1->rot.y = 0;
    }
}

void func_80101E54(StgRec *arg0) {
    s32 i;
    StgRec *h;
    StgRec *o;
    StgMove *m;

    if (arg0->f10 == 0) {
        i = 0;
        do {
            /* the (u8)i index and the (u8)i loop test below keep the original byte counter: without both casts 39 listing lines change */
            h = PS1_P(StgRec, *(u32 *)((u8 *)arg0 + ((u32)(u8)i << 2) + 0x30)); /* PS1-layout */
            o = (StgRec *)func_80031618();
            if (o != NULL) {
                o->f00 = 1;
                o->f02 = 0x1C;
                o->f03 = 3;
                o->f0C = h->f01;
                o->f0D = 0;
            }
            o = (StgRec *)func_80031618();
            if (o != NULL) {
                o->f00 = 1;
                o->f02 = 0x1C;
                o->f03 = 4;
                o->f0C = h->f01;
                o->f0D = i;
                o->f0E = 0;
            }
            o = (StgRec *)func_80031618();
            if (o != NULL) {
                o->f00 = 1;
                o->f02 = 0x1C;
                o->f03 = 4;
                o->f0C = h->f01;
                o->f0D = i;
                o->f0E = 1;
            }
            i++;
        } while ((u8)i < 4);
        /* rotation stores in z, x, y order: swapping the two zero stores changes four lines across the two blocks */
        m = (StgMove *)PS1_P(StgRec, arg0->f28);
        m->pos.x = 0x227;
        m->pos.z = -0x15A;
        m->fix.x = 0x02270000;
        m->fix.z = (s32)0xFEA60000;
        m->pos.y = -1;
        m->fix.y = (s32)0xFFFF0000;
        m->rot.z = 0;
        m->rot.x = 0;
        m->rot.y = 0x4AA;
        /* the position and fixed-position stores interleave x, z, x, z, y, y and the rotation stores go z, x, y: normalising either changes six lines */
        m = (StgMove *)PS1_P(StgRec, arg0->f2C);
        m->pos.x = 0x182;
        m->pos.z = -0x300;
        m->fix.x = 0x01820000;
        m->fix.z = (s32)0xFD000000;
        m->pos.y = -1;
        m->fix.y = (s32)0xFFFF0000;
        m->rot.z = 0;
        m->rot.x = 0;
        m->rot.y = 0x400;
    }
    func_801022DC(PS1_A(arg0), 1);
}

void func_80101FFC(StgRec *arg0) {
    if (arg0->f10 < 0x55) {
        func_801022DC((s32)PS1_A(arg0), 1);
    }
}

void func_80102030(StgRec *arg0) {
    StgMove *temp_a2;

    if (arg0->f10 == 0) {
        temp_a2 = PS1_P(StgMove, arg0->f28);
        temp_a2->pos.x = 0x300;
        temp_a2->pos.y = -1;
        temp_a2->pos.z = -0x100;
        temp_a2->fix.x = 0x3000000;
        temp_a2->fix.y = 0xFFFF0000;
        temp_a2->fix.z = -0x1000000;
        temp_a2->rot.z = 0;
        temp_a2->rot.x = 0;
        temp_a2->rot.y = 0x300;
        temp_a2 = PS1_P(StgMove, arg0->f2C);
        temp_a2->pos.x = 0x200;
        temp_a2->pos.y = -1;
        temp_a2->pos.z = -0x2C0;
        temp_a2->fix.x = 0x2000000;
        temp_a2->fix.y = 0xFFFF0000;
        temp_a2->fix.z = 0xFD400000;
        temp_a2->rot.z = 0;
        temp_a2->rot.x = 0;
        temp_a2->rot.y = 0x500;
    }
}

void func_801020C4(StgRec *arg0) {
    s8 i;
    StgRec *c;
    s32 mask;

    if (arg0->f10 == 0) {
        i = 3;
        mask = ~2; /* Matching form: the clear mask is kept in a register across the loop (*p &= ~2 directly changes four listing lines). */
        c = PS1_P(StgRec, arg0->f28);
        c->pos.x = -0xC0;
        c->pos.z = -0x140;
        c->f1C = 0xFF400000;
        c->f24 = 0xFEC00000;
        c->pos.y = -1;
        c->f20 = 0xFFFF0000;
        c->f58 = 0;
        c->f54 = 0;
        c->f56 = 0xE00;
        c = PS1_P(StgRec, arg0->f2C);
        c->pos.x = 0x3C;
        c->pos.z = -0x200;
        c->f1C = 0x3C0000;
        c->f24 = 0xFE000000;
        c->pos.y = -1;
        c->f20 = 0xFFFF0000;
        c->f58 = 0;
        c->f54 = 0;
        c->f56 = 0x800;
        do {
            u8 *p = PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x24 + i * 4)) /* PS1-layout */;
            i++;
            *p &= mask;
        } while (i < 7);
    }
}

void func_80102198(void) {}

void func_801021A0(void) {}

void func_801021A8(StgRec *arg0) {
    StgRec *temp_v0;

    if (arg0->f10 == 0) {
        temp_v0 = PS1_P(StgRec, arg0->f24);
        temp_v0->pos.y = -1;
        temp_v0->pos.z = 0x200;
        temp_v0->f20 = 0xFFFF0000;
        temp_v0->f24 = 0x02000000;
        temp_v0->pos.x = 0;
        temp_v0->f1C = 0;
        temp_v0->f58 = 0;
        temp_v0->f54 = 0;
        temp_v0->f56 = 0x800;
    }
}

void func_801021FC(StgRec *arg0) {
    StgMove *temp_t0;

    if (arg0->f10 == 0) {
        temp_t0 = PS1_P(StgMove, arg0->f28);
        temp_t0->pos.x = -0x1F;
        temp_t0->pos.y = -1;
        temp_t0->pos.z = -0x200;
        temp_t0->fix.x = 0xFFE10000;
        temp_t0->fix.y = 0xFFFF0000;
        temp_t0->fix.z = 0xFE000000;
        temp_t0->rot.z = 0;
        temp_t0->rot.x = 0;
        temp_t0->rot.y = 0x800;
        temp_t0 = PS1_P(StgMove, arg0->f2C);
        temp_t0->pos.x = 0x1F;
        temp_t0->pos.y = -1;
        temp_t0->pos.z = -0x200;
        temp_t0->fix.x = 0x1F0000;
        temp_t0->fix.y = 0xFFFF0000;
        temp_t0->fix.z = 0xFE000000;
        temp_t0->rot.z = 0;
        temp_t0->rot.x = 0;
        temp_t0->rot.y = 0x800;
    }
}

void func_80102288(void) {}

void func_80102290(StgRec *arg0) {
    if (arg0->f10 == 0xDC) {
        func_80017C30(0xA);
        arg0->state = (u8) (arg0->state | 0x80);
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_801022DC);

extern u8 D_80139702;
extern u8 D_80139701;
extern u8 D_80139700;
extern u32 D_8012F74C[];
extern u32 D_80139708;
void func_80102438(s32 arg0) {
    u32 *p = &D_8012F74C[arg0];

    D_80139702 = 0;
    D_80139701 = 0;
    D_80139700 = 0;
    D_80139708 = *p;
}

extern u8 D_80139705;
extern u8 D_80139704;
extern u8 D_80139703;
extern u32 D_8012F794[];
extern u32 D_8013970C;
void func_80102470(s32 arg0) {
    u32 *p = &D_8012F794[arg0];

    D_80139705 = 0;
    D_80139704 = 0;
    D_80139703 = 0;
    D_8013970C = *p;
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_801024A8);

extern s16 D_800C3560;
extern s16 D_800C3562;
extern s16 D_800C3564;
extern s16 D_800C356A;
extern s8 D_800C356C;
extern s8 D_800C356D;
extern s8 D_800C356E;
extern s8 D_800C356F;
extern u8 D_800C3570;
extern u8 D_800C3571;

void func_80102590(s32 arg0) {
    D_800C356C = -1;
    D_800C356E = 0x1A;
    D_800C356F = (s8) arg0;
    D_800C3560 = 0;
    D_800C3562 = 0;
    D_800C3564 = 0;
    D_800C356A = 0;
    D_800C356D = 0;
    D_800C3571 = 0xFF;
    D_800C3570 = 0xFF;
}

/* The display buffer D_80098934 points at (PS1-layout, partial): its ordering table head at 0x74. */
typedef struct {
    u8 pad0[0x74];
    u32 ot;
} StgDB;
PS1_LAYOUT(StgDB, 0x78);
extern u32 D_80098934[];

/* A 24-segment fan of semi-transparent flat-shaded triangles (centre x, y; radius; red) taken from the primitive buffer (scratchpad 0x70,
 * 0x1C bytes each) and put at the head of the display buffer's ordering table, then a draw-mode packet. */
void func_801025F4(s16 x, s16 y, s16 radius, s16 red) {
    s32 i = 0;
    s32 ang;
    s32 ang2;
    POLY_G3 *p;
    DR_MODE *dm;
    u32 *prim_ptr = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
    u32 *prim_ptr2; /* a second pointer to the same scratchpad word: one shared pointer takes another register and reload order */
    StgDB *db;
    u32 *ot; /* the loop's own local for the table head: sharing db with the tail changes the register and load order */

    do {
        p = PS1_P(POLY_G3, *prim_ptr);
        setlen(p, 6);
        setcode(p, 0x30);
        SetSemiTrans(p, 1);
        ang = i * 0xAA;
        p->x0 = x;
        p->y0 = y;
        p->x1 = x + ((radius * rcos(ang)) >> 0xC);
        p->y1 = y + ((radius * rsin(ang)) >> 0xC);
        ang2 = (i + 1) * 0xAA;
        p->x2 = x + ((radius * rcos(ang2)) >> 0xC);
        p->y2 = y + ((radius * rsin(ang2)) >> 0xC);
        p->r0 = red;
        p->r1 = 0;
        p->r2 = 0;
        p->g0 = 0;
        p->g1 = 0;
        p->g2 = 0;
        p->b0 = 0;
        p->b1 = 0;
        p->b2 = 0;
        *prim_ptr += 0x1C;
        ot = &PS1_P(StgDB, D_80098934[0])->ot;
        addPrim(ot, p);
        i += 1;
    } while (i < 0x18);
    prim_ptr2 = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
    dm = PS1_P(DR_MODE, *prim_ptr2);
    SetDrawMode(dm, 0, 0, 0x2F, NULL);
    *prim_ptr2 += 0xC;
    db = PS1_P(StgDB, D_80098934[0]);
    addPrim(&db->ot, dm);
}

void func_8010282C(StgRec *arg0, s32 arg1) {
    u8 *temp_v0;

    temp_v0 = func_80031618();
    if (temp_v0 != NULL) {
        temp_v0[0] = 1;
        temp_v0[2] = 0x20;
        temp_v0[3] = (s8)arg1;
        temp_v0[6] = temp_v0[6] | 0x20;
        arg0->fA0 = PS1_A(temp_v0);
    }
}

void Cd_enqueue_6(s32);

void func_8010288C(StgRec *arg0) {
    switch (arg0->f06) {
    case 0:
        Cd_enqueue_6(0x13);
        D_801396FC |= 0x80;
        arg0->f05 = arg0->f05 + 1;
        arg0->f06 = arg0->f06 + 1;
        return;
    case 1:
        if (Cd_is_busy() == 0) {
            D_801396FC &= ~0x80;
            arg0->f05 = arg0->f05 + 1;
            arg0->f06 = arg0->f06 + 1;
        }
        return;
    case 2:
        if (arg0->f10 >= 0xB4) {
            Cd_enqueue_4_id(0x2001001F);
            D_801396FC |= 0x80;
            arg0->f05 = arg0->f05 - 1;
            arg0->f06 = arg0->f06 + 1;
        }
        break;
    case 3:
        if (func_8001D878() != 0) {
            D_801396FC &= ~0x80;
            arg0->f06 = 0;
            arg0->f05 = arg0->f05 + 1;
            func_8001F158();
        }
        break;
    }
}

void func_801029E8(StgRec *arg0) {
    switch (arg0->f10) {
    case 0x0:
        PS1_P(StgRec, arg0->f24)->f09 = 0;
        return;
    case 0x1E:
    case 0x28:
        PS1_P(StgRec, arg0->f24)->f09++;
        return;
    }
}

void func_80102A50(StgRec *arg0) {
    switch (arg0->f10) {
    case 0x0:
        PS1_P(StgRec, arg0->f24)->f09 = 0;
        return;
    case 0x78:
        PS1_P(StgRec, arg0->f24)->f09++;
        return;
    }
}

u8 *func_80031734(void);
void func_801024A8();

void func_80102A9C(StgRec *arg0) {
    PL_WORK *pl;
    s32 i;
    StgRec *o;

    pl = (PL_WORK *)D_800B51B0;
    switch (arg0->f10) {
    case 0x0:
        i = 0;
        do {
            o = (StgRec *)func_80031734();
            if (o != NULL) {
                o->f02 = 0x37;
                o->f03 = i + 4;
                o->f38.x = i * 0x400 - 0x200;
                o->f38.y = -0xC0;
                o->f38.z = -0x300;
                o->f00 |= 1;
            }
            i += 1;
        } while (i < 2);
        pl->kind = 3;
        pl->f09 = 1;
        pl->savedPos.y = -0xC1;
        pl->savedPos.z = 0x898;
        pl->savedRot.y = 0x800;
        pl->f448 = 0x84;
        pl->savedPos.x = 0;
        pl->savedRot.x = 0;
        pl->savedRot.z = 0;
        pl->f76 = 0;
        pl->f74 = 0;
        pl->f00 |= 3;
        pl->fBD |= 0x10;
        pl->savedFix.x = (s32)((u32)pl->savedPos.x << 0x10);
        pl->savedFix.y = (s32)((u32)pl->savedPos.y << 0x10);
        pl->savedFix.z = (s32)((u32)pl->savedPos.z << 0x10);
        func_80102470(0);
        func_80102438(0);
        break;
    case 0x50:
        func_80102438(3);
        pl->f448 = 0x85;
        break;
    }
    func_801024A8();
}


void func_80102C14(StgRec *arg0) {
    s32 temp_v1;
    StgRec *temp_v1_2;

    temp_v1 = arg0->f10;
    switch (temp_v1) {
    case 0x0:
        PS1_P(StgRec, arg0->f24)->f09 = 0;
        func_80102470(1);
        func_80102438(1);
        break;
    case 0x3C:
        temp_v1_2 = PS1_P(StgRec, arg0->f24);
        temp_v1_2->f09 = (u8) (temp_v1_2->f09 + 1);
        break;
    case 0x64:
        func_80102438(4);
        break;
    }
    func_801024A8();
}

void func_80102CA4(StgRec *arg0) {
    if (arg0->f10 == 0) {
        PS1_P(StgRec, arg0->f24)->f09 = 0;
    }
}

extern s8 D_800BBA90;
extern s32 D_800BBA94;
extern s32 D_800BBA98;
extern s16 D_800BBA9C;
extern s16 D_800BBA9E;
extern u8 D_8012F7B8[];

void func_80102CC8(StgRec *arg0) {
    if (arg0->f10 == 0) {
        func_80102590(0xE);
        D_800BBA90 = 3;
        D_800BBA9E = 0xE0;
        D_800BBA9C = 0;
        D_800BBA94 = 0;
        D_800BBA98 = 0xE00000;
        func_8010282C(arg0, 0);
        ((StgRec *)func_8001EAE8(D_8012F7B8))->f58 = 0x140;
        /* signed byte views: the original keeps the mask -3 in a register (matching form) */
        *(s8 *)PS1_P(u8, arg0->f24) &= ~2;
        *(s8 *)&((PL_WORK *)D_800B51B0)->f00 &= ~2;
        return;
    }
    if (arg0->f10 < 0x168) {
        D_800BBA98 = D_800BBA98 + -43690.88512;
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80102DD8);

void func_8010282C(StgRec *, s32);
extern u8 D_8012F7CC[0x14]; /* a 0x14-byte spawn record */

void func_80102E8C(StgRec *arg0) {
    StgRec *temp_v0;
    StgRec *temp_v1;
    u8 temp_v1_u8;

    if (arg0->f10 == 0) {
        func_80031988(PS1_P(u8, arg0->fA0));
        func_8010282C(arg0, 2);
        PS1_P(StgMove, arg0->f28)->rot.y = 0x800;
        temp_v0 = (StgRec *)func_8001EAE8(D_8012F7CC);
        temp_v1_u8 = PS1_P(StgRec, arg0->f28)->f01;
        *(u32 *)&temp_v0->f48 = 0; /* PS1-layout */
        temp_v0->f0C = temp_v1_u8;
    } else {
        temp_v1 = PS1_P(StgRec, arg0->f2C);
        *(s32 *)&temp_v1->f48 += 0x10; /* PS1-layout */
    }
}

extern s32 D_800BBACC;
extern s32 D_800BBAD0;
extern s16 D_800BBAD4;
extern s16 D_800BBAD6;
extern u8 D_8012F7E0[0x14]; /* a 0x14-byte spawn record */
extern s8 D_800BBAC8;

void func_80102F20(StgRec *arg0) {
    StgRec *temp_v1;
    StgRec *temp_v0;

    if (arg0->f10 == 0) {
        func_80031824(PS1_P(u8, arg0->f28));
        func_80031A4C(PS1_P(u8, arg0->f2C));
        func_80031988(PS1_P(u8, arg0->fA0));
        func_8010282C(arg0, 3);
        temp_v0 = (StgRec *)func_8001EAE8(D_8012F7E0);
        temp_v0->f09 = 1;
        *(u32 *)&temp_v0->f48 = 0; /* PS1-layout */
        D_800BBAC8 = 3;
        D_800BBAD4 = 0;
        D_800BBAD6 = 0;
        D_800BBACC = 0;
        D_800BBAD0 = 0;
        return;
    }
    temp_v1 = PS1_P(StgRec, arg0->f28);
    *(u32 *)&temp_v1->f48 = *(u32 *)&temp_v1->f48 + 0x30; /* PS1-layout */
}

extern s8 D_800BBAC8;
extern s32 D_800BBB04;
extern s32 D_800BBB08;
extern s16 D_800BBB0C;
extern s16 D_800BBB0E;
extern u8 D_8012F7F4[0x14]; /* a 0x14-byte spawn record */
extern s8 D_800BBB00;

void func_80102FEC(StgRec *arg0) {
    StgRec *temp_v0;
    StgRec *temp_v1;

    if (arg0->f10 == 0) {
        func_80031A4C(PS1_P(u8, arg0->f28));
        func_80031988(PS1_P(u8, arg0->fA0));
        temp_v0 = (StgRec *)func_8001EAE8(D_8012F7F4);
        temp_v0->f09 = 2;
        *(u32 *)&temp_v0->f48 = 0; /* PS1-layout */
        D_800BBAC8 = 0;
        D_800BBB00 = 3;
        D_800BBB0C = 0;
        D_800BBB0E = 0;
        D_800BBB04 = 0;
        D_800BBB08 = 0;
        return;
    }
    temp_v1 = PS1_P(StgRec, arg0->f28);
    *(u32 *)&temp_v1->f48 = *(u32 *)&temp_v1->f48 + 8; /* PS1-layout */
}

void func_80102590(s32 arg0);
extern s8 D_800BBB00;

void func_801030A8(StgRec *arg0) {
    if (arg0->f10 == 0) {
        func_80031A4C(PS1_P(u8, arg0->f28));
        D_800BBB00 = 0;
        func_80102590(0xA);
    }
}

extern s8 D_800BBB38;
extern u8 D_8012F808[];

void func_801030EC(StgRec *arg0) {
    if (arg0->f10 == 0) {
        func_80102590(0xD);
        D_800BBB38 = 3;
        func_8001EAE8(&D_8012F808[0x00]);
        func_8001EAE8(&D_8012F808[0x14]);
        func_8001EAE8(&D_8012F808[0x28]);
        func_8001EAE8(&D_8012F808[0x3C]);
        func_8001EAE8(&D_8012F808[0x50]);
        func_8001EAE8(&D_8012F808[0x64]);
        func_8001EAE8(&D_8012F808[0x78])[9] = 3;
    }
}

void func_8010317C(StgRec *arg0) {
    if (arg0->f10 == 0) {
        func_80031A4C(PS1_P(u8, arg0->f40));
    } else if (arg0->f10 == 0x78) {
        func_80017C30(8);
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_801031C8);

void func_80103330(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (arg0->f10) {
    case 0:
        pl->f00 |= 2;
        func_80102470(2);
        func_80102438(2);
        PS1_P(StgRec, arg0->f24)->f09 = 0;
        break;
    case 0x78:
        func_80102438(5);
        break;
    case 0xF0:
        func_80102470(3);
        break;
    case 0x127:
        func_80102438(5);
        func_80102470(2);
        break;
    }
    func_801024A8();
}

void func_801033FC(StgRec *arg0) {
    switch (arg0->f10) {
    case 0x0:
        PS1_P(StgRec, arg0->f24)->f09 = 0;
        return;
    case 0x1E:
        PS1_P(StgRec, arg0->f24)->f09++;
        return;
    }
}

void func_8001E6C0(s32, s32, s32);
void func_8001EC0C(void);
void func_8001F070(void);
void func_8001F1DC(void);
s32 func_80042238(u8 *);
void func_8001A008(s16, s32, s32);
extern u32 D_800BC7F0;
extern u8 D_8012F7A4[0x14]; /* a 0x14-byte spawn record */
extern u8 D_8012F894[];
extern u8 D_8012FE48[];

void func_80103448(StgRec *h) {
    TitleCtl *arg0 = (TitleCtl *)h; /* PS1-layout: the title controller record */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (arg0->sub) {
    case 0:
        func_8001A008(0x2E, 1, 0);
        pl->f00 &= 0xFD;
        func_8002EE90(0x17E, 0x80);
        func_8001E6C0(0, 0, 0);
        func_80102590(2);
        func_8001F1DC();
        D_800BC7F0 = PS1_A(D_8012F894);
        arg0->cb = PS1_A(D_8012FE48);
        arg0->f0C = 0;
        func_8001EAE8(D_8012F7A4);
        arg0->sub++;
        break;
    case 1:
        if (func_80042238((u8 *)pl) != 0) {
            func_8002EE90(0x100, 0x80);
            arg0->sub++;
        }
        break;
    case 2:
        D_801396FC = 0;
        arg0->sub = 0;
        arg0->f06 = 0;
        *((u8 *)arg0 + 7) = 0; /* PS1-layout: the byte after f06 */
        arg0->state++;
        break;
    }
    func_8001EC0C();
    func_8001F070();
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010358C);

void func_8003697C(void);
void func_80039820(void);
void func_80042314(u8 *);
s32 func_8011BC80(void);
extern s16 D_80098A72;
extern s8 D_800A395C;

/* The scene start object: step 0 resets the player's saved position and angles and starts the CD, steps 1-2 wait, step 3 sets up the screen fade and ends the object. */
void func_801036F4(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (arg0->f05) {
    case 0:
        if (D_80098A72 == 0) {
            pl->kind = 3;
            pl->f09 = 1;
            pl->savedPos.y = -1;
            pl->savedFix.y = 0xFFFF0000;
            D_800BBA90 = 0;
            D_800BBAC8 = 0;
            D_800BBB00 = 0;
            D_800BBB38 = 0;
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
            if (D_801396FC & 2) {
                func_8002EE90(0x17E, 0x80);
                Cd_enqueue_6(0x13);
            }
            arg0->f05 = arg0->f05 + 1;
        }
        return;
    case 1:
        if (D_801396FC & 2) {
            arg0->f05 = 2;
            return;
        }
        arg0->f05 = 3;
        return;
    case 2:
        if (Cd_is_busy() == 0) {
            arg0->f05 = arg0->f05 + 1;
        }
        break;
    case 3:
        pl->f00 |= 3;
        if (!(D_801396FC & 2)) {
            func_8002EE90(0x17E, 0x80);
        }
        func_8003697C();
        D_800A395C = 1;
        func_80039820();
        if (D_801396FC != 0) {
            func_80017C30(0);
        }
        D_800C356C = -1;
        D_800C3570 = 0xFF; /* stored here, not in its asm position: it keeps the 0xFF load ahead of the other stores */
        D_800C356E = 0x1A;
        D_800C356F = 0xF;
        D_800C3562 = -1;
        D_800C3560 = 0;
        D_800C3564 = 0;
        D_800C356A = 0x800;
        D_800C356D = 0;
        D_800C3571 = 0xFF;
        func_8011BC80();
        func_80042314((u8 *)pl);
        arg0->f00 = 0;
        break;
    }
}

extern u32 D_8012FED8[];

void func_801039A0(StgRec *arg0) {
    PS1_FN(StgFn, D_8012FED8[arg0->f04])(arg0);
}

extern u8 D_80139716;
extern u8 D_80139715;
extern u8 D_80139714;
extern u32 D_8012FF0C[];
extern u32 D_8013971C;
void func_801039DC(s32 arg0) {
    u32 *p = &D_8012FF0C[arg0];

    D_80139716 = 0;
    D_80139715 = 0;
    D_80139714 = 0;
    D_8013971C = *p;
}

extern u8 D_80139719;
extern u8 D_80139718;
extern u8 D_80139717;
extern u32 D_8012FF50[];
extern u32 D_80139720;
void func_80103A14(s32 arg0) {
    u32 *p = &D_8012FF50[arg0];

    D_80139719 = 0;
    D_80139718 = 0;
    D_80139717 = 0;
    D_80139720 = *p;
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80103A4C);

void func_80103B34(s8 arg0, s16 arg1, s16 arg2, s16 arg3, u16 arg4) {
    D_800C356C = -1;
    D_800C356E = 0x1A;
    D_800C356F = arg0;
    D_800C3560 = arg1;
    D_800C3562 = arg2;
    D_800C3564 = arg3;
    D_800C356D = 0;
    D_800C3571 = 0xFF;
    D_800C3570 = 0xFF;
    D_800C356A = (s16) arg4;
}

/* A tile (TILE, 0x10 bytes) and the draw-mode word (DR_MODE, 0xC bytes) after it, both linked into the display buffer's
 * ordering-table head (0x74) with addPrim. */
void func_80103B9C(s8 arg0) {
    u32 *prim_ptr = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
    TILE *tile;
    DR_MODE *dm;
    StgDB *db;

    tile = PS1_P(TILE, *prim_ptr);
    setlen(tile, 3);
    tile->code = 0x60;
    tile->w = 0x140;
    tile->y0 = 0;
    tile->x0 = 0;
    tile->h = 0xF0;
    tile->r0 = arg0;
    tile->g0 = arg0;
    tile->b0 = arg0;
    tile->code |= 2;
    dm = PS1_P(DR_MODE, *prim_ptr + 0x10);
    *prim_ptr = PS1_A(dm);
    SetDrawMode(dm, 0, 0, 0x4F, 0);
    *prim_ptr += 0xC;
    db = PS1_P(StgDB, D_80098934[0]);
    addPrim(&db->ot, tile);
    addPrim(&db->ot, dm);
}
