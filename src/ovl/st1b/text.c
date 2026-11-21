/* st1b (ST1B.BIN): STAGE_CARDON_FOREST_FLUTTER, the game's save label "Cardon Forest" (docs/stages.md). */
#include "common.h"
#include "movecheck.h"
#include "ovl/stgrec.h"
#include "stgreq_ids.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "scene.h"
#include "playerpos.h"
#include "plwork.h"
#include "actoranim.h"
#include "psyq/libgpu.h"
#include "actorhelpers.h"
#include "gamehelpers.h"
#include "ovl/st1b_decls.h"
#include "ovl/stgrect.h"

/* Empty. */
void func_8010021C(void) {

}

/* Empty. */
void func_80100224(void) {

}

/* If f08 != 0xFF: calls (the table at the address in fA4)[1](rec). */
void func_8010022C(StgHdlRec *obj) {
    if (obj->f08 != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, obj->fA4)[1])(obj);
    }
}

extern s16 D_80098A72;
extern s16 D_800C3560;
extern s16 D_800C3562;
extern s16 D_800C3564;
extern s16 D_800C356A;
extern s8 D_800C356C;
extern s8 D_800C356D;
extern u8 D_800C3570;
extern u8 D_800C3571;

/* Switch on f04. 0: func_80017C30(0xA), f04++. 1: if D_80098A72 == 0: func_8001DA8C(0x22D), f04++. 2: D_800C356C = 2; D_800C356E = 8; D_800C356F = 1; D_800C3560 = -0x100; D_800C3562 = -1; D_800C3564 = 0x80; D_800C356A and D_800C356D = 0; D_800C3571 = 0xFF; D_800C3570 = 2; f00 = 0. */
void func_8010026C(StgRec *obj) {
    switch (obj->f04) {
    case 0:
        func_80017C30(0xA);
        obj->f04 = obj->f04 + 1;
        return;
    case 1:
        if (D_80098A72 == 0) {
            func_8001DA8C(0x22D);
            obj->f04 = obj->f04 + 1;
        }
        return;
    case 2:
        D_800C356C = 2; /* stored first: the 2 is then loaded before the stage bytes, as the original has it */
        D_800C356E = 8;
        D_800C356F = 1;
        D_800C3560 = -0x100;
        D_800C3562 = -1;
        D_800C3564 = 0x80;
        D_800C356A = 0;
        D_800C356D = 0;
        D_800C3571 = 0xFF;
        D_800C3570 = 2;
        obj->f00 = 0;
        break;
    }
}

extern s32 D_800BC740, D_800BC744, D_800BC748, D_800BC770, D_800BC774, D_800BC778;

/* If func_80042238(D_800B51B0) != 0: pl = the player work: pl kind = 3, pl f09 = 1, savedRot.y = 0xB2C, savedRot.x and .z = 0, fBD |= 0x10. savedPos x, y, z = the unsigned halfwords of pos x, y, z; savedFix x, y, z = those values << 16. func_8001E6C0(0, 0, 0); D_800BC740 = 0xFFEE0000, D_800BC744 = 0xFF690000, D_800BC748 = 0xFFCC0000, D_800BC770 = 0x10000000, D_800BC774 and D_800BC778 = 0. Then f05, f06, f07 = 0 and f04++. */
void func_80100378(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 px, py, pz;

    if (func_80042238(D_800B51B0) != 0) {
        pl->kind = 3;
        pl->f09 = 1;
        pl->savedRot.y = 0xB2C;
        pl->fBD |= 0x10; /* store order kept for the match: the read-modify-write sits before the two zero stores */
        pl->savedRot.x = 0;
        pl->savedRot.z = 0;
        /* the (u16) casts keep the original lhu loads; plain signed loads change three lines */
        px = (u16)pl->pos.x;
        pl->savedPos.x = px;
        py = (u16)pl->pos.y; /* (u16): the original lhu; a plain signed load changes one line */
        pl->savedPos.y = py;
        pz = (u16)pl->pos.z; /* (u16): the original lhu; a plain signed load changes one line */
        pl->savedPos.z = pz;
        pl->savedFix.x = (u32)px << 0x10;
        pl->savedFix.y = (u32)py << 0x10;
        pl->savedFix.z = (u32)pz << 0x10;
        func_8001E6C0(0, 0, 0);
        D_800BC740 = 0xFFEE0000;
        D_800BC744 = 0xFF690000;
        D_800BC748 = 0xFFCC0000;
        D_800BC770 = 0x10000000;
        D_800BC774 = 0;
        D_800BC778 = 0;
        obj->f05 = 0;
        obj->f06 = 0;
        obj->f07 = 0;
        obj->f04 = obj->f04 + 1;
    }
}

void func_80039820(void);
extern s8 D_800A395C;
extern u8 D_800BC730[]; /* an object record (PS1-layout) */
extern u8 D_800C3558[];

/* The request record at D_800C3558 (PS1-layout, the same bytes as st0d's St0dReq). */
typedef struct {
    u8 pad00[0x8];
    s16 h08;     /* 0x08 */
    s16 h0A;     /* 0x0A */
    s16 h0C;     /* 0x0C */
    u8 pad0E[0x4];
    u16 ang;     /* 0x12, D_800C356A */
    s8 mode;     /* 0x14, D_800C356C */
    s8 b15;      /* 0x15, D_800C356D */
    u8 b16;      /* 0x16, D_800C356E */
    u8 b17;      /* 0x17, D_800C356F */
    u8 b18;      /* 0x18, D_800C3570 */
    u8 b19;      /* 0x19, D_800C3571 */
} St1bReq;
PS1_LAYOUT(St1bReq, 0x1A);

