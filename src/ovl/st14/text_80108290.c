#include "common.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "scene.h"
#include "memmap.h"
#include "stgturn.h"
#include "stgmove.h"
#include "playerpos.h"
#include "plwork.h"
#include "gte.h"
#include "actorhelpers.h"
#include "psyq/libc.h"
#include "objhdr.h"
#include "mojislot.h"
#include "psyq/libgpu.h"
#include "bearing.h"
#include "ovl/st0e_decls.h"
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
void func_801010A0(StgHdlRec *h);
void func_801010A8(StgHdlRec *h);
extern u32 D_80115414[];
void func_80101198(ObjHdr *arg0);
extern u32 D_801154B0[];
void func_80101C28(ObjHdr *arg0);
extern u32 D_801154E0[];
void func_80101EB4(ObjHdr *arg0);
extern u32 D_80115500[];
void func_80101EF0(StgFx *arg0);
void func_801023C4(StgRec *arg0);
extern u32 D_80115524[];
void func_80102DB4(StgFx *arg0);
extern u32 D_80115530[];
void func_80102E88(StgRec *arg0);
void func_80102EC4(StgRec *arg0);
void func_801032A4(StgFx *arg0);
void func_801032E0(StgFx *arg0);
extern u32 D_80115544[];
void func_8010343C(StgFx *h);
void func_801035DC(StgRec *arg0);
void func_801035E4(StgFx *h);
void func_80103604(StgFx *arg0);
void func_801037E8(u8 *arg0);
void func_80103808(StgRec *arg0);
void func_80103D84(u8 *arg0);
void func_801047EC(StgRec *arg0);
extern u32 D_801159E0[];
void func_80104EDC(ObjHdr *arg0);
void func_801052F0(StgRec *arg0);
extern u32 D_80115A58[];
void func_801053B4(ObjHdr *arg0);
void func_8010583C(StgRec *arg0);
extern u32 D_80115A74[];
void func_8010585C(ObjHdr *arg0);
void func_80105D08(StgRec *arg0);
void func_80106418(u8 *arg0);
void func_80063BC8(s32, s32, s32, s32);
void func_80042314(u8 *);
void func_801080F4(StgRec *);
s32 func_80108B24(StgRec *);
s32 func_80108B70(StgRec *arg0);

/* The state handler of an interactive stage object (PS1-layout: the group flags are the halfword at +0x308), state byte +8: the same machine as st00:func_80106B10. */
void func_80108290(StgRec *obj, s32 *unused) /* the handler table passes a second argument */ {
    PL_WORK *pl; /* assigned after st, see below */
    u16 *grp = (u16 *)((u8 *)obj + 0x308); /* PS1-layout: the group flags */

    s32 st = obj->f08; /* read before pl is set: with the initialiser or switch (obj->f08) the player address is loaded first (frame order) */

    pl = (PL_WORK *)D_800B51B0;
    switch (st) {
    case 0:
        func_801080F4(obj);
        obj->f08 = obj->f08 + 1;
        /* fallthrough */
    case 1:
        if (func_80108B24(obj) & 0xFF) {
            func_800322A8((u8 *)obj, 0, 0);
        } else {
            func_800322A8((u8 *)obj, 2, 0x10);
            *grp = *grp | 2;
        }
        obj->f08 = obj->f08 + 1;
        /* fallthrough */
    case 2:
        if (pl->f184 != PS1_A(obj)) {
            break;
        }
        if (func_80108B70(obj) & 0xFF) {
            obj->f08 = obj->f08 + 1;
        } else {
            pl->f184 = 0;
        }
        break;
    case 3:
        if (func_80042238((u8 *)pl) != 0) {
            u8 next; /* the incremented state is read first and stored last, as the original orders the three byte updates; a byte local too: an s32 changes 11 listing lines (which flag loads/stores surround the increment, which register carries the delayed state store) */

            pl->kind = 3;
            pl->f09 = 0;
            pl->f448 = 0x30;
            *(u32 *)((u8 *)pl + 0xC) = 0; /* PS1-layout: the word +0xC */
            func_8002EE90(0x3FE, 1);
            next = obj->f08 + 1;
            obj->f00 = obj->f00 | 1;
            obj->f06 = obj->f06 | 1;
            obj->f08 = next;
        }
        break;
    case 4:
        obj->f08 = obj->f08 + 1;
        break;
    case 5:
        if (!(*grp & 2)) {
            func_800322A8((u8 *)obj, 1, 0);
            func_8001A050(0x103, &obj->pos);
        } else {
            obj->f08 = obj->f08 + 1;
        }
        obj->f08 = obj->f08 + 1;
        break;
    case 7:
        if (func_80108B24(obj) & 0xFF) {
            s8 v = obj->f0D; /* matching form: a signed byte copy; an s32 local changes 36 listing lines and shrinks the function from 1080 to 1072 bytes */

            if (v == 0) {
                func_80063BC8(PS1_A(&obj->pos), 2, 0, (s8)obj->f0E);
            } else if (v == 1) {
                func_80063BC8(PS1_A(&obj->pos), 2, 0, 0);
            } else if (v & 0x80) {
                s32 n = ((u32)(v & 0x7F) << 8) | obj->f0E;

                s32 scaled = n * 10; /* a separate statement: (n * 10) / 10 in one expression folds to n */

                func_8005C150(2, 1, scaled / 10, 0);
                func_8001DA8C((s8)obj->f0C + 0x400);
            } else if ((s8)obj->f0E == -1) {
                func_8005C150(2, 2, 0, 0);
            } else {
                s32 c = (s8)obj->f0C;

                if (c == 0x40 || c == 0x42) {
                    func_80063BC8(PS1_A(&obj->pos), 2, 0, 0xC);
                } else {
                    func_8005C150(2, 0, obj->f0E, 0);
                }
                func_8001DA8C((s8)obj->f0C + 0x400);
                pl->f448 = 0x35;
            }
        } else {
            func_8005C150(2, 2, 0, 0);
        }
        obj->f08 = obj->f08 + 1;
        break;
    case 8:
        if (D_80098A58 & 0x08000000) {
            break;
        }
        if (!(*grp & 2)) {
            func_800322A8((u8 *)obj, 2, 0);
            func_8001A050(0x104, &obj->pos);
        } else {
            obj->f08 = obj->f08 + 1;
        }
        obj->f08 = obj->f08 + 1;
        break;
    case 6:
    case 9:
        if (obj->fA7 < 0) {
            obj->f08 = obj->f08 + 1;
        }
        func_80032488(obj);
        break;
    case 10:
        func_8002EE90(0x3FE, 2);
        func_80042314((u8 *)pl);
        pl->f184 = 0;
        pl->f00 = pl->f00 | 2;
        *grp = *grp & 0xFFFD;
        obj->f08 = 1;
        break;
    }
    func_80051B68((u8 *)obj, 1, 0, 0);
    func_800341BC((u8 *)&obj->pos, 0x28, 0, 0x8000, obj->f01, (u8 *)grp + 0x18 /* PS1-layout */, 0x04000000, 0, 0x80);
    *(u32 *)((u8 *)grp + 0x18) = 0; /* PS1-layout: the word +0x320 */
}

extern u32 D_80115AFC[];

/* State handler of a stage object (StgFn2; the second argument is not used): copies fAC to fAD, sets f15E to 0x4210; unless
 * f08 is 0 it sets bit 1 of the group word f308 from func_8003648C on +0x328; runs D_80115AFC[f08]; state 0 calls
 * func_80051B68 (1, -1, 0x01000000), the others fire func_800341BC from the group at +0x308 (radius from +0x16, colour word
 * +0x04); steps the animation when fAC is unchanged; the group word +0x18 is cleared every frame. */
void func_801086C8(StgRec *obj, s32 *arg1) { /* a StgFn2 handler: the second argument is not used */
    u8 *grp;

    obj->fAD = obj->fAC;
    grp = (u8 *)obj + 0x308; /* PS1-layout: the group at 0x308 */
    obj->f15E = 0x4210;
    if (obj->f08 != 0) {
        if (func_8003648C((u8 *)obj + 0x328, (u8 *)obj) != 0) { /* PS1-layout */
            obj->f308 = obj->f308 | 1;
        } else {
            obj->f308 = obj->f308 & 0xFFFE;
        }
    }
    PS1_FN(StgFn, D_80115AFC[obj->f08])(obj);
    if (obj->f08 == 0) {
        func_80051B68((u8 *)obj, 1, -1, 0x01000000);
    } else {
        func_800341BC(grp + 8 /* PS1-layout */, *(s16 *)(grp + 0x16) /* PS1-layout */, 0, 0x8000, obj->f01, grp + 0x18 /* PS1-layout */, *(s32 *)(grp + 4) /* PS1-layout */, 0, 0);
    }
    if (obj->fAD == (u8)obj->fAC) { /* fAC is signed; the original compares it as unsigned (lbu) */
        func_80032488(obj);
    }
    *(u32 *)(grp + 0x18) = 0; /* PS1-layout: the word +0x320 */
}

extern u32 D_8008CE74;
void func_800322A8(u8 *arg0, s32 arg1, s32 arg2);

