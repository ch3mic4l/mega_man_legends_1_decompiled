#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"

#include "psyq/libc.h"
#include "memmap.h"
#include "playerpos.h"
#include "plwork.h"
#include "objhdr.h"
#include "scene.h"
#include "psyq/libgpu.h"
#include "actorhelpers.h"
#include "stgreq_ids.h"
#include "ovl/stgrect.h"

void func_80105560(StgRec *);

extern u8 D_801087A0[];

void func_8001DF10(void *);
extern u8 D_80108798[];

s16 func_80104420(StgRec *, s32);

void Moji_work_stop_all(void);
s32 func_80053A08(s32, s32);
extern s8 D_800C1B10;

void func_800318D8(u8 *arg0);

void func_80031824(u8 *arg0);

void func_80031988(u8 *arg0);

extern u8 D_80107E38[];
extern u8 D_80107FC4[];
extern u8 D_80107FE0[];
extern u8 D_80108034[];
extern u8 D_8010804C[];
extern u8 D_80108050[];
void func_801001D4(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(D_80107E38);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(D_80107FC4);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(D_80107FE0);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(D_80108034);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(D_8010804C);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(D_80108050);
}

void func_801003B8(void);
void func_8001DA8C(u32 arg0);
extern u32 D_801080D4[], D_80108160[], D_801081D4[], D_80108330[];
extern u8 D_801081E8[], D_801082B0[];
extern s8 D_800B55FE[];
extern s8 D_800C356D[];

/* Draw set-up of the title entry D_800C1B61 selects. The entry's rectangle (the stage rectangle table, include/ovl/stgrect.h) goes to scratchpad 0x40..0x47
 * (x, y, x + w, y + h as bytes, w and h as halfwords) and its word to 0x48, the clear area STAGE_CLEAR_FIRST to 0x4C, a word of the entry's table to 0x50. Entry 0 also sets scene flag 0x31F (func_8001DA8C) and D_800B55FE is cleared.
 * Then the spawn list (func_8002EA50) and the block and record the entry's tables name (func_800371A0) are started and func_8005DC10(0) runs and the controller's next step func_801003B8 follows. */
void Stg_entry_setup(void) {
    s32 off;
    s32 x, y, w, h;
    s32 entry, entry2;
    func_80022FD4(PS1_P(u32, D_801080D4[D_800C1B61[0]]));
    entry = D_800C1B61[0];
    off = entry * 8;
    w = STAGE_RECT_W(off);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x44)) = w;
    h = STAGE_RECT_H(off);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x46)) = h;
    x = STAGE_RECT_X(off);
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x40)) = x;
    y = STAGE_RECT_Y(off);
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x42)) = w + x;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x41)) = y;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x43)) = h + y;
    off = STAGE_RECT_WORD(off); /* from here the offset local holds the entry's word (the form that matches) */
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)) = STAGE_CLEAR_FIRST;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)) = off;
    if (entry == 0) {
        func_8001DA8C(0x31F);
    }
    D_800B55FE[0] = 0;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50)) = D_801081D4[D_800C1B61[0]];
    func_8002EA50(PS1_P(u8, D_80108160[D_800C1B61[0]]), D_800C356D[0]);
    entry2 = D_800C1B61[0];
    func_800371A0((u8 *)&D_801082B0[D_80108330[entry2] * 8], &D_801081E8[entry2 * 40]);
    func_8005DC10(0);
    func_801003B8();
}

extern u32 D_800989FC;
void func_801003B8(void) {
    D_800989FC = 0;
}

/* The handlers of D_80108410 return 0 (the dispatcher drops it), so that table is called through a value-returning type. */
typedef s32 StgArgFnR(StgRec *);
extern s8 D_800C1B62[];
extern u8 D_800989F8[]; /* the controller block (extent unknown) */
extern u32 D_801083D0[];
extern u32 D_80108410[];

