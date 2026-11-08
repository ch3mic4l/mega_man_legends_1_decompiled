/* DATA-OK: code, not data. The hex literals are record field offsets, masks and flag values; the unit passed the hygiene check's 1024-literal limit as more of its
 * functions became C. */
#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "stgqueue.h"
#include "psyq/libc.h"
#include "memmap.h"
#include "scene.h"
#include "playerpos.h"
#include "plwork.h"
#include "psyq/libgpu.h"
#include "stagedata.h"
#include "actorhelpers.h"
#include "nearobj.h"
#include "bearing.h"
#include "stgreq_ids.h"
void func_801134F0(StgRec *);
void func_8011352C(StgRec *);
void func_80113410(StgRec *);
void func_800322A8(u8 *, s32, s32);
void func_8002F9C4(u8 *, u8 *);
void func_801033C8(void *, u8 *, s32);
void func_80102D90(void *, u8 *, s32);
void func_80103BC8(void *, u8 *, s32);
void func_80104404();
s16 func_80109BB8(StgRec *, s32);
void Moji_work_stop_all(void);
s32 func_80053A08(s32, s32);
extern s8 D_800C1B10;
void func_8010F34C(void *arg0);
void func_801053B0(StgRec *arg0);
void func_8001F158(void);
void func_800319F4(u8 *arg0);
void func_80031988(u8 *arg0);
void func_80031824(u8 *arg0);
u8 *func_8001EAE8(u8 *arg0);
extern u8 D_80119D28[];
extern u8 D_801190DC[];
extern u8 D_801191A8[];
extern u8 D_801191DC[];
extern u8 D_80119260[];
extern u8 D_801192C8[];
extern u8 D_801192FC[];
void func_8010037C(void);
void func_8001DEE4(void);
extern s32 D_800989FC;
void func_80100570(void);
extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 D_80119814[];
extern u8 D_800989F8[];
void func_80100598(void);
s32 Sce_flag_test(u32 arg0);
void func_801005EC(StgRec *arg0);
void func_8010069C(StgRec *arg0);
void func_8001DF10(void *);
extern u8 D_80119890[];
void func_801007BC(StgRec *arg0);
extern u32 D_801198A0[];
void func_80100808(StgRec *arg0);
void Cd_enqueue_2(s32, s32, s32);
void Cd_enqueue_6(s32 arg0);
s32 Cd_is_busy(void);
void func_8002EE90(s32 a, s32 b);
void func_8003697C(void);
void func_80039820(void);
void func_80042314(u8 *arg0);
extern u8 D_800A395C;
extern s16 D_80098A72;
void func_80101070(s32, s32);
void func_8001EC0C(void);
void func_8001F070(void);
void func_80100AF8(StgRec *arg0);
void func_80101110();
extern u8 D_80119D04;
void func_80100C34(StgHdlRec *h);
void func_80100CAC(StgHdlRec *h);
void func_8003187C(u8 *arg0);
void func_80100D10(StgHdlRec *h);
extern u8 D_801198FC[];
void func_80100E2C(StgHdlRec *h);
extern u8 D_801198AC[];
void func_80100E8C(StgHdlRec *h);
void func_80100F84(StgHdlRec *h);
void func_80100FA8(StgHdlRec *h);
void func_80101048(StgHdlRec *h);
extern s16 D_800C3560;
extern s16 D_800C3562;
extern s16 D_800C3564;
extern s16 D_800C356A;
extern s8 D_800C356C;
extern s8 D_800C356D;
extern u8 D_800C3570;
extern u8 D_800C3571;
void func_80101070(s32 arg0, s32 arg1);
extern u32 D_80119D08[];
void func_80101234(StgRec *arg0);
extern u8 D_80119D14[];
extern u32 D_800BC7F0;
extern u8 D_80119DDC[];
extern u8 D_80119E2C[];
extern u8 D_8011A238[];
extern u8 D_8011A248[];
s32 func_8001D878(void);
s32 func_8001DE84(void);
void func_8001E6C0(s32, s32, s32);
void func_8001F1DC(void);
void func_80017C30(u32);
void Cd_enqueue_4_id(u32);
void func_80101E2C(s8 arg0);
s32 func_80042238(u8 *);

/* Switch on f05, one step per call. Case 0 calls func_8002EE90(0x7E, 0x80) and func_8001E6C0(0, 0,
 * 0), sets state to 0x80, clears the word at +0x0C, points D_800BC7F0 and fA4 at D_80119DDC and
 * D_8011A238, calls func_80101E2C(4) and Cd_enqueue_6(0x7F). Case 1 waits for
 * func_80042238(player) to be nonzero, then sets the player kind to 3, f09 to 0, clears mask 0x03
 * of its f00 and sets mask 0x10 of fBD. Case 2 increments the player f09. Case 3 waits for
 * Cd_is_busy() to be 0, calls func_8001EAE8 on three entries of D_80119D14 (+0, +0x14, +0x28) and
 * Cd_enqueue_4_id(0x2000000C). Case 4 waits for func_8001D878() to be nonzero, calls
 * func_80017C30(2) and func_8001F1DC() and re-points D_800BC7F0 and fA4 at D_80119E2C and
 * D_8011A248. Cases 0 to 4 end by incrementing f05. Case 5 waits for D_80098A72 to be 0, then
 * clears f05, f06 and f07, masks state with 1 and increments f04. After the switch it sets mask
 * 0x01 of state when func_8001DE84() is nonzero and calls func_8001EC0C and func_8001F070. */
void func_80101270(StgRec *r) {
    PL_WORK *pl;

    pl = (PL_WORK *)D_800B51B0;
    switch (r->f05) {
    case 0:
        func_8002EE90(0x7E, 0x80);
        func_8001E6C0(0, 0, 0);
        r->state = 0x80;
        *(u32 *)((u8 *)r + 0x0C) = 0; /* PS1-layout */
        D_800BC7F0 = PS1_A(D_80119DDC);
        ((StgHdlRec *)r)->fA4 = PS1_A(D_8011A238); /* PS1-layout */
        func_80101E2C(4);
        Cd_enqueue_6(0x7F);
        r->f05++;
        break;
    case 1:
        if (func_80042238((u8 *)pl) != 0) {
            pl->kind = 3; /* PS1-layout */
            pl->f09 = 0;
            pl->f00 &= 0xFC;
            pl->fBD |= 0x10;
            r->f05++;
        }
        break;
    case 2:
        pl->f09++;
        r->f05++;
        break;
    case 3:
        if (Cd_is_busy() == 0) {
            func_8001EAE8(D_80119D14);
            func_8001EAE8(D_80119D14 + 0x14);
            func_8001EAE8(D_80119D14 + 0x28);
            Cd_enqueue_4_id(0x2000000C);
            r->f05++;
        }
        break;
    case 4:
        if (func_8001D878() != 0) {
            func_80017C30(2);
            func_8001F1DC();
            D_800BC7F0 = PS1_A(D_80119E2C);
            ((StgHdlRec *)r)->fA4 = PS1_A(D_8011A248); /* PS1-layout */
            r->f05++;
        }
        break;
    case 5:
        if (D_80098A72 == 0) {
            r->f05 = 0;
            r->f06 = 0;
            r->f07 = 0;
            r->state &= 1;
            r->f04++;
        }
        break;
    }
    if (func_8001DE84() != 0) {
        r->state |= 1;
    }
    func_8001EC0C();
    func_8001F070();
}


/* When f08 is 0xFF it calls func_80017C30(0xA), clears f05 and increments f04. Otherwise it calls
 * the handler at index 1 of the table whose address fA4 holds, then, when (f08 is not 2 and
 * func_8001DE84() is nonzero) or state is 1, calls func_80017C30(8), clears f05 and increments
 * f04. Both paths end with func_8001EC0C and func_8001F070. */
void func_80101480(StgRec *r) {
    if (r->f08 == 0xFF) {
        func_80017C30(0xA);
        r->f05 = 0;
        r->f04 = r->f04 + 1;
    } else {
        PS1_FN(StgHdlFn, PS1_P(u32, ((StgHdlRec *)r)->fA4)[1])((StgHdlRec *)r);
        if ((r->f08 != 2 && func_8001DE84() != 0) || r->state == 1) {
            func_80017C30(8);
            r->f05 = 0;
            r->f04 = r->f04 + 1;
        }
    }
    func_8001EC0C();
    func_8001F070();
}

void func_8001D974(void);
extern u8 D_800C1B93[]; /* flag byte in Game_work */

/* Only while D_80098A72 is 0, a switch on f05. Case 0 calls Cd_enqueue_2(0, 1, 0) and
 * func_8002EE90(0x7E, 0x80), then increments f05. Case 1 calls func_8003697C, sets D_800A395C to
 * 1, calls func_80039820 and func_80042314(player), then increments f05. Case 2 stores constants
 * into the D_800C3560 to D_800C3571 globals, clears the player f76 and D_800C1B93, sets mask 0x03
 * of the player f00, calls func_8001D974 and clears f00 of the record. Afterwards, whenever state
 * is nonzero, it calls func_8001EC0C and func_8001F070. */
void func_80101524(StgRec *r) {
    PL_WORK *pl;

    if (D_80098A72 == 0) {
        switch (r->f05) {
        case 0:
            Cd_enqueue_2(0, 1, 0);
            func_8002EE90(0x7E, 0x80);
            r->f05 = r->f05 + 1;
            break;
        case 1:
            func_8003697C();
            D_800A395C = 1;
            func_80039820();
            func_80042314(D_800B51B0);
            r->f05 = r->f05 + 1;
            break;
        case 2:
            /* the two stores of 2 come first in the source: cc1 then loads the constant first, as the original does */
            D_800C356C = 2;
            D_800C356F = 2;
            D_800C356E = 0xB;
            D_800C3560 = -0x200;
            D_800C3562 = -0x101;
            D_800C3564 = -0x300;
            D_800C356A = 0x800;
            D_800C356D = 0;
            D_800C3571 = 0xFF;
            D_800C3570 = 2;
            ((PL_WORK *)D_800B51B0)->f76 = 0;
            D_800C1B93[0] = 0;
            pl = (PL_WORK *)D_800B51B0;
            pl->f00 |= 3;
            func_8001D974();
            r->f00 = 0;
            break;
        }
    }
    if (r->state != 0) {
        func_8001EC0C();
        func_8001F070();
    }
}

extern s32 D_800BC7D4;
extern s16 D_8011A2C0[4];
void func_80101E90(u8 r, u8 g, u8 b, u16 t);

/* Switch on f10. At 0x1E it clears f0D of the records at f24, f28 and the word at +0x3C, and
 * increments f06. At 0x23, 0x3A and 0x3E it increments f07; at 0x37, 0x3B and 0x3F it clears f07.
 * While f06 is nonzero it sets D_800BC7D4 to the halfword of D_8011A2C0 indexed by the low two
 * bits of the scratchpad halfword at +2, shifted left 16. While f07 is nonzero it calls
 * func_80101E90(0x80, 0x80, 0x80, 2). */
void func_801016A4(StgHdlRec *h) {
    switch (((StgRec *)h)->f10) {
    case 0x1E:
        PS1_P(StgRec, ((StgRec *)h)->f24)->f0D = 0;
        PS1_P(StgRec, ((StgRec *)h)->f28)->f0D = 0;
        /* PS1-layout: f38 is a position (StgPos, 8 bytes); the word at 0x3C is the address of an object */
        PS1_P(StgRec, *(u32 *)&((StgRec *)h)->f38.z)->f0D = 0;
        ((StgRec *)h)->f06++;
        break;
    case 0x23:
    case 0x3A:
    case 0x3E:
        ((StgRec *)h)->f07++;
        break;
    case 0x37:
    case 0x3B:
    case 0x3F:
        ((StgRec *)h)->f07 = 0;
        break;
    }
    if (((StgRec *)h)->f06) {
        D_800BC7D4 = D_8011A2C0[*(u16 *)MEMMAP_PTR(SCRATCHPAD(2)) & 3] << 16;
    }
    if (((StgRec *)h)->f07) {
        func_80101E90(0x80, 0x80, 0x80, 2);
    }
}

extern s16 D_8011A2C8[4];

/* Switch on f10: at 0 clears f06 and D_800BC7D4 and sets the record at f24 to f09 = 2, state 0, f0D 0; at 0xB4 counts f06
 * up; at 0xFA clears f06 and D_800BC7D4. While f06 is set, D_800BC7D4 gets a halfword from the table D_8011A2C8, indexed by the
 * low two bits of the scratchpad halfword at +2, shifted left 16. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with a comment that justifies the code by the compiler's output (D10) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_8010179C(StgHdlRec *h) {
    StgRec *rec = (StgRec *)h;
    StgRec *e;

    switch (rec->f10) {
    case 0:
        rec->f06 = 0;
        D_800BC7D4 = 0;
        e = PS1_P(StgRec, *(u32 *)((u8 *)rec + 0x24)); /* PS1-layout: the plain rec->f24 lets the scheduler hoist this load above the two stores (14 lines differ, 196 B not 200 B) */
        e->f09 = 2;
        e->state = 0;
        e->f0D = 0;
        break;
    case 0xB4:
        rec->f06++;
        break;
    case 0xFA:
        rec->f06 = 0;
        D_800BC7D4 = 0;
        break;
    }
    if (rec->f06) {
        D_800BC7D4 = (u32)(s32)D_8011A2C8[*(u16 *)MEMMAP_PTR(SCRATCHPAD(2)) & 3] << 16;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text_80101270", func_8010179C);
#endif

/* When f10 is 0, sets f09 to 2, state to 0 and f0D to 0 in the record whose address f28 holds. */
void func_80101864(StgHdlRec *h) {
    StgRec *child;
    StgRec *rec = (StgRec *)h;

    if (rec->f10 == 0) {
        child = PS1_P(StgRec, rec->f28);
        child->f09 = 2;
        child->state = 0;
        child->f0D = 0;
    }
}

/* When f10 is 0, sets f09 to 2, state to 0 and f0D to 0 in the record whose address the word at
 * +0x3C holds. */
void func_80101890(StgHdlRec *h) {
    StgRec *child;
    StgRec *rec = (StgRec *)h;

    if (rec->f10 == 0) {
        child = PS1_P(StgRec, *(u32 *)&rec->f38.z); /* PS1-layout */
        child->f09 = 2;
        child->state = 0;
        child->f0D = 0;
    }
}

/* When f10 is 0, sets f09 to 3, state to 0 and f0D to 0 in the record whose address f24 holds. */
void func_801018BC(StgHdlRec *h) {
    StgRec *rec = (StgRec *)h;
    StgRec *child;

    if (rec->f10 == 0) {
        child = PS1_P(StgRec, rec->f24);
        child->f09 = 3;
        child->state = 0;
        child->f0D = 0;
    }
}

/* When f10 is 0, sets f09 to 4, state to 0 and f0D to 0 in the record whose address f24 holds. */
void func_801018E8(StgHdlRec *h) {
    StgRec *rec = (StgRec *)h;
    StgRec *child;

    if (rec->f10 == 0) {
        child = PS1_P(StgRec, rec->f24);
        child->f09 = 4;
        child->state = 0;
        child->f0D = 0;
    }
}

void func_80101FB4(StgRec *);
extern u8 D_80119D50[];

/* When f10 is 0 it calls func_8003187C on the records at f24 and f28, func_80031824 on the record
 * at the word at +0x3C and func_8001EAE8(D_80119D50), sets f09 of the f24 record to 2 and calls
 * func_80101E2C(5). When f10 is 0x46 it calls func_80017C30(0xE). It always ends with
 * func_80101FB4(record). */
void func_80101914(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0) {
        func_8003187C(PS1_P(u8, ((StgRec *)h)->f24));
        func_8003187C(PS1_P(u8, ((StgRec *)h)->f28));
        func_80031824(PS1_P(u8, *(u32 *)&((StgRec *)h)->f38.z)); /* PS1-layout */
        func_8001EAE8(D_80119D50);
        PS1_P(StgRec, ((StgRec *)h)->f24)->f09 = 2;
        func_80101E2C(5);
    }
    if (((StgRec *)h)->f10 == 0x46) {
        func_80017C30(0xE);
    }
    func_80101FB4((StgRec *)h);
}

extern u8 D_80119D3C[];
extern u8 D_80119D64[4 * 0x14];
void func_800318D8(u8 *rec);

/* Switch on f05. Case 0, when D_80098A72 is 0, calls Cd_enqueue_2(0, 1, 0), func_8003187C on the
 * f24 record and func_8002EE90(0x7E, 0x80), sets state to 0x80, calls func_80017C30(7) and
 * Cd_enqueue_6(0x80) and increments f05. Case 1, when Cd_is_busy() is 0 and D_80098A72 is 0, calls
 * Cd_enqueue_4_id(0x20000010), clears f10 and increments f05. Case 2, when func_8001D878() is
 * nonzero, waits for f10 to be 0x14, then calls func_8001EAE8 on four 0x14-byte entries of
 * D_80119D64 and two entries of D_80119D3C, masks state with 1 and increments f05; when it is 0 instead, it
 * clears f10. Case 3, when f10 is 0x1F4, clears f05, calls func_8001F158, calls func_80031824 on
 * the records at f24..f30 and at +0x3C, func_800318D8 on the record at +0x38 and
 * func_8001EAE8(D_80119D14), then func_80101E2C(1). After the switch it sets mask 0x01 of state
 * when func_8001DE84() is nonzero. */
void func_801019B0(StgHdlRec *h) {
    StgRec *r = (StgRec *)h;
    s32 i;

    switch (r->f05) {
    case 0:
        if (D_80098A72 == 0) {
            Cd_enqueue_2(0, 1, 0);
            func_8003187C(PS1_P(u8, r->f24));
            func_8002EE90(0x7E, 0x80);
            r->state = 0x80;
            func_80017C30(7);
            Cd_enqueue_6(0x80);
            r->f05++;
        }
        break;
    case 1:
        if ((Cd_is_busy() == 0) && (D_80098A72 == 0)) {
            Cd_enqueue_4_id(0x20000010);
            r->f10 = 0;
            r->f05++;
        }
        break;
    case 2:
        if (func_8001D878() != 0) {
            if (r->f10 == 0x14) {
                for (i = 0; i < 4; i++) {
                    func_8001EAE8(D_80119D64 + i * 0x14);
                }
                func_8001EAE8(D_80119D3C);
                func_8001EAE8(D_80119D3C + 0x8C);
                r->state &= 1;
                r->f05++;
            }
        } else {
            r->f10 = 0;
        }
        break;
    case 3:
        if (r->f10 == 0x1F4) {
            r->f05 = 0;
            func_8001F158();
            for (i = 0; i < 4; i++) {
                func_80031824(PS1_P(u8, *(u32 *)((u8 *)r + 0x24 + i * 4))); /* PS1-layout */
            }
            func_80031824(PS1_P(u8, *(u32 *)&r->f38.z)); /* PS1-layout */
            func_800318D8(PS1_P(u8, *(u32 *)&r->f38.x)); /* PS1-layout */
            func_8001EAE8(D_80119D14);
            func_80101E2C(1);
        }
        break;
    }
    if (func_8001DE84() != 0) {
        r->state |= 1;
    }
}

/* Switch on f10. At 0x96 it clears f0D of the record at f24; at 0xB4 it calls
 * func_8001EAE8(D_80119D28). */
void func_80101BD0(StgHdlRec *h) {
    StgRec *rec = (StgRec *)h;
    switch (rec->f10) {
    case 0x96:
        PS1_P(StgRec, rec->f24)->f0D = 0;
        return;
    case 0xB4:
        func_8001EAE8(D_80119D28);
        return;
    }
}

/* When f10 is 0, increments f0D of the record whose address f24 holds. */
void func_80101C24(StgHdlRec *h) {
    StgRec *rec = (StgRec *)h;
    StgRec *child;

    if (rec->f10 == 0) {
        child = PS1_P(StgRec, rec->f24);
        child->f0D = child->f0D + 1;
    }
}

/* When f10 is 0, calls func_8003187C on the records at f24 and f28, func_8001EAE8 on D_80119D3C +
 * 0x28, D_80119D3C and D_80119D3C + 0x8C, then func_80101E2C(5). */
void func_80101C54(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0) {
        func_8003187C(PS1_P(u8, ((StgRec *)h)->f24));
        func_8003187C(PS1_P(u8, ((StgRec *)h)->f28));
        func_8001EAE8(D_80119D3C + 0x28);
        func_8001EAE8(D_80119D3C);
        func_8001EAE8(D_80119D3C + 0x8C);
        func_80101E2C(5);
    }
}


/* When f10 is 0, calls func_80031824 on the record at the word at +0x3C, func_800318D8 on the
 * record at +0x38, func_80031824 on the f24 record, func_8001EAE8 on D_80119D14 and D_80119D14 +
 * 0x14, then func_80101E2C(1). */
void func_80101CC8(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0) {
        func_80031824(PS1_P(u8, *(u32 *)&((StgRec *)h)->f38.z)); /* PS1-layout */
        func_800318D8(PS1_P(u8, *(u32 *)&((StgRec *)h)->f38.x)); /* PS1-layout */
        func_80031824(PS1_P(u8, ((StgRec *)h)->f24));
        func_8001EAE8(D_80119D14);
        func_8001EAE8(D_80119D14 + 0x14);
        func_80101E2C(1);
    }
}

/* When f10 is 0, sets f09 of the f24 record to 7 and increments its f0D. When f10 is 0x1E, clears
 * f0D of the f28 record. */
void func_80101D40(StgHdlRec *h) {
    StgRec *child;

    if (((StgRec *)h)->f10 == 0) {
        PS1_P(StgRec, ((StgRec *)h)->f24)->f09 = 7;
        child = PS1_P(StgRec, ((StgRec *)h)->f24);
        child->f0D = child->f0D + 1;
    }
    if (((StgRec *)h)->f10 == 0x1E) {
        PS1_P(StgRec, ((StgRec *)h)->f28)->f0D = 0;
    }
}


/* When f10 is 0, calls func_8003187C on the records at f24 and f28, func_8001EAE8 on D_80119D3C
 * and D_80119D3C + 0x8C and on five entries starting at D_80119D3C + 0x28 in steps of 0x14, then
 * func_80101E2C(5). */
void func_80101D98(StgHdlRec *h) {
    StgRec *rec = (StgRec *)h;
    s32 i;
    u8 *base;
    u8 *p;

    if (rec->f10 == 0) {
        i = 0;
        func_8003187C(PS1_P(u8, rec->f24));
        base = D_80119D3C;
        func_8003187C(PS1_P(u8, rec->f28));
        p = base + 0x28;
        func_8001EAE8(base);
        func_8001EAE8(base + 0x8C);
        do {
            func_8001EAE8(p);
            i++;
            p += 0x14;
        } while (i < 5);
        func_80101E2C(5);
    }
}

extern s16 D_800C3560;
extern s16 D_800C3562;
extern s16 D_800C3564;
extern s16 D_800C356A;
extern s8 D_800C356C;
extern s8 D_800C356D;
extern u8 D_800C3570;
extern u8 D_800C3571;

/* Stores constants into the D_800C3560 to D_800C3571 globals: 0xB into D_800C356E, -1 into
 * D_800C356C, entry into D_800C356F, 0xFF into D_800C3570 and D_800C3571, and 0 into D_800C356D,
 * D_800C3560, D_800C3562, D_800C3564 and D_800C356A. */
void func_80101E2C(s8 entry) {
    D_800C356E = 0xB;
    D_800C356C = -1;
    D_800C356F = entry;
    D_800C356D = 0;
    D_800C3560 = 0;
    D_800C3562 = 0;
    D_800C3564 = 0;
    D_800C356A = 0;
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
/* Takes the next primitive slot from the pointer at scratchpad +0x70, makes it a full-screen
 * (0x140 by 0xF0 at 0, 0) TILE coloured r, g, b with the mask 0x02 set in its code byte, then
 * makes a DR_MODE packet from (t << 5) | 0xF in the 0x28 bytes after it, and links both into the
 * ordering table of D_80098934[0] with addPrim. */
void func_80101E90(u8 r, u8 g, u8 b, u16 t) {
    u32 *prim_ptr = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
    TILE *tile = PS1_P(TILE, *prim_ptr);
    DR_MODE *dm; /* PS1-layout: the tile's slot is 0x28 bytes, the packet follows it */
    u32 *ot;
    setlen(tile, 3);
    setcode(tile, 0x60);
    tile->y0 = 0;
    tile->x0 = 0;
    tile->w = 0x140;
    tile->h = 0xF0;
    tile->r0 = r;
    tile->g0 = g;
    tile->b0 = b;
    setcode(tile, getcode(tile) | 2);
    dm = PS1_P(DR_MODE, *prim_ptr + 0x28);
    *prim_ptr = PS1_A(dm);
    SetDrawMode(dm, 0, 0, ((u32)t << 5) | 0xF, NULL);
    *prim_ptr += 0x28;
    ot = &PS1_P(StgDB, D_80098934[0])->ot;
    addPrim(ot, tile);
    addPrim(ot, dm);
}

extern SVECTOR D_8011A2D0[]; /* 8-byte entries (x, y, z, pad) */

void func_80101FB4(StgRec *rec) {
    u16 tab[8][4] = {
        { -0xB8, -0x64, -0x1F4, 0x0 },
        { 0x64, -0x2BC, 0xC8, 0x0 },
        { 0xDC, -0x78, -0xA, 0x0 },
        { -0xB4, -0xC8, 0xFA, 0x0 },
        { 0x82, -0x96, -0x12C, 0x0 },
        { -0xDC, -0x1A4, -0xDC, 0x0 },
        { -0xC8, -0x190, -0x12C, 0x0 },
        { -0x29, -0x320, 0x78, 0x0 },
    };
    StgFx *fx;

    switch (rec->f10) {
    case 0x14:
    case 0x1C:
    case 0x24:
    case 0x28:
    case 0x30:
    case 0x38:
    case 0x3C:
    case 0x44:
    case 0x4C:
        fx = (StgFx *)func_80031618();
        if (fx != NULL) {
            fx->kind = 5;
            fx->f2 = 0x80;
            fx->f3 = 0x41;
            *((u8 *)fx + 4) = 0; /* PS1-layout: the unnamed byte at 0x04 */
            fx->f0C = 0;
            fx->f0D = 3;
            fx->f38.x = D_8011A2D0[rec->f10 / 20 - 1].vx + (rand() & 0x1F);
            fx->f38.y = D_8011A2D0[rec->f10 / 20 - 1].vy + (rand() & 0x1F);
            fx->f38.z = D_8011A2D0[rec->f10 / 20 - 1].vz - 0x1F;
        }
        /* fallthrough */
    case 0xA:
    case 0x1E:
    case 0x34:
    case 0x46:
    case 0x50:
    case 0x58:
        fx = (StgFx *)func_80031618();
        if (fx != NULL) {
            fx->kind = 5;
            fx->f2 = 0x80;
            *((u8 *)fx + 4) = 0; /* PS1-layout: the unnamed byte at 0x04 */
            fx->f3 = 0x40;
            fx->f0C = 0;
            fx->f0D = 0;
            fx->f38.x = tab[rand() & 7][0];
            fx->f38.y = tab[rand() & 7][1];
            fx->f38.z = tab[rand() & 7][2];
        }
        break;
    }
}

extern u32 D_8011A2E8[];

/* Runs the handler of a stage record: calls the function that the table D_8011A2E8 holds at the record's byte f04 (offset 0x04), with the record as its argument. */
void func_80102234(StgRec *obj) {
    PS1_FN(StgFn, D_8011A2E8[obj->f04])(obj);
}

extern u8 D_800B51B9;
extern s16 D_8012034C;
extern u8 D_8011A2F8[];
extern u8 D_8011A30C[];
extern u8 D_8011A394[];
extern u8 D_8011A3C4[];
extern u8 D_8011A410[];

/* Switch on f05. Case 0 waits for func_80042238(player) to be nonzero, then sets the player kind
 * to 3, f09 to 0, clears mask 0x02 of its f00, increments f05 and sets D_8012034C to 0x190. Case 1
 * calls func_8002EE90(0x56, 0x80), func_8001EAE8(D_8011A2F8) (clearing mask 0x20 of byte 6 of the
 * result) and Cd_enqueue_4_id(0x20010008), then increments f05. Case 2 calls func_8001E6C0(0, 0,
 * 0), clears the word at +0x0C, points D_800BC7F0 and fA4 at D_8011A3C4 and D_8011A410, calls
 * func_80017C30(2), func_8001EC0C and func_8001F070, increments f05 and runs on into case 3. Case
 * 3 calls func_8001EC0C and func_8001F070 and, when D_80098A72 is 0, points D_800BC7F0 and fA4 at
 * D_8011A30C and D_8011A394, clears f05, f06 and f07 and increments f04. */
void func_80102270(StgRec *r) {
    PL_WORK *pl;
    u8 *obj;

    pl = (PL_WORK *)D_800B51B0;
    switch (r->f05) {
    case 0:
        if (func_80042238((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            pl->f00 &= 0xFD;
            r->f05++;
            D_8012034C = 0x190;
        }
        break;
    case 1:
        func_8002EE90(0x56, 0x80);
        obj = func_8001EAE8(D_8011A2F8);
        obj[6] &= 0xDF; /* PS1-layout */
        Cd_enqueue_4_id(0x20010008);
        r->f05++;
        break;
    case 2:
        func_8001E6C0(0, 0, 0);
        *(u32 *)((u8 *)r + 0x0C) = 0; /* PS1-layout */
        D_800BC7F0 = PS1_A(D_8011A3C4);
        ((StgHdlRec *)r)->fA4 = PS1_A(D_8011A410); /* PS1-layout */
        func_80017C30(2);
        func_8001EC0C();
        func_8001F070();
        r->f05++;
        /* fallthrough */
    case 3:
        func_8001EC0C();
        func_8001F070();
        if (D_80098A72 == 0) {
            D_800BC7F0 = PS1_A(D_8011A30C);
            ((StgHdlRec *)r)->fA4 = PS1_A(D_8011A394); /* PS1-layout */
            r->f05 = 0;
            r->f06 = 0;
            r->f07 = 0;
            r->f04++;
        }
        break;
    }
}

/* When f08 is not 0xFF, calls the handler at index 1 of the table whose address fA4 holds; then,
 * when func_8001DE84() is nonzero and mask 0x80 of state is clear, sets mask 0x01 of state, calls
 * func_80017C30(0xA), clears f05 and increments f04. When f08 is 0xFF it clears f05 and adds 2 to
 * f04. Both paths end with func_8001EC0C and func_8001F070. */
void func_80102430(StgRec *r) {
    if (r->f08 != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, ((StgHdlRec *)r)->fA4)[1])((StgHdlRec *)r);
        if (func_8001DE84() != 0 && !(r->state & 0x80)) {
            r->state = r->state | 1;
            func_80017C30(0xA);
            r->f05 = 0;
            r->f04 = r->f04 + 1;
        }
    } else {
        r->f05 = 0;
        r->f04 = r->f04 + 2;
    }
    func_8001EC0C();
    func_8001F070();
}

void func_8001EC0C(void);
void func_8001F070(void);

/* When f08 is not 0xFF, calls the handler at index 1 of the table whose address fA4 holds. When
 * D_80098A72 is 0, increments the byte at +4. Always ends with func_8001EC0C and func_8001F070. */
void func_801024DC(StgRec *h) {
    if (((StgHdlRec *)h)->f08 != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, ((StgHdlRec *)h)->fA4)[1])((StgHdlRec *)h);
    }
    if (D_80098A72 == 0) {
        ((StgHdlRec *)h)->pad0[4] = (u8) (((StgHdlRec *)h)->pad0[4] + 1);
    }
    func_8001EC0C();
    func_8001F070();
}