/* obj = D_800BC730, req = D_800C3558, pl = the player work (D_800B51B0). Switch on f05. 0: if D_80098A72 == 0: func_80053A08(0, 0xA), f05++. 1: if D_80098A58 mask 0x08000000 is clear: pl kind = 3, pl f09 = 1, pl f448 = 0x30, pl f168 and f169 = 0xC, pl fBD |= 0x10; f10 = 8; f05++. 2: the words at obj +0x40, +0x10, +0x14, +0x18 += 0xFF658000, 0xFFE74000, 0x52000, 0xFFF7A000; if --f10 == 0: the words at obj +0x10, +0x14, +0x18, +0x40 = 0xFF280000, 0xFF920000, 0xFF890000, 0x0B2C0000; func_80053A08(0, 0xB); f05++. 3: if that mask is clear: req mode = 1, b16 = 0x1B, b17 = 7, h08 = 0xC1, h0A = -1, h0C = -0x101, ang = 0, b15 = 0, b19 = 9, b18 = 1; f05++. 4: if req mode == 2: req mode++; D_800A395C = 1; func_80039820(); f05++. 5: if req mode == 0: func_80053A08(0, 0x2D); pl f448, f168 and f169 = 0; f05++. 6: if that mask is clear: f05++. 7: f05 = 0, f04++. */
void func_801004B4(StgRec *record) {
    u8 *obj = D_800BC730; /* PS1-layout */
    St1bReq *req = (St1bReq *)D_800C3558;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (record->f05) {
    case 0:
        if (D_80098A72 == 0) {
            func_80053A08(0, 0xA);
            record->f05++;
        }
        break;
    case 1:
        if (!(D_80098A58 & 0x08000000)) {
            pl->kind = 3;
            pl->f09 = 1;
            pl->f448 = 0x30;
            pl->f168 = 0xC;
            pl->f169 = 0xC;
            pl->fBD |= 0x10;
            record->f10 = 8;
            record->f05++;
        }
        break;
    case 2:
        *(u32 *)(obj + 0x40) += 0xFF658000; /* PS1-layout */
        *(u32 *)(obj + 0x10) += 0xFFE74000; /* PS1-layout */
        *(u32 *)(obj + 0x14) += 0x52000; /* PS1-layout */
        *(u32 *)(obj + 0x18) += 0xFFF7A000; /* PS1-layout */
        if (--record->f10 == 0) {
            *(u32 *)(obj + 0x10) = 0xFF280000; /* PS1-layout */
            *(u32 *)(obj + 0x14) = 0xFF920000; /* PS1-layout */
            *(u32 *)(obj + 0x18) = 0xFF890000; /* PS1-layout */
            *(u32 *)(obj + 0x40) = 0x0B2C0000; /* PS1-layout */
            func_80053A08(0, 0xB);
            record->f05++;
        }
        break;
    case 3:
        if (!(D_80098A58 & 0x08000000)) {
            req->mode = 1; /* stored first: the constant 1 then takes v1 ahead of the other constants (fixed store order) */
            req->b16 = 0x1B;
            req->b17 = 7;
            req->h08 = 0xC1;
            req->h0A = -1;
            req->h0C = -0x101;
            req->ang = 0;
            req->b15 = 0;
            req->b19 = 9;
            req->b18 = 1;
            record->f05++;
        }
        break;
    case 4:
        if (req->mode == 2) {
            req->mode++;
            D_800A395C = 1;
            func_80039820();
            record->f05++;
        }
        break;
    case 5:
        if (req->mode == 0) {
            func_80053A08(0, 0x2D);
            pl->f448 = 0;
            pl->f168 = 0;
            pl->f169 = 0;
            record->f05++;
        }
        break;
    case 6:
        if (!(D_80098A58 & 0x08000000)) {
            record->f05++;
        }
        break;
    case 7:
        record->f05 = 0;
        record->f04++;
        break;
    }
}

void Cd_enqueue_2(s32, s32, s32);
void func_80042314(u8 *);

/* func_80042314(D_800B51B0); Cd_enqueue_2(0, 1, 0); f00 = 0. */
void func_80100724(StgRec *obj) {
    func_80042314(D_800B51B0);
    Cd_enqueue_2(0, 1, 0);
    obj->f00 = 0;
}

extern u32 D_8010C574[];

/* Runs the handler of a stage record: calls the function that the table D_8010C574 holds at the record's byte f04 (offset 0x04), with the record as its argument. */
void func_8010076C(StgRec *obj) {
    PS1_FN(StgFn, D_8010C574[obj->f04])(obj);
}

/* Stores the addresses of D_8010C608, D_8010C79C, D_8010C7B8, D_8010C80C, D_8010C810 and D_8010C884 to the scratchpad words at +0x58, +0x5C, +0x60, +0x64, +0x68 and +0x6C; D_800B5320 = 0. */
void func_801007A8(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(D_8010C608);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(D_8010C79C);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(D_8010C7B8);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(D_8010C80C);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(D_8010C810);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(D_8010C884);
    D_800B5320 = 0;
}

extern u32 D_8010C8C4[];
extern u32 D_8010CB18[];
extern u32 D_8010CD7C[];
extern u8 D_8010CDA0[];
extern u8 D_8010CF08[];
extern u32 D_8010D108[];
extern s8 D_800B55FE[];
extern s8 D_800B55FF[];

/* The set-up of the entry D_800C1B61 selects (the controller calls it once per entry, then its next step): the list func_80022FD4 gets from the overlay's table, the entry's row of the
 * rectangle table (include/ovl/stgrect.h) to scratchpad 0x40..0x47 and its word to 0x48, STAGE_CLEAR_FIRST to 0x4C and a word of the entry's table to 0x50, then the spawn list
 * (func_8002EA50, with the place D_800C356D), the block and record (func_800371A0), func_8005DC10 and the controller's next step (func_80100A20). Entry-specific: outside scene
 * D_800C1B62 == 0xB entries 0 and 2 set the player's f44E to 1, entry 1 also sets D_800C1B89 = 0x1B, D_800C1B8A = 1, D_800C1B8B = 0 first (the case falls into the next ones), any other
 * entry clears f44E; in scene 0xB it clears D_800C1B88, D_800C1B8B, D_800B55FE and D_800B55FF instead. */
void Stg_entry_setup(void) {
    s32 rect_off;
    s32 x, y, w, h;
    s32 entry, rec;
    PL_WORK *pl;

    func_80022FD4(PS1_P(u32, D_8010C8C4[D_800C1B61[0]]));
    entry = D_800C1B61[0];
    rect_off = entry * 8;
    w = STAGE_RECT_W(rect_off);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x44)) = w;
    h = STAGE_RECT_H(rect_off);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x46)) = h;
    x = STAGE_RECT_X(rect_off);
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x40)) = x;
    y = STAGE_RECT_Y(rect_off);
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x42)) = w + x;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x41)) = y;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x43)) = h + y;
    rect_off = STAGE_RECT_WORD(rect_off);
    pl = (PL_WORK *)D_800B51B0;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)) = STAGE_CLEAR_FIRST;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)) = rect_off;
    if (D_800C1B62[0] != 0xB) {
        switch (D_800C1B61[0]) {
        case 1:
            D_800C1B89[0] = 0x1B;
            D_800C1B8A[0] = 1;
            D_800C1B8B[0] = 0;
        case 0:
        case 2:
            pl->f44E = 1;
            break;
        default:
            pl->f44E = 0;
            break;
        }
    } else {
        D_800C1B88 = 0;
        D_800C1B8B[0] = 0;
        D_800B55FE[0] = 0;
        D_800B55FF[0] = 0;
    }
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50)) = D_8010CD7C[D_800C1B61[0]];
    func_8002EA50(PS1_P(u8, D_8010CB18[D_800C1B61[0]]), D_800C356D);
    rec = D_800C1B61[0];
    func_800371A0(&D_8010CF08[D_8010D108[rec] * 8], &D_8010CDA0[rec * 40]);
    func_8005DC10(0);
    func_80100A20();
}

/* func_8001DEE4(); func_8001E4C4(D_8010DAA0, &D_8010DAA8[D_800C1B62[0]]); D_800989FC = 0. */
void func_80100A20(void) {
    func_8001DEE4();
    func_8001E4C4((u8 *)D_8010DAA0, (u8 *)&D_8010DAA8[D_800C1B62[0]]);
    D_800989FC = 0;
}

/* If Sce_flag_test(0x1FF) == 0: if D_800C1B62[0] != 0xB: calls D_8010D950[D_800C1B61[0]](D_800989F8); else func_8001DA8C(0x1FF). Then, if Sce_flag_test(0x1FF) != 0: calls (the table at the address in D_8010D204[D_800C1B62[0]])[D_800C1B61[0]](D_800989F8). */
void func_80100A6C(void) {
    if (Sce_flag_test(0x1FFU) == 0) {
        if (D_800C1B62[0] != 0xB) {
            PS1_FN(StgFnR, D_8010D950[D_800C1B61[0]])((StgRec *)D_800989F8);
        } else {
            func_8001DA8C(0x1FFU);
        }
    }
    if (Sce_flag_test(0x1FFU) != 0) {
        PS1_FN(StgFn, PS1_P(u32, D_8010D204[D_800C1B62[0]])[D_800C1B61[0]])((StgRec *)D_800989F8);
    }
}

