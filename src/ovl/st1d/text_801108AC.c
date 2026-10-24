#include "nearobj.h"
#include "common.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "scene.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "plwork.h"
#include "stgmove.h"
#include "stagedata.h"
#include "ovl/stganim.h"
#include "actorhelpers.h"
#include "psyq/libgpu.h"
#include "gte.h"
#include "ovl/st1d_decls.h"
void func_801109A4(void *);
extern u32 D_80114F30[];
extern u8 D_8011A6D8[];
extern u8 D_8011A6D9;

void func_801108AC(StgRec *arg0) {
    u32 first;

    /* PS1-layout: the words +0x14 and +0x18 and the bytes 0x1C and 0x1D of the record */
    arg0->f00 = 1;
    *(s8 *)((u8 *)arg0 + 0x1D) = -1; /* PS1-layout */
    *(s8 *)((u8 *)arg0 + 0x1C) = -1; /* PS1-layout */
    /* the table word is read before the +0x18 store, as the original does (a temporary kept for the match) */
    first = PS1_P(u32, D_80114F30[Game_stage[0]])[D_800C1B61[0]];
    *(u32 *)((u8 *)arg0 + 0x18) = 0; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x14) = first; /* PS1-layout */
    *(s8 *)D_8011A6D8 = -1;
    D_8011A6D9 = 0xFF;
    switch (Game_stage[0]) {
    case 0:
        func_8001DCD0(0x630);
        break;
    case 9: /* cases 9 and 14 keep separate identical bodies: grouping the labels changes the switch code and table */
        func_8001DCD0(0x610);
        break;
    case 14:
        func_8001DCD0(0x610);
        break;
    case 19:
        func_8001DCD0(0x620);
        break;
    case 20:
        func_8001DCD0(0x609);
        break;
    case 26:
        func_8001DCD0(0x605);
        break;
    case 29:
        func_8001DCD0(0x604);
        break;
    }
    arg0->f08 = 1;
    func_801109A4(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_801108AC", func_801109A4);

#define SPAWN_B0(o)         \
    (o)[0] = e->id;         \
    PS1_ORDER();            \
    (o)[2] = e->b2;         \
    PS1_ORDER();            \
    (o)[3] = e->b3;         \
    PS1_ORDER()
#define SPAWN_B45(o)        \
    (o)[4] = e->b4;         \
    PS1_ORDER();            \
    (o)[5] = e->b5;         \
    PS1_ORDER()
#define SPAWN_COMMON(o)                                  \
    OW(o, 0xC) = e->w8;                                  \
    PS1_ORDER();                                         \
    t = (s32)((u32)(s32)e->x << 16);                     \
    OW(o, 0x34) = t;                                     \
    OW(o, 0x1C) = t;                                     \
    PS1_ORDER();                                         \
    t = (s32)((u32)(s32)e->y << 16);                     \
    OW(o, 0x38) = t;                                     \
    OW(o, 0x20) = t;                                     \
    PS1_ORDER();                                         \
    t = (s32)((u32)(s32)e->z << 16);                     \
    OW(o, 0x3C) = t;                                     \
    OW(o, 0x24) = t;                                     \
    PS1_ORDER();                                         \
    *(P8 *)((o) + 0x2C) = *(P8 *)((u8 *)e + 0xC); /* PS1-layout: an 8-byte copy over x, y, z and pad12 */ \
    PS1_ORDER();                                         \
    *(P8 *)((o) + 0x14) = *(P8 *)((o) + 0x2C);           \
    OH(o, 0x5C) = 0;                                     \
    OH(o, 0x54) = 0;                                     \
    PS1_ORDER();                                         \
    t = e->b7;                                           \
    code = (o)[1];                                       \
    PS1_ORDER();                                         \
    OH(o, 0x60) = 0;                                     \
    OH(o, 0x58) = 0;                                     \
    OH(o, 0x5E) = t << 4;                                \
    OH(o, 0x56) = t << 4;                                \
    PS1_ORDER()
#define SPAWN_RECORD()      \
    pair[1] = code;         \
    pair[0] = i;            \
    pair += 2
#define OW(o, off) (*(u32 *)((o) + (off)))
#define OH(o, off) (*(u16 *)((o) + (off)))
void func_80110E64(StgRec *arg0) {
    /* PS1-layout: the word +0x18 and the bytes 0x1C and 0x1D of the record */
    s32 i = 0;
    StgSpawnHdr *hdr = PS1_P(StgSpawnHdr, *(u32 *)((u8 *)arg0 + 0x18)); /* PS1-layout: a word inside pos */
    StgSpawnEnt *e = PS1_P(StgSpawnEnt, hdr->list);
    u8 *pair = D_8011A6D8;
    u8 *w = (u8 *)arg0 + 0x14;

    if (e->id != -1) {
        do {
            if (func_8001DA58(e->flag) == 0) {
                switch (e->cls) {
                case 0x20: {
                    u8 *o = func_80031418();
                    if (o != 0) {
                        u8 code;
                        s32 t;

                        SPAWN_B0(o);
                        SPAWN_B45(o);
                        SPAWN_COMMON(o);
                        SPAWN_RECORD();
                    }
                    break;
                }
                case 0x40: {
                    u8 *o = func_80031498();
                    if (o != 0) {
                        u8 code;
                        s32 t;

                        SPAWN_B0(o);
                        SPAWN_B45(o);
                        SPAWN_COMMON(o);
                        SPAWN_RECORD();
                    }
                    break;
                }
                case 0x60: {
                    u8 *o = func_80031518();
                    if (o != 0) {
                        u8 code;
                        s32 t;

                        SPAWN_B0(o);
                        SPAWN_COMMON(o);
                        SPAWN_RECORD();
                    }
                    break;
                }
                case 0xE0: {
                    u8 *o = func_80031734();
                    if (o != 0) {
                        u8 code;
                        u16 h;

                        SPAWN_B0(o);
                        OW(o, 0xC) = e->w8;
                        PS1_ORDER();
                        *(P8 *)(o + 0x38) = *(P8 *)((u8 *)e + 0xC); /* PS1-layout: an 8-byte copy over x, y, z and pad12 */
                        PS1_ORDER();
                        h = e->x;
                        code = o[1]; /* PS1-layout: pad1 of the pool header (ObjHdr) */
                        OH(o, 0x1C) = h;
                        PS1_ORDER();
                        OH(o, 0x1E) = e->y;
                        PS1_ORDER();
                        OH(o, 0x20) = e->z;
                        PS1_ORDER();
                        SPAWN_RECORD();
                    }
                    break;
                }
                }
            }
            PS1_ORDER();
            e++;
            i++;
        } while (e->id != -1);
    }
    *(s8 *)pair = -1;
    pair[1] = 0xFF;
    PS1_ORDER();
    w[8] = hdr->h2; /* PS1-layout: record +0x1C: the byte at the start of f1C */
    PS1_ORDER();
    w[9] = hdr->h0; /* PS1-layout: record +0x1D: a byte inside f1C */
    arg0->f08 = 1;
}

void func_801113A4(void);

/* A stage object's per-frame step. Script number f03 = 0xFF: func_801113A4 runs and the object is handed to func_80031A4C (freed). Otherwise the first tick (f08 = 0) sets bit 1 of f00 and moves the
 * state f08 to 1, and every tick sets the colour word f40: 0x2404040 when the player's heading D_800B5206 lies outside 0x3AC..0xC53, else 0x808080 (the `(u16)` cast is needed for the match). It takes the ObjHdr * the table D_80114394 calls it with and works on its StgRec view. */
void func_80111300(ObjHdr *obj) {
    if (((StgRec *)obj)->f03 == 0xFF) {
        func_801113A4();
        func_80031A4C((u8 *)obj);
    } else {
        if (((StgRec *)obj)->f08 == 0) {
            ((StgRec *)obj)->f00 |= 2;
            ((StgRec *)obj)->f08++;
        }
        if ((u32)((u16)D_800B5206[0] - 0x3AC) >= 0x8A9) {
            ((StgRec *)obj)->f40 = 0x2404040;
        } else {
            ((StgRec *)obj)->f40 = 0x808080;
        }
    }
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_801108AC", func_801113A4);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_801108AC", func_8011174C);

extern u8 D_80115294[];

void func_80111830(StgRec *arg0) {
    u32 var_a0;

    var_a0 = 0;
    arg0->f08 = 7;
    arg0->f10 = (s32)PS1_A(D_80115294);
    arg0->f00 |= 2;
    if (arg0->f03 == 0) {
        switch (*D_800C1B61) {
        case 0:
        case 3:
            var_a0 = 0x66;
            break;
        case 1:
        case 4:
            var_a0 = 0x67;
            break;
        case 2:
        case 5:
            var_a0 = 0x68;
            break;
        }
        if (func_8001DA58(var_a0) != 0) {
            arg0->f0E = 0;
            return;
        }
        arg0->f0E = 0xA;
    }
}

extern u32 D_800987E8;
extern u32 D_80098B20;

void func_801118E0(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    u32 flag = 0;

    if ((s8)arg0->f0E == 0 && D_800987E8 == 0 && D_80098B20 == 0) {
        switch (D_800C1B61[0]) {
        case 0:
            func_8001DA8C(0x616);
            break;
        case 1:
            func_8001DA8C(0x617);
            break;
        case 2:
            func_8001DA8C(0x618);
            break;
        }
    }
    if (arg0->f03 == 0) {
        switch (D_800C1B61[0]) {
        case 0:
        case 3:
            flag = 0x66;
            break;
        case 1:
        case 4:
            flag = 0x67;
            break;
        case 2:
        case 5:
            flag = 0x68;
            break;
        }
        if ((s8)arg0->f0E == 0) {
            if ((D_800987E8 == 0 && D_80098B20 == 0) || func_8001DA58(flag) != 0) {
                arg0->f08 = 3;
                arg0->f0B = 0x10;
                func_8001A050(0x105, &arg0->f38);
                func_8001DA8C(flag);
            } else if (pl->f184 == PS1_A(arg0)) {
                pl->f184 = 0;
                if (func_8001DA58(0x65) == 0) {
                    func_80053A08(0, 2);
                    func_8001DA8C(0x65);
                }
            }
        } else {
            arg0->f0E = (s8)arg0->f0E - 1;
        }
    } else if (pl->f184 == PS1_A(arg0)) {
        pl->f184 = 0;
        if (!(pl->fBD & 0x40)) {
            pl->fBD |= 0x40;
            func_80017C30(0xA);
            func_8001DA8C(0x5F);
            arg0->f08 = 6;
            arg0->f09 = 0;
        }
    }
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_801108AC", func_80111AF0);

void func_80111BA8(StgRec *arg0) {
    if (func_8001DA58(0x5F) != 0) {
        arg0->f08 = (u8) (arg0->f08 + 1);
    }
}

void func_80111BEC(StgRec *arg0) {
    s32 idx = *(s32 *)((u8 *)arg0 + 0x44); /* PS1-layout: +0x44 is a word over f44/f46 */

    ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[idx].node = arg0->f2C;
    arg0->f08 = 2;
}

void func_80111C1C(StgRec *arg0) {
    s32 temp_v0;
    u8 temp_v1;

    if (arg0->f09 == 0) {
        D_800C356C = 1;
        D_800C356E[0] = 0x1D;
        temp_v0 = D_800C1B61[0] * 0xA;
        D_800C3560[0] = (s16)*(u16 *)(D_80115258 + temp_v0);
        D_800C3562[0] = (s16)*(u16 *)(D_8011525A + temp_v0);
        D_800C3564[0] = (s16)*(u16 *)(D_8011525C + temp_v0);
        D_800C356A[0] = (s16)*(u16 *)(D_8011525E + temp_v0);
        temp_v1 = D_80115260[temp_v0];
        D_800C3571[0] = 0xFF;
        D_800C356D[0] = 0;
        D_800C3570[0] = 2;
        D_800C356F[0] = (s8)temp_v1;
        arg0->f09 = arg0->f09 + 1;
        return;
    }
    if (D_800C356C == 2) {
        D_800C356C += 1;
        func_80042314(D_800B51B0);
        arg0->f08 = 2;
    }
}

void func_80111D4C(u8 *arg0) {
    func_80031A4C(arg0);
}

void func_80111D6C(StgRec *arg0) {
    arg0->f08 = 1;
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_801108AC", func_80111D78);

void func_80112258(StgRec *arg0) {
    PS1_FN(StgFn, D_801152A0[arg0->f08])(arg0);
}

INCLUDE_RODATA("asm/us/ovl/st1d/nonmatchings/text_801108AC", D_801001D8);

INCLUDE_RODATA("asm/us/ovl/st1d/nonmatchings/text_801108AC", D_801001DC);

void func_80112294(StgRec *rec) {
    StgFx *arg0 = (StgFx *)rec; /* called through a StgRec handler table; the effect-record view */
    s8 tab[16]; /* two 8-byte rows */
    s32 k;

    arg0->kind |= 2;
    switch (arg0->f3) {
    case 0:
        arg0->f14 = 0x3D48000E;
        arg0->f22 = 0x40;
        arg0->f23 = 0x20;
        arg0->f24 = 0x30;
        arg0->f08 = 1;
        arg0->f18 = 0x2E808080;
        arg0->f0B = 3;
        return;
    case 1:
        arg0->f24 = 1;
        arg0->f14 = 0x3D48000E;
        k = *(s8 *)((u8 *)arg0 + 0xC) /* PS1-layout */;
        arg0->f08 = 2;
        arg0->f09 = 1;
        arg0->f22 = 0x40;
        arg0->f23 = 0x20;
        *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout */ /* halfword store over f0A/f0B, as the asm (two byte stores would differ) */
        switch (k) {
        case 0:
            arg0->f18 = 0x2E000080;
            arg0->f26 = 8;
            return;
        case 1:
            arg0->f18 = 0x2E008000;
            arg0->f26 = 0x800;
            return;
        case 2:
            arg0->f18 = 0x2E008080;
            arg0->f26 = 0x808;
            return;
        }
        break;
    case 2:
        arg0->f14 = 0x3D48000E;
        arg0->f22 = 0x40;
        arg0->f23 = 0x20;
        arg0->f18 = 0x2E000080;
        arg0->f08 = 3;
        arg0->f26 = 0x10;
        *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout */ /* halfword store over f0A/f0B, as the asm */
        arg0->f24 = 0x28;
        arg0->f09 = arg0->f3;
        return;
    case 3:
        arg0->f14 = 0x3D48002E;
        arg0->f22 = 0xE0;
        arg0->f23 = 0x60;
        arg0->f08 = 4;
        arg0->f09 = 0xC;
        *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout */ /* halfword store over f0A/f0B, as the asm */
        arg0->f18 = 0x2E808080;
        arg0->f26 = 0;
        *(Row3 *)&tab[0] = D_801001D8;
        *(Row3 *)&tab[8] = D_801001DC;
        PS1_RESIDUE(tab[3]); /* Original PS1 stack residue: only 3 bytes of each row are copied; zero on the host. */
        PS1_RESIDUE(tab[4]);
        PS1_RESIDUE(tab[5]);
        PS1_RESIDUE(tab[6]);
        PS1_RESIDUE(tab[7]);
        PS1_RESIDUE(tab[11]);
        PS1_RESIDUE(tab[12]);
        PS1_RESIDUE(tab[13]);
        PS1_RESIDUE(tab[14]);
        PS1_RESIDUE(tab[15]);
        /* the table index is the signed byte f0C, read twice like the asm */
        arg0->f24 = (u8)*(tab + *(s8 *)((u8 *)arg0 + 0xC) /* PS1-layout */);
        arg0->f0C = (u8)(tab + *(s8 *)((u8 *)arg0 + 0xC) /* PS1-layout */)[8];
        arg0->kind |= 0x20;
        return;
    case 4:
        arg0->f14 = 0x3D08000E;
        arg0->f22 = 0xE0;
        arg0->f23 = 0x20;
        arg0->f08 = 3;
        arg0->f18 = 0x2E000080;
        arg0->f09 = 0;
        *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout */ /* halfword store over f0A/f0B, as the asm */
        arg0->f26 = 0;
        arg0->f24 = 0x28;
        arg0->kind |= 0x20;
        return;
    }
}

void func_80112524(StgRec *arg0) {
    arg0->f0B--;
    if (arg0->f0B == 0) {
        func_80031988((u8 *)arg0);
        return;
    }
    *(s32 *)((u8 *)arg0 + 0x18) += 0xFFDFDFE0; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x24) += 8; /* PS1-layout */
}

void func_80112588(StgRec *h) {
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

void func_8011266C(StgFx *arg0) {
    if (arg0->f24 <= 0) {
        func_80031988((u8 *)arg0);
        return;
    }
    arg0->f24 -= 8;
    arg0->f18 -= arg0->f26;
}

void func_801126C0(StgRec *arg0) {
    if (arg0->f09 == 0) {
        func_80031988((u8 *)arg0);
        return;
    }
    *(s32 *)((u8 *)arg0 + 0x18) += 0xFFF5F5F6; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x24) += arg0->f0C; /* PS1-layout */
    arg0->f09--;
}

void func_80112730(StgRec *arg0) {
    PS1_FN(StgFn, D_8011557C[arg0->f08])(arg0);
}

extern u32 D_8011546C[];

/* Starts the animation script of the object (the script table D_8011546C, indexed by the script number script_id): the script address goes to both the first entry (script) and the current entry (entry),
 * the tick counter starts at 0 for the entry's duration, the current frame's image words are addressed from the entry's frame index (the first step of func_80112A64, which then runs once; a non-zero result
 * hands the object to func_800319F4), and the state f08 becomes 1. (It takes the StgRec * of the dispatch type StgFn and works on its StgAnim view.) */
void Stg_anim_start(StgRec *obj) {
    /* The statement order is needed for the match: store the duration entry_ticks, read the script's first entry, then clear ticks_shown; clearing ticks_shown before the duration store gives 4 differing lines and 160 B instead of 156. */
    StgAnimCmd *cur, *first; /* the entry (for its duration) and the script's first entry (for its frame index): the same record read twice */
    ((StgAnim *)obj)->script = ((StgAnim *)obj)->entry = D_8011546C[((StgAnim *)obj)->script_id];
    cur = PS1_P(StgAnimCmd, ((StgAnim *)obj)->entry);
    ((StgAnim *)obj)->entry_ticks = cur->dur;
    first = PS1_P(StgAnimCmd, ((StgAnim *)obj)->script);
    ((StgAnim *)obj)->ticks_shown = 0;
    ((StgAnim *)obj)->cur_image = PS1_A(D_800AD168) + (first->lo + ((u32)first->hi << 8)) * 2;
    if (func_80112A64((StgAnim *)obj)) {
        func_800319F4((u8 *)obj);
    }
    ((StgAnim *)obj)->f08 = 1;
}

void func_80112808(StgRec *arg0) {
    arg0->f0D++;
    if (arg0->f0C < (s8)arg0->f0D) {
        if (func_80112A64((StgAnim *)arg0)) {
            func_800319F4((u8 *)arg0);
        }
    }
    func_80112870(arg0);
}

extern u16 D_801154D8[]; /* the table of 3 halfwords per entry (start, count, mode): the data is still split in three symbols here, one per column */
extern u16 D_801154DA[];
extern u16 D_801154DC[];
void func_800176DC(void *src, void *dst, s32 blocks);

void func_80112870(StgRec *arg0) {
    s32 sp10[6]; /* unused: the original frame is 0x18 larger (kept for the match) */
    s32 i;
    s32 idx;
    s32 start;
    s32 count;
    s32 t;
    s32 d;
    s32 a;
    s32 b;
    s32 ra;
    s32 ga;
    s32 ba;
    s32 r;
    s32 g;
    s32 bl;
    s32 e = arg0->f03 * 3;

    start = D_801154D8[e];
    count = D_801154DA[e];
    if (D_801154DC[e] != 0) {
        i = 0;
        if (count != 0) {
            do {
                t = arg0->f0D; /* read again in the else arm: caching f0D in one local before the branch changes 42 lines and shrinks the function from 500 to 496 B */
                a = PS1_P(u16, *(u32 *)&arg0->pos.x)[i]; /* PS1-layout */
                b = PS1_P(u16, *(u32 *)&arg0->pos.z)[i]; /* PS1-layout */
                ra = a & 0x1F;
                d = arg0->f0C;
                ga = (a & 0x3E0) >> 5;
                ba = (a & 0x7C00) >> 10;
                r = ra + ((((b & 0x1F) - ra) * t) / d);
                g = ga + ((((b & 0x3E0) >> 5) - ga) * t) / d;
                bl = ba + ((((b & 0x7C00) >> 10) - ba) * t) / d;
                idx = start + i;
                i++;
                *(u16 *)((idx * 2) + D_800AD168) = r | (((s32)((u32)g << 5)) /* unsigned operand for the shift; the outer s32 keeps the signed OR's code, a bare (u32)g << 5 changes it */ | ~0x7FFF) | ((u32)bl << 10);
            } while (i < count);
        }
    } else {
        if (arg0->f0D == 0) {
            func_800176DC(PS1_P(u8, *(u32 *)&arg0->pos.x), D_800AD168 + start * 2, count / 16); /* PS1-layout */
        }
    }
}

s32 func_80112A64(StgAnim *a) {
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

void func_80112B18(StgRec *arg0) {
    PS1_FN(StgFn, D_80115584[arg0->f08])(arg0);
}

void func_80112B54(StgFx *arg0) {
    PS1_FN(StgFxFn, D_8011558C[arg0->f3])(arg0);
}

void func_80112B90(u8 *arg0) {
    func_800319F4(arg0);
}
