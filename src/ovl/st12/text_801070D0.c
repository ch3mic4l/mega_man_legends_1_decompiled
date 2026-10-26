#include "common.h"
#include "movecheck.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "objhdr.h"
#include "ovl/stgrec.h"
#include "psyq/libc.h"
#include "memmap.h"
#include "playerpos.h"
#include "plwork.h"
#include "scene.h"
#include "actorhelpers.h"
void func_80105560(StgRec *);
extern u8 D_801087A0[];
void func_8001DF10(void *);
extern u8 D_80108798[];
s16 func_80104420(StgRec *, s32);
void func_80053A30(void);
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
void func_801001D4(void);
extern u32 D_800989FC;
void func_801003B8(void);
void func_80100468(StgRec *arg0);
void func_801004BC(StgRec *arg0);
void func_80100878(StgHdlRec *arg0);
void func_80100A74(StgHdlRec *arg0);
void func_80100A7C(StgHdlRec *arg0);
void func_80100D48(StgHdlRec *arg0);
void func_80101298(u8 *arg0);
extern u32 D_80108B68[];
void func_801012B8(ObjHdr *arg0);
void func_801018D0(StgRec *arg0);
void func_801018D8(StgRec *arg0);
void func_801018E0(StgRec *arg0);
void func_801019E4(StgRec *arg0);
extern u32 D_80109140[];
void func_80101B08(ObjHdr *arg0);
void func_80101EC0(StgRec *arg0);
extern u32 D_80109170[];
void func_80101EE0(StgRec *arg0);
extern u8 D_80109180[][16];
s32 func_801043D0(s32);
void func_80101F1C(StgRec *arg0);
s32 func_80104330(s32);
void func_80101F8C(StgRec *arg0);
void func_80102000(StgRec *arg0);
void func_80102068(StgRec *arg0);
extern u32 D_801091C0[];
void func_80102084(StgRec *arg0);
void func_801020C0(StgRec *arg0);
extern u8 D_8010922C[][16];
extern u8 D_801091EC[];
s32 func_801043E0(u8);
extern u8 D_8010924C[];
void func_80102118(StgRec *arg0);
u8 Stg_player_in_front_box(StgRec *, s32, s32);
void func_8010227C(StgRec *arg0);
void func_80102360(StgRec *arg0);
s32 func_80031D5C(s32, s32, s32);
void func_80102388(StgRec *arg0);
void func_80102404(StgRec *arg0);
void func_80102480(StgRec *arg0);
void func_801024E4(StgRec *arg0);
void func_801025CC(StgRec *arg0);
void func_80102688(StgRec *arg0);
void func_8010272C(StgRec *arg0);
extern u32 D_8010925C[];
void func_80102770(StgRec *arg0);
void func_801027AC(StgRec *arg0);
extern u8 D_80109288[][16];
extern u8 D_80109278[];
void func_801027E0(StgRec *arg0);
void func_80102C50(StgRec *arg0);
void func_80102C78(StgRec *arg0);
void func_80102D20(StgRec *arg0);
extern u32 D_801092B8[];
void func_80102DAC(StgRec *arg0);
void func_80102DE8(StgRec *arg0);
void func_8010320C(StgRec *arg0);
void func_80103234(StgRec *arg0);
void func_801032DC(StgRec *arg0);
void func_80103340(StgRec *arg0);
extern u32 D_80109324[];
void func_80103390(StgRec *arg0);
void func_80063BC8(s32, s32, s32, s32);
void func_801033CC(StgRec *arg0);
extern u32 D_80098A58;
extern s8 D_800987B0[];
void func_801034B8(StgRec *arg0);
void func_8010358C(StgRec *arg0);
u8 func_80103630(StgRec *);
void func_801036B4(StgRec *arg0);
extern u32 D_80109334[];
void func_80103778(StgRec *arg0);
void func_801037B4(StgRec *arg0);
void func_801038A0(StgRec *arg0);
void func_80103974(StgRec *arg0);
extern u32 D_80109340[];
void func_80103A38(StgRec *arg0);
void func_80103A74(StgRec *arg0);
void func_80103BC8(StgRec *arg0);
void func_80103C18(StgRec *arg0);
extern u32 D_80109358[];
void func_80103C7C(StgRec *arg0);
u32 func_8003A13C(void);
void func_80103E18(StgRec *arg0);
s32 Camera_move_end_scene_restore(void);
void func_80103EA0(StgRec *arg0);
void func_80103F58(StgRec *arg0);
extern u8 D_800B51B9;
extern u8 D_800B51BA;
void func_80103FB0(StgRec *arg0);
extern u32 D_8010936C[];
void func_80104084(StgRec *arg0);
void func_801040C0(StgRec *arg0);
void func_801041A8(StgRec *arg0);
void func_80104228(StgRec *arg0);
extern u32 D_800B5334;
void func_801042C8(StgRec *arg0);
s32 func_80104330(s32 arg0);
s32 func_801043D0(s32 arg0);
s32 func_801043E0(u8 arg0);
extern u8 D_801090C4[];
s16 func_80104420(StgRec *arg0, s32 arg1);
void func_80104DB0(u8 *arg0, u8 arg1);
void func_80104DD0(u8 *arg0, u8 arg1);
extern u32 D_80109380[];
void func_80105070(StgRec *arg0);
void func_80105408(StgRec *arg0);
void func_80105540(StgRec *arg0);
void func_8010563C(StgRec *arg0);
void func_80105974(StgRec *arg0);
void func_80105F78(StgRec *arg0);
extern u32 D_801093F4[];
void func_80106798(ObjHdr *arg0);
void func_80106BFC(StgRec *arg0);
INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text_801070D0", func_801070D0);