/* The title controller's per-frame dispatch for the entry D_800C1B61 selects: while scene flag 0x1FF is clear, calls the entry's handler from the table D_80108410 with the controller
 * block D_800989F8; while it is set, calls the handler the entry picks in the table row D_801083D0[D_800C1B62]. (The same function exists in st0f.) */
void func_801003C8(void) {
    if (Sce_flag_test(0x1FF) == 0) {
        PS1_FN(StgArgFnR, D_80108410[D_800C1B61[0]])((StgRec *)D_800989F8);
    }
    if (Sce_flag_test(0x1FF) != 0) {
        PS1_FN(StgFn, PS1_P(u32, D_801083D0[D_800C1B62[0]])[D_800C1B61[0]])((StgRec *)D_800989F8);
    }
}

void func_80100468(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_80108798);
        arg0->f04++;
    }
}

void func_801004BC(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DF10(D_801087A0);
        arg0->f04++;
    }
}

s32 Sce_flag_test(u32 arg0);
void func_8001DDE4(s32 arg0);
void func_8001E20C(s32);

void func_80100510(StgRec *arg0) {
    s32 state = arg0->f04;

    if (state != 1) {
        if (state >= 2) {
            return;
        }
        if (state != 0) {
            return;
        }
        func_8001DF10(D_801087A0);
        arg0->f04++;
        return;
    }
    if (Sce_flag_test(0x21) != 0 && Sce_flag_test(0x6A) == 0) {
        func_8001E20C(0);
        func_8001DDE4(0x33);
        arg0->f04++;
        func_8001DA8C(0x6A);
    }
}

extern u8 D_801087A8[];
extern s16 D_801087C0[];
extern s32 D_801087E0[];

void func_801005BC(StgRec *arg0) {
    s32 i;

    if (arg0->f04 == 0) {
        for (i = 0; i < 4; i++) {
            func_8003AC9C(Map_cell_tile(&D_801087C0[i * 4]), D_801087E0[i]);
        }
        func_8001DF10(D_801087A8);
        arg0->f04++;
    }
}

extern u8 D_801087B0[];
void func_80100664(StgRec *arg0) {
    s32 i;

    if (arg0->f04 == 0) {
        for (i = 0; i < 4; i++) {
            func_8003AC9C(Map_cell_tile(&D_801087C0[i * 4]), D_801087E0[i]);
        }
        func_8001DF10(D_801087B0);
        arg0->f04++;
    }
}

extern u8 D_801087B8[];
void func_8010070C(StgRec *arg0) {
    s32 i;

    if (arg0->f04 == 0) {
        for (i = 0; i < 4; i++) {
            func_8003AC9C(Map_cell_tile(&D_801087C0[i * 4]), D_801087E0[i]);
        }
        func_8001DF10(D_801087B8);
        arg0->f04++;
    }
}

void func_8001EB98(u8 *);
extern u8 D_801087F0[];

s32 func_801007B4(StgRec *unused) { /* called through D_80108410 with the controller block D_800989F8; unused */
    if (((Sce_flag_test(0x21) == 0) || (Sce_flag_test(0x6A) != 0) || (D_800C1B62[0] != 7)) && (Sce_flag_test(0x238) == 0)) {
        func_8001EB98(D_801087F0);
    }
    func_8001DA8C(0x1FF);
    return 0;
}

extern s16 D_800C3560[];
extern s16 D_800C3562[];
extern s16 D_800C3564[];
extern s16 D_800C356A[];
extern s8 D_800C356C[];

void func_80100828(s8 arg0) {
    D_800C356C[0] = -1;
    D_800C356E = 0xC;
    D_800C356F = arg0;
    D_800C3564[0] = 0;
    D_800C3562[0] = 0;
    D_800C3560[0] = 0;
    D_800C356A[0] = 0;
    D_800C356D[0] = 0;
}

void func_80100878(StgHdlRec *arg0) {}