/* Switch on f09. 0: calls func_801080F4, func_800322A8(r, 0, 0), f09 += 1. 1: when Player_work f184 equals this record, f09 += 1 if
 * func_80108B70(r) & 0xFF is non-zero, else f184 = 0. 2: f09 += 1. 3: calls func_8005382C(4, D_8008CE74, -1), func_800322A8(r, 1, 0), plays
 * sound 0x103 at the position, f09 += 1 and falls into 4: f184 = 0, state = 1, f09 += 1. 5: state -= 1; when it reaches 0 sets f08 = 1, f09 = 0,
 * state = 0x2D and the word at +0x30C to 0x048C0002. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_801087E0(StgRec *r) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    u8 *sub = (u8 *)r + 0x308; /* PS1-layout */

    switch (r->f09) {
    case 0:
        func_801080F4(r);
        func_800322A8((u8 *)r, 0, 0);
        r->f09 = r->f09 + 1;
        break;
    case 1:
        if (pl->f184 == PS1_A(r)) {
            if (func_80108B70(r) & 0xFF) { /* the byte-result test is kept: without the mask 11 lines and the size change */
                r->f09 = r->f09 + 1;
            } else {
                pl->f184 = 0;
            }
        }
        break;
    case 2:
        r->f09 = r->f09 + 1;
        break;
    case 3:
        func_8005382C(4, D_8008CE74, -1);
        func_800322A8((u8 *)r, 1, 0);
        func_8001A050(0x103, &r->pos);
        r->f09 = r->f09 + 1;
        /* fallthrough */
    case 4:
        pl->f184 = 0;
        r->state = 1;
        r->f09 = r->f09 + 1;
        break;
    case 5:
        r->state = r->state - 1;
        if (!(r->state & 0xFF)) {
            r->f08 = 1;
            r->f09 = 0;
            r->state = 0x2D;
            *(u32 *)(sub + 4) = 0x048C0002; /* PS1-layout */
        }
        break;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_80108290", func_801087E0);
#endif

void func_80108C08(StgRec *);

void func_80108940(StgRec *arg0) {
    u8 step = arg0->f09;
    u8 left;

    switch (step) {
    case 0:
        arg0->f09 = step + 1;
    case 1:
        left = *((u8 *)arg0 + 0xA) - 1; /* PS1-layout: the countdown byte past f09 */
        *((u8 *)arg0 + 0xA) = left; /* PS1-layout */
        if (left == 0) {
            arg0->f08 = 3;
            arg0->f09 = 0;
        }
        break;
    }
    func_80108C08(arg0);
}

s32 func_80108D50(StgRec *arg0);

void func_801089B0(StgRec *r) {
    u8 temp_v0;
    u16 *flags = (u16 *)((u8 *)r + 0x308); /* PS1-layout */

    switch (r->f09) {
    case 0:
        if (*flags & 1) {
            r->f09 = (u8) (r->f09 + 1);
        }
        break;
    case 1:
    case 3:
    case 5:
        if (func_80108D50(r) & 0xFF) {
            r->state = 4;
            r->f09 = (u8) (r->f09 + 1);
        }
        break;
    case 2:
    case 4:
    case 6:
        temp_v0 = r->state - 1;
        r->state = temp_v0;
        if (!(temp_v0 & 0xFF)) {
            r->f09 = (u8) (r->f09 + 1);
        }
        break;
    case 7:
        r->f08 = 1;
        r->f09 = 0;
        r->state = 0x1E;
        break;
    default:
        break;
    }
    func_80108C08(r);
}

void func_80108A8C(StgRec *arg0) {
    StgFx *fx = (StgFx *)func_80031618();

    if (fx != 0) {
        fx->kind = 5;
        fx->f2 = 0x80;
        fx->f3 = 0;
        fx->f38 = *(StgPos *)((u8 *)arg0 + 0x310); /* PS1-layout */
        func_80047148(arg0, &arg0->pos);
        func_80031824((u8 *)arg0);
    }
}

void func_80108B04(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    func_80031824(arg0);
}

s32 func_80108B24(StgRec *obj) {
    if (Sce_flag_test(obj->f0C + 0x400) == 0 && (s8)obj->f0E != -1) {
        return 1;
    }
    if (obj->f0C) { /* matching: the redundant test with identical zero-return arms stays (a single return 0 changes seven listing lines, including nor/sltu generation and register use) */
        return 0;
    } else {
        return 0;
    }
}

s32 func_80030418(u8 *, u8 *, s16 *, s32 *);
s32 func_80108B70(StgRec *arg0) {
    s32 sp10[4];
    s16 sp20[3];

    *(StgPos *)((u8 *)arg0 + 0xC4) = *(StgPos *)((u8 *)arg0 + 0x180); /* PS1-layout */
    ((PL_WORK *)D_800B51B0)->fC4 = ((PL_WORK *)D_800B51B0)->pos;
    sp20[0] = 2;
    sp20[1] = 9;
    sp20[2] = 4;
    if (func_80030418((u8 *)arg0, D_800B51B0, sp20, sp10) & 0x10) {
        return 0;
    }
    return 1;
}

void func_80108C08(StgRec *arg0) {
    u32 temp_a2;
    u32 temp_v1;

    temp_v1 = *(u32 *)&arg0->f320; /* vx and vy as one word */
    temp_a2 = temp_v1 & (0x1000000 - 1); /* low 24 bits: the damage amount */
    if ((temp_a2 != 0) && (temp_v1 & 0x38000000)) {
        arg0->fB2 = arg0->f6E;
        arg0->f6E -= temp_a2;
        arg0->f30A = 0xA;
        if (arg0->f6E <= 0) {
            arg0->f08 = 4;
            arg0->f09 = 0;
        }
        arg0->f15E = 0x7FFF;
    }
}

void *func_80108C70(void *arg0, s32 arg1, s16 arg2, s16 arg3, s32 arg4) {
    StgPos in;
    StgPos out;
    s32 mtx[8];
    s16 var_s2;
    s16 var_s1;
    s32 var_a0;

    var_a0 = arg1;
    var_s2 = arg2;
    var_s1 = arg4;
    if (arg2 < 0) {
        var_s2 = -arg2;
        var_s1 = -arg4;
        var_a0 += 0x800;
    }
    mtx[0] = 0x1000;
    mtx[1] = 0;
    mtx[2] = 0x1000;
    mtx[3] = 0;
    mtx[4] = 0x1000;
    mtx[5] = 0;
    mtx[6] = 0;
    mtx[7] = 0;
    RotMatrixY(var_a0, (MATRIX *)mtx);
    in.x = var_s1;
    in.y = arg3;
    in.z = -var_s2;
    ApplyMatrixSV((MATRIX *)mtx, (SVECTOR *)&in, (SVECTOR *)&out);
    *(StgPos *)arg0 = out;
    return arg0;
}

s32 func_80108D50(StgRec *arg0) {
    u8 *temp_v0;
    StgMove *r;
    StgMove *m;
    u16 f56;

    temp_v0 = func_80031518();
    if (temp_v0 != NULL) {
        m = (StgMove *)temp_v0;
        r = (StgMove *)arg0;
        temp_v0[0] = 3;
        temp_v0[2] = 6;
        temp_v0[3] = 0;
        func_8002FEA4((u8 *)arg0, 0x6E, 0, 0);
        r->pos.y -= 0x3C;
        m->pos = r->pos;
        m->fix.x = (s32)((u32)m->pos.x << 0x10);
        m->fix.y = (s32)((u32)m->pos.y << 0x10);
        m->fix.z = (s32)((u32)m->pos.z << 0x10);
        f56 = (u16)arg0->f56;
        *(u32 *)(temp_v0 + 0x9C) = 0x20; /* PS1-layout */
        *(u32 *)(temp_v0 + 0xA0) = 0x10; /* PS1-layout */
        *(u16 *)(temp_v0 + 0x64) = f56; /* PS1-layout */
        r->pos = r->pos2;
        r->fix = r->fix2;
        func_8001A050(0xB2, &r->pos);
    }
    return temp_v0 != NULL;
}

extern u32 D_80115B34[];
typedef void StgU8Fn(u8 *); /* D_80115B34 holds func_80109AEC, which takes the record as u8 * */

void func_80108E68(ObjHdr *hdr) {
    u8 *h = (u8 *)hdr; /* PS1-layout */
    StgRec *arg0 = (StgRec *)h; /* PS1-layout */
    StgMove *m = (StgMove *)h; /* PS1-layout */
    u8 *tail;
    u8 *cnt;

    m->pos2 = m->pos;
    m->fix2 = m->fix;
    m->rot2 = m->rot;
    arg0->f15E = 0x4210;
    arg0->f1DA = rand();
    tail = h + 0x348; /* PS1-layout */
    cnt = h + 0x64; /* PS1-layout */
    if (arg0->f03 == 2 && arg0->f08 != 0) {
        arg0->f00 |= 2;
    }
    PS1_FN(StgU8Fn, D_80115B34[arg0->f08])((u8 *)arg0);
    if (arg0->f03 == 2) {
        if (arg0->f08 != 0) {
            if (*(s8 *)(cnt + 3) /* PS1-layout */ != 0) {
                if (*(s8 *)cnt /* PS1-layout */ == 0) {
                    func_8001A050(0x190, &arg0->pos);
                    *(s8 *)(cnt + 3) /* PS1-layout */ = 0;
                }
            }
            if (*(s8 *)(cnt + 3) /* PS1-layout */ == 0) {
                if (*(s8 *)cnt /* PS1-layout */ > 0) {
                    func_8001A050(0x191, &arg0->pos);
                    *(s8 *)(cnt + 3) /* PS1-layout */ = 1;
                }
            }
            if ((s16)arg0->f15E & 0x8000) {
                if (*(s8 *)(cnt + 2) /* PS1-layout */ == 0) {
                    arg0->f00 &= 0xFD;
                }
            }
        }
        if (arg0->f03 == 2 && getaddr(tail + 8) /* PS1-layout: the low 24 bits of the word at 0x350, read as a P_TAG address field (the 0xFFFFFF mask) */) {
            arg0->f15E = 0x7FFF;
        }
    }
    *(u32 *)(tail + 8) /* PS1-layout */ = 0;
}

extern u8 D_80115B28[];
void func_801091D8(u8 *);
void func_8003354C(u8 *);
/* Calls func_8003354C, clears f54 and f58, ORs 2 into f00, calls func_8002F9C4(rec, 0), sets f158 = 0x01000100, the word at +0x15C = 0x100,
 * f78 = D_80115B28, f15E = 0x4210 and f4E = 0x30, and clears several fields (+0x64, f70, +0x74, +0x386, +0x67, fCA, f1D8, f1DC), with
 * f1DD = 0x1E. The bytes 0xA and 0xB of the record D_80098844[f02] go to +0x73 and +0xC8, and byte 8 << 4 to f6E, fB0 and fB2; func_80036478
 * is called on +0x368 with 5 and -0x60. f08 = 1; when f03 is 0 it sets f44 = 0x50, fAC = 1 and clears f09, +0x0A and f0F, otherwise f08 = 3,
 * f44 = 0x1E0 and fAC = 0; both set f385 = 0x78 and clear +0x384. Then it calls func_800322A8(rec, fAC, 0), clears the word at +0x350 and
 * calls func_801091D8. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 0a336001a is the equivalence proof (no functest). */
void func_80109040(u8 *obj) {
    StgRec *actor = (StgRec *)obj; /* PS1-layout: the table is called with u8 * */
    u8 *rec;
    s32 h;
    u32 tblB;

    func_8003354C((u8 *)actor);
    actor->f54 = 0;
    actor->f58 = 0;
    actor->f00 |= 2;
    func_8002F9C4((u8 *)actor, 0);
    actor->f158 = 0x01000100;
    *(u32 *)((u8 *)actor + 0x15C) = 0x100; /* PS1-layout */
    actor->f78 = (s32)PS1_A(D_80115B28);
    *(u32 *)((u8 *)actor + 0x64) = 0; /* PS1-layout */
    *(u32 *)&actor->f70 = 0; /* PS1-layout */
    *(u32 *)((u8 *)actor + 0x74) = 0; /* PS1-layout */
    *((u8 *)actor + 0x386) = 0; /* PS1-layout */
    *((u8 *)actor + 0x73) = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xA]; /* PS1-layout */
    tblB = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xB]; /* codegen: loaded ahead of the stores that follow, as the object does */
    actor->f1DC = 0;
    actor->f1D8 = 0;
    actor->f1DD = 0x1E;
    *((u8 *)actor + 0x67) = 0; /* PS1-layout */
    actor->fCA = 0;
    *(s16 *)((u8 *)actor + 0xC8) = tblB; /* PS1-layout */
    func_80036478((u8 *)actor + 0x368, 5, -0x60); /* PS1-layout */
    h = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8] << 4;
    rec = (u8 *)actor + 0x348; /* PS1-layout */
    actor->f6E = h;
    actor->fB0 = h;
    actor->fB2 = h;
    actor->f08 = 1;
    if (actor->f03 == 0) {
        actor->f44 = 0x50;
        actor->f09 = 0;
        *((u8 *)actor + 0xA) = 0; /* PS1-layout */
        actor->f0F = 0;
        actor->fAC = 1;
        actor->f385 = 0x78;
        *((u8 *)actor + 0x384) = 0; /* PS1-layout */
    } else {
        actor->f08 = 3;
        actor->f44 = 0x1E0;
        actor->fAC = 0;
        actor->f385 = 0x78;
        *((u8 *)actor + 0x384) = 0; /* PS1-layout */
    }
    actor->f15E = 0x4210;
    actor->f4E = 0x30;
    func_800322A8((u8 *)actor, (u8)actor->fAC, 0); /* (u8) kept: fAC is s8, the plain form loads it with lb where the original has lbu (1 differing line) */
    *(s32 *)(rec + 8) = 0; /* PS1-layout */
    func_801091D8((u8 *)actor);
}
#else
INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_80108290", func_80109040);
#endif

extern u32 D_80115B44[];
void func_8010B650(StgRec *arg0);