void func_801075FC(StgMove *arg0);
s32 func_800302E4(u8 *, u8 *);
extern u8 D_80109438[];
void func_801074DC(StgRec *r) {
    u8 *sub;
    s32 v;

    sub = (u8 *)r + 0xCC /* PS1-layout */;
    if (r->f44 != 0x140) {
        r->f44 = r->f44 + (u16)r->f4C;
    }
    if (r->f56 != 0x800) {
        r->f56 = r->f56 - 10;
        if (r->f56 < 0x800) {
            r->f56 = 0x800;
        }
    }
    func_8002FFC4((s16 *)&r->pos, (s32 *)((u8 *)r + 0x1C) /* PS1-layout: three fixed-point words */, r->f56 + 0x800, r->f44, 0, 0);
    func_801075FC((StgMove *)r);
    v = func_800302E4((u8 *)&r->pos, D_80109438 + sub[0x20] * 8);
    *(s32 *)(sub + 0x10) /* PS1-layout */ = v;
    if (v < 0x25D) {
        v = func_800302E4((u8 *)&r->pos, D_80109438 + sub[0x20] * 8 - 8);
        *(s32 *)(sub + 0x10) /* PS1-layout */ = v;
        *(s32 *)(sub + 0x14) /* PS1-layout */ = v;
        r->f09 = 3;
        sub[0x21] = 0x3C;
        *(s16 *)(sub + 0x1E) /* PS1-layout */ = 0x400;
        r->f44 = 0;
    }
}

s32 func_8001A050(s32 id, StgPos *pos);
void func_80037738(s32 a, s32 b);
void func_8001DA8C(u32 n);
void func_801075FC(StgMove *arg0) {
    s32 temp_v0;

    s32 func_8001A050(s32 id, StgPos *pos);

    temp_v0 = func_80049C24((u8 *)arg0);
    if (temp_v0 != 0) {
        func_80037BB4(PS1_A(arg0)); /* the original passes the record where the definition takes a hit word (its result is dropped) */
        func_80037738(temp_v0, 0x8000);
        func_8001DA8C(0x30U);
        func_8001DA8C(0x31CU);
        func_8001A050(0x17F, &arg0->pos);
    }
}

void func_80107668(StgRec *arg0) {
    if (PS1_P(u8, *(u32 *)((u8 *)arg0 + 0xCC))[2] != 0x33) { /* PS1-layout */
        *((u8 *)arg0 + 0xEE) &= 0xFE; /* PS1-layout */
    }
    if (PS1_P(u8, *(u32 *)((u8 *)arg0 + 0xD0))[2] != 0x33) { /* PS1-layout */
        *((u8 *)arg0 + 0xEE) &= 0xFD; /* PS1-layout */
    }
    if (PS1_P(u8, *(u32 *)((u8 *)arg0 + 0xD4))[2] != 0x33) { /* PS1-layout */
        *((u8 *)arg0 + 0xEE) &= 0xFB; /* PS1-layout */
    }
    if (PS1_P(u8, *(u32 *)((u8 *)arg0 + 0xD8))[2] != 0x33) { /* PS1-layout */
        *((u8 *)arg0 + 0xEE) &= 0xF7; /* PS1-layout */
    }
}

