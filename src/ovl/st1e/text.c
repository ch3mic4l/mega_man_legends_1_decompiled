#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "stgreq_ids.h"
#include "objhdr.h"
#include "actoranim.h"

#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "scene.h"
#include "stgmove.h"
#include "ovl/stgrect.h"

extern u32 D_801098F0;
extern s16 D_801098F4;

extern u32 D_801098E8;
extern s16 D_801098EC;

extern u32 D_80109908;
extern s16 D_8010990C;
void func_8002D320(u32, u32, s32);
s32 func_8002D404(u32, s32, s32, u32);
extern u32 D_80109900;
extern s16 D_80109904;

void func_80101AF0();
void func_80101C0C(StgRec *);

void func_800322A8(u8 *, s32, s32);
void func_8002F9C4(u8 *, u8 *);
void func_8002C8CC(u8 *, s32, s32, s32);

void func_80031824(u8 *arg0);

extern s8 D_800B5320;
extern u32 D_80103DC8[], D_80103F3C[], D_80103F58[], D_8010403C[], D_801040C8[], D_801040E4[];

void func_801000AC(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(D_80103DC8);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(D_80103F3C);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(D_80103F58);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(D_8010403C);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(D_801040C8);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(D_801040E4);
    D_800B5320 = 0;
}

void func_8010028C(void);
extern u32 D_80104190[], D_80104238[], D_8010426C[], D_801043B8[];
extern u8 D_80104288[], D_801043A0[];
extern s8 D_800B55FE[];
extern s8 D_800C356D;
void func_80022FD4(u32 *tab);
void func_8002EA50(u8 *, s32);
void func_800371A0(u8 *, u8 *);
void func_8005DC10(s32);

/* Draw set-up of the title entry D_800C1B61 selects. The entry's rectangle (the stage rectangle table, include/ovl/stgrect.h) goes to scratchpad 0x40..0x47
 * (x, y, x + w, y + h as bytes, w and h as halfwords) and its word to 0x48, the clear area STAGE_CLEAR_FIRST to 0x4C, a word of the entry's table to 0x50. D_800B55FE is cleared first.
 * Then the spawn list (func_8002EA50) and the block and record the entry's tables name (func_800371A0) are started and func_8005DC10(0) runs and the controller's next step func_8010028C follows. */
void Stg_entry_setup(void) {
    s32 off;
    s32 x, y, w, h;
    s32 entry;
    u32 *extra;
    u8 *rect;
    off = D_800C1B61[0] * 8;
    rect = (u8 *)MEMMAP_PTR(STAGE_RECT_TABLE) + off; /* the entry's x byte is addressed through a pointer made before the call (the form that matches) */
    func_80022FD4(PS1_P(u32, D_80104190[D_800C1B61[0]]));
    w = STAGE_RECT_W(off);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x44)) = w;
    h = STAGE_RECT_H(off);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x46)) = h;
    x = *rect;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x40)) = x;
    y = STAGE_RECT_Y(off);
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x42)) = w + x;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x41)) = y;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x43)) = h + y;
    off = STAGE_RECT_WORD(off); /* from here the offset local holds the entry's word (the form that matches) */
    D_800B55FE[0] = 0;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)) = STAGE_CLEAR_FIRST;
    extra = &D_8010426C[D_800C1B61[0]];
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)) = off;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50)) = *extra;
    func_8002EA50(PS1_P(u8, D_80104238[D_800C1B61[0]]), D_800C356D);
    entry = D_800C1B61[0];
    func_800371A0((u8 *)&D_801043A0[D_801043B8[entry] * 8], &D_80104288[entry * 40]);
    func_8005DC10(0);
    func_8010028C();
}

extern u32 D_800989FC;
void func_8010028C(void) {
    D_800989FC = 0;
}

extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 D_8010440C[];
extern u8 D_800989F8[];
void func_8010029C(void) {
    PS1_FN(StgFn, PS1_P(u32, D_8010440C[*(s8 *)&D_800C1B62])[*(s8 *)&D_800C1B61])((StgRec *)D_800989F8);
}


void func_801002F0(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DDE4(0x4C);
        arg0->f04 += 1;
    }
}

extern s16 D_800C3560;
extern s16 D_800C3562;
extern s16 D_800C3564;
extern s16 D_800C356A;
extern s8 D_800C356C;
extern u8 D_800C3570;
extern u8 D_800C3571;

void func_8010033C(s32 arg0) {
    D_800C356C = -1;
    D_800C356E[0] = 0x1E;
    D_800C356F[0] = (s8) arg0;
    D_800C3560 = 0;
    D_800C3562 = 0;
    D_800C3564 = 0;
    D_800C356A = 0;
    D_800C356D = 0;
    D_800C3571 = 0xFF;
    D_800C3570 = 0xFF;
}

void func_801003A0(StgRec *arg0) {
    StgRec *a;
    StgRec *b; /* one pointer for both flag bytes: separate locals change the registers (9 lines differ) */
    s32 m = ~2; /* the mask kept in an int local: the literal ~2 on a byte gives andi 0xfd (9 lines differ) */

    if (arg0->f10 == 0) {
        func_8010033C(3);
        a = PS1_P(StgRec, arg0->f24);
        a->f24 = 0x06500000;
        a->f1C = 0;
        a->f20 = 0;
        a->f09 = 4;
        a->state = 0;
        a->f00 |= 2;
        b = PS1_P(StgRec, arg0->f28);
        b->f00 &= m;
        b = PS1_P(StgRec, arg0->f2C);
        b->f00 &= m;
    }
}

void func_8010043C(StgRec *arg0) {
    StgRec *child; /* one local for the first two children, a separate one for the third: the form that matches the register choice */
    StgRec *last;

    if (arg0->f10 == 0) {
        func_8010033C(1);
        child = PS1_P(StgRec, arg0->f28);
        child->f09 = 0;
        child->state = 0;
        child->f00 |= 2;
        child = PS1_P(StgRec, arg0->f2C);
        child->f09 = 0;
        child->state = 0;
        child->f00 |= 2;
        last = PS1_P(StgRec, arg0->f30);
        last->f09 = 2;
        last->state = 0;
        last->f00 |= 2;
    }
    if (arg0->f10 == 0xBA) {
        /* arg0->f2C is read again (not cached in a local): caching it changes 13 lines and shrinks the function from 188 to 184 bytes */
        child = PS1_P(StgRec, arg0->f2C);
        child->state++;
    }
}