/* Switch on f05. Case 0 increments f05. Case 1, only when D_80098A72 is 0, calls
 * func_8002EE90(0x56, 0x80), func_8003697C() (only when mask 0x01 of state is set), func_8001F158,
 * func_80042314(player), sets D_800A395C to 1, calls func_80039820 and Cd_enqueue_2(0, 1, 0), then
 * increments f05. Case 2 stores constants into the D_800C3560 to D_800C3571 globals, clears the
 * player f76 and D_800C1B93, sets mask 0x03 of the player f00, calls func_8001DCD0(0x1F) and
 * clears f00 of the record. */
void func_8010255C(StgRec *r) {
    PL_WORK *pl;

    switch (r->f05) {
    case 0:
        r->f05 = r->f05 + 1;
        return;
    case 1:
        if (D_80098A72 == 0) {
            func_8002EE90(0x56, 0x80);
            if (r->state & 1) {
                func_8003697C();
            }
            func_8001F158();
            func_80042314(D_800B51B0);
            D_800A395C = 1;
            func_80039820();
            Cd_enqueue_2(0, 1, 0);
            r->f05 = r->f05 + 1;
            return;
        }
        return;
    case 2:
        /* the store of 2 comes first in the source: cc1 then loads the constant first, as the original does */
        D_800C356C = 2;
        D_800C356E = 0xD;
        D_800C3560 = 0x708;
        D_800C3562 = -0x81;
        D_800C356F = 0;
        D_800C3564 = -0x28;
        D_800C356A = 0;
        D_800C356D = 0;
        D_800C3571 = 0xFF;
        D_800C3570 = 2;
        ((PL_WORK *)D_800B51B0)->f76 = 0;
        D_800C1B93[0] = 0;
        pl = (PL_WORK *)D_800B51B0;
        pl->f00 |= 3;
        func_8001DCD0(0x1F);
        r->f00 = 0;
        break;
    }
}

/* Calls func_8001F158. */
void func_801026E4(StgHdlRec *handler) {
    func_8001F158();
}


/* Switch on f06. Case 0, while D_8012034C is above 0xC8, subtracts 8 from it; once it is at most
 * 0xC8, increments f06 when f10 is 0x74 or more. Case 1 adds 0x10 to D_8012034C while it is below
 * 0x3C0. Then rotates (D_8012034C, 0, 0) about y by f56 of the record whose address f24 holds with
 * Offset_rotate_y, converts the result with func_80030150 and adds its x and z to that record's
 * pos. */
void func_80102704(StgHdlRec *h) {
    StgRec *rec = (StgRec *)h;
    s32 offset[4];
    StgPosArr delta;
    StgRec *o;

    o = PS1_P(StgRec, rec->f24);
    switch (rec->f06) {
    case 0:
        if (D_8012034C < 0xC9) {
            if (rec->f10 >= 0x74) {
                rec->f06 = rec->f06 + 1;
            }
        } else {
            D_8012034C = D_8012034C - 8;
        }
        break;
    case 1:
        if (D_8012034C < 0x3C0) {
            D_8012034C = D_8012034C + 0x10;
        }
        break;
    }
    Offset_rotate_y(offset, o->f56, D_8012034C, 0, 0);
    func_80030150(offset, delta.values);
    o->pos.x = o->pos.x + delta.point.x;
    o->pos.z = o->pos.z + delta.point.z;
}

/* Switch on f06. Cases 0 and 1 increment f06; case 2 calls func_80017C30(0xA) and increments f06;
 * case 3 calls func_8001F158 when D_80098A72 is 0. Then rotates (D_8012034C, 0, 0) about y by f56
 * of the record whose address f24 holds with Offset_rotate_y, converts it with func_80030150 and
 * adds its x and z to that record's pos. */
void func_801027F4(StgHdlRec *h) {
    s32 offset[4];
    StgPosArr delta;
    StgRec *o;

    o = PS1_P(StgRec, ((StgRec *)h)->f24);
    switch (((StgRec *)h)->f06) {
    case 0:
    case 1:
        ((StgRec *)h)->f06 = ((StgRec *)h)->f06 + 1;
        break;
    case 2:
        func_80017C30(0xA);
        ((StgRec *)h)->f06 = ((StgRec *)h)->f06 + 1;
        break;
    case 3:
        if (D_80098A72 == 0) {
            func_8001F158();
        }
        break;
    }
    Offset_rotate_y(offset, o->f56, D_8012034C, 0, 0);
    func_80030150(offset, delta.values);
    o->pos.x = o->pos.x + delta.point.x;
    o->pos.z = o->pos.z + delta.point.z;
}

void func_80032488(void *rec);
void func_80102DD8(void *, void *);
extern u32 D_8011A420[];

/* Calls the handler D_8011A420[f09] with the record, calls func_80032488 on it when f0D is 0, then
 * calls func_80102DD8 with the record and the address at +0x4E0.
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across calls only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit cf9cbcda5 is the equivalence proof. */
#ifdef NON_MATCHING
void func_801028E8(ObjHdr *h) {
    /* device: early address held across calls (D7), refused */
    u8 *p = (u8 *)(StgRec *)h + 0x4E0;

    PS1_FN(StgFn, D_8011A420[((StgRec *)h)->f09])((StgRec *)h);
    if (((StgRec *)h)->f0D == 0) {
        func_80032488((StgRec *)h);
    }
    func_80102DD8((StgRec *)h, p);
}
#else
INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text_80101270", func_801028E8);
#endif

/* Writes f158, f15C and f15E (one word store), sets bit 1 of f00, calls func_8002F9C4, then switches on D_800C4C50 (0, 3 or 5): starts animation
 * 8, 0xA or 0xB (func_800322A8), calls func_80102D90 with 3, 4 or 7 and sets f09 to 1, 3 or 4. Cases 3 and 5 also place the object at
 * (0x104, 0x14, 0xD2). Sets the state to 0 and advances f0D. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with a word view that reads past its field (extentlint) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest).
 * The +0x15C word is now STG_SET_SCALEZ_COLOUR (2026-11-08); it stays FUNCTIONAL: the PS1 build keeps the address of f4E0 in a saved
 * register across calls (D7, refused) and the StgMove casts read pos through a second view. */
void func_8010295C(StgRec *rec) {
    u8 *sub_rec;

    rec->f158 = 0x02000200;
    STG_SET_SCALEZ_COLOUR(rec, 0x200, 0x4210);
    rec->f00 |= 2;
    func_8002F9C4((u8 *)rec, (u8 *)rec + 3); /* PS1-layout */
    sub_rec = rec->f4E0;
    switch (D_800C4C50) {
    case 0:
        func_800322A8((u8 *)rec, 8, 0);
        func_80102D90((u8 *)rec, sub_rec, 3);
        rec->f09 = 1;
        break;
    case 3:
        func_800322A8((u8 *)rec, 0xA, 0);
        func_80102D90((u8 *)rec, sub_rec, 4);
        ((StgMove *)rec)->pos.x = 0x104;
        ((StgMove *)rec)->pos.y = 0x14;
        ((StgMove *)rec)->pos.z = 0xD2;
        rec->f09 = 3;
        break;
    case 5:
        func_800322A8((u8 *)rec, 0xB, 0);
        func_80102D90((u8 *)rec, sub_rec, 7);
        ((StgMove *)rec)->pos.x = 0x104;
        ((StgMove *)rec)->pos.y = 0x14;
        ((StgMove *)rec)->pos.z = 0xD2;
        rec->f09 = 4;
        break;
    }
    rec->state = 0;
    rec->f0D = (rec->f0D + 1);
}
#else
INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text_80101270", func_8010295C);
#endif

extern s32 D_800C4C58;

/* When state is 0, calls func_800322A8(rec, 8, 0) and func_80102D90(rec, sub, 3) (sub is the block
 * at +0x4E0) and increments state. Then, when D_800C4C58 is 0x1E, calls func_80102D90(rec, sub,
 * 0).
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 05a730352 is the equivalence proof. */
#ifdef NON_MATCHING
void func_80102AA8(StgRec *arg0) {
    /* device: early address held across calls (D7), refused */
    u8 *temp_s1;

    temp_s1 = (u8 *)arg0 + 0x4E0;
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 8, 0);
        func_80102D90(arg0, temp_s1, 3);
        arg0->state += 1;
    }
    if (D_800C4C58 == 0x1E) {
        func_80102D90(arg0, temp_s1, 0);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text_80101270", func_80102AA8);
#endif

extern s32 D_800C4C58;

/* When state is 0, calls func_800322A8(rec, 9, 0) and func_80102D90(rec, sub, 1) (sub is the block
 * at +0x4E0) and increments state. Then calls func_80102D90 with 2 when D_800C4C58 is 0x19 and
 * with 5 when it is 0x91.
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 05a730352 is the equivalence proof. */
#ifdef NON_MATCHING
void func_80102B30(StgRec *arg0) {
    /* device: early address held across calls (D7), refused */
    u8 *temp_s1;

    temp_s1 = (u8 *)arg0 + 0x4E0;
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 9, 0);
        func_80102D90(arg0, temp_s1, 1);
        arg0->state = (u8) (arg0->state + 1);
    }
    if (D_800C4C58 == 0x19) {
        func_80102D90(arg0, temp_s1, 2);
    }
    if (D_800C4C58 == 0x91) {
        func_80102D90(arg0, temp_s1, 5);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text_80101270", func_80102B30);
#endif

/* When state is 0, calls func_800322A8(rec, 0xA, 0) and increments state. Then switches on
 * D_800C4C58. At 1 it calls func_80102D90(rec, sub, 4) and clears f0D; at 0x55 it calls the same
 * with 4; at 0x48 and 0xAA it calls it with 6 (sub is the block at +0x4E0).
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 05a730352 is the equivalence proof. */
#ifdef NON_MATCHING
void func_80102BDC(StgRec *arg0) {
    /* device: early address held across calls (D7), refused */
    u8 *p = (u8 *)arg0 + 0x4E0;

    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0xA, 0);
        arg0->state += 1;
    }
    switch (D_800C4C58) {
    case 0x1:
        func_80102D90(arg0, p, 4);
        arg0->f0D = 0;
        return;
    case 0x55:
        func_80102D90(arg0, p, 4);
        return;
    case 0x48:
    case 0xAA:
        func_80102D90(arg0, p, 6);
        return;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text_80101270", func_80102BDC);
#endif

extern u8 D_800C4C51;

/* When state is 0, calls func_800322A8(rec, 0xB, 0) and func_80102D90(rec, sub, 7) (sub is the
 * block at +0x4E0) and increments state. Then, only when the byte D_800C4C51 is 1, switches on
 * D_800C4C58. At 0x20 it calls func_80102D90 with 8; at 0x12C and 0x15E it calls it with 9.
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 05a730352 is the equivalence proof. */
#ifdef NON_MATCHING
void func_80102CB4(StgRec *arg0) {
    /* device: early address held across calls (D7), refused */
    u8 *p = (u8 *)arg0 + 0x4E0;

    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0xB, 0);
        func_80102D90(arg0, p, 7);
        arg0->state += 1;
    }
    if (D_800C4C51 == 1) {
        switch (D_800C4C58) {
        case 0x20:
            func_80102D90(arg0, p, 8);
            break;
        case 0x12C:
        case 0x15E:
            func_80102D90(arg0, p, 9);
            break;
        }
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text_80101270", func_80102CB4);
#endif

extern u32 D_8011A520[];
extern u32 D_8011A548[];

/* Clears the halfwords at +0x4, +0x0, +0xA and +0x6 of table_state, sets the halfwords at +0x8 and +0x2
 * to -1, and stores D_8011A520[index] into the word at +0xC and D_8011A548[index] into the word at
 * +0x10. */
void func_80102D90(void *unused, u8 *table_state, s32 index) {
    /* PS1-layout: halfwords at +0x0..+0xA, words at +0xC and +0x10 */
    *(s16 *)(table_state + 0x4) = 0;
    *(s16 *)(table_state + 0x0) = 0;
    *(s16 *)(table_state + 0xA) = 0;
    *(s16 *)(table_state + 0x6) = 0;
    *(s16 *)(table_state + 0x8) = -1;
    *(s16 *)(table_state + 0x2) = -1;
    *(u32 *)(table_state + 0xC) = D_8011A520[index];
    *(u32 *)(table_state + 0x10) = D_8011A548[index];
}

void func_8002D320(u32, u32, s32);
s32 func_8002D404(u32, s32, s32, u32);

/* Advances two halfword scripts held in the block arg1. For each one, when the entry after the
 * current index is not 0x3FFF, the index is reset to 0 if that entry is 0x7FFF, else incremented.
 * The current entry is then stored (f00 from the script at f0C indexed by f04, f06 from the script
 * at f10 indexed by f0A) and, when it differs from the previous value (f02, f08), calls
 * func_8002D320(rec f88, 0x10000F (0x120011 for the second), func_8002D404(entry, 0x33, 0x37, 5));
 * f02 and f08 are then updated. */
void func_80102DD8(void *arg0, void *arg1) {
    StgTabRec *t = (StgTabRec *)arg1;
    u16 val;

    if (*(s16 *)(PS1_P(u8, (u32)t->f0C) + t->f04 * 2 + 2) != 0x3FFF) {
        if (*(s16 *)(PS1_P(u8, (u32)t->f0C) + t->f04 * 2 + 2) == 0x7FFF) {
            t->f04 = 0;
        } else {
            t->f04 = t->f04 + 1;
        }
    }
    val = *(u16 *)(PS1_P(u8, (u32)t->f0C) + t->f04 * 2);
    t->f00 = val;
    if ((s16)val != t->f02) {
        func_8002D320(((StgRec *)arg0)->f88, 0x10000F, func_8002D404((s16)val, 0x33, 0x37, 5));
    }
    t->f02 = (s16)t->f00;

    if (*(s16 *)(PS1_P(u8, (u32)t->f10) + t->f0A * 2 + 2) != 0x3FFF) {
        if (*(s16 *)(PS1_P(u8, (u32)t->f10) + t->f0A * 2 + 2) == 0x7FFF) {
            t->f0A = 0;
        } else {
            t->f0A = t->f0A + 1;
        }
    }
    val = *(u16 *)(PS1_P(u8, (u32)t->f10) + t->f0A * 2);
    t->f06 = val;
    if ((s16)val != t->f08) {
        func_8002D320(((StgRec *)arg0)->f88, 0x120011, func_8002D404((s16)val, 0x33, 0x37, 5));
    }
    t->f08 = (s16)t->f06;
}

void func_80032488(void *rec);
void func_80103410(void *arg0, void *arg1);
extern u32 D_8011A570[];

/* Calls the handler D_8011A570[f09] with the record, calls func_80032488 on it when f0D is 0, then
 * calls func_80103410 with the record and the address at +0x4E0.
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across calls only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit cf9cbcda5 is the equivalence proof. */
#ifdef NON_MATCHING
void func_80102F24(ObjHdr *h) {
    /* device: early address held across calls (D7), refused */
    u8 *p = (u8 *)(StgRec *)h + 0x4E0;

    PS1_FN(StgFn, D_8011A570[((StgRec *)h)->f09])((StgRec *)h);
    if (((StgRec *)h)->f0D == 0) {
        func_80032488((StgRec *)h);
    }
    func_80103410((StgRec *)h, p);
}
#else
INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text_80101270", func_80102F24);
#endif

/* Writes 0x02000200 into f158 and 0x42100200 into the word at +0x15C, sets mask 0x02 of f00, calls
 * func_8002F9C4(rec, NULL), func_800322A8(rec, 1, 0) and func_801033C8(rec, rec + 0x4E0, 0), then
 * sets f09 to 1, state to 0 and increments f0D. */
#ifdef NON_MATCHING
void func_80102F98(StgRec *arg0) {
    arg0->f158 = 0x02000200;
    /* device: cast word store at +0x15C, refused 2026-11-04 */
    *(u32 *)((u8 *)arg0 + 0x15C) /* PS1-layout */ = 0x42100200;
    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, NULL);
    func_800322A8((u8 *)arg0, 1, 0);
    func_801033C8(arg0, (u8 *)arg0 + 0x4E0, 0);
    arg0->f09 = 1;
    arg0->state = 0;
    arg0->f0D = arg0->f0D + 1;
}
#else
INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text_80101270", func_80102F98);
#endif

extern s32 D_800C4C58;