/* If f04 == 0: func_8001DF10(D_8010D938), f04++. */
void func_80100B30(StgRec *obj) {
    if (obj->f04 == 0) {
        func_8001DF10(D_8010D938);
        obj->f04++;
    }
}

/* Switch on f04. 0: if Sce_flag_test(0x4D) == 0: func_8001DA8C(0x4D); func_8001DDE4(0x48); return (f04 unchanged). Else func_8001DF10(D_8010D940); if Sce_flag_test(0x70) == 0: func_8001DA8C(0x70), func_80017C30(2); then f04 = 1 either way. 1: if Sce_flag_test(0x4E) != 0 and D_80098A58 mask 0x08000000 is clear: func_8001DA8C(0x4E); func_8001DDE4(0x49); f04 = 0xFF. */
void func_80100B84(StgRec *obj) {

    switch (obj->f04) {
    case 0:
        if (Sce_flag_test(0x4DU) == 0) {
            func_8001DA8C(0x4DU);
            func_8001DDE4(0x48);
            return;
        }
        func_8001DF10(D_8010D940);
        if (Sce_flag_test(0x70U) == 0) {
            func_8001DA8C(0x70U);
            func_80017C30(2);
        }
        obj->f04 = 1;
        return;
    case 1:
        if ((Sce_flag_test(0x4EU) != 0) && !(D_80098A58 & 0x08000000)) {
            func_8001DA8C(0x4EU);
            func_8001DDE4(0x49);
            obj->f04 = 0xFF;
        }
        break;
    }
}

/* If f04 == 0: func_8001DF10(D_8010D948); if Sce_flag_test(0x6F) == 0: func_8001E20C(0), (1), (2); f04++ either way. */
void func_80100C68(StgRec *obj) {
    if (obj->f04 == 0) {
        func_8001DF10(D_8010D948);
        if (Sce_flag_test(0x6F) == 0) {
            func_8001E20C(0);
            func_8001E20C(1);
            func_8001E20C(2);
        }
        obj->f04++;
    }
}

/* Empty handler; the argument is unused. */
void func_80100CE4(StgRec *unused) {}

/* Empty handler; the argument is unused. */
void func_80100CEC(StgRec *unused) {}

/* Empty handler; the argument is unused. */
void func_80100CF4(StgRec *unused) {}

/* If f04 == 0: if Sce_flag_test(0x33) == 0 and Sce_flag_test(0x21) != 0: func_8001DDE4(0x56), func_8001DA8C(0x33). f04 = 0xFF. */
void func_80100CFC(StgRec *obj) {
    if (obj->f04 == 0) {
        if ((Sce_flag_test(0x33) == 0) && (Sce_flag_test(0x21) != 0)) {
            func_8001DDE4(0x56);
            func_8001DA8C(0x33U);
        }
        obj->f04 = 0xFF;
    }
}

/* Empty handler; the argument is unused. */
void func_80100D68(StgRec *unused) {}

/* Empty handler; the argument is unused. */
void func_80100D70(StgRec *unused) {}

/* Once-only spawn: while the record's byte f04 (offset 0x04) is 0, spawns the objects of the list D_8010D8C0 with func_8001DF10, then sets f04 to 0xFF so it does not run again. */
void func_80100D78(StgRec *obj) {
    if (obj->f04 == 0) {
        func_8001DF10(D_8010D8C0);
        obj->f04 = 0xFF;
    }
}

/* Once-only spawn: while the record's byte f04 (offset 0x04) is 0, spawns the objects of the list D_8010D8E0 with func_8001DF10, then sets f04 to 0xFF so it does not run again. */
void func_80100DC4(StgRec *obj) {
    if (obj->f04 == 0) {
        func_8001DF10(D_8010D8E0);
        obj->f04 = 0xFF;
    }
}

/* Once-only spawn: while the record's byte f04 (offset 0x04) is 0, spawns the objects of the list D_8010D900 with func_8001DF10, then sets f04 to 0xFF so it does not run again. */
void func_80100E10(StgRec *obj) {
    if (obj->f04 == 0) {
        func_8001DF10(D_8010D900);
        obj->f04 = 0xFF;
    }
}

/* Empty handler; the argument is unused. */
void func_80100E5C(StgRec *unused) {}

/* If f04 == 0: if Sce_flag_test(0x33) == 0 and Sce_flag_test(0x21) != 0: func_8001DDE4(0x56), func_8001DA8C(0x33); else func_8001DF10(D_8010D920). f04 = 0xFF. */
void func_80100E64(StgRec *obj) {
    if (obj->f04 == 0) {
        if ((Sce_flag_test(0x33) == 0) && (Sce_flag_test(0x21) != 0)) {
            func_8001DDE4(0x56);
            func_8001DA8C(0x33);
        } else {
            func_8001DF10(D_8010D920);
        }
        obj->f04 = 0xFF;
    }
}

/* Once-only spawn: while the record's byte f04 (offset 0x04) is 0, spawns the objects of the list D_8010D928 with func_8001DF10, then sets f04 to 0xFF so it does not run again. */
void func_80100EE8(StgRec *obj) {
    if (obj->f04 == 0) {
        func_8001DF10(D_8010D928);
        obj->f04 = 0xFF;
    }
}

/* Empty handler; the argument is unused. */
void func_80100F34(StgRec *unused) {}

/* Once-only spawn: while the record's byte f04 (offset 0x04) is 0, spawns the objects of the list D_8010D8C8 with func_8001DF10, then sets f04 to 0xFF so it does not run again. */
void func_80100F3C(StgRec *obj) {
    if (obj->f04 == 0) {
        func_8001DF10(D_8010D8C8);
        obj->f04 = 0xFF;
    }
}

/* Once-only spawn: while the record's byte f04 (offset 0x04) is 0, spawns the objects of the list D_8010D8E8 with func_8001DF10, then sets f04 to 0xFF so it does not run again. */
void func_80100F88(StgRec *obj) {
    if (obj->f04 == 0) {
        func_8001DF10(D_8010D8E8);
        obj->f04 = 0xFF;
    }
}

/* Once-only spawn: while the record's byte f04 (offset 0x04) is 0, spawns the objects of the list D_8010D908 with func_8001DF10, then sets f04 to 0xFF so it does not run again. */
void func_80100FD4(StgRec *obj) {
    if (obj->f04 == 0) {
        func_8001DF10(D_8010D908);
        obj->f04 = 0xFF;
    }
}

/* Once-only spawn: while the record's byte f04 (offset 0x04) is 0, spawns the objects of the list D_8010D8D0 with func_8001DF10, then sets f04 to 0xFF so it does not run again. */
void func_80101020(StgRec *obj) {
    if (obj->f04 == 0) {
        func_8001DF10(D_8010D8D0);
        obj->f04 = 0xFF;
    }
}

