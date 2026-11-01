#include "common.h"
#include "nearobj.h"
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
#include "movecheck.h"
#include "ovl/stganim.h"
#include "ovl/st1a_decls.h"

u32 *func_8002D464(void);

/* Switch on f09 (pl is the player record D_800B51B0). Case 0: when Sce_flag_test(0x57) == 0:
 * f09++; otherwise f09 = 0xFF. Case 1: when the word D_800C1C84[0] has mask 0x20: clear it, f09++.
 * Case 2: when func_80042238(pl) != 0: pl->kind = 3, pl->f09 = 0, f09++. Case 3: pl->f09++, f09++.
 * Case 4: D_800C0F96[0] = 0, pl->fBD |= 0x20, f09++. Case 5: when (s8)f0E == 0x20:
 * func_8001A008(0x105, 0, 0); then f0E -= 1 (stored as s8) and, when it is 0: func_8001A008(0x185,
 * 0, 0), func_8003AC9C(Map_cell_tile(D_801336A8), 0x10060400), the same with D_801336A8 + 8 and
 * 0x10060500, f0F = 0, and f09 = 6 when the s16 pl->rot.y < 0x800, 8 when it is 0x800, else 7.
 * Case 6: with ang = (u16)pl->rot.y: when (ang & 0xFFF) >= 0x801: D_800C0F96[0] = 0, pl->fBD |=
 * 0x10, pl->savedPos = pl->pos, pl->savedFix = pl->fix, pl->savedRot = (0, 0x800, 0) for x, y, z,
 * f09 = 8; otherwise D_800C0F96[0] = pl->f12A. Case 7: the same as case 6 but the test is (ang &
 * 0xFFF) < 0x800, and the otherwise arm uses pl->f128. Case 8: func_8001D854(0x10), f09++, then
 * falls into case 9: D_800C0F96[0] = pl->f124; when the s16 pl->pos.z >= 0x301: D_800C0F96[0] = 0,
 * f09++. Case 10: D_800C0F96[0] = 0; f0F++; when (s8)f0F == 0xF: f0E = 0x20,
 * func_8003AC9C(Map_cell_tile(D_801336A8), 0x60400), the same with D_801336A8 + 8 and 0x60500,
 * f09++. Case 11: when D_80098788 == 0: func_8001DA8C(0x57), f09 = 0xFF. */