/* When state is 0, calls func_800322A8(rec, 1, 0) and increments state. Then switches on
 * D_800C4C58. At 0x28 it calls func_801033C8(rec, sub, 1); at 0x41 it calls it with 0 (sub is the
 * block at +0x4E0).
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 335a0e248 is the equivalence proof. */
#ifdef NON_MATCHING
void func_80103020(StgRec *rec) {
    /* device: early address held across calls (D7), refused */
    u8 *tab = rec->f4E0;

    if (rec->state == 0) {
        func_800322A8((u8 *)rec, 1, 0);
        rec->state++;
    }
    switch (D_800C4C58) {
    case 0x28:
        func_801033C8((u8 *)rec, tab, 1);
        break;
    case 0x41:
        func_801033C8((u8 *)rec, tab, 0);
        break;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text_80101270", func_80103020);
#endif

/* Writes 0x02000200 into f158 and 0x42100200 into the word at +0x15C, sets mask 0x02 of f00, calls
 * func_8002F9C4(rec, NULL), func_800322A8(rec, 2, 0) and func_801033C8(rec, rec + 0x4E0, 0xB),
 * then sets f09 to 3, state to 0 and increments f0D. */
#ifdef NON_MATCHING
void func_801030BC(StgRec *arg0) {
    arg0->f158 = 0x02000200;
    /* device: cast word store at +0x15C, refused 2026-11-04 */
    *(u32 *)((u8 *)arg0 + 0x15C) /* PS1-layout */ = 0x42100200;
    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, NULL);
    func_800322A8((u8 *)arg0, 2, 0);
    func_801033C8(arg0, (u8 *)arg0 + 0x4E0, 0xB);
    arg0->f09 = 3;
    arg0->state = 0;
    arg0->f0D = (u8) (arg0->f0D + 1);
}
#else
INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text_80101270", func_801030BC);
#endif

/* When state is 0, calls func_800322A8(rec, 2, 0) and func_801033C8(rec, sub, 2) (sub is the block
 * at +0x4E0) and increments state. Then switches on D_800C4C58. At 0x2D, 0x96 and 0xA it calls
 * func_801033C8 with 3; at 0xC0, 0x87 and 0x1E it calls it with 0xB.
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 335a0e248 is the equivalence proof. */
#ifdef NON_MATCHING
void func_80103144(StgRec *rec) {
    /* device: early address held across calls (D7), refused */
    u8 *table_state;

    table_state = rec->f4E0;
    if (rec->state == 0) {
        func_800322A8((u8 *)rec, 2, 0);
        func_801033C8(rec, table_state, 2);
        rec->state = rec->state + 1;
    }
    switch (D_800C4C58) {
    case 0x2D:
    case 0x96:
    case 0xA:
        func_801033C8(rec, table_state, 3);
        break;
    case 0xC0:
    case 0x87:
    case 0x1E:
        func_801033C8(rec, table_state, 0xB);
        break;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text_80101270", func_80103144);
#endif

/* Empty handler; its arguments are unused and it makes no calls.
 * The owning object is unidentified. */
void func_80103238(StgRec *unused) {}

/* When state is 0, calls func_800322A8(rec, 3, 0) and func_801033C8(rec, sub, 5) (sub is the block
 * at +0x4E0), clears f0D and increments state. Then switches on D_800C4C58 and calls func_801033C8
 * with 6 at 0x64, 7 at 0x91 and 0x50, 0xC at 0xD2 and 0x9B, 5 at 0x11D and 0xB4, 8 at 0x12C, 0xD
 * at 0x140, 0xE at 0x16D and 0xA at 0x190.
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 05a730352 is the equivalence proof. */
#ifdef NON_MATCHING
void func_80103240(StgRec *rec) {
    /* device: early address held across calls (D7), refused */
    u8 *table_state;

    table_state = (u8 *)rec + 0x4E0; /* PS1-layout: sub-record base at +0x4E0 */
    if (rec->state == 0) {
        func_800322A8((u8 *)rec, 3, 0);
        func_801033C8(rec, table_state, 5);
        rec->f0D = 0;
        rec->state = (u8) (rec->state + 1);
    }
    switch (D_800C4C58) {
    case 0x64:
        func_801033C8(rec, table_state, 6);
        break;
    case 0x91:
    case 0x50:
        func_801033C8(rec, table_state, 7);
        break;
    case 0xD2:
    case 0x9B:
        func_801033C8(rec, table_state, 0xC);
        break;
    case 0x11D:
    case 0xB4:
        func_801033C8(rec, table_state, 5);
        break;
    case 0x12C:
        func_801033C8(rec, table_state, 8);
        break;
    case 0x140:
        func_801033C8(rec, table_state, 0xD);
        break;
    case 0x16D:
        func_801033C8(rec, table_state, 0xE);
        break;
    case 0x190:
        func_801033C8(rec, table_state, 0xA);
        break;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text_80101270", func_80103240);
#endif

extern u32 D_8011A6E4[];
extern u32 D_8011A720[];

/* Clears the halfwords at +0x4, +0x0, +0xA and +0x6 of table_state, sets the halfwords at +0x8 and +0x2
 * to -1, and stores D_8011A6E4[index] into the word at +0xC and D_8011A720[index] into the word at
 * +0x10. */
void func_801033C8(void *unused, u8 *table_state, s32 index) {
    /* PS1-layout: halfwords at +0x0..+0xA, words at +0xC and +0x10 */
    *(s16 *)(table_state + 0x4) = 0;
    *(s16 *)(table_state + 0x0) = 0;
    *(s16 *)(table_state + 0xA) = 0;
    *(s16 *)(table_state + 0x6) = 0;
    *(s16 *)(table_state + 0x8) = -1;
    *(s16 *)(table_state + 0x2) = -1;
    *(u32 *)(table_state + 0xC) = D_8011A6E4[index];
    *(u32 *)(table_state + 0x10) = D_8011A720[index];
}

/* Advances two halfword scripts held in the block arg1. For each one, when the entry after the
 * current index is not 0x3FFF, the index is reset to 0 if that entry is 0x7FFF, else incremented.
 * The current entry is then stored (f00 from the script at f0C indexed by f04, f06 from the script
 * at f10 indexed by f0A) and, when it differs from the previous value (f02, f08), calls
 * func_8002D320(rec f88, 0x10000F (0x120011 for the second), func_8002D404(entry, 0x33, 0x37, 5));
 * f02 and f08 are then updated. */
void func_80103410(void *arg0, void *arg1) {
    StgTabRec *t = (StgTabRec *)arg1;
    u16 val;

    if (*(s16 *)(PS1_P(u8, (u32)t->f0C) + t->f04 * 2 + 2) != 0x3FFF) {
        if (*(s16 *)(PS1_P(u8, (u32)t->f0C) + t->f04 * 2 + 2) == 0x7FFF) {
            t->f04 = 0;
        } else {
            t->f04 = t->f04 + 1;
        }
    }
    val = *(u16 *)(PS1_P(u8, (u32)t->f0C) + t->f04 * 2);
    t->f00 = val;
    if ((s16)val != t->f02) {
        func_8002D320(((StgRec *)arg0)->f88, 0x10000F, func_8002D404((s16)val, 0x33, 0x37, 5));
    }
    t->f02 = (s16)t->f00;

    if (*(s16 *)(PS1_P(u8, (u32)t->f10) + t->f0A * 2 + 2) != 0x3FFF) {
        if (*(s16 *)(PS1_P(u8, (u32)t->f10) + t->f0A * 2 + 2) == 0x7FFF) {
            t->f0A = 0;
        } else {
            t->f0A = t->f0A + 1;
        }
    }
    val = *(u16 *)(PS1_P(u8, (u32)t->f10) + t->f0A * 2);
    t->f06 = val;
    if ((s16)val != t->f08) {
        func_8002D320(((StgRec *)arg0)->f88, 0x120011, func_8002D404((s16)val, 0x33, 0x37, 5));
    }
    t->f08 = (s16)t->f06;
}

void func_80103C10(void *, void *);
extern u32 D_8011A75C[];

/* Calls the handler D_8011A75C[f09] with the record, calls func_80032488 on it when f0D is 0, then
 * calls func_80103C10 with the record and the address at +0x4E0.
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across calls only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit cf9cbcda5 is the equivalence proof. */
#ifdef NON_MATCHING
void func_8010355C(ObjHdr *h) {
    /* device: early address held across calls (D7), refused */
    u8 *p = (u8 *)(StgRec *)h + 0x4E0;

    PS1_FN(StgFn, D_8011A75C[((StgRec *)h)->f09])((StgRec *)h);
    if (((StgRec *)h)->f0D == 0) {
        func_80032488((StgRec *)h);
    }
    func_80103C10((StgRec *)h, p);
}
#else
INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text_80101270", func_8010355C);
#endif

/* Writes 0x02000200 into f158, 0x200 into f15C and 0x4210 into f15E (one word store), sets mask 0x02 of f00, calls
 * func_8002F9C4(rec, NULL), then switches on D_800C4C50 (sub is the block at +0x4E0). Case 0 calls
 * func_800322A8(rec, 8, 0) and func_80103BC8(rec, sub, 1) and sets f09 to 1. Case 3 calls
 * func_800322A8(rec, 0xC, 0) and func_80103BC8 with 6, sets pos to (0xFF, 0, 0x190), calls
 * func_80032488 and sets f09 to 5. Case 5 does the same with animation 0xD and 8 and sets f09 to
 * 6. Afterwards it sets state to 0 and increments f0D.
 * FUNCTIONAL: the PS1 build keeps the address of f4E0 in a saved register across calls (D7, refused); the inline form `rec->f4E0`
 * with `rec->pos` gives 23 differing lines (324 vs 340 B, 2026-11-08). */
#ifdef NON_MATCHING
void func_801035D0(StgRec *rec) {
    /* device: early address held across calls (D7), refused */
    u8 *table_state;

    rec->f158 = 0x02000200;
    STG_SET_SCALEZ_COLOUR(rec, 0x200, 0x4210);
    rec->f00 |= 2;
    func_8002F9C4((u8 *)rec, NULL);
    table_state = rec->f4E0;
    switch (D_800C4C50) {
    case 0:
        func_800322A8((u8 *)rec, 8, 0);
        func_80103BC8(rec, table_state, 1);
        rec->f09 = 1;
        break;
    case 3:
        func_800322A8((u8 *)rec, 0xC, 0);
        func_80103BC8(rec, table_state, 6);
        ((StgMove *)rec)->pos.x = 0xFF;
        ((StgMove *)rec)->pos.y = 0;
        ((StgMove *)rec)->pos.z = 0x190;
        func_80032488(rec);
        rec->f09 = 5;
        break;
    case 5:
        func_800322A8((u8 *)rec, 0xD, 0);
        func_80103BC8(rec, table_state, 8);
        ((StgMove *)rec)->pos.x = 0xFF;
        ((StgMove *)rec)->pos.y = 0;
        ((StgMove *)rec)->pos.z = 0x190;
        func_80032488(rec);
        rec->f09 = 6;
        break;
    }
    rec->state = 0;
    rec->f0D = (u8) (rec->f0D + 1);
}
#else
INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text_80101270", func_801035D0);
#endif

/* When state is 0, calls func_800322A8(rec, 8, 0) and func_80103BC8(rec, sub, 1) (sub is the block
 * at +0x4E0) and increments state. Then, when D_800C4C58 is 0x1E, calls func_80103BC8(rec, sub,
 * 0).
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 05a730352 is the equivalence proof. */
#ifdef NON_MATCHING
void func_80103724(StgRec *arg0) {
    /* device: early address held across calls (D7), refused */
    void *temp_s1;

    temp_s1 = (u8 *)arg0 + 0x4E0;
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 8, 0);
        func_80103BC8(arg0, temp_s1, 1);
        arg0->state += 1;
    }
    if (D_800C4C58 == 0x1E) {
        func_80103BC8(arg0, temp_s1, 0);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text_80101270", func_80103724);
#endif

/* When state is 0, calls func_800322A8(rec, 9, 0) and func_80103BC8(rec, sub, 1) (sub is the block
 * at +0x4E0) and increments state. Then calls func_80103BC8 with 2 when D_800C4C58 is 0xA and with
 * 1 when it is 0x23.
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 335a0e248 is the equivalence proof. */
#ifdef NON_MATCHING
void func_801037AC(StgRec *r) {
    /* device: early address held across calls (D7), refused */
    u8 *sub = r->f4E0;

    if (r->state == 0) {
        func_800322A8((u8 *)r, 9, 0);
        func_80103BC8(r, sub, 1);
        r->state = r->state + 1;
    }
    if (D_800C4C58 == 0xA) {
        func_80103BC8(r, sub, 2);
    }
    if (D_800C4C58 == 0x23) {
        func_80103BC8(r, sub, 1);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text_80101270", func_801037AC);
#endif


/* When the state is 0: starts animation 0xA with func_800322A8, calls func_80103BC8 with 3 on the block at +0x4E0 and advances the
 * state. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_80103858(StgRec *rec) {
    u8 *p = (u8 *)rec + 0x4E0; /* PS1-layout */

    if (rec->state == 0) {
        func_800322A8((u8 *)rec, 0xA, 0);
        func_80103BC8(rec, p, 3);
        rec->state += 1;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text_80101270", func_80103858);
#endif

/* When state is 0, calls func_800322A8(rec, 0xB, 0) and increments state. Then calls func_80103BC8
 * on the block at +0x4E0 with 4 when D_800C4C58 is 7 and with 5 when it is 0x4B.
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 335a0e248 is the equivalence proof. */
#ifdef NON_MATCHING
void func_801038C0(StgRec *rec) {
    /* device: early address held across calls (D7), refused */
    u8 *tab = rec->f4E0;

    if (rec->state == 0) {
        func_800322A8((u8 *)rec, 0xB, 0);
        rec->state++;
    }
    if (D_800C4C58 == 7) {
        func_80103BC8((u8 *)rec, tab, 4);
    }
    if (D_800C4C58 == 0x4B) {
        func_80103BC8((u8 *)rec, tab, 5);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text_80101270", func_801038C0);
#endif

/* When state is 0, calls func_800322A8(rec, 0xC, 0) and func_80103BC8(rec, sub, 6) (sub is the
 * block at +0x4E0) and increments state. Then switches on D_800C4C58. At 0x8C and 5 it calls
 * func_80103BC8 with 7; at 0x80 it calls it with 6.
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 05a730352 is the equivalence proof. */
#ifdef NON_MATCHING
void func_8010395C(StgRec *rec) {
    /* device: early address held across calls (D7), refused */
    u8 *table_state;

    table_state = (u8 *)rec + 0x4E0; /* PS1-layout */
    if (rec->state == 0) {
        func_800322A8((u8 *)rec, 0xC, 0);
        func_80103BC8(rec, table_state, 6);
        rec->state += 1;
    }
    switch (D_800C4C58) {
    case 0x8C:
    case 5:
        func_80103BC8(rec, table_state, 7);
        break;
    case 0x80:
        func_80103BC8(rec, table_state, 6);
        break;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text_80101270", func_8010395C);
#endif

extern u8 D_800C4C51;

/* When state is 0, calls func_800322A8(rec, 0xD, 0) and func_80103BC8(rec, sub, 8) (sub is the
 * block at +0x4E0) and increments state. Then, only when the byte D_800C4C51 is 0, switches on
 * D_800C4C58 and calls func_80103BC8 with 0xB at 0x46 and 0x14; with 8 and f0D cleared at 0x32;
 * with 9 at 0x50; with 9 and f0D cleared at 0x10E; with 0xC at 0x172 and 0xF0; with 0xA and f0D
 * cleared at 0x190. At 0x11D and 0x39 it only increments f0D.
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 335a0e248 is the equivalence proof. */
#ifdef NON_MATCHING
void func_80103A1C(StgRec *rec) {
    /* device: early address held across calls (D7), refused */
    u8 *table_state;

    table_state = rec->f4E0;
    if (rec->state == 0) {
        func_800322A8((u8 *)rec, 0xD, 0);
        func_80103BC8(rec, table_state, 8);
        rec->state = (u8)(rec->state + 1);
    }
    if (D_800C4C51 == 0) {
        switch (D_800C4C58) {
        case 0x46:
        case 0x14:
            func_80103BC8(rec, table_state, 0xB);
            return;
        case 0x32:
            func_80103BC8(rec, table_state, 8);
            rec->f0D = 0;
            break;
        case 0x50:
            func_80103BC8(rec, table_state, 9);
            return;
        case 0x10E:
            func_80103BC8(rec, table_state, 9);
            rec->f0D = 0;
            break;
        case 0x11D:
        case 0x39:
            rec->f0D = (u8)(rec->f0D + 1);
            return;
        case 0x172:
        case 0xF0:
            func_80103BC8(rec, table_state, 0xC);
            return;
        case 0x190:
            func_80103BC8(rec, table_state, 0xA);
            rec->f0D = 0;
            break;
        }
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text_80101270", func_80103A1C);
#endif

/* Empty handler; its arguments are unused and it makes no calls.
 * The owning object is unidentified. */
void func_80103BC0(StgRec *unused) {}

extern s32 D_8011A8D0[];
extern s32 D_8011A904[];

/* Clears the halfwords 2, 0, 5 and 3 of arg1 (as an s16 array), sets halfwords 4 and 1 to -1, and
 * stores D_8011A8D0[arg2] into the word at +0xC and D_8011A904[arg2] into the word at +0x10. */
void func_80103BC8(void *arg0, u8 *arg1, s32 arg2) {
    s16 *h = (s16 *)arg1;

    h[2] = 0;
    h[0] = 0;
    h[5] = 0;
    h[3] = 0;
    h[4] = -1;
    h[1] = -1;
    *(s32 *)(arg1 + 0xC) = D_8011A8D0[arg2];
    *(s32 *)(arg1 + 0x10) = D_8011A904[arg2];
}

/* Advances two halfword scripts held in the block arg1. For each one, when the entry after the
 * current index is not 0x3FFF, the index is reset to 0 if that entry is 0x7FFF, else incremented.
 * The current entry is then stored (f00 from the script at f0C indexed by f04, f06 from the script
 * at f10 indexed by f0A) and, when it differs from the previous value (f02, f08), calls
 * func_8002D320(rec f88, 0x110010 (0x130012 for the second), func_8002D404(entry, 0x2A, 0x40, 6));
 * f02 and f08 are then updated. */
void func_80103C10(void *arg0, void *arg1) {
    StgTabRec *t = (StgTabRec *)arg1;
    u16 val;

    if (*(s16 *)(PS1_P(u8, (u32)t->f0C) + t->f04 * 2 + 2) != 0x3FFF) {
        if (*(s16 *)(PS1_P(u8, (u32)t->f0C) + t->f04 * 2 + 2) == 0x7FFF) {
            t->f04 = 0;
        } else {
            t->f04 = t->f04 + 1;
        }
    }
    val = *(u16 *)(PS1_P(u8, (u32)t->f0C) + t->f04 * 2);
    t->f00 = val;
    if ((s16)val != t->f02) {
        func_8002D320(((StgRec *)arg0)->f88, 0x110010, func_8002D404((s16)val, 0x2A, 0x40, 6));
    }
    t->f02 = (s16)t->f00;

    if (*(s16 *)(PS1_P(u8, (u32)t->f10) + t->f0A * 2 + 2) != 0x3FFF) {
        if (*(s16 *)(PS1_P(u8, (u32)t->f10) + t->f0A * 2 + 2) == 0x7FFF) {
            t->f0A = 0;
        } else {
            t->f0A = t->f0A + 1;
        }
    }
    val = *(u16 *)(PS1_P(u8, (u32)t->f10) + t->f0A * 2);
    t->f06 = val;
    if ((s16)val != t->f08) {
        func_8002D320(((StgRec *)arg0)->f88, 0x130012, func_8002D404((s16)val, 0x2A, 0x40, 6));
    }
    t->f08 = (s16)t->f06;
}
void func_8010444C(void *arg0, void *arg1);
extern u8 D_800C4C4F;
extern u32 D_8011A938[];

/* Calls the handler D_8011A938[f09] with the record and calls func_80032488 on it when f0D is 0.
 * Then, only when the byte D_800C4C4F is 0, calls func_8010444C with the record and the address at
 * +0x4E0.
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across calls only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit cf9cbcda5 is the equivalence proof. */
#ifdef NON_MATCHING
void func_80103D5C(ObjHdr *h) {
    u8 *temp_s1;

    /* device: early address held across calls (D7), refused */
    temp_s1 = (u8 *)(StgRec *)h + 0x4E0;
    PS1_FN(StgFn, D_8011A938[((StgRec *)h)->f09])((StgRec *)h);
    if (((StgRec *)h)->f0D == 0) {
        func_80032488((StgRec *)h);
    }
    if (D_800C4C4F == 0) {
        func_8010444C((StgRec *)h, temp_s1);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text_80101270", func_80103D5C);
#endif

/* Writes 0x02000200 into f158 and 0x42100200 into the word at +0x15C, sets mask 0x02 of f00, calls
 * func_8002F9C4(rec, NULL), func_800322A8(rec, 1, 0) and func_80104404(rec, rec + 0x4E0, 0), then
 * sets f09 to 1, state to 0 and increments f0D. */
#ifdef NON_MATCHING
void func_80103DE0(StgRec *arg0) {
    arg0->f158 = 0x02000200;
    /* device: cast word store at +0x15C, refused 2026-11-04 */
    *(u32 *)((u8 *)arg0 + 0x15C) /* PS1-layout */ = 0x42100200;
    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, NULL);
    func_800322A8((u8 *)arg0, 1, 0);
    func_80104404(arg0, (u8 *)arg0 + 0x4E0, 0);
    arg0->f09 = 1;
    arg0->state = 0;
    arg0->f0D = arg0->f0D + 1;
}
#else
INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text_80101270", func_80103DE0);
#endif

/* When state is 0, calls func_800322A8(rec, 1, 0) and func_80104404(rec, sub, 0) (sub is the block
 * at +0x4E0) and increments state. Then switches on D_800C4C58 and calls func_80104404 with 1 at
 * 0xAA and 0x50 and with 2 at 0x96 and 0x104.
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 05a730352 is the equivalence proof. */
#ifdef NON_MATCHING
void func_80103E68(StgRec *arg0) {
    /* device: early address held across calls (D7), refused */
    u8 *p = (u8 *)arg0 + 0x4E0;

    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 1, 0);
        func_80104404(arg0, p, 0);
        arg0->state += 1;
    }
    switch (D_800C4C58) {
    case 0xAA:
    case 0x50:
        func_80104404(arg0, p, 1);
        return;
    case 0x96:
    case 0x104:
        func_80104404(arg0, p, 2);
        return;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text_80101270", func_80103E68);
#endif

void func_80104404();

/* When state is 0, calls func_800322A8(rec, 2, 0) and func_80104404(rec, sub, 3) (sub is the block
 * at +0x4E0) and increments state. Then, when D_800C4C58 is 0x28, calls func_80104404(rec, sub,
 * 2).
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 05a730352 is the equivalence proof. */
#ifdef NON_MATCHING
void func_80103F3C(StgRec *arg0) {
    /* device: early address held across calls (D7), refused */
    void *temp_s1;

    temp_s1 = (u8 *)arg0 + 0x4E0;
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 2, 0);
        func_80104404(arg0, temp_s1, 3);
        arg0->state += 1;
    }
    if (D_800C4C58 == 0x28) {
        func_80104404(arg0, temp_s1, 2);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text_80101270", func_80103F3C);
#endif

void func_8002F9C4(u8 *arg0, u8 *arg1);

/* Writes 0x02000200 into f158 and 0x42100200 into the word at +0x15C, sets mask 0x02 of f00, calls
 * func_8002F9C4(rec, NULL) and func_800322A8(rec, 3, 0), then sets f09 to 4, state to 0 and
 * increments f0D. */
#ifdef NON_MATCHING
void func_80103FC4(StgRec *rec) {
    rec->f158 = 0x02000200;
    /* device: cast word store at +0x15C, refused 2026-11-04 */
    *(u32 *)((u8 *)rec + 0x15C) /* PS1-layout */ = 0x42100200;
    rec->f00 |= 2;
    func_8002F9C4((u8 *)rec, NULL);
    func_800322A8((u8 *)rec, 3, 0);
    rec->f09 = 4;
    rec->state = 0;
    rec->f0D = (u8) rec->f0D + 1;
}
#else
INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text_80101270", func_80103FC4);
#endif

/* When state is 0, calls func_800322A8(rec, 3, 0) and func_80104404(rec, sub, 4) (sub is the block
 * at +0x4E0), clears f0D and increments state. Then switches on D_800C4C58 and calls func_80104404
 * with 5 at 0x14 and with 4 at 0xC3.
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 05a730352 is the equivalence proof. */
#ifdef NON_MATCHING
void func_8010403C(StgRec *arg0) {
    /* device: early address held across calls (D7), refused */
    u8 *temp_s1;

    temp_s1 = (u8 *)arg0 + 0x4E0;
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 3, 0);
        func_80104404(arg0, temp_s1, 4);
        arg0->f0D = 0;
        arg0->state = (u8) (arg0->state + 1);
    }
    switch (D_800C4C58) {
    case 0x14:
        func_80104404(arg0, temp_s1, 5);
        return;
    case 0xC3:
        func_80104404(arg0, temp_s1, 4);
        return;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text_80101270", func_8010403C);
#endif

/* When state is 0, calls func_800322A8(rec, 4, 0) and func_80104404(rec, sub, 7) (sub is the block
 * at +0x4E0), clears f0D and increments state. Then switches on D_800C4C58 and calls func_80104404
 * with 6 at 0x19 and 0xAA and with 7 at 0x28.
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 05a730352 is the equivalence proof. */
#ifdef NON_MATCHING
void func_801040E8(StgRec *arg0) {
    /* device: early address held across calls (D7), refused */
    u8 *p = (u8 *)arg0 + 0x4E0;

    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 4, 0);
        func_80104404(arg0, p, 7);
        arg0->f0D = 0;
        arg0->state += 1;
    }
    switch (D_800C4C58) {
    case 0x19:
    case 0xAA:
        func_80104404(arg0, p, 6);
        return;
    case 0x28:
        func_80104404(arg0, p, 7);
        return;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text_80101270", func_801040E8);
#endif

/* When state is 0, calls func_800322A8(rec, 5, 0) and func_80104404(rec, sub, 8) (sub is the block
 * at +0x4E0), clears f0D and increments state. Then switches on D_800C4C58 and calls func_80104404
 * with 9 at 0xA and with 0xA at 0x4B.
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 05a730352 is the equivalence proof. */
#ifdef NON_MATCHING
void func_801041A8(StgRec *arg0) {
    /* device: early address held across calls (D7), refused */
    u8 *temp_s1;

    temp_s1 = (u8 *)arg0 + 0x4E0;
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 5, 0);
        func_80104404(arg0, temp_s1, 8);
        arg0->f0D = 0;
        arg0->state = (u8) (arg0->state + 1);
    }
    switch (D_800C4C58) {
    case 0xA:
        func_80104404(arg0, temp_s1, 9);
        return;
    case 0x4B:
        func_80104404(arg0, temp_s1, 0xA);
        return;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text_80101270", func_801041A8);
#endif

/* When state is 0, calls func_800322A8(rec, 6, 0) and func_80104404(rec, sub, 9) (sub is the block
 * at +0x4E0), clears f0D and increments state. Then, when D_800C4C58 is 0xDC, calls
 * func_80104404(rec, sub, 0xA).
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 05a730352 is the equivalence proof. */
#ifdef NON_MATCHING
void func_80104254(StgRec *arg0) {
    /* device: early address held across calls (D7), refused */
    void *temp_s1;

    temp_s1 = (u8 *)arg0 + 0x4E0;
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 6, 0);
        func_80104404(arg0, temp_s1, 9);
        arg0->f0D = 0;
        arg0->state += 1;
    }
    if (D_800C4C58 == 0xDC) {
        func_80104404(arg0, temp_s1, 0xA);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text_80101270", func_80104254);
#endif

/* When state is 0, calls func_800322A8(rec, 7, 0) and func_80104404(rec, sub, 9) (sub is the block
 * at +0x4E0), clears f0D and increments state. Then, when D_800C4C58 is 0x127, calls
 * func_80104404(rec, sub, 0xB).
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 05a730352 is the equivalence proof. */
#ifdef NON_MATCHING
void func_801042DC(StgRec *rec) {
    /* device: early address held across calls (D7), refused */
    u8 *p = (u8 *)rec + 0x4E0; /* PS1-layout: sub-record base at +0x4E0 */

    if (rec->state == 0) {
        func_800322A8((u8 *)rec, 7, 0);
        func_80104404(rec, p, 9);
        rec->f0D = 0;
        rec->state += 1;
    }
    if (D_800C4C58 == 0x127) {
        func_80104404(rec, p, 0xB);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text_80101270", func_801042DC);
#endif

void func_8002F9EC(u8 *, s32);

/* When the state is 0: writes constants into f158, f15C and f15E (one word store), sets bit 1 of f00, calls func_8002F9EC, starts animation 0,
 * calls func_80104404 with 0 on the block at +0x4E0 and advances f0D and the state. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_80104364(StgRec *rec) {
    u8 *p = (u8 *)rec + 0x4E0; /* PS1-layout */

    if (rec->state == 0) {
        rec->f158 = 0x02000200;
        STG_SET_SCALEZ_COLOUR(rec, 0x200, 0x4210);
        rec->f00 |= 2;
        func_8002F9EC((u8 *)rec, 0);
        func_800322A8((u8 *)rec, 0, 0);
        func_80104404(rec, p, 0);
        rec->f0D = (u8) (rec->f0D + 1);
        rec->state = (u8) (rec->state + 1);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text_80101270", func_80104364);
#endif

extern s32 D_8011AA90[];
extern s32 D_8011AAC0[];

/* Clears the halfwords 2, 0, 5 and 3 of arg1 (as an s16 array), sets halfwords 4 and 1 to -1, and
 * stores D_8011AA90[arg2] into the word at +0xC and D_8011AAC0[arg2] into the word at +0x10. */
void func_80104404(void *arg0, u8 *arg1, s32 arg2) {
    s16 *h = (s16 *)arg1;

    h[2] = 0;
    h[0] = 0;
    h[5] = 0;
    h[3] = 0;
    h[4] = -1;
    h[1] = -1;
    *(s32 *)(arg1 + 0xC) = D_8011AA90[arg2];
    *(s32 *)(arg1 + 0x10) = D_8011AAC0[arg2];
}

/* Advances two halfword scripts held in the block arg1. For each one, when the entry after the
 * current index is not 0x3FFF, the index is reset to 0 if that entry is 0x7FFF, else incremented.
 * The current entry is then stored (f00 from the script at f0C indexed by f04, f06 from the script
 * at f10 indexed by f0A) and, when it differs from the previous value (f02, f08), calls
 * func_8002D320(rec f88, 0x110010 (0x130012 for the second), func_8002D404(entry, 0x2A, 0x40, 6));
 * f02 and f08 are then updated. */
void func_8010444C(void *arg0, void *arg1) {
    StgTabRec *t = (StgTabRec *)arg1;
    u16 val;

    if (*(s16 *)(PS1_P(u8, (u32)t->f0C) + t->f04 * 2 + 2) != 0x3FFF) {
        if (*(s16 *)(PS1_P(u8, (u32)t->f0C) + t->f04 * 2 + 2) == 0x7FFF) {
            t->f04 = 0;
        } else {
            t->f04 = t->f04 + 1;
        }
    }
    val = *(u16 *)(PS1_P(u8, (u32)t->f0C) + t->f04 * 2);
    t->f00 = val;
    if ((s16)val != t->f02) {
        func_8002D320(((StgRec *)arg0)->f88, 0x110010, func_8002D404((s16)val, 0x2A, 0x40, 6));
    }
    t->f02 = (s16)t->f00;

    if (*(s16 *)(PS1_P(u8, (u32)t->f10) + t->f0A * 2 + 2) != 0x3FFF) {
        if (*(s16 *)(PS1_P(u8, (u32)t->f10) + t->f0A * 2 + 2) == 0x7FFF) {
            t->f0A = 0;
        } else {
            t->f0A = t->f0A + 1;
        }
    }
    val = *(u16 *)(PS1_P(u8, (u32)t->f10) + t->f0A * 2);
    t->f06 = val;
    if ((s16)val != t->f08) {
        func_8002D320(((StgRec *)arg0)->f88, 0x130012, func_8002D404((s16)val, 0x2A, 0x40, 6));
    }
    t->f08 = (s16)t->f06;
}

extern u32 D_8011AAF8[];

/* Per-frame step of a stage object (an outer ObjCall handler; kind not shown): runs the state handler D_8011AAF8[f08], then
 * clears the words at +0x464, +0x418, +0x398, +0x3AC, +0x3F0 and +0x404 (six per-part flags that other code sets during the
 * frame; not read yet). */
void func_80104598(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;

    PS1_FN(StgFn, D_8011AAF8[obj->f08])(obj);
    *(u32 *)((u8 *)obj + 0x464) = 0; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x418) = 0; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x398) = 0; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x3AC) = 0; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x3F0) = 0; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x404) = 0; /* PS1-layout */
}

void func_80036478(u8 *, u8, u32);
void func_801048FC(StgRec *);
extern u32 D_8009884C;
u8 *func_80031418(void);
extern u8 D_8011AAF0[];
extern u8 D_8011AB48[];

/* The spawn sequence at +0xBC of the sub-record (record +0x43C), run by func_80106278: the state byte, a byte its first state clears and the
 * countdown halfword of its last state. */
typedef struct {
    u8 f00;
    u8 step;
    u8 f02;
    u8 pad03[0x3];
    u16 wait;
} StgSpawnSeq;
PS1_LAYOUT(StgSpawnSeq, 0x8);

/* The sub-record at +0x380 of a stage record (PS1-layout, only the fields func_801045F8 sets): the flag halfword at +0, two arrays of two 0x14-byte entries at +0x18
 * and +0x70 (the init loop walks them with a cursor stepped by 0x14, so each step sees one entry of each array), the near-object address at +0x60, the descriptor
 * halfwords at +0xA0 and +0xA2, the linked object at +0xD0 and the table address at +0xE0. */
typedef struct {
    u16 f00;
    u8 pad02[0x2];
    s32 f04;
    s32 f08;
    s16 f0C;
    u8 f0E;
    u8 f0F;
    u8 pad10[0x8];
    s32 f18;
    s32 f1C;
    s16 f20;
    s16 f22;
    u8 pad24[0x24];
    StgPos fx_pos; /* +0x48: the emitter point, pos moved 0x1000 ahead (func_80106E4C) */
    StgPos32 fx_fix; /* +0x50: its fixed-point copy */
    u32 f60;
    s32 f64;
    u8 pad68[0x8];
    s32 f70;
    s32 f74;
    s16 f78;
    s16 f7A;
    u8 pad7C[0x1C];
    s32 f98;
    s32 f9C;
    u16 fA0;
    u16 fA2;
    s32 fA4;
    u8 padA8[0x4];
    s32 fAC;
    u8 padB0[0x4];
    s32 fB4;
    u8 padB8[0x4];
    StgSpawnSeq seq; /* +0xBC (record +0x43C): func_80106278's spawn sequence */
    u8 padC4[0x8];
    s32 fCC;
    u32 fD0;
    u8 padD4[0x4];
    s16 fD8;
    s16 fDA;
    s16 fx_timer; /* +0xDC (record +0x45C): func_80106E4C emits when 0, counts modulo 0x10 */
    u16 fDE;
    u32 fE0;
    s32 fE4;
    s32 fE8;
} StgSub380;
PS1_LAYOUT(StgSub380, 0xEC);

/* Initialiser of the record with the +0x380 sub-block: sets the 0x4210 brightness of f180[0..8], clears the motion fields, fills the
 * sub-block and its two 0x14-byte parts with shades from the descriptor D_8009884C[f02] (bytes 0xA, 0xB, 8, each << 5), then by f03
 * starts animation 0 (f08 = 3) or fAC (f08 = 1). Gets a position record from func_80031418 (none: func_8003187C); ends with
 * func_801048FC. */
#ifdef NON_MATCHING
void func_801045F8(StgRec *actor) {
    StgSub380 *sub;
    StgSub380 *part;
    u8 *rec;
    u8 *found;
    u16 old_b0; /* matching form: u16 (a u32 or s32 local: 1 differing line) */
    s32 i;
    s32 shade;
    s32 base_shade; /* matching form: a second local for the last descriptor halfword, so it gets its own register */

    sub = (StgSub380 *)((u8 *)actor + 0x380); /* PS1-layout */
    actor->f00 |= 2;
    actor->f06 |= 0x20;
    func_8002F9C4((u8 *)actor, NULL);
    actor->f158 = 0x02800280;
    STG_SET_SCALEZ_COLOUR(actor, 0x280, 0); /* the f15E store after it stays for the match (removing it changes the code and the size) */
    actor->f15E = 0;
    {
        u32 bright = 0x4210; /* the fill brightness (0x4210: 16,16,16 in 5:5:5); not const: const breaks the match */
        for (i = 8; i >= 0; i--) {
            actor->f180[i].pad = bright;
        }
    }
    actor->f54 = 0;
    actor->f58 = 0;
    *(u32 *)((u8 *)actor + 0x64) = 0; /* PS1-layout: a word over two halfwords, f64 and f66; it stays one word store for the match (f64 = 0; f66 = 0; changes the code and the size) */
    *(u32 *)((u8 *)actor + 0x44) = 0; /* PS1-layout: a word over two halfwords */
    *(u32 *)((u8 *)actor + 0x48) = 0; /* PS1-layout: a word over two halfwords */
    actor->f0D = 0;
    sub->f00 = 0x467C;
    sub->fD8 = 0;
    sub->f04 = 0;
    sub->f08 = 0;
    func_80036478((u8 *)sub + 0x38, 0, -0x60); /* PS1-layout */
    sub->f0C = 0;
    found = func_80036294(actor->f0C);
    sub->f0E = 0;
    *(s32 *)((u8 *)sub + 0xA4) = 0; /* PS1-layout: a plain word store, so the descriptor table load below is not scheduled above it */
    *(s32 *)((u8 *)sub + 0xAC) = 0; /* PS1-layout: a plain word store, so the descriptor table load below is not scheduled above it */
    sub->f0F = 0;
    *(s32 *)((u8 *)sub + 0xB4) = 0; /* PS1-layout: a plain word store, so the descriptor table load below is not scheduled above it */
    sub->f60 = PS1_A(found);
    sub->f64 = 0;
    sub->fCC = 0;
    sub->fE4 = 0;
    sub->fE8 = 0;
    sub->f98 = 0;
    sub->f9C = 0;
    old_b0 = actor->fB0;
    sub->fx_timer = 0;
    sub->fE0 = PS1_A(D_8011AAF0);
    sub->fA2 = old_b0;
    sub->fA0 = old_b0;
    i = 0;
    do {
        part = (StgSub380 *)((u8 *)sub + i * 0x14); /* PS1-layout */
        part->f18 = 0;
        part->f1C = 0;
        part->f70 = 0;
        part->f74 = 0;
        /* matching form: the descriptor D_8009884C[f02] is read again for each byte (a cached f02: 30 differing lines, 772 -> 748 B) */
        shade = (u32)PS1_P(u8, *PS1_P(u32, D_8009884C + actor->f02 * 4))[0xA] /* PS1-layout: byte 0xA of the descriptor */ << 5;
        part->f22 = shade;
        part->f20 = shade;
        shade = (u32)PS1_P(u8, *PS1_P(u32, D_8009884C + actor->f02 * 4))[0xB] /* PS1-layout: byte 0xB of the descriptor */ << 5;
        part->f7A = shade;
        part->f78 = shade;
        i++;
    } while (i < 2);
    base_shade = (u32)PS1_P(u8, *PS1_P(u32, D_8009884C + actor->f02 * 4))[8] /* PS1-layout: byte 8 of the descriptor */ << 5;
    actor->f78 = PS1_A(D_8011AB48);
    actor->f10 = 0;
    actor->f6E = base_shade;
    actor->fB0 = base_shade;
    actor->fB2 = base_shade;
    switch (actor->f03) {
    case 0:
        actor->f08 = 3;
        actor->f09 = 1;
        *(u16 *)((u8 *)actor + 0xA) = 0; /* PS1-layout: state and f0B */
        func_800322A8((u8 *)actor, 0, 0);
        actor->f0E = 0;
        sub->fDA = -1;
        break;
    case 1:
        actor->f08 = 1;
        actor->f09 = 0;
        *(u16 *)((u8 *)actor + 0xA) = 0; /* PS1-layout: state and f0B */
        func_800322A8((u8 *)actor, (u8)actor->fAC, actor->fA4);
        sub->fDA = -1;
        sub->f00 |= 0x2000; /* PS1-layout */
        break;
    }
    rec = func_80031418();
    if (rec != NULL) {
        sub->fD0 = PS1_A(rec);
        rec[0] = 1; /* PS1-layout: the new record's bytes 0, 2, 3, 4 and 0xC */
        rec[2] = 0x31; /* PS1-layout */
        rec[4] = 0; /* PS1-layout */
        rec[3] = 0; /* PS1-layout */
        ((StgMove *)rec)->pos = ((StgMove *)actor)->pos;
        ((StgMove *)rec)->fix = ((StgMove *)actor)->fix;
        ((StgMove *)rec)->rot = ((StgMove *)actor)->rot;
        rec[0xC] = actor->f01; /* PS1-layout */
    } else {
        func_8003187C((u8 *)actor);
    }
    func_801048FC(actor);
}
#else
INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text_80101270", func_801045F8);
#endif

void func_80032304(u8 *arg0, s32 arg1, s32 arg2);
void func_80032538(void *rec);
void func_8003346C(u8 *arg0);
void func_80033A28(u8 *arg0);
void func_80051B68(u8 *rec, s32 kind, s32 arg, u32 val);
void func_80106E4C(StgRec *arg0);
extern s16 D_800BBCF8[];
extern u32 D_8011AB08[];
extern u32 D_8011AB38[];

extern u32 D_80098A58;
#ifdef NON_MATCHING
extern u32 D_8011AB30[], D_8011AB40[];
extern s16 D_8011AB54[];
s32 func_80106550(StgRec *);
/* Update the multi-part actor and its companion from flags and handler tables.
 * Advance animation and timers, place effects, and issue gated messages each frame.
 * Player movement and stage callees may update the actor before later reads. */
typedef struct {
    StgPos pos;
    u8 args[12];
} StgMultipartEffect;
typedef struct {
    u8 index;
    u8 gap1[3];
    u16 f04, f06;
} StgMultipartComponent;
typedef struct {
    u16 flags, random, count, timer;
    u8 gap08[2];
    s16 timerA;
    u16 timerC;
    u8 component, gap0F;
    StgMultipartEffect effects[2];
    u8 gap38[0x2C];
    u32 ticks;
    StgMultipartEffect effects2[3];
    StgMultipartComponent components[2];
    u8 handlerB4;
    u8 gapB5[7];
    u8 handlerBC;
    u8 gapBD[15];
    u32 phase;
    u32 companion, waypoint;
    u16 messages, brightness;
    u8 gapDC[4];
    u32 sequence;
} StgMultipartTail;
PS1_LAYOUT(StgMultipartTail, 0xE4);
typedef struct {
    u8 f00, f01, f02, f03, f04, f05, f06, f07, f08, f09;
    u8 state, f0B, f0C;
    s8 f0D;
    u8 f0E, f0F;
    u32 f10;
    StgPos pos;
    StgPos32 fix;
    StgPos pos2;
    StgPos32 fix2;
    u8 gap44[0x10];
    StgPos rot, rot2;
    u8 gap64[0x48];
    s8 fAC;
    u8 fAD;
    u8 gapAE[0xB0];
    u16 f15E;
    u8 gap160[0x20];
    StgPos parts[9];
    u8 gap1C8[0x1B8];
    StgMultipartTail tail;
} StgMultipartActor;
PS1_LAYOUT(StgMultipartActor, 0x464);
void func_801048FC(StgRec *obj) {
    StgMultipartActor *actor = (StgMultipartActor *)obj;
    StgMultipartTail *tail = &actor->tail;
    StgMultipartActor *companion;
    PL_WORK *player = (PL_WORK *)D_800B51B0;
    int i;
    u32 *handlers;
    u32 bit;
    u32 phase;
    s16 y;
    /* PS1-layout: complete actor view, including the tail at +0x380. */
    actor->fAD = actor->fAC;
    actor->pos2 = actor->pos;
    actor->fix2 = actor->fix;
    actor->rot2 = actor->rot;
    if (tail->flags & 0x4000) {
        for (i = 8; i >= 0; --i) actor->parts[i].w = 0x4210;
    } else actor->f15E = 0x4210;
    PS1_P(StgMultipartActor, tail->companion)->f15E = 0x4210;
    tail->random = rand();
    func_8005D4C0();
    if (tail->flags & 0x40) func_80106550((StgRec *)actor);
    if ((tail->flags & 0x1000) &&
        func_80031EF0((SVECTOR *)&actor->pos, actor->rot.y, 0x20,
                      (SVECTOR *)&player->pos, player->rot.y, 0x800))
        tail->flags = (tail->flags & 0xEFFF) | 2;
    actor->rot.y = (actor->rot.y - 2) & 0xFFF;
    phase = tail->phase;
    tail->phase = phase + 1;
    y = (s8)((u16)D_800BBCF8[phase] >> 8) - 1;
    actor->pos.y = y;
    actor->fix.y = (u32)(s32)y << 16;
    tail->phase &= 0x3F;
    PS1_FN(StgFn, D_8011AB08[actor->f09])((StgRec *)actor);
    i = 0;
    bit = 0x10;
    handlers = D_8011AB30;
    do {
        tail->component = i;
        if (tail->flags & (bit << i))
            PS1_FN(StgFn, handlers[tail->components[i].index])((StgRec *)actor);
        i++;
    } while (i < 2);
    if (tail->flags & 2) PS1_FN(StgFn, D_8011AB40[tail->handlerBC])((StgRec *)actor); /* PS1-layout */
    if (tail->flags & 0x400) PS1_FN(StgFn, D_8011AB38[tail->handlerB4])((StgRec *)actor); /* PS1-layout */
    if (tail->flags & 1) {
        if (actor->f09 == 0) actor->f09 = 2;
        else actor->f09 = 0;
        *(u16 *)((u8 *)actor + 0xA /* PS1-layout */) = 0; /* PS1-layout */
        tail->flags &= ~1;
    }
    if (tail->timerC) --tail->timerC;
    if (tail->timerA) --tail->timerA;
    if (tail->flags & 0x200) {
        if (actor->fAD != (u8)actor->fAC) func_80032304((u8 *)actor, (u8)actor->fAC, 0);
        else func_80032538((StgRec *)actor);
        y = tail->components[0].f04;
        *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x16A)) = y;
        y = tail->components[1].f04;
        *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x162)) = y;
        func_8003346C((u8 *)actor);
    } else {
        func_80033A28((u8 *)actor);
        func_8003346C((u8 *)actor);
    }
    func_80051B68((u8 *)actor, 1, 0, 0);
    if (actor->f00 & 1) {
        if (tail->flags & 2) {
            PS1_P(StgMultipartActor, tail->companion)->f00 |= 2;
            PS1_P(StgMultipartActor, tail->companion)->pos = actor->pos;
            PS1_P(StgMultipartActor, tail->companion)->fix = actor->fix;
            PS1_P(StgMultipartActor, tail->companion)->rot.y = actor->rot.y;
            companion = PS1_P(StgMultipartActor, tail->companion);
            func_8002FFC4((s16 *)((u8 *)companion + 0x14), /* PS1-layout */
                         (s32 *)((u8 *)companion + 0x1C) /* PS1-layout */, actor->rot.y,
                         D_8011AB54[0] * 16, D_8011AB54[1] * 16, D_8011AB54[2] * 16);
            tail->effects2[2].pos = PS1_P(StgMultipartActor, tail->companion)->pos;
            tail->effects2[2].pos.y = PS1_P(StgMultipartActor, tail->companion)->pos.y - 0x40;
            func_800341BC((u8 *)&tail->effects2[2].pos, 0x60, 0, 0x8000, actor->f01, tail->effects2[2].args, 0x04080000, 0, 0x80); /* PS1-layout */
        } else {
            PS1_P(StgMultipartActor, tail->companion)->f00 &= ~2;
            PS1_P(StgMultipartActor, tail->companion)->pos = actor->pos;
            PS1_P(StgMultipartActor, tail->companion)->fix = actor->fix;
        }
        if (tail->flags & 4) {
            tail->effects[0].pos = actor->parts[4];
            func_800341BC((u8 *)&tail->effects[0].pos, 0xA0, 0, 0x8000, actor->f01, tail->effects[0].args, 0x04080000, 0, 0); /* PS1-layout */
        }
        if (tail->flags & 8) {
            tail->effects[1].pos = actor->parts[6];
            func_800341BC((u8 *)&tail->effects[1].pos, 0xA0, 0, 0x8000, actor->f01, tail->effects[1].args, 0x04080000, 0, 0); /* PS1-layout */
        }
        if (tail->flags & 0x10) {
            tail->effects2[0].pos = actor->parts[8];
            tail->effects2[0].pos.y -= 0x40;
            func_800341BC((u8 *)&tail->effects2[0].pos, 0x60, 0, 0x8000, actor->f01, tail->effects2[0].args, 0x04080000, 0, 0); /* PS1-layout */
        }
        if (tail->flags & 0x20) {
            tail->effects2[1].pos = actor->parts[7];
            tail->effects2[1].pos.y -= 0x40;
            func_800341BC((u8 *)&tail->effects2[1].pos, 0x60, 0, 0x8000, actor->f01, tail->effects2[1].args, 0x04080000, 0, 0); /* PS1-layout */
        }
    }
    if ((s8)actor->f0E != 0 && (s32)D_80098A58 >= 0) {
        if (!(tail->messages & 8) && actor->f0D >= 4) {
            tail->messages |= 15;
            func_80053A08(4, 0x10);
            tail->flags &= ~0x2000;
        }
        if (!(tail->messages & 4) && actor->f0D == 3) {
            tail->messages |= 7; func_80053A08(4, 0xE);
        }
        if (!(tail->messages & 2) && actor->f0D == 1) {
            tail->messages |= 3; func_80053A08(4, 0xA);
        }
        if (!(tail->messages & 1) && actor->f0D == 0) {
            tail->messages |= 1; func_80053A08(4, 0xD);
        }
    }
    func_80106E4C((StgRec *)actor);
}
#else
INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text_80101270", func_801048FC);
#endif

/* Per-tick update of the record with the +0x380 sub-block: keeps last frame's pos/fix/rot/fAC, refreshes the 0x4210 brightness,
 * sets pos.y from +0x45A plus a D_800BBCF8 entry (counter at +0x44C, modulo 0x40), runs the handlers D_8011AB08[f09] and
 * D_8011AB38[+0x434], steps f09 on flag bit 0, counts down +0x38A/+0x38C and animates (func_80032304/func_80032538 or
 * func_80033A28). Ends with func_8003346C, func_80051B68 and func_80106E4C. */
void func_80105118(StgRec *rec) {
    u8 *sub;
    s32 tick;
    s32 i;
    u16 offs; /* matching form: u16 (a u32 or s32 local: 17 differing lines, 664 -> 660 B) */

    rec->fAD = rec->fAC;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    sub = (u8 *)rec + 0x380; /* PS1-layout */
    if (*(u16 *)sub & 0x4000) {
        u32 bright = 0x4210; /* the fill brightness (0x4210: 16,16,16 in 5:5:5); not const: const breaks the match */
        for (i = 8; i >= 0; i--) {
            rec->f180[i].pad = bright;
        }
    } else {
        rec->f15E = 0x4210;
    }
    PS1_P(StgRec, *(u32 *)(sub + 0xD0))->f15E = 0x4210; /* PS1-layout */
    *(u16 *)(sub + 2) = rand(); /* PS1-layout */
    func_8005D4C0();
    tick = *(s32 *)(sub + 0xCC); /* PS1-layout */
    *(s32 *)(sub + 0xCC) = tick + 1; /* PS1-layout */
    offs = D_800BBCF8[tick]; /* matching form: an unsigned halfword local, so the table entry is loaded with lhu before the shifts */
    ((StgMove *)rec)->pos.y = *(u16 *)(sub + 0xDA) + ((s32)((u32)offs << 16) >> 24); /* PS1-layout */
    ((StgMove *)rec)->fix.y = (u32)((StgMove *)rec)->pos.y << 16;
    *(s32 *)(sub + 0xCC) &= 0x3F; /* PS1-layout */
    PS1_FN(StgFn, D_8011AB08[rec->f09])(rec);
    if (*(u16 *)sub & 0x400) {
        PS1_FN(StgFn, D_8011AB38[sub[0xB4]])(rec); /* PS1-layout */
    }
    if (*(u16 *)sub & 1) {
        /* the pairs of state and f0B are cleared as one halfword in each arm, as in the original: individual byte stores change the code and the size */
        switch (rec->f09) {
        case 1:
            rec->f09 = 3;
            *(u16 *)((u8 *)rec + 0xA) = 0; /* PS1-layout: state and f0B */
            break;
        case 3:
            rec->f08 = 0;
            rec->f03 = 1;
            *(u16 *)((u8 *)rec + 0xA) = 0; /* PS1-layout: state and f0B */
            break;
        default:
            *(u16 *)((u8 *)rec + 0xA) = 0; /* PS1-layout: state and f0B */
            break;
        }
        *(u16 *)sub &= 0xFFFE;
    }
    if (*(u16 *)(sub + 0xC) != 0) { /* PS1-layout */
        *(u16 *)(sub + 0xC) -= 1; /* PS1-layout */
    }
    if (*(s16 *)(sub + 0xA) != 0) { /* PS1-layout */
        *(s16 *)(sub + 0xA) -= 1; /* PS1-layout */
    }
    if (*(u16 *)sub & 0x200) {
        if (rec->fAD != *(u8 *)&rec->fAC) {
            func_80032304((u8 *)rec, *(u8 *)&rec->fAC, 0);
        } else {
            func_80032538(rec);
        }
    } else {
        func_80033A28((u8 *)rec);
    }
    func_8003346C((u8 *)rec);
    func_80051B68((u8 *)rec, 1, 0, 0);
    func_80106E4C(rec);
}

void func_8003187C(u8 *arg0);

/* Calls func_8003187C(rec), then func_80031824 on the record whose address is the word at +0x450. */
void func_801053B0(StgRec *arg0) {
    /* PS1-layout: the word at +0x450 of the record is an address (PS1_P) */
    func_8003187C((u8 *)arg0);
    func_80031824(PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x450)));
}

/* When state is 0, increments state and clears fAC. */
void func_801053E4(StgRec *rec) {
    if (rec->state == 0) {
        rec->state++;
        rec->fAC = 0;
    }
}

/* Switch on state. State 0 increments state, sets fAC to 3 and sets mask 0x200 and clears mask
 * 0x400 of f380, then falls into state 1. State 1: when mask 0xC of f380 is set, sets mask 1 if
 * func_80031EF0 (pos, f56, 0x100, player pos, player rot.y, 0x800) is nonzero; else when mask 0x3C
 * is clear, sets mask 0x400. After the switch, in every state, calls func_8001A050(0x143, pos)
 * when mask 4 of f380 is set and fA6 is 1, and func_8001A050(0x146, pos) when mask 8 is set and
 * fA6 is 2. */
void func_80105404(StgRec *arg0) {
    u16 *flags = (u16 *)&arg0->f380;
    u16 v;
    PL_WORK *pl;
    u8 st = arg0->state;

    pl = (PL_WORK *)D_800B51B0;
    switch (st) {
    case 0:
        arg0->state += 1;
        arg0->fAC = 3;
        arg0->f380 = (arg0->f380 | 0x200) & 0xFBFF;
        /* fallthrough */
    case 1:
        v = *flags;
        if (v & 0xC) {
            if (func_80031EF0((SVECTOR *)&((StgMove *)arg0)->pos, arg0->f56, 0x100, (SVECTOR *)&pl->pos, pl->rot.y, 0x800) != 0) {
                *flags = *flags | 1;
            }
        } else if (!(v & 0x3C)) {
            *flags = v | 0x400;
        }
        break;
    }
    if ((*flags & 4) && (arg0->fA6 == 1)) {
        func_8001A050(0x143, &((StgMove *)arg0)->pos);
    }
    if ((*flags & 8) && (arg0->fA6 == 2)) {
        func_8001A050(0x146, &((StgMove *)arg0)->pos);
    }
}

void func_80106C90(StgRec *);

/* Switch on state. State 0 increments state, sets mask 0x600 of f380 and falls into state 1, which sets fAC from the
 * masks 0xC/4 of f380 (both set: byte 0x38F + 1, and that byte is toggled by 1; mask 4: 1; else 2)
 * and increments state again (state 0 thus ends at 2). State 2: when the high nibble of fA6 is nonzero, fills an
 * effect from
 * func_80031618 (kind 9, f2 0xF, f3 3, f0C 0, f1C/f1E/f20 from the halfwords at +0x180/2/4 of the
 * 8-byte entry that nibble selects, when non-NULL), calls func_80106C90, increments state and
 * calls func_800341BC. State 3: when fA7 is negative, sets mask 1 of f380 if func_80031EF0 (pos,
 * f56, 0x100, player pos, player rot.y, 0x800) is 0, else sets state 1 and clears fAC. After the
 * switch, in every state, calls func_8001A050(0x152, pos) when the low nibble of fA6 is 1 and
 * func_8001A050(0x153, pos) when it is 2. */
void func_8010552C(StgRec *arg0) {
    u8 *t = (u8 *)arg0 + 0x380; /* PS1-layout: the flag halfword f380 and the toggle byte at 0x38F */
    u16 fl;
    s32 hi;
    s32 idx;
    StgFx *fx;
    u8 *src;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (arg0->state) {
    case 0:
        arg0->state++;
        arg0->f380 |= 0x600;
        /* fallthrough */
    case 1:
        fl = *(u16 *)t; /* PS1-layout: f380 through the 0x380 base, as the original reloads it */
        if ((fl & 0xC) == 0xC) {
            arg0->fAC = t[0xF] + 1; /* PS1-layout */
            t[0xF] ^= 1; /* PS1-layout */
        } else {
            arg0->fAC = (fl & 4) ? 1 : 2;
        }
        arg0->state++;
        break;
    case 2:
        hi = arg0->fA6 & 0xF0;
        idx = hi >> 4;
        if (hi != 0) {
            fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                fx->kind = 9;
                fx->f2 = 0xF;
                fx->f3 = 3;
                fx->f0C = 0;
                src = (u8 *)arg0 + idx * 8; /* PS1-layout: the record cursor, a stride of 8 bytes from the record base */
                fx->f1C = *(u16 *)(src + 0x180); /* PS1-layout */
                fx->f1E = *(u16 *)(src + 0x182); /* PS1-layout */
                fx->f20 = *(u16 *)(src + 0x184); /* PS1-layout */
            }
            func_80106C90(arg0);
            arg0->state++;
            func_800341BC((u8 *)&pl->pos, 0x60, 0, 0x8000, arg0->f01, (u8 *)arg0 + 0x464 /* PS1-layout: the record view at +0x464 */, PS1_P(u8, *PS1_P(u32, D_8009884C + arg0->f02 * 4))[0xE] /* PS1-layout: byte 0xE of the descriptor */ | 0x04000000, 0, 0x80);
        }
        break;
    case 3:
        if (arg0->fA7 < 0) {
            if (func_80031EF0((SVECTOR *)&((StgMove *)arg0)->pos, arg0->f56, 0x100, (SVECTOR *)&pl->pos, pl->rot.y, 0x800) == 0) {
                arg0->f380 |= 1;
            } else {
                arg0->state = 1;
                arg0->fAC = 0;
            }
        }
        break;
    }
    if ((arg0->fA6 & 0xF) == 1) {
        func_8001A050(0x152, &((StgMove *)arg0)->pos);
    }
    if ((arg0->fA6 & 0xF) == 2) {
        func_8001A050(0x153, &((StgMove *)arg0)->pos);
    }
}

s32 func_800303CC(StgPos *, StgPos *);

/* Switch on state. State 0 increments state, sets fAC to 3, f44 to 0x80, f4C to 0x20, clears the
 * word at +0x3E4, sets mask 0x200 of f380 and falls into state 1. State 1: when func_800303CC(pos,
 * player pos) is at most 0x7FFFFF, f44 drops by 0x20 if nonzero, else f44 rises by 0x10 if below
 * 0x100; then f56 += func_80031BEC(pos, player pos, f56, 0x40) masked with 0xFFF, calls
 * func_8002FEA4(rec, f44, 0, 0) and, when the word at +0x3E4 is at least 0x5AB, sets mask 1 and
 * clears mask 0x400 of f380. After the switch, in every state, increments the word at +0x3E4. */
void func_80105790(StgRec *arg0) {
    PL_WORK *pl;
    u8 *sub = (u8 *)arg0 + 0x380; /* PS1-layout */

    u8 st = arg0->state;

    pl = (PL_WORK *)D_800B51B0;
    switch (st) {
    case 0:
        arg0->state++;
        arg0->fAC = 3;
        arg0->f44 = 0x80;
        arg0->f4C = 0x20;
        *(s32 *)((u8 *)arg0 + 0x3E4) = 0; /* PS1-layout */
        *(u16 *)sub |= 0x200;
        /* fallthrough */
    case 1:
        if (func_800303CC(&arg0->pos, &pl->pos) <= 0x7FFFFF) {
            if (arg0->f44 != 0) {
                arg0->f44 = arg0->f44 - 0x20;
            }
        } else {
            if (arg0->f44 < 0x100) {
                arg0->f44 = arg0->f44 + 0x10;
            }
        }
        arg0->f56 = (arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl->pos, arg0->f56, 0x40)) & 0xFFF;
        func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
        if (*(u32 *)(sub + 0x64) >= 0x5AB) { /* PS1-layout */
            *(u16 *)sub = (*(u16 *)sub | 1) & 0xFBFF;
        }
        break;
    }
    *(u32 *)(sub + 0x64) = *(u32 *)(sub + 0x64) + 1; /* PS1-layout */
}

/* Proposed Stg_waypoint_component_step: advances this actor along stage
 * waypoints, adjusts its speed near the player, and retires component groups.
 * Reads the waypoint/count tables, updates the actor and calls turn/move/effect
 * helpers. The caller and the component identities are not yet established. */
#ifdef NON_MATCHING
extern s16 D_8011AB24[];
extern s16 D_8011AB5C[];
typedef struct {
    u16 count;
    u8 parts[6];
} StgWalkerStage;
extern StgWalkerStage D_8011ABA4[];
void func_80106F6C(StgRec *);

typedef struct {
    u32 waypoint;
    u16 messages, brightness;
    u32 gap8;
    u32 sequence;
} StgWalkerEnd;
PS1_LAYOUT(StgWalkerEnd, 0x10);
typedef struct {
    u16 f380;
    u8 gap382[0x2];
    u16 f384;
    s16 f386;
    u8 gap388[0x5C];
    u32 f3E4;
    u8 gap3E8[0x6C];
    StgWalkerEnd end;
} StgWalkerActorTail;
PS1_LAYOUT(StgWalkerActorTail, 0xE4);
typedef struct {
    u8 bytes[3];
    s8 status;
} StgWalkerPart;
PS1_LAYOUT(StgWalkerPart, 4);
typedef struct {
    u8 f00, f01, f02, f03, f04, f05, f06, f07, f08, f09;
    u8 state, f0B, f0C;
    s8 f0D;
    u8 f0E, f0F;
    u32 f10;
    StgPos pos;
    StgPos32 fix;
    u8 gap2C[0x18];
    s16 speed;
    u8 gap46[6];
    s16 f4C;
    u8 gap4E[6];
    StgPos rot;
    u8 gap5C[0x50];
    s8 fAC;
    u8 gapAD[0x4B];
    StgWalkerPart parts[9];
    u8 gap11C[0x264];
    StgWalkerActorTail tail;
} StgWalkerActor;
/* PS1-layout: fields through +0x463 of the complete actor allocation. */
PS1_LAYOUT(StgWalkerActor, 0x464);
void func_801058E4(StgRec *obj) {
    StgWalkerActor *actor = (StgWalkerActor *)obj;
    StgWalkerActorTail *tail = &actor->tail;
    StgPos *target;
    PL_WORK *player = (PL_WORK *)D_800B51B0;
    s32 px, pz, dx;
    u16 count;
    s16 speed;
    s32 turn;
    s32 component_index;

    switch (actor->state) {
    case 0:
        actor->state++;
        actor->fAC = 3;
        actor->speed = 0x180;
        actor->f4C = 0x40;
        tail->f384 = 0;
        tail->f386 = 0;
        tail->end.brightness = 0x45F;
        tail->f380 |= 0x200;
        tail->end.sequence += 2;
        tail->f380 &= ~0x400;
        actor->pos.x = D_8011AB5C[0];
        actor->pos.y = D_8011AB5C[1];
        actor->pos.z = D_8011AB5C[2];
        actor->fix.x = (u32)(s32)D_8011AB5C[0] << 16;
        actor->fix.y = (u32)(s32)D_8011AB5C[1] << 16;
        actor->fix.z = (u32)(s32)D_8011AB5C[2] << 16;
        dx = (u16)D_8011AB5C[3];
        actor->rot.y = dx;
        actor->parts[0].status = -1; /* PS1-layout: component status byte */
        actor->parts[1].status = -1; /* PS1-layout: component status byte */
        actor->parts[3].status = -1; /* PS1-layout: component status byte */
        actor->parts[4].status = -1; /* PS1-layout: component status byte */
        actor->parts[5].status = -1; /* PS1-layout: component status byte */
        actor->parts[6].status = -1; /* PS1-layout: component status byte */
        actor->parts[7].status = -1; /* PS1-layout: component status byte */
        actor->parts[8].status = -1; /* PS1-layout: component status byte */
        /* fall through */
    case 1:
        target = PS1_P(StgPos, (u32)((s8)D_800C1B61[0] * 32) + (PS1_A(D_8011AB24) + (u32)((s16)tail->f384 * 8)));
        tail->end.waypoint = PS1_A(target);
        turn = func_80031BEC((SVECTOR *)&actor->pos, (SVECTOR *)target, actor->rot.y, 0x40);
        actor->rot.y = (actor->rot.y + turn) & 0xFFF;
        if (func_800303CC(&actor->pos, &player->pos) <= 0x7FFFFF) {
            speed = actor->speed;
            if (speed != 0) {
                speed -= 0x40;
                goto store_speed1;
            }
        } else {
            speed = actor->speed;
            if (speed < 0x300) {
                speed += 0x20;
store_speed1:
                actor->speed = speed;
            }
        }
        func_8002FEA4((u8 *)actor, actor->speed, 0, 0);
        target = PS1_P(StgPos, tail->end.waypoint);
        px = actor->pos.x + 0x200;
        pz = actor->pos.z + 0x200;
        dx = px - target->x;
        pz -= target->z;
        if ((u32)dx < 0x400 && (u32)pz < 0x400) {
            tail->f384++;
            if (*(s16 *)((u8 *)PS1_P(u8, tail->end.waypoint) + 0xE) < 0) { /* PS1-layout: waypoint lookahead halfword at +0xE */
                tail->end.waypoint += 8;
                actor->f0B = 0;
                actor->state++;
                tail->f384 = D_8011ABA4[0].count;
            }
        } else if ((s16)tail->f384 == 2) {
            if (tail->f386 == 0) func_80106C90((StgRec *)actor);
            tail->f386 = (tail->f386 + 1) & 0x3F;
            tail->f380 |= 0x400;
        }
        break;
    case 2:
        turn = func_80031BEC((SVECTOR *)&actor->pos, PS1_P(SVECTOR, tail->end.waypoint), actor->rot.y, 0x40);
        actor->rot.y = (actor->rot.y + turn) & 0xFFF;
        if (func_800303CC(&actor->pos, PS1_P(StgPos, tail->end.waypoint)) <= 0x1FFFF) {
            speed = actor->speed;
            if (speed != 0) {
                speed -= 0x40;
                goto store_speed2;
            }
        } else {
            speed = actor->speed;
            if (speed < 0x300) {
                speed += 0x20;
store_speed2:
                actor->speed = speed;
            }
            speed = actor->speed;
            if (speed != 0) func_8002FEA4((u8 *)actor, speed, 0, 0);
        }
        if (actor->f0B != 4) {
            tail->end.brightness -= 0x20;
            if ((*(u16 *)MEMMAP_PTR(SCRATCHPAD(2)) & 0xF) < 8) func_80106F6C((StgRec *)actor);
            if (actor->f0B != 4) {
                count = tail->f384 - 1;
                tail->f384 = count;
                if (((u32)count << 16) == 0) {
                    component_index = 0;
                    while (D_8011ABA4[actor->f0B].parts[component_index] != 0xFF) {
                        actor->parts[D_8011ABA4[actor->f0B].parts[component_index]].status = 0;
                        component_index++;
                    }
                    actor->f0B++;
                    if (actor->f0B < 4) tail->f384 = D_8011ABA4[actor->f0B].count;
                }
            }
        }
        if (actor->speed == 0 && actor->f0B == 4) {
            actor->state++;
            tail->f380 |= 1;
            tail->end.sequence += 2;
        }
        break;
    }
    tail->f3E4++;
}
#else
INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text_80101270", func_801058E4);
#endif

/* Takes the 8-byte entry at +0x424 + (byte at +0x38E) * 8, clears its halfwords at +4 and +6 and
 * increments its byte 0. */
void func_80105DC8(StgRec *rec) {
    u8 *ent = (u8 *)rec + *((u8 *)rec + 0x38E) * 8; /* PS1-layout */

    ent += 0x424; /* separate add: folded into the three accesses (offsets 0x424/0x428/0x42A) cc1 drops the addiu and the function is 40 B, not 44 */
    *(u16 *)(ent + 4) = 0; /* PS1-layout */
    *(u16 *)(ent + 6) = 0; /* PS1-layout */
    ent[0] = ent[0] + 1; /* PS1-layout */
}

/* Steps the selected turret entry through a random delay and sweep.
 * When its aim and cooldown checks allow, allocates and places a projectile,
 * initializes motion and plays sound 0x145. */
#ifdef NON_MATCHING
/* The selected eight-byte turret entry begins at the owner's +0x424. */
typedef struct {
    u8 unused, state, cooldown, delay;
    s16 angle, turn;
} St0bTurretEntry;
PS1_LAYOUT(St0bTurretEntry, 8);
/* The turret block of the owner, from +0x380: the selected entry's index at +0xE (rec+0x38E) and the eight-byte entries at +0xA4 (rec+0x424). */
typedef struct {
    u8 state_pad[0xE];
    u8 index;                   /* 0x0E (rec+0x38E) */
    u8 pad[0xA4 - 0xF];
    St0bTurretEntry entries[9]; /* 0xA4 (rec+0x424); index 0..8, as f180[8 - index] shows; the asm does not bound it */
} St0bTurretBlock;
PS1_LAYOUT(St0bTurretBlock, 0xA4 + 9 * 8);
extern u8 D_8011ABC4[8];
extern s16 D_8011ABCC, D_8011ABCE, D_8011ABD0;
s32 func_80030374(s16 *, s16 *);

void func_80105DF4(StgRec *rec) {
    St0bTurretBlock *blk = PS1_P(St0bTurretBlock, PS1_A(rec) + 0x380);
    St0bTurretEntry *entry = PS1_P(St0bTurretEntry, PS1_A(blk->entries) + blk->index * 8); /* PS1-layout: unbounded index */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    StgMove *shot;
    s32 aim;

    switch (entry->state) {
    case 0:
        entry->state++;
        entry->turn = (s8)D_8011ABC4[rec->f382 & 7];
        entry->cooldown = 0;
        entry->delay = (rand() & 0x1F) + 0x10;
        /* fall through */
    case 1:
        if (entry->cooldown != 0)
            entry->cooldown--;
        if (entry->delay == 0) {
            if (((entry->angle + entry->turn + 0x190) & 0xFFF) < 0x320) {
                entry->angle = (entry->angle + entry->turn) & 0xFFF;
                aim = func_80031BEC(PS1_P(SVECTOR, PS1_A(rec->f180) + (8 - blk->index) * 8) /* PS1-layout */, (SVECTOR *)&pl->pos, (rec->f56 + entry->angle + 0x800) & 0xFFF, 0x800);
                if (entry->cooldown == 0 && (u16)((u32)aim + 0x9F) < 0x7F) {
                    shot = (StgMove *)func_80031518();
                    if (shot != NULL) {
                        ((StgRec *)shot)->f00 = 3;
                        ((StgRec *)shot)->f02 = 6;
                        ((StgRec *)shot)->f03 = 0x80;
                        shot->pos = *PS1_P(StgPos, PS1_A(rec->f180) + (8 - blk->index) * 8); /* PS1-layout: unbounded index */
                        shot->fix.x = (u32)(s32)shot->pos.x << 16;
                        shot->fix.y = (u32)(s32)shot->pos.y << 16;
                        shot->fix.z = (u32)(s32)shot->pos.z << 16;
                        ((StgRec *)shot)->f64 = (rec->f56 + entry->angle + 0x800) & 0xFFF;
                        entry->cooldown = 0x14;
                        func_8002FFC4((s16 *)&shot->pos, (s32 *)&shot->fix, ((StgRec *)shot)->f64, D_8011ABCC * 16, D_8011ABCE * 16, D_8011ABD0 * 16);
                        ((StgRec *)shot)->f9C = func_80030374((s16 *)&pl->pos, (s16 *)&rec->pos) / 24;
                        ((StgRec *)shot)->fA0 = ((pl->pos.y - rec->pos.y) < 0 ? -(pl->pos.y - rec->pos.y) : (pl->pos.y - rec->pos.y)) / 20;
                        func_8001A050(0x145, &shot->pos);
                    }
                }
            } else {
                entry->state = 0;
            }
        } else {
            entry->delay--;
        }
        break;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text_80101270", func_80105DF4);
#endif

/* Clears the halfwords at +0x438 and +0x43A and increments the byte at +0x434. */
void func_801060E0(StgRec *r) {
    u8 *b = (u8 *)r; /* PS1-layout: 0x434..0x43A have no named StgRec fields */

    *(u16 *)(b + 0x438) = 0; /* PS1-layout */
    *(u16 *)(b + 0x43A) = 0; /* PS1-layout */
    b[0x434] = b[0x434] + 1; /* PS1-layout */
}

s32 func_80106B08(StgRec *, s32);

/* Switch on the byte at +0x435. Case 0 increments it, clears the byte at +0x436 and falls into
 * case 1, which, when the halfword at +0x38C is 0, increments the byte at +0x435, sets the byte at
 * +0x437 to the first byte of the table whose address is at +0x460 plus 1 and sets the halfwords
 * at +0x438 and +0x43A to its second byte. Case 2 decrements the halfword at +0x438 and, when that
 * is negative, decrements the byte at +0x437: at 0 it sets the byte at +0x435 to 1 and the
 * halfword at +0x38C to 0x78, else it calls func_80106B08(rec, that byte & 1); the halfword at
 * +0x438 is then set from +0x43A. */
void func_801060F8(StgRec *arg0) {
    u8 *sub = (u8 *)arg0 + 0x380; /* PS1-layout */
    u8 *g = (u8 *)arg0 + 0x434; /* PS1-layout */
    u8 st = *(u8 *)((u8 *)arg0 + 0x435); /* PS1-layout */
    u8 n;
    u16 w;

    switch (st) {
    case 0:
        *(u8 *)((u8 *)arg0 + 0x435) = st + 1; /* PS1-layout */
        *(u8 *)((u8 *)arg0 + 0x436) = 0; /* PS1-layout */
        /* fallthrough */
    case 1:
        if (*(u16 *)(sub + 0xC) == 0) { /* PS1-layout */
            g[1] += 1; /* PS1-layout */
            g[3] = PS1_P(u8, *(u32 *)(sub + 0xE0 /* PS1-layout */))[0] + 1; /* PS1-layout */
            *(u16 *)(g + 4 /* PS1-layout */) = PS1_P(u8, *(u32 *)(sub + 0xE0 /* PS1-layout */))[1]; /* PS1-layout */
            *(u16 *)(g + 6 /* PS1-layout */) = PS1_P(u8, *(u32 *)(sub + 0xE0 /* PS1-layout */))[1]; /* PS1-layout */
        }
        break;
    case 2:
        w = *(u16 *)((u8 *)arg0 + 0x438) - 1; /* PS1-layout */
        *(u16 *)((u8 *)arg0 + 0x438) = w; /* PS1-layout */
        if ((s16)w < 0) {
            n = *(u8 *)((u8 *)arg0 + 0x437) - 1; /* PS1-layout */
            *(u8 *)((u8 *)arg0 + 0x437) = n; /* PS1-layout */
            if (n == 0) {
                *(u8 *)((u8 *)arg0 + 0x435) = 1; /* PS1-layout */
                *(u16 *)((u8 *)arg0 + 0x38C) = 0x78; /* PS1-layout */
            } else {
                func_80106B08(arg0, n & 1);
            }
            *(u16 *)(g + 4) = *(u16 *)(g + 6); /* PS1-layout */
        }
        break;
    }
}

/* Sets f15E to 0x4210, increments the byte at +0x43C, clears f440 and the halfword at +0x442,
 * increments f0D, clears mask 0x4000 of f380, sets mask 2 of the byte whose address is the word at
 * +0x450 and clears the halfword at +0x45E. */
void func_80106228(StgRec *r) {
    u8 *b = (u8 *)r; /* PS1-layout: the 0x43C..0x45E bytes have no named StgRec fields */
    u8 *flags;

    r->f15E = 0x4210;
    b[0x43C] = b[0x43C] + 1; /* PS1-layout */
    r->f440 = 0;
    *(u16 *)(b + 0x442) = 0; /* PS1-layout */
    r->f0D = r->f0D + 1;
    flags = PS1_P(u8, *(u32 *)(b + 0x450)); /* PS1-layout */
    r->f380 = r->f380 & 0xBFFF;
    *flags |= 2;
    *(u16 *)(b + 0x45E) = 0; /* PS1-layout */
}

extern s16 D_8011ABD4;
extern s16 D_8011ABD6;
extern s16 D_8011ABD8;

/* Four-step spawn sequence of a stage object (kind unknown), state in seq->step. Steps 0-1 wait until func_80031EF0 sees the player
 * within 0x400 ahead of the record's heading, then spawn a child (kept in sub->f60) placed by D_8011ABD4/6/8 along the heading and set
 * flag 0x800. Step 2 keeps the child there while the flag is set; once its f0C is nonzero it takes 0x80 off it and loads seq->wait
 * from byte 0xD of the table row. Step 3 counts seq->wait down, then resets. */
void func_80106278(StgRec *rec) {
    StgSub380 *sub = (StgSub380 *)((u8 *)rec + 0x380); /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    StgSpawnSeq *seq = &sub->seq;
    StgRec *spawned;
    StgRec *child;
    u8 step; /* NEEDED: u8 width; u32 is 16 lines, 704 B; s32 13 lines, 724 B */
    s32 wait_left;

    step = seq->step;
    switch (step) {
    case 0:
        seq->step = step + 1;
        seq->f02 = 0;
        /* fallthrough */
    case 1:
        if (func_80031EF0((SVECTOR *)(PS1_P(u8, sub->fD0) + 0x14) /* PS1-layout */, (rec->f56 + 0x800) & 0xFFF, 0x400, (SVECTOR *)&pl->pos, pl->rot.y, 0x800) != 0) {
            spawned = (StgRec *)func_80031518();
            sub->f60 = PS1_A(spawned);
            if (spawned != NULL) {
                spawned->f00 = 1;
                spawned->f02 = 2;
                spawned->f04 = 0;
                spawned->f03 = 0;
                spawned->f0D = 1;
                child = spawned; /* the child record, as step 2 reads it back from sub->f60 */
                ((StgMove *)child)->pos = ((StgMove *)rec)->pos;
                ((StgMove *)child)->fix = ((StgMove *)rec)->fix;
                func_8002FFC4((s16 *)&((StgMove *)child)->pos, (s32 *)&((StgMove *)child)->fix, rec->f56, D_8011ABD4 * 0x10, D_8011ABD6 * 0x10, D_8011ABD8 * 0x10);
                sub->f00 |= 0x800;
                seq->step++;
            }
        }
        break;
    case 2:
        child = PS1_P(StgRec, sub->f60);
        if (sub->f00 & 0x800) {
            if (child->f0C != 0) {
                seq->step = step + 1;
                child->f0C -= 0x80;
                seq->wait = PS1_P(u8, *PS1_P(u32, D_8009884C + rec->f02 * 4))[0xD]; /* PS1-layout: byte 0xD of the descriptor */
                sub->f00 &= 0xF7FF;
            }
            ((StgMove *)child)->pos = ((StgMove *)rec)->pos;
            ((StgMove *)child)->fix = ((StgMove *)rec)->fix;
            func_8002FFC4((s16 *)&((StgMove *)child)->pos, (s32 *)&((StgMove *)child)->fix, rec->f56, D_8011ABD4 * 0x10, D_8011ABD6 * 0x10, D_8011ABD8 * 0x10);
            break;
        }
        seq->step = step + 1;
        seq->wait = PS1_P(u8, *PS1_P(u32, D_8009884C + rec->f02 * 4))[0xD]; /* PS1-layout: byte 0xD of the descriptor */
        break;
    case 3:
        wait_left = seq->wait - 1;
        seq->wait = wait_left;
        if ((s16)wait_left < 0) {
            seq->step = 0;
            seq->f02 = 0;
            sub->fDE = 0;
        }
        break;
    }
}

/* One of the five 0x14-byte part records of the record (at +0x410, +0x390, +0x3A4, +0x3E8, +0x3FC; PS1-layout): a flag word (low 24 bits the damage
 * taken, bits 27..29 the live flags, bit 29 the last-hit mark) and the signed halfword of hit points left at +0x10. */
typedef struct {
    u8 pad0[0x8];
    u32 f08;        /* 0x08 */
    u8 padC[0x4];
    s16 f10;        /* 0x10 */
} StgPart;
PS1_LAYOUT(StgPart, 0x14);

extern u32 D_8011AB1C[5];
extern u8 D_8011ABDC[5];

/* Loops over the five part records at i = 0..4 and returns 1. For a part with f10 above 0 and a
 * damage (low 24 bits of f08) other than 0: when mask 0x38000000 of f08 is set, subtracts the
 * damage from f10 (at 0 or below, zeroes it, clears mask (2 << i) of f380, calls
 * D_8011AB1C[i](rec)), steps the counter at +0x45E while mask 0x800 of f380 is set, and plays
 * func_8001A050(0xA2 or 0xA0, pos); else it plays func_8001A050(0xA3, pos). */
s32 func_80106550(StgRec *arg0) {
    StgPart *part[5] = {
        (StgPart *)((u8 *)arg0 + 0x410), /* PS1-layout */
        (StgPart *)((u8 *)arg0 + 0x390), /* PS1-layout */
        (StgPart *)((u8 *)arg0 + 0x3A4), /* PS1-layout */
        (StgPart *)((u8 *)arg0 + 0x3E8), /* PS1-layout */
        (StgPart *)((u8 *)arg0 + 0x3FC), /* PS1-layout */
    };
    u8 *base = (u8 *)arg0 + 0x380; /* PS1-layout */
    s32 i;
    StgPart *p;
    s32 amt;
    s16 left;
    s32 a;
    u8 *q;
    u16 fl;
    u16 c;
    s32 k;

    i = 0;
    do {
        p = part[i];
        if (p->f10 > 0) {
            amt = p->f08 & 0x00FFFFFF; /* the damage field of the flag word, not an OT link */
            if (amt != 0) {
                if (p->f08 & 0x38000000) {
                    left = p->f10 - amt;
                    p->f10 = left;
                    if (left <= 0) {
                        p->f10 = 0;
                        amt = PS1_P(u8, *PS1_P(u32, D_8009884C + arg0->f02 * 4))[9]; /* PS1-layout: byte 9 of the descriptor */
                        *(u16 *)base &= ~(2 << i);
                        PS1_FN(StgFn, D_8011AB1C[i])(arg0);
                        *(u16 *)(base + 0xDE) /* PS1-layout: the record view */ = PS1_P(u8, *PS1_P(u32, D_8009884C + arg0->f02 * 4))[0xC]; /* PS1-layout: byte 0xC of the descriptor */
                    }
                    if (*(u16 *)base & 0x800) {
                        c = *(u16 *)(base + 0xDE) + 1; /* PS1-layout */
                        *(u16 *)(base + 0xDE) = c; /* PS1-layout */
                        if (c >= PS1_P(u8, *PS1_P(u32, D_8009884C + arg0->f02 * 4))[0xC] /* PS1-layout: byte 0xC of the descriptor */) {
                            *(u16 *)(base + 0xDE) = 0; /* PS1-layout */
                            func_800318D8(PS1_P(u8, *(u32 *)(base + 0x60))); /* PS1-layout */
                            *(u16 *)base &= 0xF7FF;
                        }
                    }
                    if (*(u16 *)base & 0x80) {
                        a = *(u16 *)(base + 0xA) + amt; /* PS1-layout */
                        *(u16 *)(base + 0xA) = a; /* PS1-layout */
                        if ((p->f08 & 0x20000000) || ((s16)a >= PS1_P(u8, *PS1_P(u32, D_8009884C + arg0->f02 * 4))[9] /* PS1-layout: byte 9 of the descriptor */)) {
                            func_8001A050(0xA2, &arg0->pos);
                            *(u16 *)(base + 0xA) = 0; /* PS1-layout */
                        } else {
                            func_8001A050(0xA0, &arg0->pos);
                        }
                    } else {
                        func_8001A050(0xA0, &arg0->pos);
                    }
                    if (i != 0) {
                        fl = *(u16 *)base;
                        if (!(fl & 0x3C)) {
                            *(u16 *)base = fl | 0x1000;
                        }
                        q = (u8 *)arg0 + D_8011ABDC[i] * 8; /* PS1-layout */
                        *(s16 *)(q + 0x186) = 0x7FFF; /* PS1-layout */
                        if (i < 3) {
                            k = D_8011ABDC[i] - 1; /* a local keeps the -1 ahead of the *8, as the original computes it */
                            q = (u8 *)arg0 + k * 8; /* PS1-layout */
                            *(s16 *)(q + 0x186) = 0x7FFF; /* PS1-layout */
                        }
                    } else {
                        ((StgRec *)PS1_P(u8, *(u32 *)(base + 0xD0)))->f15E = 0x7FFF; /* PS1-layout */
                        arg0->f15E = 0x7FFF;
                        arg0->f6E = *(u16 *)(base + 0xA0); /* PS1-layout */
                    }
                } else {
                    func_8001A050(0xA3, &arg0->pos);
                }
            }
        }
        i++;
    } while (i < 5);
    return 1;
}

/* Fills an effect from func_80031618 when non-NULL (kind 5, f2 0x80, f3 0x42, f0C 1, f0D 2, f38
 * copied from the position triple at +0x1A0). In every case sets the signed bytes at +0x107 and
 * +0x10B to -1 and increments f0D. */
void func_80106838(StgRec *rec) {
    StgFx *fx;

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 5;
        fx->f2 = 0x80;
        fx->f3 = 0x42;
        fx->f0C = 1;
        fx->f0D = 2;
        fx->f38 = *(StgPos *)((u8 *)rec + 0x1A0); /* PS1-layout */
    }
    *(s8 *)((u8 *)rec + 0x107) = -1; /* PS1-layout */
    *(s8 *)((u8 *)rec + 0x10B) = -1; /* PS1-layout */
    *(u8 *)&rec->f0D += 1;
}

/* Fills an effect from func_80031618 when non-NULL (kind 5, f2 0x80, f3 0x42, f0C 1, f0D 2, f38
 * copied from the position triple at +0x1B0). In every case sets the signed bytes at +0x10F and
 * +0x113 to -1 and increments f0D. */
void func_801068C8(StgRec *rec) {
    StgFx *fx;

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 5;
        fx->f2 = 0x80;
        fx->f3 = 0x42;
        fx->f0C = 1;
        fx->f0D = 2;
        fx->f38 = *(StgPos *)((u8 *)rec + 0x1B0); /* PS1-layout */
    }
    *(s8 *)((u8 *)rec + 0x10F) = -1; /* PS1-layout */
    *(s8 *)((u8 *)rec + 0x113) = -1; /* PS1-layout */
    *(u8 *)&rec->f0D += 1;
}

/* Fills an effect from func_80031618 when non-NULL (kind 5, f2 0x80, f3 0x42, f0C 1, f0D 2, f38
 * copied from the position triple at +0x1C0). In every case sets the signed byte at +0x11B to -1
 * and increments f0D. */
void func_80106958(StgRec *rec) {
    StgFx *fx;

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 5;
        fx->f2 = 0x80;
        fx->f3 = 0x42;
        fx->f0C = 1;
        fx->f0D = 2;
        fx->f38 = *(StgPos *)((u8 *)rec + 0x1C0); /* PS1-layout */
    }
    *(s8 *)((u8 *)rec + 0x11B) = -1; /* PS1-layout: byte in pad115 */
    *(u8 *)&rec->f0D += 1;
}

/* Fills an effect from func_80031618 when non-NULL (kind 5, f2 0x80, f3 0x42, f0C 1, f0D 2, f38
 * copied from the position triple at +0x1B8). In every case sets the signed byte at +0x117 to -1
 * and increments f0D. */
void func_801069E4(StgRec *rec) {
    StgFx *fx;

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 5;
        fx->f2 = 0x80;
        fx->f3 = 0x42;
        fx->f0C = 1;
        fx->f0D = 2;
        fx->f38 = *(StgPos *)((u8 *)rec + 0x1B8); /* PS1-layout */
    }
    *(s8 *)((u8 *)rec + 0x117) = -1; /* PS1-layout: byte in pad115 */
    *(u8 *)&rec->f0D += 1;
}

/* Fills an effect from func_80031618 when non-NULL (kind 5, f2 0x80, f3 0x42, f0C 1, f0D 2, f38
 * copied from the pos of the record whose address is the word at +0x450). In every case clears
 * mask 0x02 of that record's f00. */
void func_80106A70(StgRec *rec) {
    StgFx *fx;

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 5;
        fx->f2 = 0x80;
        fx->f3 = 0x42;
        fx->f0C = 1;
        fx->f0D = 2;
        /* PS1-layout: the word at +0x450 of the record is the address of another record (PS1_P) */
        fx->f38 = PS1_P(StgRec, *(u32 *)((u8 *)rec + 0x450))->pos;
    }
    PS1_P(StgRec, *(u32 *)((u8 *)rec + 0x450))->f00 &= 0xFD; /* PS1-layout */
}

extern s16 D_8011ABE4;
extern s16 D_8011ABE6;
extern s16 D_8011ABE8;

/* Takes a record from func_80031518; with none returns 0. Otherwise sets its f00 to 1, f03 to 4,
 * f02 to 0 and fB8 to the player record + 0x3A8, copies the record's f180[2] into its pos and
 * fills its fix with the pos shifted left 16, calls func_8002FFC4 to offset it by D_8011ABE4/6/8
 * (times 0x10) along f56 (D_8011ABE8 negated when positive_z is 0), builds its matrix with RotMatrixYXZ
 * and ScaleMatrix (scale 0x200 on all axes), calls func_8001A050(0x144, pos) and returns 1. */
s32 func_80106B08(StgRec *rec, s32 positive_z) {
    u8 *s1;
    StgRec *n;
    StgMove *m;
    u8 *mat;

    n = (StgRec *)func_80031518();
    s1 = (u8 *)rec + 0x380; /* PS1-layout */
    if (n != NULL) {
        m = (StgMove *)n;
        n->f00 = 1;
        n->f03 = 4;
        n->f02 = 0;
        n->fB8 = PS1_A((u8 *)(PL_WORK *)D_800B51B0 + 0x3A8); /* PS1-layout */
        m->pos = *(StgPos *)&rec->f180[2];
        m->fix.x = (u32)m->pos.x << 16;
        m->fix.y = (u32)m->pos.y << 16;
        m->fix.z = (u32)m->pos.z << 16;
        if (positive_z != 0) {
            func_8002FFC4((s16 *)&m->pos, (s32 *)&m->fix, rec->f56, D_8011ABE4 * 0x10, D_8011ABE6 * 0x10, D_8011ABE8 * 0x10);
        } else {
            func_8002FFC4((s16 *)&m->pos, (s32 *)&m->fix, rec->f56, D_8011ABE4 * 0x10, D_8011ABE6 * 0x10, -D_8011ABE8 * 0x10);
        }
        mat = (u8 *)n + 0x8C; /* PS1-layout */
        *(s32 *)(s1 + 0x48) = 0; /* PS1-layout */
        *(s32 *)(s1 + 0x4C) = 0; /* PS1-layout */
        *(s16 *)(s1 + 0x48) = 0xC00; /* PS1-layout */
        *(u16 *)(s1 + 0x4A) = rec->f56; /* PS1-layout */
        *(s16 *)(s1 + 0x4C) = 0; /* PS1-layout */
        RotMatrixYXZ((SVECTOR *)(s1 + 0x48), (MATRIX *)mat); /* PS1-layout */
        *(s32 *)(s1 + 0x50) = 0x200; /* PS1-layout */
        *(s32 *)(s1 + 0x54) = 0x200; /* PS1-layout */
        *(s32 *)(s1 + 0x58) = 0x200; /* PS1-layout */
        *(s32 *)(s1 + 0x5C) = 0; /* PS1-layout */
        ScaleMatrix((MATRIX *)mat, (VECTOR *)(s1 + 0x50)); /* PS1-layout */
        func_8001A050(0x144, &rec->pos);
        return 1;
    }
    return 0;
}

#include "distbyte.h"
#include "playerpos.h"
void func_80115068(s32, s32, s32, StgPos *);

/* Copies the player's pos and fix into the work area at +0x3C8/+0x3D0, then moves it with
 * func_8002FFC4 by a random distance (0x100 plus a multiple of 0x80, times 0x10) along the bearing
 * func_80031198 (player pos, pos) plus a small random offset. Fills two effects from func_80031618
 * when non-NULL (kind 5, f2 0x10, f3 0 and 1, f0C 0, f38 = that position with y set to -1), then
 * calls func_800398F8(0x10, 0x400, 0x2000, the record's pos at +0x14) and func_80115068(1, 0, 8,
 * that position). */
void func_80106C90(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    StgPos *pos = (StgPos *)((u8 *)rec + 0x3C8); /* PS1-layout */
    StgFx *fx;
    s32 dist;
    s32 bearing;

    *pos = pl->pos;
    *(StgPos32 *)((u8 *)rec + 0x3D0) = pl->fix; /* PS1-layout */
    dist = ((rand() & 3) << 7) + 0x100;
    bearing = func_80031198((SVECTOR *)&pl->pos, (SVECTOR *)&((StgMove *)rec)->pos);
    func_8002FFC4((s16 *)pos, (s32 *)((u8 *)rec + 0x3D0) /* PS1-layout */, (bearing + ((rand() & 3) << 5)) & 0xFFF, dist * 0x10, 0, 0);
    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 5;
        fx->f2 = 0x10;
        fx->f3 = 0;
        fx->f0C = 0;
        fx->f38 = *pos;
        fx->f38.y = -1;
    }
    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 5;
        fx->f2 = 0x10;
        fx->f3 = 1;
        fx->f0C = 0;
        fx->f38 = *pos;
        fx->f38.y = -1;
    }
    func_800398F8(0x10, 0x400, 0x2000, (s16 *)((u8 *)rec + 0x14)); /* PS1-layout: position at +0x14 */
    func_80115068(1, 0, 8, pos);
}

