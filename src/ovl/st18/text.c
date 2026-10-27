#include "common.h"
#include "scene.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "actoranim.h"
#include "ovl/stgrect.h"

#include "ps1ptr.h"
#include "psyq/libc.h"
#include "psyq/libgte.h"

void func_8001DDE4(s32 arg0);

extern u32 D_801078BC;
extern s16 D_801078C0;

extern u32 D_801078B4;
extern s16 D_801078B8;

extern u32 D_801078D4;
extern s16 D_801078D8;
void func_8002D320(u32, u32, s32);
s32 func_8002D404(u32, s32, s32, u32);
extern u32 D_801078CC;
extern s16 D_801078D0;

void func_801019CC(StgRec *);
void func_80101B60(StgRec *);

void func_80101644(StgRec *);
void func_80101918(StgRec *);

void func_80100AE8(StgRec *);
void func_801010FC(StgRec *);

void func_800322A8(u8 *, s32, s32);
void func_8002F9C4(u8 *, u8 *);

void func_80031988(u8 *arg0);

#include "memmap.h"
#include "stgmove.h"
#include "plwork.h"

extern s8 D_800B5320;
extern s32 D_80101DF0;
extern s32 D_80101E1C;
extern s32 D_80101E38;
extern s32 D_80101E3C;
extern s32 D_80101E78;
extern s32 D_80101EA8;

void func_80100004(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(&D_80101DF0);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(&D_80101E1C);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(&D_80101E38);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(&D_80101E3C);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(&D_80101E78);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(&D_80101EA8);
    D_800B5320 = 0;
}

void func_801001D8(void);
extern u32 D_80101F18[], D_80101F9C[], D_80101FC0[], D_801020C4[];
extern u8 D_80101FCC[], D_80102044[];
extern s8 D_800B55FE[];
extern s8 D_800C1B61[];
extern s8 D_800C356D[];
void func_80022FD4(u32 *tab);
void func_8002EA50(u8 *, s32);
void func_800371A0(u8 *, u8 *);
void func_8005DC10(s32);

/* Draw set-up of the title entry D_800C1B61 selects (st18's copy of the family in the st0f..st1e overlays; the form is the one in st1e:Stg_entry_setup without the x byte pointer): the entry's
 * rectangle (include/ovl/stgrect.h) goes to scratchpad 0x40..0x47 and its word to 0x48, STAGE_CLEAR_FIRST to 0x4C and a word of the entry's table to 0x50, after func_80022FD4 on the entry's list;
 * D_800B55FE is cleared; then the spawn list (func_8002EA50), the block and record (func_800371A0), func_8005DC10(0) and the controller's next step func_801001D8 follow. */
void Stg_entry_setup(void) {
    s32 off;
    s32 x, y, w, h;
    s32 entry;
    u32 *extra;

    func_80022FD4(PS1_P(u32, D_80101F18[D_800C1B61[0]]));
    off = D_800C1B61[0] * 8;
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
    off = STAGE_RECT_WORD(off);
    D_800B55FE[0] = 0;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)) = STAGE_CLEAR_FIRST;
    extra = &D_80101FC0[D_800C1B61[0]];
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)) = off;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50)) = *extra;
    func_8002EA50(PS1_P(u8, D_80101F9C[D_800C1B61[0]]), D_800C356D[0]);
    entry = D_800C1B61[0];
    func_800371A0((u8 *)&D_80102044[D_801020C4[entry] * 8], &D_80101FCC[entry * 40]);
    func_8005DC10(0);
    func_801001D8();
}

extern u32 D_800989FC;
void func_801001D8(void) {
    D_800989FC = 0;
}

extern s8 D_800C1B62[];
extern u32 D_801020E8[];
extern u8 D_800989F8[];
void func_801001E8(void) {
    PS1_FN(StgFn, PS1_P(u32, D_801020E8[D_800C1B62[0]])[*(s8 *)&D_800C1B61])((StgRec *)D_800989F8);
}

void func_8010023C(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DDE4(0x30);
        arg0->f04 += 1;
    }
}

void func_80100288(StgRec *arg0) {}

void func_80100290(StgRec *arg0) {}

void func_801004C8(StgRec *);