void func_801091D8(u8 *arg0) {
    u32 dmg;
    u32 v;
    u32 fl;
    SVECTOR in;
    VECTOR out;
    u8 *sub = arg0 + 0x348; /* PS1-layout */
    u8 *c4 = arg0 + 0xC4; /* PS1-layout */
    u8 *p1D8 = arg0 + 0x1D8; /* PS1-layout */
    u8 *p64 = arg0 + 0x64; /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    ((StgRec *)arg0)->fCA &= 0xF7;
    if (func_8003648C(arg0 + 0x368 /* PS1-layout */, arg0) != 0) {
        ((StgRec *)arg0)->fCA |= 8;
    }
    if (((StgRec *)arg0)->f1DD != 0) {
        ((StgRec *)arg0)->f1DD--;
    }
    if (*(u16 *)&((StgRec *)arg0)->f1D8 != 0) { /* PS1-layout: f1D8 is read as unsigned (lhu) here and below */
        *(u16 *)&((StgRec *)arg0)->f1D8 -= 1;
    }
    dmg = *(u32 *)(arg0 + 0x350) /* PS1-layout */ & 0x00FFFFFF; /* the low 24 bits of the word are the damage taken (not an OT link) */
    if (dmg != 0) {
        if (((StgRec *)arg0)->f09 == 1) {
            ((StgRec *)arg0)->f1DC++;
        }
        ((StgRec *)arg0)->fB2 = ((StgRec *)arg0)->f6E; /* the old value first: with a local copy cc1 loads f6E once and the loads differ */
        ((StgRec *)arg0)->f6E -= dmg;
        *(u16 *)&((StgRec *)arg0)->f1D8 += dmg;
        if (((StgRec *)arg0)->f6E <= 0) {
            ((StgRec *)arg0)->f09 = 7;
            ((StgRec *)arg0)->fCA &= 0xFD;
        } else {
            ((StgRec *)arg0)->f15E = 0x7FFF;
            if ((!(((StgRec *)arg0)->fCA & 0x10) && *(u16 *)&((StgRec *)arg0)->f1D8 >= PS1_P(u8, PS1_P(u32, D_80098844)[((StgRec *)arg0)->f02])[9]) || (*(u32 *)(arg0 + 0x350) /* PS1-layout */ & 0x20000000)) {
                if (((StgRec *)arg0)->f09 != 5) {
                    func_8001A050(0xA2, &((StgRec *)arg0)->pos);
                    c4[6] = (c4[6] | 0x10) & 0xDF; /* PS1-layout */
                    *(s16 *)p1D8 = 0;
                    p1D8[4] = 0; /* PS1-layout */
                    p1D8[5] = 0x1E; /* PS1-layout: f1DD */
                    ((StgRec *)arg0)->f09 = 6;
                    v = func_80031F84(&((StgRec *)arg0)->pos, sub + 0x10, ((StgRec *)arg0)->f56, 0); /* PS1-layout */
                    ((StgRec *)arg0)->f44 = 0xC0;
                    ((StgRec *)arg0)->f46 = -0xC0;
                    c4[6] &= 0xFD; /* PS1-layout */
                    ((StgRec *)arg0)->f56 = (v + 0x800) & 0xFFF;
                    if (!(v & 0xFFFF0000)) {
                        ((StgRec *)arg0)->state = 0;
                        ((StgRec *)arg0)->fAC = 8;
                        func_800322A8(arg0, 8, 0);
                    } else {
                        ((StgRec *)arg0)->state = 1;
                        ((StgRec *)arg0)->fAC = 0xA;
                        func_800322A8(arg0, 0xA, 0);
                    }
                }
            } else {
                func_8001A050(0xA0, &((StgRec *)arg0)->pos);
                if (((StgRec *)arg0)->f1DD != 0) {
                    if (((StgRec *)arg0)->f1DC == 2 && ((StgRec *)arg0)->f09 != 5) {
                        ((StgRec *)arg0)->f09 = 5;
                        ((StgRec *)arg0)->state = 0;
                        ((StgRec *)arg0)->fAC = 6;
                        func_800322A8(arg0, 6, 0);
                        ((StgRec *)arg0)->fCA |= 0x40;
                    }
                } else {
                    ((StgRec *)arg0)->f1DD = 0x1E;
                    ((StgRec *)arg0)->f1DC = 0;
                    if (func_80031DCC((VECTOR *)(arg0 + 0x1C) /* PS1-layout */, ((StgRec *)arg0)->f56, 0x400, (VECTOR *)&pl->fix, pl->rot.y, 0x400) == 0 && ((StgRec *)arg0)->f09 != 8) {
                        ((StgRec *)arg0)->f09 = 6;
                        ((StgRec *)arg0)->state = 4;
                        func_80031BEC((SVECTOR *)&((StgRec *)arg0)->pos, (SVECTOR *)&pl->pos, ((StgRec *)arg0)->f56, ((StgRec *)arg0)->f382);
                        ((StgRec *)arg0)->fAC = 0xD;
                        func_800322A8(arg0, 0xD, 0);
                    }
                }
            }
        }
    } else {
        /* one != per state: a range test ((u32)(f09 - 2) >= 2U) drops the zero-extension of f09 the original has before the compare with 8 */
        if (((StgRec *)arg0)->f09 != 2 && ((StgRec *)arg0)->f09 != 3 && ((StgRec *)arg0)->f09 != 4 && ((StgRec *)arg0)->f09 != 5 && !(((StgRec *)arg0)->fCA & 0x10) && ((StgRec *)arg0)->f09 != 8) {
            if (*(s8 *)(arg0 + 0x386) /* PS1-layout */ != 0) {
                *(s8 *)(arg0 + 0x386) /* PS1-layout */ -= 1;
            }
            if (((StgRec *)arg0)->fCA & 8) {
                if (((StgRec *)arg0)->f09 != 1) {
                    if (func_80031DCC((VECTOR *)(arg0 + 0x1C) /* PS1-layout */, ((StgRec *)arg0)->f56, 0x400, (VECTOR *)&pl->fix, pl->rot.y, 0x400) != 0) {
                        if ((u32)((StgRec *)arg0)->f80 > 0x80000U) {
                            ((StgRec *)arg0)->f09 = 1;
                            ((StgRec *)arg0)->state = 0;
                        } else if ((u32)((StgRec *)arg0)->f80 <= 0x1E847U && *(s8 *)(arg0 + 0x386) /* PS1-layout */ == 0) {
                            if (((StgRec *)arg0)->f03 != 2) {
                                ((StgRec *)arg0)->f09 = 3;
                                ((StgRec *)arg0)->state = 0;
                            } else {
                                ((StgRec *)arg0)->f09 = 3;
                                ((StgRec *)arg0)->state = 5;
                                p64[2] = 0; /* PS1-layout */
                                p64[1] = 0; /* PS1-layout */
                                p64[0] = 0; /* PS1-layout */
                            }
                            *(s16 *)(sub + 0x3A) = 0x80; /* PS1-layout */
                        } else {
                            ((StgRec *)arg0)->f09 = 0;
                            ((StgRec *)arg0)->state = 6;
                            if (!(c4[6] & 0x80)) { /* PS1-layout */
                                c4[7] = 0; /* PS1-layout */
                                c4[6] |= 0x80; /* PS1-layout */
                            }
                            *(s16 *)(sub + 0x3A) = 0x10; /* PS1-layout */
                            if (((StgRec *)arg0)->f03 != 2 && !(c4[6] & 1)) { /* PS1-layout */
                                ((StgRec *)arg0)->f09 = 4;
                                ((StgRec *)arg0)->fAC = 5;
                                c4[6] = (c4[6] | 3) & 0x7F; /* PS1-layout */
                                func_800322A8(arg0, *(u8 *)&((StgRec *)arg0)->fAC, 0);
                            }
                        }
                    } else {
                        ((StgRec *)arg0)->f09 = 0;
                        ((StgRec *)arg0)->state = 6;
                        if (!(((StgRec *)arg0)->fCA & 0x80)) {
                            *(u8 *)(arg0 + 0xCB) /* PS1-layout */ = 0;
                            ((StgRec *)arg0)->fCA |= 0x80;
                        }
                        ((StgRec *)arg0)->f382 = 0x10;
                        if ((u32)((StgRec *)arg0)->f80 <= 0x1E847U && *(s8 *)(arg0 + 0x386) /* PS1-layout */ == 0) {
                            if (((StgRec *)arg0)->f03 != 2) {
                                ((StgRec *)arg0)->f09 = 3;
                                ((StgRec *)arg0)->state = 0;
                            } else {
                                ((StgRec *)arg0)->f09 = 3;
                                ((StgRec *)arg0)->state = 5;
                                p64[2] = 0; /* PS1-layout */
                                p64[1] = 0; /* PS1-layout */
                                p64[0] = 0; /* PS1-layout */
                            }
                            c4[6] &= 0x7F; /* PS1-layout */
                            *(s16 *)(sub + 0x3A) = 0x80; /* PS1-layout */
                        }
                    }
                }
                if (((StgRec *)arg0)->f09 == 0 && ((StgRec *)arg0)->state == 6 && *(u8 *)&((StgRec *)arg0)->fAC != 1) {
                    ((StgRec *)arg0)->fAC = 1;
                    func_800322A8(arg0, 1, 0);
                }
            } else if (((StgRec *)arg0)->f09 == 0) {
                if (((StgRec *)arg0)->state == 6) { /* nested: f09 == 0 && state == 6 together would be one word compare */
                    ((StgRec *)arg0)->f44 = 0x50;
                    ((StgRec *)arg0)->state = 0;
                    ((StgRec *)arg0)->f0F = 0;
                    *(u8 *)(arg0 + 0x385) /* PS1-layout */ = 0x78;
                    *(u8 *)(arg0 + 0x384) /* PS1-layout */ = 0;
                    ((StgRec *)arg0)->fCA &= 0x7E;
                }
            }
        }
    }
    PS1_FN(StgFn, D_80115B44[((StgRec *)arg0)->f09])((StgRec *)arg0);
    fl = *(u8 *)&((StgRec *)arg0)->fA6;
    if (fl & 4) {
        func_8001A050(0x159, &((StgRec *)arg0)->pos);
    } else if (fl & 8) {
        func_8001A050(0x15A, &((StgRec *)arg0)->pos);
    }
    if (((StgRec *)arg0)->f09 != 5 && ((StgRec *)arg0)->f09 != 6 && ((StgRec *)arg0)->f09 != 7) {
        func_8010B650((StgRec *)arg0);
    }
    /* nested, with the same copy and call in each arm: f03 == 2 && !(f00 & 2) together would be one word compare */
    if (((StgRec *)arg0)->f03 == 2) {
        if (((s16)((StgRec *)arg0)->f15E & 0x8000) && *(s8 *)(p64 + 2) == 0) { /* PS1-layout */
            ((StgRec *)arg0)->f00 &= 0xFD;
        }
        if (!(((StgRec *)arg0)->f00 & 2)) {
            *(SVECTOR *)sub = ((StgRec *)arg0)->f180[0];
            func_800341BC(sub, 0x50, 0, 0x8000, ((StgRec *)arg0)->f01, sub + 8 /* PS1-layout */, *(s8 *)(arg0 + 0x73) /* PS1-layout */ | 0x4080000, 0x800000, 0x80);
        } else {
            *(SVECTOR *)sub = ((StgRec *)arg0)->f180[0];
            func_800341BC(sub, 0x50, 0, 0x8000, ((StgRec *)arg0)->f01, sub + 8 /* PS1-layout */, *(s8 *)(arg0 + 0x73) /* PS1-layout */ | 0x4080000, 0x800000, 0);
        }
    } else {
        *(SVECTOR *)sub = ((StgRec *)arg0)->f180[0];
        func_800341BC(sub, 0x50, 0, 0x8000, ((StgRec *)arg0)->f01, sub + 8 /* PS1-layout */, *(s8 *)(arg0 + 0x73) /* PS1-layout */ | 0x4080000, 0x800000, 0);
    }
    if (c4[6] & 2) { /* PS1-layout */
        in.vx = 0;
        in.vy = 0x4D0;
        in.vz = -0x20;
        ApplyMatrix((MATRIX *)(arg0 + 0x228) /* PS1-layout */, &in, &out);
        ((StgPos *)sub)->x = *(u16 *)&((StgRec *)arg0)->f180[2].vx + out.vx;
        ((StgPos *)sub)->y = *(u16 *)&((StgRec *)arg0)->f180[2].vy + out.vy;
        ((StgPos *)sub)->z = *(u16 *)&((StgRec *)arg0)->f180[2].vz + out.vz;
        func_800341BC(sub, 0x28, 0, 0x8000, ((StgRec *)arg0)->f01, sub + 0x18 /* PS1-layout */, *(u16 *)(c4 + 4) /* PS1-layout */ | 0x5080000, 0, 0x80);
        ApplyMatrix((MATRIX *)(arg0 + 0x268) /* PS1-layout */, &in, &out);
        ((StgPos *)sub)->x = *(u16 *)&((StgRec *)arg0)->f180[4].vx + out.vx;
        ((StgPos *)sub)->y = *(u16 *)&((StgRec *)arg0)->f180[4].vy + out.vy;
        ((StgPos *)sub)->z = *(u16 *)&((StgRec *)arg0)->f180[4].vz + out.vz;
        func_800341BC(sub, 0x28, 0, 0x8000, ((StgRec *)arg0)->f01, sub + 0x18 /* PS1-layout */, *(u16 *)(c4 + 4) /* PS1-layout */ | 0x5080000, 0, 0x80);
    }
    if (((StgRec *)arg0)->f03 != 2 && (((StgRec *)arg0)->f00 & 2)) {
        func_8002C8CC(arg0, 0xA0, 0x200, 0);
    }
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of func_80031824, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_80109AEC(u8 *rec) {
    func_80031824(rec);
}

extern s8 Game_stage[];
void func_80032488(void *rec);
void func_8002C8CC(u8 *arg0, s32 arg1, s32 arg2, s32 arg3);
void func_80109B0C(u8 *h) {
    StgRec *arg0 = (StgRec *)h; /* PS1-layout: D_80115B34 is called with u8 *, as func_80109AEC takes it */
    u8 *temp_s1;

    temp_s1 = (u8 *)arg0 + 0x64; /* PS1-layout */
    if (((u32)arg0->f80 <= 0x80000U) || (*(u16 *)Game_stage == 0x21D)) {
        arg0->f08 = 1;
        arg0->f09 = 5;
        arg0->state = 0;
        arg0->fAC = 6;
        func_800322A8((u8 *)arg0, 6, 0);
        arg0->fCA |= 0x40;
    } else {
        func_80032488(arg0);
    }
    if (arg0->f03 == 2) {
        *(s16 *)&arg0->f15E = -0x8000;
        temp_s1[2] = 0;
        temp_s1[1] = 0;
        temp_s1[0] = 0;
    }
}

extern u32 D_80115B68[];

/* Colour-fade step of a stage object: runs the state handler D_80115B68[state]; while f03 is 2 it packs the three 5-bit colour
 * channels kept in the bytes at +0x64..+0x66 into the colour halfword f15E (red | green << 5 | blue << 10), lowers the first
 * two channels by 4 each frame and, once the first drops below zero, zeroes both and sets bit 0x8000 of f15E; with that bit
 * set the third channel counts down by one to zero. The object's kind is not shown by the code. */
void func_80109BC8(StgRec *obj) {
    u8 *chan = (u8 *)obj + 0x64; /* PS1-layout: the three colour bytes at 0x64..0x66 */
    s32 red, green, blue;

    PS1_FN(StgFn, D_80115B68[obj->state])(obj);
    if (obj->f03 == 2) {
        red = chan[0] & 0x1F; /* PS1-layout */
        green = chan[1] & 0x1F; /* PS1-layout */
        blue = chan[2] & 0x1F; /* PS1-layout */
        obj->f15E = red | ((u32)green << 5) | ((u32)blue << 10);
        chan[0] -= 4; /* PS1-layout */
        chan[1] -= 4; /* PS1-layout */
        if ((s8)chan[0] < 0) { /* PS1-layout */
            chan[0] = 0; /* PS1-layout */
            chan[1] = 0; /* PS1-layout */
            obj->f15E |= 0x8000;
        }
        if ((s16)obj->f15E & 0x8000) {
            chan[2]--; /* PS1-layout */
            if ((s8)chan[2] < 0) { /* PS1-layout */
                chan[2] = 0; /* PS1-layout */
            }
        }
    }
}

void func_80109F90(StgRec *arg0);
void func_80109CB4(StgRec *arg0) {
    s8 timer;
    s32 grp;

    if (arg0->fC4 & 0xF00) {
        arg0->f380 = (arg0->f56 + 0x800) & 0xFFF;
        arg0->state = 5;
        if (arg0->f56 > arg0->f380) {
            arg0->fAC = 0xE;
        } else {
            arg0->fAC = 0xD;
        }
        func_800322A8((u8 *)arg0, (u8)arg0->fAC, 0);
        func_80109F90((StgRec *)arg0);
        return;
    }
    func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
    timer = arg0->f385;
    if (timer == 0) {
        grp = arg0->fA6;
        if (grp == 1) {
            if (!(arg0->f1DA & 1)) {
                if (*(s8 *)&arg0->f0F == 0) {
                    *(u8 *)((u8 *)arg0 + 0x384) += 1; /* PS1-layout */
                }
                if (*(u8 *)((u8 *)arg0 + 0x384) != grp) { /* PS1-layout */
                    arg0->f385 = 0x78;
                    arg0->f0F = 0;
                    return;
                }
            }
            arg0->state = 3;
            arg0->f0D = -0x80;
            arg0->f0E = 0;
            arg0->f0F = 3;
            *(StgPos *)((u8 *)arg0 + 0x378) = arg0->pos; /* PS1-layout */
            arg0->f385 = 0xA;
            *(u8 *)((u8 *)arg0 + 0x384) = 0; /* PS1-layout */
            arg0->f380 = arg0->f56;
        }
    } else {
        arg0->f385 = timer - 1;
    }
}

void func_80109E1C(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    StgRec *r;
    s16 next;

    r = (StgRec *)arg0;
    if ((s8) r->f0E == 0) {
        if (r->f56 == ((r->f380 - 0x400) & 0xFFF)) {
            goto arrived;
        }
        next = r->f56 - 0x40;
        goto store;
    }
    if (r->f56 != ((r->f380 + 0x400) & 0xFFF)) {
        goto store_up;
    }
arrived:
    r->state = 2;
    r->f385 = 5;
    goto masked;
store_up:
    next = r->f56 + 0x40;
store:
    r->f56 = next;
masked:
    r->f56 = (s16) ((u16) r->f56 & 0xFFF);
}

void func_80109EA4(StgRec *arg0) {
    s32 timer;

    timer = *(u8 *)&arg0->f385 - 1;
    *(u8 *)&arg0->f385 = timer;
    /* low-byte zero test kept: a direct byte test emits andi 0xFF instead of the original sll 24, and a full-width test would lose the wraparound */
    if (((u32)timer << 0x18) == 0) {
        arg0->f44 = 0x50;
        *(u8 *)&arg0->f385 = 0x78;
        arg0->state = 0;
        arg0->fAC = 1;
        arg0->fCA = arg0->fCA & 0xFE;
        func_800322A8((u8 *)arg0, 1, 0);
    }
}

void func_80109F08(StgRec *arg0) {
    arg0->state = 1;
    arg0->f385 = 0xA;
    if ((u16)arg0->f1DA & 1) {
        arg0->f0E = 0;
        arg0->fAC = 0xD;
    } else {
        arg0->f0E = 1;
        arg0->fAC = 0xE;
    }
    func_800322A8((u8 *)arg0, (u8)arg0->fAC, 0);
}

void func_80109F60(StgRec *arg0) {
    if (arg0->f385 == 0) {
        arg0->state = 1;
        return;
    }
    arg0->f385--;
}

void func_80109F90(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    StgRec *r = (StgRec *)arg0;
    /* kept s16: widening changes the code (the function shrinks by 8 bytes) */
    s16 heading = r->f56;
    s32 target = r->f380;

    if (heading == target) {
        r->f44 = 0x50;
        r->state = 0;
        r->f0F = 0;
        *((u8 *)r + 0x384) = 0; /* PS1-layout */
        r->fAC = 1;
        r->fCA = r->fCA & 0xFE;
        func_800322A8(arg0, 1, 0);
    } else {
        if (target >= heading) { /* the store sits in each arm: a shared temporary takes another register */
            r->f56 = heading + 0x80;
        } else {
            r->f56 = heading - 0x80;
        }
    }
    r->f56 = (u16)r->f56 & 0xFFF;
}

#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_8010A02C(StgRec *arg0) {
    u8 *sub = (u8 *)arg0 + 0x348; /* PS1-layout */

    if (arg0->f03 == 2 && (*(u32 *)((u8 *)arg0 + 0x08) /* PS1-layout */ & 0xFFFF00) == 0x60000) {
        if (arg0->padCB[0] < 0xB4U) {
            arg0->f56 = (s16)(((u16)arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, arg0->f382)) & 0xFFF);
            func_8002FEA4((u8 *)arg0, (s32)arg0->f44, 0, 0);
            arg0->padCB[0]++;
            return;
        }
        arg0->padCB[0] = 0;
        arg0->f09 = 1;
        arg0->state = 0;
        arg0->fCA &= 0x7F;
        return;
    }
    arg0->f56 = (s16)(((u16)arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, *(s16 *)(sub + 0x3A) /* PS1-layout */)) & 0xFFF);
    func_8002FEA4((u8 *)arg0, (s32)arg0->f44, 0, 0);
}
#else
INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_80108290", func_8010A02C);
#endif