void func_80127AE4(StgFx *arg0) {
    StgRec *h = (StgRec *)arg0;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s8 cnt;  /* narrow: the zero test then compiles to sll 24, not andi 0xFF as the plain h->f0E form does */
    s32 ang; /* signed int: a (u16 & 0xFFF) compare would be unsigned (sltiu), the original is signed (slti) */

    switch (h->f09) {
    case 0:
        if (Sce_flag_test(0x57U) == 0) {
            h->f09 = h->f09 + 1;
            return;
        }
        h->f09 = 0xFF;
        return;
    case 1:
        if (D_800C1C84[0] & 0x20) {
            D_800C1C84[0] &= ~0x20;
            h->f09 = h->f09 + 1;
            return;
        }
        return;
    case 2:
        if (func_80042238((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            h->f09 = h->f09 + 1;
            return;
        }
        return;
    case 3:
        pl->f09 = pl->f09 + 1;
        h->f09 = h->f09 + 1;
        return;
    case 4:
        D_800C0F96[0] = 0;
        pl->fBD |= 0x20;
        h->f09 = h->f09 + 1;
        return;
    case 5:
        if (*(s8 *)&h->f0E == 0x20) {
            func_8001A008(0x105, 0, 0);
        }
        cnt = h->f0E - 1;
        h->f0E = cnt;
        if (cnt == 0) {
            func_8001A008(0x185, 0, 0);
            func_8003AC9C(Map_cell_tile((s16 *)D_801336A8), 0x10060400);
            func_8003AC9C(Map_cell_tile((s16 *)(D_801336A8 + 8)), 0x10060500);
            h->f0F = 0;
            /* `pl->rot.y` is read 4 times: cached in a local it gives 97 differing lines (960 -> 952 B) (formlint) */
            if (pl->rot.y < 0x800) {
                h->f09 = 6;
            } else if (pl->rot.y < 0x801) {
                h->f09 = 8;
            } else {
                h->f09 = 7;
            }
            return;
        }
        return;
    case 6:
        /* (u16) kept: without it 1 differing line (formlint) */
        ang = (u16)pl->rot.y;
        if ((ang & 0xFFF) >= 0x801) {
            D_800C0F96[0] = 0;
            pl->fBD |= 0x10;
            /* `pl->pos` is read 2 times: cached in a local it gives 62 differing lines (960 -> 988 B) (formlint) */
            pl->savedPos = pl->pos;
            /* `pl->fix` is read 2 times: cached in a local it gives 62 differing lines (960 -> 988 B) (formlint) */
            pl->savedFix = pl->fix;
            pl->savedRot.y = 0x800;
            pl->savedRot.x = 0;
            pl->savedRot.z = 0;
            h->f09 = 8;
            return;
        }
        D_800C0F96[0] = pl->f12A;
        return;
    case 7:
        /* (u16) kept: without it 1 differing line (formlint) */
        ang = (u16)pl->rot.y;
        if ((ang & 0xFFF) < 0x800) {
            D_800C0F96[0] = 0;
            pl->fBD |= 0x10;
            pl->savedPos = pl->pos;
            pl->savedFix = pl->fix;
            pl->savedRot.y = 0x800;
            pl->savedRot.x = 0;
            pl->savedRot.z = 0;
            h->f09 = 8;
            return;
        }
        D_800C0F96[0] = pl->f128;
        return;
    case 8:
        func_8001D854(0x10);
        h->f09 = h->f09 + 1;
        /* fallthrough */
    case 9:
        D_800C0F96[0] = pl->f124;
        if (pl->pos.z >= 0x301) {
            D_800C0F96[0] = 0;
            h->f09 = h->f09 + 1;
        }
        return;
    case 10:
        D_800C0F96[0] = 0;
        /* `h->f0F` is read 2 times: cached in a local it gives 20 differing lines (960 -> 964 B) (formlint) */
        h->f0F = h->f0F + 1;
        if ((s8)h->f0F == 0xF) {
            h->f0E = 0x20;
            func_8003AC9C(Map_cell_tile((s16 *)D_801336A8), 0x60400);
            func_8003AC9C(Map_cell_tile((s16 *)(D_801336A8 + 8)), 0x60500);
            h->f09 = h->f09 + 1;
            return;
        }
        return;
    case 11:
        if (D_80098788 == 0) {
            func_8001DA8C(0x57U);
            h->f09 = 0xFF;
            return;
        }
        return;
    default:
        return;
    }
}

/* Copies f08 and f0E from the record whose address is the word at +0x44; then when f0E == 0, f00
 * &= 0xFD, otherwise f00 |= 2. */
void func_80127EA4(StgFx *h) {
    StgRec *arg0 = (StgRec *)h;
    u8 temp_v0;
    u8 var_v0;

    arg0->f08 = PS1_P(StgRec, *(u32 *)((u8 *)arg0 + 0x44))->f08; /* PS1-layout: a word over f44 and f46 */
    temp_v0 = PS1_P(StgRec, *(u32 *)((u8 *)arg0 + 0x44))->f0E; /* PS1-layout: a word over f44 and f46 */
    arg0->f0E = temp_v0;
    if (temp_v0 == 0) {
        var_v0 = arg0->f00 & 0xFD;
    } else {
        var_v0 = arg0->f00 | 2;
    }
    arg0->f00 = var_v0;
}

/* The word at +0x48 = (the word at +0x48 + 8) & 0xFFF. */
void func_80127EE8(StgFx *h) {
    StgRec *arg0 = (StgRec *)h;
    *(u32 *)((u8 *)arg0 + 0x48) = (*(u32 *)((u8 *)arg0 + 0x48) + 8) & 0xFFF; /* PS1-layout: a word over f48 and pad4A */
}

/* The word at +0x48 = the word at +0x48 of the record whose address is the word at +0x44. */
void func_80127F00(StgFx *h) {
    StgRec *arg0 = (StgRec *)h;
    StgRec *p = PS1_P(StgRec, *(u32 *)((u8 *)arg0 + 0x44)); /* PS1-layout: a word over f44 and f46 */
    *(u32 *)((u8 *)arg0 + 0x48) = *(u32 *)((u8 *)p + 0x48); /* PS1-layout: a word over f48 and the 2 bytes of pad4A after it */
}

/* Empty handler; its arguments are unused and it makes no calls.
 * The owning object is unidentified. */
void func_80127F14(StgFx *unused) {}

/* Hands the record `rec` back to the 0x50-byte actor pool at D_800BF118: one call of func_80031A4C, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_80127F1C(StgRec *rec) {
    func_80031A4C((u8 *)rec);
}

/* Sets the matrix at +0x18 to the identity (words 0x1000, 0, 0x1000, 0, 0x1000, 0, 0, 0 at
 * +0x18..+0x34). When f03 is 2 or 3: ScaleMatrix with (0x600, 0x600, 0x600), then RotMatrixY(the
 * word at +0x48, m). Otherwise: ScaleMatrix with x = (s8)f0E << 7, y = z = 0x1000, then
 * RotMatrixY(0x800 when f0D != 0 else 0, m). */
void func_80127F3C(void *arg0) {
    VECTOR sc;
    MATRIX *m1;
    MATRIX *m2;

    /* PS1-layout: the MATRIX at 0x18 of the record, set to a word-wise identity. The two arms each hold their own matrix pointer and their own
     * RotMatrixY call (one shared call or one pointer local compiles to other registers). */
    *(u32 *)((u8 *)arg0 + 0x18) = 0x1000; /* PS1-layout */
    ((StgRec *)arg0)->f1C = 0;
    ((StgRec *)arg0)->f20 = 0x1000;
    ((StgRec *)arg0)->f24 = 0;
    ((StgRec *)arg0)->f28 = 0x1000;
    ((StgRec *)arg0)->f2C = 0;
    ((StgRec *)arg0)->f30 = 0;
    ((StgRec *)arg0)->f34 = 0;
    if ((u32)(((StgRec *)arg0)->f03 - 2) < 2U) {
        m1 = (MATRIX *)((u8 *)arg0 + 0x18); /* PS1-layout */
        /* Matching form: the scale vector is stored z, y, x (x, y, z order swaps two stack-store offsets). */
        sc.vz = 0x600;
        sc.vy = 0x600;
        sc.vx = 0x600;
        sc.pad = 0;
        ScaleMatrix(m1, &sc);
        RotMatrixY(*(s32 *)((u8 *)arg0 + 0x48) /* PS1-layout */, m1);
    } else {
        m2 = (MATRIX *)((u8 *)arg0 + 0x18); /* PS1-layout */
        sc.vx = (u32)(s32)(s8)((StgRec *)arg0)->f0E << 7;
        sc.vy = 0x1000;
        sc.vz = 0x1000;
        sc.pad = 0;
        ScaleMatrix(m2, &sc);
        RotMatrixY((u32)(((StgRec *)arg0)->f0D != 0) << 0xB, m2);
    }
}

/* f00 |= 6; func_8002F9C4(rec, NULL); f40 = 0x808080; f0E = 0x20; f08 = 1; f09 = 0; state = 0; f0B
 * = 0. */
void func_8012800C(StgRec *arg0) {
    arg0->f00 |= 6;
    func_8002F9C4((u8 *)arg0, NULL);
    arg0->f40 = 0x808080;
    arg0->f0E = 0x20;
    arg0->f08 = 1;
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0B = 0;
}

/* fx = func_80031734(); when it is non-NULL: flag = 1, kind = 0x37, f03 = 1, f38 = (f38.x + 0x400
 * as s16, f38.y, f38.z) of rec; the word at +0x44 of the new record = the address of rec, and the
 * word at +0x44 of rec = the address of the new record. */
void func_8012806C(StgRec *arg0) {
    StgRec *temp_v0;
    u16 temp_v1;

    temp_v0 = (StgRec *)func_80031734();
    if (temp_v0 != NULL) {
        ((ObjHdr *)temp_v0)->flag = 1;
        ((ObjHdr *)temp_v0)->kind = 0x37;
        temp_v0->f03 = 1;
        temp_v0->f38.x = (s16)((u16)arg0->f38.x + 0x400);
        temp_v0->f38.y = (u16)arg0->f38.y;
        temp_v1 = (u16)arg0->f38.z;
        *(u32 *)((u8 *)temp_v0 + 0x44) = PS1_A(arg0); /* PS1-layout: a word over f44 and f46 */
        temp_v0->f38.z = temp_v1;
        *(u32 *)((u8 *)arg0 + 0x44) = PS1_A(temp_v0); /* PS1-layout: a word over f44 and f46 */
    }
}

/* fx = func_80031734(); when it is non-NULL: flag = 1, kind = 0x37, f03 = 3, f38 = (f38.x, f38.y,
 * f38.z) of rec; the word at +0x44 of the new record = the address of rec, and the word at +0x44
 * of rec = the address of the new record. */
void func_801280DC(StgRec *arg0) {
    StgRec *temp_v0;
    u16 temp_v1;

    temp_v0 = (StgRec *)func_80031734();
    if (temp_v0 != NULL) {
        ((ObjHdr *)temp_v0)->flag = 1;
        ((ObjHdr *)temp_v0)->kind = 0x37;
        temp_v0->f03 = 3;
        temp_v0->f38.x = (u16)arg0->f38.x;
        temp_v0->f38.y = (u16)arg0->f38.y;
        temp_v1 = (u16)arg0->f38.z;
        *(u32 *)((u8 *)temp_v0 + 0x44) = PS1_A(arg0); /* PS1-layout: a word over f44 and f46 */
        temp_v0->f38.z = temp_v1;
        *(u32 *)((u8 *)arg0 + 0x44) = PS1_A(temp_v0); /* PS1-layout: a word over f44 and f46 */
    }
}

/* Switch on f08. Case 0: f00 |= 6; func_8002F9C4(rec, &f03); f40 = 0x808080; f08++; falls into
 * case 1. Case 1: RotMatrixYXZ with a zero SVECTOR into the matrix at +0x18, then ScaleMatrix with
 * (0x1000, 0x1000, 0x1000). Other values do nothing. */
void func_8012814C(ObjHdr *h) {
    SVECTOR sp10;
    VECTOR sp18;
    MATRIX *temp_s0;
    StgRec *arg0 = (StgRec *)h;

    switch (arg0->f08) {
    case 0:
        arg0->f00 |= 6;
        func_8002F9C4((u8 *)arg0, (u8 *)arg0 + 3); /* PS1-layout: the address of f03 passed to func_8002F9C4 as a byte pointer */
        arg0->f40 = 0x808080;
        arg0->f08 = arg0->f08 + 1;
        /* fallthrough */
    case 1:
        temp_s0 = (MATRIX *)((u8 *)arg0 + 0x18) /* PS1-layout */;
        sp10.vx = 0;
        sp10.vy = 0;
        sp10.vz = 0;
        RotMatrixYXZ(&sp10, temp_s0);
        sp18.vx = 0x1000;
        sp18.vy = 0x1000;
        sp18.vz = 0x1000;
        ScaleMatrix(temp_s0, &sp18);
        return;
    }
}

/* Copies D_8010069C to a local VECTOR; calls D_801336B8[f08](rec); when (s8)f0C == -1: when (f0E &
 * 3) == 0, f0D += (s8)f0C (stored as u8 sum); then f0E++. Always after that: sets the matrix at
 * +0x18 to the identity (words 0x1000, 0, 0x1000, 0, 0x1000, 0, 0, 0), f38.y += (s8)f0D,
 * ScaleMatrix(m, the local VECTOR), RotMatrixY(0x800, m). */
void func_801281F8(ObjHdr *obj) {
    StgRec *arg0 = (StgRec *)obj;
    VECTOR sp10;

    sp10 = D_8010069C;
    PS1_FN(StgFn, D_801336B8[arg0->f08])(arg0);
    if ((s8)arg0->f0C == -1) {
        if ((arg0->f0E & 3) == 0) {
            arg0->f0D = (u8)(arg0->f0D + (s8)arg0->f0C);
        }
        arg0->f0E = (u8)(arg0->f0E + 1);
    }
    *(u32 *)((u8 *)arg0 + 0x18) = 0x1000; /* PS1-layout */
    arg0->f20 = 0x1000;
    arg0->f28 = 0x1000;
    arg0->f1C = 0;
    arg0->f24 = 0;
    arg0->f2C = 0;
    arg0->f30 = 0;
    arg0->f34 = 0;
    arg0->f38.y = (s16)((u16)arg0->f38.y + (s8)arg0->f0D);
    ScaleMatrix((MATRIX *)((u8 *)arg0 + 0x18) /* PS1-layout */, &sp10);
    RotMatrixY(0x800, (MATRIX *)((u8 *)arg0 + 0x18) /* PS1-layout */);
}

/* Sets bits 1 and 2 of f00, calls func_8002F9C4(rec, &rec->f03), sets f02 = 0x3B and f40 = 0x808080, clears f0C, f0E, f0F, f09 and state,
 * sets f0D = 4 and adds 1 to f08. */
void func_80128310(StgRec *rec) {
    rec->f02 = 0x29;
    rec->f00 |= 6;
    func_8002F9C4((u8 *)rec, &rec->f03);
    rec->f02 = 0x3B;
    rec->f40 = 0x808080;
    rec->f0C = 0;
    rec->f0D = 4;
    rec->f0E = 0;
    rec->f0F = 0;
    rec->f09 = 0;
    rec->state = 0;
    rec->f08++;
}

/* Calls D_801336C0[f09](rec, D_800C4C48). */
void func_8012838C(StgRec *arg0) {
    PS1_FN(StgFn2, D_801336C0[arg0->f09])(arg0, (s32 *)D_800C4C48);
}

/* When (s8)f0F == 0x66: f0E = 0, f0C = -1. Otherwise, when it is 0x76: f0C = 0, f0D = 0, state =
 * 0, f09++. Always after that: f0F++. */
void func_801283CC(StgRec *arg0, s32 *arg1) {
    s8 temp_v1;

    temp_v1 = arg0->f0F;
    if (temp_v1 == 0x66) {
        arg0->f0E = 0;
        arg0->f0C = -1;
    } else if (temp_v1 == 0x76) {
        arg0->f0C = 0;
        arg0->f0D = 0;
        arg0->state = 0;
        arg0->f09 = (u8) (arg0->f09 + 1);
    }
    arg0->f0F = (s8) ((u8) arg0->f0F + 1);
}

/* Switch on state. State 0: when f09 of the second record is 0xF and its f10 is 0x258: f0E = 0,
 * f0C = -1, f0D = 0, state++. State 1: when f10 of the second record is 0x268: f0C = 0, state++.
 * Other values do nothing. */
void func_80128420(StgRec *arg0, s32 *h) {
    s32 s = arg0->state;

    if (s != 1) {
        if (s >= 2) {
            return;
        }
        if (s != 0) {
            return;
        }
        if ((((StgRec *)h)->f09 == 0xF) && (((StgRec *)h)->f10 == 0x258)) {
            arg0->f0E = 0;
            arg0->f0C = -1;
            arg0->f0D = 0;
            arg0->state++;
        }
    } else {
        if (((StgRec *)h)->f10 == 0x268) {
            arg0->f0C = 0;
            arg0->state++;
        }
    }
}

/* Runs the state handler of a stage record: calls the function that the table D_80138CC8 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_801284A4(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_80138CC8[obj->f08])(obj);
}

INCLUDE_RODATA("asm/us/ovl/st1a/nonmatchings/text_80127AE4", D_8010069C);

/* kind |= 2, then switch on f3. Case 0: f14 = 0x3D48000E, f22 = 0x40, f23 = 0x20, f24 = 0x30, f08
 * = 1, f18 = 0x2E808080, f0B = 3. Case 1: f24 = 1, f14 = 0x3D48000E, f08 = 2, f09 = 1, f22 = 0x40,
 * f23 = 0x20, the halfword over f0A and f0B = 0; then on (s8)f0C: 0 gives f18 = 0x2E000080 and f26
 * = 8, 1 gives 0x2E008000 and 0x800, 2 gives 0x2E008080 and 0x808, other values leave f18 and f26
 * alone. Case 2: f14 = 0x3D48000E, f22 = 0x40, f18 = 0x2E000080, f23 = 0x20, f08 = 3, f26 = 0x10,
 * the halfword over f0A and f0B = 0, f24 = 0x28, f09 = f3. Case 3: f14 = 0x3D48002E, f22 = 0xE0,
 * f23 = 0x60, f08 = 4, f09 = 0xC, the halfword over f0A and f0B = 0, f18 = 0x2E808080, f26 = 0;
 * with the byte tables {0x20, 0x20, 0x08} and {0x08, 0x08, 0x02} indexed by the old (s8)f0C: f24 =
 * first table entry, f0C = second table entry; kind |= 0x20. Case 4: f14 = 0x3D08000E, f22 = 0xE0,
 * f23 = 0x20, f08 = 3, f18 = 0x2E000080, f09 = 0, the halfword over f0A and f0B = 0, f26 = 0, f24
 * = 0x28, kind |= 0x20. */
void func_801284E0(StgRec *arg0) {
    StgFx *h = (StgFx *)arg0;
    s32 c;

    h->kind |= 2;
    switch (h->f3) {
    case 0:
        h->f14 = 0x3D48000E;
        h->f22 = 0x40;
        h->f23 = 0x20;
        h->f24 = 0x30;
        h->f08 = 1;
        h->f18 = 0x2E808080;
        h->f0B = 3;
        return;
    case 1:
        /* Matching form: the sign-extended f0C is read into an s32 local first, then f24 and f14 are stored (the store order is kept for the
         * match; reading it in the switch or after f14 schedules the load elsewhere). */
        c = *(s8 *)&h->f0C;
        h->f24 = 1;
        h->f14 = 0x3D48000E;
        h->f08 = 2;
        h->f09 = 1;
        h->f22 = 0x40;
        h->f23 = 0x20;
        *(u16 *)((u8 *)h + 0xA) = 0; /* PS1-layout: a halfword over f0A and f0B, kept as one paired store: separate byte stores change 19 lines and the size */
        switch (c) {
        case 0:
            h->f18 = 0x2E000080;
            h->f26 = 8;
            return;
        case 1:
            h->f18 = 0x2E008000;
            h->f26 = 0x800;
            return;
        case 2:
            h->f18 = 0x2E008080;
            h->f26 = 0x808;
            return;
        }
        break;
    case 2:
        /* Matching form: f22 is stored between f14 and f18 (the store order is kept for the match). */
        h->f14 = 0x3D48000E;
        h->f22 = 0x40;
        h->f18 = 0x2E000080;
        h->f23 = 0x20;
        h->f08 = 3;
        h->f26 = 0x10;
        *(u16 *)((u8 *)h + 0xA) = 0; /* PS1-layout: a halfword over f0A and f0B, kept as one paired store: separate byte stores change 19 lines and the size */
        h->f24 = 0x28;
        h->f09 = h->f3;
        return;
    case 3:
        h->f14 = 0x3D48002E;
        h->f22 = 0xE0;
        h->f23 = 0x60;
        h->f08 = 4;
        h->f09 = 0xC;
        *(u16 *)((u8 *)h + 0xA) = 0; /* PS1-layout: a halfword over f0A and f0B, kept as one paired store: separate byte stores change 19 lines and the size */
        h->f18 = 0x2E808080;
        h->f26 = 0;
        {
            /* the two lookup tables are initialised from .rodata at this point of the case, after the stores above */
            u8 a[3] = {0x20, 0x20, 0x08};
            u8 b[3] = {0x08, 0x08, 0x02};

            h->f24 = a[*(s8 *)&h->f0C];
            h->f0C = b[*(s8 *)&h->f0C];
            h->kind |= 0x20;
        }
        return;
    case 4:
        h->f14 = 0x3D08000E;
        h->f22 = 0xE0;
        h->f23 = 0x20;
        h->f08 = 3;
        h->f18 = 0x2E000080;
        h->f09 = 0;
        *(u16 *)((u8 *)h + 0xA) = 0; /* PS1-layout: a halfword over f0A and f0B, kept as one paired store: separate byte stores change 19 lines and the size */
        h->f26 = 0;
        h->f24 = 0x28;
        h->kind |= 0x20;
        return;
    }
}

/* f0B--; when f0B == 0: func_80031988(rec) and return. Otherwise: the word at +0x18 += 0xFFDFDFE0
 * and the halfword at +0x24 += 8. */
void func_80128770(StgRec *arg0) {
    arg0->f0B--;
    if (arg0->f0B == 0) {
        func_80031988((u8 *)arg0);
        return;
    }
    *(s32 *)((u8 *)arg0 + 0x18) += 0xFFDFDFE0; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x24) += 8; /* PS1-layout */
}

/* Switch on f09. When 0: f09 = 1 and, on (s8)f0C, 0 gives f18 = 0x2E000080 and f26 = 8, 1 gives
 * 0x2E008000 and 0x800, 2 gives 0x2E008080 and 0x808; then continues below. When 1: continues
 * below. Other values return. Below: when the s16 f24 >= 0x20: f09 = 2, f24 = 0, return; otherwise
 * f24 += 6 and f18 += f26. */
void func_801287D4(StgRec *h) {
    StgFx *arg0 = (StgFx *)h;
    s16 temp; /* matching: temp stays an s16 (an s32 local removes the original extra move and the eight-byte frame, changes twelve listing lines and shrinks the function from 228 to 216 bytes) */
    s32 mode;

    mode = arg0->f09; /* s32 local: the original compares signed (slti), a u8 field gives sltiu */
    if (mode != 1) {
        if (mode >= 2) {
            return;
        }
        if (mode != 0) {
            return;
        }
        arg0->f09 = 1;
        switch (*(s8 *)&arg0->f0C) {
        case 0:
            arg0->f18 = 0x2E000080;
            arg0->f26 = 8;
            break;
        case 1:
            arg0->f18 = 0x2E008000;
            arg0->f26 = 0x800;
            break;
        case 2:
            arg0->f18 = 0x2E008080;
            arg0->f26 = 0x808;
            break;
        }
    }
    temp = arg0->f24;
    if (temp >= 0x20) {
        arg0->f09 = 2;
        arg0->f24 = 0;
        return;
    }
    arg0->f24 = temp + 6;
    arg0->f18 += arg0->f26;
}

/* When the s16 f24 <= 0: func_80031988(rec) and return. Otherwise f24 -= 8 and f18 -= f26. */
void func_801288B8(StgRec *h) {
    if (((StgFx *)h)->f24 <= 0) {
        func_80031988((u8 *)h);
        return;
    }
    ((StgFx *)h)->f24 -= 8;
    ((StgFx *)h)->f18 -= ((StgFx *)h)->f26;
}

/* When f09 == 0: func_80031988(rec) and return. Otherwise: the word at +0x18 += 0xFFF5F5F6, the
 * halfword at +0x24 += f0C (a signed byte), f09--. */
void func_8012890C(StgRec *arg0) {
    if (arg0->f09 == 0) {
        func_80031988((u8 *)arg0);
        return;
    }
    *(s32 *)((u8 *)arg0 + 0x18) += 0xFFF5F5F6; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x24) += arg0->f0C; /* PS1-layout */
    arg0->f09--;
}