void func_80100298(StgRec *arg0) {
    s32 temp_v0;

    arg0->f0E = 0;
    arg0->f0D = 0;
    arg0->f00 |= 0x22;
    temp_v0 = rand();
    *(u32 *)&arg0->pos.x = 0x3CC00028; /* PS1-layout */
    arg0->f0F = temp_v0 & 3;
    *(u32 *)&arg0->pos.z = 0x2C808080; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x24) = 0x20; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x26) = 0; /* PS1-layout */
    arg0->f38.z = 0;
    arg0->f08 += 1;
    func_801004C8(arg0);
}

/* Step of a rising stage object: in state 0 counts f0D up (state 1 at 0x10), turns f38.z by 128 and places f2C/f34 at the
 * parent's (f28) x/z plus (0, 0, f40 + 8000 * sin(f0D * 64)) turned by the heading f38.w; in state 1 counts f0D up (f08 + 1 at
 * 0x20); in both states lowers f30 by 2621440 (40 units of 16.16) through a double, as the original does. */
void func_80100318(StgRec *arg0) {
    s32 rot[8]; /* a MATRIX written as words: identity, translation 0 */
    VECTOR v;
    VECTOR out;

    switch (arg0->state) {
    case 0:
        arg0->f0D++;
        if (arg0->f0D == 0x10) {
            arg0->state++;
        }
        arg0->f38.z = (s32)((double)arg0->f38.z + 128.0);
        v.vz = arg0->f40 + rsin((u32)(s32)arg0->f0D << 6) * 8000;
        v.vx = v.vy = 0; /* one chained assignment: vy is stored before vx, as in the original (v.vx = 0; v.vy = 0; changes 4 words) */
        /* the first word goes through a u32 view: the original orders it as a plain (non-array) store after the f38.w load;
         * a plain rot[0] = 0x1000 changes 12 lines */
        *(u32 *)&rot[0] = 0x1000;
        rot[1] = 0;
        rot[2] = 0x1000;
        rot[3] = 0;
        rot[4] = 0x1000;
        rot[5] = 0;
        rot[6] = 0;
        rot[7] = 0;
        RotMatrixY(arg0->f38.w, (MATRIX *)rot);
        ApplyMatrixLV((MATRIX *)rot, &v, &out);
        /* f28 is read again for each line (the original loads it twice): one cached parent changes 9 lines, 432 -> 428 bytes */
        arg0->f2C = out.vx + ((u32)(s32)PS1_P(StgFx, arg0->f28)->f1C << 16);
        arg0->f34 = out.vz + ((u32)(s32)PS1_P(StgFx, arg0->f28)->f20 << 16);
        /* the f30 step is written in each case (cc1 merges the tails): one shared step after the switch changes 6 lines and
         * shrinks the function from 432 to 428 bytes */
        arg0->f30 = (s32)((double)(s32)arg0->f30 - 2621440.0);
        break;
    case 1:
        arg0->f0D++;
        if (arg0->f0D == 0x20) {
            arg0->f08++;
        }
        arg0->f30 = (s32)((double)(s32)arg0->f30 - 2621440.0);
        break;
    }
}

extern u32 D_80102128[]; /* a table of handler addresses (StgFn), indexed by f09 */
extern u32 D_80102164[]; /* a table of byte-pair tables, indexed by f0F */
extern u8 D_80102174[]; /* the frame count of each table, indexed by f0F */

extern u32 D_80102178[]; /* a table of handler addresses (StgFn), indexed by f08 */
extern u32 D_80102184[]; /* a table of handler addresses (StgFn), indexed by f08 */

/* A StgFx handler (D_80102128 / D_80102178 / D_80102184 slots call it as a StgRec one). Every access casts h itself: a StgFx *arg0 = (StgFx *)h local
 * gets its own register (an extra s1 and a 8-byte larger frame, 18 differing lines). */