void func_80100880(StgHdlRec *arg0) {
    StgFx *temp_v0;

    if (((StgRec *)arg0)->f10 == 0) {
        func_80100828(1);
    }
    if (((StgRec *)arg0)->f10 == 0xB) {
        temp_v0 = (StgFx *)func_80031618();
        if (temp_v0 != NULL) {
            temp_v0->kind = 1;
            temp_v0->f2 = 5;
            temp_v0->f0C = 5;
            temp_v0->f0E = 2;
            temp_v0->f1E = -0x14D;
            temp_v0->f0D = 0;
            temp_v0->f1C = 0;
            temp_v0->f20 = -0x370;
        }
    }
}

void func_80100910(StgHdlRec *arg0) {
    StgRec *c;

    if (((StgRec *)arg0)->f10 == 0) {
        func_80100828(2);
        c = PS1_P(StgRec, *(u32 *)((u8 *)arg0 + 0x2C)); /* PS1-layout */
        c->f00 |= 6;
        c = PS1_P(StgRec, *(u32 *)((u8 *)arg0 + 0x30)); /* PS1-layout */
        c->f00 |= 6;
        c = PS1_P(StgRec, *(u32 *)((u8 *)arg0 + 0x34)); /* PS1-layout */
        c->f00 |= 6;
        c = PS1_P(StgRec, *(u32 *)((u8 *)arg0 + 0x38)); /* PS1-layout */
        c->f00 |= 6;
        c = PS1_P(StgRec, *(u32 *)((u8 *)arg0 + 0x44)); /* PS1-layout */
        c->f00 |= 6;
        c = PS1_P(StgRec, *(u32 *)((u8 *)arg0 + 0x40)); /* PS1-layout */
        c->f00 |= 6;
        c = PS1_P(StgRec, *(u32 *)((u8 *)arg0 + 0x3C)); /* PS1-layout */
        c->f00 |= 6;
    }
    if (((StgRec *)arg0)->f10 == 0x1E) {
        c = PS1_P(StgRec, *(u32 *)((u8 *)arg0 + 0x2C)); /* PS1-layout */
        c->f09 = 1;
        c->state = 0;
        c = PS1_P(StgRec, *(u32 *)((u8 *)arg0 + 0x30)); /* PS1-layout */
        c->f09 = 1;
        c->state = 0;
        c = PS1_P(StgRec, *(u32 *)((u8 *)arg0 + 0x34)); /* PS1-layout */
        c->f09 = 1;
        c->state = 0;
        c = PS1_P(StgRec, *(u32 *)((u8 *)arg0 + 0x38)); /* PS1-layout */
        c->f09 = 1;
        c->state = 0;
        c = PS1_P(StgRec, *(u32 *)((u8 *)arg0 + 0x44)); /* PS1-layout */
        c->f09 = 1;
        c->state = 0;
        c = PS1_P(StgRec, *(u32 *)((u8 *)arg0 + 0x40)); /* PS1-layout */
        c->f09 = 1;
        c->state = 0;
        c = PS1_P(StgRec, *(u32 *)((u8 *)arg0 + 0x3C)); /* PS1-layout */
        c->f09 = 1;
        c->state = 0;
    }
}

void func_80100A74(StgHdlRec *arg0) {}

void func_80100A7C(StgHdlRec *arg0) {}

void func_80100A84(StgHdlRec *h) {
    StgRec *child;

    if (((StgRec *)h)->f10 == 0) {
        func_80100828(3);
        child = PS1_P(StgRec, ((StgRec *)h)->f2C);
        child->f00 = 0;
        child = PS1_P(StgRec, ((StgRec *)h)->f30);
        child->f00 = 0;
        child = PS1_P(StgRec, ((StgRec *)h)->f34);
        child->f00 = 0;
        child = PS1_P(StgRec, *(u32 *)((u8 *)h + 0x38)); /* PS1-layout */
        child->f00 = 0;
        child = PS1_P(StgRec, *(u32 *)((u8 *)h + 0x44)); /* PS1-layout */
        child->f00 = 0;
        child = PS1_P(StgRec, *(u32 *)((u8 *)h + 0x40)); /* PS1-layout */
        child->f00 = 0;
        child = PS1_P(StgRec, *(u32 *)((u8 *)h + 0x3C)); /* PS1-layout */
        child->f00 = 0;
        if (((StgRec *)h)->f10 == 0) {
            child = PS1_P(StgRec, ((StgRec *)h)->f24);
            child->f09 = 1;
            child->state = 0xA;
            child->f00 |= 6;
            child = PS1_P(StgRec, ((StgRec *)h)->f28);
            child->f09 = 1;
            child->state = 0xA;
            child->f00 |= 6;
        }
    }
}