void func_801004F8(StgRec *arg0) {
    StgRec *temp_v1;
    StgRec *temp_v1_2;

    if (arg0->f10 == 0) {
        temp_v1 = PS1_P(StgRec, arg0->f2C);
        temp_v1->f09 = 1;
        temp_v1->state = 0;
        temp_v1_2 = PS1_P(StgRec, arg0->f30);
        temp_v1_2->f09 = 2;
        temp_v1_2->state = 0;
    }
}

void func_80100530(StgRec *arg0) {
    StgRec *temp_v1;
    StgRec *temp_v1_2;

    if (arg0->f10 == 0) {
        temp_v1 = PS1_P(StgRec, arg0->f2C);
        temp_v1->f09 = 2;
        temp_v1->state = 0;
        temp_v1_2 = PS1_P(StgRec, arg0->f30);
        temp_v1_2->f09 = 0;
        temp_v1_2->state = 0;
    }
}

void func_80100568(StgRec *arg0) {
    StgRec *temp_v1;
    StgRec *temp_v1_2;

    if (arg0->f10 == 0) {
        temp_v1 = PS1_P(StgRec, arg0->f2C);
        temp_v1->f00 &= 0xFD;
        temp_v1_2 = PS1_P(StgRec, arg0->f28);
        temp_v1_2->state += 1;
    }
}

void func_801005B0(StgRec *arg0) {
    StgRec *temp;

    if (arg0->f10 == 0) {
        temp = PS1_P(StgRec, arg0->f2C);
        temp->f09 = 0;
        temp->state = 0;
        temp->f00 = (u8)(temp->f00 | 2);
        temp = PS1_P(StgRec, arg0->f30);
        temp->f09 = 2;
        temp->state = 0;
    }
    if (arg0->f10 == 0x8C) {
        temp = PS1_P(StgRec, arg0->f2C);
        temp->state = (u8)(temp->state + 1);
    }
}

void func_8010061C(StgRec *arg0) {
    StgRec *temp_v1;
    StgRec *temp_v1_2;

    if (arg0->f10 == 0) {
        temp_v1 = PS1_P(StgRec, arg0->f28);
        temp_v1->state += 1;
        temp_v1_2 = PS1_P(StgRec, arg0->f2C);
        temp_v1_2->f00 &= 0xFD;
    }
}

void func_80100664(StgRec *arg0) {
    StgRec *temp_a1;
    StgRec *temp_v1;

    if (arg0->f10 == 0) {
        temp_a1 = PS1_P(StgRec, arg0->f2C);
        temp_a1->f09 = 1;
        temp_a1->state = 0;
        temp_a1->f00 = (u8)(temp_a1->f00 | 2);
        temp_a1 = PS1_P(StgRec, arg0->f28);
        temp_a1->f09 = 1;
        temp_a1->state = 0;
        temp_v1 = PS1_P(StgRec, arg0->f30);
        temp_v1->f09 = 2;
        temp_v1->state = 0;
    }
    if (arg0->f10 == 0xBE) {
        temp_a1 = PS1_P(StgRec, arg0->f28);
        temp_a1->state = (u8)(temp_a1->state + 1);
    }
}

void func_801006E0(StgRec *arg0) {
    StgRec *temp_v1;

    if (arg0->f10 == 0) {
        temp_v1 = PS1_P(StgRec, arg0->f28);
        temp_v1->f09 = 2;
        temp_v1->f1C = 0xFF8D0000; /* PS1-layout: the word at 0x1C, not named in StgRec */
        temp_v1->f24 = 0xFEE50000;
        temp_v1->state = 0;
        temp_v1->f56 = 0xCE4;
    }
}

void func_80100720(StgRec *arg0) {
    StgRec *temp_v1;
    StgRec *temp_v1_2;
    StgRec *temp_v1_3;

    if (arg0->f10 == 0) {
        temp_v1 = PS1_P(StgRec, arg0->f2C);
        temp_v1->f09 = 1;
        temp_v1->state = 0;
        temp_v1_2 = PS1_P(StgRec, arg0->f30);
        temp_v1_2->f09 = 2;
        temp_v1_2->state = 0;
    }
    if (arg0->f10 == 0x23) {
        temp_v1_3 = PS1_P(StgRec, arg0->f28);
        temp_v1_3->state += 1;
    }
}

void func_80100780(StgRec *arg0) {
    StgRec *temp_v1;
    StgRec *temp_v1_2;

    if (arg0->f10 == 0) {
        temp_v1 = PS1_P(StgRec, arg0->f2C);
        temp_v1->f09 = 3;
        temp_v1->state = 0;
        temp_v1_2 = PS1_P(StgRec, arg0->f30);
        temp_v1_2->f09 = 1;
        temp_v1_2->state = 0;
    }
}

void func_8002EE90(s32, s32);
u8 *func_80031734(void);

void func_801007B8(StgRec *arg0) {
    StgRec *temp_a1;
    u8 *o;
    u8 *p;
    s32 i;
    s32 mask = ~2; /* matching form: keeps -3 in one register for the three ANDs (plain &= ~2 compiles to andi 0xFD) */

    if (arg0->f10 == 0) {
        func_8010033C(2);
        temp_a1 = PS1_P(StgRec, arg0->f24);
        temp_a1->f09 = 1;
        temp_a1->f1C = 0xEC780000;
        temp_a1->state = 0;
        temp_a1->f20 = 0xF98E0000;
        temp_a1->f24 = 0;
        temp_a1->f56 = 0;
        temp_a1->f00 |= 2;
        temp_a1 = PS1_P(StgRec, arg0->f30); /* matching form: reuses the first record pointer's register (a1) for this AND */
        temp_a1->f00 &= mask;
        p = PS1_P(u8, arg0->f28);
        *p &= mask;
        p = PS1_P(u8, arg0->f2C);
        *p &= mask;
        for (i = 0; i < 0xB; i++) {
            o = func_80031734();
            if (o != NULL) {
                /* PS1-layout: the pool slot's bytes at 0, 2, 3 and 6 */
                o[0] = 1;
                o[3] = i;
                o[2] = 0x2A;
                o[6] |= 0x20;
            }
        }
    }
    if (arg0->f10 == 0xBD) {
        temp_a1 = PS1_P(StgRec, arg0->f24);
        temp_a1->f09 = 0;
        temp_a1->state = 0;
        func_8002EE90(0x100, 0x80);
    }
}