void func_801004C8(StgRec *h) {
    s32 x, y, w; /* s32 temporaries: an s16 copy folds to lhu where the original has lh */
    u8 *pair;

    PS1_FN(StgFn, D_80102128[((StgFx *)h)->f09])(h);
    x = ((StgMove *)h)->pos2.y; /* PS1-layout */
    y = ((StgMove *)h)->pos2.w; /* PS1-layout */
    w = *(s16 *)((u8 *)h + 0x36); /* PS1-layout */
    ((StgFx *)h)->f1C = x;
    ((StgFx *)h)->f1E = y;
    ((StgFx *)h)->f20 = w;
    ((StgFx *)h)->f26 = (s32)((u32)(u16)((StgFx *)h)->f38.z << 0x10) >> 0x18;
    ((StgFx *)h)->f0E = ((StgFx *)h)->f0E + 1;
    /* f0F is read again below, not cached in a local: caching it changes 14 lines and shrinks the function from 232 to 224 bytes */
    if ((s8)((StgFx *)h)->f0E >= D_80102174[((StgFx *)h)->f0F]) {
        ((StgFx *)h)->f0E = 0;
    }
    pair = PS1_P(u8, D_80102164[((StgFx *)h)->f0F]);
    ((StgFx *)h)->f22 = pair[(s8)((StgFx *)h)->f0E * 2];
    ((StgFx *)h)->f23 = pair[(s8)((StgFx *)h)->f0E * 2 + 1];
}

void func_801005B0(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    func_80031988(arg0);
}

void func_801005D0(StgRec *arg0) {
    arg0->f0D = 5;
    arg0->f08 = (u8) (arg0->f08 + 1);
}



void func_801005E8(StgRec *arg0) {
    StgRec *temp_v0;
    u8 temp_a0;
    u8 f0D;

    f0D = arg0->f0D - 1;
    arg0->f0D = f0D;
    if ((f0D << 24) == 0) {
        temp_v0 = (StgRec *)func_80031618();
        if (temp_v0 != NULL) {
            temp_v0->f00 = 1;
            temp_v0->f02 = 0xE;
            temp_a0 = arg0->f03;
            temp_v0->f0C = 1;
            temp_v0->f28 = PS1_A(arg0);
            temp_v0->f03 = temp_a0;
            temp_v0->f06 = temp_v0->f06 | 0x20;
            *(u16 *)((u8 *)temp_v0 + 0x3E) = rand() & 0xFFF; /* PS1-layout */
            temp_v0->f40 = (s32)((u32)*(s16 *)&arg0->f28 << 16);
            temp_v0->f30 = (s32)((u32)((s16 *)&arg0->f1C)[1] << 16); /* PS1-layout */
        }
        arg0->f0D = 5;
    }
}

void func_801006A0(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    func_80031988(arg0);
}

void func_801006C0(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    StgFn *var_v0;

    if (arg0->f0C == 0) {
        var_v0 = PS1_FN(StgFn, D_80102178[arg0->f08]);
    } else {
        var_v0 = PS1_FN(StgFn, D_80102184[arg0->f08]);
    }
    var_v0(arg0);
}

/* Spawns an effect record of kind 1 / type 0xE (func_80031618; returns NULL when the pool is full, else the record): its position halfwords f1C/f1E/f20 are the three
 * halfwords at pos, f0C is 0, f3 is variant (picks the sub-handler), f06 gets bit 0x20 and the low halfword of f28 is param (meaning unknown).
 * Arguments: pointer to an x/y/z halfword triple, a parameter, a variant byte. Returns the new record or NULL. */
StgFx *func_8010072C(u16 *pos, s16 param, s8 variant) {
    u32 pos_z;
    StgFx *fx = (StgFx *)func_80031618();

    if (fx != NULL) {
        fx->kind = 1;
        fx->f2 = 0xE;
        fx->f1C = pos[0];
        fx->f1E = pos[1];
        pos_z = pos[2]; /* read early: the target loads it after the f1E store */
        fx->f0C = 0;
        fx->f3 = variant;
        fx->f06 |= 0x20;
        *(s16 *)&fx->f28 = param; /* PS1-layout: the low halfword */
        fx->f20 = pos_z;
        return fx;
    }
    return NULL;
}

void func_801007C0(StgRec *arg0) {
    D_801078B8 = 0;
    func_8002D320(arg0->f88, 0x110010, func_8002D404(*PS1_P(u8, D_801078B4), 0x2A, 0x33, 6));
}

void func_8010081C(StgRec *arg0) {
    D_801078C0 = 0;
    func_8002D320(arg0->f88, 0x130012, func_8002D404(*PS1_P(u8, D_801078BC), 0x2A, 0x33, 6));
}