extern u32 D_80115B84[];
/* An object-loop step: runs the record's per-state handler D_80115B84[state], then, for a record with f03 == 2, steps its tint: while the countdown f387 is
 * zero it packs the three 5-bit channels in the bytes +0x64, +0x65, +0x66 into the halfword f15E with the top bit set, raises the +0x66 channel by one and,
 * once that reaches 0x10, clears the top bit, pins it at 0x10 and raises the other two by four (until the +0x64 one is 0x10); while f387 is non-zero it
 * counts it down and resets the tint to the bare top bit with the three channels cleared. What f15E colours is not read.
 * The same function as st13's Stg_state_tint_step (identical asm: tools/families.py). */
void func_8010A138(StgRec *obj) {
    u8 *ramp;
    s8 hold; /* s32: 10 differing lines, 272 -> 268 B */
    s32 tint;
    u8 n; /* u32 or s32: 17 differing lines */

    PS1_FN(StgFn, D_80115B84[obj->state])(obj);
    /* PS1-layout: ramp is the three colour bytes at +0x64, +0x65, +0x66 of the record */
    ramp = (u8 *)obj + 0x64;
    if (obj->f03 == 2) {
        hold = *(s8 *)&obj->f387;
        if (hold == 0) {
            /* PS1-layout: the three 5-bit channels are read into narrow locals first (the original loads all three bytes before the masks);
             * as u32/s32: b0 12, b1 13, b2 4 differing lines; with the masks inline instead of locals: 13 to 16 lines. */
            u8 b0 = ramp[0] & 0x1F;
            u8 b1 = ramp[1] & 0x1F;
            u8 b2 = ramp[2] & 0x1F; /* u8: see above */
            obj->f15E = (b0 | (b1 << 5)) | ((u32)b2 << 10);
            /* PS1-layout: the +0x66 channel steps up */
            n = ramp[2] + 1;
            ramp[2] = n;
            tint = obj->f15E | (-0x8000);
            obj->f15E = tint;
            /* PS1-layout: the ramp bytes again */
            if ((s8)ramp[2] >= 0x10) {
                obj->f15E = tint & 0x7FFF;
                ramp[2] = 0x10; /* PS1-layout */
                /* PS1-layout: channels +0x64, +0x65 */
                if ((s8)ramp[0] != 0x10) {
                    ramp[0] = ramp[0] + 4; /* PS1-layout */
                    ramp[1] = ramp[1] + 4; /* PS1-layout */
                }
            }
        } else {
            obj->f387 = hold - 1;
            *(s16 *)&obj->f15E = -0x8000;
            /* PS1-layout: the three channels cleared */
            ramp[2] = 0;
            ramp[1] = 0;
            ramp[0] = 0;
        }
    }
}