void func_801008F0(StgRec *arg0) {
    if (arg0->f10 == 0) {
        *PS1_P(u8, arg0->f34) |= 2;
        *PS1_P(u8, *(u32 *)&arg0->f38) |= 2;
        *PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x3C)) |= 2;
        *PS1_P(u8, arg0->f40) |= 2;
        *PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x48)) |= 2;
        *PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x4C)) |= 2;
    }
}

void func_80100998(StgRec *arg0) {
    StgRec *p;

    if (arg0->f10 == 0) {
        p = PS1_P(StgRec, *(u32 *)((u8 *)arg0 + 0x50) /* PS1-layout */);
        p->f00 |= 2;
        p = PS1_P(StgRec, *(u32 *)((u8 *)arg0 + 0x44) /* PS1-layout */);
        p->f56 = 0x800;
        p->f1C = 0xF4480000;
        p->f00 |= 2;
    }
    if (arg0->f10 == 0xD2) {
        p = PS1_P(StgRec, *(u32 *)((u8 *)arg0 + 0x50) /* PS1-layout */);
        p->f09 = 1;
        p->state = 0;
        p = PS1_P(StgRec, *(u32 *)((u8 *)arg0 + 0x44) /* PS1-layout */);
        p->f09 = 1;
        p->state = 0;
    }
}

void func_80100A14(StgRec *arg0) {
    StgRec *temp_v1;
    StgRec *temp_v1_2;

    if (arg0->f10 == 0) {
        temp_v1 = PS1_P(StgRec, *(u32 *)&arg0->f44);
        temp_v1->f56 = 0x4B0;
        temp_v1->f1C = 0xF1DC0000; /* PS1-layout: the word at 0x1C, not named in StgRec */
        temp_v1_2 = PS1_P(StgRec, arg0->f24);
        temp_v1_2->f09 = 2;
        temp_v1_2->f1C = 0xFC180000; /* PS1-layout: the word at 0x1C, not named in StgRec */
        temp_v1_2->f20 = 0xE8900000;
        temp_v1_2->f24 = 0xD5080000;
        temp_v1_2->state = 0;
        temp_v1_2->f56 = 0xF0A;
    }
    if (arg0->f10 == 0x59) {
        temp_v1 = PS1_P(StgRec, arg0->f24);
        temp_v1->f09 = 0;
        temp_v1->state = 0;
    }
}

void func_80100A90(StgRec *arg0) {
    StgRec *p;
    StgRec *q; /* a second pointer for the last object: with `p` reused the original's v1/a0 allocation is not reproduced (6 lines differ) */
    s32 mask; /* the clear mask as an int variable: `& ~2` on the byte folds to `andi 0xFD`, the original loads -3 into a register once and reuses it */

    if (arg0->f10 == 0) {
        func_8010033C(1);
        mask = ~2;
        {
            u8 *c = PS1_P(u8, arg0->f34);
            *c = *c & mask;
        }
        {
            u8 *c = PS1_P(u8, *(u32 *)&arg0->f38);
            *c = *c & mask;
        }
        {
            u8 *c = PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x3C) /* PS1-layout */);
            *c = *c & mask;
        }
        {
            u8 *c = PS1_P(u8, arg0->f40);
            *c = *c & mask;
        }
        {
            u8 *c = PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x48) /* PS1-layout */);
            *c = *c & mask;
        }
        {
            u8 *c = PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x4C) /* PS1-layout */);
            *c = *c & mask;
        }
        {
            u8 *c = PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x44) /* PS1-layout */);
            *c = *c & mask;
        }
        {
            u8 *c = PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x50) /* PS1-layout */);
            *c = *c & mask;
        }
        {
            u8 *c = PS1_P(u8, arg0->f24);
            *c = *c & mask;
        }
        p = PS1_P(StgRec, arg0->f28); /* read again here, not cached from the first block: caching arg0->f28 changes 31 lines and shrinks the function from 412 to 404 bytes */
        p->f09 = 3;
        p->state = 0;
        p->f1C = 0xFFA10000;
        p->f00 |= 2;
        p->f20 = 0xFFA40000;
        p = PS1_P(StgRec, arg0->f2C);
        p->f09 = 1;
        p->state = 0;
        p->f00 |= 2;
        q = PS1_P(StgRec, arg0->f30);
        q->f09 = 2;
        q->state = 0;
        q->f00 |= 2;
    }
    if (arg0->f10 == 0x78) {
        p = PS1_P(StgRec, arg0->f28);
        p->state = 3;
    }
}

void func_80100C2C(StgRec *arg0) {
    StgRec *temp_v1;
    StgRec *temp_v1_2;

    if (arg0->f10 == 0) {
        temp_v1 = PS1_P(StgRec, arg0->f2C);
        temp_v1->f09 = 4;
        temp_v1->state = 0;
        temp_v1_2 = PS1_P(StgRec, arg0->f30);
        temp_v1_2->f09 = 2;
        temp_v1_2->state = 0;
    }
}

void func_80100C64(StgRec *arg0) {
    StgRec *temp_v1;

    if (arg0->f10 == 0) {
        temp_v1 = PS1_P(StgRec, arg0->f28);
        temp_v1->f09 = 4;
        temp_v1->f1C = 0xFFB90000; /* PS1-layout: the word at 0x1C, not named in StgRec */
        temp_v1->state = 0;
        temp_v1->f20 = 0xFF9F0000;
    }
}