/* Effect emitter, one tick: every 16th call allocates a kind-5 effect record (func_80031618), sets the
 * emitter point to the record's position moved 0x1000 ahead along heading f56, and starts the effect at
 * the record's own position with y = -1 (f0C = 2 when the sub-record's fDA is -1, else 1). */
void func_80106E4C(StgRec *rec) {
    StgSub380 *sub = (StgSub380 *)((u8 *)rec + 0x380); /* PS1-layout */
    StgFx *fx;

    if (sub->fx_timer == 0) {
        fx = (StgFx *)func_80031618();
        if (fx != NULL) {
            sub->fx_pos = ((StgMove *)rec)->pos;
            sub->fx_fix = ((StgMove *)rec)->fix;
            func_8002FFC4((s16 *)&sub->fx_pos, (s32 *)&sub->fx_fix, rec->f56, 0x1000, 0, 0);
            fx->kind = 5;
            fx->f2 = 0x10;
            fx->f3 = 1;
            if (sub->fDA != -1) {
                fx->f0C = 1;
            } else {
                fx->f0C = 2;
            }
            fx->f38 = ((StgMove *)rec)->pos;
            fx->f38.y = -1;
        }
    }
    sub->fx_timer = (sub->fx_timer + 1) & 0xF;
}

/* Copies pos into the work area at +0x3C8 and the triple at +0x1C into +0x3D0, moves it by 0x1000
 * along f56 with func_8002FFC4 and fills two effects from func_80031618 when non-NULL (kind 5, f2
 * 0x10, f3 0 and 1, f0C 0, f38 = that position with y set to -1). Then calls func_80115068(1, 0,
 * 8, that position). */