void func_80100878(StgRec *arg0) {
    s16 dur;
    s16 cnt;

    dur = PS1_P(s16, D_801078B4)[1]; /* PS1-layout: duration halfword of the 4-byte entry */
    if (dur != 0) {
        if (dur < 0) {
            u32 *pos = &D_801078B4; /* read-modify-write through the global's address, as the original does (plain `D_801078B4 += ...` is cached) */

            *pos += dur * 4;
            func_801007C0(arg0); /* the call is written in each arm: cc1 cross-jumps the tails */
        } else {
            s16 *ctr = &D_801078B8; /* through the counter's address, as the original */

            cnt = *ctr + 1;
            *ctr = cnt;
            if (cnt == PS1_P(s16, D_801078B4)[1]) { /* PS1-layout: duration halfword */
                D_801078B4 += 4;
                func_801007C0(arg0);
            }
        }
    }
    dur = PS1_P(s16, D_801078BC)[1]; /* PS1-layout: duration halfword of the 4-byte entry */
    if (dur != 0) {
        if (dur < 0) {
            u32 *pos = &D_801078BC; /* read-modify-write through the global's address, as the original does (plain `D_801078BC += ...` is cached) */

            *pos += dur * 4;
            func_8010081C(arg0); /* the call is written in each arm: cc1 cross-jumps the tails */
        } else {
            s16 *ctr = &D_801078C0; /* through the counter's address, as the original */

            cnt = *ctr + 1;
            *ctr = cnt;
            if (cnt == PS1_P(s16, D_801078BC)[1]) { /* PS1-layout: duration halfword */
                D_801078BC += 4;
                func_8010081C(arg0);
            }
        }
    }
}

void func_80100878(StgRec *arg0);
extern u8 D_800C4C48[];
extern s32 D_800C4C64;
extern s32 D_80102348[];
extern s32 D_80102378[];
extern u32 D_801078C4;
extern u32 D_801078C8;

void func_801009A0(StgRec *arg0) {
    u16 *e;
    u8 *scene;

    e = PS1_P(u16, D_801078C4); /* PS1-layout: 6-byte entries, a byte 0xFF ends the list */
    scene = D_800C4C48;
    if (((u8 *)e)[0] != 0xFF && e[0] == *(u16 *)(D_800C4C48 + 8) && e[1] == D_800C4C64) { /* PS1-layout */
        D_801078B4 = D_80102348[e[2]];
        func_801007C0(arg0);
        D_801078C4 += 6;
    }
    e = PS1_P(u16, D_801078C8);
    if (((u8 *)e)[0] != 0xFF && e[0] == *(u16 *)&scene[8] && e[1] == *(s32 *)&scene[0x1C]) {
        D_801078BC = D_80102378[e[2]];
        func_8010081C(arg0);
        D_801078C8 += 6;
    }
    func_80100878(arg0);
}

extern u8 D_801023C8[];
extern u8 D_80102418[];

void func_80100AE8(StgRec *arg0) {
    s32 bright;
    s32 i;
    u8 *p;

    func_8002F9C4((u8 *)arg0, NULL);
    arg0->f158 = 0x02000200;
    *(u32 *)((u8 *)arg0 + 0x15C) = 0x200; /* PS1-layout: a word over f15C/f15E */
    D_801078C4 = PS1_A(D_801023C8);
    D_801078C8 = PS1_A(D_80102418);
    bright = 0x4210;
    i = 0x17;
    p = (u8 *)arg0 + 0xB8; /* PS1-layout: walks the 24 vectors from the end */
    for (; i >= 0; i--) {
        *(u16 *)(p + 0x186) = bright; /* PS1-layout: the brightness halfword of 24 vectors from 0x186 (f180 holds 11) */
        p -= 8;
    }
    *(u16 *)((u8 *)arg0 + 0xE) = 0; /* PS1-layout: halfword over f0E/f0F */
    arg0->f08++;
}

void func_80100B74(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x10, 0);
        arg0->state++;
    }
}

void func_80100BC0(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x11, 0);
        arg0->state++;
    }
}

void func_80100C0C(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x12, 0);
        arg0->state++;
    }
}

void func_80100C58(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x13, 0);
        arg0->state++;
    }
}

void func_80100CA4(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x14, 0);
        arg0->state++;
    }
}

void func_80100CF0(StgRec *arg0) {
    s32 temp_v1;

    temp_v1 = arg0->state;
    if (temp_v1 != 1) {
        if (temp_v1 < 2) {
            if (temp_v1 == 0) {
                func_800322A8((u8 *)arg0, 0x1B, 0);
                arg0->state++;
            }
        }
    } else if (*PS1_P(u8, arg0->f98) == 0x35) {
        func_800322A8((u8 *)arg0, 0x15, 0);
        arg0->state++;
    }
}