void func_8010A248(StgRec *arg0) {
    arg0->fAC = 0;
    func_800322A8((u8 *)arg0, 0, 0);
    arg0->f385 = 0xA;
    arg0->f1DE = 0x5A;
    arg0->state = 1;
    arg0->f387 = 1;
}

void func_8010A298(StgRec *arg0) {
    s8 t;

    arg0->f387 = 1;
    t = arg0->f385;
    if (t != 0) {
        arg0->f385 = --t;
        arg0->f56 = (arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&((PL_WORK *)D_800B51B0)->pos, arg0->f56, 0x80)) & 0xFFF;
        return;
    }
    arg0->fAC = 2;
    func_800322A8((u8 *)arg0, 2, 0);
    if (arg0->f03 == 2) {
        arg0->f387 = 7;
        *((u8 *)arg0 + 0x64) = 0; /* PS1-layout */
        *((u8 *)arg0 + 0x65) = 0; /* PS1-layout */
        *((u8 *)arg0 + 0x66) = 0; /* PS1-layout */
    }
    arg0->f44 = 0x1E0;
    arg0->state = 2;
    arg0->f382 = 0x10;
}

extern u8 D_800B51CC[]; /* Player_work + 0x1C (PL_WORK fix), a symbol of its own in the original */
extern s16 D_800B5206[];
void func_8010A4D0(StgRec *arg0);
extern u32 D_80098844;
void func_8010A5F8(u8 *);
void func_8010A360(StgRec *arg0) {
    /* NEEDED: arg0->f1DE is read twice; cached in a local it is 26 differing lines */
    if ((func_80031DCC((VECTOR *)((u8 *)arg0 + 0x1C /* PS1-layout */), arg0->f56, 0x400, (VECTOR *)D_800B51CC, D_800B5206[0], 0x400) == 0) || (arg0->f1DE == 0)) {
        if ((arg0->f03 == 2) && (arg0->f1DE == 0)) {
            arg0->f09 = 5;
            arg0->state = 0;
            arg0->fAC = 6;
            func_800322A8((u8 *)arg0, 6, 0);
            arg0->fCA |= 0x40;
            return;
        }
        arg0->state = 3;
        arg0->f385 = 0x14;
        arg0->padCB[0] = 0;
        arg0->fCA |= 0x80;
        func_8010A4D0(arg0);
        return;
    }
    arg0->f1DE--;
    if ((u32)arg0->f80 <= 0x1387F) {
        arg0->fAC = 4;
        arg0->f09 = 2;
        arg0->fCA |= 2;
        func_800322A8((u8 *)arg0, (u8)arg0->fAC, 0);
        func_8001A050(0x15B, &arg0->pos);
        *(s16 *)((u8 *)arg0 + 0xC8) = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[0xC]; /* PS1-layout */
        func_8010A5F8((u8 *)arg0);
        return;
    }
    func_8010A02C(arg0);
}

void func_8010A4D0(StgRec *arg0) {
    if (arg0->fC4 & 0xF00) {
        arg0->f44 = 0x50;
        arg0->state = 5;
        arg0->f09 = 0;
        arg0->f380 = (arg0->f56 + 0x800) & 0xFFF; /* NEEDED: arg0->f56 is read twice; cached in a local it is 11 differing lines, 244 -> 248 B */
        if (arg0->f380 < arg0->f56) {
            arg0->fAC = 0xE;
        } else {
            arg0->fAC = 0xD;
        }
        func_800322A8((u8 *)arg0, (u8)arg0->fAC, 0);
        func_80109F90((void *)arg0); /* void *: the copies in other overlays declare this callee with a StgRec * or a u8 * parameter */
        return;
    }
    if (arg0->f385 != 0) {
        func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
        arg0->f385 = arg0->f385 - 1;
        return;
    }
    if (arg0->fA6 != 1) {
        func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
        return;
    }
    arg0->f09 = 0;
    arg0->f44 = 0x50;
}

void func_8010A5C4(StgRec *arg0) {
    if (arg0->f385 != 0) {
        arg0->f385--;
        return;
    }
    arg0->f09 = 0;
    arg0->f44 = 0x50;
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_80108290", func_8010A5F8);

extern u32 D_80115B98[];

/* Runs the state handler of a stage record: calls the function that the table D_80115B98 holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void func_8010A74C(StgRec *obj) {
    PS1_FN(StgFn, D_80115B98[obj->state])(obj);
}

void func_8010A788(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 step;
    s32 model;

    step = func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl->pos, arg0->f56, arg0->f382);
    arg0->f56 = (arg0->f56 + step) & 0xFFF;
    if ((s16)step == 0) {
        arg0->fAC = 3;
        arg0->fCA = arg0->fCA | 2;
        func_800322A8((u8 *)arg0, (u8)arg0->fAC /* unsigned reload (lbu) of the s8 field, kept for the match */, 0);
        /* the descriptor byte is read before the state store, kept for the match */
        model = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[0xB]; /* PS1-layout: model byte at descriptor +0xB */
        arg0->state = 1;
        *(s16 *)((u8 *)arg0 + 0xC8) = model; /* PS1-layout */
    }
}

void func_8010A830(StgRec *arg0) {
    if (arg0->fA6 == 2) {
        arg0->state = 2;
    }
}

void func_8010A84C(StgRec *arg0) {
    arg0->f395 += 8;
    if (arg0->fA6 == 1) {
        arg0->state = 3;
    }
}

void func_8010A874(StgRec *arg0) {
    arg0->f395 -= 8;
    if (arg0->f395 < 0x21) {
        arg0->state = 4;
        arg0->fCA &= 0xFD;
    }
}

void func_8010A8AC(StgRec *arg0) {
    u8 *grp = (u8 *)arg0 + 0x348; /* PS1-layout */
    u8 *flags = (u8 *)arg0 + 0xC4; /* PS1-layout */

    if (arg0->fA7 == -1) {
        *((u8 *)arg0 + 0x386) = 0x3C; /* PS1-layout */
        if (arg0->f03 != 2) {
            arg0->f09 = 0;
            arg0->state = 6;
        } else {
            arg0->f09 = 8;
            arg0->state = 0;
        }
        if (flags[6] & 0x80) { /* PS1-layout */
            flags[7] = 0; /* PS1-layout */
            flags[6] = flags[6] | 0x80; /* PS1-layout */
        }
        *(s16 *)(grp + 0x3A) = 0x10; /* PS1-layout */
        arg0->fAC = 1;
        func_800322A8((u8 *)arg0, 1, 0);
    }
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_80108290", func_8010A948);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_80108290", func_8010AA10);

void func_8010AAFC(StgRec *r) {
    u8 *c0;
    u8 *c1;
    u8 *c2;
    u8 v;
    s32 a, b, c;

    r->f56 = (r->f56 + func_80031BEC((SVECTOR *)&r->pos, (SVECTOR *)D_800B51C4, r->f56, r->f382)) & 0xFFF;
    if (r->fA7 == -1) {
        r->f09 = 1;
        r->state = 0;
    }
    if (r->f03 == 2) {
        c0 = (u8 *)&r->f64;
        c1 = c0 + 1;
        c2 = (u8 *)&r->f66;
        a = *c0 & 0x1F;
        b = *c1 & 0x1F;
        c = *c2 & 0x1F;
        r->f15E = a | (b << 5) | (c << 10);
        *c0 -= 4;
        *c1 -= 4;
        if ((s8)*c0 < 0) {
            *c0 = 0;
            *c1 = 0;
            r->f15E |= 0x8000;
        }
        if ((s16)r->f15E & 0x8000) {
            v = *c2 - 1;
            *c2 = v;
            if ((s8)v < 0) {
                *c2 = 0;
            }
        }
    }
}

extern u32 D_80115BB4[];

void func_8010AC08(StgRec *arg0) {
    s32 temp_s1;
    u8 *blk;
    s8 temp_v0;
    u8 temp_v0_2;

    blk = (u8 *)arg0 + 0xC4; /* PS1-layout: the block at 0xC4 (word, then flags at +6) */
    PS1_FN(StgFn, D_80115BB4[arg0->state])(arg0);
    if (arg0->f03 == 2) {
        temp_v0 = *(s8 *)((u8 *)arg0 + 0x66); /* PS1-layout: byte 0x66 (the low byte of f66) */
        if (temp_v0 == 0) {
            *(s16 *)((u8 *)arg0 + 0x15E) = -0x8000; /* PS1-layout */
            /* matching form: the +0x66, +0x65, +0x64 bytes are cleared in this order (forward order changes six lines) */
            *((u8 *)arg0 + 0x66) = 0; /* PS1-layout */
            *((u8 *)arg0 + 0x65) = 0; /* PS1-layout */
            *((u8 *)arg0 + 0x64) = 0; /* PS1-layout */
        } else {
            arg0->f15E = (u16)((*((u8 *)arg0 + 0x64) & 0x1F) | (((u32)*((u8 *)arg0 + 0x65) & 0x1F) << 5) | (((u32)temp_v0 & 0x1F) << 0xA)); /* PS1-layout */
            *((u8 *)arg0 + 0x64) = (u8)(*((u8 *)arg0 + 0x64) - 4); /* PS1-layout */
            *((u8 *)arg0 + 0x65) = (u8)(*((u8 *)arg0 + 0x65) - 4); /* PS1-layout */
            if (*(s8 *)((u8 *)arg0 + 0x64) < 0) { /* PS1-layout */
                *((u8 *)arg0 + 0x64) = 0; /* PS1-layout */
                *((u8 *)arg0 + 0x65) = 0; /* PS1-layout */
                arg0->f15E = (u16)(arg0->f15E | 0x8000);
            }
            if ((s16)arg0->f15E & 0x8000) {
                temp_v0_2 = (u8)*((u8 *)arg0 + 0x66) - 1; /* PS1-layout */
                *((u8 *)arg0 + 0x66) = temp_v0_2; /* PS1-layout */
                if ((s8)temp_v0_2 < 0) {
                    *((u8 *)arg0 + 0x66) = 0; /* PS1-layout */
                }
            }
        }
    }
    func_80032488(arg0);
    *(s32 *)blk = func_8004B414((u8 *)arg0);
    temp_s1 = func_80048E6C((u8 *)arg0);
    if (!(blk[6] & 0x40)) { /* PS1-layout */
        if ((temp_s1 - *(s16 *)((u8 *)arg0 + 0x2E)) >= 0x10) { /* PS1-layout: halfword at 0x2E */
            if (arg0->f09 != 5) {
                arg0->f09 = 5;
                arg0->state = 0;
                arg0->fAC = 6;
                func_800322A8((u8 *)arg0, 6, 0);
            }
        } else {
            if (arg0->f09 == 5) {
                if (arg0->state != 2) {
                    arg0->state = 2;
                    arg0->fAC = 7;
                    func_800322A8((u8 *)arg0, 7, 0);
                    arg0->f74 = 0;
                }
            }
            arg0->pos.y = temp_s1;
            arg0->f20 = (s32)((u32)temp_s1 << 0x10);
        }
    }
}