void func_80106F6C(StgRec *rec) {
    StgPos *pos;
    s32 *fix;
    StgFx *fx;

    *(StgPos *)((u8 *)rec + 0x3C8) = ((StgMove *)rec)->pos; /* PS1-layout */
    *(StgPos32 *)((u8 *)rec + 0x3D0) = *(StgPos32 *)((u8 *)rec + 0x1C); /* PS1-layout */
    pos = (StgPos *)((u8 *)rec + 0x3C8);                     /* PS1-layout */
    fix = (s32 *)((u8 *)rec + 0x3D0);                        /* PS1-layout */
    func_8002FFC4((s16 *)pos, fix, rec->f56, 0x1000, 0, 0);
    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 5;
        fx->f2 = 0x10;
        fx->f3 = 0;
        fx->f0C = 0;
        fx->f38 = *pos;
        fx->f38.y = -1;
    }
    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 5;
        fx->f2 = 0x10;
        fx->f3 = 1;
        fx->f0C = 0;
        fx->f38 = *pos;
        fx->f38.y = -1;
    }
    func_80115068(1, 0, 8, pos);
}

/* One call: func_801053B0(rec). */
void func_801070B0(void *rec) {
    func_801053B0(rec);
}

extern u32 D_8011ABEC[];

/* Calls the handler D_8011ABEC[f09] with the record and the address of the block at +0x380, then
 * calls func_80032488 on the record when f0D is 0. */