void func_80100C9C(StgRec *arg0) {
    StgRec *temp;

    if (arg0->f10 == 0) {
        temp = PS1_P(StgRec, arg0->f2C);
        temp->f09 = 5;
        temp->state = 0;
        temp->f0D = 1;
        temp = PS1_P(StgRec, arg0->f30);
        temp->f09 = 3;
        temp->state = 0;
        temp->f0D = 1;
    }
    if (arg0->f10 == 0x3C) {
        temp = PS1_P(StgRec, arg0->f2C);
        temp->f0D = 0;
        temp = PS1_P(StgRec, arg0->f30);
        temp->f0D = 0;
    }
    if (arg0->f10 == 0x55) {
        temp = PS1_P(StgRec, arg0->f2C);
        temp->f0D = 1;
        temp = PS1_P(StgRec, arg0->f30);
        temp->f0D = 1;
    }
    if (arg0->f10 == 0x67) {
        temp = PS1_P(StgRec, arg0->f30);
        temp->f0D = 0;
    }
    if (arg0->f10 == 0x69) {
        temp = PS1_P(StgRec, arg0->f2C);
        temp->f0D = 0;
    }
    if (arg0->f10 == 0x71) {
        temp = PS1_P(StgRec, arg0->f30);
        temp->f0E = 0;
        temp->f09 = 4;
    }
}

void func_80100D84(StgRec *arg0) {
    StgRec *child;
    StgPos pos; /* the original keeps these three stack stores (an unused local) */

    if (arg0->f10 == 0) {
        func_8010033C(5);
        child = PS1_P(StgRec, arg0->f2C);
        /* signed byte view: the mask -3 is then a register (li/and) as in the original, a u8 gives andi 0xfd */
        *(s8 *)&child->f00 &= ~2;
        child = PS1_P(StgRec, arg0->f28);
        *(s8 *)&child->f00 &= ~2;
        child = PS1_P(StgRec, arg0->f30);
        *(s8 *)&child->f00 &= ~2;
        child = PS1_P(StgRec, arg0->f24);
        child->f09 = 3;
        child->f15C = 0x20;
        *((u16 *)&child->f158 + 1) = 0x20;
        *(u16 *)&child->f158 = 0x20;
        child->f1C = 0xFED40000;
        child->f20 = 0xFE700000;
        child->state = 0;
        child->f24 = 0;
        child->f56 = 0xDAC;
        child->f00 |= 2;
        pos.z = 0;
        pos.x = 0;
        pos.y = -0xC8;
    }
}

void func_8010033C(s32);

void func_80100E60(StgRec *arg0) {
    StgRec *temp_v1;

    if (arg0->f10 == 0) {
        func_8010033C(3);
        temp_v1 = PS1_P(StgRec, arg0->f24);
        temp_v1->f09 = 2;
        temp_v1->f15C = 0x200;
        ((u16 *)&temp_v1->f158)[1] = 0x200; /* PS1-layout: the half-word at 0x15A, the top half of f158 */
        ((u16 *)&temp_v1->f158)[0] = 0x200; /* PS1-layout: the half-word at 0x158, the bottom half of f158 */
        temp_v1->f20 = 0xFEA20000;
        temp_v1->state = 0;
        temp_v1->f1C = 0;
        temp_v1->f24 = 0x0FA00000;
        temp_v1->f56 = 0;
    }
}

void Cd_enqueue_4_id(u32);
void Cd_enqueue_6(s32);
s32 Cd_is_busy(void);
void func_80017C30(u32);
void func_8001D854(u8);
s32 func_8001D878(void);
u8 *func_80031618(void);
extern u8 D_80098788;
extern u8 D_80098840;
extern s16 D_80098A72;
extern u16 D_800AD146;
extern u8 D_800BBA90[];

void func_80100ED4(StgRec *arg0) {
    StgFx *fx;

    switch (arg0->f05) {
    case 0:
        func_80017C30(0xB);
        arg0->f05++;
        break;
    case 1:
        if (D_80098A72 == 0) {
            *PS1_P(u8, arg0->f24) &= 0xFD;
            D_800BBA90[0] &= 0xFC;
            Cd_enqueue_6(0xCB);
            arg0->f05++;
        }
        break;
    case 2:
        if (Cd_is_busy() == 0) {
            Cd_enqueue_4_id(0x20010000);
            D_800AD146 = 0x64;
            arg0->f05++;
        }
        break;
    case 3:
        if (func_8001D878() != 0) {
            fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                fx->kind = 1;
                fx->f2 = 0x22;
                fx->f3 = 0;
                fx->f06 |= 0x20;
            }
            func_80017C30(2);
            arg0->f05++;
        }
        break;
    case 5:
        D_80098840 = 1;
        func_8001D854(0x40);
        arg0->f05++;
        break;
    case 6:
        if (D_80098788 == 0) {
            D_80098840 = 4;
            D_800AD146 = 0x7F;
            func_80017C30(0xB);
            arg0->f05++;
        }
        break;
    case 7:
        if (D_80098A72 == 0) {
            arg0->f04++;
        }
        break;
    default:
        break;
    }
}

void func_8001E6C0(s32, s32, s32);
u8 *func_8001EAE8(u8 *);
void func_8001F20C(u8 *, u8 *);
u8 *func_800316BC(void);
extern u8 D_8010444C[];
extern u8 D_8010487C[];
extern u8 D_8010496C[];

void func_80101078(void) {
    u8 *var_s0;
    s32 var_s1;
    u8 *temp_v0;

    func_8001E6C0(0, 0, 0);
    var_s1 = 0;
    func_8001F20C(D_8010496C, D_8010444C);
    var_s0 = D_8010487C;
    do {
        func_8001EAE8(var_s0);
        var_s1 += 1;
        var_s0 += 0x14;
    } while (var_s1 < 0xC);
    temp_v0 = func_800316BC();
    if (temp_v0 != NULL) {
        temp_v0[0] = 1;
        temp_v0[2] = 6;
        temp_v0[0xF] = 0;
        temp_v0[6] |= 0x20;
    }
}