void func_8010ADEC(StgRec *arg0) {
    if (arg0->fA6 == 1) {
        arg0->f46 = -0x200;
        arg0->state = 1;
        arg0->f74 = 1;
        func_8001A050(0x15F, &arg0->pos);
    }
}

void func_8010AE34(StgRec *arg0) {
    s16 temp_v0;

    func_8002FEA4((u8 *)arg0, arg0->f44, arg0->f46, 0);
    temp_v0 = arg0->f46 + arg0->f4E;
    arg0->f46 = temp_v0;
    if (temp_v0 >= 0) {
        if (arg0->f1DC == 2) {
            arg0->f56 = (s16)(((u16)arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x10)) & 0xFFF);
        }
        arg0->fCA &= 0xBF;
    }
}

void func_8010AED0(StgRec *arg0) {
    if (arg0->fA7 == -1) {
        arg0->fAC = 1;
        func_800322A8((u8 *)arg0, 1, 0);
        arg0->f44 = 0x50;
        arg0->f09 = 0;
        arg0->state = 0;
        arg0->f0F = 0;
        arg0->f385 = 0x78;
        *(u8 *)((u8 *)arg0 + 0x384) = 0; /* PS1-layout */
        arg0->fCA &= 0xFC;
    }
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_80108290", func_8010AF40);

void func_8010B214(StgRec *arg0) {
    StgFx *temp_v0;

    temp_v0 = (StgFx *)func_80031618();
    if (temp_v0 != NULL) {
        ((ObjHdr *)temp_v0)->flag = 5;
        ((ObjHdr *)temp_v0)->kind = 0x80;
        temp_v0->f3 = 0x40;
        *(Bytes8 *)&temp_v0->f38 = *(Bytes8 *)&arg0->f180[0];
        func_80047148(arg0, &arg0->f180[0]);
    }
    arg0->f08 = 2;
    arg0->f00 &= 0xFD;
}

extern u32 D_80115BC0[];

/* Colour-fade step of a stage object (as func_80109BC8): runs D_80115BC0[state]; while the byte f387 is non-zero it only
 * counts f387 down and sets the colour halfword f15E to 0x4210, otherwise it runs the same fade of the three 5-bit colour
 * channels at +0x64..+0x66 into f15E. The object's kind is not shown by the code. */
void func_8010B29C(StgRec *obj) {
    u8 *chan;
    s32 red, green, blue;
    s8 hold; /* an s8 local: as an s32, 10 differing lines, size 256 -> 252 B (formlint) */

    PS1_FN(StgFn, D_80115BC0[obj->state])(obj);
    hold = *(s8 *)&obj->f387;
    if (hold == 0) {
        /* PS1-layout: c[0..2] are the record's bytes 0x64..0x66 (colour channels) */
        chan = (u8 *)obj + 0x64; /* PS1-layout */
        red = chan[0] & 0x1F; /* PS1-layout */
        green = chan[1] & 0x1F; /* PS1-layout */
        blue = chan[2] & 0x1F; /* PS1-layout */
        obj->f15E = red | ((u32)green << 5) | ((u32)blue << 10);
        chan[0] -= 4; /* PS1-layout */
        chan[1] -= 4; /* PS1-layout */
        if ((s8)chan[0] < 0) { /* PS1-layout */
            chan[0] = 0; /* PS1-layout */
            chan[1] = 0; /* PS1-layout */
            obj->f15E |= 0x8000;
        }
        if ((s16)obj->f15E & 0x8000) {
            chan[2] -= 1; /* PS1-layout */
            if ((s8)chan[2] < 0) { /* PS1-layout */
                chan[2] = 0; /* PS1-layout */
            }
        }
    } else {
        obj->f387 = hold - 1;
        obj->f15E = 0x4210;
    }
}

/* When bit 0 of the halfword at f1DA is set it sets fAC = 0xD, calls func_800322A8(rec, 0xD, 0) and sets f0E = 0; when clear, fAC = 0xE,
 * func_800322A8(rec, 0xE, 0) and f0E = 1. Either way it copies the halfword f56 to f380, sets state = 1, the byte at +0x387 to 1 and the
 * bytes at +0x64..0x66 to 0x10. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_8010B39C(StgRec *rec) {
    u8 *blk64;
    u8 *blk348;

    blk348 = (u8 *)rec + 0x348; /* PS1-layout */
    blk64 = (u8 *)rec + 0x64; /* PS1-layout */
    if (*(u16 *)&rec->f1DA & 1) {
        rec->fAC = 0xD;
        func_800322A8((u8 *)rec, 0xD, 0);
        rec->f0E = 0;
        *(u16 *)&rec->f380 = *(u16 *)&rec->f56;
    } else {
        rec->fAC = 0xE;
        func_800322A8((u8 *)rec, 0xE, 0);
        rec->f0E = 1;
        *(u16 *)&rec->f380 = *(u16 *)&rec->f56;
    }
    rec->state = 1;
    blk348[0x3F] = 1; /* PS1-layout */
    blk64[0] = 0x10; /* PS1-layout */
    blk64[1] = 0x10; /* PS1-layout */
    blk64[2] = 0x10; /* PS1-layout */
}
#else
INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_80108290", func_8010B39C);
#endif

void func_8010B450(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    func_80109E1C(h);
    /* PS1-layout: bytes at +0x387 and +0x64..0x66 of an unidentified record */
    arg0[0x387] = 1;
    arg0[0x64] = 0x10;
    arg0[0x65] = 0x10;
    arg0[0x66] = 0x10;
}

void func_8010B490(StgRec *arg0) {
    arg0->fAC = 2;
    func_800322A8((u8 *)arg0, 2, 0);
    arg0->state = 3;
    arg0->f44 = 0x1E0;
    arg0->f382 = 0x10;
    arg0->f387 = 0xF;
    *(u8 *)((u8 *)arg0 + 0x64) = 0x10; /* PS1-layout */
    *(u8 *)((u8 *)arg0 + 0x65) = 0x10; /* PS1-layout */
    *(u8 *)((u8 *)arg0 + 0x66) = 0x10; /* PS1-layout */
}

void func_8010B4F8(StgRec *arg0) {
    StgTail348 *tail = (StgTail348 *)((u8 *)arg0 + 0x348); /* PS1-layout */

    if ((arg0->fC4 & 0xF00) || (u32)arg0->f80 > 0x200000U) {
        arg0->f380 = (arg0->f56 + 0x800) & 0xFFF;
        if (arg0->f380 < arg0->f56) {
            arg0->fAC = 0xE;
        } else {
            arg0->fAC = 0xD;
        }
        func_800322A8((u8 *)arg0, (u8)arg0->fAC, 0);
        arg0->state = 4;
        tail->u38.h.f380 = (arg0->f56 + 0x800) & 0xFFF;
        return;
    }
    func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
}

void func_8010B5B0(StgRec *arg0) {
    /* kept s16: an s32 local changes twelve instructions and shrinks the function by 8 bytes */
    s16 cur;

    cur = arg0->f56;

    if (cur == arg0->f380) {
        arg0->f44 = 0x50;
        arg0->f09 = 0;
        arg0->state = 0;
        arg0->f0F = 0;
        *(u8 *)((u8 *)arg0 + 0x384) = 0; /* PS1-layout */
        arg0->fAC = 1;
        arg0->fCA = arg0->fCA & 0xFE;
        func_800322A8((u8 *)arg0, 1, 0);
    } else {
        arg0->f56 = (arg0->f380 < cur) ? cur - 0x80 : cur + 0x80;
    }
    arg0->f56 = (u16)arg0->f56 & 0xFFF;
}

void func_8010B650(StgRec *arg0) {
    s32 y;

    func_80032488(arg0);
    arg0->fC4 = func_8004B414((u8 *)arg0);
    y = func_80048E6C((u8 *)arg0);
    if (y - ((StgMove *)arg0)->pos2.y >= 0x10) {
        arg0->f09 = 5;
        arg0->state = 0;
        arg0->fAC = 6;
        func_800322A8((u8 *)arg0, 6, 0);
        return;
    }
    arg0->pos.y = y;
    arg0->f20 = (u32)y << 16;
}

extern u32 D_80115BD4[];

/* Runs the state handler of a stage record: calls the function that the table D_80115BD4 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_8010B6D8(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_80115BD4[obj->f08])(obj);
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_80108290", func_8010B714);

extern u32 D_80115BEC[];
void func_8010B98C(StgRec *r);
void func_8010BC50(StgRec *r);
void func_8010BCD8(StgRec *r);

#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 0a336001a is the equivalence proof (no functest). */
/* Per-frame step of a stage object (its kind is not known; the mode handlers are the table D_80115BEC, indexed by f09): saves the position, fixed-point position and rotation
 * (pos2, fix2, rot2), sets the colour halfword f15E to 0x4210 and copies the animation number fAC to fAD (the previous one), then runs func_8010B98C. Unless f08 is 2 it
 * reads the tail group at +0x348 (func_8003648C, result stored at +0x358), calls the mode handler, restarts the animation when fAC changed (func_800322A8; the plain tick
 * func_80032488 otherwise), runs func_8010BCD8 and func_8010BC50 and, with f00 bit 1 set, draws the object (func_8002C8CC). */