void func_801070D0(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;

    PS1_FN(StgFn2, D_8011ABEC[rec->f09])(rec, (s32 *)((u8 *)rec + 0x380) /* PS1-layout */);
    if (rec->f0D == 0) {
        func_80032488(rec);
    }
}

/* Writes 0x02000200 into f158 and 0x42100200 into the word at +0x15C, sets mask 0x02 of f00, calls
 * func_8002F9C4(rec, &f03) and func_800322A8(rec, 0, 0), then clears f0D, sets f09 to 1 and state
 * to 0. unused is unused. */
#ifdef NON_MATCHING
void func_80107130(StgRec *rec, s32 *unused) {
    rec->f158 = 0x02000200;
    /* device: cast word store at +0x15C, refused 2026-11-04 */
    *(u32 *)((u8 *)rec + 0x15C) /* PS1-layout */ = 0x42100200; /* PS1-layout: f15C and f15E as one word */
    rec->f00 |= 2;
    func_8002F9C4((u8 *)rec, &rec->f03);
    func_800322A8((u8 *)rec, 0, 0);
    rec->f0D = 0;
    rec->f09 = 1;
    rec->state = 0;
}
#else
INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text_80101270", func_80107130);
#endif

/* When state is 0, adds 2 to pos.x and subtracts 1 from pos.y. unused is unused. */
void func_801071A0(StgRec *rec, s32 *unused) {
    if (rec->state == 0) {
        rec->pos.x = rec->pos.x + 2;
        rec->pos.y = rec->pos.y - 1;
    }
}

extern u8 D_8011ABFC[];
u8 *Stg_rowtab_create(StgRec *owner, s8 count_arg, s32 first_word);

/* Initialise the record, clear six slot markers, and create its three-row table. */
#ifdef NON_MATCHING
typedef struct { u32 f158, f15C; } StgInitWords;
STATIC_ASSERT(sizeof(StgInitWords) == 8, stginitwords_size);
void func_801071D0(StgRec *rec, s32 *table_out) {
    u8 *table;
    u32 i;

    StgInitWords *words = (StgInitWords *)((u8 *)rec + 0x158); /* PS1-layout */
    words->f158 = 0x02000200;
    words->f15C = 0x42100200;
    rec->f00 |= 2;
    func_8002F9C4((u8 *)rec, &rec->f03);
    func_800322A8((u8 *)rec, 0, 0);
    for (i = 3; i < 9; i++) {
        ((s8 *)rec)[0xFB + 4 * i] = -1; /* PS1-layout: absent marker in slots 3..8 */
    }
    rec->f09 = 3;
    rec->state = 0;
    ((u8 *)rec)[0xD]++; /* PS1-layout: byte increment wraps */
    table = Stg_rowtab_create(rec, 3, (s32)PS1_A(D_8011ABFC));
    *table_out = (s32)PS1_A(table);
    table[0xC] = 7; /* PS1-layout: NULL writes to 0xC on PS1; the PC crashes. */
}
#else
INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text_80101270", func_801071D0);
#endif

/* Empty handler; its arguments are unused and it makes no calls.
 * The owning object is unidentified. */
void func_80107298(StgRec *unused, s32 *unused1) {}

extern u32 D_8011B170[];

/* Runs the state handler of a stage record: calls the function that the table D_8011B170 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_801072A0(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_8011B170[obj->f08])(obj);
}

/* The block at 0x348 of the record as this initialiser keeps its address in a register (PS1-layout: offsets from 0x348 in the comments; StgRec's sub, f350, f352,
 * f354 and f368). */
typedef struct {
    u16 flags;      /* 0x00 */
    u8 pad2[0x6];
    s16 f8;         /* 0x08 (StgRec f350) */
    u16 fA;         /* 0x0A (StgRec f352) */
    StgPos pos;     /* 0x0C (StgRec f354) */
    u8 pad14[0xC];
    u16 f20;        /* 0x20 (StgRec f368) */
} StgSub348;
STATIC_ASSERT(sizeof(StgSub348) == 0x22, stgsub348_size);
extern u8 D_8011B164[];
void Stg_near_actor_step(StgRec *);
/* Set-up of a "near actor", a stage object that is stepped, drawn and tested for collision only while the player is near (every stage overlay with such
 * objects carries a copy of this function and of Stg_near_actor_step; identical asm: tools/families.py). Sets bit 1 of the flag byte f00 and registers the record
 * with func_8002F9C4 (passing the address of f03 when f03 is non-zero, else 0; what that does is not read). The kind f02 picks two 16-bit size words: f158 holds
 * the pair and f15C the second one (kind 0x26: 0x1D7; 0x24, 0x30, 0x42, 0x53, 0x5C, 0x44: 0x21A; 0x5E: 0x1C0 and 0x180; any other kind: 0x200). Sets the tint
 * f15E to 0x4210. Fills the block at 0x348 (StgSub348): flags = 2, f8 = 0, the half-width f368 of the near box (0x2710 when bit 4 of f0D is set, else 0x1388), a
 * copy of the position and the heading f56. Then points f10 at a stage-local table, clears f54, f58, f44, f48, f6E, fB0, fB2 and f78, sets f08 = 1 (the state
 * of the table whose handler is Stg_near_actor_step), state = 0, f0B = 0 and f09 = f0D & 7 (the mode), starts animation 0 (func_800322A8) and runs
 * Stg_near_actor_step once. Argument: the actor record. Returns nothing.
 * FUNCTIONAL: the 0x22-byte StgSub348 view over StgRec's sub, f350, f352, f354 and f368 is a sub-record view whose layout is not honest
 * (D7, refused); the typed StgRec fields give 37 differing lines (428 vs 448 B, 2026-11-08). */
#ifdef NON_MATCHING
void Stg_near_actor_init(StgRec *actor) {
    /* device: overlapping sub-record view held in a register (D7), refused */
    StgSub348 *sub = (StgSub348 *)((u8 *)actor + 0x348); /* PS1-layout */
    u32 size_b;
    u32 kind;

    actor->f00 |= 2;
    if (actor->f03 != 0) {
        func_8002F9C4((u8 *)actor, &actor->f03);
    } else {
        func_8002F9C4((u8 *)actor, 0);
    }
    kind = actor->f02;
    if (kind == 0x26) {
        actor->f158 = 0x1D701D7;
        size_b = 0x1D7;
    } else if (kind == 0x24 || kind == 0x30 || kind == 0x42 || kind == 0x53 || kind == 0x5C || kind == 0x44) {
        actor->f158 = 0x21A021A;
        size_b = 0x21A;
    } else if (kind == 0x5E) {
        actor->f158 = 0x20001C0;
        size_b = 0x180;
    } else {
        actor->f158 = 0x2000200;
        size_b = 0x200;
    }
    STG_SET_SCALEZ_COLOUR(actor, size_b, 0); /* f15E is set again below */
    actor->f15E = 0x4210;
    sub->flags = 2;
    sub->f8 = 0;
    /* f0D read twice: caching it in a local gives 16 differing lines (448 -> 444 B) (formlint) */
    if (actor->f0D & 0x10) {
        sub->f20 = 0x2710;
    } else {
        sub->f20 = 0x1388;
    }
    sub->pos = actor->pos;
    sub->fA = actor->f56;
    actor->f10 = PS1_A(D_8011B164);
    actor->f54 = 0;
    actor->f58 = 0;
    actor->f44 = 0;
    actor->f48 = 0;
    actor->f6E = 0;
    actor->fB0 = 0;
    actor->fB2 = 0;
    actor->f78 = 0;
    actor->f08 = 1;
    actor->state = 0;
    actor->f0B = 0;
    actor->f09 = actor->f0D & 7;
    func_800322A8((u8 *)actor, 0, 0);
    Stg_near_actor_step(actor);
}
#else
INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text_80101270", Stg_near_actor_init);
#endif

void func_8002C8CC(u8 *actor, s32 flags8, s32 div64, s32 top2);
u8 func_80109C08(StgRec *, s32, s32);
void func_80109A60(StgRec *);
s32 func_80048E6C(u8 *);
extern s32 D_8011AC14[];
extern u32 D_8011B17C[];

/* An actor's per-frame step while the player is near (state 1 of the state table; Stg_near_actor_init runs it once at the end of its set-up): only when the player
 * is inside the box of half-width f368 around the actor (func_80109C08 with no look-ahead) it keeps last frame's animation number (fAD = fAC), copies the position,
 * the fixed-point position and the rotation to their second copies, resets the tint f15E to 0x4210, calls func_80109A60 when the sub-record's flag 2 is set, runs the
 * mode handler D_8011B17C[f09], puts the height f16/f20 on the ground (func_80048E6C) unless bit 0x20 of f0D is set, starts the new animation (func_800322A8) when fAC
 * changed or else steps the current one (func_80032488), draws with the three words of the row D_8011AC14[f02] (func_8002C8CC) when flag 2 of byte f00 is set, and
 * queues the collision test (func_80051B68) with kind 1, or 3 when the sub-record's flag 2 is clear. Argument: the actor record. The same function in every stage
 * overlay that has near actors (identical asm: tools/families.py); the two calls with the two kinds stay two calls, a single call with a ternary or a variable
 * for the kind changes 5 lines and the size (440 B vs 444 B). */
void Stg_near_actor_step(StgRec *actor) {
    s32 *shape = D_8011AC14 + actor->f02 * 3;
    StgSub *sub = &actor->sub;

    if (func_80109C08(actor, 0, actor->f368)) {
        actor->fAD = actor->fAC;
        ((StgMove *)actor)->pos2 = ((StgMove *)actor)->pos;
        ((StgMove *)actor)->fix2 = ((StgMove *)actor)->fix;
        ((StgMove *)actor)->rot2 = ((StgMove *)actor)->rot;
        actor->f15E = 0x4210;
        if (sub->flags & 2) {
            func_80109A60(actor);
        }
        PS1_FN(StgFn, D_8011B17C[actor->f09])(actor);
        if (!(actor->f0D & 0x20)) {
            actor->pos.y = func_80048E6C((u8 *)actor);
            ((StgMove *)actor)->fix.y = (s32)((u32)actor->pos.y << 0x10);
        }
        /* the original reads fAC unsigned here (lbu), though it is the signed field elsewhere: the casts keep that load */
        if (actor->fAD != (u8)actor->fAC) {
            func_800322A8((u8 *)actor, (u8)actor->fAC, 0);
        } else {
            func_80032488(actor);
        }
        if (actor->f00 & 2) {
            func_8002C8CC((u8 *)actor, shape[0], shape[1], shape[2]);
        }
        /* the call is repeated in both arms: one call with a selected second argument changes five lines and the size */
        if (sub->flags & 2) {
            func_80051B68((u8 *)actor, 1, -1, 0);
        } else {
            func_80051B68((u8 *)actor, 3, -1, 0);
        }
    }
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of func_80031824, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_80107658(StgRec *rec) {
    func_80031824((u8 *)rec);
}

extern u32 D_8011B1A0[];

/* Runs the state handler of a stage record: calls the function that the table D_8011B1A0 holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void func_80107678(StgRec *obj) {
    PS1_FN(StgFn, D_8011B1A0[obj->state])(obj);
}

extern u8 D_8011B1B0[][16];
s32 func_80109B68(s32);
/* Sets fAC from func_80109B68(f02), f350 from a random entry (rand() & 0xF) of the row of
 * D_8011B1B0 picked by f0E & 3, and increments state. */
void func_801076B4(StgRec *rec) {
    u8 *row = D_8011B1B0[rec->f0E & 3];

    rec->fAC = func_80109B68(rec->f02);
    rec->f350 = row[rand() & 0xF];
    rec->state++;
}

s32 func_80109AC8(s32);

/* Decrements f350; when that reaches 0, sets f350 to 0x78 if f02 is 0x49 (else 1), sets fAC from
 * func_80109AC8(f02) and increments state. */
void func_80107724(StgRec *rec) {
    rec->f350--;
    if (rec->f350 == 0) {
        if (rec->f02 == 0x49) {
            rec->f350 = 0x78;
        } else {
            rec->f350 = 1;
        }
        rec->fAC = func_80109AC8(rec->f02);
        rec->state++;
    }
}

/* When f350 is 0, or after decrementing it reaches 0, and fA7 is negative: if f02 is 0x49 sets fAC
 * to 9 and increments state, else sets state to 0. f350 is not decremented when it is already 0. */
void func_80107798(StgRec *rec) {
    if (rec->f350 == 0 || --rec->f350 == 0) {
        if (rec->fA7 < 0) {
            if (rec->f02 == 0x49) {
                rec->fAC = 9;
                rec->state++;
            } else {
                rec->state = 0;
            }
        }
    }
}

/* Sets state to 0 when fA7 is negative. */
void func_80107800(StgRec *rec) {
    if (rec->fA7 < 0) {
        rec->state = 0;
    }
}

extern u32 D_8011B1F0[];

/* Runs the state handler of a stage record: calls the function that the table D_8011B1F0 holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void func_8010781C(StgRec *obj) {
    PS1_FN(StgFn, D_8011B1F0[obj->state])(obj);
}

s16 func_80109BB8(StgRec *, s32);

/* Sets f35C to 0, f35E and f366 to f0E * 8, f44 from func_80109BB8(rec, 1), f46 and f48 to 0, and
 * increments state. */
void func_80107858(StgRec *rec) {
    rec->f35C = 0;
    rec->f35E = rec->f366 = rec->f0E * 8;
    rec->f44 = func_80109BB8(rec, 1);
    rec->f46 = 0;
    rec->f48 = 0;
    rec->state++;
}

extern u8 D_8011B25C[][16];
extern u8 D_8011B21C[];
s32 func_80109B78(u8);
extern u8 D_8011B27C[];
/* Picks s from D_8011B21C, indexed by (f0D & 0x30) plus a random 0..15. Case 0 sets fAC from
 * func_80109B78(f02) and f44 from func_80109BB8(rec, 1). Case 1 sets fAC from func_80109B68(f02)
 * and uses row 1 of D_8011B25C. Otherwise, if the tail's f16 equals (s16)f1E, s becomes 0xFF; else
 * sets fAC from func_80109B78(f02), f64 from the tail's fA (plus 0x800, masked 0xFFF, when f14 is
 * 0) and uses D_8011B27C. Always stores a random entry of the row in the tail's f8; adds s + 1 to
 * state unless s is 0xFF. */
void func_801078B0(StgRec *arg0) {
    StgSubTail *t;
    u8 *row = D_8011B25C[0];
    u8 *idx = D_8011B21C + ((u8)arg0->f0D & 0x30);
    u8 s;

    s = idx[rand() & 0xF];
    t = (StgSubTail *)&arg0->sub;
    switch (s) {
    case 0:
        arg0->fAC = func_80109B78(arg0->f02);
        arg0->f44 = func_80109BB8(arg0, 1);
        break;
    case 1:
        arg0->fAC = func_80109B68(arg0->f02);
        row = D_8011B25C[1];
        break;
    default:
        if (t->f16 == (s16)t->f1E) {
            s = 0xFF;
            break;
        }
        arg0->fAC = func_80109B78(arg0->f02);
        arg0->f64 = (t->f14 != 0) ? t->fA : (t->fA + 0x800) & 0xFFF;
        row = D_8011B27C;
        break;
    }
    t->f8 = row[rand() & 0xF];
    if (s != 0xFF) {
        s32 st = arg0->state + 1;

        arg0->state = s + st;
    }
}
/* Calls func_8002FEA4(rec, f44, 0, 0). If --f35E is 0, sets f64 to the low nibble of f0F (f35C
 * nonzero) or the high nibble (else), shifted left 8, and state to 5. Else if --f350 is 0 sets
 * state to 1. Else, when func_80109C08(rec, 0x40, 0x64) is nonzero, sets fAC from
 * func_80109B68(f02), f350 to 0x3C and state to 9. */
void func_80107A14(StgRec *arg0) {
    func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
    if (--arg0->f35E == 0) {
        arg0->f64 = ((arg0->f35C != 0) ? ((u8)arg0->f0F & 0xF) : ((u8)arg0->f0F >> 4)) << 8;
        arg0->state = 5;
    } else if (--arg0->f350 == 0) {
        arg0->state = 1;
    } else if (func_80109C08(arg0, 0x40, 0x64) != 0) {
        arg0->fAC = func_80109B68(arg0->f02);
        arg0->f350 = 0x3C;
        arg0->state = 9;
    }
}

/* Countdown step: decrements the halfword at offset 0x350 of a stage record and, when it reaches zero, sets the record's state byte (offset 0x0A) to 1. */
void func_80107AF8(StgRec *hdr) {
    u8 *obj = (u8 *)hdr;
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(obj + 0x350) == 0) {
        obj[0xA] = 1; /* PS1-layout */
    }
}

s32 func_80031D5C(s32, s32, s32);

/* Takes the turn func_80031D5C(f64, f56, 0x40). When it is 0, sets state to 1, flips f35C (1 -
 * f35C) and sets f35E to f366 - f35E. Always adds the turn to f56, masked 0xFFF. */
void func_80107B20(StgRec *rec) {
    s16 delta;

    delta = func_80031D5C(rec->f64, rec->f56, 0x40);
    if (delta == 0) {
        rec->state = 1;
        rec->f35C = 1 - rec->f35C;
        rec->f35E = rec->f366 - rec->f35E;
    }
    rec->f56 = (rec->f56 + delta) & 0xFFF;
}

/* Takes the turn func_80031D5C(f64, f56, 0x40). When it is 0, sets f350 to 0x14, fAC from
 * func_80109B68(f02) and increments state. Always adds the turn to f56, masked 0xFFF. */
void func_80107B9C(StgRec *rec) {
    s16 delta = func_80031D5C(rec->f64, rec->f56, 0x40);

    if (delta == 0) {
        rec->f350 = 0x14;
        rec->fAC = func_80109B68(rec->f02);
        rec->state++;
    }
    rec->f56 = (rec->f56 + delta) & 0xFFF;
}

s32 func_80109AC8(s32);

/* Decrements f350; when it reaches 0, sets fAC from func_80109AC8(f02), f350 to 0x46 and
 * increments state. */
void func_80107C18(StgRec *rec) {
    rec->f350--;
    if (rec->f350 == 0) {
        rec->fAC = func_80109AC8(rec->f02);
        rec->f350 = 0x46;
        rec->state++;
    }
}