s32 func_80048D08(s32, s16 *);
extern s16 D_80108AC0[];
extern s32 D_80108AE0[];

void func_80100B60(StgRec *arg0) {
    u32 i;

    if (arg0->f10 == 0) {
        *PS1_P(u8, arg0->f24) = 0;
        *PS1_P(u8, arg0->f28) = 0;
        for (i = 0; i < 4; i++) {
            func_8003AC9C(func_80048D08(0, D_80108AC0 + i * 4), D_80108AE0[i]);
        }
        func_80100828(0);
    }
}

void func_80100BF8(StgHdlRec *arg0) {
    StgRec *r = (StgRec *)arg0;
    u8 *temp_v1;

    if (r->f10 == 0) {
        func_80100828(4);
        temp_v1 = PS1_P(u8, *(u32 *)&r->f48);
        *temp_v1 |= 6;
        temp_v1 = PS1_P(u8, *(u32 *)&r->f4C);
        *temp_v1 |= 6;
        temp_v1 = PS1_P(u8, *(u32 *)&r->f50);
        *temp_v1 |= 6;
    }
}

void func_80100C7C(StgHdlRec *arg0) {
    u8 *p;

    if (*(u32 *)((u8 *)arg0 + 0x10) == 0xA) { /* PS1-layout */
        p = PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x48)); /* PS1-layout */
        p[9] = 1;
        p[10] = 0x14;
        p = PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x4C)); /* PS1-layout */
        p[9] = 1;
        p[10] = 0x15;
        p = PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x50)); /* PS1-layout */
        p[9] = 1;
        p[10] = 0x16;
    }
}

void func_8001E6C0(s32, s32, s32);
u8 *func_8001EAE8(u8 *arg0);
extern u32 D_800BC7F0;
extern u8 D_80108804[];
extern u8 D_801088F4[];
extern u8 D_80108AF0[];

void func_80100CC4(StgHdlRec *arg0) {
    u8 *var_s1;
    s32 var_s2;

    func_8001E6C0(0, 0, 0);
    var_s2 = 0;
    var_s1 = D_80108804;
    D_800BC7F0 = PS1_A(D_801088F4);
    arg0->fA4 = PS1_A(D_80108AF0);
    do {
        func_8001EAE8(var_s1);
        var_s2 += 1;
        var_s1 += 0x14;
    } while (var_s2 < 0xC);
}

void func_80100D48(StgHdlRec *arg0) {
    if (arg0->f08 != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, arg0->fA4)[1])(arg0);
    }
}

void Cd_enqueue_2(s32, s32, s32);
void Cd_enqueue_4_id(u32);
void func_80017C30(u32);
void func_8001B314(void);
void func_8001B33C(void);
s32 func_8001D878(void);
s32 func_8001DE84(void);
void func_8001EC0C(void);
void func_8001F070(void);
void func_80030150(s32 *, s16 *);
s32 func_80042238(u8 *);
void func_80042314(u8 *);
extern s16 D_80098A72;
extern s8 D_800C3570[];
extern u8 D_800C3571[];

