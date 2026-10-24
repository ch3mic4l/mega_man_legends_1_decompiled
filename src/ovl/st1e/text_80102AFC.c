#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "actoranim.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "scene.h"
#include "stgmove.h"
#include "ovl/stganim.h"
#include "actorhelpers.h"
void func_8002C8CC(u8 *, s32, s32, s32);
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
void func_80031824(u8 *arg0);
extern s8 D_800B5320;
extern u32 D_80103DC8[], D_80103F3C[], D_80103F58[], D_8010403C[], D_801040C8[], D_801040E4[];
void func_801000AC(void);
extern u32 D_800989FC;
void func_8010028C(void);
extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 D_8010440C[];
extern u8 D_800989F8[];
void func_8010029C(void);
void func_801002F0(StgRec *arg0);
void func_801004F8(StgRec *arg0);
void func_80100530(StgRec *arg0);
void func_80100568(StgRec *arg0);
void func_801005B0(StgRec *arg0);
void func_8010061C(StgRec *arg0);
void func_80100664(StgRec *arg0);
void func_801006E0(StgRec *arg0);
void func_80100780(StgRec *arg0);
void func_801008F0(StgRec *arg0);
void func_80100A14(StgRec *arg0);
void func_80100C2C(StgRec *arg0);
void func_80100C64(StgRec *arg0);
void func_80100C9C(StgRec *arg0);
void func_8010033C(s32);
void func_80100E60(StgRec *arg0);
void func_8001E6C0(s32, s32, s32);
u8 *func_8001EAE8(u8 *);
void func_8001F20C(u8 *, u8 *);
u8 *func_800316BC(void);
extern u8 D_8010444C[];
extern u8 D_8010487C[];
extern u8 D_8010496C[];
void func_80101078(void);
void func_80101118(StgHdlRec *arg0);
void func_80101AF0(StgRec *arg0);
void func_80101B54(StgRec *arg0);
void func_80101B5C(StgRec *h);
void func_80101BAC(StgRec *arg0);
void func_80030150(s32 *, s16 *);
void func_80032488(void *);
extern u32 D_80104A24[];
void func_80101C0C(StgRec *arg0);
void func_80101C74(ObjHdr *h);
void func_80101E3C(StgRec *arg0);
void func_80101CB8(StgRec *arg0);
void func_80101CF8(StgRec *arg0);
void func_80101D44(StgRec *arg0);
void func_80101D90(StgRec *arg0);
void func_80101DDC(StgRec *arg0);
void func_80101E28(StgRec *arg0);
extern u32 D_80104A38[];
void func_80101EA4(StgRec *h);
void func_800334C4(StgRec *);
extern u32 D_80104A4C[];
void func_80101EC4(ObjHdr *h);
void func_80101F54(StgRec *arg0);
void func_80101FB0(StgRec *arg0);
void func_8010264C(StgRec *arg0);
void func_80102134(StgRec *);
extern u32 D_80104E1C[];
void func_80102698(StgRec *arg0);
void func_80102760(StgRec *arg0);
void func_801027BC(StgRec *arg0);
void func_80102AFC(StgRec *arg0) {
    switch (arg0->state) {
    case 0:
        func_800322A8((u8 *)arg0, 1, 0);
        arg0->state++;
        break;
    case 1:
    case 4:
        break;
    case 2:
        if (*PS1_P(u8, arg0->f98) == 0) {
            func_800322A8((u8 *)arg0, 2, 0);
            arg0->state++;
        }
        break;
    case 3:
        if (*PS1_P(u8, arg0->f98) == 0x22) {
            func_800322A8((u8 *)arg0, 3, 0x23);
            arg0->state++;
        }
        break;
    }
}

void func_80102BB8(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 1, 0);
        arg0->state++;
    }
}

void func_80032304(u8 *, s32, s32);