s32 func_80109B78(u8);
/* When fA7 is negative and f02 is not 0x49, sets fAC from func_80109B68(f02). Then, when the
 * tail's --f8 reaches 0: if f02 is 0x49 sets fAC to 9 and state to 10, else sets fAC from
 * func_80109B78(f02) and increments state; in both cases sets f64 from the tail's fA (plus 0x800,
 * masked 0xFFF, when f14 is 0) and copies the tail's f1E to f16. */
void func_80107C7C(StgRec *arg0) {
    StgSubTail *t = (StgSubTail *)&arg0->sub;

    if (arg0->fA7 < 0 && arg0->f02 != 0x49) {
        arg0->fAC = func_80109B68(arg0->f02);
    }
    if (--t->f8 == 0) {
        if (arg0->f02 == 0x49) {
            arg0->fAC = 9;
            arg0->state = 10;
        } else {
            arg0->fAC = func_80109B78(arg0->f02);
            arg0->state++;
        }
        arg0->f64 = (t->f14 != 0) ? t->fA : (t->fA + 0x800) & 0xFFF;
        t->f16 = t->f1E;
    }
}

/* Adds the turn func_80031D5C(f64, f56, 0x40) to f56 (masked 0xFFF). When the turn is 0, sets
 * state to 1; when f35C is nonzero also copies f354 into pos, sets the fix triple to pos << 16 and
 * f56 from f352; then flips f35C (1 - f35C). */
void func_80107D64(StgRec *arg0) {
    StgMove *m = (StgMove *)arg0;
    s16 delta = func_80031D5C(arg0->f64, arg0->f56, 0x40);

    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
    if (delta == 0) {
        arg0->state = 1;
        if (arg0->f35C != 0) {
            arg0->pos = arg0->f354;
            m->fix.x = (s32)((u32)m->pos.x << 16);
            m->fix.y = (s32)((u32)m->pos.y << 16);
            m->fix.z = (s32)((u32)m->pos.z << 16);
            arg0->f56 = arg0->f352;
        }
        arg0->f35C = 1 - arg0->f35C;
    }
}

s32 func_80109B78(u8);
/* When --f350 reaches 0: if func_80109C08(rec, 0x40, 0x64) is nonzero, then if f35E >= f366 - 5
 * reloads f350 with 0x3C, else sets fAC from func_80109B78(f02), state to 4 and f64 to f56 + 0x800
 * (masked 0xFFF); if it returns 0, sets state to 1. */
void func_80107E20(StgRec *rec) {
    if (--rec->f350 == 0) {
        if (func_80109C08(rec, 0x40, 0x64)) {
            if (rec->f35E >= rec->f366 - 5) {
                rec->f350 = 0x3C;
            } else {
                rec->fAC = func_80109B78(rec->f02);
                rec->state = 4;
                rec->f64 = (rec->f56 + 0x800) & 0xFFF;
            }
        } else {
            rec->state = 1;
        }
    }
}

s32 func_80109B78(u8);

/* When fA7 is negative, sets state to 8 and fAC from func_80109B78(f02). */
void func_80107EC4(StgRec *rec) {
    if (rec->fA7 < 0) {
        rec->state = 8;
        rec->fAC = func_80109B78(rec->f02);
    }
}

extern u32 D_8011B28C[];

/* Runs the state handler of a stage record: calls the function that the table D_8011B28C holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void func_80107F08(StgRec *obj) {
    PS1_FN(StgFn, D_8011B28C[obj->state])(obj);
}

/* Sets f35C, f35E, f362, f46 and f48 to 0, f360 and f366 to f0E << 3, and increments state. */
void func_80107F44(StgRec *arg0) {
    u8 state = arg0->state;
    u8 e = arg0->f0E;
    s16 v;
    arg0->f35C = 0;
    arg0->f35E = 0;
    arg0->f362 = 0;
    arg0->f46 = 0;
    arg0->f48 = 0;
    state++;
    v = e << 3;
    arg0->f366 = v;
    arg0->f360 = v;
    arg0->state = state;
}

extern u8 D_8011B2B8[][16];
extern u8 D_8011B2A8[];
/* Tail fields used by the random action chooser (PS1-layout, offsets from record +0x348). */
typedef struct {
    u8 pad0[8];
    s16 countdown; /* +0x08: countdown, record +0x350 */
    u8 padA[12];
    s16 f16;     /* +0x16: record +0x35E */
    u8 pad18[4];
    s16 heading;  /* +0x1C: heading, record +0x364 */
} StgChoiceTail;
PS1_LAYOUT(StgChoiceTail, 0x1E);

/* Chooses a state action from D_8011B2A8, updating the actor's animation and turn target.
 * Case 0 uses f35E and mask 0x08 of f0D; case 2 stores the opposite heading.
 * A second random draw from the selected D_8011B2B8 row sets the countdown.
 * The actor and table meanings are unknown, so their address names remain. */
#ifdef NON_MATCHING
/* FUNCTIONAL: the one-use countdowns table pointer is formed before rand() and read once after it (D7, refused); the integer row form does not match. */
void func_80107F78(StgRec *rec) {
    StgChoiceTail *tail;
    u8 *countdowns = D_8011B2B8[0];
    s32 action = D_8011B2A8[rand() & 0xF];

    tail = (StgChoiceTail *)((u8 *)rec + 0x348); /* PS1-layout: f16, heading and countdown are distinct fields (D7 ruling). */
    switch (action) {
    case 0:
        if (tail->f16 == 0) {
            rec->state++;
        } else {
            rec->state += 2;
        }
        if (rec->f0D & 8) {
            rec->f44 = func_80109BB8(rec, 2);
            rec->fAC = 2;
        } else {
            rec->f44 = func_80109BB8(rec, 1);
            rec->fAC = func_80109B78(rec->f02);
        }
        countdowns = D_8011B2B8[0];
        break;
    case 1:
        rec->fAC = func_80109B68(rec->f02);
        countdowns = D_8011B2B8[1];
        rec->state += 3;
        break;
    case 2:
        rec->fAC = func_80109B78(rec->f02);
        countdowns = D_8011B2B8[2];
        tail->heading = (rec->f56 + 0x800) & 0xFFF;
        rec->state += 4;
        break;
    }
    tail->countdown = countdowns[rand() & 0xF];
}
#else
INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text_80101270", func_80107F78);
#endif

/* If f362 is 0: when f35C is 0 and f360 == f366, sets f56 from f352 and pos from f354 and sets the
 * fix triple to pos << 16; otherwise skips straight to the step. If f362 is nonzero: when the
 * tail's f14 is 0 and f18 is 1, sets f56 to the tail's fA + 0x800 (masked 0xFFF), pos from the
 * tail's +0xC and the fix triple to pos << 16. Step: func_8002FEA4(rec, f44, 0, 0), then --f18; at
 * 0 sets f64 to f56 + 0x800 (masked 0xFFF), flips f16 and sets state to 1; else --f8: at 0 sets
 * state to 1, else when func_80109C08(rec, 0x40, 0x64) is nonzero sets fAC from
 * func_80109B68(f02), f8 to 0x3C and state to 6. */
void func_801080E4(StgRec *rec) {
    StgSubTail *tail;

    tail = (StgSubTail *)((u8 *)rec + 0x348); /* PS1-layout: the tail of the record from +0x348 */
    if (rec->f362 == 0) {
        if ((rec->f35C == 0) && (rec->f360 == rec->f366)) {
            rec->f56 = rec->f352;
            rec->pos = rec->f354;
            goto snap;
        }
        /* codegen: the original reloads f362 through the tail pointer (+0x1A, same halfword as rec->f362, so this is always true here); rec->f362 compiles
         * differently, and StgSubTail has no f1A field */
        if (*(s16 *)((u8 *)tail + 0x1A) == 0) { /* PS1-layout */
            goto step;
        }
    }
    if (tail->f14 == 0) {
        if (tail->f18 == 1) {
            rec->f56 = (tail->fA + 0x800) & 0xFFF;
            rec->pos = *(StgPos *)((u8 *)tail + 0xC); /* PS1-layout */
snap:
            rec->f1C = (s32)((u32)(s32)rec->pos.x << 16);
            rec->f20 = (u32)(s32)rec->pos.y << 16; /* the position's y, between x and z */
            rec->f24 = (u32)(s32)rec->pos.z << 16;
        }
    }
step:
    func_8002FEA4((u8 *)rec, rec->f44, 0, 0);
    tail->f18--;
    if (tail->f18 == 0) {
        rec->f64 = (rec->f56 + 0x800) & 0xFFF;
        tail->f16 = 1 - tail->f16;
        rec->state = 1;
    } else {
        tail->f8--;
        if (tail->f8 == 0) {
            rec->state = 1;
        } else if (func_80109C08(rec, 0x40, 0x64)) {
            rec->fAC = func_80109B68(rec->f02);
            tail->f8 = 0x3C;
            rec->state = 6;
        }
    }
}

/* Stg_turn_step: heading step of a stage record, a mode handler the overlay's handler table calls with the record (obj). turn is the shortest signed turn
 * func_80031D5C returns for the record's f64, its heading f56 and the byte f0F; it is made non-negative when f362 is 0 and non-positive otherwise. A zero
 * turn flips two flags of the tail block at +0x348 (f14 and f16 each become 1 - f), copies the tail's f1E to f18 and sets state 1; otherwise a countdown in
 * the tail (f8) ends in state 1, or, when func_80109C08(obj, 0x40, 0x64) reports a hit, the countdown is reloaded with 0x3C, fAC gets func_80109B68(f02),
 * state 6 is set and the function returns. In the other cases the heading f56 advances by turn (mod 0x1000) and func_8002FEA4 is called with the record, f44,
 * 0 and 0. What the tail flags and the countdown stand for is not known. */
void Stg_turn_step(StgRec *obj) {
    StgSubTail *tail;
    s32 turn;

    turn = func_80031D5C(obj->f64, obj->f56, (s8)obj->f0F);
    tail = (StgSubTail *)((u8 *)obj + 0x348); /* PS1-layout: the tail of the record from +0x348 */
    if (obj->f362 == 0 ? (s16)turn < 0 : (s16)turn > 0) { /* codegen: one combined condition and one negation reproduce the original branch layout; two nested ifs do not */
        turn = -turn;
    }
    if ((s16)turn == 0) {
        tail->f14 = 1 - tail->f14;
        tail->f18 = tail->f1E;
        tail->f16 = 1 - tail->f16;
        obj->state = 1;
    } else if (--tail->f8 == 0) {
        obj->state = 1;
    } else if (func_80109C08(obj, 0x40, 0x64) & 0xFF) {
        obj->fAC = func_80109B68(obj->f02);
        tail->f8 = 0x3C;
        obj->state = 6;
        return;
    }
    obj->f56 = (obj->f56 + (s16)turn) & 0xFFF;
    func_8002FEA4((u8 *)obj, obj->f44, 0, 0);
}

/* Countdown step: decrements the halfword at offset 0x350 of a stage record and, when it reaches zero, sets the record's state byte (offset 0x0A) to 1. */
void func_801083E8(StgRec *hdr) {
    u8 *obj = (u8 *)hdr;
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(obj + 0x350) == 0) {
        obj[0xA] = 1; /* PS1-layout */
    }
}

/* Takes the turn func_80031D5C(f364, f56, f350). When it is 0, flips f35C if f35E is nonzero, sets
 * state to 1, flips f362 (1 - f362) and sets f360 to f366 - f360 + 1. Always adds the turn to f56,
 * masked 0xFFF. */
void func_80108410(StgRec *rec) {
    s32 delta = func_80031D5C(rec->f364, rec->f56, rec->f350);

    if ((s16)delta == 0) {
        if (rec->f35E != 0) {
            rec->f35C = 1 - rec->f35C;
        }
        rec->state = 1;
        rec->f362 = 1 - rec->f362;
        rec->f360 = rec->f366 - rec->f360 + 1;
    }
    rec->f56 = (rec->f56 + (s16)delta) & 0xFFF;
}

/* When --f350 reaches 0: if func_80109C08(rec, 0x40, 0x64) is nonzero, sets fAC from
 * func_80109B78(f02), f350 to 0x64, state to 5 and f364 to f56 + 0x800 (masked 0xFFF); else sets
 * state to 1. */
void func_801084B8(StgRec *rec) {
    if (--rec->f350 == 0) {
        if (func_80109C08(rec, 0x40, 0x64)) {
            rec->fAC = func_80109B78(rec->f02);
            rec->f350 = 0x64;
            rec->state = 5;
            rec->f364 = (rec->f56 + 0x800) & 0xFFF;
        } else {
            rec->state = 1;
        }
    }
}

extern u32 D_8011B2E8[];

/* Runs the state handler of a stage record: calls the function that the table D_8011B2E8 holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void func_80108544(StgRec *obj) {
    PS1_FN(StgFn, D_8011B2E8[obj->state])(obj);
}

/* Sets f44 from func_80109BB8(rec, 1), f46 and f48 to 0, f35C to f0E * 0x10, f35E to f0F * 0x10,
 * and increments state. */
void func_80108580(StgRec *rec) {
    rec->f44 = func_80109BB8(rec, 1);
    rec->f46 = 0;
    rec->f48 = 0;
    rec->f35C = rec->f0E * 0x10;
    rec->f35E = rec->f0F * 0x10;
    rec->state++;
}

/* The tail at 0x348 of the record as func_8010E73C sees it (PS1-layout: offsets from 0x348 in the comments): the home position at +0xC (StgRec f354) and the
 * box half-sizes at +0x14 / +0x16 (f35C / f35E) read unsigned around it, the countdown at +8 (f350) and the flag at +0x1E (f366). */
typedef struct {
    u8 pad0[0x8];
    s16 f8;         /* 0x08 (StgRec f350) */
    u8 padA[0x2];
    StgPos pos;     /* 0x0C (StgRec f354) */
    u16 f14;        /* 0x14 (StgRec f35C) */
    u16 f16;        /* 0x16 (StgRec f35E) */
    u8 pad18[0x6];
    u16 f1E;        /* 0x1E (StgRec f366) */
} StgSubBox;
PS1_LAYOUT(StgSubBox, 0x20);
extern u8 D_8011B314[];
extern u8 D_8011B334[];
extern u8 D_8011B304[];
extern u8 D_8011B324[];
extern u8 D_8011B344[];
/* Picks the next action of the st05 enemy from a random row (D_8011B314 for kind 0x2A, else D_8011B304): 0 = walk (toward the player, func_80109B78, or
 * away when f0D bit 3 or a second random row says so), 1 = turn (func_80109B68), 2 = return to the home position when the object is outside its box
 * (else nothing), 3 = turn to a random heading and set f366; then draws the countdown f350 from D_8011B344 and adds the action to the state.
 * The same function as st05's func_8010E73C (identical asm: tools/families.py). */
void func_801085DC(StgRec *rec) {
    StgSubBox *t = (StgSubBox *)((u8 *)rec + 0x348); /* PS1-layout */
    u8 *row;
    u8 *away;
    u8 *wait;
    s32 hx;
    s32 hz;
    u16 dx; /* u16: the box test is unsigned on the halfword (andi at the compare); widening dx changes 32 lines (552 -> 548 B), dz 22 */
    u16 dz;
    u8 s;   /* u8: the row byte is kept narrow (andi 0xFF at the 0xFF test); widening it changes 33 lines (552 -> 548 B) */

    if (rec->f02 == 0x2A) {
        row = D_8011B314;
        away = D_8011B334;
        wait = D_8011B344; /* set in each arm: cc1 cross-jumps the two loads to the join, before rand() (one assignment after the if is scheduled after the call) */
    } else {
        row = D_8011B304;
        away = D_8011B324;
        wait = D_8011B344;
    }
    s = row[rand() & 0xF];
    switch (s) {
    case 0:
        if ((rec->f0D & 8) || away[rand() & 0xF] != 0) {
            rec->fAC = 2;
            rec->f44 = func_80109BB8(rec, 2);
        } else {
            rec->fAC = func_80109B78(rec->f02);
            rec->f44 = func_80109BB8(rec, 1);
        }
        break;
    case 1:
        rec->fAC = func_80109B68(rec->f02);
        break;
    case 2:
        hx = t->f14;
        hz = t->f16;
        dx = rec->pos.x - t->pos.x + ((s16)hx >> 1);
        dz = rec->pos.z - t->pos.z + ((s16)hz >> 1);
        if (dx < (s16)hx && dz < (s16)hz) {
            rec->f44 = func_80109BB8(rec, 1);
            rec->fAC = 2;
        } else {
            s = 0xFF;
        }
        break;
    default:
        rec->f64 = rand() & 0xFFF;
        rec->fAC = func_80109B78(rec->f02);
        t->f1E = 1;
        break;
    }
    t->f8 = wait[rand() & 0xF];
    if (s != 0xFF) {
        s32 st = rec->state + 1;

        rec->state = s + st;
    }
}

/* When func_80109C08(rec, 0x40, 0x64) is nonzero: if f02 is 0x2A saves state in f360 and fAC in
 * f362 and sets state to 6, else sets state to 1; returns. Otherwise calls func_8002FEA4(rec, f44,
 * 0, 0), then clamps pos.x to f354.x +- f35C and pos.z to the halfword at +0x358 +- f35E: when
 * clamped, sets state to 5 and adds 0xA to the countdown (x: f64 = 0x1000 - f56, f366 = 2, f350;
 * z: f64 = (0x800 - f56) masked 0xFFF, the tail's f1E = 2, f8). Then sets the fix triple to pos <<
 * 16 and sets state to 1 when --f8 reaches 0. */
void func_80108804(StgRec *arg0) {
    StgSubTail *t = (StgSubTail *)((u8 *)arg0 + 0x348); /* PS1-layout */
    /* matching form: separate narrow locals per axis, and the clamp arm written twice (cc1 would otherwise share it and change the registers) */
    s16 lo;
    s16 half;
    s16 cur;
    s16 lo2;
    s16 half2;
    s16 cur2;

    if (func_80109C08(arg0, 0x40, 0x64) & 0xFF) {
        if (arg0->f02 == 0x2A) {
            u8 old = arg0->state;

            arg0->state = 6;
            arg0->f360 = old;
            arg0->f362 = (u8)arg0->fAC;
            return;
        }
        arg0->state = 1;
        return;
    }
    func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
    lo = arg0->f354.x;
    half = arg0->f35C;
    cur = arg0->pos.x;
    if ((lo + half) < cur) {
        arg0->pos.x = lo + half;
        arg0->state = 5;
        arg0->f366 = 2;
        arg0->f64 = 0x1000 - arg0->f56;
        arg0->f350 = arg0->f350 + 0xA;
    } else if (cur < (lo - half)) {
        arg0->pos.x = lo - half;
        arg0->state = 5;
        arg0->f366 = 2;
        arg0->f64 = 0x1000 - arg0->f56;
        arg0->f350 = arg0->f350 + 0xA;
    }
    lo2 = *(s16 *)((u8 *)t + 0x10); /* PS1-layout: halfword at 0x358 */
    half2 = t->f16;
    cur2 = arg0->pos.z;
    if ((lo2 + half2) < cur2) {
        arg0->pos.z = lo2 + half2;
        arg0->state = 5;
        arg0->f64 = (0x800 - arg0->f56) & 0xFFF;
        t->f1E = 2;
        t->f8 = t->f8 + 0xA;
    } else if (cur2 < (lo2 - half2)) {
        arg0->pos.z = lo2 - half2;
        arg0->state = 5;
        arg0->f64 = (0x800 - arg0->f56) & 0xFFF;
        t->f1E = 2;
        t->f8 = t->f8 + 0xA;
    }
    arg0->f1C = (s32)((u32)(s32)arg0->pos.x << 16);
    arg0->f20 = (u32)(s32)arg0->pos.y << 16;
    arg0->f24 = (u32)(s32)arg0->pos.z << 16;
    if (--t->f8 == 0) {
        arg0->state = 1;
    }
}

/* Countdown step: decrements the halfword at offset 0x350 of a stage record and, when it reaches zero, sets the record's state byte (offset 0x0A) to 1. */
void func_801089A4(StgRec *hdr) {
    u8 *obj = (u8 *)hdr;
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(obj + 0x350) == 0) {
        obj[0xA] = 1; /* PS1-layout */
    }
}

/* When func_80109C08(rec, 0x40, 0x64) is nonzero: saves state in f360 and fAC in f362, sets state
 * to 6 and fAC from func_80109B68(f02). Else sets state to 1 when --f350 reaches 0, calls
 * func_8002FEA4(rec, f44, 0, 0) and adds 0x80 to f56 (masked 0xFFF). */
void func_801089CC(StgRec *arg0) {
    if (func_80109C08(arg0, 0x40, 0x64)) {
        arg0->f360 = arg0->state;
        arg0->f362 = (u8)arg0->fAC;
        arg0->state = 6;
        arg0->fAC = func_80109B68(arg0->f02);
    } else {
        if (--arg0->f350 == 0) {
            arg0->state = 1;
        }
        func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
        arg0->f56 = (arg0->f56 + 0x80) & 0xFFF;
    }
}

s32 func_80031D5C(s32, s32, s32);

/* When the turn func_80031D5C(f64, f56, 0x40) is 0, sets state to f366. Always adds the turn to
 * f56, masked 0xFFF. */
void func_80108A74(StgRec *rec) {
    s16 delta;

    delta = func_80031D5C(rec->f64, rec->f56, 0x40);
    if (delta == 0) {
        rec->state = rec->f366;
    }
    rec->f56 = (rec->f56 + delta) & 0xFFF;
}

/* Sets f64 to f56 + 0x800 (masked 0xFFF), fAC from func_80109B78(f02), f366 to 1 and state to 5. */
void func_80108AD8(StgRec *rec) {
    rec->f64 = (rec->f56 + 0x800) & 0xFFF;
    rec->fAC = func_80109B78(rec->f02);
    rec->f366 = 1;
    rec->state = 5;
}

extern u32 D_8011B354[];

/* Runs the state handler of a stage record: calls the function that the table D_8011B354 holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void func_80108B28(StgRec *obj) {
    PS1_FN(StgFn, D_8011B354[obj->sub.cnt])(obj);
}

void func_80063BC8(s32, s32, s32, s32);
/*
 * Sub-state 0 of a stage object's "turn to face the player" routine: a handler picked by the object's sub-state counter
 * obj->sub.cnt (an entry of an overlay's handler table; which object it drives is not read). Every stage overlay that has
 * the routine carries two identical copies, differing only in the stage-local animation helper they call.
 *   - steps sub.cnt on, keeps the current heading f56 in sub.f4 and the animation byte fAC in sub.f2 (the last state puts
 *     the animation back);
 *   - sets fAC to the animation the stage helper picks for the object's kind (f02);
 *   - sets the turn limit sub.f6 to an eighth of the absolute angle from the heading to the player's position
 *     (func_80031BEC with the limit 0x800, so the angle comes back unlimited);
 *   - calls func_80063BC8 with the object's position, 0, 0 and its byte f0C (what that starts is not read).
 * Reads D_800B51C4 (the player's position). Returns nothing.
 */
void func_80108B64(StgRec *obj) {
    StgSub *sub;

    obj->sub.cnt++;
    obj->sub.f4 = obj->f56;
    obj->sub.f2 = obj->fAC;
    obj->fAC = func_80109B68(obj->f02);
    sub = &obj->sub;
    /* (s16) casts kept: removing one gives 4, 8 or 6 differing lines (236 -> 228 B) (formlint) */
    sub->f6 = ((s16)func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)D_800B51C4, obj->f56, 0x800) < 0) ? ((u32)-(s16)func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)D_800B51C4, obj->f56, 0x800) >> 3)
                                                              : ((s16)func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)D_800B51C4, obj->f56, 0x800) >> 3);
    func_80063BC8((s32)PS1_A(&obj->pos), 0, 0, (u8)obj->f0C);
}

extern s8 D_800987B0[];
/*
 * Sub-state 1 of a stage object's "turn to face the player" routine (see the sub-state 0 handler before it; two identical
 * copies per stage overlay). Every frame, unless bit 6 of f0D is set, it turns the heading f56 toward the player's position
 * by at most the turn limit sub.f6 (func_80031BEC, result added modulo 0x1000). When bit 21 of the message window flags D_80098A58
 * is set it switches fAC to the stage helper's second animation pick for the object's kind (f02) and steps sub.cnt on.
 * Independently, when the byte D_800987B0[0] is 0 it aborts: sub.cnt = 3, clears bit 2 of sub.flags and sets fAC back to the
 * first animation pick. Reads D_800B51B0 (the player record). Returns nothing.
 */
void func_80108C50(StgRec *obj) {
    StgSub *sub = &obj->sub;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    if (!((u8)obj->f0D & 0x40)) {
        obj->f56 = (obj->f56 + func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, sub->f6)) & 0xFFF;
        if (D_80098A58 & 0x200000) {
            obj->fAC = func_80109AC8(obj->f02);
            sub->cnt++;
        }
    }
    if (D_800987B0[0] == 0) {
        sub->cnt = 3;
        sub->flags &= 0xFFFB;
        obj->fAC = func_80109B68(obj->f02);
    }
}

extern s8 D_800987B0[];
/* Adds (s16)func_80031BEC(pos, D_800B51C4, f56, sub.f6) to f56, masked 0xFFF. When fA7 is
 * negative, sets fAC from func_80109B68(f02) and decrements sub.cnt. When D_800987B0[0] is 0, sets
 * sub.cnt to 3, clears mask 0x04 of sub.flags and sets fAC from func_80109B68(f02). */
void func_80108D24(StgRec *arg0) {
    arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, arg0->sub.f6)) & 0xFFF;
    if (arg0->fA7 < 0) {
        arg0->fAC = func_80109B68(arg0->f02);
        arg0->sub.cnt--;
    }
    if (D_800987B0[0] == 0) {
        arg0->sub.cnt = 3;
        arg0->sub.flags &= 0xFFFB;
        arg0->fAC = func_80109B68(arg0->f02);
    }
}

/* Returns by sub.f2. Case 1 returns 1 when state is 4, 5 or 8, else 0. Case 3 returns 1 when state
 * is 4 or 5, else 0. Any other value returns 0. */
u8 func_80108DC8(StgRec *arg0) {
    s32 s;

    switch (arg0->sub.f2) {
    case 1:
        s = arg0->state;
        if (s >= 4) {
            if (s < 6) {
                return 1;
            }
            if (s == 8) {
                return 1;
            }
        }
        return 0;
    case 3:
        s = arg0->state;
        if (s < 6) {
            if (s < 4) {
                return 0;
            }
            return 1;
        }
        return 0;
    default:
        return 0;
    }
    s = 0; /* dead code: the original has 8 more bytes after the switch */
    do {
    } while (s);
}

u8 func_80108DC8(StgRec *arg0);
/*
 * Last sub-state (sub.cnt 3) of a stage object's "turn to face the player" routine (two identical copies per stage
 * overlay): turns the heading f56 back toward the heading saved in sub.f4 by at most sub.f6 per call (func_80031D5C gives
 * the limited signed turn). When that turn is 0, or bit 7 of f0D is set, or the stage's own predicate on the object (it
 * looks at sub.f2 and the state byte) says so, the routine ends: fAC gets the animation byte saved in sub.f2, bit 1 of
 * sub.flags is set and f09 = f0D & 7. Otherwise f56 is turned by the delta (modulo 0x1000). Returns nothing.
 */
void func_80108E4C(StgRec *obj) {
    StgSub *sub = &obj->sub;
    /* s16 kept: widening `delta` to s32 gives 3 differing lines (196 -> 192 B) (formlint) */
    s16 delta = func_80031D5C(sub->f4, obj->f56, sub->f6);

    if (delta == 0 || ((u8)obj->f0D & 0x80) || func_80108DC8(obj)) {
        obj->fAC = sub->f2;
        sub->flags |= 2;
        obj->f09 = (u8)obj->f0D & 7;
    } else {
        obj->f56 = (obj->f56 + delta) & 0xFFF;
    }
}