void func_80100D88(StgHdlRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    switch (((StgRec *)arg0)->f04) {
    case 0:
        if (func_80042238(D_800B51B0) != 0) {
            pl->kind = 3;
            pl->f09 = 1;
            pl->fBD |= 0x10;
            func_8001E6C0(0, 0, 0);
            ((StgRec *)arg0)->f04++;
            pl->f00 ^= 2;
        }
        break;

    case 1:
        func_8001B33C();
        func_8001B314();
        Cd_enqueue_4_id(0x20010015);
        ((StgRec *)arg0)->f04++;
        break;

    case 2:
        if (func_8001D878() != 0) {
            *(s32 *)((u8 *)arg0 + 0xC) = 5; /* PS1-layout */
            ((StgRec *)arg0)->f04++;
        }
        break;

    case 3:
        *(s32 *)((u8 *)arg0 + 0xC) -= 1; /* PS1-layout */
        if (*(s32 *)((u8 *)arg0 + 0xC) == 0) { /* PS1-layout */
            ((StgRec *)arg0)->f04++;
        }
        break;

    case 4:
        func_80017C30(3);
        ((StgRec *)arg0)->f04++;
        /* fallthrough */
    case 5:
        func_80100CC4(arg0);
        ((StgRec *)arg0)->f04++;
        /* fallthrough */
    case 6:
        if (D_80098A72 == 0 && (*PS1_P(u8, arg0->fA4) == 0xFF || func_8001DE84() != 0)) {
            func_80017C30(0xA);
            ((StgRec *)arg0)->f04 = 0xA;
        }
        /* fallthrough */
    case 10:
        func_80100D48(arg0);
        func_8001EC0C();
        func_8001F070();
        if (((StgRec *)arg0)->f04 == 0xA && D_80098A72 == 0) {
            D_800C356C[0] = 2; /* stored first: the original loads the constant 2 before 0x13 (fixed store order) */
            D_800C356E = 0x13;
            D_800C3560[0] = 0x100;
            D_800C3562[0] = -0x61;
            D_800C3564[0] = 0x80;
            D_800C356A[0] = 0x800;
            D_800C3571[0] = 0xFF;
            D_800C356F = 2;
            D_800C356D[0] = 0;
            D_800C3570[0] = 2;
            ((StgRec *)arg0)->f00 = 0;
            pl->savedFix.x = 0xFE0000;
            pl->savedFix.y = 0xFF9F0000;
            pl->savedFix.z = 0xBF0000;
            pl->f00 |= 3;
            func_80030150((s32 *)&pl->savedFix, (s16 *)&pl->savedPos); /* PS1-layout: complete saved vectors */
            pl->savedRot.x = 0;
            pl->savedRot.y = 0x804;
            pl->savedRot.z = 0;
            Cd_enqueue_2(0, 1, 0);
            func_80042314(D_800B51B0);
        }
        break;
    }
}

extern u32 D_80108B38[];
extern u32 D_80108B40[];

typedef void Fn8(u8 *);

void func_80101034(ObjHdr *arg0) {
    u32 fn;

    if (*(s8 *)((u8 *)arg0 + 0xD) == 0) { /* PS1-layout */
        fn = D_80108B40[*(u8 *)((u8 *)arg0 + 0x3)]; /* PS1-layout */
    } else {
        fn = D_80108B38[*(u8 *)((u8 *)arg0 + 0x8)]; /* PS1-layout */
    }
    PS1_FN(Fn8, fn)((u8 *)arg0);
}

void func_801010A0(u8 *arg0) {
    StgFx *a = (StgFx *)arg0;
    StgFx *n;

    if (!(a->f0B & 0xF)) {
        n = (StgFx *)func_80031618();
        n->kind = 3;
        n->f2 = a->f0C;
        n->f3 = a->f3;
        n->f0C = a->f0C;
        n->f0D = 1;
        n->f0E = a->f0E;
        n->f1C = a->f1C;
        n->f1E = a->f1E;
        n->f20 = a->f20;
        if ((s8)n->f0E == 7) {
            n->f14 = 0x3D48000E;
        } else {
            n->f14 = 0x3D48002E;
        }
        n->f18 = 0x2E000000;
        n->f22 = 0xA0;
        n->f23 = 0x60;
        n->f24 = 0x10;
        if (n->f3 == 0) {
            n->f0B = 0x4E;
        } else {
            n->f0B = 0xF0;
        }
    }
    if (a->f0B >= 0x10) {
        func_80031988((u8 *)a);
    }
    a->f0B++;
}