void func_80102C04(StgRec *arg0) {
    s32 st = arg0->state; /* signed local: the original compares with slti, a u8 state gives sltiu */

    if (st != 1) {
        if (st >= 2) {
            return;
        }
        if (st != 0) {
            return;
        }
        func_800322A8((u8 *)arg0, 4, 0);
        arg0->state++;
    } else if (*PS1_P(u8, arg0->f98) == 0x2C) {
        func_80032304((u8 *)arg0, 3, 0x23);
        arg0->state++;
    }
}

void func_80102C8C(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 5, 0);
        arg0->state++;
    }
}

void func_80102CD8(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 6, 0);
        arg0->state++;
    }
}

void func_80102D24(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 7, 0);
        arg0->state++;
    }
}

void func_80102940(void *);
extern u32 D_801052D4[];

void func_80102D70(StgRec *arg0) {
    PS1_FN(StgFn, D_801052D4[arg0->f09])(arg0);
    if ((s8)arg0->f0D == 0) {
        func_80030150((s32 *)&((StgMove *)arg0)->fix, (s16 *)&((StgMove *)arg0)->pos);
        func_80032488(arg0);
    }
    func_80102940(arg0);
}

void func_80102A88(StgRec *arg0);
void func_80102DE0(ObjHdr *h) {
    u8 kind;

    if (((StgRec *)h)->f08 == 0) {
        func_80102A88((StgRec *)h);
    }
    func_80102D70((StgRec *)h);
    kind = ((StgRec *)h)->f09;
    if ((kind != 0) && (kind != 5)) {
        func_8002C8CC((u8 *)((StgRec *)h), 0x32, 0x2AB, 0);
    }
}

extern u16 D_801052EC[];

void func_80102E4C(StgRec *arg0) {
    u16 *temp_v0;
    u16 temp_v1;

    arg0->f00 |= 6;
    func_8002F9C4((u8 *)arg0, &arg0->f03);
    arg0->f40 = 0x808080;
    temp_v0 = &D_801052EC[arg0->f03 * 3];
    arg0->f38.x = temp_v0[0];
    arg0->f38.y = temp_v0[1];
    temp_v1 = temp_v0[2];
    arg0->f08 = (u8)(arg0->f08 + 1);
    arg0->f38.z = temp_v1;
}

void func_8002CA10(void *, s32, s32, s32);

void func_80102ED8(ObjHdr *h) {
    VECTOR vec;
    MATRIX *m;

    if (((StgRec *)h)->f08 == 0) {
        func_80102E4C((StgRec *)h);
    }
    m = (MATRIX *)((u8 *)h + 0x18); /* PS1-layout: the rotation matrix inside the record (0x18..0x2B, its translation from 0x2C) */
    *(s32 *)m->m = 0x1000;
    ((StgRec *)h)->f20 = 0x1000;
    ((StgRec *)h)->f28 = 0x1000;
    ((StgRec *)h)->f1C = 0;
    ((StgRec *)h)->f24 = 0;
    ((StgRec *)h)->f2C = 0;
    ((StgRec *)h)->f30 = 0;
    ((StgRec *)h)->f34 = 0;
    vec.vz = 0x200;
    vec.vy = 0x200;
    vec.vx = 0x200;
    ScaleMatrix(m, &vec);
    func_8002CA10(&((StgRec *)h)->f38, 0x32, 0x2AB, 0);
}

extern u32 D_801058DC[];

void func_80102F68(StgRec *arg0) {
    PS1_FN(StgFn, D_801058DC[arg0->f08])(arg0);
}

void func_80102FA4(StgRec *arg0) {
    arg0->f08 = 1;
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0B = 0;
    arg0->f0C = 0;
    arg0->f0D = 0;
    arg0->f0E = 0;
    arg0->f0F = 0;
    arg0->f28 = 0;
    *(u16 *)&arg0->f2C = 0;
    ((u16 *)&arg0->f2C)[1] = 0;
}

INCLUDE_ASM("asm/us/ovl/st1e/nonmatchings/text_80102AFC", func_80102FD8);

void func_80031988(u8 *arg0);
extern u8 D_800C4C4D;