void func_80101118(StgHdlRec *arg0) {
    if (arg0->f08 != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, arg0->fA4)[1])(arg0);
    }
}

INCLUDE_ASM("asm/us/ovl/st1e/nonmatchings/text", func_80101158);

void func_80101350(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 0) {
        func_8002F9C4((u8 *)h, 0);
        ((StgRec *)h)->f158 = 0x02000200;
        *(u32 *)&((StgRec *)h)->f15C = 0x42100200; /* PS1-layout */
        func_800322A8((u8 *)h, 1, 0);
        ((StgRec *)h)->f08++;
    }
    func_80030150((s32 *)&((StgMove *)h)->fix, (s16 *)&((StgMove *)h)->pos);
    func_80032488((void *)h);
    if (((StgRec *)h)->f00 & 2) {
        func_8002C8CC((u8 *)h, 0x32, 0x2AB, 0);
    }
}

void func_801013FC(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 0) {
        func_8002F9C4((u8 *)h, 0);
        ((StgRec *)h)->f158 = 0x02000200;
        *(u32 *)&((StgRec *)h)->f15C = 0x42100200; /* PS1-layout */
        func_800322A8((u8 *)h, 1, 0);
        ((StgRec *)h)->f08++;
    }
    func_80030150((s32 *)&((StgMove *)h)->fix, (s16 *)&((StgMove *)h)->pos);
    func_80032488((void *)h);
    if (((StgRec *)h)->f00 & 2) {
        func_8002C8CC((u8 *)h, 0x32, 0x2AB, 0);
    }
}

void func_801014A8(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 0) {
        func_8002F9C4((u8 *)h, 0);
        ((StgRec *)h)->f158 = 0x02000200;
        *(u32 *)&((StgRec *)h)->f15C = 0x42100200; /* PS1-layout */
        func_800322A8((u8 *)h, 1, 0);
        ((StgRec *)h)->f08++;
    }
    func_80030150((s32 *)&((StgMove *)h)->fix, (s16 *)&((StgMove *)h)->pos);
    func_80032488((void *)h);
    if (((StgRec *)h)->f00 & 2) {
        func_8002C8CC((u8 *)h, 0x32, 0x2AB, 0);
    }
}

void func_80101554(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 0) {
        func_8002F9C4((u8 *)h, 0);
        ((StgRec *)h)->f158 = 0x02000200;
        *(u32 *)&((StgRec *)h)->f15C = 0x42100200; /* PS1-layout */
        func_800322A8((u8 *)h, 1, 0);
        ((StgRec *)h)->f08++;
    }
    func_80030150((s32 *)&((StgMove *)h)->fix, (s16 *)&((StgMove *)h)->pos);
    func_80032488((void *)h);
    if (((StgRec *)h)->f00 & 2) {
        func_8002C8CC((u8 *)h, 0x32, 0x2AB, 0);
    }
}

void func_80101600(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;


    if (arg0->f08 == 0) {
        func_8002F9C4((u8 *)arg0, (u8 *)0);
        arg0->f158 = 0x02000200;
        *(u32 *)((u8 *)arg0 + 0x15C) = 0x42100200; /* PS1-layout: a word over f15C and f15E; matching: one word store for the brightness (separate halfword stores change nine listing lines and add 4 bytes) */
        arg0->f08 += 1;
    }
    if (arg0->f09 == 0) { /* matching: the state test, call and increment are repeated in each arm (hoisting the test and using one call with arg0->f09 != 0 changes 27 listing lines and shrinks the function from 236 to 208 bytes) */
        if (arg0->state == 0) {
            func_800322A8((u8 *)arg0, 0, 0);
            arg0->state += 1;
        }
    } else {
        if (arg0->state == 0) {
            func_800322A8((u8 *)arg0, 1, 0);
            arg0->state += 1;
        }
    }
    func_80030150((s32 *)((u8 *)arg0 + 0x1C) /* PS1-layout: the fixed-point position, three words */, (s16 *)&arg0->pos);
    func_80032488(arg0);
    if (arg0->f00 & 2) {
        func_8002C8CC((u8 *)arg0, 0x32, 0x2AB, 0);
    }
}

void func_801016EC(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 0) {
        func_8002F9C4((u8 *)h, 0);
        ((StgRec *)h)->f158 = 0x02000200;
        *(u32 *)&((StgRec *)h)->f15C = 0x42100200; /* PS1-layout */
        func_800322A8((u8 *)h, 1, 0);
        ((StgRec *)h)->f08++;
    }
    func_80030150((s32 *)&((StgMove *)h)->fix, (s16 *)&((StgMove *)h)->pos);
    func_80032488((void *)h);
    if (((StgRec *)h)->f00 & 2) {
        func_8002C8CC((u8 *)h, 0x32, 0x2AB, 0);
    }
}

void func_80101798(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 0) {
        func_8002F9C4((u8 *)h, 0);
        ((StgRec *)h)->f158 = 0x02000200;
        *(u32 *)&((StgRec *)h)->f15C = 0x42100200; /* PS1-layout */
        func_800322A8((u8 *)h, 1, 0);
        ((StgRec *)h)->f08++;
    }
    func_80030150((s32 *)&((StgMove *)h)->fix, (s16 *)&((StgMove *)h)->pos);
    func_80032488((void *)h);
    if (((StgRec *)h)->f00 & 2) {
        func_8002C8CC((u8 *)h, 0x32, 0x2AB, 0);
    }
}

void func_80101844(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;


    if (arg0->f08 == 0) {
        func_8002F9C4((u8 *)arg0, (u8 *)0);
        arg0->f158 = 0x02000200;
        *(u32 *)((u8 *)arg0 + 0x15C) = 0x42100200; /* PS1-layout: a word over f15C and f15E */
        arg0->f08 += 1;
    }
    if (arg0->f09 == 0) {
        if (arg0->state == 0) {
            func_800322A8((u8 *)arg0, 0, 0);
            arg0->state += 1;
        }
    } else {
        if (arg0->state == 0) {
            func_800322A8((u8 *)arg0, 1, 0);
            arg0->state += 1;
        }
    }
    func_80030150((s32 *)((u8 *)arg0 + 0x1C) /* PS1-layout: the fixed-point position, three words */, (s16 *)&arg0->pos);
    func_80032488(arg0);
    if (arg0->f00 & 2) {
        func_8002C8CC((u8 *)arg0, 0x32, 0x2AB, 0);
    }
}