extern s32 D_80108B48[];

void func_801011C4(u8 *arg0) {
    StgFx *fx = (StgFx *)arg0;
    u8 temp_v0;

    switch (fx->f3) {
    case 0:
        if (fx->f0B < 0x3FU) {
            if (fx->f0B < 0x21U) {
                fx->f18 -= D_80108B48[(s8)fx->f0E] * 4;
            }
        } else {
            fx->f18 += D_80108B48[(s8)fx->f0E] * 8;
        }
        break;
    case 1:
        if (fx->f0B >= 0xE1U) {
            fx->f18 += D_80108B48[(s8)fx->f0E] * 8;
        }
        break;
    }
    temp_v0 = fx->f0B - 1;
    fx->f0B = temp_v0;
    if (temp_v0 == 0) {
        fx->f08 = (u8)(fx->f08 + 1);
    }
}

/* Hands the record `rec` back to the 0x48-byte record pool at D_800A3B40: one call of func_80031988, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_80101298(u8 *rec) {
    func_80031988(rec);
}

extern u32 D_80108B68[];

/* Runs the state handler of a stage record: calls the function that the table D_80108B68 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_801012B8(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_80108B68[obj->f08])(obj);
}

/* The record func_801272EC sets up (PS1-layout, offsets in the comments): +0x18 is a MATRIX whose rotation part is five words, +0x44 the PS1 address of a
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
#define CUBE_W(o, n, v) (*PS1_P(u32, (o)->f44 + (n)) = (v))
void func_8002F9C4(u8 *, u8 *);
u8 *Model_table_entry(u32, u32);
void func_801012F4(StgRec *arg0) {
    St05Cube *o = (St05Cube *)arg0;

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

void func_801015AC(StgRec *arg0) {
    s32 a = Map_cell_tile((s16 *)&arg0->f38);
    s32 b = Map_cell_tile(D_800B51C4);

    if (a == b && Sce_flag_test(0x7B1) != 0) {
        arg0->f0B = 0x18;
        arg0->f08 = arg0->f08 + 1;
    }
}

extern u8 D_80108B84[];
extern u8 D_80108B85[];
extern u8 D_80108B86[];
extern u8 D_80108B87[];

void func_80101618(StgRec *arg0) {
    StgFx *fx = (StgFx *)arg0;
    s32 i;
    s32 a1;
    s32 a2;
    u8 *prim;
    /* unused frame slot shared with the sibling functions func_801017AC (in this unit): the same 48 B frame, registers saved at sp+40/44, unused local area sp+16..39 */
    s32 pad[4]; /* unused: the original frame is 0x10 bytes larger */

    if (fx->f0B != 0) {
        fx->f0B--;
        /* the matrix is initialised by word stores over pairs of halfwords (+0x18 .. +0x28); splitting the +0x18 word into its two matrix halfword stores changes 15 lines and the size */
        *(u32 *)((u8 *)arg0 + 0x1C) = 0; /* PS1-layout */
        *(u32 *)((u8 *)arg0 + 0x24) = 0; /* PS1-layout */
        *(u32 *)((u8 *)arg0 + 0x18) = 0x1000; /* PS1-layout */
        *(u32 *)((u8 *)arg0 + 0x20) = 0x1000; /* PS1-layout */
        *(u32 *)((u8 *)arg0 + 0x28) = 0x1000; /* PS1-layout */
        fx->f20 = (s32)((u32)fx->f0B << 0xC) / 24; /* the outer signed cast keeps the original signed division sequence; an all-unsigned division changes the code */
        RotMatrixY(((u32)(s32)*(s8 *)((u8 *)arg0 + 0xC) /* PS1-layout */) << 0xA, (MATRIX *)((u8 *)arg0 + 0x18)); /* PS1-layout: the signed byte shifted as an unsigned word */
        /* separate offset counters (a1 = 4 * i, a2 = 0xC * i) kept as the original computes them; offsets derived from i change 32 lines and the size */
        i = 0;
        a1 = 0;
        a2 = 0;
        do {
            prim = PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x44)) + a2; /* PS1-layout */
            prim[1] += D_80108B84[a1]; /* PS1-layout */
            i++;
            prim[3] += D_80108B85[a1]; /* PS1-layout */
            a2 += 0xC;
            prim[5] += D_80108B86[a1]; /* PS1-layout */
            prim[7] += D_80108B87[a1]; /* PS1-layout */
            a1 += 4;
        } while (i < 4);
        return;
    }
    ((u8 *)arg0)[8]++; /* PS1-layout */
}