void func_8010B840(StgRec *rec) {
    u8 *bytes = (u8 *)rec; /* PS1-layout */
    StgMove *mv = (StgMove *)bytes; /* PS1-layout */
    u8 *tail = bytes + 0x348; /* PS1-layout */

    mv->pos2 = mv->pos;
    mv->fix2 = mv->fix;
    mv->rot2 = mv->rot;
    rec->f15E = 0x4210;
    rec->fAD = rec->fAC;
    rec->pad75[0] = rec->f74; /* PS1-layout: the byte after f74, copied */
    func_8010B98C(rec);
    if (rec->f08 != 2) {
        *(s32 *)((u8 *)rec + 0x358) = func_8003648C(tail, (u8 *)rec); /* PS1-layout */
        PS1_FN(StgFn, D_80115BEC[rec->f09])(rec);
        if ((u8)rec->fAC != rec->fAD) {
            func_800322A8((u8 *)rec, (u8)rec->fAC, 0);
        } else {
            func_80032488(rec);
        }
        func_8010BCD8(rec);
        func_8010BC50(rec);
        if (rec->f00 & 2) {
            func_8002C8CC((u8 *)rec, 0x78, 0x200, 0);
        }
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_80108290", func_8010B840);
#endif

/* The record seen up to its halfword counter at 0x386 (PS1-layout: StgRec has only a pad byte there). A struct member access keeps the store order
 * of the original; a plain u16 cast at +0x386 hoists the store. */
typedef struct {
    u8 pad0[0x386];
    u16 f386;       /* 0x386 */
} StgRec386;
PS1_LAYOUT(StgRec386, 0x388);
void func_80047148(void *, void *);
void func_8010BBBC(void *arg);
void func_8010B98C(StgRec *r) {
    s32 dmg;
    u8 st;
    s32 hit;
    u8 lim;
    s16 t;
    StgFx *fx;

    if (r->fB2 != 0) {
        r->fB2 = r->fB2 - 1;
    }
    dmg = *(u32 *)((u8 *)r + 0x368) & 16777215; /* PS1-layout: the word over f368 and f36A */
    if (dmg == 0) {
        return;
    }
    st = r->f09;
    hit = st == 6; /* the flag form, not st == 6 || st == 8: that one compiles to two branches */
    if (st == 8) {
        hit = 1;
    }
    if (hit) {
        func_8001A050(0xA3, &r->pos);
        return;
    }
    lim = PS1_P(u8, PS1_P(u32, D_80098844)[r->f02])[9];
    if (st == 7) {
        r->f6E = (u16)r->f6E - dmg;
        func_8001A050(0xA0, &r->pos);
        r->f15E = 0x7FFF;
        if (r->f6E <= 0) {
            fx = (StgFx *)func_80031618();
            if (fx != 0) {
                fx->kind = 5;
                fx->f2 = 0x80;
                fx->f3 = 0;
                fx->f38 = r->pos;
            }
            func_80047148(r, &r->pos);
            r->f08 = 2;
            r->f09 = 0;
            r->state = 0;
            return;
        }
        t = ((StgRec386 *)r)->f386 + dmg; /* PS1-layout */
        ((StgRec386 *)r)->f386 = t; /* PS1-layout */
        if ((*(u32 *)((u8 *)r + 0x368) & 0x20000000) /* PS1-layout */ || (t >= lim * 16)) {
            r->fAC = 5;
            func_8010BBBC(r);
            r->f09 = 8;
            r->state = 0;
            return;
        }
    } else {
        t = (u16)r->fB2 + dmg;
        r->fB2 = t;
        if ((*(u32 *)((u8 *)r + 0x368) & 0x20000000) /* PS1-layout */ || (t >= lim * 16)) {
            r->fAC = 3;
            r->fB2 = 0;
            ((StgRec386 *)r)->f386 = 0; /* PS1-layout */
            *(u32 *)((u8 *)r + 0x378) = PS1_P(u8, PS1_P(u32, D_80098844)[r->f02])[0xB] | 0x01000000; /* PS1-layout: the word over f378 and f37A */
            func_8010BBBC(r);
            r->f09 = 6;
            r->state = 0;
            return;
        }
        func_8001A050(0xA3, &r->pos);
    }
}

void func_8010C4B4(StgRec *);
void func_8010BBBC(void *arg) {
    StgRec *arg0 = (StgRec *)arg;
    StgPos *temp_s0;
    s32 temp_v0;

    temp_s0 = &arg0->pos;
    func_8001A050(0x197, temp_s0);
    temp_v0 = func_80031F84(temp_s0, (u8 *)arg0 + 0x370 /* PS1-layout */, arg0->f56, 0);
    if (temp_v0 & 0xFFFF0000) {
        arg0->f56 = (s16) ((temp_v0 + 0x800) & 0xFFF);
    } else {
        arg0->f56 = (s16) temp_v0;
    }
    arg0->f44 = 0x80;
    arg0->f46 = -0x280;
    arg0->f4E = 0x40;
    func_8010C4B4(arg0);
}


void func_8010BC50(StgRec *r) {
    *(u32 *)&r->f368 = 0;
    *(StgPos *)((u8 *)r + 0x360) /* PS1-layout */ = ((StgMove *)r)->pos;
    r->f362 = r->f362 - 0x50;
    func_800341BC((u8 *)r + 0x360 /* PS1-layout */, 0x50, 0, 0x8000, r->f01, (u8 *)r + 0x368 /* PS1-layout */, *(u32 *)&r->f378 | 0x04080000, 0x800000, 0);
}

s32 func_8004B414(u8 *rec);

/* Clears the word at +0x35C and sets its bit 0 when func_8004B414 returns a value with a bit in 0xF00. When f74 is 0: v = func_80048E6C(r); if v
 * differs from the halfword at +0x2E and the byte at +0x75 is 0, copies pos2 and fix2 back to pos and fix and sets bit 2 (mask 4) of the word at
 * +0x35C; if v equals it, sets pos.y = v and fix.y = v << 16. Then (still inside the f74 == 0 case) sets bit 1 (mask 2) of that word. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_8010BCD8(StgRec *r) {
    u8 *s1;
    s32 v;

    *(u32 *)((u8 *)r + 0x35C) = 0; /* PS1-layout */
    s1 = (u8 *)r + 0x348; /* PS1-layout */
    if (func_8004B414((u8 *)r) & 0xF00) {
        *(u32 *)((u8 *)r + 0x35C) |= 1; /* PS1-layout */
    }
    if ((s8)r->f74 == 0) {
        v = func_80048E6C((u8 *)r);
        if (v != *(s16 *)((u8 *)r + 0x2E)) { /* PS1-layout */
            if ((s8)r->pad75[0] == 0) {
                ((StgMove *)r)->pos = ((StgMove *)r)->pos2; /* PS1-layout */
                ((StgMove *)r)->fix = ((StgMove *)r)->fix2; /* PS1-layout */
                *(u32 *)((u8 *)r + 0x35C) |= 4; /* PS1-layout */
            }
        } else {
            ((StgMove *)r)->pos.y = v; /* PS1-layout */
            ((StgMove *)r)->fix.y = (s32)((u32)v << 0x10); /* PS1-layout */
        }
        *(u32 *)(s1 + 0x14) |= 2; /* PS1-layout */
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_80108290", func_8010BCD8);
#endif

void func_8010BDD0(StgRec *arg0) {
    if (*(u32 *)((u8 *)arg0 + 0x358) /* PS1-layout */ != 0) {
        arg0->fAC = 1;
        arg0->f44 = 0x20;
        arg0->f46 = 0;
        arg0->f4E = 0;
        arg0->f09 = 3;
        arg0->state = 0;
    }
}

void func_8010C524(StgRec *arg0);

void func_8010BE08(StgRec *arg0) {
    u16 temp_v0;

    temp_v0 = arg0->f37C - 1;
    arg0->f37C = temp_v0;
    if (!(temp_v0 & 0xFFFF)) {
        func_8010C524(arg0);
        return;
    }
    func_8010BDD0(arg0);
}

void func_8010C550(StgRec *arg0);
void func_8010C50C(StgRec *arg0);
void func_8010BE54(StgRec *arg0) {
    u16 temp_v0;

    if (*(u32 *)((u8 *)arg0 + 0x35C) /* PS1-layout */ & 5) {
        func_8010C550(arg0);
        return;
    }
    temp_v0 = (u16) arg0->f37E - 1;
    arg0->f37E = temp_v0;
    if (temp_v0 == 0) {
        func_8010C50C(arg0);
        return;
    }
    func_8002FEA4((u8 *)arg0, (s32) arg0->f44, (s32) arg0->f46, (s32) arg0->f48);
    func_8010BDD0(arg0);
}

void func_8010BEE4(StgRec *arg0) {
    /* kept s16: widening changes the code (the function shrinks by 4 bytes) */
    s16 cur;
    s32 goal;

    cur = arg0->f56;
    goal = *(s16 *)((u8 *)arg0 + 0x384); /* PS1-layout */
    if (cur == goal) {
        func_8010C524(arg0);
        return;
    }
    if (goal >= cur) {
        arg0->f56 = cur + 0x10;
    } else {
        arg0->f56 = cur - 0x10;
    }
    arg0->f56 = (u16)arg0->f56 & 0xFFF;
    func_8010BDD0(arg0);
}

void func_8010BF48(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    if (*(u32 *)((u8 *)arg0 + 0x35C) /* PS1-layout */ & 5) {
        func_8010C550(arg0);
        return;
    }
    arg0->f56 = ((u16)arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl->pos, arg0->f56, 0x40)) & 0xFFF;
    func_8002FEA4((u8 *)arg0, (s32)arg0->f44, (s32)arg0->f46, (s32)arg0->f48);
    if ((func_80031DCC((VECTOR *)((u8 *)arg0 + 0x1C /* PS1-layout */), arg0->f56, 0x400, (VECTOR *)&pl->fix, D_800B5206[0], 0x800) != 0) && ((u32)arg0->f80 <= 0xF4240U)) {
        arg0->f380 = 0x10;
        arg0->fAC = 2;
        arg0->f09 = 4;
        arg0->state = 0;
    }
}

extern u32 D_80115C10[];

/* Runs the state handler of a stage record: calls the function that the table D_80115C10 holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void func_8010C02C(StgRec *obj) {
    PS1_FN(StgFn, D_80115C10[obj->state])(obj);
}

void func_8010C068(StgRec *arg0) {
    s32 var_a1;
    u16 temp_v0;
    u8 temp_v1;
    u8 temp_v2;
    u8 temp_v3;

    arg0->f56 = (s16)(((u16)arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x40)) & 0xFFF);
    temp_v1 = *((u8 *)arg0 + 0xA4); /* PS1-layout */
    var_a1 = temp_v1 == 0;
    if (temp_v1 == 4) {
        var_a1 = 1;
    }
    if (var_a1 != 0) {
        func_8001A050(0x196, (StgPos *)&arg0->pos);
    }
    temp_v0 = arg0->f380 - 1;
    arg0->f380 = temp_v0;
    if (!(temp_v0 & 0xFFFF)) {
        arg0->f380 = 0x3C;
        arg0->f44 = 0x200;
        arg0->f46 = 0;
        arg0->f4E = 0;
        temp_v2 = *((u8 *)arg0 + 0xA); /* PS1-layout */
        temp_v3 = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[0xA];
        *((u8 *)arg0 + 0xA) = (u8)(temp_v2 + 1); /* PS1-layout */
        *(u32 *)((u8 *)arg0 + 0x378) = temp_v3 | 0x01000000; /* PS1-layout */
    }
}

#include "distbyte.h"
void func_8010C148(StgRec *arg0) {
    s32 var_a0;
    s32 var_s1;
    u16 temp_v0;
    u8 temp_v1;
    u8 temp_v2;
    u8 temp_v3;
    u8 *temp_s2;

    var_s1 = 0;
    temp_s2 = (u8 *)arg0 + 0x348; /* PS1-layout */
    if (*(u32 *)((u8 *)arg0 + 0x35C) & 1) { /* PS1-layout: a word over 0x35C and 0x35E */
        var_s1 = 1;
        if (arg0->f06 & 0x80) {
            func_800398F8(0x1E, 0x3E8, 0x1388, (s16 *)((u8 *)arg0 + 0x14)); /* PS1-layout: position at +0x14 */
        }
    }
    temp_v1 = *((u8 *)arg0 + 0xA4); /* PS1-layout */
    var_a0 = temp_v1 == 0;
    if (temp_v1 == 4) {
        var_a0 = 1;
    }
    if (var_a0 != 0) {
        func_8001A050(0x196, (StgPos *)&arg0->pos);
    }
    if (*(u32 *)(temp_s2 + 0x14) & 4) { /* PS1-layout */
        var_s1 = 1;
    }
    temp_v0 = *(s16 *)(temp_s2 + 0x38) - 1;
    *(s16 *)(temp_s2 + 0x38) = temp_v0;
    if (!(temp_v0 & 0xFFFF)) {
        var_s1 = 1;
    }
    if (var_s1 != 0) {
        arg0->fAC = 0;
        temp_v3 = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[0xB];
        *(s16 *)(temp_s2 + 0x38) = 0x30;
        *(u32 *)(temp_s2 + 0x30) = temp_v3 | 0x01000000;
        temp_v2 = *((u8 *)arg0 + 0xA); /* PS1-layout */
        *((u8 *)arg0 + 0xA) = (u8)(temp_v2 + 1); /* PS1-layout */
        return;
    }
    func_8002FEA4((u8 *)arg0, (s32)arg0->f44, (s32)arg0->f46, (s32)arg0->f48);
}

void func_8010C584(StgRec *arg0);

void func_8010C280(StgRec *arg0) {
    u16 temp;

    temp = arg0->f380 - 1;
    arg0->f380 = temp;
    if (!(temp & 0xFFFF)) {
        func_8010C584((StgRec *)arg0);
    }
}

void func_8010C2BC(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    u16 temp_v0;

    if (*(u32 *)((u8 *)arg0 + 0x35C) /* PS1-layout */ & 5) {
        arg0->f44 = 0;
    }
    temp_v0 = arg0->f382 - 1;
    arg0->f382 = temp_v0;
    if (temp_v0 == 0) {
        func_8010C524(arg0);
        return;
    }
    arg0->f56 = ((u16)arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl->pos, arg0->f56, 0x80)) & 0xFFF;
    func_8002FEA4((u8 *)arg0, (s32)arg0->f44, (s32)arg0->f46, (s32)arg0->f48);
}