/* Once-only spawn: while the record's byte f04 (offset 0x04) is 0, spawns the objects of the list D_8010D8F0 with func_8001DF10, then sets f04 to 0xFF so it does not run again. */
void func_8010106C(StgRec *obj) {
    if (obj->f04 == 0) {
        func_8001DF10(D_8010D8F0);
        obj->f04 = 0xFF;
    }
}

/* Once-only spawn: while the record's byte f04 (offset 0x04) is 0, spawns the objects of the list D_8010D910 with func_8001DF10, then sets f04 to 0xFF so it does not run again. */
void func_801010B8(StgRec *obj) {
    if (obj->f04 == 0) {
        func_8001DF10(D_8010D910);
        obj->f04 = 0xFF;
    }
}

/* If f04 == 0: f04 = 0xFF. */
void func_80101104(StgRec *obj) {
    if (obj->f04 == 0) {
        obj->f04 = 0xFF;
    }
}

/* Once-only spawn: while the record's byte f04 (offset 0x04) is 0, spawns the objects of the list D_8010D928 with func_8001DF10, then sets f04 to 0xFF so it does not run again. */
void func_80101120(StgRec *obj) {
    if (obj->f04 == 0) {
        func_8001DF10(D_8010D928);
        obj->f04 = 0xFF;
    }
}

/* Once-only spawn: while the record's byte f04 (offset 0x04) is 0, spawns the objects of the list D_8010D8D8 with func_8001DF10, then sets f04 to 0xFF so it does not run again. */
void func_8010116C(StgRec *obj) {
    if (obj->f04 == 0) {
        func_8001DF10(D_8010D8D8);
        obj->f04 = 0xFF;
    }
}

/* Once-only spawn: while the record's byte f04 (offset 0x04) is 0, spawns the objects of the list D_8010D8F8 with func_8001DF10, then sets f04 to 0xFF so it does not run again. */
void func_801011B8(StgRec *obj) {
    if (obj->f04 == 0) {
        func_8001DF10(D_8010D8F8);
        obj->f04 = 0xFF;
    }
}

/* Once-only spawn: while the record's byte f04 (offset 0x04) is 0, spawns the objects of the list D_8010D918 with func_8001DF10, then sets f04 to 0xFF so it does not run again. */
void func_80101204(StgRec *obj) {
    if (obj->f04 == 0) {
        func_8001DF10(D_8010D918);
        obj->f04 = 0xFF;
    }
}

/* If f04 == 0: if Sce_flag_test(0x235) != 0: func_8001DA8C(0x7E2), (0x7E3), (0x7E4), (0x7E8). Else if Sce_flag_test(0x22D) == 0: if Sce_flag_test(0x22C) != 0 and Sce_flag_test(0x22E) == 0: func_8001EB98(D_8010D974). Else (0x22D set): if Sce_flag_test(0x22C) != 0 and Sce_flag_test(0x22E) == 0: func_8001DDE4(0x54), f04 = 0xFF. Then, whether or not f04 was 0, func_8001DA8C(0x1FF); returns 0. */
s32 func_80101250(StgRec *obj) {
    if (obj->f04 == 0) {
        if (Sce_flag_test(0x235U) != 0) {
            func_8001DA8C(0x7E2U);
            func_8001DA8C(0x7E3U);
            func_8001DA8C(0x7E4U);
            func_8001DA8C(0x7E8U);
        } else if (Sce_flag_test(0x22DU) == 0) {
            if ((Sce_flag_test(0x22CU) != 0) && (Sce_flag_test(0x22EU) == 0)) {
                func_8001EB98(D_8010D974);
            }
        } else if ((Sce_flag_test(0x22CU) != 0) && (Sce_flag_test(0x22EU) == 0)) {
            func_8001DDE4(0x54);
            obj->f04 = 0xFFU;
        }
    }
    func_8001DA8C(0x1FFU);
    return 0;
}

/* If f04 == 0 and Sce_flag_test(0x235) != 0: func_8001DA8C(0x7E2), (0x7E3), (0x7E4), (0x7E8). Then, whether or not that ran, func_8001DA8C(0x1FF); returns 0. */
s32 func_80101340(StgRec *obj) {
    if (obj->f04 == 0 && Sce_flag_test(0x235) != 0) {
        func_8001DA8C(0x7E2);
        func_8001DA8C(0x7E3);
        func_8001DA8C(0x7E4);
        func_8001DA8C(0x7E8);
    }
    func_8001DA8C(0x1FF);
    return 0;
}

/* If f04 == 0 and Sce_flag_test(0x235) != 0: func_8001DA8C(0x7E2), (0x7E3), (0x7E4), (0x7E8). Then, whether or not that ran, func_8001DA8C(0x1FF); returns 0. */
s32 func_801013A0(StgRec *obj) {
    if (obj->f04 == 0 && Sce_flag_test(0x235) != 0) {
        func_8001DA8C(0x7E2);
        func_8001DA8C(0x7E3);
        func_8001DA8C(0x7E4);
        func_8001DA8C(0x7E8);
    }
    func_8001DA8C(0x1FF);
    return 0;
}

extern u8 D_8010D988[];
extern u8 D_8010DA8C[];

/* Switch on f04. 0: if Sce_flag_test(0x239) != 0: func_8010157C(). If Sce_flag_test(0x2A) != 0 and Sce_flag_test(0x249) == 0: func_8001EB98(D_8010DA8C); func_8001DA8C(0x249); f04 = 0xFF. Else if Sce_flag_test(0x238) != 0 and Sce_flag_test(0x239) == 0: func_8001DA8C(0x239); func_8001EB98(D_8010D988). 0xFF: returns 1. Otherwise func_8001DA8C(0x1FF); returns 0. */
s32 func_80101400(StgRec *obj) {
    switch (obj->f04) {
    case 0:
        if (Sce_flag_test(0x239U) != 0) {
            func_8010157C();
        }
        if ((Sce_flag_test(0x2AU) != 0) && (Sce_flag_test(0x249U) == 0)) {
            func_8001EB98(D_8010DA8C);
            func_8001DA8C(0x249U);
            obj->f04 = 0xFFU;
        } else if ((Sce_flag_test(0x238U) != 0) && (Sce_flag_test(0x239U) == 0)) {
            func_8001DA8C(0x239U);
            func_8001EB98(D_8010D988);
        }
        break;
    case 0xFF:
        return 1;
    }
    func_8001DA8C(0x1FFU);
    return 0;
}

/* If f04 == 0: if Sce_flag_test(0x2A) != 0 and Sce_flag_test(0x249) == 0: func_8001DCD0(0x22D); else if Sce_flag_test(0x239) != 0: func_8010157C(). Then, whether or not f04 was 0, func_8001DA8C(0x1FF); returns 0. */
s32 func_801014E4(StgRec *obj) {
    if (obj->f04 == 0) {
        if ((Sce_flag_test(0x2AU) != 0) && (Sce_flag_test(0x249U) == 0)) {
            func_8001DCD0(0x22D);
        } else if (Sce_flag_test(0x239U) != 0) {
            func_8010157C();
        }
    }
    func_8001DA8C(0x1FFU);
    return 0;
}

/* An area handler (TitleCtl): sets scene flag 0x1FF (func_8001DA8C), which switches Stg_area_handler_run to its second table, and returns 0. */
s32 Stg_flag_1FF_set(StgRec *obj) {
    func_8001DA8C(0x1FF);
    return 0;
}