void func_80030150(s32 *arg0, s16 *arg1);

void func_80100D70(StgRec *arg0) {
    if (arg0->state == 0) {
        func_80030150((s32 *)((u8 *)arg0 + 0x1C), (s16 *)&arg0->pos); /* PS1-layout: three words from 0x1C */
        func_800322A8((u8 *)arg0, 0x16, 0);
        arg0->state++;
    }
}

void func_80100DCC(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x17, 0);
        arg0->state++;
    }
}

void func_80100E18(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x18, 0);
        arg0->state++;
    }
}

void func_80100E64(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x19, 0);
        arg0->state++;
    }
}

void func_80100EB0(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x1a, 0);
        arg0->state++;
    }
}


void func_80100EFC(StgRec *arg0) {
    u8 temp_v0;

    switch (arg0->state) {
    case 0:
        func_800322A8((u8 *)arg0, 0x10, 0);
        arg0->f0C = 0x14;
        arg0->f56 = 0x5DC;
        ((StgMove *)arg0)->fix.x = 0xFEB60000;
        arg0->f24 = 0xFE520000;
        arg0->state += 1;
        break;
    case 1:
        temp_v0 = arg0->f0C - 1;
        arg0->f0C = temp_v0;
        if (((u32)temp_v0 << 0x18) == 0) {
            arg0->f0C = 0x1C;
            arg0->state += 1;
        }
        break;
    case 2:
        temp_v0 = arg0->f0C - 1;
        arg0->f0C = temp_v0;
        if (((u32)temp_v0 << 0x18) == 0) {
            arg0->state += 1;
        }
        arg0->f56 = (s16) (arg0->f56 + 0x14);
        break;
    }
    func_8002FEA4((u8 *)arg0, 0x50, 0, 0);
}

void func_80101014(StgRec *arg0) {
    u8 temp_v0;

    switch (arg0->state) {
    case 0:
        func_800322A8((u8 *)arg0, 2, 0);
        arg0->f0C = 0x14;
        ((StgMove *)arg0)->fix.x = 0xFE5C0000;
        arg0->f56 = 0;
        arg0->f24 = 0xFF3D0000;
        arg0->state += 1;
        break;
    case 1:
        temp_v0 = arg0->f0C - 1;
        arg0->f0C = temp_v0;
        if (((u32)temp_v0 << 0x18) == 0) {
            arg0->f0C = 0x1C;
            arg0->state += 1;
        }
        break;
    case 2:
        arg0->f56 = (s16) (arg0->f56 - 0x14);
        break;
    }
    func_8002FEA4((u8 *)arg0, 0x50, 0, 0);
}

void func_80032488(void *rec);
void func_801009A0(StgRec *);
extern u32 D_800C4C78;
extern u16 D_8010214C[];
extern u16 D_8010219E[];
extern u16 D_801021C8[];
extern u32 D_801024A8[];

void func_801010FC(StgRec *arg0) {
    u8 temp_v0;
    u8 temp_v0_2;
    u8 temp_v1;
    u8 temp_v1_2;
    u8 temp_v1_3;
    u8 temp_v1_4;
    StgRec *rec;

    PS1_FN(StgFn, D_801024A8[arg0->f09])(arg0);
    if (arg0->f0D == 0) {
        func_80030150((s32 *)((u8 *)arg0 + 0x1C), (s16 *)((u8 *)arg0 + 0x14)); /* PS1-layout: three words from 0x1C, three halfwords at 0x14 */
        func_80032488(arg0);
    }
    func_801009A0(arg0);
    temp_v1 = arg0->f09;
    rec = PS1_P(StgRec, D_800C4C78);
    switch (temp_v1) {                              /* irregular */
    case 1:
        temp_v1_2 = *PS1_P(u8, arg0->f98);
        if (temp_v1_2 >= 0x22U) {
            *(u16 *)&rec->f0C = D_8010214C[temp_v1_2];
        }
        break;
    case 2:
        temp_v1_3 = *PS1_P(u8, arg0->f98);
        if (temp_v1_3 < 5U) {
            *(u16 *)&rec->f0C = D_801021C8[temp_v1_3];
        }
        break;
    case 5:
        if ((u8) arg0->fAC == 0x15) {
            temp_v1_4 = *PS1_P(u8, arg0->f98);
            if (temp_v1_4 >= 0x1BU) {
                *(u16 *)&rec->f0C = D_8010219E[temp_v1_4];
            }
        }
        break;
    }
    if ((s8) arg0->pad115[0x36] != -1) {
        if ((s8) arg0->f0F == 0) {
            temp_v0 = arg0->f0E + 1;
            arg0->f0E = temp_v0;
            if ((s8) temp_v0 == 0xF) {
                arg0->f0F = 1;
            }
        } else {
            temp_v0_2 = arg0->f0E - 1;
            arg0->f0E = temp_v0_2;
            if (((u32)temp_v0_2 << 0x18) == 0) {
                arg0->f0F = 0;
            }
        }
        *(s16 *)&arg0->pad1E0[0x46] = (s16) ((arg0->f0E * 0x421) + 0x4210);
    }
}

