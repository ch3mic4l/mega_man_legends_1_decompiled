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
INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80101DAC", func_80101DAC);

void func_80101F1C(StgRec *arg0) {
    StgRec *s = PS1_P(StgRec, D_8012BE94);

    switch ((s8)arg0->f02) {
    case 0:
        s->f56 = 0x200;
        arg0->f02++;
        break;
    case 1:
        if (func_8001DA58(0x608U) != 0) {
            func_8001DCD0(0x608U);
            func_8001DA8C(0x607U);
            s->f09 = 3;
            ((StgStateHw *)s)->state_f0B = 0; /* PS1-layout: a halfword over state and f0B */
            s->f0D = 0;
            arg0->f02++;
        }
        break;
    case 2:
        if (func_8001DA58(0x608U) != 0) {
            func_8001DCD0(0x608U);
            func_8001DCD0(0x607U);
            s->f09 = 3;
            ((StgStateHw *)s)->state_f0B = 0; /* PS1-layout: a halfword over state and f0B */
            s->f0D = 1;
            s->f56 = 0;
            arg0->f02++;
        }
        break;
    case 3:
        if (func_8001DA58(0x608U) != 0) {
            func_8001DCD0(0x608U);
            s->f09 = 1;
            ((StgStateHw *)s)->state_f0B = 0; /* PS1-layout: a halfword over state and f0B */
            func_80053A08(0, 0xB);
            arg0->f02++;
        }
        break;
    case 4:
        if (!(D_80098A58 & 0x08000000)) {
            func_8001DA8C(0x604U);
            arg0->f02++;
        }
        break;
    }
}

void func_8010205C(StgRec *arg0) {
    s32 temp_v1;
    u16 temp_v0;
    StgRec *d;

    d = PS1_P(StgRec, D_8012BE98);
    temp_v1 = (s8)arg0->f02;
    switch (temp_v1) {
    case 0:
        *(u16 *)((u8 *)arg0 + 0x8) = 0x258; /* PS1-layout: halfword at 0x08 */
        arg0->f02 = arg0->f02 + 1;
        /* fallthrough */
    case 1:
        temp_v0 = *(u16 *)((u8 *)arg0 + 0x8) - 1; /* PS1-layout: a halfword over f08 and f09 */
        *(u16 *)((u8 *)arg0 + 0x8) = temp_v0; /* PS1-layout: a halfword over f08 and f09 */
        if ((s32)((u32)temp_v0 << 16) == 0) {
            d->f09 = 2;
            ((StgStateHw *)d)->state_f0B = 0; /* PS1-layout: a halfword over state and f0B */
            arg0->f02 = arg0->f02 + 1;
        }
        break;
    case 2:
        if (func_8001DA58(0x609) != 0) {
            func_8001DCD0(0x609);
            arg0->f02 = arg0->f02 + 1;
        }
        break;
    }
}

void func_80102124(StgHdlRec *arg0) {
    func_8001EC0C();
    func_8001F070();
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80101DAC", func_8010214C);

void func_80102238(void) {
    s8 var_s0;

    var_s0 = 0;
    if (D_801228A4 != 0) {
        do {
            func_80102288(var_s0);
            var_s0 += 1;
        } while (D_801228A4 != 0);
    }
}

extern u32 D_8012BE88[]; /* the actor address of each slot this file spawned */

/* Despawns slot `which` of this file's actors if its bit is set in the mask D_801228A4 (bit 31 - slot): a class-0x20 actor (func_8002FE74 of its byte +1)
 * gets state 2 and its handler from main's table at scratchpad +0x58 (row byte +2, entry byte +4), a class-0x60 one state 2 and the handler at
 * scratchpad +0x60 (entry byte +2); then the slot's mask bit is cleared. */
void func_80102288(s8 which) {
    StgRec *rec;
    s32 cls;
    s32 kind;
    u32 *tab;

    if (D_801228A4 & ((1U << 31) >> which)) {
        rec = PS1_P(StgRec, D_8012BE88[which]);
        cls = func_8002FE74(rec->f01);
        switch (cls) {
        case 0x20:
            /* read before the state store, as the original does, and again in case 0x60: one read before the switch, kept in the s32
             * `kind`, gives 13 differing lines, 256 -> 252 B; kept in a u8 local (formlint's variant), 15 lines, 256 -> 264 B */
            kind = rec->f02;
            rec->f08 = 2;
            tab = PS1_P(u32, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)))[kind]);
            PS1_FN(ObjCall, tab[rec->f04])((ObjHdr *)rec);
            break;
        case 0x60:
            rec->f08 = 2;
            PS1_FN(ObjCall, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)))[rec->f02])((ObjHdr *)rec);
            break;
        }
        D_801228A4 &= ~((1U << 31) >> which);
    }
}

void func_80102388(s32 arg0, s32 arg1) {
    u8 *ent = &D_8012B990[(arg0 & 0xFF) * 0xC];

    ent[0] = 1;
    ent[2] = 0;
    ent[3] = 0;
    *(u32 *)(ent + 4) = D_80123188[arg1 & 0xFF];
}

void func_801023D0(s32 arg0) {
    D_8012B990[(arg0 & 0xFF) * 0xC] = 0;
}

void func_801023F4(void) {
    ObjSlot *s;
    s32 i;

    i = 0;
    s = (ObjSlot *)D_8012B990; /* PS1-layout: the byte table viewed as its 8 slots of 12 bytes */
    do {
        s->flags = 0;
        s->pad1[0] = i;
        s->pad1[1] = 0;
        s->pad1[2] = 0;
        s++;
        i++;
    } while (i < 8);
    *PS1_P(u8, PS1_A(s)) = 0; /* PS1-layout: s is one past the eight slots; the original clears the byte there */
}

void func_80102430(StgRec *arg0) {
    PS1_FN(StgFn, D_801231D4[arg0->f04])(arg0);
}