/* sel = Sce_flag_test(0x23B) * 2 | Sce_flag_test(0x23A). With t = D_800C1B72 (u16): sel 0: if *t >= 0xB: func_8001DA8C(0x23A), func_8001DCD0(0x23B), *t = 0. sel 1: if *t >= 0x15: func_8001DCD0(0x23A), func_8001DA8C(0x23B), *t = 0. sel 2: if *t >= 0x1F: func_8001DA8C(0x23A), func_8001DA8C(0x23B), *t = 0. Then if D_800C1B61[0] == 8: cnt = D_8010DB0C + sel, base = 0xA; else cnt = D_8010DB08 + sel, base = 2. For i = 0 while i < *cnt: func_8001EB98(D_8010D974 + (base + i) * 0x14). */
void func_8010157C(void) {
    s32 hi;
    s32 sel;
    u8 *cnt;
    s32 base;
    u32 i;

    hi = Sce_flag_test(0x23BU);
    sel = (hi * 2) | Sce_flag_test(0x23AU);
    /* matching form: each arm takes its own pointer to the timer and the reset tail is written in each arm (one shared pointer or a goto tail moves the registers) */
    switch (sel & 0xFF) {
    case 0: {
        u16 *t = D_800C1B72;
        if (*t >= 0xBU) {
            func_8001DA8C(0x23AU);
            func_8001DCD0(0x23BU);
            *t = 0;
        }
        break;
    }
    case 1: {
        u16 *t = D_800C1B72;
        if (*t >= 0x15U) {
            func_8001DCD0(0x23AU);
            func_8001DA8C(0x23BU);
            *t = 0;
        }
        break;
    }
    case 2: {
        u16 *t = D_800C1B72;
        if (*t >= 0x1FU) {
            func_8001DA8C(0x23AU);
            func_8001DA8C(0x23BU);
            *t = 0;
        }
        break;
    }
    }
    if (D_800C1B61[0] == 8) {
        cnt = D_8010DB0C + (sel & 0xFF);
        base = 0xA;
    } else {
        cnt = D_8010DB08 + (sel & 0xFF);
        base = 2;
    }
    i = 0;
    if (*cnt != 0) {
        do {
            func_8001EB98(D_8010D974 + (((base & 0xFF) + (i & 0xFF)) * 0x14));
            i++;
        } while ((i & 0xFF) < *cnt);
    }
}

/* On f10 == 0: the record at f2C: f09 = 5, state = 0; the byte at the address in f38 &= 0xFD (clears mask 0x02). On f10 == 0xC8: that record state++. On f10 == 0x15F: that record f09 = 0, state = 0, f20 = 0. */
void func_80101724(StgRec *linked_objarg0) {
    u8 *linked_flags;
    StgRec *linked_obj;
    StgRec *linked_obj_3;

    /* NEEDED (formlint plain variants): reread linked_objarg0->f10 x3 cached in a new local of the
     * field's own type: 8 differing lines, size 140 -> 132 B.
     */
    if (linked_objarg0->f10 == 0) {
        /* NEEDED (formlint plain variants): reread linked_objarg0->f2C x3 cached in a new local of
         * the field's own type: 11 differing lines, size 140 -> 120 B.
         */
        linked_obj = PS1_P(StgRec, linked_objarg0->f2C);
        linked_obj->f09 = 5;
        linked_obj->state = 0;
        /* PS1_P_LOW: in scene 0x48 (chapter 11, area 1) no actor fills slot 5 (f38 is 0), so the PS1 clears bit 1 of the byte at address 0 (low RAM) */
        linked_flags = PS1_P_LOW(u8, *(u32 *)&linked_objarg0->f38);
        *linked_flags &= 0xFD;
    }
    if (linked_objarg0->f10 == 0xC8) {
        linked_obj_3 = PS1_P(StgRec, linked_objarg0->f2C);
        linked_obj_3->state = linked_obj_3->state + 1;
    }
    if (linked_objarg0->f10 == 0x15F) {
        linked_obj = PS1_P(StgRec, linked_objarg0->f2C);
        linked_obj->f09 = 0;
        linked_obj->state = 0;
        linked_obj->f20 = 0;
    }
}

/* On f10 == 0: the record at f2C: f09 = 1, f1C = 0xF0420000, state = 0, f24 = 0xFF380000. */
void func_801017B0(StgRec *linked_objarg0) {
    StgRec *linked_obj;

    if (linked_objarg0->f10 == 0) {
        linked_obj = PS1_P(StgRec, linked_objarg0->f2C);
        linked_obj->f09 = 1;
        linked_obj->f1C = 0xF0420000;
        linked_obj->state = 0;
        linked_obj->f24 = 0xFF380000;
    }
}

/* On f10 == 0: the record at f2C: f09 = 2, f1C = 0xF0920000, state = 0, f24 = 0xFD120000. With the record at f30: on f10 == 0x64: f0D = 0; on 0x19: f0C = 1; on 0x82: f0C = 0; on 0x8C: f0C = 1; on 0x13B: f0C = 0. */
void func_801017E8(StgRec *linked_objarg0) {
    StgRec *linked_obj;

    /* NEEDED (formlint plain variants): reread linked_objarg0->f10 x6 cached in a new local of the
     * field's own type: 20 differing lines, size 196 -> 168 B.
     */
    if (linked_objarg0->f10 == 0) {
        linked_obj = PS1_P(StgRec, linked_objarg0->f2C);
        linked_obj->f09 = 2;
        linked_obj->f1C = 0xF0920000;
        linked_obj->state = 0;
        linked_obj->f24 = 0xFD120000;
    }
    if (linked_objarg0->f10 == 0x64) {
        /* NEEDED (formlint plain variants): reread linked_objarg0->f30 x5 cached in a new local of
         * the field's own type: 29 differing lines, size 196 -> 168 B.
         */
        linked_obj = PS1_P(StgRec, linked_objarg0->f30);
        linked_obj->f0D = 0;
    }
    if (linked_objarg0->f10 == 0x19) {
        linked_obj = PS1_P(StgRec, linked_objarg0->f30);
        linked_obj->f0C = 1;
    }
    if (linked_objarg0->f10 == 0x82) {
        linked_obj = PS1_P(StgRec, linked_objarg0->f30);
        linked_obj->f0C = 0;
    }
    if (linked_objarg0->f10 == 0x8C) {
        linked_obj = PS1_P(StgRec, linked_objarg0->f30);
        linked_obj->f0C = 1;
    }
    if (linked_objarg0->f10 == 0x13B) {
        linked_obj = PS1_P(StgRec, linked_objarg0->f30);
        linked_obj->f0C = 0;
    }
}

/* On f10 == 0: the record at f34: f56 = 0xA8C, f1C = 0xEF980000, f09 = 0, state = 0, f24 = 0xFCAE0000. */
void func_801018AC(StgRec *linked_objarg0) {
    StgRec *linked_obj;

    if (linked_objarg0->f10 == 0) {
        linked_obj = PS1_P(StgRec, linked_objarg0->f34);
        linked_obj->f56 = 0xA8C;
        linked_obj->f1C = 0xEF980000;
        linked_obj->f09 = 0;
        linked_obj->state = 0;
        linked_obj->f24 = 0xFCAE0000;
    }
}