/* Calls D_80138CF8[f3](fx). */
void func_8012897C(ObjHdr *h) {
    PS1_FN(StgFxFn, D_80138CF8[((StgFx *)h)->f3])(((StgFx *)h));
}

/* Runs the state handler of a stage record: calls the function that the table D_80138CFC holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_801289B8(StgFx *hdr) {
    PS1_FN(StgFn, D_80138CFC[((StgRec *)hdr)->f08])(((StgRec *)hdr));
}

/* PS1-layout: the effect record (the StgFx slot, 0x48 bytes) as the spark initialiser fills it in. */
typedef struct {
    u8 kind;         /* 0x00 */
    u8 f01;          /* 0x01 */
    u8 pad2[6];
    u8 f08;          /* 0x08 */
    u8 f09;          /* 0x09 */
    u8 f0A;          /* 0x0A */
    u8 f0B;          /* 0x0B */
    u8 pad0C;
    s8 f0D;          /* 0x0D */
    u8 pad0E[6];
    u32 f14;         /* 0x14 */
    u32 f18;         /* 0x18 */
    u16 f1C;         /* 0x1C */
    u16 f1E;         /* 0x1E */
    u16 f20;         /* 0x20 */
    u8 f22;          /* 0x22 */
    u8 f23;          /* 0x23 */
    u16 f24;         /* 0x24 */
    u8 pad26[6];
    u16 f2C;         /* 0x2C */
    s16 f2E;         /* 0x2E */
    u32 f30;         /* 0x30 */
    u32 f34;         /* 0x34 */
    u16 f38;         /* 0x38 */
    u16 f3A;         /* 0x3A */
    u16 f3C;         /* 0x3C */
    u8 pad3E[2];
    u8 f40;          /* 0x40 */
    u8 f41;          /* 0x41 */
    s16 f42;         /* 0x42 */
    u8 pad44[4];
} StgFxSparkInit;
PS1_LAYOUT(StgFxSparkInit, 0x48);
/* Effect handler: resets a freshly made spark record (state 1, shade 0x80, random f41 0..3 picking the f22/f23
 * pair from the D_80138CDC table, f24 = 0x20), copies f1C/f1E/f20 to f38/f3A/f3C, and starts the 0x20-frame
 * motion via func_800341BC. Same asm as st13's func_80104B68 (tools/families.py). */
void func_801289F4(StgRec *h) {
    StgFxSparkInit *fx = (StgFxSparkInit *)h;
    u32 shade;

    fx->f08 = 1;
    fx->f40 = 0x80;
    fx->f2E = 0x24;
    fx->f09 = 0;
    fx->f0A = 0;
    fx->f0B = 0;
    fx->f2C = 0;
    fx->kind = fx->kind | 2;
    fx->f42 = fx->f0D;
    fx->f41 = rand() & 3;
    fx->f30 = 0;
    fx->f34 = 0;
    fx->f38 = fx->f1C;
    fx->f3A = fx->f1E;
    fx->f3C = fx->f20;
    shade = fx->f40;
    fx->f14 = 0x3D08002E;
    fx->f18 = 0x2E000000 | ((u32)shade << 16) | ((u32)shade << 8) | shade;
    /* f41 is read again for f23 (not cached in a local): caching it changes 8 lines and shrinks the function from 308 to 300 bytes */
    fx->f22 = D_80138CDC[fx->f41 * 2];
    fx->f23 = D_80138CDD[fx->f41 * 2];
    fx->f24 = 0x20;
    func_800341BC((u8 *)fx + 0x1C /* PS1-layout */, 0x20, 0, 0xA000, fx->f01, (u8 *)fx + 0x30 /* PS1-layout */, 0x68000010, 0, 0x80);
}

/* PS1-layout: the effect record (the StgFx slot, 0x48 bytes) as this handler sees the part before 0x28 and the flags. */
typedef struct {
    u8 pad0;
    u8 f01;          /* 0x01 */
    u8 pad2[6];
    u8 f08;          /* 0x08 */
    u8 pad9[0xF];
    u32 f18;         /* 0x18 */
    u16 f1C;         /* 0x1C */
    u16 f1E;         /* 0x1E */
    u16 f20;         /* 0x20 */
    u8 f22;          /* 0x22 */
    u8 f23;          /* 0x23 */
    u16 f24;         /* 0x24 */
    u8 pad26[8];
    s16 f2E;         /* 0x2E */
    u32 f30;         /* 0x30 */
    u8 pad34[0xC];
    u8 f40;          /* 0x40 */
    u8 pad41[3];
} StgFxSpark;
PS1_LAYOUT(StgFxSpark, 0x44);
/* PS1-layout: the part of the same record from 0x28 (angle, timers, the animation block at +8, the height base +0x12, the colour and frame bytes). */
typedef struct {
    s32 f0;          /* 0x28 */
    u16 f4;          /* 0x2C */
    s16 f6;          /* 0x2E */
    s32 f8;          /* 0x30 */
    u8 padC[6];
    u16 f12;         /* 0x3A */
    u8 pad14[4];
    u8 f18;          /* 0x40 */
    u8 f19;          /* 0x41 */
    u16 f1A;         /* 0x42 */
} StgFxSparkTail;
PS1_LAYOUT(StgFxSparkTail, 0x1C);
/* The same function as st13's func_80104C9C (identical asm: tools/families.py). */
/* Updates the effect shade, texture frame and oscillating position while
 * collision and flag checks allow. Clamps height through func_80048EA4,
 * calls func_800341BC and advances f08 on expiry or collision. */
void func_80128B28(StgRec *h) {
    StgFxSpark *effect_record = (StgFxSpark *)h;
    StgFxSparkTail *tail = (StgFxSparkTail *)((u8 *)effect_record + 0x28 /* PS1-layout */);
    StgPos ground_probe; /* func_80048EA4 copies all eight bytes of the position; w is never written (stack residue on the PS1) */
    s32 heading;
    s32 scale_input;
    s32 shade;
    s16 ground_height; /* kept s16: s32 changes 4 lines (628 -> 624 bytes) */

    if (func_80049C54((u8 *)effect_record + 0x1C /* PS1-layout */, (u8 *)effect_record + 0x1C /* PS1-layout */, D_80138CEC, effect_record->f01) == 0 && !(effect_record->f30 & 0x02000000)) {
        scale_input = effect_record->f2E;
        if (scale_input >= 6) {
            effect_record->f40 = 0x80;
        } else {
            effect_record->f40 = scale_input * 0x10;
        }
        shade = tail->f18;
        effect_record->f18 = 0x2E000000 | ((u32)shade << 16) | ((u32)shade << 8) | shade;
        tail->f19 = tail->f19 + 1;
        if (tail->f19 >= 7) {
            tail->f19 = 0;
        }
        effect_record->f22 = D_80138CDC[tail->f19 * 2];
        effect_record->f23 = D_80138CDD[tail->f19 * 2];
        effect_record->f24 = effect_record->f24 + 2;
        tail->f1A = tail->f1A + 1;
        heading = (tail->f0 + ((s32)((u32)rsin((u32)(tail->f1A & 0x3F) << 6) << 8) >> 12)) & 0xFFF;
        effect_record->f1C = effect_record->f1C + ((rsin(heading) * 0x28) >> 12);
        effect_record->f20 = effect_record->f20 + ((rcos(heading) * 0x28) >> 12);
        tail->f4 = (tail->f4 + 0x20) & 0xFFF;
        effect_record->f1E = tail->f12 + ((rsin(tail->f4) * 0x50) >> 12);
        ground_probe.x = effect_record->f1C;
        ground_probe.y = effect_record->f1E;
        ground_probe.z = effect_record->f20;
        PS1_RESIDUE(ground_probe.w);
        ground_probe.y = func_80048EA4((u8 *)&ground_probe, D_80138CEC, 0, effect_record->f01);
        ground_height = ground_probe.y;
        if (ground_height < (s16)effect_record->f1E) {
            effect_record->f1E = ground_height;
        }
        func_800341BC((u8 *)effect_record + 0x1C /* PS1-layout */, effect_record->f24, 0, 0xA000, effect_record->f01, (u8 *)tail + 8 /* PS1-layout */, 0x68000010, 0, 0x80);
        tail->f8 = 0;
        /* NEEDED: caching `tail->f6` in a local gives 6 differing lines, size 628 -> 620 B (formlint). */
        tail->f6 = tail->f6 - 1;
        if (tail->f6 == 0) { /* kept as a reread: a cached local changes 6 lines (628 -> 620 bytes) */
            effect_record->f08 = effect_record->f08 + 1;
        }
    } else {
        effect_record->f08 = effect_record->f08 + 1;
    }
}

/* obj = func_80036294((s8)f0C); obj->f0C is decremented; func_80031988(rec). */
void func_80128D9C(StgRec *arg0) {
    StgRec *obj = (StgRec *)func_80036294(*(s8 *)&arg0->f0C);
    obj->f0C = (u8)(obj->f0C - 1);
    func_80031988((u8 *)arg0);
}