/* An object-loop handler (D_80101E1C[5][0], slot 0x5C): main calls it through ObjCall; the slot is viewed as a StgRec. */
void func_801012D8(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 0) {
        func_80100AE8((StgRec *)h);
    }
    func_801010FC((StgRec *)h);
}

void func_8010131C(StgRec *arg0) {
    D_801078D0 = 0;
    func_8002D320(arg0->f88, 0x110010, func_8002D404(*PS1_P(u8, D_801078CC), 0x33, 0x37, 5));
}

void func_80101378(StgRec *arg0) {
    D_801078D8 = 0;
    func_8002D320(arg0->f88, 0x130012, func_8002D404(*PS1_P(u8, D_801078D4), 0x33, 0x37, 5));
}

void func_801013D4(StgRec *arg0) {
    s16 dur;
    s16 cnt;

    dur = PS1_P(s16, D_801078CC)[1]; /* PS1-layout: duration halfword of the 4-byte entry */
    if (dur != 0) {
        if (dur < 0) {
            u32 *pos = &D_801078CC; /* read-modify-write through the global's address, as the original does (plain `D_801078CC += ...` is cached) */

            *pos += dur * 4;
            func_8010131C(arg0); /* the call is written in each arm: cc1 cross-jumps the tails */
        } else {
            s16 *ctr = &D_801078D0; /* through the counter's address, as the original */

            cnt = *ctr + 1;
            *ctr = cnt;
            if (cnt == PS1_P(s16, D_801078CC)[1]) { /* PS1-layout: duration halfword */
                D_801078CC += 4;
                func_8010131C(arg0);
            }
        }
    }
    dur = PS1_P(s16, D_801078D4)[1]; /* PS1-layout: duration halfword of the 4-byte entry */
    if (dur != 0) {
        if (dur < 0) {
            u32 *pos = &D_801078D4; /* read-modify-write through the global's address, as the original does (plain `D_801078D4 += ...` is cached) */

            *pos += dur * 4;
            func_80101378(arg0); /* the call is written in each arm: cc1 cross-jumps the tails */
        } else {
            s16 *ctr = &D_801078D8; /* through the counter's address, as the original */

            cnt = *ctr + 1;
            *ctr = cnt;
            if (cnt == PS1_P(s16, D_801078D4)[1]) { /* PS1-layout: duration halfword */
                D_801078D4 += 4;
                func_80101378(arg0);
            }
        }
    }
}

void func_801013D4(StgRec *arg0);
extern s32 D_80102618[];
extern s32 D_8010264C[];
extern u32 D_801078DC;
extern u32 D_801078E0;

void func_801014FC(StgRec *arg0) {
    u16 *e;
    u8 *scene;

    e = PS1_P(u16, D_801078DC); /* PS1-layout: 6-byte entries, a byte 0xFF ends the list */
    scene = D_800C4C48;
    if (((u8 *)e)[0] != 0xFF && e[0] == *(u16 *)(D_800C4C48 + 8) && e[1] == D_800C4C64) { /* PS1-layout */
        D_801078CC = D_80102618[e[2]];
        func_8010131C(arg0);
        D_801078DC += 6;
    }
    e = PS1_P(u16, D_801078E0);
    if (((u8 *)e)[0] != 0xFF && e[0] == *(u16 *)&scene[8] && e[1] == *(s32 *)&scene[0x1C]) {
        D_801078D4 = D_8010264C[e[2]];
        func_80101378(arg0);
        D_801078E0 += 6;
    }
    func_801013D4(arg0);
}