/* On f10 == 0x78: the records at f34 and f30: f09 = 1, state = 0. */
void func_801018E8(StgRec *linked_objarg0) {
    StgRec *linked_obj;

    if (linked_objarg0->f10 == 0x78) {
        linked_obj = PS1_P(StgRec, linked_objarg0->f34);
        linked_obj->f09 = 1;
        linked_obj->state = 0;
        linked_obj = PS1_P(StgRec, linked_objarg0->f30);
        linked_obj->f09 = 1;
        linked_obj->state = 0;
    }
}

/* On f10 == 0: the record at f28: f1C = 0xF0920000, f24 = 0xFD120000, f09 = 0, state = 0, f56 = 0x320. The record at f2C: f09 = 2, f1C = 0xF0600000, f24 = 0xFD440000, state = 0, f56 = 0x258. */
void func_80101920(StgRec *linked_objarg0) {
    StgRec *linked_obj;

    if (linked_objarg0->f10 == 0) {
        linked_obj = PS1_P(StgRec, linked_objarg0->f28);
        linked_obj->f1C = 0xF0920000;
        linked_obj->f24 = 0xFD120000;
        linked_obj->f09 = 0;
        linked_obj->state = 0;
        linked_obj->f56 = 0x320;
        linked_obj = PS1_P(StgRec, linked_objarg0->f2C);
        linked_obj->f09 = 2;
        linked_obj->f1C = 0xF0600000;
        linked_obj->f24 = 0xFD440000;
        linked_obj->state = 0;
        linked_obj->f56 = 0x258;
    }
}

/* With the record at f30: on f10 == 0: f09 = 2, state = 0; on 0xF: f0C = 1; on 0x22: f0D = 1; on 0x3C: f0D = 0; on 0x9F: f0C = 0. */
void func_80101984(StgRec *linked_objarg0) {
    StgRec *linked_obj;

    /* NEEDED (formlint plain variants): reread linked_objarg0->f10 x5 cached in a new local of the
     * field's own type: 14 differing lines, size 152 -> 132 B.
     */
    if (linked_objarg0->f10 == 0) {
        /* NEEDED (formlint plain variants): reread linked_objarg0->f30 x5 cached in a new local of
         * the field's own type: 14 differing lines, size 152 -> 124 B.
         */
        linked_obj = PS1_P(StgRec, linked_objarg0->f30);
        linked_obj->f09 = 2;
        linked_obj->state = 0;
    }
    if (linked_objarg0->f10 == 0x22) {
        PS1_P(StgRec, linked_objarg0->f30)->f0D = 1;
    }
    if (linked_objarg0->f10 == 0x3C) {
        linked_obj = PS1_P(StgRec, linked_objarg0->f30);
        linked_obj->f0D = 0;
    }
    if (linked_objarg0->f10 == 0xF) {
        PS1_P(StgRec, linked_objarg0->f30)->f0C = 1;
    }
    if (linked_objarg0->f10 == 0x9F) {
        linked_obj = PS1_P(StgRec, linked_objarg0->f30);
        linked_obj->f0C = 0;
    }
}

/* With the record at f34: on f10 == 0: f09 = 2, state = 0; on 0x19: f0D = 1; on 0x37: f0D = 0; on 0xC8: f09 = 4, state = 0. */
void func_80101A1C(StgRec *linked_objarg0) {
    StgRec *linked_obj;
    StgRec *linked_obj_2;

    /* NEEDED (formlint plain variants): reread linked_objarg0->f10 x4 cached in a new local of the
     * field's own type: 12 differing lines, size 128 -> 112 B.
     */
    if (linked_objarg0->f10 == 0) {
        /* NEEDED (formlint plain variants): reread linked_objarg0->f34 x4 cached in a new local of
         * the field's own type: 14 differing lines, size 128 -> 100 B.
         */
        linked_obj = PS1_P(StgRec, linked_objarg0->f34);
        linked_obj->f09 = 2;
        linked_obj->state = 0;
    }
    if (linked_objarg0->f10 == 0x19) {
        PS1_P(StgRec, linked_objarg0->f34)->f0D = 1;
    }
    if (linked_objarg0->f10 == 0x37) {
        linked_obj = PS1_P(StgRec, linked_objarg0->f34);
        linked_obj->f0D = 0;
    }
    if (linked_objarg0->f10 == 0xC8) {
        linked_obj_2 = PS1_P(StgRec, linked_objarg0->f34);
        linked_obj_2->f09 = 4;
        linked_obj_2->state = 0;
    }
}

/* On f10 == 0: the record at f30: f09 = 3, state = 0, fFC = 0xC, f0C = 1, f0E = 1. On f10 == 0x55: that record f0C = 0. */
void func_80101A9C(StgRec *linked_objarg0) {
    StgRec *linked_obj;

    /* NEEDED (formlint plain variants): reread linked_objarg0->f10 x2 cached in a new local of the
     * field's own type: 6 differing lines, size 92 -> 88 B.
     */
    if (linked_objarg0->f10 == 0) {
        /* NEEDED (formlint plain variants): reread linked_objarg0->f30 x3 cached in a new local of
         * the field's own type: 14 differing lines, size 92 -> 76 B.
         */
        linked_obj = PS1_P(StgRec, linked_objarg0->f30);
        linked_obj->f09 = 3;
        linked_obj->state = 0;
        linked_obj->fFC = 0xC;
        linked_obj = PS1_P(StgRec, linked_objarg0->f30);
        linked_obj->f0C = 1;
        linked_obj->f0E = 1;
    }
    if (linked_objarg0->f10 == 0x55) {
        linked_obj = PS1_P(StgRec, linked_objarg0->f30);
        linked_obj->f0C = 0;
    }
}

/* On f10 == 0: the record at f28: f09 = 1, state = 0; the record at f2C: f09 = 3, state = 0. */
void func_80101AF8(StgRec *linked_objarg0) {
    StgRec *linked_obj;
    StgRec *linked_obj_2;

    if (linked_objarg0->f10 == 0) {
        linked_obj = PS1_P(StgRec, linked_objarg0->f28);
        linked_obj->f09 = 1;
        linked_obj->state = 0;
        linked_obj_2 = PS1_P(StgRec, linked_objarg0->f2C);
        linked_obj_2->f09 = 3;
        linked_obj_2->state = 0;
    }
}