u8 *func_80031518(void);

StgRec *func_80101930(u32 *arg0, s16 arg1, s16 arg2, s8 arg3) {
    StgRec *r = (StgRec *)func_80031518();

    if (r != NULL) {
        r->f02 = 0x38;
        r->f03 = arg3;
        r->f00 |= 1;
        r->fCC = arg0[0];
        r->fD4 = arg0[1]; /* fixed store order: stored before fDC/fDE/fE0 to match; in record order the halfword stores move above the lw of arg0[1] (6 lines differ) */
        r->fDC = 0;
        r->fDE = arg1;
        r->fE0 = arg2;
    }
    return r;
}

void func_801019C0(ObjHdr *h) {
    VECTOR scale;
    s32 c;

    if (((StgRec *)h)->f08 == 0) {
        ((StgRec *)h)->f00 |= 6;
        func_8002F9C4((u8 *)h, (u8 *)h + 3); /* PS1-layout */
        ((StgRec *)h)->fB4 = 0x808080;
        ((StgRec *)h)->f09++;
    }
    ((StgRec *)h)->fDC += ((StgRec *)h)->fE0;
    ((StgRec *)h)->f1C = ((u32)((StgRec *)h)->fCC << 16) + (((StgRec *)h)->fDC * rsin(((StgRec *)h)->fDE) * 16);
    c = rcos(((StgRec *)h)->fDE);
    ((StgRec *)h)->f90 = 0;
    ((StgRec *)h)->f98 = 0;
    ((StgRec *)h)->fA0 = 0;
    *(u32 *)((u8 *)h + 0xA4) = 0; /* PS1-layout: a word over fA4..fA7 */
    ((StgRec *)h)->fA8 = 0;
    ((StgRec *)h)->f20 = (u32)((StgRec *)h)->fD0 << 16;
    ((StgRec *)h)->pos.y = *(u16 *)((u8 *)h + 0x22); /* PS1-layout: upper half of f20 */
    ((StgRec *)h)->fAE = ((StgRec *)h)->pos.y;
    ((StgRec *)h)->f24 = ((u32)((StgRec *)h)->fD4 << 16) + (((StgRec *)h)->fDC * c * 16);
    ((StgRec *)h)->f8C = 0x1000;
    ((StgRec *)h)->f94 = 0x1000;
    ((StgRec *)h)->f9C = 0x1000;
    ((StgRec *)h)->pos.x = *(u16 *)((u8 *)h + 0x1E); /* PS1-layout: upper half of f1C */
    *(u16 *)((u8 *)h + 0xAC) = ((StgRec *)h)->pos.x; /* PS1-layout */
    ((StgRec *)h)->pos.z = *(u16 *)((u8 *)h + 0x26); /* PS1-layout: upper half of f24 */
    ((StgRec *)h)->fB0 = ((StgRec *)h)->pos.z;
    /* matching: stored z, y, x */
    scale.vz = 0x1000;
    scale.vy = 0x1000;
    scale.vx = 0x1000;
    ScaleMatrix((MATRIX *)((u8 *)h + 0x8C), &scale); /* PS1-layout */
}

void func_80101AF0(StgRec *arg0) {
    func_8002F9C4((u8 *)arg0, 0);
    arg0->f158 = 0x02000200;
    *(u32 *)&arg0->f15C = 0x42100200; /* PS1-layout: a word over f15C and f15E, one store */
    func_800322A8((u8 *)arg0, 0, 0);
    arg0->f08 += 1;
}

void func_80101B54(StgRec *arg0) {}


void func_80101B5C(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    func_8002FEA4(arg0, 0x80, 0, 0);
}

void func_8002FEA4(u8 *rec, s32 a, s32 b, s32 c);
void func_80101B84(StgRec *arg0) {
    func_8002FEA4((u8 *)arg0, 0x100, 0, 0);
}

void func_80101BAC(StgRec *arg0) {
    arg0->f20 += 0xFFFD38E4;
    arg0->f56 += 0xA;
    func_8002FEA4((u8 *)arg0, 0x80, 0, 0);
}

void func_80101BF4(StgRec *arg0) {
    arg0->f24 += 0xFFF36886;
}

extern u32 D_80104A24[];

void func_80101C0C(StgRec *arg0) {
    PS1_FN(StgFn, D_80104A24[arg0->f09])(arg0);
    if (arg0->f0D == 0) {
        func_80030150((s32 *)((u8 *)arg0 + 0x1C), (s16 *)&arg0->pos); /* PS1-layout: three words from 0x1C */
        func_80032488((void *)arg0);
    }
}

/* An object-loop handler (D_80103DC8[10][0], slot 0x58): main calls it through ObjCall; the slot is viewed as a StgRec. */
void func_80101C74(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 0) {
        func_80101AF0((StgRec *)h);
    }
    func_80101C0C((StgRec *)h);
}

void func_80101E3C(StgRec *arg0);

void func_80101CB8(StgRec *arg0) {
    arg0->f158 = 0x02000200;
    *(u32 *)&arg0->f15C = 0x42100200; /* PS1-layout: a word over f15C and f15E, one store */
    arg0->f08 += 1;
    func_80101E3C(arg0);
}

void func_80101CF8(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 2, 0x3B);
        arg0->state++;
    }
}

void func_80101D44(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 1, 0);
        arg0->state++;
    }
}

void func_80101D90(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 2, 0);
        arg0->state++;
    }
}

void func_80101DDC(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 3, 0);
        arg0->state++;
    }
}

void func_80101E28(StgRec *arg0) {
    arg0->f58 = (u16) (arg0->f58 + 0x11C);
}

extern u32 D_80104A38[];