INCLUDE_ASM("asm/us/ovl/st12/nonmatchings/text_801070D0", func_80107710);

void func_8002F9C4(u8 *, u8 *);
extern u8 D_801094A4[];
extern u8 D_801094B0[];
/* The same function as st05's func_801241A8 (identical asm: tools/families.py). */
void func_80107858(StgRec *arg0) {
    /* the four clears at +0x44, +0x48, +0x64, +0x74 are word stores over the halfword/byte fields; narrower stores covering the same bytes grow the function 184 -> 200 bytes */
    *(StgPos *)((u8 *)arg0 + 0xAC) = arg0->pos; /* PS1-layout */
    arg0->f54 = 0;
    arg0->f58 = 0;
    *(u32 *)((u8 *)arg0 + 0x44) = 0; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x48) = 0; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x64) = 0; /* PS1-layout */
    arg0->f70 = 0;
    *(u32 *)((u8 *)arg0 + 0x74) = 0; /* PS1-layout */
    arg0->f00 |= 6;
    func_8002F9C4((u8 *)arg0, NULL);
    arg0->f78 = (s32)PS1_A(D_801094A4);
    arg0->f10 = (s32)PS1_A(D_801094B0);
    if (arg0->f0D != 0) {
        arg0->f08 = 3;
    } else {
        arg0->f08 = 1;
    }
    arg0->state = 0;
    arg0->fB4 = 0x808080;
}

extern s8 Game_stage[];
extern u16 D_800B5206;
extern s8 D_800C1B91;
/* Stg_facing_check: handler of a stage record (obj) that is the player's current selection (D_800B5334 holds its address), reached through the overlay's handler
 * table. In stage 0x1B (Game_stage[0]): while the state byte is 0 and obj is the selection, the selection is cleared and, if the player's heading D_800B5206 is
 * within 0x180 of obj's heading f56 (the difference plus 0x180 below 0x300, modulo 0x1000) and D_80098A58 does not have bit 27 set, func_80063BC8 is called for
 * the player record (0, 0, 0xD2) and the state becomes 1. When the state is nonzero (whether or not obj is still the selection) and bit 27 of D_80098A58 is clear, the low byte of D_80098A58: 0 sets D_800C1B91 = 1 and state 0;
 * 1 just sets state 0 (no other value changes anything). In every other stage: if obj is the selection, the selection is cleared and the same heading test sets D_800C1B91 = 1. What
 * D_800B5334, D_80098A58 bit 27 and D_800C1B91 stand for is not known. */
void Stg_facing_check(StgRec *obj) {
    /* codegen: the heading is read through a plain halfword view (not the struct member), so it is loaded after the store to D_800B5334 as in the original */
    s32 flags_lo;

    if (Game_stage[0] == 0x1B) {
        if (obj->state == 0) {
            if (D_800B5334 == PS1_A(obj)) {
                D_800B5334 = 0;
                if ((((((D_800B5206 & 0xFFF) - (*(u16 *)((u8 *)obj + 0x56) & 0xFFF)) + 0x180) & 0xFFF) < 0x300) && !(D_80098A58 & 0x08000000)) { /* PS1-layout */
                    func_80063BC8((s32)PS1_A(D_800B51B0), 0, 0, 0xD2);
                    obj->state = 1;
                }
            }
        } else {
            if (!(D_80098A58 & 0x08000000)) {
                flags_lo = D_80098A58 & 0xFF;
                if (flags_lo == 0) {
                    D_800C1B91 = 1;
                    obj->state = 0;
                    return;
                }
                if (flags_lo == 1) {
                    obj->state = 0;
                    return;
                }
            }
        }
    } else if (D_800B5334 == PS1_A(obj)) {
        D_800B5334 = 0;
        if (((((D_800B5206 & 0xFFF) - (*(u16 *)((u8 *)obj + 0x56) & 0xFFF)) + 0x180) & 0xFFF) < 0x300) { /* PS1-layout */
            D_800C1B91 = 1;
        }
    }
}