/* On f10 == 0: the record at f28: f09 = 2, f1C = 0xF0920000, f24 = 0xFCE00000, state = 0, f56 = 0x514; the record at f2C: f1C = 0xF0C40000, f24 = 0xFD440000, f56 = 0x258; the record at f34: f0D = 1, f09 = 3, state = 0. On f10 == 5: the record at f2C: f09 = 4, state = 0. On f10 == 0x3C: the record at f34: f0D = 0. On f10 == 0x41: the record at f30: f09 = 4, state = 0. */
void func_80101B30(StgRec *linked_objarg0) {
    StgRec *linked_obj;
    StgRec *linked_obj_2;
    StgRec *linked_obj_3;
    StgRec *linked_obj_4;
    StgRec *linked_obj_5;

    /* NEEDED (formlint plain variants): reread linked_objarg0->f10 x4 cached in a new local of the
     * field's own type: 12 differing lines, size 208 -> 192 B.
     */
    if (linked_objarg0->f10 == 0) {
        linked_obj = PS1_P(StgRec, linked_objarg0->f28);
        linked_obj->f09 = 2;
        linked_obj->f1C = 0xF0920000;
        linked_obj->f24 = 0xFCE00000;
        linked_obj->state = 0;
        linked_obj->f56 = 0x514;
        /* NEEDED (formlint plain variants): reread linked_objarg0->f2C x2 cached in a new local of
         * the field's own type: 10 differing lines, size 208 -> 200 B.
         */
        linked_obj_2 = PS1_P(StgRec, linked_objarg0->f2C);
        linked_obj_2->f1C = 0xF0C40000;
        linked_obj_2->f24 = 0xFD440000;
        linked_obj_2->f56 = 0x258;
        /* NEEDED (formlint plain variants): reread linked_objarg0->f34 x2 cached in a new local of
         * the field's own type: 5 differing lines, size 208 -> 200 B.
         */
        linked_obj_3 = PS1_P(StgRec, linked_objarg0->f34);
        linked_obj_3->f0D = 1;
        linked_obj_3->f09 = 3;
        linked_obj_3->state = 0;
    }
    if (linked_objarg0->f10 == 5) {
        linked_obj_4 = PS1_P(StgRec, linked_objarg0->f2C);
        linked_obj_4->f09 = 4;
        linked_obj_4->state = 0;
    }
    if (linked_objarg0->f10 == 0x3C) {
        linked_obj_3 = PS1_P(StgRec, linked_objarg0->f34);
        linked_obj_3->f0D = 0;
    }
    if (linked_objarg0->f10 == 0x41) {
        linked_obj_5 = PS1_P(StgRec, linked_objarg0->f30);
        linked_obj_5->f09 = 4;
        linked_obj_5->state = 0;
    }
}

/* func_8001E6C0(0, 0, 0); func_8001F20C(D_8010DD68, D_8010DB10); then func_8001EAE8(D_8010DCF0 + i * 0x14) for i = 0 to 6. */
void func_80101C00(StgRec *linked_objarg0) {
    u8 *table_entry;
    s32 entry_index;

    func_8001E6C0(0, 0, 0);
    entry_index = 0;
    func_8001F20C(D_8010DD68, D_8010DB10);
    table_entry = D_8010DCF0;
    do {
        func_8001EAE8(table_entry);
        entry_index += 1;
        table_entry += 0x14;
    } while (entry_index < 7);
}

/* If f08 != 0xFF: calls (the table at the address in fA4)[1](rec). */
void func_80101C70(StgHdlRec *obj) {
    if (obj->f08 != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, obj->fA4)[1])(obj);
    }
}

void Cd_enqueue_4_id(u32);
s32 func_8001DE84(void);
void func_8001EC0C(void);
void func_8001F070(void);
void func_8005D9C4(void);