extern u32 D_8011B364[];

/* Runs the state handler of a stage record: calls the function that the table D_8011B364 holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void func_80108F10(StgRec *obj) {
    PS1_FN(StgFn, D_8011B364[obj->sub.cnt])(obj);
}

/*
 * Sub-state 0 of a stage object's "turn to face the player" routine: a handler picked by the object's sub-state counter
 * obj->sub.cnt (an entry of an overlay's handler table; which object it drives is not read). Every stage overlay that has
 * the routine carries two identical copies, differing only in the stage-local animation helper they call.
 *   - steps sub.cnt on, keeps the current heading f56 in sub.f4 and the animation byte fAC in sub.f2 (the last state puts
 *     the animation back);
 *   - sets fAC to the animation the stage helper picks for the object's kind (f02);
 *   - sets the turn limit sub.f6 to an eighth of the absolute angle from the heading to the player's position
 *     (func_80031BEC with the limit 0x800, so the angle comes back unlimited);
 *   - calls func_80063BC8 with the object's position, 0, 0 and its byte f0C (what that starts is not read).
 * Reads D_800B51C4 (the player's position). Returns nothing.
 */
void func_80108F4C(StgRec *obj) {
    StgSub *sub;

    obj->sub.cnt++;
    obj->sub.f4 = obj->f56;
    obj->sub.f2 = obj->fAC;
    obj->fAC = func_80109B68(obj->f02);
    sub = &obj->sub;
    /* (s16) casts kept: removing one gives 4, 8 or 6 differing lines (236 -> 228 B) (formlint) */
    sub->f6 = ((s16)func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)D_800B51C4, obj->f56, 0x800) < 0) ? ((u32)-(s16)func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)D_800B51C4, obj->f56, 0x800) >> 3)
                                                              : ((s16)func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)D_800B51C4, obj->f56, 0x800) >> 3);
    func_80063BC8((s32)PS1_A(&obj->pos), 0, 0, (u8)obj->f0C);
}

/*
 * Sub-state 1 of a stage object's "turn to face the player" routine (see the sub-state 0 handler before it; two identical
 * copies per stage overlay). Every frame, unless bit 6 of f0D is set, it turns the heading f56 toward the player's position
 * by at most the turn limit sub.f6 (func_80031BEC, result added modulo 0x1000). When bit 21 of the message window flags D_80098A58
 * is set it switches fAC to the stage helper's second animation pick for the object's kind (f02) and steps sub.cnt on.
 * Independently, when the byte D_800987B0[0] is 0 it aborts: sub.cnt = 3, clears bit 2 of sub.flags and sets fAC back to the
 * first animation pick. Reads D_800B51B0 (the player record). Returns nothing.
 */
void func_80109038(StgRec *obj) {
    StgSub *sub = &obj->sub;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    if (!((u8)obj->f0D & 0x40)) {
        obj->f56 = (obj->f56 + func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, sub->f6)) & 0xFFF;
        if (D_80098A58 & 0x200000) {
            obj->fAC = func_80109AC8(obj->f02);
            sub->cnt++;
        }
    }
    if (D_800987B0[0] == 0) {
        sub->cnt = 3;
        sub->flags &= 0xFFFB;
        obj->fAC = func_80109B68(obj->f02);
    }
}

/*
 * Last sub-state (sub.cnt 3) of a stage object's "turn to face the player" routine (two identical copies per stage
 * overlay): turns the heading f56 back toward the heading saved in sub.f4 by at most sub.f6 per call (func_80031D5C gives
 * the limited signed turn). When that turn is 0, or bit 7 of f0D is set, or the stage's own predicate on the object (it
 * looks at sub.f2 and the state byte) says so, the routine ends: fAC gets the animation byte saved in sub.f2, bit 1 of
 * sub.flags is set and f09 = f0D & 7. Otherwise f56 is turned by the delta (modulo 0x1000). Returns nothing.
 */
void func_8010910C(StgRec *obj) {
    StgSub *sub = &obj->sub;
    /* s16 kept: widening `delta` to s32 gives 3 differing lines (196 -> 192 B) (formlint) */
    s16 delta = func_80031D5C(sub->f4, obj->f56, sub->f6);

    if (delta == 0 || ((u8)obj->f0D & 0x80) || func_80108DC8(obj)) {
        obj->fAC = sub->f2;
        sub->flags |= 2;
        obj->f09 = (u8)obj->f0D & 7;
    } else {
        obj->f56 = (obj->f56 + delta) & 0xFFF;
    }
}

extern u32 D_8011B370[];

/* Runs the state handler of a stage record: calls the function that the table D_8011B370 holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void func_801091D0(StgRec *obj) {
    PS1_FN(StgFn, D_8011B370[obj->sub.cnt])(obj);
}

/* Saves f56 in sub.f4 and fAC in sub.f2, then calls func_80109C08(rec, 0xFA, 0xC8). Nonzero: sets
 * fAC from func_80109B68(f02), sub.f6 to the absolute value of func_80031BEC(pos, player pos, f56,
 * 0x800) >> 3, increments sub.cnt and passes f0C on. Zero: sets sub.f6 to 1 when
 * func_80031BEC(pos, player pos, f56, 0x20) is positive (else 0), fAC to 3 or 4 by the same test,
 * sub.cnt to 4 and passes f0C + 1 on. Finally calls func_80063BC8(pos, 0, 0, that byte). */
void func_8010920C(StgRec *arg0) {
    StgSub *sub;
    u8 r;
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */
    s32 k;

    arg0->sub.f4 = arg0->f56;
    arg0->sub.f2 = arg0->fAC;
    r = func_80109C08(arg0, 0xFA, 0xC8);
    sub = &arg0->sub;
    if (r) {
        arg0->fAC = func_80109B68(arg0->f02);
        sub->f6 = ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, 0x800) < 0) ? ((u32)-(s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, 0x800) >> 3)
                                                                      : ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, 0x800) >> 3);
        sub->cnt++;
        k = (u8)arg0->f0C;
    } else {
        s32 g = (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, 0x20) > 0;

        sub->f6 = g;
        arg0->fAC = g ? 3 : 4;
        sub->cnt = 4;
        k = (u8)arg0->f0C + 1;
    }
    func_80063BC8((s32)PS1_A(&arg0->pos), 0, 0, (u8)k);
}

extern s8 D_800987B0[];

/* When D_800987B0[0] is 0, clears mask 0x04 of sub.flags, sets fAC to 5 if sub.f6 is nonzero (else
 * 6) and increments sub.cnt. */
void func_80109360(StgRec *rec) {
    StgSub *s = &rec->sub;

    if (D_800987B0[0] == 0) {
        s->flags &= 0xFFFB;
        if (s->f6 != 0) {
            rec->fAC = 5;
        } else {
            rec->fAC = 6;
        }
        s->cnt++;
    }
}

s32 func_80109B68(s32);

/* When fA7 is negative, sets fAC from func_80109B68(f02) and then overwrites it with sub.f2, sets
 * mask 0x02 of sub.flags and sets f09 to f0D & 7. */
void func_801093B0(StgRec *rec) {
    if (rec->fA7 < 0) {
        rec->fAC = func_80109B68(rec->f02);
        rec->fAC = rec->sub.f2;
        rec->sub.flags |= 2;
        rec->f09 = rec->f0D & 7;
    }
}

extern u32 D_8011B388[];

/* Runs the state handler of a stage record: calls the function that the table D_8011B388 holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void func_80109414(StgRec *obj) {
    PS1_FN(StgFn, D_8011B388[obj->sub.cnt])(obj);
}

extern u8 D_800B51BA;
void Camera_move_start_scene_hold(s32 *, s32, s32, s32);
s32 func_80031198(SVECTOR *a, SVECTOR *b);
extern s32 D_800A396C;
/* Saves f56 in sub.f4 and fAC in sub.f2, sets D_800B51B9 to 0x10 and D_800B51BA to 0, clears mask
 * 0x02 of the player's f00, and calls Camera_move_start_scene_hold with a vector of (pos.x, pos.y
 * - 0x30, pos.z), 0x100, func_80031198(pos, player pos) and D_800A396C + 0x6C. Then sets fAC from
 * func_80109B68(f02), sub.f6 to the absolute value of func_80031BEC(pos, player pos, f56, 0x800)
 * >> 3 and increments sub.cnt. */
void func_80109450(StgRec *rec) {
    s32 v[4]; /* Camera_move_start_scene_hold passes it on to a copy of four words */
    SVECTOR from;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    StgSub *sub;

    rec->sub.f4 = rec->f56;
    rec->sub.f2 = rec->fAC;
    D_800B51B9 = 0x10;
    D_800B51BA = 0;
    pl->f00 &= 0xFD;
    from = *(SVECTOR *)&rec->pos;
    v[0] = rec->pos.x;
    v[1] = rec->pos.y - 0x30;
    v[2] = rec->pos.z;
    PS1_RESIDUE(v[3]); /* the fourth word is stack residue on the PS1; the copy reads it, so it is zero on the host */
    Camera_move_start_scene_hold(v, 0x100, func_80031198(&from, (SVECTOR *)&pl->pos), D_800A396C + 0x6C);
    rec->fAC = func_80109B68(rec->f02);
    sub = &rec->sub;
    /* Matching form: repeat the bearing call in each arm, as in the original; do not cache the sign-test result. */
    sub->f6 = ((s16)func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x800) < 0)
                  ? ((u32)-(s16)func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x800) >> 3)
                  : ((s16)func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x800) >> 3); /* matching: the (s16) cast of the turn (without it 6 differing lines, 352 -> 344 B) */
    sub->cnt++;
}

u32 func_8003A13C(void);
void func_80063BC8(s32, s32, s32, s32);
/* When func_8003A13C() is 0, calls func_80063BC8(pos, 0xD, 0, f0C) and increments sub.cnt. Always
 * adds (s16)func_80031BEC(pos, player pos, f56, sub.f6) to f56, masked 0xFFF. */
void func_801095B0(StgRec *arg0) {
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */

    if (func_8003A13C() == 0) {
        func_80063BC8((s32)PS1_A(&arg0->pos), 0xD, 0, (u8)arg0->f0C);
        arg0->sub.cnt++;
    }
    arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, arg0->sub.f6)) & 0xFFF;
}

s32 Camera_move_end_scene_restore(void);
/* Adds func_80031BEC(pos, D_800B51C4, f56, sub.f6) to f56, masked 0xFFF. Then, when D_800987B0[0]
 * is 0: clears mask 0x04 of sub.flags, adds 2 to sub.cnt, sets fAC from func_80109B68(f02) and
 * calls Camera_move_end_scene_restore(). Else, when D_800C1B10 is 6, increments sub.cnt. */
void func_80109638(StgRec *rec) {
    rec->f56 = (rec->f56 + func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)D_800B51C4, rec->f56, rec->sub.f6)) & 0xFFF;
    if (D_800987B0[0] == 0) {
        rec->sub.flags &= 0xFFFB;
        rec->sub.cnt += 2;
        rec->fAC = func_80109B68(rec->f02);
        Camera_move_end_scene_restore();
    } else if (D_800C1B10 == 6) {
        rec->sub.cnt++;
    }
}

/* When D_800C1B10 is 3, calls Moji_work_stop_all() and func_80053A08(0, 0xDC) and decrements
 * sub.cnt. */
void func_801096F0(StgRec *rec) {
    if (D_800C1B10 == 3) {
        Moji_work_stop_all();
        func_80053A08(0, 0xDC);
        rec->sub.cnt--;
    }
}

/* Takes the turn func_80031D5C(sub.f4, f56, sub.f6). When it is 0 or mask 0x80 of f0D is set, and
 * func_8003A13C() is 0: sets D_800B51B9 and D_800B51BA to 0, sets mask 0x02 of the player's f00,
 * fAC from sub.f2, mask 0x02 of sub.flags and f09 to f0D & 7. Always adds the turn to f56, masked
 * 0xFFF. */
void func_80109748(StgRec *rec) {
    StgSub *sub = &rec->sub;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 delta = func_80031D5C(sub->f4, rec->f56, sub->f6);

    if ((s16)delta == 0 || ((u8)rec->f0D & 0x80)) {
        if (func_8003A13C() == 0) {
            D_800B51B9 = 0;
            D_800B51BA = 0;
            pl->f00 |= 2;
            rec->fAC = sub->f2;
            sub->flags |= 2;
            rec->f09 = (u8)rec->f0D & 7;
        }
    }
    rec->f56 = (rec->f56 + (s16)delta) & 0xFFF;
}

extern u32 D_8011B39C[];

/* Runs the state handler of a stage record: calls the function that the table D_8011B39C holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void func_8010981C(StgRec *obj) {
    PS1_FN(StgFn, D_8011B39C[obj->sub.cnt])(obj);
}

/* Saves fAC in sub.f2 and sets it to 8, increments sub.cnt, saves f56 in sub.f4, sets sub.f6 to
 * the absolute value of func_80031BEC(pos, D_800B51C4, f56, 0x800) >> 3 and calls
 * func_80063BC8(pos, 0, 0, f0C). */
void func_80109858(StgRec *arg0) {
    StgSub *sub;
    u8 old = arg0->fAC;

    arg0->fAC = 8;
    arg0->sub.cnt++;
    arg0->sub.f4 = arg0->f56;
    arg0->sub.f2 = old;
    sub = &arg0->sub;
    sub->f6 = ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) < 0) ? ((u32)-(s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3)
                                                              : ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3);
    func_80063BC8((s32)PS1_A(&arg0->pos), 0, 0, (u8)arg0->f0C);
}

/* Adds func_80031BEC(pos, D_800B51C4, f56, sub.f6) to f56, masked 0xFFF. When D_800987B0[0] is 0,
 * sets fAC to 9, clears mask 0x04 of sub.flags and increments sub.cnt. */
void func_80109940(StgRec *rec) {
    rec->f56 = (rec->f56 + func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)D_800B51C4, rec->f56, rec->sub.f6)) & 0xFFF;
    if (D_800987B0[0] == 0) {
        rec->fAC = 9;
        rec->sub.flags &= 0xFFFB;
        rec->sub.cnt++;
    }
}

/* Takes the turn func_80031D5C(sub.f4, f56, sub.f6). When fA7 is negative and (s16)turn is 0, sets
 * fAC from func_80109B68(f02) and then overwrites it with sub.f2, sets mask 0x02 of sub.flags and
 * sets f09 to f0D & 7. Always adds (s16)turn to f56, masked 0xFFF. */
void func_801099C0(StgRec *rec) {
    s32 delta = func_80031D5C(rec->sub.f4, rec->f56, rec->sub.f6);

    if (rec->fA7 < 0 && (s16)delta == 0) {
        rec->fAC = func_80109B68(rec->f02);
        rec->fAC = rec->sub.f2;
        rec->sub.flags |= 2;
        rec->f09 = rec->f0D & 7;
    }
    rec->f56 = (rec->f56 + (s16)delta) & 0xFFF;
}

extern u32 D_800B5334;

/* Only when the record at D_800B5334 is this record: sets its f09 from f02 (0x34 gives 6, 0x11
 * gives 7, 0x49 gives 8, else 4), sets sub.cnt to 0, sets mask 0x04 and clears mask 0x02 of
 * sub.flags. */
void func_80109A60(StgRec *arg0) {
    StgRec *obj;
    StgSub *sub;

    obj = PS1_P(StgRec, D_800B5334);
    sub = &arg0->sub;
    if (obj == arg0) {
        if (obj->f02 == 0x34) {
            obj->f09 = 6;
        } else if (obj->f02 == 0x11) {
            obj->f09 = 7;
        } else if (obj->f02 == 0x49) {
            obj->f09 = 8;
        } else {
            obj->f09 = 4;
        }
        sub->cnt = 0;
        sub->flags = (sub->flags | 4) & 0xFFFD;
    }
}

/* Maps the low byte of kind to a small index: 0, 0x39 and 0x50 give 0, 0x11 gives 1, 0x2A gives 9,
 * 0x53 gives 8 or 9 from rand() & 1, anything else gives 8. */
s32 func_80109AC8(s32 kind) {
    switch (kind & 0xFF) {
    case 0:
    case 0x39:
    case 0x50:
        return 0;
    case 0x11:
        return 1;
    case 0x2A:
        return 9;
    case 0x53:
        return (rand() & 1) | 8;
    default:
        return 8;
    }
}

/* Returns 1 when the low byte of kind is 0x11, else 0. */
s32 func_80109B68(s32 kind) {
    return (kind & 0xFF) == 0x11;
}

/* Returns 0 when kind is 0x39, 0x4C or 0x4D, else 1. */
s32 func_80109B78(u8 kind) {
    switch (kind) {
    case 0x39:
    case 0x4C:
    case 0x4D:
        return 0;
    }
    return 1;
}

extern u8 D_8011B0F4[];

/* Returns an s16 by the low byte of arg1. When it is 1, returns D_8011B0F4[f02]. Otherwise returns
 * 0x40 when f02 is 0x2A, 0x140 when f02 is 5, else 0x180. */
s16 func_80109BB8(StgRec *arg0, s32 arg1) {
    if ((u8)arg1 != 1) {
        if (arg0->f02 == 0x2A) {
            return 0x40;
        }
        if (arg0->f02 == 5) {
            return 0x140;
        }
        return 0x180;
    }
    return D_8011B0F4[arg0->f02];
}

/* Whether the player is within a box in front of the object: the centre is the object's x and z (+0x14, +0x18) displaced by about `ahead` position units along its heading f56
 * (the `<< 4` only adapts the scale of Offset_rotate_y, which takes the offset as a fixed-point value and turns it by the heading; the two offset halfwords used here are the upper halves of
 * its x and z words), and the box reaches `margin` either side: the 16-bit distances to the player (D_800B51C4, D_800B51C8), plus `margin`, are both below twice `margin` (unsigned
 * halfwords). The two offset halfwords are read into s32 temporaries first (matching: reading them inside the sums changes the load order and the signedness).
 * The same function as st05's Stg_player_in_front_box (identical asm: tools/families.py). */
u8 func_80109C08(StgRec *obj, s32 ahead, s32 margin) {
    s32 offset[4]; /* a VECTOR: Offset_rotate_y writes all four words; the halfwords at +2 and +10 are read (PS1-layout) */
    s32 lim;
    u16 dx; /* matching: u16 (a wider local gives 164 B) */
    s32 dz;
    s32 offset_x;
    s32 offset_z;

    Offset_rotate_y(offset, obj->f56, (s16)((u32)ahead << 4), 0, 0);
    offset_x = ((s16 *)offset)[1];
    offset_z = ((s16 *)offset)[5];
    dx = margin + (obj->pos.x + offset_x - D_800B51C4[0]);
    dz = margin + ((u16)obj->pos.z + offset_z - (u16)D_800B51C8[0]);
    lim = (u16)margin << 1;
    if (dx < lim) {
        if ((u16)dz < lim) {
            return 1;
        }
    }
    return 0;
}

/* Stg_rowtab_create: takes a free object record (func_80031418; returns NULL when there is none) and sets it up as a table of rows. owner is the stage record
 * creating it (its byte +1 is copied to +0x8A of the new record); count_arg is the row count (1..6: 0 or more than 6 frees the record again with func_80031824 and
 * returns NULL); first_word is the starting value of the first word of the entries. The new record gets state 1, the type bytes 0x12 and 2, the constants
 * 3, 0x3F, 0x2E808080 at +0x88, +0x89, +0x98 and, from table = record + 0x88, two arrays indexed by the row: the tag bytes, contiguous at table + 4 + row (all 7), and the
 * entry groups, 0x80 bytes apart from table + 0x14 + 0x80 * row, each of eight entries 0x10 apart. In every entry the first word is first_word + 8 * row and the bytes +4..+7
 * are cleared; the bytes +8..+15 are not written here. Returns the new record. Its callers and the reader of the table are not
 * identified yet, so the name says only what it builds. */
#ifdef NON_MATCHING
u8 *Stg_rowtab_create(StgRec *owner, s8 count_arg, s32 first_word) {
    u8 *rec;
    u8 *table;
    u8 *row_ptr;
    u8 *entry;
    u32 row_count;
    u8 owner_byte1;
    s32 row_idx;
    u32 entry_idx;

    rec = func_80031418();
    row_count = (u8)count_arg;
    if (rec == NULL) {
        return NULL;
    }
    if (row_count == 0 || row_count >= 7) {
        func_80031824(rec);
        return NULL;
    }
    rec[0] = 1; /* PS1-layout: this record is not a StgRec; from +0x88 the tag bytes (+4, one per row) and the entry groups (+0x14, 0x80 bytes per row) are two separate arrays */
    rec[2] = 0x12;
    rec[3] = 2;
    rec[0x88] = 3; /* PS1-layout */
    rec[4] = 0;
    *(u32 *)(rec + 0xC) = 0; /* PS1-layout */
    *(u32 *)(rec + 0x10) = 0; /* PS1-layout */
    rec[0x89] = 0x3F; /* PS1-layout */
    rec[6] |= 0x20;
    /* device: carry temp across a store, refused 2026-11-02 */
    owner_byte1 = owner->f01;
    table = rec + 0x88; /* PS1-layout */
    rec[0x8B] = count_arg; /* PS1-layout */
    rec[0x93] = 0; /* PS1-layout */
    *(u32 *)(rec + 0x98) = 0x2E808080; /* PS1-layout */
    *(u32 *)(rec + 0x94) = 0; /* PS1-layout */
    rec[0x8A] = owner_byte1; /* PS1-layout */
    row_idx = 0;
    if (row_count != 0) {
        do {
            *(&table[row_idx & 0xFF] + 4) = 7; /* PS1-layout; codegen: the index added to the base first gives the target's addu operand order */
            entry_idx = 0;
            row_ptr = table + (((row_idx & 0xFF) << 7) + 0x14); /* PS1-layout */
            do {
                entry = row_ptr + ((entry_idx & 0xFF) << 4); /* PS1-layout */
                entry_idx += 1;
                *(s32 *)entry = first_word; /* PS1-layout */
                entry[4] = 0;
                entry[5] = 0;
                *(s16 *)(entry + 6) = 0;
            } while ((entry_idx & 0xFF) < 8);
            row_idx += 1;
            first_word += 8;
        } while ((row_idx & 0xFF) < row_count);
    }
    return rec;
}
#else
INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text_80101270", Stg_rowtab_create);
#endif

/* Allocates a record with func_80031418 (NULL if that fails). For kind 0, 1 or 3 it sets up a row table at +0x88: constants by kind, the
 * actor's f01, and 8 entries per row whose first word is entry_val, plus 8 for each further row; any other kind releases the record with
 * func_80031824 and returns NULL. Returns the record. */
u8 *Stg_row_table_alloc(StgRec *actor, s8 kind, s32 entry_val) {
    u8 *rec;
    u8 *table;
    u8 *row;
    u8 *entry;
    u8 row_idx; /* narrow counters: the asm masks both with andi 0xff at each use */
    u8 entry_idx;

    rec = func_80031418();
    if (rec == NULL) {
        return NULL;
    }
    table = rec + 0x88; /* PS1-layout */
    rec[0] = 1; /* PS1-layout */
    rec[2] = 0x12; /* PS1-layout */
    rec[4] = 0; /* PS1-layout */
    rec[3] = kind; /* PS1-layout */
    *(u32 *)(rec + 0xC) = 0; /* PS1-layout */
    switch (kind) {
    case 0:
        rec[0x88] = 0; /* PS1-layout */
        rec[0x8B] = 3; /* PS1-layout */
        rec[0x93] = 1; /* PS1-layout */
        *(u32 *)(rec + 0x98) = 0x2E808080; /* PS1-layout */
        break;
    case 1:
        rec[0x88] = 1; /* PS1-layout */
        rec[0x8B] = 6; /* PS1-layout */
        rec[0x93] = 1; /* PS1-layout */
        *(u32 *)(rec + 0x98) = 0x2E404040; /* PS1-layout */
        break;
    case 3:
        rec[0x88] = 4; /* PS1-layout */
        rec[0x8B] = 6; /* PS1-layout */
        rec[0x93] = 2; /* PS1-layout */
        *(u32 *)(rec + 0x98) = 0x2E404040; /* PS1-layout */
        break;
    default:
        func_80031824(rec);
        return NULL;
    }
    table[1] = 0x3F; /* PS1-layout */
    table[2] = actor->f01; /* PS1-layout */
    row_idx = 0;
    *(u32 *)(table + 0xC) = 0; /* PS1-layout */
    if (table[3] != 0) { /* PS1-layout */
        do {
            *(table + row_idx + 4) = 7; /* PS1-layout; NEEDED form: table[row_idx + 4] swaps the addu operands (1 line off) */
            entry_idx = 0;
            row = table + ((row_idx << 7) + 0x14); /* PS1-layout */
            do {
                entry = row + (entry_idx << 4); /* PS1-layout */
                entry_idx += 1;
                *(s32 *)entry = entry_val;
                entry[4] = 0; /* PS1-layout */
                entry[5] = 0; /* PS1-layout */
                *(s16 *)(entry + 6) = 0; /* PS1-layout */
            } while (entry_idx < 8);
            row_idx += 1;
            entry_val += 8;
        } while (row_idx < table[3]); /* PS1-layout */
    }
    return rec;
}

/* Stores value & 0x3F in the byte f89. */
void func_80109FA0(StgRec89 *rec, s32 value) {
    rec->f89 = value & 0x3F;
}

extern u32 D_8011B3A8[];
/* Calls the function at D_8011B3A8[f03](rec, rec + 0x88). */
void func_80109FAC(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    PS1_FN(StgFn2, D_8011B3A8[rec->f03])(rec, (s32 *)((u8 *)rec + 0x88) /* PS1-layout: the row block past f88 */);
}

void func_8010A558(StgRec *arg0, s32 arg1, s32 arg2);
extern s16 D_800C1B6C;
extern u16 D_800C1B6E;

/* Derives count from the s16 at D_800C1B6E (m) and the s16 at D_800C1B6C: 3 when m / 4 is at least
 * that value, else 2 when m / 2 is, else 1 when (m / 4) * 3 is, else 0. For each i below count,
 * calls func_8010A558(counters, i, j) for j below n, where n is the byte at counters + 4 + i shifted right
 * by 3, then increments that byte when it is below 0x40. */
void func_80109FE8(StgRec *unused, s32 *counters) {
    s32 m;
    s32 q;
    u8 i; /* matching: byte-sized i, j and n, separately from count (widening i/j changes 45 listing lines and the size, widening n four); asm: `andi v0,s1,0xff` narrows the counter (s1) that an addiu steps */
    u8 j; /* asm: `andi v0,s1,0xff` narrows the counter (s1) that an addiu steps */
    u8 n;
    u8 count; /* narrow like the original's byte counter: a u32 count swaps s3/s4 and the temp register of q * 3 */

    m = (s16)D_800C1B6E;
    q = m / 4;
    if (q >= D_800C1B6C) {
        count = 3;
    } else if (m / 2 >= D_800C1B6C) {
        count = 2;
    } else {
        count = (q * 3) >= D_800C1B6C;
    }
    i = 0;
    if (count != 0) {
        do {
            n = *((u8 *)counters + i + 4) >> 3; /* PS1-layout */
            for (j = 0; j < n; j++) {
                func_8010A558((StgRec *)counters, i, j);
            }
            if (*((u8 *)counters + i + 4) < 0x40) { /* PS1-layout */
                *((u8 *)counters + i + 4) += 1; /* PS1-layout */
            }
            i++;
        } while ((u32)i < count); /* unsigned compare of the narrow count (sltu) */
    }
}