extern u8 D_80102688[], D_801026DC[];

/* Init handler: clears the stage record's scratch state (func_8002F9C4), sets the two flag words at +0x158 and +0x15C, points the stage's two schedule cursors (D_801078DC and D_801078E0) at their first entries and steps to the next state (f08). */
void func_80101644(StgRec *rec) {
    func_8002F9C4((u8 *)rec, NULL);
    *(u32 *)((u8 *)rec + 0x158) = 0x02000200; /* PS1-layout */
    *(u32 *)((u8 *)rec + 0x15C) = 0x42100200; /* PS1-layout */
    D_801078DC = PS1_A(D_80102688);
    D_801078E0 = PS1_A(D_801026DC);
    rec->f08++;
}

void func_801016B8(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 1, 0);
        arg0->state++;
    }
}

void func_80101704(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 2, 0);
        arg0->state++;
    }
}

void func_80101750(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 3, 0);
        arg0->state++;
    }
}

void func_8010179C(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 4, 0);
        arg0->state++;
    }
}

void func_801017E8(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 5, 0);
        arg0->state++;
    }
}

void func_80101834(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 6, 0);
        arg0->state++;
    }
}

void func_80101880(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 7, 0);
        arg0->state++;
    }
}

void func_801018CC(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 8, 0);
        arg0->state++;
    }
}

extern u32 D_801027C8[]; /* a table of handler addresses (StgFn), indexed by f09 */

void func_80101918(StgRec *arg0) {
    PS1_FN(StgFn, D_801027C8[arg0->f09])(arg0);
    if (arg0->f0D == 0) {
        func_80030150((s32 *)((u8 *)arg0 + 0x1C), (s16 *)&arg0->pos); /* PS1-layout: three words from 0x1C */
        func_80032488(arg0);
    }
    func_801014FC(arg0);
}

/* An object-loop handler (D_80101E1C[6][0], slot 0x5C): main calls it through ObjCall; the slot is viewed as a StgRec. */
void func_80101988(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 0) {
        func_80101644((StgRec *)h);
    }
    func_80101918((StgRec *)h);
}

void func_801019CC(StgRec *arg0) {
    func_8002F9C4((u8 *)arg0, 0);
    arg0->f158 = 0x02000200;
    *(u32 *)&arg0->f15C = 0x42100200; /* PS1-layout: a word over f15C and f15E, one store */
    arg0->f20 = 0xFE700000;
    func_800322A8((u8 *)arg0, 0, 0);
    arg0->f08 += 1;
}

void func_80101A38(StgRec *arg0) {}

void func_80101A40(StgRec *arg0) {
    s16 sp10[4];
    s32 x;
    s32 z;
    u8 st; /* narrow byte local: a u32/s32 local changes 14 lines and shrinks the function from 164 to 156 bytes (the state is read once, st + 1 is stored back) */
    s32 k;

    st = arg0->state;
    k = st;
    switch (k) {
    case 0:
        arg0->state = st + 1;
        x = *(s16 *)((u8 *)arg0 + 0x1E); /* PS1-layout; an s32 temp makes the load sign-extending (lh), the direct s16 copy gives lhu */
        sp10[1] = 0;
        sp10[0] = x;
        z = *(s16 *)((u8 *)arg0 + 0x26); /* PS1-layout */
        sp10[2] = z;
        func_8010072C((u16 *)sp10, 0x1F4, 0);
        break;
    case 1:
        arg0->f20 += 0xFFFF0000;
        break;
    case 2:
        arg0->f20 += 0xFFFE0000;
        break;
    }
}

s32 rsin(s32);
void func_80101AE4(StgRec *arg0) {
    u8 temp;

    if (arg0->state == 0) {
        arg0->f0C = 0;
        arg0->state = (u8)(arg0->state + 1);
        return;
    }
    temp = (u8)(arg0->f0C + 1);
    arg0->f0C = temp;
    arg0->f20 = (u32)((u32)(rsin((s32)((u32)temp << 0x18) >> 0x12) * 0x140) + 0xFC180000);
}

void func_800334C4(StgRec *);
extern u32 D_801027E8[]; /* a table of handler addresses (StgFn), indexed by f09 */