void func_80101740(StgRec *arg0) {
    s32 temp_s0;

    temp_s0 = Map_cell_tile((s16 *)&arg0->f38); /* PS1-layout */
    if ((temp_s0 == Map_cell_tile(D_800B51C4)) && (Sce_flag_test(0x7B1U) == 0)) {
        arg0->f0B = 0;
        arg0->f08 =  (arg0->f08 + 1);
    }
}

void func_801017AC(StgRec *arg0) {
    StgFx *fx = (StgFx *)arg0;
    s32 i;
    s32 a1;
    s32 a2;
    u8 *prim;
    /* unused frame slot shared with the sibling functions func_80101618 (in this unit): the same 48 B frame, registers saved at sp+40/44, unused local area sp+16..39 */
    s32 pad[4]; /* unused: the original frame is 0x10 bytes larger */

    if (fx->f0B < 0x18U) {
        fx->f0B++;
        /* the matrix is initialised by word stores over pairs of halfwords (+0x18 .. +0x28); splitting the +0x18 word into its two matrix halfword stores changes 15 lines and the size */
        *(u32 *)((u8 *)arg0 + 0x1C) = 0; /* PS1-layout */
        *(u32 *)((u8 *)arg0 + 0x24) = 0; /* PS1-layout */
        *(u32 *)((u8 *)arg0 + 0x18) = 0x1000; /* PS1-layout */
        *(u32 *)((u8 *)arg0 + 0x20) = 0x1000; /* PS1-layout */
        *(u32 *)((u8 *)arg0 + 0x28) = 0x1000; /* PS1-layout */
        fx->f20 = (s32)((u32)fx->f0B << 0xC) / 24; /* the outer signed cast keeps the original signed division sequence; an all-unsigned division changes the code */
        RotMatrixY(((u32)(s32)*(s8 *)((u8 *)arg0 + 0xC) /* PS1-layout */) << 0xA, (MATRIX *)((u8 *)arg0 + 0x18)); /* PS1-layout: the signed byte shifted as an unsigned word */
        /* separate offset counters (a1 = 4 * i, a2 = 0xC * i) kept as the original computes them; an indexed for loop gets a pointer cursor */
        i = 0;
        a1 = 0;
        a2 = 0;
        do {
            prim = PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x44)) + a2; /* PS1-layout */
            prim[1] -= D_80108B84[a1]; /* PS1-layout */
            i++;
            prim[3] -= D_80108B85[a1]; /* PS1-layout */
            a2 += 0xC;
            prim[5] -= D_80108B86[a1]; /* PS1-layout */
            prim[7] -= D_80108B87[a1]; /* PS1-layout */
            a1 += 4;
        } while (i < 4);
        return;
    }
    ((u8 *)arg0)[8] = 1; /* PS1-layout */ /* through the byte pointer: via fx the store takes a0 instead of s0 */
}

void func_801018D0(StgRec *arg0) {}

void func_801018D8(StgRec *arg0) {}

void func_801018E0(StgRec *arg0) {}