void func_80107A68(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    u8 temp_a0 = arg0->state;
    s32 temp_v1 = temp_a0 & 0xFF;

    switch (temp_v1) {
    case 0:
        arg0->state = (u8)(temp_a0 + 1);
        *(u32 *)((u8 *)arg0 + 0x44) = 0; /* PS1-layout */
        *(u32 *)((u8 *)arg0 + 0x48) = 0; /* PS1-layout */
        /* fallthrough */
    case 1:
        if (pl->f184 == PS1_A(arg0)) {
            func_80063BC8((s32)PS1_A(&arg0->pos), 0, 0, arg0->f0C);
            arg0->state = arg0->state + 1;
        }
        return;
    case 2:
        if (D_800987B0[0] == 0) {
            arg0->state = 1;
        }
        break;
    }
}

void func_80107B24(StgRec *arg0) {
    func_800318D8((u8 *)arg0);
}

void func_8002F9EC(u8 *, u8 *);
extern VECTOR D_801001C4;

/* The circling state at 0xCC of the record: centre, turn speed, current angle and radius (PS1-layout: StgRec's fCC..fD4 are words there). */
typedef struct {
    s16 cx;         /* 0x00 (record 0xCC) */
    s16 cy;         /* 0x02 */
    s16 cz;         /* 0x04 */
    s16 spd;        /* 0x06 */
    s16 ang;        /* 0x08 */
    u8 pad0A[0x2];
    s32 radius;     /* 0x0C (record 0xD8) */
} StgOrbit;
PS1_LAYOUT(StgOrbit, 0x10);

/* Circling movement step of a stage record: on the first call (state f08 0) it takes the position as the centre and the radius from f0D, then moves the record on a circle
 * of that radius, turning by f0E (negated when f0F is set). The handler takes the table's ObjHdr and views the record as StgMove, with the StgRec fields reached by cast. */
void func_80107B44(ObjHdr *h) {
    StgMove *m = (StgMove *)h;
    StgOrbit *o = (StgOrbit *)((u8 *)(StgRec *)m + 0xCC); /* PS1-layout */
    VECTOR sp10;
    MATRIX *temp_s0;

    sp10 = D_801001C4;
    if (((StgRec *)m)->f08 == 0) {
        o->ang = 0x800;
        m->rot.x = 0;
        m->rot.z = 0;
        ((StgRec *)m)->f00 |= 6;
        o->cx = m->pos.x;
        o->cy = m->pos.y;
        o->cz = m->pos.z;
        o->radius = ((StgRec *)m)->f0D * 10;
        if (*(s8 *)&((StgRec *)m)->f0F == 0) {
            m->rot.y = 0x400;
            o->spd = (s8)((StgRec *)m)->f0E;
        } else {
            m->rot.y = 0xC00;
            o->spd = -(s8)((StgRec *)m)->f0E;
        }
        m->pos.x = o->cx + ((o->radius * rsin(0x800)) >> 12);
        m->pos.z = o->cz + ((o->radius * rcos(0x800)) >> 12);
        *(StgPos *)((u8 *)(StgRec *)m + 0xAC) = m->pos; /* PS1-layout */
        if (((StgRec *)m)->f0C == 0) {
            func_8002F9C4((u8 *)(StgRec *)m, 0);
        } else {
            func_8002F9EC((u8 *)(StgRec *)m, 0);
        }
        ((StgRec *)m)->fB4 = 0x808080;
        ((StgRec *)m)->f08 = ((StgRec *)m)->f08 + 1;
    } else {
        m->pos2 = m->pos;
        m->fix2 = m->fix;
        m->rot2 = m->rot;
        o->ang = (o->ang + o->spd) & 0xFFF;
        m->rot.y = (m->rot.y + o->spd) & 0xFFF;
        m->pos.x = o->cx + ((o->radius * rsin(o->ang)) >> 12);
        m->pos.z = o->cz + ((o->radius * rcos(o->ang)) >> 12);
    }
    temp_s0 = (MATRIX *)((u8 *)(StgRec *)m + 0x8C); /* PS1-layout */
    m->fix.x = (u32)m->pos.x << 0x10;
    m->fix.y = (u32)m->pos.y << 0x10;
    m->fix.z = (u32)m->pos.z << 0x10;
    RotMatrixYXZ((SVECTOR *)&m->rot, temp_s0);
    ScaleMatrix(temp_s0, &sp10);
    *(StgPos *)((u8 *)(StgRec *)m + 0xAC) = m->pos; /* PS1-layout */
}

INCLUDE_RODATA("asm/us/ovl/st12/nonmatchings/text_801070D0", D_801001C4);