/* Runs the state handler of a stage record: calls the function that the table D_80138D18 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80128DE0(ObjHdr *hdr) {
    PS1_FN(StgFn, D_80138D18[((StgRec *)hdr)->f08])(((StgRec *)hdr));
}

/* f08 = 1; f09 = 0; state = 0; f0B = 0; f0D = 0; f0E = 0; f0F = 0; then for each of the 4
 * eight-byte entries at +0x28: b0 = rand() & 0x1F, b1 = rand() & 0xF, b2 = (rand() & 0x3F) + 1, b3
 * = D_80138D08[f03 << 3] + (rand() & 0x1F), b4 = the halfword at D_80138D0A + (f03 << 3) (stored
 * into the byte), h6 = the halfword at D_80138D0C + (f03 << 3) + (rand() & 0x3F). */
void func_80128E1C(StgRec *arg0) {
    u8 i; /* asm: `andi s0,s2,0xff` narrows the counter (s2) that an addiu steps */
    Ent8 *tab;

    tab = (Ent8 *)((u8 *)arg0 + 0x28); /* PS1-layout */
    arg0->f08 = 1;
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0B = 0;
    arg0->f0D = 0;
    arg0->f0E = 0;
    arg0->f0F = 0;
    for (i = 0; i < 4; i++) {
        tab[i].b0 = (rand() & 0x1F);
        tab[i].b1 = (rand() & 0xF);
        tab[i].b2 = ((rand() & 0x3F) + 1);
        tab[i].b3 = (D_80138D08[arg0->f03 << 3] + (rand() & 0x1F));
        tab[i].b4 = *(u16 *)(D_80138D0A + (arg0->f03 << 3));
        tab[i].h6 = (*(u16 *)(D_80138D0C + (arg0->f03 << 3)) + (rand() & 0x3F));
    }
}