void func_801031D8(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    u8 *temp_v1;

    temp_v1 = &D_800C4C4D;
    *temp_v1 += 1;
    func_80031988(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1e/nonmatchings/text_80102AFC", func_8010320C);

extern u32 D_80105BB0[];

void func_80103378(StgRec *arg0) {
    PS1_FN(StgFn, D_80105BB0[arg0->f08])(arg0);
}

extern u32 D_80105AA0[]; /* the animation script addresses */
extern u8 D_800AD168[]; /* main's image-word table */
s32 func_801036AC(StgAnim *a);
void func_800319F4(u8 *);

/* Table handler typed StgRec *; the StgAnim view is cast at each access because a StgAnim * local changes the register use (13 differing lines, 168 bytes instead of 156). */
void func_801033B4(StgRec *r) {
    StgAnimCmd *c;

    ((StgAnim *)r)->script = ((StgAnim *)r)->entry = D_80105AA0[((StgAnim *)r)->script_id];
    ((StgAnim *)r)->entry_ticks = PS1_P(StgAnimCmd, ((StgAnim *)r)->entry)->dur;
    c = PS1_P(StgAnimCmd, ((StgAnim *)r)->script); /* statement order kept for the match: script is reloaded here, before the ticks_shown store */
    ((StgAnim *)r)->ticks_shown = 0;
    ((StgAnim *)r)->cur_image = PS1_A(D_800AD168) + (c->lo + ((u32)c->hi << 8)) * 2;
    if (func_801036AC((StgAnim *)r) != 0) {
        func_800319F4((u8 *)r);
    }
    ((StgAnim *)r)->f08 = 1;
}

void func_801034B8(StgRec *);
void func_80103450(StgRec *arg0) {
    arg0->f0D++;
    if (arg0->f0C < (s8)arg0->f0D) {
        if (func_801036AC((StgAnim *)arg0)) {
            func_800319F4((u8 *)arg0);
        }
    }
    func_801034B8(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1e/nonmatchings/text_80102AFC", func_801034B8);

s32 func_801036AC(StgAnim *a) {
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
    a->cur_image = PS1_A(D_800AD168) + (c->lo + (c->hi << 8)) * 2;
    return 0;
}

extern s8 Game_stage;
extern u32 D_80105BB8[];
void func_80103760(StgRec *arg0) {
    StgFxNode *fx;
    s32 i;
    s32 base;
    u32 key;

    base = -(Game_stage != 2) & 5;
    for (i = 0; i < 5; i++) {
        fx = (StgFxNode *)func_800316BC();
        if (fx != NULL) {
            fx->f2 = 6;
            fx->kind = 1;
            fx->f3 = i;
            fx->f0D = 0;
            fx->f0C = 0;
            fx->f0F = 1;
            key = D_80105BB8[i + base];
            fx->f1C = func_8003AC24(key);
            if (arg0->f06 & 0x20) {
                fx->f06 |= 0x20;
            }
        }
    }
    func_800319F4((u8 *)arg0);
}

void func_8002DC84(s32 *arg0, s32 arg1, s32 arg2, s32 arg3);
void func_8002DD1C(u8 *arg0, s32 arg1, s32 arg2);
void func_8002DE04(s32 (*arg0)[2], s32 arg1, s32 *arg2);
void func_80103858(StgRec *arg0) {
    u8 sp10[8];
    s32 sp18[4];
    u8 temp_v0;
    s32 temp_v0_2;

    func_8002DC84(sp18, arg0->f1C, 0, 4);
    func_8002DD1C(sp10, sp18[2], 0);
    temp_v0 = (u8)arg0->f0C + 1;
    arg0->f0C = temp_v0;
    temp_v0_2 = (temp_v0 & 0x18) * 8;
    sp10[0] = temp_v0_2 + 6;
    sp10[2] = temp_v0_2 + 1;
    sp10[4] = temp_v0_2 + 0x3D;
    sp10[6] = temp_v0_2 + 0x3F;
    func_8002DE04((s32 (*)[2])PS1_P(s32, (u32)sp18[2]), 0, (s32 *)sp10);
}

extern u8 D_80105BE0[];

void func_801038E4(StgRec *arg0) {
    u8 sp10[8];
    s32 sp18[4];
    s32 k;

    func_8002DC84(sp18, arg0->f1C, 0, 4);
    func_8002DD1C(sp10, sp18[2], 0);
    /* arg0->f0C is re-read from memory, as the original does; caching it in a local changes 10 lines */
    arg0->f0C = (u8)arg0->f0C + 1;
    if (arg0->f0C == D_80105BE0[arg0->f0D * 2 + 1]) {
        arg0->f0D = arg0->f0D + 1;
        arg0->f0C = 0;
        if (arg0->f0D == 0xE) {
            arg0->f0D = 0;
        }
    }
    k = D_80105BE0[arg0->f0D * 2] * 0x30;
    sp10[0] = k + 1;
    sp10[2] = k + 0x2E;
    sp10[4] = k + 1;
    sp10[6] = k + 0x2E;
    func_8002DE04((s32 (*)[2])PS1_P(s32, (u32)sp18[2]), 0, (s32 *)sp10);
}

extern u8 D_80105BFD[];

void func_801039C4(StgRec *arg0) {
    u8 sp10[8];
    s32 sp18[4];
    s32 k;

    func_8002DC84(sp18, arg0->f1C, 0, 5);
    func_8002DD1C(sp10, sp18[2], 0);
    /* arg0->f0C is re-read from memory, as the original does (see func_801038E4) */
    arg0->f0C = (u8)arg0->f0C + 1;
    if (arg0->f0C == D_80105BFD[arg0->f0D * 2]) {
        arg0->f0D = arg0->f0D + 1;
        arg0->f0C = 0;
        if (arg0->f0D == 5) {
            arg0->f0D = 0;
        }
    }
    /* the original indexes D_80105BE0 here, not the table of D_80105BFD: the pair table of func_801038E4 */
    k = D_80105BE0[arg0->f0D * 2] * 0x30;
    sp10[0] = k + 0x2E;
    sp10[2] = k + 0x2E;
    sp10[4] = k + 1;
    sp10[6] = k + 1;
    func_8002DE04((s32 (*)[2])PS1_P(s32, (u32)sp18[2]), 0, (s32 *)sp10);
}

extern u8 D_80105C09[];

void func_80103AA4(StgRec *arg0) {
    u8 sp10[8];
    s32 sp18[4];
    s32 k;
    u8 lo; /* narrow copy of k kept for the match: as u32/s32 it changes 6 lines and shrinks the function from 224 to 220 bytes (the move to a second register is lost) */

    func_8002DC84(sp18, arg0->f1C, 0, 6);
    func_8002DD1C(sp10, sp18[2], 0);
    /* arg0->f0C is re-read from memory, as the original does (see func_801038E4) */
    arg0->f0C = (u8)arg0->f0C + 1;
    if (arg0->f0C == D_80105C09[arg0->f0D * 2]) {
        arg0->f0D = arg0->f0D + 1;
        arg0->f0C = 0;
        if (arg0->f0D == 9) {
            arg0->f0D = 0;
        }
    }
    /* the original indexes D_80105BE0 here, not the table of D_80105C09: the pair table of func_801038E4 */
    k = D_80105BE0[arg0->f0D * 2] * 0x30;
    lo = k;
    sp10[0] = lo;
    sp10[2] = k + 0x2F;
    sp10[4] = lo;
    sp10[6] = k + 0x2F;
    func_8002DE04((s32 (*)[2])PS1_P(s32, (u32)sp18[2]), 0, (s32 *)sp10);
}

INCLUDE_ASM("asm/us/ovl/st1e/nonmatchings/text_80102AFC", func_80103B84);

void func_80103D34(void) {}

void func_80103760(StgRec *arg0);
extern u32 D_80105C34[];

void func_80103D3C(ObjHdr *arg0) {
    if ((s8)((StgRec *)arg0)->f0F == 0) {
        func_80103760((StgRec *)arg0);
        return;
    }
    PS1_FN(StgFn, D_80105C34[((StgRec *)arg0)->f03])((StgRec *)arg0);
}