/* Switch on f04. 0: if func_80042238(D_800B51B0) != 0: pl kind = 3, pl f09 = 1, savedFix x, y, z = 0xF1C00000, 0xFFFF0000, 0xFF790000; savedPos x, y, z = -0xE40, -1, -0x87; savedRot.y = 0x800; pl f00 &= 0xFD; Cd_enqueue_4_id(0x20010009); f04++. 1: the word at +0x0C = 0x32, f04++. 2: the word at +0x0C -= 1; if it is 0: func_80017C30(2), f04++. 3: func_80101C00(rec), f04++, then falls into 4. 4: if D_80098A72 == 0 and (the byte at the address in fA4 == 0xFF or func_8001DE84() != 0): func_80017C30(0xA), f04++; falls into 5. 5: func_80101C70(rec); func_8001EC0C(); func_8001F070(); if f04 == 5 and D_80098A72 == 0: Cd_enqueue_2(0, 1, 0); D_800A395C = 1; func_80039820(); pl f00 |= 2; func_80042314(pl); pl life = pl fB0; func_8005D9C4(); func_8002EE90(0x56, 0x80); f04++. 6: f00 = 0. */
void func_80101CB0(StgRec *obj) {
    s32 cnt;

    switch (obj->f04) {
    case 0: {
        PL_WORK *pl = (PL_WORK *)D_800B51B0;

        if (func_80042238((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 1;
            pl->savedFix.x = 0xF1C00000;
            pl->savedFix.y = 0xFFFF0000;
            pl->savedFix.z = 0xFF790000;
            pl->savedPos.x = -0xE40;
            pl->savedPos.y = -1;
            pl->savedPos.z = -0x87;
            pl->savedRot.y = 0x800;
            pl->f00 &= 0xFD;
            Cd_enqueue_4_id(0x20010009);
            obj->f04++;
        }
        break;
    }
    case 1:
        STG_SET_BYTE_QUAD(obj->f0C, obj->f0D, obj->f0E, obj->f0F, 0x32, 0, 0, 0); /* a countdown word at 0x0C */
        obj->f04++;
        break;
    case 2:
        cnt = *(s32 *)((u8 *)obj + 0xC) - 1; /* PS1-layout */
        *(s32 *)((u8 *)obj + 0xC) = cnt; /* PS1-layout */
        if (cnt == 0) {
            func_80017C30(2);
            obj->f04++;
        }
        break;
    case 3:
        func_80101C00(obj);
        obj->f04++;
        /* fall through */
    case 4:
        if (D_80098A72 == 0) {
            if (*PS1_P(u8, ((StgHdlRec *)obj)->fA4) == 0xFF || func_8001DE84() != 0) {
                func_80017C30(0xA);
                obj->f04++;
            }
        }
        /* fall through */
    case 5:
        func_80101C70((StgHdlRec *)obj);
        func_8001EC0C();
        func_8001F070();
        if ((obj->f04 == 5) && (D_80098A72 == 0)) {
            PL_WORK *pl;

            Cd_enqueue_2(0, 1, 0);
            D_800A395C = 1;
            func_80039820();
            pl = (PL_WORK *)D_800B51B0;
            pl->f00 |= 2;
            func_80042314((u8 *)pl);
            pl->life = pl->fB0;
            func_8005D9C4();
            func_8002EE90(0x56, 0x80);
            obj->f04++;
        }
        break;
    case 6:
        obj->f00 = 0;
        break;
    }
}

/* With the record at f30: on f10 == 0: f09 = 6, state = 0, f0D = 1; on 0xA: f0C = 1; on 0x5A: f0C = 0; on 0x64: f0D = 0; on 0x69: f0C = 1, f0E = 1; on 0xA3: f0C = 0. */
void func_80101EFC(StgRec *linked_objarg0) {
    StgRec *linked_obj;
    StgRec *linked_obj_2;

    /* NEEDED (formlint plain variants): reread linked_objarg0->f10 x6 cached in a new local of the
     * field's own type: 20 differing lines, size 192 -> 164 B.
     */
    if (linked_objarg0->f10 == 0) {
        /* NEEDED (formlint plain variants): reread linked_objarg0->f30 x6 cached in a new local of
         * the field's own type: 20 differing lines, size 192 -> 148 B.
         */
        linked_obj = PS1_P(StgRec, linked_objarg0->f30);
        linked_obj->f09 = 6;
        linked_obj->state = 0;
        linked_obj->f0D = 1;
    }
    if (linked_objarg0->f10 == 0x64) {
        linked_obj = PS1_P(StgRec, linked_objarg0->f30);
        linked_obj->f0D = 0;
    }
    if (linked_objarg0->f10 == 0xA) {
        linked_obj = PS1_P(StgRec, linked_objarg0->f30);
        linked_obj->f0C = 1;
    }
    if (linked_objarg0->f10 == 0x5A) {
        linked_obj = PS1_P(StgRec, linked_objarg0->f30);
        linked_obj->f0C = 0;
    }
    if (linked_objarg0->f10 == 0x69) {
        linked_obj_2 = PS1_P(StgRec, linked_objarg0->f30);
        linked_obj_2->f0C = 1;
        linked_obj_2->f0E = 1;
    }
    if (linked_objarg0->f10 == 0xA3) {
        linked_obj = PS1_P(StgRec, linked_objarg0->f30);
        linked_obj->f0C = 0;
    }
}

/* On f10 == 0: the record at f28: f09 = 3, state = 0; the record at f2C: f09 = 6, state = 0, f0D = 1; the record at f34: f09 = 5, state = 0, f0D = 1. On 0x20: the record at f2C f0D = 0. On 0x34: the record at f34 f0D = 0. On 0x6E: the record at the word at +0x38: f09 = 1, state = 0. On 0xAF: func_80017C30(0xA). */
void func_80101FBC(StgRec *obj) {
    StgRec *t;

    /* NEEDED (formlint plain variants): reread obj->f10 x5 cached in a new local of the field's own
     * type: 15 differing lines, size 208 -> 188 B.
     */
    if (obj->f10 == 0) {
        t = PS1_P(StgRec, obj->f28);
        t->f09 = 3;
        t->state = 0;
        /* NEEDED (formlint plain variants): reread obj->f2C x2 cached in a new local of the field's
         * own type: 5 differing lines, size 208 -> 200 B.
         */
        t = PS1_P(StgRec, obj->f2C);
        t->f09 = 6;
        t->state = 0;
        t->f0D = 1;
        /* NEEDED (formlint plain variants): reread obj->f34 x2 cached in a new local of the field's
         * own type: 5 differing lines, size 208 -> 200 B.
         */
        t = PS1_P(StgRec, obj->f34);
        t->f09 = 5;
        t->state = 0;
        t->f0D = 1;
    }
    if (obj->f10 == 0x20) {
        t = PS1_P(StgRec, obj->f2C);
        t->f0D = 0;
    }
    if (obj->f10 == 0x34) {
        t = PS1_P(StgRec, obj->f34);
        t->f0D = 0;
    }
    if (obj->f10 == 0x6E) {
        t = PS1_P(StgRec, *(u32 *)&obj->f38); /* PS1-layout: the word at 0x38 is an object address here */
        t->f09 = 1;
        t->state = 0;
    }
    if (obj->f10 == 0xAF) {
        func_80017C30(0xA);
    }
}

/* On f10 == 0: func_80017C30(2); func_8003187C on the bytes at f28 and f2C; func_80031824 on the bytes at f34 and at the word at +0x38; the record at f30: f56 = 0x65E, f09 = 7, state = 0; the record at f24: f09 = 1, state = 0. On f10 == 0x4B: the record at f24 state += 1. */
void func_8010208C(StgRec *linked_objarg0) {
    StgRec *linked_obj;
    StgRec *linked_obj_2;
    StgRec *linked_obj_3;

    if (linked_objarg0->f10 == 0) {
        func_80017C30(2);
        func_8003187C(PS1_P(u8, linked_objarg0->f28));
        func_8003187C(PS1_P(u8, linked_objarg0->f2C));
        func_80031824(PS1_P(u8, linked_objarg0->f34));
        func_80031824(PS1_P(u8, *(u32 *)&linked_objarg0->f38));
        linked_obj = PS1_P(StgRec, linked_objarg0->f30);
        linked_obj->f56 = 0x65E;
        linked_obj->f09 = 7;
        linked_obj->state = 0;
        /* NEEDED (formlint plain variants): reread linked_objarg0->f24 x2 cached in a new local of
         * the field's own type: 17 differing lines, size 188 -> 184 B.
         */
        linked_obj_2 = PS1_P(StgRec, linked_objarg0->f24);
        linked_obj_2->f09 = 1;
        linked_obj_2->state = 0;
    }
    if (linked_objarg0->f10 == 0x4B) {
        linked_obj_3 = PS1_P(StgRec, linked_objarg0->f24);
        linked_obj_3->state = (u8)(linked_obj_3->state + 1);
    }
}

/* With the record at f30: on f10 == 5: f0C = 1, f0E = 0; on 0x32: f0C = 0. */
void func_80102148(StgRec *linked_objarg0) {
    StgRec *linked_obj;

    /* NEEDED (formlint plain variants): reread linked_objarg0->f10 x2 cached in a new local of the
     * field's own type: 4 differing lines, size 68 -> 64 B.
     */
    if (linked_objarg0->f10 == 5) {
        /* NEEDED (formlint plain variants): reread linked_objarg0->f30 x2 cached in a new local of
         * the field's own type: 9 differing lines, size 68 -> 60 B.
         */
        linked_obj = PS1_P(StgRec, linked_objarg0->f30);
        linked_obj->f0C = 1;
        linked_obj->f0E = 0;
    }
    if (linked_objarg0->f10 == 0x32) {
        linked_obj = PS1_P(StgRec, linked_objarg0->f30);
        linked_obj->f0C = 0;
    }
}

/* On f10 == 0: the record at f24 state += 1. */
void func_8010218C(StgRec *linked_objarg0) {
    StgRec *linked_obj;

    if (linked_objarg0->f10 == 0) {
        linked_obj = PS1_P(StgRec, linked_objarg0->f24);
        linked_obj->state += 1;
    }
}

/* func_8001E068(); func_8001E6C0(0, 0, 0); func_8001F20C(D_8010DF28, D_8010DDC8); func_8001EAE8(D_8010DEB0 + i * 0x14) for i = 0 to 5. Then: if the halfword at D_800C1B28 != 0xFFFF it += 1; D_800C1B24 = D_800C1B1C; if D_800C1B1C <= 0x4F19F or D_800C1B6B == 2: D_800C1B2A = 1. */
void func_801021BC(StgRec *linked_objarg0) {
    s32 entry_index;
    u8 *table_entry;
    u16 *counter;

    func_8001E068();
    func_8001E6C0(0, 0, 0);
    entry_index = 0;
    func_8001F20C(D_8010DF28, D_8010DDC8);
    table_entry = D_8010DEB0;
    do {
        func_8001EAE8(table_entry);
        entry_index += 1;
        table_entry += 0x14;
    } while (entry_index < 6);
    counter = D_800C1B28;
    if ((*counter & 0xFFFF) != 0xFFFF) {
        *counter += 1;
    }
    D_800C1B24 = D_800C1B1C;
    if (((u32) D_800C1B1C <= 0x4F19FU) || (D_800C1B6B == 2)) {
        D_800C1B2A = 1;
    }
}

/* If f08 != 0xFF: calls (the table at the address in fA4)[1](rec). */
void func_80102294(StgHdlRec *obj) {
    if (obj->f08 != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, obj->fA4)[1])(obj);
    }
}