void func_80101E3C(StgRec *arg0) {
    if ((s8) arg0->f0E != (s8) arg0->f0F) {
        func_8002F9C4(&arg0->f00, &arg0->f0E);
    }
    arg0->f0F = arg0->f0E;
    PS1_FN(StgFn, D_80104A38[arg0->f09])(arg0);
}

void func_80101EA4(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    func_80031824(arg0);
}

void func_800334C4(StgRec *);
extern u32 D_80104A4C[];

void func_80101EC4(ObjHdr *h) {
    PS1_FN(StgFn, D_80104A4C[((StgRec *)h)->f08])((StgRec *)h);
    if (((StgRec *)h)->f0D == 0) {
        func_80030150((s32 *)((u8 *)h + 0x1C), (s16 *)((u8 *)h + 0x14)); /* PS1-layout: three words from 0x1C, three halfwords at 0x14 */
        if (((StgRec *)h)->f09 == 4) {
            func_80032538((StgRec *)h);
            func_800334C4((StgRec *)h);
            return;
        }
        func_80032488((void *)(StgRec *)h);
    }
}

void func_80101F54(StgRec *arg0) {
    D_801098EC = 0;
    func_8002D320(arg0->f88, 0x110010, func_8002D404(*PS1_P(u8, D_801098E8), 0x2A, 0x33, 6));
}

void func_80101FB0(StgRec *arg0) {
    D_801098F4 = 0;
    func_8002D320(arg0->f88, 0x130012, func_8002D404(*PS1_P(u8, D_801098F0), 0x2A, 0x33, 6));
}

void func_8010200C(StgRec *arg0) {
    s16 dur;
    s16 cnt;

    dur = PS1_P(s16, D_801098E8)[1]; /* PS1-layout: duration halfword of the 4-byte entry */
    if (dur != 0) {
        if (dur < 0) {
            u32 *pos = &D_801098E8; /* read-modify-write through the global's address, as the original does (plain `D_801098E8 += ...` is cached) */

            *pos += dur * 4;
            func_80101F54(arg0); /* the call is written in each arm: cc1 cross-jumps the tails */
        } else {
            s16 *ctr = &D_801098EC; /* through the counter's address, as the original */

            cnt = *ctr + 1;
            *ctr = cnt;
            if (cnt == PS1_P(s16, D_801098E8)[1]) { /* PS1-layout: duration halfword */
                D_801098E8 += 4;
                func_80101F54(arg0);
            }
        }
    }
    dur = PS1_P(s16, D_801098F0)[1]; /* PS1-layout: duration halfword of the 4-byte entry */
    if (dur != 0) {
        if (dur < 0) {
            u32 *pos = &D_801098F0; /* read-modify-write through the global's address, as the original does (plain `D_801098F0 += ...` is cached) */

            *pos += dur * 4;
            func_80101FB0(arg0); /* the call is written in each arm: cc1 cross-jumps the tails */
        } else {
            s16 *ctr = &D_801098F4; /* through the counter's address, as the original */

            cnt = *ctr + 1;
            *ctr = cnt;
            if (cnt == PS1_P(s16, D_801098F0)[1]) { /* PS1-layout: duration halfword */
                D_801098F0 += 4;
                func_80101FB0(arg0);
            }
        }
    }
}

extern u8 D_800C4C48[]; /* main's scene record */
extern s32 D_800C4C64;
extern u32 D_80104C54[];
extern u32 D_80104CA8[];
extern u32 D_801098F8; /* stored address: cursor in a list of 6-byte triggers {u16 a, b, c}, ended by a first byte of 0xFF */
extern u32 D_801098FC;

void func_80102134(StgRec *arg0) {
    u8 *sc = D_800C4C48; /* the scene base is formed at entry in the original (kept in a saved register); reading it at the use site changes the code */
    if (*PS1_P(u8, D_801098F8) != 0xFF && PS1_P(u16, D_801098F8)[0] == *(u16 *)&D_800C4C50 /* PS1-layout: the pair D_800C4C50/D_800C4C51 read as one halfword */ && PS1_P(u16, D_801098F8)[1] == D_800C4C64) {
        D_801098E8 = D_80104C54[PS1_P(u16, D_801098F8)[2]];
        func_80101F54(arg0);
        D_801098F8 += 6;
    }
    if (*PS1_P(u8, D_801098FC) != 0xFF && PS1_P(u16, D_801098FC)[0] == *(u16 *)(sc + 8) /* PS1-layout */ && PS1_P(u16, D_801098FC)[1] == *(s32 *)(sc + 0x1C) /* PS1-layout */) {
        D_801098F0 = D_80104CA8[PS1_P(u16, D_801098FC)[2]];
        func_80101FB0(arg0);
        D_801098FC += 6;
    }
    func_8010200C(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1e/nonmatchings/text", func_8010227C);

void func_801022F0(StgRec *arg0) {
    switch (arg0->state) {
    case 0:
        func_800322A8((u8 *)arg0, 0x10, 0);
        arg0->f0D = 1;
        arg0->state += 1;
        break;
    case 1:
    case 3:
        break;
    case 2:
        arg0->f0D = 0;
        if (*PS1_P(u8, arg0->f98) == 9) {
            arg0->f0D = 1;
            arg0->state += 1;
        }
        break;
    case 4:
        arg0->f0D = 0;
        break;
    }
}

void func_8010238C(StgRec *arg0) {
    switch (arg0->state) {
    case 0:
        func_800322A8((u8 *)arg0, 0x11, 0);
        arg0->f0D = 0;
        arg0->state++;
        break;
    case 1:
        /* f98 is re-read in each case: caching it in a local changes 15 lines and shrinks the function from 220 to 212 bytes */
        if (*PS1_P(u8, arg0->f98) == 9) {
            arg0->f0D = 1;
            arg0->state++;
        }
        break;
    case 3:
        arg0->f0D = 0;
        if (*PS1_P(u8, arg0->f98) == 0x14) {
            arg0->state++;
        }
        break;
    case 4:
        arg0->f1C += 0x28000;
        if (*PS1_P(u8, arg0->f98) == 0x3D) {
            arg0->state++;
        }
        break;
    case 2:
    case 5:
        break;
    }
}

void func_80102468(StgRec *arg0) {
    switch (arg0->state) {
    case 0:
        func_800322A8((u8 *)arg0, 0x12, 0);
        arg0->f0D = 0;
        arg0->state++;
        break;
    case 1:
        arg0->f1C += 0x1B102;
        arg0->f24 += 0xFFFF6266;
        if (*PS1_P(u8, arg0->f98) == 0x13) {
            arg0->state++;
        }
        break;
    case 2:
        arg0->f1C += 0x12CB3;
        arg0->f24 -= 0x6D72;
        if (*PS1_P(u8, arg0->f98) == 0x1D) {
            arg0->state++;
        }
        break;
    case 3:
        if (*PS1_P(u8, arg0->f98) == 0x31) {
            arg0->f0D = 1;
            arg0->state++;
        }
        break;
    case 5:
        arg0->f0D = 0;
        break;
    default:
        break;
    }
}

void func_8010258C(StgRec *arg0) {
    switch (arg0->state) {
    case 2:
    case 4:
        break;
    case 0:
        func_800322A8((u8 *)arg0, 0x13, 0);
        arg0->f0D = 0;
        arg0->state++;
        break;
    case 1:
        if (*PS1_P(u8, arg0->f98) == 0x18) {
            func_800322A8((u8 *)arg0, 0x14, 0);
            arg0->state++;
        }
        break;
    case 3:
        if (*PS1_P(u8, arg0->f98) == 0xB) {
            func_800322A8((u8 *)arg0, 0x15, 0);
            arg0->state++;
        }
        break;
    }
}

void func_8010264C(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x16, 0);
        arg0->state++;
    }
}