void func_8010C39C(StgRec *);
void func_8010C41C(StgRec *);

void func_8010C35C(StgRec *arg0) {
    if (arg0->state == 0) {
        func_8010C39C(arg0);
    } else {
        func_8010C41C(arg0);
    }
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_80108290", func_8010C39C);

void func_8010C490(StgRec *arg0);

void func_8010C41C(StgRec *arg0) {
    func_8010C490(arg0);
    if ((s8) arg0->f74 == 0) {
        if (arg0->f09 == 6) {
            arg0->fAC = 4;
            arg0->f09 = 7;
            arg0->state = 0;
            return;
        }
        func_8010C550(arg0);
        return;
    }
    func_8010C4B4(arg0);
}

void func_8010C490(StgRec *arg0) {
    if (*(u32 *)((u8 *)arg0 + 0x35C) /* PS1-layout */ & 1) {
        arg0->f44 = 0;
        arg0->f48 = 0;
    }
}


void func_8010C4B4(StgRec *arg0) {
    arg0->f74 = 1;
    func_8002FEA4((u8 *)arg0, arg0->f44, arg0->f46, arg0->f48);
    arg0->f46 = (u16) arg0->f46 + (u16) arg0->f4E;
}

void func_8010C504(StgRec *arg0) {}

void func_8010C50C(StgRec *arg0) {
    arg0->f37C = 0x100;
    arg0->fAC = 0;
    arg0->f09 = 0;
    arg0->state = 0;
}

void func_8010C524(StgRec *arg0) {
    arg0->fAC = 1;
    arg0->f44 = 0x18;
    arg0->f46 = 0;
    arg0->f4E = 0;
    arg0->f37E = 0x40;
    arg0->f09 = 1;
    arg0->state = 0;
}

void func_8010C550(StgRec *arg0) {
    if ((u8) arg0->fAC != 1) {
        arg0->fAC = 1;
    }
    arg0->f09 = 2;
    arg0->state = 0;
    *(s16 *)((u8 *)arg0 + 0x384) = (s16) (((u16) arg0->f56 + 0x800) & 0xFFF); /* PS1-layout */
}

void func_8010C584(StgRec *arg0) {
    arg0->fAC = 2;
    arg0->f44 = -0x80;
    arg0->f382 = 0xC;
    arg0->f46 = 0;
    arg0->f4E = 0;
    arg0->f09 = 5;
    arg0->state = 0;
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of func_80031824, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_8010C5B4(StgRec *rec) {
    func_80031824((u8 *)rec);
}

s32 func_8010DDD0(StgRec *r);
extern u32 D_80115C1C[];

/* Saves fAC to fAD and pos/fix/rot to pos2/fix2/rot2, sets f15E to 0x4210 and f32E to rand(), and calls the handler D_80115C1C[f08]. Then: if fAD
 * differs from fAC it calls func_800322A8(rec, fAC, 0); else if bit 4 (mask 0x10) of f32C is set it calls func_80032488; else it calls
 * func_800322A8(rec, fAD, fA4). Finally calls func_8010DDD0 when bit 3 (mask 8) of the halfword at f32C is set. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 0a336001a is the equivalence proof (no functest). */
void func_8010C5D4(ObjHdr *hdr) {
    u8 *h = (u8 *)hdr; /* PS1-layout */
    StgRec *rec = (StgRec *)h; /* PS1-layout */
    StgMove *m = (StgMove *)h; /* PS1-layout */
    u8 *g = (u8 *)rec + 0x328; /* PS1-layout: the group at 0x328 */

    rec->fAD = (u8)rec->fAC;
    m->pos2 = m->pos;
    m->fix2 = m->fix;
    m->rot2 = m->rot;
    rec->f15E = 0x4210;
    rec->f32E = rand();
    PS1_FN(StgFn, D_80115C1C[rec->f08])(rec);
    if (rec->fAD != (u8)rec->fAC) {
        func_800322A8((u8 *)rec, (u8)rec->fAC, 0);
    } else if (rec->f32C & 0x10) {
        func_80032488(rec);
    } else {
        func_800322A8((u8 *)rec, rec->fAD, rec->fA4);
    }
    if (*(u16 *)((u8 *)g + 4) /* PS1-layout */ & 8) {
        func_8010DDD0(rec);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_80108290", func_8010C5D4);
#endif

void func_8002F9C4(u8 *, u8 *);
void func_80036478(u8 *, u8, u32);
extern u8 D_80115C4C[];

/* The group at 0x350 of the record (PS1-layout, 0x18 bytes seen). */
typedef struct {
    s16 f00;
    u16 f02;
    u32 f04;
    u8 pad08[0xE];
    s16 f16;
} StgGrp350;
PS1_LAYOUT(StgGrp350, 0x18);

void func_8010C70C(StgRec *arg0) {
    StgGrp350 *g = (StgGrp350 *)((u8 *)arg0 + 0x350); /* PS1-layout */
    s32 v;

    arg0->f0F = 1;
    arg0->f54 = 0;
    arg0->f58 = 0;
    *(u32 *)((u8 *)arg0 + 0x64) = 0; /* PS1-layout: a word over f64 and f66 */
    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, &arg0->f03);
    arg0->f158 = 0x02000200;
    *(u32 *)((u8 *)arg0 + 0x15C) = 0x200; /* PS1-layout: a word over f15C and f15E (f15E is set below), kept as a combined store for matching: component stores change eight lines and the size */
    arg0->f32C = 0x5A;
    *(u32 *)((u8 *)arg0 + 0x330) = 0; /* PS1-layout: a word over f330 and f332, kept as a combined store for matching: component stores change eight lines and the size */
    *(u32 *)((u8 *)arg0 + 0x334) = 0; /* PS1-layout */
    func_80036478((u8 *)g, PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[0xF] /* PS1-layout: descriptor byte +0xF */, -0x60);
    arg0->f340 = 0;
    arg0->f344 = 0;
    g->f04 = 0;
    g->f16 = 0;
    v = (u32)PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[8] /* PS1-layout: descriptor byte +8 */ << 4;
    arg0->f78 = PS1_A(D_80115C4C);
    arg0->f08 = 1;
    arg0->f09 = 1;
    *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout: the halfword over state and f0B, kept as a combined store for matching: component stores change eight lines and the size */
    arg0->f6E = v;
    arg0->fB0 = v;
    arg0->fB2 = v;
    func_800322A8((u8 *)arg0, 1, 0);
    arg0->f15E = 0x4210;
    arg0->f44 = 0x180;
    arg0->f48 = 0;
    arg0->f46 = 0;
    *(u32 *)((u8 *)arg0 + 0x4C) = 0; /* PS1-layout: a word over f4C and f4E */
    *(u32 *)((u8 *)arg0 + 0x50) = 0; /* PS1-layout */
}

void func_8010D984(StgRec *, s32);
void func_8010DB28(StgRec *);
s32 func_8010DEF8(StgRec *);
extern u32 D_80115C2C[];

void func_8010C830(StgRec *arg0) {
    u8 *sub = (u8 *)arg0 + 0x328; /* PS1-layout: the group at 0x328; +4 flags, +0xE timer, +0x18 word */
    s16 temp_v1;
    s32 var_a1;

    if (func_8003648C((u8 *)arg0 + 0x350 /* PS1-layout */, (u8 *)arg0) != 0) {
        arg0->f32C = arg0->f32C | 0x20;
    } else {
        arg0->f32C = arg0->f32C & 0xFFDF;
    }
    if (*(u16 *)(sub + 4) /* PS1-layout */ & 2) {
        func_8010DEF8(arg0);
    }
    PS1_FN(StgFn, D_80115C2C[arg0->f09])(arg0);
    temp_v1 = ((StgMove *)arg0)->pos2.x;
    var_a1 = 0;
    if (temp_v1 < -0x500) {
        var_a1 = arg0->pos.x >= -0x500;
    }
    if (temp_v1 >= -0x2FF && arg0->pos.x < -0x2FF) {
        var_a1 = 2;
    }
    if (((StgMove *)arg0)->pos2.x >= 0x101 && arg0->pos.x < 0x101) {
        var_a1 = 3;
    }
    if (((StgMove *)arg0)->pos2.x < -0x100 && arg0->pos.x >= -0x100) {
        var_a1 = 4;
    }
    if (var_a1 != 0) {
        func_8010D984(arg0, var_a1 - 1);
    }
    if (*(u16 *)(sub + 4) /* PS1-layout */ & 1) {
        func_8010DB28(arg0);
        *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout: the halfword over state and f0B */
        *(u16 *)(sub + 4) = *(u16 *)(sub + 4) & 0xFFFE; /* PS1-layout */
    }
    if (*(s16 *)(sub + 0xE) != 0) { /* PS1-layout */
        *(s16 *)(sub + 0xE) = *(s16 *)(sub + 0xE) - 1; /* PS1-layout */
    }
    *(u32 *)(sub + 0x18) = 0; /* PS1-layout */
}

void func_8010D890(StgPos *);

void func_8010C9CC(StgRec *r) {
    switch (r->f0B) {
    case 0:
        r->f44 = 0;
        r->f46 = 0;
        r->f48 = 0;
        r->fAC = 4;
        r->f0B = r->f0B + 1;
        break;
    case 1:
        r->f46 = r->f46 + 0x40;
        func_8002FEA4((u8 *)r, 0, r->f46, 0);
        if (r->pos.y >= -1) {
            func_8010D890((StgPos *)r->f180); /* SVECTOR and StgPos are both four halfwords */
            func_8010D890((StgPos *)&r->f180[1]);
            func_8010D890((StgPos *)&r->f180[7]);
            func_8010D890((StgPos *)&r->f180[8]);
            func_80047148(r, r->f180);
            func_80031824((u8 *)r);
        }
        break;
    }
}

void func_8010CAA4(StgRec *r) {
    r->fAC = 0;
}

s32 func_8010DA30(StgRec *, s32, s32);

void func_8010CAAC(StgRec *arg0) {
    s32 temp_a0;
    u16 temp_v0;
    u16 temp_v1_2;
    u16 *temp_s1;

    temp_s1 = (u16 *)((u8 *)arg0 + 0x328) /* PS1-layout */;
    temp_a0 = func_8010DA30(arg0, 2, 8);
    switch (arg0->f0B) {
    case 0:
        arg0->f330 = 0x1E;
        arg0->fAC = 0;
        arg0->f0B = 1;
        return;
    case 1:
        temp_v0 = arg0->f330 - 1;
        arg0->f330 = temp_v0;
        if (((u32) temp_v0 << 0x10) == 0) {
            arg0->f0B = 2;
            return;
        }
        return;
    case 2:
        temp_v1_2 = arg0->f32C;
        if (temp_v1_2 & 0x20) {
            arg0->f32C = (u16) (temp_v1_2 | 0x80);
            if (temp_a0 & 2) {
                arg0->f32C = (u16) (temp_v1_2 | 0x180);
            }
        }
        temp_s1[2] = (u16) (temp_s1[2] | 1);
        break;
    }
}