void func_80101B60(StgRec *arg0) {
    PS1_FN(StgFn, D_801027E8[arg0->f09])(arg0);
    func_80030150((s32 *)((u8 *)arg0 + 0x1C), (s16 *)&arg0->pos); /* PS1-layout: three words from 0x1C */
    func_80032538(arg0);
    func_800334C4(arg0);
}

/* An object-loop handler (D_80101DF0[10][0], slot 0x58): main calls it through ObjCall; the slot is viewed as a StgRec. */
void func_80101BC4(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 0) {
        func_801019CC((StgRec *)h);
    }
    func_80101B60((StgRec *)h);
}

void func_80101C08(ObjHdr *obj) {
    s32 sp10[8];
    s16 sv[4];

    if (((StgRec *)obj)->f08 == 0) {
        ((StgRec *)obj)->f00 |= 4;
        func_8002F9C4((u8 *)obj, NULL);
        *(u16 *)&((StgRec *)obj)->f0C = 0; /* PS1-layout */
        ((StgRec *)obj)->f08 = ((StgRec *)obj)->f08 + 1;
    }
    ((StgRec *)obj)->f40 = ((StgRec *)obj)->f0E * 0x10101;
    sv[0] = 0;
    sv[1] = 0x800;
    sv[2] = *(u16 *)&((StgRec *)obj)->f0C; /* PS1-layout */
    *(s32 *)((u8 *)obj + 0x18) = 0x1000; /* PS1-layout: the matrix at 0x18 */
    *(s32 *)((u8 *)obj + 0x1C) = 0;
    *(s32 *)((u8 *)obj + 0x20) = 0x1000;
    *(s32 *)((u8 *)obj + 0x24) = 0;
    *(s32 *)((u8 *)obj + 0x28) = 0x1000;
    *(s32 *)((u8 *)obj + 0x2C) = 0;
    *(s32 *)((u8 *)obj + 0x30) = 0;
    *(s32 *)((u8 *)obj + 0x34) = 0;
    sp10[0] = 0x1000;
    sp10[1] = 0;
    sp10[2] = 0x1000;
    sp10[3] = 0;
    sp10[4] = 0x1000;
    sp10[5] = 0;
    sp10[6] = 0;
    sp10[7] = 0;
    RotMatrix((SVECTOR *)sv, (MATRIX *)sp10);
    MulMatrix((MATRIX *)((u8 *)obj + 0x18), (MATRIX *)sp10);
}

s32 *func_8002DC84(s32 *arg0, s32 arg1, s32 arg2, s32 arg3);
void func_8002DE04(s32 (*arg0)[2], s32 arg1, s32 *arg2);
extern s32 D_801027F4[];

void func_800319F4(u8 *);

/* An object-loop handler (D_80101E78): main calls it through ObjCall; the slot is viewed as a StgRec. */
void func_80101CE8(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    s32 sp10[6]; /* the callee fills a 24-byte record; the frame is 8 bytes larger than the C gives otherwise */
    s32 tick;
    s32 row;

    /* tick/row cache the stored counters: rereading arg0->f0C / f0D after the stores changes 4 differing lines */
    arg0->f0C = arg0->f0C + 1;
    tick = arg0->f0C;
    if (tick == 4) {
        arg0->f0C = 0;
        arg0->f0D = arg0->f0D + 1;
        row = arg0->f0D;
        if (row == tick) {
            func_800319F4((u8 *)arg0);
            return;
        }
    }
    func_8002DC84(sp10, arg0->f1C, 0, 5);
    func_8002DE04((s32 (*)[2])PS1_P(s32, (u32)sp10[2]), 0, (s32 *)(D_801027F4 + arg0->f0D * 2));
}

u8 *func_800316BC(void); /* main: the next free slot of the 16-slot pool of 0x24 bytes */
s32 func_8003AC24(s32 arg0);

typedef struct { u8 kind; u8 pad1; u8 f2; u8 pad3[0x9]; s8 f0C; s8 f0D; u8 pad0E[0xE]; s32 f1C; } StgPoolSlotB; /* PS1-layout, partial: the pool slot's first 0x20 bytes */
PS1_LAYOUT(StgPoolSlotB, 0x20);

void func_80101D94(void) {
    StgPoolSlotB *p;

    p = (StgPoolSlotB *)func_800316BC();
    if (p != NULL) {
        p->kind = 1;
        p->f2 = 0xB;
        p->f0D = 0;
        p->f0C = 0;
        p->f1C = func_8003AC24(0xC0000);
    }
}