void func_80102134(StgRec *);
extern u32 D_80104E1C[];

void func_80102698(StgRec *arg0) {
    PS1_FN(StgFn, D_80104E1C[arg0->f09])(arg0);
    if (arg0->f0D == 0) {
        func_80030150((s32 *)((u8 *)arg0 + 0x1C), (s16 *)&arg0->pos); /* PS1-layout: three words from 0x1C */
        func_80032488((void *)arg0);
    }
    func_80102134(arg0);
}

void func_8010227C(StgRec *);
void func_8002C8CC(u8 *arg0, s32 arg1, s32 arg2, s32 arg3);
void func_8002C8CC(u8 *, s32, s32, s32);
void func_80102708(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 0) {
        func_8010227C((StgRec *)h);
    }
    func_80102698((StgRec *)h);
    func_8002C8CC((u8 *)((StgRec *)h), 0x32, 0x2AB, 0);
}

void func_80102760(StgRec *arg0) {
    D_80109904 = 0;
    func_8002D320(arg0->f88, 0x110010, func_8002D404(*PS1_P(u8, D_80109900), 0x33, 0x37, 5));
}

void func_801027BC(StgRec *arg0) {
    D_8010990C = 0;
    func_8002D320(arg0->f88, 0x130012, func_8002D404(*PS1_P(u8, D_80109908), 0x33, 0x37, 5));
}

void func_80102818(StgRec *arg0) {
    s16 dur;
    s16 cnt;

    dur = PS1_P(s16, D_80109900)[1]; /* PS1-layout: duration halfword of the 4-byte entry */
    if (dur != 0) {
        if (dur < 0) {
            u32 *pos = &D_80109900; /* read-modify-write through the global's address, as the original does (plain `D_80109900 += ...` is cached) */

            *pos += dur * 4;
            func_80102760(arg0); /* the call is written in each arm: cc1 cross-jumps the tails */
        } else {
            s16 *ctr = &D_80109904; /* through the counter's address, as the original */

            cnt = *ctr + 1;
            *ctr = cnt;
            if (cnt == PS1_P(s16, D_80109900)[1]) { /* PS1-layout: duration halfword */
                D_80109900 += 4;
                func_80102760(arg0);
            }
        }
    }
    dur = PS1_P(s16, D_80109908)[1]; /* PS1-layout: duration halfword of the 4-byte entry */
    if (dur != 0) {
        if (dur < 0) {
            u32 *pos = &D_80109908; /* read-modify-write through the global's address, as the original does (plain `D_80109908 += ...` is cached) */

            *pos += dur * 4;
            func_801027BC(arg0); /* the call is written in each arm: cc1 cross-jumps the tails */
        } else {
            s16 *ctr = &D_8010990C; /* through the counter's address, as the original */

            cnt = *ctr + 1;
            *ctr = cnt;
            if (cnt == PS1_P(s16, D_80109908)[1]) { /* PS1-layout: duration halfword */
                D_80109908 += 4;
                func_801027BC(arg0);
            }
        }
    }
}

extern u32 D_80105098[];
extern u32 D_801050EC[];
extern u32 D_80109910; /* stored address: cursor in a list of 6-byte triggers {u16 a, b, c}, ended by a first byte of 0xFF */
extern u32 D_80109914;

void func_80102940(void *arg0) {
    u8 *sc = D_800C4C48; /* the scene base is formed at entry in the original (kept in a saved register); reading it at the use site changes the code */
    if (*PS1_P(u8, D_80109910) != 0xFF && PS1_P(u16, D_80109910)[0] == *(u16 *)&D_800C4C50 /* PS1-layout: the pair D_800C4C50/D_800C4C51 read as one halfword */ && PS1_P(u16, D_80109910)[1] == D_800C4C64) {
        D_80109900 = D_80105098[PS1_P(u16, D_80109910)[2]];
        func_80102760(arg0);
        D_80109910 += 6;
    }
    if (*PS1_P(u8, D_80109914) != 0xFF && PS1_P(u16, D_80109914)[0] == *(u16 *)(sc + 8) /* PS1-layout */ && PS1_P(u16, D_80109914)[1] == *(s32 *)(sc + 0x1C) /* PS1-layout */) {
        D_80109908 = D_801050EC[PS1_P(u16, D_80109914)[2]];
        func_801027BC(arg0);
        D_80109914 += 6;
    }
    func_80102818(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1e/nonmatchings/text", func_80102A88);