void func_801292AC(u32 end_xy, u16 end_z, u32 start_xy, s16 start_z, u8 bright);
#ifdef NON_MATCHING
/* Read the overlay table through PS1 RAM: its row fields have separate linker symbols. */
static u16 st1a_spark_table_half(u32 row, u32 offset) {
    u16 value;
    const u8 *p = PS1_P(u8, PS1_A(D_80138D08) + row * 8 + offset);
    memcpy(&value, p, sizeof value);
    return value;
}
/* Advances four sparks and emits their line packets. */
void func_80128F2C(StgRec *arg0) {
    StgRec *obj = (StgRec *)func_80036294((s8)arg0->f0C);
    Ent8 *entries = (Ent8 *)((u8 *)arg0 + 0x28); /* PS1-layout: actual four-entry record, signed radius in h6. */
    u32 i;
    for (i = 0; i < 4; ++i) {
        Ent8 *e = &entries[i];
        if (e->b2 == 0) { /* PS1-layout */
            struct { u16 x0, y0, z0, x1, y1, z1; } ends;
            s32 bright;
            s32 angle = (s16)((u32)e->b1 << 8); /* PS1-layout */
            s32 yaw = (s32)e->b0 * 128; /* PS1-layout */
            s32 radial = (rsin(angle) * ((s16)e->h6)) >> 12;
            s32 height = (rcos(angle) * ((s16)e->h6)) >> 12;
            ends.x0 = (u16)(obj->f38.x + ((rsin(yaw) * (s16)radial) >> 12));
            ends.z0 = (u16)(obj->f38.z + ((rcos(yaw) * (s16)radial) >> 12));
            ends.y0 = (u16)(obj->f38.y + height);
            radial = (rsin(angle) * (((s16)e->h6) + e->b3)) >> 12; /* PS1-layout */
            height = (rcos(angle) * (((s16)e->h6) + e->b3)) >> 12; /* PS1-layout */
            ends.x1 = (u16)(obj->f38.x + ((rsin(yaw) * (s16)radial) >> 12));
            ends.z1 = (u16)(obj->f38.z + ((rcos(yaw) * (s16)radial) >> 12));
            ends.y1 = (u16)(obj->f38.y + height);
            bright = ((s16)e->h6) >= 24 ? 16 : ((s16)e->h6) - 8;
            /* The target passes unwritten upper halves for the z words; the callee
             * consumes only each low half, so no uninitialised value is needed. */
            func_801292AC((u32)ends.x0 | ((u32)ends.y0 << 16), ends.z0,
                          (u32)ends.x1 | ((u32)ends.y1 << 16), (s16)ends.z1, (u8)bright);
            if ((*(u16 *)MEMMAP_PTR(SCRATCHPAD(2)) & 1) && e->b4 != 2) /* PS1-layout */
                e->b4--; /* PS1-layout */
            e->h6 = (u16)((u16)((s16)e->h6) - e->b4); /* PS1-layout */
            if (((s16)e->h6) < 8) {
                e->b0 = rand() & 0x1f; /* PS1-layout */
                e->b1 = rand() & 0x0f; /* PS1-layout */
                e->b2 = (rand() & 0x3f) + 1; /* PS1-layout */
                e->b3 = *PS1_P(u8, PS1_A(D_80138D08) + (u32)arg0->f03 * 8) + (rand() & 0x1f); /* PS1-layout */
                e->b4 = st1a_spark_table_half(arg0->f03, 2); /* PS1-layout */
                e->h6 = (u16)(st1a_spark_table_half(arg0->f03, 4) + (rand() & 0x3f));
            }
        } else {
            e->b2--; /* PS1-layout */
        }
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80127AE4", func_80128F2C);
#endif


/* Hands the record `rec` back to the 0x48-byte record pool at D_800A3B40: one call of func_80031988, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_8012928C(StgRec *rec) {
    func_80031988((u8 *)rec);
}

#ifdef NON_MATCHING
/* A 0x20-byte slot of the line buffer func_8002D4B8 hands out: a shaded 3D line (LINE_G2 code 0x52), as in shl_08 (PS1-layout, 0x20 bytes). */
typedef struct {
    u32 xy0;   /* 0x00 */
    u32 rgb0;  /* 0x04, colour | code 0x52 */
    u32 xy1;   /* 0x08 */
    u32 rgb1;  /* 0x0C */
    u32 z;     /* 0x10, (z0 << 16) + z1 */
    u32 f14;   /* 0x14 */
    u32 tpage; /* 0x18 */
    u32 f1C;   /* 0x1C */
} St1aSparkLine;
PS1_LAYOUT(St1aSparkLine, 0x20);

u32 *func_8002D4B8(void);

/* Spark-line effect: queues one shaded 3D line in a slot of func_8002D4B8's buffer, from start_xy (depth start_z) to end_xy (depth end_z),
 * each colour channel a random 6..13 times `bright`. Proposed name Stg_fx_spark_line. */
void func_801292AC(u32 end_xy, u16 end_z, u32 start_xy, s16 start_z, u8 bright) {
    St1aSparkLine *line;
    u32 red, green, blue;

    red = (rand() & 7) + 6;
    red = red * bright;
    green = (rand() & 7) + 6;
    green = green * bright;
    blue = (rand() & 7) + 6;
    blue = blue * bright;
    line = (St1aSparkLine *)func_8002D4B8(); /* no NULL check, as in the asm */
    line->xy0 = start_xy;
    line->rgb1 = 0x10101;
    line->xy1 = end_xy;
    line->rgb0 = ((red & 0xFF) << 16) | (((green & 0xFF) << 8) | 0x52000000) | (blue & 0xFF);
    line->tpage = 0xE1000020;
    line->z = ((u32)(s32)start_z << 16) + end_z;
}
#else
INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80127AE4", func_801292AC);
#endif


/* Calls D_80138D74[f3](fx). */
void func_801293A4(ObjHdr *h) {
    PS1_FN(StgFxFn, D_80138D74[((StgFx *)h)->f3])(((StgFx *)h));
}

/* Runs the state handler of a stage record: calls the function that the table D_80138D88 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_801293E0(StgFx *hdr) {
    PS1_FN(StgFn, D_80138D88[((StgRec *)hdr)->f08])(((StgRec *)hdr));
}

/* f08 = 1; f09, f0A, f0B, f0E and f0F = 0; kind |= 2; f0D -= 3; obj = func_80036294((s8)f0C); f1C,
 * f1E and f20 = the x, y and z of obj's f38 plus the D_80138D24, D_80138D26 and D_80138D28 entries
 * at index (s8)f0D * 3; f22 and f23 from D_80138D5C and D_80138D5D at f0F * 2; f18 = 0x2E808080;
 * f14 = 0x3D080029; f24 = 0x10. */
void func_8012941C(StgRec *h) {
    StgFx *arg0 = (StgFx *)h;
    StgRec *obj;

    arg0->f08 = 1;
    arg0->f09 = 0;
    arg0->f0A = 0;
    arg0->f0B = 0;
    arg0->f0E = 0;
    arg0->f0F = 0;
    arg0->kind |= 2;
    arg0->f0D -= 3;
    obj = (StgRec *)func_80036294(*(s8 *)&arg0->f0C);
    arg0->f1C = obj->f38.x + D_80138D24[*(s8 *)&arg0->f0D * 3];
    arg0->f1E = obj->f38.y + D_80138D26[*(s8 *)&arg0->f0D * 3];
    arg0->f20 = obj->f38.z + D_80138D28[*(s8 *)&arg0->f0D * 3];
    arg0->f22 = D_80138D5C[arg0->f0F * 2];
    arg0->f23 = D_80138D5D[arg0->f0F * 2]; /* stored before the constants: store order kept for the match */
    arg0->f18 = 0x2E808080; /* matching form: f18 is stored before f14 (swapping them changes six lines) */
    arg0->f14 = 0x3D080029;
    arg0->f24 = 0x10;
}

/* f22 and f23 from D_80138D5C and D_80138D5D at f0F * 2; f0F++; when f0F >= 8: f08 = 2. */
void func_80129544(StgRec *h) {
    StgFx *arg0 = (StgFx *)h;
    arg0->f22 = D_80138D5C[arg0->f0F * 2];
    arg0->f23 = D_80138D5D[arg0->f0F * 2];
    arg0->f0F++;
    if (arg0->f0F >= 8) {
        arg0->f08 = 2;
    }
}

/* Hands the record `rec` back to the 0x48-byte record pool at D_800A3B40: one call of func_80031988, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_801295A0(StgRec *rec) {
    func_80031988((u8 *)rec);
}

/* Runs the state handler of a stage record: calls the function that the table D_80138D94 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_801295C0(StgFx *hdr) {
    PS1_FN(StgFn, D_80138D94[((StgRec *)hdr)->f08])(((StgRec *)hdr));
}

/* f08 = 1; the halfword at +0x20 = 0x188; f09, state, f0B, f0E and f0F = 0; the halfwords at +0x1C
 * and +0x1E = 0 and -0xD4; the halfword at +0x28 = (s16)(f0D * 0xC + 0xF). */
void func_801295FC(StgRec *arg0) {
    arg0->f08 = 1;
    *(s16 *)&arg0->f20 = 0x188; /* PS1-layout */
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0B = 0;
    arg0->f0E = 0;
    arg0->f0F = 0;
    ((s16 *)&arg0->f1C)[0] = 0; /* PS1-layout */
    ((s16 *)&arg0->f1C)[1] = -0xD4; /* PS1-layout */
    *(s16 *)&arg0->f28 = (s16)(arg0->f0D * 0xC + 0xF); /* PS1-layout */
}

/* The halfword at +0x28 is decremented; when it reaches 0: f08 = 2. */
void func_80129648(StgRec *arg0) {
    u16 temp_v0;

    temp_v0 = *(u16 *)&arg0->f28 - 1;
    *(u16 *)&arg0->f28 = temp_v0;
    if (((u32)temp_v0 << 0x10) == 0) {
        arg0->f08 = 2;
    }
}

/* The s16 f1E = -0xC8 - ((rcos(s16 at +0x28 * 0x10) * 0xC8) >> 0xC); calls func_80129714(rec); the
 * halfword at +0x28 is incremented; when the new s16 value is >= 0x81: f08 = 3. */
void func_80129670(StgRec *h) {
    StgFx *arg0 = (StgFx *)h;
    s16 temp_v0;

    arg0->f1E = (s16) (-0xC8 - ((s32) (rcos(*(s16 *)&arg0->f28 * 0x10) * 0xC8) >> 0xC));
    func_80129714(arg0);
    temp_v0 = (u16) *(s16 *)&arg0->f28 + 1;
    *(s16 *)&arg0->f28 = temp_v0;
    if (temp_v0 >= 0x81) {
        arg0->f08 = 3;
    }
}

/* Hands the record `rec` back to the 0x48-byte record pool at D_800A3B40: one call of func_80031988, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_801296F4(StgRec *rec) {
    func_80031988((u8 *)rec);
}

#ifdef NON_MATCHING
/* Draws nine adjacent textured panels using the record's current y coordinate.
 * Captures each point before allocation and writes both coordinate words;
 * the original unassigned point halfword is defined as zero in C. */
void func_80129714(void *record) {
    StgFx *rec = record;
    u8 panelIndex; /* ASM andi at 80129758/801297D4 narrows the counter; u32: 54 lines, 188/252 B versus 44 lines, 204/252 B. */
    u32 *packet;

    for (panelIndex = 0; panelIndex < 9; panelIndex++) {
        union { s16 half[4]; u32 word[2]; } point;
        point.half[0] = panelIndex * 50 - 200;
        point.half[1] = rec->f1E;
        point.half[2] = 512;
        point.half[3] = 0;
        packet = func_8002D464();
        /* Texture/color fields, then the captured point and panel coordinates. */
        packet[1] = 0x2E202020;
        packet[3] = 0x3D480040;
        packet[5] = 0x002E005F;
        packet[7] = 0x1F40;
        packet[9] = 0x1F5F;
        packet[2] = point.word[0];
        packet[4] = point.word[1];
        packet[6] = 0x40;
        packet[8] = 0;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80127AE4", func_80129714);
#endif

/* Runs the state handler of a stage record: calls the function that the table D_80138DA4 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80129810(StgFx *hdr) {
    PS1_FN(StgFn, D_80138DA4[((StgRec *)hdr)->f08])(((StgRec *)hdr));
}

/* f08 = 1; f09, f0A and f0B = 0; kind |= 2; f0E = D_80138D56[(s8)f0D * 4]; f0F = 0; obj =
 * func_80036294((s8)f0C); f1C, f1E and f20 = the x, y and z of obj's pos plus the D_80138D48,
 * D_80138D4A and D_80138D4C entries at index (s8)f0D * 3; f22 and f23 from D_80138D5C and
 * D_80138D5D at f0F * 2; f18 = 0x2E808080; f14 = 0x3DC00029; f24 = D_80138D54[(s8)f0D * 2]. */
void func_8012984C(StgRec *h) {
    StgFx *arg0 = (StgFx *)h;
    StgRec *obj;

    arg0->f08 = 1;
    arg0->f09 = 0;
    arg0->f0A = 0;
    arg0->f0B = 0;
    arg0->kind |= 2;
    arg0->f0E = D_80138D56[*(s8 *)&arg0->f0D * 4];
    arg0->f0F = 0; /* stored after f0E: store order kept for the match */
    obj = (StgRec *)func_80036294(*(s8 *)&arg0->f0C);
    arg0->f1C = obj->pos.x + D_80138D48[*(s8 *)&arg0->f0D * 3];
    arg0->f1E = obj->pos.y + D_80138D4A[*(s8 *)&arg0->f0D * 3];
    arg0->f20 = obj->pos.z + D_80138D4C[*(s8 *)&arg0->f0D * 3];
    arg0->f22 = D_80138D5C[arg0->f0F * 2];
    arg0->f23 = D_80138D5D[arg0->f0F * 2];
    arg0->f18 = 0x2E808080; /* matching form: f18 is stored before f14 (swapping them changes six lines) */
    arg0->f14 = 0x3DC00029;
    arg0->f24 = D_80138D54[*(s8 *)&arg0->f0D * 2];
}

/* f22 and f23 from D_80138D5C and D_80138D5D at f0F * 2; f0F++; when f0F >= 8: f0F = 0.
 * Then, separately: when (s8)f0E != D_800C4C51: f08 = 2. */
void func_80129990(StgRec *h) {
    ((StgFx *)h)->f22 = D_80138D5C[((StgFx *)h)->f0F * 2];
    ((StgFx *)h)->f23 = D_80138D5D[((StgFx *)h)->f0F * 2];
    ((StgFx *)h)->f0F++;
    if (((StgFx *)h)->f0F >= 8) {
        ((StgFx *)h)->f0F = 0;
    }
    if (*(s8 *)&((StgFx *)h)->f0E != D_800C4C51) {
        ((StgFx *)h)->f08 = 2;
    }
}

/* Hands the record `rec` back to the 0x48-byte record pool at D_800A3B40: one call of func_80031988, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_80129A04(StgRec *rec) {
    func_80031988((u8 *)rec);
}

/* Runs the state handler of a stage record: calls the function that the table D_80138DB0 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80129A24(StgFx *hdr) {
    PS1_FN(StgFn, D_80138DB0[((StgRec *)hdr)->f08])(((StgRec *)hdr));
}

/* func_80036294((s8)f0C) is called and its result unused; f08 = 1; f09 and f0A = 0; f0B = 0x10;
 * f0E = 0; kind |= 2; f0F = rand() & 7; f14 = 0x3DC00029; f24 = 0x40; calls func_80129BD8(rec). */
void func_80129A60(StgRec *h) {
    StgFx *arg0 = (StgFx *)h;

    func_80036294(*(s8 *)&arg0->f0C);
    arg0->f08 = 1;
    arg0->f09 = 0;
    arg0->f0A = 0;
    arg0->f0B = 0x10;
    arg0->f0E = 0;
    arg0->kind |= 2;
    arg0->f0F = rand() & 7;
    arg0->f14 = 0x3DC00029;
    arg0->f24 = 0x40;
    func_80129BD8(arg0);
}

/* obj = func_80036294(f0C); calls func_80129BD8(rec); f0F++ and when it is >= 8: f0F = 0.
 * Then, separately: when mask 0x01 of obj's f00 is clear: func_80031988(rec); and when obj's f38.y
 * != 0: f08 = 2. */
void func_80129AE0(StgRec *h) {
    StgRec *obj;

    obj = (StgRec *)func_80036294(h->f0C);
    func_80129BD8(h);
    ((StgFx *)h)->f0F++;
    if (((StgFx *)h)->f0F >= 8) {
        ((StgFx *)h)->f0F = 0;
    }
    if (!(obj->f00 & 1)) {
        func_80031988((u8 *)h);
    }
    if (obj->f38.y != 0) {
        h->f08 = 2;
    }
}

/* func_80036294((s8)f0C) is called and its result unused; calls func_80129BD8(rec); f0B -= 2; when
 * f0B == 0: func_80031988(rec). */
void func_80129B7C(StgRec *arg0) {
    func_80036294(*(s8 *)&arg0->f0C);
    func_80129BD8(arg0);
    arg0->f0B -= 2;
    if (arg0->f0B == 0) {
        func_80031988((u8 *)arg0);
    }
}

extern s32 D_800A39F0[];
#ifdef NON_MATCHING
/* Copies its owner position and faces the captured camera x/z point.
 * Applies sine/cosine offsets and a vertical drop, then reads signed-frame
 * texture bytes and packs the shade reloaded after the trig calls. */
void func_80129BD8(void *record) {
    StgFx *rec = record;
    StgRec *owner = (StgRec *)func_80036294((s8)rec->f0C);
    StgPos eye;
    s32 angle;
    s32 offset;
    s32 frame;
    u32 color;

    rec->f1C = owner->f38.x;
    rec->f1E = owner->f38.y;
    rec->f20 = owner->f38.z;
    eye.x = D_800A39F0[0];
    eye.y = D_800A39F0[1]; /* Defined unused read: the original captures all three eye words before ratan2. */
    eye.z = D_800A39F0[2];
    angle = ratan2(eye.x - rec->f1C, eye.z - rec->f20) & 0xFFF;
    offset = rsin(angle);
    rec->f1C += (s32)((u32)offset * 60) >> 12;
    rec->f1E -= 230;
    offset = rcos(angle);
    rec->f20 += (s32)((u32)offset * 60) >> 12;
    frame = (s8)rec->f0F;
    rec->f22 = *PS1_P(u8, PS1_A(D_80138D5C) + frame * 2);
    color = rec->f0B;
    rec->f18 = 0x2E000000 | (color << 3) * 0x00010101u;
    rec->f23 = *PS1_P(u8, PS1_A(D_80138D5D) + frame * 2);
}
#else
INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80127AE4", func_80129BD8);
#endif

/* Runs the state handler of a stage record: calls the function that the table D_80138DBC holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80129D28(StgFx *hdr) {
    PS1_FN(StgFn, D_80138DBC[((StgRec *)hdr)->f08])(((StgRec *)hdr));
}

/* func_80036294((s8)f0C) is called and its result unused; f08 = 1; f09 and f0A = 0; f0B = 0x10;
 * kind |= 0x22; f0F = rand() & 1; calls func_80129EC4(rec). */
void func_80129D64(StgRec *h) {
    StgFx *arg0 = (StgFx *)h;

    func_80036294(*(s8 *)&arg0->f0C);
    arg0->f08 = 1;
    arg0->f09 = 0;
    arg0->f0A = 0;
    arg0->f0B = 0x10;
    arg0->kind |= 0x22;
    arg0->f0F = rand() & 1;
    func_80129EC4((u8 *)arg0);
}

/* Same shape as func_80129AE0 but calls func_80129EC4(rec) and wraps f0F to 0 when it is >= 3: obj
 * = func_80036294(f0C); func_80129EC4(rec); f0F++; then, separately, func_80031988(rec) when mask
 * 0x01 of obj's f00 is clear, and f08 = 2 when obj's f38.y != 0. */
void func_80129DCC(StgRec *h) {
    StgRec *obj;

    obj = (StgRec *)func_80036294(h->f0C);
    func_80129EC4((u8 *)h);
    ((StgFx *)h)->f0F++;
    if (((StgFx *)h)->f0F >= 3) {
        ((StgFx *)h)->f0F = 0;
    }
    if (!(obj->f00 & 1)) {
        func_80031988((u8 *)h);
    }
    if (obj->f38.y != 0) {
        h->f08 = 2;
    }
}

/* func_80036294((s8)f0C) is called and its result unused; calls func_80129EC4(rec); f0B -= 2; when
 * f0B == 0: func_80031988(rec). */
void func_80129E68(StgRec *arg0) {
    func_80036294(*(s8 *)&arg0->f0C);
    func_80129EC4((u8 *)arg0);
    arg0->f0B -= 2;
    if (arg0->f0B == 0) {
        func_80031988((u8 *)arg0);
    }
}

#ifdef NON_MATCHING
PS1_LAYOUT(StgFx, 0x48);
extern u8 D_80138D6C[], D_80138D6D[];
extern u32 D_800C4C6C[];
extern u32 D_80138DC8[], D_80138DD8[];
extern s16 D_80138DE8[], D_80138DEA[], D_80138DEC[];
/* Places an orbit sprite relative to its owner and the active player.
 * Reads signed table selectors and sequences trig calls before table reloads.
 * Writes position, texture and shade, with scene-specific texture selection.
 * Runs while the owning effect updates its visible sprite. */
void func_80129EC4(u8 *record) {
    StgFx *sprite = (StgFx *)record;
    StgRec *owner = (StgRec *)func_80036294((s8)sprite->f0C);
    StgRec *player;
    s32 angle;
    s32 offset;
    u32 shade;
    u16 scene;

    player = PS1_P(StgRec, D_800C4C6C[0]);
    sprite->f1C = owner->f38.x;
    sprite->f1E = owner->f38.y;
    sprite->f20 = owner->f38.z;
    angle = ratan2(player->pos.x - sprite->f1C, player->pos.z - sprite->f20) & 0xFFF;
    offset = rsin(angle);
    offset = (s32)((u32)offset * (u32)(s32)*PS1_P(s16, PS1_A(D_80138DEA) + (s8)sprite->f0E * 8)) >> 12;
    sprite->f1C += offset;
    sprite->f1E -= *PS1_P(u16, PS1_A(D_80138DEC) + (s8)sprite->f0E * 8);
    offset = rcos(angle);
    offset = (s32)((u32)offset * (u32)(s32)*PS1_P(s16, PS1_A(D_80138DEA) + (s8)sprite->f0E * 8)) >> 12;
    sprite->f20 += offset;
    sprite->f22 = *PS1_P(u8, PS1_A(D_80138D6C) + sprite->f0F * 2);
    sprite->f23 = *PS1_P(u8, PS1_A(D_80138D6D) + sprite->f0F * 2);
    sprite->f24 = *PS1_P(s16, PS1_A(D_80138DE8) + (s8)sprite->f0E * 8);
    shade = sprite->f0B * 6u;
    sprite->f18 = 0x2E000000u | shade | (shade << 8) | (shade << 16);
    sprite->f14 = 0x3DC0002E;
    sprite->f26 = *PS1_P(u32, PS1_A(D_80138DC8) + (s8)sprite->f0D * 4);
    scene = *(u16 *)(D_800C4C48 + 8); /* PS1-layout: complete scene record halfword. */
    if ((u16)(scene - 0x1B00) <= 0x100 && (scene & 255) == 0) {
        sprite->f26 = *PS1_P(u32, PS1_A(D_80138DD8) + (s8)sprite->f0D * 4);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80127AE4", func_80129EC4);
#endif

/* Calls D_80138EE8[f08](rec). */
void func_8012A0DC(ObjHdr *h) {
    PS1_FN(StgFn, D_80138EE8[((StgRec *)h)->f08])(((StgRec *)h));
}

extern u8 D_80138E10[];
extern u8 D_80138E12[];

typedef struct {
    u8 kind;         /* 0x00 */
    u8 pad1[2];
    u8 f03;          /* 0x03 */
    u8 pad4[4];
    u8 f08;          /* 0x08 */
    u8 pad9;
    u8 f0A;          /* 0x0A */
    u8 f0B;          /* 0x0B */
    s8 f0C;          /* 0x0C */
    s8 f0D;          /* 0x0D */
    s8 f0E;          /* 0x0E */
    u8 pad0F[9];
    s32 f18;         /* 0x18 */
    s32 f1C;         /* 0x1C */
    s32 f20;         /* 0x20 */
    s32 f24;         /* 0x24 */
    s32 f28;         /* 0x28 */
    s32 f2C;         /* 0x2C */
    s32 f30;         /* 0x30 */
    s32 f34;         /* 0x34 */
    s16 pad38;
    s16 f3A;         /* 0x3A */
    u16 padB;
    s16 f3E;         /* 0x3E */
    u32 f40;         /* 0x40 */
    u16 f44;         /* 0x44 */
    u16 f46;         /* 0x46 */
} StgFxA118;
PS1_LAYOUT(StgFxA118, 0x48);

/* Effect handler: initialises a fresh effect record (colour 0x02808080, texture words from D_80138E10/E12 by f03 and
   f0D; f18/f20/f28 are set to 0x1000 but their low halfwords are cleared, so they end 0), then calls func_8002F9C4
   with a frame index (low nibble of f03 kept when 4..6, else 4 or 5; +2 when f0E is 0, so 6 becomes 8) and plays
   sound 0xA1 if f0C is set. */
void func_8012A118(StgRec *h) {
    StgFxA118 *fx = (StgFxA118 *)h;
    u32 t;

    fx->kind |= 2;
    /* f03 is read again below (not cached in a local): caching it changes 21 lines and shrinks the function from 344 to 336 bytes */
    t = fx->f03 & 0xF;
    /* f0D is read twice (not cached in a local): caching it changes 14 lines and shrinks the function from 344 to 332 bytes */
    fx->f44 = *(u16 *)&D_80138E10[t * 16 + fx->f0D * 4];
    fx->f46 = *(u16 *)&D_80138E12[t * 16 + fx->f0D * 4];
    fx->f40 = 0x2808080;
    fx->f0A = 0;
    fx->f3E = 0;
    fx->f18 = 0x1000;
    fx->f1C = 0;
    fx->f20 = 0x1000;
    fx->f24 = 0;
    fx->f28 = 0x1000;
    fx->f2C = 0;
    fx->f30 = 0;
    fx->f34 = 0;
    *(s16 *)&fx->f28 = 0;
    *(s16 *)&fx->f20 = 0;
    *(s16 *)&fx->f18 = 0;
    if (fx->f03 & 0x80) {
        t = 4;
    } else {
        t = fx->f03 & 0xF;
        switch (t) {
        case 4:
        case 5:
        case 6:
            break;
        default:
            t = (~fx->f3A < 0x1E) ? 4 : 5;
            break;
        }
    }
    if (fx->f0E == 0) {
        t += 2;
    }
    func_8002F9C4((u8 *)fx, (u8 *)&t);
    fx->f0B = 0;
    fx->f08++;
    if (fx->f0C != 0) {
        func_8001A050(0xA1, (StgPos *)((u8 *)fx + 0x38 /* PS1-layout */));
    }
}

extern u8 D_80138EE0[8];
extern u32 D_80138EF4[];
extern u8 D_801397DC[];

/* Per-frame step of an effect object (kind not shown): runs the state handler D_80138EF4[f09], reads the colour from the byte
 * table D_80138EE0 (row f0E, column f0D; plus 0x20 when D_800C1B6B is below 2) and fires func_800341BC from the position f38
 * (radius f38.w / 2, 0xA000, colour | 0x10000000). */
void func_8012A270(StgRec *obj) {
    u32 color;
    u8 *color_tab;

    PS1_FN(StgFn, D_80138EF4[obj->f09])(obj);
    if (D_800C1B6B >= 2) {
        color_tab = D_80138EE0;
        color = (color_tab + (s8)obj->f0E * 4)[obj->f0D]; /* f0E and f0D are read in both arms: cached in locals they give 7 and 11 differing lines (size 260 -> 252 and 264 B) */
    } else {
        color_tab = D_80138EE0;
        color = (color_tab + (s8)obj->f0E * 4)[obj->f0D] + 0x20;
    }
    func_800341BC((u8 *)obj + 0x38 /* PS1-layout */, obj->f38.w / 2, 0, 0xA000, obj->f01, D_801397DC, color | 0x10000000, 0, 0x80);
}

extern s16 D_80138E80[];
extern u16 D_80138E82[];
extern s16 D_80138E84[];
extern s16 D_80138EA0[];
extern s16 D_80138EC0[];
extern u8 D_80138EC2[];

/* Scales and fades a record by its phase (f03 & 0xF): the size f3E grows by the speed f44 (itself sped by f46) against the limits of row f0D in
 * D_80138E80/D_80138EA0/D_80138EC0; the brightness lands in the colour word f40, then the matrix at 0x18 becomes a scale by f3E turned by
 * the spin byte f0B. A size or phase that runs out clears f3E and moves the record to its next step (f08). */
void func_8012A374(StgRec *r) {
    MATRIX *m;
    s32 a;
    s32 lim;
    s32 len;
    u32 t; /* stays unsigned: an s32 changes 1 line */

    switch (r->f03 & 0xF) { /* f03 read again below: caching it in a local changes 27 lines (848 -> 836 B) */
    case 0:
    default:
        r->f44 += r->f46;
        r->f38.w += r->f44;
        if (r->f44 <= 0) {
            lim = D_80138E80[r->f0D * 4]; /* f0D read per use: caching it changes 80 lines (848 -> 804 B) */
            if (r->f38.w < lim) {
                r->f38.w = 0;
                r->f08++;
                return;
            }
            r->f46 = 0;
            r->f44 = D_80138E82[r->f0D * 4];
            if (r->f38.w <= D_80138E84[r->f0D * 4]) {
                a = (s32)((u32)(r->f38.w - lim) << 7) / r->f38.w;
            } else {
                a = 0x80;
            }
        } else {
            a = 0x80;
        }
        if (a < 0) {
            a = 0;
        }
        r->f40 = (a | 0x2000000 | (u32)a << 8) | ((u32)a << 16);
        break;
    case 1:
        r->f44 += r->f46;
        r->f38.w += r->f44;
        len = r->f38.w;
        if (len <= 0) {
            r->f38.w = 0;
            r->f08++;
            return;
        }
        lim = D_80138EA0[r->f0D * 4];
        if (r->f44 <= 0 && lim >= len) {
            a = 0x60 - (s32)((u32)(lim - len) << 7) / lim;
        } else {
            a = 0x80;
        }
        if (a >= 0x100) {
            a = 0xFF;
        }
        if (a < 0) {
            a = 0;
        }
        r->f40 = (a | 0x2000000 | (u32)a << 8) | ((u32)a << 16);
        break;
    case 2:
        r->f44 += r->f46;
        r->f38.w += r->f44;
        if (r->f44 <= 0) {
            r->f38.w = 0;
            r->f08++;
            return;
        }
        if (D_80138EC0[r->f0D * 4] < r->f38.w) {
            t = r->state += D_80138EC2[r->f0D * 8];
            if (t <= 0x80) {
                a = 0x80 - t;
            } else {
                a = 0;
            }
        } else {
            a = 0x80;
        }
        r->f40 = (a | 0x2000000 | (u32)a << 8) | ((u32)a << 16);
        break;
    case 3:
        r->f38.w = r->f0F * 2; /* f0F read twice: caching it changes 3 lines */
        if ((s8)r->f0F == 0) {
            r->f38.w = 0;
            r->f08++;
            return;
        }
        a = (u8)r->f0D; /* the byte unsigned (lbu): without the cast 1 line changes */
        r->f40 = (a | 0x2000000 | (u32)a << 8) | ((u32)a << 16);
        break;
    }
    if (r->f03 & 0x20) {
        r->f38.y -= 0x28;
    }
    m = (MATRIX *)((u8 *)r + 0x18); /* PS1-layout: the matrix at 0x18 */
    *(s32 *)m = 0x1000; /* PS1-layout */
    *(s32 *)((u8 *)m + 0x8) = 0x1000; /* PS1-layout */
    *(s32 *)((u8 *)m + 0x10) = 0x1000; /* PS1-layout */
    *(s32 *)((u8 *)m + 0x4) = 0; /* PS1-layout */
    *(s32 *)((u8 *)m + 0xC) = 0; /* PS1-layout */
    m->t[0] = 0;
    m->t[1] = 0;
    m->t[2] = 0;
    m->m[0][0] = m->m[1][1] = m->m[2][2] = r->f38.w;
    RotMatrixY((u32)++r->f0B << 7, m);
}

/* Empty handler; its arguments are unused and it makes no calls.
 * The owning object is unidentified. */
void func_8012A6C4(StgRec *unused) {}

/* Empty handler; its arguments are unused and it makes no calls.
 * The owning object is unidentified. */
void func_8012A6CC(StgRec *unused) {}

/* Hands the record `rec` back to the 0x48-byte record pool at D_800A3B40: one call of func_80031988, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_8012A6D4(StgRec *rec) {
    func_80031988((u8 *)rec);
}

/* Runs the state handler of a stage record: calls the function that the table D_80138F3C holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_8012A6F4(ObjHdr *hdr) {
    PS1_FN(StgFn, D_80138F3C[((StgRec *)hdr)->f08])(((StgRec *)hdr));
}

/* f24 = 0x20; (s8)f0C = -0x80; f14 = 0x3D48002C; f18 = 0x2EC06060; f0D = 0; kind |= 0x22. Then,
 * when f3 != 0: f0E = D_80138F1C[0], f22 = D_80138F18[(s8)f0D * 3], f23 = D_80138F1A[(s8)f0D * 3];
 * otherwise the same three from D_80138F04, D_80138F00 and D_80138F02. After that, in both cases:
 * f08 = 1, f0B = 0. */
void func_8012A730(StgRec *h) {
    StgFx *arg0 = (StgFx *)h;

    arg0->f24 = 0x20;
    *(s8 *)&arg0->f0C = -0x80; /* signed store: the constant is -0x80, not 0x80 (f0C is declared u8) */
    arg0->f14 = 0x3D48002C; /* f14 before f18 only to get the original register and store order */
    arg0->f18 = 0x2EC06060;
    arg0->f0D = 0;
    arg0->kind |= 0x22;
    if (arg0->f3 != 0) {
        arg0->f0E = D_80138F1C[0];
        arg0->f22 = D_80138F18[(s8)arg0->f0D * 3];
        arg0->f23 = D_80138F1A[(s8)arg0->f0D * 3];
    } else {
        arg0->f0E = D_80138F04[0];
        arg0->f22 = D_80138F00[(s8)arg0->f0D * 3];
        arg0->f23 = D_80138F02[(s8)arg0->f0D * 3];
    }
    arg0->f08 = 1;
    arg0->f0B = 0;
}

/* f0E is decremented; when it reaches 0, f0D is stepped and the next entry is loaded: when f3
 * != 0: f24 += 8, f0D++, f0E = D_80138F1C[(s8)f0D * 6], f22 = D_80138F18[(s8)f0D * 3], f23 =
 * D_80138F1A[(s8)f0D * 3]; otherwise f0D++ and the same three from D_80138F04, D_80138F00 and
 * D_80138F02. Then, separately: when f0E == 0x80: f08 = 2. */
void func_8012A824(StgRec *h) {
    StgFx *arg0 = (StgFx *)h;
    u32 n;
    u8 i; /* narrow copy of f0D kept for the match: the asm sign-extends the stepped index (a wider i changes 12 lines); the timer test below is shifted for the same reason */

    n = arg0->f0E - 1;
    arg0->f0E = n;
    if (((u32)n << 0x18) == 0) {
        if (arg0->f3 != 0) { /* the index step is written in each arm (as the asm has it) */
            arg0->f24 += 8;
            i = arg0->f0D + 1;
            arg0->f0D = i;
            arg0->f0E = D_80138F1C[(s8)i * 6];
            arg0->f22 = D_80138F18[(s8)arg0->f0D * 3];
            arg0->f23 = D_80138F1A[(s8)arg0->f0D * 3];
        } else {
            i = arg0->f0D + 1;
            arg0->f0D = i;
            arg0->f0E = D_80138F04[(s8)i * 6];
            arg0->f22 = D_80138F00[(s8)arg0->f0D * 3];
            arg0->f23 = D_80138F02[(s8)arg0->f0D * 3];
        }
    }
    if (arg0->f0E == 0x80) {
        arg0->f08 = 2;
    }
}

/* func_80031988(rec). */
void func_8012A964(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    func_80031988(arg0);
}

/* One spark of a burst: start values (4 halfwords), their per-step deltas (4), a colour index into D_80138F48 and a shade (PS1-layout, 0x14 bytes). */
typedef struct {
    s16 p[4];
    s16 d[4];
    u8 col;
    u8 shade;
    u8 pad12[2];
} St1aSpark;
/* The burst table has two words per kind (PS1-layout): the address of the sparks, then their count. */
extern u32 D_801393A0[];
extern s32 D_801393A4[];
extern u8 D_80138F48[];
extern u8 D_80138F49[];
extern u8 D_80138F4A[];
extern u8 D_80138F4B[];

/* Switch on f08. Case 0: f28 = 0, f08++, then falls into case 1. Case 1: f28++; walks the
 * St1aSpark array whose address is D_801393A0[f3 * 2], D_801393A4[f3 * 2] entries (re-read each
 * test); for each spark: q.x, q.y, q.z and q.w = (p[i] + d[i] * f28) >> 4 (unsigned shift, stored
 * as u16, s16, s16, s16); the colour index col selects r and g from D_80138F48 and D_80138F49 and
 * r2 and g2 as r and g plus the D_80138F4A and D_80138F4B entries, all at col * 4; pk =
 * func_8002D464(); pk[1] = 0x2C808080 - shade * 0x80808; pk[2] = q.x | (q.y << 16); pk[4] = q.z;
 * pk[3] = (g << 8) | (r & 0xFF) | 0x3E400000; pk[5] = (g << 8) | (r2 & 0xFF) | 0x70000; pk[7] =
 * ((g2 & 0xFF) << 8) | (r & 0xFF); pk[8] = 0; pk[9] = ((g2 & 0xFF) << 8) | (r2 & 0xFF); pk[6] =
 * q.w. Other values of f08 do nothing. */
void func_8012A984(ObjHdr *h) {
    StgFx *arg0 = (StgFx *)h;
    St1aSpark *sp;
    s32 i;
    struct { /* the four stepped values live on the stack: the asm stores and reloads them around the call */
        u16 x; /* narrow: widening it to int changes 28 lines */
        s16 y; /* narrow: widening it changes 26 lines */
        s16 z; /* narrow: widening it changes 24 lines */
        s16 w; /* narrow: widening it changes 22 lines */
    } q;
    u32 *pk;
    s32 r; /* an int: the asm masks it with 0xFF below and a u8 would make that mask vanish */
    u8 g; /* a u8: the shift below is not preceded by a mask in the asm (widening it changes 4 lines) */
    s32 r2;
    s32 g2;
    u32 gs;
    u32 g2s;
    u32 rm;
    u32 r2m;
    u32 col;

    switch (arg0->f08) {
    case 0:
        arg0->f28 = 0;
        arg0->f08++;
        /* fallthrough */
    case 1:
        arg0->f28++;
        sp = PS1_P(St1aSpark, D_801393A0[arg0->f3 * 2]);
        for (i = 0; i < D_801393A4[arg0->f3 * 2]; i++, sp++) { /* f3 is reread for each test: caching it in a local changes 26 lines and shrinks the function from 604 to 600 bytes */
            q.x = (u32)(sp->p[0] + sp->d[0] * arg0->f28) >> 4; /* f28 is reread for each product: caching it changes 19 lines and shrinks the function from 604 to 592 bytes */
            q.y = (u32)(sp->p[1] + sp->d[1] * arg0->f28) >> 4;
            q.z = (u32)(sp->p[2] + sp->d[2] * arg0->f28) >> 4;
            q.w = (u32)(sp->p[3] + sp->d[3] * arg0->f28) >> 4;
            col = sp->col;
            r = D_80138F48[col * 4];
            g = D_80138F49[col * 4];
            r2 = r + D_80138F4A[col * 4];
            g2 = g + D_80138F4B[col * 4];
            pk = func_8002D464();
            gs = (u32)g << 8;
            rm = r & 0xFF; /* the masks stay: the asm has an andi for each (removing this one changes 13 lines and shrinks the function from 604 to 600 bytes) */
            r2m = r2 & 0xFF; /* removing this mask changes 5 lines (604 to 600 bytes) */
            g2s = (u32)(g2 & 0xFF) << 8;
            pk[1] = 0x2C808080 - sp->shade * 0x80808;
            pk[2] = q.x | ((u32)q.y << 16);
            pk[4] = q.z; /* stored before pk[3] and pk[6] last: the order the schedule needs (the m2c order differs in 29 lines) */
            pk[3] = gs | rm | 0x3E400000;
            pk[5] = gs | r2m | 0x70000;
            pk[7] = g2s | rm;
            pk[8] = 0;
            pk[9] = g2s | r2m;
            pk[6] = q.w;
        }
        break;
    }
}

/* Switch on f08. 0: sets bit 1 of kind, adds 1 to f08 and continues into 1. 1: subtracts 2 from f1C when f18 of the record whose address is
 * in f2C is nonzero; decrements f0D, and when its low byte is 0 sets f0D = 0 and adds 1 to f08; sets the word f18 to f0D (signed byte) *
 * 0x10101 + 0x2E000000, adds f0F to f24 and f28 to f1E. 2: calls func_80031988(fx). */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with a comment that justifies the code by the compiler's output (D10) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_8012ABE0(StgFx *fx) {
    switch (fx->f08) {
    case 0:
        fx->kind |= 2;
        fx->f08++;
        /* fallthrough */
    case 1:
        if (PS1_P(StgFx, fx->f2C)->f18 != 0) {
            fx->f1C -= 2;
        }
        fx->f0D--;
        if (*(s8 *)&fx->f0D == 0 || fx->f08 == 2) {
            fx->f0D = 0;
            fx->f08++;
        }
        /* d * 0x10101 written as shifts and adds: the plain multiply schedules differently (kept for the match) */
        fx->f18 = (s32)(*(s8 *)&fx->f0D + ((u32)(s32)*(s8 *)&fx->f0D << 8) + ((u32)(s32)*(s8 *)&fx->f0D << 16) + 0x2E000000);
        fx->f24 += fx->f0F;
        fx->f1E += fx->f28;
        return;
    case 2:
        func_80031988((u8 *)fx);
        return;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80127AE4", func_8012ABE0);
#endif

/* The per-frame step of a particle emitter (st1a): its tick counter (+0x0B) counts to 8, then it makes one particle (class 1, kind 0x21) at the
 * emitter's position with a random 0..15 offset on x and z, a heading mirrored about 0x40 (0x40 - emitter heading + random 0..14), a random
 * size (0x20..0x80, steps of 0x20) and its own owner pointer (+0x2C), runs the particle step `func_8012ABE0` once for each of the emitter's
 * pending steps (+0x26), clears them and restarts the counter at a random 0..3. */
#ifdef NON_MATCHING
/* FUNCTIONAL: a plain-C form with the compiler's store order does not match (the f14 store right after the heading store: 6 differing lines); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_8012AD08(StgFx *emitter) {
    StgFx *fx; /* the new particle */
    s32 i;
    s32 zjitter;
    s32 jitter;
    s32 base;

    emitter->f0B++; /* the emitter's tick counter */
    if (emitter->f0B == 8) {
        fx = (StgFx *)func_80031618();
        if (fx != NULL) {
            fx->kind = 1;
            fx->f2 = 0x21;
            fx->f3 = 1;
            fx->f06 = emitter->f06;
            fx->f0C = 0;
            jitter = rand() & 7;
            /* base and jitter are separate locals: folding the -0x40 into the sum (jitter * 2 + 0x40 - f0D) schedules differently (kept for the match) */
            base = emitter->f0D - 0x40;
            fx->f0D = jitter * 2 - base;
            fx->f1C = emitter->f1C + (rand() & 0xF);
            fx->f1E = emitter->f1E;
            zjitter = rand() & 0xF;
            /* the rand result is held in a local and f14 is stored after f20: the original's order (kept for the match) */
            fx->f20 = emitter->f20 + zjitter;
            fx->f14 = 0x3D48004E;
            fx->f22 = ((rand() & 3) << 5) + 0x20;
            fx->f23 = 0;
            fx->f24 = (s8)emitter->f0E;
            fx->f0F = emitter->f0F;
            /* f28 is copied before f2C: with the other order the f2C store moves up beside the f0F copy (kept for the match) */
            fx->f28 = emitter->f28;
            fx->f2C = PS1_A(emitter);
            for (i = 0; i < (s32)emitter->f26; i++) {
                func_8012ABE0(fx);
            }
            emitter->f26 = 0;
            emitter->f0B = rand() & 3;
        }
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80127AE4", func_8012AD08);
#endif

/* One texture rectangle of the table D_801393C0 (index: the effect record's byte 0x0C): top-left u, v and the width and height. */
typedef struct {
    u8 u, v, w, h;
} StgUvRect;
PS1_LAYOUT(StgUvRect, 4);
extern StgUvRect D_801393C0[];

/* Switch on f08. Case 0: p = the primitive that the scratchpad word at SCRATCHPAD(0x70) points to;
 * f1C += f28; f2C += f30; f1E += f2C >> 4 (f2C is unsigned); f26 += 0x80; when f1E >= 0x111 or f1C
 * >= 0x161: f08 += 1 and return with no primitive. Otherwise p is built as a POLY_FT4 (len 9, code
 * 0x2C, rgb 0x80, clut 0x3E40, tpage 7): its four corners are (f1C, f1E) plus rcos and rsin of f26
 * + 0, 0x400, 0xC00 and 0x800 times the w and h of the D_801393C0 rectangle at (s8)f0C, >> 0xD,
 * and its uv come from the rectangle's u, v, w and h; p is linked into the ot of D_80098934[0]
 * with addPrim and the scratchpad word advances by 0x28. Case 1: func_80031988(rec). */
void func_8012AE60(StgFx *arg0) {
    POLY_FT4 *p;
    u32 *prim_ptr;
    u32 *ot;

    switch (arg0->f08) {
    case 0:
        prim_ptr = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
        p = PS1_P(POLY_FT4, *prim_ptr);
        arg0->f1C = arg0->f1C + arg0->f28;
        arg0->f2C = arg0->f2C + arg0->f30; /* f2C read back below: caching the sum in a local changes 6 lines */
        arg0->f1E = arg0->f1E + (arg0->f2C >> 4);
        arg0->f26 += 0x80;
        if ((arg0->f1E >= 0x111) || (arg0->f1C >= 0x161)) {
            arg0->f08 += 1;
            return;
        }
        setlen(p, 9);
        setcode(p, 0x2C);
        p->x0 = arg0->f1C + ((rcos(arg0->f26) * D_801393C0[(s8)arg0->f0C].w) >> 0xD);
        p->y0 = arg0->f1E + ((rsin(arg0->f26) * D_801393C0[(s8)arg0->f0C].h) >> 0xD);
        p->x1 = arg0->f1C + ((rcos(arg0->f26 + 0x400) * D_801393C0[(s8)arg0->f0C].w) >> 0xD);
        p->y1 = arg0->f1E + ((rsin(arg0->f26 + 0x400) * D_801393C0[(s8)arg0->f0C].h) >> 0xD);
        p->x2 = arg0->f1C + ((rcos(arg0->f26 + 0xC00) * D_801393C0[(s8)arg0->f0C].w) >> 0xD);
        p->y2 = arg0->f1E + ((rsin(arg0->f26 + 0xC00) * D_801393C0[(s8)arg0->f0C].h) >> 0xD);
        p->x3 = arg0->f1C + ((rcos(arg0->f26 + 0x800) * D_801393C0[(s8)arg0->f0C].w) >> 0xD);
        p->y3 = arg0->f1E + ((rsin(arg0->f26 + 0x800) * D_801393C0[(s8)arg0->f0C].h) >> 0xD);
        p->u0 = D_801393C0[(s8)arg0->f0C].u;
        p->v0 = D_801393C0[(s8)arg0->f0C].v;
        p->u1 = p->u0 + D_801393C0[(s8)arg0->f0C].w; /* u0 read back from the primitive (setUVWH order): caching it changes 43 lines, 1060 -> 1052 B */
        p->v1 = p->v0; /* v0 read back too: caching it changes 33 lines, 1060 -> 1056 B */
        p->u2 = p->u0;
        p->v2 = p->v0 + D_801393C0[(s8)arg0->f0C].h;
        p->u3 = p->u0 + D_801393C0[(s8)arg0->f0C].w;
        p->v3 = p->v0 + D_801393C0[(s8)arg0->f0C].h;
        p->clut = 0x3E40;
        p->tpage = 7;
        p->r0 = 0x80;
        p->g0 = 0x80;
        p->b0 = 0x80;
        ot = &PS1_P(StgDB, D_80098934[0])->ot;
        addPrim(ot, p);
        *prim_ptr += 0x28;
        return;
    case 1:
        func_80031988((u8 *)arg0);
        return;
    }
}

/* Switch on f03. Case 0: when f08 != 2: func_8012AD08(fx); otherwise func_80031988(rec). Case 1:
 * func_8012ABE0(fx). Case 2: func_8012AE60(fx). Other values do nothing. */
void func_8012B284(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    u8 temp_v1;

    temp_v1 = arg0->f03;
    switch (temp_v1) {                              /* irregular */
    case 0:
        if (arg0->f08 != 2) {
            func_8012AD08((StgFx *)h);
            return;
        }
        func_80031988((u8 *)arg0);
        return;
    case 1:
        func_8012ABE0((StgFx *)h);
        return;
    case 2:
        func_8012AE60((StgFx *)h);
        return;
    }
}

/* fx = func_80031618(); when it is not NULL: kind = 1, f2 = 0x21, f3 = 0, f18 = arg6, f0C = 0, f0D
 * = 0, f0E = arg1, f0F = arg2, f1C, f1E and f20 = arg0[0], arg0[1] and arg0[2], f26 = arg3; mask
 * 0x20 of f06 is set when arg5 != 0 and cleared otherwise; f28 = arg4; then func_8012AD08(fx) is
 * called arg3 times (s16 count). Returns fx (NULL when the allocation failed). */
StgFx *func_8012B320(u16 *arg0, s8 arg1, s8 arg2, s16 arg3, s32 arg4, u8 arg5, u8 arg6) {
    StgFx *fx;
    s32 i;

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 1;
        fx->f2 = 0x21;
        fx->f3 = 0;
        fx->f18 = arg6;
        fx->f0C = 0;
        fx->f0D = 0;
        fx->f0E = arg1;
        fx->f0F = arg2;
        fx->f1C = arg0[0];
        fx->f1E = arg0[1];
        fx->f20 = arg0[2];
        fx->f26 = arg3;
        if (arg5 != 0) {
            fx->f06 = fx->f06 | 0x20;
        } else {
            fx->f06 = fx->f06 & 0xDF;
        }
        fx->f28 = arg4;
        for (i = 0; i < arg3; i++) {
            func_8012AD08(fx);
        }
    }
    return fx;
}

/* fx = func_80031618(); when it is not NULL: kind = 1, f2 = 0x21, f3 = 2, f0C = arg2, f1C = arg0,
 * f1E = arg1, f26 = 0, f28 = arg3, f2C = (s16)arg4, f30 = (s16)arg5. Returns fx (NULL when the
 * allocation failed). */
StgFx *func_8012B440(s16 arg0, s16 arg1, s8 arg2, s16 arg3, s32 arg4, s32 arg5) {
    StgFx *fx;

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 1;
        fx->f2 = 0x21;
        fx->f3 = 2;
        fx->f0C = arg2;
        fx->f1C = arg0;
        fx->f1E = arg1;
        fx->f26 = 0;
        fx->f28 = arg3;
        fx->f2C = (s16)arg4;
        fx->f30 = (s16)arg5;
    }
    return fx;
}

/* Runs the state handler of a stage record: calls the function that the table D_801396BC holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_8012B4FC(ObjHdr *hdr) {
    PS1_FN(StgFn, D_801396BC[((StgRec *)hdr)->f08])(((StgRec *)hdr));
}

/* The words at +0x1C and +0x20 = D_801395AC[f03]; f0C = the byte at offset 2 of that entry; f0D =
 * 0; the word at +0x18 = the address D_800AD168 + (byte 0 + (byte 1 << 8)) * 2, with the bytes
 * taken from the entry at +0x1C. When func_8012B830(rec) returns nonzero: func_800319F4(rec).
 * Finally f08 = 1 (always). */
void Stg_anim_start(StgRec *arg0) {
    u32 temp_v0;
    s32 temp_v1;
    s32 temp_a0;
    s32 temp_v0_b;
    u32 script;

    temp_v0 = D_801395AC[arg0->f03];
    arg0->f20 = temp_v0;
    arg0->f1C = temp_v0;
    temp_v1 = PS1_P(u8, arg0->f20)[2];
    arg0->f0D = 0;
    arg0->f0C = temp_v1;
    script = arg0->f1C;
    temp_a0 = PS1_P(u8, script)[1];
    temp_v0_b = PS1_P(u8, script)[0];
    *(u32 *)&arg0->pos.z = PS1_A(D_800AD168) + (((u32)temp_v0_b + ((u32)temp_a0 << 8)) * 2); /* PS1-layout */
    if (func_8012B830((StgAnim *)arg0) != 0) {
        func_800319F4((u8 *)arg0);
    }
    arg0->f08 = 1;
}

/* f0D++; when f0C < (s8)f0D: when func_8012B830(rec) returns nonzero: func_800319F4(rec). Always
 * after that: Stg_anim_palette_step(rec). */
void func_8012B5D4(StgRec *arg0) {
    arg0->f0D++;
    if (arg0->f0C < (s8)arg0->f0D) {
        if (func_8012B830((StgAnim *)arg0)) {
            func_800319F4((u8 *)arg0);
        }
    }
    Stg_anim_palette_step(arg0);
}

/* kind = f03; start = D_80139618[kind * 3] and count = D_8013961A[kind * 3] (halfwords). When
 * D_8013961C[kind * 3] != 0 and count != 0: for each i below count, a and b are halfword i of the
 * tables at the addresses in the words at +0x14 and +0x18; each 5-bit colour channel (masks 0x1F,
 * 0x3E0 and 0x7C00) is blended as a + (b - a) * f0D / f0C, and the halfword at D_800AD168 + (start
 * + i) * 2 is set to the channels repacked, ORed with ~0x7FFF. When D_8013961C[kind * 3] == 0:
 * only when f0D == 0, func_800176DC(the table at the address in the word at +0x14, D_800AD168 +
 * start * 2, count / 16). */
void Stg_anim_palette_step(StgRec *arg0) {
    /* unused frame slot shared with the sibling functions st00:Stg_anim_palette_step, st08:Stg_anim_palette_step, st0b:Stg_anim_palette_step (in other stage overlays): the same 48 B frame, registers saved at sp+40, unused local area sp+16..39, sp+44..47 */
    s32 sp10[6]; /* unused: the original frame is 0x18 larger (kept for the match) */
    s32 i;
    s32 idx;
    s32 start;
    s32 count;
    s32 t;
    s32 d;
    s32 a; /* s32 rather than u16: the (a & 0x3E0) >> 5 is an sra in the original, a u16 makes it an srl (kept for the match) */
    s32 b;
    s32 ra;
    s32 ga;
    s32 ba;
    s32 r;
    s32 g;
    s32 bl;
    s32 gs;
    s32 bs;
    s32 kind;

    kind = arg0->f03;
    start = D_80139618[kind * 3];
    count = D_8013961A[kind * 3];
    if (D_8013961C[kind * 3] != 0) {
        if (count != 0) {
            i = 0; /* set inside the test: before it the move lands in the first branch's delay slot (kept for the match) */
            do {
                t = arg0->f0D;
                a = PS1_P(u16, *(u32 *)&arg0->pos.x)[i]; /* PS1-layout */
                b = PS1_P(u16, *(u32 *)&arg0->pos.z)[i]; /* PS1-layout */
                ra = a & 0x1F;
                d = arg0->f0C;
                ga = (a & 0x3E0) >> 5;
                ba = (a & 0x7C00) >> 10;
                r = ra + ((((b & 0x1F) - ra) * t) / d);
                g = ga + ((((b & 0x3E0) >> 5) - ga) * t) / d;
                bl = ba + ((((b & 0x7C00) >> 10) - ba) * t) / d;
                /* the shifted channels are held in locals: inline u32 shifts turn ~0x7FFF into an ori (kept for the match) */
                gs = (u32)g << 5;
                bs = (u32)bl << 10;
                idx = start + i;
                i++;
                *(u16 *)((idx * 2) + D_800AD168) = r | (gs | ~0x7FFF) | bs;
            } while (i < count);
        }
    } else {
        if (arg0->f0D == 0) {
            func_800176DC(PS1_P(u8, *(u32 *)&arg0->pos.x), D_800AD168 + start * 2, count / 16); /* PS1-layout */
        }
    }
}

/* prev_image = cur_image; ctl is the s8 control byte of the current entry. When ctl >= 0: entry +=
 * 4. When ctl == -1: returns -1 if entry_ticks == ticks_shown, else the entry stays. For other
 * negative ctl: entry = script + (ctl & 0x7F) * 4. Then (unless it returned): entry_ticks = the
 * entry's dur, ticks_shown = 0, cur_image = D_800AD168 + (lo + (hi << 8)) * 2 of the entry, and it
 * returns 0. */
s32 func_8012B830(StgAnim *a) {
    StgAnimCmd *c;
    s8 ctl; /* s8: an s32 gives 9 differing lines (180 -> 172 B) */
    c = PS1_P(StgAnimCmd, a->entry);
    a->prev_image = a->cur_image;
    ctl = c->ctl;
    if (ctl < 0) {
        if (ctl == -1) {
            if (a->entry_ticks == a->ticks_shown) {
                return -1;
            }
        } else {
            a->entry = a->script + (ctl & 0x7F) * 4;
        }
    } else {
        a->entry = a->entry + 4;
    }
    c = PS1_P(StgAnimCmd, a->entry);
    a->entry_ticks = c->dur;
    a->ticks_shown = 0;
    a->cur_image = PS1_A(D_800AD168) + (c->lo + ((u32)c->hi << 8)) * 2;
    return 0;
}

/* Runs the state handler of a stage record: calls the function that the table D_801396C4 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_8012B8E4(ObjHdr *hdr) {
    PS1_FN(StgFn, D_801396C4[((StgRec *)hdr)->f08])(((StgRec *)hdr));
}

/* Calls D_801396CC[f3](fx). */
void func_8012B920(StgRec *h) {
    PS1_FN(StgFxFn, D_801396CC[((StgFx *)h)->f3])(((StgFx *)h));
}

/* Hands the record `rec` back to the 0x24-byte actor pool at D_800A2D08: one call of func_800319F4, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_8012B95C(StgRec *rec) {
    func_800319F4((u8 *)rec);
}
